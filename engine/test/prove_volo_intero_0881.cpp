// Correzione 0.88.1 (docs/07 §6): i voli interi dalla Sosna che i nodi 85–88 non potevano provare, perché il pilota di prova non decollava e
// non atterrava. «Cintura nord» ai suoi due gradini (guerra limitata e convenzionale) col pilota degli attacchi; «Poligono in casa» (guerra
// fredda e crisi) e «Misura» (guerra fredda) col pilota dei tratti, a baie vuote. Ogni volo comincia fermo sulla pista e finisce fermo sulla
// pista: esito e voto sono quelli del nodo 86, giudicati sul volo vero. Sono le prove più lunghe della suite (un volo di «Cintura nord» è
// di 45 minuti di simulazione): una per caso, così la suite a fette le distribuisce.

#include <cmath>
#include <memory>
#include <optional>
#include <string>

#include "conflitto.hpp"
#include "doctest.h"
#include "giudizio.hpp"
#include "missione.hpp"
#include "pilota_prova.hpp"
#include "pilota_tratti.hpp"
#include "scena_missione.hpp"
#include "sommario_nel_foglio.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

bool nel_registro(const VoloProva& v, const std::string& pezzo) {
    for (const auto& r : v.registro())
        if (r.testo.find(pezzo) != std::string::npos) return true;
    return false;
}
bool negli_eventi(const Missione& m, const std::string& pezzo) {
    for (const auto& e : m.eventi())
        if (e.testo.find(pezzo) != std::string::npos) return true;
    return false;
}

struct Intero {
    std::unique_ptr<ScenaMissione> m;
    double t_verde = -1.0, t_stacco = -1.0, t_contatto = -1.0, contatto_ms = -1.0;
    bool baie_vuote = true;   // nessuna arma montata in nessuna baia, dal decollo all'atterraggio
};

// La missione dalla Sosna, al gradino dato (o a quello di serie), volata fino al debriefing. Il pilota degli attacchi vola coi danni «non
// ti abbattono» come sempre; quello dei tratti con le regole di serie, come da riga di comando
Intero vola(const std::string& foglio, std::optional<Gradino> gradino, bool tratti) {
    Intero r;
    r.m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/" + foglio + ".toml");
    ScenaMissione& m = *r.m;
    if (!tratti) PilotaProva::regole(m.opzioni_gioco().regole);
    if (gradino) m.imposta_gradino(*gradino);
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    REQUIRE(m.volo().a_terra());
    PilotaProva pp;
    PilotaTratti pt;
    for (int i = 0; i < 60 * 3600 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        const ComandiBanco c = tratti ? pt.comandi(m.volo(), m.missione()) : pp.comandi(m.volo());
        m.passo(c, DT);
        const VoloProva& v = m.volo();
        if (r.t_verde < 0.0 && v.torre_verde()) r.t_verde = v.tempo();
        if (r.t_stacco < 0.0 && !v.a_terra()) r.t_stacco = v.tempo();
        if (r.t_stacco > 0.0 && r.t_contatto < 0.0 && v.a_terra()) r.t_contatto = v.tempo(), r.contatto_ms = v.contatto_ms();
        for (const auto& b : v.carico_montato().baie) r.baie_vuote = r.baie_vuote && b.arma.empty();
    }
    CHECK((tratti ? pt.pista().da_terra() : pp.pista().da_terra()));
    return r;
}

// Quel che vale per ogni volo intero: decollo dopo il verde, contatto senza rompere niente, fermi sulla Sosna, missione chiusa da rientro
void dalla_sosna_alla_sosna(const Intero& r) {
    const ScenaMissione& m = *r.m;
    const Missione& mi = m.missione();
    MESSAGE(mi.dati().nome << " in " << std::string(nome_gradino(m.gradino_del_volo())) << ": verde a " << r.t_verde << " s, stacco a " << r.t_stacco << " s, contatto a " << r.t_contatto
                           << " s (" << r.contatto_ms << " m/s, " << m.volo().contatto_m() << " m dalla soglia), fine a " << mi.tempo() << " s; " << std::string(nome_esito(mi.esito()))
                           << ", voto " << mi.voto());
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(r.t_verde == doctest::Approx(20.0).epsilon(0.02));
    CHECK(r.t_stacco > r.t_verde);
    CHECK_FALSE(nel_registro(m.volo(), "PARTITO SENZA IL VERDE"));
    CHECK(r.t_contatto > r.t_stacco);
    CHECK(r.contatto_ms < 3.0);   // né «molto duro» né la gamba che cede
    CHECK(mi.fine() == FineMissione::rientro);
    CHECK(negli_eventi(mi, "fermo sulla pista della Sosna"));
    CHECK_FALSE(m.volo().schiantato());
    CHECK(m.volo().fermo() == VoloProva::Fermo::sosna);
    REQUIRE(mi.giudizio_del_gradino().has_value());
    CHECK(mi.giudizio_del_gradino()->gradino == m.gradino_del_volo());
    prova_0891::sommario_nel_foglio(*r.m);   // 0.89.1: il sommario del debriefing sta nel foglio, o a pagine
}

void cintura_nord(Gradino g, bool di_serie) {
    const Intero r = vola("cintura_nord", di_serie ? std::nullopt : std::optional<Gradino>(g), false);
    const ScenaMissione& m = *r.m;
    REQUIRE(m.gradino_del_volo() == g);
    dalla_sosna_alla_sosna(r);
    const Missione& mi = m.missione();
    const Giudizio& gi = *mi.giudizio_del_gradino();
    // l'attacco: una KAB-500L sull'HPI della sezione A di Flechtdorf, come «Porta aperta» (il pilota di prova sgancia una volta). L'HPI B
    // resta: la missione è parziale
    CHECK(m.volo().kab_rimaste() == 1);
    CHECK(nel_registro(m.volo(), "IMPATTO KAB N. 1 GUIDATA"));
    CHECK(mi.esito() == EsitoMissione::parziale);
    CHECK(mi.voto() == 3);
    // in guerra limitata Flechtdorf sta nel settore di Fulda: niente passaggio di gradino; i danni «non ti abbattono» danno coefficiente 0
    CHECK_FALSE(gi.passaggio);
    CHECK_FALSE(gi.voto_uno());
    CHECK(gi.coefficiente == 0.0);
    CHECK(gi.voto == mi.voto());
}
}  // namespace

TEST_CASE("volo intero 0.88.1: «Cintura nord» in guerra limitata (di serie), dalla Sosna alla Sosna") { cintura_nord(Gradino::guerra_limitata, true); }

TEST_CASE("volo intero 0.88.1: «Cintura nord» in guerra convenzionale, dalla Sosna alla Sosna") { cintura_nord(Gradino::guerra_convenzionale, false); }

TEST_CASE("volo intero 0.88.1: «Poligono in casa» in guerra fredda, dal decollo all'atterraggio a baie vuote") {
    const Intero r = vola("poligono_in_casa", std::nullopt, true);
    const ScenaMissione& m = *r.m;
    REQUIRE(m.gradino_del_volo() == Gradino::guerra_fredda);
    dalla_sosna_alla_sosna(r);
    CHECK(r.baie_vuote);
    CHECK(m.volo().kab_rimaste() == 0);
    const Missione& mi = m.missione();
    CHECK(mi.compiti().compiuto());
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() == 5);
    CHECK_FALSE(mi.giudizio_del_gradino()->compito_fallito);
    CHECK(mi.giudizio_del_gradino()->penalita.empty());
}

TEST_CASE("volo intero 0.88.1: «Poligono in casa» in crisi, dal decollo all'atterraggio a baie vuote") {
    const Intero r = vola("poligono_in_casa", Gradino::crisi, true);
    const ScenaMissione& m = *r.m;
    REQUIRE(m.gradino_del_volo() == Gradino::crisi);
    dalla_sosna_alla_sosna(r);
    CHECK(r.baie_vuote);
    const Missione& mi = m.missione();
    CHECK(mi.compiti().compiuto());
    // in crisi le armi del Patto sono in posizione: dentro il piano della sortita nessuno spara al Prizrak
    CHECK_FALSE(nel_registro(m.volo(), "SCOPPIO"));
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() == 5);
}

TEST_CASE("volo intero 0.88.1: «Misura» in guerra fredda, dal decollo all'atterraggio a baie vuote") {
    const Intero r = vola("misura", std::nullopt, true);
    const ScenaMissione& m = *r.m;
    REQUIRE(m.gradino_del_volo() == Gradino::guerra_fredda);
    dalla_sosna_alla_sosna(r);
    CHECK(r.baie_vuote);
    const Missione& mi = m.missione();
    CHECK(mi.compiti().compiuto());
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() == 5);
}
