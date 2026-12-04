#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <numbers>
#include <set>
#include <string>
#include <vector>

#include "civili.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "quadro_radar.hpp"
#include "scena_missione.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 94 (regola civili_094; docs/10_progetto_missioni_traffico_conflitto.md §4.1 T3–T6, §4.2, §4.5, §8.1 riga 94): i voli anonimi, i segni del
// civile per le difese del Patto, il lampo del radar meteo sull'SPO-15, il rapporto dell'equipaggio con la regola della coincidenza, il traffico
// previsto nel briefing e le battute nascoste nel debriefing. Le prove dentro il volo: attraversare un'aerovia nell'istante giusto e in quello
// sbagliato; un rapporto isolato non è una prova, uno che coincide sì; il lampo; i nomi nuovi a regola accesa e quelli di prima a regola spenta.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;

const Terreno& terreno() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}
const NomiVoli& nomi() {
    static const NomiVoli n = NomiVoli::carica(DATI + "/traffico_aereo/nomi_inventati.toml");
    return n;
}

// L'aerovia e il volo che la percorre: un aereo di linea occidentale in crociera sopra l'Assia e la Franconia alle 11:04 del 17 ottobre 1986
struct Incrocio {
    std::string nominativo;
    int id = 0;   // il suo id per i radar: 1000 + la coda
    double t_s = 0.0, x = 0.0, y = 0.0, z = 0.0, prua = 0.0;   // dov'è all'istante dell'incrocio, e dove va
};
Incrocio trova_incrocio() {
    static const Incrocio i = [] {
        auto v = std::make_unique<VoloProva>(DATI);
        v->imposta_regole(RegoleVolo{});
        v->imposta_ora(11.0 * 3600.0);
        v->imposta_partenza(50.55, 9.68, 6000.0, 49.0);
        v->imposta_sole(290, 11.0, 50.55, 9.68);
        v->passo({}, DT);
        const CalendarioAereo& c = *v->calendario_cielo();
        Incrocio q;
        const double t = 11.0 * 3600.0 + 240.0;
        for (const VoloCalendario& f : c.voli()) {
            if (f.genere != GenereVolo::linea || f.patto || !f.attivo(t - 400.0) || !f.attivo(t + 400.0)) continue;
            const PosaVolo p = f.posa(t), a = f.posa(t - 200.0), b = f.posa(t + 200.0);
            double lat = 0, lon = 0;
            terreno().gradi(p.x, p.y, lat, lon);
            // in crociera, dritto, vicino al confine: lì guardano la difesa NATO, i radar civili e quelli dell'est
            if (p.z < 8000.0 || std::abs(a.z - p.z) > 100.0 || std::abs(b.z - p.z) > 100.0 || std::abs(std::remainder(a.prua - b.prua, 360.0)) > 10.0) continue;
            if (lat < 49.8 || lat > 51.4 || lon < 8.8 || lon > 10.4) continue;
            q = {f.nominativo, 1000 + f.coda, t, p.x, p.y, p.z, p.prua};
            break;
        }
        return q;
    }();
    return i;
}

// Il Prizrak attraversa l'aerovia ad angolo retto, `sotto_m` più in basso (la prova usa 3000 m), e passa sotto l'aereo di linea `anticipo_s` secondi prima di lui (0: nello
// stesso istante). 800 km/h, il SAU tiene la quota; i danni non lo toccano. Vola tre minuti: novanta prima dell'incrocio e novanta dopo
std::unique_ptr<VoloProva> attraversa(const Incrocio& q, double anticipo_s, bool regola, double sotto_m) {
    auto v = std::make_unique<VoloProva>(DATI);
    RegoleVolo r;
    r.danni = 2;
    r.civili_094 = regola;
    v->imposta_regole(r);
    const double v_ms = 800.0 / 3.6, prima_s = 90.0;
    const double rotta = q.prua + 90.0;
    const double x0 = q.x - std::sin(rotta * G) * v_ms * prima_s, y0 = q.y - std::cos(rotta * G) * v_ms * prima_s;
    double lat = 0, lon = 0;
    terreno().gradi(x0, y0, lat, lon);
    const double t0 = q.t_s - prima_s - anticipo_s;
    v->imposta_ora(t0);
    v->imposta_sole(290, t0 / 3600.0, lat, lon);
    v->imposta_partenza_quota(lat, lon, q.z - sotto_m, rotta, 800.0, 6000.0);
    double vicino = 1e18, quando = 0.0;
    ComandiBanco tieni;
    tieni.volo.quota = true;   // il SAU tiene la quota
    v->passo(tieni, DT);
    for (int i = 1; i < static_cast<int>(2.0 * prima_s / DT); ++i) {
        v->passo({}, DT);
        if (const CalendarioAereo* c = v->calendario_cielo(); c && i % 6 == 0)
            for (const VoloCalendario& f : c->voli())
                if (f.nominativo == q.nominativo && f.attivo(t0 + i * DT)) {
                    const PosaVolo p = f.posa(t0 + i * DT);
                    const auto& a = v->aereo().stato();
                    if (const double d = std::hypot(p.x - a.x, p.y - a.y, p.z - a.z); d < vicino) vicino = d, quando = i * DT;
                }
    }
    MESSAGE("più vicino all'aereo di linea: ", vicino, " m a ", quando, " s; quota ", v->aereo().stato().z);
    return v;
}
// Le battute del Prizrak che quell'aereo ha nascosto, su tutti i radar del volo (difesa, centri, E-3), e la prima e l'ultima
struct Nascoste {
    int n = 0;
    double t0 = 1e18, t1 = -1e18;
};
Nascoste nascoste_da(const VoloProva& v, int id) {
    Nascoste q;
    const auto conta = [&](const Radar& r) {
        for (const Passaggio& p : r.storia(1))
            if (p.nascosto_da == id) ++q.n, q.t0 = std::min(q.t0, p.t), q.t1 = std::max(q.t1, p.t);
    };
    if (v.difesa())
        for (const auto& r : v.difesa()->radar()) conta(*r);
    for (const auto& r : v.radar_civili()) conta(*r);
    for (const auto& a : v.awacs())
        if (a.radar) conta(*a.radar);
    return q;
}
}  // namespace

TEST_CASE("voli anonimi: ogni compagnia di rete.toml ha un nome inventato, come parola intera; il calendario non cambia d'un volo") {
    REQUIRE_FALSE(nomi().vuoto());
    // nessun nome inventato è uno vero; ognuno ha la sua compagnia e la sua sigla
    std::set<std::string> veri, nuovi;
    for (const auto& n : nomi().voci()) veri.insert(n.vero), nuovi.insert(n.nome);
    for (const auto& n : nomi().voci()) {
        CHECK(veri.count(n.nome) == 0);
        CHECK_FALSE(n.compagnia.empty());
        CHECK_FALSE(n.sigla.empty());
        CHECK(n.sigla != n.sigla_vera);
    }
    CHECK(nuovi.size() == nomi().voci().size());
    // come parola intera: il numero resta, le parole attaccate no
    CHECK(nomi().mostra("CLIPPER 630") == "BLUE MERIDIAN 630");
    CHECK(nomi().mostra("HAPAG LLOYD 300, RICEVUTO") == "ELBFALKE 300, RICEVUTO");
    CHECK(nomi().mostra("COLLISIONE CON LUFTHANSA 820") == "COLLISIONE CON RHEINSTERN 820");
    CHECK(nomi().mostra("CLIPPERS 1") == "CLIPPERS 1");
    CHECK(nomi().mostra("XLUFTHANSA") == "XLUFTHANSA");
    CHECK(nomi().mostra("AEROCLUB 100") == "AEROCLUB 100");
    // tutti i voli civili del giorno: ognuno ha un nome nuovo, e mostrarlo due volte non cambia niente
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    c.genera(290, 1986);
    const std::uint64_t prima = c.impronta();
    int civili = 0;
    for (const VoloCalendario& v : c.voli()) {
        if (v.genere == GenereVolo::militare) continue;
        ++civili;
        const std::string m = nomi().mostra(v.nominativo);
        if (v.nominativo.rfind("AEROCLUB", 0) == 0) CHECK(m == v.nominativo);
        else CHECK_MESSAGE(m != v.nominativo, v.nominativo);
        CHECK(nomi().mostra(m) == m);
        for (const std::string& vero : veri) CHECK(m.find(vero) == std::string::npos);
    }
    CHECK(civili > 500);
    // il calendario è lo stesso: i nomi nuovi sono solo testo
    c.genera(290, 1986);
    CHECK(c.impronta() == prima);
}

TEST_CASE("voli anonimi nel volo: a regola accesa i nomi nuovi, a regola spenta quelli d'allora; i nomi non cambiano il volo") {
    const auto vola = [](bool regola, double lat, double lon, double quota, double prua) {
        auto v = std::make_unique<VoloProva>(DATI);
        RegoleVolo r;
        r.civili_094 = regola;
        r.danni = 2;
        // 0.98.2: la prova di civili_094 sul motore della 0.98.1. Con modo_c_0982 accesa ZGS non ha la quota degli occidentali, e anche
        // lontano dal confine due echi di uno stesso aereo di linea non sono più «lo stesso aereo»: 2 dubbi a regola civili_094 accesa e 0
        // spenta, quindi un volo diverso (l'effetto voluto della 0.98.2: prove_modo_c_0982.cpp)
        r.modo_c_0982 = false;
        v->imposta_regole(r);
        v->imposta_ora(11.0 * 3600.0);
        v->imposta_partenza(lat, lon, quota, prua);
        v->imposta_sole(290, 11.0, lat, lon);
        for (int i = 0; i < 60 * 240; ++i) v->passo({}, DT);
        return v;
    };
    const auto dubbi_est = [](const VoloProva& v) {
        int n = 0;
        for (int i = 0; i < v.quanti_centri(); ++i) n += v.quadro_del_centro(i).dubbi();
        return n;
    };
    // lontano dal confine, dove l'est non vede il Prizrak accanto a un volo del corridoio: la regola cambia solo i nomi, e il volo è lo stesso
    {
        const auto a = vola(true, 50.0, 7.6, 1500.0, 270.0), b = vola(false, 50.0, 7.6, 1500.0, 270.0);
        CHECK(dubbi_est(*a) == 0);
        CHECK(a->impronta() == b->impronta());
    }
    // vicino al corridoio sud l'est vede il Prizrak accanto a un aereo di linea: alla 0.93 il piano di quello spiegava anche lui; ora no, e il
    // volo cambia (per questo la regola è spenta sui nastri di prima)
    const auto a = vola(true, 50.55, 9.68, 6000.0, 49.0), b = vola(false, 50.55, 9.68, 6000.0, 49.0);
    MESSAGE("vicino al corridoio: echi del Prizrak restati ignoti per i segni dell'est ", dubbi_est(*a));
    CHECK(dubbi_est(*a) > 0);
    CHECK(dubbi_est(*b) == 0);
    CHECK(a->mostra("SPEEDBIRD 3501") == "KINGSWAY 3501");
    CHECK(b->mostra("SPEEDBIRD 3501") == "SPEEDBIRD 3501");
    // il registro e i fatti come si mostrano: a regola accesa nessun nome vero
    for (const auto& r : a->registro())
        for (const auto& n : nomi().voci()) CHECK_MESSAGE(r.testo.find(n.vero) == std::string::npos, r.testo);
}

TEST_CASE("rapporto: una riga di routine; diventa prova solo se coincide nel tempo e nello spazio con una traccia o un allarme") {
    CoincidenzaRapporti c;
    c.imposta(900.0, 40000.0);
    c.rapporto(1000.0, 0.0, 0.0, "FRANCOFORTE", "RHEINSTERN 820 dice di aver visto un aereo vicino");
    CHECK(c.nuovi_coincidenti().empty());
    CHECK(c.isolati() == 1);
    c.segno(3000.0, 0.0, 0.0, "CRC: una traccia ignota");        // troppo tardi
    c.segno(1100.0, 90000.0, 0.0, "CRC: una traccia ignota");    // troppo lontano
    CHECK(c.nuovi_coincidenti().empty());
    c.segno(1500.0, 20000.0, 10000.0, "CRC: una traccia ignota");   // dentro: 8 minuti dopo, a 22 km
    const auto n = c.nuovi_coincidenti();
    REQUIRE(n.size() == 1u);
    CHECK(n.front().con == "CRC: una traccia ignota");
    CHECK(c.nuovi_coincidenti().empty());   // una volta sola
    CHECK(c.isolati() == 0);
    // il segno che viene prima conta anche lui
    c.segno(5000.0, 0.0, 0.0, "i caccia");
    c.rapporto(5600.0, 1000.0, 0.0, "FRANCOFORTE", "un altro");
    CHECK(c.nuovi_coincidenti().size() == 1u);
}

TEST_CASE("segni per il Patto: un occidentale non risponde, lo spiega il piano; un piano spiega un'eco sola; due echi alla stessa quota sono un aereo") {
    DatiRadar d;
    d.nome = "P-37 di prova";
    d.f_ghz = 2.8, d.r_rif_km = 400.0, d.sigma_rif = 5.0, d.giri_min = 6.0, d.el_min = -5.0, d.el_max = 60.0, d.fascio_az = 1.1, d.h_antenna = 3000.0;
    d.elaborazione = Elaborazione::mti, d.v_min = 15.0, d.risoluzione_m = 1000.0, d.ssr_km = 300.0, d.m = 2, d.n = 3;
    const FirmaRadar piccolo = FirmaRadar::costante(0.3), grande = FirmaRadar::costante(15.0);
    const std::string nome = "BLUE MERIDIAN 630";
    // l'aereo di linea nel corridoio, col suo piano noto all'est; il Prizrak a 9 km, più basso. Prima c'è solo l'aereo di linea, poi arriva lui
    const auto vola = [&](bool segni, double dz_prizrak) {
        Radar r(d, 77, 0.0, -100000.0, 300.0);
        QuadroRadar q("ZGS", true, 1986, true, [](double, double) { return true; });
        q.segni_patto(segni, 1500.0, true);
        const auto bersaglio = [](int id, double x, double y, double z, const FirmaRadar* f, bool modo_c) {
            BersaglioRadar b;
            b.id = id, b.x = x, b.y = y, b.z = z, b.vx = 200.0, b.vy = 0.0, b.firma = f, b.codice = -1, b.codice_est = -1, b.modo_c = modo_c;
            return b;
        };
        double t = 0.0;
        int prizrak_spiegato = 0;
        for (int giro = 0; giro < 600; ++giro) {
            const double s = t * 200.0;
            std::vector<BersaglioRadar> cielo{bersaglio(1000, s, 0.0, 3000.0, &grande, true)};
            if (t > 300.0) cielo.push_back(bersaglio(1, s, 9000.0, 3000.0 + dz_prizrak, &piccolo, false));
            for (int k = 0; k < 60; ++k, t += DT) r.passo(t, DT, cielo, grande, terreno(), 1986);
            const std::vector<PianoDepositato> piani{{-1, &nome, s, 0.0, false, true, 3000.0, true}};
            q.aggiorna(t, {&r}, piani);
            for (const TracciaQuadro& k : q.tracce())
                if (k.id_vero == 1 && k.stato == Correlazione::correlata) ++prizrak_spiegato;
        }
        int aereo_spiegato = 0;
        for (const TracciaQuadro& k : q.tracce())
            if (k.id_vero == 1000 && k.stato == Correlazione::correlata) ++aereo_spiegato;
        return std::array<int, 3>{prizrak_spiegato, aereo_spiegato, q.dubbi()};
    };
    const auto prima = vola(false, -1000.0), dopo = vola(true, -1000.0);
    MESSAGE("prima: il Prizrak spiegato per ", prima[0], " s; dopo: ", dopo[0], " s, dubbi ", dopo[2]);
    // alla 0.93 il Prizrak a 6 km dal piano dell'aereo di linea era «lui» anche lui: due echi, un piano
    CHECK(prima[0] > 0);
    CHECK(prima[1] == 1);
    // ora l'aereo di linea è spiegato, il Prizrak resta un'eco ignota
    CHECK(dopo[0] == 0);
    CHECK(dopo[1] == 1);
    CHECK(dopo[2] > 0);
}

TEST_CASE("radar meteo: i tipi del calendario, il seme, il settore, la passata, la portata sul fascio e sui lobi") {
    const DatiSegniCivili d = DatiSegniCivili::carica(DATI + "/traffico_aereo/segni_civili.toml");
    REQUIRE(d.radar_meteo("B727") != nullptr);
    REQUIRE(d.radar_meteo("T154") != nullptr);
    CHECK(d.radar_meteo("C172") == nullptr);
    CHECK(d.radar_meteo("F15") == nullptr);
    // acceso: una parte in sereno, tutti coi temporali; dallo stesso seme sempre lo stesso
    int sereno = 0, temporali = 0;
    for (int coda = 0; coda < 400; ++coda) {
        sereno += radar_meteo_del_volo(d, *d.radar_meteo("B727"), 1986, coda, 290, 0).acceso;
        temporali += radar_meteo_del_volo(d, *d.radar_meteo("B727"), 1986, coda, 290, 2).acceso;
        const auto a = radar_meteo_del_volo(d, *d.radar_meteo("B727"), 1986, coda, 290, 0), b = radar_meteo_del_volo(d, *d.radar_meteo("B727"), 1986, coda, 290, 0);
        CHECK(a.periodo_s == b.periodo_s);
        CHECK(a.periodo_s >= 4.0);
        CHECK(a.periodo_s <= 8.0);
    }
    MESSAGE("accesi su 400: in sereno ", sereno, ", coi temporali ", temporali);
    CHECK(sereno > 80);
    CHECK(sereno < 160);
    CHECK(temporali == 400);
    // la portata: 10 kW, 34 dB, l'SPO-15 a −45 dBm con 3 dB di perdite: sul fascio una cinquantina di km, sui lobi tre (dossier 23 §6.13)
    DatiBeryoza spo;
    const double perdita_1m = 20.0 * std::log10(4.0 * std::numbers::pi * d.f_ghz * 1e9 / 299792458.0);
    const auto portata = [&](double guadagno) { return std::pow(10.0, (70.0 + guadagno + spo.guadagno_dbi - spo.perdite_db - perdita_1m - spo.sensibilita_dbm) / 20.0); };
    MESSAGE("portata: sul fascio ", portata(d.guadagno_db) / 1000.0, " km, sui lobi ", portata(d.guadagno_db + d.lobi_db) / 1000.0, " km");
    CHECK(portata(d.guadagno_db) > 45000.0);
    CHECK(portata(d.guadagno_db) < 57000.0);
    CHECK(portata(d.guadagno_db + d.lobi_db) > 2500.0);
    CHECK(portata(d.guadagno_db + d.lobi_db) < 3300.0);
}

TEST_CASE("radar meteo nel volo: davanti a un aereo di linea col radar meteo acceso l'SPO-15 vede i lampi, senza lettera; dietro no; a regola spenta niente") {
    // l'aereo di linea: in crociera sopra la RFT alle 11:04, col radar meteo acceso oggi (dal seme della sortita e dal tempo che fa)
    auto v0 = std::make_unique<VoloProva>(DATI);
    v0->imposta_regole(RegoleVolo{});
    v0->imposta_ora(11.0 * 3600.0);
    v0->imposta_partenza(50.55, 9.68, 6000.0, 49.0);
    v0->imposta_sole(290, 11.0, 50.55, 9.68);
    v0->passo({}, DT);
    const CalendarioAereo& c = *v0->calendario_cielo();
    const DatiSegniCivili& d = v0->segni_civili();
    const int tempo = tempo_per_radar_meteo(v0->meteo().copertura(), v0->meteo().pioggia_mm_h, !v0->meteo().celle.empty());
    const double t = 11.0 * 3600.0 + 240.0;
    int scelto = -1;
    double inclinazione = 0.0;
    PosaVolo q;
    for (std::size_t i = 0; i < c.voli().size() && scelto < 0; ++i) {
        const VoloCalendario& f = c.voli()[i];
        const auto* k = d.radar_meteo(c.tipi()[static_cast<std::size_t>(f.tipo)].id);
        if (!k || f.genere != GenereVolo::linea || !f.attivo(t - 200.0) || !f.attivo(t + 200.0)) continue;
        const PosaVolo p = f.posa(t), a = f.posa(t + 60.0);
        if (p.z < 8000.0 || std::abs(a.z - p.z) > 100.0 || c.a_est(p.x, p.y)) continue;
        const RadarMeteoVolo rm = radar_meteo_del_volo(d, *k, v0->difesa()->seme(), f.coda, c.giorno(), tempo);
        if (!rm.acceso) continue;
        scelto = static_cast<int>(i), q = p, inclinazione = rm.inclinazione_deg;
    }
    REQUIRE(scelto >= 0);
    MESSAGE("l'aereo di linea: ", nomi().mostra(c.voli()[static_cast<std::size_t>(scelto)].nominativo), " (", c.tipi()[static_cast<std::size_t>(c.voli()[static_cast<std::size_t>(scelto)].tipo)].id, ") a ", q.z, " m; tempo ", tempo);
    // 25 km davanti a lui, nel suo fascio, col muso verso di lui; o 25 km dietro, nella sua direzione. Un minuto
    const auto lampi = [&](bool regola, bool dietro) {
        auto v = std::make_unique<VoloProva>(DATI);
        RegoleVolo r;
        r.danni = 2;
        r.civili_094 = regola;
        v->imposta_regole(r);
        const double avanti = dietro ? -25000.0 : 25000.0;
        const double x0 = q.x + std::sin(q.prua * G) * avanti, y0 = q.y + std::cos(q.prua * G) * avanti;
        double lat = 0, lon = 0;
        terreno().gradi(x0, y0, lat, lon);
        v->imposta_ora(t);
        v->imposta_sole(290, t / 3600.0, lat, lon);
        // dentro il fascio: la sua inclinazione a 25 km (sotto di lui, se guarda in giù)
        v->imposta_partenza_quota(lat, lon, q.z + std::tan(inclinazione * G) * 25000.0, q.prua + (dietro ? 0.0 : 180.0), 700.0, 6000.0);
        int suoi = 0, fotogrammi = 0, di_fila = 0, piu_di_fila = 0;
        bool fotografato = false;
        double vicino = 1e18;
        for (int i = 0; i < 60 * 60; ++i) {
            v->passo({}, DT);
            bool suo = false;
            for (const LampoMeteo& m : v->lampi_radar_meteo()) {
                CHECK(m.livello_db >= 0.0);
                if (m.volo == scelto) suo = true, vicino = std::min(vicino, m.distanza_m);
            }
            suoi += suo;
            fotogrammi += !v->lampi_radar_meteo().empty();
            // l'istantanea per la consegna: la cabina al primo lampo del suo radar meteo (PRIZRAK_FOTO_CIVILI=cartella)
            if (const char* cartella = std::getenv("PRIZRAK_FOTO_CIVILI"); cartella && suo && regola && !dietro && !fotografato && v->difesa()->beryoza().empty()) {
                fotografato = true;
                Tela t;
                v->disegna(t, 1.0, {});
                t.salva_bmp(std::string(cartella) + "/spo15_radar_meteo.bmp", v->palette());
            }
            di_fila = suo ? di_fila + 1 : 0;
            piu_di_fila = std::max(piu_di_fila, di_fila);
        }
        // nel pannello: la spia del settore, nessuna lettera del tipo
        return std::array<double, 4>{static_cast<double>(suoi), static_cast<double>(fotogrammi), static_cast<double>(piu_di_fila), vicino};
    };
    const auto davanti = lampi(true, false), dietro = lampi(true, true), spenta = lampi(false, false);
    MESSAGE("davanti: ", davanti[0], " fotogrammi coi suoi lampi (al più ", davanti[2], " di fila, a ", davanti[3], " m), ", davanti[1], " con qualche lampo; dietro: ", dietro[0], "; a regola spenta: ", spenta[1]);
    CHECK(davanti[0] > 0.0);
    CHECK(davanti[2] <= 10.0);    // un lampo dura 0,15 s: nove fotogrammi
    CHECK(davanti[0] < 60.0 * 60.0 / 10.0);   // e torna ogni 4–8 s
    CHECK(dietro[0] == 0.0);      // guarda avanti: dietro di lui non si sente
    CHECK(spenta[1] == 0.0);
}

TEST_CASE("l'aerovia: attraversarla nell'istante giusto, sotto l'aereo di linea, nasconde le battute; in quello sbagliato no; la traccia resta") {
    const Incrocio q = trova_incrocio();
    REQUIRE_FALSE(q.nominativo.empty());
    // 3000 m sotto: per i radar a due coordinate (quelli civili e dell'est) è la stessa cella; per i tridimensionali no. Nell'istante giusto il
    // Prizrak passa sotto di lui; in quello sbagliato dieci minuti prima, sulla stessa via
    const auto giusto = attraversa(q, 0.0, true, 3000.0), sbagliato = attraversa(q, 600.0, true, 3000.0);
    const Nascoste a = nascoste_da(*giusto, q.id), b = nascoste_da(*sbagliato, q.id);
    const auto ng = giusto->battute_nascoste(), ns = sbagliato->battute_nascoste();
    const auto sconosciuto = [](const VoloProva& v) {
        double s = 0.0;
        for (int i = 0; i < v.quanti_centri(); ++i) s += v.quadro_del_centro(i).prizrak_sconosciuto_s();
        return s;
    };
    MESSAGE("l'aerovia di ", nomi().mostra(q.nominativo), " a ", q.z, " m: nell'istante giusto ", a.n, " battute nascoste sotto di lui (fra ", a.t0, " e ", a.t1, " s), in quello sbagliato ", b.n);
    MESSAGE("sotto un'altra eco, tutte: giusto ", ng.tutte(), " (difesa ", ng.difesa, ", ovest ", ng.centri_ovest, ", est ", ng.centri_est, ", E-3 ", ng.awacs, "), sbagliato ", ns.tutte());
    MESSAGE("secondi di traccia ignota sui quadri: giusto ", sconosciuto(*giusto), ", sbagliato ", sconosciuto(*sbagliato));
    // nell'istante giusto le battute dei pochi giri d'antenna attorno all'incrocio cadono nella sua cella; in quello sbagliato nessuna
    CHECK(a.n >= 3);
    CHECK(b.n == 0);
    CHECK(a.t0 > 60.0);
    CHECK(a.t1 < 130.0);   // attorno all'incrocio (a 90 s), non prima né dopo
    // e le conta il debriefing, fra tutte quelle sotto un'altra eco
    CHECK(ng.tutte() >= a.n);
    // la traccia: passare sotto un aereo di linea copre i pochi giri in cui si è nella sua cella, non il resto del volo. Il Prizrak resta
    // un'eco ignota per chi l'ha vista prima e dopo (docs/10 §4.5: essere un'eco in più, non sparire)
    CHECK(sconosciuto(*giusto) > 0.0);
    CHECK(sconosciuto(*sbagliato) > 0.0);
}

TEST_CASE("rapporto nel volo: l'equipaggio che vede il Prizrak lo riferisce; con la traccia è una prova, senza traccia una riga di routine") {
    const Incrocio q = trova_incrocio();
    REQUIRE_FALSE(q.nominativo.empty());
    // di fronte, 200 m sotto e 500 m di lato (fuori dalla scia): si incrociano trenta secondi dopo la partenza
    const auto vola = [&](bool regola, double firma) {
        auto v = std::make_unique<VoloProva>(DATI);
        RegoleVolo r;
        r.danni = 2;
        r.civili_094 = regola;
        r.firma = firma;
        v->imposta_regole(r);
        const double v_ms = 800.0 / 3.6, prima_s = 30.0, a = q.prua * G;
        const double x0 = q.x + std::sin(a) * v_ms * prima_s + std::cos(a) * 500.0, y0 = q.y + std::cos(a) * v_ms * prima_s - std::sin(a) * 500.0;
        double lat = 0, lon = 0;
        terreno().gradi(x0, y0, lat, lon);
        const double t0 = q.t_s - prima_s;
        v->imposta_ora(t0);
        v->imposta_sole(290, t0 / 3600.0, lat, lon);
        v->imposta_partenza_quota(lat, lon, q.z - 200.0, q.prua + 180.0, 800.0, 6000.0);
        ComandiBanco tieni;
        tieni.volo.quota = true;
        v->passo(tieni, DT);
        for (int i = 1; i < 60 * 240; ++i) v->passo({}, DT);
        return v;
    };
    const auto grado = [](const VoloProva& v, const std::string& prefisso) {
        int g = 0;
        const RegistroProve r = v.prove();
        for (const Indizio& i : r.indizi())
            if (i.chiave.rfind(prefisso, 0) == 0) g = std::max(g, i.grado);
        return g;
    };
    const auto vista = vola(true, 1.0), nascosta = vola(true, 1e-6), prima = vola(false, 1e-6);
    MESSAGE("rapporti: col radar ", vista->coincidenze().rapporti().size(), " (isolati ", vista->coincidenze().isolati(), "); con la firma nulla ", nascosta->coincidenze().rapporti().size(), " (isolati ", nascosta->coincidenze().isolati(), ")");
    for (const auto& r : vista->coincidenze().rapporti()) MESSAGE("  ", r.chi, ": ", r.testo, " -> ", r.coincide ? r.con : std::string("isolato"));
    for (const auto& r : nascosta->coincidenze().rapporti()) MESSAGE("  ", r.chi, ": ", r.testo, " -> ", r.coincide ? r.con : std::string("isolato"));
    // con la traccia ignota sui quadri: coincide, è una prova di grado 5
    REQUIRE_FALSE(vista->coincidenze().rapporti().empty());
    CHECK(vista->coincidenze().isolati() == 0);
    CHECK(grado(*vista, "teste") == 5);
    // senza nessuna traccia: una riga di routine, rumore
    REQUIRE_FALSE(nascosta->coincidenze().rapporti().empty());
    CHECK(nascosta->coincidenze().isolati() == static_cast<int>(nascosta->coincidenze().rapporti().size()));
    CHECK(grado(*nascosta, "teste") == 0);   // una riga di routine non è una prova: non sta fra gli indizi
    // alla 0.93 (regola spenta) lo stesso rapporto isolato era già una prova di grado 5
    CHECK(grado(*prima, "teste") == 5);
    // il debriefing: i nomi nuovi nel rapporto, e nessuno vero
    const RegistroProve rv = vista->prove();
    for (const Indizio& i : rv.indizi())
        for (const auto& n : nomi().voci()) CHECK_MESSAGE(i.testo.find(n.vero) == std::string::npos, i.testo);
}

TEST_CASE("l'aerovia sul foglio di prova: la missione volata col SAU passa sotto l'aereo di linea; il nastro e il debriefing") {
    const Incrocio q = trova_incrocio();
    REQUIRE(q.nominativo == "SCANDINAVIAN 603");   // NORDKAP 603 com'è mostrato   // il foglio (engine/test/missioni/aerovia_094.toml) è fatto su di lui
    auto m = std::make_unique<ScenaMissione>(DATI, std::string(PRIZRAK_DATI) + "/../engine/test/missioni/aerovia_094.toml");
    m->opzioni_gioco().regole.danni = 1;   // come il pilota di prova: non ti abbattono
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    // il SAU in ROTTA coi tasti dell'MFD, perché stia sul nastro: l'MFD sinistro, la pagina SAU, ROT
    {
        ComandiBanco a, b, r;
        a.mfd_attivo = true;
        b.mfd_tasto = 4;
        r.mfd_tasto = 5;
        for (const ComandiBanco* k : {&a, &b, &r}) m->passo(*k, DT);
    }
    REQUIRE(m->volo().aereo().modo_sau() == ModoSau::rotta);
    double vicino = 1e18, quando = 0.0, sotto = 0.0;
    for (int i = 0; i < 60 * 400 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo({}, DT);
        if (i % 6 != 0 || !m->volo().calendario_cielo()) continue;
        const double t_s = 11.0 * 3600.0 + 150.0 + i * DT;
        for (const VoloCalendario& f : m->volo().calendario_cielo()->voli())
            if (f.nominativo == q.nominativo && f.attivo(t_s)) {
                const PosaVolo p = f.posa(t_s);
                const auto& a = m->volo().aereo().stato();
                if (const double d = std::hypot(p.x - a.x, p.y - a.y); d < vicino) vicino = d, quando = i * DT, sotto = p.z - a.z;
            }
        if (i == 60 * 300) {
            ComandiBanco fine;
            fine.fine_missione = true;   // la prova è finita: al debriefing
            m->passo(fine, DT);
        }
    }
    const Nascoste n = nascoste_da(m->volo(), q.id);
    MESSAGE("in pianta il più vicino all'aereo di linea: ", vicino, " m a ", quando, " s, ", sotto, " m sotto; battute nascoste sotto di lui ", n.n, " (", n.t0, "–", n.t1, " s); rapporti ", m->volo().coincidenze().rapporti().size(), ", isolati ", m->volo().coincidenze().isolati());
    for (const auto& r : m->missione().osservazioni()) MESSAGE("  ", r);
    CHECK(vicino < 3000.0);
    CHECK(n.n > 0);
    // il suo equipaggio l'ha visto passare sotto e l'ha riferito; il Prizrak era una traccia ignota: il rapporto coincide, ed è una prova
    REQUIRE_FALSE(m->volo().coincidenze().rapporti().empty());
    CHECK(m->volo().coincidenze().isolati() == 0);
    const RegistroProve r = m->volo().prove();
    CHECK(std::any_of(r.indizi().begin(), r.indizi().end(), [](const Indizio& i) { return i.chiave.rfind("teste:", 0) == 0 && i.grado == 5; }));
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const auto oss = m->missione().osservazioni();
    CHECK(std::any_of(oss.begin(), oss.end(), [](const std::string& o) { return o.rfind("Sotto un'altra eco", 0) == 0; }));
    CHECK(std::any_of(oss.begin(), oss.end(), [](const std::string& o) { return o.rfind("Rapporti di equipaggi", 0) == 0; }));
    if (const char* f = std::getenv("PRIZRAK_NASTRO_AEROVIA")) m->registro().salva(f);
    if (const char* cartella = std::getenv("PRIZRAK_FOTO_CIVILI")) {
        // il sommario, gli eventi e le prove del debriefing
        for (const auto& [pagina, nome] : std::vector<std::pair<int, std::string>>{{0, "sommario"}, {1, "eventi"}, {5, "prove"}}) {
            m->pagina_debriefing(pagina);
            Tela t;
            m->disegna(t, 1.0, {});
            t.salva_bmp(std::string(cartella) + "/debriefing_aerovia_" + nome + ".bmp", m->palette());
        }
    }
}

TEST_CASE("«Porta aperta» del pilota di prova: identica a regola accesa e spenta; il briefing dice il traffico previsto, e farlo non tocca il volo") {
    const auto vola = [](int passi, bool regola) {
        auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/porta_aperta.toml");
        PilotaProva::regole(m->opzioni_gioco().regole);
        m->opzioni_gioco().regole.civili_094 = regola;
        m->foglio_regole(true);
        if (regola) {
            // il briefing: le righe del traffico previsto, calcolate nel disegno, prima del decollo
            Tela t;
            m->disegna(t, 1.0, {});
            const auto righe = m->righe_traffico_previsto();
            REQUIRE(righe.size() >= 2u);
            CHECK(righe[0].rfind("TRAFFICO CIVILE DALL'ORARIO", 0) == 0);
            CHECK(righe[1].rfind("IN ARIA NEL TEATRO: ALLE 11: ", 0) == 0);   // 0.95 (D80): la riga si legge «ALLE 11: 58 VOLI»
            if (const char* cartella = std::getenv("PRIZRAK_FOTO_CIVILI")) t.salva_bmp(std::string(cartella) + "/briefing_traffico_previsto.bmp", m->palette());
        }
        ComandiBanco c;
        c.conferma = true;
        m->passo(c, DT);
        PilotaProva pilota;
        for (int i = 0; i < passi && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo()), DT);
        return m;
    };
    const auto a = vola(1500, true), b = vola(1500, false);
    CHECK(a->impronta() == b->impronta());
    CHECK(a->registro().controlli() == b->registro().controlli());
}
