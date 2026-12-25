#pragma once
// La geometria dei clic (nodo 110, 1.6.0; docs/14 §2.3): dove stanno, sulla tela, le cose che un clic, un trascinamento o la rotella possono
// toccare in volo. È un dato, non un disegno: zone delle viste, tasti degli MFD, comandi dei pannelli, manette, finestra a 2×, fasce a pieno
// schermo, carta F3, blocco appunti. Chi traduce un punto in un'azione (app/interprete_clic.hpp) legge solo questo.
//
// Ce ne sono due:
//   - quella dello schermo di adesso, che Cockpit ricava da data/cockpit/prizrak.toml e dalle sue tabelle, e il volo completa: serve dal vivo;
//   - quella congelata a 640 × 480 dei nastri fino alla 1.5.1 (app/geometria_nastro_640.hpp), con i valori scritti nel codice.
// Per questo la struttura non ha valori di serie: un numero dimenticato resta zero, e la prova che le confronta se ne accorge.

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "grafica/tela.hpp"

namespace prizrak {

// Il tipo di una parte del cockpit: chi si legge e chi si muove. Strumento, pulsante, leva (due posizioni; tre la leva SOCCORSO dalla 0.84.3: un clic gira fra
// tutte), rotante (più posizioni)
enum class TipoElementoPannello : std::uint8_t { strumento, pulsante, leva, rotante };

struct ElementoPannello {
    std::string_view zona, id;
    int x, y, w, h;   // relativi alla zona; w 0: tutta la zona
    TipoElementoPannello tipo = TipoElementoPannello::strumento;
    int posizioni = 0, iniziale = 0;
    int zona_w = 0;   // 1.8.0: la riga vale solo se la zona è larga così (la palpebra del frontale e quella di F7); 0: sempre
};

// Il comando sotto un punto; id vuoto se non ce n'è. La «manetta» ha nel valore la posizione, 0–1; un rotante ha −1 o +1: da quale parte del centro è il clic
struct ComandoPannello {
    std::string id;
    double valore = 0.0;
    TipoElementoPannello tipo = TipoElementoPannello::strumento;
    Rettangolo r{};
    int parte = 0;   // quale dei rettangoli di quel comando nella vista: un tasto della cloche sta sull'impugnatura e nella legenda
};

struct GeometriaClic {
    struct Zona {
        std::string id;
        Rettangolo r;
        int livello = 1;   // fin dove si ingrandisce: 1 solo nella sua vista, 2 anche a 2×, 3 anche a pieno schermo
    };
    struct Vista {
        std::string id;
        std::vector<Zona> zone;
        Rettangolo unita_hud{};                          // la faccia dell'unità dell'HUD coi suoi comandi (0.80.1); w 0: non si vede
        double sguardo_destra = 0.0, sguardo_giu = 0.0;   // dove guarda la vista, in gradi (Cockpit::sguardo): la linea del casco
    };
    std::vector<Vista> viste;
    const std::vector<ElementoPannello>* elementi = nullptr;        // i comandi dei pannelli
    const std::vector<ElementoPannello>* elementi_0830 = nullptr;   // com'erano fino alla 0.83.0; nullo dove non serve (lo schermo)

    // un MFD, relativo alla sua zona: le due fasce dei tasti con le etichette, le cinque colonne, lo schermo, e le griglie delle pagine
    struct Mfd {
        int su0, su1, giu0, giu1;   // righe: da compresa, a esclusa
        int x0, passo, largo;       // la prima colonna, da una all'altra, quanto è larga
        Rettangolo schermo;
        int griglia_w, griglia_h;   // la pagina
        int piano_w, piano_h;       // la carta della pagina PIAN dentro la pagina
        double raggio_piano;        // quanto si è larghi di manica per dire «su un punto», in punti della griglia
    } mfd{};

    // le manette (F8), relative alla zona «manette»
    struct TastoManetta {
        int x, dy, manetta;         // il centro; dy dalla sommità dell'impugnatura; quale delle due
        std::string_view id;
    };
    struct Manette {
        std::array<TastoManetta, 6> tasti;
        int tasto, pc_y, minimo_y, corsa, presa_y;   // il lato di un tasto; la sommità col postbruciatore e al minimo; la corsa; la riga che vale manetta 0
    } manette{};

    // il riquadro delle minacce, relativo alla zona «minacce»
    struct Spia {
        std::string_view id;
        int x;
    };
    struct Minacce {
        Rettangolo spo15, firma;
        std::array<Spia, 3> spie;   // RAD, LAS, AP sotto la firma: x dentro la firma
        int spie_y, spie_w, spie_h;
    } minacce{};

    int tela_w = 0, tela_h = 0;     // la tela: la finestra a 2× ne prende al più metà e ci resta dentro
    int colonna_fascia = 0;         // la colonna dei tasti larghi: la scrive solo la geometria congelata; a zero è un quinto della fascia (1.11.0)
    Rettangolo pieno_su{}, pieno_giu{}, pieno_pagina{};   // un MFD a pieno schermo: le due fasce dei tasti e la pagina
    Rettangolo pieno_altro{};       // e l'altro MFD accanto, intero, a due volte (1.11.0); w 0: non c'è, come nella geometria congelata
    Rettangolo segui{};             // il tasto SEGUI sul margine della carta F3
    double raggio_carta = 0.0;      // come raggio_piano, in pixel della carta F3
    struct Blocco {
        Rettangolo r;
        int testa, fogli, voci_y, voce_h, voci;   // l'altezza dei fogli in alto e quanti sono; dove comincia la lista, l'altezza e il numero delle voci
    } blocco{};

    // Dove sono le due manette in questo passo: i tasti sulle impugnature si muovono con loro
    struct PosizioneManette {
        bool postbruciatore[2] = {false, false};
        double manetta[2] = {0.0, 0.0};
    };

    const Vista* vista(std::string_view id) const;
    // Il rettangolo di una zona di una vista; {0,0,0,0} se manca. «unita_hud» compresa
    Rettangolo zona(std::string_view vista, std::string_view zona) const;
    // L'interno di un MFD, dello SPO-15 o della firma; {0,0,0,0} se nella vista non c'è
    Rettangolo interno(std::string_view vista, std::string_view zona) const;
    bool tasto_mfd(std::string_view vista, int x, int y, int& mfd, int& tasto) const;
    int tasto_in_mfd(int x, int y) const;   // il punto è relativo all'angolo dell'MFD; −1: nessun tasto
    int tasto_fascia(const Rettangolo& su, const Rettangolo& giu, int x, int y) const;
    // Il comando sotto il punto. Senza le manette i tasti sulle impugnature non ci sono. `tabella_0830`: coi comandi d'allora, se la geometria li ha
    ComandoPannello comando_sotto(std::string_view vista, int x, int y, const PosizioneManette* m, bool tabella_0830 = false) const;
    // Il rettangolo di quel comando in quella vista (ComandoPannello::parte); se quella parte non c'è, la prima; w 0 se il comando non c'è
    Rettangolo rettangolo_comando(std::string_view vista, std::string_view id, int parte, const PosizioneManette* m) const;
    int livello_massimo(std::string_view vista, std::string_view zona) const;
    std::string zona_ingrandibile(std::string_view vista, int x, int y) const;   // la zona ingrandibile sotto il punto; vuota se non ce n'è
    // La finestra a 2× di quella zona attorno al punto (u, v), frazioni della zona da 0 a 1: la parte raddoppiata e dove va. Falso se la zona non c'è
    bool finestra(std::string_view vista, std::string_view zona, double u, double v, Rettangolo& sorgente, Rettangolo& dove) const;

private:
    template <class F>
    void ogni_comando(std::string_view vista, const PosizioneManette* m, bool tabella_0830, F&& f) const;
};

}  // namespace prizrak
