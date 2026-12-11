#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "caccia.hpp"
#include "doctest.h"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "quadro_radar.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Correzione 0.98.2 (regola modo_c_0982; docs/09 D80, decisione dell'utente del 04/12/2026; docs/10 §4.5, dossier 36 §3.3): un radar dell'est
// (interrogatore sovietico) non riceve la quota del modo C da chi non risponde al suo interrogatore. Usa la quota che misura lui, se è un radar a
// tre coordinate, col suo errore; altrimenti la traccia resta senza quota, e la correlazione col piano dell'est usa solo il posto e l'ora.
namespace {
const std::string DATI_C = PRIZRAK_DATI;
constexpr double DT_C = 1.0 / 60.0;

const Terreno& terreno_c() {
    static const Terreno t = Terreno::carica(DATI_C + "/terreno/fulda");
    return t;
}

// Un aereo di linea occidentale come lo costruisce il volo (VoloProva::cielo_passo): risponde al secondario ICAO, non a quello sovietico, ha il modo C
BersaglioRadar occidentale(int id, double x, double y, double z, bool regola) {
    BersaglioRadar b;
    b.id = id, b.x = x, b.y = y, b.z = z, b.vx = 230.0, b.vy = 0.0;
    b.codice = 2301, b.codice_est = -1, b.modo_c = true;
    b.modo_c_a_tutti = !regola;
    return b;
}

// Un radar dai dati veri, a 100 km dall'aereo, l'antenna a 3000 m perché il terreno non conti; trenta giri. L'ultima battuta dell'aereo
TracciaRadar guarda(const std::string& file, const BersaglioRadar& b) {
    DatiRadar d = DatiRadar::carica(DATI_C + "/radar/" + file + ".toml");
    d.h_antenna = 3000.0;
    Radar r(d, 77, b.x, b.y - 100000.0, 300.0);
    const FirmaRadar grande = FirmaRadar::costante(30.0);
    BersaglioRadar q = b;
    q.firma = &grande;
    double t = 0.0;
    for (int giro = 0; giro < 30; ++giro)
        for (int k = 0; k < 600; ++k, t += DT_C) {
            q.x = b.x + b.vx * t;
            r.passo(t, DT_C, {q}, grande, terreno_c(), 1986);
        }
    const TracciaRadar* k = r.traccia_di(b.id);
    REQUIRE(k != nullptr);
    return *k;
}
}  // namespace

TEST_CASE("modo C 0.98.2: un radar dell'est che non misura la quota non la riceve da un occidentale; uno che la misura la dà col suo errore; chi risponde la dà; l'ICAO come prima") {
    const BersaglioRadar a_regola = occidentale(1000, 0.0, 0.0, 9500.0, true), senza = occidentale(1000, 0.0, 0.0, 9500.0, false);
    // P-37: due coordinate, interrogatore sovietico (dossier 36 §3.3, §4.1: un radar di scoperta, la quota la danno i quotametri)
    {
        const TracciaRadar k = guarda("p37", a_regola), k0 = guarda("p37", senza);
        CHECK_FALSE(k.ha_quota);
        CHECK(k0.ha_quota);   // 0.98.1: la quota del modo C anche a lui
        CHECK(k0.z == 9500.0);
    }
    // 9S18M1: tre coordinate, interrogatore sovietico. La quota è la sua, con l'errore di un quarto del fascio in elevazione alla distanza
    {
        const TracciaRadar k = guarda("9s18m1", a_regola), k0 = guarda("9s18m1", senza);
        REQUIRE(k.ha_quota);
        const DatiRadar d = DatiRadar::carica(DATI_C + "/radar/9s18m1.toml");
        const double distanza = std::hypot(100000.0 + 0.0, 9500.0 - 3300.0) + 30.0 * 600.0 * DT_C * 230.0;   // al più
        const double errore_max = 0.25 * d.fascio_el * std::numbers::pi / 180.0 * distanza;
        MESSAGE("9S18M1: quota misurata ", k.z, " m per 9500 m veri; errore al più ", errore_max, " m");
        CHECK(std::abs(k.z - 9500.0) <= errore_max);
        CHECK(k.z != 9500.0);
        CHECK(k0.z == 9500.0);
    }
    // Chi risponde all'interrogatore sovietico (un aereo del Patto, un volo dell'Interflug) dà la quota del modo C anche a regola accesa
    {
        BersaglioRadar nostro = a_regola;
        nostro.codice = -1, nostro.codice_est = 6012;
        const TracciaRadar k = guarda("p37", nostro);
        CHECK(k.ha_quota);
        CHECK(k.z == 9500.0);
    }
    // l'AVIA-B di Cottbus ha l'interrogatore ICAO nei dati: l'occidentale gli risponde, e la quota è quella del modo C (vedi la consegna: il dossier 36
    // §3.3 dice «secondario sovietico» per il controllo civile della RDT; i dati non sono stati toccati)
    {
        const TracciaRadar k = guarda("avia_b", a_regola);
        CHECK(k.ha_quota);
        CHECK(k.z == 9500.0);
    }
    // un radar occidentale come prima: il GRS-3100 di Neunkirchen
    {
        const TracciaRadar k = guarda("grs_3100", a_regola);
        CHECK(k.ha_quota);
        CHECK(k.z == 9500.0);
    }
}

TEST_CASE("modo C 0.98.2: la correlazione col piano dell'est usa solo ciò che il radar sa: il piano a un'altra quota regge col P-37 e non col 9S18M1") {
    // Un occidentale nel corridoio, col suo piano noto all'est, ma 3000 m sotto il livello del piano (ha cambiato quota, o non è lui).
    // Col 9S18M1 la quota misurata è fuori dai 1500 m: resta ignoto. Col P-37 la quota non c'è: lo spiegano il posto e l'ora. A regola spenta
    // anche il P-37 aveva la quota del modo C, e non lo spiegava (come alla 0.98.1)
    const std::string nome = "BLUE MERIDIAN 700";
    const auto vola = [&](const std::string& file, bool regola, double dz_piano) {
        DatiRadar d = DatiRadar::carica(DATI_C + "/radar/" + file + ".toml");
        d.h_antenna = 3000.0, d.falsi_per_ora = 0.0;
        Radar r(d, 77, 0.0, -100000.0, 300.0);
        QuadroRadar q("ZGS", true, 1986, true, [](double, double) { return true; });
        q.segni_patto(true, 1500.0, true);
        const FirmaRadar grande = FirmaRadar::costante(30.0);
        double t = 0.0;
        for (int s = 0; s < 400; ++s) {
            BersaglioRadar b = occidentale(1000, t * 230.0, 0.0, 6000.0, regola);
            b.firma = &grande;
            for (int k = 0; k < 60; ++k, t += DT_C) r.passo(t, DT_C, {b}, grande, terreno_c(), 1986);
            const std::vector<PianoDepositato> piani{{-1, &nome, t * 230.0, 0.0, false, true, 6000.0 + dz_piano, true}};
            q.aggiorna(t, {&r}, piani);
        }
        Correlazione c = Correlazione::in_corso;
        bool quota = false;
        for (const TracciaQuadro& k : q.tracce())
            if (k.id_vero == 1000) c = k.stato, quota = k.ha_quota;
        return std::pair{c, quota};
    };
    // il piano alla quota giusta: spiegato da tutti
    CHECK(vola("p37", true, 0.0).first == Correlazione::correlata);
    CHECK(vola("9s18m1", true, 0.0).first == Correlazione::correlata);
    // il piano 3000 m più su
    const auto p37 = vola("p37", true, 3000.0), s18 = vola("9s18m1", true, 3000.0), p37_prima = vola("p37", false, 3000.0);
    CHECK_FALSE(p37.second);
    CHECK(p37.first == Correlazione::correlata);       // regge: il P-37 non sa la quota
    CHECK(s18.second);
    CHECK(s18.first == Correlazione::sconosciuta);     // non regge: la quota misurata dice un altro livello
    CHECK(p37_prima.second);
    CHECK(p37_prima.first == Correlazione::sconosciuta);   // 0.98.1: la quota del modo C letta dal P-37
}

namespace {
// Un aereo di linea occidentale in crociera vicino al confine alle 11:04 del 17 ottobre 1986, sopra la RFT; il Prizrak lontano, a ovest
struct LineaVicina {
    std::string nominativo;
    int id = 0;
};
std::unique_ptr<VoloProva> cielo_alle_11(bool regola) {
    auto v = std::make_unique<VoloProva>(DATI_C);
    RegoleVolo r;
    r.modo_c_0982 = regola;
    v->imposta_regole(r);
    v->imposta_ora(11.0 * 3600.0);
    v->imposta_partenza(50.2, 8.6, 6000.0, 270.0);   // vicino a Francoforte, verso ovest: fuori dalla vista dell'est
    v->imposta_sole(290, 11.0, 50.2, 8.6);
    v->passo({}, DT_C);
    return v;
}
}  // namespace

TEST_CASE("modo C 0.98.2: nel volo, un aereo di linea occidentale vicino al confine: ZGS (P-37, P-18, P-19) non ha la quota, un 9S18M1 dell'est sì col suo errore; a regola spenta come alla 0.98.1") {
    for (bool regola : {true, false}) {
        CAPTURE(regola);
        auto v = cielo_alle_11(regola);
        // un 9S18M1 dell'est, messo dalla prova a Eisfeld, che guarda lo stesso cielo del volo (nel teatro i 9S18M1 sono delle batterie Buk, che
        // guardano solo il loro intruso: per questo qui è a parte)
        double ex = 0, ey = 0;
        terreno_c().metri(50.43, 10.92, ex, ey);
        DatiRadar d = DatiRadar::carica(DATI_C + "/radar/9s18m1.toml");
        Radar buk(d, 8800, ex, ey, terreno_c().quota(ex, ey) + d.h_antenna);
        for (int i = 0; i < 60 * 240; ++i) {
            v->passo({}, DT_C);
            buk.passo(v->tempo(), DT_C, v->bersagli_cielo(), v->firma(), terreno_c(), 1986);
        }
        // l'aereo di linea occidentale che ZGS vede: col modo C, senza risposta all'est
        int zgs = -1;
        for (int c = 0; c < v->quanti_centri(); ++c)
            if (v->quadro_del_centro(c).nome() == "ZGS FUERSTENWALDE") zgs = c;
        REQUIRE(zgs >= 0);
        int occidentali = 0, con_quota = 0, misurati = 0, misurati_esatti = 0;
        for (const BersaglioRadar& b : v->bersagli_cielo()) {
            if (b.id < 1000 || !b.modo_c || b.codice_est >= 0) continue;
            CHECK(b.modo_c_a_tutti == !regola);
            for (const TracciaQuadro& k : v->quadro_del_centro(zgs).tracce())
                if (k.id_vero == b.id) ++occidentali, con_quota += k.ha_quota;
            if (const TracciaRadar* k = buk.traccia_di(b.id)) {
                ++misurati;
                const double dist = std::hypot(k->x - buk.x(), k->y - buk.y(), b.z - buk.z()) + 2000.0;
                const double salita = std::abs(b.vz) * (v->tempo() - k->t) + 1e-6;   // quanto può essere salito o sceso dall'ultima battuta
                CHECK(k->ha_quota);
                CHECK(std::abs(k->z - b.z) <= 0.25 * d.fascio_el * std::numbers::pi / 180.0 * dist + salita);
                misurati_esatti += std::abs(k->z - b.z) <= salita;
            }
        }
        MESSAGE("regola ", regola, ": occidentali sul quadro di ZGS ", occidentali, ", con la quota ", con_quota, "; visti dal 9S18M1 ", misurati, ", quota esatta ", misurati_esatti);
        REQUIRE(occidentali > 0);
        REQUIRE(misurati > 0);
        if (regola) {
            CHECK(con_quota == 0);
            CHECK(misurati_esatti < misurati);   // la quota è la sua, col suo errore
        } else {
            CHECK(con_quota > 0);
            CHECK(misurati_esatti == misurati);
        }
    }
}

TEST_CASE("modo C 0.98.2: «Porta aperta» del pilota di prova con l'impronta nuova, stessi passi, esito e voto; il nastro rigiocato come 0.98.2 e, registrato a regola spenta, come 0.98.1") {
    int fase_patto[2] = {0, 0};   // la fase più avanti dei caccia del Patto durante il volo: 0 in attesa, 1 decollo, 2 vettore…
    const auto vola = [&fase_patto](bool regola) {
        auto m = std::make_unique<ScenaMissione>(DATI_C, DATI_C + "/missioni/porta_aperta.toml");
        PilotaProva::regole(m->opzioni_gioco().regole);
        // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
        // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
        // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
        m->opzioni_gioco().regole.portata_01012 = false;
        m->opzioni_gioco().regole.modo_c_0982 = regola;
        ComandiBanco c;
        c.conferma = true;
        m->passo(c, DT_C);
        PilotaProva pilota;
        for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) {
            m->passo(pilota.comandi(m->volo(), m->missione()), DT_C);
            if (m->volo().reazione() && i % 60 == 0)
                for (const auto& k : m->volo().reazione()->caccia())
                    if (k->patto) fase_patto[regola ? 0 : 1] = std::max(fase_patto[regola ? 0 : 1], static_cast<int>(k->fase));
        }
        return m;
    };
    const auto a = vola(true), b = vola(false);
    REQUIRE(a->fase() == ScenaMissione::Fase::debriefing);
    REQUIRE(b->fase() == ScenaMissione::Fase::debriefing);
    CHECK(a->passi() == 28776u);
    CHECK(a->impronta() == 0xE85ECF44DFB52EC6ull);   // fino alla 0.98.1: B11DD66B7D36DB3C
    CHECK(a->missione().esito() == EsitoMissione::parziale);
    CHECK(a->missione().voto() == 3);
    CHECK(b->passi() == 28776u);
    CHECK(b->impronta() == 0xB11DD66B7D36DB3Cull);   // a regola spenta: la 0.98.1
    CHECK(b->missione().esito() == EsitoMissione::parziale);
    CHECK(b->missione().voto() == 3);
    // che cosa cambia: i quadri dell'est, e nient'altro del volo
    int ignote_a = 0, ignote_b = 0, dubbi_a = 0, dubbi_b = 0;
    for (int c = 0; c < a->volo().quanti_centri(); ++c) {
        const QuadroRadar& qa = a->volo().quadro_del_centro(c);
        const QuadroRadar& qb = b->volo().quadro_del_centro(c);
        MESSAGE(qa.nome(), std::string(qa.est() ? " (est)" : ""), ": impronta ", std::string(qa.impronta() == qb.impronta() ? "uguale" : "DIVERSA"), "; ignote ", qa.quante(Correlazione::sconosciuta), " / ", qb.quante(Correlazione::sconosciuta), "; dubbi ", qa.dubbi(), " / ", qb.dubbi());
        if (!qa.est()) CHECK(qa.impronta() == qb.impronta());
        if (qa.est()) ignote_a += qa.quante(Correlazione::sconosciuta), ignote_b += qb.quante(Correlazione::sconosciuta), dubbi_a += qa.dubbi(), dubbi_b += qb.dubbi();
    }
    MESSAGE("est: ignote alla fine ", ignote_a, " (0.98.1: ", ignote_b, "); dubbi ", dubbi_a, " (0.98.1: ", dubbi_b, ")");
    CHECK(a->volo().aereo().stato().x == b->volo().aereo().stato().x);
    CHECK(a->volo().aereo().stato().y == b->volo().aereo().stato().y);
    CHECK(a->volo().aereo().stato().z == b->volo().aereo().stato().z);
    // le tracce ignote dell'est alla fine, e i caccia alzati
    for (const auto* m : {a.get(), b.get()})
        for (int c = 0; c < m->volo().quanti_centri(); ++c)
            for (const TracciaQuadro& k : m->volo().quadro_del_centro(c).tracce())
                if (m->volo().quadro_del_centro(c).est() && k.stato == Correlazione::sconosciuta) {
                    std::string chi = "?";
                    for (const VoloCalendario& f : m->volo().calendario_cielo()->voli())
                        if (1000 + f.coda == k.id_vero) chi = f.nominativo;
                    MESSAGE(std::string(m == a.get() ? "0.98.2" : "0.98.1"), ": ", m->volo().quadro_del_centro(c).nome(), " traccia ", k.numero, " ignota, id ", k.id_vero, " (", chi, "), quota ", (k.ha_quota ? std::to_string(k.z) : std::string("nessuna")), ", dal ", k.t_prima, " s");
                }
    int caccia_a = 0, caccia_b = 0;
    for (const auto* m : {a.get(), b.get()})
        if (m->volo().reazione())
            for (const auto& k : m->volo().reazione()->caccia()) {
                (m == a.get() ? caccia_a : caccia_b)++;
                MESSAGE(std::string(m == a.get() ? "0.98.2" : "0.98.1"), ": caccia ", k->nominativo, std::string(k->patto ? " (Patto)" : " (NATO)"), ", fase ", static_cast<int>(k->fase));
            }
    MESSAGE("caccia della reazione: ", caccia_a, " (0.98.1: ", caccia_b, "); la fase più avanti di quelli del Patto: ", fase_patto[0], " (0.98.1: ", fase_patto[1], ")");
    CHECK(a->volo().registro().size() == b->volo().registro().size());
    if (const char* q = std::getenv("PRIZRAK_NASTRO_0982")) a->registro().salva(q);
    // il nastro di oggi rigiocato come 0.98.2: fedele, regola accesa
    {
        RegistroComandi oggi = RegistroComandi::da_byte(a->registro().in_byte());
        oggi.testa.versione = "0.102.0";   // 0.102.1: il volo è quello della 0.102.0 (portata_01012 spenta)
        ScenaReplay r(DATI_C, oggi);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.modo_c_0982);
    }
    // un nastro di prima (qui: lo stesso volo a regola spenta, etichettato 0.98.1): fedele, regola spenta
    {
        RegistroComandi n = RegistroComandi::da_byte(b->registro().in_byte());
        n.testa.versione = "0.98.1";
        ScenaReplay r(DATI_C, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK_FALSE(r.dal_vivo().opzioni_gioco().regole.modo_c_0982);
    }
}
