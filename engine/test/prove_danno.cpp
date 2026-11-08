// Motori, olio, serbatoi, carrello a stadi; zone che restano; pezzi che cadono (nodo 58, 0.58.1; dossier 27).

#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "doctest.h"
#include "nucleo/struttura.hpp"
#include "piattaforma/audio.hpp"
#include "miscelatore.hpp"
#include "nucleo/volo.hpp"
#include "regole.hpp"
#include "sistemi.hpp"
#include "stato_teatro.hpp"
#include "volo_prova.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using S = SistemiAereo::Sistema;

struct Banco {
    Aereo a;
    SistemiAereo s;
    ComandiVolo c;
    explicit Banco(std::uint64_t seme = 1986)
        : a(DatiAereo::carica(DATI + "/aerei/prizrak/aereo.toml"), LeggiVolo::carica(DATI + "/aerei/prizrak/comandi_volo.toml")), s(DatiSistemi::carica(DATI + "/danni/prizrak.toml"), seme) {
        a.inizia(0.0, 0.0, 3000.0, 0.0, 240.0, 5000.0);
        c.manetta = a.manetta_equilibrio();
        s.azzera(a);
    }
    void avanti(double t) {
        for (int i = 0; i < static_cast<int>(t * 60.0); ++i) {
            a.passo(c, DT);
            s.passo(a, DT);
        }
    }
};
}  // namespace

TEST_CASE("motori: un colpo non è sempre uguale. Su tanti semi: distrutti, olio, compressore, di striscio") {
    int distrutti = 0, olio = 0, compressore = 0, striscio = 0, fuoco = 0;
    constexpr int N = 400;
    for (int k = 0; k < N; ++k) {
        Banco b(static_cast<std::uint64_t>(k) * 31 + 7);
        b.s.colpisci(S::motore1, b.a);
        distrutti += b.a.motore_grippato(0);
        for (const auto& m : b.s.messaggi()) {
            olio += m.find("OLIO") != std::string::npos;
            compressore += m.find("COMPRESSORE") != std::string::npos;
            striscio += m.find("STRISCIO") != std::string::npos;
        }
        fuoco += b.s.motore(0).fuoco;
    }
    MESSAGE("su " << N << ": distrutti " << distrutti << ", olio " << olio << ", compressore " << compressore << ", di striscio " << striscio << ", fuoco " << fuoco);
    CHECK(distrutti == doctest::Approx(N * 0.10).epsilon(0.6));
    CHECK(olio == doctest::Approx(N * 0.20).epsilon(0.4));
    CHECK(compressore == doctest::Approx(N * 0.25).epsilon(0.4));
    CHECK(striscio == doctest::Approx(N * 0.45).epsilon(0.3));
    CHECK(fuoco == doctest::Approx(N * 0.35).epsilon(0.3));
}

TEST_CASE("olio: si vuota, bassa pressione, 30 s senza danni, poi i cuscinetti; grippa in pochi minuti; a giri bassi dura di più") {
    Banco b(19);
    SistemiAereo::Motore* p = nullptr;
    (void)p;
    // cerca un seme col colpo all'olio
    std::uint64_t seme = 0;
    for (std::uint64_t k = 1; k < 200 && seme == 0; ++k) {
        Banco q(k);
        q.s.colpisci(S::motore1, q.a);
        for (const auto& m : q.s.messaggi())
            if (m.find("OLIO") != std::string::npos && !q.s.motore(0).fuoco) seme = k;
    }
    REQUIRE(seme > 0);
    const auto dura = [&](double manetta) {
        Banco q(seme);
        q.c.manetta = manetta;
        q.s.colpisci(S::motore1, q.a);
        double t = 0.0;
        while (!q.a.motore_grippato(0) && t < 3000.0) {
            q.avanti(1.0);
            t += 1.0;
        }
        return t;
    };
    const double pieni = dura(1.0), minimi = dura(0.1);
    MESSAGE("dal colpo al grippaggio: a manetta piena " << pieni << " s, al minimo " << minimi << " s");
    CHECK(pieni > 60.0);
    CHECK(pieni < 900.0);
    CHECK(minimi > pieni * 1.5);
}

TEST_CASE("serbatoi: un foro piccolo a volte si richiude; uno pieno può squarciarsi; il baricentro si sposta se perde da una parte") {
    int richiusi = 0, ariete = 0;
    constexpr int N = 300;
    for (int k = 0; k < N; ++k) {
        Banco b(static_cast<std::uint64_t>(k) * 13 + 3);
        b.s.colpisci(S::carburante, b.a);
        for (const auto& m : b.s.messaggi()) ariete += m.find("ARIETE") != std::string::npos;
        const double prima = b.s.perdita_kg_s();
        b.avanti(20.0);
        if (prima > 0.0 && b.s.perdita_kg_s() == 0.0) ++richiusi;
    }
    MESSAGE("su " << N << ": richiusi " << richiusi << ", ariete " << ariete);
    CHECK(richiusi > N / 8);
    CHECK(ariete > 0);
    CHECK(ariete < N / 4);
    Banco b(5);
    CHECK(b.s.dx_baricentro() == 0.0);
    b.s.colpisci(S::carburante, b.a);
    b.s.colpisci(S::carburante, b.a);
    b.avanti(120.0);
    if (b.s.c_e_perdita()) CHECK(b.s.dx_baricentro() != 0.0);
}

TEST_CASE("serbatoi: in sequenza MAN si vuota T0 per primo e il baricentro arretra; chiudendo T1 si prende dai serbatoi dietro e torna avanti (0.72.4)") {
    Banco b;
    b.c.manetta = 1.0;
    const double t1 = b.s.serbatoio_kg(1), t2 = b.s.serbatoio_kg(2), ali = b.s.serbatoio_kg(4);
    b.s.sequenza_manuale(true);
    b.avanti(60.0);
    CHECK(b.s.serbatoio_kg(0) < b.s.serbatoio_kg(1) * 0.5);
    CHECK(b.s.serbatoio_kg(1) == t1);
    CHECK(b.s.serbatoio_kg(2) == t2);
    CHECK(b.s.serbatoio_kg(4) == ali);
    for (int i = 0; i < 600 && b.s.serbatoio_kg(0) > 0.0; ++i) b.avanti(1.0);
    REQUIRE(b.s.serbatoio_kg(0) == 0.0);
    b.avanti(30.0);
    CHECK(b.s.serbatoio_kg(1) < t1);
    const double dx = b.s.dx_baricentro();
    CHECK(dx < -0.05);
    b.s.pompa(1, b.a);   // T1 chiuso: tocca a T2, poco dietro il baricentro
    b.avanti(30.0);
    CHECK(b.s.serbatoio_kg(2) < t2);
    CHECK(b.s.dx_baricentro() > dx);
    // T1 riaperto e in AUT, da qui, in proporzione: non peggiora
    b.s.pompa(1, b.a);
    b.s.sequenza_manuale(false);
    const double dx2 = b.s.dx_baricentro();
    b.avanti(60.0);
    CHECK(std::abs(b.s.dx_baricentro()) <= std::abs(dx2) + 1e-9);
}

TEST_CASE("serbatoi: il fuoco nei vapori fa esplodere prima di un fuoco col pieno; finito il carburante si spegne") {
    bool visto = false;
    for (std::uint64_t k = 1; k < 400 && !visto; ++k) {
        Banco b(k);
        b.s.colpisci(S::carburante, b.a);
        if (!b.s.serbatoio_in_fiamme()) continue;
        visto = true;
        bool esplode = false;
        double t = 0.0;
        while (!esplode && t < 600.0 && b.s.serbatoio_in_fiamme()) {
            b.a.passo(b.c, DT);
            esplode = b.s.passo(b.a, DT);
            t += DT;
        }
        MESSAGE("seme " << k << ": fuoco al serbatoio, " << (esplode ? "esploso" : "spento") << " in " << t << " s");
        CHECK(t > 30.0);
    }
    CHECK(visto);
}

TEST_CASE("compressore: pompaggi, che tolgono spinta e a volte spengono") {
    std::uint64_t seme = 0;
    for (std::uint64_t k = 1; k < 200 && seme == 0; ++k) {
        Banco q(k);
        q.s.colpisci(S::motore1, q.a);
        for (const auto& m : q.s.messaggi())
            if (m.find("COMPRESSORE") != std::string::npos && !q.s.motore(0).fuoco) seme = k;
    }
    REQUIRE(seme > 0);
    Banco b(seme);
    b.c.manetta = 1.0;
    b.s.colpisci(S::motore1, b.a);
    double t = 0.0, spinta_min = 1e18;
    int visti = 0;
    b.avanti(10.0);
    const double spinta = b.a.spinta(0);
    while (t < 200.0 && visti == 0) {
        b.avanti(0.1);
        t += 0.1;
        if (b.s.pompaggio(0)) {
            ++visti;
            b.avanti(0.2);
            spinta_min = std::min(spinta_min, b.a.spinta(0));
        }
    }
    REQUIRE(visti > 0);
    MESSAGE("primo pompaggio a " << t << " s: spinta " << spinta << " → " << spinta_min);
    CHECK(spinta_min < spinta * 0.5);
    CHECK(b.s.vibrazione_motori_g() > 0.0);
}

TEST_CASE("struttura: fusoliera e coda hanno i loro stadi; la coda porta via la stabilità; la fusoliera è la fine") {
    Struttura s(DatiStruttura::carica(DATI + "/aerei/prizrak/struttura.toml"), 11);
    RegoleStruttura r;
    r.difetti = false;
    s.regole(r);
    s.azzera(0.0);
    s.colpo(ZonaStruttura::coda, 0.9);
    CHECK(s.stadio(ZonaStruttura::coda) == Stadio::via_persa);
    s.cedi_per_prova(ZonaStruttura::coda);
    ContributoAero c;
    s.aggiungi_a(c);
    CHECK(c.f_cnb < 0.5);
    CHECK(c.dm < 0.0);
    CHECK_FALSE(s.perduta());
    s.cedi_per_prova(ZonaStruttura::fusoliera);
    CHECK(s.perduta());
    VoloProva v(DATI);
    v.imposta_partenza(50.5, 10.4, 1000.0, 215.0);
    v.struttura().cedi_per_prova(ZonaStruttura::fusoliera);
    v.passo({}, DT);
    CHECK(v.schiantato());
}

TEST_CASE("carrello: una gamba colpita comincia a cedere e col vento si stacca, come pezzo che cade") {
    Configurazione f(DatiConfigurazione::carica(DATI + "/aerei/prizrak/configurazione.toml"));
    ComandiConfigurazione cc;
    cc.carrello_giu = true;
    AriaConfigurazione a;
    a.ias_kmh = 400.0, a.mach = 0.33, a.q = 7500.0;
    for (int i = 0; i < 600; ++i) f.passo(cc, a, DT);
    REQUIRE(f.gamba_bloccata_giu(1));
    f.colpo(4, 0.9);
    CHECK(f.cricca_gamba(1) > 0.0);
    CHECK(f.stato_gamba(1) == StatoGamba::giu);
    double t = 0.0;
    a.ias_kmh = 540.0;
    while (f.stato_gamba(1) != StatoGamba::strappata && t < 3600.0) {
        f.passo(cc, a, DT);
        t += DT;
    }
    MESSAGE("una gamba colpita a 540 km/h regge " << t << " s");
    CHECK(f.stato_gamba(1) == StatoGamba::strappata);
    CHECK(f.pezzi_caduti() >= 1);
}

TEST_CASE("le zone restano: l'ispezione trova, si ripara, i rappezzi reggono meno; una cricca può sfuggire") {
    Struttura s(DatiStruttura::carica(DATI + "/aerei/prizrak/struttura.toml"), 11);
    RegoleStruttura r;
    r.difetti = false;
    s.regole(r);
    s.azzera(0.1);
    s.colpo(ZonaStruttura::deriva_s, 0.5);
    CHECK(s.ore_riparazione() == doctest::Approx(72.0));
    // molto spesso l'ispezione la trova
    const std::string trovata = s.dopo_il_volo(0.9);
    Struttura n(DatiStruttura::carica(DATI + "/aerei/prizrak/struttura.toml"), 11);
    n.regole(r);
    n.azzera(0.1);
    n.riprendi(trovata);
    CHECK(n.resistenza(ZonaStruttura::deriva_s) < 1.0);
    int sfuggite = 0;
    for (int k = 0; k < 400; ++k) {
        Struttura q(DatiStruttura::carica(DATI + "/aerei/prizrak/struttura.toml"), 11);
        q.regole(r);
        q.azzera(0.1);
        q.colpo(ZonaStruttura::deriva_s, 0.5);
        q.riprendi("");
        Struttura w(DatiStruttura::carica(DATI + "/aerei/prizrak/struttura.toml"), 11);
        w.regole(r);
        w.azzera(0.1);
        w.riprendi(q.dopo_il_volo(k / 400.0));
        sfuggite += w.stadio(ZonaStruttura::deriva_s) == Stadio::cricca;
    }
    MESSAGE("cricche sfuggite su 400: " << sfuggite);
    CHECK(sfuggite > 20);
    CHECK(sfuggite < 160);
    // e sul foglio del teatro torna intero
    StatoTeatro t;
    t.sortite = 1;
    StatoTeatro::Macchina m;
    m.numero = 2, m.fatica = 0.12, m.struttura = "4,2,0.1000,0.950;";
    t.flotta.push_back(m);
    const StatoTeatro u = StatoTeatro::da_testo(t.in_testo());
    REQUIRE(u.flotta.size() == 1u);
    CHECK(u.flotta[0].fatica == doctest::Approx(0.12));
    CHECK(u.flotta[0].struttura == "4,2,0.1000,0.950;");
}

TEST_CASE("pezzi: quel che si stacca cade davvero, frenato dall'aria, e a terra è una prova per chi ci sta sotto") {
    VoloProva v(DATI);
    v.imposta_sole(290, 11.0, 50.5, 10.4);
    v.imposta_partenza(50.5, 9.9, 3000.0, 215.0);   // di là dal confine
    v.struttura().cedi_per_prova(ZonaStruttura::ala_est_s);
    v.passo({}, DT);
    CHECK(v.detriti_in_volo() == 1);
    double t = 0.0;
    while (v.detriti_in_volo() > 0 && t < 200.0) {
        v.passo({}, DT);   // anche se l'aereo cade: il pezzo fa la sua strada
        t += DT;
    }
    MESSAGE("a terra in " << t << " s");
    CHECK(v.detriti_a_terra() == 1);
    CHECK(t > 15.0);
    CHECK(v.prove().ha_chiave("frammenti"));
}

TEST_CASE("suoni: il miscelatore somma i brevi una volta sola e tiene gli anelli senza scatti; senza dati tace") {
    Miscelatore m;
    m.carica("uno", std::vector<float>(100, 0.5f));
    m.suona({"uno", 1.0, 1.0});
    m.suona({"che non c'è", 1.0, 1.0});
    CHECK(m.voci_attive() == 1);
    std::vector<float> o(128, 0.0f);
    m.mescola(o.data(), 64);
    CHECK(o[10] == doctest::Approx(0.5f));
    CHECK(o[11] == doctest::Approx(0.5f));   // nel mezzo, uguale a destra e a sinistra
    std::fill(o.begin(), o.end(), 0.0f);
    m.mescola(o.data(), 64);
    CHECK(m.voci_attive() == 0);
    // a destra si sente a destra; forte, il limitatore non fa passare oltre 1
    Miscelatore d;
    d.carica("uno", std::vector<float>(2000, 0.5f));
    d.suona({"uno", 1.0, 1.0, 1.0});
    std::vector<float> p(400, 0.0f);
    d.mescola(p.data(), 200);
    CHECK(std::abs(p[100]) < 0.01f);
    CHECK(p[101] > 0.5f);
    Miscelatore forte;
    forte.carica("uno", std::vector<float>(2000, 1.0f));
    for (int i = 0; i < 5; ++i) forte.suona({"uno", 1.0, 1.0});
    std::vector<float> f(2000, 0.0f);
    forte.mescola(f.data(), 1000);
    for (const float x : f) CHECK(x <= 1.0f);
    // un campione stereo resta stereo
    Miscelatore st;
    std::vector<float> due(400);
    for (std::size_t i = 0; i < due.size(); ++i) due[i] = i % 2 == 0 ? 0.25f : 0.5f;
    st.carica("due", due, 2);
    st.suona({"due", 1.0, 1.0});
    std::vector<float> u(100, 0.0f);
    st.mescola(u.data(), 50);
    CHECK(u[40] == doctest::Approx(0.25f));
    CHECK(u[41] == doctest::Approx(0.5f));
    Miscelatore g;
    g.carica("vento", std::vector<float>(2000, 1.0f));
    StatoSuoni q;
    q.attivo = true, q.vento = 1.0;
    g.stato(q);
    std::vector<float> a(200, 0.0f);
    g.mescola(a.data(), 100);
    CHECK(a[0] < 0.01f);    // sale piano
    CHECK(a[198] > a[0]);
    std::vector<float> b(80000, 0.0f);
    g.mescola(b.data(), 40000);
    CHECK(b.back() == doctest::Approx(0.35f).epsilon(0.1));   // è arrivato, in cabina
}

TEST_CASE("suoni: tutti i file si leggono, tutti hanno la licenza scritta; gli eventi nascono da quel che succede") {
    int n = 0;
    std::string crediti;
    {
        std::ifstream f(DATI + "/suoni/CREDITI.md");
        std::getline(f, crediti, '\0');
    }
    for (const auto& e : std::filesystem::directory_iterator(DATI + "/suoni")) {
        if (e.path().extension() != ".wav") continue;
        CAPTURE(e.path().string());
        std::vector<float> c;
        CHECK(Audio::leggi_wav(e.path().string(), c));
        CHECK(c.size() > 100u);
        CHECK(crediti.find(e.path().filename().string()) != std::string::npos);
        ++n;
    }
    CHECK(n >= 30);
    CHECK(crediti.find("CC0") != std::string::npos);
    // quelli che il gioco chiama ci sono tutti, e a 44,1 kHz
    Miscelatore tutti;
    for (const char* id : {"motore_cabina", "motore_fuori", "postbruciatore", "vento", "respiro", "respiro_forte", "rotolamento", "pioggia", "rotore", "jet_lontano", "cingoli", "sirena", "gomme", "vela", "marker_esterno", "marker_interno",
                           "eiezione", "lancio", "tuono", "boom", "tettuccio", "esplosione", "esplosione_grande", "colpo_metallo", "klunk", "squelch", "carrello", "flap", "aerofreno", "click_leva", "click_tasto", "click_rotativo", "spo_scoperta", "spo_aggancio"}) {
        CAPTURE(id);
        std::vector<float> w;
        int canali = 0;
        CHECK(Audio::leggi_wav(DATI + "/suoni/" + id + ".wav", w, &canali));
        CHECK((canali == 1 || canali == 2));
        CHECK(w.size() > 1000u);
    }
    VoloProva v(DATI);
    v.alla_velocita(400.0);
    ComandiBanco c;
    c.carrello = true;
    v.passo(c, DT);
    c.carrello = false;
    v.passo(c, DT);
    bool carrello = false;
    for (const auto& e : v.suoni_in_coda()) carrello = carrello || e.id == "carrello";
    CHECK(carrello);
    StatoSuoni q;
    v.suoni(q);
    CHECK(q.attivo);
    CHECK(q.vento > 0.0);
    CHECK(v.suoni_in_coda().empty());
    v.struttura().cedi_per_prova(ZonaStruttura::ala_est_s);
    v.passo({}, DT);
    bool botto = false;
    for (const auto& e : v.suoni_in_coda()) botto = botto || e.id == "esplosione";
    CHECK(botto);
}

