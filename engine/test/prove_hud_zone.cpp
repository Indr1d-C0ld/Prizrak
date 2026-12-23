#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <numbers>
#include <string>
#include <vector>

#include "aggancio.hpp"
#include "carico.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "irst.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Il riordino dell'HUD (correzione 0.80.1; catalogo D33, D39 e le voci «HUD stretto» del nodo 80). Le scene sono i modi dell'HUD e le
// combinazioni peggiori; per ognuna si controlla il disegno d'insieme: ogni scritta nella sua zona, nessuna sul centro, nessuna su un'altra
// o su una scala, tutto nel vetro. Le stesse scene fanno le istantanee «prima» e «dopo» della consegna (PRIZRAK_FOTO_0801=cartella).
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;

const std::string LUNGO = "SGANCIO FAB-1500 M-54 N. 12 · B2 · QUOTA 10000 M · НЕВЗРЫВ · SCARTO −1234 M";
const std::string LUNGO_IFF = "IFF: INTERROGAZIONE 12 · TRACCE 10 · RISPOSTE 10 · EMETTE";

void passi(VoloProva& v, double secondi, const ComandiBanco& c = {}) {
    for (int i = 0; i < static_cast<int>(std::lround(secondi * 60.0)); ++i) v.passo(c, DT);
}
void premi(VoloProva& v, bool ComandiBanco::*quale) {
    ComandiBanco c;
    c.*quale = true;
    v.passo(c, DT);
}
int elemento(const DifesaAerea& d, const std::string& nome) {
    for (std::size_t k = 0; k < d.elementi().size(); ++k)
        if (d.elementi()[k].nome == nome) return static_cast<int>(k);
    return -1;
}
const Istanza& hpi(const VoloProva& v) {
    return v.difesa()->istanze()[v.difesa()->elementi()[static_cast<std::size_t>(elemento(*v.difesa(), "HPI della sezione A"))].istanza];
}
void davanti_all_hpi(VoloProva& v, double a_ovest_m, double quota_m) {
    const double lat = 50.18 + 56.6 / 111320.0, lon = 10.10 + (-28.3 - a_ovest_m) / (111320.0 * std::cos(50.18 * G));
    v.imposta_partenza(lat, lon, quota_m, 90.0);
}
void torretta_sull_hpi(VoloProva& v) {
    ComandiBanco c;
    c.volo.quota = true;
    c.torretta = true;
    v.passo(c, DT);
    const Istanza& h = hpi(v);
    v.punta_torretta_su(h.x, h.y, h.z);
    c = {};
    for (int i = 0; i < 4 * 60 + 2; ++i) v.passo(c, DT);
}
// in volo a 5000 m verso est, SAU in quota, lontano dalla batteria della slice (a ovest: non spara, e l'HUD non ha «FUOCO MOTORE»)
void in_volo(VoloProva& v, int pul = 0) {
    RegoleVolo r = v.regole();
    r.guasti_avionica = false;
    v.imposta_regole(r);
    davanti_all_hpi(v, 30000.0, 5000.0);
    ComandiBanco c;
    c.volo.quota = true;
    v.passo(c, DT);
    for (int i = 0; i < 3 * 60; ++i) v.passo({}, DT);
    if (pul) v.prova_pannello("pul", pul);
}
SorgenteIR davanti(const VoloProva& v, double dist_m, double az_deg, double el_deg, int id, bool incontro = false) {
    const auto& s = v.aereo().stato();
    const double ce = std::cos(el_deg * G);
    const auto d = v.aereo().verso_mondo({ce * std::cos(az_deg * G), ce * std::sin(az_deg * G), -std::sin(el_deg * G)});
    auto vel = v.aereo().verso_mondo({s.u, s.v, s.w});
    vel[0] += v.aereo().vento()[0], vel[1] += v.aereo().vento()[1];
    SorgenteIR q;
    q.id = id;
    q.x = s.x + d[0] * dist_m, q.y = s.y + d[1] * dist_m, q.z = s.z + d[2] * dist_m;
    const double k = incontro ? -1.0 : 1.0;
    q.vx = vel[0] * k, q.vy = vel[1] * k, q.vz = incontro ? 0.0 : vel[2];
    const double vo = std::max(std::hypot(q.vx, q.vy), 1.0);
    q.avanti = {q.vx / vo, q.vy / vo, 0.0};
    q.regime = 1.0;
    q.apertura_m = 13.0;
    return q;
}
CaricoBaia baia(const char* arma, int quante) {
    CaricoBaia b;
    b.arma = arma, b.quante = quante;
    return b;
}
// PRIZRAK_FOTO_0801=cartella: le istantanee della consegna; PRIZRAK_FOTO_0801_SUFFISSO=prima|dopo
void foto(VoloProva& v, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_0801");
    if (!c) return;
    const char* s = std::getenv("PRIZRAK_FOTO_0801_SUFFISSO");
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + "_" + (s ? s : "dopo") + ".bmp", v.palette());
}

// --- le scene: ognuna lascia il volo pronto per essere disegnato ---

struct ScenaHud {
    std::string nome;
    VoloProva::ModoHud modo;
    std::function<void(VoloProva&)> prepara;
};

// IRST acceso, radar in ИЗЛ e caldo, un caccia a 900 m sull'asse che vola con noi
void aria_col_radar(VoloProva& v) {
    in_volo(v, 1);
    v.prova_pannello("irst", 1);
    passi(v, 31.0);
    v.aggiungi_aereo_prova(davanti(v, 900.0, 0.0, 0.0, 7001), "F16", "", 5.0);
}
// ОПТ sull'asse, AGGANCIO: l'IRST aggancia; PAS: anche il radar
void aggancia_tutti_e_due(VoloProva& v) {
    premi(v, &ComandiBanco::modo_vicino);
    premi(v, &ComandiBanco::modo_vicino);   // ОПТ
    v.prova_cursore(0.0, 0.0);
    premi(v, &ComandiBanco::aggancio);
    passi(v, 1.0);
    REQUIRE(v.irst().agganciata());
    v.comando_passaggio_sensori();
    passi(v, 0.7);
    REQUIRE(v.radar_bordo().agganciata());
}

std::vector<ScenaHud> le_scene() {
    using M = VoloProva::ModoHud;
    std::vector<ScenaHud> s;
    s.push_back({"nav", M::nav, [](VoloProva& v) {
                     v.imposta_carico(CaricoMissione{});
                     v.imposta_partenza(50.52, 10.45, 600.0, 95.0);
                     ComandiBanco c;
                     c.volo.quota = true;
                     v.passo(c, DT);
                     passi(v, 2.0);
                 }});
    s.push_back({"nav_avviso", M::nav, [](VoloProva& v) {
                     v.imposta_carico(CaricoMissione{});
                     v.imposta_partenza(50.52, 10.45, 600.0, 95.0);
                     ComandiBanco c;
                     c.volo.quota = true;
                     v.passo(c, DT);
                     passi(v, 2.0);
                     v.prova_avviso(LUNGO);
                 }});
    s.push_back({"att_zem_torretta", M::att_zem, [](VoloProva& v) {
                     davanti_all_hpi(v, 9000.0, 1200.0);
                     torretta_sull_hpi(v);
                 }});
    s.push_back({"att_zem_torretta_avviso", M::att_zem, [](VoloProva& v) {
                     davanti_all_hpi(v, 9000.0, 1200.0);
                     torretta_sull_hpi(v);
                     v.prova_avviso(LUNGO);
                 }});
    s.push_back({"att_zem_cursore_libera", M::att_zem, [](VoloProva& v) {
                     CaricoMissione c;
                     c.baie[0] = baia("fab500m62", 2);
                     v.imposta_carico(c);
                     davanti_all_hpi(v, 9000.0, 1200.0);
                     ComandiBanco q;
                     q.volo.quota = true;
                     v.passo(q, DT);
                     passi(v, 3.0);
                     v.prova_avviso("AGGANCIO: NESSUNA TRACCIA SOTTO IL CURSORE");
                 }});
    s.push_back({"att_voz_irst_radar", M::att_voz, [](VoloProva& v) {
                     aria_col_radar(v);
                     aggancia_tutti_e_due(v);
                     passi(v, 5.0);   // la frase e l'avviso sono passati
                 }});
    s.push_back({"att_voz_radar_snp", M::att_voz, [](VoloProva& v) {
                     in_volo(v, 2);
                     v.prova_radar(ModoRadar::snp, 1, 2);
                     v.aggiungi_aereo_prova(davanti(v, 75000.0, 1.5, 0.0, 7001, true), "F16", "", 5.0);
                     v.aggiungi_aereo_prova(davanti(v, 60000.0, -1.5, 0.2, 7002, true), "F16", "", 5.0);
                     v.aggiungi_aereo_prova(davanti(v, 20000.0, 4.0, 0.5, 7003), "F16", "", 5.0);
                     passi(v, 45.0);
                 }});
    s.push_back({"att_voz_radar_emette_voce", M::att_voz, [](VoloProva& v) {
                     in_volo(v, 2);
                     for (int i = 0; i < 60 * 40 && !v.radar_bordo_emette(); ++i) v.passo({}, DT);
                     REQUIRE(v.radar_bordo_emette());
                     passi(v, 0.3);   // «RADAR: EMETTE» e la frase «RADAR: EMISSIONE»
                 }});
    s.push_back({"att_voz_vs_avviso", M::att_voz, [](VoloProva& v) {
                     in_volo(v);
                     v.prova_pannello("irst", 1);
                     premi(v, &ComandiBanco::modo_vicino);   // ВС
                     passi(v, 0.5);
                     v.prova_avviso(LUNGO_IFF);
                 }});
    s.push_back({"att_voz_opt_avviso", M::att_voz, [](VoloProva& v) {
                     in_volo(v);
                     v.prova_pannello("irst", 1);
                     premi(v, &ComandiBanco::modo_vicino);
                     premi(v, &ComandiBanco::modo_vicino);   // ОПТ
                     passi(v, 0.5);
                     v.prova_avviso(LUNGO);
                 }});
    s.push_back({"cannone_radar_avviso_voce", M::att_voz, [](VoloProva& v) {
                     // il cannone su ВОЗД. col ВПУ inserito, IRST e radar agganciati (АТК), la frase della voce e un avviso lungo: la peggiore
                     in_volo(v, 1);
                     v.prova_pannello("irst", 1);
                     v.prova_aria(true);
                     v.prova_pannello("staz", 3);
                     v.prova_vpu();
                     passi(v, 31.0);
                     v.aggiungi_aereo_prova(davanti(v, 900.0, 0.0, 0.0, 7001), "F16", "", 5.0);
                     aggancia_tutti_e_due(v);
                     v.prova_avviso(LUNGO);
                 }});
    s.push_back({"vpu_terra", M::vpu, [](VoloProva& v) {
                     // il cannone contro terra in picchiata sull'HPI: la marca, ПР, i colpi, lo sportello
                     const Istanza h = hpi(v);
                     davanti_all_hpi(v, 4000.0, 900.0);
                     v.prova_vpu();
                     v.prova_sportello(2);
                     v.prova_pannello("staz", 3);
                     v.prova_pannello("irst", 1);
                     v.prova_modo_cannone(0);
                     ComandiBanco giu;
                     giu.volo.cloche_analogica = true;
                     giu.volo.cloche_y = -0.4;
                     giu.primo_scatto = true;
                     for (int i = 0; i < 60 * 12 && !(v.mira_cannone().marca && v.mira_cannone().distanza_m < 1700.0); ++i) v.passo(giu, DT);
                     REQUIRE(v.mira_cannone().marca);
                     (void)h;
                 }});
    s.push_back({"vpu_terra_avviso", M::vpu, [](VoloProva& v) {
                     davanti_all_hpi(v, 4000.0, 900.0);
                     v.prova_vpu();
                     v.prova_sportello(2);
                     v.prova_pannello("staz", 3);
                     v.prova_pannello("irst", 1);
                     v.prova_modo_cannone(0);
                     ComandiBanco giu;
                     giu.volo.cloche_analogica = true;
                     giu.volo.cloche_y = -0.4;
                     giu.primo_scatto = true;
                     for (int i = 0; i < 60 * 12 && !(v.mira_cannone().marca && v.mira_cannone().distanza_m < 1700.0); ++i) v.passo(giu, DT);
                     REQUIRE(v.mira_cannone().marca);
                     v.prova_avviso(LUNGO);
                 }});
    s.push_back({"setka", M::setka, [](VoloProva& v) {
                     davanti_all_hpi(v, 9000.0, 1200.0);
                     ComandiBanco c;
                     c.volo.quota = true;
                     v.passo(c, DT);
                     passi(v, 2.0);
                     premi(v, &ComandiBanco::primo_scatto);
                     premi(v, &ComandiBanco::griglia);
                 }});
    s.push_back({"prg_avviso", M::prg, [](VoloProva& v) {
                     CaricoMissione c;
                     c.baie[0] = baia("kh58", 1);
                     c.baie[0].testa = "C";
                     v.imposta_carico(c);
                     davanti_all_hpi(v, 30000.0, 5000.0);
                     ComandiBanco q;
                     q.volo.quota = true;
                     v.passo(q, DT);
                     passi(v, 3.0);
                     v.prova_pannello("localizz", 3);
                     passi(v, 0.2);
                     v.prova_avviso("LANCIO Kh-58 N. 12 · B2 · QUOTA 10000 M · TESTA A'");
                 }});
    s.push_back({"atterraggio_guida_avviso", M::nav, [](VoloProva& v) {
                     v.imposta_carico(CaricoMissione{});
                     v.imposta_partenza(50.8048, 10.8259, 300.0, 60.0);
                     v.guida_su("Sosna");
                     const PistaGuida p = v.guida().pista();
                     const double ux = std::sin(p.prua * G), uy = std::cos(p.prua * G);
                     const double sx = p.x - ux * p.lunghezza / 2.0, sy = p.y - uy * p.lunghezza / 2.0;
                     double lat = 0.0, lon = 0.0;
                     v.terreno().gradi(sx - ux * 4000.0, sy - uy * 4000.0, lat, lon);
                     v.imposta_partenza_quota(lat, lon, p.z + 15.0 + 4000.0 * std::tan(GuidaAtterraggio::SENTIERO * G), p.prua, 320.0, 3000.0);
                     v.guida_su("Sosna");
                     v.passo({}, DT);
                     REQUIRE(v.guida().agganciata());
                     v.prova_avviso("CARRELLO: LA LEVA NON VA, C'È PESO SULLE RUOTE");
                 }});
    return s;
}
}  // namespace

namespace {
bool urta(const Rettangolo& a, const Rettangolo& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }
bool dentro(const Rettangolo& a, const Rettangolo& b) { return a.x >= b.x && a.y >= b.y && a.x + a.w <= b.x + b.w && a.y + a.h <= b.y + b.h; }
bool scritta_con(const VoloProva& v, const std::string& s) {
    return std::any_of(v.scritte_hud().begin(), v.scritte_hud().end(), [&s](const auto& q) { return q.testo.find(s) != std::string::npos; });
}
const Rettangolo* zona_di(const VoloProva::ZoneHud& z, char sigla) {
    switch (sigla) {
        case 'm': return &z.modo;
        case 'r': return &z.rotta;
        case 'a': return &z.dati_s;
        case 'b': return &z.dati_d;
        case 't': return &z.tiro;
        case 'w': return &z.avvisi;
        case 's': return &z.stato;
        case 'v': return &z.voce;
        default: return nullptr;
    }
}
// Disegna l'HUD e conta i difetti del disegno d'insieme: una scritta fuori dal vetro, senza zona o fuori dalla sua, sul centro o nel canale
// della simbologia, sulla fascia della prua, su un'altra scritta, su una scala o su un numero della scala di beccheggio; una riga di stato
// rimasta senza posto
int difetti_zone(VoloProva& v, Tela& t) {
    v.disegna(t, 1.0, {});
    const auto& s = v.scritte_hud();
    const Rettangolo vetro = v.vetro_hud();
    const VoloProva::ZoneHud z = VoloProva::zone_hud(vetro);
    int n = 0;
    const auto difetto = [&](const std::string& che) {
        ++n;
        MESSAGE(che);
    };
    if (s.empty()) difetto("nessuna scritta");
    for (std::size_t i = 0; i < s.size(); ++i) {
        for (std::size_t j = i + 1; j < s.size(); ++j)
            if (urta(s[i].r, s[j].r)) difetto("si sovrappongono: «" + s[i].testo + "» e «" + s[j].testo + "»");
        if (!s[i].f) continue;   // i riquadri dei nastri e la scala del ПРГ
        if (!dentro(s[i].r, vetro)) difetto("fuori dal vetro: «" + s[i].testo + "»");
        const Rettangolo* zona = zona_di(z, s[i].zona);
        if (!zona) difetto("senza zona: «" + s[i].testo + "»");
        else if (!dentro(s[i].r, *zona)) difetto(std::string("fuori dalla sua zona (") + s[i].zona + "): «" + s[i].testo + "»");
        if (urta(s[i].r, z.centro)) difetto("sul centro: «" + s[i].testo + "»");
        if (urta(s[i].r, z.canale)) difetto("nel canale della simbologia: «" + s[i].testo + "»");
        if (urta(s[i].r, v.fascia_prue_hud())) difetto("sulla fascia della prua: «" + s[i].testo + "»");
        for (const auto& sc : v.scale_hud())
            if (urta(s[i].r, sc.r)) difetto("sopra una scala: «" + s[i].testo + "» su " + sc.nome);
        for (const auto& q : v.numeri_beccheggio_hud())
            if (urta(s[i].r, q.r)) difetto("sopra la scala di beccheggio: «" + s[i].testo + "» su " + q.testo);
    }
    if (v.righe_hud_scartate() > 0) difetto("righe di stato senza posto: " + std::to_string(v.righe_hud_scartate()));
    return n;
}
}  // namespace

TEST_CASE("riordino dell'HUD: le zone sono fisse, stanno nel vetro e non si toccano; il centro e il canale restano fuori da tutte") {
    const Cockpit cabina(DATI);
    for (const char* vista : {"frontale", "alta"}) {
        CAPTURE(vista);
        const Rettangolo g = cabina.vetro_hud(vista);
        REQUIRE(g.w > 0);
        const VoloProva::ZoneHud z = VoloProva::zone_hud(g);
        const std::vector<std::pair<std::string, Rettangolo>> tutte = {{"modo", z.modo}, {"rotta", z.rotta}, {"dati a sinistra", z.dati_s}, {"dati a destra", z.dati_d}, {"tiro", z.tiro},
                                                                       {"avvisi", z.avvisi}, {"stato", z.stato}, {"voce", z.voce},  {"centro", z.centro},        {"canale", z.canale}};
        for (std::size_t i = 0; i < tutte.size(); ++i) {
            CAPTURE(tutte[i].first);
            CHECK(dentro(tutte[i].second, g));
            CHECK(tutte[i].second.w > 0);
            CHECK(tutte[i].second.h > 0);
            for (std::size_t j = i + 1; j < tutte.size(); ++j) {
                CAPTURE(tutte[j].first);
                CHECK_FALSE(urta(tutte[i].second, tutte[j].second));
            }
        }
        // il centro tiene l'asse del vetro e arriva dai nastri; il canale, sotto, è largo più della fascia di ВС (3° a 614,4 punti di focale: 32 punti)
        CHECK(z.centro.x <= g.x + VoloProva::NASTRO_VEL_X + 4);
        CHECK(z.centro.x + z.centro.w >= g.x + g.w - VoloProva::NASTRO_QUOTA_DA_DESTRA - 4);
        CHECK(z.canale.w >= 32 + 8);
        CHECK(z.canale.x + z.canale.w / 2 == g.x + g.w / 2);
        CHECK(z.canale.y == z.centro.y + z.centro.h);
        // sedici lettere per colonna, dieci negli angoli
        CHECK(z.tiro.w >= 16 * 6);
        CHECK(z.stato.w >= 16 * 6);
        CHECK(z.modo.w >= 10 * 6);
        CHECK(z.avvisi.h >= static_cast<int>(VoloProva::AVVISO_RIGHE) * 9);
    }
}

TEST_CASE("riordino dell'HUD: in ogni modo e nelle combinazioni peggiori ogni scritta sta nella sua zona, nessuna sul centro, su un'altra o su una scala") {
    const std::vector<ScenaHud> tutte = le_scene();
    const std::vector<std::string> avvisi = {LUNGO, LUNGO_IFF, "TERRA", "CANNONE: RAFFICA DI 48 · RESTANO 102 · CANNA 40", "DANNEGGIATO: M35 2 (rifornimento missili e servizi) · FUOCO AMICO",
                                             "MMMMMMMM MMMMMMMM MMMMMMMM MMMMMMMM MMMMMMMM MMMMMMMM MMMMMMMM MMMMMMMM MMMMMMMM MMMMMMMM MMMMMMMM MMMMMMMM MMMMMMMM"};
    Tela t;
    int disegni = 0;
    std::vector<VoloProva::ModoHud> visti;
    for (const ScenaHud& sc : tutte) {
        CAPTURE(sc.nome);
        VoloProva v(DATI);
        sc.prepara(v);
        REQUIRE(v.modo_hud() == sc.modo);
        visti.push_back(sc.modo);
        CHECK(difetti_zone(v, t) == 0);
        foto(v, sc.nome);
        ++disegni;
        // con ogni avviso, e poi virando e cabrando: la scala di beccheggio e l'orizzonte girano, le scritte no
        for (const std::string& a : avvisi) {
            CAPTURE(a);
            v.prova_avviso(a);
            CHECK(difetti_zone(v, t) == 0);
            ++disegni;
        }
        if (sc.nome.rfind("vpu_terra", 0) == 0 || sc.nome.rfind("atterraggio", 0) == 0) continue;   // in picchiata e sul sentiero non si manovra
        ComandiBanco vira;
        vira.volo.cloche_analogica = true, vira.volo.cloche_x = 0.6, vira.volo.cloche_y = 0.3;
        for (int i = 0; i < 180; ++i) {
            v.passo(vira, DT);
            if (i % 20 != 19) continue;
            v.prova_avviso(i % 40 == 19 ? LUNGO : "");
            CAPTURE(i);
            CHECK(difetti_zone(v, t) == 0);
            ++disegni;
        }
    }
    using M = VoloProva::ModoHud;
    for (const M m : {M::nav, M::att_zem, M::att_voz, M::vpu, M::setka, M::prg}) CHECK(std::find(visti.begin(), visti.end(), m) != visti.end());
    MESSAGE("scene: ", tutte.size(), "; HUD controllati: ", disegni);
}

TEST_CASE("riordino dell'HUD: gli avvisi veri più lunghi stanno interi nelle cinque righe della loro zona, e la fascia di ВС e il cerchio di ОПТ restano liberi") {
    const std::vector<std::string> lunghi = {
        LUNGO,
        LUNGO_IFF,
        "SGANCIO: SOLO LA KAB-500L, LE ALTRE ARMI NON SONO COLLEGATE",
        "LANCIO NEGATO: CERCATORE NON AGGANCIATO (FUORI DALLA BAIA)",
        "IMPATTO FAB-1500 M-54 N. 12 BALISTICA · A 12345 M DAL PUNTO",
        "NEL MONDO: 12 CROLLATI, 12 GRAVI, 12 CIVILI, 12 SITI PROTETTI",
        "DANNEGGIATO: M35 2 (rifornimento missili e servizi) · FUOCO AMICO",
        "FIX ARK: PRIMO RILEVAMENTO, WASSERKUPPE. ORA UN ALTRO FARO",
        "CONTROMISURE: PPR 30, PPI 30. I MISSILI NON LE SENTONO ANCORA",
        "GAMBA ANTERIORE: TROPPO VELOCI PER ESTRARLA, INCASTRATA",
        "COMPENSATORE: I COMANDI ELETTRICI COMPENSANO DA SOLI",
        "RADAR: EMETTE · POTENZA RIDOTTA",
        "IRST: NON LO VEDE · AL RADAR",
        "CANNONE: RAFFICA DI 48 · RESTANO 102 · CANNA 40",
    };
    VoloProva v(DATI);
    in_volo(v);
    v.prova_pannello("irst", 1);
    Tela t;
    for (int m = 0; m < 2; ++m) {
        premi(v, &ComandiBanco::modo_vicino);   // ВС, poi ОПТ
        passi(v, 0.2);
        CAPTURE(m);
        REQUIRE(v.modo_hud() == VoloProva::ModoHud::att_voz);
        const VoloProva::ZoneHud z = VoloProva::zone_hud(v.cockpit().vetro_hud("frontale"));
        // la fascia di ВС: tre gradi attorno all'asse, da −10° in su; il cerchio di ОПТ: 2,5° attorno all'asse o al cursore
        const double px_grado = 512.0 * std::tan(G);
        const Rettangolo vetro = v.cockpit().vetro_hud("frontale");
        const int asse_x = vetro.x + vetro.w / 2;
        const Rettangolo fascia{asse_x - static_cast<int>(1.5 * px_grado) - 2, vetro.y, static_cast<int>(3.0 * px_grado) + 5, z.voce.y - vetro.y};
        for (const std::string& a : lunghi) {
            CAPTURE(a);
            v.prova_avviso(a);
            CHECK(difetti_zone(v, t) == 0);
            const auto righe = v.righe_avviso_hud(a);
            CHECK(righe.size() <= VoloProva::AVVISO_RIGHE);
            CHECK(righe.back().find("…") == std::string::npos);   // intero
            int trovate = 0;
            for (const auto& q : v.scritte_hud()) {
                if (q.zona != 'w') continue;
                ++trovate;
                CHECK(dentro(q.r, z.avvisi));
                CHECK_FALSE(urta(q.r, fascia));
                CHECK_FALSE(urta(q.r, v.quadrato_cursore_hud()));
            }
            CHECK(trovate == static_cast<int>(righe.size()));
        }
    }
}

TEST_CASE("riordino dell'HUD: il radar che emette è la prima riga di stato, in chiaro; IRST e radar agganciati insieme hanno due righe e due distanze") {
    VoloProva v(DATI);
    aria_col_radar(v);
    v.prova_pannello("pul", 2);
    passi(v, 12.0);
    REQUIRE(v.radar_bordo_emette());
    Tela t;
    CHECK(difetti_zone(v, t) == 0);
    const auto chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    const auto prima_di_stato = [&]() -> const VoloProva::ScrittaHud* {
        const VoloProva::ScrittaHud* p = nullptr;
        for (const auto& q : v.scritte_hud())
            if (q.zona == 's' && (!p || q.r.y < p->r.y)) p = &q;
        return p;
    };
    const VoloProva::ScrittaHud* p = prima_di_stato();
    REQUIRE(p);
    CHECK(p->testo.rfind("РЛС ИЗЛ", 0) == 0);
    CHECK(p->colore == chiaro);
    CHECK(p->r.y == VoloProva::zone_hud(v.vetro_hud()).stato.y);
    // la riga intera, col modo, in ОБЗ e in СНП: col settore accanto e il segno davanti non si accorcia
    for (const ModoRadar m : {ModoRadar::obz, ModoRadar::snp}) {
        v.prova_radar(m, 1, 2);
        passi(v, 1.0);
        CHECK(difetti_zone(v, t) == 0);
        p = prima_di_stato();
        REQUIRE(p);
        CHECK(p->testo == std::string("РЛС ИЗЛ ") + nome_modo_radar(m));
        CHECK(p->r.x - 4 >= VoloProva::zone_hud(v.vetro_hud()).stato.x);   // il segno dell'emissione sta ancora nella zona
    }
    // in ГОТ è zitto: la riga c'è, ma non in chiaro
    v.prova_pannello("pul", 1);
    passi(v, 0.5);
    REQUIRE_FALSE(v.radar_bordo_emette());
    CHECK(difetti_zone(v, t) == 0);
    p = prima_di_stato();
    REQUIRE(p);
    CHECK(p->testo == "РЛС ГОТ");
    CHECK(p->colore != chiaro);
    // tutti e due agganciati: «РЛС ИЗЛ РНП» e «IRST AGG», la distanza del radar (Р) e quella del laser dell'IRST (Л)
    aggancia_tutti_e_due(v);
    passi(v, 5.0);
    CHECK(difetti_zone(v, t) == 0);
    CHECK(scritta_con(v, "РЛС ИЗЛ РНП"));
    CHECK(scritta_con(v, "IRST AGG"));
    int distanze = 0;
    for (const auto& q : v.scritte_hud())
        if (q.zona == 't' && q.testo.rfind("D ", 0) == 0) {
            ++distanze;
            CHECK((q.testo.find(" Р") != std::string::npos || q.testo.find(" Л") != std::string::npos));
        }
    CHECK(distanze == 2);
    p = prima_di_stato();
    REQUIRE(p);
    CHECK(p->testo == "РЛС ИЗЛ РНП");
    CHECK(p->colore == chiaro);
}

TEST_CASE("riordino dell'HUD: disegnarlo non cambia il volo") {
    const auto corsa = [](bool disegna) {
        VoloProva v(DATI);
        aria_col_radar(v);
        aggancia_tutti_e_due(v);
        Tela t;
        for (int i = 0; i < 300; ++i) {
            if (i == 100) v.prova_avviso(LUNGO);
            v.passo({}, DT);
            if (disegna) v.disegna(t, 1.0, {});
        }
        return v.impronta();
    };
    CHECK(corsa(true) == corsa(false));
}

TEST_CASE("pagina RCS (D44): le colonne KM e M² non si toccano mai, con firme fino a cinque cifre") {
    const Carattere fosforo = Carattere::carica(DATI + "/stile/caratteri/fosforo_5x7.fnt");
    CHECK(VoloProva::testo_firma(0.04) == "0,04");
    CHECK(VoloProva::testo_firma(0.999) == "1,00");
    CHECK(VoloProva::testo_firma(9.4973) == "9,5");
    CHECK(VoloProva::testo_firma(99.94) == "99,9");
    CHECK(VoloProva::testo_firma(99.96) == "100");
    CHECK(VoloProva::testo_firma(284.92) == "285");     // l'istantanea del nodo 80: «10 284,9»
    CHECK(VoloProva::testo_firma(2436.2) == "2436");    // e «PAR 102436,2»
    CHECK(VoloProva::testo_firma(30000.0) == "30000");
    CHECK(VoloProva::testo_firma(123456.0) == "99999");
    // per ogni firma da un centesimo a centomila metri quadri la scritta ha al più cinque lettere, e fra dove comincia e dove finiscono i
    // chilometri resta almeno una lettera
    int larga = 0;
    for (double s = 0.01; s < 2.0e5; s *= 1.013) {
        const std::string t = VoloProva::testo_firma(s);
        CAPTURE(s);
        CAPTURE(t);
        CHECK(t.size() <= 5);
        larga = std::max(larga, fosforo.misura(t));
        CHECK(VoloProva::RCS_COLONNA_M2 - fosforo.misura(t) >= VoloProva::RCS_COLONNA_KM + 6);
    }
    CHECK(VoloProva::RCS_COLONNA_M2 - fosforo.misura("M²") >= VoloProva::RCS_COLONNA_KM + 6);
    CHECK(VoloProva::RCS_COLONNA_M2 <= 128 - 4);   // dentro la pagina
    // la pagina vera, nella scena dell'istantanea: vicino alla batteria della slice, con le schegge nel rivestimento (firma ×30) e una baia bloccata
    // aperta. Si guardano i punti: nella colonna vuota fra KM e M², sulle righe dei radar, non c'è niente
    VoloProva v(DATI);
    RegoleVolo r = v.regole();
    r.guasti_avionica = false;
    v.imposta_regole(r);
    v.imposta_partenza(50.18, 9.60, 5000.0, 90.0);
    ComandiBanco c;
    c.volo.quota = true;
    v.passo(c, DT);
    passi(v, 118.0);
    MESSAGE("moltiplicatore dei danni sulla firma: ", v.sistemi().moltiplica_sigma(), "; baie aperte: ", v.baie_aperte());
    CHECK(v.sistemi().moltiplica_sigma() == 30.0);
    ComandiBanco c0;
    v.premi_tasto_mfd_prova(0, VoloProva::MET, c0, VoloProva::RCS);
    if (v.pagina(0) != VoloProva::RCS) v.premi_tasto_mfd_prova(0, v.pagina(0), c0, VoloProva::RCS);
    REQUIRE(v.pagina(0) == VoloProva::RCS);
    Tela t;
    v.disegna(t, 1.0, {});
    foto(v, "pagina_rcs_firma");
    const Rettangolo z = v.cockpit().interno("frontale", "mfd_s");
    REQUIRE(z.w > 0);
    const int sfondo = t.at(z.x + VoloProva::RCS_COLONNA_KM + 3, z.y + 41);
    int sporchi = 0, scritti = 0;
    for (int y = 41; y < 88; ++y) {
        for (int x = VoloProva::RCS_COLONNA_KM + 1; x < VoloProva::RCS_COLONNA_KM + 6; ++x) sporchi += t.at(z.x + x, z.y + y) != sfondo;
        for (int x = VoloProva::RCS_COLONNA_KM + 6; x <= VoloProva::RCS_COLONNA_M2; ++x) scritti += t.at(z.x + x, z.y + y) != sfondo;
    }
    CHECK(sporchi == 0);
    CHECK(scritti > 40);   // le firme ci sono
}

// --- i comandi sull'unità di proiezione dell'HUD (0.80.1) ---

TEST_CASE("unità dell'HUD: i quattro comandi esistono, stanno sulla faccia dell'unità nel frontale e nella vista alta, e non toccano vetro né palpebra") {
    const Cockpit cabina(DATI);
    const std::vector<std::string> ID = {"hud_lum", "hud_setka", "hud_filtro", "hud_fkp"};
    std::vector<Cockpit::ElementoPannello> miei;
    for (const auto& e : Cockpit::elementi())
        if (e.zona == "unita_hud") miei.push_back(e);
    REQUIRE(miei.size() == ID.size());
    for (std::size_t i = 0; i < ID.size(); ++i) CHECK(std::string(miei[i].id) == ID[i]);
    using T = Cockpit::TipoElemento;
    CHECK(miei[0].tipo == T::rotante);
    CHECK(miei[0].posizioni == 4);
    CHECK(miei[0].iniziale == 3);   // parte a piena luminosità
    CHECK(miei[1].tipo == T::pulsante);
    CHECK(miei[2].tipo == T::leva);
    CHECK(miei[2].iniziale == 0);   // giorno
    CHECK(miei[3].tipo == T::strumento);
    for (const char* vista : {"frontale", "alta"}) {
        CAPTURE(vista);
        const Rettangolo u = cabina.zona(vista, "unita_hud"), mondo = cabina.zona(vista, "mondo"), vetro = cabina.telaio_vetro_hud(vista);
        REQUIRE(u.w > 0);
        CHECK(dentro(u, mondo));
        CHECK_FALSE(urta(u, vetro));
        CHECK(u.y >= vetro.y + vetro.h);              // sotto il vetro
        CHECK(u.y + u.h <= mondo.y + mondo.h);        // sopra la palpebra (o la striscia)
        if (const Rettangolo pal = cabina.zona(vista, "palpebra"); pal.w > 0) CHECK_FALSE(urta(u, pal));
        // la faccia sta dentro il trapezio dell'unità: fra 68 punti a sinistra e a destra dell'asse in alto, 34 punti sopra il fondo del mondo
        CHECK(u.x >= mezzo_x(mondo) - 68);
        CHECK(u.x + u.w <= mezzo_x(mondo) + 68);
        CHECK(u.y >= mondo.y + mondo.h - 34);
        std::vector<Rettangolo> r;
        for (const auto& e : miei) r.push_back({u.x + e.x, u.y + e.y, e.w, e.h});
        for (std::size_t i = 0; i < r.size(); ++i) {
            CAPTURE(ID[i]);
            CHECK(dentro(r[i], u));
            for (std::size_t j = i + 1; j < r.size(); ++j) CHECK_FALSE(urta(r[i], r[j]));
            // il clic al centro trova lui; e nessun altro elemento del cockpit sta lì sotto
            const auto c = cabina.comando_sotto(vista, r[i].x + r[i].w / 2, r[i].y + r[i].h / 2, nullptr);
            CHECK(c.id == ID[i]);
            for (const auto& e : Cockpit::elementi()) {
                if (e.zona == "unita_hud") continue;
                const Rettangolo z = cabina.zona(vista, e.zona);
                if (z.w <= 0) continue;
                CHECK_FALSE(urta(r[i], e.w > 0 ? Rettangolo{z.x + e.x, z.y + e.y, e.w, e.h} : z));
            }
        }
    }
    // guardando in basso (F7), di fianco, nelle console, nel sensore e nella carta l'unità non si vede: niente comandi
    for (const char* vista : {"basso", "fianco_s", "fianco_d", "console_s", "console_d", "sensore", "carta"}) {
        CAPTURE(vista);
        CHECK(cabina.zona(vista, "unita_hud").w == 0);
    }
}

TEST_CASE("unità dell'HUD: il clic sulla griglia fa quel che fa il tasto; luminosità e filtro cambiano il disegno e non il volo; coi nastri di prima il clic non fa niente") {
    const auto centro = [](const VoloProva& v, const std::string& id, int dx = 0) {
        const Rettangolo u = v.cockpit().zona("frontale", "unita_hud");
        for (const auto& e : Cockpit::elementi())
            if (e.zona == "unita_hud" && e.id == id) return ClicSchermo{ClicSchermo::Tipo::sinistro, u.x + e.x + e.w / 2 + dx, u.y + e.y + e.h / 2};
        return ClicSchermo{};
    };
    const auto prepara = [](VoloProva& v, bool regola = true) {
        RegoleVolo r = v.regole();
        r.guasti_avionica = false;
        r.correzioni_0801 = regola;
        v.imposta_regole(r);
        davanti_all_hpi(v, 9000.0, 1200.0);
        ComandiBanco c;
        c.volo.quota = true;
        v.passo(c, DT);
        passi(v, 1.0);
        premi(v, &ComandiBanco::primo_scatto);
    };
    using M = VoloProva::ModoHud;
    // la griglia: col tasto e col clic, lo stesso modo e la stessa impronta; un secondo clic la toglie
    std::uint64_t col_tasto = 0, col_clic = 0;
    {
        VoloProva v(DATI);
        prepara(v);
        CHECK(v.modo_hud() != M::setka);
        CHECK_FALSE(v.strumenti().hud_griglia);
        premi(v, &ComandiBanco::griglia);
        CHECK(v.modo_hud() == M::setka);
        CHECK(v.strumenti().hud_griglia);   // la levetta la segue
        passi(v, 2.0);
        col_tasto = v.impronta();
    }
    {
        VoloProva v(DATI);
        prepara(v);
        ComandiBanco c;
        c.clic = centro(v, "hud_setka");
        REQUIRE(c.clic.tipo == ClicSchermo::Tipo::sinistro);
        v.passo(c, DT);
        CHECK(v.modo_hud() == M::setka);
        CHECK(v.strumenti().hud_griglia);
        passi(v, 2.0);
        col_clic = v.impronta();
        v.passo(c, DT);
        CHECK(v.modo_hud() != M::setka);
        CHECK_FALSE(v.strumenti().hud_griglia);
    }
    CHECK(col_tasto == col_clic);
    // luminosità e filtro: le posizioni cambiano, la simbologia si scurisce, l'impronta resta quella di chi non li ha toccati
    const auto verdi = [](VoloProva& v, int gradino) {
        Tela t;
        v.disegna(t, 1.0, {});
        const Rettangolo g = v.vetro_hud();
        int n = 0;
        for (int y = g.y; y < g.y + g.h; ++y)
            for (int x = g.x; x < g.x + g.w; ++x) n += t.at(x, y) == blocco::HUD + gradino;
        return n;
    };
    std::uint64_t toccati = 0, intatti = 0;
    {
        VoloProva v(DATI);
        prepara(v);
        passi(v, 3.0);
        intatti = v.impronta();
    }
    {
        VoloProva v(DATI);
        prepara(v);
        CHECK(v.pannello("hud_lum", -1) == 3);
        CHECK(v.pannello("hud_filtro", -1) == 0);
        const int pieni = verdi(v, 6);
        CHECK(pieni > 1000);
        foto(v, "unita_hud_frontale");
        // la manopola a sinistra: tre scatti in giù, e non oltre
        ComandiBanco giu;
        giu.clic = centro(v, "hud_lum", -6);
        v.passo(giu, DT);
        CHECK(v.pannello("hud_lum") == 2);
        CHECK(verdi(v, 6) < pieni / 4);   // il verde pieno resta solo dov'era il chiaro
        CHECK(verdi(v, 5) >= pieni * 3 / 4);
        v.passo(giu, DT), v.passo(giu, DT), v.passo(giu, DT);
        CHECK(v.pannello("hud_lum") == 0);
        CHECK(verdi(v, 6) == 0);
        CHECK(verdi(v, 3) >= pieni * 3 / 4);
        foto(v, "unita_hud_lum_bassa");
        ComandiBanco su;
        su.clic = centro(v, "hud_lum", 6);
        v.passo(su, DT), v.passo(su, DT), v.passo(su, DT), v.passo(su, DT);
        CHECK(v.pannello("hud_lum") == 3);
        CHECK(verdi(v, 6) > pieni * 9 / 10);   // di nuovo piena (la simbologia intanto si è mossa di qualche punto)
        // il filtro di notte: un gradino in meno e niente bordo scuro
        ComandiBanco f;
        f.clic = centro(v, "hud_filtro");
        v.passo(f, DT);
        CHECK(v.pannello("hud_filtro") == 1);
        CHECK(verdi(v, 6) < pieni / 4);
        foto(v, "unita_hud_filtro_notte");
        // il fotoregistratore: la spia segue il registratore, e il clic lo legge senza cambiarlo
        CHECK(v.strumenti().hud_registra);
        ComandiBanco k;
        k.clic = centro(v, "hud_fkp");
        v.passo(k, DT);
        CHECK(v.strumenti().hud_registra);
        CHECK(v.registratore_acceso());
        CHECK(v.lettura("hud_fkp").find("PRENDE IMMAGINI") != std::string::npos);
        v.prova_pannello("reg", 0);
        CHECK_FALSE(v.strumenti().hud_registra);
        CHECK(v.lettura("hud_fkp").find("NON REGISTRA") != std::string::npos);
        v.prova_pannello("reg", 1);
        // dieci passi di clic in tutto: gli stessi passi a chi non ha toccato niente
        VoloProva w(DATI);
        prepara(w);
        passi(w, 10.0 / 60.0);
        passi(v, 3.0), passi(w, 3.0);
        toccati = v.impronta();
        CHECK(toccati == w.impronta());
        // ogni comando ha il suo cartellino
        for (const char* id : {"hud_lum", "hud_setka", "hud_filtro"}) CHECK(VoloProva::aiuto_comando(id).size() > 20);
        CHECK(v.testo_strumento("hud_fkp").find("ФКП") != std::string::npos);
    }
    (void)intatti;
    // la vista alta, per l'istantanea: l'unità è in fondo al mondo, coi bracci lunghi
    {
        VoloProva v(DATI);
        prepara(v);
        v.scegli_vista("alta");
        foto(v, "unita_hud_alta");
    }
    // coi nastri di prima (regola spenta) lì non c'era niente: il clic non muove la griglia né le posizioni
    {
        VoloProva v(DATI);
        prepara(v, false);
        for (const char* id : {"hud_setka", "hud_lum", "hud_filtro", "hud_fkp"}) {
            ComandiBanco c;
            c.clic = centro(v, id, -6);
            v.passo(c, DT);
        }
        CHECK(v.modo_hud() != M::setka);
        CHECK(v.pannello("hud_lum", -1) == 3);
        CHECK(v.pannello("hud_filtro", -1) == 0);
    }
}
