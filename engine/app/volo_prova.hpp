#pragma once
// Volo di prova (nodo 2): il Prizrak gira in tondo attorno alla Wasserkuppe a 250 m sul suolo, inclinato nella virata
// coordinata, sul terreno vero di Fulda (data/terreno/fulda) o, se manca, su quello procedurale. In alto la vista dal
// muso a colori; in basso l'MFD destro con la torretta che guarda lo stesso terreno in ambra, il brandeggio e i valori.
// Niente modello di volo ancora (nodo 3): la traiettoria è una funzione del tempo, quindi deterministica.

#include <array>
#include <cstdint>
#include <memory>
#include <string>

#include "grafica/caratteri.hpp"
#include "grafica/palette.hpp"
#include "grafica/resa_terreno.hpp"
#include "nucleo/brandeggio.hpp"
#include "nucleo/terreno.hpp"
#include "nucleo/torretta.hpp"
#include "scena.hpp"

namespace prizrak {

struct StatoAereo {
    double x = 0.0, y = 0.0, z = 0.0;   // m, piano locale
    double prua = 0.0, rollio = 0.0;    // gradi
};

class VoloProva : public Scena {
public:
    VoloProva(const std::string& cartella_dati, RegolazioniBrandeggio r = {});

    void passo(const ComandiBanco& c, double dt) override;
    void disegna(Tela& t, double alfa, const Diagnostica& d) override;
    const Palette& palette() const override { return pal_; }
    std::uint64_t passi() const override { return passi_; }
    std::uint64_t impronta() const override;
    const Terreno& terreno() const { return terreno_; }

private:
    StatoAereo aereo_al(double t) const;
    void disegna_torretta(Tela& t, const StatoAereo& a, double az, double el);

    Palette pal_;
    Colormap luce_, nebbia_;
    Carattere a14_, b10_, b7_;
    Terreno terreno_;
    std::unique_ptr<ResaTerreno> resa_;
    Illuminazione il_;
    std::array<double, 256> luminanza_{};   // per l'immagine ambra della torretta
    double cx_ = 0.0, cy_ = 0.0;            // centro del circuito
    Brandeggio brandeggio_;
    Torretta torretta_, precedente_;
    std::uint64_t passi_ = 0;
    double ms_resa_ = 0.0;
};

}  // namespace prizrak
