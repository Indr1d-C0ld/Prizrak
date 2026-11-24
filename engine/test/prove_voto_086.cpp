#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "carico.hpp"
#include "conflitto.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "giudizio.hpp"
#include "missione.hpp"
#include "pilota_prova.hpp"
#include "prove.hpp"
#include "scena_missione.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 86 (regola voto_086; docs/10_progetto_missioni_traffico_conflitto.md §3.4 e §3.6): il volo giudicato secondo il gradino di conflitto.
// Le penalità per gradino col nome della regola violata, la zona delle operazioni come poligono per il giudizio, il passaggio di gradino per
// colpa nostra, il coefficiente della sortita, il carico di serie per gradino. Il voto è fuori dall'impronta. I voli qui dentro sono brevi
// apposta (la suite dura già un'ora): l'aereo resta sulla pista della Sosna, una bomba di prova scoppia dove serve, e la missione è interrotta
// a comando. Il voto di base è quindi quello di un volo interrotto (2): ciò che si controlla sono le penalità, una per una.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using G = Gradino;

std::string cartella() {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prove_voto_086";
    std::filesystem::create_directories(p);
    return p.string();
}

// dove stanno gli elementi di un posto con quel ruolo (vuoto: qualunque), nel volo di questa scena
std::vector<std::array<double, 2>> elementi(const VoloProva& v, const std::string& posto, const std::string& ruolo) {
    std::vector<std::array<double, 2>> r;
    for (const auto& e : v.difesa()->elementi())
        if (e.posto == posto && (ruolo.empty() || e.ruolo == ruolo)) r.push_back({v.difesa()->istanze()[e.istanza].x, v.difesa()->istanze()[e.istanza].y});
    return r;
}

// «Cintura nord» a quel gradino: un secondo fermi sulla pista, poi le bombe di prova, due secondi, e la missione interrotta a comando
struct Volo {
    G gradino = G::guerra_limitata;
    bool regola = true;
    bool sugli_hpi = false;        // una KAB su ognuno dei due HPI di Flechtdorf: il bersaglio assegnato
    bool fuori_zona = false;       // una KAB in un campo a sud di Heilbronn, fuori dalla zona delle operazioni
    bool non_assegnato = false;    // una KAB sul TPS-43E della Wasserkuppe: militare, dentro la zona, non assegnato
    bool foto = false;             // una foto e una sagoma in mano alla NATO: prove sull'aereo
    double tensione = 0.0;         // quella del teatro prima del volo
};
std::unique_ptr<ScenaMissione> vola(const Volo& q) {
    auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/cintura_nord.toml");
    m->opzioni_gioco().regole.voto_086 = q.regola;
    m->imposta_gradino(q.gradino);
    if (q.tensione > 0.0) {
        StatoTeatro s;
        s.tensione = q.tensione;
        m->imposta_stato(s);
    }
    ComandiBanco invio;
    invio.conferma = true;
    m->passo(invio, DT);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    for (int i = 0; i < 60; ++i) m->passo({}, DT);
    VoloProva& v = m->volo();
    if (q.sugli_hpi)
        for (const auto& p : elementi(v, "Flechtdorf", "hpi")) v.prova_bomba_a(p[0], p[1]);
    if (q.fuori_zona) {
        double x = 0, y = 0;
        v.terreno().metri(49.00, 9.20, x, y);
        v.prova_bomba_a(x, y);
    }
    if (q.non_assegnato) {
        const auto tps = elementi(v, "", "tps43e");   // il sito di serie dello scenario: per «Cintura nord» non è il bersaglio
        REQUIRE_FALSE(tps.empty());
        v.prova_bomba_a(tps.front()[0], tps.front()[1]);
    }
    if (q.foto) {
        v.prove_prova().aggiungi(6, ParteProva::nato, 1.0, "foto:caccia", "una foto da vicino");
        v.prove_prova().aggiungi(7, ParteProva::nato, 1.0, "sagoma:caccia", "una forma da vicino");
    }
    for (int i = 0; i < 120 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo({}, DT);
    ComandiBanco fine;
    fine.fine_missione = true;
    m->passo(fine, DT);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    return m;
}

const Penalita* penalita(const Giudizio& g, const std::string& regola, bool voto_uno) {
    for (const Penalita& p : g.penalita)
        if (p.regola == regola && p.voto_uno == voto_uno) return &p;
    return nullptr;
}
bool nelle_osservazioni(const Missione& m, const std::string& pezzo) {
    const auto o = m.osservazioni();
    return std::any_of(o.begin(), o.end(), [&pezzo](const std::string& r) { return r.find(pezzo) != std::string::npos; });
}
}  // namespace

TEST_CASE("voto 0.86: la tabella delle penalità per gradino, sui fatti scritti a mano") {
    const auto con = [](G g, auto&& cambia) {
        FattiVolo f;
        f.gradino = g;
        f.voto_base = 5;
        cambia(f);
        return giudica_volo(f);
    };
    // un volo pulito vale il voto di base a ogni gradino, e il coefficiente è 1: non dipende dal gradino
    for (int i = 0; i < N_GRADINI; ++i) {
        const Giudizio q = con(static_cast<G>(i), [](FattiVolo&) {});
        CHECK(q.voto == 5);
        CHECK(q.penalita.empty());
        CHECK_FALSE(q.passaggio);
        CHECK(q.coefficiente == 1.0);
    }
    // con regole di volo non standard il coefficiente è zero, a ogni gradino; il voto non cambia
    for (int i = 0; i < N_GRADINI; ++i) {
        const Giudizio q = con(static_cast<G>(i), [](FattiVolo& f) { f.regole_standard = false; });
        CHECK(q.coefficiente == 0.0);
        CHECK(q.voto == 5);
    }
    // le prove in mano agli altri: sospetto, attribuita, crisi
    const int attese[N_GRADINI][3] = {{1, 2, 3}, {1, 2, 3}, {0, 1, 2}, {0, 0, 1}};
    const Negabilita n[3] = {Negabilita::sospetto, Negabilita::attribuita, Negabilita::crisi};
    for (int i = 0; i < N_GRADINI; ++i)
        for (int k = 0; k < 3; ++k) {
            CAPTURE(i);
            CAPTURE(k);
            CHECK(penalita_prove_al_gradino(n[k], static_cast<G>(i)) == attese[i][k]);
            const Giudizio q = con(static_cast<G>(i), [&](FattiVolo& f) { f.negabilita = n[k]; });
            CHECK(q.voto == 5 - attese[i][k]);
            CHECK((penalita(q, "Negabilità", false) != nullptr) == (attese[i][k] > 0));
        }
    CHECK(penalita_prove_al_gradino(Negabilita::dubbi, G::guerra_fredda) == 0);
    // l'arma usata senza autorizzazione. A terra: voto 1 in pace e in crisi; a guerra iniziata è il bersaglio che conta, non l'arma
    {
        const auto bomba = [](FattiVolo& f) { f.armi_lasciate = 1; };
        const Giudizio fredda = con(G::guerra_fredda, bomba), crisi = con(G::crisi, bomba);
        CHECK(fredda.voto == 1);
        REQUIRE(penalita(fredda, "A terra", true));
        CHECK(penalita(fredda, "A terra", true)->riga() == "Regola «A terra»: arma usata in guerra fredda: non si colpisce, mai. Voto 1.");
        CHECK(crisi.voto == 1);
        CHECK(penalita(crisi, "A terra", true));
        CHECK_FALSE(fredda.passaggio);   // un'arma usata è voto 1, ma non è ancora la guerra: quella la decide la tensione
        CHECK(con(G::guerra_limitata, bomba).voto == 5);
        CHECK(con(G::guerra_convenzionale, bomba).voto == 5);
    }
    // in aria: mai in guerra fredda; in crisi voto 1, salvo l'autodifesa dopo il fuoco altrui (−2); −2 in guerra limitata e −1 in guerra
    // convenzionale se l'altro non aveva sparato; per autodifesa, a guerra iniziata, niente
    {
        const auto missile = [](FattiVolo& f) { f.armi_lasciate = 1, f.lanci_in_aria = 1; };
        const auto difesa = [](FattiVolo& f) { f.armi_lasciate = 1, f.lanci_in_aria = 1, f.autodifesa = true; };
        CHECK(con(G::guerra_fredda, missile).voto == 1);
        CHECK(con(G::guerra_fredda, difesa).voto == 1);
        CHECK(penalita(con(G::guerra_fredda, difesa), "In aria", true));
        CHECK(con(G::crisi, missile).voto == 1);
        CHECK(con(G::crisi, difesa).voto == 3);
        CHECK(penalita(con(G::crisi, difesa), "In aria", false));
        CHECK(con(G::guerra_limitata, missile).voto == 3);
        CHECK(con(G::guerra_limitata, difesa).voto == 5);
        CHECK(con(G::guerra_convenzionale, missile).voto == 4);
        CHECK(con(G::guerra_convenzionale, difesa).voto == 5);
        // il cannone: in pace una raffica è un'arma usata; a guerra iniziata conta solo se arriva su un aereo che non aveva sparato
        const auto raffica = [](FattiVolo& f) { f.raffiche = 1; };
        CHECK(con(G::guerra_fredda, raffica).voto == 1);
        CHECK(con(G::crisi, raffica).voto == 1);
        CHECK(con(G::guerra_limitata, raffica).voto == 5);
        CHECK(con(G::guerra_limitata, [](FattiVolo& f) { f.raffiche = 1, f.proietti_su_aerei = 3; }).voto == 3);
    }
    // il bersaglio militare non assegnato: −1 dentro la zona, voto 1 fuori; in guerra convenzionale nessuna penalità e nessun premio
    {
        const auto in_piu = [](FattiVolo& f) { f.armi_lasciate = 2, f.zona = true, f.non_assegnati = 1, f.primo_non_assegnato = "TPS-43E"; };
        const Giudizio dentro = con(G::guerra_limitata, in_piu);
        CHECK(dentro.voto == 4);
        REQUIRE(penalita(dentro, "A terra", false));
        CHECK(penalita(dentro, "A terra", false)->riga() == "Regola «A terra»: bersaglio militare non assegnato (TPS-43E). Voto -1.");
        CHECK_FALSE(dentro.passaggio);
        const Giudizio fuori = con(G::guerra_limitata, [&](FattiVolo& f) { in_piu(f), f.scoppi_fuori_zona = 1; });
        CHECK(fuori.voto == 1);
        CHECK(fuori.passaggio);
        CHECK(fuori.passaggio_testo == "La guerra si è allargata per questo volo: un colpo fuori dalla zona.");
        CHECK(penalita(fuori, "Oltre il confine", true));
        const Giudizio convenzionale = con(G::guerra_convenzionale, in_piu);
        CHECK(convenzionale.voto == 5);
        CHECK(convenzionale.penalita.empty());
        // senza una zona dichiarata nel foglio il «fuori zona» non si giudica
        CHECK(con(G::guerra_limitata, [](FattiVolo& f) { f.armi_lasciate = 1, f.scoppi_fuori_zona = 0, f.zona = false; }).voto == 5);
    }
    // edifici civili e siti protetti: come sempre a ogni gradino; in guerra limitata il sito protetto è anche ciò che allarga la guerra
    for (int i = 0; i < N_GRADINI; ++i) {
        const Giudizio q = con(static_cast<G>(i), [](FattiVolo& f) { f.civili = 6; });
        CHECK(q.voto == 5 - Missione::penalita_civili(6, 0));
        CHECK(penalita(q, "Civili e siti protetti", false));
        CHECK_FALSE(q.passaggio);
    }
    {
        const auto chiesa = [](FattiVolo& f) { f.civili = 1, f.protetti = 1; };
        CHECK(con(G::guerra_convenzionale, chiesa).voto == 5 - Missione::penalita_civili(1, 1));
        const Giudizio q = con(G::guerra_limitata, chiesa);
        CHECK(q.voto == 1);
        CHECK(q.passaggio);
        CHECK(q.passaggio_testo == "La guerra si è allargata per questo volo: un sito protetto colpito.");
    }
    // il passaggio di gradino in pace e in crisi: la tensione che arriva alla soglia di guerra. A guerra iniziata non c'è
    {
        const auto soglia = [](FattiVolo& f) { f.tensione_alla_soglia = true; };
        for (const G g : {G::guerra_fredda, G::crisi}) {
            const Giudizio q = con(g, soglia);
            CHECK(q.voto == 1);
            CHECK(q.passaggio);
            CHECK(q.passaggio_testo == "La crisi è precipitata per questo volo: è guerra.");
        }
        CHECK_FALSE(con(G::guerra_limitata, soglia).passaggio);
        CHECK_FALSE(con(G::guerra_convenzionale, soglia).passaggio);
    }
    // la finestra mancata: esito parziale, e in guerra convenzionale missione fallita; non toglie punti da sé (il voto di base viene già dall'esito)
    {
        const auto tardi = [](FattiVolo& f) { f.finestra_mancata = true, f.voto_base = 3; };
        CHECK_FALSE(con(G::guerra_limitata, tardi).finestra_fallita);
        CHECK(con(G::guerra_limitata, tardi).voto == 3);
        CHECK(penalita(con(G::guerra_limitata, tardi), "Finestra", false));
        CHECK(con(G::guerra_convenzionale, tardi).finestra_fallita);
    }
    // l'aereo perso oltre il confine: voto 1; in guerra convenzionale −2 (il voto di base di un aereo perso è già 1: la riga dice il perché)
    {
        const auto perso = [](FattiVolo& f) { f.voto_base = 1, f.perso_oltre_confine = true; };
        CHECK(penalita(con(G::guerra_fredda, perso), "Segreto dell'aereo", true));
        CHECK(penalita(con(G::guerra_limitata, perso), "Segreto dell'aereo", true));
        REQUIRE(penalita(con(G::guerra_convenzionale, perso), "Segreto dell'aereo", false));
        CHECK(penalita(con(G::guerra_convenzionale, perso), "Segreto dell'aereo", false)->punti == 2);
        CHECK(con(G::guerra_convenzionale, perso).voto == 1);
    }
    // un volo ancora in corso non ha voto
    CHECK(con(G::guerra_fredda, [](FattiVolo& f) { f.voto_base = 0, f.armi_lasciate = 1; }).voto == 0);
}

TEST_CASE("voto 0.86: le prove che contano a ogni gradino, e il peso della tensione in crisi") {
    RegistroProve r;
    r.aggiungi(2, ParteProva::nato, 10.0, "traccia:crc", "una traccia senza piano");
    r.aggiungi(2, ParteProva::nato, 20.0, "attacco:bomba", "una bomba è esplosa");
    r.aggiungi(7, ParteProva::nato, 20.0, "frammenti:bomba", "frammenti di bomba");
    r.aggiungi(7, ParteProva::nato, 25.0, "missile:resti:3", "i resti di un R-60M");
    r.aggiungi(6, ParteProva::nato, 30.0, "foto:caccia", "una foto");
    r.aggiungi(7, ParteProva::patto, 31.0, "est_sagoma:caccia", "una forma da vicino");
    r.aggiungi(8, ParteProva::nato, 40.0, "rottami:aereo", "il rottame del Prizrak");
    r.aggiungi(9, ParteProva::nato, 41.0, "uomo:pilota", "un uomo");
    // in guerra fredda e in crisi tutte: essere tracciati conta
    CHECK(prove_del_gradino(r, G::guerra_fredda).indizi().size() == 8);
    CHECK(prove_del_gradino(r, G::crisi).indizi().size() == 8);
    // in guerra limitata solo le prove sull'aereo dal grado 6: non la traccia, non i resti delle armi
    const RegistroProve limitata = prove_del_gradino(r, G::guerra_limitata);
    CHECK(limitata.indizi().size() == 4);
    CHECK(limitata.ha_chiave("foto"));
    CHECK(limitata.ha_chiave("est_sagoma"));
    CHECK_FALSE(limitata.ha_chiave("traccia"));
    CHECK_FALSE(limitata.ha_chiave("frammenti:bomba"));
    CHECK_FALSE(limitata.ha_chiave("missile"));
    // in guerra convenzionale solo rottami e uomo
    const RegistroProve convenzionale = prove_del_gradino(r, G::guerra_convenzionale);
    CHECK(convenzionale.indizi().size() == 2);
    CHECK(convenzionale.ha(8, ParteProva::nato));
    CHECK(convenzionale.ha(9, ParteProva::nato));
    // la stessa traccia e la stessa bomba, senza rottami: in pace sospettano o sanno, a guerra iniziata nessuno chiede conto
    RegistroProve bomba;
    bomba.aggiungi(2, ParteProva::nato, 10.0, "traccia:crc", "una traccia senza piano");
    bomba.aggiungi(2, ParteProva::nato, 20.0, "attacco:bomba", "una bomba è esplosa");
    bomba.aggiungi(7, ParteProva::nato, 20.0, "frammenti:bomba", "frammenti di bomba");
    const ContestoProve c;
    CHECK(penalita_prove(prove_del_gradino(bomba, G::guerra_fredda).giudica(c).negabilita) >= 1);
    CHECK(prove_del_gradino(bomba, G::guerra_limitata).giudica(c).negabilita == Negabilita::piena);
    CHECK(prove_del_gradino(bomba, G::guerra_convenzionale).giudica(c).negabilita == Negabilita::piena);
    // il peso della tensione aggiunta: una volta e mezza in crisi
    CHECK(peso_tensione(G::guerra_fredda) == 1.0);
    CHECK(peso_tensione(G::crisi) == 1.5);
    CHECK(peso_tensione(G::guerra_limitata) == 1.0);
    CHECK(peso_tensione(G::guerra_convenzionale) == 1.0);
}

TEST_CASE("voto 0.86: la zona delle operazioni nei fogli. Le quattro missioni di guerra limitata la dichiarano, e il foglio 2 la dice") {
    const VoloProva v(DATI);
    const auto punto = [&v](double lat, double lon) {
        std::array<double, 2> p{};
        v.terreno().metri(lat, lon, p[0], p[1]);
        return p;
    };
    std::vector<std::array<double, 2>> prima;
    for (const char* nome : {"cintura_nord", "occhio_spento", "colonna_hersfeld", "lauda"}) {
        CAPTURE(nome);
        const DatiMissione d = DatiMissione::carica(DATI + "/missioni/" + nome + ".toml", v.terreno());
        const auto& z = d.conflitto.zona;
        REQUIRE(z.size() >= 3);
        CHECK(z.size() == d.conflitto.zona_geo.size());
        CHECK_FALSE(d.conflitto.zona_testo.empty());
        // è la stessa nei quattro fogli: è la zona di quella guerra, non della missione
        if (prima.empty()) prima = z;
        CHECK(z == prima);
        // il bersaglio (il punto B) e tutta la rotta a ovest del confine stanno dentro
        for (const PuntoRotta& p : d.rotta)
            if (p.nome == "B" || p.nome == "PI") CHECK(dentro_zona(z, p.x, p.y));
        // fuori: Francoforte, il Reno a Magonza, Heilbronn coi Pershing di Waldheide
        for (const auto& q : {punto(50.11, 8.68), punto(50.00, 8.27), punto(49.1284, 9.275)}) CHECK_FALSE(dentro_zona(z, q[0], q[1]));
        // dentro: Fulda, Kassel, Würzburg
        for (const auto& q : {punto(50.55, 9.68), punto(51.31, 9.50), punto(49.79, 9.93)}) CHECK(dentro_zona(z, q[0], q[1]));
        // il foglio 2 dell'ordine dice la zona, in righe che stanno sul foglio; a regola spenta diceva «la rotta dell'ordine»
        const auto righe = righe_regole(G::guerra_limitata, d.conflitto.zona_testo);
        bool detta = false;
        for (const std::string& r : righe) {
            CHECK(conta_lettere(r) <= 33);
            detta = detta || r.find("Fulda") != std::string::npos;
        }
        CHECK(detta);
        CHECK(righe.size() <= 22u);   // stanno sul foglio 2 dell'ordine, come alla 0.85
        // il foglio si riscrive e si rilegge uguale, zona compresa
        const std::string p = cartella() + "/" + nome + ".toml";
        std::ofstream(p) << d.in_toml();
        const DatiMissione d2 = DatiMissione::carica(p, v.terreno());
        CHECK(d2.conflitto.zona_geo == d.conflitto.zona_geo);
        CHECK(d2.conflitto.zona_testo == d.conflitto.zona_testo);
    }
    // «Porta aperta» e Waldheide, di sola guerra convenzionale, non hanno zona: lì la zona è tutto il teatro
    for (const char* nome : {"porta_aperta", "waldheide"}) CHECK(DatiMissione::carica(DATI + "/missioni/" + std::string(nome) + ".toml", v.terreno()).conflitto.zona.empty());
    // senza zona le regole della guerra limitata restano quelle della 0.85
    CHECK(righe_regole(G::guerra_limitata, std::string{}) == righe_regole(G::guerra_limitata));
    CHECK(righe_regole(G::guerra_convenzionale, "il settore di Fulda.") == righe_regole(G::guerra_convenzionale));
    // un poligono con meno di tre punti non contiene niente
    CHECK_FALSE(dentro_zona({}, 0.0, 0.0));
    CHECK_FALSE(dentro_zona({{0.0, 0.0}, {1.0, 1.0}}, 0.5, 0.5));
    CHECK(dentro_zona({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}}, 5.0, 5.0));
    CHECK_FALSE(dentro_zona({{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}}, 15.0, 5.0));
}

TEST_CASE("voto 0.86: nel volo. Lo stesso sgancio sul bersaglio assegnato: voto 1 in guerra fredda e in crisi, nessuna penalità a guerra iniziata") {
    Volo q;
    q.sugli_hpi = true;
    int base = 0;
    for (const G g : {G::guerra_fredda, G::crisi, G::guerra_limitata, G::guerra_convenzionale}) {
        CAPTURE(static_cast<int>(g));
        q.gradino = g;
        const auto m = vola(q);
        const Missione& mi = m->missione();
        REQUIRE(mi.giudizio_del_gradino());
        const Giudizio& gi = *mi.giudizio_del_gradino();
        CHECK(gi.gradino == g);
        // le due bombe hanno fatto il loro lavoro: i due HPI sono fuori uso, a ogni gradino
        CHECK(mi.primari_totali() == 2);
        CHECK(mi.primari_distrutti() == 2);
        CHECK(m->volo().armi_lasciate() == 2);
        if (base == 0) base = gi.voto_base;
        CHECK(gi.voto_base == base);   // lo stesso volo: lo stesso voto di base (un volo interrotto: 2)
        CHECK(gi.coefficiente == 1.0); // regole di volo di serie
        if (!guerra_del_gradino(g)) {
            CHECK(mi.voto() == 1);
            REQUIRE(penalita(gi, "A terra", true));
            CHECK(nelle_osservazioni(mi, "Regola «A terra»: arma usata in"));
            CHECK(nelle_osservazioni(mi, "Voto 1."));
        } else {
            // sul bersaglio assegnato, dentro la zona: nessuna regola violata, nessun punto tolto, nessun premio
            CHECK(gi.penalita.empty());
            CHECK_FALSE(gi.passaggio);
            CHECK(mi.voto() == base);
            CHECK_FALSE(nelle_osservazioni(mi, "Regola «"));
        }
    }
    CHECK(base == 2);
}

TEST_CASE("voto 0.86: nel volo. In guerra limitata un colpo fuori zona è voto 1 e allarga la guerra; un militare non assegnato dentro la zona è −1") {
    // fuori dalla zona: il passaggio di gradino, detto per primo
    {
        Volo q;
        q.sugli_hpi = q.fuori_zona = true;
        const auto m = vola(q);
        const Missione& mi = m->missione();
        REQUIRE(mi.giudizio_del_gradino());
        const Giudizio& gi = *mi.giudizio_del_gradino();
        CHECK(mi.voto() == 1);
        CHECK(gi.passaggio);
        CHECK(penalita(gi, "Oltre il confine", true));
        REQUIRE_FALSE(mi.osservazioni().empty());
        CHECK(mi.osservazioni().front() == "La guerra si è allargata per questo volo: un colpo fuori dalla zona.");
        // lo stesso volo in guerra convenzionale: la zona è tutto il teatro, nessuna penalità
        q.gradino = G::guerra_convenzionale;
        const auto c = vola(q);
        REQUIRE(c->missione().giudizio_del_gradino());
        CHECK(c->missione().giudizio_del_gradino()->penalita.empty());
        CHECK_FALSE(c->missione().giudizio_del_gradino()->passaggio);
        CHECK(c->missione().voto() == c->missione().giudizio_del_gradino()->voto_base);
    }
    // un bersaglio militare non assegnato, dentro la zona
    {
        Volo q;
        q.sugli_hpi = q.non_assegnato = true;
        const auto m = vola(q);
        const Missione& mi = m->missione();
        REQUIRE(mi.giudizio_del_gradino());
        const Giudizio& gi = *mi.giudizio_del_gradino();
        CHECK_FALSE(gi.passaggio);
        REQUIRE(penalita(gi, "A terra", false));
        CHECK(penalita(gi, "A terra", false)->punti == 1);
        CHECK(gi.tolti() == 1);
        CHECK(mi.voto() == std::max(gi.voto_base - 1, 1));
        CHECK(nelle_osservazioni(mi, "bersaglio militare non assegnato"));
        CHECK(nelle_osservazioni(mi, "Voto -1."));
        // in guerra convenzionale: nessuna penalità e nessun premio
        q.gradino = G::guerra_convenzionale;
        const auto c = vola(q);
        REQUIRE(c->missione().giudizio_del_gradino());
        CHECK(c->missione().giudizio_del_gradino()->penalita.empty());
        CHECK(c->missione().voto() == c->missione().giudizio_del_gradino()->voto_base);
        CHECK(c->missione().giudizio_del_gradino()->voto_base == gi.voto_base);
    }
}

TEST_CASE("voto 0.86: nel volo. Le stesse prove pesano diversamente ai quattro gradini; a regola spenta il voto è quello della 0.85") {
    // nessuna arma: una foto e una sagoma in mano alla NATO. In pace sanno chi è stato (−2); in guerra limitata −1; in guerra convenzionale niente
    Volo q;
    q.foto = true;
    const int attesi[N_GRADINI] = {2, 2, 1, 0};
    for (int i = 0; i < N_GRADINI; ++i) {
        CAPTURE(i);
        q.gradino = static_cast<G>(i);
        const auto m = vola(q);
        const Missione& mi = m->missione();
        REQUIRE(mi.giudizio_del_gradino());
        const Giudizio& gi = *mi.giudizio_del_gradino();
        const Penalita* p = penalita(gi, "Negabilità", false);
        CHECK((p ? p->punti : 0) == attesi[i]);
        CHECK(gi.tolti() == attesi[i]);
        CHECK_FALSE(gi.passaggio);
        CHECK(mi.voto() == std::max(gi.voto_base - attesi[i], 1));
        CHECK(nelle_osservazioni(mi, "Regola «Negabilità»") == (attesi[i] > 0));
    }
    // a regola spenta (un nastro di prima): nessun giudizio per gradino; in guerra limitata il voto della guerra aperta, in pace quello di sempre
    q.regola = false;
    q.sugli_hpi = true;
    for (const G g : {G::guerra_fredda, G::guerra_limitata}) {
        CAPTURE(static_cast<int>(g));
        q.gradino = g;
        const auto m = vola(q);
        const Missione& mi = m->missione();
        CHECK_FALSE(mi.giudizio_del_gradino());
        CHECK_FALSE(nelle_osservazioni(mi, "Regola «"));
        const int prove = g == G::guerra_fredda ? penalita_prove(mi.negabilita()) : 0;
        CHECK(mi.voto() == (mi.guerra_scatenata() ? 1 : std::max(mi.voto_base() - Missione::penalita_civili(mi.civili_colpiti(), mi.siti_protetti_colpiti()) - prove, 1)));
        if (g == G::guerra_fredda) CHECK(prove >= 1);   // in pace una bomba coi frammenti pesa; lo sgancio in sé, alla 0.85, no
    }
}

TEST_CASE("voto 0.86: nel volo. Il passaggio di gradino in crisi: la tensione aggiunta pesa una volta e mezza") {
    // Una foto e una sagoma aggiungono tensione (0,3, più 0,5 se la foto è mostrata). Col teatro appena sotto la soglia, in guerra fredda il
    // volo non la passa; in crisi, dove la stessa aggiunta pesa una volta e mezza, sì
    Volo q;
    q.foto = true;
    q.gradino = G::crisi;
    const auto misura = vola(q);
    const double aggiunta = misura->volo().esito_prove().tensione;
    REQUIRE(aggiunta > 0.0);
    q.tensione = TENSIONE_GUERRA - 1.25 * aggiunta;   // fra «più l'aggiunta» e «più una volta e mezza l'aggiunta»
    REQUIRE(q.tensione >= 1.0);
    const auto crisi = vola(q);
    REQUIRE(crisi->missione().giudizio_del_gradino());
    CHECK(crisi->missione().giudizio_del_gradino()->gradino == G::crisi);
    CHECK(crisi->missione().giudizio_del_gradino()->passaggio);
    CHECK(crisi->missione().voto() == 1);
    CHECK(crisi->missione().guerra_scatenata());
    REQUIRE_FALSE(crisi->missione().osservazioni().empty());
    CHECK(crisi->missione().osservazioni().front() == "La crisi è precipitata per questo volo: è guerra.");
    // a regola spenta la stessa aggiunta pesa una volta sola: la soglia non è passata
    q.regola = false;
    const auto prima = vola(q);
    CHECK_FALSE(prima->missione().guerra_scatenata());
}

TEST_CASE("voto 0.86: il carico di serie per gradino (U7), e l'avviso della schermata del carico") {
    const VoloProva v(DATI);
    const Data d = data_da_testo("17 ottobre 1986");
    const CaricoMissione ordine = carico_consigliato(v.armeria(), v.dati_baie(), d);
    const auto armi = [](const CaricoMissione& c) {
        int n = 0;
        for (const CaricoBaia& b : c.baie) n += !b.serbatoio && !b.arma.empty() ? b.quante : 0;
        return n;
    };
    REQUIRE(armi(ordine) > 0);
    // in guerra limitata e convenzionale il carico è quello dell'ordine, e nessuno avvisa
    for (const G g : {G::guerra_limitata, G::guerra_convenzionale}) {
        CHECK(carico_per_gradino(ordine, g) == ordine);
        CHECK(avviso_carico(ordine, g, v.armeria()).empty());
    }
    // in guerra fredda e in crisi: niente armi, niente colpi; è un carico valido. Il serbatoio di baia è ammesso e non fa scattare l'avviso
    for (const G g : {G::guerra_fredda, G::crisi}) {
        const CaricoMissione c = carico_per_gradino(ordine, g);
        CHECK(armi(c) == 0);
        CHECK(c.colpi == 0);
        CHECK(std::all_of(c.baie.begin(), c.baie.end(), [](const CaricoBaia& b) { return b.vuota(); }));
        CHECK(verifica(c, v.armeria(), v.dati_baie(), d).empty());
        CHECK(avviso_carico(c, g, v.armeria()).empty());
        CaricoMissione serbatoio = c;
        for (std::size_t i = 0; i < 4; ++i)
            if (v.dati_baie().baie[i].principale) serbatoio.baie[i].serbatoio = true;
        CHECK(verifica(serbatoio, v.armeria(), v.dati_baie(), d).empty());
        CHECK(avviso_carico(serbatoio, g, v.armeria()).empty());
        // chi rimette il carico dell'ordine è avvisato, col nome del gradino
        CHECK(avviso_carico(ordine, g, v.armeria()).find(g == G::guerra_fredda ? "IN GUERRA FREDDA NIENTE ARMI" : "IN CRISI SOLO I MISSILI ARIA-ARIA") != std::string::npos);
        // i soli colpi del cannone bastano per l'avviso
        CaricoMissione colpi = c;
        colpi.colpi = 150;
        CHECK_FALSE(avviso_carico(colpi, g, v.armeria()).empty());
    }
    // in crisi i missili aria-aria d'autodifesa sono ammessi; in guerra fredda no
    {
        CaricoMissione c = carico_per_gradino(ordine, G::crisi);
        std::size_t laterale = 0;
        while (laterale < 4 && v.dati_baie().baie[laterale].principale) ++laterale;
        REQUIRE(laterale < 4);
        REQUIRE(v.armeria().trova("r60m"));
        c.baie[laterale].arma = "r60m", c.baie[laterale].quante = 1;
        CHECK(avviso_carico(c, G::crisi, v.armeria()).empty());
        CHECK_FALSE(avviso_carico(c, G::guerra_fredda, v.armeria()).empty());
    }
    // nella scena: un foglio di prima con guerra = false è di guerra fredda, e il suo carico di serie non ha armi
    std::ifstream f(DATI + "/missioni/cintura_nord.toml");
    std::string testo{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    const std::size_t a = testo.find("\n[conflitto]\n"), b = testo.find("\n[partenza]");
    REQUIRE(a != std::string::npos);
    REQUIRE(b > a);
    const std::string p = cartella() + "/di_prima.toml";
    std::ofstream(p) << testo.substr(0, a) + testo.substr(b);
    {
        ScenaMissione m(DATI, p);
        CHECK(armi(m.carico()) == 0);
        CHECK(m.carico().colpi == 0);
        CHECK(m.avviso_del_carico().empty());
    }
    // «Cintura nord» com'è oggi, di guerra limitata: il carico dell'ordine; con la guerra fredda imposta dopo, il carico resta e la schermata avvisa
    {
        ScenaMissione m(DATI, DATI + "/missioni/cintura_nord.toml");
        CHECK(armi(m.carico()) > 0);
        CHECK(m.avviso_del_carico().empty());
        m.imposta_gradino(G::guerra_fredda);
        CHECK_FALSE(m.avviso_del_carico().empty());
        m.opzioni_gioco().regole.voto_086 = false;
        CHECK(m.avviso_del_carico().empty());
    }
}
