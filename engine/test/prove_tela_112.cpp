#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "comandi_prova.hpp"
#include "doctest.h"
#include "geometria_nastro_640.hpp"
#include "grafica/camera.hpp"
#include "grafica/cockpit.hpp"
#include "grafica/filo_immagine.hpp"
#include "grafica/resa_terreno.hpp"
#include "grafica/schermo.hpp"
#include "opzioni.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "tablet_mfd.hpp"
#include "volo_prova.hpp"

#ifdef __linux__
#include <sys/socket.h>
#include <unistd.h>
#endif

using namespace prizrak;

// Nodo 112 (docs/07 §6, docs/14): la tela a 960 × 540. Prima di tutto la regola tela_960, l'unica cosa che la simulazione ne sente: l'anello del casco
// parte dal centro della vista, e un nastro prima della 1.8.0 lo ha volato con le viste della tela 640 × 480

namespace {
const std::string DATI_112 = PRIZRAK_DATI;
constexpr double DT_112 = 1.0 / 60.0;

// in volo a 5000 m con l'IRST acceso e il casco in ШЛЕМ, in quella vista; l'anello è appena tornato al centro
std::array<double, 2> anello_nella_vista(bool tela_960, const std::string& vista) {
    VoloProva v(DATI_112);
    RegoleVolo r = v.regole();
    r.tela_960 = tela_960;
    v.imposta_regole(r);
    v.imposta_partenza(50.18, 9.60, 5000.0, 90.0);
    ComandiBanco c;
    c.volo.quota = true;
    v.passo(c, DT_112);
    v.prova_pannello("irst", 1);
    v.prova_modo_vicino(ModoVicino::shlem);
    ComandiBanco altra;
    altra.vista = "carta";
    v.passo(altra, DT_112);
    altra.vista = vista;
    v.passo(altra, DT_112);
    REQUIRE(v.casco_attivo());
    return {v.anello_casco().az, v.anello_casco().el};
}
}  // namespace

TEST_CASE("tela 112: a regola spenta l'anello del casco parte dagli angoli della tela 640 × 480, uguali fino all'ultima cifra; accesa, da quelli di oggi") {
    // i numeri della 1.7.0, scritti qui una volta per tutte: destra e giù, in gradi
    const std::vector<std::pair<std::string, std::array<double, 2>>> congelati = {
        {"frontale", {0.0, 0.11188228470480747}}, {"alta", {0.0, 4.132469092539352}}, {"fianco_s", {-90.0, 12.0}}, {"fianco_d", {90.0, 12.0}}};
    VoloProva v(DATI_112);
    const DatiIrst& d = v.dati_irst();
    for (const auto& [vista, sguardo] : congelati) {
        CAPTURE(vista);
        const auto* g = geometria_nastro_640().vista(vista);
        REQUIRE(g);
        CHECK(g->sguardo_destra == sguardo[0]);
        CHECK(g->sguardo_giu == sguardo[1]);
        const auto stretto = [&d](double az, double el) { return std::array<double, 2>{std::clamp(az, -d.casco_az_max_deg, d.casco_az_max_deg), el}; };
        const auto spenta = anello_nella_vista(false, vista), accesa = anello_nella_vista(true, vista);
        const auto attesa = stretto(sguardo[0], -sguardo[1]);
        CHECK(spenta[0] == attesa[0]);
        CHECK(spenta[1] == attesa[1]);
        const auto oggi = v.cockpit().sguardo(vista);
        const auto adesso = stretto(oggi.destra, -oggi.giu);
        CHECK(accesa[0] == adesso[0]);
        CHECK(accesa[1] == adesso[1]);
    }
}

TEST_CASE("tela 112: un nastro prima della 1.8.0 spegne la regola, uno della 1.8.0 no") {
    ScenaMissione m(DATI_112, DATI_112 + "/missioni/porta_aperta.toml");
    m.decolla();
    for (int i = 0; i < 30; ++i) m.passo({}, DT_112);
    RegistroComandi n = RegistroComandi::da_byte(m.registro().in_byte());
    for (const auto& [versione, accesa] : {std::pair{"0.99.5", false}, std::pair{"1.0.0", false}, std::pair{"1.5.1", false}, std::pair{"1.6.0", false}, std::pair{"1.7.0", false}, std::pair{"1.7.9", false},
                                           std::pair{"1.8.0", true}, std::pair{"1.8.1", true}, std::pair{"2.0.0", true}}) {
        CAPTURE(versione);
        n.testa.versione = versione;
        ScenaReplay r(DATI_112, n);
        CHECK(r.dal_vivo().opzioni_gioco().regole.tela_960 == accesa);
        // la misura dello schermo non è una regola di volo: dalla 1.5.1 non se n'è spenta altra, e il coefficiente della sortita resta 1
        if (std::string(versione) > "1.5") CHECK(r.dal_vivo().opzioni_gioco().regole.standard());
    }
}

// --- la finestra (docs/14 §5): solo conti, su tutti gli schermi della tabella ---

TEST_CASE("tela 112: la scala intera, l'area coperta e la proposta di SFUMATA su ogni schermo della tabella") {
    struct S { int w, h, scala, uso; bool sfumata; };
    // l'uso in per cento, come nella tabella di docs/14 §5.2
    for (const S& s : {S{1280, 720, 1, 56, false}, S{1920, 1080, 2, 100, false}, S{1920, 1200, 2, 90, false}, S{2560, 1440, 2, 56, true}, S{2560, 1600, 2, 51, true},
                       S{3440, 1440, 2, 42, true}, S{3840, 2160, 4, 100, false}, S{5120, 2880, 5, 88, false}}) {
        CAPTURE(s.w);
        CAPTURE(s.h);
        CHECK(scala_intera(s.w, s.h) == s.scala);
        CHECK(std::lround(100.0 * uso_area(s.w, s.h)) == s.uso);
        CHECK(conviene_sfumata(s.w, s.h) == s.sfumata);
    }
    // uno schermo più piccolo della tela, e uno che non si sa quanto è grande
    CHECK(scala_intera(800, 480) == 1);
    CHECK_FALSE(conviene_sfumata(0, 0));
}

TEST_CASE("tela 112: la finestra è la più grande che entra nell'area utile coi suoi bordi; una scelta che non entra si riduce") {
    struct S { int w, h, barra, bordi, scala; };
    // schermo, quanto toglie la barra del sistema, i due bordi di lato, la scala col titolo di 32 punti
    for (const S& s : {S{1280, 720, 48, 2, 1}, S{1920, 1080, 0, 0, 1}, S{1920, 1080, 48, 2, 1}, S{1920, 1200, 48, 0, 2},
                       S{1920, 1200, 48, 2, 1},   // larga quanto lo schermo, coi bordi ne uscirebbe
                       S{2560, 1440, 48, 2, 2}, S{2560, 1600, 48, 2, 2}, S{3440, 1440, 48, 2, 2}, S{3840, 2160, 48, 2, 3}, S{5120, 2880, 48, 2, 5}, S{7680, 4320, 48, 2, 6}}) {
        CAPTURE(s.w);
        CAPTURE(s.h);
        const MisuraSchermo m{s.w, s.h, s.w, s.h - s.barra, s.bordi, 32};
        const int k = scala_che_entra(m);
        CHECK(k == s.scala);
        CHECK(LARGHEZZA_TELA * k + m.bordo_w <= m.utile_w);
        CHECK(ALTEZZA_TELA * k + m.bordo_h <= m.utile_h);
        CHECK(scala_finestra(0, m) == k);
        CHECK(scala_finestra(1, m) == 1);
        for (int scelta = 1; scelta <= SCALA_MASSIMA; ++scelta) CHECK(scala_finestra(scelta, m) == std::min(scelta, k));
    }
}

TEST_CASE("tela 112: un opzioni.txt della 1.7.0 non è preso alla lettera e non va perso") {
    const std::string dove = "prova_opzioni_112";
    std::filesystem::create_directories(dove);
    const std::string file = dove + "/opzioni.txt";
    {
        std::ofstream f(file);
        f << "volume=3\nscala_finestra=3\nschermo_intero=0\nuscita_nitida=1\ngamma=1.15\n";
    }
    Opzioni o = Opzioni::leggi(file, Opzioni{});
    CHECK(o.scala_finestra == 0);   // la più grande che entra, non 3 volte 960 × 540
    CHECK(o.scala_640 == 3);
    CHECK(o.volume == 3);
    CHECK(o.gamma == doctest::Approx(1.15));
    CHECK_FALSE(o.sfumata_chiesta);
    // riscritto: la 1.7.0 ritrova il suo 3, la 1.8.0 la scelta nuova
    o.scala_finestra = 2, o.sfumata_chiesta = true;
    o.scrivi(file);
    CHECK(Opzioni::leggi(file, Opzioni{}) == o);
    std::ifstream f(file);
    const std::string testo{std::istreambuf_iterator<char>(f), {}};
    CHECK(testo.find("\nscala_finestra=3\n") != std::string::npos);
    CHECK(testo.find("\nscala_finestra_960=2\n") != std::string::npos);
    std::filesystem::remove_all(dove);
}

TEST_CASE("tela 112: SFUMATA si propone una volta sola, la risposta si salva, e una scelta già fatta non si tocca") {
    const std::string dove = "prova_proposta_112";
    const auto apri = [&] {
        auto m = std::make_unique<ScenaMissione>(DATI_112, DATI_112 + "/missioni/porta_aperta.toml");
        m->salva_replay_in(dove);
        m->apri_scelta();
        return m;
    };
    const auto clic = [](const Rettangolo& r) {
        ComandiBanco c;
        c.clic.tipo = ClicSchermo::Tipo::sinistro, c.clic.x = r.x + r.w / 2, c.clic.y = r.y + r.h / 2;
        return c;
    };
    // i modi di rispondere: il clic sui due riquadri, Invio, le frecce e Invio, Esc
    ComandiBanco invio, esc, destra;
    invio.conferma = true, esc.indietro = true, destra.volo.dir_x = 1;
    struct R { std::vector<ComandiBanco> comandi; bool riempi; };
    for (const R& r : {R{{clic(ScenaMissione::RIEMPI)}, true}, R{{clic(ScenaMissione::LASCIA)}, false}, R{{invio}, true}, R{{destra, {}, invio}, false}, R{{esc}, false}}) {
        std::filesystem::remove_all(dove);
        auto m = apri();
        CHECK_FALSE(m->proposta_aperta());
        m->proponi_sfumata(2560, 1440);
        REQUIRE(m->proposta_aperta());
        CHECK(m->ingrandita());   // Esc risponde, non esce dal gioco
        Tela t;
        m->disegna(t, 1.0, {});
        for (const ComandiBanco& c : r.comandi) m->passo(c, 1.0 / 60.0);
        CHECK_FALSE(m->proposta_aperta());
        CHECK_FALSE(m->ingrandita());
        CHECK(m->opzioni()->uscita_nitida == !r.riempi);
        CHECK(m->opzioni()->schermo_intero == r.riempi);
        // al secondo avvio non si chiede più, e la scelta c'è ancora
        auto dopo = apri();
        dopo->proponi_sfumata(2560, 1440);
        CHECK_FALSE(dopo->proposta_aperta());
        CHECK(dopo->opzioni()->uscita_nitida == !r.riempi);
        CHECK(dopo->opzioni()->schermo_intero == r.riempi);
    }
    // chi vola già con SFUMATA non riceve la domanda
    std::filesystem::remove_all(dove);
    auto m = apri();
    m->cambia_uscita();
    m->proponi_sfumata(2560, 1440);
    CHECK_FALSE(m->proposta_aperta());
    CHECK_FALSE(m->opzioni()->uscita_nitida);
    std::filesystem::remove_all(dove);
}

// --- l'immagine su un altro filo ---

TEST_CASE("tela 112: l'altro filo dà le stesse immagini, in ordine e senza perderne, anche cambiando opzioni e misura a ogni fotogramma") {
    constexpr int N = 24;
    std::uint32_t lut[256];
    for (std::uint32_t i = 0; i < 256; ++i) lut[i] = 0xFF000000u | (i * 0x010203u & 0xFFFFFFu);
    const auto tela = [](int n) {
        std::vector<std::uint8_t> v(static_cast<std::size_t>(LARGHEZZA_TELA) * ALTEZZA_TELA);
        for (int y = 0; y < ALTEZZA_TELA; ++y)
            for (int x = 0; x < LARGHEZZA_TELA; ++x) v[static_cast<std::size_t>(y) * LARGHEZZA_TELA + x] = static_cast<std::uint8_t>(((x * (n + 3) + y * 7) / 60) * 23);
        return v;
    };
    const auto opzioni = [](int n) {
        OpzioniImmagine o;
        if (n % 5 == 4) o.scegli_tubo(OpzioniImmagine::tv_antenna);   // rumore, tremito e scia: dipendono dai fotogrammi di prima
        o.bordi_lisci = n % 7 != 6;
        return o;
    };
    Immagine diretta;
    FiloImmagine filo;
    std::vector<std::uint32_t> attesa;   // l'immagine del fotogramma in viaggio
    int uguali = 0;
    for (int n = 0; n < N; ++n) {
        if (const Immagine* im = filo.prendi()) uguali += std::equal(attesa.begin(), attesa.end(), im->pixel());
        else CHECK(n == 0);
        std::vector<std::uint8_t> t = tela(n);
        const int k = 1 + n % 3;
        diretta.elabora(t.data(), lut, opzioni(n), k);
        attesa.assign(diretta.pixel(), diretta.pixel() + static_cast<std::size_t>(diretta.larghezza()) * diretta.altezza());
        filo.consegna(t.data(), lut, opzioni(n), k);
        std::fill(t.begin(), t.end(), std::uint8_t{0});   // chi chiama ridisegna subito sulla sua tela: il filo ha la copia
    }
    REQUIRE(filo.in_viaggio());
    const Immagine* ultima = filo.prendi();
    REQUIRE(ultima);
    uguali += std::equal(attesa.begin(), attesa.end(), ultima->pixel());
    CHECK(uguali == N);
    CHECK(filo.consegnati() == N);
    CHECK(filo.presi() == N);
    CHECK(filo.prendi() == nullptr);
}

TEST_CASE("tela 112: chiudere con un fotogramma in mano all'altro filo non si blocca") {
    std::vector<std::uint8_t> t(static_cast<std::size_t>(LARGHEZZA_TELA) * ALTEZZA_TELA, std::uint8_t{7});
    std::uint32_t lut[256]{};
    for (int i = 0; i < 40; ++i) {
        FiloImmagine filo;
        for (int k = 0; k < i % 3; ++k) filo.consegna(t.data(), lut, OpzioniImmagine{}, 2), i % 2 ? (void)filo.prendi() : (void)0;
    }
    CHECK(true);   // il guasto sarebbe non arrivare qui
}

// --- i quattro pannelli di prima, spostati e non toccati ---

#ifdef __linux__
namespace {
// Le impronte dei quattro pannelli del frontale e del pacchetto del tablet, in quel momento del giorno. Lo stesso codice gira con le librerie della 1.7.0
struct ImprontePannelli { std::uint64_t volo, mfd_s, mfd_d, minacce, tablet; bool operator==(const ImprontePannelli&) const = default; };

ImprontePannelli impronte_pannelli(const std::string& dati, double ora) {
    VoloProva v(dati);
    v.imposta_ora(ora * 3600.0);
    v.imposta_partenza(50.60, 9.68, 260.0, 200.0);
    v.imposta_sole(290, ora, 50.60, 9.68);
    for (int i = 0; i < 150; ++i) {
        ComandiBanco c;
        if (i == 0) c.volo.quota = true, c.torretta = true;
        if (i > 20 && i < 70) c.volo.dir_x = 1;
        if (i > 80 && i < 120) c.brandeggio.asse_x = 0.6, c.brandeggio.asse_y = -0.4;
        v.passo(c, 1.0 / 60.0);
    }
    const auto somma = [](std::uint64_t& h, const std::uint8_t* p, std::size_t n) {
        for (std::size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 1099511628211ull;
    };
    constexpr std::uint64_t BASE = 14695981039346656037ull;
    ImprontePannelli q{BASE, BASE, BASE, BASE, BASE};
    int fd[2]{-1, -1};
    if (socketpair(AF_UNIX, SOCK_DGRAM, 0, fd) != 0) return {};
    TabletMfd tablet(fd[0]);
    if (send(fd[1], "ON", 2, MSG_DONTWAIT) != 2) return {};
    ComandiBanco niente;
    tablet.ingressi(v, niente);
    std::array<std::uint8_t, TabletMfd::BYTE> b{};
    Tela t;
    for (int pagina = 0; pagina < 9; ++pagina) {   // ogni pagina dei due MFD
        v.scegli_pagina(0, pagina % 8), v.scegli_pagina(1, pagina);
        v.disegna(t, 1.0, {});
        for (const auto& [id, h] : {std::pair<const char*, std::uint64_t*>{"volo", &q.volo}, {"mfd_s", &q.mfd_s}, {"mfd_d", &q.mfd_d}, {"minacce", &q.minacce}}) {
            const Rettangolo r = v.cockpit().zona("frontale", id);
            for (int y = r.y; y < r.y + r.h; ++y) somma(*h, t.riga(y) + r.x, static_cast<std::size_t>(r.w));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(55));   // il tablet riceve al più venti immagini al secondo
        tablet.disegna(v, t, 1.0, {});
        if (recv(fd[1], b.data(), b.size(), MSG_DONTWAIT) != static_cast<ssize_t>(b.size())) return {};
        somma(q.tablet, b.data() + 12, b.size() - 12);   // senza numero, revisione e conferma
    }
    close(fd[0]), close(fd[1]);
    return q;
}
}  // namespace

TEST_CASE("tela 112: i quattro pannelli del frontale e il pacchetto del tablet sono quelli della 1.7.0, di giorno, di sera e di notte") {
    // i numeri vengono da questo stesso codice con le librerie della 1.7.0: nove disegni per ora, con tutte le pagine dei due MFD
    struct Q { double ora; ImprontePannelli attese; };
    for (const Q& q : {
             Q{11.0, {7333227658776337149ull, 16196668918145437039ull, 10669315102185528906ull, 9096722910939412917ull, 5268851597158953056ull}},
             Q{17.2, {7333227658776337149ull, 16196668918145437039ull, 881357495838872794ull, 9096722910939412917ull, 5383917139095230470ull}},
             Q{23.0, {7333227658776337149ull, 16196668918145437039ull, 18106921401455158570ull, 9096722910939412917ull, 6206075618422496164ull}}}) {
        CAPTURE(q.ora);
        const ImprontePannelli ora = impronte_pannelli(DATI_112, q.ora);
        CHECK(ora.volo == q.attese.volo);
        CHECK(ora.mfd_s == q.attese.mfd_s);
        CHECK(ora.mfd_d == q.attese.mfd_d);
        CHECK(ora.minacce == q.attese.minacce);
        CHECK(ora.tablet == q.attese.tablet);
    }
}
#endif

// --- le due colonne nuove ---

namespace {
// il rettangolo di un comando delle colonne nuove, per nome
Rettangolo posto(const Cockpit& c, std::string_view id) {
    for (const auto& e : Cockpit::elementi())
        if (e.id == id && (e.zona == "quadro_motori" || e.zona == "quadro_armi")) {
            const Rettangolo z = c.zona("frontale", e.zona);
            return {z.x + e.x, z.y + e.y, e.w, e.h};
        }
    return {};
}
}  // namespace

TEST_CASE("tela 112: ogni pezzo delle colonne nuove risponde al puntatore, col suo cartellino, e sta nel suo pannello") {
    VoloProva v(DATI_112);
    const Cockpit& c = v.cockpit();
    int pezzi = 0;
    for (const auto& e : Cockpit::elementi()) {
        if (e.zona != "quadro_motori" && e.zona != "quadro_armi") continue;
        CAPTURE(std::string(e.id));
        const Rettangolo z = c.zona("frontale", e.zona), r{z.x + e.x, z.y + e.y, e.w, e.h};
        CHECK((e.x >= 0 && e.y >= 0 && e.x + e.w <= z.w && e.y + e.h <= z.h));
        const auto k = c.comando_sotto("frontale", r.x + r.w / 2, r.y + r.h / 2);
        CHECK(k.id == e.id);
        v.puntatore({r.x + r.w / 2, r.y + r.h / 2, VoloProva::AIUTO_DOPO_S + 0.1});
        CHECK(v.aiuto_al_puntatore().size() > 8);
        ++pezzi;
    }
    CHECK(pezzi >= 25);
}

namespace {
// una missione in volo, dritta, senza niente che disturbi
struct Missione112 {
    ScenaMissione m{DATI_112, DATI_112 + "/missioni/porta_aperta.toml"};
    Missione112() {
        auto& r = m.opzioni_gioco().regole;
        r.partenza_in_volo = true, r.danni = 2, r.fisiologia = 2, r.guasti_avionica = false, r.imprevisti = 0;
        ComandiBanco c;
        c.conferma = true;
        m.passo(c, DT_112);
        aspetta(20);
    }
    VoloProva& v() { return m.volo(); }
    void aspetta(int passi) {
        for (int i = 0; i < passi; ++i) m.passo({}, DT_112);
    }
    // clic nel comando di quel quadro: a destra o a sinistra del centro
    void clic(std::string_view id, bool a_destra = true) {
        const Rettangolo r = posto(v().cockpit(), id);
        REQUIRE(r.w > 0);
        ComandiBanco c;
        c.clic = {ClicSchermo::Tipo::sinistro, a_destra ? r.x + r.w - 3 : r.x + 2, r.y + r.h / 2};
        m.passo(c, DT_112);
        aspetta(2);
    }
};
}  // namespace

TEST_CASE("tela 112: il mouse sui comandi fa lo scatto giusto: leva, manopola, tasto e tasto d'un MFD; uno strumento e le manette tacciono") {
    Missione112 q;
    VoloProva& v = q.v();
    const auto scatti = [&](const Rettangolo& r) {
        REQUIRE(r.w > 0);
        StatoSuoni svuota;
        v.suoni(svuota);
        ComandiBanco c;
        c.clic = {ClicSchermo::Tipo::sinistro, r.x + r.w / 2, r.y + r.h / 2};
        q.m.passo(c, DT_112);
        std::string tutti;
        for (const auto& e : v.suoni_in_coda())
            if (e.id.starts_with("click_")) tutti += e.id + " ";
        c.clic = {ClicSchermo::Tipo::rilascia, r.x + r.w / 2, r.y + r.h / 2};
        q.m.passo(c, DT_112);
        q.aspetta(2);
        return tutti;
    };
    const auto nel_quadro = [&](std::string_view id) { return scatti(posto(v.cockpit(), id)); };
    CHECK(nel_quadro("inserito") == "click_leva ");
    CHECK(nel_quadro("baie") == "click_rotativo ");
    CHECK(nel_quadro("canale") == "click_rotativo ");
    CHECK(nel_quadro("sau_quota") == "click_tasto ");
    CHECK(nel_quadro("giri").empty());
    CHECK(nel_quadro("t0").empty());
    // un tasto della cornice di un MFD: lo stesso scatto di quando lo preme la tastiera
    Rettangolo t{};
    for (int y = 372; y < 540 && t.w == 0; ++y)
        for (int x = 320; x < 640 && t.w == 0; ++x)
            if (int mfd = -1, tasto = -1; v.cockpit().tasto_mfd("frontale", x, y, mfd, tasto)) t = {x, y, 1, 1};
    CHECK(scatti(t) == "click_tasto ");
    // le manette si prendono e scorrono: non c'è niente che scatti; i tasti sull'impugnatura invece sì
    v.scegli_vista("console_s");
    const Rettangolo m = v.cockpit().zona("console_s", "manette");
    const PuntoTela presa = punto_manetta(v.cockpit(), 0.6);
    CHECK((presa.x > m.x && presa.y > m.y));
    CHECK(scatti({presa.x, presa.y, 1, 1}).empty());
}

TEST_CASE("tela 112: i comandi delle colonne nuove fanno quel che facevano già i loro, e sul nastro tornano uguali") {
    Missione112 q;
    VoloProva& v = q.v();
    REQUIRE(v.vista() == "frontale");
    // il SAU: ogni tasto mette il suo modo, di nuovo lo toglie; SUOLO gira fra morbida, dura e spento
    for (const auto& [id, modo] : {std::pair{"cl_orizzonte", ModoSau::orizzonte}, std::pair{"sau_quota", ModoSau::quota}, std::pair{"sau_rotta", ModoSau::rotta}}) {
        CAPTURE(id);
        q.clic(id);
        CHECK(v.aereo().modo_sau() == modo);
        q.clic(id);
        CHECK(v.aereo().modo_sau() == ModoSau::spento);
    }
    q.clic("sau_quota");
    CHECK_FALSE(v.strumenti().sau_suolo);
    q.clic("sau_suolo");
    CHECK(v.strumenti().sau_suolo);
    CHECK_FALSE(v.suolo_dura());
    q.clic("sau_suolo");
    CHECK(v.suolo_dura());
    q.clic("sau_suolo");
    CHECK_FALSE(v.strumenti().sau_suolo);
    // le armi
    const bool inserito = v.armamento_inserito();
    q.clic("inserito");
    CHECK(v.armamento_inserito() == !inserito);
    q.clic("inserito");
    CHECK(v.armamento_inserito() == inserito);
    const int s0 = v.stazione();
    q.clic("staz");
    CHECK(v.stazione() == s0 + 1);
    q.clic("staz", false);
    CHECK(v.stazione() == s0);
    CHECK_FALSE(v.baie_aperte());
    q.clic("baie");
    q.aspetta(200);
    CHECK(v.baie_aperte());
    q.clic("baie");
    q.aspetta(200);
    CHECK_FALSE(v.baie_aperte());
    // la radio, l'orologio, gli estintori
    const int canale = v.posizione_comando("canale");
    q.clic("canale");
    CHECK(v.posizione_comando("canale") == canale + 1);
    q.clic("canale", false);
    CHECK(v.posizione_comando("canale") == canale);
    q.clic("orologio");
    for (const int i : {0, 1}) {
        CHECK(v.sistemi().motore(i).estintore);
        q.clic(i ? "est2" : "est1");
        CHECK_FALSE(v.sistemi().motore(i).estintore);
    }
    // uno strumento col clic dice il valore, e non muove niente
    for (const char* id : {"giri", "tgas", "olio", "t0", "carb_tot", "spia_gen", "spia_flap", "spia_freno", "carrello_spie"}) {
        CAPTURE(id);
        q.clic(id);
        CHECK_FALSE(v.lettura(id).empty());
    }
    q.aspetta(700);   // un punto di controllo sul nastro
    ComandiBanco fine;
    fine.fine_missione = true;
    q.m.passo(fine, DT_112);
    REQUIRE(q.m.fase() == ScenaMissione::Fase::debriefing);
    ScenaReplay r(DATI_112, RegistroComandi::da_byte(q.m.registro().in_byte()));
    r.completa();
    r.salta(r.durata());
    r.completa();
    CHECK_FALSE(r.divergenza());
    CHECK(r.impronta() == q.m.impronta());
    if (const char* f = std::getenv("PRIZRAK_NASTRO_112")) q.m.registro().salva(f);
}

TEST_CASE("tela 112: il terreno diviso in riquadri è quello di una fascia intera, punto per punto e triangolo per triangolo") {
    const Terreno t = Terreno::carica(DATI_112 + "/terreno/fulda");
    const auto luce = Colormap::carica(DATI_112 + "/stile/luce.cmap", LIVELLI_LUCE), nebbia = Colormap::carica(DATI_112 + "/stile/nebbia_giorno.cmap", LIVELLI_NEBBIA);
    ResaTerreno interi(t, luce, nebbia), divisi(t, luce, nebbia);
    interi.riquadri_massimi = 1;
    Illuminazione il;
    il.ombre_rilievo = true;
    const Rettangolo mondo{0, 0, 960, 360};
    int diversi = 0, viste = 0;
    for (const double quota : {15.0, 120.0, 1500.0, 9000.0})
        for (const double rollio : {0.0, 30.0, 80.0, -125.0, 180.0})
            for (const double becc : {-60.0, -4.0, 12.0}) {
                CAPTURE(quota);
                CAPTURE(rollio);
                CAPTURE(becc);
                double x, y;
                t.metri(50.52, 9.90, x, y);
                const Camera cam({x + rollio * 40.0, y - becc * 90.0, t.quota(x + rollio * 40.0, y - becc * 90.0) + quota}, 180.0 + rollio, becc, rollio, mondo, Focale{FOCALE_MONDO});
                Tela a, b;
                interi.disegna(a, cam, il);
                divisi.disegna(b, cam, il);
                int d = 0;
                for (int py = 0; py < mondo.h; ++py) d += !std::equal(a.riga(py), a.riga(py) + mondo.w, b.riga(py));
                CHECK(d == 0);
                CHECK(interi.statistiche().triangoli == divisi.statistiche().triangoli);
                CHECK(interi.statistiche().blocchi == divisi.statistiche().blocchi);
                diversi += d, ++viste;
            }
    MESSAGE(viste << " viste, righe diverse " << diversi);
}

TEST_CASE("tela 112: le zone di ogni vista stanno nella tela, non si toccano, e i pannelli di prima si sono spostati di multipli di quattro") {
    const Cockpit c(DATI_112);
    REQUIRE(c.viste().size() == 9);
    const GeometriaClic& allora = geometria_nastro_640();
    for (const auto& vista : c.viste()) {
        CAPTURE(vista);
        // le cinque viste della 1.11.0 (nodo 113) hanno pannelli d'altra misura: lì conta che comincino su un multiplo di quattro
        const bool ricomposta = vista == "carta" || vista == "sensore" || vista == "basso" || vista == "console_s" || vista == "console_d";
        const Rettangolo dentro{0, 0, LARGHEZZA_TELA, ALTEZZA_TELA};
        std::vector<std::pair<std::string, Rettangolo>> zone;
        for (const char* z : {"mondo", "hud", "palpebra", "striscia", "quadro_motori", "volo", "mfd_s", "mfd_d", "minacce", "quadro_armi", "carta", "carta_lato", "tasti_su", "tasti_giu",
                              "immagine", "lato_s", "lato_d", "motori", "armi", "riserva", "cloche", "manette", "avviamento", "carburante_pompe", "contromisure", "luci", "radio", "navigazione_pnk",
                              "radar_pannello", "guerra_elettronica", "iff", "sensori_alimentazione", "elettrico", "ossigeno"})
            if (const Rettangolo r = c.zona(vista, z); r.w > 0) zone.push_back({z, r});
        CHECK(zone.size() >= 2);
        for (std::size_t i = 0; i < zone.size(); ++i) {
            const auto& [nome, a] = zone[i];
            CAPTURE(nome);
            CHECK((a.x >= dentro.x && a.y >= dentro.y && a.x + a.w <= dentro.x + dentro.w && a.y + a.h <= dentro.y + dentro.h));
            for (std::size_t k = i + 1; k < zone.size(); ++k) {
                const auto& [altro, b] = zone[k];
                if (nome == "mondo" && altro == "hud") continue;   // il vetro sta davanti al mondo
                CAPTURE(altro);
                CHECK((a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y));
            }
            // stessa misura e retino fermo: i pannelli di allora, dov'erano della stessa misura
            if (ricomposta) CHECK((a.x % 4 == 0 && a.y % 4 == 0));
            else if (const Rettangolo p = allora.zona(vista, nome); p.w == a.w && p.h == a.h) CHECK(((a.x - p.x) % 4 == 0 && (a.y - p.y) % 4 == 0));
        }
    }
}
