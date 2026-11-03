#include "piattaforma/ingressi.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "piattaforma/finestra.hpp"

namespace prizrak {

namespace {

// L'immagine del sensore nel banco di prova (app/banco_prova.cpp): il mouse a sfera parte solo da lì
constexpr int SX = 16, SY = 36, SW = 416, SH = 312;

std::string maiuscolo(const char* s) {
    std::string r = s ? s : "?";
    for (auto& c : r) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return r.size() > 40 ? r.substr(0, 40) : r;
}

bool tastierino(int sc) { return sc >= SDL_SCANCODE_KP_DIVIDE && sc <= SDL_SCANCODE_KP_PERIOD; }

double asse(Sint16 v) { return std::clamp(static_cast<double>(v) / 32767.0, -1.0, 1.0); }

}  // namespace

Ingressi::Ingressi(Finestra& f) : f_(f) {
    int n = 0;
    if (SDL_JoystickID* ids = SDL_GetJoysticks(&n)) {
        for (int i = 0; i < n; ++i) apri_dispositivo(ids[i]);
        SDL_free(ids);
    }
}

Ingressi::~Ingressi() {
    for (auto& [id, g] : gamepad_) SDL_CloseGamepad(g);
    for (auto& [id, j] : joystick_) SDL_CloseJoystick(j);
}

void Ingressi::apri_dispositivo(std::uint32_t id) {
    if (gamepad_.contains(id) || joystick_.contains(id)) return;
    if (SDL_IsGamepad(id)) {
        if (SDL_Gamepad* g = SDL_OpenGamepad(id)) gamepad_[id] = g;
    } else if (SDL_Joystick* j = SDL_OpenJoystick(id)) {
        joystick_[id] = j;
    }
}

void Ingressi::chiudi_dispositivo(std::uint32_t id) {
    if (auto it = gamepad_.find(id); it != gamepad_.end()) { SDL_CloseGamepad(it->second); gamepad_.erase(it); }
    if (auto it = joystick_.find(id); it != joystick_.end()) { SDL_CloseJoystick(it->second); joystick_.erase(it); }
}

EventiFotogramma Ingressi::raccogli() {
    EventiFotogramma ev;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
            case SDL_EVENT_QUIT: ev.esci = true; break;
            case SDL_EVENT_KEY_DOWN: {
                if (e.key.repeat) break;
                const int sc = e.key.scancode;
                tenuti_.insert(sc);
                premuti_.insert(sc);
                tastiere_viste_.insert(e.key.which);
                if (tastierino(sc)) tastiera_tastierino_ = e.key.which;
                switch (sc) {
                    case SDL_SCANCODE_ESCAPE: ev.esci = true; break;
                    case SDL_SCANCODE_F12: ev.istantanea = true; break;
                    case SDL_SCANCODE_F10: ev.cambia_uscita = true; break;
                    case SDL_SCANCODE_KP_PLUS: campo_stretto_ = true; break;
                    case SDL_SCANCODE_KP_MINUS: campo_largo_ = true; break;
                    case SDL_SCANCODE_Z: campo_ciclo_ = true; break;
                    case SDL_SCANCODE_KP_PERIOD:
                    case SDL_SCANCODE_A: asservire_ = true; break;
                    default: break;
                }
                break;
            }
            case SDL_EVENT_KEY_UP: tenuti_.erase(e.key.scancode); break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                int x = 0, y = 0;
                f_.in_tela(e.button.x, e.button.y, x, y);
                if (e.button.button == SDL_BUTTON_LEFT && x >= SX && y >= SY && x < SX + SW && y < SY + SH) sfera_ = true;
                if (e.button.button == SDL_BUTTON_RIGHT) {
                    leva_ = true;
                    leva_x_ = leva_y_ = 0.0;
                }
                if (sfera_ || leva_) f_.mouse_relativo(true);
                break;
            }
            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (e.button.button == SDL_BUTTON_LEFT) sfera_ = false;
                if (e.button.button == SDL_BUTTON_RIGHT) leva_ = false;
                if (!sfera_ && !leva_) f_.mouse_relativo(false);
                break;
            case SDL_EVENT_MOUSE_MOTION:
                // a sfera: si afferra il terreno e lo si trascina (la linea di mira va al contrario del mouse)
                if (sfera_) { mouse_x_ -= e.motion.xrel; mouse_y_ += e.motion.yrel; }
                // a leva: lo scarto dal punto di pressione è la deflessione di uno stick
                if (leva_) { leva_x_ += e.motion.xrel; leva_y_ -= e.motion.yrel; }
                break;
            case SDL_EVENT_JOYSTICK_ADDED: apri_dispositivo(e.jdevice.which); break;
            case SDL_EVENT_JOYSTICK_REMOVED: chiudi_dispositivo(e.jdevice.which); break;
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                if (e.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) campo_stretto_ = true;
                if (e.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) campo_largo_ = true;
                if (e.gbutton.button == SDL_GAMEPAD_BUTTON_NORTH) asservire_ = true;
                break;
            default: break;
        }
    }
    return ev;
}

ComandiBanco Ingressi::comandi_passo() {
    ComandiBanco c;
    auto t = [&](SDL_Scancode s) { return tenuti_.contains(s) || premuti_.contains(s); };
    // tastierino (per posizione, con num lock acceso o spento) e frecce della tastiera
    const int kx = (t(SDL_SCANCODE_KP_6) || t(SDL_SCANCODE_KP_9) || t(SDL_SCANCODE_KP_3)) -
                   (t(SDL_SCANCODE_KP_4) || t(SDL_SCANCODE_KP_7) || t(SDL_SCANCODE_KP_1));
    const int ky = (t(SDL_SCANCODE_KP_8) || t(SDL_SCANCODE_KP_7) || t(SDL_SCANCODE_KP_9)) -
                   (t(SDL_SCANCODE_KP_2) || t(SDL_SCANCODE_KP_1) || t(SDL_SCANCODE_KP_3));
    const int fx = t(SDL_SCANCODE_RIGHT) - t(SDL_SCANCODE_LEFT), fy = t(SDL_SCANCODE_UP) - t(SDL_SCANCODE_DOWN);
    // cappello del joystick e croce del gamepad
    int hx = 0, hy = 0;
    for (auto& [id, j] : joystick_) {
        if (SDL_GetNumJoystickHats(j) < 1) continue;
        const Uint8 h = SDL_GetJoystickHat(j, 0);
        hx += ((h & SDL_HAT_RIGHT) ? 1 : 0) - ((h & SDL_HAT_LEFT) ? 1 : 0);
        hy += ((h & SDL_HAT_UP) ? 1 : 0) - ((h & SDL_HAT_DOWN) ? 1 : 0);
    }
    bool lento_pad = false;
    for (auto& [id, g] : gamepad_) {
        hx += SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) - SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
        hy += SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP) - SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
        // levetta destra: l'asse analogico (la prima che si muove)
        const double ax = asse(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTX));
        const double ay = -asse(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTY));
        if (std::hypot(ax, ay) > std::hypot(c.brandeggio.asse_x, c.brandeggio.asse_y)) {
            c.brandeggio.asse_x = ax;
            c.brandeggio.asse_y = ay;
        }
        lento_pad = lento_pad || SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000;
    }
    c.brandeggio.dir_x = std::clamp(kx + fx + hx, -1, 1);
    c.brandeggio.dir_y = std::clamp(ky + fy + hy, -1, 1);
    c.brandeggio.lento = t(SDL_SCANCODE_KP_0) || t(SDL_SCANCODE_LSHIFT) || t(SDL_SCANCODE_RSHIFT) || lento_pad;
    c.brandeggio.mouse_x = mouse_x_;
    c.brandeggio.mouse_y = mouse_y_;
    c.brandeggio.leva = leva_;
    c.brandeggio.leva_x = leva_x_;
    c.brandeggio.leva_y = leva_y_;
    c.campo_stretto = campo_stretto_;
    c.campo_largo = campo_largo_;
    c.campo_ciclo = campo_ciclo_;
    c.asservire = asservire_;

    if (kx || ky) ultima_sorgente_ = "TASTIERINO";
    else if (fx || fy) ultima_sorgente_ = "FRECCE";
    else if (hx || hy) ultima_sorgente_ = "CAPPELLO O CROCE";
    else if (std::hypot(c.brandeggio.asse_x, c.brandeggio.asse_y) > 0.06) ultima_sorgente_ = "LEVETTA ANALOGICA";
    else if (mouse_x_ != 0.0 || mouse_y_ != 0.0) ultima_sorgente_ = "MOUSE A SFERA";
    else if (leva_ && (leva_x_ != 0.0 || leva_y_ != 0.0)) ultima_sorgente_ = "MOUSE A LEVA";

    // consumati dal primo passo
    premuti_.clear();
    mouse_x_ = mouse_y_ = 0.0;
    campo_stretto_ = campo_largo_ = campo_ciclo_ = asservire_ = false;
    return c;
}

std::vector<std::string> Ingressi::diagnostica() const {
    std::vector<std::string> r;
    int n = 0;
    std::string tastiere;
    if (SDL_KeyboardID* ids = SDL_GetKeyboards(&n)) {
        for (int i = 0; i < n; ++i) tastiere += (i ? " · " : " ") + maiuscolo(SDL_GetKeyboardNameForID(ids[i]));
        SDL_free(ids);
    }
    r.push_back("TASTIERE VISTE DAL SISTEMA: " + std::to_string(n) + " —" + tastiere);
    char b[160];
    std::snprintf(b, sizeof b, "TASTIERINO DALLA TASTIERA: %s (ID %u) · TASTIERE CHE HANNO SCRITTO: %zu",
                  tastiera_tastierino_ ? maiuscolo(SDL_GetKeyboardNameForID(tastiera_tastierino_)).c_str() : "—",
                  static_cast<unsigned>(tastiera_tastierino_), tastiere_viste_.size());
    r.push_back(b);
    for (const auto& [id, g] : gamepad_) {
        std::snprintf(b, sizeof b, "GAMEPAD: %s · LEVETTA DESTRA %+.2f %+.2f", maiuscolo(SDL_GetGamepadName(g)).c_str(),
                      asse(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTX)), -asse(SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTY)));
        r.push_back(b);
    }
    for (const auto& [id, j] : joystick_) {
        std::string s = "JOYSTICK: " + maiuscolo(SDL_GetJoystickName(j)) + " · ASSI";
        for (int a = 0; a < std::min(SDL_GetNumJoystickAxes(j), 8); ++a) {
            std::snprintf(b, sizeof b, " %+.2f", asse(SDL_GetJoystickAxis(j, a)));
            s += b;
        }
        r.push_back(s);
    }
    if (gamepad_.empty() && joystick_.empty()) r.push_back("NESSUN JOYSTICK O GAMEPAD");
    r.push_back("SORGENTE DEL BRANDEGGIO: " + ultima_sorgente_ + (sfera_ ? " · SFERA TENUTA" : "") + (leva_ ? " · LEVA TENUTA" : ""));
    r.push_back("TASTIERINO: FRECCE E DIAGONALI · 5 AGGANCIO · +/− CAMPO · 0 LENTO · . ASSERVIRE · TASTIERA: FRECCE, Z, A");
    r.push_back("MOUSE: SINISTRO SULL'IMMAGINE A SFERA, DESTRO A LEVA · F10 USCITA · F12 ISTANTANEA · ESC ESCE");
    return r;
}

}  // namespace prizrak
