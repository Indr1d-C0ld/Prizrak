#pragma once
// I voli vivi (nodo 52; progetto docs/06_progetto_mondo_vivo.md §3.2): vicino al Prizrak un volo smette di essere una funzione del tempo. «Attivo»: una cinematica con virate vere, che insegue il
// suo piano. «Pieno»: i 6 gradi di libertà dell'Aereo col suo SAU, sotto gli 8 km. Quel che si è visto non si contraddice: si entra e si esce dalla posizione in cui si è. E può reagire: chi ti vede,
// scansa. Deterministico: niente caso qui dentro.

#include <array>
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
    // 0.90.1 (regola rifornimento_0901; docs/11 §4.2–§4.3): la cisterna del rifornimento vicino al Prizrak tiene la velocità rispetto all'aria
    // col vento, e la turbolenza la sposta poco (col seme suo). Spento: come la 0.90.0. vento: est e nord, m/s, alla quota della cisterna
    void cisterna_0901(bool si, std::uint64_t seme, double w20);
    bool cisterna_accesa() const { return cisterna_0901_; }
    void vento_cisterna(double est, double nord) { vento_c_[0] = est, vento_c_[1] = nord; }
    // la velocità della cisterna viva: rispetto al suolo e rispetto all'aria (m/s, est, nord, su); falso se non è viva
    bool velocita(int volo, std::array<double, 3>& suolo, std::array<double, 3>& aria) const;
    bool tempo_piano(int volo, double& tau) const;   // la cisterna 0.90.1: il tempo del piano dove sta; falso se non è viva o non lo segue

    static DatiAereo dati_per(const DatiAereo& base, const TipoAereo& tipo);   // un aereo di linea, a grandi linee: STIME, si vola solo vicino e dritto
    static constexpr double ATTIVO_M = 40000.0, ATTIVO_ESCE_M = 50000.0, PIENO_M = 8000.0, PIENO_ESCE_M = 12000.0, TORNA_M = 500.0;
    static constexpr int PIENI_MAX = 4;

private:
    struct Vivo {
        Livello livello = Livello::attivo;
        double x = 0, y = 0, z = 0, prua = 0, rollio = 0, beccheggio = 0, v = 0, vz = 0;
        double evita_da = -1.0, evita_fino = -1.0, evita_verso = 0.0, manetta = 0.7;
        double tau = -1.0;   // 0.90.1: la cisterna, il tempo del suo piano nel punto dove sta (segue la strada del piano, non l'orologio)
        std::unique_ptr<Aereo> aereo;
    };
    void passo_attivo(Vivo& q, const VoloCalendario& v, double t, double dt, double px, double py);
    void passo_pieno(Vivo& q, const VoloCalendario& v, double t, double dt) const;
    const CalendarioAereo* calendario_;
    DatiAereo base_;
    LeggiVolo leggi_;
    std::map<int, Vivo> vivi_;
    int passi_ = 0;
    bool cisterna_0901_ = false;
    double vento_c_[2]{};
    Turbolenza tu_c_;
};

}  // namespace prizrak
