#pragma once
// L'autenticazione in volo (nodo 57; dossier 26). I nostri sanno che c'è una sortita, non che cosa fa: nel corridoio e sulle vie sicure nessuno chiede niente. Fuori, chi ha una traccia
// ignota chiede il codice di missione, unico per ogni sortita, dato al briefing. Nel dubbio chiede il secondo, d'emergenza: due cifre del gruppo del giorno e due dalla griglia della carta.
// Rispondere è un lampo: emette, e la NATO può sentirlo. L'idea viene dal transponder di Megafortress (1991), con meccanica nostra e senza consultare il manuale del gioco.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace prizrak {

// La carta consegnata al briefing, unica per sortita. Il gruppo del secondo codice cambia a mezzanotte, in volo: chi rientra in ritardo col gruppo vecchio è il caso di Safronov, 1 maggio 1960
struct CartaDelGiorno {
    int codice_missione = 0;   // quattro cifre: sulle ruote prima di partire
    int gruppo_oggi = 0, gruppo_domani = 0;
    std::array<std::array<int, 4>, 10> griglia{};   // [sfida][fascia di 6 ore]: le ultime due cifre
    static CartaDelGiorno genera(std::uint64_t seme, int giorno, int sortita = 0);   // la griglia è del giorno, il codice di missione della sortita
    int codice(int sfida, double ora_h) const;      // il secondo codice. ora_h dalla mezzanotte del giorno: da 24 in poi è il gruppo di domani
};

class Autenticazione {
public:
    static constexpr double RISPOSTA_S = 90.0, SECONDA_S = 60.0, RICONOSCIUTO_S = 1800.0, RIPETE_S = 300.0;   // STIMA: nessuna fonte per i tempi sovietici

    void azzera(const CartaDelGiorno& carta, std::uint64_t seme);
    const CartaDelGiorno& carta() const { return carta_; }
    // visto: un centro dell'est ha la traccia ignota. Una volta per giro di chi guarda
    // dubbio: gli animi sono caldi (tensione alta, un allarme), e chiedono subito il secondo
    void passo(double t, bool visto, bool in_corridoio, bool dubbio = false);
    bool invia(double t, double ora_h, int codice);   // il lampo. Vero se accettato
    bool in_richiesta() const { return richiesta_; }
    int sfida() const { return sfida_; }
    bool chiede_secondo() const { return secondo_; }
    int atteso(double ora_h) const { return secondo_ ? carta_.codice(sfida_, ora_h) : carta_.codice_missione; }
    double scade_fra(double t) const { return scadenza_ - t; }
    bool riconosciuto(double t) const { return t < riconosciuto_fino_; }
    bool respinto() const { return respinto_; }       // due volte senza risposta buona: la pratica si apre, e chi ha i caccia li alza
    int lampi() const { return lampi_; }
    std::vector<std::string>& fatti() { return fatti_; }
    std::uint64_t impronta() const;

private:
    void apri(double t, bool secondo);
    void mancata(double t, const char* perche);
    CartaDelGiorno carta_;
    std::uint64_t seme_ = 1986;
    bool richiesta_ = false, respinto_ = false, secondo_ = false;
    int sfida_ = 0, tentativi_ = 0, chieste_ = 0, lampi_ = 0;
    double scadenza_ = 0.0, riconosciuto_fino_ = -1.0, prossima_ = 0.0;
    std::vector<std::string> fatti_;
};

}  // namespace prizrak
