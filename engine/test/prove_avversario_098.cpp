#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "doctest.h"
#include "orologio_cpu.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/tela.hpp"
#include "tavolo.hpp"
#include "missione.hpp"
#include "nato.hpp"
#include "nucleo/terreno.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "pilota_tratti.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 98 (regola avversario_098; docs/10_progetto_missioni_traffico_conflitto.md §3.5, §8.1 riga 98; visione §4.1 E6; dossier 05 §2): l'avversario
// in guerra. Le prove: i numeri del file; a regola spenta il calendario di prima; un giorno di guerra limitata e uno di guerra convenzionale generati
// (generi nuovi, dopo tutti gli altri voli, con la loro serie) e il loro costo; nel volo un pacchetto che entra, è ingaggiato dai reparti del Patto
// e rientra o no; le scorte in comune; il fuoco amico al rientro; la Sosna sotto attacco al nostro rientro; «Porta aperta» con l'impronta di sempre.
namespace {
const std::string DATI_G = PRIZRAK_DATI;
constexpr double DT_G = 1.0 / 60.0;

const Terreno& terreno_g() {
    static const Terreno t = Terreno::carica(DATI_G + "/terreno/fulda");
    return t;
}
CalendarioAereo giorno_g(const EventiCalendario& ev, int giorno = 290) {
    CalendarioAereo c = CalendarioAereo::carica(DATI_G + "/traffico_aereo/rete.toml", terreno_g());
    c.eventi(ev);
    c.genera(giorno, 1986, 1.0, 1.0, {}, 1.0);
    return c;
}
using ChiaveG = std::tuple<int, long long, std::string>;
ChiaveG chiave_g(const VoloCalendario& v) { return {v.coda, std::llround(v.t_partenza * 1000.0), v.nominativo}; }
bool stessi_punti_g(const VoloCalendario& a, const VoloCalendario& b) {
    if (a.punti.size() != b.punti.size()) return false;
    for (std::size_t i = 0; i < a.punti.size(); ++i)
        if (a.punti[i].t != b.punti[i].t || a.punti[i].x != b.punti[i].x || a.punti[i].y != b.punti[i].y || a.punti[i].z != b.punti[i].z) return false;
    return true;
}
}  // namespace

TEST_CASE("avversario 0.98: i numeri del file, con la loro natura") {
    const auto d = VoloProva::DatiGuerra098::carica(DATI_G + "/scenari/avversario_098.toml");
    CHECK(d.incursioni_sosna == std::vector<std::string>{"PACCHETTO_SOSNA"});
    CHECK(d.p_pista_chiusa == doctest::Approx(0.23));
    CHECK(d.pista_chiusa_h == doctest::Approx(4.0));
    CHECK(d.ondate == std::vector<std::string>{"ONDATA_1", "ONDATA_2"});
    CHECK(d.p_risponditore_guasto == doctest::Approx(0.05));
}

namespace {
const std::set<std::string> LIMITATA{"RICOGNIZIONE_ARMATA", "COLPO_RADAR", "COLPO_PONTE", "COLPO_COMANDO", "SCORTA", "SOCCORSO"};
const std::set<std::string> GUERRA{"PACCHETTO_SOSNA", "PACCHETTO_NOHRA", "PACCHETTO_HASSLEBEN", "SOPPRESSIONE", "INTERDIZIONE", "PATTUGLIA_GUERRA", "SPAZZATA",
                                   "ONDATA_1", "ONDATA_2", "DISTURBO", "SCORTA_PATTO"};
// la zona dei quattro fogli di guerra limitata (data/scenari/zona_operazioni.toml), nel piano locale
std::vector<std::array<double, 2>> zona_fogli(double lon_est = 10.90) {
    std::vector<std::array<double, 2>> z;
    for (const auto& q : std::vector<std::array<double, 2>>{{51.80, 8.60}, {51.80, lon_est}, {50.00, lon_est}, {49.45, 10.40}, {49.45, 9.45}, {50.40, 8.60}}) {
        double x = 0, y = 0;
        terreno_g().metri(q[0], q[1], x, y);
        z.push_back({x, y});
    }
    return z;
}
}  // namespace

TEST_CASE("avversario 0.98: a regola spenta il calendario di prima; in guerra limitata i voli di sempre identici e, dopo, quelli della zona") {
    EventiCalendario e0;
    e0.cielo = 2, e0.zona = zona_fogli();
    const CalendarioAereo prima = giorno_g(e0);
    EventiCalendario e1 = e0;
    e1.avversario = 2;
    const auto t0 = prizrak::OrologioCpu::now();
    const CalendarioAereo dopo = giorno_g(e1);
    const double ms = std::chrono::duration<double, std::milli>(prizrak::OrologioCpu::now() - t0).count();
    std::map<ChiaveG, const VoloCalendario*> vecchi;
    for (const auto& v : prima.voli()) vecchi[chiave_g(v)] = &v;
    int uguali = 0, nuovi = 0;
    std::map<std::string, int> per_missione;
    for (const auto& v : dopo.voli()) {
        if (const auto it = vecchi.find(chiave_g(v)); it != vecchi.end()) {
            CHECK(stessi_punti_g(*it->second, v));
            ++uguali;
            continue;
        }
        ++nuovi;
        CHECK(LIMITATA.count(v.missione) == 1);
        ++per_missione[v.missione];
        if (v.missione != "SCORTA" && v.missione != "SOCCORSO") CHECK(v.t_sul_bersaglio > v.t_partenza);
    }
    CHECK(uguali == static_cast<int>(prima.voli().size()));
    CHECK(nuovi == dopo.effetto_avversario().guerra);
    CHECK(nuovi > 0);
    for (const char* m : {"RICOGNIZIONE_ARMATA", "COLPO_RADAR", "COLPO_PONTE", "COLPO_COMANDO", "SCORTA", "SOCCORSO"}) CHECK(per_missione[m] > 0);
    MESSAGE("guerra limitata, 17 ottobre: " << nuovi << " voli nuovi su " << dopo.voli().size() << ", " << ms << " ms");
    // la zona d'un altro foglio, che a est si ferma a 10,5°: il colpo sul posto comando di Ohrdruf (10,73°) non vola, la ricognizione armata sì
    EventiCalendario e2 = e1;
    e2.zona = zona_fogli(10.5);
    std::set<std::string> visti;
    const CalendarioAereo c2 = giorno_g(e2);
    for (const auto& v : c2.voli()) visti.insert(v.missione);
    CHECK(visti.count("COLPO_COMANDO") == 0);
    CHECK(visti.count("RICOGNIZIONE_ARMATA") == 1);
    // in guerra fredda e in crisi, nessun volo di guerra
    for (const int a : {-1, 1}) {
        EventiCalendario e;
        e.avversario = a;
        const CalendarioAereo c = giorno_g(e);
        for (const auto& v : c.voli()) CHECK((LIMITATA.count(v.missione) + GUERRA.count(v.missione)) == 0);
    }
}

TEST_CASE("avversario 0.98: un giorno di guerra convenzionale col teatro in guerra aperta: solo i voli di guerra, i due colpi a otto ore, il costo") {
    EventiCalendario e;
    e.avversario = 3;
    const auto t0 = prizrak::OrologioCpu::now();
    const CalendarioAereo c = giorno_g(e);
    const double ms = std::chrono::duration<double, std::milli>(prizrak::OrologioCpu::now() - t0).count();
    std::map<std::string, int> per_missione;
    std::map<std::string, std::array<double, 2>> ore;   // la prima e l'ultima partenza di oggi
    int nato = 0, patto = 0;
    for (const auto& v : c.voli()) {
        REQUIRE(GUERRA.count(v.missione) == 1);   // niente civili, niente voli di pace
        CHECK(v.genere == GenereVolo::militare);
        ++per_missione[v.missione];
        (v.patto ? patto : nato)++;
        if (!v.oggi) continue;
        auto& o = ore.try_emplace(v.missione, std::array<double, 2>{1e9, -1e9}).first->second;
        o[0] = std::min(o[0], v.t_partenza), o[1] = std::max(o[1], v.t_partenza);
    }
    for (const auto& m : GUERRA) CHECK(per_missione[m] > 0);
    CHECK(c.effetto_avversario().guerra == static_cast<int>(c.voli().size()));
    // i due colpi del Patto: il secondo otto ore dopo il primo (05 §2.3 [A])
    CHECK(ore["ONDATA_1"][0] >= 5.0 * 3600.0);
    CHECK(ore["ONDATA_1"][1] < 6.5 * 3600.0);
    CHECK(ore["ONDATA_2"][0] >= 13.0 * 3600.0);
    CHECK(ore["ONDATA_2"][0] - ore["ONDATA_1"][0] == doctest::Approx(8.0 * 3600.0).epsilon(0.1));
    // i pacchetti sono bassi sul bersaglio
    int sul_bersaglio = 0;
    double sx = 0, sy = 0;
    terreno_g().metri(50.810, 10.840, sx, sy);
    for (const auto& v : c.voli()) {
        if (v.missione != "PACCHETTO_SOSNA" || v.colpito || v.imprevisto == Imprevisto::rientro) continue;
        const PosaVolo p = v.posa(v.t_sul_bersaglio);
        CHECK(std::hypot(p.x - sx, p.y - sy) < 3000.0);
        CHECK(p.z - terreno_g().quota(p.x, p.y) < 250.0);
        ++sul_bersaglio;
        MESSAGE("PACCHETTO_SOSNA " << v.nominativo << " sulla Sosna alle " << v.t_sul_bersaglio / 3600.0 << " h");
    }
    CHECK(sul_bersaglio >= 4);
    MESSAGE("guerra convenzionale, 17 ottobre: " << c.voli().size() << " voli (NATO " << nato << ", Patto " << patto << "), " << ms << " ms");
    CHECK(ms < 2000.0);
}

namespace {
ComandiBanco invio_g() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
// Una scena su quel foglio col teatro già in guerra aperta, all'ora del teatro data (ore dalla mezzanotte del 17 ottobre), ferma al briefing
std::unique_ptr<ScenaMissione> in_guerra(const std::string& foglio, double ora_h, bool regola = true) {
    auto m = std::make_unique<ScenaMissione>(DATI_G, DATI_G + "/missioni/" + foglio + ".toml");
    m->opzioni_gioco().regole.avversario_098 = regola;
    m->opzioni_gioco().regole.fronte_101 = false;   // 0.101: la prova è del cielo di guerra della 0.98 (prove_fronte_101.cpp per quello di oggi)
    StatoTeatro st;
    st.sortite = 1, st.ora_h = ora_h, st.guerra_aperta = true;
    m->imposta_stato(st);
    m->ricarica();
    return m;
}
bool nei_fatti(const VoloProva& v, const std::string& a, const std::string& b = {}) {
    for (const auto& f : v.fatti_nato())
        if (f.second.find(a) != std::string::npos && (b.empty() || f.second.find(b) != std::string::npos)) return true;
    return false;
}
bool nel_registro_g(const VoloProva& v, const std::string& pezzo) {
    for (const auto& r : v.registro())
        if (r.testo.find(pezzo) != std::string::npos) return true;
    return false;
}
void foto_g(ScenaMissione& m, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_098");
    if (!c) return;
    Tela t;
    m.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", m.palette());
}
}  // namespace

TEST_CASE("avversario 0.98: «Porta aperta» con l'impronta di sempre, regola accesa per la 0.98.0 e spenta per la 0.97.0") {
    ScenaMissione m(DATI_G, DATI_G + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    // 0.98.2: la prova di questa regola, coi nastri rigiocati come versioni di prima, vola sul motore della 0.98.1 (regola modo_c_0982 spenta), dove
    // l'impronta è quella di sempre. Con modo_c_0982 accesa l'impronta di oggi è E85ECF44DFB52EC6 (prove_modo_c_0982.cpp)
    m.opzioni_gioco().regole.modo_c_0982 = false;
    m.passo(invio_g(), DT_G);
    CHECK_FALSE(m.volo().cielo_di_guerra());   // la sortita che apre la guerra: il cielo di prima
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT_G);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.opzioni_gioco().regole.avversario_098);
    CHECK(m.passi() == 28776u);
    CHECK(m.impronta() == 0xB11DD66B7D36DB3Cull);   // la 0.98.1: modo_c_0982 spenta
    CHECK(m.missione().esito() == EsitoMissione::parziale);
    CHECK(m.missione().voto() == 3);
    CHECK(m.volo().calendario_cielo()->effetto_avversario().guerra == 0);
    if (const char* q = std::getenv("PRIZRAK_NASTRO_098")) m.registro().salva(q);
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    for (const char* versione : {"0.98.0", "0.97.0"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI_G, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.avversario_098 == (std::string(versione) == "0.98.0"));
    }
}

TEST_CASE("avversario 0.98: nel volo, un pacchetto entra, è ingaggiato dai reparti del Patto e rientra o no; le scorte in comune; il nastro") {
    // «Porta aperta» alle 11:20 del 17 ottobre, ma col teatro già in guerra aperta: il cielo di guerra. I Tornado di Nörvenich su Hassleben sono
    // oltre il confine all'inizio del volo
    auto m = in_guerra("porta_aperta", 11.0 + 20.0 / 60.0);
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->passo(invio_g(), DT_G);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    CHECK(m->volo().cielo_di_guerra());
    PilotaProva pilota;
    bool scorte_tolte = false;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(pilota.comandi(m->volo(), m->missione()), DT_G);
        if (i == 60 * 60) foto_g(*m, "pacchetto_ingaggiato_carta");
        scorte_tolte = scorte_tolte || m->volo().scorte_condivise_098() > 0;
    }
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const VoloProva& v = m->volo();
    REQUIRE(v.calendario_cielo());
    // il cielo: solo voli di guerra, nessun civile
    for (const auto& q : v.calendario_cielo()->voli()) CHECK(GUERRA.count(q.missione) == 1);
    // il pacchetto ingaggiato: i Buk del Patto lanciano su un aereo della NATO oltre il confine, e lo abbattono
    CHECK(nei_fatti(v, "lancia un 9M38M1", "aereo della NATO oltre il confine"));
    CHECK(v.patto_abbattuti() >= 1);
    CHECK(nel_registro_g(v, "DIFESE DEL PATTO: ABBATTUTO"));
    // e chi del pacchetto non è caduto rientra: almeno un Tornado di Hassleben è a casa o sulla via di casa, intero
    int caduti = 0, rientrati = 0;
    for (const auto& q : v.calendario_cielo()->voli())
        if (q.missione == "PACCHETTO_HASSLEBEN" && q.t_sul_bersaglio > 0.0 && q.t_sul_bersaglio < 12.0 * 3600.0) (q.colpito ? caduti : rientrati)++;
    CHECK(caduti >= 1);
    CHECK(rientrati >= 1);
    MESSAGE("pacchetto su Hassleben: " << caduti << " abbattuti, " << rientrati << " rientrano; scorte in comune toccate " << v.scorte_condivise_098() << " volte");
    // le scorte in comune: le armi che hanno sparato all'intruso le ha perse anche il motore che guarda il Prizrak
    CHECK(scorte_tolte);
    bool righe = false;
    for (const auto& r : v.righe_guerra()) righe = righe || r.find("Le difese del Patto hanno abbattuto") != std::string::npos;
    CHECK(righe);
    // il nastro del volo di guerra: rigiocato, fedele; regola accesa per la 0.98.0
    if (const char* q = std::getenv("PRIZRAK_NASTRO_098_GUERRA")) m->registro().salva(q);
    ScenaReplay r(DATI_G, RegistroComandi::da_byte(m->registro().in_byte()));
    r.completa();
    CHECK_FALSE(r.divergenza());
    // finita l'analisi il volo è di nuovo al decollo: nessun abbattuto (fino alla 1.8.0 restavano quelli del giro d'analisi). Alla fine del nastro sono gli stessi
    CHECK(r.dal_vivo().volo().patto_abbattuti() == 0);
    r.salta(r.durata());
    r.completa();
    CHECK(r.dal_vivo().fase() == ScenaMissione::Fase::debriefing);
    CHECK(r.dal_vivo().volo().patto_abbattuti() == v.patto_abbattuti());
    CHECK(r.dal_vivo().volo().impronta() == v.impronta());
}

TEST_CASE("avversario 0.98: a regola spenta, col teatro in guerra aperta, il cielo resta chiuso come prima") {
    auto m = in_guerra("porta_aperta", 11.0 + 20.0 / 60.0, false);
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->passo(invio_g(), DT_G);
    CHECK_FALSE(m->volo().cielo_di_guerra());
    PilotaProva pilota;
    for (int i = 0; i < 60 * 120 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_G);
    const CalendarioAereo* c = m->volo().calendario_cielo();
    CHECK((c == nullptr || c->voli().empty() || c->effetto_avversario().guerra == 0));
    CHECK(m->volo().patto_abbattuti() == 0);
    CHECK(m->volo().incursioni().empty());
}

TEST_CASE("avversario 0.98: la Sosna sotto attacco al nostro rientro") {
    // «Poligono in casa» dalla Sosna alla Sosna, alle 13:02 col teatro in guerra aperta: i Tornado di Büchel passano sulla Sosna alle 13:28,
    // mentre il Prizrak è in finale. Qui la pista si chiude di sicuro (la probabilità del file è 0,23: il nastro della consegna la lascia aperta)
    auto m = in_guerra("poligono_in_casa", 13.03);
    VoloProva::DatiGuerra098 d = VoloProva::DatiGuerra098::carica(DATI_G + "/scenari/avversario_098.toml");
    d.p_pista_chiusa = 1.0;
    m->volo().dati_guerra(d);
    m->passo(invio_g(), DT_G);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    REQUIRE(m->volo().a_terra());
    PilotaTratti pt;
    double t_incursione = -1.0, d_incursione = -1.0, t_contatto = -1.0;
    bool chiusa_al_contatto = false, in_aria = false;
    double sx = 0, sy = 0;
    m->volo().terreno().metri(50.810, 10.840, sx, sy);
    for (int i = 0; i < 60 * 3600 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(pt.comandi(m->volo(), m->missione()), DT_G);
        const VoloProva& v = m->volo();
        in_aria = in_aria || !v.a_terra();
        if (t_incursione < 0.0 && !v.incursioni().empty()) {
            t_incursione = v.tempo(), d_incursione = std::hypot(v.aereo().stato().x - sx, v.aereo().stato().y - sy);
            foto_g(*m, "sosna_attaccata_al_rientro");
        }
        if (in_aria && t_contatto < 0.0 && v.a_terra()) t_contatto = v.tempo(), chiusa_al_contatto = v.pista_sosna_chiusa();
    }
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const VoloProva& v = m->volo();
    REQUIRE(t_incursione > 0.0);
    CHECK(t_contatto > t_incursione);               // al nostro rientro: prima del contatto
    CHECK(t_contatto - t_incursione < 300.0);
    CHECK(d_incursione < 30000.0);                  // eravamo vicini, in avvicinamento
    CHECK(v.incursioni().front().pista_chiusa);
    CHECK(v.incursioni().front().fino_s - v.incursioni().front().t_s == doctest::Approx(4.0 * 3600.0));
    CHECK(chiusa_al_contatto);
    CHECK(nel_registro_g(v, "INCURSIONE NATO SULLA SOSNA"));
    bool evento = false;
    for (const auto& e : m->missione().eventi()) evento = evento || e.testo.find("Incursione NATO sulla Sosna: pista chiusa") != std::string::npos;
    CHECK(evento);
    bool riga = false;
    for (const auto& r : v.righe_guerra()) riga = riga || r.find("pista chiusa fino alle") != std::string::npos;
    CHECK(riga);
    MESSAGE("incursione a " << t_incursione << " s, a " << d_incursione / 1000.0 << " km dalla Sosna; contatto a " << t_contatto << " s; esito " << static_cast<int>(m->missione().esito()));
    foto_g(*m, "debriefing_guerra");
}

TEST_CASE("avversario 0.98: il fuoco amico al rientro: un nostro della prima ondata, fuori dal corridoio col risponditore muto") {
    // alle 5:35 la prima ondata rientra oltre il confine e nessun aereo della NATO è a est: i rientranti sono i soli che le difese guardano.
    // Il risponditore guasto e il rientro dritto sono imposti a tutti (prova_rientro_098); di serie capitano con un guasto (2 %) e una
    // probabilità sua (0,05, STIMA)
    auto m = in_guerra("porta_aperta", 5.0 + 35.0 / 60.0);
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->passo(invio_g(), DT_G);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    PilotaProva pilota;
    int forzati = 0;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(pilota.comandi(m->volo(), m->missione()), DT_G);
        if (i == 30 && m->volo().calendario_cielo())
            for (const auto& q : m->volo().calendario_cielo()->voli())
                if (q.missione == "ONDATA_1") m->volo().prova_rientro_098(q.nominativo), ++forzati;
    }
    REQUIRE(forzati > 0);
    const VoloProva& v = m->volo();
    MESSAGE("fuoco amico: " << v.fuoco_amico_098() << " dei nostri colpiti; abbattuti dal Patto in tutto " << v.patto_abbattuti());
    CHECK(nei_fatti(v, "dei nostri, fuori dal corridoio col risponditore muto"));
    CHECK(v.fuoco_amico_098() >= 1);
    CHECK(nel_registro_g(v, "FUOCO AMICO"));
    bool riga = false;
    for (const auto& r : v.righe_guerra()) riga = riga || r.find("Fuoco amico al rientro") != std::string::npos;
    CHECK(riga);
    // senza l'imposizione: nessuno spara ai nostri che rientrano per il corridoio
    auto n = in_guerra("porta_aperta", 5.0 + 35.0 / 60.0);
    PilotaProva::regole(n->opzioni_gioco().regole);
    n->passo(invio_g(), DT_G);
    PilotaProva p2;
    for (int i = 0; i < 60 * 900 && n->fase() == ScenaMissione::Fase::volo; ++i) n->passo(p2.comandi(n->volo(), n->missione()), DT_G);
    CHECK(n->volo().fuoco_amico_098() == 0);
}

TEST_CASE("avversario 0.98: l'istantanea (con PRIZRAK_FOTO_098): un giorno di guerra limitata e uno di guerra convenzionale, il traffico militare") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_098");
    if (!cartella) return;
    EventiCalendario e1, e2;
    e1.cielo = 2, e1.zona = zona_fogli(), e1.avversario = 2;
    e2.avversario = 3;
    const CalendarioAereo a = giorno_g(e1), b = giorno_g(e2);
    const ConfineInterno confine = ConfineInterno::carica(DATI_G + "/traffico_aereo/rete.toml", terreno_g());
    const Carattere b7 = Carattere::carica(DATI_G + "/stile/caratteri/gost_b7.fnt");
    const ScenaMissione m(DATI_G, DATI_G + "/missioni/porta_aperta.toml");
    Tela t;
    for (int y = 0; y < ALTEZZA_TELA; ++y)
        for (int x = 0; x < LARGHEZZA_TELA; ++x) t.pixel(x, y, tinta::FOGLIO + 13);
    std::array<double, 2> o{}, n{};
    terreno_g().metri(49.4, 6.0, o[0], o[1]);
    terreno_g().metri(52.2, 13.8, n[0], n[1]);
    const double scala = std::max((n[0] - o[0]) / 460.0, (n[1] - o[1]) / 270.0);
    const auto disegna = [&](const CalendarioAereo& c, int x0, const std::string& titolo, const std::string& riga) {
        const auto sch = [&](double x, double y, int& px, int& py) { px = x0 + static_cast<int>((x - o[0]) / scala), py = 312 - static_cast<int>((y - o[1]) / scala); };
        t.imposta_ritaglio({x0, 40, 464, 280});
        for (const auto& v : c.voli()) {
            const bool nuovo = LIMITATA.count(v.missione) + GUERRA.count(v.missione) > 0;
            if (v.genere != GenereVolo::militare || !v.oggi) continue;
            const std::uint8_t colore = static_cast<std::uint8_t>(!nuovo ? tinta::GRAFITE + 2 : v.patto ? tinta::MATITA_ROSSA : tinta::MATITA_BLU);
            for (std::size_t i = 0; i + 1 < v.punti.size(); ++i) {
                int ax, ay, bx, by;
                sch(v.punti[i].x, v.punti[i].y, ax, ay);
                sch(v.punti[i + 1].x, v.punti[i + 1].y, bx, by);
                t.linea(ax, ay, bx, by, colore);
            }
        }
        for (std::size_t i = 0; i + 1 < confine.linea.size(); ++i) {
            int ax, ay, bx, by;
            sch(confine.linea[i][0], confine.linea[i][1], ax, ay);
            sch(confine.linea[i + 1][0], confine.linea[i + 1][1], bx, by);
            t.linea(ax, ay, bx, by, tinta::S_NERO);
            t.linea(ax + 1, ay, bx + 1, by, tinta::S_NERO);
        }
        int sx = 0, sy = 0;
        double qx = 0, qy = 0;
        terreno_g().metri(50.810, 10.840, qx, qy);
        sch(qx, qy, sx, sy);
        t.cornice(sx - 3, sy - 3, 7, 7, tinta::S_NERO);
        t.imposta_ritaglio(TELA);
        t.cornice(x0, 40, 464, 280, tinta::S_NERO);
        b7.disegna(t, x0 + 4, 12, titolo, tinta::S_NERO);
        b7.disegna(t, x0 + 4, 25, riga, tinta::MATITA_BLU);
    };
    std::map<std::string, int> qa, qb;
    for (const auto& v : a.voli())
        if (v.oggi) ++qa[v.missione];
    for (const auto& v : b.voli())
        if (v.oggi) ++qb[v.missione];
    disegna(a, 8, "GUERRA LIMITATA, 17.10.1986: NUOVI IN BLU",
            "RIC.ARMATA " + std::to_string(qa["RICOGNIZIONE_ARMATA"]) + ", COLPI " + std::to_string(qa["COLPO_RADAR"] + qa["COLPO_PONTE"] + qa["COLPO_COMANDO"]) + ", SCORTA " +
                std::to_string(qa["SCORTA"]) + ", SOCCORSO " + std::to_string(qa["SOCCORSO"]));
    disegna(b, 488, "GUERRA APERTA, 17.10.1986: NATO BLU, PATTO ROSSO",
            "PACCHETTI " + std::to_string(qb["PACCHETTO_SOSNA"] + qb["PACCHETTO_NOHRA"] + qb["PACCHETTO_HASSLEBEN"]) + ", SEAD " + std::to_string(qb["SOPPRESSIONE"]) + ", ONDATE " +
                std::to_string(qb["ONDATA_1"] + qb["ONDATA_2"]));
    // sotto, quanti voli per missione: una barra per tipo, dal calendario del giorno
    const auto conti = [&](const std::map<std::string, int>& q, int x0) {
        std::vector<std::pair<int, std::string>> v;
        for (const auto& [nome, quanti] : q)
            if (LIMITATA.count(nome) + GUERRA.count(nome) > 0) v.emplace_back(quanti, nome);
        std::stable_sort(v.begin(), v.end(), [](const auto& p, const auto& z) { return p.first > z.first; });
        for (std::size_t k = 0; k < v.size() && k < 15; ++k) {
            const int y = 334 + static_cast<int>(k) * 13;
            std::string nome = v[k].second;
            std::replace(nome.begin(), nome.end(), '_', ' ');
            b7.disegna(t, x0 + 4, y, nome, tinta::S_NERO);
            t.rettangolo_pieno(x0 + 172, y, std::min(v[k].first * 5, 240), 7, tinta::GRAFITE + 1);
            b7.disegna(t, x0 + 460, y, std::to_string(v[k].first), tinta::S_NERO, Allinea::destra);
        }
    };
    conti(qa, 8), conti(qb, 488);
    t.salva_bmp(std::string(cartella) + "/giorno_di_guerra_traffico_militare.bmp", m.palette());
}
