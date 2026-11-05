#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "doctest.h"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "pilota_prova.hpp"
#include "scena_missione.hpp"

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

