#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "doctest.h"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "pilota_prova.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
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
    for (int y = 200; y < 300; ++y)
        for (int x = 260; x < 380; ++x) {
            const auto px = v.palette().rgb(t.at(x, y));
            if (px[0] < 110 && px[1] < 110 && px[2] < 120 && std::abs(px[0] - px[1]) < 25) ++scuri;   // il grigio della vernice
        }
    CHECK(scuri > 200);
    // F5 di nuovo: destra, davanti, sinistra, sopra, sotto. Ognuna mostra davvero l'aereo, e ognuna un'immagine diversa dalle altre
    std::vector<std::vector<std::uint8_t>> immagini;
    auto fotografa = [&] {
        v.disegna(t, 0.5, {});
        std::vector<std::uint8_t> im;
        for (int y = 20; y < 460; ++y)   // senza le scritte, in alto e in basso
            for (int x = 0; x < 640; ++x) im.push_back(t.at(x, y));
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
    CHECK(a.avanza(10.0) == 1);   // il radar è tornato, il serbatoio no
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
    CHECK(s.ora_h == doctest::Approx(4.5));
    CHECK(s.perso(GT::struttura, std::to_string(h)));
    CHECK(s.perdite.front().ora_h == doctest::Approx(0.5));
    CHECK(s.perdite.front().ripara_h == doctest::Approx(336.0));
    StatoTeatro dopo = s;
    dopo.avanza(400.0);
    v.imposta_stato(dopo);
    CHECK_FALSE(v.istanze_luoghi()[h].relitto);
}

TEST_CASE("teatro: senza sala macchine le città vicine restano senza corrente; la centrale lontana non c'entra") {
    VoloProva v(DATI);
    CHECK(v.citta_al_buio().empty());
    const auto& cat = v.luoghi().tutti();
    // una centrale che sia l'unica attorno a una città
    int centrale = -1, citta = -1;
    for (int c = 0; c < static_cast<int>(cat.size()) && centrale < 0; ++c) {
        if (cat[static_cast<std::size_t>(c)].tipo != Luogo::Tipo::citta) continue;
        int vicine = 0, quale = -1;
        for (int k = 0; k < static_cast<int>(cat.size()); ++k)
            if (cat[static_cast<std::size_t>(k)].tipo == Luogo::Tipo::centrale && std::hypot(cat[static_cast<std::size_t>(k)].x - cat[static_cast<std::size_t>(c)].x, cat[static_cast<std::size_t>(k)].y - cat[static_cast<std::size_t>(c)].y) < 40000.0) ++vicine, quale = k;
        if (vicine == 1) centrale = quale, citta = c;
    }
    REQUIRE(centrale >= 0);
    StatoTeatro s;
    s.sortite = 1;
    int sale = 0;
    const auto& pr = v.luoghi().proprieta();
    for (std::size_t k = 0; k < pr.size(); ++k)
        if (pr[k].luogo == centrale && pr[k].modello == "sala_macchine") s.aggiungi({GT::struttura, std::to_string(k), cat[static_cast<std::size_t>(centrale)].nome, "edificio", 0.0, 336.0}), ++sale;
    REQUIRE(sale > 0);
    v.imposta_stato(s);
    CHECK(std::binary_search(v.citta_al_buio().begin(), v.citta_al_buio().end(), citta));
    const auto righe = v.dal_comando();
    CHECK(std::any_of(righe.begin(), righe.end(), [](const std::string& r) { return r.find("AL BUIO") != std::string::npos; }));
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
    CHECK(voce.riparato_fra_h == doctest::Approx(8.0));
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
    CHECK(m.stato_teatro().ora_h > 4.0);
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
