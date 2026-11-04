#include <algorithm>
#include <cmath>
#include <numbers>

#include "doctest.h"
#include "grafica/tela.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// L'HUD (nodo 12): il modo, l'obiettivo designato, i dati per lo sgancio. Solo lettura: l'impronta non deve accorgersene.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;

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
    CHECK(std::abs(v.tempo() - t_cinque - a_cinque) < 0.5);
}

TEST_CASE("HUD: SGANCIO non si accende se la bomba cade di lato, anche se la distanza lungo la rotta è giusta") {
    using Sgancio = VoloProva::SituazioneAttacco::Sgancio;
    Volo f;
    VoloProva& v = f.v;
    const auto i = v.impatto_previsto();
    REQUIRE(i.has_value());
    const auto& s = v.aereo().stato();
    const auto m = v.aereo().verso_mondo({s.u, s.v, s.w});
    const double vh = std::hypot(m[0], m[1]);
    const double ex = m[0] / vh, ey = m[1] / vh;   // lungo la rotta; a destra della rotta è (ey, −ex)
    auto punta = [&](double lungo, double destra) {
        const double x = (*i)[0] + ex * lungo + ey * destra, y = (*i)[1] + ey * lungo - ex * destra;
        v.punta_torretta_su(x, y, v.terreno().quota(x, y));
        return v.situazione_attacco();
    };
    auto o = punta(0.0, 0.0);
    CHECK(o.sgancio == Sgancio::pronto);
    CHECK(std::abs(o.scarto_m) < 1.0);
    CHECK(std::abs(o.laterale_m) < 1.0);
    // il bersaglio a destra dell'impatto: la bomba cade a sinistra, laterale negativo, si vira a destra
    o = punta(0.0, 400.0);
    CHECK(o.laterale_m == doctest::Approx(-400.0).epsilon(0.01));
    CHECK(std::abs(*v.scarto_sgancio()) < 1.0);
    CHECK(o.sgancio == Sgancio::vira_destra);
    o = punta(0.0, -400.0);
    CHECK(o.laterale_m == doctest::Approx(400.0).epsilon(0.01));
    CHECK(o.sgancio == Sgancio::vira_sinistra);
    // la finestra è un cerchio: 200 di lato e 200 lungo la rotta sono troppi, ognuno da solo no
    CHECK(punta(0.0, 200.0).sgancio == Sgancio::pronto);
    CHECK(punta(200.0, 0.0).sgancio == Sgancio::pronto);
    CHECK(punta(200.0, 200.0).sgancio == Sgancio::attendi);    // il bersaglio più avanti: l'impatto ci arriverà
    CHECK(punta(-200.0, 200.0).sgancio == Sgancio::oltre);     // il bersaglio già indietro rispetto all'impatto
    CHECK(punta(-600.0, 600.0).sgancio == Sgancio::oltre);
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
