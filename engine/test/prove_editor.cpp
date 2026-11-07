// La partita veloce e l'editor (nodo 64): lo stesso codice dà la stessa missione, ogni tipo si genera e si gioca, l'editor salva un file che si rilegge uguale
#include "doctest.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>

#include "missione.hpp"
#include "missione_rapida.hpp"
#include "scena_missione.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
const VoloProva& teatro() {
    static const VoloProva v(DATI);
    return v;
}
std::string cartella_prova() {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prove_editor";
    std::filesystem::create_directories(p);
    return p.string();
}
}  // namespace

TEST_CASE("partita veloce: il codice dice tutto, e torna indietro") {
    ParametriRapida p;
    p.tipo = ParametriRapida::colonna, p.ora = ParametriRapida::notte, p.guerra = true, p.in_volo = false, p.teatro_acceso = false, p.seme = 123456789;
    const std::string c = p.codice();
    CHECK(c.size() == 14);
    ParametriRapida q;
    REQUIRE(ParametriRapida::da_codice(c, q));
    CHECK(q.codice() == c);
    CHECK(q.tipo == p.tipo);
    CHECK(q.seme == p.seme);
    CHECK_FALSE(ParametriRapida::da_codice("R-ZZPBA-000001", q));
    CHECK_FALSE(ParametriRapida::da_codice("ciao", q));
}

TEST_CASE("partita veloce: stesso seme, stessa missione; ogni tipo si genera, si legge e passa il confine") {
    const VoloProva& v = teatro();
    const CalendarioAereo cal = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", v.terreno());
    std::set<std::string> bersagli;
    for (int tipo = 1; tipo < ParametriRapida::N_TIPI; ++tipo)
        for (std::uint32_t seme : {1u, 77u, 4242u}) {
            ParametriRapida p;
            p.tipo = tipo, p.seme = seme;
            const MissioneRapida a = genera_rapida(p, DATI, v.terreno(), v.luoghi()), b = genera_rapida(p, DATI, v.terreno(), v.luoghi());
            CHECK(a.toml == b.toml);
            bersagli.insert(a.bersaglio);
            const std::string f = cartella_prova() + "/rapida_" + p.codice() + ".toml";
            std::ofstream(f) << a.toml;
            CAPTURE(p.codice());
            const DatiMissione d = DatiMissione::carica(f, v.terreno());
            REQUIRE(d.rotta.size() == 5);
            CHECK(d.rotta[2].nome == "B");
            for (std::size_t i = 1; i < d.rotta.size(); ++i) CHECK(d.rotta[i].tempo_s > d.rotta[i - 1].tempo_s);
            double px = 0, py = 0;
            v.terreno().metri(d.partenza[0], d.partenza[1], px, py);
            CHECK(cal.a_est(px, py));                               // si parte dalla nostra parte
            CHECK_FALSE(cal.a_est(d.rotta[2].x, d.rotta[2].y));     // il bersaglio è dall'altra
            CHECK(cal.a_est(d.rotta[4].x, d.rotta[4].y));           // e si torna
            CHECK(d.finestra_s > d.rotta[2].tempo_s);
        }
    MESSAGE("bersagli diversi: " << bersagli.size());
    CHECK(bersagli.size() >= 8);
}

TEST_CASE("editor: il file scritto si rilegge uguale") {
    const VoloProva& v = teatro();
    for (const char* m : {"porta_aperta", "colonna_hersfeld", "waldheide", "lauda"}) {
        CAPTURE(m);
        const DatiMissione a = DatiMissione::carica(DATI + "/missioni/" + m + ".toml", v.terreno());
        const std::string f = cartella_prova() + "/" + m + ".toml";
        std::ofstream(f) << a.in_toml();
        const DatiMissione b = DatiMissione::carica(f, v.terreno());
        CHECK(b.nome == a.nome);
        REQUIRE(b.rotta.size() == a.rotta.size());
        for (std::size_t i = 0; i < a.rotta.size(); ++i) {
            CHECK(b.rotta[i].x == doctest::Approx(a.rotta[i].x).epsilon(1e-6));
            CHECK(b.rotta[i].tempo_s == doctest::Approx(a.rotta[i].tempo_s));
        }
        CHECK(b.primari == a.primari);
        CHECK(b.colonna == a.colonna);
        CHECK(b.luogo == a.luogo);
        CHECK(b.righe_modello == a.righe_modello);
        CHECK(b.decollo == a.decollo);
        CHECK(b.ora[0] == a.ora[0]);
    }
}

TEST_CASE("editor: un punto spostato rifà i tempi; si salva altrove, mai sopra i file del gioco") {
    const std::string cartella = cartella_prova() + "/replay";
    std::filesystem::remove_all(cartella + "/missioni");
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.salva_replay_in(cartella);
    m.apri_scelta();
    ComandiBanco zero;
    ComandiBanco e;
    e.mfd_tasto = 9;   // il tasto 0: l'editor dell'ordine scelto
    m.passo(e, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::editor);
    const auto prima = std::filesystem::last_write_time(DATI + "/missioni/porta_aperta.toml");
    // sceglie il punto 1 e lo sposta 40 pixel più in là: il suo tempo cambia
    const DatiMissione& d = m.missione_editor();
    const double t1 = d.rotta[0].tempo_s;
    int sx = 0, sy = 0;
    m.vista_editor().schermo(d.rotta[0].x, d.rotta[0].y, sx, sy);
    ComandiBanco c;
    c.clic = {ClicSchermo::Tipo::sinistro, sx, sy};
    m.passo(c, 1.0 / 60.0);
    MESSAGE("punto 1 a " << sx << "," << sy << " fase " << static_cast<int>(m.fase()) << " x " << m.missione_editor().rotta[0].x);
    c.clic = {ClicSchermo::Tipo::sinistro, sx, sy + 40};
    m.passo(c, 1.0 / 60.0);
    MESSAGE("dopo: fase " << static_cast<int>(m.fase()) << " x " << m.missione_editor().rotta[0].x << " t " << m.missione_editor().rotta[0].tempo_s << " era " << t1);
    CHECK(m.missione_editor().rotta[0].tempo_s != doctest::Approx(t1));
    // salva e prova: il file nuovo nella cartella dell'editor, e si va al briefing
    const auto& v = m.dati_missione();
    (void)v;
    c.clic = {ClicSchermo::Tipo::sinistro, 430 + 10, 64 + 8 * 22 + 5};   // SALVA E PROVA IN VOLO
    m.passo(c, 1.0 / 60.0);
    CHECK(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(std::filesystem::exists(cartella + "/missioni/porta_aperta.toml"));
    CHECK(std::filesystem::last_write_time(DATI + "/missioni/porta_aperta.toml") == prima);
}

TEST_CASE("editor: il consumo della stima è quello del modello, a 850 km/h e bassi") {
    VoloProva v(DATI);
    v.imposta_partenza(50.5, 10.4, 200.0, 250.0);
    v.alla_velocita(850.0);
    ComandiBanco c;
    c.volo.quota = true;
    v.passo(c, 1.0 / 60.0);
    // la manetta che tiene gli 850 km/h: la cerca da sé con la crociera
    c = {};
    c.volo.manetta_analogica = true;
    double manetta = 0.7;
    const double kg0 = v.aereo().carburante();
    for (int i = 0; i < 60 * 120; ++i) {
        const double kmh = v.aereo().velocita_indicata() * 3.6;
        manetta = std::clamp(manetta + (850.0 - kmh) * 0.00002, 0.3, 1.0);
        c.volo.manetta = manetta;
        v.passo(c, 1.0 / 60.0);
    }
    const double kg_s = (kg0 - v.aereo().carburante()) / 120.0;
    MESSAGE("consumo a 850 km/h, 200 m: " << kg_s << " kg/s, manetta " << manetta);
    CHECK(kg_s == doctest::Approx(1.15).epsilon(0.3));
}
