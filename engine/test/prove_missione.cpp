#include <cmath>
#include <string>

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
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo()), 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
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

TEST_CASE("volo: la vista esterna col modello del Prizrak, tre inquadrature") {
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
    v.passo(c, 1.0 / 60.0);   // F5 di nuovo: di lato
    CHECK(v.inquadratura() == 1);
    v.passo(c, 1.0 / 60.0);
    CHECK(v.inquadratura() == 2);   // sull'arma in volo; senza armi, come l'inseguimento
    v.disegna(t, 0.5, {});
    v.passo(c, 1.0 / 60.0);
    CHECK(v.inquadratura() == 0);
    c.vista = "frontale";
    v.passo(c, 1.0 / 60.0);
    CHECK(v.vista() == "frontale");
}
