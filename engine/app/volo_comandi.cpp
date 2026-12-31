// Tutto il cockpit col mouse (nodo 44): che cosa fa ogni comando di Cockpit::elementi(), che cosa dice il suo aiuto, che cosa segna ogni strumento.
// Il clic è sul nastro, quindi nel replay si rifà uguale. Chi non ha ancora un sistema dietro si muove e lo dice: non finge
#include <numbers>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
using T = Cockpit::TipoElemento;

// Le frasi dei comandi senza sistema: si muovono, e dicono perché non succede niente
constexpr const char* NON_COLLEGATO = " NON COLLEGATO: ";
constexpr double BARICENTRO_LIMITE_M = 0.15;   // la spia BARIC. si spegne oltre questo spostamento: STIMA

std::string due_cifre(int a, int b) {
    char q[16];
    std::snprintf(q, sizeof q, "%02d:%02d", a, b);
    return q;
}
}  // namespace

void VoloProva::azzera_comandi() {
    posizioni_.clear();
    for (const auto& e : Cockpit::elementi())
        if (e.posizioni > 0) posizioni_[std::string(e.id)] = e.iniziale;
    ppr_ = 24, ppi_ = 18, iff_codice_ = 017, crono_modo_ = 0;
    carrello_giu_ = manetta_presa_ = baie_chi_ = false;
    auth_giorno_ = -2;
    auth_prepara();
    struttura_regole();
    conf_struttura_ = false;
    struttura_schegge_ = 0;
    detriti_.clear();
    detriti_contati_ = 0;
    suoni_attesi_.clear();
    gamba_muove_ = false;
    flap_prima_ = freno_prima_ = 0.0;
    flap_fermo_ = freno_fermo_ = true;
    blocco_aperto_ = false;
    blocco_foglio_ = 0;
    spunte_.fill(false);
    if (vie_sicure_.empty()) carica_vie_sicure();
    conf_ = Configurazione(conf_.dati());
    aereo_.contributo({});
    flap_tacca_ = conf_schegge_ = 0;
    freno_fisso_ = false;
    radio_guasto_ = radio_schegge_ = 0;
    premuto_fino_ = lettura_fino_ = trasmette_fino_ = crono_da_ = crono_a_ = 0;
    lettura_id_.clear();
}

void VoloProva::riempi_comandi(StrumentiVolo& s) const {
    s.posizioni = &posizioni_;
    s.ppr = ppr_, s.ppi = ppi_;
    s.avviso_lancio = avviso_lancio() && passi_ / 15 % 2 == 0;   // 0.83: la spia ПУСК lampeggia
    s.disturbo_emette = cm_attive() && cm_.emette();
    s.disturbo_pronto = cm_attive() && (cm_.stato_disturbo() == StatoDisturbo::attesa || cm_.stato_disturbo() == StatoDisturbo::emette);
    s.carrello_giu = carrello_giu_;
    s.o2_bar = o2_bar_;
    s.o2_flusso = o2_passa() && std::fmod(static_cast<double>(passi_) / 60.0, 4.0 - 2.0 * std::clamp((aereo_.nz() - 1.5) / 5.0, 0.0, 1.0)) < 1.2;
    for (int i = 0; i < 3; ++i) {
        s.carrello_in_moto = s.carrello_in_moto || conf_.gamba_in_moto(i);
        s.gamba_verde[i] = conf_.gamba_bloccata_giu(i);
        s.gamba_rossa[i] = conf_.gamba_in_moto(i) || conf_.stato_gamba(i) == StatoGamba::incastrata || conf_.stato_gamba(i) == StatoGamba::pendente || conf_.stato_gamba(i) == StatoGamba::strappata;
    }
    s.flap_tacca = flap_tacca_;
    s.flap_gradi = (conf_.flap(0) + conf_.flap(1)) / 2.0;
    s.aerofreno_aperto = conf_.aerofreno() > 1.0;
    s.aut_richiesta = auth_.in_richiesta();
    s.aut_ok = auth_.riconosciuto(static_cast<double>(passi_) / 60.0);
    s.generatore[0] = avionica_.inserito(Avionica::gen1), s.generatore[1] = avionica_.inserito(Avionica::gen2);
    s.batteria = avionica_.batteria_inserita();
    s.volt = avionica_.bus() ? "27 V" : avionica_.su_batteria() ? "24 V" : "0 V";
    s.relyef = avionica_.inserito(Avionica::relyef);
    s.radar_modo = rm_posizione();
    static constexpr const char* NOMI_RADAR[7] = {"SPE", "GOT", "MET", "RID", "KON", "ZEM", "SNO"};
    s.radar_nome = NOMI_RADAR[std::clamp(s.radar_modo, 0, 6)];
    s.radar_stretto = rm_stretto_ ? 1 : 0;
    s.radar_emette = radar_meteo_emette() || radar_bordo_emette();   // 0.80: la spia è anche del radar aria-aria
    s.termico = canale_ir();
    s.sensore_caldo = laser_ || calore_s_ > 0.0;
    s.sensore_raffr = laser_ ? "LASER " + numero(LASER_MAX_S - calore_s_, 0) : calore_s_ > 0.0 ? "RAFFR. " + numero(calore_s_, 0) : "FREDDO";
    s.accensione = sistemi_.motore(0).riaccensione_s >= 0.0 || sistemi_.motore(1).riaccensione_s >= 0.0;
    s.trasmette = passi_ < trasmette_fino_;
    for (int i = 0; i < 4; ++i) s.pompa_spenta[i] = sistemi_.pompa_spenta(i);
    // la radio: il canale dal selettore, la frequenza ne segue
    char q[32];
    s.radio_riga = radio_riga();
    s.soccorso_due = !regole_.radio_0843;
    std::snprintf(q, sizeof q, "COD %02o", static_cast<unsigned>(iff_codice_));
    s.iff_riga = q;
    const int sec = static_cast<int>(passi_ / 60);
    s.nastro = "NASTRO " + due_cifre(sec / 60, sec % 60);
    // il calcolatore: il prossimo punto, e con che cosa sa dove si è. La deriva vera non la sa: se la sapesse, la correggerebbe
    s.nav_riga[0] = "NESSUN PUNTO";
    if (const auto guida = punto_guida()) {
        const auto& p = *guida;
        const auto& a = aereo_.stato();
        const double d = std::hypot(p.x - a.x, p.y - a.y), v = std::max(a.u, 1.0);
        const int t = static_cast<int>(d / v);
        s.nav_riga[0] = "PR " + p.nome + "  " + numero(d / 1000.0, 1) + " KM  " + due_cifre(std::min(t / 60, 99), t % 60);
    }
    for (int i = 0; i < 2; ++i) s.olio[i] = std::clamp(sistemi_.olio(i), 0.0, 1.0);
    const ModoSau modo = aereo_.modo_sau();
    s.sau_orizzonte = modo == ModoSau::orizzonte, s.sau_quota = modo == ModoSau::quota, s.sau_rotta = modo == ModoSau::rotta, s.sau_suolo = suolo_attivo_;
    static constexpr const char* NOMI_SAU[5] = {"SPENTO", "ORIZZONTE", "QUOTA", "CIRCUITAZIONE", "ROTTA"};
    s.sau_nome = suolo_attivo_ ? "SUOLO" : ippodromo_.attivo ? "IPPODROMO" : NOMI_SAU[static_cast<int>(modo)];
    s.baricentro_ok = std::abs(sistemi_.dx_baricentro()) < BARICENTRO_LIMITE_M;
    s.nav_riga[1] = avionica_.nav_persa() ? "NAV PERSA" : avionica_.nav_a_stima() ? "NAV A STIMA" : avionica_.allineamento_perso() ? "NAV NON ALLINEATA" : "NAV INERZIALE";
}

void VoloProva::imposta_regole(const RegoleVolo& r) {
    regole_ = r;
    if (kab_073_) {
        kab_ = r.balistica_073 ? kab_073_.get() : kab_072_.get();
        kab_prudente_ = r.balistica_073 ? prudente_073_.get() : prudente_072_.get();
    }
    aereo_.regole_fisica(r.spinta, r.resistenza, r.consumo, r.nz_max, r.alfa_max);
    firma_.prima_riga(r.correzioni_0727);
    scegli_lotti();   // 1.16.0: la regola può accenderli o spegnerli
}

void VoloProva::grafica(const OpzioniGrafica& g) {
    grafica_ = g;
    if (resa_) resa_->pixel_per_cella = g.pixel_per_cella;
    if (mondo_) mondo_->dettaglio(g.dettaglio_mondo);
}

void VoloProva::non_collegato(const std::string& cosa) { annota(cosa + ": NON COLLEGATO"); }

int VoloProva::pannello(std::string_view id, int se_manca) const {
    const auto it = posizioni_.find(id);
    return it == posizioni_.end() ? se_manca : it->second;
}

bool VoloProva::registratore_acceso() const { return !regole_.comandi_cabina || pannello("reg", 1) != 0; }

bool VoloProva::rientro_base() const { return regole_.comandi_cabina && pannello("nav_modo") == 2 && !pista_sosna().nome.empty(); }

std::optional<VoloProva::Punto> VoloProva::punto_guida() const {
    if (rientro_base()) {
        const PistaGuida b = pista_sosna();
        return Punto{"RIT", b.x, b.y, -1.0, -2};
    }
    if (prossimo_ >= 0 && prossimo_ < static_cast<int>(rotta_.size())) return rotta_[static_cast<std::size_t>(prossimo_)];
    return std::nullopt;
}

void VoloProva::lancio_contromisure(bool chaff, bool bengala) {
    static constexpr int SALVE[4] = {1, 2, 4, 8};
    const int n = SALVE[std::clamp(strumenti().posizione("salva"), 0, 3)];
    if (cm_attive()) {   // 0.83: le cartucce escono davvero (volo_contromisure.cpp)
        cm_salva(chaff, bengala, n);
        return;
    }
    if (chaff) ppr_ = std::max(ppr_ - n, 0);
    if (bengala) ppi_ = std::max(ppi_ - n, 0);
    annota("CONTROMISURE: PPR " + std::to_string(ppr_) + ", PPI " + std::to_string(ppi_) + ". I MISSILI NON LE SENTONO ANCORA");
}

void VoloProva::passo_configurazione(const ComandiBanco& c, double dt) {
    if (c.carrello) {
        if (carrello_giu_ && aereo_.a_terra()) {
            annota("CARRELLO: LA LEVA NON VA, C'È PESO SULLE RUOTE");
        } else {
            carrello_giu_ = !carrello_giu_;
            annota(carrello_giu_ ? "CARRELLO: LEVA GIÙ" : "CARRELLO: LEVA SU");
        }
    }
    const int ultima = static_cast<int>(conf_.dati().flap_tacche.size()) - 1;
    if (c.flap_giu && flap_tacca_ < ultima) ++flap_tacca_;
    if (c.flap_su && flap_tacca_ > 0) --flap_tacca_;
    if (const auto it = posizioni_.find("flap"); it != posizioni_.end()) it->second = flap_tacca_;
    ComandiConfigurazione cc;
    cc.flap_tacca = flap_tacca_;
    cc.aerofreno = c.aerofreno || freno_fisso_;
    cc.carrello_giu = carrello_giu_;
    AriaConfigurazione a;
    const double ias = aereo_.velocita_indicata();
    a.ias_kmh = ias * 3.6, a.q = 0.5 * 1.225 * ias * ias, a.mach = aereo_.mach(), a.alfa = aereo_.alfa(), a.nz = aereo_.nz(), a.massa = aereo_.massa();
    a.t = static_cast<double>(passi_) / 60.0;
    a.impianti = aereo_.impianti_idraulici();
    a.corrente = avionica_.bus();
    if (c.carrello_emergenza) {
        const std::uint64_t z = ((difesa_ ? difesa_->seme() : 1986) ^ (0x5EEDull << 20) ^ static_cast<std::uint64_t>(conf_.tentativi_emergenza() + 1)) * 0x9E3779B97F4A7C15ull;
        const auto u = [&](int k) { return static_cast<double>(((z >> (k * 8)) ^ (z >> 40)) & 0xFFFFFF) * 0x1.0p-24; };
        conf_.emergenza(a, {u(0), u(1), u(2)});
    }
    conf_.passo(cc, a, dt);
    if (conf_.idraulica_ceduta()) {
        conf_.idraulica_ceduta() = false;
        if (!sistemi_.idraulica_toccata(0)) annota("IDRAULICA 1: IL CARRELLO L'HA ROTTA, PERDE");
        sistemi_.fora_idraulica(0);
    }
    for (const std::string& f : conf_.fatti()) annota(f);
    conf_.fatti().clear();
    // un pezzo caduto, di qua o di là: è una prova per chi lo trova. Il caso peggiore (dossier 24 §C)
    for (; conf_.pezzi_caduti() > 0; --conf_.pezzi_caduti()) lascia_pezzo(60.0, false);
}

void VoloProva::suono_a(const char* id, double x, double y, double z, double vicino_m, double guadagno) {
    // Dov'è e quanto è lontano: cala col rapporto, arriva tardi, a destra o a sinistra di dove guardi. Da dentro si sentono i bassi
    const auto& s = aereo_.stato();
    const double dx = x - s.x, dy = y - s.y, d = std::hypot(dx, dy, z - s.z);
    const double g = guadagno * std::min(1.0, vicino_m / std::max(d, 1.0));
    if (g < 0.01) return;
    const double p = aereo_.prua() * std::numbers::pi / 180.0;
    const bool cabina = vista_ != "esterna" && vista_ != "divina";
    EventoSuono e;
    e.id = id;
    e.guadagno = g * (cabina ? 0.5 : 1.0);
    e.altezza = 1.0;
    e.pan = std::clamp((dx * std::cos(p) - dy * std::sin(p)) / std::max(d, 50.0), -1.0, 1.0) * 0.8;
    e.ovattato = cabina || d > 3000.0;
    suoni_in_viaggio_.push_back({static_cast<double>(passi_) / 60.0 + d / 340.0, e});
}

void VoloProva::mondo_che_si_sente() {
    // Una volta al secondo: chi passa vicino. Anche i voli hanno un'ombra sonora: entro 6 km, gli elicotteri 3
    const auto& s = aereo_.stato();
    double j = 0.0, r = 0.0;
    for (const Istanza& i : voli_istanze_) {
        const double d = std::hypot(i.x - s.x, i.y - s.y, i.z - s.z);
        const bool elicottero = i.modello && i.modello->nome.find("licott") != std::string::npos;
        if (elicottero) r = std::max(r, 1.0 - d / 3000.0);
        else j = std::max(j, 1.0 - d / 6000.0);
    }
    mondo_jet_ = std::clamp(j, 0.0, 1.0), mondo_rotore_ = std::clamp(r, 0.0, 1.0);
    double m = 0.0;
    if (colonne_) {
        const double t = static_cast<double>(passi_) / 60.0;
        const int n = static_cast<int>(colonne_->colonne().size());
        for (int i = 0; i < n; ++i) {
            const auto q = colonne_->testa(i, t);
            m = std::max(m, 1.0 - std::hypot(q[0] - s.x, q[1] - s.y, terreno_.quota(q[0], q[1]) - s.z) / 1500.0);
        }
    }
    mondo_cingoli_ = std::clamp(m, 0.0, 1.0);
    // la sirena: in guerra, sopra una città, bassi
    mondo_sirena_ = guerra_aperta_ && terreno_.suolo_a(s.x, s.y) == Suolo::abitato ? std::clamp(1.0 - (s.z - terreno_.quota(s.x, s.y)) / 1500.0, 0.0, 1.0) : 0.0;
}

void VoloProva::suoni_passo() {
    // Si sente quando comincia: il resto suona da sé per quel che dura
    bool gamba = false;
    for (int i = 0; i < 3; ++i) gamba = gamba || conf_.gamba_in_moto(i);
    if (passi_ % 60 == 17) mondo_che_si_sente();
    if (parte_a_terra_ && passi_ == 30) suono("tettuccio", 0.7);
    // il muro del suono, da fuori: chi è dentro non lo sente
    const bool oltre = aereo_.mach() >= 1.0;
    if (oltre != mach_prima_ && (vista_ == "esterna" || vista_ == "divina") && oltre) suono("boom", 0.9);
    mach_prima_ = oltre;
    if (gamba && !gamba_muove_) suono("carrello");
    gamba_muove_ = gamba;
    const double fl = conf_.flap(0) + conf_.flap(1);
    if (fl != flap_prima_ && flap_fermo_) suono("flap");
    flap_fermo_ = fl == flap_prima_;
    flap_prima_ = fl;
    const double af = conf_.aerofreno();
    if (af != freno_prima_ && freno_fermo_) suono("aerofreno", 0.7);
    freno_fermo_ = af == freno_prima_;
    freno_prima_ = af;
}

void VoloProva::suoni(StatoSuoni& s) {
    s.attivo = !schianto_;
    s.giri = aereo_.giri();
    s.postbruciatore = aereo_.postbruciatore();
    s.vento = std::clamp(aereo_.velocita_indicata() / 300.0, 0.0, 1.0);
    s.in_cabina = vista_ != "esterna" && vista_ != "divina";
    s.rotolamento = aereo_.a_terra() || aereo_.scafo_a_terra() ? std::clamp(aereo_.velocita_suolo() / 80.0, 0.0, 1.0) : 0.0;
    s.pioggia = std::clamp(meteo_ora_.pioggia_mm_h / 8.0, 0.0, 1.0);
    s.rotore = mondo_rotore_, s.jet = mondo_jet_, s.cingoli = mondo_cingoli_, s.sirena = mondo_sirena_;
    // quel che aspettava il suo tempo per arrivare: il suono non è la luce
    const double t = static_cast<double>(passi_) / 60.0;
    std::erase_if(suoni_in_viaggio_, [&](const std::pair<double, EventoSuono>& q) {
        if (q.first > t) return false;
        suoni_attesi_.push_back(q.second);
        return true;
    });
    s.respiro = regole_.fisiologia == 0 && corpo_.svenuto() ? 0.0 : std::clamp(std::max((aereo_.nz() - 1.5) / 5.0, corpo_.ipossia()), 0.0, 1.0);   // nella maschera: sotto carico si sente, ed è più svelto
    s.eventi.insert(s.eventi.end(), suoni_attesi_.begin(), suoni_attesi_.end());
    suoni_attesi_.clear();
    // L'SPO-15 in cuffia (0.72.4): due note per ogni radar che entra nell'elenco; agganciati, un trillo ogni mezzo secondo. La manopola è il volume, 0 lo
    // zittisce. Si sente solo: niente della simulazione. I toni veri non si sono trovati: PROPOSTA DI GIOCO
    if (difesa_ && avionica_.funziona(Avionica::spo15) && !schianto_) {
        bool nuovo = false, agganciato = false;
        std::vector<int> ora;
        for (const auto& c : difesa_->beryoza()) {
            ora.push_back(c.radar);
            nuovo = nuovo || std::find(spo_uditi_.begin(), spo_uditi_.end(), c.radar) == spo_uditi_.end();
            agganciato = agganciato || c.aggancio;
        }
        spo_uditi_ = std::move(ora);
        const double volume = std::clamp(pannello("spo_vol", 1), 0, 2) / 2.0;
        if (volume > 0.0 && agganciato && passi_ >= spo_tono_passo_) {
            s.eventi.push_back({"spo_aggancio", 0.7 * volume});
            spo_tono_passo_ = passi_ + 30;
        } else if (volume > 0.0 && nuovo && !agganciato) {
            s.eventi.push_back({"spo_scoperta", 0.6 * volume});
        }
        // 0.94 (regola civili_094; E10, dossier 23 §6.13): a ogni passata del radar meteo di un aereo di linea un tono basso, più piano: lo stesso
        // tono della scoperta, un'ottava sotto (PROPOSTA DI GIOCO: i toni veri non si sono trovati)
        std::vector<int> meteo;
        for (const LampoMeteo& l : lampi_radar_meteo()) meteo.push_back(l.volo);
        bool lampo = false;
        for (const int v : meteo) lampo = lampo || std::find(spo_meteo_uditi_.begin(), spo_meteo_uditi_.end(), v) == spo_meteo_uditi_.end();
        spo_meteo_uditi_ = std::move(meteo);
        if (volume > 0.0 && lampo && !agganciato) s.eventi.push_back({"spo_scoperta", 0.35 * volume, 0.5});
    } else {
        spo_uditi_.clear();
    }
    // la voce di bordo (0.76): un tocco di cicalino e la frase, se c'è il suo suono in data/suoni (voce_<frase>.wav; per ora nessuno: la frase si
    // legge sull'HUD). Un suono che manca il miscelatore lo salta
    if (voce_.detta() != voce_sentita_) {
        voce_sentita_ = voce_.detta();
        static constexpr const char* SUONI[] = {"voce_lancio_consentito", "voce_aggancio_perso", "voce_cannone_pausa", "voce_cannone_caldo", "voce_sportello_bloccato", "voce_acqua_finita", "voce_munizioni_quarto", "voce_radar_emette", "voce_lancio_visto"};
        const int f = voce_.adesso();
        if (f >= 0 && !schianto_) {
            s.eventi.push_back({"cicalino", 0.35});
            s.eventi.push_back({std::string(SUONI[f]), 0.8});
        }
    }
}

void VoloProva::struttura_regole() {
    // Il preset e la regolazione fine. L'indulgente non toglie la fisica: allarga i margini
    sistemi_.usa_stadi(regole_.motori_stadi);
    sistemi_.esplosione_una_volta(regole_.effetti_074);
    sistemi_.riempimento_090(regole_.rifornimento_090);
    RegoleStruttura r;
    r.attiva = regole_.struttura != 2 && regole_.danni != 2;
    r.u = regole_.resistenza_struttura * (regole_.struttura == 1 ? 1.85 / 1.60 : 1.0);
    r.cricca = regole_.velocita_cricche * (regole_.struttura == 1 ? 0.5 : 1.0);
    r.flutter = regole_.margine_flutter * (regole_.struttura == 1 ? 1.15 : 1.0);
    r.fatica = regole_.fatica;
    r.difetti = regole_.struttura == 0;
    struttura_ = Struttura(struttura_.dati(), difesa_ ? difesa_->seme() ^ (static_cast<std::uint64_t>(macchina_) << 32) : 1986);
    struttura_.regole(r);
    // un'età di partenza per ogni macchina nuova: dal seme, da 0,05 a 0,30 della vita. STIMA
    if (struttura_fatica_ <= 0.0) {
        const std::uint64_t z = ((difesa_ ? difesa_->seme() : 1986) ^ (static_cast<std::uint64_t>(macchina_ + 1) * 0xFA71CAull)) * 0x9E3779B97F4A7C15ull;
        struttura_fatica_ = 0.05 + 0.25 * static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24;
    }
    struttura_.azzera(struttura_fatica_);
    struttura_.riprendi(struttura_eredita_);
    aereo_.limite_massa(1e9);
}

void VoloProva::struttura_passo(double dt) {
    AriaStruttura a;
    const double ias = aereo_.velocita_indicata();
    // sul suolo il colpo lo prendono gambe e scafo, con le loro regole: non è il carico che l'ala conta
    a.nz = aereo_.a_terra() || aereo_.scafo_a_terra() ? 1.0 : aereo_.nz(), a.massa = aereo_.massa(), a.q = 0.5 * 1.225 * ias * ias, a.beta = aereo_.beta(), a.alfa = aereo_.alfa(), a.mach = aereo_.mach(), a.t = static_cast<double>(passi_) / 60.0;
    a.p = aereo_.stato().p;
    a.fuoco[0] = sistemi_.motore(0).fuoco || sistemi_.serbatoio_in_fiamme(), a.fuoco[1] = sistemi_.motore(1).fuoco || sistemi_.serbatoio_in_fiamme();
    struttura_.passo(a, dt);
    // la fusoliera: non c'è più un aereo
    if (struttura_.stadio(ZonaStruttura::fusoliera) == Stadio::ceduta && !schianto_) {
        const auto& q = aereo_.stato();
        effetti_.esplosione(q.x, q.y, q.z, 12.0, false);
        abbattuto_ = schianto_ = true;
    }
    // massa × n costante: da pesanti il comando di volo concede meno, in proporzione a quel che è regolato. Come la norma; col preset indistruttibile no
    const double m_d = struttura_.dati().massa_d;
    aereo_.limite_massa(struttura_.regole().attiva && a.massa > m_d ? aereo_.leggi().nz_max * m_d / a.massa : 1e9);
    ContributoAero c = conf_.contributo();
    struttura_.aggiungi_a(c);
    c.dx_cg += sistemi_.dx_baricentro();   // il carburante che non è dove doveva
    if (regole_.carico_075) c.dx_cg += dx_cg_carico_, c.dy_cg += dy_cg_carico_;   // il carico che non è quello di riferimento (0.75)
    // vicino al suolo l'ala porta di più: dossier 09 §1.7, 1,12 a ruote sulla pista. STIMA come cala
    if (regole_.ruote) {
        const auto& st = aereo_.stato();
        const double b = aereo_.dati().apertura, h = st.z - suolo_ruote(st.x, st.y) - (gamba_m() - 0.25);   // quanto sono alte le ruote
        if (h < b) c.effetto_suolo = 1.0 + 0.12 * std::pow(1.0 - std::max(h, 0.0) / b, 2.0);
    }
    // il paracadute: due vele da 25 m², D/q 35 m² (dossier 25 §B9), attaccate alla coda
    c.fx_q -= 35.0 * parac_f_;
    // 0.90: la sonda fuori, nel contributo del passo (docs/11 §5.1): a sonda dentro e sportello chiuso non si tocca niente
    if (regole_.rifornimento_090 && sonda_.cda_m2() > 0.0) c.dcd += sonda_.cda_m2() / aereo_.dati().superficie;
    aereo_.contributo(c);
    for (const std::string& f : struttura_.fatti()) annota(f);
    struttura_.fatti().clear();
    // un'ala che cede apre il serbatoio: la catena del dossier 16 §4.3
    if (struttura_.serbatoio_ala_rotto()) {
        struttura_.serbatoio_ala_rotto() = false;
        sistemi_.colpisci(SistemiAereo::Sistema::carburante, aereo_);
    }
    for (; struttura_.pezzi_caduti() > 0; --struttura_.pezzi_caduti()) {
        lascia_pezzo(300.0, true);
        // un pezzo davanti alla presa: pompaggio. Un caso su quattro: Novak
        const std::uint64_t z = ((difesa_ ? difesa_->seme() : 1986) ^ (static_cast<std::uint64_t>(++struttura_schegge_) << 40)) * 0x9E3779B97F4A7C15ull;
        if (static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24 < 0.25) sistemi_.ingerisci(static_cast<int>(z >> 12) & 1);
    }
    fumo_passo();
}

void VoloProva::lascia_pezzo(double kg, bool grande) {
    // quel che se ne va continua per la sua strada: la velocità dell'aereo, un po' di scarto, e l'aria che lo ferma in fretta. Niente a che vedere con un'arma: è un rottame
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const std::uint64_t z = ((difesa_ ? difesa_->seme() : 1986) ^ (static_cast<std::uint64_t>(detriti_contati_) << 44)) * 0xC2B2AE3D27D4EB4Full;
    const double u1 = static_cast<double>((z >> 8) & 0xFFFF) / 65535.0 - 0.5, u2 = static_cast<double>((z >> 24) & 0xFFFF) / 65535.0 - 0.5;
    Detrito d;
    d.x = s.x, d.y = s.y, d.z = s.z;
    d.vx = v[0] + u1 * 15.0, d.vy = v[1] + u2 * 15.0, d.vz = v[2];
    d.v_finale = grande ? 45.0 : 25.0;   // STIMA: un pannello piano plana, un pezzo di longherone no
    d.grande = grande;
    d.numero = ++detriti_contati_;
    detriti_.push_back(d);
    effetti_.esplosione(s.x, s.y, s.z, grande ? 3.0 : 1.5, false);
    annota(grande ? "UN PEZZO DI STRUTTURA SE NE VA" : "UN PEZZO SE NE VA");
    (void)kg;
}

void VoloProva::detriti_passo(double dt) {
    constexpr double G0 = 9.80665;
    for (Detrito& d : detriti_) {
        if (d.a_terra) continue;
        const double v = std::hypot(d.vx, d.vy, d.vz);
        const double k = G0 / (d.v_finale * d.v_finale);   // a v_finale resistenza e peso si pareggiano
        d.vx -= k * v * d.vx * dt, d.vy -= k * v * d.vy * dt, d.vz += (-G0 - k * v * d.vz) * dt;
        d.x += d.vx * dt, d.y += d.vy * dt, d.z += d.vz * dt;
        if (d.z <= terreno_.quota(d.x, d.y)) {
            d.z = terreno_.quota(d.x, d.y);
            d.a_terra = true;
            // chi lo trova è una prova: per chi ci sta sotto, dove è caduto davvero
            const bool est = calendario_ && calendario_->a_est(d.x, d.y);
            prove_.aggiungi(7, est ? ParteProva::patto : ParteProva::nato, static_cast<double>(passi_) / 60.0, std::string(est ? "est_" : "") + "frammenti:pezzo" + std::to_string(d.numero), "UN PEZZO DELL'AEREO, A TERRA");
            effetti_.esplosione(d.x, d.y, d.z, 1.5, true);
        }
    }
}

void VoloProva::fumo_passo() {
    // Il motore in fiamme e il carburante perso li disegna già il volo. Qui quel che è nuovo: il pompaggio che sputa, l'olio che fuma, il serbatoio che brucia. Solo da vedere
    if (passi_ % 6 != 0) return;
    const auto& s = aereo_.stato();
    for (int i = 0; i < 2; ++i) {
        const auto p = aereo_.verso_mondo({-10.0, i == 0 ? -0.8 : 0.8, 0.2});
        if (sistemi_.pompaggio(i)) effetti_.fiamma(s.x + p[0], s.y + p[1], s.z + p[2]);
        else if (sistemi_.olio_basso(i)) effetti_.scia(s.x + p[0], s.y + p[1], s.z + p[2]);
    }
    if (sistemi_.serbatoio_in_fiamme()) {
        effetti_.fiamma(s.x, s.y, s.z);
        effetti_.scia(s.x, s.y, s.z);
    }
}

void VoloProva::struttura_colpi(int quanti) {
    // Una scheggia su dodici lascia un segno nella struttura: STIMA, Novak dà le P(k/h) dei sistemi, non della cellula. Fare male quanto, dall'estrazione
    constexpr double P_ZONA = 1.0 / 12.0;
    for (int i = 0; i < quanti; ++i) {
        const std::uint64_t z = ((difesa_ ? difesa_->seme() : 1986) ^ (static_cast<std::uint64_t>(++struttura_schegge_) << 36)) * 0xC2B2AE3D27D4EB4Full;
        if (static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24 >= P_ZONA) continue;
        struttura_.colpo(static_cast<ZonaStruttura>((z >> 8) % N_ZONE_STRUTTURA), static_cast<double>((z >> 16) & 0xFFFFFF) * 0x1.0p-24);
    }
}

void VoloProva::configurazione_colpi(int quanti) {
    constexpr double P_COLPITA = 0.03;   // STIMA [B], come gli altri apparati: dossier 16 §4.2
    for (int i = 0; i < quanti; ++i) {
        const std::uint64_t z = ((difesa_ ? difesa_->seme() : 1986) ^ (static_cast<std::uint64_t>(++conf_schegge_) << 28)) * 0x9E3779B97F4A7C15ull;
        if (static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24 >= P_COLPITA) continue;
        conf_.colpo(static_cast<int>((z >> 8) % 6), static_cast<double>((z >> 16) & 0xFFFFFF) * 0x1.0p-24);
    }
}

unsigned VoloProva::firma_configurazione() const {
    unsigned m = 0;
    if (const int k = firma_.indice_configurazione("carrello"); k >= 0 && conf_.carrello_fuori()) m |= 1u << k;
    // tre gradini d'apertura. Strappato: il vano aperto, come il primo
    const double af = conf_.aerofreno();
    const char* gradino = af > 35.0 ? "aerofreno_3" : af > 20.0 ? "aerofreno_2" : af > 5.0 || conf_.aerofreno_strappato() ? "aerofreno_1" : nullptr;
    if (gradino)
        if (const int k = firma_.indice_configurazione(gradino); k >= 0) m |= 1u << k;
    if (const int k = firma_.indice_configurazione("flap"); k >= 0 && (conf_.flap(0) > 5.0 || conf_.flap(1) > 5.0)) m |= 1u << k;
    // 0.90 (docs/11 §5.2): la sonda fuori, e già lo sportello aperto con la sonda dentro
    if (const int k = firma_.indice_configurazione("sonda_fuori"); k >= 0 && regole_.rifornimento_090 && sonda_.aperta()) m |= 1u << k;
    // 0.91 (docs/11 §6.5): il cestello strappato rimasto sulla sonda, fino a terra
    if (const int k = firma_.indice_configurazione("cestello_sonda"); k >= 0 && regole_.rifornimento_091 && sonda_.cestello_sopra()) m |= 1u << k;
    // 1.2.0 (regola rakurs_106): le finestrelle del «Rakurs», aperte o in moto. Senza il contenitore restano chiuse
    if (const int k = firma_.indice_configurazione("finestrelle"); k >= 0 && rakurs_a_bordo() && rakurs_.finestrelle > 0.0) m |= 1u << k;
    return m;
}

void VoloProva::usa_comando_pannello(const Cockpit::ComandoPannello& p, ComandiBanco& c) {
    // quel che è uno strumento si legge: il valore esatto per qualche secondo
    if (p.tipo == T::strumento) {
        lettura_id_ = p.id;
        lettura_fino_ = passi_ + 360;
        premuto_r_ = p.r, premuto_fino_ = passi_ + 12;
        // dalle spie e dalla striscia si va dove se ne sa di più
        if (p.id == "ekran" || p.id == "pericolo" || p.id == "attenzione" || p.id == "carb_striscia") {
            pagina_[1] = STAT;
            mfd_attivo_ = 1;
        }
        if (p.id == "punto") {
            pagina_[0] = PIAN;
            mfd_attivo_ = 0;
        }
        return;
    }
    premuto_r_ = p.r, premuto_fino_ = passi_ + 12;
    // il clic che si sente, secondo che cos'è. Uno strumento si legge e non scatta; le manette scorrono
    if (p.id != "manetta") suono(p.tipo == T::leva ? "click_leva" : p.tipo == T::rotante ? "click_rotativo" : "click_tasto", 0.8);
    // chi tiene da solo la sua posizione
    for (const auto& e : Cockpit::elementi())
        if (e.id == p.id && e.posizioni > 0) {
            int& v = posizioni_[p.id];
            // 0.84.3: una leva con più di due posizioni (SOCCORSO) gira fra tutte a ogni clic; a regola spenta ha le due di prima
            if (e.tipo == T::leva && e.posizioni > 2) v = regole_.radio_0843 ? (v + 1) % e.posizioni : (v != 0 ? 0 : 1);
            else v = e.tipo == T::leva ? 1 - v : std::clamp(v + static_cast<int>(p.valore), 0, e.posizioni - 1);
            break;
        }
    const int verso = p.valore < 0.0 ? -1 : 1;
    const auto& id = p.id;
    // armamento e carrello
    if (id == "inserito") {
        armamento_ = !armamento_;
        annota(armamento_ ? "ARMAMENTO INSERITO" : "ARMAMENTO DISINSERITO");
    }
    if (id == "baie") {
        // apre o chiude, come B; chiuse a mano, il selettore sta su CHI
        c.baie = true;
        baie_chi_ = baie_aperte_;
    }
    if (id == "sportello") c.sportello = true;
    // 0.90: la leva della sonda e il faro (regola rifornimento_090; a regola spenta il posto è vuoto come prima e il clic non fa niente)
    if (id == "sonda" && regole_.rifornimento_090) c.sonda = true;
    if (id == "faro_sonda" && regole_.rifornimento_090) {
        faro_sonda_ = !faro_sonda_;
        annota(faro_sonda_ ? "FARO DELLA SONDA ACCESO" : "FARO DELLA SONDA SPENTO");
    }
    if (id == "carrello") c.carrello = true;
    if (id == "carr_em") c.carrello_emergenza = true;
    if (id == "aut_invia") c.autentica = true;
    if (id == "flap") {
        // la posizione l'ha messa la manopola: la leva la segue
        const int verso_flap = verso > 0 ? 1 : -1;
        if (verso_flap > 0) c.flap_giu = true; else c.flap_su = true;
    }
    if (id == "staz" && !regole_.aggancio_076) non_collegato("STAZIONE");   // dalla 0.76 sceglie la stazione: B1, B2, laterali, cannone
    if (id == "parac") c.paracadute = true;
    if (id == "getto" && regole_.carico_075 && baie_dati_) c.getto = true;   // sotto coperchio: due clic in 2 s
    else if (id == "getto") non_collegato("GETTO");
    // motori e carburante
    if (id == "mot1" || id == "mot2") sistemi_.interruttore_motore(id == "mot1" ? 0 : 1, aereo_);
    if (id == "est1" || id == "est2") sistemi_.scarica_estintore(id == "est1" ? 0 : 1, aereo_);
    if (id == "fermo_pc") c.volo.postbruciatore = true;
    if (id == "manetta") {
        c.volo.manetta_analogica = true;
        c.volo.manetta = p.valore;
        manetta_presa_ = true;
    }
    if (id == "avvio") {
        if (strumenti().posizione("pompa_acc") == 0) {
            annota("AVVIO: POMPA D'ACCENSIONE SPENTA");
        } else if (!aereo_.motore_acceso(0) || !aereo_.motore_acceso(1)) {
            sistemi_.interruttore_motore(aereo_.motore_acceso(0) ? 1 : 0, aereo_);
        } else {
            annota("AVVIO: I MOTORI SONO ACCESI");
        }
    }
    if (id.size() == 2 && id[0] == 'p' && id[1] >= '1' && id[1] <= '4') sistemi_.pompa(id[1] - '1', aereo_);
    if ((id == "seq_aut" || id == "seq_pompe") && !regole_.comandi_cabina) non_collegato("SEQUENZA");
    else if (id == "seq_aut" || id == "seq_pompe") {
        // due comandi per la stessa cosa, sui motori e sulle pompe: uno porta l'altro. La leva su è AUT, il selettore a sinistra
        const bool man = id == "seq_aut" ? pannello("seq_aut", 1) == 0 : pannello("seq_pompe") == 1;
        posizioni_["seq_aut"] = man ? 0 : 1, posizioni_["seq_pompe"] = man ? 1 : 0;
        sistemi_.sequenza_manuale(man);
    }
    // la cloche
    if (id == "cl_grilletto") c.sgancio = true;
    if (id == "cl_aggancio") c.aggancio = true;
    if (id == "cl_cursore") c.bersaglio = 1;
    if (id == "cl_compensa") annota(regole_.comandi_cabina ? "COMPENSATORE: I COMANDI ELETTRICI COMPENSANO DA SOLI" : "COMPENSATORE: NON COLLEGATO");
    if (id == "cl_ap" || id == "ap") aereo_.sau(ModoSau::spento);
    if (id == "cl_orizzonte") c.volo.orizzonte = true;
    // 1.8.0: i tasti del SAU sul quadro delle armi. La stessa strada dei tasti: quota tenuta, la rotta del piano, l'inseguimento del terreno
    if (id == "sau_quota") c.volo.quota = true;
    if (id == "sau_rotta") comando_rotta();
    if (id == "sau_suolo") comando_suolo();
    if (id == "cl_laser" || id == "las") c.laser = true;
    // i tasti sulle manette e le contromisure
    if (id == "man_radar" || id == "rad") rm_imposta(radar_meteo_emette() ? 1 : 2);
    if (id == "man_freno") {
        freno_fisso_ = !freno_fisso_;
        annota(freno_fisso_ ? "AEROFRENO: APERTO, RESTA COSÌ" : "AEROFRENO: CHIUSO");
    }
    if (id == "man_bengala") lancio_contromisure(false, true);
    if (id == "man_chaff") lancio_contromisure(true, false);
    if (id == "lancio") {
        if (cm_attive()) cm_programma();   // 0.83: parte il programma scelto, come col tasto (bit 60)
        else lancio_contromisure(true, true);
    }
    if (id == "man_radio") {
        // la leva SILENZIO alzata: il tasto non fa niente
        if (radio_silenzio()) annota("RADIO: SILENZIO INSERITO, IL TASTO NON EMETTE");
        else {
            trasmette_fino_ = passi_ + 120;
            ++tasti_emessi_;   // 0.91: ogni tasto che emette, per il giudizio degli esercizi
            // 0.84.3 (regola radio_0843): lo decide la leva SOCCORSO. Su trasmissione il tasto parla su 121,5, sempre, con la frase che la
            // situazione chiede (WILCO, CAN NOT, e in ogni altro caso MAYDAY); su ascolto o spenta parla sul canale scelto, sempre.
            // 0.84.2 (a regola spenta): con l'ascolto di soccorso inserito e un intercettore accanto risponde su 121,5; se no sul canale scelto
            const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
            if (!risposta_soccorso(t_s, static_cast<double>(passi_) / 60.0)) {
                // 0.88 (regola eventi_088): con un ordine del comando ricevuto e senza risposta, sul canale del comando, il tasto dice
                // «ricevuto, eseguo». Poi fa quello che ha sempre fatto: emette sul canale scelto, e chi è in frequenza lo sente
                // 0.91 (regola rifornimento_091): vicino alla cisterna, sul suo canale e senza un ordine a cui rispondere, la frase del rifornimento
                if (!ordine_risposta(static_cast<double>(passi_) / 60.0)) radio_rifornimento(static_cast<double>(passi_) / 60.0);
                radio_tasto(t_s, static_cast<double>(passi_) / 60.0);
            }
        }
    }
    if (id == "soccorso" && regole_.radio_0843) {
        // la leva dice dov'è: la posizione si legge sul pannello, e per quattro secondi anche sul vetro
        static constexpr const char* LUNGA[3] = {"SOCCORSO: SPENTO, IL 121,5 NON SI ASCOLTA", "SOCCORSO: ASCOLTO DEL 121,5, INSIEME AL CANALE SCELTO", "SOCCORSO: ASCOLTO E TRASMISSIONE, IL TASTO 5 PARLA SU 121,5"};
        static constexpr const char* CORTA[3] = {"SPENTO", "ASCOLTO", "TRASMISSIONE"};
        const int k = radio_leva_soccorso();
        annota(LUNGA[k], {"SOCCORSO 121,5:", CORTA[k]});
    }
    if (id == "man_campo") c.campo_ciclo = true;
    if (id == "localizz" && regole_.guidate_077) {
        // 0.77: il localizzatore, spento o su una o tutte e due le sottobande montate a terra
        const auto sb = sottobande_localizzatore(carico_montato_);
        const int k = localizzatore_acceso();
        annota(k == 0 ? std::string("LOCALIZZATORE: SPENTO") : "LOCALIZZATORE: " + (k == 3 ? "SOTTOBANDE " + sb[0] + " E " + sb[1] : "SOTTOBANDA " + sb[static_cast<std::size_t>(k - 1)]));
    } else if (cm_attive() && id == "progr") {
        const DatiProgramma& g = cm_.dati().programmi[static_cast<std::size_t>(programma_cm())];
        annota("PROGRAMMA " + std::to_string(programma_cm() + 1) + ": " + std::to_string(g.salve) + (g.salve == 1 ? " SALVA" : " SALVE OGNI " + numero(g.intervallo_s, 1) + " S") +
               (programma_cm() == 3 && cm_.dati().automatico ? ", E I BENGALA DA SÉ ALL'AVVISO DI LANCIO" : ""));
    } else if (cm_attive() && id == "disturbo") {
        static constexpr const char* D[3] = {"DISTURBO: SPENTO", "DISTURBO: ATTESA, SI SCALDA E NON EMETTE", "DISTURBO: INGANNO. RIPETE I RADAR DI TIRO IN BANDA: CHI ASCOLTA LO SENTE"};
        annota(D[std::clamp(pannello("disturbo"), 0, 2)]);
    } else if (id == "progr" || id == "disturbo" || id == "localizz") non_collegato(id == "progr" ? "PROGRAMMA" : id == "disturbo" ? "DISTURBO" : "LOCALIZZATORE");
    if (id == "spo_vol") {
        static constexpr const char* VOLUME[3] = {"SPO-15: VOLUME A ZERO, IN CUFFIA NON SI SENTE", "SPO-15: VOLUME A METÀ", "SPO-15: VOLUME AL MASSIMO"};
        annota(regole_.comandi_cabina ? VOLUME[std::clamp(pannello("spo_vol", 1), 0, 2)] : "VOLUME SPO-15: NON COLLEGATO");
    }
    // le luci
    if (id == "rossa") {
        cambia_luce_cabina();
        if (verso < 0) cambia_luce_cabina(), cambia_luce_cabina();
    }
    if (id == "navig") luci_nav_ = (luci_nav_ + verso + 3) % 3;
    if (id == "formaz") luci_formazione_ = !luci_formazione_;
    if (id == "uv") uv_ = (uv_ + verso + 4) % 4;
    // la navigazione
    if (id == "pr_piu") scegli_prossimo_selezionabile();
    if (id == "pr_meno" && !rotta_.empty()) {
        const int n = static_cast<int>(rotta_.size());
        selezionato_ = selezionato_ < 0 ? n - 1 : selezionato_ > prossimo_ ? selezionato_ - 1 : -1;
    }
    if (id == "fix") fix_navigazione();
    if (id == "corr") {
        pagina_[0] = NAV;
        mfd_attivo_ = 0;
    }
    if (id == "nav_modo" && !regole_.comandi_cabina) non_collegato("MODO DEL CALCOLATORE");
    else if (id == "nav_modo") {
        // RIT guida alla Sosna, NAV al prossimo punto; ATT come NAV: l'attacco sull'HUD lo decide il sistema d'arma. Il SAU in ROTTA cambia meta da sé
        rotta_diritta_ = rotta_abbandona_ = false;
        rotta_rientro_ = 0;
        rotta_rientro_id_ = -1;
        static constexpr const char* MODI[3] = {"CALCOLATORE: NAV, AL PROSSIMO PUNTO", "CALCOLATORE: ATT, AL PROSSIMO PUNTO", "CALCOLATORE: RIT, ALLA BASE"};
        const int m = std::clamp(pannello("nav_modo"), 0, 2);
        annota(m == 2 && !rientro_base() ? "CALCOLATORE: RIT, NESSUNA BASE NOSTRA NEL TEATRO" : MODI[m]);
    }
    // il radar
    if (id == "radar_modo") rm_imposta(std::clamp(rm_posizione() + verso, 0, 6));
    if (id == "settore") {
        rm_stretto_ = !rm_stretto_;
        for (auto& r : rm_eco_) r.fill(0);
    }
    if (id == "terreno") avionica_.interruttore(Avionica::relyef);
    if (id == "pot_rid" && radar_c_e()) annota(pannello("pot_rid") != 0 ? "POTENZA RIDOTTA: RADAR E RADAR METEO A UN TERZO" : "POTENZA PIENA");   // 0.80
    else if (id == "pot_rid") non_collegato("POTENZA RIDOTTA");
    if (id == "pul") comando_pul();   // 0.80: il radar aria-aria
    // 0.80.1: l'interruttore della griglia sull'unità dell'HUD passa dalla strada del tasto, bit 57. Luminosità e filtro (`hud_lum`, `hud_filtro`)
    // tengono da soli la loro posizione e li legge solo il disegno dell'HUD. Coi nastri di prima lì non c'era niente da premere: regola correzioni_0801
    if (id == "hud_setka" && regole_.correzioni_0801) c.griglia = true;
    if (id == "test") annota(avionica_.funziona(Avionica::spo15) ? "SPO-15: PROVA, SANO" : "SPO-15: PROVA, NON RISPONDE");
    // IFF e radio
    if (id == "iff_pericolo" && regole_.radar_080) comando_iff_pericolo();   // 0.80
    else if (id == "iff_pericolo") non_collegato("IFF PERICOLO");
    if (id == "iff_codice") iff_codice_ = (iff_codice_ + 1) % 64;
    // i sensori
    if (id == "torretta") c.torretta = true;
    if (id == "termico") {
        cambia_canale();
        if (!canale_ir() && canale_ == Canale::bl) cambia_canale();   // la leva è fra il termico e la TV: il canale BL dai tasti dell'MFD
    }
    if (id == "irst" && regole_.sensori_078 && sensori_dati_) annota(pannello("irst", 0) != 0 ? "IRST ACCESO: CERCA, NON EMETTE" : "IRST SPENTO");   // 0.78
    else if (id == "irst") non_collegato("IRST");
    // l'elettrico
    if (id == "gen1") avionica_.interruttore(Avionica::gen1);
    if (id == "gen2") avionica_.interruttore(Avionica::gen2);
    if (id == "batt") avionica_.interruttore_batteria();
    // ossigeno e pressurizzazione: li legge corpo_passo. Il vetro sente la temperatura, in passo_tempo
    // il registratore: la leva è l'interruttore; su, il nastro riparte se non è finito
    if (id == "reg" && !regole_.comandi_cabina) non_collegato("REGISTRATORE: IL NASTRO VA SEMPRE");
    else if (id == "reg" && !registratore_acceso()) {
        nastro_acceso_ = false;
        annota("REGISTRATORE SPENTO: NASTRO FERMO, NIENTE IMMAGINI");
    } else if (id == "reg") {
        nastro_acceso_ = nastro_s_ < NASTRO_MAX_S;
        annota(nastro_acceso_ ? "REGISTRATORE ACCESO: IL NASTRO GIRA" : "REGISTRATORE ACCESO: IL NASTRO È FINITO");
    }
    if (id == "segna" && !regole_.comandi_cabina) annota("SEGNO SUL NASTRO");
    else if (id == "segna") {
        segna("SEGNO");
        annota(nastro_acceso_ ? "SEGNO SUL NASTRO" : "SEGNO: IL NASTRO È FERMO");
    }
    // l'orologio: il cronometro parte, si ferma, si azzera
    if (id == "orologio") {
        crono_modo_ = (crono_modo_ + 1) % 3;
        if (crono_modo_ == 1) crono_da_ = passi_;
        if (crono_modo_ == 2) crono_a_ = passi_;
        lettura_id_ = "orologio";
        lettura_fino_ = passi_ + 360;
    }
    (void)NON_COLLEGATO;
}

std::string VoloProva::lettura(const std::string& id) const {
    const StrumentiVolo s = strumenti();
    const auto numeri = [](double v, int d = 0) { return numero(v, d); };
    if (id == "ekran") return s.ekran.empty() ? "EKRAN: NESSUN GUASTO. IL CLIC APRE LA PAGINA STAT" : "EKRAN: " + s.ekran + ". IL CLIC APRE LA PAGINA STAT";
    if (id == "punto") return "PROSSIMO PUNTO E SCARTO SUL PIANO: + IN RITARDO, - IN ANTICIPO. " + (s.punto.empty() ? std::string("NESSUN PUNTO") : s.punto);
    if (id == "pericolo") return std::string("PERICOLO: ") + (s.spia_pericolo ? "ACCESA, GUARDA LA PAGINA STAT" : "SPENTA");
    if (id == "attenzione") return std::string("ATTENZIONE: ") + (s.spia_attenzione ? "ACCESA, GUARDA LA PAGINA STAT" : "SPENTA");
    if (id == "carb_striscia") return "CARBURANTE " + numeri(s.carburante_kg) + " KG, CARTUCCE PPR " + std::to_string(s.ppr) + " E PPI " + std::to_string(s.ppi);
    if (id == "kpp" || id == "kpp_r") return "ORIZZONTE: BECCHEGGIO " + numeri(s.kpp_becc_deg, 1) + "°, ROLLIO " + numeri(s.kpp_rollio_deg, 1) + "°";
    if (id == "mach") return "MACH " + numeri(s.mach, 2);
    if (id == "g") return "ACCELEROMETRO " + numeri(s.nz, 1) + " G";
    if (id == "var") return "VARIOMETRO " + numeri(s.variometro_ms, 1) + " M/S";
    if (id == "vel" || id == "vel_r") return "VELOCITÀ INDICATA " + numeri(s.velocita_kmh) + " KM/H";
    if (id == "quota" || id == "quota_r") return "QUOTA " + numeri(s.quota_m) + " M";
    if (id == "rv") return "RADIOALTIMETRO " + numeri(s.quota_radar_m) + " M. FINO A 600 SULLA SCALA";
    if (id == "armi_display") return "NELLE BAIE: B1 " + std::to_string(s.armi_rimaste[0]) + ", B2 " + std::to_string(s.armi_rimaste[1]) + ". L'ASTERISCO È LA BAIA APERTA";
    if (id == "aut_spie") return s.aut_richiesta ? "CHIEDONO CHI SEI: LA SFIDA È SULL'HUD" : s.aut_ok ? "RICONOSCIUTO DAI NOSTRI" : "NESSUNO CHIEDE";
    if (id == "carrello_spie") return s.carrello_in_moto ? "CARRELLO IN MOTO: SPIE ROSSE" : s.carrello_giu ? "CARRELLO GIÙ E BLOCCATO: SPIE VERDI" : "CARRELLO SU: SPIE SPENTE";
    if (id == "giri") return "GIRI " + numeri(s.giri[0]) + " E " + numeri(s.giri[1]) + " %";
    if (id == "tgas") return "TEMPERATURA DEI GAS " + numeri(s.temperatura_gas[0]) + " E " + numeri(s.temperatura_gas[1]) + " °C. STIMA DAI GIRI";
    if (id == "idraulica") return "IDRAULICA " + numeri(s.idraulica_bar[0]) + " E " + numeri(s.idraulica_bar[1]) + " BAR";
    if (id.size() == 2 && id[0] == 't' && id[1] >= '0' && id[1] <= '4') {
        static constexpr const char* NOMI[5] = {"T0", "T1", "T2", "T3", "ALI"};
        const int i = id[1] - '0';
        return std::string("SERBATOIO ") + NOMI[i] + ": " + numeri(s.serbatoi_kg[i]) + " KG" + (sistemi_.serbatoio_isolato(i) ? ", CHIUSO" : "");
    }
    if (id == "olio") return "OLIO " + numeri(s.olio[0] * 100.0) + " E " + numeri(s.olio[1] * 100.0) + " %" + (s.olio[0] < 0.25 || s.olio[1] < 0.25 ? ": SOTTO UN QUARTO I CUSCINETTI SCALDANO" : "");
    if (id == "spie_pc") return std::string("POSTBRUCIATORE 1 ") + (s.postbruciatore[0] ? "ACCESO" : "SPENTO") + ", 2 " + (s.postbruciatore[1] ? "ACCESO" : "SPENTO");
    if (id == "spia_pompe") {
        std::string chiuse;
        for (int i = 0; i < 4; ++i)
            if (s.pompa_spenta[i]) chiuse += " T" + std::to_string(i);
        return chiuse.empty() ? "LE QUATTRO POMPE VANNO" : "POMPE SPENTE:" + chiuse;
    }
    if (id == "spia_gen") return std::string("GENERATORE 1 ") + (s.generatore[0] ? "INSERITO" : "STACCATO") + ", 2 " + (s.generatore[1] ? "INSERITO" : "STACCATO");
    if (id == "spia_batt") return std::string("BATTERIA ") + (s.batteria ? "INSERITA" : "STACCATA") + ", " + s.volt;
    if (id == "spia_flap") return s.flap_tacca > 0 ? "FLAP A " + numeri(s.flap_gradi) + "°" : std::string("FLAP SU");
    if (id == "spia_freno") return s.aerofreno_aperto ? "AEROFRENO APERTO" : "AEROFRENO CHIUSO";
    if (id == "carb_tot") return "CARBURANTE CHE ARRIVA AI MOTORI: " + numeri(s.carburante_kg) + " KG";
    if (id == "baricentro")
        return std::string(s.baricentro_ok ? "BARICENTRO IN LIMITE" : "BARICENTRO FUORI LIMITE: CHIUDI LE POMPE DEI SERBATOI DAVANTI O DIETRO") + ", " + numero(sistemi_.dx_baricentro() * 100.0, 0) + " CM. SEQUENZA " +
               (sistemi_.sequenza_manuale() ? "MANUALE" : "AUTOMATICA");
    if (id == "orologio") {
        const std::uint64_t fine = crono_modo_ == 2 ? crono_a_ : passi_;
        const int sec = crono_modo_ == 0 ? 0 : static_cast<int>((fine - crono_da_) / 60);
        return "ORA DI BORDO " + due_cifre(static_cast<int>(s.ore), static_cast<int>(s.minuti)) + ". CRONOMETRO " + due_cifre(sec / 60, sec % 60) + (crono_modo_ == 1 ? " IN MARCIA" : crono_modo_ == 2 ? " FERMO" : "") + ". IL CLIC: PARTE, SI FERMA, SI AZZERA";
    }
    if (id == "bussola") return "BUSSOLA " + numeri(s.bussola_deg) + "°";
    if (id == "cloche") return "LA CLOCHE SI MUOVE COL DESTRO TENUTO, O COI TASTI. I TASTI QUI SOPRA, E LE LORO TARGHE AI LATI, SI PREMONO";
    if (id == "accens") return s.accensione ? "ACCENSIONE IN CORSO" : "ACCENSIONE: NESSUNA IN CORSO";
    if (id == "ppr") return "CHAFF: " + std::to_string(s.ppr) + " CARTUCCE";
    if (id == "ppi") return "BENGALA: " + std::to_string(s.ppi) + " CARTUCCE";
    if (id == "radio_display") return "RADIO: " + s.radio_riga + (etere_ && radio_preimpostato() < etere_->preimpostati() ? ", " + etere_->canali()[static_cast<std::size_t>(radio_preimpostato())].stazione : std::string());
    if (id == "trasm") return s.trasmette ? "STAI EMETTENDO" : "SPIA DI TRASMISSIONE: LA ACCENDE IL TASTO 5 SULLA MANETTA";
    if (id == "nav_riga1") return s.nav_riga[0];
    if (id == "nav_riga2") return s.nav_riga[1] + ". LA DERIVA VERA SI SCOPRE CON UN FIX";
    if (id == "emissione") return s.radar_emette ? "IL RADAR EMETTE: CHI ASCOLTA TI SENTE" : "IL RADAR NON EMETTE";
    if (id == "pusk") return avviso_lancio() ? "PUSK: UN LANCIO DIETRO DI TE" : "PUSK: NESSUN LANCIO VISTO";
    if (id == "dist_emette") return s.disturbo_emette ? "IL DISTURBATORE EMETTE: RIPETE UN RADAR CHE TI AGGANCIA" : s.disturbo_pronto ? "IL DISTURBATORE È PRONTO E TACE" : "IL DISTURBATORE È SPENTO, O SI SCALDA";
    if (id == "iff_emette") return "IL PAROL' ACCESO RISPONDE A CHI INTERROGA DEI NOSTRI: RISPONDENDO EMETTE";
    if (id == "pronta") return s.torretta_fuori ? "TORRETTA FUORI" : "TORRETTA DENTRO";
    if (id == "raffr") return "LASER E SENSORE: " + s.sensore_raffr;
    if (id == "pronto_irst") return !regole_.sensori_078 || !sensori_dati_ ? "IRST: NON COLLEGATO" : !irst_acceso() ? "IRST SPENTO" : irst_.agganciata() ? "IRST: UN BERSAGLIO AGGANCIATO" : "IRST: CERCA, " + std::to_string(irst_.tracce().size()) + " TRACCE";
    if (id == "volt") return "TENSIONE " + s.volt + (avionica_.su_batteria() ? ": A BATTERIA, RESTANO " + numeri(avionica_.batteria_s() / 60.0) + " MIN" : "");
    if (id == "o2") return "OSSIGENO: " + std::to_string(std::lround(s.o2_bar)) + " BAR RESTANO";
    if (id == "flusso") return o2_passa() ? "FLUSSO DELL'OSSIGENO: REGOLARE" : "FLUSSO DELL'OSSIGENO: NIENTE";
    if (id == "nastro") return s.nastro + ": DALL'INIZIO DEL VOLO. IL REPLAY VIENE DA QUI";
    if (id == "hud_fkp" && regole_.fkp_105)   // 1.1.0: e la pellicola del ФКП
        return std::string(s.hud_registra ? "SPIA ACCESA, PRENDE IMMAGINI" : "SPIA SPENTA, NON REGISTRA") + " · ФКП " + std::to_string(fkp_.rimasti) + " FOTOGRAMMI" + (fkp_.automatico ? ", AUTOMATICO" : "");
    if (id == "hud_fkp") return s.hud_registra ? "SPIA ACCESA, PRENDE IMMAGINI" : "SPIA SPENTA, NON REGISTRA";   // 0.80.1
    if (id == "firma") return "FIRMA: QUANTO SEI GRANDE PER IL RADAR PIÙ VICINO, DA DOVE TI GUARDA LUI. SALE CON BAIE, TORRETTA, SPORTELLO E DANNI";
    if (id == "spo15" && !beryoza_funziona()) return "SPO-15: SPENTA O GUASTA, NON DICE NIENTE";   // 0.104.1 (regola d93_01041)
    if (id == "spo15") return s.spo_contatto ? "SPO-15: " + (s.spo_tipo.empty() ? std::string("RADAR") : s.spo_tipo) + " A " + numeri(s.spo_rilevamento_deg) + "°" + (s.spo_aggancio ? ", TI HA AGGANCIATO" : "") : "SPO-15: NESSUN RADAR TI ILLUMINA";
    if (id == "striscia") return "VELOCITÀ " + numeri(s.velocita_kmh) + " KM/H, QUOTA " + numeri(s.quota_m) + " M, CARBURANTE " + numeri(s.carburante_kg) + " KG";
    return {};
}

std::string VoloProva::funzione_strumento(const std::string& id) {
    // Che cos'è e a che cosa serve, col capitolo del manuale: il valore lo aggiunge lettura()
    static const std::map<std::string, std::string, std::less<>> FUNZIONI = {
        {"ekran", "EKRAN: LA RIGA DEL GUASTO PIÙ GRAVE. MANUALE 2.3"},
        {"punto", "QUADRANTE DEL PUNTO DI ROTTA. IL CLIC APRE LA PAGINA PIAN. MANUALE 2.3"},
        {"pericolo", "SPIA PERICOLO: UN ILLUMINATORE TI HA AGGANCIATO, DANNI GRAVI, O ABBATTUTI. IL CLIC APRE LA PAGINA STAT. MANUALE 2.8"},
        {"attenzione", "SPIA ATTENZIONE: UN DANNO, LASER IN RAFFREDDAMENTO, LIMITE DI G O D'INCIDENZA, BAIE DAVANTI ALLA TORRETTA, VICINO AL LIMITE DELLA ZONA. IL CLIC APRE LA PAGINA STAT. MANUALE 2.8"},
        {"carb_striscia", "CONTATORI: IL CARBURANTE E LE CARTUCCE DI CHAFF E BENGALA, SEMPRE IN VISTA. IL CLIC APRE LA PAGINA STAT. MANUALE 2.3"},
        {"kpp", "KPP, ORIZZONTE, CONVENZIONE SOVIETICA: IN VIRATA RUOTA LA SAGOMA DELL'AEREO, NON L'ORIZZONTE; IL BECCHEGGIO È IL NASTRO CHE SALE E SCENDE. MANUALE 2.3"},
        {"kpp_r", "ORIZZONTE DI RISERVA: SI LEGGE COME IL KPP. MANUALE 2.4"},
        {"mach", "MACHMETRO: LA VELOCITÀ IN RAPPORTO A QUELLA DEL SUONO. MANUALE 2.3"},
        {"g", "ACCELEROMETRO: IL FATTORE DI CARICO, DA -3 A 9 G. MANUALE 2.3"},
        {"var", "VARIOMETRO: QUANTO SALI O SCENDI, FINO A 150 M/S. MANUALE 2.3"},
        {"vel", "ANEMOMETRO: LA VELOCITÀ INDICATA, IN CENTINAIA DI KM/H. VIENE DAL TUBO DI PITOT, CHE SI GHIACCIA E SI ROMPE. MANUALE 2.3"},
        {"vel_r", "ANEMOMETRO DI RISERVA. MANUALE 2.4"},
        {"quota", "ALTIMETRO BAROMETRICO: LA LANCETTA LUNGA FA UN GIRO OGNI 1000 M, QUELLA CORTA OGNI 10000. MANUALE 2.3"},
        {"quota_r", "ALTIMETRO DI RISERVA: UN GIRO OGNI 1000 M. MANUALE 2.4"},
        {"rv", "RADIOALTIMETRO: L'ALTEZZA VERA SUL TERRENO SOTTO DI TE. MANUALE 2.3"},
        {"armi_display", "STAZIONI: QUANTE ARMI RESTANO PER STAZIONE. MANUALE 2.4"},
        {"carrello_spie", "SPIE DEL CARRELLO: TRE VERDI, GIÙ E BLOCCATO; TRE ROSSE, IN MOTO. MANUALE 2.4"},
        {"aut_spie", "AUTENTICAZIONE. ROSSA: QUALCUNO CHIEDE CHI SEI. VERDE: PER MEZZ'ORA SEI DEI NOSTRI"},
        {"giri", "GIRI DEI MOTORI, IN PERCENTUALE: DUE LANCETTE, NUMERATE 1 E 2. MANUALE 2.4"},
        {"tgas", "TEMPERATURA DEI GAS: DUE LANCETTE, NUMERATE 1 E 2, IN CENTINAIA DI GRADI. MANUALE 2.4"},
        {"olio", "OLIO DEI MOTORI, QUANTO NE RESTA: DUE LANCETTE, NUMERATE 1 E 2. NEL ROSSO I CUSCINETTI SCALDANO. MANUALE 2.3"},
        {"spie_pc", "SPIE DEL POSTBRUCIATORE, UNA PER MOTORE. ACCESO, TI VEDONO E TI SENTONO DA LONTANO. MANUALE 2.3"},
        {"spia_pompe", "SPIA DELLE POMPE: ACCESA, VANNO TUTTE E QUATTRO. GLI INTERRUTTORI SONO IN F8. MANUALE 2.3"},
        {"spia_gen", "SPIA DEI GENERATORI: ACCESA, SONO INSERITI TUTTI E DUE. GLI INTERRUTTORI SONO IN F9. MANUALE 2.3"},
        {"spia_batt", "SPIA DELLA BATTERIA: ACCESA, È INSERITA. L'INTERRUTTORE È IN F9. MANUALE 2.3"},
        {"spia_flap", "SPIA DEI FLAP: ACCESA, SONO FUORI. LA LEVA È IN F8. MANUALE 2.3"},
        {"spia_freno", "SPIA DELL'AEROFRENO: ACCESA, È APERTO E LA FIRMA SALE. MANUALE 2.3"},
        {"idraulica", "PRESSIONE DEI DUE IMPIANTI IDRAULICI, UNO PER MOTORE. MANUALE 2.4"},
        {"t0", "SERBATOIO T0: IL LIVELLO, E SOTTO LE CENTINAIA DI KG. MANUALE 3.6"},
        {"t1", "SERBATOIO T1: IL LIVELLO, E SOTTO LE CENTINAIA DI KG. MANUALE 3.6"},
        {"t2", "SERBATOIO T2: IL LIVELLO, E SOTTO LE CENTINAIA DI KG. MANUALE 3.6"},
        {"t3", "SERBATOIO T3: IL LIVELLO, E SOTTO LE CENTINAIA DI KG. MANUALE 3.6"},
        {"t4", "SERBATOI ALARI: IL LIVELLO, E SOTTO LE CENTINAIA DI KG. MANUALE 3.6"},
        {"carb_tot", "TOTALE DEL CARBURANTE. MANUALE 3.6"},
        {"baricentro", "SPIA DEL BARICENTRO: ACCESA, IL CARBURANTE LO TIENE DOVE DEVE STARE. MANUALE 2.4"},
        {"bussola", "BUSSOLA DI RISERVA: LA PRUA, A DECINE DI GRADI SUL NASTRO. MANUALE 2.4"},
        {"accens", "SPIA DI ACCENSIONE. MANUALE 2.5"},
        {"ppr", "CARTUCCE DI CHAFF RIMASTE. MANUALE 2.5"},
        {"ppi", "CARTUCCE DI BENGALA RIMASTE. MANUALE 2.5"},
        {"radio_display", "DISPLAY DELLA RADIO R-862. MANUALE 2.5"},
        {"trasm", "SPIA DI TRASMISSIONE: QUANDO LA RADIO EMETTE. MANUALE 2.5"},
        {"nav_riga1", "CALCOLATORE: IL PROSSIMO PUNTO, LA DISTANZA E IL TEMPO. MANUALE 2.9"},
        {"nav_riga2", "CALCOLATORE: CON CHE COSA SA DOVE SEI. MANUALE 2.9"},
        {"emissione", "SPIA DI EMISSIONE DEL RADAR. OGNI EMISSIONE SI PAGA. MANUALE 2.6"},
        {"pusk", "PUSK, L'AVVISATORE DI LANCIO: VEDE LA FIAMMA D'UN MISSILE DIETRO DI TE. NON VEDE DAVANTI, NÉ UN MISSILE A MOTORE SPENTO. MANUALE 10.12"},
        {"dist_emette", "SPIA DEL DISTURBATORE: VERDE PRONTO, ROSSA EMETTE. CHI TI AGGANCIA SA DOVE SEI. MANUALE 10.12"},
        {"iff_emette", "IFF. MANUALE 2.9"},
        {"pronta", "SPIA DELLA TORRETTA. MANUALE 2.9"},
        {"raffr", "SPIA DEL CALORE DEL LASER. MANUALE 2.9"},
        {"pronto_irst", "SPIA DELL'IRST. MANUALE 2.9"},
        {"volt", "VOLTMETRO: 27 V COI GENERATORI, 24 A BATTERIA. MANUALE 2.9"},
        {"o2", "MANOMETRO DELL'OSSIGENO. MANUALE 3.12"},
        {"flusso", "SPIA DEL FLUSSO DI OSSIGENO. MANUALE 2.9"},
        {"nastro", "REGISTRATORE: IL TEMPO DEL NASTRO. MANUALE 2.9"},
        {"hud_fkp", "ФКП, IL FOTOREGISTRATORE DELL'HUD: L'OBIETTIVO E LA SPIA. MANUALE 2.9"},
        {"firma", "INDICATORE DI FIRMA, SETTORE PER SETTORE. MANUALE, CAPITOLO 6"},
        {"spo15", "SPO-15, L'AVVISATORE RADAR: DA DOVE TI ILLUMINANO E DI CHE TIPO È IL RADAR. MANUALE, CAPITOLO 6"},
        {"cloche", "CLOCHE. MANUALE 3.2"},
        {"striscia", "STRISCIA: IL MINIMO DEI DATI QUANDO NON C'È IL PANNELLO. MANUALE 2.8"},
    };
    const auto it = FUNZIONI.find(id);
    return it == FUNZIONI.end() ? std::string{} : it->second;
}

std::string VoloProva::aiuto_pannello(const std::string& zona) {
    static const std::map<std::string, std::string, std::less<>> PANNELLI = {
        {"palpebra", "PALPEBRA: GUASTI, SPIE GENERALI, CARBURANTE E CARTUCCE, SEMPRE IN VISTA. MANUALE 2.3"},
        {"volo", "STRUMENTI DI VOLO: ASSETTO, MACH, G, VELOCITÀ, QUOTA, RADIOALTIMETRO, VARIOMETRO. MANUALE 2.3"},
        {"mfd_s", "MFD SINISTRO, VERDE: CARTA, NAVIGAZIONE, PIANO, RCS, RADAR METEO E SAU. I TASTI ATTORNO SCELGONO. MANUALE 2.3.1"},
        {"mfd_d", "MFD DESTRO, AMBRA: TORRETTA, ARMI, REGISTRATORE, STATO DEL MEZZO. I TASTI ATTORNO SCELGONO. MANUALE 2.3.1"},
        {"minacce", "MINACCE E FIRMA: CHI TI VEDE, E QUANTO TI VEDE. SOTTO, LE SPIE DI RADAR, LASER E SAU. MANUALE, CAPITOLO 6"},
        {"armi", "ARMAMENTO E CARRELLO: LE COSE CHE CAMBIANO LA FIRMA E LO SGANCIO. MANUALE 2.4"},
        {"motori", "CARBURANTE E ANTINCENDIO: I CINQUE SERBATOI DOVE STANNO NELL'AEREO, LA SEQUENZA, IL BARICENTRO, GLI ESTINTORI. I GIRI SONO SOPRA, NELLA COLONNA DEI MOTORI. MANUALE 2.4 E 3.6"},
        {"quadro_motori", "MOTORI: GIRI, GAS, FUOCO, POSTBRUCIATORE, I CINQUE SERBATOI, IDRAULICA E OLIO, SEMPRE DAVANTI. MANUALE 2.3"},
        {"quadro_armi", "ARMI E SAU: STAZIONI, BAIE, I MODI DEL SAU, IL CANALE DELLA RADIO, L'ORA, CARRELLO, FLAP E AEROFRENO. MANUALE 2.3"},
        {"riserva", "STRUMENTI DI RISERVA: PER QUANDO I PRINCIPALI TI TRADISCONO. OROLOGIO E BUSSOLA. MANUALE 2.4"},
        {"cloche", "LA CLOCHE E I SUOI SETTE TASTI, ANCHE DALLE DUE TARGHE AI LATI. MANUALE 2.4 E 3.2"},
        {"manette", "MANETTE: LE POSIZIONI, IL FERMO DEL POSTBRUCIATORE E SEI TASTI. MANUALE 2.5"},
        {"avviamento", "AVVIAMENTO DEI MOTORI. MANUALE 2.5 E 3.6"},
        {"carburante_pompe", "POMPE E SEQUENZA: QUALI SERBATOI ARRIVANO AI MOTORI. MANUALE 2.5"},
        {"contromisure", "CONTROMISURE: CHAFF E BENGALA. SALVANO L'AEREO E SI VEDONO DA LONTANO. MANUALE 2.9 E 10"},
        {"luci", "LUCI: DI NOTTE TI TRADISCONO. DA TENERE SPENTE IN MISSIONE. MANUALE 2.7"},
        {"radio", "RADIO R-862: ASCOLTA I 20 CANALI DELLA SCHEDA E IL SOCCORSO. MANUALE 12.1.5"},
        {"navigazione_pnk", "NAVIGAZIONE: IL PUNTO DI ROTTA E LA CORREZIONE DELL'INERZIALE. MANUALE 2.5"},
        {"radar_pannello", "RADAR: IL RADAR METEO E IL RELYEF. CHI EMETTE SI FA SENTIRE. MANUALE 2.6 E 2.7"},
        {"guerra_elettronica", "GUERRA ELETTRONICA: L'SPO-15, IL DISTURBATORE, L'AVVISATORE DI LANCIO. MANUALE 2.9 E 10"},
        {"iff", "IFF PAROL': RISPONDE AI NOSTRI, COL CODICE DEL GIORNO SEI UN PROPRIO. MANUALE 12.1.5"},
        {"sensori_alimentazione", "SENSORI: TORRETTA, CANALE TERMICO, CALORE DEL LASER. MANUALE, CAPITOLO 7"},
        {"elettrico", "ELETTRICO: I GENERATORI E LA BATTERIA. L'AEREO È A COMANDI ELETTRICI. MANUALE 2.9"},
        {"lato_s", "TORRETTA: DOVE GUARDA, IN ELEVAZIONE E DI LATO, IL CANALE, IL CAMPO E CHE COSA LE MANCA. SI LEGGE SOLTANTO. MANUALE 7"},
        {"lato_d", "TORRETTA: IL CALORE DEL LASER, LA DISTANZA DEL BERSAGLIO, L'ARMA SCELTA E QUELLA IN VOLO. SI LEGGE SOLTANTO. MANUALE 7"},
        {"carta_lato", "MARGINE DELLA CARTA: SCALA, LEGENDA, LIMITE DELLA ZONA E REGISTRO DEL VOLO. MANUALE 6.7"},
        {"ossigeno", "OSSIGENO, PRESSIONE, ARIA E REGISTRATORE. SENZA OSSIGENO IN QUOTA SI SVIENE. MANUALE 3.11"},
    };
    const auto it = PANNELLI.find(zona);
    return it == PANNELLI.end() ? std::string{} : it->second;
}

std::string VoloProva::testo_strumento(const std::string& id) const {
    const std::string f = funzione_strumento(id), l = lettura(id);
    return f.empty() || l.empty() ? f + l : f + ". ADESSO: " + l;
}

std::string VoloProva::aiuto_comando(const std::string& id) {
    static const std::map<std::string, std::string, std::less<>> AIUTI = {
        {"inserito", "ARMAMENTO: DISINSERITO, LO SGANCIO È NEGATO. A MISSIONE IN CORSO PARTE INSERITO"},
        {"baie", "BAIE: APRE O CHIUDE, COME B. APERTE, LA FIRMA SALE"},
        {"staz", "STAZIONE: B1, B2, LE LATERALI O IL CANNONE. È L'ARMA CHE PARTE COL PULSANTE DI LANCIO, E DECIDE IL MODO DELL'HUD. COME ARMA SULLA PAGINA ARMA. UNA STAZIONE VUOTA PASSA ALLA PROSSIMA CHE HA QUALCOSA"},
        {"carrello", "CARRELLO: OTTO SECONDI PER ANDARE, SU O GIÙ. LIMITI: 550 KM/H FUORI, 500 PER RIENTRARE. FUORI, LA FIRMA SALE. TASTO C"},
        {"aut_1", "AUTENTICAZIONE, PRIMA CIFRA DEL GRUPPO: LA CARTA È SUL BLOCCO, TASTO V"},
        {"aut_2", "AUTENTICAZIONE, SECONDA CIFRA DEL GRUPPO"},
        {"aut_3", "AUTENTICAZIONE, PRIMA CIFRA DELLA GRIGLIA"},
        {"aut_4", "AUTENTICAZIONE, SECONDA CIFRA DELLA GRIGLIA"},
        {"aut_invia", "IL LAMPO, TASTO D. EMETTE: CHI ASCOLTA LO SENTE, ANCHE DALL'ALTRA PARTE"},
        {"carr_em", "CARRELLO D'EMERGENZA: LA BOMBOLA. TRA 280 E 450 KM/H; NON RIENTRA PIÙ. TRE TENTATIVI, CON G ALTERNI VA MEGLIO"},
        {"flap", "FLAP: SU, 10° MANOVRA, 20° DECOLLO, 30° ATTERRAGGIO. SOPRA I LIMITI L'ARIA LI SPINGE SU. TASTI X E Y, PAGINA CONF"},
        {"parac", "PARACADUTE FRENO, SOTTO I 320 KM/H, UNA VOLTA. MANUALE 3.13"},
        {"getto", "GETTO D'EMERGENZA DEI CARICHI, SOTTO COPERCHIO: DUE VOLTE IN 2 SECONDI, O ALT+B. LE ARMI DELLE BAIE CADONO NON ARMATE; IL SERBATOIO DI BAIA RESTA. NEGATO A TERRA"},
        {"mot1", "MOTORE 1: ACCESO LO SPEGNE, SPENTO PROVA A RIACCENDERLO, COME SULLA PAGINA STAT"},
        {"mot2", "MOTORE 2: ACCESO LO SPEGNE, SPENTO PROVA A RIACCENDERLO, COME SULLA PAGINA STAT"},
        {"est1", "FUOCO 1: PREMUTA, SCARICA L'ESTINTORE DI QUEL MOTORE. UNA SCARICA SOLA: PRIMA SPEGNETELO"},
        {"est2", "FUOCO 2: PREMUTA, SCARICA L'ESTINTORE DI QUEL MOTORE. UNA SCARICA SOLA: PRIMA SPEGNETELO"},
        {"seq_aut", "SEQUENZA DEI SERBATOI: AUT, SI PRENDE DA TUTTI IN PROPORZIONE E IL BARICENTRO RESTA. MAN, UNO ALLA VOLTA DA T0: IL BARICENTRO ARRETRA, SI RIMEDIA CON LE POMPE"},
        {"fermo_pc", "FERMO DEL POSTBRUCIATORE: LO ACCENDE O LO SPEGNE, COME TAB"},
        {"manetta", "MANETTE: IL CLIC LE PORTA A QUELLA POSIZIONE. TENUTO, LE TRASCINI"},
        {"man_radar", "TASTO 1, RADAR: METTE IL RADAR METEO A EMETTERE O IN ATTESA. EMETTE: CHI ASCOLTA TI SENTE"},
        {"man_freno", "TASTO 2, AEROFRENO: TENUTO W SI APRE, AL CLIC RESTA APERTO. SOPRA I 1000 KM/H L'ARIA LO CHIUDE. APERTO, LA FIRMA SALE"},
        {"man_bengala", "TASTO 3, BENGALA: UNA SALVA, SUBITO. DI NOTTE SI VEDE A 30 KM"},
        {"man_chaff", "TASTO 4, CHAFF: UNA SALVA, SUBITO. INGANNA CHI GUARDA IN DISTANZA, NON CHI FILTRA IN DOPPLER"},
        {"man_radio", "TASTO 5, RADIO: EMETTE SUL CANALE SCELTO, SE LA LEVA SILENZIO È ABBASSATA; CON LA LEVA SOCCORSO SU TRASMISSIONE PARLA SU 121,5. VICINO ALLA CISTERNA, SUL 20, DICE LA FRASE DEL RIFORNIMENTO. CHI ASCOLTA TI SENTE"},
        {"man_campo", "TASTO 6, CAMPO DELLA TORRETTA: IN CICLO, COME SULLA PAGINA TV"},
        {"pompa_acc", "POMPA D'ACCENSIONE: SERVE AL PULSANTE AVVIO"},
        {"avvio", "AVVIO: PROVA A RIACCENDERE IL MOTORE FERMO. VUOLE LA POMPA D'ACCENSIONE"},
        {"p1", "POMPA DI T0: SPENTA, QUEL CHE C'È DENTRO NON ARRIVA AI MOTORI"},
        {"p2", "POMPA DI T1: SPENTA, QUEL CHE C'È DENTRO NON ARRIVA AI MOTORI"},
        {"p3", "POMPA DI T2: SPENTA, QUEL CHE C'È DENTRO NON ARRIVA AI MOTORI"},
        {"p4", "POMPA DI T3: SPENTA, QUEL CHE C'È DENTRO NON ARRIVA AI MOTORI"},
        {"seq_pompe", "SEQUENZA: AUT IN PROPORZIONE, MAN UN SERBATOIO ALLA VOLTA DA T0. È LA STESSA DELLA LEVA SEQUENZA IN F7"},
        {"progr", "PROGRAMMA DEL LANCIO: 1 UNA SALVA, 2 DUE OGNI 2 S, 3 QUATTRO OGNI SECONDO, 4 OTTO OGNI MEZZO SECONDO E I BENGALA DA SÉ ALL'AVVISO DI LANCIO"},
        {"salva", "CARTUCCE PER SALVA: 1, 2, 4 O 8"},
        {"lancio", "LANCIO: PARTE IL PROGRAMMA SCELTO, CHAFF E BENGALA INSIEME. ANCHE COL TASTO BLOC MAIUSC"},
        {"navig", "LUCI DI NAVIGAZIONE: SPENTE, DEBOLI, FORTI. DI NOTTE TI VEDONO DA DECINE DI KM"},
        {"formaz", "LUCI DI FORMAZIONE: PER CHI VOLA CON TE. DA TERRA SI VEDONO POCO, MA SI VEDONO"},
        {"sonda", "SONDA DEL RIFORNIMENTO IN VOLO: FUORI O DENTRO, ANCHE ALT+S. FUORI LA FIRMA SALE DI FRONTE E DA SOPRA. NON OLTRE 700 KM/H"},
        {"faro_sonda", "FARO DELLA SONDA: ILLUMINA LA TESTA E IL CESTELLO DI NOTTE. DA VICINO SI VEDE COME LE LUCI DI FORMAZIONE"},
        {"uv", "ULTRAVIOLETTO: FA BRILLARE LE SCALE DEGLI STRUMENTI. SPENTO, DI NOTTE NON LI LEGGI; ALTO, FUORI VEDI UN PO' MENO"},
        {"rossa", "LUCE ROSSA: 0 SPENTA, POI SEMPRE PIÙ FORTE. SI LEGGE LA CARTA, E FUORI SI VEDE MENO. COME J"},
        {"canale", "CANALE RADIO: I 20 DELLA SCHEDA. LA LISTA È SULLA PAGINA NAV, RAD"},
        {"volume", "VOLUME RADIO: A ZERO LA RADIO È SPENTA, E LA STRISCIA TACE"},
        {"soccorso", "SOCCORSO, IL 121,5: SPENTO; ASCOLTO, INSIEME AL CANALE SCELTO; TRASMISSIONE, ASCOLTO, E IL TASTO 5 DELLE MANETTE PARLA LÌ"},
        {"silenzio", "SILENZIO RADIO: ALZATA, IL TASTO NON EMETTE. ABBASSATA, CHI ASCOLTA SENTE CHE QUALCUNO PREME"},
        {"nav_modo", "MODO DEL CALCOLATORE: NAV E ATTACCO AL PROSSIMO PUNTO, RITORNO ALLA BASE: HUD, PAGINE E SAU IN ROTTA. ATTACCO: L'ATTACCO SULL'HUD LO DECIDE IL SISTEMA D'ARMA"},
        {"pr_meno", "PRECEDENTE: SCEGLIE IL PUNTO DI ROTTA PRECEDENTE, COME SEL SULLA PAGINA PIAN"},
        {"pr_piu", "PROSSIMO: SCEGLIE IL PUNTO DI ROTTA SEGUENTE, COME SEL SULLA PAGINA PIAN"},
        {"fix", "FIX: CORREGGE L'INERZIALE SUL PUNTO O SUL RADIOFARO SCELTO, COME SULLA PAGINA NAV"},
        {"corr", "CORREZIONE: APRE LA PAGINA NAV, DOVE SI SCEGLIE CON CHE COSA CORREGGERE"},
        {"radar_modo", "RADAR METEO: SPENTO, IN ATTESA, METEO, RID, KONTUR, ZEMLIA, SNOS. COME IL TASTO MOD SULLA PAGINA MET"},
        {"settore", "SETTORE DEL RADAR METEO: LARGO O STRETTO"},
        {"pot_rid", "POTENZA RIDOTTA: SU, IL RADAR METEO EMETTE 3 KW INVECE DI 9 IN OGNI MODO, COME IN RID, E IL RADAR ARIA-ARIA UN TERZO DELLA POTENZA: VEDONO MENO LONTANO, E LI SI SENTE MENO"},
        {"pul", "PUL, IL RADAR ARIA-ARIA: SPENTO, GOT (CALDO E ZITTO: EMETTE SOLO PER UN AGGANCIO CHIESTO DA IRST, CASCO O ОПТ), IZL (CERCA ED EMETTE). CHI ASCOLTA LO SENTE DA LONTANO. MODO, SETTORE E BARRE SULLA PAGINA ВОЗД. (MEN). MANUALE 9.16"},
        {"hud_lum", "ЯРК, LUMINOSITÀ DELL'HUD: QUATTRO POSIZIONI, A DESTRA PIÙ CHIARO. DI NOTTE SI ABBASSA. CAMBIA SOLO QUEL CHE SI VEDE"},
        {"hud_setka", "СЕТ, LA GRIGLIA (СЕТКА) AL POSTO DELLA MIRA CALCOLATA, COME IL TASTO DELLA GRIGLIA"},
        {"hud_filtro", "Д/Н, FILTRO DELL'HUD: GIÙ GIORNO, SU NOTTE (SIMBOLOGIA PIÙ SCURA E SENZA IL BORDO). CAMBIA SOLO QUEL CHE SI VEDE"},
        {"terreno", "RELYEF: IL RADAR CHE SEGUE IL TERRENO. COL COPERCHIO CHIUSO È STACCATO, COME SULLA PAGINA AVI"},
        {"disturbo", "DISTURBATORE: SPENTO, ATTESA (SI SCALDA IN UN MINUTO), INGANNO. ROMPE L'AGGANCIO DEI RADAR DI TIRO IN BANDA X, NON NASCONDE; CHI ASCOLTA LO SENTE"},
        {"localizz", "LOCALIZZATORE: SPENTO, LA PRIMA, LA SECONDA O TUTTE E DUE LE SOTTOBANDE MONTATE A TERRA. SENTE I RADAR ACCESI DAVANTI, ±30°, PER LA KH-58: MODO ПРГ SULL'HUD. NON EMETTE"},
        {"spo_vol", "VOLUME DELL'SPO-15 IN CUFFIA: DUE NOTE PER OGNI RADAR NUOVO, UN TRILLO MENTRE SI È AGGANCIATI. A 0 TACE"},
        {"test", "PROVA DELL'SPO-15: DICE SE RISPONDE"},
        {"iff_modo", "IFF PAROL': ACCESO RISPONDE AGLI INTERROGATORI DEI NOSTRI: COL CODICE DEL GIORNO SEI UN PROPRIO. GLI ALTRI NON LO SENTONO"},
        {"iff_codice", "CODICE DELL'IFF: IL CLIC LO CAMBIA. NON COLLEGATO"},
        {"iff_pericolo", "PERICOLO DELL'IFF: COL PAROL' ACCESO RISPONDE AGLI INTERROGATORI DEI NOSTRI COME AEREO IN EMERGENZA, QUALUNQUE CODICE ABBIA. A EST SAPRANNO CHE C'ERA UN AEREO"},
        {"torretta", "TORRETTA: FUORI O DENTRO, QUATTRO SECONDI. FUORI, LA FIRMA SALE"},
        {"termico", "TERMICO: IL CANALE DELLA TORRETTA FRA TV E TERMICO. IL BL SI SCEGLIE SULLA PAGINA TV"},
        {"irst", "IRST: IL CERCATORE A INFRAROSSI DEGLI AEREI. NON EMETTE. LE NUBI LO ACCECANO, IL SOLE E LE NUBI ILLUMINATE GLI DANNO FALSI BERSAGLI. LE TRACCE SULLA PAGINA ВОЗД. (RCS, MET, ВОЗД.) E SULL'HUD IN ATT-VOZ. MANUALE 9.14"},
        {"gen1", "GENERATORE 1: STACCATI TUTTI E DUE, SI VA A BATTERIA, E A OGNI COSA ELETTRICA RESTA UN PO' DI TEMPO"},
        {"gen2", "GENERATORE 2: STACCATI TUTTI E DUE, SI VA A BATTERIA, E A OGNI COSA ELETTRICA RESTA UN PO' DI TEMPO"},
        {"batt", "BATTERIA: SENZA GENERATORI E SENZA DI LEI I COMANDI SONO MORTI, E L'AEREO È A COMANDI ELETTRICI"},
        {"misto", "OSSIGENO, APERTO O CHIUSO: CHIUSO NON PASSA, E IN QUOTA SI SVIENE. DI SERIE APERTO. MANUALE 3.12"},
        {"temp", "TEMPERATURA: L'ARIA CALDA SUL VETRO. PIÙ CALDA, SI APPANNA MENO E SI ASCIUGA PRIMA"},
        {"pressur", "PRESSURIZZAZIONE: SPENTA, IN UN MINUTO LA CABINA SALE ALLA QUOTA VERA. DI SERIE ACCESA. MANUALE 3.12"},
        {"reg", "REGISTRATORE: SU (AUT) IL NASTRO GIRA; GIÙ È SPENTO: NIENTE SEGNI E NIENTE IMMAGINE DELLA TORRETTA PER IL DEBRIEFING"},
        {"segna", "SEGNA: UN SEGNO SUL NASTRO DEL REGISTRATORE, SE GIRA, COME SEGN SULLA PAGINA REG"},
        {"orologio", "OROLOGIO: IL CLIC FA PARTIRE, FERMA E AZZERA IL CRONOMETRO"},
        {"cl_grilletto", "GRILLETTO: UNO SOLO PER L'ARMA SCELTA. COL VPU INSERITO SPARA IL CANNONE (TENUTO, DAL JOYSTICK O CON ALT SINISTRO); SE NO LANCIA O SGANCIA, COME SPAZIO. IL CLIC QUI SGANCIA"},
        {"cl_aggancio", "AGGANCIO: L'INSEGUIMENTO DELLA TORRETTA, AREA POI PUNTO"},
        {"cl_cursore", "CAPPELLO DEL CURSORE: COL CLIC SCORRE LA LISTA DEI BERSAGLI. IL CURSORE SI MUOVE COL MOUSE SULL'IMMAGINE"},
        {"cl_compensa", "COMPENSATORE: NON SERVE, I COMANDI ELETTRICI COMPENSANO DA SOLI. È LÌ PER QUANDO SI VOLA SENZA"},
        {"cl_ap", "AUTOPILOTA FUORI: SCOLLEGA IL SAU IN QUALUNQUE MODO SIA"},
        {"cl_orizzonte", "RITORNO ALL'ORIZZONTE: IL SAU RIMETTE L'AEREO IN PIANO"},
        {"cl_laser", "LASER: ACCENDE O SPEGNE IL LASER, COME L"},
        {"sau_quota", "SAU, QUOTA: TIENE LA QUOTA DI ADESSO, COL TASTO COME DALLA PAGINA SAU. DI NUOVO, SI STACCA"},
        {"sau_rotta", "SAU, ROTTA: SEGUE I PUNTI DEL PIANO, COME ROT SULLA PAGINA SAU. DI NUOVO, SI STACCA"},
        {"sau_suolo", "SAU, SUOLO: INSEGUE IL TERRENO COL RELYEF, COME SUO SULLA PAGINA SAU. IL RELYEF EMETTE. GIRA FRA MORBIDA, DURA E SPENTO"},
        {"rad", "RAD: METTE IL RADAR METEO A EMETTERE O IN ATTESA"},
        {"las", "LAS: ACCENDE O SPEGNE IL LASER, COME L"},
        {"ap", "AP: PREMUTA, SCOLLEGA IL SAU IN QUALUNQUE MODO SIA"},
        {"sportello", "SPORTELLO DEL CANNONE: CHIUSO, AUTO, APERTO, COME U. APERTO LA FIRMA SALE DI FRONTE E DA SOPRA. IN AUTO SI APRIRÀ AL TIRO, CHE ANCORA NON C'È"},
    };
    const auto it = AIUTI.find(id);
    return it == AIUTI.end() ? std::string{} : it->second + ". MANUALE 2.9";
}

void VoloProva::disegna_evidenza(Tela& t) const {
    // quel che si è appena toccato si accende un attimo: il clic è arrivato. Al passaggio niente: bastano i cartellini
    if (mostra_comandi_)
        for (const auto& e : Cockpit::elementi()) {
            const Rettangolo z = cockpit_.zona(vista_, e.zona);
            if (z.w > 0 && (e.zona_w == 0 || e.zona_w == z.w)) t.cornice(z.x + e.x, z.y + e.y, e.w > 0 ? e.w : z.w, e.w > 0 ? e.h : z.h, blocco::HUD + 7);
        }
    if (passi_ < premuto_fino_) t.cornice(premuto_r_.x - 1, premuto_r_.y - 1, premuto_r_.w + 2, premuto_r_.h + 2, blocco::HUD + 7);
}

}  // namespace prizrak
