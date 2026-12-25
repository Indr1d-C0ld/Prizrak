#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>

#include "banco_prova.hpp"
#include "difesa.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "volo_prova.hpp"
#include "doctest.h"
#include "grafica/caratteri.hpp"
#include "grafica/palette.hpp"
#include "grafica/tela.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
}

TEST_CASE("palette e colormap della guida di stile") {
    const auto p = Palette::carica(DATI + "/stile/palette_giorno.pal");
    CHECK(p.rgb(0) == std::array<std::uint8_t, 3>{0, 0, 0});   // EGA nero
    const auto luce = Colormap::carica(DATI + "/stile/luce.cmap", LIVELLI_LUCE);
    // a luce normale l'indice resta sé stesso; al buio la rampa scende verso il suo fondo
    CHECK(luce(LUCE_NORMALE, blocco::PRATO + 6) == blocco::PRATO + 6);
    CHECK(luce(0, blocco::PRATO + 6) == blocco::PRATO);
    CHECK_THROWS(Palette::carica(DATI + "/stile/luce.cmap"));
}

TEST_CASE("caratteri: misura come tools/stile/caratteri.py, glifi mancanti come «?»") {
    const auto f = Carattere::carica(DATI + "/stile/caratteri/fosforo_5x7.fnt");
    CHECK(f.misura("ABC") == 18);   // monospazio 6
    const auto b7 = Carattere::carica(DATI + "/stile/caratteri/gost_b7.fnt");
    CHECK(b7.ha(U'Я'));
    CHECK(b7.ha(U'°'));
    Tela t(64, 16);
    const int x = b7.disegna(t, 0, 2, "Ж", 7);   // nessuna Ж: si disegna «?»
    CHECK(x > 0);
    int accesi = 0;
    for (int y = 0; y < 16; ++y)
        for (int xx = 0; xx < 64; ++xx) accesi += t.at(xx, y) == 7;
    CHECK(accesi > 0);
}

TEST_CASE("utf8: decodifica di lettere accentate e cirillico") {
    const auto v = decodifica_utf8("aèЯ°");
    REQUIRE(v.size() == 4);
    CHECK(v[1] == U'è');
    CHECK(v[2] == U'Я');
    CHECK(v[3] == U'°');
}

TEST_CASE("tela: ritaglio e linee") {
    Tela t(10, 10);
    t.imposta_ritaglio({2, 2, 4, 4});
    t.rettangolo_pieno(0, 0, 10, 10, 5);
    CHECK(t.at(1, 1) == 0);
    CHECK(t.at(2, 2) == 5);
    CHECK(t.at(6, 6) == 0);
    t.togli_ritaglio();
    t.linea(0, 9, 9, 0, 3);
    CHECK(t.at(9, 0) == 3);
}

TEST_CASE("banco di prova: si disegna senza finestra e resta deterministico") {
    auto corsa = [] {
        BancoProva b(DATI);
        ComandiBanco c;
        c.brandeggio.dir_x = 1;
        for (int i = 0; i < 120; ++i) b.passo(c, 1.0 / 60.0);
        Tela t;
        b.disegna(t, 0.5, {});
        std::uint64_t h = 1469598103934665603ull;
        for (int i = 0; i < LARGHEZZA_TELA * ALTEZZA_TELA; ++i) h = (h ^ t.dati()[i]) * 1099511628211ull;
        return std::pair{b.impronta(), h};
    };
    CHECK(corsa() == corsa());
}

TEST_CASE("volo: la torretta agganciata resta sul punto del terreno mentre l'aereo vola") {
    VoloProva v(DATI);
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, 1.0 / 60.0);
    c = {};
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo(c, 1.0 / 60.0);
    REQUIRE(v.torretta_fuori());
    c.brandeggio.asse_y = -0.6;   // in basso per un secondo
    for (int i = 0; i < 60; ++i) v.passo(c, 1.0 / 60.0);
    c = {};
    for (int i = 0; i < 30; ++i) v.passo(c, 1.0 / 60.0);   // il servo raggiunge dove l'ho mandata
    CHECK_FALSE(v.punto_stabilizzato().has_value());
    c.aggancio = true;
    v.passo(c, 1.0 / 60.0);
    c = {};
    for (int i = 0; i < 30; ++i) v.passo(c, 1.0 / 60.0);
    REQUIRE(v.punto_stabilizzato().has_value());
    const auto p = *v.punto_stabilizzato();
    for (int i = 0; i < 180; ++i) v.passo(c, 1.0 / 60.0);   // tre secondi di volo, 700 m più avanti
    const auto g = v.punto_guardato();
    REQUIRE(g.has_value());
    CHECK(std::hypot((*g)[0] - p[0], (*g)[1] - p[1]) < 5.0);   // il servo ha l'anticipo della linea di mira
    CHECK(!v.schiantato());
}

TEST_CASE("volo: le viste del cockpit si scelgono e si disegnano, gli strumenti vengono dal modello di volo") {
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 800.0, 100.0);
    CHECK(v.vista() == "frontale");
    ComandiBanco c;
    c.vista = "nessuna";   // un id che il telaio non ha: la vista resta
    v.passo(c, 1.0 / 60.0);
    CHECK(v.vista() == "frontale");
    Tela t;
    for (const auto& id : v.cockpit().viste()) {
        CAPTURE(id);
        c.vista = id;
        v.passo(c, 1.0 / 60.0);
        CHECK(v.vista() == id);
        v.disegna(t, 0.5, {});
        // nella zona «mondo» il terreno o il cielo, non il nero del fondo
        const Rettangolo m = v.cockpit().zona(id, "mondo");
        if (m.w > 0) CHECK(t.at(m.x + m.w / 2, m.y + 2) != blocco::NERI);
        // il mouse a sfera afferra la torretta dove la vista la mostra
        const Rettangolo a = v.area_torretta();
        if (id == "frontale" || id == "basso") CHECK(a.w == 128);
        if (id == "sensore") CHECK((a.w == 744 && a.h == 432));
        if (id == "carta" || id == "alta") CHECK(a.w == 0);
    }
    const StrumentiVolo s = v.strumenti();
    CHECK(s.velocita_kmh == doctest::Approx(v.aereo().velocita_indicata() * 3.6));
    CHECK(s.quota_radar_m == doctest::Approx(v.aereo().stato().z - v.terreno().quota(v.aereo().stato().x, v.aereo().stato().y)));
    CHECK(s.carburante_kg == doctest::Approx(v.aereo().carburante()));
    CHECK(s.armi_rimaste[0] + s.armi_rimaste[1] == 2);
    CHECK(s.arma_nome == "KAB-500L");
    CHECK_FALSE(s.baie_aperte[0]);
}

TEST_CASE("volo: la scena intera è deterministica") {
    auto corsa = [] {
        VoloProva v(DATI);
        for (int i = 0; i < 300; ++i) {
            ComandiBanco c;
            c.volo.dir_x = i < 30 ? 1 : 0;
            c.volo.dir_y = i > 60 && i < 150 ? 1 : 0;
            c.brandeggio.dir_x = i % 50 < 5 ? 1 : 0;
            v.passo(c, 1.0 / 60.0);
        }
        return v.impronta();
    };
    CHECK(corsa() == corsa());
}

namespace {
// una cartella di dati di prova: i radar e la firma veri, un cubo al posto di ogni modello, un sito con PAR, CWAR, HPI
std::string dati_difesa_di_prova() {
    namespace fs = std::filesystem;
    const fs::path d = fs::temp_directory_path() / "prizrak_difesa_prova";
    fs::create_directories(d / "siti");
    fs::create_directories(d / "modelli");
    fs::create_directories(d / "radar");
    fs::create_directories(d / "sensori");
    for (const char* r : {"an_mpq50_par", "an_mpq55_cwar", "an_mpq57_hpi"})
        fs::copy_file(DATI + "/radar/" + r + ".toml", d / "radar" / (std::string(r) + ".toml"), fs::copy_options::overwrite_existing);
    if (fs::exists(DATI + "/sensori/spo15.toml"))
        fs::copy_file(DATI + "/sensori/spo15.toml", d / "sensori" / "spo15.toml", fs::copy_options::overwrite_existing);
    std::ofstream(d / "modelli" / "cubo.toml") << R"(nome = "cubo"
categoria = "prova"
[materiali]
pelle = ["verde", 9]
[geometria]
vertici = [[-1,-1,0],[1,-1,0],[1,1,0],[-1,1,0],[-1,-1,2],[1,-1,2],[1,1,2],[-1,1,2]]
facce = [[0,1,2,3],[4,7,6,5],[0,4,5,1],[1,5,6,2],[2,6,7,3],[3,7,4,0]]
materiali_facce = ["pelle","pelle","pelle","pelle","pelle","pelle"]
[[parti]]
nome = "antenna"
perno = [0,0,1]
asse = [0,0,1]
facce = [1, 1]
giri_min = 0.0
)";
    std::ofstream(d / "siti" / "batteria.toml") << R"(nome = "batteria di prova"
[[elementi]]
modello = "cubo"
ruolo = "par"
x = 0.0
y = 0.0
prua = 90.0
[[elementi]]
modello = "cubo"
ruolo = "cwar"
x = 50.0
y = 0.0
prua = 90.0
[[elementi]]
modello = "cubo"
ruolo = "hpi"
x = 0.0
y = 60.0
prua = 90.0
)";
    std::ofstream(d / "scenario.toml") << R"(seme = 7
[radar_per_ruolo]
par = "an_mpq50_par"
cwar = "an_mpq55_cwar"
hpi = "an_mpq57_hpi"
[catena_ihawk]
valutazione_s = 15.0
acquisizione_max_s = 15.0
lancio_dopo_aggancio_s = 6.0
perdita_s = 10.0
[[siti]]
sito = "batteria"
lat = 50.6
lon = 9.9
)";
    return d.string();
}
}  // namespace

TEST_CASE("difesa: il Prizrak in arrivo è scoperto, la batteria lo aggancia e la Beryoza lo dice") {
    const std::string d = dati_difesa_di_prova();
    const Terreno t = Terreno::piatto(801, 90.0, 300.0);
    DifesaAerea difesa(d, d + "/scenario.toml", t);
    REQUIRE(difesa.radar().size() == 3);
    const FirmaRadar firma = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    BersaglioRadar b;
    b.id = 1;
    b.x = -30000.0;
    b.y = 200.0;
    b.z = 600.0;
    b.vx = 250.0;   // verso est, dritto sulla batteria: di fronte
    b.avanti = {1, 0, 0};
    b.destra = {0, -1, 0};
    b.giu = {0, 0, -1};
    bool cwar_sentito = false, aggancio_sentito = false, pronta = false;
    double distanza_scoperta = 0.0;
    for (int i = 0; i < 60 * 115; ++i) {   // 115 s: arriva a ~1 km dalla batteria
        b.x += b.vx / 60.0;
        difesa.passo(i / 60.0, 1.0 / 60.0, b, firma, 90.0, 0.0);
        if (distanza_scoperta == 0.0 && difesa.stato_batteria() != StatoBatteria::riposo) distanza_scoperta = -b.x;
        for (const auto& c : difesa.beryoza()) {
            if (c.tipo == 'X') cwar_sentito = true;
            if (c.aggancio) aggancio_sentito = true;
        }
        if (difesa.stato_batteria() == StatoBatteria::lancio) pronta = true;
    }
    // il Prizrak di fronte al CWAR (~0,03 m² in banda X) si fa scoprire tra i 15 e i 30 km (dossier 06 §9.2: ~22 km)
    CHECK(distanza_scoperta > 12000.0);
    CHECK(distanza_scoperta < 32000.0);
    CHECK(cwar_sentito);
    CHECK(aggancio_sentito);
    CHECK(pronta);
}

TEST_CASE("difesa: di traverso alla batteria il CWAR non vede (notch Doppler)") {
    const std::string d = dati_difesa_di_prova();
    const Terreno t = Terreno::piatto(801, 90.0, 300.0);
    DifesaAerea difesa(d, d + "/scenario.toml", t);
    const FirmaRadar firma = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    BersaglioRadar b;
    b.id = 1;
    b.y = 12000.0;   // a 12 km a nord, in volo verso est: velocità radiale ~0 vicino al traverso
    b.z = 600.0;
    b.vx = 250.0;
    b.x = -1500.0 - 250.0 / 60.0;   // al primo passo è a −1500
    b.avanti = {1, 0, 0};
    b.destra = {0, -1, 0};
    b.giu = {0, 0, -1};
    for (int i = 0; i < 60 * 12; ++i) {   // 12 s attorno al traverso (±1,5 km)
        b.x += b.vx / 60.0;
        difesa.passo(i / 60.0, 1.0 / 60.0, b, firma, 90.0, 0.0);
    }
    // x(t) = −1500 + 250·t; il CWAR è a x = 50: entro ±700 m dal traverso |v_r| < 15 m/s, cioè t tra 3,6 e 8,8 s
    const Radar& cwar = *difesa.radar()[1];
    int nel_traverso = 0;
    for (const auto& p : cwar.storia(1))
        if (p.t > 3.6 && p.t < 8.8) {
            ++nel_traverso;
            CHECK(p.nel_notch);
            CHECK_FALSE(p.scoperto);
        }
    CHECK(nel_traverso >= 2);   // 20 giri/min: un passaggio ogni 3 s
}

TEST_CASE("difesa: la Beryoza sente il radar di un caccia, e ne sa il tipo anche se non è dei siti (0.72.7)") {
    const std::string d = dati_difesa_di_prova();
    const Terreno t = Terreno::piatto(801, 90.0, 300.0);
    DifesaAerea difesa(d, d + "/scenario.toml", t);
    const FirmaRadar firma = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    BersaglioRadar b;
    b.id = 1;
    b.x = -30000.0;
    b.y = 200.0;
    b.z = 600.0;
    b.avanti = {1, 0, 0};
    b.destra = {0, -1, 0};
    b.giu = {0, 0, -1};
    // un F-4F a 3 km a est del Prizrak, alla sua quota, col radar a settore puntato su di lui
    Radar caccia(DatiRadar::carica(DATI + "/radar/apq120.toml"), 900, b.x + 3000.0, b.y, 0.0);
    caccia.posiziona(b.x + 3000.0, b.y, b.z, 270.0);
    caccia.accendi(true);
    difesa.radar_mobili({&caccia});
    bool sentito = false, principale = false;
    for (int i = 0; i < 60 * 6; ++i) {
        caccia.passo(i / 60.0, 1.0 / 60.0, {b}, firma, t, 7);
        difesa.passo(i / 60.0, 1.0 / 60.0, b, firma, 90.0, 0.0);
        const Contatto* p = nullptr;
        for (const auto& c : difesa.beryoza()) {
            if (!p || (c.aggancio && !p->aggancio) || (c.aggancio == p->aggancio && c.livello_db > p->livello_db)) p = &c;
            if (c.radar != -1) {
                CHECK(c.radar < static_cast<int>(difesa.radar().size()));
                CHECK(c.genere == difesa.radar()[static_cast<std::size_t>(c.radar)]->dati().tipo);
                continue;
            }
            sentito = true;
            CHECK(c.genere == TipoRadar::settore);   // dai dati dell'APQ-120: sull'SPO-15 è SCO
            CHECK(c.tipo == 0);                      // a impulsi, non CW
        }
        principale = principale || (p && p->radar == -1);
    }
    CHECK(sentito);
    CHECK(principale);   // a 3 km il caccia è più forte della batteria a 30: è lui la minaccia principale
}

TEST_CASE("difesa: lo scenario vero di Fulda si carica con i suoi modelli e radar") {
    if (!std::filesystem::exists(DATI + "/terreno/fulda/quote.ter") || !std::filesystem::exists(DATI + "/siti/batteria_ihawk.toml"))
        return;
    const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    const DifesaAerea d(DATI, DATI + "/scenari/slice_fulda.toml", t);
    CHECK(d.radar().size() == 5);   // PAR, CWAR, due HPI, TPS-43E
    CHECK(d.istanze().size() >= 20);
    for (const auto& i : d.istanze()) {
        CHECK(i.modello != nullptr);
        CHECK(i.z == doctest::Approx(t.quota(i.x, i.y)));
    }
}

// Il nodo 70: il temporale che si vede è quello del radar meteo, e la pioggia che si vede è quella che c'è
TEST_CASE("nubi: la torre del temporale sta dove il radar meteo vede la cella, e il velo di pioggia solo dove piove") {
    const auto immagine = [](bool cella, double pioggia, double prua) {
        VoloProva v(DATI);
        v.imposta_ora(15.0 * 3600.0);
        v.imposta_partenza(50.5, 10.0, 1200.0, prua);
        v.imposta_sole(290, 15.0, 50.5, 10.0);
        StatoMeteo m = v.meteo();
        m.strati.clear();
        m.celle.clear();
        m.pioggia_mm_h = pioggia;
        StratoNube s;
        s.base = 2800.0, s.cima = 3700.0, s.copertura = 0.6, s.scala = 9000.0;   // sopra l'aereo, che vola a 1800 m sul mare
        m.strati.push_back(s);
        if (cella) {
            CellaMeteo c;
            v.terreno().metri(50.5, 9.80, c.x0, c.y0);
            c.nascita_h = m.tempo_h - 0.25, c.vita_h = 2.0, c.raggio_m = 6000.0, c.dbz = 55.0;
            m.celle.push_back(c);
        }
        v.imposta_meteo(m);
        v.scegli_vista("esterna");
        ComandiBanco c;
        c.volo.quota = true;
        for (int i = 0; i < 30; ++i) v.passo(c, 1.0 / 60.0);
        Tela t;
        v.disegna(t, 0.0, {});
        if (std::getenv("PRIZRAK_FOTO_NUBI")) t.salva_bmp(std::string(std::getenv("PRIZRAK_FOTO_NUBI")) + "/n_" + std::to_string(cella) + "_" + std::to_string(static_cast<int>(pioggia)) + "_" + std::to_string(static_cast<int>(prua)) + ".bmp", v.palette());
        // e il radar meteo, nello stesso tempo: la cella c'è o no
        double x = 0, y = 0;
        v.terreno().metri(50.5, 9.80, x, y);
        return std::pair{std::vector<std::uint8_t>(t.dati(), t.dati() + static_cast<std::size_t>(LARGHEZZA_TELA) * ALTEZZA_TELA), v.meteo().dbz_a(x, y, 3000.0)};
    };
    const auto [senza, dbz_senza] = immagine(false, 0.0, 270.0);
    const auto [con, dbz_con] = immagine(true, 0.0, 270.0);
    CHECK(dbz_con > 40.0);
    CHECK(dbz_senza < 0.0);
    // la cella è davanti, 14 km a ovest: cambiano molti pixel sopra l'orizzonte, nel mezzo dell'immagine
    int cambiati = 0;
    for (int y = 40; y < 200; ++y)
        for (int x = LARGHEZZA_TELA / 2 - 100; x < LARGHEZZA_TELA / 2 + 100; ++x) cambiati += senza[static_cast<std::size_t>(y) * LARGHEZZA_TELA + x] != con[static_cast<std::size_t>(y) * LARGHEZZA_TELA + x];
    MESSAGE("pixel cambiati dalla torre: " << cambiati);
    CHECK(cambiati > 3000);
    // girati a est, la cella è alle spalle: davanti non c'è
    const auto [est_senza, d1] = immagine(false, 0.0, 90.0);
    const auto [est_con, d2] = immagine(true, 0.0, 90.0);
    (void)d1, (void)d2;
    int alle_spalle = 0;
    for (int y = 40; y < 200; ++y)
        for (int x = LARGHEZZA_TELA / 2 - 100; x < LARGHEZZA_TELA / 2 + 100; ++x) alle_spalle += est_senza[static_cast<std::size_t>(y) * LARGHEZZA_TELA + x] != est_con[static_cast<std::size_t>(y) * LARGHEZZA_TELA + x];
    MESSAGE("pixel cambiati con la cella alle spalle: " << alle_spalle);
    CHECK(alle_spalle < cambiati / 10);
    // la pioggia dello strato, con le stesse nubi: il velo sotto la base è tutta la differenza
    const auto [bagnato, d] = immagine(false, 4.0, 270.0);
    (void)d;
    int velati = 0;
    for (int y = 200; y < 300; ++y)
        for (int x = 0; x < LARGHEZZA_TELA; ++x) velati += senza[static_cast<std::size_t>(y) * LARGHEZZA_TELA + x] != bagnato[static_cast<std::size_t>(y) * LARGHEZZA_TELA + x];
    MESSAGE("pixel cambiati dalla pioggia: " << velati);
    CHECK(velati > 2000);
}
