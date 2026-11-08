#include <cmath>
#include <numbers>
#include <string>

#include "doctest.h"
#include "nucleo/armi.hpp"
#include "nucleo/terreno.hpp"

using namespace prizrak;

// La balistica della 0.72 (regola balistica_073 spenta). Gli stessi casi di tools/armi/traiettorie.py (formule in tools/armi/README.md), sul suolo piatto a quota 0: i numeri
// devono coincidere con quelli dello strumento.
namespace {
constexpr double G0 = 9.80665;
constexpr double H = 1.0 / 240.0;
constexpr double GRADI = std::numbers::pi / 180.0;

std::string dati(const char* f) { return std::string(PRIZRAK_DATI) + "/armi/" + f; }

const Terreno& suolo() {
    static const Terreno t = Terreno::piatto(301, 500.0, 0.0);
    return t;
}

Ordigno ordigno(const DatiArma& d, double x, double z, double vx, double vz) {
    Ordigno o;
    o.d = &d;
    o.x = x;
    o.z = z;
    o.vx = vx;
    o.vz = vz;
    o.massa = d.massa;
    return o;
}

// Aereo a velocità costante che tira n g da volo livellato fino alla salita γ (dossier 17 §8.5)
void richiamata(double v, double h0, double n, double gamma_deg, double& x, double& z) {
    const double dt = 0.001;
    double gamma = 0.0;
    x = 0.0;
    z = h0;
    while (gamma < gamma_deg * GRADI) {
        gamma += G0 * (n - std::cos(gamma)) / v * dt;
        x += v * std::cos(gamma) * dt;
        z += v * std::sin(gamma) * dt;
    }
}

struct Lancio {
    Ordigno o;
    double incontro = 0.0, mach_max = 0.0;
};

// MIM-23B dal lanciatore (3 m) contro un bersaglio in avvicinamento a quota costante, puntato come lo strumento: punto
// d'incontro stimato a 700 m/s medi più 5°, mai sotto 10°, uscita dalla rotaia a 30 m/s
Lancio lancio(const DatiArma& hawk, double d_suolo, double quota, double vb) {
    double t_stima = std::hypot(d_suolo, quota) / 700.0, mx = d_suolo;
    for (int i = 0; i < 3; ++i) {
        mx = d_suolo - vb * t_stima;
        t_stima = std::hypot(mx, quota) / 700.0;
    }
    const double el = std::max(std::atan2(quota, mx) / GRADI + 5.0, 10.0) * GRADI;
    Lancio l{ordigno(hawk, 0.0, 3.0, 30.0 * std::cos(el), 30.0 * std::sin(el))};
    // la guida vede il bersaglio all'inizio del sotto-passo, la spoletta alla fine (come lo strumento)
    while (l.o.esito == EsitoOrdigno::in_volo) {
        Riferimento rif{true, d_suolo - vb * l.o.t, 0.0, quota, -vb, 0.0, 0.0};
        Riferimento b = rif;
        b.x = d_suolo - vb * (l.o.t + H);
        const double v = std::sqrt(l.o.vx * l.o.vx + l.o.vz * l.o.vz);
        l.mach_max = std::max(l.mach_max, v / isa(l.o.z).a);
        Balistica::avanza(l.o, H, rif, b, suolo());
    }
    l.incontro = std::hypot(l.o.ex, l.o.ey, l.o.ez);
    return l;
}
}  // namespace

TEST_CASE("armi: dati del MIM-23B e della KAB-500L") {
    const DatiArma hawk = DatiArma::carica(dati("mim23b.toml"));
    const DatiArma kab = DatiArma::carica(dati("kab500l.toml"), true);   // la 0.72: Eulero a 1/240 s, 525 kg
    CHECK(hawk.tipo == TipoArma::missile);
    CHECK(hawk.guida == TipoGuida::sar);
    CHECK(hawk.spoletta == "prossimita");
    CHECK(kab.tipo == TipoArma::bomba_guidata);
    CHECK(kab.guida == TipoGuida::laser);
    CHECK(kab.fasi.empty());
    double impulso = 0.0;
    for (const auto& f : hawk.fasi) impulso += f.durata * f.spinta;
    CHECK(impulso / ((hawk.massa - hawk.massa_vuota) * G0) == doctest::Approx(245.0).epsilon(0.01));
}

TEST_CASE("armi: KAB-500L sganciata in cabrata a 20° (concept 02 §5)") {
    const DatiArma kab = DatiArma::carica(dati("kab500l.toml"), true);   // la 0.72: Eulero a 1/240 s, 525 kg
    const double v = 950.0 / 3.6;
    double xr = 0.0, zr = 0.0;
    richiamata(v, 120.0, 4.0, 20.0, xr, zr);
    CHECK(zr == doctest::Approx(261.0).epsilon(0.01));
    CHECK(zr >= 200.0);   // sopra la quota minima di sgancio

    // balistica: 4,57 km in 20,46 s
    Ordigno o = ordigno(kab, 0.0, zr, v * std::cos(20.0 * GRADI), v * std::sin(20.0 * GRADI));
    double apice = o.z;
    const Riferimento nessuno;
    while (o.esito == EsitoOrdigno::in_volo) {
        Balistica::avanza(o, H, nessuno, nessuno, suolo());
        apice = std::max(apice, o.z);
    }
    CHECK(o.esito == EsitoOrdigno::esploso_impatto);
    CHECK(o.t == doctest::Approx(20.46).epsilon(0.002));
    CHECK(o.ex == doctest::Approx(4570.0).epsilon(0.002));
    CHECK(apice == doctest::Approx(649.0).epsilon(0.003));
    const double t_balistico = o.t;

    // l'indice di sgancio usa lo stesso integratore
    double tb = 0.0;
    const auto p = Balistica::impatto_balistico(kab, {0.0, 0.0, zr}, {v * std::cos(20.0 * GRADI), 0.0, v * std::sin(20.0 * GRADI)},
                                                suolo(), &tb);
    CHECK(p[0] == doctest::Approx(o.ex).epsilon(0.002));
    CHECK(tb == doctest::Approx(t_balistico).epsilon(0.005));

    // guidata: laser 12 s prima dell'impatto su un punto a 4,6 km, e spostato di ±200 m
    for (const double scarto : {0.0, -200.0, 200.0}) {
        CAPTURE(scarto);
        Ordigno g = ordigno(kab, 0.0, zr, v * std::cos(20.0 * GRADI), v * std::sin(20.0 * GRADI));
        const Riferimento macchia{true, 4600.0 + scarto, 0.0, 0.0, 0.0, 0.0, 0.0};
        while (g.esito == EsitoOrdigno::in_volo)
            Balistica::avanza(g, H, g.t >= t_balistico - 12.0 ? macchia : nessuno, nessuno, suolo());
        CHECK(g.esito == EsitoOrdigno::esploso_impatto);
        CHECK(std::hypot(g.ex - macchia.x, g.ey) < 7.0);   // CEP del dossier 03
        CHECK(g.t == doctest::Approx(20.5).epsilon(0.075));
    }
}

TEST_CASE("armi: MIM-23B contro un bersaglio a 40 km in quota (dossier 04 §2.13)") {
    const DatiArma hawk = DatiArma::carica(dati("mim23b.toml"));
    // bisezione sulla distanza di lancio finché lo scoppio cade a 40 km obliqui dal lanciatore (bersaglio a 10 km,
    // 250 m/s in avvicinamento)
    const double quota = 10000.0, vb = 250.0;
    double lo = 40000.0, hi = 40000.0 + vb * 120.0;
    Lancio l;
    for (int i = 0; i < 18; ++i) {
        const double mezzo = 0.5 * (lo + hi);
        l = lancio(hawk, std::sqrt(std::max(mezzo * mezzo - quota * quota, 1.0)), quota, vb);
        if (l.o.esito != EsitoOrdigno::esploso_prossimita || l.incontro > 40000.0)
            hi = mezzo;
        else
            lo = mezzo;
    }
    CHECK(l.o.esito == EsitoOrdigno::esploso_prossimita);
    CHECK(l.incontro == doctest::Approx(40000.0).epsilon(0.001));
    CHECK(l.o.t == doctest::Approx(58.0).epsilon(0.005));          // lo strumento: 58,0 s (dossier: ~55 s ±10%)
    CHECK(l.incontro / l.o.t == doctest::Approx(689.0).epsilon(0.005));
    CHECK(l.mach_max == doctest::Approx(2.62).epsilon(0.01));       // Mach 2,5 ±0,2
    CHECK(l.o.distanza_minima <= hawk.raggio_spoletta);
    CHECK(l.o.distanza_minima == doctest::Approx(11.8).epsilon(0.02));

    // portata minima: 1,5 km a 300 m
    const Lancio vicino = lancio(hawk, 1500.0, 300.0, vb);
    CHECK(vicino.o.esito == EsitoOrdigno::esploso_prossimita);
    CHECK(vicino.o.t == doctest::Approx(3.1).epsilon(0.05));
}

TEST_CASE("armi: vulnerabilità del Prizrak e del sito") {
    const TabelleDanni pz = TabelleDanni::carica(std::string(PRIZRAK_DATI) + "/danni/prizrak.toml");
    const Vulnerabilita* v = pz.contro("", "frammentazione");
    REQUIRE(v);
    CHECK(v->p_distruzione(11.8) == doctest::Approx(0.65).epsilon(0.03));
    CHECK(v->p_distruzione(15.0) == doctest::Approx(0.5).epsilon(0.03));
    CHECK(v->p_danno(30.0) >= v->p_distruzione(30.0));
    const TabelleDanni sito = TabelleDanni::carica(std::string(PRIZRAK_DATI) + "/danni/sito_ihawk.toml");
    for (const char* ruolo : {"par", "cwar", "hpi", "bcc", "generatore", "camion", "lanciatore"}) {
        CAPTURE(ruolo);
        const Vulnerabilita* s = sito.contro(ruolo, "scoppio");
        REQUIRE(s);
        CHECK(s->p_distruzione(7.0) >= 0.9);
        CHECK(s->p_distruzione(300.0) == doctest::Approx(0.0));
    }
}
