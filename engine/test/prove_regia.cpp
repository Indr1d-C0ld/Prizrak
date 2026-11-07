// La regia (nodo 64 bis): l'intro e il video promozionale si caricano, e ogni loro inquadratura si costruisce e si disegna
#include "doctest.h"

#include <string>

#include "regia.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;

void ogni_inquadratura(const std::string& file) {
    const Regia r = Regia::carica(DATI + "/regia/" + file);
    REQUIRE_FALSE(r.scene.empty());
    for (std::size_t i = 0; i < r.scene.size(); ++i) {
        Regia una;
        una.scene.push_back(r.scene[i]);
        una.scene.back().secondi = 0.1;
        Riproduttore p(DATI, una);
        Tela t;
        CAPTURE(file);
        CAPTURE(i);
        int n = 0;
        while (p.fotogramma(t, 1.0 / 30.0)) ++n;
        CHECK(n >= 3);
    }
}
}  // namespace

TEST_CASE("regia: l'intro dura quanto la sua musica, e ha la sua musica") {
    const Regia r = Regia::carica(DATI + "/regia/intro.toml");
    CHECK(r.brano == "intro");
    CHECK(r.durata() == doctest::Approx(64.3).epsilon(0.02));
}

TEST_CASE("regia: ogni inquadratura dell'intro si gira") { ogni_inquadratura("intro.toml"); }

TEST_CASE("regia: ogni inquadratura del video promozionale si gira, e ha il suo riquadro") {
    const Regia r = Regia::carica(DATI + "/regia/promo.toml");
    int senza = 0;
    for (const auto& q : r.scene) senza += q.didascalia.empty() && q.titolo.empty();
    CHECK(senza == 0);
    ogni_inquadratura("promo.toml");
}
