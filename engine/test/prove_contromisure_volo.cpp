#include <cstdlib>

#include "doctest.h"
#include "contromisure.hpp"
#include "grafica/tela.hpp"
#include "pilota_prova.hpp"
#include "scena_missione.hpp"
#include "missione.hpp"
#include "nato_prova.hpp"
#include "replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;
using namespace np;

// Le contromisure (nodo 83) dentro il volo: i programmi del pannello e le scorte; la regola spenta; il bengala visto e messo fra le prove, di
// giorno da vicino e di notte da lontano; l'incendio; la nube di chaff fra gli echi del cielo e sul radar; l'avvisatore di lancio col lancio
// visto e non visto, e i bengala che partono da sé; il disturbatore contro l'I-HAWK; i nostri R-73 contro i bengala d'un caccia; due corse
// uguali; un nastro con contromisure rigiocato fedele, col bit 60.
namespace {
bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
bool fra_le_prove(const VoloProva& v, const std::string& prefisso) { return v.prove().ha_chiave(prefisso); }
std::string coda_registro(const VoloProva& v, std::size_t quante = 12) {
    std::string s;
    const auto& r = v.registro();
    for (std::size_t i = r.size() > quante ? r.size() - quante : 0; i < r.size(); ++i) s += "\n    " + r[i].testo;
    return s;
}
std::unique_ptr<VoloProva> in_volo(bool regola, double quota = 3000.0, bool notte = false, int danni = 2) {
    auto v = std::make_unique<VoloProva>(DATI);
    RegoleVolo r = v->regole();
    r.guasti_avionica = false;
    r.danni = danni;
    r.contromisure_083 = regola;
    v->imposta_regole(r);
    v->guerra_aperta(true);
    if (notte) v->imposta_sole(290, 23.5, 50.2, 9.6);
    v->imposta_partenza(50.18, 9.60, quota, 90.0);
    ComandiBanco k;
    k.volo.quota = true;
    v->passo(k, DT);
    return v;
}
void gira(VoloProva& v, double secondi) {
    for (int i = 0; i < static_cast<int>(std::lround(secondi * 60.0)); ++i) v.passo({}, DT);
}
ComandiBanco lancio() {
    ComandiBanco k;
    k.contromisure = true;
    return k;
}
}  // namespace

TEST_CASE("contromisure nel volo: i programmi del pannello, le cartucce che escono davvero, le scorte che finiscono") {
    auto v = in_volo(true);
    REQUIRE(v->cm_attive());
    const int ppr0 = v->cartucce_chaff(), ppi0 = v->cartucce_bengala();
    REQUIRE(ppr0 >= 16);
    REQUIRE(ppi0 >= 16);
    // PROGR. 1, SALVA 1: una cartuccia di chaff e una di bengala
    v->prova_pannello("progr", 0), v->prova_pannello("salva", 0);
    v->passo(lancio(), DT);
    CHECK(v->cartucce_chaff() == ppr0 - 1);
    CHECK(v->cartucce_bengala() == ppi0 - 1);
    CHECK(v->contromisure().bengala().size() == 1);
    CHECK(v->contromisure().nubi().size() == 1);
    CHECK(v->contromisure().bengala().front().di_chi == 1);
    gira(*v, 1.0);
    CHECK(v->cartucce_chaff() == ppr0 - 1);   // una salva sola
    CHECK(nel_registro(*v, "CONTROMISURE: PPR " + std::to_string(ppr0 - 1)));
    // PROGR. 2, SALVA 2 (le posizioni di serie): due salve da due a 2 s; le cartucce d'una salva escono a un decimo di secondo
    v->prova_pannello("progr", 1), v->prova_pannello("salva", 1);
    v->passo(lancio(), DT);
    CHECK(v->cartucce_bengala() == ppi0 - 2);
    gira(*v, 0.2);
    CHECK(v->cartucce_bengala() == ppi0 - 3);
    gira(*v, 1.0);
    CHECK(v->cartucce_bengala() == ppi0 - 3);   // la seconda salva aspetta
    CHECK(v->salve_in_coda() == 1);
    gira(*v, 1.2);
    CHECK(v->cartucce_bengala() == ppi0 - 5);
    CHECK(v->cartucce_chaff() == ppr0 - 5);
    CHECK(v->salve_in_coda() == 0);
    // i tasti sulla manetta: una salva d'un tipo solo, subito
    v->prova_pannello("salva", 0);
    {
        const Rettangolo z = v->cockpit().zona("console_s", "manette");
        REQUIRE(z.w > 0);
        ComandiBanco k;
        k.clic = {ClicSchermo::Tipo::sinistro, z.x + 14 + 20, z.y + 239 + 5};
        v->prova_vista("console_s");
        v->passo(k, DT);
    }
    CHECK(v->cartucce_bengala() == ppi0 - 6);
    CHECK(v->cartucce_chaff() == ppr0 - 5);
    // il bengala è nel mondo: resta indietro, brucia, poi si spegne. La nube resta
    gira(*v, 6.0);
    CHECK(v->contromisure().bengala().empty());
    CHECK(v->contromisure().nubi().size() == 5);
    CHECK(v->rapporto_cm().bengala == 6);
    CHECK(v->rapporto_cm().chaff == 5);
    // le nubi sono echi nel cielo di questo passo
    int echi = 0;
    for (const BersaglioRadar& b : v->bersagli_cielo()) echi += b.id >= 300 && b.id < 400 ? 1 : 0;
    CHECK(echi == 5);
    // PROGR. 4, SALVA 8: fino all'ultima cartuccia, poi «finite»
    v->prova_pannello("progr", 3), v->prova_pannello("salva", 3);
    v->passo(lancio(), DT);
    gira(*v, 12.0);
    CHECK(v->cartucce_chaff() == 0);
    CHECK(v->cartucce_bengala() == 0);
    v->passo(lancio(), DT);
    gira(*v, 0.5);
    INFO("registro:" << coda_registro(*v));
    CHECK(nel_registro(*v, "CARTUCCE FINITE"));
    CHECK(v->impronta_cm() != 0);
}

TEST_CASE("contromisure nel volo: con la regola spenta le cartucce scalano e basta, DISTURBO e PROGR. non sono collegati, e niente entra nel mondo") {
    auto v = in_volo(false);
    CHECK_FALSE(v->cm_attive());
    const int ppr0 = v->cartucce_chaff(), ppi0 = v->cartucce_bengala();
    v->passo(lancio(), DT);   // il tasto nuovo non fa niente
    gira(*v, 3.0);
    CHECK(v->cartucce_chaff() == ppr0);
    const Rettangolo z = v->cockpit().zona("console_s", "contromisure");
    REQUIRE(z.w > 0);
    v->prova_vista("console_s");
    ComandiBanco k;
    k.clic = {ClicSchermo::Tipo::sinistro, z.x + 144, z.y + 68};
    v->passo(k, DT);
    CHECK(v->cartucce_chaff() == ppr0 - 2);
    CHECK(v->cartucce_bengala() == ppi0 - 2);
    CHECK(nel_registro(*v, "I MISSILI NON LE SENTONO ANCORA"));
    CHECK(v->contromisure().bengala().empty());
    CHECK(v->contromisure().nubi().empty());
    CHECK(v->impronta_cm() == 0);
    CHECK_FALSE(v->avviso_lancio());
    // e un volo senza contromisure è bit per bit lo stesso con la regola accesa e spenta
    auto a = in_volo(true), b = in_volo(false);
    gira(*a, 40.0), gira(*b, 40.0);
    CHECK(a->impronta() == b->impronta());
}

TEST_CASE("contromisure nel volo: il bengala è un segnale. Di giorno lo vede chi è vicino, di notte chi è a venti chilometri; e finisce fra le prove") {
    for (const bool notte : {false, true}) {
        auto v = in_volo(true, 3000.0, notte);
        const auto& s = v->aereo().stato();
        v->nato_per_prova()->togli_reparti();
        v->nato_per_prova()->aggiungi_pezzo("gepard", s.x + 3000.0, s.y + 500.0, "pezzo vicino", 270.0);
        v->nato_per_prova()->aggiungi_pezzo("gepard", s.x + 20000.0, s.y + 2000.0, "pezzo lontano", 270.0);
        v->prova_pannello("progr", 0), v->prova_pannello("salva", 0);
        gira(*v, 1.0);
        v->passo(lancio(), DT);
        gira(*v, 2.0);
        INFO((notte ? "di notte" : "di giorno") << "; registro:" << coda_registro(*v));
        CHECK(fra_le_prove(*v, "occhi:bengala:pezzo vicino"));
        CHECK(fra_le_prove(*v, "occhi:bengala:pezzo lontano") == notte);
        bool detto = false;
        for (const auto& q : v->rapporto_cm().visto) detto = detto || q.find("un bengala, da pezzo vicino") != std::string::npos;
        CHECK(detto);
        bool fatto = false;
        for (const auto& f : v->fatti_nato()) fatto = fatto || f.second.find("pezzo vicino vede") != std::string::npos;
        CHECK(fatto);
    }
}

TEST_CASE("contromisure nel volo: un bengala che arriva a terra acceso accende la vegetazione, ed è una prova; in volo livellato dal dorso non ci arriva") {
    auto v = in_volo(true, 3000.0);
    const auto& s = v->aereo().stato();
    const double suolo_z = v->terreno().quota(s.x, s.y);
    // dal dorso, in volo livellato: sale e si spegne in aria
    v->prova_pannello("progr", 0), v->prova_pannello("salva", 0);
    v->passo(lancio(), DT);
    gira(*v, 6.0);
    CHECK(v->rapporto_cm().incendi == 0);
    // uno che esce verso il basso a 40 m dal suolo (l'aereo rovescio o inclinato, basso): arriva acceso. Che cosa trova a terra lo dice il terreno
    int accesi = 0, provati = 0;
    for (int i = 0; i < 12; ++i) {
        const double x = s.x + 400.0 * i, y = s.y + 300.0;
        v->contromisure_prova().lancia_bengala(0, 1, {x, y, v->terreno().quota(x, y) + 40.0}, {150.0, 0.0, 0.0}, {0.0, 0.0, -1.0}, 40.0);
        ++provati;
    }
    gira(*v, 5.0);
    accesi = v->rapporto_cm().incendi;
    MESSAGE("bengala arrivati a terra accesi: " << provati << "; incendi: " << accesi << " (dove c'è qualcosa che brucia); quota del suolo " << suolo_z << " m");
    CHECK(accesi >= 1);
    CHECK(fra_le_prove(*v, "incendio:bengala"));
    bool detto = false;
    for (const auto& q : v->rapporto_cm().visto) detto = detto || q.find("incendio") != std::string::npos;
    CHECK(detto);
}

TEST_CASE("contromisure nel volo: l'avvisatore di lancio vede il missile col motore acceso in coda, non quello che arriva di fronte né quello a motore spento; PROGR. 4 lancia i bengala da sé") {
    // un AIM-9L lanciato da dietro, a 3 km
    {
        auto v = in_volo(true);
        v->nato_per_prova()->togli_reparti();
        gira(*v, 1.0);
        const auto& s = v->aereo().stato();
        CHECK_FALSE(v->avviso_lancio());
        v->nato_per_prova()->prova_lancio("aim9l", {s.x - 3000.0, s.y, s.z}, {300.0, 0.0, 0.0});
        gira(*v, 1.0);
        INFO("registro:" << coda_registro(*v));
        CHECK(v->avviso_lancio());
        CHECK(std::abs(v->avviso_settore()) > 135.0);
        CHECK(nel_registro(*v, "PUSK: LANCIO IN CODA"));
        CHECK(v->rapporto_cm().avvisi == 1);
        CHECK(v->strumenti().spia_pericolo);
        CHECK(v->cartucce_bengala() == 18 - 0);   // PROGR. 2: non partono da sé
    }
    // lo stesso da davanti: fuori dal campo, nessun avviso
    {
        auto v = in_volo(true);
        v->nato_per_prova()->togli_reparti();
        gira(*v, 1.0);
        const auto& s = v->aereo().stato();
        v->nato_per_prova()->prova_lancio("aim9l", {s.x + 5000.0, s.y, s.z}, {-300.0, 0.0, 0.0});
        bool mai = true;
        for (int i = 0; i < 60 * 4; ++i) {
            v->passo({}, DT);
            mai = mai && !v->avviso_lancio();
        }
        CHECK(mai);
        CHECK(v->rapporto_cm().avvisi == 0);
    }
    // da dietro ma da 12 km: fuori portata finché il motore brucia (5 s); quando entra nella portata il motore è spento, e non lo vede
    {
        auto v = in_volo(true);
        v->nato_per_prova()->togli_reparti();
        gira(*v, 1.0);
        const auto& s = v->aereo().stato();
        v->nato_per_prova()->prova_lancio("aim9l", {s.x - 14000.0, s.y, s.z}, {300.0, 0.0, 0.0});
        bool mai = true;
        for (int i = 0; i < 60 * 20; ++i) {
            v->passo({}, DT);
            mai = mai && !v->avviso_lancio();
        }
        CHECK(mai);
    }
    // PROGR. 4: all'avviso i bengala partono da sé
    {
        auto v = in_volo(true);
        v->nato_per_prova()->togli_reparti();
        v->prova_pannello("progr", 3), v->prova_pannello("salva", 1);
        gira(*v, 1.0);
        const auto& s = v->aereo().stato();
        const int ppi0 = v->cartucce_bengala(), ppr0 = v->cartucce_chaff();
        v->nato_per_prova()->prova_lancio("aim9l", {s.x - 3000.0, s.y + 2500.0, s.z}, {300.0, 0.0, 0.0});
        gira(*v, 1.5);
        CHECK(v->cartucce_bengala() == ppi0 - 2);
        CHECK(v->cartucce_chaff() == ppr0);   // solo bengala: è un avvisatore infrarosso
    }
    // l'avvisatore guasto non dice niente
    {
        auto v = in_volo(true);
        v->nato_per_prova()->togli_reparti();
        v->prova_avvisatore_guasto(true);
        gira(*v, 1.0);
        const auto& s = v->aereo().stato();
        v->nato_per_prova()->prova_lancio("aim9l", {s.x - 3000.0, s.y, s.z}, {300.0, 0.0, 0.0});
        gira(*v, 1.5);
        CHECK_FALSE(v->avviso_lancio());
    }
}

TEST_CASE("contromisure nel volo: un Sidewinder di fianco portato via dai bengala del programma; il debriefing sa che cosa ha salvato l'aereo") {
    const auto prova = [](bool lancia, bool regola) {
        auto v = in_volo(regola, 3000.0, false, 1);
        v->nato_per_prova()->togli_reparti();
        v->prova_pannello("progr", 2), v->prova_pannello("salva", 0);   // quattro salve da una, ogni secondo
        gira(*v, 1.0);
        const auto& s = v->aereo().stato();
        v->nato_per_prova()->prova_lancio("aim9l", {s.x + 900.0, s.y + 2600.0, s.z}, {0.0, -300.0, 0.0});
        gira(*v, 1.0);
        if (lancia) v->passo(lancio(), DT);
        gira(*v, 12.0);
        return v;
    };
    const auto senza = prova(false, true), con = prova(true, true), spenta = prova(true, false);
    std::string esiti;
    for (const auto* q : {senza.get(), con.get(), spenta.get()})
        for (const auto& f : q->fuoco_nato()) esiti += "\n    " + f.arma + ": " + f.esito;
    INFO("senza bengala:" << coda_registro(*senza, 6) << "\ncon:" << coda_registro(*con, 6) << "\nesiti:" << esiti);
    CHECK(senza->rapporto_cm().sedotti == 0);
    CHECK((senza->danni() > 0 || nel_registro(*senza, "TI AVREBBERO ABBATTUTO")));
    CHECK(con->rapporto_cm().sedotti == 1);
    CHECK(con->danni() == 0);
    CHECK_FALSE(con->abbattuto());
    bool fatto = false;
    for (const auto& f : con->fatti_nato()) fatto = fatto || f.second.find("il cercatore segue un bengala") != std::string::npos;
    CHECK(fatto);
    // con la regola spenta le cartucce escono dal contatore e il missile arriva lo stesso
    CHECK((spenta->danni() > 0 || nel_registro(*spenta, "TI AVREBBERO ABBATTUTO")));   // alla 0.82.1 il soffio «rompeva» anche a 4 m (D56)
}

TEST_CASE("contromisure nel volo: il disturbatore contro l'I-HAWK. Emette solo se un radar in banda lo aggancia; chi lo ha addosso e chi ascolta lo mettono fra le prove; l'HAWK punta la sorgente e non molla") {
    VoloProva v(DATI);
    RegoleVolo r = v.regole();
    r.guasti_avionica = false;
    r.danni = 2;
    r.firma = 1000.0;   // così lo agganciano: qui si prova il disturbo, non la firma
    v.imposta_regole(r);
    v.armi_ferme(true);
    v.imposta_partenza(50.18, 9.80, 2500.0, 90.0);
    ComandiBanco k;
    k.volo.quota = true;
    v.passo(k, DT);
    v.prova_pannello("disturbo", 2);
    gira(v, 30.0);
    CHECK(v.contromisure().stato_disturbo() == StatoDisturbo::riscalda);
    CHECK(v.rapporto_cm().disturbo_s == 0.0);
    gira(v, 60.0);
    INFO("registro:" << coda_registro(v));
    const StatoBatteria st = v.difesa()->stato_batteria(0);
    MESSAGE("disturbatore: ha emesso per " << v.rapporto_cm().disturbo_s << " s, " << v.rapporto_cm().agganci_rotti << " agganci rotti; la batteria è in «" << std::string(nome_stato(st)) << "»");
    CHECK(v.rapporto_cm().disturbo_s > 5.0);
    CHECK(v.rapporto_cm().agganci_rotti >= 1);
    CHECK(fra_le_prove(v, "disturbo:radar:AN/MPQ-57 HPI"));
    // l'I-HAWK punta la sorgente del disturbo: l'aggancio rotto non gli toglie il bersaglio
    CHECK((st == StatoBatteria::lancio || st == StatoBatteria::aggancio));
    CHECK(v.strumenti().disturbo_pronto);
    bool visto = false;
    for (const auto& q : v.rapporto_cm().visto) visto = visto || q.find("il disturbo") != std::string::npos;
    CHECK(visto);
    // senza disturbatore, nello stesso volo, nessuna emissione e nessuna prova
    VoloProva w(DATI);
    w.imposta_regole(r);
    w.armi_ferme(true);
    w.imposta_partenza(50.18, 9.80, 2500.0, 90.0);
    w.passo(k, DT);
    gira(w, 90.0);
    CHECK(w.rapporto_cm().disturbo_s == 0.0);
    CHECK_FALSE(fra_le_prove(w, "disturbo:"));
    CHECK(w.impronta_cm() == 0);
}

TEST_CASE("contromisure nel volo: due corse uguali sono uguali bit per bit; un nastro con chaff, bengala e disturbatore rigiocato è fedele, col bit 60") {
    const auto corsa = [](RegistroComandi* reg, const RegistroComandi* da, std::vector<std::uint64_t>* controlli) {
        auto v = std::make_unique<VoloProva>(DATI);
        RegoleVolo r = v->regole();
        r.guasti_avionica = false;
        r.danni = 1;
        v->imposta_regole(r);
        v->guerra_aperta(true);
        v->imposta_partenza(50.18, 9.60, 1200.0, 90.0);
        for (int i = 0; i < 60 * 45; ++i) {
            ComandiBanco k;
            if (da) k = da->al_passo(static_cast<std::uint32_t>(i));
            else {
                k.volo.quota = i == 0;
                k.contromisure = i == 300 || i == 900 || i == 1500;
            }
            if (i == 1) {
                const auto& s = v->aereo().stato();
                v->nato_per_prova()->aggiungi_pezzo("gepard", s.x + 9000.0, s.y + 300.0, "pezzo di prova", 270.0);
            }
            v->passo(k, DT);
            if (reg) {
                reg->aggiungi(k, v->ultimo_brandeggio());
                if (reg->passi() % RegistroComandi::PASSI_CONTROLLO == 0) reg->controllo(v->impronta());
            }
            if (controlli && (i + 1) % RegistroComandi::PASSI_CONTROLLO == 0) controlli->push_back(v->impronta());
        }
        return v;
    };
    RegistroComandi reg;
    reg.testa.versione = PRIZRAK_VERSIONE;
    reg.testa.missione = "porta_aperta";
    const auto a = corsa(&reg, nullptr, nullptr), b = corsa(nullptr, nullptr, nullptr);
    CHECK(a->rapporto_cm().bengala >= 6);
    CHECK(a->impronta_cm() != 0);
    CHECK(a->impronta() == b->impronta());
    CHECK(a->impronta_cm() == b->impronta_cm());
    const RegistroComandi letto = RegistroComandi::da_byte(reg.in_byte());
    int tasti = 0;
    for (std::uint32_t i = 0; i < letto.passi(); ++i) tasti += letto.al_passo(i).contromisure ? 1 : 0;
    CHECK(tasti == 3);   // il bit 60 passa per i byte del file
    std::vector<std::uint64_t> rivisti;
    const auto c = corsa(nullptr, &letto, &rivisti);
    REQUIRE(letto.controlli().size() == rivisti.size());
    CHECK(rivisti.size() >= 4);
    CHECK(letto.controlli() == rivisti);
    CHECK(c->impronta() == a->impronta());
    CHECK(c->rapporto_cm().bengala == a->rapporto_cm().bengala);
}

// Le istantanee della consegna: girano solo con PRIZRAK_FOTO_083=cartella
TEST_CASE("contromisure foto: il bengala di notte da fuori, la cabina con l'avvisatore e i comandi, il debriefing, il nastro per la vista dall'alto (solo con PRIZRAK_FOTO_083)") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_083");
    if (!cartella) return;
    const std::string dove = cartella;
    const auto salva = [&](VoloProva& v, const std::string& nome) {
        Tela t;
        v.disegna(t, 1.0, {});
        t.salva_bmp(dove + "/" + nome + ".bmp", v.palette());
    };
    // il bengala di notte, da fuori
    {
        auto v = in_volo(true, 1500.0, true);
        v->nato_per_prova()->togli_reparti();
        v->prova_pannello("progr", 2), v->prova_pannello("salva", 1);
        gira(*v, 2.0);
        v->passo(lancio(), DT);
        gira(*v, 1.6);
        const auto& s = v->aereo().stato();
        v->prova_vista_soggetto({s.x - 60.0, s.y, s.z + 10.0}, 150.0);
        salva(*v, "bengala_di_notte_da_fuori");
        gira(*v, 1.0);
        const auto& s2 = v->aereo().stato();
        v->prova_vista_soggetto({s2.x - 150.0, s2.y, s2.z}, 260.0);
        salva(*v, "bengala_di_notte_da_lontano");
        v->prova_vista_soggetto({}, 0.0);
        CHECK(v->rapporto_cm().bengala >= 4);
    }
    // la cabina: la console destra con PUSK e DIST., la sinistra col pannello CONTROMISURE, la vista frontale con l'avviso
    {
        auto v = in_volo(true, 3000.0);
        v->nato_per_prova()->togli_reparti();
        v->prova_pannello("disturbo", 2);
        v->prova_pannello("progr", 3);
        gira(*v, 62.0);
        const auto& s = v->aereo().stato();
        v->nato_per_prova()->prova_lancio("aim9l", {s.x - 3500.0, s.y + 1500.0, s.z}, {300.0, 0.0, 0.0});
        gira(*v, 0.8);
        for (int i = 0; i < 40 && !v->strumenti().avviso_lancio; ++i) v->passo({}, DT);
        CHECK(v->strumenti().avviso_lancio);
        salva(*v, "cabina_avviso_di_lancio_frontale");
        ComandiBanco k;
        k.vista = "console_d";
        v->passo(k, DT);
        for (int i = 0; i < 40 && !v->strumenti().avviso_lancio; ++i) v->passo({}, DT);
        salva(*v, "cabina_console_destra_pusk_e_disturbo");
        k.vista = "console_s";
        v->passo(k, DT);
        salva(*v, "cabina_console_sinistra_contromisure");
    }
    // il debriefing di «Porta aperta» volata dal pilota di prova, che qui lancia un programma ogni venti secondi (il tasto è sul nastro: il nastro si rivede)
    {
        ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
        PilotaProva pilota;
        PilotaProva::regole(m.opzioni_gioco().regole);
        ComandiBanco c;
        c.conferma = true;
        m.passo(c, DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) {
            ComandiBanco k = pilota.comandi(m.volo());
            k.contromisure = i > 60 * 120 && i % (60 * 20) == 0;
            m.passo(k, DT);
        }
        REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
        const VoloProva::RapportoCM& rc = m.volo().rapporto_cm();
        MESSAGE("«Porta aperta» con le contromisure: " << rc.bengala << " bengala, " << rc.chaff << " chaff, " << rc.sedotti << " missili portati via, disturbatore " << rc.disturbo_s << " s, " << rc.agganci_rotti
                                                      << " agganci rotti, " << rc.avvisi << " avvisi di lancio, visto " << rc.visto.size() << " volte; impronta " << m.volo().impronta());
        m.pagina_debriefing(0);
        Tela t;
        m.disegna(t, 0.0, {});
        t.salva_bmp(dove + "/debriefing_contromisure.bmp", m.palette());
        m.registro().salva(dove + "/porta_aperta_con_contromisure.prz");
        CHECK(rc.bengala > 0);
    }
}
