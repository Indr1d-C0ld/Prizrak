#pragma once
// Camera prospettica come in tools/stile/raster3d.py: x verso est, y verso nord, z in alto; prua dal nord in senso
// orario, beccheggio positivo a cabrare, rollio positivo con l'ala destra in basso. Proietta su un rettangolo della
// tela con focale in pixel.

#include <cmath>
#include <numbers>

#include "grafica/tela.hpp"

namespace prizrak {

struct V3 {
    double x = 0.0, y = 0.0, z = 0.0;
};
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, double k) { return {a.x * k, a.y * k, a.z * k}; }
inline double punto(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 vettoriale(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double norma(V3 a) { return std::sqrt(punto(a, a)); }

// La focale in punti, come tipo suo: non si scambia col campo in gradi
struct Focale {
    double punti = 1.0;
};

class Camera {
public:
    // campo_deg: campo orizzontale della vista
    Camera(V3 pos, double prua_deg, double beccheggio_deg, double rollio_deg, Rettangolo vista, double campo_deg)
        : Camera(pos, prua_deg, beccheggio_deg, rollio_deg, vista, Focale{vista.w / 2.0 / std::tan(campo_deg * (std::numbers::pi / 180.0) / 2.0)}) {}
    // la stessa cosa con la focale già data (le viste di cabina: FOCALE_MONDO)
    Camera(V3 pos, double prua_deg, double beccheggio_deg, double rollio_deg, Rettangolo vista, Focale focale)
        : pos_(pos), vista_(vista) {
        constexpr double G = std::numbers::pi / 180.0;
        const double p = prua_deg * G, b = beccheggio_deg * G, r = rollio_deg * G;
        avanti_ = {std::sin(p) * std::cos(b), std::cos(p) * std::cos(b), std::sin(b)};
        const V3 destra0{std::cos(p), -std::sin(p), 0.0};
        const V3 su0 = vettoriale(destra0, avanti_);
        destra_ = destra0 * std::cos(r) - su0 * std::sin(r);
        su_ = su0 * std::cos(r) + destra0 * std::sin(r);
        f_ = focale.punti;
        cx_ = vista.x + vista.w / 2.0;
        cy_ = vista.y + vista.h / 2.0;
    }

    // Spazio della camera: x a destra, y in alto, z avanti (distanza lungo la vista)
    V3 in_camera(V3 p) const {
        const V3 d = p - pos_;
        return {punto(d, destra_), punto(d, su_), punto(d, avanti_)};
    }

    const V3& pos() const { return pos_; }
    const V3& avanti() const { return avanti_; }
    const V3& destra() const { return destra_; }
    const V3& su() const { return su_; }
    double focale() const { return f_; }
    double cx() const { return cx_; }
    double cy() const { return cy_; }
    const Rettangolo& vista() const { return vista_; }

private:
    V3 pos_, avanti_, destra_, su_;
    Rettangolo vista_;
    double f_ = 1.0, cx_ = 0.0, cy_ = 0.0;
};

}  // namespace prizrak
