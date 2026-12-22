#pragma once
// Il nastro dei comandi (nodo 8, visione §10.4): a ogni passo del volo i comandi come li usa la simulazione, col brandeggio
// già quantizzato (concept 02 §4.5), non i dispositivi. Si rigioca tutto dagli ingressi, gli stati non si salvano mai.
// Il file è piccolo: intestazione, punti di controllo dell'impronta e i soli passi in cui i comandi cambiano.
// Formato in fondo a replay.cpp. Un file viene anche da altri giocatori: il caricamento controlla ogni campo.

#include <cstdint>
#include <string>
#include <vector>

#include "scena.hpp"

namespace prizrak {

class RegistroComandi {
public:
    static constexpr int PASSI_CONTROLLO = 600;   // un punto di controllo ogni 10 s di volo

    struct Intestazione {
        std::string versione;                // del motore che ha scritto il nastro (0.NODO.CORREZIONE)
        std::string versione_regole;         // dalla 1.6.0 (PRZRPLYA): la versione di cui il volo segue le regole, quando non è quella che ha scritto
                                             // il nastro: un volo ripreso da un nastro di prima. Vuota: `versione`
        const std::string& regole_di() const { return versione_regole.empty() ? versione : versione_regole; }
        std::string missione;                // il nome del file in data/missioni, senza estensione
        std::uint64_t dati = 0;              // impronta dei dati della simulazione (impronta_dati)
        std::uint64_t seme = 0;              // il seme della difesa
        std::uint64_t impronta_finale = 0;   // della scena alla fine del nastro; 0 finché il volo non è finito
        std::uint8_t fine = 0, esito = 0, voto = 0;
        std::vector<PuntoPiano> piano;       // la rotta al decollo, come l'ha lasciata il briefing
        std::string regole;                  // le regole del volo, in testo; vuoto: quelle vere
        std::string stato;                   // lo stato del teatro al decollo, in testo; vuoto: un teatro intatto
        std::string carico, interfaccia;     // dalla 0.75 (PRZRPLY8): il carico di missione e l'interfaccia al decollo, in testo; vuoti nei nastri di prima
        std::string conflitto;               // dalla 0.85 (PRZRPLY9): il gradino di conflitto scelto per quel volo, con la sua chiave («guerra_limitata»); vuoto nei nastri di prima
        std::string testo_missione;          // il file della missione, se non è una del gioco (editor, partita veloce, ricevuta): il nastro si rivede anche altrove
    };
    Intestazione testa;

    // I comandi che la simulazione usa davvero: assi analogici in singola precisione (il file li conserva esatti),
    // niente Invio né ripartenza, che in volo non contano
    static ComandiBanco puliti(const ComandiBanco& c);
    // Il grilletto unico di joystick e gamepad (nodo 79, B3), risolto prima del volo e del nastro: col ВПУ inserito è il grilletto del cannone
    // (tenuto), se no il pulsante di lancio e sgancio (al fronte). `tenuto`: lo stato del passo prima, di chi chiama. Il nastro non lo conosce:
    // tiene i bit 53 e dello sgancio, come sempre
    static void risolvi_grilletto_arma(ComandiBanco& c, bool vpu, bool& tenuto);
    // Un passo: i comandi puliti e il brandeggio finale che la scena ha usato. I punti dello schermo (`clic`, `carta_dx`, `carta_dy`) non vanno sul
    // nastro: ci vanno `azione` e `azione_carta`, che chi chiama prende dal volo (nodo 110)
    void aggiungi(ComandiBanco c, const ComandoBrandeggio& finale);
    void controllo(std::uint64_t impronta) { controlli_.push_back(impronta); }
    void svuota();

    std::uint32_t passi() const { return passi_; }
    double secondi() const { return passi_ / 60.0; }
    const ComandiBanco& al_passo(std::uint32_t i) const;        // i < passi()
    const std::vector<std::uint64_t>& controlli() const { return controlli_; }
    std::size_t cambi() const { return cambi_.size(); }
    std::vector<std::uint8_t> in_byte() const;
    void salva(const std::string& percorso) const;              // lancia std::runtime_error
    static RegistroComandi da_byte(const std::vector<std::uint8_t>& byte);   // lancia std::runtime_error, con la causa
    static RegistroComandi carica(const std::string& percorso);

    // Un nastro a punti, com'erano fino alla 1.5.1 (PRZRPLY3…9): lo è quello caricato da un file di allora, e si riscrive nel formato «9».
    // Accenderlo a mano serve alle prove, che registrano lo stesso volo nei due modi
    bool a_punti() const { return a_punti_; }
    void registra_a_punti(bool si) { a_punti_ = si; }

    // solo per le prove: cambia un comando sul nastro
    void altera(std::uint32_t cambio, const ComandiBanco& c) { cambi_.at(cambio).c = c; }

private:
    struct Cambio {
        std::uint32_t passo = 0;
        ComandiBanco c;
    };
    std::vector<Cambio> cambi_;
    std::vector<std::uint64_t> controlli_;
    std::uint32_t passi_ = 0;
    bool a_punti_ = false;
};

// L'impronta dei dati che decidono la simulazione (aerei, armi, danni, missioni, modelli, radar, scenari, sensori, siti,
// terreno, luoghi; dalla 0.73.1 anche mondo, carta e traffico_aereo, che decidono urti, strade e voli): due giocatori con la
// stessa impronta rivedono lo stesso volo. Non conta i tasti né l'aspetto. In fino_0730, se c'è, l'impronta calcolata come fino
// alla 0.73.0, senza le tre cartelle nuove: è quella scritta sui nastri di prima
std::uint64_t impronta_dati(const std::string& cartella_dati, std::uint64_t* fino_0730 = nullptr);

}  // namespace prizrak
