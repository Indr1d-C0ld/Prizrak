// La carta del teatro, il limite della zona e il quadrante del punto di rotta (nodo 14)

#include <map>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>

#include "disposizioni.hpp"
#include "doctest.h"
#include "grafica/camera.hpp"
#include "grafica/palette.hpp"
#include "grafica/resa_terreno.hpp"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "vista_carta.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {

const std::string DATI = PRIZRAK_DATI;
const std::string FILE_MISSIONE = DATI + "/missioni/porta_aperta.toml";
constexpr double DT = 1.0 / 60.0;

ComandiBanco rotella(int x, int y, bool avanti) {
    ComandiBanco c;
    c.clic = {avanti ? ClicSchermo::Tipo::ingrandisci : ClicSchermo::Tipo::riduci, x, y};
    return c;
}

ComandiBanco clic(int x, int y) {
    ComandiBanco c;
    c.clic = {ClicSchermo::Tipo::sinistro, x, y};
    return c;
}

ComandiBanco trascina(int dx, int dy) {
    ComandiBanco c;
    c.carta_dx = dx;
    c.carta_dy = dy;
    return c;
}

ComandiBanco vista(const char* id) {
    ComandiBanco c;
    c.vista = id;
    return c;
}

// tutta la carta è carta: nessun pixel col colore di «qui non c'è niente»
int pixel_vuoti(const Tela& t, const Rettangolo& r, std::uint8_t vuoto) {
    int n = 0;
    for (int y = r.y; y < r.y + r.h; ++y)
        for (int x = r.x; x < r.x + r.w; ++x) n += t.at(x, y) == vuoto;
    return n;
}

}  // namespace

TEST_CASE("carta: la vista resta dentro la zona, a ogni livello e comunque la si sposti") {
    const VistaCarta tutta(-60000.0, -61200.0, 60000.0, 61200.0, {0, 0, 432, 440});
    CHECK(tutta.livello() == 0);
    CHECK(tutta.scala() == doctest::Approx(120000.0 / 432.0));
    VistaCarta v = tutta;
    for (int livello = 0; livello <= VistaCarta::LIVELLO_MAX; ++livello) {
        CAPTURE(livello);
        for (const auto& [dx, dy] : {std::pair{100000, 0}, {-100000, 0}, {0, 100000}, {0, -100000}, {100000, 100000}}) {
            v.trascina(dx, dy);
            double xa, ya, xb, yb;
            v.mondo(0.0, 0.0, xa, ya);
            v.mondo(432.0, 440.0, xb, yb);
            const double mezzo_pixel = v.scala();   // il centro sta su un multiplo del pixel
            CHECK(xa >= -60000.0 - mezzo_pixel);
            CHECK(xb <= 60000.0 + mezzo_pixel);
            CHECK(ya <= 61200.0 + mezzo_pixel);
            CHECK(yb >= -61200.0 - mezzo_pixel);
        }
        v.zoom(1, 216, 220);
    }
    CHECK(v.livello() == VistaCarta::LIVELLO_MAX);
    v.zoom(1, 216, 220);
    CHECK(v.livello() == VistaCarta::LIVELLO_MAX);

    // la rotella tiene fermo il punto che ha sotto, a meno di un pixel e dentro la zona
    VistaCarta w = tutta;
    double xa, ya, xb, yb;
    w.mondo(150.5, 300.5, xa, ya);
    w.zoom(1, 150, 300);
    w.mondo(150.5, 300.5, xb, yb);
    CHECK(std::hypot(xa - xb, ya - yb) < 2.0 * w.scala());
    // da schermo a mondo e ritorno
    int px, py;
    w.schermo(xb, yb, px, py);
    CHECK(std::abs(px - 150) <= 1);
    CHECK(std::abs(py - 300) <= 1);

    // adatta: il livello più alto che contiene il rettangolo
    VistaCarta a = tutta;
    a.adatta(-10000.0, -10000.0, 10000.0, 10000.0);
    CHECK(a.livello() == 2);
    a.adatta(-59000.0, -60000.0, 59000.0, 60000.0);
    CHECK(a.livello() == 0);
}

TEST_CASE("carta F3: tutto il teatro senza vuoti, zoom e spostamento col mouse, clic giusti, e il nastro lo rifà") {
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.2, 1500.0, 100.0);   // verso il bordo ovest: una volta metà carta era grigia
    v.passo(vista("carta"), DT);
    REQUIRE(v.vista() == "carta");
    const Rettangolo r = v.cockpit().zona("carta", "carta");
    // 1.11.0 (nodo 113): la zona è 752 × 500; al livello 0 il teatro intero sta in un riquadro di 492, col foglio del piano accanto
    CHECK(r.w == 752);
    CHECK(r.h == 500);
    CHECK(v.area_carta().w == CARTA_TEATRO_W);
    CHECK(v.area_carta().h == 500);
    CHECK(v.carta_controllo().livello() == 0);
    {
        double mx0, my0, mx1, my1;
        v.carta_controllo().mondo(v.area_carta().x, fondo(v.area_carta()), mx0, my0);
        v.carta_controllo().mondo(destra(v.area_carta()), v.area_carta().y, mx1, my1);
        CHECK(mx0 <= v.terreno().ovest() + v.carta_controllo().scala());
        CHECK(my0 <= v.terreno().sud() + v.carta_controllo().scala());
        CHECK(mx1 >= v.terreno().est() - v.carta_controllo().scala());
        CHECK(my1 >= v.terreno().nord() - v.carta_controllo().scala());
    }

    const auto vuoto = static_cast<std::uint8_t>(blocco::NERI + 1);
    Tela t;
    v.disegna(t, 1.0, {});
    CHECK(pixel_vuoti(t, r, vuoto) == 0);

    // la rotella: la carta, non le zone del cockpit
    v.passo(rotella(r.x + 100, r.y + 100, true), DT);
    CHECK(v.carta_controllo().livello() == 1);
    CHECK(v.area_carta().w == r.w);   // dal livello 1 tutta la zona
    CHECK(v.livello_ingrandimento() == 1);
    for (int i = 1; i < VistaCarta::LIVELLO_MAX; ++i) v.passo(rotella(r.x + 100, r.y + 100, true), DT);
    CHECK(v.carta_controllo().livello() == VistaCarta::LIVELLO_MAX);
    v.disegna(t, 1.0, {});
    CHECK(pixel_vuoti(t, r, vuoto) == 0);

    // il destro tenuto: la carta segue il mouse, anche contro il bordo
    const double cx = v.carta_controllo().cx();
    v.passo(trascina(40, 0), DT);
    CHECK(v.carta_controllo().cx() < cx);
    v.passo(trascina(100000, 100000), DT);
    v.disegna(t, 1.0, {});
    CHECK(pixel_vuoti(t, r, vuoto) == 0);

    // il clic mette il punto proprio lì, a carta ingrandita e spostata
    double mx, my;
    v.carta_controllo().mondo(r.x + 300.5, r.y + 200.5, mx, my);
    v.passo(trascina(-300, -300), DT);   // via dal bordo: sul bordo il punto si rifiuta
    v.carta_controllo().mondo(r.x + 300.5, r.y + 200.5, mx, my);
    const std::size_t n = v.rotta().size();
    v.passo(clic(r.x + 300, r.y + 200), DT);
    if (n > 0) {
        REQUIRE(v.rotta().size() == n + 1);
        bool trovato = false;
        for (const auto& p : v.rotta()) trovato = trovato || std::hypot(p.x - mx, p.y - my) < 1.0;
        CHECK(trovato);
    }

    // SEGUI: un clic sul margine, la carta sta sull'aereo e il trascinamento la lascia
    const Rettangolo k = v.tasto_segui();
    const std::size_t m = v.rotta().size();
    v.passo(clic(k.x + 4, k.y + 4), DT);
    CHECK(v.carta_segue());
    CHECK(v.rotta().size() == m);
    v.passo(ComandiBanco{}, DT);
    const auto& s = v.aereo().stato();
    CHECK(std::hypot(v.carta_controllo().cx() - s.x, v.carta_controllo().cy() - s.y) < 2.0 * v.carta_controllo().scala());
    v.passo(trascina(5, 5), DT);
    CHECK_FALSE(v.carta_segue());

    // fuori dalla carta la rotella non la tocca, e lontano da F3 il destro torna la leva
    const int livello = v.carta_controllo().livello();
    v.passo(rotella(destra(r) + 60, r.y + 200, true), DT);
    CHECK(v.carta_controllo().livello() == livello);
    v.passo(vista("frontale"), DT);
    v.scegli_pagina(0, VoloProva::NAV);
    CHECK(v.area_carta().w == 0);
    v.scegli_pagina(0, VoloProva::CART);   // la carta dell'MFD invece si trascina
    CHECK(v.area_carta().w > 0);
}

TEST_CASE("carta F3: zoom, spostamento e clic stanno sul nastro: il volo si rifà uguale") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    ComandiBanco go;
    go.conferma = true;
    m.passo(go, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    m.passo(vista("carta"), DT);
    m.passo(rotella(216, 220, true), DT);
    m.passo(rotella(216, 220, true), DT);
    m.passo(trascina(30, -10), DT);
    double mx, my;
    m.volo().carta_controllo().mondo(200.5, 150.5, mx, my);
    m.passo(clic(200, 150), DT);
    const std::size_t punti = m.volo().rotta().size();
    REQUIRE(punti == 6);
    for (int i = 0; i < 30; ++i) m.passo(ComandiBanco{}, DT);
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    const auto impronta = m.registro().testa.impronta_finale;

    ScenaReplay r(DATI, m.registro());
    r.completa();
    r.salta(1e6);
    r.completa();
    CHECK(r.dal_vivo().volo().rotta().size() == punti);
    CHECK(r.dal_vivo().volo().carta_controllo().livello() == 2);
    CHECK(r.dal_vivo().impronta() == impronta);
}

TEST_CASE("carta del briefing: si apre sulla missione, ha zoom e spostamento, e i clic restano giusti") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    const Rettangolo r = ScenaMissione::CARTA_BRIEFING;
    CHECK(m.area_carta().w == r.w);
    const VistaCarta inizio = m.vista_briefing();
    CHECK(inizio.livello() >= 1);
    // tutta la rotta è sul foglio
    for (const auto& p : m.volo().rotta()) {
        int px, py;
        inizio.schermo(p.x, p.y, px, py);
        CHECK(inizio.contiene(px, py));
    }
    m.passo(rotella(r.x + 40, r.y + 40, false), DT);
    CHECK(m.vista_briefing().livello() == inizio.livello() - 1);
    Tela t;
    m.disegna(t, 0.0, {});
    m.passo(rotella(r.x + r.w / 2, r.y + r.h / 2, true), DT);
    m.passo(rotella(r.x + r.w / 2, r.y + r.h / 2, true), DT);
    CHECK(m.vista_briefing().livello() == inizio.livello() + 1);
    const double cx = m.vista_briefing().cx();
    m.passo(trascina(25, 0), DT);
    CHECK(m.vista_briefing().cx() < cx);
    m.disegna(t, 0.0, {});
    // la rotella fuori dalla carta non fa niente; il clic mette il punto dov'è, a carta ingrandita
    const int livello = m.vista_briefing().livello();
    m.passo(rotella(5, 5, true), DT);
    CHECK(m.vista_briefing().livello() == livello);
    double mx, my;
    m.vista_briefing().mondo(r.x + r.w / 2 + 0.5, r.y + 12 + 0.5, mx, my);
    const std::size_t n = m.volo().rotta().size();
    m.passo(clic(r.x + r.w / 2, r.y + 12), DT);
    REQUIRE(m.volo().rotta().size() == n + 1);
    bool trovato = false;
    for (const auto& p : m.volo().rotta()) trovato = trovato || std::hypot(p.x - mx, p.y - my) < 1.0;
    CHECK(trovato);
    // si decolla e si torna: la carta riparte dalla missione
    ComandiBanco go;
    go.conferma = true;
    m.passo(go, DT);
    CHECK(m.vista_briefing().livello() == inizio.livello());
}

// Un piano accettato dal gioco, col SAU in ROTTA, a nord-ovest, lontano dalla difesa: quanto si è arrivati vicini al limite, e come è finita
struct VoloPiano {
    double al_limite = 1e9;
    int prossimo = 0;
    ModoSau modo = ModoSau::rotta;
    bool avviso = false;
};
VoloPiano vola_piano(const std::vector<std::array<double, 2>>& punti, double x0, double y0, double prua, double manetta) {
    VoloProva v(DATI);
    const Terreno& t = v.terreno();
    double xa, ya, xb, yb;
    t.metri(t.lat_c(), t.lon_c(), xa, ya);
    t.metri(t.lat_c() + 1.0, t.lon_c() + 1.0, xb, yb);
    v.imposta_partenza(t.lat_c() + (y0 - ya) / (yb - ya), t.lon_c() + (x0 - xa) / (xb - xa), 1500.0, prua);
    std::vector<VoloProva::Punto> r;
    int id = 1;
    for (const auto& p : punti) r.push_back({"P" + std::to_string(id), p[0], p[1], -1.0, id}), ++id;
    v.imposta_rotta(r, 2000.0);
    v.comando_rotta();
    VoloPiano e;
    ComandiBanco c;
    if (manetta > 0.0) c.volo.manetta_analogica = true, c.volo.manetta = manetta;
    for (int i = 0; i < 700 * 60 && v.prossimo_punto() < static_cast<int>(r.size()) && v.aereo().modo_sau() == ModoSau::rotta; ++i) {
        v.passo(c, DT);
        e.al_limite = std::min(e.al_limite, v.distanza_limite());
    }
    e.prossimo = v.prossimo_punto();
    e.modo = v.aereo().modo_sau();
    for (const auto& n : v.registro()) e.avviso = e.avviso || n.testo.find("TROPPO VICINO AL LIMITE") != std::string::npos;
    return e;
}

TEST_CASE("SAU: un piano accettato non porta oltre il limite, e i punti si prendono tutti") {
    VoloProva v0(DATI);
    const double o = v0.terreno().ovest(), n = v0.terreno().nord();
    // verso il bordo ovest: quanto dentro i dati, e dove sta il punto dopo. Prima di questa correzione, dritti per i punti stretti, si usciva fino a 10,8 km oltre i dati
    struct Caso {
        double dentro, lato;
    };
    for (const Caso& k : {Caso{2000.0, 3000.0}, Caso{2000.0, 8000.0}, Caso{5000.0, 3000.0}, Caso{9000.0, 3000.0}}) {
        CAPTURE(k.dentro);
        CAPTURE(k.lato);
        const double px = o + k.dentro;
        const VoloPiano e = vola_piano({{px, 10000.0}, {px, 10000.0 + k.lato}, {px + 30000.0, 10000.0 + k.lato}}, px + 25000.0, 10000.0, 270.0, 0.0);
        MESSAGE("a ", k.dentro, " m dal bordo: al limite ", e.al_limite, " m");
        CHECK(e.al_limite > 0.0);
        CHECK(e.prossimo == 3);
    }
    // nell'angolo: la virata verso il centro passa per la perpendicolare a un lato. Prima di contarla si usciva di 13 km
    const VoloPiano a = vola_piano({{o + 12000.0, n - 12000.0}, {o + 2000.0, n - 2000.0}, {o + 9000.0, n - 3000.0}, {o + 30000.0, n - 30000.0}}, o + 40000.0, n - 40000.0, 315.0, 0.0);
    MESSAGE("nell'angolo: al limite ", a.al_limite, " m");
    CHECK(a.al_limite > 0.0);
    CHECK(a.prossimo == 4);
}

TEST_CASE("SAU: troppo veloce per un punto vicino al limite, lo dice, passa in quota e non esce") {
    VoloProva v0(DATI);
    const double px = v0.terreno().ovest() + 2000.0;
    const VoloPiano e = vola_piano({{px, 10000.0}, {px, 13000.0}}, px + 25000.0, 10000.0, 270.0, 1.0);   // a manetta piena, 330 m/s: il raggio di virata è di 13 km
    MESSAGE("a manetta piena: al limite ", e.al_limite, " m");
    CHECK(e.al_limite > 0.0);
    CHECK(e.modo == ModoSau::quota);
    CHECK(e.avviso);
    CHECK(e.prossimo == 0);
}

TEST_CASE("oltre il bordo: il suolo dello schianto è quello disegnato, volando bassi sul piano non si cade") {
    VoloProva v(DATI);
    const Terreno& t = v.terreno();
    const double x = t.est() + 8000.0;
    v.aereo_prova().inizia(x, 0.0, t.quota_oltre() + 150.0, 0.0, 236.0, 4650.0);
    ComandiBanco c;
    c.volo.quota = true;
    v.passo(c, DT);
    for (int i = 0; i < 30 * 60; ++i) v.passo({}, DT);
    CHECK_FALSE(v.schiantato());
    const auto& s = v.aereo().stato();
    CHECK(t.quota(s.x, s.y) == doctest::Approx(t.quota_oltre()).epsilon(1e-4));
    CHECK(s.z - t.quota(s.x, s.y) == doctest::Approx(150.0).epsilon(0.1));
}

TEST_CASE("limite della zona: a 10 km lo dicono registro, Ekran e spia; un guasto vale di più; niente punti sul bordo") {
    VoloProva v(DATI);
    v.imposta_partenza(50.6, 9.9, 1500.0, 90.0);   // al centro del teatro
    v.passo(ComandiBanco{}, DT);
    CHECK_FALSE(v.limite_vicino());
    CHECK(v.distanza_limite() > 50000.0);
    CHECK_FALSE(v.strumenti().spia_attenzione);
    CHECK(v.strumenti().ekran.empty());

    // 3 km dentro il bordo ovest dei dati, 8 km dal limite: la prua verso il centro è circa est
    const double lon = 7.35 + 3000.0 / (111194.9 * std::cos(50.6 * std::numbers::pi / 180.0));
    v.imposta_partenza(50.6, lon, 1500.0, 270.0);
    v.passo(ComandiBanco{}, DT);
    CHECK(v.distanza_limite() == doctest::Approx(8000.0).epsilon(0.1));
    CHECK(v.limite_vicino());
    const StrumentiVolo s = v.strumenti();
    CHECK(s.spia_attenzione);
    CHECK(s.ekran.rfind("LIMITE ZONA: PRUA 09", 0) == 0);
    bool annotato = false;
    for (const auto& r : v.registro()) annotato = annotato || r.testo == "VICINI AL LIMITE DELLA ZONA";
    CHECK(annotato);
    Tela t;
    v.disegna(t, 1.0, {});

    // un guasto vale di più del limite sull'Ekran
    v.sistemi_prova().incendia(0);
    v.passo(ComandiBanco{}, DT);
    CHECK(v.strumenti().ekran.rfind("FUOCO", 0) == 0);

    // un punto nuovo a meno di 2 km dal bordo dei dati si rifiuta, a 3 km no
    VoloProva w(DATI);
    w.imposta_partenza(50.6, 9.9, 1500.0, 90.0);
    w.imposta_rotta({{"1", 0.0, 20000.0, 100.0, 1}, {"U", 0.0, 40000.0, 200.0, 2}}, 2000.0);
    w.clic_piano(w.terreno().ovest() + 1000.0, 0.0, 1.0);
    CHECK(w.rotta().size() == 2);
    w.clic_piano(w.terreno().ovest() + 3000.0, 0.0, 1.0);
    CHECK(w.rotta().size() == 3);
}

TEST_CASE("limite della zona: oltre, la missione finisce; a est dopo il bersaglio è un rientro") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    ComandiBanco go;
    go.conferma = true;
    m.passo(go, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    // 1 km dentro il bordo ovest, verso ovest
    const double lon = 7.35 + 1000.0 / (111194.9 * std::cos(50.6 * std::numbers::pi / 180.0));
    m.volo().imposta_partenza(50.6, lon, 1500.0, 270.0);
    // il bordo dei dati non basta: la missione continua fino al limite, 5 km oltre
    bool oltre_i_dati = false;
    for (int i = 0; i < 60 * 90 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        m.passo(ComandiBanco{}, DT);
        if (m.fase() == ScenaMissione::Fase::volo) oltre_i_dati = oltre_i_dati || m.volo().aereo().stato().x < m.volo().terreno().ovest();
    }
    CHECK(oltre_i_dati);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.missione().fine() == FineMissione::fuori_zona);
    CHECK(m.missione().esito() == EsitoMissione::fallita);
    CHECK(m.missione().voto() == 2);
    const auto oss = m.missione().osservazioni();
    REQUIRE_FALSE(oss.empty());
    CHECK(oss.front() == "Uscito dalla zona delle operazioni.");
    Tela t;
    m.disegna(t, 0.0, {});   // il debriefing si disegna, col volo fuori dalla rotta

    // verso est senza aver passato il bersaglio: fuori zona anche lì
    ScenaMissione e(DATI, FILE_MISSIONE);
    e.passo(go, DT);
    const double lon_e = 12.45 - 1000.0 / (111194.9 * std::cos(50.6 * std::numbers::pi / 180.0));
    e.volo().imposta_partenza(50.6, lon_e, 1500.0, 90.0);
    for (int i = 0; i < 60 * 90 && e.fase() == ScenaMissione::Fase::volo; ++i) e.passo(ComandiBanco{}, DT);
    REQUIRE(e.fase() == ScenaMissione::Fase::debriefing);
    CHECK(e.missione().fine() == FineMissione::fuori_zona);
}

TEST_CASE("resa: oltre il bordo dei dati il suolo continua, e dove il terreno c'è l'immagine non cambia") {
    VoloProva v(DATI);
    const Terreno& ter = v.terreno();
    Tela t;
    // appena dentro il bordo ovest, a 1500 m, guardando fuori
    v.imposta_partenza(50.6, 9.06, 1500.0, 270.0);
    ComandiBanco c = vista("esterna");
    v.passo(c, DT);
    v.disegna(t, 1.0, {});
    // subito sotto l'orizzonte e più in basso, sotto l'aereo: niente cielo
    const auto cielo = [](std::uint8_t k) { return k >= blocco::CIELO && k < blocco::CIELO + 16; };
    int di_cielo = 0, totale = 0;
    for (int y = ALTEZZA_TELA / 2 + 60; y < ALTEZZA_TELA - 30; y += 3)
        for (int x = 20; x < LARGHEZZA_TELA - 20; x += 5) {
            di_cielo += cielo(t.at(x, y));
            ++totale;
        }
    CAPTURE(totale);
    CHECK(di_cielo == 0);
    CHECK(ter.est() > ter.ovest());
}

TEST_CASE("quadrante del punto: il prossimo punto e lo scarto sul piano, sulla palpebra") {
    VoloProva v(DATI);
    v.imposta_partenza(50.6, 9.9, 1500.0, 0.0);
    v.passo(ComandiBanco{}, DT);
    v.imposta_rotta({}, 2000.0);
    CHECK(v.strumenti().punto.empty());

    // a nord, a 10 km, previsto fra un'ora: si è molto in anticipo; previsto subito: molto in ritardo
    const auto& s = v.aereo().stato();
    v.imposta_rotta({{"PI", s.x, s.y + 10000.0, 3600.0, 1}}, 2000.0);
    StrumentiVolo i = v.strumenti();
    CAPTURE(i.punto);
    CHECK(i.punto.rfind("PI -", 0) == 0);
    CHECK(i.punto_fuori_tempo);
    v.imposta_rotta({{"PI", s.x, s.y + 10000.0, 1.0, 1}}, 2000.0);
    i = v.strumenti();
    CAPTURE(i.punto);
    CHECK(i.punto.rfind("PI +", 0) == 0);
    CHECK(i.punto_fuori_tempo);
    // sta nel quadrante: il nome più lungo e dieci minuti
    Tela t;
    v.disegna(t, 1.0, {});

    // l'aiuto, col puntatore fermo lì
    const Rettangolo pa = v.cockpit().zona(v.vista(), "palpebra");
    v.puntatore({Cockpit::quadrante_punto(pa).x + 5, pa.y + 4, 10.0});
    CHECK(v.aiuto_al_puntatore().find("SCARTO SUL PIANO") != std::string::npos);
}

TEST_CASE("debriefing: il Relyef ascoltato si legge nella cronologia e nelle osservazioni; senza Relyef no") {
    const auto vola = [&](bool relyef, std::vector<std::string>& osservazioni, bool& evento) {
        ScenaMissione m(DATI, FILE_MISSIONE);
        ComandiBanco go;
        go.conferma = true;
        m.passo(go, DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        VoloProva& v = m.volo();
        // a ovest, con la Wasserkuppe davanti
        double wx = 0.0, wy = 0.0;
        v.terreno().metri(50.4976, 9.9363, wx, wy);
        v.aereo_prova().inizia(wx - 20000.0 + 40000.0, wy, v.terreno().quota(wx + 20000.0, wy) + 1500.0, 270.0, 236.0, 4650.0);
        ComandiBanco a;
        a.mfd_attivo = true;
        m.passo(a, DT);
        ComandiBanco t;
        t.mfd_tasto = VoloProva::SAU;
        m.passo(t, DT);
        ComandiBanco q;
        q.volo.quota = true;
        m.passo(q, DT);
        if (relyef) m.passo(t, DT);
        for (int i = 0; i < 60 * 15; ++i) m.passo(ComandiBanco{}, DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        REQUIRE(v.segue_suolo() == relyef);
        osservazioni = m.missione().osservazioni();
        evento = false;
        for (const auto& e : m.missione().eventi()) evento = evento || e.testo.find("Relyef identificato") != std::string::npos;
    };
    const auto ha_relyef = [](const std::vector<std::string>& o) {
        for (const auto& s : o)
            if (s.find("Relyef") != std::string::npos) return true;
        return false;
    };
    std::vector<std::string> o;
    bool e = false;
    vola(true, o, e);
    CHECK(e);
    CHECK(ha_relyef(o));
    vola(false, o, e);
    CHECK_FALSE(e);
    CHECK_FALSE(ha_relyef(o));
}

TEST_CASE("luoghi: il catalogo sta nel teatro, ogni voce dice la fonte, e nel 1986 quelle centrali c'erano") {
    VoloProva v(DATI);
    const Luoghi& lg = v.luoghi();
    const Terreno& ter = v.terreno();
    int citta = 0, aeroporti = 0, centrali = 0, basi = 0, radar = 0, sam = 0, senza_alleati = 0;
    std::map<std::string, int> nomi;
    for (const Luogo& l : lg.tutti()) {
        CAPTURE(l.nome);
        CHECK(l.x > ter.ovest());
        CHECK(l.x < ter.est());
        CHECK(l.y > ter.sud());
        CHECK(l.y < ter.nord());
        CHECK_FALSE(l.fonte.empty());
        CHECK((l.conf == "A" || l.conf == "M" || l.conf == "B"));
        CHECK((l.fazione == "nato" || l.fazione == "patto" || l.fazione == "civile_rft" || l.fazione == "civile_rdt"));
        CHECK(++nomi[std::to_string(static_cast<int>(l.tipo)) + l.nome] == 1);
        citta += l.tipo == Luogo::Tipo::citta;
        aeroporti += l.tipo == Luogo::Tipo::aeroporto;
        centrali += l.tipo == Luogo::Tipo::centrale;
        basi += l.tipo == Luogo::Tipo::base;
        radar += l.tipo == Luogo::Tipo::radar;
        sam += l.tipo == Luogo::Tipo::sam;
        senza_alleati += l.nome.find("NVA") != std::string::npos;
        if (l.tipo == Luogo::Tipo::centrale) {
            if (l.in_rete) CHECK(l.in_rete <= 1986);
            if (l.chiusa) CHECK(l.chiusa >= 1986);
        }
        if (l.pista_m > 0.0) CHECK(l.pista_m <= 4000.0);
    }
    MESSAGE(citta, " città, ", aeroporti, " aeroporti, ", centrali, " centrali, ", lg.istanze().size(), " modelli, ", lg.ostacoli().size(), " ostacoli");
    CHECK(citta >= 90);
    CHECK(aeroporti >= 50);
    CHECK(centrali >= 30);
    MESSAGE(basi, " basi, ", radar, " radar, ", sam, " SAM");
    CHECK(basi >= 35);
    CHECK(radar >= 8);
    CHECK(sam >= 12);
    (void)senza_alleati;
    // gli otto riquadri nuovi non sono vuoti: in ciascuno c'è almeno un luogo
    int riquadri = 0;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            const double x0 = ter.ovest() + i * (ter.est() - ter.ovest()) / 3.0, y0 = ter.sud() + j * (ter.nord() - ter.sud()) / 3.0;
            bool c = false;
            for (const Luogo& l : lg.tutti()) c = c || (l.x >= x0 && l.x < x0 + (ter.est() - ter.ovest()) / 3.0 && l.y >= y0 && l.y < y0 + (ter.nord() - ter.sud()) / 3.0);
            riquadri += c;
        }
    CHECK(riquadri == 9);
    // la scala decide che cosa si vede: a tutto il teatro solo il rango 1
    Luogo l;
    l.rango = 2;
    CHECK_FALSE(Luoghi::si_vede(l, 833.0));
    CHECK(Luoghi::si_vede(l, 200.0));
}

TEST_CASE("luoghi: contro la ciminiera di Staudinger ci si schianta, sopra si passa, e il Relyef la vede") {
    const auto vola = [&](double sul_suolo, bool suolo) {
        VoloProva v(DATI);
        const Luogo* st = nullptr;
        for (const Luogo& l : v.luoghi().tutti())
            if (l.nome == "Staudinger") st = &l;
        REQUIRE(st);
        const double sx = st->x - 8000.0, sy = st->y;
        v.aereo_prova().inizia(sx, sy, v.terreno().quota(sx, sy) + sul_suolo, 90.0, 236.0, 4650.0);
        const auto premi = [&](int n) {
            ComandiBanco c;
            c.mfd_tasto = n;
            v.passo(c, DT);
        };
        ComandiBanco m;
        m.mfd_attivo = true;
        v.passo(m, DT);
        premi(4);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
        if (suolo) {
            premi(VoloProva::SAU);
            premi(VoloProva::SAU);
        }
        const auto& s = v.aereo().stato();
        double su_punto = 0.0;
        for (int i = 0; i < 60 * 50 && !v.schiantato() && s.x < st->x + 3000.0; ++i) {
            v.passo({}, DT);
            if (std::abs(s.x - st->x) < 100.0) su_punto = s.z - v.terreno().quota(s.x, s.y);
        }
        return std::pair{v.schiantato(), su_punto};
    };
    CHECK(vola(120.0, false).first);
    CHECK_FALSE(vola(600.0, false).first);
    const auto [schianto, altezza] = vola(200.0, true);
    MESSAGE("col Relyef da 200 m sopra la ciminiera di 250 m: a ", altezza, " m sul suolo");
    CHECK_FALSE(schianto);
    CHECK(altezza > 250.0);
}

TEST_CASE("carta di lavoro: la legenda si apre, i filtri tolgono i segni, e il fondo si rifà solo se serve") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    Tela prima, dopo;
    m.disegna(prima, 1.0, {});
    const auto clic = [&](int x, int y) {
        ComandiBanco c;
        c.clic = {ClicSchermo::Tipo::sinistro, x, y};
        m.passo(c, 1.0 / 60.0);
    };
    const Rettangolo b = ScenaMissione::BOTTONE_LEGENDA;
    CHECK_FALSE(m.legenda_aperta());
    clic(b.x + 5, b.y + 5);
    REQUIRE(m.legenda_aperta());
    const auto pixel_diversi = [&](const Tela& a, const Tela& c, const Rettangolo& r) {
        int n = 0;
        for (int y = r.y; y < r.y + r.h; ++y)
            for (int x = r.x; x < r.x + r.w; ++x) n += a.at(x, y) != c.at(x, y);
        return n;
    };
    m.disegna(dopo, 1.0, {});
    CHECK(pixel_diversi(prima, dopo, ScenaMissione::FOGLIO_LEGENDA) > 0);
    CHECK(pixel_diversi(prima, dopo, ScenaMissione::CARTA_BRIEFING) == 0);
    // ogni filtro cambia la carta, sotto c'è sempre qualcosa
    for (const auto f : {ScenaMissione::F_NEMICO, ScenaMissione::F_NOMI, ScenaMissione::F_RILIEVO, ScenaMissione::F_RETE, ScenaMissione::F_RETICOLO}) {
        CAPTURE(static_cast<int>(f));
        Tela acceso, spento;
        m.disegna(acceso, 1.0, {});
        CHECK(m.filtro(f));
        const Rettangolo q = ScenaMissione::riga_legenda(f);
        clic(q.x + 3, q.y + 5);
        CHECK_FALSE(m.filtro(f));
        m.disegna(spento, 1.0, {});
        CHECK(pixel_diversi(acceso, spento, ScenaMissione::CARTA_BRIEFING) > 0);
        clic(q.x + 3, q.y + 5);
        CHECK(m.filtro(f));
    }
    // un clic sul foglio fuori dalle righe chiude, e i punti di rotta non si muovono
    const auto rotta = m.volo().rotta().size();
    clic(ScenaMissione::FOGLIO_LEGENDA.x + 200, ScenaMissione::FOGLIO_LEGENDA.y + 3);
    CHECK_FALSE(m.legenda_aperta());
    CHECK(m.volo().rotta().size() == rotta);
}

TEST_CASE("carta di lavoro: ogni luogo ha il suo segno, i nomi geografici stanno nel teatro, la rete è quella del 1986") {
    VoloProva v(DATI);
    const Luoghi& l = v.luoghi();
    for (const Luogo& q : l.tutti()) {
        CAPTURE(q.nome);
        CHECK_FALSE(q.segno.empty());
    }
    CHECK(l.toponimi().size() >= 20);
    int autostrade = 0, ferrovie = 0, fiumi = 0;
    double xa, ya, xp, yp;
    v.terreno().metri(50.45, 9.60, xa, ya);       // la A66 fra Neuhof e Fulda: 2003–2014 (dossier 08 §4.4)
    v.terreno().metri(50.3578, 9.6550, xp, yp);   // l'imbocco del Landrücken: nel 1986 un cantiere
    for (const LineaCarta& q : l.rete()) {
        autostrade += q.genere == LineaCarta::Genere::autostrada;
        ferrovie += q.genere == LineaCarta::Genere::ferrovia;
        fiumi += q.genere == LineaCarta::Genere::fiume;
        for (const auto& p : q.punti) {
            if (q.genere == LineaCarta::Genere::autostrada) CHECK(std::hypot(p[0] - xa, p[1] - ya) > 3000.0);
            if (q.genere == LineaCarta::Genere::ferrovia) CHECK(std::hypot(p[0] - xp, p[1] - yp) > 500.0);
        }
    }
    MESSAGE(autostrade, " autostrade, ", ferrovie, " ferrovie, ", fiumi, " fiumi");
    CHECK(autostrade > 100);
    CHECK(ferrovie > 1000);
    CHECK(fiumi > 50);
}

TEST_CASE("carta di lavoro: la matita scrive senza toccare la rotta, un tocco cancella, e in volo le annotazioni restano") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    const auto clic = [&](int x, int y) {
        ComandiBanco c;
        c.clic = {ClicSchermo::Tipo::sinistro, x, y};
        m.passo(c, 1.0 / 60.0);
    };
    const Rettangolo b = ScenaMissione::BOTTONE_MATITA;
    const auto rotta = m.volo().rotta();
    clic(b.x + 5, b.y + 5);
    REQUIRE(m.forma_matita() == 1);
    clic(briefing::CARTA.x + 60, briefing::CARTA.y + 260);
    REQUIRE(m.volo().annotazioni().size() == 1);
    CHECK(m.volo().annotazioni()[0].numero == 1);
    CHECK(m.volo().annotazioni()[0].genere == Annotazione::Genere::croce);
    // un tocco sulla stessa la toglie
    clic(briefing::CARTA.x + 60, briefing::CARTA.y + 260);
    CHECK(m.volo().annotazioni().empty());
    // il tratto vuole due clic
    clic(b.x + 5, b.y + 5);
    clic(b.x + 5, b.y + 5);
    clic(b.x + 5, b.y + 5);
    REQUIRE(m.forma_matita() == 4);
    clic(briefing::CARTA.x + 60, briefing::CARTA.y + 260);
    CHECK(m.volo().annotazioni().empty());
    CHECK(m.volo().tratto_aperto());
    clic(briefing::CARTA.x + 110, briefing::CARTA.y + 300);
    REQUIRE(m.volo().annotazioni().size() == 1);
    CHECK_FALSE(m.volo().tratto_aperto());
    // la rotta non si è mossa
    REQUIRE(m.volo().rotta().size() == rotta.size());
    for (std::size_t i = 0; i < rotta.size(); ++i) CHECK(m.volo().rotta()[i].x == rotta[i].x);
    // spenta la matita il clic torna al piano; decollando le annotazioni restano
    clic(b.x + 5, b.y + 5);
    CHECK(m.forma_matita() == 0);
    ComandiBanco v;
    v.conferma = true;
    m.passo(v, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    CHECK(m.volo().annotazioni().size() == 1);
}

TEST_CASE("carta: i siti del catalogo stanno nel mondo da spenti e non doppi da accesi; la «ª» si scrive in tutti i caratteri") {
    VoloProva v(DATI);
    double wx, wy;
    v.terreno().metri(50.390, 9.845, wx, wy);   // Wildflecken
    const auto modelli_vicini = [&](const std::vector<Istanza>& l) { return std::count_if(l.begin(), l.end(), [&](const Istanza& i) { return std::hypot(i.x - wx, i.y - wy) < 300.0; }); };
    CHECK(modelli_vicini(v.istanze_luoghi()) >= 8);
    v.imposta_altri_siti(true);
    REQUIRE(v.difesa());
    CHECK(modelli_vicini(v.istanze_luoghi()) == 0);
    CHECK(modelli_vicini(v.difesa()->istanze()) >= 8);
    for (const char* f : {"gost_b7", "gost_b10", "gost_b10i", "fosforo_5x7"}) {
        CAPTURE(f);
        CHECK(Carattere::carica(DATI + "/stile/caratteri/" + f + ".fnt").ha(U'ª'));
    }
}

