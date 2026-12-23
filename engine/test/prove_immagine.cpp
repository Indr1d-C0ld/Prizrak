// L'immagine finita (nodo 65): i bordi diventano lisci, quel che non è un gradino resta com'è, e i tubi non inventano colori dove non c'è niente
#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <vector>

#include "grafica/immagine.hpp"
#include "grafica/tela.hpp"

using namespace prizrak;

namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;
struct Prova {
    std::vector<std::uint8_t> ind = std::vector<std::uint8_t>(static_cast<std::size_t>(W) * H, 0);
    std::uint32_t lut[256];
    Prova() {
        for (std::uint32_t i = 0; i < 256; ++i) lut[i] = 0xFF000000u | i << 16 | i << 8 | i;
    }
    std::uint8_t& at(int x, int y) { return ind[static_cast<std::size_t>(y) * W + x]; }
};
int grigio(const Immagine& im, int x, int y) { return static_cast<int>(im.pixel()[static_cast<std::size_t>(y) * im.larghezza() + x] & 255u); }
// Il semipiano sotto una retta: dove sta il confine nell'immagine, misurato dalla luce di ogni colonna (o riga), contro dove sta davvero. In pixel della tela.
// La retta passa dal centro della tela: così nelle colonne misurate non ne esce mai
double scarto_del_confine(Prova& p, double m, const OpzioniImmagine& o, int k) {
    const auto vero = [m](double x) { return H / 2 + 0.3 + (x - W / 2.0) * m; };
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) p.at(x, y) = y + 0.5 > vero(x + 0.5) ? 200 : 40;
    Immagine im;
    im.elabora(p.ind.data(), p.lut, o, k);
    double somma = 0.0;
    int n = 0;
    if (std::abs(m) <= 1.0) {
        for (int X = 40 * k; X < (W - 40) * k; ++X) {
            double buio = 0.0;
            for (int Y = 0; Y < H * k; ++Y) buio += (200 - grigio(im, X, Y)) / 160.0;
            const double e = buio / k - vero((X + 0.5) / k);
            somma += e * e, ++n;
        }
    } else {
        for (int Y = 40 * k; Y < (H - 40) * k; ++Y) {
            double chiaro = 0.0;
            for (int X = 0; X < W * k; ++X) chiaro += (grigio(im, X, Y) - 40) / 160.0;
            const double e = chiaro / k - (W / 2.0 + ((Y + 0.5) / k - (H / 2 + 0.3)) / m);
            somma += e * e, ++n;
        }
    }
    return std::sqrt(somma / std::max(n, 1));
}
}  // namespace

TEST_CASE("bordi lisci: la linea vera dietro i gradini, a ogni pendenza") {
    OpzioniImmagine liscio, nudo;
    nudo.bordi_lisci = false;
    for (const double m : {0.047, 0.213, 0.53, 1.07, 2.61, 7.9}) {
        Prova p;
        const double a = scarto_del_confine(p, m, nudo, 4), b = scarto_del_confine(p, m, liscio, 4);
        MESSAGE("pendenza " << m << ": il confine sta lontano dalla linea " << a << " pixel coi pixel nudi, " << b << " coi bordi lisci");
        CHECK(b < a * 0.7);
    }
}

TEST_CASE("bordi lisci: un rettangolo, due retini e una riga di un pixel restano come sono") {
    Prova p;
    for (int y = 100; y < 200; ++y)
        for (int x = 100; x < 300; ++x) p.at(x, y) = 200;
    for (int y = 300; y < 400; ++y)
        for (int x = 100; x < 300; ++x) p.at(x, y) = (x + y) & 1 ? 180 : 60;
    for (int y = 300; y < 400; ++y)
        for (int x = 400; x < 500; ++x) p.at(x, y) = (x % 2 == 0 && y % 2 == 0) ? 100 : 140;   // il retino rado, a puntini
    for (int x = 400; x < 420; ++x) p.at(x, 150) = 220;
    p.at(500, 150) = 220;
    Immagine im;
    im.elabora(p.ind.data(), p.lut, {}, 4);
    std::set<int> visti;
    for (int y = 0; y < im.altezza(); ++y)
        for (int x = 0; x < im.larghezza(); ++x) visti.insert(grigio(im, x, y));
    CHECK(visti == std::set<int>{0, 60, 100, 140, 180, 200, 220});
    CHECK(grigio(im, 100 * 4, 100 * 4) == 200);    // l'angolo è ancora un angolo
    CHECK(grigio(im, 100 * 4 - 1, 100 * 4) == 0);
}

TEST_CASE("bordi lisci: il retino Bayer del gioco resta com'è a tutti i suoi 16 livelli, e dove due livelli si toccano") {
    static constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    for (int livello = 1; livello < 16; ++livello) {
        Prova p;
        // un riquadro al centro su un fondo pieno; le prime due righe e colonne dell'orlo si guardano a parte
        for (int y = 100; y < 300; ++y)
            for (int x = 100; x < 400; ++x) p.at(x, y) = BAYER4[y & 3][x & 3] < livello ? 180 : 60;
        // accanto, il livello dopo: un confine fra due retini
        for (int y = 100; y < 300; ++y)
            for (int x = 400; x < 500; ++x) p.at(x, y) = BAYER4[y & 3][x & 3] < livello + 1 ? 180 : 60;
        Immagine im;
        im.elabora(p.ind.data(), p.lut, {}, 4);
        int mescolati = 0;
        for (int Y = 104 * 4; Y < 296 * 4; ++Y)
            for (int X = 104 * 4; X < 496 * 4; ++X) {
                const int g = grigio(im, X, Y);
                if (g != 180 && g != 60) ++mescolati;
            }
        CAPTURE(livello);
        CHECK(mescolati == 0);
    }
}

TEST_CASE("bordi lisci: il retino non ferma i gradini veri, nemmeno quelli che vi corrono accanto") {
    Prova p;
    static constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    // sotto la retta un pieno chiaro; lontano, un retino
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) p.at(x, y) = y > 100.3 + x * 0.21 ? 200 : x > 500 && y < 80 ? (BAYER4[y & 3][x & 3] < 6 ? 90 : 40) : 40;
    Immagine im;
    im.elabora(p.ind.data(), p.lut, {}, 4);
    int mescolati = 0;
    for (int X = 40 * 4; X < 400 * 4; ++X)
        for (int Y = 0; Y < im.altezza(); ++Y) {
            const int g = grigio(im, X, Y);
            mescolati += g != 200 && g != 40;
        }
    CHECK(mescolati > 360 * 4 / 2);
}

TEST_CASE("bordi lisci: una linea sottile inclinata non si spezza e non perde luce") {
    Prova p;
    double vera = 0.0;
    for (int x = 50; x < 590; ++x) {
        p.at(x, static_cast<int>(100.0 + (x - 50) * 0.13)) = 255;
        vera += 255.0;
    }
    Immagine im;
    im.elabora(p.ind.data(), p.lut, {}, 4);
    double somma = 0.0;
    for (int y = 0; y < im.altezza(); ++y)
        for (int x = 0; x < im.larghezza(); ++x) somma += grigio(im, x, y);
    CHECK(somma / 16.0 == doctest::Approx(vera).epsilon(0.05));
    for (int X = 60 * 4; X < 580 * 4; X += 7) {
        int massimo = 0;
        for (int y = 0; y < im.altezza(); ++y) massimo = std::max(massimo, grigio(im, X, y));
        CHECK(massimo > 150);
    }
}

TEST_CASE("i tubi: tutti reggono, un'immagine nera resta nera, e di serie non c'è nessun tubo") {
    OpzioniImmagine serie;
    CHECK(serie.bordi_lisci);
    CHECK_FALSE(serie.schermo());
    CHECK_FALSE(serie.neutra());
    for (int t = 0; t < OpzioniImmagine::a_mano; ++t) {
        OpzioniImmagine o;
        o.scegli_tubo(t);
        CHECK(o.schermo() == (t != OpzioniImmagine::nessuno));
        for (const int k : {2, 3, 4}) {
            Prova p;
            Immagine im;
            im.elabora(p.ind.data(), p.lut, o, k);
            REQUIRE(im.larghezza() == W * k);
            int massimo = 0;
            for (int y = 0; y < im.altezza(); y += 3)
                for (int x = 0; x < im.larghezza(); x += 3) massimo = std::max(massimo, grigio(im, x, y));
            CHECK(massimo <= (o.rumore > 0 ? 64 : 0));
        }
    }
    OpzioniImmagine m;
    m.scegli_tubo(OpzioniImmagine::tv_composito);
    const OpzioniImmagine prima = m;
    m.scegli_tubo(OpzioniImmagine::a_mano);
    m.tubo = prima.tubo;
    CHECK(m == prima);
}

TEST_CASE("il vetro curvo: il centro non si muove, gli angoli cadono fuori") {
    double u = 0.0, v = 0.0;
    Immagine::curva(1.0, u, v);
    CHECK(u == doctest::Approx(0.0));
    u = 0.95, v = 0.95;
    Immagine::curva(1.0, u, v);
    CHECK(u > 1.0);
}
