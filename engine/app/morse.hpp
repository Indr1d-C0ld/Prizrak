#pragma once
// L'identificativo in Morse di un radiofaro: quando il tono suona, dato il tempo. Velocità di circa 7 parole al minuto, pausa fra una ripetizione e l'altra: STIMA, l'Annesso 10 dell'ICAO non si è potuto riscontrare.

#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace prizrak::morse {

inline constexpr double PUNTO_S = 0.17, PAUSA_S = 3.0;

inline const char* lettera(char c) {
    static constexpr std::array<const char*, 26> L{".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.."};
    return c >= 'A' && c <= 'Z' ? L[static_cast<std::size_t>(c - 'A')] : "";
}

// i tratti accesi e spenti, in unità di punto: acceso, spento, acceso...
inline std::vector<int> tratti(const std::string& id) {
    std::vector<int> r;
    for (std::size_t i = 0; i < id.size(); ++i) {
        const std::string s = lettera(id[i]);
        for (std::size_t k = 0; k < s.size(); ++k) {
            r.push_back(s[k] == '-' ? 3 : 1);
            r.push_back(k + 1 < s.size() ? 1 : 3);   // fra i segni 1, fra le lettere 3
        }
    }
    return r;
}

inline bool suona(const std::string& id, double t) {
    const auto v = tratti(id);
    if (v.empty()) return false;
    double totale = PAUSA_S;
    for (const int q : v) totale += q * PUNTO_S;
    double u = std::fmod(t, totale);
    for (std::size_t i = 0; i < v.size(); ++i) {
        const double d = v[i] * PUNTO_S;
        if (u < d) return i % 2 == 0;
        u -= d;
    }
    return false;
}

}  // namespace prizrak::morse
