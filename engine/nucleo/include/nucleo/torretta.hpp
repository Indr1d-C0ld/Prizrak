#pragma once
// La meccanica della torretta «Sova» (docs/02_concept_torretta_ottica.md §2, §4.5): brandeggio entro i limiti,
// velocità e accelerazione massime, tre campi del canale TV. La linea di mira comandata («obiettivo») integra il
// comando di brandeggio; quella vera la insegue con la massa dei servomotori e frena per fermarsi senza superarla.
// Per ora senza aereo: angoli rispetto alla fusoliera (la stabilizzazione sul terreno arriva col volo).

#include <cstdint>

#include "nucleo/brandeggio.hpp"

namespace prizrak {

struct LimitiTorretta {
    double el_min = -160.0, el_max = 0.0;   // gradi: 0 avanti, -90 sotto, -160 indietro
    double el_riposo = -20.0;               // appena uscita, e con SERV: avanti e in basso (scelta di gioco); le baie aperte la coprono
    double az_min = -35.0, az_max = 35.0;   // i limiti reali della Kaira (dossier 02)
    double vel_max = 15.0;                  // gradi/s
    double acc_max = 60.0;                  // gradi/s² (STIMA)
    double tau = 0.08;                      // s, prontezza dell'inseguimento
};

inline constexpr int CAMPI_TV = 3;
inline constexpr double CAMPO_TV_DEG[CAMPI_TV] = {16.0, 4.7, 1.0};   // larghezza: largo, medio, stretto

class Torretta {
public:
    explicit Torretta(LimitiTorretta l = {}) : l_(l) {}

    void aggiorna(const ComandoBrandeggio& c, double dt);
    void campo_stretto() { if (campo_ < CAMPI_TV - 1) ++campo_; }
    void campo_largo() { if (campo_ > 0) --campo_; }
    void campo_ciclo() { campo_ = (campo_ + 1) % CAMPI_TV; }   // `Z`: largo, medio, stretto, largo…
    void punta(double az, double el);   // asservimento: nuovo obiettivo
    // Stabilizzata su un punto: nuovo obiettivo a ogni passo, e la sua velocità (dal passo prima) entra nel servo come
    // anticipo, come fanno i giroscopi della piattaforma: la linea di mira vera non resta indietro
    void stabilizza(double az, double el, double dt);

    double az() const { return az_; }
    double el() const { return el_; }
    double az_obiettivo() const { return az_ob_; }
    double el_obiettivo() const { return el_ob_; }
    double vel_az() const { return vaz_; }
    double vel_el() const { return vel_; }
    int campo() const { return campo_; }
    double campo_deg() const { return CAMPO_TV_DEG[campo_]; }
    bool al_limite() const { return al_limite_; }
    const LimitiTorretta& limiti() const { return l_; }

    std::uint64_t impronta() const;   // per le prove di determinismo

private:
    LimitiTorretta l_;
    double az_ = 0.0, el_ = -30.0, az_ob_ = 0.0, el_ob_ = -30.0;
    double vaz_ = 0.0, vel_ = 0.0;
    double anticipo_az_ = 0.0, anticipo_el_ = 0.0;   // gradi/s, per il prossimo aggiorna
    int campo_ = 0;
    bool al_limite_ = false;
};

}  // namespace prizrak
