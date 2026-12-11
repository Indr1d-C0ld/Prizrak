#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "controllore.hpp"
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

// Correzione 0.102.1, parte A (docs/07 §6; docs/09 D90 (a), decisione dell'utente dell'11/12/2026; dossier 23 §6.7 e §3.10, 36 §3.3).
// Regola controllore_01021: per il controllore civile dell'ovest un'eco senza risposta che sta oltre la portata del secondario dei suoi radar,
// dove dice il piano d'un volo che deve rispondere, è un volo noto con la risposta persa: non chiama i militari. La condizione è PROPOSTA DI
// GIOCO (la procedura nei dossier non c'è). Un'eco senza piano, dentro la portata, o lontana dal piano, resta ignota come prima.
namespace {
const std::string DATI_C = PRIZRAK_DATI;
constexpr double DT_C = 1.0 / 60.0;

std::string esa_c(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}

const Terreno& terreno_c() {
    static const Terreno t = Terreno::carica(DATI_C + "/terreno/fulda");
    return t;
}

// Il banco: un centro civile dell'ovest col suo quadro e chi lo guarda, per `secondi`. Il radar A sta nell'origine, col secondario a 300 km e
// l'antenna alta (il terreno non conta); `vicino`: c'è anche il radar B, uguale, a 100 km dall'aereo dall'altra parte. Un aereo a `km` da A,
// che gira in tondo: `risponde`: un aereo di linea col suo codice, che risponde solo entro la portata dell'interrogatore (ssr_in_portata, la
// regola portata_01012), altrimenti un intruso senza risposta. `piano_a_km`: il piano depositato d'un volo atteso, a quella distanza dall'aereo
// (negativo: nessun piano). `seconda_a_km`: un secondo intruso senza risposta a quella distanza dal piano (negativo: nessuno)
struct CasoBanco {
    bool regola = true;
    double km = 330.0;
    bool vicino = false, risponde = true;
    double piano_a_km = 1.0, seconda_a_km = -1.0;
    std::uint64_t seme = 5;
    int secondi = 1800;
    bool vicino_un_volo = false;   // un volo con l'etichetta che viene incontro all'eco: quello che il controllore avviserebbe
};
struct Banco {
    int notate = 0, chiamate = 0, avvisi = 0, noti = 0, correlate = 0;
    bool segnata = false;   // il quadro ha segnato un'eco come volo noto con la risposta persa, almeno una volta
    std::uint64_t impronta = 0;
};
Banco banco(const CasoBanco& k) {
    DatiRadar d;
    d.nome = "prova";
    d.f_ghz = 1.3;
    d.r_rif_km = 500.0, d.sigma_rif = 5.0;
    d.giri_min = 6.0, d.el_min = -5.0, d.el_max = 60.0, d.fascio_az = 1.1, d.h_antenna = 3000.0;
    d.v_min = 15.0;
    d.risoluzione_m = 1000.0, d.ssr_km = 300.0, d.falsi_per_ora = 0.0;
    Radar ra(d, 77, 0.0, 0.0, 300.0), rb(d, 78, 0.0, (k.km + 100.0) * 1000.0, 300.0);
    std::vector<const Radar*> radar{&ra};
    if (k.vicino) radar.push_back(&rb);
    QuadroRadar q("ACC", false, k.seme);
    q.noti_senza_risposta(k.regola);
    Controllore c("ACC", false, k.seme);
    static const FirmaRadar f = FirmaRadar::costante(20.0);
    static const std::string nome = "LINEA 410", nome2 = "LINEA 12";
    Banco b;
    double t = 0.0;
    for (int s = 0; s < k.secondi; ++s) {
        // l'aereo gira su un cerchio di 2 km attorno al suo punto: ha una velocità vera, e resta dov'è
        const double a = 0.1 * s;
        BersaglioRadar eco;
        eco.id = 1410, eco.x = 2000.0 * std::cos(a), eco.y = k.km * 1000.0 + 2000.0 * std::sin(a), eco.z = 10000.0;
        eco.vx = -200.0 * std::sin(a), eco.vy = 200.0 * std::cos(a);
        eco.firma = &f, eco.con_storia = false;
        eco.codice = k.risponde ? 2301 : -1, eco.ssr_in_portata = true;
        std::vector<BersaglioRadar> cielo{eco};
        std::vector<PianoDepositato> piani;
        const double px = k.piano_a_km * 1000.0, py = k.km * 1000.0;
        if (k.piano_a_km >= 0.0) piani.push_back({2301, &nome, px, py, false, false, 10000.0, true, true});
        if (k.seconda_a_km >= 0.0) {
            BersaglioRadar altro = eco;
            altro.id = 1411, altro.x = px + k.seconda_a_km * 1000.0 + 2000.0 * std::cos(a), altro.y = py + 2000.0 * std::sin(a), altro.codice = -1;
            cielo.push_back(altro);
        }
        if (k.vicino_un_volo) {
            BersaglioRadar v = eco;
            v.id = 1412, v.x = 0.0, v.y = k.km * 1000.0 - 20000.0 + 0.5 * (s % 40), v.vx = 0.0, v.vy = 200.0, v.codice = 2412;
            cielo.push_back(v);
            piani.push_back({2412, &nome2, v.x, v.y, false, false, 10000.0, true, true});
        }
        for (int i = 0; i < 60; ++i, t += DT_C) {
            ra.passo(t, DT_C, cielo, f, terreno_c(), 1986);
            if (k.vicino) rb.passo(t, DT_C, cielo, f, terreno_c(), 1986);
        }
        q.aggiorna(t, radar, piani);
        for (const TracciaQuadro& x : q.tracce())
            if (x.risposta_persa) b.segnata = true;
        c.passo(t, 1.0, q, true);
        for (const FattoCielo& x : c.fatti()) {
            if (x.tipo == FattoCielo::Tipo::chiamata) ++b.chiamate;
            if (x.tipo == FattoCielo::Tipo::avviso) ++b.avvisi;
        }
        c.fatti().clear();
        c.deviazioni().clear();
    }
    b.notate = c.notate(), b.noti = c.noti_senza_risposta();
    b.correlate = q.quante(Correlazione::correlata);
    b.impronta = q.impronta() ^ (c.impronta() << 1);
    return b;
}

// Una missione col pilota di prova fino al debriefing. `caso`: 4 la regola controllore_01021, 1 e 2 le parti della regola portata_01012 (1 la
// portata strumentale, 2 il secondario entro la portata e l'IFF della batteria); `nodo74`: «Porta aperta» coi danni veri
std::unique_ptr<ScenaMissione> vola_c(const std::string& foglio, int caso, std::optional<Gradino> gradino = std::nullopt, int minuti = 15, bool nodo74 = false,
                                      const std::function<void(const ScenaMissione&, int)>& ogni_secondo = {}) {
    auto m = std::make_unique<ScenaMissione>(DATI_C, DATI_C + "/missioni/" + foglio + ".toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.controllore_01021 = (caso & 4) != 0;
    m->opzioni_gioco().regole.portata_01012 = (caso & 3) != 0;
    if (nodo74) m->opzioni_gioco().regole.danni = 0, m->opzioni_gioco().regole.carico_075 = false, m->opzioni_gioco().regole.aggancio_076 = false;
    if (gradino) m->imposta_gradino(*gradino);
    m->volo().parti_portata_01012(caso & 3);
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_C);
    m->volo().parti_portata_01012(caso & 3);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 60 * minuti && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(nodo74 ? pilota.comandi(m->volo()) : pilota.comandi(m->volo(), m->missione()), DT_C);
        if (ogni_secondo && i % 60 == 0) ogni_secondo(*m, i / 60);
    }
    return m;
}

int chiamate_civili(const VoloProva& v, bool solo_voli = false) {
    int n = 0;
    for (const FattoCielo& f : v.fatti_cielo())
        if (f.tipo == FattoCielo::Tipo::chiamata && (!solo_voli || f.id_vero >= 1000)) ++n;
    return n;
}
int noti_civili(const VoloProva& v) {
    int n = 0;
    for (int i = 1; i < v.quanti_centri(); ++i) n += v.controllore_del_centro(i).noti_senza_risposta();
    return n;
}
}  // namespace

TEST_CASE("controllore 0.102.1, primo passo: «Porta aperta» e i voli interi per caso (solo con PRIZRAK_MISURA_01021: le sigle dei voli, o «tutti»; PRIZRAK_MISURA_01021_CASI: i casi)") {
    const char* quali = std::getenv("PRIZRAK_MISURA_01021");
    if (!quali) return;
    const char* casi_env = std::getenv("PRIZRAK_MISURA_01021_CASI");
    const std::string casi = casi_env ? casi_env : "0 4";
    struct Volo {
        const char* sigla;
        const char* foglio;
        std::optional<Gradino> g;
        int minuti;
        bool nodo74;
    };
    for (const Volo& v : {Volo{"pa", "porta_aperta", std::nullopt, 15, false}, Volo{"n74", "porta_aperta", std::nullopt, 15, true}, Volo{"cnl", "cintura_nord", std::nullopt, 60, false},
                          Volo{"cnc", "cintura_nord", Gradino::guerra_convenzionale, 60, false}, Volo{"lauda", "lauda", std::nullopt, 60, false}}) {
        if (std::string(quali) != "tutti" && (" " + std::string(quali) + " ").find(" " + std::string(v.sigla) + " ") == std::string::npos) continue;
        for (int caso = 0; caso < 8; ++caso) {
            if ((" " + casi + " ").find(" " + std::to_string(caso) + " ") == std::string::npos) continue;
            // a ogni chiamata nuova per un volo del calendario: chi era, e che cosa ne sapeva il quadro di chi ha chiamato
            std::size_t fatti_visti = 0;
            const auto diagnosi = [&fatti_visti](const ScenaMissione& sm, int secondo) {
                const VoloProva& vp = sm.volo();
                for (; fatti_visti < vp.fatti_cielo().size(); ++fatti_visti) {
                    const FattoCielo& f = vp.fatti_cielo()[fatti_visti];
                    if (f.tipo != FattoCielo::Tipo::chiamata || f.id_vero < 1000 || !vp.calendario_cielo()) continue;
                    for (const VoloCalendario& k : vp.calendario_cielo()->voli())
                        if (1000 + k.coda == f.id_vero) std::printf("MISURA    %d s chi: %s, del Patto %d, guasto %d\n", secondo, k.nominativo.c_str(), k.patto ? 1 : 0, k.transponder_guasto ? 1 : 0);
                    for (int c = 1; c < vp.quanti_centri(); ++c)
                        for (const TracciaQuadro& q : vp.quadro_del_centro(c).tracce()) {
                            if (q.id_vero != f.id_vero) continue;
                            std::printf("MISURA    %d s quadro %s: traccia %d codice %d stato %d risposta persa %d", secondo, vp.quadro_del_centro(c).nome().c_str(), q.numero, q.codice, static_cast<int>(q.stato), q.risposta_persa ? 1 : 0);
                            for (const RadarCivile& r : vp.calendario_cielo()->radar_civili())
                                if (r.centro == vp.quadro_del_centro(c).nome()) std::printf(", da %s %.1f km", r.nome.c_str(), std::hypot(q.x - r.x, q.y - r.y) / 1000.0);
                            std::printf("\n");
                        }
                }
            };
            const auto m = vola_c(v.foglio, caso, v.g, v.minuti, v.nodo74, diagnosi);
            std::printf("MISURA %-6s %-14s %-22s caso %d (controllore %s, portata %d) impronta %s passi %llu esito %s voto %d tempo %.1f s | chiamate dei controllori %d (per un volo del calendario %d), voli noti con la risposta persa %d\n",
                        v.sigla, v.foglio, std::string(nome_gradino(m->gradino_del_volo())).c_str(), caso, (caso & 4) ? "acceso" : "spento", caso & 3, esa_c(m->impronta()).c_str(),
                        static_cast<unsigned long long>(m->passi()), std::string(nome_esito(m->missione().esito())).c_str(), m->missione().voto(), static_cast<double>(m->passi()) / 60.0,
                        chiamate_civili(m->volo()), chiamate_civili(m->volo(), true), noti_civili(m->volo()));
            for (const auto& r : m->volo().registro())
                if (r.testo.find("MIM") != std::string::npos || r.testo.find("IMPATTO") != std::string::npos || r.testo.find("COLPIT") != std::string::npos || r.testo.find("URTO") != std::string::npos)
                    std::printf("MISURA    %.1f s %s\n", r.t, r.testo.c_str());
            for (const FattoCielo& f : m->volo().fatti_cielo())
                if (f.tipo == FattoCielo::Tipo::chiamata) std::printf("MISURA    %.1f s CHIAMATA %s: %s (id vero %d)\n", f.t, f.chi.c_str(), f.testo.c_str(), f.id_vero);
            std::fflush(stdout);
        }
    }
}

TEST_CASE("controllore 0.102.1: la regola è accesa di serie") {
    CHECK(RegoleVolo{}.controllore_01021);
    CHECK_FALSE(PianoDepositato{}.atteso);
    CHECK_FALSE(TracciaQuadro{}.risposta_persa);
}

TEST_CASE("controllore 0.102.1: un volo noto che perde la risposta oltre la portata del secondario non fa chiamare i militari; a regola spenta sì") {
    // l'aereo di linea a 330 km dal radar (secondario a 300 km): non risponde più, resta l'eco; il suo piano a 1 km
    int chiamate_spenta = 0, notate_spenta = 0;
    for (std::uint64_t seme = 1; seme <= 12; ++seme) {
        CasoBanco k;
        k.seme = seme;
        const Banco a = banco(k);
        k.regola = false;
        const Banco b = banco(k);
        CAPTURE(seme);
        CHECK(a.segnata);
        CHECK(a.noti == 1);
        CHECK(a.notate == 0);
        CHECK(a.chiamate == 0);
        CHECK_FALSE(b.segnata);
        CHECK(b.noti == 0);
        notate_spenta += b.notate, chiamate_spenta += b.chiamate;
    }
    MESSAGE("a regola spenta, su 12 semi: ci fa caso ", notate_spenta, " volte, chiama i militari ", chiamate_spenta, " volte");
    CHECK(notate_spenta == 12);    // in mezz'ora ci fa caso sempre
    CHECK(chiamate_spenta >= 1);   // «solo a volte»: tre su dieci coi militari in sala
    CHECK(chiamate_spenta < 12);
}

TEST_CASE("controllore 0.102.1: il caso misurato. Lo stesso aereo risponde al radar vicino e non a quello lontano: l'eco in più non fa chiamare i militari") {
    // come SCANDINAVIAN 410 in «Cintura nord»: a 200 km da Neunkirchen (etichetta) e a 428 km dal Deister, oltre i 370 km del suo secondario (sola eco)
    int notate_spenta = 0, chiamate_spenta = 0, noti_accesa = 0;
    for (std::uint64_t seme = 1; seme <= 12; ++seme) {
        CasoBanco k;
        k.seme = seme, k.vicino = true;
        const Banco a = banco(k);
        k.regola = false;
        const Banco b = banco(k);
        CAPTURE(seme);
        CHECK(a.correlate == 1);   // l'etichetta c'è: il radar vicino la dà
        CHECK(a.notate == 0);
        CHECK(a.chiamate == 0);
        CHECK(b.correlate == 1);
        notate_spenta += b.notate, chiamate_spenta += b.chiamate, noti_accesa += a.noti;
    }
    MESSAGE("su 12 semi: a regola accesa lascia stare ", noti_accesa, " echi; a regola spenta ci fa caso ", notate_spenta, " volte, chiama i militari ", chiamate_spenta, " volte");
    CHECK(noti_accesa >= 6);
    CHECK(notate_spenta >= 6);
    CHECK(chiamate_spenta >= 1);
}

TEST_CASE("controllore 0.102.1: per un volo noto con la risposta persa non avvisa e non sposta chi gli viene incontro; a regola spenta a volte sì") {
    int avvisi_accesa = 0, avvisi_spenta = 0;
    for (std::uint64_t seme = 1; seme <= 12; ++seme) {
        CasoBanco k;
        k.seme = seme, k.km = 310.0, k.vicino_un_volo = true;
        avvisi_accesa += banco(k).avvisi;
        k.regola = false;
        avvisi_spenta += banco(k).avvisi;
    }
    MESSAGE("avvisi su 12 semi: a regola accesa ", avvisi_accesa, ", a regola spenta ", avvisi_spenta);
    CHECK(avvisi_accesa == 0);
    CHECK(avvisi_spenta >= 1);
}

TEST_CASE("controllore 0.102.1: un'eco senza piano fa chiamare i militari come prima, bit per bit") {
    int chiamate = 0;
    for (std::uint64_t seme = 1; seme <= 12; ++seme) {
        CasoBanco k;
        k.seme = seme, k.risponde = false, k.piano_a_km = -1.0;
        const Banco a = banco(k);
        k.regola = false;
        const Banco b = banco(k);
        CAPTURE(seme);
        CHECK_FALSE(a.segnata);
        CHECK(a.noti == 0);
        CHECK(a.notate == b.notate);
        CHECK(a.chiamate == b.chiamate);
        CHECK(a.impronta == b.impronta);
        CHECK(a.notate == 1);
        chiamate += a.chiamate;
    }
    CHECK(chiamate >= 1);
}

TEST_CASE("controllore 0.102.1: un intruso che un radar vede dentro la portata del suo secondario, un volo lontano dal piano, una seconda eco: restano ignoti") {
    const auto coppia = [](CasoBanco k) {
        const Banco a = banco(k);
        k.regola = false;
        return std::pair<Banco, Banco>(a, banco(k));
    };
    {
        // un intruso senza risposta accanto al piano d'un volo atteso (a 1 km), che il radar vicino vede dentro la portata del suo secondario:
        // lì chi non risponde non è il volo atteso. Nascondersi accanto a un aereo di linea non diventa più facile
        CasoBanco k;
        k.risponde = false, k.vicino = true;
        const auto [a, b] = coppia(k);
        CHECK_FALSE(a.segnata);
        CHECK(a.notate == 1);
        CHECK(a.impronta == b.impronta);
    }
    {
        // lo stesso col solo radar lontano, dentro la sua portata (250 km su 300)
        CasoBanco k;
        k.risponde = false, k.km = 250.0;
        const auto [a, b] = coppia(k);
        CHECK_FALSE(a.segnata);
        CHECK(a.notate == 1);
        CHECK(a.impronta == b.impronta);
    }
    {
        // oltre la portata, ma a 25 km dal piano (più dei 15 km di MUTO_M): un volo che devia dal piano non è spiegato
        CasoBanco k;
        k.piano_a_km = 25.0;
        const auto [a, b] = coppia(k);
        CHECK_FALSE(a.segnata);
        CHECK(a.notate == 1);
        CHECK(a.impronta == b.impronta);
    }
    {
        // al limite: a 14 km dal piano è spiegato
        CasoBanco k;
        k.piano_a_km = 14.0;
        CHECK(banco(k).segnata);
    }
    {
        // un piano, un'eco: accanto al volo noto (a 1 km dal piano) c'è una seconda eco senza risposta, a 8 km dal piano. Una sola è spiegata
        CasoBanco k;
        k.seconda_a_km = 8.0;
        const Banco a = banco(k);
        k.seconda_a_km = -1.0;
        const Banco sola = banco(k);
        CHECK(a.segnata);
        CHECK(a.noti >= 1);
        CHECK(a.notate >= 1);   // la seconda la guarda (la traccia può rinascere con un altro numero, e allora la riguarda)
        CHECK(sola.notate == 0);
    }
}

TEST_CASE("controllore 0.102.1: il controllore militare e il centro dell'est non cambiano") {
    DatiRadar d;
    d.nome = "prova", d.f_ghz = 1.3, d.r_rif_km = 500.0, d.sigma_rif = 5.0, d.giri_min = 6.0, d.el_min = -5.0, d.el_max = 60.0, d.fascio_az = 1.1, d.h_antenna = 3000.0;
    d.v_min = 15.0, d.risoluzione_m = 1000.0, d.ssr_km = 300.0, d.falsi_per_ora = 0.0;
    static const FirmaRadar f = FirmaRadar::costante(20.0);
    static const std::string nome = "LINEA 410";
    for (bool est : {false, true}) {
        Radar r(d, 77, 0.0, 0.0, 300.0);
        const std::vector<const Radar*> radar{&r};
        QuadroRadar q("CRC", true, 5, est);
        q.noti_senza_risposta(true);   // anche se qualcuno lo accendesse: il militare la traccia ignota la guarda sempre, è il suo lavoro
        Controllore c("CRC", true, 5);
        double t = 0.0;
        for (int s = 0; s < 600; ++s) {
            BersaglioRadar eco;
            eco.id = 1410, eco.x = 2000.0 * std::cos(0.1 * s), eco.y = 330000.0 + 2000.0 * std::sin(0.1 * s), eco.z = 10000.0, eco.vx = -200.0 * std::sin(0.1 * s), eco.vy = 200.0 * std::cos(0.1 * s);
            eco.firma = &f, eco.con_storia = false;
            const std::vector<PianoDepositato> piani{{2301, &nome, 1000.0, 330000.0, false, false, 10000.0, true, true}};
            for (int i = 0; i < 60; ++i, t += DT_C) r.passo(t, DT_C, {eco}, f, terreno_c(), 1986);
            q.aggiorna(t, radar, piani);
            c.passo(t, 1.0, q, true);
        }
        CAPTURE(est);
        CHECK(c.noti_senza_risposta() == 0);
        if (!est) CHECK(c.notate() == 1);   // il centro militare dell'ovest la passa al settore, come prima
    }
}

TEST_CASE("controllore 0.102.1, dentro il volo: in «Cintura nord» in guerra convenzionale l'aereo di linea che al Deister non risponde non fa più chiamare i militari") {
    // i primi sette minuti: con la portata del secondario (regola portata_01012) il Deister vede SCANDINAVIAN 410 oltre i suoi 370 km, senza
    // risposta, mentre Neunkirchen ne ha l'etichetta. A regola spenta il controllore di Francoforte chiama i militari a 359 s (e l'allerta che ne
    // nasce copre l'attacco del Prizrak: FALLITA 1, misurato al nodo 102); a regola accesa è un volo noto con la risposta persa
    const auto spenta = vola_c("cintura_nord", 3, Gradino::guerra_convenzionale, 7), accesa = vola_c("cintura_nord", 7, Gradino::guerra_convenzionale, 7);
    REQUIRE(spenta->fase() == ScenaMissione::Fase::volo);
    REQUIRE(accesa->fase() == ScenaMissione::Fase::volo);
    CHECK(chiamate_civili(spenta->volo(), true) == 1);
    CHECK(noti_civili(spenta->volo()) == 0);
    bool di_linea = false;
    for (const FattoCielo& f : spenta->volo().fatti_cielo()) {
        if (f.tipo != FattoCielo::Tipo::chiamata || f.id_vero < 1000) continue;
        CHECK(f.chi == "FRANCOFORTE");
        CHECK(f.t == doctest::Approx(359.0).epsilon(0.01));
        REQUIRE(spenta->volo().calendario_cielo());
        for (const VoloCalendario& k : spenta->volo().calendario_cielo()->voli())
            if (1000 + k.coda == f.id_vero) {
                MESSAGE("a regola spenta Francoforte chiama i militari per ", k.nominativo, " a ", f.t, " s");
                di_linea = !k.patto && !k.transponder_guasto;
            }
    }
    CHECK(di_linea);   // un volo che risponde, senza guasto
    CHECK(chiamate_civili(accesa->volo(), true) == 0);
    CHECK(chiamate_civili(accesa->volo()) == 0);
    CHECK(noti_civili(accesa->volo()) > 0);
    MESSAGE("a regola accesa: nessuna chiamata, ", noti_civili(accesa->volo()), " echi lasciate stare come voli noti con la risposta persa");
    // il Prizrak non è mai fra quelle: per i quadri civili dell'ovest non è mai un volo noto
    for (int c = 1; c < accesa->volo().quanti_centri(); ++c)
        for (const TracciaQuadro& q : accesa->volo().quadro_del_centro(c).tracce())
            if (q.id_vero == 1) CHECK_FALSE(q.risposta_persa);
}

TEST_CASE("correzione 0.102.1: «Porta aperta» col pilota di prova, le due regole accese e spente: esito PARZIALE, voto 3; l'impronta nuova dichiarata; il nastro rigiocato come 0.102.1 e come 0.102.0") {
    const auto a = vola_c("porta_aperta", 7), b = vola_c("porta_aperta", 0), solo_controllore = vola_c("porta_aperta", 4);
    REQUIRE(a->fase() == ScenaMissione::Fase::debriefing);
    REQUIRE(b->fase() == ScenaMissione::Fase::debriefing);
    REQUIRE(solo_controllore->fase() == ScenaMissione::Fase::debriefing);
    CHECK(a->opzioni_gioco().regole.controllore_01021);
    CHECK(a->opzioni_gioco().regole.portata_01012);
    MESSAGE("«Porta aperta» a regole accese: impronta ", esa_c(a->impronta()), ", passi ", a->passi(), "; a regole spente: ", esa_c(b->impronta()), ", passi ", b->passi());
    // a regole spente, e con la sola regola del controllore: l'impronta dalla 0.98.2 alla 0.102.0
    CHECK(b->passi() == 28776u);
    CHECK(b->impronta() == 0xE85ECF44DFB52EC6ull);
    CHECK(solo_controllore->passi() == 28776u);
    CHECK(solo_controllore->impronta() == 0xE85ECF44DFB52EC6ull);
    // a regole accese: nuova dalla 0.102.1, dichiarata (la portata strumentale e il secondario entro la portata cambiano i quadri); stessi
    // passi, esito, voto e tempo, e gli stessi due fatti del volo (il lancio da A1 a 184,9 s, la KAB sul punto a 192,4 s)
    CHECK(a->passi() == 28776u);
    CHECK(a->impronta() == 0x6A78DFAAD2A08B30ull);
    for (const ScenaMissione* m : {a.get(), b.get(), solo_controllore.get()}) {
        CHECK(m->missione().esito() == EsitoMissione::parziale);
        CHECK(m->missione().voto() == 3);
    }
    const auto fatti = [](const ScenaMissione& m) {
        std::vector<std::pair<double, std::string>> v;
        for (const auto& r : m.volo().registro())
            if (r.testo.find("MIM") != std::string::npos || r.testo.find("IMPATTO") != std::string::npos || r.testo.find("COLPIT") != std::string::npos) v.emplace_back(r.t, r.testo);
        return v;
    };
    CHECK(fatti(*a) == fatti(*b));
    CHECK(fatti(*a).size() == 2);
    CHECK(chiamate_civili(a->volo()) == 0);
    CHECK(noti_civili(a->volo()) > 0);
    if (const char* q = std::getenv("PRIZRAK_NASTRO_01021")) a->registro().salva(q);
    const RegistroComandi nastro = RegistroComandi::da_byte(a->registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    for (const char* versione : {PRIZRAK_VERSIONE, "0.102.0"}) {
        CAPTURE(versione);
        const bool oggi = std::string(versione) == PRIZRAK_VERSIONE;
        RegistroComandi n = oggi ? nastro : RegistroComandi::da_byte(b->registro().in_byte());
        n.testa.versione = versione;
        ScenaReplay r(DATI_C, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.controllore_01021 == oggi);
        CHECK(r.dal_vivo().opzioni_gioco().regole.portata_01012 == oggi);
        CHECK(r.dal_vivo().opzioni_gioco().regole.rete_102);
    }
}
