#pragma once
// I voli vivi (nodo 52; progetto docs/06_progetto_mondo_vivo.md §3.2): vicino al Prizrak un volo smette di essere una funzione del tempo. «Attivo»: una cinematica con virate vere, che insegue il
// suo piano. «Pieno»: i 6 gradi di libertà dell'Aereo col suo SAU, sotto gli 8 km. Quel che si è visto non si contraddice: si entra e si esce dalla posizione in cui si è. E può reagire: chi ti vede,
// scansa. Deterministico: niente caso qui dentro.

#include <cstdint>
#include <map>
#include <memory>

#include "nucleo/volo.hpp"
#include "traffico_aereo.hpp"

namespace prizrak {

class VoliVivi {
public:
    enum class Livello : std::uint8_t { attivo, pieno };
    // base: il modello di volo da cui si parte; si scala per massa e apertura di ogni tipo. Le leggi di comando sono quelle di un aereo di linea
    VoliVivi(const CalendarioAereo& calendario, DatiAereo base, LeggiVolo leggi);

    void passo(double t, double dt, double px, double py, double pz);   // t: secondi del giorno del calendario
    bool posa(int volo, PosaVolo& fuori) const;                          // se è vivo; se no resta sul piano
    bool livello(int volo, Livello& fuori) const;
    void evita(int volo, double verso, double da, double fino_a);        // verso: +1 a destra, −1 a sinistra
    int attivi() const;
    int pieni() const;

    static DatiAereo dati_per(const DatiAereo& base, const TipoAereo& tipo);   // un aereo di linea, a grandi linee: STIME, si vola solo vicino e dritto
    static constexpr double ATTIVO_M = 40000.0, ATTIVO_ESCE_M = 50000.0, PIENO_M = 8000.0, PIENO_ESCE_M = 12000.0, TORNA_M = 500.0;
    static constexpr int PIENI_MAX = 4;

private:
    struct Vivo {
        Livello livello = Livello::attivo;
        double x = 0, y = 0, z = 0, prua = 0, rollio = 0, beccheggio = 0, v = 0, vz = 0;
        double evita_da = -1.0, evita_fino = -1.0, evita_verso = 0.0, manetta = 0.7;
        std::unique_ptr<Aereo> aereo;
    };
    void passo_attivo(Vivo& q, const VoloCalendario& v, double t, double dt) const;
    void passo_pieno(Vivo& q, const VoloCalendario& v, double t, double dt) const;
    const CalendarioAereo* calendario_;
    DatiAereo base_;
    LeggiVolo leggi_;
    std::map<int, Vivo> vivi_;
    int passi_ = 0;
};

}  // namespace prizrak
