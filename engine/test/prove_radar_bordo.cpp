#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <string>
#include <vector>

#include "comandi_prova.hpp"
#include "aggancio.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "irst.hpp"
#include "missione.hpp"
#include "radar_bordo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Il radar aria-aria (nodo 80, regola radar_080), sul modello dell'N010: le portate di scoperta e d'aggancio contro i dossier per firma e aspetto,
// guardando in basso, la tacca Doppler, il terreno; la scansione a barre coi settori e il tempo di quadro; ОБЗ, СНП con più di dieci bersagli, РНП,
// memoria e perdita; i passaggi IRST ↔ radar e casco → radar coi loro tempi, e mai verso terra; la potenza ridotta; l'emissione ascoltata coi lobi,
// nel debriefing e fra le prove; la sorgente «Р» della mira del cannone; PUL e IFF PERICOLO; guasto e danno; HUD e pagina ВОЗД. senza
// sovrapposizioni; il determinismo e la regola spenta.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;

bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
bool urta(const Rettangolo& a, const Rettangolo& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }

DatiRadarBordo dati() { return DatiRadarBordo::carica(DATI + "/radar/prizrak_radar.toml"); }

// chi guarda: a 5000 m, in volo livellato verso nord a 250 m/s
PosaIrst posa_nord(double z = 5000.0) { return {{0.0, 0.0, z}, {0, 1, 0}, {1, 0, 0}, {0, 0, -1}}; }
const std::array<double, 3> VEL_NORD{0.0, 250.0, 0.0};

// un aereo a quella distanza e a quegli angoli dall'asse di chi guarda verso nord, a 250 m/s; `rotta_deg`: la sua rotta rispetto alla linea di vista,
// 180 viene incontro, 0 si allontana, 90 al traverso
BersaglioAria aereo(double dist_m, double az_deg = 0.0, double el_deg = 0.0, double rotta_deg = 180.0, int id = 7001, double sigma = 3.0, double z0 = 5000.0) {
    BersaglioAria b;
    b.id = id;
    const double ce = std::cos(el_deg * G);
    b.x = dist_m * ce * std::sin(az_deg * G), b.y = dist_m * ce * std::cos(az_deg * G), b.z = z0 + dist_m * std::sin(el_deg * G);
    const double r = (az_deg + rotta_deg) * G;
    b.vx = 250.0 * std::sin(r), b.vy = 250.0 * std::cos(r), b.vz = 0.0;
    b.sigma_m2 = sigma;
    return b;
}
ComandoRadar izl(const DatiRadarBordo& d, ModoRadar m = ModoRadar::obz) {
    ComandoRadar c;
    c.leva = 2;
    c.modo = m;
    c.settore = d.settore_di_serie, c.barre = d.barre_di_serie;
    return c;
}
// il radar acceso e già caldo
RadarBordo caldo(const DatiRadarBordo& d, const ComandoRadar& c, std::uint64_t seme = 1986) {
    RadarBordo r;
    r.imposta(d, seme);
    for (int i = 0; i < static_cast<int>(d.riscaldamento_s * 60.0) + 2; ++i) r.passo(DT, posa_nord(), VEL_NORD, c, {}, {});
    return r;
}
void gira(RadarBordo& r, double secondi, const ComandoRadar& c, const std::vector<BersaglioAria>& b, const PosaIrst& p = posa_nord()) {
    for (int i = 0; i < static_cast<int>(std::lround(secondi * 60.0)); ++i) r.passo(DT, p, VEL_NORD, c, b, {});
}

// in volo a 5000 m verso est, SAU in quota
void in_volo(VoloProva& v, int pul = 0) {
    RegoleVolo r = v.regole();
    r.guasti_avionica = false;
    v.imposta_regole(r);
    v.imposta_partenza(50.18, 9.60, 5000.0, 90.0);
    ComandiBanco c;
    c.volo.quota = true;
    v.passo(c, DT);
    for (int i = 0; i < 3 * 60; ++i) v.passo({}, DT);
    if (pul) v.prova_pannello("pul", pul);
}
void passi(VoloProva& v, double secondi, const ComandiBanco& c = {}) {
    for (int i = 0; i < static_cast<int>(std::lround(secondi * 60.0)); ++i) v.passo(c, DT);
}
void premi(VoloProva& v, bool ComandiBanco::*quale) {
    ComandiBanco c;
    c.*quale = true;
    v.passo(c, DT);
}
// un aereo davanti al Prizrak, a quella distanza e a quegli angoli dal suo asse. `incontro`: viene incontro alla sua stessa velocità; se no va con lui, e resta lì
SorgenteIR davanti(const VoloProva& v, double dist_m, double az_deg, double el_deg, int id, bool incontro = false) {
    const auto& s = v.aereo().stato();
    const double ce = std::cos(el_deg * G);
    const auto d = v.aereo().verso_mondo({ce * std::cos(az_deg * G), ce * std::sin(az_deg * G), -std::sin(el_deg * G)});
    auto vel = v.aereo().verso_mondo({s.u, s.v, s.w});
    vel[0] += v.aereo().vento()[0], vel[1] += v.aereo().vento()[1];
    SorgenteIR q;
    q.id = id;
    q.x = s.x + d[0] * dist_m, q.y = s.y + d[1] * dist_m, q.z = s.z + d[2] * dist_m;
    const double k = incontro ? -1.0 : 1.0;
    q.vx = vel[0] * k, q.vy = vel[1] * k, q.vz = incontro ? 0.0 : vel[2];
    const double vo = std::max(std::hypot(q.vx, q.vy), 1.0);
    q.avanti = {q.vx / vo, q.vy / vo, 0.0};
    q.regime = 1.0;
    q.apertura_m = 13.0;
    return q;
}
// PRIZRAK_FOTO_080=cartella: le istantanee della consegna
void foto(VoloProva& v, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_080");
    if (!c) return;
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
}
}  // namespace

TEST_CASE("radar di bordo: i dati si leggono, nel formato comune dei radar e con le loro sezioni") {
    const DatiRadarBordo d = dati();
    // l'equazione è quella dei radar del mondo: 80 km su 3 m², Pd 0,5
    CHECK(d.eq.r_rif_km == doctest::Approx(80.0));
    CHECK(d.eq.sigma_rif == doctest::Approx(3.0));
    CHECK(d.eq.elaborazione == Elaborazione::pd);
    CHECK(d.eq.banda == "X");
    CHECK(d.az_max_deg == doctest::Approx(90.0));
    CHECK(d.tracce_max == 10);
    REQUIRE(d.settori.size() == 3);
    CHECK(d.settori[static_cast<std::size_t>(d.settore_di_serie)].az_deg == doctest::Approx(50.0));
    CHECK(d.quante_barre(d.barre_di_serie) == 4);
    CHECK_FALSE(d.beryoza_tipi.empty());
    // lo stesso file lo legge il lettore comune
    CHECK(DatiRadar::carica(DATI + "/radar/prizrak_radar.toml").k_r() == doctest::Approx(d.eq.k_r()));
}

TEST_CASE("radar di bordo: la portata di scoperta e d'aggancio contro i dossier, per firma e aspetto, guardando in basso e a potenza ridotta") {
    const DatiRadarBordo d = dati();
    // un caccia di 3 m² che viene incontro, contro il cielo: 80 km [M]; in coda la metà [B]; sul fondo 0,6 [M]; l'aggancio a 0,7 [M]
    CHECK(d.portata_km(3.0, false, 0.0, false) == doctest::Approx(80.0));
    CHECK(d.portata_km(3.0, true, 0.0, false) == doctest::Approx(40.0));
    CHECK(d.portata_km(3.0, false, 1.0, false) == doctest::Approx(48.0));
    CHECK(d.portata_km(3.0, true, 1.0, false) == doctest::Approx(24.0));
    CHECK(d.portata_km(3.0, false, 0.0, false, d.soglia_aggancio()) == doctest::Approx(56.0));
    // la firma: con la radice quarta. Un F-15 di 25 m² si vede più lontano, un bersaglio di 0,3 m² molto meno
    CHECK(d.portata_km(25.0, false, 0.0, false) == doctest::Approx(80.0 * std::pow(25.0 / 3.0, 0.25)));
    CHECK(d.portata_km(0.3, false, 0.0, false) == doctest::Approx(80.0 * std::pow(0.1, 0.25)));
    // POT.RID: un terzo della potenza, la portata per la radice quarta di un terzo (circa 0,76)
    CHECK(d.portata_km(3.0, false, 0.0, true) == doctest::Approx(80.0 * std::pow(1.0 / 3.0, 0.25)));
    MESSAGE("portate su 3 m²: fronte ", d.portata_km(3.0, false, 0.0, false), " km, coda ", d.portata_km(3.0, true, 0.0, false), ", fronte sul fondo ", d.portata_km(3.0, false, 1.0, false),
            ", aggancio ", d.portata_km(3.0, false, 0.0, false, d.soglia_aggancio()), ", ridotta ", d.portata_km(3.0, false, 0.0, true), "; F-15 (25 m²) ", d.portata_km(25.0, false, 0.0, false));

    // la stessa cosa misurata sul radar: appena dentro la portata vede, appena fuori è debole
    const ComandoRadar c = izl(d);
    const RadarBordo r = caldo(d, c);
    const PosaIrst p = posa_nord();
    const auto vede = [&](double km, double el, double rotta, const ComandoRadar& k = ComandoRadar{}) { return r.vede(p, VEL_NORD, aereo(km * 1000.0, 0.0, el, rotta), {}, k); };
    CHECK(vede(79.0, 0.0, 180.0).vede());
    CHECK(vede(81.0, 0.0, 180.0).motivo == MotivoRadar::debole);
    CHECK(vede(39.5, 0.0, 0.0).vede());
    CHECK(vede(40.5, 0.0, 0.0).motivo == MotivoRadar::debole);
    CHECK(vede(39.5, 0.0, 0.0).in_coda);
    // guardando in basso: a −3° il terreno sta tutto dietro il bersaglio
    CHECK(vede(47.0, -3.0, 180.0).vede());
    CHECK(vede(49.0, -3.0, 180.0).motivo == MotivoRadar::debole);
    CHECK(vede(47.0, -3.0, 180.0).in_basso == doctest::Approx(1.0));
    // guardando in alto no
    CHECK(vede(79.0, 3.0, 180.0).vede());
    ComandoRadar rid;
    rid.ridotta = true;
    CHECK(vede(60.0, 0.0, 180.0, rid).vede());
    CHECK(vede(62.0, 0.0, 180.0, rid).motivo == MotivoRadar::debole);
    // la velocità d'avvicinamento: 500 m/s incontro, zero in coda alla stessa velocità
    CHECK(vede(30.0, 0.0, 180.0).chiusura_m_s == doctest::Approx(500.0));
    CHECK(vede(30.0, 0.0, 0.0).chiusura_m_s == doctest::Approx(0.0).epsilon(1e-9));
    // fuori dai limiti dell'antenna, ±90° e +56°/−40°
    CHECK(r.vede(p, VEL_NORD, aereo(10000.0, 95.0), {}, {}).motivo == MotivoRadar::fuori_campo);
    CHECK(r.vede(p, VEL_NORD, aereo(10000.0, 88.0), {}, {}).vede());
    CHECK(r.vede(p, VEL_NORD, aereo(10000.0, 0.0, 58.0), {}, {}).motivo == MotivoRadar::fuori_campo);
    CHECK(r.vede(p, VEL_NORD, aereo(10000.0, 0.0, -42.0), {}, {}).motivo == MotivoRadar::fuori_campo);
}

TEST_CASE("radar di bordo: chi vola al traverso cade nella tacca Doppler; il terreno copre; un guasto a tratti accorcia") {
    const DatiRadarBordo d = dati();
    const RadarBordo r = caldo(d, izl(d));
    const PosaIrst p = posa_nord();
    // 250 m/s: a 90° dalla linea di vista la velocità radiale è zero; la tacca è ±25 m/s, cioè circa ±5,7° attorno al traverso
    CHECK(r.vede(p, VEL_NORD, aereo(20000.0, 0.0, 0.0, 90.0), {}, {}).motivo == MotivoRadar::notch);
    CHECK(r.vede(p, VEL_NORD, aereo(20000.0, 0.0, 0.0, 94.0), {}, {}).motivo == MotivoRadar::notch);
    CHECK(r.vede(p, VEL_NORD, aereo(20000.0, 0.0, 0.0, 86.0), {}, {}).motivo == MotivoRadar::notch);
    CHECK(r.vede(p, VEL_NORD, aereo(20000.0, 0.0, 0.0, 98.0), {}, {}).vede());
    CHECK(r.vede(p, VEL_NORD, aereo(20000.0, 0.0, 0.0, 82.0), {}, {}).vede());
    CHECK(std::asin(d.eq.v_min / 250.0) / G == doctest::Approx(5.74).epsilon(0.01));
    // la tacca è rispetto al terreno, non a chi guarda: di traverso anche da un lato
    CHECK(r.vede(p, VEL_NORD, aereo(20000.0, 30.0, 0.0, 90.0), {}, {}).motivo == MotivoRadar::notch);
    // a tratti: 0,7 della portata
    ComandoRadar g;
    g.degradato = true;
    CHECK(r.vede(p, VEL_NORD, aereo(55000.0), {}, g).vede());
    CHECK(r.vede(p, VEL_NORD, aereo(57000.0), {}, g).motivo == MotivoRadar::debole);

    // il terreno: basso dietro i rilievi non si vede; in quota sì
    VoloProva v(DATI);
    const Terreno& ter = v.terreno();
    double x = 0, y = 0;
    ter.metri(50.18, 9.60, x, y);
    AmbienteIrst a;
    a.terreno = &ter;
    const PosaIrst basso{{x, y, ter.quota(x, y) + 50.0}, {1, 0, 0}, {0, -1, 0}, {0, 0, -1}};   // verso est
    BersaglioAria b;
    b.id = 7001, b.x = x + 120000.0, b.y = y, b.z = ter.quota(x + 120000.0, y) + 50.0, b.vx = -250.0, b.sigma_m2 = 100.0;   // grande: a 120 km si vedrebbe
    REQUIRE_FALSE(Radar::linea_di_vista(ter, basso.pos[0], basso.pos[1], basso.pos[2], b.x, b.y, b.z));
    CHECK(r.vede(basso, {250.0, 0.0, 0.0}, b, a, {}).motivo == MotivoRadar::terreno);
    PosaIrst alto = basso;
    alto.pos[2] = 6000.0, b.z = 6000.0;
    CHECK(r.vede(alto, {250.0, 0.0, 0.0}, b, a, {}).vede());
}

TEST_CASE("radar di bordo: parte spento, si scalda in 30 s, in ГОТ tace; la scansione a barre col suo settore e il suo tempo di quadro") {
    const DatiRadarBordo d = dati();
    ComandoRadar c = izl(d);
    RadarBordo r;
    r.imposta(d, 1986);
    const std::vector<BersaglioAria> uno{aereo(30000.0, 10.0, 0.0)};
    CHECK(r.stato() == StatoRadar::spento);
    CHECK_FALSE(r.emette());
    // spento non vede niente e non emette
    ComandoRadar sp = c;
    sp.leva = 0;
    gira(r, 10.0, sp, uno);
    CHECK(r.tracce().empty());
    CHECK_FALSE(r.emette());
    // acceso si scalda: per 30 s niente
    gira(r, 29.0, c, uno);
    CHECK(r.stato() == StatoRadar::riscalda);
    CHECK_FALSE(r.emette());
    CHECK_FALSE(r.chiedi_aggancio(0.0, 0.0, 2.5, 1.0));
    gira(r, 1.5, c, uno);
    CHECK(r.stato() == StatoRadar::scoperta);
    CHECK(r.emette());
    // il tempo di quadro: quattro barre da 50° a 60°/s più le inversioni
    CHECK(d.quadro_s(1, 2) == doctest::Approx(4.0 * (50.0 / 60.0 + 0.15)));
    CHECK(d.quadro_s(0, 2) == doctest::Approx(4.0 * (20.0 / 60.0 + 0.15)));
    CHECK(d.quadro_s(2, 0) == doctest::Approx(120.0 / 60.0 + 0.15));
    const std::uint64_t q0 = r.quadri();
    gira(r, 10.0 * d.quadro_s(1, 2), c, uno);
    CHECK(r.quadri() - q0 >= 9);
    CHECK(r.quadri() - q0 <= 10);
    // il settore: ±25° attorno al centro, alto quanto le quattro barre
    const auto f = r.settore_ora();
    CHECK(f[0] == doctest::Approx(-25.0));
    CHECK(f[1] == doctest::Approx(25.0));
    CHECK(f[3] - f[2] == doctest::Approx(3.0 * d.passo_barra_deg + d.fascio_deg));
    // in ОБЗ il bersaglio a 30 km è un'eco: cerca, con distanza e azimut; nessuna traccia
    REQUIRE(r.tracce().size() == 1);
    CHECK(r.tracce()[0].stato == StatoTraccia::cerca);
    CHECK(r.tracce()[0].distanza_m == doctest::Approx(30000.0).epsilon(0.01));
    CHECK(r.tracce()[0].az == doctest::Approx(10.0).epsilon(0.15));
    // fuori dal settore non si vede: a 40° col settore di 50°; col largo sì; e spostando il centro
    const std::vector<BersaglioAria> lato{aereo(30000.0, 40.0, 0.0)};
    gira(r, 9.0, c, lato);
    CHECK(r.tracce().empty());
    ComandoRadar largo = c;
    largo.settore = 2;
    gira(r, 3.0 * d.quadro_s(2, 2), largo, lato);
    CHECK(r.tracce().size() == 1);
    ComandoRadar spostato = c;
    spostato.centro_az = 40.0;
    gira(r, 9.0, spostato, lato);
    CHECK(r.tracce().size() == 1);
    CHECK(r.settore_ora()[0] == doctest::Approx(15.0));
    // il settore non esce dai ±90°: il centro si ferma
    spostato.centro_az = 90.0;
    gira(r, 1.0, spostato, lato);
    CHECK(r.settore_ora()[1] == doctest::Approx(90.0));
    // le barre: a +8° con quattro barre attorno a zero (±5,5°) non si vede; alzando il centro sì; con una barra sola la fascia è 3,5°
    const std::vector<BersaglioAria> su{aereo(30000.0, 0.0, 8.0)};
    gira(r, 9.0, c, su);
    CHECK(r.tracce().empty());
    ComandoRadar alzato = c;
    alzato.centro_el = 8.0;
    gira(r, 9.0, alzato, su);
    CHECK(r.tracce().size() == 1);
    ComandoRadar una = c;
    una.barre = 0;
    const std::vector<BersaglioAria> poco{aereo(30000.0, 0.0, 3.0)};
    gira(r, 6.0, una, poco);
    CHECK(r.tracce().empty());
    gira(r, 9.0, c, poco);
    CHECK(r.tracce().size() == 1);
    // ГОТ: caldo e zitto, senza tracce
    ComandoRadar got = c;
    got.leva = 1;
    gira(r, 2.0, got, uno);
    CHECK(r.stato() == StatoRadar::pronto);
    CHECK_FALSE(r.emette());
    CHECK(r.tracce().empty());
    // senza corrente si spegne e perde il caldo
    ComandoRadar buio = c;
    buio.alimentato = false;
    gira(r, 1.0, buio, uno);
    CHECK(r.stato() == StatoRadar::spento);
    CHECK_FALSE(r.caldo());
}

TEST_CASE("radar di bordo: СНП tiene dieci tracce, le più pericolose, con più di dieci bersagli; gli altri restano echi; la qualità") {
    const DatiRadarBordo d = dati();
    const ComandoRadar c = izl(d, ModoRadar::snp);
    RadarBordo r = caldo(d, c);
    // quattordici caccia incontro, da 12 a 38 km, sparsi nel settore
    std::vector<BersaglioAria> b;
    for (int i = 0; i < 14; ++i) b.push_back(aereo(12000.0 + 2000.0 * i, -20.0 + 3.0 * i, (i % 3) - 1.0, 180.0, 7001 + i));
    gira(r, 5.0 * d.quadro_s(1, 2), c, b);
    int aperte = 0, echi = 0;
    double lontana = 0.0, eco_vicina = 1e9;
    for (const TracciaBordo& t : r.tracce()) {
        if (t.stato == StatoTraccia::insegue) {
            ++aperte;
            lontana = std::max(lontana, t.distanza_m);
            CHECK(t.qualita >= 2.0 / 3.0 - 1e-9);
            CHECK(t.ha_velocita);
        } else if (t.stato == StatoTraccia::cerca) {
            ++echi;
            eco_vicina = std::min(eco_vicina, t.distanza_m);
        }
    }
    MESSAGE("СНП con 14 bersagli: ", aperte, " tracce, ", echi, " echi; la traccia più lontana a ", lontana / 1000.0, " km, l'eco più vicina a ", eco_vicina / 1000.0, " km");
    CHECK(aperte == 10);
    CHECK(echi == 4);
    // le dieci sono le più pericolose: a pari velocità, le più vicine
    CHECK(lontana < eco_vicina);
    // la velocità stimata da due battute: verso sud a 250 m/s, entro l'errore della cella
    for (const TracciaBordo& t : r.tracce())
        if (t.stato == StatoTraccia::insegue) CHECK(t.chiusura_m_s == doctest::Approx(250.0 + 250.0 * std::cos(t.az * G)).epsilon(0.005));
    // in ОБЗ le stesse sono tutte echi, senza traccia
    ComandoRadar o = c;
    o.modo = ModoRadar::obz;
    gira(r, 2.0 * d.quadro_s(1, 2), o, b);
    CHECK(std::none_of(r.tracce().begin(), r.tracce().end(), [](const TracciaBordo& t) { return t.stato == StatoTraccia::insegue; }));
    CHECK(r.tracce().size() == 14);
    // un bersaglio che sparisce: in СНП la traccia va in memoria e poi si perde
    gira(r, 4.0 * d.quadro_s(1, 2), c, b);
    b.erase(b.begin());
    gira(r, 1.2 * d.quadro_s(1, 2), c, b);
    CHECK(std::any_of(r.tracce().begin(), r.tracce().end(), [](const TracciaBordo& t) { return t.vero == 7001 && t.stato == StatoTraccia::memoria; }));
    gira(r, 3.0 * d.quadro_s(1, 2), c, b);
    CHECK(std::none_of(r.tracce().begin(), r.tracce().end(), [](const TracciaBordo& t) { return t.vero == 7001; }));
}

TEST_CASE("radar di bordo: РНП tiene un bersaglio solo e ne misura la distanza a ±10 m; oltre la portata d'aggancio no; memoria 3 s e perdita") {
    const DatiRadarBordo d = dati();
    const ComandoRadar c = izl(d, ModoRadar::snp);
    RadarBordo r = caldo(d, c);
    std::vector<BersaglioAria> b{aereo(30000.0, 5.0, 0.0, 180.0, 7001), aereo(34000.0, -8.0, 1.0, 180.0, 7002), aereo(70000.0, 15.0, 0.0, 180.0, 7003)};
    gira(r, 3.0 * d.quadro_s(1, 2), c, b);
    REQUIRE(r.tracce().size() == 3);
    int n1 = 0, n3 = 0;
    for (const TracciaBordo& t : r.tracce()) (t.vero == 7001 ? n1 : t.vero == 7003 ? n3 : n1) = t.vero == 7002 ? n1 : t.numero;
    // la traccia a 70 km si scopre (80) ma non si aggancia (56)
    REQUIRE(r.chiedi_aggancio_traccia(n3, posa_nord()));
    CHECK(r.emette());
    gira(r, d.aggancio_traccia_s + 0.1, c, b);
    CHECK(r.esito() == EsitoRadar::nessun_bersaglio);
    CHECK_FALSE(r.agganciata());
    // quella a 30 km sì: dopo il suo tempo, non prima
    gira(r, 2.0 * d.quadro_s(1, 2), c, b);
    for (const TracciaBordo& t : r.tracce())
        if (t.vero == 7001) n1 = t.numero;
    REQUIRE(r.chiedi_aggancio_traccia(n1, posa_nord()));
    gira(r, d.aggancio_traccia_s - 0.1, c, b);
    CHECK_FALSE(r.agganciata());
    gira(r, 0.2, c, b);
    REQUIRE(r.agganciata());
    CHECK(r.esito() == EsitoRadar::agganciato);
    CHECK(r.stato() == StatoRadar::rnp);
    // un bersaglio solo: gli altri si perdono
    CHECK(r.tracce().size() == 1);
    CHECK(r.agganciata()->vero == 7001);
    CHECK(r.agganciata()->numero == n1);
    CHECK(std::abs(r.agganciata()->distanza_m - 30000.0) <= d.precisione_m + 1e-6);
    CHECK(r.agganciata()->chiusura_m_s == doctest::Approx(250.0 + 250.0 * std::cos(5.0 * G)).epsilon(0.001));
    CHECK(r.agganciata()->ha_velocita);
    // il fascio sta sul bersaglio: lì il lobo principale, altrove i laterali, dietro quasi niente
    CHECK(r.guadagno_verso(posa_nord(), b[0].x, b[0].y, b[0].z) == doctest::Approx(d.eq.guadagno_dbi));
    CHECK(r.guadagno_verso(posa_nord(), b[1].x, b[1].y, b[1].z) == doctest::Approx(d.eq.guadagno_dbi + d.eq.lobi_laterali_db));
    CHECK(r.guadagno_verso(posa_nord(), 0.0, -20000.0, 5000.0) == doctest::Approx(d.eq.guadagno_dbi + d.dietro_db));
    // il bersaglio vira al traverso: nella tacca, memoria; entro 3 s torna incontro e si riprende
    b[0] = aereo(30000.0, 5.0, 0.0, 90.0, 7001);
    gira(r, 1.0, c, b);
    REQUIRE(r.agganciata());
    CHECK(r.agganciata()->stato == StatoTraccia::memoria);
    CHECK(r.emette());
    b[0] = aereo(30000.0, 5.0, 0.0, 180.0, 7001);
    gira(r, 0.5, c, b);
    REQUIRE(r.agganciata());
    CHECK(r.agganciata()->stato == StatoTraccia::agganciato);
    // di nuovo al traverso, e ci resta: dopo 3 s l'aggancio è perso e il radar torna a cercare
    b[0] = aereo(30000.0, 5.0, 0.0, 90.0, 7001);
    gira(r, d.memoria_s - 0.2, c, b);
    CHECK(r.agganciata());
    gira(r, 0.4, c, b);
    CHECK_FALSE(r.agganciata());
    CHECK(r.esito() == EsitoRadar::perso);
    gira(r, 0.1, c, b);
    CHECK(r.stato() == StatoRadar::scoperta);
    // oltre i 60°/s l'antenna non gli sta dietro
    b[0] = aereo(3000.0, 0.0, 0.0, 180.0, 7001);
    r.chiedi_aggancio(0.0, 0.0, 2.5, 0.1);
    gira(r, 0.3, c, b);
    REQUIRE(r.agganciata());
    for (int i = 1; i <= 30; ++i) {
        b[0] = aereo(3000.0, 1.5 * i, 0.0, 180.0, 7001);   // 90°/s
        r.passo(DT, posa_nord(), VEL_NORD, c, b, {});
    }
    REQUIRE(r.agganciata());
    CHECK(r.agganciata()->stato == StatoTraccia::memoria);
    // lasciato, niente
    r.lascia();
    CHECK_FALSE(r.agganciata());
}

TEST_CASE("radar di bordo: ВС col radar aggancia da solo chi resta nella fascia; in ГОТ un aggancio chiesto fa emettere, e finito tace") {
    const DatiRadarBordo d = dati();
    ComandoRadar c = izl(d);
    c.vs = true;
    RadarBordo r = caldo(d, c);
    // nella fascia di 3°, da −10° a +50°: a 8 km e 20° sopra l'asse, forte: in un secondo
    std::vector<BersaglioAria> b{aereo(8000.0, 0.5, 20.0, 180.0, 7001), aereo(8000.0, 6.0, 5.0, 180.0, 7002)};
    gira(r, 0.9, c, b);
    CHECK_FALSE(r.agganciata());
    gira(r, 0.3, c, b);
    REQUIRE(r.agganciata());
    CHECK(r.agganciata()->vero == 7001);
    r.lascia();
    // fuori dalla fascia nessuno
    b.erase(b.begin());
    gira(r, 4.0, c, b);
    CHECK_FALSE(r.agganciata());
    // ГОТ: zitto; un aggancio chiesto lo fa emettere per quel bersaglio; lasciato, tace di nuovo
    ComandoRadar g = izl(d);
    g.leva = 1;
    gira(r, 1.0, g, b);
    CHECK_FALSE(r.emette());
    REQUIRE(r.chiedi_aggancio(6.0, 5.0, d.fascio_deg, d.da_irst_s));
    gira(r, 0.2, g, b);
    CHECK(r.emette());
    CHECK(r.stato() == StatoRadar::aggancia);
    gira(r, 0.5, g, b);
    REQUIRE(r.agganciata());
    CHECK(r.emette());
    r.lascia();
    gira(r, 0.1, g, b);
    CHECK_FALSE(r.emette());
    CHECK(r.stato() == StatoRadar::pronto);
}

TEST_CASE("radar di bordo: i passaggi fra i sensori coi loro tempi, e mai verso terra") {
    // IRST → radar 0,5 s; radar → IRST e casco → radar 0,75 s (08 §3.5)
    CHECK(passaggio(Sorgente::irst, Sorgente::radar, Genere::aria, true, true).possibile);
    CHECK(passaggio(Sorgente::irst, Sorgente::radar, Genere::aria, true, true).tempo_s == doctest::Approx(0.5));
    CHECK(passaggio(Sorgente::radar, Sorgente::irst, Genere::aria, true, true).tempo_s == doctest::Approx(0.75));
    CHECK(passaggio(Sorgente::casco, Sorgente::radar, Genere::aria, true, true).tempo_s == doctest::Approx(0.75));
    // radar → terra non si passa: nessun modo aria-superficie
    const PassaggioSensori t = passaggio(Sorgente::radar, Sorgente::torretta, Genere::terra, true, true);
    CHECK_FALSE(t.possibile);
    CHECK(t.motivo.find("NON VEDE A TERRA") != std::string::npos);
    CHECK_FALSE(passaggio(Sorgente::torretta, Sorgente::radar, Genere::terra, true, true).possibile);
    CHECK_FALSE(passaggio(Sorgente::hud, Sorgente::radar, Genere::terra, true, true).possibile);
    // senza la regola il radar non c'è, come alla 0.79
    CHECK_FALSE(passaggio(Sorgente::irst, Sorgente::radar, Genere::aria, true).possibile);
    CHECK(passaggio(Sorgente::irst, Sorgente::radar, Genere::aria, true).motivo == "RADAR: NON COLLEGATO");
    CHECK_FALSE(sensore_presente(Sorgente::radar, true));
    CHECK(sensore_presente(Sorgente::radar, true, true));
}

TEST_CASE("radar nel volo: PUL collegato, parte spento; il radar scopre, la lista aria e l'HUD hanno le sue tracce; AGGANCIO e la distanza Р") {
    VoloProva v(DATI);
    in_volo(v);
    REQUIRE(v.radar_c_e());
    CHECK(v.pul() == 0);
    CHECK_FALSE(v.radar_bordo_emette());
    // il pulsante PUL della console destra: SP, GOT, IZL a giro
    ComandiBanco cv;
    cv.vista = "console_d";
    v.passo(cv, DT);
    const PuntoTela pul = punto_comando(v.cockpit(), "console_d", "radar_pannello", "pul");
    ComandiBanco clic;
    clic.clic = {ClicSchermo::Tipo::sinistro, pul.x, pul.y};
    v.passo(clic, DT);
    CHECK(v.pul() == 1);
    CHECK(nel_registro(v, "PUL: ГОТ"));
    v.passo(clic, DT);
    CHECK(v.pul() == 2);
    CHECK(nel_registro(v, "PUL: ИЗЛ"));
    v.passo(clic, DT);
    CHECK(v.pul() == 0);
    CHECK(nel_registro(v, "PUL: RADAR SPENTO"));
    v.passo(clic, DT), v.passo(clic, DT);
    REQUIRE(v.pul() == 2);
    cv.vista = "frontale";
    v.passo(cv, DT);
    // due caccia incontro a 75 e 60 km, uno che va via a 20 km
    v.aggiungi_aereo_prova(davanti(v, 75000.0, 1.5, 0.0, 7001, true), "F16", "", 5.0);
    v.aggiungi_aereo_prova(davanti(v, 60000.0, -1.5, 0.2, 7002, true), "F16", "", 5.0);
    v.aggiungi_aereo_prova(davanti(v, 20000.0, 4.0, 0.5, 7003), "F16", "", 5.0);
    passi(v, 20.0);
    CHECK_FALSE(v.radar_bordo_emette());   // si scalda
    CHECK(v.radar_bordo().stato() == StatoRadar::riscalda);
    passi(v, 11.0);
    CHECK(v.radar_bordo_emette());
    CHECK(v.emette());
    CHECK(nel_registro(v, "RADAR: EMETTE"));
    CHECK(v.modo_hud() == VoloProva::ModoHud::att_voz);
    passi(v, 9.0);
    // in ОБЗ: tre echi, con la distanza; nella lista aria sono del radar
    const auto lista = v.lista_aria(VoloProva::ARIA_TUTTI);
    REQUIRE(lista.size() == 3);
    for (const auto& a : lista) {
        CHECK(a.radar);
        CHECK(a.stato == StatoTraccia::cerca);
        CHECK(a.distanza == Distanza::misurata);
        CHECK(a.identita == '?');
        CHECK(a.classe.empty());
    }
    foto(v, "hud_radar_obz");
    // СНП dal menu del radar della pagina ВОЗД.: MEN, MEN, MOD
    ComandiBanco c0;
    v.premi_tasto_mfd_prova(0, VoloProva::MET, c0, VoloProva::RCS);
    REQUIRE(v.pagina(0) == VoloProva::VOZD);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 9);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 9);
    CHECK(v.menu_aria() == 2);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 5);
    CHECK(v.modo_radar() == ModoRadar::snp);
    passi(v, 12.0);
    int aperte = 0, n2 = 0;
    for (const TracciaBordo& t : v.radar_bordo().tracce()) {
        aperte += t.stato == StatoTraccia::insegue;
        if (t.vero == 7002) n2 = t.numero;
    }
    CHECK(aperte == 3);
    REQUIRE(n2 > 5000);
    foto(v, "hud_radar_snp");
    foto(v, "pagina_vozd_quadro_snp");
    // SEC e BAR cambiano settore e barre
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 6);
    CHECK(v.settore_radar() == 2);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 7);
    CHECK(v.barre_radar() == 0);
    v.prova_radar(ModoRadar::snp, 1, 2);
    passi(v, 9.0);
    // l'aggancio della traccia scelta, dalla lista (MEN torna alla lista, SEL fino alla traccia, AGG)
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 9);
    CHECK(v.menu_aria() == 0);
    for (int k = 0; k < 6 && v.aria_scelta() != n2; ++k) v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 7);
    for (const TracciaBordo& t : v.radar_bordo().tracce())
        if (t.vero == 7002) n2 = t.numero;
    for (int k = 0; k < 6 && v.aria_scelta() != n2; ++k) v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 7);
    REQUIRE(v.aria_scelta() == n2);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 8);
    passi(v, 1.2);
    REQUIRE(v.radar_bordo().agganciata());
    CHECK(v.radar_bordo().agganciata()->vero == 7002);
    CHECK(nel_registro(v, "RADAR: AGGANCIATO · РНП"));
    // il designato d'aria viene dal radar, con la distanza a ±10 m
    const Designato des = v.designato_aria();
    REQUIRE(des.valido);
    CHECK(des.da == Sorgente::radar);
    CHECK(des.genere == Genere::aria);
    CHECK(des.errore_m == doctest::Approx(10.0));
    const auto tr = v.traccia_aria();
    REQUIRE(tr);
    CHECK(tr->sorgente == Sorgente::radar);
    CHECK(tr->stato == StatoTraccia::agganciato);
    CHECK(tr->distanza == Distanza::misurata);
    // chi è agganciato lo «sa»: il gancio per il nodo 82
    CHECK(v.agganciati_dal_radar().count(7002) == 1);
    CHECK(v.agganciati_dal_radar().at(7002) > 0.0);
    CHECK(v.radar_aggancio_s() > 0.0);
    foto(v, "hud_radar_rnp");
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 9);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 9);
    foto(v, "pagina_vozd_quadro_rnp");
    // dopo due secondi d'aggancio il radar dà la classe, mai il tipo
    passi(v, 2.5);
    const auto dopo = v.lista_aria(VoloProva::ARIA_TUTTI);
    REQUIRE(dopo.size() == 1);
    CHECK(dopo[0].classe == "caccia");
    // AGGANCIO di nuovo lascia; il radar torna a cercare
    premi(v, &ComandiBanco::aggancio);
    CHECK_FALSE(v.radar_bordo().agganciata());
    CHECK(nel_registro(v, "RADAR: AGGANCIO LASCIATO"));
    passi(v, 0.2);
    CHECK(v.radar_bordo().stato() == StatoRadar::scoperta);
    // ЗРП: senza missili aria-aria non c'è zona
    CHECK_FALSE(v.zona_lancio());
    // spento: tace, e le tracce se ne vanno
    v.prova_pannello("pul", 0);
    passi(v, 0.5);
    CHECK_FALSE(v.radar_bordo_emette());
    CHECK(v.lista_aria(VoloProva::ARIA_TUTTI).empty());
}

TEST_CASE("radar nel volo: IRST → radar in 0,5 s per avere la distanza lontano, radar → IRST per tacere, casco → radar; l'IRST prima, e se non vede il radar") {
    ComandiBanco c0;
    {
        // l'IRST aggancia in coda a 12 km: oltre i 3 km del laser non ha la distanza. PAS: al radar, che era in ГОТ e zitto
        VoloProva v(DATI);
        in_volo(v, 1);
        v.prova_pannello("irst", 1);
        passi(v, 31.0);
        REQUIRE(v.radar_bordo().stato() == StatoRadar::pronto);
        v.aggiungi_aereo_prova(davanti(v, 12000.0, 0.0, 1.0, 7001), "F16", "", 5.0);
        premi(v, &ComandiBanco::modo_vicino);
        premi(v, &ComandiBanco::modo_vicino);   // ОПТ
        v.prova_cursore(0.0, 1.0);
        premi(v, &ComandiBanco::aggancio);
        passi(v, 1.0);
        REQUIRE(v.irst().agganciata());
        CHECK(v.irst().agganciata()->distanza_m < 0.0);
        CHECK(v.designato_aria().errore_m < 0.0);   // la direzione sola
        CHECK_FALSE(v.radar_bordo_emette());
        CHECK(v.radar_emesso_s() == 0.0);
        v.comando_passaggio_sensori();
        CHECK(nel_registro(v, "IRST → RADAR: EMETTE"));
        passi(v, 0.4);
        CHECK_FALSE(v.radar_bordo().agganciata());
        CHECK(v.radar_bordo_emette());   // da lì si emette
        passi(v, 0.2);
        REQUIRE(v.radar_bordo().agganciata());
        CHECK(v.designato_aria().da == Sorgente::radar);
        CHECK(v.designato_aria().errore_m == doctest::Approx(10.0));
        // radar → IRST: l'IRST lo vede (lo teneva): il radar lascia e il PUL torna su ГОТ
        v.irst_prova_lascia();
        passi(v, 0.1);
        v.comando_passaggio_sensori();
        CHECK(nel_registro(v, "RADAR → IRST"));
        passi(v, 0.5);
        CHECK(v.radar_bordo().agganciata());
        CHECK_FALSE(v.irst().agganciata());
        passi(v, 0.4);
        REQUIRE(v.irst().agganciata());
        CHECK_FALSE(v.radar_bordo().agganciata());
        CHECK(v.pul() == 1);
        passi(v, 0.1);
        CHECK_FALSE(v.radar_bordo_emette());
        CHECK(nel_registro(v, "RADAR → IRST: IL RADAR TACE"));
        CHECK(v.designato_aria().da == Sorgente::irst);
    }
    {
        // di fronte a 40 km l'IRST non vede (15 km): il radar lo tiene, e il passaggio all'IRST non riesce
        VoloProva v(DATI);
        in_volo(v, 2);
        v.prova_pannello("irst", 1);
        passi(v, 31.0);
        v.aggiungi_aereo_prova(davanti(v, 40000.0, 0.0, 0.0, 7001, true), "F16", "", 5.0);
        premi(v, &ComandiBanco::modo_vicino);
        premi(v, &ComandiBanco::modo_vicino);   // ОПТ sull'asse: l'IRST per primo, poi il radar
        v.prova_cursore(0.0, 0.0);
        premi(v, &ComandiBanco::aggancio);
        passi(v, 0.5);
        CHECK(nel_registro(v, "IRST: NON LO VEDE · AL RADAR"));
        passi(v, 1.6);
        REQUIRE(v.radar_bordo().agganciata());
        CHECK_FALSE(v.irst().agganciata());
        v.comando_passaggio_sensori();
        passi(v, 1.5);
        CHECK(nel_registro(v, "RADAR → IRST: L'IRST NON LO VEDE"));
        CHECK(v.radar_bordo().agganciata());
        CHECK(v.pul() == 2);
    }
    {
        // casco → radar, con l'IRST spento e il radar in ГОТ: 0,75 s
        VoloProva v(DATI);
        in_volo(v, 1);
        passi(v, 31.0);
        for (int i = 0; i < 3; ++i) premi(v, &ComandiBanco::modo_vicino);
        REQUIRE(v.modo_vicino() == ModoVicino::shlem);
        v.aggiungi_aereo_prova(davanti(v, 9000.0, v.anello_casco().az, v.anello_casco().el, 7001), "F16", "", 5.0);
        premi(v, &ComandiBanco::aggancio);
        passi(v, 0.6);
        CHECK_FALSE(v.radar_bordo().agganciata());
        passi(v, 0.3);
        REQUIRE(v.radar_bordo().agganciata());
        CHECK(v.radar_bordo().agganciata()->vero == 7001);
        CHECK(v.radar_bordo_emette());
    }
    {
        // senza un bersaglio agganciato non c'è niente da passare; col radar spento l'IRST non passa
        VoloProva v(DATI);
        in_volo(v, 0);
        v.comando_passaggio_sensori();
        CHECK(nel_registro(v, "PASSAGGIO: NESSUN BERSAGLIO AGGANCIATO"));
    }
}

TEST_CASE("radar nel volo: la sorgente «Р» nella mira del cannone, prima del laser dell'IRST; lasciato il radar torna Л, poi la base") {
    using S = VoloProva::SorgenteDistanza;
    VoloProva v(DATI);
    in_volo(v, 1);
    v.prova_pannello("irst", 1);
    v.prova_aria(true);
    v.prova_pannello("staz", 3);
    v.prova_vpu();
    passi(v, 31.0);
    // senza traccia: la дорожка sulla base
    CHECK(v.mira_cannone().attiva);
    CHECK(v.mira_cannone().sorgente == S::base);
    v.aggiungi_aereo_prova(davanti(v, 900.0, 0.0, 0.0, 7001), "F16", "", 5.0);
    premi(v, &ComandiBanco::modo_vicino);
    premi(v, &ComandiBanco::modo_vicino);   // ОПТ
    v.prova_cursore(0.0, 0.0);
    premi(v, &ComandiBanco::aggancio);
    passi(v, 1.0);
    REQUIRE(v.irst().agganciata());
    CHECK(v.mira_cannone().sorgente == S::laser_irst);
    CHECK(std::string(VoloProva::lettera_sorgente(v.mira_cannone().sorgente)) == "Л");
    // PAS: al radar. La sorgente diventa Р, a ±10 m, con la croce mobile
    v.comando_passaggio_sensori();
    passi(v, 0.7);
    REQUIRE(v.radar_bordo().agganciata());
    CHECK(v.mira_cannone().sorgente == S::radar);
    CHECK(std::string(VoloProva::lettera_sorgente(v.mira_cannone().sorgente)) == "Р");
    CHECK(std::string(VoloProva::nome_sorgente_distanza(S::radar)).size() > 0);
    CHECK(std::abs(v.mira_cannone().distanza_m - 900.0) < 25.0);
    CHECK(v.mira_cannone().croce);
    CHECK(v.radar_atk());
    foto(v, "hud_cannone_radar_r");
    // lasciato il radar resta l'IRST: Л
    premi(v, &ComandiBanco::aggancio);
    passi(v, 0.1);
    CHECK_FALSE(v.radar_bordo().agganciata());
    CHECK(v.mira_cannone().sorgente == S::laser_irst);
    // lasciato anche l'IRST: la base
    premi(v, &ComandiBanco::aggancio);
    passi(v, 0.1);
    CHECK(v.mira_cannone().sorgente == S::base);
    // contro terra il radar non dà niente: nessun modo aria-superficie
    v.prova_aria(false);
    v.prova_pannello("irst", 0);
    passi(v, 0.2);
    CHECK(v.mira_cannone().sorgente != S::radar);
}

TEST_CASE("radar nel volo: l'emissione la sentono gli ascoltatori, di più nel lobo principale e in aggancio; spento nessuno; nel debriefing e fra le prove") {
    // verso la Wasserkuppe da ovest, a 20 km e a vista
    const auto prepara = [](VoloProva& v, double prua, double lontano_m) {
        const Terreno& ter = v.terreno();
        REQUIRE(v.difesa());
        v.imposta_sole(290, 11.0, 50.5, 10.0);   // col cielo del calendario: le prove si raccolgono lì
        double wx = 0.0, wy = 0.0;
        ter.metri(50.4976, 9.9363, wx, wy);
        const double x = wx - lontano_m * std::sin(prua * G), y = wy - lontano_m * std::cos(prua * G);
        v.aereo_prova().inizia(x, y, ter.quota(wx, wy) + 1500.0, prua, 236.0, 4650.0);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
    };
    {
        // radar spento, e poi in ГОТ per un minuto: nessuno sente niente
        VoloProva v(DATI);
        prepara(v, 90.0, 40000.0);
        passi(v, 10.0);
        v.prova_pannello("pul", 1);
        passi(v, 45.0);
        CHECK(v.radar_bordo().stato() == StatoRadar::pronto);
        for (const auto& a : v.difesa()->ascoltatori()) CHECK(a.radar_s == 0.0);
        CHECK(v.radar_emesso_s() == 0.0);
        CHECK_FALSE(v.prove().ha_chiave("elint_radar:"));
    }
    {
        // ИЗЛ in scoperta, la Wasserkuppe davanti nel settore: la sente a ogni secondo, la identifica, ed è una prova; il debriefing lo scrive
        VoloProva v(DATI);
        prepara(v, 90.0, 60000.0);
        Missione mi(DatiMissione::carica(DATI + "/missioni/porta_aperta.toml", v.terreno()));
        v.prova_pannello("pul", 2);
        for (int i = 0; i < 60 * 45; ++i) {
            v.passo({}, DT);
            mi.passo(v, DT);
        }
        const Ascoltatore& w = v.difesa()->ascoltatori()[0];
        MESSAGE(w.nome, ": ", w.radar_s, " s di radar su ", v.radar_emesso_s(), " s d'emissione");
        CHECK(v.radar_emesso_s() == doctest::Approx(15.0).epsilon(0.05));
        CHECK(w.radar_s >= 13.0);
        CHECK(w.radar_s <= 16.0);
        CHECK(w.radar_aggancio_s == 0.0);
        CHECK(w.radar_identificato);
        CHECK(w.cosa == "il radar di bordo");
        CHECK(v.prove().ha_chiave("elint_radar:"));
        const auto ha = [&](const std::string& t) { return std::any_of(mi.eventi().begin(), mi.eventi().end(), [&t](const auto& e) { return e.testo.find(t) != std::string::npos; }); };
        CHECK(ha("Radar di bordo: emette"));
        CHECK(ha("Radar di bordo ascoltato: " + w.nome));
        const auto oss = mi.osservazioni();
        CHECK(std::any_of(oss.begin(), oss.end(), [&](const std::string& s) { return s.find("Il radar è stato ascoltato per") != std::string::npos && s.find(w.nome) != std::string::npos; }));
        // spento, non lo sente più
        const double sentito = w.radar_s;
        v.prova_pannello("pul", 0);
        passi(v, 5.0);
        CHECK(v.difesa()->ascoltatori()[0].radar_s == sentito);
    }
    {
        // allontanandosi: la Wasserkuppe è dietro, e a 60 km dai lobi posteriori non arriva niente
        VoloProva v(DATI);
        prepara(v, 270.0, -60000.0);
        v.prova_pannello("pul", 2);
        passi(v, 45.0);
        CHECK(v.radar_emesso_s() > 10.0);
        CHECK(v.difesa()->ascoltatori()[0].radar_s == 0.0);
    }
    // sui lobi laterali, a una distanza dove a piena potenza si sente appena: con POT.RID non si sente più
    const auto laterale = [&](bool ridotta) {
        VoloProva v(DATI);
        const DatiRadarBordo& d = v.dati_radar_bordo();
        const Ascoltatore& w0 = v.difesa()->ascoltatori()[0];
        // la formula a una via: la distanza a cui il lobo laterale a piena potenza arriva 2,4 dB sopra la soglia
        const double bilancio = 10.0 * std::log10(d.eq.potenza_picco_kw * 1.0e6) + d.eq.guadagno_dbi + d.eq.lobi_laterali_db + w0.guadagno_dbi - d.perdite_db - w0.s_min_dbm - 2.4;
        const double r = 0.299792458 / d.eq.f_ghz / (4.0 * std::numbers::pi) * std::pow(10.0, bilancio / 20.0);
        // la Wasserkuppe a 60° dal muso: fuori dal settore di ±25°, davanti
        prepara(v, 30.0, r);
        v.aereo_prova().inizia(v.aereo().stato().x, v.aereo().stato().y, v.aereo().stato().z, 90.0, 236.0, 4650.0);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
        if (ridotta) v.prova_pannello("pot_rid", 1);
        v.prova_pannello("pul", 2);
        passi(v, 40.0);
        CHECK(v.radar_bordo_ridotto() == ridotta);
        MESSAGE("lobi laterali a ", r / 1000.0, " km, ", std::string(ridotta ? "potenza ridotta" : "potenza piena"), ": sentito per ", v.difesa()->ascoltatori()[0].radar_s, " s");
        return v.difesa()->ascoltatori()[0].radar_s;
    };
    CHECK(laterale(false) >= 8.0);
    CHECK(laterale(true) == 0.0);
}

TEST_CASE("radar nel volo: l'avvisatore di un aereo dei nostri sente il radar; uno della NATO è solo segnato come agganciato") {
    VoloProva v(DATI);
    v.imposta_sole(290, 11.0, 50.5, 10.0);
    in_volo(v, 2);
    // un MiG-23 sovietico di Köthen nel settore a 30 km, un F-16 a 25 km
    v.aggiungi_aereo_prova(davanti(v, 30000.0, 8.0, 0.0, 7001, true), "MIG23", "KOETHEN", 6.0);
    v.aggiungi_aereo_prova(davanti(v, 25000.0, -5.0, 0.0, 7002, true), "F16", "", 5.0);
    // 0.81 (D45): la scansione è riferita all'orizzonte, e questi due stanno sull'asse dell'aereo, cioè qualche grado sopra l'orizzonte, e venendo
    // incontro salgono ancora: il centro della ricerca va alzato, come fa un pilota (fino alla 0.80.1 il settore seguiva l'asse e non serviva)
    v.prova_centro_ricerca(0.0, 5.0);
    passi(v, 45.0);
    CHECK(v.avvisatori_amici().count(7001) == 1);
    CHECK(v.avvisatori_amici().count(7002) == 0);
    CHECK(v.avvisatori_amici().at(7001) >= 10.0);
    CHECK(v.prove().ha_chiave("est_elint:avvisatore"));
    CHECK(v.agganciati_dal_radar().empty());
    // agganciato l'F-16 in ОПТ (IRST spento: tocca al radar): lo «sa», ed è scritto; nessuna prova, finché i caccia NATO non hanno un RWR (nodo 82)
    v.togli_aerei_prova();
    v.aggiungi_aereo_prova(davanti(v, 25000.0, 0.0, 0.0, 7002, true), "F16", "", 5.0);
    premi(v, &ComandiBanco::modo_vicino);
    premi(v, &ComandiBanco::modo_vicino);
    v.prova_cursore(0.0, 0.0);
    premi(v, &ComandiBanco::aggancio);
    passi(v, 3.0);
    REQUIRE(v.radar_bordo().agganciata());
    CHECK(v.agganciati_dal_radar().count(7002) == 1);
    CHECK(v.agganciati_dal_radar().at(7002) == doctest::Approx(1.5).epsilon(0.1));
}

TEST_CASE("radar nel volo: IFF PERICOLO collegato; il radar è un apparato: le schegge, il guasto, senza corrente") {
    VoloProva v(DATI);
    v.imposta_sole(290, 11.0, 50.5, 10.0);
    in_volo(v, 2);
    // PERICOLO con l'IFF spento non fa niente; acceso, risponde come aereo in emergenza con qualunque codice
    CHECK_FALSE(v.iff_pericolo());
    ComandiBanco cv;
    cv.vista = "console_d";
    v.passo(cv, DT);
    const PuntoTela pericolo = punto_comando(v.cockpit(), "console_d", "iff", "iff_pericolo");
    ComandiBanco clic;
    clic.clic = {ClicSchermo::Tipo::sinistro, pericolo.x, pericolo.y};
    v.passo(clic, DT);
    CHECK(nel_registro(v, "IFF: PERICOLO INSERITO, MA L'IFF È SPENTO"));
    CHECK_FALSE(v.iff_pericolo());
    v.passo(clic, DT);
    CHECK(nel_registro(v, "IFF: PERICOLO TOLTO"));
    v.iff_prova(1, 033);   // acceso, col codice sbagliato
    v.passo(clic, DT);
    CHECK(nel_registro(v, "IFF: PERICOLO, RISPONDE COME AEREO IN EMERGENZA"));
    CHECK(v.iff_pericolo());
    passi(v, 2.0);
    CHECK(v.iff_pericolo_s() >= 1.9);
    CHECK(v.prove().ha_chiave("est_iff:pericolo"));
    cv.vista = "frontale";
    v.passo(cv, DT);

    // il radar: caldo ed emette
    passi(v, 31.0);
    REQUIRE(v.radar_bordo_emette());
    CHECK(v.salute_radar() == VoloProva::SaluteRadar::sano);
    // le schegge: una su venti lo prende (dal seme). Con duecento è fuori uso, passando per «a tratti»
    v.prova_schegge_radar(200);
    CHECK(nel_registro(v, "RADAR COLPITO: A TRATTI"));
    CHECK(nel_registro(v, "RADAR COLPITO: FUORI USO"));
    CHECK(v.salute_radar() == VoloProva::SaluteRadar::fuori_uso);
    passi(v, 0.2);
    CHECK_FALSE(v.radar_bordo_emette());
    CHECK(v.radar_bordo().stato() == StatoRadar::spento);
    // a tratti: vede meno lontano. Un caccia di 3 m² incontro a 60 km: sano lo vede, a tratti no
    v.prova_salute_radar(VoloProva::SaluteRadar::a_tratti);
    CHECK(v.comando_radar().degradato);
    v.prova_salute_radar(VoloProva::SaluteRadar::sano);
    passi(v, 31.0);
    REQUIRE(v.radar_bordo_emette());
    // con un generatore solo va ancora; senza generatori (a batteria) il radar si spegne, e perde il caldo
    v.avionica_prova().interruttore(Avionica::gen1);
    passi(v, 0.2);
    CHECK(v.radar_bordo_emette());
    v.avionica_prova().interruttore(Avionica::gen2);
    passi(v, 0.2);
    CHECK_FALSE(v.avionica_prova().bus());
    CHECK_FALSE(v.radar_bordo_emette());
    CHECK(v.radar_bordo().stato() == StatoRadar::spento);
    CHECK_FALSE(v.radar_bordo().caldo());
}

TEST_CASE("radar nel volo: con la regola spenta PUL e IFF PERICOLO dicono «NON COLLEGATO», come alla 0.79, e il radar non c'è") {
    VoloProva v(DATI);
    RegoleVolo r;
    r.radar_080 = false;
    v.imposta_regole(r);
    in_volo(v);
    CHECK_FALSE(v.radar_c_e());
    ComandiBanco cv;
    cv.vista = "console_d";
    v.passo(cv, DT);
    const PuntoTela pul = punto_comando(v.cockpit(), "console_d", "radar_pannello", "pul");
    ComandiBanco clic;
    clic.clic = {ClicSchermo::Tipo::sinistro, pul.x, pul.y};
    v.passo(clic, DT);
    CHECK(nel_registro(v, "PUL: NON COLLEGATO"));
    CHECK(v.pul() == 0);
    const PuntoTela pericolo = punto_comando(v.cockpit(), "console_d", "iff", "iff_pericolo");
    clic.clic = {ClicSchermo::Tipo::sinistro, pericolo.x, pericolo.y};
    v.iff_prova(1, 033);
    v.passo(clic, DT);
    CHECK(nel_registro(v, "IFF PERICOLO: NON COLLEGATO"));
    CHECK_FALSE(v.iff_pericolo());
    // anche con la posizione messa a mano, niente radar: non emette, non ha tracce, l'HUD resta com'era
    v.prova_pannello("pul", 2);
    v.aggiungi_aereo_prova(davanti(v, 20000.0, 0.0, 0.0, 7001, true), "F16", "", 5.0);
    const auto prima = v.modo_hud();
    passi(v, 40.0);
    CHECK_FALSE(v.radar_bordo_emette());
    CHECK(v.radar_emesso_s() == 0.0);
    CHECK(v.lista_aria(VoloProva::ARIA_TUTTI).empty());
    CHECK(v.modo_hud() == prima);
    // la pagina ВОЗД.: FIN entra ed esce dallo spostamento della finestra, come alla 0.79; nessun menu del radar
    ComandiBanco c0;
    v.premi_tasto_mfd_prova(0, VoloProva::MET, c0, VoloProva::RCS);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 9);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 9);
    CHECK(v.menu_aria() == 0);
}

TEST_CASE("radar nel volo: due corse uguali col radar acceso sono uguali bit per bit, col cielo del calendario") {
    const auto corsa = [](std::vector<double>& fuori) {
        VoloProva v(DATI);
        v.imposta_sole(290, 11.0, 50.5, 10.0);
        in_volo(v, 2);
        v.prova_radar(ModoRadar::snp, 2, 2);
        for (int i = 0; i < 6; ++i) v.aggiungi_aereo_prova(davanti(v, 15000.0 + 9000.0 * i, -30.0 + 12.0 * i, 0.5 * i - 1.0, 7001 + i, i % 2 == 0), "F16", "", 5.0);
        passi(v, 60.0);
        fuori.push_back(static_cast<double>(v.radar_bordo().tracce().size()));
        for (const TracciaBordo& t : v.radar_bordo().tracce()) fuori.insert(fuori.end(), {static_cast<double>(t.numero), static_cast<double>(t.vero), t.az, t.el, t.distanza_m, t.eta_s, t.rapporto, t.vx, t.vy, t.qualita});
        v.prova_cursore(0.0, 0.0);
        premi(v, &ComandiBanco::modo_vicino);
        premi(v, &ComandiBanco::modo_vicino);
        premi(v, &ComandiBanco::aggancio);
        passi(v, 5.0);
        for (const TracciaBordo& t : v.radar_bordo().tracce()) fuori.insert(fuori.end(), {static_cast<double>(t.numero), static_cast<double>(t.vero), t.az, t.el, t.distanza_m, t.eta_s, t.rapporto});
        fuori.push_back(static_cast<double>(v.radar_bordo().impronta() >> 12));
        fuori.push_back(v.radar_emesso_s());
        fuori.push_back(static_cast<double>(v.radar_bordo().quadri()));
        const auto& s = v.aereo().stato();
        fuori.insert(fuori.end(), {s.x, s.y, s.z});
    };
    std::vector<double> a, b;
    corsa(a);
    corsa(b);
    MESSAGE("tracce dopo 60 s di СНП sul settore largo: ", a[0], "; valori confrontati: ", a.size());
    CHECK(a[0] >= 3.0);
    REQUIRE(a.size() == b.size());
    CHECK(a == b);
}

TEST_CASE("radar nel volo: l'HUD in ATT-VOZ col radar e la pagina ВОЗД. col quadro stanno nel vetro e nell'MFD, senza scritte sovrapposte, anche con un avviso lungo") {
    VoloProva v(DATI);
    in_volo(v, 2);
    v.prova_pannello("irst", 1);
    v.prova_pannello("iff_modo", 1);
    for (int i = 0; i < 14; ++i) v.aggiungi_aereo_prova(davanti(v, 9000.0 + 2500.0 * i, -11.0 + 1.7 * i, (i % 5) - 1.0, 7001 + i, i % 3 != 0), i == 3 ? "MIG23" : "F16", i == 3 ? "KOETHEN" : "", 5.0);
    ComandiBanco c0;
    v.premi_tasto_mfd_prova(0, VoloProva::MET, c0, VoloProva::RCS);
    REQUIRE(v.pagina(0) == VoloProva::VOZD);
    passi(v, 36.0);
    REQUIRE(v.radar_bordo_emette());
    Tela t;
    int pagine = 0, hud = 0;
    const auto controlla_hud = [&] {
        v.disegna(t, 1.0, {});
        const auto& s = v.scritte_hud();
        REQUIRE_FALSE(s.empty());
        for (std::size_t i = 0; i < s.size(); ++i) {
            CAPTURE(s[i].testo);
            if (s[i].f) CHECK(s[i].r.x >= v.vetro_hud().x);
            if (s[i].f) CHECK(s[i].r.x + s[i].r.w <= v.vetro_hud().x + v.vetro_hud().w);
            CHECK_FALSE(urta(s[i].r, v.fascia_prue_hud()));
            for (std::size_t j = i + 1; j < s.size(); ++j) {
                CAPTURE(s[j].testo);
                CHECK_FALSE(urta(s[i].r, s[j].r));
            }
            if (!s[i].f) continue;
            for (const auto& sc : v.scale_hud()) {
                CAPTURE(sc.nome);
                CHECK_FALSE(urta(s[i].r, sc.r));
            }
            for (const auto& n : v.numeri_beccheggio_hud()) CHECK_FALSE(urta(s[i].r, n.r));
        }
        ++hud;
    };
    const auto controlla_pagina = [&] {
        v.azzera_righe_fuori_pagina();
        v.disegna_pagina_aria_prova();
        CHECK(v.righe_fuori_pagina() == 0);
        ++pagine;
    };
    const std::string lungo = "IFF: INTERROGAZIONE 12 · TRACCE 10 · RISPOSTE 10 · EMETTE";
    const auto scritta = [&](const std::string& che) {
        const auto& s = v.scritte_hud();
        return std::any_of(s.begin(), s.end(), [&che](const auto& q) { return q.testo.find(che) != std::string::npos; });
    };
    // ОБЗ e СНП, ogni settore e ogni numero di barre, nei tre menu della pagina; POT.RID; un avviso lungo
    for (const ModoRadar m : {ModoRadar::obz, ModoRadar::snp})
        for (int se = 0; se < 3; ++se)
            for (int ba = 0; ba < 3; ++ba) {
                v.prova_radar(m, se, ba);
                passi(v, 3.0);
                for (int menu = 0; menu < 3; ++menu) {
                    v.prova_menu_aria(menu);
                    controlla_pagina();
                }
                controlla_hud();
                CHECK(scritta("РЛС ИЗЛ"));   // l'emissione si legge
                CHECK(scritta(nome_modo_radar(m)));
                v.prova_avviso(lungo);
                controlla_hud();
            }
    // col centro della ricerca agli angoli
    for (const auto& q : {std::array<double, 2>{-90.0, -40.0}, std::array<double, 2>{90.0, 60.0}}) {
        v.prova_centro_ricerca(q[0], q[1]);
        passi(v, 1.0);
        for (int menu = 0; menu < 3; ++menu) {
            v.prova_menu_aria(menu);
            controlla_pagina();
        }
    }
    v.prova_centro_ricerca(0.0, 0.0);
    v.prova_radar(ModoRadar::snp, 1, 2);
    passi(v, 9.0);
    premi(v, &ComandiBanco::iff);
    // i modi vicini col radar: ВС, ОПТ, ШЛЕМ; senza aggancio e con l'aggancio (dell'IRST o del radar), e con un avviso lungo
    for (int m = 0; m < 3; ++m) {
        premi(v, &ComandiBanco::modo_vicino);
        CAPTURE(m);
        REQUIRE(v.modo_hud() == VoloProva::ModoHud::att_voz);
        controlla_hud();
        premi(v, &ComandiBanco::aggancio);
        passi(v, 3.2);
        controlla_hud();
        v.prova_avviso(lungo);
        controlla_hud();
        for (int menu = 0; menu < 3; ++menu) {
            v.prova_menu_aria(menu);
            controlla_pagina();
        }
        if (v.irst().agganciata()) {
            // passato al radar: tutti e due agganciati, РНП e poi АТК col cannone
            v.comando_passaggio_sensori();
            passi(v, 0.8);
            controlla_hud();
            if (v.radar_bordo().agganciata()) CHECK(scritta("РНП"));
            v.prova_avviso(lungo);
            controlla_hud();
            v.prova_menu_aria(2);
            controlla_pagina();
        }
        if (v.radar_bordo().agganciata()) premi(v, &ComandiBanco::aggancio);
        if (v.irst().agganciata()) premi(v, &ComandiBanco::aggancio);
        passi(v, 0.2);
    }
    // la pagina RCS con «РЛС IN EMISSIONE»: si disegna senza uscire (istantanea)
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, VoloProva::RCS);
    REQUIRE(v.pagina(0) == VoloProva::RCS);
    v.disegna(t, 1.0, {});
    foto(v, "pagina_rcs_emissione");
    MESSAGE("pagine ВОЗД. controllate: ", pagine, "; HUD col radar: ", hud);
}
