#pragma once
// Numeri per lo schermo all'italiana: virgola decimale, segno meno tipografico, niente «−0,00».

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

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

// Quante lettere ha una scritta: i caratteri, non i byte (UTF-8)
inline std::size_t conta_lettere(const std::string& s) {
    std::size_t n = 0;
    for (const char c : s) n += (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    return n;
}

// Una scritta lunga su più righe (0.77.1: la riga d'avviso dell'HUD ne tiene 40 e tagliava ai lati il resto). Si va a capo fra due parole; un «·»
// rimasto in fondo o in testa a una riga si toglie; una parola più lunga della riga si spezza. Oltre `max_righe` l'ultima finisce con «…»:
// il testo intero resta nel registro
inline std::vector<std::string> righe_avviso(const std::string& testo, std::size_t max_lettere, std::size_t max_righe) {
    std::vector<std::string> parole;
    for (std::size_t i = 0; i < testo.size();) {
        while (i < testo.size() && testo[i] == ' ') ++i;
        std::size_t j = i;
        while (j < testo.size() && testo[j] != ' ') ++j;
        if (j > i) parole.push_back(testo.substr(i, j - i));
        i = j;
    }
    // i primi n caratteri di una scritta, senza spezzare un carattere di più byte
    const auto prime = [](const std::string& s, std::size_t n) {
        std::size_t i = 0;
        for (std::size_t visti = 0; i < s.size(); ++i)
            if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80 && visti++ == n) break;
        return i;
    };
    std::vector<std::string> righe;
    std::string riga;
    bool tagliato = false;
    const auto chiudi = [&] {
        if (riga.size() >= 3 && riga.compare(riga.size() - 3, 3, " ·") == 0) riga.erase(riga.size() - 3);
        if (!riga.empty()) righe.push_back(riga);
        riga.clear();
    };
    for (std::size_t k = 0; k < parole.size(); ++k) {
        std::string p = parole[k];
        if (riga.empty() && p == "·" && !righe.empty()) continue;
        if (!riga.empty() && conta_lettere(riga) + 1 + conta_lettere(p) > max_lettere) chiudi();
        while (conta_lettere(p) > max_lettere) {   // una parola sola più lunga della riga
            const std::size_t b = prime(p, max_lettere);
            righe.push_back(p.substr(0, b));
            p.erase(0, b);
        }
        if (riga.empty() && p == "·" && !righe.empty()) continue;
        riga += (riga.empty() ? "" : " ") + p;
    }
    chiudi();
    if (max_righe > 0 && righe.size() > max_righe) righe.resize(max_righe), tagliato = true;
    if (tagliato && max_lettere > 0) {
        std::string& u = righe.back();
        if (conta_lettere(u) >= max_lettere) u.erase(prime(u, max_lettere - 1));
        u += "…";
    }
    return righe;
}

}  // namespace prizrak
