#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "doctest.h"
#include "missione_rapida.hpp"
#include "nato.hpp"
#include "nato_prova.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "qualita.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 92 (regola qualita_092; docs/10_progetto_missioni_traffico_conflitto.md §3.7, §8.1 riga 92): la qualità dell'avversario. Quattro livelli;
// la qualità sposta soltanto dove cade una posizione estratta dentro una forbice già dichiarata (una trasformazione del numero, nessuna
// estrazione in più). Le prove: «di linea» è il motore di prima bit per bit; ai quattro livelli, stesso seme e stesso volo, i ritardi si
// ordinano come atteso e chi vede, quando e da dove, non cambia (la qualità non tocca la fisica); il nastro e il codice della partita veloce.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using Q = Qualita;
constexpr std::array<Q, 4> LIVELLI{Q::in_addestramento, Q::di_linea, Q::esperto, Q::scelto};

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

std::unique_ptr<ScenaMissione> parti(const std::string& missione, Q q, bool regola = true) {
    auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/" + missione + ".toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.qualita_092 = regola;
    m->imposta_avversario(q);
    m->passo(invio(), DT);
    return m;
}
}  // namespace

TEST_CASE("qualità: quattro livelli, la trasformazione di linea è l'identità bit per bit, l'ordine dei ritardi, il file dei dati") {
    for (int i = 0; i < N_QUALITA; ++i) {
        Q q{};
        REQUIRE(qualita_da_chiave(chiave_qualita(static_cast<Q>(i)), q));
        CHECK(q == static_cast<Q>(i));
        REQUIRE(qualita_da_lettera(lettera_qualita(static_cast<Q>(i)), q));
        CHECK(q == static_cast<Q>(i));
    }
    Q q{};
    CHECK_FALSE(qualita_da_chiave("veterano", q));
    CHECK(std::string(nome_qualita(Q::in_addestramento)) == "in addestramento");
    const DatiQualita d = DatiQualita::carica(DATI + "/scenari/qualita.toml");
    // il file: i quattro livelli del progetto (terzo più lento, tutta, metà più rapida, terzo più rapido) e il coefficiente
    CHECK(d.ritardi[0][0] == doctest::Approx(2.0 / 3.0).epsilon(1e-3));
    CHECK(d.ritardi[1][0] == 0.0);
    CHECK(d.ritardi[1][1] == 1.0);
    CHECK(d.ritardi[2][1] == 0.5);
    CHECK(d.ritardi[3][1] == doctest::Approx(1.0 / 3.0).epsilon(1e-3));
    CHECK(d.coefficiente_di(Q::in_addestramento) < d.coefficiente_di(Q::di_linea));
    CHECK(d.coefficiente_di(Q::di_linea) == 1.0);
    CHECK(d.coefficiente_di(Q::esperto) < d.coefficiente_di(Q::scelto));
    // di linea: u così com'è, bit per bit, su valori qualsiasi (anche quelli che un hash dà: 0, il più piccolo, quasi 1)
    std::vector<double> uu{0.0, 0x1.0p-53, 1e-300, 0.1, 0.3, 1.0 / 3.0, 0.5, 2.0 / 3.0, 0.7071, 0.999999, 1.0 - 0x1.0p-53};
    for (int k = 0; k < 2000; ++k) uu.push_back(uniforme_nato(1986, 0x92, static_cast<std::uint64_t>(k)));
    const QualitaParte linea = d.parte(Q::di_linea);
    CHECK(linea.ritardi.di_linea);
    for (const double u : uu) {
        CHECK(std::bit_cast<std::uint64_t>(linea.ritardi.sposta(u)) == std::bit_cast<std::uint64_t>(u));
        CHECK(std::bit_cast<std::uint64_t>(QualitaParte{}.ritardi.sposta(u)) == std::bit_cast<std::uint64_t>(u));
        // l'ordine atteso, per ogni u: scelto ≤ esperto ≤ di linea ≤ in addestramento, e sempre dentro [0, 1]
        const double a = d.parte(Q::in_addestramento).ritardi.sposta(u), e = d.parte(Q::esperto).ritardi.sposta(u), s = d.parte(Q::scelto).ritardi.sposta(u);
        CHECK(s <= e);
        CHECK(e <= u);
        CHECK(u <= a);
        CHECK(s >= 0.0);
        CHECK(a <= 1.0);
        CHECK(a >= d.ritardi[0][0]);
        CHECK(e < 0.5);
        CHECK(s < d.ritardi[3][1]);
    }
    // un file con «di linea» diverso da [0, 1] non si carica: è il motore di prima
    const auto f = std::filesystem::temp_directory_path() / "prizrak_qualita_sbagliata.toml";
    std::ofstream(f) << "[ritardi]\ndi_linea = [0.0, 0.9]\n";
    CHECK_THROWS(DatiQualita::carica(f.string()));
    std::ofstream(f) << "[ritardi]\nesperto = [0.0, 1.5]\n";   // una forbice allargata
    CHECK_THROWS(DatiQualita::carica(f.string()));
    std::filesystem::remove(f);
    // il campo del nastro e il coefficiente scritto
    CHECK(campo_conflitto("guerra_convenzionale", Q::di_linea) == "guerra_convenzionale");
    CHECK(campo_conflitto("guerra_convenzionale", Q::esperto) == "guerra_convenzionale;avversario=esperto");
    CHECK(campo_conflitto("guerra_convenzionale", Q::in_addestramento).size() <= 64u);
    std::string g;
    REQUIRE(leggi_campo_conflitto("guerra_limitata;avversario=scelto", g, q));
    CHECK(g == "guerra_limitata");
    CHECK(q == Q::scelto);
    REQUIRE(leggi_campo_conflitto("guerra_limitata", g, q));   // un nastro della 0.85–0.91: di linea
    CHECK(q == Q::di_linea);
    CHECK_FALSE(leggi_campo_conflitto("guerra_limitata;avversario=veterano", g, q));
    CHECK(testo_coefficiente(1.0) == "1");
    CHECK(testo_coefficiente(0.8) == "0,8");
    CHECK(testo_coefficiente(1.25) == "1,25");
}

TEST_CASE("qualità: lo schema NATO e la reazione dei pezzi. I ritardi si ordinano dentro la forbice; la cinematica dei missili è la stessa") {
    using np::suolo, np::sagome, np::firme, np::irst, np::mondo, np::avanti;
    const DatiQualita d = DatiQualita::carica(DATI + "/scenari/qualita.toml");
    // lo schema in allerta, un attacco a t = 0: gli altri in TIGHT, TIGHT → FREE, l'allarme alle squadre
    std::array<std::array<double, 3>, 4> tempi{};
    const DatiSchema ds;
    for (std::size_t i = 0; i < 4; ++i) {
        SchemaNato s;
        s.imposta(ds, LivelloNato::allerta, 4242);
        s.qualita(d.parte(LIVELLI[i]).ritardi);
        s.attacco(0.0, 0.0, 0.0);
        tempi[i] = {s.t_altri_tight(), s.t_allarme_shorad(), 0.0};
        // di linea: uguale bit per bit allo schema senza qualità
        if (LIVELLI[i] == Q::di_linea) {
            SchemaNato p;
            p.imposta(ds, LivelloNato::allerta, 4242);
            p.attacco(0.0, 0.0, 0.0);
            CHECK(std::bit_cast<std::uint64_t>(p.t_altri_tight()) == std::bit_cast<std::uint64_t>(s.t_altri_tight()));
            CHECK(std::bit_cast<std::uint64_t>(p.t_allarme_shorad()) == std::bit_cast<std::uint64_t>(s.t_allarme_shorad()));
        }
    }
    for (int k = 0; k < 2; ++k) {
        CAPTURE(k);
        const std::array<double, 2> r = k == 0 ? ds.altri_tight_allerta : ds.allarme_shorad_allerta;
        // scelto ≤ esperto ≤ di linea ≤ in addestramento, e tutti dentro la forbice dichiarata
        CHECK(tempi[3][k] <= tempi[2][k]);
        CHECK(tempi[2][k] <= tempi[1][k]);
        CHECK(tempi[1][k] <= tempi[0][k]);
        for (std::size_t i = 0; i < 4; ++i) {
            CHECK(tempi[i][k] >= r[0]);
            CHECK(tempi[i][k] <= r[1]);
        }
        CHECK(tempi[0][k] >= r[0] + (r[1] - r[0]) * 2.0 / 3.0 - 1e-6);   // il terzo più lento
        CHECK(tempi[3][k] <= r[0] + (r[1] - r[0]) / 3.0 + 1e-6);          // il terzo più rapido
    }
    // la catena del Patto in crisi: un pezzo sovietico che tiene una traccia fuori dal piano; l'ordine della divisione cade nella forbice di
    // 1–3 minuti, dove dice la qualità del Patto. Di linea: com'era senza qualità
    {
        std::array<double, 4> divisione{};
        double senza = 0.0;
        const DatiCatena dc;
        for (std::size_t i = 0; i < 5; ++i) {
            CatenaPatto c;
            c.imposta(dc, 777);
            if (i < 4) c.qualita(d.parte(LIVELLI[i]).ritardi);
            Protezione pr;
            pr.livello = LivelloNato::allerta, pr.corridoio = false;
            std::vector<PezzoNato> pz(1);
            pz[0].stato = StatoPezzo::in_posizione, pz[0].fase = FasePezzo::scoperto, pz[0].nazione = "urss", pz[0].iff = "nessuno";
            c.passo(10.0, pr, pz);
            (i < 4 ? divisione[i] : senza) = c.t_ordine_divisione() - 10.0;
        }
        CHECK(std::bit_cast<std::uint64_t>(divisione[1]) == std::bit_cast<std::uint64_t>(senza));
        CHECK(divisione[3] <= divisione[2]);
        CHECK(divisione[2] <= divisione[1]);
        CHECK(divisione[1] <= divisione[0]);
        for (const double x : divisione) {
            CHECK(x >= dc.ordine_divisione[0]);
            CHECK(x <= dc.ordine_divisione[1]);
        }
    }
    // un Roland che vede il Prizrak arrivare dritto: la reazione dei pezzi, e il primo lancio, nell'ordine; il missile, una volta in volo, è lo
    // stesso a ogni livello (posizione e velocità per secondo dal lancio)
    std::array<double, 4> reazione{}, lancio{};
    std::array<std::vector<std::array<double, 6>>, 4> traiettoria;
    for (std::size_t i = 0; i < 4; ++i) {
        ArmiNato a(DATI, suolo(), 1986, LivelloNato::guerra, &sagome(), &firme(), &irst());
        a.togli_reparti();
        a.qualita(d.parte(LIVELLI[i]));
        const int k = a.aggiungi_pezzo("roland", 0.0, 0.0, "Roland di prova");
        MondoNato m = mondo(0.0, 9000.0, 300.0, 0.0, -150.0);
        for (int n = 0; n < 60 * 60 && lancio[i] == 0.0; ++n) {
            a.passo(m);
            if (a.pezzo(k).t_tiene >= 0.0 && reazione[i] == 0.0) reazione[i] = a.pezzo(k).reazione;
            if (!a.missili().empty()) lancio[i] = m.t;
            avanti(m);
        }
        REQUIRE(lancio[i] > 0.0);
        // la cinematica: un missile di prova dallo stesso punto, contro lo stesso Prizrak, sulle stesse condizioni
        ArmiNato b(DATI, suolo(), 1986, LivelloNato::guerra, &sagome(), &firme(), &irst());
        b.togli_reparti();
        b.qualita(d.parte(LIVELLI[i]));
        MondoNato w = mondo(0.0, 0.0, 800.0, 0.0, 200.0);   // come in prove_nato_sensi: uno Stinger da dietro e da sotto
        b.prova_lancio("fim92a", {0.0, -1200.0, 300.0}, {0.0, 30.0 * std::cos(30 * np::G), 30.0 * std::sin(30 * np::G)});
        for (int n = 0; n < 60 * 8 && !b.missili().empty(); ++n) {
            b.passo(w);
            if (n % 60 == 0 && !b.missili().empty()) {
                const auto& q = b.missili().front();
                traiettoria[i].push_back({q.o.x, q.o.y, q.o.z, q.o.vx, q.o.vy, q.o.vz});
            }
            avanti(w);
        }
    }
    const ArmiNato riferimento(DATI, suolo(), 1986, LivelloNato::guerra, nullptr, nullptr, nullptr);
    const DatiSistema* roland = riferimento.dati().sistema("roland");
    REQUIRE(roland);
    CHECK(reazione[3] <= reazione[2]);
    CHECK(reazione[2] <= reazione[1]);
    CHECK(reazione[1] <= reazione[0]);
    for (const double r : reazione) {
        CHECK(r >= roland->reazione_s[0]);
        CHECK(r <= roland->reazione_s[1]);
    }
    CHECK(lancio[3] <= lancio[2]);
    CHECK(lancio[2] <= lancio[1]);
    CHECK(lancio[1] <= lancio[0]);
    CHECK(lancio[3] < lancio[0]);
    REQUIRE(traiettoria[1].size() > 3u);
    for (std::size_t i = 0; i < 4; ++i) {
        REQUIRE(traiettoria[i].size() == traiettoria[1].size());
        for (std::size_t n = 0; n < traiettoria[1].size(); ++n)
            for (std::size_t c = 0; c < 6; ++c) CHECK(std::bit_cast<std::uint64_t>(traiettoria[i][n][c]) == std::bit_cast<std::uint64_t>(traiettoria[1][n][c]));
    }
}

TEST_CASE("qualità nel volo: «Porta aperta» di linea, a regola accesa, è il volo di prima bit per bit") {
    auto accesa = parti("porta_aperta", Q::di_linea, true), spenta = parti("porta_aperta", Q::di_linea, false);
    PilotaProva pa, ps;
    for (int i = 0; i < 3600 && accesa->fase() == ScenaMissione::Fase::volo; ++i) {
        accesa->passo(pa.comandi(accesa->volo()), DT);
        spenta->passo(ps.comandi(spenta->volo()), DT);
    }
    CHECK(accesa->impronta() == spenta->impronta());
    CHECK(accesa->registro().controlli() == spenta->registro().controlli());
    // il nastro di linea porta il gradino e basta, come alla 0.91
    CHECK(accesa->registro().testa.conflitto == "guerra_convenzionale");
}

TEST_CASE("qualità nel volo: stesso seme e stesso volo ai quattro livelli. I ritardi si ordinano; chi vede e quando non cambia") {
    std::array<std::unique_ptr<ScenaMissione>, 4> m;
    std::array<PilotaProva, 4> pilota;
    for (std::size_t i = 0; i < 4; ++i) m[i] = parti("porta_aperta", LIVELLI[i]);
    // fino al primo colpo d'un reparto NATO, in uno qualunque dei quattro voli, i voli sono lo stesso volo: stessa posizione del Prizrak, e per
    // ogni pezzo la stessa fase e lo stesso istante in cui comincia a tenerlo (portate, linea di vista, sensi: la fisica)
    const auto sparato = [&](std::size_t i) {
        const ArmiNato* a = m[i]->volo().nato();
        if (!a) return false;
        for (const PezzoNato& p : a->pezzi())
            if (p.lanciati + p.raffiche > 0) return true;
        return false;
    };
    int passi_uguali = 0, pezzi_che_tengono = 0;
    std::array<double, 4> reazione{-1.0, -1.0, -1.0, -1.0};
    bool diviso = false;
    for (int n = 0; n < 60 * 240 && !diviso; ++n) {
        for (std::size_t i = 0; i < 4; ++i) m[i]->passo(pilota[i].comandi(m[i]->volo()), DT);
        for (std::size_t i = 0; i < 4; ++i) diviso = diviso || sparato(i) || m[i]->fase() != ScenaMissione::Fase::volo;
        if (diviso) break;
        ++passi_uguali;
        const auto& s1 = m[1]->volo().aereo().stato();
        for (std::size_t i = 0; i < 4; ++i) {
            const auto& s = m[i]->volo().aereo().stato();
            REQUIRE(std::bit_cast<std::uint64_t>(s.x) == std::bit_cast<std::uint64_t>(s1.x));
            REQUIRE(std::bit_cast<std::uint64_t>(s.y) == std::bit_cast<std::uint64_t>(s1.y));
            REQUIRE(std::bit_cast<std::uint64_t>(s.z) == std::bit_cast<std::uint64_t>(s1.z));
        }
        const ArmiNato* a1 = m[1]->volo().nato();
        if (!a1) continue;
        for (std::size_t k = 0; k < a1->pezzi().size(); ++k) {
            const PezzoNato& p1 = a1->pezzi()[k];
            for (std::size_t i = 0; i < 4; ++i) {
                const PezzoNato& p = m[i]->volo().nato()->pezzi()[k];
                REQUIRE(p.fase == p1.fase);
                REQUIRE(std::bit_cast<std::uint64_t>(p.t_tiene) == std::bit_cast<std::uint64_t>(p1.t_tiene));
            }
            // il primo pezzo che lo tiene: la sua reazione ai quattro livelli
            if (p1.t_tiene >= 0.0 && reazione[1] < 0.0) {
                ++pezzi_che_tengono;
                for (std::size_t i = 0; i < 4; ++i) reazione[i] = m[i]->volo().nato()->pezzi()[k].reazione;
            }
        }
    }
    MESSAGE("passi uguali ai quattro livelli fino al primo colpo: ", passi_uguali, "; reazioni ", reazione[0], " ", reazione[1], " ", reazione[2], " ", reazione[3]);
    CHECK(passi_uguali > 600);
    REQUIRE(pezzi_che_tengono > 0);
    CHECK(reazione[3] <= reazione[2]);
    CHECK(reazione[2] <= reazione[1]);
    CHECK(reazione[1] <= reazione[0]);
    CHECK(reazione[3] < reazione[0]);
    // l'allarme alle squadre dello schema di questo volo: nell'ordine, dentro la forbice della guerra
    std::array<double, 4> allarme{};
    for (std::size_t i = 0; i < 4; ++i) allarme[i] = m[i]->volo().nato()->schema().t_allarme_shorad();
    CHECK(allarme[3] <= allarme[2]);
    CHECK(allarme[2] <= allarme[1]);
    CHECK(allarme[1] <= allarme[0]);
    const auto& f = m[1]->volo().nato()->schema().dati().allarme_shorad_guerra;
    for (const double x : allarme) {
        CHECK(x >= f[0]);
        CHECK(x <= f[1]);
    }
    // l'ordine di decollo della coppia d'allarme NATO e il confronto col piano del centro militare: le stesse pratiche e le stesse tracce,
    // con i tempi nell'ordine atteso (a parità di apertura, che è la stessa: il volo è lo stesso)
    {
        std::array<std::vector<double>, 4> ordine, decide;
        for (std::size_t i = 0; i < 4; ++i) {
            if (const ReazioneAerea* r = m[i]->volo().reazione()) ordine[i] = r->tempi_ordine(false);
            if (const QuadroRadar* q = m[i]->volo().quadro_militare())
                for (const TracciaQuadro& k : q->tracce()) decide[i].push_back(k.t_decide - k.t_prima);
        }
        MESSAGE("pratiche NATO: ", ordine[1].size(), "; tracce sul quadro militare: ", decide[1].size());
        for (const auto* v : {&ordine, &decide}) {
            for (std::size_t i = 0; i < 4; ++i) REQUIRE((*v)[i].size() == (*v)[1].size());
            for (std::size_t k = 0; k < (*v)[1].size(); ++k) {
                CHECK((*v)[3][k] <= (*v)[2][k]);
                CHECK((*v)[2][k] <= (*v)[1][k]);
                CHECK((*v)[1][k] <= (*v)[0][k]);
            }
        }
        CHECK(!decide[1].empty());
    }
    // il nastro porta la qualità scelta dopo il gradino; di linea niente
    CHECK(m[1]->registro().testa.conflitto == "guerra_convenzionale");
    CHECK(m[2]->registro().testa.conflitto == "guerra_convenzionale;avversario=esperto");
}

TEST_CASE("qualità: il nastro porta la qualità e torna fedele; un nastro di prima vola di linea; il coefficiente viene dalla qualità") {
    auto v = parti("porta_aperta", Q::scelto);
    PilotaProva p;
    for (int i = 0; i < 1500 && v->fase() == ScenaMissione::Fase::volo; ++i) v->passo(p.comandi(v->volo()), DT);
    RegistroComandi n = v->registro();
    n.testa.impronta_finale = v->impronta();
    const RegistroComandi l = RegistroComandi::da_byte(n.in_byte());
    CHECK(l.testa.conflitto == "guerra_convenzionale;avversario=scelto");
    {
        ScenaReplay r(DATI, l);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().volo().qualita_nato() == Q::scelto);
        CHECK(r.dal_vivo().gradino_del_volo() == Gradino::guerra_convenzionale);
    }
    {
        // lo stesso nastro senza la qualità è un nastro di linea: si rivede, e la qualità è di linea
        RegistroComandi senza = l;
        senza.testa.conflitto = "guerra_convenzionale";
        ScenaReplay r(DATI, senza);
        r.completa();
        CHECK(r.dal_vivo().volo().qualita_nato() == Q::di_linea);
    }
    {
        // un nastro della 0.91.1: la regola spenta, di linea anche se l'intestazione dicesse altro
        RegistroComandi vecchio = l;
        vecchio.testa.versione = "0.91.1";
        ScenaReplay r(DATI, vecchio);
        CHECK_FALSE(r.dal_vivo().opzioni_gioco().regole.qualita_092);
    }
    // il coefficiente della sortita dalla qualità, con le regole di serie: 1,5 scelto, 0,8 in addestramento, 1 di linea; 0 a regole non standard
    for (const Q q : LIVELLI) {
        auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/porta_aperta.toml");
        m->imposta_avversario(q);
        m->passo(invio(), DT);
        ComandiBanco fine;
        fine.fine_missione = true;
        for (int k = 0; k < 120 && m->fase() == ScenaMissione::Fase::volo; ++k) m->passo(fine, DT);
        REQUIRE(m->missione().giudizio_del_gradino());
        CAPTURE(chiave_qualita(q));
        CHECK(m->missione().giudizio_del_gradino()->coefficiente == doctest::Approx(DatiQualita::carica(DATI + "/scenari/qualita.toml").coefficiente_di(q)));
        CHECK(m->missione().giudizio_del_gradino()->avversario == q);
    }
}

TEST_CASE("qualità: la partita veloce. Un codice di prima si legge di linea; il codice nuovo porta la qualità e non cambia la missione") {
    ParametriRapida p;
    REQUIRE(ParametriRapida::da_codice("R-23PBA-0007C2", p));   // un codice della 0.85
    CHECK(p.avversario == Q::di_linea);
    CHECK(p.codice() == "R-23PBA-0007C2");   // di linea il codice è quello di prima
    p.gradino = Gradino::guerra_convenzionale;
    const std::string linea = p.codice();
    p.avversario = Q::esperto;
    CHECK(p.codice() == "R-23GBAE-0007C2");
    CHECK(p.codice_base() == linea);
    ParametriRapida r;
    REQUIRE(ParametriRapida::da_codice(p.codice(), r));
    CHECK(r.avversario == Q::esperto);
    CHECK(r.codice() == p.codice());
    CHECK_FALSE(ParametriRapida::da_codice("R-23GBAL-0007C2", r));   // di linea non ha la lettera: un codice ha una forma sola
    CHECK_FALSE(ParametriRapida::da_codice("R-23GBAX-0007C2", r));
    for (const Q q : LIVELLI) {
        ParametriRapida a;
        a.gradino = Gradino::guerra_convenzionale;
        a.avversario = q;
        CHECK(a.codice().size() == (q == Q::di_linea ? 14u : 15u));
        ParametriRapida b;
        REQUIRE(ParametriRapida::da_codice(a.codice(), b));
        CHECK(b.avversario == q);
    }
}
