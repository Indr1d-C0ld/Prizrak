#include <algorithm>
#include <cmath>
#include <map>
#include <memory>

#include "doctest.h"
#include "nucleo/terreno.hpp"
#include "regole.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
const Terreno& terreno() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}
CalendarioAereo calendario(int giorno = 288, double imprevisti = 1.0, const CalendarioAereo::SottoMinimi& sm = {}, std::uint64_t seme = 1986) {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    c.genera(giorno, seme, 1.0, imprevisti, sm);
    return c;
}
std::map<int, std::vector<const VoloCalendario*>> per_coda(const CalendarioAereo& c) {
    std::map<int, std::vector<const VoloCalendario*>> m;
    for (const auto& v : c.voli()) m[v.coda].push_back(&v);
    return m;
}
}  // namespace

TEST_CASE("fasi: dalla piazzola al punto d'attesa, la corsa, il volo, il finale, di nuovo alla piazzola da cui riparte") {
    const auto c = calendario(288, 0.0);
    int controllati = 0;
    for (const auto& v : c.voli()) {
        if (!v.decolla || !v.atterra) continue;
        const auto& da = c.aeroporti()[static_cast<std::size_t>(v.da)];
        CAPTURE(v.nominativo);
        REQUIRE(v.t_stacco > v.t_partenza);
        REQUIRE(v.t_contatto > v.t_stacco);
        REQUIRE(v.t_arrivo > v.t_contatto);
        // il rullaggio: a terra, piano, e sui grandi 5–10 minuti più la fila
        const double a_terra_s = v.t_stacco - v.t_partenza;
        if (da.grande) CHECK(a_terra_s >= 300.0);
        CHECK(a_terra_s < 1800.0);
        const PosaVolo r = v.posa(v.t_partenza + 5.0);
        CHECK(r.a_terra);
        CHECK(std::abs(r.z - da.z) < 40.0);   // sul cemento del suo tratto
        CHECK(r.velocita < 20.0);
        CHECK(v.posa(v.t_stacco + 30.0).a_terra == false);
        CHECK(v.posa(v.t_stacco + 30.0).z > da.z);
        CHECK(v.posa(v.t_contatto + 5.0).a_terra);
        CHECK(v.posa(v.t_arrivo - 5.0).velocita < 20.0);
        ++controllati;
    }
    CHECK(controllati > 200);
    // fermo al punto d'attesa guarda dove andava, non a nord
    int rotazioni = 0;
    for (const auto& [coda, lista] : per_coda(c))
        for (std::size_t i = 1; i < lista.size(); ++i) {
            if (!lista[i - 1]->atterra || !lista[i]->decolla) continue;
            const auto& fine = lista[i - 1]->punti.back();
            const auto& via = lista[i]->punti.front();
            CAPTURE(lista[i]->nominativo);
            CHECK(std::hypot(fine.x - via.x, fine.y - via.y) < 1.0);   // la stessa piazzola
            CHECK(lista[i - 1]->fermo_fino == doctest::Approx(lista[i]->t_partenza));
            ++rotazioni;
        }
    CHECK(rotazioni > 100);
}

TEST_CASE("attesa e pista: a Francoforte circa un volo su tre gira in pila; le piste hanno il loro ritmo") {
    const auto c = calendario(288, 0.0);
    const int fra = c.indice_aeroporto("FRA");
    int arrivi = 0, in_pila = 0;
    double piu = 0.0;
    std::vector<double> tocchi, stacchi;
    for (const auto& v : c.voli()) {
        if (!v.oggi) continue;
        if (v.a == fra) {
            ++arrivi;
            if (v.attesa_s > 0.0) ++in_pila, piu = std::max(piu, v.attesa_s);
            tocchi.push_back(v.t_contatto);
        }
        if (v.da == fra) stacchi.push_back(v.t_stacco);
    }
    MESSAGE("Francoforte: ", arrivi, " arrivi, ", in_pila, " in pila, la più lunga ", piu / 60.0, " min");
    CHECK(in_pila > arrivi / 5);
    CHECK(in_pila < arrivi / 2);
    CHECK(piu > 600.0);
    CHECK(piu < 2700.0);
    std::sort(tocchi.begin(), tocchi.end());
    std::sort(stacchi.begin(), stacchi.end());
    int stretti = 0;
    for (std::size_t i = 1; i < tocchi.size(); ++i) stretti += tocchi[i] - tocchi[i - 1] < 60.0 ? 1 : 0;
    MESSAGE("contatti a meno di 60 s: ", stretti, " su ", tocchi.size());
    CHECK(stretti <= static_cast<int>(tocchi.size()) / 10);
    int stretti_s = 0;
    for (std::size_t i = 1; i < stacchi.size(); ++i) stretti_s += stacchi[i] - stacchi[i - 1] < 74.0 ? 1 : 0;
    CHECK(stretti_s == 0);
    // la pila: quota costante, si gira, e si torna a scendere
    for (const auto& v : c.voli())
        if (v.a == fra && v.attesa_s > 600.0) {
            double uguali = 0.0;
            for (std::size_t i = 1; i < v.punti.size(); ++i)
                if (std::abs(v.punti[i].z - v.punti[i - 1].z) < 0.5 && v.punti[i].z > 500.0 && v.punti[i].z < 3500.0) uguali += v.punti[i].t - v.punti[i - 1].t;
            CHECK(uguali >= v.attesa_s * 0.8);
            CHECK(v.posa(v.t_contatto).z == doctest::Approx(c.aeroporti()[static_cast<std::size_t>(fra)].z));
            break;
        }
}

TEST_CASE("imprevisti: ai tassi veri sono pochi, moltiplicati cambiano il piano, e le rotazioni restano coerenti") {
    const auto conta = [](const CalendarioAereo& c) {
        std::map<Imprevisto, int> m;
        for (const auto& v : c.voli())
            if (v.oggi) ++m[v.imprevisto];
        return m;
    };
    const auto zero = conta(calendario(288, 0.0));
    CHECK(zero.size() == 1);
    const auto veri = calendario(288, 1.0);
    const auto q = conta(veri);
    int n = 0, tot = 0;
    for (const auto& [k, x] : q) {
        tot += x;
        if (k != Imprevisto::niente) n += x;
    }
    MESSAGE("con i tassi veri: ", n, " imprevisti su ", tot, " voli");
    CHECK(n > 0);
    CHECK(n < tot / 10);
    const auto c = calendario(288, 30.0);
    const auto m = conta(c);
    for (const auto& [k, x] : m) MESSAGE(std::string(nome_imprevisto(k)), ": ", x);
    CHECK(m.count(Imprevisto::rientro));
    CHECK(m.count(Imprevisto::riattaccata));
    CHECK(m.count(Imprevisto::guasto_a_terra));
    CHECK(m.count(Imprevisto::uccello));
    // la catena: chi riparte, riparte da dove è atterrato davvero, col tempo giusto
    for (const auto& [coda, lista] : per_coda(c))
        for (std::size_t i = 1; i < lista.size(); ++i) {
            CAPTURE(lista[i]->nominativo);
            CHECK(lista[i]->da == lista[i - 1]->a);
            CHECK(lista[i]->t_partenza >= lista[i - 1]->t_arrivo);
            if (lista[i - 1]->imprevisto == Imprevisto::motore) CHECK(false);   // quell'aereo resta fermo
        }
    for (const auto& v : c.voli()) {
        CAPTURE(v.nominativo);
        for (std::size_t i = 1; i < v.punti.size(); ++i) CHECK(v.punti[i].t >= v.punti[i - 1].t);
        if (v.imprevisto == Imprevisto::rientro || v.imprevisto == Imprevisto::motore) {
            CHECK(v.a == v.da);
            CHECK(v.codice_a(v.t_imprevisto + 1.0) == 7700);
            CHECK(v.codice_a(v.t_imprevisto - 1.0) != 7700);
            const auto& da = c.aeroporti()[static_cast<std::size_t>(v.da)];
            CHECK(std::abs(v.posa(v.t_arrivo).z - da.z) < 40.0);
        }
        if (v.imprevisto == Imprevisto::riattaccata) {
            // il finale due volte: si risale, poi si scende di nuovo
            bool salita = false;
            for (std::size_t i = 1; i + 2 < v.punti.size(); ++i)
                if (v.t_contatto - v.punti[i].t < 1800.0 && v.punti[i].z > v.punti[i - 1].z + 200.0) salita = true;
            CHECK(salita);
        }
    }
    // un guasto a terra sposta il volo dopo: stesso seme, senza e con
    CHECK(calendario(288, 30.0).impronta() == calendario(288, 30.0).impronta());
    CHECK(calendario(288, 30.0).impronta() != calendario(288, 0.0).impronta());
}

TEST_CASE("nebbia: chi arriva sotto i minimi gira e va all'alternato, e di lì riparte") {
    // Francoforte chiusa dalle 7 alle 9
    CalendarioAereo prova = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    const int fra = prova.indice_aeroporto("FRA");
    const auto chiusa = [fra](int a, double t) { return a == fra && t >= 7.0 * 3600.0 && t < 9.0 * 3600.0; };
    const auto c = calendario(288, 0.0, chiusa);
    int dirottati = 0, atterrati_nella_nebbia = 0;
    for (const auto& v : c.voli()) {
        if (!v.oggi) continue;
        if (v.imprevisto == Imprevisto::nebbia) {
            ++dirottati;
            CAPTURE(v.nominativo);
            CHECK(v.a != fra);
            CHECK(v.attesa_s >= 500.0);
        } else if (v.a == fra && v.t_contatto >= 7.5 * 3600.0 && v.t_contatto < 8.5 * 3600.0) {
            ++atterrati_nella_nebbia;
        }
    }
    MESSAGE("dirottati: ", dirottati, "; atterrati comunque nel mezzo della nebbia: ", atterrati_nella_nebbia);
    CHECK(dirottati >= 5);
    CHECK(atterrati_nella_nebbia <= dirottati / 4);
    for (const auto& [coda, lista] : per_coda(c))
        for (std::size_t i = 1; i < lista.size(); ++i) CHECK(lista[i]->da == lista[i - 1]->a);
}

TEST_CASE("separazioni: in crociera due voli non stanno a meno di 5 NM e 1000 ft; il controllore pensa al resto") {
    const auto c = calendario(288, 0.0);
    MESSAGE("il calendario ha cambiato livello ", c.separati(), " volte");
    CHECK(c.separati() > 0);
    int perdite = 0, campioni = 0;
    for (double t = 6.0 * 3600.0; t < 23.0 * 3600.0; t += 30.0) {
        std::vector<PosaVolo> su;
        for (const auto& v : c.voli()) {
            if (!v.attivo(t)) continue;
            const PosaVolo p = v.posa(t);
            if (!p.a_terra && std::abs(p.vz) < 0.5 && p.z > 3100.0) su.push_back(p);
        }
        for (std::size_t i = 0; i < su.size(); ++i)
            for (std::size_t j = i + 1; j < su.size(); ++j) {
                ++campioni;
                if (std::hypot(su[i].x - su[j].x, su[i].y - su[j].y) < 9260.0 && std::abs(su[i].z - su[j].z) < 280.0) ++perdite;
            }
    }
    MESSAGE("perdite di separazione in crociera: ", perdite, " su ", campioni);
    CHECK(perdite <= 10);
}

TEST_CASE("una deviazione arriva al volo dopo, se lo scalo non basta") {
    auto c = calendario(288, 0.0);
    const VoloCalendario* uno = nullptr;
    const VoloCalendario* dopo = nullptr;
    for (const auto& [coda, lista] : per_coda(c))
        for (std::size_t i = 0; i + 1 < lista.size(); ++i)
            if (lista[i]->oggi && lista[i]->decolla && lista[i]->atterra && lista[i]->t_arrivo - lista[i]->t_partenza > 2400.0 && lista[i + 1]->t_partenza - lista[i]->t_arrivo < c.tipi()[static_cast<std::size_t>(lista[i]->tipo)].scalo_s * 0.62) {
                uno = lista[i];
                dopo = lista[i + 1];
            }
    REQUIRE(uno != nullptr);
    const double prima = dopo->t_partenza, t = 0.5 * (uno->t_stacco + uno->t_contatto);
    REQUIRE(c.devia(uno->nominativo, t, 30.0, 400.0));
    CHECK(dopo->t_partenza > prima);
    CHECK(dopo->t_partenza >= uno->t_arrivo);
}

namespace {
// Mi metto rispetto a un volo in crociera: tot secondi dietro la sua posizione, tot metri sotto
struct Accanto {
    double ora = 11.0;
    const VoloCalendario* volo = nullptr;
    CalendarioAereo c = calendario(290);
    Accanto() {
        for (const auto& v : c.voli()) {
            if (!v.attivo(ora * 3600.0)) continue;
            const PosaVolo p = v.posa(ora * 3600.0);
            const double q = v.posa(ora * 3600.0 - 60.0).z;
            if (!p.a_terra && std::abs(p.vz) < 0.5 && std::abs(q - p.z) < 1.0 && p.z > 2000.0 && std::abs(std::remainder(p.prua - v.posa(ora * 3600.0 - 90.0).prua, 360.0)) < 1.0 && std::abs(p.x) < 150000.0 && std::abs(p.y) < 150000.0 && c.tipi()[static_cast<std::size_t>(v.tipo)].massa_kg > 40000.0) {
                volo = &v;
                break;
            }
        }
    }
    std::unique_ptr<VoloProva> vola(double dietro_s, double sotto_m, double lato_m, int passi, RegoleVolo r = {}) const {
        const double t = ora * 3600.0;
        const PosaVolo p = volo->posa(t), q = volo->posa(t - dietro_s);
        const double pr = p.prua * 3.14159265358979 / 180.0;
        const double x = q.x + std::cos(pr) * lato_m, y = q.y - std::sin(pr) * lato_m;
        double lat = 0, lon = 0;
        terreno().gradi(x, y, lat, lon);
        auto v = std::make_unique<VoloProva>(DATI);
        v->imposta_regole(r);
        v->imposta_ora(t);
        v->imposta_partenza(lat, lon, q.z - sotto_m - terreno().quota(x, y), p.prua);
        v->imposta_sole(290, ora, lat, lon);
        for (int i = 0; i < passi; ++i) v->passo({}, 1.0 / 60.0);
        return v;
    }
};
}  // namespace

TEST_CASE("collisione: geometria, nessun dado; senza schianti si passa attraverso") {
    const Accanto a;
    REQUIRE(a.volo != nullptr);
    // dritto dentro di lui
    const auto v = a.vola(0.0, 0.0, 0.0, 3);
    MESSAGE("contro ", v->collisione_con());
    CHECK(v->schiantato());
    CHECK(v->collisione_con() == a.volo->nominativo);
    RegoleVolo senza;
    senza.schianto = false;
    const auto w = a.vola(0.0, 0.0, 0.0, 3, senza);
    CHECK_FALSE(w->schiantato());
    CHECK(w->collisione_con().empty());
    // a 200 m di lato nessun urto, ma un quasi incontro
    const auto q = a.vola(0.0, 0.0, 200.0, 30);
    CHECK_FALSE(q->schiantato());
    bool quasi = false;
    for (const auto& f : q->fatti_cielo()) quasi = quasi || f.tipo == FattoCielo::Tipo::incontro;
    CHECK(quasi);
}

TEST_CASE("scia: dietro e sotto un aereo di linea si balla, fuori no") {
    const Accanto a;
    REQUIRE(a.volo != nullptr);
    const auto rollio_massimo = [&](double dietro, double sotto, double lato) {
        const auto v = a.vola(dietro, sotto, lato, 1);
        double m = 0.0;
        for (int i = 0; i < 180; ++i) {
            v->passo({}, 1.0 / 60.0);
            m = std::max(m, std::abs(v->aereo().rollio()));
        }
        return m;
    };
    const double fuori = rollio_massimo(40.0, 2000.0, 3000.0);
    const double dentro = rollio_massimo(40.0, 80.0, 25.0);
    MESSAGE("rollio massimo in 3 s: fuori dalla scia ", fuori, "°, dentro ", dentro, "°");
    CHECK(fuori < 2.0);
    CHECK(dentro > fuori + 2.0);
}

TEST_CASE("fasi: chi è colpito cade: rallenta, scende e arriva al suolo; quell'aereo non vola più") {
    auto c = calendario(288, 0.0);
    const VoloCalendario* scelto = nullptr;
    constexpr double ORA = 36000.0;
    for (const auto& v : c.voli())
        if (v.attivo(ORA) && v.decolla && v.posa(ORA).z > 8000.0) {
            scelto = &v;
            break;
        }
    REQUIRE(scelto != nullptr);
    const std::string nome = scelto->nominativo;
    const int coda = scelto->coda;
    const PosaVolo prima = scelto->posa(ORA);
    c.colpito(nome, ORA, [](double x, double y) { return terreno().quota(x, y); });
    const VoloCalendario* v = nullptr;
    for (const auto& q : c.voli())
        if (q.nominativo == nome && q.colpito && q.t_colpito == ORA) v = &q;
    REQUIRE(v != nullptr);
    CHECK(v->attivo(ORA + 10.0));
    CHECK(v->t_arrivo > ORA + 30.0);
    CHECK(v->t_arrivo < ORA + 400.0);
    // non salta: da dov'era va giù, e al suolo finisce
    CHECK(std::hypot(v->posa(ORA + 0.5).x - prima.x, v->posa(ORA + 0.5).y - prima.y) < 300.0);
    double z = prima.z;
    for (double t = ORA + 10.0; t < v->t_arrivo; t += 10.0) {
        const PosaVolo p = v->posa(t);
        CHECK(p.z < z + 1.0);
        CHECK(p.velocita < 500.0);
        z = p.z;
        CHECK_FALSE(p.a_terra);
    }
    const auto& fine = v->punti.back();
    CHECK(fine.z == doctest::Approx(terreno().quota(fine.x, fine.y)).epsilon(0.01));
    CHECK(v->codice_a(ORA + 5.0) == -1);   // il transponder è andato
    CHECK(v->posa_liscia(ORA + 20.0).rollio != doctest::Approx(0.0));
    // i voli dopo di quell'aereo non partono
    for (const auto& q : c.voli())
        if (q.coda == coda && q.t_partenza > ORA) CHECK_FALSE(q.attivo(q.t_partenza + 60.0));
    CHECK_FALSE(v->attivo(v->t_arrivo + 1.0));
}

TEST_CASE("fasi: dopo l'alternato l'aereo torna a casa a vuoto, appena là si atterra") {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    const int fra = c.indice_aeroporto("FRA");
    const auto chiusa = [fra](int a, double t) { return a == fra && t > 7.0 * 3600.0 && t < 9.0 * 3600.0; };
    c.genera(288, 1986, 1.0, 0.0, chiusa);
    int vuoti = 0;
    for (const auto& [coda, lista] : per_coda(c)) {
        std::vector<const VoloCalendario*> l = lista;
        std::sort(l.begin(), l.end(), [](const VoloCalendario* a, const VoloCalendario* b) { return a->t_partenza < b->t_partenza; });
        for (std::size_t i = 0; i < l.size(); ++i) {
            if (l[i]->genere != GenereVolo::trasferimento || l[i]->nominativo.find(" 9") == std::string::npos) continue;
            REQUIRE(i > 0);
            ++vuoti;
            CAPTURE(l[i]->nominativo);
            // parte da dove è finito quello di prima, e arriva dove doveva: a pista aperta
            CHECK(l[i]->da == l[i - 1]->a);
            CHECK(l[i - 1]->imprevisto == Imprevisto::nebbia);
            CHECK(l[i]->a == fra);
            CHECK(l[i]->t_partenza >= l[i - 1]->t_arrivo);
            CHECK_FALSE(chiusa(fra, l[i]->t_contatto));
            // e il volo dopo riparte da lì
            if (i + 1 < l.size()) {
                CHECK(l[i + 1]->da == l[i]->a);
                CHECK(l[i + 1]->t_partenza >= l[i]->t_arrivo);
            }
        }
    }
    MESSAGE("voli a vuoto dopo due ore di chiusura a Francoforte: " << vuoti);
    CHECK(vuoti > 5);
}

TEST_CASE("fasi: la nebbia è a banchi. Un giorno di nebbia non chiude tutti gli aeroporti, e sta nelle valli") {
    const auto c = calendario(288, 0.0);
    int giorni_misti = 0, valle = 0, monte = 0, totale = 0;
    for (int g = 1; g <= 60; ++g) {
        int chiusi = 0, aperti = 0;
        for (const auto& a : c.aeroporti()) {
            if (a.lontano || a.fissato) continue;
            (nebbia_locale(g, a.x, a.y, a.z) ? chiusi : aperti) += 1;
        }
        if (chiusi > 0 && aperti > 0) ++giorni_misti;
        const double x = 10000.0 * g, y = -5000.0 * g;
        ++totale;
        if (nebbia_locale(g, x, y, 100.0)) ++valle;
        if (nebbia_locale(g, x, y, 800.0)) ++monte;
    }
    MESSAGE("giorni misti " << giorni_misti << "/60; valle " << valle << ", monte " << monte << " su " << totale);
    CHECK(giorni_misti > 30);
    CHECK(valle > monte * 3);
    CHECK(nebbia_locale(100, 1000.0, 2000.0, 300.0) == nebbia_locale(100, 1000.0, 2000.0, 300.0));
}

TEST_CASE("fasi: il rullaggio sta sul cemento: piazzola, raccordo, testata") {
    const auto c = calendario(288, 0.0);
    int controllati = 0;
    for (std::size_t n = 0; n < c.voli().size(); ++n) {
        const VoloCalendario& v = c.voli()[n];
        if (!v.decolla || !v.atterra || c.aeroporti()[static_cast<std::size_t>(v.da)].lontano || c.aeroporti()[static_cast<std::size_t>(v.a)].lontano) continue;
        const int idx[2] = {v.da, v.a};
        for (int q = 0; q < 2; ++q) {
            const AeroportoRete& a = c.aeroporti()[static_cast<std::size_t>(idx[q])];
            const auto tratti = c.tratti_piazzale(idx[q]);
            REQUIRE_FALSE(tratti.empty());
            const double t0 = q == 0 ? v.t_partenza : v.t_contatto + 40.0, t1 = q == 0 ? v.t_al_punto : v.t_arrivo;
            for (double t = t0; t < t1; t += 10.0) {
                const PosaVolo p = v.posa(t);
                CHECK(p.a_terra);
                bool sopra = false;
                for (const auto& k : tratti) {
                    const double pr = k.prua * 3.14159265358979 / 180.0, ax = std::sin(pr), ay = std::cos(pr);
                    const double lungo = (p.x - k.x) * ax + (p.y - k.y) * ay, lato = (p.x - k.x) * ay - (p.y - k.y) * ax;
                    if (std::abs(lungo) <= 151.0 && std::abs(lato) <= (k.raccordo ? 13.0 : 151.0)) sopra = true;
                }
                // sulla pista stessa, e nei due ultimi metri del raccordo, c'è la pista del catalogo
                const double pr = a.pista_deg * 3.14159265358979 / 180.0, lato_pista = std::abs((p.x - a.x) * std::cos(pr) - (p.y - a.y) * std::sin(pr));
                CAPTURE(v.nominativo);
                CAPTURE(a.id);
                CAPTURE(t);
                const double lungo_pista = (p.x - a.x) * std::sin(pr) + (p.y - a.y) * std::cos(pr);
                CAPTURE(lato_pista);
                CAPTURE(lungo_pista);
                CHECK((sopra || lato_pista < 25.0));
            }
        }
        if (++controllati > 40) break;
    }
    CHECK(controllati > 20);
    // il cemento non sta sotto il terreno
    for (const char* id : {"FRA", "NUE", "ERF", "KSF"}) {
        const int a = c.indice_aeroporto(id);
        double su = -1e9, giu = 1e9;
        for (const auto& k : c.tratti_piazzale(a)) {
            const double pr = k.prua * 3.14159265358979 / 180.0, ax = std::sin(pr), ay = std::cos(pr);
            const double metà_l = 150.0, metà_w = k.raccordo ? 12.5 : 150.0;
            for (const double l : {-metà_l, 0.0, metà_l})
                for (const double w : {-metà_w, 0.0, metà_w}) {
                    const double q = terreno().quota(k.x + ax * l + ay * w, k.y + ay * l - ax * w);
                    CHECK(k.z + 0.2 >= q - 0.5);
                    su = std::max(su, q - c.aeroporti()[static_cast<std::size_t>(a)].z), giu = std::min(giu, q - c.aeroporti()[static_cast<std::size_t>(a)].z);
                }
        }
        MESSAGE(std::string(id), ": il suolo sotto il piazzale, rispetto alla pista, da ", giu, " a ", su, " m");
    }
}
