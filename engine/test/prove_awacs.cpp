// L'E-3 (nodo 72): l'orbita è un ippodromo continuo; il radar dà i numeri del dossier 06 §9.3 contro il Prizrak (di fronte non lo vede, di fianco
// fuori dal notch sì, al traverso preciso no); in crisi è in orbita e ha il Prizrak in traccia; spento, per i nastri di prima, non c'è.
#include "doctest.h"

#include <cmath>
#include <string>

#include "awacs.hpp"
#include "volo_prova.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
const VoloProva& teatro() {
    static const VoloProva v(DATI);
    return v;
}
// il Prizrak a 100 m sul suolo, a 250 m/s, con quella prua
BersaglioRadar prizrak_a(double lat, double lon, double prua) {
    BersaglioRadar b;
    b.id = 1;
    teatro().terreno().metri(lat, lon, b.x, b.y);
    b.z = teatro().terreno().quota(b.x, b.y) + 100.0;
    const double g = 3.14159265358979 / 180.0, ax = std::sin(prua * g), ay = std::cos(prua * g);
    b.vx = 250.0 * ax, b.vy = 250.0 * ay;
    b.avanti = {ax, ay, 0.0};
    b.destra = {ay, -ax, 0.0};
    b.giu = {0.0, 0.0, -1.0};
    return b;
}
}  // namespace

TEST_CASE("E-3: l'orbita è un ippodromo continuo, alla sua velocità, e torna su se stessa") {
    OrbitaAwacs o;
    teatro().terreno().metri(50.30, 8.05, o.ax, o.ay);
    teatro().terreno().metri(51.20, 8.15, o.bx, o.by);
    const double l = std::hypot(o.bx - o.ax, o.by - o.ay), giro = (2.0 * l + 2.0 * 3.14159265358979 * o.raggio_m) / o.v_ms;
    OrbitaAwacs::Posa prima = o.posa(0.0);
    double massimo = 0.0, lontano = 0.0;
    for (double t = 1.0; t <= giro; t += 1.0) {
        const OrbitaAwacs::Posa p = o.posa(t);
        massimo = std::max(massimo, std::hypot(p.x - prima.x, p.y - prima.y));
        lontano = std::max(lontano, std::hypot(p.x - o.ax, p.y - o.ay));
        CHECK(p.z == doctest::Approx(9150.0));
        prima = p;
    }
    CHECK(massimo <= o.v_ms * 1.001);   // nessun salto, neanche nelle virate
    CHECK(lontano > l);                 // arriva in fondo e gira
    const OrbitaAwacs::Posa a = o.posa(0.0), b = o.posa(giro);
    CHECK(std::hypot(a.x - b.x, a.y - b.y) < 1.0);
    CHECK(std::abs(std::remainder(o.posa(10.0).prua - std::atan2(o.bx - o.ax, o.by - o.ay) * 180.0 / 3.14159265358979, 360.0)) < 0.1);
}

TEST_CASE("E-3: il radar del dossier 06 §9.3 contro il Prizrak a 100 m: di fronte no, di fianco fuori dal notch sì, al traverso preciso no") {
    Radar r(DatiRadar::carica(DATI + "/radar/apy2.toml"), 9500, 0.0, 0.0, 0.0);
    double x = 0.0, y = 0.0;
    teatro().terreno().metri(50.70, 8.10, x, y);
    r.posiziona(x, y, 9150.0, 0.0);
    const FirmaRadar firma = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    // a circa 205 km, sopra il bacino di Erfurt: l'E-3 è a ovest
    const Passaggio fronte = r.stima(prizrak_a(50.70, 11.00, 270.0), firma, teatro().terreno());
    const Passaggio fianco = r.stima(prizrak_a(50.70, 11.00, 20.0), firma, teatro().terreno());
    const Passaggio traverso = r.stima(prizrak_a(50.70, 11.00, 0.0), firma, teatro().terreno());
    MESSAGE("a " << fronte.distanza / 1000.0 << " km: di fronte σ " << fronte.sigma << " Pd " << fronte.pd << "; di fianco σ " << fianco.sigma << " Pd " << fianco.pd << "; al traverso σ " << traverso.sigma
                 << std::string(traverso.nel_notch ? ", nel notch" : ""));
    CHECK(fronte.visibile);
    CHECK(fronte.distanza > 190000.0);
    CHECK(fronte.pd < 0.2);          // 0,07 m²: 137 km
    CHECK(fianco.pd > 0.5);          // fuori dal notch: 265 km
    CHECK_FALSE(fianco.nel_notch);
    CHECK(traverso.nel_notch);       // 250·cos 90° = 0 < 15 m/s
    CHECK(traverso.pd == 0.0);
    // la finestra del notch a 250 m/s: ±3,4°
    CHECK(r.stima(prizrak_a(50.70, 11.00, 3.0), firma, teatro().terreno()).nel_notch);
    CHECK_FALSE(r.stima(prizrak_a(50.70, 11.00, 4.0), firma, teatro().terreno()).nel_notch);
}

TEST_CASE("E-3: in crisi l'orbita c'è giorno e notte e il Prizrak di sbieco è in traccia; spento per i nastri di prima") {
    VoloProva v(DATI);
    StatoTeatro st;
    st.tensione = 1.0;
    v.imposta_stato(st);
    v.imposta_partenza(50.70, 11.00, 300.0, 20.0);   // nella RDT, a 300 m, 20° fuori dal traverso dell'E-3 a ovest
    v.imposta_ora(3.0 * 3600.0);                     // di notte, senza il calendario dell'E-3 di pace
    bool in_traccia = false;
    for (int i = 0; i < 60 * 90; ++i) {
        v.passo({}, DT);
        in_traccia |= v.awacs_in_traccia() > 0;
    }
    REQUIRE_FALSE(v.awacs().empty());
    bool orbita = false;
    for (const auto& a : v.awacs()) orbita |= a.orbita >= 0 && a.in_orbita;
    CHECK(orbita);
    CHECK(in_traccia);
    REQUIRE(v.awacs_vicino() != nullptr);
    CHECK(v.awacs_vicino()->z == doctest::Approx(9150.0));
    CHECK_FALSE(v.orbite_awacs().empty());
    // spento: come nei nastri di prima della 0.72
    VoloProva w(DATI);
    RegoleVolo r;
    r.awacs = false;
    w.imposta_regole(r);
    w.imposta_stato(st);
    w.imposta_partenza(50.70, 11.00, 300.0, 20.0);
    for (int i = 0; i < 60 * 5; ++i) w.passo({}, DT);
    CHECK(w.awacs().empty());
    CHECK(w.orbite_awacs().empty());
}
