#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>

#include "doctest.h"
#include "orologio_cpu.hpp"
#include "nucleo/terreno.hpp"
#include "traffico_aereo.hpp"
#include "voli_vivi.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
const Terreno& terreno() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}
CalendarioAereo calendario() {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    c.genera(290, 1986, 1.0, 0.0);
    return c;
}
VoliVivi vivi(const CalendarioAereo& c) {
    return VoliVivi(c, DatiAereo::carica(DATI + "/aerei/prizrak/aereo.toml"), LeggiVolo::carica(DATI + "/aerei/prizrak/comandi_volo.toml"));
}
// un volo in crociera a quell'ora, con almeno un quarto d'ora davanti
int in_crociera(const CalendarioAereo& c, double t) {
    for (std::size_t i = 0; i < c.voli().size(); ++i) {
        const auto& v = c.voli()[i];
        if (v.attivo(t) && v.attivo(t + 900.0) && v.posa(t).z > 7000.0 && std::abs(v.posa(t).vz) < 0.5 && std::abs(v.posa(t + 900.0).vz) < 0.5) return static_cast<int>(i);
    }
    FAIL("nessun volo in crociera");
    return -1;
}
}  // namespace

TEST_CASE("voli vivi: vicino al Prizrak è attivo, vicinissimo pieno; si passa senza salti e si resta sul piano") {
    const CalendarioAereo c = calendario();
    constexpr double T0 = 36000.0;
    const int i = in_crociera(c, T0);
    const VoloCalendario& v = c.voli()[static_cast<std::size_t>(i)];
    VoliVivi w = vivi(c);
    PosaVolo p;
    // da lontano è sul piano
    w.passo(T0, 1.0 / 60.0, v.posa(T0).x + 200000.0, v.posa(T0).y, 1000.0);
    CHECK_FALSE(w.posa(i, p));
    // il Prizrak gli sta sempre a 2 km: passa ad attivo, poi a pieno, e lo si tiene così
    double max_salto = 0.0, max_scarto = 0.0, max_rollio = 0.0, max_vz = 0.0;
    PosaVolo prima{};
    bool ha_prima = false, stato_pieno = false, stato_attivo = false;
    for (int n = 0; n < 60 * 600; ++n) {
        const double t = T0 + n / 60.0;
        const PosaVolo q = v.posa(t);
        w.passo(t, 1.0 / 60.0, q.x + 2000.0, q.y, q.z);
        if (!w.posa(i, p)) continue;
        VoliVivi::Livello l;
        w.livello(i, l);
        (l == VoliVivi::Livello::pieno ? stato_pieno : stato_attivo) = true;
        if (ha_prima) max_salto = std::max(max_salto, std::hypot(p.x - prima.x, p.y - prima.y));
        prima = p, ha_prima = true;
        if (n > 60 * 60) {
            max_scarto = std::max(max_scarto, std::hypot(std::hypot(p.x - q.x, p.y - q.y), p.z - q.z));
            max_rollio = std::max(max_rollio, std::abs(p.rollio));
            max_vz = std::max(max_vz, std::abs(p.vz));
        }
    }
    MESSAGE("salto massimo in un passo " << max_salto << " m, scarto dal piano " << max_scarto << " m, rollio " << max_rollio << "°, vz " << max_vz << " m/s; pieni " << w.pieni() << ", attivi " << w.attivi());
    CHECK(stato_attivo);
    CHECK(stato_pieno);
    CHECK(max_salto < 10.0);
    CHECK(max_scarto < 3000.0);
    CHECK(max_rollio < 30.0);
    CHECK(max_vz < 40.0);
    // il Prizrak se ne va: torna sul piano, da dov'è senza salti
    const PosaVolo qf = v.posa(T0 + 600.0);
    int tornato_n = -1;
    PosaVolo ultimo = p;
    for (int n = 0; n < 60 * 280; ++n) {
        const double t = T0 + 600.0 + n / 60.0;
        w.passo(t, 1.0 / 60.0, qf.x + 900000.0, qf.y, 1000.0);
        if (!w.posa(i, p)) {
            tornato_n = n;
            const PosaVolo sul_piano = v.posa(t);
            CHECK(std::hypot(sul_piano.x - ultimo.x, sul_piano.y - ultimo.y) < VoliVivi::TORNA_M + 300.0);
            break;
        }
        ultimo = p;
    }
    MESSAGE("tornato sul piano dopo " << tornato_n / 60.0 << " s");
    CHECK(tornato_n >= 0);
}

TEST_CASE("voli vivi: le virate sono vere: un angolo del piano diventa un arco, e il raggio è quello di 25°") {
    const CalendarioAereo c = calendario();
    // cerca un volo con una virata grande davanti, in quota
    for (std::size_t i = 0; i < c.voli().size(); ++i) {
        const auto& v = c.voli()[i];
        for (std::size_t k = 1; k + 1 < v.punti.size(); ++k) {
            const auto& a = v.punti[k - 1];
            const auto& b = v.punti[k];
            const auto& d = v.punti[k + 1];
            if (b.t < 30000.0 || b.t > 60000.0 || b.z < 5000.0) continue;
            const double h0 = std::atan2(b.x - a.x, b.y - a.y), h1 = std::atan2(d.x - b.x, d.y - b.y), giro = std::abs(std::remainder(h1 - h0, 2.0 * std::numbers::pi)) * 57.2958;
            if (giro < 20.0 || giro > 120.0 || d.t - b.t < 200.0 || b.t - a.t < 200.0) continue;
            VoliVivi w = vivi(c);
            const double t0 = b.t - 120.0;
            PosaVolo p;
            double prua_max_s = 0.0, prima = -1.0, oltre = 0.0;
            for (int n = 0; n < 60 * 240; ++n) {
                const double t = t0 + n / 60.0;
                const PosaVolo q = v.posa(t);
                w.passo(t, 1.0 / 60.0, q.x + 30000.0, q.y, q.z);
                if (!w.posa(static_cast<int>(i), p)) continue;
                if (prima >= 0.0) {
                    const double s = std::abs(std::remainder(p.prua - prima, 360.0)) * 60.0;
                    prua_max_s = std::max(prua_max_s, s);
                    oltre = std::max(oltre, s / (9.80665 * std::tan(25.5 * 3.14159265 / 180.0) / std::max(p.velocita, 40.0) * 57.2958));
                }
                prima = p.prua;
            }
            MESSAGE(v.nominativo << ": virata di " << giro << "°, massimo " << prua_max_s << " °/s, rispetto ai 25° " << oltre);
            CHECK(prua_max_s > 0.3);
            CHECK(oltre < 1.05);
            return;
        }
    }
    FAIL("nessuna virata trovata");
}

TEST_CASE("voli vivi: chi ti vede scansa, poi torna sul piano") {
    const CalendarioAereo c = calendario();
    constexpr double T0 = 36000.0;
    const int i = in_crociera(c, T0);
    const VoloCalendario& v = c.voli()[static_cast<std::size_t>(i)];
    VoliVivi w = vivi(c);
    PosaVolo p;
    for (int n = 0; n < 60 * 30; ++n) {
        const PosaVolo q = v.posa(T0 + n / 60.0);
        w.passo(T0 + n / 60.0, 1.0 / 60.0, q.x + 20000.0, q.y, q.z);
    }
    REQUIRE(w.posa(i, p));
    const double prua0 = p.prua;
    w.evita(i, 1.0, T0 + 30.0, T0 + 30.0 + 20.0);
    double max_giro = 0.0, max_scarto = 0.0;
    for (int n = 0; n < 60 * 500; ++n) {
        const double t = T0 + 30.0 + n / 60.0;
        const PosaVolo q = v.posa(t);
        w.passo(t, 1.0 / 60.0, q.x + 20000.0, q.y, q.z);
        REQUIRE(w.posa(i, p));
        if (n < 60 * 25) max_giro = std::max(max_giro, std::remainder(p.prua - prua0, 360.0));
        max_scarto = std::max(max_scarto, std::hypot(p.x - q.x, p.y - q.y));
    }
    const PosaVolo q = v.posa(T0 + 530.0);
    const double finale = std::hypot(p.x - q.x, p.y - q.y);
    MESSAGE("giro " << max_giro << "°, scarto massimo " << max_scarto << " m, dopo otto minuti " << finale << " m");
    CHECK(max_giro > 15.0);
    CHECK(max_scarto > 500.0);
    CHECK(finale < 500.0);
}

namespace {
// Il Prizrak davanti a un volo in quota, a pochi km, dritto verso di lui: il cielo del 17/10/1986 alle 10
std::unique_ptr<VoloProva> davanti(std::string& nome, int& indice, double distanza_m, double ora = 10.0) {
    const double t = ora * 3600.0;
    const CalendarioAereo c = [] {
        CalendarioAereo k = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
        k.genera(290, 1986, 1.0, 1.0);
        return k;
    }();
    double bx = 0, by = 0;
    terreno().metri(50.55, 9.68, bx, by);
    const VoloCalendario* scelto = nullptr;
    for (std::size_t i = 0; i < c.voli().size(); ++i) {
        const auto& v = c.voli()[i];
        if (!v.attivo(t) || !v.attivo(t + 300.0)) continue;
        const PosaVolo p = v.posa(t);
        if (p.z > 6000.0 && std::abs(p.vz) < 0.5 && std::abs(v.posa(t + 120.0).vz) < 0.5 && std::hypot(p.x - bx, p.y - by) < 150000.0) {
            scelto = &v;
            indice = static_cast<int>(i);
            break;
        }
    }
    if (!scelto) return nullptr;
    nome = scelto->nominativo;
    const PosaVolo p = scelto->posa(t);
    const double pr = p.prua * 3.14159265358979 / 180.0, x = p.x + std::sin(pr) * distanza_m, y = p.y + std::cos(pr) * distanza_m;
    double lat = 0, lon = 0;
    terreno().gradi(x, y, lat, lon);
    auto v = std::make_unique<VoloProva>(DATI);
    RegoleVolo solo_civili;   // così l'indice del volo resta quello di questo calendario
    solo_civili.traffico_militare = 0.0;
    solo_civili.caccia = false;
    v->imposta_regole(solo_civili);
    v->imposta_ora(t);
    v->imposta_partenza(lat, lon, p.z + 150.0 - terreno().quota(x, y), std::fmod(p.prua + 180.0, 360.0));
    v->imposta_sole(290, ora, lat, lon);
    return v;
}
}  // namespace

TEST_CASE("voli vivi: in volo. Di giorno, chi ti vede arrivare scansa e lo dice alla radio") {
    // ogni equipaggio ti vede o no sempre allo stesso modo: il 70% di giorno. Quelli che ti vedono virano
    int visti = 0, virati = 0, provati = 0, sentiti = 0, pieni = 0;
    for (int k = 7; k < 17; ++k) {
        std::string nome;
        int i = -1;
        auto v = davanti(nome, i, 6000.0, k);
        if (!v) continue;
        v->radio_leve(true, true, 2);
        bool vira = false, pieno = false, detto = false;
        double piu_vicino = 1e9;
        for (int n = 0; n < 60 * 40; ++n) {
            v->passo({}, 1.0 / 60.0);
            if (!v->voli_vivi()) continue;
            PosaVolo p;
            if (!v->voli_vivi()->posa(i, p)) continue;
            VoliVivi::Livello l;
            v->voli_vivi()->livello(i, l);
            pieno = pieno || l == VoliVivi::Livello::pieno;
            const auto& s = v->aereo().stato();
            piu_vicino = std::min(piu_vicino, std::hypot(std::hypot(p.x - s.x, p.y - s.y), p.z - s.z));
            if (std::abs(p.rollio) > 15.0) vira = true;
            if (v->etere())
                for (const Trasmissione& q : v->etere()->recenti())
                    if (q.evento == EventoRadio::rapporto && q.volo == i) detto = true;
        }
        bool rapporto = false;
        for (const auto& f : v->fatti_cielo()) rapporto = rapporto || (f.tipo == FattoCielo::Tipo::rapporto && f.testo.find(nome) != std::string::npos);
        MESSAGE(nome << ": il più vicino a " << piu_vicino << " m, pieno " << pieno << ", visto " << rapporto << ", vira " << vira << ", detto " << detto);
        ++provati;
        if (pieno) ++pieni;
        if (rapporto) {
            ++visti;
            if (vira) ++virati;
            if (detto) ++sentiti;
        }
        CHECK(v->schiantato() == false);
    }
    CHECK(pieni > 0);
    CHECK(visti > 0);
    CHECK(virati == visti);
    CHECK(sentiti > 0);
}

TEST_CASE("voli vivi: di notte le luci di navigazione forti ti fanno vedere come di giorno; spente quasi mai (0.72.6)") {
    // lo stesso incontro, con le luci forti e senza: chi ti vede lo dice al controllore. Fino alla 0.72.5 contava solo la formazione
    const auto visti = [](bool luci) {
        int n = 0;
        for (const double ora : {21.0, 21.5, 22.0, 22.5, 23.0, 2.0}) {
            std::string nome;
            int i = -1;
            auto v = davanti(nome, i, 6000.0, ora);
            if (!v) continue;
            if (luci) v->comando_manopola("navig"), v->comando_manopola("navig");
            REQUIRE(v->luci_nav() == (luci ? 2 : 0));
            for (int k = 0; k < 60 * 40; ++k) v->passo({}, 1.0 / 60.0);
            bool rapporto = false;
            for (const auto& f : v->fatti_cielo()) rapporto = rapporto || (f.tipo == FattoCielo::Tipo::rapporto && f.testo.find(nome) != std::string::npos);
            n += rapporto ? 1 : 0;
        }
        return n;
    };
    const int con = visti(true), senza = visti(false);
    MESSAGE("di notte, visti con le luci di navigazione " << con << ", senza " << senza);
    CHECK(con > senza);
    CHECK(con > 0);
}

TEST_CASE("voli vivi: colpito in volo, cade, arriva al suolo e il mondo lo sente. Lo chiamano e non risponde") {
    std::string nome;
    int i = -1;
    auto v = davanti(nome, i, 30000.0);
    REQUIRE(v != nullptr);
    for (int n = 0; n < 60 * 5; ++n) v->passo({}, 1.0 / 60.0);
    REQUIRE(v->prova_colpisci_volo(nome));
    const int crateri = v->crateri_mondo();
    bool chiamato = false, a_terra = false;
    const VoloCalendario& w = v->calendario_aereo()->voli()[static_cast<std::size_t>(i)];
    CHECK(w.colpito);
    const double arrivo = w.t_arrivo;
    for (int n = 0; n < 60 * 500; ++n) {
        v->passo({}, 1.0 / 60.0);
        if (v->etere())
            for (const Trasmissione& q : v->etere()->recenti())
                if (q.evento == EventoRadio::persa && q.volo == i) chiamato = true;
    }
    for (const auto& f : v->fatti_cielo()) a_terra = a_terra || f.chi == "Relitto";
    MESSAGE(nome << ": al suolo dopo " << arrivo - (10.0 * 3600.0 + 5.0) << " s, chiamato " << chiamato << ", crateri " << crateri << " → " << v->crateri_mondo());
    CHECK(a_terra);
    CHECK(chiamato);
    CHECK(v->crateri_mondo() >= crateri);
}

TEST_CASE("voli vivi: il costo del cielo con la radio accesa") {
    std::string nome;
    int i = -1;
    auto v = davanti(nome, i, 6000.0);
    REQUIRE(v != nullptr);
    for (int n = 0; n < 60 * 5; ++n) v->passo({}, 1.0 / 60.0);
    const auto t0 = prizrak::OrologioCpu::now();
    constexpr int PASSI = 60 * 30;
    for (int n = 0; n < PASSI; ++n) v->passo({}, 1.0 / 60.0);
    const double us = std::chrono::duration<double, std::micro>(prizrak::OrologioCpu::now() - t0).count() / PASSI;
    MESSAGE("un passo di tutto il volo: " << us << " µs su 16 667; vivi " << v->voli_vivi()->attivi() << "+" << v->voli_vivi()->pieni());
    CHECK(us < 16667.0);
}
