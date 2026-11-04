#include <SDL3/SDL.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "doctest.h"
#include "piattaforma/comandi.hpp"
#include "piattaforma/finestra.hpp"
#include "piattaforma/ingressi.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;

std::string file_provvisorio(const std::string& testo) {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prova_comandi.toml";
    std::ofstream(p) << testo;
    return p.string();
}
}  // namespace

TEST_CASE("comandi: il file distribuito coincide con i predefiniti") {
    const auto f = Comandi::carica(DATI + "/comandi/comandi.toml");
    const auto p = Comandi::predefiniti();
    CHECK(f.tastiera.tasti == p.tastiera.tasti);
    CHECK(f.gamepad.pulsanti == p.gamepad.pulsanti);
    CHECK(f.gamepad.asse_x == p.gamepad.asse_x);
    CHECK(f.gamepad.grilletto_lento == p.gamepad.grilletto_lento);
    CHECK(f.brandeggio.passo_campi == p.brandeggio.passo_campi);
    CHECK(f.brandeggio.rampa_fine == p.brandeggio.rampa_fine);
    REQUIRE(f.joystick.size() == 1);
    CHECK(f.joystick[0].cappello == 0);
    // le viste del cockpit sui loro tasti (telaio, data/cockpit/prizrak.toml), il banco su F11; armi su B, L, Spazio
    CHECK(p.azione_tasto("", SDL_SCANCODE_F1) == Azione::vista_frontale);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F2) == Azione::vista_alta);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F3) == Azione::vista_carta);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F6) == Azione::vista_sensore);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F7) == Azione::vista_pannello);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F8) == Azione::vista_console_sinistra);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F9) == Azione::vista_console_destra);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F11) == Azione::vista_banco);
    CHECK(p.azione_tasto("", SDL_SCANCODE_B) == Azione::baie);
    CHECK(p.azione_tasto("", SDL_SCANCODE_L) == Azione::laser);
    CHECK(p.azione_tasto("", SDL_SCANCODE_SPACE) == Azione::sgancio);
    // missione e vista esterna (nodo 6)
    CHECK(p.azione_tasto("", SDL_SCANCODE_RETURN) == Azione::conferma);
    CHECK(p.azione_tasto("", SDL_SCANCODE_E) == Azione::fine_missione);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F5) == Azione::vista_esterna);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F4) == Azione::vista_divina);
    CHECK(p.azione_tasto("", SDL_SCANCODE_M) == Azione::mfd_attivo);
    CHECK(p.azione_tasto("", SDL_SCANCODE_G) == Azione::ingrandisci);
    CHECK(p.azione_tasto("", SDL_SCANCODE_1) == Azione::mfd_tasto_1);
    CHECK(p.azione_tasto("", SDL_SCANCODE_0) == Azione::mfd_tasto_10);
}

TEST_CASE("comandi: il tastierino per posizione, la tastiera dedicata prima della comune") {
    const auto c = Comandi::carica(file_provvisorio(R"(
[tastiera]
"Keypad 8" = "brandeggio_su"
"Keypad 5" = "aggancio"
[[tastiera_dedicata]]
nome = "numpad"
[tastiera_dedicata.tasti]
"Keypad 5" = "torretta"
)"));
    CHECK(c.azione_tasto("AT Keyboard", SDL_SCANCODE_KP_5) == Azione::aggancio);
    CHECK(c.azione_tasto("USB NumPad 22 keys", SDL_SCANCODE_KP_5) == Azione::torretta);
    CHECK(c.azione_tasto("USB NumPad 22 keys", SDL_SCANCODE_KP_8) == Azione::brandeggio_su);   // ricade sulla comune
}

TEST_CASE("comandi: errori con il punto e il nome sbagliato") {
    CHECK_THROWS_WITH_AS(Comandi::carica(file_provvisorio("[tastiera]\n\"Keypad 99\" = \"lento\"\n")),
                         doctest::Contains("Keypad 99"), std::runtime_error);
    CHECK_THROWS_WITH_AS(Comandi::carica(file_provvisorio("[tastiera]\n\"Z\" = \"vola\"\n")),
                         doctest::Contains("vola"), std::runtime_error);
    CHECK_THROWS_WITH_AS(Comandi::carica(file_provvisorio("[tastiera\n")), doctest::Contains("riga"), std::runtime_error);
}

TEST_CASE("comandi: joystick per nome prima del generico") {
    const auto c = Comandi::carica(file_provvisorio(R"(
[[joystick]]
nome = "*"
cappello = 0
[[joystick]]
nome = "Throttle"
asse_x = 3
asse_y = 4
[joystick.pulsanti]
"2" = "lento"
)"));
    const auto* t = c.per_joystick("Saitek X52 Throttle");
    REQUIRE(t);
    CHECK(t->asse_x == 3);
    CHECK(t->pulsanti.at(2) == Azione::lento);
    REQUIRE(c.per_joystick("Logitech Extreme 3D"));
    CHECK(c.per_joystick("Logitech Extreme 3D")->asse_x == -1);
}

namespace {
void evento_mouse(float x, float y, Uint8 tasto, Uint8 clic = 1, bool giu = true) {
    SDL_Event e{};
    e.type = giu ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    e.button.button = tasto;
    e.button.clicks = clic;
    e.button.down = giu;
    e.button.x = x;
    e.button.y = y;
    SDL_PushEvent(&e);
}

void evento_tasto(SDL_Scancode sc) {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.scancode = sc;
    e.key.down = true;
    SDL_PushEvent(&e);
    e.type = SDL_EVENT_KEY_UP;
    e.key.down = false;
    SDL_PushEvent(&e);
}
}  // namespace

TEST_CASE("ingressi: clic, doppio clic, tasto centrale ed Esc dagli eventi di SDL fino alla scena") {
    // gli eventi veri nella coda di SDL, senza schermo: la finestra è 1280×960, ogni pixel della tela ne vale due
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    Finestra f("prove", 2);
    Ingressi in(f, Comandi::predefiniti());
    VoloProva v(DATI);
    in.area_sfera(v.area_sfera());
    constexpr double DT = 1.0 / 60.0;
    auto passo = [&] {
        const ComandiBanco c = in.comandi_passo();
        v.passo(c, DT);
        return c;
    };

    // senza niente di ingrandito Esc è un'uscita: lo decide il programma chiedendo alla scena
    evento_tasto(SDL_SCANCODE_ESCAPE);
    EventiFotogramma ev = in.raccogli();
    CHECK(ev.indietro);
    CHECK_FALSE(ev.esci);
    CHECK_FALSE(v.ingrandita());
    passo();

    // il tasto centrale sull'MFD destro (tela 400, 396): 2×
    evento_mouse(800.0f, 792.0f, SDL_BUTTON_MIDDLE);
    in.raccogli();
    ComandiBanco c = passo();
    CHECK(c.clic.tipo == ClicSchermo::Tipo::ingrandisci);
    CHECK(c.clic.x == 400);
    CHECK(c.clic.y == 396);
    CHECK(v.livello_ingrandimento() == 2);
    // ora Esc torna indietro di un livello, e il programma non esce
    evento_tasto(SDL_SCANCODE_ESCAPE);
    ev = in.raccogli();
    CHECK(ev.indietro);
    CHECK(v.ingrandita());
    c = passo();
    CHECK(c.indietro);
    CHECK_FALSE(v.ingrandita());

    // il doppio clic ingrandisce come il centrale e non afferra il terreno, nemmeno sull'immagine
    in.area_sfera(v.area_sfera());
    evento_mouse(800.0f, 792.0f, SDL_BUTTON_LEFT, 2);
    in.raccogli();
    c = passo();
    CHECK(c.clic.tipo == ClicSchermo::Tipo::ingrandisci);
    CHECK(v.livello_ingrandimento() == 2);
    SDL_Event m{};
    m.type = SDL_EVENT_MOUSE_MOTION;
    m.motion.xrel = 10.0f;
    SDL_PushEvent(&m);
    in.raccogli();
    CHECK(in.comandi_passo().brandeggio.mouse_x == 0.0);
    evento_mouse(800.0f, 792.0f, SDL_BUTTON_LEFT, 2, false);
    evento_tasto(SDL_SCANCODE_ESCAPE);
    in.raccogli();
    passo();
    CHECK_FALSE(v.ingrandita());

    // il sinistro su un tasto preme il tasto: PAG, in basso a destra dell'MFD destro (tela 449, 464)
    evento_mouse(898.0f, 928.0f, SDL_BUTTON_LEFT);
    evento_mouse(898.0f, 928.0f, SDL_BUTTON_LEFT, 1, false);
    in.raccogli();
    c = passo();
    CHECK(c.clic.tipo == ClicSchermo::Tipo::sinistro);
    CHECK(v.pagina_mfd(1) == VoloProva::ARMA);
    v.scegli_pagina(1, VoloProva::TV);

    // il sinistro sull'immagine afferra il terreno: il mouse a sfera di sempre
    in.area_sfera(v.area_sfera());
    evento_mouse(800.0f, 792.0f, SDL_BUTTON_LEFT);
    in.raccogli();
    passo();
    SDL_PushEvent(&m);
    in.raccogli();
    CHECK(in.comandi_passo().brandeggio.mouse_x == -10.0);
    evento_mouse(800.0f, 792.0f, SDL_BUTTON_LEFT, 1, false);
    in.raccogli();

    // due clic in un fotogramma vanno a due passi, nell'ordine; fuori dalla tela non contano
    evento_mouse(2.0f, 4.0f, SDL_BUTTON_LEFT);
    evento_mouse(6.0f, 8.0f, SDL_BUTTON_LEFT);
    evento_mouse(5000.0f, 5000.0f, SDL_BUTTON_LEFT);
    in.raccogli();
    c = in.comandi_passo();
    CHECK(c.clic.x == 1);
    CHECK(c.clic.y == 2);
    c = in.comandi_passo();
    CHECK(c.clic.x == 3);
    CHECK(c.clic.y == 4);
    CHECK(in.comandi_passo().clic.tipo == ClicSchermo::Tipo::nessuno);

    // la tastiera: i tasti dell'MFD attivo, M e G
    evento_tasto(SDL_SCANCODE_0);
    in.raccogli();
    CHECK(in.comandi_passo().mfd_tasto == 9);
    evento_tasto(SDL_SCANCODE_1);
    in.raccogli();
    CHECK(in.comandi_passo().mfd_tasto == 0);
    evento_tasto(SDL_SCANCODE_M);
    evento_tasto(SDL_SCANCODE_G);
    in.raccogli();
    c = in.comandi_passo();
    CHECK(c.mfd_attivo);
    CHECK(c.ingrandisci);

    // il replay dagli stessi tasti: F4 la vista divina, Spazio pausa, Giù più lento, R riprende il volo
    evento_tasto(SDL_SCANCODE_F4);
    evento_tasto(SDL_SCANCODE_SPACE);
    in.raccogli();
    c = in.comandi_passo();
    CHECK(c.vista == "divina");
    CHECK(c.sgancio);
    SDL_Event giu{};
    giu.type = SDL_EVENT_KEY_DOWN;
    giu.key.scancode = SDL_SCANCODE_DOWN;
    giu.key.down = true;
    SDL_PushEvent(&giu);
    evento_tasto(SDL_SCANCODE_R);
    in.raccogli();
    c = in.comandi_passo();
    CHECK(c.volo.dir_y == 1);
    CHECK(c.volo.riparti);
    giu.type = SDL_EVENT_KEY_UP;
    giu.key.down = false;
    SDL_PushEvent(&giu);
    in.raccogli();
}
