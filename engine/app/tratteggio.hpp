#pragma once
// Il tratteggio di una spezzata, tratto per tratto (1.6.1, docs/09 D95). Lo stato (`acceso`, `resto`) passa da un tratto al successivo, così il disegno
// continua oltre i vertici. Fino alla 1.6.0 il resto si confrontava con zero: quando le sottrazioni lasciavano un resto di 1e-16, sommarlo alla
// posizione non la cambiava, il ciclo non finiva più e il gioco si bloccava.

#include <algorithm>

namespace prizrak {

// Percorre `lungo` punti; per ogni pezzo pieno chiama tratto(da, fino), con 0 <= da < fino <= lungo
template <class F>
void avanza_tratteggio(double lungo, double pieno, double vuoto, bool& acceso, double& resto, F&& tratto) {
    constexpr double NIENTE = 1e-9;   // un resto così non accende nemmeno un punto
    for (double da = 0.0; da < lungo;) {
        const double fino = std::min(da + resto, lungo);
        if (acceso && fino > da) tratto(da, fino);
        const bool fermo = !(fino > da);
        resto -= fino - da;
        da = fino;
        if (resto <= NIENTE || fermo) {
            acceso = !acceso;
            resto = acceso ? pieno : vuoto;
        }
    }
}

}  // namespace prizrak
