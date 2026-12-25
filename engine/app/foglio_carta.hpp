#pragma once
// Il fondo delle carte su foglio, briefing e F3, dal terreno e dalla rete: ogni pixel riassume le celle che copre, sfumo, curve, cime, autostrade, ferrovie, fiumi.
// Costa decine di millisecondi: si fa una volta su un foglio più largo della vista, che poi scorre finché non esce dal margine. Dossier 20 §4.

#include <cstdint>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/palette.hpp"
#include "grafica/tela.hpp"
#include "vista_carta.hpp"

namespace prizrak {

class Terreno;
class Luoghi;

class FoglioCarta {
public:
    struct Tinte {
        std::uint8_t carta, ombra, ombra_forte, prato, prato_ombra, bosco, bosco_ombra, bosco_bordo, acqua, acqua_linea, citta, citta_scura, industria, industria_bordo, roccia,
            curva, curva_forte, nero;
    };
    struct Cima {
        double x, y;
        int quota;
    };
    // le tinte più vicine a quelle del foglio, in una palette che non le ha apposta
    static Tinte tinte_da(const Palette& p);
    // rifà il fondo se la vista è uscita dal margine o se è cambiato qualcosa; true se l'ha rifatto
    bool prepara(const VistaCarta& v, const Terreno& ter, const Luoghi& luoghi, const Tinte& t, bool rilievo, bool rete, double curve_m);
    void disegna(Tela& t, const VistaCarta& v) const;
    const std::vector<Cima>& cime() const { return cime_; }
    // 1.12.0 (D98): il retino degli abitati contato sulla griglia della tela, quando si disegna, e non sul foglio largo che le scorre sotto: spostando la
    // carta nessun punto cambia fase. Lo accendono le carte prima del volo; F3, editor, debriefing e replay restano com'erano
    void retino_della_tela(bool si) {
        if (si != retino_tela_) scala_ = -1.0;
        retino_tela_ = si;
    }

private:
    static constexpr int MARGINE = 48;   // in pixel, per lato
    std::vector<std::uint8_t> pix_;
    std::vector<Cima> cime_;
    bool retino_tela_ = false;
    std::vector<std::uint8_t> abitato_;   // dove va il retino, se è quello della tela
    std::uint8_t citta_scura_ = 0;
    double cx_ = 0, cy_ = 0, scala_ = -1, curve_ = 0;
    int w_ = 0, h_ = 0;
    bool rilievo_ = true, rete_ = true;
};

// Una scritta col bordo color carta, perché si stacchi dal fondo
void scrivi_con_alone(Tela& t, const Carattere& f, int x, int y, const std::string& testo, std::uint8_t colore, std::uint8_t alone);

}  // namespace prizrak
