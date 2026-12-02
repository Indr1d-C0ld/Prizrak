#include "piattaforma/comandi.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

namespace prizrak {

namespace {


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
        const bool con_alt = nome.rfind("Alt+", 0) == 0;
        const SDL_Scancode sc = SDL_GetScancodeFromName(con_alt ? nome.c_str() + 4 : nome.c_str());
        if (sc == SDL_SCANCODE_UNKNOWN) errore(percorso, "[" + sezione + "] tasto sconosciuto «" + nome + "»");
        m.tasti[sc | (con_alt ? ALT_PIU : 0)] = azione(percorso, valore, "[" + sezione + "] " + nome);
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
        {SDL_SCANCODE_F10, Azione::uscita_schermo}, {static_cast<SDL_Scancode>(SDL_SCANCODE_M | ALT_PIU), Azione::musica}, {SDL_SCANCODE_F12, Azione::istantanea},
        {SDL_SCANCODE_ESCAPE, Azione::esci}, {SDL_SCANCODE_F1, Azione::vista_frontale}, {SDL_SCANCODE_F2, Azione::vista_alta},
        {SDL_SCANCODE_F3, Azione::vista_carta}, {SDL_SCANCODE_F6, Azione::vista_sensore}, {SDL_SCANCODE_F7, Azione::vista_pannello},
        {SDL_SCANCODE_F8, Azione::vista_console_sinistra}, {SDL_SCANCODE_F9, Azione::vista_console_destra},
        {SDL_SCANCODE_LEFTBRACKET, Azione::vista_fianco_sinistro}, {SDL_SCANCODE_RIGHTBRACKET, Azione::vista_fianco_destro},
        {SDL_SCANCODE_F11, Azione::vista_banco}, {SDL_SCANCODE_B, Azione::baie}, {SDL_SCANCODE_SPACE, Azione::sgancio},
        {SDL_SCANCODE_L, Azione::laser}, {SDL_SCANCODE_RETURN, Azione::conferma}, {SDL_SCANCODE_E, Azione::fine_missione},
        {SDL_SCANCODE_C, Azione::carrello}, {SDL_SCANCODE_X, Azione::flap_giu}, {SDL_SCANCODE_Y, Azione::flap_su}, {SDL_SCANCODE_W, Azione::aerofreno},
        {SDL_SCANCODE_D, Azione::autentica}, {SDL_SCANCODE_V, Azione::blocco_appunti}, {SDL_SCANCODE_F, Azione::visiera}, {SDL_SCANCODE_BACKSPACE, Azione::freni}, {SDL_SCANCODE_END, Azione::freno_fermo}, {SDL_SCANCODE_HOME, Azione::paracadute}, {SDL_SCANCODE_SEMICOLON, Azione::guida_atterraggio}, {SDL_SCANCODE_APOSTROPHE, Azione::scarico}, {SDL_SCANCODE_RCTRL, Azione::eiezione}, {static_cast<SDL_Scancode>(SDL_SCANCODE_B | ALT_PIU), Azione::getto}, {static_cast<SDL_Scancode>(SDL_SCANCODE_S | ALT_PIU), Azione::sonda},
        {SDL_SCANCODE_LALT, Azione::grilletto}, {SDL_SCANCODE_LCTRL, Azione::primo_scatto}, {SDL_SCANCODE_GRAVE, Azione::modo_vicino}, {SDL_SCANCODE_BACKSLASH, Azione::griglia}, {SDL_SCANCODE_SLASH, Azione::iff}, {SDL_SCANCODE_CAPSLOCK, Azione::contromisure},
        {SDL_SCANCODE_F4, Azione::vista_divina}, {SDL_SCANCODE_S, Azione::pagina_stato}, {SDL_SCANCODE_J, Azione::luce_cabina}, {SDL_SCANCODE_I, Azione::aiuti}, {SDL_SCANCODE_O, Azione::opzioni}, {SDL_SCANCODE_P, Azione::pausa}, {SDL_SCANCODE_U, Azione::sportello}, {SDL_SCANCODE_DELETE, Azione::togli_punto}, {SDL_SCANCODE_F5, Azione::vista_esterna}, {SDL_SCANCODE_M, Azione::mfd_attivo}, {SDL_SCANCODE_G, Azione::ingrandisci},
        {SDL_SCANCODE_1, Azione::mfd_tasto_1}, {SDL_SCANCODE_2, Azione::mfd_tasto_2}, {SDL_SCANCODE_3, Azione::mfd_tasto_3},
        {SDL_SCANCODE_4, Azione::mfd_tasto_4}, {SDL_SCANCODE_5, Azione::mfd_tasto_5}, {SDL_SCANCODE_6, Azione::mfd_tasto_6},
        {SDL_SCANCODE_7, Azione::mfd_tasto_7}, {SDL_SCANCODE_8, Azione::mfd_tasto_8}, {SDL_SCANCODE_9, Azione::mfd_tasto_9},
        {SDL_SCANCODE_0, Azione::mfd_tasto_10}};
    for (const auto& [sc, a] : tasti) c.tastiera.tasti[sc] = a;
    // il TCA Sidestick Airbus: lo stesso blocco del file
    MappaJoystick tca;
    tca.nome = "T.A320";
    tca.asse_pedaliera = 2, tca.asse_manetta = 3, tca.inverti_manetta = true, tca.cappello = 0;
    tca.zona_cloche = 0.02, tca.curva_cloche = 1.5, tca.zona_pedaliera = 0.06, tca.curva_pedaliera = 1.5;
    tca.pulsanti = {{0, Azione::grilletto_arma}, {3, Azione::autopilota_fuori}, {2, Azione::aggancio}, {1, Azione::laser}, {10, Azione::baie}, {11, Azione::torretta}, {12, Azione::asservire}, {15, Azione::campo_ciclo},
                    {14, Azione::canale}, {13, Azione::lento}, {6, Azione::postbruciatore}, {5, Azione::orizzonte}, {4, Azione::quota}, {7, Azione::mfd_attivo}, {8, Azione::bersaglio_dopo}, {9, Azione::pausa}};
    c.joystick.push_back(std::move(tca));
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
                          {SDL_GAMEPAD_BUTTON_RIGHT_STICK, Azione::grilletto_arma}};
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
            m.inverti_rollio = (*t)["inverti_rollio"].value_or(m.inverti_rollio);
            m.inverti_beccheggio = (*t)["inverti_beccheggio"].value_or(m.inverti_beccheggio);
            m.zona_cloche = (*t)["zona_cloche"].value_or(m.zona_cloche);
            m.curva_cloche = (*t)["curva_cloche"].value_or(m.curva_cloche);
            m.zona_pedaliera = (*t)["zona_pedaliera"].value_or(m.zona_pedaliera);
            m.curva_pedaliera = (*t)["curva_pedaliera"].value_or(m.curva_pedaliera);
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

void Comandi::scrivi(const std::string& percorso) const {
    const std::filesystem::path p(percorso);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());
    std::ofstream f(percorso);
    if (!f) throw std::runtime_error(percorso + ": non si può scrivere");
    const auto si_no = [](bool v) { return v ? "true" : "false"; };
    const RegolazioniBrandeggio& b = brandeggio;
    f << "# Copia personale dei comandi, scritta dalla pagina delle opzioni. Stesso formato di data/comandi/comandi.toml\n\n[brandeggio]\n"
      << "fondo_scala = " << b.fondo_scala << "\nlento = " << b.lento << "\nzona_morta = " << b.zona_morta << "\nesponente = " << b.esponente << "\npasso_campi = " << b.passo_campi
      << "\ntocco_s = " << b.tocco_s << "\nrampa = [" << b.rampa_inizio << ", " << b.rampa_fine << "]\nrampa_s = " << b.rampa_s << "\nconteggi_per_campo = " << b.conteggi_per_campo
      << "\ninverti_mouse = " << si_no(b.inverti_mouse) << "\npixel_fondo_scala = " << b.pixel_fondo_scala << "\n\n[tastiera]\n";
    const auto tasti_in_ordine = [](const MappaTasti& m) { return std::map<int, Azione>(m.tasti.begin(), m.tasti.end()); };
    const auto nome = [](int sc) {
        std::string q = SDL_GetScancodeName(static_cast<SDL_Scancode>(sc & ~ALT_PIU));
        if (sc & ALT_PIU) q = "Alt+" + q;
        return "\"" + std::string(q == "\"" ? "\\\"" : q == "\\" ? "\\\\" : q) + "\"";
    };
    for (const auto& [sc, a] : tasti_in_ordine(tastiera)) f << nome(sc) << " = \"" << nome_azione(a) << "\"\n";
    for (const auto& d : dedicate) {
        f << "\n[[tastiera_dedicata]]\nnome = \"" << d.nome << "\"\n[tastiera_dedicata.tasti]\n";
        for (const auto& [sc, a] : tasti_in_ordine(d.mappa)) f << nome(sc) << " = \"" << nome_azione(a) << "\"\n";
    }
    for (const auto& j : joystick) {
        f << "\n[[joystick]]\nnome = \"" << j.nome << "\"\nasse_rollio = " << j.asse_rollio << "\ninverti_rollio = " << si_no(j.inverti_rollio) << "\nasse_beccheggio = " << j.asse_beccheggio
          << "\ninverti_beccheggio = " << si_no(j.inverti_beccheggio) << "\nasse_pedaliera = " << j.asse_pedaliera << "\ninverti_pedaliera = " << si_no(j.inverti_pedaliera)
          << "\nasse_manetta = " << j.asse_manetta << "\ninverti_manetta = " << si_no(j.inverti_manetta) << "\nasse_x = " << j.asse_x << "\ninverti_x = " << si_no(j.inverti_x) << "\nasse_y = " << j.asse_y
          << "\ninverti_y = " << si_no(j.inverti_y) << "\ncappello = " << j.cappello << "\nzona_cloche = " << j.zona_cloche << "\ncurva_cloche = " << j.curva_cloche
          << "\nzona_pedaliera = " << j.zona_pedaliera << "\ncurva_pedaliera = " << j.curva_pedaliera << "\n[joystick.pulsanti]\n";
        for (const auto& [n, a] : j.pulsanti) f << "\"" << n << "\" = \"" << nome_azione(a) << "\"\n";
    }
    const auto asse = [](int a) { return a < 0 ? "" : SDL_GetGamepadStringForAxis(static_cast<SDL_GamepadAxis>(a)); };
    const auto riga = [&](const char* k, int a) {
        if (a >= 0) f << k << " = \"" << asse(a) << "\"\n";
    };
    f << "\n[gamepad]\n";
    riga("cloche_x", gamepad.cloche_x), riga("cloche_y", gamepad.cloche_y), riga("pedale_sinistro", gamepad.pedale_sinistro), riga("pedale_destro", gamepad.pedale_destro);
    riga("asse_x", gamepad.asse_x), riga("asse_y", gamepad.asse_y), riga("grilletto_lento", gamepad.grilletto_lento);
    f << "inverti_x = " << si_no(gamepad.inverti_x) << "\ninverti_y = " << si_no(gamepad.inverti_y) << "\n[gamepad.pulsanti]\n";
    for (const auto& [n, a] : gamepad.pulsanti) f << "\"" << SDL_GetGamepadStringForButton(static_cast<SDL_GamepadButton>(n)) << "\" = \"" << nome_azione(a) << "\"\n";
}

}  // namespace prizrak
