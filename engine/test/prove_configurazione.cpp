// Flap, aerofreno e carrello in volo (nodo 56): i controlli del dossier 25, §P8.

#include <cmath>
#include <string>

#include "doctest.h"
#include "nucleo/configurazione.hpp"
#include "nucleo/radar.hpp"
#include "grafica/modello.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/volo.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;

struct Banco {
    Aereo aereo;
    Configurazione conf;
    ComandiConfigurazione cc;
    ComandiVolo cv;
    double t = 0.0;
    int impianti = 2;
    bool corrente = true;
    Banco(double kmh, double quota, double massa = 21650.0)
        : aereo(DatiAereo::carica(DATI + "/aerei/prizrak/aereo.toml"), LeggiVolo::carica(DATI + "/aerei/prizrak/comandi_volo.toml")),
          conf(DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml")) {
        const DatiAereo d = DatiAereo::carica(DATI + "/aerei/prizrak/aereo.toml");
        aereo.inizia(0.0, 0.0, quota, 0.0, kmh / 3.6, massa - d.vuoto - d.pilota - d.carico);
        cv.manetta = aereo.manetta_equilibrio();
        aereo.sau(ModoSau::quota);
    }
    AriaConfigurazione aria() const {
        AriaConfigurazione a;
        const double ias = aereo.velocita_indicata();
        a.ias_kmh = ias * 3.6, a.q = 0.5 * 1.225 * ias * ias, a.mach = aereo.mach(), a.alfa = aereo.alfa(), a.nz = aereo.nz(), a.massa = aereo.massa(), a.t = t;
        a.impianti = impianti, a.corrente = corrente;
        return a;
    }
    void passo() {
        t += DT;
        conf.passo(cc, aria(), DT);
        aereo.contributo(conf.contributo());
        aereo.passo(cv, DT);
    }
    void avanti(double s) {
        for (int i = 0; i < static_cast<int>(s * 60.0); ++i) passo();
    }
};

double decelerazione_g(Banco& b, double s = 0.5) {
    const double v0 = b.aereo.velocita();
    b.avanti(s);
    return (v0 - b.aereo.velocita()) / s / 9.80665;
}
}  // namespace

TEST_CASE("configurazione: tutto dentro non cambia niente, nemmeno un bit") {
    Banco a(850.0, 300.0), b(850.0, 300.0);
    for (int i = 0; i < 600; ++i) {
        a.passo();
        b.aereo.passo(b.cv, DT);
    }
    CHECK(a.conf.a_riposo());
    CHECK(a.conf.impronta() == 0u);
    CHECK(a.aereo.impronta() == b.aereo.impronta());
}

TEST_CASE("aerofreno: a 900 km/h frena come dice il dossier; la corsa e il tempo") {
    Banco b(900.0, 100.0);
    b.cv.manetta = 0.0;
    b.aereo.sau(ModoSau::quota);
    b.cc.aerofreno = true;
    b.avanti(3.0);   // aperto
    CHECK(b.conf.aerofreno() == doctest::Approx(50.0).epsilon(0.02));
    Banco c(900.0, 100.0);
    c.cv.manetta = 0.0;
    c.avanti(3.0);
    const double senza = decelerazione_g(c);
    const double con = decelerazione_g(b);
    MESSAGE("decelerazione a 900 km/h: con " << con << " g, senza " << senza << " g");
    // §P8.1: 0,62 g ±10% è la decelerazione col pannello aperto e il minimo. Quel che aggiunge il pannello è il ΔCD 0,037
    CHECK(con > 0.558);
    CHECK(con < 0.682);
    CHECK(con > senza + 0.1);
    Banco t(900.0, 100.0);
    t.cv.manetta = 0.0;
    t.cc.aerofreno = true;
    double s = 0.0;
    while (t.aereo.velocita_indicata() * 3.6 > 500.0 && s < 120.0) t.passo(), s += DT;
    MESSAGE("da 900 a 500 km/h: " << s << " s");
    CHECK(s > 28.0);   // 33 s ±15%
    CHECK(s < 38.0);
}

TEST_CASE("aerofreno: l'aria lo chiude, sopra i 1000 km/h; senza idraulica si chiude; l'incidenza lo chiude e lo riapre") {
    Banco b(1250.0, 100.0);
    b.cc.aerofreno = true;
    b.avanti(4.0);
    MESSAGE("a 1250 km/h: " << b.conf.aerofreno() << "°");
    CHECK(b.conf.aerofreno() > 23.0);   // 26° ±3°: qui rallenta mentre si apre
    CHECK(b.conf.aerofreno() < 30.0);
    Banco c(800.0, 1000.0);
    c.cc.aerofreno = true;
    c.avanti(4.0);
    REQUIRE(c.conf.aerofreno() > 40.0);
    c.impianti = 0;
    c.avanti(2.5);
    CHECK(c.conf.aerofreno() == 0.0);
    Configurazione f(DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml"));
    ComandiConfigurazione cc;
    cc.aerofreno = true;
    AriaConfigurazione a;
    a.q = 20000.0, a.ias_kmh = 650.0, a.alfa = 5.0;
    for (int i = 0; i < 240; ++i) f.passo(cc, a, DT);
    CHECK(f.aerofreno() > 40.0);
    a.alfa = 16.0;
    for (int i = 0; i < 240; ++i) f.passo(cc, a, DT);
    CHECK(f.aerofreno() == 0.0);
    a.alfa = 13.0;   // fra i due: resta chiuso
    for (int i = 0; i < 60; ++i) f.passo(cc, a, DT);
    CHECK(f.aerofreno() == 0.0);
    a.alfa = 11.0;
    for (int i = 0; i < 240; ++i) f.passo(cc, a, DT);
    CHECK(f.aerofreno() > 40.0);
}

TEST_CASE("aerofreno: il momento di beccheggio, a pannello aperto") {
    // §P8.4: δe d'equilibrio di 0,7° ±0,3° al baricentro del 30%
    Banco b(700.0, 1000.0), c(700.0, 1000.0);
    b.cc.aerofreno = true;
    b.cv.manetta = c.cv.manetta = 0.9;
    b.avanti(20.0);
    c.avanti(20.0);
    const double d = std::abs(b.aereo.equilibratore() - c.aereo.equilibratore());
    MESSAGE("δe: col pannello " << b.aereo.equilibratore() << "°, senza " << c.aereo.equilibratore() << "°, differenza " << d);
    CHECK(d > 0.4);
    CHECK(d < 1.0);
}

TEST_CASE("carrello: ci mette otto secondi; tutte e tre le gambe; la resistenza è la somma delle gambe") {
    Banco b(350.0, 1000.0);
    b.cc.carrello_giu = true;
    b.avanti(7.0);
    CHECK_FALSE(b.conf.gamba_bloccata_giu(0));
    b.avanti(1.2);
    for (int i = 0; i < 3; ++i) CHECK(b.conf.gamba_bloccata_giu(i));
    b.avanti(3.0);   // i portelli si richiudono
    const ContributoAero& c = b.conf.contributo();
    // §P8.6: 1,35 m², cioè ΔCD 0,0218, e ΔCm −0,0086, per somma delle forze delle tre gambe
    CHECK(-c.fx_q / 62.0 == doctest::Approx(0.0218).epsilon(0.05));
    CHECK(c.m_q / (62.0 * 5.08) == doctest::Approx(-0.0086).epsilon(0.05));
    CHECK(c.n_q == doctest::Approx(0.0));
    // rientra: otto secondi
    b.cc.carrello_giu = false;
    b.avanti(8.4);
    for (int i = 0; i < 3; ++i) CHECK(b.conf.stato_gamba(i) == StatoGamba::su);
    CHECK_FALSE(b.conf.carrello_fuori());
}

TEST_CASE("carrello: una gamba sola fa imbardare e derapare, poco: il conto del dossier") {
    Banco b(350.0, 1000.0);
    b.conf.colpo(5, 0.0);   // il gancio della destra
    b.avanti(30.0);
    CHECK(b.conf.stato_gamba(2) == StatoGamba::pendente);
    CHECK(b.conf.gamba(2) == doctest::Approx(1.0));
    CHECK(b.conf.contributo().n_q > 0.0);
    const double beta = b.aereo.beta();
    MESSAGE("gamba destra sola a 350 km/h: derapata " << beta << "°; prua " << b.aereo.prua() << "; rollio " << b.aereo.rollio());
    // §P8.5 dà 0,8° a timone libero (Cn 0,0014). Qui c'è il comando di volo, che ne corregge gran parte da solo: resta poco, ed è il senso del conto. In aria non è il pericolo
    CHECK(b.conf.contributo().n_q == doctest::Approx(2.2 * (0.55 + 0.15)));   // Cn 0,0014 la gamba, e il suo portello aperto
    CHECK(std::abs(beta) > 0.05);
    CHECK(std::abs(beta) < 1.0);
    CHECK(b.conf.fatti().size() >= 1u);
}

TEST_CASE("carrello: i limiti. Sopra si incastra in salita, finché non si rallenta; i portelli soffrono; a Mach più alto il limite cala") {
    Configurazione f(DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml"));
    ComandiConfigurazione cc;
    cc.carrello_giu = true;
    AriaConfigurazione a;
    a.ias_kmh = 400.0, a.mach = 0.33, a.q = 7500.0;
    for (int i = 0; i < 600; ++i) f.passo(cc, a, DT);
    REQUIRE(f.gamba_bloccata_giu(0));
    // §P8.8: rientro a 575 km/h, cioè 1,15 volte il limite: si ferma
    cc.carrello_giu = false;
    a.ias_kmh = 600.0, a.mach = 0.45;
    for (int i = 0; i < 300; ++i) f.passo(cc, a, DT);
    CHECK(f.stato_gamba(0) == StatoGamba::sale);
    CHECK(f.gamba(0) == doctest::Approx(1.0));
    a.ias_kmh = 450.0, a.mach = 0.37;
    for (int i = 0; i < 600; ++i) f.passo(cc, a, DT);
    CHECK(f.stato_gamba(0) == StatoGamba::su);
    // i portelli: a 12 km, Mach 0,8, gli stessi carichi arrivano a molta meno velocità indicata
    Configurazione g(DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml"));
    cc.carrello_giu = true;
    a.ias_kmh = 560.0, a.mach = 0.8;
    int caduti = 0;
    for (int i = 0; i < 240; ++i) {
        g.passo(cc, a, DT);
        caduti += g.pezzi_caduti();
        g.pezzi_caduti() = 0;
    }
    CHECK(caduti == 3);
    CHECK(g.portello_perso(0));
    // la gamba strappata: un pezzo e un gradino di imbardata
    Configurazione h(DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml"));
    h.colpo(4, 0.0);   // la sinistra: pendente
    a.ias_kmh = 300.0, a.mach = 0.25;
    for (int i = 0; i < 700; ++i) h.passo({}, a, DT);
    CHECK(h.contributo().n_q < 0.0);
    a.ias_kmh = 900.0, a.mach = 0.74;
    h.passo({}, a, DT);
    CHECK(h.stato_gamba(1) == StatoGamba::strappata);
    CHECK(h.contributo().n_q < 0.1);
}

TEST_CASE("carrello: senza idraulica non scende; l'emergenza una volta, fino a tre tentativi, e non rientra") {
    Configurazione f(DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml"));
    ComandiConfigurazione cc;
    cc.carrello_giu = true;
    AriaConfigurazione a;
    a.ias_kmh = 400.0, a.mach = 0.33, a.q = 7500.0, a.impianti = 0;
    for (int i = 0; i < 600; ++i) f.passo(cc, a, DT), a.t += DT;
    CHECK(f.stato_gamba(0) == StatoGamba::su);
    // tre gambe, due al primo tentativo
    CHECK(f.emergenza(a, {0.1, 0.1, 0.95}));
    for (int i = 0; i < 60 * 14; ++i) f.passo(cc, a, DT), a.t += DT;
    CHECK(f.gamba_bloccata_giu(0));
    CHECK(f.gamba_bloccata_giu(1));
    CHECK(f.stato_gamba(2) == StatoGamba::su);
    // un secondo tentativo, con g alterni
    a.nz = 2.5;
    CHECK(f.emergenza(a, {0.1, 0.1, 0.95}));   // 0,7 + 0,2 + 0,2 ≥ 0,95
    for (int i = 0; i < 60 * 14; ++i) f.passo(cc, a, DT), a.t += DT;
    CHECK(f.gamba_bloccata_giu(2));
    CHECK(f.emergenza(a, {0.1, 0.1, 0.1}));
    CHECK_FALSE(f.emergenza(a, {0.1, 0.1, 0.1}));
    // non rientra
    cc.carrello_giu = false;
    a.impianti = 2;
    for (int i = 0; i < 600; ++i) f.passo(cc, a, DT), a.t += DT;
    CHECK(f.gamba_bloccata_giu(0));
}

TEST_CASE("flap: portano e frenano; le tacche; l'aria li spinge su oltre il limite; uno bloccato fa rollare") {
    Banco b(450.0, 1000.0), c(450.0, 1000.0);
    b.cv.manetta = c.cv.manetta = 0.5;
    b.cc.flap_tacca = 3;
    b.avanti(7.0);
    CHECK(b.conf.flap(0) == doctest::Approx(30.0).epsilon(0.01));
    CHECK(b.conf.contributo().dcl == doctest::Approx(0.14));
    CHECK(b.conf.contributo().dcd == doctest::Approx(0.024));
    c.avanti(7.0);
    // per portare lo stesso peso basta un'incidenza più bassa
    MESSAGE("α: coi flap " << b.aereo.alfa() << "°, senza " << c.aereo.alfa() << "°");
    CHECK(b.aereo.alfa() < c.aereo.alfa() - 0.5);
    b.cc.flap_tacca = 2;
    b.avanti(4.0);
    CHECK(b.conf.flap(1) == doctest::Approx(20.0).epsilon(0.01));
    CHECK(b.conf.contributo().dcd == doctest::Approx(0.024 * 4.0 / 9.0));
    // l'aria: a 650 km/h ne concede 15, a metà fra le tacche
    Configurazione f(DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml"));
    ComandiConfigurazione cc;
    cc.flap_tacca = 3;
    AriaConfigurazione a;
    a.ias_kmh = 650.0, a.q = 20000.0;
    for (int i = 0; i < 600; ++i) f.passo(cc, a, DT);
    CHECK(f.flap(0) == doctest::Approx(15.0).epsilon(0.01));
    // bloccato giù: il rollio c'è, e a velocità doppia si strappa
    Banco r(450.0, 1000.0);
    r.cc.flap_tacca = 3;
    r.avanti(7.0);
    r.conf.colpo(0, 0.9);
    r.cc.flap_tacca = 0;
    r.avanti(7.0);
    CHECK(r.conf.flap_bloccato(0));
    CHECK(r.conf.flap(0) == doctest::Approx(30.0).epsilon(0.01));
    CHECK(r.conf.flap(1) == doctest::Approx(0.0));
    CHECK(r.conf.contributo().dcll > 0.0);
    // i flap dicono che il decollo può tornare: CL in più di 0,14 sui 0,85 che chiede il dossier 09
    Configurazione g(DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml"));
    g.colpo(0, 0.9);
    cc.flap_tacca = 0;
    AriaConfigurazione v;
    v.ias_kmh = 900.0, v.q = 38000.0;
    g.passo(cc, v, DT);
    CHECK_FALSE(g.flap_strappato(0));
}

TEST_CASE("configurazione nel volo: la firma sale, i tasti funzionano, il nastro sa dov'è") {
    VoloProva v(DATI);
    ComandiBanco c;
    const auto firma = [&] { return v.bersaglio().configurazioni; };
    const unsigned prima = firma();
    c.carrello = true;
    v.passo(c, DT);
    c.carrello = false;
    CHECK(v.carrello_leva_giu());
    for (int i = 0; i < 60; ++i) v.passo(c, DT);
    CHECK(v.configurazione().stato_gamba(0) != StatoGamba::su);
    CHECK(firma() != prima);
    c.flap_giu = true;
    v.passo(c, DT);
    c.flap_giu = false;
    CHECK(v.flap_tacca() == 1);
    c.aerofreno = true;
    for (int i = 0; i < 180; ++i) v.passo(c, DT);
    CHECK(v.configurazione().aerofreno() > 20.0);
    c.aerofreno = false;
    for (int i = 0; i < 180; ++i) v.passo(c, DT);
    CHECK(v.configurazione().aerofreno() == 0.0);
}

TEST_CASE("configurazione: un volo con carrello, flap e aerofreno si rivede dal nastro uguale, fino all'impronta") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    ComandiBanco parti;
    parti.conferma = true;
    m.passo(parti, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    for (int i = 0; i < 60 * 90; ++i) {
        ComandiBanco c;
        c.volo.quota = i == 0;
        c.volo.manetta_dir = i < 60 * 8 ? -1 : 0;   // al minimo, per rallentare
        c.aerofreno = i >= 60 && i < 60 * 25;
        c.flap_giu = i == 60 * 20;
        c.carrello = i == 60 * 30 || i == 60 * 60;
        m.passo(c, DT);
    }
    CHECK_FALSE(m.volo().configurazione().a_riposo());
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    for (int i = 0; i < 300 && m.fase() != ScenaMissione::Fase::debriefing; ++i) m.passo({}, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    const RegistroComandi l = RegistroComandi::da_byte(m.registro().in_byte());
    ScenaReplay r(DATI, l);
    r.completa();
    CHECK_FALSE(r.divergenza());
    r.salta(r.durata());
    r.completa();
    CHECK(r.dal_vivo().fase() == ScenaMissione::Fase::debriefing);
    CHECK(r.dal_vivo().impronta() == m.impronta());
}

TEST_CASE("carrello: estraendolo oltre il picco non solo s'incastra: l'impianto 1 comincia a perdere") {
    VoloProva v(DATI);
    REQUIRE_FALSE(v.sistemi().idraulica_toccata(0));
    v.alla_velocita(700.0);
    ComandiBanco c;
    c.carrello = true;
    v.passo(c, DT);
    c.carrello = false;
    for (int i = 0; i < 180; ++i) v.passo(c, DT);
    CHECK(v.configurazione().stato_gamba(0) == StatoGamba::incastrata);
    CHECK(v.sistemi().idraulica_toccata(0));
    CHECK_FALSE(v.sistemi().idraulica_toccata(1));
}

TEST_CASE("firma: sale coi gradini dell'aerofreno, di fronte e da sopra; da sotto niente") {
    const FirmaRadar f = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    const auto bit = [&](const char* n) { return 1u << f.indice_configurazione(n); };
    const double di_fronte = f.sigma(10.0, 0.0, 0.0), g1 = f.sigma(10.0, 0.0, 0.0, bit("aerofreno_1")), g2 = f.sigma(10.0, 0.0, 0.0, bit("aerofreno_2")), g3 = f.sigma(10.0, 0.0, 0.0, bit("aerofreno_3"));
    CHECK(g1 > di_fronte);
    CHECK(g2 > g1);
    CHECK(g3 > g2);
    CHECK(10.0 * std::log10(g3 / di_fronte) == doctest::Approx(10.0).epsilon(0.05));
    CHECK(f.sigma(10.0, 0.0, -45.0, bit("aerofreno_3")) == doctest::Approx(f.sigma(10.0, 0.0, -45.0)));
}

TEST_CASE("modello: flap, gambe, portelli, vani e aerofreno ci sono, e a riposo non si disegnano") {
    const Modello m = Modello::carica(DATI + "/modelli/prizrak.toml");
    // i flap si vedono anche chiusi: due sezioni per lato, fra la fusoliera e l'elevone
    for (const char* n : {"flap_int_sx", "flap_est_sx", "flap_int_dx", "flap_est_dx", "elevone_sx", "elevone_dx"}) {
        CAPTURE(n);
        const int k = m.parte(n);
        REQUIRE(k >= 0);
        CHECK_FALSE(m.parti[static_cast<std::size_t>(k)].nascosta);
    }
    for (const char* n : {"gamba_anteriore", "gamba_sinistra", "gamba_destra", "portello_ant_sx", "portello_ant_dx", "portello_sx", "portello_dx", "vano_ant", "vano_sx", "vano_dx", "aerofreno", "aerofreno_vano"}) {
        CAPTURE(n);
        const int k = m.parte(n);
        REQUIRE(k >= 0);
        CHECK(m.parti[static_cast<std::size_t>(k)].nascosta);
    }
    CHECK_FALSE(m.parti[static_cast<std::size_t>(m.parte("torretta"))].nascosta);
}

TEST_CASE("flap: quattro posizioni dalla leva; la pagina CONF li comanda e dice dove sono") {
    VoloProva v(DATI);
    v.alla_velocita(400.0);
    {
        ComandiBanco a;
        a.pagina_stato = true;   // l'MFD destro è quello attivo
        v.passo(a, DT);
    }
    v.scegli_pagina(1, VoloProva::CONF);
    REQUIRE(v.pagina_mfd(1) == VoloProva::CONF);
    ComandiBanco c;
    c.mfd_tasto = 0;   // FL+
    for (int i = 1; i <= 4; ++i) {
        v.passo(c, DT);
        CHECK(v.flap_tacca() == std::min(i, 3));
    }
    c.mfd_tasto = 1;   // FL−
    v.passo(c, DT);
    CHECK(v.flap_tacca() == 2);
    c.mfd_tasto = 2;   // CAR
    v.passo(c, DT);
    CHECK(v.carrello_leva_giu());
    c.mfd_tasto = -1;
    v.passo(c, DT);
}

