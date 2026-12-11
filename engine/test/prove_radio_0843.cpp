#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

#include "doctest.h"
#include "grafica/cockpit.hpp"
#include "grafica/tela.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "segnali.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Correzione 0.84.3 (regola radio_0843): la radio di soccorso sul pannello. La leva SOCCORSO del pannello RADIO ha tre posizioni (spento,
// ascolto, ascolto e trasmissione) e un clic gira fra le tre; il tasto 5 delle manette parla su 121,5 solo e sempre con la leva su
// trasmissione; la frase la sceglie il gioco e da soli è MAYDAY; la cabina mostra prima la frase pronta, e i segnali riconosciuti stanno su una
// o due righe. Qui il volo vero senza intercettori; le prove coi caccia accanto stanno in prove_segnali_volo.cpp. Le istantanee della consegna
// escono con PRIZRAK_FOTO_0843=cartella.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;

// 0.85: `avvisi_085` spento è il vetro della 0.84.3, con l'a capo automatico degli avvisi (dalla 0.85, regola conflitto_085, ogni avviso ha le
// sue righe corte: prove_avvisi_hud.cpp). Un gioco di prima della 0.84.3 non ha né l'una né l'altra regola
std::unique_ptr<VoloProva> in_volo(bool regola, double lat = 50.0, double lon = 7.6, bool avvisi_085 = true) {
    auto v = std::make_unique<VoloProva>(DATI);
    RegoleVolo r = v->regole();
    r.radio_0843 = regola;
    r.conflitto_085 = r.conflitto_085 && regola && avvisi_085;
    r.guasti_avionica = false;
    v->imposta_regole(r);
    v->armi_ferme(true);
    v->imposta_ora(11.0 * 3600.0);
    v->imposta_partenza(lat, lon, 3500.0, 0.0);
    v->imposta_sole(290, 11.0, lat, lon);
    ComandiBanco k;
    k.volo.quota = true;
    v->passo(k, DT);
    for (int i = 0; i < 200; ++i) v->passo({}, DT);   // il cielo, l'etere e chi reagisce nascono nei primi secondi
    return v;
}
int nel_registro(const VoloProva& v, const std::string& s) {
    return static_cast<int>(std::count_if(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; }));
}
bool nel_verbale(const VoloProva& v, const std::string& s) {
    for (const RigaVerbale& r : v.verbale_segnali())
        if (r.testo().find(s) != std::string::npos) return true;
    return false;
}
// un clic vero sulla leva SOCCORSO: il punto dello schermo, come sta sul nastro
ComandiBanco clic_soccorso(const VoloProva& v) {
    const Rettangolo z = v.cockpit().zona("console_s", "radio");
    REQUIRE(z.w > 0);
    ComandiBanco q;
    q.clic = {ClicSchermo::Tipo::sinistro, z.x + 324, z.y + 46};
    return q;
}
ComandiBanco vista(const char* id) {
    ComandiBanco q;
    q.vista = id;
    return q;
}
void tasto_radio(VoloProva& v) {
    ComandiBanco z;
    v.prova_comando("man_radio", z);
}
// le righe della zona degli avvisi dell'ultimo disegno, dall'alto in basso
std::vector<VoloProva::ScrittaHud> righe_avvisi(const VoloProva& v) {
    std::vector<VoloProva::ScrittaHud> r;
    for (const auto& q : v.scritte_hud())
        if (q.zona == 'w') r.push_back(q);
    std::sort(r.begin(), r.end(), [](const auto& a, const auto& b) { return a.r.y < b.r.y; });
    return r;
}
void foto(VoloProva& v, const char* nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_0843");
    if (!c) return;
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
}
// le luci di formazione accese e spente a ritmo regolare, un secondo e un secondo, finché la cabina dice che cosa ha riconosciuto: «non posso
// eseguire». Si ferma lì, con l'avviso ancora sul vetro
bool luci_regolari(VoloProva& v) {
    bool accese = false;
    for (int n = 0; n < 60 * 14; ++n) {
        if (n % 60 == 0 && n < 60 * 10) accese = !accese, v.prova_luci_formazione(accese);
        v.passo({}, DT);
        if (nel_registro(v, "SEGNALE: NON POSSO ESEGUIRE (LUCI A RITMO REGOLARE)") > 0) return true;
    }
    return false;
}
}  // namespace

TEST_CASE("radio 0.84.3: la leva SOCCORSO ha tre posizioni e un clic gira fra le tre; sta dov'era e grande com'era; a regola spenta ha le due di prima") {
    CHECK(RegoleVolo{}.radio_0843);
    // lo stesso rettangolo nelle due tabelle: i clic dei nastri cadono sulla stessa leva
    const auto trova = [](const std::vector<Cockpit::ElementoPannello>& t) {
        const auto it = std::find_if(t.begin(), t.end(), [](const auto& e) { return e.id == "soccorso"; });
        REQUIRE(it != t.end());
        return *it;
    };
    const auto ora = trova(Cockpit::elementi()), allora = trova(Cockpit::elementi_0830());
    CHECK(ora.x == allora.x);
    CHECK(ora.y == allora.y);
    CHECK(ora.w == allora.w);
    CHECK(ora.h == allora.h);
    CHECK(ora.posizioni == 3);
    CHECK(allora.posizioni == 2);
    CHECK(ora.iniziale == 1);   // si parte in ascolto, come prima
    {
        auto v = in_volo(true);
        v->passo(vista("console_s"), DT);
        REQUIRE(v->vista() == "console_s");
        CHECK(v->posizione_comando("soccorso") == 1);
        CHECK(v->radio_leva_soccorso() == 1);
        v->passo(clic_soccorso(*v), DT);
        CHECK(v->posizione_comando("soccorso") == 2);
        CHECK(nel_registro(*v, "SOCCORSO: ASCOLTO E TRASMISSIONE, IL TASTO 5 PARLA SU 121,5") == 1);
        CHECK(v->avviso_breve() == std::vector<std::string>{"SOCCORSO 121,5:", "TRASMISSIONE"});
        v->passo(clic_soccorso(*v), DT);
        CHECK(v->posizione_comando("soccorso") == 0);
        CHECK(nel_registro(*v, "SOCCORSO: SPENTO") == 1);
        v->passo(clic_soccorso(*v), DT);
        CHECK(v->posizione_comando("soccorso") == 1);
        CHECK(nel_registro(*v, "SOCCORSO: ASCOLTO DEL 121,5") == 1);
        // la posizione si legge sul pannello: le tre scritte accanto alla leva, in ogni posizione
        for (int p = 0; p < 3; ++p) {
            v->prova_leva_soccorso(p);
            int viste = 0;
            for (const auto& q : v->cockpit().impagina("console_s", v->strumenti()))
                if (q.pannello == "radio" && (q.testo == "SPE" || q.testo == "ASC" || q.testo == "TRASM")) ++viste;
            CHECK(viste == 3);
        }
    }
    {
        auto v = in_volo(false);
        v->passo(vista("console_s"), DT);
        CHECK(v->posizione_comando("soccorso") == 1);
        v->passo(clic_soccorso(*v), DT);
        CHECK(v->posizione_comando("soccorso") == 0);
        v->passo(clic_soccorso(*v), DT);
        CHECK(v->posizione_comando("soccorso") == 1);
        v->passo(clic_soccorso(*v), DT);
        CHECK(v->posizione_comando("soccorso") == 0);
        CHECK(nel_registro(*v, "SOCCORSO:") == 0);
        // e si disegna com'era: SOCCORSO sopra, ASCOLTO sotto, nessuna delle tre posizioni scritte
        int nuove = 0, ascolto = 0;
        for (const auto& q : v->cockpit().impagina("console_s", v->strumenti())) {
            if (q.pannello != "radio") continue;
            nuove += q.testo == "SPE" || q.testo == "ASC" || q.testo == "TRASM" || q.testo == "GUARDIA";
            ascolto += q.testo == "ASCOLTO";
        }
        CHECK(nuove == 0);
        CHECK(ascolto == 1);
    }
}

TEST_CASE("radio 0.84.3 nel volo, senza nessuno accanto: con la leva su trasmissione il tasto 5 dice MAYDAY su 121,5, una volta; su ascolto o spenta parla sul canale scelto; con SILENZIO alzata non emette") {
    auto vp = in_volo(true);
    VoloProva& v = *vp;
    REQUIRE(v.reazione());
    REQUIRE_FALSE(v.reazione()->intercettore_accanto());
    // SILENZIO alzata (com'è di serie): niente, in nessuna posizione
    v.prova_leva_soccorso(2);
    tasto_radio(v);
    CHECK(nel_registro(v, "RADIO: SILENZIO INSERITO") == 1);
    CHECK(nel_registro(v, "RADIO 121,5") == 0);
    // SILENZIO giù, radio accesa
    v.radio_leve(true, false, 2);
    // leva su ascolto: il tasto parla sul canale scelto, come ha sempre fatto
    v.prova_leva_soccorso(1);
    tasto_radio(v);
    v.passo({}, DT);
    CHECK(nel_registro(v, "RADIO 121,5") == 0);
    // leva spenta: lo stesso
    v.prova_leva_soccorso(0);
    tasto_radio(v);
    v.passo({}, DT);
    CHECK(nel_registro(v, "RADIO 121,5") == 0);
    CHECK_FALSE(v.prove().ha_chiave("radio:soccorso"));
    // leva su trasmissione: MAYDAY, la frase che si può dire da soli
    v.prova_leva_soccorso(2);
    CHECK(v.frase_pronta_hud() == "121,5: MAYDAY");
    tasto_radio(v);
    v.passo({}, DT);
    CHECK(nel_registro(v, "RADIO 121,5: MAYDAY, MAYDAY") == 1);
    CHECK(v.avviso_breve() == std::vector<std::string>{"DETTO SU 121,5:", "MAYDAY, MAYDAY"});
    CHECK(nel_verbale(v, "chiama su 121,5: «MAYDAY, MAYDAY», senza un intercettore accanto"));
    // sull'Hunsrück le stazioni della frequenza d'emergenza la ricevono: una voce registrata è una prova, come nella 0.84.2
    CHECK(v.prove().ha_chiave("radio:soccorso"));
    CHECK(v.prove().ha(4, ParteProva::nato));
    // il tasto un'altra volta: detto una volta è detto
    for (int i = 0; i < 300; ++i) v.passo({}, DT);
    CHECK(v.frase_pronta_hud() == "121,5: GIÀ DETTO");
    tasto_radio(v);
    v.passo({}, DT);
    CHECK(nel_registro(v, "RADIO 121,5: MAYDAY, MAYDAY") == 1);
    CHECK(nel_registro(v, "RADIO 121,5: «MAYDAY, MAYDAY» GIÀ DETTO") == 1);
    CHECK(v.avviso_breve() == std::vector<std::string>{"121,5: MAYDAY", "GIÀ DETTO"});
    // nessuna conseguenza nuova: nessun caccia si è mosso per questo, nessuno ha sparato
    CHECK_FALSE(v.schiantato());
    // a radio spenta (volume a zero) il tasto non dice niente, e la cabina non promette niente
    v.radio_leve(true, false, 0);
    v.prova_leva_soccorso(2);
    CHECK(v.frase_pronta_hud().empty());
    // a regola spenta, da soli, il tasto fa quello della 0.84.2: sul canale scelto
    auto vecchio = in_volo(false);
    vecchio->radio_leve(true, false, 2);
    tasto_radio(*vecchio);
    vecchio->passo({}, DT);
    CHECK(nel_registro(*vecchio, "RADIO 121,5") == 0);
    CHECK(vecchio->frase_pronta_hud().empty());
    CHECK(vecchio->radio_leva_soccorso() == 1);
}

TEST_CASE("radio 0.84.3, la cabina: la frase pronta sta sull'ultima riga della zona degli avvisi, e il segnale riconosciuto su due righe corte invece di quattro; tutto dentro la zona") {
    // ogni riga corta sta in sedici lettere, e sono al più due
    for (const Gesto g : {Gesto::dondolio, Gesto::luci_regolari, Gesto::luci_irregolari, Gesto::luci_confuse}) {
        const auto righe = righe_segnale_cabina(g);
        CHECK(righe.size() >= 1);
        CHECK(righe.size() <= 2);
        for (const std::string& s : righe) CHECK(conta_lettere(s) <= VoloProva::AVVISO_LETTERE);
        // prima: l'a capo automatico della stessa frase
        CHECK(righe_avviso(nome_segnale_cabina(g), VoloProva::AVVISO_LETTERE, VoloProva::AVVISO_RIGHE).size() >= 2);
    }
    CHECK(righe_avviso(nome_segnale_cabina(Gesto::luci_regolari), VoloProva::AVVISO_LETTERE, VoloProva::AVVISO_RIGHE).size() == 4);
    // --- prima (regola spenta): quattro righe strette ---
    {
        auto v = in_volo(false);
        REQUIRE(luci_regolari(*v));
        Tela t;
        v->disegna(t, 1.0, {});
        const auto righe = righe_avvisi(*v);
        CHECK(righe.size() == 4);
        CHECK(v->avviso_breve().size() == 2);   // le righe corte ci sono, ma a regola spenta il vetro non le usa
        foto(*v, "cabina_segnale_prima");
    }
    // --- dopo ---
    auto vp = in_volo(true);
    VoloProva& v = *vp;
    REQUIRE(luci_regolari(v));   // il registro tiene la frase intera
    CHECK(v.avviso_breve() == std::vector<std::string>{"SEGNALE DATO:", "NON POSSO"});
    Tela t;
    v.disegna(t, 1.0, {});
    const VoloProva::ZoneHud zone = VoloProva::zone_hud(v.vetro_hud());
    const auto dentro = [&](const Rettangolo& r) { return r.x >= zone.avvisi.x && r.y >= zone.avvisi.y && r.x + r.w <= zone.avvisi.x + zone.avvisi.w && r.y + r.h <= zone.avvisi.y + zone.avvisi.h; };
    auto righe = righe_avvisi(v);
    REQUIRE(righe.size() == 2);
    CHECK(righe[0].testo == "SEGNALE DATO:");
    CHECK(righe[1].testo == "NON POSSO");
    for (const auto& q : righe) CHECK(dentro(q.r));
    CHECK(righe[1].r.y >= zone.avvisi.y + zone.avvisi.h - 10);   // l'ultima riga del vetro
    foto(v, "cabina_segnale_dopo");
    // con la leva su trasmissione e SILENZIO giù l'ultima riga è la frase pronta, e il segnale le sta sopra: tre righe, tutte nella zona
    v.radio_leve(true, false, 2);
    v.prova_leva_soccorso(2);
    v.disegna(t, 1.0, {});
    righe = righe_avvisi(v);
    REQUIRE(righe.size() == 3);
    CHECK(righe[0].testo == "SEGNALE DATO:");
    CHECK(righe[1].testo == "NON POSSO");
    CHECK(righe[2].testo == "121,5: MAYDAY");   // senza un intercettore accanto il «non posso» non resta: da soli si dice MAYDAY
    for (const auto& q : righe) CHECK(dentro(q.r));
    foto(v, "cabina_segnale_e_frase_pronta");
}

TEST_CASE("radio 0.84.3: la frase pronta, caso per caso, e che cosa dice la leva SILENZIO") {
    auto vp = in_volo(true);
    VoloProva& v = *vp;
    // di serie: leva su ascolto, niente riga
    CHECK(v.frase_pronta_hud().empty());
    {
        Tela t;
        v.disegna(t, 1.0, {});
        CHECK(righe_avvisi(v).empty());
    }
    // leva su trasmissione, ma SILENZIO alzata: la cabina dice perché il tasto non parlerebbe
    v.prova_leva_soccorso(2);
    CHECK(v.frase_pronta_hud() == "121,5: SILENZIO");
    v.radio_leve(true, false, 2);
    v.prova_leva_soccorso(2);
    CHECK(v.frase_pronta_hud() == "121,5: MAYDAY");
    Tela t;
    v.disegna(t, 1.0, {});
    const VoloProva::ZoneHud zone = VoloProva::zone_hud(v.vetro_hud());
    auto righe = righe_avvisi(v);
    REQUIRE(righe.size() == 1);
    CHECK(righe[0].testo == "121,5: MAYDAY");
    CHECK(righe[0].r.x >= zone.avvisi.x);
    CHECK(righe[0].r.x + righe[0].r.w <= zone.avvisi.x + zone.avvisi.w);
    CHECK(righe[0].r.y >= zone.avvisi.y + zone.avvisi.h - 10);
    CHECK(righe[0].r.y + righe[0].r.h <= zone.avvisi.y + zone.avvisi.h);
    foto(v, "cabina_frase_pronta_da_soli");
    // un avviso lungo le sta sopra e resta nella zona: non scende sulla frase e non sale nel tiro. Dalla 0.85 (regola conflitto_085) un avviso
    // ha due righe al più, anche questo che la tabella non conosce; col vetro della 0.84.3 andava a capo da sé, in quattro righe al più
    for (const bool avvisi_085 : {true, false}) {
        CAPTURE(avvisi_085);
        auto qp = in_volo(true, 50.0, 7.6, avvisi_085);
        VoloProva& q = *qp;
        q.radio_leve(true, false, 2);
        q.prova_leva_soccorso(2);
        q.prova_avviso("UN AVVISO MOLTO LUNGO CHE DA SOLO PRENDEREBBE TUTTE E CINQUE LE RIGHE DELLA ZONA DEGLI AVVISI E ANCHE DI PIÙ, MOLTO DI PIÙ");
        q.disegna(t, 1.0, {});
        righe = righe_avvisi(q);
        REQUIRE(righe.size() == (avvisi_085 ? 3 : 5));
        CHECK(righe.back().testo == "121,5: MAYDAY");
        for (std::size_t i = 0; i < righe.size(); ++i) {
            CHECK(righe[i].r.y >= zone.avvisi.y);
            CHECK(righe[i].r.y + righe[i].r.h <= zone.avvisi.y + zone.avvisi.h);
            if (i > 0) CHECK(righe[i].r.y >= righe[i - 1].r.y + righe[i - 1].r.h);
        }
    }
    // a regola spenta la riga non c'è, e l'avviso ha le sue cinque righe
    auto vecchio = in_volo(false);
    vecchio->radio_leve(true, false, 2);
    vecchio->prova_avviso("UN AVVISO MOLTO LUNGO CHE DA SOLO PRENDEREBBE TUTTE E CINQUE LE RIGHE DELLA ZONA DEGLI AVVISI E ANCHE DI PIÙ, MOLTO DI PIÙ");
    vecchio->disegna(t, 1.0, {});
    righe = righe_avvisi(*vecchio);
    CHECK(righe.size() == 5);
    CHECK(righe.back().testo != "121,5: MAYDAY");
}

TEST_CASE("radio 0.84.3: un nastro registrato coi clic sulla leva a due posizioni (com'era fino alla 0.84.2) si rigioca fedele") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.opzioni_gioco().regole.radio_0843 = false;   // come il gioco della 0.84.2
    m.opzioni_gioco().regole.portata_01012 = false;   // 0.102.1: e coi radar d'allora (un nastro di prima spegne anche questa regola)
    ComandiBanco inv;
    inv.conferma = true;
    m.passo(inv, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    VoloProva& v = m.volo();
    m.passo(vista("console_s"), DT);
    for (int i = 0; i < 60; ++i) m.passo({}, DT);
    REQUIRE(v.vista() == "console_s");
    // tre clic sulla leva SOCCORSO: ascolto, spento, ascolto, spento
    for (const int attesa : {0, 1, 0}) {
        m.passo(clic_soccorso(v), DT);
        CHECK(v.posizione_comando("soccorso") == attesa);
        for (int i = 0; i < 30; ++i) m.passo({}, DT);
    }
    m.passo(clic_soccorso(v), DT);
    CHECK(v.posizione_comando("soccorso") == 1);
    // la leva SILENZIO giù, e il tasto 5 delle manette, col mouse dov'è sull'impugnatura
    const Rettangolo z = v.cockpit().zona("console_s", "radio");
    ComandiBanco sil;
    sil.clic = {ClicSchermo::Tipo::sinistro, z.x + 372, z.y + 46};
    m.passo(sil, DT);
    REQUIRE(v.posizione_comando("silenzio") == 0);
    const Rettangolo man = v.cockpit().zona("console_s", "manette");
    const StrumentiVolo sv = v.strumenti();
    ComandiBanco tasto;
    bool trovato = false;
    for (int y = man.y; y < man.y + man.h && !trovato; ++y)
        for (int x = man.x; x < man.x + man.w && !trovato; ++x)
            if (v.cockpit().comando_sotto("console_s", x, y, &sv).id == "man_radio") trovato = true, tasto.clic = {ClicSchermo::Tipo::sinistro, x + 1, y + 1};
    REQUIRE(trovato);
    m.passo(tasto, DT);
    for (int i = 0; i < 60 * 20; ++i) m.passo({}, DT);
    // con la leva a due posizioni, da soli, il tasto non ha mai parlato su 121,5
    CHECK(nel_registro(v, "RADIO 121,5") == 0);
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    // il nastro com'è scritto da una 0.84.2: la versione in testa spegne la regola
    RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    nastro.testa.versione = "0.84.2";
    ScenaReplay r(DATI, RegistroComandi::da_byte(nastro.in_byte()));
    r.completa();
    CHECK_FALSE(r.divergenza());
}
