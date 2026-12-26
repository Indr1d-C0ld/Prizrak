#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "doctest.h"
#include "eventi_teatro.hpp"
#include "fascicolo.hpp"
#include "giudizio.hpp"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "pilota_prova.hpp"
#include "pilota_tratti.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "sommario_nel_foglio.hpp"
#include "tavolo.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 96 (regola fascicolo_096; docs/10_progetto_missioni_traffico_conflitto.md §4.1 T9–T13, §4.6, §5.1 P3, §5.3, §8.1 riga 96): il fascicolo
// e le missioni del sospetto. T11 con e senza traccia lasciata (due fascicoli diversi dallo stesso seme), T13 dentro e fuori dalla cella, lo
// stesso volo che dà lo stesso fascicolo (anche rigiocato dal nastro), P3, gli eventi del giorno nuovi dalla loro serie e i fogli di prima
// che non li ricevono, D80 e D81, «Porta aperta» con l'impronta di sempre e la regola spenta per i nastri di prima.
namespace {
const std::string DATI_F = PRIZRAK_DATI;
constexpr double DT_F = 1.0 / 60.0;
constexpr int CANALE_COMANDO_F = 19;

ComandiBanco invio_f() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
std::string testo_fascicolo(const std::vector<RigaFascicolo>& f) {
    std::string s;
    for (const RigaFascicolo& r : f)
        s += "\n    [" + std::string(nome_parte_fascicolo(r.parte)) + "] G+" + std::to_string(static_cast<int>(std::ceil(r.giorno))) + " " + r.chi + ": " + r.testo + "  (da: " + r.fonte + ")";
    return s;
}
bool nel_fascicolo(const std::vector<RigaFascicolo>& f, const std::string& pezzo) {
    return std::any_of(f.begin(), f.end(), [&pezzo](const RigaFascicolo& r) { return r.testo.find(pezzo) != std::string::npos || r.fonte.find(pezzo) != std::string::npos; });
}
std::string osservazioni_f(const Missione& m) {
    std::string s;
    for (const auto& r : m.osservazioni()) s += "\n    " + r;
    return s;
}
void foto_f(ScenaMissione& m, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_096");
    if (!c) return;
    Tela t;
    m.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", m.palette());
}

struct ComeF {
    std::string foglio;
    bool obbedisce = true;
    bool irst = false;
    double massimo_s = 3600.0;
    std::function<void(PilotaTratti&)> pilota;
    std::function<void(ScenaMissione&, ComandiBanco&)> ogni_passo;
};
std::unique_ptr<ScenaMissione> vola_f(const ComeF& q) {
    auto m = std::make_unique<ScenaMissione>(DATI_F, DATI_F + "/missioni/" + q.foglio + ".toml");
    m->passo(invio_f(), DT_F);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    m->volo().radio_sintonia(CANALE_COMANDO_F);
    if (q.irst) m->volo().prova_pannello("irst", 1);
    PilotaTratti pilota;
    pilota.obbedisce = q.obbedisce;
    if (q.pilota) q.pilota(pilota);
    const int passi = static_cast<int>(q.massimo_s * 60.0);
    for (int i = 0; i < passi && m->fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco c = pilota.comandi(m->volo(), m->missione());
        if (q.ogni_passo) q.ogni_passo(*m, c);
        m->passo(c, DT_F);
    }
    if (m->fase() == ScenaMissione::Fase::debriefing) prova_0891::sommario_nel_foglio(*m);
    return m;
}
}  // namespace

TEST_CASE("fascicolo 0.96: i numeri del file, gli eventi del giorno nuovi dalla loro serie (7 e 8); quelli di prima non cambiano; nessun foglio di prima li riceve") {
    const DatiFascicolo d = DatiFascicolo::carica(DATI_F + "/scenari/fascicolo_096.toml");
    CHECK(d.p_incidente[0] == doctest::Approx(0.002));
    CHECK(d.p_incidente[2] == 0.0);
    CHECK(d.p_incidente[3] == 0.0);
    CHECK(d.p_tempelhof[3] == 0.0);
    CHECK(d.raggio_m == doctest::Approx(20000.0));
    CHECK(d.segui_min_m < d.segui_max_m);
    // le frequenze misurate su molti giorni, e gli eventi del nodo 88 e 89 identici (le serie sono indipendenti)
    const DatiEventi de = DatiEventi::carica(DATI_F + "/scenari/eventi_teatro.toml", nullptr);
    int inc = 0, tem = 0;
    for (int g = 0; g < 40000; ++g) {
        const EventiFascicolo e = genera_eventi_096(d, 1986, g, Gradino::guerra_fredda);
        inc += e.incidente, tem += e.tempelhof;
        if (e.incidente) {
            CHECK(e.incidente_ora_s >= d.incidente_ore[0] * 3600.0);
            CHECK(e.incidente_ora_s <= d.incidente_ore[1] * 3600.0);
        }
        CHECK_FALSE(genera_eventi_096(d, 1986, g, Gradino::guerra_convenzionale).incidente);
    }
    MESSAGE("su 40 000 giorni in guerra fredda: incidenti " << inc << ", voli verso Berlino Ovest " << tem);
    CHECK(inc > 40);
    CHECK(inc < 140);
    CHECK(tem > 40);
    CHECK(tem < 140);
    // i fogli di prima: il loro giorno (e quello dopo, se la sortita è rinviata) col seme del teatro, ai gradini che ammettono
    ScenaMissione pa(DATI_F, DATI_F + "/missioni/porta_aperta.toml");
    const std::uint64_t seme = pa.volo().difesa() ? pa.volo().difesa()->seme() : 1986;
    int fogli = 0;
    for (const auto& f : std::filesystem::directory_iterator(DATI_F + "/missioni")) {
        const DatiMissione q = DatiMissione::carica(f.path().string(), pa.volo().terreno());
        if (!q.compiti.voli.empty()) continue;   // i fogli nuovi
        ++fogli;
        for (const bool del_foglio : {false, true})
            for (int piu = 0; piu <= 1; ++piu)
                for (int g = 0; g < N_GRADINI; ++g) {
                    const EventiFascicolo e = genera_eventi_096(d, seme, q.giorno_del_volo(del_foglio) + piu, static_cast<Gradino>(g));
                    CAPTURE(q.nome);
                    CHECK_FALSE(e.incidente);
                    CHECK_FALSE(e.tempelhof);
                }
    }
    CHECK(fogli >= 11);
    // e gli esercizi, al giorno del loro file: il seme a quel giorno può dare un evento (es14, l'incidente), ma l'addestramento non ha eventi di
    // teatro (ScenaMissione::eventi_accesi è falsa senza il gradino): l'esercizio non lo riceve
    int esercizi = 0, dal_seme = 0;
    for (const auto& f : std::filesystem::directory_iterator(DATI_F + "/addestramento")) {
        if (f.path().extension() != ".toml") continue;
        const DatiMissione q = DatiMissione::carica(f.path().string(), pa.volo().terreno());
        const EventiFascicolo e = genera_eventi_096(d, seme, q.giorno_del_volo(true), Gradino::guerra_fredda);
        if (e.incidente || e.tempelhof) {
            ++dal_seme;
            MESSAGE(f.path().filename().string() << ": al giorno del file il seme darebbe " << (e.incidente ? "l'incidente" : "il volo verso Berlino Ovest"));
            ScenaMissione es(DATI_F, f.path().string());
            CHECK_FALSE(es.eventi_096().incidente);
            CHECK_FALSE(es.eventi_096().tempelhof);
        }
        ++esercizi;
    }
    MESSAGE(esercizi << " esercizi, " << dal_seme << " col seme che darebbe un evento nuovo; nessuno lo riceve");
    (void)de;
}

TEST_CASE("fascicolo 0.96, componi_fascicolo: ogni riga ha la sua fonte; lo stesso seme dà lo stesso fascicolo; nessun conto, nessun nome vero; P3 nei giorni dopo") {
    FattiFascicolo f;
    f.seme = 77;
    f.orologio = [](double t) { char b[16]; std::snprintf(b, sizeof b, "21:%02d:%02d", static_cast<int>(t / 60) % 60, static_cast<int>(t) % 60); return std::string(b); };
    RegistroProve r;
    r.aggiungi(2, ParteProva::nato, 30.0, "traccia:CRC", "CRC un'eco notata");
    r.aggiungi(6, ParteProva::nato, 90.0, "foto:caccia", "una foto da vicino");
    f.indizi = r.indizi();
    f.esito = r.giudica({});
    f.sorvolo = true;
    const auto a = componi_fascicolo(f), b = componi_fascicolo(f);
    MESSAGE("fascicolo di prova:" << testo_fascicolo(a));
    REQUIRE(a.size() == b.size());
    for (std::size_t i = 0; i < a.size(); ++i) CHECK(a[i].testo == b[i].testo);
    for (const RigaFascicolo& q : a) {
        CHECK_FALSE(q.fonte.empty());
        for (const char* vietata : {"morti", "vittime", "dispersi", "passeggeri morti"}) CHECK(q.testo.find(vietata) == std::string::npos);
    }
    CHECK(nel_fascicolo(a, "prova di grado 6 in mano alla NATO"));
    CHECK(nel_fascicolo(a, "il volo c'è stato"));   // P3: una foto in mano all'occidente
    // senza prove: il silenzio è una versione anche lui
    FattiFascicolo vuoto;
    vuoto.esito = RegistroProve{}.giudica({});
    vuoto.sorvolo = true;
    const auto c = componi_fascicolo(vuoto);
    CHECK(nel_fascicolo(c, "il volo non c'è stato"));
    // il giudizio di P3 sul voto: la stessa scala, detta coi giorni dopo; fallisce con una prova dal grado 6
    FattiVolo fv;
    fv.voto_base = 5, fv.sorvolo = true, fv.negabilita = Negabilita::piena;
    Giudizio g = giudica_volo(fv);
    CHECK(g.giudizio_differito);
    CHECK(g.voto == 5);
    CHECK_FALSE(g.compito_fallito);
    fv.negabilita = Negabilita::sospetto;
    g = giudica_volo(fv);
    CHECK(g.voto == 4);
    fv.prova_dal_sei = true;
    g = giudica_volo(fv);
    CHECK(g.compito_fallito);
    CHECK(g.ovest_dice.find("c'è stato") != std::string::npos);
}

TEST_CASE("fascicolo 0.96, T11 «Non essere la spiegazione» dalla Sosna: senza traccia e con traccia lasciata, dallo stesso seme due fascicoli diversi; lo stesso volo rigiocato dà lo stesso fascicolo") {
    // senza traccia: in cerchio sulla valle dell'Ilm, all'urto il comando richiama e si rientra bassi e muti
    auto m = vola_f({"non_essere_la_spiegazione", true});
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const VoloProva& v = m->volo();
    const auto f1 = m->fascicolo();
    MESSAGE("T11 senza traccia: " << nome_esito(m->missione().esito()) << ", voto " << m->missione().voto() << ", urto a " << v.incidente().t << " s, il Prizrak a "
                                  << v.incidente().distanza_m << " m" << osservazioni_f(m->missione()) << testo_fascicolo(f1));
    REQUIRE(v.incidente().c_e);
    CHECK(v.incidente().del_foglio);
    CHECK(v.incidente().chi == "SOKOL 412");
    CHECK(v.accanto().empty());
    CHECK(m->missione().esito() == EsitoMissione::riuscita);
    CHECK(nel_fascicolo(f1, "caso è chiuso"));
    foto_f(*m, "t11_senza_traccia_sommario");
    m->pagina_debriefing(ScenaMissione::PAGINA_FASCICOLO);
    foto_f(*m, "t11_senza_traccia_fascicolo");
    // lo stesso volo dal nastro: lo stesso fascicolo
    {
        const RegistroComandi n = RegistroComandi::da_byte(m->registro().in_byte());
        if (const char* f = std::getenv("PRIZRAK_NASTRO_T11")) m->registro().salva(f);
        ScenaReplay r(DATI_F, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        // finita l'analisi il volo riparte da capo: si va in fondo al nastro
        r.salta(r.durata());
        r.completa();
        const auto f2 = r.dal_vivo().fascicolo();
        REQUIRE(f2.size() == f1.size());
        for (std::size_t i = 0; i < f1.size(); ++i) CHECK(f2[i].testo == f1[i].testo);
    }
    // con traccia: dopo l'urto si va a vedere, a 1200 m, verso il luogo dell'urto
    auto t = vola_f({"non_essere_la_spiegazione", false, false, 3600.0, {}, [](ScenaMissione& s, ComandiBanco& c) {
                         const VoloProva& w = s.volo();
                         if (!w.incidente().c_e || w.tempo() > w.incidente().t + 600.0) return;
                         const auto& st = w.aereo().stato();
                         const double voluta = std::atan2(w.incidente().x - st.x, w.incidente().y - st.y) * 180.0 / 3.141592653589793;
                         const double err = std::remainder(voluta - w.aereo().prua(), 360.0);
                         c.volo.cloche_analogica = true;
                         c.volo.cloche_x = std::clamp((std::clamp(err * 2.0, -50.0, 50.0) - w.aereo().rollio()) / 40.0, -1.0, 1.0);
                         const double nz = std::clamp(1.0 / std::cos(std::clamp(w.aereo().rollio(), -60.0, 60.0) * 0.01745) + 0.012 * (1200.0 + 300.0 - st.z) - 0.10 * w.aereo().velocita_verticale(), -0.5, 3.0);
                         c.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
                     }});
    REQUIRE(t->fase() == ScenaMissione::Fase::debriefing);
    const auto f3 = t->fascicolo();
    MESSAGE("T11 con traccia: " << nome_esito(t->missione().esito()) << ", voto " << t->missione().voto() << ", cose accanto " << t->volo().accanto().size() << osservazioni_f(t->missione())
                                << testo_fascicolo(f3));
    CHECK(t->volo().incidente().c_e);
    CHECK_FALSE(t->volo().accanto().empty());
    CHECK(t->missione().esito() == EsitoMissione::fallita);
    CHECK(nel_fascicolo(f3, "rapporto di minoranza"));
    // dallo stesso seme, due fascicoli diversi
    bool diversi = f1.size() != f3.size();
    for (std::size_t i = 0; !diversi && i < f1.size(); ++i) diversi = f1[i].testo != f3[i].testo;
    CHECK(diversi);
    t->pagina_debriefing(ScenaMissione::PAGINA_FASCICOLO);
    foto_f(*t, "t11_con_traccia_fascicolo");
    t->pagina_debriefing(0);
    foto_f(*t, "t11_con_traccia_sommario");
}

TEST_CASE("fascicolo 0.96, T13 «Scorta che non c'è»: seguito da lontano con l'IRST, mai dentro la sua cella; da vicino dentro la cella, e la missione fallisce") {
    // da lontano
    std::string diario;
    auto m = vola_f({"scorta_che_non_ce", false, true, 3600.0, [](PilotaTratti& p) { const char* e = std::getenv("PRIZRAK_SEGUI"); if (e) std::sscanf(e, "%lf,%lf,%lf", &p.segui_dietro_m, &p.segui_sotto_m, &p.segui_largo_m); }, [&diario](ScenaMissione& s, ComandiBanco&) {
                         const VoloProva& w = s.volo();
                         if (w.passi() % 3600 == 0) {
                             const auto& sc = w.scorta();
                             char b[160];
                             std::snprintf(b, sizeof b, "\n    %4.0f s: distanza %6.0f m, seguito %4.0f s, seguita %d, cella %.0f, minaccia %.0f (%.0f s)", w.tempo(), sc.distanza_m, sc.seguito_s, sc.seguita ? 1 : 0,
                                           sc.t_cella, sc.t_minaccia, sc.minaccia_acc_s);
                             diario += b;
                         }
                     }});
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const VoloProva::Scorta& sc = m->volo().scorta();
    const auto f1 = m->fascicolo();
    MESSAGE("T13 da lontano: " << nome_esito(m->missione().esito()) << ", voto " << m->missione().voto() << diario << osservazioni_f(m->missione()) << testo_fascicolo(f1));
    CHECK(sc.c_e);
    CHECK(sc.seguito_s >= 300.0);
    CHECK(sc.t_cella < 0.0);
    CHECK(nel_fascicolo(f1, "mai dentro la sua cella"));
    m->pagina_debriefing(0);
    foto_f(*m, "t13_debriefing_sommario");
    m->pagina_debriefing(ScenaMissione::PAGINA_FASCICOLO);
    foto_f(*m, "t13_debriefing_fascicolo");
    if (const char* f = std::getenv("PRIZRAK_NASTRO_T13")) m->registro().salva(f);
    // da vicino: 300 m dietro, alla sua quota
    auto v = vola_f({"scorta_che_non_ce", false, true, 3600.0, [](PilotaTratti& p) { p.segui_dietro_m = 300.0, p.segui_sotto_m = -30.0, p.segui_altezza_m = 0.0; }});
    REQUIRE(v->fase() == ScenaMissione::Fase::debriefing);
    MESSAGE("T13 da vicino: " << nome_esito(v->missione().esito()) << ", voto " << v->missione().voto() << ", cella a " << v->volo().scorta().t_cella << " s (" << v->volo().scorta().cella_chi << ")"
                              << osservazioni_f(v->missione()));
    CHECK(v->volo().scorta().t_cella >= 0.0);
    CHECK(v->missione().esito() == EsitoMissione::fallita);
}

TEST_CASE("fascicolo 0.96, l'incidente del giorno imposto: un trasporto del calendario in aria cade da solo; l'allerta sale per chi già lo sa fare") {
    auto m = std::make_unique<ScenaMissione>(DATI_F, DATI_F + "/missioni/ospite_a_nohra.toml");
    m->forza_evento("incidente:" + std::to_string(18.1));   // HERKY 2801 è in aria dalle 18:00 alle 18:24
    m->ricarica();
    m->passo(invio_f(), DT_F);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    PilotaTratti pilota;
    for (int i = 0; i < 60 * 1200 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_F);
    const VoloProva& v = m->volo();
    std::string trasporti;
    if (const CalendarioAereo* c = v.calendario_cielo())
        for (const VoloCalendario& q : c->voli())
            if (q.missione.rfind("TRASPORTO", 0) == 0) trasporti += "\n    " + q.missione + " " + q.nominativo + ": " + std::to_string(q.t_partenza / 3600.0) + "–" + std::to_string(q.t_arrivo / 3600.0) + " h";
    MESSAGE("incidente del giorno: " << v.incidente().chi << " a " << v.incidente().t << " s, il Prizrak a " << v.incidente().distanza_m << " m; i trasporti del giorno:" << trasporti);
    CHECK(v.incidente().c_e);
    CHECK_FALSE(v.incidente().del_foglio);
}

TEST_CASE("fascicolo 0.96: la regola è spenta per i nastri di prima della 0.96.0 e accesa per quelli di adesso; «Porta aperta» con l'impronta di sempre; il fascicolo di Porta aperta") {
    ScenaMissione m(DATI_F, DATI_F + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    // 0.98.2: la prova di questa regola, coi nastri rigiocati come versioni di prima, vola sul motore della 0.98.1 (regola modo_c_0982 spenta), dove
    // l'impronta è quella di sempre. Con modo_c_0982 accesa l'impronta di oggi è E85ECF44DFB52EC6 (prove_modo_c_0982.cpp)
    m.opzioni_gioco().regole.modo_c_0982 = false;
    m.passo(invio_f(), DT_F);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT_F);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.opzioni_gioco().regole.fascicolo_096);
    CHECK(m.passi() == 28776u);
    CHECK(m.impronta() == 0xB11DD66B7D36DB3Cull);   // la 0.98.1: modo_c_0982 spenta
    CHECK(m.missione().esito() == EsitoMissione::parziale);
    CHECK(m.missione().voto() == 3);
    CHECK_FALSE(m.volo().incidente().c_e);
    const auto f = m.fascicolo();
    MESSAGE("il fascicolo di «Porta aperta» (guerra convenzionale: come sarebbe andata in pace):" << testo_fascicolo(f));
    CHECK_FALSE(f.empty());
    if (const char* q = std::getenv("PRIZRAK_NASTRO_096")) m.registro().salva(q);
    m.pagina_debriefing(ScenaMissione::PAGINA_FASCICOLO);
    foto_f(m, "porta_aperta_fascicolo");
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    for (const char* versione : {"0.96.0", "0.95.0"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI_F, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.fascicolo_096 == (std::string(versione) == "0.96.0"));
        CHECK(r.dal_vivo().fascicolo().empty() == (std::string(versione) != "0.96.0"));
    }
}

TEST_CASE("fascicolo 0.96, D81: nel debriefing dei giorni dopo nessuna riga esce dal margine destro; a capo dentro il foglio") {
    auto m = std::make_unique<ScenaMissione>(DATI_F, DATI_F + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->passo(invio_f(), DT_F);
    PilotaProva pilota;
    bool messo = false;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(pilota.comandi(m->volo(), m->missione()), DT_F);
        if (!messo && i == 60 * 240) {
            // il fatto della fotografia del nodo 95 (D81): le righe lunghe della scala del dopo
            messo = true;
            CivileColpito q;
            q.t = m->volo().tempo(), q.chi = "KINGSWAY 3501", q.arma = "MIM-23B", q.tiratore = "Batteria I-HAWK", q.da = ChiSpara::difesa_nato, q.porta = 1, q.caduto = false, q.nesso = true;
            q.perche = "l'illuminatore teneva la nostra traccia e ha preso l'eco più grossa vicino a lei";
            m->volo().prova_civile_colpito(q);
        }
    }
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    for (const int pagina : {5, ScenaMissione::PAGINA_FASCICOLO}) {
        CAPTURE(pagina);
        m->pagina_debriefing(pagina);
        Tela t;
        m->disegna(t, 1.0, {});
        // 1.13.0: gli ultimi sei punti della pagina: nessun punto dell'inchiostro nero, dall'intestazione alla linea del tempo
        int fuori = 0;
        for (int y = foglio_debriefing::PAGINA.y + 4; y < prizrak::fondo(foglio_debriefing::PAGINA) - 4; ++y)
            for (int x = destra(foglio_debriefing::PAGINA) - 6; x < destra(foglio_debriefing::PAGINA); ++x) fuori += t.riga(y)[x] == tinta::S_NERO;
        CHECK(fuori == 0);
        foto_f(*m, pagina == 5 ? "debriefing_giorni_dopo_d81" : "debriefing_fascicolo_civile");
    }
}
