#pragma once
// Volo (nodo 3): il Prizrak col modello di volo a 6 gradi di libertà sul terreno di Fulda (o procedurale), comandato
// dal pilota con cloche, pedaliera e manetta, fly-by-wire e autopilota. In alto la vista dal muso con l'HUD; in basso
// l'MFD destro con la torretta stabilizzata sul terreno (lasciato il comando, resta sul punto che guardava), il
// brandeggio e i valori. Schianto col terreno; R per ripartire.

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "grafica/caratteri.hpp"
#include "grafica/palette.hpp"
#include "grafica/resa_terreno.hpp"
#include "difesa.hpp"
#include "nucleo/brandeggio.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "nucleo/torretta.hpp"
#include "nucleo/volo.hpp"
#include "scena.hpp"

namespace prizrak {

class VoloProva : public Scena {
public:
    VoloProva(const std::string& cartella_dati, RegolazioniBrandeggio r = {});

    void passo(const ComandiBanco& c, double dt) override;
    void disegna(Tela& t, double alfa, const Diagnostica& d) override;
    const Palette& palette() const override { return pal_; }
    std::uint64_t passi() const override { return passi_; }
    std::uint64_t impronta() const override;
    const Terreno& terreno() const { return terreno_; }
    const Aereo& aereo() const { return aereo_; }
    bool schiantato() const { return schianto_; }
    const Torretta& torretta() const { return torretta_; }
    const std::optional<std::array<double, 3>>& punto_stabilizzato() const { return punto_; }
    const DifesaAerea* difesa() const { return difesa_.get(); }
    bool torretta_fuori() const { return torretta_fuori_ && torretta_moto_ <= 0.0; }
    // Punto di partenza (e di ripartenza con R): latitudine, longitudine, metri sul terreno, prua
    void imposta_partenza(double lat, double lon, double sul_terreno, double prua);
    // La torretta stabilizzata su un punto del mondo (asservimento a un bersaglio noto)
    void punta_torretta_su(double x, double y, double z) { punto_ = std::array<double, 3>{x, y, z}; comandava_ = false; }
    // Dove la linea di mira vera della torretta incontra il terreno (per le prove)
    std::optional<std::array<double, 3>> punto_guardato() const;

private:
    struct Posa {
        double x, y, z, prua, becc, rollio;
    };
    void riparti();
    void stabilizza_torretta(bool comando);
    std::optional<std::array<double, 3>> punto_a_terra(const std::array<double, 3>& da, const std::array<double, 3>& dir) const;
    void disegna_torretta(Tela& t, const Posa& a, double az, double el);
    void disegna_hud(Tela& t, const Posa& a);
    void disegna_beryoza(Tela& t, int x, int y);
    void disegna_carta(Tela& t, const Posa& a);
    void crea_difesa();

    Palette pal_;
    Colormap luce_, nebbia_;
    Carattere a14_, b10_, b7_;
    Terreno terreno_;
    std::unique_ptr<ResaTerreno> resa_;
    Illuminazione il_;
    std::array<double, 256> luminanza_{};
    Aereo aereo_;
    Posa posa_{}, posa_prec_{};
    ComandiVolo volo_;                 // cloche, pedaliera e manetta dopo le rampe dei tasti
    double cloche_kx_ = 0.0, cloche_ky_ = 0.0, pedale_k_ = 0.0;   // contributo dei tasti
    bool schianto_ = false;
    Brandeggio brandeggio_;
    Torretta torretta_, precedente_;
    std::optional<std::array<double, 3>> punto_;   // punto del terreno su cui la torretta è stabilizzata
    bool comandava_ = false;                        // il brandeggio era comandato al passo prima
    std::uint64_t passi_ = 0;
    double ms_resa_ = 0.0;
    std::string dati_;
    std::unique_ptr<DifesaAerea> difesa_;
    std::string errore_difesa_;
    FirmaRadar firma_ = FirmaRadar::costante(1.0);
    bool firma_vera_ = false;
    bool torretta_fuori_ = false;
    double torretta_moto_ = 0.0;   // secondi che mancano alla fine dell'uscita o del rientro (4 s)
    bool carta_ = false;
    double partenza_[4] = {50.53, 9.55, 500.0, 100.0};   // lat, lon, metri sul terreno, prua
    std::vector<std::array<double, 2>> scia_;   // posizioni ogni secondo, per la carta
};

}  // namespace prizrak
