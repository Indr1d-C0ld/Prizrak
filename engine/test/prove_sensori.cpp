#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <string>
#include <vector>

#include "aggancio.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "irst.hpp"
#include "replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// I sensori passivi aria-aria (nodo 78, regola sensori_078): la firma infrarossa degli aerei del mondo, l'IRST sul modello dell'OLS-27 con le sue
// portate, le nubi, il Sole, i falsi bersagli, il telemetro laser, la velocità d'inseguimento e la memoria; i modi di combattimento vicino ВС,
// ОПТ, ШЛЕМ e Фи0 col casco ai suoi limiti; l'interrogazione IFF Parol'; la lista aria coi filtri e la pagina ВОЗД.; l'HUD in ATT-VOZ.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;

bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
bool urta(const Rettangolo& a, const Rettangolo& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }

struct Dati {
    DatiIrst irst = DatiIrst::carica(DATI + "/sensori/irst.toml");
    FirmeIR firme = FirmeIR::carica(DATI + "/sensori/firma_ir.toml");
    DatiIff iff = DatiIff::carica(DATI + "/sensori/iff_parol.toml");
};

// chi guarda: a 5000 m, in volo livellato verso nord
PosaIrst posa_nord(double z = 5000.0) { return {{0.0, 0.0, z}, {0, 1, 0}, {1, 0, 0}, {0, 0, -1}}; }

// un caccia a regime militare e Mach 0,9, a quella distanza e a quegli angoli dall'asse di chi guarda verso nord; `di_coda`: va via, se no viene incontro
SorgenteIR caccia(const Dati& d, double dist_m, double az_deg = 0.0, double el_deg = 0.0, bool di_coda = true, int id = 5000, double z0 = 5000.0) {
    SorgenteIR s;
    s.id = id;
    const double ce = std::cos(el_deg * G);
    s.x = dist_m * ce * std::sin(az_deg * G), s.y = dist_m * ce * std::cos(az_deg * G), s.z = z0 + dist_m * std::sin(el_deg * G);
    const double v = 0.9 * 340.294 * std::sqrt((288.15 - 0.0065 * s.z) / 288.15);
    s.avanti = {0.0, di_coda ? 1.0 : -1.0, 0.0};
    s.vx = 0.0, s.vy = s.avanti[1] * v, s.vz = 0.0;
    s.classe = d.firme.classe("caccia");
    s.regime = 1.0;
    s.apertura_m = 13.0;
    return s;
}
AmbienteIrst limpido() {
    AmbienteIrst a;
    a.visibilita_m = 30000.0;
    return a;
}

// in volo a 5000 m verso est, SAU in quota, IRST acceso
void in_volo(VoloProva& v, bool irst = true) {
    v.imposta_partenza(50.18, 9.60, 5000.0, 90.0);
    ComandiBanco c;
    c.volo.quota = true;
    v.passo(c, DT);
    for (int i = 0; i < 3 * 60; ++i) v.passo({}, DT);
    if (irst) v.prova_pannello("irst", 1);
}
// un caccia davanti al Prizrak, a quella distanza e a quegli angoli dal suo asse, con la sua stessa velocità: resta lì
SorgenteIR davanti(const VoloProva& v, double dist_m, double az_deg, double el_deg, int id) {
    const auto& s = v.aereo().stato();
    const double ce = std::cos(el_deg * G);
    const auto d = v.aereo().verso_mondo({ce * std::cos(az_deg * G), ce * std::sin(az_deg * G), -std::sin(el_deg * G)});
    auto vel = v.aereo().verso_mondo({s.u, s.v, s.w});
    vel[0] += v.aereo().vento()[0], vel[1] += v.aereo().vento()[1];
    SorgenteIR q;
    q.id = id;
    q.x = s.x + d[0] * dist_m, q.y = s.y + d[1] * dist_m, q.z = s.z + d[2] * dist_m;
    q.vx = vel[0], q.vy = vel[1], q.vz = vel[2];
    const double vo = std::max(std::hypot(vel[0], vel[1]), 1.0);
    q.avanti = {vel[0] / vo, vel[1] / vo, 0.0};
    q.regime = 1.0;
    q.apertura_m = 13.0;
    return q;
}
void passi(VoloProva& v, double secondi, const ComandiBanco& c = {}) {
    for (int i = 0; i < static_cast<int>(std::lround(secondi * 60.0)); ++i) v.passo(c, DT);
}
void premi(VoloProva& v, bool ComandiBanco::*quale) {
    ComandiBanco c;
    c.*quale = true;
    v.passo(c, DT);
}
// PRIZRAK_FOTO_078=cartella: le istantanee della consegna
void foto(VoloProva& v, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_078");
    if (!c) return;
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
}
}  // namespace

TEST_CASE("sensori: la firma infrarossa per classe, aspetto, regime e velocità, dai dati") {
    const Dati d;
    const int c = d.firme.classe("caccia");
    REQUIRE(c >= 0);
    // il caccia a regime militare e Mach 0,9: 1000 W/sr in coda (la taratura dell'OLS-27), molto meno di fronte
    CHECK(d.firme.intensita(c, 180.0, 1.0, 0.9) == doctest::Approx(1000.0));
    CHECK(d.firme.intensita(c, 0.0, 1.0, 0.9) == doctest::Approx(37.0));
    CHECK(d.firme.intensita(c, 90.0, 1.0, 0.9) == doctest::Approx(340.0));
    // fra gli aspetti si va in linea retta; col regime sale, e col postbruciatore si vede anche di fronte
    CHECK(d.firme.intensita(c, 135.0, 1.0, 0.9) == doctest::Approx(670.0));
    CHECK(d.firme.intensita(c, 180.0, 0.0, 0.9) < d.firme.intensita(c, 180.0, 0.6, 0.9));
    CHECK(d.firme.intensita(c, 180.0, 0.6, 0.9) < d.firme.intensita(c, 180.0, 1.0, 0.9));
    CHECK(d.firme.intensita(c, 180.0, 2.0, 0.9) > 5.0 * d.firme.intensita(c, 180.0, 1.0, 0.9));
    CHECK(d.firme.intensita(c, 0.0, 2.0, 0.9) > 10.0 * d.firme.intensita(c, 0.0, 1.0, 0.9));
    // la velocità scalda la pelle: fermo resta il motore solo
    CHECK(d.firme.intensita(c, 0.0, 1.0, 0.0) == doctest::Approx(12.0));
    CHECK(d.firme.intensita(c, 0.0, 1.0, 1.5) > d.firme.intensita(c, 0.0, 1.0, 0.9));
    // le classi: i tipi del traffico hanno la loro, uno sconosciuto quella di serie; un elicottero è molto meno di un aereo di linea
    CHECK(d.firme.classe_di("MIG23") == c);
    CHECK(d.firme.classe_di("F15") == c);
    CHECK(d.firme.classi[static_cast<std::size_t>(d.firme.classe_di("B742"))].filtro == "grandi");
    CHECK(d.firme.classi[static_cast<std::size_t>(d.firme.classe_di("MI24"))].filtro == "elicotteri");
    CHECK(d.firme.classe_di("TIPO CHE NON C'È") == d.firme.di_serie);
    CHECK(d.firme.intensita(d.firme.classe_di("UH1"), 180.0, 0.6, 0.15) < 0.1 * d.firme.intensita(d.firme.classe_di("B742"), 180.0, 0.6, 0.8));
    CHECK(mach_a(340.294, 0.0) == doctest::Approx(1.0));
    CHECK(mach_a(295.0, 11000.0) == doctest::Approx(1.0).epsilon(0.01));
}

TEST_CASE("sensori: la portata dell'IRST in coda e di fronte è quella dell'OLS-27, con l'aria limpida; foschia e pioggia l'accorciano") {
    const Dati d;
    const DatiIrst& q = d.irst;
    const int c = d.firme.classe("caccia");
    const double limpida = q.estinzione_km(q.quota_rif_m, q.visibilita_rif_m, 0.0);
    const double coda = q.portata_km(d.firme.intensita(c, 180.0, 1.0, 0.9), limpida), fronte = q.portata_km(d.firme.intensita(c, 0.0, 1.0, 0.9), limpida);
    MESSAGE("aria limpida a 5000 m (", limpida, "/km): coda ", coda, " km, fronte ", fronte, " km");
    CHECK(coda == doctest::Approx(50.0).epsilon(0.01));     // dossier 33 §3.2 [M]
    CHECK(fronte == doctest::Approx(15.0).epsilon(0.03));   // [M]
    // l'aggancio al 70% della scoperta, senza contare l'aria: con l'aria un po' di più
    const double aggancio = q.portata_km(d.firme.intensita(c, 180.0, 1.0, 0.9), limpida, q.soglia_aggancio());
    CHECK(aggancio > 35.0);
    CHECK(aggancio < 40.0);
    // aria fosca in basso: 5 km di visibilità a 500 m
    const double fosca = q.estinzione_km(500.0, 5000.0, 0.0);
    const double coda_fosca = q.portata_km(1000.0, fosca), fronte_fosca = q.portata_km(37.0, fosca);
    MESSAGE("aria fosca a 500 m (", fosca, "/km): coda ", coda_fosca, " km, fronte ", fronte_fosca, " km");
    CHECK(coda_fosca < 0.5 * coda);
    CHECK(coda_fosca > 10.0);
    CHECK(fronte_fosca < fronte);
    // la pioggia: 0,3–1/km in più [B]
    const double pioggia = q.estinzione_km(500.0, 5000.0, 5.0);
    CHECK(pioggia - fosca == doctest::Approx(0.65));
    CHECK(q.estinzione_km(500.0, 5000.0, 50.0) - fosca == doctest::Approx(1.0));
    CHECK(q.portata_km(1000.0, pioggia) < 0.5 * coda_fosca);
    // in quota l'aria conta meno che in basso; gli ordini di grandezza del dossier 06 §5.2
    CHECK(q.estinzione_km(8000.0, 30000.0, 0.0) < 0.02);
    CHECK(q.estinzione_km(0.0, 23000.0, 0.0) > 0.05);
    CHECK(q.estinzione_km(0.0, 23000.0, 0.0) < 0.15);
}

TEST_CASE("sensori: l'IRST vede in coda fino a 50 km e di fronte fino a 15; una nube, il Sole, il terreno caldo, il muso e il campo") {
    const Dati d;
    Irst irst;
    irst.imposta(d.irst, d.firme, 1986);
    const PosaIrst p = posa_nord();
    AmbienteIrst a = limpido();
    CHECK(irst.vede(p, caccia(d, 48000.0), a).vede());
    CHECK(irst.vede(p, caccia(d, 52000.0), a).motivo == MotivoIrst::debole);
    CHECK(irst.vede(p, caccia(d, 14000.0, 0.0, 0.0, false), a).vede());
    CHECK(irst.vede(p, caccia(d, 16500.0, 0.0, 0.0, false), a).motivo == MotivoIrst::debole);
    // aria fosca in basso: la stessa coda a 22 km non si vede più
    AmbienteIrst fosca = a;
    fosca.visibilita_m = 4000.0;
    CHECK(irst.vede(posa_nord(500.0), caccia(d, 22000.0, 0.0, 0.0, true, 5000, 500.0), a).vede());
    CHECK_FALSE(irst.vede(posa_nord(500.0), caccia(d, 22000.0, 0.0, 0.0, true, 5000, 500.0), fosca).vede());
    // la pioggia sulla linea di vista
    AmbienteIrst piove = a;
    piove.pioggia = [](double, double, double) { return 4.0; };
    CHECK(irst.vede(p, caccia(d, 12000.0), a).vede());
    CHECK_FALSE(irst.vede(p, caccia(d, 12000.0), piove).vede());
    // una nube in mezzo acceca, a qualunque distanza
    AmbienteIrst nube = a;
    nube.nube = [](double, double, double, double, double, double) { return true; };
    CHECK(irst.vede(p, caccia(d, 3000.0), nube).motivo == MotivoIrst::nube);
    // il Sole dietro il bersaglio: dentro i 4° non si vede, a 10° sì
    AmbienteIrst sole = a;
    sole.sole_su = true;
    sole.sole = {0.0, std::cos(2.0 * G), std::sin(2.0 * G)};
    CHECK(irst.vede(p, caccia(d, 5000.0), sole).motivo == MotivoIrst::sole);
    sole.sole = {0.0, std::cos(10.0 * G), std::sin(10.0 * G)};
    CHECK(irst.vede(p, caccia(d, 5000.0), sole).vede());
    // contro il terreno caldo serve più segnale: lo stesso caccia più in basso si scopre più vicino
    const double su = irst.vede(p, caccia(d, 30000.0, 0.0, 3.0), a).rapporto, giu = irst.vede(p, caccia(d, 30000.0, 0.0, -5.0), a).rapporto;
    CHECK(giu < su / 2.0);
    // il campo: ±60° e −15…+60°; sull'asse il muso copre sotto −12,7°, a 12° di lato no
    CHECK(irst.vede(p, caccia(d, 5000.0, 61.0), a).motivo == MotivoIrst::fuori_campo);
    CHECK(irst.vede(p, caccia(d, 5000.0, 59.0), a).vede());
    CHECK(irst.vede(p, caccia(d, 5000.0, 0.0, 61.0), a).motivo == MotivoIrst::fuori_campo);
    CHECK(irst.vede(p, caccia(d, 5000.0, 0.0, -16.0), a).motivo == MotivoIrst::fuori_campo);
    CHECK(irst.vede(p, caccia(d, 5000.0, 0.0, -13.5), a).motivo == MotivoIrst::cellula);
    CHECK(irst.vede(p, caccia(d, 5000.0, 0.0, -12.0), a).vede());
    CHECK(irst.vede(p, caccia(d, 5000.0, 12.0, -14.5), a).vede());
    CHECK(d.irst.el_min_a(0.0) == doctest::Approx(-12.7));
    CHECK(d.irst.el_min_a(-30.0) == doctest::Approx(-15.0));
}

TEST_CASE("sensori: la scansione fa le tracce, l'aggancio ne tiene una; il telemetro laser misura solo dentro i 3 km") {
    const Dati d;
    Irst irst;
    irst.imposta(d.irst, d.firme, 1986);
    const PosaIrst p = posa_nord();
    const AmbienteIrst a = limpido();
    ComandoIrst c;
    c.acceso = true;
    c.finestra = 1;   // MEDIA: 60° × 10°, un giro in 1,5 s
    // spento non vede niente
    ComandoIrst spento = c;
    spento.acceso = false;
    std::vector<SorgenteIR> cielo{caccia(d, 20000.0, 10.0, 0.0, true, 5001), caccia(d, 2000.0, -8.0, 2.0, true, 5002), caccia(d, 5000.0, 20.0, 30.0, true, 5003)};
    for (int i = 0; i < 180; ++i) irst.passo(DT, p, spento, cielo, a);
    CHECK(irst.tracce().empty());
    for (int i = 0; i < 120; ++i) irst.passo(DT, p, c, cielo, a);
    // due nella finestra; la terza è a 30° in alto, fuori dalla finestra media
    REQUIRE(irst.tracce().size() == 2);
    for (const TracciaIrst& t : irst.tracce()) {
        CHECK(t.stato == StatoTraccia::insegue);
        CHECK(t.distanza_m < 0.0);   // nella scansione la direzione sola
        CHECK_FALSE(t.falso());
    }
    // la finestra larga prende anche la terza, in un giro di 18 s
    c.finestra = 0;
    for (int i = 0; i < 60 * 19; ++i) irst.passo(DT, p, c, cielo, a);
    CHECK(irst.tracce().size() == 3);
    // la precisione d'angolo: 5' [M]
    const auto di = [&](int vero) { return *std::find_if(irst.tracce().begin(), irst.tracce().end(), [vero](const TracciaIrst& t) { return t.vero == vero; }); };
    CHECK(std::abs(di(5001).az - 10.0) <= 5.0 / 60.0 + 1e-9);
    CHECK(std::abs(di(5002).el - 2.0) <= 5.0 / 60.0 + 1e-9);
    // aggancio sulla traccia vicina: dopo 0,3 s è agganciata, le altre si perdono, e il laser dà la distanza entro 10 m
    const int vicina = di(5002).numero;
    REQUIRE(irst.chiedi_aggancio_traccia(vicina, p));
    CHECK(irst.in_aggancio());
    for (int i = 0; i < 30; ++i) irst.passo(DT, p, c, cielo, a);
    REQUIRE(irst.agganciata());
    CHECK(irst.esito() == EsitoIrst::agganciato);
    CHECK(irst.agganciata()->numero == vicina);
    CHECK(irst.agganciata()->stato == StatoTraccia::agganciato);
    CHECK(irst.tracce().size() == 1);
    CHECK(std::abs(irst.agganciata()->distanza_m - 2000.0) <= 10.0);
    // lasciata, torna una traccia della scansione
    irst.lascia();
    CHECK_FALSE(irst.agganciata());
    CHECK(irst.tracce().front().stato == StatoTraccia::insegue);
    // a 5 km il laser non arriva: agganciata, ma con la direzione sola. E con il laser fermo, niente distanza nemmeno da vicino
    irst.azzera();
    cielo = {caccia(d, 5000.0, 0.0, 0.0, true, 5004)};
    irst.chiedi_aggancio(0.0, 0.0, 2.5, 0.3);
    for (int i = 0; i < 30; ++i) irst.passo(DT, p, c, cielo, a);
    REQUIRE(irst.agganciata());
    CHECK(irst.agganciata()->distanza_m < 0.0);
    cielo = {caccia(d, 2900.0, 0.0, 0.0, true, 5004)};
    irst.passo(DT, p, c, cielo, a);
    CHECK(irst.agganciata()->distanza_m > 0.0);
    cielo = {caccia(d, 250.0, 0.0, 0.0, true, 5004)};   // sotto i 300 m nemmeno
    irst.passo(DT, p, c, cielo, a);
    CHECK(irst.agganciata()->distanza_m < 0.0);
    ComandoIrst senza_laser = c;
    senza_laser.laser = false;
    cielo = {caccia(d, 2000.0, 0.0, 0.0, true, 5004)};
    irst.passo(DT, p, senza_laser, cielo, a);
    CHECK(irst.agganciata()->distanza_m < 0.0);
    // un cerchio vuoto: nessun bersaglio; un bersaglio troppo debole per l'aggancio (si scopre, ma oltre il 70% della portata) nemmeno
    irst.azzera();
    irst.chiedi_aggancio(30.0, 0.0, 2.5, 0.3);
    for (int i = 0; i < 30; ++i) irst.passo(DT, p, c, cielo, a);
    CHECK(irst.esito() == EsitoIrst::nessun_bersaglio);
    cielo = {caccia(d, 45000.0, 0.0, 0.0, true, 5005)};
    REQUIRE(irst.vede(p, cielo[0], a).vede());
    irst.chiedi_aggancio(0.0, 0.0, 2.5, 0.3);
    for (int i = 0; i < 30; ++i) irst.passo(DT, p, c, cielo, a);
    CHECK_FALSE(irst.agganciata());
}

TEST_CASE("sensori: oltre i 25°/s l'IRST non tiene; la memoria dura 3 s, poi l'aggancio è perso; una nube breve si supera") {
    const Dati d;
    const PosaIrst p = posa_nord();
    AmbienteIrst a = limpido();
    ComandoIrst c;
    c.acceso = true;
    // un caccia a 1500 m che gira attorno a chi guarda a quella velocità angolare
    const auto corsa = [&](double gradi_s, double secondi, EsitoIrst& esito) {
        Irst irst;
        irst.imposta(d.irst, d.firme, 1986);
        double az = 0.0;
        std::vector<SorgenteIR> cielo{caccia(d, 1500.0, az)};
        irst.chiedi_aggancio(0.0, 0.0, 2.5, 0.0);
        irst.passo(DT, p, c, cielo, a);
        REQUIRE(irst.agganciata());
        irst.esito();
        esito = EsitoIrst::niente;
        StatoTraccia ultimo = StatoTraccia::agganciato;
        for (int i = 0; i < static_cast<int>(secondi * 60.0); ++i) {
            az += gradi_s * DT;
            cielo[0] = caccia(d, 1500.0, std::min(az, 55.0));
            irst.passo(DT, p, c, cielo, a);
            if (const EsitoIrst e = irst.esito(); e != EsitoIrst::niente) esito = e;
            if (irst.agganciata()) ultimo = irst.agganciata()->stato;
        }
        return ultimo;
    };
    EsitoIrst e;
    CHECK(corsa(20.0, 2.0, e) == StatoTraccia::agganciato);   // sotto il limite tiene
    CHECK(e == EsitoIrst::niente);
    CHECK(corsa(30.0, 1.0, e) == StatoTraccia::memoria);      // sopra no: memoria
    CHECK(e == EsitoIrst::niente);
    // a 30°/s arriva a 55° e si ferma lì dopo 1,8 s: l'IRST la riprende solo se sta entro 3° da dove la teneva, e non ci sta: dopo 3 s è persa
    corsa(30.0, 4.0, e);
    CHECK(e == EsitoIrst::perso);
    // una nube per 2 s: memoria, senza distanza; poi la nube passa e l'aggancio torna, col bersaglio che è rimasto lì
    Irst irst;
    irst.imposta(d.irst, d.firme, 1986);
    std::vector<SorgenteIR> cielo{caccia(d, 2000.0)};
    irst.chiedi_aggancio(0.0, 0.0, 2.5, 0.0);
    irst.passo(DT, p, c, cielo, a);
    REQUIRE(irst.agganciata());
    CHECK(irst.agganciata()->distanza_m > 0.0);
    AmbienteIrst coperto = a;
    coperto.nube = [](double, double, double, double, double, double) { return true; };
    for (int i = 0; i < 120; ++i) irst.passo(DT, p, c, cielo, coperto);
    REQUIRE(irst.agganciata());
    CHECK(irst.agganciata()->stato == StatoTraccia::memoria);
    CHECK(irst.agganciata()->eta_s == doctest::Approx(2.0).epsilon(0.02));
    CHECK(irst.agganciata()->distanza_m < 0.0);
    irst.passo(DT, p, c, cielo, a);
    CHECK(irst.agganciata()->stato == StatoTraccia::agganciato);
    // la nube resta: a 3 s la memoria finisce
    for (int i = 0; i < 200; ++i) irst.passo(DT, p, c, cielo, coperto);
    CHECK_FALSE(irst.agganciata());
    CHECK(irst.esito() == EsitoIrst::perso);
    CHECK(irst.tracce().empty());
}

TEST_CASE("sensori: il Sole nel campo e le nubi illuminate danno falsi bersagli, dal seme; di notte e a cielo sereno nessuno") {
    const Dati d;
    const PosaIrst p = posa_nord();
    ComandoIrst c;
    c.acceso = true;
    c.finestra = 1;
    const auto gira = [&](const AmbienteIrst& a, std::uint64_t seme, double secondi, std::vector<TracciaIrst>* fuori = nullptr) {
        Irst irst;
        irst.imposta(d.irst, d.firme, seme);
        for (int i = 0; i < static_cast<int>(secondi * 60.0); ++i) irst.passo(DT, p, c, {}, a);
        if (fuori) *fuori = irst.tracce();
        return irst.falsi();
    };
    // sereno e di notte: niente
    AmbienteIrst a = limpido();
    CHECK(gira(a, 1986, 30.0) == 0);
    // il Sole davanti, 3° sopra l'asse: una traccia falsa a ogni giro, dove sta lui
    AmbienteIrst sole = a;
    sole.sole_su = true;
    sole.sole_el_deg = 3.0;
    sole.sole = {0.0, std::cos(3.0 * G), std::sin(3.0 * G)};
    std::vector<TracciaIrst> tracce;
    CHECK(gira(sole, 1986, 10.0, &tracce) >= 5);
    REQUIRE_FALSE(tracce.empty());
    for (const TracciaIrst& t : tracce) {
        CHECK(t.falso());
        CHECK(std::abs(t.az) <= 0.5);
        CHECK(std::abs(t.el - 3.0) <= 0.5);
    }
    // il Sole alle spalle: niente
    AmbienteIrst dietro = sole;
    dietro.sole = {0.0, -std::cos(3.0 * G), std::sin(3.0 * G)};
    CHECK(gira(dietro, 1986, 10.0) == 0);
    // nubi illuminate sopra l'orizzonte, Sole alto alle spalle: falsi nella metà alta della finestra, in numero vicino all'atteso
    AmbienteIrst nubi = a;
    nubi.sole_su = true;
    nubi.sole_el_deg = 40.0;
    nubi.sole = {0.0, -std::cos(40.0 * G), std::sin(40.0 * G)};
    nubi.copertura = 1.0;
    nubi.nube = [](double, double, double az, double, double, double bz) { return bz > az; };   // le nubi stanno sopra
    const int quanti = gira(nubi, 1986, 150.0, &tracce);
    // 1,5 per giro sul campo intero a cielo coperto; la finestra media è 600 gradi quadri su 9000, e metà guarda in su: 100 giri, circa 5
    MESSAGE("falsi dalle nubi in 100 giri della finestra media: ", quanti);
    CHECK(quanti >= 1);
    CHECK(quanti <= 15);
    for (const TracciaIrst& t : tracce) CHECK(t.el > 0.0);
    // lo stesso seme, gli stessi falsi; un altro seme, altri
    CHECK(gira(nubi, 1986, 150.0) == quanti);
    int diversi = 0;
    for (std::uint64_t s = 1; s <= 5; ++s) diversi += gira(nubi, s, 150.0) != quanti;
    CHECK(diversi >= 1);
    // un falso non si aggancia: lì non c'è niente
    Irst irst;
    irst.imposta(d.irst, d.firme, 1986);
    for (int i = 0; i < 200; ++i) irst.passo(DT, p, c, {}, sole);
    REQUIRE_FALSE(irst.tracce().empty());
    REQUIRE(irst.chiedi_aggancio_traccia(irst.tracce().front().numero, p));
    for (int i = 0; i < 30; ++i) irst.passo(DT, p, c, {}, sole);
    CHECK_FALSE(irst.agganciata());
    // un falso dura un giro: tolto il Sole, dopo un giro e la memoria non c'è più
    for (int i = 0; i < 60 * 6; ++i) irst.passo(DT, p, c, {}, a);
    CHECK(irst.tracce().empty());
}

TEST_CASE("sensori: l'anello del casco sta nei limiti veri, ±60° e −15…+60°, e non va oltre i 20°/s") {
    Dati d;
    d.irst.casco_vista_az_deg = d.irst.casco_vista_el_deg = 1000.0;   // senza il bordo della vista: i limiti del casco soli
    AnelloCasco a;
    a.centra(0.0, 0.0, d.irst);
    ComandoBrandeggio c;
    c.vel_x = 5.0;   // 50°/s chiesti
    a.muovi(c, DT, 0.0, 0.0, d.irst);
    CHECK(a.az == doctest::Approx(20.0 / 60.0));   // 20°/s
    for (int i = 0; i < 60; ++i) a.muovi(c, DT, 0.0, 0.0, d.irst);
    CHECK(a.az == doctest::Approx(20.0 + 20.0 / 60.0));
    for (int i = 0; i < 600; ++i) a.muovi(c, DT, 0.0, 0.0, d.irst);
    CHECK(a.az == 60.0);
    c.vel_x = -5.0, c.vel_y = 5.0;
    for (int i = 0; i < 900; ++i) a.muovi(c, DT, 0.0, 0.0, d.irst);
    CHECK(a.az == -60.0);
    CHECK(a.el == 60.0);
    c.vel_y = -5.0;
    for (int i = 0; i < 900; ++i) a.muovi(c, DT, 0.0, 0.0, d.irst);
    CHECK(a.el == -15.0);
    // un comando lento va alla sua velocità: un decimo di campo al secondo è un grado al secondo
    AnelloCasco b;
    ComandoBrandeggio piano;
    piano.vel_x = 0.1;
    for (int i = 0; i < 60; ++i) b.muovi(piano, DT, 0.0, 0.0, d.irst);
    CHECK(b.az == doctest::Approx(1.0));
    // dentro la vista: coi dati veri, nella vista frontale l'anello non esce dai ±24°; in una vista di fianco, a 90°, sta sul limite del casco
    const Dati veri;
    AnelloCasco f;
    f.centra(0.0, 0.0, veri.irst);
    c.vel_x = 5.0, c.vel_y = 0.0;
    for (int i = 0; i < 600; ++i) f.muovi(c, DT, 0.0, 0.0, veri.irst);
    CHECK(f.az == veri.irst.casco_vista_az_deg);
    f.centra(90.0, -12.0, veri.irst);
    CHECK(f.az == 60.0);
    for (int i = 0; i < 600; ++i) f.muovi(c, DT, 90.0, -12.0, veri.irst);
    CHECK(f.az == 60.0);
    c.vel_x = -5.0;
    for (int i = 0; i < 600; ++i) f.muovi(c, DT, 90.0, -12.0, veri.irst);
    CHECK(f.az == 60.0);   // la vista guarda oltre: l'anello resta sul limite
}

TEST_CASE("sensori: i passaggi verso l'IRST e dal casco, e mai verso terra") {
    // con la regola: il casco passa all'IRST col suo tempo; senza, come al nodo 76
    const PassaggioSensori a = passaggio(Sorgente::casco, Sorgente::irst, Genere::aria, true);
    CHECK(a.possibile);
    CHECK(a.tempo_s == doctest::Approx(0.75));
    CHECK(passaggio(Sorgente::hud, Sorgente::irst, Genere::aria, true).possibile);
    CHECK(passaggio(Sorgente::lista, Sorgente::irst, Genere::aria, true).possibile);
    CHECK_FALSE(passaggio(Sorgente::casco, Sorgente::irst, Genere::aria).possibile);
    CHECK(passaggio(Sorgente::casco, Sorgente::irst, Genere::aria).motivo == "IRST: NON COLLEGATO");
    // casco e IRST non designano a terra, la torretta non va in aria: limiti veri (33 §3.4)
    CHECK_FALSE(passaggio(Sorgente::casco, Sorgente::torretta, Genere::terra, true).possibile);
    CHECK_FALSE(passaggio(Sorgente::irst, Sorgente::torretta, Genere::terra, true).possibile);
    CHECK_FALSE(passaggio(Sorgente::hud, Sorgente::irst, Genere::terra, true).possibile);
    CHECK(passaggio(Sorgente::hud, Sorgente::irst, Genere::terra, true).motivo == "IRST: NON VEDE A TERRA");
    CHECK_FALSE(passaggio(Sorgente::torretta, Sorgente::irst, Genere::aria, true).possibile);
    // il radar è del nodo 80
    CHECK(passaggio(Sorgente::irst, Sorgente::radar, Genere::aria, true).motivo == "RADAR: NON COLLEGATO");
}

TEST_CASE("sensori: ВС aggancia da solo chi sta nella fascia; ОПТ chi sta nel cerchio; fuori niente") {
    VoloProva v(DATI);
    in_volo(v);
    REQUIRE(v.irst_acceso());
    // ` : ВС. L'HUD va in ATT-VOZ
    premi(v, &ComandiBanco::modo_vicino);
    CHECK(v.modo_vicino() == ModoVicino::vs);
    CHECK(v.modo_hud() == VoloProva::ModoHud::att_voz);
    CHECK(nel_registro(v, "ВС: FASCIA VERTICALE"));
    // un caccia a 4 km, 10° a destra: fuori dalla fascia di 3°, in cinque secondi non lo aggancia
    v.aggiungi_aereo_prova(davanti(v, 4000.0, 10.0, 5.0, 5001));
    passi(v, 5.0);
    CHECK_FALSE(v.irst().agganciata());
    // uno dentro la fascia, 20° sopra l'asse: agganciato in 1–3 s; da 4 km il laser non misura
    v.togli_aerei_prova();
    v.aggiungi_aereo_prova(davanti(v, 4000.0, 0.0, 20.0, 5002));
    passi(v, 0.8);
    CHECK_FALSE(v.irst().agganciata());
    passi(v, 2.4);
    REQUIRE(v.irst().agganciata());
    CHECK(nel_registro(v, "IRST: AGGANCIATO · ВС"));
    CHECK(v.irst().agganciata()->distanza_m < 0.0);
    REQUIRE(v.traccia_aria());
    CHECK(v.traccia_aria()->sorgente == Sorgente::irst);
    CHECK(v.traccia_aria()->genere == Genere::aria);
    CHECK(v.traccia_aria()->distanza == Distanza::assente);
    CHECK(v.designato_aria().valido);
    CHECK(v.designato_aria().errore_m < 0.0);   // la direzione sola
    // niente passa a terra: la torretta non ne sa niente, e il designato di terra non c'è
    CHECK_FALSE(v.designato().valido);
    CHECK(v.traccia_torretta_ora().stato == StatoTraccia::perso);
    foto(v, "hud_att_voz_vs");
    // AGGANCIO lo lascia
    premi(v, &ComandiBanco::aggancio);
    CHECK_FALSE(v.irst().agganciata());
    CHECK(nel_registro(v, "IRST: AGGANCIO LASCIATO"));
    // ` : ОПТ, il cerchio sull'asse. Un caccia a 2 km sull'asse: AGGANCIO, e dopo mezzo secondo è agganciato col laser che misura
    v.togli_aerei_prova();
    premi(v, &ComandiBanco::modo_vicino);
    CHECK(v.modo_vicino() == ModoVicino::opt);
    CHECK(v.cursore_hud().az == 0.0);
    CHECK(v.cursore_hud().el == 0.0);
    v.aggiungi_aereo_prova(davanti(v, 2000.0, 1.0, 1.0, 5003));
    passi(v, 2.0);
    CHECK_FALSE(v.irst().agganciata());   // in ОПТ niente da solo
    premi(v, &ComandiBanco::aggancio);
    passi(v, 0.5);
    REQUIRE(v.irst().agganciata());
    CHECK(std::abs(v.irst().agganciata()->distanza_m - 2000.0) < 60.0);   // il caccia va con la velocità del Prizrak di tre secondi fa
    CHECK(v.traccia_aria()->distanza == Distanza::misurata);
    CHECK(v.designato_aria().errore_m == doctest::Approx(10.0));
    foto(v, "hud_att_voz_opt");
    premi(v, &ComandiBanco::aggancio);
    // fuori dal cerchio di 2,5°: niente
    v.togli_aerei_prova();
    v.aggiungi_aereo_prova(davanti(v, 2000.0, 6.0, 0.0, 5004));
    premi(v, &ComandiBanco::aggancio);
    passi(v, 0.6);
    CHECK_FALSE(v.irst().agganciata());
    CHECK(nel_registro(v, "IRST: NESSUN BERSAGLIO LÌ"));
    // col cursore sopra: il brandeggio dei tasti porta il cerchio a destra, sei gradi in 0,6 s (un campo al secondo sono 10°/s)
    ComandiBanco k;
    k.brandeggio.dir_x = 1;
    int n = 0;
    while (v.cursore_hud().az < 6.0 && n++ < 600) v.passo(k, DT);
    CHECK(v.brandeggio_al_cursore());
    CHECK_FALSE(v.brandeggio_al_casco());
    v.togli_aerei_prova();
    v.aggiungi_aereo_prova(davanti(v, 2000.0, v.cursore_hud().az, v.cursore_hud().el, 5005));
    premi(v, &ComandiBanco::aggancio);
    passi(v, 0.5);
    CHECK(v.irst().agganciata());
}

TEST_CASE("sensori: ШЛЕМ, l'anello parte dal centro della vista, il brandeggio lo sposta a 20°/s e AGGANCIO passa il bersaglio all'IRST; Фи0 non ha un cercatore") {
    VoloProva v(DATI);
    in_volo(v);
    for (int i = 0; i < 3; ++i) premi(v, &ComandiBanco::modo_vicino);
    REQUIRE(v.modo_vicino() == ModoVicino::shlem);
    CHECK(v.modo_hud() == VoloProva::ModoHud::att_voz);
    CHECK(v.casco_attivo());
    CHECK_FALSE(v.cursore_attivo());   // in ШЛЕМ il brandeggio è dell'anello
    CHECK(v.anello_casco().az == doctest::Approx(0.0));
    const double el0 = v.anello_casco().el;
    CHECK(std::abs(el0) < 3.0);
    // un secondo di brandeggio a destra coi tasti: l'anello si muove, e mai oltre i 20°/s (coi tasti il comando parte piano)
    ComandiBanco k;
    k.brandeggio.dir_x = 1;
    passi(v, 1.0, k);
    CHECK(v.brandeggio_al_casco());
    CHECK(v.anello_casco().az <= 20.0 + 1e-9);
    CHECK(v.anello_casco().az > 2.0);
    MESSAGE("l'anello dopo un secondo di tasti: ", v.anello_casco().az, "°, elevazione al centro della vista ", el0, "°");
    passi(v, 5.0, k);
    CHECK(v.anello_casco().az == doctest::Approx(v.dati_irst().casco_vista_az_deg));   // il bordo della vista frontale
    // la torretta non si è mossa: il comando è andato al casco
    CHECK_FALSE(v.torretta_fuori());
    // un caccia nell'anello, a 24° dall'asse e a 2,5 km: AGGANCIO; il passaggio all'IRST prende 0,75 s
    v.aggiungi_aereo_prova(davanti(v, 2500.0, v.anello_casco().az, v.anello_casco().el, 5001));
    premi(v, &ComandiBanco::aggancio);
    passi(v, 0.5);
    CHECK_FALSE(v.irst().agganciata());
    foto(v, "hud_att_voz_shlem");
    passi(v, 0.4);
    REQUIRE(v.irst().agganciata());
    CHECK(nel_registro(v, "IRST: AGGANCIATO · ШЛЕМ"));
    CHECK(v.irst().agganciata()->distanza_m > 0.0);
    CHECK(std::abs(v.irst().agganciata()->az - 24.0) < 2.0);
    // niente a terra
    CHECK_FALSE(v.designato().valido);
    premi(v, &ComandiBanco::aggancio);
    CHECK_FALSE(v.irst().agganciata());
    // cambiando vista l'anello torna al centro della vista nuova: di fianco, sul limite del casco
    ComandiBanco vista;
    vista.vista = "fianco_d";
    v.passo(vista, DT);
    CHECK(v.anello_casco().az == 60.0);
    vista.vista = "fianco_s";
    v.passo(vista, DT);
    CHECK(v.anello_casco().az == -60.0);
    // fuori dalle viste di cabina il casco non designa
    vista.vista = "carta";
    v.passo(vista, DT);
    CHECK_FALSE(v.casco_attivo());
    premi(v, &ComandiBanco::aggancio);
    CHECK(nel_registro(v, "ШЛЕМ: SOLO NELLE VISTE DI CABINA"));
    vista.vista = "frontale";
    v.passo(vista, DT);
    // ` : Фи0. Non c'è un cercatore: lo dice entrando e all'AGGANCIO; poi il ciclo torna a niente e l'HUD lascia ATT-VOZ
    premi(v, &ComandiBanco::modo_vicino);
    CHECK(v.modo_vicino() == ModoVicino::fi0);
    CHECK(nel_registro(v, "ФИ0: NESSUN CERCATORE"));
    const std::size_t righe = v.registro().size();
    premi(v, &ComandiBanco::aggancio);
    CHECK(v.registro().size() == righe + 1);
    CHECK(v.registro().back().testo == "ФИ0: NESSUN CERCATORE");
    CHECK_FALSE(v.irst().agganciata());
    premi(v, &ComandiBanco::modo_vicino);
    CHECK(v.modo_vicino() == ModoVicino::nessuno);
    CHECK(v.modo_hud() != VoloProva::ModoHud::att_voz);
    // con l'IRST spento i modi lo dicono, e AGGANCIO non fa niente
    v.prova_pannello("irst", 0);
    premi(v, &ComandiBanco::modo_vicino);
    CHECK(nel_registro(v, "ВС: FASCIA VERTICALE · IRST SPENTO"));
    premi(v, &ComandiBanco::modo_vicino);
    premi(v, &ComandiBanco::aggancio);
    CHECK(nel_registro(v, "AGGANCIO: IRST SPENTO"));
}

TEST_CASE("sensori: l'interrogazione IFF, risponde solo chi ha il Parol'; chi non risponde resta ignoto; la lista aria coi filtri") {
    VoloProva v(DATI);
    in_volo(v);
    v.prova_pannello("iff_modo", 1);
    // quattro aerei davanti, fra 2 e 6 km: un MiG-23 sovietico di Köthen, un MiG-21 della NVA di Holzdorf, un F-15, un Tu-154 di linea
    v.aggiungi_aereo_prova(davanti(v, 2500.0, -6.0, 2.0, 5001), "MIG23", "KOETHEN");
    v.aggiungi_aereo_prova(davanti(v, 4000.0, -2.0, 4.0, 5002), "MIG21", "HOLZDORF");
    v.aggiungi_aereo_prova(davanti(v, 5000.0, 3.0, 1.0, 5003), "F15", "");
    SorgenteIR linea = davanti(v, 6000.0, 8.0, 3.0, 5004);
    linea.apertura_m = 37.5;
    v.aggiungi_aereo_prova(linea, "T154", "");
    CHECK(v.dati_iff().ha_parol("MIG23", "KOETHEN"));
    CHECK_FALSE(v.dati_iff().ha_parol("MIG21", "HOLZDORF"));
    CHECK_FALSE(v.dati_iff().ha_parol("MIG23", "HOLZDORF"));   // un tipo che lo ha, in un reparto che non lo ha
    CHECK_FALSE(v.dati_iff().ha_parol("F15", "BITBURG"));
    CHECK_FALSE(v.dati_iff().ha_parol("T154", ""));
    // la finestra media: SET sulla pagina ВОЗД. (RCS, MET, ВОЗД.)
    ComandiBanco c0;
    v.premi_tasto_mfd_prova(0, VoloProva::RCS, c0, VoloProva::RCS);
    CHECK(v.pagina(0) == VoloProva::MET);
    v.premi_tasto_mfd_prova(0, VoloProva::MET, c0, VoloProva::RCS);
    CHECK(v.pagina(0) == VoloProva::VOZD);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 6);
    CHECK(v.finestra_irst() == 1);
    passi(v, 4.0);
    auto lista = v.lista_aria(VoloProva::ARIA_TUTTI);
    REQUIRE(lista.size() == 4);
    // prima di tutto: ignoti, con la direzione sola. Il tipo non c'è da nessuna parte: al più la classe
    for (const auto& q : lista) {
        CHECK(q.irst);
        CHECK(q.identita == '?');
        CHECK_FALSE(q.interrogato);
        CHECK(q.distanza == Distanza::assente);
        CHECK((q.classe.empty() || q.classe == "caccia" || q.classe == "grandi"));
    }
    CHECK(v.lista_aria(VoloProva::ARIA_SCONOSCIUTI).size() == 4);
    // di giorno, entro 200 aperture alari, l'occhio riconosce la classe: il MiG-23 a 2,5 km sì (13 m per 200), gli altri caccia più lontani no;
    // il Tu-154 a 6 km sì (aereo di linea, 37,5 m)
    passi(v, 2.0);
    lista = v.lista_aria(VoloProva::ARIA_TUTTI);
    const auto a = [&](double az) { return *std::min_element(lista.begin(), lista.end(), [az](const auto& x, const auto& y) { return std::abs(x.az - az) < std::abs(y.az - az); }); };
    CHECK(a(-6.0).classe == "caccia");
    CHECK(a(-2.0).classe.empty());
    CHECK(a(3.0).classe.empty());
    CHECK(a(8.0).classe == "grandi");
    CHECK(v.lista_aria(VoloProva::ARIA_CACCIA).size() == 1);
    CHECK(v.lista_aria(VoloProva::ARIA_GRANDI).size() == 1);
    CHECK(v.lista_aria(VoloProva::ARIA_ELICOTTERI).empty());
    // l'interrogazione: emette per un secondo; risponde il MiG-23 e nessun altro
    CHECK(v.interrogazioni_iff() == 0);
    CHECK_FALSE(v.iff_emette());
    premi(v, &ComandiBanco::iff);
    CHECK(v.interrogazioni_iff() == 1);
    CHECK(v.iff_emette());
    CHECK(v.emette());
    CHECK(nel_registro(v, "IFF: INTERROGAZIONE 1 · TRACCE 4 · RISPOSTE 1 · EMETTE"));
    lista = v.lista_aria(VoloProva::ARIA_TUTTI);
    CHECK(a(-6.0).identita == 'N');
    for (const double az : {-2.0, 3.0, 8.0}) {
        CHECK(a(az).identita == '?');     // resta ignoto: non diventa nemico
        CHECK(a(az).interrogato);
    }
    CHECK(v.lista_aria(VoloProva::ARIA_SCONOSCIUTI).size() == 3);
    passi(v, 1.1);
    CHECK_FALSE(v.iff_emette());
    foto(v, "pagina_vozd");
    // il filtro dalla pagina: FIL gira fra i cinque; SEL sceglie fra quelli che il filtro lascia; AGG aggancia la scelta
    for (int i = 0; i < VoloProva::ARIA_SCONOSCIUTI; ++i) v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 5);
    CHECK(v.filtro_aria() == VoloProva::ARIA_SCONOSCIUTI);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 7);
    CHECK(v.aria_scelta() != 0);
    CHECK(std::any_of(lista.begin(), lista.end(), [&](const auto& q) { return q.numero == v.aria_scelta() && q.identita == '?'; }));
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 8);
    passi(v, 0.5);
    REQUIRE(v.irst().agganciata());
    CHECK(v.irst().agganciata()->numero == v.aria_scelta());
    // agganciato, quel che si sapeva della traccia resta; da vicino, col laser, l'IRST riconosce la classe in due secondi
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 8);
    CHECK_FALSE(v.irst().agganciata());
    // FIN: i tasti spostano la finestra, dentro il campo
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 9);
    for (int i = 0; i < 9; ++i) v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 6);
    CHECK(v.centro_irst()[0] == 60.0);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 8);
    CHECK(v.centro_irst()[1] == -5.0);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 9);
    // di nuovo RCS: la firma
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, VoloProva::RCS);
    CHECK(v.pagina(0) == VoloProva::RCS);
    // con l'IFF spento non si interroga
    v.prova_pannello("iff_modo", 0);
    premi(v, &ComandiBanco::iff);
    CHECK(v.interrogazioni_iff() == 1);
    CHECK(nel_registro(v, "IFF SPENTO: NESSUNA INTERROGAZIONE"));
}

TEST_CASE("sensori: l'IRST agganciato da vicino riconosce la classe, di notte, senza l'occhio; e chi non è più una traccia non lascia memoria") {
    VoloProva v(DATI);
    v.imposta_sole(290, 23.5, 50.5, 10.0);   // notte
    RegoleVolo r;
    r.traffico_aereo = 0.0;   // senza il cielo del calendario: solo l'aereo di prova
    v.imposta_regole(r);
    in_volo(v);
    for (int i = 0; i < 2; ++i) premi(v, &ComandiBanco::modo_vicino);   // ОПТ
    v.aggiungi_aereo_prova(davanti(v, 2000.0, 0.5, 0.5, 5001), "F15", "");
    premi(v, &ComandiBanco::aggancio);
    passi(v, 1.0);
    REQUIRE(v.irst().agganciata());
    REQUIRE(v.lista_aria(VoloProva::ARIA_TUTTI).size() == 1);
    CHECK(v.lista_aria(VoloProva::ARIA_TUTTI)[0].classe.empty());   // un secondo non basta
    passi(v, 1.5);
    CHECK(v.lista_aria(VoloProva::ARIA_TUTTI)[0].classe == "caccia");
    CHECK(v.lista_aria(VoloProva::ARIA_TUTTI)[0].identita == '?');
    CHECK(v.lista_aria(VoloProva::ARIA_TUTTI)[0].distanza == Distanza::misurata);
    // sparito l'aereo: memoria, poi perso, e la voce lo dice
    v.togli_aerei_prova();
    passi(v, 1.0);
    REQUIRE(v.irst().agganciata());
    CHECK(v.irst().agganciata()->stato == StatoTraccia::memoria);
    CHECK(v.traccia_aria()->stato == StatoTraccia::memoria);
    passi(v, 2.5);
    CHECK_FALSE(v.irst().agganciata());
    CHECK(nel_registro(v, "IRST: AGGANCIO PERSO"));
    CHECK(v.lista_aria(VoloProva::ARIA_TUTTI).empty());
}

TEST_CASE("sensori: l'interrogazione IFF la sentono gli ascoltatori e va nel registro; IRST, casco e laser non li sente nessuno") {
    // verso la Wasserkuppe da ovest, a 20 km e a vista, come la prova del Relyef
    VoloProva v(DATI);
    const Terreno& ter = v.terreno();
    REQUIRE(v.difesa());
    double wx = 0.0, wy = 0.0;
    ter.metri(50.4976, 9.9363, wx, wy);
    const double x = wx - 20000.0, y = wy;
    v.aereo_prova().inizia(x, y, ter.quota(x, y) + 2000.0, 90.0, 236.0, 4650.0);
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, DT);
    v.prova_pannello("irst", 1);
    v.prova_pannello("iff_modo", 1);
    // IRST acceso, un bersaglio agganciato col casco e il laser che misura: dieci secondi, e nessuno ha sentito niente
    for (int i = 0; i < 3; ++i) premi(v, &ComandiBanco::modo_vicino);
    v.aggiungi_aereo_prova(davanti(v, 2000.0, v.anello_casco().az, v.anello_casco().el, 5001), "F15", "");
    premi(v, &ComandiBanco::aggancio);
    passi(v, 10.0);
    REQUIRE(v.irst().agganciata());
    CHECK(v.irst().agganciata()->distanza_m > 0.0);
    CHECK(v.difesa()->ascoltatori()[0].sentito_s == 0.0);
    CHECK_FALSE(v.iff_emette());
    // sei interrogazioni, una ogni secondo e mezzo: la Wasserkuppe le sente, e alla quinta le identifica
    for (int k = 0; k < 6; ++k) {
        premi(v, &ComandiBanco::iff);
        passi(v, 1.5);
    }
    const Ascoltatore& w = v.difesa()->ascoltatori()[0];
    MESSAGE("Wasserkuppe: ", w.sentito_s, " s di interrogazioni IFF");
    CHECK(w.sentito_s >= 5.0);
    CHECK(w.sentito_s <= 6.0);
    CHECK(w.identificato);
    CHECK(w.cosa == "l'interrogatore IFF");
    CHECK(v.interrogazioni_iff() == 6);
    CHECK(nel_registro(v, "IFF: INTERROGAZIONE 6"));
    // finita l'ultima, non si sente più niente
    const double sentito = w.sentito_s;
    passi(v, 5.0);
    CHECK(v.difesa()->ascoltatori()[0].sentito_s == sentito);
}

TEST_CASE("sensori: con la regola spenta ` e / dicono «NON COLLEGATO», come alla 0.77, e l'IRST non c'è") {
    VoloProva v(DATI);
    RegoleVolo r;
    r.sensori_078 = false;
    v.imposta_regole(r);
    in_volo(v);
    CHECK_FALSE(v.irst_acceso());
    v.aggiungi_aereo_prova(davanti(v, 2000.0, 0.0, 5.0, 5001));
    const auto prima = v.modo_hud();
    premi(v, &ComandiBanco::modo_vicino);
    CHECK(nel_registro(v, "COMBATTIMENTO VICINO: NON COLLEGATO"));
    CHECK(v.modo_vicino() == ModoVicino::nessuno);
    CHECK(v.modo_hud() == prima);
    premi(v, &ComandiBanco::iff);
    CHECK(nel_registro(v, "INTERROGAZIONE IFF: NON COLLEGATO"));
    CHECK(v.interrogazioni_iff() == 0);
    passi(v, 5.0);
    CHECK(v.irst().tracce().empty());
    CHECK(v.lista_aria(VoloProva::ARIA_TUTTI).empty());
    // RCS, MET, e di nuovo RCS: la pagina ВОЗД. non c'è
    ComandiBanco c0;
    v.premi_tasto_mfd_prova(0, VoloProva::MET, c0, VoloProva::RCS);
    CHECK(v.pagina(0) == VoloProva::RCS);
}

TEST_CASE("sensori: due corse uguali danno le stesse tracce, bit per bit, col cielo del calendario e i falsi dal seme") {
    const auto corsa = [](std::vector<double>& fuori) {
        VoloProva v(DATI);
        v.imposta_sole(290, 11.0, 50.5, 10.0);   // un giorno d'ottobre alle undici: il cielo del calendario c'è
        in_volo(v);
        v.aggiungi_aereo_prova(davanti(v, 9000.0, 4.0, 3.0, 5001));
        passi(v, 40.0);
        fuori.push_back(static_cast<double>(v.irst().tracce().size()));
        for (const TracciaIrst& t : v.irst().tracce()) fuori.insert(fuori.end(), {static_cast<double>(t.numero), static_cast<double>(t.vero), t.az, t.el, t.eta_s, t.rapporto, t.distanza_m});
        premi(v, &ComandiBanco::modo_vicino);
        premi(v, &ComandiBanco::modo_vicino);
        premi(v, &ComandiBanco::aggancio);
        passi(v, 5.0);
        for (const TracciaIrst& t : v.irst().tracce()) fuori.insert(fuori.end(), {static_cast<double>(t.numero), static_cast<double>(t.vero), t.az, t.el, t.eta_s, t.rapporto, t.distanza_m});
        fuori.push_back(static_cast<double>(v.irst().falsi()));
        fuori.push_back(static_cast<double>(v.sorgenti_ir().size()));
        const auto& s = v.aereo().stato();
        fuori.insert(fuori.end(), {s.x, s.y, s.z});
    };
    std::vector<double> a, b;
    corsa(a);
    corsa(b);
    MESSAGE("sorgenti nel cielo: ", a[a.size() - 4], ", tracce dopo 40 s di finestra larga: ", a[0], ", falsi: ", a[a.size() - 5], ", valori confrontati: ", a.size());
    CHECK(a[0] >= 1.0);
    REQUIRE(a.size() == b.size());
    CHECK(a == b);
}

TEST_CASE("sensori: la pagina ВОЗД. sta nell'MFD e l'HUD in ATT-VOZ non ha scritte sovrapposte né sopra una scala, in ogni modo vicino") {
    VoloProva v(DATI);
    in_volo(v);
    v.prova_pannello("iff_modo", 1);
    // dodici aerei, più delle sei righe della pagina; uno risponde al Parol'
    for (int i = 0; i < 12; ++i) v.aggiungi_aereo_prova(davanti(v, 2500.0 + 900.0 * i, -11.0 + 2.0 * i, (i % 5) - 1.0, 5001 + i), i == 3 ? "MIG23" : i % 2 ? "B742" : "F15", i == 3 ? "KOETHEN" : "");
    ComandiBanco c0;
    v.premi_tasto_mfd_prova(0, VoloProva::MET, c0, VoloProva::RCS);
    REQUIRE(v.pagina(0) == VoloProva::VOZD);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 6);
    passi(v, 4.0);
    premi(v, &ComandiBanco::iff);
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
    // ogni filtro, ogni finestra, la scelta che scorre tutta la lista, la finestra spostata agli angoli
    for (int f = 0; f < VoloProva::ARIA_FILTRI; ++f) {
        for (int k = 0; k < 13; ++k) {
            controlla_pagina();
            v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 7);
        }
        v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 5);
    }
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 9);
    for (const int tasto : {5, 5, 5, 5, 5, 5, 5, 8, 8, 8, 8, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7}) {
        v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, tasto);
        controlla_pagina();
    }
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 9);
    // l'HUD: senza modo (ATT-VOZ col cannone su ВОЗД.), poi ВС, ОПТ, ШЛЕМ, Фи0; ognuno senza aggancio, con l'aggancio e con un avviso lungo
    const std::string lungo = "IFF: INTERROGAZIONE 12 · TRACCE 10 · RISPOSTE 10 · EMETTE";
    for (int m = 0; m < 5; ++m) {
        premi(v, &ComandiBanco::modo_vicino);
        CAPTURE(m);
        REQUIRE(v.modo_hud() == VoloProva::ModoHud::att_voz);
        controlla_hud();
        v.prova_avviso(lungo);
        controlla_hud();
        if (m == 1) foto(v, "avviso_att_voz");
        premi(v, &ComandiBanco::aggancio);
        passi(v, 3.2);
        controlla_hud();
        v.prova_avviso(lungo);
        controlla_hud();
        controlla_pagina();
        if (v.irst().agganciata()) premi(v, &ComandiBanco::aggancio);
        if (m == 3) break;   // Фи0: il prossimo tasto esce dal ciclo
    }
    MESSAGE("pagine ВОЗД. controllate: ", pagine, "; HUD in ATT-VOZ: ", hud);
}

TEST_CASE("sensori: il nastro porta `, / e il brandeggio al casco, e rigiocato dà lo stesso volo") {
    // i bit 56 e 58 sono del nodo 76; il 55 dice che il brandeggio è andato al cursore o, in ШЛЕМ, al casco. I comandi passano dal nastro
    // scritto e riletto
    RegistroComandi r;
    r.testa.missione = "porta_aperta";
    const auto corsa = [&](bool registra, std::array<double, 6>& fuori) {
        VoloProva v(DATI);
        in_volo(v);
        v.prova_pannello("iff_modo", 1);
        v.aggiungi_aereo_prova(davanti(v, 2500.0, v.dati_irst().casco_vista_az_deg, 0.0, 5001), "MIG23", "KOETHEN");
        const RegistroComandi letto = registra ? RegistroComandi{} : RegistroComandi::da_byte(r.in_byte());
        const std::uint32_t quanti = registra ? 420u : letto.passi();
        for (std::uint32_t i = 0; i < quanti; ++i) {
            ComandiBanco c;
            if (registra) {
                c.modo_vicino = i == 5 || i == 6 || i == 7;       // fino a ШЛЕМ
                if (i > 20 && i < 320) c.brandeggio.dir_x = 1;     // l'anello a destra, fino al bordo della vista
                c.aggancio = i == 330;
                c.iff = i == 400;
                v.passo(c, DT);
                ComandiBanco q = c;
                q.cursore_hud = v.brandeggio_al_cursore();
                r.aggiungi(q, v.ultimo_brandeggio());
            } else {
                v.passo(letto.al_passo(i), DT);
            }
        }
        const TracciaIrst* a = v.irst().agganciata();
        fuori = {v.anello_casco().az, v.anello_casco().el, a ? a->az : -999.0, a ? a->distanza_m : -999.0, static_cast<double>(v.interrogazioni_iff()), static_cast<double>(v.risposte_iff())};
        return v.impronta();
    };
    std::array<double, 6> a{}, b{};
    const auto ia = corsa(true, a);
    const auto ib = corsa(false, b);
    CHECK(a[0] > 5.0);          // l'anello si è mosso
    CHECK(a[2] > 5.0);          // e l'IRST ha agganciato lì
    CHECK(a[4] == 1.0);
    CHECK(a[5] == 1.0);
    CHECK(a == b);
    CHECK(ia == ib);
}
