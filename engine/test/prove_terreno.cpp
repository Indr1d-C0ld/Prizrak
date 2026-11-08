#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>
#include <utility>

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
    // le miniere a cielo aperto del 2011–2015 scendono sotto il livello del mare; il Brocken è il punto più alto
    CHECK(t.quota_minima() > -50.0);
    CHECK(t.quota_massima() < 1200.0);
    double x = 0, y = 0;
    t.metri(50.4977, 9.9376, x, y);   // Wasserkuppe, circa 950 m
    CHECK(t.quota(x, y) == doctest::Approx(940.0).epsilon(0.06));
    // nei riquadri nuovi, cime note
    t.metri(51.7991, 10.6156, x, y);   // Brocken, 1141 m
    CHECK(t.quota(x, y) == doctest::Approx(1141.0).epsilon(0.03));
    t.metri(50.2319, 8.4575, x, y);    // Großer Feldberg nel Taunus, 880 m
    CHECK(t.quota(x, y) == doctest::Approx(880.0).epsilon(0.03));
    // il teatro: stessi centro e cella, tre volte per lato, e i bordi dove li dice la carta
    CHECK(t.colonne() >= 4000);
    CHECK(t.lato() == doctest::Approx(90.0));
    t.metri(50.6, 9.9, x, y);
    CHECK(x == doctest::Approx(0.0).epsilon(1e-6));
    CHECK(y == doctest::Approx(0.0).epsilon(1e-6));
    CHECK(t.ovest() < -179000.0);
    CHECK(t.est() > 179000.0);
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

TEST_CASE("terreno: dentro i dati non cambia niente; attorno, una rampa fino al piano che continua oltre") {
    const Terreno d = Terreno::carica(DATI + "/terreno/fulda", 0), t = Terreno::carica(DATI + "/terreno/fulda");
    CHECK(t.ovest() == doctest::Approx(d.ovest()));
    CHECK(t.est() == doctest::Approx(d.est()));
    CHECK(t.nord() == doctest::Approx(d.nord()));
    CHECK(t.sud() == doctest::Approx(d.sud()));
    CHECK(t.colonne() == d.colonne() + 2 * Terreno::MARGINE_CELLE);
    bool uguali = true;
    for (int r = 0; r < d.righe(); ++r)
        for (int c = 0; c < d.colonne(); ++c) {
            const int cc = c + Terreno::MARGINE_CELLE, rr = r + Terreno::MARGINE_CELLE;
            uguali = uguali && t.quota_cella(cc, rr) == d.quota_cella(c, r) && t.suolo_cella(cc, rr) == d.suolo_cella(c, r) && t.x(cc) == doctest::Approx(d.x(c));
        }
    CHECK(uguali);
    // oltre la griglia il suolo è il piano, da tutte le parti e negli angoli
    const double lontano = 40000.0;
    for (const auto& [x, y] : {std::pair{t.ovest() - lontano, 0.0}, std::pair{t.est() + lontano, 0.0}, std::pair{0.0, t.nord() + lontano}, std::pair{0.0, t.sud() - lontano},
                               std::pair{t.ovest() - lontano, t.nord() + lontano}, std::pair{t.est() + lontano, t.sud() - lontano}})
        CHECK(t.quota(x, y) == doctest::Approx(t.quota_oltre()).epsilon(1e-4));
    // la rampa non ha gradini: fra una cella e la sua vicina verso il fuori, al più 1,5 volte la pendenza media del dislivello più grande
    double salto = 0.0;
    for (int r = Terreno::MARGINE_CELLE; r < t.righe() - Terreno::MARGINE_CELLE; ++r)
        for (int c = 0; c < Terreno::MARGINE_CELLE; ++c) salto = std::max<double>(salto, std::abs(t.quota_cella(c + 1, r) - t.quota_cella(c, r)));
    CHECK(salto <= 1.5 * (t.quota_massima() - t.quota_minima()) / Terreno::MARGINE_CELLE);
}

TEST_CASE("resa: oltre il bordo, bassi sul suolo, sotto l'orizzonte c'è sempre terreno") {
    const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    const auto luce = Colormap::carica(DATI + "/stile/luce.cmap", LIVELLI_LUCE);
    const auto nebbia = Colormap::carica(DATI + "/stile/nebbia_giorno.cmap", LIVELLI_NEBBIA);
    ResaTerreno r(t, luce, nebbia);
    const Rettangolo vista{0, 0, 320, 240};
    int prove = 0;
    // lungo i quattro lati, sulla rampa e sul piano, a 60 m dal suolo: guardando in fuori, indietro e di lato, con la prua 5° in basso
    for (double oltre : {2500.0, 4500.0, 8000.0})
        for (int k = 0; k < 24; ++k) {
            const double u = (k + 0.5) / 24.0;
            const int lato = k % 4;
            const double x = lato == 0 ? t.ovest() - oltre : lato == 1 ? t.est() + oltre : t.ovest() + u * (t.est() - t.ovest());
            const double y = lato == 2 ? t.sud() - oltre : lato == 3 ? t.nord() + oltre : t.sud() + u * (t.nord() - t.sud());
            for (double prua : {0.0, 90.0, 180.0, 270.0}) {
                CAPTURE(x);
                CAPTURE(y);
                CAPTURE(prua);
                Tela tela(320, 240);
                const Camera cam({x, y, t.quota(x, y) + 60.0}, prua, -5.0, 0.0, vista, 60.0);
                r.disegna(tela, cam, {});
                int cielo = 0;
                for (int py = 170; py < 240; ++py)
                    for (int px = 0; px < 320; ++px) cielo += tela.at(px, py) >= blocco::CIELO && tela.at(px, py) <= blocco::CIELO + 15;
                CHECK(cielo == 0);
                ++prove;
            }
        }
    CHECK(prove == 288);
}

// 0.70: niente compenetrazioni a vista. Gli oggetti a terra stanno sul suolo disegnato, i mezzi col pendio, le strutture all'angolo più basso
TEST_CASE("oggetti a terra: sul suolo disegnato, un mezzo inclinato col pendio, una struttura che non galleggia") {
    const auto t = Terreno::procedurale(257);
    const auto luce = Colormap::carica(DATI + "/stile/luce.cmap", LIVELLI_LUCE);
    const auto nebbia = Colormap::carica(DATI + "/stile/nebbia_giorno.cmap", LIVELLI_NEBBIA);
    ResaTerreno r(t, luce, nebbia);
    const Rettangolo vista{0, 0, 320, 240};
    // da vicino il suolo disegnato è la maglia del terreno; da lontano il passo è più largo, e la quota disegnata è un'altra
    const Camera vicina({0.0, 0.0, t.quota(0.0, 0.0) + 50.0}, 0.0, -20.0, 0.0, vista, 60.0);
    for (const double x : {30.0, 77.0, -140.0}) CHECK(r.quota_disegnata(x, 40.0, vicina) == doctest::Approx(t.quota_maglia(x, 40.0)).epsilon(1e-6));
    // il punto più ripido fra quelli vicini: lì un mezzo si inclina e una struttura scende all'angolo più basso
    double xr = 0, yr = 0, pend = 0;
    for (double x = -2000; x <= 2000; x += 100)
        for (double y = -2000; y <= 2000; y += 100) {
            const double g = std::abs(t.quota(x + 10, y) - t.quota(x - 10, y)) / 20.0;
            if (g > pend) pend = g, xr = x, yr = y;
        }
    MESSAGE("pendenza " << pend * 100.0 << "% a " << xr << "," << yr);
    const Camera cam({xr, yr - 300.0, t.quota(xr, yr) + 80.0}, 0.0, -15.0, 0.0, vista, 60.0);
    Modello carro = Modello::carica(DATI + "/modelli/carro_t72.toml");
    Modello casa = Modello::carica(DATI + "/modelli/blocco_caserma.toml");
    Istanza i;
    i.modello = &carro, i.x = xr, i.y = yr, i.z = t.quota(xr, yr), i.prua = 90.0;   // di traverso al pendio, che va da ovest a est
    const Istanza m = r.posata(i, cam);
    CHECK(std::abs(m.rollio) + std::abs(m.beccheggio) > 2.0);
    i.modello = &casa;
    const Istanza c = r.posata(i, cam);
    // nessun angolo dell'impronta resta sopra il suolo disegnato
    const double p = i.prua * 3.14159265358979 / 180.0;
    for (const float a : {casa.impronta[0], casa.impronta[1]})
        for (const float d : {casa.impronta[2], casa.impronta[3]})
            CHECK(c.z <= r.quota_disegnata(xr + std::sin(p) * a + std::cos(p) * d, yr + std::cos(p) * a - std::sin(p) * d, cam) + 1e-6);
    // in aria resta com'è
    i.z += 30.0;
    CHECK(r.posata(i, cam).z == i.z);
}
