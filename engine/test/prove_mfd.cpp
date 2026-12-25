#include <cmath>
#include <numbers>
#include <string>

#include "difesa.hpp"
#include "disposizioni.hpp"
#include "doctest.h"
#include "grafica/cockpit.hpp"
#include "grafica/tela.hpp"
#include "scena_missione.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Le pagine degli MFD coi tasti e l'ingrandimento delle zone (nodo 7).
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr int VOLO_X = 160, MFD_S_X = 320, MFD_D_X = 480, MFD_Y = 372;   // zone volo, mfd_s e mfd_d della vista frontale

void clic(VoloProva& v, int x, int y, ClicSchermo::Tipo tipo = ClicSchermo::Tipo::sinistro) {
    ComandiBanco c;
    c.clic = {tipo, x, y};
    v.passo(c, DT);
}
void medio(VoloProva& v, int x, int y) { clic(v, x, y, ClicSchermo::Tipo::ingrandisci); }

// Il centro di un tasto d'MFD nella vista frontale: 0–4 sopra, 5–9 sotto
void tasto(VoloProva& v, int zona_x, int k) {
    const int i = k % 5;
    clic(v, zona_x + 20 + i * 25 + 9, MFD_Y + (k < 5 ? 16 : 152));
}
}  // namespace

TEST_CASE("cockpit: i tasti degli MFD e le zone ingrandibili secondo il telaio") {
    const Cockpit c(DATI);
    int m = -1, k = -1;
    // sul tasto e sulla sua etichetta sullo schermo
    REQUIRE(c.tasto_mfd("frontale", MFD_D_X + 20 + 9, MFD_Y + 16, m, k));
    CHECK(m == 1);
    CHECK(k == 0);
    REQUIRE(c.tasto_mfd("frontale", MFD_S_X + 20 + 4 * 25 + 9, MFD_Y + 28 + 5, m, k));
    CHECK(m == 0);
    CHECK(k == 4);
    REQUIRE(c.tasto_mfd("frontale", MFD_D_X + 20 + 2 * 25 + 9, MFD_Y + 152, m, k));
    CHECK(m == 1);
    CHECK(k == 7);
    const Rettangolo bassa = c.zona("basso", "mfd_d");
    REQUIRE(c.tasto_mfd("basso", bassa.x + 20 + 9, bassa.y + 16, m, k));
    CHECK(m == 1);
    CHECK(k == 0);
    // dentro lo schermo, tra i tasti e nelle viste senza MFD non c'è niente da premere
    CHECK_FALSE(c.tasto_mfd("frontale", MFD_D_X + 80, MFD_Y + 78, m, k));
    CHECK_FALSE(c.tasto_mfd("frontale", MFD_D_X + 2, MFD_Y + 16, m, k));
    CHECK_FALSE(c.tasto_mfd("alta", MFD_D_X + 29, MFD_Y + 16, m, k));
    // la vista sensore: cinque colonne larghe un quinto della tela, sopra e sotto
    REQUIRE(c.tasto_mfd("sensore", 96, 20, m, k));
    CHECK(m == 1);
    CHECK(k == 0);
    REQUIRE(c.tasto_mfd("sensore", 900, 520, m, k));
    CHECK(k == 9);
    CHECK_FALSE(c.tasto_mfd("sensore", 480, 228, m, k));
    // i livelli di [ingrandimento]
    CHECK(c.livello_massimo("frontale", "mfd_d") == 3);
    CHECK(c.livello_massimo("frontale", "mfd_s") == 3);
    CHECK(c.livello_massimo("frontale", "volo") == 2);
    CHECK(c.livello_massimo("frontale", "mondo") == 1);
    CHECK(c.livello_massimo("basso", "cloche") == 1);
    CHECK(c.livello_massimo("console_s", "radio") == 2);
    CHECK(c.livello_massimo("console_s", "mondo") == 1);
    CHECK(c.zona_ingrandibile("frontale", MFD_D_X + 80, MFD_Y + 88) == "mfd_d");
    CHECK(c.zona_ingrandibile("frontale", VOLO_X + 80, MFD_Y + 88) == "volo");
    CHECK(c.zona_ingrandibile("frontale", 80, MFD_Y + 88) == "quadro_motori");
    CHECK(c.zona_ingrandibile("frontale", 880, MFD_Y + 88) == "quadro_armi");
    CHECK(c.zona_ingrandibile("frontale", 480, 100).empty());
    CHECK(c.zona_ingrandibile("basso", c.zona("basso", "motori").x + 8, c.zona("basso", "motori").y + 8) == "motori");
    CHECK(c.zona_ingrandibile("console_d", c.zona("console_d", "navigazione_pnk").x + 100, c.zona("console_d", "navigazione_pnk").y + 40) == "navigazione_pnk");
    CHECK(c.zona_ingrandibile("sensore", 480, 228).empty());
}

TEST_CASE("mfd: i tasti scelgono le pagine, col clic e con la tastiera sull'MFD attivo") {
    VoloProva v(DATI);
    CHECK(v.pagina_mfd(0) == VoloProva::CART);
    CHECK(v.pagina_mfd(1) == VoloProva::TV);
    CHECK(v.mfd_attivo() == 1);
    // destro: PAG in ciclo, ARMI e TV, REG
    tasto(v, MFD_D_X, 9);
    CHECK(v.pagina_mfd(1) == VoloProva::ARMA);
    tasto(v, MFD_D_X, 4);   // TV dalla pagina ARMA
    CHECK(v.pagina_mfd(1) == VoloProva::TV);
    tasto(v, MFD_D_X, 4);   // ARMI dalla pagina TV
    CHECK(v.pagina_mfd(1) == VoloProva::ARMA);
    tasto(v, MFD_D_X, 9);
    CHECK(v.pagina_mfd(1) == VoloProva::LASER);
    tasto(v, MFD_D_X, 9);
    CHECK(v.pagina_mfd(1) == VoloProva::REG);
    tasto(v, MFD_D_X, 9);
    CHECK(v.pagina_mfd(1) == VoloProva::STAT);
    tasto(v, MFD_D_X, 9);
    CHECK(v.pagina_mfd(1) == VoloProva::TV);
    tasto(v, MFD_D_X, 5);   // REG dalla pagina TV
    CHECK(v.pagina_mfd(1) == VoloProva::REG);
    // sinistro: i tasti in alto vanno alla pagina; il clic lo fa attivo
    tasto(v, MFD_S_X, 2);
    CHECK(v.pagina_mfd(0) == VoloProva::PIAN);
    CHECK(v.mfd_attivo() == 0);
    tasto(v, MFD_S_X, 4);
    CHECK(v.pagina_mfd(0) == VoloProva::SAU);
    tasto(v, MFD_S_X, 3);
    CHECK(v.pagina_mfd(0) == VoloProva::RCS);
    tasto(v, MFD_S_X, 9);   // MENU, in ciclo
    CHECK(v.pagina_mfd(0) == VoloProva::SAU);
    tasto(v, MFD_S_X, 0);
    CHECK(v.pagina_mfd(0) == VoloProva::CART);
    // la scala della carta, dentro i suoi limiti
    CHECK(v.scala_carta_km() == 40.0);
    tasto(v, MFD_S_X, 7);
    tasto(v, MFD_S_X, 7);
    tasto(v, MFD_S_X, 7);
    CHECK(v.scala_carta_km() == 10.0);
    for (int i = 0; i < 4; ++i) tasto(v, MFD_S_X, 8);
    CHECK(v.scala_carta_km() == 80.0);
    // tastiera: i tasti dell'MFD attivo; M passa all'altro
    ComandiBanco c;
    c.mfd_tasto = 1;
    v.passo(c, DT);
    CHECK(v.pagina_mfd(0) == VoloProva::NAV);
    c = {};
    c.mfd_attivo = true;
    v.passo(c, DT);
    CHECK(v.mfd_attivo() == 1);
    c = {};
    c.mfd_tasto = 9;
    v.passo(c, DT);
    CHECK(v.pagina_mfd(1) == VoloProva::STAT);
    v.passo(c, DT);
    CHECK(v.pagina_mfd(1) == VoloProva::TV);
    // F6 è il sensore: l'immagine, anche se l'MFD era su un'altra pagina
    v.scegli_pagina(1, VoloProva::LASER);
    v.scegli_vista("sensore");
    CHECK(v.pagina_mfd(1) == VoloProva::TV);
}

TEST_CASE("mfd: un tasto che agisce sui sistemi è un comando come il suo tasto") {
    VoloProva v(DATI);
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, DT);
    c = {};
    for (int i = 0; i < 4 * 60 + 2; ++i) v.passo(c, DT);
    REQUIRE(v.torretta_fuori());
    // pagina TV: campo, asservimento, laser
    const int campo = v.torretta().campo();
    tasto(v, MFD_D_X, 1);
    CHECK(v.torretta().campo() != campo);
    tasto(v, MFD_D_X, 3);
    CHECK(v.laser_acceso());
    tasto(v, MFD_D_X, 3);
    CHECK_FALSE(v.laser_acceso());
    // ARMA: BAIA; LASER: DES
    v.scegli_pagina(1, VoloProva::ARMA);
    tasto(v, MFD_D_X, 1);
    CHECK(v.baie_in_moto());
    v.scegli_pagina(1, VoloProva::LASER);
    tasto(v, MFD_D_X, 4);
    CHECK(v.laser_acceso());
    // le etichette dicono lo stato: il tasto acceso è il terzo stato, il tenue quello che non funziona ancora
    const StrumentiVolo s = v.strumenti();
    CHECK(s.tasti_mfd_validi);
    CHECK(s.mfd_attivo == 1);
    CHECK(s.tasti_mfd[1][4].testo == "DES");
    CHECK(s.tasti_mfd[1][4].stato == 2);
    CHECK(s.tasti_mfd[1][0].stato == 1);   // C−: dalla 0.77 cambia il codice del laser
    CHECK(s.tasti_mfd[1][3].stato == 0);   // TEL: non ancora
    CHECK(s.tasti_mfd[1][9].testo == "PAG");
    CHECK(s.tasti_mfd[0][0].stato == 2);
    CHECK(s.tasti_mfd[0][4].stato == 1);
}

TEST_CASE("ingrandimento: 2× a pixel raddoppiati, pieno schermo, Esc torna indietro") {
    VoloProva v(DATI);
    Tela prima, dopo;
    v.disegna(prima, 0.0, {});
    CHECK_FALSE(v.ingrandita());
    // un clic sul mondo non ingrandisce
    medio(v, 480, 100);
    CHECK_FALSE(v.ingrandita());
    // MFD destro: finestra 320×336 centrata sulla zona, dentro lo schermo
    v.ingrandisci("mfd_d", MFD_D_X + 80, MFD_Y + 84);
    CHECK(v.livello_ingrandimento() == 2);
    const Rettangolo f = v.finestra_ingrandita();
    CHECK(f.w == 320);
    CHECK(f.h == 336);
    CHECK(f.x == 400);   // il centro dell'MFD meno 160, e in basso fino al bordo
    CHECK(f.y == 204);
    v.disegna(dopo, 0.0, {});
    // ogni pixel dello schermo dell'MFD raddoppiato, senza filtri
    const Rettangolo in = v.cockpit().interno("frontale", "mfd_d");
    int diversi = 0;
    for (int y = 0; y < in.h; ++y)
        for (int x = 0; x < in.w; ++x)
            for (int k = 0; k < 4; ++k) {
                const int fx = f.x + (in.x - MFD_D_X + x) * 2 + (k & 1), fy = f.y + (in.y - MFD_Y + y) * 2 + (k >> 1);
                if (dopo.at(fx, fy) != prima.at(in.x + x, in.y + y)) ++diversi;
            }
    CHECK(diversi == 0);
    // attorno si vede ancora il cockpit: l'MFD sinistro non è toccato
    const Rettangolo sin = v.cockpit().interno("frontale", "mfd_s");
    for (int y = 0; y < sin.h; y += 7)
        for (int x = 0; x < sin.w && sin.x + x < f.x - 1; x += 7) CHECK(dopo.at(sin.x + x, sin.y + y) == prima.at(sin.x + x, sin.y + y));
    // il mouse a sfera afferra l'immagine dov'è adesso
    const Rettangolo sf = v.area_sfera();
    CHECK(sf.w == 256);
    CHECK(sf.h == 180);
    CHECK(sf.x == f.x + (in.x - MFD_D_X) * 2);
    // i tasti rispondono dalla finestra: PAG è il decimo, in basso a destra
    clic(v, f.x + (20 + 4 * 25 + 9) * 2, f.y + 152 * 2);
    CHECK(v.pagina_mfd(1) == VoloProva::ARMA);
    CHECK(v.area_sfera().w == 0);
    v.scegli_pagina(1, VoloProva::TV);
    // di nuovo: pieno schermo. Non è una vista: F6 è un'altra cosa, e la vista resta quella
    medio(v, f.x + 10, f.y + 10);
    CHECK(v.livello_ingrandimento() == 3);
    CHECK(v.vista() == "frontale");
    CHECK(v.area_sfera().w == PIENO_IMMAGINE.w);   // l'immagine della TV, a tutto schermo, si afferra
    // i tasti ai bordi: PAG in basso a destra
    clic(v, mezzo_x(PIENO_GIU) + 256, mezzo_y(PIENO_GIU));
    CHECK(v.pagina_mfd(1) == VoloProva::ARMA);
    v.scegli_pagina(1, VoloProva::TV);
    medio(v, mezzo_x(PIENO_PAGINA), mezzo_y(PIENO_PAGINA));   // oltre non si va
    CHECK(v.livello_ingrandimento() == 3);
    // Esc: un livello per volta, tornando alla vista di prima
    ComandiBanco c;
    c.indietro = true;
    v.passo(c, DT);
    CHECK(v.livello_ingrandimento() == 2);
    CHECK(v.vista() == "frontale");
    v.passo(c, DT);
    CHECK(v.livello_ingrandimento() == 1);
    CHECK_FALSE(v.ingrandita());
    // G in volo non ingrandisce: solo la rotella
    c = {};
    c.ingrandisci = true;
    v.passo(c, DT);
    CHECK_FALSE(v.ingrandita());
    medio(v, MFD_D_X + 80, MFD_Y + 84);
    CHECK(v.zona_ingrandita() == "mfd_d");
    CHECK(v.livello_ingrandimento() == 2);
    // un tasto di vista chiude tutto
    c = {};
    c.vista = "alta";
    v.passo(c, DT);
    CHECK_FALSE(v.ingrandita());
}

TEST_CASE("ingrandimento: gli strumenti arrivano a 2×, le zone larghe attorno al clic, il sinistro alla carta") {
    VoloProva v(DATI);
    // gli strumenti di volo: livello massimo 2, restano lì
    medio(v, VOLO_X + 80, MFD_Y + 88);
    CHECK(v.zona_ingrandita() == "volo");
    medio(v, v.finestra_ingrandita().x + 20, v.finestra_ingrandita().y + 20);
    CHECK(v.livello_ingrandimento() == 2);
    CHECK(v.vista() == "frontale");
    // un'altra zona prende il posto della finestra
    medio(v, 720, MFD_Y + 88);
    CHECK(v.zona_ingrandita() == "minacce");
    // un clic dentro la finestra è suo: non apre la zona che copre
    medio(v, 760, 365);
    CHECK(v.zona_ingrandita() == "minacce");
    ComandiBanco c;
    c.indietro = true;
    v.passo(c, DT);
    // la palpebra non entra raddoppiata: se ne ingrandisce la metà attorno al clic, sempre dentro lo schermo
    medio(v, 760, 365);
    CHECK(v.zona_ingrandita() == "palpebra");
    CHECK(v.finestra_ingrandita().w == LARGHEZZA_TELA);
    CHECK(v.finestra_ingrandita().h == 24);
    Tela t;
    v.disegna(t, 0.0, {});
    // l'MFD sinistro: a pieno schermo la sua pagina coi suoi tasti, sempre, anche CART: non è la carta di F3
    v.passo(c, DT);
    v.scegli_pagina(0, VoloProva::NAV);
    v.ingrandisci("mfd_s", MFD_S_X + 80, MFD_Y + 84);
    v.ingrandisci("mfd_s", MFD_S_X + 80, MFD_Y + 84);
    CHECK(v.livello_ingrandimento() == 3);
    CHECK(v.vista() == "frontale");
    CHECK(v.mfd_attivo() == 0);
    v.disegna(t, 0.0, {});
    clic(v, 64 + 3 * 128, 20);   // RCS
    CHECK(v.pagina_mfd(0) == VoloProva::RCS);
    clic(v, 64, 20);             // CART
    CHECK(v.pagina_mfd(0) == VoloProva::CART);
    v.disegna(t, 0.0, {});
    clic(v, 64 + 128, 20);       // i tasti rispondono anche da qui
    CHECK(v.pagina_mfd(0) == VoloProva::NAV);
    // F3 è un'altra cosa: una vista, che chiude lo zoom, e lì non c'è un MFD da ingrandire
    ComandiBanco f3;
    f3.vista = "carta";
    v.passo(f3, DT);
    CHECK(v.vista() == "carta");
    CHECK_FALSE(v.ingrandita());
}

TEST_CASE("mfd: ogni pagina si disegna nell'MFD e, uguale ×4 e ×5, in F6 e a pieno schermo") {
    VoloProva v(DATI);
    v.imposta_rotta({{"1", 1000.0, 1000.0, 60.0}, {"PI", 2000.0, 9000.0, 300.0}}, 500.0);
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, DT);
    c = {};
    for (int i = 0; i < 300; ++i) v.passo(c, DT);
    const Rettangolo in = v.cockpit().interno("frontale", "mfd_d");
    const Rettangolo is = v.cockpit().interno("frontale", "mfd_s");
    // pagine diverse, immagini diverse, sempre nel fosforo del loro MFD
    Tela t[4];
    for (int p = VoloProva::ARMA; p <= VoloProva::REG; ++p) {
        v.scegli_pagina(1, p);
        v.disegna(t[p], 0.0, {});
        int accesi = 0;
        for (int y = 0; y < in.h; ++y)
            for (int x = 0; x < in.w; ++x) {
                const int col = t[p].at(in.x + x, in.y + y);
                CHECK(col >= blocco::AMBRA);
                CHECK(col < blocco::AMBRA + 8);
                if (col != blocco::AMBRA) ++accesi;
            }
        CHECK(accesi > 100);
    }
    Tela s[4];
    for (int p = VoloProva::NAV; p <= VoloProva::RCS; ++p) {
        v.scegli_pagina(0, p);
        v.disegna(s[p], 0.0, {});
        int accesi = 0;
        for (int y = 0; y < is.h; ++y)
            for (int x = 0; x < is.w; ++x) {
                const int col = s[p].at(is.x + x, is.y + y);
                CHECK(col >= blocco::HUD);
                CHECK(col < blocco::HUD + 8);
                if (col != blocco::HUD) ++accesi;
            }
        CHECK(accesi > 100);
    }
    auto diversi = [](const Tela& a, const Tela& b, const Rettangolo& r) {
        int n = 0;
        for (int y = 0; y < r.h; ++y)
            for (int x = 0; x < r.w; ++x) n += a.at(r.x + x, r.y + y) != b.at(r.x + x, r.y + y);
        return n;
    };
    CHECK(diversi(t[VoloProva::ARMA], t[VoloProva::LASER], in) > 50);
    CHECK(diversi(t[VoloProva::LASER], t[VoloProva::REG], in) > 50);
    CHECK(diversi(s[VoloProva::NAV], s[VoloProva::PIAN], is) > 50);
    CHECK(diversi(s[VoloProva::PIAN], s[VoloProva::RCS], is) > 50);
    // nella vista sensore la stessa pagina ×4, centrata nell'immagine
    v.scegli_vista("sensore");
    v.scegli_pagina(1, VoloProva::LASER);
    Tela piena;
    v.disegna(piena, 0.0, {});
    const auto errori = [&](const Tela& g, const Rettangolo& dove, int volte) {
        const int x0 = dove.x + (dove.w - in.w * volte) / 2, y0 = dove.y + (dove.h - in.h * volte) / 2;
        int n = 0;
        for (int y = 0; y < in.h; ++y)
            for (int x = 0; x < in.w; ++x)
                for (const int k : {0, volte - 1}) n += g.at(x0 + x * volte + k, y0 + y * volte + k) != t[VoloProva::LASER].at(in.x + x, in.y + y);
        return n;
    };
    CHECK(errori(piena, v.cockpit().zona("sensore", "immagine"), 4) == 0);
    // e a pieno schermo ×5 (1.11.0; era ×4), con l'altro MFD accanto a due volte
    v.scegli_vista("frontale");
    v.ingrandisci("mfd_d", MFD_D_X + 80, MFD_Y + 84);
    v.ingrandisci("mfd_d", MFD_D_X + 80, MFD_Y + 84);
    REQUIRE(v.livello_ingrandimento() == 3);
    v.disegna(piena, 0.0, {});
    CHECK(errori(piena, PIENO_PAGINA, 5) == 0);
}

TEST_CASE("mfd: AUTO accende il laser a T−12 e la bomba arriva guidata; il nastro segna gli eventi") {
    VoloProva v(DATI);
    REQUIRE(v.difesa());
    const DifesaAerea& d = *v.difesa();
    const Istanza* hpi = nullptr;
    for (const auto& e : d.elementi())
        if (e.nome == "HPI della sezione A") hpi = &d.istanze()[e.istanza];
    REQUIRE(hpi);
    // da più lontano che nella prova dello sgancio: dalla rotta alla caduta ci sono più di 12 s
    const double lat = 50.18 + 56.6 / 111320.0, lon = 10.10 + (-28.3 - 7500.0) / (111320.0 * std::cos(50.18 * std::numbers::pi / 180.0));
    v.imposta_partenza(lat, lon, 2200.0, 90.0);
    ComandiBanco c;
    c.volo.quota = true;
    c.torretta = true;
    v.passo(c, DT);
    hpi = nullptr;
    for (const auto& e : v.difesa()->elementi())
        if (e.nome == "HPI della sezione A") hpi = &v.difesa()->istanze()[e.istanza];
    v.punta_torretta_su(hpi->x, hpi->y, hpi->z);
    c = {};
    for (int i = 0; i < 4 * 60 + 2; ++i) v.passo(c, DT);
    REQUIRE(v.torretta_fuori());
    // AUTO dalla pagina LASER; il laser resta spento
    v.scegli_pagina(1, VoloProva::LASER);
    tasto(v, MFD_D_X, 2);
    CHECK(v.laser_auto());
    CHECK_FALSE(v.laser_acceso());
    CHECK(v.strumenti().tasti_mfd[1][2].stato == 2);
    c.baie = true;
    v.passo(c, DT);
    c = {};
    bool sganciata = false;
    for (int i = 0; i < 60 * 30 && !sganciata; ++i) {
        const auto sc = v.scarto_sgancio();
        c.sgancio = v.baie_aperte() && sc && *sc >= 0.0;
        v.passo(c, DT);
        sganciata = !v.bombe().empty();
    }
    REQUIRE(sganciata);
    c = {};
    c.baie = true;
    v.passo(c, DT);
    c = {};
    // con più di 12 s di caduta il laser aspetta; poi si accende e non prima
    v.passo(c, DT);
    REQUIRE(v.tempo_impatto());
    CHECK(*v.tempo_impatto() > 12.5);
    CHECK_FALSE(v.laser_acceso());
    double t_acceso = -1.0;
    for (int i = 0; i < 60 * 40 && !v.bombe().empty(); ++i) {
        v.passo(c, DT);
        if (t_acceso < 0.0 && v.laser_acceso()) {
            REQUIRE(v.tempo_impatto());
            t_acceso = *v.tempo_impatto();
        }
    }
    CHECK(v.bombe().empty());
    CHECK(t_acceso > 11.0);
    CHECK(t_acceso <= 12.0);
    // la bomba è arrivata guidata, e caduta l'ultima il laser si è spento da solo
    REQUIRE(!v.impatti().empty());
    CHECK(std::hypot(v.impatti().back()[0] - hpi->x, v.impatti().back()[1] - hpi->y) < 15.0);
    v.passo(c, DT);
    CHECK_FALSE(v.laser_acceso());
    CHECK_FALSE(v.tempo_impatto());
    // il nastro: sgancio e impatto segnati da soli, alle loro ore
    bool sgancio = false, impatto = false;
    for (const auto& s : v.segni()) {
        sgancio = sgancio || s.testo == "SGANCIO";
        impatto = impatto || s.testo == "IMPATTO";
    }
    CHECK(sgancio);
    CHECK(impatto);
    // un segno a mano; a nastro fermo non si segna e il tempo non corre
    v.scegli_pagina(1, VoloProva::REG);
    const std::size_t n = v.segni().size();
    tasto(v, MFD_D_X, 1);
    CHECK(v.segni().size() == n + 1);
    CHECK(v.segni().back().testo == "SEGNO");
    tasto(v, MFD_D_X, 0);
    CHECK_FALSE(v.nastro_acceso());
    const double fermo = v.nastro();
    for (int i = 0; i < 30; ++i) v.passo(c, DT);
    CHECK(v.nastro() == fermo);
    tasto(v, MFD_D_X, 1);
    CHECK(v.segni().size() == n + 1);
}

TEST_CASE("mfd: la rotta passata va sul piano e sul nastro") {
    VoloProva v(DATI);
    const auto& s = v.aereo().stato();
    v.imposta_rotta({{"A", s.x, s.y + 300.0, 2.0}, {"B", s.x, s.y + 90000.0, 400.0}}, 1000.0);
    ComandiBanco c;
    v.passo(c, DT);
    CHECK(v.prossimo_punto() == 1);
    REQUIRE(v.punti_passati().size() == 2);
    CHECK(v.punti_passati()[0] >= 0.0);
    CHECK(v.punti_passati()[1] < 0.0);
    REQUIRE(!v.segni().empty());
    CHECK(v.segni().back().testo == "PR A");
}

TEST_CASE("mfd: pagine e ingrandimento non toccano la simulazione") {
    // stessi comandi di volo, una delle due sfoglia pagine e ingrandisce: la stessa impronta
    VoloProva a(DATI), b(DATI);
    Tela t;
    for (int i = 0; i < 240; ++i) {
        ComandiBanco c;
        c.volo.dir_x = i < 60 ? 1 : 0;
        ComandiBanco d = c;
        if (i % 20 == 3) d.mfd_tasto = 9;
        if (i % 40 == 7) d.mfd_attivo = true;
        if (i == 50) d.clic = {ClicSchermo::Tipo::ingrandisci, 560, 456};
        if (i == 90) d.clic = {ClicSchermo::Tipo::ingrandisci, 560, 456};
        if (i == 120) d.indietro = true;
        if (i == 150) d.clic = {ClicSchermo::Tipo::ingrandisci, 240, 460};
        if (i == 170) d.indietro = true;
        a.passo(c, DT);
        b.passo(d, DT);
        if (i % 30 == 0) b.disegna(t, 0.5, {});
    }
    CHECK(a.impronta() == b.impronta());
}

TEST_CASE("missione: in volo Esc richiude la zona ingrandita, e senza zone apre la pausa, che ferma tutto") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    CHECK_FALSE(m.ingrandita());   // sul briefing Esc esce
    ComandiBanco c;
    c.conferma = true;
    m.passo(c, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    CHECK(m.ingrandita());         // in volo non esce mai di colpo
    c = {};
    c.clic = {ClicSchermo::Tipo::ingrandisci, 560, 456};
    m.passo(c, DT);
    CHECK(m.volo().ingrandita());
    c = {};
    c.indietro = true;
    m.passo(c, DT);
    CHECK_FALSE(m.volo().ingrandita());
    CHECK_FALSE(m.in_pausa());
    // la pausa: il volo non fa passi, il nastro non cresce
    m.passo(c, DT);
    REQUIRE(m.in_pausa());
    const auto passi = m.volo().passi();
    const auto nastro = m.registro().passi();
    const auto impronta = m.impronta();
    ComandiBanco cloche;
    cloche.volo.dir_x = 1;
    for (int i = 0; i < 300; ++i) m.passo(cloche, DT);
    CHECK(m.volo().passi() == passi);
    CHECK(m.registro().passi() == nastro);
    CHECK(m.impronta() == impronta);
    CHECK_FALSE(m.tono_morse());
    // da lì si aprono le opzioni, e si torna alla pausa
    ComandiBanco o;
    o.opzioni = true;
    m.passo(o, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::opzioni);
    m.passo(c, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    CHECK(m.in_pausa());
    // riprende col tasto P come con Esc
    ComandiBanco p;
    p.pausa = true;
    m.passo(p, DT);
    CHECK_FALSE(m.in_pausa());
    m.passo({}, DT);
    CHECK(m.volo().passi() == passi + 1);
    // CHIUDI IL VOLO porta al debriefing; ESCI lo chiede al programma
    m.passo(p, DT);
    REQUIRE(m.in_pausa());
    ComandiBanco clic;
    clic.clic = {ClicSchermo::Tipo::sinistro, mezzo_x(pausa::riga(2)), mezzo_y(pausa::riga(2))};
    m.passo(clic, DT);
    CHECK(m.fase() == ScenaMissione::Fase::debriefing);
    ScenaMissione e(DATI, DATI + "/missioni/porta_aperta.toml");
    ComandiBanco v;
    v.conferma = true;
    e.passo(v, DT);
    e.passo(p, DT);
    clic.clic.y = mezzo_y(pausa::riga(3));
    e.passo(clic, DT);
    CHECK(e.chiede_uscita());
}

TEST_CASE("volo: l'aiuto dei tasti degli MFD, col puntatore fermo") {
    VoloProva v(DATI);
    Tela senza, con;
    v.disegna(senza, 0.5, {});
    // ogni tasto che ha un'etichetta, in ogni pagina di ogni MFD, ha il suo aiuto, e dice se è nel gioco; gli altri no
    int nel_gioco = 0, non_ancora = 0;
    for (int mfd = 0; mfd < 2; ++mfd)
        for (int pagina = 0; pagina < 5; ++pagina) {
            v.scegli_pagina(mfd, pagina);
            for (int tasto = 0; tasto < 10; ++tasto) {
                CAPTURE(mfd);
                CAPTURE(pagina);
                CAPTURE(tasto);
                const std::string a = v.aiuto(mfd, tasto);
                const bool ha_etichetta = !v.strumenti().tasti_mfd[mfd][static_cast<std::size_t>(tasto)].testo.empty();
                CHECK(a.empty() != ha_etichetta);
                if (a.empty()) continue;
                if (a.find("NON C'È ANCORA") != std::string::npos) ++non_ancora;
                else {
                    ++nel_gioco;
                    CHECK(a.find(" · TASTO " + std::to_string((tasto + 1) % 10)) != std::string::npos);   // come si preme
                }
            }
        }
    CHECK(nel_gioco > 20);
    CHECK(non_ancora >= 4);   // dalla 0.76 la pagina ARMA non ne ha più: restano C−, C+ e TEL del LASER, RIAV del REG
    v.scegli_pagina(0, VoloProva::CART);
    v.scegli_pagina(1, VoloProva::TV);
    // l'MFD attivo è il destro: il tasto dell'altro va preso dopo M
    CHECK(v.aiuto(1, 3).find("LAS") == 0);
    CHECK(v.aiuto(1, 3).find("DOPO M") == std::string::npos);
    CHECK(v.aiuto(0, 1).find("DOPO M") != std::string::npos);

    // il tasto LAS sul cockpit frontale, dal rettangolo dell'MFD destro: prima del mezzo secondo niente, dopo l'aiuto
    const Rettangolo z = v.cockpit().zona("frontale", "mfd_d");
    const int x = z.x + 20 + 3 * 25 + 9, y = z.y + 16;
    v.puntatore({x, y, VoloProva::AIUTO_DOPO_S - 0.1});
    CHECK(v.aiuto_al_puntatore().empty());
    v.puntatore({x, y, VoloProva::AIUTO_DOPO_S + 0.1});
    CHECK(v.aiuto_al_puntatore().find("LAS") == 0);
    v.disegna(con, 0.5, {});
    int diversi = 0;
    for (int yy = 0; yy < ALTEZZA_TELA; ++yy)
        for (int xx = 0; xx < LARGHEZZA_TELA; ++xx) diversi += senza.at(xx, yy) != con.at(xx, yy);
    CHECK(diversi > 200);
    // l'aiuto dice lo stesso tasto che il clic premerebbe: quel punto, cliccato, accende il laser
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, 1.0 / 60.0);
    for (int i = 0; i < 300; ++i) v.passo({}, 1.0 / 60.0);
    c = {};
    c.clic = {ClicSchermo::Tipo::sinistro, x, y};
    v.passo(c, 1.0 / 60.0);
    CHECK(v.laser_acceso());
    // fuori dai tasti, fuori dalla tela, o mentre il mouse tiene la torretta: niente
    v.puntatore({5, 5, 9.0});
    CHECK(v.aiuto_al_puntatore().empty());
    v.puntatore({-1, -1, 9.0});
    CHECK(v.aiuto_al_puntatore().empty());
    // il puntatore non entra nella simulazione
    VoloProva a(DATI), b(DATI);
    b.puntatore({x, y, 9.0});
    for (int i = 0; i < 120; ++i) {
        a.passo({}, 1.0 / 60.0);
        b.passo({}, 1.0 / 60.0);
        if (i % 30 == 0) b.disegna(con, 0.5, {});
    }
    CHECK(a.impronta() == b.impronta());
}

TEST_CASE("volo: appena uscita la torretta guarda avanti e 20° in basso, finché non la si comanda") {
    constexpr double DT = 1.0 / 60.0;
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 300.0, 100.0);
    CHECK_FALSE(v.guarda_avanti());
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, DT);
    CHECK(v.guarda_avanti());
    const auto dopo = [&](int n, const ComandiBanco& k = {}) {
        for (int i = 0; i < n; ++i) v.passo(k, DT);
    };
    dopo(5 * 60);
    REQUIRE(v.torretta_fuori());
    // dritta, 20° in basso, e non ha agganciato il terreno; dentro la zona che le baie aperte coprono
    CHECK(v.torretta().limiti().el_riposo == doctest::Approx(-20.0));
    CHECK(v.torretta().az() == doctest::Approx(0.0).epsilon(0.001));
    CHECK(v.torretta().el() == doctest::Approx(-20.0).epsilon(0.001));
    ComandiBanco ba;
    ba.baie = true;
    v.passo(ba, DT);
    CHECK(v.mascherata());
    v.passo(ba, DT);
    CHECK_FALSE(v.punto_stabilizzato());
    // resta lì: anche se davanti sale il terreno, non si appiccica a guardarlo passare
    dopo(10 * 60);
    CHECK(v.guarda_avanti());
    CHECK(v.torretta().el() == doctest::Approx(-20.0).epsilon(0.001));
    // il primo comando le lascia il passo; lasciato il comando resta ferma lì; si stabilizza sul terreno solo agganciandola
    ComandiBanco giu;
    giu.brandeggio.dir_y = -1;
    dopo(4 * 60, giu);
    CHECK_FALSE(v.guarda_avanti());
    CHECK(v.torretta().el() < -3.0);
    dopo(6 * 60, giu);
    dopo(2);
    CHECK_FALSE(v.punto_stabilizzato());
    ComandiBanco agg;
    agg.aggancio = true;
    v.passo(agg, DT);
    REQUIRE(v.punto_stabilizzato());
    // SERV (A) la riporta a riposo, con il servo, ai suoi 15°/s
    ComandiBanco a;
    a.asservire = true;
    v.passo(a, DT);
    CHECK(v.guarda_avanti());
    CHECK_FALSE(v.punto_stabilizzato());
    dopo(12 * 60);
    CHECK(v.torretta().el() == doctest::Approx(-20.0).epsilon(0.001));
    // dentro e di nuovo fuori: di nuovo a riposo, anche se l'avevo puntata altrove
    dopo(1, giu);
    dopo(120, giu);
    c = {};
    c.torretta = true;
    v.passo(c, DT);   // dentro
    dopo(5 * 60);
    v.passo(c, DT);   // fuori
    CHECK(v.guarda_avanti());
    dopo(8 * 60);
    CHECK(v.torretta().el() == doctest::Approx(-20.0).epsilon(0.001));
    // puntarla su un punto (il comando del pilota di prova) la toglie dal riposo
    v.punta_torretta_su(v.aereo().stato().x + 5000.0, v.aereo().stato().y, v.terreno().quota(v.aereo().stato().x + 5000.0, v.aereo().stato().y));
    CHECK_FALSE(v.guarda_avanti());
}

TEST_CASE("cockpit: i pulsanti degli MFD sono lisci, la funzione la dice la legenda sullo schermo") {
    VoloProva v(DATI);
    Tela a, b;
    v.disegna(a, 0.5, {});
    const Rettangolo z = v.cockpit().zona("frontale", "mfd_d");
    // cambiando pagina il pulsante non cambia; cambia la legenda sullo schermo
    v.scegli_pagina(1, VoloProva::ARMA);
    v.disegna(b, 0.5, {});
    const int primo_giu = z.x + 16 + 4, y_giu = z.y + 146, sy = z.y + 28 + 101;
    int pulsante = 0, legenda = 0;
    for (int y = 0; y < 12; ++y)
        for (int x = 0; x < 18; ++x) pulsante += a.at(primo_giu + x, y_giu + y) != b.at(primo_giu + x, y_giu + y);
    for (int y = 0; y < 11; ++y)
        for (int x = 0; x < 18; ++x) legenda += a.at(primo_giu + x, sy + y) != b.at(primo_giu + x, sy + y);
    CHECK(pulsante == 0);
    CHECK(legenda > 4);
}

TEST_CASE("torretta: lasciata la mano resta ferma dove l'ho messa, volando; agganciata segue il punto; INS e il comando la sganciano") {
    VoloProva v(DATI);
    v.imposta_partenza(50.6, 9.9, 2500.0, 90.0);
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
    REQUIRE(v.torretta_fuori());
    ComandiBanco giu;
    giu.brandeggio.dir_y = -1;
    for (int i = 0; i < 90; ++i) v.passo(giu, DT);
    for (int i = 0; i < 60; ++i) v.passo({}, DT);
    const double az = v.torretta().az(), el = v.torretta().el();
    CHECK(el < -20.0);
    // un minuto di volo, 14 km: non si muove di un capello, e non arriva al limite
    for (int i = 0; i < 60 * 60; ++i) v.passo({}, DT);
    CHECK(v.torretta().az() == doctest::Approx(az).epsilon(1e-6));
    CHECK(v.torretta().el() == doctest::Approx(el).epsilon(1e-6));
    CHECK_FALSE(v.torretta().al_limite());
    CHECK_FALSE(v.punto_stabilizzato());
    // aggancio dal tasto INS della pagina TV: ora segue il punto, volando
    REQUIRE(v.mfd_attivo() == 1);
    ComandiBanco ins;
    ins.mfd_tasto = 7;
    v.passo(ins, DT);
    REQUIRE(v.punto_stabilizzato());
    Tela t;
    v.disegna(t, 0.5, {});
    CHECK(v.strumenti().tasti_mfd[1][7].testo == "INS");
    const auto p = *v.punto_stabilizzato();
    for (int i = 0; i < 60 * 3; ++i) v.passo({}, DT);
    CHECK(v.torretta().el() < el - 0.5);
    REQUIRE(v.punto_guardato());
    CHECK(std::hypot((*v.punto_guardato())[0] - p[0], (*v.punto_guardato())[1] - p[1]) < 30.0);
    // due tocchi di INS: libera, ferma dove guarda
    v.passo(ins, DT);
    v.passo(ins, DT);
    CHECK_FALSE(v.punto_stabilizzato());
    for (int i = 0; i < 30; ++i) v.passo({}, DT);
    const double el2 = v.torretta().el();
    for (int i = 0; i < 60 * 10; ++i) v.passo({}, DT);
    CHECK(v.torretta().el() == doctest::Approx(el2).epsilon(1e-6));
    // agganciata il comando non la sgancia: corregge il punto, piano
    ComandiBanco ag;
    ag.aggancio = true;
    v.passo(ag, DT);
    REQUIRE(v.punto_stabilizzato());
    const auto prima = *v.punto_stabilizzato();
    for (int i = 0; i < 30; ++i) v.passo(giu, DT);
    REQUIRE(v.punto_stabilizzato());
    CHECK(std::hypot((*v.punto_stabilizzato())[0] - prima[0], (*v.punto_stabilizzato())[1] - prima[1]) > 0.0);
}

TEST_CASE("carte: CART e PIAN si spostano coi tasti e col destro, e tornano al centro") {
    VoloProva v(DATI);
    v.imposta_partenza(50.6, 9.9, 2500.0, 90.0);
    const auto& s = v.aereo().stato();
    v.imposta_rotta({{"A", s.x + 20000.0, s.y, -1.0, 1}, {"B", s.x + 40000.0, s.y + 10000.0, -1.0, 1}}, 2000.0);
    ComandiBanco m;
    m.mfd_attivo = true;
    v.passo(m, DT);
    if (v.mfd_attivo() != 0) v.passo(m, DT);
    REQUIRE(v.mfd_attivo() == 0);
    const auto premi = [&](int n) {
        ComandiBanco c;
        c.mfd_tasto = n;
        v.passo(c, DT);
    };
    Tela t;
    const auto etichetta = [&](int k) {
        v.disegna(t, 0.5, {});
        return v.strumenti().tasti_mfd[0][static_cast<std::size_t>(k)].testo;
    };
    // CART: SPO, le quattro direzioni, FIN; la carta resta; CEN la riporta
    premi(VoloProva::CART);
    CHECK(etichetta(6) == "SPO");
    premi(6);
    REQUIRE(v.carta_in_spostamento());
    CHECK(etichetta(5) == "OVE");
    CHECK(etichetta(9) == "FIN");
    premi(6);   // est
    premi(7);   // nord
    CHECK(v.carta_spostata()[0] > 0.0);
    CHECK(v.carta_spostata()[1] > 0.0);
    premi(9);
    CHECK_FALSE(v.carta_in_spostamento());
    CHECK(etichetta(6) == "CEN");
    v.disegna(t, 0.5, {});
    premi(6);
    CHECK(v.carta_spostata()[0] == 0.0);
    CHECK(etichetta(6) == "SPO");
    // il destro tenuto sopra la pagina: area_carta la comprende, e la carta segue il mouse
    CHECK(v.area_carta().w > 0);
    ComandiBanco tr;
    tr.carta_dx = 10;
    v.passo(tr, DT);
    CHECK(v.carta_spostata()[0] < 0.0);
    premi(6);
    // PIAN: anche a tutto il tragitto, senza ingrandire
    premi(VoloProva::PIAN);
    double cx0, cy0, sc0, cx1, cy1, sc1;
    v.griglia_piano(cx0, cy0, sc0);
    CHECK(etichetta(8) == "SPO");
    premi(8);
    REQUIRE(v.carta_in_spostamento());
    premi(6);
    premi(7);
    premi(9);
    v.griglia_piano(cx1, cy1, sc1);
    CHECK(cx1 > cx0 + 1000.0);
    CHECK(cy1 > cy0 + 1000.0);
    CHECK(etichetta(8) == "CEN");
    premi(8);
    CHECK_FALSE(v.piano_spostato());
    v.griglia_piano(cx1, cy1, sc1);
    CHECK(cx1 == doctest::Approx(cx0).epsilon(0.05));
    ComandiBanco tp;
    tp.carta_dx = 15;
    v.passo(tp, DT);
    CHECK(v.piano_spostato());
}

TEST_CASE("targeting: la lista si filtra, VAI asserve con l'errore della lista, INS aggancia, e si identifica solo se la TV ce la fa") {
    VoloProva v(DATI);
    const auto indice = [&](const std::string& nome) {
        const auto& l = v.lista_bersagli();
        for (int i = 0; i < static_cast<int>(l.size()); ++i)
            if (l[static_cast<std::size_t>(i)].nome == nome) return i;
        return -1;
    };
    const int ann = indice("Giessen Annerod");
    REQUIRE(ann >= 0);
    const auto b = v.lista_bersagli()[static_cast<std::size_t>(ann)];
    CHECK(b.conf == "M");
    const double errore = std::hypot(b.err_x, b.err_y);
    CHECK(errore > 0.0);
    CHECK(errore <= 150.0);
    // da 4 km, da 2500 m di quota sul punto
    const double sx = b.x - 4000.0, sy = b.y;
    v.aereo_prova().inizia(sx, sy, v.terreno().quota(b.x, b.y) + 2500.0, 90.0, 236.0, 4650.0);
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
    REQUIRE(v.torretta_fuori());
    REQUIRE(v.mfd_attivo() == 1);
    const auto premi = [&](int n) {
        ComandiBanco k;
        k.mfd_tasto = n;
        v.passo(k, DT);
    };
    // dalla pagina TV alla lista; il filtro SAM lascia solo SAM, e l'ordine è per distanza
    v.scegli_pagina(1, VoloProva::TV);
    premi(6);
    REQUIRE(v.pagina_mfd(1) == VoloProva::BERS);
    premi(0);
    REQUIRE(v.filtro_lista() == VoloProva::FILTRO_SAM);
    const auto vista = v.vista_lista();
    REQUIRE_FALSE(vista.empty());
    double prima = -1.0;
    for (const int i : vista) {
        const auto& x = v.lista_bersagli()[static_cast<std::size_t>(i)];
        CHECK(x.tipo == Luogo::Tipo::sam);
        const double d = std::hypot(x.x - v.aereo().stato().x, x.y - v.aereo().stato().y);
        CHECK(d >= prima);
        prima = d;
    }
    // il più vicino è lui: SU e GIU girano, VAI asserve
    premi(2);
    CHECK(v.bersaglio_scelto() == vista[0]);
    CHECK(vista[0] == ann);
    Tela t;
    v.disegna(t, 0.5, {});
    premi(3);
    CHECK(v.torretta_asservita());
    CHECK_FALSE(v.punto_stabilizzato());
    CHECK(v.stato_torretta() == "ASSERV");
    CHECK(v.pagina_mfd(1) == VoloProva::TV);
    for (int i = 0; i < 60 * 3; ++i) v.passo({}, DT);
    // guarda dove dice la lista, non dove sta davvero: l'errore resta
    const auto g = v.punto_guardato();
    REQUIRE(g);
    MESSAGE("errore della lista ", errore, " m; la linea di mira cade a ", std::hypot((*g)[0] - b.x, (*g)[1] - b.y), " m dal bersaglio");
    CHECK(std::hypot((*g)[0] - (b.x + b.err_x), (*g)[1] - (b.y + b.err_y)) < 60.0);
    // asservita non c'è consenso: l'obiettivo vuole l'aggancio
    CHECK_FALSE(v.situazione_attacco().obiettivo);
    // l'area tiene il terreno e non dà nomi: senza correggere, niente identificazione
    ComandiBanco ag;
    ag.aggancio = true;
    v.passo(ag, DT);
    REQUIRE(v.punto_stabilizzato());
    CHECK_FALSE(v.torretta_asservita());
    CHECK(v.insegue() == VoloProva::Insegue::area);
    for (int i = 0; i < 40; ++i) v.passo({}, DT);
    CHECK(v.identificazione().stato == VoloProva::Identificazione::Stato::terreno);
    CHECK(v.testo_identificazione() == "SOLO TERRENO");
    v.disegna(t, 0.5, {});
    // due tocchi: sganciata non resta niente
    for (int i = 0; i < 40; ++i) v.passo({}, DT);
    v.passo(ag, DT);
    v.passo(ag, DT);
    CHECK(v.identificazione().stato == VoloProva::Identificazione::Stato::nessuna);
    CHECK(v.testo_identificazione().empty());
    CHECK_FALSE(v.punto_stabilizzato());
}

TEST_CASE("inseguimento: il punto vuole l'oggetto nella finestra, abbastanza grande e con contrasto; solo lui dà il nome") {
    VoloProva v(DATI);
    REQUIRE(v.difesa());
    const Istanza* hpi = nullptr;
    for (const auto& e : v.difesa()->elementi())
        if (e.nome == "HPI della sezione A") hpi = &v.difesa()->istanze()[e.istanza];
    REQUIRE(hpi);
    const double x = hpi->x, y = hpi->y, z = hpi->z;
    // verso il sito, 5 km prima, alti quanto basta
    v.aereo_prova().inizia(x - 5000.0, y, z + 2000.0, 90.0, 200.0, 4650.0);
    ComandiBanco fuori;
    fuori.torretta = true;
    v.passo(fuori, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
    REQUIRE(v.torretta_fuori());
    ComandiBanco ag;
    ag.aggancio = true;
    const auto tocco = [&] {
        for (int i = 0; i < 40; ++i) v.passo({}, DT);
        v.passo(ag, DT);
    };
    // lontano dall'oggetto: si resta in area, e lo dice
    v.punta_torretta_su(x + 400.0, y + 400.0, z);
    tocco();
    CHECK(v.insegue() == VoloProva::Insegue::area);
    tocco();
    CHECK(v.insegue() == VoloProva::Insegue::area);
    CHECK_FALSE(v.oggetto_inseguito());
    CHECK(v.registro().back().testo.find("NIENTE") != std::string::npos);
    // sull'oggetto ma al campo largo è troppo piccolo: da 5 km 8 m sono 3 righe su 400 a 16°
    ComandiBanco largo;
    largo.campo_largo = true;
    v.passo(largo, DT);
    v.passo(largo, DT);
    v.punta_torretta_su(x, y, z);
    tocco();
    tocco();
    CHECK(v.insegue() == VoloProva::Insegue::area);
    CHECK(v.registro().back().testo.find("PICCOLO") != std::string::npos);
    // al campo stretto il punto prende, sull'oggetto vero, e il nome viene
    ComandiBanco stretto;
    stretto.campo_stretto = true;
    v.passo(stretto, DT);
    v.passo(stretto, DT);
    tocco();
    REQUIRE(v.insegue() == VoloProva::Insegue::punto);
    CHECK(v.oggetto_inseguito());
    CHECK(std::hypot((*v.punto_stabilizzato())[0] - x, (*v.punto_stabilizzato())[1] - y) < 1.0);
    CHECK(v.stato_torretta() == "PUNTO");
    for (int i = 0; i < 40; ++i) v.passo({}, DT);
    CHECK(v.testo_identificazione() == "HPI della sezione A");
    // un altro tocco torna in area e il nome se ne va
    tocco();
    CHECK(v.insegue() == VoloProva::Insegue::area);
    CHECK_FALSE(v.oggetto_inseguito());
    for (int i = 0; i < 40; ++i) v.passo({}, DT);
    CHECK(v.testo_identificazione() == "SOLO TERRENO");
    Tela t;
    v.disegna(t, 0.5, {});
}

TEST_CASE("inseguimento: nascosta per più di 8 s la memoria finisce, e la torretta torna asservita") {
    VoloProva v(DATI);
    const auto& s = v.aereo().stato();
    v.aereo_prova().inizia(s.x, s.y, s.z + 2000.0, 90.0, 220.0, 4650.0);
    ComandiBanco fuori;
    fuori.torretta = true;
    v.passo(fuori, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
    // agganciata avanti, a −20°; le baie coprono da 0 a −35°
    for (int i = 0; i < 60; ++i) v.passo({}, DT);
    ComandiBanco ag;
    ag.aggancio = true;
    v.passo(ag, DT);
    REQUIRE(v.punto_stabilizzato());
    ComandiBanco baie;
    baie.baie = true;
    v.passo(baie, DT);
    for (int i = 0; i < 60 * 5 && !v.in_memoria(); ++i) v.passo({}, DT);
    if (v.mascherata()) {
        CHECK(v.in_memoria());
        CHECK(v.stato_torretta() == "MASCHERATA");
        bool finita = false;
        for (int i = 0; i < 60 * 12 && !finita; ++i) {
            v.passo({}, DT);
            finita = !v.punto_stabilizzato();
        }
        CHECK(finita);
        CHECK(v.torretta_asservita());
    }
}

TEST_CASE("targeting: i punti segnati vanno nella lista e sulle carte; la foto c'è solo dei siti noti; PageDown e Insert scelgono e asservono") {
    VoloProva v(DATI);
    const auto& s = v.aereo().stato();
    v.aereo_prova().inizia(s.x, s.y, s.z + 1500.0, 90.0, 220.0, 4650.0);
    ComandiBanco fuori;
    fuori.torretta = true;
    v.passo(fuori, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
    for (int i = 0; i < 60; ++i) v.passo({}, DT);
    const std::size_t prima = v.lista_bersagli().size();
    ComandiBanco segna;
    segna.segna_punto = true;
    v.passo(segna, DT);
    REQUIRE(v.annotazioni().size() == 1);
    CHECK(v.annotazioni()[0].genere == Annotazione::Genere::punto);
    REQUIRE(v.lista_bersagli().size() == prima + 1);
    CHECK(v.lista_bersagli().back().nome == "S1");
    CHECK(v.lista_bersagli().back().segnato);
    // il filtro SEGNATI ha solo lui, e gli altri filtri no
    while (v.filtro_lista() != VoloProva::FILTRO_SEGNATI) v.cambia_filtro();
    REQUIRE(v.vista_lista().size() == 1);
    while (v.filtro_lista() != VoloProva::FILTRO_BASI) v.cambia_filtro();
    for (const int i : v.vista_lista()) CHECK_FALSE(v.lista_bersagli()[static_cast<std::size_t>(i)].segnato);
    // scegliere e asservire senza guardare giù
    ComandiBanco dopo;
    dopo.bersaglio = 1;
    v.passo(dopo, DT);
    CHECK(v.bersaglio_scelto() >= 0);
    ComandiBanco vai;
    vai.bersaglio_vai = true;
    v.passo(vai, DT);
    CHECK(v.torretta_asservita());
    // la pagina FOTO, per una voce con sito noto e per una senza
    Tela t;
    v.scegli_pagina(1, VoloProva::FOTO);
    v.disegna(t, 0.5, {});
    while (v.filtro_lista() != VoloProva::FILTRO_SEGNATI) v.cambia_filtro();
    v.scorri_lista(1);
    v.disegna(t, 0.5, {});
    CHECK(v.pagina_mfd(1) == VoloProva::FOTO);
}

TEST_CASE("colonne: marciano lungo la strada in fila, una bomba le ferma e rompe chi è vicino, e da sole non cambiano l'impronta") {
    const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    Colonne c(DATI, t, 1986);
    REQUIRE(c.colonne().size() == 8);
    REQUIRE(c.mezzi().size() == c.istanze().size());
    CHECK(c.impronta() == 0);
    const auto& col = c.colonne()[0];
    const auto testa = [&] { return c.istanze()[static_cast<std::size_t>(col.primo)]; };
    // a t = 0 la testa è al primo punto; poi va alla sua velocità, e i mezzi restano in fila
    CHECK(std::hypot(testa().x - col.punti[0][0], testa().y - col.punti[0][1]) < 1.0);
    c.aggiorna(600.0);
    double fatta = std::hypot(testa().x - col.punti[0][0], testa().y - col.punti[0][1]);
    CHECK(fatta > 500.0);
    CHECK(std::hypot(c.mezzi()[static_cast<std::size_t>(col.primo)].vx, c.mezzi()[static_cast<std::size_t>(col.primo)].vy) == doctest::Approx(col.v_m_s).epsilon(0.01));
    const auto& a = c.istanze()[static_cast<std::size_t>(col.primo + 1)];
    CHECK(std::hypot(testa().x - a.x, testa().y - a.y) < col.intervallo_m * 1.05);
    // in fondo alla strada si fermano
    c.aggiorna(1e6);
    CHECK(c.mezzi()[static_cast<std::size_t>(col.primo)].vx == 0.0);
    CHECK(std::hypot(testa().x - col.punti.back()[0], testa().y - col.punti.back()[1]) < 1.0);
    // una bomba a 3 m dal terzo mezzo: lui fuori uso, la colonna ferma
    c.aggiorna(600.0);
    const std::size_t k = static_cast<std::size_t>(col.primo + 2);
    const Istanza dov = c.istanze()[k];
    const auto esiti = c.colpo(dov.x + 3.0, dov.y, dov.z, "scoppio");
    CHECK_FALSE(esiti.empty());
    CHECK(c.mezzi()[k].distrutto);
    CHECK(c.istanze()[k].relitto);
    CHECK(c.impronta() != 0);
    const auto fermo = testa();
    c.aggiorna(700.0);
    CHECK(testa().x == doctest::Approx(fermo.x));
    CHECK(c.colonne()[0].ferma_a_m >= 0.0);
    // le altre colonne, lontane, vanno avanti
    CHECK(c.colonne()[5].ferma_a_m < 0.0);
}

TEST_CASE("inseguimento: il punto segue un mezzo in marcia, e una KAB sganciata sul consenso lo prende") {
    VoloProva v(DATI);
    REQUIRE(v.colonne());
    // uno dei casi della griglia del README: la seconda colonna, il sesto mezzo, 2500 m, da 9 km
    const auto& col = v.colonne()->colonne()[1];
    const int m = col.primo + 5;
    for (int i = 0; i < 200 * 60; ++i) {
        v.passo({}, DT);
        const Istanza& q = v.colonne()->istanze()[static_cast<std::size_t>(m)];
        v.aereo_prova().inizia(q.x - 30000.0, q.y, q.z + 6000.0, 90.0, 200.0, 4650.0);
    }
    const Istanza& i0 = v.colonne()->istanze()[static_cast<std::size_t>(m)];
    v.aereo_prova().inizia(i0.x - 9000.0, i0.y, i0.z + 2500.0, 90.0, 230.0, 4650.0);
    ComandiBanco fuori;
    fuori.torretta = true;
    v.passo(fuori, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
    ComandiBanco stretto;
    stretto.campo_stretto = true;
    v.passo(stretto, DT);
    v.passo(stretto, DT);
    ComandiBanco ag;
    ag.aggancio = true;
    const Istanza& i1 = v.colonne()->istanze()[static_cast<std::size_t>(m)];
    v.punta_torretta_su(i1.x, i1.y, i1.z);
    v.passo(ag, DT);
    for (int i = 0; i < 32; ++i) v.passo({}, DT);
    v.passo(ag, DT);
    REQUIRE(v.insegue() == VoloProva::Insegue::punto);
    REQUIRE(v.oggetto_inseguito());
    for (int i = 0; i < 40; ++i) v.passo({}, DT);
    CHECK(v.testo_identificazione() == v.colonne()->mezzi()[static_cast<std::size_t>(m)].nome);
    const Istanza& i2 = v.colonne()->istanze()[static_cast<std::size_t>(m)];
    CHECK(std::hypot((*v.punto_stabilizzato())[0] - i2.x, (*v.punto_stabilizzato())[1] - i2.y) < 5.0);
    bool premuto = false;
    for (int i = 0; i < 60 * 90 && v.kab_rimaste() == 2 && !v.schiantato(); ++i) {
        ComandiBanco c;
        if (!premuto && v.situazione_attacco().sgancio == VoloProva::SituazioneAttacco::Sgancio::pronto) {
            premuto = true;
            c.laser = c.sgancio = true;
        }
        v.passo(c, DT);
    }
    REQUIRE(premuto);
    for (int i = 0; i < 60 * 60 && v.impatti().empty() && !v.schiantato(); ++i) v.passo({}, DT);
    REQUIRE_FALSE(v.impatti().empty());
    const Istanza& i3 = v.colonne()->istanze()[static_cast<std::size_t>(m)];
    CHECK(std::hypot(v.impatti()[0][0] - i3.x, v.impatti()[0][1] - i3.y) < 20.0);
    // la lista dice dov'era al briefing: la colonna ha il suo filtro
    while (v.filtro_lista() != VoloProva::FILTRO_COLONNE) v.cambia_filtro();
    CHECK(v.vista_lista().size() == 8);
}

