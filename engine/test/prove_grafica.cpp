#include <string>

#include "banco_prova.hpp"
#include "volo_prova.hpp"
#include "doctest.h"
#include "grafica/caratteri.hpp"
#include "grafica/palette.hpp"
#include "grafica/tela.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
}

TEST_CASE("palette e colormap della guida di stile") {
    const auto p = Palette::carica(DATI + "/stile/palette_giorno.pal");
    CHECK(p.rgb(0) == std::array<std::uint8_t, 3>{0, 0, 0});   // EGA nero
    const auto luce = Colormap::carica(DATI + "/stile/luce.cmap", LIVELLI_LUCE);
    // a luce normale l'indice resta sé stesso; al buio la rampa scende verso il suo fondo
    CHECK(luce(LUCE_NORMALE, blocco::PRATO + 6) == blocco::PRATO + 6);
    CHECK(luce(0, blocco::PRATO + 6) == blocco::PRATO);
    CHECK_THROWS(Palette::carica(DATI + "/stile/luce.cmap"));
}

TEST_CASE("caratteri: misura come tools/stile/caratteri.py, glifi mancanti come «?»") {
    const auto f = Carattere::carica(DATI + "/stile/caratteri/fosforo_5x7.fnt");
    CHECK(f.misura("ABC") == 18);   // monospazio 6
    const auto b7 = Carattere::carica(DATI + "/stile/caratteri/gost_b7.fnt");
    CHECK(b7.ha(U'Я'));
    CHECK(b7.ha(U'°'));
    Tela t(64, 16);
    const int x = b7.disegna(t, 0, 2, "Ж", 7);   // nessuna Ж: si disegna «?»
    CHECK(x > 0);
    int accesi = 0;
    for (int y = 0; y < 16; ++y)
        for (int xx = 0; xx < 64; ++xx) accesi += t.at(xx, y) == 7;
    CHECK(accesi > 0);
}

TEST_CASE("utf8: decodifica di lettere accentate e cirillico") {
    const auto v = decodifica_utf8("aèЯ°");
    REQUIRE(v.size() == 4);
    CHECK(v[1] == U'è');
    CHECK(v[2] == U'Я');
    CHECK(v[3] == U'°');
}

TEST_CASE("tela: ritaglio e linee") {
    Tela t(10, 10);
    t.imposta_ritaglio({2, 2, 4, 4});
    t.rettangolo_pieno(0, 0, 10, 10, 5);
    CHECK(t.at(1, 1) == 0);
    CHECK(t.at(2, 2) == 5);
    CHECK(t.at(6, 6) == 0);
    t.togli_ritaglio();
    t.linea(0, 9, 9, 0, 3);
    CHECK(t.at(9, 0) == 3);
}

TEST_CASE("banco di prova: si disegna senza finestra e resta deterministico") {
    auto corsa = [] {
        BancoProva b(DATI);
        ComandiBanco c;
        c.brandeggio.dir_x = 1;
        for (int i = 0; i < 120; ++i) b.passo(c, 1.0 / 60.0);
        Tela t;
        b.disegna(t, 0.5, {});
        std::uint64_t h = 1469598103934665603ull;
        for (int i = 0; i < LARGHEZZA_TELA * ALTEZZA_TELA; ++i) h = (h ^ t.dati()[i]) * 1099511628211ull;
        return std::pair{b.impronta(), h};
    };
    CHECK(corsa() == corsa());
}

TEST_CASE("volo: la torretta lasciata resta sul punto del terreno mentre l'aereo vola") {
    VoloProva v(DATI);
    ComandiBanco c;
    c.brandeggio.asse_y = -0.6;   // in basso per un secondo
    for (int i = 0; i < 60; ++i) v.passo(c, 1.0 / 60.0);
    c = {};
    for (int i = 0; i < 30; ++i) v.passo(c, 1.0 / 60.0);   // il servo raggiunge il punto agganciato
    REQUIRE(v.punto_stabilizzato().has_value());
    const auto p = *v.punto_stabilizzato();
    for (int i = 0; i < 180; ++i) v.passo(c, 1.0 / 60.0);   // tre secondi di volo, 700 m più avanti
    const auto g = v.punto_guardato();
    REQUIRE(g.has_value());
    CHECK(std::hypot((*g)[0] - p[0], (*g)[1] - p[1]) < 60.0);
    CHECK(!v.schiantato());
}

TEST_CASE("volo: la scena intera è deterministica") {
    auto corsa = [] {
        VoloProva v(DATI);
        for (int i = 0; i < 300; ++i) {
            ComandiBanco c;
            c.volo.dir_x = i < 30 ? 1 : 0;
            c.volo.dir_y = i > 60 && i < 150 ? 1 : 0;
            c.brandeggio.dir_x = i % 50 < 5 ? 1 : 0;
            v.passo(c, 1.0 / 60.0);
        }
        return v.impronta();
    };
    CHECK(corsa() == corsa());
}
