#pragma once
// Banco di prova del motore (primo nodo): la torretta «Sova» guarda un terreno procedurale da 1500 m, con l'immagine
// TV ambra dell'MFD destro ingrandita, l'indicatore del brandeggio e la diagnostica degli ingressi. Serve a provare
// passo fisso, interpolazione, palette, caratteri e il brandeggio da tutte le sorgenti (concept 02 §4.5).
// Non conosce SDL: si disegna anche senza finestra (istantanee e prove).

#include <cstdint>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/palette.hpp"
#include "nucleo/brandeggio.hpp"
#include "nucleo/torretta.hpp"
#include "disposizioni.hpp"
#include "scena.hpp"

namespace prizrak {

class Tela;

class BancoProva : public Scena {
public:
    // lancia std::runtime_error se mancano i dati
    explicit BancoProva(const std::string& cartella_dati, RegolazioniBrandeggio r = {});

    void passo(const ComandiBanco& c, double dt) override;
    void disegna(Tela& t, double alfa, const Diagnostica& d) override;

    const Palette& palette() const override { return pal_; }
    const Torretta& torretta() const { return torretta_; }
    std::uint64_t passi() const override { return passi_; }
    std::uint64_t impronta() const override { return torretta_.impronta() ^ passi_; }
    Rettangolo area_sfera() const override { return foglio_banco::SFERA; }   // l'immagine della torretta

private:
    void disegna_sensore(Tela& t, double az, double el) const;
    void disegna_brandeggio(Tela& t, double az, double el) const;

    Palette pal_;
    Carattere a14_, b10_, b7_, fosforo_;
    Brandeggio brandeggio_;
    Torretta torretta_, precedente_;
    ComandoBrandeggio ultimo_{};
    std::uint64_t passi_ = 0;
};

}  // namespace prizrak
