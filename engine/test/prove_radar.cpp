#include <cmath>
#include <string>
#include <vector>

#include "doctest.h"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"

using namespace prizrak;

namespace {
// il PAR dell'HAWK del caso di prova 1 (dossier 06 §9.2): 96 km su 3 m², Pd 0,5, Pfa 1e-6, Swerling 1
DatiRadar par() {
    DatiRadar d;
    d.nome = "PAR di prova";
    d.f_ghz = 0.75;
    d.r_rif_km = 96.0;
    d.sigma_rif = 3.0;
    d.pd_rif = 0.5;
    d.pfa = 1e-6;
    d.giri_min = 20.0;
    d.el_min = -5.0;
    d.el_max = 60.0;
    d.h_antenna = 4.0;
    return d;
}

// portata a Pd = 0,5 per una σ data: R = R_rif·(σ/σ_rif)^¼
double portata(const DatiRadar& d, double sigma) {
    const double snr = snr_richiesto_sw1(0.5, d.pfa);
    return std::pow(d.k_r() * sigma / snr, 0.25) / 1000.0;
}
}  // namespace

TEST_CASE("radar: calibrazione e Swerling 1 (dossier 06 §1.9)") {
    const DatiRadar d = par();
    CHECK(pd_sw1(snr_richiesto_sw1(0.5, 1e-6), 1e-6) == doctest::Approx(0.5));
    CHECK(pd_sw1(snr_richiesto_sw1(0.9, 1e-6), 1e-6) == doctest::Approx(0.9));
    // caso di prova 1: portate in spazio libero frontale, laterale, traverso (0,27; 2,3; 20 m²)
    CHECK(portata(d, 0.27) == doctest::Approx(52.6).epsilon(0.01));
    CHECK(portata(d, 2.3) == doctest::Approx(90.0).epsilon(0.01));
    CHECK(portata(d, 20.0) == doctest::Approx(155.0).epsilon(0.01));
}

TEST_CASE("firma: costante, simmetria e interpolazione") {
    const FirmaRadar f = FirmaRadar::costante(2.0);
    CHECK(f.sigma(3.0, 30.0, 0.0) == doctest::Approx(2.0));
    CHECK(f.sigma(3.0, -30.0, 10.0) == doctest::Approx(f.sigma(3.0, 30.0, 10.0)));
    CHECK(f.sigma(3.0, 330.0, 0.0) == doctest::Approx(f.sigma(3.0, 30.0, 0.0)));
}

TEST_CASE("firma: sul bordo fra due righe di una configurazione ne vale una sola, la prima (0.72.7)") {
    FirmaRadar f = FirmaRadar::carica(std::string(PRIZRAK_DATI) + "/aerei/prizrak/firma.toml");
    const int k = f.indice_configurazione("baie_aperte");
    REQUIRE(k >= 0);
    const unsigned baie = 1u << k;
    const auto fattore_db = [&](double az, double el) { return 10.0 * std::log10(f.sigma(10.0, az, el, baie) / f.sigma(10.0, az, el)); };
    // le tre righe delle baie: [0, 30]×[−10, 10] +10 dB, [30, 180]×[−90, 10] e [0, 30]×[−90, −10] +17,386 dB
    CHECK(fattore_db(30.0, 0.0) == doctest::Approx(10.0));      // sul confine in azimut: la prima riga; prima ×550 (+27,4 dB)
    CHECK(fattore_db(-30.0, 0.0) == doctest::Approx(10.0));     // dall'altro lato, per simmetria
    CHECK(fattore_db(330.0, 0.0) == doctest::Approx(10.0));
    CHECK(fattore_db(20.0, -10.0) == doctest::Approx(10.0));    // sul confine in elevazione
    CHECK(fattore_db(30.0, -10.0) == doctest::Approx(10.0));    // nell'angolo delle tre righe
    CHECK(fattore_db(30.0, -50.0) == doctest::Approx(17.386));  // fra la seconda e la terza
    CHECK(fattore_db(29.9, 0.0) == doctest::Approx(10.0));      // dentro, come prima
    CHECK(fattore_db(30.1, 0.0) == doctest::Approx(17.386));
    // nessun buco ai bordi della tabella: 180°, ±90° e il tetto delle righe
    CHECK(fattore_db(180.0, 0.0) == doctest::Approx(17.386));
    CHECK(fattore_db(180.0, 10.0) == doctest::Approx(17.386));
    CHECK(fattore_db(0.0, -90.0) == doctest::Approx(17.386));
    CHECK(fattore_db(0.0, 10.0) == doctest::Approx(10.0));
    CHECK(fattore_db(90.0, 10.1) == doctest::Approx(0.0));      // sopra: le baie non si vedono
    // ogni direzione cade in una riga sola: il fattore è sempre uno dei due, mai la loro somma
    for (double az = 0.0; az <= 180.0; az += 5.0)
        for (double el = -90.0; el <= 10.0; el += 5.0) {
            const double db = fattore_db(az, el);
            CHECK((db == doctest::Approx(10.0) || db == doctest::Approx(17.386)));
        }
    // i nastri di prima: tutte le righe che contengono la direzione, come allora
    f.prima_riga(false);
    CHECK(fattore_db(30.0, 0.0) == doctest::Approx(27.386));
    CHECK(fattore_db(29.9, 0.0) == doctest::Approx(10.0));
}

TEST_CASE("linea di vista: orizzonte della Terra 4/3 su terreno piatto") {
    const Terreno t = Terreno::piatto(401, 500.0, 200.0);
    // antenna a 10 m e bersaglio a 100 m sul terreno: orizzonte circa 54 km (4,12·(√10 + √100) km)
    CHECK(Radar::linea_di_vista(t, 0, 0, 210.0, 0, 50000, 300.0));
    CHECK_FALSE(Radar::linea_di_vista(t, 0, 0, 210.0, 0, 58000, 300.0));
}

TEST_CASE("radar rotante: scoperta, notch Doppler e traccia M su N, deterministici") {
    Terreno t = Terreno::procedurale(65, 1000.0);
    const double z = t.quota_massima() + 3000.0;
    auto corsa = [&](double vx, double vy) {
        Radar r(par(), 1, 0.0, 0.0, t.quota_massima() + 50.0);
        const FirmaRadar f = FirmaRadar::costante(1.0);
        BersaglioRadar b;
        b.id = 7;
        b.x = 20000.0;
        b.y = 0.0;
        b.z = z;
        b.vx = vx;
        b.vy = vy;
        std::vector<BersaglioRadar> bs{b};
        for (int i = 0; i < 60 * 30; ++i) r.passo(i / 60.0, 1.0 / 60.0, bs, f, t, 42);
        return r;
    };
    // in avvicinamento radiale: scoperto, traccia aperta; 30 s a 20 giri/min = 10 passaggi
    const Radar a = corsa(-250.0, 0.0);
    CHECK(a.storia(7).size() == 10);
    CHECK(a.traccia(7));
    // di traverso (velocità tutta tangenziale): nel notch, mai scoperto
    const Radar b = corsa(0.0, 250.0);
    CHECK_FALSE(b.traccia(7));
    for (const auto& p : b.storia(7)) CHECK(p.nel_notch);
    // stesso seme, stesso risultato
    CHECK(corsa(-250.0, 0.0).impronta() == a.impronta());
}
