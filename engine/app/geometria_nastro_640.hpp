#pragma once
// La geometria dei clic dei nastri fino alla 1.5.1 (formati PRZRPLY3…9): la tela 640 × 480 com'era, congelata (nodo 110; docs/14 §2.2).
//
// Quei nastri tengono il punto del clic, non che cosa voleva dire. Per rivederli bisogna sapere che cosa c'era sotto quel punto, e lo dice questa
// tabella: valori scritti nel codice, che NON SEGUONO data/cockpit/prizrak.toml né Cockpit::elementi(). Finché la tela è quella di allora le due
// geometrie coincidono, e test/prove_azioni_110.cpp lo controlla; quando un pannello si sposterà, si toglierà quel confronto e non questi numeri.
//
// Fino alla 0.83.0 alcuni comandi stavano altrove: quella tabella è Cockpit::elementi_0830(), già congelata (regola pannelli_0831).

#include "grafica/geometria_clic.hpp"

namespace prizrak {

const GeometriaClic& geometria_nastro_640();

// I limiti di un clic sul nastro: la tela di allora, e un pixel fuori. Non sono LARGHEZZA_TELA e ALTEZZA_TELA, che cambieranno
inline constexpr int NASTRO_640_W = 640, NASTRO_640_H = 480;

}  // namespace prizrak
