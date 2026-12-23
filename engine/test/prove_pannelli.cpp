#include <set>
#include <algorithm>
#include <cmath>
#include <numbers>

#include "disposizioni.hpp"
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
        for (int x = 2; x < LARGHEZZA_TELA - 2; ++x)
            if (t.at(x, y) != VUOTO) {
                bool c_e = false;
                for (int k = -2; k <= 2; ++k) c_e = c_e || t.at(LARGHEZZA_TELA - 1 - x + k, y) != VUOTO;
                diversi += !c_e;
            }
    CHECK(diversi == 0);
    // l'apice del davanzale: 2,5 m davanti all'occhio e 46 cm più in basso
    const auto o = c.calotta();
    const int apice = mezzo_y(m) + static_cast<int>(std::lround(FOCALE_MONDO * (o.occhio[2] - o.avanti[2]) / (o.avanti[0] - o.occhio[0])));
    CHECK(t.at(480, apice + 6) != VUOTO);
    CHECK(t.at(460, apice - 6) == VUOTO);
    // niente arco trasversale: la riga in cima è vetro, salvo i due montanti (fino alla 1.7.0 vi arrivavano due giunzioni sottili)
    int coperti = 0;
    for (int x = 0; x < LARGHEZZA_TELA; ++x) coperti += t.at(x, 1) != VUOTO;
    CHECK(coperti < 40);
}

TEST_CASE("calotta: i montanti sono tubi verniciati con almeno quattro gradini di rampa, più spessi in basso e fuori dal vetro dell'HUD; il vetro tinge il mondo senza coprirlo") {
    const Cockpit c(DATI);
    Tela t;
    t.riempi(VUOTO);
    c.disegna_vetro(t, "frontale");
    const Rettangolo m = c.zona("frontale", "mondo"), hud = c.zona("frontale", "hud");
    // 1.8.0: il montante di una riga, da sinistra: dove comincia, quanto è largo, quanti colori ha
    struct Fascia { int x = -1, largo = 0; std::set<int> colori; };
    const auto fascia = [&](int y, bool destro) {
        Fascia q;
        for (int i = 0; i < LARGHEZZA_TELA / 2; ++i) {
            const int x = destro ? LARGHEZZA_TELA - 1 - i : i;
            if (t.at(x, y) == VUOTO) {
                if (q.largo) break;
                continue;
            }
            if (!q.largo) q.x = x;
            ++q.largo, q.colori.insert(t.at(x, y));
        }
        return q;
    };
    for (const bool destro : {false, true})
        for (const int y : {m.y + 8, m.y + 100, m.y + 200, m.y + 280}) {
            CAPTURE(y);
            const Fascia q = fascia(y, destro);
            REQUIRE(q.largo > 0);
            CHECK(q.largo < 40);
            // un tubo, non una striscia: almeno quattro gradini della vernice (docs/14 §4)
            CHECK(std::count_if(q.colori.begin(), q.colori.end(), [](int k) { return k >= blocco::SUKHOI && k < blocco::SUKHOI + 8; }) >= 4);
        }
    CHECK(fascia(m.y + 280, false).largo > fascia(m.y + 8, false).largo + 2);
    // fuori dal vetro dell'HUD: fino alla 1.7.0 ne tagliavano gli angoli alti, dove stanno il modo e l'arma. Dentro si vede solo il muso, in basso
    int sul_vetro = 0;
    for (int y = hud.y; y < hud.y + hud.h - 30; ++y)
        for (int x = hud.x; x < hud.x + hud.w; ++x) sul_vetro += t.at(x, y) != VUOTO;
    CHECK(sul_vetro == 0);

    // la tinta: senza tabella di luce niente; con la tabella ogni pixel è quello di prima o la sua versione più scura, mai un colore fisso
    const auto luce = Colormap::carica(DATI + "/stile/luce.cmap", LIVELLI_LUCE);
    const auto mondo = static_cast<std::uint8_t>(blocco::PRATO + 6);
    Tela chiara, tinta;
    chiara.riempi(mondo);
    tinta.riempi(mondo);
    c.disegna_vetro(chiara, "frontale");
    c.disegna_vetro(tinta, "frontale", &luce);
    int tinti_centro = 0, tinti_lato = 0, area_centro = 0, area_lato = 0, estranei = 0;
    for (int y = m.y + 10; y < m.y + 120; ++y)
        for (int x = 0; x < LARGHEZZA_TELA; ++x) {
            if (chiara.at(x, y) != mondo) continue;   // il telaio
            const bool cambiato = tinta.at(x, y) != mondo;
            estranei += cambiato && tinta.at(x, y) != luce(22, mondo) && tinta.at(x, y) != luce(20, mondo) && tinta.at(x, y) != luce(18, mondo);
            if (x > 440 && x < 520) area_centro++, tinti_centro += cambiato;
            if (x < 40) area_lato++, tinti_lato += cambiato;
        }
    CHECK(estranei == 0);
    REQUIRE(area_centro > 0);
    REQUIRE(area_lato > 0);
    CHECK(tinti_centro > 0);
    CHECK(tinti_lato > 0);
    // davanti, dov'è l'HUD, meno che di lato
    CHECK(static_cast<double>(tinti_centro) / area_centro < static_cast<double>(tinti_lato) / area_lato);
    // il cielo la tabella di luce non lo tocca: si tinge lo stesso, salendo nella sua rampa
    const auto azzurro = static_cast<std::uint8_t>(blocco::CIELO + 10);
    Tela cielo;
    cielo.riempi(azzurro);
    c.disegna_vetro(cielo, "frontale", &luce);
    int scuriti = 0;
    for (int x = 440; x < 520; ++x)
        for (int y = m.y + 10; y < m.y + 120; ++y) scuriti += cielo.at(x, y) >= blocco::CIELO && cielo.at(x, y) < azzurro;
    CHECK(scuriti > 0);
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
        for (int x = 2; x < LARGHEZZA_TELA - 2; ++x)
            if (a.at(x, y) != VUOTO) {
                ++davanzale;
                bool c_e = false;
                for (int k = -2; k <= 2; ++k) c_e = c_e || b.at(LARGHEZZA_TELA - 1 - x + k, y) != VUOTO;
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
    CHECK(t.at(480, 300) != VUOTO);
}

TEST_CASE("pannelli: ogni comando risponde al clic e ha il suo aiuto") {
    Volo f;
    VoloProva& v = f.v;
    // la vista F7: baie e armamento
    v.passo(vista("basso"), DT);
    CHECK_FALSE(v.baie_aperte());
    v.passo(sul(v, "basso", "armi", 102, 48), DT);
    f.avanti(3.0);
    CHECK(v.baie_aperte());
    v.passo(sul(v, "basso", "armi", 102, 48), DT);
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
    v.puntatore({a.x + 102, a.y + 48, VoloProva::AIUTO_DOPO_S + 0.1});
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
    m.passo(sul(v, "basso", "armi", 102, 48), DT);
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

TEST_CASE("cockpit col mouse: ogni parte di ogni vista risponde, dice che cos'è, e nessuna copre l'altra") {
    Volo f;
    VoloProva& v = f.v;
    const Cockpit& c = v.cockpit();
    using T = Cockpit::TipoElemento;
    int provati = 0;
    for (const auto& vi : c.viste()) {
        v.passo(vista(vi.c_str()), DT);
        for (const auto& e : Cockpit::elementi()) {
            const Rettangolo z = c.zona(vi, e.zona);
            if (z.w <= 0 || (e.zona_w > 0 && e.zona_w != z.w)) continue;   // le due palpebre, larga e in cornice, hanno le loro righe
            CAPTURE(vi);
            CAPTURE(e.id);
            const int px = e.w > 0 ? z.x + e.x + e.w / 2 : z.x + z.w / 2, py = e.w > 0 ? z.y + e.y + e.h / 2 : z.y + z.h / 2;
            CHECK(px >= 0);
            CHECK(py >= 0);
            CHECK(px < LARGHEZZA_TELA);
            CHECK(py < ALTEZZA_TELA);
            // al centro c'è lui, e dice che cosa fa, o che cosa segna
            const auto q = c.comando_sotto(vi, px, py);
            CHECK(q.id == e.id);
            if (e.tipo == T::strumento) {
                CHECK_FALSE(v.lettura(std::string(e.id)).empty());
                CHECK_FALSE(VoloProva::funzione_strumento(std::string(e.id)).empty());
            } else {
                CHECK_FALSE(VoloProva::aiuto_comando(std::string(e.id)).empty());
            }
            ++provati;
        }
    }
    CHECK(provati > 160);
}

TEST_CASE("cockpit col mouse: chi non ha un sistema dietro si muove e resta dov'è, e il volo non cambia") {
    Volo f;
    VoloProva& v = f.v;
    const Cockpit& c = v.cockpit();
    using T = Cockpit::TipoElemento;
    for (const char* vi : {"basso", "console_s", "console_d"}) {
        v.passo(vista(vi), DT);
        for (const auto& e : Cockpit::elementi()) {
            const Rettangolo z = c.zona(vi, e.zona);
            if (z.w <= 0 || e.posizioni <= 0 || e.id == "pompa_acc") continue;
            CAPTURE(e.id);
            const int prima = v.posizione_comando(e.id);
            if (e.tipo == T::leva) {
                // (0.84.3: una leva con tre posizioni, SOCCORSO, gira fra tutte: tanti clic quante posizioni e torna dov'era)
                v.passo(clic(z.x + e.x + e.w / 2, z.y + e.y + e.h / 2), DT);
                CHECK(v.posizione_comando(e.id) == (e.posizioni > 2 ? (prima + 1) % e.posizioni : 1 - prima));
                for (int i = 1; i < std::max(e.posizioni, 2); ++i) v.passo(clic(z.x + e.x + e.w / 2, z.y + e.y + e.h / 2), DT);
                CHECK(v.posizione_comando(e.id) == prima);
            } else {
                // a destra del centro avanti, a sinistra indietro; ai fine corsa si ferma
                v.passo(clic(z.x + e.x + e.w - 2, z.y + e.y + e.h / 2), DT);
                CHECK(v.posizione_comando(e.id) == std::min(prima + 1, e.posizioni - 1));
                for (int i = 0; i < e.posizioni + 1; ++i) v.passo(clic(z.x + e.x + 1, z.y + e.y + e.h / 2), DT);
                CHECK(v.posizione_comando(e.id) == 0);
            }
        }
    }
    // lo stesso: due voli con gli stessi clic sono uguali, e una manopola senza sistema non tocca la simulazione
    const auto volo = [](bool tocca) {
        Volo g;
        g.v.passo(vista("console_s"), DT);
        const Rettangolo z = g.v.cockpit().zona("console_s", "radio");
        g.v.passo(tocca ? clic(z.x + 212, z.y + 48) : ComandiBanco{}, DT);
        g.avanti(0.5);
        return g.v.impronta();
    };
    CHECK(volo(true) == volo(true));
    CHECK(volo(true) == volo(false));
}

TEST_CASE("cockpit col mouse: generatori, batteria, pompe, radar, carrello, contromisure e tasti delle manette fanno quel che dicono") {
    Volo f;
    VoloProva& v = f.v;
    v.passo(vista("console_d"), DT);
    // generatori: staccati tutti e due si va a batteria; staccata anche lei, i comandi sono morti
    CHECK(v.avionica().bus());
    v.passo(sul(v, "console_d", "elettrico", 30, 48), DT);
    v.passo(sul(v, "console_d", "elettrico", 70, 48), DT);
    v.passo({}, DT);
    CHECK_FALSE(v.avionica().bus());
    CHECK(v.avionica().su_batteria());
    CHECK(v.avionica().comandi_vivi());
    v.passo(sul(v, "console_d", "elettrico", 110, 48), DT);
    CHECK_FALSE(v.avionica().comandi_vivi());
    v.passo(sul(v, "console_d", "elettrico", 110, 48), DT);
    v.passo(sul(v, "console_d", "elettrico", 30, 48), DT);
    v.passo(sul(v, "console_d", "elettrico", 70, 48), DT);
    v.passo({}, DT);
    CHECK(v.avionica().bus());
    // il selettore del radar: spento, poi i modi
    CHECK_FALSE(v.radar_meteo_emette());
    const Rettangolo rz = v.cockpit().zona("console_d", "radar_pannello");
    v.passo(clic(rz.x + 46, rz.y + 50), DT);   // 0.83.1: il comando si è spostato col riordino delle scritte
    CHECK(v.radar_meteo_emette());
    v.passo(clic(rz.x + 16, rz.y + 50), DT);
    CHECK_FALSE(v.radar_meteo_emette());
    v.passo(clic(rz.x + 16, rz.y + 50), DT);
    CHECK_FALSE(v.avionica().inserito(Avionica::radar_meteo));
    v.passo(clic(rz.x + 46, rz.y + 50), DT);   // 0.83.1: il comando si è spostato col riordino delle scritte
    CHECK(v.avionica().inserito(Avionica::radar_meteo));
    // il Relyef sotto il coperchio
    v.passo(clic(rz.x + 160, rz.y + 50), DT);
    CHECK_FALSE(v.avionica().inserito(Avionica::relyef));
    v.passo(clic(rz.x + 160, rz.y + 50), DT);
    CHECK(v.avionica().inserito(Avionica::relyef));
    // la pompa di un serbatoio: quel che c'è dentro non arriva, e torna
    v.passo(vista("console_s"), DT);
    const double kg0 = v.aereo().carburante();
    const double t0 = v.sistemi().serbatoio_kg(0);
    REQUIRE(t0 > 0.0);
    v.passo(sul(v, "console_s", "carburante_pompe", 24, 45), DT);
    CHECK(v.sistemi().pompa_spenta(0));
    CHECK(v.aereo().carburante() == doctest::Approx(kg0 - t0).epsilon(0.005));
    v.passo(sul(v, "console_s", "carburante_pompe", 24, 45), DT);
    CHECK_FALSE(v.sistemi().pompa_spenta(0));
    CHECK(v.aereo().carburante() == doctest::Approx(kg0).epsilon(0.005));
    // contromisure: due alla volta di serie, e il tasto sulla manetta è dove sta la manetta
    // 0.83: LANCIO fa partire il programma (di serie il 2: due salve a 2 s), e le cartucce d'una salva escono a un decimo di secondo
    v.passo(sul(v, "console_s", "contromisure", 144, 68), DT);
    for (int i = 0; i < 12; ++i) v.passo({}, DT);
    CHECK(v.cartucce_chaff() == 22);
    CHECK(v.cartucce_bengala() == 16);
    for (int i = 0; i < 150; ++i) v.passo({}, DT);
    CHECK(v.cartucce_chaff() == 20);
    CHECK(v.cartucce_bengala() == 14);
    const StrumentiVolo s = [&] {
        StrumentiVolo q;
        q.manetta[0] = q.manetta[1] = 0.5;
        return q;
    }();
    const Rettangolo m = v.cockpit().zona("console_s", "manette");
    const int gy = m.y + 160 - 35;
    CHECK(v.cockpit().comando_sotto("console_s", m.x + 48, gy + 8, &s).id == "man_radar");
    CHECK(v.cockpit().comando_sotto("console_s", m.x + 108, gy + 8, &s).id == "man_campo");
    CHECK(v.cockpit().comando_sotto("console_s", m.x + 48, gy + 8).id == "manetta");
    // le manette tenute seguono la mano
    v.passo(clic(m.x + 56, m.y + 183 - 42), DT);
    ComandiBanco tira;
    tira.clic = {ClicSchermo::Tipo::trascina, m.x + 56, m.y + 183 - 14};
    v.passo(tira, DT);
    v.passo({}, DT);
    CHECK(v.strumenti().manetta[0] == doctest::Approx(0.2).epsilon(0.05));
    ComandiBanco lascia;
    lascia.clic = {ClicSchermo::Tipo::rilascia, 0, 0};
    v.passo(lascia, DT);
    // il carrello: otto secondi
    v.passo(vista("basso"), DT);
    const Rettangolo am = v.cockpit().zona("basso", "armi");
    CHECK_FALSE(v.carrello_giu());
    v.passo(clic(am.x + 26, am.y + 120), DT);
    CHECK(v.carrello_giu());
    CHECK(v.carrello_in_moto());
    f.avanti(8.1);
    CHECK_FALSE(v.carrello_in_moto());
    // gli strumenti si leggono: il valore resta qualche secondo
    const Rettangolo vz = v.cockpit().zona("basso", "volo");
    v.passo(clic(vz.x + 80, vz.y + 44), DT);
    CHECK(v.lettura_fissa());
    CHECK(v.lettura("kpp").find("BECCHEGGIO") != std::string::npos);
    f.avanti(6.5);
    CHECK_FALSE(v.lettura_fissa());
    // un guasto che lo strumento mostra, la lettura lo mostra: dice quello che segna
    // col puntatore fermo su un comando, l'aiuto; su un quadrante, che cos'è e che cosa segna; sul fondo di un pannello, che pannello è
    v.puntatore({vz.x + 80, vz.y + 44, VoloProva::AIUTO_DOPO_S + 0.1});
    CHECK(v.aiuto_al_puntatore().find("CONVENZIONE SOVIETICA") != std::string::npos);
    CHECK(v.aiuto_al_puntatore().find("BECCHEGGIO") != std::string::npos);
    CHECK(v.aiuto_al_puntatore().find("MANUALE") != std::string::npos);
    v.puntatore({am.x + 3, am.y + 90, VoloProva::AIUTO_DOPO_S + 0.1});
    CHECK(v.aiuto_al_puntatore() == VoloProva::aiuto_pannello("armi"));
    // da fermo da poco, niente; sugli schermi degli MFD e sul mondo, niente
    v.puntatore({vz.x + 80, vz.y + 44, 0.0});
    CHECK(v.aiuto_al_puntatore().empty());
    const Rettangolo sc = v.cockpit().interno("basso", "mfd_s");
    v.puntatore({sc.x + sc.w / 2, sc.y + sc.h / 2, VoloProva::AIUTO_DOPO_S + 0.1});
    CHECK(v.aiuto_al_puntatore().empty());
    v.puntatore({320, 10, VoloProva::AIUTO_DOPO_S + 0.1});
    CHECK(v.aiuto_al_puntatore().empty());
}

TEST_CASE("cockpit col mouse: POT.RID, REG., il modo del calcolatore e la sequenza dei serbatoi (0.72.4)") {
    Volo f;
    VoloProva& v = f.v;
    // POT.RID: in ogni modo un terzo della potenza, come RID
    v.passo(vista("console_d"), DT);
    CHECK(v.posizione_comando("pot_rid") == 0);
    CHECK_FALSE(v.radar_meteo_ridotto());
    v.passo(sul(v, "console_d", "radar_pannello", 113, 48), DT);   // 0.83.1: il comando si è spostato col riordino delle scritte
    CHECK(v.radar_meteo_ridotto());
    v.passo(sul(v, "console_d", "radar_pannello", 113, 48), DT);   // 0.83.1: il comando si è spostato col riordino delle scritte
    CHECK_FALSE(v.radar_meteo_ridotto());
    // REG.: giù, il nastro si ferma e il tasto della pagina REG non lo riaccende; su, riparte
    REQUIRE(v.nastro_acceso());
    v.passo(sul(v, "console_d", "ossigeno", 500, 50), DT);
    CHECK_FALSE(v.registratore_acceso());
    CHECK_FALSE(v.nastro_acceso());
    v.passo(sul(v, "console_d", "ossigeno", 500, 50), DT);
    CHECK(v.registratore_acceso());
    CHECK(v.nastro_acceso());
    // il calcolatore: in RIT la guida va alla Sosna, in NAV torna al prossimo punto
    const PistaGuida base = v.pista_sosna();
    REQUIRE_FALSE(base.nome.empty());
    v.imposta_rotta({{"1", v.aereo().stato().x + 30000.0, v.aereo().stato().y, -1.0, 0}}, 2000.0);
    REQUIRE(v.punto_guida());
    CHECK(v.punto_guida()->nome == "1");
    for (int i = 0; i < 2; ++i) v.passo(sul(v, "console_d", "navigazione_pnk", 50, 74), DT);
    CHECK(v.posizione_comando("nav_modo") == 2);
    REQUIRE(v.punto_guida());
    CHECK(v.punto_guida()->x == base.x);
    CHECK(v.punto_guida()->y == base.y);
    for (int i = 0; i < 2; ++i) v.passo(sul(v, "console_d", "navigazione_pnk", 22, 74), DT);   // 0.83.1: il comando si è spostato col riordino delle scritte
    CHECK(v.posizione_comando("nav_modo") == 0);
    CHECK(v.punto_guida()->nome == "1");
    // la sequenza: la leva sui motori e il selettore sulle pompe sono la stessa cosa. MAN vuota T0 per primo, e il baricentro arretra
    v.passo(vista("basso"), DT);
    CHECK(v.sistemi().dx_baricentro() == 0.0);
    v.passo(sul(v, "basso", "motori", 288, 51), DT);
    CHECK(v.posizione_comando("seq_aut") == 0);
    CHECK(v.posizione_comando("seq_pompe") == 1);
    CHECK(v.sistemi().sequenza_manuale());
    const double t0 = v.sistemi().serbatoio_kg(0), t1 = v.sistemi().serbatoio_kg(1);
    f.avanti(60.0);
    CHECK(v.sistemi().serbatoio_kg(0) < t0 - 10.0);
    CHECK(v.sistemi().serbatoio_kg(1) == t1);
    CHECK(v.sistemi().dx_baricentro() < 0.0);
    CHECK(v.strumenti().baricentro_ok);   // un minuto non basta a spegnere la spia BARIC.
    CHECK(v.lettura("baricentro").find("SEQUENZA MANUALE") != std::string::npos);
    v.passo(vista("console_s"), DT);
    v.passo(sul(v, "console_s", "carburante_pompe", 150, 48), DT);   // 0.83.1: il comando si è spostato col riordino delle scritte
    CHECK(v.posizione_comando("seq_pompe") == 0);
    CHECK(v.posizione_comando("seq_aut") == 1);
    CHECK_FALSE(v.sistemi().sequenza_manuale());
    // i nastri di prima della 0.72.4: le stesse leve non fanno niente
    Volo g;
    RegoleVolo r;
    r.comandi_cabina = false;
    g.v.imposta_regole(r);
    g.v.passo(vista("console_d"), DT);
    g.v.passo(sul(g.v, "console_d", "radar_pannello", 113, 48), DT);   // 0.83.1: il comando si è spostato col riordino delle scritte
    CHECK_FALSE(g.v.radar_meteo_ridotto());
    g.v.passo(sul(g.v, "console_d", "ossigeno", 500, 50), DT);
    CHECK(g.v.nastro_acceso());
    g.v.passo(vista("basso"), DT);
    g.v.passo(sul(g.v, "basso", "motori", 288, 51), DT);
    CHECK_FALSE(g.v.sistemi().sequenza_manuale());
}

TEST_CASE("cartellini: ogni pannello di ogni vista con la strumentazione ne ha uno") {
    Volo f;
    const Cockpit& c = f.v.cockpit();
    for (const char* vi : {"frontale", "basso", "console_s", "console_d"})
        for (const char* z : {"palpebra", "volo", "mfd_s", "mfd_d", "minacce", "armi", "motori", "riserva", "cloche", "manette", "avviamento", "carburante_pompe", "contromisure", "luci", "radio",
                              "navigazione_pnk", "radar_pannello", "guerra_elettronica", "iff", "sensori_alimentazione", "elettrico", "ossigeno"}) {
            const Rettangolo r = c.zona(vi, z);
            if (r.w <= 0) continue;
            CAPTURE(vi);
            CAPTURE(z);
            CHECK(c.pannello_sotto(vi, r.x + 1, r.y + 1) == z);
            CHECK_FALSE(VoloProva::aiuto_pannello(z).empty());
        }
}

