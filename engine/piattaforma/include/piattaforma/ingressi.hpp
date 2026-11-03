#pragma once
// Ingressi dal sistema (concept 02 §4.5): tastiere riconosciute per dispositivo dove il sistema lo permette,
// tastierino letto per codice di scansione (num lock acceso o spento), mouse a sfera (sinistro tenuto
// sull'immagine) e a leva (destro tenuto), gamepad (levetta destra, croce) e joystick (cappello). Tutto diventa i
// comandi di un passo di simulazione; i movimenti del mouse e i tasti premuti vanno al primo passo che li consuma.

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "banco_prova.hpp"

struct SDL_Gamepad;
struct SDL_Joystick;

namespace prizrak {

class Finestra;

struct EventiFotogramma {
    bool esci = false;
    bool istantanea = false;      // F12
    bool cambia_uscita = false;   // F10
};

class Ingressi {
public:
    explicit Ingressi(Finestra& f);
    ~Ingressi();
    Ingressi(const Ingressi&) = delete;
    Ingressi& operator=(const Ingressi&) = delete;

    // Una volta per fotogramma: legge gli eventi e lo stato dei dispositivi
    EventiFotogramma raccogli();
    // Per ogni passo di simulazione: i comandi, con i fronti e i movimenti accumulati consumati dal primo passo
    ComandiBanco comandi_passo();
    // Righe per la diagnostica a schermo
    std::vector<std::string> diagnostica() const;

private:
    void apri_dispositivo(std::uint32_t id);
    void chiudi_dispositivo(std::uint32_t id);

    Finestra& f_;
    std::map<std::uint32_t, SDL_Gamepad*> gamepad_;
    std::map<std::uint32_t, SDL_Joystick*> joystick_;
    std::set<std::uint32_t> tastiere_viste_;
    std::uint32_t tastiera_tastierino_ = 0;   // l'ultima tastiera da cui è arrivato un tasto del tastierino
    std::set<int> tenuti_, premuti_;          // codici di scansione
    // fronti in attesa del prossimo passo
    bool campo_stretto_ = false, campo_largo_ = false, campo_ciclo_ = false, asservire_ = false;
    double mouse_x_ = 0.0, mouse_y_ = 0.0;    // conteggi del mouse a sfera
    bool sfera_ = false, leva_ = false;
    double leva_x_ = 0.0, leva_y_ = 0.0;
    std::string ultima_sorgente_ = "—";
};

}  // namespace prizrak
