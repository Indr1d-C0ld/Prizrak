#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

#include "doctest.h"
#include "nucleo/armi.hpp"
#include "nucleo/terreno.hpp"
#include "scena_replay.hpp"

using namespace prizrak;

// La balistica comune della 0.73 (nodo 73): RK4 a 1/120 s, aria e vento, freni, proietti, contatti, Young, spolette. I numeri attesi vengono da
// tools/armi/traiettorie.py, che rifà lo stesso integratore: devono coincidere. La regola spenta è provata coi nastri di prima.
namespace {
constexpr double G0 = 9.80665;
constexpr double H = 1.0 / 120.0;
constexpr double GRADI = std::numbers::pi / 180.0;
constexpr double KMH = 1.0 / 3.6;
// i numeri di tools/armi/traiettorie.py, sezione 6
constexpr double SHN_T = 7.665259891, SHN_X = 677.7596133, FAB_DERIVA = 18.34117189;
constexpr double OFZ_T1 = 1.05, OFZ_T2 = 2.466666667, OFZ_T3 = 4.491666667, OFZ_V1 = 831.0067023, OFZ_V2 = 600.9887970, OFZ_V3 = 408.0892417;

std::string dati(const std::string& f) { return std::string(PRIZRAK_DATI) + "/armi/" + f; }

const Terreno& suolo() {
    static const Terreno t = Terreno::piatto(301, 500.0, 0.0);
    return t;
}

Ordigno ordigno(const DatiArma& d, double x, double z, double vx, double vz) {
    Ordigno o;
    o.d = &d;
    o.x = x;
    o.z = z;
    o.vx = vx;
    o.vz = vz;
    o.massa = d.massa;
    return o;
}

struct Volo {
    Ordigno o;
    double apice = 0.0;
};
// a passi di 1/120 s fino alla fine, come lo strumento
Volo vola(Ordigno o, const Ambito& a, const Riferimento& rif = {}) {
    Volo v{o, o.z};
    const Riferimento nessuno;
    while (v.o.esito == EsitoOrdigno::in_volo) {
        Balistica::avanza(v.o, H, rif, nessuno, a);
        if (v.o.esito == EsitoOrdigno::in_volo) v.apice = std::max(v.apice, v.o.z);
    }
    return v;
}

// Aereo a velocità costante che tira n g da volo livellato fino alla salita γ (dossier 17 §8.5)
double quota_richiamata(double v, double h0, double n, double gamma_deg) {
    const double dt = 0.001;
    double gamma = 0.0, z = h0;
    while (gamma < gamma_deg * GRADI) {
        gamma += G0 * (n - std::cos(gamma)) / v * dt;
        z += v * std::sin(gamma) * dt;
    }
    return z;
}

// vento costante: le tabelle con due punti uguali
Ambiente vento(double e, double n) {
    Ambiente a;
    a.vento_est = {{0.0, 20000.0}, {e, e}};
    a.vento_nord = {{0.0, 20000.0}, {n, n}};
    return a;
}

// un proietto fino a una distanza lungo x: tempo e stato interpolati, come lo strumento
struct Arrivo {
    double t, v, z, y;
};
Arrivo fino_a(const DatiArma& d, double z0, double v0, double x_fine, const Ambito& a) {
    Ordigno o = ordigno(d, 0.0, z0, v0, 0.0);
    const Riferimento nessuno;
    for (;;) {
        const Ordigno prima = o;
        Balistica::avanza(o, H, nessuno, nessuno, a);
        REQUIRE(o.esito == EsitoOrdigno::in_volo);
        if (o.x >= x_fine) {
            (void)prima;
            return {o.t, std::sqrt(o.vx * o.vx + o.vy * o.vy + o.vz * o.vz), o.z, o.y};
        }
    }
}

// Un corpo per le prove: una scatola da 20 × 20 m alta 10 m al centro del piano, tetto a 10 m
class Casa : public Ostacoli {
public:
    bool primo(const std::array<double, 3>& a, const std::array<double, 3>& b, Urto& u) const override {
        if (a[2] > 10.0 && b[2] <= 10.0) {
            const double f = (a[2] - 10.0) / (a[2] - b[2]);
            const double x = a[0] + (b[0] - a[0]) * f, y = a[1] + (b[1] - a[1]) * f;
            if (std::abs(x) <= 10.0 && std::abs(y) <= 10.0) {
                u.f = f, u.x = x, u.y = y, u.z = 10.0;
                u.superficie = Superficie::tetto;
                u.spessore = 0.2, u.s_young = 1.5, u.pavimento = 0.0;
                return true;
            }
        }
        return false;
    }
};

DatiArma carica_in(const std::string& testo) {
    const std::string p = (std::filesystem::temp_directory_path() / "prizrak_arma_prova.toml").string();
    std::ofstream(p) << testo;
    return DatiArma::carica(p);
}
}  // namespace

TEST_CASE("balistica: i file del lotto si leggono, con le chiavi del dossier 29 controllate") {
    std::vector<std::string> nomi;
    for (const auto& e : std::filesystem::directory_iterator(std::string(PRIZRAK_DATI) + "/armi"))
        if (e.path().extension() == ".toml" && !file_di_cannone(e.path().string())) nomi.push_back(e.path().filename().string());   // gsh301.toml è il cannone (nodo 79)
    std::sort(nomi.begin(), nomi.end());
    CHECK(nomi.size() >= 40);
    int proietti = 0, frenate = 0;
    for (const auto& n : nomi) {
        CAPTURE(n);
        const DatiArma d = DatiArma::carica(dati(n));
        CHECK(d.massa >= d.massa_vuota);
        CHECK(d.diametro > 0.0);
        CHECK_FALSE(d.famiglia.empty());
        CHECK(d.anno_servizio >= 1950);
        CHECK(d.anno_servizio <= 1987);   // il lotto è per il 1983–89 (date vere: dossier 29 §12)
        CHECK(d.cd(0.5) > 0.0);
        if (d.tipo == TipoArma::proietto) {
            ++proietti;
            CHECK(d.v0 > 500.0);
        }
        if (d.tipo == TipoArma::frenata) {
            ++frenate;
            CHECK(d.frenata.presente);
        }
        CHECK(n.find("rbk") == std::string::npos);   // cassette fuori dal lotto
        CHECK(n.find("r27t") == std::string::npos);
        CHECK(n.find("r24") == std::string::npos);
    }
    CHECK(proietti >= 5);   // GSh-301 e M61
    CHECK(frenate >= 5);
    // la KAB della 0.73 e quella della 0.72
    const DatiArma kab = DatiArma::carica(dati("kab500l.toml")), kab072 = DatiArma::carica(dati("kab500l.toml"), true);
    CHECK(kab.massa == 534.0);
    CHECK(kab072.massa == 525.0);
    CHECK(kab072.finestra.corto(20.0) == doctest::Approx(-2750.0));
    CHECK(kab.sp.tipo == TipoSpoletta::impatto);
    CHECK(kab.sp.armamento_s == kab.ritardo);   // senza [spoletta]: armata col ritardo della guida, come la 0.72
}

TEST_CASE("balistica: un file sbagliato si ferma con la chiave che non va") {
    const std::string base = "nome = \"X\"\nmassa_kg = 100.0\ndiametro_m = 0.3\ncd_mach = [0.0, 1.0]\ncd = [0.3, 0.5]\n";
    CHECK_NOTHROW(carica_in(base + "tipo = \"bomba\"\nfamiglia = \"uso_generale\"\ndata_servizio = \"1984-04-14\"\n"));
    CHECK_THROWS_WITH_AS(carica_in(base + "tipo = \"razzo\"\n"), doctest::Contains("tipo"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "famiglia = \"cassetta\"\n"), doctest::Contains("famiglia"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "data_servizio = \"84\"\n"), doctest::Contains("data_servizio"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "data_servizio = \"1984-13-01\"\n"), doctest::Contains("data_servizio"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "tipo = \"frenata\"\n"), doctest::Contains("frenata"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "tipo = \"bomba\"\n[frenata]\narea_m2 = 6.0\ncd = 0.6\n"), doctest::Contains("frenata"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "per_baia = \"3\"\n"), doctest::Contains("per_baia"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "[guida]\ntipo = \"radar_attivo\"\n"), doctest::Contains("guida.tipo"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "[guida]\ntipo = \"comando_vista\"\n"), doctest::Contains("operatore"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "[spoletta]\ntipo = \"ritardo\"\n"), doctest::Contains("ritardo_s"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "[spoletta]\ntipo = \"prossimita\"\n"), doctest::Contains("raggio_m"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "tipo = \"proietto\"\n"), doctest::Contains("v0_m_s"), std::runtime_error);
    CHECK_THROWS_WITH_AS(carica_in(base + "massa_vuota_kg = 200.0\n"), doctest::Contains("vuoto"), std::runtime_error);
    // le guide nuove si leggono ma non guidano
    const DatiArma ir = carica_in(base + "tipo = \"missile\"\n[guida]\ntipo = \"ir\"\ninseguimento_deg_s = 60.0\naggancio = \"prima\"\n");
    CHECK(ir.guida == TipoGuida::ir);
    CHECK_FALSE(guida_attiva(ir.guida));
    CHECK(ir.inseguimento == 60.0);
}

TEST_CASE("balistica: traiettorie della KAB-500L con RK4 come lo strumento (dossier 17 §8.5)") {
    const DatiArma kab = DatiArma::carica(dati("kab500l.toml"));
    const Ambito a{&suolo()};
    const double v = 950.0 * KMH;
    // livellato da 1000 m: 3,55 km in 14,7 s nel dossier; lo strumento 3558,053 m in 14,6898 s
    const Volo l = vola(ordigno(kab, 0.0, 1000.0, v, 0.0), a);
    CHECK(l.o.esito == EsitoOrdigno::esploso_impatto);
    CHECK(l.o.superficie == Superficie::suolo);
    CHECK(l.o.ex == doctest::Approx(3558.0531).epsilon(1e-7));
    CHECK(l.o.t == doctest::Approx(14.689838).epsilon(1e-7));
    // la cabrata della slice: 4,57 km, 20,5 s, apice 649 m; lo strumento 4579,539 m, 20,4718 s, 649,20 m
    const double zr = quota_richiamata(v, 120.0, 4.0, 20.0);
    const Volo c = vola(ordigno(kab, 0.0, zr, v * std::cos(20.0 * GRADI), v * std::sin(20.0 * GRADI)), a);
    CHECK(c.o.ex == doctest::Approx(4579.5394).epsilon(1e-6));
    CHECK(c.o.t == doctest::Approx(20.471766).epsilon(1e-6));
    CHECK(c.apice == doctest::Approx(649.1952).epsilon(1e-6));
    // l'indice di sgancio usa lo stesso integratore
    double tb = 0.0;
    const auto p = Balistica::impatto_balistico(kab, {0.0, 0.0, zr}, {v * std::cos(20.0 * GRADI), 0.0, v * std::sin(20.0 * GRADI)}, a, &tb);
    CHECK(p[0] == doctest::Approx(c.o.ex).epsilon(0.002));
    CHECK(tb == doctest::Approx(c.o.t).epsilon(0.005));
    // guidata: laser 12 s prima dell'impatto su un punto a 4,6 km, e spostato di ±200 m: dentro il CEP del dossier 03
    for (const double scarto : {0.0, -200.0, 200.0}) {
        CAPTURE(scarto);
        Ordigno g = ordigno(kab, 0.0, zr, v * std::cos(20.0 * GRADI), v * std::sin(20.0 * GRADI));
        const Riferimento macchia{true, 4600.0 + scarto, 0.0, 0.0, 0.0, 0.0, 0.0};
        const Riferimento nessuno;
        while (g.esito == EsitoOrdigno::in_volo) Balistica::avanza(g, 1.0 / 60.0, g.t >= c.o.t - 12.0 ? macchia : nessuno, nessuno, a);
        CHECK(g.esito == EsitoOrdigno::esploso_impatto);
        CHECK(std::hypot(g.ex - macchia.x, g.ey) < 7.0);
    }
}

TEST_CASE("balistica: il MIM-23B con RK4 vola come alla 0.72 (dossier 04 §2.13)") {
    const DatiArma hawk = DatiArma::carica(dati("mim23b.toml"));
    const Ambito a{&suolo()};
    // contro un bersaglio a 10 km di quota che si avvicina a 250 m/s, lanciato come nelle prove della 0.72: dove scoppia e quando
    const double quota = 10000.0, vb = 250.0, d_suolo = 46000.0;
    double t_stima = std::hypot(d_suolo, quota) / 700.0, mx = d_suolo;
    for (int i = 0; i < 3; ++i) {
        mx = d_suolo - vb * t_stima;
        t_stima = std::hypot(mx, quota) / 700.0;
    }
    const double el = std::max(std::atan2(quota, mx) / GRADI + 5.0, 10.0) * GRADI;
    const auto lancia = [&](bool rk4) {
        Ordigno o = ordigno(hawk, 0.0, 3.0, 30.0 * std::cos(el), 30.0 * std::sin(el));
        double mach = 0.0;
        const double h = rk4 ? H : 1.0 / 240.0;
        while (o.esito == EsitoOrdigno::in_volo) {
            const Riferimento rif{true, d_suolo - vb * o.t, 0.0, quota, -vb, 0.0, 0.0};
            Riferimento b = rif;
            b.x = d_suolo - vb * (o.t + h);
            if (rk4) Balistica::avanza(o, h, rif, b, a);
            else Balistica::avanza(o, h, rif, b, suolo());
            mach = std::max(mach, std::sqrt(o.vx * o.vx + o.vz * o.vz) / isa(o.z).a);
        }
        return std::pair{o, mach};
    };
    const auto [o, mach] = lancia(true);
    const auto [v, mach_072] = lancia(false);
    const double incontro = std::hypot(o.ex, o.ez);
    MESSAGE("MIM-23B RK4: scoppio a ", incontro, " m dopo ", o.t, " s, Mach massimo ", mach, ", passaggio a ", o.distanza_minima, " m; alla 0.72 a ",
            std::hypot(v.ex, v.ez), " m dopo ", v.t, " s, Mach ", mach_072);
    CHECK(o.esito == EsitoOrdigno::esploso_prossimita);
    CHECK(o.distanza_minima <= hawk.raggio_spoletta);
    CHECK(o.t == doctest::Approx(v.t).epsilon(0.01));             // lo stesso volo della 0.72, a meno dell'integratore
    CHECK(incontro == doctest::Approx(std::hypot(v.ex, v.ez)).epsilon(0.005));
    CHECK(incontro / o.t == doctest::Approx(700.0).epsilon(0.10));   // 700 m/s medi (dossier 04 §2.13)
    CHECK(mach == doctest::Approx(2.5).epsilon(0.08));
}

TEST_CASE("balistica: la frenata contro la bomba libera (dossier 17 §2.3)") {
    const DatiArma shn = DatiArma::carica(dati("fab500shn.toml"));
    DatiArma libera = shn;
    libera.frenata.presente = false;
    const Ambito a{&suolo()};
    const double v = 950.0 * KMH;
    const Volo f = vola(ordigno(shn, 0.0, 150.0, v, 0.0), a), l = vola(ordigno(libera, 0.0, 150.0, v, 0.0), a);
    const auto angolo = [](const Ordigno& o) { return std::asin(-o.vz / o.v_impatto) / GRADI; };
    MESSAGE("frenata: ", f.o.t, " s, ", f.o.ex, " m, ", angolo(f.o), "°, ", f.o.v_impatto, " m/s; aereo ", v * f.o.t - f.o.ex, " m avanti");
    MESSAGE("libera: ", l.o.t, " s, ", l.o.ex, " m; aereo ", v * l.o.t - l.o.ex, " m avanti");
    // il dossier: 7,8 s, 790 m, 52°, 44 m/s, l'aereo 1,25 km avanti; senza paracadute solo 60 m
    CHECK(f.o.t == doctest::Approx(7.8).epsilon(0.15));
    CHECK(f.o.ex == doctest::Approx(790.0).epsilon(0.15));
    CHECK(angolo(f.o) == doctest::Approx(52.0).epsilon(0.15));
    CHECK(f.o.v_impatto == doctest::Approx(44.0).epsilon(0.15));
    CHECK(v * f.o.t - f.o.ex == doctest::Approx(1250.0).epsilon(0.15));
    CHECK(v * l.o.t - l.o.ex < 90.0);
    CHECK(f.o.t > l.o.t + 1.5);
    // lo strumento
    CHECK(f.o.t == doctest::Approx(SHN_T).epsilon(1e-5));
    CHECK(f.o.ex == doctest::Approx(SHN_X).epsilon(1e-5));
    // un paracadute che non si apre, dal seme: con p_mancata = 1 è la bomba libera
    DatiArma guasta = shn;
    guasta.frenata.p_mancata = 1.0;
    const Volo g = vola(ordigno(guasta, 0.0, 150.0, v, 0.0), a);
    CHECK(g.o.t == doctest::Approx(l.o.t).epsilon(1e-12));
}

TEST_CASE("balistica: il vento sposta tutte le traiettorie, con la regola del ritardo (dossier 31 §7.3)") {
    const DatiArma fab = DatiArma::carica(dati("fab500m62.toml"));
    const Ambiente w = vento(0.0, 10.0);
    const Ambito a{&suolo(), &w};
    const double v0 = 800.0 * KMH;
    const Volo r = vola(ordigno(fab, 0.0, 3000.0, v0, 0.0), a);
    const double regola = 10.0 * (r.o.t - r.o.ex / v0);
    MESSAGE("FAB-500 M-62 da 3000 m: ", r.o.t, " s, ", r.o.ex, " m, deriva ", r.o.ey, " m, regola ", regola);
    CHECK(r.o.ey == doctest::Approx(regola).epsilon(1e-6));   // la resistenza sta lungo l'aria relativa: la regola è esatta
    CHECK(r.o.ey == doctest::Approx(FAB_DERIVA).epsilon(1e-5));
    CHECK(r.o.ey > 15.0);
    // senza vento niente deriva; col vento in coda va più lontano
    const Volo calma = vola(ordigno(fab, 0.0, 3000.0, v0, 0.0), Ambito{&suolo()});
    CHECK(calma.o.ey == 0.0);
    const Ambiente coda = vento(10.0, 0.0);
    CHECK(vola(ordigno(fab, 0.0, 3000.0, v0, 0.0), Ambito{&suolo(), &coda}).o.ex > calma.o.ex + 20.0);
    // e il tempo caratteristico sovietico: 20,40 s da 2000 m a 40 m/s (dossier 29 §6.2)
    CHECK(vola(ordigno(fab, 0.0, 2000.0, 40.0, 0.0), Ambito{&suolo()}).o.t == doctest::Approx(20.40).epsilon(0.005));
    // l'aria vera: a 30 °C la bomba va più lontano che a −10 °C (dossier 07 §7.4)
    Ambiente caldo, freddo;
    caldo.temperatura = {{0.0, 11000.0}, {303.15, 231.65}};
    freddo.temperatura = {{0.0, 11000.0}, {263.15, 191.65}};
    CHECK(vola(ordigno(fab, 0.0, 3000.0, v0, 0.0), Ambito{&suolo(), &caldo}).o.ex > vola(ordigno(fab, 0.0, 3000.0, v0, 0.0), Ambito{&suolo(), &freddo}).o.ex + 10.0);
}

TEST_CASE("balistica: il proietto del GSh-301 a 1, 2 e 3 km, e la sua deriva") {
    const DatiArma ofz = DatiArma::carica(dati("ofz30gsh.toml"));
    const Ambito a{&suolo()};
    const double vb = ofz.v0 + 800.0 * KMH;
    const double t_att[] = {OFZ_T1, OFZ_T2, OFZ_T3}, v_att[] = {OFZ_V1, OFZ_V2, OFZ_V3};
    for (int k = 1; k <= 3; ++k) {
        CAPTURE(k);
        const Arrivo r = fino_a(ofz, 1000.0, vb, k * 1000.0, a);
        MESSAGE(k, " km: ", r.t, " s, ", r.v, " m/s, caduta ", 1000.0 - r.z, " m");
        CHECK(r.t == doctest::Approx(t_att[k - 1]).epsilon(1e-6));
        CHECK(r.v == doctest::Approx(v_att[k - 1]).epsilon(1e-6));
    }
    // la taratura del dossier 29 §3.2: al livello del mare, V0 980 m/s, a 2000 m in 2,9 s e a 472 m/s
    static const Terreno basso = Terreno::piatto(301, 500.0, -400.0);
    const Arrivo m = fino_a(ofz, 0.0, 980.0, 2000.0, Ambito{&basso});
    CHECK(m.t == doctest::Approx(2.9).epsilon(0.05));
    CHECK(m.v == doctest::Approx(472.0).epsilon(0.05));
    // 10 m/s di vento traverso su 1000 m: circa 2,5 m (dossier 31 §7.3)
    const Ambiente w = vento(0.0, 10.0);
    const Arrivo d = fino_a(ofz, 1000.0, 870.0, 1000.0, Ambito{&suolo(), &w});
    CHECK(d.y == doctest::Approx(2.5).epsilon(0.4));
}

TEST_CASE("balistica: una raffica di 300 colpi in un contenitore a ordine fisso") {
    const DatiArma ofz = DatiArma::carica(dati("ofz30gsh.toml")), br = DatiArma::carica(dati("br30gsh.toml"));
    const Ambito a{&suolo()};
    Proietti p;
    const int t_ofz = p.tipo(&ofz), t_br = p.tipo(&br);
    CHECK(p.tipo(&ofz) == t_ofz);
    std::vector<ColpoProietto> arrivati;
    // 25 colpi al secondo per 12 s, in picchiata a 30° da 600 m; il nastro OFZ, OFZ, BR (dossier 29 §3.2)
    int sparati = 0;
    for (int passo = 0; passo < 60 * 30; ++passo) {
        if (passo < 60 * 12 && passo % 2 == 0 && sparati < 300) {
            const double v = 870.0 + 222.0, x = 222.0 * passo / 60.0;
            p.spara(sparati % 3 == 2 ? t_br : t_ofz, {x, 0.0, 600.0}, {v * std::cos(30.0 * GRADI), 0.0, -v * std::sin(30.0 * GRADI)});
            ++sparati;
        }
        p.avanza(1.0 / 60.0, a, arrivati);
    }
    CHECK(sparati == 300);
    CHECK(p.in_volo() == 0);
    REQUIRE(arrivati.size() == 300);
    for (std::size_t i = 1; i < arrivati.size(); ++i) CHECK(arrivati[i].id > arrivati[i - 1].id);   // arrivano nell'ordine di sparo
    for (const auto& c : arrivati) {
        CHECK(c.superficie == Superficie::suolo);
        CHECK(c.esito == EsitoOrdigno::esploso_impatto);   // da 1200 m di volo sono armati
    }
}

TEST_CASE("balistica: penetrazione di Young sui casi del dossier 16 §2.9") {
    const auto area = [](double d) { return std::numbers::pi * d * d / 4.0; };
    CHECK(young_percorso(500.0, area(0.4), 290.0, 12.0, 0.76) == doctest::Approx(14.0).epsilon(0.08));
    CHECK(young_percorso(500.0, area(0.4), 290.0, 8.0, 0.76) == doctest::Approx(9.4).epsilon(0.08));
    CHECK(young_percorso(534.0, area(0.4), 330.0, 10.0, 0.80) == doctest::Approx(15.0).epsilon(0.08));
    CHECK(young_percorso(500.0, area(0.4), 290.0, 0.9, 0.76) == doctest::Approx(1.1).epsilon(0.08));
    CHECK(young_percorso(520.0, area(0.35), 330.0, 0.9, 0.86) == doctest::Approx(1.7).epsilon(0.08));
    CHECK(young_percorso(424.0, area(0.325), 257.0, 1.3, 0.86) == doctest::Approx(1.8).epsilon(0.08));
    // lo strumento
    CHECK(young_percorso(500.0, area(0.4), 290.0, 12.0, 0.76) == doctest::Approx(14.1006).epsilon(1e-5));
    // sotto 61 m/s vale la forma col logaritmo (le due forme di Young non si raccordano: a 61 m/s saltano del 15%)
    CHECK(young_percorso(513.0, area(0.45), 47.0, 12.0, 0.8) ==
          doctest::Approx(0.0008 * 12.0 * 0.8 * std::pow(513.0 / area(0.45), 0.7) * std::log(1.0 + 2.15e-4 * 47.0 * 47.0)));
    // le correzioni per i penetratori leggeri
    CHECK(young_percorso(0.39, area(0.03), 800.0, 1.5, 0.8) < young_percorso(400.0, area(0.03) * 1000.0, 800.0, 1.5, 0.8));
    // la penetrabilità dei suoli del teatro: campi più morbidi della roccia
    CHECK(s_young_suolo(static_cast<int>(Suolo::campi)) > s_young_suolo(static_cast<int>(Suolo::roccia)));
}

TEST_CASE("balistica: impatto sul tetto e sull'acqua, con le spolette a impatto e a ritardo") {
    const DatiArma kab = DatiArma::carica(dati("kab500l.toml"));
    const Casa casa;
    const Ambito a{&suolo(), nullptr, &casa};
    // cade dritta sulla casa: con la spoletta a impatto scoppia sul tetto, non dentro (fino alla 0.72 attraversava il tetto)
    Ordigno o = ordigno(kab, 0.0, 300.0, 0.0, -150.0);
    const Volo i = vola(o, a);
    CHECK(i.o.esito == EsitoOrdigno::esploso_impatto);
    CHECK(i.o.superficie == Superficie::tetto);
    CHECK(i.o.ez == doctest::Approx(10.0));
    CHECK_FALSE(i.o.dentro);
    // a ritardo passa il tetto: con 5 ms scoppia dentro la casa, con 100 ms sotto il pavimento
    DatiArma r = kab;
    r.sp.tipo = TipoSpoletta::ritardo;
    r.sp.ritardo = 0.005;
    const Volo dentro = vola(ordigno(r, 0.0, 300.0, 0.0, -150.0), a);
    CHECK(dentro.o.esito == EsitoOrdigno::esploso_impatto);
    CHECK(dentro.o.superficie == Superficie::tetto);
    CHECK(dentro.o.dentro);
    CHECK(dentro.o.ez < 10.0);
    CHECK(dentro.o.ez > 0.0);
    r.sp.ritardo = 0.1;
    const Volo sotto = vola(ordigno(r, 0.0, 300.0, 0.0, -150.0), a);
    CHECK(sotto.o.dentro);
    CHECK(sotto.o.ez < 0.0);
    CHECK(sotto.o.profondita > 1.0);
    CHECK(sotto.o.t == doctest::Approx(i.o.t + 0.1).epsilon(0.01));
    MESSAGE("a ritardo: 5 ms a ", dentro.o.ez, " m; 100 ms a ", sotto.o.ez, " m, ", sotto.o.profondita, " m sotto il pavimento");   // scoppia quando scatta la spoletta, non prima
    // a fianco della casa tocca il suolo
    const Volo prato = vola(ordigno(kab, 50.0, 300.0, 0.0, -150.0), a);
    CHECK(prato.o.superficie == Superficie::suolo);
    CHECK(prato.o.ez == doctest::Approx(0.0));
    // a ritardo nel prato entra per metri, meno del percorso di Young (il percorso piega)
    const Volo nel = vola(ordigno(r, 50.0, 300.0, 0.0, -150.0), a);
    CHECK(nel.o.profondita > 2.0);
    CHECK(nel.o.profondita < young_percorso(kab.massa, std::numbers::pi * 0.04, nel.o.v_impatto, s_young_suolo(1), kab.naso));
    // l'acqua: a impatto scoppia sulla superficie; a ritardo affonda, al massimo fino al fondo
    static const Terreno lago = Terreno::piatto(301, 500.0, 0.0, Suolo::acqua);
    const Volo acqua = vola(ordigno(kab, 0.0, 300.0, 100.0, -150.0), Ambito{&lago});
    CHECK(acqua.o.superficie == Superficie::acqua);
    CHECK(acqua.o.esito == EsitoOrdigno::esploso_impatto);
    CHECK(acqua.o.ez == doctest::Approx(0.0));
    const Volo affonda = vola(ordigno(r, 0.0, 300.0, 100.0, -150.0), Ambito{&lago});
    CHECK(affonda.o.superficie == Superficie::acqua);
    CHECK(affonda.o.profondita > 0.5);
    CHECK(affonda.o.profondita <= 3.0 + 1e-9);
    MESSAGE("in acqua a ritardo: ", affonda.o.profondita, " m; nel prato: ", nel.o.profondita, " m");
    // prima di armarsi è inerte: la KAB si arma dopo il ritardo della guida, 1 s
    const Volo inerte = vola(ordigno(kab, 0.0, 30.0, 0.0, -150.0), a);
    CHECK(inerte.o.esito == EsitoOrdigno::inerte);
}

TEST_CASE("balistica: spolette a quota col leader, a prossimità e l'autodistruzione") {
    const Ambito a{&suolo()};
    // la FAB-500ShL scoppia quando il leader, 5 m sul cavo, tocca: circa 5·sin(angolo) sopra il suolo (dossier 29 §7)
    const DatiArma shl = DatiArma::carica(dati("fab500shl.toml"));
    const Volo q = vola(ordigno(shl, 0.0, 150.0, 950.0 * KMH, 0.0), a);
    CHECK(q.o.esito == EsitoOrdigno::esploso_impatto);
    CHECK(q.o.superficie == Superficie::nessuna);
    const double v = std::sqrt(q.o.vx * q.o.vx + q.o.vz * q.o.vz), sin_g = -q.o.vz / v;
    CHECK(q.o.ez == doctest::Approx(std::max(shl.sp.quota, shl.frenata.leader * sin_g)).epsilon(0.05));
    MESSAGE("FAB-500ShL: scoppio a ", q.o.ez, " m, dopo ", q.o.t, " s, a ", std::asin(sin_g) / GRADI, "°");
    CHECK(q.o.ez > 2.0);
    CHECK(q.o.ez < 5.5);
    // prossimità: un MIM-23B contro un bersaglio fermo davanti, scoppia entro il raggio
    const DatiArma hawk = DatiArma::carica(dati("mim23b.toml"));
    Ordigno m = ordigno(hawk, 0.0, 5000.0, 600.0, 0.0);
    const Riferimento b{true, 3000.0, 0.0, 5004.0, 0.0, 0.0, 0.0};
    while (m.esito == EsitoOrdigno::in_volo) Balistica::avanza(m, 1.0 / 60.0, b, b, a);
    CHECK(m.esito == EsitoOrdigno::esploso_prossimita);
    CHECK(m.distanza_minima <= hawk.raggio_spoletta);
    // autodistruzione: la R-60M dopo 25 s scoppia in aria (dossier 29 §4.1)
    const DatiArma r60 = DatiArma::carica(dati("r60m.toml"));
    REQUIRE(r60.sp.autodistruzione > 0.0);
    Ordigno s = ordigno(r60, 0.0, 9000.0, 250.0, 0.0);
    const Volo au = vola(s, a);
    CHECK(au.o.esito == EsitoOrdigno::autodistrutto);
    CHECK(au.o.t == doctest::Approx(r60.sp.autodistruzione).epsilon(0.01));
}

TEST_CASE("balistica: due corse uguali bit per bit") {
    const DatiArma kab = DatiArma::carica(dati("kab500l.toml")), shn = DatiArma::carica(dati("fab500shn.toml")), ofz = DatiArma::carica(dati("ofz30gsh.toml"));
    DatiArma guasta = shn;
    guasta.frenata.p_mancata = 0.5;
    Ambiente w;
    w.temperatura = {{0.0, 3000.0, 11000.0}, {280.0, 265.0, 218.0}};
    w.vento_est = {{0.0, 10.0, 1000.0, 10000.0}, {2.0, 4.0, 9.0, 30.0}};
    w.vento_nord = {{0.0, 10.0, 1000.0, 10000.0}, {-1.0, -3.0, -6.0, -12.0}};
    const Casa casa;
    const auto corsa = [&] {
        std::vector<double> fuori;
        const Ambito a{&suolo(), &w, &casa};
        const Riferimento macchia{true, 3000.0, 200.0, 0.0, 0.0, 0.0, 0.0}, nessuno;
        Ordigno g = ordigno(kab, 0.0, 3000.0, 250.0, 0.0);
        while (g.esito == EsitoOrdigno::in_volo) Balistica::avanza(g, 1.0 / 60.0, g.t > 8.0 ? macchia : nessuno, nessuno, a);
        fuori.insert(fuori.end(), {g.ex, g.ey, g.ez, g.t});
        for (std::uint64_t seme = 1; seme <= 8; ++seme) {
            Ordigno f = ordigno(guasta, 0.0, 200.0, 260.0, 0.0);
            f.seme = seme;
            const Volo v = vola(f, a);
            fuori.insert(fuori.end(), {v.o.ex, v.o.ey, v.o.t});
        }
        Proietti p;
        const int t = p.tipo(&ofz);
        std::vector<ColpoProietto> arr;
        for (int i = 0; i < 200; ++i) {
            p.spara(t, {0.0, 0.0, 800.0}, {1000.0, 5.0 * std::sin(i * 0.1), -300.0});
            p.avanza(1.0 / 60.0, a, arr);
        }
        while (p.in_volo() > 0) p.avanza(1.0 / 60.0, a, arr);
        for (const auto& c : arr) fuori.insert(fuori.end(), {c.x, c.y, c.z, c.t});
        return fuori;
    };
    const std::vector<double> uno = corsa(), due = corsa();
    REQUIRE(uno.size() == due.size());
    CHECK(std::memcmp(uno.data(), due.data(), uno.size() * sizeof(double)) == 0);
    // e i freni guasti dal seme: qualcuno sì e qualcuno no
    std::vector<double> tempi;
    for (std::size_t i = 4; i < 4 + 8 * 3; i += 3) tempi.push_back(uno[i + 2]);
    CHECK(*std::min_element(tempi.begin(), tempi.end()) < 0.85 * *std::max_element(tempi.begin(), tempi.end()));
}

TEST_CASE("balistica: con la regola spenta i nastri di prima restano fedeli (KAB-500L e MIM-23B della 0.72)") {
    // il nastro della regia è della 0.67: la regola si spegne da sola, e il volo torna bit per bit
    const RegistroComandi n = RegistroComandi::carica(std::string(PRIZRAK_DATI) + "/regia/porta_aperta.prz");
    REQUIRE(n.testa.versione == "0.67.0");
    ScenaReplay r(PRIZRAK_DATI, n);
    r.completa();
    CHECK_FALSE(r.divergenza());
    CHECK_FALSE(r.dal_vivo().volo().regole().balistica_073);
}
