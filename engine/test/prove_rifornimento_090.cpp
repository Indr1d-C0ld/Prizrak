// Nodo 90, prima metà (regola rifornimento_090; docs/11): la sonda del Prizrak (tempi, idraulica, limiti, resistenza, firma), i serbatoi che
// si riempiono alla stessa frazione col tetto della capacità (e la chiusura del difetto di docs/11 §2.1), la cisterna di Brand nel calendario
// con la zona riservata, l'urto per volumi vicino alla cisterna e le esclusioni del §6.3, il bit 61 del nastro, la scheda degli ordini senza
// puntini (D74). Il cestello, il contatto, es16 e il pilota che si aggancia sono della correzione 0.90.1 (il nodo è diviso: docs/11 §9).

#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <numbers>
#include <sstream>
#include <string>

#include "doctest.h"
#include "grafica/tela.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "nucleo/volo.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "sistemi.hpp"
#include "sonda.hpp"
#include "tavolo.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
const Terreno& terreno() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}
Aereo aereo_con(double carburante) {
    Aereo a(DatiAereo::carica(DATI + "/aerei/prizrak/aereo.toml"), LeggiVolo::carica(DATI + "/aerei/prizrak/comandi_volo.toml"));
    a.inizia(0.0, 0.0, 4000.0, 0.0, 180.0, carburante);
    return a;
}
constexpr double CAP[5] = {800, 2300, 2400, 2000, 1800};
// il calendario del 17 ottobre col rifornimento delle 11:00 (o senza)
CalendarioAereo calendario(bool rifornimento, double ora_s = 11.0 * 3600.0) {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    EventiCalendario e;
    e.rifornimento = rifornimento, e.rif_ora_s = ora_s;
    c.eventi(e);
    c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    return c;
}
}  // namespace

TEST_CASE("0.90: la sonda esce in 5 s (sportello prima) e rientra in 7; con un impianto idraulico a metà velocità, senza nessuno resta dov'è") {
    Sonda s;
    s.leva(true);
    int passi = 0;
    while (!s.fuori() && passi < 60 * 20) s.passo(DT, 2, 500.0, true), ++passi;
    CHECK(passi == doctest::Approx(300).epsilon(0.01));
    CHECK(s.sportello() == 1.0);
    CHECK(s.cda_m2() == doctest::Approx(0.05));
    s.leva(false);
    passi = 0;
    while (s.aperta() && passi < 60 * 20) s.passo(DT, 2, 500.0, true), ++passi;
    CHECK(passi == doctest::Approx(420).epsilon(0.01));
    CHECK(s.cda_m2() == 0.0);
    // un impianto solo: il doppio del tempo
    Sonda m;
    m.leva(true);
    passi = 0;
    while (!m.fuori() && passi < 60 * 20) m.passo(DT, 1, 500.0, true), ++passi;
    CHECK(passi == doctest::Approx(600).epsilon(0.01));
    // nessuno, o senza corrente: ferma
    Sonda f;
    f.leva(true);
    for (int i = 0; i < 600; ++i) f.passo(DT, 0, 500.0, true);
    CHECK_FALSE(f.aperta());
    for (int i = 0; i < 600; ++i) f.passo(DT, 2, 500.0, false);
    CHECK_FALSE(f.aperta());
    // bloccata dall'usura: la leva si muove, la sonda no
    Sonda b;
    b.azzera(true);
    b.leva(true);
    for (int i = 0; i < 600; ++i) b.passo(DT, 2, 500.0, true);
    CHECK_FALSE(b.aperta());
}

TEST_CASE("0.90: oltre 700 km/h l'avviso; oltre 800 lo sportello aperto si deforma e non si chiude più") {
    Sonda s;
    s.leva(true);
    for (int i = 0; i < 400; ++i) s.passo(DT, 2, 650.0, true);
    CHECK_FALSE(s.troppo_veloci());
    s.fatti().clear();
    s.passo(DT, 2, 720.0, true);
    CHECK(s.troppo_veloci());
    REQUIRE(s.fatti().size() == 1u);
    CHECK(s.fatti()[0] == "SONDA: TROPPO VELOCI");
    s.passo(DT, 2, 810.0, true);
    CHECK(s.deformato());
    s.leva(false);
    for (int i = 0; i < 1200; ++i) s.passo(DT, 2, 500.0, true);
    CHECK(s.braccio() == 0.0);    // la sonda rientra
    CHECK(s.sportello() == 1.0);  // lo sportello no: la firma resta alta fino a terra
    CHECK(s.aperta());
}

TEST_CASE("0.90: il riempimento porta i serbatoi alla stessa frazione, col tetto; il baricentro resta fermo in AUT; in MAN prima il più vuoto") {
    Aereo a = aereo_con(4000.0);
    SistemiAereo s;
    s.azzera(a);
    s.riempimento_090(true);
    const double m0 = a.massa();
    CHECK(s.rifornisci(a, 3000.0) == doctest::Approx(3000.0));
    CHECK(a.carburante() == doctest::Approx(7000.0));
    for (int i = 0; i < 5; ++i) CHECK(s.serbatoio_kg(i) / CAP[i] == doctest::Approx(7000.0 / 9300.0));
    CHECK(s.dx_baricentro() == 0.0);
    a.passo(ComandiVolo{}, DT);
    CHECK(a.massa() - m0 == doctest::Approx(3000.0).epsilon(0.001));   // meno il poco bruciato in un passo
    // il tetto: 9300 kg; quel che non entra resta alla cisterna
    CHECK(s.rifornisci(a, 5000.0) == doctest::Approx(2300.0));
    CHECK(a.carburante() == doctest::Approx(9300.0));
    for (int i = 0; i < 5; ++i) CHECK(s.serbatoio_kg(i) == doctest::Approx(CAP[i]));
    CHECK(s.spazio_serbatoi() == doctest::Approx(0.0).epsilon(1e-9));
    // prima i più vuoti in proporzione: in MAN si vuota T0 per primo, e il riempimento lo riporta su per primo
    Aereo b = aereo_con(6000.0);
    SistemiAereo t;
    t.azzera(b);
    t.riempimento_090(true);
    t.sequenza_manuale(true);
    b.perdi_carburante(700.0);
    t.passo(b, DT);
    CHECK(t.serbatoio_kg(0) == 0.0);                  // in MAN si vuota T0 per primo
    CHECK(t.serbatoio_kg(1) < CAP[1] * 6000.0 / 9300.0);
    t.rifornisci(b, 500.0);
    const double f0 = t.serbatoio_kg(0) / CAP[0];
    CHECK(f0 > 0.0);                                  // e il riempimento lo riporta su per primo
    for (int i = 1; i < 5; ++i) CHECK(t.serbatoio_kg(i) / CAP[i] >= f0 - 1e-9);
    CHECK(t.serbatoio_kg(4) == doctest::Approx(CAP[4] * 6000.0 / 9300.0));   // i più pieni non li tocca
}

TEST_CASE("0.90: il difetto di docs/11 §2.1 chiuso a regola accesa; a regola spenta resta com'era") {
    for (const bool regola : {false, true}) {
        Aereo a = aereo_con(9000.0);
        SistemiAereo s;
        s.azzera(a);
        s.riempimento_090(regola);
        a.riprendi_carburante(1000.0);   // un carburante che sale senza passare dal riempimento
        s.passo(a, DT);
        double tot = 0.0, oltre = 0.0;
        for (int i = 0; i < 5; ++i) tot += s.serbatoio_kg(i), oltre = std::max(oltre, s.serbatoio_kg(i) - CAP[i]);
        CAPTURE(regola);
        if (regola) {
            CHECK(oltre <= 1e-9);                                // nessun serbatoio oltre la capacità
            CHECK(tot == doctest::Approx(9300.0));
            CHECK(a.carburante() == doctest::Approx(9300.0));    // quel che non entra non c'è
        } else {
            CHECK(oltre > 0.0);                                  // il difetto di sempre: i serbatoi pieni vanno oltre
            CHECK(a.carburante() == doctest::Approx(10000.0));
        }
    }
}

TEST_CASE("0.90: «sonda_fuori» è in fondo alla firma; di fronte in banda X vale ×7, in VHF ×1,2; da sotto e da dietro niente") {
    const FirmaRadar f = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    const int k = f.indice_configurazione("sonda_fuori");
    REQUIRE(k >= 0);
    CHECK(k == f.indice_configurazione("porta_laterale") + 1);   // gli indici di prima non cambiano
    const unsigned c = 1u << k;
    const double x0 = f.sigma(10.0, 0.0, 0.0, 0), x1 = f.sigma(10.0, 0.0, 0.0, c);
    CHECK(x1 / x0 == doctest::Approx(1.0 + 0.2 / x0).epsilon(0.05));
    CHECK(x1 / x0 > 6.5);
    CHECK(f.sigma(0.15, 0.0, 0.0, c) / f.sigma(0.15, 0.0, 0.0, 0) == doctest::Approx(1.2).epsilon(0.05));
    CHECK(f.sigma(10.0, 0.0, -40.0, c) == f.sigma(10.0, 0.0, -40.0, 0));
    CHECK(f.sigma(10.0, 150.0, 0.0, c) == f.sigma(10.0, 150.0, 0.0, 0));
    // la distanza di scoperta va con la radice quarta della σ (equazione del radar): di fronte, in banda X, si allunga di 7^¼ ≈ 1,6 volte;
    // le righe della tabella di scoperta del nodo 87 contro un radar di fronte si accorciano di tanto (STIMA sull'equazione, non volato)
    CHECK(std::pow(x1 / x0, 0.25) == doctest::Approx(1.65).epsilon(0.03));
}

TEST_CASE("0.90: la sonda nel volo: la leva e il tasto, la firma accesa già a sportello aperto, la resistenza solo fuori; regola spenta, niente") {
    for (const bool regola : {true, false}) {
        CAPTURE(regola);
        VoloProva v(DATI);
        RegoleVolo r;
        r.rifornimento_090 = regola;
        v.imposta_regole(r);
        v.alla_velocita(520.0);
        ComandiBanco c;
        c.sonda = true;
        v.passo(c, DT);
        for (int i = 0; i < 60; ++i) v.passo({}, DT);
        if (!regola) {
            CHECK_FALSE(v.sonda().aperta());
            continue;
        }
        CHECK(v.sonda().voluta());
        CHECK(v.sonda().aperta());
        CHECK(v.sonda().braccio() == 0.0);   // dopo un secondo lo sportello si apre ancora
        const int k = v.firma_prova().indice_configurazione("sonda_fuori");
        REQUIRE(k >= 0);
        CHECK((v.bersaglio().configurazioni & (1u << k)) != 0u);
        for (int i = 0; i < 300; ++i) v.passo({}, DT);
        CHECK(v.sonda().fuori());
        bool detto = false;
        for (const auto& q : v.registro()) detto = detto || q.testo == "SONDA: FUORI";
        CHECK(detto);
        // di nuovo il tasto: dentro, e la firma torna quella di prima
        v.passo(c, DT);
        for (int i = 0; i < 7 * 60 + 10; ++i) v.passo({}, DT);
        CHECK_FALSE(v.sonda().aperta());
        CHECK((v.bersaglio().configurazioni & (1u << k)) == 0u);
    }
}

TEST_CASE("0.90: il bit 61 del nastro è la leva della sonda; un passo senza la leva è scritto come prima") {
    RegistroComandi r;
    r.testa.versione = "0.90.0";
    r.testa.missione = "porta_aperta";
    ComandiBanco a, b;
    b.sonda = true;
    r.aggiungi(a, {});
    r.aggiungi(b, {});
    r.aggiungi(a, {});
    const RegistroComandi l = RegistroComandi::da_byte(r.in_byte());
    REQUIRE(l.passi() == 3u);
    CHECK_FALSE(l.al_passo(0).sonda);
    CHECK(l.al_passo(1).sonda);
    CHECK_FALSE(l.al_passo(2).sonda);
    CHECK(l.cambi() == 3u);
}

TEST_CASE("0.90: la cisterna vola solo col foglio del rifornimento; il calendario di tutti gli altri voli resta identico fuori dalla zona riservata") {
    const CalendarioAereo senza = calendario(false), con = calendario(true);
    CHECK(senza.cisterna().coda < 0);
    CHECK(senza.indice_cisterna() < 0);
    const int ic = con.indice_cisterna();
    REQUIRE(ic >= 0);
    const auto& d = con.dati_rifornimento();
    // gli stessi voli, nello stesso ordine, più la cisterna
    REQUIRE(con.voli().size() == senza.voli().size() + 1);
    std::size_t j = 0;
    int toccati = 0, punti_toccati = 0;
    for (std::size_t i = 0; i < con.voli().size(); ++i) {
        if (static_cast<int>(i) == ic) continue;
        const VoloCalendario& a = senza.voli()[j++];
        const VoloCalendario& b = con.voli()[i];
        REQUIRE(a.nominativo == b.nominativo);
        CHECK(a.t_partenza == b.t_partenza);
        CHECK(a.t_arrivo == b.t_arrivo);
        REQUIRE(a.punti.size() == b.punti.size());
        bool tocca = false;
        for (std::size_t k = 0; k < a.punti.size(); ++k) {
            CHECK(a.punti[k].t == b.punti[k].t);
            CHECK(a.punti[k].x == b.punti[k].x);
            CHECK(a.punti[k].y == b.punti[k].y);
            if (a.punti[k].z != b.punti[k].z) {
                // si cambia solo la quota, solo ai militari, e solo per non stare nella fascia riservata
                CHECK(b.genere == GenereVolo::militare);
                CHECK((b.punti[k].z > d.riserva_alta_m || b.punti[k].z < d.riserva_bassa_m));
                tocca = true, ++punti_toccati;
            }
        }
        toccati += tocca;
    }
    CHECK(toccati == con.cisterna().spostati);
    MESSAGE("voli spostati dalla zona riservata: " << toccati << " (" << punti_toccati << " punti)");
    // nessun volo, oltre la cisterna, dentro la zona riservata nella sua ora (campionato ogni 10 s)
    int dentro = 0, civili_sotto = 0;
    for (std::size_t i = 0; i < con.voli().size(); ++i) {
        if (static_cast<int>(i) == ic) continue;
        const VoloCalendario& v = con.voli()[i];
        for (double t = con.cisterna().riserva0; t <= con.cisterna().riserva1; t += 10.0) {
            if (!v.attivo(t)) continue;
            const PosaVolo p = v.posa(t);
            if (p.a_terra) continue;
            if (con.nella_riserva(p.x, p.y, p.z, t)) ++dentro;
            if (v.genere != GenereVolo::militare && p.x >= d.x0 && p.x <= d.x1 && p.y >= d.y0 && p.y <= d.y1 && p.z < d.riserva_alta_m) ++civili_sotto;
        }
    }
    CHECK(dentro == 0);
    CHECK(civili_sotto == 0);   // i civili non ci passano sotto i 6000 m (docs/11 §4.4): verificato sui dati
}

TEST_CASE("0.90: la cisterna arriva al circuito all'ora dell'incontro, alla quota e alla velocità del foglio, e lo gira dentro la zona per la finestra") {
    const CalendarioAereo c = calendario(true);
    const int ic = c.indice_cisterna();
    REQUIRE(ic >= 0);
    const VoloCalendario& v = c.voli()[static_cast<std::size_t>(ic)];
    const auto& d = c.dati_rifornimento();
    CHECK(v.nominativo == d.nominativo);
    CHECK(c.tipi()[static_cast<std::size_t>(v.tipo)].id == "SU24M_UPAZ");
    CHECK(v.patto);
    CHECK(v.radio.empty());   // silenzio radio
    CHECK(c.cisterna().incontro == 11.0 * 3600.0);
    CHECK(c.cisterna().quota_m == 4000.0);
    // 550 km/h indicati a 4000 m: circa 673 km/h veri
    CHECK(c.cisterna().tas_ms * 3.6 == doctest::Approx(673.0).epsilon(0.01));
    const double t0 = c.cisterna().incontro, t1 = t0 + d.finestra_s;
    for (double t = t0; t <= t1; t += 5.0) {
        const PosaVolo p = v.posa(t);
        CHECK(p.z == doctest::Approx(4000.0));
        CHECK(p.x >= d.x0);
        CHECK(p.x <= d.x1);
        CHECK(p.y >= d.y0);
        CHECK(p.y <= d.y1);
    }
    // all'incontro va verso nord sul tratto est
    const PosaVolo p = v.posa(t0 + 30.0);
    CHECK(std::abs(std::remainder(p.prua, 360.0)) < 3.0);
    // dopo la finestra rientra verso Brand, ed esce dal teatro a est
    CHECK(v.t_arrivo > t1);
    CHECK(v.posa(v.t_arrivo - 1.0).x > d.x1 + 50000.0);
    // il limite del teatro (12,45° E) resta a più di 10 km dal circuito anche in virata
    double lx = 0.0, ly = 0.0;
    terreno().metri(51.05, 12.45, lx, ly);
    for (double t = t0; t <= t1; t += 2.0) CHECK(v.posa(t).x < lx - 10000.0);
}

TEST_CASE("0.90: l'urto per volumi: accanto in formazione stretta, ala a un metro dall'ala, il cilindro di prima ti schiantava, i volumi no") {
    const CalendarioAereo c = calendario(true);
    const VoloCalendario& w = c.voli()[static_cast<std::size_t>(c.indice_cisterna())];
    const PosaVolo p = w.posa(c.cisterna().incontro + 60.0);
    VoloProva v(DATI);
    const double pr = p.prua * std::numbers::pi / 180.0, dx = std::cos(pr), dy = -std::sin(pr), ax = std::sin(pr), ay = std::cos(pr);
    // il baricentro del Prizrak: 15 m a destra della cisterna, alla sua quota (le ali: 7 + 7 m)
    const auto qui = [&](double avanti, double destra, double su) { return std::array<double, 3>{p.x + ax * avanti + dx * destra, p.y + ay * avanti + dy * destra, p.z + 1.6 + su}; };
    CHECK_FALSE(v.urto_cisterna_in(qui(0.0, 15.0, 0.0), p.prua, 0.0, 0.0, p));
    CHECK(15.0 < c.tipi()[static_cast<std::size_t>(w.tipo)].apertura_m / 2.0 + 7.0);   // il cilindro sì: 15,8 m
    // dentro la fusoliera, o la punta d'ala sull'ala: sì
    CHECK(v.urto_cisterna_in(qui(0.0, 0.0, 0.0), p.prua, 0.0, 0.0, p));
    CHECK(v.urto_cisterna_in(qui(3.0, 13.0, 0.6), p.prua, 0.0, 0.0, p));
    // troppo avanti e troppo alto sopra la coda: la deriva
    CHECK(v.urto_cisterna_in(qui(-16.0, 0.0, 3.5), p.prua, 0.0, 0.0, p));
    // dietro e sotto, dove si sta per il contatto (sonda 11,9 m avanti al baricentro, tubo di 28 m): niente
    CHECK_FALSE(v.urto_cisterna_in(qui(-41.0, 1.5, -8.5), p.prua, 0.0, 0.0, p));
    CHECK_FALSE(v.urto_cisterna_in(qui(-27.0, 1.5, -6.0), p.prua, 0.0, 0.0, p));
}

TEST_CASE("0.90: in volo accanto alla cisterna: niente schianto col cilindro, niente «Vicino», nessuno ti vede e lo riferisce; regola spenta, il cilindro") {
    for (const bool regola : {true, false}) {
        CAPTURE(regola);
        const double ora = 11.0 * 3600.0, t = ora + 120.0;
        const CalendarioAereo c = calendario(true);
        const VoloCalendario& w = c.voli()[static_cast<std::size_t>(c.indice_cisterna())];
        const PosaVolo p = w.posa(t);
        const double pr = p.prua * std::numbers::pi / 180.0;
        // 15 m a destra, alla sua quota, stessa prua e stessa velocità vera
        const double x = p.x + std::cos(pr) * 15.0, y = p.y - std::sin(pr) * 15.0;
        double lat = 0.0, lon = 0.0;
        terreno().gradi(x, y, lat, lon);
        VoloProva v(DATI);
        RegoleVolo r;
        r.caccia = false;
        r.rifornimento_090 = regola;
        v.imposta_regole(r);
        v.imposta_ora(t);
        v.imposta_rifornimento(true, ora);
        v.imposta_partenza(lat, lon, p.z + 1.6 - terreno().quota(x, y), p.prua);
        v.imposta_sole(290, t / 3600.0, lat, lon);
        v.alla_velocita(p.velocita * 3.6);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
        for (int i = 0; i < 60; ++i) v.passo({}, DT);
        if (!regola) {
            // senza la regola la cisterna non c'è proprio: il calendario è quello della 0.89.1
            CHECK(v.volo_cisterna() < 0);
            continue;
        }
        REQUIRE(v.volo_cisterna() >= 0);
        CHECK_FALSE(v.schiantato());
        // PRIZRAK_FOTO_090=cartella: la cisterna accanto, dalla cabina (vista di fianco a sinistra) e da fuori, con la sonda fuori
        if (const char* foto = std::getenv("PRIZRAK_FOTO_090")) {
            ComandiBanco sonda;
            sonda.sonda = true;
            v.passo(sonda, DT);
            for (int i = 0; i < 330; ++i) v.passo({}, DT);
            const auto scatta = [&](const std::string& vista, int volte, const std::string& nome) {
                ComandiBanco c;
                c.vista = vista;
                v.passo(c, DT);
                for (int k = 1; k < volte; ++k) v.passo(c, DT);
                Tela t;
                v.disegna(t, 1.0, {});
                t.salva_bmp(std::string(foto) + "/" + nome + ".bmp", v.palette());
            };
            scatta("frontale", 1, "cabina_frontale");
            scatta("fianco_d", 1, "cabina_cisterna_a_destra");
            for (int k = 1; k <= 5; ++k) scatta("esterna", 1, "esterna_" + std::to_string(k));
        }
        for (const auto& f : v.fatti_cielo()) {
            CHECK_FALSE(f.testo.find(w.nominativo) != std::string::npos);
        }
        for (const auto& a : v.avvistamenti()) CHECK(a.chi != w.nominativo);
    }
}

TEST_CASE("0.90: «Porta aperta» non dichiara rifornimento: il volo è quello di prima bit per bit a regola accesa e spenta") {
    // il pilota di prova su «Porta aperta» per 3 minuti, con la regola accesa e spenta: stessa impronta a ogni secondo
    std::vector<std::uint64_t> imp[2];
    for (int k = 0; k < 2; ++k) {
        ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
        m.opzioni_gioco().regole.rifornimento_090 = k == 0;
        ComandiBanco invio;
        invio.conferma = true;
        m.passo(invio, DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        PilotaProva pilota;
        for (int i = 0; i < 60 * 180; ++i) {
            m.passo(pilota.comandi(m.volo(), m.missione()), DT);
            if (i % 60 == 0) imp[k].push_back(m.volo().impronta());
        }
        CHECK_FALSE(m.volo().rifornimento_dichiarato());
    }
    CHECK(imp[0] == imp[1]);
}

TEST_CASE("0.90 (D74): sulle righe degli ordini non offerti non resta inchiostro del sommario fuori dalla riga rossa del perché") {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prove_090_scheda";
    std::filesystem::remove_all(p);
    std::filesystem::create_directories(p / "missioni");
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.salva_replay_in(p.string());
    m.apri_scelta();
    m.imposta_stato({});
    REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
    Tela t;
    m.disegna(t, 1.0, {});
    int righe = 0;
    for (int i = 0; i < std::min(static_cast<int>(m.ordini().size()), ScenaMissione::RIGHE_PAGINA_ORDINI); ++i) {
        if (m.ordine_offerto(i)) continue;
        const Rettangolo q = m.riga_ordine(i);
        if (q.h >= 50) continue;
        ++righe;
        // il sommario si scrive in grafite: sulla riga non offerta, dalla riga del perché in giù, di grafite non ce n'è
        int grafite = 0;
        for (int y = q.y + 18; y < q.y + q.h - 2; ++y)
            for (int x = q.x + 1; x < q.x + q.w - 1; ++x) grafite += t.at(x, y) == tinta::GRAFITE;
        CAPTURE(m.ordini()[static_cast<std::size_t>(i)].nome);
        CHECK(grafite == 0);
        // e il rosso del perché sta nella sua striscia, da y+18 a y+30
        int rosso_fuori = 0;
        for (int y = q.y + 31; y < q.y + q.h - 2; ++y)
            for (int x = q.x + 1; x < q.x + q.w - 1; ++x) rosso_fuori += t.at(x, y) == tinta::MATITA_ROSSA;
        CHECK(rosso_fuori == 0);
    }
    CHECK(righe > 0);
}

TEST_CASE("0.90: il Prizrak nella cella della cisterna: per un radar NATO un'eco sola, quella della cisterna (docs/11 §2.3, Radar::chi_copre)") {
    // il TPS-43E della Wasserkuppe e la cisterna nel suo circuito; il Prizrak 30 m dietro e 8 m sotto, alla stessa velocità
    const DatiRadar d = DatiRadar::carica(DATI + "/radar/an_tps43e.toml");
    double rx = 0.0, ry = 0.0;
    terreno().metri(50.498, 9.938, rx, ry);
    Radar r(d, 1, rx, ry, terreno().quota(rx, ry)), solo(d, 1, rx, ry, terreno().quota(rx, ry));
    const FirmaRadar prizrak = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    const FirmaRadar cisterna = FirmaRadar::costante(20.0);
    double cx = 0.0, cy = 0.0;
    terreno().metri(51.0, 12.20, cx, cy);
    const double v = 187.0;
    for (int i = 0; i < 60 * 120; ++i) {
        const double t = i * DT;
        BersaglioRadar c;
        c.id = 2, c.x = cx, c.y = cy + v * t, c.z = 4000.0, c.vy = v, c.firma = &cisterna;
        BersaglioRadar p = c;
        p.id = 3, p.y -= 30.0, p.z -= 8.0, p.firma = &prizrak;
        r.passo(t, DT, {c, p}, prizrak, terreno(), 1986);
        solo.passo(t, DT, {p}, prizrak, terreno(), 1986);   // la controprova: da solo, di fianco, il Prizrak quel radar lo prende
    }
    CHECK(solo.traccia(3));
    MESSAGE("traccia della cisterna " << r.traccia(2) << ", del Prizrak " << r.traccia(3) << ", passaggi del Prizrak sotto l'eco della cisterna " << r.nascoste(3));
    CHECK(r.traccia(2));
    CHECK_FALSE(r.traccia(3));
    CHECK(r.nascoste(3) > 0);
}
