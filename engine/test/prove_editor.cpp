// La partita veloce e l'editor (nodo 64): lo stesso codice dà la stessa missione, ogni tipo si genera e si gioca, l'editor salva un file che si rilegge uguale
#include "disposizioni.hpp"
#include "doctest.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>

#include "missione.hpp"
#include "missione_rapida.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
const VoloProva& teatro() {
    static const VoloProva v(DATI);
    return v;
}
std::string cartella_prova() {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prove_editor";
    std::filesystem::create_directories(p);
    return p.string();
}
// una riga del pannello dell'editor (scena_editor.cpp): a sinistra o a destra della metà
ClicSchermo riga(int i, bool destra = true) { return {ClicSchermo::Tipo::sinistro, TAVOLA.x + 430 + (destra ? 186 : 10), TAVOLA.y + 44 + i * 18 + 8}; }   // 0.101.1: righe di 18 punti, col PATTO
enum { R_BERSAGLIO, R_ORA, R_SITUAZIONE, R_AVVERSARIO, R_PATTO, R_PARTENZA, R_DIFESE, R_TENSIONE, R_METEO, R_VENTO, R_FINESTRA, R_AGGIUNGI, R_TOGLI, R_TESTO, R_SALVA, R_PROVA, R_SCAMBIO, R_TORNA };
// PRIZRAK_FOTO_EDITOR=cartella: le pagine si salvano, per guardarle
void foto(ScenaMissione& m, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_EDITOR");
    if (!c) return;
    Tela t;
    m.disegna(t, 0.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", m.palette());
}
void clic(ScenaMissione& m, ClicSchermo c) {
    ComandiBanco k;
    k.clic = c;
    m.passo(k, 1.0 / 60.0);
}
// la tastiera e gli appunti, finti: quel che si scrive arriva una volta
struct ServiziProva final : ServiziIngressi {
    std::string da_scrivere, appunti;
    bool scrive = false;
    std::string nome_tasto(int) const override { return "?"; }
    std::vector<StatoDispositivo> dispositivi() const override { return {}; }
    void applica(const Comandi&) override {}
    void cattura(bool) override {}
    int tasto_catturato() override { return -1; }
    bool salva(const Comandi&, const std::string&) override { return true; }
    bool carica(const std::string&, Comandi&) override { return false; }
    void scrittura(bool si) override { scrive = si; }
    std::string scritto() override {
        std::string s;
        s.swap(da_scrivere);
        return s;
    }
    bool negli_appunti(const std::string& s) override {
        appunti = s;
        return true;
    }
    std::string dagli_appunti() override { return appunti; }
};
// la scena degli ordini con l'editor aperto su «Porta aperta», che salva in una cartella sua
std::unique_ptr<ScenaMissione> editor_aperto(const std::string& cartella) {
    std::filesystem::remove_all(cartella);
    auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/porta_aperta.toml");
    m->salva_replay_in(cartella);
    m->apri_scelta();
    // dalla 0.87 la scheda si apre con la riga su «Poligono in casa»: qui si vuole l'editor del primo ordine, «Porta aperta», come prima
    ComandiBanco primo;
    primo.mfd_tasto = 0;
    m->passo(primo, 1.0 / 60.0);
    ComandiBanco e;
    e.mfd_tasto = 9;
    m->passo(e, 1.0 / 60.0);
    return m;
}
}  // namespace

TEST_CASE("partita veloce: il codice dice tutto, e torna indietro") {
    ParametriRapida p;
    p.tipo = ParametriRapida::colonna, p.ora = ParametriRapida::notte, p.gradino = Gradino::guerra_convenzionale, p.in_volo = false, p.teatro_acceso = false, p.seme = 123456789;
    const std::string c = p.codice();
    CHECK(c.size() == 14);
    ParametriRapida q;
    REQUIRE(ParametriRapida::da_codice(c, q));
    CHECK(q.codice() == c);
    CHECK(q.tipo == p.tipo);
    CHECK(q.seme == p.seme);
    CHECK_FALSE(ParametriRapida::da_codice("R-ZZPBA-000001", q));
    CHECK_FALSE(ParametriRapida::da_codice("ciao", q));
}

TEST_CASE("partita veloce: stesso seme, stessa missione; ogni tipo si genera, si legge e passa il confine") {
    const VoloProva& v = teatro();
    const CalendarioAereo cal = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", v.terreno());
    std::set<std::string> bersagli;
    for (int tipo = 1; tipo < ParametriRapida::N_TIPI; ++tipo)
        for (std::uint32_t seme : {1u, 77u, 4242u}) {
            ParametriRapida p;
            p.tipo = tipo, p.seme = seme;
            const MissioneRapida a = genera_rapida(p, DATI, v.terreno(), v.luoghi()), b = genera_rapida(p, DATI, v.terreno(), v.luoghi());
            CHECK(a.toml == b.toml);
            bersagli.insert(a.bersaglio);
            const std::string f = cartella_prova() + "/rapida_" + p.codice() + ".toml";
            std::ofstream(f) << a.toml;
            CAPTURE(p.codice());
            const DatiMissione d = DatiMissione::carica(f, v.terreno());
            REQUIRE(d.rotta.size() == 5);
            CHECK(d.rotta[2].nome == "B");
            for (std::size_t i = 1; i < d.rotta.size(); ++i) CHECK(d.rotta[i].tempo_s > d.rotta[i - 1].tempo_s);
            double px = 0, py = 0;
            v.terreno().metri(d.partenza[0], d.partenza[1], px, py);
            CHECK(cal.a_est(px, py));                               // si parte dalla nostra parte
            CHECK_FALSE(cal.a_est(d.rotta[2].x, d.rotta[2].y));     // il bersaglio è dall'altra
            CHECK(cal.a_est(d.rotta[4].x, d.rotta[4].y));           // e si torna
            CHECK(d.finestra_s > d.rotta[2].tempo_s);
        }
    MESSAGE("bersagli diversi: " << bersagli.size());
    CHECK(bersagli.size() >= 8);
}

TEST_CASE("editor: il file scritto si rilegge uguale") {
    const VoloProva& v = teatro();
    for (const char* m : {"porta_aperta", "colonna_hersfeld", "waldheide", "lauda"}) {
        CAPTURE(m);
        const DatiMissione a = DatiMissione::carica(DATI + "/missioni/" + m + ".toml", v.terreno());
        const std::string f = cartella_prova() + "/" + m + ".toml";
        std::ofstream(f) << a.in_toml();
        const DatiMissione b = DatiMissione::carica(f, v.terreno());
        CHECK(b.nome == a.nome);
        REQUIRE(b.rotta.size() == a.rotta.size());
        for (std::size_t i = 0; i < a.rotta.size(); ++i) {
            CHECK(b.rotta[i].x == doctest::Approx(a.rotta[i].x).epsilon(1e-6));
            CHECK(b.rotta[i].tempo_s == doctest::Approx(a.rotta[i].tempo_s));
        }
        CHECK(b.primari == a.primari);
        CHECK(b.colonna == a.colonna);
        CHECK(b.luogo == a.luogo);
        CHECK(b.righe_modello == a.righe_modello);
        CHECK(b.decollo == a.decollo);
        CHECK(b.ora[0] == a.ora[0]);
        CHECK(b.punto_raggio_m == a.punto_raggio_m);   // il punto di Waldheide, che fino alla 0.69 si perdeva
        CHECK(b.punto_x == doctest::Approx(a.punto_x).epsilon(1e-6));
    }
}

TEST_CASE("editor: un punto spostato rifà i tempi; si salva altrove, mai sopra i file del gioco") {
    const std::string cartella = cartella_prova() + "/replay";
    std::filesystem::remove_all(cartella + "/missioni");
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.salva_replay_in(cartella);
    m.apri_scelta();
    ComandiBanco zero;
    // dalla 0.87 la scheda si apre con la riga su «Poligono in casa»: qui si vuole l'editor del primo ordine, «Porta aperta», come prima
    ComandiBanco primo;
    primo.mfd_tasto = 0;
    m.passo(primo, 1.0 / 60.0);
    ComandiBanco e;
    e.mfd_tasto = 9;   // il tasto 0: l'editor dell'ordine scelto
    m.passo(e, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::editor);
    const auto prima = std::filesystem::last_write_time(DATI + "/missioni/porta_aperta.toml");
    // sceglie il punto 1 e lo sposta 40 pixel più in là: il suo tempo cambia
    const DatiMissione& d = m.missione_editor();
    const double t1 = d.rotta[0].tempo_s;
    int sx = 0, sy = 0;
    m.vista_editor().schermo(d.rotta[0].x, d.rotta[0].y, sx, sy);
    ComandiBanco c;
    c.clic = {ClicSchermo::Tipo::sinistro, sx, sy};
    m.passo(c, 1.0 / 60.0);
    MESSAGE("punto 1 a " << sx << "," << sy << " fase " << static_cast<int>(m.fase()) << " x " << m.missione_editor().rotta[0].x);
    c.clic = {ClicSchermo::Tipo::sinistro, sx, sy + 40};
    m.passo(c, 1.0 / 60.0);
    MESSAGE("dopo: fase " << static_cast<int>(m.fase()) << " x " << m.missione_editor().rotta[0].x << " t " << m.missione_editor().rotta[0].tempo_s << " era " << t1);
    CHECK(m.missione_editor().rotta[0].tempo_s != doctest::Approx(t1));
    // salva e prova: il file nuovo nella cartella dell'editor, e si va al briefing
    const auto& v = m.dati_missione();
    (void)v;
    c.clic = riga(R_PROVA);   // SALVA E PROVA IN VOLO
    m.passo(c, 1.0 / 60.0);
    CHECK(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(std::filesystem::exists(cartella + "/missioni/porta_aperta.toml"));
    CHECK(std::filesystem::last_write_time(DATI + "/missioni/porta_aperta.toml") == prima);
}

TEST_CASE("editor: il consumo della stima è quello del modello, a 850 km/h e bassi") {
    VoloProva v(DATI);
    v.imposta_partenza(50.5, 10.4, 200.0, 250.0);
    v.alla_velocita(850.0);
    ComandiBanco c;
    c.volo.quota = true;
    v.passo(c, 1.0 / 60.0);
    // la manetta che tiene gli 850 km/h: la cerca da sé con la crociera
    c = {};
    c.volo.manetta_analogica = true;
    double manetta = 0.7;
    const double kg0 = v.aereo().carburante();
    for (int i = 0; i < 60 * 120; ++i) {
        const double kmh = v.aereo().velocita_indicata() * 3.6;
        manetta = std::clamp(manetta + (850.0 - kmh) * 0.00002, 0.3, 1.0);
        c.volo.manetta = manetta;
        v.passo(c, 1.0 / 60.0);
    }
    const double kg_s = (kg0 - v.aereo().carburante()) / 120.0;
    MESSAGE("consumo a 850 km/h, 200 m: " << kg_s << " kg/s, manetta " << manetta);
    CHECK(kg_s == doctest::Approx(1.15).epsilon(0.3));
}

TEST_CASE("editor: il bersaglio si sceglie fra quelli veri, dall'altra parte del confine, e il punto B ci va") {
    const VoloProva& v = teatro();
    const CalendarioAereo cal = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", v.terreno());
    int quanti = 0;
    for (int t = 1; t < ParametriRapida::N_TIPI; ++t)
        for (const Bersaglio& b : bersagli_teatro(t, DATI, v.terreno(), v.luoghi())) {
            CHECK_FALSE(cal.a_est(b.x, b.y));
            CHECK((!b.posto.empty() || !b.colonna.empty() || !b.luogo.empty() || !b.primari.empty()));
            ++quanti;
        }
    MESSAGE("bersagli nell'editor: " << quanti);
    CHECK(quanti >= 10);
    const std::string cartella = cartella_prova() + "/bersaglio";
    auto m = editor_aperto(cartella);
    REQUIRE(m->fase() == ScenaMissione::Fase::editor);
    // tre in avanti: ogni volta un altro, e B sta sul bersaglio
    std::set<std::string> visti;
    for (int k = 0; k < 3; ++k) {
        clic(*m, riga(R_BERSAGLIO));
        const DatiMissione& d = m->missione_editor();
        visti.insert(d.posto + d.colonna + d.luogo + (d.primari.empty() ? "" : d.primari[0]));
        for (const auto& q : d.rotta)
            if (q.nome == "B") CHECK_FALSE(cal.a_est(q.x, q.y));
    }
    CHECK(visti.size() == 3);
    // si salva, e il file si rilegge col bersaglio nuovo
    clic(*m, riga(R_SALVA));
    const DatiMissione a = m->missione_editor();
    const DatiMissione b = DatiMissione::carica(cartella + "/missioni/porta_aperta.toml", v.terreno());
    CHECK(b.posto == a.posto);
    CHECK(b.colonna == a.colonna);
    CHECK(b.luogo == a.luogo);
    CHECK(b.primari == a.primari);
    CHECK(b.punto_raggio_m == 0.0);
}

TEST_CASE("0.101.1 (D86): la qualità del Patto si sceglie nell'editor e va nel foglio e nel volo; i fogli di serie restano di linea") {
    const VoloProva& v = teatro();
    CHECK(DatiMissione::carica(DATI + "/missioni/porta_aperta.toml", v.terreno()).conflitto.qualita_patto == Qualita::di_linea);
    const std::string cartella = cartella_prova() + "/patto";
    auto m = editor_aperto(cartella);
    REQUIRE(m->fase() == ScenaMissione::Fase::editor);
    CHECK(m->missione_editor().conflitto.qualita_patto == Qualita::di_linea);
    clic(*m, riga(R_PATTO));   // esperto
    CHECK(m->missione_editor().conflitto.qualita_patto == Qualita::esperto);
    CHECK(m->missione_editor().conflitto.avversario == Qualita::di_linea);   // la NATO non si tocca
    clic(*m, riga(R_PATTO, false));
    clic(*m, riga(R_PATTO, false));   // in addestramento
    CHECK(m->missione_editor().conflitto.qualita_patto == Qualita::in_addestramento);
    foto(*m, "editor_patto");
    clic(*m, riga(R_PROVA));
    REQUIRE(m->fase() == ScenaMissione::Fase::briefing);
    const DatiMissione d = DatiMissione::carica(cartella + "/missioni/porta_aperta.toml", v.terreno());
    CHECK(d.conflitto.qualita_patto == Qualita::in_addestramento);
    CHECK(m->registro().testa.testo_missione.find("qualita_patto = \"in_addestramento\"") != std::string::npos);
    CHECK(m->volo().qualita_patto() == Qualita::in_addestramento);
}

TEST_CASE("0.101.1 (D86): la partita veloce porta la qualità del Patto nel codice e nel foglio; i codici di prima si leggono di linea") {
    ParametriRapida p;
    REQUIRE(ParametriRapida::da_codice("R-23GBAE-0007C2", p));   // un codice della 0.92
    CHECK(p.patto == Qualita::di_linea);
    CHECK(p.codice() == "R-23GBAE-0007C2");
    REQUIRE(ParametriRapida::da_codice("R-23GBA-0007C2", p));
    CHECK(p.patto == Qualita::di_linea);
    p.patto = Qualita::scelto;
    CHECK(p.codice() == "R-23GBAPS-0007C2");
    CHECK(p.codice_base() == "R-23GBA-0007C2");
    p.avversario = Qualita::esperto;
    CHECK(p.codice() == "R-23GBAEPS-0007C2");
    CHECK(p.codice_base() == "R-23GBA-0007C2");
    for (int a = 0; a < N_QUALITA; ++a)
        for (int b = 0; b < N_QUALITA; ++b) {
            ParametriRapida x = p, y;
            x.avversario = static_cast<Qualita>(a), x.patto = static_cast<Qualita>(b);
            REQUIRE(ParametriRapida::da_codice(x.codice(), y));
            CHECK(y.avversario == x.avversario);
            CHECK(y.patto == x.patto);
            CHECK(y.codice() == x.codice());
        }
    ParametriRapida r;
    CHECK_FALSE(ParametriRapida::da_codice("R-23GBAPL-0007C2", r));   // di linea non ha la lettera: un codice ha una forma sola
    CHECK_FALSE(ParametriRapida::da_codice("R-23GBAPX-0007C2", r));
    CHECK_FALSE(ParametriRapida::da_codice("R-23GBAXS-0007C2", r));
    // il foglio: la qualità del Patto c'è solo se non è di linea, e la missione è la stessa
    const VoloProva& v = teatro();
    ParametriRapida q;
    q.tipo = ParametriRapida::batteria, q.gradino = Gradino::guerra_convenzionale;
    const MissioneRapida linea = genera_rapida(q, DATI, v.terreno(), v.luoghi());
    CHECK(linea.toml.find("qualita_patto") == std::string::npos);
    q.patto = Qualita::esperto;
    const MissioneRapida esperto = genera_rapida(q, DATI, v.terreno(), v.luoghi());
    CHECK(esperto.toml.find("qualita_patto = \"esperto\"") != std::string::npos);
    CHECK(esperto.nome == linea.nome);
    CHECK(esperto.bersaglio == linea.bersaglio);
}

TEST_CASE("editor: forze e meteo vanno nel file, e la tensione va sul nastro senza restare al teatro") {
    const VoloProva& v = teatro();
    const std::string cartella = cartella_prova() + "/forze";
    auto m = editor_aperto(cartella);
    REQUIRE(m->fase() == ScenaMissione::Fase::editor);
    clic(*m, riga(R_TENSIONE));   // qualche domanda
    clic(*m, riga(R_TENSIONE));   // allerta
    CHECK(m->missione_editor().tensione_minima == doctest::Approx(1.0));
    // il meteo: a destra fino al fronte freddo
    for (int k = 0; k < 10 && m->missione_editor().regime != "fronte_freddo"; ++k) clic(*m, riga(R_METEO));
    REQUIRE(m->missione_editor().regime == "fronte_freddo");
    const double vento = m->missione_editor().vento_m_s;
    CHECK(vento == doctest::Approx(8.0));
    clic(*m, riga(R_VENTO, false));
    CHECK(m->missione_editor().vento_m_s == doctest::Approx(vento - 0.5));
    clic(*m, riga(R_BERSAGLIO));
    foto(*m, "editor");
    clic(*m, riga(R_PROVA));
    REQUIRE(m->fase() == ScenaMissione::Fase::briefing);
    const DatiMissione d = DatiMissione::carica(cartella + "/missioni/porta_aperta.toml", v.terreno());
    CHECK(d.tensione_minima == doctest::Approx(1.0));
    CHECK(d.regime == "fronte_freddo");
    // il nastro: lo stato del volo ha la tensione, e il file della missione, che non è del gioco
    CHECK(m->registro().testa.stato.find("E|1.0") != std::string::npos);
    CHECK(m->registro().testa.testo_missione.find("tensione = 1.0") != std::string::npos);
    // e il meteo del volo è quello: col fronte freddo nascono i temporali
    CHECK(m->volo().meteo().regime == "fronte_freddo");
}

TEST_CASE("editor: il testo dell'ordine e il nome si scrivono, e il file prende il nome nuovo") {
    const VoloProva& v = teatro();
    const std::string cartella = cartella_prova() + "/testo";
    auto m = editor_aperto(cartella);
    ServiziProva s;
    const Comandi serie = Comandi::carica(DATI + "/comandi/comandi.toml");
    m->usa_comandi(&s, serie, serie);
    clic(*m, riga(R_TESTO));
    CHECK(s.scrive);
    // il nome: si cancella tutto e si scrive; poi giù, alla prima riga dell'ordine, che si svuota e si riscrive
    s.da_scrivere = std::string(40, '\b') + "Notte sul Rhön";
    clic(*m, {ClicSchermo::Tipo::nessuno, 0, 0});
    foto(*m, "testo");
    std::size_t lettere = 0;   // quante ne ha la prima riga: tante volte indietro la svuotano, una in più la toglierebbe
    for (const char ch : m->missione_editor().righe_modello.at(0)) lettere += (static_cast<unsigned char>(ch) & 0xC0) != 0x80;
    s.da_scrivere = "\x02" + std::string(lettere, '\b') + "ORDINE SPECIALE № {ordine}\x1b";
    clic(*m, {ClicSchermo::Tipo::nessuno, 0, 0});
    CHECK_FALSE(s.scrive);
    CHECK(m->fase() == ScenaMissione::Fase::editor);
    CHECK(m->missione_editor().nome == "Notte sul Rhön");
    REQUIRE_FALSE(m->missione_editor().righe_modello.empty());
    CHECK(m->missione_editor().righe_modello[0] == "ORDINE SPECIALE № {ordine}");
    clic(*m, riga(R_SALVA));
    const std::string f = cartella + "/missioni/notte_sul_rh__n.toml";
    REQUIRE(std::filesystem::exists(f));
    const DatiMissione d = DatiMissione::carica(f, v.terreno());
    CHECK(d.righe_modello[0] == "ORDINE SPECIALE № {ordine}");
    CHECK(d.righe[0].find("{ordine}") == std::string::npos);   // il gioco riempie il segnaposto
}

TEST_CASE("editor: una missione passa dagli appunti e da un file trascinato; un testo sbagliato non entra") {
    const std::string cartella = cartella_prova() + "/scambio";
    auto m = editor_aperto(cartella);
    ServiziProva s;
    const Comandi serie = Comandi::carica(DATI + "/comandi/comandi.toml");
    m->usa_comandi(&s, serie, serie);
    clic(*m, riga(R_SCAMBIO, false));   // copia
    REQUIRE(s.appunti.find("[[rotta]]") != std::string::npos);
    // chi la riceve: la incolla col nome cambiato
    const auto da = s.appunti.find("nome = \"");
    s.appunti.replace(da, s.appunti.find('\n', da) - da, "nome = \"Ricevuta da un amico\"");
    clic(*m, riga(R_SCAMBIO));   // incolla
    CHECK(m->fase() == ScenaMissione::Fase::editor);
    CHECK(m->missione_editor().nome == "Ricevuta da un amico");
    CHECK(std::filesystem::exists(cartella + "/missioni/ricevuta_da_un_amico.toml"));
    // un testo qualsiasi: niente file
    const auto prima = std::distance(std::filesystem::directory_iterator(cartella + "/missioni"), {});
    s.appunti = "ciao, ecco la missione";
    clic(*m, riga(R_SCAMBIO));
    CHECK(std::distance(std::filesystem::directory_iterator(cartella + "/missioni"), {}) == prima);
    // un file trascinato sulla finestra
    const std::string fuori = cartella_prova() + "/da_trascinare.toml";
    {
        std::string t = s.appunti;
        std::ifstream g(cartella + "/missioni/ricevuta_da_un_amico.toml");
        std::ostringstream o;
        o << g.rdbuf();
        t = o.str();
        const auto n = t.find("nome = \"");
        t.replace(n, t.find('\n', n) - n, "nome = \"Trascinata\"");
        std::ofstream(fuori) << t;
    }
    m->file_ricevuto(fuori);
    CHECK(m->missione_editor().nome == "Trascinata");
    CHECK(std::filesystem::exists(cartella + "/missioni/trascinata.toml"));
    m->file_ricevuto(DATI + "/regia/porta_aperta.prz");   // un nastro: va fra i replay
    CHECK(std::filesystem::exists(cartella + "/porta_aperta.prz"));
}

TEST_CASE("nastro: porta il file della missione; i nastri di prima si leggono senza") {
    RegistroComandi r = RegistroComandi::carica(DATI + "/regia/porta_aperta.prz");   // della 0.67: formato 6
    CHECK(r.testa.testo_missione.empty());
    r.testa.testo_missione = "nome = \"Prova\"\n# una missione dell'editor\n";
    const RegistroComandi b = RegistroComandi::da_byte(r.in_byte());
    CHECK(b.testa.testo_missione == r.testa.testo_missione);
    CHECK(b.passi() == r.passi());
    CHECK(b.testa.regole == r.testa.regole);
}
