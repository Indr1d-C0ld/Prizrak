// Nodo 115 (1.13.0): le schermate dopo il volo sulla tela intera. Le scritte nei loro fogli per i voli di ogni genere, i clic uguali ai tasti, il tavolo
// luminoso sulla griglia del fotogramma della 1.12.0, il file dell'editor uguale, il retino della carta (D98), la frase del rullo VAL (D96)

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "banco_prova.hpp"
#include "disposizioni.hpp"
#include "doctest.h"
#include "fascicolo_bersaglio.hpp"
#include "pilota_prova.hpp"
#include "pilota_ricognizione.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "spia_fogli.hpp"
#include "tavolo.hpp"
#include "tavolo_luminoso.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
namespace fd = foglio_debriefing;
using R = ScenaMissione::Rientro;

ComandiBanco clic(int x, int y, ClicSchermo::Tipo tipo = ClicSchermo::Tipo::sinistro) {
    ComandiBanco c;
    c.clic = {tipo, x, y};
    return c;
}
ComandiBanco clic(const Rettangolo& r, double fx = 0.5) { return clic(r.x + static_cast<int>(r.w * fx), mezzo_y(r)); }
ComandiBanco tasto(int k) {
    ComandiBanco c;
    c.mfd_tasto = k;
    return c;
}
ComandiBanco freccia(int dx, int dy) {
    ComandiBanco c;
    c.volo.dir_x = dx, c.volo.dir_y = dy;
    return c;
}
ComandiBanco pagina(int verso) {
    ComandiBanco c;
    c.bersaglio = verso;
    return c;
}
void fa(Scena& s, const ComandiBanco& c) { s.passo(c, DT), s.passo({}, DT); }

std::string cartella(const std::string& n) {
    const auto p = std::filesystem::temp_directory_path() / ("prizrak_prove_115_" + n);
    std::filesystem::create_directories(p);
    return p.string();
}

void controlla(Scena& s, const std::string& nome) {
    std::vector<std::string> difetti;
    scritte_fuori_posto(s, nome, difetti);
    const int male = static_cast<int>(difetti.size());
    for (std::size_t i = 0; i < difetti.size() && i < 6; ++i) MESSAGE(difetti[i]);
    CHECK_MESSAGE(male == 0, nome << ": " << male << " scritte fuori posto");
}

// ogni pagina del debriefing, anche scorsa in fondo, ogni rullo, e il rientro se c'è pellicola
void dopo_il_volo(ScenaMissione& m, const std::string& nome) {
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    for (int p = 0; p < ScenaMissione::PAGINE_DEBRIEFING; ++p) {
        if (p == ScenaMissione::PAGINA_FOTO) continue;
        m.pagina_debriefing(p);
        controlla(m, nome + ", pagina " + std::to_string(p + 1));
        for (int k = 0; k < 6; ++k) fa(m, freccia(0, -1)), fa(m, pagina(1));
        controlla(m, nome + ", pagina " + std::to_string(p + 1) + " scorsa");
    }
    for (int r = 0; r < m.rulli_foto(); ++r) {
        m.pagina_debriefing(ScenaMissione::PAGINA_FOTO), m.rullo_debriefing(r), m.foto_debriefing(0);
        controlla(m, nome + ", rullo " + std::to_string(r));
        for (int k = 0; k < 3; ++k) fa(m, freccia(0, -1));
        controlla(m, nome + ", rullo " + std::to_string(r) + " più in là");
    }
    if (!m.materiale_del_volo()) return;
    for (const R passo : {R::rapido, R::sviluppo, R::velina, R::schema}) m.apri_rientro(passo), controlla(m, nome + ", rientro " + std::to_string(static_cast<int>(passo)));
    m.apri_rientro(R::tavolo);
    std::set<RulloTavolo> visti;
    for (const FotoTavolo& f : m.foto_del_tavolo()) {
        if (!visti.insert(f.rullo).second) continue;
        m.scegli_foto_tavolo(f.rullo, f.indice);
        m.lente_tavolo(-1.0, -1.0, 0);
        controlla(m, nome + ", tavolo " + std::to_string(static_cast<int>(f.rullo)));
        m.lente_tavolo(f.w / 2.0, f.h / 2.0, 10);
        controlla(m, nome + ", tavolo con la lente " + std::to_string(static_cast<int>(f.rullo)));
    }
    m.elint_tavolo(true);
    controlla(m, nome + ", tavolo, nastro ELINT");
    m.elint_tavolo(false);
    m.chiudi_rientro();
}

std::unique_ptr<ScenaMissione> volo(const std::string& missione, double secondi, double tensione_da_tenere = -1.0) {
    auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/" + missione + ".toml");
    m->salva_replay_in(cartella("voli"));
    if (tensione_da_tenere >= 0.0) {
        StatoTeatro s;
        s.tensione = tensione_da_tenere, s.guerra_aperta = tensione_da_tenere >= 1.0;
        m->imposta_stato(s);
        m->ricarica();
    }
    ComandiBanco via;
    via.conferma = true;
    m->passo(via, DT);
    PilotaProva pilota;
    for (int i = 0; i < 60 * secondi && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT);
    if (m->fase() == ScenaMissione::Fase::volo) {
        ComandiBanco c;
        c.fine_missione = true;
        m->passo(c, DT);
    }
    return m;
}

// un solo volo di ricognizione intero per tutte le prove che vogliono pellicola
ScenaMissione& ricognizione() {
    static const std::unique_ptr<ScenaMissione> m = [] {
        auto q = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/occhio_della_rhon.toml");
        q->salva_replay_in(cartella("ricognizione"));
        ComandiBanco c;
        c.conferma = true;
        q->passo(c, DT);
        PilotaRicognizione pilota(90.0, 215.0, 1200.0);
        for (int i = 0; i < 60 * 900 && q->fase() == ScenaMissione::Fase::volo; ++i) q->passo(pilota.comandi(q->volo(), q->missione()), DT);
        return q;
    }();
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    return *m;
}

std::uint64_t impronta_testo(const std::string& s) {
    std::uint64_t h = 1469598103934665603ULL;
    for (const char c : s) h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
    return h;
}
}  // namespace

TEST_CASE("nodo 115: le scritte dopo un volo d'attacco interrotto, in pace e a guerra avviata") {
    dopo_il_volo(*volo("porta_aperta", 40.0), "attacco");
    dopo_il_volo(*volo("porta_aperta", 25.0, 1.0), "guerra");
}

TEST_CASE("nodo 115: le scritte dopo un volo finito a terra e dopo un esercizio") {
    {
        ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
        m.salva_replay_in(cartella("schianto"));
        ComandiBanco c;
        c.conferma = true;
        m.passo(c, DT);
        ComandiBanco giu;
        giu.volo.dir_y = 1;   // la barra avanti finché c'è il suolo
        for (int i = 0; i < 60 * 90 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(giu, DT);
        if (m.fase() == ScenaMissione::Fase::volo) {
            giu.volo.dir_y = -1;
            for (int i = 0; i < 60 * 90 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(giu, DT);
        }
        CHECK(m.missione().fine() != FineMissione::rientro);
        ComandiBanco fine;
        fine.fine_missione = true;
        if (m.fase() == ScenaMissione::Fase::volo) m.passo(fine, DT);
        dopo_il_volo(m, "schianto");
    }
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.salva_replay_in(cartella("esercizio"));
    m.apri_scelta();
    m.apri_addestramento();
    m.scegli_esercizio(16);   // es17: undici fasi, il sommario va a pagine (D77)
    ComandiBanco c;
    c.conferma = true;
    m.passo(c, DT);
    for (int i = 0; i < 60 * 5 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo({}, DT);
    ComandiBanco fine;
    fine.fine_missione = true;
    if (m.fase() == ScenaMissione::Fase::volo) m.passo(fine, DT);
    dopo_il_volo(m, "esercizio 17");
}

TEST_CASE("nodo 115: le scritte dopo la ricognizione, coi rulli pieni") {
    ScenaMissione& m = ricognizione();
    CHECK(m.materiale_del_volo());
    dopo_il_volo(m, "ricognizione");
}

TEST_CASE("nodo 115: nel debriefing ogni linguetta, ogni riga e ogni rullo si raggiunge col clic e coi tasti") {
    ScenaMissione& m = ricognizione();
    const auto stato = [&] { return std::array<int, 3>{m.pagina_debriefing(), m.rullo_debriefing(), m.foto_debriefing()}; };
    m.pagina_debriefing(0);
    for (int p = 0; p < ScenaMissione::PAGINE_DEBRIEFING; ++p) {
        CHECK(m.pagina_debriefing() == p);   // coi tasti
        fa(m, freccia(1, 0));
    }
    CHECK(m.pagina_debriefing() == 0);
    for (int p = ScenaMissione::PAGINE_DEBRIEFING - 1; p >= 0; --p) {
        for (const double u : {0.02, 0.5, 0.98}) {
            fa(m, clic(fd::linguetta(p), u));
            CHECK(m.pagina_debriefing() == p);
        }
    }
    m.pagina_debriefing(ScenaMissione::PAGINA_FOTO), m.rullo_debriefing(0), m.foto_debriefing(0);
    ComandiBanco canale;
    canale.canale = true;
    for (int r = 0; r < m.rulli_foto(); ++r) {
        CHECK(m.rullo_debriefing() == r);
        fa(m, canale);
    }
    CHECK(m.rullo_debriefing() == 0);
    for (int r = m.rulli_foto() - 1; r >= 0; --r) {
        fa(m, clic(fd::linguetta_rullo(r, m.rulli_foto(), m.larghezza_linguetta_rullo())));
        CHECK(m.rullo_debriefing() == r);
    }
    // la miniatura accanto a quella scelta: come un colpo di freccia
    m.foto_debriefing(5);
    fa(m, clic(fd::MINIATURE.x + fd::PASSO_PELLICOLA * (fd::MINIATURE_VISTE / 2 + 1) + 20, mezzo_y(fd::MINIATURE)));
    const auto col_clic = stato();
    m.foto_debriefing(5);
    fa(m, freccia(0, -1));
    CHECK(stato() == col_clic);
    CHECK(m.foto_debriefing() == 6);
    // dal rullo VAL al tavolo: il bottone e il tasto 0
    m.rullo_debriefing(ScenaMissione::RULLO_VALORE);
    fa(m, clic(fd::AL_TAVOLO));
    CHECK(m.rientro() == R::tavolo);
    m.chiudi_rientro();
    m.pagina_debriefing(ScenaMissione::PAGINA_FOTO), m.rullo_debriefing(ScenaMissione::RULLO_VALORE);
    fa(m, tasto(9));
    CHECK(m.rientro() == R::tavolo);
    m.chiudi_rientro();
}

TEST_CASE("nodo 115: gli strumenti del tavolo col clic fanno quello che fanno i tasti, e il disegno è lo stesso") {
    ScenaMissione& m = ricognizione();
    m.lavoro_tavolo() = LavoroTavolo{};
    m.apri_rientro(R::tavolo);
    const auto foto = m.foto_del_tavolo();
    const auto f = std::find_if(foto.begin(), foto.end(), [](const FotoTavolo& q) { return q.rullo == RulloTavolo::ir; });
    REQUIRE(f != foto.end());
    m.scegli_foto_tavolo(f->rullo, f->indice);
    m.lente_tavolo(f->w / 2.0, f->h / 2.0, 0);
    for (const int k : {0, 1, 2, 3, 4, 5, 6, 7}) {
        CAPTURE(k);
        Tela fermo, col_clic, col_tasto;
        m.disegna(fermo, 1.0, {});
        fa(m, clic(tavolo::strumento(k)));
        m.disegna(col_clic, 1.0, {});
        fa(m, clic(tavolo::strumento(k)));   // e si spegne
        fa(m, tasto(k));
        // il lampo alterna le due immagini ogni 15 disegni: si confronta nella stessa fase, 30 disegni dopo
        for (int i = 0; i < 29; ++i) m.disegna(col_tasto, 1.0, {});
        m.disegna(col_tasto, 1.0, {});
        fa(m, tasto(k));
        int cambiati = 0, diversi = 0;
        for (int y = 0; y < fermo.altezza(); ++y)
            for (int x = 0; x < fermo.larghezza(); ++x) cambiati += fermo.at(x, y) != col_clic.at(x, y), diversi += col_tasto.at(x, y) != col_clic.at(x, y);
        CHECK(cambiati > 0);
        CHECK(diversi == 0);
    }
    CHECK_FALSE(m.lavoro_tavolo().interprete);
    CHECK_FALSE(m.lavoro_tavolo().grado_visibile);
    fa(m, clic(tavolo::strumento(9)));
    CHECK(m.rientro() == R::velina);
    m.apri_rientro(R::tavolo);
    fa(m, tasto(9));
    CHECK(m.rientro() == R::velina);
    m.chiudi_rientro();
}

TEST_CASE("nodo 115: una marca fatta col clic cade sulla griglia della 1.12.0, e il segno torna sotto il clic") {
    ScenaMissione& m = ricognizione();
    m.lavoro_tavolo() = LavoroTavolo{};
    m.apri_rientro(R::tavolo);
    std::set<RulloTavolo> visti;
    for (const FotoTavolo& f : m.foto_del_tavolo()) {
        if (f.w <= 0 || !visti.insert(f.rullo).second) continue;
        CAPTURE(static_cast<int>(f.rullo));
        m.scegli_foto_tavolo(f.rullo, f.indice);
        m.lente_tavolo(-1.0, -1.0, 0);
        const Rettangolo r = m.riquadro_foto_tavolo();
        const double s = m.scala_foto_tavolo(), s0 = std::min(400.0 / f.w, 300.0 / f.h);   // s0: la scala della 1.12.0
        CHECK(s == std::floor(s));   // intera: mai 1,5×
        CHECK(r.w == static_cast<int>(f.w * s));
        CHECK(r.h == static_cast<int>(f.h * s));
        for (const double u : {0.0, 0.13, 0.5, 0.77, 0.999})
            for (const double v : {0.0, 0.31, 0.999}) {
                const int x = r.x + static_cast<int>(u * r.w), y = r.y + static_cast<int>(v * r.h);
                m.lavoro_tavolo().marche.clear();
                fa(m, clic(x, y));
                fa(m, clic(tavolo::voce_marca(4)));   // SEGNA
                REQUIRE(m.lavoro_tavolo().marche.size() == 1u);
                const MarcaTavolo& q = m.lavoro_tavolo().marche[0];
                const double ku = q.u * s0 - 0.5, kv = q.v * s0 - 0.5;
                CHECK(std::abs(ku - std::round(ku)) < 1e-6);
                CHECK(std::abs(kv - std::round(kv)) < 1e-6);
                CHECK(q.u < f.w);
                CHECK(q.v < f.h);
                CHECK(std::abs(q.u * s - (x - r.x)) <= s);
                CHECK(std::abs(q.v * s - (y - r.y)) <= s);
            }
    }
    CHECK(visti.size() >= 2u);   // il volo di prova riempie i rulli del ФКП e dell'IR; PAN e OBL li guardano i nastri di riferimento
    m.lavoro_tavolo() = LavoroTavolo{};
    m.chiudi_rientro();
}

TEST_CASE("nodo 115: oltre la risoluzione del fotogramma il tavolo non dice niente che il debriefing non abbia ancora detto") {
    // la decisione C8: nessuna scritta del tavolo nomina un oggetto del fotogramma, se il pilota non l'ha segnato
    ScenaMissione& m = ricognizione();
    m.lavoro_tavolo() = LavoroTavolo{};
    m.apri_rientro(R::tavolo);
    for (const FotoTavolo& f : m.foto_del_tavolo()) {
        if (f.w <= 0 || !f.oggetti || f.oggetti->empty()) continue;
        m.scegli_foto_tavolo(f.rullo, f.indice);
        m.lente_tavolo(f.w / 2.0, f.h / 2.0, 10);
        std::vector<std::string> difetti, testi;
        scritte_fuori_posto(m, "tavolo", difetti, &testi);
        for (const OggettoFkp& o : *f.oggetti)
            for (const std::string& q : testi) {
                if (!o.nome.empty()) CHECK_MESSAGE(q.find(o.nome) == std::string::npos, "il tavolo dice «" << q << "»");
            }
    }
    // il nastro ELINT: fino alla 1.12.0 il tavolo diceva già chi era davvero ogni radar, e di quanto l'ellisse sbagliava
    m.elint_tavolo(true);
    std::vector<std::string> difetti, testi;
    CHECK(scritte_fuori_posto(m, "tavolo, ELINT", difetti, &testi) == 0);
    for (const auto& q : difetti) MESSAGE(q);
    CHECK_FALSE(testi.empty());
    for (const std::string& q : testi)
        for (const char* v : {"ERA: ", "SCARTO", "FUORI", "DAVVERO"}) CHECK_MESSAGE(q.find(v) == std::string::npos, "il tavolo dice «" << q << "»");
    m.elint_tavolo(false);
    m.chiudi_rientro();
}

TEST_CASE("nodo 115 (D96): senza il tavolo luminoso la frase del rullo VAL sta nel foglio") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.salva_replay_in(cartella("d96"));
    m.opzioni_gioco().regole.tavolo_108 = false;
    ComandiBanco c;
    c.conferma = true;
    m.passo(c, DT);
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo({}, DT), m.passo(fine, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    m.pagina_debriefing(ScenaMissione::PAGINA_FOTO), m.rullo_debriefing(ScenaMissione::RULLO_VALORE);
    std::vector<std::string> difetti, testi;
    Tela t;
    struct SoloValore final : Scena {
        ScenaMissione& m;
        explicit SoloValore(ScenaMissione& q) : m(q) {}
        void passo(const ComandiBanco&, double) override {}
        void disegna(Tela& tt, double, const Diagnostica&) override { m.disegna_valore(tt); }
        const Palette& palette() const override { return m.palette(); }
        std::uint64_t impronta() const override { return 0; }
        std::uint64_t passi() const override { return 0; }
    } solo(m);
    CHECK(scritte_fuori_posto(solo, "VAL", difetti, &testi) == 0);
    for (const auto& q : difetti) MESSAGE(q);
    std::string tutto;   // la macchina da scrivere batte una lettera per volta: si rimettono in fila
    for (const auto& q : testi) tutto += q;
    CHECK(tutto.find("tavololuminoso") != std::string::npos);
}

TEST_CASE("nodo 115 (D98): trascinando la carta dell'editor il retino degli abitati resta fermo sulla tela") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.salva_replay_in(cartella("d98"));
    m.apri_scelta();
    fa(m, tasto(9));
    REQUIRE(m.fase() == ScenaMissione::Fase::editor);
    for (int k = 0; k < 2; ++k) fa(m, clic(mezzo_x(m.vista_editor().area()), mezzo_y(m.vista_editor().area()), ClicSchermo::Tipo::ingrandisci));
    const Rettangolo c = m.vista_editor().area();
    const auto fasi = [&](const Tela& t) {
        std::array<int, 16> n{};
        for (int y = c.y + 4; y < fondo(c) - 4; ++y)
            for (int x = c.x + 4; x < destra(c) - 4; ++x) n[static_cast<std::size_t>((y & 3) * 4 + (x & 3))] += t.at(x, y) == tinta::T_CITTA_SCURA;
        return n;
    };
    Tela a, b;
    m.disegna(a, 1.0, {});
    ComandiBanco q;
    q.carta_dx = 3, q.carta_dy = 1;
    m.passo(q, DT);
    m.disegna(b, 1.0, {});
    const auto na = fasi(a), nb = fasi(b);
    int totale = 0, diverse = 0;
    for (std::size_t i = 0; i < 16; ++i) totale += na[i], diverse += na[i] > 4 * nb[i] + 40 || nb[i] > 4 * na[i] + 40;
    MESSAGE(totale << " punti del retino");
    CHECK(totale > 100);
    CHECK(diverse == 0);
}

TEST_CASE("nodo 115: le scritte dell'editor per ogni missione, la carta e il foglio del testo; e il foglio non cambia guardandolo") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.salva_replay_in(cartella("editor"));
    m.apri_scelta();
    const int n = static_cast<int>(m.ordini().size());
    for (int i = 0; i < n; ++i) {
        m.apri_scelta();
        for (int p = m.pagina_ordini(); p < i / ScenaMissione::RIGHE_PAGINA_ORDINI; ++p) fa(m, pagina(1));
        for (int p = m.pagina_ordini(); p > i / ScenaMissione::RIGHE_PAGINA_ORDINI; --p) fa(m, pagina(-1));
        m.passo(tasto(i % ScenaMissione::RIGHE_PAGINA_ORDINI), DT);
        if (m.fase() != ScenaMissione::Fase::scelta) continue;
        fa(m, tasto(9));
        if (m.fase() != ScenaMissione::Fase::editor) continue;
        const std::string nome = m.missione_editor().nome;
        const std::uint64_t prima = impronta_testo(m.missione_editor().in_toml());
        controlla(m, nome + ", editor");
        fa(m, clic(mezzo_x(m.vista_editor().area()), mezzo_y(m.vista_editor().area()), ClicSchermo::Tipo::ingrandisci));
        controlla(m, nome + ", editor da vicino");
        fa(m, clic(editor::riga(13), 0.1));
        controlla(m, nome + ", testo dell'ordine");
        fa(m, clic(editor::FATTO));
        CHECK(impronta_testo(m.missione_editor().in_toml()) == prima);
    }
}

TEST_CASE("nodo 115: le scritte del banco di prova e della vista divina; il clic sul pannello dei radar") {
    BancoProva b(DATI);
    for (int i = 0; i < 40; ++i) {
        ComandiBanco c;
        c.brandeggio.dir_x = 1;
        b.passo(c, DT);
    }
    controlla(b, "banco di prova");
    auto m = volo("porta_aperta", 30.0);
    ScenaReplay r(DATI, RegistroComandi::da_byte(m->registro().in_byte()));
    r.completa();
    r.pausa(true);
    for (const double k : {0.0, 0.5, 1.0}) {
        r.salta(r.durata() * k);
        r.completa();
        r.scegli_vista("divina");
        for (const bool segui : {false, true}) r.segui(segui), controlla(r, "vista divina a " + std::to_string(k));
    }
    CHECK_FALSE(r.divergenza());
}

TEST_CASE("nodo 115: sulla carta del sommario c'è il segno dell'evento scelto, e si sposta con lui") {
    ScenaMissione& m = ricognizione();
    m.pagina_debriefing(0);
    REQUIRE(m.eventi_debriefing() > 3);
    const auto carta = [&](int e) {
        m.evento_debriefing(e);
        Tela t;
        m.disegna(t, 1.0, {});
        std::vector<std::uint8_t> v;
        for (int y = fd::CARTA.y; y < fondo(fd::CARTA); ++y) v.insert(v.end(), t.riga(y) + fd::CARTA.x, t.riga(y) + destra(fd::CARTA));
        return v;
    };
    const auto prima = carta(0), ultima = carta(m.eventi_debriefing() - 1);
    CHECK(prima != ultima);
    CHECK(prima == carta(0));   // lo stesso evento, lo stesso disegno
    for (int e = 0; e < m.eventi_debriefing(); e += 5) m.evento_debriefing(e), controlla(m, "sommario, evento " + std::to_string(e));
    m.evento_debriefing(0);
}

TEST_CASE("nodo 115: passando a un fotogramma più basso la lente guarda ancora dentro il fotogramma") {
    ScenaMissione& m = ricognizione();
    m.apri_rientro(R::tavolo);
    bool provato = false;
    for (const FotoTavolo& f : m.foto_del_tavolo()) {
        if (f.w <= 0 || f.h >= 100 || provato) continue;
        provato = true;
        m.scegli_foto_tavolo(f.rullo, f.indice);
        const auto disegno = [&](double u, double v) {
            m.lente_tavolo(u, v, 10);
            Tela t;
            m.disegna(t, 1.0, {});
            return std::vector<std::uint8_t>(t.riga(0), t.riga(0) + static_cast<std::size_t>(TELA.w) * TELA.h);
        };
        CHECK(disegno(100.0, 140.0) == disegno(100.0, f.h / 2.0));   // 140 è dentro il ФКП (150 punti), fuori da qui
        CHECK(disegno(100.0, 10.0) != disegno(100.0, f.h / 2.0));    // un punto dentro resta dov'è
    }
    CHECK(provato);
    m.lente_tavolo(-1.0, -1.0, 0);
    m.chiudi_rientro();
}

TEST_CASE("nodo 115: un rullo senza fotogrammi dice il sensore e il volo fatto") {
    const auto m = volo("porta_aperta", 90.0);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    m->pagina_debriefing(ScenaMissione::PAGINA_FOTO);
    for (int r = 1; r <= 4; ++r) {
        m->rullo_debriefing(r);
        std::vector<std::string> difetti, testi;
        CHECK(scritte_fuori_posto(*m, "rullo vuoto " + std::to_string(r), difetti, &testi) == 0);
        for (const auto& q : difetti) MESSAGE(q);
        CHECK(std::any_of(testi.begin(), testi.end(), [](const auto& q) { return q.find("IL SENSORE: ") == 0; }));
        CHECK(std::any_of(testi.begin(), testi.end(), [](const auto& q) { return q.find("IN QUESTO VOLO: ") == 0; }));
    }
}
