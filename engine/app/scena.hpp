#pragma once
// Una scena del banco di prova: avanza a passo fisso e si disegna con lo stato interpolato.

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "azione.hpp"
#include "grafica/tela.hpp"
#include "miscelatore.hpp"
#include "sintesi_radio.hpp"
#include "nucleo/brandeggio.hpp"

namespace prizrak {

class Tela;
class Palette;

// Ingressi di volo di un passo: assi analogici (se ci sono) e tasti, che la scena trasforma in cloche, pedaliera e
// manetta con le loro rampe (deterministiche, dentro il passo)
struct IngressoVolo {
    bool cloche_analogica = false, pedaliera_analogica = false, manetta_analogica = false;
    double cloche_x = 0.0, cloche_y = 0.0, pedaliera = 0.0, manetta = 0.0;   // -1..1; manetta 0..1
    int dir_x = 0, dir_y = 0, pedale = 0, manetta_dir = 0;                    // tasti tenuti: -1, 0, +1
    bool postbruciatore = false, orizzonte = false, quota = false, riparti = false;   // fronti
    bool operator==(const IngressoVolo&) const = default;
};

// Un clic sullo schermo, in coordinate della tela (nodo 7): passa come comando di un passo, come tutti gli ingressi
struct ClicSchermo {
    // ingrandisci: rotella avanti, l'unico gesto per farlo; riduci: rotella indietro
    enum class Tipo : std::uint8_t { nessuno, sinistro, ingrandisci, riduci, trascina, rilascia };
    Tipo tipo = Tipo::nessuno;
    int x = 0, y = 0;
    bool operator==(const ClicSchermo&) const = default;
};

struct ComandiBanco {
    IngressoBrandeggio brandeggio;
    IngressoVolo volo;
    bool campo_stretto = false, campo_largo = false, campo_ciclo = false, asservire = false;
    bool aggancio = false;   // l'inseguimento: area, poi punto; due tocchi lo sganciano
    int bersaglio = 0;       // scorre la lista dei bersagli: 1 dopo, −1 prima
    bool bersaglio_vai = false;   // asserve la torretta allo scelto
    bool segna_punto = false;     // segna dove guarda la torretta
    bool torretta = false;   // fuori o dentro
    std::string vista;       // vista del cockpit scelta in questo passo («frontale», «carta», …); vuota: invariata
    bool baie = false;       // baie aperte o chiuse
    bool laser = false;      // designatore acceso o spento
    bool sgancio = false;    // sgancia l'arma scelta (apre le baie se servono)
    bool conferma = false;   // Invio: decollo dal briefing, nuova missione dal debriefing
    bool fine_missione = false;   // chiude la missione e va al debriefing
    // pagine degli MFD e ingrandimento delle zone (nodo 7)
    ClicSchermo clic;
    int mfd_tasto = -1;           // tasto 0–9 dell'MFD attivo (0–4 sopra, 5–9 sotto); −1 nessuno
    bool mfd_attivo = false;      // passa all'altro MFD
    bool ingrandisci = false;     // G: solo nel replay, la scala della carta (in volo si ingrandisce con la rotella)
    bool indietro = false;        // torna indietro di un livello d'ingrandimento
    // computer di bordo (nodo 9)
    bool circuito = false;        // circuitazione accesa o spenta
    bool togli_punto = false;     // toglie il punto di rotta scelto
    bool pagina_stato = false;    // l'MFD destro sulla pagina dello stato del mezzo
    bool canale = false;          // il canale della torretta in ciclo: TV, BL, IR
    bool sportello = false;       // lo sportello del cannone in ciclo: chiuso, auto, aperto
    bool carrello = false, flap_giu = false, flap_su = false, carrello_emergenza = false;   // fronti (nodo 56)
    bool aerofreno = false;       // tenuto
    bool autentica = false;       // il lampo col codice delle quattro ruote (nodo 57)
    bool visiera = false;         // la visiera del casco, su o giù (nodo 59). Non tocca la simulazione: il nastro non la tiene
    bool freni = false, freno_fermo = false;   // tenuto; fronte
    bool paracadute = false, guida_atterraggio = false;   // nodo 60
    bool scarico = false, eiezione = false;               // nodo 61
    bool contromisure = false;                            // nodo 83: lancia il programma delle contromisure, al fronte (bit 60 del nastro)
    bool getto = false;                                   // nodo 75: il getto d'emergenza dei carichi, due volte in 2 s
    bool sonda = false;                                   // nodo 90: la leva della sonda, fuori o dentro, al fronte (bit 61 del nastro)
    bool scatto = false;                                  // 1.1.0: K o il * del tastierino tenuti, lo scatto del ФКП (bit 62 del nastro; regola fkp_105)
    // nodo 76 (docs/08 §5.5 e §7): il grilletto del cannone e il primo scatto, tenuti; il brandeggio che va al cursore dell'HUD (lo decide il
    // volo dalla vista e dal dispositivo, e il nastro lo tiene); il modo di combattimento vicino, la griglia e l'interrogazione IFF, al fronte
    bool grilletto = false, primo_scatto = false, cursore_hud = false;
    // nodo 79 (B3): il grilletto unico di joystick e gamepad, tenuto. Non va sul nastro: prima del volo diventa `grilletto` se il ВПУ è inserito,
    // se no `sgancio` al fronte (risolvi_grilletto_arma, replay.hpp)
    bool grilletto_arma = false;
    bool modo_vicino = false, griglia = false, iff = false;
    bool blocco_appunti = false;  // apre e chiude il blocco in cabina. Sul nastro: i clic lì sopra sono suoi
    bool luce_cabina = false;     // la lampada rossa. Non tocca la simulazione: il nastro non la tiene
    bool aiuti = false;           // l'opzione dei cartellini di aiuto, accesi o spenti. Neanche lei va sul nastro
    bool opzioni = false;         // apre la pagina delle opzioni, dalla scheda degli ordini e dalla pausa
    bool pausa = false;           // ferma il volo. Non è sul nastro: il nastro non vede i passi fermi
    bool sau_fuori = false;       // scollega il SAU in qualunque modo sia
    int carta_dx = 0, carta_dy = 0;   // la carta della pagina PIAN trascinata, in pixel dello schermo
    // nodo 110 (1.6.0): in volo il clic e il trascinamento, già tradotti in quel che vogliono dire. Li mettono un nastro dalla 1.6.0 e i piloti di
    // prova; dal vivo restano vuoti, e li ricava il volo da `clic` e `carta_dx` (interprete_clic.hpp). Se ci sono, valgono loro
    AzioneInterfaccia azione, azione_carta;
    // `clic` e `carta_dx` vengono da un nastro fino alla 1.5.1: il punto si legge con la geometria congelata a 640 × 480 (geometria_nastro_640.hpp)
    bool punti_nastro = false;
    // dal nastro del replay (nodo 8): il comando di brandeggio già quantizzato, che sostituisce `brandeggio`, così un
    // volo si rivede uguale con qualunque dispositivo e regolazione (concept 02 §4.5)
    std::optional<ComandoBrandeggio> brandeggio_finale;
    // la torretta stabilizzata su un punto del mondo (l'assistenza «punta qui» del concept 02, per ora del pilota di prova)
    std::optional<std::array<double, 3>> punta;
    bool operator==(const ComandiBanco&) const = default;
};

// Righe di diagnostica che la piattaforma fornisce (dispositivi, sorgente attiva)
struct Diagnostica {
    std::vector<std::string> righe;
    double fps = 0.0;
};

// Un punto del piano di volo (nodo 9): l'id resta lo stesso se il punto si sposta o se la rotta cambia attorno a lui
struct PuntoPiano {
    std::string nome;
    double x = 0, y = 0;
    double tempo_s = -1.0;   // tempo previsto dalla partenza; negativo: nessuno
    int id = 0;
};

// Dov'è il puntatore e da quanto è fermo, per gli aiuti. Non è un comando: non passa dalla simulazione e non va sul nastro
struct Puntatore {
    int x = -1, y = -1;     // in coordinate della tela; −1 fuori dalla tela, o mentre il mouse afferra la torretta
    double fermo_s = 0.0;
};

struct Opzioni;

class Scena {
public:
    virtual ~Scena() = default;
    virtual void passo(const ComandiBanco& c, double dt) = 0;
    // alfa: frazione del passo successivo già trascorsa (interpolazione)
    virtual void disegna(Tela& t, double alfa, const Diagnostica& d) = 0;
    virtual const Palette& palette() const = 0;
    virtual std::uint64_t impronta() const = 0;
    virtual std::uint64_t passi() const = 0;
    // dove il mouse a sfera afferra il terreno (l'immagine della torretta), {0,0,0,0} se da nessuna parte
    virtual Rettangolo area_sfera() const { return {}; }
    // c'è una zona ingrandita: Esc torna indietro di un livello invece di uscire dal programma
    virtual bool ingrandita() const { return false; }
    virtual void puntatore(const Puntatore&) {}
    // dove il destro tenuto trascina una carta invece di muovere la torretta, {0,0,0,0} se da nessuna parte
    virtual Rettangolo area_carta() const { return {}; }
    // Le opzioni, se la scena le tiene: la piattaforma ne applica la parte sua (uscita, sonoro, comando)
    virtual const Opzioni* opzioni() const { return nullptr; }
    virtual bool chiede_uscita() const { return false; }   // dal menù di pausa
    // 1.9.0 (nodo 117): il gioco si chiude, dalla finestra o dalla pausa. Chi ha un volo in corso lo chiude come «CHIUDI IL VOLO»; gli altri non fanno niente
    virtual void gioco_chiuso() {}
    virtual bool in_cattura() const { return false; }      // la pagina aspetta un tasto da assegnare
    virtual void file_ricevuto(const std::string&) {}      // un file trascinato sulla finestra
    // 1.8.0: su uno schermo dove i pixel interi coprono poco, chiedere una volta se riempirlo (grafica/schermo.hpp). Chi non ha opzioni non chiede
    virtual void proponi_sfumata(int /*w*/, int /*h*/) {}
    virtual void cambia_uscita() {}   // F10 con le opzioni: così resta anche per la prossima volta
    virtual void cambia_musica() {}   // Alt+M con le opzioni: anche questo resta
    virtual const char* brano() const { return nullptr; }   // la musica che ci vuole adesso: tema, briefing, furtivo, azione, vittoria, sconfitta
    virtual bool tono_morse() const { return false; }   // il Morse in cuffia: solo per l'audio, fuori dalla simulazione
    virtual SuonoRadio suono_radio() const { return {}; }   // la radio in cuffia: anche questa fuori
    virtual void suoni(StatoSuoni&) {}                      // motore, vento e i suoni di una volta da quando si è chiesto: anche questi
};

}  // namespace prizrak
