#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <string>

#include "carico.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "guidate.hpp"
#include "localizzatore.hpp"
#include "nucleo/terreno.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Le guidate aria-superficie (nodo 77, regola guidate_077): il cercatore TV con luce, contrasto, cardano e baia; la perdita dopo il lancio; la Kr cieca
// negli ultimi 100 m; la Kh-29L e la KAB-1500L coi codici laser; il laser spento prima dell'impatto; il localizzatore e la Kh-58 con la testa e la
// memoria; le velocità tarate; il determinismo; le pagine e l'HUD dentro i loro bordi; la regola spenta come la 0.76.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;

// PRIZRAK_FOTO_GUIDATE=cartella: le istantanee della consegna (la pagina TV del cercatore, il modo ПРГ) si salvano, per guardarle
void foto(VoloProva& v, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_GUIDATE");
    if (!c) return;
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
}
bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
CaricoBaia baia(const char* arma, int quante, int codice = CODICE_DI_SERIE, const char* testa = "") {
    CaricoBaia b;
    b.arma = arma, b.quante = quante, b.codice = codice, b.testa = testa;
    return b;
}
RegoleVolo senza_danni() {
    RegoleVolo r;
    r.danni = 2;   // la batteria spara: qui contano le armi del Prizrak
    return r;
}
// a ovest dell'HPI della sezione A, a quella distanza e quota sul terreno, prua est (come prove_aggancio.cpp)
void davanti_all_hpi(VoloProva& v, double a_ovest_m, double quota_m) {
    const double lat = 50.18 + 56.6 / 111320.0, lon = 10.10 + (-28.3 - a_ovest_m) / (111320.0 * std::cos(50.18 * G));
    v.imposta_partenza(lat, lon, quota_m, 90.0);
}
int radar_di(const VoloProva& v, const std::string& nome) {
    const auto& r = v.difesa()->radar();
    for (std::size_t i = 0; i < r.size(); ++i)
        if (r[i]->dati().nome.find(nome) != std::string::npos) return static_cast<int>(i);
    return -1;
}
// SAU in quota, torretta fuori (4 s)
void prepara(VoloProva& v) {
    ComandiBanco c;
    c.volo.quota = true;
    c.torretta = true;
    v.passo(c, DT);
    c = {};
    for (int i = 0; i < 4 * 60 + 2; ++i) v.passo(c, DT);
}
// la torretta su un punto del terreno davanti, che dall'asse dell'aereo si veda `sotto_deg` gradi sotto (il cercatore della Kh-29 nella baia vede
// da 23° in giù, il suo cardano arriva a 30°)
std::array<double, 3> punta_davanti(VoloProva& v, double sotto_deg) {
    const auto& s = v.aereo().stato();
    const auto av = v.aereo().verso_mondo({1, 0, 0});
    const double becc = std::asin(std::clamp(av[2], -1.0, 1.0)) / G;   // muso su: positivo
    const double giu = (sotto_deg - becc) * G, ah = std::hypot(av[0], av[1]);
    double d = (s.z - v.terreno().quota(s.x, s.y)) / std::tan(giu);
    std::array<double, 3> p{};
    for (int k = 0; k < 4; ++k) {   // il terreno non è piano: tre ritocchi
        p = {s.x + av[0] / ah * d, s.y + av[1] / ah * d, 0.0};
        p[2] = v.terreno().quota(p[0], p[1]);
        d = (s.z - p[2]) / std::tan(giu);
    }
    v.punta_torretta_su(p[0], p[1], p[2]);
    return p;
}
std::array<double, 3> punto_davanti(VoloProva& v, double sotto_deg) {
    prepara(v);
    return punta_davanti(v, sotto_deg);
}
// apre le baie e aspetta che siano aperte
void apri_baie(VoloProva& v) {
    ComandiBanco c;
    c.baie = true;
    v.passo(c, DT);
    c = {};
    for (int i = 0; i < 160 && !v.baie_aperte(); ++i) v.passo(c, DT);
}
void premi_agg_arma(VoloProva& v) {
    ComandiBanco k;
    v.premi_tasto_mfd_prova(1, VoloProva::ARMA, k, 2);
}
// fa passare i passi finché non vola più niente; restituisce il punto d'impatto più vicino a p (−1 se niente è caduto)
double lascia_cadere(VoloProva& v, const std::array<double, 3>& p, int passi_max = 60 * 120) {
    ComandiBanco c;
    c.volo.quota = true;
    for (int i = 0; i < passi_max && !v.bombe().empty(); ++i) v.passo(i == 0 ? c : ComandiBanco{}, DT);
    double meglio = -1.0;
    for (const auto& q : v.impatti())
        if (meglio < 0.0 || std::hypot(q[0] - p[0], q[1] - p[1]) < meglio) meglio = std::hypot(q[0] - p[0], q[1] - p[1]);
    return meglio;
}
}  // namespace

TEST_CASE("guidate: le famiglie del lotto e le velocità tarate dentro i valori dichiarati") {
    const Armeria armi = Armeria::carica(DATI + "/armi");
    CHECK(famiglia(armi.trova("kh29t")->d) == Famiglia::tv);
    CHECK(famiglia(armi.trova("kab500kr")->d) == Famiglia::tv);
    CHECK(famiglia(armi.trova("kh29l")->d) == Famiglia::laser_prima);
    CHECK(famiglia(armi.trova("kab1500l")->d) == Famiglia::laser_dopo);
    CHECK(famiglia(armi.trova("kab500l")->d) == Famiglia::laser_dopo);
    CHECK(famiglia(armi.trova("kh58")->d) == Famiglia::antiradar);
    CHECK(famiglia(armi.trova("fab500m62")->d) == Famiglia::nessuna);
    // lanciate a 250 m/s in volo livellato da 1000 m, sul motore del gioco (dossier 29 §5.4, §5.5)
    static const Terreno t = Terreno::piatto(301, 500.0, 0.0);
    const Ambito a{&t};
    const auto picco = [&](const DatiArma& d, double h) {
        Ordigno o;
        o.d = &d, o.massa = d.massa, o.z = h, o.vx = 250.0;
        double v = 0.0;
        const Riferimento nessuno;
        for (int i = 0; i < 60 * 40 && o.esito == EsitoOrdigno::in_volo; ++i) {
            Balistica::avanza(o, DT, nessuno, nessuno, a);
            v = std::max(v, std::sqrt(o.vx * o.vx + o.vy * o.vy + o.vz * o.vz));
        }
        return v;
    };
    for (const char* n : {"kh29t", "kh29l"}) {
        const double v = picco(armi.trova(n)->d, 1000.0);
        MESSAGE(n, " da 1000 m a 250 m/s: picco ", v, " m/s");
        CHECK(v > 420.0);   // la T dichiara 450 m/s [B]; col motore [M] il Δv è 220 m/s
        CHECK(v < 720.0);   // la massima dichiarata [B]
    }
    // la Kh-58 in volo livellato, senza profilo: il picco per quota di lancio (i numeri del commento di kh58.toml e del README)
    const DatiArma& kh58 = armi.trova("kh58")->d;
    for (const double h : {200.0, 10000.0}) MESSAGE("Kh-58 da ", h, " m: picco ", picco(kh58, h), " m/s");
    const double v58 = picco(kh58, 5000.0);
    MESSAGE("Kh-58 da 5000 m: picco ", v58, " m/s");
    CHECK(v58 > 600.0);
    CHECK(v58 < 1195.0);   // [M]
    // la portata con il profilo di salita: 40 km da 200 m e 70 km da 5 km [M], dentro i 200 s della batteria
    struct Corsa {
        double t = 0.0, scarto = 0.0, picco = 0.0;
        EsitoOrdigno esito = EsitoOrdigno::in_volo;
    };
    const auto profilo = [&](double h, double d) {
        Ordigno o;
        o.d = &kh58, o.massa = kh58.massa, o.z = h, o.vx = 250.0;
        bool tuffo = false;
        Corsa q;
        for (int i = 0; i < 60 * 250 && o.esito == EsitoOrdigno::in_volo; ++i) {
            const std::array<double, 3> l{d - o.x, -o.y, -o.z}, vv{o.vx, o.vy, o.vz};
            const double c = (l[0] * vv[0] + l[1] * vv[1] + l[2] * vv[2]) / (std::sqrt(l[0] * l[0] + l[1] * l[1] + l[2] * l[2]) * std::sqrt(vv[0] * vv[0] + vv[1] * vv[1] + vv[2] * vv[2]));
            if (o.t > 1.0 && std::acos(std::min(c, 1.0)) / G >= TUFFO_KH58_DEG) tuffo = true;
            const double lh = std::max(std::hypot(l[0], l[1]), 1.0);
            const Riferimento r = tuffo ? Riferimento{true, d, 0.0, 0.0, 0, 0, 0}
                                        : Riferimento{true, o.x + l[0] / lh * 1e4, o.y + l[1] / lh * 1e4, o.z + 1e4 * std::tan(SALITA_KH58_DEG * G), 0, 0, 0};
            Balistica::avanza(o, DT, r, Riferimento{true, d, 0.0, 0.0, 0, 0, 0}, a);
            q.picco = std::max(q.picco, std::sqrt(o.vx * o.vx + o.vy * o.vy + o.vz * o.vz));
        }
        q.t = o.t, q.scarto = std::hypot(o.ex - d, o.ey), q.esito = o.esito;
        return q;
    };
    const Corsa c40 = profilo(200.0, 40000.0);
    MESSAGE("Kh-58 a 40 km da 200 m: ", c40.t, " s, a ", c40.scarto, " m, picco ", c40.picco, " m/s");
    CHECK(c40.esito == EsitoOrdigno::esploso_prossimita);
    CHECK(c40.t < kh58.tempo_max);
    const Corsa c70 = profilo(5000.0, 70000.0);
    MESSAGE("Kh-58 a 70 km da 5000 m: ", c70.t, " s, a ", c70.scarto, " m, picco ", c70.picco, " m/s");
    CHECK(c70.esito == EsitoOrdigno::esploso_prossimita);
    CHECK(c70.t < kh58.tempo_max);
    // i picchi col profilo sono quelli scritti in kh58.toml, nel README e nel manuale (0.77.1: un numero solo per misura)
    CHECK(c40.picco == doctest::Approx(590.0).epsilon(0.005));
    CHECK(c70.picco == doctest::Approx(669.0).epsilon(0.005));
    const Corsa c10 = profilo(10000.0, 70000.0);
    MESSAGE("Kh-58 a 70 km da 10000 m: ", c10.t, " s, a ", c10.scarto, " m, picco ", c10.picco, " m/s");
}

TEST_CASE("guidate: il cercatore TV vede solo con la baia aperta, nella sua apertura, con luce, contrasto, cardano e portata") {
    const Armeria armi = Armeria::carica(DATI + "/armi");
    const DatiBaie baie = DatiBaie::carica(DATI + "/aerei/prizrak/baie.toml");
    const DatiArma& t = armi.trova("kh29t")->d;
    const DatiArma& kr = armi.trova("kab500kr")->d;
    VistaTv v;
    v.lux = 20000.0, v.contrasto = 0.4, v.fuori_asse_deg = 26.0, v.distanza_m = 6000.0, v.baia_aperta = true, v.dalla_baia = true, v.torretta_punto = true;
    CHECK(vede_tv(t, v, true).vede);
    const auto motivo = [&](const DatiArma& d, VistaTv q) { return vede_tv(d, q, true).motivo; };
    VistaTv q = v;
    q.baia_aperta = false;
    CHECK(motivo(t, q) == "BAIA CHIUSA");
    q = v, q.dalla_baia = false;
    CHECK(motivo(t, q) == "FUORI DALLA BAIA");
    q = v, q.lux = 30.0;   // di notte: sotto i 50 lux, anche con la BL della torretta
    CHECK(motivo(t, q) == "LUCE");
    q = v, q.contrasto = 0.18;
    CHECK(motivo(t, q) == "CONTRASTO");   // la T vuole 0,2
    CHECK(vede_tv(kr, q, true).vede);     // la Kr si accontenta di 0,15
    q = v, q.fuori_asse_deg = 35.0;
    CHECK(motivo(t, q) == "CARDANO");     // 30° la T (STIMA), 40° la Kr [M]
    CHECK(vede_tv(kr, q, true).vede);
    q = v, q.distanza_m = 13000.0;
    CHECK(motivo(t, q) == "PORTATA");
    CHECK(vede_tv(kr, q, true).vede);     // la Kr aggancia fino a 16 km con 10 km di visibilità
    q.visibilita_m = 5000.0;
    CHECK(motivo(kr, q) == "PORTATA");
    q = v, q.nube = true;
    CHECK(motivo(t, q) == "NUBE");
    q = v, q.coperto = 0.5;
    CHECK(motivo(t, q) == "FUMO");
    q = v, q.torretta_punto = false;
    CHECK(motivo(t, q) == "SERVE IL PUNTO");
    // la geometria della baia: la Kh-29 nella B1 vede da 23° sotto l'asse in avanti, la Kr da 14°, la Kh-58 (4,8 m) quasi solo in giù
    const DatiBaia& b1 = baie.baie[0];
    MESSAGE("dalla baia, in avanti: Kh-29 ", minimo_avanti_deg(b1, t.lunghezza), "°, Kr ", minimo_avanti_deg(b1, kr.lunghezza), "°; di lato ", minimo_lato_deg(b1), "°");
    CHECK(minimo_avanti_deg(b1, t.lunghezza) == doctest::Approx(23.4).epsilon(0.02));
    CHECK(minimo_avanti_deg(b1, kr.lunghezza) == doctest::Approx(13.7).epsilon(0.02));
    const auto dir = [](double sotto, double destra) {
        const double c = std::cos(sotto * G);
        return std::array<double, 3>{c * std::cos(destra * G), c * std::sin(destra * G), std::sin(sotto * G)};
    };
    CHECK(vista_dalla_baia(b1, t.lunghezza, dir(26.0, 0.0)));
    CHECK_FALSE(vista_dalla_baia(b1, t.lunghezza, dir(20.0, 0.0)));
    CHECK(vista_dalla_baia(b1, t.lunghezza, dir(90.0, 0.0)));
    CHECK_FALSE(vista_dalla_baia(b1, t.lunghezza, dir(26.0, 60.0)));   // di lato il bordo della baia copre
    CHECK(vista_dalla_baia(b1, kr.lunghezza, dir(16.0, 0.0)));
}

TEST_CASE("guidate: la Kh-29T aggancia dopo AGG. ARMA solo con la baia aperta, di giorno; lanciata, cade sul punto") {
    VoloProva v(DATI);
    v.imposta_regole(senza_danni());
    CaricoMissione c;
    c.baie[0] = baia("kh29t", 1);
    v.imposta_carico(c);
    davanti_all_hpi(v, 12000.0, 2000.0);
    REQUIRE(v.arma_scelta().v);
    CHECK(v.famiglia_scelta() == Famiglia::tv);
    punto_davanti(v, 25.0);
    premi_agg_arma(v);
    CHECK(v.pagina_cercatore());
    ComandiBanco k;
    for (int i = 0; i < 60; ++i) v.passo(k, DT);
    // la baia è chiusa: il cercatore non vede, e non si lancia
    CHECK(v.cercatore().motivo == "BAIA CHIUSA");
    ComandiBanco s;
    s.sgancio = true;
    v.passo(s, DT);
    CHECK(nel_registro(v, "LANCIO NEGATO: CERCATORE NON AGGANCIATO (BAIA CHIUSA)"));
    CHECK(v.bombe().empty());
    apri_baie(v);
    // aperta la baia, la torretta è mascherata e tiene il punto in memoria: il cercatore lo prende da lì
    const auto p = punta_davanti(v, 24.5);
    for (int i = 0; i < 360 && v.cercatore().stato != VoloProva::CercatoreArma::Stato::agganciato; ++i) v.passo(k, DT);
    CAPTURE(v.cercatore().motivo);
    REQUIRE(v.cercatore().stato == VoloProva::CercatoreArma::Stato::agganciato);
    CHECK(nel_registro(v, "CERCATORE Kh-29T: AGGANCIATO"));
    CHECK(v.lancio_consentito());   // ПР: agganciato, dentro le portate e la quota
    v.scegli_pagina(1, VoloProva::TV);
    foto(v, "tv_cercatore_kh29t");
    v.ingrandisci("mfd_d", 400, 396);
    foto(v, "tv_cercatore_kh29t_2x");
    ComandiBanco esc;
    esc.indietro = true;
    v.passo(esc, DT);
    REQUIRE_FALSE(v.ingrandita());
    v.passo(s, DT);
    REQUIRE(v.bombe().size() == 1);
    CHECK(nel_registro(v, "LANCIO Kh-29T N. 1 · B1"));
    CHECK(v.armi_in_baia(0) == 0);
    const double d = lascia_cadere(v, p);
    MESSAGE("Kh-29T da 2000 m, 25° sotto l'asse: ", d, " m dal punto");
    REQUIRE(d >= 0.0);
    CHECK(d < 10.0);
}

TEST_CASE("guidate: di notte il cercatore TV non aggancia, nemmeno con la torretta in BL") {
    VoloProva v(DATI);
    v.imposta_regole(senza_danni());
    CaricoMissione c;
    c.baie[1] = baia("kab500kr", 2);
    v.imposta_carico(c);
    v.imposta_sole(290, 1.0, 50.5, 10.0);   // l'una di notte, il 17 ottobre
    davanti_all_hpi(v, 12000.0, 2000.0);
    REQUIRE(v.lux() < 50.0);
    prepara(v);
    apri_baie(v);
    punta_davanti(v, 20.0);
    premi_agg_arma(v);
    ComandiBanco k;
    for (int i = 0; i < 120; ++i) v.passo(k, DT);
    CHECK(v.cercatore().motivo == "LUCE");
    CHECK(v.cercatore().stato != VoloProva::CercatoreArma::Stato::agganciato);
    CHECK_FALSE(v.lancio_consentito());
}

TEST_CASE("guidate: dopo il lancio il fumo sul bersaglio fa perdere la Kh-29T, che va dritta; la Kr è cieca negli ultimi 100 m") {
    for (const char* arma : {"kh29t", "kab500kr"}) {
        CAPTURE(arma);
        VoloProva v(DATI);
        v.imposta_regole(senza_danni());
        CaricoMissione c;
        c.baie[std::string(arma) == "kh29t" ? 0 : 1] = baia(arma, std::string(arma) == "kh29t" ? 1 : 2);
        v.imposta_carico(c);
        davanti_all_hpi(v, 12000.0, 2000.0);
        prepara(v);
        apri_baie(v);
        const auto p = punta_davanti(v, std::string(arma) == "kh29t" ? 24.5 : 20.0);
        premi_agg_arma(v);
        ComandiBanco k;
        for (int i = 0; i < 360 && v.cercatore().stato != VoloProva::CercatoreArma::Stato::agganciato; ++i) v.passo(k, DT);
        CAPTURE(v.cercatore().motivo);
        REQUIRE(v.cercatore().stato == VoloProva::CercatoreArma::Stato::agganciato);
        ComandiBanco s;
        s.sgancio = true;
        v.passo(s, DT);
        REQUIRE(v.bombe().size() == 1);
        if (std::string(arma) == "kh29t") {
            for (int i = 0; i < 90; ++i) v.passo(k, DT);
            REQUIRE_FALSE(v.guide().empty());
            CHECK_FALSE(v.guide().front().persa);   // un secondo e mezzo dopo il lancio lo vede ancora
            // tre scoppi sul punto: polvere e fumo oltre il 40% del campo
            for (int n = 0; n < 3; ++n) v.prova_fumo(p[0] + 5.0 * n, p[1], p[2]);
            // la guida dell'arma c'è finché l'arma vola: lo stato si legge in volo, non dopo l'impatto
            bool persa = false;
            for (int i = 0; i < 30 * 60 && !v.bombe().empty(); ++i) {
                v.passo(k, DT);
                if (!v.guide().empty() && v.guide().front().persa) persa = true;
            }
            CHECK(persa);
            CHECK(v.guide().empty());   // caduta l'arma, la sua guida non resta
            CHECK(nel_registro(v, "Kh-29T N. 1: BERSAGLIO PERSO (FUMO), VA DRITTA"));
            double d = -1.0;
            for (const auto& q : v.impatti()) d = std::hypot(q[0] - p[0], q[1] - p[1]);
            MESSAGE("Kh-29T persa nel fumo: ", d, " m dal punto");
            CHECK(d > 10.0);
        } else {
            // negli ultimi 100 m il cercatore non guida più; prima sì
            bool guidata_prima = false, guidata_dopo = false;
            for (int i = 0; i < 60 * 60 && !v.bombe().empty(); ++i) {
                v.passo(k, DT);
                if (v.bombe().empty()) break;
                const Ordigno& b = v.bombe().front();
                const double dist = std::sqrt((b.x - p[0]) * (b.x - p[0]) + (b.y - p[1]) * (b.y - p[1]) + (b.z - p[2]) * (b.z - p[2]));
                if (dist > 150.0 && b.guidato) guidata_prima = true;
                if (dist < CIECA_KR_M - 10.0 && b.guidato) guidata_dopo = true;   // un passo è 4 m: il riferimento è di inizio passo
            }
            CHECK(guidata_prima);
            CHECK_FALSE(guidata_dopo);
            double d = -1.0;
            for (const auto& q : v.impatti()) d = std::hypot(q[0] - p[0], q[1] - p[1]);
            MESSAGE("KAB-500Kr cieca negli ultimi 100 m: ", d, " m dal punto");
            CHECK(d >= 0.0);
            CHECK(d < 15.0);
        }
    }
}

TEST_CASE("guidate: la Kh-29L non vede la macchia col codice sbagliato; con la baia aperta la torretta è mascherata dove guarda il cercatore") {
    // Il limite vero del Prizrak: a baie aperte la torretta non vede in avanti fino a −35° entro ±20° (concept 02 §2), e il cercatore della Kh-29L
    // vede la macchia solo entro 30° dall'asse [A] e, dalla baia, da 23° in giù. Le due zone non si toccano: col suo laser il Prizrak non la aggancia.
    // Per questo dalla 0.77 la Kh-29L è fuori dal carico (decisione dell'utente del 9/11/2026): qui la monta la prova, a mano
    VoloProva v(DATI);
    v.imposta_regole(senza_danni());
    CaricoMissione c;
    c.baie[0] = baia("kh29l", 1, 3);   // K3 al carico
    v.imposta_carico(c);
    davanti_all_hpi(v, 12000.0, 2000.0);
    CHECK(v.famiglia_scelta() == Famiglia::laser_prima);
    prepara(v);
    ComandiBanco las;
    las.laser = true;
    v.passo(las, DT);
    ComandiBanco k;
    const auto tieni = [&](int n) {
        for (int i = 0; i < n; ++i) {
            punta_davanti(v, 25.0);
            v.passo(k, DT);
        }
    };
    tieni(10);
    REQUIRE(v.laser_acceso());
    REQUIRE(v.macchia());
    CHECK(v.cercatore().motivo == "CODICE");   // il laser è in K2
    // C+ sulla pagina LASER: K3, il codice giusto; ora manca la baia
    v.premi_tasto_mfd_prova(1, VoloProva::LASER, k, 1);
    CHECK(v.codice_laser() == 3);
    tieni(10);
    CHECK(v.cercatore().motivo == "BAIA CHIUSA");
    CHECK_FALSE(v.lancio_consentito());
    apri_baie(v);
    tieni(10);
    CHECK(v.mascherata());
    CHECK(v.cercatore().motivo == "MACCHIA COPERTA");
    // più in basso la torretta vede, ma il cercatore no: fuori dal suo cardano
    for (int i = 0; i < 90; ++i) {
        punta_davanti(v, 40.0);
        v.passo(k, DT);
    }
    CHECK_FALSE(v.mascherata());
    CHECK(v.cercatore().motivo == "CARDANO");
    ComandiBanco s;
    s.sgancio = true;
    v.passo(s, DT);
    CHECK(nel_registro(v, "LANCIO NEGATO: CERCATORE NON AGGANCIATO"));
    CHECK(v.bombe().empty());
}

TEST_CASE("guidate: la KAB-1500L va come la KAB-500L, col suo consenso; col codice sbagliato cade balistica") {
    // K2 giusto; K4 sbagliato; K2 col laser spento un secondo dopo che AUTO l'ha acceso (12 s prima dell'impatto)
    for (const int caso : {0, 1, 2}) {
        const int codice = caso == 1 ? 4 : 2;
        CAPTURE(caso);
        VoloProva v(DATI);
        v.imposta_regole(senza_danni());
        CaricoMissione c;
        c.baie[0] = baia("kab1500l", 1, codice);
        v.imposta_carico(c);
        davanti_all_hpi(v, 7000.0, 1500.0);
        REQUIRE(v.arma_scelta().v);
        CHECK(v.kab_scelta());
        CHECK(v.arma_indice() == &v.arma_scelta().v->d);
        ComandiBanco q;
        q.volo.quota = true;
        q.torretta = true;
        v.passo(q, DT);
        q = {};
        for (int i = 0; i < 4 * 60 + 2; ++i) v.passo(q, DT);
        int hpi = -1;
        for (std::size_t e = 0; e < v.difesa()->elementi().size(); ++e)
            if (v.difesa()->elementi()[e].nome == "HPI della sezione A") hpi = static_cast<int>(e);
        REQUIRE(hpi >= 0);
        const Istanza& h = v.difesa()->istanze()[v.difesa()->elementi()[static_cast<std::size_t>(hpi)].istanza];
        const std::array<double, 3> p{h.x, h.y, h.z};
        v.punta_torretta_su(p[0], p[1], p[2]);
        ComandiBanco auto_laser;
        v.premi_tasto_mfd_prova(1, VoloProva::LASER, auto_laser, 2);   // AUTO: il laser a T−12
        bool partita = false;
        for (int i = 0; i < 60 * 60 && !partita; ++i) {
            ComandiBanco c2;
            if (v.impatto_previsto()) {
                c2.volo.pedaliera_analogica = true;
                c2.volo.pedaliera = std::clamp(0.02 * ((*v.impatto_previsto())[1] - p[1]), -0.3, 0.3);
            }
            c2.sgancio = v.lancio_consentito();
            v.passo(c2, DT);
            partita = !v.bombe().empty();
        }
        REQUIRE(partita);
        CHECK(nel_registro(v, "SGANCIO KAB-1500L N. 1"));
        CHECK(v.armi_in_baia(0) == 0);
        CHECK(v.kab_rimaste() == 0);   // nessuna KAB-500L nel carico
        ComandiBanco k, spegni;
        spegni.laser = true;
        int acceso_da = -1;
        for (int i = 0; i < 60 * 60 && !v.bombe().empty(); ++i) {
            if (acceso_da < 0 && v.laser_acceso()) acceso_da = i;
            v.passo(caso == 2 && acceso_da >= 0 && i == acceso_da + 60 ? spegni : k, DT);
        }
        if (caso == 2) CHECK_FALSE(v.laser_acceso());
        double d = -1.0;
        for (const auto& w : v.impatti()) d = std::hypot(w[0] - p[0], w[1] - p[1]);
        MESSAGE("KAB-1500L, caso ", caso, " (K", codice, "): ", d, " m dal punto");
        REQUIRE(d >= 0.0);
        if (caso == 0) CHECK(d < 10.0);
        else CHECK(d > 20.0);
    }
}

TEST_CASE("guidate: il localizzatore sente i radar accesi davanti, nella sua sottobanda, con l'errore di direzione; non chi tace") {
    static const Terreno t = Terreno::piatto(301, 500.0, 0.0);
    DatiLocalizzatore d = DatiLocalizzatore::carica(DATI + "/sensori/localizzatore.toml");
    REQUIRE(d.bande.size() == 4);
    CHECK(copre(d.bande, "C", 10.0));
    CHECK(copre(d.bande, "A", 3.0));
    CHECK_FALSE(copre(d.bande, "A", 10.0));
    CHECK_FALSE(copre(d.bande, "C", 0.75));   // il PAR dell'HAWK è fuori da tutte
    Localizzatore l;
    l.imposta(d, 77);
    // l'aereo a 5000 m, prua nord; un CWAR a 30 km davanti, uno a 30 km a destra (fuori dai ±30°), un TPS-43E davanti in banda A
    const std::array<double, 3> pos{0.0, 0.0, 5000.0}, avanti{0.0, 1.0, 0.0}, destra{1.0, 0.0, 0.0}, giu{0.0, 0.0, -1.0};
    RadarSentibile cwar{0, 2000.0, 30000.0, 10.0, 10.0, 0.4, 30.0, -30.0, true, true, true};
    RadarSentibile lato{1, 30000.0, 5000.0, 10.0, 10.0, 0.4, 30.0, -30.0, true, true, true};
    RadarSentibile tps{2, -1500.0, 40000.0, 10.0, 3.0, 2800.0, 31.0, -30.0, true, true, false};
    for (int i = 0; i < 5; ++i) l.passo(0.1, pos, avanti, destra, giu, {"A", "C"}, 2, {cwar, lato, tps}, t);   // solo la seconda: C
    REQUIRE(l.sentiti().size() == 1);
    const Emettitore& e = l.sentiti().front();
    CHECK(e.indice == 0);
    CHECK(e.banda == "C");
    CHECK(e.tipo == 'X');
    const double vero = std::atan2(2000.0, 30000.0) / G;
    CHECK(std::abs(e.az - vero) <= d.errore_deg + 1e-9);
    CHECK(e.az != vero);
    CHECK(e.distanza_m < 0.0);   // niente lista e il rilievo non è cambiato: non si sa
    l.passo(0.1, pos, avanti, destra, giu, {"A", "C"}, 3, {cwar, lato, tps}, t);
    CHECK(l.sentiti().size() == 2);   // con tutte e due anche il TPS-43E
    cwar.acceso = false;
    l.passo(0.1, pos, avanti, destra, giu, {"A", "C"}, 3, {cwar, lato, tps}, t);
    CHECK_FALSE(l.trova(0));   // chi tace sparisce subito
    l.passo(0.1, pos, avanti, destra, giu, {"A", "C"}, 0, {cwar, lato, tps}, t);
    CHECK(l.sentiti().empty());   // spento
    // la distanza: dalla lista se è una voce nota
    cwar.acceso = true, cwar.dist_lista_m = 30500.0;
    l.passo(0.1, pos, avanti, destra, giu, {"A", "C"}, 2, {cwar}, t);
    CHECK(l.trova(0)->distanza_m == 30500.0);
    // la massima di lancio della Kh-58 [M]
    CHECK(massima_kh58_m(200.0) == 40000.0);
    CHECK(massima_kh58_m(5000.0) == 70000.0);
    CHECK(massima_kh58_m(2600.0) == doctest::Approx(55000.0));
    // oltre la memoria, l'errore cresce col volato al buio
    const auto a = punto_al_buio({0, 10000, 0}, {0, 0, 5000}, 0.0, 1.0), b = punto_al_buio({0, 10000, 0}, {0, 0, 5000}, 20000.0, 1.0);
    CHECK(std::abs(a[0]) == doctest::Approx(std::tan(MEMORIA_ERRORE_DEG * G) * 10000.0));
    CHECK(std::abs(b[0]) == doctest::Approx(std::abs(a[0]) + 200.0));
}

namespace {
// la Kh-58 dalla B1 verso il CWAR della batteria, da 5000 m e 30 km; `spegni`: da quando a quando il CWAR tace, in s dal lancio
struct Corsa58 {
    double distanza = -1.0;
    bool memoria = false, ripreso = false, finita = false, lanciata = false, pr = false;
    bool eco = false;          // un radar della difesa ha aperto una traccia sul missile
    double eco_quota = 0.0;    // quanto era sopra la quota di lancio quando l'ha aperta
    std::uint64_t impronta = 0;
    // 0.82: che cosa ha fatto la difesa da sé
    double t_tace = -1.0, t_riaccende = -1.0;   // s dal lancio: quando il CWAR ha taciuto, e quando è tornato
    bool prova_eco = false;                      // l'eco del missile è finita fra le prove
};
// `nato`: con la regola nato_082 (0.82) la difesa che vede il lancio spegne i radar da sé; senza, il radar fa quel che dice la prova, come alla 0.81
Corsa58 corsa_kh58(const char* testa, double spegni_da, double spegni_a, bool prima = false, bool nato = false) {
    Corsa58 o;
    VoloProva v(DATI);
    RegoleVolo regole = senza_danni();
    regole.nato_082 = nato;
    v.imposta_regole(regole);
    CaricoMissione c;
    c.baie[0] = baia("kh58", 1, CODICE_DI_SERIE, testa);
    v.imposta_carico(c);
    davanti_all_hpi(v, 30000.0, 5000.0);
    v.prova_pannello("localizz", 3);
    const int cwar = radar_di(v, "CWAR");
    REQUIRE(cwar >= 0);
    CHECK(v.modo_hud() == VoloProva::ModoHud::prg);
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, DT);
    q = {};
    // il CWAR davanti: il localizzatore lo sente; il pilota lo aggancia col cursore. La distanza viene dal rilievo che cambia, o dalla lista
    for (int i = 0; i < 60 * 15; ++i) v.passo(q, DT);
    REQUIRE(v.localizzatore().trova(cwar));
    v.prova_emettitore(cwar);
    for (int i = 0; i < 6; ++i) v.passo(q, DT);
    if (prima) {
        v.difesa_prova()->accendi_radar(cwar, false);
        for (int i = 0; i < 12; ++i) v.passo(q, DT);
        o.lanciata = v.emettitore_scelto() >= 0;
        o.pr = v.lancio_consentito();
        return o;
    }
    o.pr = v.lancio_consentito();
    if (spegni_da < 0.0 && std::string(testa) == "C") {
        v.scegli_pagina(1, VoloProva::ARMA);
        foto(v, "prg_kh58");
    }
    ComandiBanco s;
    s.sgancio = true;
    v.passo(s, DT);
    for (int i = 0; i < 60 * 4 && v.bombe().empty(); ++i) v.passo(q, DT);   // le baie si aprono
    o.lanciata = !v.bombe().empty();
    if (!o.lanciata) return o;
    const double t0 = v.tempo(), z_lancio = v.bombe().front().z;
    const auto& r = *v.difesa()->radar()[static_cast<std::size_t>(cwar)];
    const std::array<double, 3> p{r.x(), r.y(), r.z()};
    for (int i = 0; i < 60 * 200 && !v.bombe().empty(); ++i) {
        const double t = v.tempo() - t0;
        if (spegni_da >= 0.0) v.difesa_prova()->accendi_radar(cwar, !(t >= spegni_da && t < spegni_a));
        v.passo(q, DT);
        if (o.t_tace < 0.0 && !r.acceso()) o.t_tace = t;
        if (o.t_tace >= 0.0 && o.t_riaccende < 0.0 && r.acceso()) o.t_riaccende = t;
        // il missile è il n. 1: nel cielo dei radar ha l'identità 901
        if (!o.eco && !v.bombe().empty())
            for (const auto& rd : v.difesa()->radar())
                if (rd->traccia(901)) o.eco = true, o.eco_quota = v.bombe().front().z - z_lancio;
    }
    o.memoria = nel_registro(v, "Kh-58 N. 1: IL RADAR TACE, MEMORIA");
    o.ripreso = nel_registro(v, "Kh-58 N. 1: IL RADAR È TORNATO, LO RIPRENDE");
    o.finita = nel_registro(v, "Kh-58 N. 1: MEMORIA FINITA, VA SULL'ULTIMO PUNTO");
    for (const auto& w : v.impatti()) o.distanza = std::hypot(w[0] - p[0], w[1] - p[1]);
    o.impronta = v.impronta();
    o.prova_eco = v.prove().ha_chiave("radar:missile:");
    // finito il missile, il volo va avanti: il radar che taceva torna da sé
    for (int i = 0; i < 60 * 120 && o.t_tace >= 0.0 && o.t_riaccende < 0.0; ++i) {
        v.passo(q, DT);
        if (r.acceso()) o.t_riaccende = v.tempo() - t0;
    }
    return o;
}
}  // namespace

TEST_CASE("guidate: la Kh-58 sul CWAR acceso; spento entro la memoria e oltre; riacceso entro la memoria; testa senza la banda; radar che tace prima") {
    const Corsa58 acceso = corsa_kh58("C", -1.0, -1.0);
    MESSAGE("Kh-58, CWAR acceso: ", acceso.distanza, " m");
    CHECK(acceso.pr);
    REQUIRE(acceso.lanciata);
    CHECK(acceso.distanza >= 0.0);
    CHECK(acceso.distanza < 10.0);   // la spoletta di prossimità scoppia entro 5 m
    CHECK_FALSE(acceso.memoria);
    // in salita è un'eco nuova per i radar che la illuminano (08 §3.7.3, §6.1)
    MESSAGE("Kh-58: traccia aperta da un radar della difesa ", acceso.eco_quota, " m sopra la quota di lancio");
    CHECK(acceso.eco);
    CHECK(acceso.eco_quota > 0.0);
    // spento 10 s, a metà volo: la memoria tiene, e lo riprende
    const Corsa58 breve = corsa_kh58("C", 20.0, 30.0);
    MESSAGE("Kh-58, CWAR spento 10 s: ", breve.distanza, " m");
    CHECK(breve.memoria);
    CHECK(breve.ripreso);
    CHECK_FALSE(breve.finita);
    CHECK(breve.distanza < 10.0);
    // spento per sempre a 20 s: dopo 15 s la memoria finisce, va sull'ultimo punto con l'errore
    const Corsa58 sempre = corsa_kh58("C", 20.0, 1e9);
    MESSAGE("Kh-58, CWAR spento dopo 20 s: ", sempre.distanza, " m");
    CHECK(sempre.memoria);
    CHECK(sempre.finita);
    CHECK_FALSE(sempre.ripreso);
    CHECK(sempre.distanza > 20.0);
    CHECK(sempre.distanza < 2500.0);
    // la testa B non copre i 10 GHz del CWAR: niente ПР, e non si lancia
    const Corsa58 b = corsa_kh58("B", -1.0, -1.0);
    CHECK_FALSE(b.pr);
    CHECK_FALSE(b.lanciata);
    // prima del lancio il radar che tace sparisce: l'aggancio si perde
    const Corsa58 p = corsa_kh58("C", -1.0, -1.0, true);
    CHECK_FALSE(p.lanciata);
    CHECK_FALSE(p.pr);
    // due corse uguali, bit per bit
    CHECK(corsa_kh58("C", 20.0, 30.0).impronta == breve.impronta);
}

TEST_CASE("guidate, nodo 82: la difesa vede partire la Kh-58 (l'eco che si stacca), i radar tacciono dopo 4 s e tornano dopo 90; l'eco è una prova (B9)") {
    const Corsa58 a = corsa_kh58("C", -1.0, -1.0, false, true);
    MESSAGE("Kh-58 con la regola nato_082: il CWAR tace ", a.t_tace, " s dopo il lancio e torna a ", a.t_riaccende, " s; il missile cade a ", a.distanza, " m; eco fra le prove ", a.prova_eco);
    REQUIRE(a.lanciata);
    CHECK(a.eco);
    CHECK(a.prova_eco);            // B9: l'eco del missile sul radar entra nella catena delle prove
    REQUIRE(a.t_tace > 0.0);       // nessuno glielo ha detto: l'ha deciso la difesa
    CHECK(a.t_tace > 4.0);         // 4 s dopo averlo visto, e per vederlo ci vuole la traccia sull'eco
    CHECK(a.t_tace < 40.0);
    CHECK(a.memoria);              // il missile resta con la memoria
    REQUIRE(a.t_riaccende > 0.0);
    CHECK(a.t_riaccende - a.t_tace == doctest::Approx(90.0).epsilon(0.03));
    // la memoria della Kh-58 dura 15 s e il radar tace 90: va sull'ultimo punto, e manca (o arriva per poco)
    CHECK(a.finita);
    // due corse uguali
    CHECK(corsa_kh58("C", -1.0, -1.0, false, true).impronta == a.impronta);
}

TEST_CASE("guidate: in ПРГ il cursore dell'HUD va sul rombo del radar e AGGANCIO lo prende; senza rombo lo lascia") {
    VoloProva v(DATI);
    v.imposta_regole(senza_danni());
    CaricoMissione c;
    c.baie[0] = baia("kh58", 1, CODICE_DI_SERIE, "C");
    v.imposta_carico(c);
    davanti_all_hpi(v, 30000.0, 5000.0);
    v.prova_pannello("localizz", 2);   // la seconda sottobanda di serie: C
    const int cwar = radar_di(v, "CWAR");
    REQUIRE(cwar >= 0);
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, DT);
    q = {};
    for (int i = 0; i < 60 * 3; ++i) v.passo(q, DT);
    REQUIRE(v.modo_hud() == VoloProva::ModoHud::prg);
    REQUIRE(v.cursore_attivo());
    REQUIRE(v.localizzatore().trova(cwar));
    // il rombo sta dove lo disegna l'HUD: dentro il campo del cursore e sopra il bordo del vetro, anche se il radar è più in basso
    const auto rombo = [&]() {
        for (const VoceHud& h : v.voci_hud())
            if (h.voce == cwar) return h;
        return VoceHud{};
    };
    REQUIRE(rombo().voce == cwar);
    CHECK(rombo().el >= PRG_EL_MIN_DEG);
    CHECK(std::abs(rombo().az) <= CursoreHud::AZ_MAX);
    for (int i = 0; i < 60 * 8 && v.voce_cursore() != cwar; ++i) {
        const VoceHud h = rombo();
        ComandiBanco k;
        k.brandeggio.dir_x = h.az > v.cursore_hud().az + 0.5 ? 1 : h.az < v.cursore_hud().az - 0.5 ? -1 : 0;
        k.brandeggio.dir_y = h.el > v.cursore_hud().el + 0.5 ? 1 : h.el < v.cursore_hud().el - 0.5 ? -1 : 0;
        k.brandeggio.lento = true;
        v.passo(k, DT);
    }
    CAPTURE(v.cursore_hud().az);
    CAPTURE(v.cursore_hud().el);
    REQUIRE(v.voce_cursore() == cwar);
    CHECK(v.emettitore_scelto() < 0);
    ComandiBanco a;
    a.aggancio = true;
    v.passo(a, DT);
    CHECK(v.emettitore_scelto() == cwar);
    CHECK(nel_registro(v, "ПРГ: AGGANCIATO, BANDA C, ONDA CONTINUA"));
    CHECK(v.bersaglio_scelto() < 0);   // un radar sentito non è una voce della lista: la scelta della lista non cambia
    foto(v, "prg_cursore_sul_rombo");
    // il cursore via dal rombo, e AGGANCIO di nuovo: lascia
    for (int i = 0; i < 60 * 4 && v.voce_cursore() >= 0; ++i) {
        ComandiBanco k;
        k.brandeggio.dir_y = 1;
        v.passo(k, DT);
    }
    REQUIRE(v.voce_cursore() < 0);
    v.passo(a, DT);
    CHECK(v.emettitore_scelto() < 0);
    CHECK(nel_registro(v, "ПРГ: AGGANCIO LASCIATO"));
}

TEST_CASE("guidate: con la regola spenta la Kh-29L non è collegata, come alla 0.76; la pagina LASER non cambia codice") {
    VoloProva v(DATI);
    RegoleVolo r = senza_danni();
    r.guidate_077 = false;
    v.imposta_regole(r);
    CaricoMissione c;
    c.baie[0] = baia("kh29l", 1);
    v.imposta_carico(c);
    davanti_all_hpi(v, 9000.0, 1500.0);
    ComandiBanco s;
    s.sgancio = true;
    v.passo(s, DT);
    CHECK(nel_registro(v, "SGANCIO: Kh-29L NON ANCORA COLLEGATA"));
    ComandiBanco k;
    v.premi_tasto_mfd_prova(1, VoloProva::LASER, k, 1);
    CHECK(v.codice_laser() == CODICE_DI_SERIE);
    CHECK(v.modo_hud() == VoloProva::ModoHud::att_zem);
    // C− e C+ restano tenui, «non ancora», come alla 0.76
    v.scegli_pagina(1, VoloProva::LASER);
    CHECK(v.strumenti().tasti_mfd[1][0].stato == 0);
    CHECK(v.strumenti().tasti_mfd[1][1].stato == 0);
    // il localizzatore non è collegato, e con la Kh-58 l'HUD non passa in ПРГ
    VoloProva w(DATI);
    w.imposta_regole(r);
    CaricoMissione k58;
    k58.baie[0] = baia("kh58", 1, CODICE_DI_SERIE, "C");
    w.imposta_carico(k58);
    davanti_all_hpi(w, 30000.0, 5000.0);
    w.prova_pannello("localizz", 3);
    for (int i = 0; i < 30; ++i) w.passo(k, DT);
    CHECK(w.localizzatore_acceso() == 0);
    CHECK(w.localizzatore().sentiti().empty());
    CHECK(w.modo_hud() != VoloProva::ModoHud::prg);
    w.passo(s, DT);
    CHECK(nel_registro(w, "SGANCIO: Kh-58 NON ANCORA COLLEGATA"));
}

TEST_CASE("guidate: la pagina LASER e la pagina TV del cercatore stanno nell'MFD; sull'HUD le scritte del ПРГ e del cercatore non si coprono") {
    const auto urta = [](const Rettangolo& a, const Rettangolo& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; };
    const auto urti = [&](VoloProva& v, Tela& t) {
        v.disegna(t, 1.0, {});
        const auto& s = v.scritte_hud();
        int n = 0;
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (urta(s[i].r, v.fascia_prue_hud())) {
                ++n;
                MESSAGE("nella fascia della prua: ", s[i].testo);
            }
            for (std::size_t j = i + 1; j < s.size(); ++j)
                if (urta(s[i].r, s[j].r)) {
                    ++n;
                    MESSAGE("si sovrappongono: «", s[i].testo, "» e «", s[j].testo, "»");
                }
        }
        return n;
    };
    VoloProva v(DATI);
    v.imposta_regole(senza_danni());
    CaricoMissione c;
    c.baie[0] = baia("kh58", 1, CODICE_DI_SERIE, "A'");
    c.baie[1] = baia("kh29l", 1, 5);
    c.baie[2] = baia("r13m", 1);
    c.baie[3] = baia("r13m", 1);
    v.imposta_carico(c);
    davanti_all_hpi(v, 25000.0, 2000.0);
    Tela t;
    int disegni = 0;
    for (const int loc : {0, 1, 2, 3}) {
        v.prova_pannello("localizz", loc);
        ComandiBanco q;
        for (int i = 0; i < 12; ++i) v.passo(q, DT);
        CAPTURE(loc);
        CHECK(v.modo_hud() == VoloProva::ModoHud::prg);
        CHECK(urti(v, t) == 0);
        ++disegni;
    }
    // la Kh-29L, col cercatore che cerca: la riga CERC
    ComandiBanco k;
    v.premi_tasto_mfd_prova(1, VoloProva::ARMA, k, 0);
    CHECK(v.famiglia_scelta() == Famiglia::laser_prima);
    for (int i = 0; i < 6; ++i) v.passo(k, DT);
    CHECK(urti(v, t) == 0);
    ++disegni;
    // la pagina LASER coi codici, per ogni codice
    for (int codice = 1; codice <= 5; ++codice) {
        v.prova_codice_laser(codice);
        v.premi_tasto_mfd_prova(1, VoloProva::LASER, k, -1);
        v.azzera_righe_fuori_pagina();
        v.disegna(t, 1.0, {});
        CHECK(v.righe_fuori_pagina() == 0);
        ++disegni;
    }
    MESSAGE("disegni controllati: ", disegni);
    // la pagina TV del cercatore della Kr si disegna, anche a baie chiuse
    VoloProva w(DATI);
    CaricoMissione d;
    d.baie[1] = baia("kab500kr", 2);
    w.imposta_carico(d);
    davanti_all_hpi(w, 12000.0, 2000.0);
    punto_davanti(w, 20.0);
    premi_agg_arma(w);
    ComandiBanco z;
    w.premi_tasto_mfd_prova(1, VoloProva::TV, z, -1);
    w.passo(z, DT);
    CHECK(w.pagina_cercatore());
    w.disegna(t, 1.0, {});
    CHECK(urti(w, t) == 0);
}

namespace {
StatoMeteo cielo_fermo() {
    StatoMeteo m;
    m.regime = "prova";
    m.vento_medio = false;
    return m;
}
// la Kh-29T o la KAB-500Kr agganciata dalla baia aperta e lanciata davanti all'HPI, da 2000 m; `nube_dopo_s`: quando uno strato pieno si mette fra
// l'arma e il bersaglio (−1 mai)
struct CorsaTv {
    bool lanciata = false, persa_per_nube = false;
    double distanza = -1.0;
    std::uint64_t impronta = 0;
};
CorsaTv corsa_tv(const char* arma, double nube_dopo_s) {
    CorsaTv o;
    const bool kh29 = std::string(arma) == "kh29t";
    VoloProva v(DATI);
    v.imposta_regole(senza_danni());
    CaricoMissione c;
    c.baie[kh29 ? 0 : 1] = baia(arma, kh29 ? 1 : 2);
    v.imposta_carico(c);
    davanti_all_hpi(v, 12000.0, 2000.0);
    v.imposta_meteo(cielo_fermo());
    prepara(v);
    apri_baie(v);
    const auto p = punta_davanti(v, kh29 ? 24.5 : 20.0);
    premi_agg_arma(v);
    ComandiBanco k, s;
    for (int i = 0; i < 360 && v.cercatore().stato != VoloProva::CercatoreArma::Stato::agganciato; ++i) v.passo(k, DT);
    if (v.cercatore().stato != VoloProva::CercatoreArma::Stato::agganciato) return o;
    s.sgancio = true;
    v.passo(s, DT);
    o.lanciata = v.bombe().size() == 1;
    if (!o.lanciata) return o;
    const double t0 = v.tempo();
    bool messa = false;
    for (int i = 0; i < 60 * 60 && !v.bombe().empty(); ++i) {
        if (nube_dopo_s >= 0.0 && !messa && v.tempo() - t0 >= nube_dopo_s) {
            // uno strato pieno a metà strada fra l'arma e il suolo del bersaglio
            StatoMeteo m = cielo_fermo();
            StratoNube n;
            const double sopra = v.bombe().front().z - p[2];
            n.base = p[2] + 0.35 * sopra, n.cima = p[2] + 0.65 * sopra, n.copertura = 1.0;
            m.strati.push_back(n);
            v.imposta_meteo(m);
            messa = true;
        }
        v.passo(k, DT);
    }
    o.persa_per_nube = nel_registro(v, std::string(kh29 ? "Kh-29T" : "KAB-500Kr") + " N. 1: BERSAGLIO PERSO (NUBE), VA DRITTA");
    for (const auto& q : v.impatti()) o.distanza = std::hypot(q[0] - p[0], q[1] - p[1]);
    o.impronta = v.impronta();
    return o;
}
}  // namespace

TEST_CASE("guidate: una nube fra l'arma e il bersaglio dopo il lancio fa perdere il cercatore TV; due corse uguali bit per bit") {
    for (const char* arma : {"kh29t", "kab500kr"}) {
        CAPTURE(arma);
        const CorsaTv libera = corsa_tv(arma, -1.0);
        REQUIRE(libera.lanciata);
        CHECK_FALSE(libera.persa_per_nube);
        CHECK(libera.distanza >= 0.0);
        CHECK(libera.distanza < 15.0);
        const CorsaTv nube = corsa_tv(arma, 2.0);
        REQUIRE(nube.lanciata);
        MESSAGE(arma, ": senza nube ", libera.distanza, " m dal punto, con la nube a 2 s ", nube.distanza, " m");
        CHECK(nube.persa_per_nube);
        CHECK(nube.distanza > 2.0 * libera.distanza + 10.0);   // senza correzioni cade lontano
        // il determinismo: la stessa corsa, la stessa impronta
        CHECK(corsa_tv(arma, 2.0).impronta == nube.impronta);
        CHECK(corsa_tv(arma, -1.0).impronta == libera.impronta);
    }
}

TEST_CASE("guidate: la Kh-29L dopo il lancio segue la macchia col codice giusto; col codice sbagliato o col laser spento prima dell'impatto va dritta") {
    // In gioco il cercatore della Kh-29L non arriva all'aggancio col laser del Prizrak, e l'arma è fuori dal carico (la prova più su e il README del
    // nodo 77): la guida resta per quando designerà qualcun altro. Qui la prova la monta a mano e forza il lancio, per provare la guida dopo il lancio. Il punto è 25° sotto l'asse, dentro il cono del cercatore: a baie aperte la torretta lì è
    // mascherata, quindi il pilota le chiude subito dopo il lancio e la macchia torna. 0: laser acceso fino all'impatto, K2; 1: il laser in K4;
    // 2: il laser spento 7 s dopo il lancio
    double colpita = -1.0;
    for (const int caso : {0, 1, 2}) {
        CAPTURE(caso);
        VoloProva v(DATI);
        v.imposta_regole(senza_danni());
        CaricoMissione c;
        c.baie[0] = baia("kh29l", 1);
        v.imposta_carico(c);
        davanti_all_hpi(v, 12000.0, 2000.0);
        prepara(v);
        if (caso == 1) v.prova_codice_laser(4);
        const auto p = punta_davanti(v, 25.0);
        ComandiBanco las, k, baie;
        las.laser = true;
        baie.baie = true;
        v.passo(las, DT);
        REQUIRE(v.laser_acceso());
        apri_baie(v);
        v.prova_lancio_guidata();
        v.passo(k, DT);
        REQUIRE(v.bombe().size() == 1);
        v.passo(baie, DT);   // partita, le baie si richiudono
        CHECK(nel_registro(v, "LANCIO Kh-29L N. 1 · B1"));
        const double t0 = v.tempo();
        bool guidata_tardi = false, spento = false;
        double macchia_da = -1.0;
        std::array<double, 3> dove = p;   // dove la torretta tiene davvero la macchia: una decina di metri dal punto chiesto
        for (int i = 0; i < 60 * 45 && !v.bombe().empty(); ++i) {
            v.punta_torretta_su(p[0], p[1], p[2]);
            const bool ora = caso == 2 && !spento && v.tempo() - t0 >= 7.0;
            if (ora) spento = true;
            v.passo(ora ? las : k, DT);
            if (macchia_da < 0.0 && v.macchia()) macchia_da = v.tempo() - t0;
            if (v.macchia()) dove = *v.macchia();
            if (!v.bombe().empty() && v.bombe().front().guidato && v.tempo() - t0 > 8.0) guidata_tardi = true;
        }
        if (caso == 2) CHECK_FALSE(v.laser_acceso());
        double d = -1.0;
        for (const auto& q : v.impatti()) d = std::hypot(q[0] - dove[0], q[1] - dove[1]);
        MESSAGE("Kh-29L, caso ", caso, ": la macchia torna ", macchia_da, " s dopo il lancio; ", d, " m dalla macchia");
        REQUIRE(d >= 0.0);
        CHECK(macchia_da > 0.0);
        if (caso == 0) {
            CHECK(guidata_tardi);
            CHECK(d < 10.0);
            colpita = d;
        } else {
            CHECK_FALSE(guidata_tardi);   // senza la macchia col suo codice non ha un riferimento
            CHECK(d > colpita + 20.0);
        }
    }
}

TEST_CASE("guidate: firma ed emissioni: la baia aperta per l'aggancio alza la firma, il localizzatore non emette, fiamma e fumo del missile si vedono") {
    // la baia aperta per tutto l'aggancio (08 §6.1): la configurazione che vedono i radar ha le baie aperte finché il cercatore cerca e aggancia
    VoloProva v(DATI);
    v.imposta_regole(senza_danni());
    CaricoMissione c;
    c.baie[0] = baia("kh29t", 1);
    c.baie[1] = baia("kh58", 1, CODICE_DI_SERIE, "C");
    v.imposta_carico(c);
    davanti_all_hpi(v, 12000.0, 2000.0);
    prepara(v);
    const int kb = v.firma().indice_configurazione("baie_aperte");
    REQUIRE(kb >= 0);
    const unsigned bit = 1u << kb;
    CHECK((v.bersaglio().configurazioni & bit) == 0u);
    const bool emetteva = v.emette();
    apri_baie(v);
    punta_davanti(v, 24.5);
    premi_agg_arma(v);
    ComandiBanco k;
    int passi = 0, con_baia = 0;
    for (int i = 0; i < 360 && v.cercatore().stato != VoloProva::CercatoreArma::Stato::agganciato; ++i) {
        v.passo(k, DT);
        ++passi;
        if (v.bersaglio().configurazioni & bit) ++con_baia;
    }
    REQUIRE(v.cercatore().stato == VoloProva::CercatoreArma::Stato::agganciato);
    CHECK(passi >= static_cast<int>(AGGANCIO_TV_S * 60.0) - 1);
    CHECK(con_baia == passi);
    // chiuse le baie il cercatore non vede più: l'aggancio non sopravvive alla baia chiusa
    ComandiBanco chiudi;
    chiudi.baie = true;
    v.passo(chiudi, DT);
    for (int i = 0; i < 240; ++i) v.passo(k, DT);
    CHECK_FALSE(v.baie_aperte());
    CHECK(v.cercatore().stato != VoloProva::CercatoreArma::Stato::agganciato);
    CHECK(v.cercatore().motivo == "BAIA CHIUSA");
    CHECK((v.bersaglio().configurazioni & bit) == 0u);
    // il localizzatore è passivo: acceso su tutte e due le sottobande, il Prizrak emette quanto prima
    v.prova_pannello("localizz", 3);
    for (int i = 0; i < 30; ++i) v.passo(k, DT);
    CHECK(v.localizzatore_acceso() == 3);
    CHECK(v.emette() == emetteva);

    // la fiamma e il fumo del missile, visti da chi sta nella batteria (Andrews, come per il Prizrak): un missile a 1,7 km dall'HPI
    const auto visti = [](bool fiamma, double lux, bool notte, bool dietro_una_nube, double lontano_m) {
        VoloProva w(DATI);
        w.imposta_regole(senza_danni());
        davanti_all_hpi(w, 12000.0, 2000.0);
        DifesaAerea* d = w.difesa_prova();
        int hpi = -1;
        for (std::size_t e = 0; e < d->elementi().size(); ++e)
            if (d->elementi()[e].nome == "HPI della sezione A") hpi = static_cast<int>(e);
        REQUIRE(hpi >= 0);
        const Istanza& h = d->istanze()[d->elementi()[static_cast<std::size_t>(hpi)].istanza];
        for (int t = 0; t < 60; ++t)
            d->osserva_missile(100.0 + t, 1.0, h.x - lontano_m, h.y, h.z + 800.0, fiamma, lux, 20000.0, notte, [dietro_una_nube](double, double, double, double, double, double) { return dietro_una_nube; });
        return d->missili_visti();
    };
    CHECK(visti(true, 20000.0, false, false, 1500.0) > 0);    // di giorno: la scia
    CHECK(visti(false, 20000.0, false, false, 1500.0) > 0);   // anche a motore spento, finché c'è il fumo
    CHECK(visti(true, 0.01, true, false, 1500.0) > 0);        // di notte: la fiamma
    CHECK(visti(false, 0.01, true, false, 1500.0) == 0);      // di notte a motore spento non si vede niente
    CHECK(visti(true, 20000.0, false, true, 1500.0) == 0);    // dietro una nube
    CHECK(visti(true, 20000.0, false, false, 59000.0) == 0);  // troppo lontano per un minuto di sguardi
}

TEST_CASE("guidate: le sottobande del localizzatore nel formato del carico, coi codici e le teste; quelle di serie non si scrivono") {
    const Armeria armi = Armeria::carica(DATI + "/armi");
    const DatiBaie baie = DatiBaie::carica(DATI + "/aerei/prizrak/baie.toml");
    CaricoMissione c;
    c.baie[0] = baia("kh58", 1, CODICE_DI_SERIE, "B");
    c.baie[1] = baia("kh29l", 1, 4);
    const Data d{1986, 10, 17};
    CHECK(verifica(c, armi, baie, d).empty());
    // di serie il testo è quello della 0.75: nessuna riga in più, e i nastri di prima si rileggono uguali
    CHECK(c.in_testo().find("localizzatore") == std::string::npos);
    CHECK(CaricoMissione::da_testo(c.in_testo()) == c);
    CHECK(CaricoMissione::da_testo(c.in_testo()).baie[0].testa == "B");
    CHECK(CaricoMissione::da_testo(c.in_testo()).baie[1].codice == 4);
    c.localizzatore = "A',B";
    CHECK(verifica(c, armi, baie, d).empty());
    CHECK(c.in_testo().find("localizzatore=A',B\n") != std::string::npos);
    CHECK(CaricoMissione::da_testo(c.in_testo()) == c);
    VoloProva v(DATI);
    CHECK(v.sottobande_localizzatore(c) == std::array<std::string, 2>{"A'", "B"});
    CHECK(v.sottobande_localizzatore(CaricoMissione{}) == std::array<std::string, 2>{"A", "C"});
    for (const char* sbagliato : {"A,A", "A", "A,Z", "C,"}) {
        c.localizzatore = sbagliato;
        CAPTURE(sbagliato);
        CHECK(verifica(c, armi, baie, d) == "sottobande del localizzatore sconosciute");
    }
}
