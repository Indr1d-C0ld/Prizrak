// Nodo 91 nel volo (regola rifornimento_091; docs/11 §9 riga 91): es17 ed es18 volati dal pilota di prova, l'appuntamento come ordine in volo
// (confermato, spostato, annullato con e senza autentica), la radio del rifornimento coi posti d'ascolto, i guasti della cisterna, i contatti
// sbagliati e le loro conseguenze, la variante di guerra nel calendario, «Porta aperta» ed es16 identici a regola accesa e spenta.
// PRIZRAK_FOTO_091=cartella: le istantanee e i nastri della consegna. PRIZRAK_MISURA_091=foglio: il primo passo, le misure del carburante.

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
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "sommario_nel_foglio.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
const char* foto() { return std::getenv("PRIZRAK_FOTO_091"); }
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
ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
bool nel_registro(const VoloProva& v, const std::string& pezzo) {
    for (const auto& q : v.registro())
        if (q.testo.find(pezzo) != std::string::npos) return true;
    return false;
}

// Un esercizio col rifornimento volato dal pilota di prova, dalla Sosna. `prima`: chi prepara la scena (eventi imposti); ogni_passo: dopo ogni
// passo, vero per fermarsi; si ferma anche al debriefing o a massimo_s
struct Volo {
    std::unique_ptr<ScenaMissione> m;
    PilotaRifornimento p;
    bool spia = false, schianto = false;
    double secondi = 0.0;
};
void vola(Volo& r, const std::string& foglio, double massimo_s, const std::function<void(ScenaMissione&)>& prima = {}, const std::function<bool(Volo&)>& ogni_passo = {}) {
    r.m = std::make_unique<ScenaMissione>(DATI, DATI + "/addestramento/" + foglio);
    ScenaMissione& m = *r.m;
    m.opzioni_gioco().regole.turbolenza = 0.0;   // in aria calma, come es16 della 0.90.1 (con la turbolenza del giorno il pilota aggancia poco)
    if (prima) prima(m);
    m.decolla();
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    m.volo().radio_sintonia(19);   // il canale 20 del comando e della cisterna, in ascolto (la leva SILENZIO resta su: non emette)
    for (int i = 0; i < static_cast<int>(massimo_s * 60.0) && m.fase() == ScenaMissione::Fase::volo; ++i) {
        m.passo(r.p.comandi(m.volo(), m.missione()), DT);
        if (m.fase() != ScenaMissione::Fase::volo) break;
        const VoloProva& v = m.volo();
        r.spia = r.spia || v.spia_sczepka();
        r.schianto = r.schianto || v.schiantato();
        r.secondi = v.tempo();
        if (ogni_passo && ogni_passo(r)) break;
    }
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
void righe(const ScenaMissione& m) {
    const Esercizio& e = m.missione().esercizio();
    MESSAGE("fuori zona " << e.fuori_zona() << ", compiuto " << e.compiuto() << ", fine " << static_cast<int>(m.missione().fine()));
    for (int k = 0; k < static_cast<int>(e.risultati().size()); ++k) MESSAGE("  fase " << k + 1 << " (" << e.risultati()[static_cast<std::size_t>(k)].voto() << "): " << e.riga_misure(k));
}
void debriefing(ScenaMissione& m, const std::string& nome) {
    if (!foto()) return;
    Tela t;
    for (int i = 0; i < 60 * 20; ++i) m.passo({}, DT);   // la macchina da scrivere del sommario
    for (int pagina = 0; pagina < 3; ++pagina) {
        m.pagina_debriefing(pagina);
        m.disegna(t, 1.0, {});
        t.salva_bmp(std::string(foto()) + "/" + nome + "_" + std::to_string(pagina) + ".bmp", m.palette());
    }
    // 0.91.1: le altre pagine del sommario (PagGiù), «_0_pagina2» e seguenti
    m.pagina_debriefing(0);
    ComandiBanco giu;
    giu.bersaglio = 1;
    for (int p = 1; p < static_cast<int>(m.pagine_sommario().size()); ++p) {
        m.passo(giu, DT);
        m.passo({}, DT);
        m.disegna(t, 1.0, {});
        t.salva_bmp(std::string(foto()) + "/" + nome + "_0_pagina" + std::to_string(p + 1) + ".bmp", m.palette());
    }
}
}  // namespace

TEST_CASE("0.91 primo passo: es17 col carburante vero, le misure") {
    if (!std::getenv("PRIZRAK_MISURA_091")) return;
    Volo r;
    int fase = -1, agg = 0;
    double carb_incontro = -1.0;
    vola(r, std::getenv("PRIZRAK_MISURA_091"), 5400.0, {}, [&](Volo& q) {
        const VoloProva& v = q.m->volo();
        const int f = q.m->missione().esercizio().fase();
        const bool a = v.cestello_attivo() && v.cestello().agganciato();
        Cestello::PosaCisterna cp;
        const bool c = v.posa_cisterna(cp);
        if (carb_incontro < 0.0 && c && cp.finestra) {
            carb_incontro = v.aereo().carburante();
            MESSAGE("all'incontro (t " << v.tempo() << "): " << carb_incontro << " kg");
        }
        // 0.91.1: PRIZRAK_MISURA_091_DIAG="t1,t2", ogni secondo fra t1 e t2 dove sta il Prizrak rispetto alla cisterna e al cestello
        if (const char* dg = std::getenv("PRIZRAK_MISURA_091_DIAG")) {
            double t1 = 0.0, t2 = 0.0;
            const int passo = static_cast<int>(std::lround(v.tempo() * 60.0));
            if (std::sscanf(dg, "%lf,%lf", &t1, &t2) == 2 && v.tempo() >= t1 && v.tempo() <= t2 && passo % 60 == 0) {
                double dietro = 0.0, lato = 0.0, sotto = 0.0;
                v.rispetto_cisterna(dietro, lato, sotto);
                const auto ts = v.testa_sonda();
                const Cestello& ce = v.cestello();
                const auto& b = ce.bocca();
                MESSAGE("diag t " << v.tempo() << " carb " << v.aereo().carburante() << " massa " << v.aereo().massa() << " dietro " << dietro << " lato " << lato << " sotto " << sotto
                                  << " dritto " << (c ? cp.dritto_s : -1.0) << " finestra " << (c && cp.finestra) << " rollio " << v.aereo().rollio() << " fi_c " << (c ? std::asin(std::clamp(-cp.destra[2], -1.0, 1.0)) * 57.29578 : 0.0) << " imbardata " << v.aereo().prua() << " tubo " << ce.tubo() << " tentativi "
                                  << ce.tentativi() << " testa-bocca " << ts[0] - b[0] << " " << ts[1] - b[1] << " " << ts[2] - b[2] << " sonda " << v.sonda().voluta() << " kmh "
                                  << v.aereo().velocita_indicata() * 3.6);
            }
        }
        if (f != fase || (a ? 1 : 0) != agg) {
            MESSAGE("t " << v.tempo() << " fase " << f << (a ? " AGGANCIATO" : "") << " carburante " << v.aereo().carburante() << " kg; dati " << (v.cestello_attivo() ? v.cestello().kg_dati() : 0.0) << " kg; quota "
                         << v.aereo().stato().z << " massa " << v.aereo().massa());
            fase = f, agg = a ? 1 : 0;
        }
        return false;
    });
    const ScenaMissione& m = *r.m;
    MESSAGE("fine: t " << r.secondi << " carburante finale " << m.missione().carburante_finale() << " kg; voto " << m.missione().voto() << "; " << storia(m.volo().cestello()));
    righe(m);
}

TEST_CASE("0.91: es17 «Сцепка-1» volato dal pilota di prova: 3000 kg in tre agganci, in silenzio, il rientro con la riserva, voto almeno 4; il nastro torna") {
    Volo r;
    r.p.silenzio = true;
    bool foto_ordine = false;
    // 0.91.1 (D77): es17 parte con 2500 kg. Il carburante all'incontro, il minimo prima del primo aggancio (non sotto la riserva: è un limite
    // reale, non si ritoccano i consumi) e quello all'atterraggio
    double all_incontro = -1.0, minimo = 1e9, t_minimo = 0.0;
    bool agganciato = false;
    vola(r, "es17_sczepka1.toml", 5400.0, {}, [&](Volo& q) {
        VoloProva& v = q.m->volo();
        Cestello::PosaCisterna cp;
        if (all_incontro < 0.0 && v.posa_cisterna(cp) && cp.finestra) all_incontro = v.aereo().carburante();
        agganciato = agganciato || (v.cestello_attivo() && v.cestello().agganciato());
        if (!agganciato && v.aereo().carburante() < minimo) minimo = v.aereo().carburante(), t_minimo = v.tempo();
        // l'appuntamento confermato nella striscia della radio
        if (!foto_ordine && nel_registro(v, "APPUNTAMENTO CONFERMATO")) {
            foto_ordine = true;
            scatta(v, "frontale", "ordine_appuntamento_striscia");
        }
        return false;
    });
    ScenaMissione& m = *r.m;
    const VoloProva& v = m.volo();
    const Cestello& c = v.cestello();
    MESSAGE("es17: " << r.secondi << " s; agganci " << c.agganci() << ", tentativi " << c.tentativi() << ", kg " << c.kg_dati() << "; carburante al rientro " << m.missione().carburante_finale() << " kg; voto "
                     << m.missione().voto() << "; tasti " << v.tasti_emessi() << "; " << storia(c));
    righe(m);
    MESSAGE("es17 (2500 kg alla partenza): all'incontro " << all_incontro << " kg; minimo prima del primo aggancio " << minimo << " kg a " << t_minimo << " s; all'atterraggio "
                                                         << m.missione().carburante_finale() << " kg");
    CHECK(all_incontro > 0.0);
    CHECK(minimo >= 800.0);
    CHECK_FALSE(r.schianto);
    CHECK(r.spia);
    CHECK(c.agganci() == 3);
    CHECK(c.kg_dati() == doctest::Approx(3000.0).epsilon(0.001));
    CHECK(m.missione().esercizio().compiuto());
    CHECK(m.missione().carburante_finale() >= 800.0);
    CHECK(m.missione().voto() >= 4);
    CHECK(v.tasti_emessi() == 0);
    CHECK(nel_registro(v, "APPUNTAMENTO CONFERMATO"));
    CHECK_FALSE(v.avionica().inserito(Avionica::radioaltimetro));
    CHECK_FALSE(v.avionica().inserito(Avionica::doppler));
    CHECK(m.fase() == ScenaMissione::Fase::debriefing);
    ScenaReplay q(DATI, m.registro());
    q.completa();
    CHECK_FALSE(q.divergenza());
    prova_0891::sommario_nel_foglio(m);   // 0.91.1: fasi, voto e righe a penna nel foglio (alla 0.91.0 «11. Corsa» sotto la riga della pagina)
    if (foto()) {
        m.registro().salva(std::string(foto()) + "/es17_pilota.prz");
        debriefing(m, "debriefing_es17");
    }
}

// 0.91.1 (D77, decisione dell'utente del 03/12/2026): con 2500 kg alla partenza il rifornimento serve davvero. Il pilota di prova va
// all'incontro, trova la cisterna e resta in attesa senza agganciarsi per tutta la finestra; quando la cisterna se ne va rientra alla Sosna:
// atterra sotto la riserva di 800 kg, o resta a secco prima
TEST_CASE("0.91.1: es17 senza agganci, aspettando tutta la finestra: si rientra sotto la riserva o a secco") {
    Volo r;
    r.p.silenzio = true;
    r.p.aggancia = false;
    double all_incontro = -1.0, t_incontro = 0.0, a_fine_finestra = -1.0, t_fine_finestra = 0.0, minimo = 1e9, ultimo = 0.0, dalla_sosna_km = -1.0, t_secco = 0.0;
    bool secco = false;
    // PRIZRAK_MISURA_0911_RIENTRO=secondi: solo una misura, senza le verifiche: il pilota rientra a quell'ora invece che a finestra chiusa
    const char* rientro_s = std::getenv("PRIZRAK_MISURA_0911_RIENTRO");
    const double t_rientro = rientro_s ? std::atof(rientro_s) : -1.0;
    vola(r, "es17_sczepka1.toml", 5400.0, {}, [&](Volo& q) {
        const VoloProva& v = q.m->volo();
        Cestello::PosaCisterna cp;
        const bool c = v.posa_cisterna(cp);
        if (all_incontro < 0.0 && c && cp.finestra) all_incontro = v.aereo().carburante(), t_incontro = v.tempo();
        const bool ora = t_rientro > 0.0 ? v.tempo() >= t_rientro : all_incontro >= 0.0 && (!c || !cp.finestra);
        if (ora && !q.p.ritira) q.p.ritira = true, a_fine_finestra = v.aereo().carburante(), t_fine_finestra = v.tempo();
        minimo = std::min(minimo, v.aereo().carburante());
        ultimo = v.aereo().carburante();
        if (!secco && v.aereo().carburante() <= 0.0) {
            const auto& s0 = q.m->missione().dati().rotta.front();
            dalla_sosna_km = std::hypot(v.aereo().stato().x - s0.x, v.aereo().stato().y - s0.y) / 1000.0, t_secco = v.tempo();
        }
        secco = secco || v.aereo().carburante() <= 0.0;
        return false;
    });
    ScenaMissione& m = *r.m;
    const VoloProva& v = m.volo();
    MESSAGE("es17 senza agganci: all'incontro " << all_incontro << " kg a " << t_incontro << " s; a fine finestra " << a_fine_finestra << " kg a " << t_fine_finestra << " s; minimo " << minimo
                                               << " kg; alla fine (" << r.secondi << " s) " << ultimo << " kg, carburante al rientro " << m.missione().carburante_finale() << " kg; a secco "
                                               << secco << " (a " << t_secco << " s, a " << dalla_sosna_km << " km dalla Sosna), schianto " << r.schianto << ", a terra " << v.aereo().a_terra() << ", voto "
                                               << m.missione().voto() << std::string(t_rientro > 0.0 ? " (rientro comandato)" : ""));
    righe(m);
    if (t_rientro > 0.0) return;
    CHECK(all_incontro > 0.0);
    CHECK(t_fine_finestra > t_incontro + 1000.0);   // ha aspettato tutta la finestra (20 minuti dall'ora dell'incontro)
    CHECK(v.cestello().agganci() == 0);
    CHECK((secco || m.missione().carburante_finale() < 800.0));
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    prova_0891::sommario_nel_foglio(m);
    if (foto()) {
        m.registro().salva(std::string(foto()) + "/es17_senza_agganci.prz");
        debriefing(m, "debriefing_es17_senza_agganci");
    }
}

TEST_CASE("0.91: es18 «Сцепка-2» di notte: il ritrovo con l'IRST, il faro solo da vicino, due agganci a luci minime; il nastro torna") {
    Volo r;
    r.p.silenzio = true, r.p.notte = true;
    bool foto_cabina = false;
    vola(r, "es18_sczepka2.toml", 5400.0, [](ScenaMissione& m) { m.forza_evento("cisterna_regolare"); }, [&](Volo& q) {
        VoloProva& v = q.m->volo();
        if (!foto_cabina && v.cestello_attivo() && v.cestello().stato() == Cestello::Stato::pronto && v.faro_sonda()) {
            const auto t = v.testa_sonda(), b = v.cestello().bocca();
            if (std::hypot(t[0] - b[0], t[1] - b[1], t[2] - b[2]) < 10.0) {
                foto_cabina = true;
                scatta(v, "frontale", "notte_cabina_cestello_luci_minime");
                scatta(v, "esterna", "notte_esterna_cisterna_luci_minime");
            }
        }
        return false;
    });
    ScenaMissione& m = *r.m;
    const VoloProva& v = m.volo();
    const Cestello& c = v.cestello();
    MESSAGE("es18: " << r.secondi << " s; agganci " << c.agganci() << ", tentativi " << c.tentativi() << ", kg " << c.kg_dati() << "; IRST sulla cisterna a " << r.p.irst_presa_m << " m (t " << r.p.irst_presa_t
                     << "); faro mosso " << r.p.faro_mosso << " volte; carburante al rientro " << m.missione().carburante_finale() << " kg; voto " << m.missione().voto() << "; cielo " << v.testo_cielo() << "; "
                     << storia(c));
    righe(m);
    CHECK(v.testo_cielo() == "SENZA LUNA");
    CHECK(v.luci_cisterna() == 1);
    CHECK_FALSE(r.schianto);
    CHECK(r.p.irst_presa_m > 5000.0);   // l'IRST ha preso la cisterna da lontano, e il pilota s'è guidato su di lei
    CHECK(r.p.faro_mosso >= 2);         // acceso da vicino e poi spento
    CHECK(c.agganci() >= 2);
    CHECK(c.kg_dati() == doctest::Approx(2000.0).epsilon(0.001));
    CHECK(m.missione().esercizio().compiuto());
    CHECK(m.missione().carburante_finale() >= 800.0);
    CHECK(m.fase() == ScenaMissione::Fase::debriefing);
    ScenaReplay q(DATI, m.registro());
    q.completa();
    CHECK_FALSE(q.divergenza());
    prova_0891::sommario_nel_foglio(m);   // 0.91.1: fasi, voto e righe a penna nel foglio
    if (foto()) {
        m.registro().salva(std::string(foto()) + "/es18_pilota.prz");
        debriefing(m, "debriefing_es18");
    }
}

TEST_CASE("0.91: la cisterna rientrata in trasferta: l'annullamento autenticato arriva, il pilota rientra, e l'esercizio è «non giudicato»") {
    Volo r;
    vola(r, "es17_sczepka1.toml", 3600.0, [](ScenaMissione& m) { m.forza_evento("cisterna_rientra:0.5"); });
    ScenaMissione& m = *r.m;
    const VoloProva& v = m.volo();
    const OrdineVolo* o = nullptr;
    for (const auto& q : v.ordini_volo())
        if (q.appuntamento && q.forma == OrdineVolo::Forma::richiamo) o = &q;
    REQUIRE(o);
    MESSAGE("annullamento: trasmesso a " << o->t_s << " s, ricevuto a " << o->t_ricevuto << " s, " << o->frase(v.dati_eventi()) << "; fine al " << r.secondi << " s, esito " << static_cast<int>(m.missione().esito()));
    CHECK(o->autentico);
    CHECK(o->ricevuto());
    CHECK_FALSE(o->risposto());   // non chiede risposta: in silenzio radio rispondere è emettere
    CHECK(r.p.annullato);
    CHECK(v.calendario_cielo()->cisterna().guasto > 0.0);
    CHECK(m.missione().esercizio_annullato());
    CHECK(m.missione().voto() == 0);
    CHECK(m.missione().non_giudicata() == "annullata");
    CHECK(m.missione().esito() == EsitoMissione::riuscita);
    const bool agganciato = v.cestello_attivo() && v.cestello().agganci() > 0;
    CHECK_FALSE(agganciato);
    if (foto()) debriefing(m, "debriefing_es17_annullato");
}

TEST_CASE("0.91: un annullamento senza autentica non si esegue: il pilota va avanti e aggancia") {
    Volo r;
    vola(r, "es17_sczepka1.toml", 3600.0, [](ScenaMissione& m) { m.forza_evento("cisterna_annullo_falso"); },
         [](Volo& q) { return q.m->volo().cestello_attivo() && q.m->volo().cestello().agganci() >= 1; });
    const VoloProva& v = r.m->volo();
    const OrdineVolo* falso = nullptr;
    for (const auto& q : v.ordini_volo())
        if (q.appuntamento && q.forma == OrdineVolo::Forma::richiamo && !q.autentico) falso = &q;
    REQUIRE(falso);
    MESSAGE("annullamento falso: " << falso->frase(v.dati_eventi()) << ", ricevuto a " << falso->t_ricevuto << " s");
    CHECK(falso->ricevuto());
    CHECK_FALSE(r.p.annullato);
    CHECK(v.cestello().agganci() >= 1);
}

namespace {
// Il Prizrak messo dietro la cisterna del calendario (incontro alle 11:00), 150 m dietro e 50 m sotto, con un foglio dichiarato a mano
std::unique_ptr<VoloProva> dietro_la_cisterna(double kg, double carburante = 5000.0) {
    const double ora = 11.0 * 3600.0, t = ora + 15.0;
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
    RegoleVolo r;
    r.caccia = false;
    v->imposta_regole(r);
    v->imposta_ora(t);
    v->imposta_rifornimento(true, ora, 0.0, 0.0, kg);
    v->imposta_cisterna_091(true, 0, 0.0, false);
    v->imposta_sole(290, t / 3600.0, lat, lon);
    v->imposta_partenza_quota(lat, lon, p.z - 50.0, p.prua, p.velocita * 3.6, carburante);
    v->turbolenza(0.0);
    return v;
}
}  // namespace

TEST_CASE("0.91: «Контакт!» detto col tasto: la frase del momento, il posto d'ascolto la prende e la prova di grado 4 resta") {
    auto v = dietro_la_cisterna(0.0);
    PilotaRifornimento p;
    for (int i = 0; i < 60 * 200 && !v->cestello().agganciato(); ++i) v->passo(p.vola(*v, PilotaRifornimento::Modo::contatto), DT);
    REQUIRE(v->cestello().agganciato());
    v->radio_sintonia(19);
    v->radio_leve(false, false, 2);   // la leva SILENZIO abbassata: il tasto emette
    ComandiBanco c;
    v->prova_comando("man_radio", c);
    MESSAGE("frasi: " << (v->frasi_dette().empty() ? std::string("nessuna") : v->frasi_dette().front()) << "; prove " << v->prove().indizi().size());
    REQUIRE(v->frasi_rifornimento() == 1);
    CHECK(v->frasi_dette().front() == "КОНТАКТ!");
    CHECK(nel_registro(*v, "КОНТАКТ!"));
    const RegistroProve prove = v->prove();   // per valore: non un riferimento a un temporaneo
    for (const auto& q : prove.indizi()) MESSAGE("indizio " << q.grado << " " << q.chiave << ": " << q.testo);
    bool prova = false;
    for (const auto& q : prove.indizi()) prova = prova || (q.grado == 4 && q.chiave.rfind("radio:rifornimento", 0) == 0);
    CHECK(prova);
    CHECK(v->tasti_emessi() == 1);
    // con la leva SILENZIO su il tasto non emette: nessuna frase, nessuna prova in più
    v->radio_leve(false, true, 2);
    v->prova_comando("man_radio", c);
    CHECK(v->frasi_rifornimento() == 1);
}

TEST_CASE("0.91: il cestello strappato resta sulla sonda: la sonda non rientra, la firma resta alta, la cisterna chiude") {
    // la frusta, una volta su quattro fra 2,5 e 4 m/s: dal seme. Si cerca un seme che la dia, e si guarda che cosa succede
    int trovati = 0;
    for (std::uint64_t seme = 1; seme < 200 && trovati == 0; ++seme) {
        Cestello c;
        c.dati(DatiUpaz::carica(DATI + "/aerei/cisterne/upaz.toml"));
        c.regola_091(true);
        c.azzera(seme, 0.0);
        Cestello::PosaCisterna cp;
        cp.pos = {0.0, 0.0, 4000.0}, cp.avanti = {0.0, 1.0, 0.0}, cp.destra = {1.0, 0.0, 0.0}, cp.giu = {0.0, 0.0, -1.0};
        cp.vel = cp.aria = {0.0, 180.0, 0.0}, cp.tas = 180.0, cp.ias = 150.0, cp.finestra = true, cp.dritto_s = 150.0;
        Cestello::SondaRicevitore s;
        s.fuori = true;
        double t = 0.0;
        for (int i = 0; i < 60 * 30; ++i, t += DT) {
            s.testa = {c.bocca()[0], c.bocca()[1] - 6.0, c.bocca()[2]}, s.vel = {0.0, 180.0, 0.0}, s.muso = {s.testa[0] + 1.5, s.testa[1] - 0.3, s.testa[2] - 0.6};
            c.passo(t, DT, cp, s, false, 5000.0, 0.0, 30.0);
        }
        REQUIRE(c.stato() == Cestello::Stato::pronto);
        // la testa sull'asse, 2 m dietro la bocca, a 3,2 m/s
        for (int i = 0; i < 60 * 3 && c.tentativi() == 0; ++i, t += DT) {
            const auto b = c.bocca(), a = c.asse();
            const double dietro = 2.0 - 3.2 * i * DT;
            s.testa = {b[0] - a[0] * dietro, b[1] - a[1] * dietro, b[2] - a[2] * dietro};
            s.vel = {c.vel_bocca()[0] + a[0] * 3.2, c.vel_bocca()[1] + a[1] * 3.2, c.vel_bocca()[2] + a[2] * 3.2};
            s.muso = {s.testa[0] + 1.5, s.testa[1] - 0.3, s.testa[2] - 0.6};
            c.passo(t, DT, cp, s, false, 5000.0, 0.0, 30.0);
        }
        if (c.tentativi() == 1 && c.storia().back().esito == Cestello::Esito::frusta) {
            ++trovati;
            MESSAGE("seme " << seme << ": il tubo ha frustato a " << c.storia().back().chiusura << " m/s");
            CHECK(c.strappato());
            CHECK(c.chiuso());
            CHECK_FALSE(c.agganciato());
        }
    }
    REQUIRE(trovati == 1);
    // la sonda col cestello sopra: la leva dentro non la fa rientrare, e la firma accende la configurazione «cestello_sonda»
    Sonda s;
    s.azzera();
    s.leva(true);
    for (int i = 0; i < 60 * 8; ++i) s.passo(DT, 2, 550.0, true);
    REQUIRE(s.fuori());
    s.cestello_sulla_sonda();
    s.leva(false);
    for (int i = 0; i < 60 * 20; ++i) s.passo(DT, 2, 550.0, true);
    CHECK(s.fuori());
    CHECK(s.cestello_sopra());
    VoloProva v(DATI);
    const FirmaRadar& f = v.firma();
    const int k1 = f.indice_configurazione("sonda_fuori"), k2 = f.indice_configurazione("cestello_sonda");
    REQUIRE(k1 >= 0);
    REQUIRE(k2 >= 0);
    const double sonda = f.sigma(10.0, 0.0, 0.0, 1u << k1), cestello = f.sigma(10.0, 0.0, 0.0, (1u << k1) | (1u << k2));
    MESSAGE("banda X di fronte: sonda fuori " << sonda << " m², col cestello " << cestello << " m²");
    CHECK(cestello > sonda * 1.2);
}

TEST_CASE("0.91: i contatti forzati in es17: a 5 m/s la punta spezzata; a 3,4 m/s il tubo che frusta e il cestello sulla sonda fino a terra, la firma alta, il volo da 2") {
    // (a) a 5 m/s, troppo forte (docs/11 §6.4): niente aggancio, e la punta spezzata (forzata: dal seme è una volta su tre). La sonda rientra,
    // e non si aggancia più: il pilota ci prova, e nessun tentativo nuovo si conta
    {
        auto v = dietro_la_cisterna(0.0);
        PilotaRifornimento p;
        for (int i = 0; i < 60 * 200 && !(v->cestello_attivo() && v->cestello().stato() == Cestello::Stato::pronto && v->sonda().fuori()); ++i) v->passo(p.vola(*v, PilotaRifornimento::Modo::fila), DT);
        REQUIRE(v->cestello().stato() == Cestello::Stato::pronto);
        v->prova_contatto(5.0, Cestello::Esito::troppo_veloce, true);
        v->passo(p.vola(*v, PilotaRifornimento::Modo::contatto), DT);
        CHECK(v->cestello().punta_spezzata());
        CHECK(v->sonda().punta_spezzata());
        CHECK(nel_registro(*v, "PUNTA SPEZZATA"));
        for (int i = 0; i < 60 * 90; ++i) v->passo(p.vola(*v, PilotaRifornimento::Modo::contatto), DT);
        MESSAGE("a 5 m/s: " << storia(v->cestello()) << "agganci " << v->cestello().agganci());
        CHECK(v->cestello().agganci() == 0);
        CHECK(v->cestello().tentativi() == 1);
    }
    // (b) in es17: alla prima chiusura il contatto a 3,4 m/s col tubo che frusta (forzato: dal seme è una volta su quattro). Il cestello strappato
    // resta sulla sonda: la cisterna chiude, la sonda non rientra fino a terra e la firma «cestello_sonda» resta accesa; l'aggancio vale 2, e il volo
    Volo r;
    bool forzato = false;
    vola(r, "es17_sczepka1.toml", 3000.0, {}, [&](Volo& q) {
        VoloProva& v = q.m->volo();
        if (!forzato && v.cestello_attivo() && v.cestello().stato() == Cestello::Stato::pronto && v.sonda().fuori()) {
            const auto t = v.testa_sonda(), b = v.cestello().bocca();
            if (std::hypot(t[0] - b[0], t[1] - b[1], t[2] - b[2]) < 4.0) {
                v.prova_contatto(3.4, Cestello::Esito::frusta, false);
                forzato = true;
            }
        }
        return forzato && v.sonda().cestello_sopra();
    });
    ScenaMissione& m = *r.m;
    REQUIRE(forzato);
    {
        const VoloProva& v = m.volo();
        CHECK(v.cestello().strappato());
        CHECK(v.cestello().chiuso());
        CHECK(v.sonda().cestello_sopra());
        scatta(m.volo(), "frontale", "cestello_sulla_sonda_cabina");
        scatta(m.volo(), "esterna", "cestello_sulla_sonda_esterna");
    }
    const int k = m.volo().firma().indice_configurazione("cestello_sonda");
    REQUIRE(k >= 0);
    r.p.ritira = true;
    bool sempre_fuori = true, firma_sempre = true;
    for (int i = 0; i < 60 * 3600 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        m.passo(r.p.comandi(m.volo(), m.missione()), DT);
        if (m.fase() != ScenaMissione::Fase::volo) break;
        sempre_fuori = sempre_fuori && m.volo().sonda().fuori();
        firma_sempre = firma_sempre && (m.volo().firma_configurazione_prova() & (1u << k)) != 0;
    }
    MESSAGE("col cestello sulla sonda fino a terra: fuori " << sempre_fuori << ", firma " << firma_sempre << "; voto " << m.missione().voto() << ", carburante " << m.missione().carburante_finale() << " kg");
    righe(m);
    CHECK(sempre_fuori);
    CHECK(firma_sempre);
    CHECK(m.missione().voto() == 2);
    CHECK(m.missione().fine() == FineMissione::rientro);
}

TEST_CASE("0.91: la cisterna nel calendario: non parte, rientra in trasferta, la variante di guerra aspetta meno a luci spente") {
    CalendarioAereo cal = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    const double ora = 11.0 * 3600.0;
    EventiCalendario e;
    e.rifornimento = true, e.rif_ora_s = ora;
    cal.eventi(e);
    cal.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    REQUIRE(cal.indice_cisterna() >= 0);
    const auto di_serie = cal.cisterna();
    const std::size_t n = cal.voli().size();
    // non parte: nessun volo, gli altri uguali
    e.rif_non_parte = true;
    cal.eventi(e);
    cal.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    CHECK(cal.indice_cisterna() < 0);
    CHECK(cal.voli().size() == n - 1);
    CHECK(cal.cisterna().non_parte);
    // rientra a metà trasferta: non arriva mai alla zona
    e.rif_non_parte = false, e.rif_rientra = 0.5;
    cal.eventi(e);
    cal.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    REQUIRE(cal.indice_cisterna() >= 0);
    CHECK(cal.cisterna().guasto > cal.cisterna().decollo);
    const VoloCalendario& r = cal.voli()[static_cast<std::size_t>(cal.indice_cisterna())];
    const PosaVolo p = r.posa(ora);
    const auto& d = cal.dati_rifornimento();
    const bool in_zona = p.x >= d.x0 && p.x <= d.x1 && p.y >= d.y0 && p.y <= d.y1 && std::abs(p.z - di_serie.quota_m) < 300.0;
    CHECK_FALSE(in_zona);
    // la variante di guerra: la finestra di 10 minuti (il circuito si chiude al giro dopo), e le luci
    e.rif_rientra = -1.0, e.rif_finestra_s = 600.0, e.rif_luci = 2;
    cal.eventi(e);
    cal.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    MESSAGE("finestra di serie " << di_serie.fine - di_serie.incontro << " s, di guerra " << cal.cisterna().fine - cal.cisterna().incontro << " s");
    CHECK(cal.cisterna().fine - cal.cisterna().incontro < di_serie.fine - di_serie.incontro);
    CHECK(cal.cisterna().luci == 2);
}

TEST_CASE("0.91: l'appuntamento spostato: l'ordine autenticato arriva prima dell'ora del foglio, la cisterna arriva dopo, e il tasto non gli risponde") {
    Volo r;
    vola(r, "es17_sczepka1.toml", 900.0, [](ScenaMissione& m) { m.forza_evento("cisterna_sposta:15"); });
    const VoloProva& v = r.m->volo();
    const OrdineVolo* o = nullptr;
    for (const auto& q : v.ordini_volo())
        if (q.appuntamento && q.cosa == OrdineVolo::Appuntamento::sposta) o = &q;
    REQUIRE(o);
    MESSAGE(o->frase(v.dati_eventi()) << ", ricevuto a " << o->t_ricevuto << " s; la cisterna all'incontro alle " << v.calendario_cielo()->cisterna().incontro / 3600.0);
    CHECK(o->ricevuto());
    CHECK(o->autentico);
    CHECK(o->t_ricevuto < 840.0);
    CHECK(v.calendario_cielo()->cisterna().incontro == doctest::Approx(10.5 * 3600.0 + 840.0 + 900.0));
    CHECK_FALSE(o->chiede_risposta());
}

TEST_CASE("0.91: «Porta aperta» ed es16 sono quelli di prima bit per bit con la regola rifornimento_091 accesa e spenta") {
    {
        std::vector<std::uint64_t> imp[2];
        for (int k = 0; k < 2; ++k) {
            ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
            m.opzioni_gioco().regole.rifornimento_091 = k == 0;
            m.passo(invio(), DT);
            REQUIRE(m.fase() == ScenaMissione::Fase::volo);
            PilotaProva pilota;
            for (int i = 0; i < 60 * 180; ++i) {
                m.passo(pilota.comandi(m.volo(), m.missione()), DT);
                if (i % 60 == 0) imp[k].push_back(m.volo().impronta());
            }
        }
        CHECK(imp[0] == imp[1]);
    }
    {
        // es16 fino al secondo aggancio: lo stesso volo, passo per passo, a regola accesa e spenta (lo stesso pilota della 0.91)
        std::vector<std::uint64_t> imp[2];
        int agganci[2] = {0, 0};
        for (int k = 0; k < 2; ++k) {
            ScenaMissione m(DATI, DATI + "/addestramento/es16_sczepka.toml");
            m.opzioni_gioco().regole.turbolenza = 0.0;
            m.opzioni_gioco().regole.rifornimento_091 = k == 0;
            m.decolla();
            REQUIRE(m.fase() == ScenaMissione::Fase::volo);
            PilotaRifornimento p;
            for (int i = 0; i < 60 * 2400 && m.fase() == ScenaMissione::Fase::volo; ++i) {
                m.passo(p.comandi(m.volo(), m.missione()), DT);
                if (i % 60 == 0) imp[k].push_back(m.volo().impronta());
                if (m.volo().cestello_attivo() && m.volo().cestello().agganci() >= 2) break;
            }
            agganci[k] = m.volo().cestello_attivo() ? m.volo().cestello().agganci() : 0;
        }
        MESSAGE("es16: " << imp[0].size() << " secondi, agganci " << agganci[0] << " e " << agganci[1]);
        CHECK(agganci[0] >= 2);
        CHECK(imp[0] == imp[1]);
    }
}

TEST_CASE("0.91: la scheda d'addestramento con es16, es17 ed es18 sta nel foglio; i fogli si leggono") {
    ScenaMissione s(DATI, DATI + "/missioni/porta_aperta.toml");
    s.salva_replay_in((std::filesystem::temp_directory_path() / "prizrak_prove_091_scheda").string());
    s.apri_addestramento();
    REQUIRE(s.esercizi().size() >= 19u);
    int trovati = 0;
    for (const auto& e : s.esercizi()) trovati += e.ordine == 17 || e.ordine == 18;
    CHECK(trovati == 2);
    const Rettangolo u = s.riga_esercizio(static_cast<int>(s.esercizi().size()) - 1);
    CHECK(u.y + u.h <= fondo(addestramento::ELENCO));
    if (foto()) {
        std::filesystem::create_directories(foto());
        Tela t;
        s.disegna(t, 1.0, {});
        t.salva_bmp(std::string(foto()) + "/scheda_addestramento_es16_es18.bmp", s.palette());
        for (const int i : {16, 17}) {
            ScenaMissione q(DATI, DATI + "/missioni/porta_aperta.toml");
            q.salva_replay_in((std::filesystem::temp_directory_path() / "prizrak_prove_091_scheda").string());
            q.apri_addestramento();
            q.scegli_esercizio(i);
            Tela b;
            q.disegna(b, 1.0, {});
            b.salva_bmp(std::string(foto()) + "/briefing_es" + std::to_string(i + 1) + ".bmp", q.palette());
        }
    }
    for (const char* f : {"es17_sczepka1.toml", "es18_sczepka2.toml"}) {
        const DatiMissione d = DatiMissione::carica(DATI + "/addestramento/" + f, terreno());
        CHECK(d.rifornimento.attivo);
        CHECK(d.carburante_partenza_kg == (std::string(f) == "es17_sczepka1.toml" ? 2500.0 : 3000.0));   // 0.91.1 (D77): es17 parte con 2500 kg
        // l'editor riscrive le chiavi nuove: il foglio salvato si rilegge uguale
        const auto f2 = std::filesystem::temp_directory_path() / (std::string("prizrak_091_") + f);
        {
            std::ofstream o(f2);
            o << d.in_toml();
        }
        const DatiMissione e = DatiMissione::carica(f2.string(), terreno());
        CHECK(e.carburante_partenza_kg == d.carburante_partenza_kg);
        CHECK(e.rifornimento == d.rifornimento);
    }
}
