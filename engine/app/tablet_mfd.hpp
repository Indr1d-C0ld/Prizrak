#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <string>
#include "scena.hpp"

namespace prizrak {
class VoloProva;

// Un solo peer locale, ereditato dal launcher. Nessun socket di rete sul thread del gioco.
class TabletMfd {
public:
    TabletMfd();
    explicit TabletMfd(int fd) : fd_(fd) {}
    void ingressi(Scena&, ComandiBanco&);
    void disegna(Scena&, Tela&, double alfa, const Diagnostica&);
    static constexpr int LATO = 160 * 168, INIZIO = 16 + 768, BYTE = INIZIO + 2 * LATO;

private:
    friend class VoloProva;
    using Ora = std::chrono::steady_clock;
    int fd_ = -1;
    bool connesso_ = false, pronta_ = false;
    std::array<std::uint8_t, BYTE> dati_{};
    std::uint32_t numero_ = 0, revisione_ = 0, ricevuto_ = 0, confermato_ = 0;
    std::string firma_;
    Ora::time_point prossimo_{};
    std::array<Ora::time_point, 12> inviati_{};
    void copia(const Tela&, Rettangolo, int lato);
    void aggiorna(VoloProva*);
};
}  // namespace prizrak
