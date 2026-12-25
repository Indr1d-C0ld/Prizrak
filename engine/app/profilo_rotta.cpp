#include "profilo_rotta.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {
constexpr double RAGGIO_EFFICACE = 4.0 / 3.0 * 6'371'000.0;   // lo stesso di nucleo/src/radar.cpp
constexpr double GRADI = std::numbers::pi / 180.0;
}  // namespace

FasciaVista fascia_vista(const RadarNoto& r, const Terreno& t, double x, double y) {
    const double dx = x - r.x, dy = y - r.y, d = std::hypot(dx, dy);
    FasciaVista f;
    if (d < 1.0) return f;
    // l'elevazione dell'antenna: el = asin(dz / r), cioè dz = d · tan(el)
    f.sotto = r.el_min <= -90.0 ? -1e9 : r.z + d * std::tan(r.el_min * GRADI);
    f.sopra = r.el_max >= 90.0 ? 1e9 : r.z + d * std::tan(r.el_max * GRADI);
    if (r.schermo_m > 0.0) {
        if (d >= r.schermo_m) return {};
        const double h = std::sqrt(r.schermo_m * r.schermo_m - d * d);
        f.sotto = std::max(f.sotto, r.z - h), f.sopra = std::min(f.sopra, r.z + h);
    }
    // gli stessi campioni di Radar::linea_di_vista: un ostacolo alto h a una frazione s della strada lascia passare solo sopra za + (h − za) / s
    const int n = std::max(2, static_cast<int>(d / (t.lato() * 0.75)));
    for (int i = 1; i < n; ++i) {
        const double s = static_cast<double>(i) / n, d1 = s * d;
        const double h = t.quota_griglia(r.x + dx * s, r.y + dy * s) + d1 * (d - d1) / (2.0 * RAGGIO_EFFICACE);
        f.sotto = std::max(f.sotto, r.z + (h - r.z) / s);
    }
    const double n2 = std::max(d * d, 1.0);
    for (const Terreno::Timbro& k : t.timbri()) {
        const double giro = 1.5 * k.diametro, s0 = ((k.x - r.x) * dx + (k.y - r.y) * dy) / n2, mezzo = std::sqrt(n2);
        if (std::hypot(r.x + dx * s0 - k.x, r.y + dy * s0 - k.y) > giro) continue;
        const double da = std::max(s0 - giro / mezzo, 0.0), a = std::min(s0 + giro / mezzo, 1.0);
        const int passi = std::max(static_cast<int>((a - da) * mezzo / (k.diametro / 16.0)), 1);
        for (int i = 0; i <= passi; ++i) {
            const double s = da + (a - da) * i / passi, d1 = s * d;
            const double h = t.quota(r.x + dx * s, r.y + dy * s) + d1 * (d - d1) / (2.0 * RAGGIO_EFFICACE);
            if (s > 1e-9) f.sotto = std::max(f.sotto, r.z + (h - r.z) / s);
            else if (h > r.z) return {};
        }
    }
    return f;
}

ProfiloRotta calcola_profilo(const Terreno& t, const std::vector<std::array<double, 2>>& rotta, const std::vector<RadarNoto>& radar) {
    ProfiloRotta p;
    p.rotta = rotta, p.radar = radar;
    for (std::size_t i = 0; i < rotta.size(); ++i) {
        if (i) p.lungo += std::hypot(rotta[i][0] - rotta[i - 1][0], rotta[i][1] - rotta[i - 1][1]);
        p.punti_s.push_back(p.lungo);
    }
    if (rotta.size() < 2 || p.lungo < 1.0) return p;
    p.campioni.resize(ProfiloRotta::CAMPIONI);
    std::size_t i = 1;
    for (int k = 0; k < ProfiloRotta::CAMPIONI; ++k) {
        ProfiloRotta::Campione& c = p.campioni[static_cast<std::size_t>(k)];
        c.s = p.lungo * k / (ProfiloRotta::CAMPIONI - 1);
        while (i + 1 < rotta.size() && p.punti_s[i] < c.s) ++i;
        const double tratto = p.punti_s[i] - p.punti_s[i - 1], u = tratto > 1e-6 ? std::clamp((c.s - p.punti_s[i - 1]) / tratto, 0.0, 1.0) : 0.0;
        c.x = rotta[i - 1][0] + (rotta[i][0] - rotta[i - 1][0]) * u, c.y = rotta[i - 1][1] + (rotta[i][1] - rotta[i - 1][1]) * u;
        c.suolo = t.quota(c.x, c.y);
        for (int r = 0; r < static_cast<int>(radar.size()); ++r) {
            const FasciaVista f = fascia_vista(radar[static_cast<std::size_t>(r)], t, c.x, c.y);
            if (!f.c_e()) continue;
            // sotto il terreno non si vola: la quota da cui si è in vista parte da lì
            const double q = std::max(f.sotto, c.suolo);
            if (q <= f.sopra && q < c.nascosta) c.nascosta = q, c.radar = r;
            c.visto |= f.contiene(c.suolo + ProfiloRotta::ALTEZZA_M);
        }
        if (c.visto) p.visto_m += p.lungo / (ProfiloRotta::CAMPIONI - 1);
    }
    p.visto_m = std::min(p.visto_m, p.lungo);
    return p;
}

}  // namespace prizrak
