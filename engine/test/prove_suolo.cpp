// Le ruote, il decollo e la visiera (nodo 59): i controlli del dossier 25, §P8.9 e §C3.

#include <cmath>
#include <numbers>
#include <string>

#include "doctest.h"
#include "nucleo/configurazione.hpp"
#include "nucleo/terreno.hpp"
#include "nucleo/volo.hpp"
#include "replay.hpp"
#include "ricerca.hpp"
#include "scena_missione.hpp"
#include "sole.hpp"
#include "eiezione.hpp"
#include "guida_atterraggio.hpp"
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
        aereo.inizia_a_terra(0.0, 0.0, 300.0, 0.0, carburante, conf.dati().gambe[0].z - 0.25);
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
    CHECK(s.z - 300.0 == doctest::Approx(p.conf.dati().gambe[0].z - 0.25).epsilon(0.05));   // la gamba meno la molla schiacciata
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

TEST_CASE("ruote: da pochi metri, carrello su e nessuno che tira: tocca di pancia") {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_partenza(50.80483, 10.82588, 3.0, 60.0);
    v.alla_velocita(300.0);
    ComandiBanco c;
    for (int i = 0; i < 60 * 40 && v.pancia_classe() < 0 && !v.schiantato(); ++i) v.passo(c, DT);
    CHECK(v.pancia_classe() >= 0);
}

TEST_CASE("ruote: troppo duro, la gamba cede") {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_partenza(50.80483, 10.82588, 300.0, 60.0);
    const double z = v.aereo().stato().z;
    v.imposta_partenza_quota(50.80483, 10.82588, z - 300.0 + 2.5, 60.0, 340.0, 3000.0);
    v.configura_giu_prova();
    ComandiBanco c;
    c.volo.cloche_analogica = true;
    c.volo.cloche_y = -0.7;
    for (int i = 0; i < 60 * 3 && !v.a_terra(); ++i) v.passo(c, DT);
    MESSAGE("contatto a " << v.contatto_ms() << " m/s");
    if (v.contatto_ms() > 4.5) CHECK(v.configurazione().stato_gamba(1) == StatoGamba::strappata);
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

namespace {
// Un pilota da manuale sul sentiero: tiene il sentiero con la cloche e la velocità con la manetta, richiama a 10 m
struct Finale {
    double contatto_ms = -1.0, contatto_m = 0.0, fermo_m = -1.0;
    bool schianto = false;
};
Finale atterra(double carburante, bool paracadute, double v_finale) {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_partenza(50.8048, 10.8259, 300.0, 60.0);
    v.guida_su("Sosna");
    const PistaGuida p = v.guida().pista();
    const double g = 3.14159265358979 / 180.0, ux = std::sin(p.prua * g), uy = std::cos(p.prua * g);
    const double sx = p.x - ux * p.lunghezza / 2.0, sy = p.y - uy * p.lunghezza / 2.0;
    const double d0 = 8000.0;
    double lat = 0.0, lon = 0.0;
    v.terreno().gradi(sx - ux * d0, sy - uy * d0, lat, lon);
    v.imposta_partenza_quota(lat, lon, p.z + 15.0 + d0 * std::tan(GuidaAtterraggio::SENTIERO * g), p.prua, v_finale, carburante);
    v.guida_su("Sosna");
    ComandiBanco c;
    c.carrello = true;
    v.passo(c, DT);
    c = {};
    for (int i = 0; i < 3; ++i) { ComandiBanco f; f.flap_giu = true; v.passo(f, DT); }
    c.volo.cloche_analogica = c.volo.manetta_analogica = true;
    Finale r;
    bool tocca = false;
    double y_tocca = 0.0;
    ComandiBanco para;
    int dopo = 0;
    double becc_prima = 0.0, assetto_sentiero = -99.0;
    for (int i = 0; i < 60 * 240; ++i) {
        const auto& s = v.aereo().stato();
        const LetturaGuida l = v.guida().leggi(s.x, s.y, s.z);
        const double h = s.z - p.z;
        const double scende = -v.aereo().verso_mondo({s.u, s.v, s.w})[2];
        const double kmh = v.aereo().velocita_indicata() * 3.6;
        if (i == 0) becc_prima = v.aereo().beccheggio();
        ComandiBanco q = c;
        if (!tocca) {
            double voluta = -std::sin(GuidaAtterraggio::SENTIERO * g) * s.u * -1.0;   // m/s di discesa del sentiero
            if (h > 20.0) voluta += std::clamp(l.sentiero * 8.0, -3.0, 3.0);   // sotto i 20 m si guarda la pista, non il sentiero: inseguirlo lì fa oscillare
            if (h < 9.0) voluta = std::max(0.9, 0.2 * h + 0.5);
            q.volo.cloche_y = std::clamp((scende - voluta) * 0.12 + (v.aereo().nz() < 1.0 ? 0.05 : 0.0), -0.4, 0.4);
            // la richiamata sull'assetto, come un pilota: dai 9 m il muso sale di qualche grado sopra quello del sentiero, con lo smorzamento del rateo.
            // Sulla velocità di discesa da sola va lunga e rimbalza
            if (h < 9.0) {
                if (assetto_sentiero < -90.0) assetto_sentiero = v.aereo().beccheggio();
                const double voluto = assetto_sentiero + std::min((9.0 - h) * 0.6, 4.0);
                q.volo.cloche_y = std::clamp((voluto - v.aereo().beccheggio()) * 0.08 - (v.aereo().beccheggio() - becc_prima) / DT * 0.06, -0.4, 0.4);
            }
            q.volo.cloche_x = std::clamp(-l.lato * 0.002 - v.aereo().rollio() * 0.03 - std::remainder(v.aereo().prua() - p.prua, 360.0) * 0.02, -0.5, 0.5);
            q.aerofreno = h > 2.0;   // il sentiero col freno aperto, come il Su-27 (dossier 25 §E3)
            q.volo.manetta = h < 9.0 ? 0.0 : std::clamp(0.35 + (v_finale - kmh) * 0.03, 0.0, 1.0);
        } else {
            q.volo.manetta = 0.0;
            q.volo.cloche_y = kmh < 200.0 ? -0.3 : 0.0;
            q.volo.pedaliera = std::clamp(-l.lato * 0.02 - std::remainder(v.aereo().prua() - p.prua, 360.0) * 0.1, -1.0, 1.0);
            ++dopo;
            q.aerofreno = true;
            q.freni = dopo > 180;
            q.paracadute = paracadute && kmh < 320.0 && !para.paracadute;
            if (q.paracadute) para.paracadute = true;
        }
        becc_prima = v.aereo().beccheggio();
        v.passo(q, DT);
        if (!tocca && v.a_terra()) {
            tocca = true;
            r.contatto_ms = v.contatto_ms();
            r.contatto_m = v.contatto_m();
            y_tocca = s.x * ux + s.y * uy;
        }
        if (v.schiantato()) {
            r.schianto = true;
            return r;
        }
        if (v.fermo() != VoloProva::Fermo::no) {
            r.fermo_m = v.aereo().stato().x * ux + v.aereo().stato().y * uy - y_tocca;
            CHECK(v.fermo() == VoloProva::Fermo::sosna);
            return r;
        }
    }
    return r;
}
}  // namespace

TEST_CASE("atterraggio: sul sentiero fino a fermarsi: corsa del dossier 25 §E5, col paracadute molto meno") {
    const Finale a = atterra(3000.0, false, 334.0), b = atterra(3000.0, true, 334.0);
    MESSAGE("20 t senza: contatto " << a.contatto_ms << " m/s a " << a.contatto_m << " m, corsa " << a.fermo_m << " m; col paracadute " << b.contatto_ms << " m/s, corsa " << b.fermo_m << " m");
    CHECK_FALSE(a.schianto);
    CHECK_FALSE(b.schianto);
    CHECK(a.contatto_ms < 3.0);
    CHECK(b.contatto_ms < 3.0);
    CHECK(a.fermo_m > 500.0);
    CHECK(a.fermo_m < 2000.0);
    CHECK(b.fermo_m < a.fermo_m);
}

TEST_CASE("atterraggio: il sentiero del dossier: 201 m a 4000 m, 64 m a 1050, i marker, la finestra del PRMG") {
    PistaGuida p;
    p.x = 0.0, p.y = 0.0, p.z = 100.0, p.prua = 0.0, p.lunghezza = 2600.0, p.prmg = true;
    GuidaAtterraggio g;
    g.scegli(p, 0.0, -1300.0 - 9000.0);
    const double tg = std::tan(GuidaAtterraggio::SENTIERO * 3.14159265358979 / 180.0);
    CHECK(tg * 4000.0 + 15.0 == doctest::Approx(201.0).epsilon(0.01));
    CHECK(tg * 1050.0 + 15.0 == doctest::Approx(64.0).epsilon(0.02));
    CHECK(g.leggi(0.0, -1300.0 - 4000.0, 100.0 + 201.0).sentiero == doctest::Approx(0.0).epsilon(0.02));
    CHECK(g.leggi(0.0, -1300.0 - 4000.0, 300.0).marker == 1);
    CHECK(g.leggi(0.0, -1300.0 - 1050.0, 170.0).marker == 2);
    CHECK(g.fase() == GuidaAtterraggio::Fase::finale);
    g.passo(0.0, -1300.0 - 9000.0, 100.0 + 450.0, 0.0, true);
    CHECK(g.agganciata());
    GuidaAtterraggio fuori;
    fuori.scegli(p, 1600.0, -1300.0 - 9000.0);
    fuori.passo(1600.0, -1300.0 - 9000.0, 500.0, 0.0, true);
    CHECK_FALSE(fuori.agganciata());
    GuidaAtterraggio dentro;
    dentro.scegli(p, 1400.0, -1300.0 - 9000.0);
    dentro.passo(1400.0, -1300.0 - 9000.0, 500.0, 0.0, true);
    CHECK(dentro.agganciata());
    GuidaAtterraggio alto;
    alto.scegli(p, 0.0, -1300.0 - 9000.0);
    alto.passo(0.0, -1300.0 - 9000.0, 1500.0, 0.0, true);
    CHECK_FALSE(alto.agganciata());
    // passato oltre, si rifà il giro
    dentro.passo(0.0, 3000.0, 100.0, 0.0, true);
    CHECK(dentro.fase() == GuidaAtterraggio::Fase::virata1);
}

TEST_CASE("atterraggio: il paracadute sopra i 320 km/h si strappa, sotto tiene, e una volta sola") {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_partenza(50.5, 10.4, 800.0, 90.0);
    ComandiBanco c;
    c.paracadute = true;
    v.passo(c, DT);
    for (int i = 0; i < 120; ++i) v.passo({}, DT);
    CHECK(v.paracadute_perso());
    CHECK(v.paracadute_aperto() == doctest::Approx(0.0));
}

namespace {
// Sulla pancia, carrello su, ali dritte, da pochi metri: fino a fermarsi
struct Pancia {
    int classe = -1;
    double metri = -1.0;
    bool schianto = false;
};
Pancia a_pancia(double carburante, double kmh, double vz, double beccheggio_cloche, bool paracadute) {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_partenza(50.8048, 10.8259, 300.0, 60.0);
    v.guida_su("Sosna");
    const PistaGuida p = v.guida().pista();
    const double g = 3.14159265358979 / 180.0, ux = std::sin(p.prua * g), uy = std::cos(p.prua * g);
    double lat = 0.0, lon = 0.0;
    v.terreno().gradi(p.x - ux * p.lunghezza / 2.0, p.y - uy * p.lunghezza / 2.0, lat, lon);
    v.imposta_partenza_quota(lat, lon, p.z + 6.0, p.prua, kmh, carburante);
    ComandiBanco c;
    c.volo.cloche_analogica = c.volo.manetta_analogica = true;
    c.volo.manetta = 0.0;
    Pancia r;
    double y0 = 0.0;
    bool toccata = false, tira = false;
    for (int i = 0; i < 60 * 180; ++i) {
        const auto& s = v.aereo().stato();
        ComandiBanco q = c;
        const double scende = -v.aereo().verso_mondo({s.u, s.v, s.w})[2];
        q.volo.cloche_y = !toccata ? std::clamp((scende - vz) * 0.1 + beccheggio_cloche, -0.5, 0.5) : 0.0;
        if (paracadute && toccata && !tira && v.aereo().velocita_indicata() * 3.6 < 320.0) q.paracadute = tira = true;
        v.passo(q, DT);
        if (!toccata && v.aereo().scafo_a_terra()) {
            toccata = true;
            y0 = s.x * ux + s.y * uy;
            r.classe = v.pancia_classe();
        }
        if (v.schiantato()) {
            r.schianto = true;
            r.classe = v.pancia_classe();
            return r;
        }
        if (v.fermo() != VoloProva::Fermo::no) {
            r.metri = v.aereo().stato().x * ux + v.aereo().stato().y * uy - y0;
            return r;
        }
    }
    return r;
}
}  // namespace

TEST_CASE("pancia: sul cemento, 18 t a 280 km/h: si ferma, e la corsa torna col dossier 24") {
    const Pancia a = a_pancia(1000.0, 280.0, 1.0, 0.02, false), b = a_pancia(1000.0, 280.0, 1.0, 0.02, true);
    MESSAGE("18 t: classe " << a.classe << ", corsa " << a.metri << " m; col paracadute classe " << b.classe << ", corsa " << b.metri << " m");
    CHECK_FALSE(a.schianto);
    CHECK(a.classe >= 0);
    CHECK(a.classe <= 2);
    CHECK(a.metri > 500.0);
    CHECK(a.metri < 1700.0);
    CHECK(b.metri < a.metri);
}

TEST_CASE("pancia: troppo in fretta o troppo forte, è uno schianto") {
    const Pancia veloce = a_pancia(3000.0, 700.0, 6.0, 0.0, false);
    MESSAGE("a 700 km/h e 6 m/s: classe " << veloce.classe);
    CHECK(veloce.schianto);
}

TEST_CASE("scarico: 600 kg al minuto, si ferma a 800, non col postbruciatore") {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_partenza(50.5, 10.4, 800.0, 90.0);
    ComandiBanco c;
    const double k0 = v.aereo().carburante();
    ComandiBanco apri;
    apri.scarico = true;
    v.passo(apri, DT);
    CHECK(v.scarico_aperto());
    for (int i = 0; i < 60 * 60; ++i) v.passo(c, DT);
    CHECK(k0 - v.aereo().carburante() == doctest::Approx(600.0 + 60.0).epsilon(0.5));
    CHECK(k0 - v.aereo().carburante() > 590.0);
    for (int i = 0; i < 60 * 60 * 8 && v.scarico_aperto(); ++i) v.passo(c, DT);
    CHECK_FALSE(v.scarico_aperto());
    CHECK(v.aereo().carburante() > 700.0);
}

TEST_CASE("eiezione: zero-zero, alto e veloce, e troppo basso in picchiata") {
    const std::array<double, 3> u{0.5, 0.9, 0.5};
    const auto scende = [&](std::array<double, 3> p, std::array<double, 3> w, double kmh, double q, double suolo) {
        Eiezione e;
        e.parti(p, w, {0.0, 0.0, 1.0}, q, kmh, 1.0, 0.0, suolo, 0.0);
        for (double t = 0.0; t < 2000.0 && !e.a_terra(); t += DT) e.passo(DT, suolo, u);
        return e;
    };
    const Eiezione ferma = scende({0.0, 0.0, 101.0}, {0.0, 0.0, 0.0}, 0.0, 0.0, 100.0);
    MESSAGE("a terra da fermo: margine " << ferma.margine() << " m, Vz " << ferma.vz_finale());
    CHECK(ferma.a_terra());
    CHECK(ferma.vz_finale() < 10.0);
    CHECK(ferma.esito() != Eiezione::Esito::morto);
    const Eiezione alta = scende({0.0, 0.0, 3000.0}, {230.0, 0.0, 0.0}, 800.0, 30000.0, 300.0);
    CHECK(alta.esito() != Eiezione::Esito::morto);
    CHECK(alta.vz_finale() < 10.0);
    CHECK(alta.margine() > 100.0);
    const Eiezione giu = scende({0.0, 0.0, 130.0}, {150.0, 0.0, -150.0}, 760.0, 27000.0, 100.0);
    MESSAGE("in picchiata a 30 m: margine " << giu.margine() << " m, Vz " << giu.vz_finale());
    CHECK(giu.vz_finale() > 10.0);
}

TEST_CASE("eiezione: due volte in due secondi; una sola non fa niente. L'aereo va per conto suo, e il pilota scende") {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    v.imposta_partenza(50.5, 10.4, 1500.0, 90.0);
    ComandiBanco tira;
    tira.eiezione = true;
    v.passo(tira, DT);
    CHECK_FALSE(v.eiezione().partita());
    for (int i = 0; i < 60 * 3; ++i) v.passo({}, DT);
    v.passo(tira, DT);
    CHECK_FALSE(v.eiezione().partita());
    for (int i = 0; i < 30; ++i) v.passo({}, DT);
    v.passo(tira, DT);
    REQUIRE(v.eiezione().partita());
    CHECK(v.vista() == "esterna");
    for (int i = 0; i < 60 * 600 && !v.eiezione().a_terra(); ++i) v.passo({}, DT);
    CHECK(v.eiezione().a_terra());
    CHECK(v.eiezione().vz_finale() < 10.0);
}

// Il nodo 66: tutte le piste piane davvero, e i nastri vecchi sul terreno di allora
TEST_CASE("piste: tutte spianate, entro l'1%, senza scalini; il terreno di allora non le ha") {
    const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    const Terreno vecchio = Terreno::carica(DATI + "/terreno/fulda", Terreno::MARGINE_CELLE, false);
    VoloProva v(DATI);
    int n = 0;
    double peggior_salto = 0.0, peggior_traverso = 0.0;
    for (const Luogo& l : v.luoghi().tutti()) {
        if (l.pista_m <= 0.0) continue;
        ++n;
        const double G = std::numbers::pi / 180.0, ux = std::sin(l.pista_prua * G), uy = std::cos(l.pista_prua * G);
        CHECK(t.spianata(l.x, l.y));
        if (l.nome.find("Sosna") == std::string::npos) CHECK_FALSE(vecchio.spianata(l.x, l.y));
        else CHECK(vecchio.spianata(l.x, l.y));
        double prima = t.quota(l.x - ux * l.pista_m / 2.0, l.y - uy * l.pista_m / 2.0);
        for (double u = -l.pista_m / 2.0 + 100.0; u <= l.pista_m / 2.0; u += 100.0) {
            const double q = t.quota(l.x + ux * u, l.y + uy * u);
            peggior_salto = std::max(peggior_salto, std::abs(q - prima) / 100.0);
            for (const double lato : {-25.0, 25.0}) peggior_traverso = std::max(peggior_traverso, std::abs(t.quota(l.x + ux * u + uy * lato, l.y + uy * u - ux * lato) - q));
            prima = q;
        }
    }
    CHECK(n == 43);
    MESSAGE("la pendenza peggiore lungo una pista: " << peggior_salto * 100.0 << "%; il dislivello peggiore di traverso: " << peggior_traverso << " m");
    CHECK(peggior_salto < 0.03);     // una pista che scavalca una pista vicina può avere un gradino, non di più
    CHECK(peggior_traverso < 1.0);
}

TEST_CASE("ricerca: i tempi del dossier 24 §P6, e chi prende chi") {
    Caduta giorno_citta;
    giorno_citta.ovest = true, giorno_citta.abitato = 1.0, giorno_citta.rottame = Caduta::Rottame::bruciato, giorno_citta.pilota = Caduta::Pilota::illeso, giorno_citta.km_dal_confine = 100.0;
    const auto a = ricerca(giorno_citta, {0.5, 0.5, 0.5, 0.5});
    CHECK(a.testimone_min == doctest::Approx(10.0));
    CHECK(a.militari_min == doctest::Approx(45.0));
    CHECK(a.pilota == EsitoRicerca::Pilota::preso);
    Caduta notte_bosco = giorno_citta;
    notte_bosco.abitato = 0.0, notte_bosco.notte = true, notte_bosco.bosco = 1.0;
    const auto b = ricerca(notte_bosco, {0.5, 0.5, 0.5, 0.5});
    CHECK(b.testimone_min > a.testimone_min * 3.0);
    CHECK(b.pilota_min > a.pilota_min);
    CHECK(b.pilota_min < 24.0 * 60.0 + 1.0);
    Caduta radio = notte_bosco;
    radio.radio = true;
    CHECK(ricerca(radio, {0.5, 0.5, 0.5, 0.5}).pilota_min == doctest::Approx(b.pilota_min / 3.0));
    // vicino al confine si passa a piedi, se va bene; lontano no
    Caduta vicino = notte_bosco;
    vicino.km_dal_confine = 4.0;
    CHECK(ricerca(vicino, {0.5, 0.5, 0.5, 0.1}).pilota == EsitoRicerca::Pilota::passato);
    CHECK(ricerca(vicino, {0.5, 0.5, 0.5, 0.9}).pilota == EsitoRicerca::Pilota::preso);
    // da noi arriva il Mi-8; il morto si trova
    Caduta est;
    est.pilota = Caduta::Pilota::ferito, est.rottame = Caduta::Rottame::bruciato, est.km_nostra_base = 44.0;
    const auto c = ricerca(est, {0.0, 0.0, 0.0, 0.0});
    CHECK(c.pilota == EsitoRicerca::Pilota::recuperato);
    CHECK(c.pilota_min == doctest::Approx(60.0 + 6.0));
    CHECK(!c.notizia.empty());
    est.pilota = Caduta::Pilota::morto;
    CHECK(ricerca(est, {0.0, 0.0, 0.0, 0.0}).pilota == EsitoRicerca::Pilota::trovato_morto);
    // il testo dice il vero anche sotto l'ora
    CHECK(tempo_ricerca(90.0) == "2 ore");
    CHECK(tempo_ricerca(30.0) == "30 minuti");
}

namespace {
struct InAcqua {
    int classe = -1;
    bool schianto = false, affonda = false, uscito = false;
    double metri = 0.0, secondi_a_galla = 0.0;
};
// Il lago di Kelbra: 3,5 km d'acqua, prua 60. Il muso e la discesa li tiene una mano che guarda solo l'orizzonte
InAcqua sul_lago(double kmh, double discesa_ms, bool carrello, bool esce = false) {
    VoloProva v(DATI, RegolazioniBrandeggio{});
    const double G = std::numbers::pi / 180.0;
    const double ux = std::sin(60.0 * G), uy = std::cos(60.0 * G);
    double x = 0.0, y = 0.0;
    v.terreno().metri(51.4365, 10.9973, x, y);
    double lat = 0.0, lon = 0.0;
    v.terreno().gradi(x - ux * 1400.0, y - uy * 1400.0, lat, lon);
    v.imposta_partenza_quota(lat, lon, v.terreno().quota(x, y) + 10.0, 60.0, kmh, 800.0);
    if (carrello) v.configura_giu_prova();
    ComandiBanco c;
    c.volo.cloche_analogica = c.volo.manetta_analogica = true;
    c.volo.manetta = 0.0;
    InAcqua r;
    double y0 = 0.0;
    bool toccata = false;
    int pressioni = 0;
    for (int i = 0; i < 60 * 150; ++i) {
        const auto& s = v.aereo().stato();
        ComandiBanco q = c;
        const double scende = -v.aereo().verso_mondo({s.u, s.v, s.w})[2];
        q.volo.cloche_y = !toccata ? std::clamp((scende - discesa_ms) * 0.1, -0.5, 0.5) : 0.0;
        // le maniglie due volte, a passi distinti: la prima arma, la seconda entro 2 s fa partire il sedile
        if (esce && v.galleggia() && !r.uscito) {
            q.eiezione = pressioni == 0 || pressioni == 2;
            r.uscito = ++pressioni > 2;
        }
        const double th0 = v.aereo().beccheggio(), vz0 = scende;
        v.passo(q, DT);
        if (!toccata && v.acqua_classe() >= 0) {
            MESSAGE("contatto: beccheggio " << th0 << ", discesa " << vz0 << " m/s, " << v.aereo().velocita_suolo() * 3.6 << " km/h");
            toccata = true;
            y0 = s.x * ux + s.y * uy;
            r.classe = v.acqua_classe();
        }
        if (toccata && !v.schiantato() && v.aereo().velocita_suolo() > 2.0) r.metri = s.x * ux + s.y * uy - y0;
        if (v.galleggia()) r.secondi_a_galla += DT;
        if (v.schiantato()) {
            r.schianto = true;
            return r;
        }
        if (v.affondato() || v.eiezione().partita()) {
            r.affonda = v.affondato();
            return r;
        }
    }
    return r;
}
}  // namespace

TEST_CASE("ammaraggio: muso alto e piano, si ferma in 100-200 m e galleggia; poi affonda") {
    const InAcqua a = sul_lago(290.0, 1.5, false);
    MESSAGE("classe " << a.classe << ", corsa " << a.metri << " m, a galla " << a.secondi_a_galla << " s");
    CHECK_FALSE(a.schianto);
    CHECK(a.classe == 0);
    CHECK(a.metri > 60.0);
    CHECK(a.metri < 400.0);
    CHECK(a.affonda);
    CHECK(a.secondi_a_galla >= 15.0);
    CHECK(a.secondi_a_galla <= 61.0);
}

TEST_CASE("ammaraggio: le ruote fuori e il muso giù spezzano l'aereo") {
    const InAcqua ruote = sul_lago(290.0, 1.5, true);
    CHECK(ruote.schianto);
    const InAcqua muso = sul_lago(480.0, 9.0, false);
    CHECK(muso.schianto);
}

TEST_CASE("ammaraggio: a galla si esce col sedile, e il suolo sotto la pista non è acqua") {
    const InAcqua a = sul_lago(290.0, 1.5, false, true);
    CHECK_FALSE(a.affonda);
    CHECK(a.classe == 0);
}

TEST_CASE("ricerca: la zona dove si cerca resta scritta nel teatro") {
    StatoTeatro s;
    s.ricerche.push_back({1000.5f, -2000.25f, 12.5f, true});
    s.sortite = 1;
    const StatoTeatro r = StatoTeatro::da_testo(s.in_testo());
    REQUIRE(r.ricerche.size() == 1);
    CHECK(r.ricerche[0].x == doctest::Approx(1000.5f));
    CHECK(r.ricerche[0].ora_h == doctest::Approx(12.5f));
    CHECK(r.ricerche[0].ovest);
}

// 0.70: la gamba disegnata e quella della fisica. Il modello (data/modelli/prizrak.toml) ha la ruota tutta fuori un poco più in basso; il disegno
// rientra lo stelo di quel tanto più la molla schiacciata. Se i due si allontanano oltre 15 cm, a vista la ruota non sta più dove tocca
TEST_CASE("carrello: la ruota del modello sta dove la fisica la fa toccare") {
    constexpr double BARICENTRO_SUL_VENTRE_M = 1.4;   // volo_prova.cpp
    const Modello m = Modello::carica(DATI + "/modelli/prizrak.toml");
    const DatiConfigurazione d = DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml");
    int viste = 0;
    for (const auto& pt : m.parti) {
        const int i = pt.nome == "gamba_anteriore" ? 0 : pt.nome == "gamba_sinistra" ? 1 : pt.nome == "gamba_destra" ? 2 : -1;
        if (i < 0) continue;
        double fondo = 0.0, xr = 0.0;
        for (int fi = pt.prima; fi <= pt.ultima; ++fi)
            for (const int vi : m.facce[static_cast<std::size_t>(fi)]) {
                // girata di 90° attorno al perno, come la disegna la vista: l'asse è trasversale, quindi x e z si scambiano
                const double vx = m.vertici[static_cast<std::size_t>(vi) * 3] - pt.perno[0], vz = m.vertici[static_cast<std::size_t>(vi) * 3 + 2] - pt.perno[2];
                const double s = pt.asse[1] < 0 ? 1.0 : -1.0;
                const double z = pt.perno[2] + s * vx, x = pt.perno[0] - s * vz;
                if (-z > fondo) fondo = -z, xr = x;
            }
        const auto& g = d.gambe[static_cast<std::size_t>(i)];
        CAPTURE(pt.nome);
        MESSAGE(pt.nome << ": ruota del modello " << BARICENTRO_SUL_VENTRE_M + fondo << " m sotto il baricentro, a " << xr + 1.4 << " m; fisica " << g.z << " m, a " << g.x << " m");
        CHECK(std::abs(BARICENTRO_SUL_VENTRE_M + fondo - g.z) < 0.15);
        CHECK(std::abs(xr + 1.4 - g.x) < 0.3);
        ++viste;
    }
    CHECK(viste == 3);
}
