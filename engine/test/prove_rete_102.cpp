#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "giudizio.hpp"
#include "grafica/tela.hpp"
#include "nato.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "quadro_radar.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "stato_teatro.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 102 (regola rete_102; docs/07 §6, decisione dell'utente del 06/12/2026; dossier 39 §4, §5, §6 strada b): l'identità dalla rete NATO alla
// batteria I-HAWK. Il centro correla coi piani di volo e l'identità scende alla batteria col ritardo del collegamento; senza collegamento la
// batteria è in autonomo e vede solo il proprio IFF; WEAPONS FREE su ciò che non è identificato come amico, WEAPONS TIGHT solo su un ostile
// positivo, TIGHT nei corridoi.
namespace {
const std::string DATI_N = PRIZRAK_DATI;
constexpr double DT_N = 1.0 / 60.0;

std::string esa_n(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}

const Terreno& piatto_n() {
    static const Terreno t = Terreno::piatto(4001, 100.0, 300.0);
    return t;
}

const FirmaRadar& firma_prizrak_n() {
    static const FirmaRadar f = FirmaRadar::carica(DATI_N + "/aerei/prizrak/firma.toml");
    return f;
}

const FirmaRadar& firma_aereo_n() {
    static const FirmaRadar f = FirmaRadar::costante(5.0);
    return f;
}

// Una batteria I-HAWK da sola (lo scenario della slice, senza gli altri siti), sul terreno piatto. Il Prizrak sta lontano, dove nessuno lo vede;
// un altro aereo (id 1000, niente risposta all'IFF) le viene incontro da ovest. Senza schema NATO e con le armi non ferme: WEAPONS FREE
struct Banco {
    DifesaAerea d;
    BersaglioRadar prizrak, altro;
    std::vector<BersaglioRadar> cielo;
    double t = 0.0;
    int passi = 0;
    int lanci = 0, lanci_su_altro = 0, colpiti = 0, colpiti_ingaggiati = 0;
    bool agganciato = false;   // l'illuminatore ha tenuto l'altro aereo almeno una volta
    std::optional<IdentitaCentro> centro;   // quel che il centro dice dell'altro aereo, ogni secondo

    explicit Banco(bool regola, double distanza_m = 30000.0) : d(DATI_N, DATI_N + "/scenari/slice_fulda.toml", piatto_n(), false) {
        d.rete_102(regola);
        d.rete_aerei([](int id) { return id >= 1000; });
        d.dati_rete().interruzione_media_s = 0.0;   // nessuna interruzione dal seme: le prove tagliano il collegamento da sé
        const Istanza& h = d.istanze()[d.elementi()[static_cast<std::size_t>(hpi())].istanza];
        prizrak.id = 1;
        prizrak.x = h.x - 900000.0, prizrak.y = h.y, prizrak.z = 3000.0, prizrak.vx = 200.0;
        prizrak.avanti = {1, 0, 0}, prizrak.destra = {0, -1, 0}, prizrak.giu = {0, 0, -1};
        altro.id = 1000;
        altro.x = h.x - distanza_m, altro.y = h.y, altro.z = 3000.0, altro.vx = 150.0;
        altro.avanti = {1, 0, 0}, altro.destra = {0, -1, 0}, altro.giu = {0, 0, -1};
        altro.firma = &firma_aereo_n();
        altro.con_storia = false;
    }
    int hpi() const {
        for (std::size_t k = 0; k < d.elementi().size(); ++k)
            if (d.elementi()[k].ruolo == "hpi") return static_cast<int>(k);
        return -1;
    }
    void passo() {
        if (centro && passi % 60 == 0) d.identita_dal_centro(t, {*centro});   // una volta al secondo, come il quadro del centro
        ++passi;
        t += DT_N;
        altro.x += altro.vx * DT_N;
        cielo.clear();
        cielo.push_back(prizrak);
        if (colpiti_ingaggiati == 0 && colpiti == 0) cielo.push_back(altro);
        d.passo(t, DT_N, prizrak, firma_prizrak_n(), 90.0, 0.0, &cielo);
        for (const auto& e : d.eventi()) {
            if (e.tipo == TipoEvento::lancio) ++lanci, lanci_su_altro += e.altro == altro.id ? 1 : 0;
            if (e.tipo == TipoEvento::colpito_altro) ++colpiti;
            if (e.tipo == TipoEvento::colpito_ingaggiato) ++colpiti_ingaggiati;
        }
        d.consuma_eventi();
        if (d.inseguito_da(0) == altro.id && (d.stato_batteria(0) == StatoBatteria::aggancio || d.stato_batteria(0) == StatoBatteria::lancio)) agganciato = true;
    }
    void secondi(double s) {
        for (int i = 0; i < static_cast<int>(s * 60.0); ++i) passo();
    }
};

// Una missione col pilota di prova fino al debriefing, a regola accesa o spenta; gradino facoltativo
std::unique_ptr<ScenaMissione> vola_n(const std::string& foglio, bool regola, std::optional<Gradino> gradino = std::nullopt, int minuti = 15, bool nodo74 = false) {
    auto m = std::make_unique<ScenaMissione>(DATI_N, DATI_N + "/missioni/" + foglio + ".toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m->opzioni_gioco().regole.portata_01012 = false;
    m->opzioni_gioco().regole.rete_102 = regola;
    if (nodo74) m->opzioni_gioco().regole.danni = 0, m->opzioni_gioco().regole.carico_075 = false, m->opzioni_gioco().regole.aggancio_076 = false;
    if (gradino) m->imposta_gradino(*gradino);
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_N);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 60 * minuti && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(nodo74 ? pilota.comandi(m->volo()) : pilota.comandi(m->volo(), m->missione()), DT_N);
    return m;
}

bool nel_registro_n(const VoloProva& v, const std::string& pezzo) {
    for (const auto& r : v.registro())
        if (r.testo.find(pezzo) != std::string::npos) return true;
    return false;
}

bool nei_fatti_n(const VoloProva& v, const std::string& pezzo) {
    for (const auto& f : v.fatti_nato())
        if (f.second.find(pezzo) != std::string::npos) return true;
    return false;
}

// Un volo senza missione vicino alla batteria della slice (50,18 N 10,10 E): il Prizrak lontano a ovest, e un aereo NATO col risponditore
// guasto che arriva da ovest sulla batteria. `piano`: guasto annunciato, col piano depositato. `tight`: il teatro in allerta e le armi ferme
struct VoloMuto {
    std::unique_ptr<VoloProva> v;
    int id = 0;
    bool seguito = false;   // l'illuminatore l'ha tenuto agganciato almeno un secondo
    bool amico_al_centro = false;   // il centro l'ha saputo amico, almeno una volta
    std::string perche;     // l'ultimo «perché no» mentre era agganciato
};
VoloMuto vola_muto(bool regola, bool piano, bool tagliato, bool tight, int secondi = 240) {
    VoloMuto r;
    r.v = std::make_unique<VoloProva>(DATI_N);
    VoloProva& v = *r.v;
    RegoleVolo reg;
    reg.rete_102 = regola;
    reg.danni = 2, reg.schianto = false;
    v.imposta_regole(reg);
    if (tight) {
        StatoTeatro st;
        st.tensione = 1.0;   // «allerta»: per i SAM WEAPONS TIGHT (30 §8.2)
        v.imposta_stato(st);
        v.armi_ferme(true);
    }
    v.imposta_ora(11.0 * 3600.0);
    v.imposta_partenza(50.2, 7.9, 6000.0, 270.0);
    v.imposta_sole(290, 11.0, 50.2, 7.9);
    r.id = v.prova_aereo_muto(50.18, 9.62, 3000.0, 90.0, 150.0, piano);
    for (int i = 0; i < 60 * secondi; ++i) {
        if (tight) v.armi_ferme(true);
        if (tagliato) v.prova_collegamento(0, false);
        v.passo({}, DT_N);
        const DifesaAerea* d = v.difesa();
        if (i % 60 == 0 && d && d->identita_al_centro(r.id) == IdentitaRete::amico) r.amico_al_centro = true;
        if (i % 60 == 0 && d && d->inseguito_da(0) == r.id && (d->stato_batteria(0) == StatoBatteria::aggancio || d->stato_batteria(0) == StatoBatteria::lancio)) {
            r.seguito = true;
            for (const BersaglioRadar& b : v.bersagli_cielo())
                if (b.id == r.id) d->libera_su(0, r.id, b.x, b.y, &r.perche);
        }
    }
    return r;
}
}  // namespace

TEST_CASE("rete 0.102, primo passo: «Porta aperta» e i voli interi a regola spenta e accesa, e che cosa cambia per gli altri aerei (solo con PRIZRAK_MISURA_102)") {
    const char* quali = std::getenv("PRIZRAK_MISURA_102");
    if (!quali) return;
    struct Volo {
        const char* sigla;
        const char* foglio;
        std::optional<Gradino> g;
        int minuti;
        bool nodo74;
    };
    for (const Volo& v : {Volo{"pa", "porta_aperta", std::nullopt, 15, false}, Volo{"n74", "porta_aperta", std::nullopt, 15, true}, Volo{"cnl", "cintura_nord", std::nullopt, 60, false},
                          Volo{"cnc", "cintura_nord", Gradino::guerra_convenzionale, 60, false}, Volo{"lauda", "lauda", std::nullopt, 60, false}}) {
        if (std::string(quali) != "tutti" && std::string(quali).find(v.sigla) == std::string::npos) continue;
        for (bool regola : {false, true}) {
            auto m = std::make_unique<ScenaMissione>(DATI_N, DATI_N + "/missioni/" + std::string(v.foglio) + ".toml");
            PilotaProva::regole(m->opzioni_gioco().regole);
            m->opzioni_gioco().regole.rete_102 = regola;
            if (v.nodo74) m->opzioni_gioco().regole.danni = 0, m->opzioni_gioco().regole.carico_075 = false, m->opzioni_gioco().regole.aggancio_076 = false;
            if (v.g) m->imposta_gradino(*v.g);
            ComandiBanco c;
            c.conferma = true;
            m->passo(c, DT_N);
            PilotaProva pilota;
            std::set<std::pair<int, int>> visti;   // batteria, id
            int prizrak_amico_s = 0, altri_s = 0, altri_saltati_s = 0;
            // PRIZRAK_MISURA_102_MEDIA: le interruzioni del collegamento più fitte di quelle dello scenario, per vedere che cosa fanno a un volo
            const char* media = std::getenv("PRIZRAK_MISURA_102_MEDIA");
            for (int i = 0; i < 60 * 60 * v.minuti && m->fase() == ScenaMissione::Fase::volo; ++i) {
                if (media && regola) m->volo().prova_interruzioni(std::atof(media));
                m->passo(v.nodo74 ? pilota.comandi(m->volo()) : pilota.comandi(m->volo(), m->missione()), DT_N);
                if (i % 60 != 0) continue;
                const DifesaAerea* d = m->volo().difesa();
                if (!d) continue;
                if (regola && d->identita_al_centro(1) == IdentitaRete::amico) ++prizrak_amico_s;
                std::vector<TracciaRadar> tracce;
                for (const auto& e : d->elementi()) {
                    if (e.radar < 0 || e.batteria < 0 || (e.ruolo != "par" && e.ruolo != "cwar")) continue;
                    const Radar& r = *d->radar()[static_cast<std::size_t>(e.radar)];
                    if (!r.acceso()) continue;
                    tracce.clear();
                    r.tracce(tracce);
                    for (const TracciaRadar& k : tracce) {
                        if (k.id < 1000 || k.codice >= 0) continue;
                        std::string chi = "?";
                        bool patto = false, guasto = false;
                        if (m->volo().calendario_cielo())
                            for (const VoloCalendario& f : m->volo().calendario_cielo()->voli())
                                if (1000 + f.coda == k.id) chi = f.nominativo, patto = patto || f.patto, guasto = guasto || f.transponder_guasto;
                        if (patto) continue;
                        ++altri_s;
                        if (regola && d->identita(e.batteria, k.id) == IdentitaRete::amico) ++altri_saltati_s;
                        if (visti.insert({e.batteria, k.id}).second)
                            std::printf("MISURA    %d s batteria %d (%s) vede senza risposta %s (id %d, guasto %d) a %.1f km: al centro %s, alla batteria %s, collegata %d\n", i / 60, e.batteria,
                                        d->nome_batteria(e.batteria).c_str(), chi.c_str(), k.id, guasto ? 1 : 0, std::hypot(k.x - r.x(), k.y - r.y()) / 1000.0,
                                        regola ? nome_identita(d->identita_al_centro(k.id)) : "-", regola ? nome_identita(d->identita(e.batteria, k.id)) : "-", d->collegata(e.batteria) ? 1 : 0);
                    }
                }
            }
            const DifesaAerea* d = m->volo().difesa();
            std::printf("MISURA %-6s %-14s %-22s %-7s impronta %s passi %llu esito %s voto %d tempo %.1f s | interruzioni %d, lanci su altri %d, Prizrak amico al centro %d s, altri senza risposta %d s (amici per la rete %d s)\n",
                        v.sigla, v.foglio, std::string(nome_gradino(m->gradino_del_volo())).c_str(), regola ? "accesa" : "spenta", esa_n(m->impronta()).c_str(), static_cast<unsigned long long>(m->passi()),
                        std::string(nome_esito(m->missione().esito())).c_str(), m->missione().voto(), static_cast<double>(m->passi()) / 60.0, d ? d->interruzioni() : 0, d ? d->lanci_su_altri() : 0,
                        prizrak_amico_s, altri_s, altri_saltati_s);
            for (const auto& r : m->volo().registro())
                if (r.testo.find("MIM") != std::string::npos || r.testo.find("IMPATTO") != std::string::npos || r.testo.find("COLPIT") != std::string::npos || r.testo.find("URTO") != std::string::npos)
                    std::printf("MISURA    %.1f s %s\n", r.t, r.testo.c_str());
            for (const auto& f : m->volo().fatti_nato())
                if (f.second.find("collegamento") != std::string::npos || f.second.find("altro aereo") != std::string::npos) std::printf("MISURA    %.1f s FATTO %s\n", f.first, f.second.c_str());
            std::fflush(stdout);
        }
    }
}

TEST_CASE("rete 0.102: la regola è accesa di serie, e i numeri del collegamento stanno nello scenario con la loro natura") {
    CHECK(RegoleVolo{}.rete_102);
    DifesaAerea d(DATI_N, DATI_N + "/scenari/slice_fulda.toml", piatto_n(), true);
    CHECK_FALSE(d.rete_accesa());   // la accende il volo, dalla regola
    CHECK(d.dati_rete().ritardo_s[0] == 15.0);   // STIMA, dossier 04 §6.4 e 30 §7
    CHECK(d.dati_rete().ritardo_s[1] == 60.0);
    CHECK(d.dati_rete().interruzione_media_s == 28800.0);   // STIMA senza fonte
    CHECK(d.dati_rete().interruzione_durata_s[0] == 60.0);
    CHECK(d.dati_rete().interruzione_durata_s[1] == 300.0);
    CHECK(d.dati_rete().corridoi.empty());   // i corridoi veri del 1986 non si sono trovati: nessuno nei dati
    for (int b = 0; b < d.batterie(); ++b) CHECK(d.collegata(b));
}

TEST_CASE("rete 0.102, il centro alla batteria: un amico senza risposta all'IFF ma correlato dal centro non è ingaggiato in WEAPONS FREE") {
    Banco b(true);
    b.centro = IdentitaCentro{1000, true, true};   // correlato col piano, e il centro lo sapeva già
    b.secondi(150.0);
    CHECK(b.d.identita_al_centro(1000) == IdentitaRete::amico);
    CHECK(b.d.identita(0, 1000) == IdentitaRete::amico);
    CHECK(b.lanci == 0);
    CHECK_FALSE(b.agganciato);
    CHECK(b.d.stato_batteria(0) == StatoBatteria::riposo);   // per la batteria non c'è niente da valutare
    // i radar di scoperta lo vedono, e non risponde: è la rete che lo dice amico
    bool traccia = false;
    for (const auto& r : b.d.radar())
        if (const TracciaRadar* k = r->traccia_di(1000)) {
            traccia = true;
            CHECK(k->codice < 0);
        }
    CHECK(traccia);
}

TEST_CASE("rete 0.102, il modo autonomo: lo stesso amico col collegamento perso è ingaggiato; e uno sconosciuto in WEAPONS FREE anche col collegamento") {
    {
        Banco b(true);
        b.centro = IdentitaCentro{1000, true, true};
        b.d.collegamento(0, false);
        b.secondi(150.0);
        CHECK_FALSE(b.d.collegata(0));
        CHECK(b.d.identita_al_centro(1000) == IdentitaRete::amico);     // il centro lo sa
        CHECK(b.d.identita(0, 1000) == IdentitaRete::sconosciuto);      // la batteria no: vede solo il proprio IFF
        CHECK(b.agganciato);
        CHECK(b.lanci_su_altro >= 1);
        CHECK(b.lanci == b.lanci_su_altro);
        CHECK(b.colpiti_ingaggiati == 1);
        CHECK(b.colpiti == 0);   // non è un'eco presa per sbaglio
        CHECK(b.d.lanci_su_altri() == b.lanci_su_altro);
        CHECK(b.d.interruzioni() == 1);
        CHECK(b.d.perche_ultimo_lancio().find("WEAPONS FREE, in autonomo") != std::string::npos);
        bool perso = false, lancio = false;
        for (const FattoRete& f : b.d.fatti_rete()) perso = perso || f.tipo == FattoRete::Tipo::perso, lancio = lancio || (f.tipo == FattoRete::Tipo::lancio_su_altro && f.id == 1000);
        CHECK(perso);
        CHECK(lancio);
    }
    {
        Banco b(true);   // nessuna identità dal centro: sconosciuto
        b.secondi(150.0);
        CHECK(b.d.collegata(0));
        CHECK(b.d.identita(0, 1000) == IdentitaRete::sconosciuto);
        CHECK(b.lanci_su_altro >= 1);
        CHECK(b.colpiti_ingaggiati == 1);
        CHECK(b.d.perche_ultimo_lancio() == "WEAPONS FREE: nella zona d'ingaggio e non identificato come amico");
    }
    {
        // a regola spenta la batteria insegue la traccia senza risposta e l'illuminatore non l'aggancia mai: nessun lancio, come alla 0.101.1
        Banco b(false);
        b.secondi(150.0);
        CHECK(b.lanci == 0);
        CHECK_FALSE(b.agganciato);
        CHECK(b.d.fatti_rete().empty());
    }
}

TEST_CASE("rete 0.102, WEAPONS TIGHT: uno sconosciuto è seguito e non ingaggiato; HOLD lo stesso; fuori dalla zona d'ingaggio e in un corridoio lo stesso") {
    SchemaNato schema;
    {
        schema.imposta(DatiSchema{}, LivelloNato::allerta, 1986);
        Banco b(true);
        b.d.schema_nato(&schema);
        b.d.armi_ferme(true);
        b.secondi(150.0);
        CHECK(b.d.stato_armi(0, b.altro.x, b.altro.y) == StatoArmi::tight);
        CHECK(b.agganciato);   // seguito: l'illuminatore lo tiene
        CHECK(b.d.inseguito_da(0) == 1000);
        CHECK(b.lanci == 0);
        std::string perche;
        CHECK_FALSE(b.d.libera_su(0, 1000, b.altro.x, b.altro.y, &perche));
        CHECK(perche == "WEAPONS TIGHT: sconosciuto, non identificato come ostile: lo si segue e non si spara");
    }
    {
        schema.imposta(DatiSchema{}, LivelloNato::pace, 1986);
        Banco b(true);
        b.d.schema_nato(&schema);
        b.d.armi_ferme(true);
        b.secondi(150.0);
        CHECK(b.d.stato_armi(0, b.altro.x, b.altro.y) == StatoArmi::hold);
        CHECK(b.agganciato);
        CHECK(b.lanci == 0);
    }
    {
        // WEAPONS FREE, ma l'aereo è fuori dalla zona d'ingaggio (nel volo: a est del confine): seguito, non ingaggiato
        Banco b(true);
        b.d.rete_zona([](double, double) { return false; });
        b.secondi(150.0);
        CHECK(b.agganciato);
        CHECK(b.lanci == 0);
        std::string perche;
        CHECK_FALSE(b.d.libera_su(0, 1000, b.altro.x, b.altro.y, &perche));
        CHECK(perche.find("fuori dalla zona d'ingaggio") != std::string::npos);
    }
    {
        // WEAPONS FREE, ma l'aereo vola in un corridoio (MRR/LLTR): lì lo stato resta TIGHT (FM 44-1-2 p. 9-5, dossier 39 §5.1)
        Banco b(true);
        const double x = b.altro.x, y = b.altro.y;
        b.d.dati_rete().corridoi.push_back({{x - 50000.0, y - 5000.0}, {x + 80000.0, y - 5000.0}, {x + 80000.0, y + 5000.0}, {x - 50000.0, y + 5000.0}});
        CHECK(b.d.nel_corridoio(x, y));
        CHECK_FALSE(b.d.nel_corridoio(x, y + 6000.0));
        CHECK(b.d.stato_armi(0, x, y) == StatoArmi::tight);
        CHECK(b.d.stato_armi(0, x, y + 6000.0) == StatoArmi::free);
        b.secondi(150.0);
        CHECK(b.agganciato);
        CHECK(b.lanci == 0);
    }
}

TEST_CASE("rete 0.102, il ritardo del collegamento: l'identità arriva alla batteria fra 15 e 60 s dopo che il centro l'ha decisa, e un cambio breve non arriva") {
    Banco b(true, 500000.0);   // l'aereo lontano: qui conta solo il collegamento
    b.secondi(10.0);
    CHECK(b.d.identita(0, 1000) == IdentitaRete::sconosciuto);
    b.centro = IdentitaCentro{1000, true, false};   // il centro lo correla adesso
    b.secondi(1.0);
    const double t0 = b.t;
    CHECK(b.d.identita_al_centro(1000) == IdentitaRete::amico);
    CHECK(b.d.identita(0, 1000) == IdentitaRete::sconosciuto);
    double arrivo = -1.0;
    for (int i = 0; i < 60 * 70 && arrivo < 0.0; ++i) {
        b.passo();
        if (b.d.identita(0, 1000) == IdentitaRete::amico) arrivo = b.t - t0;
    }
    MESSAGE("ritardo del collegamento per questa traccia: ", arrivo, " s");
    CHECK(arrivo >= 14.0);   // il secondo del centro più i 15–60 s della forbice
    CHECK(arrivo <= 61.0);
    // il centro perde la traccia per 5 s e la ritrova: alla batteria resta amico
    b.centro.reset();
    b.d.identita_dal_centro(b.t, {});
    b.secondi(5.0);
    CHECK(b.d.identita_al_centro(1000) == IdentitaRete::sconosciuto);
    CHECK(b.d.identita(0, 1000) == IdentitaRete::amico);
    b.centro = IdentitaCentro{1000, true, false};
    b.secondi(70.0);
    CHECK(b.d.identita(0, 1000) == IdentitaRete::amico);
    // col collegamento tagliato la batteria non ha più l'identità; quando torna, ce l'ha di nuovo
    b.d.collegamento(0, false);
    b.secondi(1.0);
    CHECK(b.d.identita(0, 1000) == IdentitaRete::sconosciuto);
    b.d.collegamento(0, true);
    b.secondi(1.0);
    CHECK(b.d.identita(0, 1000) == IdentitaRete::amico);
    bool ritrovato = false;
    for (const FattoRete& f : b.d.fatti_rete()) ritrovato = ritrovato || f.tipo == FattoRete::Tipo::ritrovato;
    CHECK(ritrovato);
}

TEST_CASE("rete 0.102, l'identità che arriva dopo: la batteria che stava ingaggiando molla la traccia, e l'illuminatore non la tiene più") {
    Banco b(true, 45000.0);
    // il centro lo correla a 20 s (non lo sapeva prima): alla batteria arriva fra 35 e 80 s; intanto la catena lavora
    for (int i = 0; i < 60 * 150; ++i) {
        if (b.t >= 20.0 && !b.centro) b.centro = IdentitaCentro{1000, true, false};
        b.passo();
    }
    CHECK(b.d.identita(0, 1000) == IdentitaRete::amico);
    CHECK(b.d.inseguito_da(0) != 1000);
    CHECK(b.d.stato_batteria(0) == StatoBatteria::riposo);
    bool cessato = false;
    for (const FattoRete& f : b.d.fatti_rete()) cessato = cessato || (f.tipo == FattoRete::Tipo::cessato && f.id == 1000);
    CHECK(b.agganciato == cessato);   // se l'aveva agganciato, l'ha mollato
}

TEST_CASE("rete 0.102, la perdita del collegamento come evento: dal seme, ripetibile, con la media e le durate dello scenario; via il centro, tutte in autonomo") {
    const auto conta = [](double media, double* giu_s) {
        DifesaAerea d(DATI_N, DATI_N + "/scenari/slice_fulda.toml", piatto_n(), true);
        d.rete_102(true);
        d.dati_rete().interruzione_media_s = media;
        d.dati_rete().interruzione_durata_s = {10.0, 20.0};
        BersaglioRadar p;
        p.id = 1, p.x = -900000.0, p.z = 3000.0, p.vx = 200.0;
        double t = 0.0, giu = 0.0;
        for (int i = 0; i < 60 * 3600; ++i) {
            t += DT_N;
            d.passo(t, DT_N, p, firma_prizrak_n(), 90.0, 0.0);
            for (int b = 0; b < d.batterie(); ++b) giu += d.collegata(b) ? 0.0 : DT_N;
        }
        if (giu_s) *giu_s = giu;
        return d.interruzioni();
    };
    double giu_a = 0.0, giu_b = 0.0, giu_mai = 0.0;
    const int a = conta(600.0, &giu_a), b = conta(600.0, &giu_b), mai = conta(0.0, &giu_mai);
    MESSAGE("in un'ora, cinque batterie, una caduta ogni 600 s in media: ", a, " cadute, ", giu_a, " s senza collegamento");
    CHECK(a == b);          // dal seme: lo stesso volo, le stesse cadute
    CHECK(giu_a == giu_b);
    CHECK(a >= 15);         // 5 batterie × 3600 s / (600 + 15) s ≈ 29 attese
    CHECK(a <= 45);
    CHECK(giu_a / a >= 10.0 - 0.1);
    CHECK(giu_a / a <= 20.0 + 0.1);
    CHECK(mai == 0);
    CHECK(giu_mai == 0.0);
    // via il bunker del centro: ogni batteria in autonomo, e lo si racconta
    DifesaAerea d(DATI_N, DATI_N + "/scenari/slice_fulda.toml", piatto_n(), true);
    d.rete_102(true);
    BersaglioRadar p;
    p.id = 1, p.x = -900000.0, p.z = 3000.0;
    d.passo(1.0, DT_N, p, firma_prizrak_n(), 90.0, 0.0);
    for (int k = 0; k < d.batterie(); ++k) CHECK(d.collegata(k));
    for (const auto& e : d.elementi())
        if (e.ruolo == "mcc_bunker") d.segna_distrutto(e.nome);
    REQUIRE_FALSE(d.ha_centro());
    d.passo(2.0, DT_N, p, firma_prizrak_n(), 90.0, 0.0);
    for (int k = 0; k < d.batterie(); ++k) CHECK_FALSE(d.collegata(k));
    CHECK(d.interruzioni() == d.batterie());
    REQUIRE_FALSE(d.fatti_rete().empty());
    CHECK(d.fatti_rete().front().perche == "il centro non risponde più");
}

TEST_CASE("rete 0.102, il Prizrak: per la NATO non è mai un amico, e contro di lui la batteria collegata fa bit per bit quello che faceva a regola spenta") {
    // l'avvicinamento alla batteria della slice, in WEAPONS FREE, con e senza la regola, e con un aereo che risponde all'IFF nel cielo
    const auto corri = [](bool regola, std::vector<std::uint64_t>& impronte, int& lanci) {
        DifesaAerea d(DATI_N, DATI_N + "/scenari/slice_fulda.toml", piatto_n(), false);
        d.rete_102(regola);
        d.rete_aerei([](int id) { return id >= 1000; });
        const FirmaRadar grande = FirmaRadar::costante(5.0);
        BersaglioRadar p, a;
        int hpi = -1;
        for (std::size_t k = 0; k < d.elementi().size(); ++k)
            if (d.elementi()[k].ruolo == "hpi" && hpi < 0) hpi = static_cast<int>(k);
        const Istanza& h = d.istanze()[d.elementi()[static_cast<std::size_t>(hpi)].istanza];
        p.id = 1, p.x = h.x - 30000.0, p.y = h.y, p.z = 1500.0, p.vx = 200.0;
        p.avanti = {1, 0, 0}, p.destra = {0, -1, 0}, p.giu = {0, 0, -1};
        a.id = 1001, a.x = h.x - 20000.0, a.y = h.y + 15000.0, a.z = 6000.0, a.vx = 180.0, a.codice = 2301, a.firma = &grande, a.con_storia = false;
        a.avanti = {1, 0, 0}, a.destra = {0, -1, 0}, a.giu = {0, 0, -1};
        double t = 0.0;
        for (int i = 0; i < 60 * 120; ++i) {
            if (regola && i % 60 == 0) d.identita_dal_centro(t, {{1, false, false}, {1001, true, true}});
            t += DT_N;
            p.x += p.vx * DT_N, a.x += a.vx * DT_N;
            const std::vector<BersaglioRadar> cielo{p, a};
            d.passo(t, DT_N, p, firma_prizrak_n(), 90.0, 0.0, &cielo);
            for (const auto& e : d.eventi()) lanci += e.tipo == TipoEvento::lancio ? 1 : 0;
            d.consuma_eventi();
            impronte.push_back(d.impronta());
            if (regola) {
                CHECK(d.identita(0, 1) != IdentitaRete::amico);
                CHECK(d.identita_al_centro(1) != IdentitaRete::amico);
            }
        }
        if (regola) CHECK(d.lanci_su_altri() == 0);
    };
    std::vector<std::uint64_t> con, senza;
    int lanci_con = 0, lanci_senza = 0;
    corri(true, con, lanci_con);
    corri(false, senza, lanci_senza);
    CHECK(lanci_con >= 1);   // l'ingaggio c'è
    CHECK(lanci_con == lanci_senza);
    CHECK(con == senza);
}

TEST_CASE("rete 0.102, gli stati delle armi della batteria: da dove vengono, il collegamento perso che li ferma, l'ostile dichiarato che in autonomo non arriva") {
    DifesaAerea d(DATI_N, DATI_N + "/scenari/slice_fulda.toml", piatto_n(), false);
    d.rete_102(true);
    d.dati_rete().interruzione_media_s = 0.0;
    BersaglioRadar p;
    p.id = 1, p.x = -900000.0, p.z = 3000.0;
    double t = 0.0;
    const auto avanti = [&](double s) {
        for (int i = 0; i < static_cast<int>(s * 60.0); ++i) t += DT_N, d.passo(t, DT_N, p, firma_prizrak_n(), 90.0, 0.0);
    };
    // senza schema: le armi non ferme sono WEAPONS FREE, ferme WEAPONS HOLD (come DifesaAerea::libera)
    avanti(1.0);
    CHECK(d.stato_armi(0, 0.0, 0.0) == StatoArmi::free);
    d.armi_ferme(true);
    CHECK(d.stato_armi(0, 0.0, 0.0) == StatoArmi::hold);
    // con lo schema in pace: HOLD; dopo un attacco altrove gli altri siti passano a TIGHT col ritardo dello schema, e il Prizrak è dichiarato ostile
    SchemaNato schema;
    schema.imposta(DatiSchema{}, LivelloNato::pace, 1986);
    d.schema_nato(&schema);
    CHECK(d.stato_armi(0, 0.0, 0.0) == StatoArmi::hold);
    CHECK(d.identita(0, 1) == IdentitaRete::sconosciuto);
    CHECK_FALSE(schema.ostile_dichiarato(t));
    schema.attacco(t, 500000.0, 500000.0);   // lontano dalla batteria: non è la sua autodifesa
    const double t_tight = schema.t_altri_tight();
    REQUIRE(t_tight > t + 100.0);
    // la batteria perde il collegamento prima che il centro passi a TIGHT: resta a HOLD, e l'ostile non le arriva
    d.collegamento(0, false);
    avanti(t_tight - t + 5.0);
    CHECK(schema.ostile_dichiarato(t));
    CHECK(schema.stato(CategoriaNato::sam, t) == StatoArmi::tight);
    CHECK_FALSE(d.collegata(0));
    CHECK(d.stato_armi(0, 0.0, 0.0) == StatoArmi::hold);
    CHECK(d.identita_al_centro(1) == IdentitaRete::ostile);
    CHECK(d.identita(0, 1) == IdentitaRete::sconosciuto);
    CHECK(d.libera(0));   // il centro, lui, ha liberato le armi
    // torna il collegamento: TIGHT, e il Prizrak ostile anche per la batteria
    d.collegamento(0, true);
    avanti(1.0);
    CHECK(d.stato_armi(0, 0.0, 0.0) == StatoArmi::tight);
    CHECK(d.identita(0, 1) == IdentitaRete::ostile);
    // in guerra: FREE
    d.armi_ferme(false);
    CHECK(d.stato_armi(0, 0.0, 0.0) == StatoArmi::free);
}

TEST_CASE("rete 0.102, dentro il volo: un amico col guasto annunciato, correlato dal centro, non è ingaggiato in WEAPONS FREE; col collegamento perso sì") {
    // collegata: il centro lo correla col piano per posizione e lo dice alla batteria
    {
        const VoloMuto r = vola_muto(true, true, false, false);
        const DifesaAerea* d = r.v->difesa();
        REQUIRE(d);
        REQUIRE(r.v->calendario_cielo());
        CHECK(d->rete_accesa());
        CHECK(d->collegata(0));
        CHECK(d->identita_al_centro(r.id) == IdentitaRete::amico);
        CHECK(d->identita(0, r.id) == IdentitaRete::amico);
        CHECK_FALSE(r.seguito);
        CHECK(d->lanci_su_altri() == 0);
        CHECK_FALSE(nel_registro_n(*r.v, "SU UN ALTRO AEREO"));
        CHECK_FALSE(r.v->muto_colpito(r.id));
        // i radar della batteria lo vedono e non hanno risposta: il guasto annunciato non è più una cosa che la batteria sa da sé
        bool visto = false;
        for (const BersaglioRadar& b : r.v->bersagli_cielo())
            if (b.id == r.id) {
                visto = true;
                CHECK_FALSE(b.annunciato);
                CHECK(b.codice < 0);
                CHECK_FALSE(r.v->calendario_cielo()->a_est(b.x, b.y));
            }
        CHECK(visto);
    }
    // lo stesso volo col collegamento tagliato: in autonomo la batteria vede solo il proprio IFF, e in WEAPONS FREE lo ingaggia
    {
        const VoloMuto r = vola_muto(true, true, true, false);
        const DifesaAerea* d = r.v->difesa();
        REQUIRE(d);
        CHECK_FALSE(d->collegata(0));
        CHECK(r.amico_al_centro);   // il centro lo sapeva: è alla batteria che non è arrivato
        CHECK(d->lanci_su_altri() >= 1);
        CHECK(nel_registro_n(*r.v, "SU UN ALTRO AEREO"));
        CHECK(nel_registro_n(*r.v, "MIM-23B SU UN ALTRO AEREO: "));
        CHECK(r.v->muto_colpito(r.id));
        CHECK(nei_fatti_n(*r.v, "perde il collegamento col centro"));
        CHECK(nei_fatti_n(*r.v, "lancia un MIM-23B contro un altro aereo: WEAPONS FREE, in autonomo"));
    }
    // a regola spenta il guasto annunciato «non è un problema» per nessuna batteria, col collegamento o senza: come alla 0.101.1
    {
        const VoloMuto r = vola_muto(false, true, true, false);
        const DifesaAerea* d = r.v->difesa();
        REQUIRE(d);
        CHECK_FALSE(d->rete_accesa());
        CHECK_FALSE(r.seguito);
        CHECK_FALSE(nel_registro_n(*r.v, "MIM-23B"));
        for (const BersaglioRadar& b : r.v->bersagli_cielo())
            if (b.id == r.id) {
                CHECK(b.annunciato);
            }
    }
}

TEST_CASE("rete 0.102, dentro il volo: in WEAPONS TIGHT uno sconosciuto è seguito e non ingaggiato; in WEAPONS FREE lo stesso sconosciuto è ingaggiato") {
    {
        const VoloMuto r = vola_muto(true, false, false, true);
        const DifesaAerea* d = r.v->difesa();
        REQUIRE(d);
        CHECK(d->collegata(0));
        CHECK(d->identita(0, r.id) == IdentitaRete::sconosciuto);
        CHECK(r.seguito);
        CHECK(r.perche == "WEAPONS TIGHT: sconosciuto, non identificato come ostile: lo si segue e non si spara");
        CHECK(d->lanci_su_altri() == 0);
        CHECK_FALSE(nel_registro_n(*r.v, "MIM-23B"));
        CHECK_FALSE(r.v->muto_colpito(r.id));
    }
    {
        const VoloMuto r = vola_muto(true, false, false, false);
        const DifesaAerea* d = r.v->difesa();
        REQUIRE(d);
        CHECK(d->collegata(0));
        CHECK(d->lanci_su_altri() >= 1);
        CHECK(r.v->muto_colpito(r.id));
        CHECK(nei_fatti_n(*r.v, "lancia un MIM-23B contro un altro aereo: WEAPONS FREE: nella zona d'ingaggio e non identificato come amico"));
    }
}

TEST_CASE("rete 0.102: «Porta aperta» col pilota di prova a regola accesa e spenta: esito PARZIALE, voto 3; il nastro rigiocato come 0.102.0") {
    const auto a = vola_n("porta_aperta", true), b = vola_n("porta_aperta", false);
    REQUIRE(a->fase() == ScenaMissione::Fase::debriefing);
    REQUIRE(b->fase() == ScenaMissione::Fase::debriefing);
    CHECK(a->opzioni_gioco().regole.rete_102);
    MESSAGE("«Porta aperta» a regola accesa: impronta ", esa_n(a->impronta()), ", passi ", a->passi(), "; a regola spenta: ", esa_n(b->impronta()), ", passi ", b->passi());
    CHECK(b->passi() == 28776u);
    CHECK(b->impronta() == 0xE85ECF44DFB52EC6ull);   // dalla 0.98.2 fino alla 0.101.1
    CHECK(a->passi() == 28776u);
    CHECK(a->impronta() == 0xE85ECF44DFB52EC6ull);
    CHECK(a->missione().esito() == EsitoMissione::parziale);
    CHECK(a->missione().voto() == 3);
    CHECK(b->missione().esito() == EsitoMissione::parziale);
    CHECK(b->missione().voto() == 3);
    const DifesaAerea* d = a->volo().difesa();
    REQUIRE(d);
    CHECK(d->lanci_su_altri() == 0);
    CHECK(d->identita_al_centro(1) != IdentitaRete::amico);
    if (const char* q = std::getenv("PRIZRAK_NASTRO_102")) a->registro().salva(q);
    const RegistroComandi nastro = RegistroComandi::da_byte(a->registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    for (const char* versione : {"0.102.0", "0.101.1"}) {   // 0.102.1: era PRIZRAK_VERSIONE; il volo è quello della 0.102.0 (portata_01012 spenta)
        CAPTURE(versione);
        RegistroComandi n = std::string(versione) == "0.102.0" ? nastro : RegistroComandi::da_byte(b->registro().in_byte());
        n.testa.versione = versione;
        ScenaReplay r(DATI_N, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.rete_102 == (std::string(versione) == "0.102.0"));
    }
}

TEST_CASE("rete 0.102, le istantanee della consegna (PRIZRAK_FOTO_102): il debriefing di «Porta aperta» con una batteria in autonomo che ingaggia un amico col guasto annunciato") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_102");
    if (!cartella) return;
    auto m = std::make_unique<ScenaMissione>(DATI_N, DATI_N + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_N);
    // per la fotografia: un aereo NATO col guasto annunciato che arriva da ovest sulla batteria della missione, e il collegamento di quella
    // batteria tagliato dal 40° secondo (nel volo di serie di «Porta aperta» non succede nessuna delle due cose)
    const int id = m->volo().prova_aereo_muto(50.18, 9.62, 3000.0, 90.0, 150.0, true);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        if (i >= 60 * 40) m->volo().prova_collegamento(0, false);
        m->passo(pilota.comandi(m->volo(), m->missione()), DT_N);
    }
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    CHECK(m->volo().muto_colpito(id));
    for (const auto& f : m->volo().fatti_nato())
        if (f.second.find("collegamento") != std::string::npos || f.second.find("altro aereo") != std::string::npos || f.second.find("non era identificato") != std::string::npos) MESSAGE(f.first, " s: ", f.second);
    for (const auto& r : m->volo().registro())
        if (r.testo.find("MIM") != std::string::npos) MESSAGE(r.t, " s: ", r.testo);
    MESSAGE("esito ", std::string(nome_esito(m->missione().esito())), ", voto ", m->missione().voto(), ", impronta ", esa_n(m->impronta()));
    for (const auto& [pagina, nome] : std::vector<std::pair<int, std::string>>{{0, "sommario"}, {1, "eventi"}}) {
        m->pagina_debriefing(pagina);
        Tela t;
        m->disegna(t, 1.0, {});
        t.salva_bmp(std::string(cartella) + "/debriefing_autonomo_" + nome + ".bmp", m->palette());
    }
}
