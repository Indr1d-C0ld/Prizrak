#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numbers>
#include <utility>
#include <string>
#include <vector>

#include "danni_mondo.hpp"
#include "nucleo/radar.hpp"
#include "doctest.h"
#include "grafica/popolamento.hpp"
#include "mascherina.hpp"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "nucleo/armi.hpp"
#include "meteo.hpp"
#include "volo_prova.hpp"
#include "pilota_prova.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "sole.hpp"
#include "stato_teatro.hpp"

using namespace prizrak;

// La missione «Porta aperta» (nodo 6): i dati, il passaggio briefing → volo → debriefing, una missione intera col
// pilota di prova, l'esito e il voto.
namespace {
const std::string DATI = PRIZRAK_DATI;
const std::string FILE_MISSIONE = DATI + "/missioni/porta_aperta.toml";
}  // namespace

TEST_CASE("missione: i dati di «Porta aperta»") {
    const Terreno t = Terreno::piatto(101, 1000.0, 300.0);
    const DatiMissione d = DatiMissione::carica(FILE_MISSIONE, t);
    CHECK(d.nome == "Porta aperta");
    REQUIRE(d.rotta.size() == 5);
    CHECK(d.rotta[2].nome == "B");
    CHECK(d.rotta.back().nome == "U");
    for (std::size_t i = 1; i < d.rotta.size(); ++i) CHECK(d.rotta[i].tempo_s > d.rotta[i - 1].tempo_s);
    CHECK(d.primari == std::vector<std::string>{"hpi"});
    CHECK(d.finestra_s == doctest::Approx(600.0));
    // i segnaposto dell'ordine sono sostituiti: l'ora di partenza e la fine della finestra
    bool ora = false, finestra = false;
    for (const auto& r : d.righe) {
        CHECK(r.find('{') == std::string::npos);
        ora = ora || r.find("ore 11:20") != std::string::npos;
        finestra = finestra || r.find("11:30") != std::string::npos;
    }
    CHECK(ora);
    CHECK(finestra);
    CHECK(d.orologio(3725.0) == "12:22:05");
}

TEST_CASE("missione: briefing, volo, interruzione, debriefing e di nuovo briefing") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    CHECK(m.fase() == ScenaMissione::Fase::briefing);
    Tela t;
    m.disegna(t, 0.0, {});
    CHECK(&m.palette() != &m.volo().palette());   // il tavolo ha la palette della carta
    CHECK(m.area_sfera().w == 0);
    ComandiBanco c;
    m.passo(c, 1.0 / 60.0);
    CHECK(m.fase() == ScenaMissione::Fase::briefing);   // senza Invio non si parte
    c.conferma = true;
    m.passo(c, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    CHECK(&m.palette() == &m.volo().palette());
    CHECK(m.volo().rotta().size() == 5);
    CHECK(m.area_sfera().w == 128);   // l'MFD destro del cockpit frontale
    c = {};
    for (int i = 0; i < 120; ++i) m.passo(c, 1.0 / 60.0);
    CHECK(m.missione().tempo() == doctest::Approx(2.0).epsilon(0.01));
    CHECK(m.missione().traccia().size() == 2);
    c.fine_missione = true;
    m.passo(c, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.missione().fine() == FineMissione::interrotta);
    CHECK(m.missione().esito() == EsitoMissione::fallita);
    CHECK(m.missione().voto() == 2);
    m.disegna(t, 0.0, {});
    c = {};
    c.conferma = true;
    m.passo(c, 1.0 / 60.0);
    CHECK(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(m.missione().tempo() == doctest::Approx(0.0));
    CHECK(m.volo().tempo() == doctest::Approx(0.0));
}

TEST_CASE("missione: «Porta aperta» intera col pilota di prova, una KAB sull'HPI della sezione A") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    PilotaProva::regole(m.opzioni_gioco().regole);   // dal nodo 74: non ti abbattono
    ComandiBanco c;
    c.conferma = true;
    m.passo(c, 1.0 / 60.0);
    PilotaProva pilota;
    // lo sgancio: sotto i 600 m di quota e col consenso dell'HUD, che in cabrata dura meno di mezzo secondo (manuale §9.5)
    bool sganciato = false;
    double quota_sgancio = 0.0;
    auto hud_sgancio = VoloProva::SituazioneAttacco::Sgancio::niente;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        const ComandiBanco comandi = pilota.comandi(m.volo());
        if (!sganciato && comandi.sgancio) {
            const auto& s = m.volo().aereo().stato();
            sganciato = true;
            quota_sgancio = s.z - m.volo().terreno().quota(s.x, s.y);
            hud_sgancio = m.volo().situazione_attacco().sgancio;
        }
        m.passo(comandi, 1.0 / 60.0);
    }
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    REQUIRE(sganciato);
    MESSAGE("sgancio a ", quota_sgancio, " m sul terreno");
    CHECK(quota_sgancio < 600.0);
    CHECK(hud_sgancio == VoloProva::SituazioneAttacco::Sgancio::pronto);
    const Missione& mi = m.missione();
    CHECK(mi.fine() == FineMissione::rientro);
    // tutti i punti passati (l'uscita chiude la missione a 3 km, prima del suo raggio di 2 km), PI quasi in orario
    for (std::size_t i = 0; i + 1 < mi.passaggi().size(); ++i) {
        CAPTURE(i);
        CHECK(mi.passaggi()[i] >= 0.0);
    }
    CHECK(std::abs(mi.passaggi()[1] - mi.dati().rotta[1].tempo_s) < 15.0);
    // la bomba: guidata sul punto, l'HPI A fuori uso; la sezione B resta, quindi l'esito è parziale
    REQUIRE(m.volo().impatti().size() == 1);
    const auto sc = mi.scarti_impatti(m.volo());
    REQUIRE(sc.size() == 1);
    CHECK(sc[0] < 10.0);
    CHECK(mi.primari_totali() == 2);
    CHECK(mi.primari_distrutti() == 1);
    CHECK(mi.esito() == EsitoMissione::parziale);
    CHECK(mi.voto() == 3);
    CHECK(std::string(mi.giudizio()) == "sufficiente");
    // esposizione: la batteria l'ha visto, e la cronologia è in ordine di tempo
    bool visto = false;
    for (const auto& e : mi.esposizione()) visto = visto || (e.radar == "PAR" && e.secondi > 0.0);
    CHECK(visto);
    const auto cr = mi.cronologia(m.volo());
    for (std::size_t i = 1; i < cr.size(); ++i) CHECK(cr[i].t >= cr[i - 1].t);
    CHECK(mi.carburante_finale() > 0.0);
    CHECK(mi.carburante_finale() < m.volo().aereo().carburante() + 1.0);
}

TEST_CASE("volo: nella vista esterna l'arma è nel ciclo solo finché vola") {
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 1500.0, 100.0);
    ComandiBanco c;
    c.baie = true;
    v.passo(c, 1.0 / 60.0);
    c = {};
    for (int i = 0; i < 60 * 10 && !v.baie_aperte(); ++i) v.passo(c, 1.0 / 60.0);
    REQUIRE(v.baie_aperte());
    for (int i = 0; i < 60 * 10 && v.bombe().empty(); ++i) {
        c.sgancio = true;
        v.passo(c, 1.0 / 60.0);
    }
    REQUIRE_FALSE(v.bombe().empty());
    c = {};
    c.vista = "esterna";
    for (int q = 0; q <= VoloProva::INQUADRATURA_ARMA; ++q) {
        CAPTURE(q);
        v.passo(c, 1.0 / 60.0);
        CHECK(v.inquadratura() == q);
    }
    Tela t;
    v.disegna(t, 0.5, {});
    c = {};
    // si guarda la bomba fino a terra: poi si vede l'inseguimento, e F5 va alla destra, non di nuovo all'inseguimento
    for (int i = 0; i < 60 * 120 && !v.bombe().empty(); ++i) v.passo(c, 1.0 / 60.0);
    REQUIRE(v.bombe().empty());
    v.disegna(t, 0.5, {});
    CHECK(v.inquadratura() == VoloProva::INQUADRATURA_ARMA);
    c.vista = "esterna";
    v.passo(c, 1.0 / 60.0);
    CHECK(v.inquadratura() == 1);
}

TEST_CASE("volo: la vista esterna col modello del Prizrak, tutti i lati") {
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 600.0, 100.0);
    ComandiBanco c;
    c.vista = "esterna";
    v.passo(c, 1.0 / 60.0);
    REQUIRE(v.vista() == "esterna");
    CHECK(v.inquadratura() == 0);
    CHECK(v.area_sfera().w == 0);
    Tela t;
    v.disegna(t, 0.5, {});
    // il Prizrak è al centro dell'inquadratura da dietro: lì non c'è né cielo né terreno vuoto, c'è il modello
    int scuri = 0;
    for (int y = ALTEZZA_TELA / 2 - 40; y < ALTEZZA_TELA / 2 + 60; ++y)
        for (int x = LARGHEZZA_TELA / 2 - 60; x < LARGHEZZA_TELA / 2 + 60; ++x) {
            const auto px = v.palette().rgb(t.at(x, y));
            if (px[0] < 110 && px[1] < 110 && px[2] < 120 && std::abs(px[0] - px[1]) < 25) ++scuri;   // il grigio della vernice
        }
    CHECK(scuri > 200);
    // F5 di nuovo: destra, davanti, sinistra, sopra, sotto. Ognuna mostra davvero l'aereo, e ognuna un'immagine diversa dalle altre
    std::vector<std::vector<std::uint8_t>> immagini;
    auto fotografa = [&] {
        v.disegna(t, 0.5, {});
        std::vector<std::uint8_t> im;
        for (int y = 20; y < ALTEZZA_TELA - 20; ++y)   // senza le scritte, in alto e in basso
            for (int x = 0; x < LARGHEZZA_TELA; ++x) im.push_back(t.at(x, y));
        immagini.push_back(std::move(im));
    };
    fotografa();
    for (int q = 1; q <= 5; ++q) {
        CAPTURE(q);
        v.passo(c, 1.0 / 60.0);
        REQUIRE(v.inquadratura() == q);
        fotografa();
    }
    for (std::size_t i = 0; i < immagini.size(); ++i)
        for (std::size_t j = 0; j < i; ++j) {
            CAPTURE(i);
            CAPTURE(j);
            std::size_t diversi = 0;
            for (std::size_t k = 0; k < immagini[i].size(); ++k) diversi += immagini[i][k] != immagini[j][k];
            CHECK(diversi > 2000);
        }
    // nessun F5 a vuoto: senza armi in volo si salta quella dell'arma e si torna all'inseguimento
    v.passo(c, 1.0 / 60.0);
    CHECK(v.inquadratura() == 0);
    c.vista = "frontale";
    v.passo(c, 1.0 / 60.0);
    CHECK(v.vista() == "frontale");
}

TEST_CASE("missioni: la scheda degli ordini le elenca e ne carica una, con i suoi obiettivi") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    CHECK(m.fase() == ScenaMissione::Fase::briefing);
    m.apri_scelta();
    REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
    REQUIRE(m.ordini().size() >= 5);
    Tela t;
    m.disegna(t, 1.0, {});
    CHECK(m.ordini().front().nome == "Porta aperta");
    // dalla 0.87 la scheda si apre in guerra fredda, dove «Cintura nord» non è offerta: qui si guarda la situazione di prima, la guerra convenzionale
    m.imposta_situazione(Gradino::guerra_convenzionale);
    // col tasto si sceglie, con Invio si va al briefing; la scelta si vede nei dati
    const auto trova = [&](const std::string& nome) {
        for (int i = 0; i < static_cast<int>(m.ordini().size()); ++i)
            if (m.ordini()[static_cast<std::size_t>(i)].nome == nome) return i;
        return -1;
    };
    const int cn = trova("Cintura nord");
    REQUIRE(cn >= 0);
    ComandiBanco tasto;
    tasto.mfd_tasto = cn;
    m.passo(tasto, 1.0 / 60.0);
    CHECK(m.ordine_scelto() == cn);
    ComandiBanco invio;
    invio.conferma = true;
    m.passo(invio, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(m.dati_missione().nome == "Cintura nord");
    CHECK(m.volo().difesa()->batterie() == 5);
    m.disegna(t, 1.0, {});
    // gli obiettivi: i due HPI di Flechtdorf, non quelli della missione di prima
    m.passo(invio, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    m.passo({}, 1.0 / 60.0);
    CHECK(m.missione().primari_totali() == 2);
}

TEST_CASE("missioni: colonna e punto contano come obiettivi; il TPS-43E si rompe") {
    for (const char* nome : {"colonna_hersfeld", "waldheide", "occhio_spento"}) {
        CAPTURE(nome);
        ScenaMissione m(DATI, DATI + "/missioni/" + nome + ".toml");
        ComandiBanco invio;
        invio.conferma = true;
        m.passo(invio, 1.0 / 60.0);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        m.passo({}, 1.0 / 60.0);
        CHECK(m.missione().primari_totali() == (std::string(nome) == "colonna_hersfeld" ? 2 : 1));
        CHECK(m.missione().primari_distrutti() == 0);
    }
    const Terreno ter = Terreno::piatto(4001, 100.0, 300.0);
    DifesaAerea d(DATI, DATI + "/scenari/slice_fulda.toml", ter);
    for (const auto& e : d.elementi())
        if (e.ruolo == "tps43e") {
            const Istanza& i = d.istanze()[e.istanza];
            d.colpo(i.x + 2.0, i.y, i.z, "scoppio");
            break;
        }
    bool rotto = false;
    for (const auto& e : d.elementi()) rotto = rotto || (e.ruolo == "tps43e" && e.distrutto);
    CHECK(rotto);
}


// Lo stato del teatro (nodo 27): quel che si rompe resta rotto da una sortita all'altra, finché non lo riparano
namespace {
using GT = StatoTeatro::Genere;
ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
}  // namespace

TEST_CASE("teatro: lo stato va e viene in testo; col tempo si ripara") {
    StatoTeatro s;
    CHECK(s.vuoto());
    s.aggiungi({GT::elemento, "PAR", "", "par", 0.5, 12.0});
    s.aggiungi({GT::elemento, "PAR", "", "par", 0.9, 12.0});   // lo stesso pezzo non si perde due volte
    s.aggiungi({GT::struttura, "17", "Deposito di Eichhof", "serbatoio", 0.5, 336.0});
    s.ritardi_h["Colonna"] = 1.5;
    s.ora_h = 5.25, s.sortite = 1;
    CHECK(s.perdite.size() == 2);
    const StatoTeatro r = StatoTeatro::da_testo(s.in_testo());
    CHECK(r.in_testo() == s.in_testo());
    CHECK(r.perso(GT::struttura, "17"));
    CHECK(r.strutture_perse("Deposito di Eichhof") == 1);
    CHECK(r.ritardi_h.at("Colonna") == doctest::Approx(1.5));
    StatoTeatro a = r;
    CHECK(a.avanza(1.0) == 0);
    CHECK(a.avanza(11.5) == 1);   // il radar è tornato, il serbatoio no
    CHECK_FALSE(a.perso(GT::elemento, "PAR"));
    CHECK(a.perso(GT::struttura, "17"));
}

TEST_CASE("teatro: al volo dopo quel che è rotto è ancora rotto, e l'avversario ha un radar di meno") {
    VoloProva v(DATI);
    v.imposta_altri_siti(true);
    REQUIRE(v.difesa());
    REQUIRE(v.colonne());
    // tutte le chiavi sono uniche: un pezzo perso è quel pezzo
    std::vector<std::string> nomi;
    for (const auto& e : v.difesa()->elementi()) nomi.push_back(e.nome);
    std::sort(nomi.begin(), nomi.end());
    CHECK(std::adjacent_find(nomi.begin(), nomi.end()) == nomi.end());
    const ElementoSito* par = nullptr;
    for (const auto& e : v.difesa()->elementi())
        if (e.ruolo == "par" && e.posto.empty()) par = &e;
    REQUIRE(par);
    const std::string nome = par->nome;
    const auto strada = v.colonne()->fatta_m(0, 0.0);
    StatoTeatro s;
    s.ora_h = 3.0, s.sortite = 1;
    s.aggiungi({GT::elemento, nome, "", "par", 1.0, 12.0});
    s.aggiungi({GT::mezzo, "0", v.colonne()->colonne()[0].nome, "camion", 1.0, 48.0});
    v.imposta_stato(s);
    REQUIRE(v.difesa());
    bool trovato = false;
    for (const auto& e : v.difesa()->elementi())
        if (e.nome == nome) {
            trovato = true;
            CHECK(e.distrutto);
            CHECK_FALSE(v.difesa()->radar()[static_cast<std::size_t>(e.radar)]->acceso());
            CHECK(v.difesa()->istanze()[e.istanza].relitto);
        }
    CHECK(trovato);
    CHECK(v.colonne()->mezzi()[0].distrutto);
    CHECK(v.colonne()->istanze()[0].relitto);
    CHECK(v.colonne()->fatta_m(0, 0.0) > strada);   // nelle ore passate è andata avanti
    CHECK(v.punti_fuori_uso(false).size() == 2);
    CHECK_FALSE(v.dal_comando().empty());
    // resta tale a ogni partenza
    ComandiBanco rip;
    rip.volo.riparti = true;
    v.passo(rip, 1.0 / 60.0);
    CHECK(v.colonne()->mezzi()[0].distrutto);
    // a guerra nuova torna tutto
    v.imposta_stato({});
    CHECK_FALSE(v.colonne()->mezzi()[0].distrutto);
    CHECK(v.punti_fuori_uso(false).empty());
}

TEST_CASE("teatro: una sortita lascia le perdite e fa passare il tempo; il bersaglio riparato torna buono") {
    VoloProva v(DATI);
    REQUIRE_FALSE(v.istanze_luoghi().empty());
    std::size_t h = 0;
    while (h < v.istanze_luoghi().size() && v.luoghi().proprieta()[h].modello != "hangar") ++h;
    REQUIRE(h < v.istanze_luoghi().size());
    const Istanza i = v.istanze_luoghi()[h];
    v.prova_colpo_strutture(i.x + 1.0, i.y, i.z);
    REQUIRE(v.istanze_luoghi()[h].relitto);
    CHECK(v.fuochi() > 0);   // brucia
    const StatoTeatro s = v.chiudi_sortita(1800.0);
    CHECK(s.sortite == 1);
    CHECK(s.ora_h >= 4.5);
    CHECK(s.perso(GT::struttura, std::to_string(h)));
    CHECK(s.perdite.front().ora_h == doctest::Approx(0.5));
    CHECK(s.perdite.front().ripara_h == doctest::Approx(336.0));
    StatoTeatro dopo = s;
    dopo.avanza(400.0);
    v.imposta_stato(dopo);
    CHECK_FALSE(v.istanze_luoghi()[h].relitto);
}

TEST_CASE("teatro: la rete è un grafo: una centrale sola non spegne niente, i trasformatori sì") {
    VoloProva v(DATI);
    CHECK(v.citta_al_buio().empty());
    const auto& cat = v.luoghi().tutti();
    const auto& pr = v.luoghi().proprieta();
    const auto& nodi = v.luoghi().nodi_rete();
    REQUIRE(nodi.size() > 50);
    // Grafenrheinfeld fuori uso: sala macchine a terra, la rete porta la corrente da altrove
    StatoTeatro s;
    s.sortite = 1;
    int centrale = -1;
    for (int k = 0; k < static_cast<int>(cat.size()); ++k)
        if (cat[static_cast<std::size_t>(k)].nome == "Grafenrheinfeld") centrale = k;
    REQUIRE(centrale >= 0);
    for (std::size_t k = 0; k < pr.size(); ++k)
        if (pr[k].luogo == centrale && pr[k].modello == "sala_macchine") s.aggiungi({GT::struttura, std::to_string(k), cat[static_cast<std::size_t>(centrale)].nome, "edificio", 0.0, 336.0});
    v.imposta_stato(s);
    CHECK(v.citta_al_buio().empty());
    // i trasformatori di tutte le sottostazioni attorno a una città: quella resta al buio
    int citta = -1;
    for (int k = 0; k < static_cast<int>(cat.size()); ++k)
        if (cat[static_cast<std::size_t>(k)].nome == "Fulda") citta = k;
    REQUIRE(citta >= 0);
    StatoTeatro b;
    b.sortite = 1;
    const Luogo& f = cat[static_cast<std::size_t>(citta)];
    int sotto = 0;
    double meglio = 1e18;
    int vicina = -1;
    for (const auto& n : nodi) {
        const Luogo& q = cat[static_cast<std::size_t>(n.luogo)];
        const double d = std::hypot(q.x - f.x, q.y - f.y);
        if (d < meglio) meglio = d, vicina = n.luogo;
        if (d >= 35000.0) continue;
        ++sotto;
        for (std::size_t k = 0; k < pr.size(); ++k)
            if (pr[k].luogo == n.luogo && pr[k].modello == "trasformatore") b.aggiungi({GT::struttura, std::to_string(k), q.nome, "trasformatore", 0.0, 720.0});
    }
    if (sotto == 0)
        for (std::size_t k = 0; k < pr.size(); ++k)
            if (pr[k].luogo == vicina && pr[k].modello == "trasformatore") b.aggiungi({GT::struttura, std::to_string(k), cat[static_cast<std::size_t>(vicina)].nome, "trasformatore", 0.0, 720.0});
    v.imposta_stato(b);
    CHECK(std::binary_search(v.citta_al_buio().begin(), v.citta_al_buio().end(), citta));
    const auto righe = v.dal_comando();
    CHECK(std::any_of(righe.begin(), righe.end(), [](const std::string& r) { return r.find("AL BUIO") != std::string::npos; }));
    // un trasformatore solo su tre regge
    StatoTeatro uno;
    uno.sortite = 1;
    for (std::size_t k = 0; k < pr.size(); ++k)
        if (pr[k].luogo == vicina && pr[k].modello == "trasformatore") {
            uno.aggiungi({GT::struttura, std::to_string(k), cat[static_cast<std::size_t>(vicina)].nome, "trasformatore", 0.0, 720.0});
            break;
        }
    v.imposta_stato(uno);
    CHECK(v.citta_al_buio().empty());
}

TEST_CASE("teatro: le squadre sono poche: prima i radar, una squadra colpita non torna, senza ricambi il pezzo resta") {
    StatoTeatro s;
    s.sortite = 1, s.squadre = 1;
    s.ricambi["radar"] = 1;
    s.aggiungi({GT::struttura, "1", "X", "edificio", 0.0, 2.0});
    s.aggiungi({GT::elemento, "A", "", "hpi", 0.0, 4.0});
    s.aggiungi({GT::elemento, "B", "", "hpi", 0.0, 4.0});
    s.avanza(0.25);
    CHECK(s.perdite[1].in_lavoro);        // il radar, non l'edificio che durerebbe meno
    CHECK_FALSE(s.perdite[0].in_lavoro);
    CHECK_FALSE(s.perdite[2].in_lavoro);  // una squadra sola
    CHECK(s.ricambi["radar"] == 0);
    s.avanza(4.0);
    CHECK_FALSE(s.perso(GT::elemento, "A"));
    CHECK(s.perso(GT::struttura, "1"));   // ora tocca all'edificio: il secondo radar non ha ricambi
    s.avanza(3.0);
    CHECK_FALSE(s.perso(GT::struttura, "1"));
    s.avanza(500.0);
    CHECK(s.perso(GT::elemento, "B"));
    // in volo: il camion sta lì, e una bomba lo porta via
    VoloProva v(DATI);
    std::string par;
    for (const auto& e : v.difesa()->elementi())
        if (e.ruolo == "par" && e.posto.empty()) par = e.nome;
    StatoTeatro c;
    c.sortite = 1, c.squadre = 2;
    c.aggiungi({GT::elemento, par, "", "par", 0.0, 12.0});
    c.avanza(0.25);
    v.imposta_stato(c);
    REQUIRE(v.squadre_al_lavoro().size() == 1);
    const Istanza i = v.squadre_al_lavoro()[0];
    v.prova_colpo_vicino(i.x, i.y, i.z);
    CHECK(v.squadre_al_lavoro()[0].relitto);
    const StatoTeatro dopo = v.chiudi_sortita(600.0);
    CHECK(dopo.squadre == 1);
    CHECK(dopo.perdite.size() == 1);
}

TEST_CASE("teatro: l'ora va avanti col Sole, si parte anche di notte, e la data sull'ordine cambia") {
    CHECK(posizione_sole(290, 12.0, 50.5, 10.0).el_gradi == doctest::Approx(30.0).epsilon(0.03));
    CHECK(posizione_sole(290, 7.0, 50.5, 10.0).el_gradi < 5.0);
    CHECK(posizione_sole(290, 9.0, 50.5, 10.0).az_gradi < 150.0);    // al mattino a sud-est
    CHECK(posizione_sole(290, 15.0, 50.5, 10.0).az_gradi > 210.0);   // il pomeriggio a sud-ovest
    CHECK(posizione_sole(290, 22.0, 50.5, 10.0).el_gradi < 0.0);
    // una sortita alle 14:45, più 4 ore e mezza: le 19:15. Di notte si parte: nessuna attesa
    VoloProva v(DATI);
    v.imposta_ora(14.75 * 3600.0);
    const StatoTeatro s = v.chiudi_sortita(1800.0);
    CHECK(s.inizio_h == doctest::Approx(14.75));
    CHECK(s.orologio_h() == doctest::Approx(19.25).epsilon(0.01));
    Terreno t = Terreno::piatto(101, 1000.0, 300.0);
    DatiMissione d = DatiMissione::carica(FILE_MISSIONE, t);
    d.quando(24.0 + 8.5);
    CHECK(d.data == "18 ottobre 1986");
    CHECK(d.giorno_anno == 291);
    CHECK(std::any_of(d.righe.begin(), d.righe.end(), [](const std::string& r) { return r.find("18 ottobre") != std::string::npos; }));
    d.quando(15.0 * 24.0 + 9.5);
    CHECK(d.data == "1 novembre 1986");
    CHECK(d.mese == 11);
    CHECK(d.ora[0] == 9);
    CHECK(d.ora[1] == 30);
}

TEST_CASE("teatro: le macchine sono poche: un abbattimento è per sempre, un motore colpito sta in officina, il rappezzo resta") {
    VoloProva v(DATI);
    StatoTeatro s = v.chiudi_sortita(600.0);
    REQUIRE(s.flotta.size() == 4);
    CHECK(s.macchine_rimaste() == 4);
    CHECK(s.flotta[0].pronta_h <= s.ora_h);
    // schegge sul rivestimento e su un motore: la 1 resta in officina, si parte con la 2
    v.imposta_stato(s);
    CHECK(v.macchina_in_volo() == 1);
    v.sistemi_prova().colpisci(SistemiAereo::Sistema::rivestimento, const_cast<Aereo&>(v.aereo()));
    v.sistemi_prova().colpisci(SistemiAereo::Sistema::motore1, const_cast<Aereo&>(v.aereo()));
    const StatoTeatro r = v.chiudi_sortita(600.0);
    CHECK(r.flotta[0].sigma > 1.0);
    CHECK(r.flotta[0].sigma_fino_h > r.ora_h + 100.0);
    CHECK(r.flotta[0].pronta_h > s.ora_h + 20.0);
    // finita l'officina torna, e porta il rappezzo: la firma non è più quella di prima, ma non è un danno di questo volo
    StatoTeatro dopo = r;
    dopo.avanza(30.0);
    v.imposta_stato(dopo);
    ComandiBanco rip;
    rip.volo.riparti = true;
    v.passo(rip, 1.0 / 60.0);
    CHECK(v.macchina_in_volo() == 1);
    CHECK(v.sistemi().moltiplica_sigma() > 1.0);
    CHECK(v.sistemi().sigma_di_questo_volo() == doctest::Approx(1.0));
    CHECK(v.sistemi().ekran(v.aereo()).empty());
    // perse tutte: la guerra è finita, e la scheda non manda più nessuno
    StatoTeatro zero = dopo;
    for (auto& m : zero.flotta) m.persa = true;
    CHECK(zero.senza_macchine());
    ScenaMissione m(DATI, FILE_MISSIONE);
    m.apri_scelta();
    m.imposta_stato(zero);
    ComandiBanco tasto;
    tasto.mfd_tasto = 1;
    m.passo(tasto, 1.0 / 60.0);
    m.passo(invio(), 1.0 / 60.0);
    CHECK(m.fase() == ScenaMissione::Fase::scelta);
}

TEST_CASE("teatro: un ponte interrotto ferma la colonna che non l'ha passato, e chi è di là va avanti") {
    VoloProva v(DATI);
    REQUIRE(v.colonne());
    const auto& cat = v.luoghi().tutti();
    const auto& pr = v.luoghi().proprieta();
    int ponte = -1;
    std::size_t k_ponte = 0;
    for (std::size_t k = 0; k < pr.size() && ponte < 0; ++k)
        if (pr[k].modello == "ponte_stradale") ponte = pr[k].luogo, k_ponte = k;
    REQUIRE(ponte >= 0);
    StatoTeatro s;
    s.sortite = 1;
    s.aggiungi({GT::struttura, std::to_string(k_ponte), cat[static_cast<std::size_t>(ponte)].nome, "ponte", 0.0, 36.0});
    v.imposta_stato(s);
    const auto& cc = v.colonne()->colonne();
    int bloccate = 0;
    for (int i = 0; i < static_cast<int>(cc.size()); ++i)
        if (cc[static_cast<std::size_t>(i)].blocco_m < 1e17) {
            ++bloccate;
            const double dove = cc[static_cast<std::size_t>(i)].blocco_m;
            CHECK(v.colonne()->fatta_m(i, 1e7) == doctest::Approx(dove));   // resta ferma anche a guerra lunga
            CHECK(v.colonne()->bloccata(i, 1e7));
        }
    CHECK(bloccate > 0);
    const auto righe = v.dal_comando();
    CHECK(std::any_of(righe.begin(), righe.end(), [](const std::string& r) { return r.starts_with("PONTI"); }));
}

TEST_CASE("teatro: una batteria che ha sparato cambia posto; la carta la sa una sortita dopo; il suo sito vecchio sparisce") {
    VoloProva v(DATI);
    v.imposta_altri_siti(true);
    REQUIRE(v.difesa());
    std::string posto;
    double x0 = 0.0, y0 = 0.0;
    for (const auto& e : v.difesa()->elementi())
        if (e.ruolo == "par" && !e.posto.empty() && e.batteria >= 0) {
            posto = e.posto;
            x0 = v.difesa()->istanze()[e.istanza].x, y0 = v.difesa()->istanze()[e.istanza].y;
            break;
        }
    REQUIRE_FALSE(posto.empty());
    StatoTeatro s;
    s.sortite = 1;
    s.spostati.push_back({posto, 12000.0, 3000.0, 0.0, 0.0});
    v.imposta_stato(s);
    bool visto = false;
    for (const auto& e : v.difesa()->elementi())
        if (e.ruolo == "par" && e.posto == posto) {
            visto = true;
            CHECK(v.difesa()->istanze()[e.istanza].x == doctest::Approx(x0 + 12000.0));
            CHECK(v.difesa()->istanze()[e.istanza].y == doctest::Approx(y0 + 3000.0));
            // la carta è ferma a dove era: l'intelligence non lo sa ancora
            const auto sc = v.scarto_noto(e.posto, e.batteria);
            CHECK(sc[0] == doctest::Approx(12000.0));
        }
    CHECK(visto);
    for (const auto& i : v.istanze_luoghi()) CHECK(std::hypot(i.x - x0, i.y - y0) > 400.0);   // i modelli del catalogo non restano lì a fare da esca
    const auto righe = v.dal_comando();
    CHECK(std::any_of(righe.begin(), righe.end(), [](const std::string& r) { return r.starts_with("BATTERIE MOSSE"); }));
    // chiusa la sortita, si sa
    const StatoTeatro dopo = v.chiudi_sortita(600.0);
    REQUIRE(dopo.spostamento(posto));
    CHECK(dopo.spostamento(posto)->noto_dx == doctest::Approx(12000.0));
}

TEST_CASE("teatro: un deposito fuori uso ferma le colonne NATO vicine; quelle nostre vanno avanti") {
    VoloProva v(DATI);
    REQUIRE(v.colonne());
    std::vector<double> prima;
    StatoTeatro s;
    s.sortite = 1;
    const auto& cat = v.luoghi().tutti();
    int dep = -1;
    for (int k = 0; k < static_cast<int>(cat.size()); ++k)
        if (cat[static_cast<std::size_t>(k)].segno == "deposito") dep = k;
    REQUIRE(dep >= 0);
    const auto& pr = v.luoghi().proprieta();
    for (std::size_t k = 0; k < pr.size(); ++k)
        if (pr[k].luogo == dep && pr[k].modello == "serbatoio") s.aggiungi({GT::struttura, std::to_string(k), cat[static_cast<std::size_t>(dep)].nome, "serbatoio", 0.0, 336.0});
    REQUIRE(s.strutture_perse(cat[static_cast<std::size_t>(dep)].nome) >= 2);
    v.imposta_stato(s);
    int ferme = 0, vanno = 0;
    const Luogo& d = cat[static_cast<std::size_t>(dep)];
    for (const auto& c : v.colonne()->colonne()) {
        const bool vicina = std::hypot(c.punti[0][0] - d.x, c.punti[0][1] - d.y) < 60000.0;
        if (c.fazione == "nato" && vicina) {
            CHECK(c.ferma_a_m >= 0.0);
            ++ferme;
        } else {
            CHECK(c.ferma_a_m < 0.0);
            ++vanno;
        }
    }
    CHECK(ferme > 0);
    CHECK(vanno > 0);
    CHECK(v.fuochi() > 0);   // i serbatoi bruciano ancora
}

TEST_CASE("teatro: quel che era già rotto non vale per l'obiettivo, e la scheda non dà l'ordine") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    m.apri_scelta();
    REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
    int porta = -1;
    for (int i = 0; i < static_cast<int>(m.ordini().size()); ++i)
        if (m.ordini()[static_cast<std::size_t>(i)].nome == "Porta aperta") porta = i;
    REQUIRE(porta >= 0);
    CHECK_FALSE(m.ordini()[static_cast<std::size_t>(porta)].gia_fuori_uso);
    // un HPI già fuori uso: di HPI ne resta da fare uno
    VoloProva v(DATI);
    StatoTeatro s;
    s.sortite = 1, s.ora_h = 5.0;
    std::vector<std::string> hpi;
    for (const auto& e : v.difesa()->elementi())
        if (e.ruolo == "hpi" && e.posto.empty()) hpi.push_back(e.nome);
    REQUIRE(hpi.size() == 2);
    s.aggiungi({GT::elemento, hpi[0], "", "hpi", 1.0, 12.0});
    v.imposta_stato(s);
    const DatiMissione dm = DatiMissione::carica(FILE_MISSIONE, v.terreno());
    Missione mi(dm);
    mi.passo(v, 1.0 / 60.0);
    CHECK(mi.primari_totali() == 1);
    CHECK(mi.primari_distrutti() == 0);
    // fuori uso tutt'e due: l'ordine non si dà più, e la scheda dice fra quanto
    s.aggiungi({GT::elemento, hpi[1], "", "hpi", 1.0, 12.0});
    m.imposta_stato(s);
    const auto& voce = m.ordini()[static_cast<std::size_t>(porta)];
    CHECK(voce.gia_fuori_uso);
    CHECK(voce.riparato_fra_h > 0.0);   // una squadra lo rimette in piedi: si fa passare il tempo su una copia
    ComandiBanco tasto;
    tasto.mfd_tasto = porta;
    m.passo(tasto, 1.0 / 60.0);
    m.passo(invio(), 1.0 / 60.0);
    CHECK(m.fase() == ScenaMissione::Fase::scelta);   // l'ordine non parte
    // R due volte: una guerra nuova, e l'ordine torna buono
    ComandiBanco rip;
    rip.volo.riparti = true;
    m.passo(rip, 1.0 / 60.0);
    CHECK_FALSE(m.stato_teatro().vuoto());
    m.passo(rip, 1.0 / 60.0);
    CHECK(m.stato_teatro().vuoto());
    CHECK_FALSE(m.ordini()[static_cast<std::size_t>(porta)].gia_fuori_uso);
    m.passo(invio(), 1.0 / 60.0);
    CHECK(m.fase() == ScenaMissione::Fase::briefing);
}

TEST_CASE("opzioni: la pagina si apre dalla scheda, cambia le cose, torna con Esc, e la scelta resta") {
    const std::string cartella = (std::filesystem::temp_directory_path() / "prizrak_prova_opzioni").string();
    std::filesystem::remove_all(cartella);
    const auto clic = [](int x, int y) {
        ComandiBanco c;
        c.clic = {ClicSchermo::Tipo::sinistro, x, y};
        return c;
    };
    {
        ScenaMissione m(DATI, FILE_MISSIONE);
        m.salva_replay_in(cartella);
        m.apri_scelta();
        REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
        CHECK(m.aiuti());
        // dalla riga in fondo alla scheda; Esc qui non esce dal gioco
        m.passo(clic(mezzo_x(ordini::OPZIONI), mezzo_y(ordini::OPZIONI)), 1.0 / 60.0);
        REQUIRE(m.fase() == ScenaMissione::Fase::opzioni);
        CHECK(m.ingrandita());
        PaginaOpzioni& g = *m.pagina_opzioni();
        const auto riga = [&](const char* nome) -> const PaginaOpzioni::Voce& {
            for (const auto& v : g.voci())
                if (v.nome == nome) return v;
            FAIL("manca la voce");
            return g.voci().front();
        };
        // ogni voce sta sul foglio, a sinistra della prova, e nessuna sopra l'altra
        for (std::size_t i = 0; i < g.voci().size(); ++i) {
            CHECK_FALSE(g.voci()[i].descrizione.empty());
            CHECK(g.voci()[i].r.x + g.voci()[i].r.w <= PaginaOpzioni::PROVA.x);
            CHECK(g.voci()[i].r.y + g.voci()[i].r.h <= TAVOLA.y + 396);
            if (i > 0 && g.voci()[i].scheda == g.voci()[i - 1].scheda) CHECK(g.voci()[i].r.y >= g.voci()[i - 1].r.y + g.voci()[i - 1].r.h);
        }
        // i cartellini
        const auto& ca = riga("CARTELLINI DI AIUTO");
        m.passo(clic(ca.r.x + 300, ca.r.y + 4), 1.0 / 60.0);
        CHECK_FALSE(m.aiuti());
        CHECK(ca.valore() == "SPENTI");
        // a sinistra del valore indietro, a destra avanti: arriva fino alla torretta in volo
        const Rettangolo sc = PaginaOpzioni::linguetta(PaginaOpzioni::torretta);
        m.passo(clic(sc.x + 5, sc.y + 5), 1.0 / 60.0);
        REQUIRE(g.scheda() == PaginaOpzioni::torretta);
        const auto& vm = riga("VELOCITÀ MASSIMA");
        m.passo(clic(PaginaOpzioni::X_FINE - 4, vm.r.y + 4), 1.0 / 60.0);
        CHECK(m.volo().regolazioni_brandeggio().fondo_scala == doctest::Approx(1.5));
        m.passo(clic(PaginaOpzioni::X_VALORE + 4, vm.r.y + 4), 1.0 / 60.0);
        m.passo(clic(PaginaOpzioni::X_VALORE + 4, vm.r.y + 4), 1.0 / 60.0);
        CHECK(m.volo().regolazioni_brandeggio().fondo_scala == doctest::Approx(0.75));
        // la zona morta è vera: la prova si muove col comando, e sotto la zona no
        ComandiBanco asse;
        asse.brandeggio.asse_x = 0.03;
        const double x0 = g.prova_x();
        m.passo(asse, 1.0);
        CHECK(g.prova_x() == doctest::Approx(x0));
        asse.brandeggio.asse_x = 1.0;
        m.passo(asse, 0.2);
        CHECK(g.prova_x() == doctest::Approx(x0 + 0.15));
        CHECK(g.velocita_asse(1.0) == doctest::Approx(0.75));
        CHECK(g.velocita_asse(0.03) == 0.0);
        CHECK(g.velocita_asse(0.5) < 0.5 * 0.75);   // la curva: a metà corsa meno di metà
        // F10 passa dalle opzioni, e resta
        m.cambia_uscita();
        CHECK_FALSE(m.opzioni()->uscita_nitida);
        // Esc torna alla scheda, e di lì in volo: spenti, niente cartellino
        ComandiBanco esc;
        esc.indietro = true;
        m.passo(esc, 1.0 / 60.0);
        REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
        m.passo(invio(), 1.0 / 60.0);
        m.passo(invio(), 1.0 / 60.0);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        ComandiBanco vista;
        vista.vista = "basso";
        m.passo(vista, 1.0 / 60.0);
        const Rettangolo vz = m.volo().cockpit().zona("basso", "volo");
        m.puntatore({vz.x + 80, vz.y + 44, 5.0});
        CHECK(m.volo().aiuto_al_puntatore().empty());
        // il tasto li riaccende, in volo; l'attesa scelta vale
        ComandiBanco tasto;
        tasto.aiuti = true;
        m.passo(tasto, 1.0 / 60.0);
        CHECK(m.aiuti());
        m.puntatore({vz.x + 80, vz.y + 44, 0.6});
        CHECK_FALSE(m.volo().aiuto_al_puntatore().empty());
        m.opzioni_gioco().attesa_aiuto_s = 2.0;
        m.puntatore({vz.x + 80, vz.y + 44, 0.6});
        CHECK(m.volo().aiuto_al_puntatore().empty());
        m.opzioni_gioco().attesa_aiuto_s = 0.5;
        m.passo(tasto, 1.0 / 60.0);
        CHECK_FALSE(m.aiuti());
    }
    // la partita dopo si ricorda
    {
        ScenaMissione dopo(DATI, FILE_MISSIONE);
        dopo.salva_replay_in(cartella);
        dopo.apri_scelta();
        CHECK_FALSE(dopo.aiuti());
        CHECK_FALSE(dopo.opzioni()->uscita_nitida);
        CHECK(dopo.volo().regolazioni_brandeggio().fondo_scala == doctest::Approx(0.75));
        // VALORI DI SERIE riporta tutto com'era
        dopo.passo(clic(mezzo_x(ordini::OPZIONI), mezzo_y(ordini::OPZIONI)), 1.0 / 60.0);
        dopo.passo(clic(PaginaOpzioni::SERIE.x + 5, PaginaOpzioni::SERIE.y + 5), 1.0 / 60.0);
        CHECK(dopo.aiuti());
        CHECK(dopo.opzioni()->uscita_nitida);
        CHECK(dopo.volo().regolazioni_brandeggio().fondo_scala == doctest::Approx(1.0));
    }
    // un file sbagliato non ferma niente: si tiene quel che capisce
    {
        std::ofstream f(cartella + "/opzioni.txt");
        f << "volume=3\nzona_morta=9\nesponente=abc\nriga strana\n";
    }
    const Opzioni q = Opzioni::leggi(cartella + "/opzioni.txt", Opzioni{});
    CHECK(q.volume == 3);
    CHECK(q.brandeggio.zona_morta == doctest::Approx(0.06));
    CHECK(q.brandeggio.esponente == doctest::Approx(2.0));
    std::filesystem::remove_all(cartella);
    // niente passa dal nastro
    ComandiBanco c;
    c.aiuti = c.opzioni = true;
    CHECK_FALSE(RegistroComandi::puliti(c).aiuti);
    CHECK_FALSE(RegistroComandi::puliti(c).opzioni);
}

namespace {
// Una piattaforma finta: un joystick e i tasti da premere a comando
struct ServiziFinti final : ServiziIngressi {
    StatoDispositivo stick{"Thrustmaster T.A320 Pilot", {0.0, 0.0, 0.0, 0.0}, std::vector<bool>(17, false), 0, 0};
    int tasto = -1, salvati = 0;
    bool cattura_accesa = false;
    std::string ultimo_file;
    Comandi applicati;
    std::string nome_tasto(int sc) const override { return "T" + std::to_string(sc); }
    std::vector<StatoDispositivo> dispositivi() const override { return {stick}; }
    void applica(const Comandi& c) override { applicati = c; }
    void cattura(bool si) override { cattura_accesa = si; }
    int tasto_catturato() override {
        const int t = tasto;
        tasto = -1;
        return t;
    }
    bool salva(const Comandi&, const std::string& p) override {
        ++salvati;
        ultimo_file = p;
        return true;
    }
    bool carica(const std::string&, Comandi&) override { return false; }
};
}  // namespace

TEST_CASE("opzioni: tasti e pulsanti si assegnano premendoli, gli assi muovendoli, e la mascherina li segue") {
    const std::string cartella = (std::filesystem::temp_directory_path() / "prizrak_prova_assegna").string();
    std::filesystem::remove_all(cartella);
    Opzioni o;
    PaginaOpzioni g(o, o);
    ServiziFinti s;
    Comandi c;
    c.tastiera.tasti[5] = Azione::baie;     // B
    c.tastiera.tasti[15] = Azione::laser;   // L
    c.tastiera.tasti[41] = Azione::esci;
    MappaJoystick generico;
    c.joystick.push_back(generico);
    g.collega(&s, &c, c, cartella);
    CHECK(std::filesystem::exists(g.file_mascherina()));   // nasce da sola
    const double dt = 1.0 / 60.0;
    const auto clic = [](int x, int y) {
        ComandiBanco q;
        q.clic = {ClicSchermo::Tipo::sinistro, x, y};
        return q;
    };
    g.scegli_scheda(PaginaOpzioni::comandi);
    const auto righe = g.righe_comandi();
    const auto indice = [&](Azione a) {
        for (std::size_t i = 0; i < righe.size(); ++i)
            if (righe[i].azione == a) return static_cast<int>(i);
        FAIL("manca l'azione");
        return 0;
    };
    // porta in vista una riga con le frecce
    const auto vai = [&](Azione a) {
        ComandiBanco giu;
        const int bersaglio = indice(a);
        while (g.riga_scelta() != bersaglio) {
            giu.volo.dir_y = g.riga_scelta() < bersaglio ? 1 : -1;
            g.passo(giu, dt);
            g.passo({}, dt);
        }
        return PaginaOpzioni::Y_LISTA + (bersaglio - g.prima_riga()) * PaginaOpzioni::ALTEZZA_RIGA + 3;
    };
    int y = vai(Azione::sgancio);
    g.passo(clic(PaginaOpzioni::X_TASTO + 5, y), dt);
    REQUIRE(g.cattura() == PaginaOpzioni::Cattura::tasto);
    CHECK(s.cattura_accesa);
    // un tasto libero: si assegna, si applica, si salva
    s.tasto = 9;   // F
    g.passo({}, dt);
    CHECK_FALSE(g.in_cattura());
    CHECK_FALSE(s.cattura_accesa);
    CHECK(c.tastiera.tasti.at(9) == Azione::sgancio);
    CHECK(s.applicati.tastiera.tasti.at(9) == Azione::sgancio);
    CHECK(s.ultimo_file == cartella + "/comandi.toml");
    CHECK(g.nome_profilo() == "PERSONALE");
    // un tasto già preso: lo perde l'altra azione, e lo si dice
    g.passo(clic(PaginaOpzioni::X_TASTO + 5, y), dt);
    s.tasto = 15;  // L, del laser
    g.passo({}, dt);
    CHECK(c.tastiera.tasti.at(15) == Azione::sgancio);
    CHECK(g.messaggio().find("LASER") != std::string::npos);
    // Esc è fisso: annulla, e non si può rubare
    g.passo(clic(PaginaOpzioni::X_TASTO + 5, y), dt);
    s.tasto = 41;
    g.passo({}, dt);
    CHECK_FALSE(g.in_cattura());
    CHECK(c.tastiera.tasti.at(41) == Azione::esci);
    // Backspace toglie tutti i tasti di quell'azione
    g.passo(clic(PaginaOpzioni::X_TASTO + 5, y), dt);
    s.tasto = 42;
    g.passo({}, dt);
    CHECK_FALSE(c.tastiera.tasti.contains(9));
    CHECK_FALSE(c.tastiera.tasti.contains(15));
    CHECK(c.tastiera.tasti.at(5) == Azione::baie);
    // il pulsante: col profilo generico ne nasce uno suo, e quello generico non cambia
    y = vai(Azione::baie);
    g.passo(clic(PaginaOpzioni::X_PULSANTE + 5, y), dt);
    REQUIRE(g.cattura() == PaginaOpzioni::Cattura::pulsante);
    s.stick.pulsanti[6] = true;
    g.passo({}, dt);
    s.stick.pulsanti[6] = false;
    CHECK_FALSE(g.in_cattura());
    REQUIRE(c.joystick.size() == 2);
    CHECK(c.joystick[0].nome == "Thrustmaster T.A320 Pilot");
    CHECK(c.joystick[0].pulsanti.at(6) == Azione::baie);
    CHECK(c.joystick[1].pulsanti.empty());
    // un pulsante già premuto quando comincia l'attesa non conta: il 17 del TCA resta giù con la leva in fondo
    y = vai(Azione::laser);
    s.stick.pulsanti[16] = true;
    g.passo(clic(PaginaOpzioni::X_PULSANTE + 5, y), dt);
    g.passo({}, dt);
    CHECK(g.in_cattura());
    s.stick.pulsanti[2] = true;
    g.passo({}, dt);
    CHECK_FALSE(g.in_cattura());
    CHECK(c.joystick[0].pulsanti.at(2) == Azione::laser);
    CHECK_FALSE(c.joystick[0].pulsanti.contains(16));
    // l'asse: si assegna muovendolo, e dalla sinistra si inverte
    g.scegli_scheda(PaginaOpzioni::joystick);
    const PaginaOpzioni::Voce* man = nullptr;
    for (const auto& v : g.voci())
        if (v.nome == "MANETTA") man = &v;
    REQUIRE(man != nullptr);
    g.passo(clic(PaginaOpzioni::X_FINE - 4, man->r.y + 4), dt);
    REQUIRE(g.cattura() == PaginaOpzioni::Cattura::asse);
    g.passo({}, dt);
    CHECK(g.in_cattura());
    s.stick.assi[3] = -0.9;
    g.passo({}, dt);
    CHECK_FALSE(g.in_cattura());
    CHECK(c.joystick[0].asse_manetta == 3);
    const bool inv = c.joystick[0].inverti_manetta;
    g.passo(clic(PaginaOpzioni::X_VALORE + 4, man->r.y + 4), dt);
    CHECK(c.joystick[0].inverti_manetta != inv);
    // salva una copia, e torna ai comandi di serie
    g.passo(clic(PaginaOpzioni::COPIA.x + 5, PaginaOpzioni::COPIA.y + 5), dt);
    CHECK(s.ultimo_file == cartella + "/profili/profilo_1.toml");
    g.passo(clic(PaginaOpzioni::SERIE.x + 5, PaginaOpzioni::SERIE.y + 5), dt);
    CHECK(g.nome_profilo() == "DI SERIE");
    CHECK(c.tastiera.tasti.at(15) == Azione::laser);
    CHECK(c.joystick.size() == 1);
    CHECK(s.applicati.joystick.size() == 1);
    std::filesystem::remove_all(cartella);
    // Il foglio: tre pagine A4, ogni tasto assegnato col suo nome, e il PDF è fatto bene
    Comandi q;
    q.tastiera.tasti[5] = Azione::baie;
    q.tastiera.tasti[58] = Azione::vista_frontale;   // F1
    q.tastiera.tasti[96] = Azione::brandeggio_su;    // Keypad 8
    q.joystick.push_back({});
    q.joystick.back().pulsanti[0] = Azione::sgancio;
    const Mascherina m = Mascherina::crea(q, true, "PROVA");
    REQUIRE(m.fogli.size() == 3);
    const auto c_e = [&](std::size_t foglio, const std::string& t) {
        for (const auto& x : m.fogli[foglio].testi)
            if (x.s == t) return true;
        return false;
    };
    CHECK(c_e(0, "BAIE"));
    CHECK(c_e(0, "FRONTALE"));
    CHECK(c_e(0, "MIRA SU"));
    CHECK(c_e(0, "È"));                  // la scritta italiana di [
    CHECK(c_e(1, "MIRA SU"));
    CHECK(c_e(2, "PULSANTE 1"));
    CHECK(Mascherina::crea(q, false, "").fogli[0].testi.size() == m.fogli[0].testi.size());
    for (const auto& f : m.fogli)
        for (const auto& r : f.rett) {
            CHECK(r.x >= 0.0);
            CHECK(r.x + r.w <= 297.0);
            CHECK(r.y + r.h <= 210.0);
        }
    const std::string pdf = m.pdf();
    CHECK(pdf.rfind("%PDF-1.4", 0) == 0);
    CHECK(pdf.find("/Count 3") != std::string::npos);
    CHECK(pdf.find("%%EOF") != std::string::npos);
    CHECK(m.svg(0).find("width=\"297mm\"") != std::string::npos);
}

TEST_CASE("teatro: dalla scheda le sortite si seguono, e il nastro porta con sé il mondo in cui è partito") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    m.apri_scelta();
    REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
    m.passo(invio(), 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(m.stato_teatro().vuoto());
    m.passo(invio(), 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    // si chiude la sortita: passa il tempo
    ComandiBanco fine;
    fine.fine_missione = true;
    for (int i = 0; i < 60; ++i) m.passo(i < 59 ? ComandiBanco{} : fine, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.stato_teatro().sortite == 1);
    CHECK(m.stato_teatro().ora_h >= 4.0);
    REQUIRE(m.stato_teatro().flotta.size() == 4);
    m.passo(invio(), 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
    // la seconda, con un radar in meno: il nastro la rifà uguale
    StatoTeatro s = m.stato_teatro();
    VoloProva guida(DATI);
    for (const auto& e : guida.difesa()->elementi())
        if (e.ruolo == "cwar" && e.posto.empty()) s.aggiungi({GT::elemento, e.nome, "", "cwar", 1.0, 12.0});
    m.imposta_stato(s);
    m.passo(invio(), 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    m.passo(invio(), 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    CHECK(m.registro().testa.stato == s.in_testo());
    for (int i = 0; i < 1300; ++i) m.passo(i < 1299 ? ComandiBanco{} : fine, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    const RegistroComandi l = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(l.testa.stato == s.in_testo());
    ScenaReplay r(DATI, l);
    r.completa();
    CHECK_FALSE(r.divergenza());
    r.salta(r.durata());
    r.completa();
    CHECK(r.impronta() == m.registro().testa.impronta_finale);
    CHECK(r.dal_vivo().stato_teatro().in_testo() == s.in_testo());   // il replay non cambia la guerra
}

TEST_CASE("notte: Sole e Luna veri; il 17 ottobre 1986 c'è l'eclissi; di giorno la scena è quella di sempre") {
    // la Luna è piena proprio all'ora dell'eclissi vera, 19:18 UT, e alta sull'orizzonte
    const auto piena = posizione_luna(290, 20.3, 50.5, 10.0);
    CHECK(piena.fase_gradi < 3.0);
    CHECK(piena.el_gradi > 15.0);
    CHECK(posizione_luna(297, 20.3, 50.5, 10.0).fase_gradi > 60.0);   // una settimana dopo, verso il quarto
    // i lux del dossier 07 §8.2 e §8.3
    CHECK(lux_sole(-6.0) == doctest::Approx(3.41));
    CHECK(lux_sole(-12.0) == doctest::Approx(0.00806));
    CHECK(lux_luna(60.0, 0.0) == doctest::Approx(0.22).epsilon(0.05));
    CHECK(lux_luna(30.0, 90.0) == doctest::Approx(0.0097).epsilon(0.1));
    CHECK(lux_luna(-5.0, 0.0) == doctest::Approx(0.0));
    VoloProva v(DATI);
    const std::uint8_t cielo_giorno = static_cast<std::uint8_t>(v.palette().rgb(blocco::CIELO)[2]);
    v.imposta_sole(290, 12.0, 50.5, 10.0);
    CHECK_FALSE(v.di_notte());
    CHECK(v.lux() > 10000.0);
    CHECK(v.testo_cielo().starts_with("SOLE"));
    CHECK(v.palette().rgb(blocco::CIELO)[2] == cielo_giorno);
    // di notte la palette cambia, e l'eclissi toglie quasi tutta la luna
    v.imposta_sole(290, 23.5, 50.5, 10.0);
    CHECK(v.di_notte());
    const double con_luna = v.lux();
    CHECK(con_luna == doctest::Approx(0.18).epsilon(0.3));
    CHECK(v.testo_cielo().starts_with("LUNA PIENA"));
    CHECK(v.palette().rgb(blocco::CIELO)[2] != cielo_giorno);
    v.imposta_sole(290, 20.3, 50.5, 10.0);
    CHECK(v.lux() < con_luna / 100.0);
    CHECK(v.testo_cielo() == "LUNA IN ECLISSE");
    // il giorno dopo, stessa ora, eclissi finita
    v.imposta_sole(291, 21.0, 50.5, 10.0);
    CHECK(v.testo_cielo() != "LUNA IN ECLISSE");
    // di nuovo il giorno: tutto come prima
    v.imposta_sole(290, 12.0, 50.5, 10.0);
    CHECK(v.palette().rgb(blocco::CIELO)[2] == cielo_giorno);
}

TEST_CASE("notte: la TV è cieca, il canale BL vede ma non di giorno; il campo cambia col canale") {
    VoloProva v(DATI);
    v.imposta_sole(290, 12.0, 50.5, 10.0);
    CHECK(v.fattore_canale() == doctest::Approx(1.0));
    v.cambia_canale();
    CHECK(v.canale_bl());
    CHECK(v.fattore_canale() == doctest::Approx(0.0));   // di giorno l'intensificatore si acceca
    v.imposta_sole(290, 23.5, 50.5, 10.0);
    CHECK(v.fattore_canale() > 0.8);                      // Luna piena
    CHECK(v.campo_vista() <= 7.3);
    v.azzera_interfaccia();
    CHECK(v.fattore_canale() == doctest::Approx(0.0));
    // nell'eclissi il BL c'è, ma con poco
    v.cambia_canale();
    v.imposta_sole(290, 20.3, 50.5, 10.0);
    CHECK(v.fattore_canale() < 0.5);
    CHECK(v.fattore_canale() >= 0.25);
    // i disegni reggono, e il decollo riparte da TV
    Tela t;
    ComandiBanco tor;
    tor.torretta = true;
    v.passo(tor, 1.0 / 60.0);
    for (int i = 0; i < 5 * 60; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    ComandiBanco sens;
    sens.vista = "sensore";
    v.passo(sens, 1.0 / 60.0);
    v.disegna(t, 1.0, {});
    v.azzera_interfaccia();
    CHECK_FALSE(v.canale_bl());
}

TEST_CASE("notte: le luci a terra: le città di notte sì e di giorno no, oscurate in guerra, spente senza corrente") {
    VoloProva v(DATI);
    v.imposta_partenza(50.56, 9.68, 800.0, 90.0);   // sopra Fulda
    Tela t;
    v.imposta_sole(290, 12.0, 50.5, 10.0);
    v.disegna(t, 1.0, {});
    CHECK(v.luci_a_terra() == 0);
    v.imposta_sole(290, 23.5, 50.5, 10.0);
    v.disegna(t, 1.0, {});
    const int pace = v.luci_a_terra();
    CHECK(pace > 100);
    StatoTeatro s;
    s.sortite = 1, s.guerra_aperta = true;
    v.imposta_stato(s);
    v.disegna(t, 1.0, {});
    const int guerra = v.luci_a_terra();
    CHECK(guerra < pace);
    CHECK(guerra > 0);
    // i trasformatori attorno a Fulda: quella città si spegne
    const auto& cat = v.luoghi().tutti();
    const auto& pr = v.luoghi().proprieta();
    const Luogo* f = nullptr;
    for (const auto& l : cat)
        if (l.nome == "Fulda") f = &l;
    REQUIRE(f);
    StatoTeatro b;
    b.sortite = 1, b.guerra_aperta = true;
    for (const auto& n : v.luoghi().nodi_rete()) {
        const Luogo& q = cat[static_cast<std::size_t>(n.luogo)];
        if (std::hypot(q.x - f->x, q.y - f->y) >= 35000.0) continue;
        for (std::size_t k = 0; k < pr.size(); ++k)
            if (pr[k].luogo == n.luogo && pr[k].modello == "trasformatore") b.aggiungi({StatoTeatro::Genere::struttura, std::to_string(k), q.nome, "trasformatore", 0.0, 720.0});
    }
    v.imposta_stato(b);
    v.disegna(t, 1.0, {});
    if (!v.citta_al_buio().empty()) CHECK(v.luci_a_terra() < guerra);
}

TEST_CASE("notte: la scheda dà ordini di notte e l'ora è sul foglio; il nastro di notte si rifà uguale") {
    ScenaMissione m(DATI, DATI + "/missioni/cintura_nord.toml");
    CHECK(m.dati_missione().ora[0] == 21);
    CHECK(m.volo().di_notte());
    m.passo(invio(), 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    CHECK(m.volo().di_notte());
    for (int i = 0; i < 600; ++i) m.passo(ComandiBanco{}, 1.0 / 60.0);
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    ScenaReplay r(DATI, RegistroComandi::da_byte(m.registro().in_byte()));
    r.completa();
    CHECK_FALSE(r.divergenza());
    r.salta(r.durata());
    r.completa();
    CHECK(r.impronta() == m.registro().testa.impronta_finale);
}

TEST_CASE("notte, nodo 35: il cielo va avanti in volo, anche sul nastro") {
    VoloProva v(DATI);
    // dieci minuti di volo diritto passano sopra la batteria: dal nodo 74 le schegge del MIM-23B lo fermerebbero, e qui si prova il cielo
    RegoleVolo r0;
    r0.danni = 2;
    v.imposta_regole(r0);
    // al tramonto del 17 ottobre: dieci minuti di volo si vedono
    v.imposta_sole(290, 17.5, 50.5, 10.0);
    const double prima = v.sole_gradi();
    for (int i = 0; i < 36000; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    CHECK(v.sole_gradi() < prima - 1.0);
    CHECK(v.ora_cielo() == doctest::Approx(17.5 + 1.0 / 6.0).epsilon(0.001));
    // ripartire riporta l'ora della missione
    ComandiBanco r;
    r.volo.riparti = true;
    v.passo(r, 1.0 / 60.0);
    CHECK(v.ora_cielo() == doctest::Approx(17.5));
}

TEST_CASE("notte, nodo 35: la taratura viene dalla legge di Ward, sale con la luce e non ha salti") {
    VoloProva v(DATI);
    double prima = -1.0;
    for (const double lux : {0.0002, 0.002, 0.02, 0.25, 1.0, 3.4, 79.0, 759.0}) {
        const double l = v.livello_per_lux(lux);
        CHECK(l >= prima);
        prima = l;
    }
    // Luna piena: il terreno appena sopra il nero. Le stelle: il nero dello schermo
    CHECK(v.livello_per_lux(0.25) > v.livello_per_lux(0.002) + 0.3);
    CHECK(v.livello_per_lux(0.25) < 5.0);
    // dal crepuscolo alla notte, ogni mezzo grado: niente salti di luce
    double l0 = -1.0;
    for (double ora = 17.0; ora < 20.0; ora += 1.0 / 60.0) {
        v.imposta_sole(290, ora, 50.5, 10.0);
        const double l = v.livello_terreno();
        if (l0 >= 0.0) CHECK(std::abs(l - l0) < 3.0);
        l0 = l;
    }
}

TEST_CASE("notte, nodo 35: il bilancio termico torna coi conti del dossier 07, e il crossover viene da sé") {
    ModelloTermico m;
    m.calcola(196, 50.0, 15.0, ModelloTermico::Clima{12.0, 25.0, 0.70, 2.0});
    // §6.6, luglio, 50°N, sereno, vento 2: alle 12 e alle 4, entro 3 K
    CHECK(m.temperatura(ModelloTermico::corazza, 12.0) == doctest::Approx(52.9).epsilon(0.06));
    CHECK(m.temperatura(ModelloTermico::erba, 12.0) == doctest::Approx(30.1).epsilon(0.1));
    CHECK(m.temperatura(ModelloTermico::asfalto, 12.0) == doctest::Approx(47.9).epsilon(0.06));
    CHECK(m.temperatura(ModelloTermico::corazza, 4.0) == doctest::Approx(8.7).epsilon(0.2));
    // corazza contro erba: il crossover del mattino è dopo l'alba: 06:20 nel dossier
    double h = 4.0;
    while (h < 12.0 && m.temperatura(ModelloTermico::corazza, h) < m.temperatura(ModelloTermico::erba, h)) h += 1.0 / 6.0;
    CHECK(h > 5.8);
    CHECK(h < 7.2);
}

TEST_CASE("notte, nodo 35: il termico va raffreddato, ha la sua bombola e non guarda la luce") {
    VoloProva v(DATI);
    v.imposta_sole(290, 23.5, 50.5, 10.0);
    v.cambia_canale();
    v.cambia_canale();
    CHECK(v.canale_ir());
    CHECK(v.campo_vista() == doctest::Approx(3.0));
    CHECK(v.fattore_canale() == doctest::Approx(0.0));
    CHECK(v.avviso_termico() == "SPENTO");
    const double bombola = v.ir_bombola_s();
    v.cambia_termico();
    for (int i = 0; i < 60 * 60; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    CHECK(v.avviso_termico().rfind("RAFFR", 0) == 0);
    CHECK_FALSE(v.ir_pronto());
    CHECK(v.ir_bombola_s() == doctest::Approx(bombola - 60.0).epsilon(0.01));
    for (int i = 0; i < 241 * 60; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    if (!v.ir_guasto()) {
        CHECK(v.ir_pronto());
        CHECK(v.fattore_canale() == doctest::Approx(1.0));
        // spento, si riscalda: va raffreddato di nuovo, e il gas non torna
        v.cambia_termico();
        const double resta = v.ir_bombola_s();
        for (int i = 0; i < 60 * 60; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
        CHECK_FALSE(v.ir_pronto());
        CHECK(v.ir_bombola_s() == doctest::Approx(resta));
    }
    // i disegni reggono su tutte le viste del canale
    Tela t;
    ComandiBanco tor;
    tor.torretta = true;
    v.passo(tor, 1.0 / 60.0);
    for (int i = 0; i < 5 * 60; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    ComandiBanco sens;
    sens.vista = "sensore";
    v.passo(sens, 1.0 / 60.0);
    v.disegna(t, 1.0, {});
}

TEST_CASE("notte, nodo 35: il riconoscimento dipende dal canale e dalla luce") {
    VoloProva v(DATI);
    v.imposta_sole(290, 12.0, 50.5, 10.0);
    const double tv = v.portata_riconosce(3.5, 0.0, 0.0, 300.0);
    v.imposta_sole(290, 23.5, 50.5, 10.0);
    // la TV di notte non riconosce niente
    CHECK(v.portata_riconosce(3.5, 0.0, 0.0, 300.0) == doctest::Approx(0.0));
    // il BL: col suo campo largo la metà del campo stretto, e meno della TV di giorno
    v.cambia_canale();
    const double bl = v.portata_riconosce(3.5, 0.0, 0.0, 300.0);
    CHECK(bl > 0.0);
    CHECK(bl < 8400.0);   // la TV di giorno, al suo campo stretto
    CHECK(tv > 0.0);
    // eclissi: meno che con la Luna
    v.imposta_sole(290, 20.3, 50.5, 10.0);
    CHECK(v.portata_riconosce(3.5, 0.0, 0.0, 300.0) < bl);
}

TEST_CASE("notte, nodo 35: i bengala fanno luce dove sono, si spengono, e di giorno non salgono") {
    VoloProva v(DATI);
    REQUIRE(v.difesa_presente());
    const auto [qx, qy] = v.un_sito();
    v.imposta_sole(290, 12.0, 50.5, 10.0);
    v.allarme_bengala(qx, qy);
    for (int i = 0; i < 60 * 60; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    CHECK(v.bengala().empty());
    v.imposta_sole(290, 20.3, 50.5, 10.0);
    v.allarme_bengala(qx, qy);
    CHECK(v.bengala().empty());
    for (int i = 0; i < 50 * 60; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    REQUIRE(v.bengala().size() == 1);
    const auto b = v.bengala()[0];
    // sotto, con 1 000 000 cd a meno di 600 m: qualche lux, la TV ci vede; lontano, niente
    CHECK(v.lux_a(b.x, b.y, b.z - 500.0) > 2.0);
    CHECK(v.fattore_canale_a(v.lux_a(b.x, b.y, b.z - 500.0)) > 0.0);
    CHECK(v.lux_a(b.x + 30000.0, b.y, b.z - 500.0) < 0.01);
}

TEST_CASE("notte, nodo 35: nel termico spicca quel che gira, e il mezzo fermo no; il volo col termico è ripetibile") {
    const auto volo = [](std::vector<double>& contrasti) {
        VoloProva v(DATI);
        v.imposta_sole(290, 23.5, 50.5, 10.0);
        v.cambia_termico();
        v.cambia_canale();
        v.cambia_canale();
        for (int i = 0; i < 301 * 60; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
        REQUIRE(v.canale_ir());
        if (v.ir_pronto())
            for (const Istanza& i : v.difesa_istanze()) {
                if (!i.modello) continue;
                if (i.modello->nome.find("elettrogeno") != std::string::npos) contrasti.push_back(v.contrasto_termico(i.x, i.y, 2000.0, -1));
                if (i.modello->nome.find("M35A2") != std::string::npos) contrasti.push_back(-v.contrasto_termico(i.x, i.y, 2000.0, -1));
            }
        return v.impronta();
    };
    std::vector<double> a, b;
    const auto ia = volo(a), ib = volo(b);
    CHECK(ia == ib);
    CHECK(a == b);
    REQUIRE_FALSE(a.empty());
    for (const double q : a) {
        if (q > 0.0) CHECK(q > 0.2);    // il generatore: agganciabile
        else CHECK(-q < 0.2);           // l'autocarro fermo di notte: entro 1–2 K dall'erba, non tiene (dossier 07 §6.6)
    }
}

TEST_CASE("notte, nodo 35: nel gioco la lampada arriva al volo, e il nastro non la tiene; il canale sì") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    ComandiBanco c;
    c.conferma = true;
    m.passo(c, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    CHECK_FALSE(m.volo().luce_cabina());
    c = {};
    c.luce_cabina = true;
    m.passo(c, 1.0 / 60.0);
    CHECK(m.volo().luce_cabina());
    CHECK_FALSE(RegistroComandi::puliti(c).luce_cabina);
    c = {};
    c.canale = true;
    m.passo(c, 1.0 / 60.0);
    CHECK(m.volo().canale_bl());
    CHECK(RegistroComandi::puliti(c).canale);
}

TEST_CASE("meteo, nodo 36: le frequenze dell'anno tornano con ERA5 a Fulda in ottobre, e lo stesso giorno è lo stesso cielo") {
    const Meteo m = Meteo::carica(DATI + "/scenari/meteo.toml");
    int ore = 0, basse = 0, sereno = 0, pioggia = 0, nebbia = 0;
    for (int g = 1; g <= 360; ++g)
        for (int h = 0; h < 24; ++h) {
            const StatoMeteo s = m.a(g, h);
            ++ore;
            double bassa = 0.0;
            for (const auto& n : s.strati)
                if (n.base < 350.0 + 2000.0) bassa = std::max(bassa, n.copertura);
            basse += bassa >= 5.0 / 8.0;
            sereno += s.copertura() < 2.0 / 8.0;
            pioggia += s.pioggia_mm_h > 0.0;
            nebbia += s.nebbia;
        }
    const auto f = [&](int n) { return static_cast<double>(n) / ore; };
    MESSAGE("basse ", f(basse), " sereno ", f(sereno), " pioggia ", f(pioggia), " nebbia ", f(nebbia));
    CHECK(f(basse) == doctest::Approx(0.47).epsilon(0.25));
    CHECK(f(sereno) == doctest::Approx(0.15).epsilon(0.6));
    CHECK(f(pioggia) == doctest::Approx(0.15).epsilon(0.5));
    CHECK(f(nebbia) == doctest::Approx(0.07).epsilon(0.6));
    const Meteo m2 = Meteo::carica(DATI + "/scenari/meteo.toml");
    CHECK(m.a(290, 20.3).regime == m2.a(290, 20.3).regime);
    CHECK(m.a(290, 20.3).copertura() == m2.a(290, 20.3).copertura());
    // il rumore delle nubi copre la frazione che dice
    StratoNube n;
    n.scala = 1000.0;
    n.copertura = 0.5;
    int dentro = 0;
    for (int j = 0; j < 200; ++j)
        for (int i = 0; i < 200; ++i) dentro += n.copre(i * 317.0, j * 293.0);
    CHECK(dentro / 40000.0 == doctest::Approx(0.5).epsilon(0.15));
}

TEST_CASE("meteo, nodo 36: il coperto toglie luce e linea di vista; sopra lo strato si vede, e il bilancio termico si appiattisce") {
    VoloProva v(DATI);
    v.imposta_sole(290, 23.5, 50.5, 10.0);
    const double chiaro = v.lux();
    v.usa_meteo("settore_caldo");
    v.imposta_sole(290, 23.5, 50.5, 10.0);
    CHECK(v.lux() < chiaro * 0.4);
    CHECK(v.visibilita_m() == doctest::Approx(4000.0));
    REQUIRE_FALSE(v.meteo().strati.empty());
    const StratoNube n = v.meteo().strati.front();
    CHECK(v.nube_fra(0.0, 0.0, n.cima + 500.0, 0.0, 3000.0, n.base - 300.0));   // 8/8: non si passa
    CHECK_FALSE(v.nube_fra(0.0, 0.0, n.base - 10.0, 0.0, 3000.0, n.base - 300.0));
    CHECK_FALSE(v.nube_fra(0.0, 0.0, n.cima + 10.0, 0.0, 3000.0, n.cima + 300.0));
    // l'immagine regge da sotto, da dentro e da sopra
    Tela t;
    for (const double z : {n.base - 150.0, 0.5 * (n.base + n.cima), n.cima + 500.0}) {
        v.aereo_prova().inizia(0.0, 0.0, z, 90.0, 236.0, 4650.0);
        v.disegna(t, 1.0, {});
    }
    // dossier 07 §6.5: coperto 8/8 l'escursione della corazza scende da 48 a 14 K, quella dell'aria da 13 a 5
    ModelloTermico c;
    c.calcola(196, 50.0, 15.0, ModelloTermico::Clima{12.0, 25.0, 0.70, 2.0, 1.0});
    double a = 1e9, b = -1e9, qa = 1e9, qb = -1e9;
    for (double h = 0.0; h < 24.0; h += 0.5) {
        a = std::min(a, c.temperatura(ModelloTermico::corazza, h)), b = std::max(b, c.temperatura(ModelloTermico::corazza, h));
        qa = std::min(qa, c.aria(h)), qb = std::max(qb, c.aria(h));
    }
    MESSAGE("escursione col coperto: corazza ", b - a, " aria ", qb - qa);
    CHECK(b - a == doctest::Approx(14.0).epsilon(0.5));
    CHECK(qb - qa == doctest::Approx(5.0).epsilon(0.1));
}

TEST_CASE("vista, nodo 36: di giorno da vicino si è visti, di notte senza Luna no, e un bengala cambia le cose") {
    const auto dopo = [](double lux, double r, double h, bool pc = false) {
        VoloProva v(DATI);
        REQUIRE(v.difesa_presente());
        Terreno& ter = const_cast<Terreno&>(v.terreno());
        DifesaAerea d(DATI, DATI + "/scenari/slice_fulda.toml", ter);
        const Istanza& i = d.istanze().at(0);
        BersaglioRadar p;
        p.x = i.x + r, p.y = i.y, p.z = i.z + h;
        double t = 0.0;
        for (; t < 120.0 && !d.avvistato(); t += 1.0) d.osserva(t, 1.0, p, lux, 30000.0, pc, lux < 1.0, [](double, double, double, double, double, double) { return false; });
        return t;
    };
    CHECK(dopo(46000.0, 1500.0, 500.0) < 60.0);        // di giorno, a 1,5 km
    CHECK(dopo(0.0002, 3000.0, 800.0) >= 120.0);       // al buio, a 3 km: no
    CHECK(dopo(0.0002, 3000.0, 800.0, true) < 120.0);  // ma col postbruciatore sì
    CHECK(dopo(3.0, 3000.0, 800.0) < dopo(0.0002, 3000.0, 800.0));   // sotto un bengala meglio che al buio
}

TEST_CASE("nodo 36: la manopola rossa dalla console, la polarità del termico e il segno sul tubo del BL") {
    VoloProva v(DATI);
    v.imposta_sole(290, 23.5, 50.5, 10.0);
    // la manopola: col clic, in ciclo, come J
    Cockpit c(DATI);
    const Rettangolo z = c.zona("console_s", "luci");
    REQUIRE(z.w > 0);
    const auto q = c.comando_sotto("console_s", z.x + 180, z.y + 46);   // 0.83.1: il comando si è spostato col riordino delle scritte
    CHECK(q.id == "rossa");
    for (int i = 1; i <= 4; ++i) v.cambia_luce_cabina();
    CHECK(v.luce_rossa() == 0);
    // polarità: tasto 2 della pagina TV col canale IR. Il campo della TV non cambia
    v.azzera_interfaccia();
    v.cambia_canale();
    v.cambia_canale();
    ComandiBanco k;
    k.mfd_tasto = 1;
    const int campo = v.torretta().campo();
    v.passo(k, 1.0 / 60.0);
    CHECK(v.ir_nero_caldo());
    CHECK(v.torretta().campo() == campo);
}

TEST_CASE("nodo 36: un bengala nel campo del BL lascia il segno, che resta dopo e poi se ne va; la polarità inverte l'immagine; la nebbia sta nelle valli") {
    VoloProva v(DATI);
    v.imposta_sole(290, 20.3, 50.5, 10.0);
    REQUIRE(v.difesa_presente());
    const auto [qx, qy] = v.un_sito();
    v.allarme_bengala(qx, qy);
    ComandiBanco tor;
    tor.torretta = true;
    v.passo(tor, 1.0 / 60.0);
    for (int i = 0; i < 47 * 60; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    REQUIRE_FALSE(v.bengala().empty());
    const auto b = v.bengala()[0];
    v.aereo_prova().inizia(b.x - 4000.0, b.y, b.z, 90.0, 236.0, 4650.0);
    v.punta_torretta_su(b.x, b.y, b.z);
    for (int i = 0; i < 120; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    v.cambia_canale();
    REQUIRE(v.canale_bl());
    ComandiBanco sens;
    sens.vista = "sensore";
    v.passo(sens, 1.0 / 60.0);
    Tela t;
    v.disegna(t, 1.0, {});
    CHECK_FALSE(v.bruciature().empty());
    const auto segno = v.bruciature()[0];
    for (int i = 0; i < 20 * 60; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    v.cambia_canale();   // via dal BL: il disegno successivo col BL trova il segno scaduto
    v.cambia_canale();
    v.cambia_canale();
    REQUIRE(v.canale_bl());
    CHECK(segno.fine_s < v.tempo());
    // la nebbia: uno strato sotto, che lascia fuori le colline
    const Meteo m = Meteo::carica(DATI + "/scenari/meteo.toml");
    bool trovata = false;
    for (int g = 280; g < 340 && !trovata; ++g)
        for (double h = 2.0; h < 9.0 && !trovata; h += 1.0) {
            const StatoMeteo s = m.a(g, h);
            if (!s.nebbia) continue;
            trovata = true;
            CHECK(s.visibilita_m > 3000.0);
            REQUIRE_FALSE(s.strati.empty());
            CHECK(s.strati.back().cima < 700.0);
            CHECK(s.strati.back().copertura < 0.7);
        }
    CHECK(trovata);
}

TEST_CASE("nodo 36: il clic sulla manopola arriva alla lampada; col tempo del generatore due voli uguali restano uguali") {
    VoloProva v(DATI);
    v.imposta_sole(290, 23.5, 50.5, 10.0);
    ComandiBanco vista;
    vista.vista = "console_s";
    v.passo(vista, 1.0 / 60.0);
    Cockpit c(DATI);
    const Rettangolo z = c.zona("console_s", "luci");
    ComandiBanco clic;
    clic.clic.tipo = ClicSchermo::Tipo::sinistro;
    clic.clic.x = z.x + 180, clic.clic.y = z.y + 46;   // 0.83.1: il comando si è spostato col riordino delle scritte
    v.passo(clic, 1.0 / 60.0);
    CHECK(v.luce_rossa() == 1);
    Tela t;
    v.disegna(t, 1.0, {});
    const auto volo = [] {
        VoloProva q(DATI);
        q.usa_meteo("");
        q.imposta_sole(292, 12.0, 50.5, 10.0);   // il settore caldo: 8/8
        for (int i = 0; i < 60 * 60; ++i) q.passo(ComandiBanco{}, 1.0 / 60.0);
        return q.impronta();
    };
    CHECK(volo() == volo());
}

TEST_CASE("sportello del cannone: si apre solo su APERTO, in poco tempo, e di fronte e da sopra la firma sale; da sotto e da dietro no") {
    VoloProva v(DATI);
    const FirmaRadar f = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    const int k = f.indice_configurazione("sportello_cannone");
    REQUIRE(k >= 0);
    const unsigned bit = 1u << k;
    CHECK(f.sigma(10.0, 0.0, 0.0, bit) == doctest::Approx(4.0 * f.sigma(10.0, 0.0, 0.0, 0u)).epsilon(0.02));
    CHECK(f.sigma(10.0, 150.0, 0.0, bit) == doctest::Approx(f.sigma(10.0, 150.0, 0.0, 0u)));
    CHECK(f.sigma(10.0, 0.0, 30.0, bit) == doctest::Approx(4.0 * f.sigma(10.0, 0.0, 30.0, 0u)).epsilon(0.02));
    CHECK(f.sigma(10.0, 0.0, -30.0, bit) == doctest::Approx(f.sigma(10.0, 0.0, -30.0, 0u)));
    // il ciclo: AUTO non apre, perché il tiro non c'è; APERTO sì; poi torna chiuso
    ComandiBanco u;
    u.sportello = true;
    CHECK(v.sportello_modo() == 0);
    v.passo(u, 1.0 / 60.0);
    CHECK(v.sportello_modo() == 1);
    for (int i = 0; i < 60; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    CHECK(v.sportello_aperto() == doctest::Approx(0.0));
    v.passo(u, 1.0 / 60.0);
    CHECK(v.sportello_modo() == 2);
    for (int i = 0; i < 12; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    CHECK(v.sportello_aperto() > 0.3);
    CHECK(v.sportello_aperto() < 1.0);
    // da aperto la difesa vede la configurazione nel bersaglio
    for (int i = 0; i < 30; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    CHECK(v.sportello_aperto() == doctest::Approx(1.0));
    CHECK((v.bersaglio().configurazioni & (1u << v.firma_prova().indice_configurazione("sportello_cannone"))) != 0u);
    v.passo(u, 1.0 / 60.0);
    for (int i = 0; i < 30; ++i) v.passo(ComandiBanco{}, 1.0 / 60.0);
    CHECK(v.sportello_modo() == 0);
    CHECK(v.sportello_aperto() == doctest::Approx(0.0));
    CHECK((v.bersaglio().configurazioni & (1u << v.firma_prova().indice_configurazione("sportello_cannone"))) == 0u);
    // il clic sul pannello arriva allo stesso comando
    ComandiBanco vista;
    vista.vista = "basso";
    v.passo(vista, 1.0 / 60.0);
    Cockpit c(DATI);
    const Rettangolo z = c.zona("basso", "armi");
    REQUIRE(z.w > 0);
    CHECK(c.comando_sotto("basso", z.x + 96, z.y + 74).id == "sportello");   // 0.83.1: il comando si è spostato col riordino delle scritte
    ComandiBanco clic;
    clic.clic.tipo = ClicSchermo::Tipo::sinistro;
    clic.clic.x = z.x + 96, clic.clic.y = z.y + 74;
    v.passo(clic, 1.0 / 60.0);
    CHECK(v.sportello_modo() == 1);
    Tela t;
    v.disegna(t, 1.0, {});
}

TEST_CASE("modelli delle armi: tutto il lotto si carica, ed entra nelle baie") {
    struct Voce {
        const char* nome;
        bool laterale;
    };
    static constexpr Voce VOCI[] = {
        {"ofab100_120", false}, {"fab250_m54", false}, {"fab250_m62", false}, {"ofab250_270", false}, {"fab250ts", false}, {"fab500_m54", false}, {"fab500_m62", false}, {"fab500ts", false},
        {"rbk250", false}, {"rbk500", false}, {"rbk500_corta", false}, {"serbatoio_baia", false}, {"fab100", false}, {"fab1500_m54", false}, {"fab500sh", false}, {"ofab250sh", false},
        {"betab500", false}, {"betab500shp", false}, {"zab500sh", false}, {"zab500v", false}, {"fzab500", false}, {"zb500", false}, {"odab500p", false}, {"kab500kr", false},
        {"kab1500l", false}, {"kab1500tk", false}, {"kh25ml", false}, {"kh25mr", false}, {"kh25mp", false}, {"kh27ps", false}, {"kh23m", false}, {"kh29l", false},
        {"gsh301", false}, {"bkf", false}, {"zab250_200", false}, {"sab250_200", false}, {"fotab100_80", false}, {"kh29t", false}, {"kh58", false}, {"r27r", false}, {"r27t", false}, {"r24r", false}, {"r24t", false}, {"r60m", true}, {"r73", true}, {"r13m", true},
    };
    for (const Voce& v : VOCI) {
        CAPTURE(v.nome);
        const Modello m = Modello::carica(DATI + "/modelli/" + v.nome + ".toml");
        CHECK(m.categoria == "arma");
        float lim[3][2] = {{1e9f, -1e9f}, {1e9f, -1e9f}, {1e9f, -1e9f}};
        for (std::size_t i = 0; i < m.vertici.size(); ++i) {
            lim[i % 3][0] = std::min(lim[i % 3][0], m.vertici[i]);
            lim[i % 3][1] = std::max(lim[i % 3][1], m.vertici[i]);
        }
        CHECK(lim[0][1] - lim[0][0] <= (v.laterale ? 3.1f : 5.0f));
        CHECK(lim[1][1] - lim[1][0] <= (v.laterale ? 0.6f : 1.6f));
        CHECK(lim[2][1] - lim[2][0] <= (v.laterale ? 0.6f : 0.95f));
    }
}

TEST_CASE("unità del censimento: il motore carica tutti i modelli") {
    int quanti = 0;
    for (const auto& e : std::filesystem::directory_iterator(DATI + "/modelli/unita")) {
        CAPTURE(e.path().filename().string());
        const Modello m = Modello::carica(e.path().string());
        CHECK(m.nome != "?");
        CHECK_FALSE(m.facce.empty());
        CHECK(m.facce.size() <= 600);
        ++quanti;
    }
    // le altre 40 voci delle 1151 (655 del censimento, 496 aggiunte) usano un modello che c'era già
    CHECK(quanti == 1112);   // 0.90: più la cisterna, il Su-24M con l'UPAZ (u322_su_24m_upaz.toml)
}

TEST_CASE("corpi: ogni modello ha massa e volume, per il modello di danno") {
    int quanti = 0;
    for (const auto& cartella : {DATI + "/modelli", DATI + "/modelli/unita"})
        for (const auto& e : std::filesystem::directory_iterator(cartella)) {
            if (e.path().extension() != ".toml") continue;
            CAPTURE(e.path().filename().string());
            const Modello m = Modello::carica(e.path().string());
            CHECK(m.massa_kg > 0.0);
            CHECK(m.volume_m3 > 0.0);
            ++quanti;
        }
    CHECK(quanti == 1208);   // 0.84.1: più il carrello abbassato dei caccia (carrello_caccia.toml); 0.90: più la cisterna con l'UPAZ
}

TEST_CASE("scoppio: Kingery-Bulmash dà la tabella del dossier 16 §2.4") {
    CHECK(sovrappressione_kpa(159.0, 10.0) == doctest::Approx(341.0).epsilon(0.03));
    CHECK(sovrappressione_kpa(159.0, 30.0) == doctest::Approx(36.0).epsilon(0.03));
    CHECK(sovrappressione_kpa(159.0, 50.0) == doctest::Approx(17.0).epsilon(0.03));
    CHECK(sovrappressione_kpa(159.0, 100.0) == doctest::Approx(6.9).epsilon(0.03));
    CHECK(sovrappressione_kpa(324.0, 20.0) == doctest::Approx(123.0).epsilon(0.03));
    CHECK(sovrappressione_kpa(159.0, 1e6) == 0.0);
}

TEST_CASE("danni al mondo: massa, volume e classe decidono chi cede") {
    const DanniCorpi d = DanniCorpi::carica(DATI + "/danni/corpi.toml");
    const auto corpo = [&](const std::string& file) {
        const Modello m = Modello::carica(DATI + "/modelli/" + file + ".toml");
        float largo = 0.0f, alto = 0.0f;
        for (std::size_t i = 0; i + 2 < m.vertici.size(); i += 3) largo = std::max({largo, std::abs(m.vertici[i]), std::abs(m.vertici[i + 1])}), alto = std::max(alto, m.vertici[i + 2]);
        return CorpoFisico{m.nome, m.categoria, m.massa_kg, m.volume_m3, alto, largo};
    };
    const auto esito = [&](const CorpoFisico& c, double dist) {
        const ClasseCorpo* k = d.classe(c);
        REQUIRE(k != nullptr);
        return DanniCorpi::esito(*k, c, 159.0, dist, 1.0).stato;
    };
    const CorpoFisico casa = corpo("unita/u544_casa_unifamiliare_195080");
    CHECK(d.classe(casa)->nome == "muratura");
    CHECK(esito(casa, 5.0) == StatoCorpo::crollato);   // le distanze di Jarrett: A e B entro 11 m, Cb a 19, Ca a 56 dal muro
    CHECK(esito(casa, 22.0) == StatoCorpo::grave);
    CHECK(esito(casa, 50.0) == StatoCorpo::lieve);
    CHECK(esito(casa, 200.0) == StatoCorpo::integro);
    const CorpoFisico torre = corpo("unita/u1030_eurotower");
    CHECK(d.classe(torre)->nome == "cemento armato");
    CHECK(esito(torre, 60.0) != StatoCorpo::crollato);   // una bomba non abbatte un grattacielo
    const CorpoFisico potassa = corpo("unita/u569_monte_kali_heringen");
    CHECK(esito(potassa, 0.0) == StatoCorpo::integro);
    const CorpoFisico has = corpo("unita/u2015_has_di_1a_generazione_a_conchiglia");
    CHECK(d.classe(has)->nome == "rinforzato");
    CHECK(esito(has, 12.0) != StatoCorpo::crollato);   // il requisito NATO, un colpo vicino: dossier 16 §5.2
    const CorpoFisico traliccio = corpo("unita/u552_traliccio_a_380_kv_con_conduttori");
    CHECK(esito(traliccio, 300.0) == StatoCorpo::integro);
}

TEST_CASE("danni al mondo: lo scoppio resta nel volo, passa alla sortita dopo, e quel che cade non si urta") {
    VoloProva v(DATI);
    // una casa e un traliccio veri del teatro, attorno a Fulda
    const auto mondo = Popolamento::carica(DATI, v.terreno());
    double x = 0.0, y = 0.0;
    v.terreno().metri(50.555, 9.68, x, y);
    std::vector<Popolamento::CorpoVicino> vicini;
    mondo->corpi_vicini(x, y, 8000.0, vicini);
    const auto casa = std::find_if(vicini.begin(), vicini.end(), [](const auto& c) { return c.modello->nome.find("Casa unifamiliare") != std::string::npos; });
    REQUIRE(casa != vicini.end());
    v.colpo_mondo(casa->x, casa->y, casa->z, 159.0);
    const auto q = v.conteggio_mondo();
    CHECK(q.crollati >= 1);
    CHECK(q.civili >= 1);
    CHECK(q.massa_kg >= casa->modello->massa_kg);
    CHECK(v.danni_mondo().at(casa->blocco).at(casa->indice) == 3);
    // uguale a ogni volta
    VoloProva w(DATI);
    w.colpo_mondo(casa->x, casa->y, casa->z, 159.0);
    CHECK(w.conteggio_mondo().crollati == q.crollati);
    CHECK(w.conteggio_mondo().gravi == q.gravi);
    CHECK(w.danni_mondo() == v.danni_mondo());
    // resta alla sortita dopo, anche passando dal testo
    StatoTeatro s;
    s.corpi[static_cast<std::uint64_t>(casa->blocco) << 32 | casa->indice] = 3;
    const StatoTeatro t = StatoTeatro::da_testo(s.in_testo());
    CHECK(t.corpi == s.corpi);
    CHECK_FALSE(t.vuoto());
    VoloProva z(DATI);
    z.imposta_stato(t);
    CHECK(z.danni_mondo().at(casa->blocco).at(casa->indice) == 3);
    // un ostacolo abbattuto non si urta più; quelli in piedi sì
    const auto traliccio = std::find_if(vicini.begin(), vicini.end(), [](const auto& c) { return c.modello->nome.find("Traliccio a 380") != std::string::npos; });
    if (traliccio != vicini.end()) {
        const double cima = v.terreno().quota(traliccio->x, traliccio->y) + traliccio->alto * 0.5;
        const Ostacolo* o = v.luoghi().urta(traliccio->x, traliccio->y, cima);
        REQUIRE(o != nullptr);
        CHECK_FALSE(v.ostacolo_abbattuto(o));
        v.colpo_mondo(traliccio->x, traliccio->y, traliccio->z, 159.0);
        CHECK(v.ostacolo_abbattuto(o));
    }
}

TEST_CASE("voto: i danni civili e ai siti protetti lo abbassano, senza scendere sotto 1") {
    CHECK(Missione::penalita_civili(0, 0) == 0);
    CHECK(Missione::penalita_civili(4, 0) == 0);
    CHECK(Missione::penalita_civili(5, 0) == 1);
    CHECK(Missione::penalita_civili(25, 0) == 2);
    CHECK(Missione::penalita_civili(0, 1) == 1);
    CHECK(Missione::penalita_civili(0, 3) == 2);
    CHECK(Missione::penalita_civili(25, 3) == 3);

    // in una missione vera: sei case colpite mentre si interrompe. Il voto dell'interruzione è 2.
    // Dalla 0.86 (regola voto_086) la riga del comandante porta il nome della regola violata; a regola spenta è quella di sempre, «Danni civili: …»
    for (const bool regola_086 : {true, false}) {
        CAPTURE(regola_086);
        ScenaMissione m(DATI, FILE_MISSIONE);
        m.opzioni_gioco().regole.voto_086 = regola_086;
        ComandiBanco c;
        c.conferma = true;
        m.passo(c, 1.0 / 60.0);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        const auto mondo = Popolamento::carica(DATI, m.volo().terreno());
        double x = 0.0, y = 0.0;
        m.volo().terreno().metri(50.555, 9.68, x, y);
        std::vector<Popolamento::CorpoVicino> vicini;
        mondo->corpi_vicini(x, y, 8000.0, vicini);
        int case_colpite = 0;
        for (const auto& q : vicini)
            if (case_colpite < 6 && q.modello->nome.find("Casa unifamiliare") != std::string::npos) {
                m.volo().colpo_mondo(q.x, q.y, q.z, 159.0);
                ++case_colpite;
            }
        REQUIRE(case_colpite == 6);
        c = {};
        m.passo(c, 1.0 / 60.0);
        CHECK(m.missione().civili_colpiti() >= 5);
        c.fine_missione = true;
        m.passo(c, 1.0 / 60.0);
        REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
        CHECK(m.missione().voto() == 1);
        bool scritto = false;
        for (const auto& o : m.missione().osservazioni())
            scritto = scritto || (regola_086 ? o.find("Regola «Civili e siti protetti»") == 0 && o.find("edifici civili colpiti") != std::string::npos && o.find("Voto -1.") != std::string::npos
                                             : o.find("Danni civili") != std::string::npos);
        CHECK(scritto);
    }
}

TEST_CASE("meteo: il vento cresce con la quota e viene dal regime") {
    StatoMeteo m;
    m.vento_m_s = 4.0, m.vento_da_gradi = 270.0, m.giro_gradi = 0.0;
    const auto basso = m.vento_a(6.0), alto = m.vento_a(1000.0), getto = m.vento_a(10500.0);
    CHECK(basso[0] == doctest::Approx(4.0));    // da ovest: verso est
    CHECK(std::abs(basso[1]) < 1e-9);
    CHECK(alto[0] > 2.0 * basso[0]);
    CHECK(getto[0] == doctest::Approx(25.0));   // la mediana di ottobre a Meiningen, dossier 07 §2.6
    m.vento_medio = false;
    CHECK(m.vento_a(1000.0)[0] == 0.0);
}

TEST_CASE("meteo, 0.73.1: col regime fisso il tempo passa e i temporali ci sono; le nubi vanno col vento in quota, nella sua direzione") {
    const Meteo m = Meteo::carica(DATI + "/scenari/meteo.toml");
    // fronte freddo il 15 luglio: con l'orologio fermo, come fino alla 0.73.0, nessuna cella; col tempo che passa, quelle del regime (15 l'ora a metà vita)
    CHECK(m.fisso("fronte_freddo").celle.empty());
    std::size_t celle = 0;
    for (int h = 0; h < 24; ++h) celle += m.fisso("fronte_freddo", 196, h + 0.5).celle.size();
    CHECK(celle >= 24 * 5);
    // i valori restano quelli di metà vita, sempre uguali, e di notte niente nebbia
    for (const char* r : {"sereno", "strato", "prefrontale", "settore_caldo", "fronte_freddo", "postfrontale"}) {
        const StatoMeteo fermo = m.fisso(r), notte = m.fisso(r, 290, 4.0);
        CHECK(notte.vento_m_s == fermo.vento_m_s);
        CHECK(notte.visibilita_m == fermo.visibilita_m);
        CHECK(notte.copertura() == fermo.copertura());
        CHECK_FALSE(notte.nebbia);
    }
    // ogni strato va col vento che c'è a metà di lui, verso dove soffia: dopo un'ora il campo è lo stesso, portato dal vento
    for (const char* r : {"strato", "prefrontale", "fronte_freddo"}) {
        const StatoMeteo a = m.fisso(r, 196, 12.0), b = m.fisso(r, 196, 13.0);
        REQUIRE(a.strati.size() == b.strati.size());
        for (std::size_t i = 0; i < a.strati.size(); ++i) {
            const StratoNube &n = a.strati[i], &q = b.strati[i];
            const double dx = q.scarto_x - n.scarto_x, dy = q.scarto_y - n.scarto_y;
            const auto w = a.vento_a(0.5 * (n.base + n.cima) - 350.0);   // il suolo di meteo.toml
            CHECK(dx == doctest::Approx(w[0] * 3600.0).epsilon(1e-9));
            CHECK(dy == doctest::Approx(w[1] * 3600.0).epsilon(1e-9));
            for (double x = -30000.0; x <= 30000.0; x += 7500.0)
                for (double y = -30000.0; y <= 30000.0; y += 7500.0) CHECK(q.densita(x + dx, y + dy) == doctest::Approx(n.densita(x, y)).epsilon(1e-6));
        }
    }
    // «strato» viene da est: va verso ovest; il fronte freddo da ovest: verso est
    CHECK(m.fisso("strato", 196, 13.0).strati[0].scarto_x < m.fisso("strato", 196, 12.0).strati[0].scarto_x);
    CHECK(m.fisso("fronte_freddo", 196, 13.0).strati[0].scarto_x > m.fisso("fronte_freddo", 196, 12.0).strati[0].scarto_x);
    // spenta (nastri di prima): tre volte il vento al suolo, verso ovest, qualunque sia la direzione
    for (int ora = 0; ora < 24; ora += 5) {
        const StatoMeteo s = m.a(290, ora + 0.25, false);
        for (std::size_t i = 0; i < s.strati.size(); ++i) {
            CHECK(s.strati[i].scarto_y == 0.0);
            if (!(s.nebbia && i + 1 == s.strati.size())) CHECK(s.strati[i].scarto_x == -3.0 * s.vento_m_s * s.tempo_h * 3600.0);   // la nebbia, l'ultima, sta ferma
        }
    }
}

TEST_CASE("meteo, 0.73.1: la previsione dà la base più bassa, e la nebbia delle valli non è una nube") {
    const Meteo m = Meteo::carica(DATI + "/scenari/meteo.toml");
    // il prefrontale a metà vita: lo strato alto a 5500 m, quello basso a 1000. La base è quella del basso, sbagliata di una classe nel 20% dei casi
    const StatoMeteo pre = m.fisso("prefrontale");
    REQUIRE(pre.strati.size() == 2);
    int giuste = 0;
    for (int g = 1; g <= 60; ++g) {
        const std::string t = m.previsione(g, 12.0, pre);
        const bool una = t.find("base 1000 m") != std::string::npos, corta = t.find("base 600 m") != std::string::npos, lunga = t.find("base 1500 m") != std::string::npos;
        CHECK((una || corta || lunga));
        giuste += una ? 1 : 0;
    }
    CHECK(giuste >= 36);
    // solo la nebbia: il cielo è sereno, e la nebbia ha la sua voce
    StatoMeteo nebbia;
    StratoNube n;
    n.base = 350.0 - 600.0, n.cima = 470.0, n.copertura = 0.55;
    nebbia.strati.push_back(n);
    nebbia.nebbia = true;
    const std::string t = m.previsione(290, 6.0, nebbia);
    CHECK(t.rfind("sereno,", 0) == 0);
    CHECK(t.find("nebbia nelle valli") != std::string::npos);
}

TEST_CASE("meteo: scie, foschia e pioggia secondo le tabelle dei dossier") {
    // dossier 07 §4.3: a 300 hPa, 9,2 km, η = 0,25: −50,2 in aria secca, −40,5 in aria satura
    CHECK(scia_si_forma(-51.0, 9160.0, 0.0, 0.25));
    CHECK_FALSE(scia_si_forma(-49.0, 9160.0, 0.0, 0.25));
    CHECK(scia_si_forma(-42.0, 9160.0, 1.0, 0.25));
    CHECK_FALSE(scia_si_forma(-39.0, 9160.0, 1.0, 0.25));
    // il postbruciatore la rende un po' meno probabile
    CHECK(scia_si_forma(-50.5, 9160.0, 0.0, 0.25));
    CHECK_FALSE(scia_si_forma(-50.5, 9160.0, 0.0, 0.10));
    // dossier 07 §7.1, a 1,06 µm
    CHECK(estinzione_laser_km(10.0) == doctest::Approx(0.17).epsilon(0.03));
    CHECK(estinzione_laser_km(5.0) == doctest::Approx(0.37).epsilon(0.03));
    // dossier 06 §2.5: banda X a 50 mm/h 1,66 dB/km; 10 km a due vie fanno 33 dB
    CHECK(gamma_pioggia_db_km(10.0, 50.0) == doctest::Approx(1.66).epsilon(0.03));
    CampoPioggia c;
    c.nuclei.push_back({5000.0, 0.0, 5000.0, 50.0});
    CHECK(c.attenuazione_db(0.0, 0.0, 20000.0, 0.0, 10.0) == doctest::Approx(33.0).epsilon(0.04));
    CHECK(c.attenuazione_db(0.0, 20000.0, 20000.0, 20000.0, 10.0) == 0.0);
    // Il temperato di Meiningen in tabella: ottobre fra gennaio e luglio
    CHECK(temperatura_aria(15, 9000.0) == doctest::Approx(-51.2).epsilon(0.05));
    CHECK(temperatura_aria(196, 9000.0) == doctest::Approx(-41.2).epsilon(0.01));
}

TEST_CASE("meteo: la cella scuote, oscura e si rivede uguale; il ghiaccio si forma solo a chi va piano") {
    VoloProva v(DATI);
    StatoMeteo m;
    m.vento_medio = false;
    CellaMeteo c;
    const auto& s = v.aereo().stato();
    c.x0 = s.x, c.y0 = s.y, c.nascita_h = -0.25, c.vita_h = 1.0, c.raggio_m = 6000.0, c.base_m = 200.0, c.cima_m = 12000.0, c.dbz = 55.0;
    m.celle.push_back(c);
    v.imposta_meteo(m);
    ComandiBanco cb;
    for (int i = 0; i < 120; ++i) v.passo(cb, 1.0 / 60.0);
    CHECK(v.aereo().turbolenza().w20() >= 23.0);
    CHECK(m.dbz_a(s.x, s.y, s.z) > 40.0);
    CHECK(m.pioggia_a(s.x, s.y) > 20.0);
    CHECK(m.cella_a(s.x, s.y, 20000.0) == nullptr);
    // a 850 km/h la superficie si scalda di 24 K: niente ghiaccio in una nube a −5 °C
    CHECK(v.ghiaccio_mm() == doctest::Approx(0.0));
}

TEST_CASE("radar meteo: non emette finché non lo si accende, vede la cella, e dietro c'è l'ombra") {
    VoloProva v(DATI);
    const auto& s = v.aereo().stato();
    StatoMeteo m;
    m.vento_medio = false;
    // due celle in fila davanti: la prima, forte, mangia la seconda
    const double p = v.aereo().prua() * 3.141592653589793 / 180.0;
    CellaMeteo a, b;
    a.nascita_h = b.nascita_h = -0.25, a.vita_h = b.vita_h = 1.0, a.base_m = b.base_m = 200.0, a.cima_m = b.cima_m = 12000.0;
    a.x0 = s.x + std::sin(p) * 20000.0, a.y0 = s.y + std::cos(p) * 20000.0, a.raggio_m = 5000.0, a.dbz = 58.0;
    b.x0 = s.x + std::sin(p) * 38000.0, b.y0 = s.y + std::cos(p) * 38000.0, b.raggio_m = 3000.0, b.dbz = 45.0;
    m.celle = {a, b};
    v.imposta_meteo(m);
    CHECK_FALSE(v.radar_meteo_emette());
    v.rm_comando(5);   // METEO
    CHECK(v.radar_meteo_emette());
    ComandiBanco cb;
    for (int i = 0; i < 300; ++i) v.passo(cb, 1.0 / 60.0);
    int davanti = 0, oltre = 0;
    for (int t = 0; t < v.rm_tacche(); ++t) {
        const double km = (t + 0.5) * v.rm_scala_km() / v.rm_tacche();
        const int e = v.rm_eco(0, t);
        if (km > 15.0 && km < 22.0 && e >= 2) ++davanti;
        if (km > 34.0 && km < 42.0 && e >= 1) ++oltre;
    }
    CHECK(davanti > 0);
    CHECK(oltre == 0);   // la seconda cella c'è, ma l'ombra della prima la nasconde: sembra aria buona
    CHECK(m.dbz_a(b.x0, b.y0, s.z) > 30.0);
    v.rm_comando(6);     // la scala cambia e l'immagine si cancella
    CHECK(v.rm_eco(0, 10) == 0);
    // con l'apparato disinserito non emette
    for (int i = 0; i < 5; ++i) v.rm_comando(5);
    CHECK_FALSE(v.radar_meteo_emette());
}

TEST_CASE("meteo: la pioggia bagna il radar nel punto e l'eco nasconde chi è piccolo") {
    CampoPioggia c;
    c.mm_h = 1.0;
    c.nuclei.push_back({0.0, 0.0, 5000.0, 40.0});
    CHECK(c.mm_h_a(0.0, 0.0) == doctest::Approx(40.0));
    CHECK(c.mm_h_a(9000.0, 0.0) == doctest::Approx(1.0));
}

TEST_CASE("meteo: scendendo freddo in aria umida il vetro si appanna, e poi si scalda") {
    VoloProva v(DATI);
    StatoMeteo m;
    m.vento_medio = false, m.pioggia_mm_h = 1.0;
    v.imposta_meteo(m);
    ComandiBanco c;
    v.passo(c, 1.0 / 60.0);
    v.imposta_pelle(-40.0);
    for (int i = 0; i < 1200; ++i) v.passo(c, 1.0 / 60.0);
    CHECK(v.appannato() > 0.5);
    for (int i = 0; i < 40000 && v.appannato() > 0.0; ++i) v.passo(c, 1.0 / 60.0);
    CHECK(v.appannato() == 0.0);
}

TEST_CASE("rilettura (0.72.6): la deriva va dove vuole la sortita, e l'RSBN scelto per il FIX emette; per i nastri di prima com'era") {
    // senza Doppler l'inerziale deriva: da due partenze diverse, in due direzioni diverse. Coi nastri di prima, sempre nella stessa
    const auto direzione = [](double lat, bool corrette) {
        VoloProva v(DATI);
        RegoleVolo r;
        r.correzioni_072 = corrette;
        v.imposta_regole(r);
        v.imposta_partenza(lat, 10.4, 2000.0, 90.0);
        v.guasto_esercizio("doppler");
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, 1.0 / 60.0);
        for (int i = 0; i < 60 * 60; ++i) v.passo({}, 1.0 / 60.0);
        REQUIRE(v.avionica().errore_nav_m() > 5.0);
        return std::atan2(v.avionica().errore_nav_x(), v.avionica().errore_nav_y());
    };
    const double a = direzione(50.50, true), b = direzione(50.62, true);
    CHECK(std::abs(std::remainder(a - b, 2.0 * std::numbers::pi)) > 0.05);
    CHECK(direzione(50.50, false) == doctest::Approx(direzione(50.62, false)).epsilon(1e-9));
    // l'RSBN interroga il faro: emette finché è la fonte scelta
    VoloProva v(DATI);
    for (const auto ap : {Avionica::radioaltimetro, Avionica::doppler})
        if (v.avionica().inserito(ap)) v.avionica_prova().interruttore(ap);
    v.passo({}, 1.0 / 60.0);
    CHECK_FALSE(v.emette());
    v.prova_fonte_fix(1);   // RSBN
    v.passo({}, 1.0 / 60.0);
    CHECK(v.emette() == v.avionica().funziona(Avionica::rsbn));
    CHECK(v.avionica().funziona(Avionica::rsbn));
}

TEST_CASE("manopole: UV, navigazione e formazione girano, e le luci di notte si vedono") {
    VoloProva v(DATI);
    CHECK(v.luci_nav() == 0);
    CHECK(v.uv() == 2);
    v.comando_manopola("navig");
    v.comando_manopola("navig");
    CHECK(v.luci_nav() == 2);
    v.comando_manopola("navig");
    CHECK(v.luci_nav() == 0);
    v.comando_manopola("formaz");
    CHECK(v.luci_formazione());
    v.comando_manopola("uv");
    v.comando_manopola("uv");
    CHECK(v.uv() == 0);
    REQUIRE(v.difesa());
    // chi guarda da 8 km, di notte: al buio non vede niente; con le luci forti, in poco
    const auto vede = [&](double luci) {
        VoloProva w(DATI);
        const BersaglioRadar b = w.bersaglio();
        DifesaAerea::OcchiColonna o{"COLONNA PROVA", b.x, b.y + 8000.0, w.terreno().quota(b.x, b.y + 8000.0)};
        const auto senza_nubi = [](double, double, double, double, double, double) { return false; };
        const_cast<DifesaAerea*>(w.difesa())->luci_bordo(luci);
        for (int i = 0; i < 300; ++i) const_cast<DifesaAerea*>(w.difesa())->osserva_colonne(i * 1.0, 1.0, {o}, b, 0.001, 45000.0, false, true, senza_nubi);
        return w.difesa()->colonna_ha_visto();
    };
    CHECK_FALSE(vede(0.0));
    CHECK(vede(2000.0));
}

TEST_CASE("traffico: una legge del tempo, sempre uguale, che segue l'ora e la guerra") {
    ScenaMissione m(DATI, DATI + "/missioni/cintura_nord.toml");
    VoloProva& v = m.volo();
    const double sera = v.fattore_traffico();
    CHECK(sera > 0.0);
    StatoTeatro s;
    s.sortite = 3, s.guerra_aperta = true;
    v.imposta_stato(s);
    CHECK(v.fattore_traffico() < sera);   // in guerra le strade si svuotano
    CHECK(v.fattore_treni() <= 0.2);
    const auto mondo = Popolamento::carica(DATI, v.terreno());
    double x = 0.0, y = 0.0;
    v.terreno().metri(50.11, 8.68, x, y);   // Francoforte
    Popolamento::Traffico tr;
    tr.t_s = 100.0, tr.fattore = 1.0, tr.fattore_treni = 1.0;
    std::vector<Popolamento::Veicolo> a, b;
    mondo->veicoli_vicini(x, y, 8000.0, tr, a);
    mondo->veicoli_vicini(x, y, 8000.0, tr, b);
    REQUIRE(a.size() > 50);
    REQUIRE(a.size() == b.size());
    CHECK(a[0].id == b[0].id);
    // un secondo dopo lo stesso mezzo sta più avanti, alla sua velocità
    tr.t_s = 101.0;
    std::vector<Popolamento::Veicolo> c;
    mondo->veicoli_vicini(x, y, 8000.0, tr, c);
    int trovati = 0;
    for (const auto& p : a)
        for (const auto& q : c)
            if (p.id == q.id) {
                const double d = std::hypot(q.x - p.x, q.y - p.y);
                CHECK(d < 60.0);
                ++trovati;
                break;
            }
    CHECK(trovati > 10);
    // senza traffico, nessuno
    tr.fattore = tr.fattore_treni = 0.0;
    mondo->veicoli_vicini(x, y, 8000.0, tr, c);
    CHECK(c.empty());
}

TEST_CASE("danno avanzato: cratere e schegge secondo il dossier 16") {
    // §6.1: la KAB-500L al contatto, 4,7 m; la FAB-1500, 7 m
    CHECK(DanniCorpi::diametro_cratere(160.0, 1.0) == doctest::Approx(4.7).epsilon(0.03));
    CHECK(DanniCorpi::diametro_cratere(541.0, 1.0) == doctest::Approx(7.0).epsilon(0.03));
    // §2.7: a 100 m un camion di 10 m² prende in media 1–2 schegge; una su quattro lo ferma
    const double p = DanniCorpi::p_schegge(159.0, 100.0, 10.0);
    CHECK(p > 0.1);
    CHECK(p < 0.5);
    CHECK(DanniCorpi::p_schegge(159.0, 20.0, 10.0) > 0.9);
    CHECK(DanniCorpi::p_schegge(159.0, 500.0, 10.0) == 0.0);
}

TEST_CASE("danno avanzato: il cratere resta, le macerie si vedono, il fuoco passa, e tutto si rivede uguale") {
    const auto prova = [&](bool seconda) {
        VoloProva v(DATI);
        const auto mondo = Popolamento::carica(DATI, v.terreno());
        double x = 0.0, y = 0.0;
        v.terreno().metri(50.555, 9.68, x, y);
        std::vector<Popolamento::CorpoVicino> vicini;
        mondo->corpi_vicini(x, y, 8000.0, vicini);
        int colpite = 0;
        for (const auto& c : vicini)
            if (colpite < 12 && c.modello->nome.find("Casa unifamiliare") != std::string::npos) {
                v.colpo_mondo(c.x, c.y, c.z, 159.0);
                ++colpite;
            }
        CHECK(colpite == 12);
        CHECK(v.crateri_mondo() == 12);
        CHECK(v.incendi_vivi() >= 12);
        ComandiBanco cb;
        for (int i = 0; i < 900; ++i) v.passo(cb, 1.0 / 60.0);
        CHECK(v.macerie_mondo() >= 12);   // il cumulo viene quando il crollo è finito
        (void)seconda;
        return std::pair{v.danni_mondo(), v.incendi_vivi()};
    };
    const auto a = prova(false), b = prova(true);
    CHECK(a.first == b.first);
    CHECK(a.second == b.second);
    // i crateri passano alla sortita dopo
    StatoTeatro s;
    s.crateri.push_back({1000.0f, 2000.0f, 4.7f});
    const StatoTeatro t = StatoTeatro::da_testo(s.in_testo());
    REQUIRE(t.crateri.size() == 1);
    CHECK(t.crateri[0][2] == doctest::Approx(4.7f));
    VoloProva z(DATI);
    z.imposta_stato(t);
    CHECK(z.crateri_mondo() == 1);
}

TEST_CASE("danno avanzato: un deposito di munizioni continua a scoppiare, e arrivano i soccorsi per i civili") {
    const DanniCorpi d = DanniCorpi::carica(DATI + "/danni/corpi.toml");
    REQUIRE(d.cottura("Igloo munizioni") != nullptr);
    CHECK(d.cottura("Igloo munizioni")->scoppi >= 4);
    CHECK(d.cottura("Casa unifamiliare") == nullptr);
    ScenaMissione m(DATI, DATI + "/missioni/cintura_nord.toml");
    ComandiBanco c;
    c.conferma = true;
    m.passo(c, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    VoloProva& v = m.volo();
    const auto mondo = Popolamento::carica(DATI, v.terreno());
    double x = 0.0, y = 0.0;
    v.terreno().metri(50.555, 9.68, x, y);
    std::vector<Popolamento::CorpoVicino> vicini;
    mondo->corpi_vicini(x, y, 8000.0, vicini);
    const auto casa = std::find_if(vicini.begin(), vicini.end(), [](const auto& q) { return q.modello->nome.find("Casa unifamiliare") != std::string::npos; });
    REQUIRE(casa != vicini.end());
    v.colpo_mondo(casa->x, casa->y, casa->z, 159.0);
    CHECK(v.soccorsi_chiamati() == 1);
    c = {};
    for (int i = 0; i < 60 * 310 && v.soccorsi_arrivati() == 0; ++i) v.passo(c, 1.0 / 60.0);
    CHECK(v.soccorsi_arrivati() >= 1);
}

TEST_CASE("limiti del danno: il muro ripara, la bomba si ferma sul tetto, il crollo ha la sua sequenza") {
    // uno scoppio, un muro alto 10 m a metà strada, un bersaglio dietro; basso, il muro non serve
    std::vector<Schermo> sc{{50.0f, 0.0f, 10.0f, 10.0f}};
    CHECK(schermato(sc, 0.0, 0.0, 1.0, 100.0, 0.0, 1.0));
    CHECK_FALSE(schermato(sc, 0.0, 30.0, 1.0, 100.0, 30.0, 1.0));   // di lato
    CHECK_FALSE(schermato(sc, 0.0, 0.0, 100.0, 100.0, 0.0, 100.0));   // sopra
    CHECK_FALSE(schermato(sc, 0.0, 0.0, 1.0, 45.0, 0.0, 1.0));       // il bersaglio è dentro il muro
    VoloProva v(DATI);
    const auto mondo = Popolamento::carica(DATI, v.terreno());
    double x = 0.0, y = 0.0;
    v.terreno().metri(50.555, 9.68, x, y);
    std::vector<Popolamento::CorpoVicino> vicini;
    mondo->corpi_vicini(x, y, 8000.0, vicini);
    const auto casa = std::find_if(vicini.begin(), vicini.end(), [](const auto& q) { return q.modello->nome.find("Casa unifamiliare") != std::string::npos; });
    REQUIRE(casa != vicini.end());
    CHECK(mondo->dentro_un_corpo(casa->x, casa->y, casa->z + 3.0, nullptr));
    CHECK_FALSE(mondo->dentro_un_corpo(casa->x, casa->y, casa->z + 500.0, nullptr));
    v.colpo_mondo(casa->x, casa->y, casa->z, 159.0);
    CHECK(v.corpi_in_caduta() >= 1);          // non è ancora giù: il cumulo viene dopo
    const int subito = v.macerie_mondo();
    ComandiBanco cb;
    for (int i = 0; i < 600 && v.corpi_in_caduta() > 0; ++i) v.passo(cb, 1.0 / 60.0);
    CHECK(v.corpi_in_caduta() == 0);
    CHECK(v.macerie_mondo() > subito);
}

TEST_CASE("limiti del danno: una bomba sulla strada la interrompe, e il genio la libera") {
    StatoTeatro s;
    s.sortite = 1, s.ora_h = 10.0;
    s.strade_interrotte.push_back({1000.0f, 2000.0f, 9.0f});    // un'ora fa: chiusa
    s.strade_interrotte.push_back({3000.0f, 4000.0f, 0.5f});    // quasi dieci ore fa: già libera
    const StatoTeatro t = StatoTeatro::da_testo(s.in_testo());
    REQUIRE(t.strade_interrotte.size() == 2);
    VoloProva v(DATI);
    v.imposta_stato(t);
    CHECK(v.strade_interrotte() == 1);
}

TEST_CASE("limiti del danno: il fuoco si allarga nei campi asciutti, non con la pioggia; l'hangar regge il primo colpo") {
    VoloProva v(DATI);
    StatoMeteo m;
    m.vento_medio = false;
    v.imposta_meteo(m);
    const auto& st = v.aereo().stato();
    v.accendi_cella_prova(st.x, st.y);
    CHECK(v.celle_in_fiamme() == 1);
    ComandiBanco cb;
    for (int i = 0; i < 3600 * 4; ++i) v.passo(cb, 1.0 / 60.0);
    CHECK(v.celle_in_fiamme() >= 1);
    const DanniCorpi d = DanniCorpi::carica(DATI + "/danni/corpi.toml");
    const CorpoFisico f = corpo_del_modello(Modello::carica(DATI + "/modelli/unita/u2015_has_di_1a_generazione_a_conchiglia.toml"));
    REQUIRE(d.classe(f) != nullptr);
    CHECK(d.classe(f)->nome == "rinforzato");
    CHECK(DanniCorpi::esito(*d.classe(f), f, 159.0, 0.0, 1.0).stato != StatoCorpo::crollato);
    // un elicottero che si chiama HAS.2 non è un hangar
    const CorpoFisico lynx = corpo_del_modello(Modello::carica(DATI + "/modelli/unita/u103_lynx_has_2_3_mk_80_86_88_sh_14.toml"));
    REQUIRE(d.classe(lynx) != nullptr);
    CHECK(d.classe(lynx)->nome == "aereo");
    // la sagoma viene dal volume: un camion da 35 m³ ne presenta una decina
    CHECK(sagoma_di(CorpoFisico{"", "veicolo", 8000.0, 35.0, 3.0, 4.0}) == doctest::Approx(10.7).epsilon(0.02));
}

TEST_CASE("limiti del danno: d'estate il bosco fa un fronte, in autunno brucia a chiazze, con la pioggia non si allarga") {
    // il fronte della 0.73 (5 m/min nelle conifere). Dal nodo 74 vale Rothermel, e la lettiera chiusa di conifere fa 0,5 m/min
    // (dossier 31 §4.6, modello 8 di Anderson): in un quarto d'ora non esce dalla sua cella. La prova nuova è in prove_effetti.cpp
    const auto brucia = [](int giorno, double pioggia) {
        VoloProva v(DATI);
        RegoleVolo r;
        r.effetti_074 = false;
        v.imposta_regole(r);
        v.imposta_sole(giorno, 12.0, 50.5, 9.7);
        StatoMeteo m;
        m.vento_medio = false;
        m.pioggia_mm_h = pioggia;
        v.imposta_meteo(m);
        // il mezzo della macchia di conifere più vicina al centro: quattro passi di conifere attorno
        for (int r = v.terreno().righe() / 2; r < v.terreno().righe() - 5; ++r)
            for (int c = v.terreno().colonne() / 2; c < v.terreno().colonne() - 5; ++c) {
                bool tutte = true;
                for (int a = -3; a <= 3 && tutte; ++a)
                    for (int b = -3; b <= 3 && tutte; ++b) tutte = v.terreno().suolo_cella(c + a, r + b) == Suolo::conifere;
                if (tutte) {
                    v.accendi_cella_prova(v.terreno().x(c), v.terreno().y(r));
                    v.fuoco_prova(30);   // un quarto d'ora
                    return v.celle_arse();
                }
            }
        return -1;
    };
    const int luglio = brucia(196, 0.0), ottobre = brucia(290, 0.0), pioggia = brucia(196, 4.0);
    MESSAGE("celle arse: luglio ", luglio, ", ottobre ", ottobre, ", con la pioggia ", pioggia);
    REQUIRE(luglio > 0);
    CHECK(luglio > ottobre);
    CHECK(ottobre >= 1);
    CHECK(pioggia == 1);
}

TEST_CASE("rilievo: il cratere sta nel suolo, con conca e labbro, e ogni copia del terreno ha i suoi") {
    Terreno t = Terreno::piatto(100, 90.0, 300.0);
    const Terreno intatta = t;
    t.timbra(10.0, 20.0, 4.8);
    const double H = 4.8 / 4.0, L = 4.8 * 0.08;
    CHECK(t.quota(10.0, 20.0) == doctest::Approx(300.0 - H));              // il fondo
    CHECK(t.quota(12.4, 20.0) == doctest::Approx(300.0 + L));              // il labbro
    CHECK(t.quota(10.0, 24.0) > 300.0);                                    // la coltre
    CHECK(t.quota(10.0, 24.0) < 300.0 + L);
    CHECK(t.quota(17.3, 20.0) == doctest::Approx(300.0));                  // oltre tre raggi niente
    CHECK(t.quota_griglia(10.0, 20.0) == doctest::Approx(300.0));
    CHECK(intatta.quota(10.0, 20.0) == doctest::Approx(300.0));
    CHECK(intatta.timbri().empty());
    // un tappeto di bombe non scava pozzi
    for (int i = 0; i < 5; ++i) t.timbra(10.0, 20.0, 4.8);
    CHECK(t.quota(10.0, 20.0) == doctest::Approx(300.0 - 1.2 * H));
    t.togli_timbri();
    CHECK(t.quota(10.0, 20.0) == doctest::Approx(300.0));
    // la maglia passa dai vertici come la griglia, e sulla diagonale fa la media dei due capi
    const Terreno v = Terreno::carica(DATI + "/terreno/fulda");
    const double x0 = v.x(500), y0 = v.y(500);
    CHECK(v.quota_maglia(x0 + 1e-6, y0 - 1e-6) == doctest::Approx(v.quota_cella(500, 500)).epsilon(1e-5));
    CHECK(v.quota_maglia(x0 + 45.0, y0 - 45.0) == doctest::Approx(0.5 * (v.quota_cella(500, 500) + v.quota_cella(501, 501))).epsilon(1e-6));
}

TEST_CASE("rilievo: la linea di vista radente si ferma sul labbro, quella alta no") {
    Terreno t = Terreno::piatto(100, 90.0, 300.0);
    CHECK(Radar::linea_di_vista(t, -33.0, 10.0, 300.2, 33.0, 10.0, 300.2));
    t.timbra(0.0, 10.0, 4.8);   // molto meno del passo della griglia: col solo campionamento non si vedrebbe
    CHECK_FALSE(Radar::linea_di_vista(t, -33.0, 10.0, 300.2, 33.0, 10.0, 300.2));
    CHECK(Radar::linea_di_vista(t, -33.0, 10.0, 301.0, 33.0, 10.0, 301.0));
    CHECK(Radar::linea_di_vista(t, -33.0, 30.0, 300.2, 33.0, 30.0, 300.2));   // accanto
}

TEST_CASE("rilievo: una bomba scava il suolo di quel volo, non degli altri, e nella sortita dopo la buca c'è ancora") {
    VoloProva a(DATI), b(DATI);
    double x = 0.0, y = 0.0;
    a.terreno().metri(50.4505, 9.7905, x, y);
    const double prima = a.terreno().quota(x, y);
    a.colpo_mondo(x, y, prima, 159.0);
    REQUIRE(a.crateri_mondo() == 1);
    const Terreno::Timbro k = a.terreno().timbri().front();
    const double fondo = a.terreno().quota(k.x, k.y);
    CHECK(fondo < a.terreno().quota_griglia(k.x, k.y) - 0.5);
    CHECK(a.terreno().quota(k.x + k.diametro / 2.0, k.y) > a.terreno().quota_griglia(k.x + k.diametro / 2.0, k.y));
    CHECK(b.terreno().quota(k.x, k.y) == doctest::Approx(a.terreno().quota_griglia(k.x, k.y)));
    // la seconda bomba sulla stessa buca parte da lì, e il suolo è lo stesso dopo il salvataggio
    a.colpo_mondo(k.x, k.y, fondo, 159.0);
    REQUIRE(a.crateri_mondo() == 2);
    const double dopo = a.terreno().quota(k.x, k.y);
    CHECK(dopo <= fondo);
    const StatoTeatro s = StatoTeatro::da_testo(a.chiudi_sortita(600.0).in_testo());
    b.imposta_stato(s);
    CHECK(b.terreno().timbri().size() == 2);
    CHECK(b.terreno().quota(k.x, k.y) == doctest::Approx(dopo));
    CHECK(b.terreno().quota(k.x + 2.0, k.y + 1.0) == doctest::Approx(a.terreno().quota(k.x + 2.0, k.y + 1.0)));
    // ricominciando la guerra il suolo torna intero
    b.imposta_stato(StatoTeatro{});
    CHECK(b.terreno().timbri().empty());
}

TEST_CASE("limiti del danno: l'hangar regge una bomba piccola, e scoppia dentro con una grande o col secondo colpo") {
    VoloProva v(DATI);
    double x = 0.0, y = 0.0;
    v.terreno().metri(49.44, 7.60, x, y);
    const auto mondo = Popolamento::carica(DATI, v.terreno());
    std::vector<Popolamento::CorpoVicino> vicini;
    mondo->corpi_vicini(x, y, 6000.0, vicini);
    std::vector<Popolamento::CorpoVicino> hangar;
    for (const auto& q : vicini)
        if (q.modello->nome.find("HAS di") != std::string::npos) hangar.push_back(q);
    REQUIRE(hangar.size() >= 2);
    const auto& a = hangar[0];
    v.colpo_mondo(a.x, a.y, a.z + a.alto, 60.0);
    CHECK(v.hangar_scoppiati() == 0);
    v.colpo_mondo(a.x, a.y, a.z + a.alto, 60.0);
    CHECK(v.hangar_scoppiati() == 1);       // sullo stesso buco
    const auto& b = hangar[1];
    v.colpo_mondo(b.x, b.y, b.z + b.alto, 159.0);
    CHECK(v.hangar_scoppiati() == 2);       // più del requisito: subito
}

TEST_CASE("mondo: il teatro è popolato e le case sono uguali a ogni partita") {
    const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    const auto a = Popolamento::carica(DATI, t), b = Popolamento::carica(DATI, t);
    CHECK(a->quante_celle() > 500000);
    CHECK(a->quanti_punti() > 100000);
    CHECK(a->quanti_pezzi_di_strada() > 100000);
    // un blocco del centro di Francoforte e uno di Fulda: le cose vengono dal seme della cella, non da chi le chiede prima
    double x, y;
    int provati = 0, sul_mare = 0;
    std::size_t tot = 0;
    for (const auto& [la, lo] : {std::pair{50.11, 8.68}, std::pair{50.555, 9.68}, std::pair{51.34, 12.37}}) {
        t.metri(la, lo, x, y);
        const int bc = static_cast<int>((x - t.ovest()) / t.lato() / 32), br = static_cast<int>((t.nord() - y) / t.lato() / 32);
        a->cose_del_blocco(bc + 1, br);   // l'ordine delle richieste non conta
        const auto& ca = a->cose_del_blocco(bc, br);
        const auto& cb = b->cose_del_blocco(bc, br);
        REQUIRE(ca.size() == cb.size());
        CHECK(ca.size() > 100);
        tot += ca.size();
        for (std::size_t i = 0; i < ca.size(); ++i) {
            CHECK(ca[i].modello == cb[i].modello);
            CHECK(ca[i].x == cb[i].x);
            CHECK(ca[i].y == cb[i].y);
            const double zt = t.quota(ca[i].x, ca[i].y);
            if (std::abs(zt - ca[i].z) > 15.0) ++sul_mare;
        }
        ++provati;
    }
    CHECK(provati == 3);
    CHECK(tot > 300);
    CHECK(sul_mare == 0);
}

TEST_CASE("mondo: gli ostacoli sono cercati a riquadri e il risultato è quello di tutti") {
    const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    const auto l = Luoghi::carica(DATI, t);
    REQUIRE(l->ostacoli().size() > 1000);
    std::size_t visti = 0;
    for (std::size_t i = 0; i < l->ostacoli().size(); i += 97) {
        const Ostacolo& o = l->ostacoli()[i];
        CHECK(l->urta(o.x, o.y, o.cima - 1.0) != nullptr);
        CHECK(l->cima(o.x, o.y, 200.0) >= o.cima);
        CHECK(l->urta(o.x, o.y, 1e5) == nullptr);
        ++visti;
    }
    CHECK(visti > 10);
    double fuori = -std::numeric_limits<double>::infinity();
    CHECK(l->cima(1e7, 1e7, 200.0) == fuori);
}

TEST_CASE("sportello del cannone: chiuso sta sulla pelle dell'aereo, non sospeso") {
    const Modello m = Modello::carica(DATI + "/modelli/prizrak.toml");
    int prima = -1, ultima = -1;
    for (const auto& p : m.parti)
        if (p.nome == "sportello_cannone") prima = p.prima, ultima = p.ultima;
    REQUIRE(prima >= 0);
    const auto vert = [&](int i) { return V3{m.vertici[3 * static_cast<std::size_t>(i)], m.vertici[3 * static_cast<std::size_t>(i) + 1], m.vertici[3 * static_cast<std::size_t>(i) + 2]}; };
    V3 centro{0, 0, 0};
    int n = 0;
    for (int f = prima; f <= ultima; ++f)
        for (const int v : m.facce[static_cast<std::size_t>(f)]) centro = centro + vert(v), ++n;
    centro = centro * (1.0 / n);
    // lungo la verticale, la pelle più vicina fra le facce che non sono lo sportello né il foro
    double meglio = 1e9;
    for (std::size_t f = 0; f < m.facce.size(); ++f) {
        if (static_cast<int>(f) >= prima && static_cast<int>(f) <= ultima) continue;
        // il foro si sposta con lo sportello: se contasse, un pezzo sospeso passerebbe la prova
        if (m.materiali[static_cast<std::size_t>(m.materiale_faccia[f])].nome == "vano") continue;
        const auto& q = m.facce[f];
        for (std::size_t k = 1; k + 1 < q.size(); ++k) {
            const V3 a = vert(q[0]), b = vert(q[k]), c = vert(q[k + 1]);
            const double de = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
            if (std::abs(de) < 1e-9) continue;
            const double u = ((centro.x - a.x) * (c.y - a.y) - (c.x - a.x) * (centro.y - a.y)) / de, w = ((b.x - a.x) * (centro.y - a.y) - (centro.x - a.x) * (b.y - a.y)) / de;
            if (u < 0.0 || w < 0.0 || u + w > 1.0) continue;
            meglio = std::min(meglio, std::abs(a.z + u * (b.z - a.z) + w * (c.z - a.z) - centro.z));
        }
    }
    MESSAGE("dal centro dello sportello alla pelle: ", meglio, " m");
    CHECK(meglio < 0.1);
    // aperto di 90° gira verso fuori: col verso opposto finisce dentro la fusoliera, e non si vede
    double aperto_z = centro.z;
    for (const auto& p : m.parti)
        if (p.nome == "sportello_cannone") {
            REQUIRE(std::abs(p.asse[0]) == doctest::Approx(1.0));
            const double dy = centro.y - p.perno[1];
            aperto_z = p.perno[2] + p.asse[0] * dy;
        }
    CHECK(aperto_z > centro.z + 0.1);
}

TEST_CASE("carta: un punto di rotta si trascina; un clic da solo fa quello di prima; i punti fermi restano fermi") {
    ScenaMissione scena(DATI, FILE_MISSIONE);
    VoloProva& v = scena.volo();
    const auto r = v.rotta();
    REQUIRE(r.size() >= 3);
    const double x0 = r[1].x, y0 = r[1].y;
    v.clic_piano(x0, y0, 300.0);
    v.trascina_piano(x0 + 1000.0, y0 + 500.0);
    v.trascina_piano(x0 + 2000.0, y0 + 1000.0);
    v.rilascia_piano();
    CHECK(v.rotta()[1].x == doctest::Approx(x0 + 2000.0));
    CHECK(v.rotta()[1].y == doctest::Approx(y0 + 1000.0));
    CHECK(v.selezionato() == -1);
    // dopo il rilascio il mouse che si muove non porta via niente
    v.trascina_piano(x0, y0);
    CHECK(v.rotta()[1].x == doctest::Approx(x0 + 2000.0));
    // un clic senza tirare sceglie e basta
    v.clic_piano(v.rotta()[1].x, v.rotta()[1].y, 300.0);
    v.rilascia_piano();
    CHECK(v.selezionato() == 1);
    v.clic_piano(v.rotta()[1].x, v.rotta()[1].y, 300.0);
    // l'ultimo punto non si sposta
    const std::size_t u = v.rotta().size() - 1;
    const double xu = v.rotta()[u].x;
    v.clic_piano(xu, v.rotta()[u].y, 300.0);
    v.trascina_piano(xu + 3000.0, v.rotta()[u].y);
    v.rilascia_piano();
    CHECK(v.rotta()[u].x == doctest::Approx(xu));
    // fuori dalla zona si ferma all'ultimo posto buono
    const double xb = v.rotta()[1].x, yb = v.rotta()[1].y;
    v.clic_piano(xb, yb, 300.0);
    v.trascina_piano(1e8, 1e8);
    v.rilascia_piano();
    CHECK(v.rotta()[1].x == doctest::Approx(xb));
}

TEST_CASE("briefing: la legenda è quella di F3, e un clic sulla foto la ingrandisce senza toccare il piano") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    Tela prima, dopo;
    m.disegna(prima, 0.0, {});
    ComandiBanco c;
    c.clic.tipo = ClicSchermo::Tipo::sinistro;
    c.clic.x = ScenaMissione::FOTO_PICCOLA.x + 20, c.clic.y = ScenaMissione::FOTO_PICCOLA.y + 30;
    const auto piano = m.volo().rotta().size();
    m.passo(c, 1.0 / 60.0);
    m.disegna(dopo, 0.0, {});
    int diversi = 0;
    for (int y = TAVOLA.y + 322; y < fondo(TAVOLA); ++y)
        for (int x = TAVOLA.x + 450; x < TAVOLA.x + 500; ++x) diversi += prima.riga(y)[x] != dopo.riga(y)[x];
    CHECK(diversi > 100);
    CHECK(m.volo().rotta().size() == piano);
    m.passo(c, 1.0 / 60.0);
    m.disegna(dopo, 0.0, {});
    diversi = 0;
    for (int y = 0; y < ALTEZZA_TELA; ++y)
        for (int x = 0; x < LARGHEZZA_TELA; ++x) diversi += prima.riga(y)[x] != dopo.riga(y)[x];
    CHECK(diversi == 0);
}

TEST_CASE("registratore: con la bomba in volo prende l'immagine della torretta anche se sullo schermo non c'è (0.72.2)") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    PilotaProva::regole(m.opzioni_gioco().regole);   // dal nodo 74: non ti abbattono
    ComandiBanco c;
    c.conferma = true;
    m.passo(c, 1.0 / 60.0);
    PilotaProva pilota;
    m.volo().scegli_vista("esterna");   // dalla vista esterna la TV non si vede mai
    bool sganciato = false;
    Tela t;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        const ComandiBanco comandi = pilota.comandi(m.volo());
        sganciato = sganciato || comandi.sgancio;
        m.passo(comandi, 1.0 / 60.0);
        if (sganciato && i % 10 == 0 && m.fase() == ScenaMissione::Fase::volo) m.disegna(t, 1.0, {});
    }
    REQUIRE(sganciato);
    CHECK(m.volo().registrazione().w > 0);
    CHECK(m.volo().registrazione().t > 0.0);
}
