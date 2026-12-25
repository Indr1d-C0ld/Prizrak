// Correzione 0.89.1 (docs/07 §6 «Correzione 0.89.1», D73 e D53): la scheda degli ordini a pagine di otto righe, con le missioni dell'editor
// dopo quelle del gioco e i tasti di sempre (1–8 sono le righe della pagina che si vede, PagSu e PagGiù voltano pagina); le scritte di ogni
// riga misurate col carattere vero; la riga dei tratti che dice «(richiamata)» (regola correzione_0891). Il sommario del debriefing a pagine
// si prova sui voli interi della suite (sommario_nel_foglio.hpp, chiamato da quelle prove).

#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

#include "conflitto.hpp"
#include "disposizioni.hpp"
#include "doctest.h"
#include "grafica/caratteri.hpp"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using G = Gradino;

std::string cartella(const std::string& nome) {
    const auto p = std::filesystem::temp_directory_path() / ("prizrak_prove_0891_" + nome);
    std::filesystem::remove_all(p);
    std::filesystem::create_directories(p / "missioni");
    return p.string();
}
std::string leggi(const std::string& f) {
    std::ifstream i(f);
    std::stringstream b;
    b << i.rdbuf();
    return b.str();
}
// una missione «dell'editor»: un foglio del gioco con un altro nome (e, se si vuole, un altro numero), nella cartella delle missioni dell'editor
void dell_editor(const std::string& dir, const std::string& foglio, const std::string& nome_file, const std::string& nome, int ordine = -1) {
    std::string t = leggi(DATI + "/missioni/" + foglio + ".toml");
    const std::size_t p = t.find("\nnome = \"");
    REQUIRE(p != std::string::npos);
    const std::size_t q = t.find('"', p + 9);
    t.replace(p + 9, q - p - 9, nome);
    if (ordine >= 0) {
        const std::size_t a = t.find("\nordine = ");
        REQUIRE(a != std::string::npos);
        const std::size_t b = t.find_first_of(" \n#", a + 10);
        t.replace(a + 10, b - a - 10, std::to_string(ordine));
    }
    std::ofstream(dir + "/missioni/" + nome_file + ".toml") << t;
}
ComandiBanco tasto(int k) {
    ComandiBanco c;
    c.mfd_tasto = k;
    return c;
}
ComandiBanco pag(int verso) {
    ComandiBanco c;
    c.bersaglio = verso;
    return c;
}
ComandiBanco clic(int x, int y) {
    ComandiBanco c;
    c.clic.tipo = ClicSchermo::Tipo::sinistro, c.clic.x = x, c.clic.y = y;
    return c;
}
ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
std::unique_ptr<ScenaMissione> scheda(const std::string& dir) {
    auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/porta_aperta.toml");
    m->salva_replay_in(dir);
    m->apri_scelta();
    m->imposta_stato({});
    REQUIRE(m->fase() == ScenaMissione::Fase::scelta);
    return m;
}
int indice(const ScenaMissione& m, const std::string& nome) {
    for (int i = 0; i < static_cast<int>(m.ordini().size()); ++i)
        if (m.ordini()[static_cast<std::size_t>(i)].nome == nome) return i;
    return -1;
}
}  // namespace

TEST_CASE("0.89.1: la scheda tiene tutti gli ordini a pagine di otto; quelli dell'editor dopo quelli del gioco, riconoscibili; le partite veloci no") {
    const std::string dir = cartella("pagine");
    dell_editor(dir, "porta_aperta", "copia_porta", "Porta socchiusa");       // numero 9, come l'originale: va lo stesso dopo
    dell_editor(dir, "misura", "misura_mia", "Misura mia", 120);
    dell_editor(dir, "lauda", "rapida_R-ABCDE-000001", "Partita veloce", 555);   // le partite veloci non sono ordini della scheda
    auto mp = scheda(dir);
    ScenaMissione& m = *mp;
    REQUIRE(m.ordini().size() == 17u);   // 1.5.0: quindici del gioco («Occhio della Rhön», № 23); 0.104: quattordici («Cavalleria a terra», № 22); 0.96: tredici (T11 e T13, № 20 e 21); 0.93: undici («Zona stretta», № 19), più i due dell'editor
    for (int i = 0; i < 15; ++i) {   // 1.5.0: quindici
        CHECK_FALSE(m.ordini()[static_cast<std::size_t>(i)].dell_editor);
        CHECK(m.ordini()[static_cast<std::size_t>(i)].ordine == 9 + i);
    }
    CHECK(m.ordini()[15].dell_editor);
    CHECK(m.ordini()[15].nome == "Porta socchiusa");
    CHECK(m.ordini()[16].dell_editor);
    CHECK(m.ordini()[16].nome == "Misura mia");
    CHECK(m.pagine_ordini() == 3);   // 1.5.0: diciassette ordini, tre pagine
    CHECK(m.etichetta_ordine(15).find("DALL'EDITOR") == 0);
    CHECK(m.etichetta_ordine(16).find("DALL'EDITOR") == 0);
    CHECK(m.etichetta_ordine(0) == m.ordini()[0].difficolta);
    // la scheda si apre come prima: guerra fredda, su «Poligono in casa», pagina 1
    CHECK(m.situazione() == G::guerra_fredda);
    CHECK(m.ordine_scelto() == indice(m, "Poligono in casa"));
    CHECK(m.pagina_ordini() == 0);
    // senza le missioni dell'editor: dieci ordini, due pagine
    {
        auto solo = scheda(cartella("solo_gioco"));
        CHECK(solo->ordini().size() == 15u);   // 0.104: con «Cavalleria a terra»; 1.5.0: con «Occhio della Rhön»
        CHECK(solo->pagine_ordini() == 2);
    }
}

TEST_CASE("0.89.1: i tasti 1–8 sono le righe della pagina che si vede; PagSu e PagGiù e il clic voltano pagina; 9, 0 e Invio come prima") {
    const std::string dir = cartella("tasti");
    dell_editor(dir, "porta_aperta", "copia_porta", "Porta socchiusa");
    dell_editor(dir, "misura", "misura_mia", "Misura mia", 120);
    auto mp = scheda(dir);
    ScenaMissione& m = *mp;
    REQUIRE(m.ordini().size() == 17u);   // 0.104: con «Cavalleria a terra» la pagina 2 è piena; 1.5.0: con «Occhio della Rhön» «Misura mia» va sulla pagina 3
    // pagina 1: 1 e 8
    m.passo(tasto(0), DT);
    CHECK(m.ordine_scelto() == 0);
    m.passo(tasto(7), DT);
    CHECK(m.ordine_scelto() == 7);
    CHECK(m.testo_riga_ordine(7).rfind("8.  № 16", 0) == 0);
    // PagGiù: la pagina 2, sul primo ordine offerto in guerra fredda («Bersaglio di controllo»)
    m.passo(pag(1), DT);
    CHECK(m.pagina_ordini() == 1);
    CHECK(m.ordine_scelto() == 8);
    CHECK(m.testo_riga_ordine(8).rfind("1.  № 17", 0) == 0);   // fino alla 0.89.0: «·   № 17»
    CHECK(m.testo_riga_ordine(14).rfind("7.  № 23", 0) == 0);   // 1.5.0: «Occhio della Rhön»
    CHECK(m.testo_riga_ordine(15).rfind("8.  № 9  Porta socchiusa", 0) == 0);   // 0.93: la terza riga è «Zona stretta», № 19; 0.96: la quarta e la quinta T11 e T13; 0.104: la sesta «Cavalleria a terra», № 22
    // i tasti ora sono le righe di questa pagina
    m.passo(tasto(2), DT);
    CHECK(m.ordine_scelto() == 10);
    m.passo(tasto(3), DT);
    CHECK(m.ordine_scelto() == 11);
    m.passo(tasto(4), DT);
    CHECK(m.ordine_scelto() == 12);
    m.passo(tasto(5), DT);
    CHECK(m.ordine_scelto() == 13);
    m.passo(tasto(6), DT);
    CHECK(m.ordine_scelto() == 14);
    m.passo(tasto(7), DT);   // 0.104: l'ottava riga c'è, «Misura mia» (alla 0.96 non c'era e non cambiava niente); 1.5.0: «Porta socchiusa»
    CHECK(m.ordine_scelto() == 15);
    m.passo(tasto(1), DT);
    CHECK(m.ordine_scelto() == 9);
    // 1.5.0: la pagina 3, con «Misura mia»; oltre l'ultima pagina non si va; PagSu torna alla prima, sul primo ordine offerto («Poligono in casa»)
    m.passo(pag(1), DT);
    CHECK(m.pagina_ordini() == 2);
    CHECK(m.ordine_scelto() == 16);
    m.passo(pag(1), DT);
    CHECK(m.pagina_ordini() == 2);
    CHECK(m.ordine_scelto() == 16);
    m.passo(pag(-1), DT);
    CHECK(m.pagina_ordini() == 1);
    m.passo(pag(-1), DT);
    CHECK(m.pagina_ordini() == 0);
    CHECK(m.ordine_scelto() == indice(m, "Poligono in casa"));
    m.passo(pag(-1), DT);
    CHECK(m.pagina_ordini() == 0);
    // col mouse: a destra della riga della pagina avanti, a sinistra indietro
    const Rettangolo& r = ScenaMissione::RIGA_PAGINA_ORDINI;
    m.passo(clic(r.x + r.w - 10, r.y + 4), DT);
    CHECK(m.pagina_ordini() == 1);
    // un clic sulla prima riga sceglie la prima riga di questa pagina, non «Porta aperta»
    const Rettangolo q0 = m.riga_ordine(0);
    m.passo(clic(q0.x + 100, q0.y + 10), DT);
    CHECK(m.ordine_scelto() == 8);
    // le righe stanno sopra la riga della pagina, e dentro il foglio
    for (int i = 0; i < 17; ++i) {
        const Rettangolo q = m.riga_ordine(i);
        CHECK(q.y + q.h <= r.y);
        CHECK(q.y >= ScenaMissione::RIGA_SITUAZIONE.y + ScenaMissione::RIGA_SITUAZIONE.h);
    }
    m.passo(clic(r.x + 10, r.y + 4), DT);
    CHECK(m.pagina_ordini() == 0);
    // Invio dalla pagina 2: «Bersaglio di controllo» va al briefing
    m.passo(pag(1), DT);
    REQUIRE(m.ordine_scelto() == 8);
    m.passo(invio(), DT);
    CHECK(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(m.dati_missione().nome == "Bersaglio di controllo");
    // il 9 e lo 0 restano la partita veloce e l'editor, anche dalla pagina 2
    {
        auto s = scheda(dir);
        s->passo(pag(1), DT);
        s->passo(tasto(8), DT);
        CHECK(s->fase() == ScenaMissione::Fase::rapida);
    }
    {
        auto s = scheda(dir);
        s->passo(pag(1), DT);
        s->passo(pag(1), DT);
        s->passo(tasto(0), DT);   // «Misura mia» (0.93: la quinta riga; 0.96: la settima; 0.104: l'ottava; 1.5.0: la prima della pagina 3)
        s->passo(tasto(9), DT);
        CHECK(s->fase() == ScenaMissione::Fase::editor);
        CHECK(s->missione_editor().nome == "Misura mia");
    }
}

TEST_CASE("0.89.1: cambiando situazione la scelta resta su un ordine offerto, prima sulla pagina che si vede, e la pagina la segue") {
    const std::string dir = cartella("situazione");
    dell_editor(dir, "porta_aperta", "copia_porta", "Porta socchiusa");
    auto mp = scheda(dir);
    ScenaMissione& m = *mp;
    REQUIRE(m.ordini().size() == 16u);   // 0.104: con «Cavalleria a terra»; 1.5.0: con «Occhio della Rhön»
    m.passo(pag(1), DT);
    m.passo(tasto(7), DT);   // «Porta socchiusa» (0.93: la quarta riga; 0.96: la sesta; 0.104: la settima; 1.5.0: l'ottava): solo guerra convenzionale, in guerra fredda non è offerta
    REQUIRE(m.ordine_scelto() == 15);
    CHECK_FALSE(m.ordine_offerto(15));
    m.cambia_situazione(0);
    CHECK(m.ordine_scelto() == 8);   // sulla stessa pagina, «Bersaglio di controllo»
    CHECK(m.pagina_ordini() == 1);
    m.cambia_situazione(1);          // crisi: P17 c'è ancora
    CHECK(m.situazione() == G::crisi);
    CHECK(m.ordine_scelto() == 8);
    m.cambia_situazione(1);          // guerra limitata: dalla 0.93 sulla pagina 2 c'è «Zona stretta», offerta solo qui: la scelta resta sulla pagina
    CHECK(m.situazione() == G::guerra_limitata);
    CHECK(m.ordine_scelto() == indice(m, "Zona stretta"));
    CHECK(m.pagina_ordini() == 1);
    m.cambia_situazione(1);          // guerra convenzionale: «Zona stretta» non c'è; sulla stessa pagina il primo offerto è «Cavalleria a terra» (fino alla 0.102 la copia di «Porta aperta»)
    CHECK(m.ordine_scelto() == indice(m, "Cavalleria a terra"));
    CHECK(m.ordine_scelto() == 13);
    CHECK(m.pagina_ordini() == 1);
    m.cambia_situazione(-2);         // di nuovo in crisi: sulla pagina 2 c'è «Bersaglio di controllo»
    m.cambia_situazione(1);
    m.passo(pag(-1), DT);            // e sulla pagina 1, in guerra limitata, il primo offerto è «Cintura nord»
    CHECK(m.situazione() == G::guerra_limitata);
    CHECK(m.ordine_scelto() == indice(m, "Cintura nord"));
    // gli ordini non offerti restano sulla pagina con la riga rossa: si disegna senza errori
    Tela t;
    m.disegna(t, 1.0, {});
}

TEST_CASE("0.89.1: nessuna scritta della scheda esce dalla sua riga, per ogni ordine del gioco e a ogni situazione (col carattere vero)") {
    auto mp = scheda(cartella("larghezze"));
    ScenaMissione& m = *mp;
    const Carattere b7 = Carattere::carica(DATI + "/stile/caratteri/gost_b7.fnt");
    const Carattere b10 = Carattere::carica(DATI + "/stile/caratteri/gost_b10.fnt");
    const Carattere b10i = Carattere::carica(DATI + "/stile/caratteri/gost_b10i.fnt");
    const auto destra = [](const Carattere& f, const std::string& s, int x) {   // dove finisce l'inchiostro d'una riga scritta da x
        const Carattere::Ingombro g = f.ingombro(s);
        return x + g.dx + g.w;
    };
    REQUIRE(m.ordini().size() == 15u);   // 1.5.0: con «Occhio della Rhön»; 0.104: con «Cavalleria a terra»; 0.96: con T11 e T13; 0.93: con «Zona stretta»
    // i primi undici, come alla 0.102, e dalla 0.104 «Cavalleria a terra» (il 13). I sommari di T11 e T13 (11 e 12) escono dalla riga e si
    // tagliano coi puntini: visto alla 0.104, non toccato
    for (const int i : {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 13, 14}) {   // 1.5.0: e «Occhio della Rhön» (il 14)
        const auto& o = m.ordini()[static_cast<std::size_t>(i)];
        CAPTURE(o.nome);
        const Rettangolo q = m.riga_ordine(i);
        CHECK(q.x + q.w <= prizrak::destra(ordini::ELENCO));
        // il nome a sinistra e la difficoltà a destra non si toccano: almeno 8 punti fra i due
        const int fine_nome = destra(b10, m.testo_riga_ordine(i), q.x + 6);
        const int inizio_etichetta = q.x + q.w - 6 - b7.misura(m.etichetta_ordine(i));
        CHECK_MESSAGE(fine_nome + 8 <= inizio_etichetta, o.nome << ": il nome finisce a " << fine_nome << ", la difficoltà comincia a " << inizio_etichetta);
        // il sommario sta nella riga così com'è, senza puntini
        CHECK(m.sommario_ordine(i) == o.sommario);
        CHECK_MESSAGE(destra(b10i, o.sommario, q.x + 6) <= q.x + q.w - 6, o.nome << ": «" << o.sommario << "» arriva a " << destra(b10i, o.sommario, q.x + 6));
        // nel debriefing, il titolo a macchina sta in 35 lettere (8 punti l'una, da 342 a 622); alla 0.89.0 «Bersaglio di controllo» no
        const std::string titolo = ScenaMissione::titolo_sommario(o.nome, o.ordine, true);
        CHECK_MESSAGE(decodifica_utf8(titolo).size() <= 35u, titolo);
        CHECK(titolo.find("№ " + std::to_string(o.ordine)) != std::string::npos);
        // il perché in rosso, a ogni situazione
        for (int g = 0; g < N_GRADINI; ++g) {
            const std::string p = o.conflitto.perche_no(static_cast<Gradino>(g));
            if (!p.empty()) CHECK_MESSAGE(destra(b7, p, q.x + 6) <= q.x + q.w - 6, o.nome << ": «" << p << "»");
        }
    }
    CHECK(ScenaMissione::titolo_sommario("Porta aperta", 9, true) == "missione «Porta aperta», № 9");
    CHECK(ScenaMissione::titolo_sommario("Bersaglio di controllo", 17, true) == "«Bersaglio di controllo», № 17");
    CHECK(ScenaMissione::titolo_sommario("Bersaglio di controllo", 17, false) == "missione «Bersaglio di controllo», № 17");   // un nastro di prima
    const std::string lungo = ScenaMissione::titolo_sommario("Una missione dell'editor con un nome lunghissimo", 512, true);
    CHECK(decodifica_utf8(lungo).size() == 35u);
    CHECK(lungo.find("...», № 512") != std::string::npos);
    // la riga della pagina, con le frecce
    const Rettangolo& r = ScenaMissione::RIGA_PAGINA_ORDINI;
    const std::string pagina = "PAGINA 2 DI 2 · PAG SU E PAG GIÙ, O CLIC A SINISTRA E A DESTRA";
    CHECK(b7.misura(pagina) + 2 * 20 <= r.w);
    // una missione dell'editor col sommario lungo si taglia coi puntini, sul carattere vero
    const std::string dir = cartella("lunga");
    dell_editor(dir, "misura", "lunga", "Lunga");
    {
        std::string t = leggi(dir + "/missioni/lunga.toml");
        const std::size_t a = t.find("\nsommario = \"");
        REQUIRE(a != std::string::npos);
        const std::size_t b = t.find('"', a + 13);
        t.replace(a + 13, b - a - 13, "Un sommario scritto a mano, molto più lungo di quanto la riga possa tenere: sopra Würzburg, poi oltre, fino in fondo.");
        std::ofstream(dir + "/missioni/lunga.toml") << t;
    }
    auto lp = scheda(dir);
    const int k = indice(*lp, "Lunga");
    REQUIRE(k >= 0);
    const std::string s = lp->sommario_ordine(k);
    CHECK(s.size() > 3);
    CHECK(s.substr(s.size() - 3) == "...");
    CHECK(destra(b10i, s, 70) <= 570);
}

TEST_CASE("0.89.1: la regola correzione_0891 è spenta per i nastri di prima della 0.89.1 e accesa per quelli di adesso") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    m.passo(invio(), DT);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 20; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT);
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    for (const char* versione : {"0.89.1", "0.89.0", "0.88.3", "0.84.0", "0.90.0"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        const std::string v = versione;
        CHECK(r.dal_vivo().opzioni_gioco().regole.correzione_0891 == (v == "0.89.1" || v == "0.90.0"));
    }
}
