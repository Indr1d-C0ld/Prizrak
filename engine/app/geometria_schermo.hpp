#pragma once
// La geometria dei clic dello schermo di adesso (nodo 110): quella del cockpit (data/cockpit/prizrak.toml e le tabelle dei comandi) con le parti che
// disegna il volo. I rettangoli stanno qui una volta sola, per chi disegna e per chi legge il clic.
// Quella congelata dei nastri fino alla 1.5.1 è un'altra cosa, e non segue questa: geometria_nastro_640.hpp

#include "grafica/cockpit.hpp"
#include "grafica/geometria_clic.hpp"

namespace prizrak {

// un MFD a pieno schermo: i tasti in due fasce sopra e sotto, la pagina in mezzo
inline constexpr Rettangolo PIENO_SU{0, 0, 640, 40}, PIENO_GIU{0, 440, 640, 40}, PIENO_PAGINA{0, 40, 640, 400};
// il blocco appunti in cabina
inline constexpr Rettangolo BLOCCO_APPUNTI{372, 8, 262, 206};

// il tasto SEGUI, sul margine della carta F3
inline Rettangolo rettangolo_segui(const Rettangolo& margine) { return {margine.x + 8, margine.y + 74, margine.w - 16, 13}; }

inline GeometriaClic geometria_schermo(const Cockpit& cockpit) {
    GeometriaClic g = cockpit.geometria();
    g.pieno_su = PIENO_SU, g.pieno_giu = PIENO_GIU, g.pieno_pagina = PIENO_PAGINA;
    g.segui = rettangolo_segui(cockpit.zona("carta", "carta_lato"));
    g.raggio_carta = 6.0;
    g.blocco = {BLOCCO_APPUNTI, 16, 4, 22, 18, 9};
    return g;
}

}  // namespace prizrak
