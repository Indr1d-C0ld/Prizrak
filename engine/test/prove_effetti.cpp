// Effetti e danno unificati (nodo 74, 0.74.0): le leggi delle testate contro i casi dei dossier 16 e 31, le sagome a componenti, il fuoco di
// Rothermel, le esplosioni secondarie; nella scena, la KAB-500L sulla batteria I-HAWK con la regola accesa e spenta, e il determinismo.

#include <algorithm>
#include <cmath>
#include <tuple>
#include <string>
#include <vector>

#include "danni_mondo.hpp"
#include "danno_componenti.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "grafica/popolamento.hpp"
#include "missione.hpp"
#include "pilota_prova.hpp"
#include "scena_missione.hpp"
#include "volo_prova.hpp"
#include "nucleo/armi.hpp"
#include "nucleo/testate.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
DatiArma arma(const std::string& nome) { return DatiArma::carica(DATI + "/armi/" + nome + ".toml"); }
}  // namespace

TEST_CASE("nodo 74: Fisher, Gurney e Mott sui calcoli del dossier 16") {
    // 16 §2.2: per M/C 1–1,5 la correzione vale 0,70–0,73
    CHECK(fattore_fisher(200.0, 200.0) == doctest::Approx(0.7333).epsilon(1e-3));
    CHECK(fattore_fisher(200.0, 300.0) == doctest::Approx(0.70).epsilon(1e-3));
    // 16 §2.7: FAB-500 1725 m/s, KAB-500L 1844, OFAB-250 1600 (TNT, √(2E) = 2,44)
    CHECK(gurney_cilindro(2.44, 300.0 / 200.0) == doctest::Approx(1725.0).epsilon(0.005));
    CHECK(gurney_cilindro(2.44, 250.0 / 200.0) == doctest::Approx(1844.0).epsilon(0.005));
    CHECK(gurney_cilindro(2.44, 172.0 / 94.0) == doctest::Approx(1600.0).epsilon(0.005));
    // la tabella di Mott: FAB-500 TNT 12/376 mm → M_A 0,071, N0 ≈ 30 000; KAB-500L Comp. B 15/370 → 0,061
    const double ma = mott_ma(3.8, 0.012, 0.376);
    CHECK(ma == doctest::Approx(0.071).epsilon(0.01));
    CHECK(300.0 / (2.0 * ma * ma) == doctest::Approx(30000.0).epsilon(0.02));
    CHECK(mott_ma(2.70, 0.015, 0.370) == doctest::Approx(0.061).epsilon(0.01));
}

TEST_CASE("nodo 74: i quantili di Mott contano tutte le schegge e ne rifanno la massa") {
    const double ma = 0.071, n0 = 30000.0;
    const auto q = quantili_mott(n0, ma, CLASSI_SCHEGGE);
    REQUIRE(q.size() == static_cast<std::size_t>(CLASSI_SCHEGGE));
    double n = 0.0, massa = 0.0, oltre_10g = 0.0;
    for (const auto& k : q) {
        n += k.numero;
        massa += k.numero * k.massa_kg;
        if (k.massa_kg > 0.010) oltre_10g += k.numero;
    }
    CHECK(n == doctest::Approx(n0).epsilon(1e-6));
    CHECK(massa == doctest::Approx(300.0).epsilon(0.15));   // 2·M_A²·N0: la massa del corpo, entro il passo dei quantili
    CHECK(oltre_10g == doctest::Approx(7300.0).epsilon(0.35)); // 16 §2.7: 7300 sopra i 10 g
    // la più grande viene prima, e lo stesso ingresso dà le stesse classi
    CHECK(q.front().massa_kg > q.back().massa_kg);
    CHECK(quantili_mott(n0, ma, CLASSI_SCHEGGE).back().massa_kg == q.back().massa_kg);
}

TEST_CASE("nodo 74: rallentamento delle schegge (16 §9.5 caso 9)") {
    // 10 g a 1700 m/s, a 100 m: 420–480 m/s, energia sopra i 79 J
    const double v = velocita_scheggia(1700.0, 0.010, 100.0, 1.225);
    CHECK(v > 380.0);
    CHECK(v < 520.0);
    CHECK(0.5 * 0.010 * v * v > 79.0);
    // in quota l'aria è più rada: va più lontano
    CHECK(velocita_scheggia(1700.0, 0.010, 100.0, 0.41) > v);
}

TEST_CASE("nodo 74: THOR sui calcoli del dossier 31 §2.2") {
    // spessore perforato, incidenza normale
    CHECK(thor_spessore_mm(Metallo::acciaio_dolce, 0.5, 300.0) == doctest::Approx(0.9).epsilon(0.08));
    CHECK(thor_spessore_mm(Metallo::acciaio_dolce, 10.0, 1200.0) == doctest::Approx(14.3).epsilon(0.02));
    CHECK(thor_spessore_mm(Metallo::acciaio_dolce, 50.0, 1800.0) == doctest::Approx(42.2).epsilon(0.02));
    CHECK(thor_spessore_mm(Metallo::alluminio, 10.0, 1200.0) == doctest::Approx(29.7).epsilon(0.02));
    CHECK(thor_spessore_mm(Metallo::titanio, 10.0, 900.0) == doctest::Approx(14.1).epsilon(0.03));
    // a 45° circa il 40% in meno
    CHECK(thor_spessore_mm(Metallo::acciaio_dolce, 10.0, 1200.0, 45.0) == doctest::Approx(8.7).epsilon(0.03));
    // velocità residua: 10 g dopo 6 mm d'acciaio, 150 / 640 / 1240 m/s arrivando a 700 / 1200 / 1800
    CHECK(thor_residua(Metallo::acciaio_dolce, 6.0, 10.0, 700.0) == doctest::Approx(150.0).epsilon(0.15));
    CHECK(thor_residua(Metallo::acciaio_dolce, 6.0, 10.0, 1200.0) == doctest::Approx(640.0).epsilon(0.03));
    CHECK(thor_residua(Metallo::acciaio_dolce, 6.0, 10.0, 1800.0) == doctest::Approx(1240.0).epsilon(0.03));
    // sotto il limite non passa, oltre 70° rimbalza
    CHECK(thor_residua(Metallo::acciaio_dolce, 20.0, 2.0, 600.0) == 0.0);
    CHECK(thor_residua(Metallo::alluminio, 1.0, 10.0, 2000.0, 75.0) == 0.0);
    // l'equivalenza: un muro di 380 mm di calcestruzzo vale 63 mm d'acciaio (31 §2.3)
    CHECK(380.0 / fattore_acciaio("calcestruzzo") == doctest::Approx(63.0).epsilon(0.01));
    CHECK(fattore_acciaio("sconosciuto") == 1.0);
}

TEST_CASE("nodo 74: Sachs e la nube del combustibile-aria") {
    // a livello del mare Sachs non cambia niente; a 26 kPa (10 km) il soffio è molto più debole (16 §2.3)
    CHECK(sovrappressione_sachs_kpa(30.0, 15.0, 101.325) == doctest::Approx(sovrappressione_kpa(30.0, 15.0)));
    const double s10 = 26.0 / 101.325;   // a parità di Z la pressione è P0/P0 del mare volte quella del mare: circa 4 volte meno
    CHECK(sovrappressione_sachs_kpa(30.0, 15.0 / std::cbrt(s10), 26.0) == doctest::Approx(s10 * sovrappressione_kpa(30.0, 15.0)));
    CHECK(sovrappressione_sachs_kpa(30.0, 15.0, 26.0) < sovrappressione_kpa(30.0, 15.0));
    // la BLU-73: 34 kg, 18 × 2,4 m; ogni misura con la radice cubica della massa
    const Nube b = nube_combustibile(34.0);
    CHECK(b.diametro_m == doctest::Approx(18.0));
    CHECK(b.alto_m == doctest::Approx(2.4));
    const Nube o = nube_combustibile(150.0);
    CHECK(o.diametro_m == doctest::Approx(18.0 * std::cbrt(150.0 / 34.0)));
    // dentro la nube la pressione è la stessa; fuori cala senza salti
    CHECK(pressione_combustibile_kpa(230.0, o, 5.0) == PRESSIONE_NUBE_KPA);
    CHECK(pressione_combustibile_kpa(230.0, o, 0.5 * o.diametro_m + 0.01) == doctest::Approx(PRESSIONE_NUBE_KPA).epsilon(0.02));
    CHECK(pressione_combustibile_kpa(230.0, o, 60.0) < pressione_combustibile_kpa(230.0, o, 30.0));
    CHECK(pressione_combustibile_kpa(230.0, o, 60.0) > sovrappressione_kpa(230.0, 60.0));   // la nube porta il soffio più lontano
}

TEST_CASE("nodo 74: Rothermel sui calcoli del dossier 31 §4.6") {
    CHECK(rothermel_eta_m(0.2) == doctest::Approx(0.66).epsilon(0.02));
    CHECK(rothermel_eta_m(0.4) == doctest::Approx(0.56).epsilon(0.02));
    CHECK(rothermel_eta_m(0.8) == doctest::Approx(0.40).epsilon(0.03));
    CHECK(rothermel_eta_m(1.0) == 0.0);
    const DatiFuoco f = DatiFuoco::carica(DATI + "/danni/fuoco.toml");
    const ModelloFuoco* erba = f.di(1);
    REQUIRE(erba);
    // il riferimento della tabella: 8% d'umidità e 8 km/h a mezza fiamma, in piano
    CHECK(velocita_fuoco_m_min(*erba, 0.08, 8.0 / 3.6, 0.0) == doctest::Approx(26.0).epsilon(1e-9));
    // più vento, più veloce; in salita più veloce; sopra l'umidità d'estinzione fermo
    CHECK(velocita_fuoco_m_min(*erba, 0.08, 5.0, 0.0) > 26.0);
    CHECK(velocita_fuoco_m_min(*erba, 0.08, 8.0 / 3.6, 0.3) > 26.0);
    CHECK(velocita_fuoco_m_min(*erba, 0.13, 5.0, 0.0) == 0.0);
    // a ottobre (secco 0,2) l'erba non porta il fronte, la lettiera di conifere sì, piano
    const double ottobre = f.umidita(0.2, false);
    CHECK(velocita_fuoco_m_min(*erba, ottobre, 2.0, 0.0) == 0.0);
    REQUIRE(f.di(3));
    CHECK(velocita_fuoco_m_min(*f.di(3), ottobre, 0.5, 0.0) > 0.0);
    CHECK(velocita_fuoco_m_min(*f.di(3), ottobre, 0.5, 0.0) < 0.5);
    CHECK(velocita_fuoco_m_min(*f.di(3), f.umidita(1.0, true), 0.5, 0.0) == 0.0);
}

TEST_CASE("nodo 74: tempi di cottura e Poisson rovesciata") {
    CHECK(normale_inversa(0.5) == doctest::Approx(0.0).epsilon(1e-9));
    CHECK(normale_inversa(0.975) == doctest::Approx(1.95996).epsilon(1e-5));
    CHECK(normale_inversa(0.01) == doctest::Approx(-2.32635).epsilon(1e-5));
    // Forrestal: mediana 3 min, 10% a 90 s
    CHECK(tempo_lognormale(180.0, 90.0, 0.5) == doctest::Approx(180.0));
    CHECK(tempo_lognormale(180.0, 90.0, 0.1) == doctest::Approx(90.0).epsilon(1e-6));
    CHECK(poisson_da(0.0, 0.9) == 0);
    CHECK(poisson_da(2.0, std::exp(-2.0) * 0.99) == 0);
    CHECK(poisson_da(2.0, 0.5) == 2);
    CHECK(poisson_da(300.0, 0.5) == 300);
    // il processo secondario: lo stesso oggetto e lo stesso numero d'evento danno lo stesso tempo, qualunque sia il passo
    ProcessoSecondario p;
    p.genere = GenereSecondario::testata;
    p.id = 77;
    p.inizio_s = 100.0;
    const double t0 = p.prossimo(100.0, 1986);
    CHECK(t0 == p.prossimo(100.0, 1986));
    CHECK(t0 > 100.0);
    p.n = 1;
    p.tasso_min = 0.12;
    CHECK(p.prossimo(t0, 1986) > t0);
    p.id = 78;
    p.n = 0;
    CHECK(p.prossimo(100.0, 1986) != t0);
}

TEST_CASE("nodo 74: le testate dei file") {
    // la KAB-500L rivista (29 §5.6): C 180, involucro 180, RE 1,1 → 145 kg; il file tiene i 159 della 0.73
    const DatiArma kab = arma("kab500l");
    CHECK(kab.esplosivo == 159.0);
    const Testata k = Testata::di(kab);
    CHECK(k.tipo == TipoTestata::scoppio);
    CHECK(k.w_aria == doctest::Approx(145.2).epsilon(0.005));
    CHECK(k.w_cratere == doctest::Approx(198.0));
    CHECK(k.schegge());
    // senza RE nel file il TNT resta quello della 0.73, per tutte le armi con l'esplosivo vero
    for (const char* n : {"fab500m62", "fab250m62", "ofab250270", "kh29l", "betab500shp", "kh58", "mim23b"}) {
        const DatiArma d = arma(n);
        CAPTURE(n);
        CHECK(Testata::di(d).w_aria == d.esplosivo);
    }
    // penetranti, incendiarie, combustibile-aria, barre, perforanti, fotografiche
    CHECK(Testata::di(arma("betab500shp")).tipo == TipoTestata::penetrante);
    const Testata z = Testata::di(arma("zab500sh"));
    CHECK(z.tipo == TipoTestata::incendiaria);
    CHECK(z.incendiario_kg > 0.0);
    CHECK_FALSE(z.schegge());
    CHECK(Testata::di(arma("odab500p")).tipo == TipoTestata::combustibile_aria);
    const Testata r = Testata::di(arma("r73"));
    CHECK(r.raggio_barre_m == doctest::Approx(3.5).epsilon(0.01));
    CHECK(Testata::di(arma("bt30gsh")).tipo == TipoTestata::perforante);
    CHECK(Testata::di(arma("fotab10080")).tipo == TipoTestata::nessuna);
    // il MIM-23B: circa 6400 schegge da circa 6 g sopra i 2 km/s
    const Testata m = Testata::di(arma("mim23b"));
    CHECK(m.n0 > 4000.0);
    CHECK(m.n0 < 10000.0);
    CHECK(m.v0 > 1900.0);
}

TEST_CASE("nodo 74: le sagome e il danno a componenti") {
    const Sagome s = Sagome::carica(DATI + "/danni/sagome.toml");
    REQUIRE_FALSE(s.vuoto());
    for (const char* r : {"par", "cwar", "hpi", "bcc", "generatore", "lanciatore", "camion", "carro", "cingolato", "aereo", "mezzo", "cabina", "snello"}) {
        CAPTURE(r);
        CHECK(s.di_ruolo(r));
    }
    CHECK(s.p_innesco("gasolio", 900.0, false) == doctest::Approx(0.02));
    CHECK(s.p_innesco("jp4", 1200.0, false) == doctest::Approx(0.30));
    CHECK(s.p_innesco("benzina", 0.0, true) == doctest::Approx(0.90));

    ScoppioSchegge b;
    b.testata = Testata::di(arma("kab500l"));
    b.v_asse = 300.0;   // la bomba cade in verticale: la fascia è orizzontale
    const Sagoma& camion = *s.trova("camion");
    const Sagoma& carro = *s.trova("carro");
    // un camion a 100 m prende in media qualche scheggia (16 §2.7: «1–2 da almeno 10 g»), a 30 m molte di più
    const ColpiSchegge c100 = schegge_su(b, camion, 100.0, 0.0, 0.0, 10.0, false);
    const ColpiSchegge c30 = schegge_su(b, camion, 30.0, 0.0, 0.0, 10.0, false);
    CHECK(c100.sulla_pelle > 1.0);
    CHECK(c30.sulla_pelle > 5.0 * c100.sulla_pelle);
    // dietro un muro un decimo
    CHECK(schegge_su(b, camion, 30.0, 0.0, 0.0, 10.0, true).sulla_pelle == doctest::Approx(0.1 * c30.sulla_pelle));
    // un carro a 30 m: passano la corazza solo i pezzi più grossi, pochi (31 §2.2: «immune salvo cingoli, ottiche, antenne»); un cingolato
    // d'alluminio ne prende di più, un camion molti di più
    const ColpiSchegge k30 = schegge_su(b, carro, 30.0, 0.0, 0.0, 20.0, false);
    const ColpiSchegge l30 = schegge_su(b, *s.trova("cingolato"), 30.0, 0.0, 0.0, 20.0, false);
    double dentro_carro = 0.0, dentro_cingolato = 0.0;
    for (std::size_t q = 0; q < carro.componenti.size(); ++q)
        if (!carro.componenti[q].esterno) dentro_carro += k30.lambda[q];
    for (std::size_t q = 0; q < s.trova("cingolato")->componenti.size(); ++q)
        if (!s.trova("cingolato")->componenti[q].esterno) dentro_cingolato += l30.lambda[q];
    CHECK(dentro_carro < 0.1);
    CHECK(dentro_cingolato > 3.0 * dentro_carro);
    CHECK(c30.lambda[0] > 3.0 * dentro_carro);
    CHECK(k30.lambda.back() > 0.0);   // le ottiche
    // fuori dalla fascia molte meno: lo stesso camion sotto la bomba, sull'asse
    CHECK(schegge_su(b, camion, 0.0, 0.0, -30.0, 10.0, false).sulla_pelle < 0.2 * c30.sulla_pelle);

    // progressivo e deterministico: lo stesso colpo dà lo stesso esito; i colpi si sommano
    std::vector<StatoComponente> a, a2;
    const EsitoComponenti e1 = s.applica(camion, c30, a, 1986, 5, 1);
    const EsitoComponenti e2 = s.applica(camion, c30, a2, 1986, 5, 1);
    CHECK(e1.totale == e2.totale);
    CHECK(a == a2);
    CHECK(e1.totale > 0);
    int persi = 0;
    for (int ev = 2; ev < 40; ++ev) s.applica(camion, c30, a, 1986, 5, static_cast<std::uint64_t>(ev));
    for (const auto st : a) persi += st == StatoComponente::perso;
    CHECK(persi >= 3);   // a forza di colpi si perde quasi tutto
}

TEST_CASE("nodo 74: il Prizrak in volo contro il MIM-23B, taratura") {
    const Sagome s = Sagome::carica(DATI + "/danni/sagome.toml");
    const Sagoma& g = *s.trova("prizrak");
    ScoppioSchegge b;
    b.testata = Testata::di(arma("mim23b"));
    b.asse = {1.0, 0.0, 0.0};
    b.v_asse = 500.0;
    b.rho = 0.9;
    // il bersaglio nel centro della fascia, a 15 m: i sistemi colpiti attesi sono i 4 della 0.73 (prizrak.toml, colpi_numero)
    const double c = std::atan2(b.testata.v0, b.v_asse);
    const auto sistemi = [&](double r, double ang) {
        const ColpiSchegge k = schegge_su(b, g, r * std::cos(ang), r * std::sin(ang), 0.0, g.area_m2, false);
        double n = 0.0;
        for (std::size_t q = 0; q < g.componenti.size(); ++q)
            if (g.componenti[q].effetto == EffettoComponente::sistema) n += k.lambda[q];
        return n;
    };
    CHECK(sistemi(15.0, c) == doctest::Approx(4.0).epsilon(0.25));
    // davanti, sull'asse, molti meno; e meno lontano
    CHECK(sistemi(15.0, 0.0) < 0.6 * sistemi(15.0, c));
    CHECK(sistemi(50.0, c) < 0.15 * sistemi(15.0, c));
}

TEST_CASE("nodo 74: il cratere dalla profondità dello scoppio (16 §6.1)") {
    // FAB-500, W_cratere 250 kg, terreno agricolo: 5,0 m al contatto, 8,5 a 3 m, camouflet a 6 m
    CHECK(DanniCorpi::diametro_cratere_profondo(250.0, 0.0, 1.0) == doctest::Approx(5.0).epsilon(0.01));
    CHECK(DanniCorpi::diametro_cratere_profondo(250.0, 3.0, 1.0) == doctest::Approx(8.5).epsilon(0.01));
    CHECK(DanniCorpi::diametro_cratere_profondo(250.0, 6.5, 1.0) == 0.0);
    CHECK(DanniCorpi::diametro_cratere_profondo(676.0, 6.0, 1.0) == doctest::Approx(9.7).epsilon(0.02));
    // la KAB-500L rivista dà la stessa conca di prima al contatto (4,7 m)
    CHECK(DanniCorpi::diametro_cratere_profondo(198.0, 0.0, 1.0) == doctest::Approx(DanniCorpi::diametro_cratere(159.0, 1.0)).epsilon(0.01));
}

namespace {
// la batteria della missione colpita sull'HPI dalla testata data; lo stato di ogni elemento
std::vector<int> batteria_colpita(const std::string& arma_nome, double scarto_m) {
    VoloProva v(DATI);
    v.passo({}, 1.0 / 60.0);
    DifesaAerea& d = const_cast<DifesaAerea&>(*v.difesa());
    REQUIRE_FALSE(v.sagome().vuoto());
    d.effetti_074(&v.sagome());
    const auto& hpi = *std::find_if(d.elementi().begin(), d.elementi().end(), [](const ElementoSito& e) { return e.ruolo == "hpi"; });
    const Istanza& i = d.istanze()[hpi.istanza];
    ScoppioSchegge s;
    s.x = i.x + scarto_m, s.y = i.y, s.z = i.z;
    s.v_asse = 290.0;
    s.testata = Testata::di(arma(arma_nome));
    const DanniCorpi classi = DanniCorpi::carica(DATI + "/danni/corpi.toml");
    d.colpo(s, classi, {});
    std::vector<int> stati;
    for (const auto& e : d.elementi()) stati.push_back(e.distrutto ? 2 : e.danneggiato ? 1 : 0);
    return stati;
}
}  // namespace

TEST_CASE("nodo 74, scena: la KAB-500L sull'HPI rompe l'HPI, le schegge arrivano lontano, e tutto si rivede uguale") {
    const std::vector<int> a = batteria_colpita("kab500l", 0.0), b = batteria_colpita("kab500l", 0.0);
    CHECK(a == b);
    VoloProva v(DATI);
    v.passo({}, 1.0 / 60.0);
    const auto& el = v.difesa()->elementi();
    int fuori = 0, toccati = 0;
    for (std::size_t k = 0; k < el.size(); ++k) {
        if (el[k].ruolo == "hpi" && el[k].nome.find("sezione A") != std::string::npos) CHECK(a[k] == 2);
        fuori += a[k] == 2;
        toccati += a[k] >= 1;
    }
    MESSAGE("fuori uso ", fuori, ", toccati ", toccati, " su ", el.size());
    CHECK(fuori >= 2);
    CHECK(toccati > fuori);   // le schegge toccano più di quanto il soffio rompa
    // la stessa bomba 400 m più in là non tocca quasi niente
    const std::vector<int> c = batteria_colpita("kab500l", 400.0);
    int lontano = 0;
    for (const int q : c) lontano += q == 2;
    CHECK(lontano < fuori);
    // la nube dell'ODAB-500P sull'HPI: dentro la nube nessuna cabina regge
    const std::vector<int> o = batteria_colpita("odab500p", 0.0);
    CHECK(o[static_cast<std::size_t>(std::find_if(el.begin(), el.end(), [](const ElementoSito& e) { return e.ruolo == "hpi"; }) - el.begin())] == 2);
}

TEST_CASE("nodo 74, scena: la testata intera sul mondo, col fuoco e le secondarie, si rivede uguale bit per bit; la regola spenta è la 0.73") {
    const auto prova = [&](bool regola) {
        VoloProva v(DATI);
        RegoleVolo r;
        r.effetti_074 = regola;
        v.imposta_regole(r);
        const auto mondo = Popolamento::carica(DATI, v.terreno());
        double x = 0.0, y = 0.0;
        v.terreno().metri(50.555, 9.68, x, y);
        std::vector<Popolamento::CorpoVicino> vicini;
        mondo->corpi_vicini(x, y, 8000.0, vicini);
        Scoppio074 sc;
        sc.schegge.testata = Testata::di(arma("kab500l"));
        sc.schegge.v_asse = 290.0;
        int colpite = 0;
        for (const auto& c : vicini)
            if (colpite < 8 && c.modello->nome.find("Casa unifamiliare") != std::string::npos) {
                sc.schegge.x = c.x + 12.0, sc.schegge.y = c.y, sc.schegge.z = c.z;
                if (regola) v.colpo_mondo(sc.schegge.x, sc.schegge.y, sc.schegge.z, sc.schegge.testata.w_aria, &sc);
                else v.colpo_mondo(sc.schegge.x, sc.schegge.y, sc.schegge.z, 159.0);
                ++colpite;
            }
        REQUIRE(colpite == 8);
        ComandiBanco cb;
        for (int i = 0; i < 1800; ++i) v.passo(cb, 1.0 / 60.0);
        return std::tuple{v.danni_mondo(), v.incendi_vivi(), v.crateri_mondo(), v.impronta()};
    };
    const auto a = prova(true), b = prova(true);
    CHECK(std::get<0>(a) == std::get<0>(b));
    CHECK(std::get<1>(a) == std::get<1>(b));
    CHECK(std::get<3>(a) == std::get<3>(b));
    CHECK(std::get<2>(a) == 8);
    const auto c = prova(false), d = prova(false);
    CHECK(std::get<3>(c) == std::get<3>(d));
}

TEST_CASE("nodo 74, scena: Rothermel nei prati; d'estate col vento il fronte corre, a ottobre l'erba non lo porta") {
    const auto brucia = [](int giorno, double pioggia) {
        VoloProva v(DATI);
        v.imposta_sole(giorno, 12.0, 50.5, 9.7);
        StatoMeteo m;
        m.vento_medio = false;
        m.pioggia_mm_h = pioggia;
        v.imposta_meteo(m);
        for (int r = v.terreno().righe() / 2; r < v.terreno().righe() - 5; ++r)
            for (int c = v.terreno().colonne() / 2; c < v.terreno().colonne() - 5; ++c) {
                bool tutte = true;
                for (int a = -3; a <= 3 && tutte; ++a)
                    for (int b = -3; b <= 3 && tutte; ++b) tutte = v.terreno().suolo_cella(c + a, r + b) == Suolo::prati;
                if (tutte) {
                    v.accendi_cella_prova(v.terreno().x(c), v.terreno().y(r));
                    v.fuoco_prova(30);   // un quarto d'ora
                    return v.celle_arse();
                }
            }
        return -1;
    };
    const int luglio = brucia(196, 0.0), ottobre = brucia(290, 0.0), pioggia = brucia(196, 4.0);
    MESSAGE("prati, celle arse: luglio ", luglio, ", ottobre ", ottobre, ", con la pioggia ", pioggia);
    REQUIRE(luglio > 0);
    CHECK(luglio > 1);
    CHECK(ottobre == 1);
    CHECK(pioggia == 1);
}

TEST_CASE("nodo 74, scena: «Porta aperta» col pilota di prova e i danni veri. Il MIM-23B a 11 m incendia il motore 1, che esplode un minuto dopo") {
    // decisione dell'utente dell'8/11/2026: il riferimento vola con «non ti abbattono»; questo è lo stesso volo coi danni veri
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    m.opzioni_gioco().regole.danni = 0;
    // l'ingaggio fissato: col carico fisso di 1391 kg della 0.74 (regola carico_075 spenta) il volo fino al MIM-23B è quello del nodo 74, e il
    // missile scoppia a 11 m. Col carico vero della 0.75 il volo è un altro e lo stesso missile scoppia a 13 m, senza toccare il motore 2
    m.opzioni_gioco().regole.carico_075 = false;
    m.opzioni_gioco().regole.aggancio_076 = false;   // e senza il vento che «Porta aperta» ha dalla 0.76: col vento la sezione B non lancia
    ComandiBanco c;
    c.conferma = true;
    m.passo(c, 1.0 / 60.0);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo()), 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    REQUIRE_FALSE(m.volo().aereo().carico_missione().attivo);
    double scoppio = -1.0, esploso = -1.0;
    bool fuoco = false, motore2 = false, t1 = false;
    for (const auto& r : m.volo().registro()) {
        if (r.testo == "SCOPPIO MIM-23B A 11 M") scoppio = r.t;
        if (scoppio >= 0.0 && r.t == scoppio) {
            fuoco = fuoco || r.testo == "FUOCO AL MOTORE 1";
            motore2 = motore2 || r.testo.find("MOTORE 2") != std::string::npos;
            t1 = t1 || r.testo.find("SERBATOIO T1") != std::string::npos;
        }
        if (r.testo == "IL MOTORE 1 È ESPLOSO" && esploso < 0.0) esploso = r.t;
    }
    REQUIRE(scoppio > 0.0);
    CHECK(fuoco);
    CHECK(motore2);
    CHECK(t1);
    CHECK(esploso - scoppio == doctest::Approx(60.0).epsilon(0.02));
    CHECK(m.missione().esito() == EsitoMissione::fallita);
}
