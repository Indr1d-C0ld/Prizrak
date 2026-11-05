#pragma once
// Dov'è il Sole, dal giorno dell'anno e dall'ora dell'Europa centrale (MEZ, UTC+1: nell'ottobre 1986 l'ora legale era già finita). Le formule di Spencer (1971) che usa anche il
// calcolatore solare della NOAA: l'errore è di pochi decimi di grado, molto meno di quanto si veda sulla scena.

#include <algorithm>
#include <cmath>
#include <numbers>

namespace prizrak {

struct PosizioneSole {
    double az_gradi = 0.0, el_gradi = 0.0;   // azimut da nord in senso orario, elevazione
};

inline PosizioneSole posizione_sole(int giorno_anno, double ora_mez, double lat, double lon) {
    constexpr double PI = std::numbers::pi, G = PI / 180.0;
    const double g = 2.0 * PI / 365.0 * (giorno_anno - 1 + (ora_mez - 1.0 - 12.0) / 24.0);
    const double eq_min = 229.18 * (0.000075 + 0.001868 * std::cos(g) - 0.032077 * std::sin(g) - 0.014615 * std::cos(2 * g) - 0.040849 * std::sin(2 * g));
    const double decl = 0.006918 - 0.399912 * std::cos(g) + 0.070257 * std::sin(g) - 0.006758 * std::cos(2 * g) + 0.000907 * std::sin(2 * g) - 0.002697 * std::cos(3 * g) + 0.00148 * std::sin(3 * g);
    const double solare_min = ora_mez * 60.0 + eq_min + 4.0 * lon - 60.0;
    const double angolo = (solare_min / 4.0 - 180.0) * G;
    const double la = lat * G;
    const double s_el = std::sin(la) * std::sin(decl) + std::cos(la) * std::cos(decl) * std::cos(angolo);
    const double el = std::asin(std::clamp(s_el, -1.0, 1.0));
    // da nord, in senso orario: al mattino a est, il pomeriggio a ovest
    double az = std::atan2(std::sin(angolo), std::cos(angolo) * std::sin(la) - std::tan(decl) * std::cos(la)) + PI;
    if (az >= 2.0 * PI) az -= 2.0 * PI;
    return {az / G, el / G};
}

}  // namespace prizrak
