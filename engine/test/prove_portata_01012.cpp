#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "giudizio.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "quadro_radar.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Correzione 0.102.1, parte B (docs/07 §6; docs/09 D90 (a), decisione dell'utente dell'11/12/2026): la patch della correzione 0.101.2, fermata il
// 06/12/2026 e riapplicata sopra il nodo 102 e la regola controllore_01021 (dossier 39 §1, §2, §3, §6).
// Regola portata_01012: (1) la portata strumentale dei radar che l'hanno nei dati (lo schermo: PAR 100 km, TPS-43E 450, TTR del Nike 183,
// MPQ-53 del Patriot 170); (2) il secondario entro la portata dell'interrogatore (la patch rimandata della 0.101.1), col TPX-46 della batteria
// I-HAWK a 370 km nel file del PAR e il CWAR che ne riceve le risposte.
namespace {
const std::string DATI_P = PRIZRAK_DATI;
constexpr double DT_P = 1.0 / 60.0;

std::string esa(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}

const Terreno& terreno_p() {
    static const Terreno t = Terreno::carica(DATI_P + "/terreno/fulda");
    return t;
}

// Un aereo di σ costante a `km` dal radar che gli viene incontro (antenna alta perché il terreno non conti), 30 s; l'ultima battuta, o nessuna
// traccia. `iff`: il radar della batteria da cui prende le risposte (Radar::iff_da), messo nello stesso punto
std::optional<TracciaRadar> guarda_p(const std::string& file, double sigma, double km, bool schermo, bool ssr, const std::string& iff = "", bool iff_acceso = true) {
    DatiRadar d = DatiRadar::carica(DATI_P + "/radar/" + file + ".toml");
    d.h_antenna = 3000.0, d.falsi_per_ora = 0.0;
    Radar r(d, 77, 0.0, -km * 1000.0, 300.0);
    std::unique_ptr<Radar> altro;
    if (!iff.empty()) {
        DatiRadar di = DatiRadar::carica(DATI_P + "/radar/" + iff + ".toml");
        di.h_antenna = 3000.0;
        altro = std::make_unique<Radar>(di, 78, 0.0, -km * 1000.0, 300.0);
        altro->accendi(iff_acceso);
        r.iff_da(altro.get());
    }
    const FirmaRadar f = FirmaRadar::costante(sigma);
    BersaglioRadar b;
    b.id = 1000, b.x = 0.0, b.y = 0.0, b.z = 9500.0, b.vy = -250.0;
    b.codice = 2301, b.modo_c = true, b.modo_c_a_tutti = false;
    b.firma = &f;
    b.portata_strumentale = schermo, b.ssr_in_portata = ssr;
    double t = 0.0;
    for (int k = 0; k < 60 * 30; ++k, t += DT_P) {
        b.y = -250.0 * t;
        r.passo(t, DT_P, {b}, f, terreno_p(), 1986);
    }
    const TracciaRadar* k = r.traccia_di(b.id);
    if (!k) return std::nullopt;
    return *k;
}

// Una missione col pilota di prova fino al debriefing; `parti` le parti di portata_01012 (0: regola spenta); gradino facoltativo
std::unique_ptr<ScenaMissione> vola_p(const std::string& foglio, int parti, std::optional<Gradino> gradino = std::nullopt, int minuti = 15) {
    auto m = std::make_unique<ScenaMissione>(DATI_P, DATI_P + "/missioni/" + foglio + ".toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.portata_01012 = parti != 0;
    if (gradino) m->imposta_gradino(*gradino);
    m->volo().parti_portata_01012(parti);
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_P);
    m->volo().parti_portata_01012(parti);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 60 * minuti && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_P);
    return m;
}
}  // namespace

TEST_CASE("portata 0.102.1, primo passo: «Porta aperta» e «Cintura nord» con ogni parte accesa da sola e insieme (solo con PRIZRAK_MISURA_01012)") {
    if (!std::getenv("PRIZRAK_MISURA_01012")) return;
    const char* nomi[4] = {"spenta (0.101.1)", "(1) portata strumentale", "(2) IFF della batteria", "insieme (0.101.2)"};
    struct Volo {
        const char* foglio;
        std::optional<Gradino> g;
        int minuti;
    };
    for (const Volo& v : {Volo{"porta_aperta", std::nullopt, 15}, Volo{"cintura_nord", std::nullopt, 60}, Volo{"cintura_nord", Gradino::guerra_convenzionale, 60}}) {
        for (int parti = 0; parti < 4; ++parti) {
            const auto m = vola_p(v.foglio, parti, v.g, v.minuti);
            std::printf("MISURA %-14s %-22s %-24s impronta %s passi %llu esito %s voto %d tempo %.1f s fine missione %.1f s\n", v.foglio,
                        std::string(nome_gradino(m->gradino_del_volo())).c_str(), nomi[parti], esa(m->impronta()).c_str(), static_cast<unsigned long long>(m->passi()),
                        std::string(nome_esito(m->missione().esito())).c_str(), m->missione().voto(), static_cast<double>(m->passi()) / 60.0, m->missione().tempo());
            for (const auto& r : m->volo().registro())
                if (r.testo.find("MIM") != std::string::npos || r.testo.find("IMPATTO") != std::string::npos || r.testo.find("COLPIT") != std::string::npos)
                    std::printf("MISURA    %.1f s %s\n", r.t, r.testo.c_str());
            std::fflush(stdout);
        }
    }
}

TEST_CASE("portata 0.102.1 (1): il PAR non mostra niente oltre i suoi 100 km strumentali, per grande che sia l'eco; dentro, come prima; a regola spenta come la 0.101.1") {
    const DatiRadar par = DatiRadar::carica(DATI_P + "/radar/an_mpq50_par.toml");
    CHECK(par.portata_strumentale_km == 100.0);
    // un aereo di 100 m²: con R ∝ σ^¼ da 96 km su 3 m² il PAR lo vedrebbe a ~230 km
    CHECK(guarda_p("an_mpq50_par", 100.0, 160.0, false, false));        // 0.101.1: lo vede (dopo 30 s, a ~152 km)
    CHECK_FALSE(guarda_p("an_mpq50_par", 100.0, 160.0, true, false));   // 0.101.2: oltre lo schermo
    const auto dentro = guarda_p("an_mpq50_par", 100.0, 95.0, true, false), dentro_prima = guarda_p("an_mpq50_par", 100.0, 95.0, false, false);
    REQUIRE(dentro);
    REQUIRE(dentro_prima);
    CHECK(dentro->x == dentro_prima->x);   // dentro lo schermo la scoperta non cambia, bit per bit
    CHECK(dentro->y == dentro_prima->y);
    CHECK(dentro->t == dentro_prima->t);
    // la Pd del passaggio: zero oltre, quella di sempre dentro
    DatiRadar alto = par;
    alto.h_antenna = 3000.0;
    const Radar r(alto, 1, 0.0, 0.0, 300.0);
    const FirmaRadar f = FirmaRadar::costante(100.0);
    BersaglioRadar b;
    b.z = 3300.0, b.vy = -250.0, b.firma = &f;
    for (double km : {99.0, 101.0, 150.0}) {
        CAPTURE(km);
        b.y = km * 1000.0;
        BersaglioRadar c = b;
        c.portata_strumentale = true;
        const Passaggio p0 = r.stima(b, f, terreno_p()), p1 = r.stima(c, f, terreno_p());
        CHECK(p0.pd > 0.4);
        if (km > 100.0) CHECK(p1.pd == 0.0);
        else CHECK(p1.pd == p0.pd);
    }
}

TEST_CASE("portata 0.102.1 (1): la portata strumentale con fonte nei dati (TPS-43E 450 km, TTR del Nike 183, MPQ-53 170) e nessun limite dove la fonte non c'è") {
    const auto strumentale = [](const char* f) { return DatiRadar::carica(DATI_P + "/radar/" + std::string(f) + ".toml").portata_strumentale_km; };
    CHECK(strumentale("an_tps43e") == 450.0);
    CHECK(strumentale("nike_ttr") == 183.0);
    CHECK(strumentale("an_mpq53") == 170.0);
    CHECK(strumentale("an_mpq53_guida") == 170.0);
    // senza fonte (il CWAR: ~70 km [M] non detti strumentali; le portate tipiche dei radar dell'est; i civili; l'E-3): nessun limite
    for (const char* f : {"an_mpq55_cwar", "an_mpq57_hpi", "nike_hipar", "p37", "p18", "p19", "p40", "avia_b", "grs_3100", "apy2", "9s18m1"}) {
        CAPTURE(f);
        CHECK(strumentale(f) == 0.0);
    }
    // il TPS-43E: un grande a ~440 km si vede, a ~460 no
    CHECK(guarda_p("an_tps43e", 100.0, 447.0, true, false));
    CHECK_FALSE(guarda_p("an_tps43e", 100.0, 470.0, true, false));
    // senza schermo a 470 km la Pd del passaggio non è zero (in trenta secondi, tre giri, la traccia può non nascere: si guarda la Pd)
    {
        DatiRadar alto = DatiRadar::carica(DATI_P + "/radar/an_tps43e.toml");
        alto.h_antenna = 3000.0;
        const Radar r(alto, 1, 0.0, 0.0, 300.0);
        const FirmaRadar f = FirmaRadar::costante(100.0);
        BersaglioRadar b;
        b.y = 470000.0, b.z = 9500.0, b.vy = -250.0, b.firma = &f;
        BersaglioRadar c = b;
        c.portata_strumentale = true;
        const Passaggio p0 = r.stima(b, f, terreno_p()), p1 = r.stima(c, f, terreno_p());
        MESSAGE("TPS-43E, 100 m² a 470 km: Pd senza schermo ", p0.pd, ", con lo schermo ", p1.pd);
        CHECK(p0.pd > 0.0);
        CHECK(p1.pd == 0.0);
    }
}

TEST_CASE("portata 0.102.1 (2): il secondario entro la portata dell'interrogatore; il TPX-46 della batteria a 370 km; il CWAR con le risposte del PAR") {
    const DatiRadar par = DatiRadar::carica(DATI_P + "/radar/an_mpq50_par.toml"), cwar = DatiRadar::carica(DATI_P + "/radar/an_mpq55_cwar.toml");
    CHECK(par.ssr_km == 100.0);           // per i nastri di prima e per la Pd del secondario
    CHECK(par.ssr_portata_km == 370.0);   // «200 nautical miles minimum» [M], dossier 39 §2
    CHECK(par.ssr_regola_km() == 370.0);
    CHECK(cwar.ssr_km == 0.0);
    // l'IFF risponde almeno ovunque il primario di PAR o CWAR vede (PROPOSTA del dossier 39 §6 a): lo schermo del PAR, e la portata del CWAR
    // su 1000 m² (più di ogni aereo del gioco)
    CHECK(par.ssr_regola_km() >= par.portata_strumentale_km);
    CHECK(par.ssr_regola_km() > cwar.r_rif_km * std::pow(1000.0 / cwar.sigma_rif, 0.25));
    // il PAR senza schermo (parte 2 da sola): un amico a ~150 km risponde (370 km)
    {
        const auto k = guarda_p("an_mpq50_par", 100.0, 160.0, false, true);
        REQUIRE(k);
        CHECK(k->codice == 2301);
    }
    // un radar senza interrogatore (PRV-13) non riceve codici a regola accesa; a regola spenta sì
    {
        const auto k = guarda_p("prv13", 30.0, 100.0, false, true), k0 = guarda_p("prv13", 30.0, 100.0, false, false);
        REQUIRE(k);
        REQUIRE(k0);
        CHECK(k->codice == -1);
        CHECK(k0->codice == 2301);
    }
    // il CWAR: da solo nessuna risposta; con l'IFF della batteria (il PAR acceso) sì; col PAR spento no; a regola spenta sempre
    for (double km : {60.0, 130.0}) {
        CAPTURE(km);
        const auto solo = guarda_p("an_mpq55_cwar", 100.0, km, true, true), batteria = guarda_p("an_mpq55_cwar", 100.0, km, true, true, "an_mpq50_par"),
                   spento = guarda_p("an_mpq55_cwar", 100.0, km, true, true, "an_mpq50_par", false), prima = guarda_p("an_mpq55_cwar", 100.0, km, false, false);
        REQUIRE(solo);
        REQUIRE(batteria);
        REQUIRE(spento);
        REQUIRE(prima);
        CHECK(solo->codice == -1);
        CHECK(batteria->codice == 2301);
        CHECK(spento->codice == -1);
        CHECK(prima->codice == 2301);
        CHECK(batteria->x == prima->x);   // la scoperta del CWAR non cambia
    }
}

TEST_CASE("portata 0.102.1: nel volo i bersagli del cielo portano le parti della regola, e in «Porta aperta» ogni CWAR prende l'IFF dal PAR della sua batteria") {
    for (bool regola : {true, false}) {
        CAPTURE(regola);
        auto v = std::make_unique<VoloProva>(DATI_P);
        RegoleVolo r;
        r.portata_01012 = regola;
        v->imposta_regole(r);
        v->imposta_ora(11.0 * 3600.0);
        v->imposta_partenza(50.2, 8.6, 6000.0, 270.0);
        v->imposta_sole(290, 11.0, 50.2, 8.6);
        for (int i = 0; i < 60 * 30; ++i) v->passo({}, DT_P);
        int voli = 0;
        for (const BersaglioRadar& b : v->bersagli_cielo()) {
            if (b.id < 1000) continue;
            if (b.codice < 0 && b.codice_est < 0 && !b.modo_c) continue;
            ++voli;
            CHECK(b.ssr_in_portata == regola);
            CHECK(b.portata_strumentale == regola);
        }
        CHECK(voli > 0);
        CHECK(v->bersaglio().ssr_in_portata == regola);
        CHECK(v->bersaglio().portata_strumentale == regola);
    }
    auto m = std::make_unique<ScenaMissione>(DATI_P, DATI_P + "/missioni/porta_aperta.toml");
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_P);
    const DifesaAerea* d = m->volo().difesa();
    REQUIRE(d);
    int cwar = 0;
    for (const auto& e : d->elementi()) {
        if (e.ruolo != "cwar" || e.radar < 0) continue;
        ++cwar;
        const Radar* iff = d->radar()[static_cast<std::size_t>(e.radar)]->iff_da();
        REQUIRE(iff);
        CHECK(iff->dati().nome == "AN/MPQ-50 PAR");
        for (const auto& q : d->elementi())
            if (q.radar >= 0 && d->radar()[static_cast<std::size_t>(q.radar)].get() == iff) CHECK(q.batteria == e.batteria);
    }
    CHECK(cwar > 0);
}

TEST_CASE("portata 0.102.1, diagnosi: «Cintura nord» in guerra convenzionale a regola spenta e con la parte (2) (solo con PRIZRAK_DIAGNOSI_01012)") {
    if (!std::getenv("PRIZRAK_DIAGNOSI_01012")) return;
    for (int parti : {0, 2}) {
        auto m = std::make_unique<ScenaMissione>(DATI_P, DATI_P + "/missioni/cintura_nord.toml");
        PilotaProva::regole(m->opzioni_gioco().regole);
        m->opzioni_gioco().regole.portata_01012 = parti != 0;
        m->imposta_gradino(Gradino::guerra_convenzionale);
        m->volo().parti_portata_01012(parti);
        ComandiBanco c;
        c.conferma = true;
        m->passo(c, DT_P);
        m->volo().parti_portata_01012(parti);
        PilotaProva pilota;
        bool sa = false;
        int assegnata = -2;
        std::vector<int> vicina;
        for (int i = 0; i < 60 * 3600 && m->fase() == ScenaMissione::Fase::volo; ++i) {
            m->passo(pilota.comandi(m->volo(), m->missione()), DT_P);
            if (i % 60 != 0) continue;
            const DifesaAerea* d = m->volo().difesa();
            if (!d) continue;
            const int t = i / 60;
            if (d->centro_sa() != sa || d->batteria_assegnata() != assegnata) {
                sa = d->centro_sa(), assegnata = d->batteria_assegnata();
                std::printf("DIAGNOSI %d: %d s centro sa %d, batteria assegnata %d\n", parti, t, sa ? 1 : 0, assegnata);
            }
            vicina.resize(d->elementi().size(), 0);
            for (std::size_t k = 0; k < d->elementi().size(); ++k) {
                const auto& e = d->elementi()[k];
                if (e.radar < 0) continue;
                const Radar& r = *d->radar()[static_cast<std::size_t>(e.radar)];
                const int id = r.traccia_senza_risposta() ? r.senza_risposta_vicina() : 0;
                if (id == vicina[k]) continue;
                vicina[k] = id;
                std::string chi = id == 1 ? "il Prizrak" : id == 0 ? "nessuno" : "?";
                if (m->volo().calendario_cielo())
                    for (const VoloCalendario& f : m->volo().calendario_cielo()->voli())
                        if (1000 + f.coda == id) chi = f.nominativo + (f.patto ? " (Patto)" : "");
                const TracciaRadar* tr = id != 0 ? r.traccia_di(id) : nullptr;
                std::printf("DIAGNOSI %d: %d s %s (%s, batteria %d) senza risposta: id %d (%s)%s\n", parti, t, e.nome.c_str(), e.ruolo.c_str(), e.batteria, id, chi.c_str(),
                            tr ? (", a " + std::to_string(std::hypot(tr->x - r.x(), tr->y - r.y()) / 1000.0) + " km").c_str() : "");
            }
        }
        std::printf("DIAGNOSI %d: impronta %s passi %llu esito %s voto %d fine %.1f s\n", parti, esa(m->impronta()).c_str(), static_cast<unsigned long long>(m->passi()),
                    nome_esito(m->missione().esito()), m->missione().voto(), m->missione().tempo());
        for (const auto& r : m->volo().registro()) std::printf("DIAGNOSI %d:   %.1f s %s\n", parti, r.t, r.testo.c_str());
        std::fflush(stdout);
    }
}

TEST_CASE("portata 0.102.1, diagnosi: il nodo 74 coi danni veri, parte per parte (solo con PRIZRAK_DIAGNOSI_01012)") {
    if (!std::getenv("PRIZRAK_DIAGNOSI_01012")) return;
    for (int parti = 0; parti < 4; ++parti) {
        ScenaMissione m(DATI_P, DATI_P + "/missioni/porta_aperta.toml");
        PilotaProva::regole(m.opzioni_gioco().regole);
        m.opzioni_gioco().regole.danni = 0;
        m.opzioni_gioco().regole.carico_075 = false;
        m.opzioni_gioco().regole.aggancio_076 = false;
        m.opzioni_gioco().regole.portata_01012 = parti != 0;
        m.volo().parti_portata_01012(parti);
        ComandiBanco c;
        c.conferma = true;
        m.passo(c, DT_P);
        m.volo().parti_portata_01012(parti);
        PilotaProva pilota;
        for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo()), DT_P);
        std::printf("NODO74 %d: impronta %s passi %llu esito %s voto %d\n", parti, esa(m.impronta()).c_str(), static_cast<unsigned long long>(m.passi()), nome_esito(m.missione().esito()), m.missione().voto());
        for (const auto& r : m.volo().registro())
            if (r.testo.find("MIM") != std::string::npos || r.testo.find("MOTORE") != std::string::npos || r.testo.find("IMPATTO") != std::string::npos)
                std::printf("NODO74 %d:   %.1f s %s\n", parti, r.t, r.testo.c_str());
        std::fflush(stdout);
    }
}
