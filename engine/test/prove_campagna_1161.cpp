// Correzione 1.16.1 (D118): la campagna continua da una versione all'altra. I salvataggi di engine/test/campagne li ha scritti il motore di ogni versione, con
// tre sortite vere e i loro scoppi; accanto, «cose_<versione>.txt» è quel che la stessa versione dice di ogni cosa rotta: nome e posizione, non indici.
//
// Il catalogo cambiato si prova in due modi: a tavolino, su un CatalogoTeatro ritoccato, e nel gioco, con una cartella di dati di soli collegamenti in cui
// luoghi.toml e colonne_fulda.toml sono altri.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "campagna.hpp"
#include "colonne.hpp"
#include "danni_mondo.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "grafica/lotti.hpp"
#include "luoghi.hpp"
#include "nucleo/terreno.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "spia_fogli.hpp"
#include "stato_teatro.hpp"
#include "volo_prova.hpp"

#ifdef __linux__
#include <unistd.h>
#endif

using namespace prizrak;
namespace fs = std::filesystem;

namespace {
const std::string DATI = PRIZRAK_DATI, CAMPAGNE = DATI + "/../engine/test/campagne", IO = PRIZRAK_VERSIONE;
constexpr double DT = 1.0 / 60.0;
using E = Campagna::Esito;
using G = StatoTeatro::Genere;

std::string leggi(const fs::path& p) {
    std::string s;
    leggi_file(p.string(), s);
    return s;
}
void scrivi(const fs::path& p, const std::string& s) { std::ofstream(p, std::ios::binary) << s; }
std::string dopo_la_prima(const std::string& s) { return s.substr(s.find('\n') + 1); }

std::string qui(double x, double y) {   // una posizione com'è scritta in cose_<versione>.txt: a un decimale
    char b[64];
    std::snprintf(b, sizeof b, "%.1f|%.1f", x, y);
    return b;
}

struct Cartella {   // provvisoria, col numero del processo: due giri insieme non si pestano i piedi
    std::string c;
    explicit Cartella(const std::string& nome) {
#ifdef __linux__
        const std::string mio = std::to_string(getpid());
#else
        const std::string mio = "x";
#endif
        c = (fs::temp_directory_path() / ("prizrak_prove_1161_" + mio + "_" + nome)).string();
        togli();
        fs::create_directories(c);
    }
    Cartella(const Cartella&) = delete;
    Cartella& operator=(const Cartella&) = delete;
    ~Cartella() { togli(); }
    void togli() const {
        std::error_code e;
        fs::permissions(c, fs::perms::owner_all, e);
        fs::remove_all(c, e);   // non segue i collegamenti
    }
    std::set<std::string> file() const {
        std::set<std::string> s;
        for (const auto& e : fs::directory_iterator(c)) s.insert(e.path().filename().string());
        return s;
    }
};

std::vector<std::string> versioni_salvate() {
    std::vector<std::string> v;
    for (const auto& e : fs::directory_iterator(CAMPAGNE))
        if (const std::string n = e.path().filename().string(); n.rfind("teatro_", 0) == 0) v.push_back(n.substr(7, n.size() - 11));
    std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return versione_mondo(a) < versione_mondo(b); });
    return v;
}
std::string salvata(const std::string& v) { return leggi(CAMPAGNE + "/teatro_" + v + ".txt"); }

std::vector<std::string> campi(const std::string& riga) {
    std::vector<std::string> c;
    std::istringstream r(riga);
    for (std::string f; std::getline(r, f, '|');) c.push_back(f);
    return c;
}

const VoloProva& teatro() {   // con tutti i siti accesi
    static const std::unique_ptr<VoloProva> v = [] {
        auto q = std::make_unique<VoloProva>(DATI);
        q->imposta_altri_siti(true);
        return q;
    }();
    return *v;
}
CatalogoTeatro catalogo_di(const VoloProva& v) { return catalogo_teatro(v.luoghi(), v.colonne(), v.difesa(), v.terreno()); }
const CatalogoTeatro& catalogo() {
    static const CatalogoTeatro c = catalogo_di(teatro());
    return c;
}

// Che cosa è rotto, detto per nome e posizione, come le righe di cose_<versione>.txt. I corpi si leggono dal mondo di quel volo
std::vector<std::string> cose(const StatoTeatro& st, const VoloProva& v) {
    std::vector<std::string> r;
    char b[400];
    const auto& lu = v.luoghi();
    for (const auto& p : st.perdite) {
        if (p.genere == G::struttura) {
            const auto k = static_cast<std::size_t>(std::stoi(p.chiave));
            const auto& i = lu.istanze()[k];
            std::snprintf(b, sizeof b, "STRUTTURA|%s|%s|%.1f|%.1f", lu.tutti()[static_cast<std::size_t>(lu.proprieta()[k].luogo)].nome.c_str(), lu.proprieta()[k].modello.c_str(), i.x, i.y);
        } else if (p.genere == G::mezzo) {
            const auto& z = v.colonne()->mezzi()[static_cast<std::size_t>(std::stoi(p.chiave))];
            std::snprintf(b, sizeof b, "MEZZO|%s|%d|%s|%s", v.colonne()->colonne()[static_cast<std::size_t>(z.colonna)].nome.c_str(), z.posto, z.nome.c_str(), z.ruolo.c_str());
        } else {
            double x = 0, y = 0;
            for (const auto& e : v.difesa()->elementi())
                if (e.nome == p.chiave) x = v.difesa()->istanze()[e.istanza].x, y = v.difesa()->istanze()[e.istanza].y;
            std::snprintf(b, sizeof b, "ELEMENTO|%s|%s|%.1f|%.1f", p.chiave.c_str(), p.ruolo.c_str(), x, y);
        }
        r.push_back(b);
    }
    for (const auto& [id, stato] : st.corpi) {
        Popolamento::CorpoVicino c;
        REQUIRE(const_cast<MondoDelVolo&>(v.mondo()).corpo(static_cast<std::uint32_t>(id >> 32), static_cast<std::uint32_t>(id), c));
        std::snprintf(b, sizeof b, "CORPO|%s|%.1f|%.1f|%d", c.file->c_str(), static_cast<double>(c.x), static_cast<double>(c.y), stato);
        r.push_back(b);
    }
    return r;
}
std::vector<std::string> righe(const std::string& testo) {
    std::vector<std::string> r;
    std::istringstream i(testo);
    for (std::string s; std::getline(i, s);) r.push_back(s);
    return r;
}

std::unique_ptr<ScenaMissione> gioco(const std::string& cartella, const std::string& dati = DATI) {
    auto m = std::make_unique<ScenaMissione>(dati, dati + "/missioni/porta_aperta.toml");
    m->salva_replay_in(cartella);
    m->apri_scelta();
    return m;
}
void sortita(ScenaMissione& m, double secondi = 3.0) {
    int k = -1;
    for (int i = 0; i < static_cast<int>(m.ordini().size()); ++i)
        if (m.ordini()[static_cast<std::size_t>(i)].file.find("porta_aperta") != std::string::npos) k = i;
    REQUIRE(k >= 0);
    m.scegli_ordine(k);
    m.decolla();
    for (int i = 0; i < static_cast<int>(secondi * 60.0) && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo({}, DT);
    ComandiBanco c;
    c.fine_missione = true;
    m.passo(c, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    m.chiudi_rientro();
}
void alla_scheda(ScenaMissione& m) {
    ComandiBanco c;
    c.conferma = true;
    m.passo(c, DT), m.passo({}, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
}
}  // namespace

TEST_CASE("campagna 1.16.1: il catalogo dei luoghi e delle colonne è ancora quello delle versioni dalla 0.84.0 alla 1.16.0") {
    INFO("Il catalogo (data/luoghi/luoghi.toml o data/scenari/colonne_fulda.toml, o l'ordine in cui li legge il codice) è cambiato. Non aggiornate CATALOGO_0840: è il catalogo di "
         "chi non aveva ancora l'identità delle cose. I salvataggi dalla 1.16.1 in poi si ritrovano da soli; in quelli dalla 0.84.0 alla 1.16.0 le strutture e i mezzi delle colonne resterebbero "
         "fuori (il gioco lo dice, e tiene una copia). Per riportare anche loro ci vuole l'elenco di allora: i due file com'erano nel tag v1.16.0, letti con Luoghi::carica e Colonne, danno il "
         "CatalogoTeatro con cui rifare le righe ZS e ZM (scrivi_campagna). Poi questa prova si cambia in una che lo controlla.");
    CHECK(catalogo().impronta() == CATALOGO_0840);
    CHECK(CATALOGO_0840 != 0u);
}

TEST_CASE("campagna 1.16.1: i salvataggi veri delle versioni di prima continuano, coi danni sulle stesse cose") {
    const std::vector<std::string> v = versioni_salvate();
    for (const char* serve : {"0.84.0", "1.0.0", "1.9.0", "1.15.0", "1.16.0"}) CHECK(std::find(v.begin(), v.end(), serve) != v.end());
    for (const std::string& ver : v) {
        CAPTURE(ver);
        const std::string testo = salvata(ver);
        REQUIRE(testo.rfind(ver + "\n", 0) == 0);
        const Campagna c = leggi_campagna(testo, IO, catalogo());
        CHECK(c.perche == "");
        REQUIRE(c.esito == E::continua);
        CHECK(c.versione == ver);
        CHECK(c.lasciate == 0);
        CHECK(c.stato.in_testo() == dopo_la_prima(testo));   // niente perso e niente cambiato
        // c'è davvero di tutto
        const StatoTeatro& s = c.stato;
        for (const G g : {G::elemento, G::struttura, G::mezzo}) CHECK(std::any_of(s.perdite.begin(), s.perdite.end(), [&](const auto& p) { return p.genere == g; }));
        CHECK(s.sortite == 3);
        CHECK(s.corpi.size() >= 5u);
        CHECK(s.crateri.size() >= 5u);
        CHECK(s.macchine_rimaste() == 3);
        CHECK(s.ricambi.at("mezzo") < 60);
        CHECK(s.ricambi.at("radar") < 6);
        CHECK(cose(s, teatro()) == righe(leggi(CAMPAGNE + "/cose_" + ver + ".txt")));
    }
}

TEST_CASE("campagna 1.16.1: la guerra della 1.0.0 e quella della 1.16.0 nel gioco: la scheda, i relitti in volo, la sortita dopo e il suo nastro") {
    for (const std::string ver : {"1.0.0", "1.16.0"}) {
        CAPTURE(ver);
        const Cartella c("continua_" + ver);
        const std::string testo = salvata(ver), stato = dopo_la_prima(testo);
        scrivi(c.c + "/teatro.txt", testo);
        auto m = gioco(c.c);
        CHECK(m->avviso_campagna() == "LA GUERRA CONTINUA DALLA VERSIONE " + ver);
        CHECK(m->stato_teatro().in_testo() == stato);
        CHECK(c.file() == std::set<std::string>{"teatro.txt"});   // letta per intero: nessuna copia, e il file non si tocca finché non si vola
        CHECK(leggi(c.c + "/teatro.txt") == testo);
        sortita(*m);
        CHECK(m->avviso_campagna().empty());
        // in volo: ogni cosa di allora è un relitto, dov'era allora. Quel che sta sotto un sito acceso, o è già a posto, non si guarda
        std::set<std::string> relitti;
        for (const auto& i : m->volo().istanze_luoghi())
            if (i.relitto) relitti.insert(qui(i.x, i.y));
        int strutture = 0;
        for (const std::string& r : righe(leggi(CAMPAGNE + "/cose_" + ver + ".txt")))
            if (const auto q = campi(r); q[0] == "STRUTTURA") {
                CAPTURE(r);
                CHECK(relitti.contains(q[3] + "|" + q[4]));
                ++strutture;
            }
        CHECK(strutture >= 10);
        CHECK(static_cast<int>(relitti.size()) == strutture);   // e nient'altro
        for (const auto& p : StatoTeatro::da_testo(stato).perdite)
            if (p.genere == G::mezzo) CHECK(m->volo().colonne()->mezzi()[static_cast<std::size_t>(std::stoi(p.chiave))].distrutto);
        // il nastro: la testa porta lo stato nella forma di sempre, e si rivede fedele
        const std::string nastro = m->ultimo_replay();
        const RegistroComandi reg = RegistroComandi::carica(nastro);
        CHECK(reg.testa.stato.rfind("T|", 0) == 0);
        CHECK(StatoTeatro::da_testo(reg.testa.stato).in_testo() == reg.testa.stato);
        CHECK(reg.testa.stato.find("\nZ") == std::string::npos);
        ScenaReplay r(DATI, reg);
        r.completa();
        CHECK_FALSE(r.divergenza());
        // il salvataggio nuovo: di questa versione, con la sua somma; e alla riapertura non c'è più niente da dire
        const std::string dopo = leggi(c.c + "/teatro.txt");
        CHECK(dopo.rfind(IO + "\nZ|1|", 0) == 0);
        const Campagna d = leggi_campagna(dopo, IO, catalogo());
        CHECK(d.esito == E::stessa);
        CHECK(d.stato.sortite == 4);
        CHECK(d.stato.in_testo() == m->stato_teatro().in_testo());
        auto n = gioco(c.c);
        CHECK(n->avviso_campagna().empty());
        CHECK(n->stato_teatro().in_testo() == m->stato_teatro().in_testo());
        CHECK_FALSE(fs::exists(c.c + "/teatro.txt.nuovo"));
        CHECK_FALSE(fs::exists(c.c + "/teatro_" + ver + ".txt"));
    }
}

namespace {
// Il catalogo di una versione futura: un luogo nuovo in mezzo, uno tolto, uno spostato, una colonna più lunga e un'altra col terzo mezzo cambiato
struct Futuro {
    CatalogoTeatro c = catalogo();
    std::string tolto, spostato, allungata, cambiata;
};
Futuro futuro(const StatoTeatro& s) {
    Futuro f;
    // fra i luoghi con una struttura rotta: il primo si toglie, il secondo si sposta di tre chilometri
    std::vector<std::string> luoghi;
    for (const auto& p : s.perdite)
        if (p.genere == G::struttura && std::find(luoghi.begin(), luoghi.end(), p.posto) == luoghi.end()) luoghi.push_back(p.posto);
    REQUIRE(luoghi.size() >= 4u);
    f.tolto = luoghi[0], f.spostato = luoghi[1];
    std::erase_if(f.c.strutture, [&](const auto& q) { return q.luogo == f.tolto; });
    for (auto& q : f.c.strutture)
        if (q.luogo == f.spostato) q.x += 3000.0, q.y -= 1500.0;
    // il luogo nuovo sta in testa a tutti, coi modelli di quelli che si rompono: sposta ogni indice
    std::vector<CatalogoTeatro::Struttura> nuovo;
    for (const char* m : {"ponte_stradale", "serbatoio", "trasformatore", "hangar"}) nuovo.push_back({"Luogo nuovo", m, 1000.0, 2000.0, 0.0, 0.0});
    f.c.strutture.insert(f.c.strutture.begin() + 1, nuovo.begin(), nuovo.end());
    std::vector<std::string> colonne;
    for (const auto& p : s.perdite)
        if (p.genere == G::mezzo && std::find(colonne.begin(), colonne.end(), p.posto) == colonne.end()) colonne.push_back(p.posto);
    REQUIRE(colonne.size() >= 2u);
    f.allungata = colonne[0], f.cambiata = colonne[1];
    auto& mm = f.c.mezzi;
    const auto ultimo = std::find_if(mm.rbegin(), mm.rend(), [&](const auto& q) { return q.colonna == f.allungata; });
    CatalogoTeatro::Mezzo in_piu = *ultimo;
    ++in_piu.posto;
    mm.insert(ultimo.base(), in_piu);
    for (const auto& p : s.perdite)
        if (p.genere == G::mezzo && p.posto == f.cambiata)
            for (auto& q : mm)
                if (q.colonna == f.cambiata && q.posto == catalogo().mezzi[static_cast<std::size_t>(std::stoi(p.chiave))].posto) q.modello = "un_altro", q.ruolo = "carro";
    return f;
}
}  // namespace

TEST_CASE("campagna 1.16.1: col catalogo cambiato ogni cosa si ritrova per quello che è, e il resto si conta") {
    const StatoTeatro s = StatoTeatro::da_testo(dopo_la_prima(salvata("1.16.0")));
    const Futuro f = futuro(s);
    CHECK(f.c.impronta() != catalogo().impronta());
    const std::string file = scrivi_campagna(s, IO, catalogo());
    const Campagna c = leggi_campagna(file, "1.17.0", f.c);
    CHECK(c.esito == E::in_parte);
    std::size_t trovate = 0;
    int perse = 0, spostate = 0;
    for (const auto& p : s.perdite) {
        CAPTURE(p.posto);
        CAPTURE(p.chiave);
        if (p.genere == G::elemento) {
            CHECK(c.stato.perso(p.genere, p.chiave));
            ++trovate;
            continue;
        }
        const auto k = static_cast<std::size_t>(std::stoi(p.chiave));
        // cercata qui con un'altra strada: nome e posizione nel catalogo nuovo, tenendo conto dello spostamento
        int atteso = -1;
        if (p.genere == G::struttura) {
            const auto& q = catalogo().strutture[k];
            const double sx = q.luogo == f.spostato ? 3000.0 : 0.0, sy = q.luogo == f.spostato ? -1500.0 : 0.0;
            for (std::size_t i = 0; i < f.c.strutture.size(); ++i)
                if (const auto& a = f.c.strutture[i]; a.luogo == q.luogo && a.modello == q.modello && std::hypot(a.x - q.x - sx, a.y - q.y - sy) < 0.5) atteso = static_cast<int>(i);
            CHECK((atteso < 0) == (q.luogo == f.tolto));
            spostate += q.luogo == f.spostato;
        } else {
            const auto& q = catalogo().mezzi[k];
            for (std::size_t i = 0; i < f.c.mezzi.size(); ++i)
                if (const auto& a = f.c.mezzi[i]; a.colonna == q.colonna && a.posto == q.posto && a.modello == q.modello) atteso = static_cast<int>(i);
            CHECK((atteso < 0) == (q.colonna == f.cambiata));
        }
        if (atteso < 0) {
            ++perse;
            continue;
        }
        ++trovate;
        const auto it = std::find_if(c.stato.perdite.begin(), c.stato.perdite.end(), [&](const auto& a) { return a.genere == p.genere && a.chiave == std::to_string(atteso); });
        REQUIRE(it != c.stato.perdite.end());
        CHECK(it->posto == p.posto);
        CHECK(it->ruolo == p.ruolo);
        CHECK(it->ora_h == p.ora_h);
        CHECK(it->fatto_h == p.fatto_h);
        CHECK(it->in_lavoro == p.in_lavoro);
    }
    CHECK(c.stato.perdite.size() == trovate);   // e nessuna in più
    CHECK(perse >= 2);
    CHECK(spostate >= 1);
    CHECK(c.lasciate == perse);
    CHECK(avviso_campagna(c, "replay/teatro_" + IO + ".txt") == "LA GUERRA CONTINUA DALLA " + IO + ". " + std::to_string(perse) + " COSE NON SI RITROVANO: IL FILE DI PRIMA È IN replay/teatro_" + IO + ".txt");
    CHECK(c.stato.corpi == s.corpi);
    CHECK(c.stato.crateri == s.crateri);
    CHECK(c.stato.ricambi == s.ricambi);
    // riscritta dalla versione nuova, è a posto per lei
    const Campagna d = leggi_campagna(scrivi_campagna(c.stato, "1.17.0", f.c), "1.17.0", f.c);
    CHECK(d.esito == E::stessa);
    CHECK(d.stato.in_testo() == c.stato.in_testo());
    // lo stesso stato scritto dalla 1.16.0, senza identità: gli indici sono di un altro catalogo, e strutture e mezzi restano fuori tutti
    const Campagna v = leggi_campagna(salvata("1.16.0"), "1.17.0", f.c);
    CHECK(v.esito == E::in_parte);
    CHECK(std::all_of(v.stato.perdite.begin(), v.stato.perdite.end(), [](const auto& p) { return p.genere == G::elemento; }));
    CHECK(v.lasciate + static_cast<int>(v.stato.perdite.size()) == static_cast<int>(s.perdite.size()));
    CHECK(v.stato.corpi == s.corpi);
}

TEST_CASE("campagna 1.16.1: nel dubbio una struttura resta fuori") {
    // due luoghi con lo stesso nome e la stessa pianta: sono cose diverse
    CatalogoTeatro a;
    a.strutture = {{"Neustadt", "ponte_stradale", 100.0, 100.0, 5.0, 5.0}, {"Neustadt", "ponte_stradale", 90100.0, 100.0, 5.0, 5.0}, {"Altstadt", "ponte_stradale", 500.0, 0.0, 0.0, 0.0}, {"Altstadt", "serbatoio", 500.0, 0.0, 0.0, 0.0}};
    StatoTeatro s;
    s.sortite = 1;
    for (const char* k : {"0", "2", "3"}) s.aggiungi({G::struttura, k, a.strutture[static_cast<std::size_t>(std::stoi(k))].luogo, genere_struttura(a.strutture[static_cast<std::size_t>(std::stoi(k))].modello), 1.0, 36.0});
    const std::string file = scrivi_campagna(s, IO, a);
    const auto dove = [&](const CatalogoTeatro& c) {
        std::string r;
        for (const auto& p : leggi_campagna(file, "1.17.0", c).stato.perdite) r += p.chiave + " ";
        return r;
    };
    CatalogoTeatro b = a;
    b.strutture.insert(b.strutture.begin(), {"Prima", "ponte_stradale", 0.0, 0.0, 0.0, 0.0});
    CHECK(dove(b) == "1 3 4 ");
    b.strutture.erase(b.strutture.begin() + 1);   // il Neustadt rotto non c'è più: l'altro non prende il suo danno
    CHECK(dove(b) == "2 3 ");
    b = a;
    b.strutture[2].modello = "serbatoio";   // al posto del ponte c'è un'altra cosa; e adesso i serbatoi lì sono due
    CHECK(dove(b) == "0 ");
    b = a;
    b.strutture[2].x += 700.0, b.strutture[3].x += 700.0;   // Altstadt spostato intero
    b.strutture.insert(b.strutture.begin(), {"Prima", "ponte_stradale", 0.0, 0.0, 0.0, 0.0});
    CHECK(dove(b) == "1 3 4 ");
    b.strutture[3].x += 40.0, b.strutture[3].dx += 40.0;    // e il ponte, dentro Altstadt, da un'altra parte
    CHECK(dove(b) == "1 4 ");
    // colonne: una rinominata, una batteria tolta, un pezzo della difesa che non c'è più
    StatoTeatro q;
    q.sortite = 1;
    q.aggiungi({G::elemento, "Sito: HPI", "Sito", "hpi", 1.0, 12.0}), q.aggiungi({G::elemento, "Sito: PAR", "Sito", "par", 1.0, 12.0});
    q.spostati = {{"Sito", 1.0, 2.0, 0.0, 0.0}, {"Altro", 1.0, 2.0, 0.0, 0.0}};
    q.ritardi_h = {{"Colonna A", 1.0}, {"Colonna B", 2.0}};
    CatalogoTeatro d = a;
    d.elementi = {{"Sito: HPI", "Sito", "hpi"}, {"Sito: PAR", "Sito", "cwar"}}, d.batterie = {"Sito"}, d.colonne = {"Colonna B"};
    const Campagna c = leggi_campagna(scrivi_campagna(q, IO, a), "1.17.0", d);
    CHECK(c.lasciate == 3);
    CHECK(c.stato.perdite.size() == 1u);
    CHECK(c.stato.spostati.size() == 1u);
    CHECK(c.stato.ritardi_h.size() == 1u);
}

TEST_CASE("campagna 1.16.1: nel gioco, con luoghi.toml e le colonne cambiati, i relitti sono al loro posto") {
    // una cartella di dati di soli collegamenti, con due file ritoccati: un luogo nuovo prima di tutti, uno tolto, una colonna più lunga in testa
    const Cartella dati("dati"), c("altro_catalogo");
    const fs::path d = fs::canonical(DATI);
    for (const auto& e : fs::directory_iterator(d))
        if (e.path().filename() != "luoghi" && e.path().filename() != "scenari") fs::create_symlink(e.path(), fs::path(dati.c) / e.path().filename());
    for (const char* q : {"luoghi", "scenari"}) {
        fs::create_directories(dati.c + "/" + q);
        for (const auto& e : fs::directory_iterator(d / q)) fs::copy_file(e.path(), fs::path(dati.c) / q / e.path().filename());
    }
    const StatoTeatro s = StatoTeatro::da_testo(dopo_la_prima(salvata("1.16.0")));
    std::string tolto;
    for (const auto& p : s.perdite)
        if (p.genere == G::struttura && p.ruolo == "ponte") tolto = p.posto;
    REQUIRE_FALSE(tolto.empty());
    std::string lu = leggi(d / "luoghi" / "luoghi.toml");
    const std::size_t nome = lu.find("nome = \"" + tolto + "\"");
    REQUIRE(nome != std::string::npos);
    const std::size_t da = lu.rfind("[[luogo]]", nome), a = lu.find("[[luogo]]", nome);
    REQUIRE(a != std::string::npos);
    std::string blocco = lu.substr(da, a - da);
    lu.erase(da, a - da);
    blocco.replace(blocco.find(tolto), tolto.size(), "Ponte che prima non c'era");
    const std::size_t lat = blocco.find("lat = ");
    REQUIRE(lat != std::string::npos);
    blocco.replace(lat, blocco.find('\n', lat) - lat, "lat = 50.9");
    lu.insert(lu.find("[[luogo]]"), blocco);
    scrivi(dati.c + "/luoghi/luoghi.toml", lu);
    std::string co = leggi(d / "scenari" / "colonne_fulda.toml");
    const std::size_t mezzi = co.find(']', co.find("mezzi = ["));
    co.insert(mezzi, ", \"carro_m1\", \"carro_m1\"");
    scrivi(dati.c + "/scenari/colonne_fulda.toml", co);

    // la guerra della 1.16.0 come la salva questa versione
    scrivi(c.c + "/teatro.txt", scrivi_campagna(s, IO, catalogo()));
    auto m = gioco(c.c, dati.c);
    CHECK(m->avviso_campagna().rfind("LA GUERRA CONTINUA DALLA " + IO + ". UNA COSA NON SI RITROVA: IL FILE DI PRIMA È IN ", 0) == 0);
    CHECK(c.file() == std::set<std::string>{"teatro.txt", "teatro_" + IO + ".txt"});
    CHECK(leggi(c.c + "/teatro.txt") == leggi(c.c + "/teatro_" + IO + ".txt"));
    std::vector<std::string> prima = cose(s, teatro());
    REQUIRE(std::erase_if(prima, [&](const std::string& r) { return r.rfind("STRUTTURA|" + tolto + "|", 0) == 0; }) == 1u);
    VoloProva v(dati.c);
    v.imposta_altri_siti(true);
    CHECK(v.luoghi().istanze().size() == teatro().luoghi().istanze().size());
    CHECK(v.colonne()->mezzi().size() == teatro().colonne()->mezzi().size() + 2u);
    CHECK(cose(m->stato_teatro(), v) == prima);
    int cambiati = 0;
    for (const auto& p : m->stato_teatro().perdite) cambiati += p.genere != G::elemento && !s.perso(p.genere, p.chiave);
    CHECK(cambiati >= 5);   // gli indici sono davvero altri
    // e in volo
    v.imposta_stato(m->stato_teatro());
    std::set<std::string> relitti, attesi;
    for (const auto& i : v.istanze_luoghi())
        if (i.relitto) relitti.insert(qui(i.x, i.y));
    for (const std::string& r : prima)
        if (const auto q = campi(r); q[0] == "STRUTTURA") attesi.insert(q[3] + "|" + q[4]);
    CHECK(relitti == attesi);
    // e la sortita dopo parte, si chiude e si salva
    sortita(*m);
    CHECK(leggi_campagna(leggi(c.c + "/teatro.txt"), IO, catalogo_di(v)).esito == E::stessa);
}

TEST_CASE("campagna 1.16.1: un file rovinato non si carica mai a metà") {
    const std::string vecchio = salvata("1.16.0");
    const StatoTeatro s = StatoTeatro::da_testo(dopo_la_prima(vecchio));
    const std::string nuovo = scrivi_campagna(s, IO, catalogo()), stato = s.in_testo();
    REQUIRE(leggi_campagna(nuovo, IO, catalogo()).esito == E::stessa);
    // troncato in ogni punto. Con la somma si vede sempre
    int male = 0;
    for (std::size_t n = 0; n < nuovo.size(); ++n) male += leggi_campagna(nuovo.substr(0, n), IO, catalogo()).esito != E::da_parte;
    CHECK(male == 0);
    // senza la somma (fino alla 1.16.0), tranne quando il taglio cade alla fine di una riga dopo le macchine: è un limite di quei file, non si può sapere
    const std::size_t macchine = vecchio.find("\nP|");
    int a_filo = 0;
    for (std::size_t n = 0; n < vecchio.size(); ++n) {
        const Campagna c = leggi_campagna(vecchio.substr(0, n), IO, catalogo());
        if (c.esito == E::da_parte) continue;
        if (n > macchine && vecchio[n - 1] == '\n') ++a_filo;
        else ++male;
    }
    CHECK(male == 0);
    CHECK(a_filo > 0);
    // byte a caso: o si mette da parte, o la guerra è quella
    std::mt19937 g(1161);
    int passati = 0;
    for (int i = 0; i < 3000; ++i) {
        std::string t = nuovo;
        for (int k = 0, quanti = 1 + static_cast<int>(g() % 3u); k < quanti; ++k) t[g() % t.size()] = static_cast<char>(g() & 0xFFu);
        const Campagna c = leggi_campagna(t, IO, catalogo());
        if (c.esito == E::da_parte) continue;
        ++passati;
        male += c.stato.in_testo() != stato;
    }
    CHECK(male == 0);
    CHECK(passati < 100);
    for (int i = 0; i < 1000; ++i) {   // spazzatura intera, e pezzi di file mescolati
        std::string t;
        for (int k = 0, quanti = static_cast<int>(g() % 200u); k < quanti; ++k) t += static_cast<char>(g() & 0xFFu);
        CHECK(leggi_campagna(t, IO, catalogo()).esito == E::da_parte);
        CHECK(leggi_campagna(IO + "\n" + t, IO, catalogo()).esito == E::da_parte);
    }
    for (const char* t : {"", "\n", "1.16.0", "1.16.0\n", "1.16.0\n\n", "1.16.1\nZ|1|0|0\n", "1.16.1\nZ|\n", "1.16.1\nZ", "T|0|0|0|3\n", "1.16\nT|0|0|0|3\n", "1.16.0 \nT|0|0|0|3\n", "-1.16.0\nT|0|0|0|3\n", "1.16.0\nT|nan|0|0|3\n",
                          "1.16.0\nT|1|1|1|3\nG|1\n", "1.16.0\nT|0|0|0|3\nT|0|0|0|3\n", "1.16.0\nT|0|0|0|3\nK|1e30|0|5\n", "1.16.0\nT|0|0|0|3\nK|-9000000|0|-55\n", "1.16.0\nT|0|0|0|3\nP|7|1|x|ponte|0|1|0|0\n", "1.16.0\nT|0|0|0|3\nM|-1|3\n"}) {
        CAPTURE(t);
        CHECK(leggi_campagna(t, IO, catalogo()).esito == E::da_parte);
    }
    // le altre versioni
    const std::string corpo = dopo_la_prima(vecchio);
    CHECK(leggi_campagna("0.83.1\n" + corpo, IO, catalogo()).esito == E::da_parte);
    CHECK(leggi_campagna("0.84.0\n" + corpo, IO, catalogo()).esito == E::continua);
    CHECK(leggi_campagna("1.17.0\n" + corpo, IO, catalogo()).esito == E::da_parte);
    CHECK(leggi_campagna(scrivi_campagna(s, "2.0.0", catalogo()), IO, catalogo()).versione == "2.0.0");
    // un teatro intatto di un'altra versione non ha niente da raccontare; e i fine riga di Windows non sono un guasto
    CHECK(leggi_campagna("1.9.0\nT|0.000000|0|0.000000|3\n", IO, catalogo()).esito == E::nessuna);
    std::string windows;
    for (const char ch : vecchio) windows += ch == '\n' ? "\r\n" : std::string(1, ch);
    CHECK(leggi_campagna(windows, IO, catalogo()).stato.in_testo() == corpo);
    // un indice che non torna col nome scritto accanto resta fuori
    std::string storto = vecchio;
    const std::size_t p = storto.find("\nP|1|") + 5;
    storto.replace(p, storto.find('|', p) - p, "0");
    const Campagna c = leggi_campagna(storto, IO, catalogo());
    CHECK(c.esito == E::in_parte);
    CHECK(c.lasciate == 1);
}

TEST_CASE("campagna 1.16.1: un file vecchio rovinato che passa non ferma il gioco") {
    // senza somma un numero cambiato in un altro numero non si vede: ci si vola lo stesso
    const std::string vecchio = salvata("1.16.0");
    std::mt19937 g(1162);
    VoloProva v(DATI);
    int volati = 0;
    for (int i = 0; i < 4000 && volati < 12; ++i) {
        std::string t = vecchio;
        for (int k = 0; k < 6; ++k) {
            const std::size_t q = 10 + g() % (t.size() - 10);
            if (t[q] >= '0' && t[q] <= '9') t[q] = static_cast<char>('0' + g() % 10u);
        }
        const Campagna c = leggi_campagna(t, IO, catalogo());
        if (c.esito == E::da_parte) continue;
        ++volati;
        v.imposta_stato(c.stato);
        for (int k = 0; k < 20; ++k) v.passo({}, DT);
        const StatoTeatro dopo = v.chiudi_sortita(1.0);
        CHECK(dopo.sortite == c.stato.sortite + 1);
    }
    CHECK(volati == 12);
}

TEST_CASE("campagna 1.16.1: la copia: una per guerra che non si legge, col nome della versione, e mai una di troppo") {
    struct Caso {
        std::string nome, testo, copia, avviso;
    };
    const std::string buono = salvata("1.16.0"), corpo = dopo_la_prima(buono);
    const std::vector<Caso> casi = {
        {"vuoto", "", "teatro_illeggibile.txt", "LA GUERRA DI PRIMA NON SI PUÒ LEGGERE: È IN "},
        {"senza_prima_riga", corpo, "teatro_illeggibile.txt", "LA GUERRA DI PRIMA NON SI PUÒ LEGGERE: È IN "},
        {"nome_cattivo", "../../etc/x\n" + corpo, "teatro_illeggibile.txt", "LA GUERRA DI PRIMA NON SI PUÒ LEGGERE: È IN "},
        {"troncato", buono.substr(0, buono.size() / 2 + 3), "teatro_1.16.0.txt", "LA GUERRA DI PRIMA (1.16.0) NON SI PUÒ LEGGERE: È IN "},
        {"futura", "1.99.0\nQ|formato nuovo\n", "teatro_1.99.0.txt", "LA GUERRA DI PRIMA (1.99.0) NON SI PUÒ LEGGERE: È IN "},
        {"vecchia", "0.83.1\n" + corpo, "teatro_0.83.1.txt", "LA GUERRA DI PRIMA (0.83.1) NON SI PUÒ LEGGERE: È IN "},
    };
    for (const Caso& k : casi) {
        CAPTURE(k.nome);
        const Cartella c("copia_" + k.nome);
        scrivi(c.c + "/teatro.txt", k.testo);
        for (int avvio = 0; avvio < 3; ++avvio) {   // aprire e chiudere il gioco non riempie la cartella
            auto m = gioco(c.c);
            CHECK(m->stato_teatro().vuoto());
            CHECK(m->avviso_campagna() == k.avviso + fs::path(c.c).filename().string() + "/" + k.copia);
            CHECK(c.file() == std::set<std::string>{"teatro.txt", k.copia});
            CHECK(leggi(c.c + "/" + k.copia) == k.testo);
            CHECK(leggi(c.c + "/teatro.txt") == k.testo);
        }
    }
    // la guerra nuova si salva, e la copia resta; un'altra guerra persa della stessa versione non le va sopra
    const Cartella c("copia_due");
    const std::string uno = casi[3].testo, due = uno.substr(0, uno.size() - 40);
    scrivi(c.c + "/teatro.txt", uno);
    auto m = gioco(c.c);
    sortita(*m);
    CHECK(leggi_campagna(leggi(c.c + "/teatro.txt"), IO, catalogo()).stato.sortite == 1);
    CHECK(leggi(c.c + "/teatro_1.16.0.txt") == uno);
    scrivi(c.c + "/teatro.txt", due);
    auto n = gioco(c.c);
    CHECK(leggi(c.c + "/teatro_1.16.0.txt") == uno);
    CHECK(leggi(c.c + "/teatro_1.16.0_2.txt") == due);
    CHECK(n->avviso_campagna().ends_with("/teatro_1.16.0_2.txt"));
    // rimessa al suo posto col nome di prima, una guerra intera riparte
    scrivi(c.c + "/teatro.txt", buono);
    CHECK(gioco(c.c)->avviso_campagna() == "LA GUERRA CONTINUA DALLA VERSIONE 1.16.0");
}

#ifdef __linux__
TEST_CASE("campagna 1.16.1: cartella in sola lettura, file che non si apre, una cartella al posto del file: si gioca, e non si scrive sopra a niente") {
    if (geteuid() == 0) {
        MESSAGE("da amministratore i permessi non contano: prova saltata");
        return;
    }
    const std::string rovinato = salvata("1.16.0").substr(0, 1500), avviso = "LA GUERRA DI PRIMA (1.16.0) NON SI PUÒ LEGGERE: RESTA IN teatro.txt";
    {
        const Cartella c("sola_lettura");
        scrivi(c.c + "/teatro.txt", rovinato);
        fs::permissions(c.c, fs::perms::owner_read | fs::perms::owner_exec);
        auto m = gioco(c.c);
        CHECK(m->avviso_campagna() == avviso);
        sortita(*m);
        CHECK(m->stato_teatro().sortite == 1);   // la partita va avanti, in memoria
        CHECK(c.file() == std::set<std::string>{"teatro.txt"});
        CHECK(leggi(c.c + "/teatro.txt") == rovinato);
        // tornata scrivibile, la copia si fa prima di salvare
        fs::permissions(c.c, fs::perms::owner_all);
        alla_scheda(*m);
        sortita(*m);
        CHECK(leggi(c.c + "/teatro_1.16.0.txt") == rovinato);
        CHECK(leggi_campagna(leggi(c.c + "/teatro.txt"), IO, catalogo()).stato.sortite == 2);
    }
    {
        const Cartella c("intera_sola_lettura");   // una guerra buona si continua anche da lì
        scrivi(c.c + "/teatro.txt", salvata("1.16.0"));
        fs::permissions(c.c, fs::perms::owner_read | fs::perms::owner_exec);
        auto m = gioco(c.c);
        CHECK(m->avviso_campagna() == "LA GUERRA CONTINUA DALLA VERSIONE 1.16.0");
        sortita(*m);
        CHECK(leggi(c.c + "/teatro.txt") == salvata("1.16.0"));
    }
    {
        const Cartella c("non_si_apre");
        scrivi(c.c + "/teatro.txt", salvata("1.16.0"));
        fs::permissions(c.c + "/teatro.txt", fs::perms::none);
        auto m = gioco(c.c);
        CHECK(m->avviso_campagna() == "LA GUERRA DI PRIMA NON SI PUÒ LEGGERE: RESTA IN teatro.txt");
        sortita(*m);
        fs::permissions(c.c + "/teatro.txt", fs::perms::owner_all);
        CHECK(leggi(c.c + "/teatro.txt") == salvata("1.16.0"));
    }
    {
        const Cartella c("e_una_cartella");
        fs::create_directories(c.c + "/teatro.txt");
        auto m = gioco(c.c);
        CHECK(m->avviso_campagna() == "LA GUERRA DI PRIMA NON SI PUÒ LEGGERE: RESTA IN teatro.txt");
        sortita(*m);
        CHECK(fs::is_directory(c.c + "/teatro.txt"));
    }
}
#endif

TEST_CASE("campagna 1.16.1: R due volte ricomincia davvero, e il libretto non cambia di un byte") {
    const Cartella c("da_capo");
    fs::create_directories(c.c + "/libretti");
    const std::string libretto = "PRIZRAK LIBRETTO 1\nS|chiave=0.1.1.porta_aperta|versione=1.9.0|missione=porta_aperta|esito=1|voto=5|durata_s=600\n";
    scrivi(c.c + "/libretti/001.txt", libretto);
    scrivi(c.c + "/teatro.txt", salvata("1.9.0"));
    REQUIRE_FALSE(salvata("1.9.0").empty());
    auto m = gioco(c.c);
    CHECK(m->stato_teatro().sortite == 3);
    ComandiBanco r;
    r.volo.riparti = true;
    m->passo(r, DT);
    m->passo({}, DT);
    CHECK(m->stato_teatro().sortite == 3);   // una volta non basta
    CHECK(leggi(c.c + "/teatro.txt") == salvata("1.9.0"));
    m->passo(r, DT);
    m->passo({}, DT);
    CHECK(m->stato_teatro().vuoto());
    CHECK(m->avviso_campagna().empty());
    const Campagna d = leggi_campagna(leggi(c.c + "/teatro.txt"), IO, catalogo());
    CHECK(d.esito == E::stessa);
    CHECK(d.stato.vuoto());
    auto n = gioco(c.c);
    CHECK(n->stato_teatro().vuoto());
    CHECK(n->avviso_campagna().empty());
    CHECK(leggi(c.c + "/libretti/001.txt") == libretto);
}

TEST_CASE("campagna 1.16.1: la riga sulla scheda sta nel suo posto e non copre niente, in ogni caso e a ogni situazione") {
    const std::string buono = salvata("1.16.0");
    std::string storto = buono;   // una struttura che non torna col suo nome
    const std::size_t p = storto.find("\nP|1|") + 5;
    storto.replace(p, storto.find('|', p) - p, "0");
    // la cartella del gioco si chiama «replay»: qui anche, dentro una provvisoria
    for (const auto& [nome, testo, inizio] : std::vector<std::array<std::string, 3>>{{"continua", buono, "LA GUERRA CONTINUA DALLA VERSIONE 1.16.0"},
                                                                                      {"in_parte", storto, "LA GUERRA CONTINUA DALLA 1.16.0. UNA COSA NON SI RITROVA: IL FILE DI PRIMA È IN replay/teatro_1.16.0.txt"},
                                                                                      {"da_parte", buono.substr(0, 2000), "LA GUERRA DI PRIMA (1.16.0) NON SI PUÒ LEGGERE: È IN replay/teatro_1.16.0.txt"},
                                                                                      {"illeggibile", "?", "LA GUERRA DI PRIMA NON SI PUÒ LEGGERE: È IN replay/teatro_illeggibile.txt"}}) {
        CAPTURE(nome);
        const Cartella c("scheda_" + nome);
        fs::create_directories(c.c + "/replay");
        scrivi(c.c + "/replay/teatro.txt", testo);
        auto m = gioco(c.c + "/replay");
        for (int g = 0; g < N_GRADINI; ++g) {
            m->imposta_situazione(static_cast<Gradino>(g)), m->cambia_situazione(0);
            for (int pagina = 0; pagina < 2; ++pagina) {
                std::vector<std::string> difetti, testi;
                const int male = scritte_fuori_posto(*m, nome, difetti, &testi);
                for (const std::string& d : difetti) MESSAGE(d);
                CHECK(male == 0);
                CHECK(std::find(testi.begin(), testi.end(), inizio) != testi.end());   // tutta, senza puntini
                m->volta_pagina_ordini(pagina == 0 ? 1 : -1);
            }
        }
        // aperto un ordine, non c'è più
        sortita(*m, 1.0);
        alla_scheda(*m);
        std::vector<std::string> difetti, testi;
        scritte_fuori_posto(*m, nome, difetti, &testi);
        CHECK(std::none_of(testi.begin(), testi.end(), [](const std::string& t) { return t.rfind("LA GUERRA ", 0) == 0; }));
    }
    // la più lunga che può capitare
    Campagna lunga;
    lunga.esito = E::in_parte, lunga.versione = "1.16.10", lunga.lasciate = 888;
    CHECK(avviso_campagna(lunga, "replay/teatro_1.16.10_10.txt").size() < 125u);
}
