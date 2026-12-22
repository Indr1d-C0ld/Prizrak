#include <cmath>
#include <random>
#include <string>

#include "doctest.h"
#include "grafica/caratteri.hpp"
#include "regole.hpp"
#include "tratteggio.hpp"

using namespace prizrak;

// Correzione 1.6.1 (docs/09 D94 e D95): solo disegno. Il tratteggio che poteva non finire, le frazioni, il piede vuoto del debriefing

namespace {
constexpr double PIENO = 4.0, VUOTO = 3.0;

// il ciclo com'era fino alla 1.6.0, con un freno: falso se un passo non avanza, cioè dove il gioco si bloccava
bool come_prima(double lungo, bool& acceso, double& resto) {
    for (double da = 0.0; da < lungo;) {
        const double fino = std::min(da + resto, lungo);
        if (fino == da) return false;
        resto -= fino - da;
        da = fino;
        if (resto <= 0.0) acceso = !acceso, resto = acceso ? PIENO : VUOTO;
    }
    return true;
}
}  // namespace

TEST_CASE("correzione 1.6.1: il tratteggio finisce sempre, e i tratti restano 4 pieni e 3 vuoti (D95)") {
    std::mt19937 g(161);
    int bloccate = 0;
    for (int spezzata = 0; spezzata < 2000; ++spezzata) {
        const int lato = spezzata % 2 ? 40 : 400;
        std::uniform_int_distribution<int> d(-lato, lato);
        bool acceso = true, acceso_p = true, viva = true;
        double resto = PIENO, resto_p = PIENO, strada = 0.0, pieni = 0.0;
        for (int i = 0; i < 60; ++i) {
            const double lungo = std::hypot(d(g), d(g));
            long chiamate = 0;
            double prima = 0.0;
            avanza_tratteggio(lungo, PIENO, VUOTO, acceso, resto, [&](double da, double fino) {
                REQUIRE(++chiamate <= static_cast<long>(lungo / (PIENO + VUOTO)) + 2);
                REQUIRE((da >= prima && fino > da && fino <= lungo && fino - da <= PIENO + 1e-9));
                prima = fino, pieni += fino - da;
            });
            strada += lungo;
            CHECK((resto > 0.0 && resto <= PIENO));
            if (viva && !come_prima(lungo, acceso_p, resto_p)) viva = false, ++bloccate;
        }
        // quattro settimi della strada, a meno di un periodo
        CHECK(std::abs(pieni - strada * PIENO / (PIENO + VUOTO)) < PIENO + VUOTO);
    }
    MESSAGE("col ciclo di prima si sarebbero bloccate ", bloccate, " spezzate su 2000");
    CHECK(bloccate > 0);   // se no la prova non prova niente
    // un tratto lungo zero, e un resto già consumato
    bool acceso = true;
    double resto = 1e-16;
    avanza_tratteggio(0.0, PIENO, VUOTO, acceso, resto, [](double, double) { FAIL("niente da disegnare"); });
    avanza_tratteggio(1e6, PIENO, VUOTO, acceso, resto, [](double, double) {});
    CHECK(resto > 0.0);
}

TEST_CASE("correzione 1.6.1: le frazioni si scrivono coi decimali, in ogni carattere (D94)") {
    CHECK(frazioni_decimali("autocarro M35A2 da 2½ t") == "autocarro M35A2 da 2,5 t");
    CHECK(frazioni_decimali("×¼ ×½ ×¾") == "×0,25 ×0,5 ×0,75");
    CHECK(frazioni_decimali("½") == "0,5");
    CHECK(frazioni_decimali("Перехват è già 1/2 · § °") == "Перехват è già 1/2 · § °");
    for (const char* nome : {"gost_b7", "gost_b10", "gost_a14", "fosforo_5x7", "macchina", "stampino16"}) {
        CAPTURE(nome);
        const auto f = Carattere::carica(std::string(PRIZRAK_DATI) + "/stile/caratteri/" + nome + ".fnt");
        CHECK(f.ha(U','));
        CHECK(f.misura("DA 2½ T") == f.misura("DA 2,5 T"));
        CHECK(f.ingombro("×½").w == f.ingombro("×0,5").w);
    }
}

TEST_CASE("correzione 1.6.1: il piede del debriefing parla solo delle regole che qualcuno ha scelto (D94)") {
    RegoleVolo r;
    CHECK(r.avviso().empty());
    // un nastro di prima: spente solo le regole di compatibilità
    r.correzione_151 = r.ricognizione_109 = r.pannelli_0831 = false;
    CHECK_FALSE(r.standard());
    CHECK(r.avviso().empty());
    r.vento = false;
    CHECK(r.avviso() == "REGOLE NON STANDARD: NIENTE VENTO");
    r = {};
    r.nome_automatico = false;
    CHECK(r.avviso().empty());
}
