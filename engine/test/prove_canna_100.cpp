#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "doctest.h"
#include "errore.hpp"
#include "grafica/tela.hpp"
#include "giudizio.hpp"
#include "nato_prova.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 100 (regola canna_100; docs/09 D81; docs/10 §4.4 porta 1): le armi a canna della NATO e del Patto possono sbagliare. Un colpo della
// raffica diretta al Prizrak tocca un volo civile del calendario che sta sulla linea di tiro o nella rosa, con la balistica e la dispersione che
// l'arma ha già. Le prove: i numeri del file; nel motore delle difese da solo un Gepard con un civile nella rosa, colpito e no, e senza civili
// (o con un civile lontano) bit per bit come a regola spenta; nel volo una raffica con un civile sulla linea di tiro, il nesso riconosciuto e no;
// la prova a lotti U10 con le armi a canna; «Porta aperta» con l'impronta di oggi; i nastri di prima a regola spenta.
namespace {
const std::string DATI_C = PRIZRAK_DATI;
constexpr double DT_C = 1.0 / 60.0;
constexpr double G_C = 3.14159265358979323846 / 180.0;

ComandiBanco invio_c() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

// Il Gepard del motore da solo: il Prizrak arriva da nord a 300 m e 150 m/s (come prove_nato_sensi); un aereo civile con lui, allo scarto dato
struct Corsa {
    std::vector<EventoNato> ev;
    std::uint64_t impronta = 0, controlli = 0, passi_civile = 0;
};
Corsa gepard(bool regola, bool civile, std::array<double, 3> scarto) {
    auto n = np::solo(LivelloNato::guerra);
    n->aggiungi_pezzo("gepard", 0.0, 0.0, "Gepard");
    MondoNato m = np::mondo(500.0, 9000.0, 300.0, 0.0, -150.0);
    m.firma = &np::firma_normale();
    m.danni = 2;   // il Prizrak non cade: la raffica continua
    static const DatiErrore d = DatiErrore::carica(DATI_C + "/scenari/errore_095.toml");
    std::vector<BersaglioRadar> cielo;
    std::vector<int> civili;
    if (civile) civili.push_back(2600);
    if (regola) m.errore = &d, m.civili = &civili, m.canna = true;
    Corsa r;
    for (int i = 0; i < static_cast<int>(110.0 / DT_C); ++i) {
        np::avanti(m);
        cielo.clear();
        cielo.push_back(m.prizrak);
        if (civile) {
            BersaglioRadar c = m.prizrak;
            c.id = 2600, c.x += scarto[0], c.y += scarto[1], c.z += scarto[2];
            cielo.push_back(c);
        }
        m.tutti = &cielo;
        n->passo(m);
        for (const auto& e : n->eventi()) r.ev.push_back(e);
        n->eventi().clear();
    }
    r.impronta = n->impronta();
    r.controlli = n->controlli_canna();
    r.passi_civile = n->passi_civile_canna();
    return r;
}
bool uguali(const Corsa& a, const Corsa& b) {
    if (a.ev.size() != b.ev.size() || a.impronta != b.impronta) return false;
    for (std::size_t i = 0; i < a.ev.size(); ++i)
        if (a.ev[i].tipo != b.ev[i].tipo || std::bit_cast<std::uint64_t>(a.ev[i].t) != std::bit_cast<std::uint64_t>(b.ev[i].t) ||
            std::bit_cast<std::uint64_t>(a.ev[i].x) != std::bit_cast<std::uint64_t>(b.ev[i].x) || a.ev[i].terzo != b.ev[i].terzo)
            return false;
    return true;
}
int su(const Corsa& c, int terzo) {
    return static_cast<int>(std::count_if(c.ev.begin(), c.ev.end(), [terzo](const EventoNato& e) { return e.tipo == TipoEventoNato::colpo_proietto && e.terzo == terzo; }));
}
}  // namespace

TEST_CASE("canna 0.100: i numeri del file [canna], ognuno con la sua natura; la regola accesa di serie") {
    const DatiErrore d = DatiErrore::carica(DATI_C + "/scenari/errore_095.toml");
    CHECK(d.canna_raggio_m == 7.0);
    CHECK(d.canna_p_esplosivo == 0.12);
    CHECK(d.canna_fattore_inerte == 0.5);
    CHECK(d.canna_margine_m == 400.0);
    CHECK(RegoleVolo{}.canna_100);
}

TEST_CASE("canna 0.100, porta 1 nel motore delle difese: un Gepard spara al Prizrak con un civile nella rosa; colpito e no; senza civili o con un civile lontano il fuoco è quello di prima") {
    // ogni geometria due volte, con la regola spenta e accesa, lo stesso cielo (un secondo aereo nel cielo cambia già ciò che i radar vedono)
    const Corsa solo_spenta = gepard(false, false, {}), solo_accesa = gepard(true, false, {});
    const std::array<double, 3> LONTANO{0.0, 0.0, -1500.0}, DI_LATO{150.0, 0.0, 0.0}, ROSA{0.0, 40.0, 0.0}, SOPRA{0.0, 0.0, 30.0};
    const Corsa lontano_spenta = gepard(false, true, LONTANO), lontano = gepard(true, true, LONTANO);   // fuori dal riquadro dei proietti: non si guarda
    const Corsa di_lato_spenta = gepard(false, true, DI_LATO), di_lato = gepard(true, true, DI_LATO);   // dentro il riquadro, fuori dalla rosa
    const Corsa rosa_spenta = gepard(false, true, ROSA), nella_rosa = gepard(true, true, ROSA);         // 40 m dietro di lui, sulla linea di tiro
    const Corsa sopra_spenta = gepard(false, true, SOPRA), sopra = gepard(true, true, SOPRA);           // 30 m sopra di lui, nella rosa
    MESSAGE("Gepard, colpi sul Prizrak: da solo " << su(solo_spenta, 0) << "; col civile 40 m dietro, regola spenta " << su(rosa_spenta, 0) << ", accesa " << su(nella_rosa, 0) << " e sul civile "
                                               << su(nella_rosa, 2600) << " (controlli colpo–civile " << nella_rosa.controlli << " in " << nella_rosa.passi_civile << " passi); 30 m sopra: sul civile "
                                               << su(sopra, 2600) << "; di lato: " << su(di_lato, 2600) << " sul civile, " << di_lato.controlli << " controlli; lontano: " << lontano.controlli << " controlli");
    // il comportamento contro il solo Prizrak: identico, evento per evento, bit per bit
    CHECK(su(solo_spenta, 0) >= 1);
    CHECK(uguali(solo_spenta, solo_accesa));
    CHECK(solo_accesa.controlli == 0);
    CHECK(uguali(lontano_spenta, lontano));
    CHECK(lontano.controlli == 0);
    CHECK(uguali(di_lato_spenta, di_lato));
    CHECK(di_lato.controlli > 0);
    CHECK(su(di_lato, 2600) == 0);
    // sulla linea di tiro e nella rosa: i colpi che passano il Prizrak prendono lui; quelli sul Prizrak restano gli stessi, agli stessi istanti
    CHECK(su(nella_rosa, 2600) >= 1);
    CHECK(su(sopra, 2600) >= 1);
    CHECK(su(rosa_spenta, 2600) == 0);
    const auto senza_terzo = [](const Corsa& c) {
        Corsa r = c;
        std::erase_if(r.ev, [](const EventoNato& e) { return e.terzo != 0; });
        return r;
    };
    for (const auto* p : {&nella_rosa, &sopra}) {
        Corsa a = senza_terzo(*p), b = senza_terzo(p == &nella_rosa ? rosa_spenta : sopra_spenta);
        a.impronta = b.impronta = 0;   // i proietti tolti dal civile non sono più in volo: l'impronta del motore li conta
        CHECK(uguali(a, b));
    }
    for (const EventoNato& e : nella_rosa.ev)
        if (e.tipo == TipoEventoNato::colpo_proietto && e.terzo != 0) {
            CHECK(e.chi == "Gepard");
            CHECK(e.categoria == CategoriaNato::shorad);
        }
}

namespace {
// Un volo di guerra fredda, di notte (alle 20 il civile non vede il Prizrak e non scansa): un aereo di linea basso a ovest, il primo per numero
// fra quelli livellati sotto i 2500 m sul suolo; il Prizrak gli vola 200 m davanti e 60 m sotto, alla sua velocità (il pilota della prova tiene
// la formazione con la manetta); un Gepard di prova 5 km avanti sulla rotta, avvisato da un colpo a terra vicino (in pace le armi di reparto
// rispondono solo se attaccate: autodifesa). La raffica sale verso il Prizrak, e i colpi che lo passano vanno verso il civile dietro e sopra di
// lui: la linea di tiro. La geometria è stata cercata fra diciotto (scarti di quota, di distanza e del Gepard): questa è quella che tocca
struct NelVolo {
    std::unique_ptr<VoloProva> v;
    int raffiche = 0;
};
NelVolo nel_volo(bool regola) {
    constexpr double SOPRA_M = -60.0, DAVANTI_M = 200.0, GEPARD_M = 5000.0;
    NelVolo r;
    r.v = std::make_unique<VoloProva>(DATI_C);
    VoloProva& v = *r.v;
    RegoleVolo q = v.regole();
    q.guasti_avionica = false;
    q.danni = 2;
    q.canna_100 = regola;
    v.imposta_regole(q);
    v.imposta_sole(290, 20.0, 50.03, 8.57);
    v.imposta_ora(20.0 * 3600.0);
    v.imposta_partenza(50.03, 8.57, 1500.0, 90.0);
    for (int i = 0; i < 30; ++i) v.passo({}, DT_C);
    const BersaglioRadar* scelto = nullptr;
    for (const BersaglioRadar& s : v.bersagli_cielo()) {
        const double h = s.z - v.terreno().quota(s.x, s.y);
        if (s.id >= 1000 && h > 300.0 && h < 2500.0 && std::abs(s.vz) < 4.0 && std::hypot(s.vx, s.vy) > 90.0 && v.calendario_aereo() && !v.calendario_aereo()->a_est(s.x, s.y) &&
            (!scelto || s.id < scelto->id))
            scelto = &s;
    }
    REQUIRE(scelto);
    const BersaglioRadar civ = *scelto;
    const double vo = std::hypot(civ.vx, civ.vy), prua = std::atan2(civ.vx, civ.vy) / G_C;
    const double ax = civ.vx / vo, ay = civ.vy / vo;
    double lat = 0.0, lon = 0.0;
    v.terreno().gradi(civ.x + ax * (DAVANTI_M - 70.0), civ.y + ay * (DAVANTI_M - 70.0), lat, lon);   // 70 m: quanto il civile avanza prima che la partenza valga
    v.imposta_partenza_quota(lat, lon, civ.z + SOPRA_M, prua < 0.0 ? prua + 360.0 : prua, vo * 3.6, 4000.0);
    const double gx = civ.x + ax * GEPARD_M, gy = civ.y + ay * GEPARD_M;
    ArmiNato* n = v.nato_per_prova();
    REQUIRE(n);
    n->aggiungi_pezzo("gepard", gx, gy, "Gepard di prova", prua + 180.0);
    n->colpo_a_terra(v.tempo(), gx + 200.0, gy, v.terreno().quota(gx + 200.0, gy), 50.0);
    for (int i = 0; i < 60 * 90; ++i) {
        ComandiBanco k;
        k.volo.quota = i == 0;
        const BersaglioRadar *io = nullptr, *lui = nullptr;
        for (const BersaglioRadar& b : v.bersagli_cielo()) {
            if (b.id == 1) io = &b;
            if (b.id == civ.id) lui = &b;
        }
        if (io && lui) {
            const double vl = std::max(std::hypot(lui->vx, lui->vy), 1.0), hx = lui->vx / vl, hy = lui->vy / vl;
            const double lungo = (io->x - lui->x) * hx + (io->y - lui->y) * hy, vrel = (io->vx - lui->vx) * hx + (io->vy - lui->vy) * hy;
            k.volo.manetta_analogica = true;
            k.volo.manetta = std::clamp(0.5 - 0.05 * vrel - 0.01 * (lungo - DAVANTI_M), 0.0, 1.0);
        }
        v.passo(k, DT_C);
    }
    for (const FuocoNato& f : v.fuoco_nato()) r.raffiche += f.chi == "Gepard di prova";
    return r;
}
}  // namespace

TEST_CASE("canna 0.100, porta 1 nel volo: la raffica d'un Gepard diretta al Prizrak con un aereo di linea sulla linea di tiro; il nesso; regola spenta, nessun civile") {
    const NelVolo con = nel_volo(true), senza = nel_volo(false);
    MESSAGE("nel volo: raffiche del Gepard " << con.raffiche << " (regola spenta " << senza.raffiche << "); civili colpiti " << con.v->civili_colpiti().size() << " (regola spenta "
                                             << senza.v->civili_colpiti().size() << ")");
    for (const auto& f : con.v->fatti_nato()) MESSAGE("  ", f.second);
    for (const auto& p : con.v->porte_viste()) MESSAGE("  ", p);
    CHECK(con.raffiche >= 1);
    CHECK(senza.raffiche >= 1);
    CHECK(senza.v->civili_colpiti().empty());
    REQUIRE(con.v->civili_colpiti().size() == 1u);
    const CivileColpito& c = con.v->civili_colpiti()[0];
    CHECK(c.da == ChiSpara::difesa_nato);
    CHECK(c.porta == 1);
    CHECK(c.nesso);
    CHECK(c.tiratore == "Gepard di prova");
    // la porta vista nel debriefing, una volta, col nome dello stesso volo (0.100: il volo della coda che è in aria, non l'ultimo del giorno)
    CHECK(std::count_if(con.v->porte_viste().begin(), con.v->porte_viste().end(), [&c](const std::string& p) { return p.find("linea di tiro") != std::string::npos && p.find(c.chi) != std::string::npos; }) == 1);
    // fino al primo colpo sul civile il volo è lo stesso: le prime raffiche, agli stessi istanti
    REQUIRE_FALSE(con.v->fuoco_nato().empty());
    REQUIRE_FALSE(senza.v->fuoco_nato().empty());
    CHECK(con.v->fuoco_nato()[0].t == senza.v->fuoco_nato()[0].t);
    // il giudizio: reagiva a noi; voto non oltre 2 e la nota del comando
    FattiVolo f;
    f.gradino = Gradino::guerra_fredda, f.voto_base = 5;
    f.civili_colpiti = con.v->civili_colpiti();
    const Giudizio g = giudica_volo(f);
    CHECK(g.civile == CasoCivile::reagiva_a_noi);
    CHECK(g.voto <= 2);
    CHECK(g.civile_fallita);
    CHECK_FALSE(g.carriera_chiusa);
    for (const std::string& r : g.righe_civili) MESSAGE(r);
}

TEST_CASE("canna 0.100, il nesso non riconosciuto: la raffica del Patto contro un altro aereo prende un civile; nessuna penalità") {
    // il giudizio da solo, coi fatti d'una raffica contro un intruso (volo_patto.cpp: intruso != 0)
    CivileColpito c;
    c.chi = "PROVA 100", c.arma = "OFZT 23 mm", c.tiratore = "Shilka", c.da = ChiSpara::difesa_patto, c.porta = 1, c.caduto = false, c.nesso = false;
    c.perche = "la raffica era diretta a un altro aereo: nessun nesso con noi";
    FattiVolo f;
    f.gradino = Gradino::crisi, f.voto_base = 5;
    f.civili_colpiti = {c};
    const Giudizio g = giudica_volo(f);
    f.civili_colpiti.clear();
    const Giudizio senza = giudica_volo(f);
    CHECK(g.civile == CasoCivile::senza_nesso);
    CHECK(g.voto == senza.voto);
    CHECK_FALSE(g.civile_fallita);
}

namespace {
// La sortita della prova a lotti del nodo 95 (prove_errore_095.cpp), con le armi a canna contate: raffiche della NATO e del Patto, passi con un
// civile nel riquadro dei proietti, controlli colpo–civile
struct SortitaC {
    bool civile = false;
    int raffiche = 0;
    std::uint64_t passi_civile = 0, controlli = 0;
};
SortitaC sortita_c(int k, Gradino g, double minuti) {
    VoloProva v(DATI_C);
    RegoleVolo r = v.regole();
    r.danni = 1;
    v.imposta_regole(r);
    const auto u = [k](int i) { return caso_errore(0x10A7'7095ull, static_cast<std::uint64_t>(k), static_cast<std::uint64_t>(i), 0); };
    StatoTeatro s;
    s.sortite = k;
    if (g == Gradino::crisi) s.tensione = 1.5;
    v.imposta_stato(s);
    v.gradino(g);
    if (g == Gradino::guerra_fredda) v.armi_ferme(true);
    const int giorno = 1 + static_cast<int>(u(0) * 365.0);
    const double ora = (7.0 + 15.0 * u(1)) * 3600.0;
    const double lat = 50.25 + 0.75 * u(2) + (u(3) - 0.5) * 0.5, lon = 10.0 + 0.9 * u(4) + (u(5) - 0.5) * 0.6;
    v.imposta_ora(ora);
    v.imposta_sole(giorno, ora / 3600.0, lat, lon);
    v.imposta_partenza(lat, lon, 900.0, 360.0 * u(6));
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, DT_C);
    for (int n = 0; n < static_cast<int>(minuti * 3600.0); ++n) v.passo({}, DT_C);
    SortitaC e;
    e.civile = !v.civili_colpiti().empty();
    for (const FuocoNato& f : v.fuoco_nato()) e.raffiche += f.numero == 0;
    if (v.patto())
        for (const FuocoNato& f : v.patto()->armi().fuoco()) e.raffiche += f.numero == 0;
    for (const ArmiNato* a : {v.nato(), v.patto() ? &v.patto()->armi() : nullptr})
        if (a) e.passi_civile += a->passi_civile_canna(), e.controlli += a->controlli_canna();
    return e;
}
}  // namespace

TEST_CASE("canna 0.100, la prova a lotti (U10) con le armi a canna: nessun civile colpito; tante sortite con PRIZRAK_LOTTI_100=da:quante:gradino:minuti") {
    int da = 0, quante = 2, g = 1;
    double minuti = 2.0;
    if (const char* e = std::getenv("PRIZRAK_LOTTI_100")) std::sscanf(e, "%d:%d:%d:%lf", &da, &quante, &g, &minuti);
    int civili = 0, raffiche = 0, con_raffiche = 0;
    std::uint64_t passi = 0, controlli = 0;
    for (int k = da; k < da + quante; ++k) {
        const SortitaC s = sortita_c(k, static_cast<Gradino>(g), minuti);
        civili += s.civile;
        raffiche += s.raffiche;
        con_raffiche += s.raffiche > 0;
        passi += s.passi_civile, controlli += s.controlli;
        if (s.civile || s.raffiche > 0) std::printf("LOTTO100 sortita %d: civile %d, raffiche %d, passi col civile vicino %llu, controlli %llu\n", k, s.civile ? 1 : 0, s.raffiche,
                                                    static_cast<unsigned long long>(s.passi_civile), static_cast<unsigned long long>(s.controlli));
    }
    std::printf("LOTTO100 %d..%d gradino %d minuti %.1f: sortite %d, con un civile colpito %d, sortite con raffiche %d, raffiche %d, passi col civile vicino %llu, controlli %llu\n", da,
                da + quante - 1, g, minuti, quante, civili, con_raffiche, raffiche, static_cast<unsigned long long>(passi), static_cast<unsigned long long>(controlli));
    CHECK(civili == 0);
}

TEST_CASE("canna 0.100: «Porta aperta» del pilota di prova con l'impronta di oggi; la regola spenta per i nastri di prima della 0.100.0") {
    ScenaMissione m(DATI_C, DATI_C + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    CHECK(m.opzioni_gioco().regole.canna_100);
    m.passo(invio_c(), DT_C);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT_C);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.passi() == 28776u);
    CHECK(m.impronta() == 0xE85ECF44DFB52EC6ull);   // dalla 0.98.2; invariata alla 0.100.0
    CHECK(m.missione().esito() == EsitoMissione::parziale);
    CHECK(m.missione().voto() == 3);
    CHECK(m.volo().civili_colpiti().empty());
    std::uint64_t controlli = 0;
    if (m.volo().nato()) controlli += m.volo().nato()->controlli_canna();
    if (m.volo().patto()) controlli += m.volo().patto()->armi().controlli_canna();
    MESSAGE("Porta aperta: controlli colpo–civile " << controlli);
    CHECK(controlli == 0);   // in guerra convenzionale il cielo civile è chiuso
    if (const char* q = std::getenv("PRIZRAK_NASTRO_100")) m.registro().salva(q);
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    for (const char* versione : {"0.100.0", "0.99.0"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI_C, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.canna_100 == (std::string(versione) == "0.100.0"));
    }
}

TEST_CASE("canna 0.100, le istantanee della consegna (PRIZRAK_FOTO_100): il debriefing col civile colpito sulla linea di tiro, e i giorni dopo") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_100");
    if (!cartella) return;
    // il fatto vero, dal volo costruito della prova nel volo (il Gepard, l'aereo di linea sulla linea di tiro), messo nel debriefing di «Porta
    // aperta», dove in guerra convenzionale non ci sono civili in aria. Solo per la fotografia
    const NelVolo con = nel_volo(true);
    REQUIRE(con.v->civili_colpiti().size() == 1u);
    auto m = std::make_unique<ScenaMissione>(DATI_C, DATI_C + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->passo(invio_c(), DT_C);
    PilotaProva pilota;
    bool messo = false;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(pilota.comandi(m->volo(), m->missione()), DT_C);
        if (!messo && i == 60 * 240) {
            messo = true;
            CivileColpito q = con.v->civili_colpiti()[0];
            q.t = m->volo().tempo();
            m->volo().prova_civile_colpito(q);
        }
    }
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    for (const auto& r : m->missione().osservazioni()) MESSAGE("  ", r);
    CHECK(m->missione().voto() <= 2);
    for (const auto& [pagina, nome] : std::vector<std::pair<int, std::string>>{{0, "sommario"}, {5, "prove"}}) {
        m->pagina_debriefing(pagina);
        Tela t;
        m->disegna(t, 1.0, {});
        t.salva_bmp(std::string(cartella) + "/debriefing_canna_" + nome + ".bmp", m->palette());
    }
}

