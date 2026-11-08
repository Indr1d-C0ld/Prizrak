#pragma once
// L'E-3A NATO (nodo 72; dossier 04 §3.1 e §6.4, dossier 06 §9.3): le orbite di crisi e di guerra di data/sensori/awacs.toml. Un ippodromo fra due punti,
// percorso di continuo alla velocità di crociera: dove sta l'E-3 dipende solo dall'ora del giorno, così il nastro non deve portarlo. Pura geometria.

#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace prizrak {

struct OrbitaAwacs {
    std::string nome;
    double tensione_min = 0.0;   // dalla tensione del teatro all'inizio della sortita
    bool guerra = false;         // solo in guerra aperta
    double ax = 0, ay = 0, bx = 0, by = 0;   // i due capi, nel piano locale
    std::array<double, 4> geo{};             // lat, lon dei due capi
    double quota_m = 9150.0, v_ms = 170.0, raggio_m = 9000.0;

    struct Posa {
        double x = 0, y = 0, z = 0, prua = 0;
    };
    // all'ora t (secondi dalla mezzanotte del primo giorno): andata sul lato destro, virata, ritorno sull'altro lato, virata
    Posa posa(double t) const {
        constexpr double PI = 3.14159265358979323846;
        const double dx = bx - ax, dy = by - ay, l = std::max(std::hypot(dx, dy), 1.0), ux = dx / l, uy = dy / l;
        const double nx = uy, ny = -ux;   // a destra della direzione da a a b: lì si torna
        const double r = raggio_m, giro = 2.0 * l + 2.0 * PI * r;
        double s = std::fmod(v_ms * t, giro);
        if (s < 0.0) s += giro;
        Posa p;
        p.z = quota_m;
        const auto prua = [&](double vx, double vy) { return std::fmod(std::atan2(vx, vy) * 180.0 / PI + 360.0, 360.0); };
        if (s < l) {
            p.x = ax + ux * s, p.y = ay + uy * s, p.prua = prua(ux, uy);
        } else if (s < l + PI * r) {
            // la virata a destra in fondo: attorno al centro a mezzo raggio di lato
            const double a = (s - l) / r, cx = bx + nx * r, cy = by + ny * r;
            p.x = cx - nx * r * std::cos(a) + ux * r * std::sin(a), p.y = cy - ny * r * std::cos(a) + uy * r * std::sin(a);
            p.prua = prua(ux * std::cos(a) + nx * std::sin(a), uy * std::cos(a) + ny * std::sin(a));
        } else if (s < 2.0 * l + PI * r) {
            const double k = s - l - PI * r;
            p.x = bx + 2.0 * nx * r - ux * k, p.y = by + 2.0 * ny * r - uy * k, p.prua = prua(-ux, -uy);
        } else {
            const double a = (s - 2.0 * l - PI * r) / r, cx = ax + nx * r, cy = ay + ny * r;
            p.x = cx + nx * r * std::cos(a) - ux * r * std::sin(a), p.y = cy + ny * r * std::cos(a) - uy * r * std::sin(a);
            p.prua = prua(-ux * std::cos(a) - nx * std::sin(a), -uy * std::cos(a) - ny * std::sin(a));
        }
        return p;
    }
    // l'ippodromo per le carte: i due lati, chiusi dalle virate a tratti
    std::vector<std::array<double, 2>> linea() const {
        std::vector<std::array<double, 2>> v;
        const double giro = 2.0 * std::max(std::hypot(bx - ax, by - ay), 1.0) + 2.0 * 3.14159265358979323846 * raggio_m;
        for (int k = 0; k <= 48; ++k) {
            const Posa p = posa(giro * k / 48.0 / v_ms);
            v.push_back({p.x, p.y});
        }
        return v;
    }
};

}  // namespace prizrak
