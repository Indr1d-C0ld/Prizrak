#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>

#include "doctest.h"
#include "grafica/tela.hpp"
#include "nucleo/armi.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// L'HUD (nodo 12): il modo, l'obiettivo designato, i dati per lo sgancio. Solo lettura: l'impronta non deve accorgersene.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;
constexpr double BAIE_ANTICIPO_S = 3.0;

// in quota col SAU, la prua verso est, con la torretta fuori
struct Volo {
    VoloProva v{DATI};
    explicit Volo(double sul_terreno = 2000.0, bool fuori = true) {
        v.imposta_partenza(50.180508, 10.022447, sul_terreno, 90.0);
        ComandiBanco q;
        q.volo.quota = true;
        q.torretta = fuori;
        v.passo(q, DT);
        for (int i = 0; i < 300 && fuori && !v.torretta_fuori(); ++i) v.passo({}, DT);
        for (int i = 0; i < 12; ++i) v.passo({}, DT);   // l'indice di sgancio si calcola dieci volte al secondo
        REQUIRE(v.torretta_fuori() == fuori);
    }
};

// il bersaglio sul terreno, davanti all'aereo sulla sua rotta di `avanti` metri e a destra di `destra`
void designa(VoloProva& v, double avanti, double destra) {
    const auto& s = v.aereo().stato();
    const auto m = v.aereo().verso_mondo({s.u, s.v, s.w});
    const double vh = std::hypot(m[0], m[1]);
    const double x = s.x + m[0] / vh * avanti + m[1] / vh * destra, y = s.y + m[1] / vh * avanti - m[0] / vh * destra;
    v.punta_torretta_su(x, y, v.terreno().quota(x, y));
}

// il bersaglio a `lungo` metri oltre l'impatto previsto, lungo la rotta, e a `destra` di lato: quello che ne dice l'HUD
VoloProva::SituazioneAttacco punta_da_impatto(VoloProva& v, double lungo, double destra) {
    const auto i = v.impatto_previsto();
    REQUIRE(i.has_value());
    const auto& s = v.aereo().stato();
    const auto m = v.aereo().verso_mondo({s.u, s.v, s.w});
    const double vh = std::hypot(m[0], m[1]);
    const double ex = m[0] / vh, ey = m[1] / vh;   // lungo la rotta; a destra della rotta è (ey, −ex)
    const double x = (*i)[0] + ex * lungo + ey * destra, y = (*i)[1] + ey * lungo - ex * destra;
    v.punta_torretta_su(x, y, v.terreno().quota(x, y));
    return v.situazione_attacco();
}

// il laser acceso fino a che non si spegne da solo: 40 s
void surriscalda(VoloProva& v) {
    ComandiBanco c;
    c.laser = true;
    v.passo(c, DT);
    for (int i = 0; i < 41 * 60 && !v.laser_in_raffreddamento(); ++i) v.passo({}, DT);
}

// Uno sgancio vero contro un punto lontano dalla difesa: si parte a `quota` metri sopra il punto, a quota impostata col SAU e con la prua a est, con la
// torretta fuori e stabilizzata sul punto; baie 3 s prima, laser appena prima dello sgancio, baie richiuse 1 s dopo. Si sgancia quando lo scarto lungo la
// rotta arriva a `scarto`, a `lato` metri dalla rotta (positivo, la bomba senza guida cadrebbe a destra). Col laser in raffreddamento, niente laser
constexpr double PUNTO_X = -35000.0, PUNTO_Y = 22000.0;
struct SganciVero {
    VoloProva::SituazioneAttacco::Sgancio hud;   // che cosa diceva l'HUD al momento dello sgancio
    double caduta_s, dal_punto;
};
// si parte `prima_m` metri a ovest del punto: torretta fuori, stabilizzata sul punto
void parti_verso_punto(VoloProva& v, double quota, double lato, double prima_m) {
    const Terreno& t = v.terreno();
    double x0, y0, x1, y1;   // dal piano al geografico: la scala di Terreno::metri
    t.metri(t.lat_c(), t.lon_c(), x0, y0);
    t.metri(t.lat_c() + 1.0, t.lon_c() + 1.0, x1, y1);
    const double x = PUNTO_X - prima_m, y = PUNTO_Y - lato;   // verso est la destra è a sud
    const double zp = t.quota(PUNTO_X, PUNTO_Y), sul = zp + quota - t.quota(x, y);
    REQUIRE(sul > 200.0);
    v.imposta_partenza(t.lat_c() + (y - y0) / (y1 - y0), t.lon_c() + (x - x0) / (x1 - x0), sul, 90.0);
    ComandiBanco c;
    c.volo.quota = true;
    c.torretta = true;
    v.passo(c, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
    REQUIRE(v.torretta_fuori());
    v.punta_torretta_su(PUNTO_X, PUNTO_Y, zp);
}

SganciVero sgancia(double quota, double scarto, double lato, bool raffreddamento = false) {
    VoloProva v(DATI);
    parti_verso_punto(v, quota, lato, raffreddamento ? 22000.0 : 14000.0);
    if (raffreddamento) surriscalda(v);
    REQUIRE(v.laser_in_raffreddamento() == raffreddamento);
    SganciVero e{};
    ComandiBanco c;
    bool baie = false;
    for (int i = 0; i < 120 * 60 && v.kab_rimaste() == 2; ++i) {
        c = {};
        const auto sc = v.scarto_sgancio();
        const double vh = std::hypot(v.aereo().stato().u, v.aereo().stato().w);
        if (sc && !baie && *sc + BAIE_ANTICIPO_S * vh >= scarto) c.baie = baie = true;
        if (sc && v.baie_aperte() && *sc >= scarto) {
            e.hud = v.situazione_attacco().sgancio;
            e.caduta_s = v.caduta_prevista();
            c.laser = !raffreddamento;
            c.sgancio = true;
        }
        v.passo(c, DT);
    }
    REQUIRE(v.kab_rimaste() == 1);
    for (int i = 0; i < 90 * 60 && v.impatti().empty(); ++i) {
        c = {};
        c.baie = i == 60;
        v.passo(c, DT);
    }
    REQUIRE(v.impatti().size() == 1);
    e.dal_punto = std::hypot(v.impatti()[0][0] - PUNTO_X, v.impatti()[0][1] - PUNTO_Y);
    return e;
}

// lo stesso sgancio a una velocità tenuta con la manetta, da 2000 m sopra il punto. Restituisce anche la velocità al suolo allo sgancio
struct SganciLento : SganciVero {
    double v_suolo;
};
SganciLento sgancia_lento(double velocita, double scarto) {
    VoloProva v(DATI);
    const double zp = v.terreno().quota(PUNTO_X, PUNTO_Y);
    v.aereo_prova().inizia(PUNTO_X - 14000.0, PUNTO_Y, zp + 2000.0, 90.0, velocita, 4650.0);
    const double manetta = v.aereo().manetta_equilibrio();
    auto base = [&] {
        ComandiBanco b;
        b.volo.manetta_analogica = true;
        b.volo.manetta = manetta;
        return b;
    };
    ComandiBanco c = base();
    c.volo.quota = true;
    c.torretta = true;
    v.passo(c, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo(base(), DT);
    REQUIRE(v.torretta_fuori());
    v.punta_torretta_su(PUNTO_X, PUNTO_Y, zp);
    SganciLento e{};
    bool baie = false;
    for (int i = 0; i < 120 * 60 && v.kab_rimaste() == 2; ++i) {
        c = base();
        const auto sc = v.scarto_sgancio();
        const auto& s = v.aereo().stato();
        const auto m = v.aereo().verso_mondo({s.u, s.v, s.w});
        const double vh = std::hypot(m[0], m[1]);
        if (sc && !baie && *sc + BAIE_ANTICIPO_S * vh >= scarto) c.baie = baie = true;
        if (sc && v.baie_aperte() && *sc >= scarto) {
            e.hud = v.situazione_attacco().sgancio;
            e.v_suolo = vh;
            c.laser = c.sgancio = true;
        }
        v.passo(c, DT);
    }
    REQUIRE(v.kab_rimaste() == 1);
    for (int i = 0; i < 90 * 60 && v.impatti().empty(); ++i) {
        c = base();
        c.baie = i == 60;
        v.passo(c, DT);
    }
    REQUIRE(v.impatti().size() == 1);
    e.dal_punto = std::hypot(v.impatti()[0][0] - PUNTO_X, v.impatti()[0][1] - PUNTO_Y);
    return e;
}

int pixel_hud(const Tela& t, const Rettangolo& r) {
    int n = 0;
    for (int y = r.y; y < r.y + r.h; ++y)
        for (int x = r.x; x < r.x + r.w; ++x) n += t.at(x, y) == blocco::HUD + 6;
    return n;
}
}  // namespace

TEST_CASE("HUD: il modo è ATT con la torretta fuori e sana, altrimenti NAV") {
    Volo dentro(2000.0, false);
    CHECK_FALSE(dentro.v.situazione_attacco().attacco);
    CHECK_FALSE(dentro.v.situazione_attacco().obiettivo);
    Volo f;
    CHECK(f.v.situazione_attacco().attacco);
    designa(f.v, 8000.0, 0.0);
    CHECK(f.v.situazione_attacco().obiettivo);
    f.v.sistemi_prova().colpisci(SistemiAereo::Sistema::torretta, f.v.aereo_prova());
    CHECK_FALSE(f.v.situazione_attacco().attacco);
    CHECK_FALSE(f.v.situazione_attacco().obiettivo);
}

TEST_CASE("HUD: distanza, rilevamento e sorvolo dell'obiettivo sono quelli del conto") {
    Volo f;
    VoloProva& v = f.v;
    designa(v, 9000.0, 0.0);
    const auto o = v.situazione_attacco();
    const auto& s = v.aereo().stato();
    const auto& p = *v.punto_stabilizzato();
    CHECK(o.distanza_m == doctest::Approx(std::sqrt((p[0] - s.x) * (p[0] - s.x) + (p[1] - s.y) * (p[1] - s.y) + (p[2] - s.z) * (p[2] - s.z))));
    const auto m = v.aereo().verso_mondo({s.u, s.v, s.w});
    const double vh = std::hypot(m[0], m[1]);
    CHECK(o.rilevamento_deg == doctest::Approx(std::fmod(std::atan2(m[0], m[1]) / G + 360.0, 360.0)).epsilon(1e-6));
    CHECK(o.sorvolo_s == doctest::Approx(9000.0 / vh).epsilon(1e-6));
    // volando via non c'è un tempo al sorvolo
    designa(v, -9000.0, 0.0);
    CHECK(v.situazione_attacco().sorvolo_s < 0.0);
}

TEST_CASE("HUD: il conto alla rovescia dello sgancio arriva davvero alla finestra") {
    using Sgancio = VoloProva::SituazioneAttacco::Sgancio;
    Volo f;
    VoloProva& v = f.v;
    designa(v, 14000.0, 0.0);
    const auto o = v.situazione_attacco();
    REQUIRE(o.sgancio == Sgancio::attendi);
    const double previsto = o.tra_s, inizio = v.tempo(), v0 = std::hypot(v.aereo().stato().u, v.aereo().stato().w);
    REQUIRE(previsto > 20.0);
    double a_cinque = -1.0, t_cinque = 0.0;   // cinque secondi prima, cosa diceva
    while (v.situazione_attacco().sgancio == Sgancio::attendi && v.tempo() - inizio < 2.0 * previsto) {
        const double tra = v.situazione_attacco().tra_s;
        if (a_cinque < 0.0 && tra <= 5.0) {
            a_cinque = tra;
            t_cinque = v.tempo();
        }
        v.passo({}, DT);
    }
    CHECK(v.situazione_attacco().sgancio == Sgancio::pronto);
    const double passati = v.tempo() - inizio;
    MESSAGE("previsti ", previsto, " s, passati ", passati, " s; velocità da ", v0, " a ", std::hypot(v.aereo().stato().u, v.aereo().stato().w), " m/s");
    // il conto vale «a questa velocità»: con la manetta di partenza l'aereo rallenta e la stima è un po' ottimista, poi si corregge
    CHECK(passati == doctest::Approx(previsto).epsilon(0.10));
    REQUIRE(a_cinque > 0.0);
    CHECK(std::abs(v.tempo() - t_cinque - a_cinque) < 1.0);   // il conto viene dalla tabella, il consenso dalla simulazione: possono differire di un secondo
}

TEST_CASE("HUD: SGANCIO non si accende se la bomba cade di lato, anche se la distanza lungo la rotta è giusta") {
    using Sgancio = VoloProva::SituazioneAttacco::Sgancio;
    Volo f;
    VoloProva& v = f.v;
    // a baie aperte, così lo sgancio parte adesso: a baie chiuse il cerchio sarebbe 2,5 s più avanti
    ComandiBanco baie;
    baie.baie = true;
    v.passo(baie, DT);
    for (int i = 0; i < 160 && !v.baie_aperte(); ++i) v.passo({}, DT);
    REQUIRE(v.baie_aperte());
    REQUIRE(v.impatto_previsto().has_value());
    // da 2000 m la caduta è di circa 20 s: circa −2900 e +1000 lungo la rotta, 1400 di lato, con la finestra che di lato si restringe
    REQUIRE(v.caduta_prevista() == doctest::Approx(20.0).epsilon(0.1));
    auto punta = [&](double lungo, double destra) { return punta_da_impatto(v, lungo, destra); };
    auto o = punta(0.0, 0.0);
    CHECK(o.sgancio == Sgancio::pronto);
    CHECK(std::abs(o.scarto_m) < 1.0);
    CHECK(std::abs(o.laterale_m) < 1.0);
    // il bersaglio più avanti dell'impatto: l'impatto ci arriverà
    CHECK(punta(2500.0, 0.0).sgancio == Sgancio::pronto);
    CHECK(punta(3500.0, 0.0).sgancio == Sgancio::attendi);
    // il bersaglio già indietro rispetto all'impatto
    CHECK(punta(-800.0, 0.0).sgancio == Sgancio::pronto);
    CHECK(punta(-1200.0, 0.0).sgancio == Sgancio::oltre);
    // di lato: 1200 si può, ma con 1200 di lato anche 800 di troppo lungo la rotta sono oltre
    CHECK(punta(0.0, 1200.0).sgancio == Sgancio::pronto);
    CHECK(punta(-800.0, 1200.0).sgancio == Sgancio::oltre);
    // il bersaglio a destra dell'impatto: la bomba cade a sinistra, laterale negativo, si vira a destra
    o = punta(0.0, 1600.0);
    CHECK(o.laterale_m == doctest::Approx(-1600.0).epsilon(0.01));
    CHECK(std::abs(*v.scarto_sgancio()) < 1.0);
    CHECK(o.sgancio == Sgancio::vira_destra);
    o = punta(0.0, -1600.0);
    CHECK(o.laterale_m == doctest::Approx(1600.0).epsilon(0.01));
    CHECK(o.sgancio == Sgancio::vira_sinistra);
    // troppo di lato e già passato: non c'è da virare
    CHECK(punta(-1200.0, 1600.0).sgancio == Sgancio::oltre);
}

TEST_CASE("HUD: dentro la finestra il consenso è vero, sganci veri che cadono entro 5 m") {
    using Sgancio = VoloProva::SituazioneAttacco::Sgancio;
    struct Caso {
        double quota, scarto, lato;
    };
    for (const Caso& k : {Caso{1000.0, -1500.0, 250.0}, Caso{1000.0, 0.0, 0.0}, Caso{2000.0, -2500.0, 500.0}, Caso{3000.0, 0.0, 1500.0}, Caso{4000.0, -2000.0, 1000.0}}) {
        CAPTURE(k.quota);
        CAPTURE(k.scarto);
        CAPTURE(k.lato);
        const SganciVero e = sgancia(k.quota, k.scarto, k.lato);
        MESSAGE("da ", k.quota, " m, scarto ", k.scarto, ", lato ", k.lato, ": caduta prevista ", e.caduta_s, " s, a ", e.dal_punto, " m dal punto");
        CHECK(e.hud == Sgancio::pronto);
        CHECK(e.dal_punto < 5.0);
    }
}

TEST_CASE("HUD: fuori dalla finestra non c'è consenso, e la bomba cade lontano: non plana gratis") {
    using Sgancio = VoloProva::SituazioneAttacco::Sgancio;
    struct Caso {
        double quota, scarto;
        Sgancio hud;
    };
    for (const Caso& k : {Caso{2000.0, -5000.0, Sgancio::attendi}, Caso{2000.0, 1500.0, Sgancio::oltre}, Caso{1000.0, -5000.0, Sgancio::attendi}}) {
        CAPTURE(k.quota);
        CAPTURE(k.scarto);
        const SganciVero e = sgancia(k.quota, k.scarto, 0.0);
        MESSAGE("da ", k.quota, " m, scarto ", k.scarto, ": a ", e.dal_punto, " m dal punto");
        CHECK(e.hud == k.hud);
        CHECK(e.dal_punto > 1000.0);
    }
    // troppo di lato per la caduta da 1000 m
    const SganciVero lato = sgancia(1000.0, 0.0, 1500.0);
    MESSAGE("da 1000 m, 1500 di lato: a ", lato.dal_punto, " m dal punto");
    CHECK(lato.hud != Sgancio::pronto);
    CHECK(lato.dal_punto > 500.0);
}

TEST_CASE("HUD: in volo livellato a 600 m la torretta non regge il sorvolo, e la bomba manca") {
    using Sgancio = VoloProva::SituazioneAttacco::Sgancio;
    const SganciVero e = sgancia(600.0, 0.0, 0.0);
    MESSAGE("da 600 m: a ", e.dal_punto, " m dal punto");
    CHECK(e.hud == Sgancio::torretta);
    CHECK(e.dal_punto > 30.0);
}

TEST_CASE("HUD: col laser in raffreddamento vale solo la caduta libera, ±50 m") {
    using Sgancio = VoloProva::SituazioneAttacco::Sgancio;
    VoloProva v(DATI);
    parti_verso_punto(v, 2000.0, 0.0, 22000.0);   // lontano dalla difesa: 40 s di laser verso la batteria finiscono sotto i suoi missili
    surriscalda(v);
    REQUIRE(v.laser_in_raffreddamento());
    auto punta = [&](double lungo, double destra) { return punta_da_impatto(v, lungo, destra).sgancio; };
    CHECK(punta(0.0, 0.0) == Sgancio::pronto);
    CHECK(punta(40.0, 0.0) == Sgancio::pronto);
    CHECK(punta(-40.0, 0.0) == Sgancio::pronto);
    CHECK(punta(0.0, 40.0) == Sgancio::pronto);
    CHECK(punta(80.0, 0.0) == Sgancio::attendi);
    CHECK(punta(-80.0, 0.0) == Sgancio::oltre);
    CHECK(punta(0.0, 80.0) == Sgancio::vira_destra);
    CHECK(punta(0.0, -80.0) == Sgancio::vira_sinistra);
    // i valori che col laser andrebbero bene, senza no
    CHECK(punta(2500.0, 0.0) == Sgancio::attendi);
    CHECK(punta(0.0, 1200.0) == Sgancio::vira_destra);
    // e la bomba davvero: senza macchia cade dove diceva il cerchio
    const SganciVero e = sgancia(2000.0, 0.0, 0.0, true);
    MESSAGE("in raffreddamento, da 2000 m: a ", e.dal_punto, " m dal punto");
    CHECK(e.hud == Sgancio::pronto);
    CHECK(e.dal_punto < 50.0);
    // il consenso va via se lo sgancio è fuori dai ±50 m, anche se col laser sarebbe buono
    const SganciVero fuori = sgancia(2000.0, -500.0, 0.0, true);
    MESSAGE("in raffreddamento, da 2000 m, 500 corto: a ", fuori.dal_punto, " m dal punto");
    CHECK(fuori.hud == Sgancio::attendi);
    CHECK(fuori.dal_punto > 400.0);
}

TEST_CASE("HUD: col SAU sul suolo il consenso prevede il profilo del Relyef: a 600 m niente, a 1000 m è vero") {
    using Sgancio = VoloProva::SituazioneAttacco::Sgancio;
    constexpr double DT = 1.0 / 60.0;
    const double px = 35000.0, py = 25000.0;   // lontano dalla batteria
    for (const double h : {600.0, 1000.0}) {
        VoloProva v(DATI);
        const double zp = v.terreno().quota(px, py), x0 = px - 20000.0;
        double zm = 0.0;
        for (double f = 0.0; f <= 1.0; f += 0.02) zm = std::max(zm, v.terreno().quota(x0 + (px - x0) * f, py));
        v.aereo_prova().inizia(x0, py, zm + h, 90.0, 236.0, 4650.0);
        ComandiBanco m;
        m.mfd_attivo = true;
        v.passo(m, DT);
        const auto premi = [&](int k) {
            ComandiBanco c;
            c.mfd_tasto = k;
            v.passo(c, DT);
        };
        premi(4);
        ComandiBanco q;
        q.volo.quota = true;
        q.torretta = true;
        v.passo(q, DT);
        premi(4);
        premi(4);   // dura
        while (v.altezza_suolo() < h && v.altezza_suolo() < 1500.0) premi(8);
        while (v.altezza_suolo() > h) premi(9);
        for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
        v.punta_torretta_su(px, py, zp);
        REQUIRE(v.segue_suolo());
        bool consenso = false;
        for (int i = 0; i < 150 * 60 && v.kab_rimaste() == 2 && !v.schiantato(); ++i) {
            ComandiBanco c;
            const auto sc = v.scarto_sgancio();
            if (sc && *sc > 1000.0) break;
            if (!consenso && v.situazione_attacco().sgancio == Sgancio::pronto) {
                consenso = true;
                if (h > 800.0) c.laser = c.sgancio = true;   // un tocco solo: il laser è un interruttore
            }
            v.passo(c, DT);
        }
        CHECK(consenso == (h > 800.0));
        if (h > 800.0) {
            for (int i = 0; i < 90 * 60 && v.impatti().empty() && !v.schiantato(); ++i) v.passo({}, DT);
            REQUIRE(!v.impatti().empty());
            CHECK(std::hypot(v.impatti()[0][0] - px, v.impatti()[0][1] - py) < 5.0);
        }
    }
}

TEST_CASE("HUD: più piano la finestra si stringe, e il consenso resta vero") {
    using Sgancio = VoloProva::SituazioneAttacco::Sgancio;
    const DatiArma kab = DatiArma::carica(DATI + "/armi/kab500l.toml");
    const auto piena = kab.finestra.limiti(20.0, 222.0), meta = kab.finestra.limiti(20.0, 111.0), veloce = kab.finestra.limiti(20.0, 320.0);
    CHECK(piena.corto == doctest::Approx(-2750.0));
    CHECK(meta.corto == doctest::Approx(-2750.0 / 8.0));
    CHECK(meta.lungo == doctest::Approx(1000.0 / 4.0));
    CHECK(meta.laterale == doctest::Approx(1400.0 / 2.0));
    CHECK(veloce.corto == doctest::Approx(piena.corto));   // più veloce non si allarga: la misura non lo dice per tutti i casi
    // a circa 650 km/h al suolo: dentro cade sul punto; 2500 m prima, buoni alla velocità della misura, qui no, e la bomba davvero non ci arriva
    const SganciLento dentro = sgancia_lento(205.0, -500.0), corto = sgancia_lento(205.0, -2500.0);
    MESSAGE("a ", dentro.v_suolo * 3.6, " km/h al suolo: dentro a ", dentro.dal_punto, " m, 2500 m prima a ", corto.dal_punto, " m");
    CHECK(dentro.v_suolo < 200.0);
    CHECK(dentro.hud == Sgancio::pronto);
    CHECK(dentro.dal_punto < 5.0);
    CHECK(corto.hud == Sgancio::attendi);
    CHECK(corto.dal_punto > 100.0);
}

// La misura della finestra di kab500l.toml (nodi 15 e 73): sganci veri in volo diritto a 800 km/h, contro il punto lontano dalla difesa, per una quota
// sopra il punto, 11 scarti di lato (ogni 200 m) e 45 lungo la rotta (ogni 125 m, da −4500 a +1000), col laser dallo sgancio o solo a T−12. Si accende con
// PRIZRAK_MISURA_FINESTRA=quota,modo[,072[,da,a]] (modo 0: laser dallo sgancio; 1: a T−12; 072: con la balistica della 0.72, 73 con quella
// di adesso; da, a: le righe di lato, da 0 a 10) e scrive le righe «quota lato scarto caduta distanza» sull'uscita. Una sola misura per
// processo: per le sei quote e i due modi si lanciano dodici processi, o più dividendo le righe
TEST_CASE("HUD: misura della finestra della KAB-500L (solo a richiesta)") {
    const char* chiesta = std::getenv("PRIZRAK_MISURA_FINESTRA");
    if (!chiesta) return;
    double quota = 0.0;
    int modo = 0, vecchia = 0, da = 0, a = 10;
    REQUIRE(std::sscanf(chiesta, "%lf,%d,%d,%d,%d", &quota, &modo, &vecchia, &da, &a) >= 2);
    for (int l = da; l <= a; ++l)
        for (int k = 0; k < 45; ++k) {
            const double lato = 200.0 * l, scarto = -4500.0 + 125.0 * k;
            VoloProva v(DATI);
            if (vecchia == 72) {
                RegoleVolo r;
                r.balistica_073 = false;
                v.imposta_regole(r);
            }
            // si parte quanto basta: la caduta in volo diritto a 222 m/s, lo scarto, l'uscita della torretta e le baie
            parti_verso_punto(v, quota, lato, 222.0 * 1.03 * std::sqrt(2.0 * quota / 9.81) - scarto + 2500.0);
            ComandiBanco c;
            bool baie = false;
            double caduta = 0.0;
            for (int i = 0; i < 120 * 60 && v.kab_rimaste() == 2; ++i) {
                c = {};
                const auto sc = v.scarto_sgancio();
                const double vh = std::hypot(v.aereo().stato().u, v.aereo().stato().w);
                if (sc && !baie && *sc + BAIE_ANTICIPO_S * vh >= scarto) c.baie = baie = true;
                if (sc && v.baie_aperte() && *sc >= scarto) {
                    caduta = v.caduta_prevista();
                    c.laser = modo == 0;
                    c.sgancio = true;
                }
                v.passo(c, DT);
            }
            if (v.kab_rimaste() != 1) {
                std::printf("%g %g %g nessuno -1\n", quota, lato, scarto);
                continue;
            }
            for (int i = 0; i < 90 * 60 && v.impatti().empty() && !v.bombe().empty(); ++i) {
                c = {};
                c.baie = i == 60;
                if (modo == 1 && !v.laser_acceso() && v.tempo_impatto() && *v.tempo_impatto() <= 12.0) c.laser = true;
                v.passo(c, DT);
            }
            const double d = v.impatti().empty() ? -1.0 : std::hypot(v.impatti()[0][0] - PUNTO_X, v.impatti()[0][1] - PUNTO_Y);
            std::printf("%g %g %g %.3f %.3f\n", quota, lato, scarto, caduta, d);
            std::fflush(stdout);
        }
}

TEST_CASE("HUD: fuori dalle quote della KAB non si dà un conto alla rovescia") {
    using Sgancio = VoloProva::SituazioneAttacco::Sgancio;
    Volo basso(150.0);
    designa(basso.v, 5000.0, 0.0);
    CHECK(basso.v.situazione_attacco().sgancio == Sgancio::quota_bassa);
    Volo alto(6000.0);
    designa(alto.v, 30000.0, 0.0);
    CHECK(alto.v.situazione_attacco().sgancio == Sgancio::quota_alta);
}

TEST_CASE("HUD: il quadrato dell'obiettivo nel campo, la freccia fuori, niente con la torretta dentro") {
    Volo f(1000.0);
    VoloProva& v = f.v;
    const Rettangolo r = v.cockpit().zona("frontale", "hud");
    REQUIRE(r.w > 0);
    designa(v, 40000.0, 0.0);           // lontano: pochi gradi sotto l'orizzonte, dentro il campo dell'HUD
    Tela vicino_orizzonte;
    v.disegna(vicino_orizzonte, 0.0, {});
    // sulla proiezione del punto c'è il quadrato: i suoi quattro lati accesi. Il punto è 1000 m più in basso a 40 km: 1,4° sotto la rotta
    int quadrati = 0;
    for (int y = r.y + 6; y < r.y + r.h - 6; ++y)
        for (int x = r.x + 6; x < r.x + r.w - 6; ++x) {
            bool pieno = true;
            for (int k = -5; k <= 5 && pieno; ++k)
                pieno = vicino_orizzonte.at(x + k, y - 5) == blocco::HUD + 6 && vicino_orizzonte.at(x + k, y + 5) == blocco::HUD + 6 &&
                        vicino_orizzonte.at(x - 5, y + k) == blocco::HUD + 6 && vicino_orizzonte.at(x + 5, y + k) == blocco::HUD + 6;
            quadrati += pieno;
        }
    CHECK(quadrati == 1);
    // molto sotto il muso il quadrato esce dal campo e compare la freccia, dalla parte giusta: sotto il centro dell'HUD
    designa(v, 1500.0, 0.0);
    Tela freccia;
    v.disegna(freccia, 0.0, {});
    int sotto = 0, sopra = 0;
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    for (int y = cy + 26; y <= cy + 46; ++y) sotto += freccia.at(cx, y) == blocco::HUD + 6;
    for (int y = cy - 46; y <= cy - 26; ++y) sopra += freccia.at(cx, y) == blocco::HUD + 6;
    CHECK(sotto >= 18);
    CHECK(sopra < 6);
}

TEST_CASE("HUD: con la torretta dentro l'indice di sgancio è spento, e torna con le baie aperte") {
    Volo f(2000.0, false);
    VoloProva& v = f.v;
    REQUIRE(v.impatto_previsto().has_value());
    const Rettangolo r = v.cockpit().zona("frontale", "hud");
    Tela chiuse;
    v.disegna(chiuse, 0.0, {});
    ComandiBanco b;
    b.baie = true;
    v.passo(b, DT);
    for (int i = 0; i < 180; ++i) v.passo({}, DT);
    CHECK(v.baie_aperte());
    Tela aperte;
    v.disegna(aperte, 0.0, {});
    CHECK(pixel_hud(aperte, r) > pixel_hud(chiuse, r));   // «BAIE APERTE» e «CADUTA»
}

TEST_CASE("HUD: disegnarlo non cambia il volo") {
    auto corri = [](bool disegna) {
        Volo f;
        VoloProva& v = f.v;
        designa(v, 8000.0, 500.0);
        Tela t;
        for (int i = 0; i < 300; ++i) {
            v.passo({}, DT);
            if (disegna && i % 30 == 0) v.disegna(t, 0.0, {});
        }
        return v.impronta();
    };
    CHECK(corri(true) == corri(false));
}

TEST_CASE("torretta: col punto fuori dal brandeggio si ferma al limite, non percorre tutta la corsa, e lo riprende quando rientra") {
    VoloProva v(DATI);
    const double zp = v.terreno().quota(PUNTO_X, PUNTO_Y);
    v.aereo_prova().inizia(PUNTO_X - 6000.0, PUNTO_Y, zp + 2000.0, 90.0, 236.0, 4650.0);
    ComandiBanco c;
    c.volo.quota = true;
    c.torretta = true;
    v.passo(c, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
    REQUIRE(v.torretta_fuori());
    v.punta_torretta_su(PUNTO_X, PUNTO_Y, zp);
    for (int i = 0; i < 60; ++i) v.passo({}, DT);
    v.comando_circuito();
    // bassi in circuitazione il punto finisce sopra il piano della pancia, dove la torretta ventrale non arriva: finché è fuori, l'elevazione non si muove.
    // Prima andava da −160° a 0° a 15°/s
    double mosso_fuori = 0.0, el_prima = v.torretta().el_obiettivo();
    int fuori = 0;
    for (int i = 0; i < 120 * 60; ++i) {
        v.passo({}, DT);
        const auto& s = v.aereo().stato();
        const auto& p = *v.punto_stabilizzato();
        const double dx = p[0] - s.x, dy = p[1] - s.y, dz = p[2] - (s.z - 2.0), n = std::sqrt(dx * dx + dy * dy + dz * dz);
        const auto b = v.aereo().verso_corpo({dx / n, dy / n, dz / n});
        const double voluta = -std::atan2(b[2], b[0]) / G;
        const double el = v.torretta().el_obiettivo();
        const LimitiTorretta& l = v.torretta().limiti();
        if (voluta < l.el_min || voluta > l.el_max) {
            ++fuori;
            mosso_fuori = std::max(mosso_fuori, std::abs(el - el_prima));
        }
        el_prima = el;
    }
    CHECK(fuori > 30 * 60);
    CHECK(mosso_fuori < 1e-9);
    // tornati dritti verso il punto, la torretta lo riprende: la linea di mira cade sul punto
    v.comando_circuito();
    VoloProva w(DATI);
    w.aereo_prova().inizia(PUNTO_X - 12000.0, PUNTO_Y + 1000.0, zp + 2000.0, 90.0, 236.0, 4650.0);
    ComandiBanco q;
    q.volo.quota = true;
    q.torretta = true;
    w.passo(q, DT);
    for (int i = 0; i < 300 && !w.torretta_fuori(); ++i) w.passo({}, DT);
    w.punta_torretta_su(PUNTO_X, PUNTO_Y, zp);
    for (int i = 0; i < 5 * 60; ++i) w.passo({}, DT);
    const auto g = w.punto_guardato();
    REQUIRE(g.has_value());
    CHECK(std::hypot((*g)[0] - PUNTO_X, (*g)[1] - PUNTO_Y) < 30.0);
}

TEST_CASE("torretta: i limiti sono quelli reali, ±35°, e in circuitazione il punto non si tiene né alto né basso") {
    CHECK(LimitiTorretta{}.az_max == 35.0);
    CHECK(LimitiTorretta{}.az_min == -35.0);
    // sul cerchio, col punto a destra: quanta parte del tempo la linea di mira cade sul punto. Il ventre guarda fuori dalla virata e il punto sta dentro: serve
    // 90° − depressione + inclinazione ≤ A, cioè almeno cot²(A/2)·v²/g di quota, con A = 35° più di 10 volte v²/g
    auto sul_punto = [](double h, double velocita, double raggio, double& limite) {
        VoloProva v(DATI);
        const double zp = v.terreno().quota(PUNTO_X, PUNTO_Y);
        v.aereo_prova().inizia(PUNTO_X, PUNTO_Y + raggio, zp + h, 90.0, velocita, 4650.0);
        const double manetta = v.aereo().manetta_equilibrio();
        auto base = [&] {
            ComandiBanco b;
            b.volo.manetta_analogica = true;
            b.volo.manetta = manetta;
            return b;
        };
        ComandiBanco c = base();
        c.volo.quota = true;
        c.torretta = true;
        v.passo(c, DT);
        for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo(base(), DT);
        REQUIRE(v.torretta_fuori());
        v.punta_torretta_su(PUNTO_X, PUNTO_Y, zp);
        v.comando_circuito();
        REQUIRE(v.aereo().modo_sau() == ModoSau::circuito);
        int tutti = 0, sopra = 0;
        double somma_v = 0.0;
        // dopo che l'aereo si è assestato: con la manetta di partenza in virata rallenta
        for (int i = 0; i < 180 * 60; ++i) {
            v.passo(base(), DT);
            if (i < 60 * 60) continue;
            const auto g = v.punto_guardato();
            ++tutti;
            sopra += g && std::hypot((*g)[0] - PUNTO_X, (*g)[1] - PUNTO_Y) < 100.0;
            somma_v += std::hypot(v.aereo().stato().u, v.aereo().stato().w);
        }
        const double vm = somma_v / tutti;
        limite = vm * vm / 9.81;
        return static_cast<double>(sopra) / tutti;
    };
    double limite = 0.0;
    const double alto = sul_punto(5000.0, 236.0, 10000.0, limite);
    MESSAGE("da 5000 m: ", alto * 100.0, "% sul punto, v²/g = ", limite, " m");
    CHECK(alto < 0.05);
    const double basso = sul_punto(1500.0, 236.0, 10000.0, limite);
    MESSAGE("da 1500 m: ", basso * 100.0, "% sul punto, v²/g = ", limite, " m");
    CHECK(basso < 0.05);
}

TEST_CASE("pagina danni: la sagoma cambia dov'è il danno, e dalla parte giusta; ELE passa all'elenco; disegnarla non tocca il volo") {
    using K = SistemiAereo::Sistema;
    Volo f(2000.0, false);
    VoloProva& v = f.v;
    v.scegli_pagina(1, VoloProva::STAT);
    const Rettangolo z = v.cockpit().zona("frontale", "mfd_d");
    auto fotografa = [&](VoloProva& w) {
        Tela t;
        w.disegna(t, 0.0, {});
        return t;
    };
    const auto impronta = v.impronta();
    const Tela sano = fotografa(v);
    CHECK(impronta == v.impronta());
    // la sagoma è simmetrica: il centro lo si trova dai pixel accesi fra le prime colonne della pagina
    int sx = LARGHEZZA_TELA, dx = -1;
    for (int y = z.y; y < z.y + z.h; ++y)
        for (int x = z.x; x < z.x + z.w / 2 - 8; ++x)
            if (sano.at(x, y) >= blocco::AMBRA + 1 && sano.at(x, y) <= blocco::AMBRA + 7) sx = std::min(sx, x), dx = std::max(dx, x);
    REQUIRE(dx > sx);
    const int centro = (sx + dx + 1) / 2;
    auto diversi = [&](const Tela& a, const Tela& b, int x0, int x1) {
        int n = 0;
        for (int y = z.y; y < z.y + z.h; ++y)
            for (int x = x0; x < x1; ++x) n += a.at(x, y) != b.at(x, y);
        return n;
    };
    // il motore 2 è a destra: cambia la metà destra della sagoma, non la sinistra. Più colpi per grippare o bruciare: basta che uno lasci il segno
    // un colpo può passare di striscio e non lasciare segno: fino al primo che lo lascia
    for (int k = 0; k < 40 && !v.sistemi().motore(1).danneggiato; ++k) v.sistemi_prova().colpisci(K::motore2, v.aereo_prova());
    const Tela colpito = fotografa(v);
    CHECK(diversi(sano, colpito, centro, dx + 1) > 0);
    CHECK(diversi(sano, colpito, sx, centro) == 0);
    // la torretta è sull'asse: cambia, e non è la stessa zona del motore
    v.sistemi_prova().colpisci(K::torretta, v.aereo_prova());
    const Tela torretta = fotografa(v);
    CHECK(diversi(colpito, torretta, sx, dx + 1) > 0);
    // ELE: l'elenco non ha la sagoma
    ComandiBanco c;
    if (v.mfd_attivo() != 1) c.mfd_attivo = true;
    v.passo(c, DT);
    ComandiBanco ele;
    ele.mfd_tasto = 6;
    v.passo(ele, DT);
    Tela lista;
    v.disegna(lista, 0.0, {});
    CHECK(diversi(torretta, lista, z.x, z.x + z.w) > 50);
    CHECK(v.strumenti().tasti_mfd[1][6].testo == "SAG");
}
