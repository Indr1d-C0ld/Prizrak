#include <cmath>
#include <numbers>
#include <set>
#include <string>

#include "difesa.hpp"
#include "doctest.h"
#include "missione.hpp"
#include "nucleo/terreno.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Le armi nella scena (nodo 5): i MIM-23B della batteria, lo sgancio della KAB-500L col laser, i danni al sito.
namespace {
const std::string DATI = PRIZRAK_DATI;

int elemento(const DifesaAerea& d, const std::string& nome) {
    for (std::size_t k = 0; k < d.elementi().size(); ++k)
        if (d.elementi()[k].nome == nome) return static_cast<int>(k);
    return -1;
}

// Il Prizrak che vola dritto verso la batteria di Fulda, 900 m sul terreno piatto, di fronte ai radar
struct Avvicinamento {
    Terreno t = Terreno::piatto(1201, 100.0, 300.0);
    DifesaAerea difesa{DATI, DATI + "/scenari/slice_fulda.toml", t};
    FirmaRadar firma = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    BersaglioRadar b;
    double t_s = 0.0;
    Avvicinamento() {
        const Istanza& hpi = difesa.istanze()[difesa.elementi()[static_cast<std::size_t>(elemento(difesa, "HPI della sezione A"))].istanza];
        b.id = 1;
        b.x = hpi.x - 30000.0;
        b.y = hpi.y;
        b.z = 1200.0;
        b.vx = 250.0;
        b.avanti = {1, 0, 0};
        b.destra = {0, -1, 0};
        b.giu = {0, 0, -1};
    }
    void passo() {
        t_s += 1.0 / 60.0;
        b.x += b.vx / 60.0;
        difesa.passo(t_s, 1.0 / 60.0, b, firma, 90.0, 0.0);
    }
};
}  // namespace

TEST_CASE("difesa: gli altri siti del teatro si accendono a richiesta, ogni batteria per sé") {
    const Terreno t = Terreno::piatto(4001, 100.0, 300.0);
    const std::string sc = DATI + "/scenari/slice_fulda.toml";
    const DifesaAerea sola(DATI, sc, t);
    CHECK(sola.batterie() == 1);
    CHECK(sola.radar().size() == 5);
    DifesaAerea tutti(DATI, sc, t, true);
    CHECK(tutti.batterie() == 5);
    CHECK(tutti.radar().size() == 22);   // cinque batterie da quattro radar, due TPS-43E
    // i nomi restano unici, e i lanciatori nella sezione della propria batteria
    std::set<std::string> nomi;
    for (const auto& e : tutti.elementi()) {
        CHECK(nomi.insert(e.nome).second);
        CHECK(e.posto.empty() == (e.batteria <= 0 && e.nome.find(':') == std::string::npos));
        if (e.ruolo == "lanciatore") CHECK(tutti.elementi()[static_cast<std::size_t>(e.sezione)].batteria == e.batteria);
    }
    CHECK(nomi.contains("HPI della sezione A"));
    CHECK(nomi.contains("Wildflecken: HPI della sezione A"));
    // accanto a Wildflecken, quota da vedersi: reagisce quella, Flechtdorf a 120 km no
    const int el = elemento(tutti, "Wildflecken: HPI della sezione A");
    const Istanza& h = tutti.istanze()[tutti.elementi()[static_cast<std::size_t>(el)].istanza];
    const FirmaRadar firma = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    BersaglioRadar b;
    b.id = 1;
    b.x = h.x - 25000.0;
    b.y = h.y;
    b.z = 1200.0;
    b.vx = 250.0;
    b.avanti = {1, 0, 0};
    b.destra = {0, -1, 0};
    b.giu = {0, 0, -1};
    bool lanciata = false;
    double ts = 0.0;
    for (int i = 0; i < 60 * 80 && !lanciata; ++i) {
        ts += 1.0 / 60.0;
        b.x += b.vx / 60.0;
        tutti.passo(ts, 1.0 / 60.0, b, firma, 90.0, 0.0);
        for (const auto& e : tutti.eventi())
            if (e.tipo == TipoEvento::lancio) {
                lanciata = true;
                CHECK(tutti.elementi()[static_cast<std::size_t>(e.elemento)].batteria == tutti.elementi()[static_cast<std::size_t>(el)].batteria);
            }
        tutti.consuma_eventi();
    }
    CHECK(lanciata);
    CHECK(tutti.stato_batteria(tutti.elementi()[static_cast<std::size_t>(el)].batteria) != StatoBatteria::riposo);
    // Flechtdorf è oltre l'ingaggio: nessun illuminatore suo acceso sul Prizrak
    CHECK_FALSE(tutti.radar()[static_cast<std::size_t>(tutti.elementi()[static_cast<std::size_t>(elemento(tutti, "Flechtdorf: HPI della sezione A"))].radar)]->emette_su(1));
    // una bomba su Wildflecken non tocca la batteria della missione
    tutti.colpo(h.x + 3.0, h.y, h.z, "scoppio");
    CHECK(tutti.elementi()[static_cast<std::size_t>(el)].distrutto);
    CHECK_FALSE(tutti.elementi()[static_cast<std::size_t>(elemento(tutti, "HPI della sezione A"))].distrutto);
}

TEST_CASE("difesa: il centro assegna il bersaglio a una batteria sola, coi suoi ritardi; le altre aspettano, salvo l'autodifesa") {
    const Terreno t = Terreno::piatto(4001, 100.0, 300.0);
    DifesaAerea d(DATI, DATI + "/scenari/slice_fulda.toml", t, true);
    REQUIRE(d.ha_centro());
    CHECK(d.batteria_assegnata() == -1);
    CHECK_FALSE(d.centro_sa());
    const int el = elemento(d, "Wildflecken: HPI della sezione A");
    const auto& hpi = d.elementi()[static_cast<std::size_t>(el)];
    const Istanza& h = d.istanze()[hpi.istanza];
    const FirmaRadar firma = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    BersaglioRadar b;
    b.id = 1;
    b.x = h.x - 28000.0;
    b.y = h.y;
    b.z = 1200.0;
    b.vx = 150.0;
    b.avanti = {1, 0, 0};
    b.destra = {0, -1, 0};
    b.giu = {0, 0, -1};
    double ts = 0.0, t_vede = -1.0, t_sa = -1.0, t_ordine = -1.0;
    for (int i = 0; i < 60 * 150 && d.batteria_assegnata() != hpi.batteria; ++i) {
        ts += 1.0 / 60.0;
        b.x += b.vx / 60.0;
        d.passo(ts, 1.0 / 60.0, b, firma, 90.0, 0.0);
        d.consuma_eventi();
        if (t_vede < 0.0 && d.tracciato()) t_vede = ts;
        if (t_sa < 0.0 && d.centro_sa()) t_sa = ts;
    }
    REQUIRE(t_vede >= 0.0);
    REQUIRE(t_sa >= 0.0);
    CHECK(t_sa - t_vede >= 20.0 - 0.1);   // traccia → centro
    CHECK(d.batteria_assegnata() == hpi.batteria);   // la più vicina
    t_ordine = ts;
    // l'ordine ci mette ancora il suo tempo: per un po' non cambia niente nella batteria che lo riceve, se non ha già visto da sé
    CHECK(t_ordine >= t_sa);
    for (int i = 0; i < 60 * 90; ++i) {
        ts += 1.0 / 60.0;
        b.x += b.vx / 60.0;
        d.passo(ts, 1.0 / 60.0, b, firma, 90.0, 0.0);
        d.consuma_eventi();
        // quella della missione è a 26–30 km da qui, oltre l'autodifesa: aspetta
        CHECK(d.stato_batteria(0) == StatoBatteria::riposo);
    }
    CHECK(d.stato_batteria(hpi.batteria) != StatoBatteria::riposo);
    // persa l'unica traccia, il centro dimentica
    b.x = h.x + 500000.0;
    for (int i = 0; i < 60 * 60; ++i) {
        ts += 1.0 / 60.0;
        d.passo(ts, 1.0 / 60.0, b, firma, 90.0, 0.0);
        d.consuma_eventi();
    }
    CHECK(d.batteria_assegnata() == -1);
    CHECK_FALSE(d.centro_sa());
}

TEST_CASE("difesa, 0.73.1: un radar di scoperta distrutto non dice più al centro le tracce che aveva quando si è rotto") {
    const Terreno t = Terreno::piatto(4001, 100.0, 300.0);
    const FirmaRadar firma = FirmaRadar::carica(DATI + "/aerei/prizrak/firma.toml");
    for (const bool regola : {true, false}) {
        DifesaAerea d(DATI, DATI + "/scenari/slice_fulda.toml", t, true);
        d.correzioni_0731(regola);
        const Istanza& h = d.istanze()[d.elementi()[static_cast<std::size_t>(elemento(d, "Wildflecken: HPI della sezione A"))].istanza];
        BersaglioRadar b;
        b.id = 1;
        b.x = h.x - 28000.0, b.y = h.y, b.z = 1200.0, b.vx = 150.0;
        b.avanti = {1, 0, 0}, b.destra = {0, -1, 0}, b.giu = {0, 0, -1};
        double ts = 0.0;
        for (int i = 0; i < 60 * 150 && !d.centro_sa(); ++i) {
            ts += 1.0 / 60.0;
            b.x += b.vx / 60.0;
            d.passo(ts, 1.0 / 60.0, b, firma, 90.0, 0.0);
            d.consuma_eventi();
        }
        REQUIRE(d.centro_sa());
        // via tutti i radar di scoperta, mentre hanno la traccia; e il Prizrak se ne va
        for (std::size_t k = 0; k < d.elementi().size(); ++k) {
            const auto& e = d.elementi()[k];
            if (e.radar >= 0 && !e.distrutto && (e.ruolo == "par" || e.ruolo == "cwar" || e.ruolo == "tps43e")) d.segna_distrutto(e.nome);
        }
        b.x = h.x + 500000.0;
        for (int i = 0; i < 60 * 60; ++i) {
            ts += 1.0 / 60.0;
            d.passo(ts, 1.0 / 60.0, b, firma, 90.0, 0.0);
            d.consuma_eventi();
        }
        // con la regola il centro dimentica; fino alla 0.73.0 i radar rotti tenevano la traccia, e il centro «vedeva» per sempre
        CHECK(d.centro_sa() == !regola);
    }
}

TEST_CASE("difesa: via le antenne di Lauda il centro tace, e ogni batteria fa da sé") {
    const Terreno t = Terreno::piatto(4001, 100.0, 300.0);
    DifesaAerea d(DATI, DATI + "/scenari/slice_fulda.toml", t, true);
    REQUIRE(d.ha_centro());
    double x = 0, y = 0;
    int antenne = 0;
    for (const auto& e : d.elementi())
        if (e.ruolo == "mcc_antenne") {
            const Istanza& i = d.istanze()[e.istanza];
            x += i.x, y += i.y, ++antenne;
        }
    REQUIRE(antenne == 3);
    // un colpo lontano non basta
    d.colpo(x / antenne + 500.0, y / antenne, 300.0, "scoppio");
    CHECK(d.ha_centro());
    // due al centro delle antenne: ci stanno tutte entro una ventina di metri, ma il caso conta
    for (int k = 0; k < 6 && d.ha_centro(); ++k) d.colpo(x / antenne, y / antenne, 300.0, "scoppio");
    CHECK_FALSE(d.ha_centro());
    CHECK(d.batteria_assegnata() == -1);
}

TEST_CASE("strutture: una bomba le rompe, solo vicino; ogni partenza riparte da capo; i reattori e le piste reggono") {
    VoloProva v(DATI);
    REQUIRE_FALSE(v.istanze_luoghi().empty());
    const auto trova = [&](const std::string& modello) {
        for (std::size_t k = 0; k < v.istanze_luoghi().size(); ++k)
            if (v.luoghi().proprieta()[k].modello == modello) return k;
        return std::size_t(-1);
    };
    const std::size_t h = trova("hangar");
    REQUIRE(h != std::size_t(-1));
    CHECK_FALSE(v.istanze_luoghi()[h].relitto);
    v.prova_colpo_strutture(v.istanze_luoghi()[h].x + 2000.0, v.istanze_luoghi()[h].y, v.istanze_luoghi()[h].z);
    CHECK_FALSE(v.istanze_luoghi()[h].relitto);
    v.prova_colpo_strutture(v.istanze_luoghi()[h].x + 1.0, v.istanze_luoghi()[h].y, v.istanze_luoghi()[h].z);
    CHECK(v.istanze_luoghi()[h].relitto);
    const std::size_t r = trova("reattore");
    if (r != std::size_t(-1)) {
        v.prova_colpo_strutture(v.istanze_luoghi()[r].x, v.istanze_luoghi()[r].y, v.istanze_luoghi()[r].z);
        CHECK_FALSE(v.istanze_luoghi()[r].relitto);
    }
    ComandiBanco rip;
    rip.volo.riparti = true;
    v.passo(rip, 1.0 / 60.0);
    CHECK_FALSE(v.istanze_luoghi()[h].relitto);
}

TEST_CASE("missione: gli altri siti non contano negli obiettivi") {
    VoloProva v(DATI);
    v.imposta_altri_siti(true);
    REQUIRE(v.difesa());
    CHECK(v.difesa()->radar().size() == 22);
    const DatiMissione dm = DatiMissione::carica(DATI + "/missioni/porta_aperta.toml", v.terreno());
    Missione mi(dm);
    mi.passo(v, 1.0 / 60.0);
    CHECK(mi.primari_totali() == 2);
}

TEST_CASE("difesa: pronta al lancio parte un MIM-23B dalla sezione dell'HPI, guidato finché illumina") {
    Avvicinamento a;
    int lanci = 0, scoppi = 0, esiti = 0, lanciatore = -1;
    bool guidato = false;
    double t_scoppio = -1.0, t_lancio = -1.0;
    // fino al primo esito sul Prizrak (abbattuto o danneggiato): dopo un missile mancato la batteria rilancia
    for (int i = 0; i < 60 * 120 && esiti == 0; ++i) {
        a.passo();
        for (const auto& e : a.difesa.eventi()) {
            if (e.tipo == TipoEvento::lancio) {
                ++lanci;
                if (lanci == 1) lanciatore = e.elemento;
                if (t_scoppio >= 0.0) CHECK(a.t_s - t_scoppio >= 5.0 - 1e-9);   // intervallo dello scenario
                t_lancio = a.t_s;
                CHECK(a.difesa.stato_batteria() == StatoBatteria::lancio);
                CHECK(a.difesa.missili().size() == 1);   // uno alla volta
            }
            if (e.tipo == TipoEvento::scoppio) {
                ++scoppi;
                t_scoppio = a.t_s;
                CHECK(e.distanza <= 15.0);   // spoletta di prossimità
                CHECK(a.t_s - t_lancio < 80.0);
            }
            if (e.tipo == TipoEvento::abbattuto || e.tipo == TipoEvento::danneggiato) ++esiti;
        }
        a.difesa.consuma_eventi();
        for (const auto& m : a.difesa.missili()) guidato = guidato || m.o.guidato;
    }
    REQUIRE(lanci >= 1);
    const auto& l = a.difesa.elementi()[static_cast<std::size_t>(lanciatore)];
    CHECK(l.ruolo == "lanciatore");
    CHECK(l.missili <= 2);
    CHECK(a.difesa.elementi()[static_cast<std::size_t>(l.sezione)].ruolo == "hpi");
    CHECK(a.difesa.missili_lanciati() == lanci);
    CHECK(guidato);
    CHECK(scoppi == lanci);
    // con lo scoppio entro 15 m p_danno è ≥ 0,92 (data/danni/prizrak.toml): l'esito arriva entro pochi missili
    CHECK(esiti == 1);
    CHECK(lanci <= 3);
}

TEST_CASE("difesa: senza l'HPI il missile perde la guida e la sezione non ingaggia più") {
    Avvicinamento a;
    for (int i = 0; i < 60 * 120 && a.difesa.missili().empty(); ++i) {
        a.passo();
        a.difesa.consuma_eventi();
    }
    REQUIRE(a.difesa.missili().size() == 1);
    const int hpi = a.difesa.missili().front().hpi;
    // l'HPI che guida viene distrutto: una KAB a 3 m
    int el_hpi = -1;
    for (std::size_t k = 0; k < a.difesa.elementi().size(); ++k)
        if (a.difesa.elementi()[k].radar == hpi) el_hpi = static_cast<int>(k);
    REQUIRE(el_hpi >= 0);
    const Istanza& ist = a.difesa.istanze()[a.difesa.elementi()[static_cast<std::size_t>(el_hpi)].istanza];
    a.difesa.colpo(ist.x + 3.0, ist.y, ist.z, "scoppio");
    CHECK(a.difesa.elementi()[static_cast<std::size_t>(el_hpi)].distrutto);
    CHECK_FALSE(a.difesa.radar()[static_cast<std::size_t>(hpi)]->acceso());
    CHECK(ist.relitto);
    bool scoppio_vicino = false;
    for (int i = 0; i < 60 * 3; ++i) {
        a.passo();
        for (const auto& m : a.difesa.missili()) CHECK_FALSE(m.o.guidato);
        for (const auto& e : a.difesa.eventi())
            if (e.tipo == TipoEvento::abbattuto) scoppio_vicino = true;
        a.difesa.consuma_eventi();
    }
    CHECK_FALSE(scoppio_vicino);
    CHECK(a.difesa.stato_batteria() != StatoBatteria::lancio);
}

TEST_CASE("danni: una KAB-500L sull'HPI della sezione A (dossier 16 §9.4)") {
    const Terreno t = Terreno::piatto(1201, 100.0, 300.0);
    DifesaAerea d(DATI, DATI + "/scenari/slice_fulda.toml", t);
    const int a = elemento(d, "HPI della sezione A"), b = elemento(d, "HPI della sezione B");
    REQUIRE(a >= 0);
    REQUIRE(b >= 0);
    const Istanza& hpi = d.istanze()[d.elementi()[static_cast<std::size_t>(a)].istanza];
    d.colpo(hpi.x + 7.0, hpi.y, hpi.z, "scoppio");
    CHECK(d.elementi()[static_cast<std::size_t>(a)].distrutto);
    CHECK_FALSE(d.radar()[static_cast<std::size_t>(d.elementi()[static_cast<std::size_t>(a)].radar)]->acceso());
    CHECK_FALSE(d.elementi()[static_cast<std::size_t>(b)].distrutto);   // a 120 m: la sezione B resta
    CHECK(d.radar()[static_cast<std::size_t>(d.elementi()[static_cast<std::size_t>(b)].radar)]->acceso());
    int fuori = 0;
    for (const auto& e : d.eventi())
        if (e.tipo == TipoEvento::distrutto_elemento) ++fuori;
    CHECK(fuori >= 1);
    // un terrapieno non ha tabella: non si rompe
    for (const auto& e : d.elementi())
        if (e.ruolo == "terrapieno") CHECK_FALSE(e.distrutto);
    // lontano dal sito non succede niente
    DifesaAerea lontano(DATI, DATI + "/scenari/slice_fulda.toml", t);
    lontano.colpo(hpi.x + 2000.0, hpi.y, hpi.z, "scoppio");
    CHECK(lontano.eventi().empty());
}

TEST_CASE("volo: baie, laser a 40 s con 60 s di raffreddamento, sgancio negato sotto la quota minima") {
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 150.0, 100.0);   // 150 m sul terreno: sotto i 200 m della KAB
    ComandiBanco c;
    c.volo.quota = true;   // SAU: tiene la quota
    v.passo(c, 1.0 / 60.0);
    c = {};
    c.baie = true;
    v.passo(c, 1.0 / 60.0);
    CHECK(v.baie_in_moto());
    CHECK_FALSE(v.baie_aperte());
    c = {};
    for (int i = 0; i < 160; ++i) v.passo(c, 1.0 / 60.0);
    CHECK(v.baie_aperte());
    c.sgancio = true;
    v.passo(c, 1.0 / 60.0);
    CHECK(v.kab_rimaste() == 2);   // negato: quota
    CHECK(v.bombe().empty());

    // laser: con la torretta dentro non si accende
    c = {};
    c.laser = true;
    v.passo(c, 1.0 / 60.0);
    CHECK_FALSE(v.laser_acceso());
    c = {};
    c.torretta = true;
    v.passo(c, 1.0 / 60.0);
    c = {};
    for (int i = 0; i < 4 * 60 + 2; ++i) v.passo(c, 1.0 / 60.0);
    REQUIRE(v.torretta_fuori());
    c.laser = true;
    v.passo(c, 1.0 / 60.0);
    CHECK(v.laser_acceso());
    c = {};
    for (int i = 0; i < 39 * 60; ++i) v.passo(c, 1.0 / 60.0);
    CHECK(v.laser_acceso());
    for (int i = 0; i < 90; ++i) v.passo(c, 1.0 / 60.0);   // a 40 s si spegne: 0,5 s di raffreddamento
    CHECK_FALSE(v.laser_acceso());
    CHECK(v.laser_in_raffreddamento());
    c.laser = true;   // bloccato
    v.passo(c, 1.0 / 60.0);
    CHECK_FALSE(v.laser_acceso());
    c = {};
    for (int i = 0; i < 59 * 60; ++i) v.passo(c, 1.0 / 60.0);
    CHECK(v.laser_in_raffreddamento());
    for (int i = 0; i < 2 * 60; ++i) v.passo(c, 1.0 / 60.0);
    CHECK_FALSE(v.laser_in_raffreddamento());
}

TEST_CASE("volo: lo sgancio con le baie chiuse le apre, e un secondo dopo la partenza le richiude") {
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 1500.0, 100.0);
    ComandiBanco c;
    c.sgancio = true;
    v.passo(c, 1.0 / 60.0);
    c = {};
    CHECK(v.baie_in_moto());
    CHECK(v.kab_rimaste() == 2);   // aspetta le baie aperte
    int passi = 1;
    while (v.kab_rimaste() == 2 && passi < 10 * 60) v.passo(c, 1.0 / 60.0), ++passi;
    REQUIRE(v.kab_rimaste() == 1);
    CHECK(passi == doctest::Approx(VoloProva::BAIE_S * 60.0).epsilon(0.02));
    for (int i = 0; i < 50; ++i) v.passo(c, 1.0 / 60.0);
    CHECK(v.baie_aperte());        // il secondo non è ancora passato
    for (int i = 0; i < 20; ++i) v.passo(c, 1.0 / 60.0);
    CHECK(v.baie_in_moto());       // si stanno richiudendo
    for (int i = 0; i < static_cast<int>(VoloProva::BAIE_S * 60.0) + 1; ++i) v.passo(c, 1.0 / 60.0);
    CHECK_FALSE(v.baie_aperte());
    CHECK_FALSE(v.baie_in_moto());
}

TEST_CASE("volo: KAB-500L sganciata sull'indice e guidata dal laser sull'HPI della sezione A") {
    VoloProva v(DATI);
    REQUIRE(v.difesa());
    // da 5,5 km a ovest dell'HPI A, 1000 m sul terreno, prua est
    const int a = elemento(*v.difesa(), "HPI della sezione A");
    REQUIRE(a >= 0);
    const double lat = 50.18 + 56.6 / 111320.0, lon = 10.10 + (-28.3 - 5500.0) / (111320.0 * std::cos(50.18 * std::numbers::pi / 180.0));
    v.imposta_partenza(lat, lon, 1000.0, 90.0);
    ComandiBanco c;
    c.volo.quota = true;
    c.torretta = true;
    v.passo(c, 1.0 / 60.0);
    const Istanza& hpi = v.difesa()->istanze()[v.difesa()->elementi()[static_cast<std::size_t>(a)].istanza];
    v.punta_torretta_su(hpi.x, hpi.y, hpi.z);
    c = {};
    for (int i = 0; i < 4 * 60 + 2; ++i) v.passo(c, 1.0 / 60.0);
    REQUIRE(v.torretta_fuori());
    c.laser = true;
    c.baie = true;
    v.passo(c, 1.0 / 60.0);
    CHECK(v.laser_acceso());
    c = {};
    // sgancio quando l'impatto previsto arriva sul bersaglio, poi si richiudono le baie
    bool sganciata = false;
    for (int i = 0; i < 60 * 30 && !sganciata; ++i) {
        const auto sc = v.scarto_sgancio();
        c.sgancio = v.baie_aperte() && sc && *sc >= 0.0;
        v.passo(c, 1.0 / 60.0);
        sganciata = !v.bombe().empty();
    }
    REQUIRE(sganciata);
    CHECK(v.kab_rimaste() == 1);
    c = {};
    c.baie = true;
    v.passo(c, 1.0 / 60.0);
    c = {};
    bool guidata = false;
    double x = 0, y = 0;
    for (int i = 0; i < 60 * 30 && !v.bombe().empty(); ++i) {
        guidata = guidata || v.bombe().front().guidato;
        x = v.bombe().front().x;
        y = v.bombe().front().y;
        v.passo(c, 1.0 / 60.0);
    }
    CHECK(v.bombe().empty());
    CHECK(guidata);
    CHECK(std::hypot(x - hpi.x, y - hpi.y) < 12.0);
    const auto& e = v.difesa()->elementi()[static_cast<std::size_t>(a)];
    CHECK(e.distrutto);
    CHECK_FALSE(v.difesa()->radar()[static_cast<std::size_t>(e.radar)]->acceso());
    CHECK_FALSE(v.effetti().particelle().empty());
    bool annotato = false;
    for (const auto& r : v.registro()) annotato = annotato || r.testo.find("FUORI USO: HPI DELLA SEZIONE A") != std::string::npos ||
                                                  r.testo.find("FUORI USO: HPI della sezione A") != std::string::npos;
    CHECK(annotato);
}
