#include "piattaforma/comandi.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

namespace prizrak {

namespace {

constexpr std::array<const char*, static_cast<std::size_t>(Azione::quante)> NOMI = {
    "nessuna",
    "brandeggio_su", "brandeggio_giu", "brandeggio_sinistra", "brandeggio_destra",
    "brandeggio_su_sinistra", "brandeggio_su_destra", "brandeggio_giu_sinistra", "brandeggio_giu_destra",
    "lento", "campo_stretto", "campo_largo", "campo_ciclo", "asservire",
    "aggancio", "laser", "canale", "scatto", "torretta",
    "istantanea", "uscita_schermo", "esci", "vista_banco", "vista_frontale",
    "cloche_avanti", "cloche_indietro", "cloche_sinistra", "cloche_destra", "pedale_sinistro", "pedale_destro",
    "manetta_piu", "manetta_meno", "postbruciatore", "orizzonte", "quota", "riparti", "vista_carta",
    "baie", "sgancio",
    "vista_alta", "vista_sensore", "vista_pannello", "vista_console_sinistra", "vista_console_destra", "vista_fianco_sinistro", "vista_fianco_destro",
    "conferma", "fine_missione", "vista_esterna",
    "mfd_attivo", "ingrandisci",
    "vista_divina",
    "togli_punto",
    "pagina_stato",
    "luce_cabina",
    "sportello",
    "aiuti",
    "opzioni",
    "bersaglio_dopo", "bersaglio_prima", "bersaglio_vai", "segna_punto",
    "mfd_tasto_1", "mfd_tasto_2", "mfd_tasto_3", "mfd_tasto_4", "mfd_tasto_5",
    "mfd_tasto_6", "mfd_tasto_7", "mfd_tasto_8", "mfd_tasto_9", "mfd_tasto_10"};

std::string minuscolo(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

[[noreturn]] void errore(const std::string& percorso, const std::string& cosa) {
    throw std::runtime_error(percorso + ": " + cosa);
}

Azione azione(const std::string& percorso, const toml::node& n, const std::string& dove) {
    const auto s = n.value<std::string>();
    if (!s) errore(percorso, dove + ": serve il nome di un'azione tra virgolette");
    const Azione a = azione_da_nome(*s);
    if (a == Azione::nessuna) errore(percorso, dove + ": azione sconosciuta «" + *s + "»");
    return a;
}

MappaTasti leggi_tasti(const std::string& percorso, const toml::table& t, const std::string& sezione) {
    MappaTasti m;
    for (const auto& [chiave, valore] : t) {
        const std::string nome(chiave.str());
        const SDL_Scancode sc = SDL_GetScancodeFromName(nome.c_str());
        if (sc == SDL_SCANCODE_UNKNOWN) errore(percorso, "[" + sezione + "] tasto sconosciuto «" + nome + "»");
        m.tasti[sc] = azione(percorso, valore, "[" + sezione + "] " + nome);
    }
    return m;
}

int asse_gamepad(const std::string& percorso, const toml::table& t, const char* chiave) {
    const auto s = t[chiave].value<std::string>();
    if (!s) return -1;
    const SDL_GamepadAxis a = SDL_GetGamepadAxisFromString(s->c_str());
    if (a == SDL_GAMEPAD_AXIS_INVALID) errore(percorso, std::string("[gamepad] ") + chiave + ": asse sconosciuto «" + *s + "»");
    return a;
}

}  // namespace

Azione azione_da_nome(std::string_view nome) {
    for (std::size_t i = 1; i < NOMI.size(); ++i)
        if (nome == NOMI[i]) return static_cast<Azione>(i);
    return Azione::nessuna;
}

const char* nome_azione(Azione a) { return NOMI[static_cast<std::size_t>(a)]; }

bool azione_tenuta(Azione a) {
    return (a >= Azione::brandeggio_su && a <= Azione::brandeggio_giu_destra) || a == Azione::lento ||
           (a >= Azione::cloche_avanti && a <= Azione::manetta_meno);
}

Comandi Comandi::predefiniti() {
    Comandi c;
    const std::pair<SDL_Scancode, Azione> tasti[] = {
        {SDL_SCANCODE_KP_8, Azione::brandeggio_su}, {SDL_SCANCODE_KP_2, Azione::brandeggio_giu},
        {SDL_SCANCODE_KP_4, Azione::brandeggio_sinistra}, {SDL_SCANCODE_KP_6, Azione::brandeggio_destra},
        {SDL_SCANCODE_KP_7, Azione::brandeggio_su_sinistra}, {SDL_SCANCODE_KP_9, Azione::brandeggio_su_destra},
        {SDL_SCANCODE_KP_1, Azione::brandeggio_giu_sinistra}, {SDL_SCANCODE_KP_3, Azione::brandeggio_giu_destra},
        {SDL_SCANCODE_KP_5, Azione::aggancio}, {SDL_SCANCODE_PAGEDOWN, Azione::bersaglio_dopo}, {SDL_SCANCODE_PAGEUP, Azione::bersaglio_prima},
        {SDL_SCANCODE_INSERT, Azione::bersaglio_vai}, {SDL_SCANCODE_N, Azione::segna_punto}, {SDL_SCANCODE_KP_0, Azione::lento},
        {SDL_SCANCODE_KP_PERIOD, Azione::asservire}, {SDL_SCANCODE_KP_ENTER, Azione::laser},
        {SDL_SCANCODE_KP_PLUS, Azione::campo_stretto}, {SDL_SCANCODE_KP_MINUS, Azione::campo_largo},
        {SDL_SCANCODE_KP_DIVIDE, Azione::canale}, {SDL_SCANCODE_KP_MULTIPLY, Azione::scatto},
        {SDL_SCANCODE_UP, Azione::cloche_avanti}, {SDL_SCANCODE_DOWN, Azione::cloche_indietro},
        {SDL_SCANCODE_LEFT, Azione::cloche_sinistra}, {SDL_SCANCODE_RIGHT, Azione::cloche_destra},
        {SDL_SCANCODE_COMMA, Azione::pedale_sinistro}, {SDL_SCANCODE_PERIOD, Azione::pedale_destro},
        {SDL_SCANCODE_EQUALS, Azione::manetta_piu}, {SDL_SCANCODE_MINUS, Azione::manetta_meno},
        {SDL_SCANCODE_TAB, Azione::postbruciatore}, {SDL_SCANCODE_H, Azione::orizzonte},
        {SDL_SCANCODE_Q, Azione::quota}, {SDL_SCANCODE_R, Azione::riparti},
        {SDL_SCANCODE_LSHIFT, Azione::lento}, {SDL_SCANCODE_RSHIFT, Azione::lento},
        {SDL_SCANCODE_Z, Azione::campo_ciclo}, {SDL_SCANCODE_A, Azione::asservire},
        {SDL_SCANCODE_T, Azione::torretta}, {SDL_SCANCODE_K, Azione::scatto},
        {SDL_SCANCODE_F10, Azione::uscita_schermo}, {SDL_SCANCODE_F12, Azione::istantanea},
        {SDL_SCANCODE_ESCAPE, Azione::esci}, {SDL_SCANCODE_F1, Azione::vista_frontale}, {SDL_SCANCODE_F2, Azione::vista_alta},
        {SDL_SCANCODE_F3, Azione::vista_carta}, {SDL_SCANCODE_F6, Azione::vista_sensore}, {SDL_SCANCODE_F7, Azione::vista_pannello},
        {SDL_SCANCODE_F8, Azione::vista_console_sinistra}, {SDL_SCANCODE_F9, Azione::vista_console_destra},
        {SDL_SCANCODE_LEFTBRACKET, Azione::vista_fianco_sinistro}, {SDL_SCANCODE_RIGHTBRACKET, Azione::vista_fianco_destro},
        {SDL_SCANCODE_F11, Azione::vista_banco}, {SDL_SCANCODE_B, Azione::baie}, {SDL_SCANCODE_SPACE, Azione::sgancio},
        {SDL_SCANCODE_L, Azione::laser}, {SDL_SCANCODE_RETURN, Azione::conferma}, {SDL_SCANCODE_E, Azione::fine_missione},
        {SDL_SCANCODE_F4, Azione::vista_divina}, {SDL_SCANCODE_S, Azione::pagina_stato}, {SDL_SCANCODE_J, Azione::luce_cabina}, {SDL_SCANCODE_I, Azione::aiuti}, {SDL_SCANCODE_O, Azione::opzioni}, {SDL_SCANCODE_U, Azione::sportello}, {SDL_SCANCODE_DELETE, Azione::togli_punto}, {SDL_SCANCODE_F5, Azione::vista_esterna}, {SDL_SCANCODE_M, Azione::mfd_attivo}, {SDL_SCANCODE_G, Azione::ingrandisci},
        {SDL_SCANCODE_1, Azione::mfd_tasto_1}, {SDL_SCANCODE_2, Azione::mfd_tasto_2}, {SDL_SCANCODE_3, Azione::mfd_tasto_3},
        {SDL_SCANCODE_4, Azione::mfd_tasto_4}, {SDL_SCANCODE_5, Azione::mfd_tasto_5}, {SDL_SCANCODE_6, Azione::mfd_tasto_6},
        {SDL_SCANCODE_7, Azione::mfd_tasto_7}, {SDL_SCANCODE_8, Azione::mfd_tasto_8}, {SDL_SCANCODE_9, Azione::mfd_tasto_9},
        {SDL_SCANCODE_0, Azione::mfd_tasto_10}};
    for (const auto& [sc, a] : tasti) c.tastiera.tasti[sc] = a;
    c.joystick.push_back({});
    c.gamepad.asse_x = SDL_GAMEPAD_AXIS_RIGHTX;
    c.gamepad.asse_y = SDL_GAMEPAD_AXIS_RIGHTY;
    c.gamepad.cloche_x = SDL_GAMEPAD_AXIS_LEFTX;
    c.gamepad.cloche_y = SDL_GAMEPAD_AXIS_LEFTY;
    c.gamepad.pedale_sinistro = SDL_GAMEPAD_AXIS_LEFT_TRIGGER;
    c.gamepad.pedale_destro = SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
    c.gamepad.pulsanti = {{SDL_GAMEPAD_BUTTON_DPAD_UP, Azione::manetta_piu},
                          {SDL_GAMEPAD_BUTTON_DPAD_DOWN, Azione::manetta_meno},
                          {SDL_GAMEPAD_BUTTON_DPAD_LEFT, Azione::campo_largo},
                          {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, Azione::campo_stretto},
                          {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, Azione::postbruciatore},
                          {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, Azione::lento},
                          {SDL_GAMEPAD_BUTTON_BACK, Azione::orizzonte},
                          {SDL_GAMEPAD_BUTTON_START, Azione::quota},
                          {SDL_GAMEPAD_BUTTON_NORTH, Azione::asservire},
                          {SDL_GAMEPAD_BUTTON_SOUTH, Azione::aggancio},
                          {SDL_GAMEPAD_BUTTON_EAST, Azione::laser},
                          {SDL_GAMEPAD_BUTTON_WEST, Azione::scatto},
                          {SDL_GAMEPAD_BUTTON_LEFT_STICK, Azione::baie},
                          {SDL_GAMEPAD_BUTTON_RIGHT_STICK, Azione::sgancio}};
    return c;
}

Comandi Comandi::carica(const std::string& percorso) {
    toml::table radice;
    try {
        radice = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        errore(percorso, std::string("riga ") + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    Comandi c;
    c.origine = percorso;

    if (const auto* b = radice["brandeggio"].as_table()) {
        auto& r = c.brandeggio;
        r.fondo_scala = (*b)["fondo_scala"].value_or(r.fondo_scala);
        r.lento = (*b)["lento"].value_or(r.lento);
        r.zona_morta = (*b)["zona_morta"].value_or(r.zona_morta);
        r.esponente = (*b)["esponente"].value_or(r.esponente);
        r.passo_campi = (*b)["passo_campi"].value_or(r.passo_campi);
        r.tocco_s = (*b)["tocco_s"].value_or(r.tocco_s);
        if (const auto* rampa = (*b)["rampa"].as_array(); rampa && rampa->size() == 2) {
            r.rampa_inizio = (*rampa)[0].value_or(r.rampa_inizio);
            r.rampa_fine = (*rampa)[1].value_or(r.rampa_fine);
        }
        r.rampa_s = (*b)["rampa_s"].value_or(r.rampa_s);
        r.conteggi_per_campo = (*b)["conteggi_per_campo"].value_or(r.conteggi_per_campo);
        r.inverti_mouse = (*b)["inverti_mouse"].value_or(r.inverti_mouse);
        r.pixel_fondo_scala = (*b)["pixel_fondo_scala"].value_or(r.pixel_fondo_scala);
        if (r.zona_morta < 0.0 || r.zona_morta >= 1.0 || r.conteggi_per_campo <= 0.0 || r.pixel_fondo_scala <= 0.0)
            errore(percorso, "[brandeggio] valori fuori campo (zona_morta 0-1, conteggi e pixel positivi)");
    }
    if (const auto* t = radice["tastiera"].as_table()) c.tastiera = leggi_tasti(percorso, *t, "tastiera");
    if (const auto* d = radice["tastiera_dedicata"].as_array()) {
        for (const auto& n : *d) {
            const auto* t = n.as_table();
            if (!t) continue;
            TastieraDedicata td;
            td.nome = (*t)["nome"].value_or(std::string{});
            if (td.nome.empty()) errore(percorso, "[[tastiera_dedicata]] senza nome");
            if (const auto* tasti = (*t)["tasti"].as_table()) td.mappa = leggi_tasti(percorso, *tasti, "tastiera_dedicata.tasti");
            c.dedicate.push_back(std::move(td));
        }
    }
    if (const auto* j = radice["joystick"].as_array()) {
        for (const auto& n : *j) {
            const auto* t = n.as_table();
            if (!t) continue;
            MappaJoystick m;
            m.nome = (*t)["nome"].value_or(m.nome);
            m.asse_x = (*t)["asse_x"].value_or(m.asse_x);
            m.asse_y = (*t)["asse_y"].value_or(m.asse_y);
            m.inverti_x = (*t)["inverti_x"].value_or(m.inverti_x);
            m.inverti_y = (*t)["inverti_y"].value_or(m.inverti_y);
            m.cappello = (*t)["cappello"].value_or(m.cappello);
            m.asse_rollio = (*t)["asse_rollio"].value_or(m.asse_rollio);
            m.asse_beccheggio = (*t)["asse_beccheggio"].value_or(m.asse_beccheggio);
            m.asse_pedaliera = (*t)["asse_pedaliera"].value_or(m.asse_pedaliera);
            m.asse_manetta = (*t)["asse_manetta"].value_or(m.asse_manetta);
            m.inverti_beccheggio = (*t)["inverti_beccheggio"].value_or(m.inverti_beccheggio);
            m.inverti_pedaliera = (*t)["inverti_pedaliera"].value_or(m.inverti_pedaliera);
            m.inverti_manetta = (*t)["inverti_manetta"].value_or(m.inverti_manetta);
            if (const auto* p = (*t)["pulsanti"].as_table())
                for (const auto& [k, v] : *p) {
                    const std::string s(k.str());
                    if (s.empty() || !std::all_of(s.begin(), s.end(), ::isdigit))
                        errore(percorso, "[joystick.pulsanti] «" + s + "»: serve il numero del pulsante");
                    m.pulsanti[std::stoi(s)] = azione(percorso, v, "[joystick.pulsanti] " + s);
                }
            c.joystick.push_back(std::move(m));
        }
    }
    if (const auto* g = radice["gamepad"].as_table()) {
        auto& m = c.gamepad;
        m.asse_x = asse_gamepad(percorso, *g, "asse_x");
        m.asse_y = asse_gamepad(percorso, *g, "asse_y");
        m.grilletto_lento = asse_gamepad(percorso, *g, "grilletto_lento");
        m.cloche_x = asse_gamepad(percorso, *g, "cloche_x");
        m.cloche_y = asse_gamepad(percorso, *g, "cloche_y");
        m.pedale_sinistro = asse_gamepad(percorso, *g, "pedale_sinistro");
        m.pedale_destro = asse_gamepad(percorso, *g, "pedale_destro");
        m.inverti_x = (*g)["inverti_x"].value_or(m.inverti_x);
        m.inverti_y = (*g)["inverti_y"].value_or(m.inverti_y);
        if (const auto* p = (*g)["pulsanti"].as_table())
            for (const auto& [k, v] : *p) {
                const std::string s(k.str());
                const SDL_GamepadButton b = SDL_GetGamepadButtonFromString(s.c_str());
                if (b == SDL_GAMEPAD_BUTTON_INVALID) errore(percorso, "[gamepad.pulsanti] pulsante sconosciuto «" + s + "»");
                m.pulsanti[b] = azione(percorso, v, "[gamepad.pulsanti] " + s);
            }
    }
    return c;
}

Azione Comandi::azione_tasto(const std::string& nome_tastiera, int scancode) const {
    const std::string n = minuscolo(nome_tastiera);
    for (const auto& d : dedicate)
        if (n.find(minuscolo(d.nome)) != std::string::npos)
            if (const auto it = d.mappa.tasti.find(scancode); it != d.mappa.tasti.end()) return it->second;
    const auto it = tastiera.tasti.find(scancode);
    return it == tastiera.tasti.end() ? Azione::nessuna : it->second;
}

const MappaJoystick* Comandi::per_joystick(const std::string& nome) const {
    const std::string n = minuscolo(nome);
    const MappaJoystick* qualunque = nullptr;
    for (const auto& j : joystick) {
        if (j.nome == "*") { if (!qualunque) qualunque = &j; }
        else if (n.find(minuscolo(j.nome)) != std::string::npos) return &j;
    }
    return qualunque;
}

}  // namespace prizrak
