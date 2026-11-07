#pragma once
// La regia (nodo 64 bis): un elenco di inquadrature girate dal motore, da un file (data/regia/*.toml). La usano l'intro all'avvio, che la gira dal vivo, e il video
// promozionale, che la registra fotogramma per fotogramma (main --regia). Ogni inquadratura costruisce la sua scena: un volo, la missione col pilota di prova, un nastro,
// la pagina delle opzioni, un cartello. Fuori dalla simulazione delle missioni: ogni scena è nuova, e niente torna nel teatro di chi gioca.

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/immagine.hpp"
#include "grafica/palette.hpp"
#include "grafica/tela.hpp"
#include "scena.hpp"

namespace prizrak {

struct Inquadratura {
    std::string tipo = "volo";   // volo, missione, replay, opzioni, cartello
    double secondi = 5.0;
    // il volo
    std::vector<double> da;      // lat, lon, quota, prua
    double ora = -1.0, kmh = 0.0;
    bool a_terra = false, visiera = false, blocco = false, guerra = false;
    std::string vista, zona, regola, guasti, comandi;
    int pagine[2] = {-1, -1}, livello = 2, foglio = -1, radio = 0, carta_zoom = 0;
    std::vector<double> celle;   // lat, lon, km, dBZ, a gruppi di quattro
    // la missione e il nastro
    std::string missione = "porta_aperta", fase, nastro;
    double t = 0.0, velocita = 1.0;
    double prima = 0.0;          // secondi già volati prima di cominciare a girare: la torretta fuori, la virata cominciata
    int pagina = 0, scheda = -1;
    // l'immagine: −1 quella di chi guarda; altrimenti un tubo d'epoca da mostrare
    int tubo = -1;
    bool bordi_lisci = true;
    // le scritte. Il titolo grande al centro, il testo battuto a macchina in basso: si disegnano qui. La didascalia la monta chi fa il video
    std::string titolo, sottotitolo, testo, didascalia, intestazione;
};

struct Regia {
    std::string brano;   // la musica, se è dal vivo
    bool cinema = false; // le bande nere sopra e sotto
    std::vector<Inquadratura> scene;
    static Regia carica(const std::string& percorso);   // lancia std::runtime_error
    double durata() const;
};

class Riproduttore {
public:
    Riproduttore(std::string dati, Regia r);
    ~Riproduttore();
    // Avanza di dt secondi e disegna. Falso quando la regia è finita
    bool fotogramma(Tela& t, double dt);
    int indice() const { return indice_; }
    double tempo_scena() const { return t_scena_; }
    double tempo() const { return t_; }
    const Regia& regia() const { return r_; }
    Scena* scena() { return scena_.get(); }
    const Scena* scena_c() const { return scena_.get(); }
    const Palette& palette() const;
    OpzioniImmagine immagine(const OpzioniImmagine& di_chi_guarda) const;
    // Chi gira senza finestra collega qui i comandi alla pagina delle opzioni: senza, la scheda TASTI resta vuota
    void collega(std::function<void(class ScenaMissione&)> f) { collega_ = std::move(f); }

private:
    void prepara(const Inquadratura& q);
    void comandi_e_passo(const Inquadratura& q, double dt);
    void scritte(Tela& t, const Inquadratura& q) const;

    std::string dati_;
    Regia r_;
    int indice_ = -1;
    double t_ = 0.0, t_scena_ = 0.0, resto_ = 0.0;
    int passi_scena_ = 0;
    std::unique_ptr<Scena> scena_;
    struct Pilota;
    std::unique_ptr<Pilota> pilota_;
    std::function<void(ScenaMissione&)> collega_;
    Palette nera_;
    Carattere titolo_, macchina_, piccolo_;
};

}  // namespace prizrak
