#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "aria_aria.hpp"
#include "carico.hpp"
#include "doctest.h"
#include "irst.hpp"
#include "missione.hpp"
#include "nucleo/terreno.hpp"
#include "radar_bordo.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// I missili aria-aria (nodo 81, regola aria_aria_081): velocità e portata d'ogni missile contro le tabelle del dossier, autodistruzione, limiti
// del cercatore; il trapezio e l'espulsione coi loro tempi, la firma a porta aperta, i guasti; i limiti di lancio; massa e baricentro; l'aggancio
// del cercatore da IRST, radar, casco e asse; la perdita; l'R-27R che perde l'illuminazione; le zone di lancio misurate col missile del gioco, ПР e
// ОТВ; il designato unico con le bombe bit per bit; il radar stabilizzato; un volo del calendario colpito; l'R-13M fuori dal carico; HUD e pagine
// nelle zone; il determinismo, il nastro con un lancio, la regola spenta.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;

const Terreno& suolo() {
    static const Terreno t = Terreno::piatto(301, 500.0, 0.0);
    return t;
}
DatiAriaAria dati() { return DatiAriaAria::carica(DATI + "/sensori/aria_aria.toml"); }
// il missile come vola: col cono del giroscopio
DatiArma arma(const std::string& id) {
    DatiArma d = DatiArma::carica(DATI + "/armi/" + id + ".toml");
    d.cono = dati().trova(id)->giroscopio_deg;
    return d;
}
bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
// le ultime righe del registro, per capire una prova che non passa
std::string coda_registro(const VoloProva& v, std::size_t quante = 8) {
    std::string s;
    const auto& r = v.registro();
    for (std::size_t i = r.size() > quante ? r.size() - quante : 0; i < r.size(); ++i) s += "\n    " + r[i].testo;
    return s;
}
bool urta(const Rettangolo& a, const Rettangolo& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }
void passi(VoloProva& v, double secondi, const ComandiBanco& c = {}) {
    for (int i = 0; i < static_cast<int>(std::lround(secondi * 60.0)); ++i) v.passo(c, DT);
}
void premi(VoloProva& v, bool ComandiBanco::*quale) {
    ComandiBanco c;
    c.*quale = true;
    v.passo(c, DT);
}
CaricoBaia baia(const char* id, int quante) {
    CaricoBaia b;
    b.arma = id, b.quante = quante;
    return b;
}
// R-27R nelle principali, e nelle laterali il missile chiesto (uno per baia l'R-73, due l'R-60M)
CaricoMissione carico(const char* laterale = "r73") {
    CaricoMissione c;
    c.baie[0] = baia("r27r", 2), c.baie[1] = baia("r27r", 2);
    const int n = std::string(laterale) == "r60m" ? 2 : 1;
    c.baie[2] = baia(laterale, n), c.baie[3] = baia(laterale, n);
    c.colpi = 150;
    return c;
}
// in volo a 5000 m verso est, SAU in quota, con quel carico e quella stazione (0 B1, 2 le laterali)
void in_volo(VoloProva& v, const CaricoMissione& c, int stazione, bool regola = true) {
    RegoleVolo r = v.regole();
    r.guasti_avionica = false;
    r.danni = 2;   // la batteria HAWK lì vicino spara a chi emette: qui non conta
    r.aria_aria_081 = regola;
    v.imposta_regole(r);
    v.imposta_carico(c);
    v.imposta_partenza(50.18, 9.60, 5000.0, 90.0);
    ComandiBanco k;
    k.volo.quota = true;
    v.passo(k, DT);
    for (int i = 0; i < 3 * 60; ++i) v.passo({}, DT);
    v.prova_pannello("staz", stazione);
}
// un aereo davanti al Prizrak, a quella distanza e a quegli angoli dal suo asse. `incontro`: viene incontro alla sua stessa velocità; se no va con lui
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
// un aereo sulla rotta del Prizrak, alla sua quota (non sul suo asse, che sta qualche grado più su): resta lì anche se viene incontro
SorgenteIR sulla_rotta(const VoloProva& v, double dist_m, int id, bool incontro) {
    const auto& s = v.aereo().stato();
    auto vel = v.aereo().verso_mondo({s.u, s.v, s.w});
    vel[0] += v.aereo().vento()[0], vel[1] += v.aereo().vento()[1];
    const double vo = std::max(std::hypot(vel[0], vel[1]), 1.0);
    SorgenteIR q;
    q.id = id;
    q.x = s.x + vel[0] / vo * dist_m, q.y = s.y + vel[1] / vo * dist_m, q.z = s.z;
    const double k = incontro ? -1.0 : 1.0;
    q.vx = vel[0] * k, q.vy = vel[1] * k, q.vz = 0.0;
    q.avanti = {q.vx / vo, q.vy / vo, 0.0};
    q.regime = 1.0;
    q.apertura_m = 13.0;
    return q;
}
// il cursore dell'HUD (e il cerchio di ОПТ) sul primo aereo di prova
void punta_cursore(VoloProva& v) {
    const auto cielo = v.aerei_prova();
    if (cielo.empty()) return;
    const auto& s = v.aereo().stato();
    const auto c = v.aereo().verso_corpo({cielo[0].x - s.x, cielo[0].y - s.y, cielo[0].z - s.z});
    const double n = std::sqrt(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]);
    v.prova_cursore(std::atan2(c[1], c[0]) / G, std::asin(std::clamp(-c[2] / n, -1.0, 1.0)) / G);
}
// l'IRST acceso e agganciato in ОПТ sul primo aereo di prova
void aggancia_irst(VoloProva& v) {
    v.prova_pannello("irst", 1);
    punta_cursore(v);
    v.prova_modo_vicino(ModoVicino::opt);
    passi(v, 0.2);
    premi(v, &ComandiBanco::aggancio);
    passi(v, 1.0);
}
// il radar già caldo e agganciato in РНП su chi sta sull'asse (IRST spento)
void aggancia_radar(VoloProva& v) {
    v.prova_pannello("pul", 2);
    passi(v, 32.0);
    punta_cursore(v);
    v.prova_modo_vicino(ModoVicino::opt);
    passi(v, 0.2);
    premi(v, &ComandiBanco::aggancio);
    passi(v, 3.0);
}
// PRIZRAK_FOTO_081=cartella: le istantanee della consegna
void foto(VoloProva& v, const std::string& nome, const std::string& vista = {}) {
    const char* c = std::getenv("PRIZRAK_FOTO_081");
    if (!c) return;
    if (!vista.empty()) {
        ComandiBanco k;
        k.vista = vista;
        v.passo(k, DT);
    }
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
    if (!vista.empty()) {
        ComandiBanco k;
        k.vista = "frontale";
        v.passo(k, DT);
    }
}
// l'HUD dell'ultimo disegno: nessuna scritta fuori dal vetro, sul centro, nel canale, su un'altra o su una scala; nessuna riga rimasta senza posto
int difetti_hud(VoloProva& v, Tela& t) {
    v.disegna(t, 1.0, {});
    const auto& s = v.scritte_hud();
    const Rettangolo vetro = v.vetro_hud();
    const VoloProva::ZoneHud z = VoloProva::zone_hud(vetro);
    int n = 0;
    const auto difetto = [&](const std::string& che) {
        ++n;
        MESSAGE(che);
    };
    if (s.empty()) difetto("nessuna scritta");
    for (std::size_t i = 0; i < s.size(); ++i) {
        for (std::size_t j = i + 1; j < s.size(); ++j)
            if (urta(s[i].r, s[j].r)) difetto("si sovrappongono: «" + s[i].testo + "» e «" + s[j].testo + "»");
        if (!s[i].f) continue;
        if (s[i].r.x < vetro.x || s[i].r.x + s[i].r.w > vetro.x + vetro.w || s[i].r.y < vetro.y || s[i].r.y + s[i].r.h > vetro.y + vetro.h) difetto("fuori dal vetro: «" + s[i].testo + "»");
        if (s[i].zona == 0) difetto("senza zona: «" + s[i].testo + "»");
        if (urta(s[i].r, z.centro)) difetto("sul centro: «" + s[i].testo + "»");
        if (urta(s[i].r, z.canale)) difetto("nel canale: «" + s[i].testo + "»");
        for (const auto& sc : v.scale_hud())
            if (urta(s[i].r, sc.r)) difetto("sopra una scala: «" + s[i].testo + "» su " + sc.nome);
    }
    if (v.righe_hud_scartate() > 0) difetto("righe di stato senza posto: " + std::to_string(v.righe_hud_scartate()));
    return n;
}
bool scritta(const VoloProva& v, const std::string& che) {
    const auto& s = v.scritte_hud();
    return std::any_of(s.begin(), s.end(), [&che](const auto& q) { return q.testo.find(che) != std::string::npos; });
}
// porta fuori il trapezio e aspetta che il cercatore agganci
void trapezio_fuori(VoloProva& v) {
    premi(v, &ComandiBanco::sgancio);
    passi(v, 1.8);
}
}  // namespace

TEST_CASE("aria-aria: i dati si leggono; i tre missili hanno il loro cercatore; l'R-13M è fuori dal carico e il suo file si legge ancora") {
    const DatiAriaAria da = dati();
    for (const char* id : {"r27r", "r73", "r60m"}) {
        CAPTURE(id);
        REQUIRE(da.trova(id));
        const DatiArma d = DatiArma::carica(DATI + "/armi/" + std::string(id) + ".toml");
        CHECK(d.famiglia == "aria_aria");
        CHECK(famiglia_aa(d) == (std::string(id) == "r27r" ? FamigliaAA::sar : FamigliaAA::ir));
        CHECK(d.fuori_dal_carico.empty());
        CHECK(d.finezza_max > 0.0);
        CHECK(d.sp.autodistruzione > 0.0);
    }
    CHECK(da.trova("r13m") == nullptr);
    CHECK(da.trova("r73")->giroscopio_deg == doctest::Approx(75.0));
    CHECK(da.trova("r60m")->tieni_casco);
    CHECK(da.trova("r27r")->rollio_max_deg_s == doctest::Approx(50.0));
    CHECK(da.trapezio.porta_s + da.trapezio.uscita_s == doctest::Approx(1.2));
    CHECK(da.eiettore_m_s == doctest::Approx(6.0));
    // il lanciatore: R-27R dall'eiettore, R-73 e R-60M dal trapezio
    CHECK(DatiArma::carica(DATI + "/armi/r27r.toml").lanciatore == "eiettore_missili");
    CHECK(DatiArma::carica(DATI + "/armi/r73.toml").lanciatore == "trapezio_rotaia");
    CHECK(DatiArma::carica(DATI + "/armi/r60m.toml").lanciatore == "trapezio_rotaia");
    // l'R-13M: il file si legge, è nell'armeria, ma la schermata del carico non lo offre in nessuna baia e a nessuna data
    const DatiArma r13 = DatiArma::carica(DATI + "/armi/r13m.toml");
    CHECK(r13.nome == "R-13M");
    CHECK(r13.guida == TipoGuida::ir);
    CHECK_FALSE(r13.fuori_dal_carico.empty());
    const Armeria ar = Armeria::carica(DATI + "/armi");
    const DatiBaie db = DatiBaie::carica(DATI + "/aerei/prizrak/baie.toml");
    REQUIRE(ar.trova("r13m"));
    const auto c_e = [](const std::vector<std::string>& v, const char* id) { return std::find(v.begin(), v.end(), id) != v.end(); };
    for (const Data quando : {Data{1983, 6, 1}, Data{1986, 10, 17}, Data{1989, 1, 1}})
        for (int b = 0; b < 4; ++b) CHECK_FALSE(c_e(armi_per_baia(ar, db, b, quando), "r13m"));
    // i tre missili nelle loro baie
    const auto l86 = armi_per_baia(ar, db, 2, {1986, 10, 17}), b86 = armi_per_baia(ar, db, 0, {1986, 10, 17});
    CHECK(c_e(l86, "r73"));
    CHECK(c_e(l86, "r60m"));
    CHECK_FALSE(c_e(l86, "r27r"));
    CHECK(c_e(b86, "r27r"));
    CHECK_FALSE(c_e(b86, "r73"));
    // un carico di prima con l'R-13M resta valido per il nastro (verifica senza data), e si legge
    CaricoMissione vecchio;
    vecchio.baie[2] = baia("r13m", 1);
    CHECK(verifica(vecchio, ar, db, std::nullopt).empty());
}

TEST_CASE("aria-aria: velocità e portata d'ogni missile contro le tabelle del dossier, in coda e di fronte, in quota e bassi") {
    const Ambito amb{&suolo()};
    const DatiAriaAria da = dati();
    const std::array<double, 3> fronte{0, -250.0, 0}, coda{0, 250.0, 0};
    const auto mach = [&](const DatiArma& d, double z, double v0) {
        return vola_missile(d, {0, 0, z}, {0, v0, 0}, {0, 200000.0, z}, {0, 300.0, 0}, 0.0, amb, 1.0 / 120.0).v_max / isa(z).a;
    };
    const auto zona = [&](const DatiArma& d, int quale, double z, const std::array<double, 3>& vb, double v0 = 250.0) {
        return limite_zona(quale, d, da, {0, 0, z}, {0, v0, 0}, {0, 1, 0}, vb, amb);
    };
    // R-27R: Mach 4,5 dichiarato [M]. Tarato (B5): ci va vicino lanciato a Mach 2 in quota; da un lancio subsonico oltre Mach 3 (alla 0.80: 2,5)
    const DatiArma r27 = arma("r27r");
    const double m27_veloce = mach(r27, 10000.0, 600.0), m27_lento = mach(r27, 10000.0, 250.0);
    MESSAGE("R-27R: Mach ", m27_veloce, " lanciato a 600 m/s a 10 km; ", m27_lento, " a 250 m/s; ", mach(r27, 1000.0, 250.0), " a 1 km");
    CHECK(m27_veloce > 4.0);
    CHECK(m27_veloce < 4.7);
    CHECK(m27_lento > 3.0);
    // 2–42,5 km di fronte, 0,7–7,5 km in coda (manuale del Su-27 [M]): di fronte in quota arriva alla massima dichiarata e non oltre; in coda in
    // basso sta attorno ai 7,5 km
    const double f27_alto = zona(r27, 0, 10000.0, fronte), c27_basso = zona(r27, 0, 1000.0, coda), c27_alto = zona(r27, 0, 10000.0, coda), f27_basso = zona(r27, 0, 1000.0, fronte);
    MESSAGE("R-27R: di fronte ", f27_alto, " m a 10 km e ", f27_basso, " m a 1 km; in coda ", c27_alto, " m a 10 km e ", c27_basso, " m a 1 km (tabella: 42 500 e 7500)");
    CHECK(f27_alto == doctest::Approx(42500.0));
    CHECK(c27_basso > 5000.0);
    CHECK(c27_basso < 10000.0);
    CHECK(c27_alto > c27_basso);
    CHECK(f27_basso < f27_alto + 1.0);
    CHECK(zona(r27, 2, 10000.0, fronte) >= 2000.0);   // mai sotto la minima dichiarata
    // R-73: Mach 2,5 [M]; 0,3–30 km [B]
    const DatiArma r73 = arma("r73");
    const double m73 = mach(r73, 5000.0, 250.0);
    const double f73_alto = zona(r73, 0, 10000.0, fronte), c73_basso = zona(r73, 0, 1000.0, coda), c73_alto = zona(r73, 0, 10000.0, coda);
    MESSAGE("R-73: Mach ", m73, " a 5 km; di fronte ", f73_alto, " m a 10 km; in coda ", c73_alto, " m a 10 km e ", c73_basso, " m a 1 km (tabella: 30 000)");
    CHECK(m73 > 2.1);
    CHECK(m73 < 2.9);
    CHECK(f73_alto == doctest::Approx(30000.0));
    CHECK(c73_alto > c73_basso);
    CHECK(c73_basso > 3000.0);
    // R-60M: Mach 2,5 [M]; 0,2–10 km; vicino al suolo circa un terzo di quella a 12 km [M]
    const DatiArma r60 = arma("r60m");
    const double m60 = mach(r60, 5000.0, 250.0);
    const double c60_basso = zona(r60, 0, 500.0, coda), c60_alto = zona(r60, 0, 12000.0, coda), f60 = zona(r60, 0, 5000.0, fronte);
    MESSAGE("R-60M: Mach ", m60, " a 5 km; in coda ", c60_alto, " m a 12 km e ", c60_basso, " m a 500 m (rapporto ", c60_basso / c60_alto, ", tabella: un terzo); di fronte ", f60, " m");
    CHECK(m60 > 2.1);
    CHECK(m60 < 2.9);
    CHECK(f60 <= 10000.0);
    CHECK(c60_alto <= 10000.0);
    CHECK(c60_basso / c60_alto > 0.25);
    CHECK(c60_basso / c60_alto < 0.6);
}

TEST_CASE("aria-aria: l'autodistruzione allo scadere del volo; il cercatore infrarosso coi suoi limiti: campo, portata per aspetto, fondo, Sole, nubi") {
    const Ambito amb{&suolo()};
    // contro un bersaglio che non raggiunge mai: R-60M 25 s, R-73 40 s, R-27R 60 s
    for (const auto& [id, t] : {std::pair<const char*, double>{"r60m", 25.0}, {"r73", 40.0}, {"r27r", 60.0}}) {
        CAPTURE(id);
        const DatiArma d = arma(id);
        const EsitoVoloAA e = vola_missile(d, {0, 0, 12000.0}, {0, 250.0, 0}, {0, 300000.0, 12000.0}, {0, 600.0, 0}, 0.0, amb, 1.0 / 120.0);
        CHECK_FALSE(e.colpito);
        CHECK(e.t == doctest::Approx(t).epsilon(0.02));
    }
    const DatiAriaAria da = dati();
    const DatiIrst irst = DatiIrst::carica(DATI + "/sensori/irst.toml");
    const FirmeIR firme = FirmeIR::carica(DATI + "/sensori/firma_ir.toml");
    const DatiMissileAA& m73 = *da.trova("r73");
    const DatiMissileAA& m60 = *da.trova("r60m");
    const int caccia = firme.classe_di("F16");
    // un caccia a regime militare, davanti a chi guarda verso nord dalla quota di riferimento; `coda`: si allontana
    const auto bersaglio = [&](double dist, bool coda, double az = 0.0, double dz = 0.0) {
        SorgenteIR s;
        s.id = 7001;
        s.x = dist * std::sin(az * G), s.y = dist * std::cos(az * G), s.z = irst.quota_rif_m + dz;
        s.vy = coda ? 250.0 : -250.0;
        s.avanti = {0.0, coda ? 1.0 : -1.0, 0.0};
        s.classe = caccia, s.regime = 1.0;
        return s;
    };
    AmbienteIrst a;
    a.visibilita_m = irst.visibilita_rif_m;
    const std::array<double, 3> pos{0.0, 0.0, irst.quota_rif_m}, asse{0.0, 1.0, 0.0};
    const auto vede = [&](const DatiMissileAA& m, const SorgenteIR& s, double limite, const AmbienteIrst& amb_ir) { return vede_ir(m, firme, irst, pos, asse, limite, s, amb_ir); };
    // in coda: fino alla portata dichiarata del cercatore (STIMA) e non oltre; di fronte molto meno, perché la firma di fronte è più piccola
    const double i_coda = firme.intensita(caccia, 180.0, 1.0, mach_a(250.0, irst.quota_rif_m)), i_fronte = firme.intensita(caccia, 0.0, 1.0, mach_a(250.0, irst.quota_rif_m));
    const double p73_coda = portata_aggancio_ir_km(m73, irst, i_coda), p73_fronte = portata_aggancio_ir_km(m73, irst, i_fronte);
    const double p60_coda = portata_aggancio_ir_km(m60, irst, i_coda), p60_fronte = portata_aggancio_ir_km(m60, irst, i_fronte);
    MESSAGE("portata d'aggancio su un caccia a regime militare: R-73 ", p73_coda, " km in coda e ", p73_fronte, " di fronte; R-60M ", p60_coda, " e ", p60_fronte);
    CHECK(p73_coda > 0.85 * m73.portata_coda_km);
    CHECK(p73_coda < 1.6 * m73.portata_coda_km);
    CHECK(p73_fronte < 0.6 * p73_coda);
    CHECK(p60_coda < p73_coda);
    CHECK(vede(m73, bersaglio(p73_coda * 900.0, true), 45.0, a).vede());
    CHECK(vede(m73, bersaglio(p73_coda * 1100.0, true), 45.0, a).motivo == MotivoCercatore::debole);
    CHECK(vede(m73, bersaglio(p73_fronte * 900.0, false), 45.0, a).vede());
    CHECK_FALSE(vede(m73, bersaglio(p73_fronte * 1150.0, false), 45.0, a).vede());
    // il campo: l'R-73 fino a ±45° dall'asse, l'R-60M fino a ±17°
    CHECK(vede(m73, bersaglio(3000.0, true, 40.0), 45.0, a).vede());
    CHECK(vede(m73, bersaglio(3000.0, true, 50.0), 45.0, a).motivo == MotivoCercatore::fuori_campo);
    CHECK(vede(m60, bersaglio(3000.0, true, 15.0), 17.0, a).vede());
    CHECK(vede(m60, bersaglio(3000.0, true, 20.0), 17.0, a).motivo == MotivoCercatore::fuori_campo);
    // il fondo caldo del suolo: guardando in basso serve più segnale, quindi si aggancia meno lontano
    const double d_limite = p73_coda * 900.0;
    CHECK(vede(m73, bersaglio(d_limite, true), 45.0, a).vede());
    CHECK(vede(m73, bersaglio(d_limite, true, 0.0, -d_limite * std::sin(6.0 * G)), 45.0, a).motivo == MotivoCercatore::debole);
    CHECK(vede(m73, bersaglio(d_limite, true, 0.0, -d_limite * std::sin(6.0 * G)), 45.0, a).rapporto < vede(m73, bersaglio(d_limite, true), 45.0, a).rapporto / 1.5);
    // il Sole dietro il bersaglio; una nube sulla linea; il terreno
    AmbienteIrst sole = a;
    sole.sole_su = true, sole.sole = {0.0, std::cos(3.0 * G), std::sin(3.0 * G)}, sole.sole_el_deg = 3.0;
    CHECK(vede(m73, bersaglio(3000.0, true), 45.0, sole).motivo == MotivoCercatore::sole);
    sole.sole = {std::sin(20.0 * G), std::cos(20.0 * G), 0.0};
    CHECK(vede(m73, bersaglio(3000.0, true), 45.0, sole).vede());
    AmbienteIrst nube = a;
    nube.nube = [](double, double, double, double, double, double) { return true; };
    CHECK(vede(m73, bersaglio(3000.0, true), 45.0, nube).motivo == MotivoCercatore::nube);
    AmbienteIrst pioggia = a;
    pioggia.pioggia = [](double, double, double) { return 10.0; };
    CHECK(vede(m73, bersaglio(d_limite, true), 45.0, pioggia).motivo == MotivoCercatore::debole);
}

TEST_CASE("aria-aria: il trapezio coi suoi tempi (porta 0,5 s, uscita 0,7 s, rientro 0,9 s, chiusura 0,5 s) e i suoi guasti") {
    const DatiTrapezio d = dati().trapezio;
    const auto fino_a = [&](Trapezio& t, Trapezio::Stato s, double massimo) {
        double sec = 0.0;
        while (t.stato() != s && sec < massimo) t.passo(DT, d), sec += DT;
        return sec;
    };
    Trapezio t;
    CHECK(t.chiuso());
    t.passo(DT, d);
    CHECK(t.chiuso());
    CHECK(t.aperto_s() == 0.0);
    t.chiedi(true);
    CHECK(fino_a(t, Trapezio::Stato::esce, 5.0) == doctest::Approx(d.porta_s).epsilon(0.08));
    CHECK(t.porta() == doctest::Approx(1.0));
    CHECK_FALSE(t.fuori());
    CHECK(fino_a(t, Trapezio::Stato::fuori, 5.0) == doctest::Approx(d.uscita_s).epsilon(0.08));
    CHECK(t.fuori());
    for (int i = 0; i < 60; ++i) t.passo(DT, d);
    CHECK(t.fuori_da_s() == doctest::Approx(1.0).epsilon(0.03));
    t.chiedi(false);
    CHECK(fino_a(t, Trapezio::Stato::porta_chiude, 5.0) == doctest::Approx(d.rientro_s).epsilon(0.08));
    CHECK(fino_a(t, Trapezio::Stato::dentro, 5.0) == doctest::Approx(d.chiusura_s).epsilon(0.08));
    CHECK(t.chiuso());
    // la porta è stata aperta, in tutto, il tempo dei quattro movimenti più il secondo fuori: circa 3,6 s
    CHECK(t.aperto_s() == doctest::Approx(d.porta_s + d.uscita_s + 1.0 + d.rientro_s + d.chiusura_s).epsilon(0.05));
    // lento: tre volte i tempi
    Trapezio lento;
    lento.imposta_guasto(Trapezio::Guasto::lento);
    lento.chiedi(true);
    CHECK(fino_a(lento, Trapezio::Stato::fuori, 20.0) == doctest::Approx((d.porta_s + d.uscita_s) * d.lento).epsilon(0.05));
    // bloccato dentro: non esce; bloccato fuori: esce e non rientra, e la porta resta aperta
    Trapezio dentro;
    dentro.imposta_guasto(Trapezio::Guasto::bloccato_dentro);
    dentro.chiedi(true);
    for (int i = 0; i < 600; ++i) dentro.passo(DT, d);
    CHECK(dentro.chiuso());
    Trapezio fuori;
    fuori.imposta_guasto(Trapezio::Guasto::bloccato_fuori);
    fuori.chiedi(true);
    for (int i = 0; i < 200; ++i) fuori.passo(DT, d);
    REQUIRE(fuori.fuori());
    fuori.chiedi(false);
    for (int i = 0; i < 600; ++i) fuori.passo(DT, d);
    CHECK(fuori.fuori());
    CHECK(fuori.aperto_s() > 12.0);
}

TEST_CASE("aria-aria: i limiti di lancio: armamento, carrello, quota, inclinazione, Mach, carico, velocità di rollio") {
    const DatiAriaAria da = dati();
    const DatiArma r27 = arma("r27r"), r73 = arma("r73"), r60 = arma("r60m");
    const DatiMissileAA &m27 = *da.trova("r27r"), &m73 = *da.trova("r73"), &m60 = *da.trova("r60m");
    StatoLancio s;
    CHECK(limite_lancio(r73, m73, da, s).empty());
    StatoLancio q = s;
    q.armamento = false;
    CHECK(limite_lancio(r73, m73, da, q) == "ARM. DISINSERITO");
    q = s, q.a_terra = true;
    CHECK(limite_lancio(r73, m73, da, q) == "CARRELLO COMPRESSO");
    q = s, q.quota_m = 10.0;
    CHECK(limite_lancio(r73, m73, da, q).find("QUOTA SOTTO") == 0);
    q = s, q.quota_m = 21000.0;
    CHECK(limite_lancio(r73, m73, da, q).find("QUOTA SOPRA") == 0);
    q = s, q.rollio_deg = -35.0;
    CHECK(limite_lancio(r73, m73, da, q).find("INCLINATO") == 0);
    q = s, q.mach = 1.3;
    CHECK(limite_lancio(r73, m73, da, q).find("MACH") == 0);
    // il carico al lancio: R-60M 7 g [M], R-27R 5 g [M], R-73 8 g (STIMA)
    q = s, q.nz = 6.0;
    CHECK(limite_lancio(r60, m60, da, q).empty());
    CHECK(limite_lancio(r73, m73, da, q).empty());
    CHECK(limite_lancio(r27, m27, da, q).find("CARICO OLTRE 5") == 0);
    q.nz = 7.5;
    CHECK(limite_lancio(r60, m60, da, q).find("CARICO OLTRE 7") == 0);
    // l'R-27R non si lancia rollando oltre 50°/s [M]
    q = s, q.rollio_deg_s = 60.0;
    CHECK(limite_lancio(r27, m27, da, q).find("ROLLIO") == 0);
    CHECK(limite_lancio(r73, m73, da, q).empty());
}

TEST_CASE("aria-aria: le zone di lancio misurate col missile del gioco: a Dр макс arriva e oltre no; a Dр2 макс arriva anche se manovra; sotto Dр мин non arma") {
    const Ambito amb{&suolo()};
    const DatiAriaAria da = dati();
    struct Caso {
        const char* id;
        double z, v0;
        std::array<double, 3> vb;
    };
    const double passo = 1.0 / 120.0;   // il sotto-passo del volo vero
    for (const Caso& c : {Caso{"r27r", 8000.0, 280.0, {0, 250.0, 0}}, Caso{"r27r", 3000.0, 280.0, {0, -250.0, 0}}, Caso{"r73", 5000.0, 250.0, {0, 250.0, 0}}, Caso{"r73", 5000.0, 250.0, {180.0, -180.0, 0}},
                          Caso{"r60m", 3000.0, 250.0, {0, 240.0, 0}}, Caso{"r60m", 8000.0, 300.0, {0, -250.0, 0}}}) {
        CAPTURE(std::string(c.id));
        CAPTURE(c.z);
        CAPTURE(c.vb[1]);
        const DatiArma d = arma(c.id);
        const std::array<double, 3> pos{0, 0, c.z}, vel{0, c.v0, 0}, dir{0, 1, 0};
        const ZonaLancio z = calcola_zona(d, da, pos, vel, dir, c.vb, amb);
        MESSAGE(std::string(c.id), " a ", c.z, " m, bersaglio a ", c.vb[1], " m/s lungo la linea: Dр мин ", z.min_m, ", Dр2 макс ", z.max2_m, ", Dр макс ", z.max_m);
        REQUIRE(z.valida);
        CHECK(z.min_m >= d.portata_min);
        CHECK(z.max_m <= d.portata_max);
        CHECK(z.max2_m <= z.max_m);
        CHECK(z.min_m < z.max2_m);
        const auto vola = [&](double r, double g) { return vola_missile(d, pos, vel, {0, r, c.z}, c.vb, g, amb, passo); };
        // a Dр макс contro un bersaglio che non manovra arriva; oltre no (se la massima non è quella dichiarata, che il missile del gioco può passare)
        CHECK(vola(z.max_m, 0.0).colpito);
        CHECK(vola(0.5 * (z.min_m + z.max_m), 0.0).colpito);
        if (z.max_m < d.portata_max - 1.0) CHECK_FALSE(vola(z.max_m * 1.12, 0.0).colpito);
        // a Dр2 макс arriva anche se il bersaglio vira via a 6 g; da Dр макс, se manovra, no (quando le due sono distinte)
        CHECK(vola(z.max2_m, da.manovra_g).colpito);
        if (z.max2_m < 0.85 * z.max_m && z.max_m < d.portata_max - 1.0) CHECK_FALSE(vola(z.max_m, da.manovra_g).colpito);
        // a Dр мин arriva armato; ben sotto, se la minima misurata è sopra quella dichiarata, la spoletta non è armata e non scoppia
        CHECK(vola(z.min_m * 1.05, 0.0).colpito);
        if (z.min_m > d.portata_min * 1.2) CHECK_FALSE(vola(z.min_m * 0.6, 0.0).colpito);
    }
    // vicinissimo e di fronte nessuno dei tre arma: il bersaglio passa prima del tempo d'armamento
    for (const char* id : {"r27r", "r73", "r60m"}) {
        CAPTURE(id);
        const DatiArma d = arma(id);
        const EsitoVoloAA e = vola_missile(d, {0, 0, 5000.0}, {0, 300.0, 0}, {0, 150.0, 5000.0}, {0, -300.0, 0}, 0.0, amb, passo);
        CHECK_FALSE(e.colpito);
        CHECK(e.distanza_minima < 100.0);
    }
    // il solutore a passi dà la stessa zona di quella calcolata in una volta, numero per numero, e in poche decine di voli
    {
        const DatiArma d = arma("r73");
        const std::array<double, 3> pos{0, 0, 5000.0}, vel{0, 250.0, 0}, dir{0, 1, 0}, vb{180.0, -180.0, 0};
        const ZonaLancio intera = calcola_zona(d, da, pos, vel, dir, vb, amb);
        SolutoreZona sol;
        sol.avvia(pos, vel, dir, vb);
        int chiamate = 0;
        while (!sol.passo(d, da, amb) && chiamate < 200) ++chiamate;
        CHECK_FALSE(sol.in_corso());
        CHECK(sol.esito().valida == intera.valida);
        CHECK(sol.esito().max_m == intera.max_m);
        CHECK(sol.esito().max2_m == intera.max2_m);
        CHECK(sol.esito().min_m == intera.min_m);
        MESSAGE("zona in ", sol.voli(), " voli di previsione");
        CHECK(sol.voli() <= 45);
    }
    // un bersaglio più veloce che scappa: nessuna zona
    const ZonaLancio nessuna = calcola_zona(arma("r60m"), da, {0, 0, 1000.0}, {0, 200.0, 0}, {0, 1, 0}, {0, 900.0, 0}, amb);
    CHECK_FALSE(nessuna.valida);
}

TEST_CASE("aria-aria: l'esito sull'aereo: dentro il raggio letale cade, oltre il raggio della spoletta è mancato, in mezzo dipende; i grandi reggono di più") {
    const DatiAriaAria da = dati();
    for (const char* id : {"r27r", "r73", "r60m"}) {
        CAPTURE(id);
        const DatiArma d = arma(id);
        const DatiMissileAA& m = *da.trova(id);
        CHECK(p_abbattuto(d, m, da, 0.5 * m.letale_m, false) == doctest::Approx(1.0));
        CHECK(p_abbattuto(d, m, da, d.sp.raggio * da.danno_per_raggio + 0.1, false) == doctest::Approx(0.0));
        const double meta = 0.5 * (m.letale_m + d.sp.raggio * da.danno_per_raggio);
        CHECK(p_abbattuto(d, m, da, meta, false) == doctest::Approx(0.5));
        CHECK(p_abbattuto(d, m, da, meta, true) == doctest::Approx(0.5 * m.fattore_grandi));
        CHECK(esito_aereo(d, m, da, 0.5 * m.letale_m, false, 0.999) == EsitoAereo::abbattuto);
        CHECK(esito_aereo(d, m, da, meta, false, 0.4) == EsitoAereo::abbattuto);
        CHECK(esito_aereo(d, m, da, meta, false, 0.6) == EsitoAereo::danneggiato);
        CHECK(esito_aereo(d, m, da, d.sp.raggio * da.danno_per_raggio + 1.0, false, 0.0) == EsitoAereo::mancato);
    }
}

TEST_CASE("aria-aria: il radar stabilizzato (D45): a muso alto il bersaglio alla stessa quota resta nel settore; i limiti dell'antenna restano dall'asse") {
    const DatiRadarBordo d = DatiRadarBordo::carica(DATI + "/radar/prizrak_radar.toml");
    // a 10 000 m col muso 7° su, verso nord
    const double b = 7.0 * G;
    const PosaIrst muso_su{{0.0, 0.0, 10000.0}, {0.0, std::cos(b), std::sin(b)}, {1, 0, 0}, {0.0, std::sin(b), -std::cos(b)}};
    const std::array<double, 3> vel{0.0, 250.0, 0.0};
    BersaglioAria q;
    q.id = 7001, q.x = 0.0, q.y = 55000.0, q.z = 10000.0, q.vy = -250.0, q.sigma_m2 = 5.0;
    const auto tracce = [&](bool stabilizzato, const PosaIrst& p, double centro_el = 0.0) {
        ComandoRadar c;
        c.leva = 2, c.modo = ModoRadar::snp, c.settore = d.settore_di_serie, c.barre = d.barre_di_serie, c.centro_el = centro_el;
        c.stabilizzato = stabilizzato;
        RadarBordo r;
        r.imposta(d, 1986);
        for (int i = 0; i < static_cast<int>(d.riscaldamento_s * 60.0) + 2; ++i) r.passo(DT, p, vel, c, {}, {});
        for (int i = 0; i < 20 * 60; ++i) r.passo(DT, p, vel, c, {q}, {});
        return r.tracce().size();
    };
    // il caso del catalogo: senza stabilizzazione il settore segue l'asse e il bersaglio, 7° sotto, ne esce; stabilizzato lo tiene
    CHECK(tracce(false, muso_su) == 0);
    CHECK(tracce(true, muso_su) == 1);
    // e non serve più abbassare a mano il centro; a mano, del resto, funzionava anche prima
    CHECK(tracce(false, muso_su, -7.0) == 1);
    // in volo livellato le due cose coincidono
    const PosaIrst livellato{{0.0, 0.0, 10000.0}, {0, 1, 0}, {1, 0, 0}, {0, 0, -1}};
    CHECK(tracce(false, livellato) == 1);
    CHECK(tracce(true, livellato) == 1);
    // i limiti meccanici dell'antenna restano dall'asse dell'aereo (−40° in basso): col muso 50° su, chi sta all'orizzonte è fuori
    const double a = 50.0 * G;
    const PosaIrst verticale{{0.0, 0.0, 10000.0}, {0.0, std::cos(a), std::sin(a)}, {1, 0, 0}, {0.0, std::sin(a), -std::cos(a)}};
    CHECK(tracce(true, verticale) == 0);
    // in virata: 40° d'inclinazione, il bersaglio 20° a destra della prua e all'orizzonte. Dall'asse sta molti gradi sopra o sotto; stabilizzato è nel settore
    const double f = 40.0 * G;
    const PosaIrst inclinato{{0.0, 0.0, 10000.0}, {0, 1, 0}, {std::cos(f), 0.0, -std::sin(f)}, {-std::sin(f), 0.0, -std::cos(f)}};
    BersaglioAria lato = q;
    lato.x = 40000.0 * std::sin(20.0 * G), lato.y = 40000.0 * std::cos(20.0 * G), lato.vx = -250.0 * std::sin(20.0 * G), lato.vy = -250.0 * std::cos(20.0 * G);
    q = lato;
    CHECK(tracce(false, inclinato) == 0);
    CHECK(tracce(true, inclinato) == 1);
}

TEST_CASE("aria-aria nel volo: l'R-73 dal trapezio: fuori in 1,2 s, la firma a porta aperta, l'aggancio dall'IRST, la zona, ПР, il lancio, massa e baricentro, il rientro") {
    VoloProva v(DATI);
    in_volo(v, carico("r73"), 2);
    REQUIRE(v.aria_aria_c_e());
    CHECK(v.famiglia_aa_scelta() == FamigliaAA::ir);
    CHECK(v.modo_hud() == VoloProva::ModoHud::att_voz);
    // un caccia in coda, 2500 m davanti: dentro la portata del telemetro dell'IRST
    v.aggiungi_aereo_prova(davanti(v, 2500.0, 0.0, 0.0, 7001), "F16", "", 5.0);
    aggancia_irst(v);
    REQUIRE(v.irst().agganciata());
    const Designato des = v.designato();
    CHECK(des.valido);
    CHECK(des.genere == Genere::aria);
    CHECK(des.da == Sorgente::irst);
    CHECK(v.distanza_designato_aria() == doctest::Approx(2500.0).epsilon(0.03));
    // il cercatore nella baia non vede: niente tono, niente ПР
    CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::spento);
    CHECK(v.cercatore_aa().motivo == "TRAPEZIO DENTRO");
    CHECK(v.tono_cercatore() == 0);
    CHECK_FALSE(v.lancio_consentito());
    CHECK_FALSE(v.trapezio_aperto());
    const unsigned chiusa = v.bersaglio().configurazioni;
    // la zona c'è già: viene dal designato, che ha la distanza
    passi(v, 2.2);
    const auto zona = v.zona_lancio();
    REQUIRE(zona);
    MESSAGE("R-73 in coda a 2500 m, 5000 m di quota: Dр мин ", (*zona)[2], ", Dр2 макс ", (*zona)[1], ", Dр макс ", (*zona)[0]);
    CHECK((*zona)[2] < 2500.0);
    CHECK((*zona)[0] > 2500.0);
    CHECK((*zona)[1] <= (*zona)[0]);
    // il primo gesto: il pulsante di lancio porta fuori il trapezio. La porta in 0,5 s, il missile nel flusso a 1,2 s
    const double massa0 = v.aereo().massa();
    const MasseCarico carico0 = v.masse_a_bordo();
    premi(v, &ComandiBanco::sgancio);
    CHECK(nel_registro(v, "TRAPEZIO L1: FUORI"));
    CHECK(v.trapezio_aperto());
    CHECK(v.bombe().empty());
    passi(v, 0.4);
    CHECK(v.trapezio(0).stato() == Trapezio::Stato::porta_apre);
    CHECK(v.cercatore_aa().motivo == "TRAPEZIO IN MOTO");
    // la firma a porta aperta: una configurazione in più, da subito
    CHECK(v.bersaglio().configurazioni != chiusa);
    passi(v, 0.5);
    CHECK(v.trapezio(0).stato() == Trapezio::Stato::esce);
    passi(v, 0.4);
    CHECK(v.trapezio(0).fuori());
    CHECK(v.trapezio(1).chiuso());   // solo quello che serve
    // sulla rotaia il cercatore guarda dove gli dice l'IRST e aggancia in 0,3 s: il tono, e ПР dentro la zona
    passi(v, 0.5);
    CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::agganciato);
    CHECK(v.cercatore_aa().vero == 7001);
    CHECK(v.cercatore_aa().da == Sorgente::irst);
    CHECK(nel_registro(v, "CERCATORE R-73: AGGANCIATO · IRST"));
    CHECK(v.tono_cercatore() == 2);
    CHECK(v.lancio_consentito());
    CHECK_FALSE(v.allontanati());
    foto(v, "hud_r73_pr_irst");
    {
        ComandiBanco km;
        v.premi_tasto_mfd_prova(1, VoloProva::ARMA, km, -1);
        v.passo({}, DT);
        foto(v, "pagina_arma_r73");
    }
    // il secondo gesto: lo stesso pulsante lancia. Il motore si accende sulla rotaia
    premi(v, &ComandiBanco::sgancio);
    REQUIRE(v.bombe().size() == 1);
    CHECK(nel_registro(v, "LANCIO R-73 N. 1 · L1"));
    CHECK(v.aereo().massa() == doctest::Approx(massa0 - 105.0).epsilon(0.0005));
    CHECK(v.in_stazione(v.arma_scelta()) == 1);
    // il baricentro: via 105 kg dalla laterale sinistra, che sta 3,78 m davanti al baricentro e 1,4 m a sinistra: va indietro e a destra
    const MasseCarico carico1 = v.masse_a_bordo();
    CHECK(carico1.massa == doctest::Approx(carico0.massa - 105.0));
    CHECK(carico1.sy - carico0.sy == doctest::Approx(105.0 * 1.4).epsilon(0.01));
    CHECK(carico1.sx - carico0.sx == doctest::Approx(-105.0 * 3.78).epsilon(0.01));
    REQUIRE(v.rapporto_aria().lanci.size() == 1);
    CHECK(v.rapporto_aria().lanci[0].distanza_m == doctest::Approx(2500.0).epsilon(0.05));
    CHECK(v.guide().back().f == Famiglia::aria_ir);
    CHECK(v.guide().back().bersaglio == 7001);
    // l'aereo resta sbilanciato: un R-73 solo, a destra; il trapezio di sinistra rientra 0,3 s dopo e la porta si chiude
    passi(v, 0.2);
    CHECK(v.trapezio(0).fuori());
    passi(v, 0.3);
    CHECK(v.trapezio(0).stato() == Trapezio::Stato::rientra);
    foto(v, "esterna_lancio_trapezio", "esterna");
    passi(v, 1.6);
    CHECK(v.trapezio(0).chiuso());
    CHECK_FALSE(v.trapezio_aperto());
    CHECK(v.bersaglio().configurazioni == chiusa);
    // la porta è stata aperta poco più di tre secondi (29 §13.5: circa 3 s per un R-73)
    MESSAGE("porta laterale aperta per ", v.rapporto_aria().trapezio_aperto_s, " s");
    CHECK(v.rapporto_aria().trapezio_aperto_s > 3.0);
    CHECK(v.rapporto_aria().trapezio_aperto_s < 5.5);
    // il missile arriva: l'aereo è abbattuto o danneggiato, e i resti del missile sono una prova
    passi(v, 8.0);
    CHECK(v.bombe().empty());
    const auto& l = v.rapporto_aria().lanci[0];
    MESSAGE("R-73 n. 1: esito ", l.esito, ", a ", l.scarto_m, " m, in ", l.durata_s, " s, ", l.v_max, " m/s al massimo");
    CHECK((l.esito == 'a' || l.esito == 'd'));
    CHECK(l.scarto_m <= 5.0);
    CHECK(v.rapporto_aria().abbattuti + v.rapporto_aria().danneggiati == 1);
    CHECK(v.missili_a_terra().size() == 1);
    CHECK(v.prove().ha_chiave("est_missile:resti") != v.prove().ha_chiave("missile:resti"));
    if (l.esito == 'a') {
        CHECK(nel_registro(v, "ABBATTUTO UN AEREO"));
        CHECK(v.sorgenti_ir().empty());   // non c'è più
        CHECK(v.rottami_aerei().size() == 1);
    }
    // lo stato del teatro li porta alla sortita dopo
    const StatoTeatro st = StatoTeatro::da_testo(v.chiudi_sortita(600.0).in_testo());
    CHECK(st.missili.size() == 1);
    CHECK(st.rottami.size() == v.rottami_aerei().size());
}

TEST_CASE("aria-aria nel volo: il cercatore si aggancia da ogni sorgente: IRST, radar, casco (ШЛЕМ) e asse (Фи0); senza designazione no; l'R-60M solo entro ±17°") {
    // dal casco: l'anello sul bersaglio, 30° fuori asse. L'R-73 lo prende subito, senza IRST né radar e senza distanza: ПР vuol dire «il cercatore vede»
    {
        VoloProva v(DATI);
        in_volo(v, carico("r73"), 2);
        for (int i = 0; i < 3; ++i) premi(v, &ComandiBanco::modo_vicino);
        REQUIRE(v.modo_vicino() == ModoVicino::shlem);
        const double az = v.anello_casco().az, el = v.anello_casco().el;
        v.aggiungi_aereo_prova(davanti(v, 3000.0, az, el, 7002), "F16", "", 5.0);
        trapezio_fuori(v);
        CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::agganciato);
        CHECK(v.cercatore_aa().da == Sorgente::casco);
        CHECK(nel_registro(v, "CERCATORE R-73: AGGANCIATO · CASCO"));
        CHECK_FALSE(v.zona_lancio());
        CHECK(v.distanza_designato_aria() < 0.0);
        CHECK(v.lancio_consentito());
        foto(v, "hud_casco_r73");
        Tela t;
        CHECK(difetti_hud(v, t) == 0);
        CHECK(scritta(v, "CERC AGG Ш"));
        CHECK(scritta(v, "SENZA ЗРП"));
    }
    // dall'asse, Фи0: niente sensori dell'aereo, il cercatore guarda avanti
    {
        VoloProva v(DATI);
        in_volo(v, carico("r73"), 2);
        for (int i = 0; i < 4; ++i) premi(v, &ComandiBanco::modo_vicino);
        REQUIRE(v.modo_vicino() == ModoVicino::fi0);
        CHECK(nel_registro(v, "ФИ0: IL CERCATORE GUARDA SULL'ASSE"));
        v.aggiungi_aereo_prova(davanti(v, 4000.0, 0.5, 0.0, 7003), "F16", "", 5.0);
        trapezio_fuori(v);
        CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::agganciato);
        CHECK(v.cercatore_aa().da == Sorgente::hud);
        CHECK(nel_registro(v, "CERCATORE R-73: AGGANCIATO · ФИ0"));
        CHECK(v.lancio_consentito());
        Tela t;
        CHECK(difetti_hud(v, t) == 0);
        // fuori dal campo istantaneo del cercatore (2,5°) non lo prende
        VoloProva w(DATI);
        in_volo(w, carico("r73"), 2);
        w.prova_modo_vicino(ModoVicino::fi0);
        w.aggiungi_aereo_prova(davanti(w, 4000.0, 6.0, 0.0, 7003), "F16", "", 5.0);
        trapezio_fuori(w);
        CHECK(w.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::cerca);
        CHECK(w.cercatore_aa().motivo == "NIENTE LÌ");
        CHECK(w.tono_cercatore() == 1);
        CHECK_FALSE(w.lancio_consentito());
        premi(w, &ComandiBanco::sgancio);
        CHECK(nel_registro(w, "LANCIO NEGATO: CERCATORE NON AGGANCIATO"));
        CHECK(w.bombe().empty());
    }
    // dal radar in РНП: a 9 km, oltre il telemetro dell'IRST; c'è la distanza e quindi la zona
    {
        VoloProva v(DATI);
        in_volo(v, carico("r73"), 2);
        v.aggiungi_aereo_prova(davanti(v, 9000.0, 0.0, 0.0, 7004), "F16", "", 5.0);
        aggancia_radar(v);
        REQUIRE(v.radar_bordo().agganciata());
        CHECK(v.designato().da == Sorgente::radar);
        trapezio_fuori(v);
        CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::agganciato);
        CHECK(v.cercatore_aa().da == Sorgente::radar);
        passi(v, 1.5);
        REQUIRE(v.zona_lancio());
        Tela t;
        CHECK(difetti_hud(v, t) == 0);
        CHECK(scritta(v, "ЗРП"));
    }
    // senza niente che designi: il trapezio esce, il cercatore non sa dove guardare
    {
        VoloProva v(DATI);
        in_volo(v, carico("r73"), 2);
        v.aggiungi_aereo_prova(davanti(v, 3000.0, 0.0, 0.0, 7005), "F16", "", 5.0);
        trapezio_fuori(v);
        CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::cerca);
        CHECK(v.cercatore_aa().motivo == "NO DESIGNAZIONE");
        // lasciato lì, dopo 12 s il trapezio rientra da sé
        passi(v, 12.0);
        CHECK(nel_registro(v, "TRAPEZIO L1: RIENTRA, NESSUN LANCIO"));
        passi(v, 2.0);
        CHECK_FALSE(v.trapezio_aperto());
    }
    // l'R-60M: ±17°. A 12° dall'asse col casco sì, a 30° no; e col casco il bersaglio va tenuto nell'anello
    {
        VoloProva v(DATI);
        in_volo(v, carico("r60m"), 2);
        CHECK(v.in_stazione(v.arma_scelta()) == 4);
        for (int i = 0; i < 3; ++i) premi(v, &ComandiBanco::modo_vicino);
        const double az = v.anello_casco().az, el = v.anello_casco().el;
        REQUIRE(std::hypot(az, el) < 15.0);
        v.aggiungi_aereo_prova(davanti(v, 2500.0, az, el, 7006), "F16", "", 5.0);
        trapezio_fuori(v);
        CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::agganciato);
        // l'aereo se ne va dall'anello (qui: sparisce): perso, e la voce lo dice
        v.togli_aerei_prova();
        passi(v, 0.2);
        CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::cerca);
        CHECK(nel_registro(v, "CERCATORE R-60M: PERSO"));
        // uno a 30° dall'asse: fuori dal campo di designazione dell'R-60M
        VoloProva w(DATI);
        in_volo(w, carico("r60m"), 2);
        w.aggiungi_aereo_prova(davanti(w, 9000.0, 30.0, 0.0, 7007), "F16", "", 5.0);
        w.prova_pannello("pul", 2);
        passi(w, 32.0);
        w.prova_modo_vicino(ModoVicino::opt);
        w.prova_cursore(0.0, 0.0);
        // lo aggancia il radar dalla lista: il settore stretto portato lì, perché la traccia abbia la sua velocità
        w.prova_centro_ricerca(30.0, 0.0);
        w.prova_radar(ModoRadar::snp, 0, 1);
        passi(w, 8.0);
        int numero = 0;
        for (const TracciaBordo& tr : w.radar_bordo().tracce())
            if (tr.vero == 7007) numero = tr.numero;
        REQUIRE(numero > 0);
        w.prova_modo_vicino(ModoVicino::nessuno);
        ComandiBanco c0;
        w.premi_tasto_mfd_prova(0, VoloProva::MET, c0, VoloProva::RCS);
        w.prova_menu_aria(0);
        for (int i = 0; i < 12 && w.aria_scelta() != numero; ++i) w.prova_tasto_aria(7);
        REQUIRE(w.aria_scelta() == numero);
        w.prova_tasto_aria(8);
        passi(w, 3.0);
        INFO(coda_registro(w));
        REQUIRE(w.radar_bordo().agganciata());
        trapezio_fuori(w);
        CHECK(w.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::cerca);
        CHECK(w.cercatore_aa().motivo == "FUORI CAMPO");
        CHECK_FALSE(w.lancio_consentito());
    }
}

TEST_CASE("aria-aria nel volo: i guasti del trapezio; un limite di lancio nega il lancio e il trapezio resta dentro") {
    VoloProva v(DATI);
    in_volo(v, carico("r73"), 2);
    v.aggiungi_aereo_prova(davanti(v, 2500.0, 0.0, 0.0, 7001), "F16", "", 5.0);
    aggancia_irst(v);
    // bloccato dentro: non esce, e lo dice
    v.prova_guasto_trapezio(0, Trapezio::Guasto::bloccato_dentro);
    premi(v, &ComandiBanco::sgancio);
    CHECK(nel_registro(v, "TRAPEZIO L1: BLOCCATO, NON ESCE"));
    passi(v, 3.0);
    CHECK_FALSE(v.trapezio_aperto());
    CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::spento);
    // lento: tre volte il tempo
    VoloProva w(DATI);
    in_volo(w, carico("r73"), 2);
    w.aggiungi_aereo_prova(davanti(w, 2500.0, 0.0, 0.0, 7001), "F16", "", 5.0);
    aggancia_irst(w);
    w.prova_guasto_trapezio(0, Trapezio::Guasto::lento);
    premi(w, &ComandiBanco::sgancio);
    passi(w, 2.0);
    CHECK_FALSE(w.trapezio(0).fuori());
    passi(w, 2.0);
    CHECK(w.trapezio(0).fuori());
    // bloccato fuori: dopo il lancio non rientra, e la firma a porta aperta resta
    w.prova_guasto_trapezio(0, Trapezio::Guasto::bloccato_fuori);
    passi(w, 0.6);
    REQUIRE(w.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::agganciato);
    const unsigned aperta = w.bersaglio().configurazioni;
    premi(w, &ComandiBanco::sgancio);
    REQUIRE(w.bombe().size() == 1);
    passi(w, 6.0);
    CHECK(w.trapezio(0).fuori());
    CHECK(nel_registro(w, "TRAPEZIO L1: BLOCCATO FUORI"));
    CHECK(w.bersaglio().configurazioni == aperta);
    // inclinato oltre il limite della baia: il pulsante non porta fuori niente
    VoloProva z(DATI);
    in_volo(z, carico("r73"), 2);
    z.aggiungi_aereo_prova(davanti(z, 2500.0, 0.0, 0.0, 7001), "F16", "", 5.0);
    aggancia_irst(z);
    CHECK(z.limite_lancio_aria().empty());
    // inclinato oltre 30°: negato (29 §13.5)
    ComandiBanco vira;
    vira.volo.cloche_x = 1.0;
    for (int i = 0; i < 400 && std::abs(z.aereo().rollio()) < 45.0; ++i) z.passo(vira, DT);
    REQUIRE(std::abs(z.aereo().rollio()) > 30.0);
    CHECK(z.limite_lancio_aria().find("INCLINATO") == 0);
    premi(z, &ComandiBanco::sgancio);
    CHECK(nel_registro(z, "LANCIO NEGATO: INCLINATO"));
    CHECK_FALSE(z.trapezio_aperto());
}

TEST_CASE("aria-aria nel volo: l'R-27R dall'eiettore: serve il radar in РНП, le baie si aprono, l'AKU-470 espelle, il radar illumina fino all'impatto") {
    VoloProva v(DATI);
    in_volo(v, carico("r73"), 0);
    CHECK(v.famiglia_aa_scelta() == FamigliaAA::sar);
    CHECK(v.modo_hud() == VoloProva::ModoHud::att_voz);
    // un caccia che viene incontro, a 30 km
    v.aggiungi_aereo_prova(sulla_rotta(v, 42000.0, 7001, true), "F16", "", 5.0);
    // senza radar: niente
    premi(v, &ComandiBanco::sgancio);
    CHECK(nel_registro(v, "LANCIO NEGATO: RADAR SPENTO"));
    CHECK_FALSE(v.baie_aperte());
    aggancia_radar(v);
    REQUIRE(v.radar_bordo().agganciata());
    CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::agganciato);
    passi(v, 2.2);
    const auto zona = v.zona_lancio();
    REQUIRE(zona);
    const double dist = v.distanza_designato_aria();
    MESSAGE("R-27R di fronte a ", dist, " m, 5000 m di quota: Dр мин ", (*zona)[2], ", Dр2 макс ", (*zona)[1], ", Dр макс ", (*zona)[0]);
    CHECK(dist > (*zona)[2]);
    CHECK(dist < (*zona)[0]);
    CHECK(v.lancio_consentito());
    Tela t;
    CHECK(difetti_hud(v, t) == 0);
    CHECK(scritta(v, "РЛС ИЗЛ РНП"));
    CHECK(scritta(v, "ЗРП"));
    foto(v, "hud_r27r_zona_pr");
    {
        ComandiBanco km;
        v.premi_tasto_mfd_prova(1, VoloProva::ARMA, km, -1);
        v.passo({}, DT);
        foto(v, "pagina_arma_r27r");
    }
    const double massa0 = v.aereo().massa();
    premi(v, &ComandiBanco::sgancio);
    // le baie si aprono in 2,5 s: fino ad allora il missile è a bordo
    CHECK(v.bombe().empty());
    passi(v, 2.3);
    CHECK(v.bombe().empty());
    passi(v, 0.3);
    REQUIRE(v.bombe().size() == 1);
    CHECK(nel_registro(v, "LANCIO R-27R N. 1 · B1"));
    CHECK(nel_registro(v, "IL RADAR ILLUMINA"));
    CHECK(v.aereo().massa() == doctest::Approx(massa0 - 253.0).epsilon(0.0005));
    // espulso verso il basso a 6 m/s: sotto l'aereo, e più lento di lui finché il motore non si accende (0,3 s)
    const auto giu = v.aereo().verso_mondo({0, 0, 1});
    const Ordigno& b = v.bombe().front();
    const auto& s = v.aereo().stato();
    CHECK((b.x - s.x) * giu[0] + (b.y - s.y) * giu[1] + (b.z - s.z) * giu[2] > 1.0);
    const double v_lancio = std::hypot(b.vx, b.vy);
    passi(v, 0.2);
    CHECK(std::hypot(v.bombe().front().vx, v.bombe().front().vy) <= v_lancio + 0.5);
    passi(v, 0.6);
    CHECK(std::hypot(v.bombe().front().vx, v.bombe().front().vy) > v_lancio + 20.0);
    foto(v, "esterna_lancio_eiettore", "esterna");
    // le baie si richiudono; il radar illumina, e il bersaglio lo «sa»
    passi(v, 5.0);
    CHECK_FALSE(v.baie_aperte());
    CHECK(v.guide().front().illuminato);
    CHECK(v.illuminati_dal_radar().count(7001) == 1);
    // arriva
    for (int i = 0; i < 60 * 60 && !v.bombe().empty(); ++i) v.passo({}, DT);
    REQUIRE(v.rapporto_aria().lanci.size() == 1);
    const auto& l = v.rapporto_aria().lanci[0];
    MESSAGE("R-27R n. 1: esito ", l.esito, ", a ", l.scarto_m, " m, in ", l.durata_s, " s, ", l.v_max, " m/s al massimo; illuminazione ", v.rapporto_aria().illuminazione_s, " s");
    CHECK((l.esito == 'a' || l.esito == 'd'));
    CHECK(l.scarto_m <= 12.0);
    CHECK(v.rapporto_aria().illuminazione_s == doctest::Approx(l.durata_s).epsilon(0.1));
    CHECK(v.radar_aggancio_s() > l.durata_s);
}

TEST_CASE("aria-aria nel volo: l'R-27R che perde l'illuminazione va dritto: radar spento, bersaglio nella tacca Doppler, fuori dal cono") {
    // lanciato bene, poi il radar si spegne: entro la memoria del missile riprende, oltre no
    const auto lancia = [](VoloProva& v, double dist, bool incontro) {
        in_volo(v, carico("r73"), 0);
        v.aggiungi_aereo_prova(sulla_rotta(v, dist, 7001, incontro), "F16", "", 5.0);
        aggancia_radar(v);
        REQUIRE(v.radar_bordo().agganciata());
        passi(v, 2.2);
        premi(v, &ComandiBanco::sgancio);
        passi(v, 3.2);
        REQUIRE(v.bombe().size() == 1);
    };
    {
        VoloProva v(DATI);
        lancia(v, 30000.0, true);
        passi(v, 3.0);
        CHECK(v.guide().front().illuminato);
        v.prova_pannello("pul", 0);   // radar spento
        passi(v, 1.0);
        CHECK_FALSE(v.guide().front().illuminato);
        CHECK_FALSE(v.guide().front().persa);
        passi(v, 2.0);
        CHECK(v.guide().front().persa);
        CHECK(nel_registro(v, "R-27R N. 1: BERSAGLIO PERSO (SENZA ILLUMINAZIONE), VA DRITTO"));
        for (int i = 0; i < 70 * 60 && !v.bombe().empty(); ++i) v.passo({}, DT);
        const auto& l = v.rapporto_aria().lanci[0];
        MESSAGE("senza illuminazione: esito ", l.esito, ", passato a ", l.scarto_m, " m");
        CHECK((l.esito == 'm' || l.esito == 't' || l.esito == 'i'));
        CHECK(l.scarto_m > 12.0);
        CHECK(v.rapporto_aria().abbattuti + v.rapporto_aria().danneggiati == 0);
        // i resti a terra sono comunque una prova
        CHECK(v.missili_a_terra().size() == 1);
    }
    // il bersaglio vira al traverso: cade nella tacca Doppler, il radar lo perde e con lui il missile
    {
        VoloProva v(DATI);
        in_volo(v, carico("r73"), 0);
        SorgenteIR q = sulla_rotta(v, 36000.0, 7001, true);
        v.aggiungi_aereo_prova(q, "F16", "", 5.0);
        aggancia_radar(v);
        REQUIRE(v.radar_bordo().agganciata());
        passi(v, 2.2);
        premi(v, &ComandiBanco::sgancio);
        passi(v, 3.2);
        REQUIRE(v.bombe().size() == 1);
        // ora lo stesso aereo va al traverso (lo si rimette lì con la velocità girata di 90°)
        const auto ora = v.sorgenti_ir();
        REQUIRE(ora.size() == 1);
        SorgenteIR traverso = ora[0];
        const auto& s = v.aereo().stato();
        const double lx = traverso.x - s.x, ly = traverso.y - s.y, ln = std::hypot(lx, ly);
        traverso.vx = -ly / ln * 250.0, traverso.vy = lx / ln * 250.0, traverso.vz = 0.0;
        traverso.avanti = {traverso.vx / 250.0, traverso.vy / 250.0, 0.0};
        v.togli_aerei_prova();
        v.aggiungi_aereo_prova(traverso, "F16", "", 5.0);
        passi(v, 8.0);
        CHECK(v.guide().empty() == v.bombe().empty());
        CHECK((v.bombe().empty() || v.guide().front().persa));
        CHECK(nel_registro(v, "SENZA ILLUMINAZIONE"));
    }
    // fuori dal cono di designazione (±50°) non si lancia: il radar lo tiene, il missile no
    {
        VoloProva v(DATI);
        in_volo(v, carico("r73"), 0);
        v.aggiungi_aereo_prova(davanti(v, 15000.0, 60.0, 0.0, 7001), "F16", "", 5.0);
        v.prova_pannello("pul", 2);
        passi(v, 32.0);
        v.prova_centro_ricerca(60.0, 0.0);
        v.prova_radar(ModoRadar::snp, 0, 1);
        passi(v, 8.0);
        int numero = 0;
        for (const TracciaBordo& tr : v.radar_bordo().tracce())
            if (tr.vero == 7001) numero = tr.numero;
        REQUIRE(numero > 0);
        ComandiBanco c0;
        v.premi_tasto_mfd_prova(0, VoloProva::MET, c0, VoloProva::RCS);
        v.prova_menu_aria(0);
        for (int i = 0; i < 12 && v.aria_scelta() != numero; ++i) v.prova_tasto_aria(7);
        v.prova_tasto_aria(8);
        passi(v, 3.0);
        INFO(coda_registro(v));
        REQUIRE(v.radar_bordo().agganciata());
        CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::cerca);
        CHECK(v.cercatore_aa().motivo == "FUORI ASSE");
        CHECK_FALSE(v.lancio_consentito());
        premi(v, &ComandiBanco::sgancio);
        CHECK(nel_registro(v, "LANCIO NEGATO: FUORI ASSE"));
    }
}

TEST_CASE("aria-aria nel volo: ПР e ОТВ seguono la zona: oltre Dр макс niente ПР, dentro sì, sotto Dр мин ОТВ; un lancio poco sotto Dр макс arriva") {
    // in coda, col radar: a 20 km è oltre la massima dell'R-73 in coda; a 6 km dentro
    VoloProva lontano(DATI);
    in_volo(lontano, carico("r73"), 2);
    lontano.aggiungi_aereo_prova(davanti(lontano, 27000.0, 0.0, 0.0, 7001), "F16", "", 5.0);
    aggancia_radar(lontano);
    REQUIRE(lontano.radar_bordo().agganciata());
    trapezio_fuori(lontano);
    passi(lontano, 1.5);
    const auto z = lontano.zona_lancio();
    REQUIRE(z);
    MESSAGE("R-73 in coda col radar: Dр мин ", (*z)[2], ", Dр2 макс ", (*z)[1], ", Dр макс ", (*z)[0]);
    CHECK((*z)[0] < 20000.0);
    CHECK(lontano.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::cerca);   // a 27 km in coda il cercatore non lo vede nemmeno
    CHECK_FALSE(lontano.lancio_consentito());
    // poco sotto Dр макс: ПР, e il missile arriva (il bersaglio non manovra)
    VoloProva v(DATI);
    in_volo(v, carico("r73"), 2);
    const double dist = 0.9 * (*z)[0];
    v.aggiungi_aereo_prova(davanti(v, dist, 0.0, 0.0, 7001), "F16", "", 5.0);
    aggancia_radar(v);
    REQUIRE(v.radar_bordo().agganciata());
    trapezio_fuori(v);
    passi(v, 1.5);
    REQUIRE(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::agganciato);
    CHECK(v.lancio_consentito());
    CHECK_FALSE(v.allontanati());
    premi(v, &ComandiBanco::sgancio);
    REQUIRE(v.bombe().size() == 1);
    for (int i = 0; i < 45 * 60 && !v.bombe().empty(); ++i) v.passo({}, DT);
    const auto& l = v.rapporto_aria().lanci[0];
    MESSAGE("lanciato a ", l.distanza_m, " m (0,9 Dр макс): esito ", l.esito, " in ", l.durata_s, " s");
    CHECK((l.esito == 'a' || l.esito == 'd'));
    // di fronte e vicinissimo: sotto la minima c'è ОТВ e non ПР
    VoloProva vicino(DATI);
    in_volo(vicino, carico("r73"), 0);
    vicino.aggiungi_aereo_prova(sulla_rotta(vicino, 40000.0, 7001, true), "F16", "", 5.0);
    aggancia_radar(vicino);
    REQUIRE(vicino.radar_bordo().agganciata());
    bool otv = false, pr_sotto = false;
    for (int i = 0; i < 60 * 60 && vicino.distanza_designato_aria() > 600.0; ++i) {
        vicino.passo({}, DT);
        const auto zz = vicino.zona_lancio();
        if (zz && vicino.distanza_designato_aria() >= 0.0 && vicino.distanza_designato_aria() < (*zz)[2] * 0.95) {
            otv = otv || vicino.allontanati();
            pr_sotto = pr_sotto || vicino.lancio_consentito();
        }
    }
    CHECK(otv);
    CHECK_FALSE(pr_sotto);
}

TEST_CASE("aria-aria nel volo: il designato unico (D36): d'aria per i missili e il cannone su ВОЗД., di terra per le bombe; le bombe restano bit per bit") {
    // la stessa sortita con una KAB sganciata, con la regola accesa e spenta, con un aereo agganciato dall'IRST: la bomba e il volo non cambiano
    const auto corsa = [](bool regola, bool aereo, std::vector<double>& fuori) {
        VoloProva v(DATI);
        RegoleVolo r = v.regole();
        r.guasti_avionica = false;
        r.aria_aria_081 = regola;
        v.imposta_regole(r);
        CaricoMissione c;
        c.baie[0] = baia("kab500l", 1), c.baie[1] = baia("kab500l", 1), c.baie[2] = baia("r73", 1), c.baie[3] = baia("r73", 1);
        v.imposta_carico(c);
        v.imposta_partenza(50.18, 9.60, 3000.0, 90.0);
        ComandiBanco k;
        k.volo.quota = true;
        v.passo(k, DT);
        ComandiBanco tor;
        tor.torretta = true;
        v.passo(tor, DT);
        passi(v, 6.0);
        const auto& s = v.aereo().stato();
        const double px = s.x + 6000.0, py = s.y;
        v.punta_torretta_su(px, py, v.terreno().quota(px, py));
        if (aereo) {
            v.aggiungi_aereo_prova(davanti(v, 2500.0, 0.0, 1.0, 7001), "F16", "", 5.0);
            v.prova_pannello("irst", 1);
            v.prova_cursore(0.0, 1.0);
            v.prova_modo_vicino(ModoVicino::opt);
            passi(v, 0.2);
            premi(v, &ComandiBanco::aggancio);
            passi(v, 1.0);
            v.prova_modo_vicino(ModoVicino::nessuno);
            fuori.push_back(v.irst().agganciata() ? 1.0 : 0.0);
        }
        passi(v, 1.0);
        const Designato d = v.designato();
        fuori.insert(fuori.end(), {d.valido ? 1.0 : 0.0, static_cast<double>(d.genere), d.x, d.y, d.z});
        fuori.push_back(v.scarto_sgancio() ? *v.scarto_sgancio() : -1.0);
        premi(v, &ComandiBanco::sgancio);
        passi(v, 12.0);
        for (const Ordigno& b : v.bombe()) fuori.insert(fuori.end(), {b.x, b.y, b.z, b.vx, b.vy, b.vz});
        for (const auto& p : v.impatti()) fuori.insert(fuori.end(), {p[0], p[1], p[2]});
        fuori.push_back(static_cast<double>(v.impronta() >> 11));
        fuori.push_back(static_cast<double>(v.lancio_consentito()));
    };
    std::vector<double> spenta, accesa, con_aereo, spenta_con_aereo;
    corsa(false, false, spenta);
    corsa(true, false, accesa);
    corsa(true, true, con_aereo);
    corsa(false, true, spenta_con_aereo);
    REQUIRE(spenta.size() > 10);
    CHECK(spenta[0] == 1.0);
    CHECK(spenta[1] == static_cast<double>(Genere::terra));
    CHECK(spenta == accesa);
    // con un aereo agganciato dall'IRST intanto che si sgancia: l'IRST è agganciato davvero, e la regola non cambia niente
    REQUIRE(con_aereo.size() == spenta_con_aereo.size());
    CHECK(con_aereo[0] == 1.0);
    CHECK(con_aereo[2] == static_cast<double>(Genere::terra));
    CHECK(spenta_con_aereo == con_aereo);
    // chi è il designato, secondo l'arma che si punta
    VoloProva v(DATI);
    CaricoMissione c;
    c.baie[0] = baia("kab500l", 1), c.baie[1] = baia("kab500l", 1), c.baie[2] = baia("r73", 1), c.baie[3] = baia("r73", 1);
    in_volo(v, c, 0);
    ComandiBanco tor;
    tor.torretta = true;
    v.passo(tor, DT);
    passi(v, 6.0);
    const auto& s = v.aereo().stato();
    v.punta_torretta_su(s.x + 6000.0, s.y, v.terreno().quota(s.x + 6000.0, s.y));
    v.aggiungi_aereo_prova(davanti(v, 2500.0, 0.0, 1.0, 7001), "F16", "", 5.0);
    v.prova_pannello("irst", 1);
    v.prova_cursore(0.0, 1.0);
    v.prova_modo_vicino(ModoVicino::opt);
    passi(v, 0.2);
    premi(v, &ComandiBanco::aggancio);
    passi(v, 1.0);
    v.prova_modo_vicino(ModoVicino::nessuno);
    REQUIRE(v.irst().agganciata());
    REQUIRE(v.designato_terra().valido);
    // con le bombe sulla stazione: quello di terra
    CHECK(v.designato().genere == Genere::terra);
    CHECK(v.designato().x == v.designato_terra().x);
    // col missile aria-aria: quello d'aria, lo stesso che dà designato_aria()
    v.prova_pannello("staz", 2);
    CHECK(v.designato().genere == Genere::aria);
    CHECK(v.designato().x == v.designato_aria().x);
    CHECK(v.designato().da == Sorgente::irst);
    // col cannone: quello del selettore ВОЗД.–ЗЕМЛЯ
    v.prova_pannello("staz", 3);
    v.prova_aria(true);
    CHECK(v.designato().genere == Genere::aria);
    CHECK(v.designato_cannone().genere == Genere::aria);
    v.prova_aria(false);
    CHECK(v.designato().genere == Genere::terra);
    CHECK(v.designato_cannone().genere == Genere::terra);
    // mai dell'altro genere (08 §3.5): lasciato l'aereo, col missile aria-aria sulla stazione il designato non c'è, anche se la torretta tiene
    // il suo punto; e il cannone su ВОЗД. non prende il punto di terra
    v.irst_prova_lascia();
    v.passo({}, DT);
    v.prova_pannello("staz", 2);
    CHECK_FALSE(v.designato().valido);
    CHECK_FALSE(v.designato_aria().valido);
    CHECK(v.designato_terra().valido);
    v.prova_pannello("staz", 3);
    v.prova_aria(true);
    CHECK_FALSE(v.designato_cannone().valido);
    v.prova_pannello("staz", 0);
    CHECK(v.designato().valido);
    CHECK(v.designato().genere == Genere::terra);
}

TEST_CASE("aria-aria nel volo: un volo del calendario colpito cade; rottami e missile fra le prove, il debriefing lo scrive, la negabilità se ne va") {
    VoloProva v(DATI);
    RegoleVolo r = v.regole();
    r.guasti_avionica = false;
    v.imposta_regole(r);
    v.imposta_carico(carico("r73"));
    v.imposta_sole(290, 11.0, 50.5, 10.0);
    v.imposta_partenza(50.18, 9.60, 5000.0, 90.0);
    v.prova_pannello("irst", 1);
    passi(v, 0.5);
    // un volo del calendario in aria, in crociera: ci si mette 2500 m dietro, alla sua quota e sulla sua rotta
    const auto cielo = v.sorgenti_ir();
    const SorgenteIR* scelto = nullptr;
    for (const SorgenteIR& q : cielo)
        if (q.id >= 1000 && q.z > 4000.0 && std::abs(q.vz) < 1.0 && std::hypot(q.vx, q.vy) > 150.0 && (!scelto || q.id < scelto->id)) scelto = &q;
    REQUIRE(scelto);
    const SorgenteIR bers = *scelto;
    const double vo = std::hypot(bers.vx, bers.vy), prua = std::atan2(bers.vx, bers.vy) / G;
    double lat = 0.0, lon = 0.0;
    v.terreno().gradi(bers.x - bers.vx / vo * 2500.0, bers.y - bers.vy / vo * 2500.0, lat, lon);
    v.imposta_partenza_quota(lat, lon, bers.z, prua < 0.0 ? prua + 360.0 : prua, vo * 3.6, 4000.0);
    v.prova_pannello("staz", 2);
    Missione mi(DatiMissione::carica(DATI + "/missioni/porta_aperta.toml", v.terreno()));
    const auto avanti = [&](double sec) {
        for (int i = 0; i < static_cast<int>(sec * 60.0); ++i) v.passo({}, DT), mi.passo(v, DT);
    };
    avanti(0.2);
    int abbattuti = 0;
    for (int tentativo = 0; tentativo < 2 && abbattuti == 0; ++tentativo) {
        v.prova_lancio_aria(bers.id);
        avanti(12.0);
        abbattuti = v.rapporto_aria().abbattuti;
    }
    const auto& ra = v.rapporto_aria();
    REQUIRE_FALSE(ra.lanci.empty());
    MESSAGE("volo ", ra.lanci[0].chi, ": lanci ", ra.lanci.size(), ", abbattuti ", ra.abbattuti, ", danneggiati ", ra.danneggiati, "; primo esito ", ra.lanci[0].esito, " a ", ra.lanci[0].scarto_m, " m");
    CHECK_FALSE(ra.lanci[0].chi.empty());
    REQUIRE(ra.abbattuti == 1);
    CHECK(nel_registro(v, "ABBATTUTO " + v.mostra(ra.lanci[0].chi)));   // 0.94: il registro mostra i nomi inventati (regola civili_094)
    // cade: il calendario lo dà per colpito, e da lì scende
    const CalendarioAereo* cal = v.calendario_aereo();
    REQUIRE(cal);
    bool colpito = false;
    for (const auto& vc : cal->voli())
        if (vc.nominativo == ra.lanci[0].chi && vc.colpito) colpito = true;
    CHECK(colpito);
    avanti(20.0);
    const auto dopo = v.sorgenti_ir();
    for (const SorgenteIR& q : dopo)
        if (q.id == bers.id) CHECK(q.z < bers.z - 300.0);
    // le prove: rottami (grado 8), i resti del missile (grado 7)
    const RegistroProve prove = v.prove();
    CHECK((prove.ha_chiave("rottami:missile:") || prove.ha_chiave("est_rottami:missile:")));
    CHECK((prove.ha_chiave("missile:resti:") || prove.ha_chiave("est_missile:resti:")));
    CHECK((prove.ha(8, ParteProva::nato) || prove.ha(8, ParteProva::patto)));
    const EsitoProve giudizio = prove.giudica({});
    MESSAGE("negabilità dopo l'abbattimento: ", std::string(nome_negabilita(giudizio.negabilita)), "; tensione +", giudizio.tensione);
    CHECK(giudizio.negabilita != Negabilita::piena);
    CHECK(giudizio.tensione > 0.0);
    // il debriefing: il lancio con la distanza, l'esito, la riga di riepilogo
    const auto ha = [&](const std::string& t) { return std::any_of(mi.eventi().begin(), mi.eventi().end(), [&t](const auto& e) { return e.testo.find(t) != std::string::npos; }); };
    CHECK(ha("Lancio R-73 n. 1 da L"));
    CHECK(ha("abbattuto " + ra.lanci[0].chi));
    CHECK(v.rottami_aerei().size() == 1);
}

TEST_CASE("aria-aria nel volo: l'HUD con la scala della distanza e le pagine ARMA stanno nelle zone, senza sovrapposizioni, in ogni stato e con un avviso lungo") {
    const std::string lungo = "LANCIO R-27R N. 12 · B2 · QUOTA 10000 M · D 38,4 KM · IL RADAR ILLUMINA";
    int hud = 0, pagine = 0;
    Tela t;
    const auto controlla = [&](VoloProva& v) {
        CHECK(difetti_hud(v, t) == 0);
        // la scala della distanza c'è, ed è una scala: le scritte la evitano
        const auto& sc = v.scale_hud();
        CHECK(std::any_of(sc.begin(), sc.end(), [](const auto& q) { return q.nome == "scala della ЗРП"; }));
        v.prova_avviso(lungo);
        CHECK(difetti_hud(v, t) == 0);
        hud += 2;
        v.azzera_righe_fuori_pagina();
        v.disegna_pagina_arma_prova();
        CHECK(v.righe_fuori_pagina() == 0);
        ++pagine;
    };
    for (const char* lat : {"r73", "r60m"}) {
        CAPTURE(lat);
        VoloProva v(DATI);
        in_volo(v, carico(lat), 2);
        v.aggiungi_aereo_prova(davanti(v, 2500.0, 0.0, 0.0, 7001), "F16", "", 5.0);
        controlla(v);                      // trapezio dentro, niente designato
        aggancia_irst(v);
        passi(v, 2.2);
        if (std::string(lat) == "r60m") foto(v, "hud_r60m_zona");
        controlla(v);                      // designato con la distanza: la zona
        premi(v, &ComandiBanco::sgancio);
        passi(v, 0.6);
        controlla(v);                      // il trapezio esce
        CHECK(scritta(v, "TRAP. ESCE"));
        passi(v, 1.2);
        controlla(v);                      // agganciato, ПР
        CHECK(scritta(v, "CERC AGG"));
        // ПР lampeggia: entro un terzo di secondo si vede, grande, in alto a sinistra
        bool pr_scritto = false;
        for (int i = 0; i < 20 && !pr_scritto; ++i) {
            v.passo({}, DT);
            v.disegna(t, 1.0, {});
            const auto& sh = v.scritte_hud();
            pr_scritto = std::any_of(sh.begin(), sh.end(), [](const auto& q) { return q.zona == 'm' && q.r.h >= 12; });
        }
        CHECK(pr_scritto);
        premi(v, &ComandiBanco::sgancio);
        passi(v, 1.0);
        controlla(v);                      // il missile in volo, il trapezio rientra
        v.prova_guasto_trapezio(1, Trapezio::Guasto::bloccato_dentro);
        premi(v, &ComandiBanco::sgancio);
        passi(v, 0.3);
        controlla(v);                      // l'altro trapezio bloccato
    }
    {
        VoloProva v(DATI);
        in_volo(v, carico("r73"), 1);
        v.aggiungi_aereo_prova(sulla_rotta(v, 44000.0, 7001, true), "F16", "", 5.0);
        controlla(v);                      // R-27R senza radar
        CHECK(scritta(v, "RADAR SPENTO"));
        v.prova_pannello("irst", 1);
        aggancia_radar(v);
        passi(v, 2.2);
        controlla(v);                      // РНП, zona, ПР, con l'IRST acceso accanto
        premi(v, &ComandiBanco::sgancio);
        passi(v, 4.0);
        controlla(v);                      // in volo, illuminato
        CHECK(scritta(v, "R-27R"));
        CHECK(scritta(v, "ИЛЛ"));
        v.prova_pannello("pul", 0);
        passi(v, 4.0);
        controlla(v);                      // perso
    }
    MESSAGE("HUD controllati: ", hud, "; pagine ARMA: ", pagine);
}

TEST_CASE("aria-aria nel volo: due corse uguali coi lanci sono uguali bit per bit; un nastro registrato con un lancio, rigiocato, è fedele") {
    // il volo coi comandi dal vivo (registrati) o da un nastro: IRST, aggancio, trapezio, lancio dell'R-73; poi l'R-27R col radar
    const auto vola = [](RegistroComandi* reg, const RegistroComandi* da, std::vector<std::uint64_t>* controlli = nullptr) {
        auto v = std::make_unique<VoloProva>(DATI);
        RegoleVolo r = v->regole();
        r.guasti_avionica = false;
        v->imposta_regole(r);
        v->imposta_carico(carico("r73"));
        v->imposta_partenza(50.18, 9.60, 5000.0, 90.0);
        v->prova_pannello("staz", 2);
        v->prova_pannello("irst", 1);
        v->prova_modo_vicino(ModoVicino::opt);
        v->prova_cursore(0.0, 0.0);
        v->aggiungi_aereo_prova(davanti(*v, 2600.0, 0.0, 0.0, 7001), "F16", "", 5.0);
        for (int i = 0; i < 60 * 16; ++i) {
            ComandiBanco k;
            if (da) {
                k = da->al_passo(i);
            } else {
                k.volo.quota = i == 0;
                k.aggancio = i == 30;
                k.sgancio = i == 150 || i == 280;
            }
            v->passo(k, DT);
            if (reg) {
                reg->aggiungi(k, v->ultimo_brandeggio());
                if (reg->passi() % RegistroComandi::PASSI_CONTROLLO == 0) reg->controllo(v->impronta());
            }
            if (controlli && (i + 1) % RegistroComandi::PASSI_CONTROLLO == 0) controlli->push_back(v->impronta());
        }
        return v;
    };
    RegistroComandi reg;
    reg.testa.versione = PRIZRAK_VERSIONE;
    reg.testa.missione = "porta_aperta";
    const auto a = vola(&reg, nullptr);
    REQUIRE(a->rapporto_aria().lanci.size() == 1);
    CHECK(a->rapporto_aria().lanci[0].esito != 'v');
    const auto b = vola(nullptr, nullptr);
    CHECK(a->impronta() == b->impronta());
    CHECK(a->impronta_aria() == b->impronta_aria());
    // il nastro: il pulsante di lancio è il bit che c'era, nessun bit nuovo. Passato per i byte del file e rigiocato dà lo stesso volo
    const RegistroComandi letto = RegistroComandi::da_byte(reg.in_byte());
    std::vector<std::uint64_t> rivisti;
    const auto c = vola(nullptr, &letto, &rivisti);
    // «fedele»: a ogni punto di controllo del nastro (ogni 600 passi) l'impronta della scena rigiocata è quella scritta
    REQUIRE(letto.controlli().size() == rivisti.size());
    CHECK(rivisti.size() >= 1);
    CHECK(letto.controlli() == rivisti);
    REQUIRE(c->rapporto_aria().lanci.size() == 1);
    CHECK(c->impronta() == a->impronta());
    CHECK(c->impronta_aria() == a->impronta_aria());
    CHECK(c->rapporto_aria().lanci[0].esito == a->rapporto_aria().lanci[0].esito);
    CHECK(c->rapporto_aria().lanci[0].scarto_m == a->rapporto_aria().lanci[0].scarto_m);
    MESSAGE("lancio rigiocato dal nastro: esito ", c->rapporto_aria().lanci[0].esito, " a ", c->rapporto_aria().lanci[0].scarto_m, " m; impronta ", c->impronta());
}

TEST_CASE("aria-aria nel volo: con la regola spenta i missili dicono «NON ANCORA COLLEGATA», come alla 0.80; niente trapezio, zona, designato unico o radar stabilizzato") {
    VoloProva v(DATI);
    in_volo(v, carico("r73"), 2, false);
    CHECK_FALSE(v.aria_aria_c_e());
    CHECK(v.famiglia_aa_scelta() == FamigliaAA::nessuna);
    v.aggiungi_aereo_prova(davanti(v, 2500.0, 0.0, 0.0, 7001), "F16", "", 5.0);
    aggancia_irst(v);
    REQUIRE(v.irst().agganciata());
    passi(v, 2.2);
    CHECK_FALSE(v.zona_lancio());
    premi(v, &ComandiBanco::sgancio);
    CHECK(nel_registro(v, "SGANCIO: R-73 NON ANCORA COLLEGATA"));
    passi(v, 2.0);
    CHECK_FALSE(v.trapezio_aperto());
    CHECK(v.bombe().empty());
    CHECK(v.cercatore_aa().stato == VoloProva::CercatoreAA::Stato::spento);
    CHECK(v.tono_cercatore() == 0);
    CHECK_FALSE(v.lancio_consentito());
    CHECK(v.rapporto_aria().lanci.empty());
    // il designato è quello di terra, come prima: con l'IRST agganciato e niente a terra non c'è
    CHECK_FALSE(v.designato().valido);
    CHECK(v.designato_aria().valido);
    // Фи0 dice quello che diceva
    v.prova_modo_vicino(ModoVicino::shlem);
    premi(v, &ComandiBanco::modo_vicino);
    CHECK(nel_registro(v, "ФИ0: NESSUN CERCATORE"));
    // il radar segue l'asse
    CHECK_FALSE(v.comando_radar().stabilizzato);
    // la pagina ARMA
    v.azzera_righe_fuori_pagina();
    v.disegna_pagina_arma_prova();
    CHECK(v.righe_fuori_pagina() == 0);
    // l'R-27R lo stesso
    v.prova_pannello("staz", 0);
    premi(v, &ComandiBanco::sgancio);
    CHECK(nel_registro(v, "SGANCIO: R-27R NON ANCORA COLLEGATA"));
    // con la regola accesa il radar è stabilizzato
    VoloProva w(DATI);
    in_volo(w, carico("r73"), 2);
    CHECK(w.comando_radar().stabilizzato);
}

TEST_CASE("aria-aria nel volo: la schermata del carico coi tre missili nelle loro baie, senza l'R-13M; le istantanee della consegna") {
    // la schermata del carico: nelle laterali il giro delle scelte passa da R-73 e R-60M e mai dall'R-13M; nelle principali c'è l'R-27R e non
    // i due infrarossi. Ognuno dice il suo lanciatore
    {
        ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
        ComandiBanco zero;
        zero.mfd_tasto = 9;
        m.passo(zero, DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::carico);
        bool r73 = false, r60 = false, r27 = false, lanciatore_trapezio = false, lanciatore_aku = false;
        for (int i = 0; i < 60; ++i) {
            m.cambia_riga_carico(6, 1);   // L1
            const std::string& a = m.carico().baie[2].arma;
            CHECK(a != "r13m");
            CHECK(a != "r27r");
            r73 = r73 || a == "r73", r60 = r60 || a == "r60m";
            if (a == "r73" || a == "r60m") {
                const auto righe = m.righe_carico();
                lanciatore_trapezio = righe[8].nome == "LANCIATORE" && righe[8].valore == "TRAPEZIO A ROTAIA" && !righe[8].attiva;
            }
        }
        for (int i = 0; i < 60; ++i) {
            m.cambia_riga_carico(0, 1);   // B1
            const std::string& a = m.carico().baie[0].arma;
            CHECK(a != "r73");
            CHECK(a != "r60m");
            CHECK(a != "r13m");
            if (a == "r27r") {
                r27 = true;
                const auto righe = m.righe_carico();
                lanciatore_aku = righe[2].nome == "LANCIATORE" && righe[2].valore == "EIETTORE AKU-470";
                break;
            }
        }
        CHECK(r73);
        CHECK(r60);
        CHECK(r27);
        CHECK(lanciatore_trapezio);
        CHECK(lanciatore_aku);
        if (const char* c = std::getenv("PRIZRAK_FOTO_081")) {
            m.carico_scelto().baie[2] = baia("r73", 1);
            m.carico_scelto().baie[3] = baia("r60m", 2);
            Tela t;
            m.disegna(t, 1.0, {});
            t.salva_bmp(std::string(c) + "/schermata_carico.bmp", m.palette());
        }
    }
    // la zona dell'R-73 e dell'R-27R sono nelle altre prove; qui le istantanee che mancano (PRIZRAK_FOTO_081=cartella)
    VoloProva v(DATI);
    in_volo(v, carico("r73"), 2);
    v.aggiungi_aereo_prova(davanti(v, 2500.0, 2.0, 1.0, 7001), "F16", "", 5.0);
    v.prova_pannello("irst", 1);
    v.prova_cursore(2.0, 1.0);
    v.prova_modo_vicino(ModoVicino::opt);
    passi(v, 0.2);
    premi(v, &ComandiBanco::aggancio);
    passi(v, 2.5);
    REQUIRE(v.zona_lancio());
    foto(v, "hud_r73_zona");
    Tela t;
    CHECK(difetti_hud(v, t) == 0);
}
