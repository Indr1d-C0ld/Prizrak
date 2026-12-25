#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "comandi_prova.hpp"
#include "disposizioni.hpp"
#include "doctest.h"
#include "geometria_nastro_640.hpp"
#include "geometria_schermo.hpp"
#include "grafica/cockpit.hpp"
#include "interprete_clic.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 110 (1.6.0; docs/07 §6 «Nodo 110», docs/14 §2.3): l'azione sul nastro, non il punto. La geometria congelata dei nastri di prima, l'interprete, il
// formato PRZRPLYA, lo stesso volo nei due modi, un pannello spostato apposta, il replay ripreso.
namespace {

namespace fs = std::filesystem;
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using C = ClicSchermo::Tipo;
using A = AzioneInterfaccia::Tipo;

bool uguali(const Rettangolo& a, const Rettangolo& b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }

AzioneInterfaccia azione(A tipo, int n = 0, double a = 0.0, double b = 0.0, double c = 0.0) {
    AzioneInterfaccia q;
    q.tipo = tipo, q.n = n, q.a = a, q.b = b, q.c = c;
    return q;
}

// Un nastro d'un solo passo con quell'azione, per guardarne i byte
RegistroComandi nastro_con(const AzioneInterfaccia& a, bool della_carta = false) {
    RegistroComandi r;
    r.testa.versione = PRIZRAK_VERSIONE;
    r.testa.missione = "porta_aperta";
    ComandiBanco c;
    (della_carta ? c.azione_carta : c.azione) = a;
    r.aggiungi(RegistroComandi::puliti(c), {});
    return r;
}

std::vector<AzioneInterfaccia> una_per_tipo() {
    std::vector<AzioneInterfaccia> v;
    AzioneInterfaccia a = azione(A::tasto, 7);
    a.parte = 1;
    v.push_back(a);
    for (const double valore : {-1.0, 0.0, 1.0, 1.0 / 3.0}) {
        a = azione(A::comando, 0, valore);
        a.id = valore == 0.0 ? "cl_laser" : valore == 1.0 / 3.0 ? "manetta" : "canale", a.parte = valore == 0.0 ? 1 : 0, a.u = 0.3f, a.v = 0.9f;
        v.push_back(a);
    }
    a = azione(A::ingrandisci, 2);
    a.id = "palpebra", a.u = 0.95f, a.v = 0.5f;
    v.push_back(a);
    v.push_back(azione(A::indietro));
    v.push_back(azione(A::manetta, 0, 0.7142857142857143));
    v.push_back(azione(A::rilascia));
    v.push_back(azione(A::piano_clic, 0, 12345.678901234567, -9876.54321, 312.5));
    v.push_back(azione(A::piano_trascina, 0, -1.0 / 3.0, 2e5));
    v.push_back(azione(A::piano_sposta, 0, 1e-9, -1e5));
    a = azione(A::carta, 5, 4000.25, -8000.5);
    a.segue = true;
    v.push_back(a);
    v.push_back(azione(A::carta_mfd, 0, 1000.125, -2.0));
    v.push_back(azione(A::blocco_foglio, 3));
    v.push_back(azione(A::blocco_spunta, 26));
    return v;
}

// Chi vola coi gesti di una mano sul mouse: un pilota della 1.5.1, che clicca sulla tela 640 × 480, e i suoi punti valgono con la geometria congelata.
// `a_punti` dice solo che cosa ne scrive il nastro, i punti o le azioni. Fino alla 1.10.0 chi scriveva azioni cliccava sullo schermo di adesso, che aveva
// la stessa carta e lo stesso pieno schermo di allora; dalla 1.11.0 sono d'un'altra misura, e gli stessi punti non sono più gli stessi gesti. Chi clicca sullo
// schermo di adesso è in `prove_cabina_113.cpp`
struct Volo {
    ScenaMissione m;
    bool punti;   // la mano clicca sulla tela 640 × 480
    explicit Volo(bool a_punti, const std::string& dati = DATI, bool tela_640 = true) : m(dati, DATI + "/missioni/porta_aperta.toml"), punti(tela_640) {
        auto& r = m.opzioni_gioco().regole;
        r.partenza_in_volo = true, r.danni = 2, r.fisiologia = 2, r.guasti_avionica = false, r.imprevisti = 0;
        m.registra_a_punti(a_punti);
        ComandiBanco c;
        c.conferma = true;
        m.passo(c, DT);
        c = {};
        c.volo.quota = true;
        passo(c, 20);
    }
    VoloProva& v() { return m.volo(); }
    const GeometriaClic& geo() { return punti ? geometria_nastro_640() : v().geometria_clic(); }
    void passo(ComandiBanco c, int dopo = 3) {
        c.punti_nastro = punti && (c.clic.tipo != C::nessuno || c.carta_dx != 0 || c.carta_dy != 0);
        m.passo(c, DT);
        for (int i = 0; i < dopo; ++i) m.passo({}, DT);
    }
    void clic(C t, int x, int y, int dopo = 3) {
        ComandiBanco c;
        c.clic = {t, x, y};
        passo(c, dopo);
    }
    void destro(int dx, int dy) {
        ComandiBanco c;
        c.carta_dx = dx, c.carta_dy = dy;
        passo(c);
    }
    void vista(const char* id) {
        ComandiBanco c;
        c.vista = id;
        passo(c);
    }
    Rettangolo zona(const char* z) { return geo().zona(v().vista(), z); }
    // rotella avanti su quel punto di una zona: la finestra a 2× dov'è per chi clicca
    Rettangolo ingrandisci(const char* z, int x, int y) {
        clic(C::ingrandisci, x, y);
        const Rettangolo r = zona(z);
        Rettangolo so{}, fi{};
        REQUIRE(geo().finestra(v().vista(), z, (x - r.x + 0.5) / r.w, (y - r.y + 0.5) / r.h, so, fi));
        if (!punti) CHECK(uguali(fi, v().finestra_ingrandita()));
        return fi;
    }
    void tasto(int mfd, int k) {
        const Rettangolo r = zona(mfd ? "mfd_d" : "mfd_s");
        clic(C::sinistro, r.x + 20 + (k % 5) * 25 + 9, r.y + (k < 5 ? 16 : 152));
    }
    // il centro di quel comando; lato −1 o +1: a sinistra o a destra del centro, per un rotante
    void comando(const char* id, int lato = 0) {
        const Rettangolo r = geo().rettangolo_comando(v().vista(), id, 0, nullptr);
        REQUIRE_MESSAGE(r.w > 0, id);
        clic(C::sinistro, r.x + r.w / 2 + lato * r.w / 4, r.y + r.h / 2);
    }
    RegistroComandi fine() {
        ComandiBanco c;
        c.fine_missione = true;
        m.passo(c, DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
        return RegistroComandi::da_byte(m.registro().in_byte());
    }
};

// Ogni azione almeno una volta, e i casi in cui un clic non vuol dire niente
void ogni_gesto(Volo& q) {
    // i tasti degli MFD, nella vista, nella finestra a 2× e a pieno schermo
    q.tasto(0, 1), q.tasto(1, 9), q.tasto(0, 2);
    const Rettangolo s = q.zona("mfd_s");
    q.clic(C::sinistro, s.x + 86, s.y + 70), q.clic(C::sinistro, s.x + 86, s.y + 70);   // la pagina PIAN: un punto nuovo, poi preso
    q.clic(C::trascina, s.x + 90, s.y + 66, 0), q.clic(C::trascina, s.x + 97, s.y + 60, 0), q.clic(C::rilascia, s.x + 97, s.y + 60);
    q.destro(5, -3);
    const Rettangolo f = q.ingrandisci("mfd_s", s.x + 80, s.y + 80);
    REQUIRE(q.v().livello_ingrandimento() == 2);
    q.destro(-14, 9);
    q.clic(C::sinistro, f.x + f.w / 2 + 31, f.y + f.h / 2 - 20);
    q.clic(C::ingrandisci, f.x + f.w / 2, f.y + f.h / 2);
    REQUIRE(q.v().livello_ingrandimento() == 3);
    q.destro(23, -31);
    const Rettangolo pieno = q.geo().pieno_su;
    q.clic(C::sinistro, pieno.x + 300, pieno.y + 150);
    q.clic(C::sinistro, pieno.x + 30, pieno.y + 20);   // CART, dalla fascia in alto
    q.destro(-40, 17);
    q.clic(C::riduci, 3, 3), q.clic(C::riduci, 3, 3), q.clic(C::riduci, 3, 3);
    // gli strumenti si leggono; anche nella finestra
    q.comando("kpp"), q.comando("ekran"), q.comando("hud_lum", -1), q.comando("hud_setka");
    const Rettangolo p = q.zona("palpebra");
    const Rettangolo fp = q.ingrandisci("palpebra", p.x + p.w - 29, p.y + 5);
    q.clic(C::sinistro, fp.x + fp.w - 41, fp.y + 9, 6);
    q.clic(C::riduci, 3, 3);
    // fuori dallo schermo e nel vuoto: niente
    const int tw = q.geo().tela_w, th = q.geo().tela_h;
    q.clic(C::sinistro, tw, 400), q.clic(C::sinistro, -1, -1), q.clic(C::ingrandisci, tw, th), q.clic(C::sinistro, 20, 20), q.clic(C::trascina, 30, 30), q.clic(C::rilascia, 30, 30);
    // il blocco appunti, aperto e cliccato nello stesso passo
    const Rettangolo bl = q.geo().blocco.r;
    ComandiBanco c;
    c.blocco_appunti = true, c.clic = {C::sinistro, bl.x + 10, bl.y + 60};
    q.passo(c);
    for (const int x : {80, 150, 250}) q.clic(C::sinistro, bl.x + x, bl.y + 4), q.clic(C::sinistro, bl.x + 40, bl.y + 62);
    c.clic = {};
    q.passo(c);
    // la carta F3: rotella, destro, SEGUI, il piano
    q.vista("carta");
    const Rettangolo k = q.zona("carta"), segui = q.geo().segui;
    q.clic(C::ingrandisci, k.x + 200, k.y + 150), q.clic(C::ingrandisci, k.x + 90, k.y + 301), q.destro(31, -44);
    q.clic(C::sinistro, segui.x + 5, segui.y + 5), q.clic(C::ingrandisci, k.x + 100, k.y + 100), q.clic(C::sinistro, segui.x + 5, segui.y + 5);
    q.clic(C::riduci, k.x + 100, k.y + 100), q.clic(C::sinistro, k.x + 233, k.y + 201), q.clic(C::sinistro, k.x + 233, k.y + 201);
    q.clic(C::trascina, k.x + 240, k.y + 210, 0), q.clic(C::rilascia, k.x + 240, k.y + 210);
    // i pannelli in basso e le console: leve, rotanti, pulsanti, la legenda della cloche
    q.vista("basso");
    q.comando("staz", 1), q.comando("carrello_spie"), q.comando("orologio"), q.comando("cl_orizzonte"), q.comando("seq_aut"), q.comando("seq_aut");
    const Rettangolo mo = q.zona("motori");
    q.clic(C::ingrandisci, mo.x + 300, mo.y + 20), q.clic(C::riduci, 3, 3);
    // F8: la manetta presa, trascinata e lasciata; un tasto sull'impugnatura, dov'è adesso
    q.vista("console_s");
    const Rettangolo ma = q.zona("manette");
    q.clic(C::sinistro, ma.x + 100, ma.y + 150), q.clic(C::trascina, ma.x + 100, ma.y + 141, 0), q.clic(C::trascina, ma.x + 100, ma.y + 131, 0), q.clic(C::rilascia, ma.x + 100, ma.y + 131);
    q.clic(C::sinistro, ma.x + 108, ma.y + 160 - static_cast<int>(std::lround(70 * q.v().strumenti().manetta[1])) + 8);
    q.comando("canale", 1), q.comando("volume", -1), q.comando("navig", 1), q.comando("uv", 1), q.comando("p1"), q.comando("p1"), q.comando("aut_1", 1);
    q.vista("console_d");
    q.comando("nav_modo", 1), q.comando("pr_piu"), q.comando("settore", 1), q.comando("pot_rid"), q.comando("iff_codice"), q.comando("nav_modo", -1);
    // vista e clic, tasto e clic, trascinamento e clic nello stesso passo: valgono in quest'ordine
    c = {};
    c.vista = "frontale", c.clic = {C::sinistro, s.x + 20 + 2 * 25 + 9, s.y + 16};
    q.passo(c);
    c = {};
    c.mfd_attivo = true, c.mfd_tasto = 5, c.carta_dx = 7, c.carta_dy = -5, c.clic = {C::sinistro, s.x + 70, s.y + 71};
    q.passo(c, 30);
}

struct Interfaccia {
    std::vector<int> n;
    std::vector<double> x;
    std::string s;
    bool operator==(const Interfaccia&) const = default;
};
Interfaccia interfaccia(const VoloProva& v) {
    Interfaccia i;
    i.n = {v.pagina_mfd(0), v.pagina_mfd(1), v.livello_ingrandimento(), v.punto_scelto(), v.carta_segue(), v.carta_controllo().livello(), v.zoom_piano()};
    for (int k = 0; k < 27; ++k) i.n.push_back(v.spunta(k));
    for (const char* id : {"staz", "canale", "volume", "aut_1", "nav_modo", "pot_rid", "hud_lum", "seq_aut"}) i.n.push_back(v.posizione_comando(id));
    for (const auto& p : v.rotta()) i.x.push_back(p.x), i.x.push_back(p.y);
    i.x.push_back(v.carta_spostata()[0]), i.x.push_back(v.carta_spostata()[1]);
    i.s = v.vista();
    return i;
}

// Una cartella dei dati uguale alla nostra, col cockpit spostato: gli MFD scambiati, la carta F3 a destra del margine, pompe e luci scambiate, la radio
// e le manette più in là. Collegamenti a tutto il resto
struct DatiSpostati {
    fs::path d;
    DatiSpostati() : d(fs::temp_directory_path() / ("prizrak_110_" + std::to_string(std::hash<std::string>{}(fs::absolute(".").string()) ^ reinterpret_cast<std::uintptr_t>(this)))) {
        fs::create_directories(d / "cockpit");
        for (const auto& e : fs::directory_iterator(DATI))
            if (e.path().filename() != "cockpit") fs::create_symlink(fs::absolute(e.path()), d / e.path().filename());
        std::ifstream f(DATI + "/cockpit/prizrak.toml", std::ios::binary);
        std::ostringstream o;
        o << f.rdbuf();
        std::string t = o.str();
        const auto metti = [&t](const std::string& a, const std::string& b) {
            const auto p = t.find(a);
            REQUIRE_MESSAGE(p != std::string::npos, a);
            t.replace(p, a.size(), b);
        };
        metti("[\"mfd_s\", 320, 372,", "[\"mfd_s\", 160, 372,"), metti("[\"volo\", 160, 372,", "[\"volo\", 320, 372,");
        metti("[\"carta\", 0, 0,", "[\"carta\", 208, 0,"), metti("[\"carta_lato\", 752, 0,", "[\"carta_lato\", 0, 0,");
        metti("[\"carburante_pompe\", 640, 164,", "[\"carburante_pompe\", 640, 284,"), metti("[\"luci\", 640, 284,", "[\"luci\", 640, 164,");
        metti("[\"radio\", 320, 404,", "[\"radio\", 312, 412,"), metti("[\"manette\", 16, 164,", "[\"manette\", 4, 172,");
        std::ofstream(d / "cockpit" / "prizrak.toml", std::ios::binary) << t;
    }
    ~DatiSpostati() {
        std::error_code e;
        for (const auto& q : fs::directory_iterator(d, e))
            if (q.is_symlink()) fs::remove(q.path(), e);   // i collegamenti, mai quello a cui portano
        fs::remove(d / "cockpit" / "prizrak.toml", e);
        fs::remove(d / "cockpit", e);
        fs::remove(d, e);
    }
};

// Lo stesso volo registrato nei due modi: una volta sola per tutte le prove
struct Coppia {
    RegistroComandi punti, azioni;
    std::uint64_t impronta_punti = 0, impronta_azioni = 0;
    Interfaccia fine_punti, fine_azioni;
};
const Coppia& coppia() {
    static const Coppia K = [] {
        Coppia k;
        Volo a(true);
        ogni_gesto(a);
        k.fine_punti = interfaccia(a.v());
        k.punti = a.fine();
        k.impronta_punti = a.m.impronta();
        Volo b(false);
        ogni_gesto(b);
        k.fine_azioni = interfaccia(b.v());
        k.azioni = b.fine();
        k.impronta_azioni = b.m.impronta();
        return k;
    }();
    return K;
}

constexpr std::uint64_t IMPRONTA_NASTRO_640 = 13383135899730110132ull;

void rigioca(ScenaReplay& r) {
    r.completa();
    r.salta(r.durata());
    r.completa();
}

}  // namespace

TEST_CASE("azioni 110: la geometria congelata a 640 × 480 è quella della 1.7.0, cifra per cifra") {
    // Fino alla 1.7.0 si confrontava con lo schermo: dalla 1.8.0 lo schermo è un altro, e la congelata si confronta con la sua impronta, presa dalla
    // 1.7.0 (nodo 112). Se questo numero cambia, un nastro vecchio non è più fedele: non è un valore da aggiornare
    const Cockpit cockpit(DATI);
    const GeometriaClic oggi = geometria_schermo(cockpit);
    const GeometriaClic& g = geometria_nastro_640();
    std::uint64_t h = 14695981039346656037ull;
    const auto byte = [&](unsigned char c) { h = (h ^ c) * 1099511628211ull; };
    const auto testo = [&](std::string_view s) { for (const char c : s) byte(static_cast<unsigned char>(c)); byte(0); };
    const auto num = [&](double v) { unsigned char b[sizeof v]; std::memcpy(b, &v, sizeof v); for (const unsigned char c : b) byte(c); };
    const auto rett = [&](const Rettangolo& r) { num(r.x), num(r.y), num(r.w), num(r.h); };
    REQUIRE(g.viste.size() == 9);
    for (const auto& v : g.viste) {
        testo(v.id), rett(v.unita_hud), num(v.sguardo_destra), num(v.sguardo_giu);
        for (const auto& z : v.zone) testo(z.id), rett(z.r), num(z.livello);
    }
    for (const auto* t : {g.elementi, g.elementi_0830})
        for (const auto& e : *t) testo(e.zona), testo(e.id), num(e.x), num(e.y), num(e.w), num(e.h), num(static_cast<int>(e.tipo)), num(e.posizioni), num(e.iniziale);
    const auto& m = g.mfd;
    const auto numeri = [&](auto... v) { (num(v), ...); };
    numeri(m.su0, m.su1, m.giu0, m.giu1, m.x0, m.passo, m.largo, m.griglia_w, m.griglia_h, m.piano_w, m.piano_h, m.raggio_piano, g.colonna_fascia, g.tela_w, g.tela_h, g.raggio_carta);
    numeri(g.manette.tasto, g.manette.pc_y, g.manette.minimo_y, g.manette.corsa, g.manette.presa_y, g.minacce.spie_y, g.minacce.spie_w, g.minacce.spie_h);
    numeri(g.blocco.testa, g.blocco.fogli, g.blocco.voci_y, g.blocco.voce_h, g.blocco.voci);
    for (const auto& q : g.manette.tasti) numeri(q.x, q.dy, q.manetta), testo(q.id);
    for (const auto& q : g.minacce.spie) testo(q.id), num(q.x);
    for (const Rettangolo& r : {m.schermo, g.pieno_su, g.pieno_giu, g.pieno_pagina, g.segui, g.blocco.r, g.minacce.spo15, g.minacce.firma}) rett(r);
    CHECK(h == IMPRONTA_NASTRO_640);
    CHECK(g.elementi != oggi.elementi);   // una copia, non la stessa tabella
    CHECK(g.elementi_0830 == &Cockpit::elementi_0830());
    CHECK((g.tela_w == NASTRO_640_W && g.tela_h == NASTRO_640_H));
    // dentro i loro pannelli gli MFD di oggi sono quelli di allora: lo stesso clic, spostato, preme lo stesso tasto
    const auto& n = oggi.mfd;
    CHECK((m.su0 == n.su0 && m.su1 == n.su1 && m.giu0 == n.giu0 && m.giu1 == n.giu1 && m.x0 == n.x0 && m.passo == n.passo && m.largo == n.largo && uguali(m.schermo, n.schermo)));
    CHECK((m.piano_w == VoloProva::PIANO_W && m.piano_h == VoloProva::PIANO_H));
    // ogni comando di allora c'è ancora, collo stesso nome e tipo: i nomi sono il formato del nastro, si aggiungono e non si cambiano
    for (const auto& e : *g.elementi) {
        CAPTURE(std::string(e.id));
        CHECK(std::any_of(oggi.elementi->begin(), oggi.elementi->end(), [&](const auto& q) { return q.id == e.id && q.tipo == e.tipo && q.posizioni == e.posizioni && q.iniziale == e.iniziale; }));
    }
    // il tipo di un comando viene dal nome: ogni nome ne ha uno solo, uguale nelle due tabelle
    for (const auto* t : {g.elementi, g.elementi_0830, oggi.elementi})
        for (const auto& e : *t) {
            CAPTURE(std::string(e.id));
            TipoElementoPannello tipo{};
            CHECK(Cockpit::tipo_comando(e.id, tipo));
            CHECK(tipo == e.tipo);
        }
}

TEST_CASE("azioni 110: l'interprete. Fuori dallo schermo non c'è niente, e un punto torna nello stesso pixel") {
    const Cockpit cockpit(DATI);
    const GeometriaClic schermo = geometria_schermo(cockpit);
    for (const GeometriaClic* g : {&geometria_nastro_640(), &schermo}) {
        const VistaCarta carta(0.0, 0.0, 200000.0, 180000.0, g->zona("carta", "carta"));   // ogni geometria ha la sua (dalla 1.11.0 la zona di oggi è più larga di quello schermo)
        for (const auto& v : g->viste) {
            CAPTURE(v.id);
            StatoInterfaccia s;
            s.vista = v.id, s.carta = &carta, s.pagina = StatoInterfaccia::PaginaCarta::piano, s.punto_preso = true;
            for (const C t : {C::sinistro, C::ingrandisci, C::trascina}) {
                int prese = 0;
                for (int y = -1; y <= g->tela_h; ++y)
                    for (const int x : {g->tela_w, -1}) prese += azione_del_clic(*g, s, {t, x, y}) ? 1 : 0;
                for (int x = -1; x <= g->tela_w; ++x)
                    for (const int y : {g->tela_h, -1}) prese += azione_del_clic(*g, s, {t, x, y}) ? 1 : 0;
                CHECK(prese == 0);
            }
            // la finestra a 2×: dalla frazione torna lo stesso pixel della zona
            for (const auto& z : v.zone) {
                if (z.livello < 2) continue;
                CAPTURE(z.id);
                StatoInterfaccia q;
                q.vista = v.id;
                bool giusto = true;
                for (int x = 0; x < z.r.w; ++x) {
                    const AzioneInterfaccia a = azione_ingrandisci(*g, q, z.id, z.r.x + x, z.r.y + x % z.r.h);
                    giusto = giusto && a.tipo == A::ingrandisci && a.n == 2 && static_cast<int>(std::floor(static_cast<double>(a.u) * z.r.w)) == x &&
                             static_cast<int>(std::floor(static_cast<double>(a.v) * z.r.h)) == x % z.r.h;
                }
                CHECK(giusto);
            }
        }
    }
    // la carta F3 rimessa da livello e centro è la stessa, al bit, anche contro i bordi
    for (int l = 0; l <= VistaCarta::LIVELLO_MAX; ++l)
        for (int i = 0; i < 400; ++i) {
            VistaCarta a(10.7, -333.3, 200010.1, 179000.9, {0, 0, 432, 440});
            a.imposta(l, 517.33 * i - 1000.0, 173000.0 - 611.77 * i);
            VistaCarta b = a;
            b.imposta(a.livello(), a.cx(), a.cy());
            CHECK((a.cx() == b.cx() && a.cy() == b.cy() && a.scala() == b.scala()));
        }
    // un gesto che non prende niente non è un'azione: lasciare senza aver preso, la rotella indietro senza ingrandimento, la carta già al massimo
    StatoInterfaccia s;
    const VistaCarta carta(0.0, 0.0, 200000.0, 180000.0, schermo.zona("carta", "carta"));
    s.vista = "carta", s.carta = &carta;
    CHECK_FALSE(static_cast<bool>(azione_del_clic(schermo, s, {C::rilascia, 100, 100})));
    CHECK_FALSE(static_cast<bool>(azione_del_clic(schermo, s, {C::riduci, 100, 100})));
    s.vista = "frontale";
    CHECK_FALSE(static_cast<bool>(azione_del_clic(schermo, s, {C::riduci, 100, 100})));
    s.livello = 2, s.zona = "volo";
    CHECK(azione_del_clic(schermo, s, {C::riduci, 100, 100}).tipo == A::indietro);
}

TEST_CASE("azioni 110: PRZRPLYA conserva ogni azione, esatta, e rifiuta quelle rovinate") {
    std::set<A> visti;
    for (const AzioneInterfaccia& a : una_per_tipo()) {
        CAPTURE(static_cast<int>(a.tipo));
        visti.insert(a.tipo);
        const auto byte = nastro_con(a).in_byte();
        CHECK(std::string(byte.begin(), byte.begin() + 8) == "PRZRPLYA");
        const RegistroComandi l = RegistroComandi::da_byte(byte);
        CHECK_FALSE(l.a_punti());
        CHECK(l.al_passo(0).azione == a);
        CHECK(l.in_byte() == byte);
        // tagliato in ogni punto; e qualunque byte sbagliato: o si rifiuta, o resta un'azione dentro i limiti
        for (std::size_t n = 0; n < byte.size(); ++n) CHECK_THROWS_AS(RegistroComandi::da_byte({byte.begin(), byte.begin() + static_cast<std::ptrdiff_t>(n)}), std::runtime_error);
        for (std::size_t i = 8; i < byte.size(); ++i)
            for (int x = 0; x < 256; x += 5) {
                auto w = byte;
                w[i] = static_cast<std::uint8_t>(x);
                try {
                    const AzioneInterfaccia q = RegistroComandi::da_byte(w).al_passo(0).azione;
                    CHECK((q.u >= 0.0f && q.u <= 1.0f && q.v >= 0.0f && q.v <= 1.0f && q.n >= 0 && q.n <= 26 && std::isfinite(q.a) && std::isfinite(q.b) && std::isfinite(q.c)));
                } catch (const std::runtime_error&) {
                }
            }
    }
    CHECK(static_cast<int>(visti.size()) == AzioneInterfaccia::TIPI);
    // le tre delle carte stanno anche nel posto del tasto destro; le altre no
    CHECK(RegistroComandi::da_byte(nastro_con(azione(A::carta_mfd, 0, 1.0, 2.0), true).in_byte()).al_passo(0).azione_carta == azione(A::carta_mfd, 0, 1.0, 2.0));
    CHECK_THROWS_WITH_AS(RegistroComandi::da_byte(nastro_con(azione(A::indietro), true).in_byte()), doctest::Contains("trascinamento"), std::runtime_error);
    const auto rifiuta = [](AzioneInterfaccia a, const char* causa) { CHECK_THROWS_WITH_AS(RegistroComandi::da_byte(nastro_con(a).in_byte()), doctest::Contains(causa), std::runtime_error); };
    rifiuta(azione(static_cast<A>(14)), "azione sconosciuta");
    rifiuta(azione(A::manetta, 0, 1.01), "manetta");
    rifiuta(azione(A::manetta, 0, std::numeric_limits<double>::quiet_NaN()), "non è un numero");
    rifiuta(azione(A::piano_clic, 0, 1e9, 0.0, 1.0), "fuori dal mondo");
    rifiuta(azione(A::piano_clic, 0, 0.0, 0.0, -1.0), "raggio");
    rifiuta(azione(A::carta, 6), "carta");
    rifiuta(azione(A::blocco_foglio, 4), "blocco");
    rifiuta(azione(A::blocco_spunta, 27), "blocco");
    rifiuta(azione(A::tasto, 20), "tasto");
    AzioneInterfaccia a = azione(A::comando);
    a.id = "bottone_rosso";
    rifiuta(a, "comando dei pannelli");
    a.id = "canale", a.u = 1.5f;
    rifiuta(a, "rettangolo");
    a = azione(A::ingrandisci, 2);
    a.id = "mondo";
    rifiuta(a, "zona");
    a.id = "volo", a.n = 4;
    rifiuta(a, "ingrandimento");
    RegistroComandi v = nastro_con(azione(A::indietro));
    v.testa.versione_regole = "1.0; via";
    CHECK_THROWS_WITH_AS(RegistroComandi::da_byte(v.in_byte()), doctest::Contains("versione delle regole"), std::runtime_error);
}

TEST_CASE("azioni 110: un nastro a punti resta com'era, coi limiti di allora; uno ad azioni non ha punti") {
    RegistroComandi r;
    r.registra_a_punti(true);
    r.testa.versione = "1.5.1", r.testa.missione = "porta_aperta";
    ComandiBanco c;
    c.clic = {C::sinistro, 100000, 100000}, c.carta_dx = 3;
    r.aggiungi(c, {});
    c.clic = {C::sinistro, -500, -500}, c.carta_dx = 0;
    r.aggiungi(c, {});
    const auto byte = r.in_byte();
    CHECK(std::string(byte.begin(), byte.begin() + 8) == "PRZRPLY9");
    const RegistroComandi l = RegistroComandi::da_byte(byte);
    CHECK(l.a_punti());
    CHECK(l.al_passo(0).punti_nastro);
    CHECK((l.al_passo(0).clic.x == 640 && l.al_passo(0).clic.y == 480 && l.al_passo(0).carta_dx == 3));
    CHECK((l.al_passo(1).clic.x == -1 && l.al_passo(1).clic.y == -1));
    // un registro di adesso butta i punti: ci vanno le azioni
    RegistroComandi n;
    n.testa = r.testa;
    n.aggiungi(c, {});
    CHECK(n.al_passo(0).clic.tipo == C::nessuno);
    CHECK_FALSE(n.al_passo(0).punti_nastro);
}

TEST_CASE("azioni 110: lo stesso volo come punti e come azioni ha la stessa impronta, e i due nastri sono fedeli") {
    const Coppia& k = coppia();
    CHECK(k.punti.a_punti());
    CHECK_FALSE(k.azioni.a_punti());
    CHECK(k.punti.passi() == k.azioni.passi());
    CHECK(k.impronta_punti == k.impronta_azioni);
    CHECK(k.fine_punti == k.fine_azioni);
    std::set<A> visti;
    int clic = 0, senza = 0;
    for (std::uint32_t i = 0; i < k.azioni.passi(); ++i) {
        const auto &a = k.azioni.al_passo(i), &p = k.punti.al_passo(i);
        REQUIRE(a.clic.tipo == C::nessuno);
        REQUIRE((a.carta_dx == 0 && a.carta_dy == 0));
        if (a.azione) visti.insert(a.azione.tipo);
        if (a.azione_carta) visti.insert(a.azione_carta.tipo);
        if (p.clic.tipo != C::nessuno) ++clic, senza += a.azione ? 0 : 1;
        else CHECK_FALSE(static_cast<bool>(a.azione));
    }
    for (int t = 1; t <= AzioneInterfaccia::TIPI; ++t) {
        CAPTURE(t);
        CHECK(visti.count(static_cast<A>(t)) == 1);
    }
    CHECK(clic > 70);
    CHECK(senza >= 6);   // quelli nel vuoto
    for (const RegistroComandi* n : {&k.punti, &k.azioni}) {
        ScenaReplay r(DATI, *n);
        rigioca(r);
        CHECK_FALSE(r.divergenza());
        CHECK(r.impronta() == k.impronta_azioni);
        CHECK(interfaccia(r.dal_vivo().volo()) == k.fine_azioni);
        // chi rivede un nastro a punti ne riscrive uno ad azioni: le stesse che si sarebbero registrate. Il posto dentro il rettangolo (u, v) serve solo
        // al cartellino e alla finestra; dalla 1.8.0 la palpebra e l'unità dell'HUD sono larghe un'altra misura, e lì è un'altra frazione
        const RegistroComandi& riscritto = r.dal_vivo().registro();
        REQUIRE(riscritto.passi() == k.azioni.passi());
        const auto senza_posto = [](AzioneInterfaccia a) { return a.u = a.v = 0.0f, a; };
        int diverse = 0;
        for (std::uint32_t i = 0; i < riscritto.passi(); ++i) {
            const auto &a = riscritto.al_passo(i), &b = k.azioni.al_passo(i);
            diverse += !(senza_posto(a.azione) == senza_posto(b.azione) && a.azione_carta == b.azione_carta);
        }
        CHECK(diverse == 0);
        if (n == &k.azioni) CHECK(riscritto.in_byte() == k.azioni.in_byte());
    }
}

TEST_CASE("azioni 110: con un pannello spostato apposta i due nastri si rigiocano uguali") {
    const Coppia& k = coppia();
    const DatiSpostati spostati;
    const std::string d = spostati.d.string();
    {
        // la geometria di prova è davvero un'altra
        const GeometriaClic g = geometria_schermo(Cockpit(d));
        CHECK_FALSE(uguali(g.zona("frontale", "mfd_s"), geometria_nastro_640().zona("frontale", "mfd_s")));
        CHECK(g.segui.x == 8);
    }
    for (const RegistroComandi* n : {&k.azioni, &k.punti}) {
        CAPTURE(n->a_punti());
        ScenaReplay r(d, *n);
        rigioca(r);
        CHECK_FALSE(r.divergenza());
        CHECK(r.impronta() == k.impronta_azioni);
        CHECK(interfaccia(r.dal_vivo().volo()) == k.fine_azioni);
        Tela t;
        r.disegna(t, 1.0, {});
    }
    // e chi clicca su quel cockpit fa le stesse cose, coi suoi punti: il tasto SEGUI ora sta a sinistra
    Volo q(false, d, false);
    q.vista("carta");
    const Rettangolo s = q.v().tasto_segui();
    q.clic(C::sinistro, 752 + 8 + 5, s.y + 5);   // dov'era: adesso non c'è più
    CHECK_FALSE(q.v().carta_segue());
    q.clic(C::sinistro, s.x + 5, s.y + 5);
    CHECK(q.v().carta_segue());
}

TEST_CASE("azioni 110: un replay ripreso da un nastro di prima si salva ad azioni ed è fedele dall'inizio") {
    const Coppia& k = coppia();
    // 1.5.1: le regole di oggi; 0.83.0: quasi tutte spente, coi pannelli d'allora per i punti del nastro e quelli di adesso per chi riprende
    for (const char* versione : {"1.5.1", "0.83.0"}) {
        CAPTURE(versione);
        const bool vecchi_pannelli = std::string(versione) == "0.83.0";
        RegistroComandi n = k.punti;
        n.testa.versione = versione, n.testa.impronta_finale = 0;   // le regole sono altre: l'impronta scritta non vale. Il volo è corto, senza punti di controllo
        REQUIRE(n.passi() < 600);
        ScenaReplay r(DATI, n);
        r.completa();
        r.salta(n.secondi() * 0.8);
        r.completa();
        ComandiBanco tasto_r;
        tasto_r.volo.riparti = true;   // R: «riprende il volo da qui»
        r.passo(tasto_r, DT);
        REQUIRE(r.ripreso());
        const auto passo = [&r](const ComandiBanco& c) {
            r.passo(c, DT);
            for (int i = 0; i < 5; ++i) r.passo({}, DT);
        };
        ComandiBanco c;
        c.vista = "console_d";
        passo(c);
        const PuntoTela z = punto_comando(r.dal_vivo().volo().cockpit(), "console_d", "radar_pannello", "pot_rid");
        const int prima = r.dal_vivo().volo().posizione_comando("pot_rid");
        c = {};
        c.clic = {C::sinistro, z.x, z.y};   // dov'è adesso
        passo(c);
        CHECK(r.dal_vivo().volo().posizione_comando("pot_rid") == 1 - prima);
        CHECK(r.dal_vivo().volo().regole().pannelli_0831 == !vecchi_pannelli);
        for (int i = 0; i < 400; ++i) r.passo({}, DT);
        c = {};
        c.fine_missione = true;
        r.passo(c, DT);
        REQUIRE(r.dal_vivo().fase() == ScenaMissione::Fase::debriefing);
        const RegistroComandi nuovo = RegistroComandi::da_byte(r.dal_vivo().registro().in_byte());
        CHECK_FALSE(nuovo.a_punti());
        CHECK(nuovo.testa.versione == PRIZRAK_VERSIONE);
        CHECK(nuovo.testa.versione_regole == versione);
        REQUIRE(nuovo.testa.impronta_finale != 0);
        REQUIRE_FALSE(nuovo.controlli().empty());
        ScenaReplay r2(DATI, nuovo);
        rigioca(r2);
        CHECK_FALSE(r2.divergenza());
        CHECK_FALSE(r2.dati_diversi());
        CHECK_FALSE(r2.versione_diversa());
        CHECK(r2.impronta() == nuovo.testa.impronta_finale);
        CHECK(r2.dal_vivo().volo().regole().pannelli_0831 == !vecchi_pannelli);
        // e un nastro ripreso due volte tiene ancora le regole del primo
        CHECK(r2.dal_vivo().registro().testa.versione_regole == versione);
    }
}
