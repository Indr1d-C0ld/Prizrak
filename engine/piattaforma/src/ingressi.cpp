#include "piattaforma/ingressi.hpp"

#include <cstdlib>
#include <SDL3/SDL.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "piattaforma/finestra.hpp"

namespace prizrak {

namespace {

// spazi dei dispositivi nella mappa delle pressioni
constexpr std::uint64_t TASTIERA = 1ull << 32, JOYSTICK = 2ull << 32, GAMEPAD = 3ull << 32;

std::string maiuscolo(const char* s) {
    std::string r = s ? s : "?";
    for (auto& c : r) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return r.size() > 40 ? r.substr(0, 40) : r;
}

std::string nome_maiuscolo(Azione a) {
    std::string s = nome_azione(a);
    for (auto& c : s) c = c == '_' ? ' ' : static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

bool tastierino(int sc) { return sc >= SDL_SCANCODE_KP_DIVIDE && sc <= SDL_SCANCODE_KP_PERIOD; }

double asse(Sint16 v) { return std::clamp(static_cast<double>(v) / 32767.0, -1.0, 1.0); }

}  // namespace

Ingressi::Ingressi(Finestra& f, Comandi comandi) : f_(f), comandi_(std::move(comandi)) {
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
    // ciò che il dispositivo teneva si rilascia
    for (auto it = pressioni_.begin(); it != pressioni_.end();) {
        if ((it->first.first & 0xffffffffull) == id && (it->first.first >> 32) >= 2) {
            rilascia(it->second);
            it = pressioni_.erase(it);
        } else {
            ++it;
        }
    }
}

void Ingressi::premi(Azione a, const std::string& da, EventiFotogramma& ev) {
    if (a == Azione::nessuna) return;
    const auto i = static_cast<std::size_t>(a);
    if (a == Azione::grilletto && tenute_[i] == 0) grilletto_da_ = SDL_GetTicksNS();
    ++tenute_[i];
    premute_[i] = true;
    ultimo_comando_ = nome_maiuscolo(a) + " · DA " + da;
    if (a == Azione::esci) ev.indietro = true;
    if (a == Azione::istantanea) ev.istantanea = true;
    if (a == Azione::uscita_schermo) ev.cambia_uscita = true;
    if (a == Azione::musica) ev.cambia_musica = true;
    if (a == Azione::vista_banco) ev.scena = 1;
    if (a == Azione::vista_frontale || a == Azione::vista_alta || a == Azione::vista_carta || a == Azione::vista_sensore ||
        a == Azione::vista_pannello || a == Azione::vista_console_sinistra || a == Azione::vista_console_destra ||
        a == Azione::vista_fianco_sinistro || a == Azione::vista_fianco_destro ||
        a == Azione::vista_esterna)
        ev.scena = 2;   // dal banco si torna al volo, nella vista scelta
}

void Ingressi::rilascia(Azione a) {
    auto& n = tenute_[static_cast<std::size_t>(a)];
    if (n > 0) --n;
}

bool Ingressi::attiva(Azione a) const {
    const auto i = static_cast<std::size_t>(a);
    return tenute_[i] > 0 || premute_[i];
}

Puntatore Ingressi::puntatore() const {
    if (sfera_ || leva_ || trascina_) return {};
    const std::uint64_t ora = SDL_GetTicksNS();
    return {punt_x_, punt_y_, ora > punt_t_ ? static_cast<double>(ora - punt_t_) * 1e-9 : 0.0};
}

void Ingressi::scrittura(bool si) {
    if (si == scrittura_) return;
    scrittura_ = si;
    scritto_.clear();
    if (si) SDL_StartTextInput(f_.sdl());
    else SDL_StopTextInput(f_.sdl());
}

EventiFotogramma Ingressi::raccogli() {
    EventiFotogramma ev;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
            case SDL_EVENT_QUIT: ev.esci = true; break;
            case SDL_EVENT_KEY_DOWN: {
                if (scrittura_) {
                    // i tasti che scrivono arrivano come testo; qui solo quelli che muovono, anche ripetuti
                    switch (e.key.scancode) {
                        case SDL_SCANCODE_BACKSPACE: scritto_ += '\b'; break;
                        case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: scritto_ += '\n'; break;
                        case SDL_SCANCODE_ESCAPE: scritto_ += '\x1b'; break;
                        case SDL_SCANCODE_UP: scritto_ += '\x01'; break;
                        case SDL_SCANCODE_DOWN: scritto_ += '\x02'; break;
                        default: break;
                    }
                    break;
                }
                if (e.key.repeat) break;
                ev.qualcosa = true;
                const int sc = e.key.scancode;
                if (cattura_) {
                    tasto_catturato_ = sc;
                    break;
                }
                tastiere_viste_.insert(e.key.which);
                if (tastierino(sc)) tastiera_tastierino_ = e.key.which;
                const char* grezzo = SDL_GetKeyboardNameForID(e.key.which);
                const std::string nome = maiuscolo(grezzo);
                Azione a = Azione::nessuna;
                if (SDL_GetModState() & SDL_KMOD_ALT) {
                    // Alt è anche il grilletto del cannone (0.76): mentre si spara la combinazione non vale; premuta in fretta vince lei, e il grilletto si lascia
                    const bool spara = tenute_[static_cast<std::size_t>(Azione::grilletto)] > 0 && SDL_GetTicksNS() - grilletto_da_ > 300'000'000ull;
                    if (!spara) a = comandi_.azione_tasto(grezzo ? grezzo : "", sc | ALT_PIU);
                    if (a != Azione::nessuna)
                        for (auto& [chiave, azione] : pressioni_)
                            if (azione == Azione::grilletto && (chiave.second == SDL_SCANCODE_LALT || chiave.second == SDL_SCANCODE_RALT)) {
                                rilascia(azione);
                                premute_[static_cast<std::size_t>(Azione::grilletto)] = false;
                                azione = Azione::nessuna;
                            }
                }
                if (a == Azione::nessuna) a = comandi_.azione_tasto(grezzo ? grezzo : "", sc);
                pressioni_[{TASTIERA | e.key.which, sc}] = a;
                premi(a, nome.empty() ? "TASTIERA" : nome, ev);
                break;
            }
            case SDL_EVENT_TEXT_INPUT:
                if (scrittura_ && e.text.text) scritto_ += e.text.text;
                break;
            case SDL_EVENT_DROP_FILE:
                if (e.drop.data) ev.file_lasciato = e.drop.data;
                break;
            case SDL_EVENT_KEY_UP:
                if (const auto it = pressioni_.find({TASTIERA | e.key.which, e.key.scancode}); it != pressioni_.end()) {
                    rilascia(it->second);
                    pressioni_.erase(it);
                }
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                ev.qualcosa = true;
                punt_t_ = e.button.timestamp;   // dopo un clic l'aiuto sparisce, e torna se il puntatore resta lì
                int x = 0, y = 0;
                f_.in_tela(e.button.x, e.button.y, x, y);
                const Rettangolo& a = area_sfera_;
                if (x >= 0 && e.button.button == SDL_BUTTON_LEFT) {
                    clic_.push_back({ClicSchermo::Tipo::sinistro, x, y});
                    premuto_ = true, premuto_x_ = x, premuto_y_ = y, tirato_ = false;
                }
                if (e.button.button == SDL_BUTTON_LEFT && x >= a.x && y >= a.y && x < a.x + a.w && y < a.y + a.h) sfera_ = true;
                if (e.button.button == SDL_BUTTON_RIGHT) {
                    // sopra una carta il destro la trascina; altrove è la leva della torretta
                    const Rettangolo& k = area_carta_;
                    if (x >= k.x && y >= k.y && x < k.x + k.w && y < k.y + k.h) trascina_ = true;
                    else leva_ = true;
                    leva_x_ = leva_y_ = 0.0;
                }
                if (sfera_ || leva_ || trascina_) f_.mouse_relativo(true);
                break;
            }
            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (e.button.button == SDL_BUTTON_LEFT) {
                    sfera_ = false;
                    if (premuto_ && tirato_) clic_.push_back({ClicSchermo::Tipo::rilascia, punt_x_, punt_y_});
                    premuto_ = false;
                }
                if (e.button.button == SDL_BUTTON_RIGHT) leva_ = trascina_ = false;
                if (!sfera_ && !leva_ && !trascina_) f_.mouse_relativo(false);
                break;
            case SDL_EVENT_MOUSE_WHEEL: {
                // l'unico modo d'ingrandire: una tacca avanti, sulla zona sotto il puntatore; una indietro torna di un livello. Il rallentamento è
                // per i touchpad e le rotelle fini, che mandano molti eventi per un solo gesto
                if (sfera_ || leva_ || trascina_ || e.wheel.y == 0.0f || e.wheel.timestamp - rotella_t_ < ROTELLA_NS) break;
                int x = 0, y = 0;
                f_.in_tela(e.wheel.mouse_x, e.wheel.mouse_y, x, y);
                if (x < 0) break;
                rotella_t_ = e.wheel.timestamp;
                const bool avanti = (e.wheel.y > 0.0f) == (e.wheel.direction == SDL_MOUSEWHEEL_NORMAL);
                clic_.push_back({avanti ? ClicSchermo::Tipo::ingrandisci : ClicSchermo::Tipo::riduci, x, y});
                break;
            }
            case SDL_EVENT_MOUSE_MOTION:
                f_.in_tela(e.motion.x, e.motion.y, punt_x_, punt_y_);
                punt_t_ = e.motion.timestamp;
                // a sfera: la linea di mira va dove va il mouse (inverti_mouse: si trascina il terreno, al contrario)
                if (sfera_) { mouse_x_ += e.motion.xrel; mouse_y_ -= e.motion.yrel; }
                // col sinistro tenuto, oltre un paio di pixel, è un trascinamento: la scena dice se sotto c'era qualcosa da trascinare. Una sola voce per passo, l'ultima
                else if (premuto_ && punt_x_ >= 0 && (tirato_ || std::abs(punt_x_ - premuto_x_) + std::abs(punt_y_ - premuto_y_) > 2)) {
                    tirato_ = true;
                    if (!clic_.empty() && clic_.back().tipo == ClicSchermo::Tipo::trascina) clic_.back() = {ClicSchermo::Tipo::trascina, punt_x_, punt_y_};
                    else clic_.push_back({ClicSchermo::Tipo::trascina, punt_x_, punt_y_});
                }
                // a leva: lo scarto dal punto di pressione è la deflessione di uno stick
                if (leva_ || trascina_) { leva_x_ += e.motion.xrel; leva_y_ -= e.motion.yrel; }
                if (trascina_) { carta_x_ += e.motion.xrel; carta_y_ += e.motion.yrel; }
                break;
            case SDL_EVENT_JOYSTICK_ADDED: apri_dispositivo(e.jdevice.which); break;
            case SDL_EVENT_JOYSTICK_REMOVED: chiudi_dispositivo(e.jdevice.which); break;
            case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
                if (cattura_) break;   // la pagina guarda i pulsanti da sé
                if (const auto it = joystick_.find(e.jbutton.which); it != joystick_.end()) {
                    if (const MappaJoystick* m = comandi_.per_joystick(SDL_GetJoystickName(it->second))) {
                        const auto p = m->pulsanti.find(e.jbutton.button);
                        const Azione a = p == m->pulsanti.end() ? Azione::nessuna : p->second;
                        pressioni_[{JOYSTICK | e.jbutton.which, e.jbutton.button}] = a;
                        premi(a, maiuscolo(SDL_GetJoystickName(it->second)), ev);
                    }
                }
                break;
            case SDL_EVENT_JOYSTICK_BUTTON_UP:
                if (const auto it = pressioni_.find({JOYSTICK | e.jbutton.which, e.jbutton.button}); it != pressioni_.end()) {
                    rilascia(it->second);
                    pressioni_.erase(it);
                }
                break;
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN: {
                if (cattura_) break;
                const auto p = comandi_.gamepad.pulsanti.find(e.gbutton.button);
                const Azione a = p == comandi_.gamepad.pulsanti.end() ? Azione::nessuna : p->second;
                pressioni_[{GAMEPAD | e.gbutton.which, e.gbutton.button}] = a;
                if (const auto g = gamepad_.find(e.gbutton.which); g != gamepad_.end())
                    premi(a, maiuscolo(SDL_GetGamepadName(g->second)), ev);
                break;
            }
            case SDL_EVENT_GAMEPAD_BUTTON_UP:
                if (const auto it = pressioni_.find({GAMEPAD | e.gbutton.which, e.gbutton.button}); it != pressioni_.end()) {
                    rilascia(it->second);
                    pressioni_.erase(it);
                }
                break;
            default: break;
        }
    }
    return ev;
}

void Ingressi::applica(Comandi c) {
    // quel che è tenuto si rilascia: l'azione di un tasto può essere un'altra
    pressioni_.clear();
    tenute_.fill(0);
    comandi_ = std::move(c);
}

std::vector<StatoDispositivo> Ingressi::dispositivi() const {
    std::vector<StatoDispositivo> r;
    for (const auto& [id, j] : joystick_) {
        StatoDispositivo d;
        d.nome = SDL_GetJoystickName(j);
        for (int a = 0; a < SDL_GetNumJoystickAxes(j); ++a) d.assi.push_back(asse(SDL_GetJoystickAxis(j, a)));
        for (int b = 0; b < SDL_GetNumJoystickButtons(j); ++b) d.pulsanti.push_back(SDL_GetJoystickButton(j, b));
        if (SDL_GetNumJoystickHats(j) > 0) {
            const Uint8 h = SDL_GetJoystickHat(j, 0);
            d.cappello_x = ((h & SDL_HAT_RIGHT) ? 1 : 0) - ((h & SDL_HAT_LEFT) ? 1 : 0);
            d.cappello_y = ((h & SDL_HAT_UP) ? 1 : 0) - ((h & SDL_HAT_DOWN) ? 1 : 0);
        }
        r.push_back(std::move(d));
    }
    return r;
}

ComandiBanco Ingressi::comandi_passo() {
    ComandiBanco c;
    auto& b = c.brandeggio;
    // azioni direzionali (tastiere, pulsanti del joystick e del gamepad)
    const int ax = (attiva(Azione::brandeggio_destra) || attiva(Azione::brandeggio_su_destra) || attiva(Azione::brandeggio_giu_destra)) -
                   (attiva(Azione::brandeggio_sinistra) || attiva(Azione::brandeggio_su_sinistra) || attiva(Azione::brandeggio_giu_sinistra));
    const int ay = (attiva(Azione::brandeggio_su) || attiva(Azione::brandeggio_su_sinistra) || attiva(Azione::brandeggio_su_destra)) -
                   (attiva(Azione::brandeggio_giu) || attiva(Azione::brandeggio_giu_sinistra) || attiva(Azione::brandeggio_giu_destra));
    // cappelli e assi dei joystick secondo la loro mappa
    int hx = 0, hy = 0;
    auto prendi_asse = [&b](double x, double y) {   // vince l'asse più deflesso
        if (std::hypot(x, y) > std::hypot(b.asse_x, b.asse_y)) { b.asse_x = x; b.asse_y = y; }
    };
    for (auto& [id, j] : joystick_) {
        const MappaJoystick* m = comandi_.per_joystick(SDL_GetJoystickName(j));
        if (!m) continue;
        if (m->cappello >= 0 && m->cappello < SDL_GetNumJoystickHats(j)) {
            const Uint8 h = SDL_GetJoystickHat(j, m->cappello);
            hx += ((h & SDL_HAT_RIGHT) ? 1 : 0) - ((h & SDL_HAT_LEFT) ? 1 : 0);
            hy += ((h & SDL_HAT_UP) ? 1 : 0) - ((h & SDL_HAT_DOWN) ? 1 : 0);
        }
        const int na = SDL_GetNumJoystickAxes(j);
        if (m->asse_x >= 0 && m->asse_x < na && m->asse_y >= 0 && m->asse_y < na)
            prendi_asse((m->inverti_x ? -1 : 1) * asse(SDL_GetJoystickAxis(j, m->asse_x)),
                        (m->inverti_y ? -1 : 1) * asse(SDL_GetJoystickAxis(j, m->asse_y)));
    }
    bool lento_pad = false;
    const auto& mg = comandi_.gamepad;
    for (auto& [id, g] : gamepad_) {
        if (mg.asse_x >= 0 && mg.asse_y >= 0)
            prendi_asse((mg.inverti_x ? -1 : 1) * asse(SDL_GetGamepadAxis(g, static_cast<SDL_GamepadAxis>(mg.asse_x))),
                        (mg.inverti_y ? -1 : 1) * asse(SDL_GetGamepadAxis(g, static_cast<SDL_GamepadAxis>(mg.asse_y))));
        if (mg.grilletto_lento >= 0)
            lento_pad = lento_pad || SDL_GetGamepadAxis(g, static_cast<SDL_GamepadAxis>(mg.grilletto_lento)) > 16000;
    }
    b.dir_x = std::clamp(ax + hx, -1, 1);
    b.dir_y = std::clamp(ay + hy, -1, 1);
    b.lento = attiva(Azione::lento) || lento_pad;
    b.mouse_x = mouse_x_;
    b.mouse_y = mouse_y_;
    b.leva = leva_;
    b.leva_x = leva_x_;
    b.leva_y = leva_y_;
    auto fronte = [&](Azione a) { return premute_[static_cast<std::size_t>(a)]; };
    // volo: tasti tenuti e fronti, poi gli assi analogici di joystick e gamepad
    auto& vo = c.volo;
    vo.dir_x = attiva(Azione::cloche_destra) - attiva(Azione::cloche_sinistra);
    vo.dir_y = attiva(Azione::cloche_indietro) - attiva(Azione::cloche_avanti);
    vo.pedale = attiva(Azione::pedale_destro) - attiva(Azione::pedale_sinistro);
    vo.manetta_dir = attiva(Azione::manetta_piu) - attiva(Azione::manetta_meno);
    vo.postbruciatore = fronte(Azione::postbruciatore);
    vo.orizzonte = fronte(Azione::orizzonte);
    vo.quota = fronte(Azione::quota);
    vo.riparti = fronte(Azione::riparti);
    auto zona = [](double v) { return std::abs(v) < 0.02 ? 0.0 : v; };
    // zona morta e curva di un asse di volo, come per il brandeggio: dopo la zona si riparte da zero, e il fondo corsa resta il fondo corsa
    const auto curva = [](double v, double z, double e) {
        const double m = std::abs(v);
        if (m <= z) return 0.0;
        return std::copysign(std::pow(std::min((m - z) / std::max(1.0 - z, 1e-6), 1.0), e), v);
    };
    for (auto& [id, j] : joystick_) {
        const MappaJoystick* m = comandi_.per_joystick(SDL_GetJoystickName(j));
        if (!m) continue;
        const int na = SDL_GetNumJoystickAxes(j);
        auto ha = [na](int k) { return k >= 0 && k < na; };
        if (!vo.cloche_analogica && ha(m->asse_rollio) && ha(m->asse_beccheggio)) {
            vo.cloche_analogica = true;
            vo.cloche_x = curva((m->inverti_rollio ? -1 : 1) * asse(SDL_GetJoystickAxis(j, m->asse_rollio)), m->zona_cloche, m->curva_cloche);
            vo.cloche_y = curva((m->inverti_beccheggio ? -1 : 1) * asse(SDL_GetJoystickAxis(j, m->asse_beccheggio)), m->zona_cloche, m->curva_cloche);
        }
        if (!vo.pedaliera_analogica && ha(m->asse_pedaliera)) {
            vo.pedaliera_analogica = true;
            vo.pedaliera = curva((m->inverti_pedaliera ? -1 : 1) * asse(SDL_GetJoystickAxis(j, m->asse_pedaliera)), m->zona_pedaliera, m->curva_pedaliera);
        }
        if (!vo.manetta_analogica && ha(m->asse_manetta)) {
            const double leva = ((m->inverti_manetta ? -1 : 1) * asse(SDL_GetJoystickAxis(j, m->asse_manetta)) + 1.0) / 2.0;
            const auto ultima = manetta_ultima_.find(id);
            if (ultima == manetta_ultima_.end()) {
                manetta_ultima_[id] = leva;   // la prima lettura: finché non si muove comanda chi comandava
            } else if (std::abs(leva - ultima->second) > 0.004) {
                ultima->second = leva;
                vo.manetta_analogica = true;
                vo.manetta = leva;
            }
        }
    }
    for (auto& [id, g] : gamepad_) {
        if (!vo.cloche_analogica && mg.cloche_x >= 0 && mg.cloche_y >= 0) {
            vo.cloche_analogica = true;
            vo.cloche_x = zona(asse(SDL_GetGamepadAxis(g, static_cast<SDL_GamepadAxis>(mg.cloche_x))));
            vo.cloche_y = zona(asse(SDL_GetGamepadAxis(g, static_cast<SDL_GamepadAxis>(mg.cloche_y))));
        }
        if (!vo.pedaliera_analogica && mg.pedale_sinistro >= 0 && mg.pedale_destro >= 0) {
            vo.pedaliera_analogica = true;
            vo.pedaliera = zona(asse(SDL_GetGamepadAxis(g, static_cast<SDL_GamepadAxis>(mg.pedale_destro))) -
                                asse(SDL_GetGamepadAxis(g, static_cast<SDL_GamepadAxis>(mg.pedale_sinistro))));
        }
    }
    c.campo_stretto = fronte(Azione::campo_stretto);
    c.campo_largo = fronte(Azione::campo_largo);
    c.campo_ciclo = fronte(Azione::campo_ciclo);
    c.asservire = fronte(Azione::asservire);
    // F4 in volo aggancia; nel replay, dove i comandi vengono dal nastro, è la vista divina
    c.aggancio = fronte(Azione::aggancio) || fronte(Azione::vista_divina);
    c.torretta = fronte(Azione::torretta);
    c.bersaglio = fronte(Azione::bersaglio_dopo) ? 1 : fronte(Azione::bersaglio_prima) ? -1 : 0;
    c.bersaglio_vai = fronte(Azione::bersaglio_vai);
    c.segna_punto = fronte(Azione::segna_punto);
    // viste del cockpit (gli id del telaio, data/cockpit/prizrak.toml)
    static constexpr std::pair<Azione, const char*> VISTE[] = {
        {Azione::vista_frontale, "frontale"}, {Azione::vista_alta, "alta"}, {Azione::vista_carta, "carta"},
        {Azione::vista_sensore, "sensore"}, {Azione::vista_pannello, "basso"}, {Azione::vista_console_sinistra, "console_s"},
        {Azione::vista_console_destra, "console_d"}, {Azione::vista_fianco_sinistro, "fianco_s"}, {Azione::vista_fianco_destro, "fianco_d"}, {Azione::vista_esterna, "esterna"}, {Azione::vista_divina, "divina"}};
    for (const auto& [a, id] : VISTE)
        if (fronte(a)) c.vista = id;
    c.togli_punto = fronte(Azione::togli_punto);
    c.pagina_stato = fronte(Azione::pagina_stato);
    c.canale = fronte(Azione::canale);
    c.sportello = fronte(Azione::sportello);
    c.carrello = fronte(Azione::carrello);
    c.flap_giu = fronte(Azione::flap_giu);
    c.flap_su = fronte(Azione::flap_su);
    c.carrello_emergenza = fronte(Azione::carrello_emergenza);
    c.aerofreno = attiva(Azione::aerofreno);
    c.autentica = fronte(Azione::autentica);
    c.blocco_appunti = fronte(Azione::blocco_appunti);
    c.visiera = fronte(Azione::visiera);
    c.freni = attiva(Azione::freni);
    c.freno_fermo = fronte(Azione::freno_fermo);
    c.paracadute = fronte(Azione::paracadute);
    c.guida_atterraggio = fronte(Azione::guida_atterraggio);
    c.scarico = fronte(Azione::scarico);
    c.eiezione = fronte(Azione::eiezione);
    c.getto = fronte(Azione::getto);
    c.contromisure = fronte(Azione::contromisure);
    c.sonda = fronte(Azione::sonda);
    c.scatto = attiva(Azione::scatto);   // 1.1.0: tenuto, come il grilletto: uno scatto alla pressione, uno al secondo finché si tiene
    c.grilletto = attiva(Azione::grilletto);
    c.primo_scatto = attiva(Azione::primo_scatto);
    c.grilletto_arma = attiva(Azione::grilletto_arma);
    c.modo_vicino = fronte(Azione::modo_vicino);
    c.griglia = fronte(Azione::griglia);
    c.iff = fronte(Azione::iff);
    c.luce_cabina = fronte(Azione::luce_cabina);
    c.aiuti = fronte(Azione::aiuti);
    c.opzioni = fronte(Azione::opzioni);
    c.pausa = fronte(Azione::pausa);
    c.sau_fuori = fronte(Azione::autopilota_fuori);
    c.baie = fronte(Azione::baie);
    c.laser = fronte(Azione::laser);
    c.sgancio = fronte(Azione::sgancio);
    c.conferma = fronte(Azione::conferma);
    c.fine_missione = fronte(Azione::fine_missione);
    c.mfd_attivo = fronte(Azione::mfd_attivo);
    c.ingrandisci = fronte(Azione::ingrandisci);
    c.indietro = fronte(Azione::esci);
    for (int i = 0; i < 10; ++i)
        if (fronte(static_cast<Azione>(static_cast<int>(Azione::mfd_tasto_1) + i))) c.mfd_tasto = i;
    if (!clic_.empty()) {
        c.clic = clic_.front();
        clic_.pop_front();
    }

    if (ax || ay) ultima_sorgente_ = "TASTI O PULSANTI";
    else if (hx || hy) ultima_sorgente_ = "CAPPELLO";
    else if (std::hypot(b.asse_x, b.asse_y) > comandi_.brandeggio.zona_morta) ultima_sorgente_ = "ASSE ANALOGICO";
    else if (mouse_x_ != 0.0 || mouse_y_ != 0.0) ultima_sorgente_ = "MOUSE A SFERA";
    else if (leva_ && (leva_x_ != 0.0 || leva_y_ != 0.0)) ultima_sorgente_ = "MOUSE A LEVA";

    // consumati dal primo passo
    premute_.fill(false);
    mouse_x_ = mouse_y_ = 0.0;
    // la carta trascinata: pixel interi, il resto al passo dopo
    c.carta_dx = static_cast<int>(carta_x_);
    c.carta_dy = static_cast<int>(carta_y_);
    carta_x_ -= c.carta_dx;
    carta_y_ -= c.carta_dy;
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
    char b[200];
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
            std::snprintf(b, sizeof b, " %d:%+.2f", a, asse(SDL_GetJoystickAxis(j, a)));
            s += b;
        }
        r.push_back(s);
    }
    if (gamepad_.empty() && joystick_.empty()) r.push_back("NESSUN JOYSTICK O GAMEPAD");
    r.push_back("SORGENTE DEL BRANDEGGIO: " + ultima_sorgente_ + (sfera_ ? " · SFERA TENUTA" : "") + (leva_ ? " · LEVA TENUTA" : ""));
    r.push_back("ULTIMO COMANDO: " + ultimo_comando_);
    std::string origine = comandi_.origine;
    if (const auto p = origine.find("data/"); p != std::string::npos) origine = origine.substr(p);
    r.push_back("COMANDI: " + maiuscolo(origine.c_str()) + " · MOUSE: SINISTRO SULL'IMMAGINE A SFERA, DESTRO TENUTO A LEVA, ROTELLA INGRANDISCE");
    return r;
}

}  // namespace prizrak
