#include <algorithm>
#include <cmath>
#include <numbers>

#include "doctest.h"
#include "grafica/modello.hpp"
#include "grafica/tela.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// La calotta, le viste fisse laterali e i comandi dei pannelli che rispondono al mouse (nodo 13).
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr std::uint8_t VUOTO = blocco::RISERVATI + 2;

ComandiBanco clic(int x, int y) {
    ComandiBanco c;
    c.clic = {ClicSchermo::Tipo::sinistro, x, y};
    return c;
}

ComandiBanco vista(const std::string& id) {
    ComandiBanco c;
    c.vista = id;
    return c;
}

// il punto al centro di un comando: zona più scostamento, come nella tabella di Cockpit::comando_sotto
ComandiBanco sul(const VoloProva& v, const char* vista_id, const char* zona, int dx, int dy) {
    const Rettangolo z = v.cockpit().zona(vista_id, zona);
    REQUIRE(z.w > 0);
    return clic(z.x + dx, z.y + dy);
}

struct Volo {
    VoloProva v{DATI};
    Volo() {
        v.imposta_partenza(50.53, 9.55, 3000.0, 90.0);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
    }
    void avanti(double s) {
        for (int i = 0; i < static_cast<int>(s * 60.0); ++i) v.passo({}, DT);
    }
};
}  // namespace

TEST_CASE("calotta: i vertici sono quelli del tettuccio nel modello") {
    const Cockpit c(DATI);
    const Modello m = Modello::carica(DATI + "/modelli/prizrak.toml");
    std::vector<std::array<double, 3>> vetro;
    for (std::size_t f = 0; f < m.facce.size(); ++f)
        if (m.materiali[static_cast<std::size_t>(m.materiale_faccia[f])].nome == "vetro")
            for (const int i : m.facce[f])
                vetro.push_back({m.vertici[3 * static_cast<std::size_t>(i)], m.vertici[3 * static_cast<std::size_t>(i) + 1], m.vertici[3 * static_cast<std::size_t>(i) + 2]});
    REQUIRE_FALSE(vetro.empty());
    const auto c0 = c.calotta();
    for (const auto& q : {c0.avanti, c0.cima, c0.dietro, c0.fianco, c0.coda}) {
        CAPTURE(q[0]);
        const bool c_e = std::any_of(vetro.begin(), vetro.end(), [&](const auto& w) {
            return std::abs(w[0] - q[0]) < 0.01 && std::abs(w[1] - q[1]) < 0.01 && std::abs(w[2] - q[2]) < 0.01;
        });
        CHECK(c_e);
    }
    // l'occhio sta sotto il vetro, dietro la cima
    CHECK(c0.occhio[0] < c0.cima[0]);
    CHECK(c0.occhio[2] < c0.cima[2]);
}

TEST_CASE("calotta: nel frontale è simmetrica, ha il davanzale dove lo dice la geometria e nessun arco in alto") {
    const Cockpit c(DATI);
    Tela t;
    t.riempi(VUOTO);
    c.disegna_vetro(t, "frontale");
    const Rettangolo m = c.zona("frontale", "mondo");
    // specchiata, a meno di un pixel: il centro dello schermo cade fra due pixel
    int diversi = 0;
    for (int y = m.y; y < m.y + m.h; ++y)
        for (int x = 2; x < 638; ++x)
            if (t.at(x, y) != VUOTO) {
                bool c_e = false;
                for (int k = -2; k <= 2; ++k) c_e = c_e || t.at(639 - x + k, y) != VUOTO;
                diversi += !c_e;
            }
    CHECK(diversi == 0);
    // l'apice del davanzale: 2,5 m davanti all'occhio e 46 cm più in basso
    const auto o = c.calotta();
    const double f = 320.0 / std::tan(32.0 * std::numbers::pi / 180.0);
    const int apice = 150 + static_cast<int>(std::lround(f * (o.occhio[2] - o.avanti[2]) / (o.avanti[0] - o.occhio[0])));
    CHECK(t.at(320, apice + 6) != VUOTO);
    CHECK(t.at(300, apice - 6) == VUOTO);
    // niente arco trasversale: la riga in cima è vetro, salvo le giunzioni
    int coperti = 0;
    for (int x = 0; x < 640; ++x) coperti += t.at(x, 1) != VUOTO;
    CHECK(coperti < 12);
}

TEST_CASE("viste laterali: guardano di lato, sono speculari e lo stesso tasto riporta alla frontale") {
    const Cockpit c(DATI);
    CHECK(c.sguardo("fianco_s").destra == doctest::Approx(-90.0));
    CHECK(c.sguardo("fianco_d").destra == doctest::Approx(90.0));
    CHECK(c.sguardo("frontale").destra == doctest::Approx(0.0));
    Tela a, b;
    a.riempi(VUOTO);
    b.riempi(VUOTO);
    c.disegna_vetro(a, "fianco_s");
    c.disegna_vetro(b, "fianco_d");
    const Rettangolo m = c.zona("fianco_s", "mondo");
    int diversi = 0, davanzale = 0;
    for (int y = m.y; y < m.y + m.h; ++y)
        for (int x = 2; x < 638; ++x)
            if (a.at(x, y) != VUOTO) {
                ++davanzale;
                bool c_e = false;
                for (int k = -2; k <= 2; ++k) c_e = c_e || b.at(639 - x + k, y) != VUOTO;
                diversi += !c_e;
            }
    CHECK(diversi == 0);
    CHECK(davanzale > 500);
    Volo f;
    f.v.passo(vista("fianco_s"), DT);
    CHECK(f.v.vista() == "fianco_s");
    f.v.passo(vista("fianco_d"), DT);
    CHECK(f.v.vista() == "fianco_d");
    f.v.passo(vista("fianco_d"), DT);
    CHECK(f.v.vista() == "frontale");
    // la vista di lato mostra davvero il fuori: disegna terreno, non il fondo
    f.v.passo(vista("fianco_s"), DT);
    Tela t;
    f.v.disegna(t, 0.0, {});
    CHECK(t.at(320, 300) != VUOTO);
}

TEST_CASE("pannelli: ogni comando risponde al clic e ha il suo aiuto") {
    Volo f;
    VoloProva& v = f.v;
    // la vista F7: baie e armamento
    v.passo(vista("basso"), DT);
    CHECK_FALSE(v.baie_aperte());
    v.passo(sul(v, "basso", "armi", 128, 48), DT);
    f.avanti(3.0);
    CHECK(v.baie_aperte());
    v.passo(sul(v, "basso", "armi", 128, 48), DT);
    f.avanti(3.0);
    CHECK_FALSE(v.baie_aperte());
    CHECK(v.armamento_inserito());
    v.passo(sul(v, "basso", "armi", 26, 40), DT);
    CHECK_FALSE(v.armamento_inserito());
    // disinserito: lo sgancio è negato, e l'HUD lo dice
    ComandiBanco s;
    s.sgancio = true;
    v.passo(s, DT);
    f.avanti(4.0);
    CHECK(v.kab_rimaste() == 2);
    CHECK_FALSE(v.baie_aperte());
    v.passo(sul(v, "basso", "armi", 26, 40), DT);
    CHECK(v.armamento_inserito());
    v.passo(s, DT);
    f.avanti(4.0);
    CHECK(v.kab_rimaste() == 1);
    // l'estintore: la spia FUOCO a pulsante, una scarica sola
    v.sistemi_prova().incendia(0);
    CHECK(v.sistemi().motore(0).estintore);
    v.passo(sul(v, "basso", "motori", 22, 116), DT);
    CHECK_FALSE(v.sistemi().motore(0).estintore);
    // la console: motori, postbruciatore, manette
    v.passo(vista("console_s"), DT);
    CHECK(v.aereo().motore_acceso(1));
    v.passo(sul(v, "console_s", "avviamento", 66, 50), DT);
    CHECK_FALSE(v.aereo().motore_acceso(1));
    const auto pb = v.aereo().postbruciatore();
    CHECK(pb <= 0.02);
    v.passo(sul(v, "console_s", "manette", 78, 66), DT);
    const Rettangolo man = v.cockpit().zona("console_s", "manette");
    // l'impugnatura si centra dove si clicca: y+183−70·m
    v.passo(clic(man.x + 56, man.y + 183 - 42), DT);
    CHECK(v.cockpit().comando_sotto("console_s", man.x + 56, man.y + 183 - 42).valore == doctest::Approx(0.6));
    Tela t;
    v.disegna(t, 0.0, {});
    // il frontale: LAS e AP
    v.passo(vista("frontale"), DT);
    const Rettangolo fi = v.cockpit().interno("frontale", "firma");
    CHECK(v.aereo().modo_sau() == ModoSau::quota);
    v.passo(clic(fi.x + 135, fi.y + 57), DT);
    CHECK(v.aereo().modo_sau() == ModoSau::spento);
    ComandiBanco torr;
    torr.torretta = true;
    v.passo(torr, DT);
    f.avanti(4.5);
    CHECK_FALSE(v.laser_acceso());
    v.passo(clic(fi.x + 110, fi.y + 57), DT);
    CHECK(v.laser_acceso());
    // gli aiuti
    for (const char* id : {"inserito", "baie", "mot1", "mot2", "est1", "est2", "fermo_pc", "manetta", "las", "ap"}) {
        CAPTURE(id);
        CHECK_FALSE(VoloProva::aiuto_comando(id).empty());
    }
    CHECK(VoloProva::aiuto_comando("non_esiste").empty());
    // col puntatore fermo su un comando, l'aiuto è il suo
    v.passo(vista("basso"), DT);
    const Rettangolo a = v.cockpit().zona("basso", "armi");
    v.puntatore({a.x + 128, a.y + 48, VoloProva::AIUTO_DOPO_S + 0.1});
    CHECK(v.aiuto_al_puntatore() == VoloProva::aiuto_comando("baie"));
    // fuori dai comandi niente
    CHECK(v.cockpit().comando_sotto("basso", a.x + 2, a.y + 2).id.empty());
    CHECK(v.cockpit().comando_sotto("sensore", a.x + 128, a.y + 48).id.empty());
}

TEST_CASE("pannelli: il clic dentro la finestra a 2× vale il comando che la finestra mostra") {
    Volo f;
    VoloProva& v = f.v;
    v.passo(vista("basso"), DT);
    const Rettangolo a = v.cockpit().zona("basso", "armi");
    v.ingrandisci("armi", a.x + 10, a.y + 10);
    REQUIRE(v.livello_ingrandimento() == 2);
    const Rettangolo fi = v.finestra_ingrandita();
    const Rettangolo so = v.sorgente_ingrandita();
    const int x = a.x + 26, y = a.y + 40;
    REQUIRE(x >= so.x);
    REQUIRE(y >= so.y);
    v.passo(clic(fi.x + (x - so.x) * 2, fi.y + (y - so.y) * 2), DT);
    CHECK_FALSE(v.armamento_inserito());
}

TEST_CASE("pannelli: i clic sono sul nastro e il replay li rifà uguali") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    ComandiBanco inv;
    inv.conferma = true;
    m.passo(inv, DT);
    VoloProva& v = m.volo();
    m.passo(vista("basso"), DT);
    for (int i = 0; i < 60; ++i) m.passo({}, DT);
    m.passo(sul(v, "basso", "armi", 128, 48), DT);
    for (int i = 0; i < 60 * 3; ++i) m.passo({}, DT);
    REQUIRE(v.baie_aperte());
    m.passo(sul(v, "basso", "armi", 26, 40), DT);
    m.passo(vista("console_s"), DT);
    m.passo(sul(v, "console_s", "avviamento", 30, 50), DT);
    REQUIRE_FALSE(v.aereo().motore_acceso(0));
    m.passo(sul(v, "console_s", "manette", 56, 120), DT);
    for (int i = 0; i < 60 * 5; ++i) m.passo({}, DT);
    m.passo(vista("fianco_d"), DT);
    for (int i = 0; i < 60; ++i) m.passo({}, DT);
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    ScenaReplay r(DATI, RegistroComandi::da_byte(m.registro().in_byte()));
    r.completa();
    CHECK_FALSE(r.divergenza());
}
