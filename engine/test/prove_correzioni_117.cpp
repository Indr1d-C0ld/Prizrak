#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "disposizioni.hpp"
#include "doctest.h"
#include "fatti_sortita.hpp"
#include "geometria_schermo.hpp"
#include "giudizio.hpp"
#include "interprete_clic.hpp"
#include "libretto.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 117, i difetti di prima corretti nella 1.9.0: un volo non eredita niente da quello prima nella stessa partita; «CHIUDI IL VOLO» dalla pausa va sul
// nastro; l'autodifesa non conta il fuoco su un altro aereo; ESCI DAL GIOCO vale anche in un volo ripreso

namespace {
const std::string DATI_C117 = PRIZRAK_DATI;
constexpr double DT_C117 = 1.0 / 60.0;
using Fase = ScenaMissione::Fase;

std::unique_ptr<ScenaMissione> partita() { return std::make_unique<ScenaMissione>(DATI_C117, DATI_C117 + "/missioni/porta_aperta.toml"); }

ComandiBanco solo(bool ComandiBanco::* tasto) {
    ComandiBanco c;
    c.*tasto = true;
    return c;
}

void avanti(ScenaMissione& m, int passi, const ComandiBanco& c = {}) {
    for (int i = 0; i < passi && m.fase() == Fase::volo; ++i) m.passo(c, DT_C117);
}

// Dalla scheda degli ordini al volo come chi gioca: l'ordine alla sua situazione di serie, il briefing, il decollo
void decolla_da_scheda(ScenaMissione& m, const std::string& missione) {
    for (int i = 0; i < 10 && m.fase() == Fase::debriefing; ++i) m.passo(i % 2 ? ComandiBanco{} : solo(&ComandiBanco::conferma), DT_C117);
    REQUIRE(m.fase() == Fase::scelta);
    int k = -1;
    for (int i = 0; i < static_cast<int>(m.ordini().size()); ++i)
        if (std::filesystem::path(m.ordini()[static_cast<std::size_t>(i)].file).stem() == missione) k = i;
    REQUIRE(k >= 0);
    m.imposta_situazione(m.ordini()[static_cast<std::size_t>(k)].conflitto.di_serie);
    m.scegli_ordine(k);
    m.passo(solo(&ComandiBanco::conferma), DT_C117);
    REQUIRE(m.fase() == Fase::volo);
}

std::string riga_del_volo(const ScenaMissione& m) {
    FattiSortita f = m.fatti_sortita();
    f.quando.reset(), f.nastro.reset();   // l'ora del computer e il nome del file
    return in_riga(f).in_testo();
}

std::string penalita_del_volo(const ScenaMissione& m) {
    std::string r;
    if (const auto& g = m.missione().giudizio_del_gradino())
        for (const Penalita& p : g->penalita) r += p.riga() + "\n";
    return r;
}

std::string registro_del_volo(const ScenaMissione& m) {
    std::string r;
    for (const auto& v : m.volo().registro()) r += std::to_string(v.t) + " " + v.testo + "\n";
    return r;
}

void stesso_volo(const ScenaMissione& a, const ScenaMissione& b) {
    REQUIRE(a.fase() == Fase::debriefing);
    REQUIRE(b.fase() == Fase::debriefing);
    CHECK(a.registro().passi() == b.registro().passi());
    CHECK(a.registro().testa.impronta_finale == b.registro().testa.impronta_finale);
    CHECK(a.missione().fine() == b.missione().fine());
    CHECK(a.missione().esito() == b.missione().esito());
    CHECK(a.missione().voto() == b.missione().voto());
    CHECK(penalita_del_volo(a) == penalita_del_volo(b));
    CHECK(riga_del_volo(a) == riga_del_volo(b));
    CHECK(registro_del_volo(a) == registro_del_volo(b));
    CHECK(a.stato_teatro().in_testo() == b.stato_teatro().in_testo());
}

// `dal_secondo_giro`: con la guerra già avanti il primo giro dell'analisi calcola il seme della sortita con l'ora del foglio, non con quella della guerra;
// dal decollo dopo è giusto. È un difetto di prima, della lettura e non del volo (nella consegna del nodo 117): qui si guarda il volo
bool nastro_fedele(const ScenaMissione& m, bool dal_secondo_giro = false) {
    ScenaReplay r(DATI_C117, RegistroComandi::da_byte(m.registro().in_byte()));
    if (dal_secondo_giro) r.dal_vivo().decolla();
    r.completa();
    if (r.divergenza()) return false;
    r.salta(r.durata());
    r.completa();
    return r.dal_vivo().fase() == Fase::debriefing && r.dal_vivo().missione().fine() == m.missione().fine();
}

// Comandi a caso ma sempre gli stessi: la torretta, la lista, le baie, lo sgancio, il cannone, i quadri. Chi li dà lascia le mani dove capita: il volo
// finisce col grilletto tenuto, la torretta che insegue, il filtro della lista cambiato
struct Mani {
    std::uint64_t s;
    double x = 0.0, y = 0.0;
    int bx = 0, by = 0;
    bool arma = false, scatto = false, grilletto = false;
    std::uint64_t n() {
        s += 0x9E3779B97F4A7C15ull;
        std::uint64_t z = s;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull, z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    bool uno_su(std::uint64_t q) { return n() % q == 0; }
    ComandiBanco passo(const VoloProva& v) {
        ComandiBanco c;
        if (uno_su(x != 0.0 ? 20 : 300)) x = x != 0.0 ? 0.0 : static_cast<double>(n() % 7) * 0.1 - 0.3;
        const auto& st = v.aereo().stato();
        y = st.z - v.terreno().quota(st.x, st.y) < 400.0 ? 0.2 : 0.0;
        c.volo.cloche_analogica = c.volo.manetta_analogica = true, c.volo.cloche_x = y > 0.0 ? 0.0 : x, c.volo.cloche_y = y, c.volo.manetta = 0.9;
        c.volo.orizzonte = x == 0.0 && y == 0.0 && uno_su(100);
        if (uno_su(50)) bx = static_cast<int>(n() % 3) - 1, by = static_cast<int>(n() % 3) - 1;
        c.brandeggio.dir_x = bx, c.brandeggio.dir_y = by;
        for (bool* q : {&c.campo_stretto, &c.campo_largo, &c.asservire, &c.aggancio, &c.torretta, &c.baie, &c.laser, &c.sgancio, &c.sportello, &c.canale, &c.pagina_stato, &c.mfd_attivo, &c.autentica, &c.contromisure}) *q = uno_su(120);
        if (uno_su(80)) c.bersaglio = uno_su(2) ? 1 : -1;
        if (uno_su(30)) c.mfd_tasto = static_cast<int>(n() % 10);
        if (uno_su(40)) arma = !arma;
        if (uno_su(40)) scatto = !scatto;
        if (uno_su(40)) grilletto = !grilletto;
        c.grilletto_arma = arma, c.primo_scatto = scatto, c.grilletto = grilletto;
        return c;
    }
};
}  // namespace

// --- A1: il volo dopo ---

TEST_CASE("correzioni 1.9.0: la seconda sortita della stessa partita è la stessa di una partita nuova dallo stesso stato del teatro") {
    // A e B sono «Porta aperta» col pilota di prova fino a 40 s dopo la sua bomba: nella stessa partita la bomba di B è la seconda
    const auto col_pilota = [](std::vector<ScenaMissione*> chi) {
        std::vector<PilotaProva> pilota(chi.size());
        int primo = -1;
        for (int i = 0, coda = 0; i < 60 * 420 && coda < 60 * 40 && chi[0]->fase() == Fase::volo; ++i) {
            for (std::size_t k = 0; k < chi.size(); ++k) chi[k]->passo(pilota[k].comandi(chi[k]->volo(), chi[k]->missione()), DT_C117);
            coda += chi[0]->volo().armi_lasciate() > 0;
            if (primo < 0 && chi.size() == 2 && chi[0]->impronta() != chi[1]->impronta()) primo = i;
        }
        CHECK(primo == -1);   // il passo in cui i due voli si separano
        for (ScenaMissione* m : chi) m->passo(solo(&ComandiBanco::fine_missione), DT_C117);
    };
    auto stessa = partita();
    stessa->apri_scelta();
    PilotaProva::regole(stessa->opzioni_gioco().regole);
    decolla_da_scheda(*stessa, "porta_aperta");
    col_pilota({stessa.get()});
    REQUIRE(stessa->fase() == Fase::debriefing);
    CHECK(stessa->volo().armi_lasciate() == 1);
    auto nuova = partita();
    nuova->apri_scelta();
    PilotaProva::regole(nuova->opzioni_gioco().regole);
    nuova->imposta_stato(stessa->stato_teatro());
    decolla_da_scheda(*stessa, "porta_aperta");
    decolla_da_scheda(*nuova, "porta_aperta");
    CHECK(stessa->impronta() == nuova->impronta());
    CHECK(stessa->volo().armi_lasciate() == 0);
    col_pilota({stessa.get(), nuova.get()});
    stesso_volo(*stessa, *nuova);
    CHECK(stessa->fatti_sortita().lasciate == 1);
    CHECK(registro_del_volo(*stessa).find("N. 2") == std::string::npos);
    CHECK(nastro_fedele(*stessa));
}

TEST_CASE("correzioni 1.9.0: la bomba di un volo non la paga il voto di quello dopo") {
    // fino alla 1.8.0 il secondo volo, cinque secondi in guerra fredda senza toccare niente, prendeva 1: «arma usata in guerra fredda»
    const auto cinque_secondi = [](ScenaMissione& m) {
        m.imposta_gradino(Gradino::guerra_fredda);
        m.decolla();
        avanti(m, 300);
        m.passo(solo(&ComandiBanco::fine_missione), DT_C117);
        REQUIRE(m.fase() == Fase::debriefing);
    };
    auto stessa = partita();
    PilotaProva::regole(stessa->opzioni_gioco().regole);
    stessa->decolla();
    PilotaProva pilota;
    for (int i = 0; i < 60 * 420 && stessa->volo().armi_lasciate() == 0 && stessa->fase() == Fase::volo; ++i) stessa->passo(pilota.comandi(stessa->volo(), stessa->missione()), DT_C117);
    avanti(*stessa, 60);
    stessa->passo(solo(&ComandiBanco::fine_missione), DT_C117);
    REQUIRE(stessa->volo().armi_lasciate() == 1);
    CHECK(stessa->fatti_sortita().lasciate == 1);
    cinque_secondi(*stessa);
    auto nuova = partita();
    PilotaProva::regole(nuova->opzioni_gioco().regole);
    cinque_secondi(*nuova);
    CHECK(stessa->fatti_sortita().lasciate == 0);
    CHECK(penalita_del_volo(*stessa) == "");
    CHECK(penalita_del_volo(*nuova) == "");
    CHECK(stessa->missione().voto() == nuova->missione().voto());
    CHECK(nuova->missione().voto() == 2);
}

TEST_CASE("correzioni 1.9.0: chi finisce un volo col grilletto tenuto, la torretta che insegue e i quadri cambiati ricomincia il volo dopo da capo") {
    struct Giro { const char *a, *b; std::uint64_t seme_a, seme_b; };
    for (const Giro& g : {Giro{"porta_aperta", "cavalleria_a_terra", 102, 502}, Giro{"colonna_hersfeld", "zona_stretta", 105, 505}, Giro{"zona_stretta", "porta_aperta", 7, 11}}) {
        CAPTURE(g.a);
        CAPTURE(g.seme_a);
        auto stessa = partita();
        stessa->apri_scelta();
        stessa->opzioni_gioco().regole.partenza_in_volo = true, stessa->opzioni_gioco().regole.danni = 2, stessa->opzioni_gioco().regole.schianto = false;
        decolla_da_scheda(*stessa, g.a);
        Mani prima{g.seme_a};
        for (int i = 0; i < 60 * 40 && stessa->fase() == Fase::volo; ++i) stessa->passo(prima.passo(stessa->volo()), DT_C117);
        // l'ultimo passo, con le mani sui comandi
        ComandiBanco tenuti = prima.passo(stessa->volo());
        tenuti.grilletto_arma = tenuti.primo_scatto = tenuti.grilletto = tenuti.fine_missione = true;
        for (int i = 0; i < 1200 && stessa->fase() == Fase::volo; ++i) stessa->passo(tenuti, DT_C117);
        REQUIRE(stessa->fase() == Fase::debriefing);
        auto nuova = partita();
        nuova->apri_scelta();
        nuova->opzioni_gioco().regole = stessa->opzioni_gioco().regole;
        nuova->imposta_stato(stessa->stato_teatro());
        decolla_da_scheda(*stessa, g.b);
        decolla_da_scheda(*nuova, g.b);
        Mani dopo{g.seme_b};
        int primo = -1;
        for (int i = 0; i < 60 * 60 && stessa->fase() == Fase::volo && nuova->fase() == Fase::volo; ++i) {
            const ComandiBanco c = dopo.passo(nuova->volo());
            stessa->passo(c, DT_C117), nuova->passo(c, DT_C117);
            if (primo < 0 && stessa->impronta() != nuova->impronta()) primo = i;
        }
        CHECK(primo == -1);
        avanti(*stessa, 1200, solo(&ComandiBanco::fine_missione)), avanti(*nuova, 1200, solo(&ComandiBanco::fine_missione));
        stesso_volo(*stessa, *nuova);
        MESSAGE(std::string(g.a), " e poi ", std::string(g.b), ": armi ", nuova->volo().armi_lasciate(), ", colpi ", nuova->volo().rapporto_cannone().colpi, ", fine ", static_cast<int>(nuova->missione().fine()));
        CHECK(nastro_fedele(*stessa, true));
    }
}

TEST_CASE("correzioni 1.9.0: dopo un ammaraggio il volo dopo non è già in acqua") {
    auto m = partita();
    m->opzioni_gioco().regole.danni = 2;
    m->decolla();
    // il lago di Kelbra (prove_suolo.cpp): 3,5 km d'acqua, prua 60, muso alto e poca discesa
    VoloProva& v = m->volo();
    double x = 0.0, y = 0.0, lat = 0.0, lon = 0.0;
    v.terreno().metri(51.4365, 10.9973, x, y);
    v.terreno().gradi(x - 0.8660254 * 1400.0, y - 0.5 * 1400.0, lat, lon);
    v.imposta_partenza_quota(lat, lon, v.terreno().quota(x, y) + 10.0, 60.0, 290.0, 800.0);
    ComandiBanco c;
    c.volo.cloche_analogica = c.volo.manetta_analogica = true;
    for (int i = 0; i < 60 * 150 && m->fase() == Fase::volo; ++i) {
        const auto& s = v.aereo().stato();
        const double scende = -v.aereo().verso_mondo({s.u, s.v, s.w})[2];
        c.volo.cloche_y = v.acqua_classe() < 0 ? std::clamp((scende - 1.5) * 0.1, -0.5, 0.5) : 0.0;
        m->passo(c, DT_C117);
    }
    REQUIRE(m->fase() == Fase::debriefing);
    REQUIRE(m->missione().fine() == FineMissione::ammaraggio);
    m->decolla();
    CHECK(v.acqua_classe() == -1);
    CHECK_FALSE(v.galleggia());
    CHECK_FALSE(v.affondato());
    avanti(*m, 60 * 6);
    m->passo(solo(&ComandiBanco::fine_missione), DT_C117);
    REQUIRE(m->fase() == Fase::debriefing);
    CHECK(m->missione().fine() == FineMissione::interrotta);
    CHECK(m->registro().passi() == 361u);
    CHECK(nastro_fedele(*m));
}

// --- A2: la chiusura dalla pausa ---

namespace {
// Il menù di pausa aperto e «CHIUDI IL VOLO», con la tastiera o col mouse. In mano restano i comandi di `tenuti`, che non devono arrivare al volo
void chiudi_dalla_pausa(ScenaMissione& m, bool col_mouse, const ComandiBanco& tenuti = {}) {
    ComandiBanco c = tenuti;
    c.pausa = true;
    m.passo(c, DT_C117);
    REQUIRE(m.in_pausa());
    if (col_mouse) {
        c = tenuti;
        c.clic.tipo = ClicSchermo::Tipo::sinistro, c.clic.x = pausa::X + pausa::L / 2, c.clic.y = pausa::Y + 2 * pausa::H_RIGA + pausa::H_RIGA / 2;
    } else {
        for (int i = 0; i < 2; ++i) {
            c = tenuti;
            c.volo.dir_y = 1;
            m.passo(c, DT_C117);
            c.volo.dir_y = 0;
            m.passo(c, DT_C117);
        }
        REQUIRE(m.in_pausa());
        c = tenuti;
        c.conferma = true;
    }
    m.passo(c, DT_C117);
    CHECK_FALSE(m.in_pausa());
}
}  // namespace

TEST_CASE("correzioni 1.9.0: «CHIUDI IL VOLO» dalla pausa, con la tastiera o col mouse, è lo stesso volo chiuso col tasto E: il nastro è fedele e finisce lì") {
    static_assert(RegistroComandi::PASSI_CONTROLLO == 600);
    ComandiBanco mani;   // quel che si ha in mano quando si mette in pausa
    mani.volo.cloche_analogica = mani.volo.manetta_analogica = true;
    mani.volo.cloche_y = 0.1, mani.volo.manetta = 0.9, mani.brandeggio.dir_x = 1, mani.primo_scatto = mani.grilletto_arma = true;
    ComandiBanco altre = mani;   // e quel che si tocca nel menù: se arrivasse in cabina il volo sarebbe un altro
    altre.volo.cloche_x = -0.6, altre.volo.postbruciatore = altre.laser = altre.torretta = altre.baie = altre.grilletto = true, altre.mfd_tasto = 2, altre.bersaglio = 1;
    for (const int passi : {1, 360, 599, 600, 601, 1200}) {
        CAPTURE(passi);
        auto e = partita();
        e->decolla();
        avanti(*e, passi, mani);
        e->passo(solo(&ComandiBanco::fine_missione), DT_C117);
        REQUIRE(e->fase() == Fase::debriefing);
        for (const bool mouse : {false, true}) {
            CAPTURE(mouse);
            auto m = partita();
            m->decolla();
            avanti(*m, passi, mani);
            chiudi_dalla_pausa(*m, mouse, altre);
            REQUIRE(m->fase() == Fase::debriefing);
            CHECK(m->missione().fine() == FineMissione::interrotta);
            CHECK(static_cast<int>(m->registro().passi()) == passi + 1);
            CHECK(m->registro().al_passo(static_cast<std::uint32_t>(passi)).fine_missione);
            stesso_volo(*m, *e);
            CHECK(nastro_fedele(*m));
        }
    }
}

TEST_CASE("correzioni 1.9.0: «CHIUDI IL VOLO» dalla pausa con la fine già in arrivo: schianto, sedile, abbattuto; il volo finisce da sé e il nastro è fedele") {
    for (const std::string modo : {"schianto", "sedile", "abbattuto"}) {
        for (const bool mouse : {false, true}) {
            if (modo == "abbattuto" && mouse) continue;   // sono più di due minuti di volo: una volta
            CAPTURE(modo);
            CAPTURE(mouse);
            auto m = partita();
            m->decolla();
            const VoloProva& v = m->volo();
            if (modo == "schianto") {
                ComandiBanco giu;
                giu.volo.cloche_analogica = true, giu.volo.cloche_y = -0.6;
                for (int i = 0; i < 60 * 60 && !v.schiantato(); ++i) m->passo(giu, DT_C117);
                REQUIRE(v.schiantato());
            } else if (modo == "sedile") {
                avanti(*m, 180);
                for (int i = 0; i < 600 && !v.eiezione().partita(); ++i) m->passo(i % 2 == 0 ? solo(&ComandiBanco::eiezione) : ComandiBanco{}, DT_C117);
                REQUIRE(v.eiezione().partita());
            } else {
                // dritti e alti in guerra convenzionale: la batteria I-HAWK
                for (int i = 0; i < 60 * 400 && !v.abbattuto() && m->fase() == Fase::volo; ++i) m->passo({}, DT_C117);
                REQUIRE(v.abbattuto());
            }
            avanti(*m, 60);
            REQUIRE(m->fase() == Fase::volo);
            const auto chiuso = m->registro().passi();
            chiudi_dalla_pausa(*m, mouse);
            CHECK(m->registro().passi() == chiuso + 1);
            CHECK(m->fase() == Fase::volo);   // la fine in arrivo si aspetta, come col tasto E
            for (int i = 0; i < 60 * 900 && m->fase() == Fase::volo; ++i) m->passo({}, DT_C117);
            REQUIRE(m->fase() == Fase::debriefing);
            CHECK(m->missione().fine() == (modo == "schianto" ? FineMissione::schianto : modo == "sedile" ? FineMissione::eiezione : FineMissione::abbattuto));
            CHECK(nastro_fedele(*m));
        }
    }
}

// --- A3: il fuoco su un altro aereo ---

namespace {
struct EsitoAutodifesa {
    FattiVolo fatti;
    std::vector<FuocoNato> fuoco;
    std::string riga;
    int voto = 0;
    bool ti_ha_sparato = false;
};

// «Porta aperta» dritta, in guerra convenzionale. Un aereo che non risponde all'IFF passa sulla batteria, che gli tira; poi un nostro R-73. `secondi` è
// quando parte: 0, appena la batteria ha tirato all'altro (se c'è)
EsitoAutodifesa volo_autodifesa(ScenaMissione& m, bool altro_aereo, double secondi) {
    m.opzioni_gioco().regole.danni = 2, m.opzioni_gioco().regole.schianto = false;
    CaricoMissione& c = m.carico_scelto();
    for (std::size_t k : {2u, 3u}) c.baie[k] = {}, c.baie[k].arma = "r73", c.baie[k].quante = 1;
    m.decolla();
    VoloProva& v = m.volo();
    if (altro_aereo) v.prova_aereo_muto(50.18, 9.62, 3000.0, 90.0, 150.0, false);
    bool lanciato = false;
    for (int i = 0; i < 60 * 240 && !lanciato; ++i) {
        m.passo({}, DT_C117);
        if (secondi > 0.0 ? v.tempo() < secondi : v.difesa()->lanci_su_altri() == 0) continue;
        v.prova_pannello("staz", 2);
        m.passo({}, DT_C117);
        v.prova_lancio_aria(987654);
        lanciato = true;
    }
    REQUIRE(lanciato);
    avanti(m, 120);
    m.passo(solo(&ComandiBanco::fine_missione), DT_C117);
    REQUIRE(m.fase() == Fase::debriefing);
    EsitoAutodifesa r;
    r.fatti = raccogli_fatti(m.missione(), v, Gradino::guerra_convenzionale, 0.0);
    r.fuoco = v.fuoco_avversario();
    r.riga = riga_del_volo(m);
    r.voto = m.missione().voto();
    for (const auto& e : m.missione().cronologia(v)) r.ti_ha_sparato |= e.testo.find("Ti ha sparato") != std::string::npos;
    return r;
}
}  // namespace

TEST_CASE("correzioni 1.9.0: un MIM-23B lanciato contro un altro aereo non dà l'autodifesa; a regola spenta, e in un nastro della 1.8.0, sì come allora") {
    CHECK(RegoleVolo{}.autodifesa_190);
    // di serie: la batteria ha tirato a un altro, e il nostro è il primo colpo fra noi e loro
    auto m = partita();
    const EsitoAutodifesa oggi = volo_autodifesa(*m, true, 0.0);
    REQUIRE(oggi.fuoco.size() == 1u);
    CHECK(oggi.fuoco[0].su_altro);
    CHECK_FALSE(oggi.fatti.autodifesa);
    CHECK(oggi.fatti.lanci_in_aria == 1);
    CHECK(oggi.voto == 1);
    CHECK(oggi.riga.find("fuoco_subito=0|") != std::string::npos);
    // a regola spenta: autodifesa, e il voto d'allora (misurato anche col motore della 1.8.0)
    auto p = partita();
    p->opzioni_gioco().regole.autodifesa_190 = false;
    const EsitoAutodifesa prima = volo_autodifesa(*p, true, 0.0);
    REQUIRE(prima.fuoco.size() == 1u);
    CHECK(prima.fatti.autodifesa);
    CHECK(prima.voto == 2);
    CHECK(prima.riga.find("fuoco_subito=0|") != std::string::npos);   // la riga dice i fatti, non il voto: il tiro non era per noi
    CHECK(p->impronta() == m->impronta());   // il volo è lo stesso
    // nessuno l'ha scelta: il volo resta standard, e nessun avviso ne parla
    RegoleVolo r;
    r.autodifesa_190 = false;
    CHECK(r.standard());
    CHECK(r.avviso() == RegoleVolo{}.avviso());
    // la regola non è sul nastro: la dà la versione scritta nella testa. Lo stesso volo, con la scena che il replay prepara per quel nastro
    for (const auto& [versione, accesa] : std::vector<std::pair<std::string, bool>>{{"1.8.0", false}, {"1.0.0", false}, {"0.102.0", false}, {"1.9.0", true}, {"1.10.0", true}, {"2.0.0", true}}) {
        CAPTURE(versione);
        RegistroComandi n = RegistroComandi::da_byte(m->registro().in_byte());
        n.testa.versione = versione;
        ScenaReplay q(DATI_C117, RegistroComandi::da_byte(n.in_byte()));
        CHECK(q.dal_vivo().opzioni_gioco().regole.autodifesa_190 == accesa);
        if (versione != "1.8.0" && versione != "1.9.0") continue;
        const EsitoAutodifesa e = volo_autodifesa(q.dal_vivo(), true, 0.0);
        CHECK(e.fatti.autodifesa == !accesa);
        CHECK(e.voto == (accesa ? 1 : 2));
    }
}

TEST_CASE("correzioni 1.9.0: se la batteria ha tirato al Prizrak l'autodifesa resta, anche dopo un tiro su un altro aereo") {
    for (const bool altro : {false, true}) {
        CAPTURE(altro);
        auto m = partita();
        const EsitoAutodifesa e = volo_autodifesa(*m, altro, altro ? 145.0 : 160.0);
        std::string lista;
        int su_di_noi = 0;
        for (const FuocoNato& q : e.fuoco) lista += std::to_string(q.t) + " " + q.arma + (q.su_altro ? " su un altro; " : " su di noi; "), su_di_noi += !q.su_altro;
        MESSAGE(lista);
        REQUIRE(su_di_noi >= 1);
        CHECK(e.fuoco[0].su_altro == altro);
        CHECK(e.fatti.autodifesa);
        CHECK(e.voto == 2);
        CHECK(e.riga.find("fuoco_subito=" + std::to_string(su_di_noi) + "|") != std::string::npos);
    }
}

// --- A4: uscire dal gioco in un volo ripreso ---

TEST_CASE("correzioni 1.9.0: ESCI DAL GIOCO vale anche in un volo ripreso da un nastro, aperto da solo o dal debriefing; finché si guarda no") {
    auto m = partita();
    m->decolla();
    avanti(*m, 1800);
    m->passo(solo(&ComandiBanco::fine_missione), DT_C117);
    REQUIRE(m->fase() == Fase::debriefing);
    const auto esci = [](Scena& s) {
        s.passo(solo(&ComandiBanco::pausa), DT_C117);
        for (int i = 0; i < 3; ++i) {
            ComandiBanco c;
            c.volo.dir_y = 1;
            s.passo(c, DT_C117);
            s.passo({}, DT_C117);
        }
        CHECK_FALSE(s.chiede_uscita());
        s.passo(solo(&ComandiBanco::conferma), DT_C117);
        return s.chiede_uscita();
    };
    ComandiBanco riprendi;
    riprendi.volo.riparti = true;
    {
        ScenaReplay q(DATI_C117, RegistroComandi::da_byte(m->registro().in_byte()));
        q.completa();
        q.salta(1.0);
        q.completa();
        CHECK_FALSE(q.chiede_uscita());
        q.passo(riprendi, DT_C117);
        REQUIRE(q.ripreso());
        for (int i = 0; i < 30; ++i) q.passo({}, DT_C117);
        CHECK(esci(q));
    }
    // il nastro aperto dal debriefing con R: si guarda, si riprende in mano, si esce
    m->passo(riprendi, DT_C117);
    REQUIRE(m->fase() == Fase::replay);
    CHECK_FALSE(m->chiede_uscita());
    // l'analisi dura quanto la macchina ci mette: R si preme ogni secondo, vale appena è finita, e in volo non fa più niente
    for (int i = 0; i < 3000; ++i) m->passo(i % 60 == 59 ? riprendi : ComandiBanco{}, DT_C117);
    CHECK_FALSE(m->chiede_uscita());
    REQUIRE(m->fase() == Fase::replay);
    CHECK(esci(*m));
}

// --- A5: il nastro che non si apriva ---

TEST_CASE("correzioni 1.9.0: ogni clic dello schermo di oggi, in ogni vista e in ogni finestra ingrandita, va sul nastro e torna uguale") {
    // Dalla 1.8.0 una rotellata sulle colonne MOTORI o ARMI E SAU scriveva una zona che la lettura non conosceva, e il nastro intero non si apriva più.
    // Qui passa tutto quel che il mouse può scrivere: una zona o un comando nuovi che la lettura non conosce fanno cadere questa prova
    using C = ClicSchermo::Tipo;
    using A = AzioneInterfaccia::Tipo;
    const Cockpit cockpit(DATI_C117);
    const GeometriaClic g = geometria_schermo(cockpit);
    const VistaCarta carta(0.0, 0.0, 200000.0, 180000.0, {0, 0, CARTA_TEATRO_W, 500}, g.zona("carta", "carta"));
    std::set<std::tuple<int, std::string, int, int, double>> viste;   // ogni azione diversa una volta: il punto preciso e i metri non contano
    std::set<std::string> zone;
    int rifiutate = 0, diverse = 0;
    const auto prova = [&](const AzioneInterfaccia& a) {
        if (!a || !viste.insert({static_cast<int>(a.tipo), a.id, a.parte, a.n, a.tipo == A::comando ? a.a : 0.0}).second) return;
        if (a.tipo == A::ingrandisci) zone.insert(a.id);
        RegistroComandi r;
        r.testa.versione = PRIZRAK_VERSIONE, r.testa.missione = "porta_aperta";
        ComandiBanco c;
        c.azione = a;
        r.aggiungi(RegistroComandi::puliti(c), {});
        CAPTURE(static_cast<int>(a.tipo));
        CAPTURE(a.id);
        try {
            const AzioneInterfaccia q = RegistroComandi::da_byte(r.in_byte()).al_passo(0).azione;
            CHECK(q == a);
            diverse += !(q == a);
        } catch (const std::exception& e) {
            FAIL_CHECK(e.what());
            ++rifiutate;
        }
    };
    const auto spazza = [&](StatoInterfaccia s) {
        for (const auto pagina : {StatoInterfaccia::PaginaCarta::altra, StatoInterfaccia::PaginaCarta::cart, StatoInterfaccia::PaginaCarta::piano}) {
            s.pagina = pagina;
            for (int y = 1; y < g.tela_h; y += 4)
                for (int x = 1; x < g.tela_w; x += 4) {
                    for (const C t : {C::sinistro, C::ingrandisci, C::riduci}) prova(azione_del_clic(g, s, {t, x, y}));
                    AzioneInterfaccia b;
                    if (s.blocco_aperto && clic_sul_blocco(g, s, x, y, b)) prova(b);
                }
        }
    };
    for (const auto& v : g.viste) {
        StatoInterfaccia s;
        s.vista = v.id, s.carta = &carta;
        spazza(s);
        for (const auto& z : v.zone)
            for (int l = 2; l <= z.livello; ++l) {
                StatoInterfaccia q = s;
                q.livello = l, q.zona = z.id, q.u = q.v = 0.5f;
                spazza(q);
            }
    }
    StatoInterfaccia s;
    s.vista = "frontale", s.carta = &carta, s.blocco_aperto = true;
    for (int f = 0; f < 4; ++f) s.blocco_foglio = f, spazza(s);
    CHECK(rifiutate == 0);
    CHECK(diverse == 0);
    CHECK(viste.size() > 150);
    // tutte le zone che si ingrandiscono sono passate di qui
    for (const auto& v : g.viste)
        for (const auto& z : v.zone)
            if (z.livello >= 2) CHECK_MESSAGE(zone.contains(z.id), z.id);
    CHECK((zone.contains("quadro_motori") && zone.contains("quadro_armi")));
    MESSAGE(viste.size() << " azioni diverse, " << zone.size() << " zone");
}

TEST_CASE("correzioni 1.9.0: un volo con la rotellata sulle colonne MOTORI e ARMI E SAU si rilegge ed è fedele, anche se è della 1.8.0") {
    using C = ClicSchermo::Tipo;
    auto m = partita();
    m->decolla();
    avanti(*m, 120);
    for (const char* zona : {"quadro_motori", "quadro_armi"}) {
        const Rettangolo z = m->volo().cockpit().zona("frontale", zona);
        REQUIRE(z.w > 0);
        ComandiBanco c;
        c.clic = {C::ingrandisci, z.x + z.w / 2, z.y + z.h / 2};
        m->passo(c, DT_C117);
        avanti(*m, 60);
        c.clic = {C::riduci, z.x + z.w / 2, z.y + z.h / 2};
        m->passo(c, DT_C117);
        avanti(*m, 60);
    }
    m->passo(solo(&ComandiBanco::fine_missione), DT_C117);
    REQUIRE(m->fase() == Fase::debriefing);
    int trovate = 0;
    for (std::uint32_t i = 0; i < m->registro().passi(); ++i) {
        const AzioneInterfaccia a = m->registro().al_passo(i).azione;
        trovate += a.tipo == AzioneInterfaccia::Tipo::ingrandisci && (a.id == "quadro_motori" || a.id == "quadro_armi");
    }
    CHECK(trovate == 2);
    CHECK(nastro_fedele(*m));
    // un nastro così scritto dalla 1.8.0, che non si apriva: ora si apre
    RegistroComandi v = RegistroComandi::da_byte(m->registro().in_byte());
    v.testa.versione = "1.8.0";
    ScenaReplay r(DATI_C117, RegistroComandi::da_byte(v.in_byte()));
    r.completa();
    CHECK_FALSE(r.divergenza());
}
