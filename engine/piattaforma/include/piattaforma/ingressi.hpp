#pragma once
// Ingressi dal sistema (concept 02 §4.5), tradotti in azioni dal file dei comandi (piattaforma/comandi.hpp):
// tastiere riconosciute per dispositivo dove il sistema lo permette, tasti per codice di scansione, mouse a sfera
// (sinistro tenuto sull'immagine) e a leva (destro tenuto), gamepad e joystick con assi, cappello e pulsanti.
// Tutto diventa i comandi di un passo di simulazione; movimenti del mouse e fronti di pressione vanno al primo
// passo che li consuma.

#include <array>
#include <cstdint>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "grafica/tela.hpp"
#include "piattaforma/comandi.hpp"
#include "scena.hpp"

struct SDL_Gamepad;
struct SDL_Joystick;

namespace prizrak {

class Finestra;

struct EventiFotogramma {
    bool esci = false;            // la finestra chiusa
    bool indietro = false;        // Esc: un livello d'ingrandimento in meno, o esce se la scena non ha niente di ingrandito
    bool istantanea = false;
    bool cambia_uscita = false;
    bool cambia_musica = false;
    bool qualcosa = false;        // un tasto qualsiasi, un clic, un pulsante: per saltare l'intro
    int scena = 0;                // 1 banco di prova, 2 volo (una vista del cockpit; 0: invariata)
    std::string file_lasciato;    // un file trascinato sulla finestra: una missione o un nastro di un altro
};

class Ingressi {
public:
    Ingressi(Finestra& f, Comandi comandi);
    ~Ingressi();
    Ingressi(const Ingressi&) = delete;
    Ingressi& operator=(const Ingressi&) = delete;

    // Una volta per fotogramma: legge gli eventi
    EventiFotogramma raccogli();
    // Per ogni passo di simulazione: i comandi, con i fronti e i movimenti accumulati consumati dal primo passo
    ComandiBanco comandi_passo();
    // Righe per la diagnostica a schermo
    std::vector<std::string> diagnostica() const;
    // Dove il tasto sinistro afferra il terreno (mouse a sfera): l'immagine della torretta della scena
    void area_sfera(Rettangolo r) { area_sfera_ = r; }
    // Dov'è il puntatore e da quanto è fermo, per gli aiuti
    Puntatore puntatore() const;
    // Dove il destro tenuto trascina una carta invece di muovere la torretta
    void area_carta(Rettangolo r) { area_carta_ = r; }
    void regolazioni(const RegolazioniBrandeggio& r) { comandi_.brandeggio = r; }   // dalla pagina delle opzioni
    // Dalla pagina delle opzioni: i comandi nuovi, e l'attesa del tasto da assegnare, durante la quale tasti e pulsanti non fanno niente
    void applica(Comandi c);
    const Comandi& comandi() const { return comandi_; }
    void cattura(bool si) { cattura_ = si, tasto_catturato_ = -1; }
    int tasto_catturato() {
        const int t = tasto_catturato_;
        tasto_catturato_ = -1;
        return t;
    }
    std::vector<StatoDispositivo> dispositivi() const;
    // Dall'editor: si scrive. I tasti non fanno niente; il testo arriva qui, in UTF-8, con \b che cancella, \n a capo, \x1b per uscire, \x01 e \x02 su e giù
    void scrittura(bool si);
    std::string scritto() {
        std::string s;
        s.swap(scritto_);
        return s;
    }

private:
    static constexpr std::size_t N_AZIONI = static_cast<std::size_t>(Azione::quante);
    void apri_dispositivo(std::uint32_t id);
    void chiudi_dispositivo(std::uint32_t id);
    void premi(Azione a, const std::string& da, EventiFotogramma& ev);
    void rilascia(Azione a);
    bool attiva(Azione a) const;   // tenuta, o premuta dopo l'ultimo passo

    Finestra& f_;
    Comandi comandi_;
    std::map<std::uint32_t, SDL_Gamepad*> gamepad_;
    std::map<std::uint32_t, SDL_Joystick*> joystick_;
    std::set<std::uint32_t> tastiere_viste_;
    std::uint32_t tastiera_tastierino_ = 0;   // l'ultima tastiera da cui è arrivato un tasto del tastierino
    // azioni tenute (quanti tasti o pulsanti le tengono) e premute dopo l'ultimo passo
    std::array<int, N_AZIONI> tenute_{};
    std::array<bool, N_AZIONI> premute_{};
    // chi tiene che cosa: (dispositivo, tasto o pulsante) → azione, per il rilascio
    std::map<std::pair<std::uint64_t, int>, Azione> pressioni_;
    std::uint64_t grilletto_da_ = 0;   // quando si è premuto il grilletto: tenuto da tanto, Alt+tasto non vale (0.76)
    double mouse_x_ = 0.0, mouse_y_ = 0.0;    // conteggi del mouse a sfera
    Rettangolo area_sfera_{16, 36, 416, 312};
    bool sfera_ = false, leva_ = false;
    bool premuto_ = false, tirato_ = false;   // il sinistro è giù, e si è mosso: è un trascinamento
    int premuto_x_ = 0, premuto_y_ = 0;
    double leva_x_ = 0.0, leva_y_ = 0.0;
    // la rotella ingrandisce, una tacca per gesto; gli istanti sono quelli degli eventi di SDL, in nanosecondi
    static constexpr std::uint64_t ROTELLA_NS = 150000000;
    std::uint64_t rotella_t_ = 0;
    Rettangolo area_carta_{};
    bool trascina_ = false;
    double carta_x_ = 0.0, carta_y_ = 0.0;
    int punt_x_ = -1, punt_y_ = -1;
    std::uint64_t punt_t_ = 0;
    std::deque<ClicSchermo> clic_;            // i clic vanno ai passi, uno per passo
    std::string ultima_sorgente_ = "—", ultimo_comando_ = "—";
    bool cattura_ = false;
    int tasto_catturato_ = -1;
    bool scrittura_ = false;
    std::string scritto_;
    std::map<std::uint32_t, double> manetta_ultima_;   // dove stava l'asse: la leva comanda solo quando si muove, così non ruba le manette a tasti e mouse
};

}  // namespace prizrak
