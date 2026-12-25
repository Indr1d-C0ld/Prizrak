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
#include "nucleo/radar.hpp"
#include "pilota_prova.hpp"
#include "radar_bordo.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Le prove che al nodo 80 mancavano (catalogo D42, correzione 0.80.1): l'emissione ascoltata in aggancio da un ascoltatore di terra (grado 6), il
// guasto per tempo d'emissione in un volo, la pioggia sulla portata, il radar col cielo vero del calendario, l'aggancio di una traccia del radar
// dal cursore dell'HUD, le righe del debriefing per agganciati e avvisatori e l'evento del PERICOLO, registrazione e rigioco di un nastro col
// radar acceso. Nessuna cambia il codice del radar: dicono che cosa fa.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;

bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
void passi(VoloProva& v, double secondi, const ComandiBanco& c = {}) {
    for (int i = 0; i < static_cast<int>(std::lround(secondi * 60.0)); ++i) v.passo(c, DT);
}
void premi(VoloProva& v, bool ComandiBanco::*quale) {
    ComandiBanco c;
    c.*quale = true;
    v.passo(c, DT);
}
// in volo a 5000 m verso est, SAU in quota
void in_volo(VoloProva& v, int pul = 0, bool guasti = false) {
    RegoleVolo r = v.regole();
    r.guasti_avionica = guasti;
    v.imposta_regole(r);
    v.imposta_partenza(50.18, 9.60, 5000.0, 90.0);
    ComandiBanco c;
    c.volo.quota = true;
    v.passo(c, DT);
    for (int i = 0; i < 3 * 60; ++i) v.passo({}, DT);
    if (pul) v.prova_pannello("pul", pul);
}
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
// la stessa estrazione di volo_radar_bordo.cpp: fra 0 e 1, dal seme della sortita e da un contatore
double estrai(std::uint64_t seme, std::uint64_t k) {
    std::uint64_t z = (seme ^ 0x0800BADull) + k * 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return static_cast<double>((z ^ (z >> 31)) >> 11) / 9007199254740992.0;
}
ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
}  // namespace

TEST_CASE("radar D42: in aggancio l'ascoltatore di terra che sta nel fascio conta i secondi d'aggancio, ed è una prova di grado 6; in scoperta di grado 5") {
    // verso la Wasserkuppe da ovest, a 40 km e a vista, col cielo del calendario (le prove si raccolgono lì)
    const auto prepara = [](VoloProva& v) {
        const Terreno& ter = v.terreno();
        REQUIRE(v.difesa());
        v.imposta_sole(290, 11.0, 50.5, 10.0);
        double wx = 0.0, wy = 0.0;
        ter.metri(50.4976, 9.9363, wx, wy);
        v.aereo_prova().inizia(wx - 40000.0, wy, ter.quota(wx, wy) + 1500.0, 90.0, 236.0, 4650.0);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
    };
    const auto grado = [](const VoloProva& v) {
        int g = 0;
        const auto prove = v.prove();   // una copia, o un riferimento che dura: non il temporaneo
        for (const Indizio& i : prove.indizi())
            if (i.chiave.rfind("elint_radar:", 0) == 0) g = std::max(g, i.grado);
        return g;
    };
    // in scoperta: sentito, identificato, grado 5, e nessun secondo d'aggancio
    {
        VoloProva v(DATI);
        prepara(v);
        v.prova_pannello("pul", 2);
        passi(v, 45.0);
        const Ascoltatore& w = v.difesa()->ascoltatori()[0];
        CHECK(w.radar_identificato);
        CHECK(w.radar_aggancio_s == 0.0);
        CHECK(grado(v) == 5);
    }
    // in aggancio su un aereo che sta sulla linea fra noi e la Wasserkuppe: il fascio guarda lei. In ГОТ, così prima dell'aggancio non si emette
    {
        VoloProva v(DATI);
        prepara(v);
        Missione mi(DatiMissione::carica(DATI + "/missioni/porta_aperta.toml", v.terreno()));
        v.prova_pannello("pul", 1);
        passi(v, 31.0);
        REQUIRE(v.radar_bordo().stato() == StatoRadar::pronto);
        const Ascoltatore& w0 = v.difesa()->ascoltatori()[0];
        CHECK(w0.radar_s == 0.0);
        // dove sta la Wasserkuppe, dall'asse dell'aereo
        const auto& s = v.aereo().stato();
        const double dx = w0.x - s.x, dy = w0.y - s.y, dz = w0.z - s.z, n = std::sqrt(dx * dx + dy * dy + dz * dz);
        const auto c = v.aereo().verso_corpo({dx / n, dy / n, dz / n});
        const double az = std::atan2(c[1], c[0]) / G, el = std::asin(std::clamp(-c[2], -1.0, 1.0)) / G;
        MESSAGE(w0.nome, " a ", n / 1000.0, " km, azimut ", az, "°, elevazione ", el, "° dall'asse");
        v.aggiungi_aereo_prova(davanti(v, 8000.0, az, el, 7001), "F16", "", 5.0);
        premi(v, &ComandiBanco::modo_vicino);
        premi(v, &ComandiBanco::modo_vicino);   // ОПТ, con l'IRST spento: tocca al radar
        v.prova_cursore(az, el);
        premi(v, &ComandiBanco::aggancio);
        for (int i = 0; i < 60 * 12; ++i) {
            v.passo({}, DT);
            mi.passo(v, DT);
        }
        REQUIRE(v.radar_bordo().agganciata());
        CHECK(v.radar_bordo().stato() == StatoRadar::rnp);
        const Ascoltatore& w = v.difesa()->ascoltatori()[0];
        MESSAGE(w.nome, ": ", w.radar_s, " s di radar, ", w.radar_aggancio_s, " s in aggancio, su ", v.radar_emesso_s(), " s d'emissione e ", v.radar_aggancio_s(), " s d'aggancio");
        CHECK(w.radar_aggancio_s >= w.identifica_s);
        CHECK(w.radar_aggancio_s <= v.radar_aggancio_s() + 1.0);
        CHECK(w.radar_s - w.radar_aggancio_s <= 2.0);   // ha emesso solo per l'aggancio: prima dell'РНП c'è il secondo e mezzo della presa
        CHECK(w.radar_identificato);
        CHECK(grado(v) == 6);   // 0.80.1, regola correzioni_0801: fino alla 0.80.0 restava 5 (il difetto trovato da questa prova)
        const auto prove = v.prove();
        for (const Indizio& i : prove.indizi())
            if (i.chiave.rfind("elint_radar:", 0) == 0) MESSAGE("indizio di grado ", i.grado, " a ", i.t, " s: ", i.testo);
        const auto in_aggancio = std::any_of(prove.indizi().begin(), prove.indizi().end(), [](const Indizio& i) { return i.chiave.rfind("elint_radar:", 0) == 0 && i.testo.find("in aggancio") != std::string::npos; });
        CHECK(in_aggancio);
        // il debriefing: gli eventi e la riga
        const auto ha = [&](const std::string& t) { return std::any_of(mi.eventi().begin(), mi.eventi().end(), [&t](const auto& e) { return e.testo.find(t) != std::string::npos; }); };
        CHECK(ha("Radar di bordo: emette"));
        CHECK(ha("Radar di bordo: aggancio"));
        CHECK(ha("Radar di bordo ascoltato: " + w.nome));
        const auto oss = mi.osservazioni();
        CHECK(std::any_of(oss.begin(), oss.end(), [&](const std::string& r) { return r.find("Il radar è stato ascoltato per") != std::string::npos && r.find("Agganciati: 1, per") != std::string::npos; }));
    }
}

TEST_CASE("radar D42: con la regola correzioni_0801 spenta la prova resta di grado 5 anche in aggancio, come alla 0.80.0; accesa sale a 6, e una volta sola") {
    const auto corsa = [](bool regola, int& grado, std::string& testo, int& quante) {
        VoloProva v(DATI);
        RegoleVolo r = v.regole();
        r.correzioni_0801 = regola;
        v.imposta_regole(r);
        const Terreno& ter = v.terreno();
        v.imposta_sole(290, 11.0, 50.5, 10.0);
        double wx = 0.0, wy = 0.0;
        ter.metri(50.4976, 9.9363, wx, wy);
        v.aereo_prova().inizia(wx - 40000.0, wy, ter.quota(wx, wy) + 1500.0, 90.0, 236.0, 4650.0);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
        // prima in scoperta: la sente e la identifica (grado 5); poi un aggancio nel suo fascio
        v.prova_pannello("pul", 2);
        passi(v, 31.0 + 8.0);
        const Ascoltatore& w0 = v.difesa()->ascoltatori()[0];
        REQUIRE(w0.radar_identificato);
        const auto& s = v.aereo().stato();
        const double dx = w0.x - s.x, dy = w0.y - s.y, dz = w0.z - s.z, n = std::sqrt(dx * dx + dy * dy + dz * dz);
        const auto c = v.aereo().verso_corpo({dx / n, dy / n, dz / n});
        const double az = std::atan2(c[1], c[0]) / G, el = std::asin(std::clamp(-c[2], -1.0, 1.0)) / G;
        v.aggiungi_aereo_prova(davanti(v, 8000.0, az, el, 7001), "F16", "", 5.0);
        premi(v, &ComandiBanco::modo_vicino);
        premi(v, &ComandiBanco::modo_vicino);
        v.prova_cursore(az, el);
        premi(v, &ComandiBanco::aggancio);
        passi(v, 12.0);
        REQUIRE(v.radar_bordo().agganciata());
        CHECK(v.difesa()->ascoltatori()[0].radar_aggancio_s >= w0.identifica_s);
        const auto prove = v.prove();
        grado = 0, quante = 0;
        for (const Indizio& i : prove.indizi())
            if (i.chiave.rfind("elint_radar:", 0) == 0) grado = i.grado, testo = i.testo, ++quante;
        return v.impronta();
    };
    int g_con = 0, g_senza = 0, n_con = 0, n_senza = 0;
    std::string t_con, t_senza;
    const auto i_con = corsa(true, g_con, t_con, n_con);
    const auto i_senza = corsa(false, g_senza, t_senza, n_senza);
    CHECK(g_senza == 5);
    CHECK(t_senza.find("in aggancio") == std::string::npos);
    CHECK(g_con == 6);
    CHECK(t_con.find("in aggancio") != std::string::npos);
    CHECK(n_con == 1);
    CHECK(n_senza == 1);
    CHECK(i_con == i_senza);   // le prove stanno fuori dall'impronta del volo: la regola cambia il giudizio, non il volo
    CHECK(RegoleVolo{}.correzioni_0801);
}

TEST_CASE("radar D42: il guasto per tempo d'emissione arriva in un volo, al minuto che dice il seme; a tratti, il radar vede meno lontano") {
    VoloProva v(DATI);
    REQUIRE(v.radar_c_e());
    const double p = 1.0 / (v.dati_radar_bordo().mtbf_h * 60.0);   // per ogni minuto d'emissione
    CHECK(p == doctest::Approx(1.0 / 3000.0));
    // una partenza il cui seme dà il guasto entro i primi tre minuti d'emissione: si cerca spostando la partenza di qualche metro
    int minuto = 0;
    double lon = 9.60;
    for (int k = 0; k < 40000 && minuto == 0; ++k) {
        lon = 9.40 + 1e-5 * k;
        v.imposta_partenza(50.18, lon, 5000.0, 270.0);
        for (int m = 1; m <= 3 && minuto == 0; ++m)
            if (estrai(v.seme_sortita() ^ 0x6A57ull, static_cast<std::uint64_t>(m)) < p) minuto = m;
    }
    REQUIRE(minuto > 0);
    MESSAGE("partenza a ", lon, "° E: il seme della sortita dà il guasto al minuto ", minuto, " d'emissione");
    RegoleVolo r = v.regole();
    r.guasti_avionica = true;
    v.imposta_regole(r);
    v.imposta_partenza(50.18, lon, 5000.0, 270.0);   // verso ovest: a est c'è la batteria della slice, che spara
    ComandiBanco c;
    c.volo.quota = true;
    v.passo(c, DT);
    v.prova_pannello("pul", 2);
    // fino a un secondo prima del minuto: sano
    for (int i = 0; i < 60 * 300 && v.radar_emesso_s() < 60.0 * minuto - 1.0; ++i) v.passo({}, DT);
    REQUIRE(v.radar_emesso_s() >= 60.0 * minuto - 1.0);
    CHECK(v.salute_radar() == VoloProva::SaluteRadar::sano);
    CHECK_FALSE(nel_registro(v, "RADAR: GUASTO"));
    passi(v, 1.5);
    CHECK(v.salute_radar() == VoloProva::SaluteRadar::a_tratti);
    CHECK(nel_registro(v, "RADAR: GUASTO, A TRATTI"));
    CHECK(v.comando_radar().degradato);
    CHECK(v.radar_bordo_emette());   // a tratti emette ancora
    // un caccia di 3 m² che vola con noi a 34 km: in coda il radar sano lo vede fino a 40 km, a tratti fino a 28
    const double coda_sano = 80000.0 * v.dati_radar_bordo().coda, coda_guasto = coda_sano * v.dati_radar_bordo().guasto_portata;
    MESSAGE("in coda su 3 m²: sano ", coda_sano / 1000.0, " km, a tratti ", coda_guasto / 1000.0, " km");
    CHECK(coda_guasto < 34000.0);
    CHECK(coda_sano > 34000.0);
    v.aggiungi_aereo_prova(davanti(v, 34000.0, 2.0, 0.0, 7001), "F16", "", 3.0);
    passi(v, 15.0);
    CHECK(v.radar_bordo().tracce().empty());
    v.prova_salute_radar(VoloProva::SaluteRadar::sano);
    passi(v, 15.0);
    CHECK(v.radar_bordo().tracce().size() == 1);
}

TEST_CASE("radar D42: la pioggia accorcia la portata quanto dice l'attenuazione di andata e ritorno; nel volo, sotto la pioggia, un bersaglio lontano non si vede") {
    const DatiRadarBordo d = DatiRadarBordo::carica(DATI + "/radar/prizrak_radar.toml");
    RadarBordo r;
    r.imposta(d, 1986);
    const PosaIrst posa{{0.0, 0.0, 1000.0}, {0, 1, 0}, {1, 0, 0}, {0, 0, -1}};
    const std::array<double, 3> vel{0.0, 250.0, 0.0};
    ComandoRadar c;
    c.leva = 2;
    const auto bersaglio = [](double dist) {
        BersaglioAria b;
        b.id = 1;
        b.x = 0.0, b.y = dist, b.z = 1000.0;
        b.vx = 0.0, b.vy = -250.0, b.vz = 0.0;
        b.sigma_m2 = 3.0;
        return b;
    };
    AmbienteIrst asciutto;
    CHECK(r.vede(posa, vel, bersaglio(79000.0), asciutto, c).vede());
    CHECK_FALSE(r.vede(posa, vel, bersaglio(81000.0), asciutto, c).vede());
    for (const double mm_h : {1.0, 4.0, 16.0}) {
        AmbienteIrst pioggia;
        pioggia.pioggia = [mm_h](double, double, double) { return mm_h; };
        // la portata attesa: (80/R)^4 · 10^(−2γR/10) = 1, per bisezione
        const double gamma = gamma_pioggia_db_km(d.eq.f_ghz, mm_h);
        double a = 1.0, b = 80.0;
        for (int i = 0; i < 60; ++i) {
            const double m = 0.5 * (a + b);
            (std::pow(80.0 / m, 4.0) * std::pow(10.0, -2.0 * gamma * m / 10.0) >= 1.0 ? a : b) = m;
        }
        MESSAGE("pioggia ", mm_h, " mm/h: ", gamma, " dB/km a una via, portata su 3 m² ", a, " km (asciutto 80)");
        CHECK(a < 80.0);
        CHECK(r.vede(posa, vel, bersaglio(a * 1000.0 - 500.0), pioggia, c).vede());
        CHECK_FALSE(r.vede(posa, vel, bersaglio(a * 1000.0 + 500.0), pioggia, c).vede());
        // più pioggia, meno portata
        if (mm_h >= 16.0) CHECK(a < 60.0);
    }
    // nel volo: a 1000 m sotto uno strato che piove, un caccia incontro a 70 km non fa un'eco; con lo stesso cielo senza pioggia sì
    const auto echi = [](double mm_h) {
        VoloProva v(DATI);
        StatoMeteo m;
        m.regime = "prova";
        m.vento_m_s = 0.0, m.getto_m_s = 0.0;
        m.pioggia_mm_h = mm_h;
        StratoNube n;
        n.base = 2500.0, n.cima = 4000.0, n.copertura = 1.0;
        m.strati.push_back(n);
        v.imposta_meteo(m);
        RegoleVolo rg = v.regole();
        rg.guasti_avionica = false;
        v.imposta_regole(rg);
        v.imposta_partenza(50.18, 9.60, 1500.0, 90.0);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
        v.prova_pannello("pul", 2);
        passi(v, 31.0);
        // fermo rispetto a noi in distanza: va via alla nostra velocità? No: in coda la portata si dimezza. Incontro, e lontano: 78 km, per dieci secondi
        v.aggiungi_aereo_prova(davanti(v, 78000.0, 1.0, 0.3, 7001, true), "F16", "", 3.0);
        int visti = 0;
        for (int i = 0; i < 60 * 8; ++i) {
            v.passo({}, DT);
            visti = std::max(visti, static_cast<int>(v.radar_bordo().tracce().size()));
        }
        MESSAGE("pioggia ", v.meteo().pioggia_mm_h, " mm/h nel meteo, ", v.meteo().pioggia_a(v.aereo().stato().x, v.aereo().stato().y), " mm/h sull'aereo: echi ", visti);
        return visti;
    };
    CHECK(echi(0.0) == 1);
    CHECK(echi(16.0) == 0);
}

TEST_CASE("radar D42: col cielo vero del calendario il radar scopre un aereo del traffico, lo mette nella lista aria e lo aggancia") {
    VoloProva v(DATI);
    v.imposta_sole(290, 11.0, 50.5, 10.0);   // un giorno d'ottobre alle undici: il cielo del calendario c'è
    RegoleVolo rg = v.regole();
    rg.guasti_avionica = false;
    v.imposta_regole(rg);
    v.imposta_partenza(50.18, 9.40, 8000.0, 270.0);
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, DT);
    v.prova_pannello("pul", 1);   // i sensori guardano il cielo solo se uno è acceso: in ГОТ, zitto
    passi(v, 2.0);
    // nessun aereo di prova: solo quelli del calendario. Il più vicino che vola veloce: ci si mette 75 km davanti a lui, di fronte, poco sotto
    const auto cielo0 = v.sorgenti_ir();
    REQUIRE(cielo0.size() >= 5);
    const SorgenteIR* lui = nullptr;
    double vicino = 1e12;
    for (const SorgenteIR& a : cielo0) {
        const double d = std::hypot(a.x - v.aereo().stato().x, a.y - v.aereo().stato().y), vel = std::hypot(a.vx, a.vy);
        if (vel > 150.0 && a.z > 6000.0 && d < vicino) vicino = d, lui = &a;
    }
    REQUIRE(lui);
    const int id = lui->id;
    const double vl = std::hypot(lui->vx, lui->vy), ex = lui->vx / vl, ey = lui->vy / vl;
    v.aereo_prova().inizia(lui->x + ex * 75000.0, lui->y + ey * 75000.0, lui->z - 300.0, std::fmod(std::atan2(-ex, -ey) / G + 360.0, 360.0), 236.0, 4650.0);
    v.passo(q, DT);
    v.prova_pannello("pul", 2);
    v.prova_radar(ModoRadar::snp, 1, 2);
    // A diecimila metri e 850 km/h il muso sta sei o sette gradi sopra l'orizzonte. Fino alla 0.80.1 il settore del radar era riferito all'aereo, non
    // all'orizzonte: con quattro barre copriva ±5,5° dall'asse, un aereo alla stessa quota restava sotto, e qui il centro della ricerca andava
    // abbassato a mano di 6° (senza, la traccia nasceva a 60 km col muso ancora basso e si perdeva a 55). Dalla 0.81 (D45, regola aria_aria_081) la
    // scansione è riferita all'orizzonte: il centro resta a zero, e l'aereo alla stessa quota sta nel settore. Per questo la riga che lo abbassava
    // è stata tolta dal nodo 81: con la scansione stabilizzata −6° vorrebbe dire guardare sei gradi sotto l'orizzonte
    MESSAGE("aerei del calendario nel cielo: ", cielo0.size(), "; l'aereo ", id, " a ", lui->z, " m, ", vl, " m/s");
    // il radar si scalda in 30 s, poi cerca: la traccia arriva, e sta nella lista aria come traccia del radar
    int numero = 0;
    double scoperto_a = 0.0;
    for (int i = 0; i < 60 * 90 && numero == 0; ++i) {
        v.passo({}, DT);
        for (const TracciaBordo& t : v.radar_bordo().tracce())
            if (t.vero == id && t.stato == StatoTraccia::insegue) numero = t.numero, scoperto_a = t.distanza_m;
    }
    REQUIRE(numero > 0);
    const auto cielo = v.sorgenti_ir();
    const auto vero = std::find_if(cielo.begin(), cielo.end(), [id](const SorgenteIR& a) { return a.id == id; });
    REQUIRE(vero != cielo.end());
    const auto& s = v.aereo().stato();
    const double dist = std::sqrt((vero->x - s.x) * (vero->x - s.x) + (vero->y - s.y) * (vero->y - s.y) + (vero->z - s.z) * (vero->z - s.z));
    MESSAGE("traccia ", numero, " a ", scoperto_a / 1000.0, " km (vero ", dist / 1000.0, " km), dopo ", v.radar_emesso_s(), " s d'emissione; tracce ed echi: ", v.radar_bordo().tracce().size());
    CHECK(std::abs(scoperto_a - dist) < 4000.0);   // la distanza dell'ultima battuta, col moto di un quadro
    // ogni traccia del radar è un aereo vero del cielo
    for (const TracciaBordo& t : v.radar_bordo().tracce()) CHECK(std::any_of(cielo.begin(), cielo.end(), [&t](const SorgenteIR& a) { return a.id == t.vero; }));
    const auto lista = v.lista_aria(VoloProva::ARIA_TUTTI);
    const auto voce = std::find_if(lista.begin(), lista.end(), [numero](const auto& a) { return a.numero == numero; });
    REQUIRE(voce != lista.end());
    CHECK(voce->radar);
    CHECK(voce->distanza == Distanza::misurata);
    // dalla lista, AGG: РНП sull'aereo del calendario
    ComandiBanco c0;
    v.premi_tasto_mfd_prova(0, VoloProva::MET, c0, VoloProva::RCS);
    REQUIRE(v.pagina(0) == VoloProva::VOZD);
    // ci si avvicina fin dentro la portata d'aggancio su 3 m² di fronte (40 km), e si sceglie la sua riga con SEL
    for (int i = 0; i < 60 * 90; ++i) {
        v.passo({}, DT);
        const TracciaBordo* t = nullptr;
        for (const TracciaBordo& x : v.radar_bordo().tracce())
            if (x.vero == id && x.stato == StatoTraccia::insegue) t = &x;
        if (t && t->distanza_m < 35000.0) break;
    }
    numero = 0;
    for (const TracciaBordo& x : v.radar_bordo().tracce())
        if (x.vero == id && x.stato == StatoTraccia::insegue) numero = x.numero;
    REQUIRE(numero > 0);
    const int righe = static_cast<int>(v.lista_aria(VoloProva::ARIA_TUTTI).size());
    for (int k = 0; k <= righe && v.aria_scelta() != numero; ++k) v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 7);
    MESSAGE("righe della lista aria: ", righe, "; scelta ", v.aria_scelta(), ", la traccia è la ", numero);
    REQUIRE(v.aria_scelta() == numero);
    v.premi_tasto_mfd_prova(0, VoloProva::VOZD, c0, 8);
    passi(v, 2.5);
    REQUIRE(v.radar_bordo().agganciata());
    CHECK(v.radar_bordo().agganciata()->vero == id);
    CHECK(v.agganciati_dal_radar().count(id) == 1);
    MESSAGE("agganciato a ", v.radar_bordo().agganciata()->distanza_m / 1000.0, " km");
}

TEST_CASE("radar D42: una traccia del radar si aggancia dal cursore dell'HUD, senza modo vicino") {
    VoloProva v(DATI);
    in_volo(v, 2);
    v.prova_radar(ModoRadar::snp, 1, 2);
    v.aggiungi_aereo_prova(davanti(v, 20000.0, 3.0, 1.0, 7003), "F16", "", 5.0);
    v.aggiungi_aereo_prova(davanti(v, 26000.0, -4.0, 2.0, 7004), "F16", "", 5.0);
    passi(v, 31.0 + 14.0);
    REQUIRE(v.radar_bordo_emette());
    REQUIRE(v.modo_hud() == VoloProva::ModoHud::att_voz);
    REQUIRE(v.cursore_attivo());
    const TracciaBordo* scelta = nullptr;
    for (const TracciaBordo& t : v.radar_bordo().tracce())
        if (t.vero == 7003 && t.stato == StatoTraccia::insegue) scelta = &t;
    REQUIRE(scelta);
    const int numero = scelta->numero;
    CHECK(numero > 5000);
    // lontano dalle tracce il cursore non ha niente sotto, e AGGANCIO non aggancia
    v.prova_cursore(-9.0, -6.0);
    v.passo({}, DT);
    CHECK(v.voce_cursore() <= 0);
    premi(v, &ComandiBanco::aggancio);
    passi(v, 2.0);
    CHECK_FALSE(v.radar_bordo().agganciata());
    // il cursore sulla traccia: la voce sotto il cursore è la sua
    const auto c = v.aereo().verso_corpo(scelta->dir);
    v.prova_cursore(std::atan2(c[1], c[0]) / G, std::asin(std::clamp(-c[2], -1.0, 1.0)) / G);
    v.passo({}, DT);
    CHECK(v.voce_cursore() == numero);
    premi(v, &ComandiBanco::aggancio);
    passi(v, 2.0);
    REQUIRE(v.radar_bordo().agganciata());
    CHECK(v.radar_bordo().agganciata()->vero == 7003);
    CHECK(v.aria_scelta() == v.radar_bordo().agganciata()->numero);
    CHECK(nel_registro(v, "RADAR: AGGANCIATO · РНП"));
    const Designato des = v.designato_aria();
    REQUIRE(des.valido);
    CHECK(des.da == Sorgente::radar);
    // AGGANCIO di nuovo lascia
    premi(v, &ComandiBanco::aggancio);
    CHECK_FALSE(v.radar_bordo().agganciata());
}

TEST_CASE("radar D42: il debriefing scrive gli agganciati, gli avvisatori dei nostri e il segnale di PERICOLO, con i loro eventi") {
    VoloProva v(DATI);
    v.imposta_sole(290, 11.0, 50.5, 10.0);
    in_volo(v, 2);
    Missione mi(DatiMissione::carica(DATI + "/missioni/porta_aperta.toml", v.terreno()));
    const auto avanti = [&](double secondi, const ComandiBanco& c = {}) {
        for (int i = 0; i < static_cast<int>(std::lround(secondi * 60.0)); ++i) {
            v.passo(c, DT);
            mi.passo(v, DT);
        }
    };
    const auto ha = [&](const std::string& t) { return std::any_of(mi.eventi().begin(), mi.eventi().end(), [&t](const auto& e) { return e.testo.find(t) != std::string::npos; }); };
    const auto riga = [&](const std::string& t) {
        const auto o = mi.osservazioni();
        return std::any_of(o.begin(), o.end(), [&t](const std::string& r) { return r.find(t) != std::string::npos; });
    };
    // prima di accendere: niente righe
    avanti(1.0);
    CHECK_FALSE(riga("Radar acceso"));
    CHECK_FALSE(riga("PERICOLO"));
    // un MiG-23 dei nostri di Köthen nel settore: il suo avvisatore sente
    v.aggiungi_aereo_prova(davanti(v, 30000.0, 8.0, 0.0, 7001, true), "MIG23", "KOETHEN", 6.0);
    avanti(45.0);
    REQUIRE(v.avvisatori_amici().count(7001) == 1);
    CHECK(ha("Radar di bordo: emette"));
    CHECK_FALSE(ha("Radar di bordo: aggancio"));
    CHECK(riga("Avvisatori dei nostri: 1."));
    CHECK_FALSE(riga("Agganciati:"));
    // un F-16 agganciato in ОПТ
    v.togli_aerei_prova();
    v.aggiungi_aereo_prova(davanti(v, 25000.0, 0.0, 0.0, 7002, true), "F16", "", 5.0);
    ComandiBanco k;
    k.modo_vicino = true;
    avanti(DT, k), avanti(DT, k);
    v.prova_cursore(0.0, 0.0);
    k = {};
    k.aggancio = true;
    avanti(DT, k);
    avanti(4.0);
    REQUIRE(v.radar_bordo().agganciata());
    CHECK(ha("Radar di bordo: aggancio"));
    const int secondi = static_cast<int>(v.radar_aggancio_s() + 0.5);
    CHECK(secondi >= 2);
    CHECK(riga("Agganciati: 1, per " + std::to_string(secondi) + " s."));
    CHECK(riga("Avvisatori dei nostri: 1."));
    // il PERICOLO dell'IFF
    CHECK_FALSE(ha("IFF: segnale di PERICOLO"));
    v.iff_prova(1, 033);
    v.prova_pannello("iff_pericolo", 1);
    avanti(3.0);
    CHECK(v.iff_pericolo());
    CHECK(ha("IFF: segnale di PERICOLO"));
    CHECK(riga("IFF: segnale di PERICOLO per " + std::to_string(static_cast<int>(v.iff_pericolo_s() + 0.5)) + " s. A est sanno che c'era un aereo."));
    CHECK(v.prove().ha_chiave("est_iff:pericolo"));
    // un evento solo per ognuno
    const auto conta = [&](const std::string& t) { return std::count_if(mi.eventi().begin(), mi.eventi().end(), [&t](const auto& e) { return e.testo.find(t) != std::string::npos; }); };
    CHECK(conta("Radar di bordo: emette") == 1);
    CHECK(conta("Radar di bordo: aggancio") == 1);
    CHECK(conta("IFF: segnale di PERICOLO") == 1);
}

TEST_CASE("radar D42: un nastro col radar acceso si registra e, rigiocato dal file, è fedele: stessa impronta, stessa emissione") {
    // «Porta aperta» col pilota di prova; dopo dieci secondi si va alla console destra, due clic sul PUL (ГОТ, ИЗЛ) e si torna davanti
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    const PuntoTela pul = punto_comando(m.volo().cockpit(), "console_d", "radar_pannello", "pul");
    PilotaProva pilota;
    constexpr int PASSI = 60 * 110;
    double emesso_a_meta = 0.0;
    for (int i = 0; i < PASSI && m.fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco c = pilota.comandi(m.volo());
        if (i == 600) c.vista = "console_d";
        if (i == 620 || i == 640) c.clic = {ClicSchermo::Tipo::sinistro, pul.x, pul.y};
        if (i == 660) c.vista = "frontale";
        m.passo(c, DT);
        if (i == 700) CHECK(m.volo().pul() == 2);
        if (i == PASSI / 2) emesso_a_meta = m.volo().radar_emesso_s();
    }
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    const double emesso = m.volo().radar_emesso_s();
    MESSAGE("radar in emissione per ", emesso, " s su ", PASSI / 60, " s di volo (a metà: ", emesso_a_meta, " s); tracce: ", m.volo().radar_bordo().tracce().size());
    REQUIRE(emesso > 30.0);
    CHECK(m.volo().radar_bordo_emette());
    RegistroComandi n = m.registro();
    n.testa.impronta_finale = m.impronta();
    // dal file, come lo legge il gioco
    const RegistroComandi letto = RegistroComandi::da_byte(n.in_byte());
    CHECK(letto.testa.versione == PRIZRAK_VERSIONE);
    ScenaReplay r(DATI, letto);
    r.completa();
    CHECK_FALSE(r.divergenza());
    CHECK_FALSE(r.dati_diversi());
    r.salta(r.durata());
    r.completa();
    CHECK_FALSE(r.divergenza());
    CHECK(r.impronta() == n.testa.impronta_finale);
    CHECK(r.dal_vivo().volo().pul() == 2);
    CHECK(r.dal_vivo().volo().radar_emesso_s() == emesso);
    CHECK(r.dal_vivo().volo().radar_bordo().impronta() == m.volo().radar_bordo().impronta());
    // e il radar acceso è nell'impronta: lo stesso volo senza i clic non dà la stessa
    ScenaMissione m2(DATI, DATI + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m2.opzioni_gioco().regole);
    m2.passo(invio(), DT);
    PilotaProva pilota2;
    for (int i = 0; i < PASSI && m2.fase() == ScenaMissione::Fase::volo; ++i) m2.passo(pilota2.comandi(m2.volo()), DT);
    CHECK(m2.volo().radar_emesso_s() == 0.0);
    MESSAGE("impronta col radar ", m.impronta(), ", senza ", m2.impronta(), std::string(m.impronta() == m2.impronta() ? ": uguali (il radar non entra nell'impronta del volo)" : ": diverse"));
}
