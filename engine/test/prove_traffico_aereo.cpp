#include <algorithm>
#include <cmath>
#include <map>
#include <memory>

#include "doctest.h"
#include "grafica/tela.hpp"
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
CalendarioAereo calendario(int giorno, std::uint64_t seme = 1986) {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    c.genera(giorno, seme);
    return c;
}
// quanti voli entrano in 50 km da Fulda fra due ore del giorno
int sopra_fulda(const CalendarioAereo& c, double ora0, double ora1) {
    double x = 0, y = 0;
    terreno().metri(50.5525, 9.6757, x, y);
    int n = 0;
    for (const auto& v : c.voli())
        if (v.passa_entro(x, y, 50000.0, ora0 * 3600.0, ora1 * 3600.0)) ++n;
    return n;
}
constexpr int MERCOLEDI = 288, DOMENICA = 292;   // ottobre 1986: il 15 è mercoledì, il 19 domenica
}  // namespace

TEST_CASE("traffico aereo: lo stesso seme e lo stesso giorno danno lo stesso calendario, un altro no") {
    CHECK(calendario(MERCOLEDI).impronta() == calendario(MERCOLEDI).impronta());
    CHECK(calendario(MERCOLEDI).impronta() != calendario(MERCOLEDI, 7).impronta());
    CHECK(calendario(MERCOLEDI).impronta() != calendario(MERCOLEDI + 1).impronta());
}

TEST_CASE("traffico aereo: ogni aereo è coerente: arriva dove riparte, con lo scalo del suo tipo, e il tempo va avanti") {
    const auto c = calendario(MERCOLEDI);
    REQUIRE(c.voli().size() > 300);
    CHECK(std::any_of(c.voli().begin(), c.voli().end(), [](const VoloCalendario& v) { return v.t_partenza < 0.0 && v.t_arrivo > 0.0; }));   // chi è partito ieri sera
    std::map<int, std::vector<const VoloCalendario*>> per_coda;
    for (const auto& v : c.voli()) {
        CAPTURE(v.nominativo);
        CHECK(v.t_arrivo > v.t_partenza);
        CHECK(v.t_arrivo - v.t_partenza < 4.0 * 3600.0);
        REQUIRE(v.punti.size() >= 2);
        for (std::size_t i = 1; i < v.punti.size(); ++i) {
            if (v.punti[i].t < v.punti[i - 1].t) MESSAGE(v.nominativo, " punto ", i, "/", v.punti.size(), " ", v.punti[i - 1].t, " -> ", v.punti[i].t, " testa ", v.terra_testa, " coda ", v.terra_coda, " attesa ", v.attesa_s, " imprevisto ", static_cast<int>(v.imprevisto));
            CHECK(v.punti[i].t >= v.punti[i - 1].t);
        }
        const auto& a = c.aeroporti()[static_cast<std::size_t>(v.a)];
        if (!a.fissato) {
            // arriva sulla pista, davvero: l'ultimo punto è l'aeroporto
            CHECK(std::hypot(v.punti.back().x - a.x, v.punti.back().y - a.y) < 2500.0);
            CHECK(std::abs(v.punti.back().z - a.z) < 40.0);   // sul cemento del suo tratto
        }
        per_coda[v.coda].push_back(&v);
    }
    int rotazioni = 0;
    for (const auto& [coda, lista] : per_coda)
        for (std::size_t i = 1; i < lista.size(); ++i) {
            CAPTURE(lista[i]->nominativo);
            CHECK(lista[i]->da == lista[i - 1]->a);
            CHECK(lista[i]->tipo == lista[i - 1]->tipo);
            const double scalo = c.tipi()[static_cast<std::size_t>(lista[i]->tipo)].scalo_s;
            CHECK(lista[i]->t_partenza >= lista[i - 1]->t_arrivo + scalo * 0.55);   // scalo assorbito, ma mai sotto mezzo
            ++rotazioni;
        }
    CHECK(rotazioni > 100);
    // non ogni volo ha un aereo nuovo: chi parte da un vero aeroporto fa più settori al giorno
    int settori = 0, aerei = 0;
    for (const auto& [coda, lista] : per_coda)
        if (lista.front()->oggi && !c.aeroporti()[static_cast<std::size_t>(lista.front()->da)].fissato) settori += static_cast<int>(lista.size()), ++aerei;
    MESSAGE("flotta: ", aerei, " aerei, ", settori, " settori");
    CHECK(settori >= 2 * aerei);    // qui se ne vedono solo le tratte del teatro: la giornata intera ne ha 6–9
}

TEST_CASE("traffico aereo: il cielo sopra Fulda torna con le stime del dossier 23") {
    const auto c = calendario(MERCOLEDI);
    const int giorno = sopra_fulda(c, 0.0, 24.0);
    MESSAGE("sopra Fulda: ", giorno, " voli al giorno; 6-22 ", sopra_fulda(c, 6, 22) / 16.0, "/h; 08-09 ", sopra_fulda(c, 8, 9), "; 23-24 ", sopra_fulda(c, 23, 24), "; 00-02 ", sopra_fulda(c, 0, 2) / 2.0, "/h; 02-05 ", sopra_fulda(c, 2, 5) / 3.0, "/h");
    CHECK(giorno >= 120);      // §2.6: 120–165, ±50%: qui si sta nella stima, non nel margine
    CHECK(giorno <= 190);
    CHECK(sopra_fulda(c, 6, 22) / 16.0 >= 5.0);
    CHECK(sopra_fulda(c, 6, 22) / 16.0 <= 14.0);
    CHECK(sopra_fulda(c, 2, 5) / 3.0 <= 2.0);    // 02–05: il cielo è quasi vuoto
    CHECK(sopra_fulda(c, 0, 2) / 2.0 >= 2.0);    // la posta
    CHECK(sopra_fulda(c, 23, 24) <= 9);          // 23–02: 3–6, ±50%
    // la domenica di meno, e niente posta
    const auto d = calendario(DOMENICA);
    CHECK(sopra_fulda(d, 0, 24) < giorno);
    CHECK(std::none_of(d.voli().begin(), d.voli().end(), [](const VoloCalendario& v) { return v.oggi && v.genere == GenereVolo::posta; }));
    // Francoforte ha i suoi movimenti: §2.1, 684 al giorno, qui solo chi è nel calendario
    const int fra = c.indice_aeroporto("FRA");
    const auto movimenti = std::count_if(c.voli().begin(), c.voli().end(), [fra](const VoloCalendario& v) { return v.oggi && (v.da == fra || v.a == fra); });
    MESSAGE("Francoforte: ", movimenti, " movimenti");
    CHECK(movimenti >= 300);
    CHECK(movimenti <= 800);
}

TEST_CASE("traffico aereo: il corridoio sta sotto i 10 000 piedi, gli altri in quota, e un volo vola come dice la sua fase") {
    const auto c = calendario(MERCOLEDI);
    int corridoio = 0;
    for (const auto& v : c.voli()) {
        const auto& da = c.aeroporti()[static_cast<std::size_t>(v.da)];
        const auto& a = c.aeroporti()[static_cast<std::size_t>(v.a)];
        double massimo = 0.0;
        for (const auto& p : v.punti) massimo = std::max(massimo, p.z);
        CAPTURE(v.nominativo);
        if (da.id == "TXL" || a.id == "TXL") {
            CHECK(massimo <= 3050.0 + std::max(da.z, a.z));
            CHECK(massimo >= 2000.0);
            ++corridoio;
        }
        const PosaVolo p = v.posa(0.5 * (v.t_partenza + v.t_arrivo));
        CHECK(p.velocita > 25.0);
        CHECK(p.velocita < 300.0);
        CHECK(std::abs(p.beccheggio) < 15.0);
    }
    CHECK(corridoio >= 50);    // §2.4: 50 movimenti di linea al giorno dal sud nel 1983, ×1,2
    // il corridoio: largo 32 km, migliaia dispari verso Berlino e pari verso Francoforte. Da Mansbach in poi
    double fx = 0, fy = 0;
    terreno().metri(50.5925, 9.5722, fx, fy);
    const double rotta = 49.7 * 3.14159265358979 / 180.0, ax = std::sin(rotta), ay = std::cos(rotta);
    for (const auto& v : c.voli()) {
        const auto& da = c.aeroporti()[static_cast<std::size_t>(v.da)];
        const auto& a = c.aeroporti()[static_cast<std::size_t>(v.a)];
        if (da.id != "TXL" && a.id != "TXL") continue;
        CAPTURE(v.nominativo);
        for (double t = v.t_partenza; t < v.t_arrivo; t += 30.0) {
            const PosaVolo q = v.posa(t);
            const double lungo = (q.x - fx) * ax + (q.y - fy) * ay, lato = (q.x - fx) * ay - (q.y - fy) * ax;
            if (lungo > 30000.0 && lungo < 200000.0) CHECK(std::abs(lato) <= 16000.0);
        }
        double crociera = 0.0;
        for (const auto& p : v.punti) crociera = std::max(crociera, p.z);
        const int migliaia = static_cast<int>(std::lround(crociera / 0.3048 / 1000.0));
        if (crociera > 2000.0) CHECK(migliaia % 2 == (a.id == "TXL" ? 1 : 0));
    }
    // decollo e atterraggio
    const VoloCalendario* lh = nullptr;
    for (const auto& v : c.voli())
        if (v.oggi && v.nominativo.rfind("LUFTHANSA 82", 0) == 0) {
            lh = &v;
            break;
        }
    REQUIRE(lh != nullptr);
    const auto& da = c.aeroporti()[static_cast<std::size_t>(lh->da)];
    CHECK(std::abs(lh->posa(lh->t_partenza).z - da.z) < 40.0);
    CHECK(lh->posa(lh->t_partenza + 1.0).a_terra);
    CHECK(lh->posa(lh->t_stacco + 900.0).z > 1000.0);
    CHECK(lh->posa(lh->t_arrivo - 1.0).faro);
    // tre gradi nel finale: a 9 km dal contatto si è a 470 m
    const double vf = c.tipi()[static_cast<std::size_t>(lh->tipo)].vat_ms * 1.1;
    const double t9 = lh->t_contatto - 9000.0 / vf;
    const PosaVolo finale = lh->posa(t9);
    const auto& a = c.aeroporti()[static_cast<std::size_t>(lh->a)];
    CHECK(finale.z - a.z == doctest::Approx(9000.0 * std::tan(3.0 * 3.14159265 / 180.0)).epsilon(0.15));
}

TEST_CASE("traffico aereo: la settimana è quella vera, e la scala toglie aerei") {
    // il 17 ottobre 1986 è venerdì, il 18 sabato: la posta vola la notte del venerdì, non quella del sabato
    const auto conta_posta = [](const CalendarioAereo& c) { return std::count_if(c.voli().begin(), c.voli().end(), [](const VoloCalendario& v) { return v.oggi && v.genere == GenereVolo::posta; }); };
    CHECK(conta_posta(calendario(290)) > 0);
    CHECK(conta_posta(calendario(291)) == 0);
    CalendarioAereo c = calendario(MERCOLEDI);
    const auto pieni = c.voli().size();
    c.genera(MERCOLEDI, 1986, 0.5);
    CHECK(c.voli().size() < pieni * 3 / 4);
    c.genera(MERCOLEDI, 1986, 0.0);
    CHECK(c.voli().empty());
}

TEST_CASE("traffico aereo: la posa da disegno vira agli angoli e non sposta chi va dritto") {
    const auto c = calendario(MERCOLEDI);
    int virate = 0;
    for (const auto& v : c.voli()) {
        CAPTURE(v.nominativo);
        for (double t = v.t_partenza + 60.0; t < v.t_arrivo - 60.0; t += 20.0) {
            const PosaVolo a = v.posa(t), l = v.posa_liscia(t);
            CHECK(std::hypot(a.x - l.x, a.y - l.y) < 1000.0);
            CHECK(std::abs(l.rollio) <= 25.0);
            if (std::abs(l.rollio) > 5.0) ++virate;
        }
    }
    CHECK(virate > 50);
}

TEST_CASE("traffico aereo: il volo li disegna, di giorno i modelli e di notte le luci, e la regola li toglie") {
    // ci si mette a 600 m da chi vola in quel momento: stesso seme della missione, stesso calendario
    const auto guarda = [](double ora, RegoleVolo r = {}) {
        const auto c = calendario(290);
        const VoloCalendario* scelto = nullptr;
        for (const auto& v : c.voli()) {
            const PosaVolo q = v.attivo(ora * 3600.0) ? v.posa(ora * 3600.0) : PosaVolo{};
            if (q.z > 1000.0 && std::abs(q.x) < 100000.0 && std::abs(q.y) < 100000.0) {
                scelto = &v;
                break;
            }
        }
        REQUIRE(scelto != nullptr);
        const PosaVolo q = scelto->posa(ora * 3600.0);
        double lat = 0, lon = 0;
        terreno().gradi(q.x + 600.0, q.y, lat, lon);
        auto v = std::make_unique<VoloProva>(DATI);
        v->imposta_regole(r);
        v->imposta_ora(ora * 3600.0);
        v->imposta_partenza(lat, lon, q.z - terreno().quota(q.x + 600.0, q.y), 270.0);
        v->imposta_sole(290, ora, lat, lon);
        Tela t;
        v->disegna(t, 0.5, {});
        return v;
    };
    const auto giorno = guarda(11.0);
    REQUIRE(giorno->calendario_aereo() != nullptr);
    CHECK(giorno->calendario_aereo()->giorno() == 290);
    CHECK_FALSE(giorno->voli_visti().empty());
    CHECK(giorno->voli_luci().empty());
    // di notte le luci: rossa, verde, bianca e a volte le altre
    const auto notte = guarda(23.3);
    CHECK(notte->voli_luci().size() >= 3);
    RegoleVolo niente;
    niente.traffico_aereo = 0.0;
    const auto vuoto = guarda(11.0, niente);
    CHECK(vuoto->voli_visti().empty());
    CHECK(vuoto->voli_lontani().empty());
    CHECK(niente.in_testo().find("r_traffico_aereo=0") != std::string::npos);
    CHECK(niente.differenze().find("VOLI CIVILI") != std::string::npos);
}
