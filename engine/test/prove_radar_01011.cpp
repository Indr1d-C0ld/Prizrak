#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "caccia.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "nucleo/armi.hpp"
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

// Correzione 0.101.1 (docs/09 D85 e A14, decisioni dell'utente del 05/12/2026).
// Regola radar_01011: (a) il radar civile di Cottbus col secondario sovietico (rete.toml, interrogatore della stazione); (c) a ovest la quota
// del modo C solo da chi risponde. La (b), il secondario entro la sua portata, è rimandata (correzione_01011_portata_secondario.patch).
// Regola eiettore_01011: l'eiettore della baia per classe di peso (dossier 29 §13.4).
namespace {
const std::string DATI_R = PRIZRAK_DATI;
constexpr double DT_R = 1.0 / 60.0;

const Terreno& terreno_r() {
    static const Terreno t = Terreno::carica(DATI_R + "/terreno/fulda");
    return t;
}

// Un aereo a `km` dal radar (antenna alta perché il terreno non conti), trenta giri del radar; l'ultima battuta, o nessuna traccia
std::optional<TracciaRadar> guarda(const std::string& file, BersaglioRadar b, double km, bool sovietico_forzato = false) {
    DatiRadar d = DatiRadar::carica(DATI_R + "/radar/" + file + ".toml");
    d.h_antenna = 3000.0, d.falsi_per_ora = 0.0;
    if (sovietico_forzato) d.interrogatore_sovietico = true;
    Radar r(d, 77, b.x, b.y - km * 1000.0, 300.0);
    const FirmaRadar grande = FirmaRadar::costante(30.0);
    b.firma = &grande;
    const double x0 = b.x;
    double t = 0.0;
    for (int giro = 0; giro < 30; ++giro)
        for (int k = 0; k < 600; ++k, t += DT_R) {
            b.x = x0 + b.vx * t;
            r.passo(t, DT_R, {b}, grande, terreno_r(), 1986);
        }
    const TracciaRadar* k = r.traccia_di(b.id);
    if (!k) return std::nullopt;
    return *k;
}

BersaglioRadar aereo(int codice, int codice_est, bool regola) {
    BersaglioRadar b;
    b.id = 1000, b.x = 0.0, b.y = 0.0, b.z = 9500.0, b.vx = 230.0;
    b.codice = codice, b.codice_est = codice_est, b.modo_c = true;
    b.modo_c_a_tutti = false;   // la 0.98.2 accesa, come nel gioco
    b.modo_c_da_chi_risponde = regola;
    return b;
}

// «Porta aperta» col pilota di prova; `parti` le parti di radar_01011 (0: regola spenta), `eiettore` la regola eiettore_01011
std::unique_ptr<ScenaMissione> porta_aperta(int parti, bool eiettore) {
    auto m = std::make_unique<ScenaMissione>(DATI_R, DATI_R + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m->opzioni_gioco().regole.portata_01012 = false;
    m->opzioni_gioco().regole.radar_01011 = parti != 0;
    m->opzioni_gioco().regole.eiettore_01011 = eiettore;
    m->volo().parti_radar_01011(parti);
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_R);
    m->volo().parti_radar_01011(parti);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_R);
    return m;
}

std::string esadecimale(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}
}  // namespace

TEST_CASE("radar 0.101.1 (c): un radar occidentale non riceve la quota del modo C da un volo del Patto; la sua quota se è un 3D, se no nessuna") {
    const BersaglioRadar patto = aereo(-1, 6012, true), patto_prima = aereo(-1, 6012, false);
    // GRS-3100: due coordinate
    {
        const auto k = guarda("grs_3100", patto, 100.0), k0 = guarda("grs_3100", patto_prima, 100.0);
        REQUIRE(k);
        REQUIRE(k0);
        CHECK(k->codice == -1);
        CHECK_FALSE(k->ha_quota);
        CHECK(k0->ha_quota);   // 0.101.0: la quota del modo C anche a lui
        CHECK(k0->z == 9500.0);
    }
    // AN/TPS-43E: tre coordinate (fascio 3°), la sua quota col suo errore
    {
        const auto k = guarda("an_tps43e", patto, 100.0);
        REQUIRE(k);
        REQUIRE(k->ha_quota);
        const DatiRadar d = DatiRadar::carica(DATI_R + "/radar/an_tps43e.toml");
        const double errore_max = 0.25 * d.fascio_el * 3.14159265358979 / 180.0 * 110000.0;
        MESSAGE("TPS-43E: quota misurata ", k->z, " m per 9500 m veri; errore al più ", errore_max, " m");
        CHECK(std::abs(k->z - 9500.0) <= errore_max);
        CHECK(k->z != 9500.0);
    }
    // un occidentale che risponde dà la quota del modo C, come prima
    {
        const auto k = guarda("grs_3100", aereo(2301, -1, true), 100.0);
        REQUIRE(k);
        CHECK(k->z == 9500.0);
    }
}

TEST_CASE("radar 0.101.1 (a): Cottbus col secondario sovietico a regola accesa (rete.toml); l'occidentale non gli risponde, l'aereo del Patto sì") {
    // la stazione nella rete
    const std::string rete = DATI_R + "/traffico_aereo/rete.toml";
    const CalendarioAereo* cal = nullptr;
    auto v = std::make_unique<VoloProva>(DATI_R);
    v->imposta_ora(11.0 * 3600.0);
    v->imposta_partenza(50.2, 8.6, 6000.0, 270.0);
    v->imposta_sole(290, 11.0, 50.2, 8.6);
    v->passo({}, DT_R);
    cal = v->calendario_cielo();
    REQUIRE(cal != nullptr);
    bool trovata = false;
    for (const RadarCivile& r : cal->radar_civili())
        if (r.nome == "COTTBUS") {
            trovata = true;
            CHECK(r.file == "avia_b");
            CHECK(r.interrogatore == "sovietico");
        } else {
            CHECK(r.interrogatore.empty());   // le altre stazioni: quello del tipo
        }
    CHECK(trovata);
    // il tipo resta ICAO nel suo file (per la regola spenta)
    CHECK_FALSE(DatiRadar::carica(DATI_R + "/radar/avia_b.toml").interrogatore_sovietico);
    // l'AVIA-B con l'interrogatore sovietico: l'occidentale non risponde e non ha quota (due coordinate); il Patto risponde col modo C
    const auto occ = guarda("avia_b", aereo(2301, -1, true), 100.0, true), nostro = guarda("avia_b", aereo(-1, 6012, true), 100.0, true);
    REQUIRE(occ);
    CHECK(occ->codice == -1);
    CHECK_FALSE(occ->ha_quota);
    REQUIRE(nostro);
    CHECK(nostro->codice == 6012);
    CHECK(nostro->z == 9500.0);
}

TEST_CASE("radar 0.101.1: nel volo i bersagli del cielo portano le parti della regola; a regola spenta come alla 0.101.0") {
    for (bool regola : {true, false}) {
        CAPTURE(regola);
        auto v = std::make_unique<VoloProva>(DATI_R);
        RegoleVolo r;
        r.radar_01011 = regola;
        v->imposta_regole(r);
        v->imposta_ora(11.0 * 3600.0);
        v->imposta_partenza(50.2, 8.6, 6000.0, 270.0);
        v->imposta_sole(290, 11.0, 50.2, 8.6);
        for (int i = 0; i < 60 * 30; ++i) v->passo({}, DT_R);
        int voli = 0;
        for (const BersaglioRadar& b : v->bersagli_cielo()) {
            if (b.id < 1000) continue;
            if (b.codice < 0 && b.codice_est < 0 && !b.modo_c) continue;   // nubi, missili, intrusi di prova
            ++voli;
            CHECK(b.modo_c_da_chi_risponde == regola);
        }
        CHECK(voli > 0);
    }
}

TEST_CASE("eiettore 0.101.1: per classe di peso; i missili invariati; a regola spenta 4,0 per tutti, e 6,0 prima della 0.73") {
    VoloProva v(DATI_R);
    DatiArma kab500, kab1500, fab1500, kh29, r27;
    kab500.tipo = TipoArma::bomba_guidata, kab500.massa = 534.0;
    kab1500.tipo = TipoArma::bomba_guidata, kab1500.massa = 1560.0;
    fab1500.tipo = TipoArma::bomba, fab1500.massa = 1550.0;
    kh29.tipo = TipoArma::missile, kh29.massa = 680.0;
    r27.tipo = TipoArma::missile, r27.massa = 253.0;
    RegoleVolo r;
    v.imposta_regole(r);
    CHECK(v.regole().eiettore_01011);
    CHECK(v.eiettore_m_s(kab500) == 4.0);    // 3,5–4,5 a 500–700 kg
    CHECK(v.eiettore_m_s(kab1500) == 3.0);   // 2,5–3,5 a 1500 kg
    CHECK(v.eiettore_m_s(fab1500) == 3.0);
    CHECK(v.eiettore_m_s(kh29) == 4.0);      // l'AKU-58: invariato
    CHECK(v.eiettore_m_s(r27) == 4.0);   // la funzione; l'R-27R vero esce dall'AKU-470 coi dati di aria_aria.toml
    // la soglia
    DatiArma sotto = fab1500, sopra = fab1500;
    sotto.massa = VoloProva::SOGLIA_PESANTE_KG - 1.0, sopra.massa = VoloProva::SOGLIA_PESANTE_KG;
    CHECK(v.eiettore_m_s(sotto) == 4.0);
    CHECK(v.eiettore_m_s(sopra) == 3.0);
    // i valori dei file del carico: le bombe da 1500 kg sono pesanti, le altre leggere
    for (const char* id : {"kab1500l", "fab1500m54"}) CHECK(v.eiettore_m_s(DatiArma::carica(DATI_R + "/armi/" + std::string(id) + ".toml")) == 3.0);
    for (const char* id : {"kab500l", "kab500kr", "fab500m62", "odab500p", "fab250m54", "kh29l", "kh58"}) CHECK(v.eiettore_m_s(DatiArma::carica(DATI_R + "/armi/" + std::string(id) + ".toml")) == 4.0);
    r.eiettore_01011 = false;
    v.imposta_regole(r);
    CHECK(v.eiettore_m_s(kab1500) == 4.0);
    r.balistica_073 = false;
    v.imposta_regole(r);
    CHECK(v.eiettore_m_s(kab1500) == 6.0);
}

TEST_CASE("radar 0.101.1, primo passo: «Porta aperta» con ogni parte accesa da sola (solo con PRIZRAK_MISURA_01011)") {
    if (!std::getenv("PRIZRAK_MISURA_01011")) return;
    struct Caso {
        const char* nome;
        int parti;
        bool eiettore;
    };
    for (const Caso& c : {Caso{"tutto spento (0.101.0)", 0, false}, Caso{"(a) Cottbus", 1, false},
                          Caso{"(c) modo C a ovest", 4, false}, Caso{"eiettore per peso", 0, true}, Caso{"radar_01011 intera", 7, false},
                          Caso{"tutto acceso (0.101.1)", 7, true}}) {
        const auto m = porta_aperta(c.parti, c.eiettore);
        std::printf("MISURA %-28s impronta %s passi %llu esito %d voto %d tempo %.1f s\n", c.nome, esadecimale(m->impronta()).c_str(),
                    static_cast<unsigned long long>(m->passi()), static_cast<int>(m->missione().esito()), m->missione().voto(), static_cast<double>(m->passi()) / 60.0);
        for (int k = 0; k < m->volo().quanti_centri(); ++k) {
            const QuadroRadar& q = m->volo().quadro_del_centro(k);
            std::printf("   %-22s impronta %s ignote %d dubbi %d\n", q.nome().c_str(), esadecimale(q.impronta()).c_str(), q.quante(Correlazione::sconosciuta), q.dubbi());
        }
        std::fflush(stdout);
    }
}

TEST_CASE("0.101.1: «Porta aperta» col pilota di prova a regole accese, impronta invariata, 28 776 passi, PARZIALE 3; il nastro rigiocato come 0.101.1 e come 0.101.0") {
    const auto a = porta_aperta(7, true), b = porta_aperta(0, false);
    REQUIRE(a->fase() == ScenaMissione::Fase::debriefing);
    REQUIRE(b->fase() == ScenaMissione::Fase::debriefing);
    CHECK(a->opzioni_gioco().regole.radar_01011);
    CHECK(a->opzioni_gioco().regole.eiettore_01011);
    CHECK(a->passi() == 28776u);
    CHECK(a->impronta() == 0xE85ECF44DFB52EC6ull);   // dalla 0.98.2; invariata alla 0.101.1 (la portata del secondario, che la cambiava, è rimandata)
    CHECK(a->missione().esito() == EsitoMissione::parziale);
    CHECK(a->missione().voto() == 3);
    CHECK(b->impronta() == a->impronta());
    // che cosa cambia nei quadri: niente. Cottbus non vede il volo (oltre i 300 km), nessun volo del Patto passa col modo C dai radar occidentali
    for (int c = 0; c < a->volo().quanti_centri(); ++c) {
        const QuadroRadar& qa = a->volo().quadro_del_centro(c);
        CHECK(qa.impronta() == b->volo().quadro_del_centro(c).impronta());
        MESSAGE(qa.nome(), ": ignote ", qa.quante(Correlazione::sconosciuta), ", dubbi ", qa.dubbi(), ", tracce ", qa.tracce().size());
    }
    if (const char* q = std::getenv("PRIZRAK_NASTRO_01011")) a->registro().salva(q);
    const RegistroComandi nastro = RegistroComandi::da_byte(a->registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    for (const char* versione : {"0.102.0", "0.101.0"}) {   // 0.102.1: era PRIZRAK_VERSIONE; il volo è quello della 0.102.0 (portata_01012 spenta)
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI_R, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        const bool accese = std::string(versione) != "0.101.0";
        CHECK(r.dal_vivo().opzioni_gioco().regole.radar_01011 == accese);
        CHECK(r.dal_vivo().opzioni_gioco().regole.eiettore_01011 == accese);
    }
}
