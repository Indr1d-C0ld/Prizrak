#include <cmath>
#include <memory>

#include "controllore.hpp"
#include "doctest.h"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "quadro_radar.hpp"
#include "regole.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
const Terreno& terreno() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}
DatiRadar dati_prova() {
    DatiRadar d;
    d.nome = "prova";
    d.f_ghz = 3.0;
    d.r_rif_km = 400.0, d.sigma_rif = 5.0;
    d.giri_min = 6.0, d.el_min = -5.0, d.el_max = 60.0, d.fascio_az = 1.1, d.h_antenna = 3000.0;
    d.v_min = 15.0;
    d.risoluzione_m = 1000.0, d.ssr_km = 300.0;
    return d;
}
BersaglioRadar in_volo(int id, double x, double y, double z, const FirmaRadar* f, int codice = -1) {
    BersaglioRadar b;
    b.id = id;
    b.x = x, b.y = y, b.z = z;
    b.vx = 200.0, b.vy = 200.0;
    b.firma = f;
    b.codice = codice;
    return b;
}
const FirmaRadar B737 = FirmaRadar::costante(15.0);
// un'ora di una scena: una traccia ignota che dura e chi la guarda. Dà i secondi prima che ci faccia caso, −1 se non è successo
double finche_nota(int traffico, std::uint64_t seme, bool veloce) {
    Radar r(dati_prova(), 77, 0.0, -100000.0, 300.0);
    const std::vector<const Radar*> radar{&r};
    QuadroRadar q("ACC", false, seme);
    Controllore c("ACC", false, seme);
    BersaglioRadar muto = in_volo(1, 0.0, 0.0, 6000.0, &B737);
    if (!veloce) muto.vx = muto.vy = 40.0;
    std::vector<BersaglioRadar> altri;
    const std::string nome = "LH 1";
    std::vector<PianoDepositato> piani;
    for (int i = 0; i < traffico; ++i) {
        altri.push_back(in_volo(1000 + i, 15000.0 + 3000.0 * i, 10000.0 * (i % 5), 9000.0, &B737, 2000 + i));
        piani.push_back({2000 + i, &nome, altri.back().x, altri.back().y});
    }
    double t = 0.0;
    for (int s = 0; s < 1800; ++s) {
        muto.x += muto.vx, muto.y += muto.vy;
        std::vector<BersaglioRadar> cielo{muto};
        for (auto& a : altri) {
            a.x += a.vx, a.y += a.vy;
            cielo.push_back(a);
        }
        for (std::size_t i = 0; i < piani.size(); ++i) piani[i].x = altri[i].x, piani[i].y = altri[i].y;
        double tr = t;
        for (const double fine = t + 1.0; tr < fine; tr += 1.0 / 60.0) r.passo(tr, 1.0 / 60.0, cielo, B737, terreno(), 1986);
        t += 1.0;
        q.aggiorna(t, radar, piani);
        c.passo(t, 1.0, q, true);
        if (c.notate() > 0) return t;
    }
    return -1.0;
}
double media_nota(int traffico, bool veloce) {
    double somma = 0.0;
    int n = 0;
    for (std::uint64_t s = 1; s <= 30; ++s) {
        const double a = finche_nota(traffico, s, veloce);
        somma += a < 0.0 ? 1800.0 : a;
        ++n;
    }
    return somma / n;
}
}  // namespace

TEST_CASE("controllore: prima di tre battute non ci fa caso; col settore carico ci mette di più; su un jet che taglia le rotte subito") {
    const double scarico = media_nota(0, false), carico = media_nota(20, false);
    MESSAGE("in media ci fa caso dopo ", scarico, " s con il settore scarico, ", carico, " s con il settore carico");
    CHECK(scarico > 35.0 + 20.0);
    CHECK(carico > scarico * 1.5);
    const double jet = media_nota(20, true);
    MESSAGE("se è un jet che taglia le rotte: ", jet, " s");
    CHECK(jet < carico);
    // è deterministico
    CHECK(finche_nota(5, 3, false) == finche_nota(5, 3, false));
}

TEST_CASE("controllore: chi gli viene incontro a volte lo avvisa e lo sposta; il volo torna sul piano e arriva dopo") {
    auto c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    c.genera(290, 1986);
    VoloCalendario v;
    for (const auto& k : c.voli())
        if (k.oggi && k.t_arrivo - k.t_partenza > 3000.0 && k.t_partenza > 3600.0) {
            v = k;
            break;
        }
    REQUIRE(v.t_arrivo > 0.0);
    const VoloCalendario prima = v;
    const double t = 0.5 * (v.t_partenza + v.t_arrivo);
    const PosaVolo p0 = v.posa(t);
    REQUIRE(v.devia(t, 30.0, 180.0));
    CAPTURE(v.nominativo);
    CHECK(v.t_arrivo > prima.t_arrivo);
    CHECK(v.t_arrivo - prima.t_arrivo < 120.0);
    for (std::size_t i = 1; i < v.punti.size(); ++i) CHECK(v.punti[i].t >= v.punti[i - 1].t);
    // subito uguale, poi fuori, poi di nuovo sul piano
    CHECK(std::hypot(v.posa(t).x - p0.x, v.posa(t).y - p0.y) < 1.0);
    const PosaVolo fuori = v.posa(t + 180.0), piano = prima.posa(t + 180.0);
    CHECK(std::hypot(fuori.x - piano.x, fuori.y - piano.y) > 5000.0);
    const double dopo = v.t_arrivo - prima.t_arrivo;
    const PosaVolo a = v.posa(t + 400.0 + dopo), b = prima.posa(t + 400.0);
    CHECK(std::hypot(a.x - b.x, a.y - b.y) < 100.0);
    CHECK(v.posa(v.t_arrivo).z == doctest::Approx(prima.posa(prima.t_arrivo).z));
    // ma non quando sta per arrivare
    VoloCalendario tardi = prima;
    CHECK_FALSE(tardi.devia(prima.t_arrivo - 200.0, 30.0, 180.0));
}

TEST_CASE("falsi allarmi: nascono, fanno traccia, finiscono, e dietro non c'è nessuno") {
    DatiRadar d = dati_prova();
    d.falsi_per_ora = 200.0;
    Radar r(d, 77, 0.0, -100000.0, 300.0);
    r.falsi(true);
    const BersaglioRadar nessuno = in_volo(1, 900000.0, 900000.0, 9000.0, &B737);
    int con_traccia = 0;
    double t = 0.0;
    std::vector<TracciaRadar> v;
    for (int m = 0; m < 30; ++m) {
        for (const double fine = t + 60.0; t < fine; t += 1.0 / 60.0) r.passo(t, 1.0 / 60.0, {nessuno}, B737, terreno(), 1986);
        v.clear();
        r.tracce(v);
        for (const auto& k : v) {
            CHECK(k.id < 0);
            CHECK(k.codice == -1);
        }
        if (!v.empty()) {
            ++con_traccia;
            CHECK(r.traccia_senza_risposta());
            CHECK(r.senza_risposta_vicina() < 0);
        }
    }
    MESSAGE("minuti con almeno un eco falso in traccia: ", con_traccia, " su 30");
    CHECK(con_traccia > 5);
    // spenti, niente
    Radar s(d, 77, 0.0, -100000.0, 300.0);
    double t2 = 0.0;
    for (; t2 < 600.0; t2 += 1.0 / 60.0) s.passo(t2, 1.0 / 60.0, {nessuno}, B737, terreno(), 1986);
    CHECK_FALSE(s.traccia_senza_risposta());
}

TEST_CASE("scambi di traccia: chi non risponde finisce sotto un volo vicino, e si riapre; due etichette si scambiano e tornano") {
    Radar r(dati_prova(), 77, 0.0, -100000.0, 300.0);
    const std::vector<const Radar*> radar{&r};
    QuadroRadar q("CRC", false, 1986);
    const std::string n1 = "LH 1", n2 = "LH 2";
    // Due piani vicini fra loro e un muto che li affianca, oltre la cella del radar ma dentro quella del centro: 1200 m
    BersaglioRadar a = in_volo(1000, 0.0, 0.0, 9000.0, &B737, 2001), b = in_volo(1001, 400.0, 0.0, 9000.0, &B737, 2002), m = in_volo(1, 1300.0, 0.0, 6000.0, &B737);
    double t = 0.0;
    for (int s = 0; s < 1200; ++s) {
        a.x += 200.0, a.y += 200.0, b.x += 200.0, b.y += 200.0, m.x += 200.0, m.y += 200.0;
        double tr = t;
        for (const double fine = t + 1.0; tr < fine; tr += 1.0 / 60.0) r.passo(tr, 1.0 / 60.0, {m, a, b}, B737, terreno(), 1986);
        t += 1.0;
        q.aggiorna(t, radar, {{2001, &n1, a.x, a.y}, {2002, &n2, b.x, b.y}});
    }
    MESSAGE("in 20 minuti: ", q.fusioni(), " fusioni, ", q.scambi(), " scambi");
    CHECK(q.fusioni() > 0);
    CHECK(q.scambi() > 0);
    // alla fine ogni etichetta è sul suo codice, salvo uno scambio degli ultimi 60 s
    for (const auto& k : q.tracce())
        if (k.codice >= 0 && k.t_ricontrolla < 0.0 && !k.nominativo.empty()) CHECK(k.nominativo == (k.codice == 2001 ? n1 : n2));
}

TEST_CASE("transponder: un guasto annunciato non è un problema per la difesa, ha un nome per posizione; l'est non sente gli occidentali") {
    auto c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    c.genera(290, 1986);
    int guasti = 0, totale = 0;
    for (const auto& v : c.voli())
        if (v.oggi) ++totale, guasti += v.transponder_guasto ? 1 : 0;
    MESSAGE("transponder guasti: ", guasti, " su ", totale);
    CHECK(guasti >= 0);
    CHECK(guasti <= totale / 50);
    // il muto annunciato
    Radar r(dati_prova(), 77, 0.0, -100000.0, 300.0);
    BersaglioRadar b = in_volo(1000, 0.0, 0.0, 9000.0, &B737);
    b.annunciato = true;
    QuadroRadar q("ACC", false, 1986);
    const std::string nome = "SK 401";
    double t = 0.0;
    const std::vector<const Radar*> radar{&r};
    for (int s = 0; s < 120; ++s) {
        b.x += 200.0, b.y += 200.0;
        double tr = t;
        for (const double fine = t + 1.0; tr < fine; tr += 1.0 / 60.0) r.passo(tr, 1.0 / 60.0, {b}, B737, terreno(), 1986);
        t += 1.0;
        q.aggiorna(t, radar, {{2345, &nome, b.x, b.y, true}});
    }
    CHECK(r.traccia(1000));
    CHECK_FALSE(r.traccia_senza_risposta());
    REQUIRE(q.tracce().size() == 1);
    CHECK(q.tracce()[0].stato == Correlazione::correlata);
    CHECK(q.tracce()[0].nominativo == nome);
    // l'interrogatore sovietico: un occidentale non risponde, un Tu-154 sì
    DatiRadar d = dati_prova();
    d.interrogatore_sovietico = true;
    Radar est(d, 79, 0.0, -100000.0, 300.0);
    BersaglioRadar ovest = in_volo(1001, 0.0, 0.0, 9000.0, &B737, 2345), tu = in_volo(1002, 30000.0, 0.0, 9000.0, &B737, 2346);
    tu.codice_est = 2346;
    double te = 0.0;
    for (; te < 120.0; te += 1.0 / 60.0) est.passo(te, 1.0 / 60.0, {ovest, tu}, B737, terreno(), 1986);
    std::vector<TracciaRadar> v;
    est.tracce(v);
    bool ov = false, tt = false;
    for (const auto& k : v) {
        if (k.id == 1001) ov = k.codice < 0;
        if (k.id == 1002) tt = k.codice == 2346;
    }
    CHECK(ov);
    CHECK(tt);
}

TEST_CASE("confine: a est la RDT; chi non risponde è un problema solo dalla parte sua") {
    auto c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    const auto est = [&](double lat, double lon) {
        double x = 0, y = 0;
        terreno().metri(lat, lon, x, y);
        return c.a_est(x, y);
    };
    CHECK_FALSE(est(50.55, 9.68));   // Fulda
    CHECK_FALSE(est(50.03, 8.57));   // Francoforte
    CHECK_FALSE(est(49.50, 11.08));  // Norimberga
    CHECK(est(50.98, 11.03));        // Erfurt
    CHECK(est(51.42, 12.24));        // Lipsia
    CHECK(est(50.85, 10.47));        // Inselsberg
    Radar r(dati_prova(), 77, 0.0, -100000.0, 300.0);
    double xe = 0, ye = 0;
    terreno().metri(50.98, 11.03, xe, ye);
    QuadroRadar ovest("CRC", false, 1, false, [&](double x, double y) { return !c.a_est(x, y); });
    QuadroRadar lui("ZGS", false, 1, true, [&](double x, double y) { return c.a_est(x, y); });
    Radar vicino(dati_prova(), 78, xe, ye - 100000.0, 300.0);
    BersaglioRadar b = in_volo(1, xe, ye, 6000.0, &B737);
    double t = 0.0;
    const std::vector<const Radar*> radar{&vicino};
    for (int s = 0; s < 60; ++s) {
        b.x += 200.0, b.y += 200.0;
        double tr = t;
        for (const double fine = t + 1.0; tr < fine; tr += 1.0 / 60.0) vicino.passo(tr, 1.0 / 60.0, {b}, B737, terreno(), 1986);
        t += 1.0;
        ovest.aggiorna(t, radar, {});
        lui.aggiorna(t, radar, {});
    }
    CHECK(ovest.quante(Correlazione::oltre) == 1);
    CHECK(ovest.quante(Correlazione::sconosciuta) == 0);
    CHECK(lui.quante(Correlazione::sconosciuta) == 1);
}

TEST_CASE("nel volo vero: quattro centri al lavoro, e il corridoio a est ha un nome") {
    auto v = std::make_unique<VoloProva>(DATI);
    v->imposta_ora(11.0 * 3600.0);
    v->imposta_partenza(50.55, 9.68, 6000.0, 49.0);
    v->imposta_sole(290, 11.0, 50.55, 9.68);
    for (int i = 0; i < 60 * 600; ++i) v->passo({}, 1.0 / 60.0);
    REQUIRE(v->quanti_centri() == 4);
    for (int i = 0; i < 4; ++i) {
        const auto& q = v->quadro_del_centro(i);
        MESSAGE(q.nome(), ": ", q.tracce().size(), " tracce, nome ", q.quante(Correlazione::correlata), ", ignote ", q.quante(Correlazione::sconosciuta), ", oltre ", q.quante(Correlazione::oltre), "; notate ", v->controllore_del_centro(i).notate(), " (false ", v->controllore_del_centro(i).notate_false(), ")");
    }
    MESSAGE("fatti: ", v->fatti_cielo().size());
    const auto& zgs = v->quadro_del_centro(3);
    CHECK(zgs.nome() == "ZGS FUERSTENWALDE");
    CHECK(zgs.tracce().size() >= 3);
    CHECK(zgs.quante(Correlazione::oltre) >= 1);    // il traffico occidentale, che non risponde
    // il Prizrak è visto dai metrici, a est come a ovest di lui
    CHECK(zgs.prizrak_visto());
    // il ritmo: stesso volo, stessa impronta
    auto w = std::make_unique<VoloProva>(DATI);
    w->imposta_ora(11.0 * 3600.0);
    w->imposta_partenza(50.55, 9.68, 6000.0, 49.0);
    w->imposta_sole(290, 11.0, 50.55, 9.68);
    for (int i = 0; i < 60 * 600; ++i) w->passo({}, 1.0 / 60.0);
    CHECK(v->impronta() == w->impronta());
    CHECK(v->fatti_cielo().size() == w->fatti_cielo().size());
}
