#include <algorithm>
#include <cmath>
#include <string>

#include "doctest.h"
#include "nucleo/volo.hpp"

using namespace prizrak;

namespace {
const std::string AEREO = std::string(PRIZRAK_DATI) + "/aerei/prizrak/";
constexpr double DT = 1.0 / 60.0;

Aereo prizrak_in_volo(double quota = 1000.0, double velocita = 236.0) {
    Aereo a(DatiAereo::carica(AEREO + "aereo.toml"), LeggiVolo::carica(AEREO + "comandi_volo.toml"));
    a.inizia(0.0, 0.0, quota, 0.0, velocita, 4650.0);
    return a;
}

ComandiVolo equilibrio(const Aereo& a) {
    ComandiVolo c;
    c.manetta = a.manetta_equilibrio();
    return c;
}
}  // namespace

TEST_CASE("atmosfera ISA: densità e velocità del suono (dossier 09 §1.5)") {
    CHECK(isa(0).rho == doctest::Approx(1.2250).epsilon(0.002));
    CHECK(isa(1000).rho == doctest::Approx(1.1116).epsilon(0.002));
    CHECK(isa(5000).rho == doctest::Approx(0.7361).epsilon(0.002));
    CHECK(isa(11000).rho == doctest::Approx(0.3639).epsilon(0.002));
    CHECK(isa(15000).rho == doctest::Approx(0.1937).epsilon(0.003));
    CHECK(isa(0).a == doctest::Approx(340.3).epsilon(0.001));
    CHECK(isa(12000).a == doctest::Approx(295.1).epsilon(0.001));
}

TEST_CASE("volo livellato: a cloche ferma il fly-by-wire tiene 1 g e la traiettoria") {
    Aereo a = prizrak_in_volo();
    const ComandiVolo c = equilibrio(a);
    for (int i = 0; i < 60 * 20; ++i) a.passo(c, DT);
    CHECK(a.nz() == doctest::Approx(1.0).epsilon(0.05));
    CHECK(std::abs(a.velocita_verticale()) < 10.0);
    CHECK(std::abs(a.rollio()) < 0.5);
    CHECK(std::isfinite(a.stato().z));
}

TEST_CASE("tirata piena: il limitatore tiene g e α") {
    Aereo a = prizrak_in_volo();
    ComandiVolo c = equilibrio(a);
    c.cloche_y = 1.0;
    double nz_max = 0.0, alfa_max = 0.0;
    for (int i = 0; i < 60 * 3; ++i) {
        a.passo(c, DT);
        nz_max = std::max(nz_max, a.nz());
        alfa_max = std::max(alfa_max, a.alfa());
    }
    CHECK(nz_max > 5.5);
    CHECK(nz_max < 7.6);
    CHECK(alfa_max < 25.5);
}

TEST_CASE("a bassa velocità col postbruciatore α non supera il limite") {
    Aereo a = prizrak_in_volo(2500.0, 110.0);
    ComandiVolo c = equilibrio(a);
    c.postbruciatore = true;
    c.cloche_y = 0.5;
    double alfa_max = 0.0;
    for (int i = 0; i < 60 * 15; ++i) {
        a.passo(c, DT);
        alfa_max = std::max(alfa_max, a.alfa());
    }
    CHECK(alfa_max < 25.5);
}

TEST_CASE("rollio a comando di velocità, e si ferma lasciando la cloche") {
    Aereo a = prizrak_in_volo();
    ComandiVolo c = equilibrio(a);
    c.cloche_x = 1.0;
    for (int i = 0; i < 42; ++i) a.passo(c, DT);   // 0,7 s
    CHECK(a.rollio() > 45.0);
    c.cloche_x = 0.0;
    for (int i = 0; i < 60; ++i) a.passo(c, DT);
    CHECK(std::abs(a.stato().p) < 5.0 * 3.14159 / 180.0);
}

TEST_CASE("SAU: ritorno all'orizzonte da un assetto inusuale") {
    Aereo a = prizrak_in_volo(3000.0, 230.0);
    ComandiVolo c = equilibrio(a);
    c.cloche_x = 1.0;
    c.cloche_y = 0.4;
    for (int i = 0; i < 60; ++i) a.passo(c, DT);   // rollato e in salita
    c.cloche_x = c.cloche_y = 0.0;
    a.sau(ModoSau::orizzonte);
    for (int i = 0; i < 60 * 15; ++i) a.passo(c, DT);
    CHECK(std::abs(a.rollio()) < 3.0);
    CHECK(std::abs(a.velocita_verticale() / a.velocita()) < std::sin(5.0 * 3.14159 / 180.0));
    // la cloche lo scollega
    c.cloche_y = 0.5;
    a.passo(c, DT);
    CHECK(a.modo_sau() == ModoSau::spento);
}

TEST_CASE("SAU: quota barometrica tenuta") {
    Aereo a = prizrak_in_volo(1500.0, 230.0);
    const ComandiVolo c = equilibrio(a);
    a.sau(ModoSau::quota);
    for (int i = 0; i < 60 * 30; ++i) a.passo(c, DT);
    CHECK(a.stato().z == doctest::Approx(1500.0).epsilon(0.02));
}

TEST_CASE("motore: il postbruciatore spinge e consuma di più, e arriva dopo il ritardo") {
    Aereo a = prizrak_in_volo(), b = prizrak_in_volo();
    ComandiVolo ca = equilibrio(a), cb = equilibrio(b);
    ca.manetta = 1.0;
    cb.postbruciatore = true;
    for (int i = 0; i < 60; ++i) { a.passo(ca, DT); b.passo(cb, DT); }
    CHECK(b.postbruciatore() < 0.05);   // ancora nel ritardo d'accensione
    for (int i = 0; i < 60 * 9; ++i) { a.passo(ca, DT); b.passo(cb, DT); }
    CHECK(b.postbruciatore() == doctest::Approx(1.0));
    CHECK(b.spinta() > a.spinta() * 1.3);
    CHECK(4650.0 - b.carburante() > 2.0 * (4650.0 - a.carburante()));
}

TEST_CASE("volo: determinismo bit per bit") {
    auto corsa = [] {
        Aereo a = prizrak_in_volo();
        ComandiVolo c = equilibrio(a);
        for (int i = 0; i < 60 * 10; ++i) {
            c.cloche_x = std::sin(i * 0.02);
            c.cloche_y = 0.3 * std::cos(i * 0.013);
            a.passo(c, DT);
        }
        return a.impronta();
    };
    CHECK(corsa() == corsa());
}

TEST_CASE("turbolenza: le scale della MIL-F-8785C, la varianza dei filtri e la sequenza che si ripete") {
    Turbolenza t;
    t.imposta(15.0, 42);
    // a 100 m con 15 m/s di vento: σw 1,5 m/s, Lw 100 m (dossier 07 §3.5)
    const auto k = t.scale(100.0);
    CHECK(k.sigma_w == doctest::Approx(1.5));
    CHECK(k.l_w == doctest::Approx(100.0));
    CHECK(k.sigma_u == doctest::Approx(1.5 / std::pow(0.177 + 0.000823 * 100.0 / 0.3048, 0.4)));
    const auto alto = t.scale(1500.0);
    CHECK(alto.l_w == doctest::Approx(533.4));
    double su = 0.0, sv = 0.0, sw = 0.0;
    constexpr int N = 400000;
    for (int i = 0; i < N; ++i) {
        t.avanza(100.0, 250.0, 1.0 / 120.0);
        su += t.u * t.u, sv += t.v * t.v, sw += t.w * t.w;
    }
    MESSAGE("σ misurate: u ", std::sqrt(su / N), " su ", k.sigma_u, ", v ", std::sqrt(sv / N), ", w ", std::sqrt(sw / N), " su ", k.sigma_w);
    CHECK(std::sqrt(su / N) == doctest::Approx(k.sigma_u).epsilon(0.05));
    CHECK(std::sqrt(sv / N) == doctest::Approx(k.sigma_u).epsilon(0.08));
    CHECK(std::sqrt(sw / N) == doctest::Approx(k.sigma_w).epsilon(0.08));
    // stesso seme, stessa sequenza
    Turbolenza a, b;
    a.imposta(7.7, 9), b.imposta(7.7, 9);
    for (int i = 0; i < 1000; ++i) a.avanza(200.0, 200.0, 1.0 / 120.0), b.avanza(200.0, 200.0, 1.0 / 120.0);
    CHECK(a.w == b.w);
    // senza vento non c'è e non costa niente
    Turbolenza c;
    CHECK_FALSE(c.attiva());
}
