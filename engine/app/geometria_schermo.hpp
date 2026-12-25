#pragma once
// La geometria dei clic dello schermo di adesso (nodo 110): quella del cockpit (data/cockpit/prizrak.toml e le tabelle dei comandi) con le parti che
// disegna il volo (disposizioni.hpp). I rettangoli stanno una volta sola, per chi disegna e per chi legge il clic.
// Quella congelata dei nastri fino alla 1.5.1 è un'altra cosa, e non segue questa: geometria_nastro_640.hpp

#include "disposizioni.hpp"
#include "grafica/cockpit.hpp"
#include "grafica/geometria_clic.hpp"

namespace prizrak {

// il tasto SEGUI, sul margine della carta F3
inline Rettangolo rettangolo_segui(const Rettangolo& margine) { return {margine.x + 8, margine.y + 80, margine.w - 16, 17}; }

inline GeometriaClic geometria_schermo(const Cockpit& cockpit) {
    GeometriaClic g = cockpit.geometria();
    g.pieno_su = PIENO_SU, g.pieno_giu = PIENO_GIU, g.pieno_pagina = PIENO_PAGINA, g.pieno_altro = PIENO_ALTRO;
    g.segui = rettangolo_segui(cockpit.zona("carta", "carta_lato"));
    g.raggio_carta = 6.0;
    g.blocco = {BLOCCO_APPUNTI, 16, 4, 22, 18, 9};
    return g;
}

}  // namespace prizrak
