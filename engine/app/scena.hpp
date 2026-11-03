#pragma once
// Una scena del banco di prova: avanza a passo fisso e si disegna con lo stato interpolato.

#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/brandeggio.hpp"

namespace prizrak {

class Tela;
class Palette;

struct ComandiBanco {
    IngressoBrandeggio brandeggio;
    bool campo_stretto = false, campo_largo = false, campo_ciclo = false, asservire = false;
};

// Righe di diagnostica che la piattaforma fornisce (dispositivi, sorgente attiva)
struct Diagnostica {
    std::vector<std::string> righe;
    double fps = 0.0;
};

class Scena {
public:
    virtual ~Scena() = default;
    virtual void passo(const ComandiBanco& c, double dt) = 0;
    // alfa: frazione del passo successivo già trascorsa (interpolazione)
    virtual void disegna(Tela& t, double alfa, const Diagnostica& d) = 0;
    virtual const Palette& palette() const = 0;
    virtual std::uint64_t impronta() const = 0;
    virtual std::uint64_t passi() const = 0;
};

}  // namespace prizrak
