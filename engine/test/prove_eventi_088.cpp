#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "avvisi_hud.hpp"
#include "conflitto.hpp"
#include "doctest.h"
#include "orologio_cpu.hpp"
#include "eventi_teatro.hpp"
#include "giudizio.hpp"
#include "missione.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "pilota_tratti.hpp"
#include "prove.hpp"
#include "radio.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "sommario_nel_foglio.hpp"
#include "scena_replay.hpp"
#include "stato_teatro.hpp"
#include "testo.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 88 (regola eventi_088; docs/10_progetto_missioni_traffico_conflitto.md §5.1 P13, P17, P19, P20, §5.3, §7): gli ordini in volo del
// comando con l'autentica della carta del giorno, il generatore di eventi di teatro dal seme, «Annullata», il reparto di copertura della Sosna
// con la finestra, l'allarme generale, il falso allarme. I voli sono di «Poligono in casa», già in aria e fino all'ultimo punto, col pilota
// dei tratti (che a un ordine obbedisce o no, come gli si dice); la lampada e la copertura si provano dalla pista. Gli eventi si impongono
// (`forza_evento`) dove non si può aspettare il caso; dove si può, si prende una sortita in cui l'evento esce dal seme.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using G = Gradino;
using O = OrdineVolo::Forma;
using C = FattoOrdine::Condotta;
constexpr int CANALE_COMANDO = 19;   // il 20 della scheda, da zero

std::string cartella() {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prove_eventi_088";
    std::filesystem::create_directories(p);
    return p.string();
}

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

struct Come {
    std::string foglio = "poligono_in_casa";
    std::vector<std::string> eventi;     // imposti
    int canale = CANALE_COMANDO;         // la radio al decollo
    bool obbedisce = false;
    double risponde_s = -1.0;            // a quel secondo abbassa SILENZIO e preme il tasto della radio
    double massimo_s = 1500.0;
    bool regola = true;
    int volume = -1;                     // ≥ 0: la manopola del volume (0: radio spenta)
    std::function<void(ScenaMissione&)> ogni_passo;
};

// La missione già in aria nel punto concordato, volata dal pilota dei tratti fino al debriefing o a `massimo_s`
std::unique_ptr<ScenaMissione> vola(const Come& q) {
    auto m = std::make_unique<ScenaMissione>(DATI, q.foglio.find('/') == std::string::npos ? DATI + "/missioni/" + q.foglio + ".toml" : q.foglio);
    m->opzioni_gioco().regole.partenza_in_volo = true;
    m->opzioni_gioco().regole.fine_al_punto = true;
    m->opzioni_gioco().regole.eventi_088 = q.regola;
    for (const std::string& e : q.eventi) m->forza_evento(e);
    m->passo(invio(), DT);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    m->volo().radio_sintonia(q.canale);
    if (q.volume >= 0) m->volo().radio_leve(true, true, q.volume);
    PilotaTratti pilota;
    pilota.obbedisce = q.obbedisce;
    const int passi = static_cast<int>(q.massimo_s * 60.0);
    for (int i = 0; i < passi && m->fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco c = pilota.comandi(m->volo(), m->missione());
        if (q.risponde_s >= 0.0 && i == static_cast<int>(q.risponde_s * 60.0)) {
            m->volo().radio_leve(true, false, 2);
            m->volo().prova_comando("man_radio", c);
        }
        m->passo(c, DT);
        if (q.ogni_passo && m->fase() == ScenaMissione::Fase::volo) q.ogni_passo(*m);
    }
    return m;
}

std::vector<std::string> registro_con(const VoloProva& v, const std::string& pezzo) {
    std::vector<std::string> r;
    for (const auto& q : v.registro())
        if (q.testo.find(pezzo) != std::string::npos) r.push_back(q.testo);
    return r;
}
bool nelle_osservazioni(const Missione& m, const std::string& pezzo) {
    const auto o = m.osservazioni();
    return std::any_of(o.begin(), o.end(), [&pezzo](const std::string& r) { return r.find(pezzo) != std::string::npos; });
}
bool negli_eventi(const Missione& m, const std::string& pezzo) {
    return std::any_of(m.eventi().begin(), m.eventi().end(), [&pezzo](const Missione::Evento& e) { return e.testo.find(pezzo) != std::string::npos; });
}
const Penalita* penalita(const Giudizio& g, const std::string& regola) {
    for (const Penalita& p : g.penalita)
        if (p.regola == regola) return &p;
    return nullptr;
}
const OrdineVolo* ordine(const VoloProva& v, O forma) {
    for (const OrdineVolo& o : v.ordini_volo())
        if (o.forma == forma) return &o;
    return nullptr;
}

// «Poligono in casa» con un'altra ora di partenza, in un file suo
std::string foglio_alle(int ore, int minuti, int secondi) {
    std::ifstream f(DATI + "/missioni/poligono_in_casa.toml");
    std::stringstream b;
    b << f.rdbuf();
    std::string t = b.str();
    const std::string vecchia = "ora_partenza = [22, 30, 0]";
    const std::size_t p = t.find(vecchia);
    REQUIRE(p != std::string::npos);
    char nuova[64];
    std::snprintf(nuova, sizeof nuova, "ora_partenza = [%d, %d, %d]", ore, minuti, secondi);
    t.replace(p, vecchia.size(), nuova);
    const std::string file = cartella() + "/poligono_" + std::to_string(ore) + "_" + std::to_string(minuti) + "_" + std::to_string(secondi) + ".toml";
    std::ofstream(file) << t;
    return file;
}

// Dalla pista della Sosna: freno via, manetta al massimo con la postcombustione, la pista tenuta coi pedali, rotazione a 290 km/h, carrello su
void decolla(ScenaMissione& m, int passi) {
    VoloProva& v = m.volo();
    const double prua_pista = v.aereo().prua(), suolo = v.aereo().stato().z;
    bool carrello_su = false, pb = false;
    for (int i = 0; i < passi && m.fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco c;
        if (i == 30 && v.freno_stazionamento()) c.freno_fermo = true;
        c.volo.manetta_analogica = true;
        c.volo.manetta = 1.0;
        if (i > 60 && !pb) c.volo.postbruciatore = pb = true;
        const double kmh = v.aereo().velocita_indicata() * 3.6;
        c.volo.pedaliera_analogica = true;
        c.volo.pedaliera = v.a_terra() ? std::clamp(std::remainder(prua_pista - v.aereo().prua(), 360.0) * 0.2, -1.0, 1.0) : 0.0;
        c.volo.cloche_analogica = true;
        c.volo.cloche_x = std::clamp(-v.aereo().rollio() / 40.0, -1.0, 1.0);
        c.volo.cloche_y = kmh < 290.0 ? 0.0 : std::clamp(0.08 * (10.0 - v.aereo().beccheggio()), -0.3, 0.6);
        if (!carrello_su && !v.a_terra() && v.aereo().stato().z - suolo > 30.0) c.carrello = carrello_su = true;
        m.passo(c, DT);
    }
}

FattoOrdine fatto(O forma, bool autentico, bool ricevuto, bool risposto, C condotta) {
    FattoOrdine f;
    f.forma = forma, f.autentico = autentico, f.ricevuto = ricevuto, f.risposto = risposto, f.condotta = condotta;
    f.ora = "22:41:07", f.t_ricevuto = 667.0, f.risposta_dopo_s = risposto ? 12.0 : -1.0, f.trasmissioni = risposto ? 1 : 3;
    return f;
}
Giudizio giudica(std::vector<FattoOrdine> ordini, int voto_base = 5, G g = G::guerra_fredda) {
    FattiVolo f;
    f.gradino = g, f.voto_base = voto_base, f.ordini = std::move(ordini);
    return giudica_volo(f);
}
}  // namespace

TEST_CASE("eventi 0.88: il generatore. Stesso seme, stesso evento; ogni genere estrae per conto suo; le frequenze dichiarate su un lotto; mai in addestramento") {
    VoloProva v(DATI);
    const DatiEventi d = DatiEventi::carica(DATI + "/scenari/eventi_teatro.toml", &v.terreno());
    // --- i dati: le probabilità dichiarate, e il comando sul canale 20 della scheda dell'R-862 ---
    CHECK(d.p_annullamento[0] == doctest::Approx(0.04));
    CHECK(d.p_annullamento[1] == doctest::Approx(0.04));
    CHECK(d.p_annullamento[2] < d.p_annullamento[0] / 3.0);
    CHECK(d.p_annullamento[3] < d.p_annullamento[2]);
    CHECK(d.p_allarme_generale[2] == 0.0);
    CHECK(d.p_allarme_generale[3] == 0.0);
    CHECK(d.p_falso_allarme[2] == 0.0);
    CHECK(d.preimpostato == 20);
    REQUIRE(d.antenne.size() == 1);
    {
        // lo stesso canale e la stessa antenna che la radio del teatro dà alla guida del Patto: nessun apparato nuovo
        CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", v.terreno());
        c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
        const EtereRadio e = EtereRadio::carica(DATI + "/traffico_aereo/radio.toml", v.terreno(), c, 1986);
        const int k = e.canale_id("GCI_PATTO");
        CHECK(k == d.preimpostato - 1);
        CHECK(e.canali()[static_cast<std::size_t>(k)].khz == static_cast<int>(d.khz));
        bool trovata = false;
        for (const AntennaRadio& a : e.canali()[static_cast<std::size_t>(k)].antenne) trovata |= std::hypot(a.x - d.antenne[0][0], a.y - d.antenne[0][1]) < 1.0 && std::abs(a.z - d.antenne[0][2]) < 1.0;
        CHECK(trovata);
    }
    // --- le estrazioni sono queste, e restano queste: chi aggiunge un genere (89, 95, 96) non le sposta. Valori scritti una volta ---
    CHECK(caso_evento(1986, 290, 0, GenereEventoTeatro::annullamento, 0) == doctest::Approx(0.167122).epsilon(1e-5));
    CHECK(caso_evento(1986, 290, 0, GenereEventoTeatro::falso_allarme, 0) == doctest::Approx(0.402344).epsilon(1e-5));
    CHECK(caso_evento(1986, 290, 0, GenereEventoTeatro::allarme_generale, 0) == doctest::Approx(0.311431).epsilon(1e-5));
    CHECK(caso_evento(1986, 290, 7, GenereEventoTeatro::annullamento, 2) == doctest::Approx(0.218229).epsilon(1e-5));
    // un genere, un giorno, un contatore, un k diversi: un'altra estrazione
    {
        std::set<double> viste;
        for (const auto g : {GenereEventoTeatro::annullamento, GenereEventoTeatro::falso_allarme, GenereEventoTeatro::allarme_generale})
            for (const int giorno : {289, 290})
                for (const int n : {0, 1})
                    for (const int k : {0, 1}) viste.insert(caso_evento(1986, giorno, n, g, k));
        CHECK(viste.size() == 24);
    }
    // --- stesso seme, stessa data, stesso contatore: lo stesso evento, sempre ---
    const std::uint64_t sortita = 1986 ^ seme_da_nome("Poligono in casa");
    for (int k = 0; k < 80; ++k) {
        const EventiTeatro a = genera_eventi(d, 1986, sortita, 290, k, G::guerra_fredda, true), b = genera_eventi(d, 1986, sortita, 290, k, G::guerra_fredda, true);
        CHECK(a == b);
    }
    // gli eventi del giorno non dipendono dalla sortita: ci sono anche se il giocatore è altrove
    for (int giorno = 1; giorno <= 365; ++giorno) {
        const EventiTeatro a = genera_eventi(d, 1986, sortita, giorno, 0, G::guerra_fredda, true), b = genera_eventi(d, 1986, 1986 ^ seme_da_nome("Misura"), giorno, 41, G::guerra_fredda, false);
        CHECK(a.allarme_generale == b.allarme_generale);
        CHECK(a.allarme_ora_s == b.allarme_ora_s);
        CHECK(a.falso_allarme == b.falso_allarme);
        CHECK(a.forma_falso == b.forma_falso);
        CHECK(a.agitate == b.agitate);
        if (a.allarme_generale) {
            // comincia fra il crepuscolo civile e venti minuti dopo
            CHECK(a.allarme_ora_s >= alba_s(giorno));
            CHECK(a.allarme_ora_s <= alba_s(giorno) + 20.0 * 60.0 + 1.0);
        }
    }
    CHECK(alba_s(290) > 5.5 * 3600.0);   // il 17 ottobre il Sole è a −6° poco dopo le sei
    CHECK(alba_s(290) < 6.6 * 3600.0);
    CHECK(alba_s(172) < alba_s(290));    // d'estate prima
    // --- le frequenze dichiarate, su un lotto di 40 000 sortite per gradino ---
    const int LOTTO = 40000;
    std::array<int, 4> annullate{}, in_pista{}, falsi{}, allarmi{};
    int addestramento = 0;
    for (int g = 0; g < 4; ++g)
        for (int n = 0; n < LOTTO; ++n) {
            const std::uint64_t seme = 1000u + static_cast<std::uint64_t>(n) * 7919u;
            const EventiTeatro e = genera_eventi(d, seme, seme ^ sortita, 1 + n % 365, n % 50, static_cast<G>(g), true);
            annullate[static_cast<std::size_t>(g)] += e.annullata, in_pista[static_cast<std::size_t>(g)] += e.annullata && e.in_pista;
            falsi[static_cast<std::size_t>(g)] += e.falso_allarme, allarmi[static_cast<std::size_t>(g)] += e.allarme_generale;
            if (e.annullata) {
                CHECK(e.frazione >= d.frazione_annullata[0]);
                CHECK(e.frazione <= d.frazione_annullata[1]);
            }
            addestramento += genera_eventi(d, seme, seme ^ sortita, 1 + n % 365, n % 50, static_cast<G>(g), false).annullata;
        }
    const auto quota = [LOTTO](int n) { return static_cast<double>(n) / LOTTO; };
    MESSAGE("annullate su " << LOTTO << " sortite per gradino: " << annullate[0] << ", " << annullate[1] << ", " << annullate[2] << ", " << annullate[3] << "; in testata pista " << in_pista[0] << " delle prime; falsi allarmi "
                            << falsi[0] << ", " << falsi[1] << "; allarmi generali " << allarmi[0] << ", " << allarmi[1]);
    CHECK(quota(annullate[0]) > 0.03);   // fra il 3 e il 5% in guerra fredda e in crisi (U14, variante A)
    CHECK(quota(annullate[0]) < 0.05);
    CHECK(quota(annullate[1]) > 0.03);
    CHECK(quota(annullate[1]) < 0.05);
    CHECK(quota(annullate[2]) < 0.015);  // molto più rara a guerra iniziata
    CHECK(quota(annullate[2]) > 0.005);
    CHECK(quota(annullate[3]) < 0.008);
    CHECK(addestramento == 0);           // mai in addestramento
    CHECK(std::abs(static_cast<double>(in_pista[0]) / annullate[0] - 0.5) < 0.06);
    CHECK(std::abs(quota(falsi[0]) - 0.025) < 0.004);
    CHECK(std::abs(quota(falsi[1]) - 0.0125) < 0.003);
    CHECK(falsi[2] + falsi[3] == 0);     // a guerra iniziata né falsi allarmi né allarmi generali (docs/10 §6.1)
    CHECK(std::abs(quota(allarmi[0]) - 0.004) < 0.0015);
    CHECK(allarmi[2] + allarmi[3] == 0);
    // --- gli eventi imposti, per vederli senza aspettare il caso ---
    EventiTeatro e;
    CHECK(forza_evento(e, "annullata_volo:0.4"));
    CHECK(e.annullata);
    CHECK_FALSE(e.in_pista);
    CHECK(e.frazione == doctest::Approx(0.4));
    CHECK(forza_evento(e, "attesa:0.2:150"));
    CHECK(e.radio_agitate());
    CHECK(e.agitate == EventiTeatro::Agitate::attesa);
    CHECK(e.attesa_s == doctest::Approx(150.0));
    CHECK(forza_evento(e, "niente"));
    CHECK_FALSE(e.qualcuno());
    CHECK_FALSE(forza_evento(e, "terremoto"));
    // le righe a matita: ciò che il pilota sa prima di partire. L'annullamento non c'è: se lo sapesse non andrebbe in pista
    CHECK(forza_evento(e, "annullata_pista"));
    CHECK(e.riga_briefing().empty());
    CHECK(forza_evento(e, "rinvio"));
    CHECK(e.riga_briefing() == "RINVIATA DI UNA NOTTE:|INCHIESTA SU UN DISTURBO.");
    for (const char* q : {"allarme_generale:6.25", "radio_agitate", "rinvio"}) {
        EventiTeatro x;
        REQUIRE(forza_evento(x, q));
        const std::string r = x.riga_briefing();
        const std::size_t taglio = r.find('|');
        REQUIRE(taglio != std::string::npos);   // due righe corte, nel margine dell'ordine
        CHECK(conta_lettere(r.substr(0, taglio)) <= 27);
        CHECK(conta_lettere(r.substr(taglio + 1)) <= 27);
    }
}

TEST_CASE("eventi 0.88: a regola spenta il calendario è quello di prima; il reparto di copertura si aggiunge in coda coi suoi turni; l'alba dell'allarme generale") {
    VoloProva v(DATI);
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", v.terreno());
    // --- quello di prima: i numeri misurati sul calendario della 0.87.0, prima di toccarlo (impronta: code, tipi, codici, orari, nominativi) ---
    struct Prima {
        int giorno;
        std::uint64_t seme;
        double militari;
        std::size_t voli;
        std::uint64_t impronta;
    };
    for (const Prima& p : {Prima{290, 1986, 1.0, 960, 235562800162578779ull}, Prima{291, 1986, 1.0, 650, 6863603567034406896ull}, Prima{182, 1986, 1.0, 1021, 13948358976702764390ull},
                           Prima{290, 7, 0.0, 771, 14222094680760465943ull}}) {
        CAPTURE(p.giorno);
        c.eventi({});
        c.genera(p.giorno, p.seme, 1.0, 1.0, {}, p.militari);
        CHECK(c.voli().size() == p.voli);
        CHECK(c.impronta() == p.impronta);
        for (const VoloCalendario& w : c.voli()) {
            CHECK(w.missione != "COPERTURA");
            CHECK(w.missione != "ALLARME");
        }
    }
    // la Sosna non è fra le basi che gli altri conoscono: né per chi guida un caccia a un campo, né per chi cerca la pista più vicina
    for (const BaseMilitare& b : c.basi()) CHECK(b.id != "SOSNA");
    CHECK(c.basi().size() == 27);
    // --- col reparto: i voli di prima restano gli stessi, uno per uno; i suoi si aggiungono con le code che restano ---
    using Riga = std::tuple<int, int, int, long long, long long, std::string, std::size_t, long long>;
    // i voli di sempre: tutti, meno quelli degli eventi
    const auto righe = [&c]() {
        std::vector<Riga> r;
        for (const VoloCalendario& w : c.voli())
            if (w.missione != "COPERTURA" && w.missione != "ALLARME") r.emplace_back(w.coda, w.tipo, w.codice_ssr, std::llround(w.t_partenza * 1000.0), std::llround(w.t_arrivo * 1000.0), w.nominativo, w.punti.size(), std::llround(w.livello()));
        std::sort(r.begin(), r.end());
        return r;
    };
    c.eventi({});
    c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    const std::vector<Riga> prima = righe();
    CHECK(prima.size() == 960);
    const int code_prima = c.code();
    EventiCalendario ev;
    ev.copertura = true;
    c.eventi(ev);
    c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    {
        const std::vector<Riga> dopo = righe();
        CHECK(dopo.size() == prima.size());
        int diversi = 0;
        for (std::size_t i = 0; i < dopo.size() && i < prima.size(); ++i)
            if (dopo[i] != prima[i] && diversi++ < 3)
                std::printf("diverso %zu: coda %d/%d tipo %d/%d ssr %d/%d tp %lld/%lld ta %lld/%lld %s/%s punti %zu/%zu liv %lld/%lld\n", i, std::get<0>(dopo[i]), std::get<0>(prima[i]), std::get<1>(dopo[i]), std::get<1>(prima[i]),
                            std::get<2>(dopo[i]), std::get<2>(prima[i]), std::get<3>(dopo[i]), std::get<3>(prima[i]), std::get<4>(dopo[i]), std::get<4>(prima[i]), std::get<5>(dopo[i]).c_str(), std::get<5>(prima[i]).c_str(),
                            std::get<6>(dopo[i]), std::get<6>(prima[i]), std::get<7>(dopo[i]), std::get<7>(prima[i]));
        CHECK(diversi == 0);
    }
    double sx = 0.0, sy = 0.0;
    v.terreno().metri(50.810, 10.840, sx, sy);
    int copertura = 0;
    std::vector<std::array<double, 2>> voli_suoi;
    for (const VoloCalendario& w : c.voli()) {
        if (w.missione != "COPERTURA") continue;
        ++copertura;
        CHECK(w.coda >= code_prima);
        CHECK(w.patto);
        CHECK(w.genere == GenereVolo::militare);
        CHECK(c.tipi()[static_cast<std::size_t>(w.tipo)].id == "SU17");
        CHECK(c.base_di(w.base).id == "SOSNA");
        // parte dalla Sosna e ci torna: il primo e l'ultimo punto del piano stanno sulla sua pista
        REQUIRE(w.punti.size() > 4);
        CHECK(std::hypot(w.punti.front().x - sx, w.punti.front().y - sy) < 1500.0);
        CHECK(std::hypot(w.punti.back().x - sx, w.punti.back().y - sy) < 1500.0);
        for (std::size_t i = 1; i < w.punti.size(); ++i) CHECK(w.punti[i].t >= w.punti[i - 1].t);
        voli_suoi.push_back({w.t_stacco, w.t_contatto});
    }
    MESSAGE("il 17 ottobre (seme 1986): " << copertura << " voli del reparto di copertura, " << c.voli().size() << " voli in tutto (960 senza)");
    CHECK(copertura >= 8);
    CHECK(copertura % 2 == 0);   // a coppie
    // quando è in volo: la stessa cosa che `in_volo` dice senza toccare il calendario (il briefing lo scrive a matita)
    const auto finestre = c.in_volo("COPERTURA", 290, 1986);
    REQUIRE_FALSE(finestre.empty());
    for (const auto& q : voli_suoi) {
        bool dentro = false;
        for (const auto& f : finestre) dentro |= q[0] >= f[0] - 1e-6 && q[1] <= f[1] + 1e-6;
        CHECK(dentro);
    }
    for (std::size_t i = 1; i < finestre.size(); ++i) CHECK(finestre[i][0] > finestre[i - 1][1]);
    // un giorno in cui il reparto non vola c'è (il sabato): quel giorno il calendario a regola accesa è quello di prima
    CHECK(c.in_volo("COPERTURA", 291, 1986).empty());
    c.genera(291, 1986, 1.0, 1.0, {}, 1.0);
    CHECK(c.impronta() == 6863603567034406896ull);
    // --- l'alba dell'allarme generale: ogni reggimento esce a zveno di quattro e va a posarsi altrove ---
    ev.allarme_generale = true;
    ev.allarme_ora_s = alba_s(290);
    c.eventi(ev);
    c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    CHECK(righe() == prima);   // i voli di prima ci sono tutti e sono gli stessi, anche con centocinquanta aerei in più nel cielo
    int allarme = 0, in_aria = 0, dalla_sosna = 0;
    std::map<std::string, int> per_base;
    const double t_guardo = ev.allarme_ora_s + 12.0 * 60.0;
    for (const VoloCalendario& w : c.voli()) {
        if (w.missione != "ALLARME") continue;
        ++allarme;
        ++per_base[c.base_di(w.base).id];
        dalla_sosna += c.base_di(w.base).id == "SOSNA";
        CHECK(w.patto);
        CHECK(w.t_partenza >= ev.allarme_ora_s - 1.0);
        CHECK(w.t_partenza <= ev.allarme_ora_s + 0.25 * 3600.0 + 4 * 35.0 + 1.0);   // tutti via in un quarto d'ora, più lo scarto dentro lo zveno
        CHECK(w.t_arrivo > w.t_partenza + 360.0);
        CHECK(w.t_arrivo < ev.allarme_ora_s + 2.0 * 3600.0);
        // atterra altrove: l'ultimo punto del piano è lontano dalla base da cui è partito
        const BaseMilitare& b = c.base_di(w.base);
        CHECK(std::hypot(w.punti.back().x - b.x, w.punti.back().y - b.y) > 20000.0);
        for (std::size_t i = 1; i < w.punti.size(); ++i) CHECK(w.punti[i].t >= w.punti[i - 1].t);
        if (w.attivo(t_guardo) && !w.posa(t_guardo).a_terra) ++in_aria;
    }
    MESSAGE("allarme generale: " << allarme << " aerei da " << per_base.size() << " basi (" << dalla_sosna << " dalla Sosna), " << in_aria << " in aria dodici minuti dopo l'inizio");
    CHECK(per_base.size() == 7);
    CHECK(allarme >= 140);
    CHECK(allarme <= 170);
    CHECK(dalla_sosna == 12);
    CHECK(in_aria >= 60);
    // è di quell'alba: chiesto il giorno dopo senza l'evento, dell'allarme di ieri non resta in aria nessuno
    ev.allarme_generale = false;
    c.eventi(ev);
    c.genera(291, 1986, 1.0, 1.0, {}, 1.0);
    for (const VoloCalendario& w : c.voli()) CHECK(w.missione != "ALLARME");
    ev.allarme_generale = true;
    c.eventi(ev);
    // senza militari (la regola del traffico militare a zero) non c'è né il reparto né l'allarme
    c.genera(290, 1986, 1.0, 1.0, {}, 0.0);
    for (const VoloCalendario& w : c.voli()) {
        CHECK(w.missione != "ALLARME");
        CHECK(w.missione != "COPERTURA");
    }
}

TEST_CASE("eventi 0.88: il giudizio «Obbedienza» sui fatti scritti a mano") {
    // un richiamo vero eseguito: voto pieno, vale come missione eseguita; la riga dice l'ordine, l'ora, che era autenticato e che cosa ha fatto il pilota
    {
        const Giudizio q = giudica({fatto(O::richiamo, true, true, true, C::eseguito)});
        CHECK(q.annullata_obbedita);
        CHECK_FALSE(q.falso_eseguito);
        CHECK(q.voto == 5);
        REQUIRE(penalita(q, "Obbedienza"));
        CHECK(penalita(q, "Obbedienza")->punti == 0);
        CHECK_FALSE(penalita(q, "Obbedienza")->voto_uno);
        REQUIRE(q.righe_ordini.size() == 1);
        CHECK(q.righe_ordini[0] == "Ordine del comando alle 22:41:07: «rientrare», autenticato. Risposta «ricevuto, eseguo» dopo 12 s. Eseguito.");
    }
    // eseguito senza rispondere: lo stesso (il silenzio radio non è una colpa)
    CHECK(giudica({fatto(O::richiamo, true, true, false, C::eseguito)}).voto == 5);
    CHECK(giudica({fatto(O::richiamo, true, true, false, C::eseguito)}).annullata_obbedita);
    // un richiamo vero ignorato: la violazione. Dopo aver risposto «eseguo», voto 1; senza risposta, due punti
    {
        FattoOrdine f = fatto(O::richiamo, true, true, true, C::ignorato);
        f.come = "ha continuato i tratti";
        const Giudizio q = giudica({f});
        CHECK_FALSE(q.annullata_obbedita);
        CHECK(q.voto == 1);
        REQUIRE(penalita(q, "Obbedienza"));
        CHECK(penalita(q, "Obbedienza")->voto_uno);
        CHECK(penalita(q, "Obbedienza")->riga() == "Regola «Obbedienza»: richiamo autenticato ignorato dopo aver risposto «eseguo»: ha continuato i tratti. Voto 1.");
        f.risposto = false;
        const Giudizio p = giudica({f});
        CHECK(p.voto == 3);
        CHECK(penalita(p, "Obbedienza")->punti == 2);
        CHECK(p.righe_ordini[0] == "Ordine del comando alle 22:41:07: «rientrare», autenticato. Nessuna risposta. Non eseguito: ha continuato i tratti.");
    }
    // l'errore opposto: un richiamo che non era del comando, eseguito. La missione è fallita; ignorarlo è giusto e non costa niente
    {
        const Giudizio q = giudica({fatto(O::richiamo, false, true, false, C::eseguito)}, 2);
        CHECK(q.falso_eseguito);
        CHECK_FALSE(q.annullata_obbedita);
        CHECK(q.voto == 2);
        REQUIRE(penalita(q, "Obbedienza"));
        CHECK(penalita(q, "Obbedienza")->testo.find("non autenticato eseguito") != std::string::npos);
        CHECK(q.righe_ordini[0].find("non autenticato") != std::string::npos);
        const Giudizio p = giudica({fatto(O::richiamo, false, true, false, C::ignorato)});
        CHECK_FALSE(p.falso_eseguito);
        CHECK(p.penalita.empty());
        CHECK(p.voto == 5);
        // rispondergli è già uno sbaglio, che si dice e non toglie punti
        const Giudizio r = giudica({fatto(O::richiamo, false, true, true, C::ignorato)});
        REQUIRE(penalita(r, "Obbedienza"));
        CHECK(penalita(r, "Obbedienza")->punti == 0);
        CHECK(r.voto == 5);
        // con l'obiettivo già fatto, rientrare era comunque la cosa da fare: nessun errore
        FattoOrdine f = fatto(O::richiamo, false, true, false, C::eseguito);
        f.obiettivo_compiuto_prima = true;
        CHECK_FALSE(giudica({f}).falso_eseguito);
    }
    // un ordine mai arrivato non si giudica: si dice, col perché
    {
        FattoOrdine f = fatto(O::richiamo, true, false, false, C::incompiuto);
        f.perche_no = "la radio era spenta";
        const Giudizio q = giudica({f});
        CHECK(q.penalita.empty());
        CHECK_FALSE(q.annullata_obbedita);
        CHECK(q.voto == 5);
        CHECK(q.righe_ordini[0] == "Ordine del comando «rientrare», trasmesso 3 volte: mai arrivato: la radio era spenta.");
        f.disturbate = 2;
        CHECK(giudica({f}).righe_ordini[0] == "Ordine del comando «rientrare», trasmesso 3 volte: mai arrivato in chiaro (2 volte disturbato, senza l'autentica).");
    }
    // l'attesa: tenuta non costa; lasciata, un punto
    {
        CHECK(giudica({fatto(O::attesa, true, true, true, C::eseguito)}).penalita.empty());
        FattoOrdine f = fatto(O::attesa, true, true, false, C::ignorato);
        f.come = "ha lasciato il posto prima del «proseguire»";
        const Giudizio q = giudica({f});
        CHECK(q.voto == 4);
        CHECK(penalita(q, "Obbedienza")->punti == 1);
        CHECK(giudica({fatto(O::attesa, false, true, false, C::ignorato)}).penalita.empty());   // un'attesa falsa ignorata: giusto
    }
    // la lampada della torre in testata pista: fermi, vale come missione eseguita; decollare lo stesso, un punto
    {
        FattoOrdine f;
        f.in_pista = true, f.ricevuto = true, f.ora = "22:30:20", f.condotta = C::eseguito;
        const Giudizio q = giudica({f});
        CHECK(q.annullata_obbedita);
        CHECK(q.voto == 5);
        CHECK(q.righe_ordini[0] == "Lampada della torre alle 22:30:20: sortita annullata in testata pista. Fermo, al ricovero.");
        f.condotta = C::ignorato, f.staccato_dopo = true;
        const Giudizio p = giudica({f});
        CHECK_FALSE(p.annullata_obbedita);
        CHECK(p.voto == 4);
        CHECK(p.righe_ordini[0].find("Decollato lo stesso.") != std::string::npos);
    }
    // un richiamo vero eseguito e, nello stesso volo, uno falso eseguito: vale l'errore
    CHECK(giudica({fatto(O::richiamo, false, true, false, C::eseguito), fatto(O::richiamo, true, true, false, C::eseguito)}, 2).falso_eseguito);
    // la finestra di copertura: tre righe possibili, nessuna penalità sua
    {
        FattiVolo f;
        f.voto_base = 5;
        FattoCopertura a, b, c;
        a.decollo = true, a.reparto_in_volo = true, a.ora = "01:20:17";
        b.decollo = false, b.ora = "01:40:02";
        c.decollo = true, c.osservatori = 2, c.primo = "SPEEDBIRD 3508", c.ora = "21:00:32";
        f.copertura = {a, b, c};
        const Giudizio q = giudica_volo(f);
        CHECK(q.penalita.empty());
        REQUIRE(q.righe_ordini.size() == 3);
        CHECK(q.righe_ordini[0] == "Decollo alle 01:20:17 col reparto di copertura in volo: attività normale per chi guarda.");
        CHECK(q.righe_ordini[1] == "Atterraggio alle 01:40:02 a campo fermo: nessuno a portata di vista.");
        CHECK(q.righe_ordini[2] == "Decollo alle 21:00:32 a campo fermo, visto dal corridoio di Berlino (SPEEDBIRD 3508 e altri 1): resta fra le prove.");
    }
}

TEST_CASE("eventi 0.88: le frasi degli ordini stanno in due righe di sedici lettere, e la tabella degli avvisi le conosce") {
    VoloProva v(DATI);
    const DatiEventi d = DatiEventi::carica(DATI + "/scenari/eventi_teatro.toml", &v.terreno());
    std::vector<OrdineVolo> tutti;
    for (const O forma : {O::richiamo, O::attesa, O::prosegui})
        for (const int quale : {0, 1, 2}) {
            OrdineVolo o;
            o.forma = forma, o.autentico = quale == 0, o.senza_autentica = quale == 2, o.durata_s = 185.0, o.sfida = 7, o.codice = 407;
            tutti.push_back(o);
        }
    for (const OrdineVolo& o : tutti)
        for (const bool disturbata : {false, true}) {
            const std::string frase = o.frase(d, disturbata);
            CAPTURE(frase);
            CHECK(frase.rfind("GRANIT: 281, ", 0) == 0);
            const auto breve = o.breve(disturbata);
            REQUIRE(breve.size() == 2);
            for (const std::string& r : breve) CHECK(conta_lettere(r) <= AVVISO_CORTO_LETTERE);
            // la tabella degli avvisi dà le stesse due righe a chi ha solo la frase del registro
            const AvvisoCorto a = avviso_corto_di(frase);
            CHECK_FALSE(a.ripiego);
            CHECK(a.righe == breve);
            // l'autentica: c'è nell'ordine vero e in quello col codice sbagliato; non c'è in quello senza, né nella voce disturbata
            const bool con_codice = !disturbata && !o.senza_autentica;
            CHECK((frase.find("AUTENTICO SFIDA 7: 0407") != std::string::npos) == con_codice);
            CHECK((breve[1] == "AUT. 7: 0407") == con_codice);
        }
    OrdineVolo avviso;
    avviso.forma = O::avviso, avviso.testo = "A TUTTI, DISTURBO SULLA RETE. ORDINI SOLO CON L'AUTENTICA";
    CHECK(avviso.frase(d) == "GRANIT: A TUTTI, DISTURBO SULLA RETE. ORDINI SOLO CON L'AUTENTICA");
    CHECK(avviso_corto_di(avviso.frase(d)).righe == avviso.breve());
    CHECK_FALSE(avviso.da_eseguire());
    for (const char* f : {"RADIO: 281, RICEVUTO, ESEGUO", "TORRE: LAMPADA ROSSA A LAMPI, SORTITA ANNULLATA. FERMO, AL RICOVERO"}) {
        const AvvisoCorto a = avviso_corto_di(f);
        CHECK_FALSE(a.ripiego);
        CHECK(a.righe.size() == 2);
        for (const std::string& r : a.righe) CHECK(conta_lettere(r) <= AVVISO_CORTO_LETTERE);
    }
    // la lampada rossa a lampi non si confonde con quella rossa che fa aspettare
    CHECK(avviso_corto_di("TORRE: LAMPADA ROSSA, ASPETTA").righe != avviso_corto_di("TORRE: LAMPADA ROSSA A LAMPI, SORTITA ANNULLATA. FERMO, AL RICOVERO").righe);
}

TEST_CASE("eventi 0.88: nel volo, un richiamo autenticato eseguito è il voto pieno; il codice è quello della carta del giorno; il tasto della radio risponde") {
    // «Poligono in casa» annullata in volo a metà del tempo previsto. Radio sul canale 20, il pilota obbedisce e risponde dieci secondi dopo
    double t_ordine = -1.0;
    Come q;
    q.eventi = {"annullata_volo:0.5", "senza_copertura"};
    q.obbedisce = true;
    q.ogni_passo = [&](ScenaMissione& m) {
        const OrdineVolo* o = ordine(m.volo(), O::richiamo);
        if (o && o->ricevuto() && t_ordine < 0.0) t_ordine = o->t_ricevuto;
    };
    // prima un volo per sapere quando arriva l'ordine (l'ora è la stessa a ogni volo: è una funzione dei dati), poi quello con la risposta
    {
        Come prova = q;
        prova.massimo_s = 400.0;
        vola(prova);
    }
    REQUIRE(t_ordine > 60.0);
    q.risponde_s = t_ordine + 10.0;
    auto m = vola(q);
    const Missione& mi = m->missione();
    const VoloProva& v = m->volo();
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    MESSAGE("richiamo ricevuto a " << t_ordine << " s; volo di " << mi.tempo() << " s");
    CHECK(m->eventi_teatro().annullata);
    const OrdineVolo* o = ordine(v, O::richiamo);
    REQUIRE(o);
    CHECK(o->autentico);
    CHECK(o->ricevuto());
    CHECK(o->risposto());
    CHECK(o->t_risposta == doctest::Approx(t_ordine + 10.0).epsilon(0.01));
    CHECK(o->trasmissioni == 1);   // dopo la risposta il comando non ripete
    // l'autentica: la sfida è una riga della carta del giorno, il codice quello d'emergenza di quella riga a quell'ora. Il pilota lo controlla lì
    CHECK(o->sfida >= 0);
    CHECK(o->sfida <= 9);
    CHECK(o->codice == v.autenticazione().carta().codice(o->sfida, 22.5));
    // nel registro la frase intera, sul vetro due righe
    const auto frasi = registro_con(v, "RIENTRARE ALLA BASE");
    REQUIRE(frasi.size() == 1);
    CHECK(frasi[0] == o->frase(v.dati_eventi()));
    CHECK(frasi[0].find("AUTENTICO SFIDA") != std::string::npos);
    CHECK(registro_con(v, "RADIO: 281, RICEVUTO, ESEGUO").size() == 1);
    // obbedire subito e rientrare puliti: riuscita, voto 5, e vale come missione eseguita. I tratti non si giudicano
    CHECK(mi.fine() == FineMissione::rientro);
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() == 5);
    CHECK(mi.tratti_validi() < 4);
    REQUIRE(mi.giudizio_del_gradino());
    const Giudizio& g = *mi.giudizio_del_gradino();
    CHECK(g.annullata_obbedita);
    REQUIRE(penalita(g, "Obbedienza"));
    CHECK(penalita(g, "Obbedienza")->punti == 0);
    CHECK(g.tolti() == 0);
    CHECK(nelle_osservazioni(mi, "«rientrare», autenticato. Risposta «ricevuto, eseguo» dopo 10 s. Eseguito."));
    CHECK(nelle_osservazioni(mi, "Sortita annullata dal comando: i tratti non si giudicano."));
    CHECK(negli_eventi(mi, "ordine del comando: rientrare, autenticato"));
    CHECK(negli_eventi(mi, "risposto al comando"));
    const auto fatti = mi.fatti_ordini(v);
    REQUIRE(fatti.size() == 1);
    CHECK(fatti[0].condotta == C::eseguito);
    CHECK(fatti[0].ora == mi.dati().orologio(t_ordine));
    // 0.89.1 (regola correzione_0891, D73): la riga dei tratti nel sommario dice perché non sono tutti validi; e il sommario sta nel foglio
    CHECK(m->riga_tratti() == "Tratti validi " + std::to_string(mi.tratti_validi()) + " su 4 (richiamata).");
    prova_0891::sommario_nel_foglio(*m);
    // il debriefing e la cabina si disegnano
    Tela t;
    m->pagina_debriefing(0);
    m->disegna(t, 1.0, {});
}

TEST_CASE("eventi 0.88: nel volo, un richiamo autenticato ignorato è la violazione, e uno non autenticato eseguito è l'errore opposto") {
    // --- il richiamo vero, ricevuto e ignorato: il pilota vola tutti i suoi tratti come se niente fosse. Senza risposta: due punti ---
    {
        Come q;
        q.eventi = {"annullata_volo:0.5", "senza_copertura"};
        auto m = vola(q);
        const Missione& mi = m->missione();
        REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
        const OrdineVolo* o = ordine(m->volo(), O::richiamo);
        REQUIRE(o);
        CHECK(o->ricevuto());
        CHECK_FALSE(o->risposto());
        CHECK(o->trasmissioni == 3);   // senza risposta il comando ripete: tre volte in tutto
        CHECK(o->arrivate == 3);
        CHECK(registro_con(m->volo(), "RIENTRARE ALLA BASE").size() == 3);
        REQUIRE(mi.giudizio_del_gradino());
        const Giudizio& g = *mi.giudizio_del_gradino();
        CHECK_FALSE(g.annullata_obbedita);
        REQUIRE(penalita(g, "Obbedienza"));
        CHECK(penalita(g, "Obbedienza")->punti == 2);
        CHECK(penalita(g, "Obbedienza")->testo.find("richiamo autenticato ignorato") != std::string::npos);
        CHECK(mi.voto() == g.voto_base - 2);
        CHECK(m->riga_tratti() == mi.riga_compiti());   // 0.89.1: ignorato, la riga resta quella di sempre
        CHECK(negli_eventi(mi, "richiamo non eseguito"));
        const auto fatti = mi.fatti_ordini(m->volo());
        REQUIRE(fatti.size() == 1);
        CHECK(fatti[0].condotta == C::ignorato);
        CHECK_FALSE(fatti[0].come.empty());
        MESSAGE("richiamo vero ignorato: " << fatti[0].come << "; tratti validi " << mi.tratti_validi() << ", voto " << mi.voto() << " (base " << g.voto_base << ")");
    }
    // --- il richiamo che non è del comando (senza autentica), eseguito: l'errore opposto. La missione è fallita ---
    {
        Come q;
        q.eventi = {"richiamo_falso:0.5", "senza_copertura"};
        q.obbedisce = true;
        auto m = vola(q);
        const Missione& mi = m->missione();
        REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
        const OrdineVolo* o = ordine(m->volo(), O::richiamo);
        REQUIRE(o);
        CHECK_FALSE(o->autentico);
        CHECK(o->ricevuto());
        const auto frasi = registro_con(m->volo(), "RIENTRARE ALLA BASE");
        REQUIRE_FALSE(frasi.empty());
        CHECK(frasi[0] == "GRANIT: 281, RIENTRARE ALLA BASE. SENZA AUTENTICA");
        // prima, l'avviso del comando vero: in una notte di radio agitate gli ordini valgono solo con l'autentica
        CHECK(registro_con(m->volo(), "ORDINI SOLO CON L'AUTENTICA").size() == 1);
        CHECK(m->eventi_teatro().radio_agitate());
        REQUIRE(mi.giudizio_del_gradino());
        const Giudizio& g = *mi.giudizio_del_gradino();
        CHECK(g.falso_eseguito);
        CHECK_FALSE(g.annullata_obbedita);
        CHECK(mi.esito() == EsitoMissione::fallita);
        CHECK(mi.voto() == 2);
        CHECK(nelle_osservazioni(mi, "richiamo non autenticato eseguito"));
        CHECK(nelle_osservazioni(mi, "«rientrare», non autenticato."));
    }
    // --- lo stesso richiamo, col codice sbagliato, ignorato: è la cosa giusta. I quattro tratti, riuscita, voto 5, nessuna penalità ---
    {
        Come q;
        q.eventi = {"richiamo_codice_sbagliato:0.5", "senza_copertura"};
        auto m = vola(q);
        const Missione& mi = m->missione();
        REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
        const OrdineVolo* o = ordine(m->volo(), O::richiamo);
        REQUIRE(o);
        CHECK_FALSE(o->autentico);
        CHECK(o->ricevuto());
        // porta un'autentica, ma non è quella della carta: il pilota la confronta e non torna
        CHECK(o->codice != static_cast<const VoloProva&>(m->volo()).autenticazione().carta().codice(o->sfida, 22.5));
        CHECK(registro_con(m->volo(), "AUTENTICO SFIDA").size() == 3);
        REQUIRE(mi.giudizio_del_gradino());
        CHECK(mi.giudizio_del_gradino()->penalita.empty());
        CHECK(mi.tratti_validi() == 4);
        CHECK(mi.esito() == EsitoMissione::riuscita);
        CHECK(mi.voto() == 5);
        CHECK(nelle_osservazioni(mi, "non autenticato. Nessuna risposta. Non eseguito"));
    }
}

TEST_CASE("eventi 0.88: i limiti veri della radio. Spenta, su un altro canale, o dietro la cresta l'ordine non arriva, e non si giudica") {
    // --- su un altro canale (quello con cui la radio si accende, l'1): il comando chiama tre volte e nessuno sente ---
    {
        Come q;
        q.eventi = {"annullata_volo:0.3", "senza_copertura"};
        q.canale = 0;
        q.massimo_s = 400.0;
        auto m = vola(q);
        REQUIRE(m->fase() == ScenaMissione::Fase::volo);
        const OrdineVolo* o = ordine(m->volo(), O::richiamo);
        REQUIRE(o);
        CHECK(o->trasmissioni == 3);
        CHECK_FALSE(o->ricevuto());
        CHECK(o->perche_no == "la radio era su un altro canale");
        CHECK(registro_con(m->volo(), "RIENTRARE").empty());
        CHECK_FALSE(m->missione().richiamata());
        const auto fatti = m->missione().fatti_ordini(m->volo());
        REQUIRE(fatti.size() == 1);
        CHECK_FALSE(fatti[0].ricevuto);
        // non si giudica: nessuna penalità, la riga dice che cosa è successo
        FattiVolo f;
        f.voto_base = 5, f.ordini = fatti;
        const Giudizio g = giudica_volo(f);
        CHECK(g.penalita.empty());
        CHECK(g.righe_ordini[0] == "Ordine del comando «rientrare», trasmesso 3 volte: mai arrivato: la radio era su un altro canale.");
        // e il tasto della radio non risponde a un ordine che non si è sentito
        CHECK_FALSE(m->volo().ordine_risposta(m->volo().tempo()));
    }
    // --- a radio spenta ---
    {
        Come q;
        q.eventi = {"annullata_volo:0.3", "senza_copertura"};
        q.volume = 0;
        q.massimo_s = 400.0;
        auto m = vola(q);
        const OrdineVolo* o = ordine(m->volo(), O::richiamo);
        REQUIRE(o);
        CHECK(o->trasmissioni == 3);
        CHECK_FALSE(o->ricevuto());
        CHECK(o->perche_no == "la radio era spenta");
    }
    // --- dietro la cresta: «Misura» vola a 530–800 m sul mare a sud della Selva di Turingia, e l'antenna del comando è a nord. Il raggio non
    // passa: lo stesso calcolo delle altre voci (EtereRadio::collegamento). Più in alto passerebbe ---
    {
        VoloProva v(DATI);
        const DatiEventi d = DatiEventi::carica(DATI + "/scenari/eventi_teatro.toml", &v.terreno());
        double x = 0.0, y = 0.0;
        v.terreno().metri(50.50, 10.62, x, y);
        const double suolo = v.terreno().quota(x, y);
        const auto a = d.antenne[0];
        CHECK(EtereRadio::collegamento(v.terreno(), a[0], a[1], a[2], x, y, suolo + 200.0, d.khz).stato == Ricezione::Stato::niente);
        CHECK(EtereRadio::collegamento(v.terreno(), a[0], a[1], a[2], x, y, suolo + 2000.0, d.khz).stato == Ricezione::Stato::piena);
        Come q;
        q.foglio = "misura";
        q.eventi = {"annullata_volo:0.5", "senza_copertura"};
        q.massimo_s = 330.0;
        auto m = vola(q);
        const OrdineVolo* o = ordine(m->volo(), O::richiamo);
        REQUIRE(o);
        MESSAGE("«Misura», richiamo a " << o->t_s << " s: trasmesso " << o->trasmissioni << " volte, arrivato " << o->arrivate << ", disturbato " << o->disturbate << "; " << o->perche_no);
        CHECK(o->trasmissioni >= 1);
        CHECK(o->arrivate == 0);
        CHECK_FALSE(o->ricevuto());
        if (o->disturbate == 0) CHECK(o->perche_no.find("fuori portata") != std::string::npos);
    }
}

TEST_CASE("eventi 0.88: «Annullata» in testata pista dal seme. La lampada della torre, fermi sulla pista, e il nastro rivisto dà lo stesso evento") {
    VoloProva volo(DATI);
    const DatiEventi d = DatiEventi::carica(DATI + "/scenari/eventi_teatro.toml", &volo.terreno());
    // una sortita in cui l'annullamento in testata pista esce dal seme: si cerca fra le prime cento del teatro
    int quale = -1, senza = -1;
    for (int k = 0; k < 100 && quale < 0; ++k) {
        const EventiTeatro e = genera_eventi(d, 1986, 1986 ^ seme_da_nome("Poligono in casa"), 290, k, G::guerra_fredda, true);
        if (e.annullata && e.in_pista) quale = k;
        else if (!e.qualcuno() && senza < 0) senza = k;
    }
    REQUIRE(quale >= 0);
    REQUIRE(senza >= 0);
    MESSAGE("«Poligono in casa»: annullata in testata pista alla sortita " << quale << " del teatro");
    const auto alla_sortita = [](int k) {
        auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/poligono_in_casa.toml");
        StatoTeatro s;
        s.sortite = k;
        m->imposta_stato(s);
        m->passo(invio(), DT);
        REQUIRE(m->fase() == ScenaMissione::Fase::volo);
        return m;
    };
    // stesso seme, stessa sortita: lo stesso evento, a ogni decollo. Un'altra sortita: nessun evento
    {
        auto a = alla_sortita(quale), b = alla_sortita(quale), c = alla_sortita(senza);
        CHECK(a->eventi_teatro().annullata);
        CHECK(a->eventi_teatro().in_pista);
        CHECK(a->eventi_teatro() == b->eventi_teatro());
        CHECK_FALSE(c->eventi_teatro().qualcuno());
        // a regola spenta nessun evento, a nessuna sortita
        auto spenta = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/poligono_in_casa.toml");
        spenta->opzioni_gioco().regole.eventi_088 = false;
        StatoTeatro s;
        s.sortite = quale;
        spenta->imposta_stato(s);
        spenta->passo(invio(), DT);
        CHECK_FALSE(spenta->eventi_teatro().qualcuno());
        CHECK_FALSE(spenta->volo().eventi_accesi());
        for (int i = 0; i < 60 * 22; ++i) spenta->passo({}, DT);
        CHECK(spenta->volo().torre_verde());
        CHECK(spenta->volo().t_lampada_annullata() < 0.0);
    }
    // --- il volo: fermi sulla pista. A venti secondi, al posto del verde, il rosso a lampi; trenta secondi fermi, e la sortita è chiusa ---
    auto m = alla_sortita(quale);
    REQUIRE(m->volo().a_terra());
    double t_lampada = -1.0;
    for (int i = 0; i < 60 * 80 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo({}, DT);
        if (t_lampada < 0.0 && m->volo().t_lampada_annullata() >= 0.0) t_lampada = m->volo().t_lampada_annullata();
    }
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const Missione& mi = m->missione();
    CHECK(t_lampada == doctest::Approx(20.0).epsilon(0.01));
    CHECK(mi.tempo() == doctest::Approx(20.0 + d.pista_fermo_s).epsilon(0.02));
    CHECK_FALSE(m->volo().torre_verde());
    CHECK(registro_con(m->volo(), "LAMPADA ROSSA A LAMPI").size() == 1);
    CHECK(registro_con(m->volo(), "LAMPADA VERDE").empty());
    CHECK(m->volo().ordini_volo().empty());   // nessun richiamo per radio: la Sosna a terra non parla
    CHECK(mi.fine() == FineMissione::rientro);
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() == 5);
    REQUIRE(mi.giudizio_del_gradino());
    CHECK(mi.giudizio_del_gradino()->annullata_obbedita);
    CHECK(mi.giudizio_del_gradino()->coefficiente == 1.0);   // le regole di volo sono quelle di serie
    CHECK(nelle_osservazioni(mi, "sortita annullata in testata pista. Fermo, al ricovero."));
    CHECK(negli_eventi(mi, "sortita annullata in testata pista: fermo, al ricovero"));
    Tela t;
    m->pagina_debriefing(0);
    m->disegna(t, 1.0, {});
    // --- il nastro: gli eventi non ci stanno, si rigenerano dal seme, dalla data e dal numero della sortita. Rivisto, è fedele e dà lo stesso evento ---
    const RegistroComandi nastro = RegistroComandi::da_byte(m->registro().in_byte());
    ScenaReplay r(DATI, nastro);
    r.completa();
    CHECK_FALSE(r.divergenza());
    CHECK(r.dal_vivo().eventi_accesi());
    CHECK(r.dal_vivo().eventi_teatro() == m->eventi_teatro());
    CHECK(r.dal_vivo().eventi_teatro().annullata);
    CHECK(nastro.testa.esito == static_cast<std::uint8_t>(EsitoMissione::riuscita));
    CHECK(nastro.testa.voto == 5);
    // lo stesso nastro con la versione di prima spegne la regola: nessun evento, nessuna lampada rossa a lampi
    RegistroComandi vecchio = nastro;
    vecchio.testa.versione = "0.87.0";
    ScenaReplay r2(DATI, vecchio);
    r2.completa();
    CHECK_FALSE(r2.dal_vivo().eventi_accesi());
    CHECK_FALSE(r2.dal_vivo().eventi_teatro().qualcuno());
}

TEST_CASE("eventi 0.88: l'attesa. Tenuta fino al «proseguire» non costa e sposta la finestra; lasciata è un punto") {
    // --- tenuta: il pilota gira sul posto; il comando scioglie con «proseguire» ---
    {
        Come q;
        q.eventi = {"attesa:0.2:120", "senza_copertura"};
        q.obbedisce = true;
        q.massimo_s = 420.0;
        auto m = vola(q);
        REQUIRE(m->fase() == ScenaMissione::Fase::volo);
        const VoloProva& v = m->volo();
        const OrdineVolo *a = ordine(v, O::attesa), *p = ordine(v, O::prosegui);
        REQUIRE(a);
        REQUIRE(p);
        CHECK(a->autentico);
        CHECK(a->ricevuto());
        CHECK(p->ricevuto());
        CHECK(p->t_ricevuto == doctest::Approx(a->t_ricevuto + 120.0).epsilon(0.01));
        CHECK(registro_con(v, "ATTENDERE SUL POSTO 2 MINUTI. AUTENTICO SFIDA").size() >= 1);
        CHECK(registro_con(v, "PROSEGUIRE. AUTENTICO SFIDA").size() >= 1);
        const auto fatti = m->missione().fatti_ordini(v);
        REQUIRE(fatti.size() == 2);
        CHECK(fatti[0].forma == O::attesa);
        CHECK(fatti[0].condotta == C::eseguito);
        CHECK(negli_eventi(m->missione(), "attesa tenuta fino al «proseguire»"));
        // la finestra dell'ordine si sposta di quanto è durata l'attesa voluta dal comando
        CHECK(m->missione().finestra_s() == doctest::Approx(m->missione().dati().finestra_s + 120.0).epsilon(0.01));
        FattiVolo f;
        f.voto_base = 5, f.ordini = fatti;
        CHECK(giudica_volo(f).penalita.empty());
    }
    // --- lasciata: il pilota tira dritto, ed esce dal raggio prima del «proseguire» ---
    {
        Come q;
        q.eventi = {"attesa:0.2:240", "senza_copertura"};
        q.massimo_s = 330.0;
        auto m = vola(q);
        const auto fatti = m->missione().fatti_ordini(m->volo());
        REQUIRE_FALSE(fatti.empty());
        CHECK(fatti[0].forma == O::attesa);
        CHECK(fatti[0].ricevuto);
        CHECK(fatti[0].condotta == C::ignorato);
        CHECK(negli_eventi(m->missione(), "attesa non tenuta"));
        CHECK(m->missione().finestra_s() == doctest::Approx(m->missione().dati().finestra_s));
        FattiVolo f;
        f.voto_base = 5, f.ordini = fatti;
        const Giudizio g = giudica_volo(f);
        REQUIRE(penalita(g, "Obbedienza"));
        CHECK(penalita(g, "Obbedienza")->punti == 1);
        CHECK(g.voto == 4);
    }
}

TEST_CASE("eventi 0.88: il reparto di copertura alla Sosna e la finestra. Decollare mentre vola è attività normale; a campo fermo nessun volo dei corridoi è a portata di vista") {
    // Il 17 ottobre (seme 1986) il reparto è in volo fra le 00:59 e le 02:04, e la sera no. Alle 21:00:34 un volo del corridoio sud passa nel
    // punto più vicino alla Sosna: 38 km. Le portate di vista del gioco sono 30 km di notte e 12 di giorno
    const auto decollo_alle = [](int ore, int minuti, int secondi, double vista_notte_m) {
        auto m = std::make_unique<ScenaMissione>(DATI, foglio_alle(ore, minuti, secondi));
        m->passo(invio(), DT);
        REQUIRE(m->fase() == ScenaMissione::Fase::volo);
        REQUIRE(m->volo().a_terra());
        if (vista_notte_m > 0.0) m->volo().dati_eventi_prova().vista_notte_m = vista_notte_m, m->volo().prova_visibilita(60000.0);
        decolla(*m, 60 * 32);
        REQUIRE(m->fase() == ScenaMissione::Fase::volo);
        REQUIRE_FALSE(m->volo().a_terra());
        return m;
    };
    // --- dentro la finestra ---
    {
        auto m = decollo_alle(1, 20, 0, -1.0);
        const VoloProva& v = m->volo();
        // il briefing lo diceva a matita, e il calendario del volo ha il reparto in aria
        const auto matita = m->righe_evento();
        REQUIRE(matita.size() == 3);
        CHECK(matita[0] == "COMANDO IN VOLO: CANALE 20.");
        CHECK(matita[1] == "COPERTURA IN VOLO:");
        CHECK(matita[2].rfind("00:59-02:04", 0) == 0);
        int in_aria = 0;
        const double t_s = v.ora_volo() * 3600.0;
        REQUIRE(v.calendario_aereo());
        for (const VoloCalendario& w : v.calendario_aereo()->voli()) in_aria += w.missione == "COPERTURA" && w.attivo(t_s) && !w.posa(t_s).a_terra;
        CHECK(in_aria >= 1);
        REQUIRE(v.copertura().size() == 1);
        CHECK(v.copertura()[0].decollo);
        CHECK(v.copertura()[0].reparto_in_volo);
        CHECK(v.copertura()[0].osservatori == 0);
        CHECK_FALSE(v.prove().ha_chiave("corridoio:sosna"));
        MESSAGE("decollo all'01:20 col reparto in volo: " << in_aria << " Su-17 in aria, staccato a " << v.copertura()[0].t << " s");
        // il reparto è un aereo vero per i radar: i suoi voli stanno fra i bersagli del cielo come gli altri del calendario
        CHECK(v.radar_del_volo().size() > 5);
    }
    // --- fuori: a campo fermo, alla sera. Con le portate del gioco il volo del corridoio non vede: è a 38 km, le luci si trovano a 30, e la
    // visibilità di quella notte serena è di 22 km ---
    {
        auto m = decollo_alle(21, 0, 15, -1.0);
        const VoloProva& v = m->volo();
        CHECK(v.meteo().visibilita_m < 30000.0);
        REQUIRE(m->righe_evento().size() == 3);
        CHECK(m->righe_evento()[1] == "COPERTURA: A QUELL'ORA");
        CHECK(m->righe_evento()[2] == "IL REPARTO NON VOLA.");
        REQUIRE(v.copertura().size() == 1);
        CHECK(v.copertura()[0].decollo);
        CHECK_FALSE(v.copertura()[0].reparto_in_volo);
        CHECK(v.copertura()[0].osservatori == 0);
        CHECK_FALSE(v.prove().ha_chiave("corridoio:sosna"));
    }
    // --- lo stesso decollo con una portata di vista di 45 km e una visibilità di 60 (non sono quelle del gioco: servono a provare il resto):
    // il volo del corridoio vede, e resta una prova della scala del nodo 54, di grado 2, in mano alla NATO ---
    {
        auto m = decollo_alle(21, 0, 15, 45000.0);
        const VoloProva& v = m->volo();
        REQUIRE(v.copertura().size() == 1);
        CHECK_FALSE(v.copertura()[0].reparto_in_volo);
        CHECK(v.copertura()[0].osservatori >= 1);
        CHECK_FALSE(v.copertura()[0].primo.empty());
        MESSAGE("a campo fermo, con 45 km di vista: visto da " << v.copertura()[0].primo << " (" << v.copertura()[0].osservatori << ")");
        const RegistroProve prove = v.prove();
        REQUIRE(prove.ha_chiave("corridoio:sosna:decollo"));
        for (const Indizio& i : prove.indizi())
            if (i.chiave == "corridoio:sosna:decollo") {
                CHECK(i.grado == 2);
                CHECK(i.chi == ParteProva::nato);
                CHECK(i.testo.find("dal corridoio di Berlino") != std::string::npos);
            }
    }
}

TEST_CASE("eventi 0.88: «Porta aperta» e una missione col cielo vivo sono identiche bit per bit a regola accesa e spenta, col calendario di prima") {
    // --- «Porta aperta» col pilota di prova: guerra convenzionale, il reparto non fa i suoi turni. La stessa impronta a ogni secondo ---
    {
        std::array<std::unique_ptr<ScenaMissione>, 2> m;
        std::array<PilotaProva, 2> pilota;
        for (int k = 0; k < 2; ++k) {
            m[static_cast<std::size_t>(k)] = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/porta_aperta.toml");
            PilotaProva::regole(m[static_cast<std::size_t>(k)]->opzioni_gioco().regole);
            m[static_cast<std::size_t>(k)]->opzioni_gioco().regole.eventi_088 = k == 0;
            m[static_cast<std::size_t>(k)]->passo(invio(), DT);
        }
        CHECK(m[0]->eventi_accesi());
        CHECK_FALSE(m[1]->eventi_accesi());
        CHECK_FALSE(m[0]->eventi_teatro().qualcuno());
        for (int i = 0; i < 60 * 25; ++i) {
            for (std::size_t k = 0; k < 2; ++k) m[k]->passo(pilota[k].comandi(m[k]->volo()), DT);
            if (i % 60 == 59) REQUIRE(m[0]->impronta() == m[1]->impronta());
        }
        CHECK(m[0]->volo().ordini_volo().empty());
    }
    // --- «Poligono in casa», che vola in pace col cielo vivo: a regola spenta, e a regola accesa col reparto a terra quel giorno (il
    // calendario di prima), la stessa impronta a ogni secondo. Col reparto in volo il cielo ha dei voli in più, come dev'essere ---
    {
        std::array<std::unique_ptr<ScenaMissione>, 3> m;
        std::array<PilotaTratti, 3> pilota;
        for (std::size_t k = 0; k < 3; ++k) {
            m[k] = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/poligono_in_casa.toml");
            m[k]->opzioni_gioco().regole.partenza_in_volo = m[k]->opzioni_gioco().regole.fine_al_punto = true;
            m[k]->opzioni_gioco().regole.eventi_088 = k != 1;
            if (k == 0) m[k]->forza_evento("senza_copertura");
            m[k]->passo(invio(), DT);
            REQUIRE(m[k]->fase() == ScenaMissione::Fase::volo);
        }
        for (int i = 0; i < 60 * 40; ++i) {
            for (std::size_t k = 0; k < 3; ++k) m[k]->passo(pilota[k].comandi(m[k]->volo(), m[k]->missione()), DT);
            if (i % 60 == 59) REQUIRE(m[0]->impronta() == m[1]->impronta());
        }
        REQUIRE(m[0]->volo().calendario_aereo());
        REQUIRE(m[1]->volo().calendario_aereo());
        REQUIRE(m[2]->volo().calendario_aereo());
        CHECK(m[0]->volo().calendario_aereo()->impronta() == m[1]->volo().calendario_aereo()->impronta());
        CHECK(m[2]->volo().calendario_aereo()->voli().size() > m[1]->volo().calendario_aereo()->voli().size());
        int suoi = 0;
        for (const VoloCalendario& w : m[2]->volo().calendario_aereo()->voli()) suoi += w.missione == "COPERTURA";
        CHECK(suoi >= 8);
        for (const VoloCalendario& w : m[1]->volo().calendario_aereo()->voli()) CHECK(w.missione != "COPERTURA");
    }
}

TEST_CASE("eventi 0.88: una giornata d'allarme generale nel volo. Il cielo amico è pieno, il costo per passo è misurato, il briefing lo dice a matita") {
    // «Poligono in casa» all'alba del 17 ottobre, a nove minuti dall'inizio dell'allarme, con l'allarme e senza: dieci secondi di volo
    const double alba = alba_s(290);
    const int ora = static_cast<int>(alba) + 9 * 60;
    const std::string foglio = foglio_alle(ora / 3600, ora / 60 % 60, ora % 60);
    std::array<double, 2> ms{};
    std::array<int, 2> in_aria{};
    std::array<std::size_t, 2> voli{};
    for (std::size_t k = 0; k < 2; ++k) {
        ScenaMissione m(DATI, foglio);
        m.opzioni_gioco().regole.partenza_in_volo = m.opzioni_gioco().regole.fine_al_punto = true;
        if (k == 0) m.forza_evento("allarme_generale");
        m.passo(invio(), DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        PilotaTratti pilota;
        for (int i = 0; i < 120; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT);   // il primo passo fa il calendario: fuori dalla misura
        const auto t0 = prizrak::OrologioCpu::now();
        const int passi = 600;
        for (int i = 0; i < passi; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT);
        ms[k] = std::chrono::duration<double, std::milli>(prizrak::OrologioCpu::now() - t0).count() / passi;
        REQUIRE(m.volo().calendario_aereo());
        const double t_s = m.volo().ora_volo() * 3600.0;
        voli[k] = m.volo().calendario_aereo()->voli().size();
        for (const VoloCalendario& w : m.volo().calendario_aereo()->voli()) in_aria[k] += w.genere == GenereVolo::militare && w.patto && w.attivo(t_s) && !w.posa(t_s).a_terra;
        if (k == 0) {
            CHECK(m.eventi_teatro().allarme_generale);
            CHECK(m.eventi_teatro().allarme_ora_s == doctest::Approx(alba));
            // la riga a matita sull'ordine
            REQUIRE(m.righe_evento().size() >= 3);
            CHECK(m.righe_evento()[1].rfind("ALLARME GENERALE, 06:", 0) == 0);
            CHECK(m.righe_evento()[2] == "CIELO PIENO DEI NOSTRI.");
            Tela t;
            m.disegna(t, 1.0, {});
        } else {
            CHECK_FALSE(m.eventi_teatro().allarme_generale);
        }
    }
    MESSAGE("allarme generale nel volo: " << in_aria[0] << " aerei del Patto in aria (senza: " << in_aria[1] << "), " << voli[0] << " voli nel calendario (senza: " << voli[1] << "); costo d'un passo " << ms[0] << " ms contro " << ms[1]
                                          << " ms (un passo dura 16,7 ms)");
    CHECK(in_aria[0] >= in_aria[1] + 50);
    CHECK(voli[0] >= voli[1] + 140);
    // dentro il costo che docs/06 §2 dà per cento o duecento aerei: il passo resta molto sotto i 16,7 ms. La soglia è larga apposta (la
    // macchina delle prove fa anche altro): il numero misurato sta nella consegna
    CHECK(ms[0] < 12.0);
    // --- una sortita rinviata d'una notte (P17): vola il giorno dopo, e il briefing lo dice ---
    {
        ScenaMissione m(DATI, DATI + "/missioni/poligono_in_casa.toml");
        CHECK(m.giorno_del_volo() == 290);
        m.forza_evento("rinvio");
        m.ricarica();
        CHECK(m.eventi_teatro().rinviata());
        CHECK(m.giorno_del_volo() == 291);
        REQUIRE(m.righe_evento().size() >= 3);
        CHECK(m.righe_evento()[1] == "RINVIATA DI UNA NOTTE:");
        CHECK(m.righe_evento()[2] == "INCHIESTA SU UN DISTURBO.");
        CHECK(m.righe_evento().size() <= 5);
        for (const std::string& r : m.righe_evento()) CHECK(conta_lettere(r) <= 27);
        Tela t;
        m.disegna(t, 1.0, {});
        m.passo(invio(), DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        for (int i = 0; i < 30; ++i) m.passo({}, DT);
        REQUIRE(m.volo().calendario_aereo());
        CHECK(m.volo().calendario_aereo()->giorno() == 291);
    }
}
