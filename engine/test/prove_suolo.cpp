// Le ruote, il decollo e la visiera (nodo 59): i controlli del dossier 25, §P8.9 e §C3.

#include <cmath>
#include <string>

#include "doctest.h"
#include "nucleo/configurazione.hpp"
#include "nucleo/terreno.hpp"
#include "nucleo/volo.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "sole.hpp"
#include "volo_prova.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;

struct Pista {
    Aereo aereo;
    Configurazione conf;
    Pista(double carburante) : aereo(DatiAereo::carica(DATI + "/aerei/prizrak/aereo.toml"), LeggiVolo::carica(DATI + "/aerei/prizrak/comandi_volo.toml")), conf(DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml")) {
        aereo.inizia_a_terra(0.0, 0.0, 300.0, 0.0, carburante);
        conf.tutto_giu();
    }
    ComandiConfigurazione cc;
    void passo(const ComandiVolo& c, double freno = 0.0) {
        cc.carrello_giu = true;
        AriaConfigurazione a;
        const double ias = aereo.velocita_indicata();
        a.ias_kmh = ias * 3.6, a.q = 0.5 * 1.225 * ias * ias, a.mach = aereo.mach(), a.massa = aereo.massa();
        conf.passo(cc, a, DT);
        aereo.contatto(contatto_ruote(conf, 300.0, aereo.velocita_suolo() * 3.6, c.pedaliera, freno, true, true));
        ContributoAero ca = conf.contributo();
        ca.effetto_suolo = 1.12;
        aereo.contributo(ca);
        aereo.passo(c, DT);
    }
};

// La corsa: manetta a fondo, tira alla velocità di rotazione del dossier, fino a 12°. Metri fino al distacco delle ruote, e la velocità
struct Corsa {
    double metri = 0.0, kmh = 0.0;
};
Corsa corsa(double carburante, bool pb, double v_rot) {
    Pista p(carburante);
    p.cc.flap_tacca = 2;
    for (int i = 0; i < 60 * 6; ++i) p.passo(ComandiVolo{0.0, 0.0, 0.0, 0.0, false}, 1.0);
    const double y0 = p.aereo.stato().y;
    ComandiVolo c;
    c.manetta = 1.0;
    c.postbruciatore = pb;
    for (int i = 0; i < 60 * 90; ++i) {
        const double v = p.aereo.velocita_indicata() * 3.6;
        c.cloche_y = v >= v_rot && p.aereo.beccheggio() < 12.0 ? 1.0 : 0.0;
        p.passo(c);
        if (i > 60 && !p.aereo.a_terra()) return {p.aereo.stato().y - y0, p.aereo.velocita_indicata() * 3.6};
    }
    return {-1.0, 0.0};
}
}  // namespace

TEST_CASE("ruote: fermo sulle ruote regge, i carichi stanno sulle tre gambe") {
    Pista p(7000.0);
    ComandiVolo c;
    c.manetta = 0.0;
    for (int i = 0; i < 60 * 10; ++i) p.passo(c, 1.0);
    const auto& s = p.aereo.stato();
    CHECK(p.aereo.a_terra());
    CHECK(s.z - 300.0 == doctest::Approx(1.75).epsilon(0.05));
    CHECK(std::abs(p.aereo.beccheggio()) < 0.5);
    CHECK(std::abs(p.aereo.rollio()) < 0.1);
    CHECK(p.aereo.velocita_suolo() < 0.05);
    CHECK(p.aereo.nz() == doctest::Approx(1.0).epsilon(0.05));
    const double peso = p.aereo.massa() * 9.80665;
    CHECK(p.aereo.carico_gamba(0) + p.aereo.carico_gamba(1) + p.aereo.carico_gamba(2) == doctest::Approx(peso).epsilon(0.03));
    CHECK(p.aereo.carico_gamba(1) == doctest::Approx(p.aereo.carico_gamba(2)).epsilon(0.01));
}

TEST_CASE("ruote: la corsa di decollo del dossier 25") {
    const Corsa pb_pieno = corsa(9100.0, true, 293.0), secco_pieno = corsa(9100.0, false, 293.0), pb_leggero = corsa(4650.0, true, 267.0), secco_leggero = corsa(4650.0, false, 267.0);
    MESSAGE("26,1 t PB " << pb_pieno.metri << " m a " << pb_pieno.kmh << "; secco " << secco_pieno.metri << " m a " << secco_pieno.kmh);
    MESSAGE("21,65 t PB " << pb_leggero.metri << " m a " << pb_leggero.kmh << "; secco " << secco_leggero.metri << " m a " << secco_leggero.kmh);
    // Il dossier fa i conti a punto-massa, con la rotazione da subito: qui il ruotino si stacca solo quando l'equilibratore vince il peso, oltre i 300 km/h. Viene più lungo, e si dice (dossier 25 §P8.9)
    CHECK(pb_pieno.metri == doctest::Approx(709.0).epsilon(0.15));
    CHECK(secco_pieno.metri == doctest::Approx(1065.0).epsilon(0.20));
    CHECK(pb_leggero.metri == doctest::Approx(533.0).epsilon(0.15));
    CHECK(secco_leggero.metri == doctest::Approx(777.0).epsilon(0.20));
    CHECK(pb_pieno.metri < 2600.0 * 0.5);   // la Sosna basta
    CHECK(secco_pieno.metri < 2600.0 * 0.6);
    CHECK(pb_pieno.kmh == doctest::Approx(380.0).epsilon(0.08));
    CHECK(secco_pieno.kmh == doctest::Approx(350.0).epsilon(0.10));
}

TEST_CASE("ruote: i freni fermano, lo sterzo gira, la pedaliera oltre un quarto scarica l'altra ruota") {
    Pista p(7000.0);
    ComandiVolo c;
    c.manetta = 1.0;
    while (p.aereo.velocita_suolo() * 3.6 < 200.0) p.passo(c);
    c.manetta = 0.0;
    const double y0 = p.aereo.stato().y;
    while (p.aereo.velocita_suolo() > 0.3) p.passo(c, 1.0);
    const double frenata = p.aereo.stato().y - y0;
    MESSAGE("da 200 km/h a zero: " << frenata << " m");
    CHECK(frenata > 300.0);
    CHECK(frenata < 900.0);
    // lo sterzo a passo d'uomo
    Pista q(7000.0);
    ComandiVolo g;
    g.manetta = 0.4;
    while (q.aereo.velocita_suolo() * 3.6 < 30.0) q.passo(g);
    g.manetta = 0.1;
    g.pedaliera = 1.0;
    for (int i = 0; i < 60 * 2; ++i) q.passo(g);
    CHECK(q.aereo.prua() > 15.0);
    CHECK(q.aereo.prua() < 90.0);
    // i limiti
    const Configurazione conf(DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml"));
    Configurazione giu = conf;
    giu.tutto_giu();
    CHECK(contatto_ruote(giu, 0.0, 40.0, 1.0, 0.0, true, true).gambe[0].sterzo == doctest::Approx(31.0));
    CHECK(contatto_ruote(giu, 0.0, 200.0, 1.0, 0.0, true, true).gambe[0].sterzo == doctest::Approx(8.0));
    CHECK(contatto_ruote(giu, 0.0, 300.0, 1.0, 0.0, true, true).gambe[0].sterzo == doctest::Approx(0.0));
    const ContattoSuolo tutto = contatto_ruote(giu, 0.0, 40.0, 1.0, 1.0, true, true);
    CHECK(tutto.gambe[1].freno_n == doctest::Approx(0.0));   // pedaliera a destra: la sinistra è libera
    CHECK(tutto.gambe[2].freno_n > 0.0);
}

TEST_CASE("ruote: la Sosna è spianata, e fuori no") {
    const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    double x = 0.0, y = 0.0;
    t.metri(50.810, 10.840, x, y);
    const double ux = std::sin(60.0 * 3.14159265358979 / 180.0), uy = std::cos(60.0 * 3.14159265358979 / 180.0);
    const double z0 = t.quota(x, y);
    for (double s = -1300.0; s <= 1300.0; s += 100.0) CHECK(std::abs(t.quota(x + ux * s, y + uy * s) - z0) < 0.2);
    CHECK(t.spianata(x, y));
    CHECK_FALSE(t.spianata(x + 3000.0, y));
}

TEST_CASE("ruote: dalla Sosna si decolla, e la leva non sale col peso sulle ruote") {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_partenza_a_terra(50.80483, 10.82588, 60.0, 7000.0);
    CHECK(v.a_terra());
    CHECK(v.freno_stazionamento());
    ComandiBanco c;
    c.carrello = true;
    v.passo(c, DT);
    CHECK(v.configurazione().gamba_bloccata_giu(0));
    c = {};
    const auto x0 = v.aereo().stato();
    c.volo.manetta_analogica = true;
    c.volo.manetta = 1.0;
    for (int i = 0; i < 300; ++i) v.passo(c, DT);
    CHECK(std::hypot(v.aereo().stato().x - x0.x, v.aereo().stato().y - x0.y) < 2.0);   // il freno tiene
    ComandiBanco f = c;
    f.freno_fermo = true;
    v.passo(f, DT);
    CHECK_FALSE(v.freno_stazionamento());
    for (int i = 0; i < 60 * 19; ++i) v.passo(c, DT);
    CHECK(v.torre_verde());
    bool staccato = false;
    for (int i = 0; i < 60 * 60 && !staccato; ++i) {
        c.volo.cloche_analogica = true;
        c.volo.cloche_y = v.aereo().velocita_indicata() * 3.6 >= 280.0 && v.aereo().beccheggio() < 12.0 ? 1.0 : 0.0;
        v.passo(c, DT);
        staccato = !v.a_terra() && v.aereo().stato().z - x0.z > 20.0;
    }
    CHECK(staccato);
    CHECK_FALSE(v.schiantato());
    // sale: ora la leva va. Va tirata subito, e col motore ridotto: i 500 km/h arrivano presto (dossier 25)
    c.volo.manetta = 0.6;
    ComandiBanco su = c;
    su.carrello = true;
    v.passo(su, DT);
    for (int i = 0; i < 60 * 30; ++i) {
        c.volo.cloche_y = std::clamp((10.0 - v.aereo().beccheggio()) * 0.1, -1.0, 1.0);
        v.passo(c, DT);
    }
    CHECK_FALSE(v.schiantato());
    CHECK(v.aereo().stato().z - x0.z > 200.0);
    CHECK(v.aereo().velocita_indicata() * 3.6 < 600.0);
    CHECK_FALSE(v.configurazione().gamba_bloccata_giu(0));
    CHECK(v.configurazione().stato_gamba(1) == StatoGamba::su);
}

TEST_CASE("ruote: troppo duro, la gamba cede; a pancia è uno schianto") {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_partenza(50.8048, 10.8259, 3.0, 60.0);
    v.alla_velocita(300.0);
    ComandiBanco c;
    bool schianto = false;
    for (int i = 0; i < 60 * 20 && !schianto; ++i) {
        v.passo(c, DT);
        schianto = v.schiantato();
    }
    CHECK(schianto);
}

TEST_CASE("casco: la visiera scurisce e lascia passare meno Sole, e non tocca la simulazione") {
    VoloProva a(DATI, RegolazioniBrandeggio{});
    Tela t;
    a.imposta_sole(290, 12.0, 50.8, 10.8);
    a.disegna(t, 0.0, {});
    const auto chiaro = a.palette().rgb(200);
    CHECK_FALSE(a.visiera_giu());
    a.cambia_visiera();
    ComandiBanco c;
    for (int i = 0; i < 30; ++i) a.passo(c, DT);
    CHECK(a.visiera_posizione() == doctest::Approx(1.0));
    a.disegna(t, 0.0, {});
    const auto scuro = a.palette().rgb(200);
    CHECK(scuro[1] < chiaro[1] * 0.6 + 1.0);
    CHECK(scuro[2] <= scuro[0]);   // marrone: il blu cala più del rosso
    a.cambia_visiera();
    for (int i = 0; i < 30; ++i) a.passo(c, DT);
    a.disegna(t, 0.0, {});
    CHECK(a.visiera_posizione() == doctest::Approx(0.0));
    // il Sole davanti agli occhi vela tutto, e con la visiera un quarto. Nessuna delle due cose tocca il volo
    const auto sole = posizione_sole(290, 8.3, 50.8, 10.8);
    VoloProva b(DATI, RegolazioniBrandeggio{});
    b.imposta_partenza(50.8, 10.8, 800.0, sole.az_gradi);
    b.imposta_sole(290, 8.3, 50.8, 10.8);
    b.disegna(t, 0.0, {});
    const double contro_sole = b.abbaglio();
    VoloProva o(DATI, RegolazioniBrandeggio{});
    o.imposta_partenza(50.8, 10.8, 800.0, sole.az_gradi + 180.0);
    o.imposta_sole(290, 8.3, 50.8, 10.8);
    o.disegna(t, 0.0, {});
    CHECK(contro_sole > 0.05);
    CHECK(o.abbaglio() == doctest::Approx(0.0));
}

TEST_CASE("missione: dalla base i tempi del piano si spostano, in volo restano quelli del foglio") {
    ScenaMissione base(DATI, DATI + "/missioni/lauda.toml", RegolazioniBrandeggio{});
    const double t_base = base.dati_missione().rotta.front().tempo_s;
    const double f_base = base.dati_missione().finestra_s;
    ScenaMissione aria(DATI, DATI + "/missioni/lauda.toml", RegolazioniBrandeggio{});
    aria.opzioni_gioco().regole.partenza_in_volo = true;
    aria.decolla();
    CHECK(aria.dati_missione().rotta.front().tempo_s == doctest::Approx(361.0));
    CHECK(aria.dati_missione().finestra_s == doctest::Approx(1200.0));
    CHECK(t_base > 361.0);
    CHECK(f_base > 1200.0);
    base.decolla();
    CHECK(base.dati_missione().rotta.front().tempo_s == doctest::Approx(t_base));
    CHECK(base.volo().a_terra());
    // sulla riga di mezzo, nel verso della pista
    const auto& st = base.volo().aereo().stato();
    double bx = 0.0, by = 0.0;
    base.volo().terreno().metri(50.810, 10.840, bx, by);
    const double G = 3.14159265358979 / 180.0;
    CHECK(std::abs((st.x - bx) * std::cos(60.0 * G) - (st.y - by) * std::sin(60.0 * G)) < 1.0);
    CHECK(base.volo().aereo().prua() == doctest::Approx(60.0).epsilon(0.01));
    CHECK_FALSE(aria.volo().a_terra());
}
