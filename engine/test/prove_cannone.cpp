#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <map>
#include <numbers>
#include <string>
#include <vector>

#include "cannone.hpp"
#include "carico.hpp"
#include "comandi_dati.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "replay.hpp"
#include "stato_teatro.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Il cannone GSh-301 (nodo 79, regola cannone_079): il modello dell'arma da solo (raffiche, calore, acqua, pausa, autoaccensione, usura, guasti,
// nastro colpo per colpo, a seme fisso) e nel volo (sportello, rinculo, massa e baricentro, proietti e urti, mira e sorgenti di distanza,
// ПР e ОТВ, vampata, rumore, prove, HUD e pagina ARMA, determinismo, regola spenta).
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;

DatiCannone dati_cannone() { return DatiCannone::carica(DATI + "/armi/gsh301.toml"); }

// senza guasti a caso: le prove delle raffiche contano i colpi
Cannone cannone_sano(int colpi = 150, const std::string& nastro = "misto", std::uint64_t seme = 7) {
    DatiCannone d = dati_cannone();
    d.p_mancata = d.p_inceppato = d.p_vibrazioni = 0.0;
    Cannone c;
    c.imposta(d, seme, colpi, nastro);
    return c;
}

// tiene il grilletto per tanti secondi; restituisce i colpi partiti
int tieni(Cannone& c, double secondi, ModoCannone modo, bool logica = true, std::vector<Cannone::Esito>* esiti = nullptr) {
    int n = 0;
    for (int i = 0; i < static_cast<int>(std::lround(secondi * 60.0)); ++i) {
        const Cannone::Esito e = c.passo(DT, true, true, modo, logica);
        if (e.sparato) ++n;
        if (esiti && (e.sparato || e.fine_raffica || e.pausa_iniziata || e.mancata || e.inceppato || e.autoaccensione)) esiti->push_back(e);
    }
    return n;
}
void lascia(Cannone& c, double secondi, bool logica = true) {
    for (int i = 0; i < static_cast<int>(std::lround(secondi * 60.0)); ++i) c.passo(DT, false, true, ModoCannone::otsechka, logica);
}

bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
// le baie vuote e il cannone coi suoi colpi
CaricoMissione carico(int colpi, const char* nastro = "misto") {
    CaricoMissione c;
    c.colpi = colpi;
    c.nastro = nastro;
    return c;
}
// in volo sopra il teatro, ВПУ inserito e pronto, lo sportello in quella posizione; senza guasti a caso
void in_volo(VoloProva& v, int colpi = 150, const char* nastro = "misto", int sportello = 2, double quota = 2000.0) {
    RegoleVolo r = v.regole();
    r.guasti_avionica = false;
    v.imposta_regole(r);
    v.imposta_carico(carico(colpi, nastro));
    v.imposta_partenza(50.52, 10.45, quota, 215.0);
    v.prova_vpu();
    v.prova_sportello(sportello);
}
// tiene il grilletto per tanti passi; restituisce quanti colpi sono partiti
int grilletto(VoloProva& v, int passi, ComandiBanco c = {}) {
    const int prima = v.cannone().colpi();
    c.grilletto = true;
    for (int i = 0; i < passi; ++i) v.passo(c, DT);
    return prima - v.cannone().colpi();
}
void avanti(VoloProva& v, int passi, ComandiBanco c = {}) {
    for (int i = 0; i < passi; ++i) v.passo(c, DT);
}
int elemento(const DifesaAerea& d, const std::string& nome) {
    for (std::size_t k = 0; k < d.elementi().size(); ++k)
        if (d.elementi()[k].nome == nome) return static_cast<int>(k);
    return -1;
}
const Istanza& hpi(const VoloProva& v) {
    return v.difesa()->istanze()[v.difesa()->elementi()[static_cast<std::size_t>(elemento(*v.difesa(), "HPI della sezione A"))].istanza];
}
// a ovest di quel punto, a quella distanza e quota sul terreno, prua est verso il punto; cannone pronto, stazione CAN, ЗЕМЛЯ
void davanti_a(VoloProva& v, double x, double y, double a_ovest_m, double quota_m, int colpi = 150, const char* nastro = "misto") {
    RegoleVolo r = v.regole();
    r.guasti_avionica = false;
    v.imposta_regole(r);
    v.imposta_carico(carico(colpi, nastro));
    // l'HPI della sezione A sta 56,6 m a nord e 28,3 m a ovest di 50,18 N 10,10 E (come nelle prove dell'aggancio): da lì il resto
    const Istanza h = hpi(v);
    const double lat = 50.18 + (56.6 + y - h.y) / 111320.0, lon = 10.10 + (-28.3 + x - h.x - a_ovest_m) / (111320.0 * std::cos(50.18 * G));
    v.imposta_partenza(lat, lon, quota_m, 90.0);
    v.prova_vpu();
    v.prova_sportello(2);
    v.prova_pannello("staz", 3);
}
// Come un pilota: porta la marca di mira sul punto con la cloche e la pedaliera, e quando la marca c'è sopra e l'HUD dà ПР tiene il grilletto
// finché la raffica finisce. Restituisce la distanza di tiro (0 se non ha sparato). `marche`: la marca al momento di ogni colpo, per numero
double tira_a_terra(VoloProva& v, const std::function<std::array<double, 3>()>& dove, std::vector<std::array<double, 4>>* marche = nullptr, double entro_m = 3.0, bool senza_pr = false, double da_m = 1800.0) {
    double distanza = 0.0;
    double tz = dove()[2];
    double somma_el = 0.0, somma_az = 0.0;   // un bersaglio che si muove vuole anche l'integrale
    bool spara = false;
    int prima = v.cannone().colpi();
    for (int i = 0; i < 60 * 40; ++i) {
        ComandiBanco c;
        const auto& s = v.aereo().stato();
        const auto& m = v.mira_cannone();
        const auto bers = dove();
        const double tx = bers[0], ty = bers[1];
        tz = bers[2];
        if (m.attiva && m.marca) {
            const double dm = std::hypot(m.punto[0] - s.x, m.punto[1] - s.y), dt = std::hypot(tx - s.x, ty - s.y);
            const double el_m = std::atan2(m.punto[2] - s.z, dm), el_t = std::atan2(tz - s.z, dt);
            const double az_m = std::atan2(m.punto[1] - s.y, m.punto[0] - s.x), az_t = std::atan2(ty - s.y, tx - s.x);
            c.volo.cloche_analogica = true;
            if (dt < 2500.0) somma_el = std::clamp(somma_el + (el_t - el_m) * DT, -0.004, 0.004), somma_az = std::clamp(somma_az + (az_t - az_m) * DT, -0.01, 0.01);
            c.volo.cloche_y = std::clamp(60.0 * (el_t - el_m) + 100.0 * somma_el, -0.5, 0.5);
            c.volo.pedaliera_analogica = true;
            c.volo.pedaliera = std::clamp(-8.0 * (az_t - az_m) - 30.0 * somma_az, -0.3, 0.3);   // prua est: il bersaglio a nord è a sinistra
            const double scarto = std::sqrt((m.punto[0] - tx) * (m.punto[0] - tx) + (m.punto[1] - ty) * (m.punto[1] - ty) + (m.punto[2] - tz) * (m.punto[2] - tz));
            if (!spara && scarto < entro_m && (m.pr || senza_pr) && m.distanza_m <= da_m) spara = true, distanza = m.distanza_m;
        } else {
            c.volo.cloche_analogica = true;
            c.volo.cloche_y = -0.25;   // giù il muso finché la marca non tocca terra
        }
        c.grilletto = spara;
        v.passo(c, DT);
        if (marche && v.cannone().colpi() < prima) {
            const auto& q = v.mira_cannone();
            marche->push_back({q.punto[0], q.punto[1], q.punto[2], q.distanza_m});
            prima = v.cannone().colpi();
        }
        if (spara && !v.cannone().in_raffica() && v.rapporto_cannone().raffiche > 0) break;
        if (v.aereo().stato().z - tz < 60.0) break;   // troppo basso: via
    }
    // la richiamata, e i proietti arrivano
    ComandiBanco su;
    su.volo.cloche_analogica = true;
    su.volo.cloche_y = 0.6;
    for (int i = 0; i < 60 * 6; ++i) v.passo(su, DT);
    return distanza;
}
// PRIZRAK_FOTO_079=cartella: le istantanee della consegna
void foto(VoloProva& v, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_079");
    if (!c) return;
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
}
bool urta(const Rettangolo& a, const Rettangolo& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }
bool dentro(const Rettangolo& a, const Rettangolo& b) { return a.x >= b.x && a.y >= b.y && a.x + a.w <= b.x + b.w && a.y + a.h <= b.y + b.h; }
bool scritta_con(const VoloProva& v, const std::string& s) {
    return std::any_of(v.scritte_hud().begin(), v.scritte_hud().end(), [&s](const auto& q) { return q.testo.find(s) != std::string::npos; });
}
// disegna e conta: scritte fuori dal vetro, scritta su scritta, scritta su scala (nastri, scala di beccheggio)
int difetti_hud(VoloProva& v, Tela& t) {
    v.disegna(t, 1.0, {});
    const auto& s = v.scritte_hud();
    const Rettangolo vetro = v.vetro_hud();
    int n = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i].f && !dentro(s[i].r, vetro)) {
            ++n;
            MESSAGE("fuori dal vetro: «", s[i].testo, "»");
        }
        for (std::size_t j = i + 1; j < s.size(); ++j)
            if (urta(s[i].r, s[j].r)) {
                ++n;
                MESSAGE("si sovrappongono: «", s[i].testo, "» e «", s[j].testo, "»");
            }
        if (!s[i].f) continue;
        for (const auto& sc : v.scale_hud())
            if (urta(s[i].r, sc.r)) {
                ++n;
                MESSAGE("sopra una scala: «", s[i].testo, "» su ", sc.nome);
            }
        for (const auto& q : v.numeri_beccheggio_hud())
            if (urta(s[i].r, q.r)) {
                ++n;
                MESSAGE("sopra la scala di beccheggio: «", s[i].testo, "» su ", q.testo);
            }
    }
    return n;
}
// un aereo davanti, a quella distanza e a quegli angoli dall'asse, con la velocità del Prizrak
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
// Come un pilota che tiene la croce sul bersaglio: a ogni passo il bersaglio sta dove la croce è adesso (con o senza il moto dell'aereo nel conto),
// a quella distanza, e si muove col Prizrak; intanto il grilletto è tenuto
int raffica_sul_bersaglio(VoloProva& v, double dist_m, bool moto_proprio, int id, ComandiBanco c, int passi = 150) {
    for (int i = 0; i < passi; ++i) {
        v.togli_aerei_prova();
        const auto croce = v.previsione_cannone(dist_m, moto_proprio);
        const double az = croce.az, el = croce.el;
        // dove sarà alla fine del passo: l'urto dei proietti si conta lì. L'aereo intanto avanza e gira
        SorgenteIR q = davanti(v, dist_m, az, el, id);
        const auto& s = v.aereo().stato();
        const auto om = v.aereo().verso_mondo({s.p, s.qr, s.r});
        const std::array<double, 3> rel{q.x - s.x, q.y - s.y, q.z - s.z};
        const std::array<double, 3> gira{om[1] * rel[2] - om[2] * rel[1], om[2] * rel[0] - om[0] * rel[2], om[0] * rel[1] - om[1] * rel[0]};
        q.vx += gira[0], q.vy += gira[1], q.vz += gira[2];
        q.x += q.vx * DT, q.y += q.vy * DT, q.z += q.vz * DT;
        v.aggiungi_aereo_prova(q);
        ComandiBanco k = c;
        k.grilletto = i < 60;
        v.passo(k, DT);
    }
    return v.colpi_su_aereo(id);
}
double tira_a_terra(VoloProva& v, double tx, double ty, double tz, std::vector<std::array<double, 4>>* marche = nullptr, double entro_m = 3.0, bool senza_pr = false, double da_m = 1800.0) {
    return tira_a_terra(v, [=] { return std::array<double, 3>{tx, ty, tz}; }, marche, entro_m, senza_pr, da_m);
}
}  // namespace

TEST_CASE("cannone: i dati del GSh-301 si leggono, e Armeria non li prende per un'arma delle baie") {
    const DatiCannone d = dati_cannone();
    CHECK(d.cadenza_colpi_min == doctest::Approx(1500.0));
    CHECK(d.intervallo_s() == doctest::Approx(0.04));
    CHECK(d.raffica_otsechka == 15);
    CHECK(d.raffica_ucheb == 7);
    CHECK(d.frazione_avt == doctest::Approx(0.75));
    CHECK(d.acqua_l == doctest::Approx(0.7));
    CHECK(file_di_cannone(DATI + "/armi/gsh301.toml"));
    CHECK_FALSE(file_di_cannone(DATI + "/armi/ofz30gsh.toml"));
    const Armeria a = Armeria::carica(DATI + "/armi");
    CHECK(a.trova("gsh301") == nullptr);
    // l'80% dei colpi dentro il cerchio dichiarato: σ per asse = raggio / 1,794
    CHECK(d.sigma_rad(1.0) * 1.794 * 2.0 * 1000.0 == doctest::Approx(d.dispersione_80_mrad));
}

TEST_CASE("cannone: ОТСЕЧКА taglia a 15 colpi in circa 0,6 s, e la raffica dopo aspetta 3 s e un grilletto nuovo") {
    Cannone c = cannone_sano();
    std::vector<Cannone::Esito> es;
    // il primo colpo dopo 0,05 s, poi uno ogni 0,04 s: 15 colpi in 0,61 s
    CHECK(tieni(c, 0.5, ModoCannone::otsechka, true, &es) == 12);
    CHECK(tieni(c, 2.0, ModoCannone::otsechka, true, &es) == 3);   // tenuto: si ferma a 15
    CHECK(c.colpi() == 135);
    CHECK_FALSE(c.in_raffica());
    lascia(c, 0.5);
    CHECK(tieni(c, 0.3, ModoCannone::otsechka) == 0);   // non sono passati 3 s dall'ultima
    lascia(c, 0.1);
    CHECK(c.blocco_s() > 0.0);
    lascia(c, 1.0);
    CHECK(tieni(c, 1.0, ModoCannone::otsechka) == 15);
    // dieci raffiche con la dotazione intera
    int raffiche = 2;
    while (c.colpi() > 0 && raffiche < 20) {
        lascia(c, 3.1);
        if (tieni(c, 1.0, ModoCannone::otsechka) > 0) ++raffiche;
    }
    CHECK(raffiche == 10);
    CHECK(c.colpi() == 0);
    CHECK(c.acqua_l() == doctest::Approx(0.7));   // col tiro normale l'acqua non si tocca
    CHECK(c.usura() == 0);
}

TEST_CASE("cannone: УЧЕБ. spara 7 colpi; il primo colpo parte 0,05 s dopo il grilletto e la cadenza è piena dal secondo") {
    Cannone c = cannone_sano();
    CHECK(tieni(c, 1.0, ModoCannone::ucheb) == 7);
    Cannone k = cannone_sano();
    std::vector<int> passi;
    for (int i = 0; i < 30; ++i)
        if (k.passo(DT, true, true, ModoCannone::avt, true).sparato) passi.push_back(i);
    REQUIRE(passi.size() >= 5);
    CHECK(passi[0] == 2);   // 0,05 s: il terzo passo
    // 0,04 s fra un colpo e l'altro: 2,4 passi
    CHECK((passi[4] - passi[0]) == doctest::Approx(4 * 2.4).epsilon(0.11));
}

TEST_CASE("cannone: АВТ si ferma ai 3/4 della dotazione e mette le pause da sé quando la canna è calda") {
    Cannone c = cannone_sano();
    std::vector<Cannone::Esito> es;
    const int n = tieni(c, 60.0, ModoCannone::avt, true, &es);
    CHECK(n == 112);   // 3/4 di 150
    CHECK(c.colpi() == 38);
    int pause = 0;
    for (const auto& e : es) pause += e.pausa_iniziata;
    CHECK(pause >= 3);
    CHECK(c.indice_massimo() <= c.dati().soglia_pausa + 1.5);   // con la pausa la canna non va oltre
    // tenendo ancora non spara: per il resto si ripreme
    CHECK(tieni(c, 5.0, ModoCannone::avt) == 0);
    lascia(c, 3.1);
    CHECK(tieni(c, 30.0, ModoCannone::avt) == 38);
    CHECK(c.colpi() == 0);
}

TEST_CASE("cannone: la pausa dura da 2 a 4 s, dal seme; durante la pausa non parte niente") {
    Cannone c = cannone_sano(150, "misto", 11);
    Cannone::Esito e;
    int passi = 0;
    while (!e.pausa_iniziata && passi++ < 600) e = c.passo(DT, true, true, ModoCannone::avt, true);
    REQUIRE(e.pausa_iniziata);
    CHECK(c.in_pausa());
    const double p = c.pausa_s();
    CHECK(p >= 2.0);
    CHECK(p <= 4.0);
    int durante = 0;
    while (c.in_pausa()) durante += c.passo(DT, true, true, ModoCannone::avt, true).sparato;
    CHECK(durante == 0);
    // un altro seme, un'altra durata; lo stesso seme, la stessa
    Cannone k = cannone_sano(150, "misto", 12), u = cannone_sano(150, "misto", 11);
    Cannone::Esito f, g;
    for (int i = 0; i < 600 && !f.pausa_iniziata; ++i) f = k.passo(DT, true, true, ModoCannone::avt, true);
    for (int i = 0; i < 600 && !g.pausa_iniziata; ++i) g = u.passo(DT, true, true, ModoCannone::avt, true);
    CHECK(k.pausa_s() != doctest::Approx(p));
    CHECK(u.pausa_s() == p);
}

TEST_CASE("cannone: il calore sale di uno a colpo e scende di 4 al secondo con l'acqua, di 1 senza; finita l'acqua lo dice una volta") {
    Cannone c = cannone_sano();
    tieni(c, 0.7, ModoCannone::otsechka);
    const double caldo = c.indice();
    CHECK(caldo > 11.0);
    CHECK(caldo < 15.0);
    lascia(c, 1.0);
    CHECK(c.indice() == doctest::Approx(caldo - 4.0).epsilon(0.02));
    // senz'acqua
    Cannone s = cannone_sano();
    s.prova_acqua(0.0);
    s.prova_indice(20.0);
    lascia(s, 2.0);
    CHECK(s.indice() == doctest::Approx(18.0).epsilon(0.01));
    // l'acqua evapora solo sopra la soglia, e finisce: 0,006 l per punto
    Cannone a = cannone_sano();
    a.prova_indice(35.0);
    lascia(a, 1.0);
    CHECK(a.acqua_l() == doctest::Approx(0.7 - 4.0 * 0.006).epsilon(0.01));
    a.prova_acqua(0.01);
    a.prova_indice(39.0);
    int dette = 0;
    for (int i = 0; i < 300; ++i) dette += a.passo(DT, false, true, ModoCannone::avt, true).acqua_finita;
    CHECK(dette == 1);
    CHECK(a.acqua_l() == 0.0);
}

TEST_CASE("cannone: senza la logica del sistema di tiro niente pause; la canna passa i 60, si consuma e il colpo in camera può esplodere") {
    // il calcolatore spento o guasto: АВТ spara finché si tiene, e non ci sono i 3 s
    int esplosi = 0;
    double primo_tempo = -1.0;
    for (std::uint64_t seme = 1; seme <= 40; ++seme) {
        Cannone c = cannone_sano(150, "misto", seme);
        CHECK(tieni(c, 4.6, ModoCannone::avt, false) >= 112);
        CHECK(c.indice_massimo() > c.dati().soglia_autoaccensione);
        CHECK(c.fattore_dispersione() > 1.5);
        bool esploso = false;
        for (int i = 0; i < 45 * 60 && !esploso; ++i) {
            esploso = c.passo(DT, false, true, ModoCannone::avt, false).autoaccensione;
            if (esploso && primo_tempo < 0.0) primo_tempo = i / 60.0;
        }
        if (esploso) {
            ++esplosi;
            CHECK(c.esploso());
            CHECK(c.fermo());
        }
    }
    // una dotazione intera d'un fiato deforma la canna: dispersione doppia
    Cannone tutto = cannone_sano();
    CHECK(tieni(tutto, 6.2, ModoCannone::avt, false) == 150);
    CHECK(tutto.canna_deformata());
    CHECK(tutto.fattore_dispersione() == doctest::Approx(2.0));
    // la probabilità cresce con l'indice oltre 60: qui la canna arriva oltre 90, fra un terzo e metà dei casi
    CHECK(esplosi >= 6);
    CHECK(esplosi <= 28);
    CHECK(primo_tempo >= 5.0 - 4.7);   // non prima di 5 s dalla fine della raffica (la raffica finisce a mano dopo 4,6 s: qui il conto parte dopo)
    CHECK(primo_tempo <= 40.0);
    // col tiro normale mai
    Cannone n = cannone_sano();
    for (int k = 0; k < 10; ++k) {
        tieni(n, 1.0, ModoCannone::otsechka);
        lascia(n, 3.1);
    }
    CHECK_FALSE(n.autoaccensione_in_arrivo());
    CHECK_FALSE(n.esploso());
}

TEST_CASE("cannone: il nastro colpo per colpo, nei quattro nastri") {
    const auto conta = [](const std::string& nastro) {
        Cannone c = cannone_sano(150, nastro);
        std::array<int, 4> n{};
        std::vector<TipoColpo> primi;
        for (int i = 0; i < 400 * 60 && c.colpi() > 0; ++i) {
            const bool tiene = (i / 60) % 4 == 0;   // un secondo sì e tre no
            const Cannone::Esito e = c.passo(DT, tiene, true, ModoCannone::otsechka, true);
            if (!e.sparato) continue;
            ++n[static_cast<std::size_t>(e.tipo)];
            if (primi.size() < 6) primi.push_back(e.tipo);
            CHECK(e.numero == n[0] + n[1] + n[2] + n[3]);
        }
        return std::make_pair(n, primi);
    };
    const auto misto = conta("misto");
    CHECK(misto.first == std::array<int, 4>{100, 0, 50, 0});
    CHECK(misto.second == std::vector<TipoColpo>{TipoColpo::ofz, TipoColpo::ofz, TipoColpo::br, TipoColpo::ofz, TipoColpo::ofz, TipoColpo::br});
    CHECK(conta("alto_esplosivo").first == std::array<int, 4>{150, 0, 0, 0});
    CHECK(conta("perforante").first == std::array<int, 4>{0, 0, 75, 75});
    const auto tr = conta("traccianti");
    CHECK(tr.first == std::array<int, 4>{50, 50, 50, 0});
    CHECK(tr.second[1] == TipoColpo::ofzt);
    CHECK(sequenza_nastro("non c'è") == sequenza_nastro("misto"));
}

TEST_CASE("cannone: mancata accensione e nastro inceppato, a seme fisso; alla terza mancata il cannone si ferma") {
    DatiCannone d = dati_cannone();
    d.p_inceppato = 0.0;
    d.p_mancata = 0.2;
    Cannone c;
    c.imposta(d, 5, 150, "misto");
    int mancate = 0, sparati = 0;
    bool fermo = false;
    for (int i = 0; i < 60 * 60 && !fermo; ++i) {
        const Cannone::Esito e = c.passo(DT, (i / 90) % 3 == 0, true, ModoCannone::avt, true);
        mancate += e.mancata, sparati += e.sparato;
        fermo = e.fermo_per_mancate;
    }
    CHECK(fermo);
    CHECK(mancate == 3);
    CHECK(c.fermo());
    CHECK(c.colpi() == 150 - sparati - 3);   // la cartuccia mancata è persa
    CHECK(tieni(c, 5.0, ModoCannone::avt) == 0);
    // il nastro
    d.p_mancata = 0.0, d.p_inceppato = 1.0;
    Cannone k;
    k.imposta(d, 5, 150, "misto");
    const Cannone::Esito e = k.passo(DT, true, true, ModoCannone::avt, true);
    CHECK(e.inceppato);
    CHECK(k.inceppato());
    CHECK(tieni(k, 5.0, ModoCannone::avt) == 0);
    CHECK(k.colpi() == 150);
    // di serie i guasti sono rari: su 150 colpi di dieci sortite, pochi
    int guasti = 0;
    for (std::uint64_t seme = 100; seme < 110; ++seme) {
        Cannone s;
        s.imposta(dati_cannone(), seme, 150, "misto");
        for (int i = 0; i < 60 * 60 && s.colpi() > 0 && !s.fermo(); ++i) {
            const Cannone::Esito q = s.passo(DT, (i / 60) % 4 == 0, true, ModoCannone::otsechka, true);
            guasti += q.mancata + q.inceppato;
        }
    }
    CHECK(guasti <= 12);
}

TEST_CASE("cannone: la dispersione dal seme sta nel cerchio dichiarato, e la canna deformata la raddoppia") {
    Cannone c = cannone_sano(150, "misto", 3);
    std::vector<double> r;
    for (int i = 0; i < 400 * 60 && c.colpi() > 0; ++i) {
        const Cannone::Esito e = c.passo(DT, (i / 60) % 4 == 0, true, ModoCannone::otsechka, true);
        if (e.sparato) r.push_back(std::hypot(e.dev_a, e.dev_b) * 1000.0);
    }
    REQUIRE(r.size() == 150);
    const double raggio = 0.5 * c.dati().dispersione_80_mrad;
    const auto dentro = std::count_if(r.begin(), r.end(), [raggio](double x) { return x <= raggio; });
    CHECK(dentro >= 105);   // l'80% di 150 è 120: fra il 70 e il 90%
    CHECK(dentro <= 135);
    CHECK(*std::max_element(r.begin(), r.end()) < 6.0 * raggio);
    // due cannoni con lo stesso seme: gli stessi scarti, bit per bit; con un altro seme, altri
    Cannone a = cannone_sano(150, "misto", 3), b = cannone_sano(150, "misto", 4), u = cannone_sano(150, "misto", 3);
    Cannone::Esito ea, eb, eu;
    for (int i = 0; i < 10; ++i) {
        const Cannone::Esito qa = a.passo(DT, true, true, ModoCannone::avt, true), qb = b.passo(DT, true, true, ModoCannone::avt, true), qu = u.passo(DT, true, true, ModoCannone::avt, true);
        if (qa.sparato) ea = qa, eb = qb, eu = qu;
    }
    REQUIRE(ea.sparato);
    CHECK(ea.dev_a == eu.dev_a);
    CHECK(ea.dev_b == eu.dev_b);
    CHECK(ea.dev_a != eb.dev_a);
    CHECK(a.impronta() == u.impronta());
    CHECK(a.impronta() != b.impronta());
}

TEST_CASE("cannone nel volo: una raffica di 15 parte, i proietti volano, la massa scende e il baricentro si sposta; il registro lo scrive") {
    VoloProva v(DATI);
    in_volo(v);
    REQUIRE(v.cannone_attivo());
    REQUIRE(v.cannone().colpi() == 150);
    const double massa0 = v.aereo().carico_missione().massa;
    avanti(v, 30);                           // lo sportello APERTO ci mette 0,4 s
    CHECK(grilletto(v, 12) == 4);            // 0,2 s: quattro colpi
    CHECK(v.proietti().in_volo() == 4);
    CHECK(grilletto(v, 60) == 11);
    CHECK(v.cannone().colpi() == 135);
    CHECK(v.colpi_cannone() == 135);
    CHECK(nel_registro(v, "CANNONE: RAFFICA DI 15 · RESTANO 135"));
    CHECK(v.rapporto_cannone().colpi == 15);
    CHECK(v.rapporto_cannone().raffiche == 1);
    // misto: dieci OFZ e cinque BR hanno lasciato l'aereo con la loro carica; bossoli e maglie restano
    CHECK(massa0 - v.aereo().carico_missione().massa == doctest::Approx(15 * (0.39 + 0.117)).epsilon(0.001));
    // i proietti vanno avanti a oltre 1000 m/s (870 più l'aereo) e dopo 12 s non ce n'è più nessuno in aria
    avanti(v, 12 * 60 + 30);
    CHECK(v.proietti().in_volo() == 0);
    CHECK(v.colpi_arrivati().size() == 15);
    for (const auto& c : v.colpi_arrivati()) CHECK(std::hypot(c.x - v.aereo().stato().x, c.y - v.aereo().stato().y) > 500.0);
    // senza colpi niente cannone: il carico a zero
    VoloProva w(DATI);
    in_volo(w, 0);
    CHECK(grilletto(w, 60) == 0);
    CHECK(nel_registro(w, "CANNONE: NESSUN COLPO"));
}

TEST_CASE("cannone nel volo: con la regola spenta il grilletto apre lo sportello e dice NON COLLEGATO, come alla 0.78") {
    VoloProva v(DATI);
    RegoleVolo r;
    r.cannone_079 = false;
    v.imposta_regole(r);
    v.imposta_carico(carico(150));
    v.imposta_partenza(50.52, 10.45, 2000.0, 215.0);
    v.prova_vpu();
    v.prova_sportello(1);
    CHECK_FALSE(v.cannone_attivo());
    ComandiBanco g;
    g.grilletto = true;
    for (int i = 0; i < 90; ++i) v.passo(g, DT);
    CHECK(v.sportello_aperto() == doctest::Approx(1.0));
    CHECK(nel_registro(v, "NON COLLEGATO"));
    CHECK(v.proietti().in_volo() == 0);
    CHECK(v.colpi_cannone() == 150);
    CHECK(v.rapporto_cannone().colpi == 0);
    CHECK(v.aereo().resistenza_extra() == 0.0);
}

TEST_CASE("cannone nel volo: sportello CHIUSO non spara; in AUTO si apre al grilletto, il fuoco parte a sportello aperto e si richiude 2 s dopo; APERTO subito") {
    {
        VoloProva v(DATI);
        in_volo(v, 150, "misto", 0);
        CHECK(grilletto(v, 60) == 0);
        CHECK(v.sportello_aperto() == 0.0);
        CHECK(nel_registro(v, "CANNONE: SPORTELLO CHIUSO"));
    }
    {
        VoloProva v(DATI);
        in_volo(v, 150, "misto", 1);
        // 0,4 s per aprirsi: nei primi 24 passi niente, poi il primo colpo 0,05 s dopo
        CHECK(grilletto(v, 24) == 0);
        CHECK(v.sportello_aperto() == doctest::Approx(1.0));
        CHECK(grilletto(v, 4) == 1);
        CHECK(grilletto(v, 60) == 14);
        const double cd = v.aereo().resistenza_extra();
        CHECK(cd == doctest::Approx(0.03 / v.aereo().dati().superficie));   // ΔCdA 0,03 m² sulla superficie alare
        avanti(v, 100);
        CHECK(v.sportello_aperto() == doctest::Approx(1.0));   // 1,7 s dopo il rilascio è ancora aperto
        avanti(v, 50);
        CHECK(v.sportello_aperto() == doctest::Approx(0.0));
        CHECK(std::abs(v.aereo().resistenza_extra()) < 1e-12);
        CHECK(v.rapporto_cannone().sportello_aperto_s == doctest::Approx(88.0 / 60.0 + 2.0 + 0.4).epsilon(0.03));
        // il primo scatto da solo lo apre prima: poi il fuoco è immediato
        avanti(v, 60);
        ComandiBanco p;
        p.primo_scatto = true;
        avanti(v, 40, p);
        CHECK(v.sportello_aperto() == doctest::Approx(1.0));
        CHECK(grilletto(v, 4, p) == 1);
    }
    {
        VoloProva v(DATI);
        in_volo(v, 150, "misto", 2);
        avanti(v, 30);
        CHECK(v.sportello_aperto() == doctest::Approx(1.0));
        CHECK(grilletto(v, 4) == 1);
        // la firma: la configurazione «sportello_cannone» è accesa finché è aperto
        CHECK(v.sportello_aperto() > 0.0);
    }
}

TEST_CASE("cannone nel volo: lo sportello bloccato chiuso non fa sparare, bloccato aperto resta aperto, lento ci mette 1,5 s; il ghiaccio lo ferma alla prima") {
    {
        VoloProva v(DATI);
        in_volo(v, 150, "misto", 1);
        v.prova_guasto_sportello(VoloProva::GuastoSportello::bloccato_chiuso);
        CHECK(grilletto(v, 90) == 0);
        CHECK(v.sportello_aperto() == 0.0);
        CHECK(nel_registro(v, "SPORTELLO BLOCCATO CHIUSO"));
        CHECK(v.voce_bordo().detta() + static_cast<std::uint64_t>(v.voce_bordo().in_coda()) >= 1);
    }
    {
        VoloProva v(DATI);
        in_volo(v, 150, "misto", 1);
        v.prova_guasto_sportello(VoloProva::GuastoSportello::bloccato_aperto);
        CHECK(grilletto(v, 90) == 15);
        avanti(v, 600);
        CHECK(v.sportello_aperto() == doctest::Approx(1.0));   // dieci secondi dopo è ancora aperto
        CHECK(v.aereo().resistenza_extra() > 0.0);
        CHECK(nel_registro(v, "SPORTELLO BLOCCATO APERTO"));
    }
    {
        VoloProva v(DATI);
        in_volo(v, 150, "misto", 1);
        v.prova_guasto_sportello(VoloProva::GuastoSportello::lento);
        CHECK(grilletto(v, 85) == 0);    // 1,42 s: ancora non è aperto
        CHECK(grilletto(v, 12) >= 1);    // a 1,5 s si apre e parte
    }
    {
        // col ghiaccio: a ogni tentativo una volta su due non si apre, e riprova un secondo dopo. Su venti sortite succede in parecchie
        int fermati = 0;
        for (int k = 0; k < 20; ++k) {
            VoloProva v(DATI);
            RegoleVolo r;
            r.guasti_avionica = false;
            v.imposta_regole(r);
            v.imposta_carico(carico(150));
            v.imposta_partenza(50.52 + 0.01 * k, 10.45, 2000.0, 215.0);   // un altro posto, un altro seme della sortita
            v.prova_vpu();
            v.prova_sportello(1);
            v.prova_ghiaccio(3.0);
            const int subito = grilletto(v, 30);
            if (subito == 0) {
                ++fermati;
                CHECK(nel_registro(v, "SPORTELLO: GHIACCIO"));
                int poi = 0;
                for (int i = 0; i < 20 && poi == 0; ++i) {
                    v.prova_ghiaccio(3.0);
                    poi = grilletto(v, 60);
                }
                CHECK(poi > 0);   // prima o poi si apre
            }
        }
        CHECK(fermati >= 4);
        CHECK(fermati <= 16);
    }
}

TEST_CASE("cannone nel volo: il rinculo frena di circa 0,35 m/s per raffica e dà un'imbardata a sinistra che il fly-by-wire riprende") {
    // due voli uguali, uno spara e l'altro no: la differenza è il rinculo (33 §5.4: −0,06 g finché spara, 0,35 m/s per 15 colpi a 21,7 t)
    VoloProva a(DATI), b(DATI);
    in_volo(a);
    in_volo(b);
    ComandiBanco q;
    q.volo.quota = true;
    a.passo(q, DT), b.passo(q, DT);
    avanti(a, 120), avanti(b, 120);
    const auto vel = [](const VoloProva& v) { const auto& s = v.aereo().stato(); return std::sqrt(s.u * s.u + s.v * s.v + s.w * s.w); };
    REQUIRE(vel(a) == vel(b));
    double r_min = 0.0, beta_max = 0.0;
    ComandiBanco g;
    g.grilletto = true;
    for (int i = 0; i < 45; ++i) {
        a.passo(g, DT), b.passo({}, DT);
        r_min = std::min(r_min, a.aereo().stato().r - b.aereo().stato().r);
        beta_max = std::max(beta_max, std::abs(a.aereo().beta() - b.aereo().beta()));
    }
    REQUIRE(a.cannone().colpi() == 135);
    const double impulso = 10 * (0.39 * 870.0 + 1.5 * 0.117 * 870.0) + 5 * (0.39 * 870.0 + 1.5 * 0.117 * 870.0);
    CHECK(a.rapporto_cannone().rinculo_n_s == doctest::Approx(impulso));
    const double persi = vel(b) - vel(a);
    CHECK(persi == doctest::Approx(impulso / a.aereo().massa()).epsilon(0.25));
    CHECK(persi > 0.25);
    CHECK(persi < 0.50);
    CHECK(r_min < -0.002);      // il muso va a sinistra (r negativo), di qualche decimo di grado al secondo
    CHECK(r_min > -0.10);
    CHECK(beta_max < 1.5);      // gradi: un'imbardata leggera
    // tre secondi dopo il fly-by-wire l'ha ripresa
    for (int i = 0; i < 180; ++i) a.passo({}, DT), b.passo({}, DT);
    CHECK(std::abs(a.aereo().stato().r - b.aereo().stato().r) < 0.003);
    CHECK(std::abs(a.aereo().beta() - b.aereo().beta()) < 0.15);
    CHECK_FALSE(a.aereo().forza_esterna().attiva);
}

TEST_CASE("cannone nel volo: due corse con le stesse raffiche sono uguali bit per bit") {
    const auto corsa = [] {
        VoloProva v(DATI);
        v.imposta_carico(carico(150, "traccianti"));   // coi guasti a caso di serie: vengono dal seme
        v.imposta_partenza(50.52, 10.45, 800.0, 215.0);
        v.prova_vpu();
        v.prova_sportello(1);
        v.prova_modo_cannone(1);
        ComandiBanco g;
        g.grilletto = true;
        g.volo.cloche_analogica = true;
        g.volo.cloche_y = -0.2;
        for (int i = 0; i < 300; ++i) v.passo(i % 200 < 150 ? g : ComandiBanco{}, DT);
        for (int i = 0; i < 800; ++i) v.passo({}, DT);
        return std::make_tuple(v.impronta_cannone(), v.impronta(), v.cannone().colpi(), v.colpi_arrivati().size());
    };
    const auto a = corsa(), b = corsa();
    CHECK(a == b);
    CHECK(std::get<2>(a) < 150);
    CHECK(std::get<3>(a) > 0);
}

TEST_CASE("cannone nel volo: la marca contro terra su un bersaglio fermo; i colpi cadono attorno alla marca, dentro la dispersione") {
    VoloProva v(DATI);
    REQUIRE(v.difesa());
    const Istanza h = hpi(v);
    davanti_a(v, h.x, h.y, 5000.0, 900.0, 150, "alto_esplosivo");
    v.prova_pannello("irst", 1);   // il telemetro laser dell'IRST misura il terreno vero
    std::vector<std::array<double, 4>> marche;
    const double d = tira_a_terra(v, h.x, h.y, h.z, &marche);
    MESSAGE("distanza di tiro ", d, " m, colpi ", v.rapporto_cannone().colpi, ", a terra ", v.rapporto_cannone().a_terra, ", sul sito ", v.rapporto_cannone().su_siti);
    REQUIRE(d > 0.0);
    CHECK(d <= 1800.0);
    CHECK(d >= 400.0);
    REQUIRE(v.rapporto_cannone().colpi == 15);
    REQUIRE(marche.size() == 15);
    REQUIRE(v.colpi_arrivati().size() == 15);
    // ogni colpo contro la marca del suo istante: lo scarto in millesimi della distanza. La dispersione è di 5 millesimi di diametro all'80%
    // (σ 1,4 per asse); in più l'aereo si muove nel passo fra il conto della marca e lo sparo
    int dentro = 0;
    double peggio = 0.0;
    for (const auto& c : v.colpi_arrivati()) {
        const auto& m = marche[static_cast<std::size_t>(c.numero - 1)];
        const double scarto = std::sqrt((c.x - m[0]) * (c.x - m[0]) + (c.y - m[1]) * (c.y - m[1]) + (c.z - m[2]) * (c.z - m[2]));
        // lo scarto a terra si allunga col radente: lo si riporta di traverso alla linea di tiro
        const double mrad = scarto / m[3] * 1000.0;
        peggio = std::max(peggio, mrad);
        if (mrad < 12.0) ++dentro;
    }
    MESSAGE("lo scarto peggiore: ", peggio, " millesimi (a terra, lungo il radente)");
    CHECK(dentro >= 13);
    // e attorno al bersaglio: la raffica è caduta lì
    double vicino = 1e9;
    for (const auto& c : v.colpi_arrivati()) vicino = std::min(vicino, std::hypot(c.x - h.x, c.y - h.y));
    CHECK(vicino < 12.0);
}

TEST_CASE("cannone nel volo: urto su un corpo del mondo, su un mezzo e su un sito, con l'effetto dell'OFZ e del perforante") {
    // un corpo del mondo: i proietti si fermano sul muro (il motore del nodo 73) e l'OFZ ci scoppia
    {
        VoloProva w(DATI);
        const Istanza h = hpi(w);
        const auto c = w.prova_corpo_del_mondo(h.x, h.y, 3000.0);
        REQUIRE(c);
        davanti_a(w, (*c)[0], (*c)[1], 5000.0, 900.0, 150, "alto_esplosivo");
        w.prova_pannello("irst", 1);
        const double d = tira_a_terra(w, (*c)[0], (*c)[1], (*c)[2], nullptr, 6.0);
        REQUIRE(d > 0.0);
        CHECK(w.rapporto_cannone().su_corpi >= 10);
        int esplosi = 0;
        for (const auto& q : w.colpi_arrivati()) esplosi += q.su == 'c' && q.esploso;
        CHECK(esplosi == w.rapporto_cannone().su_corpi);
        CHECK(w.rapporto_cannone().inesplosi == 0);
    }
    // un mezzo che marcia: l'OFZ lo danneggia con lo scoppio e le schegge (nodo 74); il nastro perforante su un camion lo fora
    const auto sul_mezzo = [](const char* nastro, const char* ruolo, VoloProva& w) {
        int k = -1;
        for (std::size_t i = 0; i < w.colonne()->mezzi().size() && k < 0; ++i)
            if (w.colonne()->mezzi()[i].ruolo == ruolo) k = static_cast<int>(i);
        REQUIRE(k >= 0);
        const Istanza i0 = w.colonne()->istanze()[static_cast<std::size_t>(k)];
        davanti_a(w, i0.x, i0.y, 5000.0, 900.0, 150, nastro);
        w.prova_pannello("irst", 1);
        const Istanza& ist = w.colonne()->istanze()[static_cast<std::size_t>(k)];
        const auto& m = w.colonne()->mezzi()[static_cast<std::size_t>(k)];
        // si mira dove sarà quando arrivano i proietti, e si spara da vicino
        const double d = tira_a_terra(w, [&] { const double tv = w.mira_cannone().tempo_s + 0.3; return std::array<double, 3>{ist.x + tv * m.vx, ist.y + tv * m.vy, ist.z + 1.0}; }, nullptr, 3.0, false, 900.0);
        REQUIRE(d > 0.0);
        return k;
    };
    {
        VoloProva w(DATI);
        const int k = sul_mezzo("alto_esplosivo", "camion", w);
        const auto& m = w.colonne()->mezzi()[static_cast<std::size_t>(k)];
        CHECK(m.danneggiato);
        CHECK(nel_registro(w, "· CANNONE"));
        CHECK(w.rapporto_cannone().a_terra + w.rapporto_cannone().su_mezzi == 15);
    }
    {
        // il BT senza carica non fa niente a un carro: la sua corazza non la fora (STIMA del modello)
        VoloProva w(DATI);
        RegoleVolo r;
        r.guasti_avionica = false;
        w.imposta_regole(r);
        const int k = sul_mezzo("perforante", "carro", w);
        const auto& rc = w.rapporto_cannone();
        MESSAGE("perforante sul carro: a segno ", rc.su_mezzi, ", fuori uso ", rc.mezzi_fuori_uso, ", distrutto ", w.colonne()->mezzi()[static_cast<std::size_t>(k)].distrutto);
        int bt_a_segno = 0;
        for (const auto& q : w.colpi_arrivati()) bt_a_segno += q.su == 'm' && q.tipo == TipoColpo::bt && !q.esploso;
        CHECK(rc.inesplosi >= 7);   // i sette o otto BT della raffica restano interi, a terra o nel mezzo
        (void)bt_a_segno;
    }
    // un sito: l'HPI della sezione A da vicino; l'OFZ a segno passa per il danno a componenti dei siti
    {
        VoloProva w(DATI);
        const Istanza h = hpi(w);
        davanti_a(w, h.x, h.y, 5000.0, 900.0, 150, "alto_esplosivo");
        w.prova_pannello("irst", 1);
        REQUIRE(tira_a_terra(w, h.x, h.y, h.z, nullptr, 3.0, false, 800.0) > 0.0);
        CHECK(w.rapporto_cannone().a_terra + w.rapporto_cannone().su_siti == 15);   // nell'antenna o attorno
        const auto& e = w.difesa()->elementi()[static_cast<std::size_t>(elemento(*w.difesa(), "HPI della sezione A"))];
        MESSAGE("HPI: a segno ", w.rapporto_cannone().su_siti, ", danneggiato ", e.danneggiato, ", distrutto ", e.distrutto);
        CHECK((e.danneggiato || e.distrutto));
    }
}

TEST_CASE("cannone nel volo: le sorgenti di distanza si scelgono da sé, e la marca cambia con loro; ПР dentro i 1800 m, ОТВ alla minima") {
    VoloProva v(DATI);
    const Istanza h = hpi(v);
    davanti_a(v, h.x, h.y, 4000.0, 900.0);
    using S = VoloProva::SorgenteDistanza;
    // giù il muso finché la linea di tiro tocca terra entro la portata
    ComandiBanco giu;
    giu.volo.cloche_analogica = true;
    giu.volo.cloche_y = -0.4;
    for (int i = 0; i < 60 * 12 && !(v.mira_cannone().marca && v.mira_cannone().distanza_m < 2600.0); ++i) v.passo(giu, DT);
    REQUIRE(v.mira_cannone().marca);
    // IRST spento, radioaltimetro acceso: quota e beccheggio (В)
    CHECK(v.mira_cannone().sorgente == S::quota);
    CHECK(std::string(VoloProva::lettera_sorgente(v.mira_cannone().sorgente)) == "В");
    const double d_quota = v.mira_cannone().distanza_m;
    const auto p_quota = v.mira_cannone().punto;
    // la quota del piano è quella sotto l'aereo: sul terreno vero la marca sbaglia di quanto il terreno non è piano
    CHECK(p_quota[2] == doctest::Approx(v.terreno().quota(v.aereo().stato().x, v.aereo().stato().y)).epsilon(0.001));
    // IRST acceso: il suo telemetro laser misura il terreno vero (Л)
    v.prova_pannello("irst", 1);
    avanti(v, 6);
    CHECK(v.mira_cannone().sorgente == S::laser_irst);
    CHECK(std::string(VoloProva::lettera_sorgente(S::laser_irst)) == "Л");
    const auto p_laser = v.mira_cannone().punto;
    CHECK(std::abs(p_laser[2] - v.terreno().quota(p_laser[0], p_laser[1])) < 1.5);
    MESSAGE("quota e beccheggio ", d_quota, " m; laser ", v.mira_cannone().distanza_m, " m");
    // oltre i 5 km del telemetro a terra (max_terra_m) non c'è: torna la quota
    CHECK(v.dati_irst().laser_max_terra_m == doctest::Approx(5000.0));
    // senza IRST e senza radioaltimetro: niente distanza, la marca a 600 m e nessun ПР (С)
    v.prova_pannello("irst", 0);
    v.avionica_prova().interruttore(Avionica::radioaltimetro);
    avanti(v, 6);
    CHECK(v.mira_cannone().sorgente == S::fissa);
    CHECK(v.mira_cannone().distanza_m == doctest::Approx(600.0).epsilon(0.02));
    CHECK_FALSE(v.mira_cannone().pr);
    CHECK_FALSE(v.lancio_consentito());
    v.avionica_prova().interruttore(Avionica::radioaltimetro);
    // ПР e ОТВ lungo la picchiata, col laser dell'IRST
    v.prova_pannello("irst", 1);
    bool pr_visto = false, otv_visto = false, pr_oltre = false, pr_sotto = false;
    for (int i = 0; i < 60 * 30 && v.aereo().stato().z - v.terreno().quota(v.aereo().stato().x, v.aereo().stato().y) > 50.0; ++i) {
        v.passo({}, DT);
        const auto& m = v.mira_cannone();
        if (!m.marca) continue;
        CHECK(v.lancio_consentito() == m.pr);
        CHECK(v.allontanati() == m.otv);
        if (m.pr) pr_visto = true, pr_oltre = pr_oltre || m.distanza_m > 1800.5, pr_sotto = pr_sotto || m.distanza_m < 399.5;
        if (m.otv) {
            otv_visto = true;
            CHECK(m.distanza_m < 800.5);
        }
        if (m.distanza_m > 1800.5 || m.otv) { CHECK_FALSE(m.pr); }
    }
    CHECK(pr_visto);
    CHECK(otv_visto);
    CHECK_FALSE(pr_oltre);
    CHECK_FALSE(pr_sotto);
}

TEST_CASE("cannone nel volo: col laser della torretta sul punto la distanza è quella della torretta") {
    VoloProva v(DATI);
    const Istanza h = hpi(v);
    davanti_a(v, h.x, h.y, 5000.0, 900.0);
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, DT);
    v.punta_torretta_su(h.x, h.y, h.z);
    avanti(v, 4 * 60);
    ComandiBanco l;
    l.laser = true;
    v.passo(l, DT);
    avanti(v, 30);
    REQUIRE(v.laser_acceso());
    v.prova_pannello("staz", 3);
    avanti(v, 12);
    const auto& m = v.mira_cannone();
    REQUIRE(m.attiva);
    CHECK(m.sorgente == VoloProva::SorgenteDistanza::laser_torretta);
    const auto b = v.volata();
    CHECK(m.distanza_m == doctest::Approx(std::sqrt((h.x - b[0]) * (h.x - b[0]) + (h.y - b[1]) * (h.y - b[1]) + (h.z - b[2]) * (h.z - b[2]))).epsilon(0.02));
    // l'IRST acceso viene prima, se la linea di tiro tocca terra dentro la sua portata; qui si vola livellati e non la tocca: resta la torretta
    v.prova_pannello("irst", 1);
    avanti(v, 12);
    CHECK(v.mira_cannone().sorgente == VoloProva::SorgenteDistanza::laser_torretta);
}

TEST_CASE("cannone nel volo: la croce mobile col telemetro dell'IRST; i colpi passano dove sta la croce, dritti e in virata") {
    // dritti, con la traccia agganciata in ОПТ a 700 m: sorgente Л, croce, ПР; il bersaglio sulla croce prende la raffica
    {
        VoloProva v(DATI);
        in_volo(v, 150, "alto_esplosivo", 2, 3000.0);
        v.prova_aria(true);
        v.prova_pannello("staz", 3);
        v.prova_pannello("irst", 1);
        avanti(v, 60);
        ComandiBanco m;
        m.modo_vicino = true;
        v.passo(m, DT), v.passo({}, DT), v.passo(m, DT);   // ВС, poi ОПТ
        REQUIRE(v.modo_vicino() == ModoVicino::opt);
        v.aggiungi_aereo_prova(davanti(v, 700.0, 0.0, 0.0, 7001));
        avanti(v, 30);
        ComandiBanco a;
        a.aggancio = true;
        v.passo(a, DT);
        avanti(v, 40);
        REQUIRE(v.irst().agganciata());
        REQUIRE(v.designato_cannone().valido);
        CHECK(v.designato_cannone().genere == Genere::aria);
        const auto& mi = v.mira_cannone();
        REQUIRE(mi.attiva);
        CHECK(mi.aria);
        CHECK(mi.sorgente == VoloProva::SorgenteDistanza::laser_irst);
        CHECK(mi.croce);
        CHECK(mi.distanza_m == doctest::Approx(700.0).epsilon(0.1));
        CHECK(mi.pr);
        CHECK(v.lancio_consentito());
        const auto p = v.previsione_cannone(mi.distanza_m);
        REQUIRE(p.valido);
        CHECK(p.tempo_s == doctest::Approx(0.8).epsilon(0.15));   // 700 m a 870 m/s di vantaggio
        CHECK(p.el < 0.0);        // sotto l'asse: la caduta
        CHECK(p.el > -1.0);
        foto(v, "hud_vpu_croce_mobile");
        Tela t;
        CHECK(difetti_hud(v, t) == 0);
        CHECK(scritta_con(v, "Л 7"));
        const int presi = raffica_sul_bersaglio(v, 700.0, true, 7001, {});
        MESSAGE("dritti, sulla croce a 700 m: ", presi, " colpi su 15");
        CHECK(presi >= 8);
        CHECK(v.rapporto_cannone().su_aerei == presi);
        CHECK(nel_registro(v, "CANNONE: A SEGNO SU UN AEREO"));
        // oltre i 1200 m la croce non c'è; sotto i 200 ОТВ
        v.togli_aerei_prova();
    }
    // in virata: il bersaglio che vira con noi sta sulla croce (che conosce il moto dell'aereo) e viene colpito; messo dove sarebbe la croce
    // di un aereo che va dritto, no
    const auto in_virata = [](bool moto_proprio) {
        VoloProva v(DATI);
        in_volo(v, 150, "alto_esplosivo", 2, 3000.0);
        v.prova_aria(true);
        ComandiBanco c;
        c.volo.cloche_analogica = true;
        c.volo.cloche_x = 0.5;
        avanti(v, 70, c);
        c.volo.cloche_x = 0.0, c.volo.cloche_y = 0.22;
        avanti(v, 150, c);
        const auto& s = v.aereo().stato();
        const double giro = std::sqrt(s.p * s.p + s.qr * s.qr + s.r * s.r) / G;
        const auto p = v.previsione_cannone(500.0, moto_proprio);
        const int presi = raffica_sul_bersaglio(v, 500.0, moto_proprio, moto_proprio ? 7002 : 7003, c);
        return std::make_tuple(presi, giro, p.az, p.el);
    };
    const auto [con, giro, az1, el1] = in_virata(true);
    const auto [senza, giro2, az2, el2] = in_virata(false);
    MESSAGE("in virata a ", giro, " gradi al secondo: sulla croce ", con, " colpi; sulla croce di chi va dritto ", senza, " (", std::hypot(az1 - az2, el1 - el2), " gradi più in là)");
    CHECK(giro > 2.5);
    CHECK(con >= 8);
    CHECK(senza <= 1);
    CHECK(std::hypot(az1 - az2, el1 - el2) > 1.0);
}

TEST_CASE("cannone nel volo: senza traccia la дорожка sulla base del bersaglio; senza calcolatore la griglia e basta") {
    VoloProva v(DATI);
    in_volo(v, 150, "misto", 2, 3000.0);
    v.prova_aria(true);
    v.prova_pannello("staz", 3);
    avanti(v, 12);
    const auto& mi = v.mira_cannone();
    REQUIRE(mi.attiva);
    CHECK(mi.aria);
    CHECK(mi.sorgente == VoloProva::SorgenteDistanza::base);
    CHECK(std::string(VoloProva::lettera_sorgente(mi.sorgente)) == "Б");
    CHECK_FALSE(mi.croce);
    CHECK_FALSE(mi.pr);
    // la traiettoria prevista scende con la distanza: a 1200 m i proietti sono più sotto l'asse che a 400
    const auto vicino = v.previsione_cannone(400.0), lontano = v.previsione_cannone(1200.0);
    REQUIRE(vicino.valido);
    REQUIRE(lontano.valido);
    CHECK(lontano.el < vicino.el);
    CHECK(lontano.tempo_s > 2.5 * vicino.tempo_s);
    Tela t;
    ComandiBanco p;
    p.primo_scatto = true;
    v.passo(p, DT);
    REQUIRE(v.modo_hud() == VoloProva::ModoHud::vpu);
    CHECK(difetti_hud(v, t) == 0);
    CHECK(scritta_con(v, "Б 20"));
    foto(v, "hud_vpu_dorozhka");
    // il radar non c'è fino al nodo 80: la riga è prevista e spenta
    CHECK(std::string(VoloProva::nome_sorgente_distanza(VoloProva::SorgenteDistanza::radar)) == "RADAR");
    // senza calcolatore: niente marca, niente ПР; resta la griglia
    v.avionica_prova().interruttore(Avionica::calcolatore);
    avanti(v, 12, p);
    CHECK(v.mira_cannone().sorgente == VoloProva::SorgenteDistanza::fissa);
    CHECK_FALSE(v.mira_cannone().pr);
    ComandiBanco g;
    g.griglia = true;
    v.passo(g, DT);
    CHECK(v.modo_hud() == VoloProva::ModoHud::setka);
    foto(v, "hud_griglia");
}

TEST_CASE("cannone nel volo: sull'HUD in ВПУ la marca contro terra, i colpi, lo sportello e ПАУЗА stanno nel vetro senza coprirsi, anche con un avviso lungo") {
    VoloProva v(DATI);
    const Istanza h = hpi(v);
    davanti_a(v, h.x, h.y, 4000.0, 900.0);
    v.prova_pannello("irst", 1);
    v.prova_modo_cannone(1);
    ComandiBanco giu;
    giu.volo.cloche_analogica = true;
    giu.volo.cloche_y = -0.4;
    giu.primo_scatto = true;
    for (int i = 0; i < 60 * 12 && !(v.mira_cannone().marca && v.mira_cannone().distanza_m < 1700.0); ++i) v.passo(giu, DT);
    REQUIRE(v.mira_cannone().marca);
    REQUIRE(v.modo_hud() == VoloProva::ModoHud::vpu);
    ComandiBanco p;
    p.primo_scatto = true;
    Tela t;
    CHECK(difetti_hud(v, t) == 0);
    CHECK(scritta_con(v, "ВПУ"));
    CHECK(scritta_con(v, "АВТ 150"));
    CHECK(scritta_con(v, "APR"));
    CHECK(scritta_con(v, "Л 1"));
    for (int i = 0; i < 20 && !scritta_con(v, "ПP"); ++i) {   // ПР lampeggia
        v.passo(giu, DT);
        v.disegna(t, 1.0, {});
    }
    CHECK(scritta_con(v, "ПP"));
    CHECK(difetti_hud(v, t) == 0);
    foto(v, "hud_vpu_marca_terra");
    // anche con la riga più larga del riquadro
    v.prova_modo_cannone(0);
    int difetti_ots = 0;
    for (int i = 0; i < 20; ++i) {
        v.passo(giu, DT);
        difetti_ots += difetti_hud(v, t);
    }
    CHECK(difetti_ots == 0);
    CHECK(scritta_con(v, "ОТСЕЧКА 150"));
    v.prova_modo_cannone(1);
    const std::string lungo = "SGANCIO FAB-1500 M-54 N. 12 · B2 · QUOTA 10000 M · НЕВЗРЫВ · SCARTO −1234 M";
    v.prova_avviso(lungo);
    CHECK(difetti_hud(v, t) == 0);
    v.prova_avviso("");
    // АВТ fino alla pausa: «ПАУЗА» lampeggia sull'HUD, la voce lo dice, e i colpi scendono in quarti
    ComandiBanco g = p;
    g.grilletto = true;
    for (int i = 0; i < 300 && !v.cannone().in_pausa(); ++i) v.passo(g, DT);
    REQUIRE(v.cannone().in_pausa());
    CHECK(nel_registro(v, "CANNONE: PAUSA AUTOMATICA"));
    bool pausa_scritta = false;
    int difetti = 0;
    for (int i = 0; i < 24; ++i) {
        v.passo(g, DT);
        difetti += difetti_hud(v, t);
        if (scritta_con(v, "ПАУЗА")) {
            if (!pausa_scritta) foto(v, "hud_vpu_pausa");
            pausa_scritta = true;
        }
    }
    CHECK(pausa_scritta);
    CHECK(difetti == 0);
    CHECK_FALSE(v.mira_cannone().pr);   // in pausa niente ПР
    CHECK(scritta_con(v, "АВТ " + std::to_string(v.cannone().colpi())));
    // la voce: CANNONE: PAUSA e CANNONE CALDO sono passate dalla coda
    CHECK(v.voce_bordo().detta() >= 1);
    // ОТВ da vicino, in СЕТКА la griglia: sempre tutto nel vetro
    for (int i = 0; i < 60 * 10 && !v.allontanati(); ++i) v.passo(p, DT);
    if (v.allontanati()) {
        CHECK(difetti_hud(v, t) == 0);
        CHECK(scritta_con(v, "OTB"));
        foto(v, "hud_vpu_otv");
    }
}

TEST_CASE("cannone nel volo: la pagina ARMA col cannone completo sta nell'MFD, in ogni stato") {
    VoloProva v(DATI);
    in_volo(v, 150, "alto_esplosivo", 1, 3000.0);
    v.prova_pannello("staz", 3);
    v.azzera_righe_fuori_pagina();
    const auto pagina = [&](const std::string& nome) {
        v.disegna_pagina_arma_prova();
        v.scegli_pagina_prova(1, VoloProva::ARMA);
        foto(v, nome);
    };
    pagina("pagina_arma_cannone");
    v.prova_aria(true);
    v.prova_modo_cannone(1);
    ComandiBanco g;
    g.grilletto = true;
    for (int i = 0; i < 600; ++i) {
        v.passo(g, DT);
        if (i % 20 == 0) v.disegna_pagina_arma_prova();
        if (v.cannone().in_pausa() && i % 20 == 0) pagina("pagina_arma_cannone_pausa");
    }
    v.prova_guasto_sportello(VoloProva::GuastoSportello::lento);
    v.cannone_prova().prova_acqua(0.0);
    v.cannone_prova().prova_indice(88.0);
    v.disegna_pagina_arma_prova();
    for (const char* nastro : {"misto", "perforante", "traccianti"}) {
        VoloProva w(DATI);
        in_volo(w, 100, nastro, 0);
        w.prova_pannello("staz", 3);
        w.disegna_pagina_arma_prova();
        CHECK(w.righe_fuori_pagina() == 0);
    }
    CHECK(v.righe_fuori_pagina() == 0);
    // con la regola spenta la pagina è quella della 0.78, con «TIRO: NON COLLEGATO»
    VoloProva w(DATI);
    RegoleVolo r;
    r.cannone_079 = false;
    w.imposta_regole(r);
    w.imposta_carico(carico(150));
    w.imposta_partenza(50.52, 10.45, 2000.0, 215.0);
    w.prova_pannello("staz", 3);
    w.disegna_pagina_arma_prova();
    CHECK(w.righe_fuori_pagina() == 0);
}

TEST_CASE("cannone nel volo: di notte la vampata si vede, la raffica si sente entro 4 km; proietti a terra e raffica sentita sono prove") {
    const auto corsa = [](double a_ovest_m, bool notte, int raffiche) {
        auto v = std::make_unique<VoloProva>(DATI);
        const Istanza h = hpi(*v);
        davanti_a(*v, h.x, h.y, a_ovest_m, 200.0, 150, "alto_esplosivo");
        if (notte) v->imposta_sole(290, 23.5, 50.2, 10.1);
        else v->imposta_sole(170, 12.0, 50.2, 10.1);
        v->prova_modo_cannone(1);
        ComandiBanco q;
        q.volo.quota = true;
        v->passo(q, DT);
        for (int k = 0; k < raffiche; ++k) {
            grilletto(*v, 30);
            avanti(*v, 200);
        }
        avanti(*v, 60 * 14);
        return v;
    };
    {
        const auto v = corsa(3000.0, true, 6);
        const auto& rc = v->rapporto_cannone();
        REQUIRE(rc.colpi > 40);
        CHECK(rc.raffiche_sentite >= 1);
        REQUIRE_FALSE(rc.sentito.empty());
        MESSAGE("di notte a 3 km: sentita da ", rc.sentito.front(), "; vista da ", rc.visto.empty() ? std::string("nessuno") : rc.visto.front(), "; a terra ", rc.a_terra, ", a ovest ", rc.a_ovest);
        CHECK_FALSE(rc.visto.empty());
        CHECK(v->difesa()->vampate_viste() >= 1);
        const RegistroProve p = v->prove();
        CHECK(p.ha_chiave("udito:raffica"));
        CHECK(p.ha_chiave("occhi:vampata"));
        CHECK(rc.a_terra > 0);
        CHECK(rc.a_ovest == rc.a_terra + rc.su_corpi + rc.su_siti + rc.su_mezzi);   // la sezione A è a ovest del confine
        CHECK(p.ha_chiave("frammenti:30x165"));
        CHECK(p.ha(7, ParteProva::nato));
        // restano nello stato del teatro, come i crateri, e nel suo testo
        REQUIRE_FALSE(v->proietti_a_terra().empty());
        const StatoTeatro s = v->chiudi_sortita(600.0);
        REQUIRE(s.proietti.size() == v->proietti_a_terra().size());
        int quanti = 0;
        for (const auto& q : s.proietti) quanti += static_cast<int>(q[2]);
        CHECK(quanti == rc.a_terra + rc.su_corpi + rc.su_siti + rc.su_mezzi);
        const StatoTeatro di_ritorno = StatoTeatro::da_testo(s.in_testo());
        REQUIRE(di_ritorno.proietti.size() == s.proietti.size());
        CHECK(di_ritorno.proietti[0][2] == s.proietti[0][2]);
        CHECK(std::abs(di_ritorno.proietti[0][0] - s.proietti[0][0]) < 0.11f);
    }
    {
        // di giorno la vampata non conta: la sentono, non la vedono come vampata
        const auto v = corsa(3000.0, false, 6);
        CHECK(v->rapporto_cannone().raffiche_sentite >= 1);
        CHECK(v->rapporto_cannone().visto.empty());
        CHECK_FALSE(v->prove().ha_chiave("occhi:vampata"));
    }
    {
        // a 12 km nessuno sente; senza nessuno che abbia motivo di cercare, i proietti a terra non sono una prova in mano a qualcuno
        const auto v = corsa(14000.0, false, 2);
        const auto& rc = v->rapporto_cannone();
        CHECK(rc.colpi > 0);
        CHECK(rc.raffiche_sentite == 0);
        CHECK(rc.sentito.empty());
        CHECK_FALSE(v->prove().ha_chiave("udito:raffica"));
        CHECK_FALSE(v->prove().ha_chiave("frammenti:30x165"));
        CHECK_FALSE(v->proietti_a_terra().empty());   // ma a terra ci sono, e restano
    }
}

TEST_CASE("cannone: il grilletto unico spara il cannone col ВПУ inserito e senza sgancia, una volta sola; il nastro lo rifà uguale") {
    // la risoluzione, prima del volo e del nastro
    bool tenuto = false;
    ComandiBanco c;
    c.grilletto_arma = true;
    RegistroComandi::risolvi_grilletto_arma(c, true, tenuto);
    CHECK(c.grilletto);
    CHECK_FALSE(c.sgancio);
    CHECK_FALSE(c.grilletto_arma);
    c = {};
    c.grilletto_arma = true;
    tenuto = false;
    RegistroComandi::risolvi_grilletto_arma(c, false, tenuto);
    CHECK(c.sgancio);
    CHECK_FALSE(c.grilletto);
    c = {};
    c.grilletto_arma = true;
    RegistroComandi::risolvi_grilletto_arma(c, false, tenuto);   // ancora tenuto: lo sgancio è al fronte
    CHECK_FALSE(c.sgancio);
    c = {};
    RegistroComandi::risolvi_grilletto_arma(c, false, tenuto);
    CHECK_FALSE(tenuto);
    // l'azione c'è, è tenuta, e di serie sta sul grilletto del TCA e sul clic della levetta destra
    CHECK(azione_da_nome("grilletto_arma") == Azione::grilletto_arma);
    CHECK(azione_tenuta(Azione::grilletto_arma));
    // nel volo: lo stesso gesto, col ВПУ spara e senza sgancia; registrato e rivisto dà lo stesso volo
    const auto vola = [](bool vpu, RegistroComandi* reg, const RegistroComandi* da) {
        auto v = std::make_unique<VoloProva>(DATI);
        CaricoMissione car = carico(150);
        car.baie[0].arma = "fab500m62", car.baie[0].quante = 2;
        v->imposta_carico(car);
        v->imposta_partenza(50.52, 10.45, 2000.0, 215.0);
        if (vpu) v->prova_vpu();
        v->prova_sportello(2);
        bool ten = false;
        for (int i = 0; i < 400; ++i) {
            ComandiBanco k;
            if (da) {
                k = da->al_passo(i);
            } else {
                k.grilletto_arma = i >= 60 && i < 150;
                RegistroComandi::risolvi_grilletto_arma(k, v->vpu(), ten);
            }
            v->passo(k, DT);
            if (reg) reg->aggiungi(k, v->ultimo_brandeggio());
        }
        return v;
    };
    RegistroComandi reg;
    const auto col_vpu = vola(true, &reg, nullptr);
    CHECK(col_vpu->cannone().colpi() == 135);
    CHECK(col_vpu->bombe().empty());
    CHECK_FALSE(nel_registro(*col_vpu, "SGANCIO"));
    const auto senza = vola(false, nullptr, nullptr);
    CHECK(senza->cannone().colpi() == 150);
    CHECK(nel_registro(*senza, "SGANCIO FAB-500"));
    // il nastro tiene il bit 53 del grilletto: rivisto, lo stesso volo bit per bit
    const auto rivisto = vola(true, nullptr, &reg);
    CHECK(rivisto->cannone().colpi() == 135);
    CHECK(rivisto->impronta() == col_vpu->impronta());
    CHECK(rivisto->impronta_cannone() == col_vpu->impronta_cannone());
}


TEST_CASE("cannone: il debriefing scrive le raffiche, chi ha sentito e la riga del cannone") {
    VoloProva v(DATI);
    const Istanza h = hpi(v);
    davanti_a(v, h.x, h.y, 3000.0, 200.0, 150, "alto_esplosivo");
    Missione mi(DatiMissione::carica(DATI + "/missioni/porta_aperta.toml", v.terreno()));
    ComandiBanco g;
    g.grilletto = true;
    for (int i = 0; i < 60 * 14; ++i) {
        v.passo(i < 60 ? g : ComandiBanco{}, DT);
        mi.passo(v, DT);
    }
    const auto ha = [&](const std::string& t) { return std::any_of(mi.eventi().begin(), mi.eventi().end(), [&t](const auto& e) { return e.testo.find(t) != std::string::npos; }); };
    CHECK(ha("Raffica di cannone n. 1"));
    CHECK(ha("La raffica è stata sentita da"));
}
