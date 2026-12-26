#include <chrono>
#include <cmath>
#include <memory>

#include "difesa.hpp"
#include "doctest.h"
#include "orologio_cpu.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "quadro_radar.hpp"
#include "regole.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
const Terreno& terreno() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}
DatiRadar dati_prova(Elaborazione el = Elaborazione::mti) {
    DatiRadar d;
    d.nome = "prova";
    d.f_ghz = 3.0;
    d.r_rif_km = 400.0, d.sigma_rif = 5.0;
    d.giri_min = 6.0, d.el_min = -5.0, d.el_max = 60.0, d.fascio_az = 1.1, d.h_antenna = 3000.0;
    d.elaborazione = el;
    d.v_min = 15.0;
    d.risoluzione_m = 1000.0, d.ssr_km = 300.0;
    d.m = 2, d.n = 3;
    return d;
}
BersaglioRadar in_volo(int id, double x, double y, double z, const FirmaRadar* f, int codice = -1) {
    BersaglioRadar b;
    b.id = id;
    b.x = x, b.y = y, b.z = z;
    b.vx = 200.0;   // verso est: radiale, visto da sud
    b.vy = 200.0;
    b.firma = f;
    b.codice = codice;
    return b;
}
// gira per quei secondi, tutti fermi: conta quel che si estrae, non dove va
void gira(Radar& r, const std::vector<BersaglioRadar>& tutti, double secondi, const FirmaRadar& firma, double& t) {
    for (const double fine = t + secondi; t < fine; t += 1.0 / 60.0) r.passo(t, 1.0 / 60.0, tutti, firma, terreno(), 1986);
}
const FirmaRadar PICCOLO = FirmaRadar::costante(0.3), B737 = FirmaRadar::costante(15.0), B747 = FirmaRadar::costante(90.0);
}  // namespace

TEST_CASE("quadro radar: chi vola dentro la cella di un aereo di linea non ha un'eco sua, chi sta fuori sì") {
    const auto battute = [](double dx, double dy, Elaborazione el = Elaborazione::mti) {
        Radar r(dati_prova(el), 77, 0.0, -100000.0, 300.0);
        const BersaglioRadar p = in_volo(1, 0.0, 0.0, 6000.0, &PICCOLO), g = in_volo(2, dx, dy, 6000.0, &B737, 2345);
        double t = 0.0;
        gira(r, {p, g}, 1200.0, B737, t);
        int fatte = 0;
        for (const auto& q : r.storia(1)) fatte += q.scoperto ? 1 : 0;
        return std::pair{fatte, r.nascoste(1)};
    };
    const auto [lontano, n_lontano] = battute(20000.0, 0.0);
    const auto [dentro, n_dentro] = battute(200.0, 300.0);
    MESSAGE("battute prese: lontano ", lontano, ", nella cella ", dentro, " e nascoste ", n_dentro);
    CHECK(lontano > 60);
    CHECK(n_lontano == 0);
    CHECK(n_dentro > 40);
    CHECK(dentro < lontano / 5);   // restano i due echi: 5–10% per giro
    // lo stesso vettore non si separa col Doppler; un altro vettore sì
    const auto cw = [](double in_piu) {
        Radar r(dati_prova(Elaborazione::cw), 78, 0.0, -100000.0, 300.0);
        const BersaglioRadar p = in_volo(1, 0.0, 0.0, 6000.0, &PICCOLO);
        BersaglioRadar g = in_volo(2, 300.0, 40000.0, 6000.0, &B737, 2345);   // a 40 km: la distanza non conta, col continuo
        g.vy += in_piu;
        double t = 0.0;
        gira(r, {p, g}, 600.0, B737, t);
        return r.nascoste(1);
    };
    CHECK(cw(0.0) > 0);
    CHECK(cw(50.0) == 0);
}

TEST_CASE("quadro radar: i bersagli lontani non cambiano le estrazioni del Prizrak") {
    const auto sequenza = [](bool con_altri) {
        Radar r(dati_prova(), 77, 0.0, -100000.0, 300.0);
        const BersaglioRadar p = in_volo(1, 0.0, 0.0, 6000.0, &PICCOLO);
        std::vector<BersaglioRadar> tutti{p};
        if (con_altri)
            for (int i = 0; i < 20; ++i) tutti.push_back(in_volo(1000 + i, 30000.0 + 5000.0 * i, 20000.0, 9000.0, &B747, 2000 + i));
        double t = 0.0;
        gira(r, tutti, 600.0, B737, t);
        std::vector<bool> e;
        for (const auto& q : r.storia(1)) e.push_back(q.scoperto);
        return e;
    };
    CHECK(sequenza(false) == sequenza(true));
}

TEST_CASE("quadro radar: chi risponde al secondario si vede oltre la portata e di traverso, chi non risponde no") {
    DatiRadar d = dati_prova();
    d.r_rif_km = 50.0;   // primario corto
    Radar r(d, 77, 0.0, -100000.0, 300.0);
    BersaglioRadar muto = in_volo(1, 0.0, 100000.0, 9000.0, &B737), parla = in_volo(2, 20000.0, 100000.0, 9000.0, &B737, 2345);
    BersaglioRadar traverso = in_volo(3, -20000.0, 100000.0, 9000.0, &B737, 2346);
    traverso.vx = traverso.vy = 0.0;
    double t = 0.0;
    gira(r, {muto, parla, traverso}, 120.0, B737, t);
    CHECK_FALSE(r.traccia(1));
    CHECK(r.traccia(2));
    CHECK(r.traccia(3));
    CHECK_FALSE(r.traccia_senza_risposta());
    std::vector<TracciaRadar> v;
    r.tracce(v);
    CHECK(v.size() == 2);
}

TEST_CASE("quadro radar: il militare dà un nome in 1–3 minuti a chi ha un piano, il civile subito, e due radar fanno una traccia sola") {
    std::vector<std::unique_ptr<Radar>> radar;
    radar.push_back(std::make_unique<Radar>(dati_prova(), 77, 0.0, -100000.0, 300.0));
    radar.push_back(std::make_unique<Radar>(dati_prova(), 78, 60000.0, -100000.0, 300.0));
    const std::vector<const Radar*> tutti{radar[0].get(), radar[1].get()};
    QuadroRadar mil("CRC", true, 1986), civ("ACC", false, 1986);
    const std::string nome = "CLIPPER 636";
    double t = 0.0;
    BersaglioRadar linea = in_volo(1000, 0.0, 0.0, 9000.0, &B737, 2345), vfr = in_volo(1001, 60000.0, 0.0, 1500.0, &B737, 7000), muto = in_volo(1, -40000.0, 0.0, 6000.0, &B737);
    linea.modo_c = true;
    double nome_a = -1.0, muto_a = -1.0, nome_civile_a = -1.0;
    for (int s = 0; s < 240; ++s) {
        linea.x += 200.0, linea.y += 200.0;   // si muove: le battute si seguono
        vfr.x += 50.0, vfr.y += 50.0;
        muto.x += 200.0, muto.y += 200.0;
        std::vector<BersaglioRadar> cielo{muto, linea, vfr};
        for (auto& r : radar) {
            double tr = t;
            gira(*r, cielo, 1.0, B737, tr);
        }
        t += 1.0;
        const std::vector<PianoDepositato> piani{{2345, &nome, linea.x, linea.y}};
        mil.aggiorna(t, tutti, piani);
        civ.aggiorna(t, tutti, piani);
        for (const auto& k : mil.tracce()) {
            if (k.codice == 2345 && k.stato == Correlazione::correlata && nome_a < 0.0) {
                nome_a = t - k.t_prima;
                CHECK(k.nominativo == nome);
            }
            if (k.codice < 0 && k.stato == Correlazione::sconosciuta && muto_a < 0.0) muto_a = t - k.t_prima;
        }
        for (const auto& k : civ.tracce())
            if (k.codice == 2345 && k.stato == Correlazione::correlata && nome_civile_a < 0.0) nome_civile_a = t - k.t_prima;
    }
    MESSAGE("nome al militare dopo ", nome_a, " s, al civile dopo ", nome_civile_a, " s; senza nome dopo ", muto_a, " s");
    CHECK(mil.tracce().size() == 3);   // tre aerei, due radar: tre tracce
    CHECK(nome_a >= 60.0);
    CHECK(nome_a <= 200.0);
    CHECK(muto_a >= 60.0);
    CHECK(nome_civile_a <= 5.0);
    CHECK(mil.quante(Correlazione::vfr) == 1);
    CHECK(mil.quante(Correlazione::sconosciuta) == 1);
    CHECK(mil.quante(Correlazione::correlata) == 1);
    for (const auto& k : mil.tracce())
        if (k.codice == 2345) {
            CHECK(k.ha_quota);
            CHECK(k.z == doctest::Approx(9000.0));
            CHECK(std::hypot(k.x - linea.x, k.y - linea.y) < 6000.0);
            CHECK(std::hypot(k.vx - 200.0, k.vy - 200.0) < 50.0);
        }
    CHECK(mil.prizrak_visto());
    CHECK(mil.prizrak_sconosciuto_s() > 30.0);
}

TEST_CASE("quadro radar: nel volo vero i centri vedono il traffico; senza traffico è come prima, e costa poco") {
    const auto vola = [](double scala, int passi) {
        auto v = std::make_unique<VoloProva>(DATI);
        RegoleVolo r;
        r.traffico_aereo = scala;
        v->imposta_regole(r);
        v->imposta_ora(11.0 * 3600.0);
        v->imposta_partenza(50.55, 9.68, 6000.0, 49.0);
        v->imposta_sole(290, 11.0, 50.55, 9.68);
        for (int i = 0; i < passi; ++i) v->passo({}, 1.0 / 60.0);
        return v;
    };
    constexpr int PASSI = 60 * 240;
    const auto con = vola(1.0, PASSI), senza = vola(0.0, PASSI);
    REQUIRE(con->quadro_militare() != nullptr);
    REQUIRE(con->quadro_civile() != nullptr);
    CHECK(senza->quadro_militare() == nullptr);
    const auto& mil = *con->quadro_militare();
    const auto& civ = *con->quadro_civile();
    MESSAGE("in volo ", con->bersagli_cielo().size() - 1, "; ", mil.nome(), ": ", mil.tracce().size(), " tracce, ", mil.quante(Correlazione::correlata), " con nome, ", mil.quante(Correlazione::sconosciuta), " senza; ", civ.nome(), ": ", civ.tracce().size(), " tracce, ", civ.quante(Correlazione::correlata), " con nome");
    CHECK(con->bersagli_cielo().size() > 8);
    CHECK(civ.quante(Correlazione::correlata) >= 5);
    CHECK(mil.tracce().size() >= 3);
    int con_nome = 0;
    for (const auto& k : civ.tracce()) {
        if (k.stato != Correlazione::correlata) continue;
        CHECK_FALSE(k.nominativo.empty());
        ++con_nome;
    }
    CHECK(con_nome > 0);
    // il volo è lo stesso: l'aereo non sente il traffico, la difesa solo per chi non risponde
    CHECK(con->aereo().stato().x == senza->aereo().stato().x);
    CHECK(con->aereo().stato().y == senza->aereo().stato().y);
    // stessi comandi, stessa impronta
    CHECK(vola(1.0, 600)->impronta() == vola(1.0, 600)->impronta());
}

TEST_CASE("quadro radar: il costo con 200 aerei") {
    std::vector<BersaglioRadar> cielo;
    for (int i = 0; i < 201; ++i) {
        const double a = i * 0.37, d = 20000.0 + 700.0 * i;
        cielo.push_back(in_volo(i == 0 ? 1 : 1000 + i, std::sin(a) * d, std::cos(a) * d, 2000.0 + 40.0 * i, i == 0 ? &PICCOLO : &B737, i == 0 ? -1 : 2000 + i));
    }
    // i radar veri: dieci, a 6 giri al minuto, sul terreno vero
    std::vector<std::unique_ptr<Radar>> radar;
    for (int i = 0; i < 10; ++i) {
        DatiRadar d = dati_prova();
        d.h_antenna = 30.0;
        radar.push_back(std::make_unique<Radar>(d, 100 + i, -60000.0 + 12000.0 * i, -50000.0, 400.0));
    }
    const auto inizio = prizrak::OrologioCpu::now();
    constexpr int PASSI = 60 * 60;
    double t = 0.0;
    for (int p = 0; p < PASSI; ++p, t += 1.0 / 60.0)
        for (auto& r : radar) r->passo(t, 1.0 / 60.0, cielo, B737, terreno(), 1986);
    const double us = std::chrono::duration<double, std::micro>(prizrak::OrologioCpu::now() - inizio).count() / PASSI;
    MESSAGE("200 aerei, 10 radar: ", us, " µs per passo, su 16 667 disponibili");
    CHECK(us < 3000.0);   // meno di un quinto del passo, anche sotto carico delle prove
}

TEST_CASE("quadro radar: i nastri di prima si rivedono senza traffico") {
    // la riga che il lettore aggiunge ai nastri vecchi, e che cosa vuol dire
    CHECK(RegoleVolo::da_testo("r_traffico_aereo=0\n").traffico_aereo == 0.0);
    CHECK(RegoleVolo::da_testo("").traffico_aereo == 1.0);
}
