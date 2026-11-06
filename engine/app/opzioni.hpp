#pragma once
// Le opzioni del gioco e la loro pagina (nodo 45). Solo quel che ha già un effetto vero nel motore: interfaccia, schermo, sonoro, comando della torretta.
// Valori di serie: i predefiniti, e per il comando data/comandi/comandi.toml. Quel che si cambia sta in replay/opzioni.txt, accanto al teatro: non è un dato della
// distribuzione. Non passa dal nastro: un volo si rivede uguale con qualunque opzione, perché il nastro tiene il comando di brandeggio già fatto.

#include <functional>
#include <string>
#include <vector>

#include "grafica/tela.hpp"
#include "nucleo/brandeggio.hpp"
#include "scena.hpp"

namespace prizrak {

struct Opzioni {
    bool aiuti = true;               // i cartellini
    double attesa_aiuto_s = 0.5;     // quanto fermo prima del cartellino
    bool uscita_nitida = true;       // multipli interi, o sharp bilinear (F10)
    int volume = 8;                  // 0–10: il Morse dell'ARK, l'unico suono per ora
    RegolazioniBrandeggio brandeggio;

    // Un file sbagliato non ferma niente: le righe che non capisce o fuori campo restano al valore di base
    static Opzioni leggi(const std::string& percorso, const Opzioni& base);
    void scrivi(const std::string& percorso) const;
};

class PaginaOpzioni {
public:
    struct Voce {
        std::string sezione;     // non vuota: comincia una sezione nuova
        std::string nome, descrizione;
        std::function<std::string()> valore;
        std::function<void(int)> cambia;   // −1 indietro, +1 avanti
        Rettangolo r{};
    };
    static constexpr Rettangolo PROVA{396, 92, 176, 132}, CURVA{396, 262, 176, 90}, SERIE{66, 430, 130, 16}, TORNA{474, 430, 100, 16};
    static constexpr int X_VALORE = 268, X_FINE = 380;

    PaginaOpzioni(Opzioni& o, Opzioni serie);
    // Un passo: la prova del comando, i tasti freccia; dice se qualche opzione è cambiata
    bool passo(const ComandiBanco& c, double dt);
    bool da_chiudere() const { return chiudi_; }
    void apri() { chiudi_ = false, prova_x_ = prova_y_ = 0.0; }
    void puntatore(int x, int y) { px_ = x, py_ = y; }

    const std::vector<Voce>& voci() const { return voci_; }
    int scelta() const { return scelta_; }
    int sotto_il_puntatore() const;
    double prova_x() const { return prova_x_; }
    double prova_y() const { return prova_y_; }
    double velocita_prova() const { return v_prova_; }
    // Quanto va la torretta con l'asse a quella deflessione, 0–1, con le regolazioni di adesso: dalla stessa legge che la muove in volo
    double velocita_asse(double deflessione) const;
    const Opzioni& opzioni() const { return o_; }

private:
    Opzioni& o_;
    Opzioni serie_;
    std::vector<Voce> voci_;
    Brandeggio b_;
    int scelta_ = 0, px_ = -1, py_ = -1, dir_x_ = 0, dir_y_ = 0;
    double prova_x_ = 0.0, prova_y_ = 0.0, v_prova_ = 0.0;
    bool chiudi_ = false;
};

}  // namespace prizrak
