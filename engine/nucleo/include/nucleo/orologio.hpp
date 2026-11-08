#pragma once
// Orologio a passo fisso: la simulazione avanza sempre di `passo` secondi, indipendentemente dal ritmo dei
// fotogrammi, ed e' quindi deterministica. Con la compressione del tempo si eseguono piu' passi per fotogramma,
// entro un limite che evita la "spirale della morte" quando la macchina non sta al passo.
// I passi si contano in microsecondi interi (16 667 per 1/60 s), ma la simulazione riceve il passo esatto: fino alla
// 0.72.6 riceveva 0,016667 s, e un volo in finestra non era quello delle prove e del pilota di prova (0.72.7).

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace prizrak {

class Orologio {
public:
    explicit Orologio(double passo = 1.0 / 60.0, int passi_massimi = 600)
        : passo_(passo), passo_us_(std::llround(passo * 1e6)), passi_massimi_(passi_massimi) {}

    // Accumula il tempo reale trascorso (s) moltiplicato per la compressione e restituisce quanti passi eseguire.
    // L'accumulo e' in microsecondi interi: in virgola mobile 0,25 - 0,2 + 0,05 non fa 0,1 e un passo si perde.
    int avanza(double dt_reale, double compressione = 1.0) {
        accumulato_us_ += std::llround(std::clamp(dt_reale, 0.0, 0.25) * compressione * 1e6);
        std::int64_t n = accumulato_us_ / passo_us_;
        if (n > passi_massimi_) {           // la macchina non tiene il passo: si perde tempo simulato
            n = passi_massimi_;
            accumulato_us_ = 0;
        } else {
            accumulato_us_ -= n * passo_us_;
        }
        passi_ += static_cast<std::uint64_t>(n);
        return static_cast<int>(n);
    }

    double passo() const { return passo_; }                                  // esatto, come l'ha avuto il costruttore
    double tempo() const { return static_cast<double>(passi_) * passo(); }   // tempo simulato, s
    std::uint64_t passi() const { return passi_; }
    double alfa() const { return static_cast<double>(accumulato_us_) / static_cast<double>(passo_us_); }

private:
    double passo_;
    std::int64_t passo_us_;
    int passi_massimi_;
    std::int64_t accumulato_us_ = 0;
    std::uint64_t passi_ = 0;
};

}  // namespace prizrak
