// Difese e armi amiche nel volo (nodo 84, regola patto_084; docs/07_progetto_armi_e_balistica.md §6, dossier 32; app/patto.*): VoloProva tiene
// DifesaPatto e la fa avanzare a passo fisso. Qui che cosa protegge il Prizrak in questo passo (corridoio, finestra, zona della base, codice,
// IFF, riconoscimento a vista), i caccia del Patto con l'ordine di fuoco, gli eventi che diventano effetti, righe del registro, danni e prove,
// e le stesse difese contro un aereo della NATO che sconfina. Niente di qui tocca lo stato quando la regola è spenta. Il disegno legge soltanto.

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numbers>

#include "patto.hpp"
#include "testo.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
}  // namespace

void VoloProva::crea_patto() {
    patto_provato_ = true;
    patto_.reset(), patto_nato_.reset();
    patto_colonne_.clear();
    patto_intruso_ = 0, patto_risposte_ = 0;
    patto_causa_.clear();
    patto_riferiti_.clear();
    if (!regole_.patto_084 || !regole_.nato_082 || !difesa_ || !std::filesystem::exists(dati_ + "/scenari/patto_fulda.toml")) return;
    try {
        const bool sensori = regole_.sensori_078 && sensori_dati_;
        patto_ = std::make_unique<DifesaPatto>(dati_, terreno_, difesa_->seme(), livello_nato(), regole_.effetti_074 && !sagome_.vuoto() ? &sagome_ : nullptr, sensori ? &firme_ir_ : nullptr,
                                               sensori ? &dati_irst_ : nullptr);
    } catch (const std::exception& e) {
        errore_difesa_ = e.what();
        return;
    }
    applica_qualita();   // 0.92: la qualità del Patto, dal foglio, alla catena e ai pezzi (di linea a regola spenta)
    terreno_.metri(patto_->catena().dati().base_lat, patto_->catena().dati().base_lon, patto_base_x_, patto_base_y_);
    // le armi a vista delle colonne del Patto (32 §2.2: ogni battaglione ha i suoi tiratori; ogni reggimento le sue Shilka). Un pezzo per arma e per
    // colonna, sul primo mezzo: in pace sono armi chiuse, in crisi e in guerra decidono con la loro probabilità (32 §8.5)
    if (colonne_ && patto_->armi().schema().livello() != LivelloNato::pace) {
        const DatiNato& d = patto_->armi().dati();
        const auto& cc = colonne_->colonne();
        for (int i = 0; i < static_cast<int>(cc.size()); ++i) {
            const auto& c = cc[static_cast<std::size_t>(i)];
            if (c.fazione != "patto" || c.quanti <= 0) continue;
            const Istanza& ist = colonne_->istanze()[static_cast<std::size_t>(c.primo)];
            for (const char* sis : {"strela2m", "shilka_sov"})
                if (d.sistema(sis)) {
                    const int k = patto_->armi().aggiungi_pezzo(sis, ist.x, ist.y, c.nome + " (" + d.sistema(sis)->nome + ")");
                    patto_->armi().pezzo(k).nazione = "urss";
                    patto_colonne_.push_back({k, c.primo});
                }
        }
    }
}

int VoloProva::prova_aereo_muto(double lat, double lon, double z, double prua_deg, double v_ms, bool piano) {
    MutoProva q;
    q.id = ID_MUTI_PROVA + static_cast<int>(muti_prova_.size());
    terreno_.metri(lat, lon, q.x0, q.y0);
    q.z = z, q.vx = std::sin(prua_deg * G) * v_ms, q.vy = std::cos(prua_deg * G) * v_ms;
    q.passo0 = passi_, q.piano = piano;
    q.nome = "MUTO " + std::to_string(q.id);
    muti_prova_.push_back(q);
    return q.id;
}

bool VoloProva::muto_colpito(int id) const {
    for (const MutoProva& q : muti_prova_)
        if (q.id == id) return q.colpito;
    return false;
}

void VoloProva::prova_intruso_nato(double lat, double lon, double z, double prua_deg, double v_ms) {
    IntrusoProva q;
    q.id = 950 + static_cast<int>(intrusi_prova_.size());
    terreno_.metri(lat, lon, q.x, q.y);
    q.z = z, q.vx = std::sin(prua_deg * G) * v_ms, q.vy = std::cos(prua_deg * G) * v_ms;
    intrusi_prova_.push_back(q);
}

bool VoloProva::esercitazione_patto() const { return esercitazione_prova_ >= 0 ? esercitazione_prova_ != 0 : esercitazione_est(); }

// Che cosa protegge il Prizrak adesso (32 §8.2): il piano della sortita, il codice, l'IFF, il riconoscimento a vista
Protezione VoloProva::protezione_patto() const {
    Protezione p;
    // 0.93 (regola zona_093): il livello dov'è adesso il Prizrak; con la zona, dentro o fuori
    p.livello = livello_nato_qui(aereo_.stato().x, aereo_.stato().y);
    if (zona_attiva() && livello_nato() == LivelloNato::allerta) p.zona = dentro_zona(zona_, aereo_.stato().x, aereo_.stato().y) ? 1 : 2;
    const double t = tempo();
    const bool zona_base = nella_zona_base();   // 0.88.3: il raggio dipende dalla regola zona_base_0883
    // le vie sicure valgono a qualunque ora, sotto la loro quota (nodo 57: la difesa le conosce sempre); i corridoi della missione e la zona
    // della base valgono dentro la finestra oraria della sortita
    const bool via = in_corridoio_geometria(true);
    p.corridoio = via || in_corridoio_geometria() || zona_base;
    p.finestra = via || static_cast<double>(passi_) / 60.0 <= corridoio_fino_s_;
    p.codice_respinto = auth_.respinto();
    p.riconosciuto = auth_.riconosciuto(t);
    p.iff_pericolo = iff_pericolo();
    p.iff_parol = iff_acceso() && (iff_codice_ == IFF_GIUSTO || p.iff_pericolo);
    p.esercitazione = esercitazione_patto();
    p.notte = notte_ || sole_el_ <= 0.0;
    p.ordine_caccia = reazione_ && !reazione_->ordinati_patto().empty();
    p.segnali = segnali_attivi();
    // 0.89 (regola firma_089, P12): la sortita fuori dal piano per ordine. Durante la prova niente di ciò che il piano dà protegge: corridoio,
    // finestra, zona della base, vie sicure. Il codice, il Parol' e il riconoscimento a vista restano: sono la parola d'ordine
    if (piano_spento()) p.corridoio = p.finestra = false, p.piano_spento = true;
    return p;
}

bool VoloProva::nel_piano_patto() const { return protezione_patto().nel_piano(); }

// 0.88.3 (regola zona_base_0883, D71): la zona copre la korobochka della Sosna (zona_base_m di patto_fulda.toml); i nastri di prima la
// rivedono coi 12 km di allora
double VoloProva::raggio_zona_base() const {
    if (!patto_) return 0.0;
    return regole_.zona_base_0883 ? patto_->catena().dati().zona_base_m : DatiCatena::ZONA_BASE_PRIMA_0883_M;
}

bool VoloProva::nella_zona_base() const {
    if (!patto_) return false;
    const auto& s = aereo_.stato();
    return std::hypot(s.x - patto_base_x_, s.y - patto_base_y_) <= raggio_zona_base() &&
           s.z - terreno_.quota(patto_base_x_, patto_base_y_) <= patto_->catena().dati().zona_base_quota_m;
}

void VoloProva::passo_patto(double dt, bool con_cielo) {
    if (!patto_provato_) crea_patto();
    if (!patto_) return;
    const double t = tempo();
    if (colonne_ && passi_ % 60 == 46)
        for (const auto& [pezzo, mezzo] : patto_colonne_) {
            PezzoNato& p = patto_->armi().pezzo(pezzo);
            const Istanza& ist = colonne_->istanze()[static_cast<std::size_t>(mezzo)];
            p.x = ist.x, p.y = ist.y, p.z = ist.z;
            if (colonne_->mezzi()[static_cast<std::size_t>(mezzo)].distrutto) p.stato = StatoPezzo::fuori_uso;
        }
    const Protezione pr = protezione_patto();
    MondoNato m = mondo_nato(dt, con_cielo);
    // i caccia della difesa in aria: quelli che hanno avuto l'ordine usano le armi vere, se la catena glielo lascia fare
    std::vector<CacciaNato> caccia;
    if (reazione_ && calendario_) {
        patto_->caccia_ordinati(reazione_->ordinati_patto());
        for (const auto& c : reazione_->caccia()) {
            if (!c->patto || c->fase == ReazioneAerea::Fase::in_attesa || c->fase == ReazioneAerea::Fase::decollo) continue;
            CacciaNato q;
            q.id = c->id, q.nominativo = c->nominativo;
            q.tipo = calendario_->tipi()[static_cast<std::size_t>(c->tipo)].id;
            q.sito = c->sito >= 0 ? reazione_->siti()[static_cast<std::size_t>(c->sito)].id : std::string();
            q.x = c->x, q.y = c->y, q.z = c->z, q.prua = c->prua;
            q.vx = std::sin(c->prua * G) * c->v, q.vy = std::cos(c->prua * G) * c->v, q.vz = c->vz;
            q.radar = c->radar.get();
            q.vede = c->fase == ReazioneAerea::Fase::scorta;
            q.identificato = c->identificato;
            q.rientra = c->fase == ReazioneAerea::Fase::rientro;
            caccia.push_back(std::move(q));
        }
    }
    m.caccia = &caccia;
    patto_->catena().passo(t, pr, patto_->armi().pezzi(), m.prizrak.x, m.prizrak.y);
    for (const CacciaNato& c : caccia)
        if (!c.rientra && patto_->ordinato(c.id)) patto_->armi().fuoco_caccia(c, m);
    patto_->armi().passo(m);
    nato_radar_mobili();
    esiti_patto(*patto_, 0);
    for (IntrusoProva& q : intrusi_prova_) q.x += q.vx * dt, q.y += q.vy * dt;
    patto_intruso_passo(dt, con_cielo);
}

// Le stesse difese contro un aereo della NATO oltre il confine (32 §6, 23 §4.5): in pace lo si segue, la RDT chiede e Wünsdorf nega il fuoco;
// in guerra i SAM sparano a chi non risponde. Un secondo motore con gli stessi reparti, che guarda quell'aereo: le scorte dei due non sono in
// comune (scritto fra le scelte da guardare). L'esito sul bersaglio è quello degli aerei colpiti del nodo 81: per distanza di scoppio
void VoloProva::patto_intruso_passo(double dt, bool con_cielo) {
    if (!calendario_) return;
    // chi è: una volta al secondo. Un caccia NATO della reazione, un volo militare NATO del calendario, un aereo di prova non del Patto
    if (passi_ % 60 == 47 || patto_intruso_ != 0) {
        const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
        std::vector<int> candidati;
        if (reazione_)
            for (const auto& c : reazione_->caccia())
                if (!c->patto && c->fase != ReazioneAerea::Fase::in_attesa && c->fase != ReazioneAerea::Fase::decollo) candidati.push_back(c->id);
        for (const VoloCalendario& v : calendario_->voli())
            if (v.genere == GenereVolo::militare && !v.patto && v.attivo(t_s)) candidati.push_back(1000 + v.coda);
        for (const IntrusoProva& q : intrusi_prova_) candidati.push_back(q.id);
        // 0.98 (regola avversario_098, E6): un aereo nostro dell'ondata che rientra fuori dal corridoio col risponditore guasto
        // 0.101 (regola fronte_101; dossier 05 §8.2): «fuori dal corridoio o senza IFF». Candidato chi è fuori dal corridoio, col risponditore
        // o senza; chi è dentro senza IFF è nel piano, e nessuno gli spara (32 §8.2): non occupa il posto dell'intruso
        if (fronte_101_acceso()) {
            for (const VoloCalendario& v : calendario_->voli())
                if (rientro_101(v, t_s).fuori) candidati.push_back(1000 + v.coda);
        } else if (avversario_098_acceso())
            for (const VoloCalendario& v : calendario_->voli())
                if (rientro_fuori_corridoio_098(v, t_s)) candidati.push_back(1000 + v.coda);
        // 0.95 (regola errore_095, porte 2 e 3): un civile che la terra crede l'intruso, e non ha chiarito
        if (regole_.errore_095 && reazione_)
            for (const ReazioneAerea::Creduta& q : reazione_->credute())
                if (q.patto) candidati.push_back(q.id_vero);
        int scelto = 0;
        for (const BersaglioRadar& b : bersagli_cielo_) {
            if (b.id == 1 || std::find(candidati.begin(), candidati.end(), b.id) == candidati.end() || !calendario_->a_est(b.x, b.y)) continue;
            if (b.id == patto_intruso_) {
                scelto = b.id;
                break;
            }
            if (scelto == 0) scelto = b.id;
        }
        if (scelto != patto_intruso_ && patto_nato_) patto_nato_->armi().abbandona();
        patto_intruso_ = scelto;
    }
    if (patto_intruso_ == 0) return;
    const BersaglioRadar* b = nullptr;
    for (const BersaglioRadar& q : bersagli_cielo_)
        if (q.id == patto_intruso_) b = &q;
    if (!b) return;
    if (!patto_nato_) {
        try {
            const bool sensori = regole_.sensori_078 && sensori_dati_;
            patto_nato_ = std::make_unique<DifesaPatto>(dati_, terreno_, difesa_->seme() ^ 0x4E41ull, livello_nato(), nullptr, sensori ? &firme_ir_ : nullptr, sensori ? &dati_irst_ : nullptr);
            patto_nato_->qualita(parte_qualita(true));   // 0.92

        } catch (const std::exception&) {
            patto_intruso_ = 0;
            return;
        }
    }
    MondoNato m = mondo_nato(dt, con_cielo);
    m.prizrak = *b;
    m.altro = true;
    m.cm = nullptr;
    m.luci_m2 = 0.0, m.postbruciatore = false;
    if (const SorgenteIR* s = aereo_aa(b->id)) m.ir = *s;
    else {
        m.ir = {};
        m.ir.id = b->id, m.ir.x = b->x, m.ir.y = b->y, m.ir.z = b->z, m.ir.vx = b->vx, m.ir.vy = b->vy, m.ir.vz = b->vz;
        const double v = std::max(std::sqrt(b->vx * b->vx + b->vy * b->vy + b->vz * b->vz), 1.0);
        m.ir.avanti = {b->vx / v, b->vy / v, b->vz / v};
        m.ir.regime = 1.0, m.ir.apertura_m = 12.0;
        if (sensori_dati_) m.ir.classe = firme_ir_.classe_di("F15");
    }
    Protezione pr;
    pr.livello = livello_nato_qui(b->x, b->y);   // 0.93: con la zona, dov'è l'intruso
    if (zona_attiva() && livello_nato() == LivelloNato::allerta) pr.zona = dentro_zona(zona_, b->x, b->y) ? 1 : 2;
    pr.nato = true, pr.corridoio = false, pr.finestra = false;
    // 0.98 (E6): un aereo nostro che rientra fuori dal corridoio, col risponditore muto: non è la NATO, ma nessuno lo protegge
    if (avversario_098_acceso() && patto_intruso_ >= 1000)
        for (const VoloCalendario& v : calendario_->voli())
            if (1000 + v.coda == patto_intruso_ && v.patto) {
                pr.nato = false;
                // 0.101 (regola fronte_101): la protezione è quella che ha davvero, giudicata come quella del Prizrak: fuori dal corridoio, dentro la
                // finestra della sua missione; il Parol' risponde se il risponditore non è guasto
                if (fronte_101_acceso()) {
                    const Rientro101 q = rientro_101(v, (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0);
                    pr.corridoio = !q.fuori, pr.finestra = true, pr.iff_parol = !q.muto;
                }
            }
    pr.notte = notte_ || sole_el_ <= 0.0;
    pr.esercitazione = esercitazione_patto();
    // 0.84.1 (D61): i caccia del Patto contro un intruso della NATO. La stessa sequenza (identificazione, segnali, raffiche), e il fuoco solo con
    // l'ordine: in pace non arriva (lo accompagnano al confine), in guerra sì, e allora sparano con le armi vere come contro chiunque
    std::vector<CacciaNato> caccia;
    if (segnali_attivi()) {
        pr.segnali = true;
        const std::vector<int> ordinati = reazione_->ordinati_patto_contro(patto_intruso_);
        patto_nato_->caccia_ordinati(ordinati);
        for (const auto& c : reazione_->caccia()) {
            if (std::find(ordinati.begin(), ordinati.end(), c->id) == ordinati.end()) continue;
            CacciaNato q;
            q.id = c->id, q.nominativo = c->nominativo;
            q.tipo = calendario_->tipi()[static_cast<std::size_t>(c->tipo)].id;
            q.sito = c->sito >= 0 ? reazione_->siti()[static_cast<std::size_t>(c->sito)].id : std::string();
            q.x = c->x, q.y = c->y, q.z = c->z, q.prua = c->prua;
            q.vx = std::sin(c->prua * G) * c->v, q.vy = std::cos(c->prua * G) * c->v, q.vz = c->vz;
            q.radar = c->radar.get();
            q.vede = true, q.identificato = c->identificato;
            caccia.push_back(std::move(q));
        }
        m.caccia = &caccia;
        patto_nato_->catena().passo(m.t, pr, patto_nato_->armi().pezzi(), m.prizrak.x, m.prizrak.y);
        for (const CacciaNato& c : caccia) patto_nato_->armi().fuoco_caccia(c, m);
        patto_nato_->armi().passo(m);
    } else {
        patto_nato_->passo(m, pr);
    }
    esiti_patto(*patto_nato_, patto_intruso_);
}

// L'esito d'uno scoppio su un aereo che non è il Prizrak: come per i missili del nodo 81 (app/aria_aria: esito_aereo), con la distanza di
// scoppio contro il raggio della spoletta. Entro `letale_per_raggio` del raggio cade; fino al raggio, cade con probabilità che cala o resta danneggiato
void VoloProva::patto_esito_intruso(int id, const EventoNato& e, const DatiArma* d) {
    if (!d || !patto_nato_) return;
    const double raggio = std::max(d->sp.raggio, 1.0), r1 = raggio * patto_nato_->catena().dati().letale_per_raggio;
    if (e.distanza > raggio) return;
    const double pa = e.distanza <= r1 ? 1.0 : (raggio - e.distanza) / (raggio - r1);
    const bool abbattuto = uniforme_nato(patto_nato_->armi().seme(), 0x84E5ull, static_cast<std::uint64_t>(++patto_esiti_)) < pa;
    const double t = tempo();
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    std::string chi;
    bool caduto = false, nostro = false;
    if (id >= 1000 && calendario_) {
        for (const auto& vc : calendario_->voli())
            if (1000 + vc.coda == id && vc.attivo(t_s)) {
                chi = vc.nominativo;
                nostro = vc.patto && avversario_098_acceso();   // 0.98: il fuoco amico al rientro (E6)
                if (abbattuto) calendario_->colpito(vc.nominativo, t_s, [this](double qx, double qy) { return terreno_.quota(qx, qy); }), caduto = true;
                else calendario_->danneggiato(vc.nominativo, t_s, true);
                calendario_toccato_ = true;
                // 0.95 (regola errore_095, porte 2 e 3): un civile che la terra credeva l'intruso. Nesso se l'intruso che aspettava era il Prizrak
                if (regole_.errore_095 && reazione_)
                    for (const ReazioneAerea::Creduta& q : reazione_->credute())
                        if (q.patto && q.id_vero == id)
                            registra_civile(id, e.categoria == CategoriaNato::caccia ? ChiSpara::caccia_patto : ChiSpara::difesa_patto, q.porta, caduto, e.arma, e.chi, q.nesso,
                                            q.nesso ? "la terra aspettava la nostra traccia e ha dato la sua identità a quell'eco" : "la terra aspettava un altro intruso: nessun nesso con noi");
                break;
            }
    } else if (const auto ap = std::find_if(intrusi_prova_.begin(), intrusi_prova_.end(), [id](const IntrusoProva& q) { return q.id == id; }); ap != intrusi_prova_.end()) {
        chi = "aereo NATO di prova";
        if (abbattuto) intrusi_prova_.erase(ap), caduto = true;
    } else {
        nato_aereo_colpito(id, abbattuto, chi, caduto);
    }
    if (chi.empty()) chi = "un aereo della NATO";
    if (nostro) {
        // 0.98 (E6): uno dei nostri, rientrando fuori dal corridoio col risponditore muto. Non è una prova per la NATO: è il prezzo dell'operazione
        // 0.101 (regola fronte_101): fuori dal corridoio, col risponditore muto o no
        std::string come = "fuori dal corridoio col risponditore muto";
        if (fronte_101_acceso() && id >= 1000)
            for (const auto& vc : calendario_->voli())
                if (1000 + vc.coda == id) come = rientro_101(vc, t_s).muto ? "fuori dal corridoio col risponditore muto" : "fuori dal corridoio, col Parol' che risponde";
        ++fuoco_amico_;
        if (caduto) {
            effetti_.esplosione(e.x, e.y, e.z, 14.0, false);
            rottami_aerei_.push_back({static_cast<float>(e.x), static_cast<float>(e.y)});
            ++patto_abbattuti_, ++amici_abbattuti_;
        }
        nato_fatti_.push_back({t, e.chi + " con " + e.arma + ": " + chi + " dei nostri, " + come + ", " + (caduto ? "abbattuto" : "colpito") + " (fuoco amico)"});
        fatti_cielo_.push_back({FattoCielo::Tipo::caccia, t, e.chi, chi + (caduto ? ": abbattuto dalle difese amiche al rientro" : ": colpito dalle difese amiche al rientro"), id});
        annota("FUOCO AMICO: " + std::string(caduto ? "ABBATTUTO " : "COLPITO ") + chi);
        return;
    }
    if (caduto) {
        effetti_.esplosione(e.x, e.y, e.z, 14.0, false);
        rottami_aerei_.push_back({static_cast<float>(e.x), static_cast<float>(e.y)});
        ++patto_abbattuti_;
    }
    const std::string riga = e.chi + " con " + e.arma + ": " + chi + (caduto ? " abbattuto" : " danneggiato") + ", scoppio a " + numero(e.distanza, 0) + " m";
    nato_fatti_.push_back({t, riga});
    fatti_cielo_.push_back({FattoCielo::Tipo::caccia, t, e.chi, chi + (caduto ? ": abbattuto dalle difese del Patto" : ": colpito dalle difese del Patto"), id});
    annota("DIFESE DEL PATTO: " + std::string(caduto ? "ABBATTUTO " : "COLPITO ") + chi);
    // un aereo della NATO abbattuto a est è un fatto che tutti vedono: per la NATO è una prova, e la tensione la fa il resto del gioco
    prove_.aggiungi(caduto ? 8 : 6, ParteProva::nato, t, "patto:nato:" + chi, chi + (caduto ? " abbattuto oltre il confine dalle difese del Patto" : " colpito oltre il confine dalle difese del Patto"));
}

// Gli eventi d'un motore del Patto: `intruso` 0 per quello che guarda il Prizrak, se no l'id dell'aereo NATO
void VoloProva::esiti_patto(DifesaPatto& dp, int intruso) {
    const double t = tempo();
    // la catena: quel che il pilota non vede, e il debriefing racconta
    for (const FattoPatto& f : dp.catena().fatti()) {
        nato_fatti_.push_back({t, f.testo});
        if (intruso != 0) continue;
        switch (f.tipo) {
            case TipoFattoPatto::rdt_chiede: prove_.aggiungi(2, ParteProva::patto, t, "est_catena:rdt:" + f.chi, f.chi + " ha chiesto a Wünsdorf d'una traccia che non conosce"); break;
            case TipoFattoPatto::fuori_piano: prove_.aggiungi(3, ParteProva::patto, t, "est_catena:ignota", "una traccia ignota fuori dal piano dei voli, sui quadri dei nostri"); break;
            case TipoFattoPatto::soccorso: prove_.aggiungi(4, ParteProva::patto, t, "est_catena:soccorso", "Wünsdorf ha avviato il soccorso per un aereo in PERICOLO"); break;
            case TipoFattoPatto::a_vista_si: annota("A TERRA CI HANNO PRESI PER NEMICI"); break;
            default: break;
        }
        // 0.89: chi l'ha visto a occhio (le armi a vista: lo vedono, non lo riconoscono), la parola d'ordine del risponditore
        if (regole_.firma_089 && (f.tipo == TipoFattoPatto::a_vista_si || f.tipo == TipoFattoPatto::a_vista_no)) firma_avvistamento(t, f.chi, 3, "a vista", 0.0);
        if (regole_.firma_089 && (f.tipo == TipoFattoPatto::iff_risposta || f.tipo == TipoFattoPatto::soccorso)) firma_arreso(t, protezione_patto().iff_pericolo ? "IFF PERICOLO" : "il Parol' ha risposto");
    }
    dp.catena().fatti().clear();
    if (intruso == 0) {
        // ogni risposta del Parol' è un'emissione: chi ascolta dall'altra parte, entro 150 km dal confine, la conta (come il lampo: STIMA)
        if (const int n = dp.catena().risposte_iff(); n > patto_risposte_) {
            patto_risposte_ = n;
            if (calendario_) {
                constexpr double ASCOLTO_M = 150000.0;
                const auto& s = aereo_.stato();
                bool sentito = !calendario_->a_est(s.x, s.y);
                for (int a = 0; a < 8 && !sentito; ++a) sentito = !calendario_->a_est(s.x + std::sin(a * 0.7854) * ASCOLTO_M, s.y + std::cos(a * 0.7854) * ASCOLTO_M);
                if (sentito) prove_.aggiungi(3, ParteProva::nato, t, "elint:parol", "risposte d'un transponder Parol', da oltre il confine");
            }
        }
    }
    ArmiNato& a = dp.armi();
    for (const EventoNato& e : a.eventi()) {
        switch (e.tipo) {
            case TipoEventoNato::lancio:
                for (int i = 0; i < 4; ++i) effetti_.scia(e.x + i * 1.5, e.y, e.z + 1.0);
                suono_a("esplosione_grande", e.x, e.y, e.z, 2000.0, 0.8);
                lampo(e.x, e.y, e.z, 1200.0, 12.0, 0.8);
                if (intruso == 0) {
                    if (regole_.firma_089) firma_sparato(t, e.chi);
                    annota("LANCIO " + e.arma + " DA " + e.chi);
                    if (patto_causa_.empty()) patto_causa_ = dp.catena().causa();
                    prove_.aggiungi(6, ParteProva::patto, t, "spari:patto:" + e.chi, e.chi + " ha lanciato su un aereo che non conosceva");
                }
                nato_fatti_.push_back({t, e.chi + " lancia un " + e.arma + " da " + numero(e.distanza / 1000.0, 1) + " km: " + e.perche});
                break;
            case TipoEventoNato::raffica:
                effetti_.fiamma(e.x, e.y, e.z);
                suono_a("esplosione", e.x, e.y, e.z, 800.0, 0.4);
                if (intruso == 0) {
                    if (regole_.firma_089) firma_sparato(t, e.chi);
                    annota("FUOCO DA " + e.chi + " · " + e.arma);
                    if (patto_causa_.empty()) patto_causa_ = dp.catena().causa();
                    prove_.aggiungi(6, ParteProva::patto, t, "spari:patto:" + e.chi, e.chi + " ha aperto il fuoco su un aereo che non conosceva");
                }
                nato_fatti_.push_back({t, e.chi + " apre il fuoco con " + e.arma + " da " + numero(e.distanza / 1000.0, 1) + " km: " + e.perche});
                break;
            case TipoEventoNato::scoppio:
                effetti_.esplosione(e.x, e.y, e.z, 6.0, false);
                suono_a("esplosione", e.x, e.y, e.z, 2000.0, 0.9);
                lampo(e.x, e.y, e.z, 1200.0, 10.0, 0.25);
                if (e.terzo != 0)   // 0.95 (porta 1): un civile preso al posto del bersaglio. Nesso se il bersaglio era il Prizrak
                    esito_su_civile(e.terzo, e, a.arma_per_nome(e.arma), e.categoria == CategoriaNato::caccia ? ChiSpara::caccia_patto : ChiSpara::difesa_patto, 1, intruso == 0,
                                    intruso == 0 ? "l'arma era partita contro di noi e ha preso l'eco o la sorgente più grossa vicino a noi" : "l'arma era partita contro un altro aereo: nessun nesso con noi");
                else if (intruso != 0) patto_esito_intruso(intruso, e, a.arma_per_nome(e.arma));
                else if (e.distanza < 1000.0) annota("SCOPPIO " + e.arma + " A " + numero(e.distanza, 0) + " M");
                break;
            case TipoEventoNato::eco_terzo:
                nato_fatti_.push_back({t, e.chi + ": " + e.arma + ", " + e.perche});
                porte_viste_.push_back("Porta 1 (" + d_ora(t) + "): " + e.chi + ", " + e.arma + ": " + e.perche + ".");
                break;
            case TipoEventoNato::colpo_proietto:
                effetti_.esplosione(e.x, e.y, e.z, 1.5, false);
                if (e.terzo != 0) {   // 0.100 (porta 1 delle armi a canna): un civile sulla linea di tiro. Nesso se la raffica era per il Prizrak
                    esito_canna_su_civile(e.terzo, e, a.arma_per_nome(e.arma), e.categoria == CategoriaNato::caccia ? ChiSpara::caccia_patto : ChiSpara::difesa_patto, intruso == 0,
                                          intruso == 0 ? "la raffica era diretta a noi e un colpo ha preso un aereo che stava sulla linea di tiro"
                                                       : "la raffica era diretta a un altro aereo: nessun nesso con noi");
                } else if (intruso != 0) {
                    std::string chi;
                    bool caduto = false;
                    if (intruso < 1000) nato_aereo_colpito(intruso, false, chi, caduto);
                }
                break;
            case TipoEventoNato::abbattuto:
                if (intruso != 0) break;
                if (regole_.danni >= 1) {
                    annota("TI AVREBBERO ABBATTUTO");
                    break;
                }
                abbattuto_ = schianto_ = true;
                ekran_ = "ABBATTUTO";
                annota("ABBATTUTO DAI NOSTRI: " + e.arma + " · " + e.chi);
                segna("ABBATTUTO");
                nato_fatti_.push_back({t, "abbattuto dai nostri: " + e.chi + " con " + e.arma + ": " + e.perche});
                // un aereo segreto abbattuto in casa lascia rottami e domande (07 §6, nodo 84): a est li raccolgono i nostri, ma qualcuno li vede
                prove_.aggiungi(7, ParteProva::patto, t, "rottami:patto", "i rottami d'un aereo che non è in nessun libro, abbattuto dalle difese amiche");
                break;
            case TipoEventoNato::danneggiato: {
                if (intruso != 0 || regole_.danni >= 2) break;
                ++danni_;
                const int prima = sistemi_.colpi();
                if (e.colpi >= 0 && static_cast<std::size_t>(e.colpi) < a.colpi_prizrak().size()) colpi_prizrak(a.colpi_prizrak()[static_cast<std::size_t>(e.colpi)]);
                else sistemi_.scoppio(std::max(e.distanza, 5.0), aereo_);
                if (regole_.guasti_avionica) {
                    avionica_.colpi(sistemi_.colpi() - prima);
                    radio_colpi(sistemi_.colpi() - prima);
                    if (radar_c_e()) radar_colpi(sistemi_.colpi() - prima);
                    configurazione_colpi(sistemi_.colpi() - prima);
                }
                struttura_colpi(sistemi_.colpi() - prima);
                annota("COLPITI DAI NOSTRI: " + e.arma + " · " + e.chi);
                break;
            }
            case TipoEventoNato::mancato:
                if (intruso == 0 && e.distanza < 3000.0) annota(e.arma + ": " + (e.perche.empty() ? std::string("mancato") : e.perche));
                break;
            case TipoEventoNato::riferito:
                // lo tiene e non spara: per la catena è una traccia in più sui quadri dei nostri
                if (intruso == 0) prove_.aggiungi(e.categoria == CategoriaNato::sam ? 3 : 1, ParteProva::patto, t, std::string(e.categoria == CategoriaNato::sam ? "est_radar:" : "est_occhi:") + e.chi, e.chi + " lo tiene e non spara");
                // nel racconto una volta per reparto e per motivo: chi lo tiene per dieci minuti non lo ripete ogni minuto
                if (const std::string chiave = e.chi + "|" + e.perche + (intruso == 0 ? "" : "|nato"); std::find(patto_riferiti_.begin(), patto_riferiti_.end(), chiave) == patto_riferiti_.end()) {
                    patto_riferiti_.push_back(chiave);
                    nato_fatti_.push_back({t, e.chi + (intruso == 0 ? " lo tiene a " : " tiene l'aereo della NATO a ") + numero(e.distanza / 1000.0, 1) + " km e non spara: " + e.perche});
                }
                break;
            case TipoEventoNato::a_secco: nato_fatti_.push_back({t, e.chi + ": " + e.perche}); break;
            case TipoEventoNato::guida_persa: nato_fatti_.push_back({t, e.arma + " di " + e.chi + ": " + e.perche}); break;
            case TipoEventoNato::sedotto:
                if (intruso == 0) ++rapporto_cm_.sedotti;
                nato_fatti_.push_back({t, e.arma + " di " + e.chi + ": " + e.perche + ", a " + numero(e.distanza, 0) + " m"});
                break;
            default: break;
        }
    }
    a.eventi().clear();
    for (const MissileNato& q : a.missili()) {
        double combustione = 0.0;
        for (const auto& f : q.d->fasi) combustione += f.durata;
        if (q.o.t - q.d->ritardo_accensione < combustione) {
            effetti_.fiamma(q.o.x, q.o.y, q.o.z);
            if (passi_ % 2 == 0 && q.d->fumo != "ridotto") effetti_.scia(q.o.x, q.o.y, q.o.z);
        }
    }
    for (const auto& c : a.proietti().colpi())
        if ((passi_ + c.id) % 3 == 0 && c.t < 3.0) effetti_.fiamma(c.x, c.y, c.z);
}

// Per il debriefing: che cosa non ha funzionato nella protezione, quando i nostri hanno sparato
std::string VoloProva::riga_patto() const {
    if (!patto_ || patto_->armi().fuoco().empty()) return {};
    return "Fuoco amico: la protezione non ha funzionato. " + (patto_causa_.empty() ? std::string("Causa non registrata") : "Che cosa è mancato: " + patto_causa_) + ".";
}

std::uint64_t VoloProva::impronta_patto() const { return (patto_ ? patto_->impronta() : 0u) ^ (patto_nato_ ? patto_nato_->impronta() * 31u : 0u); }

}  // namespace prizrak
