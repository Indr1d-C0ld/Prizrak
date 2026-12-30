#pragma once
// Il disegno dei grafici di telemetria (nodo 121), uno solo per il quaderno e per il debriefing: l'asse del tempo, le scale tonde, la curva, le strisce, le tacche.
//
// L'asse conta i campioni, uno al secondo. Una curva passa per tutti i campioni che si vedono, uno per uno: se un punto dello schermo ne copre tanti, il tratto
// verticale va dal loro minimo al loro massimo, e un picco di un secondo c'è sempre. Dove un campione manca la curva si interrompe: non si inventa il pezzo.
// La seconda curva è tratteggiata, così si distingue anche senza il colore; il tratteggio si apre solo dove la curva è piana, mai su un picco.

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/tela.hpp"

namespace prizrak::grafici {

struct Asse {
    int x = 0, w = 1;
    double u0 = 0.0, u1 = 1.0;   // il primo e l'ultimo campione che si vedono
    int x_di(double u) const;
    double u_di(int px) const;
    double punti_per_campione() const { return (w - 1) / (u1 - u0); }
};

// Il tratto che si guarda, in campioni: `primo` e `ultimo` sono i limiti di quello che c'è
struct Finestra {
    static constexpr int MINIMA = 12;
    int da = 0, quanti = 1;
    int a() const { return da + quanti - 1; }
};
Finestra finestra(int da, int quanti, int primo, int ultimo);                       // dentro i limiti
Finestra ingrandita(const Finestra& f, int primo, int ultimo, int verso, int fermo);   // +1 metà, −1 doppio; `fermo` resta dov'è
struct Scala {
    double lo = 0.0, hi = 1.0, tacca = 1.0;
    int y_di(const Rettangolo& r, double v) const;
};
struct Estremi {
    double lo = 0.0, hi = 0.0;
    bool vuoti = true;
    void metti(double v);
    void unisci(const Estremi& e);
};
// Il minimo e il massimo di una serie fra due campioni compresi; quelli che mancano (NaN) non contano. Il campione i sta a i − sposta
Estremi estremi(const std::vector<double>& v, double da, double a, int sposta = 0);
// Una scala tonda (1, 2, 5 per una potenza di dieci) che contiene gli estremi, con al più `tacche` intervalli e mai più stretta di `minimo`
Scala scala_tonda(Estremi e, int tacche, double minimo);

// Una serie da disegnare
struct Curva {
    const std::vector<double>* v = nullptr;
    int sposta = 0;
    std::uint8_t colore = 0;
    bool tratteggio = false;
    double giro = 0.0;           // 360 per la prua e il rollio: dal giro all'altro non si tira una riga
};
void curva(Tela& t, const Rettangolo& r, const Asse& a, const Scala& s, const Curva& c);
// Il terreno: pieno dal valore al fondo del riquadro
void suolo(Tela& t, const Rettangolo& r, const Asse& a, const Scala& s, const std::vector<double>& v, int sposta = 0);
// La fascia fra lo zero e la curva, a retino chiaro
void fascia(Tela& t, const Rettangolo& r, const Asse& a, const Scala& s, const std::vector<double>& v, int sposta, double zero, std::uint8_t colore);
// Il riquadro: la carta, le righe del tempo e quelle dei valori, coi numeri a sinistra
void riquadro(Tela& t, const Carattere& f, const Rettangolo& r, const Asse& a, const Scala& s, int decimali, double zero_tempo, int passo_tempo, bool numeri = true);
// Una striscia: piena dov'è vero. `vero(i)` sui campioni; un secondo si vede sempre
void striscia(Tela& t, const Rettangolo& r, const Asse& a, int campioni, int sposta, const std::function<bool(int)>& vero, std::uint8_t colore, bool tratteggio);
// Un tratto di striscia fra due istanti, in campioni con la virgola; largo almeno un punto
void tratto_striscia(Tela& t, const Rettangolo& r, const Asse& a, double da, double b, std::uint8_t colore, bool tratteggio);

// Le tacche del tempo: il passo in secondi, scelto perché le scritte non si tocchino. `zero`: il campione da cui si conta
int passo_del_tempo(const Asse& a, const Carattere& f, double zero);
void tempi(Tela& t, const Carattere& f, const Asse& a, int y, double zero, int passo, std::uint8_t colore);
std::string tempo_a_parole(double secondi, bool segno = false);   // «3:20», «1:02:05», «−0:40»

void cursore(Tela& t, int x, int y0, int y1, std::uint8_t colore);   // due punti sì e uno no
void punto_al_cursore(Tela& t, const Rettangolo& r, int x, int y, std::uint8_t colore);

}  // namespace prizrak::grafici
