#include <algorithm>
#include <cmath>

#include "doctest.h"
#include "grafica/tela.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"

using namespace prizrak;

// Il computer di bordo (nodo 9): il piano di volo che si cambia, nel briefing e in volo, e la circuitazione.
namespace {
const std::string DATI = PRIZRAK_DATI;
const std::string FILE_MISSIONE = DATI + "/missioni/porta_aperta.toml";
constexpr double DT = 1.0 / 60.0;

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
ComandiBanco tasto(int t) {   // sull'MFD attivo
    ComandiBanco c;
    c.mfd_tasto = t;
    return c;
}
ComandiBanco clic(int x, int y) {
    ComandiBanco c;
    c.clic = {ClicSchermo::Tipo::sinistro, x, y};
    return c;
}
// quattro punti in fila verso est, l'uscita in fondo: B fisso al terzo
std::vector<VoloProva::Punto> rotta_prova(double x0, double y0) {
    return {{"1", x0 + 5000.0, y0, 21.0, 1}, {"2", x0 + 10000.0, y0, 42.0, 2}, {"B", x0 + 15000.0, y0, 63.0, 3}, {"U", x0 + 20000.0, y0, 84.0, 4}};
}
// sul cockpit frontale, un volo con quella rotta e l'MFD sinistro attivo sulla carta del tragitto
struct Banco {
    VoloProva v{DATI};
    Banco() {
        v.imposta_partenza(50.53, 9.55, 2000.0, 90.0);
        const auto& s = v.aereo().stato();
        v.imposta_rotta(rotta_prova(s.x, s.y), 2000.0);
        v.imposta_velocita_piano(236.0);
        ComandiBanco m;
        m.mfd_attivo = true;
        v.passo(m, DT);
        v.passo(tasto(2), DT);   // PIAN
        REQUIRE(v.pagina_mfd(0) == VoloProva::PIAN);
        REQUIRE_FALSE(v.piano_elenco());
    }
    // il punto dello schermo che sulla carta del tragitto è a un certo punto del mondo: ricavato a tentoni dalla griglia
    Rettangolo pagina() const {
        for (const auto& z : v.cockpit().zone_dinamiche(v.vista()))
            if (z.id == "mfd_s") return z.r;
        return {};
    }
};
}  // namespace

TEST_CASE("computer di bordo: la rotta si cambia dalla pagina PIAN, coi tasti e coi clic") {
    Banco b;
    VoloProva& v = b.v;
    const Rettangolo r = b.pagina();
    REQUIRE(r.w > 0);
    REQUIRE(v.rotta().size() == 4);
    // etichette di questa pagina e aiuti
    auto etichette = v.strumenti().tasti_mfd[0];
    CHECK(etichette[4].testo == "SAU");
    CHECK(etichette[5].testo == "+");
    CHECK(etichette[6].testo == "−");
    CHECK(etichette[7].testo == "SEL");
    CHECK(etichette[8].testo == "SPO");   // niente scelto: non c'è da togliere, si sposta la carta
    CHECK(etichette[9].testo == "DIR");
    CHECK(etichette[9].stato == 0);       // e DIR è tenue
    CHECK(v.aiuto(0, 8).find("SPOSTANO") != std::string::npos);

    // SEL sceglie i punti in giro; TOG su B e sull'uscita non fa niente
    v.passo(tasto(7), DT);
    CHECK(v.punto_scelto() == 0);
    v.passo(tasto(7), DT);
    v.passo(tasto(7), DT);
    CHECK(v.punto_scelto() == 2);
    CHECK_FALSE(v.punto_modificabile(2));
    v.passo(tasto(8), DT);
    CHECK(v.rotta().size() == 4);
    v.passo(tasto(7), DT);
    CHECK(v.punto_scelto() == 3);
    CHECK_FALSE(v.punto_modificabile(3));
    v.passo(tasto(8), DT);
    CHECK(v.rotta().size() == 4);
    v.passo(tasto(7), DT);
    CHECK(v.punto_scelto() == -1);

    // un clic sulla carta, lontano dai punti: un punto nuovo sul tratto più vicino, e i tempi dopo di lui si rifanno
    const double t_u_prima = v.rotta().back().tempo_s;
    const int x = r.x + 64, y = r.y + 10;   // in alto al centro: sopra la fila dei punti, che sta a metà altezza
    v.passo(clic(x, y), DT);
    REQUIRE(v.rotta().size() == 5);
    int nuovo = -1;
    for (int i = 0; i < 5; ++i)
        if (v.rotta()[static_cast<std::size_t>(i)].nome == "W1") nuovo = i;
    REQUIRE(nuovo >= 0);
    CHECK(v.punto_modificabile(nuovo));
    CHECK(v.rotta()[static_cast<std::size_t>(nuovo)].y > v.rotta()[0].y);   // a nord della fila
    CHECK(v.rotta().back().tempo_s > t_u_prima);                           // la deviazione allunga il piano
    CHECK(v.rotta().back().nome == "U");
    CHECK(v.punti_passati().size() == 5);
    // col punto scelto, il clic lo sposta: e solo lui
    v.punta_torretta_su(0, 0, 0);
    v.passo(tasto(7), DT);
    while (v.punto_scelto() != nuovo) v.passo(tasto(7), DT);
    const double x_prima = v.rotta()[static_cast<std::size_t>(nuovo)].x;
    const double y_prima = v.rotta()[static_cast<std::size_t>(nuovo)].y;
    v.passo(clic(x + 20, y + 3), DT);
    CHECK(v.rotta().size() == 5);
    CHECK(v.punto_scelto() == -1);
    // la carta si riscala con la rotta: conta che il punto si sia mosso, e di quanto vuole quel clic
    CHECK(std::hypot(v.rotta()[static_cast<std::size_t>(nuovo)].x - x_prima, v.rotta()[static_cast<std::size_t>(nuovo)].y - y_prima) > 1000.0);
    // Canc toglie il punto scelto
    while (v.punto_scelto() != nuovo) v.passo(tasto(7), DT);
    ComandiBanco canc;
    canc.togli_punto = true;
    v.passo(canc, DT);
    CHECK(v.rotta().size() == 4);
    CHECK(v.punto_scelto() == -1);

    // DIR: diretti a un punto nuovo, scelto
    v.passo(clic(x, y), DT);
    REQUIRE(v.rotta().size() == 5);
    int scelto = -1;
    for (int i = 0; i < 5; ++i)
        if (v.rotta()[static_cast<std::size_t>(i)].nome == "W1") scelto = i;
    REQUIRE(scelto >= 0);
    while (v.punto_scelto() != scelto) v.passo(tasto(7), DT);
    v.passo(tasto(9), DT);
    CHECK(v.prossimo_punto() == scelto);
    // PIAN di nuovo: l'elenco degli orari, e lì un clic non cambia niente
    v.passo(tasto(2), DT);
    CHECK(v.piano_elenco());
    v.passo(clic(x, y), DT);
    CHECK(v.rotta().size() == 5);
    v.passo(tasto(2), DT);
    CHECK_FALSE(v.piano_elenco());
    // sulle altre pagine lo stesso clic non tocca la rotta
    v.passo(tasto(1), DT);
    v.passo(clic(x, y), DT);
    CHECK(v.rotta().size() == 5);
}

TEST_CASE("computer di bordo: la carta del tragitto risponde anche a 2× e a pieno schermo, come la carta F3") {
    Banco b;
    VoloProva& v = b.v;
    // a 2×: la finestra mostra la pagina, il clic vale dove la finestra sta mostrando
    const Rettangolo pg = b.pagina();
    ComandiBanco g;
    g.clic = {ClicSchermo::Tipo::ingrandisci, pg.x + 64, pg.y + 45};
    v.passo(g, DT);
    REQUIRE(v.livello_ingrandimento() == 2);
    const Rettangolo fi = v.finestra_ingrandita();
    const Rettangolo r = b.pagina();
    const int dx = (r.x - v.cockpit().zona("frontale", "mfd_s").x) * 2, dy = (r.y - v.cockpit().zona("frontale", "mfd_s").y) * 2;
    v.passo(clic(fi.x + dx + 128, fi.y + dy + 20), DT);
    CHECK(v.rotta().size() == 5);
    // a pieno schermo la pagina è ×4: la rotella dentro la finestra
    g.clic = {ClicSchermo::Tipo::ingrandisci, fi.x + 10, fi.y + 10};
    v.passo(g, DT);
    REQUIRE(v.livello_ingrandimento() == 3);
    CHECK(v.vista() == "frontale");   // il pieno schermo non è una vista
    const Rettangolo zp = v.area_carta();
    CHECK(zp.w == VoloProva::PIANO_W * 4);
    v.passo(clic(zp.x + zp.w / 2 + 60, zp.y + 20), DT);
    CHECK(v.rotta().size() == 6);
    ComandiBanco e;
    e.indietro = true;
    v.passo(e, DT);
    v.passo(e, DT);
    REQUIRE(v.livello_ingrandimento() == 1);
    // la carta di controllo, F3: tutto il teatro; il clic vale il punto del mondo che la carta mostra lì
    ComandiBanco f;
    f.vista = "carta";
    v.passo(f, DT);
    REQUIRE(v.vista() == "carta");
    const Rettangolo zc = v.cockpit().zona("carta", "carta");
    double xa, ya;
    v.carta_controllo().mondo(zc.x + zc.w / 2 + 0.5, zc.y + zc.h / 2 - 60 + 0.5, xa, ya);
    v.passo(clic(zc.x + zc.w / 2, zc.y + zc.h / 2 - 60), DT);
    REQUIRE(v.rotta().size() == 7);
    bool trovato = false;
    for (const auto& p : v.rotta())
        if (std::hypot(p.x - xa, p.y - ya) < 1.0) trovato = true;
    CHECK(trovato);
    // si possono disegnare tutte: non si deve rompere niente
    Tela t;
    for (const char* w : {"frontale", "alta", "carta", "sensore", "basso"}) {
        ComandiBanco k;
        k.vista = w;
        v.passo(k, DT);
        v.disegna(t, 0.5, {});
    }
}

TEST_CASE("computer di bordo: un punto già passato non si tocca, e i passaggi seguono la rotta cambiata") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    m.passo(invio(), DT);
    VoloProva& v = m.volo();
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    REQUIRE(v.rotta().size() == 5);
    // diretti al secondo punto: il primo resta dietro; poi un punto nuovo appena davanti all'aereo
    ComandiBanco att;
    att.mfd_attivo = true;
    m.passo(att, DT);
    m.passo(tasto(2), DT);
    m.passo(tasto(7), DT);
    m.passo(tasto(7), DT);
    REQUIRE(v.punto_scelto() == 1);
    m.passo(tasto(9), DT);
    REQUIRE(v.prossimo_punto() == 1);
    CHECK_FALSE(v.punto_modificabile(0));
    const auto& s = v.aereo().stato();
    const double dx = std::sin(v.aereo().prua() * 3.14159265 / 180.0), dy = std::cos(v.aereo().prua() * 3.14159265 / 180.0);
    v.clic_piano(s.x + 2500.0 * dx, s.y + 2500.0 * dy, 1.0);
    REQUIRE(v.rotta().size() == 6);
    int w = -1;
    for (int i = 0; i < 6; ++i)
        if (v.rotta()[static_cast<std::size_t>(i)].nome == "W1") w = i;
    REQUIRE(w == 1);                  // prima del punto a cui si stava andando
    CHECK(v.prossimo_punto() == 1);   // è lui, ora, il prossimo
    for (int i = 0; i < 300 && v.prossimo_punto() == 1; ++i) m.passo({}, DT);
    CHECK(v.prossimo_punto() == 2);
    // la missione se ne accorge: «punto W1» in cronologia, passaggi allineati alla rotta di adesso
    REQUIRE(m.missione().passaggi().size() == 6);
    CHECK(m.missione().passaggi()[1] > 0.0);
    bool evento = false;
    for (const auto& e : m.missione().eventi()) evento = evento || e.testo.rfind("punto W1", 0) == 0;
    CHECK(evento);
    bool nota = false;
    for (const auto& e : v.registro()) nota = nota || e.testo == "ROTTA: NUOVO PUNTO W1";
    CHECK(nota);
}

TEST_CASE("computer di bordo: il piano del briefing si cambia sulla carta, vola, va sul nastro e torna uguale") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    const Rettangolo r = ScenaMissione::CARTA_BRIEFING;
    Tela t;
    // un clic sulla carta: un punto nuovo; fuori dalla carta: niente
    m.passo(clic(r.x + r.w / 2, r.y + 12), DT);
    CHECK(m.volo().rotta().size() == 6);
    m.disegna(t, 0.0, {});
    m.passo(clic(5, 5), DT);
    CHECK(m.volo().rotta().size() == 6);
    // R torna al piano dell'ordine, e di nuovo si può cambiare
    ComandiBanco rr;
    rr.volo.riparti = true;
    m.passo(rr, DT);
    CHECK(m.volo().rotta().size() == 5);
    m.passo(clic(r.x + r.w / 2, r.y + 12), DT);
    m.passo(clic(r.x + r.w / 3, r.y + 20), DT);
    REQUIRE(m.volo().rotta().size() == 7);
    m.disegna(t, 0.0, {});
    // sopra un punto lo sceglie, Canc lo toglie; B e l'uscita restano
    const auto piano_prima = m.volo().rotta();
    const std::string via = m.volo().rotta()[1].nome;
    (void)via;
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    REQUIRE(m.volo().rotta().size() == 7);
    CHECK(m.volo().registro().empty());   // il tavolo non lascia traccia nel registro del volo
    CHECK(m.registro().testa.piano.size() == 7);
    // si vola un po' cambiando ancora la rotta, con clic e tasti che vanno sul nastro
    ComandiBanco att;
    att.mfd_attivo = true;
    m.passo(att, DT);
    m.passo(tasto(2), DT);
    Rettangolo pg;
    for (const auto& z : m.volo().cockpit().zone_dinamiche(m.volo().vista()))
        if (z.id == "mfd_s") pg = z.r;
    for (int i = 0; i < 600; ++i) m.passo({}, DT);
    m.passo(clic(pg.x + 90, pg.y + 8), DT);
    REQUIRE(m.volo().rotta().size() == 8);
    m.passo(clic(pg.x + 20, pg.y + 55), DT);
    for (int i = 0; i < 300; ++i) {
        ComandiBanco k;
        if (i == 10) k.circuito = true;
        m.passo(k, DT);
    }
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    m.disegna(t, 0.0, {});   // il debriefing con la rotta cambiata
    // il nastro, passato dal file: stessa rotta, stesso volo, anche guardando altrove
    ScenaReplay rp(DATI, RegistroComandi::da_byte(m.registro().in_byte()));
    REQUIRE(rp.nastro().testa.piano.size() == 7);
    rp.completa();
    CHECK_FALSE(rp.divergenza());
    rp.scegli_vista("frontale");
    rp.salta(rp.durata() / 2.0);
    rp.completa();
    rp.disegna(t, 1.0, {});
    rp.salta(rp.durata());
    rp.completa();
    CHECK(rp.impronta() == m.impronta());
    CHECK(rp.dal_vivo().volo().rotta().size() == m.volo().rotta().size());
    // un piano alterato nel file si denuncia
    RegistroComandi alt = RegistroComandi::da_byte(m.registro().in_byte());
    alt.testa.piano[1].x += 500.0;
    ScenaReplay ra(DATI, alt);
    ra.completa();
    CHECK(ra.divergenza());
    // e la missione dopo riparte dal piano scelto
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(m.volo().rotta().size() == 7);
}

TEST_CASE("computer di bordo: un volo col piano dell'ordine non cambia il volo del pilota di prova") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    PilotaProva::regole(m.opzioni_gioco().regole);   // dal nodo 74: non ti abbattono
    m.passo(invio(), DT);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo()), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.missione().fine() == FineMissione::rientro);
    CHECK(m.missione().voto() == 3);
    CHECK(m.volo().rotta().size() == 5);
    CHECK(m.volo().impatti().size() == 1);
}

TEST_CASE("circuitazione: gira attorno al punto, alla quota e al raggio voluti") {
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 2500.0, 90.0);
    const auto& s = v.aereo().stato();
    const double z0 = s.z;
    // il punto a 6 km a destra dell'aereo: senso orario; il raggio è la distanza
    v.imposta_rotta({{"C", s.x, s.y - 6000.0, -1.0, 1}}, 500.0);
    ComandiBanco c;
    c.circuito = true;
    v.passo(c, DT);
    REQUIRE(v.aereo().modo_sau() == ModoSau::circuito);
    const auto k = v.aereo().circuito();
    CHECK(k.verso == 1);
    CHECK(k.raggio == doctest::Approx(6000.0).epsilon(0.02));
    CHECK(v.aiuto(0, 0).empty() == false);
    double r_min = 1e9, r_max = 0.0, dz = 0.0, inc = 0.0;
    double giri = 0.0, prua = v.aereo().prua();
    for (int i = 0; i < 60 * 240; ++i) {
        v.passo({}, DT);
        giri += std::remainder(v.aereo().prua() - prua, 360.0) / 360.0;
        prua = v.aereo().prua();
        if (i > 60 * 30) {
            const double r = std::hypot(s.x - k.x, s.y - k.y);
            r_min = std::min(r_min, r), r_max = std::max(r_max, r);
            dz = std::max(dz, std::abs(s.z - z0));
            inc = std::max(inc, std::abs(v.aereo().rollio()));
        }
    }
    CAPTURE(r_min);
    CAPTURE(r_max);
    CAPTURE(dz);
    CAPTURE(inc);
    CAPTURE(giri);
    CHECK(r_min > 5700.0);
    CHECK(r_max < 6300.0);
    CHECK(dz < 40.0);
    CHECK(inc < 56.0);
    CHECK(giri > 1.0);   // orario: la prua cresce
    CHECK(v.aereo().modo_sau() == ModoSau::circuito);
    // il raggio si cambia dalla pagina SAU, e l'aereo ci va; VER gira dall'altra parte
    ComandiBanco m;
    m.mfd_attivo = true;
    v.passo(m, DT);
    v.passo(tasto(4), DT);
    REQUIRE(v.pagina_mfd(0) == VoloProva::SAU);
    Tela t;
    v.disegna(t, 0.5, {});
    CHECK(v.strumenti().tasti_mfd[0][6].stato == 2);
    CHECK(v.strumenti().tasti_mfd[0][7].testo == "RAG");
    CHECK(v.strumenti().tasti_mfd[0][8].testo == "R+");
    for (int i = 0; i < 4; ++i) v.passo(tasto(8), DT);
    CHECK(v.aereo().circuito().raggio == doctest::Approx(k.raggio + 2000.0));
    for (int i = 0; i < 60 * 90; ++i) v.passo({}, DT);
    CHECK(std::hypot(s.x - k.x, s.y - k.y) == doctest::Approx(k.raggio + 2000.0).epsilon(0.05));
    // il selettore: raggio, quota, verso. Sul verso, + è orario e − antiorario
    v.passo(tasto(7), DT);
    v.passo(tasto(7), DT);
    REQUIRE(v.regola_cerchio() == VoloProva::CERCHIO_VERSO);
    v.disegna(t, 0.5, {});
    CHECK(v.strumenti().tasti_mfd[0][7].testo == "VER");
    v.passo(tasto(9), DT);
    CHECK(v.aereo().circuito().verso == -1);
    // prima deve voltarsi: si esce dal cerchio e ci si rientra nel verso nuovo
    for (int i = 0; i < 60 * 120; ++i) v.passo({}, DT);
    giri = 0.0, prua = v.aereo().prua();
    for (int i = 0; i < 60 * 90; ++i) {
        v.passo({}, DT);
        giri += std::remainder(v.aereo().prua() - prua, 360.0) / 360.0;
        prua = v.aereo().prua();
    }
    CAPTURE(giri);
    CHECK(giri < -0.2);
    CHECK(std::hypot(s.x - k.x, s.y - k.y) == doctest::Approx(k.raggio + 2000.0).epsilon(0.1));
    // la cloche scollega, O scollega
    ComandiBanco cl;
    cl.volo.cloche_analogica = true;
    cl.volo.cloche_x = 0.5;
    v.passo(cl, DT);
    CHECK(v.aereo().modo_sau() == ModoSau::spento);
    v.passo(c, DT);
    CHECK(v.aereo().modo_sau() == ModoSau::circuito);
    v.passo(c, DT);   // il tasto gira: cerchio, ippodromo, spento
    REQUIRE(v.ippodromo().attivo);
    v.passo(c, DT);
    CHECK_FALSE(v.ippodromo().attivo);
    CHECK(v.aereo().modo_sau() == ModoSau::spento);
}

TEST_CASE("circuitazione: col raggio troppo stretto l'inclinazione resta al limite e il volo regge") {
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 2500.0, 90.0);
    const auto& s = v.aereo().stato();
    const double z0 = s.z;
    v.imposta_rotta({{"C", s.x, s.y - 1500.0, -1.0, 1}}, 500.0);
    ComandiBanco c;
    c.circuito = true;
    v.passo(c, DT);
    const auto k = v.aereo().circuito();
    double inc = 0.0, dz = 0.0, r_max = 0.0, r_min = 1e9;
    for (int i = 0; i < 60 * 240; ++i) {
        v.passo({}, DT);
        if (i > 60 * 120) {
            inc = std::max(inc, std::abs(v.aereo().rollio()));
            dz = std::max(dz, std::abs(s.z - z0));
            const double r = std::hypot(s.x - k.x, s.y - k.y);
            r_max = std::max(r_max, r), r_min = std::min(r_min, r);
        }
    }
    CAPTURE(inc);
    CAPTURE(dz);
    CAPTURE(r_min);
    CAPTURE(r_max);
    CHECK(inc < 57.0);
    CHECK(dz < 80.0);
    CHECK_FALSE(v.schiantato());
    CHECK(v.aereo().modo_sau() == ModoSau::circuito);
    // resta sul cerchio più stretto volabile: più la velocità cala nella virata stretta, più si stringe. L'aereo non stalla
    CAPTURE(v.aereo().stato().u);
    CHECK(r_min > 1500.0);
    CHECK(r_max < 6000.0);
    CHECK(v.aereo().stato().u > 120.0);
}

TEST_CASE("circuitazione: attorno al punto che la torretta guarda, che però da bassi resta fuori dal brandeggio") {
    // inclinati attorno a un punto, il punto cade lungo l'ala interna, non sotto la pancia: è per questo che l'AC-130 spara dal fianco.
    // La torretta è ventrale: sotto v²/g sul punto, qualunque sia il raggio, il punto sta sopra il piano della pancia e lei lo perde (prove_hud.cpp)
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 2500.0, 90.0);
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, DT);
    for (int i = 0; i < 5 * 60; ++i) v.passo({}, DT);
    REQUIRE(v.torretta_fuori());
    const auto& s = v.aereo().stato();
    const double tx = s.x + 1000.0, ty = s.y - 4200.0;
    v.punta_torretta_su(tx, ty, v.terreno().quota(tx, ty));
    for (int i = 0; i < 2; ++i) v.passo({}, DT);
    ComandiBanco o;
    o.circuito = true;
    v.passo(o, DT);
    REQUIRE(v.aereo().modo_sau() == ModoSau::circuito);
    CHECK(v.aereo().circuito().x == doctest::Approx(tx));
    CHECK(v.aereo().circuito().y == doctest::Approx(ty));
    CHECK(v.aereo().circuito().verso == 1);   // a destra
    for (int i = 0; i < 60 * 120; ++i) v.passo({}, DT);
    CHECK(v.aereo().modo_sau() == ModoSau::circuito);
    const auto guardato = v.punto_guardato();
    CHECK((!guardato || std::hypot((*guardato)[0] - tx, (*guardato)[1] - ty) > 500.0));
    // il cerchio regge comunque
    CHECK(std::hypot(s.x - tx, s.y - ty) == doctest::Approx(v.aereo().circuito().raggio).epsilon(0.1));
}

TEST_CASE("computer di bordo: la carta della pagina PIAN ha zoom e pan, e i clic restano giusti") {
    Banco b;
    VoloProva& v = b.v;
    const Rettangolo a = v.area_carta();
    REQUIRE(a.w == VoloProva::PIANO_W);
    REQUIRE(a.h == VoloProva::PIANO_H);
    double cx0, cy0, sc0;
    v.griglia_piano(cx0, cy0, sc0);
    // da dove un punto del mondo cade sullo schermo: la stessa regola del disegno
    const auto schermo = [&](double x, double y, int& px, int& py) {
        double cx, cy, sc;
        v.griglia_piano(cx, cy, sc);
        px = a.x + static_cast<int>(std::lround(VoloProva::PIANO_W / 2.0 + (x - cx) / sc));
        py = a.y + static_cast<int>(std::lround(VoloProva::PIANO_H / 2.0 - (y - cy) / sc));
    };
    CHECK(v.zoom_piano() == 0);
    CHECK(v.strumenti().tasti_mfd[0][6].stato == 0);   // − tenue: è già tutto il tragitto
    // + stringe: ogni gradino raddoppia, fino al massimo
    v.passo(tasto(5), DT);
    CHECK(v.zoom_piano() == 1);
    double cx, cy, sc;
    v.griglia_piano(cx, cy, sc);
    CHECK(sc == doctest::Approx(sc0 / 2.0).epsilon(0.02));
    for (int i = 0; i < 6; ++i) v.passo(tasto(5), DT);
    CHECK(v.zoom_piano() == VoloProva::PIANO_ZOOM_MAX);
    CHECK(v.strumenti().tasti_mfd[0][5].stato == 0);
    for (int i = 0; i < 3; ++i) v.passo(tasto(6), DT);
    CHECK(v.zoom_piano() == 1);
    // il pan: la carta segue il mouse. 20 pixel a destra e 10 in giù: il centro va a ovest e a nord
    double px0, py0, sc1;
    v.griglia_piano(px0, py0, sc1);
    ComandiBanco t;
    t.carta_dx = 20;
    t.carta_dy = 10;
    v.passo(t, DT);
    double px1, py1, sc2;
    v.griglia_piano(px1, py1, sc2);
    CHECK(px1 == doctest::Approx(px0 - 20.0 * sc1).epsilon(0.001));
    CHECK(py1 == doctest::Approx(py0 + 10.0 * sc1).epsilon(0.001));
    // il clic su un punto, a carta spostata e ingrandita, sceglie proprio quello: e un clic altrove mette il punto dove si è cliccato
    int sx, sy;
    schermo(v.rotta()[0].x, v.rotta()[0].y, sx, sy);
    if (sx >= a.x && sy >= a.y && sx < a.x + a.w && sy < a.y + a.h) {
        v.passo(clic(sx, sy), DT);
        CHECK(v.punto_scelto() == 0);
        v.passo(clic(sx, sy), DT);
        CHECK(v.punto_scelto() == -1);
    }
    const int qx = a.x + 100, qy = a.y + 12;
    double gx, gy, gs;
    v.griglia_piano(gx, gy, gs);
    const double mx = gx + (qx - a.x - VoloProva::PIANO_W / 2.0) * gs, my = gy - (qy - a.y - VoloProva::PIANO_H / 2.0) * gs;
    const std::size_t n = v.rotta().size();
    v.passo(clic(qx, qy), DT);
    REQUIRE(v.rotta().size() == n + 1);
    bool trovato = false;
    for (const auto& p : v.rotta())
        if (p.nome == "W1") trovato = std::hypot(p.x - mx, p.y - my) < 2.0 * gs;
    CHECK(trovato);
    // anche a zoom 0 la carta si sposta: − torna alla scala di tutto il tragitto
    v.passo(tasto(6), DT);
    CHECK(v.zoom_piano() == 0);
    double fx, fy, fs;
    v.griglia_piano(fx, fy, fs);
    v.passo(t, DT);
    double ex, ey, es;
    v.griglia_piano(ex, ey, es);
    CHECK(ex < fx);
    // non si esce dal teatro, per quanto si trascini
    v.passo(tasto(5), DT);
    t.carta_dx = 100000;
    t.carta_dy = 0;
    for (int i = 0; i < 20; ++i) v.passo(t, DT);
    double lx, ly, ls;
    v.griglia_piano(lx, ly, ls);
    CHECK(lx >= v.terreno().ovest());
    CHECK(lx <= v.terreno().est());
    // sulle altre pagine, o sull'elenco, l'area non c'è: il destro resta la leva
    v.passo(tasto(2), DT);
    CHECK(v.piano_elenco());
    CHECK(v.area_carta().w == 0);
    v.passo(tasto(2), DT);
    CHECK(v.area_carta().w > 0);
    v.passo(tasto(1), DT);
    CHECK(v.area_carta().w == 0);
    // a 2× l'area è raddoppiata, e la griglia vale due pixel
    v.passo(tasto(2), DT);
    const Rettangolo pz = b.pagina();
    ComandiBanco g;
    g.clic = {ClicSchermo::Tipo::ingrandisci, pz.x + 64, pz.y + 45};
    v.passo(g, DT);
    REQUIRE(v.livello_ingrandimento() == 2);
    CHECK(v.area_carta().w == VoloProva::PIANO_W * 2);
    const Rettangolo fz = v.finestra_ingrandita();
    double dx0, dy0, ds0;
    v.griglia_piano(dx0, dy0, ds0);
    ComandiBanco w;
    w.carta_dx = -20;   // via dal limite a cui l'ha portata il trascinamento di prima
    v.passo(w, DT);
    double dx1, dy1, ds1;
    v.griglia_piano(dx1, dy1, ds1);
    CHECK(dx1 == doctest::Approx(dx0 + 10.0 * ds0).epsilon(0.001));
    // a pieno schermo ×4
    g.clic = {ClicSchermo::Tipo::ingrandisci, fz.x + 10, fz.y + 10};
    v.passo(g, DT);
    REQUIRE(v.livello_ingrandimento() == 3);
    CHECK(v.area_carta().w == VoloProva::PIANO_W * 4);
    Tela tela;
    v.disegna(tela, 0.5, {});
}

TEST_CASE("computer di bordo: zoom e pan vanno sul nastro: un clic dopo lo zoom si rigioca uguale") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    m.passo(invio(), DT);
    ComandiBanco att;
    att.mfd_attivo = true;
    m.passo(att, DT);
    m.passo(tasto(2), DT);
    m.passo(tasto(5), DT);
    m.passo(tasto(5), DT);
    ComandiBanco t;
    t.carta_dx = 15;
    t.carta_dy = -9;
    m.passo(t, DT);
    const Rettangolo a = m.volo().area_carta();
    m.passo(clic(a.x + 90, a.y + 10), DT);
    REQUIRE(m.volo().rotta().size() == 6);
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    ScenaReplay r(DATI, RegistroComandi::da_byte(m.registro().in_byte()));
    r.completa();
    CHECK_FALSE(r.divergenza());
    r.salta(r.durata());
    r.completa();
    CHECK(r.impronta() == m.impronta());
    REQUIRE(r.dal_vivo().volo().rotta().size() == 6);
    for (std::size_t i = 0; i < 6; ++i) CHECK(r.dal_vivo().volo().rotta()[i].x == m.volo().rotta()[i].x);
}

// --- la rotta del SAU (nodo 11) ---
namespace {
// quattro punti a zig-zag, in quota, in una zona dove il terreno non arriva a 3000 m di quota
struct VoloSau {
    VoloProva v{DATI};
    VoloSau() {
        // la rotta passa sopra la batteria I-HAWK: dal nodo 74 le schegge del MIM-23B fermano il volo, e qui si prova il SAU
        RegoleVolo r;
        r.danni = 2;
        v.imposta_regole(r);
        v.imposta_partenza(50.53, 9.55, 2500.0, 90.0);
        const auto& s = v.aereo().stato();
        v.imposta_rotta({{"1", s.x + 15000.0, s.y + 4000.0, 60.0, 1},
                         {"2", s.x + 30000.0, s.y - 8000.0, 130.0, 2},
                         {"B", s.x + 45000.0, s.y + 6000.0, 200.0, 3},
                         {"U", s.x + 62000.0, s.y, 280.0, 4}},
                        2000.0);
        ComandiBanco m;
        m.mfd_attivo = true;
        v.passo(m, DT);
        v.passo(tasto(4), DT);
        REQUIRE(v.pagina_mfd(0) == VoloProva::SAU);
    }
    void avanti(double sec) {
        for (int i = 0; i < static_cast<int>(sec * 60.0); ++i) v.passo({}, DT);
    }
};
}  // namespace

TEST_CASE("SAU: la rotta segue i punti del piano in ordine, alla quota impostata, e alla fine resta in quota") {
    VoloSau b;
    VoloProva& v = b.v;
    CHECK(v.aereo().modo_sau() == ModoSau::spento);
    CHECK(v.strumenti().tasti_mfd[0][5].testo == "ROT");
    CHECK(v.strumenti().tasti_mfd[0][5].lungo == "ROTTA");
    CHECK(v.strumenti().tasti_mfd[0][8].stato == 0);   // Q+ tenue: nessun modo che tenga la quota
    const auto& s = v.aereo().stato();
    const double z0 = s.z;
    v.passo(tasto(5), DT);
    REQUIRE(v.aereo().modo_sau() == ModoSau::rotta);
    CHECK(v.aereo().quota_impostata() == doctest::Approx(z0).epsilon(0.001));
    double dz = 0.0, incl = 0.0;
    int prossimo = 0;
    bool in_ordine = true;
    Tela t;
    for (int i = 0; i < 60 * 400 && v.aereo().modo_sau() == ModoSau::rotta; ++i) {
        v.passo({}, DT);
        if (i > 60 * 3) dz = std::max(dz, std::abs(s.z - z0));
        incl = std::max(incl, std::abs(v.aereo().rollio()));
        if (v.prossimo_punto() < prossimo) in_ordine = false;
        prossimo = v.prossimo_punto();
        if (i % 600 == 0) v.disegna(t, 0.5, {});
    }
    CAPTURE(dz);
    CAPTURE(incl);
    CHECK(in_ordine);
    CHECK(v.prossimo_punto() == 4);
    for (const double p : v.punti_passati()) CHECK(p > 0.0);
    CHECK(dz < 60.0);
    CHECK(incl < 45.0);
    // finiti i punti: ali livellate e la stessa quota, e lo dice
    CHECK(v.aereo().modo_sau() == ModoSau::quota);
    CHECK(v.aereo().quota_impostata() == doctest::Approx(z0).epsilon(0.001));
    bool detto = false;
    for (const auto& r : v.registro()) detto = detto || r.testo == "ROTTA FINITA: SAU IN QUOTA";
    CHECK(detto);
    b.avanti(40.0);
    CHECK(std::abs(v.aereo().rollio()) < 3.0);
    CHECK(std::abs(s.z - z0) < 60.0);
}

TEST_CASE("SAU: col calcolatore in RIT la ROTTA va alla Sosna e sopra la base ci gira attorno; il piano resta dov'era (0.72.4)") {
    VoloProva v{DATI};
    v.imposta_partenza(50.81, 11.10, 2500.0, 90.0);   // 18 km a est della base, con la prua dall'altra parte
    const auto& s = v.aereo().stato();
    v.imposta_rotta({{"1", s.x + 30000.0, s.y, -1.0, 1}}, 2000.0);
    const PistaGuida base = v.pista_sosna();
    REQUIRE_FALSE(base.nome.empty());
    v.prova_pannello("nav_modo", 2);
    REQUIRE(v.rientro_base());
    ComandiBanco m;
    m.mfd_attivo = true;
    v.passo(m, DT);
    v.passo(tasto(4), DT);
    REQUIRE(v.pagina_mfd(0) == VoloProva::SAU);
    v.passo(tasto(5), DT);
    REQUIRE(v.aereo().modo_sau() == ModoSau::rotta);
    const double d0 = std::hypot(base.x - s.x, base.y - s.y);
    for (int i = 0; i < 60 * 240 && v.aereo().modo_sau() == ModoSau::rotta; ++i) v.passo({}, DT);
    CHECK(v.aereo().modo_sau() == ModoSau::circuito);
    CHECK(std::hypot(base.x - s.x, base.y - s.y) < 4000.0);
    CHECK(d0 > 15000.0);
    CHECK(v.prossimo_punto() == 0);
    bool detto = false;
    for (const auto& r : v.registro()) detto = detto || r.testo == "RIT: SULLA BASE, SAU IN CIRCUITAZIONE";
    CHECK(detto);
    // e ci resta sopra
    for (int i = 0; i < 60 * 60; ++i) v.passo({}, DT);
    CHECK(std::hypot(base.x - s.x, base.y - s.y) < 5000.0);
}

TEST_CASE("SAU: la quota si cambia a passi di 100 m, in salita morbida, e passa fra i modi senza saltare") {
    VoloSau b;
    VoloProva& v = b.v;
    const auto& s = v.aereo().stato();
    v.passo(tasto(7), DT);   // QUOTA
    REQUIRE(v.aereo().modo_sau() == ModoSau::quota);
    CHECK(v.strumenti().tasti_mfd[0][7].stato == 2);
    const double z0 = v.aereo().quota_impostata();
    // a multipli tondi
    v.passo(tasto(8), DT);
    const double q1 = v.aereo().quota_impostata();
    CHECK(q1 > z0);
    CHECK(q1 - z0 <= 100.0);
    CHECK(std::fmod(q1, 100.0) == doctest::Approx(0.0));
    for (int i = 0; i < 4; ++i) v.passo(tasto(8), DT);
    CHECK(v.aereo().quota_impostata() == doctest::Approx(q1 + 400.0));
    double nz_max = 0.0;
    for (int i = 0; i < 60 * 90; ++i) {
        v.passo({}, DT);
        nz_max = std::max(nz_max, v.aereo().nz());
    }
    CAPTURE(nz_max);
    CHECK(std::abs(s.z - (q1 + 400.0)) < 25.0);
    CHECK(nz_max < 2.2);   // non una tirata
    v.passo(tasto(9), DT);
    CHECK(v.aereo().quota_impostata() == doctest::Approx(q1 + 300.0));
    // dalla quota alla rotta, e dalla rotta al cerchio e di nuovo: la quota impostata resta
    const double q = v.aereo().quota_impostata();
    v.passo(tasto(5), DT);
    CHECK(v.aereo().modo_sau() == ModoSau::rotta);
    CHECK(v.aereo().quota_impostata() == doctest::Approx(q));
    v.passo(tasto(6), DT);
    CHECK(v.aereo().modo_sau() == ModoSau::circuito);
    CHECK(v.aereo().quota_impostata() == doctest::Approx(q));
    CHECK(v.strumenti().tasti_mfd[0][7].testo == "RAG");
    CHECK(v.strumenti().tasti_mfd[0][8].testo == "R+");
    v.passo(tasto(5), DT);
    CHECK(v.aereo().modo_sau() == ModoSau::rotta);
    CHECK(v.aereo().quota_impostata() == doctest::Approx(q));
    // QUOTA durante la rotta: smette di seguire i punti, e tiene quella quota
    v.passo(tasto(7), DT);
    CHECK(v.aereo().modo_sau() == ModoSau::quota);
    CHECK(v.aereo().quota_impostata() == doctest::Approx(q));
    // di nuovo QUOTA, o ROTTA da accesa: spento
    v.passo(tasto(7), DT);
    CHECK(v.aereo().modo_sau() == ModoSau::spento);
    v.passo(tasto(5), DT);
    v.passo(tasto(5), DT);
    CHECK(v.aereo().modo_sau() == ModoSau::spento);
}

TEST_CASE("SAU: un punto troppo stretto si sorvola lo stesso, senza girargli attorno, e la rotta cambiata si segue") {
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 2500.0, 90.0);
    const auto& s = v.aereo().stato();
    // un punto 3 km a destra, dentro il cerchio di virata; poi uno lontano
    v.imposta_rotta({{"1", s.x, s.y - 3000.0, -1.0, 1}, {"2", s.x + 30000.0, s.y, -1.0, 2}}, 500.0);
    ComandiBanco m;
    m.mfd_attivo = true;
    v.passo(m, DT);
    v.passo(tasto(4), DT);
    v.passo(tasto(5), DT);
    // non si segna passato senza esserci stati: l'aereo si allontana dritto, torna e lo sorvola
    double piu_vicino = 1e9;
    const double px = v.rotta()[0].x, py = v.rotta()[0].y;
    int passi_primo = 0;
    for (; passi_primo < 60 * 240 && v.prossimo_punto() == 0; ++passi_primo) {
        v.passo({}, DT);
        piu_vicino = std::min(piu_vicino, std::hypot(px - s.x, py - s.y));
    }
    REQUIRE(v.prossimo_punto() == 1);
    MESSAGE("punto a 3 km di lato: passato dopo ", passi_primo / 60.0, " s");
    CHECK(piu_vicino <= 2000.0);
    CHECK(passi_primo > 60 * 20);
    // il punto si sposta in volo: il SAU ci va subito
    v.clic_piano(s.x + 20000.0, s.y + 20000.0, 1.0);   // nuovo punto prima del 2
    REQUIRE(v.rotta()[1].nome == "W1");
    for (int i = 0; i < 60 * 50; ++i) v.passo({}, DT);
    const double b = std::atan2(v.rotta()[1].x - s.x, v.rotta()[1].y - s.y) * 180.0 / 3.14159265358979;
    if (v.prossimo_punto() == 1) CHECK(std::abs(std::remainder(b - v.aereo().prua(), 360.0)) < 12.0);
    // la cloche scollega, H passa all'orizzonte
    ComandiBanco c;
    c.volo.cloche_analogica = true;
    c.volo.cloche_y = 0.5;
    v.passo(c, DT);
    CHECK(v.aereo().modo_sau() == ModoSau::spento);
    v.passo(tasto(5), DT);
    REQUIRE(v.aereo().modo_sau() == ModoSau::rotta);
    ComandiBanco h;
    h.volo.orizzonte = true;
    v.passo(h, DT);
    CHECK(v.aereo().modo_sau() == ModoSau::orizzonte);
}

TEST_CASE("SAU: la missione intera in ROTTA arriva all'uscita, e il nastro la ripete") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    m.passo(invio(), DT);
    VoloProva& v = m.volo();
    ComandiBanco a;
    a.mfd_attivo = true;
    m.passo(a, DT);
    m.passo(tasto(4), DT);
    m.passo(tasto(7), DT);   // QUOTA
    for (int i = 0; i < 15; ++i) m.passo(tasto(8), DT);   // alto sopra le colline: il SAU non guarda il terreno
    for (int i = 0; i < 60 * 30; ++i) m.passo({}, DT);
    m.passo(tasto(5), DT);
    REQUIRE(v.aereo().modo_sau() == ModoSau::rotta);
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo({}, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CAPTURE(static_cast<int>(m.missione().fine()));
    CHECK((m.missione().fine() == FineMissione::rientro || m.missione().fine() == FineMissione::abbattuto));
    ScenaReplay r(DATI, RegistroComandi::da_byte(m.registro().in_byte()));
    r.completa();
    CHECK_FALSE(r.divergenza());
}

TEST_CASE("SAU: in cerchio si sceglie la quota di stazionamento, e l'aereo ci va continuando a girare") {
    VoloProva v(DATI);
    v.imposta_partenza(50.75, 9.3, 1500.0, 100.0);
    ComandiBanco m;
    m.mfd_attivo = true;
    v.passo(m, DT);
    auto premi = [&](int n) {
        ComandiBanco c;
        c.mfd_tasto = n;
        v.passo(c, DT);
    };
    premi(4);
    REQUIRE(v.pagina_mfd(0) == VoloProva::SAU);
    // il punto del cerchio: dove guarda la torretta, 6 km davanti
    constexpr double DAVANTI_S = 25.0;
    ComandiBanco fuori;
    fuori.torretta = true;
    v.passo(fuori, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
    REQUIRE(v.torretta_fuori());
    const auto& a = v.aereo().stato();
    const auto dir = v.aereo().verso_mondo({a.u, a.v, a.w});
    const double px = a.x + dir[0] * DAVANTI_S, py = a.y + dir[1] * DAVANTI_S;
    v.punta_torretta_su(px, py, v.terreno().quota(px, py));
    premi(6);
    REQUIRE(v.aereo().modo_sau() == ModoSau::circuito);
    for (int i = 0; i < 60 * 30; ++i) v.passo({}, DT);
    const auto k = v.aereo().circuito();
    CHECK(v.regola_cerchio() == VoloProva::CERCHIO_RAGGIO);   // si comincia dal raggio: chi non tocca il selettore non vede differenze
    const double q0 = v.aereo().quota_impostata();
    premi(8);
    CHECK(v.aereo().quota_impostata() == doctest::Approx(q0));
    CHECK(v.aereo().circuito().raggio == doctest::Approx(k.raggio + 500.0));
    premi(9);
    premi(7);
    REQUIRE(v.regola_cerchio() == VoloProva::CERCHIO_QUOTA);
    Tela t;
    v.disegna(t, 0.5, {});
    CHECK(v.strumenti().tasti_mfd[0][7].testo == "QUO");
    CHECK(v.strumenti().tasti_mfd[0][8].testo == "Q+");
    // più 500 m: a multipli tondi; il raggio non si muove
    for (int i = 0; i < 5; ++i) premi(8);
    const double q1 = v.aereo().quota_impostata();
    CHECK(q1 > q0 + 400.0);
    CHECK(q1 <= q0 + 500.0);
    CHECK(std::fmod(q1, 100.0) == doctest::Approx(0.0));
    CHECK(v.aereo().circuito().raggio == doctest::Approx(k.raggio));
    double giri = 0.0, prua = v.aereo().prua();
    for (int i = 0; i < 60 * 120; ++i) {
        v.passo({}, DT);
        giri += std::remainder(v.aereo().prua() - prua, 360.0) / 360.0;
        prua = v.aereo().prua();
    }
    const auto& s = v.aereo().stato();
    CHECK(v.aereo().modo_sau() == ModoSau::circuito);
    CHECK(std::abs(s.z - q1) < 25.0);
    CHECK(std::abs(giri) > 0.5);
    // e si scende
    for (int i = 0; i < 3; ++i) premi(9);
    for (int i = 0; i < 60 * 60; ++i) v.passo({}, DT);
    CHECK(std::abs(s.z - (q1 - 300.0)) < 25.0);
    // un terzo tocco torna al raggio passando per il verso
    premi(7);
    CHECK(v.regola_cerchio() == VoloProva::CERCHIO_VERSO);
    premi(7);
    CHECK(v.regola_cerchio() == VoloProva::CERCHIO_RAGGIO);
}

TEST_CASE("SAU: l'ippodromo sul punto scelto, con le gambe e le curve che dice, la quota impostata e la torretta che tiene il punto sulla gamba") {
    VoloProva v(DATI);
    // lontano dalla difesa
    const double px = -35000.0, py = 22000.0, zp = v.terreno().quota(px, py);
    v.aereo_prova().inizia(px - 15000.0, py, zp + 3000.0, 90.0, 236.0, 4650.0);
    ComandiBanco m;
    m.mfd_attivo = true;
    v.passo(m, DT);
    auto premi = [&](int n) {
        ComandiBanco c;
        c.mfd_tasto = n;
        v.passo(c, DT);
    };
    premi(4);
    REQUIRE(v.pagina_mfd(0) == VoloProva::SAU);
    ComandiBanco q;
    q.volo.quota = true;
    q.torretta = true;
    v.passo(q, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
    REQUIRE(v.torretta_fuori());
    v.punta_torretta_su(px, py, zp);
    // CIR gira: cerchio, ippodromo sullo stesso punto, spento
    premi(6);
    REQUIRE(v.aereo().modo_sau() == ModoSau::circuito);
    CHECK_FALSE(v.ippodromo().attivo);
    premi(6);
    REQUIRE(v.ippodromo().attivo);
    CHECK(v.ippodromo().x == doctest::Approx(px));
    Tela t;
    v.disegna(t, 0.5, {});
    CHECK(v.strumenti().tasti_mfd[0][6].testo == "IPP");
    // quota impostata e misure
    premi(7);
    REQUIRE(v.regola_cerchio() == VoloProva::CERCHIO_QUOTA);
    for (int i = 0; i < 3; ++i) premi(8);
    const double quota = v.aereo().quota_impostata();
    CHECK(quota > zp + 3000.0);
    premi(7);
    premi(7);
    REQUIRE(v.regola_cerchio() == VoloProva::CERCHIO_LUNGHEZZA);
    for (int i = 0; i < 4; ++i) premi(8);
    CHECK(v.ippodromo().lunghezza == doctest::Approx(24000.0));
    premi(7);
    REQUIRE(v.regola_cerchio() == VoloProva::CERCHIO_RAGGIO);
    const auto& k = v.ippodromo();
    const auto& s = v.aereo().stato();
    const double nx = k.uy * k.verso, ny = -k.ux * k.verso;
    int sorvoli = 0;
    double piu_vicino = 1e9, lungo_max = 0.0, lato_max = 0.0, dz_max = 0.0;
    int sulla_gamba = 0, sul_punto = 0;
    bool vicino = false;
    for (int i = 0; i < 60 * 600; ++i) {
        v.passo({}, DT);
        const double dx = s.x - px, dy = s.y - py;
        const double d = std::hypot(dx, dy);
        piu_vicino = std::min(piu_vicino, d);
        if (d < 2000.0 && !vicino) ++sorvoli;
        vicino = d < 2000.0;
        if (i > 60 * 90) {
            lungo_max = std::max(lungo_max, std::abs(dx * k.ux + dy * k.uy));
            lato_max = std::max(lato_max, dx * nx + dy * ny);
            dz_max = std::max(dz_max, std::abs(s.z - quota));
        }
        // sull'andata, l'aereo livellato: la linea di mira cade sul punto
        if (k.fase == 0 && std::abs(v.aereo().rollio()) < 3.0 && d < 9000.0) {
            ++sulla_gamba;
            const auto g = v.punto_guardato();
            sul_punto += g && std::hypot((*g)[0] - px, (*g)[1] - py) < 100.0;
        }
    }
    MESSAGE("sorvoli ", sorvoli, ", più vicino ", piu_vicino, " m, lungo ", lungo_max, " m, di lato ", lato_max, " m, quota entro ", dz_max, " m; sulla gamba ", sul_punto, " su ", sulla_gamba);
    CHECK(v.ippodromo().attivo);
    CHECK(sorvoli >= 2);
    CHECK(piu_vicino < 300.0);
    const double r = std::max(k.raggio, 236.0 * 236.0 / (9.81 * std::tan(49.5 * std::numbers::pi / 180.0)));
    CHECK(lungo_max < k.lunghezza / 2.0 + r + 3000.0);
    CHECK(lato_max < 2.0 * r + 3000.0);
    CHECK(dz_max < 60.0);
    REQUIRE(sulla_gamba > 60 * 30);
    CHECK(static_cast<double>(sul_punto) / sulla_gamba > 0.9);   // i primi secondi dopo la curva la torretta sta ancora riprendendo il punto, a 15°/s
    // il quarto tocco di CIR spegne, e ROT da lì passa alla rotta
    premi(6);
    CHECK_FALSE(v.ippodromo().attivo);
    CHECK(v.aereo().modo_sau() == ModoSau::spento);
}

TEST_CASE("SAU: un ippodromo che uscirebbe dalla zona non parte, e resta il cerchio") {
    VoloProva v(DATI);
    const double o = v.terreno().ovest(), px = o + 3000.0, py = 0.0, zp = v.terreno().quota(px, py);
    v.aereo_prova().inizia(px + 15000.0, py, zp + 3000.0, 270.0, 236.0, 4650.0);
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, DT);
    for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
    v.punta_torretta_su(px, py, zp);
    v.comando_circuito();
    REQUIRE(v.aereo().modo_sau() == ModoSau::circuito);
    v.comando_circuito();
    CHECK_FALSE(v.ippodromo().attivo);
    bool detto = false;
    for (const auto& n : v.registro()) detto = detto || n.testo.find("IPPODROMO: FUORI") != std::string::npos;
    CHECK(detto);
}

namespace {
// la distanza da un percorso chiuso, sui suoi segmenti
double dal_tracciato(const std::vector<std::array<double, 2>>& p, double x, double y) {
    double d = 1e12;
    for (std::size_t i = 1; i < p.size(); ++i) {
        const double ax = p[i][0] - p[i - 1][0], ay = p[i][1] - p[i - 1][1], n = ax * ax + ay * ay;
        const double t = n > 0.0 ? std::clamp(((x - p[i - 1][0]) * ax + (y - p[i - 1][1]) * ay) / n, 0.0, 1.0) : 0.0;
        d = std::min(d, std::hypot(x - p[i - 1][0] - t * ax, y - p[i - 1][1] - t * ay));
    }
    return d;
}

struct IppodromoProva {
    VoloProva v{DATI};
    double px = -35000.0, py = 22000.0;
    void premi(int n) {
        ComandiBanco c;
        c.mfd_tasto = n;
        v.passo(c, DT);
    }
    IppodromoProva() {
        const double zp = v.terreno().quota(px, py);
        v.aereo_prova().inizia(px - 15000.0, py, zp + 3000.0, 90.0, 236.0, 4650.0);
        ComandiBanco m;
        m.mfd_attivo = true;
        v.passo(m, DT);
        premi(4);
        ComandiBanco q;
        q.volo.quota = true;
        q.torretta = true;
        v.passo(q, DT);
        for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
        v.punta_torretta_su(px, py, zp);
    }
};
}  // namespace

TEST_CASE("carte: il tracciato dell'ippodromo è il giro chiuso, passa sul punto, e l'aereo ci vola sopra") {
    IppodromoProva f;
    VoloProva& v = f.v;
    CHECK(v.tracciato_sau().empty());
    f.premi(6);
    REQUIRE(v.aereo().modo_sau() == ModoSau::circuito);
    {
        // il cerchio: chiuso, tutto al suo raggio dal punto
        const auto p = v.tracciato_sau();
        const auto& k = v.aereo().circuito();
        REQUIRE(p.size() > 10);
        CHECK(p.front() == p.back());
        for (const auto& q : p) CHECK(std::hypot(q[0] - k.x, q[1] - k.y) == doctest::Approx(k.raggio));
    }
    f.premi(6);
    REQUIRE(v.ippodromo().attivo);
    const auto& k = v.ippodromo();
    const auto p = v.tracciato_sau();
    REQUIRE(p.size() > 10);
    CHECK(p.front() == p.back());
    double giro = 0.0;
    for (std::size_t i = 1; i < p.size(); ++i) giro += std::hypot(p[i][0] - p[i - 1][0], p[i][1] - p[i - 1][1]);
    CHECK(giro == doctest::Approx(2.0 * k.lunghezza + 2.0 * std::numbers::pi * k.raggio).epsilon(0.002));
    CHECK(dal_tracciato(p, f.px, f.py) < 1.0);
    // le curve stanno dalla parte del verso, e il ritorno a due raggi dall'andata
    const double nx = k.uy * k.verso, ny = -k.ux * k.verso;
    CHECK(dal_tracciato(p, f.px + nx * 2.0 * k.raggio, f.py + ny * 2.0 * k.raggio) < 1.0);
    CHECK(dal_tracciato(p, f.px + k.ux * (k.lunghezza / 2.0 + k.raggio) + nx * k.raggio, f.py + k.uy * (k.lunghezza / 2.0 + k.raggio) + ny * k.raggio) < 1.0);
    CHECK(dal_tracciato(p, f.px - nx * k.raggio, f.py - ny * k.raggio) > 0.9 * k.raggio);
    // in curva il modo è il cerchio, ma sulla carta resta il giro intero
    bool in_curva = false;
    double scarto = 0.0, scarto_gambe = 0.0;
    const auto& s = v.aereo().stato();
    for (int i = 0; i < 60 * 400; ++i) {
        v.passo({}, DT);
        if (v.aereo().modo_sau() == ModoSau::circuito && !in_curva) {
            in_curva = true;
            CHECK(v.tracciato_sau().size() == p.size());
        }
        if (i > 60 * 20) {
            const double d = dal_tracciato(p, s.x, s.y);
            scarto = std::max(scarto, d);
            if (v.aereo().modo_sau() == ModoSau::rotta && std::abs(v.aereo().rollio()) < 3.0) scarto_gambe = std::max(scarto_gambe, d);
        }
    }
    MESSAGE("raggio ", k.raggio, " m: al massimo a ", scarto, " m dal tracciato, ", scarto_gambe, " m sulle gambe a ali livellate");
    CHECK(in_curva);
    CHECK(v.ippodromo().attivo);
    CHECK(scarto < 1500.0);
    // spento, non resta niente
    f.premi(6);
    CHECK(v.tracciato_sau().empty());
}

TEST_CASE("carte: col raggio più stretto della virata possibile l'aereo esce dal tracciato in curva, di quanto si misura") {
    IppodromoProva f;
    VoloProva& v = f.v;
    f.premi(6);
    f.premi(6);
    REQUIRE(v.ippodromo().attivo);
    for (int i = 0; i < 8; ++i) f.premi(9);
    const auto& k = v.ippodromo();
    REQUIRE(k.raggio == doctest::Approx(2000.0));
    const auto p = v.tracciato_sau();
    double scarto = 0.0;
    const auto& s = v.aereo().stato();
    for (int i = 0; i < 60 * 400; ++i) {
        v.passo({}, DT);
        if (i > 60 * 20) scarto = std::max(scarto, dal_tracciato(p, s.x, s.y));
    }
    MESSAGE("raggio ", k.raggio, " m a ", std::hypot(s.u, s.w) * 3.6, " km/h: al massimo a ", scarto, " m dal tracciato");
    CHECK(v.ippodromo().attivo);
}

TEST_CASE("carte: l'ippodromo si vede su CART, su PIAN e sulla carta F3") {
    IppodromoProva f;
    VoloProva& v = f.v;
    v.imposta_rotta({{"A", f.px - 20000.0, f.py - 20000.0, -1.0, 1}, {"B", f.px + 20000.0, f.py - 20000.0, -1.0, 1}}, 2000.0);
    f.premi(6);
    f.premi(6);
    REQUIRE(v.ippodromo().attivo);
    v.passo({}, DT);
    const auto p = v.tracciato_sau();

    // PIAN: il giro intero dentro la carta, anche a zoom 0, e i pixel al loro posto
    Tela t;
    const Rettangolo mfd = v.cockpit().interno("frontale", "mfd_s");
    v.scegli_pagina(0, VoloProva::PIAN);
    v.disegna(t, 0.0, {});
    double cx, cy, scala;
    v.griglia_piano(cx, cy, scala);
    int tinti = 0;
    for (const auto& q : p) {
        const int gx = static_cast<int>(std::lround(VoloProva::PIANO_W / 2.0 + (q[0] - cx) / scala));
        const int gy = static_cast<int>(std::lround(VoloProva::PIANO_H / 2.0 - (q[1] - cy) / scala));
        CHECK(gx >= 0);
        CHECK(gx < VoloProva::PIANO_W);
        CHECK(gy >= 0);
        CHECK(gy < VoloProva::PIANO_H);
        tinti += t.at(mfd.x + gx, mfd.y + gy) == blocco::HUD + 5;
    }
    MESSAGE("PIAN: ", tinti, " punti su ", p.size());
    CHECK(tinti > static_cast<int>(p.size()) / 3);

    // CART: la carta è centrata sull'aereo, quindi la scala non cambia spegnendo: cambiano solo i pixel del giro. I bordi hanno le etichette dei tasti
    v.scegli_pagina(0, VoloProva::CART);
    v.disegna(t, 0.0, {});
    Tela acceso = t;
    v.comando_circuito();
    REQUIRE_FALSE(v.ippodromo().attivo);
    v.disegna(t, 0.0, {});
    int diversi = 0;
    for (int y = mfd.y + 12; y < mfd.y + mfd.h - 12; ++y)
        for (int x = mfd.x + 12; x < mfd.x + mfd.w - 12; ++x) diversi += acceso.at(x, y) != t.at(x, y);
    MESSAGE("CART: ", diversi, " pixel in più");
    CHECK(diversi > 40);

    // F3: l'inchiostro lungo il giro; spento, non c'è
    ComandiBanco c;
    c.vista = "carta";
    IppodromoProva g;
    g.premi(6);
    g.premi(6);
    REQUIRE(g.v.ippodromo().attivo);
    g.v.passo(c, DT);
    REQUIRE(g.v.vista() == "carta");
    const auto contati = [&](const std::vector<std::array<double, 2>>& giro) {
        int n = 0;
        g.v.disegna(t, 0.0, {});
        for (const auto& q : giro) {
            int px, py;
            g.v.carta_controllo().schermo(q[0], q[1], px, py);
            n += t.at(px, py) == blocco::CARTA + 6;
        }
        return n;
    };
    const auto giro = g.v.tracciato_sau();
    const int con = contati(giro);
    g.v.comando_circuito();
    REQUIRE_FALSE(g.v.ippodromo().attivo);
    const int senza = contati(giro);
    MESSAGE("F3: ", con, " punti su ", giro.size(), ", spento ", senza);
    CHECK(con > static_cast<int>(giro.size()) / 3);
    CHECK(senza < con / 4);
}

TEST_CASE("suolo: il tasto gira fra morbida, dura e spento, l'altezza va da 200 a 1500 m, e la cloche scollega l'automatico lasciando il direttore") {
    IppodromoProva f;
    VoloProva& v = f.v;
    Tela t;
    const auto tasto = [&] {
        v.disegna(t, 0.5, {});
        return v.strumenti().tasti_mfd[0][VoloProva::SAU].testo;
    };
    CHECK(tasto() == "SUO");
    REQUIRE(v.aereo().modo_sau() == ModoSau::quota);
    f.premi(VoloProva::SAU);
    REQUIRE(v.segue_suolo());
    CHECK(v.suolo_automatico());
    CHECK_FALSE(v.suolo_dura());
    CHECK(tasto() == "MOR");
    // l'altezza è quella di adesso, ai 100 m, entro i limiti: qui si è sopra i 1500 m
    const auto& s = v.aereo().stato();
    CHECK(s.z - v.terreno().quota(s.x, s.y) > VoloProva::SUOLO_MAX_M);
    CHECK(v.altezza_suolo() == VoloProva::SUOLO_MAX_M);
    for (int i = 0; i < 40; ++i) f.premi(9);
    CHECK(v.altezza_suolo() == VoloProva::SUOLO_AUTO_MIN_M);
    for (int i = 0; i < 40; ++i) f.premi(8);
    CHECK(v.altezza_suolo() == VoloProva::SUOLO_MAX_M);
    f.premi(VoloProva::SAU);
    CHECK(v.suolo_dura());
    CHECK(tasto() == "DUR");
    // il terzo tocco spegne, e si tiene la quota di adesso
    f.premi(VoloProva::SAU);
    CHECK_FALSE(v.segue_suolo());
    CHECK(tasto() == "SUO");
    CHECK(v.aereo().quota_impostata() == doctest::Approx(s.z).epsilon(0.001));
    // la cloche scollega il SAU e l'automatico: resta il direttore, e l'aereo è del pilota
    f.premi(VoloProva::SAU);
    REQUIRE(v.suolo_automatico());
    ComandiBanco c;
    c.volo.cloche_y = 0.5;
    v.passo(c, DT);
    v.passo({}, DT);
    CHECK(v.aereo().modo_sau() == ModoSau::spento);
    CHECK(v.segue_suolo());
    CHECK_FALSE(v.suolo_automatico());
}

TEST_CASE("suolo: a SAU spento è il direttore, fino a 100 m, e inserendo il SAU l'altezza torna ad almeno 200 m") {
    VoloProva v(DATI);
    const double x = 10000.0, y = -30000.0;
    v.aereo_prova().inizia(x, y, v.terreno().quota(x, y) + 300.0, 90.0, 236.0, 4650.0);
    ComandiBanco m;
    m.mfd_attivo = true;
    v.passo(m, DT);
    const auto premi = [&](int n) {
        ComandiBanco c;
        c.mfd_tasto = n;
        v.passo(c, DT);
    };
    premi(4);
    REQUIRE(v.aereo().modo_sau() == ModoSau::spento);
    premi(VoloProva::SAU);
    REQUIRE(v.segue_suolo());
    CHECK_FALSE(v.suolo_automatico());
    for (int i = 0; i < 10; ++i) premi(9);
    CHECK(v.altezza_suolo() == VoloProva::SUOLO_DIRETTORE_MIN_M);
    // il direttore non comanda l'aereo: dà solo dove andare, e l'HUD lo dice
    const auto& s = v.aereo().stato();
    const double z = s.z;
    v.passo({}, DT);
    CHECK(std::abs(s.z - z) < 5.0);
    CHECK(std::abs(v.traiettoria_suolo()) < 0.4);
    Tela t;
    v.disegna(t, 0.5, {});
    // a Q il SAU c'è: da lì in automatico, non sotto i 200 m
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, DT);
    v.passo({}, DT);
    CHECK(v.suolo_automatico());
    CHECK(v.altezza_suolo() == VoloProva::SUOLO_AUTO_MIN_M);
}

TEST_CASE("suolo: sotto metà del minimo la cabrata automatica livella le ali, sale e lascia il SAU in quota") {
    VoloProva v(DATI);
    const double x = -35000.0, y = 22000.0;
    v.aereo_prova().inizia(x, y, v.terreno().quota(x, y) + 90.0, 90.0, 236.0, 4650.0);
    ComandiBanco m;
    m.mfd_attivo = true;
    v.passo(m, DT);
    const auto premi = [&](int n) {
        ComandiBanco c;
        c.mfd_tasto = n;
        v.passo(c, DT);
    };
    premi(4);
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, DT);
    premi(VoloProva::SAU);
    REQUIRE(v.segue_suolo());
    v.passo({}, DT);
    REQUIRE(v.cabrata_automatica());
    const auto& s = v.aereo().stato();
    double massimo = 0.0;
    int i = 0;
    for (; i < 60 * 40 && v.segue_suolo() && !v.schiantato(); ++i) {
        v.passo({}, DT);
        massimo = std::max(massimo, v.aereo().nz());
    }
    MESSAGE("cabrata: ", i / 60.0, " s, fino a ", massimo, " g, ", s.z - v.terreno().quota(s.x, s.y), " m sul suolo");
    CHECK_FALSE(v.schiantato());
    CHECK_FALSE(v.segue_suolo());
    CHECK(v.aereo().modo_sau() == ModoSau::quota);
    CHECK(s.z - v.terreno().quota(s.x, s.y) > 250.0);
    // anche la cabrata si interrompe con la cloche
    VoloProva w(DATI);
    w.aereo_prova().inizia(x, y, w.terreno().quota(x, y) + 90.0, 90.0, 236.0, 4650.0);
    w.passo(m, DT);
    ComandiBanco pag;
    pag.mfd_tasto = 4;
    w.passo(pag, DT);
    w.passo(q, DT);
    w.passo(pag, DT);
    w.passo({}, DT);
    REQUIRE(w.cabrata_automatica());
    ComandiBanco tira;
    tira.volo.cloche_y = 0.5;
    w.passo(tira, DT);
    w.passo(tira, DT);
    CHECK_FALSE(w.cabrata_automatica());
    CHECK(w.aereo().modo_sau() == ModoSau::spento);
    bool detto = false;
    for (const auto& n : v.registro()) detto = detto || n.testo.find("CABRATA AUTOMATICA") != std::string::npos;
    CHECK(detto);
}

TEST_CASE("suolo: tiene la velocità di quando si è inserito, e toccando la manetta si sceglie la nuova") {
    VoloProva v(DATI);
    const double x = 10000.0, y = -30000.0;
    v.aereo_prova().inizia(x, y, v.terreno().quota(x, y) + 400.0, 90.0, 220.0, 4650.0);
    ComandiBanco m;
    m.mfd_attivo = true;
    v.passo(m, DT);
    const auto premi = [&](int n) {
        ComandiBanco c;
        c.mfd_tasto = n;
        v.passo(c, DT);
    };
    premi(4);
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, DT);
    premi(VoloProva::SAU);
    premi(VoloProva::SAU);
    REQUIRE(v.suolo_dura());
    const double voluta = v.velocita_suolo();
    const auto& s = v.aereo().stato();
    const auto suolo = [&] {
        const auto w = v.aereo().verso_mondo({s.u, s.v, s.w});
        return std::hypot(w[0], w[1]);
    };
    double scarto = 0.0;
    for (int i = 0; i < 60 * 200 && !v.schiantato(); ++i) {
        v.passo({}, DT);
        if (i > 60 * 5) scarto = std::max(scarto, std::abs(suolo() - voluta));
    }
    MESSAGE("velocità voluta ", voluta * 3.6, " km/h, al massimo ", scarto * 3.6, " km/h di scarto");
    REQUIRE_FALSE(v.schiantato());
    CHECK(scarto < 0.08 * voluta);
    ComandiBanco giu;
    giu.volo.manetta_dir = -1;
    for (int i = 0; i < 60; ++i) v.passo(giu, DT);
    CHECK(v.velocita_suolo() <= voluta);
}

TEST_CASE("suolo: fra le colline, a 200 m, in regolazione dura l'ippodromo non tocca; a quota fissa lo stesso volo finisce a terra") {
    struct Volato {
        bool schianto;
        double minima, media;
    };
    // il punto più ripido del teatro: 694 m di dislivello in 10 km
    const double px = 10000.0, py = -30000.0;
    const auto vola = [&](bool ippodromo, bool suolo) {
        VoloProva v(DATI);
        const double sx = px - 15000.0, sy = py;
        v.aereo_prova().inizia(sx, sy, v.terreno().quota(sx, sy) + 200.0, 90.0, 236.0, 4650.0);
        const auto premi = [&](int n) {
            ComandiBanco c;
            c.mfd_tasto = n;
            v.passo(c, DT);
        };
        ComandiBanco m;
        m.mfd_attivo = true;
        v.passo(m, DT);
        premi(4);
        ComandiBanco q;
        q.volo.quota = true;
        q.torretta = true;
        v.passo(q, DT);
        if (suolo) {
            premi(VoloProva::SAU);
            premi(VoloProva::SAU);   // dura, la più bassa
            while (v.altezza_suolo() > 200.0) premi(9);
        }
        for (int i = 0; i < 300 && !v.torretta_fuori(); ++i) v.passo({}, DT);
        v.punta_torretta_su(px, py, v.terreno().quota(px, py));
        if (ippodromo) {
            premi(6);
            premi(6);
            REQUIRE(v.ippodromo().attivo);
        }
        const auto& s = v.aereo().stato();
        double minima = 1e9, somma = 0.0;
        int n = 0;
        for (int i = 0; i < 60 * 400 && !v.schiantato(); ++i) {
            v.passo({}, DT);
            if (i < 60 * 5) continue;
            const double a = s.z - v.terreno().quota(s.x, s.y);
            minima = std::min(minima, a), somma += a, ++n;
        }
        return Volato{v.schiantato(), minima, somma / std::max(n, 1)};
    };
    const Volato ip = vola(true, true);
    MESSAGE("ippodromo col suolo: minima ", ip.minima, " m, media ", ip.media, " m");
    CHECK_FALSE(ip.schianto);
    CHECK(ip.minima > 120.0);
    const Volato basso = vola(true, false);
    MESSAGE("ippodromo a quota fissa: schianto ", basso.schianto);
    CHECK(basso.schianto);
}

TEST_CASE("Relyef: il lobo davanti si sente, spento o di coda no, e l'identificazione mette la batteria in allerta col suo ritardo") {
    // verso la Wasserkuppe da ovest del confine, a 20 km, a vista: 1500 m sul suolo, davanti a lei
    VoloProva v(DATI);
    const Terreno& ter = v.terreno();
    REQUIRE(v.difesa());
    double wx = 0.0, wy = 0.0;
    ter.metri(50.4976, 9.9363, wx, wy);
    const auto& a0 = v.difesa()->ascoltatori();
    REQUIRE(a0.size() == 3);
    const double x = wx - 20000.0, y = wy;
    v.aereo_prova().inizia(x, y, ter.quota(x, y) + 2000.0, 90.0, 236.0, 4650.0);
    ComandiBanco m;
    m.mfd_attivo = true;
    v.passo(m, DT);
    const auto premi = [&](int n) {
        ComandiBanco c;
        c.mfd_tasto = n;
        v.passo(c, DT);
    };
    premi(4);
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, DT);
    // spento: nessuno sente
    for (int i = 0; i < 60 * 5; ++i) v.passo({}, DT);
    CHECK(v.difesa()->ascoltatori()[0].sentito_s == 0.0);
    CHECK_FALSE(v.difesa()->in_allerta());
    premi(VoloProva::SAU);
    for (int i = 0; i < 60 * 8; ++i) v.passo({}, DT);
    const Ascoltatore& w = v.difesa()->ascoltatori()[0];
    MESSAGE("Wasserkuppe ", w.sentito_s, " s; RC-135 ", v.difesa()->ascoltatori()[1].sentito_s, " s");
    CHECK(w.sentito_s > 5.0);
    CHECK(w.identificato);
    CHECK(w.cosa == "il Relyef");   // le prove dicono che cosa ha sentito (0.72.6)
    // l'allerta arriva col ritardo
    CHECK_FALSE(v.difesa()->in_allerta());
    for (int i = 0; i < 60 * 25; ++i) v.passo({}, DT);
    CHECK(v.difesa()->in_allerta());
    // di coda il lobo non punta la stazione: non si sente, a parità del resto
    VoloProva c(DATI);
    REQUIRE(c.difesa());
    c.aereo_prova().inizia(wx + 20000.0, wy, ter.quota(wx + 20000.0, wy) + 2000.0, 90.0, 236.0, 4650.0);
    c.passo(m, DT);
    {
        ComandiBanco t;
        t.mfd_tasto = 4;
        c.passo(t, DT);
        c.passo(q, DT);
        c.passo(t, DT);
    }
    REQUIRE(c.segue_suolo());
    for (int i = 0; i < 60 * 10; ++i) c.passo({}, DT);
    CHECK(c.difesa()->ascoltatori()[0].sentito_s == 0.0);
}

TEST_CASE("Relyef: due ascoltatori fanno il punto, e la batteria si muove senza scoperta di PAR e CWAR; spento resta a riposo") {
    const auto vola = [&](bool relyef) {
        VoloProva v(DATI);
        v.imposta_partenza(50.52, 10.55, 600.0, 268.0);
        ComandiBanco m;
        m.mfd_attivo = true;
        v.passo(m, DT);
        const auto premi = [&](int n) {
            ComandiBanco c;
            c.mfd_tasto = n;
            v.passo(c, DT);
        };
        premi(4);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
        if (relyef) premi(VoloProva::SAU);
        bool punto = false, mossa = false;
        for (int i = 0; i < 60 * 120 && !v.schiantato(); ++i) {
            v.passo({}, DT);
            punto = punto || v.difesa()->punto_esm();
            // dal nodo 25 può muoversi senza aver visto da sé, per ordine del centro: mai però se nessuno sa niente
            mossa = mossa || (v.difesa()->stato_batteria() != StatoBatteria::riposo && (relyef || !v.difesa()->centro_sa()));
        }
        return std::pair{punto, mossa};
    };
    const auto [punto, mossa] = vola(true);
    CHECK(punto);
    CHECK(mossa);
    const auto [punto0, mossa0] = vola(false);
    CHECK_FALSE(punto0);
    CHECK_FALSE(mossa0);
    MESSAGE("col Relyef: punto ", punto, ", batteria mossa senza traccia ", mossa);
}
