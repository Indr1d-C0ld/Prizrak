#pragma once
// La mascherina da stampare (nodo 46): la tastiera coi comandi che ha adesso, in PDF e SVG, senza nient'altro che il file dei comandi.
// Foglio 1: tutta la tastiera in scala. Foglio 2: i tasti funzione e il tastierino a grandezza vera, da ritagliare. Foglio 3: i joystick, pulsante per pulsante.
// I tasti sono per posizione fisica, come in Comandi; le scritte sono quelle di una tastiera italiana o americana.

#include <string>
#include <vector>

#include "comandi_dati.hpp"

namespace prizrak {

struct Mascherina {
    struct Rett {
        double x, y, w, h;   // mm
        int fondo;           // −1 nessuno; altrimenti indice nella tavolozza dei gruppi
        bool tratteggio = false;
    };
    struct Testo {
        double x, y, pt;
        std::string s;
        int allinea = 0;     // −1 sinistra, 0 centro, 1 destra
        bool grassetto = false;
    };
    struct Foglio {
        std::vector<Rett> rett;
        std::vector<Testo> testi;
    };
    std::vector<Foglio> fogli;

    static Mascherina crea(const Comandi& c, bool italiana, const std::string& titolo);
    std::string svg(std::size_t foglio) const;
    std::string pdf() const;
    // Scrive mascherina_tastiera.pdf e .svg nella cartella; lancia se non può
    void scrivi(const std::string& cartella) const;
};

}  // namespace prizrak
