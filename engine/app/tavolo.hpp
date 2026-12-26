#pragma once
// Il tavolo: fogli, matita e macchina da scrivere del briefing e del debriefing, sulla palette della carta.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <vector>

#include "disposizioni.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/tela.hpp"

namespace prizrak {

namespace tinta {
inline constexpr int FOGLIO = 80, LEGNO = 96, FOTO = 112;                              // 16 gradini
inline constexpr int MATITA_ROSSA = 128, MATITA_BLU = 132, GRAFITE = 136, PENNA = 140;   // 4, dal più scuro
inline constexpr int T_BOSCO = 144, T_BOSCO_BORDO = 145, T_ACQUA = 146, T_ACQUA_LINEA = 147, T_CURVE = 148,
                     T_CURVE_FORTI = 149, T_CITTA = 150, T_STRADA = 151;
inline constexpr int T_PRATO = 157, T_PRATO_OMBRA = 158, T_BOSCO_SCURO = 159, T_CITTA_SCURA = 160, T_INDUSTRIA = 161, T_ROCCIA = 162, T_ANNOTA = 163;
inline constexpr int S_NERO = 152, S_GRIGIO = 153, S_FINTA = 154, S_ROSSO = 155, S_BLU = 156;
}  // namespace tinta

inline constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

// rumore deterministico 0..1 da due interi e un seme
inline double rumore(std::uint64_t a, std::uint64_t b, std::uint64_t seme) {
    std::uint64_t z = seme ^ (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}


inline void ombra_e_foglio(Tela& t, int x, int y, int w, int h, std::uint8_t carta) {
    t.rettangolo_pieno(x + 4, y + 4, w, h, tinta::LEGNO + 2);
    t.rettangolo_pieno(x, y, w, h, carta);
}
inline void ombra_e_foglio(Tela& t, const Rettangolo& r, std::uint8_t carta) { ombra_e_foglio(t, r.x, r.y, r.w, r.h, carta); }

// Una riga a matita: tratto doppio, con buchi dove la grana del foglio non prende. Si conta da ORIGINE_FOGLI: su un mezzo punto esatto
// l'arrotondamento cade dalla stessa parte dovunque stia il foglio sulla tela (1.8.0)
inline void matita_sul_foglio(Tela& t, double xa, double ya, double xb, double yb, std::uint8_t c, std::uint64_t seme, double densita = 0.85) {
    const double l = std::hypot(xb - xa, yb - ya);
    const int n = std::max(1, static_cast<int>(l));
    for (int i = 0; i <= n; ++i) {
        const double f = static_cast<double>(i) / n;
        const int x = static_cast<int>(std::lround(xa + (xb - xa) * f)), y = static_cast<int>(std::lround(ya + (yb - ya) * f));
        if (rumore(static_cast<std::uint64_t>(x), static_cast<std::uint64_t>(y), seme) < densita) t.pixel(ORIGINE_FOGLI_X + x, ORIGINE_FOGLI_Y + y, c);
    }
}
// la stessa, in coordinate della tela
inline void matita(Tela& t, double xa, double ya, double xb, double yb, std::uint8_t c, std::uint64_t seme, double densita = 0.85) {
    matita_sul_foglio(t, xa - ORIGINE_FOGLI_X, ya - ORIGINE_FOGLI_Y, xb - ORIGINE_FOGLI_X, yb - ORIGINE_FOGLI_Y, c, seme, densita);
}

inline void cerchio(Tela& t, int cx, int cy, int r, std::uint8_t c, int tratto = 0) {
    const int n = std::max(16, r * 6);
    for (int k = 0; k < n; ++k) {
        if (tratto && (k / tratto) % 2) continue;
        const double a = 2.0 * std::numbers::pi * k / n;
        t.pixel(cx + static_cast<int>(std::lround(r * std::cos(a))), cy + static_cast<int>(std::lround(r * std::sin(a))), c);
    }
}


// il nome di un regime del meteo sui fogli: l'editor, il volo libero
inline const char* nome_regime(const std::string& r) {
    if (r.empty()) return "QUELLO DEL TEATRO";
    if (r == "tavola5") return "SERENO, ARIA FERMA";
    if (r == "sereno") return "ALTA PRESSIONE";
    if (r == "strato") return "STRATO BASSO";
    if (r == "prefrontale") return "PREFRONTALE";
    if (r == "settore_caldo") return "SETTORE CALDO";
    if (r == "fronte_freddo") return "FRONTE FREDDO, TEMPORALI";
    if (r == "postfrontale") return "POSTFRONTALE, CUMULI";
    return "ALTRO";
}

// righe a capo entro `colonne` caratteri; le continuazioni rientrano di `rientro` spazi
inline std::vector<std::string> a_capo(const std::string& testo, std::size_t colonne, std::size_t rientro) {
    std::vector<std::string> out;
    std::string riga;
    std::size_t lun = 0;
    std::size_t p = 0;
    while (p <= testo.size()) {
        const std::size_t q = std::min(testo.find(' ', p), testo.size());
        const std::string parola = testo.substr(p, q - p);
        const std::size_t lp = decodifica_utf8(parola).size();
        if (lun > 0 && lun + 1 + lp > colonne) {
            out.push_back(riga);
            riga = std::string(rientro, ' ');
            lun = rientro;
        }
        if (lun > rientro || (lun > 0 && out.empty())) {
            riga += ' ';
            ++lun;
        }
        riga += parola;
        lun += lp;
        p = q + 1;
    }
    if (!riga.empty()) out.push_back(riga);
    return out;
}

}  // namespace prizrak
