#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "avversario.hpp"
#include "doctest.h"
#include "orologio_cpu.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/tela.hpp"
#include "tavolo.hpp"
#include "missione.hpp"
#include "nato.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "pilota_tratti.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 97 (regola avversario_097; docs/10_progetto_missioni_traffico_conflitto.md §3.5, §8.1 riga 97; concept 05 §5.2, §5.3, §6.4): l'avversario in
// pace e in crisi. Le prove: i numeri dei file; a regola spenta il calendario e lo scenario di prima; un giorno di crisi generato (pattuglie in
// orbita, rinforzi, ricognizione più fitta, pattuglie del Patto, meno addestramento) e il suo costo; un giorno di guerra fredda con l'addestramento
// basso e la ricognizione lungo il confine; la dispersione (reparti fuori dai siti noti, veri per chi difende); il fascicolo del bersaglio che
// invecchia; «dopo che ci ha scoperti»; il volo di crisi intero rigiocato dal nastro; «Porta aperta» con l'impronta di sempre.
namespace {
const std::string DATI_A = PRIZRAK_DATI;
constexpr double DT_A = 1.0 / 60.0;

const Terreno& terreno_a() {
    static const Terreno t = Terreno::carica(DATI_A + "/terreno/fulda");
    return t;
}
CalendarioAereo giorno_a(const EventiCalendario& ev, int giorno = 290) {
    CalendarioAereo c = CalendarioAereo::carica(DATI_A + "/traffico_aereo/rete.toml", terreno_a());
    c.eventi(ev);
    c.genera(giorno, 1986, 1.0, 1.0, {}, 1.0);
    return c;
}
using ChiaveA = std::tuple<int, long long, std::string>;
ChiaveA chiave_a(const VoloCalendario& v) { return {v.coda, std::llround(v.t_partenza * 1000.0), v.nominativo}; }
bool stessi_punti_a(const VoloCalendario& a, const VoloCalendario& b) {
    if (a.punti.size() != b.punti.size()) return false;
    for (std::size_t i = 0; i < a.punti.size(); ++i)
        if (a.punti[i].t != b.punti[i].t || a.punti[i].x != b.punti[i].x || a.punti[i].y != b.punti[i].y || a.punti[i].z != b.punti[i].z) return false;
    return true;
}
ComandiBanco invio_a() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
void foto_a(ScenaMissione& m, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_097");
    if (!c) return;
    Tela t;
    m.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", m.palette());
}
// Una scena su quel foglio, a quel gradino, con quella regola e quello stato del teatro, ferma al briefing
std::unique_ptr<ScenaMissione> scena_a(const std::string& foglio, Gradino g, bool regola, const StatoTeatro* teatro = nullptr) {
    auto m = std::make_unique<ScenaMissione>(DATI_A, DATI_A + "/missioni/" + foglio + ".toml");
    m->opzioni_gioco().regole.avversario_097 = regola;
    m->imposta_gradino(g);
    if (teatro) m->imposta_stato(*teatro);
    m->ricarica();
    return m;
}
std::vector<std::array<double, 2>> radar_missione(const VoloProva& v) {
    std::vector<std::array<double, 2>> r;
    for (const auto& e : v.difesa()->elementi())
        if (e.radar >= 0 && e.posto.empty() && e.batteria >= 0) r.push_back({v.difesa()->radar()[static_cast<std::size_t>(e.radar)]->x(), v.difesa()->radar()[static_cast<std::size_t>(e.radar)]->y()});
    return r;
}
}  // namespace

TEST_CASE("avversario 0.97: i numeri dei file; la dispersione e l'informazione come funzioni del seme") {
    const DatiAvversario d = DatiAvversario::carica(DATI_A + "/scenari/avversario_097.toml");
    CHECK(d.p_notte == doctest::Approx(0.5));
    CHECK(d.p_notte_scoperti > d.p_notte);
    CHECK(d.p_esca == doctest::Approx(0.2));
    CHECK(d.scoperti_grado == 3);
    CHECK(d.mobile("patriot"));
    CHECK_FALSE(d.mobile("nike"));
    CHECK(d.lungo("patriot"));
    CHECK(d.info_crisi_ore[1] < 24.0 * d.info_fredda_giorni[0] * 2.0);
    // la crisi è la stessa per tutte le sortite del teatro, ed è cominciata prima del 17 ottobre
    const CrisiTeatro c = CrisiTeatro::di(d, 1986, 290);
    CHECK(c.inizio_t <= 288 * 24.0 + d.ora_spostamento);
    CHECK(c.inizio_t >= 284 * 24.0 + d.ora_spostamento);
    CHECK(CrisiTeatro::di(d, 1986, 291).inizio_t == c.inizio_t);
    // prima della crisi al sito di pace, la prima notte via, poi solo avanti
    CHECK(posizione_reparto(d, c, 1986, "missione", c.inizio_t - 1.0, -1.0) == -1);
    CHECK(posizione_reparto(d, c, 1986, "missione", c.inizio_t, -1.0) == 0);
    int prima = -1;
    for (double t = c.inizio_t; t < c.inizio_t + 24.0 * 30; t += 6.0) {
        const int p = posizione_reparto(d, c, 1986, "missione", t, -1.0);
        CHECK(p >= prima);
        prima = p;
    }
    // il fascicolo che invecchia: su molti teatri, un'informazione più vecchia sbaglia più spesso; dopo la scoperta ancora di più. Alle 22, un'informazione
    // di 12 ore non ha una notte in mezzo: mai sbagliata
    int sbagli_12 = 0, sbagli_60 = 0, sbagli_60_scoperti = 0;
    const int N = 2000;
    for (int s = 0; s < N; ++s) {
        const std::uint64_t seme = 1000 + static_cast<std::uint64_t>(s);
        const CrisiTeatro k = CrisiTeatro::di(d, seme, 290);
        const double t = 290 * 24.0 + 22.0;
        const int vero = posizione_reparto(d, k, seme, "missione", t, -1.0);
        sbagli_12 += posizione_reparto(d, k, seme, "missione", t - 12.0, -1.0) != vero;
        sbagli_60 += posizione_reparto(d, k, seme, "missione", t - 60.0, -1.0) != vero;
        const double sc = t - 70.0;
        sbagli_60_scoperti += posizione_reparto(d, k, seme, "missione", t - 60.0, sc) != posizione_reparto(d, k, seme, "missione", t, sc);
    }
    MESSAGE("su " << N << " teatri, batteria fuori dal sito noto: informazione di 12 ore " << sbagli_12 << ", di 60 ore " << sbagli_60 << ", di 60 ore dopo la scoperta " << sbagli_60_scoperti);
    CHECK(sbagli_12 == 0);
    CHECK(sbagli_60 > N / 2);
    CHECK(sbagli_60_scoperti > sbagli_60);
    // l'età dell'informazione: in crisi ore, in guerra fredda giorni, e coperta dopo la scoperta
    for (int g = 280; g < 300; ++g) {
        const double crisi = eta_informazione_h(d, 1986, g, Gradino::crisi, false), fredda = eta_informazione_h(d, 1986, g, Gradino::guerra_fredda, false);
        CHECK(crisi >= d.info_crisi_ore[0]);
        CHECK(crisi <= d.info_crisi_ore[1]);
        CHECK(fredda >= 24.0 * d.info_fredda_giorni[0]);
        CHECK(eta_informazione_h(d, 1986, g, Gradino::guerra_fredda, true) == doctest::Approx(fredda * d.coperte_x));
    }
    CHECK(data_teatro(290 * 24.0 + 3.0) == "17.10");
    CHECK(data_teatro(288 * 24.0 + 23.0) == "15.10");
}

TEST_CASE("avversario 0.97: a regola spenta il calendario di prima; un giorno di crisi generato, coerente, e quanto costa") {
    EventiCalendario e0, e1;
    e1.avversario = 1;
    const auto t0 = prizrak::OrologioCpu::now();
    const CalendarioAereo base = giorno_a(e0);
    const auto t1 = prizrak::OrologioCpu::now();
    const CalendarioAereo crisi = giorno_a(e1);
    const auto t2 = prizrak::OrologioCpu::now();
    const auto ms = [](auto a, auto b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
    MESSAGE("genera il 17 ottobre: di prima " << ms(t0, t1) << " ms, in crisi " << ms(t1, t2) << " ms; voli " << base.voli().size() << " e " << crisi.voli().size() << " (nuovi " << crisi.effetto_avversario().nuovi
                                              << ", addestramento a terra " << crisi.effetto_avversario().a_terra << ")");
    // a regola spenta (avversario −1, di serie): bit per bit quello che si generava prima, anche senza i dati nuovi letti
    {
        CalendarioAereo c = CalendarioAereo::carica(DATI_A + "/traffico_aereo/rete.toml", terreno_a());
        c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
        CHECK(c.impronta() == base.impronta());
        CHECK(base.effetto_avversario().nuovi == 0);
        CHECK(base.effetto_avversario().a_terra == 0);
        for (const auto& v : base.voli()) CHECK(v.missione != "PATTUGLIA");
    }
    REQUIRE(crisi.dati_avversario().addestramento.size() == 6u);
    // i voli di sempre in crisi: tutti uguali, salvo l'addestramento che resta a terra; quelli nuovi hanno code nuove
    std::map<ChiaveA, const VoloCalendario*> nuovi;
    std::set<int> code_base;
    for (const auto& v : base.voli()) code_base.insert(v.coda);
    std::map<ChiaveA, const VoloCalendario*> in_crisi;
    for (const auto& v : crisi.voli()) in_crisi[chiave_a(v)] = &v;
    int addestra_base = 0, addestra_crisi = 0, tolti = 0;
    const auto& ad = crisi.dati_avversario().addestramento;
    for (const auto& v : base.voli()) {
        const bool addestra = v.genere == GenereVolo::militare && std::find(ad.begin(), ad.end(), v.missione) != ad.end();
        addestra_base += addestra;
        const auto it = in_crisi.find(chiave_a(v));
        if (it == in_crisi.end()) {
            CHECK(addestra);   // manca solo chi fa addestramento
            ++tolti;
            continue;
        }
        CHECK(stessi_punti_a(v, *it->second));
        addestra_crisi += addestra;
    }
    MESSAGE("addestramento NATO del giorno: " << addestra_base << " voli di prima, " << addestra_crisi << " in crisi");
    CHECK(tolti == crisi.effetto_avversario().a_terra);
    CHECK(addestra_crisi < addestra_base);
    CHECK(addestra_crisi > 0);
    // le missioni nuove: pattuglie di giorno in orbita in quota, rinforzi, ricognizione anche di notte, il Patto lungo il confine. Ognuna col suo
    // piano, la sua radio, le code dopo quelle di sempre
    std::map<std::string, int> per_missione;
    int pattuglie_a_mezzogiorno = 0, patto_di_notte = 0, ricognizione_notte = 0;
    for (const auto& v : crisi.voli()) {
        if (code_base.count(v.coda)) continue;
        ++per_missione[v.missione];
        CHECK(v.coda >= static_cast<int>(code_base.size()));
        CHECK_FALSE(v.punti.empty());
        if (v.missione == "PATTUGLIA") {
            CHECK(v.radio == "GCI_NATO");
            CHECK_FALSE(v.patto);
            if (v.attivo(12 * 3600.0)) pattuglie_a_mezzogiorno += std::abs(v.posa(12 * 3600.0).z - 7600.0) < 50.0;
            CHECK((v.t_partenza >= 6.5 * 3600.0 || !v.oggi));
        }
        if (v.missione == "PATTUGLIA_PATTO") {
            CHECK(v.patto);
            CHECK(v.radio == "GCI_PATTO");
            for (const double ora : {23.0, 26.0})
                if (v.attivo(ora * 3600.0) && std::abs(v.posa(ora * 3600.0).z - 6000.0) < 50.0) ++patto_di_notte;
        }
        if (v.missione == "RICOGNIZIONE" && (v.t_partenza < 6 * 3600.0 || v.t_partenza > 20 * 3600.0)) ++ricognizione_notte;
    }
    std::string elenco;
    for (const auto& [k, n] : per_missione) elenco += " " + k + " " + std::to_string(n);
    MESSAGE("voli nuovi della crisi:" << elenco << "; pattuglie in orbita a mezzogiorno " << pattuglie_a_mezzogiorno << ", pattuglie del Patto in orbita di notte " << patto_di_notte);
    CHECK(per_missione["PATTUGLIA"] >= 6);
    CHECK(per_missione["RINFORZO"] >= 3);
    CHECK(per_missione["PATTUGLIA_PATTO"] >= 6);
    CHECK(pattuglie_a_mezzogiorno > 0);
    CHECK(patto_di_notte > 0);
    // lo stesso seme, lo stesso giorno di crisi
    CHECK(giorno_a(e1).impronta() == crisi.impronta());
}

TEST_CASE("avversario 0.97: un giorno di guerra fredda col traffico di sempre: addestramento basso nelle aree e negli orari, ricognizione lungo il confine") {
    // il calendario del volo in guerra fredda è quello di prima (la regola non tocca il calendario); qui che cosa contiene
    int basso = 0, fuori_orario = 0, ricognizioni = 0, giorni_con = 0;
    for (int g = 286; g < 300; ++g) {
        const CalendarioAereo c = giorno_a({}, g);
        int r = 0;
        for (const auto& v : c.voli()) {
            if (!v.oggi || v.genere != GenereVolo::militare) continue;
            if (v.missione.rfind("BASSO_", 0) == 0) {
                ++basso;
                fuori_orario += v.t_partenza < 8.0 * 3600.0 || v.t_partenza > 16.5 * 3600.0;
            }
            if (v.missione == "RICOGNIZIONE") ++r;
        }
        ricognizioni += r, giorni_con += r > 0;
    }
    MESSAGE("dal 13 al 26 ottobre: " << basso << " voli bassi d'addestramento (" << fuori_orario << " fuori dalle 8–16:30), " << ricognizioni << " voli di ricognizione al confine in " << giorni_con << " giorni");
    CHECK(basso > 100);
    CHECK(fuori_orario == 0);
    CHECK(ricognizioni > 0);
    // in volo: «Misura» (guerra fredda) ha il calendario di prima a regola accesa e spenta, e la riga delle difese col satellite
    const auto a = scena_a("misura", Gradino::guerra_fredda, true), b = scena_a("misura", Gradino::guerra_fredda, false);
    CHECK(a->volo().avversario().attivo);
    CHECK_FALSE(a->volo().avversario().crisi);
    CHECK(a->volo().avversario().esche.empty());
    CHECK_FALSE(b->volo().avversario().attivo);
    CHECK(radar_missione(a->volo()) == radar_missione(b->volo()));
    const auto righe = a->righe_difese();
    REQUIRE_FALSE(righe.empty());
    MESSAGE("a matita: " << righe[0]);
    CHECK(righe[0].find("FOTO SATELLITE") != std::string::npos);
    CHECK(b->righe_difese().empty());
    a->passo(invio_a(), DT_A), b->passo(invio_a(), DT_A);
    for (int i = 0; i < 120; ++i) a->passo({}, DT_A), b->passo({}, DT_A);
    REQUIRE(a->volo().calendario_cielo());
    REQUIRE(b->volo().calendario_cielo());
    CHECK(a->volo().calendario_cielo()->impronta() == b->volo().calendario_cielo()->impronta());
    CHECK(a->impronta() == b->impronta());
}

TEST_CASE("avversario 0.97: un giorno di crisi nel volo: reparti fuori dai siti noti, veri per chi difende; la carta li mette dove li sa il comando") {
    const auto a = scena_a("bersaglio_di_controllo", Gradino::crisi, true), b = scena_a("bersaglio_di_controllo", Gradino::crisi, false);
    const auto& avv = a->volo().avversario();
    REQUIRE(avv.attivo);
    REQUIRE(avv.crisi);
    CHECK_FALSE(b->volo().avversario().attivo);
    // la batteria della missione: lasciato il sito di pace, sta dove l'ha portata la dispersione, e il suo radar lo dice
    REQUIRE(avv.batterie_vere.count("missione"));
    const auto vero = avv.batterie_vere.at("missione"), noto = avv.batterie_note.at("missione");
    const double km = std::hypot(vero[0], vero[1]) / 1000.0;
    MESSAGE("batteria della missione: posto " << avv.indice_vero.at("missione") << ", a " << km << " km dal sito di pace; il comando la sa al posto " << avv.indice_noto.at("missione")
                                             << " (informazione " << avv.fonte << " di " << avv.eta_h << " ore); esche " << avv.esche.size() << "; reparti NATO spostati " << avv.reparti.size());
    CHECK(avv.indice_vero.at("missione") >= 0);
    CHECK(km >= 2.9);
    CHECK(km <= 10.1);
    const auto ra = radar_missione(a->volo()), rb = radar_missione(b->volo());
    REQUIRE(ra.size() == rb.size());
    REQUIRE_FALSE(ra.empty());
    for (std::size_t i = 0; i < ra.size(); ++i) {
        CHECK(ra[i][0] - rb[i][0] == doctest::Approx(vero[0]).epsilon(1e-9));
        CHECK(ra[i][1] - rb[i][1] == doctest::Approx(vero[1]).epsilon(1e-9));
    }
    // la carta e la lista: dove la sa il comando
    const auto sc = a->volo().scarto_noto("", 0);
    CHECK(sc[0] == doctest::Approx(vero[0] - noto[0]));
    CHECK(sc[1] == doctest::Approx(vero[1] - noto[1]));
    // i reparti mobili dello scenario NATO: dove la dispersione li ha portati, coi loro pezzi
    ArmiNato* na = a->volo().nato_per_prova();
    ArmiNato* nb = b->volo().nato_per_prova();
    REQUIRE(na);
    REQUIRE(nb);
    REQUIRE(na->pezzi().size() == nb->pezzi().size());
    int mossi = 0;
    for (std::size_t k = 0; k < na->pezzi().size(); ++k) {
        const auto& p = na->pezzi()[k];
        const auto& q = nb->pezzi()[k];
        if (p.reparto < 0) continue;   // le armi di reparto delle colonne: stanno con la colonna
        const std::string rep = na->dati().reparti[static_cast<std::size_t>(p.reparto)].nome;
        const auto it = avv.reparti.find(rep);
        const double dx = it == avv.reparti.end() ? 0.0 : it->second[0], dy = it == avv.reparti.end() ? 0.0 : it->second[1];
        CHECK(p.x - q.x == doctest::Approx(dx));
        CHECK(p.y - q.y == doctest::Approx(dy));
        CHECK(p.stato == q.stato);
        mossi += dx != 0.0 || dy != 0.0;
    }
    CHECK(mossi > 0);
    // le righe a matita e il calendario del volo con le pattuglie del Patto in orbita
    const auto righe = a->righe_difese();
    REQUIRE(righe.size() >= 2u);
    MESSAGE("a matita: " << righe[0] << " / " << righe[1]);
    CHECK(righe[1].find("DI NOTTE") != std::string::npos);
    foto_a(*a, "crisi_briefing");
    a->passo(invio_a(), DT_A);
    for (int i = 0; i < 120; ++i) a->passo({}, DT_A);
    REQUIRE(a->volo().calendario_cielo());
    const double t_s = 21.0 * 3600.0 + 42.0 * 60.0;
    int patto = 0, nuovi = 0;
    for (const auto& v : a->volo().calendario_cielo()->voli()) {
        nuovi += v.missione == "PATTUGLIA_PATTO" || v.missione == "RINFORZO" || v.missione == "PATTUGLIA";
        if (v.missione == "PATTUGLIA_PATTO" && v.attivo(t_s) && !v.posa(t_s).a_terra) ++patto;
    }
    MESSAGE("alle 21:42 in orbita lungo il confine " << patto << " MiG-23 del Patto; voli di crisi del giorno " << nuovi);
    CHECK(patto > 0);
    CHECK(a->volo().calendario_cielo()->effetto_avversario().nuovi > 0);
}

TEST_CASE("avversario 0.97: dopo che ci ha scoperti. La fine del volo lo scrive; in guerra fredda SAM accesi, informazione coperta, esche; in crisi la dispersione accelera") {
    // chi lo scrive: una prova NATO dal grado 3 in un volo di guerra fredda o di crisi; non in guerra, non a regola spenta, non con meno del grado 3
    for (const auto& [g, regola, grado, atteso] : std::vector<std::tuple<Gradino, bool, int, bool>>{
             {Gradino::guerra_fredda, true, 3, true}, {Gradino::crisi, true, 4, true}, {Gradino::guerra_fredda, true, 2, false}, {Gradino::guerra_convenzionale, true, 3, false}, {Gradino::guerra_fredda, false, 3, false}}) {
        auto v = std::make_unique<VoloProva>(DATI_A);
        RegoleVolo r = v->regole();
        r.avversario_097 = regola;
        v->imposta_regole(r);
        v->gradino(g);
        v->prove_prova().aggiungi(grado, ParteProva::nato, 100.0, "traccia:prova", "una traccia");
        const StatoTeatro s = v->chiudi_sortita(1200.0);
        CAPTURE(nome_gradino(g));
        CAPTURE(grado);
        CHECK((s.scoperti_h >= 0.0) == atteso);
        if (atteso) {
            const StatoTeatro t = StatoTeatro::da_testo(s.in_testo());
            CHECK(std::abs(t.scoperti_h - s.scoperti_h) < 1e-3);
        }
    }
    // guerra fredda, scoperti un giorno e mezzo prima di partire: SAM non pronti accesi, informazione più vecchia, esche dal giorno dopo
    StatoTeatro scoperti;
    scoperti.sortite = 1, scoperti.inizio_h = 2.0, scoperti.ora_h = 40.0, scoperti.scoperti_h = 2.0 + 40.0 - 36.0;
    StatoTeatro vecchio = scoperti;
    vecchio.scoperti_h = 2.0 + 40.0 - 24.0 * 12;   // dodici giorni prima: la reazione è finita
    const auto a = scena_a("misura", Gradino::guerra_fredda, true, &scoperti), b = scena_a("misura", Gradino::guerra_fredda, true, &vecchio), c = scena_a("misura", Gradino::guerra_fredda, false, &scoperti);
    const auto& avv = a->volo().avversario();
    CHECK(avv.scoperti);
    CHECK(avv.pronte);
    CHECK_FALSE(b->volo().avversario().scoperti);
    CHECK(avv.eta_h > b->volo().avversario().eta_h);
    MESSAGE("guerra fredda dopo la scoperta: informazione di " << avv.eta_h / 24.0 << " giorni (senza: " << b->volo().avversario().eta_h / 24.0 << "), esche " << avv.esche.size());
    const auto righe = a->righe_difese();
    REQUIRE(righe.size() >= 2u);
    CHECK(righe.back().find("CI HANNO VISTI") != std::string::npos);
    // le batterie non pronte in pace (il Nike di Schöneck, il Patriot di Hanau) sono in posizione, coi radar accesi
    ArmiNato* na = a->volo().nato_per_prova();
    ArmiNato* nc = c->volo().nato_per_prova();
    REQUIRE(na);
    REQUIRE(nc);
    int accesi_a = 0, accesi_c = 0;
    for (const auto& p : na->pezzi()) accesi_a += p.stato == StatoPezzo::in_posizione;
    for (const auto& p : nc->pezzi()) accesi_c += p.stato == StatoPezzo::in_posizione;
    MESSAGE("pezzi NATO in posizione: " << accesi_a << " dopo la scoperta, " << accesi_c << " senza");
    CHECK(accesi_a > accesi_c);
    // le esche su molti teatri: ne arrivano, e restano fuori dalla carta se l'informazione è di prima
    int esche = 0, note = 0;
    for (const auto& e : avv.esche) ++esche, note += e.nota;
    CHECK(note <= esche);
    foto_a(*a, "guerra_fredda_scoperti_briefing");
}

TEST_CASE("avversario 0.97: il volo di crisi intero, rigiocato dal nastro; il debriefing coi reparti dov'erano") {
    auto m = scena_a("poligono_in_casa", Gradino::crisi, true);
    m->passo(invio_a(), DT_A);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    m->volo().radio_sintonia(19);   // il canale del comando
    PilotaTratti pilota;
    for (int i = 0; i < 60 * 3600 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_A);
    std::string oss;
    for (const auto& r : m->missione().osservazioni()) oss += "\n    " + r;
    MESSAGE("volo di crisi: " << m->passi() << " passi, esito " << std::string(nome_esito(m->missione().esito())) << ", voto " << m->missione().voto() << oss);
    CHECK(m->fase() == ScenaMissione::Fase::debriefing);
    CHECK(m->volo().avversario().crisi);
    CHECK(m->missione().esito() == EsitoMissione::riuscita);   // come alla 0.88.1 (prove_volo_intero_0881): dentro il piano nessuno spara
    if (const char* q = std::getenv("PRIZRAK_NASTRO_097_CRISI")) m->registro().salva(q);
    foto_a(*m, "crisi_debriefing");
    const RegistroComandi nastro = RegistroComandi::da_byte(m->registro().in_byte());
    ScenaReplay r(DATI_A, nastro);
    r.completa();
    CHECK_FALSE(r.divergenza());
    CHECK(r.dal_vivo().opzioni_gioco().regole.avversario_097);
    CHECK(r.dal_vivo().volo().avversario() == m->volo().avversario());
}

TEST_CASE("avversario 0.97: la regola è spenta per i nastri di prima della 0.97.0 e accesa per quelli di adesso; «Porta aperta» con l'impronta di sempre") {
    ScenaMissione m(DATI_A, DATI_A + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    // 0.98.2: la prova di questa regola, coi nastri rigiocati come versioni di prima, vola sul motore della 0.98.1 (regola modo_c_0982 spenta), dove
    // l'impronta è quella di sempre. Con modo_c_0982 accesa l'impronta di oggi è E85ECF44DFB52EC6 (prove_modo_c_0982.cpp)
    m.opzioni_gioco().regole.modo_c_0982 = false;
    m.passo(invio_a(), DT_A);
    CHECK_FALSE(m.volo().avversario().attivo);   // guerra convenzionale: niente
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT_A);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.opzioni_gioco().regole.avversario_097);
    CHECK(m.passi() == 28776u);
    CHECK(m.impronta() == 0xB11DD66B7D36DB3Cull);   // la 0.98.1: modo_c_0982 spenta
    CHECK(m.missione().esito() == EsitoMissione::parziale);
    CHECK(m.missione().voto() == 3);
    CHECK(m.stato_teatro().scoperti_h < 0.0);   // in guerra la reazione del nodo 97 non c'è
    if (const char* q = std::getenv("PRIZRAK_NASTRO_097")) m.registro().salva(q);
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    for (const char* versione : {"0.97.0", "0.96.0"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI_A, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.avversario_097 == (std::string(versione) == "0.97.0"));
    }
}

TEST_CASE("avversario 0.97: le istantanee (con PRIZRAK_FOTO_097): un giorno di guerra fredda e uno di crisi, il traffico militare sulla carta") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_097");
    if (!cartella) return;
    EventiCalendario e0, e1;
    e1.avversario = 1;
    const CalendarioAereo a = giorno_a(e0), b = giorno_a(e1);
    const ConfineInterno confine = ConfineInterno::carica(DATI_A + "/traffico_aereo/rete.toml", terreno_a());
    const Carattere b7 = Carattere::carica(DATI_A + "/stile/caratteri/gost_b7.fnt");
    const ScenaMissione m(DATI_A, DATI_A + "/missioni/misura.toml");
    Tela t;
    for (int y = 0; y < ALTEZZA_TELA; ++y)
        for (int x = 0; x < LARGHEZZA_TELA; ++x) t.pixel(x, y, tinta::FOGLIO + 13);
    // il riquadro: da 49,9 a 51,9 N, da 8,2 a 12,4 E; i voli militari in aria fra le 8 e le 18
    std::array<double, 2> o{}, n{};
    terreno_a().metri(49.9, 8.2, o[0], o[1]);
    terreno_a().metri(51.9, 12.4, n[0], n[1]);
    const double scala = std::max((n[0] - o[0]) / 310.0, (n[1] - o[1]) / 430.0);
    const auto disegna = [&](const CalendarioAereo& c, bool in_crisi, int x0, const std::string& titolo) {
        const auto sch = [&](double x, double y, int& px, int& py) { px = x0 + static_cast<int>((x - o[0]) / scala), py = 460 - static_cast<int>((y - o[1]) / scala); };
        t.imposta_ritaglio({x0, 30, 312, 432});
        std::map<std::string, int> quanti;
        std::set<int> code_prima;
        if (in_crisi)
            for (const auto& v : a.voli()) code_prima.insert(v.coda);
        for (const auto& v : c.voli()) {
            if (v.genere != GenereVolo::militare || !v.oggi || v.t_arrivo < 8 * 3600.0 || v.t_partenza > 18 * 3600.0) continue;
            ++quanti[v.missione];
            const bool nuovo = in_crisi && !code_prima.count(v.coda);
            const std::uint8_t colore = static_cast<std::uint8_t>(!nuovo ? tinta::GRAFITE + 2 : v.patto ? tinta::MATITA_ROSSA : tinta::MATITA_BLU);
            for (std::size_t i = 0; i + 1 < v.punti.size(); ++i) {
                int ax, ay, bx, by;
                sch(v.punti[i].x, v.punti[i].y, ax, ay);
                sch(v.punti[i + 1].x, v.punti[i + 1].y, bx, by);
                t.linea(ax, ay, bx, by, colore);
                if (nuovo) t.linea(ax + 1, ay, bx + 1, by, colore);
            }
        }
        for (std::size_t i = 0; i + 1 < confine.linea.size(); ++i) {
            int ax, ay, bx, by;
            sch(confine.linea[i][0], confine.linea[i][1], ax, ay);
            sch(confine.linea[i + 1][0], confine.linea[i + 1][1], bx, by);
            t.linea(ax, ay, bx, by, tinta::S_NERO);
            t.linea(ax + 1, ay, bx + 1, by, tinta::S_NERO);
        }
        t.imposta_ritaglio(TELA);
        t.cornice(x0, 30, 312, 432, tinta::S_NERO);
        b7.disegna(t, x0 + 4, 4, titolo, tinta::S_NERO);
        const auto conta = [&](const char* k) { return quanti.count(k) ? quanti.at(k) : 0; };
        const int basso = conta("BASSO_F16") + conta("BASSO_TORNADO") + conta("BASSO_F4") + conta("A10");
        b7.disegna(t, x0 + 4, 13, "8-18: ADDESTRAMENTO BASSO " + std::to_string(basso) + ", RICOGNIZIONE " + std::to_string(conta("RICOGNIZIONE")), tinta::GRAFITE);
        if (in_crisi)
            b7.disegna(t, x0 + 4, 21, "PATTUGLIE " + std::to_string(conta("PATTUGLIA")) + ", RINFORZI " + std::to_string(conta("RINFORZO")) + ", PATTO AL CONFINE " + std::to_string(conta("PATTUGLIA_PATTO")),
                       tinta::MATITA_BLU);
    };
    disegna(a, false, 6, "GUERRA FREDDA, 17.10.1986: I VOLI MILITARI");
    disegna(b, true, 322, "CRISI, 17.10.1986: NUOVI NATO IN BLU, PATTO IN ROSSO");
    t.salva_bmp(std::string(cartella) + "/traffico_militare_due_gradini.bmp", m.palette());
    // un reparto fuori dal sito noto: le batterie I-HAWK della crisi del 17 ottobre (con gli altri siti accesi), dal sito di pace al posto vero,
    // e dove le sa il comando (l'informazione del briefing)
    auto c = std::make_unique<ScenaMissione>(DATI_A, DATI_A + "/missioni/bersaglio_di_controllo.toml");
    c->opzioni_gioco().regole.altri_siti = true;
    c->imposta_gradino(Gradino::crisi);
    c->ricarica();
    const auto& avv = c->volo().avversario();
    REQUIRE(avv.crisi);
    Tela u;
    for (int y = 0; y < ALTEZZA_TELA; ++y)
        for (int x = 0; x < LARGHEZZA_TELA; ++x) u.pixel(x, y, tinta::FOGLIO + 13);
    std::array<double, 2> o2{}, n2{};
    terreno_a().metri(49.6, 8.6, o2[0], o2[1]);
    terreno_a().metri(51.5, 10.6, n2[0], n2[1]);
    const double sc2 = std::max((n2[0] - o2[0]) / 600.0, (n2[1] - o2[1]) / 400.0);
    const auto sch = [&](double x, double y, int& px, int& py) { px = 20 + static_cast<int>((x - o2[0]) / sc2), py = 460 - static_cast<int>((y - o2[1]) / sc2); };
    for (std::size_t i = 0; i + 1 < confine.linea.size(); ++i) {
        int ax, ay, bx, by;
        sch(confine.linea[i][0], confine.linea[i][1], ax, ay);
        sch(confine.linea[i + 1][0], confine.linea[i + 1][1], bx, by);
        u.linea(ax, ay, bx, by, tinta::S_NERO);
    }
    int riga = 0;
    for (const auto& sito : c->volo().siti_di_pace()) {
        {
            const std::string posto = sito.posto;
            const double x = sito.x, y = sito.y;
            const auto v = avv.batterie_vere.at(posto), k = avv.batterie_note.at(posto);
            int px, py, vx, vy, kx, ky;
            sch(x, y, px, py);
            sch(x + v[0], y + v[1], vx, vy);
            sch(x + k[0], y + k[1], kx, ky);
            u.cornice(px - 3, py - 3, 7, 7, tinta::GRAFITE);                     // il sito di pace
            u.linea(kx - 4, ky - 4, kx + 4, ky + 4, tinta::MATITA_BLU);         // dove lo sa il comando
            u.linea(kx - 4, ky + 4, kx + 4, ky - 4, tinta::MATITA_BLU);
            u.rettangolo_pieno(vx - 2, vy - 2, 5, 5, tinta::MATITA_ROSSA);      // dov'è davvero
            u.linea(px, py, vx, vy, tinta::MATITA_ROSSA);
            b7.disegna(u, px + 8, py - 4, posto == "missione" ? std::string("REITERSWIESEN") : posto, tinta::S_NERO);
            const bool sbaglia = v != k;
            b7.disegna(u, 400, 60 + riga * 10,
                       (posto == "missione" ? std::string("REITERSWIESEN") : posto) + ": POSTO " + std::to_string(avv.indice_vero.at(posto)) + ", NOTO " + std::to_string(avv.indice_noto.at(posto)) + (sbaglia ? "  FUORI DAL SITO NOTO" : ""),
                       sbaglia ? tinta::MATITA_ROSSA : tinta::GRAFITE);
            ++riga;
        }
    }
    for (const auto& e : avv.esche) {
        int px, py;
        sch(e.x, e.y, px, py);
        b7.disegna(u, px - 10, py + 6, "ESCA", tinta::MATITA_BLU);
    }
    b7.disegna(u, 20, 6, "CRISI, 17.10.1986, ORE 21:40: LE BATTERIE I-HAWK", tinta::S_NERO);
    b7.disegna(u, 20, 16, "QUADRATO: SITO DI PACE. CROCE BLU: DOVE LA SA IL COMANDO (" + avv.fonte + " DEL " + data_teatro(avv.info_t) + "). ROSSO: DOV'E'.", tinta::GRAFITE);
    u.salva_bmp(std::string(cartella) + "/crisi_reparti_fuori_dal_sito_noto.bmp", m.palette());
}

TEST_CASE("avversario 0.97: «Bersaglio di controllo» in crisi col pilota dei tratti, a regola accesa e spenta (con PRIZRAK_097_CONFRONTO)") {
    if (!std::getenv("PRIZRAK_097_CONFRONTO")) return;
    for (const bool regola : {true, false}) {
        auto m = scena_a("bersaglio_di_controllo", Gradino::crisi, regola);
        m->passo(invio_a(), DT_A);
        m->volo().radio_sintonia(19);
        PilotaTratti pilota;
        for (int i = 0; i < 60 * 3600 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_A);
        MESSAGE("regola " << regola << ": " << m->passi() << " passi, " << std::string(nome_esito(m->missione().esito())) << ", voto " << m->missione().voto());
    }
}
