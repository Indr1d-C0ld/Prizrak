#include <SDL3/SDL.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "doctest.h"
#include "piattaforma/comandi.hpp"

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
