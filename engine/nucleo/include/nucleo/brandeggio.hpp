#pragma once
// Brandeggio della torretta senza il comando a pollice (docs/02_concept_torretta_ottica.md §4.5): ogni sorgente
// (asse analogico, tastierino e cappello, mouse a sfera, mouse a leva) diventa lo stesso comando di velocità in
// «campi al secondo», più i passi dei tocchi brevi e del mouse a sfera in campi. Il replay registra il comando
// quantizzato, non i dispositivi.

namespace prizrak {

struct RegolazioniBrandeggio {
    double fondo_scala = 1.0;        // campi/s a pieno comando
    double lento = 0.25;             // tasto lento tenuto
    double zona_morta = 0.06;        // asse analogico, radiale
    double esponente = 2.0;          // curva dell'asse: velocità ∝ deflessione^esponente
    double passo_campi = 1.0 / 16;   // tocco breve del tastierino o del cappello
    double tocco_s = 0.2;            // oltre questo tempo il tasto tenuto diventa velocità
    double rampa_inizio = 0.15;      // campi/s, tasto tenuto
    double rampa_fine = 1.0;
    double rampa_s = 1.2;
    double conteggi_per_campo = 400.0;   // mouse a sfera
    bool inverti_mouse = false;
    double pixel_fondo_scala = 80.0;     // mouse a leva
    bool operator==(const RegolazioniBrandeggio&) const = default;
};

// Ingressi di un passo di simulazione: x verso destra, y verso l'alto (la piattaforma converte i segni).
struct IngressoBrandeggio {
    double asse_x = 0.0, asse_y = 0.0;     // -1..1
    int dir_x = 0, dir_y = 0;              // tastierino e cappello: -1, 0, +1
    double mouse_x = 0.0, mouse_y = 0.0;   // conteggi del mouse a sfera in questo passo
    bool leva = false;                     // mouse a leva attivo
    double leva_x = 0.0, leva_y = 0.0;     // scarto in pixel dal punto di pressione
    bool lento = false;
    bool operator==(const IngressoBrandeggio&) const = default;
};

struct ComandoBrandeggio {
    double vel_x = 0.0, vel_y = 0.0;     // campi/s
    double passo_x = 0.0, passo_y = 0.0; // campi, da applicare una volta
    bool operator==(const ComandoBrandeggio&) const = default;
};

class Brandeggio {
public:
    explicit Brandeggio(RegolazioniBrandeggio r = {}) : r_(r) {}

    ComandoBrandeggio aggiorna(const IngressoBrandeggio& in, double dt);
    const RegolazioniBrandeggio& regolazioni() const { return r_; }

    // Il comando come lo registra il replay: velocità a 1/4096 di campo/s, passi a 1/65536 di campo
    static ComandoBrandeggio quantizza(const ComandoBrandeggio& c);

private:
    // deflessione 0..1 dopo la zona morta, con la curva
    double curva(double deflessione) const;

    RegolazioniBrandeggio r_;
    int dir_x_prec_ = 0, dir_y_prec_ = 0;
    double tenuto_s_ = 0.0;
};

}  // namespace prizrak
