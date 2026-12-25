#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <sstream>

#include "disposizioni.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "nucleo/orologio.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"

using namespace prizrak;

// Il replay (nodo 8): il nastro e il suo file, lo stesso volo rigiocato, salti, viste, ripresa del volo, bolle di scoperta.
namespace {
const std::string DATI = PRIZRAK_DATI;
const std::string FILE_MISSIONE = DATI + "/missioni/porta_aperta.toml";
constexpr double DT = 1.0 / 60.0;

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

// il volo intero del pilota di prova, una volta sola: costa un paio di secondi e lo usano in molti
struct VoloRegistrato {
    RegistroComandi nastro;
    std::uint64_t impronta = 0;
    int voto = 0;
    std::vector<std::string> cronologia;
};
const VoloRegistrato& volo_registrato() {
    static const VoloRegistrato v = [] {
        ScenaMissione m(DATI, FILE_MISSIONE);
        PilotaProva::regole(m.opzioni_gioco().regole);   // dal nodo 74: non ti abbattono
        m.passo(invio(), DT);
        PilotaProva pilota;
        for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo()), DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
        VoloRegistrato o;
        o.nastro = m.registro();
        o.impronta = m.impronta();
        o.voto = m.missione().voto();
        for (const auto& e : m.missione().cronologia(m.volo())) o.cronologia.push_back(e.testo);
        return o;
    }();
    return v;
}

// un volo breve da tastiera e mouse: tasti tenuti, brandeggio grezzo, clic sui tasti degli MFD, viste, pagine
ComandiBanco comandi_breve(int i) {
    ComandiBanco c;
    if (i == 0) c.torretta = true;
    if (i < 40) c.volo.dir_x = 1;
    if (i >= 60 && i < 150) c.volo.dir_y = 1;
    if (i >= 300 && i < 360) c.brandeggio.dir_x = 1;
    if (i >= 360 && i < 420) c.brandeggio.mouse_x = 12.0;
    if (i == 10) c.mfd_tasto = 9;         // PAG: ARMA
    if (i == 20) c.mfd_attivo = true;
    if (i == 30) c.mfd_tasto = 1;         // NAV sull'MFD sinistro
    if (i == 40) c.ingrandisci = true;
    if (i == 70) c.vista = "alta";
    if (i == 80) c.vista = "frontale";
    if (i == 90) c.clic = {ClicSchermo::Tipo::sinistro, 609, 524};
    if (i == 500) c.laser = true;
    if (i == 600) c.baie = true;
    return c;
}
}  // namespace

TEST_CASE("replay: il file conserva ogni comando, esatto") {
    RegistroComandi r;
    r.testa.versione = "0.8.0";
    r.testa.missione = "porta_aperta";
    r.testa.dati = 0x1122334455667788ull;
    r.testa.seme = 1986;
    r.testa.impronta_finale = 0xFEDCBA9876543210ull;
    r.testa.fine = 1, r.testa.esito = 2, r.testa.voto = 3;
    r.testa.piano = {{"1", 1000.5, -2000.25, 61.0, 1}, {"W3", -7.125, 3.5, -1.0, 9}, {"B", 42.0, 43.0, 244.5, 3}};
    ComandiBanco c;
    r.aggiungi(RegistroComandi::puliti(c), {});
    r.aggiungi(RegistroComandi::puliti(c), {});   // uguale: non è un cambio
    c.campo_stretto = c.campo_largo = c.campo_ciclo = c.asservire = c.torretta = c.baie = c.laser = c.sgancio = c.aggancio = true;
    c.fine_missione = c.mfd_attivo = c.ingrandisci = c.indietro = true;
    c.volo.postbruciatore = c.volo.orizzonte = c.volo.quota = c.volo.cloche_analogica = c.volo.pedaliera_analogica = c.volo.manetta_analogica = true;
    c.volo.dir_x = -1, c.volo.dir_y = 1, c.volo.pedale = -1, c.volo.manetta_dir = 1;
    c.volo.cloche_x = 0.1, c.volo.cloche_y = -0.7, c.volo.pedaliera = 1.0 / 3.0, c.volo.manetta = 0.9;
    // 1.6.0 (nodo 110): sul nastro vanno le azioni, non i punti. Ogni tipo d'azione, e i nastri a punti: test/prove_azioni_110.cpp
    c.azione.tipo = AzioneInterfaccia::Tipo::piano_clic, c.azione.a = 1234.5, c.azione.b = -0.1, c.azione.c = 312.0;
    c.mfd_tasto = 9;
    c.vista = "console_s";
    c.punta = std::array<double, 3>{1234.5678, -9876.54321, 321.0};
    c.circuito = c.togli_punto = c.pagina_stato = c.canale = c.sportello = true;
    c.carrello = c.flap_giu = c.flap_su = c.aerofreno = c.carrello_emergenza = c.autentica = c.blocco_appunti = c.freni = c.freno_fermo = c.paracadute = c.guida_atterraggio = c.scarico = c.eiezione = true;
    c.azione_carta.tipo = AzioneInterfaccia::Tipo::piano_sposta, c.azione_carta.a = -37.0, c.azione_carta.b = 1.0 / 3.0;
    r.aggiungi(RegistroComandi::puliti(c), Brandeggio::quantizza({0.123, -0.456, 1.0 / 16, -1.0 / 16}));
    for (int i = 0; i < 1300; ++i) r.aggiungi(RegistroComandi::puliti({}), {});
    r.controllo(111);
    r.controllo(222);
    CHECK(r.passi() == 1303);
    CHECK(r.cambi() == 3);

    const std::string f = (std::filesystem::temp_directory_path() / "prizrak_prova.prz").string();
    r.salva(f);
    const RegistroComandi l = RegistroComandi::carica(f);
    CHECK(l.testa.versione == "0.8.0");
    CHECK(l.testa.missione == "porta_aperta");
    CHECK(l.testa.dati == r.testa.dati);
    CHECK(l.testa.seme == 1986);
    CHECK(l.testa.impronta_finale == r.testa.impronta_finale);
    CHECK(l.testa.voto == 3);
    REQUIRE(l.testa.piano.size() == 3);
    CHECK(l.testa.piano[1].nome == "W3");
    CHECK(l.testa.piano[1].x == -7.125);
    CHECK(l.testa.piano[1].tempo_s == -1.0);
    CHECK(l.testa.piano[1].id == 9);
    CHECK(l.passi() == r.passi());
    CHECK(l.controlli() == r.controlli());
    for (std::uint32_t i = 0; i < r.passi(); ++i) {
        CAPTURE(i);
        CHECK(l.al_passo(i) == r.al_passo(i));
    }
    CHECK(l.in_byte() == r.in_byte());
}

TEST_CASE("replay: un file rovinato o malevolo si rifiuta con la causa, mai a metà") {
    RegistroComandi r;
    r.testa.versione = "0.8.0";
    r.testa.missione = "porta_aperta";
    ComandiBanco c;
    c.mfd_tasto = 3;
    c.volo.cloche_x = 0.5;
    r.aggiungi(RegistroComandi::puliti(c), {});
    const auto buoni = r.in_byte();
    CHECK(RegistroComandi::da_byte(buoni).passi() == 1);
    // tagliato in ogni punto
    for (std::size_t n = 0; n < buoni.size(); ++n) {
        CAPTURE(n);
        CHECK_THROWS_AS(RegistroComandi::da_byte({buoni.begin(), buoni.begin() + static_cast<std::ptrdiff_t>(n)}), std::runtime_error);
    }
    CHECK_THROWS_WITH_AS(RegistroComandi::da_byte({'n', 'o', 'n', 'e', 'u', 'n', 'o', '!', 0, 0}), doctest::Contains("non è un file"), std::runtime_error);
    auto lunghi = buoni;
    lunghi.push_back(0);
    CHECK_THROWS_WITH_AS(RegistroComandi::da_byte(lunghi), doctest::Contains("in più"), std::runtime_error);
    // il nome della missione diventa un percorso: niente ../
    RegistroComandi cattivo = r;
    cattivo.testa.missione = "../../segreti";
    CHECK_THROWS_WITH_AS(RegistroComandi::da_byte(cattivo.in_byte()), doctest::Contains("nome della missione"), std::runtime_error);
    CHECK_THROWS_AS(RegistroComandi::carica("/non/esiste.prz"), std::runtime_error);
    // qualunque byte sbagliato: o si rifiuta o resta un nastro leggibile (non deve mai rompersi)
    for (std::size_t i = 8; i < buoni.size(); ++i)
        for (const std::uint8_t x : {std::uint8_t{0x00}, std::uint8_t{0xFF}, std::uint8_t{0x80}}) {
            auto v = buoni;
            v[i] = x;
            try {
                const RegistroComandi l = RegistroComandi::da_byte(v);
                CHECK(l.passi() > 0);
                CHECK(l.al_passo(0).mfd_tasto <= 9);
            } catch (const std::runtime_error&) {
            }
        }
}

TEST_CASE("replay: la missione intera rigiocata dal file dà lo stesso volo") {
    const VoloRegistrato& v = volo_registrato();
    CHECK(v.nastro.controlli().size() == v.nastro.passi() / 600);
    CHECK(v.nastro.testa.versione == PRIZRAK_VERSIONE);
    CHECK(v.nastro.testa.impronta_finale == v.impronta);
    const RegistroComandi l = RegistroComandi::da_byte(v.nastro.in_byte());
    ScenaReplay r(DATI, l);
    CHECK(r.stato() == ScenaReplay::Stato::analisi);
    r.completa();
    CHECK(r.stato() == ScenaReplay::Stato::riproduzione);
    CHECK_FALSE(r.divergenza());
    CHECK_FALSE(r.dati_diversi());
    CHECK_FALSE(r.versione_diversa());
    CHECK(r.durata() == doctest::Approx(l.secondi()));
    REQUIRE(r.eventi().size() == v.cronologia.size());
    for (std::size_t i = 0; i < v.cronologia.size(); ++i) CHECK(r.eventi()[i].testo == v.cronologia[i]);
    // riprodotto fino in fondo: stessa impronta, stesso voto, e il nastro riscritto è lo stesso
    r.salta(r.durata());
    r.completa();
    CHECK(r.dal_vivo().fase() == ScenaMissione::Fase::debriefing);
    CHECK(r.impronta() == v.impronta);
    CHECK(r.dal_vivo().missione().voto() == v.voto);
    CHECK(r.dal_vivo().registro().in_byte() == v.nastro.in_byte());
}

TEST_CASE("replay: ogni decollo è uguale al primo, anche se quello prima ha cambiato l'interfaccia") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    const auto vola = [&m] {
        m.passo(invio(), DT);
        for (int i = 0; i < 900; ++i) m.passo(comandi_breve(i), DT);
        return m.impronta();
    };
    const std::uint64_t prima = vola();
    const auto nastro = m.registro().in_byte();
    // sporca tutto, chiude e ricomincia
    ComandiBanco c;
    c.mfd_tasto = 9;
    m.passo(c, DT);
    m.volo().scegli_pagina(0, VoloProva::RCS);
    m.volo().scegli_vista("console_d");
    c = {};
    c.fine_missione = true;
    m.passo(c, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(m.volo().vista() == "frontale");
    CHECK(m.volo().pagina_mfd(0) == VoloProva::CART);
    CHECK(m.volo().pagina_mfd(1) == VoloProva::TV);
    CHECK(vola() == prima);
    CHECK(m.registro().in_byte() == nastro);
}

TEST_CASE("replay: il brandeggio è il comando finale, le regolazioni di chi guarda non contano") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    m.passo(invio(), DT);
    for (int i = 0; i < 700; ++i) m.passo(comandi_breve(i), DT);
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    RegolazioniBrandeggio altre;
    altre.fondo_scala = 7.0;
    altre.conteggi_per_campo = 3.0;
    altre.passo_campi = 0.5;
    ScenaReplay r(DATI, m.registro(), altre);
    r.completa();
    CHECK_FALSE(r.divergenza());
    r.salta(r.durata());
    r.completa();
    CHECK(r.impronta() == m.impronta());
}

TEST_CASE("replay: salti avanti e indietro, viste e disegni non cambiano il volo") {
    const VoloRegistrato& v = volo_registrato();
    ScenaReplay r(DATI, v.nastro);
    r.completa();
    Tela t;
    r.salta(120.0);
    r.completa();
    const std::uint64_t a = r.impronta();
    CHECK(r.cursore() == 7200);
    r.salta(210.0);
    r.completa();
    const std::uint64_t b = r.impronta();
    CHECK(a != b);
    // disegni in tutte le viste: quelle di chi guarda non toccano quella del pilota, né i clic del nastro
    for (const char* w : {"divina", "frontale", "alta", "carta", "sensore", "basso", "console_s", "console_d", "esterna", "esterna", "esterna", "esterna", "esterna", "esterna", "esterna", "pilota"}) {
        CAPTURE(w);
        r.scegli_vista(w);
        r.disegna(t, 0.5, {});
    }
    r.segui(true);
    r.scegli_vista("divina");
    r.disegna(t, 0.5, {});
    CHECK(r.dal_vivo().volo().vista() == "frontale");
    r.salta(120.0);
    r.completa();
    CHECK(r.impronta() == a);
    r.salta(210.0);
    r.completa();
    CHECK(r.impronta() == b);
    // dallo stesso punto, 5 s in vista frontale o divina: stessa impronta
    ComandiBanco f;
    f.vista = "frontale";
    r.passo(f, DT);
    for (int i = 0; i < 300; ++i) {
        r.passo({}, DT);
        if (i % 50 == 0) r.disegna(t, 0.5, {});
    }
    const std::uint64_t c = r.impronta();
    r.salta(210.0);
    r.completa();
    for (int i = 0; i < 301; ++i) r.passo({}, DT);
    CHECK(r.impronta() == c);
}

TEST_CASE("replay: pausa, velocità, eventi, clic sulla linea temporale, Esc") {
    const VoloRegistrato& v = volo_registrato();
    ScenaReplay r(DATI, v.nastro);
    int guardia = 0;
    while (r.stato() == ScenaReplay::Stato::analisi && ++guardia < 100000) r.passo({}, DT);   // l'analisi a pezzi, come in finestra
    REQUIRE(r.stato() == ScenaReplay::Stato::riproduzione);
    CHECK(r.cursore() == 0);
    CHECK_FALSE(r.eventi().empty());
    bool visto = false, arma = false, minaccia = false;
    for (const auto& e : r.eventi()) {
        visto = visto || e.tipo == ScenaReplay::TipoEvento::scoperta;
        arma = arma || e.tipo == ScenaReplay::TipoEvento::arma;
        minaccia = minaccia || e.tipo == ScenaReplay::TipoEvento::minaccia;
    }
    CHECK(visto);
    CHECK(arma);
    CHECK(minaccia);

    for (int i = 0; i < 60; ++i) r.passo({}, DT);
    CHECK(r.cursore() == 60);
    // Spazio: pausa
    ComandiBanco c;
    c.sgancio = true;
    r.passo(c, DT);
    CHECK(r.in_pausa());
    const auto fermo = r.cursore();
    for (int i = 0; i < 30; ++i) r.passo({}, DT);
    CHECK(r.cursore() == fermo);
    r.passo(c, DT);
    CHECK_FALSE(r.in_pausa());
    // Giù: più lento; Su: più veloce. Si tiene il tasto: conta il fronte
    c = {};
    c.volo.dir_y = 1;
    r.passo(c, DT);
    r.passo(c, DT);
    CHECK(r.velocita() == doctest::Approx(0.5));
    r.passo({}, DT);
    r.passo(c, DT);
    CHECK(r.velocita() == doctest::Approx(0.25));
    r.passo({}, DT);
    r.passo(c, DT);
    CHECK(r.velocita() == doctest::Approx(0.25));   // il minimo
    auto da = r.cursore();
    for (int i = 0; i < 40; ++i) r.passo({}, DT);
    CHECK(r.cursore() == da + 10);
    c = {};
    c.volo.dir_y = -1;
    for (int k = 0; k < 6; ++k) {
        r.passo({}, DT);
        r.passo(c, DT);
    }
    CHECK(r.velocita() == doctest::Approx(16.0));
    da = r.cursore();
    for (int i = 0; i < 10; ++i) r.passo({}, DT);
    CHECK(r.cursore() == da + 160);
    // Destra: si salta 2 s prima del prossimo evento; Sinistra: si torna a quello prima
    r.pausa(true);
    const double t0 = r.tempo();
    double atteso = -1.0;
    for (const auto& e : r.eventi())
        if (e.t - 2.0 > t0 + 0.5) {
            atteso = e.t - 2.0;
            break;
        }
    REQUIRE(atteso > 0.0);
    c = {};
    c.volo.dir_x = 1;
    r.passo({}, DT);
    r.passo(c, DT);
    r.completa();
    CHECK(r.tempo() == doctest::Approx(atteso).epsilon(0.001));
    c.volo.dir_x = -1;
    r.passo({}, DT);
    r.passo(c, DT);
    r.completa();
    CHECK(r.tempo() < atteso);
    // il clic sulla linea temporale: a metà, metà del volo
    c = {};
    c.clic = {ClicSchermo::Tipo::sinistro, mezzo_x(divina::STRISCE), divina::STRISCE.y + 14};
    r.passo(c, DT);
    r.completa();
    CHECK(r.tempo() == doctest::Approx(r.durata() / 2.0).epsilon(0.01));
    // il clic su un radar del pannello e M: si sceglie il radar
    Tela t;
    r.disegna(t, 1.0, {});
    c = {};
    c.clic = {ClicSchermo::Tipo::sinistro, divina::PANNELLO.x + 52, divina::PANNELLO.y + 14 + 46 * 2 + 10};
    r.passo(c, DT);
    CHECK(r.radar_scelto() == 2);
    c = {};
    c.mfd_attivo = true;
    r.passo(c, DT);
    CHECK(r.radar_scelto() == 3);
    // G: la carta segue l'aereo; F1: il cockpit; F4: di nuovo la vista divina
    c = {};
    c.vista = "frontale";
    r.passo(c, DT);
    CHECK(r.vista() == "frontale");
    r.disegna(t, 1.0, {});
    c.vista = "divina";
    r.passo(c, DT);
    CHECK(r.vista() == "divina");
    // un nastro alla fine si ferma; Spazio lo riavvolge
    r.salta(r.durata());
    r.completa();
    r.pausa(false);
    r.passo({}, DT);
    r.passo({}, DT);
    CHECK(r.in_pausa());
    CHECK(r.cursore() == r.nastro().passi());
    c = {};
    c.sgancio = true;
    r.passo(c, DT);
    r.completa();
    CHECK(r.cursore() < 60);
    CHECK_FALSE(r.in_pausa());
    // Esc
    CHECK_FALSE(r.uscita());
    c = {};
    c.indietro = true;
    r.passo(c, DT);
    CHECK(r.uscita());
}

TEST_CASE("replay: dal debriefing con R, Esc torna al debriefing") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    m.passo(invio(), DT);
    for (int i = 0; i < 200; ++i) m.passo(comandi_breve(i), DT);
    ComandiBanco c;
    c.fine_missione = true;
    m.passo(c, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    Tela t;
    m.disegna(t, 0.0, {});
    c = {};
    c.volo.riparti = true;
    m.passo(c, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::replay);
    CHECK(m.ingrandita());   // Esc non chiude il programma
    REQUIRE(m.replay());
    m.replay()->completa();
    m.passo({}, DT);
    m.disegna(t, 0.5, {});
    CHECK(&m.palette() == &m.replay()->palette());
    c = {};
    c.indietro = true;
    m.passo(c, DT);
    CHECK(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK_FALSE(m.ingrandita());
    CHECK(m.replay() == nullptr);
    // la nuova missione funziona come sempre
    m.passo(invio(), DT);
    CHECK(m.fase() == ScenaMissione::Fase::briefing);
}

TEST_CASE("replay: R riprende il volo da quell'istante, e il nuovo nastro continua da lì") {
    const VoloRegistrato& v = volo_registrato();
    ScenaReplay r(DATI, v.nastro);
    r.completa();
    r.salta(100.0);
    r.completa();
    const std::uint32_t qui = r.cursore();
    ComandiBanco c;
    c.volo.riparti = true;
    r.passo(c, DT);
    REQUIRE(r.ripreso());
    CHECK(r.stato() == ScenaReplay::Stato::ripreso);
    CHECK(r.dal_vivo().fase() == ScenaMissione::Fase::volo);
    CHECK(r.area_sfera().w == r.dal_vivo().area_sfera().w);
    CHECK(r.ingrandita());   // Esc è suo: in volo apre la pausa
    // ora i comandi sono di chi gioca: una virata che il nastro non contiene, poi la fine
    for (int i = 0; i < 300; ++i) {
        ComandiBanco g;
        g.volo.dir_x = -1;
        r.passo(g, DT);
    }
    Tela t;
    r.disegna(t, 0.5, {});
    c = {};
    c.fine_missione = true;
    r.passo(c, DT);
    REQUIRE(r.dal_vivo().fase() == ScenaMissione::Fase::debriefing);
    const RegistroComandi& n = r.dal_vivo().registro();
    CHECK(n.passi() == qui + 301);
    for (std::uint32_t i = 0; i < qui; i += 97) CHECK(n.al_passo(i) == v.nastro.al_passo(i));
    CHECK(n.al_passo(qui + 10).volo.dir_x == -1);
    // e quel nastro, rigiocato, è fedele e porta allo stesso stato
    ScenaReplay r2(DATI, n);
    r2.completa();
    CHECK_FALSE(r2.divergenza());
    r2.salta(r2.durata());
    r2.completa();
    CHECK(r2.impronta() == r.dal_vivo().impronta());
}

TEST_CASE("replay: un nastro alterato o scritto con altri dati si denuncia") {
    const VoloRegistrato& v = volo_registrato();
    RegistroComandi alterato = v.nastro;
    ComandiBanco c = alterato.al_passo(1000);
    c.volo.cloche_y = 1.0f;
    alterato.altera(900, c);
    ScenaReplay r(DATI, alterato);
    r.completa();
    REQUIRE(r.divergenza());
    CHECK(*r.divergenza() < 60.0);
    Tela t;
    r.disegna(t, 0.0, {});

    RegistroComandi altri = v.nastro;
    altri.testa.dati ^= 1;
    altri.testa.versione = "0.1.0";
    ScenaReplay a(DATI, altri);
    CHECK(a.dati_diversi());
    CHECK(a.versione_diversa());

    // 0.73.1: l'impronta conta anche mondo, carta e traffico aereo. Un nastro di prima porta quella di allora, e coi dati di allora non si denuncia
    std::uint64_t allora = 0;
    const std::uint64_t ora = impronta_dati(DATI, &allora);
    REQUIRE(ora != allora);
    RegistroComandi prima = v.nastro;
    prima.testa.dati = allora;
    prima.testa.versione = "0.73.0";
    CHECK_FALSE(ScenaReplay(DATI, prima).dati_diversi());
    prima.testa.versione = PRIZRAK_VERSIONE;
    CHECK(ScenaReplay(DATI, prima).dati_diversi());
    RegistroComandi dopo = v.nastro;
    dopo.testa.versione = "0.73.0";
    CHECK(ScenaReplay(DATI, dopo).dati_diversi());   // l'impronta nuova su un nastro di prima: non è quella di allora

    RegistroComandi manca = v.nastro;
    manca.testa.missione = "non_esiste";
    CHECK_THROWS_WITH_AS(ScenaReplay(DATI, manca), doctest::Contains("non_esiste"), std::runtime_error);
}

TEST_CASE("replay: l'impronta dei dati cambia coi dati, non coi comandi") {
    namespace fs = std::filesystem;
    const fs::path d = fs::temp_directory_path() / "prizrak_prova_dati";
    fs::remove_all(d);
    fs::create_directories(d / "radar");
    fs::create_directories(d / "comandi");
    std::ofstream(d / "radar" / "a.toml") << "x = 1\n";
    std::ofstream(d / "comandi" / "c.toml") << "tasto = 1\n";
    const std::uint64_t h = impronta_dati(d.string());
    CHECK(h == impronta_dati(d.string()));
    std::ofstream(d / "comandi" / "c.toml") << "tasto = 2\n";
    CHECK(impronta_dati(d.string()) == h);
    std::ofstream(d / "radar" / "a.toml") << "x = 2\n";
    CHECK(impronta_dati(d.string()) != h);
    // 0.73.1: mondo, carta e traffico aereo decidono urti, strade e voli. Quella di allora non li conta, e senza di loro è la stessa
    const std::uint64_t senza = impronta_dati(d.string());
    std::uint64_t allora = 0;
    CHECK(impronta_dati(d.string(), &allora) == senza);
    CHECK(allora == senza);
    for (const char* c : {"mondo", "carta", "traffico_aereo"}) {
        fs::create_directories(d / c);
        std::ofstream(d / c / "x.toml") << "y = 1\n";
        const std::uint64_t prima = impronta_dati(d.string());
        std::ofstream(d / c / "x.toml") << "y = 2\n";
        CHECK(impronta_dati(d.string(), &allora) != prima);
        CHECK(allora == senza);
    }
    fs::remove_all(d);
}

TEST_CASE("radar: la stima è il passaggio vero, senza estrazioni; la bolla ha lobi, notch e terreno") {
    DatiRadar dr;
    dr.nome = "prova";
    dr.r_rif_km = 100.0;
    dr.sigma_rif = 1.0;
    dr.pd_rif = 0.5;
    dr.elaborazione = Elaborazione::mti;
    dr.v_min = 15.0;
    Radar rd(dr, 1, 0.0, 0.0, 100.0);
    const Terreno piatto = Terreno::piatto(401, 1000.0, 0.0);
    const FirmaRadar uno = FirmaRadar::costante(1.0);
    BersaglioRadar b;
    b.id = 1;
    b.z = 2000.0;
    b.vx = 250.0;   // verso est
    b.y = 50000.0;
    b.x = 30000.0;
    // la stima coincide con ciò che finisce nella storia al passaggio del fascio
    const Passaggio st = rd.stima(b, uno, piatto);
    CHECK(st.visibile);
    CHECK_FALSE(st.nel_notch);
    CHECK(st.pd > 0.0);
    std::vector<BersaglioRadar> bb{b};
    for (double t = 0.0; t < 12.0; t += DT) rd.passo(t, DT, bb, uno, piatto, 7);
    REQUIRE_FALSE(rd.storia(1).empty());
    CHECK(rd.storia(1).back().pd == doctest::Approx(st.pd));
    CHECK(rd.storia(1).back().snr == doctest::Approx(st.snr));
    // la bolla: σ costante e velocità verso est: 100 km di raggio, tranne il notch a nord e a sud
    constexpr int RAGGI = 72;
    const auto bo = rd.bolla(b, uno, piatto, RAGGI);
    REQUIRE(bo.size() == RAGGI);
    CHECK(bo[0].notch);            // nord: la velocità è tutta di traverso
    CHECK(bo[0].r == 0.0);
    CHECK(bo[36].notch);           // sud
    CHECK_FALSE(bo[18].notch);     // est
    CHECK(bo[18].r == doctest::Approx(100000.0).epsilon(0.01));
    CHECK(bo[54].r == doctest::Approx(100000.0).epsilon(0.01));
    // la soglia è quella della Pd: su quel bordo la stima dà proprio 0,5
    BersaglioRadar ai = b;
    ai.x = bo[18].r;
    ai.y = 0.0;
    CHECK(rd.stima(ai, uno, piatto).pd == doctest::Approx(0.5).epsilon(0.01));
    // quattro volte la σ: la portata cresce di √2, come dice la radice quarta su 4
    const auto gr = rd.bolla(b, FirmaRadar::costante(4.0), piatto, RAGGI);
    CHECK(gr[18].r / bo[18].r == doctest::Approx(std::sqrt(2.0)).epsilon(0.01));
    // basso sulla Terra curva: l'orizzonte taglia la bolla
    b.z = 150.0;
    const auto bassa = rd.bolla(b, uno, piatto, RAGGI);
    CHECK(bassa[18].mascherato);
    CHECK(bassa[18].r < 100000.0);
    BersaglioRadar sopra = b;
    sopra.x = bassa[18].r * 0.97;
    sopra.y = 0.0;
    BersaglioRadar oltre = sopra;
    oltre.x = bassa[18].r * 1.03;
    CHECK(rd.stima(sopra, uno, piatto).visibile);
    CHECK_FALSE(rd.stima(oltre, uno, piatto).visibile);
    // la bolla e la stima non toccano il radar
    const std::uint64_t h = rd.impronta();
    rd.bolla(b, uno, piatto, RAGGI);
    rd.stima(b, uno, piatto);
    CHECK(rd.impronta() == h);
    // un radar a settore vede solo il suo settore
    DatiRadar ds = dr;
    ds.tipo = TipoRadar::settore;
    ds.settore_deg = 90.0;
    Radar rs(ds, 2, 0.0, 0.0, 100.0, 90.0);
    b.z = 2000.0;
    b.vx = 0.0, b.vy = 250.0;
    const auto se = rs.bolla(b, uno, piatto, RAGGI);
    CHECK(se[18].r == 0.0);          // est, il centro del settore: velocità tutta di traverso, nel notch
    CHECK(se[16].r > 0.0);           // dentro il settore, fuori dal notch
    CHECK(se[36].r == 0.0);          // sud: fuori dal settore
}

TEST_CASE("radar: la bolla rispetta i limiti di elevazione, sopra e sotto il radar") {
    DatiRadar dr;
    dr.nome = "prova";
    dr.r_rif_km = 100.0;
    dr.sigma_rif = 1.0;
    dr.elaborazione = Elaborazione::nessuna;
    dr.el_min = -1.0;
    dr.el_max = 30.0;
    const Terreno piatto = Terreno::piatto(601, 1000.0, 0.0);
    const FirmaRadar uno = FirmaRadar::costante(1.0);
    constexpr int RAGGI = 36;
    const auto visto = [&](const Radar& rd, BersaglioRadar b, double r) {
        b.x = rd.x() + r;   // verso est, il raggio 9 su 36
        b.y = rd.y();
        return rd.stima(b, uno, piatto).visibile;
    };
    // alto sopra il radar: il cono di silenzio, che a 5 km di quota non è piccolo
    {
        Radar rd(dr, 1, 0.0, 0.0, 0.0);
        BersaglioRadar b;
        b.id = 1;
        b.z = 5000.0;
        const auto bo = rd.bolla(b, uno, piatto, RAGGI);
        const double atteso = (5000.0 - rd.z()) / std::tan(30.0 * std::numbers::pi / 180.0);
        CHECK(atteso > 8000.0);
        for (const auto& q : bo) CHECK(q.dentro == doctest::Approx(atteso).epsilon(0.001));
        CHECK(bo[9].r == doctest::Approx(100000.0).epsilon(0.01));
        CHECK_FALSE(visto(rd, b, atteso * 0.98));
        CHECK(visto(rd, b, atteso * 1.02));
    }
    // un radar su un crinale, bersaglio sotto di lui: il buco è il limite basso, e il tratto lontano non deve sparire
    {
        Radar rd(dr, 2, 0.0, 0.0, 1000.0);
        BersaglioRadar b;
        b.id = 1;
        b.z = 500.0;
        const auto bo = rd.bolla(b, uno, piatto, RAGGI);
        const double atteso = (rd.z() - 500.0) / std::tan(1.0 * std::numbers::pi / 180.0);
        CHECK(bo[9].dentro == doctest::Approx(atteso).epsilon(0.001));
        CHECK(bo[9].r > 2.0 * atteso);
        CHECK_FALSE(visto(rd, b, atteso * 0.98));
        CHECK(visto(rd, b, atteso * 1.02));
        CHECK(visto(rd, b, bo[9].r * 0.98));
    }
    // un bersaglio raso a un radar alto, oltre l'orizzonte: tutto vuoto, nessun tratto inventato
    {
        DatiRadar dv = dr;
        dv.r_rif_km = 400.0;
        dv.el_min = -0.01;
        Radar rd(dv, 3, 0.0, 0.0, 300.0);
        BersaglioRadar b;
        b.id = 1;
        b.z = 2.0;
        const auto bo = rd.bolla(b, uno, piatto, RAGGI);
        for (const auto& q : bo) {
            CHECK(q.dentro == 0.0);
            CHECK(q.r == 0.0);
        }
    }
}

TEST_CASE("replay: sul volo vero la bolla dice le stesse cose della stima, a ogni radar") {
    // il Prizrak è dentro la bolla di un radar se e solo se il calcolo del passaggio gli dà Pd ≥ 0,5, tranne vicino ai bordi:
    // i raggi sono ogni 5°, e l'aspetto cambia fra un raggio e l'altro
    const VoloRegistrato& v = volo_registrato();
    ScenaReplay r(DATI, v.nastro);
    r.completa();
    int casi = 0, uguali = 0, visti = 0;
    for (double s = 5.0; s < r.durata(); s += 5.0) {
        r.salta(s);
        r.completa();
        const VoloProva& vo = r.dal_vivo().volo();
        const BersaglioRadar b = vo.bersaglio();
        for (const auto& rp : vo.difesa()->radar()) {
            if (!rp->acceso()) continue;
            const auto bo = rp->bolla(b, vo.firma(), vo.terreno(), 72);
            const double dx = b.x - rp->x(), dy = b.y - rp->y();
            const double dist = std::hypot(dx, dy);
            double az = std::atan2(dx, dy) * 180.0 / std::numbers::pi;
            if (az < 0.0) az += 360.0;
            const auto& q = bo[static_cast<std::size_t>(std::lround(az / 5.0)) % 72];
            const Passaggio p = rp->stima(b, vo.firma(), vo.terreno());
            const bool vero = p.visibile && !p.nel_notch && p.pd >= 0.5;
            const bool bolla = q.r > 0.0 && dist >= q.dentro && dist <= q.r;
            ++casi;
            uguali += vero == bolla;
            visti += vero;
        }
    }
    CAPTURE(casi);
    CAPTURE(uguali);
    CAPTURE(visti);
    CHECK(casi > 200);
    CHECK(visti > 20);
    CHECK(static_cast<double>(uguali) / casi > 0.95);
    // l'istante che ha fatto trovare l'errore: a 200 s, 4 km di quota quasi sopra il PAR. Il pannello dice NASCOSTO, e l'aereo
    // deve stare nel buco della sua bolla
    r.salta(200.0);
    r.completa();
    const VoloProva& vo = r.dal_vivo().volo();
    const BersaglioRadar b = vo.bersaglio();
    bool trovato = false;
    for (const auto& rp : vo.difesa()->radar())
        if (rp->dati().nome.find("PAR") != std::string::npos || rp->dati().nome.find("MPQ-50") != std::string::npos) {
            trovato = true;
            CHECK_FALSE(rp->stima(b, vo.firma(), vo.terreno()).visibile);
            const double dist = std::hypot(b.x - rp->x(), b.y - rp->y());
            for (const auto& q : rp->bolla(b, vo.firma(), vo.terreno(), 72))
                if (q.r > 0.0) CHECK(dist < q.dentro);
        }
    CHECK(trovato);
}

TEST_CASE("replay: la vista divina disegna fasci, bolle, lobi e linea temporale") {
    const VoloRegistrato& v = volo_registrato();
    ScenaReplay r(DATI, v.nastro);
    Tela t;
    r.disegna(t, 0.0, {});   // mentre analizza: la barra
    r.completa();
    r.salta(80.0);
    r.completa();
    r.pausa(true);
    r.disegna(t, 1.0, {});
    int ambra = 0, verdi = 0, turchese = 0;
    for (int y = divina::CARTA.y; y < fondo(divina::CARTA); ++y)
        for (int x = divina::CARTA.x; x < destra(divina::CARTA); ++x) {
            const int c = t.at(x, y);
            if (c >= blocco::AMBRA + 2 && c <= blocco::AMBRA + 5) ++ambra;   // retino e contorni
            if (c == blocco::HUD + 6) ++verdi;                              // i fasci
            if (c == blocco::TURCHESE + 6) ++turchese;                      // i lobi
        }
    CHECK(ambra > 200);
    CHECK(verdi > 20);
    CHECK(turchese > 40);
    // pannello e linea temporale non sono vuoti
    int pieni = 0;
    for (int x = divina::STRISCE.x; x < destra(divina::STRISCE); ++x)
        for (int y = divina::STRISCE.y; y < fondo(divina::STRISCE); ++y) pieni += t.at(x, y) != blocco::NERI && t.at(x, y) != blocco::NERI + 1;
    CHECK(pieni > 100);
    // la scena di prima non cambia solo perché si è disegnato
    const std::uint64_t h = r.impronta();
    r.disegna(t, 1.0, {});
    CHECK(r.impronta() == h);
}

TEST_CASE("regole del volo: di serie quelle vere; cambiano la fisica, vanno sul nastro e il replay le rifà") {
    RegoleVolo r;
    CHECK(r.standard());
    CHECK(r.differenze().empty());
    r.consumo = 0.0;
    r.spinta = 1.5;
    r.schianto = false;
    r.danni = 2;
    CHECK_FALSE(r.standard());
    CHECK(r.differenze().find("SPINTA X1.5") != std::string::npos);
    CHECK(r.differenze().find("NESSUN DANNO") != std::string::npos);
    CHECK(RegoleVolo::da_testo(r.in_testo()) == r);
    CHECK(RegoleVolo::da_testo("r_spinta=99\nr_danni=abc\nstrano\n").standard());   // quel che non va resta di serie
    // il consumo a zero non consuma; la spinta in più accelera di più
    const auto vola = [](const RegoleVolo& q) {
        VoloProva v(DATI);
        v.imposta_regole(q);
        v.imposta_partenza(50.53, 9.55, 3000.0, 90.0);
        ComandiBanco c;
        c.volo.quota = true;
        c.volo.manetta_analogica = true;
        c.volo.manetta = 1.0;
        for (int i = 0; i < 600; ++i) {
            v.passo(c, DT);
            c.volo.quota = false;
        }
        return std::pair{v.aereo().carburante(), v.aereo().velocita()};
    };
    const auto base = vola({});
    RegoleVolo secco;
    secco.consumo = 0.0;
    RegoleVolo forte;
    forte.spinta = 1.5;
    RegoleVolo frenato;
    frenato.resistenza = 1.5;
    const auto a = vola(secco), b = vola(forte), d = vola(frenato);
    VoloProva pieno(DATI);
    pieno.imposta_partenza(50.53, 9.55, 3000.0, 90.0);
    CHECK(a.first == doctest::Approx(pieno.aereo().carburante()));
    CHECK(base.first < a.first);
    CHECK(b.second > base.second);
    CHECK(d.second < base.second);
    // senza schianti il suolo regge
    RegoleVolo morbido;
    morbido.schianto = false;
    VoloProva giu(DATI);
    giu.imposta_regole(morbido);
    giu.imposta_partenza(50.53, 9.55, 30.0, 90.0);
    ComandiBanco picchia;
    picchia.volo.dir_y = -1;
    for (int i = 0; i < 600; ++i) giu.passo(picchia, DT);
    CHECK_FALSE(giu.schiantato());
    CHECK(giu.aereo().stato().z >= giu.terreno().quota(giu.aereo().stato().x, giu.aereo().stato().y));
    // sul nastro: la scena le prende al decollo, il replay le rifà senza divergere
    ScenaMissione m(DATI, FILE_MISSIONE);
    m.opzioni_gioco().regole = secco;
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    CHECK_FALSE(m.volo().regole().standard());
    for (int i = 0; i < 400; ++i) m.passo(comandi_breve(i), DT);
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.registro().testa.regole == secco.in_testo());
    const auto riletto = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(riletto.testa.regole == secco.in_testo());
    ScenaReplay rp(DATI, riletto);
    rp.completa();
    CHECK_FALSE(rp.divergenza());
    // cambiate in pausa valgono dal decollo dopo
    ScenaMissione p(DATI, FILE_MISSIONE);
    p.passo(invio(), DT);
    p.opzioni_gioco().regole = forte;
    CHECK(p.volo().regole().standard());
}

TEST_CASE("opzioni estese: ogni voce di ogni scheda si cambia e torna, sta sul foglio e dice che cosa fa") {
    Opzioni o;
    PaginaOpzioni g(o, o);
    int quante = 0;
    for (const auto& v : g.voci()) {
        CAPTURE(v.nome);
        CHECK_FALSE(v.descrizione.empty());
        CHECK(v.r.y + v.r.h <= pagina_opzioni::SERIE.y);
        CHECK(v.r.y >= pagina_opzioni::FOGLIO.y + pagina_opzioni::CIMA_VOCI);
        ++quante;
        if (v.scheda == PaginaOpzioni::joystick) continue;   // vogliono un dispositivo: hanno la loro prova
        const Opzioni prima = o;
        const std::string valore = v.valore();
        v.cambia(1);
        if (o == prima) v.cambia(-1);   // era in fondo alla scala
        CHECK_FALSE(o == prima);
        CHECK(v.valore() != valore);
        o = prima;
    }
    CHECK(quante >= 50);
    // si salvano e si rileggono tutte
    const std::string f = (std::filesystem::temp_directory_path() / "prizrak_prova_opzioni_estese.txt").string();
    o.gamma = 1.3, o.scala_finestra = 3, o.schermo_intero = true, o.vsync = false, o.volume_generale = 4, o.tono_hz = 800.0;
    o.grafica.pixel_per_cella = 7.0, o.grafica.dettaglio_mondo = 1.5, o.grafica.ombre_modelli = false, o.grafica.riflessi = false, o.grafica.fps = false;
    o.regole.firma = 2.0, o.regole.altri_siti = true, o.regole.ghiaccio = false, o.regole.danni = 1;
    o.scrivi(f);
    CHECK(Opzioni::leggi(f, Opzioni{}) == o);
    std::filesystem::remove(f);
    // la grafica arriva al volo subito, e il volo non cambia
    const auto vola = [](const OpzioniGrafica& q) {
        VoloProva v(DATI);
        v.grafica(q);
        for (int i = 0; i < 120; ++i) v.passo({}, DT);
        Tela t;
        v.disegna(t, 0.0, {});
        return v.impronta();
    };
    OpzioniGrafica poca;
    poca.dettaglio_mondo = 0.5, poca.pixel_per_cella = 20.0, poca.riflessi = false, poca.ombre_modelli = false, poca.fps = false;
    const auto i1 = vola({}), i2 = vola(poca);
    vola({});   // il mondo è di tutti: si rimette il dettaglio di serie
    CHECK(i1 == i2);
}


namespace {
// Un volo breve del pilota di prova, col passo che la finestra dà alla simulazione. `come_prima`: la finestra fino alla 0.72.6
// (16 667 µs) e il nastro scritto da quella versione, senza le regole della 0.72.7
RegistroComandi volo_breve(int passi, double dt, bool come_prima, const std::string& versione = PRIZRAK_VERSIONE) {
    ScenaMissione m(DATI, FILE_MISSIONE);
    PilotaProva::regole(m.opzioni_gioco().regole);   // dal nodo 74: non ti abbattono
    m.opzioni_gioco().regole.passo_esatto = !come_prima;
    m.opzioni_gioco().regole.correzioni_0727 = versione == PRIZRAK_VERSIONE;
    m.opzioni_gioco().regole.correzioni_0731 = versione == PRIZRAK_VERSIONE;
    m.opzioni_gioco().regole.effetti_074 = versione == PRIZRAK_VERSIONE;
    m.opzioni_gioco().regole.carico_075 = versione == PRIZRAK_VERSIONE;
    m.opzioni_gioco().regole.aggancio_076 = versione == PRIZRAK_VERSIONE;
    m.opzioni_gioco().regole.guidate_077 = versione == PRIZRAK_VERSIONE;
    m.opzioni_gioco().regole.correzioni_0771 = versione == PRIZRAK_VERSIONE;
    m.opzioni_gioco().regole.sensori_078 = versione == PRIZRAK_VERSIONE;
    m.opzioni_gioco().regole.portata_01012 = versione == PRIZRAK_VERSIONE;   // 0.102.1: i radar d'allora, che un nastro di prima ritrova
    m.passo(invio(), dt);
    PilotaProva pilota;
    for (int i = 0; i < passi && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo()), dt);
    RegistroComandi n = m.registro();
    n.testa.versione = versione;
    n.testa.impronta_finale = m.impronta();   // come se il volo finisse qui: si controlla anche l'impronta finale
    return n;
}

struct Rivisto {
    bool fedele = false;
    double passo = 0.0;
    int letture = 0;
    std::uint64_t impronta = 0;
};
Rivisto rivedi(const RegistroComandi& n, double dt) {
    ScenaReplay r(DATI, n);
    r.passo({}, dt);   // come la finestra: un passo, poi il resto dell'analisi
    r.completa();
    r.salta(r.durata());
    r.completa();
    return {!r.divergenza(), r.passo_nastro(), r.tentativi(), r.impronta()};
}
}  // namespace

TEST_CASE("replay: due nastri omonimi conservano ciascuno la propria scheda in memoria (D78)") {
    RegistroComandi n = volo_breve(120, DT, false);
    n.testa.missione = "prova_d78_omonimi";
    const std::string file = "replay/missioni/dai_nastri/" + n.testa.missione + ".toml";
    REQUIRE_FALSE(std::filesystem::exists(file));

    std::ifstream f(FILE_MISSIONE, std::ios::binary);
    std::ostringstream originale;
    originale << f.rdbuf();
    const std::string prima = originale.str() + "\n# prima scheda\r\n";
    std::string seconda = prima;
    const std::string nome = "\"Porta aperta\"";
    const auto pos = seconda.find(nome);
    REQUIRE(pos != std::string::npos);
    seconda.replace(pos, nome.size(), "\"Seconda scheda\"");

    n.testa.testo_missione = prima;
    ScenaReplay a(DATI, n);
    n.testa.testo_missione = seconda;
    ScenaReplay b(DATI, n);
    CHECK_FALSE(std::filesystem::exists(file));
    a.completa();
    b.completa();
    CHECK(a.dal_vivo().dati_missione().nome == "Porta aperta");
    CHECK(b.dal_vivo().dati_missione().nome == "Seconda scheda");
    a.salta(1.5);
    a.completa();
    a.salta(0.5);
    a.completa();
    CHECK(a.dal_vivo().registro().testa.testo_missione == prima);
    ComandiBanco c;
    c.volo.riparti = true;
    a.passo(c, DT);
    REQUIRE(a.ripreso());
    a.passo({}, DT);
    auto& scena = a.dal_vivo();
    CHECK(scena.registro().testa.missione == n.testa.missione);
    CHECK(scena.registro().testa.testo_missione == prima);
    CHECK(b.dal_vivo().registro().testa.testo_missione == seconda);
    scena.apri_scelta();
    REQUIRE_FALSE(scena.ordini().empty());
    scena.scegli_ordine(0);
    scena.decolla();
    CHECK(scena.registro().testa.testo_missione.empty());
    CHECK_FALSE(std::filesystem::exists(file));
}

TEST_CASE("replay: in finestra e in regia il passo è lo stesso, 1/60 esatto (0.72.7)") {
    // la finestra dà alla scena Orologio::passo(); regia, prove e pilota di prova 1/60: stesso volo
    const Orologio o(1.0 / 60.0);
    REQUIRE(o.passo() == DT);
    const RegistroComandi finestra = volo_breve(60 * 25, o.passo(), false), regia = volo_breve(60 * 25, DT, false);
    CHECK(finestra.in_byte() == regia.in_byte());
    CHECK(finestra.testa.impronta_finale == regia.testa.impronta_finale);
    CHECK(PASSO_FINESTRA_FINO_0726 == 16667.0 * 1e-6);
    CHECK(PASSO_FINESTRA_FINO_0726 != DT);
}

TEST_CASE("replay: un nastro registrato come in finestra torna fedele per tutte e due le strade, con una lettura sola") {
    const RegistroComandi n = volo_breve(60 * 25, Orologio(1.0 / 60.0).passo(), false);
    REQUIRE(n.controlli().size() == 2);
    for (const double dt : {Orologio(1.0 / 60.0).passo(), DT}) {   // il replay in finestra e --istantanea-replay
        const Rivisto r = rivedi(n, dt);
        CHECK(r.fedele);
        CHECK(r.passo == DT);
        CHECK(r.letture == 1);
        CHECK(r.impronta == n.testa.impronta_finale);
    }
}

TEST_CASE("replay: i nastri di prima della 0.72.7 tornano col passo di allora, che si riconosce dai controlli") {
    // fino alla 0.72.6 la finestra andava a 16 667 µs e il pilota di prova a 1/60; il nastro non lo scrive
    const RegistroComandi finestra = volo_breve(60 * 25, DT, true, "0.72.6");
    const RegistroComandi pilota = volo_breve(60 * 25, DT, false, "0.72.6");
    REQUIRE(finestra.controlli().size() == 2);
    REQUIRE(finestra.controlli()[0] != pilota.controlli()[0]);   // il passo cambia il volo già nei primi 10 s
    const Rivisto f = rivedi(finestra, DT), p = rivedi(pilota, DT);
    CHECK(f.fedele);
    CHECK(f.passo == PASSO_FINESTRA_FINO_0726);
    CHECK(f.letture == 2);   // a 1/60 il primo controllo non torna; a 16 667 µs tornano tutti, e l'impronta finale
    CHECK(f.impronta == finestra.testa.impronta_finale);
    CHECK(p.fedele);
    CHECK(p.passo == DT);
    CHECK(p.letture == 1);
    CHECK(p.impronta == pilota.testa.impronta_finale);
    // un nastro di prima sotto i 10 s non ha controlli: lo decide l'impronta finale
    const RegistroComandi corto = volo_breve(60 * 5, DT, true, "0.72.6");
    REQUIRE(corto.controlli().empty());
    const Rivisto c = rivedi(corto, DT);
    CHECK(c.fedele);
    CHECK(c.passo == PASSO_FINESTRA_FINO_0726);
    CHECK(c.letture == 2);
    // un nastro nuovo non si rilegge: dalla 0.72.7 il passo è 1/60 per tutti, e un nastro che non torna diverge e basta
    RegistroComandi nuovo = volo_breve(60 * 12, DT, false);
    nuovo.testa.impronta_finale ^= 1;
    const Rivisto v = rivedi(nuovo, DT);
    CHECK_FALSE(v.fedele);
    CHECK(v.letture == 1);
}

TEST_CASE("replay: un nastro di prima che non torna con nessuno dei due passi diverge, come prima") {
    RegistroComandi n = volo_breve(60 * 12, DT, false, "0.72.6");
    n.testa.impronta_finale ^= 1;   // i controlli tornano a 1/60, l'impronta finale mai: né a 1/60 né a 16 667 µs
    ScenaReplay r(DATI, n);
    r.completa();
    REQUIRE(r.divergenza());
    CHECK(*r.divergenza() == doctest::Approx(r.durata()));
    CHECK(r.tentativi() == 3);           // 1/60, 16 667 µs, poi di nuovo 1/60 per rivederlo
    CHECK(r.passo_nastro() == DT);
    CHECK(r.stato() == ScenaReplay::Stato::riproduzione);
}
