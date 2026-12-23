#include <SDL3/SDL.h>

#include <filesystem>
#include <fstream>
#include <functional>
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
    REQUIRE(f.joystick.size() == 2);
    REQUIRE(p.joystick.size() == 2);
    CHECK(f.joystick[0].pulsanti == p.joystick[0].pulsanti);
    CHECK(f.joystick[0].curva_cloche == p.joystick[0].curva_cloche);
    CHECK(f.joystick[1].cappello == 0);
    // il TCA si riconosce dal nome che gli dà il sistema, e il profilo è il suo; gli altri restano sul generico
    const MappaJoystick* tca = f.per_joystick("Thrustmaster T.A320 Pilot");
    REQUIRE(tca != nullptr);
    CHECK(tca->nome == "T.A320");
    CHECK(tca->asse_pedaliera == 2);
    CHECK(tca->asse_manetta == 3);
    CHECK(tca->pulsanti.at(3) == Azione::autopilota_fuori);   // il rosso, sulla testa a destra
    CHECK(tca->pulsanti.at(1) == Azione::laser);              // il nero sopra il grilletto
    CHECK(tca->pulsanti.at(10) == Azione::baie);              // il gruppo sinistro della base comincia da 10
    CHECK(tca->pulsanti.at(6) == Azione::postbruciatore);     // quello destro da 6
    CHECK_FALSE(tca->pulsanti.contains(16));   // il virtuale della leva in fondo non si assegna
    CHECK(f.per_joystick("Un altro stick")->nome == "*");
    CHECK(p.azione_tasto("", SDL_SCANCODE_P) == Azione::pausa);
    // le viste del cockpit sui loro tasti (telaio, data/cockpit/prizrak.toml), il banco su F11; armi su B, L, Spazio
    CHECK(p.azione_tasto("", SDL_SCANCODE_F1) == Azione::vista_frontale);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F2) == Azione::vista_alta);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F3) == Azione::vista_carta);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F6) == Azione::vista_sensore);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F7) == Azione::vista_pannello);
    CHECK(p.azione_tasto("", SDL_SCANCODE_F8) == Azione::vista_console_sinistra);
    CHECK(p.azione_tasto("", SDL_SCANCODE_LEFTBRACKET) == Azione::vista_fianco_sinistro);
    CHECK(p.azione_tasto("", SDL_SCANCODE_RIGHTBRACKET) == Azione::vista_fianco_destro);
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

TEST_CASE("comandi: la copia personale si scrive e si rilegge uguale, e ogni azione ha il suo nome nel catalogo") {
    const std::string f = (std::filesystem::temp_directory_path() / "prizrak_prova_comandi.toml").string();
    Comandi c = Comandi::carica(DATI + "/comandi/comandi.toml");
    c.tastiera.tasti[SDL_SCANCODE_F] = Azione::baie;
    c.tastiera.tasti[SDL_SCANCODE_APOSTROPHE] = Azione::quota;
    c.tastiera.tasti[SDL_SCANCODE_BACKSLASH] = Azione::orizzonte;
    c.joystick[0].curva_cloche = 2.5;
    c.joystick[0].inverti_rollio = true;
    c.joystick[0].pulsanti[15] = Azione::laser;
    c.brandeggio.zona_morta = 0.15;
    c.scrivi(f);
    const Comandi l = Comandi::carica(f);
    std::filesystem::remove(f);
    CHECK(l.tastiera.tasti == c.tastiera.tasti);
    REQUIRE(l.joystick.size() == c.joystick.size());
    CHECK(l.joystick[0].nome == "T.A320");
    CHECK(l.joystick[0].pulsanti == c.joystick[0].pulsanti);
    CHECK(l.joystick[0].curva_cloche == 2.5);
    CHECK(l.joystick[0].inverti_rollio);
    CHECK(l.joystick[0].asse_manetta == 3);
    CHECK(l.gamepad.pulsanti == c.gamepad.pulsanti);
    CHECK(l.gamepad.cloche_x == c.gamepad.cloche_x);
    CHECK(l.brandeggio.zona_morta == doctest::Approx(0.15));
    for (int a = 1; a < static_cast<int>(Azione::quante); ++a) {
        const auto q = static_cast<Azione>(a);
        CAPTURE(nome_azione(q));
        CHECK(voce_azione(q) != nullptr);
    }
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

void evento_rotella(float x, float y, float tacche) {
    // ogni tacca un po' dopo l'ultima, perché il rallentamento dei touchpad non la scarti
    static Uint64 dopo = 0;
    dopo += 1000000000ull;
    SDL_Event e{};
    e.type = SDL_EVENT_MOUSE_WHEEL;
    e.wheel.y = tacche;
    e.wheel.direction = SDL_MOUSEWHEEL_NORMAL;
    e.wheel.mouse_x = x, e.wheel.mouse_y = y;
    e.wheel.timestamp = SDL_GetTicksNS() + dopo;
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
// Lo schermo finto di SDL è 1024 × 768 e la finestra vi si riduce a 1× (1.8.0): qui la si allarga a mano, come si può fare col mouse, e ogni punto della
// tela ne vale due
void raddoppia(Finestra& f) {
    SDL_SetWindowSize(f.sdl(), 2 * LARGHEZZA_TELA, 2 * ALTEZZA_TELA);
    SDL_SyncWindow(f.sdl());
}
}  // namespace

TEST_CASE("ingressi: clic, rotella ed Esc dagli eventi di SDL fino alla scena") {
    // gli eventi veri nella coda di SDL, senza schermo: la finestra è 1920×1080, ogni pixel della tela ne vale due
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    Finestra f("prove", 2);
    raddoppia(f);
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

    // la rotella sull'MFD destro (tela 560, 456): 2×
    evento_rotella(1120.0f, 912.0f, 1.0f);
    in.raccogli();
    ComandiBanco c = passo();
    CHECK(c.clic.tipo == ClicSchermo::Tipo::ingrandisci);
    CHECK(c.clic.x == 560);
    CHECK(c.clic.y == 456);
    CHECK(v.livello_ingrandimento() == 2);
    // ora Esc torna indietro di un livello, e il programma non esce
    evento_tasto(SDL_SCANCODE_ESCAPE);
    ev = in.raccogli();
    CHECK(ev.indietro);
    CHECK(v.ingrandita());
    c = passo();
    CHECK(c.indietro);
    CHECK_FALSE(v.ingrandita());

    // si ingrandisce solo con la rotella: il tasto centrale e il doppio clic no, e il doppio clic è un clic come gli altri
    in.area_sfera(v.area_sfera());
    evento_mouse(1120.0f, 912.0f, SDL_BUTTON_MIDDLE);
    in.raccogli();
    c = passo();
    CHECK(c.clic.tipo == ClicSchermo::Tipo::nessuno);
    CHECK_FALSE(v.ingrandita());
    evento_mouse(1120.0f, 912.0f, SDL_BUTTON_LEFT, 2);
    in.raccogli();
    c = passo();
    CHECK(c.clic.tipo == ClicSchermo::Tipo::sinistro);
    CHECK_FALSE(v.ingrandita());
    evento_mouse(1120.0f, 912.0f, SDL_BUTTON_LEFT, 2, false);
    in.raccogli();
    SDL_Event m{};
    m.type = SDL_EVENT_MOUSE_MOTION;
    m.motion.xrel = 10.0f;

    // il sinistro su un tasto preme il tasto: PAG, in basso a destra dell'MFD destro (tela 609, 524)
    evento_mouse(1218.0f, 1048.0f, SDL_BUTTON_LEFT);
    evento_mouse(1218.0f, 1048.0f, SDL_BUTTON_LEFT, 1, false);
    in.raccogli();
    c = passo();
    CHECK(c.clic.tipo == ClicSchermo::Tipo::sinistro);
    CHECK(v.pagina_mfd(1) == VoloProva::ARMA);
    v.scegli_pagina(1, VoloProva::TV);

    // il sinistro sull'immagine afferra la linea di mira: va dove va il mouse
    in.area_sfera(v.area_sfera());
    evento_mouse(1120.0f, 912.0f, SDL_BUTTON_LEFT);
    in.raccogli();
    passo();
    SDL_PushEvent(&m);
    in.raccogli();
    CHECK(in.comandi_passo().brandeggio.mouse_x == 10.0);
    evento_mouse(1120.0f, 912.0f, SDL_BUTTON_LEFT, 1, false);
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

TEST_CASE("ingressi: si ingrandisce con la rotella, e il destro resta la leva") {
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    Finestra f("prove", 2);
    raddoppia(f);
    Ingressi in(f, Comandi::predefiniti());
    VoloProva v(DATI);
    constexpr double DT = 1.0 / 60.0;
    constexpr Uint64 MS = 1000000;
    Uint64 ora = 1000000 * MS;   // gli istanti degli eventi li decide la prova, così i tempi non dipendono dalla macchina
    auto destro = [&](float x, float y, float muovi, Uint64 durata_ms) {
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        e.button.button = SDL_BUTTON_RIGHT;
        e.button.down = true;
        e.button.clicks = 1;
        e.button.x = x, e.button.y = y;
        e.button.timestamp = ora += 1000 * MS;
        SDL_PushEvent(&e);
        in.raccogli();   // SDL scarta i movimenti in coda quando passa al mouse relativo: arrivano dopo la pressione, come in realtà
        if (muovi != 0.0f) {
            SDL_Event m{};
            m.type = SDL_EVENT_MOUSE_MOTION;
            m.motion.xrel = muovi;
            m.motion.timestamp = ora + MS;
            SDL_PushEvent(&m);
        }
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.down = false;
        e.button.timestamp = ora += durata_ms * MS;
        SDL_PushEvent(&e);
    };
    auto rotella = [&](float x, float y, float tacche, Uint64 dopo_ms = 1000) {
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_WHEEL;
        e.wheel.y = tacche;
        e.wheel.direction = SDL_MOUSEWHEEL_NORMAL;
        e.wheel.mouse_x = x, e.wheel.mouse_y = y;
        e.wheel.timestamp = ora += dopo_ms * MS;
        SDL_PushEvent(&e);
    };

    // la rotella avanti sull'MFD destro (tela 560, 456): 2×; ancora: pieno schermo; indietro: un livello alla volta
    rotella(1120.0f, 912.0f, 1.0f);
    in.raccogli();
    ComandiBanco c = in.comandi_passo();
    CHECK(c.clic.tipo == ClicSchermo::Tipo::ingrandisci);
    CHECK(c.clic.x == 560);
    CHECK(c.clic.y == 456);
    v.passo(c, DT);
    CHECK(v.livello_ingrandimento() == 2);
    rotella(1120.0f, 912.0f, -1.0f);
    in.raccogli();
    c = in.comandi_passo();
    CHECK(c.clic.tipo == ClicSchermo::Tipo::riduci);
    CHECK_FALSE(c.indietro);   // non è Esc: nel replay e senza niente di ingrandito non deve uscire da nessuna parte
    v.passo(c, DT);
    CHECK(v.livello_ingrandimento() == 1);
    // indietro quando non c'è niente di ingrandito: non succede niente
    rotella(1120.0f, 912.0f, -1.0f);
    in.raccogli();
    v.passo(in.comandi_passo(), DT);
    CHECK(v.livello_ingrandimento() == 1);
    // molti eventi in pochi millisecondi (un touchpad) valgono un gesto solo; dopo una pausa si riparte
    for (int i = 0; i < 5; ++i) rotella(1120.0f, 912.0f, 0.2f, i == 0 ? 1000 : 10);
    in.raccogli();
    CHECK(in.comandi_passo().clic.tipo == ClicSchermo::Tipo::ingrandisci);
    CHECK(in.comandi_passo().clic.tipo == ClicSchermo::Tipo::nessuno);
    // fuori dalla tela la rotella non conta
    rotella(5000.0f, 5000.0f, 1.0f);
    in.raccogli();
    CHECK(in.comandi_passo().clic.tipo == ClicSchermo::Tipo::nessuno);

    // il destro non ingrandisce, né col tocco breve né tenuto: è la leva
    destro(1120.0f, 912.0f, 0.0f, 100);
    in.raccogli();
    c = in.comandi_passo();
    CHECK(c.clic.tipo == ClicSchermo::Tipo::nessuno);
    CHECK_FALSE(c.brandeggio.leva);
    destro(1120.0f, 912.0f, 0.0f, 600);
    in.raccogli();
    CHECK(in.comandi_passo().clic.tipo == ClicSchermo::Tipo::nessuno);
    destro(1120.0f, 912.0f, 30.0f, 100);
    in.raccogli();
    CHECK(in.comandi_passo().clic.tipo == ClicSchermo::Tipo::nessuno);
    // la leva tenuta funziona ancora, e intanto la rotella non conta
    SDL_Event g{};
    g.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    g.button.button = SDL_BUTTON_RIGHT;
    g.button.down = true;
    g.button.x = 1120.0f, g.button.y = 912.0f;
    g.button.timestamp = ora += 1000 * MS;
    SDL_PushEvent(&g);
    in.raccogli();
    SDL_Event m{};
    m.type = SDL_EVENT_MOUSE_MOTION;
    m.motion.xrel = 40.0f;
    SDL_PushEvent(&m);
    rotella(1120.0f, 912.0f, 1.0f);
    in.raccogli();
    c = in.comandi_passo();
    CHECK(c.brandeggio.leva);
    CHECK(c.brandeggio.leva_x == 40.0);
    CHECK(c.clic.tipo == ClicSchermo::Tipo::nessuno);
    g.type = SDL_EVENT_MOUSE_BUTTON_UP;
    g.button.down = false;
    g.button.timestamp = ora += 1000 * MS;
    SDL_PushEvent(&g);
    in.raccogli();
    CHECK_FALSE(in.comandi_passo().brandeggio.leva);
}

TEST_CASE("ingressi: ogni sorgente del brandeggio muove la linea di mira nel verso giusto, fino al mondo") {
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    Finestra f("prove", 2);
    raddoppia(f);
    Ingressi in(f, Comandi::predefiniti());
    VoloProva v(DATI);
    // dalla 0.76, a torretta dentro nel cockpit frontale, tasti e levette muovono il cursore dell'HUD (prove_aggancio.cpp): qui la torretta come prima
    RegoleVolo r;
    r.aggancio_076 = false;
    v.imposta_regole(r);
    constexpr double DT = 1.0 / 60.0;
    constexpr float IMM_X = 1120.0f, IMM_Y = 912.0f;   // l'immagine della torretta nell'MFD destro
    struct Scarto {
        double az, el, a_destra, avanti;
    };
    // 30 passi di comando dalla partenza: quanto è cambiata la mira, e dove è andato nel mondo il punto guardato, negli assi
    // orizzontali dell'aereo (a destra e avanti)
    const auto prova = [&](const std::function<void()>& inizia, const std::function<void()>& ogni_passo, const std::function<void()>& finisci) {
        v.imposta_partenza(50.53, 9.55, 2000.0, 100.0);
        in.area_sfera(v.area_sfera());
        const double az0 = v.torretta().az(), el0 = v.torretta().el();
        const auto p0 = v.punto_guardato();
        REQUIRE(p0);
        const auto& s0 = v.aereo().stato();
        const double x0 = s0.x, y0 = s0.y;
        inizia();
        in.raccogli();
        for (int i = 0; i < 30; ++i) {
            ogni_passo();
            in.raccogli();
            v.passo(in.comandi_passo(), DT);
        }
        finisci();
        in.raccogli();
        const auto p1 = v.punto_guardato();
        REQUIRE(p1);
        const auto& s = v.aereo().stato();
        const auto av = v.aereo().verso_mondo({1, 0, 0});
        const auto de = v.aereo().verso_mondo({0, 1, 0});
        const double dx = ((*p1)[0] - s.x) - ((*p0)[0] - x0), dy = ((*p1)[1] - s.y) - ((*p0)[1] - y0);
        return Scarto{v.torretta().az() - az0, v.torretta().el() - el0, dx * de[0] + dy * de[1], dx * av[0] + dy * av[1]};
    };
    const auto tasto = [](SDL_Scancode sc, bool giu) {
        SDL_Event e{};
        e.type = giu ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        e.key.scancode = sc;
        e.key.down = giu;
        SDL_PushEvent(&e);
    };
    const auto mouse = [](Uint8 b, bool giu) {
        SDL_Event e{};
        e.type = giu ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = b;
        e.button.clicks = 1;
        e.button.down = giu;
        e.button.x = IMM_X, e.button.y = IMM_Y;
        SDL_PushEvent(&e);
    };
    const auto muovi = [](float x, float y) {
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.xrel = x, e.motion.yrel = y;
        SDL_PushEvent(&e);
    };
    const auto a_destra = [](const Scarto& s) {
        CAPTURE(s.az);
        CAPTURE(s.a_destra);
        CHECK(s.az > 0.3);
        CHECK(s.a_destra > 0.0);
    };
    const auto in_alto = [](const Scarto& s) {
        CAPTURE(s.el);
        CAPTURE(s.avanti);
        CHECK(s.el > 0.3);
        CHECK(s.avanti > 0.0);   // la mira sale: il punto a terra si allontana davanti all'aereo
    };

    SUBCASE("tastierino") {
        a_destra(prova([&] { tasto(SDL_SCANCODE_KP_6, true); }, [] {}, [&] { tasto(SDL_SCANCODE_KP_6, false); }));
        in_alto(prova([&] { tasto(SDL_SCANCODE_KP_8, true); }, [] {}, [&] { tasto(SDL_SCANCODE_KP_8, false); }));
    }
    SUBCASE("mouse a sfera: dove va il mouse") {
        a_destra(prova([&] { mouse(SDL_BUTTON_LEFT, true); }, [&] { muovi(4.0f, 0.0f); }, [&] { mouse(SDL_BUTTON_LEFT, false); }));
        in_alto(prova([&] { mouse(SDL_BUTTON_LEFT, true); }, [&] { muovi(0.0f, -4.0f); }, [&] { mouse(SDL_BUTTON_LEFT, false); }));
    }
    SUBCASE("mouse a leva") {
        bool mosso = false;
        a_destra(prova([&] { mouse(SDL_BUTTON_RIGHT, true); }, [&] { if (!mosso) muovi(70.0f, 0.0f); mosso = true; }, [&] { mouse(SDL_BUTTON_RIGHT, false); }));
        mosso = false;
        in_alto(prova([&] { mouse(SDL_BUTTON_RIGHT, true); }, [&] { if (!mosso) muovi(0.0f, -70.0f); mosso = true; }, [&] { mouse(SDL_BUTTON_RIGHT, false); }));
    }
}

TEST_CASE("ingressi: il puntatore per gli aiuti, da quanto è fermo e nascosto mentre si tiene la torretta") {
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    Finestra f("prove", 2);
    raddoppia(f);
    Ingressi in(f, Comandi::predefiniti());
    CHECK(in.puntatore().x == -1);
    SDL_Event m{};
    m.type = SDL_EVENT_MOUSE_MOTION;
    m.motion.x = 1120.0f, m.motion.y = 912.0f;
    m.motion.timestamp = SDL_GetTicksNS();
    SDL_PushEvent(&m);
    in.raccogli();
    SDL_Delay(80);
    const Puntatore p = in.puntatore();
    CHECK(p.x == 560);
    CHECK(p.y == 456);
    CHECK(p.fermo_s >= 0.07);
    // appena mosso: l'orologio riparte
    m.motion.timestamp = SDL_GetTicksNS();
    SDL_PushEvent(&m);
    in.raccogli();
    CHECK(in.puntatore().fermo_s < p.fermo_s);
    // il destro tenuto è la leva: mentre è tenuto il puntatore non c'è
    SDL_Event b{};
    b.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    b.button.button = SDL_BUTTON_RIGHT;
    b.button.down = true;
    b.button.x = 1120.0f, b.button.y = 912.0f;
    SDL_PushEvent(&b);
    in.raccogli();
    CHECK(in.puntatore().x == -1);
    b.type = SDL_EVENT_MOUSE_BUTTON_UP;
    b.button.down = false;
    SDL_PushEvent(&b);
    in.raccogli();
    CHECK(in.puntatore().x == 560);
}

TEST_CASE("comandi: l'appendice A del manuale elenca ogni tasto del file, con la sua azione") {
    // il documento dei tasti non deve restare indietro: per ogni riga «"tasto" = "azione"» di [tastiera], una riga di tabella
    // con il tasto e l'azione fra apici inversi
    const auto leggi = [](const std::string& percorso) {
        std::ifstream f(percorso);
        REQUIRE(f.good());
        std::vector<std::string> righe;
        for (std::string r; std::getline(f, r);) righe.push_back(r);
        return righe;
    };
    const auto doc = leggi(DATI + "/../docs/manuale/1_uso/A_tasti.md");
    const auto in_doc = [&doc](const std::string& tasto, const std::string& azione) {
        const std::string a = "`" + tasto + "`", b = "`" + azione + "`";
        for (const auto& r : doc)
            if (r.find(a) != std::string::npos && r.find(b) != std::string::npos) return true;
        return false;
    };
    bool tastiera = false;
    int visti = 0;
    for (const auto& r : leggi(DATI + "/comandi/comandi.toml")) {
        if (!r.empty() && r[0] == '[') tastiera = r == "[tastiera]";
        if (!tastiera || r.empty() || r[0] != '"') continue;
        const std::size_t a = r.find('"', 1), b = r.find('"', a + 1), c = r.find('"', b + 1);
        REQUIRE(c != std::string::npos);
        const std::string tasto = r.substr(1, a - 1), azione = r.substr(b + 1, c - b - 1);
        CAPTURE(tasto);
        CAPTURE(azione);
        CHECK(in_doc(tasto, azione));
        ++visti;
    }
    CHECK(visti > 60);
}

TEST_CASE("ingressi: sopra la carta il destro tenuto la trascina, altrove è la leva; un tocco breve non fa niente") {
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    Finestra f("prove", 2);
    raddoppia(f);
    Ingressi in(f, Comandi::predefiniti());
    in.area_carta({100, 100, 128, 66});   // in pixel della tela; la finestra è il doppio
    const auto destro = [&](bool giu, float x, float y) {
        SDL_Event e{};
        e.type = giu ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = SDL_BUTTON_RIGHT;
        e.button.down = giu;
        e.button.x = x, e.button.y = y;
        e.button.timestamp = SDL_GetTicksNS() + (giu ? 0u : 1000000000u);   // al rilascio, un secondo dopo: non è un tocco
        SDL_PushEvent(&e);
        in.raccogli();
    };
    const auto muovi = [&](float x, float y) {
        SDL_Event m{};
        m.type = SDL_EVENT_MOUSE_MOTION;
        m.motion.xrel = x, m.motion.yrel = y;
        SDL_PushEvent(&m);
        in.raccogli();
    };
    // dentro: la carta si sposta, la torretta no
    destro(true, 300.0f, 260.0f);
    muovi(14.5f, -6.0f);
    ComandiBanco c = in.comandi_passo();
    CHECK(c.carta_dx == 14);
    CHECK(c.carta_dy == -6);
    CHECK_FALSE(c.brandeggio.leva);
    muovi(0.5f, 0.0f);   // il mezzo pixel avanzato non si perde
    CHECK(in.comandi_passo().carta_dx == 1);
    CHECK(in.puntatore().x == -1);
    destro(false, 300.0f, 260.0f);
    c = in.comandi_passo();
    CHECK(c.carta_dx == 0);
    CHECK(c.clic.tipo == ClicSchermo::Tipo::nessuno);
    // fuori: la leva
    destro(true, 800.0f, 700.0f);
    muovi(30.0f, 0.0f);
    c = in.comandi_passo();
    CHECK(c.brandeggio.leva);
    CHECK(c.carta_dx == 0);
    destro(false, 800.0f, 700.0f);
    in.comandi_passo();
    // il tocco breve, sulla carta: niente
    SDL_Event e{};
    e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    e.button.button = SDL_BUTTON_RIGHT;
    e.button.down = true;
    e.button.x = 300.0f, e.button.y = 260.0f;
    e.button.timestamp = SDL_GetTicksNS();
    SDL_PushEvent(&e);
    e.type = SDL_EVENT_MOUSE_BUTTON_UP;
    e.button.down = false;
    e.button.timestamp += 50000000u;
    SDL_PushEvent(&e);
    in.raccogli();
    CHECK(in.comandi_passo().clic.tipo == ClicSchermo::Tipo::nessuno);
}
