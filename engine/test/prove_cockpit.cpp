#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <string>
#include <vector>

#include "doctest.h"
#include "grafica/cockpit.hpp"
#include "grafica/palette.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;

// Lo stato fermo delle tavole 3 e F7 (tools/stile/tavola3_cockpit.py, pannelli.py): 950 km/h, 120 m dal suolo,
// 450 m di quota, prua 247°, beccheggio −2°, 10° a destra, attacco a una batteria HAWK
StrumentiVolo strumenti_tavole(bool notte = false) {
    StrumentiVolo s;
    s.velocita_kmh = 950;
    s.mach = 0.78;
    s.quota_m = 450;
    s.quota_radar_m = 120;
    s.prua_deg = 247;
    s.beccheggio_deg = -2;
    s.rollio_deg = 10;
    s.kpp_becc_deg = -2;
    s.kpp_rollio_deg = 10;
    s.bussola_deg = 247;
    s.nz = 1.0;
    s.giri[0] = 86;
    s.giri[1] = 87;
    s.temperatura_gas[0] = 620;
    s.temperatura_gas[1] = 640;
    s.idraulica_bar[0] = 210;
    s.idraulica_bar[1] = 205;
    s.manetta[0] = s.manetta[1] = 0.86;
    s.carburante_kg = 6420;
    const double serbatoi[5] = {1800, 1300, 1400, 1320, 600};
    std::copy(serbatoi, serbatoi + 5, s.serbatoi_kg);
    s.armi_rimaste[0] = s.armi_rimaste[1] = 1;
    s.arma_nome = "KAB-500L";
    s.armamento_inserito = true;
    s.ppr = 24;
    s.ppi = 18;
    s.ore = 2;
    s.minuti = 49;
    s.spo_contatto = true;
    s.spo_rilevamento_deg = 30;
    s.spo_tipo = "MED";
    s.notte = notte;
    return s;
}

// Le zone del telaio lette dal testo del file dati, senza passare dal Cockpit: vista → (zona, rettangolo); e i tasti
struct Telaio {
    std::map<std::string, std::vector<std::pair<std::string, Rettangolo>>> zone;
    std::map<std::string, std::string> tasti;
};

Telaio leggi_telaio() {
    std::ifstream f(DATI + "/cockpit/prizrak.toml");
    REQUIRE(f);
    Telaio t;
    const std::regex zona(R"re(^\s*\["(\w+)",\s*(-?\d+),\s*(-?\d+),\s*(\d+),\s*(\d+),)re");
    const std::regex campo(R"re(^(id|tasto)\s*=\s*"([^"]*)")re");
    std::string riga, vista;
    bool dentro = false;
    while (std::getline(f, riga)) {
        std::smatch m;
        if (riga.rfind("[[vista]]", 0) == 0) {
            dentro = true;
            vista.clear();
        } else if (riga.rfind("[", 0) == 0) {
            dentro = false;
        } else if (dentro && std::regex_search(riga, m, campo)) {
            if (m[1] == "id") vista = m[2];
            else t.tasti[vista] = m[2];
        } else if (dentro && std::regex_search(riga, m, zona)) {
            t.zone[vista].push_back({m[1], {std::stoi(m[2]), std::stoi(m[3]), std::stoi(m[4]), std::stoi(m[5])}});
        }
    }
    return t;
}

bool uguali(Rettangolo a, Rettangolo b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
bool dentro(Rettangolo a, Rettangolo b) {   // a dentro b
    return a.x >= b.x && a.y >= b.y && a.x + a.w <= b.x + b.w && a.y + a.h <= b.y + b.h;
}

// Il rettangolo che contiene i pixel diversi tra due tele; w = 0 se sono uguali
Rettangolo differenza(const Tela& a, const Tela& b) {
    int x0 = LARGHEZZA_TELA, y0 = ALTEZZA_TELA, x1 = -1, y1 = -1;
    for (int y = 0; y < a.altezza(); ++y)
        for (int x = 0; x < a.larghezza(); ++x)
            if (a.at(x, y) != b.at(x, y)) x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x), y1 = std::max(y1, y);
    return x1 < 0 ? Rettangolo{} : Rettangolo{x0, y0, x1 - x0 + 1, y1 - y0 + 1};
}

Tela disegnata(const Cockpit& c, std::string_view vista, const StrumentiVolo& s) {
    Tela t;
    t.riempi(blocco::RISERVATI + 2);
    c.disegna(t, vista, s);
    return t;
}
}  // namespace

TEST_CASE("cockpit: le viste e le zone coincidono col telaio") {
    const Cockpit c(DATI);
    const Telaio tel = leggi_telaio();
    REQUIRE(tel.zone.size() == 9);
    CHECK(c.viste().size() == tel.zone.size());
    for (const auto& [vista, zone] : tel.zone) {
        CAPTURE(vista);
        CHECK(std::find(c.viste().begin(), c.viste().end(), vista) != c.viste().end());
        CHECK(c.tasto(vista) == tel.tasti.at(vista));
        for (const auto& [id, r] : zone) {
            CAPTURE(id);
            CHECK(uguali(c.zona(vista, id), r));
        }
    }
    CHECK(c.tasto("basso") == "F7");
    CHECK(uguali(c.zona("frontale", "mondo"), {0, 0, 960, 360}));
    CHECK(c.zona("frontale", "inesistente").w == 0);
    CHECK(c.zona("inesistente", "mondo").w == 0);
}

TEST_CASE("cockpit: le zone dinamiche stanno nelle zone del telaio") {
    const Cockpit c(DATI);
    // dove la scena disegna dopo il cockpit
    const std::map<std::string, std::vector<std::string>> attese = {
        {"frontale", {"hud", "mfd_s", "mfd_d", "spo15", "firma"}}, {"alta", {"hud"}},
        {"sensore", {"immagine"}}, {"carta", {"carta"}}, {"basso", {"mfd_s", "mfd_d", "spo15", "firma"}},
        {"console_s", {}}, {"console_d", {}}, {"fianco_s", {}}, {"fianco_d", {}}};
    for (const auto& vista : c.viste()) {
        CAPTURE(vista);
        std::vector<std::string> ids;
        for (const auto& z : c.zone_dinamiche(vista)) {
            ids.push_back(z.id);
            const std::string contenitore = z.id == "spo15" || z.id == "firma" ? "minacce" : z.id;
            CHECK(dentro(z.r, c.zona(vista, contenitore)));
            CHECK(uguali(c.interno(vista, z.id), z.r));
        }
        CHECK(ids == attese.at(vista));
    }
    // l'MFD: schermo 128×90 tra le righe delle etichette; minacce: SPO-15 sopra, firma sotto
    CHECK(uguali(c.interno("frontale", "mfd_s"), {336, 411, 128, 90}));
    CHECK(uguali(c.interno("basso", "mfd_d"), {c.zona("basso", "mfd_d").x + 16, c.zona("basso", "mfd_d").y + 39, 128, 90}));
    CHECK(dentro(c.interno("frontale", "spo15"), c.interno("frontale", "minacce")));
    CHECK(dentro(c.interno("frontale", "firma"), c.interno("frontale", "minacce")));
    CHECK(c.interno("console_s", "hud").w == 0);
}

TEST_CASE("cockpit: disegna non scrive dentro le zone dinamiche") {
    const Cockpit c(DATI);
    for (const bool notte : {false, true})
        for (const auto& vista : c.viste()) {
            CAPTURE(vista);
            Tela t;
            t.riempi(blocco::RISERVATI + 2);   // un colore che il cockpit non usa
            c.disegna(t, vista, strumenti_tavole(notte));
            for (const auto& z : c.zone_dinamiche(vista)) {
                CAPTURE(z.id);
                int scritti = 0;
                for (int y = z.r.y; y < z.r.y + z.r.h; ++y)
                    for (int x = z.r.x; x < z.r.x + z.r.w; ++x) scritti += t.at(x, y) != blocco::RISERVATI + 2;
                CHECK(scritti == 0);
            }
            // e fuori dalle zone dinamiche e dal mondo disegna davvero
            int disegnati = 0;
            const Rettangolo m = c.zona(vista, "mondo");
            for (int y = m.y + m.h; y < ALTEZZA_TELA; ++y)
                for (int x = 0; x < LARGHEZZA_TELA; ++x) disegnati += t.at(x, y) != blocco::RISERVATI + 2;
            CHECK(disegnati > 4000);
            CHECK(t.ritaglio().w == LARGHEZZA_TELA);   // il ritaglio torna com'era
        }
}

TEST_CASE("cockpit: gli strumenti seguono i valori") {
    const Cockpit c(DATI);
    const StrumentiVolo base = strumenti_tavole();
    struct Prova {
        const char* nome;
        std::string vista;
        void (*cambia)(StrumentiVolo&);
        Rettangolo dove;   // la differenza deve stare tutta qui
    };
    const auto posto = [&](std::string_view zona, std::string_view id, int bordo) {
        const std::string vista = zona == "contromisure" ? "console_s" : "basso";
        const Rettangolo z = c.zona(vista, zona);
        for (const auto& e : Cockpit::elementi())
            if (e.zona == zona && e.id == id && (e.zona_w == 0 || e.zona_w == z.w)) return Rettangolo{z.x + e.x - bordo, z.y + e.y - bordo, e.w + 2 * bordo, e.h + 2 * bordo};
        return Rettangolo{};
    };
    const Prova prove[] = {
        {"velocità", "frontale", [](StrumentiVolo& s) { s.velocita_kmh = 400; }, {164, 472, 49, 49}},
        {"quota", "frontale", [](StrumentiVolo& s) { s.quota_m = 1720; }, {216, 472, 49, 49}},
        {"quota radar", "frontale", [](StrumentiVolo& s) { s.quota_radar_m = 480; }, {268, 472, 49, 49}},
        {"rollio", "frontale", [](StrumentiVolo& s) { s.kpp_rollio_deg = -35; }, {201, 377, 79, 79}},
        {"beccheggio", "frontale", [](StrumentiVolo& s) { s.kpp_becc_deg = 8; }, {206, 382, 69, 69}},
        {"variometro", "frontale", [](StrumentiVolo& s) { s.variometro_ms = 40; }, {285, 409, 31, 31}},
        {"accelerometro", "frontale", [](StrumentiVolo& s) { s.nz = 5; }, {165, 409, 31, 31}},
        {"Mach", "frontale", [](StrumentiVolo& s) { s.mach = 1.31; }, {164, 387, 32, 11}},
        {"Ekran", "frontale", [](StrumentiVolo& s) { s.ekran = "GENERATORE 1"; }, {4, 362, 250, 9}},
        {"spia pericolo", "frontale", [](StrumentiVolo& s) { s.spia_pericolo = true; }, {422, 362, 56, 9}},
        {"pagina dell'MFD", "frontale", [](StrumentiVolo& s) { s.mfd_acceso[0] = 3; }, {336, 400, 128, 11}},
        // 1.11.0: il rettangolo di uno strumento si chiede alla tabella del cockpit
        {"giri", "basso", [](StrumentiVolo& s) { s.giri[1] = 40; }, posto("quadro_motori", "giri", 4)},
        {"temperatura", "basso", [](StrumentiVolo& s) { s.temperatura_gas[0] = 450; }, posto("quadro_motori", "tgas", 4)},
        {"orologio", "basso", [](StrumentiVolo& s) { s.minuti = 25; }, {}},
        {"bussola", "basso", [](StrumentiVolo& s) { s.bussola_deg = 92; }, posto("riserva", "bussola", 4)},
        {"cartucce", "console_s", [](StrumentiVolo& s) { s.ppr = 6; }, posto("contromisure", "ppr", 4)},
        {"baie", "basso", [](StrumentiVolo& s) { s.baie_modo = 1; }, {}},
        {"sportello", "basso", [](StrumentiVolo& s) { s.sportello_modo = 2; }, c.zona("basso", "armi")},
        {"carrello", "basso", [](StrumentiVolo& s) { s.carrello_giu = true; }, {}},
        {"manette", "console_s", [](StrumentiVolo& s) { s.manetta[0] = 0.2; }, c.zona("console_s", "manette")},
        {"postbruciatore", "console_s", [](StrumentiVolo& s) { s.postbruciatore[1] = true; }, c.zona("console_s", "manette")},
        {"SPO-15 nella striscia", "sensore", [](StrumentiVolo& s) { s.spo_rilevamento_deg = -80; }, c.zona("sensore", "striscia")},
        {"quadrante del punto", "frontale", [](StrumentiVolo& s) { s.punto = "PI +0:12"; }, {336, 362, 58, 9}},
        {"arma nella striscia", "carta", [](StrumentiVolo& s) { s.arma_scelta = 1; s.armi_rimaste[1] = 0; }, c.zona("carta", "striscia")},
    };
    for (const auto& p : prove) {
        CAPTURE(std::string(p.nome));
        StrumentiVolo s = base;
        p.cambia(s);
        const Rettangolo d = differenza(disegnata(c, p.vista, base), disegnata(c, p.vista, s));
        CHECK(d.w > 0);
        if (p.dove.w == 0) {   // ora, baie e carrello stanno in due posti di F7: nella colonna di sopra e nel pannello che li comanda. Niente altrove
            const Rettangolo su = c.zona("basso", "quadro_armi"), giu = c.zona("basso", "armi"), firma = c.zona("basso", "minacce");
            CHECK((d.y >= std::min(su.y, firma.y) && (d.y + d.h) <= (giu.y + giu.h)));
            continue;
        }
        CAPTURE(d.x);
        CAPTURE(d.y);
        CAPTURE(d.w);
        CAPTURE(d.h);
        CHECK(dentro(d, p.dove));
    }
    // il carburante muove i serbatoi, il totale e il contatore della palpebra
    StrumentiVolo s = base;
    s.carburante_kg = 2100;
    std::fill(s.serbatoi_kg, s.serbatoi_kg + 5, 0.0);
    const Tela a = disegnata(c, "basso", base), b = disegnata(c, "basso", s);
    int cambiati = 0;
    const Rettangolo m = c.zona("basso", "motori"), pal = c.zona("basso", "palpebra");
    for (int y = m.y; y < m.y + m.h; ++y)
        for (int x = m.x; x < m.x + m.w; ++x) cambiati += a.at(x, y) != b.at(x, y);
    CHECK(cambiati > 200);
    CHECK(differenza(a, b).y < pal.y + pal.h);   // il contatore della palpebra
}

TEST_CASE("cockpit: le istantanee di ogni vista, di giorno e di notte") {
    const Cockpit c(DATI);
    const Palette giorno = Palette::carica(DATI + "/stile/palette_giorno.pal");
    const Palette notte = Palette::carica(DATI + "/stile/palette_notte_cockpit.pal");
    const std::filesystem::path cartella = std::filesystem::path(DATI) / ".." / "istantanee";
    std::filesystem::create_directories(cartella);
    for (const bool n : {false, true})
        for (const auto& vista : c.viste()) {
            const StrumentiVolo s = strumenti_tavole(n);
            Tela t;
            t.riempi(blocco::NERI);
            c.disegna_fuori(t, vista, s);
            c.disegna(t, vista, s);
            // le zone dinamiche, che qui nessuno disegna, restano nere (l'HUD mostra il fuori)
            for (const auto& z : c.zone_dinamiche(vista))
                if (z.id != "hud") t.rettangolo_pieno(z.r.x, z.r.y, z.r.w, z.r.h, blocco::NERI);
            const auto f = cartella / ("cockpit_" + vista + (n ? "_notte" : "") + ".bmp");
            t.salva_bmp(f.string(), n ? notte : giorno);
            CHECK(std::filesystem::file_size(f) == 14 + 40 + 1024 + LARGHEZZA_TELA * ALTEZZA_TELA);
        }
}
