#include "fatti_sortita.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <set>
#include <type_traits>
#include <utility>

#include "volo_prova.hpp"

namespace prizrak {

namespace {

constexpr double BASSO_M = 150.0, IN_ARIA_M = 5.0, ALTO_M = 7000.0, BUIO_LUX = 0.01, ELLISSE_KM = 10.0;
constexpr double SENZA_PRIMARIO = 1e17;   // `Missione::scarti_impatti` mette 1e18 quando non c'è niente da cui misurare

const char* parola(FineMissione f) {
    switch (f) {
        case FineMissione::in_corso: return "in_corso";
        case FineMissione::rientro: return "rientro";
        case FineMissione::abbattuto: return "abbattuto";
        case FineMissione::schianto: return "schianto";
        case FineMissione::interrotta: return "interrotta";
        case FineMissione::fuori_zona: return "fuori_zona";
        case FineMissione::altrove: return "altrove";
        case FineMissione::eiezione: return "eiezione";
        case FineMissione::ammaraggio: return "ammaraggio";
    }
    return "";
}

const char* parola(Negabilita n) {
    switch (n) {
        case Negabilita::piena: return "piena";
        case Negabilita::dubbi: return "dubbi";
        case Negabilita::sospetto: return "sospetto";
        case Negabilita::attribuita: return "attribuita";
        case Negabilita::crisi: return "crisi";
    }
    return "";
}

const char* parola(Visti v) {
    switch (v) {
        case Visti::no: return "no";
        case Visti::sospettati: return "sospettati";
        case Visti::tracciati: return "tracciati";
        case Visti::identificati: return "identificati";
        case Visti::fotografati: return "fotografati";
    }
    return "";
}

const char* parola(EsitoRicerca::Pilota p) {
    using P = EsitoRicerca::Pilota;
    switch (p) {
        case P::nessuno: return "";
        case P::recuperato: return "recuperato";
        case P::passato: return "passato";
        case P::preso: return "preso";
        case P::trovato_morto: return "trovato_morto";
        case P::non_trovato: return "non_trovato";
    }
    return "";
}

const char* parola(VoloProva::Fermo f) {
    using F = VoloProva::Fermo;
    switch (f) {
        case F::no: return "no";
        case F::sosna: return "sosna";
        case F::pista_amica: return "pista_amica";
        case F::pista_nemica: return "pista_nemica";
        case F::fuori: return "fuori";
    }
    return "";
}

// Un conto per nome, nell'ordine in cui i nomi arrivano
struct ContoArma {
    std::string nome;
    int volte = 0, a_segno = 0;
    std::vector<double> scarti;
};
ContoArma& conto_di(std::vector<ContoArma>& conti, const std::string& nome) {
    for (ContoArma& c : conti)
        if (c.nome == nome) return c;
    return conti.emplace_back(ContoArma{nome, 0, 0, {}});
}
std::vector<VoceLibretto> in_voci_libretto(const std::vector<ContoArma>& conti) {
    std::vector<VoceLibretto> o;
    for (const ContoArma& c : conti) o.push_back({c.nome, {{static_cast<double>(c.volte)}, {static_cast<double>(c.a_segno)}, c.scarti}});
    return o;
}

// Per arma: le sganciate, quelle a segno, gli scarti dal primario. Il cannone ha i suoi campi; di un missile aria-aria si sa com'è finito dal suo lancio, e
// dov'è caduto non è uno scarto
std::vector<ContoArma> armi_del_volo(const Missione& m, const VoloProva& v) {
    std::vector<ContoArma> conti;
    for (const std::string& a : v.armi_sganciate()) ++conto_di(conti, a).volte;
    const auto& lanci = v.rapporto_aria().lanci;
    for (const VoloProva::LancioAria& l : lanci) conto_di(conti, l.arma).a_segno += l.esito == 'a' || l.esito == 'd';
    const std::vector<double> scarti = m.scarti_impatti(v);   // uno per impatto, come `impatti_armi`; vuoto senza una difesa
    for (std::size_t i = 0; i < v.impatti_armi().size(); ++i) {
        const VoloProva::ImpattoArma& q = v.impatti_armi()[i];
        if (q.arma == v.cannone().dati().nome || std::any_of(lanci.begin(), lanci.end(), [&q](const VoloProva::LancioAria& l) { return l.arma == q.arma; })) continue;
        ContoArma& c = conto_di(conti, q.arma);
        c.a_segno += q.a_segno;
        if (i < scarti.size() && scarti[i] < SENZA_PRIMARIO) c.scarti.push_back(std::round(scarti[i]));
    }
    return conti;
}

// Per tipo di radar: i secondi in traccia, e il passaggio più vicino a uno acceso che non ci ha mai avuti. `Missione::esposizione` ha i secondi di ogni
// elemento, e sommarli conta due volte lo stesso secondo (gli E-3 insieme: 1374 s in un volo di 480): qui valgono i secondi del contatore, con almeno uno di quel
// tipo in traccia, e mai meno di quelli dell'elemento che ci ha tenuti di più. Un passaggio oltre la portata di riferimento del tipo non dice niente, e non si scrive
std::vector<VoceLibretto> radar_del_libretto(const Missione& m, const VoloProva& v, const ContaVolo& conta) {
    std::vector<VoceLibretto> o;
    const DifesaAerea* d = v.difesa();
    if (!d) return o;
    for (std::size_t i = 0; i < m.esposizione().size(); ++i) {
        const Missione::Esposizione& e = m.esposizione()[i];
        const Radar* r = i < d->radar().size() ? d->radar()[i].get() : nullptr;   // i primi sono quelli della difesa, nello stesso ordine; poi gli E-3
        if (i >= d->radar().size())
            for (const VoloProva::Awacs& a : v.awacs())
                if ("E-3 " + a.nome == e.radar) r = a.radar.get();
        double vicino = r && e.prima < 0.0 && i < conta.radar_vicino_m.size() ? conta.radar_vicino_m[i] : -1.0;
        if (r && vicino > r->dati().r_rif_km * 1000.0) vicino = -1.0;
        if (e.secondi <= 0.0 && vicino < 0.0) continue;
        const std::string tipo = r ? r->dati().nome : e.radar;   // senza il radar (un E-3 che non c'è più) resta il nome dell'elemento
        auto q = std::find_if(o.begin(), o.end(), [&tipo](const VoceLibretto& x) { return x.nome == tipo; });
        if (q == o.end()) {
            const auto s = conta.tipo_traccia_s.find(tipo);
            q = o.insert(o.end(), VoceLibretto{tipo, {{s == conta.tipo_traccia_s.end() ? 0.0 : std::min(s->second, m.tempo())}, {}}});
        }
        q->parti[0][0] = std::max(q->parti[0][0], e.secondi);
        if (vicino >= 0.0) q->parti[1] = {std::min(q->numero(1).value_or(1e18), std::round(vicino))};
    }
    return o;
}

// Per arma dell'avversario: quante volte ci ha sparato (un missile, una raffica) e quante ci ha colpito. I MIM-23B lanciati per scelta contro un altro aereo
// (regola rete_102) stanno nella stessa lista, segnati: non sono fuoco su di noi
std::vector<ContoArma> fuoco_del_volo(const VoloProva& v) {
    std::vector<ContoArma> conti;
    for (const FuocoNato& q : v.fuoco_avversario()) {
        if (q.su_altro) continue;
        ContoArma& c = conto_di(conti, q.arma);
        ++c.volte;
        // `a_segno`: i colpi che hanno fatto danno; di una raffica basta uno. L'aereo distrutto sul colpo lo dice solo `esito`
        c.a_segno += q.numero > 0 && q.a_segno > 0 ? q.a_segno : q.a_segno > 0 || q.esito == "abbattuto";
    }
    return conti;
}

}  // namespace

NumeriTraccia numeri_traccia(const std::vector<CampioneVolo>& tel) {
    NumeriTraccia n;
    double fila = 0.0;
    for (std::size_t i = 0; i < tel.size(); ++i) {
        const CampioneVolo& q = tel[i];
        if (i > 0) n.km += std::hypot(q.x - tel[i - 1].x, q.y - tel[i - 1].y) / 1000.0;
        const double agl = q.z - q.suolo;
        n.somma_agl += agl, n.min_agl = std::min(n.min_agl, agl);
        n.v_max = std::max(n.v_max, static_cast<double>(q.ias)), n.mach_max = std::max(n.mach_max, static_cast<double>(q.mach));
        n.g_max = std::max(n.g_max, static_cast<double>(q.nz)), n.g_min = std::min(n.g_min, static_cast<double>(q.nz));
        n.sotto300 += agl < 300.0, n.sotto150 += agl < BASSO_M;
        n.in_traccia += q.tracce > 0;
        n.quota_max = std::max(n.quota_max, static_cast<double>(q.z));
        n.alto_s += q.z > ALTO_M;
        fila = agl < BASSO_M && agl > IN_ARIA_M ? fila + 1.0 : 0.0;
        n.basso_fila_s = std::max(n.basso_fila_s, fila);
        n.illuminato_s += q.illuminato > 0;
        if (q.tracce > 0) n.ultima_traccia_t = q.t;
    }
    n.campioni = static_cast<int>(tel.size());
    return n;
}

void ContaVolo::azzera(const std::string& dati, const Terreno& terreno) {
    ContaVolo nuovo;
    nuovo.accesa_ = accesa_;
    if (const std::string f = dati + "/traffico_aereo/rete.toml"; std::filesystem::exists(f)) nuovo.confine_ = ConfineInterno::carica(f, terreno);
    *this = std::move(nuovo);
}

void ContaVolo::campione(const Missione& m, const VoloProva& v) {
    ++campioni;
    const Aereo& a = v.aereo();
    const auto& s = a.stato();
    const bool oltre = !confine_.a_est(s.x, s.y);
    oltre_s += oltre;
    emesso_oltre_s += oltre && v.emette();
    if (oltre && !m.telemetria().empty()) {
        const CampioneVolo& q = m.telemetria().back();   // quello di questo passo: la missione l'ha appena scritto
        ombra_bassa_s += q.z - q.suolo < BASSO_M && q.tracce == 0;
    }
    baie_s += v.baie_aperte();
    laser_s += v.laser_acceso();
    notte_s += v.di_notte();
    buio_s += v.lux() < BUIO_LUX;
    cella_s += v.meteo().cella_a(s.x, s.y, s.z) != nullptr;
    segue_suolo_s += v.segue_suolo();
    eclissi_s += v.illuminazione().luna_eclissi;
    if (!a.a_terra() && !v.schiantato() && !v.eiezione().partita()) {
        const int accesi = a.motore_acceso(0) + a.motore_acceso(1);
        uno_spento_s += accesi == 1, spenti_s += accesi == 0;
    }
    if (const VoloProva::Awacs* e = v.awacs_vicino()) {
        const double d = std::hypot(e->x - s.x, e->y - s.y);
        awacs_vicino_m = awacs_vicino_m < 0.0 ? d : std::min(awacs_vicino_m, d);
        awacs_traccia_s += v.awacs_in_traccia() > 0;
    }
    if (const DifesaAerea* d = v.difesa()) {
        const auto& r = d->radar();
        std::set<std::string> tipi;
        for (const auto& q : r)
            if (q->traccia(1)) tipi.insert(q->dati().nome);
        for (const VoloProva::Awacs& q : v.awacs())
            if (q.in_orbita && q.radar->traccia(1)) tipi.insert(q.radar->dati().nome);
        for (const std::string& q : tipi) tipo_traccia_s[q] += 1.0;
        if (radar_vicino_m.size() < r.size()) radar_vicino_m.resize(r.size(), -1.0);
        for (std::size_t i = 0; i < r.size(); ++i) {
            if (!r[i]->acceso()) continue;
            const double q = std::hypot(r[i]->x() - s.x, r[i]->y() - s.y);
            if ((radar_vicino_m[i] < 0.0 || q < radar_vicino_m[i]) && !confine_.a_est(r[i]->x(), r[i]->y())) radar_vicino_m[i] = q;
        }
    }
}

void raccogli_tavolo(FattiSortita& f, const Missione& m, const LavoroTavolo* tavolo) {
    f.esito = static_cast<int>(m.esito());
    if (const int voto = m.voto(); voto > 0) f.voto = voto;
    if (tavolo) {
        f.tavolo_chiuso = tavolo->chiuso;
        if (tavolo->chiuso) f.tavolo_solo = !tavolo->interprete;
    }
    if (const auto& g = m.giudizio_ricognizione(); g && g->c_e) {
        f.ric_parte = g->parte;
        f.eei_tot = static_cast<int>(g->righe.size());
        int coperti = 0, smentiti = 0, esche = 0;
        // un EEI smentito corregge il fascicolo (`nuovo` sopra 1): vale se il pilota l'ha coperto
        for (const RigaEei& r : g->righe) coperti += r.valore > 0.0, smentiti += r.valore > 0.0 && r.nuovo > 1.0, esche += r.esche_dette;
        f.eei_coperti = coperti, f.eei_smentiti = smentiti, f.esche_dette = esche;
    }
}

FattiSortita raccogli_sortita(const Missione& m, const VoloProva& v, const ContaVolo& conta, const ContestoSortita& c) {
    FattiSortita f;
    const RegoleVolo& regole = v.regole();
    const DatiMissione& d = m.dati();
    const bool addestra = m.addestramento();
    f.chiave = c.chiave, f.versione = c.versione, f.genere = c.genere, f.missione = c.missione;
    if (!c.quando.empty()) f.quando = c.quando;
    if (!c.nastro.empty()) f.nastro = c.nastro;
    if (c.conflitto) f.gradino = chiave_gradino(c.gradino);
    if (c.qualita) f.avversario = chiave_qualita(v.qualita_nato());
    f.regole_std = regole.standard(), f.ripreso = c.ripreso;
    if (v.macchina_in_volo() > 0) f.macchina = v.macchina_in_volo();

    // com'è finita
    raccogli_tavolo(f, m, c.tavolo);
    f.fine = parola(m.fine());
    f.aereo_perso = m.aereo_perso();
    if (!addestra) {
        f.negabilita = parola(c.negabilita.value_or(m.negabilita())), f.guerra = m.guerra_scatenata();
        const RegistroProve prove = v.prove();
        f.indizi_nato = static_cast<int>(std::count_if(prove.indizi().begin(), prove.indizi().end(), [](const Indizio& i) { return i.chi != ParteProva::patto; }));
        f.visti = parola(c.visti);
    }
    if (m.aereo_perso())
        if (const std::string r = parola(v.esito_ricerca().pilota); !r.empty()) f.ricerca = r;
    f.civili = m.civili_colpiti(), f.protetti = m.siti_protetti_colpiti();
    if (c.fatti) {
        f.non_assegnati = c.fatti->non_assegnati;
        if (c.fatti->zona) f.scoppi_fuori = c.fatti->scoppi_fuori_zona;
    }

    // la traccia, e i secondi: ogni campione vale un secondo, e l'ultimo può finire dopo la fine del volo
    const double durata = m.tempo();
    f.durata_s = durata;
    const auto secondi = [durata](double s) { return std::min(s, durata); };
    if (const NumeriTraccia n = numeri_traccia(m.telemetria()); n.campioni > 0) {
        f.km = n.km, f.g_max = n.g_max, f.g_min = n.g_min, f.alto_s = secondi(n.alto_s), f.basso_fila_s = secondi(n.basso_fila_s);
        // come li scrive il SOMMARIO, senza la durata a fare da tetto
        f.quota_max_m = n.quota_max, f.agl_media_m = n.somma_agl / n.campioni, f.agl_min_m = n.min_agl, f.sotto300_s = n.sotto300, f.sotto150_s = n.sotto150;
        f.ias_max_ms = n.v_max, f.mach_max = n.mach_max;
        if (v.difesa()) {
            f.traccia_s = secondi(n.in_traccia), f.illuminato_s = secondi(n.illuminato_s);
            if (n.ultima_traccia_t >= 0.0) f.ultima_traccia_t = n.ultima_traccia_t;
        }
    }
    if (conta.campioni > 0) {
        f.oltre_s = secondi(conta.oltre_s);
        if (v.difesa()) f.ombra_bassa_s = secondi(conta.ombra_bassa_s);
        f.emesso_oltre_s = secondi(conta.emesso_oltre_s), f.baie_s = secondi(conta.baie_s), f.laser_s = secondi(conta.laser_s), f.notte_s = secondi(conta.notte_s);
        f.buio_s = secondi(conta.buio_s), f.cella_s = secondi(conta.cella_s), f.segue_suolo_s = secondi(conta.segue_suolo_s), f.eclissi_s = secondi(conta.eclissi_s);
        f.uno_spento_s = secondi(conta.uno_spento_s), f.spenti_s = secondi(conta.spenti_s);
        if (conta.awacs_vicino_m >= 0.0) f.awacs_vicino_m = conta.awacs_vicino_m, f.awacs_traccia_s = secondi(conta.awacs_traccia_s);
        for (std::size_t i = 0; i < conta.radar_vicino_m.size() && i < m.esposizione().size(); ++i)
            if (const double q = conta.radar_vicino_m[i]; q >= 0.0 && m.esposizione()[i].prima < 0.0) f.mai_visto_m = std::min(f.mai_visto_m.value_or(q), q);
        if (std::vector<VoceLibretto> q = radar_del_libretto(m, v, conta); !q.empty()) f.radar = std::move(q);
    }
    f.scia_s = v.scia_s();
    if (v.quadro_militare()) f.sconosciuto_s = m.quadro_sconosciuto_s();
    if (v.difesa()) f.battute_nascoste = m.battute_nascoste();
    if (!v.meteo().regime.empty()) f.regime = v.meteo().regime;
    f.nebbia = v.meteo().nebbia;

    // il ritorno
    if (v.contatto_ms() != 0.0) f.contatto_ms = v.contatto_ms();
    if (v.contatto_m() != 0.0) f.contatto_m = v.contatto_m();
    f.fermo = parola(v.fermo());
    f.pancia = v.pancia_classe(), f.gomme = v.gomma_a_terra(0) + v.gomma_a_terra(1) + v.gomma_a_terra(2), f.danni = v.danni();
    f.carburante_kg = m.carburante_finale();
    f.torre = v.torre_ha_visto();

    // la rotta
    if (const std::size_t n = std::min(m.passaggi().size(), v.rotta().size()); n > 0) {
        bool tutti = m.passaggi().size() >= v.rotta().size();
        for (std::size_t i = 0; i < n; ++i) {
            const double t = m.passaggi()[i];
            const PuntoPiano& p = v.rotta()[i];
            tutti &= t >= 0.0;
            if (t < 0.0 || p.tempo_s <= 0.0) continue;
            const double scarto = std::abs(t - p.tempo_s);
            f.scarto_rotta_s = std::max(f.scarto_rotta_s.value_or(scarto), scarto);
            f.scarto_punto_s = std::min(f.scarto_punto_s.value_or(scarto), scarto);
            if (p.nome == "B") f.scarto_b_s = scarto;
        }
        f.punti_tutti = tutti;
    }
    f.fix = v.fix_fatti();

    // le armi
    if (m.primari_totali() > 0) f.primari = m.primari_distrutti(), f.primari_tot = m.primari_totali();
    f.lasciate = v.armi_lasciate();
    if (regole.carico_075) {
        int n = 0;
        for (const CaricoBaia& b : v.carico_montato().baie)
            if (!b.vuota() && !b.arma.empty()) n += b.quante;
        f.imbarcate = n;
    }
    for (const double q : m.scarti_impatti(v))
        if (q < SENZA_PRIMARIO) f.scarto_min_m = std::min(f.scarto_min_m.value_or(q), q);
    {
        std::vector<std::string> a_segno;
        for (const VoloProva::ImpattoArma& q : v.impatti_armi())
            if (q.a_segno && std::find(a_segno.begin(), a_segno.end(), q.arma) == a_segno.end()) a_segno.push_back(q.arma);
        std::string s;
        for (const std::string& q : a_segno) s += (s.empty() ? "" : ",") + q;
        if (!s.empty()) f.armi_a_segno = s;
    }
    if (const std::vector<ContoArma> q = armi_del_volo(m, v); !q.empty()) f.armi = in_voci_libretto(q);
    f.lanci_aria = static_cast<int>(v.rapporto_aria().lanci.size());
    if (v.aria_aria_c_e()) f.aria_abbattuti = v.rapporto_aria().abbattuti, f.aria_danneggiati = v.rapporto_aria().danneggiati;
    const auto& rc = v.rapporto_cannone();
    f.colpi = rc.colpi, f.raffiche = rc.raffiche, f.mezzi_cannone = rc.mezzi_fuori_uso, f.aerei_cannone = rc.aerei_abbattuti;
    f.raffiche_notate = std::max(rc.raffiche_viste, rc.raffiche_sentite);   // la stessa raffica può stare in tutti e due i conti
    if (v.cm_attive()) {
        const VoloProva::RapportoCM& q = v.rapporto_cm();
        f.bengala = q.bengala, f.chaff = q.chaff, f.sedotti = q.sedotti, f.agganci_rotti = q.agganci_rotti;
    }
    {
        const std::vector<ContoArma> q = fuoco_del_volo(v);
        int n = 0;
        for (const ContoArma& x : q) n += x.volte;
        f.fuoco_subito = n;
        if (n > 0) f.fuoco = in_voci_libretto(q);
    }

    // il fascicolo e le pellicole
    if (v.fascicolo_bersaglio().c_e) {
        int piene = 0, non_lui = 0;
        for (const DichiarazioneFasc& q : v.dichiarazioni()) {
            if (q.verita != Verita::giusta) continue;
            non_lui += q.d == Dichiarazione::non_e_lui;
            if (q.d != Dichiarazione::e_lui || q.criteri_tutti <= 0 || q.criteri_n < q.criteri_tutti) continue;
            ++piene;
            f.dich_lontana_m = std::max(f.dich_lontana_m.value_or(0.0), q.distanza_m);
        }
        f.dich_piene = piene, f.dich_non_lui = non_lui;
    }
    if (regole.fkp_105) {
        int n = 0;
        for (const FotogrammaFkp& q : v.fotogrammi_fkp())
            n += std::any_of(q.oggetti.begin(), q.oggetti.end(), [](const OggettoFkp& o) { return o.lettura == LetturaFkp::identificato; });
        f.fkp_identificati = n, f.pellicola = v.pellicola_fkp();
    }
    if (v.rakurs_a_bordo()) {
        f.strisce_buone = static_cast<int>(std::count_if(v.strisce_rakurs().begin(), v.strisce_rakurs().end(), [](const StrisciaRakurs& q) { return q.buona(); }));
        const std::vector<AnalisiElint> e = analisi_elint(v.righe_elint(), v.dati_rakurs(), v.seme_sortita());
        f.ellissi_buone = static_cast<int>(std::count_if(e.begin(), e.end(), [](const AnalisiElint& q) { return q.dentro() && q.a_km <= ELLISSE_KM; }));
    }

    // il rifornimento
    if (v.cestello_attivo()) {
        f.tentativi = v.cestello().tentativi();
        f.prese = static_cast<int>(std::count_if(v.cestello().storia().begin(), v.cestello().storia().end(),
                                                 [](const Cestello::Tentativo& q) { return q.esito == Cestello::Esito::aggancio && !q.aiuto; }));
        f.kg_presi = v.cestello().kg_dati();   // quelli entrati davvero, non quelli del foglio (`VoloProva::rifornimento_kg`)
        f.frasi_rif = v.frasi_rifornimento();
    }

    // gli altri
    if (!v.copertura().empty()) {
        int n = 0;
        for (const FattoCopertura& q : v.copertura()) n += q.osservatori;
        f.osservatori = n;
    }
    if (v.incidente().c_e && v.incidente().del_foglio) f.accanto = static_cast<int>(v.accanto().size());
    if (v.scorta().c_e) f.scorta_notata = v.scorta().t_cella >= 0.0 || v.scorta().t_minaccia >= 0.0;
    if (v.ordini_attivi()) {
        using K = FattoOrdine::Condotta;
        int eseguiti = 0;
        bool attesa = false, falso = false, lampada = false;
        for (const FattoOrdine& o : m.fatti_ordini(v)) {
            const bool eseguito = o.condotta == K::eseguito;
            eseguiti += o.autentico && eseguito;
            attesa |= o.forma == OrdineVolo::Forma::attesa && o.autentico && eseguito;
            falso |= o.forma == OrdineVolo::Forma::richiamo && !o.autentico && o.ricevuto && !eseguito;
            lampada |= o.in_pista && eseguito;
            if (o.autentico && o.risposta_dopo_s >= 0.0) f.risposta_s = std::min(f.risposta_s.value_or(o.risposta_dopo_s), o.risposta_dopo_s);
        }
        f.ordini_eseguiti = eseguiti, f.attesa_tenuta = attesa, f.falso_ignorato = falso, f.lampada = lampada;
    }
    if (const auto& g = m.giudizio_del_gradino()) f.annullata = g->annullata_obbedita;
    if (v.segnali_attivi()) {
        f.osservati_tipo = static_cast<int>(std::count_if(v.osservati().begin(), v.osservati().end(), [](const VoloProva::Osservato& q) { return q.livello >= 2; }));
        const std::vector<RigaVerbale> verbale = v.verbale_segnali();
        f.intercettato = std::any_of(verbale.begin(), verbale.end(), [](const RigaVerbale& q) { return q.del_caccia && !q.nota && !q.per_radio; });
        f.saluti = static_cast<int>(std::count_if(v.serie1_date().begin(), v.serie1_date().end(), [](const VoloProva::Serie1Data& q) { return q.genere == 2; }));
    }

    // l'esercizio: il volo libero non ha voto né fasi
    if (addestra && !m.esercizio().libero()) {
        f.es_n = d.ordine;
        if (const int voto = m.voto(); voto > 0) f.es_voto = voto;
        const auto& r = m.esercizio().risultati();
        f.es_fasi_5 = !r.empty() && std::all_of(r.begin(), r.end(), [](const Esercizio::Risultato& q) { return q.fatta() && q.voto() == 5; });
    }
    return f;
}

RigaLibretto in_riga(const FattiSortita& f, const std::string& genere) {
    RigaLibretto r;
    r.genere = genere;
    per_ogni_campo(f, [&r](const char* nome, const auto& campo) {
        if (!campo) return;
        using T = std::decay_t<decltype(*campo)>;
        if constexpr (std::is_same_v<T, std::string>) r.campi.emplace_back(nome, *campo);
        else if constexpr (std::is_same_v<T, std::vector<VoceLibretto>>) r.campi.emplace_back(nome, in_voci(*campo));
        else if constexpr (std::is_same_v<T, bool>) r.campi.emplace_back(nome, *campo ? "1" : "0");
        else r.campi.emplace_back(nome, numero_libretto(static_cast<double>(*campo)));
    });
    return r;
}

FattiSortita da_riga(const RigaLibretto& r) {
    FattiSortita f;
    per_ogni_campo(f, [&r](const char* nome, auto& campo) {
        using T = typename std::decay_t<decltype(campo)>::value_type;
        if constexpr (std::is_same_v<T, std::string>) {
            if (const std::string* s = r.testo(nome)) campo = *s;
        } else if constexpr (std::is_same_v<T, std::vector<VoceLibretto>>) {
            if (const std::string* s = r.testo(nome)) campo = da_voci(*s);
        } else if constexpr (std::is_same_v<T, bool>) {
            campo = r.si_no(nome);
        } else if constexpr (std::is_same_v<T, int>) {
            campo = r.intero(nome);
        } else {
            campo = r.numero(nome);
        }
    });
    return f;
}

std::string chiave_sortita(std::uint64_t impronta, std::uint64_t passi, std::uint64_t seme, const std::string& missione) {
    char b[80];
    std::snprintf(b, sizeof b, "%016llX.%llu.%llu.", static_cast<unsigned long long>(impronta), static_cast<unsigned long long>(passi), static_cast<unsigned long long>(seme));
    return b + missione;
}

}  // namespace prizrak
