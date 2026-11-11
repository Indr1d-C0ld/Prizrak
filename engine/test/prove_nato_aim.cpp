#include <cstdio>

#include "doctest.h"
#include "nato_prova.hpp"

using namespace prizrak;
using namespace np;

// Correzione 0.82.1 (Q4): le prestazioni degli AIM contro le fonti lette in rete, con le condizioni in cui valgono.
// Le velocità delle schede («Mach 2,5+», «Mach 4») sono massimi assoluti, raggiunti partendo da un lanciatore veloce e in quota:
// quello che il motore dà è un incremento sopra la velocità di lancio. Qui si prova l'incremento, il massimo alle condizioni
// limite di lancio, il tempo di combustione e le portate di fronte, tutti insieme. Fonti e tabella: correzione_0821_consegna.md.

namespace {
struct Misura {
    double mach_max, sopra_lancio;
    Volo v;
};
// lanciato in piano a quel Mach e a quella quota contro un bersaglio di fronte alla stessa quota, lontano km, che viene a mach_b
Misura lancia(const DatiArma& d, double quota, double mach, double km, double mach_b) {
    const double a = isa(quota).a;
    Misura m;
    m.v = vola(d, {0, 0, quota}, {0, mach * a, 0}, {0, km * 1000.0, quota}, {0, -mach_b * a, 0});
    m.mach_max = m.v.v_max / a;
    m.sopra_lancio = m.mach_max - mach;
    return m;
}
bool a_segno(const Misura& m) { return m.v.esito == EsitoOrdigno::esploso_prossimita; }
double impulso(const DatiArma& d) {
    double i = 0.0;
    for (const auto& f : d.fasi) i += f.durata * f.spinta;
    return i;
}
double combustione(const DatiArma& d) {
    double t = 0.0;
    for (const auto& f : d.fasi) t += f.durata;
    return t;
}
}  // namespace

TEST_CASE("nato: gli AIM hanno i motori delle fonti: spinta, durata, impulso e massa di propellente stanno insieme") {
    // AIM-9L/M, Mk 36: 2660 lb di spinta [A] (USAF Weapons File 1984), 5,00 s nominali [A] (scheda NSN del Mk 36 Mod 8 e Mod 10)
    for (const char* id : {"aim9l", "aim9m"}) {
        const DatiArma d = arma(id);
        CAPTURE(d.nome);
        CHECK(d.massa == doctest::Approx(86.6).epsilon(0.01));   // 191 lb [A]
        REQUIRE(d.fasi.size() == 1);
        CHECK(d.fasi[0].spinta == doctest::Approx(2660.0 * 4.44822).epsilon(0.005));
        CHECK(combustione(d) == doctest::Approx(5.0));
        const double isp = impulso(d) / ((d.massa - d.massa_vuota) * 9.80665);
        MESSAGE(d.nome << ": impulso " << impulso(d) / 1000.0 << " kN·s, propellente " << d.massa - d.massa_vuota << " kg, Isp " << isp << " s");
        CHECK(isp > 215.0);   // un solido a fumo ridotto degli anni '70–80
        CHECK(isp < 255.0);
    }
    // AIM-7F/M, Mk 58 a doppia spinta: 5750 lb per 4,5 s, poi 1018 lb per 11 s [A] (USAF Weapons File 1984)
    for (const char* id : {"aim7f", "aim7m"}) {
        const DatiArma d = arma(id);
        CAPTURE(d.nome);
        REQUIRE(d.fasi.size() == 2);
        CHECK(d.fasi[0].spinta == doctest::Approx(5750.0 * 4.44822).epsilon(0.005));
        CHECK(d.fasi[0].durata == doctest::Approx(4.5));
        CHECK(d.fasi[1].spinta == doctest::Approx(1018.0 * 4.44822).epsilon(0.005));
        CHECK(d.fasi[1].durata == doctest::Approx(11.0));
        const double isp = impulso(d) / ((d.massa - d.massa_vuota) * 9.80665);
        MESSAGE(d.nome << ": impulso " << impulso(d) / 1000.0 << " kN·s, propellente " << d.massa - d.massa_vuota << " kg, Isp " << isp << " s");
        CHECK(isp > 225.0);
        CHECK(isp < 255.0);
    }
    // Sky Flash: la cellula e il motore dell'AIM-7E-2 (Mk 38 / Mk 52): 7600 lb per 2,9 s, tempo di volo massimo 40 s [A] (Weapons File 1984)
    {
        const DatiArma d = arma("skyflash");
        REQUIRE(d.fasi.size() == 1);
        CHECK(d.fasi[0].spinta == doctest::Approx(7600.0 * 4.44822).epsilon(0.005));
        CHECK(d.fasi[0].durata == doctest::Approx(2.9));
        CHECK(d.tempo_max == doctest::Approx(40.0));
        const double isp = impulso(d) / ((d.massa - d.massa_vuota) * 9.80665);
        MESSAGE(d.nome << ": impulso " << impulso(d) / 1000.0 << " kN·s, propellente " << d.massa - d.massa_vuota << " kg, Isp " << isp << " s");
        CHECK(isp > 225.0);
        CHECK(isp < 255.0);
    }
}

TEST_CASE("nato: gli AIM, la velocità è un incremento sopra quella del lanciatore; il massimo delle schede vale al limite di lancio") {
    // La tabella intera, per la consegna (si legge con -s)
    for (const char* id : {"aim9l", "aim7f", "skyflash"}) {
        const DatiArma d = arma(id);
        struct Caso {
            double quota, mach;
        };
        for (const Caso& c : {Caso{300, 0.9}, Caso{5000, 0.9}, Caso{9000, 0.9}, Caso{11000, 1.4}, Caso{12000, 2.0}, Caso{12000, 2.2}, Caso{12000, 2.5}}) {
            const Misura m = lancia(d, c.quota, c.mach, d.fasi.size() > 1 ? 45.0 : 14.0, 0.8);
            MESSAGE(d.nome << " da Mach " << c.mach << " a " << c.quota << " m: Mach massimo " << m.mach_max << " (+" << m.sopra_lancio << " sul lancio, " << m.v.v_max << " m/s)");
        }
    }
    // AIM-9L: «circa Mach 2,0 sopra la velocità dell'aereo che lancia» [B] (manuale d'addestramento della US Navy P-825, letto solo in estratto);
    // «Mach 2,5+» [A] è il valore tondo delle schede: da un lancio a Mach 0,9 lo passa a ogni quota
    for (const char* id : {"aim9l", "aim9m"}) {
        const DatiArma d = arma(id);
        CAPTURE(d.nome);
        const Misura mare = lancia(d, 300, 0.9, 6.0, 0.8), media = lancia(d, 5000, 0.9, 8.0, 0.8), alta = lancia(d, 9000, 0.9, 8.0, 0.8);
        CHECK(mare.sopra_lancio >= 1.6);
        CHECK(media.sopra_lancio == doctest::Approx(2.0).epsilon(0.1));
        CHECK(alta.sopra_lancio <= 2.5);
        CHECK(mare.mach_max >= 2.5);
        CHECK(alta.mach_max >= 2.5);
        CHECK(alta.mach_max <= 3.4);
    }
    // AIM-7F/M: Mach 4 [A] è il massimo. Da un lancio subsonico in quota il Mk 58 dà circa Mach 2–2,5 in più (Mach 3 in tutto);
    // a Mach 4 arriva solo da un lancio supersonico in quota, e al limite di lancio (Mach 2,5 [A]) non va molto oltre
    for (const char* id : {"aim7f", "aim7m"}) {
        const DatiArma d = arma(id);
        CAPTURE(d.nome);
        const Misura sub = lancia(d, 9000, 0.9, 30.0, 0.8), sup = lancia(d, 12000, 2.0, 45.0, 0.9), limite = lancia(d, 12000, 2.5, 45.0, 0.9);
        CHECK(sub.sopra_lancio >= 1.9);
        CHECK(sub.sopra_lancio <= 2.6);
        CHECK(sub.mach_max < 3.6);
        CHECK(sup.mach_max == doctest::Approx(4.0).epsilon(0.08));
        CHECK(limite.mach_max <= 4.6);
    }
    // Sky Flash (cellula e motore dell'AIM-7E-2): spinta e planata; Mach 4 [M] solo al limite di lancio dell'E-2 (Mach 2,2 [A])
    {
        const DatiArma d = arma("skyflash");
        const Misura sub = lancia(d, 9000, 0.9, 20.0, 0.8), limite = lancia(d, 12000, 2.2, 30.0, 0.9);
        CHECK(sub.sopra_lancio >= 1.4);
        CHECK(sub.sopra_lancio <= 2.0);
        CHECK(limite.mach_max == doctest::Approx(4.0).epsilon(0.08));
    }
}

namespace {
// Come arriva: a segno o no, in quanti secondi e a che Mach. Contro un bersaglio che va dritto la navigazione proporzionale arriva
// anche a missile quasi fermo: la portata utile è quella a cui arriva ancora veloce, ed è il Mach d'arrivo che lo dice
std::string arrivo(const Misura& m, double quota) {
    char b[96];
    if (a_segno(m)) std::snprintf(b, sizeof b, "a segno in %.1f s a Mach %.2f", m.v.t, m.v.v_fine / isa(quota).a);
    else std::snprintf(b, sizeof b, "non arriva (%.1f s)", m.v.t);
    return b;
}
double mach_arrivo(const Misura& m, double quota) { return m.v.v_fine / isa(quota).a; }
}  // namespace

TEST_CASE("nato: gli AIM, le portate di fronte delle fonti dentro il tempo di volo, e quanto valgono in basso e di coda") {
    // AIM-9L/M: 18 km di fronte in quota [A] (ordine di grandezza): il bersaglio viene incontro a Mach 0,9
    for (const char* id : {"aim9l", "aim9m"}) {
        const DatiArma d = arma(id);
        CAPTURE(d.nome);
        const Misura fronte = lancia(d, 9000, 0.9, 18.0, 0.9), basso = lancia(d, 300, 0.9, 18.0, 0.9), coda = lancia(d, 9000, 0.9, 18.0, -0.9), coda_vicino = lancia(d, 9000, 0.9, 5.0, -0.9), basso_vicino = lancia(d, 300, 0.9, 8.0, 0.9);
        MESSAGE(d.nome << " a 18 km di fronte a 9000 m: " << arrivo(fronte, 9000) << "; a 300 m: " << arrivo(basso, 300) << "; a 8 km di fronte a 300 m: " << arrivo(basso_vicino, 300));
        MESSAGE(d.nome << " di coda a 9000 m (Mach 0,9 dietro a Mach 0,9): a 18 km " << arrivo(coda, 9000) << "; a 5 km " << arrivo(coda_vicino, 9000));
        CHECK(a_segno(fronte));
        CHECK(fronte.v.t < 30.0);                   // «energia utile finita in 20–30 s» (dossier 30 §3.1)
        CHECK(mach_arrivo(fronte, 9000) > 1.2);     // in quota a 18 km arriva ancora supersonico
        CHECK(mach_arrivo(basso, 300) < 1.0);       // in basso a 18 km no: «molto meno di coda e in basso»
        CHECK(mach_arrivo(basso_vicino, 300) > 1.2);
        CHECK_FALSE(a_segno(coda));                 // di coda 18 km non sono alla sua portata
        CHECK(a_segno(coda_vicino));
    }
    // AIM-7F/M: 70 km di fronte in quota «in condizioni ottimali» [M]: lancio supersonico, bersaglio supersonico, dentro il tempo di volo
    for (const char* id : {"aim7f", "aim7m"}) {
        const DatiArma d = arma(id);
        CAPTURE(d.nome);
        const Misura ottimo = lancia(d, 12000, 1.6, 70.0, 1.2), sub = lancia(d, 9000, 0.9, 40.0, 0.9), basso = lancia(d, 1500, 0.9, 30.0, 0.9), coda = lancia(d, 9000, 0.9, 30.0, -0.9), coda_vicino = lancia(d, 9000, 0.9, 10.0, -0.9);
        MESSAGE(d.nome << " a 70 km di fronte a 12 000 m (lancio a Mach 1,6, bersaglio a Mach 1,2): " << arrivo(ottimo, 12000));
        MESSAGE(d.nome << " a 40 km di fronte a 9000 m (Mach 0,9 contro 0,9): " << arrivo(sub, 9000) << "; a 30 km di fronte a 1500 m: " << arrivo(basso, 1500));
        MESSAGE(d.nome << " di coda a 9000 m (Mach 0,9 dietro a Mach 0,9): a 30 km " << arrivo(coda, 9000) << "; a 10 km " << arrivo(coda_vicino, 9000));
        CHECK(a_segno(ottimo));
        CHECK(ottimo.v.t < d.tempo_max);
        CHECK(mach_arrivo(ottimo, 12000) > 1.5);
        CHECK(a_segno(sub));
        CHECK(mach_arrivo(basso, 1500) < 1.3);      // «a bassa quota meno di 30 km» [B]: a 30 km arriva appena supersonico, al limite
        CHECK_FALSE(a_segno(coda));
        CHECK(a_segno(coda_vicino));
    }
    // Sky Flash: 31 km a 9000 m (17 miglia a 30 000 piedi) e 26 km a 1500 m (14 miglia a 5000 piedi) [M], dentro i 40 s [A]
    {
        const DatiArma d = arma("skyflash");
        const Misura alto = lancia(d, 9000, 0.9, 31.0, 0.9), basso = lancia(d, 1500, 0.9, 26.0, 0.9), oltre = lancia(d, 9000, 0.9, 40.0, 0.9);
        MESSAGE("Sky Flash di fronte (Mach 0,9 contro 0,9): a 31 km a 9000 m " << arrivo(alto, 9000) << "; a 26 km a 1500 m " << arrivo(basso, 1500) << "; a 40 km a 9000 m " << arrivo(oltre, 9000));
        CHECK(a_segno(alto));
        CHECK(alto.v.t <= 40.0);
        CHECK(a_segno(basso));
        CHECK(basso.v.t <= 40.0);
        CHECK_FALSE(a_segno(oltre));   // oltre la portata delle fonti il tempo di volo non basta
    }
}
