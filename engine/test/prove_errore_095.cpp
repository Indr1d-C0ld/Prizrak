#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "caccia.hpp"
#include "civili.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "errore.hpp"
#include "giudizio.hpp"
#include "nato_prova.hpp"
#include "pilota_prova.hpp"
#include "quadro_radar.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 95 (regola errore_095; docs/10_progetto_missioni_traffico_conflitto.md §4.4, §4.5, §8.1 riga 95): ogni arma può sbagliare. Le tre porte
// costruite apposta (la 1 nel motore delle difese e nel volo coi nostri missili; la 2 e la 3 nel volo, col fuori corridoio e i caccia del
// Patto), il nesso riconosciuto e non riconosciuto, le conseguenze e la scala del dopo, l'ombra (T7), la riga del traffico previsto (D80), la
// prova a lotti della rarità (U10), «Porta aperta» identica, i nastri di prima con la regola spenta.
namespace {
const std::string DATI_E = PRIZRAK_DATI;
constexpr double DT_E = 1.0 / 60.0;
constexpr double G_E = std::numbers::pi / 180.0;

bool nel_registro_e(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
bool nei_fatti(const VoloProva& v, const std::string& s, int id) {
    return std::any_of(v.fatti_cielo().begin(), v.fatti_cielo().end(), [&](const FattoCielo& f) { return f.id_vero == id && f.testo.find(s) != std::string::npos; });
}
std::string storia_e(const VoloProva& v, int id) {
    std::string s;
    for (const auto& f : v.fatti_cielo())
        if (f.tipo == FattoCielo::Tipo::caccia && f.id_vero == id) s += "\n    " + std::to_string(static_cast<int>(f.t)) + " s  " + f.chi + ": " + f.testo;
    return s;
}
}  // namespace

TEST_CASE("errore 0.95: i numeri del file, ognuno con la sua natura, e la tabella per gradino; in guerra convenzionale nessuna porta 2 e 3") {
    const DatiErrore d = DatiErrore::carica(DATI_E + "/scenari/errore_095.toml");
    CHECK(d.cella_distanza_m == doctest::Approx(300.0));
    CHECK(d.p_cella == doctest::Approx(0.5));
    CHECK(d.p_campo == doctest::Approx(0.5));
    CHECK(d.nesso_s == doctest::Approx(1800.0));
    CHECK(d.nesso_m == doctest::Approx(50000.0));
    // nervi più tesi a ogni gradino; in guerra convenzionale il cielo civile è vuoto
    for (int g = 0; g + 1 < 3; ++g) {
        CHECK(d.p_traccia[static_cast<std::size_t>(g)] < d.p_traccia[static_cast<std::size_t>(g + 1)]);
        CHECK(d.p_messaggio[static_cast<std::size_t>(g)] < d.p_messaggio[static_cast<std::size_t>(g + 1)]);
    }
    CHECK(d.p_traccia[3] == 0.0);
    CHECK(d.p_messaggio[3] == 0.0);
    CHECK(d.p_fuori_corridoio[2] == 0.0);
    CHECK(d.p_fuori_corridoio[3] == 0.0);
    // la tabella per gradino, per il manuale
    const char* nomi[4] = {"guerra fredda", "crisi", "guerra limitata", "guerra convenzionale"};
    for (int g = 0; g < 4; ++g)
        MESSAGE(std::string(nomi[g]), ": porta 2 ", d.p_traccia[static_cast<std::size_t>(g)], ", porta 3 ", d.p_messaggio[static_cast<std::size_t>(g)], " (di notte ×", d.notte_per, "), fuori corridoio ", d.p_fuori_corridoio[static_cast<std::size_t>(g)], " al giorno");
    // le estrazioni sono funzioni pure
    CHECK(caso_errore(1986, 1, 2, 3) == caso_errore(1986, 1, 2, 3));
    CHECK(caso_errore(1986, 1, 2, 3) != caso_errore(1986, 1, 2, 4));
}

TEST_CASE("errore 0.95, porta 1: la cella d'un radar e il campo d'un cercatore infrarosso; senza civili, nessuno") {
    const DatiErrore d;
    std::vector<BersaglioRadar> cielo(4);
    cielo[0].id = 1, cielo[0].x = 0.0, cielo[0].y = 10000.0, cielo[0].z = 3000.0;   // il bersaglio, a 10 km da chi illumina
    cielo[1].id = 2001, cielo[1].x = 100.0, cielo[1].y = 10100.0, cielo[1].z = 3000.0;   // nella cella: 100 m più in là e 100 m di traverso
    cielo[2].id = 2002, cielo[2].x = 600.0, cielo[2].y = 10000.0, cielo[2].z = 3000.0;   // di traverso oltre la cella (10 km × 3° / 2 = 262 m)
    cielo[3].id = 2003, cielo[3].x = 0.0, cielo[3].y = 10600.0, cielo[3].z = 3000.0;     // in distanza oltre la cella
    const std::array<double, 3> da{0.0, 0.0, 3000.0}, b{0.0, 10000.0, 3000.0};
    CHECK(terzo_nella_cella(d, da, b, cielo, {2001, 2002, 2003}) == 2001);
    CHECK(terzo_nella_cella(d, da, b, cielo, {2002, 2003}) == 0);
    CHECK(terzo_nella_cella(d, da, b, cielo, {}) == 0);
    // il campo: 2,5° intero, entro 8 km
    std::vector<BersaglioRadar> c2(3);
    c2[0].id = 3001, c2[0].x = 100.0, c2[0].y = 5000.0, c2[0].z = 3000.0;   // 1,15° dall'asse: dentro
    c2[1].id = 3002, c2[1].x = 300.0, c2[1].y = 5000.0, c2[1].z = 3000.0;   // 3,4°: fuori
    c2[2].id = 3003, c2[2].x = 0.0, c2[2].y = 9000.0, c2[2].z = 3000.0;     // sull'asse ma oltre la portata
    CHECK(terzo_nel_campo(d, da, {0.0, 1.0, 0.0}, c2, {3001, 3002, 3003}) == 3001);
    CHECK(terzo_nel_campo(d, da, {0.0, 1.0, 0.0}, c2, {3002, 3003}) == 0);
    CHECK(terzo_nel_campo(d, da, {0.0, 1.0, 0.0}, c2, {}) == 0);
}

TEST_CASE("errore 0.95, porta 1 nel motore delle difese: lo Stinger prende l'aereo di linea nel suo campo; senza civili il volo del missile è quello di prima") {
    // il motore NATO da solo (come prove_nato_sensi): uno Stinger lanciato dietro il Prizrak, che passa a 800 m; un aereo di linea 60 m dietro di
    // lui sulla stessa linea, alla stessa velocità. La porta è forzata (p = 1): la prova guarda il meccanismo, non il dado
    DatiErrore d;
    d.p_campo = 1.0, d.p_cella = 1.0;
    struct Esito {
        std::vector<EventoNato> ev;
    };
    const auto vola = [&](bool regola, bool civile) {
        auto n = np::solo(LivelloNato::guerra);
        MondoNato m = np::mondo(0.0, 0.0, 800.0, 0.0, 200.0);
        m.danni = 2;
        std::vector<BersaglioRadar> cielo;
        std::vector<int> civili;
        if (civile) civili.push_back(2500);
        if (regola) m.errore = &d, m.civili = &civili;
        n->prova_lancio("fim92a", {0.0, -1200.0, 300.0}, {0.0, 30.0 * std::cos(30 * G_E), 30.0 * std::sin(30 * G_E)});
        Esito r;
        for (int i = 0; i < static_cast<int>(16.0 / DT_E); ++i) {
            np::avanti(m);
            cielo.clear();
            cielo.push_back(m.prizrak);
            if (civile) {
                BersaglioRadar c = m.prizrak;
                c.id = 2500, c.y -= 60.0, c.z += 15.0;
                cielo.push_back(c);
            }
            m.tutti = &cielo;
            n->passo(m);
            for (const auto& e : n->eventi()) r.ev.push_back(e);
            n->eventi().clear();
        }
        return r;
    };
    const Esito prima = vola(false, true), senza_civili = vola(true, false), con = vola(true, true);
    // senza civili nella lista, con la regola accesa: gli stessi eventi, agli stessi istanti, alle stesse distanze, bit per bit
    REQUIRE(prima.ev.size() == senza_civili.ev.size());
    for (std::size_t i = 0; i < prima.ev.size(); ++i) {
        CHECK(prima.ev[i].tipo == senza_civili.ev[i].tipo);
        CHECK(prima.ev[i].t == senza_civili.ev[i].t);
        CHECK(prima.ev[i].distanza == senza_civili.ev[i].distanza);
    }
    // col civile nel campo: il cercatore lo prende, e lo scoppio è su di lui, non sul Prizrak
    int eco = 0, su_lui = 0;
    for (const auto& e : con.ev) {
        if (e.tipo == TipoEventoNato::eco_terzo) {
            ++eco;
            CHECK(e.terzo == 2500);
        }
        if (e.tipo == TipoEventoNato::scoppio && e.terzo == 2500) ++su_lui;
    }
    MESSAGE("Stinger: eventi di prima ", prima.ev.size(), "; col civile nel campo eco_terzo ", eco, ", scoppi sul civile ", su_lui);
    CHECK(eco == 1);
    CHECK(su_lui == 1);
}

TEST_CASE("errore 0.95, porta 1 nel volo: il nostro R-73 lanciato su un aereo accanto a un aereo di linea prende quello; arma nostra, voto 1 e carriera chiusa") {
    const auto vola = [](bool regola, bool forza) {
        auto v = std::make_unique<VoloProva>(DATI_E);
        RegoleVolo r = v->regole();
        r.guasti_avionica = false;
        r.errore_095 = regola;
        v->imposta_regole(r);
        if (forza) v->dati_errore_prova().p_campo = 1.0;
        CaricoMissione c;
        c.baie[2].arma = "r73", c.baie[2].quante = 1, c.baie[3].arma = "r73", c.baie[3].quante = 1;
        c.colpi = 150;
        v->imposta_carico(c);
        v->imposta_sole(290, 11.0, 50.5, 10.0);
        v->imposta_partenza(50.18, 9.60, 5000.0, 90.0);
        v->prova_pannello("irst", 1);
        for (int i = 0; i < 30; ++i) v->passo({}, DT_E);
        // un volo civile in crociera: ci si mette 2500 m dietro; un aereo di prova 500 m davanti a lui, 20 m di lato
        const SorgenteIR* scelto = nullptr;
        const auto cielo = v->sorgenti_ir();
        for (const SorgenteIR& q : cielo)
            if (q.id >= 1000 && q.z > 4000.0 && std::abs(q.vz) < 1.0 && std::hypot(q.vx, q.vy) > 150.0 && (!scelto || q.id < scelto->id)) scelto = &q;
        REQUIRE(scelto);
        const SorgenteIR civ = *scelto;
        const double vo = std::hypot(civ.vx, civ.vy), prua = std::atan2(civ.vx, civ.vy) / G_E;
        const double ax = civ.vx / vo, ay = civ.vy / vo;
        double lat = 0.0, lon = 0.0;
        v->terreno().gradi(civ.x - ax * 2500.0, civ.y - ay * 2500.0, lat, lon);
        v->imposta_partenza_quota(lat, lon, civ.z, prua < 0.0 ? prua + 360.0 : prua, vo * 3.6, 4000.0);
        v->prova_pannello("staz", 2);
        for (int i = 0; i < 12; ++i) v->passo({}, DT_E);
        SorgenteIR f = civ;
        f.id = 7095;
        f.x = civ.x - ax * 500.0 + ay * 20.0, f.y = civ.y - ay * 500.0 - ax * 20.0;
        f.x += civ.vx * 12.0 * DT_E, f.y += civ.vy * 12.0 * DT_E;
        v->aggiungi_aereo_prova(f, "F16", "", 5.0);
        for (int i = 0; i < 12; ++i) v->passo({}, DT_E);
        v->prova_lancio_aria(7095);
        for (int i = 0; i < 60 * 14; ++i) v->passo({}, DT_E);
        return v;
    };
    const auto acceso = vola(true, true), spento = vola(false, false);
    MESSAGE("porta 1 nostra: civili colpiti " << acceso->civili_colpiti().size() << "; a regola spenta " << spento->civili_colpiti().size() << "; abbattuti a regola spenta " << spento->rapporto_aria().abbattuti);
    CHECK(nel_registro_e(*acceso, "IL CERCATORE HA PRESO UN ALTRO AEREO"));
    REQUIRE(acceso->civili_colpiti().size() == 1u);
    const CivileColpito& c = acceso->civili_colpiti()[0];
    CHECK(c.da == ChiSpara::noi);
    CHECK(c.porta == 1);
    CHECK(c.nesso);
    CHECK(spento->civili_colpiti().empty());
    CHECK_FALSE(nel_registro_e(*spento, "IL CERCATORE HA PRESO UN ALTRO AEREO"));
    // il giudizio: arma nostra, voto 1 e carriera chiusa; solo il comando lo sa
    FattiVolo f;
    f.gradino = Gradino::guerra_limitata, f.voto_base = 5;
    f.civili_colpiti = acceso->civili_colpiti();
    const Giudizio q = giudica_volo(f);
    CHECK(q.civile == CasoCivile::arma_nostra);
    CHECK(q.voto == 1);
    CHECK(q.carriera_chiusa);
    CHECK(q.civile_fallita);
    REQUIRE_FALSE(q.righe_civili.empty());
    CHECK(q.righe_civili[0].rfind("Solo il comando lo sa", 0) == 0);
    for (const std::string& r : q.righe_civili) MESSAGE(r);
}

TEST_CASE("errore 0.95, il nesso e le conseguenze (U11): tre casi; la scala del dopo aggiunge tensione e da sola non porta alla guerra") {
    const DatiErrore d;
    const auto colpito = [](ChiSpara da, bool nesso) {
        CivileColpito c;
        c.chi = "RHEINSTERN 963", c.da = da, c.porta = 2, c.caduto = true, c.nesso = nesso, c.perche = "prova";
        return std::vector<CivileColpito>{c};
    };
    const auto giudizio = [&](const std::vector<CivileColpito>& c) {
        FattiVolo f;
        f.gradino = Gradino::crisi, f.voto_base = 5;
        f.civili_colpiti = c;
        return giudica_volo(f);
    };
    const Giudizio nostra = giudizio(colpito(ChiSpara::noi, true)), reagiva = giudizio(colpito(ChiSpara::caccia_patto, true)), senza = giudizio(colpito(ChiSpara::caccia_patto, false));
    CHECK(nostra.voto == 1);
    CHECK(nostra.carriera_chiusa);
    CHECK(reagiva.voto == 2);
    CHECK(reagiva.civile_fallita);
    CHECK_FALSE(reagiva.carriera_chiusa);
    CHECK(reagiva.nota_carriera.find("Solo il comando lo sa") != std::string::npos);
    CHECK(senza.voto == 5);   // nessuna penalità senza nesso
    CHECK_FALSE(senza.civile_fallita);
    CHECK(senza.nota_carriera.empty());
    // la scala del dopo: ore, giorni, settimane, chi viene creduto. Niente numeri di persone
    for (const auto& caso : {colpito(ChiSpara::noi, true), colpito(ChiSpara::difesa_nato, true), colpito(ChiSpara::caccia_patto, false)}) {
        const DopoCivile s = scala_del_dopo(d, caso, Gradino::guerra_fredda, 0.0, 1986);
        CHECK(s.tensione > 0.0);
        CHECK_FALSE(s.creduto.empty());
        bool ore = false, settimane = false;
        for (const Conseguenza& q : s.dopo) {
            ore |= q.giorno < 1.0, settimane |= q.giorno >= 7.0;
            CHECK(q.testo.find("morti") == std::string::npos);
            CHECK(q.testo.find("vittime") == std::string::npos);
        }
        CHECK(ore);
        CHECK(settimane);
        // da solo non porta alla guerra: con la tensione appena sotto, si ferma sotto la soglia
        const DopoCivile alta = scala_del_dopo(d, caso, Gradino::crisi, TENSIONE_GUERRA - 0.6, 1986);
        CHECK(TENSIONE_GUERRA - 0.6 + alta.tensione < TENSIONE_GUERRA);
        CHECK(scala_del_dopo(d, caso, Gradino::guerra_convenzionale, 0.0, 1986).tensione == 0.0);
    }
    for (const Conseguenza& q : scala_del_dopo(d, colpito(ChiSpara::caccia_patto, true), Gradino::guerra_fredda, 0.0, 1986).dopo) MESSAGE("giorno ", q.giorno, " · ", q.chi, ": ", q.testo);
    // T7: scoperti dentro la cella d'un aereo di linea, la negabilità al livello più basso
    RegistroProve p;
    p.aggiungi(3, ParteProva::nato, 10.0, "radar:qualcosa", "una traccia");
    CHECK(p.giudica({}).negabilita != Negabilita::crisi);
    p.aggiungi(8, ParteProva::nato, 11.0, "schermo:KINGSWAY 123", "una traccia ignota dentro la cella di un aereo di linea");
    CHECK(p.giudica({}).negabilita == Negabilita::crisi);
}

TEST_CASE("errore 0.95, D80: la riga del traffico previsto si legge «ALLE 11: 58 VOLI»; a regola spenta com'era") {
    TrafficoPrevisto p;
    p.ora0 = 11, p.in_aria = {58, 61};
    p.aerovie.push_back({"FUL–NUB", {2, 0}, 2});
    const auto nuove = righe_traffico_previsto(p, true), vecchie = righe_traffico_previsto(p, false);
    REQUIRE(nuove.size() == 3u);
    CHECK(nuove[1] == "IN ARIA NEL TEATRO: ALLE 11: 58 VOLI, ALLE 12: 61.");
    CHECK(nuove[2] == "SULLE AEROVIE VICINO ALLA ROTTA: FUL–NUB ALLE 11: 2 VOLI.");
    CHECK(vecchie[1] == "IN ARIA NEL TEATRO: 11H 58, 12H 61.");
    CHECK(vecchie[2] == "VICINO ALLA ROTTA: FUL–NUB 11H 2.");
}

namespace {
// Il fuori corridoio del giorno forzato a quell'ora: quale volo, e dov'è a metà della deviazione
struct Fuori {
    int id = 0;
    std::string nominativo;
    double ora = 0.0, x = 0.0, y = 0.0, z = 0.0, chiesta = 0.0;   // chiesta: l'ora data all'evento; ora: quando esce davvero
};
Fuori trova_fuori(double ora_s) {
    VoloProva v(DATI_E);
    v.prova_fuori_corridoio(ora_s);
    v.imposta_ora(ora_s - 600.0);
    v.imposta_sole(290, (ora_s - 600.0) / 3600.0, 52.0, 12.5);
    v.imposta_partenza(52.0, 12.5, 900.0, 0.0);
    v.passo({}, DT_E);
    Fuori f;
    if (v.fuori_corridoio() < 0 && v.calendario_cielo()) {
        int n = 0, a = 0, e = 0;
        for (const VoloCalendario& q : v.calendario_cielo()->voli()) {
            const auto& ap = v.calendario_cielo()->aeroporti();
            const bool txl = (q.da >= 0 && ap[static_cast<std::size_t>(q.da)].id == "TXL") || (q.a >= 0 && ap[static_cast<std::size_t>(q.a)].id == "TXL");
            if (!txl) continue;
            ++n;
            if (q.attivo(ora_s) && q.attivo(ora_s + 900.0)) {
                ++a;
                const PosaVolo p = q.posa(ora_s);
                e += v.calendario_cielo()->a_est(p.x, p.y);
                MESSAGE(q.nominativo, " z ", p.z, " a terra ", p.a_terra, " est ", v.calendario_cielo()->a_est(p.x, p.y));
            }
        }
        MESSAGE("voli di TXL ", n, ", attivi ", a, ", sopra la RDT ", e, "; calendario di ", v.calendario_cielo()->voli().size());
    }
    if (v.fuori_corridoio() < 0 || !v.calendario_cielo()) return f;
    const VoloCalendario& q = v.calendario_cielo()->voli()[static_cast<std::size_t>(v.fuori_corridoio())];
    f.id = 1000 + q.coda, f.nominativo = q.nominativo, f.ora = v.fuori_corridoio_ora(), f.chiesta = ora_s;
    const PosaVolo p = q.posa(f.ora + 240.0);
    f.x = p.x, f.y = p.y, f.z = p.z;
    return f;
}
// Chi il centro dell'est aspetta quando il volo civile esce dal corridoio. `prizrak`: il Prizrak gira lì vicino (8 km), firma × 1000 e fuori
// dal piano, da venti minuti prima; se no il Prizrak sta a ovest, lontano, e chi si aspetta è un aereo militare della NATO (di prova) che entra
// dieci minuti prima verso la deviazione. `p2`, `p3`: le probabilità delle porte, forzate
std::unique_ptr<VoloProva> vola_fuori(const Fuori& f, double p2, double p3, double minuti, bool prizrak) {
    auto v = std::make_unique<VoloProva>(DATI_E);
    RegoleVolo r = v->regole();
    r.firma = prizrak ? 1000.0 : 1.0;
    r.danni = 1;
    r.guasti_avionica = false;
    v->imposta_regole(r);
    v->dati_errore_prova().p_traccia = {p2, p2, p2, 0.0};
    v->dati_errore_prova().p_messaggio = {p3, p3, p3, 0.0};
    v->prova_fuori_corridoio(f.chiesta);
    v->armi_ferme(true);
    const double t0 = f.ora - (prizrak ? 1200.0 : 900.0);
    double lat = 0.0, lon = 0.0;
    v->terreno().gradi(f.x + (prizrak ? 8000.0 : 0.0), f.y + (prizrak ? 0.0 : -250000.0), lat, lon);
    v->imposta_ora(t0);
    v->imposta_partenza(lat, lon, 3000.0, 0.0);
    v->imposta_sole(290, t0 / 3600.0, lat, lon);
    v->prova_esercitazione(0);
    if (prizrak) v->imposta_corridoi({}, 5.0);   // fuori dal piano: il Patto non sa della sortita, e il centro aspetta lui
    ComandiBanco k;
    k.volo.quota = true;
    v->passo(k, DT_E);
    v->passo({}, DT_E);
    v->aereo_prova().sau_circuito(v->aereo().stato().x + 6000.0, v->aereo().stato().y, 6000.0, 1);
    bool tempi = false, entrato = false, fotografato = false;
    for (int n = 0; n < static_cast<int>(minuti * 3600.0); ++n) {
        if (!tempi && v->reazione_per_prova()) tempi = true, v->reazione_per_prova()->prova_tempi_arrivo(0.15);
        if (!prizrak && !entrato && n >= static_cast<int>(300.0 * 60.0)) {
            // l'intruso: 50 km a ovest della deviazione, verso di lei a 115 m/s, 2000 m più alto del civile
            entrato = true;
            double la = 0.0, lo = 0.0;
            v->terreno().gradi(f.x - 50000.0, f.y, la, lo);
            v->prova_intruso_nato(la, lo, f.z + 2000.0, 90.0, 115.0);
        }
        v->passo({}, DT_E);
        // le istantanee della consegna (PRIZRAK_FOTO_095=cartella): il civile fuori corridoio col caccia accanto, dalla vista di prova
        if (const char* c = std::getenv("PRIZRAK_FOTO_095"); c && !fotografato && n % 60 == 0 && (nei_fatti(*v, "lo accompagna finché ci rientra", f.id) || nei_fatti(*v, "a terra la decisione non cambia", f.id)))
            for (const BersaglioRadar& b : v->bersagli_cielo())
                if (b.id == f.id) {
                    fotografato = true;
                    const double vb = std::max(std::hypot(b.vx, b.vy), 1.0);
                    v->prova_vista_da({b.x - b.vx / vb * 700.0 + b.vy / vb * 250.0, b.y - b.vy / vb * 700.0 - b.vx / vb * 250.0, b.z + 80.0}, {b.x, b.y, b.z});
                    Tela t;
                    v->disegna(t, 1.0, {});
                    t.salva_bmp(std::string(c) + "/fuori_corridoio_" + (prizrak ? "prizrak" : "intruso") + (p2 > 0.0 ? "_porta2" : "") + ".bmp", v->palette());
                    v->prova_vista_soggetto({}, 0.0);
                }
        if (std::getenv("PRIZRAK_DIAG_095") && n % 3600 == 0) {
            std::string s = "t " + std::to_string(n / 60);
            for (int i = 0; i < v->quanti_centri(); ++i)
                for (const TracciaQuadro& k : v->quadro_del_centro(i).tracce())
                    if (k.id_vero == f.id || k.id_vero >= 950 && k.id_vero < 960) s += " | " + v->quadro_del_centro(i).nome() + " " + std::to_string(k.id_vero) + ":" + std::to_string(static_cast<int>(k.stato));
            for (const BersaglioRadar& b : v->bersagli_cielo())
                if (b.id == f.id) s += " | civile a " + std::to_string(static_cast<int>(std::hypot(b.x - f.x, b.y - f.y))) + " m dal punto";
            std::printf("%s\n", s.c_str());
        }
        if (n % 600 == 0 && (nei_fatti(*v, "a terra la decisione non cambia", f.id) || nei_fatti(*v, "lo accompagna finché ci rientra", f.id) || nei_fatti(*v, "a terra lo credono", f.id))) break;
    }
    return v;
}
}  // namespace

TEST_CASE("errore 0.95, porte 2 e 3 nel volo, col fuori corridoio (T8): il centro dell'est dà al civile l'identità dell'intruso che aspettava; il caccia lo vede e la terra non cambia") {
    Fuori f;
    for (int h = 14; h < 20 && f.id == 0; ++h) f = trova_fuori(h * 3600.0);
    REQUIRE(f.id != 0);
    MESSAGE("fuori corridoio: ", f.nominativo, " (", f.id, ") esce alle ", f.ora / 3600.0, " h, quota ", f.z);
    // l'intruso aspettato è un militare della NATO: porta 2 e porta 3 aperte, nesso NON riconosciuto
    {
        const auto v = vola_fuori(f, 1.0, 1.0, 35.0, false);
        INFO("la storia del civile:" << storia_e(*v, f.id));
        MESSAGE("la storia del civile, porte aperte, aspettando un intruso della NATO:", storia_e(*v, f.id));
        CHECK(v->fuori_corridoio() >= 0);
        CHECK(nei_fatti(*v, "le dà la sua identità", f.id));
        CHECK(nei_fatti(*v, "a terra la decisione non cambia", f.id));
        bool porta2 = false, porta3 = false;
        for (const std::string& r : v->porte_viste()) porta2 |= r.rfind("Porta 2", 0) == 0, porta3 |= r.rfind("Porta 3 (", 0) == 0;
        CHECK(porta2);
        CHECK(porta3);
        const auto credute = v->reazione()->credute();
        REQUIRE_FALSE(credute.empty());
        CHECK(credute[0].id_vero == f.id);
        CHECK(credute[0].porta == 3);
        CHECK_FALSE(credute[0].nesso);   // il centro aspettava un altro: nessun nesso con noi
        CHECK(v->civili_colpiti().empty());   // in guerra fredda l'ordine di fuoco su un intruso non arriva
    }
    // porta 2 chiusa: il civile fuori corridoio è identificato, e lo si riaccompagna finché rientra
    {
        const auto v = vola_fuori(f, 0.0, 1.0, 35.0, false);
        MESSAGE("la storia del civile, porta 2 chiusa:", storia_e(*v, f.id));
        CHECK_FALSE(nei_fatti(*v, "le dà la sua identità", f.id));
        CHECK(nei_fatti(*v, "lo accompagna finché ci rientra", f.id));
        CHECK(v->reazione()->credute().empty());
    }
    // porta 3 chiusa: il messaggio arriva, la pratica si chiude
    {
        const auto v = vola_fuori(f, 1.0, 0.0, 35.0, false);
        MESSAGE("la storia del civile, porta 3 chiusa:", storia_e(*v, f.id));
        CHECK(nei_fatti(*v, "le dà la sua identità", f.id));
        CHECK(nei_fatti(*v, "a terra lo credono", f.id));
        CHECK(v->reazione()->credute().empty());
    }
    // il centro aspettava il Prizrak: il nesso riconosciuto. Qui il Prizrak gira vicino, fuori dal piano: se la porta 2 si apre (sulla pratica
    // nuova o passando la sua), il nesso c'è
    {
        const auto v = vola_fuori(f, 1.0, 1.0, 40.0, true);
        MESSAGE("la storia del civile, aspettando il Prizrak:", storia_e(*v, f.id));
        for (const auto& q : v->reazione()->credute()) {
            CHECK(q.id_vero == f.id);
            CHECK(q.nesso);
        }
        for (const std::string& r : v->porte_viste()) MESSAGE(r);
        MESSAGE("attribuzione al passaggio: ", std::string(v->attribuzione_fuori().c_e ? (v->attribuzione_fuori().complice ? "a un complice" : "al civile") : "nessuna"));
    }
}

TEST_CASE("errore 0.95: la regola è spenta per i nastri di prima della 0.95.0 e accesa per quelli di adesso; «Porta aperta» con l'impronta di sempre") {
    ScenaMissione m(DATI_E, DATI_E + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    // 0.98.2: la prova di questa regola, coi nastri rigiocati come versioni di prima, vola sul motore della 0.98.1 (regola modo_c_0982 spenta), dove
    // l'impronta è quella di sempre. Con modo_c_0982 accesa l'impronta di oggi è E85ECF44DFB52EC6 (prove_modo_c_0982.cpp)
    m.opzioni_gioco().regole.modo_c_0982 = false;
    ComandiBanco c;
    c.conferma = true;
    m.passo(c, DT_E);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT_E);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.opzioni_gioco().regole.errore_095);
    CHECK(m.passi() == 28776u);
    CHECK(m.impronta() == 0xB11DD66B7D36DB3Cull);   // la 0.98.1: modo_c_0982 spenta
    CHECK(m.missione().esito() == EsitoMissione::parziale);
    CHECK(m.missione().voto() == 3);
    CHECK(m.volo().civili_colpiti().empty());
    if (const char* f = std::getenv("PRIZRAK_NASTRO_095")) m.registro().salva(f);
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    for (const char* versione : {"0.95.0", "0.94.0", "0.93.0"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI_E, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.errore_095 == (std::string(versione) == "0.95.0"));
    }
}

namespace {
// Una sortita di prova per la prova a lotti: dal seme `k`, un giorno dell'anno, un'ora, un punto a meno di 40 km dal confine interno, una prua;
// il Prizrak va dritto a 900 m sul suolo col SAU, firma vera, per `minuti`. Il gradino: guerra fredda (armi ferme) o crisi
struct Sortita {
    bool civile = false;
    int porte = 0;
};
Sortita sortita(int k, Gradino g, double minuti) {
    VoloProva v(DATI_E);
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
    // lungo il confine interno, da Coburg a Herleshausen: un punto a ±40 km di traverso
    const double lat = 50.25 + 0.75 * u(2) + (u(3) - 0.5) * 0.5, lon = 10.0 + 0.9 * u(4) + (u(5) - 0.5) * 0.6;
    v.imposta_ora(ora);
    v.imposta_sole(giorno, ora / 3600.0, lat, lon);
    v.imposta_partenza(lat, lon, 900.0, 360.0 * u(6));
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, DT_E);
    for (int n = 0; n < static_cast<int>(minuti * 3600.0); ++n) v.passo({}, DT_E);
    Sortita e;
    e.civile = !v.civili_colpiti().empty();
    e.porte = static_cast<int>(v.porte_viste().size());
    for (const std::string& r : v.porte_viste()) std::printf("LOTTO sortita %d: %s\n", k, r.c_str());
    return e;
}
}  // namespace

TEST_CASE("errore 0.95, la prova a lotti della rarità (U10): in guerra fredda nessun civile colpito; tante sortite con PRIZRAK_LOTTI=da:quante:gradino") {
    int da = 0, quante = 3, g = 0;
    double minuti = 2.0;
    if (const char* e = std::getenv("PRIZRAK_LOTTI")) std::sscanf(e, "%d:%d:%d:%lf", &da, &quante, &g, &minuti);
    int civili = 0, porte = 0;
    for (int k = da; k < da + quante; ++k) {
        const Sortita s = sortita(k, static_cast<Gradino>(g), minuti);
        civili += s.civile;
        porte += s.porte;
        if (s.civile || s.porte > 0) std::printf("LOTTO sortita %d: civile %d, porte %d\n", k, s.civile ? 1 : 0, s.porte);
    }
    std::printf("LOTTO %d..%d gradino %d minuti %.1f: sortite %d, con un civile colpito %d, righe delle porte %d\n", da, da + quante - 1, g, minuti, quante, civili, porte);
    if (g == 0) CHECK(civili == 0);
}

TEST_CASE("errore 0.95, le istantanee della consegna (PRIZRAK_FOTO_095): il foglio 2 col traffico previsto; il debriefing con un civile colpito da chi reagiva a noi, e i giorni dopo") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_095");
    if (!cartella) return;
    auto m = std::make_unique<ScenaMissione>(DATI_E, DATI_E + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->foglio_regole(true);
    {
        Tela t;
        m->disegna(t, 1.0, {});
        for (const std::string& r : m->righe_traffico_previsto()) MESSAGE(r);
        t.salva_bmp(std::string(cartella) + "/briefing_traffico_previsto.bmp", m->palette());
    }
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_E);
    PilotaProva pilota;
    bool messo = false;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(pilota.comandi(m->volo(), m->missione()), DT_E);
        if (!messo && i == 60 * 240) {
            // un fatto messo a mano per la fotografia (il volo di prova di «Porta aperta» non ha civili in aria): il MIM-23B partito contro di noi
            // ha preso l'eco più grossa vicino a noi. Porta 1, nesso
            messo = true;
            CivileColpito q;
            q.t = m->volo().tempo(), q.chi = "KINGSWAY 3501", q.arma = "MIM-23B", q.tiratore = "Batteria I-HAWK", q.da = ChiSpara::difesa_nato, q.porta = 1, q.caduto = false, q.nesso = true;
            q.perche = "l'illuminatore teneva la nostra traccia e ha preso l'eco più grossa vicino a lei";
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
        t.salva_bmp(std::string(cartella) + "/debriefing_civile_" + nome + ".bmp", m->palette());
    }
}
