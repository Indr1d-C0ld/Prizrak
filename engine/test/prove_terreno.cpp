#include <cmath>
#include <filesystem>
#include <string>

#include "doctest.h"
#include "grafica/camera.hpp"
#include "grafica/palette.hpp"
#include "grafica/resa_terreno.hpp"
#include "grafica/tela.hpp"
#include "nucleo/terreno.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;

std::uint64_t impronta(const Tela& t) {
    std::uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < t.larghezza() * t.altezza(); ++i) h = (h ^ t.dati()[i]) * 1099511628211ull;
    return h;
}
}  // namespace

TEST_CASE("terreno procedurale: quote nel campo e interpolazione bilineare") {
    const auto t = Terreno::procedurale(129);
    CHECK(t.quota_minima() >= 240.0);
    CHECK(t.quota_massima() <= 910.0);
    // al centro di una cella la quota è quella della cella; a metà tra due celle è la media
    CHECK(t.quota(t.x(10), t.y(20)) == doctest::Approx(t.quota_cella(10, 20)));
    CHECK(t.quota((t.x(10) + t.x(11)) / 2, t.y(20)) ==
          doctest::Approx((t.quota_cella(10, 20) + t.quota_cella(11, 20)) / 2.0));
}

TEST_CASE("terreno di Fulda: quote e georeferenziazione") {
    const std::string cartella = DATI + "/terreno/fulda";
    if (!std::filesystem::exists(cartella + "/quote.ter")) return;   // dati non ancora generati
    const auto t = Terreno::carica(cartella);
    CHECK(t.quota_minima() > 50.0);
    CHECK(t.quota_massima() < 1100.0);
    double x = 0, y = 0;
    t.metri(50.4977, 9.9376, x, y);   // Wasserkuppe, circa 950 m
    CHECK(t.quota(x, y) == doctest::Approx(940.0).epsilon(0.06));
}

TEST_CASE("resa del terreno: guardando in basso non resta cielo, ed è deterministica") {
    const auto t = Terreno::procedurale(257);
    const auto luce = Colormap::carica(DATI + "/stile/luce.cmap", LIVELLI_LUCE);
    const auto nebbia = Colormap::carica(DATI + "/stile/nebbia_giorno.cmap", LIVELLI_NEBBIA);
    ResaTerreno r(t, luce, nebbia);
    const Rettangolo vista{0, 0, 320, 240};
    auto disegna = [&](double becc, double rollio) {
        Tela tela(320, 240);
        const Camera cam({0.0, 0.0, t.quota(0.0, 0.0) + 300.0}, 30.0, becc, rollio, vista, 60.0);
        r.disegna(tela, cam, {});
        return tela;
    };
    const Tela giu = disegna(-80.0, 0.0);
    int cielo = 0;
    for (int y = 0; y < 240; ++y)
        for (int x = 0; x < 320; ++x) cielo += giu.at(x, y) >= blocco::CIELO && giu.at(x, y) < blocco::CIELO + 16;
    CHECK(cielo == 0);
    CHECK(r.statistiche().triangoli > 0);
    // all'orizzonte, inclinati: cielo e terreno, e lo stesso risultato due volte (le fasce sono disgiunte)
    const Tela a = disegna(-3.0, 25.0), b = disegna(-3.0, 25.0);
    CHECK(impronta(a) == impronta(b));
    CHECK(a.at(160, 5) >= blocco::CIELO);   // in alto al centro: cielo
}
