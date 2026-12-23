#include "grafica/schermo.hpp"

#include <algorithm>

namespace prizrak {

int scala_intera(int w, int h) { return std::max(1, std::min(w / LARGHEZZA_TELA, h / ALTEZZA_TELA)); }

double uso_area(int w, int h) {
    if (w <= 0 || h <= 0) return 0.0;
    const int k = scala_intera(w, h);
    const double coperta = static_cast<double>(std::min(w, LARGHEZZA_TELA * k)) * std::min(h, ALTEZZA_TELA * k);
    return coperta / (static_cast<double>(w) * h);
}

int scala_che_entra(const MisuraSchermo& s) { return std::min(scala_intera(s.utile_w - s.bordo_w, s.utile_h - s.bordo_h), SCALA_MASSIMA); }

int scala_finestra(int scelta, const MisuraSchermo& s) {
    const int massima = scala_che_entra(s);
    return scelta <= 0 ? massima : std::min(scelta, massima);
}

bool conviene_sfumata(int w, int h) { return w >= SFUMATA_DA_W && uso_area(w, h) < SFUMATA_SOTTO; }

}  // namespace prizrak
