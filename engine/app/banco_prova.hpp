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

namespace prizrak {

class Tela;

struct ComandiBanco {
    IngressoBrandeggio brandeggio;
    bool campo_stretto = false, campo_largo = false, campo_ciclo = false, asservire = false;
};

// Righe di diagnostica che la piattaforma fornisce (dispositivi, sorgente attiva)
struct Diagnostica {
    std::vector<std::string> righe;
    double fps = 0.0;
};

class BancoProva {
public:
    explicit BancoProva(const std::string& cartella_dati);   // lancia std::runtime_error se mancano i dati

    void passo(const ComandiBanco& c, double dt);
    // alfa: frazione del passo successivo già trascorsa (interpolazione)
    void disegna(Tela& t, double alfa, const Diagnostica& d) const;

    const Palette& palette() const { return pal_; }
    const Torretta& torretta() const { return torretta_; }
    std::uint64_t passi() const { return passi_; }
    std::uint64_t impronta() const { return torretta_.impronta() ^ passi_; }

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
