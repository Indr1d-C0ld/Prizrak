#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "doctest.h"
#include "giudizio.hpp"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "nato.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 104 (regola sickels_104; docs/07 §6 «Nodo 104», decisione C13 dell'utente del 14/12/2026; dossier 08 §4.5, §4.8 n. 4, §4.9 n. 4):
// «Cavalleria a terra», il colpo all'alba sui piazzali di Sickels. I reparti del foglio solo in quel volo, l'obiettivo dei velivoli a terra,
// i mezzi militari del mondo che non sono civili, il volo intero del pilota di prova, «Porta aperta» e i nastri di prima.
namespace {
const std::string DATI_S = PRIZRAK_DATI;
constexpr double DT_S = 1.0 / 60.0;

std::string esa_s(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}

const Terreno& terreno_s() {
    static const Terreno t = Terreno::carica(DATI_S + "/terreno/fulda");
    return t;
}

// Una missione col pilota di prova fino al debriefing; regola e gradino facoltativi
std::unique_ptr<ScenaMissione> vola_s(const std::string& foglio, bool regola = true, std::optional<Gradino> gradino = std::nullopt, int minuti = 60) {
    auto m = std::make_unique<ScenaMissione>(DATI_S, DATI_S + "/missioni/" + foglio + ".toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.sickels_104 = regola;
    if (gradino) m->imposta_gradino(*gradino);
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_S);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 60 * minuti && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_S);
    return m;
}
}  // namespace

TEST_CASE("sickels 0.104, indagine: il volo del pilota di prova passo per passo (solo con PRIZRAK_INDAGINE_104)") {
    if (!std::getenv("PRIZRAK_INDAGINE_104")) return;
    auto m = std::make_unique<ScenaMissione>(DATI_S, DATI_S + "/missioni/cavalleria_a_terra.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_S);
    PilotaProva pilota;
    double t_sgancio = -1.0;
    std::size_t letti = 0;
    for (int i = 0; i < 60 * 3600 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(pilota.comandi(m->volo(), m->missione()), DT_S);
        const VoloProva& v = m->volo();
        if (t_sgancio < 0.0 && v.kab_rimaste() < 2) t_sgancio = v.tempo();
        const auto& s = v.aereo().stato();
        if (t_sgancio >= 0.0 && v.tempo() < t_sgancio + 240.0 && i % 120 == 0) {
            double lat = 0, lon = 0;
            v.terreno().gradi(s.x, s.y, lat, lon);
            std::printf("%7.1f s  %.4f %.4f  quota %5.0f m sul suolo %5.0f  prua %5.1f  becc %5.1f  v %5.0f\n", v.tempo(), lat, lon, s.z, s.z - v.terreno().quota(s.x, s.y), v.aereo().prua(), v.aereo().beccheggio(), v.aereo().velocita());
        }
        for (; letti < v.registro().size(); ++letti) {
            const auto& r = v.registro()[letti];
            if (r.testo.find("MIM") != std::string::npos || r.testo.find("SGANCIO") != std::string::npos || r.testo.find("IMPATTO") != std::string::npos || r.testo.find("NEL MONDO") != std::string::npos ||
                r.testo.find("URTO") != std::string::npos || r.testo.find("FUOCO") != std::string::npos)
                std::printf("%7.1f s  %s\n", r.t, r.testo.c_str());
        }
    }
    const Missione& mi = m->missione();
    std::printf("esito %s, voto %d, fine %d, %.1f s, elicotteri %d su %d, civili %d, protetti %d, impronta %s\n", nome_esito(mi.esito()), mi.voto(), static_cast<int>(mi.fine()), mi.tempo(), mi.primari_distrutti(), mi.primari_totali(),
                mi.civili_colpiti(), mi.siti_protetti_colpiti(), esa_s(m->impronta()).c_str());
}

namespace {
// I pezzi NATO di Sickels in un volo appena partito
int pezzi_sickels(VoloProva& v) {
    ArmiNato* n = v.nato_per_prova();
    if (!n) return -1;
    int k = 0;
    for (const PezzoNato& p : n->pezzi()) k += p.nome.find("Sickels") != std::string::npos;
    return k;
}
std::unique_ptr<ScenaMissione> parti_s(const std::string& foglio, bool regola, std::optional<Gradino> gradino = std::nullopt) {
    auto m = std::make_unique<ScenaMissione>(DATI_S, DATI_S + "/missioni/" + foglio + ".toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.sickels_104 = regola;
    if (gradino) m->imposta_gradino(*gradino);
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_S);
    for (int i = 0; i < 60; ++i) m->passo({}, DT_S);
    return m;
}
}  // namespace

TEST_CASE("sickels 0.104: la regola è accesa di serie, e il foglio si carica coi velivoli, i reparti e i due gradini") {
    CHECK(RegoleVolo{}.sickels_104);
    const DatiMissione d = DatiMissione::carica(DATI_S + "/missioni/cavalleria_a_terra.toml", terreno_s());
    CHECK(d.nome == "Cavalleria a terra");
    CHECK(d.ordine == 22);
    CHECK(d.decollo);
    CHECK_FALSE(d.altri_siti);   // il set minimo del dossier 04 §6.4, come le missioni del dossier 08 §4.9
    CHECK(d.conflitto.ammette(Gradino::guerra_limitata));
    CHECK(d.conflitto.ammette(Gradino::guerra_convenzionale));
    CHECK_FALSE(d.conflitto.ammette(Gradino::guerra_fredda));
    CHECK_FALSE(d.conflitto.ammette(Gradino::crisi));
    CHECK(d.conflitto.di_serie == Gradino::guerra_limitata);
    CHECK(d.conflitto.zona.size() == 6);
    CHECK(d.velivoli == 4);
    CHECK(d.velivoli_raggio_m == doctest::Approx(700.0));
    CHECK(d.punto_raggio_m == doctest::Approx(60.0));
    CHECK(d.primari.empty());
    REQUIRE(d.reparti.size() == 2);
    CHECK(d.reparti[0].sistema == "vulcan");
    CHECK(d.reparti[1].sistema == "stinger");
    // le difese stanno nelle postazioni scavate della base, entro 1 km dal centro dell'obiettivo
    for (const DatiReparto& r : d.reparti) CHECK(std::hypot(r.x - d.velivoli_x, r.y - d.velivoli_y) < 1000.0);
    // B è sui piazzali, dentro il raggio dei velivoli
    for (const auto& p : d.rotta)
        if (p.nome == "B") CHECK(std::hypot(p.x - d.velivoli_x, p.y - d.velivoli_y) < 500.0);
    // l'editor lo riscrive e lo rilegge uguale
    const std::string t = d.in_toml();
    const DatiMissione e = DatiMissione::carica("cavalleria_riscritta.toml", terreno_s(), t);
    CHECK(e.velivoli == d.velivoli);
    CHECK(e.velivoli_x == doctest::Approx(d.velivoli_x));
    CHECK(e.velivoli_raggio_m == doctest::Approx(d.velivoli_raggio_m));
    REQUIRE(e.reparti.size() == d.reparti.size());
    for (std::size_t k = 0; k < e.reparti.size(); ++k) {
        CHECK(e.reparti[k].nome == d.reparti[k].nome);
        CHECK(e.reparti[k].sistema == d.reparti[k].sistema);
        CHECK(e.reparti[k].x == doctest::Approx(d.reparti[k].x).epsilon(1e-6));
        CHECK(e.reparti[k].pezzi == d.reparti[k].pezzi);
    }
    // un reparto senza sistema non si carica
    CHECK_THROWS(DatiMissione::carica("rotto.toml", terreno_s(), t + "\n[[reparto]]\nnome = \"x\"\n"));
}

TEST_CASE("sickels 0.104: le difese di Sickels ci sono solo nel volo del foglio che le dichiara, e a regola accesa") {
    {
        auto m = parti_s("cavalleria_a_terra", true);
        REQUIRE(m->fase() == ScenaMissione::Fase::volo);
        CHECK(pezzi_sickels(m->volo()) == 2);
        for (const PezzoNato& p : m->volo().nato_per_prova()->pezzi())
            if (p.nome.find("Sickels") != std::string::npos) CHECK(p.stato == StatoPezzo::in_posizione);   // guerra limitata: in posizione
    }
    {
        auto m = parti_s("cavalleria_a_terra", false);
        CHECK(pezzi_sickels(m->volo()) == 0);
    }
    {
        auto a = parti_s("porta_aperta", true), b = parti_s("porta_aperta", false);
        CHECK(pezzi_sickels(a->volo()) == 0);
        CHECK(a->volo().nato_per_prova()->pezzi().size() == b->volo().nato_per_prova()->pezzi().size());
        CHECK(a->volo().nato_per_prova()->impronta() == b->volo().nato_per_prova()->impronta());
    }
    {
        // un foglio con un sistema che lo scenario non ha: il volo resta senza le armi NATO, come per uno scenario sbagliato
        auto m = std::make_unique<ScenaMissione>(DATI_S, DATI_S + "/missioni/cavalleria_a_terra.toml");
        DatiReparto r;
        r.nome = "prova", r.sistema = "non_esiste";
        m->volo().imposta_reparti_foglio({r});
        m->volo().imposta_partenza(50.6, 9.6, 500.0, 180.0);
        CHECK(m->volo().nato_per_prova() == nullptr);
    }
}

TEST_CASE("sickels 0.104: una bomba sulla fila degli AH-1S: gli elicotteri fuori uso contano per l'obiettivo e non sono civili; a regola spenta erano «edifici civili»") {
    for (const bool regola : {true, false}) {
        CAPTURE(regola);
        auto m = parti_s("cavalleria_a_terra", regola);
        VoloProva& v = m->volo();
        const DatiMissione& d = m->missione().dati();
        double bx = 0, by = 0;
        terreno_s().metri(50.54446, 9.64079, bx, by);
        v.prova_bomba_a(bx, by);
        const int fuori = v.velivoli_fuori_uso(d.velivoli_x, d.velivoli_y, d.velivoli_raggio_m);
        MESSAGE("KAB-500L fra il secondo e il terzo AH-1S: velivoli fuori uso ", fuori, ", civili ", v.conteggio_mondo().civili, ", crollati ", v.conteggio_mondo().crollati, ", gravi ", v.conteggio_mondo().gravi);
        CHECK(fuori >= 2);
        CHECK(v.velivoli_fuori_uso(d.velivoli_x, d.velivoli_y, 50.0) <= fuori);
        if (regola) CHECK(v.conteggio_mondo().civili == 0);
        else CHECK(v.conteggio_mondo().civili >= 2);   // il conto di prima: gli elicotteri fermi valevano edifici civili
        // fuori uso da una sortita di prima: non sono merito del volo dopo
        StatoTeatro st = v.chiudi_sortita(60.0);
        CHECK(st.corpi.size() >= static_cast<std::size_t>(fuori));
        auto n = std::make_unique<ScenaMissione>(DATI_S, DATI_S + "/missioni/cavalleria_a_terra.toml");
        n->opzioni_gioco().regole.sickels_104 = regola;
        n->imposta_stato(st);
        ComandiBanco c;
        c.conferma = true;
        n->passo(c, DT_S);
        n->passo({}, DT_S);
        CHECK(n->volo().velivoli_fuori_uso(d.velivoli_x, d.velivoli_y, d.velivoli_raggio_m) == 0);
    }
}

TEST_CASE("sickels 0.104: «Cavalleria a terra» volata per intero dal pilota di prova: dalla Sosna, la KAB-500L sulla fila degli AH-1S, il rientro; il nastro fedele") {
    auto m = std::make_unique<ScenaMissione>(DATI_S, DATI_S + "/missioni/cavalleria_a_terra.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_S);
    PilotaProva pilota;
    int fase_max_vulcan = 0, fase_max_stinger = 0;
    for (int i = 0; i < 60 * 3600 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(pilota.comandi(m->volo(), m->missione()), DT_S);
        if (i % 30 == 0)
            if (ArmiNato* n = m->volo().nato_per_prova())
                for (const PezzoNato& p : n->pezzi()) {
                    if (p.nome.find("Vulcan di Sickels") != std::string::npos) fase_max_vulcan = std::max(fase_max_vulcan, static_cast<int>(p.fase));
                    if (p.nome.find("Stinger di Sickels") != std::string::npos) fase_max_stinger = std::max(fase_max_stinger, static_cast<int>(p.fase));
                }
    }
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const Missione& mi = m->missione();
    const VoloProva& v = m->volo();
    std::string fatti;
    for (const auto& r : v.registro())
        if (r.testo.find("SGANCIO") != std::string::npos || r.testo.find("IMPATTO") != std::string::npos || r.testo.find("NEL MONDO") != std::string::npos || r.testo.find("LANCIO") != std::string::npos)
            fatti += "\n    " + std::to_string(static_cast<int>(r.t)) + " s: " + r.testo;
    for (const auto& f : v.fatti_nato())
        if (f.second.find("Sickels") != std::string::npos) fatti += "\n    NATO " + std::to_string(static_cast<int>(f.first)) + " s: " + f.second;
    MESSAGE("«Cavalleria a terra»: ", std::string(nome_esito(mi.esito())), ", voto ", mi.voto(), ", fine ", static_cast<int>(mi.fine()), " a ", mi.tempo(), " s; elicotteri ", mi.primari_distrutti(), " su ", mi.primari_totali(), "; civili ",
            mi.civili_colpiti(), ", protetti ", mi.siti_protetti_colpiti(), "; impronta ", esa_s(m->impronta()), ", passi ", m->passi(), "; fase più alta del Vulcan di Sickels ", std::string(nome_fase(static_cast<FasePezzo>(fase_max_vulcan))),
            ", dello Stinger ", std::string(nome_fase(static_cast<FasePezzo>(fase_max_stinger))), fatti);
    CHECK(mi.fine() == FineMissione::rientro);
    CHECK(mi.esito() == EsitoMissione::parziale);
    CHECK(mi.voto() == 3);
    CHECK(mi.primari_totali() == 4);
    CHECK(mi.primari_distrutti() == 3);
    CHECK(mi.civili_colpiti() == 0);
    CHECK(mi.siti_protetti_colpiti() == 0);
    REQUIRE(mi.giudizio_del_gradino());
    CHECK(mi.giudizio_del_gradino()->gradino == Gradino::guerra_limitata);
    CHECK_FALSE(mi.giudizio_del_gradino()->passaggio);
    if (const char* q = std::getenv("PRIZRAK_NASTRO_104")) m->registro().salva(q);
    const RegistroComandi nastro = RegistroComandi::da_byte(m->registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    ScenaReplay r(DATI_S, nastro);
    r.completa();
    CHECK_FALSE(r.divergenza());
    CHECK(r.dal_vivo().opzioni_gioco().regole.sickels_104);
}

TEST_CASE("sickels 0.104: «Porta aperta» col pilota di prova a regola accesa e spenta: impronta 6A78DFAAD2A08B30, 28 776 passi, PARZIALE 3; il nastro rigiocato come 0.102.2") {
    const auto a = vola_s("porta_aperta", true, std::nullopt, 15), b = vola_s("porta_aperta", false, std::nullopt, 15);
    REQUIRE(a->fase() == ScenaMissione::Fase::debriefing);
    REQUIRE(b->fase() == ScenaMissione::Fase::debriefing);
    MESSAGE("«Porta aperta» a regola accesa: impronta ", esa_s(a->impronta()), ", passi ", a->passi(), "; spenta: ", esa_s(b->impronta()), ", passi ", b->passi());
    for (const auto* m : {a.get(), b.get()}) {
        CHECK(m->passi() == 28776u);
        CHECK(m->impronta() == 0x6A78DFAAD2A08B30ull);
        CHECK(m->missione().esito() == EsitoMissione::parziale);
        CHECK(m->missione().voto() == 3);
        CHECK(m->missione().tempo() == doctest::Approx(479.6).epsilon(0.001));
    }
    for (const char* versione : {PRIZRAK_VERSIONE, "0.102.2"}) {
        CAPTURE(versione);
        RegistroComandi n = RegistroComandi::da_byte(a->registro().in_byte());
        n.testa.versione = versione;
        ScenaReplay r(DATI_S, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.sickels_104 == (std::string(versione) == PRIZRAK_VERSIONE));
    }
}

TEST_CASE("sickels 0.104, le misure (solo con PRIZRAK_MISURA_104): guerra convenzionale, gli altri siti accesi, la regola spenta") {
    if (!std::getenv("PRIZRAK_MISURA_104")) return;
    struct Caso {
        const char* nome;
        std::optional<Gradino> gradino;
        bool altri, regola;
    };
    for (const Caso& k : {Caso{"guerra convenzionale", Gradino::guerra_convenzionale, false, true}, Caso{"altri siti accesi (Wildflecken)", std::nullopt, true, true},
                          Caso{"regola spenta", std::nullopt, false, false}}) {
        auto m = std::make_unique<ScenaMissione>(DATI_S, DATI_S + "/missioni/cavalleria_a_terra.toml");
        PilotaProva::regole(m->opzioni_gioco().regole);
        m->opzioni_gioco().regole.sickels_104 = k.regola;
        m->opzioni_gioco().regole.altri_siti = k.altri;
        if (k.gradino) m->imposta_gradino(*k.gradino);
        ComandiBanco c;
        c.conferma = true;
        m->passo(c, DT_S);
        PilotaProva pilota;
        for (int i = 0; i < 60 * 3600 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_S);
        const Missione& mi = m->missione();
        int lanci = 0;
        std::string chi;
        for (const auto& r : m->volo().registro())
            if (r.testo.rfind("LANCIO ", 0) == 0 && lanci++ < 4) chi += "\n    " + std::to_string(static_cast<int>(r.t)) + " s: " + r.testo;
        MESSAGE(std::string(k.nome), ": ", std::string(nome_esito(mi.esito())), ", voto ", mi.voto(), ", fine ", static_cast<int>(mi.fine()), " a ", mi.tempo(), " s; elicotteri ", mi.primari_distrutti(), " su ", mi.primari_totali(), "; civili ",
                mi.civili_colpiti(), "; lanci NATO ", lanci, "; impronta ", esa_s(m->impronta()), chi);
    }
}
