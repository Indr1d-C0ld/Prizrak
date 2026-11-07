// La struttura e il danno a stadi (nodo 58; dossier 27).

#include <cmath>
#include <memory>
#include <string>

#include "doctest.h"
#include "grafica/modello.hpp"
#include "nucleo/struttura.hpp"
#include "nucleo/volo.hpp"
#include "regole.hpp"
#include "volo_prova.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using Z = ZonaStruttura;

Struttura nuova(std::uint64_t seme = 7) {
    Struttura s(DatiStruttura::carica(DATI + "/aerei/prizrak/struttura.toml"), seme);
    RegoleStruttura r;
    r.difetti = false;
    s.regole(r);
    s.azzera(0.0);
    return s;
}

AriaStruttura aria(double nz, double massa = 21650.0) {
    AriaStruttura a;
    a.nz = nz, a.massa = massa, a.q = 20000.0;
    return a;
}

void tiene(Struttura& s, AriaStruttura a, double secondi) {
    for (int i = 0; i < static_cast<int>(secondi * 60.0); ++i) {
        a.t += DT;
        s.passo(a, DT);
    }
}
}  // namespace

TEST_CASE("struttura: a 7 g e alla massa di progetto il carico è il limite; da pesanti di più; col rollio di più") {
    Struttura s = nuova();
    s.passo(aria(7.0), DT);
    CHECK(s.carico(Z::ala_int_s) == doctest::Approx(1.0));
    CHECK(s.carico(Z::ala_est_s) == doctest::Approx(0.75));
    s.passo(aria(7.0, 26100.0), DT);
    CHECK(s.carico(Z::ala_int_s) > 1.2);
    auto r = aria(7.0);
    r.p = 3.5;
    s.passo(r, DT);
    CHECK(s.carico(Z::ala_int_s) == doctest::Approx(1.25));
    // massa × n costante: 5,8 g a 26,1 t
    CHECK(s.limite_g(26100.0) == doctest::Approx(5.8).epsilon(0.01));
    CHECK(s.limite_g(20000.0) == doctest::Approx(7.0));
}

TEST_CASE("struttura: dentro i limiti non succede niente, nemmeno un bit, per sempre") {
    Struttura s = nuova();
    tiene(s, aria(6.5), 600.0);
    CHECK(s.a_riposo());
    CHECK(s.impronta() == 0u);
    CHECK(s.stadio(Z::ala_int_s) == Stadio::sana);
    ContributoAero c;
    s.aggiungi_a(c);
    CHECK(c.dcd == 0.0);
    CHECK(c.dm == 0.0);
}

TEST_CASE("struttura: gli stadi. Scricchiola, poi il colpo secco, poi deforma, poi la cricca; sempre coi sintomi prima") {
    Struttura s = nuova();
    tiene(s, aria(6.0), 1.0);
    CHECK(s.fatti().empty());
    tiene(s, aria(6.6), 0.1);   // 0,94 del limite
    REQUIRE_FALSE(s.fatti().empty());
    CHECK(s.fatti().front().find("SCRICCHIOLA") != std::string::npos);
    tiene(s, aria(7.5), 0.1);
    CHECK(s.sovraccarico());
    CHECK(s.stadio(Z::ala_int_s) == Stadio::sana);   // sopra il limite ma sotto lo snervamento: colpo secco e basta
    tiene(s, aria(9.0), 3.0);                        // 1,29: oltre lo snervamento, sotto l'ultimate
    CHECK(s.stadio(Z::ala_int_s) != Stadio::sana);
    CHECK(s.stadio(Z::ala_int_s) != Stadio::ceduta);
}

TEST_CASE("struttura: l'ultimate. Oltre 1,5 circa cede tutto d'un colpo, secondo il pezzo") {
    int prima_di_1_45 = 0, oltre_1_8 = 0, n = 0;
    for (std::uint64_t seme = 1; seme <= 200; ++seme) {
        Struttura s = nuova(seme);
        double visto = 0.0;
        for (double g = 7.0; g < 16.0 && s.stadio(Z::ala_int_s) != Stadio::ceduta; g += 0.05) {
            s.passo(aria(g), DT);
            visto = g / 7.0;
        }
        ++n;
        if (visto < 1.45) ++prima_di_1_45;
        if (visto > 1.8) ++oltre_1_8;
    }
    MESSAGE("su " << n << ": cede prima di 1,45: " << prima_di_1_45 << ", dopo 1,8: " << oltre_1_8);
    CHECK(prima_di_1_45 < n / 20);
    CHECK(oltre_1_8 < n / 10);
}

TEST_CASE("struttura: stesso seme, stesso destino; un altro seme, un altro pezzo") {
    const auto cede_a = [](std::uint64_t seme) {
        Struttura s = nuova(seme);
        double g = 7.0;
        for (; g < 16.0 && s.stadio(Z::ala_int_s) != Stadio::ceduta; g += 0.01) s.passo(aria(g), DT);
        return g;
    };
    CHECK(cede_a(5) == cede_a(5));
    CHECK(cede_a(5) != cede_a(6));
}

TEST_CASE("struttura: un colpo fa una cricca; sotto carico cresce fino a cedere; da fermo no; la resistenza cala") {
    Struttura s = nuova();
    s.colpo(Z::ala_est_d, 0.5);
    CHECK(s.stadio(Z::ala_est_d) == Stadio::cricca);
    const double a0 = s.cricca(Z::ala_est_d), r0 = s.resistenza(Z::ala_est_d);
    CHECK(r0 < 1.0);
    tiene(s, aria(1.0), 300.0);
    const double a1 = s.cricca(Z::ala_est_d);
    MESSAGE("cricca: " << a0 << " → " << a1 << " in 5 minuti a 1 g");
    CHECK(a1 - a0 < 0.05);
    Struttura q = nuova();
    q.colpo(Z::ala_est_d, 0.9);
    double t = 0.0;
    auto r = aria(5.5);
    while (q.stadio(Z::ala_est_d) != Stadio::ceduta && t < 600.0) {
        r.t = t;
        q.passo(r, DT);
        t += DT;
    }
    MESSAGE("a 5,5 g una zona colpita duramente regge " << t << " s");
    CHECK(q.stadio(Z::ala_est_d) == Stadio::ceduta);
    CHECK(q.pezzi_caduti() == 1);
    CHECK(q.massa_persa() > 300.0);
    CHECK(q.dx_baricentro() > 0.0);
}

TEST_CASE("struttura: il flutter. Sano regge; indebolito, alla stessa pressione cresce e porta via la deriva, col ronzio prima") {
    Struttura s = nuova();
    AriaStruttura a;
    a.q = 90000.0, a.mach = 1.0;   // q = 90 kPa, transonico: il limite da sano è 92,8
    tiene(s, a, 30.0);
    CHECK(s.stadio(Z::deriva_s) == Stadio::sana);
    Struttura d = nuova();
    d.colpo(Z::deriva_s, 0.9);   // una via persa: rigidezza 0,6
    double t = 0.0, vib = 0.0;
    while (d.stadio(Z::deriva_s) != Stadio::ceduta && t < 60.0) {
        a.t = t;
        d.passo(a, DT);
        vib = std::max(vib, d.vibrazione_g());
        t += DT;
    }
    MESSAGE("flutter sulla deriva indebolita: persa in " << t << " s; vibrazione massima " << vib << " g");
    CHECK(d.stadio(Z::deriva_s) == Stadio::ceduta);
    CHECK(vib > 0.1);
    CHECK(t > 0.3);
    CHECK(t < 30.0);
}

TEST_CASE("struttura: il fuoco scalda la deriva e la indebolisce; col fuoco spento torna a freddo") {
    Struttura s = nuova();
    auto a = aria(1.0);
    a.fuoco[0] = true;
    tiene(s, a, 60.0);
    CHECK(s.temperatura(Z::deriva_s) > 300.0);
    CHECK(s.temperatura(Z::deriva_d) < 50.0);
    CHECK(s.resistenza(Z::deriva_s) == doctest::Approx(0.3));
    a.fuoco[0] = false;
    tiene(s, a, 300.0);
    CHECK(s.temperatura(Z::deriva_s) < 50.0);
}

TEST_CASE("struttura: quel che si perde cambia il volo: rollio, stabilità, massa, baricentro") {
    Struttura s = nuova();
    s.colpo(Z::ala_est_s, 0.9);
    tiene(s, aria(7.0), 60.0);
    REQUIRE(s.stadio(Z::ala_est_s) == Stadio::ceduta);
    ContributoAero c;
    s.aggiungi_a(c);
    CHECK(c.dcl < 0.0);
    CHECK(c.dcll < 0.0);   // la sinistra non porta: rolla a sinistra
    CHECK(c.f_clda < 1.0);
    CHECK(c.dm < 0.0);
    Struttura d = nuova();
    d.colpo(Z::deriva_d, 0.9);
    auto a = aria(1.0);
    a.q = 110000.0;
    tiene(d, a, 60.0);
    REQUIRE(d.stadio(Z::deriva_d) == Stadio::ceduta);
    ContributoAero e;
    d.aggiungi_a(e);
    CHECK(e.f_cnb == doctest::Approx(0.55));
    // l'aereo vola davvero diverso: con mezza deriva meno stabile. Si tiene comunque
    Aereo x(DatiAereo::carica(DATI + "/aerei/prizrak/aereo.toml"), LeggiVolo::carica(DATI + "/aerei/prizrak/comandi_volo.toml"));
    const DatiAereo da = DatiAereo::carica(DATI + "/aerei/prizrak/aereo.toml");
    x.inizia(0.0, 0.0, 1500.0, 0.0, 200.0, 21650.0 - da.vuoto - da.pilota - da.carico);
    ComandiVolo cv;
    cv.manetta = x.manetta_equilibrio();
    const double m0 = x.massa();
    x.contributo(c);
    for (int i = 0; i < 60 * 10; ++i) x.passo(cv, DT);
    CHECK(x.massa() < m0 - 300.0);
    MESSAGE("senza mezza ala esterna, mani ferme, 10 s: rollio " << x.rollio() << "°, quota " << x.stato().z);
    CHECK(std::abs(x.rollio()) > 5.0);
}

TEST_CASE("struttura: la fatica. Una sortita dura vale circa lo 0,5% della vita; solo i punti di svolta") {
    Struttura s = nuova();
    auto a = aria(1.0);
    const auto tirata = [&](double g) {
        tiene(s, aria(g), 2.0);
        tiene(s, aria(1.0), 2.0);
    };
    for (int i = 0; i < 5; ++i) tirata(5.35);
    for (int i = 0; i < 3; ++i) tirata(6.2);
    for (int i = 0; i < 2; ++i) tirata(6.95);
    MESSAGE("indice dopo una sortita dura: " << s.fatica());
    CHECK(s.fatica() > 0.002);
    CHECK(s.fatica() < 0.012);
    // il rumore sotto l'isteresi non conta
    Struttura q = nuova();
    for (int i = 0; i < 6000; ++i) q.passo(aria(5.0 + 0.1 * (i % 2)), DT);
    CHECK(q.fatica() == 0.0);
}

TEST_CASE("struttura: nel volo. Il preset indulgente allarga, l'indistruttibile non si rompe; i colpi arrivano; il modello perde i pezzi") {
    RegoleVolo r;
    r.struttura = 2;
    VoloProva v(DATI);
    v.imposta_regole(r);
    v.imposta_partenza(50.5, 10.4, 1000.0, 215.0);
    CHECK_FALSE(v.struttura().regole().attiva);
    v.struttura().colpo(Z::ala_est_s, 0.9);
    CHECK(v.struttura().a_riposo());
    RegoleVolo g;
    g.struttura = 1;
    VoloProva w(DATI);
    w.imposta_regole(g);
    w.imposta_partenza(50.5, 10.4, 1000.0, 215.0);
    CHECK(w.struttura().regole().attiva);
    CHECK(w.struttura().regole().u > 1.1);
    CHECK_FALSE(w.struttura().regole().difetti);
    // le regole tornano dal testo
    RegoleVolo t = RegoleVolo::da_testo("r_struttura=1\nr_fatica=2\n");
    CHECK(t.struttura == 1);
    CHECK(t.fatica == 2.0);
    CHECK_FALSE(t.standard());
    CHECK(t.differenze().find("STRUTTURA") != std::string::npos);
    const Modello m = Modello::carica(DATI + "/modelli/prizrak.toml");
    for (const char* n : {"ala_int_sx", "ala_int_dx", "ala_est_sx", "ala_est_dx", "deriva_sx", "deriva_dx"}) {
        CAPTURE(n);
        CHECK(m.parte(n) >= 0);
    }
}

TEST_CASE("massa: chi chiude un serbatoio non si alleggerisce; le capacità fanno il totale") {
    auto v = std::make_unique<VoloProva>(DATI);
    double totale = 0.0;
    SistemiAereo s;
    Aereo a(DatiAereo::carica(DATI + "/aerei/prizrak/aereo.toml"), LeggiVolo::carica(DATI + "/aerei/prizrak/comandi_volo.toml"));
    a.inizia(0.0, 0.0, 3000.0, 0.0, 220.0, 9300.0);
    s.azzera(a);
    for (int i = 0; i < 5; ++i) totale += s.serbatoio_kg(i);
    CHECK(totale == doctest::Approx(9300.0));
    CHECK(s.serbatoio_kg(0) == doctest::Approx(800.0));
    CHECK(s.serbatoio_kg(3) == doctest::Approx(2000.0));
    ComandiVolo c;
    c.manetta = a.manetta_equilibrio();
    a.passo(c, DT);
    const double m0 = a.massa(), f0 = a.carburante();
    s.pompa(1, a);
    a.passo(c, DT);
    CHECK(a.carburante() < f0 - 2000.0);          // non arriva ai motori
    CHECK(a.massa() == doctest::Approx(m0).epsilon(0.001));   // ma pesa
    s.pompa(1, a);
    a.passo(c, DT);
    CHECK(a.carburante() == doctest::Approx(f0).epsilon(0.001));
}
