#pragma once
// Il file dei comandi (data/comandi/comandi.toml): tasti per codice di scansione con i nomi di SDL ("Keypad 8",
// "Up", "Left Shift"), tastiere dedicate riconosciute da una parte del nome (il tastierino USB come pannello della
// torretta, concept 02 §4.5), joystick con assi, cappello e pulsanti, gamepad, regolazioni del brandeggio.
// Senza file valgono i predefiniti, uguali al file distribuito.

#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "nucleo/brandeggio.hpp"

namespace prizrak {

enum class Azione {
    nessuna,
    brandeggio_su, brandeggio_giu, brandeggio_sinistra, brandeggio_destra,
    brandeggio_su_sinistra, brandeggio_su_destra, brandeggio_giu_sinistra, brandeggio_giu_destra,
    lento, campo_stretto, campo_largo, campo_ciclo, asservire,
    aggancio, laser, canale, scatto, torretta,   // aggancio e canale per ora solo mostrati nella diagnostica; scatto dalla 1.1.0 è il ФКП (regola fkp_105)
    istantanea, uscita_schermo, musica, esci, vista_banco, vista_frontale,
    cloche_avanti, cloche_indietro, cloche_sinistra, cloche_destra, pedale_sinistro, pedale_destro,
    manetta_piu, manetta_meno, postbruciatore, orizzonte, quota, riparti, vista_carta,
    baie, sgancio,   // armi (nodo 5); il laser è «laser»
    vista_alta, vista_sensore, vista_pannello, vista_console_sinistra, vista_console_destra, vista_fianco_sinistro, vista_fianco_destro,   // viste del cockpit
    conferma, fine_missione, vista_esterna,   // missione e vista esterna (nodo 6)
    mfd_attivo, ingrandisci,                  // pagine degli MFD e ingrandimento (nodo 7)
    vista_divina,                             // replay (nodo 8)
    togli_punto,                              // computer di bordo (nodo 9)
    pagina_stato,                             // stato del mezzo (nodo 10)
    luce_cabina,                              // la lampada rossa della cabina (nodo 35)
    sportello,                                // lo sportello del cannone (0.36.1)
    carrello, flap_giu, flap_su, aerofreno, carrello_emergenza,   // nodo 56
    autentica, blocco_appunti,                // nodo 57
    visiera, freni, freno_fermo,              // nodo 59
    paracadute, guida_atterraggio,            // nodo 60
    scarico, eiezione,                        // nodo 61
    getto,                                    // il getto d'emergenza dei carichi (nodo 75)
    contromisure,                             // nodo 83: lancia il programma delle contromisure (il pulsante LANCIO)
    sonda,                                    // nodo 90: la leva della sonda del rifornimento in volo, fuori o dentro
    grilletto, primo_scatto, modo_vicino, griglia, iff, grilletto_arma,   // nodo 79: il grilletto unico della cloche (cannone col ВПУ inserito, se no sgancio); nodo 76: il grilletto a due scatti, il combattimento vicino, la griglia, l'IFF (docs/08 §5.5)
    aiuti,                                    // i cartellini di aiuto, accesi o spenti (nodo 44)
    opzioni,                                  // la pagina delle opzioni (nodo 45)
    pausa, autopilota_fuori,                  // pausa e SAU scollegato (nodo 46)
    bersaglio_dopo, bersaglio_prima, bersaglio_vai, segna_punto,   // targeting senza guardare giù (nodo 23)
    mfd_tasto_1, mfd_tasto_2, mfd_tasto_3, mfd_tasto_4, mfd_tasto_5,
    mfd_tasto_6, mfd_tasto_7, mfd_tasto_8, mfd_tasto_9, mfd_tasto_10,
    quante
};

Azione azione_da_nome(std::string_view nome);   // Azione::nessuna se sconosciuta
const char* nome_azione(Azione a);
bool azione_tenuta(Azione a);   // brandeggio, cloche, pedali, manetta e lento contano finché si tiene; le altre al fronte

inline constexpr int ALT_PIU = 1 << 20;

struct MappaTasti {
    std::unordered_map<int, Azione> tasti;   // codice di scansione SDL; con ALT_PIU, «Alt+M»: una combinazione
};

struct TastieraDedicata {
    std::string nome;   // parte del nome che il sistema dà alla tastiera, senza distinzione di maiuscole
    MappaTasti mappa;
};

struct MappaJoystick {
    std::string nome = "*";   // parte del nome; "*" = qualunque joystick che non sia un gamepad
    int asse_x = -1, asse_y = -1;   // indici degli assi del brandeggio; -1 = nessuno
    bool inverti_x = false, inverti_y = true;   // per gli assi la «su» è negativa
    int cappello = 0;               // -1 = nessuno
    // assi di volo: cloche (rollio, beccheggio: indietro = tirare), pedaliera, manetta
    int asse_rollio = 0, asse_beccheggio = 1, asse_pedaliera = -1, asse_manetta = -1;
    bool inverti_rollio = false, inverti_beccheggio = false, inverti_pedaliera = false, inverti_manetta = true;   // manetta: avanti = −1
    // Zona morta e curva degli assi di volo (nodo 46): come quelle del brandeggio. A curva 1 è una retta
    double zona_cloche = 0.02, curva_cloche = 1.0, zona_pedaliera = 0.02, curva_pedaliera = 1.0;
    std::map<int, Azione> pulsanti;
};

struct MappaGamepad {
    int asse_x = -1, asse_y = -1;   // SDL_GamepadAxis; -1 = nessuno
    bool inverti_x = false, inverti_y = true;
    int grilletto_lento = -1;       // SDL_GamepadAxis di un grilletto
    int cloche_x = -1, cloche_y = -1;   // SDL_GamepadAxis della cloche (levetta sinistra)
    int pedale_sinistro = -1, pedale_destro = -1;   // grilletti come pedaliera
    std::map<int, Azione> pulsanti; // SDL_GamepadButton
};

struct Comandi {
    RegolazioniBrandeggio brandeggio;
    MappaTasti tastiera;
    std::vector<TastieraDedicata> dedicate;
    std::vector<MappaJoystick> joystick;
    MappaGamepad gamepad;
    std::string origine = "predefiniti";

    static Comandi predefiniti();
    // Lancia std::runtime_error con il punto del file e il nome sbagliato
    static Comandi carica(const std::string& percorso);
    // Il file che carica() rilegge uguale: i tasti con i nomi di SDL. Lancia std::runtime_error se non può scrivere (piattaforma/src/comandi.cpp)
    void scrivi(const std::string& percorso) const;
    // L'azione di un tasto sulla tastiera col nome indicato: prima le dedicate che le corrispondono, poi la comune
    Azione azione_tasto(const std::string& nome_tastiera, int scancode) const;
    const MappaJoystick* per_joystick(const std::string& nome) const;
    MappaJoystick* per_joystick_modifica(const std::string& nome);
};

// Una voce del catalogo delle azioni: come si chiama, come sta sulla mascherina, in che gruppo. «Fissa»: non si riassegna
struct VoceAzione {
    Azione azione;
    const char* nome, *breve, *gruppo;
    bool fissa = false;
};
const std::vector<VoceAzione>& catalogo_azioni();
const VoceAzione* voce_azione(Azione a);

// Che cosa serve alla pagina delle opzioni dalla piattaforma: i nomi dei tasti, i dispositivi collegati, i file. Lo fornisce main; nelle prove, una finta
struct StatoDispositivo {
    std::string nome;
    std::vector<double> assi;       // −1..1
    std::vector<bool> pulsanti;
    int cappello_x = 0, cappello_y = 0;
};
class ServiziIngressi {
public:
    virtual ~ServiziIngressi() = default;
    virtual std::string nome_tasto(int scancode) const = 0;
    virtual std::vector<StatoDispositivo> dispositivi() const = 0;
    virtual void applica(const Comandi& c) = 0;     // da adesso valgono questi
    virtual void cattura(bool si) = 0;              // i tasti e i pulsanti non fanno più niente: si aspetta quello da assegnare
    virtual int tasto_catturato() = 0;              // il prossimo tasto premuto, una volta sola; −1 nessuno
    virtual bool salva(const Comandi& c, const std::string& percorso) = 0;
    virtual bool carica(const std::string& percorso, Comandi& c) = 0;
    // L'editor (0.70): si scrive il testo dell'ordine, e una missione passa per gli appunti del sistema. Senza finestra non c'è niente
    virtual void scrittura(bool) {}
    virtual std::string scritto() { return {}; }
    virtual bool negli_appunti(const std::string&) { return false; }
    virtual std::string dagli_appunti() { return {}; }
};

}  // namespace prizrak
