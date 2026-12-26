#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "disposizioni.hpp"
#include "doctest.h"
#include "orologio_cpu.hpp"
#include "fascicolo_bersaglio.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 107 (regola fascicolo_107; docs/07 §6 «Nodo 107»; docs/05 §5, §12; dossier 40 §4.2, §4.5, §6, R18–R22, R27, R29, R30, R32, R33; decisione
// C8): il fascicolo del bersaglio e l'identificazione dichiarata. Le prove: i dati, gli errori dal seme per livello di tensione e il giudizio;
// il fascicolo deterministico, uguale nel volo e nel replay; un mobile spostato nel fascicolo e non nel mondo; spunte e dichiarazioni registrate
// e rigiocate; l'assistenza «nome automatico» spenta e accesa; le regole d'ingaggio solo registrate; «Porta aperta» con l'impronta di sempre.
namespace {
const std::string DATI_F = PRIZRAK_DATI;
constexpr double DT_F = 1.0 / 60.0;
constexpr int MFD_S_X_F = 320, MFD_Y_F = 372;   // l'MFD sinistro nella vista frontale (come prove_mfd)

std::string esa_f(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}

// un tasto dell'MFD sinistro col clic, come il pilota: 0–4 in alto, 5–9 in basso
ClicSchermo clic_mfd_s(int k) { return {ClicSchermo::Tipo::sinistro, MFD_S_X_F + 20 + (k % 5) * 25 + 9, MFD_Y_F + (k < 5 ? 16 : 152)}; }

std::unique_ptr<ScenaMissione> porta_aperta(bool regola = true, bool nome_automatico = true) {
    auto m = std::make_unique<ScenaMissione>(DATI_F, DATI_F + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.fascicolo_107 = regola;
    m->opzioni_gioco().regole.nome_automatico = nome_automatico;
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_F);
    return m;
}

// la richiesta del fascicolo del volo di adesso, con un'altra sortita (per cercare gli errori del seme)
VoloProva::RichiestaFascicolo richiesta(const FascicoloBersaglio& f, int sortite) {
    VoloProva::RichiestaFascicolo r;
    r.missione = f.missione, r.classe = f.classe.chiave, r.posto = f.posto, r.x = f.x, r.y = f.y, r.arrivo_s = f.arrivo_s, r.rotta = f.rotta, r.sortite = sortite;
    return r;
}

}  // namespace

TEST_CASE("fascicolo 1.3.0: i dati, gli errori dal seme per livello di tensione, il giudizio e le regole d'ingaggio") {
    const DatiFascicoli d = DatiFascicoli::carica(DATI_F + "/fascicoli");
    // la tabella di docs/05 §5.3 (STIMA), le misure, le fonti
    CHECK(d.p[0][1] == doctest::Approx(0.05));   // guerra fredda: esche rare (R32)
    CHECK(d.p[1][0] == doctest::Approx(0.50));
    CHECK(d.p[2][4] == doctest::Approx(0.40));
    CHECK(d.coordinate_m[0] == doctest::Approx(200.0));
    CHECK(d.coordinate_m[1] == doctest::Approx(500.0));
    CHECK(d.sat_eta_g[1] == doctest::Approx(20.0));
    for (const char* k : {"batteria_ihawk", "radar", "centro_mcc", "colonna", "luogo", "aeroporto_elicotteri"}) CHECK(d.classi.count(k) == 1);
    // i fogli scritti a mano sopra la classe; una missione senza foglio prende la classe
    const ClasseFascicolo pa = d.foglio(DATI_F + "/fascicoli", "porta_aperta", "");
    CHECK(pa.a_mano);
    CHECK(pa.chiave == "batteria_ihawk");
    CHECK(pa.nome == "Batteria I-HAWK di Reiterswiesen");
    CHECK(pa.criteri.size() == 3u);
    CHECK(pa.mobile);
    for (const auto& [k, cl] : d.classi)
        for (const CriterioFasc& c : cl.criteri) CHECK(c.corto.size() <= 19u);
    for (const CriterioFasc& c : pa.criteri) CHECK(c.corto.size() <= 19u);
    const ClasseFascicolo ca = d.foglio(DATI_F + "/fascicoli", "cavalleria_a_terra", "");
    CHECK(ca.a_mano);
    for (const CriterioFasc& c : ca.criteri) CHECK(c.corto.size() <= 19u);
    CHECK(ca.chiave == "aeroporto_elicotteri");
    const ClasseFascicolo cn = d.foglio(DATI_F + "/fascicoli", "cintura_nord", "batteria_ihawk");
    CHECK_FALSE(cn.a_mano);
    CHECK(cn.titolo == "Batteria I-HAWK");
    CHECK(d.foglio(DATI_F + "/fascicoli", "nessuna", "nessuna").chiave.empty());

    // gli errori: deterministici dal seme; per tensione, le frequenze della tabella; un'esca solo se il mondo ne ha una; un mobile solo se lo è
    const std::vector<int> segnabili{1, 2};
    const ErroriFasc a = estrai_errori(1234, TensioneFasc::crisi, d, true, true, 5, segnabili), b = estrai_errori(1234, TensioneFasc::crisi, d, true, true, 5, segnabili);
    CHECK(a.c_e == b.c_e);
    CHECK(a.spostato_dx == b.spostato_dx);
    CHECK(a.coordinate_dy == b.coordinate_dy);
    constexpr int N = 6000;
    for (int t = 0; t < 3; ++t) {
        std::array<int, ERRORI_FASC> conta{};
        for (int s = 0; s < N; ++s) {
            const ErroriFasc e = estrai_errori(0x5EED0000ull + static_cast<std::uint64_t>(s) * 7919u, static_cast<TensioneFasc>(t), d, true, true, 5, segnabili);
            for (int k = 0; k < ERRORI_FASC; ++k) conta[static_cast<std::size_t>(k)] += e.c_e[static_cast<std::size_t>(k)];
            if (e.c_e[3]) {
                const double r = std::hypot(e.coordinate_dx, e.coordinate_dy);
                CHECK(r >= 199.9);
                CHECK(r <= 500.1);
            }
            if (e.c_e[0]) {
                const double r = std::hypot(e.spostato_dx, e.spostato_dy);
                CHECK(r >= 499.9);
                CHECK(r <= 2000.1);
            }
            if (e.c_e[2]) CHECK((e.non_segnato == 1 || e.non_segnato == 2));
        }
        for (int k = 0; k < ERRORI_FASC; ++k) CHECK(std::abs(static_cast<double>(conta[static_cast<std::size_t>(k)]) / N - d.p[static_cast<std::size_t>(t)][static_cast<std::size_t>(k)]) < 0.025);
        MESSAGE("tensione ", t, ": spostato ", conta[0], ", esca ", conta[1], ", non segnato ", conta[2], ", coordinate ", conta[3], ", schizzo ", conta[4], " su ", N);
    }
    int esche = 0, mobili = 0, segnati = 0;
    for (int s = 0; s < 2000; ++s) {
        const ErroriFasc e = estrai_errori(static_cast<std::uint64_t>(s), TensioneFasc::guerra, d, false, false, 5, {});
        esche += e.c_e[1], mobili += e.c_e[0], segnati += e.c_e[2];
    }
    CHECK(esche == 0);
    CHECK(mobili == 0);
    CHECK(segnati == 0);

    // il giudizio del debriefing: giusta, sbagliata, esca presa per vera, vero preso per esca
    CHECK(giudica(Dichiarazione::e_lui, CosaEra::il_bersaglio) == Verita::giusta);
    CHECK(giudica(Dichiarazione::e_lui, CosaEra::esca) == Verita::esca_per_vera);
    CHECK(giudica(Dichiarazione::e_lui, CosaEra::altro) == Verita::sbagliata);
    CHECK(giudica(Dichiarazione::esca, CosaEra::esca) == Verita::giusta);
    CHECK(giudica(Dichiarazione::esca, CosaEra::il_bersaglio) == Verita::vero_per_esca);
    CHECK(giudica(Dichiarazione::esca, CosaEra::altro) == Verita::sbagliata);
    CHECK(giudica(Dichiarazione::non_e_lui, CosaEra::il_bersaglio) == Verita::sbagliata);
    CHECK(giudica(Dichiarazione::non_e_lui, CosaEra::esca) == Verita::giusta);
    CHECK(giudica(Dichiarazione::non_e_lui, CosaEra::altro) == Verita::giusta);

    // le regole d'ingaggio del §5.5 per gradino (solo registrate)
    std::string p;
    CHECK_FALSE(identificazione_positiva(Gradino::guerra_fredda, true, true, true, p));
    CHECK_FALSE(identificazione_positiva(Gradino::crisi, true, true, true, p));
    CHECK(identificazione_positiva(Gradino::guerra_limitata, true, true, true, p));
    CHECK_FALSE(identificazione_positiva(Gradino::guerra_limitata, true, false, true, p));
    CHECK_FALSE(identificazione_positiva(Gradino::guerra_limitata, true, true, false, p));
    CHECK(p.find("nessun fotogramma") != std::string::npos);
    CHECK(identificazione_positiva(Gradino::guerra_convenzionale, true, false, false, p));
    CHECK_FALSE(identificazione_positiva(Gradino::guerra_convenzionale, false, true, true, p));

    // il fotogramma più vicino a una dichiarazione
    std::vector<FotogrammaFkp> f(3);
    f[0].t = 10.0, f[1].t = 12.0, f[2].t = 20.0;
    CHECK(fotogramma_vicino(f, 12.9) == 1);
    CHECK(fotogramma_vicino(f, 17.0) == 2);
    CHECK(fotogramma_vicino({}, 5.0) == -1);
}

TEST_CASE("fascicolo 1.3.0: il fascicolo di «Porta aperta» dal seme, uguale nel briefing, al decollo e nel replay; un mobile spostato nel fascicolo e non nel mondo") {
    auto m = porta_aperta();
    const FascicoloBersaglio f = m->volo().fascicolo_bersaglio();   // una copia: sotto lo si rifà con altre sortite
    // quanto costa farlo: lo schema, la foto, la carta, le sagome (la partenza lo fa due volte, nel briefing e al decollo)
    const auto t0 = prizrak::OrologioCpu::now();
    m->volo().prepara_fascicolo(richiesta(f, 0));
    const double ms = std::chrono::duration<double, std::milli>(prizrak::OrologioCpu::now() - t0).count();
    CHECK(m->volo().fascicolo_bersaglio().impronta() == f.impronta());
    REQUIRE(f.c_e);
    CHECK(f.nome() == "Batteria I-HAWK di Reiterswiesen");
    CHECK(f.classe.a_mano);
    CHECK(f.tensione == TensioneFasc::guerra);   // «Porta aperta» è guerra convenzionale
    REQUIRE_FALSE(f.elementi.empty());
    CHECK(f.elementi.front().nome == "AN/MPQ-57 HPI");
    CHECK(f.elementi.front().quanti == 2);
    int lanciatori = 0;
    for (const ElementoFasc& e : f.elementi) lanciatori += e.nome.find("M192") != std::string::npos ? e.quanti : 0;
    CHECK(lanciatori == 6);
    CHECK(f.satellite.w == 384);   // 256 fino alla 1.5.0: la correzione 1.5.1 infittisce la foto (prove_correzione_151.cpp)
    CHECK(f.satellite.p.size() == 384u * 384u);
    CHECK(f.carta.w == 160);
    CHECK_FALSE(f.sagoma_alto.vuota());
    CHECK_FALSE(f.sagoma_lato.vuota());
    CHECK(f.fonti.size() == 4u);   // satellite, carta, agente, e l'ascolto delle 6 ore dell'ordine
    CHECK(f.sole_el > 20.0);       // alle 11:23 del 17 ottobre
    std::size_t memoria = f.satellite.p.size() + f.carta.p.size() + f.sagoma_alto.p.size() + f.sagoma_lato.p.size() + f.esca_alto.p.size();
    MESSAGE("il fascicolo di «Porta aperta»: ", f.elementi.size(), " voci nello schema, immagini ", memoria, " byte; tensione ", static_cast<int>(f.tensione), "; errori: spostato ", f.errori.c_e[0], ", esca ", f.errori.c_e[1], ", non segnato ",
            f.errori.c_e[2], ", coordinate ", f.errori.c_e[3], ", schizzo ", f.errori.c_e[4], "; fatto in ", ms, " ms");
    CHECK(memoria < 200000u);
    const std::uint64_t impronta = f.impronta();
    // lo stesso seme, lo stesso fascicolo: un'altra scena, e il decollo dopo il briefing
    auto m2 = porta_aperta();
    CHECK(m2->volo().fascicolo_bersaglio().impronta() == impronta);
    // il mondo del volo non cambia: posizioni della difesa uguali con e senza fascicolo
    auto m3 = porta_aperta(false);
    CHECK_FALSE(m3->volo().fascicolo_bersaglio().c_e);
    REQUIRE(m->volo().difesa());
    REQUIRE(m3->volo().difesa());
    CHECK(m->volo().difesa()->istanze().size() == m3->volo().difesa()->istanze().size());
    bool uguali = true;
    for (std::size_t i = 0; i < m->volo().difesa()->istanze().size(); ++i) {
        const Istanza &a = m->volo().difesa()->istanze()[i], &b = m3->volo().difesa()->istanze()[i];
        uguali = uguali && a.x == b.x && a.y == b.y && a.z == b.z;
    }
    CHECK(uguali);

    // un mobile spostato: si cerca nel seme una sortita in cui il fascicolo mette la batteria altrove. La foto è centrata dov'era, le
    // coordinate anche; il mondo resta dov'è, e il volo non cambia
    int trovata = -1;
    for (int s = 1; s < 60 && trovata < 0; ++s) {
        m->volo().prepara_fascicolo(richiesta(f, s));
        const FascicoloBersaglio& g = m->volo().fascicolo_bersaglio();
        if (g.errori.c_e[static_cast<std::size_t>(ErroreFasc::mobile_spostato)] && !g.errori.c_e[static_cast<std::size_t>(ErroreFasc::esca)]) trovata = s;
    }
    REQUIRE(trovata > 0);
    const FascicoloBersaglio& g = m->volo().fascicolo_bersaglio();
    const double via = std::hypot(g.rx - g.x, g.ry - g.y);
    MESSAGE("sortita ", trovata, ": la batteria del fascicolo è ", via, " m più a ", std::atan2(g.rx - g.x, g.ry - g.y) * 180.0 / 3.14159265, "° (verso dal nord); le coordinate scritte a ", std::hypot(g.fx - g.x, g.fy - g.y), " m dal vero");
    CHECK(via >= 499.0);
    CHECK(via <= 2001.0);
    CHECK(g.x == f.x);
    CHECK(g.y == f.y);
    bool mondo_uguale = true;
    for (std::size_t i = 0; i < m->volo().difesa()->istanze().size(); ++i) {
        const Istanza &a = m->volo().difesa()->istanze()[i], &b = m3->volo().difesa()->istanze()[i];
        mondo_uguale = mondo_uguale && a.x == b.x && a.y == b.y;
    }
    CHECK(mondo_uguale);
    CHECK(g.satellite.p != f.satellite.p);
    // il volo con quel fascicolo e senza: la stessa impronta dopo 30 s
    for (int i = 0; i < 30 * 60; ++i) m->passo({}, DT_F), m3->passo({}, DT_F);
    CHECK(m->impronta() == m3->impronta());
}

TEST_CASE("fascicolo 1.3.0: «Porta aperta» col pilota di prova, impronta 6A78DFAAD2A08B30 a regola accesa e spenta; il nastro di prima spegne la regola") {
    for (const bool regola : {true, false}) {
        auto m = porta_aperta(regola);
        PilotaProva pilota;
        for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_F);
        REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
        CHECK(m->passi() == 28776u);
        CHECK(m->impronta() == 0x6A78DFAAD2A08B30ull);
        CHECK(m->missione().esito() == EsitoMissione::parziale);
        CHECK(m->missione().voto() == 3);
        MESSAGE("«Porta aperta», regola fascicolo_107 ", regola ? "accesa" : "spenta", ": impronta ", esa_f(m->impronta()), ", ", m->volo().colpi_roe().size(), " colpi registrati");
        if (!regola) {
            CHECK(m->volo().colpi_roe().empty());
            continue;
        }
        // le regole d'ingaggio, registrate e basta: due KAB senza dichiarazione, in guerra convenzionale, senza identificazione positiva
        REQUIRE_FALSE(m->volo().colpi_roe().empty());
        for (const ColpoRoe& c : m->volo().colpi_roe()) {
            CHECK_FALSE(c.identificazione);
            CHECK(c.gradino == Gradino::guerra_convenzionale);
            CHECK(c.arma.find("KAB") != std::string::npos);
        }
        // il nastro: la 1.3.0; rigiocato, lo stesso fascicolo; rigiocato come 1.2.0, la regola si spegne e il volo non diverge
        const RegistroComandi n = RegistroComandi::da_byte(m->registro().in_byte());
        CHECK(n.testa.versione == PRIZRAK_VERSIONE);
        ScenaReplay r(DATI_F, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().volo().fascicolo_bersaglio().impronta() == m->volo().fascicolo_bersaglio().impronta());
        RegistroComandi vecchio = n;
        vecchio.testa.versione = "1.2.0";
        ScenaReplay q(DATI_F, vecchio);
        q.completa();
        CHECK_FALSE(q.divergenza());
        CHECK_FALSE(q.dal_vivo().opzioni_gioco().regole.fascicolo_107);
        CHECK(q.dal_vivo().opzioni_gioco().regole.rakurs_106);
        CHECK_FALSE(q.dal_vivo().volo().fascicolo_bersaglio().c_e);
    }
}

namespace {

// «Porta aperta» col pilota di prova e, sopra, il pilota che lavora sulla pagina FASC: CART (di nuovo, la carta c'è già), quattro volte PAG fino
// ai CRITERI, spunta i tre criteri; a 160 s, con la torretta fuori sull'HPI (la punta il pilota di prova a 148 s) e prima dello sgancio (176 s),
// «è lui»; dopo lo sgancio, guardando ancora la batteria, «non è lui», che è sbagliata. Coi `agganci` il pilota preme anche F4 due volte:
// a 164 s il campo stretto, a 165 e 166 s la torretta passa dall'area al punto sul pezzo, e il punto ha un nome (o la classe)
struct VoloFasc {
    std::unique_ptr<ScenaMissione> m;
    std::vector<std::string> nomi_visti;   // ciò che la torretta diceva del punto agganciato
};

VoloFasc vola_con_fascicolo(bool nome_automatico, bool agganci = false, int fino_s = 900) {
    VoloFasc o;
    o.m = porta_aperta(true, nome_automatico);
    ScenaMissione& m = *o.m;
    PilotaProva pilota;
    std::vector<std::pair<int, int>> tasti{{60 * 60 + 10, 0}};   // la carta è già sull'MFD sinistro: CART di nuovo, il fascicolo
    for (int k = 0; k < 4; ++k) tasti.push_back({60 * 60 + 20 + 10 * k, 5});
    const int base = 60 * 60 + 70;
    tasti.push_back({base, 8});        // criterio 1
    tasti.push_back({base + 10, 7});
    tasti.push_back({base + 20, 8});   // criterio 2
    tasti.push_back({base + 30, 7});
    tasti.push_back({base + 40, 8});   // criterio 3
    tasti.push_back({base + 50, 7});   // la riga «è lui»
    int dopo = 0, armi = 0;
    for (int i = 0; i < 60 * fino_s && m.fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco c = pilota.comandi(m.volo(), m.missione());
        for (const auto& [passo, k] : tasti)
            if (passo == i) c.clic = clic_mfd_s(k);
        const VoloProva& v = m.volo();
        if (agganci && i == 164 * 60) c.campo_ciclo = true;   // il campo stretto, ×16
        if (agganci && (i == 165 * 60 || i == 166 * 60)) c.aggancio = true;
        if (v.identificazione().stato == VoloProva::Identificazione::Stato::identificato && (o.nomi_visti.empty() || o.nomi_visti.back() != v.testo_identificazione()))
            o.nomi_visti.push_back(v.testo_identificazione());
        if (i == 160 * 60 && v.torretta_fuori() && v.armi_lasciate() == 0) c.clic = clic_mfd_s(8);   // «è lui»
        // dopo lo sgancio: giù di due righe fino a «non è lui», e dichiara
        if (dopo == 0 && v.armi_lasciate() > armi) dopo = 1, armi = v.armi_lasciate();
        if (dopo >= 1 && dopo <= 3) {
            c.clic = clic_mfd_s(dopo < 3 ? 7 : 8);
            ++dopo;
        }
        m.passo(c, DT_F);
    }
    return o;
}

}  // namespace

TEST_CASE("fascicolo 1.3.0: criteri spuntati e due dichiarazioni, una giusta e una sbagliata, con l'assistenza spenta, registrate e rigiocate; impronta invariata") {
    VoloFasc o = vola_con_fascicolo(false);
    ScenaMissione& m = *o.m;
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    const VoloProva& v = m.volo();
    // il volo resta quello di sempre: i tasti della pagina FASC e l'assistenza spenta non toccano la simulazione
    CHECK(m.passi() == 28776u);
    CHECK(m.impronta() == 0x6A78DFAAD2A08B30ull);
    CHECK(m.missione().esito() == EsitoMissione::parziale);
    CHECK(m.missione().voto() == 3);
    CHECK(v.pagina_mfd(0) == VoloProva::FASC);
    CHECK(v.fasc_sottopagina() == VoloProva::FASC_CRITERI);
    CHECK(v.fasc_spunte() == 7u);
    REQUIRE(v.dichiarazioni().size() == 2u);
    const DichiarazioneFasc &a = v.dichiarazioni()[0], &b = v.dichiarazioni()[1];
    MESSAGE("dichiarazione 1 a ", a.t, " s: ", std::string(nome_dichiarazione(a.d)), ", ", std::string(nome_cosa_era(a.cosa)), ", ", std::string(nome_verita(a.verita)), ", ", a.distanza_m, " m, letto «", a.letto, "» (",
            std::string(nome_lettura(a.lettura)), "); dichiarazione 2 a ", b.t, " s: ", std::string(nome_dichiarazione(b.d)), ", ", std::string(nome_cosa_era(b.cosa)), ", ", std::string(nome_verita(b.verita)), "; ", v.colpi_roe().size(), " colpi registrati");
    CHECK(a.d == Dichiarazione::e_lui);
    CHECK(a.criteri_n == 3);
    CHECK(a.criteri_tutti == 3);
    CHECK(a.mira);
    CHECK(a.cosa == CosaEra::il_bersaglio);
    CHECK(a.verita == Verita::giusta);
    CHECK(b.d == Dichiarazione::non_e_lui);
    CHECK(b.cosa == CosaEra::il_bersaglio);
    CHECK(b.verita == Verita::sbagliata);
    // le regole d'ingaggio: la KAB dopo «è lui», in guerra convenzionale, con identificazione positiva. Solo registrato: esito e voto come sempre
    REQUIRE_FALSE(v.colpi_roe().empty());
    CHECK(v.colpi_roe().front().identificazione);
    CHECK_FALSE(v.colpi_roe().front().assistenza);
    // il nastro: le regole con l'assistenza spenta; rigiocato, le stesse spunte e le stesse dichiarazioni con la stessa verità
    const RegistroComandi n = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(n.testa.regole.find("r_nome_automatico=0") != std::string::npos);
    if (const char* q = std::getenv("PRIZRAK_NASTRO_107")) m.registro().salva(q);
    ScenaReplay r(DATI_F, n);
    r.completa();
    CHECK_FALSE(r.divergenza());
    r.salta(r.durata());
    r.completa();
    const VoloProva& w = r.dal_vivo().volo();
    CHECK_FALSE(w.regole().nome_automatico);
    CHECK(w.fasc_spunte() == 7u);
    REQUIRE(w.dichiarazioni().size() == v.dichiarazioni().size());
    for (std::size_t i = 0; i < v.dichiarazioni().size(); ++i) {
        const DichiarazioneFasc &p = v.dichiarazioni()[i], &q = w.dichiarazioni()[i];
        CHECK(p.passo == q.passo);
        CHECK(p.d == q.d);
        CHECK(p.verita == q.verita);
        CHECK(p.criteri == q.criteri);
        CHECK(p.x == q.x);
        CHECK(p.lettura == q.lettura);
    }
    CHECK(w.colpi_roe().size() == v.colpi_roe().size());
    // il debriefing: il rullo ID si disegna, e un clic su una dichiarazione porta al suo fotogramma
    m.pagina_debriefing(ScenaMissione::PAGINA_FOTO);
    m.rullo_debriefing(ScenaMissione::RULLO_ID);
    Tela t;
    m.disegna(t, 1.0, {});
    ComandiBanco c;
    c.clic = {ClicSchermo::Tipo::sinistro, foglio_debriefing::DICHIARAZIONI.x + 60, foglio_debriefing::DICHIARAZIONI.y + 4};
    m.passo(c, DT_F);
    CHECK(m.rullo_debriefing() == 0);
    CHECK(m.foto_debriefing() == fotogramma_vicino(v.fotogrammi_fkp(), a.t));
}

TEST_CASE("fascicolo 1.3.0: l'assistenza «nome automatico»: accesa il nome come prima, spenta la classe; il volo non cambia") {
    // la torretta agganciata sul pezzo (F4 due volte a 150 s): accesa dice il nome dalla lista, spenta solo la classe del pezzo
    VoloFasc on = vola_con_fascicolo(true, true, 175), off = vola_con_fascicolo(false, true, 175);
    REQUIRE_FALSE(on.nomi_visti.empty());
    REQUIRE_FALSE(off.nomi_visti.empty());
    MESSAGE("accesa: «", on.nomi_visti.front(), "»; spenta: «", off.nomi_visti.front(), "»");
    CHECK(on.nomi_visti.front().find("HPI") != std::string::npos);
    for (const std::string& q : off.nomi_visti) CHECK(q.find("HPI") == std::string::npos);
    CHECK(off.nomi_visti.front() == "STAZIONE RADAR");
    CHECK(on.m->impronta() == off.m->impronta());
    CHECK(on.m->passi() == off.m->passi());
    // il registro dice la classe, non il nome
    const auto nel = [](const VoloProva& v, const std::string& s) { return std::any_of(v.registro().begin(), v.registro().end(), [&](const auto& r) { return r.testo.find(s) != std::string::npos; }); };
    CHECK(nel(on.m->volo(), "ID HPI"));
    CHECK_FALSE(nel(off.m->volo(), "ID HPI"));
    CHECK(nel(off.m->volo(), "RICONOSCIUTO: STAZIONE RADAR"));
    // a regola spenta (un nastro di prima) l'assistenza è sempre accesa
    auto m = porta_aperta(false, false);
    CHECK(m->volo().nome_automatico());
}

TEST_CASE("fascicolo 1.3.0, le istantanee per la consegna (solo con PRIZRAK_FOTO_107=cartella): briefing, pagina FASC, CRITERI, debriefing") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_107");
    if (!cartella) return;
    const std::string dove = cartella;
    {
        auto m = std::make_unique<ScenaMissione>(DATI_F, DATI_F + "/missioni/porta_aperta.toml");
        Tela t;
        for (int p = 0; p < ScenaMissione::PAGINE_FASCICOLO_B; ++p) {
            m->apri_fascicolo(p);
            m->disegna(t, 1.0, {});
            t.salva_bmp(dove + "/briefing_fascicolo_" + std::to_string(p + 1) + ".bmp", m->palette());
        }
    }
    {
        auto m = std::make_unique<ScenaMissione>(DATI_F, DATI_F + "/missioni/cavalleria_a_terra.toml");
        Tela t;
        m->apri_fascicolo(1);
        m->disegna(t, 1.0, {});
        t.salva_bmp(dove + "/briefing_fascicolo_cavalleria_foto.bmp", m->palette());
    }
    VoloFasc o = vola_con_fascicolo(false);
    ScenaMissione& m = *o.m;
    m.pagina_debriefing(ScenaMissione::PAGINA_FOTO);
    m.rullo_debriefing(ScenaMissione::RULLO_ID);
    Tela t;
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/debriefing_identificazione.bmp", m.palette());
    // in volo: la pagina FASC a pieno schermo sulla FOTO (ruotata e scalata), sulla CARTA, sui CRITERI; dal nastro, rigiocato fino a 150 s
    auto m2 = porta_aperta(true, false);
    PilotaProva pilota;
    const std::vector<std::pair<int, int>> tasti{{610, 0}, {620, 5}, {630, 7}, {640, 8}};
    for (int i = 0; i < 150 * 60 && m2->fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco c = pilota.comandi(m2->volo(), m2->missione());
        for (const auto& [passo, k] : tasti)
            if (passo == i) c.clic = clic_mfd_s(k);
        m2->passo(c, DT_F);
    }
    m2->volo().disegna(t, 1.0, {});
    t.salva_bmp(dove + "/cabina_pagina_fasc.bmp", m2->volo().palette());
    ComandiBanco z;
    z.clic = {ClicSchermo::Tipo::ingrandisci, MFD_S_X_F + 80, MFD_Y_F + 80};
    m2->passo(z, DT_F);
    m2->passo(z, DT_F);
    m2->volo().disegna(t, 1.0, {});
    t.salva_bmp(dove + "/pagina_fasc_foto.bmp", m2->volo().palette());
    for (const int k : {8, 8, 5, 5, 5, 5}) {   // la scala di nuovo a ×1, poi fino alla CARTA
        ComandiBanco c;
        c.mfd_tasto = k;
        m2->passo(c, DT_F);
    }
    m2->volo().disegna(t, 1.0, {});
    t.salva_bmp(dove + "/pagina_fasc_carta.bmp", m2->volo().palette());
    for (const int k : {5, 5, 5, 5, 8, 7, 8}) {
        ComandiBanco c;
        c.mfd_tasto = k;
        m2->passo(c, DT_F);
    }
    m2->volo().disegna(t, 1.0, {});
    t.salva_bmp(dove + "/pagina_fasc_criteri.bmp", m2->volo().palette());
    for (const int k : {5, 5, 5}) {   // lo SCHEMA
        ComandiBanco c;
        c.mfd_tasto = k;
        m2->passo(c, DT_F);
    }
    m2->volo().disegna(t, 1.0, {});
    t.salva_bmp(dove + "/pagina_fasc_schema.bmp", m2->volo().palette());
    {
        ComandiBanco c;
        c.mfd_tasto = 5;   // le SAGOME
        m2->passo(c, DT_F);
    }
    m2->volo().disegna(t, 1.0, {});
    t.salva_bmp(dove + "/pagina_fasc_sagome.bmp", m2->volo().palette());
}



