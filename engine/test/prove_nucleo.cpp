#include <cmath>

#include "doctest.h"
#include "nucleo/brandeggio.hpp"
#include "nucleo/casuale.hpp"
#include "nucleo/orologio.hpp"
#include "nucleo/torretta.hpp"

using namespace prizrak;

namespace {
constexpr double DT = 1.0 / 60.0;
}

TEST_CASE("orologio: passi interi senza perdite e limite ai passi per fotogramma") {
    Orologio o;
    int n = 0;
    for (int i = 0; i < 100; ++i) n += o.avanza(0.01);
    // 1 s a 60 Hz: il passo è 16 667 µs interi, quindi su un secondo esatto ne entrano 59 (si recupera dopo)
    CHECK(n >= 59);
    CHECK(n <= 60);
    CHECK(o.avanza(10.0) == 15);   // dt limitato a 0,25 s
    // la simulazione riceve 1/60 esatto, come prove, regia e pilota di prova (0.72.7: prima 0,016667)
    CHECK(o.passo() == 1.0 / 60.0);
    CHECK(Orologio(1.0 / 60.0).passo() == 1.0 / 60.0);
}

TEST_CASE("casuale: stessa sequenza dallo stesso seme") {
    Casuale a(42), b(42), c(43);
    for (int i = 0; i < 10; ++i) CHECK(a.prossimo() == b.prossimo());
    CHECK(Casuale(42).prossimo() != c.prossimo());
}

TEST_CASE("brandeggio: un tocco del tastierino è un passo di 1/16 di campo") {
    Brandeggio b;
    IngressoBrandeggio in;
    in.dir_x = 1;
    const auto c = b.aggiorna(in, DT);
    CHECK(c.passo_x == doctest::Approx(1.0 / 16));
    CHECK(c.vel_x == 0.0);
    in.dir_x = 0;
    CHECK(b.aggiorna(in, DT).passo_x == 0.0);   // rilasciato: niente altro
}

TEST_CASE("brandeggio: tenuto, la velocità sale da 0,15 a 1 campo/s in 1,2 s dopo il tocco") {
    Brandeggio b;
    IngressoBrandeggio in;
    in.dir_y = 1;
    ComandoBrandeggio c;
    double t = 0.0;
    c = b.aggiorna(in, DT);
    while (t < 0.2 + DT) { c = b.aggiorna(in, DT); t += DT; }
    CHECK(c.vel_y == doctest::Approx(0.15).epsilon(0.05));
    while (t < 1.6) { c = b.aggiorna(in, DT); t += DT; }
    CHECK(c.vel_y == doctest::Approx(1.0));
}

TEST_CASE("brandeggio: le diagonali non sono più veloci e il lento divide per quattro") {
    Brandeggio b;
    IngressoBrandeggio in;
    in.dir_x = 1;
    in.dir_y = 1;
    const auto c = b.aggiorna(in, DT);
    CHECK(std::hypot(c.passo_x, c.passo_y) == doctest::Approx(1.0 / 16));
    Brandeggio b2;
    IngressoBrandeggio lento;
    lento.asse_x = 1.0;
    lento.lento = true;
    CHECK(b2.aggiorna(lento, DT).vel_x == doctest::Approx(0.25));
}

TEST_CASE("brandeggio: zona morta e curva dell'asse analogico") {
    Brandeggio b;
    IngressoBrandeggio in;
    in.asse_x = 0.05;
    CHECK(b.aggiorna(in, DT).vel_x == 0.0);
    in.asse_x = 0.53;   // metà corsa utile dopo la zona morta: 0,5² = 0,25
    CHECK(b.aggiorna(in, DT).vel_x == doctest::Approx(0.25).epsilon(0.01));
    in.asse_x = -1.0;
    CHECK(b.aggiorna(in, DT).vel_x == doctest::Approx(-1.0));
}

TEST_CASE("brandeggio: 400 conteggi del mouse a sfera spostano di un campo") {
    Brandeggio b;
    IngressoBrandeggio in;
    in.mouse_x = 400.0;
    CHECK(b.aggiorna(in, DT).passo_x == doctest::Approx(1.0));
}

TEST_CASE("torretta: la velocità è limitata a 15°/s anche nel campo largo") {
    Torretta t;
    t.punta(-30.0, -30.0);
    for (int i = 0; i < 300; ++i) t.aggiorna({}, DT);   // arriva e si ferma
    CHECK(t.az() == doctest::Approx(-30.0).epsilon(1e-3));
    ComandoBrandeggio c;
    c.vel_x = 1.0;   // 16°/s chiesti
    for (int i = 0; i < 120; ++i) t.aggiorna(c, DT);
    CHECK(t.vel_az() <= 15.0 + 1e-9);
    CHECK(t.vel_az() == doctest::Approx(15.0).epsilon(0.01));
}

TEST_CASE("torretta: si ferma sull'obiettivo senza superarlo e segnala il limite") {
    Torretta t;
    t.punta(10.0, -30.0);
    double massimo = 0.0;
    for (int i = 0; i < 600; ++i) {
        t.aggiorna({}, DT);
        massimo = std::max(massimo, t.az());
    }
    CHECK(massimo <= 10.0 + 1e-6);
    CHECK(t.az() == doctest::Approx(10.0).epsilon(1e-4));
    ComandoBrandeggio c;
    c.vel_x = 1.0;
    for (int i = 0; i < 600; ++i) t.aggiorna(c, DT);
    CHECK(t.al_limite());
    CHECK(t.az_obiettivo() == 35.0);
}

TEST_CASE("torretta: nel campo stretto un passo è 1/16 di grado") {
    Torretta t;
    t.campo_stretto();
    t.campo_stretto();
    const double prima = t.az_obiettivo();
    ComandoBrandeggio c;
    c.passo_x = 1.0 / 16;
    t.aggiorna(c, DT);
    CHECK(t.az_obiettivo() - prima == doctest::Approx(1.0 / 16));
}

TEST_CASE("torretta: determinismo, stessa impronta dagli stessi comandi") {
    auto corsa = [] {
        Torretta t;
        Brandeggio b;
        IngressoBrandeggio in;
        for (int i = 0; i < 1000; ++i) {
            in.dir_x = (i / 90) % 3 - 1;
            in.asse_y = std::sin(i * 0.01);
            t.aggiorna(Brandeggio::quantizza(b.aggiorna(in, DT)), DT);
        }
        return t.impronta();
    };
    CHECK(corsa() == corsa());
}
