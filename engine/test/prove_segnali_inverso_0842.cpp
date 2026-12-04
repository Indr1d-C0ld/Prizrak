#include <cstdio>
#include <cstdlib>
#include <optional>

#include "caccia.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "nato_prova.hpp"
#include "segnali.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;
using namespace np;

// Correzione 0.84.2 (regola segnali_0842; dossier 37 §6, §8 S9): il caso inverso completo, dentro il volo vero. Il Prizrak si mette davanti e a
// sinistra d'un altro aereo del cielo del gioco (un volo civile del calendario, un militare del Patto del calendario, un aereo militare della
// NATO di prova) e gli fa la serie 1, «seguimi», coi comandi veri: la cloche. Chi risponde come è STIMA dichiarata; il Prizrak non può
// pretendere niente. Le istantanee della consegna escono con PRIZRAK_FOTO_0842=cartella.
namespace {

// Il pilota della prova, a mano: tiene una prua, una quota e una velocità
ComandiBanco verso(const VoloProva& v, double prua, double quota, double v_ms) {
    ComandiBanco c;
    const auto& s = v.aereo().stato();
    const double errore = std::remainder(prua - v.aereo().prua(), 360.0);
    c.volo.cloche_analogica = true;
    c.volo.cloche_x = std::clamp((std::clamp(errore * 2.0, -40.0, 40.0) - v.aereo().rollio()) / 60.0, -0.5, 0.5);
    const double nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio(), -60.0, 60.0) * G) + 0.004 * (quota - s.z) - 0.05 * v.aereo().velocita_verticale(), -1.0, 4.0);
    c.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
    c.volo.manetta_analogica = true;
    c.volo.manetta = std::clamp(0.5 + (v_ms - v.aereo().velocita()) * 0.03, 0.0, 1.0);
    c.aerofreno = v.aereo().velocita() > v_ms + 15.0;
    return c;
}
bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
std::string verbale(const VoloProva& v) {
    std::string s;
    for (const RigaVerbale& r : v.verbale_segnali()) s += "\n    " + std::to_string(static_cast<int>(r.t)) + " s  " + r.testo();
    return s;
}
bool nel_verbale(const VoloProva& v, const std::string& a, const std::string& b = {}) {
    for (const RigaVerbale& r : v.verbale_segnali())
        if (const std::string t = r.testo(); t.find(a) != std::string::npos && (b.empty() || t.find(b) != std::string::npos)) return true;
    return false;
}

enum class Chi { civile, patto, nato };
struct Esito {
    bool trovato = false, schiantato = false;
    VoloProva::Serie1Data dato;
    double prua_prima = 0.0, prua_dopo = 0.0;   // dell'altro: prima del segnale, e un minuto dopo la sua risposta
    std::string verbale, chiave;
    std::unique_ptr<VoloProva> volo;
};

// Una serie 1 fatta dal Prizrak al `quale`-esimo aereo di quel genere che vola adesso. Dopo il dondolio il Prizrak vira di 30° a sinistra e
// tiene quella prua: chi lo segue, lo si vede dalla sua rotta
Esito serie1(Chi chi, int quale, double ora_h, int luci, const char* foto = nullptr) {
    Esito r;
    r.volo = std::make_unique<VoloProva>(DATI);
    VoloProva& v = *r.volo;
    RegoleVolo reg = v.regole();
    reg.danni = 1, reg.guasti_avionica = false;
    v.imposta_regole(reg);
    v.armi_ferme(true);
    v.imposta_ora(ora_h * 3600.0);
    v.imposta_partenza(50.70, 9.90, 3000.0, 270.0);
    v.imposta_sole(290, ora_h, 50.70, 9.90);
    v.prova_esercitazione(0);
    ComandiBanco k;
    k.volo.quota = true;
    v.passo(k, DT);
    for (int i = 0; i < 120; ++i) v.passo({}, DT);   // due secondi: il cielo si popola
    v.prova_luci(luci);
    const CalendarioAereo* cal = v.calendario_cielo();
    REQUIRE(cal);
    const double t_s = ora_h * 3600.0 + v.tempo();
    // l'altro: un volo del calendario di quel genere, in volo, a una quota e a una velocità dove il Prizrak gli può stare davanti
    int id = 0;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0;
    if (chi == Chi::nato) {
        // un aereo militare della NATO, di prova, a ovest, in rotta verso ovest
        const auto& s = v.aereo().stato();
        double lat = 0.0, lon = 0.0;
        v.terreno().gradi(s.x - 60000.0, s.y, lat, lon);
        v.prova_intruso_nato(lat, lon, 3200.0, 270.0, 160.0);
        for (int i = 0; i < 60; ++i) v.passo({}, DT);
    }
    int visti = 0;
    for (const BersaglioRadar& b : v.bersagli_cielo()) {
        const double vel = std::hypot(b.vx, b.vy);
        if (b.id == 1 || vel < 70.0 || vel > (chi == Chi::patto ? 300.0 : 245.0) || b.z < v.terreno().quota(b.x, b.y) + (chi == Chi::patto ? 500.0 : 1200.0) || b.z > 9000.0 || std::abs(b.vz) > 3.0) continue;
        bool giusto = false;
        if (chi == Chi::nato) giusto = b.id >= 950 && b.id < 1000;
        else if (b.id >= 1000)
            for (const VoloCalendario& w : cal->voli())
                if (1000 + w.coda == b.id && w.attivo(t_s)) giusto = chi == Chi::civile ? w.genere != GenereVolo::militare : (w.genere == GenereVolo::militare && w.patto);
        if (!giusto || visti++ != quale) continue;
        id = b.id, x = b.x, y = b.y, z = b.z, vx = b.vx, vy = b.vy;
        break;
    }
    if (id == 0) return r;
    r.trovato = true;
    const double vel = std::hypot(vx, vy), pr = std::atan2(vx, vy), prua = pr / G;
    r.prua_prima = prua;
    // davanti a lui e a sinistra: 260 m avanti, 80 a sinistra, 20 sopra, con la sua rotta e la sua velocità
    v.aereo_prova().inizia(x + std::sin(pr) * 260.0 - std::cos(pr) * 80.0, y + std::cos(pr) * 260.0 + std::sin(pr) * 80.0, z + 20.0, prua, vel, 2500.0);
    const auto altro = [&]() -> const BersaglioRadar* {
        for (const BersaglioRadar& b : v.bersagli_cielo())
            if (b.id == id) return &b;
        return nullptr;
    };
    bool fotografato = false;
    const int aspetta = chi == Chi::patto ? 60 * 100 : 60 * 22, dopo = 60 * 60;
    for (int n = 0; n < 60 * 14 + aspetta + dopo && !v.schiantato(); ++n) {
        // tre secondi per mettersi fermo; sei di dondolio; un secondo in piano; poi la virata lenta, 30° a sinistra, come fa chi guida
        const bool vira = n > 600;
        ComandiBanco q = verso(v, vira ? prua - 30.0 : prua, z + 20.0, vel);
        if (n >= 180 && n < 180 + 90 * 4) q.volo.cloche_x = std::clamp((((n - 180) / 90) % 2 == 0 ? 30.0 : -30.0) - v.aereo().rollio(), -20.0, 20.0) / 25.0;
        v.passo(q, DT);
        if (foto && !fotografato && n > 200 && std::abs(v.aereo().rollio()) > 26.0) {
            if (const char* dove = std::getenv("PRIZRAK_FOTO_0842")) {
                if (const BersaglioRadar* b = altro()) {
                    // da dietro e da destra dell'altro, un po' sopra: lui in primo piano, il Prizrak davanti a sinistra con l'ala giù
                    const auto& s = v.aereo().stato();
                    const double bp = std::atan2(b->vx, b->vy);
                    v.prova_vista_da({b->x - std::sin(bp) * 95.0 + std::cos(bp) * 38.0, b->y - std::cos(bp) * 95.0 - std::sin(bp) * 38.0, b->z + 26.0}, {(b->x + s.x * 2.0) / 3.0, (b->y + s.y * 2.0) / 3.0, (b->z + s.z * 2.0) / 3.0});
                    Tela t;
                    v.disegna(t, 1.0, {});
                    t.salva_bmp(std::string(dove) + "/" + foto + ".bmp", v.palette());
                    v.prova_vista_soggetto({}, 0.0);
                }
            }
            fotografato = true;
        }
    }
    r.schiantato = v.schiantato();
    for (const auto& d : v.serie1_date())
        if (d.id == id) r.dato = d;
    if (const BersaglioRadar* b = altro()) r.prua_dopo = std::atan2(b->vx, b->vy) / G;
    r.verbale = verbale(v);
    r.chiave = std::string(r.dato.est ? "est_" : "") + "segnali:serie1:" + std::to_string(id);
    return r;
}

}  // namespace

TEST_CASE("segnali 0.84.2 nel volo, il caso inverso completo (S9): il Prizrak fa lui la serie 1 a un civile: di norma lo segue, se no chiama su 121,5; e resta fra le prove") {
    bool segue = false, chiama = false;
    for (int quale = 0; quale < 10 && !(segue && chiama); ++quale) {
        Esito r = serie1(Chi::civile, quale, 11.0, 0, segue || chiama ? nullptr : "prizrak_serie1_a_un_civile");
        if (!r.trovato) break;
        VoloProva& v = *r.volo;
        INFO("civile numero " << quale << ": " << r.dato.chi << " (" << r.dato.tipo << "), esito " << r.dato.esito << "; il verbale:" << r.verbale);
        REQUIRE_FALSE(r.schiantato);
        // il gioco ha riconosciuto il gesto e a chi era fatto, e lo dice in cabina
        REQUIRE(r.dato.id != 0);
        CHECK(r.dato.genere == 0);
        CHECK(nel_registro(v, "SEGNALE: DONDOLIO DELLE ALI"));
        CHECK(nel_registro(v, "SEGNALE: «SEGUIMI» (SERIE 1) A "));
        // 0.94 (regola civili_094): il verbale mostra i nomi inventati; r.dato.chi resta la chiave del calendario
        CHECK(nel_verbale(v, "Prizrak: fa lui la serie 1 a " + v.mostra(r.dato.chi), "davanti a sinistra, dondola le ali, «seguimi»"));
        CHECK(nel_verbale(v, "fa lui la serie 1", "l'ha visto e capito"));   // di giorno, da 270 m, davanti a sinistra: lo vede
        REQUIRE((r.dato.esito == 2 || r.dato.esito == 3));
        const double virata = std::remainder(r.prua_dopo - r.prua_prima, 360.0);
        if (r.dato.esito == 2) {
            // segue: prende la rotta che il Prizrak ha quando lui si decide (il Prizrak intanto ha cominciato la virata a sinistra), e resta
            // scritto. Non gli si può chiedere altro
            segue = true;
            CHECK(nel_verbale(v, v.mostra(r.dato.chi) + ": ha visto la serie 1 e segue"));
            CHECK(nel_verbale(v, "Il Prizrak non può pretendere altro"));
            CHECK(virata < -5.0);
            CHECK(virata > -40.0);
        } else {
            chiama = true;
            CHECK(nel_verbale(v, v.mostra(r.dato.chi) + ": ha visto la serie 1 e non segue: chiama sul canale di soccorso"));
            (void)virata;   // va per la sua strada, che può anche essere una virata del suo piano: qui non si misura
        }
        // un aereo ignoto che intercetta un civile: pesa. Il rapporto dell'equipaggio è una prova, alta perché l'ha visto di giorno da vicino
        CHECK(v.prove().ha_chiave(r.chiave));
        CHECK(v.prove().ha(5, r.dato.est ? ParteProva::patto : ParteProva::nato));
        bool nei_fatti = false;
        for (const auto& f : v.fatti_cielo()) nei_fatti = nei_fatti || (f.tipo == FattoCielo::Tipo::incontro && f.testo.find("un aereo ignoto gli ha fatto la serie 1") != std::string::npos);
        CHECK(nei_fatti);
        std::printf("  0.84.2, il Prizrak fa la serie 1 a un civile (%s, %s): esito %d%s\n", r.dato.chi.c_str(), r.dato.tipo.c_str(), r.dato.esito, r.verbale.c_str());
    }
    // sette volte su dieci segue (STIMA): fra i primi dieci voli civili del cielo si devono vedere tutti e due i casi
    CHECK(segue);
    CHECK(chiama);
}

TEST_CASE("segnali 0.84.2 nel volo, il caso inverso completo: un militare della NATO non segue e riferisce; un aereo del Patto chiede a terra; di notte a luci spente nessuno vede niente") {
    {
        Esito r = serie1(Chi::nato, 0, 11.0, 0);
        REQUIRE(r.trovato);
        VoloProva& v = *r.volo;
        INFO("NATO, di giorno; il verbale:" << r.verbale);
        REQUIRE_FALSE(r.schiantato);
        REQUIRE(r.dato.id != 0);
        CHECK(r.dato.esito == 4);
        CHECK(nel_verbale(v, "ha visto la serie 1 e non segue: un militare della NATO non prende ordini da un aereo ignoto", "un tipo che non conosce, con le stelle rosse"));
        CHECK(std::abs(std::remainder(r.prua_dopo - r.prua_prima, 360.0)) < 2.0);
        CHECK(v.prove().ha_chiave(r.chiave));
        CHECK(v.prove().ha(5, ParteProva::nato));
        std::printf("  0.84.2, il Prizrak fa la serie 1 a un militare della NATO:%s\n", r.verbale.c_str());
    }
    {
        // di notte a luci spente: il gesto c'è, e nessuno lo vede
        Esito r = serie1(Chi::nato, 0, 23.0, 0);
        REQUIRE(r.trovato);
        VoloProva& v = *r.volo;
        INFO("NATO, di notte a luci spente; il verbale:" << r.verbale);
        REQUIRE(r.dato.id != 0);
        CHECK(r.dato.esito == 0);
        CHECK(nel_verbale(v, "fa lui la serie 1", "non l'ha visto: di notte, a luci spente, non si vede"));
        CHECK_FALSE(v.prove().ha_chiave(r.chiave));
    }
    {
        // di notte a luci accese: lo vede; capirlo dipende dal seme (di notte, tre volte su quattro). Se capisce, riferisce luci e una sagoma
        Esito r = serie1(Chi::nato, 0, 23.0, 2);
        REQUIRE(r.trovato);
        VoloProva& v = *r.volo;
        INFO("NATO, di notte a luci accese; il verbale:" << r.verbale);
        REQUIRE(r.dato.id != 0);
        CHECK((r.dato.esito == 4 || r.dato.esito == 1));
        CHECK(nel_verbale(v, "fa lui la serie 1", "a luci accese"));
        if (r.dato.esito == 4) {
            CHECK(nel_verbale(v, "delle luci e una sagoma, di notte"));
            CHECK(v.prove().ha(3, ParteProva::nato));
            CHECK_FALSE(v.prove().ha(5, ParteProva::nato));
        } else {
            CHECK(nel_verbale(v, "fa lui la serie 1", "non l'ha capito"));
        }
        MESSAGE("di notte a luci accese il militare della NATO " << std::string(r.dato.esito == 4 ? "ha visto e capito la serie 1, e ha riferito" : "ha visto le luci muoversi e non ha capito"));
    }
    {
        // un aereo militare del Patto del calendario, se a quest'ora ce n'è uno in volo a una quota e a una velocità buone
        Esito r;
        for (const double ora : {11.0, 9.0, 14.0, 16.0, 7.5}) {
            r = serie1(Chi::patto, 0, ora, 0);
            if (r.trovato) break;
        }
        if (!r.trovato) {
            MESSAGE("a nessuna delle cinque ore provate, nel cielo del gioco, un militare del Patto vola fra 70 e 245 m/s a una quota buona: il caso «chiede a terra» qui non è provato");
        } else {
            VoloProva& v = *r.volo;
            INFO("Patto; il verbale:" << r.verbale);
            REQUIRE_FALSE(r.schiantato);
            REQUIRE(r.dato.id != 0);
            CHECK(r.dato.genere == 2);
            CHECK(r.dato.esito == 5);
            CHECK(nel_verbale(v, "ha visto la serie 1 e ha chiesto a terra che cosa fare", "Non segue, e resta scritto"));
            CHECK(v.prove().ha_chiave(r.chiave));
            CHECK(v.prove().ha(2, ParteProva::patto));
            std::printf("  0.84.2, il Prizrak fa la serie 1 a un aereo del Patto (%s):%s\n", r.dato.chi.c_str(), r.verbale.c_str());
        }
    }
}
