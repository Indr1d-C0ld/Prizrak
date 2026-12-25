#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "disposizioni.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "missione_rapida.hpp"
#include "nato.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 85 (regola conflitto_085; docs/10_progetto_missioni_traffico_conflitto.md §3): il gradino di conflitto. Quattro gradini nei fogli delle
// missioni ([conflitto]), da cui vengono `guerra`, il pavimento di tensione e il livello dato allo schema NATO e alla catena del Patto; le cinque
// missioni d'attacco che erano «in pace» sono di guerra limitata o convenzionale; la scheda degli ordini filtra; il nastro porta il gradino.
// I voli qui dentro sono brevi apposta: il volo intero a ogni gradino si fa da riga di comando (--missione, --situazione).
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using G = Gradino;

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

std::string cartella() {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prove_conflitto";
    std::filesystem::create_directories(p);
    return p.string();
}

// la missione volata dal pilota di prova per `passi`, a quel gradino (o a quello di serie) e con la regola accesa o spenta
struct Volato {
    std::unique_ptr<ScenaMissione> m;
    std::uint64_t impronta = 0;
};
Volato vola(const std::string& missione, int passi, const G* gradino = nullptr, bool regola = true, bool radar_di_prima = false) {
    Volato v;
    v.m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/" + missione + ".toml");
    PilotaProva::regole(v.m->opzioni_gioco().regole);
    v.m->opzioni_gioco().regole.conflitto_085 = regola;
    if (radar_di_prima) v.m->opzioni_gioco().regole.portata_01012 = false;   // 0.102.1: un nastro di prima spegne anche questa regola
    if (gradino) v.m->imposta_gradino(*gradino);
    v.m->passo(invio(), DT);
    PilotaProva pilota;
    for (int i = 0; i < passi && v.m->fase() == ScenaMissione::Fase::volo; ++i) v.m->passo(pilota.comandi(v.m->volo()), DT);
    v.impronta = v.m->impronta();
    return v;
}
}  // namespace

TEST_CASE("conflitto: quattro gradini, e che cosa risponde ciascuno") {
    for (int i = 0; i < N_GRADINI; ++i) {
        G g{};
        REQUIRE(gradino_da_chiave(chiave_gradino(static_cast<G>(i)), g));
        CHECK(g == static_cast<G>(i));
    }
    G g{};
    CHECK_FALSE(gradino_da_chiave("guerra", g));
    CHECK(std::string(nome_gradino(G::guerra_limitata)) == "guerra limitata");
    // `guerra` è vero a guerra iniziata; la guerra aperta di oggi è solo la convenzionale
    CHECK_FALSE(guerra_del_gradino(G::guerra_fredda));
    CHECK_FALSE(guerra_del_gradino(G::crisi));
    CHECK(guerra_del_gradino(G::guerra_limitata));
    CHECK(guerra_del_gradino(G::guerra_convenzionale));
    CHECK_FALSE(guerra_aperta_del_gradino(G::guerra_limitata));
    CHECK(guerra_aperta_del_gradino(G::guerra_convenzionale));
    // il pavimento di tensione e il livello dato alle difese (docs/10 §3.10): la guerra limitata, senza la zona, ha dappertutto il livello di fuori
    CHECK(pavimento_tensione(G::guerra_fredda) == 0.0);
    CHECK(pavimento_tensione(G::crisi) == 1.0);
    CHECK(pavimento_tensione(G::guerra_limitata) == 2.0);
    CHECK(pavimento_tensione(G::guerra_convenzionale) == 0.0);
    CHECK(livello_del_gradino(G::guerra_fredda) == LivelloNato::pace);
    CHECK(livello_del_gradino(G::crisi) == LivelloNato::allerta);
    CHECK(livello_del_gradino(G::guerra_limitata) == LivelloNato::allerta);
    CHECK(livello_del_gradino(G::guerra_convenzionale) == LivelloNato::guerra);
    // lo stato del mondo: la guerra aperta è guerra convenzionale, la tensione da 1 è crisi
    CHECK(gradino_del_mondo(false, 0.0) == G::guerra_fredda);
    CHECK(gradino_del_mondo(false, 0.99) == G::guerra_fredda);
    CHECK(gradino_del_mondo(false, 1.0) == G::crisi);
    CHECK(gradino_del_mondo(false, 3.9) == G::crisi);
    CHECK(gradino_del_mondo(true, 0.0) == G::guerra_convenzionale);
    // le regole di ogni notte: otto voci, e i civili intoccabili a ogni gradino
    for (int i = 0; i < N_GRADINI; ++i) {
        const auto& r = regole_del_gradino(static_cast<G>(i));
        CHECK(std::string(r[3].voce) == "Civili e siti protetti");
        CHECK(std::string(r[3].testo) == "intoccabili.");
        const auto righe = righe_regole(static_cast<G>(i));
        CHECK(righe.size() <= 22u);   // stanno sul foglio 2 dell'ordine
        for (const auto& s : righe) CHECK(conta_lettere(s) <= 33u);
        for (const auto& s : righe_situazione(static_cast<G>(i))) CHECK(conta_lettere(s) <= 33u);
    }
    CHECK(std::string(regole_del_gradino(G::guerra_fredda)[1].testo) == "non si colpisce, mai.");
    CHECK(std::string(regole_del_gradino(G::crisi)[1].testo) == "non si colpisce, mai.");
}

TEST_CASE("conflitto: un foglio di prima si legge dal solo `guerra`, e [conflitto] si legge e si riscrive uguale") {
    // docs/10 §3.2: guerra = true è guerra convenzionale; guerra = false è guerra fredda, o crisi se il foglio chiede una tensione da 1 in su
    CHECK(Conflitto::di_prima(true, 0.0).di_serie == G::guerra_convenzionale);
    CHECK(Conflitto::di_prima(false, 0.0).di_serie == G::guerra_fredda);
    CHECK(Conflitto::di_prima(false, 0.5).di_serie == G::guerra_fredda);
    CHECK(Conflitto::di_prima(false, 1.0).di_serie == G::crisi);
    CHECK(Conflitto::di_prima(false, 2.0).di_serie == G::crisi);
    CHECK_FALSE(Conflitto::di_prima(false, 1.0).nel_foglio);
    const VoloProva v(DATI);
    // il foglio di «Cintura nord» com'era alla 0.84.3: senza [conflitto], con guerra = false
    std::ifstream f(DATI + "/missioni/cintura_nord.toml");
    std::string testo{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    const std::size_t a = testo.find("\n[conflitto]\n"), b = testo.find("\n[partenza]");
    REQUIRE(a != std::string::npos);
    REQUIRE(b > a);
    const std::string di_prima = testo.substr(0, a) + testo.substr(b);
    const auto scrivi = [](const std::string& nome, const std::string& t) {
        const std::string p = cartella() + "/" + nome + ".toml";
        std::ofstream(p) << t;
        return p;
    };
    {
        const DatiMissione d = DatiMissione::carica(scrivi("di_prima", di_prima), v.terreno());
        CHECK_FALSE(d.conflitto.nel_foglio);
        CHECK(d.gradino == G::guerra_fredda);
        CHECK(d.conflitto.ammette(G::guerra_fredda));
        CHECK_FALSE(d.conflitto.ammette(G::guerra_limitata));
        CHECK_FALSE(d.guerra_nel_foglio);
        CHECK(d.in_toml().find("[conflitto]") == std::string::npos);   // l'editor non inventa una sezione che non c'era
    }
    {
        std::string crisi = di_prima;
        crisi.replace(crisi.find("[meteo]"), 7, "[forze]\ntensione = 1.0\n[meteo]");
        const DatiMissione d = DatiMissione::carica(scrivi("di_prima_crisi", crisi), v.terreno());
        CHECK(d.gradino == G::crisi);
        std::string guerra = di_prima;
        guerra.replace(guerra.find("guerra = false"), 14, "guerra = true ");
        CHECK(DatiMissione::carica(scrivi("di_prima_guerra", guerra), v.terreno()).gradino == G::guerra_convenzionale);
    }
    {
        // il foglio di adesso: gli ammessi, quello di serie, i testi per gradino; salvato dall'editor e riletto è lo stesso
        const DatiMissione d = DatiMissione::carica(DATI + "/missioni/waldheide.toml", v.terreno());
        CHECK(d.conflitto.nel_foglio);
        const DatiMissione r = DatiMissione::carica(scrivi("riletto", d.in_toml()), v.terreno());
        CHECK(r.conflitto.ammessi == d.conflitto.ammessi);
        CHECK(r.conflitto.di_serie == d.conflitto.di_serie);
        CHECK(r.conflitto.situazione == d.conflitto.situazione);
        CHECK(r.conflitto.non_offerta == d.conflitto.non_offerta);
        CHECK(r.guerra_nel_foglio == d.guerra_nel_foglio);
    }
    // un gradino che non c'è, o quello di serie fuori dagli ammessi: il foglio si rifiuta
    std::string sbagliato = di_prima;
    sbagliato.replace(sbagliato.find("[partenza]"), 0, "[conflitto]\nammessi = [\"guerra_tiepida\"]\n\n");
    CHECK_THROWS(DatiMissione::carica(scrivi("sbagliato", sbagliato), v.terreno()));
    sbagliato = di_prima;
    sbagliato.replace(sbagliato.find("[partenza]"), 0, "[conflitto]\nammessi = [\"crisi\"]\ndi_serie = \"guerra_limitata\"\n\n");
    CHECK_THROWS(DatiMissione::carica(scrivi("sbagliato2", sbagliato), v.terreno()));
}

TEST_CASE("conflitto: le sei missioni riassegnate (U4), e l'ordine battuto per ogni gradino sta sul foglio") {
    const VoloProva v(DATI);
    struct Attesa {
        const char* file;
        bool ammessi[N_GRADINI];
        G serie;
    };
    const Attesa attese[] = {
        {"porta_aperta", {false, false, false, true}, G::guerra_convenzionale},  {"cintura_nord", {false, false, true, true}, G::guerra_limitata},
        {"occhio_spento", {false, false, true, true}, G::guerra_limitata},       {"colonna_hersfeld", {false, false, true, true}, G::guerra_limitata},
        {"lauda", {false, false, true, true}, G::guerra_limitata},               {"waldheide", {false, false, false, true}, G::guerra_convenzionale},
    };
    for (const Attesa& a : attese) {
        CAPTURE(a.file);
        const DatiMissione d = DatiMissione::carica(DATI + "/missioni/" + a.file + ".toml", v.terreno());
        CHECK(d.conflitto.nel_foglio);
        for (int i = 0; i < N_GRADINI; ++i) CHECK(d.conflitto.ammette(static_cast<G>(i)) == a.ammessi[i]);
        CHECK(d.conflitto.di_serie == a.serie);
        CHECK(d.gradino == a.serie);
        // `guerra` del foglio è rimasto quello di prima: lo leggono i nastri di allora
        CHECK(d.guerra_nel_foglio == (std::string(a.file) == "porta_aperta"));
        CHECK(d.guerra_del_foglio(false) == d.guerra_nel_foglio);
        CHECK(d.guerra_del_foglio(true));
        for (int i = 0; i < N_GRADINI; ++i) {
            const G g = static_cast<G>(i);
            CHECK(d.conflitto.perche_no(g).empty() == a.ammessi[i]);
            if (!a.ammessi[i]) continue;
            const auto righe = d.righe_al_gradino(g);
            CHECK(righe.size() <= 23u);
            CHECK(righe[0].rfind("ORDINE DI COMBATTIMENTO", 0) == 0);
            for (const auto& r : righe) CHECK(conta_lettere(r) <= 39u);
            CHECK(std::count_if(righe.begin(), righe.end(), [](const std::string& r) { return r.find(". Regole: vedi il foglio 2.") != std::string::npos; }) == 1);
        }
    }
    // «Porta aperta» resta scritta com'era: il suo punto 1 non lo tocca nessuno
    const DatiMissione pa = DatiMissione::carica(DATI + "/missioni/porta_aperta.toml", v.terreno());
    const auto righe = pa.righe_al_gradino(G::guerra_convenzionale);
    CHECK(righe.size() == pa.righe.size() + 1);
    CHECK(righe[4] == "1. Situazione: prima ora delle");
    // Waldheide in guerra limitata dice il suo perché; le altre in pace quello di tutti gli attacchi
    const DatiMissione w = DatiMissione::carica(DATI + "/missioni/waldheide.toml", v.terreno());
    CHECK(w.conflitto.perche_no(G::guerra_limitata) == "IN GUERRA LIMITATA NON SI TOCCA: COLPIRLO VUOL DIRE ALLARGARLA");
    CHECK(w.conflitto.perche_no(G::guerra_fredda) == "NON OFFERTA: SOLO IN GUERRA CONVENZIONALE");
    const DatiMissione c = DatiMissione::carica(DATI + "/missioni/cintura_nord.toml", v.terreno());
    CHECK(c.conflitto.perche_no(G::guerra_fredda) == "NON IN PACE: SI COLPISCE SOLO A GUERRA INIZIATA");
    CHECK(c.conflitto.perche_no(G::crisi) == "NON IN CRISI: SI COLPISCE SOLO A GUERRA INIZIATA");
    // a un gradino che il foglio non ha scritto, il punto 1 lo scrive il gradino, e in pace l'ordine torna «speciale»
    const auto fredda = c.righe_al_gradino(G::guerra_fredda);
    CHECK(fredda[0].rfind("ORDINE SPECIALE", 0) == 0);
    CHECK(fredda[4] == "1. Situazione: guerra fredda.");
    // gli esercizi non hanno regole né gradino
    const DatiMissione e = DatiMissione::carica(DATI + "/addestramento/es01_circuito.toml", v.terreno());
    CHECK(e.righe_al_gradino(G::guerra_fredda) == e.righe);
}

TEST_CASE("conflitto: nel volo. «Cintura nord» dal pilota di prova a ogni gradino: schema NATO e catena del Patto ricevono il livello atteso") {
    struct Attesa {
        G gradino;
        bool guerra;
        double tensione;
        LivelloNato livello;
    };
    // i due ammessi dal foglio, e i due bassi imposti a mano (come fa un nastro): sono lo stesso volo in un mondo diverso
    const Attesa attese[] = {{G::guerra_fredda, false, 0.0, LivelloNato::pace},
                             {G::crisi, false, 1.0, LivelloNato::allerta},
                             {G::guerra_limitata, true, 2.0, LivelloNato::allerta},
                             {G::guerra_convenzionale, true, 0.0, LivelloNato::guerra}};
    std::vector<std::uint64_t> impronte;
    for (const Attesa& a : attese) {
        CAPTURE(nome_gradino(a.gradino));
        const Volato v = vola("cintura_nord", 900, &a.gradino);
        const ScenaMissione& m = *v.m;
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        CHECK(m.gradino_del_volo() == a.gradino);
        CHECK(m.dati_missione().guerra == a.guerra);
        CHECK(m.volo().stato().tensione == a.tensione);
        CHECK(m.volo().gradino() == a.gradino);
        CHECK(m.volo().livello_nato() == a.livello);
        REQUIRE(m.volo().nato());
        CHECK(m.volo().nato()->schema().livello() == a.livello);          // lo schema del nodo 82
        // la catena del nodo 84. 0.93 (regola zona_093): in guerra limitata il livello della catena è quello del luogo, e la Sosna sta dentro la
        // zona delle operazioni del foglio (il settore di Fulda arriva a 10,90 E): lì è guerra. Lo schema resta in allerta e decide per luogo
        CHECK(m.volo().protezione_patto().livello == (a.gradino == G::guerra_limitata ? LivelloNato::guerra : a.livello));
        // le armi della batteria della missione: libere senza attesa solo nella guerra aperta di oggi
        REQUIRE(m.volo().difesa());
        CHECK(m.volo().difesa()->armi_libere() == (a.gradino == G::guerra_convenzionale));
        CHECK(m.registro().testa.conflitto == chiave_gradino(a.gradino));
        impronte.push_back(v.impronta);
    }
    // di serie, senza dire niente, è il gradino del foglio: guerra limitata
    const Volato serie = vola("cintura_nord", 900);
    CHECK(serie.m->gradino_del_volo() == G::guerra_limitata);
    CHECK(serie.impronta == impronte[2]);
    // a regola spenta il foglio si legge come alla 0.84.3: in pace, col livello dalla tensione; ed è lo stesso volo della guerra fredda
    const Volato spenta = vola("cintura_nord", 900, nullptr, false);
    CHECK_FALSE(spenta.m->dati_missione().guerra);
    CHECK_FALSE(spenta.m->volo().gradino().has_value());
    CHECK(spenta.m->volo().livello_nato() == LivelloNato::pace);
    CHECK(spenta.m->registro().testa.conflitto.empty());
    CHECK(spenta.impronta == impronte[0]);
}

TEST_CASE("conflitto: «Porta aperta» è identica a prima, a regola accesa e spenta") {
    const Volato accesa = vola("porta_aperta", 1500), spenta = vola("porta_aperta", 1500, nullptr, false);
    CHECK(accesa.impronta == spenta.impronta);
    CHECK(accesa.m->gradino_del_volo() == G::guerra_convenzionale);
    CHECK(accesa.m->dati_missione().guerra);
    CHECK(accesa.m->volo().livello_nato() == LivelloNato::guerra);
    CHECK(spenta.m->volo().livello_nato() == LivelloNato::guerra);
    CHECK(accesa.m->volo().stato().tensione == spenta.m->volo().stato().tensione);
    CHECK(accesa.m->registro().controlli() == spenta.m->registro().controlli());
}

TEST_CASE("conflitto: il nastro porta il gradino, e un nastro di prima vola in pace anche dopo la riassegnazione") {
    // un nastro nuovo: guerra limitata scelta, sta nell'intestazione, passa per il file e torna fedele
    {
        Volato v = vola("cintura_nord", 1300);
        RegistroComandi n = v.m->registro();
        n.testa.impronta_finale = v.impronta;
        const RegistroComandi l = RegistroComandi::da_byte(n.in_byte());
        CHECK(l.testa.conflitto == "guerra_limitata");
        ScenaReplay r(DATI, l);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().gradino_del_volo() == G::guerra_limitata);
        CHECK(r.dal_vivo().dati_missione().guerra);
        // lo stesso nastro col gradino cambiato nell'intestazione è un altro volo: diverge
        RegistroComandi altro = l;
        altro.testa.conflitto = "guerra_convenzionale";
        ScenaReplay r2(DATI, altro);
        r2.completa();
        CHECK(r2.divergenza());
    }
    // un nastro della 0.84.3 di «Cintura nord»: volato in pace, col foglio di allora. Oggi il foglio dice guerra limitata: il nastro resta fedele,
    // perché la sua versione spegne la regola
    {
        Volato v = vola("cintura_nord", 1300, nullptr, false, true);   // 0.102.1: coi radar d'allora (regola portata_01012 spenta)
        RegistroComandi n = v.m->registro();
        n.testa.impronta_finale = v.impronta;
        n.testa.versione = "0.84.3";
        const RegistroComandi l = RegistroComandi::da_byte(n.in_byte());
        CHECK(l.testa.conflitto.empty());
        ScenaReplay r(DATI, l);
        CHECK_FALSE(r.dal_vivo().opzioni_gioco().regole.conflitto_085);
        CHECK_FALSE(r.dal_vivo().dati_missione().guerra);
        CHECK(r.dal_vivo().volo().livello_nato() == LivelloNato::pace);
        CHECK_FALSE(r.dal_vivo().volo().gradino().has_value());
        r.completa();
        CHECK_FALSE(r.divergenza());
    }
    // il formato di prima («PRZRPLY8») si legge ancora: è quello di adesso senza gli ultimi due campi (questo volo non ha clic: dalla 1.6.0 quelli sono azioni)
    {
        Volato v = vola("porta_aperta", 700);
        RegistroComandi n = v.m->registro();
        n.testa.conflitto.clear();
        std::vector<std::uint8_t> b = n.in_byte();
        REQUIRE(b[7] == 'A');
        // toglie il campo vuoto del gradino e quello della versione delle regole (1.6.0): un byte ciascuno, la lunghezza 0, subito prima dei punti di controllo
        const std::vector<std::uint8_t> con = n.in_byte();
        RegistroComandi senza = n;
        senza.testa.conflitto = "x";
        const std::vector<std::uint8_t> piu = senza.in_byte();
        REQUIRE(piu.size() == con.size() + 1);
        std::size_t dove = 0;
        while (dove < con.size() && con[dove] == piu[dove]) ++dove;   // il primo byte diverso è la lunghezza del campo
        REQUIRE((b[dove] == 0 && b[dove + 1] == 0));
        b.erase(b.begin() + static_cast<std::ptrdiff_t>(dove), b.begin() + static_cast<std::ptrdiff_t>(dove) + 2);
        b[7] = '8';
        const RegistroComandi vecchio = RegistroComandi::da_byte(b);
        CHECK(vecchio.testa.conflitto.empty());
        CHECK(vecchio.passi() == n.passi());
        CHECK(vecchio.controlli() == n.controlli());
        // un gradino troppo lungo è un file rovinato
        RegistroComandi lungo = n;
        lungo.testa.conflitto = std::string(80, 'g');
        CHECK_THROWS(RegistroComandi::da_byte(lungo.in_byte()));
    }
}

TEST_CASE("conflitto: il codice della partita veloce. Quelli di prima si leggono come prima; C e L sono i gradini nuovi") {
    ParametriRapida p;
    REQUIRE(ParametriRapida::da_codice("R-23PBA-0007C2", p));   // un codice della 0.84.3, in pace
    CHECK(p.gradino == G::guerra_fredda);
    CHECK_FALSE(p.guerra());
    CHECK(p.codice() == "R-23PBA-0007C2");
    REQUIRE(ParametriRapida::da_codice("R-41GBS-00XYZ1", p));   // e uno in guerra
    CHECK(p.gradino == G::guerra_convenzionale);
    CHECK(p.guerra());
    CHECK(p.codice() == "R-41GBS-00XYZ1");
    for (const G g : {G::crisi, G::guerra_limitata}) {
        ParametriRapida q;
        q.tipo = ParametriRapida::radar, q.gradino = g, q.seme = 4242;
        ParametriRapida r;
        REQUIRE(ParametriRapida::da_codice(q.codice(), r));
        CHECK(r.gradino == g);
        CHECK(r.codice() == q.codice());
        CHECK(q.codice()[4] == (g == G::crisi ? 'C' : 'L'));
    }
    CHECK_FALSE(ParametriRapida::da_codice("R-B3XNA-0007C2", p));
    // la schermata offre la missione solo dove un attacco è lecito; il generatore serve lo stesso i codici di prima, per i nastri
    ParametriRapida pace, limitata;
    pace.tipo = limitata.tipo = ParametriRapida::batteria;
    limitata.gradino = G::guerra_limitata;
    CHECK_FALSE(pace.offerta());
    CHECK(limitata.offerta());
    const VoloProva v(DATI);
    const auto leggi = [&](const ParametriRapida& q) {
        const std::string f = cartella() + "/rapida_" + q.codice() + ".toml";
        std::ofstream(f) << genera_rapida(q, DATI, v.terreno(), v.luoghi()).toml;
        return DatiMissione::carica(f, v.terreno());
    };
    const DatiMissione dp = leggi(pace), dl = leggi(limitata);
    CHECK(dp.gradino == G::guerra_fredda);
    CHECK_FALSE(dp.guerra_nel_foglio);   // letta come prima: in pace
    CHECK(dl.gradino == G::guerra_limitata);
    CHECK(dl.guerra_nel_foglio);
    CHECK(dl.conflitto.ammette(G::guerra_limitata));
    CHECK_FALSE(dl.conflitto.ammette(G::guerra_convenzionale));
    // stesso seme, stessa missione: il gradino cambia il mondo, non la rotta
    REQUIRE(dp.rotta.size() == dl.rotta.size());
    for (std::size_t i = 0; i < dp.rotta.size(); ++i) CHECK(dp.rotta[i].x == dl.rotta[i].x);
}

TEST_CASE("conflitto: la scheda degli ordini. La riga SITUAZIONE filtra, non scende sotto lo stato del mondo, e in volo non c'è") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.apri_scelta();
    REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
    m.imposta_stato({});
    m.imposta_situazione(G::guerra_fredda);
    const auto offerti = [&m] {
        int n = 0;
        for (int i = 0; i < static_cast<int>(m.ordini().size()); ++i) n += m.ordine_offerto(i);
        return n;
    };
    const auto del_gioco = [&m] {   // quelli di data/missioni: fra gli ordini possono esserci anche missioni dell'editor
        std::vector<int> r;
        for (int i = 0; i < static_cast<int>(m.ordini().size()); ++i)
            if (m.ordini()[static_cast<std::size_t>(i)].file.rfind(DATI + "/missioni", 0) == 0) r.push_back(i);
        return r;
    };
    REQUIRE(del_gioco().size() == 15u);   // dalla 1.5.0 «Occhio della Rhön»; dalla 0.104 «Cavalleria a terra»; dalla 0.96 T11 e T13; dalla 0.93 «Zona stretta»;   // dalla 0.89 anche P12 e P18   // dalla 0.87 con «Poligono in casa» e «Misura»
    const auto offerti_del_gioco = [&] {
        int n = 0;
        for (const int i : del_gioco()) n += m.ordine_offerto(i);
        return n;
    };
    CHECK(m.situazione() == G::guerra_fredda);
    CHECK(offerti_del_gioco() == 7);   // dalla 1.5.0 anche «Occhio della Rhön», solo in guerra fredda; dalla 0.96 anche T11 e T13; in pace non si colpisce: dei sei attacchi nessuno; dalla 0.87 ci sono i due compiti senza bombe, dalla 0.89 anche P12 e P18
    // freccia a destra, una pressione: un gradino. Tenuta non corre
    ComandiBanco destra, sinistra, niente;
    destra.volo.dir_x = 1, sinistra.volo.dir_x = -1;
    m.passo(destra, DT);
    m.passo(destra, DT);
    CHECK(m.situazione() == G::crisi);
    CHECK(offerti_del_gioco() == 4);   // dalla 0.96 anche T11 e T13, ammessi in crisi; dalla 0.87: «Poligono in casa» è ammessa in crisi, «Misura» no; dalla 0.89 anche «Bersaglio di controllo», «Ospite a Nohra» no
    m.passo(niente, DT);
    m.passo(destra, DT);
    CHECK(m.situazione() == G::guerra_limitata);
    CHECK(offerti_del_gioco() == 6);   // dalla 0.93 anche «Zona stretta», solo in guerra limitata; dalla 0.104 «Cavalleria a terra»
    CHECK(m.ordine_offerto(m.ordine_scelto()));   // la riga scelta è andata su un ordine offerto
    m.passo(niente, DT);
    // un clic a destra della riga, poi a sinistra
    ComandiBanco clic;
    clic.clic = {ClicSchermo::Tipo::sinistro, ScenaMissione::RIGA_SITUAZIONE.x + ScenaMissione::RIGA_SITUAZIONE.w - 10, ScenaMissione::RIGA_SITUAZIONE.y + 5};
    m.passo(clic, DT);
    CHECK(m.situazione() == G::guerra_convenzionale);
    CHECK(offerti_del_gioco() == 7);   // dalla 0.104 anche «Cavalleria a terra»
    m.passo(clic, DT);
    CHECK(m.situazione() == G::guerra_convenzionale);   // oltre non si va
    clic.clic.x = ScenaMissione::RIGA_SITUAZIONE.x + 10;
    m.passo(clic, DT);
    CHECK(m.situazione() == G::guerra_limitata);
    // Invio su un ordine non offerto non porta al briefing; su uno offerto sì, e la missione prende la situazione scelta
    int waldheide = -1, lauda = -1;
    for (const int i : del_gioco()) {
        if (m.ordini()[static_cast<std::size_t>(i)].nome == "Waldheide") waldheide = i;
        if (m.ordini()[static_cast<std::size_t>(i)].nome == "Lauda") lauda = i;
    }
    REQUIRE(waldheide >= 0);
    REQUIRE(lauda >= 0);
    ComandiBanco tasto;
    tasto.mfd_tasto = waldheide;
    m.passo(tasto, DT);
    m.passo(invio(), DT);
    CHECK(m.fase() == ScenaMissione::Fase::scelta);
    {
        // la scheda si disegna, con la riga e i perché
        Tela t;
        m.disegna(t, 1.0, {});
    }
    clic.clic.x = ScenaMissione::RIGA_SITUAZIONE.x + ScenaMissione::RIGA_SITUAZIONE.w - 10;
    m.passo(clic, DT);
    REQUIRE(m.situazione() == G::guerra_convenzionale);
    tasto.mfd_tasto = lauda;
    m.passo(tasto, DT);
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(m.dati_missione().nome == "Lauda");
    CHECK(m.dati_missione().gradino == G::guerra_convenzionale);
    CHECK(m.gradino_del_volo() == G::guerra_convenzionale);
    // sul briefing un clic sull'ordine volta il foglio: dietro ci sono le regole. Un altro clic torna all'ordine
    CHECK_FALSE(m.foglio_regole());
    ComandiBanco foglio;
    foglio.clic = {ClicSchermo::Tipo::sinistro, mezzo_x(briefing::ORDINE), mezzo_y(briefing::ORDINE)};
    m.passo(foglio, DT);
    CHECK(m.foglio_regole());
    {
        Tela t;
        m.disegna(t, 1.0, {});
    }
    m.passo(foglio, DT);
    CHECK_FALSE(m.foglio_regole());

    // lo stato del mondo: con la tensione da 1 non si scende sotto la crisi; in guerra aperta la situazione è una sola, e tutte le missioni ci sono
    ScenaMissione n(DATI, DATI + "/missioni/porta_aperta.toml");
    n.apri_scelta();
    StatoTeatro s;
    s.tensione = 1.5;
    n.imposta_stato(s);
    n.imposta_situazione(G::guerra_fredda);
    CHECK(n.situazione_minima() == G::crisi);
    CHECK(n.situazione() == G::crisi);
    n.cambia_situazione(-1);
    CHECK(n.situazione() == G::crisi);
    s.guerra_aperta = true, s.sortite = 1;
    n.imposta_stato(s);
    n.imposta_situazione(G::guerra_fredda);
    CHECK(n.situazione() == G::guerra_convenzionale);
    n.cambia_situazione(-1);
    CHECK(n.situazione() == G::guerra_convenzionale);
    // e una missione di guerra limitata, volata col mondo in guerra aperta, è guerra convenzionale: come alla 0.84.3, dove il mondo in guerra faceva di ogni missione una di guerra
    ScenaMissione q(DATI, DATI + "/missioni/cintura_nord.toml");
    q.imposta_stato(s);
    CHECK(q.dati_missione().gradino == G::guerra_limitata);
    CHECK(q.gradino_del_volo() == G::guerra_convenzionale);
}
