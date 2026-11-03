#include "nucleo/brandeggio.hpp"

#include <algorithm>
#include <cmath>

namespace prizrak {

double Brandeggio::curva(double deflessione) const {
    const double d = std::clamp((deflessione - r_.zona_morta) / (1.0 - r_.zona_morta), 0.0, 1.0);
    return std::pow(d, r_.esponente);
}

ComandoBrandeggio Brandeggio::aggiorna(const IngressoBrandeggio& in, double dt) {
    ComandoBrandeggio c;

    // asse analogico e mouse a leva: deflessione radiale, direzione conservata
    auto deflessione = [&](double x, double y) {
        const double m = std::hypot(x, y);
        if (m <= 0.0) return;
        const double v = curva(std::min(m, 1.0)) * r_.fondo_scala;
        c.vel_x += x / m * v;
        c.vel_y += y / m * v;
    };
    deflessione(in.asse_x, in.asse_y);
    if (in.leva) deflessione(in.leva_x / r_.pixel_fondo_scala, in.leva_y / r_.pixel_fondo_scala);

    // tastierino e cappello: un passo alla pressione, poi, se tenuto, la rampa di velocità
    const int dx = std::clamp(in.dir_x, -1, 1), dy = std::clamp(in.dir_y, -1, 1);
    if (dx != 0 || dy != 0) {
        const double norma = (dx != 0 && dy != 0) ? std::sqrt(0.5) : 1.0;   // le diagonali non vanno più veloci
        if (dx != dir_x_prec_ || dy != dir_y_prec_) {
            tenuto_s_ = 0.0;
            c.passo_x += dx * norma * r_.passo_campi;
            c.passo_y += dy * norma * r_.passo_campi;
        } else {
            tenuto_s_ += dt;
        }
        if (tenuto_s_ > r_.tocco_s) {
            const double f = std::min(1.0, (tenuto_s_ - r_.tocco_s) / r_.rampa_s);
            const double v = r_.rampa_inizio + (r_.rampa_fine - r_.rampa_inizio) * f;
            c.vel_x += dx * norma * v * r_.fondo_scala;
            c.vel_y += dy * norma * v * r_.fondo_scala;
        }
    } else {
        tenuto_s_ = 0.0;
    }
    dir_x_prec_ = dx;
    dir_y_prec_ = dy;

    // mouse a sfera: lo spostamento è già un angolo, in campi
    const double segno = r_.inverti_mouse ? -1.0 : 1.0;
    c.passo_x += segno * in.mouse_x / r_.conteggi_per_campo;
    c.passo_y += segno * in.mouse_y / r_.conteggi_per_campo;

    if (in.lento) {
        c.vel_x *= r_.lento;
        c.vel_y *= r_.lento;
        c.passo_x *= r_.lento;
        c.passo_y *= r_.lento;
    }
    return c;
}

ComandoBrandeggio Brandeggio::quantizza(const ComandoBrandeggio& c) {
    auto q = [](double v, double k) { return std::round(v * k) / k; };
    return {q(c.vel_x, 4096.0), q(c.vel_y, 4096.0), q(c.passo_x, 65536.0), q(c.passo_y, 65536.0)};
}

}  // namespace prizrak
