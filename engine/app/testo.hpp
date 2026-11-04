#pragma once
// Numeri per lo schermo all'italiana: virgola decimale, segno meno tipografico, niente «−0,00».

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace prizrak {

inline std::string numero(double v, int decimali, bool segno = false) {
    if (std::abs(v) < 0.5 * std::pow(10.0, -decimali)) v = 0.0;
    char b[32];
    std::snprintf(b, sizeof b, segno ? "%+.*f" : "%.*f", decimali, v);
    std::string s = b;
    std::replace(s.begin(), s.end(), '.', ',');
    if (!s.empty() && s[0] == '-') s.replace(0, 1, "−");
    return s;
}

// «01:32»: minuti e secondi, troncati
inline std::string minuti_secondi(double s) {
    char b[16];
    const int t = static_cast<int>(std::max(s, 0.0));
    std::snprintf(b, sizeof b, "%02d:%02d", t / 60, t % 60);
    return b;
}

}  // namespace prizrak
