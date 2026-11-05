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

// Dov'è la Luna: Astronomical Almanac, termini maggiori, errore di qualche decimo di grado (dossier 07 §8.3). Il giorno è dal 1° gennaio 1986; i, 0 piena, 180 nuova
struct PosizioneLuna {
    double az_gradi = 0.0, el_gradi = 0.0, fase_gradi = 0.0;
};

inline PosizioneLuna posizione_luna(int giorno_anno, double ora_mez, double lat, double lon) {
    constexpr double PI = std::numbers::pi, G = PI / 180.0;
    // giorni da J2000: il 1° gennaio 1986 alle 0 UT è JD 2446431,5
    const double jd = 2446431.5 + (giorno_anno - 1) + (ora_mez - 1.0) / 24.0, d = jd - 2451545.0, T = d / 36525.0;
    const auto gr = [&](double a, double b) { return std::sin((a + b * T) * G); };
    const double l = 218.32 + 481267.881 * T + 6.29 * gr(135.0, 477198.87) - 1.27 * gr(259.3, -413335.36) + 0.66 * gr(235.7, 890534.22) + 0.21 * gr(269.9, 954397.74) - 0.19 * gr(357.5, 35999.05) - 0.11 * gr(186.5, 966404.03);
    const double b = 5.13 * gr(93.3, 483202.02) + 0.28 * gr(228.2, 960400.89) - 0.28 * gr(318.3, 6003.15) - 0.17 * gr(217.6, -407332.21);
    const double e = (23.439 - 0.013 * T) * G, lr = l * G, br = b * G;
    const double x = std::cos(br) * std::cos(lr), y = std::cos(e) * std::cos(br) * std::sin(lr) - std::sin(e) * std::sin(br), z = std::sin(e) * std::cos(br) * std::sin(lr) + std::cos(e) * std::sin(br);
    const double ra = std::atan2(y, x), dec = std::asin(z);
    const double gmst = (280.46061837 + 360.98564736629 * d) * G, ha = gmst + lon * G - ra, la = lat * G;
    const double s_el = std::sin(la) * std::sin(dec) + std::cos(la) * std::cos(dec) * std::cos(ha);
    double az = std::atan2(std::sin(ha), std::cos(ha) * std::sin(la) - std::tan(dec) * std::cos(la)) + PI;
    if (az >= 2.0 * PI) az -= 2.0 * PI;
    // la fase: l'angolo fra Sole e Luna visti da qui, dalla longitudine media del Sole
    const double M = (357.529 + 35999.050 * T) * G, ls = (280.459 + 36000.770 * T) * G + (1.915 * std::sin(M) + 0.020 * std::sin(2.0 * M)) * G;
    const double el_sl = std::acos(std::clamp(std::cos(br) * std::cos(lr - ls), -1.0, 1.0)) / G;
    return {az / G, std::asin(std::clamp(s_el, -1.0, 1.0)) / G, 180.0 - el_sl};
}

// Illuminamento in lux (dossier 07 §8.2 e §8.3): la tabella del Sole, fra le sue voci in logaritmo; la Luna con la legge di Allen
inline double lux_sole(double el) {
    static constexpr double E[][2] = {{-18.0, 0.000645}, {-15.0, 0.00202}, {-12.0, 0.00806}, {-9.0, 0.116}, {-6.0, 3.41}, {-3.0, 79.0}, {0.0, 759.0}, {10.0, 11100.0}, {30.0, 46300.0}, {90.0, 129000.0}};
    if (el <= E[0][0]) return 0.0;
    for (int i = 1; i < 10; ++i)
        if (el <= E[i][0]) {
            const double f = (el - E[i - 1][0]) / (E[i][0] - E[i - 1][0]);
            return std::pow(10.0, std::log10(E[i - 1][1]) + f * (std::log10(E[i][1]) - std::log10(E[i - 1][1])));
        }
    return E[9][1];
}

inline double lux_luna(double el, double fase_gradi) {
    if (el <= 0.0) return 0.0;
    constexpr double G = std::numbers::pi / 180.0, K = 0.25;
    const double i = std::abs(fase_gradi), s = std::sin(el * G);
    const double X = 1.0 / (s + 0.50572 * std::pow(el + 6.07995, -1.6364));   // Kasten e Young
    return 0.267 * std::pow(10.0, -0.4 * (0.026 * i + 4e-9 * i * i * i * i)) * s * std::pow(10.0, -0.4 * K * (X - 1.0));
}

}  // namespace prizrak
