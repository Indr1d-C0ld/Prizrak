#pragma once
// Gli attrezzi comuni delle prove del nodo 82 (prove_nato*.cpp): un terreno piatto, i dati veri, un mondo di prova col Prizrak che va dritto.

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "danno_componenti.hpp"
#include "irst.hpp"
#include "nato.hpp"
#include "nucleo/terreno.hpp"

namespace np {
using namespace prizrak;

inline const std::string DATI = PRIZRAK_DATI;
inline constexpr double DT = 1.0 / 60.0;
inline constexpr double G = std::numbers::pi / 180.0;

inline const Terreno& suolo() {
    static const Terreno t = Terreno::piatto(801, 500.0, 0.0);
    return t;
}
inline const Sagome& sagome() {
    static const Sagome s = Sagome::carica(DATI + "/danni/sagome.toml");
    return s;
}
inline const FirmeIR& firme() {
    static const FirmeIR f = FirmeIR::carica(DATI + "/sensori/firma_ir.toml");
    return f;
}
inline const DatiIrst& irst() {
    static const DatiIrst d = DatiIrst::carica(DATI + "/sensori/irst.toml");
    return d;
}
inline const FirmaRadar& firma_prizrak() {
    static const FirmaRadar f = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    return f;
}
inline const FirmaRadar& firma_normale() {
    static const FirmaRadar f = FirmaRadar::costante(5.0);
    return f;
}

// Un mondo di prova: il Prizrak in quel punto con quella velocità, di giorno col tempo buono
inline MondoNato mondo(double x, double y, double z, double vx, double vy, double vz = 0.0) {
    MondoNato m;
    m.dt = DT;
    m.prizrak.id = 1;
    m.prizrak.x = x, m.prizrak.y = y, m.prizrak.z = z, m.prizrak.vx = vx, m.prizrak.vy = vy, m.prizrak.vz = vz;
    const double v = std::max(std::sqrt(vx * vx + vy * vy + vz * vz), 1.0);
    m.prizrak.avanti = {vx / v, vy / v, vz / v};
    m.prizrak.destra = {vy / v, -vx / v, 0.0};
    m.firma = &firma_prizrak();
    m.ir.id = 1;
    m.ir.x = x, m.ir.y = y, m.ir.z = z, m.ir.vx = vx, m.ir.vy = vy, m.ir.vz = vz;
    m.ir.avanti = m.prizrak.avanti;
    m.ir.regime = 1.0;
    m.ir.apertura_m = 14.0;
    m.aria.visibilita_m = 30000.0;
    m.aria.terreno = &suolo();
    m.ambito.terreno = &suolo();
    return m;
}
// il Prizrak avanza di un passo, dritto
inline void avanti(MondoNato& m) {
    m.t += m.dt;
    m.prizrak.x += m.prizrak.vx * m.dt, m.prizrak.y += m.prizrak.vy * m.dt, m.prizrak.z += m.prizrak.vz * m.dt;
    m.ir.x = m.prizrak.x, m.ir.y = m.prizrak.y, m.ir.z = m.prizrak.z;
}
// cambia la rotta del Prizrak (e i suoi assi)
inline void rotta(MondoNato& m, double vx, double vy, double vz = 0.0) {
    m.prizrak.vx = vx, m.prizrak.vy = vy, m.prizrak.vz = vz;
    const double v = std::max(std::sqrt(vx * vx + vy * vy + vz * vz), 1.0);
    m.prizrak.avanti = {vx / v, vy / v, vz / v};
    m.prizrak.destra = {vy / v, -vx / v, 0.0};
    m.ir.vx = vx, m.ir.vy = vy, m.ir.vz = vz;
    m.ir.avanti = m.prizrak.avanti;
}
inline std::unique_ptr<ArmiNato> nato(LivelloNato l, std::uint64_t seme = 1986) { return std::make_unique<ArmiNato>(DATI, suolo(), seme, l, &sagome(), &firme(), &irst()); }
// Un ArmiNato con i soli pezzi della prova: quelli dello scenario tornano in caserma
inline std::unique_ptr<ArmiNato> solo(LivelloNato l, std::uint64_t seme = 1986) {
    auto n = nato(l, seme);
    n->togli_reparti();
    return n;
}
inline int conta(const std::vector<EventoNato>& e, TipoEventoNato t) {
    return static_cast<int>(std::count_if(e.begin(), e.end(), [t](const EventoNato& q) { return q.tipo == t; }));
}
inline double quando(const std::vector<EventoNato>& e, TipoEventoNato t) {
    for (const auto& q : e)
        if (q.tipo == t) return q.t;
    return -1.0;
}
// fa girare il mondo per quei secondi, col Prizrak che va dritto; raccoglie gli eventi
inline void gira(ArmiNato& n, MondoNato& m, double secondi, std::vector<EventoNato>& eventi) {
    for (int i = 0; i < static_cast<int>(std::lround(secondi / DT)); ++i) {
        avanti(m);
        n.passo(m);
        for (const auto& e : n.eventi()) eventi.push_back(e);
        n.eventi().clear();
    }
}

// Un missile fatto volare da solo contro un bersaglio che va dritto, col riferimento sempre valido: velocità massima, tempo e distanza minima
struct Volo {
    double v_max = 0.0, t = 0.0, d_min = 1e18, percorso = 0.0, v_fine = 0.0;   // v_fine: la velocità all'arrivo (0.82.1)
    EsitoOrdigno esito = EsitoOrdigno::in_volo;
};
inline Volo vola(const DatiArma& d, std::array<double, 3> pos, std::array<double, 3> vel, std::array<double, 3> pb, std::array<double, 3> vb, bool guidato = true) {
    Ordigno o;
    o.d = &d, o.massa = d.massa;
    o.x = pos[0], o.y = pos[1], o.z = pos[2], o.vx = vel[0], o.vy = vel[1], o.vz = vel[2];
    Ambito amb;
    amb.terreno = &suolo();
    Volo r;
    while (o.esito == EsitoOrdigno::in_volo && r.t < 400.0) {
        for (int i = 0; i < 3; ++i) pb[static_cast<std::size_t>(i)] += vb[static_cast<std::size_t>(i)] * DT;
        const Riferimento rif{guidato, pb[0], pb[1], pb[2], vb[0], vb[1], vb[2]};
        const Riferimento bers{true, pb[0], pb[1], pb[2], vb[0], vb[1], vb[2]};
        // la distanza minima dentro il passo: il moto relativo è un segmento
        const std::array<double, 3> a{o.x - (pb[0] - vb[0] * DT), o.y - (pb[1] - vb[1] * DT), o.z - (pb[2] - vb[2] * DT)};
        Balistica::avanza(o, DT, rif, bers, amb);
        r.t += DT;
        r.v_max = std::max(r.v_max, std::sqrt(o.vx * o.vx + o.vy * o.vy + o.vz * o.vz));
        const std::array<double, 3> b{o.x - pb[0], o.y - pb[1], o.z - pb[2]}, d3{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
        const double dd = d3[0] * d3[0] + d3[1] * d3[1] + d3[2] * d3[2];
        const double f = dd > 0.0 ? std::clamp(-(a[0] * d3[0] + a[1] * d3[1] + a[2] * d3[2]) / dd, 0.0, 1.0) : 0.0;
        r.d_min = std::min(r.d_min, std::sqrt((a[0] + d3[0] * f) * (a[0] + d3[0] * f) + (a[1] + d3[1] * f) * (a[1] + d3[1] * f) + (a[2] + d3[2] * f) * (a[2] + d3[2] * f)));
    }
    r.esito = o.esito;
    r.percorso = o.percorso;
    r.v_fine = std::sqrt(o.vx * o.vx + o.vy * o.vy + o.vz * o.vz);
    if (o.esito == EsitoOrdigno::esploso_prossimita) r.d_min = std::min(r.d_min, o.distanza_minima);
    return r;
}
inline DatiArma arma(const std::string& id) { return DatiArma::carica(DATI + "/armi/" + id + ".toml"); }
}  // namespace np
