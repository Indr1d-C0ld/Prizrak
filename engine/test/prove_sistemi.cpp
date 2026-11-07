#include <algorithm>
#include <cmath>

#include "doctest.h"
#include "grafica/tela.hpp"
#include "nucleo/terreno.hpp"
#include "scena_missione.hpp"
#include "morse.hpp"
#include "scena_replay.hpp"

using namespace prizrak;

// I sistemi del Prizrak e i loro danni (nodo 10): due motori veri, spegnimento e riaccensione, fuoco ed estintore, idraulica, serbatoi, firma.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using K = SistemiAereo::Sistema;

struct Volo {
    VoloProva v{DATI};
    Volo(double metri = 3000.0) {
        v.imposta_partenza(50.53, 9.55, metri, 90.0);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
    }
    void avanti(double s) {
        for (int i = 0; i < static_cast<int>(s * 60.0); ++i) v.passo({}, DT);
    }
    void tasto(int t) {   // sull'MFD attivo: il destro, sulla pagina STAT
        ComandiBanco c;
        c.mfd_tasto = t;
        v.passo(c, DT);
    }
    void stato() {
        ComandiBanco c;
        c.pagina_stato = true;
        v.passo(c, DT);
        REQUIRE(v.pagina_mfd(1) == VoloProva::STAT);
    }
    bool nel_registro(const std::string& s) const {
        for (const auto& r : v.registro())
            if (r.testo.find(s) != std::string::npos) return true;
        return false;
    }
};
}  // namespace

TEST_CASE("sistemi: un motore spento: mezza spinta, l'imbardata la tiene il fly-by-wire, e il carburante cala meno") {
    Volo a, b;
    a.avanti(10.0);
    b.avanti(10.0);
    CHECK(a.v.impronta() == b.v.impronta());
    CHECK(a.v.aereo().spinta(0) == a.v.aereo().spinta(1));
    b.stato();
    a.v.passo({}, DT);
    const double prua0 = b.v.aereo().prua();
    const double carb_a = a.v.aereo().carburante(), carb_b = b.v.aereo().carburante();
    b.tasto(0);
    REQUIRE_FALSE(b.v.aereo().motore_acceso(0));
    CHECK(b.nel_registro("MOTORE 1 SPENTO"));
    CHECK(b.v.sistemi().ekran(b.v.aereo()) == "MOTORE 1 SPENTO");
    double beta_max = 0.0;
    for (int i = 0; i < 60 * 60; ++i) {
        b.v.passo({}, DT);
        a.v.passo({}, DT);
        beta_max = std::max(beta_max, std::abs(b.v.aereo().beta()));
    }
    const Aereo& ab = b.v.aereo();
    const Aereo& aa = a.v.aereo();
    // autorotazione, con una resistenza invece di una spinta
    CAPTURE(ab.giri(0));
    CHECK(ab.giri(0) > 0.15);
    CHECK(ab.giri(0) < 0.25);
    CHECK(ab.spinta(0) < 0.0);
    CHECK(ab.spinta(1) > 0.0);
    // l'aereo vola: rallenta rispetto all'altro, consuma di meno, e non gira da solo più di tanto
    CHECK(ab.velocita() < aa.velocita() - 5.0);
    CHECK(carb_b - ab.carburante() < 0.75 * (carb_a - aa.carburante()));
    CAPTURE(beta_max);
    CHECK(beta_max < 3.0);
    CAPTURE(ab.prua());
    CHECK(std::abs(std::remainder(ab.prua() - prua0, 360.0)) < 40.0);
    // la strumentazione lo mostra, ognuno il suo
    const StrumentiVolo s = b.v.strumenti();
    CHECK(s.motore_fermo[0]);
    CHECK_FALSE(s.motore_fermo[1]);
    CHECK(s.giri[0] < s.giri[1]);
    CHECK(s.temperatura_gas[0] < s.temperatura_gas[1]);
    CHECK(s.spia_attenzione);
    CHECK_FALSE(b.v.sistemi().grave(ab));   // un motore solo non è ancora un'emergenza; la spia può accendersi per l'SPO-15
}

TEST_CASE("sistemi: la riaccensione: 15 s, sopra 350 km/h e sotto 10 km") {
    Volo a;
    a.stato();
    a.tasto(1);
    REQUIRE_FALSE(a.v.aereo().motore_acceso(1));
    a.avanti(2.0);
    // il secondo tocco prova a riaccendere: non subito
    a.tasto(1);
    CHECK(a.v.sistemi().motore(1).riaccensione_s > 14.0);
    CHECK(a.nel_registro("RIACCENSIONE IN CORSO"));
    CHECK_FALSE(a.v.aereo().motore_acceso(1));
    a.avanti(10.0);
    CHECK_FALSE(a.v.aereo().motore_acceso(1));
    a.tasto(1);   // mentre ci prova, il tasto non fa niente
    a.avanti(6.0);
    const bool riuscita = a.v.aereo().motore_acceso(1);
    CHECK((riuscita ? a.nel_registro("MOTORE 2 RIACCESO") : a.nel_registro("RIACCENSIONE FALLITA")));
    if (riuscita) {
        const double g = a.v.aereo().giri(1);
        a.avanti(15.0);
        CHECK(a.v.aereo().giri(1) > g);
        CHECK(a.v.aereo().spinta(1) > 0.0);
    }
    // su cento prove, circa l'80% riesce: dal contatore, sempre le stesse
    int riuscite = 0;
    {
        Aereo copia = a.v.aereo();
        SistemiAereo s;
        s.azzera(copia);
        for (int i = 0; i < 100; ++i) {
            copia.motore_acceso(0, false);
            s.interruttore_motore(0, copia);
            for (int k = 0; k < 16 * 60 && !copia.motore_acceso(0); ++k) {
                s.passo(copia, DT);
                if (s.motore(0).riaccensione_s < 0.0) break;
            }
            riuscite += copia.motore_acceso(0) ? 1 : 0;
        }
    }
    CAPTURE(riuscite);
    CHECK(riuscite > 65);
    CHECK(riuscite < 95);
    // troppo lenti, o troppo alti: si rifiuta
    Volo alti(9500.0);
    alti.stato();
    alti.tasto(0);
    alti.avanti(1.0);
    if (alti.v.aereo().stato().z > 10000.0) {
        alti.tasto(0);
        CHECK(alti.nel_registro("TROPPO LENTI O TROPPO ALTI"));
        CHECK(alti.v.sistemi().motore(0).riaccensione_s < 0.0);
    }
}

TEST_CASE("sistemi: il fuoco: la procedura lo spegne, ignorarlo fa perdere l'idraulica e poi l'aereo") {
    SUBCASE("ignorato") {
        Volo a;
        a.stato();
        a.v.sistemi_prova().incendia(0);
        a.avanti(1.0);
        CHECK(a.v.sistemi().ekran(a.v.aereo()) == "FUOCO MOTORE 1");
        CHECK(a.v.strumenti().spia_pericolo);
        CHECK(a.v.strumenti().fuoco_motore[0]);
        CHECK(a.nel_registro("FUOCO AL MOTORE 1"));
        CHECK(a.v.effetti().particelle().size() > 0);
        CHECK(a.v.strumenti().tasti_mfd[1][2].stato == 2);   // EST1 acceso
        a.avanti(25.0);
        CHECK(a.nel_registro("IL FUOCO HA RAGGIUNTO L'IDRAULICA 1"));
        CHECK(a.v.sistemi().livello_idraulica(0) < 1.0);
        CHECK_FALSE(a.v.abbattuto());
        a.avanti(40.0);
        CHECK(a.v.abbattuto());
        CHECK(a.nel_registro("IL MOTORE 1 È ESPLOSO"));
        CHECK(a.v.schiantato());
    }
    SUBCASE("spento il motore, l'estintore basta di solito; a motore acceso di rado") {
        int spenti_da_spento = 0, spenti_da_acceso = 0;
        SistemiAereo s;
        Volo a;
        Aereo& ae = a.v.aereo_prova();
        s.azzera(ae);
        for (int i = 0; i < 100; ++i) {
            s.azzera(ae);
            // il contatore riparte da zero con azzera: un seme diverso per prova, per non ripetere sempre la stessa
            SistemiAereo d({}, 1000 + static_cast<std::uint64_t>(i));
            d.azzera(ae);
            d.incendia(0);
            ae.motore_acceso(0, false);
            d.scarica_estintore(0, ae);
            spenti_da_spento += d.motore(0).fuoco ? 0 : 1;
            SistemiAereo e({}, 5000 + static_cast<std::uint64_t>(i));
            e.azzera(ae);
            e.incendia(0);
            ae.motore_acceso(0, true);
            e.scarica_estintore(0, ae);
            spenti_da_acceso += e.motore(0).fuoco ? 0 : 1;
        }
        CAPTURE(spenti_da_spento);
        CAPTURE(spenti_da_acceso);
        CHECK(spenti_da_spento > 80);
        CHECK(spenti_da_acceso < 45);
    }
    SUBCASE("la procedura dai tasti: MOT1, poi EST1; una scarica sola, e un motore bruciato non si riaccende") {
        Volo a;
        a.stato();
        a.v.sistemi_prova().incendia(0);
        a.tasto(0);
        CHECK_FALSE(a.v.aereo().motore_acceso(0));
        a.tasto(2);
        CHECK_FALSE(a.v.sistemi().motore(0).estintore);
        if (!a.v.sistemi().motore(0).fuoco) {
            CHECK(a.nel_registro("FUOCO SPENTO SUL MOTORE 1"));
            a.avanti(70.0);
            CHECK_FALSE(a.v.abbattuto());
            CHECK(a.v.sistemi().motore(0).bruciato);
            a.tasto(0);
            CHECK(a.nel_registro("NON SI RIACCENDE"));
            CHECK_FALSE(a.v.aereo().motore_acceso(0));
        } else {
            a.avanti(70.0);
            CHECK(a.v.abbattuto());
        }
        // e il tasto di un estintore vuoto è tenue
        CHECK(a.v.strumenti().tasti_mfd[1][2].stato == 0);
    }
}

TEST_CASE("sistemi: l'idraulica: una perdita lascia a secco, uno solo rallenta i comandi, nessuno li blocca") {
    Volo a;
    const auto rollio_dopo = [](VoloProva& v, double s) {
        const double r0 = v.aereo().rollio();
        ComandiBanco c;
        c.volo.cloche_analogica = true;
        c.volo.cloche_x = 1.0;
        for (int i = 0; i < static_cast<int>(s * 60.0); ++i) v.passo(c, DT);
        return std::abs(v.aereo().rollio() - r0);
    };
    Volo pieno, uno;
    uno.v.sistemi_prova().colpisci(K::idraulica1, uno.v.aereo_prova());
    CHECK(uno.v.sistemi().idraulica_bar(0, uno.v.aereo()) > 0.0);
    CHECK(uno.v.sistemi().livello_idraulica(0) == doctest::Approx(1.0));
    uno.avanti(45.0);
    pieno.avanti(45.0);
    CHECK(uno.v.sistemi().idraulica_bar(0, uno.v.aereo()) == 0.0);
    CHECK(uno.v.aereo().impianti_idraulici() == 1);
    CHECK(uno.nel_registro("UN SOLO IMPIANTO IDRAULICO"));
    CHECK(uno.v.strumenti().idraulica_bar[0] == 0.0);
    CHECK(uno.v.strumenti().idraulica_bar[1] > 0.0);
    // sullo scatto di rollio l'attuatore lento si sente
    const double ri = rollio_dopo(pieno.v, 0.25), ru = rollio_dopo(uno.v, 0.25);
    CAPTURE(ri);
    CAPTURE(ru);
    CHECK(ru <= ri);
    // anche l'altro: i comandi restano dove sono
    a.v.sistemi_prova().colpisci(K::idraulica1, a.v.aereo_prova());
    a.v.sistemi_prova().colpisci(K::idraulica2, a.v.aereo_prova());
    a.avanti(45.0);
    CHECK(a.v.aereo().impianti_idraulici() == 0);
    CHECK(a.nel_registro("IDRAULICA PERSA"));
    CHECK(a.v.strumenti().spia_pericolo);
    const double de = a.v.aereo().equilibratore();
    ComandiBanco t;
    t.volo.cloche_analogica = true;
    t.volo.cloche_y = 1.0;
    for (int i = 0; i < 60; ++i) a.v.passo(t, DT);
    CHECK(a.v.aereo().equilibratore() == doctest::Approx(de));
    // la pompa è sul suo motore: grippato, niente pressione
    Volo g;
    // non al primo colpo per forza: dipende da dove passa (dossier 27). Prima o poi
    for (int k = 0; k < 200 && !g.v.aereo().motore_grippato(1); ++k) g.v.sistemi_prova().colpisci(K::motore2, g.v.aereo_prova());
    CHECK(g.v.aereo().motore_grippato(1));
    g.avanti(1.0);
    CHECK(g.v.aereo().impianti_idraulici() == 1);
    CHECK(g.v.aereo().spinta(1) < 0.0);
}

TEST_CASE("sistemi: i serbatoi: un foro svuota, isolare ferma la perdita e costa quel che resta dentro") {
    Volo a;
    a.stato();
    const auto somma = [&] {
        double k = 0.0;
        for (int i = 0; i < 5; ++i) k += a.v.sistemi().serbatoio_kg(i);
        return k;
    };
    CHECK(somma() == doctest::Approx(a.v.aereo().carburante()).epsilon(0.001));
    Volo sano;
    sano.stato();
    a.v.sistemi_prova().colpisci(K::carburante, a.v.aereo_prova());
    CHECK(a.v.sistemi().c_e_perdita());
    CHECK(a.v.strumenti().tasti_mfd[1][4].stato == 2);   // ISOL
    a.avanti(30.0);
    sano.avanti(30.0);
    CHECK(sano.v.aereo().carburante() - a.v.aereo().carburante() > 2.0);   // quanto dipende dal foro, e un foro piccolo si richiude
    CHECK(somma() == doctest::Approx(a.v.aereo().carburante()).epsilon(0.001));
    if (a.v.sistemi().c_e_perdita()) CHECK(a.v.sistemi().ekran(a.v.aereo()) == "PERDITA DI CARBURANTE");
    const double prima = a.v.aereo().carburante();
    a.tasto(4);
    CHECK_FALSE(a.v.sistemi().c_e_perdita());
    int isolato = -1;
    for (int i = 0; i < 5; ++i)
        if (a.v.sistemi().serbatoio_isolato(i)) isolato = i;
    REQUIRE(isolato >= 0);
    // il carburante dei motori cala di colpo di quel che resta chiuso, e poi solo col consumo
    CHECK(a.v.aereo().carburante() == doctest::Approx(prima - a.v.sistemi().serbatoio_kg(isolato)).epsilon(0.005));
    const double dentro = a.v.sistemi().serbatoio_kg(isolato);
    a.avanti(30.0);
    CHECK(a.v.sistemi().serbatoio_kg(isolato) == doctest::Approx(dentro));
    const StrumentiVolo s = a.v.strumenti();
    CHECK(s.serbatoi_kg[isolato] == doctest::Approx(dentro));
}

TEST_CASE("sistemi: il rivestimento, la torretta, le baie") {
    Volo a;
    const BersaglioRadar b0 = a.v.bersaglio();
    CHECK(b0.moltiplica_sigma == 1.0);
    REQUIRE(a.v.difesa());
    const Radar& rd = *a.v.difesa()->radar().front();
    const double r0 = rd.bolla(a.v.bersaglio(), a.v.firma(), a.v.terreno(), 72)[18].r;
    const Passaggio p0 = rd.stima(a.v.bersaglio(), a.v.firma(), a.v.terreno());
    a.v.sistemi_prova().colpisci(K::rivestimento, a.v.aereo_prova());
    a.v.sistemi_prova().colpisci(K::rivestimento, a.v.aereo_prova());
    CHECK(a.v.sistemi().moltiplica_sigma() == doctest::Approx(4.0));
    const Passaggio p1 = rd.stima(a.v.bersaglio(), a.v.firma(), a.v.terreno());
    CHECK(p1.sigma == doctest::Approx(p0.sigma * 4.0));
    (void)r0;
    // il riquadro della firma lo sa anche lui: la pagina RCS e l'indicatore mostrano la σ vera
    Tela prima, dopo;
    Volo fi;
    fi.v.scegli_pagina(0, VoloProva::RCS);
    fi.v.disegna(prima, 0.5, {});
    fi.v.sistemi_prova().colpisci(K::rivestimento, fi.v.aereo_prova());
    fi.v.sistemi_prova().colpisci(K::rivestimento, fi.v.aereo_prova());
    fi.v.disegna(dopo, 0.5, {});
    int cambiati_firma = 0, cambiati_rcs = 0;
    Rettangolo zf, zs;
    for (const auto& z : fi.v.cockpit().zone_dinamiche("frontale")) {
        if (z.id == "firma") zf = z.r;
        if (z.id == "mfd_s") zs = z.r;
    }
    REQUIRE(zf.w > 0);
    REQUIRE(zs.w > 0);
    for (int y = zf.y; y < zf.y + zf.h; ++y)
        for (int x = zf.x; x < zf.x + zf.w; ++x) cambiati_firma += prima.at(x, y) != dopo.at(x, y);
    for (int y = zs.y; y < zs.y + zs.h; ++y)
        for (int x = zs.x; x < zs.x + zs.w; ++x) cambiati_rcs += prima.at(x, y) != dopo.at(x, y);
    CHECK(cambiati_firma > 10);
    CHECK(cambiati_rcs > 10);
    for (int i = 0; i < 10; ++i) a.v.sistemi_prova().colpisci(K::rivestimento, a.v.aereo_prova());
    CHECK(a.v.sistemi().moltiplica_sigma() == doctest::Approx(30.0));

    Volo t;
    ComandiBanco c;
    c.torretta = true;
    t.v.passo(c, DT);
    t.avanti(5.0);
    c = {};
    c.laser = true;
    t.v.passo(c, DT);
    REQUIRE(t.v.laser_acceso());
    t.v.sistemi_prova().colpisci(K::torretta, t.v.aereo_prova());
    t.v.passo({}, DT);
    CHECK_FALSE(t.v.laser_acceso());
    t.v.passo(c, DT);
    CHECK_FALSE(t.v.laser_acceso());
    CHECK(t.nel_registro("LASER: TORRETTA GUASTA"));
    Tela tela;
    t.v.disegna(tela, 0.5, {});

    Volo b;
    const double cd0 = b.v.aereo().resistenza_extra();
    b.v.sistemi_prova().colpisci(K::baia, b.v.aereo_prova());
    b.v.passo({}, DT);
    CHECK((b.v.baie_aperte() || b.v.baie_in_moto()));
    CHECK(b.v.aereo().resistenza_extra() > cd0 + 0.005);
    b.avanti(4.0);
    REQUIRE(b.v.baie_aperte());
    ComandiBanco ch;
    ch.baie = true;
    b.v.passo(ch, DT);
    b.avanti(4.0);
    CHECK(b.v.baie_aperte());   // non si chiude
    CHECK(b.nel_registro("BAIA BLOCCATA"));
    // la firma lo sa: le baie aperte
    CHECK(b.v.bersaglio().configurazioni != 0u);
}

TEST_CASE("sistemi: uno scoppio porta più colpi da vicino, sempre gli stessi a parità di seme, e i pesi contano") {
    const auto colpi = [](double d, std::uint64_t seme) {
        VoloProva v(DATI);
        SistemiAereo s({}, seme);
        s.azzera(v.aereo());
        s.scoppio(d, v.aereo_prova());
        return s;
    };
    CHECK(colpi(10.0, 1).colpi() == 4);
    CHECK(colpi(25.0, 1).colpi() == 3);
    CHECK(colpi(45.0, 1).colpi() == 2);
    CHECK(colpi(90.0, 1).colpi() == 1);
    CHECK(colpi(10.0, 7).impronta() == colpi(10.0, 7).impronta());
    // le statistiche: in tanti scoppi vengono colpiti tutti i sistemi
    int motori = 0, idraulica = 0, serbatoi = 0, firma = 0;
    VoloProva v(DATI);
    for (std::uint64_t k = 0; k < 300; ++k) {
        SistemiAereo s({}, k + 1);
        s.azzera(v.aereo());
        s.scoppio(90.0, v.aereo_prova());
        motori += s.motore(0).danneggiato || s.motore(1).danneggiato ? 1 : 0;
        for (const auto& m : s.messaggi()) {
            idraulica += m.find("IDRAULICA") != std::string::npos ? 1 : 0;
            serbatoi += m.find("SERBATOIO") != std::string::npos ? 1 : 0;
            firma += m.find("RIVESTIMENTO") != std::string::npos ? 1 : 0;
        }
    }
    CHECK(motori > 25);   // uno su due è di striscio
    CHECK(idraulica > 25);
    CHECK(serbatoi > 40);
    CHECK(firma > 35);
    // i danni pesano: i fori aggiungono resistenza
    VoloProva w(DATI);
    SistemiAereo s;
    s.azzera(w.aereo());
    s.colpisci(K::rivestimento, w.aereo_prova());
    CHECK(w.aereo().resistenza_extra() > 0.0);
}

TEST_CASE("sistemi: la pagina STAT, i suoi tasti, i suoi aiuti; un volo coi guasti si rigioca uguale") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    ComandiBanco inv;
    inv.conferma = true;
    m.passo(inv, DT);
    VoloProva& v = m.volo();
    REQUIRE(v.pagina_mfd(1) == VoloProva::TV);
    // dalla pagina TV col tasto STAT, e dalla pagina dopo
    CHECK(v.strumenti().tasti_mfd[1][8].testo == "STAT");
    ComandiBanco t;
    t.mfd_tasto = 8;
    m.passo(t, DT);
    REQUIRE(v.pagina_mfd(1) == VoloProva::STAT);
    Tela a, b;
    v.disegna(a, 0.5, {});
    const auto e = v.strumenti().tasti_mfd[1];
    CHECK(e[0].testo == "MOT1");
    CHECK(e[1].testo == "MOT2");
    CHECK(e[2].testo == "EST1");
    CHECK(e[3].testo == "EST2");
    CHECK(e[4].testo == "ISOL");
    CHECK(e[0].stato == 2);
    CHECK(e[4].stato == 0);   // niente perdite
    CHECK(v.aiuto(1, 0).find("LO SPEGNE") != std::string::npos);
    t.mfd_tasto = 9;
    m.passo(t, DT);
    CHECK(v.pagina_mfd(1) == VoloProva::TV);   // PAG
    t.mfd_tasto = -1;
    t.pagina_stato = true;
    m.passo(t, DT);
    REQUIRE(v.pagina_mfd(1) == VoloProva::STAT);
    // la pagina cambia col danno
    v.disegna(a, 0.5, {});
    t = {};
    t.mfd_tasto = 0;
    m.passo(t, DT);   // MOT1
    for (int i = 0; i < 300; ++i) m.passo({}, DT);
    v.disegna(b, 0.5, {});
    int diversi = 0;
    const Rettangolo z = v.cockpit().zona("frontale", "mfd_d");
    for (int y = z.y; y < z.y + z.h; ++y)
        for (int x = z.x; x < z.x + z.w; ++x) diversi += a.at(x, y) != b.at(x, y);
    CHECK(diversi > 30);
    // l'impronta se ne accorge, il nastro lo ripete: spegnimento, riaccensione, volo
    t.mfd_tasto = 0;
    m.passo(t, DT);
    for (int i = 0; i < 60 * 20; ++i) m.passo({}, DT);
    ComandiBanco f;
    f.fine_missione = true;
    m.passo(f, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    ScenaReplay r(DATI, RegistroComandi::da_byte(m.registro().in_byte()));
    r.completa();
    CHECK_FALSE(r.divergenza());
    r.salta(r.durata());
    r.completa();
    CHECK(r.impronta() == m.impronta());
    // un'altra missione riparte con l'aereo intero
    m.passo(inv, DT);
    m.passo(inv, DT);
    CHECK(m.volo().aereo().motore_acceso(0));
    CHECK(m.volo().sistemi().impronta() == 0u);
    CHECK(m.volo().sistemi().ekran(m.volo().aereo()).empty());
}

TEST_CASE("cockpit: la carta del teatro sotto la pagina PIAN") {
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 2000.0, 90.0);
    const auto& s = v.aereo().stato();
    v.imposta_rotta({{"1", s.x + 15000.0, s.y, 60.0, 1}, {"B", s.x + 30000.0, s.y + 8000.0, 120.0, 2}, {"U", s.x + 45000.0, s.y, 200.0, 3}}, 2000.0);
    v.scegli_pagina(0, VoloProva::PIAN);
    Tela t;
    v.disegna(t, 0.5, {});
    Rettangolo r;
    for (const auto& z : v.cockpit().zone_dinamiche(v.vista()))
        if (z.id == "mfd_s") r = z.r;
    REQUIRE(r.w > 0);
    // lo sfondo non è vuoto: più tinte tenui, oltre al nero del fosforo
    int tenui = 0, tinta0 = 0;
    for (int y = r.y; y < r.y + 60; ++y)
        for (int x = r.x; x < r.x + 128; ++x) {
            const int c = t.at(x, y);
            tenui += c == blocco::HUD + 1 || c == blocco::HUD + 2;
            tinta0 += c == blocco::HUD;
        }
    CAPTURE(tenui);
    CAPTURE(tinta0);
    CHECK(tenui > 300);
    CHECK(tinta0 > 300);
}

// L'avionica come sistema (nodo 29)
namespace {
void passi(VoloProva& v, int n) {
    ComandiBanco c;
    for (int i = 0; i < n; ++i) v.passo(c, 1.0 / 60.0);
}
}  // namespace

TEST_CASE("avionica: sano, a tratti, spento; l'estrazione è sua e non cambia il resto") {
    Avionica a;
    a.azzera();
    CHECK(a.integra());
    CHECK(a.impronta() == 0);
    a.colpisci(Avionica::hud);
    CHECK(a.stato(Avionica::hud) == Avionica::Stato::a_tratti);
    a.colpisci(Avionica::hud);
    CHECK(a.stato(Avionica::hud) == Avionica::Stato::spento);
    CHECK_FALSE(a.funziona(Avionica::hud));
    CHECK(a.impronta() != 0);
    a.colpisci(Avionica::gen1);
    CHECK(a.stato(Avionica::gen1) == Avionica::Stato::spento);   // un generatore si ferma subito
    // stessi colpi, stessi danni
    Avionica x, y;
    x.azzera(), y.azzera();
    x.colpi(40), y.colpi(40);
    CHECK(x.impronta() == y.impronta());
    int colpiti = 0;
    for (int i = 0; i < Avionica::N; ++i) colpiti += x.stato(static_cast<Avionica::Apparato>(i)) != Avionica::Stato::sano;
    CHECK(colpiti > 0);
    CHECK(colpiti < Avionica::N);   // 40 colpi al 20%: non tutto
}

TEST_CASE("avionica: un generatore basta; senza tutti e due si va a batteria, e poi le superfici stanno ferme") {
    VoloProva v(DATI);
    passi(v, 60);
    CHECK(v.avionica().bus());
    CHECK(v.avionica().funziona(Avionica::hud));
    v.avionica_prova().colpisci(Avionica::gen1);
    passi(v, 2);
    CHECK(v.avionica().bus());
    CHECK(v.avionica().funziona(Avionica::hud));
    CHECK(v.avionica().attenzione());
    v.avionica_prova().colpisci(Avionica::gen2);
    passi(v, 2);
    CHECK_FALSE(v.avionica().bus());
    CHECK(v.avionica().su_batteria());
    CHECK(v.avionica().grave());
    CHECK_FALSE(v.avionica().funziona(Avionica::hud));
    CHECK_FALSE(v.avionica().funziona(Avionica::sau));
    CHECK(v.strumenti().spia_pericolo);
    // senza corrente l'inerziale perde l'allineamento e comincia a sbagliare
    passi(v, 6 * 60);
    CHECK(v.avionica().allineamento_perso());
    CHECK(v.avionica().stato(Avionica::inerziale) == Avionica::Stato::sano);   // non è rotto: in officina non ci va per questo
    CHECK(v.avionica().errore_nav_m() > 0.0);
    // un motore spento non dà corrente, anche col generatore sano
    VoloProva m(DATI);
    passi(m, 60);
    m.sistemi_prova().interruttore_motore(0, const_cast<Aereo&>(m.aereo()));
    for (int i = 0; i < 40 * 60 && m.avionica().generatore(0); ++i) passi(m, 1);
    CHECK_FALSE(m.avionica().generatore(0));
    CHECK(m.avionica().bus());
}

TEST_CASE("avionica: il SAU muto lascia i comandi, il Relyef muto spegne il suolo, il calcolatore muto toglie l'indice") {
    VoloProva v(DATI);
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, 1.0 / 60.0);
    REQUIRE(v.aereo().modo_sau() == ModoSau::quota);
    v.avionica_prova().colpisci(Avionica::sau);
    v.avionica_prova().colpisci(Avionica::sau);
    passi(v, 2);
    CHECK(v.aereo().modo_sau() == ModoSau::spento);
    v.passo(q, 1.0 / 60.0);
    passi(v, 1);
    CHECK(v.aereo().modo_sau() == ModoSau::spento);   // non si riaccende
    CHECK(v.ekran().find("SAU") != std::string::npos);
    // il calcolatore: niente indice di sgancio, anche con le bombe a bordo
    VoloProva c(DATI);
    passi(c, 12);
    REQUIRE(c.impatto_previsto());
    c.avionica_prova().colpisci(Avionica::calcolatore);
    c.avionica_prova().colpisci(Avionica::calcolatore);
    passi(c, 12);
    CHECK_FALSE(c.impatto_previsto());
    // a tratti risponde e no: su un minuto, un po' e un po'
    VoloProva t(DATI);
    t.avionica_prova().colpisci(Avionica::hud);
    int si = 0, no = 0;
    for (int i = 0; i < 60; ++i) {
        passi(t, 30);
        (t.avionica().funziona(Avionica::hud) ? si : no)++;
    }
    CHECK(si > 20);
    CHECK(no > 5);
}

TEST_CASE("avionica: l'inerziale a tratti sposta la carta e la rotta; spento toglie la rotta; le pagine e i danni restano in officina") {
    VoloProva v(DATI);
    v.imposta_altri_siti(false);
    v.avionica_prova().colpisci(Avionica::inerziale);
    passi(v, 60 * 60);
    const double err = v.avionica().errore_nav_m();
    CHECK(err == doctest::Approx(60.0).epsilon(0.02));   // col Doppler, 1 m/s per un minuto
    CHECK_FALSE(v.avionica().nav_persa());
    v.avionica_prova().colpisci(Avionica::inerziale);
    passi(v, 2);
    CHECK_FALSE(v.avionica().nav_persa());   // a stima, con Doppler e bussola
    CHECK(v.avionica().nav_a_stima());
    v.avionica_prova().interruttore(Avionica::doppler);
    passi(v, 2);
    CHECK(v.avionica().nav_persa());
    // i disegni reggono qualunque stato
    Tela t;
    for (const char* vista : {"frontale", "carta", "basso"}) {
        ComandiBanco c;
        c.vista = vista;
        v.passo(c, 1.0 / 60.0);
        v.disegna(t, 1.0, {});
    }
    for (int a = 0; a < Avionica::N; ++a) {
        v.avionica_prova().colpisci(static_cast<Avionica::Apparato>(a));
        v.avionica_prova().colpisci(static_cast<Avionica::Apparato>(a));
    }
    passi(v, 2);
    v.disegna(t, 1.0, {});
    CHECK_FALSE(v.avionica().bus());
    // alla sortita dopo la macchina è in officina
    VoloProva o(DATI);
    o.avionica_prova().colpisci(Avionica::hud);
    const StatoTeatro s = o.chiudi_sortita(600.0);
    CHECK(s.flotta[0].pronta_h >= 0.1 + 12.0 - 1e-6);
    // e ripartendo è di nuovo tutto a posto
    ComandiBanco rip;
    rip.volo.riparti = true;
    o.passo(rip, 1.0 / 60.0);
    CHECK(o.avionica().integra());
}

TEST_CASE("FIX: il sorvolo corregge quanto dice il punto, con la torretta sulla lista resta l'errore della lista; troppo è rifiutato") {
    VoloProva v(DATI);
    v.imposta_rotta({{"1", 0.0, 0.0, 100.0, 1}}, 500.0);
    v.avionica_prova().colpisci(Avionica::inerziale);
    passi(v, 3 * 60 * 60);
    REQUIRE(v.avionica().errore_nav_m() > 100.0);
    // il prossimo punto è lontano: troppi chilometri, e la posizione non cambia
    const double prima = v.avionica().errore_nav_m();
    v.prova_fix();
    CHECK(v.avionica().errore_nav_m() == doctest::Approx(prima));
    // un punto proprio qui sotto: l'errore sparisce, e la deriva ricomincia da lì
    const auto& s = v.aereo().stato();
    v.imposta_rotta({{"1", s.x + 40.0, s.y, 100.0, 1}}, 500.0);
    v.prova_fix();
    CHECK(v.avionica().errore_nav_m() == doctest::Approx(40.0).epsilon(0.05));
    passi(v, 60);
    CHECK(v.avionica().errore_nav_m() != doctest::Approx(40.0).epsilon(0.001));
    // inerziale muto e niente stima: niente
    v.avionica_prova().colpisci(Avionica::inerziale);
    v.avionica_prova().interruttore(Avionica::doppler);
    passi(v, 2);
    const double fermo = v.avionica().errore_nav_m();
    v.prova_fix();
    CHECK(v.avionica().errore_nav_m() == doctest::Approx(fermo));
}

TEST_CASE("interruttori: dalla pagina AVI si spegne e si riaccende; l'inerziale riacceso deriva; il radioaltimetro spento non si sente") {
    Avionica a;
    a.azzera();
    a.interruttore(Avionica::hud);
    CHECK_FALSE(a.funziona(Avionica::hud));
    CHECK_FALSE(a.inserito(Avionica::hud));
    a.interruttore(Avionica::hud);
    CHECK(a.funziona(Avionica::hud));
    a.interruttore(Avionica::pitot);   // le lancette non hanno interruttore
    CHECK(a.inserito(Avionica::pitot));
    a.interruttore(Avionica::inerziale);
    CHECK(a.nav_a_stima());
    a.interruttore(Avionica::doppler);
    CHECK(a.nav_persa());
    a.interruttore(Avionica::doppler);
    a.interruttore(Avionica::inerziale);
    CHECK_FALSE(a.nav_persa());
    CHECK(a.allineamento_perso());
    // dalle MFD: STAT, AVI, il cursore sul calcolatore, INT
    VoloProva v(DATI);
    ComandiBanco c;
    c.pagina_stato = true;
    v.passo(c, 1.0 / 60.0);
    const auto tasto = [&](int n) {
        ComandiBanco t;
        t.mfd_tasto = n;
        v.passo(t, 1.0 / 60.0);
    };
    tasto(7);
    tasto(1);
    tasto(1);
    tasto(1);
    tasto(2);
    CHECK_FALSE(v.avionica().inserito(Avionica::calcolatore));
    CHECK_FALSE(v.avionica().funziona(Avionica::calcolatore));
    passi(v, 12);
    CHECK_FALSE(v.impatto_previsto());
    tasto(2);
    CHECK(v.avionica().funziona(Avionica::calcolatore));
    // l'MFD destro spento a mano: i tasti in alto reggono, e lo si riaccende
    tasto(1), tasto(1), tasto(1), tasto(1), tasto(1), tasto(1);
    tasto(2);
    CHECK_FALSE(v.avionica().funziona(Avionica::mfd_destro));
    tasto(2);
    CHECK(v.avionica().funziona(Avionica::mfd_destro));
    // i generatori disinseriti: si va a batteria
    VoloProva g(DATI);
    g.avionica_prova().interruttore(Avionica::gen1);
    g.avionica_prova().interruttore(Avionica::gen2);
    passi(g, 2);
    CHECK(g.avionica().su_batteria());
}

TEST_CASE("lancette: il pitot fermo blocca la velocità e il SAU, la statica la quota, il giroscopio se ne va; da sane sono il vero") {
    VoloProva v(DATI);
    passi(v, 60);
    auto s = v.strumenti();
    CHECK(s.velocita_kmh == doctest::Approx(v.aereo().velocita_indicata() * 3.6));
    CHECK(s.kpp_rollio_deg == doctest::Approx(s.rollio_deg));
    // a tratti arriva in ritardo; fuori uso resta lì
    v.avionica_prova().colpisci(Avionica::pitot);
    v.avionica_prova().colpisci(Avionica::pitot);
    const double ferma = v.strumenti().velocita_kmh;
    ComandiBanco giu;
    giu.volo.manetta_dir = -1;
    for (int i = 0; i < 20 * 60; ++i) v.passo(giu, 1.0 / 60.0);
    CHECK(v.strumenti().velocita_kmh == doctest::Approx(ferma));
    CHECK(std::abs(v.aereo().velocita_indicata() * 3.6 - ferma) > 5.0);
    // senza dati d'aria il SAU molla
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, 1.0 / 60.0);
    passi(v, 2);
    CHECK(v.aereo().modo_sau() == ModoSau::spento);
    // la presa statica: quota ferma e variometro a zero
    VoloProva h(DATI);
    passi(h, 2);
    h.avionica_prova().colpisci(Avionica::statica);
    h.avionica_prova().colpisci(Avionica::statica);
    passi(h, 2);
    const double quota = h.strumenti().quota_m;
    ComandiBanco su;
    su.volo.cloche_y = 0.3;
    for (int i = 0; i < 10 * 60; ++i) h.passo(su, 1.0 / 60.0);
    CHECK(h.strumenti().quota_m == doctest::Approx(quota));
    CHECK(h.strumenti().variometro_ms == doctest::Approx(0.0));
    CHECK(std::abs(h.aereo().stato().z - quota) > 20.0);
    // il giroscopio a tratti: il KPP sbaglia sempre di più, l'HUD no
    VoloProva o(DATI);
    passi(o, 2);
    o.avionica_prova().colpisci(Avionica::giroscopio);
    passi(o, 30 * 60);
    const auto t = o.strumenti();
    CHECK(std::abs(t.kpp_rollio_deg - t.rollio_deg) > 5.0);
    // l'aereo vola uguale
    VoloProva a(DATI), b(DATI);
    a.avionica_prova().colpisci(Avionica::pitot);
    passi(a, 120);
    passi(b, 120);
    CHECK(a.aereo().stato().z == doctest::Approx(b.aereo().stato().z));
    // tutto fuori uso, i disegni reggono
    Tela tela;
    for (int k = 0; k < Avionica::N; ++k) {
        o.avionica_prova().colpisci(static_cast<Avionica::Apparato>(k));
        o.avionica_prova().colpisci(static_cast<Avionica::Apparato>(k));
    }
    passi(o, 2);
    o.disegna(tela, 1.0, {});
}

TEST_CASE("fari: l'elenco è quello delle fonti; RSBN a vista e sul suo canale, ARK sulla sua frequenza; due rilevamenti fanno il punto") {
    VoloProva v(DATI);
    const auto& fari = v.fari();
    REQUIRE_FALSE(fari.empty());
    const auto trova = [&](const std::string& nome, int khz, int canale) {
        for (int i = 0; i < static_cast<int>(fari.size()); ++i)
            if (fari[static_cast<std::size_t>(i)].nome == nome && fari[static_cast<std::size_t>(i)].khz == khz && fari[static_cast<std::size_t>(i)].rsbn == canale) return i;
        return -1;
    };
    // i dati delle fonti, degli anni 1980 e del 1958/59, e nessun faro per chi non è nell'elenco
    CHECK(trova("Merseburg", 614, 0) >= 0);
    CHECK(trova("Merseburg", 297, 0) >= 0);
    CHECK(trova("Merseburg", 0, 23) >= 0);
    CHECK(trova("Köthen", 350, 0) >= 0);
    CHECK(trova("Zerbst", 708, 0) >= 0);
    CHECK(trova("Zerbst", 0, 17) >= 0);
    CHECK(trova("Falkenberg", 0, 34) >= 0);
    CHECK(trova("Francoforte", 297, 0) >= 0);
    for (const auto& f : fari) {
        CHECK(f.nome != "Dessau");
        CHECK_FALSE(f.anno.empty());
    }
    // il LOM sta sull'asse, prima della soglia: a Merseburg, prua 260, verso est
    const auto& lom = fari[static_cast<std::size_t>(trova("Merseburg", 614, 0))];
    const auto& lmm = fari[static_cast<std::size_t>(trova("Merseburg", 297, 0))];
    CHECK(lom.x > lmm.x);
    CHECK(std::hypot(lom.x - lmm.x, lom.y - lmm.y) == doctest::Approx(4200.0 - 1030.0).epsilon(0.01));
    // sulla frequenza sbagliata non risponde nessuno; sulla giusta sì, e il LOM ha più portata del LMM
    v.imposta_partenza(51.3, 11.6, 5000.0, 90.0);
    v.sintonizza_ark(600);
    CHECK(v.faro_ark() < 0);
    v.sintonizza_ark(614);
    REQUIRE(v.faro_ark() == trova("Merseburg", 614, 0));
    REQUIRE(v.ark_rilevamento(v.faro_ark()));
    CHECK(lom.portata_m > lmm.portata_m);
    // RSBN: sul canale di Zerbst e in vista; su un canale vuoto niente
    v.imposta_partenza(51.8, 11.8, 8000.0, 90.0);
    v.sintonizza_rsbn(5);
    CHECK(v.faro_rsbn() < 0);
    v.sintonizza_rsbn(17);
    REQUIRE(v.faro_rsbn() == trova("Zerbst", 0, 17));
    CHECK(v.rsbn_riceve(v.faro_rsbn()));
    // l'errore c'è e il FIX lo toglie quasi tutto
    v.avionica_prova().colpisci(Avionica::inerziale);
    v.avionica_prova().interruttore(Avionica::doppler);
    passi(v, 60 * 60);
    REQUIRE(v.avionica().errore_nav_m() > 150.0);
    v.prova_fonte_fix(1);
    v.prova_fix();
    CHECK(v.avionica().errore_nav_m() < 500.0);
    // bassi a ovest l'RSBN non vede niente, e il FIX lo dice senza cambiare
    VoloProva o(DATI);
    o.imposta_partenza(50.0, 8.0, 150.0, 90.0);
    o.sintonizza_rsbn(17);
    CHECK_FALSE(o.rsbn_riceve(o.faro_rsbn()));
    // ARK: il primo rilevamento non corregge, il secondo sì; su un faro solo non fa il punto
    VoloProva a(DATI);
    a.imposta_partenza(51.3, 11.6, 5000.0, 90.0);
    a.avionica_prova().colpisci(Avionica::inerziale);
    a.avionica_prova().interruttore(Avionica::doppler);
    passi(a, 2 * 60 * 60);
    const double prima = a.avionica().errore_nav_m();
    REQUIRE(prima > 200.0);
    a.prova_fonte_fix(2);
    a.sintonizza_ark(614);   // Merseburg, a est
    a.prova_fix();
    CHECK(a.avionica().errore_nav_m() == doctest::Approx(prima).epsilon(0.02));
    a.sintonizza_ark(950);   // Cochstedt, a nord
    REQUIRE(a.ark_rilevamento(a.faro_ark()));
    a.prova_fix();
    CHECK(a.avionica().errore_nav_m() != doctest::Approx(prima).epsilon(0.02));
    CHECK(a.avionica().errore_nav_m() < 8000.0);
    // muto: niente
    a.avionica_prova().colpisci(Avionica::ark);
    a.avionica_prova().colpisci(Avionica::ark);
    passi(a, 2);
    const double dopo = a.avionica().errore_nav_m();
    a.prova_fix();
    CHECK(a.avionica().errore_nav_m() == doctest::Approx(dopo));
}

TEST_CASE("radio: dalla pagina si sintonizza coi tasti, e ogni decollo riparte dallo stesso banco") {
    VoloProva v(DATI);
    v.scegli_pagina(0, 1);   // NAV
    ComandiBanco primo;
    primo.mfd_attivo = false;
    v.passo(primo, 1.0 / 60.0);
    const auto tasto = [&](int n) {
        ComandiBanco t;
        t.mfd_tasto = n;
        v.passo(t, 1.0 / 60.0);
    };
    // il primo MFD attivo può essere l'altro: si porta sul sinistro
    if (v.mfd_attivo() != 0) {
        ComandiBanco m;
        m.mfd_attivo = true;
        v.passo(m, 1.0 / 60.0);
    }
    tasto(6);        // RAD
    tasto(7);        // campo: centinaia di kHz
    const int k0 = v.ark_khz();
    tasto(8);
    CHECK(v.ark_khz() == k0 + 100);
    tasto(7);        // decine
    tasto(9);
    CHECK(v.ark_khz() == k0 + 90);
    tasto(7);        // unità
    tasto(8);
    CHECK(v.ark_khz() == k0 + 91);
    tasto(7);        // canale
    const int c0 = v.rsbn_canale();
    tasto(8);
    CHECK(v.rsbn_canale() == c0 + 1);
    v.sintonizza_rsbn(40);
    tasto(8);
    CHECK(v.rsbn_canale() == 1);   // gira sui 40 canali
    Tela t;
    v.disegna(t, 1.0, {});
    v.azzera_interfaccia();
    CHECK(v.ark_khz() == k0);
    CHECK(v.rsbn_canale() == c0);
}

TEST_CASE("Doppler, bussola e Relyef: Doppler spento, un inerziale sano deriva poco; la bussola si ferma; senza radioaltimetro niente suolo") {
    VoloProva v(DATI);
    passi(v, 60);
    CHECK(v.avionica().errore_nav_m() == doctest::Approx(0.0));   // sano col Doppler
    v.avionica_prova().interruttore(Avionica::doppler);
    passi(v, 60 * 60);
    CHECK(v.avionica().errore_nav_m() == doctest::Approx(30.0).epsilon(0.03));
    // la bussola: sana il vero; fuori uso resta ferma, e l'aereo vira lo stesso
    VoloProva b(DATI);
    passi(b, 2);
    CHECK(b.strumenti().bussola_deg == doctest::Approx(std::fmod(b.strumenti().prua_deg + 360.0, 360.0)).epsilon(0.02));
    b.avionica_prova().colpisci(Avionica::bussola);
    b.avionica_prova().colpisci(Avionica::bussola);
    passi(b, 2);
    const double ferma = b.strumenti().bussola_deg;
    ComandiBanco virata;
    virata.volo.cloche_analogica = true;
    virata.volo.cloche_x = 0.5;
    for (int i = 0; i < 15 * 60; ++i) b.passo(virata, 1.0 / 60.0);
    CHECK(b.strumenti().bussola_deg == doctest::Approx(ferma));
    CHECK(std::abs(std::remainder(b.strumenti().prua_deg - ferma, 360.0)) > 2.0);
    // Inerziale fuori e bussola fuori, senza stima
    b.avionica_prova().colpisci(Avionica::inerziale);
    b.avionica_prova().colpisci(Avionica::inerziale);
    passi(b, 2);
    CHECK(b.avionica().nav_persa());
    // il radioaltimetro muto toglie il Relyef e non lo lascia riaccendere
    VoloProva r(DATI);
    r.comando_suolo();
    passi(r, 2);
    REQUIRE(r.segue_suolo());
    r.avionica_prova().interruttore(Avionica::radioaltimetro);
    passi(r, 2);
    CHECK_FALSE(r.segue_suolo());
    r.comando_suolo();
    passi(r, 2);
    CHECK_FALSE(r.segue_suolo());
    r.avionica_prova().interruttore(Avionica::radioaltimetro);
    passi(r, 2);
    r.comando_suolo();
    passi(r, 2);
    CHECK(r.segue_suolo());
}

TEST_CASE("fari loro: una radio si punta come un faro; sulla stessa frequenza il più vicino; in guerra tacciono o mentono, e la prima sortita no") {
    VoloProva v(DATI);
    // 594 kHz: due trasmettitori, risponde il più vicino
    v.imposta_partenza(50.2, 9.0, 3000.0, 90.0);
    v.sintonizza_ark(594);
    REQUIRE(v.faro_ark() >= 0);
    CHECK(v.fari()[static_cast<std::size_t>(v.faro_ark())].nome == "Weiskirchen");
    CHECK(v.fari()[static_cast<std::size_t>(v.faro_ark())].nemico);
    v.imposta_partenza(51.0, 9.8, 3000.0, 90.0);
    CHECK(v.fari()[static_cast<std::size_t>(v.faro_ark())].nome == "Hoher Meissner");
    // i nostri non cambiano mai; i loro alla prima sortita sono accesi e sinceri
    const int n = static_cast<int>(v.fari().size());
    for (int i = 0; i < n; ++i) CHECK(v.faro_in_guerra(i) == VoloProva::FaroInGuerra::acceso);
    int spenti = 0, falsi = 0, nostri_cambiati = 0;
    for (int sortita = 1; sortita <= 60; ++sortita) {
        StatoTeatro s;
        s.sortite = sortita, s.guerra_aperta = true;
        v.imposta_stato(s);
        for (int i = 0; i < n; ++i) {
            const auto g = v.faro_in_guerra(i);
            if (!v.fari()[static_cast<std::size_t>(i)].nemico) nostri_cambiati += g != VoloProva::FaroInGuerra::acceso;
            spenti += g == VoloProva::FaroInGuerra::spento;
            falsi += g == VoloProva::FaroInGuerra::falso;
        }
    }
    CHECK(nostri_cambiati == 0);
    CHECK(spenti > 0);
    CHECK(falsi > 0);
    CHECK(spenti > falsi);   // 40% e 20%
    // un faro falso sposta l'ago di almeno 20°
    for (int sortita = 1; sortita <= 60; ++sortita) {
        StatoTeatro s;
        s.sortite = sortita;
        v.imposta_stato(s);
        for (int i = 0; i < n; ++i)
            if (v.faro_in_guerra(i) == VoloProva::FaroInGuerra::falso) {
                const auto& f = v.fari()[static_cast<std::size_t>(i)];
                v.imposta_partenza(50.5, 9.9, 3000.0, 90.0);
                const auto r = v.ark_rilevamento(i, false);
                if (!r) continue;
                const auto& a = v.aereo().stato();
                const double vero = std::atan2(a.x - f.x, a.y - f.y) * 180.0 / 3.14159265358979;
                const double d = std::abs(std::remainder(*r - vero, 360.0));
                CHECK(d >= 19.9);
                CHECK(d <= 40.1);
            }
    }
}

TEST_CASE("Morse: i tratti, la pausa, e il tono solo sulla pagina radio col faro che si sente") {
    CHECK(morse::tratti("S") == std::vector<int>{1, 1, 1, 1, 1, 3});
    CHECK(morse::tratti("K") == std::vector<int>{3, 1, 1, 1, 3, 3});
    CHECK(morse::tratti("DK").size() == 12);
    CHECK(morse::tratti("").empty());
    CHECK_FALSE(morse::suona("", 1.0));
    const double p = morse::PUNTO_S;
    CHECK(morse::suona("S", p * 0.5));
    CHECK_FALSE(morse::suona("S", p * 1.5));
    CHECK(morse::suona("S", p * 2.5));
    CHECK_FALSE(morse::suona("S", p * 3.5));
    CHECK(morse::suona("S", p * 4.5));
    CHECK_FALSE(morse::suona("S", p * 5.5));
    CHECK_FALSE(morse::suona("S", p * 6.0 + 1.0));   // nella pausa
    double giro = morse::PAUSA_S;
    for (const int q : morse::tratti("S")) giro += q * p;
    CHECK(morse::suona("S", giro + p * 0.5));         // ricomincia
    // in volo: spento senza pagina radio; acceso, a tratti, col faro in portata
    VoloProva v(DATI);
    v.imposta_partenza(51.3, 11.6, 5000.0, 90.0);
    v.sintonizza_ark(614);
    passi(v, 60);
    CHECK_FALSE(v.tono_morse());
    v.scegli_pagina(0, 1);
    ComandiBanco m;
    m.mfd_attivo = true;
    v.passo(m, 1.0 / 60.0);
    ComandiBanco t;
    t.mfd_tasto = 6;
    v.passo(t, 1.0 / 60.0);
    v.sintonizza_ark(614);
    int acceso = 0, spento = 0;
    for (int i = 0; i < 10 * 60; ++i) {
        passi(v, 1);
        (v.tono_morse() ? acceso : spento)++;
    }
    CHECK(acceso > 0);
    CHECK(spento > acceso);
    // una radio non ha Morse; un'altra frequenza neanche
    v.sintonizza_ark(594);
    for (int i = 0; i < 300; ++i) {
        passi(v, 1);
        CHECK_FALSE(v.tono_morse());
    }
    // l'ARK muto tace, e il tono non entra nell'impronta
    v.sintonizza_ark(614);
    v.avionica_prova().colpisci(Avionica::ark);
    v.avionica_prova().colpisci(Avionica::ark);
    passi(v, 2);
    CHECK_FALSE(v.tono_morse());
}

TEST_CASE("avionica: al minimo i generatori reggono, anche a 9000 m dove basta poca manetta") {
    // difetto trovato il 7/11/2026: n2 è la frazione fra minimo e massimale, e a n2 = 0 si perdeva la corrente
    VoloProva v(PRIZRAK_DATI);
    v.imposta_ora(9.0 * 3600.0);
    v.imposta_partenza(50.6, 9.5, 9000.0, 90.0);
    v.imposta_sole(290, 9.0, 50.6, 9.5);
    for (int i = 0; i < 60 * 25; ++i) v.passo({}, 1.0 / 60.0);
    CHECK(v.aereo().giri() < 0.1);
    CHECK(v.avionica().bus());
    CHECK(v.avionica().funziona(Avionica::hud));
    // spento il motore, invece, quel generatore tace
    v.aereo_prova().motore_grippa(0);
    v.aereo_prova().motore_grippa(1);
    for (int i = 0; i < 60; ++i) v.passo({}, 1.0 / 60.0);
    CHECK_FALSE(v.avionica().bus());
}
