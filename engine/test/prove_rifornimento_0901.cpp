// Correzione 0.90.1 «Il cestello e il contatto» (regole rifornimento_0901 e rifornimento_aiuto; docs/11 §6, §7.1–§7.3, §8, §9): il primo
// passo (il Prizrak si tiene nella finestra del travaso con la manetta e il fly-by-wire veri?), tubo e cestello, il contatto, il travaso, il
// distacco, la spia e le luci, es16 «a secco» e il pilota di prova che si aggancia davvero.

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

#include "cestello.hpp"
#include "doctest.h"
#include "nucleo/volo.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;

// Il primo passo (docs/07 §6, correzione 0.90.1, punto 0b): un anello semplice sull'Aereo vero, senza il pilota del gioco. Un punto che vola
// dritto verso nord a 4000 m e 550 km/h indicati (la testa del cestello ferma nell'aria calma); la testa della sonda del Prizrak (11,85 m
// avanti al baricentro, 1,5 a sinistra, 0,5 sopra) gli si porta dietro e lo tiene. La manetta sulla distanza lungo la linea, la cloche sul
// fattore di carico (il fly-by-wire), il rollio sull'errore laterale. Si misura lo scarto in metri negli ultimi 60 s.
struct Misura {
    double rms_av = 0.0, rms_lat = 0.0, rms_su = 0.0, max_su = 0.0, min_su = 0.0, max_av = 0.0, manetta_min = 1.0, manetta_max = 0.0;
};
struct Guadagni {
    double k_av = 0.15, kp_v = 0.15, ki_v = 0.02, k_su = 0.3, k_vz = 0.08, k_lat = 0.3, k_fi = 3.0;
};
Misura tieni(double carburante, double w20, double avanti_m, double secondi, double avanti_dopo_m = 1e9, Guadagni g = {}) {
    Aereo a(DatiAereo::carica(DATI + "/aerei/prizrak/aereo.toml"), LeggiVolo::carica(DATI + "/aerei/prizrak/comandi_volo.toml"));
    const double z = 4000.0, tas = 550.0 / 3.6 / std::sqrt(isa(z).rho / 1.225);
    a.inizia(0.0, -40.0, z, 0.0, tas, carburante);
    if (w20 > 0.0) a.turbolenza(w20, 0x51C7ull), a.altezza_suolo(z - 400.0);
    constexpr double SX = 11.85, SY = -1.5, SZ = -0.5;   // la testa, assi del corpo (z giù)
    double integ = 0.3, fb = 0.0;
    Misura m;
    double n = 0.0;
    for (int i = 0; i < static_cast<int>(secondi * 60.0); ++i) {
        const double t = i * DT;
        const double bx = 0.0, by = tas * t, bz = z;   // il cestello
        const double voluto = t > secondi - 90.0 && avanti_dopo_m < 1e8 ? avanti_dopo_m : avanti_m;   // la testa tanti metri davanti al cestello
        const auto& s = a.stato();
        const auto o = a.verso_mondo({SX, SY, SZ});
        const double hx = s.x + o[0], hy = s.y + o[1], hz = s.z + o[2];
        auto vel = a.verso_mondo({s.u, s.v, s.w});
        const double vx = vel[0], vy = vel[1], vz = vel[2];
        // gli errori nel sistema della linea (avanti = nord)
        const double e_av = by - hy + voluto, e_lat = bx - hx, e_su = bz - hz;
        const double v_av = vy - tas, v_lat = vx, v_su = vz;
        // la manetta: una velocità di chiusura voluta dalla distanza (1,5 m/s nell'ultimo metro), PI sullo scarto di velocità
        const double v_vuole = std::clamp(g.k_av * e_av, -2.0, std::abs(e_av) < 1.0 ? 1.5 : 3.0);
        const double ev = v_vuole - v_av;
        integ = std::clamp(integ + g.ki_v * ev * DT, 0.1, 0.95);
        ComandiVolo c;
        c.manetta = std::clamp(integ + g.kp_v * ev, 0.0, 1.0);
        // la quota: una velocità verticale voluta dall'errore, poi il fattore di carico
        const double vz_vuole = std::clamp(g.k_su * e_su, -2.0, 2.0);
        const double rol = a.rollio() * std::numbers::pi / 180.0;
        const double nz = 1.0 / std::cos(rol) + g.k_vz * (vz_vuole - v_su);
        c.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
        // di lato: una velocità laterale voluta, poi l'inclinazione
        const double vl_vuole = std::clamp(g.k_lat * e_lat, -2.0, 2.0);
        const double fi = std::clamp(g.k_fi * (vl_vuole - v_lat), -10.0, 10.0);
        c.cloche_x = std::clamp((fi - a.rollio()) / 40.0, -1.0, 1.0);
        a.passo(c, DT);
        fb = c.manetta;
        if (t > secondi - 60.0) {
            const double da = -(by - hy) - voluto;     // testa avanti al cestello meno il voluto
            m.rms_av += da * da, m.rms_lat += e_lat * e_lat, m.rms_su += e_su * e_su, n += 1.0;
            m.max_su = std::max(m.max_su, -e_su), m.min_su = std::min(m.min_su, -e_su), m.max_av = std::max(m.max_av, std::abs(da));
            m.manetta_min = std::min(m.manetta_min, fb), m.manetta_max = std::max(m.manetta_max, fb);
        }
    }
    m.rms_av = std::sqrt(m.rms_av / n), m.rms_lat = std::sqrt(m.rms_lat / n), m.rms_su = std::sqrt(m.rms_su / n);
    return m;
}
}  // namespace

TEST_CASE("0.90.1, primo passo: dietro la cisterna a 4000 m e 550 km/h indicati il Prizrak si tiene nella finestra del travaso (+1/−3,5 m) con manetta e fly-by-wire veri") {
    for (const double carb : {2500.0, 6000.0, 9300.0}) {
        for (const double w20 : {0.0, 5.0, 10.0}) {
            // in fila 10 m dietro, poi dentro di 6 m (la testa spinge il cestello: è il tubo che rientra)
            const Misura m = tieni(carb, w20, -10.0, 240.0, 6.0);
            MESSAGE("carburante " << carb << " kg, w20 " << w20 << " m/s: scarto rms avanti " << m.rms_av << " m (max " << m.max_av << "), di lato " << m.rms_lat << " m, in quota " << m.rms_su
                                  << " m (da " << m.min_su << " a " << m.max_su << " sopra la linea); manetta " << m.manetta_min << "–" << m.manetta_max);
            if (w20 == 0.0) {
                CHECK(m.max_su < 1.0);
                CHECK(m.min_su > -3.5);
                CHECK(m.max_av < 7.0);   // dentro i 14 m della corsa del tubo
            }
        }
    }
}

namespace {
// Una cisterna che vola dritta verso nord a 4000 m e 550 km/h indicati, per le prove del cestello da solo
Cestello::PosaCisterna cisterna_dritta(double t, double vento_e = 0.0) {
    Cestello::PosaCisterna c;
    const double tas = 550.0 / 3.6 / std::sqrt(isa(4000.0).rho / 1.225);
    c.pos = {vento_e * t, tas * t, 4000.0};
    c.avanti = {0.0, 1.0, 0.0}, c.destra = {1.0, 0.0, 0.0}, c.giu = {0.0, 0.0, -1.0};
    c.vel = {vento_e, tas, 0.0}, c.aria = {0.0, tas, 0.0};
    c.tas = tas, c.ias = 550.0 / 3.6, c.finestra = true, c.dritto_s = 80.0, c.h_suolo = 3600.0;
    return c;
}
// la sonda ferma rispetto alla cisterna, lontana (non disturba)
Cestello::SondaRicevitore sonda_lontana(const Cestello::PosaCisterna& c) {
    Cestello::SondaRicevitore s;
    s.testa = {c.pos[0], c.pos[1] - 200.0, c.pos[2] - 50.0};
    s.muso = s.testa, s.vel = c.vel, s.fuori = true;
    return s;
}
// Il cestello pronto: il tubo svolto, in aria calma
Cestello pronto(double w20 = 0.0) {
    Cestello q(DatiUpaz::carica(DATI + "/aerei/cisterne/upaz.toml"));
    q.azzera(0x0901, w20);
    for (int i = 0; i < 60 * 40; ++i) {
        const auto c = cisterna_dritta(i * DT);
        q.passo(i * DT, DT, c, sonda_lontana(c), false, 5000.0, 0.0, 200.0);
    }
    return q;
}
// Una sonda che arriva da dietro sulla bocca a `chiusura` m/s, scostata di `scarto` m di lato e con `traverso` m/s di lato; t0 il tempo dopo
// il cestello pronto. Restituisce il cestello dopo il passaggio
Cestello passa(Cestello q, double chiusura, double scarto, double traverso, bool aiuto, int passi_dopo = 30) {
    const double t0 = 40.0;
    const auto c0 = cisterna_dritta(t0);
    q.passo(t0, DT, c0, sonda_lontana(c0), aiuto, 5000.0, 0.0, 200.0);
    const auto b = q.bocca(), a = q.asse();
    for (int i = 1; i < static_cast<int>((3.0 / chiusura + 0.5) * 60.0) + passi_dopo; ++i) {
        const double t = t0 + i * DT;
        const auto c = cisterna_dritta(t);
        // la bocca si muove con la cisterna; la testa parte 3 m dietro e avanza
        const double avanza = -3.0 + chiusura * i * DT;
        Cestello::SondaRicevitore s;
        const double dy = c.pos[1] - c0.pos[1];
        const double lato = scarto + traverso * (i * DT - 3.0 / chiusura);   // il traverso porta la testa sull'asse proprio alla bocca
        s.testa = {b[0] + a[0] * avanza + lato, b[1] + dy + a[1] * avanza, b[2] + a[2] * avanza};
        s.vel = {c.vel[0] + a[0] * chiusura + traverso, c.vel[1] + a[1] * chiusura, c.vel[2] + a[2] * chiusura};
        s.muso = {s.testa[0] + 1.5, s.testa[1] + 0.3, s.testa[2] - 0.6};
        s.fuori = true;
        q.passo(t, DT, c, s, aiuto, 5000.0, 0.0, 30.0);
        if (q.agganciato()) break;
    }
    return q;
}
}  // namespace

TEST_CASE("0.90.1: tubo e cestello. Svolto in 20 s; la bocca a 28 m dalla finestra di coda, 10° sotto la linea del volo a 550 km/h; il verde lampeggiante «pronto»") {
    Cestello q(DatiUpaz::carica(DATI + "/aerei/cisterne/upaz.toml"));
    q.azzera(0x0901, 0.0);
    int passi = 0;
    while (q.stato() != Cestello::Stato::pronto && passi < 60 * 60) {
        const auto c = cisterna_dritta(passi * DT);
        q.passo(passi * DT, DT, c, sonda_lontana(c), false, 5000.0, 0.0, 200.0);
        ++passi;
    }
    CHECK(passi == doctest::Approx(60 * 20).epsilon(0.02));
    for (int i = 0; i < 60 * 10; ++i, ++passi) {
        const auto c = cisterna_dritta(passi * DT);
        q.passo(passi * DT, DT, c, sonda_lontana(c), false, 5000.0, 0.0, 200.0);
    }
    const auto c = cisterna_dritta((passi - 1) * DT);
    const auto o = q.uscita(), b = q.bocca();
    // la finestra di coda: 3 m dietro l'origine del modello; la bocca 28 m dietro e 10° sotto (a 297 nodi l'angolo è quello veloce, 10°)
    CHECK(o[1] - c.pos[1] == doctest::Approx(-3.0).epsilon(1e-6));
    const double dietro = o[1] - b[1], sotto = o[2] - b[2];
    MESSAGE("la bocca: " << dietro << " m dietro la finestra, " << sotto << " m sotto (corda " << q.corda() << " m)");
    CHECK(q.corda() == doctest::Approx(28.0).epsilon(0.02));
    CHECK(std::atan2(sotto, dietro) * 180.0 / std::numbers::pi == doctest::Approx(10.0 + 0.5).epsilon(0.1));   // più la lieve corrente in giù
    CHECK(std::abs(b[0] - o[0]) < 0.01);   // in aria calma, sull'asse
    CHECK(q.luce_ferma() == Cestello::Luce::verde_lampeggia);
    CHECK(q.luce(10.2) == Cestello::Luce::verde);
    CHECK(q.luce(10.7) == Cestello::Luce::spente);
    CHECK(q.impronta() != 0u);
    // la rossa e il tubo dentro, prima della virata
    auto v = cisterna_dritta(passi * DT);
    v.dritto_s = 20.0;
    q.passo(passi * DT, DT, v, sonda_lontana(v), false, 5000.0, 0.0, 200.0);
    CHECK(q.stato() == Cestello::Stato::riavvolge);
    CHECK(q.luce_ferma() == Cestello::Luce::rossa);
    // e nessuna cisterna senza la sua finestra, o sotto i 2000 m: il tubo non esce
    Cestello r(DatiUpaz::carica(DATI + "/aerei/cisterne/upaz.toml"));
    r.azzera(1, 0.0);
    auto bassa = cisterna_dritta(0.0);
    bassa.pos[2] = 1800.0;
    for (int i = 0; i < 600; ++i) r.passo(i * DT, DT, bassa, sonda_lontana(bassa), false, 5000.0, 0.0, 200.0);
    CHECK_FALSE(r.fuori());
    CHECK(r.impronta() == 0u);
}

TEST_CASE("0.90.1: la tabella delle chiusure (docs/11 §6.4): lenta, buona, troppo forte, di traverso, fuori dalla bocca; l'indulgente allarga raggio e forbice") {
    const Cestello q = pronto();
    struct Caso {
        double chiusura, scarto, traverso;
        bool aiuto;
        Cestello::Esito atteso;
    };
    const Caso casi[] = {
        {0.5, 0.0, 0.0, false, Cestello::Esito::incompleto}, {1.5, 0.0, 0.0, false, Cestello::Esito::aggancio}, {2.4, 0.2, 0.0, false, Cestello::Esito::aggancio},
        {4.5, 0.0, 0.0, false, Cestello::Esito::troppo_veloce}, {1.5, 0.0, 1.5, false, Cestello::Esito::di_traverso}, {1.5, 0.45, 0.0, false, Cestello::Esito::fuori_presa},
        // l'indulgente: 0,5 m/s e 0,45 m di scarto agganciano; 3,2 m/s anche; il traverso resta
        {0.5, 0.0, 0.0, true, Cestello::Esito::aggancio}, {1.5, 0.45, 0.0, true, Cestello::Esito::aggancio}, {3.2, 0.0, 0.0, true, Cestello::Esito::aggancio},
        {1.5, 0.0, 1.5, true, Cestello::Esito::di_traverso},
    };
    for (const Caso& k : casi) {
        CAPTURE(k.chiusura);
        CAPTURE(k.scarto);
        CAPTURE(k.aiuto);
        const Cestello r = passa(q, k.chiusura, k.scarto, k.traverso, k.aiuto);
        REQUIRE(r.tentativi() == 1);
        CHECK(r.storia().back().esito == k.atteso);
        CHECK(r.storia().back().aiuto == k.aiuto);
        CHECK(r.agganciato() == (k.atteso == Cestello::Esito::aggancio));
        if (k.traverso == 0.0) CHECK(r.storia().back().chiusura == doctest::Approx(k.chiusura).epsilon(0.03));
    }
    // fra 2,5 e 4 m/s il tubo frusta una volta su quattro (STIMA): dal seme e dal numero del tentativo. Su 400 semi, attorno al 25%
    int frusta = 0, prese = 0;
    for (std::uint64_t seme = 0; seme < 400; ++seme) {
        Cestello p(DatiUpaz::carica(DATI + "/aerei/cisterne/upaz.toml"));
        p.azzera(seme, 0.0);
        for (int i = 0; i < 60 * 40; ++i) {
            const auto c = cisterna_dritta(i * DT);
            p.passo(i * DT, DT, c, sonda_lontana(c), false, 5000.0, 0.0, 200.0);
        }
        const Cestello r = passa(p, 3.2, 0.0, 0.0, false);
        if (r.tentativi() != 1) continue;
        frusta += r.storia().back().esito == Cestello::Esito::frusta;
        prese += r.storia().back().esito == Cestello::Esito::aggancio;
    }
    MESSAGE("a 3,2 m/s: frusta " << frusta << ", aggancio " << prese << " su 400 semi");
    CHECK(frusta + prese == 400);
    CHECK(frusta > 70);
    CHECK(frusta < 130);
    // stesso seme, stesso esito
    CHECK(passa(q, 3.2, 0.0, 0.0, false).storia().back().esito == passa(q, 3.2, 0.0, 0.0, false).storia().back().esito);
}

TEST_CASE("0.90.1: il tamburo. Agganciati, il verde fra 16 e 26 m di tubo; oltre 3 m/s o col tubo tutto fuori ci si stacca; tre tentativi falliti e la cisterna chiude") {
    const Cestello q = passa(pronto(), 1.5, 0.0, 0.0, false);
    REQUIRE(q.agganciato());
    // la testa avanza piano: il tamburo recupera il tubo, e la luce passa dal giallo al verde
    {
        Cestello r = q;
        auto t = q.storia().back().t;   // il passo dell'aggancio
        const auto c0 = cisterna_dritta(t);
        auto testa = r.bocca();
        const auto a = r.asse();
        bool verde = false, giallo = false;
        for (int i = 0; i < 60 * 6; ++i) {
            t += DT;
            const auto c = cisterna_dritta(t);
            const double avanza = 1.0 * i * DT;
            Cestello::SondaRicevitore s;
            s.testa = {testa[0] + a[0] * avanza, testa[1] + (c.pos[1] - c0.pos[1]) + a[1] * avanza, testa[2] + a[2] * avanza};
            s.vel = {c.vel[0] + a[0], c.vel[1] + a[1], c.vel[2] + a[2]};
            s.muso = s.testa, s.fuori = true;
            r.passo(t, DT, c, s, false, 5000.0, 0.0, 30.0);
            if (r.corda() > 26.0) giallo = giallo || r.luce_ferma() == Cestello::Luce::gialla;
            if (r.corda() < 25.5) verde = verde || r.luce_ferma() == Cestello::Luce::verde;
        }
        CHECK(r.agganciato());
        CHECK(giallo);
        CHECK(verde);
        CHECK(r.tubo() < 23.0);
        // poi indietro a 4 m/s: il cestello si sfila, «DISTACCO»
        const auto b = r.bocca();
        const auto c1 = cisterna_dritta(t);
        for (int i = 1; i < 60 * 2 && r.agganciato(); ++i) {
            const double tt = t + i * DT;
            const auto c = cisterna_dritta(tt);
            Cestello::SondaRicevitore s;
            s.testa = {b[0] - a[0] * 4.0 * i * DT, b[1] + (c.pos[1] - c1.pos[1]) - a[1] * 4.0 * i * DT, b[2] - a[2] * 4.0 * i * DT};
            s.vel = {c.vel[0] - a[0] * 4.0, c.vel[1] - a[1] * 4.0, c.vel[2] - a[2] * 4.0};
            s.muso = s.testa, s.fuori = true;
            r.passo(tt, DT, c, s, false, 5000.0, 0.0, 30.0);
        }
        CHECK_FALSE(r.agganciato());
        CHECK(r.distacchi() == 1);
        CHECK(r.ultimo_distacco_ms() > 3.0);
        CHECK(std::find(r.fatti().begin(), r.fatti().end(), "DISTACCO") != r.fatti().end());
    }
    // tre tentativi falliti di fila: la cisterna chiude, rossa fissa
    Cestello r = pronto();
    for (int k = 0; k < 3; ++k) {
        r = passa(r, 0.4, 0.0, 0.0, false, 240);   // troppo lenta; poi la sonda torna indietro (riarma) col prossimo passaggio
        // il riarmo: la sonda lontana, dietro
        for (int i = 0; i < 30; ++i) {
            const auto c = cisterna_dritta(40.0);
            r.passo(40.0, DT, c, sonda_lontana(c), false, 5000.0, 0.0, 30.0);
        }
    }
    CHECK(r.tentativi() == 3);
    CHECK(r.agganci() == 0);
    CHECK(r.chiuso());
    CHECK(r.luce_ferma() == Cestello::Luce::rossa);
}

TEST_CASE("0.90.1, primo passo (c): quanto la turbolenza sposta il cestello a 4000 m (la σ dei 300 m, STIMA del nodo 39)") {
    for (const double w20 : {3.0, 5.0, 10.0, 15.0}) {
        Cestello q = pronto(w20);
        double sy = 0.0, sz = 0.0, my = 0.0, mz = 0.0;
        const int n = 60 * 120;
        for (int i = 0; i < n; ++i) {
            const double t = 40.0 + i * DT;
            const auto c = cisterna_dritta(t);
            q.passo(t, DT, c, sonda_lontana(c), false, 5000.0, 0.0, 200.0);
            const auto d = q.scarto();
            const double z = d[1] + 28.0 * 0.5 / c.tas;   // senza la corrente fissa in giù
            sy += d[0] * d[0], sz += z * z, my = std::max(my, std::abs(d[0])), mz = std::max(mz, std::abs(z));
        }
        MESSAGE("w20 " << w20 << " m/s (σ " << 0.1 * w20 << " m/s a 4000 m): la bocca si sposta rms " << std::sqrt(sy / n) << " m di lato, " << std::sqrt(sz / n) << " m in quota; al più " << my << " e " << mz << " m");
        CHECK(std::sqrt(sy / n) < 0.3);   // meno del raggio di presa: col tempo del giorno si aggancia
    }
}
