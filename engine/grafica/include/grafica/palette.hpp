#pragma once
// Palette a 256 voci e colormap di luce e nebbia della guida di stile (dossier 10 §7.1, disposizione «12»).
// I file vengono da tools/stile/esporta_motore.py: .pal 768 byte RGB; .cmap livelli × 256 byte.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace prizrak {

// Blocchi della palette (tools/stile/palette.py)
namespace blocco {
inline constexpr int SISTEMA = 0;       // 0-15, colori EGA
inline constexpr int SUKHOI = 16, TURCHESE = 24, NERI = 32, BACHELITE = 40, ROSSI = 44;
inline constexpr int HUD = 48, AMBRA = 56;   // fosforo verde e ambra, 8 gradini ciascuno
inline constexpr int SPIE = 64;         // 4 colori × (spento, medio, acceso, alone)
inline constexpr int SCENA = 80;        // disposizione «12»: 6 rampe del terreno da 12, cemento da 8, 6 vernici da 8
inline constexpr int FUOCO = 208;
inline constexpr int CIELO = 224;       // dallo zenit all'orizzonte
inline constexpr int CARTA = 240;
inline constexpr int RISERVATI = 248;
// Disposizione «12»: rampe del terreno (bosco, prato, roccia, sabbia, neve, acqua) da 12 gradini
inline constexpr int TERRENO_GRADINI = 12;
inline constexpr int BOSCO = 80, PRATO = 92, ROCCIA = 104, SABBIA = 116, NEVE = 128, ACQUA = 140, CEMENTO = 152;
}  // namespace blocco

class Palette {
public:
    static Palette carica(const std::string& percorso);   // lancia std::runtime_error se il file non va bene
    // fra due palette: 0 è a, 1 è b. Il DAC d'epoca: il cielo passa dal crepuscolo alla notte senza scatti
    static Palette mescola(const Palette& a, const Palette& b, double f) {
        Palette p;
        for (std::size_t i = 0; i < p.dati_.size(); ++i) p.dati_[i] = static_cast<std::uint8_t>(a.dati_[i] + (b.dati_[i] - a.dati_[i]) * f + 0.5);
        return p;
    }
    void imposta(int i, std::uint8_t r, std::uint8_t g, std::uint8_t b) { dati_[3 * i] = r, dati_[3 * i + 1] = g, dati_[3 * i + 2] = b; }

    std::array<std::uint8_t, 3> rgb(int i) const { return {dati_[3 * i], dati_[3 * i + 1], dati_[3 * i + 2]}; }
    bool operator==(const Palette&) const = default;
    std::uint32_t argb(int i) const {
        return 0xff000000u | (std::uint32_t{dati_[3 * i]} << 16) | (std::uint32_t{dati_[3 * i + 1]} << 8) |
               dati_[3 * i + 2];
    }

private:
    std::array<std::uint8_t, 768> dati_{};
};

// cm(livello, indice): luce a 32 livelli (24 = normale) o nebbia a 16
class Colormap {
public:
    static Colormap carica(const std::string& percorso, int livelli);
    std::uint8_t operator()(int livello, std::uint8_t indice) const {
        return dati_[static_cast<std::size_t>(livello) * 256 + indice];
    }
    int livelli() const { return livelli_; }

private:
    int livelli_ = 0;
    std::vector<std::uint8_t> dati_;
};

inline constexpr int LIVELLI_LUCE = 32, LUCE_NORMALE = 24, LIVELLI_NEBBIA = 16;

}  // namespace prizrak
