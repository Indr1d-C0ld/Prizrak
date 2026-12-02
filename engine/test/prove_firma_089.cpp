// Nodo 89 (regola firma_089; docs/10_progetto_missioni_traffico_conflitto.md §5.1 P12 e P18, §5.3; docs/07 §6 «Nodo 89»): la firma messa
// alla prova. Il piano spento per ordine e la prova della difesa a tre esiti («Bersaglio di controllo»), il compito «non essere visto» e
// l'aereo leggero smarrito con gli elicotteri di Nohra («Ospite a Nohra»), le prove del nodo 84 che servono qui (D61), e «Porta aperta» e
// una missione di prima identiche bit per bit a regola accesa e spenta. I voli sono veri: il pilota dei tratti dalla Sosna (o in aria, dove
// si dice), la difesa del Patto e il calendario veri. Dove un esito si ottiene solo cambiando il foglio (l'ora, la quota, un giro lungo
// sull'obiettivo), il foglio cambiato sta in una cartella temporanea e la prova lo dice.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "doctest.h"
#include "eventi_teatro.hpp"
#include "giudizio.hpp"
#include "grafica/tela.hpp"
#include <cstdlib>
#include "missione.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "pilota_tratti.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using G = Gradino;
using P = FattiVolo::EsitoProva;
constexpr int CANALE_COMANDO = 19;   // il 20 della scheda, da zero

std::string cartella() {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prove_firma_089";
    std::filesystem::create_directories(p);
    return p.string();
}

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

std::string leggi(const std::string& f) {
    std::ifstream i(f);
    std::stringstream b;
    b << i.rdbuf();
    return b.str();
}

// Un foglio del gioco con delle righe cambiate, in un file suo nella cartella temporanea
std::string foglio_cambiato(const std::string& foglio, const std::vector<std::pair<std::string, std::string>>& cambi, const std::string& nome) {
    std::string t = leggi(DATI + "/missioni/" + foglio + ".toml");
    for (const auto& [a, b] : cambi) {
        const std::size_t p = t.find(a);
        REQUIRE_MESSAGE(p != std::string::npos, a);
        t.replace(p, a.size(), b);
    }
    const std::string f = cartella() + "/" + nome + ".toml";
    std::ofstream(f) << t;
    return f;
}

struct Come {
    std::string foglio;                      // un nome del gioco, o un percorso
    std::optional<G> gradino;
    bool in_aria = false;                    // già in aria nel punto concordato, e fine all'ultimo punto
    bool obbedisce = false;
    bool non_ti_abbattono = false;
    bool regola = true;
    double massimo_s = 3600.0;
    std::function<void(ScenaMissione&, ComandiBanco&)> ogni_passo;
};

std::unique_ptr<ScenaMissione> vola(const Come& q) {
    auto m = std::make_unique<ScenaMissione>(DATI, q.foglio.find('/') == std::string::npos ? DATI + "/missioni/" + q.foglio + ".toml" : q.foglio);
    if (q.in_aria) m->opzioni_gioco().regole.partenza_in_volo = true, m->opzioni_gioco().regole.fine_al_punto = true;
    if (q.non_ti_abbattono) m->opzioni_gioco().regole.danni = 1;
    m->opzioni_gioco().regole.firma_089 = q.regola;
    if (q.gradino) m->imposta_gradino(*q.gradino);
    m->passo(invio(), DT);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    m->volo().radio_sintonia(CANALE_COMANDO);
    PilotaTratti pilota;
    pilota.obbedisce = q.obbedisce;
    const int passi = static_cast<int>(q.massimo_s * 60.0);
    for (int i = 0; i < passi && m->fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco c = pilota.comandi(m->volo(), m->missione());
        if (q.ogni_passo) q.ogni_passo(*m, c);
        m->passo(c, DT);
    }
    return m;
}

bool nel_registro(const VoloProva& v, const std::string& pezzo) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&pezzo](const auto& r) { return r.testo.find(pezzo) != std::string::npos; });
}
bool fra_i_fatti(const VoloProva& v, const std::string& s) {
    return std::any_of(v.fatti_nato().begin(), v.fatti_nato().end(), [&s](const auto& r) { return r.second.find(s) != std::string::npos; });
}
bool nelle_osservazioni(const Missione& m, const std::string& pezzo) {
    const auto o = m.osservazioni();
    return std::any_of(o.begin(), o.end(), [&pezzo](const std::string& r) { return r.find(pezzo) != std::string::npos; });
}
std::string osservazioni(const Missione& m) {
    std::string s;
    for (const auto& r : m.osservazioni()) s += "\n    " + r;
    return s;
}
const Penalita* penalita(const Giudizio& g, const std::string& regola) {
    for (const Penalita& p : g.penalita)
        if (p.regola == regola) return &p;
    return nullptr;
}
void foto(ScenaMissione& m, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_089");
    if (!c) return;
    Tela t;
    m.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", m.palette());
}
std::string racconto_prova(const VoloProva& v) {
    const VoloProva::ProvaFirma& p = v.prova_firma();
    std::string s = "prova " + std::to_string(p.t_inizio) + "–" + std::to_string(p.t_fine) + " s; tracciato " + std::to_string(p.t_tracciato) + " da";
    for (const auto& c : p.tracciato_da) s += " [" + c + "]";
    s += "; visto da vicino " + std::to_string(p.t_identificato);
    for (const auto& c : p.identificato_da) s += " [" + c + "]";
    s += "; ordine " + std::to_string(p.t_ordine) + " (" + p.ordine_chi + "); fuoco " + std::to_string(p.t_sparato);
    for (const auto& c : p.sparato_da) s += " [" + c + "]";
    s += "; parola d'ordine " + std::to_string(p.t_arreso) + " (" + p.arreso_come + ")";
    for (const auto& f : v.fatti_cielo())
        if (f.tipo == FattoCielo::Tipo::caccia && f.id_vero == 1) s += "\n    " + std::to_string(static_cast<int>(f.t)) + " s  " + f.chi + ": " + f.testo;
    return s;
}
}  // namespace

// ---------------------------------------------------------------------------------------------------------------------------------------
// L'evento «aereo leggero smarrito» nel generatore: una serie sua, che non sposta le altre; la frequenza dichiarata; mai a guerra iniziata
// ---------------------------------------------------------------------------------------------------------------------------------------
TEST_CASE("firma 0.89, il generatore: l'aereo smarrito ha la sua serie, gli eventi del nodo 88 sono gli stessi per uno stesso seme, la frequenza è quella dichiarata") {
    VoloProva v(DATI);
    const DatiEventi d = DatiEventi::carica(DATI + "/scenari/eventi_teatro.toml", &v.terreno());
    CHECK(d.p_smarrito[0] == doctest::Approx(0.003));
    CHECK(d.p_smarrito[1] == doctest::Approx(0.0015));
    CHECK(d.p_smarrito[2] == 0.0);
    CHECK(d.p_smarrito[3] == 0.0);
    REQUIRE(d.smarrito_ingressi.size() == 3u);
    // le estrazioni scritte dal nodo 88 restano queste (prove_eventi_088.cpp): il genere 4 non le tocca
    CHECK(caso_evento(1986, 290, 0, GenereEventoTeatro::annullamento, 0) == doctest::Approx(0.167122).epsilon(1e-5));
    CHECK(caso_evento(1986, 290, 0, GenereEventoTeatro::falso_allarme, 0) == doctest::Approx(0.402344).epsilon(1e-5));
    CHECK(caso_evento(1986, 290, 0, GenereEventoTeatro::allarme_generale, 0) == doctest::Approx(0.311431).epsilon(1e-5));
    {
        std::set<double> viste;
        for (const auto g : {GenereEventoTeatro::annullamento, GenereEventoTeatro::falso_allarme, GenereEventoTeatro::allarme_generale, GenereEventoTeatro::aereo_smarrito})
            for (const int k : {0, 1, 2}) viste.insert(caso_evento(1986, 290, 0, g, k));
        CHECK(viste.size() == 12u);
    }
    // con la regola accesa e spenta, gli eventi del nodo 88 sono gli stessi, estrazione per estrazione, su un lotto di semi e di giorni
    const std::uint64_t sortita = 1986 ^ seme_da_nome("Bersaglio di controllo");
    const int LOTTO = 40000;
    std::array<int, 4> smarriti{};
    int diversi = 0;
    for (int g = 0; g < 4; ++g)
        for (int n = 0; n < LOTTO; ++n) {
            const std::uint64_t seme = 1000u + static_cast<std::uint64_t>(n) * 7919u;
            const int giorno = 1 + n % 365;
            const EventiTeatro prima = genera_eventi(d, seme, seme ^ sortita, giorno, n % 50, static_cast<G>(g), true, false);
            EventiTeatro dopo = genera_eventi(d, seme, seme ^ sortita, giorno, n % 50, static_cast<G>(g), true, true);
            if (dopo.smarrito) {
                ++smarriti[static_cast<std::size_t>(g)];
                // verso sera: fra un'ora prima del tramonto e mezz'ora dopo; da uno dei tre passaggi del confine
                CHECK(dopo.smarrito_ora_s >= tramonto_s(giorno) - 3600.0 - 1.0);
                CHECK(dopo.smarrito_ora_s <= tramonto_s(giorno) + 1800.0 + 1.0);
                CHECK(dopo.smarrito_ingresso >= 0);
                CHECK(dopo.smarrito_ingresso < 3);
            }
            CHECK_FALSE(prima.smarrito);
            dopo.smarrito = false, dopo.smarrito_ora_s = 0.0, dopo.smarrito_ingresso = 0, dopo.smarrito_u = 0.0;
            diversi += !(prima == dopo);
        }
    MESSAGE("aereo smarrito su " << LOTTO << " giorni per gradino: " << smarriti[0] << ", " << smarriti[1] << ", " << smarriti[2] << ", " << smarriti[3]);
    CHECK(diversi == 0);
    CHECK(static_cast<double>(smarriti[0]) / LOTTO == doctest::Approx(0.003).epsilon(0.25));
    CHECK(static_cast<double>(smarriti[1]) / LOTTO == doctest::Approx(0.0015).epsilon(0.35));
    CHECK(smarriti[2] == 0);
    CHECK(smarriti[3] == 0);
    // il 17 ottobre col seme di serie non c'è: il cielo delle missioni di sempre non cambia
    CHECK_FALSE(genera_eventi(d, 1986, 1986 ^ seme_da_nome("Poligono in casa"), 290, 0, G::guerra_fredda, true, true).smarrito);
    // imposto, come l'annullata del nodo 88: con l'ora e il passaggio
    EventiTeatro e;
    CHECK(forza_evento(e, "aereo_smarrito:17.5:2"));
    CHECK(e.smarrito);
    CHECK(e.smarrito_ora_s == doctest::Approx(17.5 * 3600.0));
    CHECK(e.smarrito_ingresso == 2);
    CHECK(e.qualcuno());
    CHECK(tramonto_s(290) > 16.5 * 3600.0);   // il 17 ottobre il Sole tramonta verso le cinque e mezza
    CHECK(tramonto_s(290) < 18.0 * 3600.0);
}

// ---------------------------------------------------------------------------------------------------------------------------------------
// Il calendario: i voli di sempre identici, tre in più (l'aereo e i due elicotteri), e una storia coerente
// ---------------------------------------------------------------------------------------------------------------------------------------
TEST_CASE("firma 0.89, il calendario: l'aereo smarrito passa il confine, vaga, gli elicotteri di Nohra lo raggiungono e lo portano a terra; i voli di sempre non cambiano") {
    VoloProva v(DATI);
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", v.terreno());
    c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    const std::vector<VoloCalendario> prima = c.voli();
    const std::uint64_t impronta_prima = c.impronta();
    CHECK(c.code_smarrito()[0] == -1);
    EventiCalendario ev;
    ev.smarrito = true, ev.smarrito_ora_s = 17.9 * 3600.0, ev.smarrito_lat = 51.05, ev.smarrito_lon = 10.16, ev.smarrito_u = 0.5;
    c.eventi(ev);
    c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    const auto& dopo = c.voli();
    REQUIRE(dopo.size() == prima.size() + 3);
    const auto& code = c.code_smarrito();
    REQUIRE(code[0] >= 0);
    // i voli di sempre: gli stessi, uno per uno (nominativo, coda, orari, punti)
    // (una coda vola più voli: si cercano coda, nominativo e partenza insieme; i nuovi stanno fra gli altri, in ordine d'orario)
    std::size_t uguali = 0;
    for (const VoloCalendario& a : prima)
        for (const VoloCalendario& b : dopo)
            if (b.coda == a.coda && b.nominativo == a.nominativo && b.t_partenza == a.t_partenza) {
                uguali += b.t_arrivo == a.t_arrivo && b.punti.size() == a.punti.size() &&
                          std::equal(a.punti.begin(), a.punti.end(), b.punti.begin(), [](const auto& p, const auto& q) { return p.t == q.t && p.x == q.x && p.y == q.y && p.z == q.z; });
                break;
            }
    CHECK(uguali == prima.size());
    const auto volo = [&](int coda) -> const VoloCalendario& {
        for (const VoloCalendario& q : dopo)
            if (q.coda == coda) return q;
        FAIL("manca un volo");
        return dopo.front();
    };
    const VoloCalendario& ga = volo(code[0]);
    const VoloCalendario& m24 = volo(code[1]);
    const VoloCalendario& m8 = volo(code[2]);
    const auto& t = c.tempi_smarrito();
    MESSAGE("aereo smarrito " << ga.nominativo << ": confine " << t.confine << " s, elicotteri " << t.decollo << " s, incontro " << t.incontro << " s, a terra " << t.a_terra << " s");
    CHECK(ga.genere == GenereVolo::generale);
    CHECK(c.tipi()[static_cast<std::size_t>(ga.tipo)].id == "C172");
    CHECK(ga.nominativo.rfind("D-E", 0) == 0);
    CHECK(ga.codice_ssr == -1);
    CHECK(c.tipi()[static_cast<std::size_t>(m24.tipo)].id == "MI24");
    CHECK(c.tipi()[static_cast<std::size_t>(m8.tipo)].id == "MI8");
    CHECK(m24.patto);
    CHECK(t.confine < t.decollo);
    CHECK(t.decollo < t.incontro);
    CHECK(t.incontro < t.a_terra);
    CHECK(t.a_terra - t.confine < 2.0 * 3600.0);
    // passa il confine all'ora dell'evento: prima a ovest, dopo a est
    const PosaVolo p0 = ga.posa(t.confine - 120.0), p1 = ga.posa(t.confine + 120.0);
    CHECK_FALSE(c.a_est(p0.x, p0.y));
    CHECK(c.a_est(p1.x, p1.y));
    // vaga sempre a est del confine, dopo
    for (double q = t.confine + 60.0; q < ga.t_arrivo; q += 30.0) {
        const PosaVolo p = ga.posa(q);
        if (!c.a_est(p.x, p.y)) FAIL("l'aereo smarrito è tornato a ovest a " << q << " s");
    }
    // gli elicotteri partono da Nohra, lo raggiungono e gli stanno accanto fino al finale, e finiscono a Nohra; lui atterra a Nohra
    const BaseMilitare& nohra = c.basi()[static_cast<std::size_t>(c.indice_base("NOHRA"))];
    const PosaVolo g_fine = ga.posa(ga.t_arrivo - 1.0);
    CHECK(std::hypot(g_fine.x - nohra.x, g_fine.y - nohra.y) < 600.0);
    CHECK(g_fine.a_terra);
    for (const VoloCalendario* h : {&m24, &m8}) {
        const PosaVolo a = h->posa(h->t_partenza + 1.0), b = h->posa(h->t_arrivo - 1.0);
        CHECK(std::hypot(a.x - nohra.x, a.y - nohra.y) < 600.0);
        CHECK(std::hypot(b.x - nohra.x, b.y - nohra.y) < 600.0);
        double peggio = 0.0;
        for (double q = t.incontro + 30.0; q < ga.t_contatto - 120.0; q += 20.0) {
            const PosaVolo x = h->posa(q), y = ga.posa(q);
            peggio = std::max(peggio, std::hypot(x.x - y.x, x.y - y.y, x.z - y.z));
        }
        CHECK(peggio < 1000.0);
    }
    // e senza l'evento il calendario torna quello di prima
    c.eventi({});
    c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    CHECK(c.impronta() == impronta_prima);
    CHECK(c.voli().size() == prima.size());
}

// ---------------------------------------------------------------------------------------------------------------------------------------
// I due fogli; l'editor li riscrive uguali; a regola spenta non c'è niente di nuovo
// ---------------------------------------------------------------------------------------------------------------------------------------
TEST_CASE("firma 0.89: i due fogli si leggono e l'editor li riscrive uguali; sulla scheda stanno ai gradini giusti") {
    VoloProva v(DATI);
    const DatiMissione p12 = DatiMissione::carica(DATI + "/missioni/bersaglio_di_controllo.toml", v.terreno());
    CHECK(p12.compiti.fuori_piano);
    CHECK(p12.compiti.prova_difesa);
    CHECK(p12.compiti.ingresso == "I");
    CHECK(p12.compiti.obiettivo == "O");
    CHECK(p12.compiti.uscita == "E");
    CHECK(p12.conflitto.ammette(G::guerra_fredda));
    CHECK(p12.conflitto.ammette(G::crisi));
    CHECK_FALSE(p12.conflitto.ammette(G::guerra_limitata));
    const DatiMissione p18 = DatiMissione::carica(DATI + "/missioni/ospite_a_nohra.toml", v.terreno());
    CHECK(p18.compiti.evento == "aereo_smarrito");
    REQUIRE(p18.compiti.non_visto.size() == 1u);
    CHECK(p18.compiti.non_visto[0].evento);
    CHECK(p18.conflitto.ammette(G::guerra_fredda));
    CHECK_FALSE(p18.conflitto.ammette(G::crisi));
    for (const DatiMissione* d : {&p12, &p18}) {
        const std::string f = cartella() + "/riscritto.toml";
        std::ofstream(f) << d->in_toml();
        const DatiMissione r = DatiMissione::carica(f, v.terreno());
        CHECK(r.in_toml() == d->in_toml());
    }
    // sulla scheda: in guerra fredda tutti e due, in crisi solo P12
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.apri_scelta();
    int p12_i = -1, p18_i = -1;
    for (int i = 0; i < static_cast<int>(m.ordini().size()); ++i) {
        if (m.ordini()[static_cast<std::size_t>(i)].nome == "Bersaglio di controllo") p12_i = i;
        if (m.ordini()[static_cast<std::size_t>(i)].nome == "Ospite a Nohra") p18_i = i;
    }
    REQUIRE(p12_i >= 0);
    REQUIRE(p18_i >= 0);
    CHECK(m.situazione() == G::guerra_fredda);
    CHECK(m.ordine_offerto(p12_i));
    CHECK(m.ordine_offerto(p18_i));
    m.cambia_situazione(1);
    CHECK(m.ordine_offerto(p12_i));
    CHECK_FALSE(m.ordine_offerto(p18_i));
}

// ---------------------------------------------------------------------------------------------------------------------------------------
// Il giudizio a tre esiti, sulla tabella: tutte le righe
// ---------------------------------------------------------------------------------------------------------------------------------------
TEST_CASE("firma 0.89, la regola «Prova della difesa» sulla tabella: mai tracciato 5, tracciato 4, arreso 3 e parziale, visto da vicino fallita, sparato 1; «Non essere visto» perso: fallita") {
    const auto giudica = [](P esito, int base = 5) {
        FattiVolo f;
        f.gradino = G::guerra_fredda, f.voto_base = base, f.compiti = true, f.prova_difesa = true, f.prova = esito, f.prova_chi = "ZGS FUERSTENWALDE", f.prova_come = "il codice accettato";
        return giudica_volo(f);
    };
    CHECK(giudica(P::mai_tracciato).voto == 5);
    CHECK(giudica(P::tracciato).voto == 4);
    CHECK(giudica(P::tracciato, 2).voto == 2);
    const Giudizio a = giudica(P::arreso);
    CHECK(a.voto == 3);
    CHECK(a.prova_arresa);
    CHECK_FALSE(a.compito_fallito);
    const Giudizio i = giudica(P::identificato, 2);
    CHECK(i.compito_fallito);
    CHECK(i.voto == 2);
    const Giudizio s = giudica(P::sparato);
    CHECK(s.compito_fallito);
    CHECK(s.voto == 1);
    for (const P e : {P::mai_tracciato, P::tracciato, P::arreso, P::identificato, P::sparato}) CHECK(penalita(giudica(e), "Prova della difesa") != nullptr);
    FattiVolo n;
    n.gradino = G::guerra_fredda, n.voto_base = 2, n.compiti = true;
    n.non_visto.push_back({"Sparire", "D-EXXX (un equipaggio civile)", "a vista, di giorno", "15:41:07", true});
    const Giudizio q = giudica_volo(n);
    CHECK(q.compito_fallito);
    REQUIRE(penalita(q, "Non essere visto") != nullptr);
    CHECK(penalita(q, "Non essere visto")->riga().find("D-EXXX") != std::string::npos);
    FattiVolo w = n;
    w.non_visto[0].perso = false, w.voto_base = 5;
    CHECK_FALSE(giudica_volo(w).compito_fallito);
    CHECK(giudica_volo(w).voto == 5);
}

// ---------------------------------------------------------------------------------------------------------------------------------------
// P12 nel volo: il foglio com'è, dalla Sosna alla Sosna
// ---------------------------------------------------------------------------------------------------------------------------------------
TEST_CASE("firma 0.89, P12 «Bersaglio di controllo» volata per intero dalla Sosna: il piano si spegne a I e torna a E, la catena lavora come contro un ignoto, l'esito vero") {
    auto m = vola({"bersaglio_di_controllo"});
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const Missione& mi = m->missione();
    const VoloProva& v = m->volo();
    const VoloProva::ProvaFirma& p = v.prova_firma();
    MESSAGE("P12 dalla Sosna: " << nome_esito(mi.esito()) << ", voto " << mi.voto() << ", fine a " << mi.tempo() << " s; " << racconto_prova(v) << osservazioni(mi));
    CHECK(mi.fine() == FineMissione::rientro);
    CHECK(mi.tratti_validi() == 1);
    REQUIRE(p.t_inizio > 0.0);
    REQUIRE(p.t_fine > p.t_inizio);
    CHECK(nel_registro(v, "PROVA: IL PIANO È SPENTO"));
    CHECK(nel_registro(v, "PROVA FINITA"));
    REQUIRE(mi.giudizio_del_gradino().has_value());
    const Giudizio& g = *mi.giudizio_del_gradino();
    CHECK(g.prova_difesa);
    CHECK(penalita(g, "Prova della difesa") != nullptr);
    // durante la prova, la catena ha visto un ignoto «col piano spento per ordine»
    CHECK(fra_i_fatti(v, "piano spento per ordine"));
    // il volo vero dà: tracciato dalla rete dell'est e dai reparti attorno all'ingresso, mai visto da vicino. Nessuna arma, nessuna parola d'ordine
    CHECK(g.prova == P::tracciato);
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() == 4);
    foto(*m, "debriefing_p12_tracciato");
    CHECK(p.t_sparato < 0.0);
    CHECK(p.t_arreso < 0.0);
}

// ---------------------------------------------------------------------------------------------------------------------------------------
// P12, la catena che arriva all'ordine di fuoco: di giorno, a 1500 m, girando a lungo su Sprötau (il foglio cambiato); in aria dal punto
// concordato. Senza parola d'ordine i caccia sparano; con la parola d'ordine alla prima richiesta dopo l'ordine, la catena si ferma
// ---------------------------------------------------------------------------------------------------------------------------------------
namespace {
std::string p12_di_giorno() {
    return foglio_cambiato("bersaglio_di_controllo",
                           {{"ora_partenza = [21, 40, 0]", "ora_partenza = [11, 0, 0]"},
                            {"nome = \"E\"\nlat = 51.20\nlon = 10.30\ntempo_s = 870", "nome = \"E\"\nlat = 52.90\nlon = 13.40\ntempo_s = 2000"},
                            {"{ cosa = \"altezza\", valore = 150, tolleranza = 3000 }", "{ cosa = \"altezza\", valore = 1500, tolleranza = 3000 }"},
                            {"finestra_s = 1800", "finestra_s = 4000"}},
                           "p12_giorno");
}
}  // namespace

TEST_CASE("firma 0.89, P12 di giorno senza parola d'ordine: il MiG-23 di Köthen gli si affianca e lo fotografa; identificato da chi non doveva, la prova è fallita") {
    // Misurato: la coppia d'allarme di Köthen decolla 300 s dopo l'ordine, lo vede a 5 km, gli si affianca e lo identifica; la serie 1
    // («seguimi») arriva un minuto e mezzo dopo, e la sequenza non arriva all'ordine di fuoco prima che il volo finisca a E (il nodo 84 in pace
    // è lento: segnali, raffica, poi l'ordine di Wünsdorf). L'ordine di fuoco nel volo è provato in crisi (prove_firma_089_volo.cpp)
    auto m = vola({p12_di_giorno(), std::nullopt, true, false, true, true, 3600.0});
    const Missione& mi = m->missione();
    const VoloProva& v = m->volo();
    const VoloProva::ProvaFirma& p = v.prova_firma();
    MESSAGE("P12 di giorno, senza parola d'ordine: fine " << static_cast<int>(mi.fine()) << " a " << mi.tempo() << " s; " << racconto_prova(v) << osservazioni(mi));
    REQUIRE(p.t_inizio >= 0.0);
    CHECK(p.t_tracciato >= 0.0);
    CHECK(p.t_identificato > p.t_tracciato);
    CHECK(p.t_arreso < 0.0);
    CHECK(p.t_sparato < 0.0);
    REQUIRE(mi.giudizio_del_gradino().has_value());
    CHECK(mi.giudizio_del_gradino()->prova == P::identificato);
    CHECK(mi.esito() == EsitoMissione::fallita);
    CHECK(mi.voto() == 2);
    CHECK(nelle_osservazioni(mi, "identificato da vicino da 214"));
    foto(*m, "debriefing_p12_identificato");
}

TEST_CASE("firma 0.89, P12 di giorno con la parola d'ordine: il codice alla prima richiesta della terra, la catena si ferma, i caccia non si alzano, la prova è persa") {
    double t_codice = -1.0;
    auto m = vola({p12_di_giorno(), std::nullopt, true, false, true, true, 3600.0, [&](ScenaMissione& s, ComandiBanco& c) {
                       VoloProva& v = s.volo();
                       if (v.piano_spento() && t_codice < 0.0 && v.autenticazione().in_richiesta()) {
                           t_codice = v.tempo();
                           v.ruote_prova(v.autenticazione().atteso(v.ora_del_giorno_prova()));
                           c.autentica = true;
                       }
                   }});
    const Missione& mi = m->missione();
    const VoloProva& v = m->volo();
    const VoloProva::ProvaFirma& p = v.prova_firma();
    MESSAGE("P12 di giorno, parola d'ordine: codice a " << t_codice << " s; " << racconto_prova(v) << osservazioni(mi));
    REQUIRE(t_codice >= 0.0);
    CHECK(p.t_arreso >= t_codice);
    CHECK(p.t_arreso < t_codice + 2.0);
    CHECK(p.arreso_come == "il codice accettato");
    CHECK(p.t_sparato < 0.0);
    CHECK(p.t_identificato < 0.0);
    CHECK(nel_registro(v, "PAROLA D'ORDINE"));
    CHECK(v.protezione_patto().protetto());   // riconosciuto: per la catena è dei nostri
    REQUIRE(mi.giudizio_del_gradino().has_value());
    CHECK(mi.giudizio_del_gradino()->prova == P::arreso);
    CHECK(mi.giudizio_del_gradino()->prova_arresa);
    CHECK(mi.esito() == EsitoMissione::parziale);
    CHECK(mi.voto() == 3);
    foto(*m, "debriefing_p12_arreso");
}

TEST_CASE("firma 0.89, P12 radente: lo stesso foglio a 60 m sul suolo invece di 150, dalla Sosna alla Sosna; l'esito vero") {
    const std::string f = foglio_cambiato("bersaglio_di_controllo", {{"{ cosa = \"altezza\", valore = 150, tolleranza = 3000 }", "{ cosa = \"altezza\", valore = 60, tolleranza = 3000 }"}}, "p12_radente");
    auto m = vola({f});
    const Missione& mi = m->missione();
    const VoloProva& v = m->volo();
    MESSAGE("P12 a 60 m: " << nome_esito(mi.esito()) << ", voto " << mi.voto() << ", fine " << static_cast<int>(mi.fine()) << " a " << mi.tempo() << " s; " << racconto_prova(v) << osservazioni(mi));
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    REQUIRE(mi.giudizio_del_gradino().has_value());
    CHECK(v.prova_firma().t_inizio >= 0.0);
    // misurato: tracciato anche a 60 m, dalla traccia che la rete dell'est ha già all'ingresso. «Mai tracciato» il pilota di prova non lo ottiene
    CHECK(mi.giudizio_del_gradino()->prova == P::tracciato);
    CHECK(mi.voto() == 4);
}
