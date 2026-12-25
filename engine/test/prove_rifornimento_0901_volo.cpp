// Correzione 0.90.1 nel volo (regola rifornimento_0901; docs/11 §9 riga 90 e «il pilota di prova che si aggancia»): il cestello accanto alla
// cisterna vera del calendario, il pilota di prova che si aggancia (app/pilota_rifornimento.hpp) in aria calma e con la turbolenza del giorno,
// il travaso vero dopo un aggancio del pilota, es16 volato dalla Sosna alla Sosna, la tabella di scoperta del nodo 87 volata con la sonda
// fuori, «Porta aperta» identica a regola accesa e spenta, la regola d'aiuto sul nastro e la 0.90.1 spenta per i nastri di prima.
// PRIZRAK_FOTO_0901=cartella: le istantanee della consegna.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "disposizioni.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "pilota_rifornimento.hpp"
#include "pilota_tratti.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "sommario_nel_foglio.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
const char* foto() { return std::getenv("PRIZRAK_FOTO_0901"); }
// la vista scelta senza un passo: la simulazione e il nastro non cambiano; poi di nuovo quella di prima
void scatta(VoloProva& v, const std::string& vista, const std::string& nome) {
    if (!foto()) return;
    std::filesystem::create_directories(foto());
    const std::string prima = v.vista();
    v.scegli_vista(vista);
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(foto()) + "/" + nome + ".bmp", v.palette());
    v.scegli_vista(prima);
}
const Terreno& terreno() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}

// Il Prizrak messo dietro la cisterna del calendario (incontro alle 11:00, tratto est), 150 m dietro e 50 m sotto, alla sua velocità; la
// cisterna è quella vera, con la sua guida. Sonda dentro
std::unique_ptr<VoloProva> dietro_la_cisterna(RegoleVolo r, double kg, double w20 = 0.0, double carburante = 5000.0, double dopo_s = 15.0) {
    const double ora = 11.0 * 3600.0, t = ora + dopo_s;
    CalendarioAereo cal = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    EventiCalendario e;
    e.rifornimento = true, e.rif_ora_s = ora;
    cal.eventi(e);
    cal.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    const VoloCalendario& w = cal.voli()[static_cast<std::size_t>(cal.indice_cisterna())];
    const PosaVolo p = w.posa(t);
    const double pr = p.prua * std::numbers::pi / 180.0;
    const double x = p.x - std::sin(pr) * 150.0, y = p.y - std::cos(pr) * 150.0;
    double lat = 0.0, lon = 0.0;
    terreno().gradi(x, y, lat, lon);
    auto v = std::make_unique<VoloProva>(DATI);
    r.caccia = false;
    v->imposta_regole(r);
    v->imposta_ora(t);
    v->imposta_rifornimento(true, ora, 0.0, 0.0, kg);
    v->imposta_sole(290, t / 3600.0, lat, lon);
    v->imposta_partenza_quota(lat, lon, p.z - 50.0, p.prua, p.velocita * 3.6, carburante);
    v->turbolenza(w20);
    return v;
}
}  // namespace

TEST_CASE("0.90.1 nel volo: la cisterna svolge il tubo quando il Prizrak è vicino; il pilota di prova aggancia in aria calma; СЦЕПКА; il distacco") {
    RegoleVolo r;
    auto v = dietro_la_cisterna(r, 0.0, 0.0, std::getenv("PRIZRAK_CARB_0901") ? std::atof(std::getenv("PRIZRAK_CARB_0901")) : 5000.0);
    PilotaRifornimento p;
    bool spia = false, svolto = false;
    double t_aggancio = -1.0;
    for (int i = 0; i < 60 * 200; ++i) {
        const auto modo = t_aggancio < 0.0 ? PilotaRifornimento::Modo::contatto : PilotaRifornimento::Modo::distacco;
        const auto t0 = v->testa_sonda(), b0 = v->cestello().bocca(), a0 = v->cestello().asse();
        const double l0 = (t0[0] - b0[0]) * a0[0] + (t0[1] - b0[1]) * a0[1] + (t0[2] - b0[2]) * a0[2];
        v->passo(p.vola(*v, modo), DT);
        REQUIRE_FALSE(v->schiantato());
        if (std::getenv("PRIZRAK_DIAG_0901") && v->cestello_attivo() && v->cestello().stato() == Cestello::Stato::pronto && l0 < 0.0 && l0 > -12.0 && i % 30 == 0) {
            const auto t = v->testa_sonda(), b = v->cestello().bocca(), a = v->cestello().asse();
            const double l = (t[0] - b[0]) * a[0] + (t[1] - b[1]) * a[1] + (t[2] - b[2]) * a[2];
            const double re = t[0] - b[0] - a[0] * l, rn = t[1] - b[1] - a[1] * l, ru = t[2] - b[2] - a[2] * l;
            MESSAGE("t " << v->tempo() << " lungo " << l << " radiale est " << re << " nord " << rn << " su " << ru << " scarto bocca " << v->cestello().scarto()[0] << "," << v->cestello().scarto()[1]);
        }
        svolto = svolto || v->cestello().stato() == Cestello::Stato::pronto;
        if (v->spia_sczepka()) {
            spia = true;
            if (t_aggancio < 0.0) t_aggancio = v->tempo();
        }
        if (t_aggancio > 0.0 && v->cestello().distacchi() > 0 && v->tempo() > t_aggancio + 20.0) break;
    }
    const Cestello& c = v->cestello();
    MESSAGE("tubo pronto " << svolto << "; tentativi " << c.tentativi() << ", agganci " << c.agganci() << ", distacchi " << c.distacchi() << "; aggancio a " << t_aggancio << " s; scarto massimo nell'ultimo metro "
                           << p.scarto_max_finale << " m");
    for (const auto& q : c.storia()) MESSAGE("  tentativo a " << q.t << " s: " << std::string(nome_esito(q.esito)) << ", chiusura " << q.chiusura << " m/s, traverso " << q.traverso << " m/s, scarto " << q.scarto << " m");
    CHECK(svolto);
    CHECK(spia);
    CHECK(c.agganci() >= 1);
    CHECK(c.tentativi() <= 3);
    CHECK(c.distacchi() >= 1);
    CHECK(v->impronta_rifornimento() != 0u);
}

namespace {
ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
// es16 volato dal pilota di prova dalla Sosna: fino al debriefing, o fino al terzo distacco se `fino_al_terzo`, o fino a `massimo_s`
struct Volo16 {
    std::unique_ptr<ScenaMissione> m;
    bool spia = false, schianto = false, verde = false, gialla = false;
    double secondi = 0.0;
    std::uint64_t impronta = 0;
};
Volo16 vola16(double turbolenza, bool fino_al_terzo, double massimo_s = 3600.0, const std::function<void(ScenaMissione&, Volo16&)>& ogni_passo = {}) {
    Volo16 r;
    r.m = std::make_unique<ScenaMissione>(DATI, DATI + "/addestramento/es16_sczepka.toml");
    ScenaMissione& m = *r.m;
    m.opzioni_gioco().regole.turbolenza = turbolenza;
    m.decolla();
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    PilotaRifornimento p;
    int fase_prima = -1;
    for (int i = 0; i < static_cast<int>(massimo_s * 60.0) && m.fase() == ScenaMissione::Fase::volo; ++i) {
        m.passo(p.comandi(m.volo(), m.missione()), DT);
        if (m.fase() != ScenaMissione::Fase::volo) break;
        const VoloProva& v = m.volo();
        r.spia = r.spia || v.spia_sczepka();
        r.schianto = r.schianto || v.schiantato();
        r.verde = r.verde || (v.cestello_attivo() && v.cestello().luce_ferma() == Cestello::Luce::verde);
        r.gialla = r.gialla || (v.cestello_attivo() && v.cestello().luce_ferma() == Cestello::Luce::gialla);
        r.secondi = v.tempo();
        if (ogni_passo) ogni_passo(m, r);
        if (std::getenv("PRIZRAK_DIAG_0901") && (m.missione().esercizio().fase() != fase_prima || i % (60 * (v.tempo() > std::atof(std::getenv("PRIZRAK_DIAG_0901")) && v.tempo() < std::atof(std::getenv("PRIZRAK_DIAG_0901")) + 150.0 ? 2 : 60)) == 0)) {
            fase_prima = m.missione().esercizio().fase();
            double dietro = 0.0, lato = 0.0, sotto = 0.0;
            const bool c = v.rispetto_cisterna(dietro, lato, sotto);
            MESSAGE("t " << v.tempo() << " fase " << fase_prima << " cisterna " << c << " dietro " << dietro << " lato " << lato << " sotto " << sotto << " quota " << v.aereo().stato().z << " stato cestello "
                         << (v.cestello_attivo() ? static_cast<int>(v.cestello().stato()) : -1) << " tentativi " << (v.cestello_attivo() ? v.cestello().tentativi() : 0) << " testa-bocca " << (v.cestello_attivo() ? std::hypot(v.testa_sonda()[0] - v.cestello().bocca()[0], v.testa_sonda()[1] - v.cestello().bocca()[1], v.testa_sonda()[2] - v.cestello().bocca()[2]) : 0.0) << " tubo " << (v.cestello_attivo() ? v.cestello().tubo() : 0.0) << " dritto " << [&] { Cestello::PosaCisterna cp; return v.posa_cisterna(cp) ? cp.dritto_s : -1.0; }() << " rollio " << [&] { Cestello::PosaCisterna cp; return v.posa_cisterna(cp) ? std::asin(-cp.destra[2]) * 57.3 : -1.0; }() << " ias " << v.aereo().velocita_indicata() * 3.6 << " giri " << v.aereo().giri() << " alfa " << v.aereo().alfa() << " nz " << v.aereo().nz());
        }
        if (fino_al_terzo && v.cestello_attivo() && v.cestello().distacchi() >= 3 && !v.cestello().agganciato()) break;
    }
    r.impronta = m.volo().impronta();
    return r;
}
// i tentativi per ogni aggancio: quanti ne sono serviti
std::vector<int> tentativi_per_aggancio(const Cestello& c) {
    std::vector<int> r;
    int n = 0;
    for (const auto& q : c.storia()) {
        ++n;
        if (q.esito == Cestello::Esito::aggancio) r.push_back(n), n = 0;
    }
    return r;
}
std::string storia(const Cestello& c) {
    std::string s;
    char b[96];
    for (const auto& q : c.storia()) {
        std::snprintf(b, sizeof b, "%.1f s %s %.2f m/s %.2f m; ", q.t, nome_esito(q.esito), q.chiusura, q.scarto);
        s += b;
    }
    return s;
}
}  // namespace

TEST_CASE("0.90.1: es16 «Сцепка» a secco volato dal pilota di prova in aria calma: tre agganci entro tre tentativi l'uno, СЦЕПКА accesa, nessuno schianto, il nastro torna") {
    bool foto_vicino = false, foto_aggancio = false, foto_fuori = false;
    const auto ogni = [&](ScenaMissione& m, Volo16&) {
        VoloProva& v = m.volo();
        if (!foto() || !v.cestello_attivo()) return;
        const Cestello& c = v.cestello();
        // il cestello visto dalla cabina, a 8 m davanti alla testa: le luci del contenitore e il cestello
        if (!foto_vicino && c.stato() == Cestello::Stato::pronto && c.tentativi() == 0) {
            const auto t = v.testa_sonda(), b = c.bocca();
            if (std::hypot(t[0] - b[0], t[1] - b[1], t[2] - b[2]) < 9.0) {
                foto_vicino = true;
                scatta(v, "frontale", "cabina_cestello_verde_lampeggiante");
                scatta(v, "esterna", "esterna_tubo_e_cestello");
                scatta(v, "frontale", "cabina_cestello_verde_lampeggiante_2");
            }
        }
        if (!foto_aggancio && c.agganciato() && c.luce_ferma() == Cestello::Luce::gialla) {
            foto_aggancio = true;
            scatta(v, "frontale", "cabina_aggancio_luce_gialla");
            scatta(v, "basso", "pannello_sczepka_accesa");
        }
        if (!foto_fuori && c.agganciato() && c.luce_ferma() == Cestello::Luce::verde && c.agganci() == 2) {
            foto_fuori = true;
            scatta(v, "frontale", "cabina_aggancio_luce_verde");
            scatta(v, "esterna", "esterna_agganciato");
            scatta(v, "frontale", "cabina_aggancio_luce_verde_2");
        }
    };
    Volo16 r = vola16(0.0, false, 3600.0, ogni);
    ScenaMissione& m = *r.m;
    const VoloProva& v = m.volo();
    const Cestello& c = v.cestello();
    const auto per_aggancio = tentativi_per_aggancio(c);
    MESSAGE("es16 in aria calma: " << r.secondi << " s; agganci " << c.agganci() << ", tentativi " << c.tentativi() << ", distacchi " << c.distacchi() << "; " << storia(c));
    MESSAGE("fase dell'esercizio " << m.missione().esercizio().fase() << " di " << m.missione().dati().esercizio.fasi.size() << ", voto " << m.missione().esercizio().voto(false));
    for (int k = 0; k < static_cast<int>(m.missione().esercizio().risultati().size()); ++k) MESSAGE("  fase " << k + 1 << ": " << m.missione().esercizio().riga_misure(k));
    CHECK_FALSE(r.schianto);
    CHECK(r.spia);
    CHECK(r.verde);
    CHECK(r.gialla);
    REQUIRE(c.agganci() >= 3);
    for (int k = 0; k < 3; ++k) CHECK(per_aggancio[static_cast<std::size_t>(k)] <= 3);
    CHECK(c.distacchi() >= 3);
    CHECK(c.kg_dati() == 0.0);   // a secco
    CHECK(m.missione().esercizio().compiuto());
    CHECK(m.missione().esercizio().voto(false) >= 3);
    CHECK(m.fase() == ScenaMissione::Fase::debriefing);
    // il nastro: rigiocato, lo stesso volo
    ScenaReplay q(DATI, m.registro());
    q.completa();
    CHECK_FALSE(q.divergenza());
    prova_0891::sommario_nel_foglio(m);   // 0.91.1 (D77): anche le 11 fasi di es16 stanno nel foglio, sopra la riga della pagina
    if (foto()) {
        m.registro().salva(std::string(foto()) + "/es16_pilota.prz");
        Tela t;
        for (int i = 0; i < 60 * 20; ++i) m.passo({}, DT);   // la macchina da scrivere del sommario
        for (int pagina = 0; pagina < 3; ++pagina) {
            m.pagina_debriefing(pagina);
            m.disegna(t, 1.0, {});
            t.salva_bmp(std::string(foto()) + "/debriefing_es16_" + std::to_string(pagina) + ".bmp", m.palette());
        }
    }
}

TEST_CASE("0.90.1: es16 con la turbolenza del giorno: i tentativi si contano, e dallo stesso seme gli esiti si ripetono uguali") {
    Volo16 a = vola16(1.0, true, 2400.0), b = vola16(1.0, true, 2400.0);
    const Cestello &ca = a.m->volo().cestello(), &cb = b.m->volo().cestello();
    MESSAGE("es16 con la turbolenza (vento del foglio 3 m/s): " << a.secondi << " s; agganci " << ca.agganci() << ", tentativi " << ca.tentativi() << "; " << storia(ca));
    CHECK_FALSE(a.schianto);
    CHECK(ca.tentativi() >= ca.agganci());
    CHECK(ca.tentativi() == static_cast<int>(ca.storia().size()));
    REQUIRE(ca.storia().size() == cb.storia().size());
    for (std::size_t i = 0; i < ca.storia().size(); ++i) {
        CHECK(ca.storia()[i].t == cb.storia()[i].t);
        CHECK(ca.storia()[i].esito == cb.storia()[i].esito);
        CHECK(ca.storia()[i].chiusura == cb.storia()[i].chiusura);
    }
    CHECK(a.impronta == b.impronta);
    CHECK(a.m->volo().impronta_rifornimento() == b.m->volo().impronta_rifornimento());
    // agganciare con la turbolenza non è chiesto (docs/11 §9): si contano i tentativi e gli esiti si ripetono
}

TEST_CASE("0.90.1: un travaso vero di 3000 kg dopo un aggancio del pilota: massa, serbatoi alla stessa frazione, baricentro fermo in AUT; e il tetto dei 9300 kg") {
    for (const double carburante : {5000.0, 8800.0}) {
        CAPTURE(carburante);
        RegoleVolo r;
        auto v = dietro_la_cisterna(r, 3000.0, 0.0, carburante);
        PilotaRifornimento p;
        double m0 = -1.0, c0 = -1.0, t0 = -1.0, bruciato = 0.0, prima = 0.0, massimo = 0.0;
        bool finito = false;
        for (int i = 0; i < 60 * 1175 && !v->schiantato(); ++i) {   // fino alla fine della finestra della cisterna
            const bool agganciato = v->cestello().agganciato();
            if (agganciato && m0 < 0.0) m0 = v->aereo().massa(), c0 = v->aereo().carburante(), t0 = v->tempo();
            prima = v->aereo().carburante() - v->cestello().kg_dati();
            // agganciato: tiene finché il travaso non è finito, poi si stacca; staccato prima (la cisterna vira), si riaggancia al tratto dopo
            v->passo(p.vola(*v, agganciato || finito ? PilotaRifornimento::Modo::distacco : PilotaRifornimento::Modo::contatto), DT);
            if (m0 > 0.0 && !finito) bruciato += std::max(0.0, prima - (v->aereo().carburante() - v->cestello().kg_dati()));
            for (const auto& q : v->registro()) finito = finito || q.testo.rfind("TRAVASO FINITO", 0) == 0;
            massimo = std::max(massimo, v->aereo().carburante());
            if (finito && !v->cestello().agganciato()) break;
        }
        const Cestello& c = v->cestello();
        MESSAGE("partito con " << carburante << " kg: agganciato a " << t0 << " s, passati " << c.kg_dati() << " kg in " << v->tempo() - t0 << " s, carburante " << v->aereo().carburante() << " kg, bruciati " << bruciato << " kg; " << storia(c));
        REQUIRE(m0 > 0.0);
        CHECK(finito);
        CHECK_FALSE(c.agganciato());
        CHECK(c.distacchi() >= 1);
        const auto& s = v->sistemi();
        const double cap[5] = {800, 2300, 2400, 2000, 1800};
        if (carburante == 5000.0) {
            CHECK(c.kg_dati() == doctest::Approx(3000.0).epsilon(0.001));
            CHECK(v->aereo().carburante() == doctest::Approx(c0 + 3000.0 - bruciato).epsilon(0.002));
        } else {
            CHECK(c.kg_dati() < 3000.0);   // di 3000 ne entrano meno: il tetto dei 9300 kg
            CHECK(v->aereo().carburante() <= 9300.0 + 1e-6);
            CHECK(massimo == doctest::Approx(9300.0).epsilon(0.0005));   // pieni
        }
        double fmin = 1.0, fmax = 0.0;
        for (int k = 0; k < 5; ++k) fmin = std::min(fmin, s.serbatoio_kg(k) / cap[k]), fmax = std::max(fmax, s.serbatoio_kg(k) / cap[k]);
        CHECK(fmax - fmin < 0.01);                    // alla stessa frazione
        CHECK(std::abs(s.dx_baricentro()) < 0.005);   // il baricentro fermo in AUT
        CHECK(v->aereo().massa() == doctest::Approx(m0 + c.kg_dati() - bruciato).epsilon(0.001));
    }
}

TEST_CASE("0.90.1: «Porta aperta» non dichiara rifornimento: il volo è quello di prima bit per bit con la regola rifornimento_0901 accesa e spenta") {
    std::vector<std::uint64_t> imp[2];
    for (int k = 0; k < 2; ++k) {
        ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
        m.opzioni_gioco().regole.rifornimento_0901 = k == 0;
        m.passo(invio(), DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        PilotaProva pilota;
        for (int i = 0; i < 60 * 180; ++i) {
            m.passo(pilota.comandi(m.volo(), m.missione()), DT);
            if (i % 60 == 0) imp[k].push_back(m.volo().impronta());
        }
        CHECK(m.volo().impronta_rifornimento() == 0u);
    }
    CHECK(imp[0] == imp[1]);
}

TEST_CASE("0.90.1: la regola d'aiuto si scrive sul nastro e si rilegge; la 0.90.1 è spenta per i nastri di prima e accesa per quelli di adesso") {
    RegoleVolo r;
    CHECK(r.in_testo().find("r_rifornimento_aiuto=0") != std::string::npos);
    r.rifornimento_aiuto = true;
    CHECK(RegoleVolo::da_testo(r.in_testo()).rifornimento_aiuto);
    CHECK_FALSE(r.standard());
    CHECK(r.differenze().find("CONTATTO COL CESTELLO INDULGENTE") != std::string::npos);
    // un nastro di prima, senza la riga: l'aiuto è spento
    std::string vecchio = RegoleVolo{}.in_testo();
    vecchio.erase(vecchio.find("r_rifornimento_aiuto=0\n"), std::string("r_rifornimento_aiuto=0\n").size());
    CHECK_FALSE(RegoleVolo::da_testo(vecchio).rifornimento_aiuto);
    // sul nastro di una missione, e dal nastro al replay
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    m.opzioni_gioco().regole.rifornimento_aiuto = true;
    m.passo(invio(), DT);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 10; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT);
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    CHECK(RegoleVolo::da_testo(nastro.testa.regole).rifornimento_aiuto);
    // la scheda d'addestramento con es16, diciassette righe
    {
        ScenaMissione s(DATI, DATI + "/missioni/porta_aperta.toml");
        s.salva_replay_in((std::filesystem::temp_directory_path() / "prizrak_prove_0901_scheda").string());
        s.apri_addestramento();
        REQUIRE(s.esercizi().size() >= 17u);
        bool c_e = false;
        for (const auto& e : s.esercizi()) c_e = c_e || e.ordine == 16;
        CHECK(c_e);
        const Rettangolo u = s.riga_esercizio(static_cast<int>(s.esercizi().size()) - 1);
        CHECK(u.y + u.h <= fondo(addestramento::ELENCO));
        if (foto()) {
            std::filesystem::create_directories(foto());
            s.scegli_esercizio(15);
            Tela t;
            s.disegna(t, 1.0, {});
            t.salva_bmp(std::string(foto()) + "/briefing_es16.bmp", s.palette());
            ScenaMissione q2(DATI, DATI + "/missioni/porta_aperta.toml");
            q2.salva_replay_in((std::filesystem::temp_directory_path() / "prizrak_prove_0901_scheda").string());
            q2.apri_addestramento();
            Tela t2;
            q2.disegna(t2, 1.0, {});
            t2.salva_bmp(std::string(foto()) + "/scheda_addestramento_es16.bmp", q2.palette());
        }
    }
    for (const char* versione : {"0.90.1", "0.90.0", "0.89.1"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay q(DATI, n);
        q.completa();
        CHECK_FALSE(q.divergenza());
        CHECK(q.dal_vivo().opzioni_gioco().regole.rifornimento_0901 == (std::string(versione) == "0.90.1"));
        CHECK(q.dal_vivo().opzioni_gioco().regole.rifornimento_aiuto);
    }
}

TEST_CASE("0.90.1: la tabella di scoperta del nodo 87 volata con la sonda fuori: l'SNR-75 di fronte prende la traccia più lontano, come vuole la firma") {
    // «Poligono in casa», il primo tratto «Di fronte, pulito», volato dal pilota dei tratti due volte: con la sonda dentro e con la sonda fuori
    double prima[2] = {0.0, 0.0};
    for (int k = 0; k < 2; ++k) {
        ScenaMissione m(DATI, DATI + "/missioni/poligono_in_casa.toml");
        m.opzioni_gioco().regole.partenza_in_volo = true;
        m.opzioni_gioco().regole.fine_al_punto = true;
        m.passo(invio(), DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        PilotaTratti p;
        int pulito = -1;
        const auto& tratti = m.missione().dati().compiti.tratti;
        for (std::size_t i = 0; i < tratti.size(); ++i)
            if (tratti[i].nome == "Di fronte, pulito") pulito = static_cast<int>(i);
        REQUIRE(pulito >= 0);
        for (int i = 0; i < 60 * 1500 && m.fase() == ScenaMissione::Fase::volo && m.missione().compiti().fase() <= pulito; ++i) {
            ComandiBanco c = p.comandi(m.volo(), m.missione());
            if (k == 1 && i == 2) c.sonda = true;   // la sonda fuori dall'inizio, e lì resta
            m.passo(c, DT);
        }
        if (k == 1) CHECK(m.volo().sonda().aperta());
        const RigaDistanze* r = m.missione().distanza_del_tratto(pulito);
        REQUIRE(r);
        REQUIRE(r->visto());
        prima[k] = r->prima_m;
    }
    MESSAGE("SNR-75 di fronte: sonda dentro " << prima[0] / 1000.0 << " km, sonda fuori " << prima[1] / 1000.0 << " km (×" << prima[1] / prima[0] << "; la firma dice ×1,65 al più)");
    CHECK(prima[1] > prima[0] * 1.2);
    CHECK(prima[1] < prima[0] * 1.8);
}
