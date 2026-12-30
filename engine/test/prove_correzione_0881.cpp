// Correzione 0.88.1 (docs/07 §6): le prove brevi. D26, l'editor che riscrive [carico]; D31, l'«else» dell'RSBN in difesa.cpp; il pilota di
// prova che atterra alla Sosna da quattro punti attorno, che su «Porta aperta» vola come prima e che in testata pista obbedisce alla lampada.
// I voli interi dalla Sosna stanno in prove_volo_intero_0881.cpp.

#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "difesa.hpp"
#include "disposizioni.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "luoghi.hpp"
#include "missione.hpp"
#include "tavolo.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_pista.hpp"
#include "pilota_prova.hpp"
#include "pilota_tratti.hpp"
#include "scena_missione.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

std::string cartella() {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prove_0881";
    std::filesystem::create_directories(p);
    return p.string();
}

bool nel_registro(const VoloProva& v, const std::string& pezzo) {
    for (const auto& r : v.registro())
        if (r.testo.find(pezzo) != std::string::npos) return true;
    return false;
}

// Una cartella di dati uguale a quella del gioco, fatta di collegamenti, con un file dei sensori in meno
std::string dati_senza(const std::string& sensore) {
    const auto radice = std::filesystem::path(cartella()) / ("dati_senza_" + sensore);
    std::filesystem::remove_all(radice);
    std::filesystem::create_directories(radice / "sensori");
    for (const auto& e : std::filesystem::directory_iterator(DATI))
        if (e.path().filename() != "sensori") std::filesystem::create_directory_symlink(std::filesystem::absolute(e.path()), radice / e.path().filename());
    for (const auto& e : std::filesystem::directory_iterator(std::filesystem::path(DATI) / "sensori"))
        if (e.path().filename() != sensore + ".toml") std::filesystem::create_symlink(std::filesystem::absolute(e.path()), radice / "sensori" / e.path().filename());
    return radice.string();
}
}  // namespace

TEST_CASE("0.88.1 (D26): l'editor scrive [carico] e una missione che l'aveva lo conserva, andata e ritorno") {
    const Terreno t = Terreno::piatto(1201, 100.0, 300.0);
    std::ifstream in(DATI + "/missioni/porta_aperta.toml");
    std::stringstream b;
    b << in.rdbuf();
    const std::string con = cartella() + "/con_carico.toml";
    std::ofstream(con) << b.str() << "\n[carico]\nB1 = \"kab500l*1\"\nB2 = \"\"\ncolpi = 150\nnastro = \"perforante\"\n";
    const DatiMissione a = DatiMissione::carica(con, t);
    REQUIRE_FALSE(a.carico.empty());
    const std::string testo = a.in_toml();
    CHECK(testo.find("[carico]\n") != std::string::npos);
    CHECK(testo.find("colpi = 150\n") != std::string::npos);            // un numero resta un numero
    CHECK(testo.find("B1 = \"kab500l*1\"\n") != std::string::npos);     // il testo resta testo, anche vuoto
    CHECK(testo.find("B2 = \"\"\n") != std::string::npos);
    const std::string scritto = cartella() + "/riscritto.toml";
    std::ofstream(scritto) << testo;
    const DatiMissione r = DatiMissione::carica(scritto, t);
    CHECK(r.carico == a.carico);
    // e un altro giro: il file riscritto si riscrive uguale
    CHECK(r.in_toml() == testo);
    // una missione senza [carico] non lo prende
    const DatiMissione senza = DatiMissione::carica(DATI + "/missioni/porta_aperta.toml", t);
    CHECK(senza.carico.empty());
    CHECK(senza.in_toml().find("[carico]") == std::string::npos);
}

TEST_CASE("0.88.1 (D31): RSBN e radar meteo, ognuno col suo «else»; coi dati del gioco niente cambia") {
    const Terreno t = Terreno::piatto(1201, 100.0, 300.0);
    const double f_rsbn = DatiRelyef::carica(DATI + "/sensori/rsbn.toml").f_ghz, f_meteo = DatiRelyef::carica(DATI + "/sensori/radar_meteo.toml").f_ghz;
    REQUIRE(f_rsbn > 0.0);
    REQUIRE(f_meteo > 0.0);
    {
        const DifesaAerea d(DATI, DATI + "/scenari/slice_fulda.toml", t);
        CHECK(d.dati_rsbn().f_ghz == f_rsbn);
        CHECK(d.dati_radar_meteo().f_ghz == f_meteo);
    }
    {
        // fino alla 0.88.0 qui l'RSBN si azzerava e il radar meteo restava coi valori del Relyef
        const std::string dati = dati_senza("radar_meteo");
        const DifesaAerea d(dati, dati + "/scenari/slice_fulda.toml", t);
        CHECK(d.dati_rsbn().f_ghz == f_rsbn);
        CHECK(d.dati_radar_meteo().f_ghz == 0.0);
    }
    {
        // e qui l'RSBN restava coi valori del Relyef (13,3 GHz), come se ci fosse
        const std::string dati = dati_senza("rsbn");
        const DifesaAerea d(dati, dati + "/scenari/slice_fulda.toml", t);
        CHECK(d.dati_rsbn().f_ghz == 0.0);
        CHECK(d.dati_radar_meteo().f_ghz == f_meteo);
    }
}

TEST_CASE("0.88.1: il pilota di prova rientra e si ferma sulla Sosna da quattro punti attorno, col contatto buono") {
    // in aria a 600 m sulla pista, verso dove capita: la guida sulla Sosna, la korobochka, il finale, la richiamata, la corsa fino a fermarsi
    const double partenze[][4] = {{50.80, 10.60, 90.0, 2000.0}, {50.95, 10.84, 180.0, 4000.0}, {50.70, 11.05, 300.0, 1500.0}, {50.86, 10.70, 60.0, 5500.0}};
    for (const auto& q : partenze) {
        CAPTURE(q[0]);
        CAPTURE(q[1]);
        VoloProva v(DATI, RegolazioniBrandeggio{});
        v.imposta_partenza(50.8048, 10.8259, 300.0, 60.0);
        const double zp = v.pista_sosna().z;
        v.imposta_partenza_quota(q[0], q[1], zp + 600.0, q[2], 600.0, q[3]);
        PilotaPista p;
        p.solo_rientro();
        bool tocca = false, guida = false;
        double contatto = -1.0;
        for (int i = 0; i < 60 * 900 && v.fermo() == VoloProva::Fermo::no && !v.schiantato(); ++i) {
            ComandiBanco c;
            REQUIRE(p.rientro(v, c));
            v.passo(c, DT);
            guida = guida || (v.guida().accesa() && v.guida().pista().nostra);
            if (!tocca && v.a_terra()) tocca = true, contatto = v.contatto_ms();
        }
        MESSAGE("contatto a " << contatto << " m/s, " << v.contatto_m() << " m dalla soglia, " << v.aereo().carburante() << " kg");
        CHECK(guida);
        CHECK_FALSE(v.schiantato());
        CHECK(v.fermo() == VoloProva::Fermo::sosna);
        CHECK(contatto < 1.5);   // «CONTATTO BUONO»
        CHECK(v.contatto_m() > 0.0);
        CHECK(v.contatto_m() < 1300.0);   // nella prima metà della pista
        CHECK(nel_registro(v, "CONTATTO BUONO"));
        CHECK(v.carrello_leva_giu());
        CHECK_FALSE(nel_registro(v, "SEGNALE: DONDOLIO"));   // nessun rollio che la difesa legga come il segnale della serie 1
    }
}

TEST_CASE("0.88.1: su «Porta aperta» il pilota di prova vola come prima: la stessa impronta, 28 776 passi, PARZIALE 3") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    m.passo(invio(), DT);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo()), DT);
    CHECK_FALSE(pilota.pista().da_terra());
    CHECK_FALSE(pilota.pista().in_rientro());
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.passi() == 28776u);
    // dalla 0.102.1 (regola portata_01012); dalla 0.98.2 alla 0.102.0 E85ECF44DFB52EC6 (regola modo_c_0982); fino alla 0.98.1 B11DD66B7D36DB3C
    CHECK(m.impronta() == 0x6A78DFAAD2A08B30ull);
    CHECK(m.missione().esito() == EsitoMissione::parziale);
    CHECK(m.missione().voto() == 3);
}

TEST_CASE("0.88.1: dalla pista il pilota aspetta il verde; con la lampada rossa a lampi resta fermo, e la sortita si chiude lì") {
    // il verde: fermo per venti secondi, poi il freno e la corsa. Nessun «partito senza il verde»
    {
        ScenaMissione m(DATI, DATI + "/missioni/poligono_in_casa.toml");
        m.forza_evento("senza_copertura");
        m.passo(invio(), DT);
        REQUIRE(m.volo().a_terra());
        PilotaTratti p;
        double mosso = -1.0;
        const auto& s0 = m.volo().aereo().stato();
        const double x0 = s0.x, y0 = s0.y;
        for (int i = 0; i < 60 * 60 && m.fase() == ScenaMissione::Fase::volo; ++i) {
            m.passo(p.comandi(m.volo(), m.missione()), DT);
            const auto& s = m.volo().aereo().stato();
            if (mosso < 0.0 && std::hypot(s.x - x0, s.y - y0) > 2.0) mosso = m.volo().tempo();
        }
        CHECK(p.pista().da_terra());
        CHECK(mosso > 20.0);
        CHECK(mosso < 23.0);
        CHECK(m.volo().torre_verde());
        CHECK_FALSE(nel_registro(m.volo(), "PARTITO SENZA IL VERDE"));
        CHECK(nel_registro(m.volo(), "FRENO DI STAZIONAMENTO VIA"));
        CHECK(nel_registro(m.volo(), "CARRELLO: LEVA SU"));
        CHECK_FALSE(m.volo().a_terra());
    }
    // la sortita annullata in testata pista (P19): il verde non viene, il pilota non si muove e la sortita si chiude obbedendo
    {
        ScenaMissione m(DATI, DATI + "/missioni/poligono_in_casa.toml");
        m.forza_evento("annullata_pista");
        m.passo(invio(), DT);
        PilotaTratti p;
        for (int i = 0; i < 60 * 120 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(p.comandi(m.volo(), m.missione()), DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
        CHECK(m.volo().t_lampada_annullata() >= 0.0);
        CHECK_FALSE(m.volo().decollato_dopo_lampada());
        CHECK(m.volo().annullata_ferma());
        CHECK(m.missione().esito() == EsitoMissione::riuscita);
    }
}

TEST_CASE("0.88.1 (D66, D68): il foglio degli ordini tiene la riga delle opzioni; le sigle dei punti vicini non si coprono; «VELOCITÀ»") {
    // 1.12.0: il foglio dell'elenco finisce sotto la riga «OPZIONI: CLIC QUI O TASTO O»: a sinistra della riga, alla sua altezza, c'è carta (colori
    // del foglio) e non legno; sotto il foglio, l'ombra e il tavolo. Dalla 1.14.0 la riga comincia col bottone LIBRETTO
    {
        ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
        m.apri_scelta();
        REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
        Tela t;
        m.disegna(t, 0.0, {});
        const auto carta = [&](int x, int y) { return t.at(x, y) >= tinta::FOGLIO && t.at(x, y) < tinta::FOGLIO + 16; };
        CHECK(fondo(ordini::OPZIONI) < fondo(ordini::ELENCO));
        for (int y = ordini::OPZIONI.y; y < fondo(ordini::OPZIONI); ++y) CHECK(carta(ordini::LIBRETTO.x - 40, y));
        CHECK_FALSE(carta(ordini::LIBRETTO.x - 40, fondo(ordini::ELENCO) + 8));   // e sotto è ancora il tavolo
    }
    // quattro punti in fila a 8 punti l'uno dall'altro, come P3, P2, P1 ed E di «Misura» sulla pagina CART: nessuna sigla sopra un'altra
    {
        NomiSullaCarta n;
        const int xs[] = {100, 108, 116, 124};
        for (const int x : xs) n.libero(x - 2, 98, 5, 5);
        std::vector<std::array<int, 2>> presi;
        constexpr int w = 13;
        for (const int x : xs) {
            const auto q = posto_sigla(n, x, 100, w, 7, std::array<std::array<int, 2>, 5>{{{4, -3}, {-w / 2, -11}, {-w / 2, 4}, {-4 - w, -3}, {4, -11}}});
            for (const auto& p : presi) CHECK_FALSE((q[0] < p[0] + w && p[0] < q[0] + w && q[1] < p[1] + 7 && p[1] < q[1] + 7));
            presi.push_back(q);
        }
        // il primo posto, quando è libero, è quello di sempre
        NomiSullaCarta vuota;
        CHECK(posto_sigla(vuota, 50, 50, 10, 7, std::array<std::array<int, 2>, 2>{{{4, -3}, {0, -11}}}) == std::array<int, 2>{54, 47});
    }
    // la striscia del tratto: «VELOCITÀ» con la À maiuscola (fino alla 0.88.0 «VELOCITà»)
    {
        ScenaMissione m(DATI, DATI + "/missioni/misura.toml");
        m.opzioni_gioco().regole.partenza_in_volo = m.opzioni_gioco().regole.fine_al_punto = true;
        m.passo(invio(), DT);
        PilotaTratti p;
        bool vista = false;
        for (int i = 0; i < 60 * 150 && m.fase() == ScenaMissione::Fase::volo && !vista; ++i) {
            m.passo(p.comandi(m.volo(), m.missione()), DT);
            for (const auto& l : m.missione().compiti().letture()) {
                CHECK(l.find("à") == std::string::npos);
                vista = vista || l.rfind("VELOCITÀ ", 0) == 0;
            }
        }
        CHECK(vista);
    }
}
