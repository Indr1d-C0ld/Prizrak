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
        CHECK(r.z == doctest::Approx(da.z));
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
            CHECK(v.posa(v.t_arrivo).z == doctest::Approx(da.z));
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
            if (!p.a_terra && std::abs(p.vz) < 0.5 && std::abs(q - p.z) < 1.0 && p.z > 2000.0 && std::abs(p.x) < 150000.0 && std::abs(p.y) < 150000.0 && c.tipi()[static_cast<std::size_t>(v.tipo)].massa_kg > 40000.0) {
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
    CHECK(dentro > fuori + 3.0);
}
