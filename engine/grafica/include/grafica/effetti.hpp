#pragma once
// Effetti semplici nella rampa del fuoco della palette (tavola 9, blocco::FUOCO: bianco, giallo, arancio, rosso, poi
// quattro grigi di fumo): palle di fuoco che scorrono lungo la rampa fino al fumo, fumo che sale e si allarga piegato
// dal vento, scie dei missili, colonne di fumo dei relitti. Particelle nel mondo, disegnate da ResaTerreno come dischi
// a retino nello z-buffer del terreno. Deterministici: avanzano col passo della scena, estrazioni da un contatore.

#include <cstdint>
#include <vector>

namespace prizrak {

enum class TipoParticella : std::uint8_t { fuoco, fumo, scia, fiamma };

struct Particella {
    TipoParticella tipo = TipoParticella::fumo;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0;   // m, m/s
    double t = 0.0, durata = 1.0;                         // età e vita, s
    double r0 = 1.0, r1 = 5.0;                            // raggio all'inizio e alla fine, m
    double densita = 1.0;                                 // copertura del retino all'inizio, 0..1
};

class Effetti {
public:
    explicit Effetti(std::uint64_t seme = 1986) : seme_(seme) {}

    // Esplosione: palla di fuoco di raggio `raggio` (m) e fumo che resta; a terra anche polvere e terra
    void esplosione(double x, double y, double z, double raggio, bool a_terra);
    // Un sbuffo della scia di un missile (fumo bianco del propellente composito) e la fiamma dell'ugello
    void scia(double x, double y, double z);
    void fiamma(double x, double y, double z);
    // Un sbuffo di una colonna di fumo nero (relitto in fiamme): da chiamare a intervalli regolari
    void colonna(double x, double y, double z);

    void passo(double dt);
    void svuota() {
        p_.clear();
        n_ = 0;
    }
    const std::vector<Particella>& particelle() const { return p_; }

    double vento_x = 3.0, vento_y = 1.5;   // m/s: piega il fumo (dossier 07)

private:
    double caso();   // 0..1, deterministico
    std::vector<Particella> p_;
    std::uint64_t seme_, n_ = 0;
};

}  // namespace prizrak
