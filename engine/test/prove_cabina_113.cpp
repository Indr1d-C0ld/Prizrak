// Nodo 113 (1.11.0): F3, F6, F7, F8, F9 e un MFD a pieno schermo, ricomposti per tutta la tela. Che cosa si vede sta nelle prove dei pannelli; qui che
// ogni comando si raggiunga col clic, che l'altro MFD risponda, che la torretta non veda più di prima e che le scritte nuove stiano nei loro riquadri.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <memory>
#include <set>
#include <string>

#include "comandi_prova.hpp"
#include "disposizioni.hpp"
#include "doctest.h"
#include "geometria_schermo.hpp"
#include "grafica/tela.hpp"
#include "interprete_clic.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI_113 = PRIZRAK_DATI;
constexpr double DT_113 = 1.0 / 60.0;

ComandiBanco clic_113(int x, int y) {
    ComandiBanco c;
    c.clic = {ClicSchermo::Tipo::sinistro, x, y};
    return c;
}
ComandiBanco vista_113(const std::string& id) {
    ComandiBanco c;
    c.vista = id;
    return c;
}
void pieno(VoloProva& v, const std::string& zona) {
    v.scegli_vista("frontale");
    const Rettangolo z = v.cockpit().zona("frontale", zona);
    v.ingrandisci(zona, z.x + 80, z.y + 84);
    v.ingrandisci(zona, z.x + 80, z.y + 84);
    REQUIRE(v.livello_ingrandimento() == 3);
}
int diversi_113(const Tela& a, const Tela& b, const Rettangolo& r) {
    int n = 0;
    for (int y = r.y; y < fondo(r); ++y)
        for (int x = r.x; x < destra(r); ++x) n += a.at(x, y) != b.at(x, y);
    return n;
}
}  // namespace

TEST_CASE("cabina 113: nessuna vista di volo sta in cornice: ognuna riempie la tela, da un bordo all'altro") {
    VoloProva v(DATI_113);
    v.imposta_partenza(50.53, 9.55, 600.0, 90.0);
    v.passo({}, DT_113);
    for (const auto& vista : v.cockpit().viste()) {
        CAPTURE(vista);
        v.passo(vista_113(vista), DT_113);
        Tela a, b;
        a.riempi(blocco::NERI);
        b.riempi(blocco::RISERVATI + 2);
        v.disegna(a, 0.0, {});
        v.disegna(b, 0.0, {});
        CHECK(diversi_113(a, b, Rettangolo{0, 12, 960, 528}) == 0);   // ogni punto è disegnato; in alto c'è la riga coi tempi del disegno, che cambia sempre
        // e i bordi non sono una tinta sola
        for (const Rettangolo& r : {Rettangolo{0, 0, 40, 540}, Rettangolo{920, 0, 40, 540}}) {
            std::set<int> tinte;
            for (int y = r.y; y < fondo(r); ++y)
                for (int x = r.x; x < destra(r); ++x) tinte.insert(a.at(x, y));
            CHECK(tinte.size() >= 4);
        }
    }
}

TEST_CASE("cabina 113: a pieno schermo l'altro MFD è lo stesso del frontale a due volte, e i suoi tasti rispondono") {
    VoloProva v(DATI_113);
    v.imposta_partenza(50.53, 9.55, 600.0, 90.0);
    v.imposta_rotta({{"1", 1000.0, 1000.0, 60.0}, {"PI", 2000.0, 9000.0, 300.0}}, 500.0);
    v.passo({}, DT_113);
    for (const int grande : {0, 1}) {
        CAPTURE(grande);
        const int altro = 1 - grande;
        const std::string id = altro == 0 ? "mfd_s" : "mfd_d";
        const Rettangolo z = v.cockpit().zona("frontale", id);
        // ogni tasto, e per ogni pagina lo stesso disegno
        for (int tasto = 0; tasto < 10; ++tasto) {
            CAPTURE(tasto);
            pieno(v, grande == 0 ? "mfd_s" : "mfd_d");
            const int px = PIENO_ALTRO.x + (20 + (tasto % 5) * 25 + 9) * 2, py = PIENO_ALTRO.y + (tasto < 5 ? 16 : 152) * 2;
            int m = -1, k = -1;
            REQUIRE(geometria_schermo(v.cockpit()).tasto_in_mfd((px - PIENO_ALTRO.x) / 2, (py - PIENO_ALTRO.y) / 2) == tasto);
            v.passo(clic_113(px, py), DT_113);
            (void)m, (void)k;
            if (v.livello_ingrandimento() != 3) pieno(v, grande == 0 ? "mfd_s" : "mfd_d");
            Tela p, f;
            v.disegna(p, 0.0, {});
            v.passo(vista_113("frontale"), DT_113);
            pieno(v, grande == 0 ? "mfd_s" : "mfd_d");
            v.disegna(p, 0.0, {});
            v.scegli_vista("nessuna");
            v.scegli_vista("frontale");
            REQUIRE_FALSE(v.ingrandita());
            v.disegna(f, 0.0, {});
            int diversi = 0;
            for (int y = 4; y < z.h * 2 - 4; ++y)   // senza il filo di due punti che nel frontale divide le colonne
                for (int x = 4; x < z.w * 2 - 4; ++x) diversi += p.at(PIENO_ALTRO.x + x, PIENO_ALTRO.y + y) != f.at(z.x + x / 2, z.y + y / 2);
            CHECK(diversi == 0);
            // i dati di volo e i motori, identici a quelli del frontale
            const Rettangolo volo = v.cockpit().zona("frontale", "volo"), mot = v.cockpit().zona("frontale", "quadro_motori");
            int d = 0;
            for (int y = 0; y < 168; ++y)
                for (int x = 0; x < 160; ++x) d += (p.at(PIENO_VOLO.x + x, PIENO_VOLO.y + y) != f.at(volo.x + x, volo.y + y)) + (p.at(PIENO_MOTORI.x + x, PIENO_MOTORI.y + y) != f.at(mot.x + x, mot.y + y));
            CHECK(d == 0);
        }
    }
    // i tasti di sopra scelgono la pagina dell'altro, non di quello grande
    pieno(v, "mfd_d");
    const int grande = v.pagina_mfd(1);
    v.passo(clic_113(PIENO_ALTRO.x + (20 + 25 + 9) * 2, PIENO_ALTRO.y + 32), DT_113);
    CHECK(v.pagina_mfd(0) == VoloProva::NAV);
    v.passo(clic_113(PIENO_ALTRO.x + (20 + 9) * 2, PIENO_ALTRO.y + 32), DT_113);
    CHECK(v.pagina_mfd(0) == VoloProva::CART);
    CHECK(v.pagina_mfd(1) == grande);
}

TEST_CASE("cabina 113: la torretta vede quello che vedeva: 744 × 432 in F6 e 640 × 400 a pieno schermo hanno lo stesso campo in orizzontale e in verticale") {
    // il campo in verticale segue la forma dell'immagine: F6 1,722 (era 1,72), il pieno schermo 1,6
    VoloProva v(DATI_113);
    v.imposta_partenza(50.53, 9.55, 600.0, 90.0);
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, DT_113);
    for (int i = 0; i < 260; ++i) v.passo({}, DT_113);
    v.passo(vista_113("sensore"), DT_113);
    const Rettangolo f6 = v.area_torretta();
    CHECK((f6.w == 744 && f6.h == 432));
    CHECK(std::abs(static_cast<double>(f6.h) / f6.w - 372.0 / 640.0) < 0.001);   // la 1.10.0: 640 × 372
    pieno(v, "mfd_d");
    const Rettangolo p = v.area_torretta();
    CHECK((p.w == 640 && p.h == 400));   // la 1.10.0: 640 × 400
}

TEST_CASE("cabina 113: le scritte delle colonne di F6, delle fasce del pieno schermo e del foglio del piano stanno nei loro riquadri") {
    VoloProva v(DATI_113);
    v.imposta_partenza(50.53, 9.55, 600.0, 90.0);
    std::vector<PuntoPiano> piano;
    for (int i = 0; i < 26; ++i) piano.push_back({i % 2 ? "PUNTO COL NOME LUNGO " + std::to_string(i) : "ATTESA", 1000.0 + 4000.0 * i, 1000.0 + 2500.0 * (i % 5), 60.0 * i, 0});
    v.imposta_rotta(piano, 500.0);
    Tela t;
    const auto guarda = [&](const std::string& quando) {
        CAPTURE(quando);
        for (const char* vista : {"sensore", "carta"}) {
            v.scegli_vista(vista);
            v.disegna(t, 0.0, {});
        }
        pieno(v, "mfd_d");
        v.disegna(t, 0.0, {});
        CHECK(v.scritte_fuori_riquadro() == 0);
    };
    v.passo({}, DT_113);
    guarda("torretta dentro");
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, DT_113);
    for (int i = 0; i < 60; ++i) v.passo({}, DT_113);
    guarda("in uscita");
    for (int i = 0; i < 260; ++i) v.passo({}, DT_113);
    for (const double az : {-159.9, -100.0, 0.0})
        for (const double el : {-89.9, -10.0, 19.9}) {
            ComandiBanco b;
            b.brandeggio.mouse_x = az, b.brandeggio.mouse_y = el;
            v.passo(b, DT_113);
            guarda("az " + std::to_string(az) + " el " + std::to_string(el));
        }
    // il laser acceso, i canali e le armi
    ComandiBanco l;
    l.laser = true;
    v.passo(l, DT_113);
    for (int i = 0; i < 120; ++i) v.passo({}, DT_113);
    guarda("laser");
    v.scegli_pagina(1, VoloProva::ARMA);
    guarda("pagina ARMA");
    v.sistemi_prova().incendia(0);
    for (int i = 0; i < 30; ++i) v.passo({}, DT_113);
    guarda("fuoco");
}

TEST_CASE("cabina 113: ogni comando di F7, F8 e F9 si preme uguale nella vista e nella finestra a 2×") {
    const Cockpit c(DATI_113);
    const GeometriaClic g = geometria_schermo(c);
    int provati = 0, non_ingrandibili = 0;
    for (const std::string vista : {"basso", "console_s", "console_d"})
        for (const auto& e : Cockpit::elementi()) {
            const Rettangolo z = c.zona(vista, e.zona);
            if (z.w <= 0 || (e.zona_w > 0 && e.zona_w != z.w)) continue;
            const std::string id(e.id), zona(e.zona);
            CAPTURE(vista);
            CAPTURE(zona);
            CAPTURE(id);
            for (const int verso : {-1, 1}) {
                // il rettangolo dell'elemento stesso: un nome può averne due (la spia e la sua targa)
                const Rettangolo r = e.w > 0 ? Rettangolo{z.x + e.x, z.y + e.y, e.w, e.h} : z;
                const PuntoTela p{r.x + r.w / 2 + verso * r.w / 4, r.y + r.h / 2};
                StatoInterfaccia s;
                s.vista = vista;
                const AzioneInterfaccia normale = azione_del_clic(g, s, {ClicSchermo::Tipo::sinistro, p.x, p.y});
                const AzioneInterfaccia su = azione_ingrandisci(g, s, zona, p.x, p.y);
                if (!su) {
                    ++non_ingrandibili;
                    continue;
                }
                Rettangolo so{}, fi{};
                REQUIRE(g.finestra(vista, zona, su.u, su.v, so, fi));
                REQUIRE((p.x >= so.x && p.x < destra(so) && p.y >= so.y && p.y < fondo(so)));
                s.livello = 2, s.zona = zona, s.u = su.u, s.v = su.v;
                const AzioneInterfaccia doppia = azione_del_clic(g, s, {ClicSchermo::Tipo::sinistro, fi.x + (p.x - so.x) * 2, fi.y + (p.y - so.y) * 2});
                CHECK(doppia.tipo == normale.tipo);
                CHECK(doppia.id == normale.id);
                CHECK(doppia.n == normale.n);
                CHECK(doppia.a == normale.a);
                ++provati;
            }
        }
    CHECK(provati > 150);
    CHECK(non_ingrandibili < 40);   // la cloche e la palpebra larga
}

TEST_CASE("cabina 113: un volo coi comandi delle viste ricomposte cliccati uno per uno si rifà uguale dal nastro") {
    ScenaMissione m(DATI_113, DATI_113 + "/missioni/porta_aperta.toml");
    ComandiBanco go;
    go.conferma = true;
    m.passo(go, DT_113);
    VoloProva& v = m.volo();
    int cliccati = 0;
    const auto avanti = [&](int n) {
        for (int i = 0; i < n; ++i) m.passo({}, DT_113);
    };
    for (const char* vista : {"basso", "console_s", "console_d"}) {
        m.passo(vista_113(vista), DT_113);
        std::set<std::string> fatti;
        for (const auto& e : Cockpit::elementi()) {
            const Rettangolo z = v.cockpit().zona(vista, e.zona);
            if (z.w <= 0 || e.w <= 0 || (e.zona_w > 0 && e.zona_w != z.w) || e.tipo == Cockpit::TipoElemento::strumento) continue;
            const std::string id(e.id);
            // non quelli che finiscono il volo, o che non tornano indietro
            if (id == "getto" || id == "carr_em" || id == "parac" || id == "batt" || id == "gen1" || id == "gen2" || id == "mot1" || id == "mot2" || id == "est1" || id == "est2" || !fatti.insert(id).second) continue;
            for (int k = 0; k < 2; ++k) {
                const PuntoTela p = punto_comando(v.cockpit(), vista, e.zona, id, e.tipo == Cockpit::TipoElemento::rotante ? 1 - 2 * k : 0);
                m.passo(clic_113(p.x, p.y), DT_113);
                avanti(2);
            }
            ++cliccati;
        }
    }
    CHECK(cliccati > 45);
    // F3: la rotella, il trascinamento e SEGUI; F6: i tasti e lo sguardo; il pieno schermo, l'altro MFD
    m.passo(vista_113("carta"), DT_113);
    ComandiBanco r;
    r.clic = {ClicSchermo::Tipo::ingrandisci, 300, 300};
    m.passo(r, DT_113);
    const Rettangolo segui = v.tasto_segui();
    m.passo(clic_113(segui.x + 8, segui.y + 8), DT_113);
    CHECK(v.carta_segue());
    // il destro, due punti del piano e uno trascinato
    ComandiBanco d;
    d.carta_dx = 60, d.carta_dy = -40;
    m.passo(d, DT_113);
    CHECK_FALSE(v.carta_segue());
    const std::size_t punti = v.rotta().size();
    m.passo(clic_113(420, 260), DT_113), avanti(2);
    CHECK(v.rotta().size() == punti + 1);
    m.passo(clic_113(420, 260), DT_113), avanti(2);
    for (const auto tipo : {ClicSchermo::Tipo::trascina, ClicSchermo::Tipo::rilascia}) {
        ComandiBanco g;
        g.clic = {tipo, 500, 300};
        m.passo(g, DT_113);
    }
    // le manette prese per l'impugnatura e trascinate
    m.passo(vista_113("console_s"), DT_113);
    const PuntoTela presa = punto_manetta(v.cockpit(), v.strumenti().manetta[0]), meta = punto_manetta(v.cockpit(), 0.6);
    const auto manetta = [&](ClicSchermo::Tipo tipo, const PuntoTela& p) {
        ComandiBanco g;
        g.clic = {tipo, p.x, p.y};
        m.passo(g, DT_113);
    };
    manetta(ClicSchermo::Tipo::sinistro, presa), manetta(ClicSchermo::Tipo::trascina, meta), manetta(ClicSchermo::Tipo::rilascia, meta);
    CHECK(v.strumenti().manetta[0] == doctest::Approx(0.6).epsilon(0.02));
    m.passo(vista_113("sensore"), DT_113);
    for (int k = 0; k < 10; ++k) m.passo(clic_113(96 + (k % 5) * 192, k < 5 ? 20 : 520), DT_113), avanti(2);
    m.passo(vista_113("frontale"), DT_113);
    const Rettangolo z = v.cockpit().zona("frontale", "mfd_s");
    for (int k = 0; k < 2; ++k) {
        ComandiBanco g;
        g.clic = {ClicSchermo::Tipo::ingrandisci, z.x + 80, z.y + 84};
        m.passo(g, DT_113);
    }
    REQUIRE(v.livello_ingrandimento() == 3);
    const int pagina = v.pagina_mfd(1);
    m.passo(clic_113(PIENO_ALTRO.x + (20 + 4 * 25 + 9) * 2, PIENO_ALTRO.y + 152 * 2), DT_113);   // PAG
    CHECK(v.pagina_mfd(1) != pagina);
    CHECK(v.livello_ingrandimento() == 3);
    avanti(60);
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT_113);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    if (const char* f = std::getenv("PRIZRAK_NASTRO_113")) m.registro().salva(f);   // il nastro della consegna
    ScenaReplay q(DATI_113, RegistroComandi::da_byte(m.registro().in_byte()));
    q.completa();
    q.salta(q.durata());
    q.completa();
    CHECK_FALSE(q.divergenza());
    CHECK(q.impronta() == m.registro().testa.impronta_finale);
}

TEST_CASE("cabina 113: le barre dei serbatoi della colonna MOTORI usano le capacità vere: piene a serbatoio pieno, meno al 90 %") {
    const Cockpit c(DATI_113);
    constexpr double PIENI[5] = {800, 2300, 2400, 2000, 1800};   // app/sistemi.cpp, dossier 09 §5.3
    const Rettangolo r = c.zona("frontale", "quadro_motori");
    StrumentiVolo base;
    base.carburante_kg = 9300;
    std::copy(PIENI, PIENI + 5, base.serbatoi_kg);
    const auto con = [&](int i, double kg) {
        StrumentiVolo s = base;
        s.serbatoi_kg[i] = kg;
        Tela t;
        t.riempi(blocco::NERI);
        c.disegna_zona(t, "quadro_motori", r, s);
        return t;
    };
    for (int i = 0; i < 5; ++i) {
        CAPTURE(i);
        const Tela pieno_ = con(i, PIENI[i]);
        CHECK(diversi_113(pieno_, con(i, PIENI[i] * 1.3), r) == 0);   // oltre il pieno non sale
        CHECK(diversi_113(pieno_, con(i, PIENI[i] * 0.9), r) > 0);
    }
}
