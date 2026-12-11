// Correzione 0.88.3 (docs/07 §6; D71, scelta dell'utente del 01/12/2026): la zona della base del piano della sortita copre la korobochka
// della Sosna (regola zona_base_0883, zona_base_m di data/scenari/patto_fulda.toml). La geometria della guida con le due prue della pista,
// i bordi del raggio nuovo e di quello vecchio, la regola sui nastri, e il volo intero di «Waldheide», che la 0.88.2 perdeva sul circuito.
// Le istantanee della consegna escono con PRIZRAK_FOTO_0883=cartella (solo disegno: il volo è lo stesso).

#include <array>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <numbers>
#include <string>

#include "doctest.h"
#include "guida_atterraggio.hpp"
#include "missione.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "sommario_nel_foglio.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

bool nel_registro(const VoloProva& v, const std::string& pezzo) {
    for (const auto& r : v.registro())
        if (r.testo.find(pezzo) != std::string::npos) return true;
    return false;
}
int quante_nel_registro(const VoloProva& v, const std::string& pezzo) {
    int n = 0;
    for (const auto& r : v.registro()) n += r.testo.find(pezzo) != std::string::npos;
    return n;
}
bool negli_eventi(const Missione& m, const std::string& pezzo) {
    for (const auto& e : m.eventi())
        if (e.testo.find(pezzo) != std::string::npos) return true;
    return false;
}

void foto(ScenaMissione& m, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_0883");
    if (!c) return;
    Tela t;
    m.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", m.palette());
}

// Una missione dalla Sosna, al primo passo del volo (fermo sulla pista), con la catena del Patto creata. Per mettere l'aereo dove si vuole
struct Banco {
    std::unique_ptr<ScenaMissione> m;
    double bx = 0.0, by = 0.0, campo = 0.0;   // la base della catena (base_lat, base_lon) e il suolo lì
    VoloProva& v() { return m->volo(); }
    // l'aereo in (x, y), a `sopra` metri sul campo: è nella zona della base?
    bool in_zona(double x, double y, double sopra = 600.0) {
        double lat = 0.0, lon = 0.0;
        v().terreno().gradi(x, y, lat, lon);
        v().imposta_partenza_quota(lat, lon, campo + sopra, 0.0, 600.0, 4000.0);
        return v().nella_zona_base();
    }
};
Banco banco(bool regola) {
    Banco b;
    b.m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/waldheide.toml");
    b.m->opzioni_gioco().regole.zona_base_0883 = regola;
    b.m->passo(invio(), DT);
    REQUIRE(b.m->fase() == ScenaMissione::Fase::volo);
    const DifesaPatto* p = b.v().patto_per_prova();
    REQUIRE(p != nullptr);
    b.v().terreno().metri(p->catena().dati().base_lat, p->catena().dati().base_lon, b.bx, b.by);
    b.campo = b.v().terreno().quota(b.bx, b.by);
    return b;
}

// La korobochka della guida su una pista: i quattro punti delle virate e la soglia, nell'ordine in cui si volano
std::array<std::array<double, 2>, 6> korobochka(const PistaGuida& p) {
    GuidaAtterraggio g;
    g.scegli(p, p.x, p.y);
    using F = GuidaAtterraggio::Fase;
    const double ux = std::sin(p.prua * G), uy = std::cos(p.prua * G);
    const std::array<double, 2> soglia{p.x - ux * p.lunghezza / 2.0, p.y - uy * p.lunghezza / 2.0};
    return {soglia, g.punto_mondo(F::virata1), g.punto_mondo(F::virata2), g.punto_mondo(F::virata3), g.punto_mondo(F::virata4), soglia};
}
}  // namespace

TEST_CASE("0.88.3: la zona della base copre ogni punto della korobochka della guida, con le due prue della pista; i 12 km di prima no") {
    Banco on = banco(true), off = banco(false);
    const PistaGuida p = on.v().pista_sosna();
    REQUIRE(p.nostra);
    // il centro della pista è il punto della catena (dossier 26: le stesse coordinate)
    CHECK(std::hypot(p.x - on.bx, p.y - on.by) < 1.0);
    CHECK(on.v().raggio_zona_base() == 20000.0);
    CHECK(on.v().raggio_zona_base() == on.v().patto()->catena().dati().zona_base_m);
    CHECK(off.v().raggio_zona_base() == DatiCatena::ZONA_BASE_PRIMA_0883_M);
    for (const double prua : {p.prua, std::remainder(p.prua + 180.0, 360.0)}) {
        CAPTURE(prua);
        PistaGuida q = p;
        q.prua = prua;
        const auto k = korobochka(q);
        double piu_lontano = 0.0;
        // i lati del circuito, punto per punto ogni 250 m, a 600 m sul campo
        for (std::size_t i = 0; i + 1 < k.size(); ++i) {
            const double l = std::hypot(k[i + 1][0] - k[i][0], k[i + 1][1] - k[i][1]);
            for (double d = 0.0; d <= l; d += 250.0) {
                const double x = k[i][0] + (k[i + 1][0] - k[i][0]) * d / l, y = k[i][1] + (k[i + 1][1] - k[i][1]) * d / l;
                CAPTURE(x - on.bx);
                CAPTURE(y - on.by);
                CHECK(on.in_zona(x, y));
                piu_lontano = std::max(piu_lontano, std::hypot(x - on.bx, y - on.by));
            }
        }
        // il punto più lontano è la terza virata: 12 km prima della soglia, 7 km di lato, 15,0 km dal centro della pista
        CHECK(piu_lontano == doctest::Approx(15030.0).epsilon(0.001));
        CHECK(on.in_zona(k[3][0], k[3][1]));
        CHECK_FALSE(off.in_zona(k[3][0], k[3][1]));   // fino alla 0.88.2 la terza virata era fuori
        CHECK_FALSE(off.in_zona(k[4][0], k[4][1]));   // e anche la quarta (13,3 km)
        CHECK(off.in_zona(k[1][0], k[1][1]));         // la prima (6,3 km) e la seconda (9,4 km) no
        CHECK(off.in_zona(k[2][0], k[2][1]));
    }
    // il punto più lontano misurato nei voli interi: «Waldheide» a 17,16 km, in virata verso la quarta arrivando da sud (consegna 0.88.3)
    CHECK(on.in_zona(on.bx - 16843.0, on.by - 3282.0));
    CHECK_FALSE(off.in_zona(on.bx - 16843.0, on.by - 3282.0));
}

TEST_CASE("0.88.3: il bordo della zona: dentro a 19,9 km, fuori a 20,1 km in ogni direzione e sopra i 3000 m sul campo; a regola spenta 12 km come prima") {
    Banco on = banco(true), off = banco(false);
    for (int a = 0; a < 360; a += 45) {
        CAPTURE(a);
        const double sx = std::sin(a * G), sy = std::cos(a * G);
        CHECK(on.in_zona(on.bx + sx * 19900.0, on.by + sy * 19900.0));
        CHECK_FALSE(on.in_zona(on.bx + sx * 20100.0, on.by + sy * 20100.0));
        CHECK(off.in_zona(off.bx + sx * 11900.0, off.by + sy * 11900.0));
        CHECK_FALSE(off.in_zona(off.bx + sx * 12100.0, off.by + sy * 12100.0));
        CHECK_FALSE(off.in_zona(off.bx + sx * 15000.0, off.by + sy * 15000.0));
    }
    // la quota non cambia: 3000 m sul campo (la korobochka vola a 600)
    CHECK(on.in_zona(on.bx - 15000.0, on.by, 2900.0));
    CHECK_FALSE(on.in_zona(on.bx - 15000.0, on.by, 3100.0));
    CHECK_FALSE(off.in_zona(off.bx - 6000.0, off.by, 3100.0));
}

TEST_CASE("0.88.3: la regola zona_base_0883 è spenta per i nastri di prima della 0.88.3 e accesa per quelli di adesso") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    m.passo(invio(), DT);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 20; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT);
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    for (const char* versione : {"0.88.3", "0.88.2", "0.88.0", "0.84.0", "0.89.0"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        const std::string v = versione;
        CHECK(r.dal_vivo().opzioni_gioco().regole.zona_base_0883 == (v == "0.88.3" || v == "0.89.0"));
    }
}

TEST_CASE("volo intero 0.88.3: «Waldheide» dalla Sosna alla fine: il circuito della Sosna resta nella zona della base, i nostri non sparano") {
    // Fino alla 0.88.2: FALLITA 1, abbattuto dai nostri sul circuito (17,2 km a ovest della base, fuori dalla zona di 12 km e dal corridoio,
    // in guerra convenzionale: Kub di Ohrdruf, Buk di Gotha, S-75 di Seebergen)
    auto mp = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/waldheide.toml");
    ScenaMissione& m = *mp;
    PilotaProva::regole(m.opzioni_gioco().regole);
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    REQUIRE(m.volo().a_terra());
    PilotaProva pp;
    double bx = 0.0, by = 0.0, campo = 0.0, piu_lontano = 0.0, piu_alto = -1e9, scoperto_s = 0.0;
    bool base = false;
    for (int i = 0; i < 60 * 3600 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        m.passo(pp.comandi(m.volo(), m.missione()), DT);
        const VoloProva& v = m.volo();
        if (!v.patto() || v.a_terra() || !pp.pista().in_rientro()) continue;
        if (!base) {
            v.terreno().metri(v.patto()->catena().dati().base_lat, v.patto()->catena().dati().base_lon, bx, by);
            campo = v.terreno().quota(bx, by);
            base = true;
        }
        const auto& s = v.aereo().stato();
        const double r = std::hypot(s.x - bx, s.y - by);
        // il circuito: la guida sulla Sosna verso la quarta virata o in finale (la terza si cerca già da U, lontano)
        const auto f = v.guida().fase();
        if (v.guida().pista().nostra && (f == GuidaAtterraggio::Fase::virata4 || f == GuidaAtterraggio::Fase::finale || r < 12000.0)) {
            piu_lontano = std::max(piu_lontano, r), piu_alto = std::max(piu_alto, s.z - campo);
        }
        if (r < 30000.0 && !v.protezione_patto().corridoio) scoperto_s += DT;
    }
    const VoloProva& v = m.volo();
    const Missione& mi = m.missione();
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    MESSAGE("Waldheide 0.88.3: fine a " << mi.tempo() << " s, " << std::string(nome_esito(mi.esito())) << ", voto " << mi.voto() << "; circuito al più a " << piu_lontano
                                      << " m dalla base e " << piu_alto << " m sul campo; fuori dal piano entro 30 km: " << scoperto_s << " s");
    for (const auto& q : v.registro())
        if (q.testo.find("SGANCIO") != std::string::npos || q.testo.find("IMPATTO") != std::string::npos || q.testo.find("LANCIO") != std::string::npos ||
            q.testo.find("SCOPPIO") != std::string::npos || q.testo.find("IDRAULICA") != std::string::npos || q.testo.find("URTO") != std::string::npos ||
            q.testo.find("NOSTRI") != std::string::npos || q.testo.find("FUORI USO") != std::string::npos || q.testo.find("FERMO") != std::string::npos)
            MESSAGE("  " << q.t << " s: " << q.testo);
    for (const auto& o : mi.osservazioni()) MESSAGE("  osservazione: " << o);
    if (mi.giudizio_del_gradino())
        for (const auto& p : mi.giudizio_del_gradino()->penalita) MESSAGE("  penalità: " << p.riga());
    // il circuito sta nella zona nuova, in pianta e in quota
    CHECK(piu_lontano > 12000.0);
    CHECK(piu_lontano < v.raggio_zona_base());
    CHECK(piu_alto < v.patto()->catena().dati().zona_base_quota_m);
    CHECK(scoperto_s == 0.0);
    CHECK_FALSE(nel_registro(v, "COLPITI DAI NOSTRI"));
    CHECK_FALSE(nel_registro(v, "ABBATTUTO DAI NOSTRI"));
    CHECK_FALSE(negli_eventi(mi, "fuoco sugli ignoti fuori dai corridoi"));
    // l'attacco come nella 0.88.2: una KAB sull'hangar; Kitzingen lancia una volta all'andata e una al ritorno
    CHECK(quante_nel_registro(v, "SGANCIO KAB-500L N. 1") == 1);
    CHECK(nel_registro(v, "FUORI USO: Hangar"));
    CHECK(quante_nel_registro(v, "LANCIO MIM-23B DA Kitzingen") == 2);
    // l'esito vero: atterrato e fermo sulla Sosna
    CHECK_FALSE(v.schiantato());
    CHECK_FALSE(nel_registro(v, "URTO"));
    CHECK(mi.fine() == FineMissione::rientro);
    CHECK(v.fermo() == VoloProva::Fermo::sosna);
    CHECK(negli_eventi(mi, "fermo sulla pista della Sosna"));
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() == 4);
    prova_0891::sommario_nel_foglio(m);   // 0.89.1: il sommario sta nel foglio, o a pagine
    foto(m, "debriefing_waldheide");
}
