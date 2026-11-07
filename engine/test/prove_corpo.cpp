// Il corpo del pilota: i g, l'ossigeno, la testa, gli occhi (dossier 28).

#include <cmath>
#include <string>

#include "doctest.h"
#include "fisiologia.hpp"
#include "volo_prova.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;

// Quanti secondi per svenire tenendo quei g; −1 se non accade in limite_s
double fino_a_svenire(double nz, double limite_s) {
    Fisiologia f;
    for (double t = 0.0; t < limite_s; t += DT)
        if (f.passo(nz, 1000.0, true, 0.5, t, DT)) return t;
    return -1.0;
}
}  // namespace

TEST_CASE("corpo: a 5 g non si sviene mai, a 7 g a lungo sì, a 9 g in una decina di secondi, mai prima di 5 s") {
    CHECK(fino_a_svenire(5.0, 600.0) < 0.0);
    const double a7 = fino_a_svenire(7.0, 300.0), a9 = fino_a_svenire(9.0, 60.0), a15 = fino_a_svenire(15.0, 60.0);
    MESSAGE("a 7 g " << a7 << " s, a 9 g " << a9 << " s, a 15 g " << a15 << " s");
    CHECK(a7 > 20.0);
    CHECK(a7 < 90.0);
    CHECK(a9 > 5.0);
    CHECK(a9 < 15.0);
    CHECK(a15 >= 5.0);
}

TEST_CASE("corpo: i g brevi non costano, prima i colori e poi il buio, e dopo si torna") {
    Fisiologia f;
    double t = 0.0;
    for (; t < 3.0; t += DT) CHECK_FALSE(f.passo(9.0, 1000.0, true, 0.5, t, DT));
    for (; t < 30.0; t += DT) f.passo(1.0, 1000.0, true, 0.5, t, DT);
    CHECK_FALSE(f.svenuto());
    CHECK(f.grigio() == doctest::Approx(0.0));
    // il grigio prima del buio
    Fisiologia g;
    bool grigio_prima = false;
    for (double q = 0.0; q < 30.0; q += DT) {
        g.passo(7.0, 1000.0, true, 0.5, q, DT);
        if (g.grigio() > 0.1 && g.buio() <= 0.0) grigio_prima = true;
    }
    CHECK(grigio_prima);
    // svenuto per 10–15 s col carico tolto
    for (const double u : {0.0, 0.99}) {
        Fisiologia s;
        double q = 0.0;
        for (; q < 60.0 && !s.svenuto(); q += DT) s.passo(9.0, 1000.0, true, u, q, DT);
        REQUIRE(s.svenuto());
        CHECK(s.buio() == doctest::Approx(1.0));
        const double da = q;
        for (; q < da + 60.0 && s.svenuto(); q += DT) s.passo(1.0, 1000.0, true, u, q, DT);
        CHECK(q - da >= 10.0 - 0.1);
        CHECK(q - da <= 15.0 + 0.1);
    }
    // carico negativo: rosso
    Fisiologia r;
    for (double q = 0.0; q < 10.0; q += DT) r.passo(-2.5, 1000.0, true, 0.5, q, DT);
    CHECK(r.rosso() > 0.5);
}

TEST_CASE("corpo: senza ossigeno, il tempo utile di coscienza della FAA") {
    const auto fino = [](double z) {
        Fisiologia f;
        for (double t = 0.0; t < 7200.0; t += 0.1)
            if (f.passo(1.0, z, false, 0.5, t, 0.1)) return t;
        return -1.0;
    };
    CHECK(fino(2500.0) < 0.0);
    CHECK(fino(12192.0) == doctest::Approx(17.0).epsilon(0.1));
    CHECK(fino(9144.0) == doctest::Approx(90.0).epsilon(0.1));
    CHECK(fino(7620.0) == doctest::Approx(240.0).epsilon(0.1));
    CHECK(fino(5486.0) == doctest::Approx(1500.0).epsilon(0.1));
    Fisiologia o;
    for (double t = 0.0; t < 600.0; t += 0.1) CHECK_FALSE(o.passo(1.0, 12192.0, true, 0.5, t, 0.1));
    // ridare ossigeno riporta indietro
    Fisiologia r;
    double t = 0.0;
    for (; t < 10.0; t += 0.1) r.passo(1.0, 12192.0, false, 0.5, t, 0.1);
    CHECK(r.dose_aria() > 0.4);
    for (; t < 30.0; t += 0.1) r.passo(1.0, 12192.0, true, 0.5, t, 0.1);
    CHECK(r.dose_aria() == doctest::Approx(0.0));
}

TEST_CASE("corpo: in volo la leva dell'ossigeno chiusa in alta quota fa svenire, e chi è svenuto non muove la cloche") {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_partenza(50.5, 10.4, 11000.0, 90.0);
    ComandiBanco c;
    for (int i = 0; i < 60; ++i) v.passo(c, DT);
    CHECK(v.quota_cabina() < 6000.0);
    v.prova_pannello("pressur", 0);
    v.prova_pannello("misto", 0);
    bool svenuto = false;
    for (int i = 0; i < 60 * 240 && !svenuto; ++i) {
        v.passo(c, DT);
        svenuto = v.corpo().svenuto();
    }
    REQUIRE(svenuto);
    CHECK(v.quota_cabina() > 8000.0);
    Tela t;
    v.disegna(t, 0.0, {});
    CHECK(t.at(320, 150) == blocco::NERI);
    // le mani non ci sono
    ComandiBanco tira;
    tira.volo.cloche_analogica = true;
    tira.volo.cloche_y = 1.0;
    const double nz0 = v.aereo().nz();
    for (int i = 0; i < 60; ++i) v.passo(tira, DT);
    CHECK(std::abs(v.aereo().nz() - nz0) < 1.0);
    CHECK(v.aereo().nz() < 2.0);
}

TEST_CASE("corpo: SOLO LA VISTA non fa svenire; spento non fa niente") {
    RegoleVolo r;
    r.fisiologia = 1;
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_regole(r);
    v.imposta_partenza(50.5, 10.4, 11000.0, 90.0);
    ComandiBanco c;
    v.prova_pannello("pressur", 0);
    v.prova_pannello("misto", 0);
    for (int i = 0; i < 60 * 200; ++i) v.passo(c, DT);
    CHECK(v.corpo().ipossia() > 0.5);
    ComandiBanco tira;
    tira.volo.cloche_analogica = true;
    tira.volo.cloche_y = 1.0;
    for (int i = 0; i < 60; ++i) v.passo(tira, DT);
    CHECK(v.aereo().nz() > 3.0);
}

TEST_CASE("corpo: la testa è lenta coi g, l'occhio al buio si perde e torna, la visiera si appanna col freddo") {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_partenza(50.5, 10.4, 800.0, 90.0);
    ComandiBanco c;
    v.passo(c, DT);
    v.scegli_vista("console_d");
    const double arrivo = v.testa_destra();
    v.passo(c, DT);
    CHECK(v.testa_destra() != doctest::Approx(arrivo));
    for (int i = 0; i < 60; ++i) v.passo(c, DT);
    const double fermo = v.testa_destra();
    v.scegli_vista("frontale");
    for (int i = 0; i < 60; ++i) v.passo(c, DT);
    CHECK(std::abs(v.testa_destra()) < 1.0);
    CHECK(std::abs(fermo) > 20.0);
    // con un carico la stessa distanza costa di più
    ComandiBanco tira;
    tira.volo.cloche_analogica = true;
    tira.volo.cloche_y = 1.0;
    for (int i = 0; i < 180; ++i) v.passo(tira, DT);
    REQUIRE(v.aereo().nz() > 5.0);
    v.scegli_vista("console_d");
    for (int i = 0; i < 30; ++i) v.passo(tira, DT);
    CHECK(std::abs(v.testa_destra()) < std::abs(fermo) * 0.6);

    v.imposta_partenza(50.5, 10.4, 800.0, 90.0);
    CHECK(v.adattamento() == doctest::Approx(1.0));
    v.lampo_per_prova(v.aereo().stato().x + 500.0, v.aereo().stato().y, 300.0);
    const double dopo = v.adattamento();
    CHECK(dopo < 0.5);
    for (int i = 0; i < 60 * 30; ++i) v.passo(c, DT);
    CHECK(v.adattamento() > dopo);
    CHECK(v.adattamento() < 1.0);
}
