#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "caccia.hpp"
#include "doctest.h"
#include "nucleo/terreno.hpp"
#include "quadro_radar.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Correzione 0.102.2 (docs/07 §6; docs/09 D91, richiesta dell'utente del 14/12/2026). Regola allarme_01022.
// Nel copione dei segnali sull'Hunsrück, in pace, coi radar della 0.102.1, la prima coppia di Wildenrath prende il contatto a 257 s e non
// arriva: a 649 s l'aereo di linea LUFTHANSA 160 (codice 2204) passa a meno di 1,5 km dall'eco del Prizrak, il quadro NATO mette l'eco senza
// risposta sotto la sua etichetta e la fa rinascere a 650 s con un numero nuovo (la «fusione» del quadro, STIMA, che resta). La traccia nuova ha
// come prima battuta quella data da un altro radar a 640,5 s, prima della sparizione (648 s): chi guida i caccia la scartava come «un altro
// aereo, più vecchio, lì vicino» (nata più di 5 s prima della sparizione). La pratica restava senza traccia fino a 948 s (i suoi 300 s), la
// coppia rientrava senza dire niente e ne partiva un'altra da Wildenrath (954 s), accanto al Prizrak a 1682 s.
// Con la regola «nata prima» si misura con l'ora in cui il centro ha messo la traccia sul quadro.
namespace {
const std::string DATI_A = PRIZRAK_DATI;
constexpr double DT_A = 1.0 / 60.0;

const Terreno& terreno_a() {
    static const Terreno t = Terreno::carica(DATI_A + "/terreno/fulda");
    return t;
}

// Il banco: la catena della NATO da sola, senza quadro. Un bersaglio sopra la RFT (Hunsrück) che va dritto a 150 m/s; il centro lo dà come
// traccia 7. A `rinasce_s` la traccia 7 sparisce e per `buio_s` il centro non dà niente (la traccia nuova è in esame); poi la dà come traccia
// 8, con la prima battuta `prima_s` secondi prima della sparizione e messa sul quadro un secondo dopo. `regola`: allarme_01022
struct Banco {
    std::vector<FattoCaccia> fatti;
    int ordini = 0, in_aria_alla_fine = 0, rientrati = 0;
};
Banco banco(bool regola, double prima_s, double rinasce_s = 400.0, double buio_s = 115.0, double fino_s = 1000.0) {
    CalendarioAereo c = CalendarioAereo::carica(DATI_A + "/traffico_aereo/rete.toml", terreno_a());
    c.genera(290, 1986, 0.0, 0.0, {}, 0.0);
    ReazioneAerea r = ReazioneAerea::carica(DATI_A + "/traffico_aereo/militari.toml", DATI_A + "/radar", terreno_a(), c, 1986);
    r.correzioni_0821(true);
    r.caccia_0850(true);
    r.allarme_01022(regola);
    double x = 0.0, y = 0.0;
    terreno_a().metri(50.0, 7.6, x, y);
    const double z = 3500.0, vx = 150.0, vy = 0.0;
    FirmaRadar firma = FirmaRadar::costante(5.0);
    Banco b;
    double t = 0.0;
    const int n = static_cast<int>(fino_s / DT_A);
    for (int i = 0; i < n; ++i) {
        x += vx * DT_A, y += vy * DT_A;
        t += DT_A;
        BersaglioRadar vero;
        vero.id = 1, vero.x = x, vero.y = y, vero.z = z, vero.vx = vx, vero.vy = vy, vero.firma = &firma;
        if (i % 60 == 0) {
            std::vector<Sospetto> lista;
            if (t < rinasce_s) lista.push_back({7, 1, x, y, z, vx, vy, -300.0, true, 0.0});
            else if (t >= rinasce_s + buio_s) lista.push_back({8, 1, x, y, z, vx, vy, rinasce_s - prima_s, true, rinasce_s + 1.0});
            r.sospetti(t, lista, {}, false);
        }
        r.passo(t, DT_A, {vero}, firma, 30000.0, false, false);
        for (const FattoCaccia& f : r.fatti()) {
            b.fatti.push_back(f);
            if (f.tipo == FattoCaccia::Tipo::ordine) ++b.ordini;
        }
        r.fatti().clear();
        r.frasi().clear();
    }
    for (const auto& k : r.caccia())
        if (!k->patto) {
            if (k->fase == ReazioneAerea::Fase::rientro) ++b.rientrati;
            else if (k->fase != ReazioneAerea::Fase::in_attesa) ++b.in_aria_alla_fine;
        }
    return b;
}
std::string storia_banco(const Banco& b) {
    std::string s;
    for (const FattoCaccia& f : b.fatti) s += "\n    " + std::to_string(static_cast<int>(f.t)) + " s  " + f.chi + ": " + f.testo;
    return s;
}

// Il copione dei segnali sull'Hunsrück (prove_segnali_volo.cpp, «NATO: la serie 4»): in pace, firma ×1000, il Prizrak in cerchio a 3500 m dal
// terreno col suo autopilota, la catena fino al decollo accorciata come nel copione (0,05), i radar d'oggi. Il pilota non tocca niente
struct Volo {
    std::unique_ptr<VoloProva> v;
    double fase1_s = -1.0, contatto_s = -1.0;
    std::vector<double> chiamate_s;   // gli «Alpha scramble» per il Prizrak
    int rientri_wildenrath = 0;
};
Volo sull_hunsruck(bool regola, double fino_s) {
    Volo r;
    r.v = std::make_unique<VoloProva>(DATI_A);
    VoloProva& v = *r.v;
    RegoleVolo k = v.regole();
    k.firma = 1000.0, k.danni = 1, k.guasti_avionica = false;
    k.allarme_01022 = regola;
    v.imposta_regole(k);
    v.armi_ferme(true);
    v.imposta_ora(11.0 * 3600.0);
    v.imposta_partenza(50.0, 7.6, 3500.0, 0.0);
    v.imposta_sole(290, 11.0, 50.0, 7.6);
    v.prova_esercitazione(0);
    ComandiBanco q;
    q.volo.quota = true;
    v.passo(q, DT_A);
    v.passo({}, DT_A);
    v.aereo_prova().sau_circuito(v.aereo().stato().x + 8000.0, v.aereo().stato().y, 8000.0, 1);
    bool tempi = false;
    std::size_t letti = 0;
    for (int n = 0; n < static_cast<int>(fino_s * 60.0) && r.fase1_s < 0.0; ++n) {
        if (!tempi && v.reazione_per_prova()) tempi = true, v.reazione_per_prova()->prova_tempi_arrivo(0.05);
        v.passo({}, DT_A);
        for (; letti < v.fatti_cielo().size(); ++letti) {
            const FattoCielo& f = v.fatti_cielo()[letti];
            if (f.tipo != FattoCielo::Tipo::caccia || f.id_vero != 1) continue;
            if (f.testo.find("Alpha scramble") != std::string::npos) r.chiamate_s.push_back(f.t);
            if (f.testo.find("contatto sul radar di bordo") != std::string::npos && r.contatto_s < 0.0) r.contatto_s = f.t;
            if (f.testo.find("fase I:") != std::string::npos) r.fase1_s = f.t;
        }
    }
    if (const ReazioneAerea* re = v.reazione())
        for (const auto& c : re->caccia())
            if (!c->patto && c->nominativo.rfind("BATTLE FLIGHT", 0) == 0 && c->fase == ReazioneAerea::Fase::rientro) ++r.rientri_wildenrath;
    return r;
}
std::string storia_volo(const VoloProva& v) {
    std::string s;
    for (const auto& f : v.fatti_cielo())
        if (f.tipo == FattoCielo::Tipo::caccia && f.id_vero == 1) s += "\n    " + std::to_string(static_cast<int>(f.t)) + " s  " + f.chi + ": " + f.testo;
    return s;
}
}  // namespace

TEST_CASE("allarme 0.102.2: la regola è accesa di serie") {
    CHECK(RegoleVolo{}.allarme_01022);
}

TEST_CASE("allarme 0.102.2, banco: la traccia rinata con la prima battuta più vecchia della sparizione resta della coppia in aria; a regola spenta la pratica muore e se ne apre un'altra") {
    // la prima battuta 8 s prima della sparizione, come nel volo (640,5 s contro 648 s)
    const Banco a = banco(true, 8.0, 400.0, 115.0, 800.0), b = banco(false, 8.0, 400.0, 115.0, 800.0);
    INFO("regola accesa:" << storia_banco(a) << "\nregola spenta:" << storia_banco(b));
    CHECK(a.ordini == 1);
    CHECK(a.rientrati == 0);
    CHECK(a.in_aria_alla_fine == 2);
    // a regola spenta: la traccia 8 apre una seconda pratica (un'altra base), e la prima muore coi suoi caccia
    CHECK(b.ordini == 2);
    CHECK(b.rientrati == 2);
}

TEST_CASE("allarme 0.102.2, banco: una traccia nata quando la vecchia era ancora sul quadro resta un altro aereo, come prima") {
    // la traccia 8 messa sul quadro prima della sparizione della 7 (più di 5 s): per chi guida è un altro aereo, a regola accesa e spenta
    for (const bool regola : {true, false}) {
        CAPTURE(regola);
        CalendarioAereo c = CalendarioAereo::carica(DATI_A + "/traffico_aereo/rete.toml", terreno_a());
        c.genera(290, 1986, 0.0, 0.0, {}, 0.0);
        ReazioneAerea r = ReazioneAerea::carica(DATI_A + "/traffico_aereo/militari.toml", DATI_A + "/radar", terreno_a(), c, 1986);
        r.correzioni_0821(true), r.caccia_0850(true), r.allarme_01022(regola);
        double x = 0.0, y = 0.0;
        terreno_a().metri(50.0, 7.6, x, y);
        FirmaRadar firma = FirmaRadar::costante(5.0);
        int ordini = 0;
        double t = 0.0;
        for (int i = 0; i < 700 * 60; ++i) {
            t += DT_A;
            BersaglioRadar vero;
            vero.id = 1, vero.x = x, vero.y = y, vero.z = 3500.0, vero.firma = &firma;
            if (i % 60 == 0) {
                std::vector<Sospetto> lista;
                if (t < 400.0) lista.push_back({7, 1, x, y, 3500.0, 150.0, 0.0, -300.0, true, 0.0});
                // la 8 nasce a 380 s (sul quadro a 380), in esame fino a 515: quando compare la 7 è sparita da più di 5 s, ma la 8 c'era già
                if (t >= 515.0) lista.push_back({8, 1, x + 2000.0, y, 3500.0, 150.0, 0.0, 380.0, true, 380.0});
                r.sospetti(t, lista, {}, false);
            }
            r.passo(t, DT_A, {vero}, firma, 30000.0, false, false);
            for (const FattoCaccia& f : r.fatti())
                if (f.tipo == FattoCaccia::Tipo::ordine) ++ordini;
            r.fatti().clear();
            r.frasi().clear();
        }
        CHECK(ordini == 2);
    }
}

TEST_CASE("allarme 0.102.2, banco: senza l'ora del quadro (t_nata < 0) vale la prima battuta, come prima") {
    // un Sospetto riempito senza t_nata (le prove di prima, il banco di prove_militari): la regola non cambia niente
    CalendarioAereo c = CalendarioAereo::carica(DATI_A + "/traffico_aereo/rete.toml", terreno_a());
    c.genera(290, 1986, 0.0, 0.0, {}, 0.0);
    int ordini[2] = {0, 0};
    for (const bool regola : {true, false}) {
        ReazioneAerea r = ReazioneAerea::carica(DATI_A + "/traffico_aereo/militari.toml", DATI_A + "/radar", terreno_a(), c, 1986);
        r.correzioni_0821(true), r.caccia_0850(true), r.allarme_01022(regola);
        double x = 0.0, y = 0.0;
        terreno_a().metri(50.0, 7.6, x, y);
        FirmaRadar firma = FirmaRadar::costante(5.0);
        double t = 0.0;
        for (int i = 0; i < 700 * 60; ++i) {
            t += DT_A, x += 150.0 * DT_A;
            BersaglioRadar vero;
            vero.id = 1, vero.x = x, vero.y = y, vero.z = 3500.0, vero.vx = 150.0, vero.firma = &firma;
            if (i % 60 == 0) {
                std::vector<Sospetto> lista;
                if (t < 400.0) lista.push_back({7, 1, x, y, 3500.0, 150.0, 0.0, -300.0, true});
                else if (t >= 515.0) lista.push_back({8, 1, x, y, 3500.0, 150.0, 0.0, 392.0, true});
                r.sospetti(t, lista, {}, false);
            }
            r.passo(t, DT_A, {vero}, firma, 30000.0, false, false);
            for (const FattoCaccia& f : r.fatti())
                if (f.tipo == FattoCaccia::Tipo::ordine) ++ordini[regola ? 0 : 1];
            r.fatti().clear();
            r.frasi().clear();
        }
    }
    CHECK(ordini[0] == ordini[1]);
    CHECK(ordini[0] == 2);
}

TEST_CASE("allarme 0.102.2, il caso misurato: sull'Hunsrück coi radar d'oggi la prima coppia di Wildenrath arriva, una chiamata sola; a regola spenta torna la seconda") {
    const Volo a = sull_hunsruck(true, 1100.0);
    INFO("regola accesa:" << storia_volo(*a.v));
    if (std::getenv("PRIZRAK_STORIA_01022")) std::printf("regola accesa%s\n", storia_volo(*a.v).c_str());
    // la catena fino al contatto è quella della 0.102.1: Wildenrath chiamata a 189 s, contatto a 257 s
    REQUIRE(!a.chiamate_s.empty());
    CHECK(a.chiamate_s.front() == doctest::Approx(189.0).epsilon(0.001));
    CHECK(a.contatto_s == doctest::Approx(256.7).epsilon(0.01));
    // accanto in fase I prima dei 1000 s (925 s; 902 s con la sola portata strumentale), con la coppia della prima chiamata
    CHECK(a.fase1_s > 0.0);
    CHECK(a.fase1_s < 1000.0);
    CHECK(a.chiamate_s.size() == 1u);
    CHECK(a.rientri_wildenrath == 0);
    // a regola spenta, com'era alla 0.102.1: a 954 s la prima coppia è rientrata e Wildenrath è chiamata un'altra volta (fase I a 1682 s)
    const Volo b = sull_hunsruck(false, 960.0);
    INFO("regola spenta:" << storia_volo(*b.v));
    if (std::getenv("PRIZRAK_STORIA_01022")) std::printf("regola spenta%s\n", storia_volo(*b.v).c_str());
    CHECK(b.fase1_s < 0.0);
    REQUIRE(b.chiamate_s.size() == 2u);
    CHECK(b.chiamate_s[1] == doctest::Approx(954.0).epsilon(0.001));
    CHECK(b.rientri_wildenrath == 2);
}
