#pragma once
// I modelli del gioco come disegni sulla carta (1.12.0, nodo 114): la pianta del velivolo e i fianchi delle armi del foglio del carico, dalle stesse facce
// che si vedono in volo. Una proiezione ortogonale a campioni fitti: di ogni punto dice se è dentro, quanta luce prende (dall'alto a sinistra del foglio) e
// se ci passa uno spigolo. Il colore lo sceglie chi disegna

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "grafica/modello.hpp"

namespace prizrak {

struct DisegnoModello {
    enum class Vista : std::uint8_t { alto_muso_su, fianco };   // il fianco sinistro, col muso a sinistra
    int w = 0, h = 0;
    std::vector<std::uint8_t> luce;    // 0: fuori; da 1 a 255
    std::vector<std::uint8_t> segno;   // 1: uno spigolo fra due facce, 2: il contorno
    bool vuoto() const { return luce.empty(); }
    std::uint8_t a(int x, int y) const { return x < 0 || y < 0 || x >= w || y >= h ? 0 : luce[static_cast<std::size_t>(y) * w + x]; }
    std::uint8_t tratto(int x, int y) const { return segno[static_cast<std::size_t>(y) * w + x]; }

    static DisegnoModello di(const Modello& m, Vista vista, double punti_m) {
        constexpr int F = 4;   // campioni per lato d'un punto
        DisegnoModello d;
        // u a destra, v in basso, p verso chi guarda
        struct P3 {
            double u, v, p;
        };
        const auto gira = [&](int i) -> P3 {
            const float* q = &m.vertici[static_cast<std::size_t>(i) * 3];
            return vista == Vista::alto_muso_su ? P3{q[1], -q[0], q[2]} : P3{-q[0], -q[2], -q[1]};
        };
        std::vector<char> via(m.facce.size(), 0);
        for (const auto& p : m.parti) {
            const bool superficie = p.nome.starts_with("ala") || p.nome.starts_with("flap") || p.nome.starts_with("elevone") || p.nome.starts_with("deriva") || p.nome.starts_with("timone");
            if (p.nascosta && !superficie)
                for (int k = p.prima; k <= p.ultima && k < static_cast<int>(via.size()); ++k) via[static_cast<std::size_t>(k)] = 1;
        }
        double u0 = 1e9, u1 = -1e9, v0 = 1e9, v1 = -1e9;
        for (std::size_t k = 0; k < m.facce.size(); ++k)
            if (!via[k])
                for (const int i : m.facce[k]) {
                    const P3 q = gira(i);
                    u0 = std::min(u0, q.u), u1 = std::max(u1, q.u), v0 = std::min(v0, q.v), v1 = std::max(v1, q.v);
                }
        if (u1 <= u0 || v1 <= v0) return d;
        d.w = std::max(static_cast<int>(std::ceil((u1 - u0) * punti_m)), 1), d.h = std::max(static_cast<int>(std::ceil((v1 - v0) * punti_m)), 1);
        const int fw = d.w * F, fh = d.h * F;
        const double s = punti_m * F, ou = (fw - (u1 - u0) * s) / 2.0 - u0 * s, ov = (fh - (v1 - v0) * s) / 2.0 - v0 * s;
        std::vector<float> z(static_cast<std::size_t>(fw) * fh, -1e9f), l(z.size(), 0.0f);
        std::vector<int> chi(z.size(), -1);
        for (std::size_t k = 0; k < m.facce.size(); ++k) {
            const auto& f = m.facce[k];
            if (via[k] || f.size() < 3) continue;
            const P3 a = gira(f[0]), b = gira(f[1]), c = gira(f[2]);
            double nx = (b.v - a.v) * (c.p - a.p) - (b.p - a.p) * (c.v - a.v), ny = (b.p - a.p) * (c.u - a.u) - (b.u - a.u) * (c.p - a.p), nz = (b.u - a.u) * (c.v - a.v) - (b.v - a.v) * (c.u - a.u);
            const double n = std::sqrt(nx * nx + ny * ny + nz * nz);
            if (n < 1e-9) continue;
            if (nz < 0) nx = -nx, ny = -ny, nz = -nz;
            const double luce = std::max((-0.47 * nx - 0.45 * ny + 0.76 * nz) / n, 0.0);
            // le facce sullo stesso piano sono una sola: niente spigolo in mezzo
            const int piano = static_cast<int>(std::lround(nx / n * 24.0) + 64) * 40000 + static_cast<int>(std::lround(ny / n * 24.0) + 64) * 200 + m.materiale_faccia[k];
            for (std::size_t j = 1; j + 1 < f.size(); ++j) {
                const P3 q[3] = {a, gira(f[j]), gira(f[j + 1])};
                double x[3], y[3];
                for (int i = 0; i < 3; ++i) x[i] = q[i].u * s + ou, y[i] = q[i].v * s + ov;
                const double det = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
                if (std::abs(det) < 1e-9) continue;
                const int xa = std::max(static_cast<int>(std::floor(std::min({x[0], x[1], x[2]}))), 0), xb = std::min(static_cast<int>(std::ceil(std::max({x[0], x[1], x[2]}))), fw - 1);
                const int ya = std::max(static_cast<int>(std::floor(std::min({y[0], y[1], y[2]}))), 0), yb = std::min(static_cast<int>(std::ceil(std::max({y[0], y[1], y[2]}))), fh - 1);
                for (int yy = ya; yy <= yb; ++yy)
                    for (int xx = xa; xx <= xb; ++xx) {
                        const double px = xx + 0.5 - x[0], py = yy + 0.5 - y[0];
                        const double g = (px * (y[2] - y[0]) - (x[2] - x[0]) * py) / det, h = ((x[1] - x[0]) * py - px * (y[1] - y[0])) / det;
                        if (g < -1e-6 || h < -1e-6 || g + h > 1.000001) continue;
                        const float p = static_cast<float>(q[0].p + g * (q[1].p - q[0].p) + h * (q[2].p - q[0].p));
                        const std::size_t i = static_cast<std::size_t>(yy) * fw + xx;
                        if (p > z[i]) z[i] = p, l[i] = static_cast<float>(luce), chi[i] = piano;
                    }
            }
        }
        d.luce.assign(static_cast<std::size_t>(d.w) * d.h, 0), d.segno.assign(d.luce.size(), 0);
        std::vector<int> piani(d.luce.size(), -1);
        for (int y = 0; y < d.h; ++y)
            for (int x = 0; x < d.w; ++x) {
                double somma = 0.0;
                int n = 0;
                for (int j = 0; j < F; ++j)
                    for (int i = 0; i < F; ++i) {
                        const std::size_t q = static_cast<std::size_t>(y * F + j) * fw + x * F + i;
                        if (chi[q] >= 0) somma += l[q], ++n, piani[static_cast<std::size_t>(y) * d.w + x] = chi[q];
                    }
                if (n >= F * F * 2 / 5) d.luce[static_cast<std::size_t>(y) * d.w + x] = static_cast<std::uint8_t>(std::clamp(static_cast<int>(std::lround(somma / n * 254.0)) + 1, 1, 255));
            }
        for (int y = 0; y < d.h; ++y)
            for (int x = 0; x < d.w; ++x) {
                const std::size_t i = static_cast<std::size_t>(y) * d.w + x;
                if (!d.luce[i]) continue;
                if (!d.a(x - 1, y) || !d.a(x + 1, y) || !d.a(x, y - 1) || !d.a(x, y + 1)) d.segno[i] = 2;
                else if (piani[i] != piani[i + 1] || piani[i] != piani[i + static_cast<std::size_t>(d.w)]) d.segno[i] = 1;
            }
        return d;
    }

    // un corpo di rivoluzione con quattro alette, per le armi che non hanno ancora un modello: le misure sono quelle dei dati
    static DisegnoModello di_misure(double lungo, double diametro, double apertura, double punti_m) {
        DisegnoModello d;
        const double ap = std::max(apertura, diametro);
        d.w = std::max(static_cast<int>(std::lround(lungo * punti_m)), 3), d.h = std::max(static_cast<int>(std::lround(ap * punti_m)), 3);
        d.luce.assign(static_cast<std::size_t>(d.w) * d.h, 0), d.segno.assign(d.luce.size(), 0);
        const double r = diametro * punti_m / 2.0, m = d.h / 2.0;
        for (int x = 0; x < d.w; ++x) {
            const double u = (x + 0.5) / d.w, naso = std::min(1.0, u * lungo / (1.6 * diametro)), coda = u > 0.85 ? 1.0 - (u - 0.85) * 3.0 : 1.0;
            const double raggio = std::max(r * std::sqrt(std::max(1.0 - (1.0 - naso) * (1.0 - naso), 0.0)) * coda, 0.6);
            for (int y = 0; y < d.h; ++y) {
                const double v = y + 0.5 - m;
                if (std::abs(v) <= raggio) d.luce[static_cast<std::size_t>(y) * d.w + x] = static_cast<std::uint8_t>(170 - 90 * v / std::max(raggio, 1.0));
                else if (u > 0.82 && std::abs(v) <= m) d.luce[static_cast<std::size_t>(y) * d.w + x] = 120;
            }
        }
        for (int y = 0; y < d.h; ++y)
            for (int x = 0; x < d.w; ++x)
                if (d.a(x, y) && (!d.a(x - 1, y) || !d.a(x + 1, y) || !d.a(x, y - 1) || !d.a(x, y + 1))) d.segno[static_cast<std::size_t>(y) * d.w + x] = 2;
        return d;
    }

    // girato d'un quarto: il muso da sinistra in alto
    DisegnoModello in_piedi() const {
        DisegnoModello d;
        d.w = h, d.h = w, d.luce.resize(luce.size()), d.segno.resize(segno.size());
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) d.luce[static_cast<std::size_t>(x) * h + y] = luce[static_cast<std::size_t>(y) * w + x], d.segno[static_cast<std::size_t>(x) * h + y] = segno[static_cast<std::size_t>(y) * w + x];
        return d;
    }
};

}  // namespace prizrak
