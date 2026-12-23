#pragma once
// Quanto può essere grande la finestra su uno schermo, e quando conviene proporre SFUMATA (docs/14 §5). Solo conti, niente SDL: si provano su ogni schermo.

#include "grafica/tela.hpp"

namespace prizrak {

inline constexpr int SCALA_MASSIMA = 6;   // la scala più grande che si può scegliere

struct MisuraSchermo {
    int w = 0, h = 0;               // lo schermo intero, in pixel veri
    int utile_w = 0, utile_h = 0;   // l'area utile, senza barre e pannelli, nelle unità della finestra
    int bordo_w = 0, bordo_h = 0;   // quanto aggiungono i bordi e il titolo della finestra
};

// Quante volte la tela sta in w × h, a multipli interi. Almeno 1: uno schermo più piccolo della tela la vede tagliata, come prima
int scala_intera(int w, int h);
// Che parte dell'area w × h copre la tela alla scala intera, da 0 a 1
double uso_area(int w, int h);
// La finestra più grande che entra nell'area utile coi suoi bordi: da 1 a SCALA_MASSIMA
int scala_che_entra(const MisuraSchermo& s);
// La scala vera della finestra. `scelta` è l'opzione: 0 = la più grande che entra; una scelta che non entra si riduce, ma nelle opzioni resta
int scala_finestra(int scelta, const MisuraSchermo& s);
// Dove i pixel interi coprono meno del 60 % di uno schermo largo almeno 2560 si propone SFUMATA, una volta sola (deciso il 22/12/2026)
inline constexpr int SFUMATA_DA_W = 2560;
inline constexpr double SFUMATA_SOTTO = 0.60;
bool conviene_sfumata(int w, int h);

}  // namespace prizrak
