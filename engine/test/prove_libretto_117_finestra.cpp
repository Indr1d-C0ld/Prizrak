#include <SDL3/SDL.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "doctest.h"
#include "libretto.hpp"
#include "piattaforma/comandi.hpp"
#include "piattaforma/finestra.hpp"
#include "piattaforma/ingressi.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"

using namespace prizrak;

// Nodo 117: la finestra chiusa in volo, dall'evento di SDL alla riga del libretto, col giro di main.cpp. Il driver è quello finto: nessuna finestra vera.
// Resta da provare a mano la X di una finestra vera (SDL la traduce nello stesso SDL_EVENT_QUIT)
TEST_CASE("libretto 1.9.0: SDL_EVENT_QUIT in volo arriva agli ingressi, e il volo resta nel nastro e nel libretto") {
    SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE);
    const std::string dati = PRIZRAK_DATI, c = (std::filesystem::temp_directory_path() / "prizrak_prova_117_finestra").string();
    std::filesystem::remove_all(c);
    Finestra finestra("prova", 1);
    REQUIRE(std::string(SDL_GetCurrentVideoDriver()) == "dummy");
    Ingressi ingressi(finestra, Comandi::carica(dati + "/comandi/comandi.toml"));
    auto m = std::make_unique<ScenaMissione>(dati, dati + "/missioni/porta_aperta.toml");
    m->salva_replay_in(c);
    m->decolla();
    Scena* scena = m.get();
    int giri = 0;
    for (;; ++giri) {   // il giro di main.cpp
        REQUIRE(giri < 200);
        if (giri == 120) {
            SDL_Event e{};
            e.type = SDL_EVENT_QUIT;
            REQUIRE(SDL_PushEvent(&e));
        }
        const auto ev = ingressi.raccogli();
        if (ev.esci || (ev.indietro && !scena->ingrandita()) || scena->chiede_uscita()) break;
        scena->passo(ingressi.comandi_passo(), 1.0 / 60.0);
    }
    CHECK(giri == 120);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    scena->gioco_chiuso();
    const Libretto l = Libretto::leggi(c + "/libretti/001.txt");
    REQUIRE(l.sortite().size() == 1u);
    CHECK(*l.sortite()[0].testo("fine") == "interrotta");
    REQUIRE(std::filesystem::exists(c + "/" + *l.sortite()[0].testo("nastro")));
    CHECK(RegistroComandi::carica(c + "/" + *l.sortite()[0].testo("nastro")).passi() == 121u);
}
