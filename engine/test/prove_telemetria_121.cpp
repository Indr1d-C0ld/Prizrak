// Nodo 121 (1.15.0): la telemetria nel quaderno. Il file .tel scritto a fine volo e quello rifatto dal nastro, i file rovinati, i numeri al cursore, i picchi, il
// confronto, il passaggio al replay, il .csv, e la simulazione che non se ne accorge.
//
// Molte prove usano una telemetria finta, dai conti noti: i voli veri sono quelli corti, che durano pochi secondi. Le cartelle provvisorie hanno il numero del
// processo. I costi si misurano sul tempo di CPU.

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "doctest.h"
#include "foglio_telemetria.hpp"
#include "grafici.hpp"
#include "libretto.hpp"
#include "missione.hpp"
#include "orologio_cpu.hpp"
#include "pilota_prova.hpp"
#include "quaderno.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "spia_fogli.hpp"
#include "telemetria_volo.hpp"

#ifdef __linux__
#include <unistd.h>
#endif

using namespace prizrak;
namespace fs = std::filesystem;

namespace {
const std::string DATI = PRIZRAK_DATI, TESTA = "PRIZRAK LIBRETTO 1\n";
constexpr double DT = 1.0 / 60.0;
using Q = Quaderno;
using F = FoglioTelemetria;
using S = LetturaTel::Stato;

struct Cartella {
    std::string c;
    explicit Cartella(const std::string& nome) {
#ifdef __linux__
        const std::string mio = std::to_string(getpid());
#else
        const std::string mio = "x";
#endif
        c = (fs::temp_directory_path() / ("prizrak_prove_121_" + mio + "_" + nome)).string();
        togli();
        fs::create_directories(c + "/libretti");
    }
    ~Cartella() { togli(); }
    void togli() const {
        std::error_code e;
        fs::permissions(c, fs::perms::owner_all, e);
        fs::remove_all(c, e);
    }
    void scrivi(const std::string& nome, const std::string& testo) const { std::ofstream(c + "/" + nome, std::ios::binary) << testo; }
    std::map<std::string, std::string> tutto() const {
        std::map<std::string, std::string> m;
        for (const auto& e : fs::recursive_directory_iterator(c))
            if (e.is_regular_file()) {
                std::ifstream f(e.path(), std::ios::binary);
                m[fs::relative(e.path(), c).string()] = {std::istreambuf_iterator<char>(f), {}};
            }
        return m;
    }
};

ComandiBanco tasto(int k) { ComandiBanco c; c.mfd_tasto = k; return c; }
ComandiBanco laser() { ComandiBanco c; c.laser = true; return c; }
ComandiBanco invio() { ComandiBanco c; c.conferma = true; return c; }
ComandiBanco esc() { ComandiBanco c; c.indietro = true; return c; }
ComandiBanco fine() { ComandiBanco c; c.fine_missione = true; return c; }
ComandiBanco riparti() { ComandiBanco c; c.volo.riparti = true; return c; }
ComandiBanco confronto() { ComandiBanco c; c.carrello = true; return c; }
ComandiBanco pagina(int v) { ComandiBanco c; c.bersaglio = v; return c; }
ComandiBanco manetta(int v) { ComandiBanco c; c.volo.manetta_dir = v; return c; }
ComandiBanco pedale(int v) { ComandiBanco c; c.volo.pedale = v; return c; }
ComandiBanco clic(int x, int y, ClicSchermo::Tipo t = ClicSchermo::Tipo::sinistro) { ComandiBanco c; c.clic = {t, x, y}; return c; }
ComandiBanco freccia(int dx, int dy) { ComandiBanco c; c.volo.dir_x = dx, c.volo.dir_y = dy; return c; }
void fa(Scena& s, const ComandiBanco& c) { s.passo(c, DT), s.passo({}, DT); }

// un volo finto: onde lisce, un decollo, un confine, uno sgancio, due radar. `seme` lo fa diverso
CampioneVolo campione(int i, int n, int seme) {
    CampioneVolo q;
    const double a = i * 0.031 + seme, su = std::clamp(i / 40.0, 0.0, 1.0) * std::clamp((n - i) / 40.0, 0.0, 1.0);
    q.t = static_cast<float>((60.0 * i + 1) / 60.0);
    q.x = static_cast<float>(150000.0 * std::sin(i * 0.0012 * (seme % 2 ? 0.9 : 1.0) + 0.1 * seme)), q.y = static_cast<float>(6000.0 * std::sin(a * 0.3));
    q.suolo = static_cast<float>(300.0 + 120.0 * std::sin(a * 1.7)), q.z = static_cast<float>(q.suolo + su * (1200.0 + 700.0 * std::sin(a)));
    q.ias = static_cast<float>(180.0 + 70.0 * std::sin(a * 0.7)), q.mach = q.ias / 320.0f;
    q.vz = static_cast<float>(40.0 * std::cos(a)), q.nz = static_cast<float>(1.0 + 1.5 * std::sin(a * 2.0));
    q.alfa = static_cast<float>(4.0 * std::sin(a * 2.0)), q.rollio = static_cast<float>(60.0 * std::sin(a * 1.3)), q.becc = static_cast<float>(12.0 * std::cos(a));
    q.prua = static_cast<float>(std::fmod(3600.0 + 90.0 + 200.0 * std::sin(a * 0.2), 360.0));
    q.giri = static_cast<float>(0.8 + 0.2 * std::sin(a * 0.9)), q.pb = q.giri > 0.99f ? 0.6f : 0.0f;
    q.carb = static_cast<float>(4600.0 - 1.1 * i);
    q.tracce = i % 97 > 60 ? 1 + seme % 2 : 0, q.illuminato = i % 97 > 80 ? 1 : 0, q.minacce = i % 97 > 55 ? 2 : 0;
    return q;
}
TelemetriaVolo finta(int n, int seme = 1, const std::string& missione = "porta_aperta") {
    TelemetriaVolo t;
    for (int i = 0; i < n; ++i) t.aggiungi(campione(i, n, seme));
    t.impronta = 0x1000u + static_cast<std::uint64_t>(seme), t.seme = static_cast<std::uint64_t>(seme), t.passi = static_cast<std::uint32_t>(60 * (n - 1) + 7), t.missione = missione;
    const auto p = [&](double parte) { return static_cast<std::uint32_t>(std::max(1.0, t.passi * parte)); };
    t.eventi = {{1, EventoTel::inizio, {}}, {p(0.03 + 0.01 * (seme % 3)), EventoTel::decollo, {}}, {p(0.2), EventoTel::oltre, {}}, {p(0.5), EventoTel::sgancio, "KAB-500L"}, {p(0.6), EventoTel::visto, "AN/MPQ-50"},
                {p(0.62), EventoTel::illuminato, "AN/MPQ-46"}, {p(0.8), EventoTel::di_qua, {}}, {p(0.97), EventoTel::atterraggio, {}}, {t.passi, EventoTel::fine, {}}};
    t.radar = {{"AN/MPQ-50", n < 5 ? std::vector<TelemetriaVolo::Tratto>{{p(0.6), p(0.64)}} : std::vector<TelemetriaVolo::Tratto>{{p(0.6), p(0.64)}, {p(0.7), p(0.71)}}, {}}, {"AN/MPQ-46", {{p(0.61), p(0.63)}}, {{p(0.62), p(0.63)}}}};
    return t;
}

// il libretto con quelle sortite, coi loro nastri (vuoti) e i .tel per chi ce l'ha
struct Finta {
    TelemetriaVolo t;
    bool tel = true, nastro = true;
    std::string esito = "1";
};
void libretto(const Cartella& c, const std::string& numero, const std::vector<Finta>& v, const std::string& nome = "PROVA") {
    std::string s = TESTA + "N|nome=" + nome + "\n";
    int k = 0;
    for (const Finta& q : v) {
        const std::string base = "v" + numero + "_" + std::to_string(++k);
        s += "S|chiave=" + q.t.chiave() + "|genere=missione|missione=" + q.t.missione + "|quando=202612" + std::to_string(10 + k) + "_120000|durata_s=" + std::to_string(q.t.durata()) + "|esito=" + q.esito + "|voto=4|nastro=" + base + ".prz\n";
        if (q.nastro) c.scrivi(base + ".prz", "nastro finto");
        if (q.tel) REQUIRE(salva_tel(q.t, c.c + "/" + base + ".tel"));
    }
    c.scrivi("libretti/" + numero + ".txt", s);
}

std::unique_ptr<ScenaMissione> gioco(const Cartella& c, const std::string& in_uso = {}) {
    auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/porta_aperta.toml");
    m->salva_replay_in(c.c);
    m->apri_scelta();
    m->opzioni_gioco().libretto = in_uso;
    m->quaderno_senza_attese();
    return m;
}
// «Porta aperta» già in volo: comincia a 750 metri, con gli E-3 che la vedono dopo un quarto di minuto
std::unique_ptr<ScenaMissione> in_volo(const Cartella& c) {
    auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/porta_aperta.toml");
    m->salva_replay_in(c.c);
    m->decolla();
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    return m;
}
void parti(ScenaMissione& m) {
    fa(m, invio());
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    fa(m, invio());
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
}
void controlla(Scena& s, const std::string& nome, std::vector<std::string>* testi = nullptr) {
    std::vector<std::string> difetti;
    const int male = scritte_fuori_posto(s, nome, difetti, testi);
    for (std::size_t i = 0; i < difetti.size() && i < 6; ++i) MESSAGE(difetti[i]);
    CHECK_MESSAGE(male == 0, nome << ": " << male << " scritte fuori posto");
}
std::vector<std::uint8_t> byte_di(const std::string& file) {
    std::ifstream f(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}
std::shared_ptr<const TelemetriaVolo> in_comune(TelemetriaVolo t) { return std::make_shared<const TelemetriaVolo>(std::move(t)); }
}  // namespace

// --- il file ---

TEST_CASE("nodo 121: scritto e riletto, ogni campo torna entro il suo passo, e il file torna uguale byte per byte") {
    const Cartella c("giro");
    for (const int n : {1, 5, 60, 480, 3700}) {
        const TelemetriaVolo t = finta(n, n % 3);
        const std::string f = c.c + "/x.tel";
        std::string perche;
        REQUIRE(salva_tel(t, f, &perche));
        CHECK(perche.empty());
        const LetturaTel l = leggi_tel(f, t.chiave());
        REQUIRE(l.buona());
        CHECK(l.t.campioni() == n);
        CHECK(l.t.in_byte() == byte_di(f));
        CHECK(l.t.eventi == t.eventi);
        CHECK(l.t.radar == t.radar);
        CHECK(l.t.passi == t.passi);
        CHECK(l.t.missione == t.missione);
        double peggio = 0.0;
        for (int i = 0; i < n; ++i) {
            const CampioneVolo q = campione(i, n, n % 3);
            const double v[N_CAMPI_TEL] = {q.x, q.y, q.z, static_cast<double>(q.z) - q.suolo, q.ias * 3.6, q.mach, q.vz, q.nz, q.alfa, q.rollio, q.becc, q.prua, q.giri * 100.0, q.pb * 100.0, q.carb,
                                           static_cast<double>(q.tracce), static_cast<double>(q.illuminato), static_cast<double>(q.minacce)};
            for (int k = 0; k < N_CAMPI_TEL; ++k) {
                const auto letto = l.t.valore(static_cast<CampoTel>(k), i);
                REQUIRE(letto);
                peggio = std::max(peggio, std::abs(*letto - v[k]) / dati_campo(static_cast<CampoTel>(k)).passo);
                // arrotondato come si mostra, è il numero che si avrebbe dal valore intero, a meno dei casi in bilico
                CHECK(l.t.taglio(static_cast<CampoTel>(k), i) == 0);
            }
        }
        CHECK(peggio <= 0.5001);
        CHECK_FALSE(fs::exists(f + ".nuovo"));
        if (n == 3700) MESSAGE("un minuto sono " << static_cast<double>(fs::file_size(f)) / (n / 60.0) << " byte");
    }
}

TEST_CASE("nodo 121: quello che non c'è resta non detto, e fuori dalla portata si taglia e si segna") {
    TelemetriaVolo t = finta(10);
    CampioneVolo q = campione(5, 10, 1);
    q.z = 60000.0f, q.nz = -400.0f, q.mach = std::numeric_limits<float>::quiet_NaN();
    t.aggiungi(q);
    t.passi = 60 * 10 + 1;
    t.eventi.back().passo = t.passi;
    const LetturaTel l = tel_da_byte(t.in_byte());
    REQUIRE(l.buona());
    CHECK(l.t.taglio(CampoTel::quota, 10) == 1);
    CHECK(*l.t.valore(CampoTel::quota, 10) < 21400.0);
    CHECK(l.t.taglio(CampoTel::carico, 10) == -1);
    CHECK_FALSE(l.t.valore(CampoTel::mach, 10));
    CHECK_FALSE(l.t.valore(CampoTel::mach, 11));
    CHECK_FALSE(l.t.valore(CampoTel::mach, -1));
    const SerieTel s(in_comune(l.t));
    CHECK(std::isnan(s.di(Grandezza::mach)[10]));
    CHECK(s.tagliata[static_cast<std::size_t>(Grandezza::quota)]);
    CHECK_FALSE(s.tagliata[static_cast<std::size_t>(Grandezza::vi)]);
    // quasi fermi l'incidenza non vuol dire niente: non si mostra, ma nel file c'è
    TelemetriaVolo ferma = finta(3);
    CampioneVolo v = campione(1, 3, 1);
    v.ias = 5.0f, v.alfa = 105.0f;
    ferma.aggiungi(v);
    CHECK(*ferma.valore(CampoTel::incidenza, 3) == doctest::Approx(105.0));
    CHECK(std::isnan(SerieTel(in_comune(ferma)).di(Grandezza::incidenza)[3]));
    const TrattoTel m = tratto_tel(s.di(Grandezza::mach), 10, 10);
    CHECK_FALSE(m.minimo);
    CHECK_FALSE(m.media);
    // il consumo nel primo minuto non si inventa
    CHECK_FALSE(consumo_al_minuto(finta(120), 59));
    CHECK(*consumo_al_minuto(finta(120), 60) == doctest::Approx(66.0).epsilon(0.01));
}

TEST_CASE("nodo 121: un .tel tronco, coi byte cambiati, futuro, di un altro nastro o che non lo è si riconosce e non si usa") {
    const TelemetriaVolo t = finta(40);
    const std::vector<std::uint8_t> b = t.in_byte();
    REQUIRE(tel_da_byte(b, t.chiave()).buona());
    // tronco in ogni punto
    for (std::size_t n = 0; n < b.size(); ++n) {
        const LetturaTel l = tel_da_byte({b.begin(), b.begin() + static_cast<std::ptrdiff_t>(n)}, t.chiave());
        REQUIRE_FALSE(l.buona());
        REQUIRE(l.stato == S::rovinata);
        REQUIRE(l.t.vuota());
    }
    // un byte in più, e ogni byte cambiato, uno per volta
    std::vector<std::uint8_t> k = b;
    k.push_back(0);
    CHECK_FALSE(tel_da_byte(k).buona());
    std::mt19937 caso(121);
    for (std::size_t i = 0; i < b.size(); ++i) {
        k = b;
        k[i] = static_cast<std::uint8_t>(k[i] ^ (1u + caso() % 255u));
        REQUIRE_FALSE(tel_da_byte(k, t.chiave()).buona());
    }
    // il controllo rifatto apposta attorno a un contenuto senza senso: non basta la somma, si guardano i numeri. Quel che passa non esce dai suoi limiti
    const auto risomma = [](std::vector<std::uint8_t>& v) {
        const auto lunga = static_cast<std::uint32_t>(v.size());
        for (std::size_t i = 0; i < 4; ++i) v[12 + i] = static_cast<std::uint8_t>(lunga >> (8 * i));
        std::uint64_t h = 0xCBF29CE484222325u;
        for (std::size_t i = 0; i + 8 < v.size(); ++i) h = (h ^ v[i]) * 0x100000001B3u;
        for (std::size_t i = 0; i < 8; ++i) v[v.size() - 8 + i] = static_cast<std::uint8_t>(h >> (8 * i));
    };
    int passati = 0;
    for (int giro = 0; giro < 6000; ++giro) {
        k = b;
        for (unsigned q = 0; q < 1 + caso() % 4; ++q) k[16 + caso() % (k.size() - 24)] = static_cast<std::uint8_t>(caso());
        if (giro % 3 == 0) k.erase(k.begin() + static_cast<std::ptrdiff_t>(24 + caso() % (k.size() - 40)), k.end() - 8);
        risomma(k);
        const LetturaTel l = tel_da_byte(k);
        if (!l.buona()) continue;
        ++passati;
        for (const auto& e : l.t.eventi) REQUIRE(e.passo <= l.t.passi);
        for (const auto& r : l.t.radar)
            for (const auto& q : r.traccia) REQUIRE((q.da >= 1 && q.da <= q.a && q.a <= l.t.passi));
        for (const auto& q : l.t.campi) REQUIRE(static_cast<int>(q.codici.size()) == l.t.campioni());
        (void)in_csv(l.t);
    }
    CHECK(passati > 100);   // i valori dei campioni possono essere qualunque: lì il file è buono
    for (int giro = 0; giro < 500; ++giro) {   // byte a caso
        k.assign(caso() % 600, 0);
        for (auto& q : k) q = static_cast<std::uint8_t>(caso());
        if (giro % 2 && k.size() >= 8) std::copy(b.begin(), b.begin() + 8, k.begin());
        REQUIRE_FALSE(tel_da_byte(k).buona());
    }
    k = b, k[8] = 2, risomma(k);
    CHECK(tel_da_byte(k, t.chiave()).stato == S::futura);
    CHECK(tel_da_byte(b, finta(40, 2).chiave()).stato == S::di_altro);
    CHECK(tel_da_byte({'c', 'i', 'a', 'o', ' ', 'c', 'i', 'a', 'o'}).stato == S::estranea);
    const Cartella c("file");
    CHECK(leggi_tel(c.c + "/niente.tel").stato == S::manca);
    fs::create_directories(c.c + "/cartella.tel");
    CHECK(leggi_tel(c.c + "/cartella.tel").stato == S::illeggibile);
    for (const S s : {S::manca, S::illeggibile, S::estranea, S::futura, S::rovinata, S::di_altro}) CHECK_FALSE(perche_non_si_usa(s).empty());
    std::string perche;
    CHECK_FALSE(salva_tel(t, c.c + "/non/c/e.tel", &perche));
    CHECK_FALSE(perche.empty());
}

// --- il volo ---

TEST_CASE("nodo 121: il volo, il nastro, la riga e gli obiettivi sono gli stessi col .tel scritto, non scritto, non raccolto e senza poter scrivere; e il .tel è quello che si rifà dal nastro") {
    struct Volo {
        std::uint64_t impronta;
        std::string nastro, libretto, tel;
    };
    const auto vola = [](const std::string& nome, bool raccolta, bool scrive, bool sola_lettura) {
        const Cartella c(nome);
        auto m = in_volo(c);
        m->raccolta_telemetria(raccolta), m->scrive_telemetria(scrive);
        PilotaProva pilota;
        for (int i = 0; i < 60 * 25; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT);
        if (sola_lettura) fs::create_directories(c.c + "/occupato"), fs::permissions(c.c, fs::perms::owner_read | fs::perms::owner_exec);
        m->passo(fine(), DT);
        REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
        fs::permissions(c.c, fs::perms::owner_all);
        Volo v{m->impronta(), {}, {}, {}};
        const std::vector<std::uint8_t> b = m->registro().in_byte();
        v.nastro.assign(b.begin(), b.end());
        for (const auto& [f, s] : c.tutto()) {
            if (f.starts_with("libretti/")) {
                v.libretto = s;
                // l'ora e il nome del nastro sono di quel momento
                for (const char* q : {"|quando=", "|nastro="})
                    for (std::size_t p = 0; (p = v.libretto.find(q, p)) != std::string::npos;) v.libretto.erase(p, v.libretto.find_first_of("|\n", p + 1) - p);
            }
            if (f.ends_with(".tel")) v.tel = s;
        }
        CHECK((v.tel.empty() ? m->ultima_telemetria().empty() : m->ultima_telemetria() == file_tel(m->ultimo_replay())));
        return v;
    };
    const Volo con = vola("con", true, true, false), senza = vola("senza", true, false, false), spenta = vola("spenta", false, false, false), chiusa = vola("chiusa", true, true, true);
    REQUIRE_FALSE(con.tel.empty());
    CHECK(senza.tel.empty());
    CHECK(spenta.tel.empty());
    CHECK(chiusa.tel.empty());
    for (const Volo* v : {&senza, &spenta, &chiusa}) {
        CHECK(v->impronta == con.impronta);
        CHECK(v->nastro == con.nastro);
    }
    CHECK_FALSE(con.libretto.empty());
    CHECK(senza.libretto == con.libretto);
    CHECK(spenta.libretto == con.libretto);
    // rifatto dal nastro
    ScenaReplay r(DATI, RegistroComandi::da_byte({con.nastro.begin(), con.nastro.end()}));
    CHECK_FALSE(r.telemetria());
    r.completa();
    REQUIRE(r.telemetria());
    const std::vector<std::uint8_t> b = r.telemetria()->in_byte();
    CHECK(std::string(b.begin(), b.end()) == con.tel);
    r.salta(r.durata()), r.completa();
    CHECK(r.telemetria()->campioni() == static_cast<int>(r.dal_vivo().missione().telemetria().size()));
    // i minuti in traccia sono quelli del debriefing
    CHECK_FALSE(r.telemetria()->radar.empty());
    for (const auto& q : r.telemetria()->radar)
        for (const auto& e : r.dal_vivo().missione().esposizione())
            if (e.radar == q.nome) CHECK(r.telemetria()->secondi_di(q.traccia) == doctest::Approx(e.secondi).epsilon(0.001));
}

TEST_CASE("nodo 121: un volo di cinque secondi, chiuso a metà con la finestra, finito contro il suolo, ripreso dal nastro: ognuno lascia il suo .tel, uguale a quello rifatto") {
    const auto rifatto = [](const std::string& nastro) {
        ScenaReplay r(DATI, RegistroComandi::carica(nastro));
        r.completa();
        REQUIRE(r.telemetria());
        CHECK(r.telemetria()->in_byte() == byte_di(file_tel(nastro)));
        return *r.telemetria();
    };
    const Cartella c("corti");
    std::string nastro;
    {
        auto m = in_volo(c);
        for (int i = 0; i < 60 * 5; ++i) m->passo({}, DT);
        m->passo(fine(), DT);
        nastro = m->ultimo_replay();
        const TelemetriaVolo t = rifatto(nastro);
        CHECK(t.campioni() == 6);
        CHECK(t.eventi.front().tipo == EventoTel::inizio);
        CHECK(t.eventi.back().tipo == EventoTel::fine);
        // al debriefing il disegno regge sei campioni
        m->pagina_debriefing(ScenaMissione::PAGINA_TELEMETRIA);
        controlla(*m, "debriefing, sei campioni");
        // lo stesso gioco, un altro volo: in picchiata fino al suolo, e niente dell'altro resta attaccato
        m->decolla();
        double z = m->volo().aereo().stato().z;
        for (int i = 0; i < 60 * 120 && m->fase() == ScenaMissione::Fase::volo; ++i) {
            // la barra avanti finché non scende a sessanta metri al secondo: tenuta sempre, l'aereo farebbe un giro intero
            const double ora = m->volo().aereo().stato().z;
            ComandiBanco giu;
            giu.volo.dir_y = (ora - z) / DT > -60.0 ? -1 : 0;
            z = ora;
            m->passo(giu, DT);
        }
        REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
        const TelemetriaVolo s = rifatto(m->ultimo_replay());
        CHECK(std::count_if(s.eventi.begin(), s.eventi.end(), [](const auto& e) { return e.tipo == EventoTel::schianto; }) == 1);
        CHECK(std::count_if(s.eventi.begin(), s.eventi.end(), [](const auto& e) { return e.tipo == EventoTel::inizio; }) == 1);
        m->pagina_debriefing(ScenaMissione::PAGINA_TELEMETRIA);
        controlla(*m, "debriefing, lo schianto");
    }
    {
        auto m = gioco(c);
        parti(*m);
        for (int i = 0; i < 60 * 7; ++i) m->passo({}, DT);
        m->gioco_chiuso();
        REQUIRE(fs::exists(file_tel(m->ultimo_replay())));
        rifatto(m->ultimo_replay());
    }
    {
        ScenaReplay q(DATI, RegistroComandi::carica(nastro));
        q.salva_replay_in(c.c);
        q.completa();
        const std::size_t prima = c.tutto().size();
        q.salta(3.0);
        q.completa();
        CHECK(c.tutto().size() == prima);   // rivedere non scrive niente
        q.passo(riparti(), DT);
        REQUIRE(q.ripreso());
        for (int i = 0; i < 120; ++i) q.passo({}, DT);
        q.passo(fine(), DT);
        REQUIRE(q.dal_vivo().fase() == ScenaMissione::Fase::debriefing);
        REQUIRE(fs::exists(file_tel(q.dal_vivo().ultimo_replay())));
        CHECK(rifatto(q.dal_vivo().ultimo_replay()).campioni() >= 5);
    }
}

// --- i numeri ---

TEST_CASE("nodo 121: ogni numero al cursore è quello del campione, e minimo, massimo e media sono quelli rifatti a parte sul tratto che si vede") {
    const auto t = in_comune(finta(500));
    F f;
    f.imposta(t, nullptr, true);
    std::mt19937 caso(5);
    for (int giro = 0; giro < 400; ++giro) {
        f.cursore(static_cast<int>(caso() % 500));
        if (giro % 3 == 0) f.ingrandisci(caso() % 3 ? 1 : -1, f.cursore());
        if (giro % 7 == 0) f.scorri(static_cast<int>(caso() % 200) - 100);
        REQUIRE(f.da() >= 0);
        REQUIRE(f.a() <= 499);
        CHECK(f.passo_al_cursore() == static_cast<std::uint32_t>(60 * f.cursore() + 1));
        for (int g = 0; g < N_GRANDEZZE_TEL; ++g) {
            const auto q = static_cast<Grandezza>(g);
            const int campo = dati_grandezza(q).campo;
            const auto vero = [&](int i) { return campo < 0 ? consumo_al_minuto(*t, i) : t->valore(static_cast<CampoTel>(campo), i); };
            CHECK(f.al_cursore(q, false) == vero(f.cursore()));
            double lo = 1e18, hi = -1e18, somma = 0.0;
            int n = 0;
            for (int i = f.da(); i <= f.a(); ++i)
                if (const auto v = vero(i)) lo = std::min(lo, *v), hi = std::max(hi, *v), somma += *v, ++n;
            const TrattoTel m = f.nel_tratto(q, false);
            CHECK(m.minimo.has_value() == (n > 0));
            if (n == 0 || !m.minimo) continue;
            CHECK(*m.minimo == lo);
            CHECK(*m.massimo == hi);
            CHECK(*m.media == doctest::Approx(somma / n));
        }
    }
}

TEST_CASE("nodo 121: un picco di un solo campione si vede a ogni ingrandimento, in ogni posto, pieno e tratteggiato") {
    const int n = 5000;
    Tela t;
    const Rettangolo r{72, 100, 628, 60};
    for (const bool tratteggio : {false, true})
        for (const int dove : {1, 777, 2500, 4321, 4998}) {
            std::vector<double> v(static_cast<std::size_t>(n), 0.0);
            v[static_cast<std::size_t>(dove)] = 100.0;
            grafici::Finestra w = grafici::finestra(0, n, 0, n - 1);
            for (int z = 0; z < 12; ++z) {
                const grafici::Asse a{r.x, r.w, static_cast<double>(w.da), static_cast<double>(w.a())};
                const grafici::Scala s = grafici::scala_tonda(grafici::estremi(v, a.u0, a.u1), 4, 10.0);
                CHECK(s.hi >= 100.0);
                t.rettangolo_pieno(0, 0, TELA.w, TELA.h, 0);
                grafici::curva(t, r, a, s, {&v, 0, 200, tratteggio, 0.0});
                const int x = a.x_di(dove), y = s.y_di(r, 100.0);
                bool c_e = false;
                for (int k = -1; k <= 1; ++k) c_e = c_e || t.at(x + k, y) == 200;
                CHECK_MESSAGE(c_e, "picco a " << dove << ", finestra " << w.da << "-" << w.a());
                w = grafici::ingrandita(w, 0, n - 1, 1, dove);
                CHECK(w.da <= dove);
                CHECK(w.a() >= dove);
            }
        }
}

TEST_CASE("nodo 121: le tacche del tempo e i nomi degli eventi non si toccano a nessun ingrandimento, anche fitti") {
    const Cartella c("fitti");
    TelemetriaVolo t = finta(3700, 1, "corridoio_di_fulda_la_missione_dal_nome_piu_lungo_che_ci_sia_mai_stato");
    t.eventi.clear();
    t.eventi.push_back({1, EventoTel::inizio, {}});
    for (std::uint32_t k = 0; k < 120; ++k) t.eventi.push_back({6000 + 40 * k, static_cast<EventoTel>(1 + k % 8), k % 3 ? "AN/MPQ-46 DELLA 3ª BATTERIA" : ""});
    t.eventi.push_back({t.passi, EventoTel::fine, {}});
    t.radar.clear();
    for (std::uint32_t k = 0; k < 30; ++k) t.radar.push_back({"RADAR DI SCOPERTA NUMERO " + std::to_string(k), {{1000 + 500 * k, 1400 + 700 * k}}, {{1100 + 500 * k, 1200 + 500 * k}}});
    libretto(c, "001", {{finta(480, 2, t.missione)}, {t}}, "ЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩ");
    auto m = gioco(c, "001");
    fa(*m, laser());
    fa(*m, tasto(2));
    REQUIRE(m->quaderno().telemetria_prima() == 1);
    F& f = m->quaderno().grafici();
    for (const bool due : {false, true}) {
        if (due) m->quaderno().confronta(0);
        REQUIRE(f.a_confronto() == due);
        for (int g = 0; g < F::N_FOGLI; ++g) {
            f.foglio(static_cast<F::Foglio>(g));
            f.tutto();
            f.cursore(110);
            for (int z = 0; z < 9; ++z) {
                m->quaderno().messaggio("");
                controlla(*m, std::string(due ? "a confronto, " : "") + F::nome(f.foglio()) + ", ingrandimento " + std::to_string(z));
                f.ingrandisci(1, 110);
            }
        }
    }
}

TEST_CASE("nodo 121: la rotta sta tutta sulla carta, da un giro di pista a un volo che attraversa il teatro da nord a sud") {
    const Cartella c("carta");
    std::vector<Finta> v;
    const std::vector<std::array<double, 2>> lunghe{{2e3, 1e3}, {30e3, 90e3}, {300e3, 100e3}, {20e3, 170e3}, {60e3, 230e3}, {200e3, 330e3}};
    for (std::size_t k = 0; k < lunghe.size(); ++k) {
        TelemetriaVolo t = finta(400, static_cast<int>(k) + 1);
        const auto metti = [&](CampoTel campo, int i, double m) {
            auto& q = t.campi[static_cast<std::size_t>(campo)];
            q.codici[static_cast<std::size_t>(i)] = static_cast<std::uint16_t>(TelemetriaVolo::PRIMO + std::lround((m - q.zero) / q.passo));
        };
        for (int i = 0; i < 400; ++i) metti(CampoTel::x, i, lunghe[k][0] * (i / 399.0 - 0.5)), metti(CampoTel::y, i, lunghe[k][1] * (0.5 - i / 399.0));
        v.push_back({t});
    }
    libretto(c, "001", v);
    auto m = gioco(c, "001");
    fa(*m, laser());
    fa(*m, tasto(2));
    Q& q = m->quaderno();
    F& f = q.grafici();
    Tela t;
    for (int k = 0; k < static_cast<int>(v.size()); ++k) {
        q.apri_telemetria(k);
        f.foglio(F::Foglio::rotta), f.tutto(), q.messaggio(""), q.disegna(t);
        REQUIRE(f.vista_carta());
        const VistaCarta& carta = *f.vista_carta();
        for (const int i : {0, 200, 399}) {
            int x, y;
            carta.schermo(*v[static_cast<std::size_t>(k)].t.valore(CampoTel::x, i), *v[static_cast<std::size_t>(k)].t.valore(CampoTel::y, i), x, y);
            INFO("volo " << k << ", campione " << i << ": " << x << ", " << y);
            CHECK(carta.contiene(x, y));
        }
        controlla(*m, "la rotta " + std::to_string(k));
    }
}

// --- il confronto ---

TEST_CASE("nodo 121: con sé stessa la differenza è zero dappertutto; scambiate, cambiano solo i segni; il momento si sceglie fra quelli che hanno tutte e due") {
    const auto a = in_comune(finta(480, 1)), b = in_comune(finta(530, 2));
    F f, g;
    f.imposta(a, a, true);
    CHECK(f.spostamento() == 0);
    for (int i = 0; i < 480; i += 7) {
        f.cursore(i);
        for (int k = 0; k < N_GRANDEZZE_TEL; ++k) CHECK(f.al_cursore(static_cast<Grandezza>(k), false) == f.al_cursore(static_cast<Grandezza>(k), true));
    }
    f.imposta(a, b, true), g.imposta(b, a, true);
    for (int q = 0; q < F::N_ALLINEA; ++q) {
        const auto momento = static_cast<F::Momento>(q);
        REQUIRE(f.si_allinea(momento));
        f.allinea(momento), g.allinea(momento);
        CHECK(f.spostamento() == -g.spostamento());
        for (int i = 0; i < 480; i += 11) {
            f.cursore(i), g.cursore(i + f.spostamento());
            for (int k = 0; k < N_GRANDEZZE_TEL; ++k) {
                const auto z = static_cast<Grandezza>(k);
                CHECK(f.al_cursore(z, false) == g.al_cursore(z, true));
                CHECK(f.al_cursore(z, true) == g.al_cursore(z, false));
            }
        }
    }
    TelemetriaVolo senza = finta(300, 3);
    std::erase_if(senza.eventi, [](const auto& e) { return e.tipo == EventoTel::sgancio; });
    f.imposta(a, in_comune(senza), true);
    CHECK_FALSE(f.si_allinea(F::Momento::sgancio));
    for (int i = 0; i < 6; ++i) {
        f.allinea_dopo();
        CHECK(f.allinea() != F::Momento::sgancio);
    }
}

// --- il quaderno ---

TEST_CASE("nodo 121: il foglio dice da che cosa conta il tempo: dal decollo solo se le due decollano davvero") {
    using F = FoglioTelemetria;
    const auto in_volo = [](TelemetriaVolo t) {
        std::erase_if(t.eventi, [](const TelemetriaVolo::Evento& e) { return e.tipo == EventoTel::decollo; });
        return std::make_shared<const TelemetriaVolo>(std::move(t));
    };
    const auto a = std::make_shared<const TelemetriaVolo>(finta(300, 1)), b = std::make_shared<const TelemetriaVolo>(finta(300, 2));
    const auto va = in_volo(finta(300, 1)), vb = in_volo(finta(300, 2));
    F f;
    f.imposta(a, nullptr, true);
    CHECK(f.da_quando() == "DALL'INIZIO");
    f.imposta(a, b, true);
    CHECK(f.da_quando() == "DAL DECOLLO");
    f.imposta(va, b, true);
    CHECK(f.da_quando() == "DAL DECOLLO O INIZIO");
    f.imposta(va, vb, true);
    CHECK(f.da_quando() == "DALL'INIZIO");
    CHECK(f.spostamento() == 0);
    f.allinea(F::Momento::sgancio);
    CHECK(f.da_quando() == "DAL PRIMO SGANCIO");
}

TEST_CASE("nodo 121: dalla linguetta l'ultima sortita che ce l'ha, dalla scheda la sua; ricorda dov'era; ogni scritta sta nel suo foglio") {
    const Cartella c("quaderno");
    libretto(c, "001", {{finta(480, 1)}, {finta(520, 2)}, {finta(300, 3, "occhio_della_rhon")}, {finta(200, 4), false}, {finta(210, 5), false, false}});
    libretto(c, "002", {{finta(600, 6)}}, "ALTRO");
    auto m = gioco(c, "001");
    fa(*m, laser());
    fa(*m, tasto(2));
    Q& q = m->quaderno();
    CHECK(q.sezione() == Q::Sezione::telemetria);
    REQUIRE(q.telemetria_prima() == 2);
    F& f = q.grafici();
    for (int g = 0; g < F::N_FOGLI; ++g) controlla(*m, std::string("foglio ") + F::nome(f.foglio())), fa(*m, pagina(1));
    CHECK(f.foglio() == F::Foglio::volo);
    // il cursore: un secondo al tocco, più svelto se tenuto; passando da un foglio all'altro resta dov'è
    f.cursore(100);
    fa(*m, freccia(1, 0));
    CHECK(f.cursore() == 101);
    for (int i = 0; i < 90; ++i) m->passo(freccia(1, 0), DT);
    m->passo({}, DT);
    CHECK(f.cursore() > 140);
    const int qui = f.cursore();
    fa(*m, pagina(1)), fa(*m, manetta(1));
    CHECK(f.cursore() == qui);
    CHECK(f.a() - f.da() + 1 == 150);
    const int da = f.da();
    fa(*m, pedale(-1));
    CHECK(f.da() < da);
    CHECK(f.cursore() == qui);
    // chiuso e riaperto: lo stesso posto
    fa(*m, laser());
    CHECK(m->fase() == ScenaMissione::Fase::scelta);
    fa(*m, laser());
    CHECK(q.sezione() == Q::Sezione::telemetria);
    CHECK(f.cursore() == qui);
    CHECK(f.foglio() == F::Foglio::assetto);
    // la scelta: a confronto, prima la stessa missione, poi le altre; anche dell'altro pilota
    q.apri_telemetria(1);
    CHECK(q.telemetria_prima() == 1);
    fa(*m, confronto());
    REQUIRE(q.vista() == Q::Vista::scelta_telemetria);
    controlla(*m, "la scelta");
    std::vector<int> ordine;
    for (const Q::Cella& k : q.celle())
        if (k.che == Q::Che::tel_sortita) ordine.push_back(k.a);
    REQUIRE(ordine.size() == 5u);   // tutte meno quella che si guarda
    CHECK(q.archivio().sortite[static_cast<std::size_t>(ordine.back())].f.missione == "occhio_della_rhon");
    CHECK(std::any_of(ordine.begin(), ordine.end(), [&](int i) { return q.archivio().piloti[static_cast<std::size_t>(q.archivio().sortite[static_cast<std::size_t>(i)].pilota)].numero == "002"; }));
    fa(*m, esc());
    CHECK(q.vista() == Q::Vista::telemetria);
    q.confronta(0);
    REQUIRE(f.a_confronto());
    for (int g = 0; g < F::N_FOGLI; ++g) controlla(*m, std::string("a confronto, ") + F::nome(f.foglio())), fa(*m, pagina(1));
    fa(*m, tasto(5));
    CHECK(q.telemetria_prima() == 0);
    CHECK(q.telemetria_seconda() == 1);
    fa(*m, confronto());
    CHECK_FALSE(f.a_confronto());
    // chi non ha il .tel: si dice, e si dice che cosa si può fare; senza nastro non lo si promette
    std::vector<std::string> testi;
    q.apri_telemetria(3);
    CHECK(f.vuoto());
    controlla(*m, "senza .tel", &testi);
    CHECK(std::find(testi.begin(), testi.end(), "RIFÀ LA TELEMETRIA DAL NASTRO") != testi.end());
    testi.clear();
    q.apri_telemetria(4);
    controlla(*m, "senza niente", &testi);
    CHECK(std::find(testi.begin(), testi.end(), "RIFÀ LA TELEMETRIA DAL NASTRO") == testi.end());
}

TEST_CASE("nodo 121: senza sortite, con la cartella vuota e col file rovinato il foglio lo dice") {
    {
        const Cartella c("vuota");
        auto m = gioco(c);
        fa(*m, laser()), fa(*m, tasto(2));
        controlla(*m, "nessun volo");
        for (const ComandiBanco& k : {invio(), confronto(), riparti(), fine(), tasto(4), tasto(5), freccia(1, 0), freccia(0, 1), manetta(1)}) fa(*m, k), controlla(*m, "nessun volo, un tasto");
        CHECK(c.tutto().empty());
    }
    {
        const Cartella c("rovinata");
        libretto(c, "001", {{finta(100, 1)}});
        c.scrivi("v001_1.tel", "PRZTEL ma non lo è");
        auto m = gioco(c, "001");
        fa(*m, laser()), fa(*m, tasto(2));
        CHECK(m->quaderno().grafici().vuoto());
        controlla(*m, "rovinata");
        // il .tel di un'altra sortita col nome di questa
        REQUIRE(salva_tel(finta(100, 2), c.c + "/v001_1.tel"));
        m->quaderno().rileggi();
        CHECK(m->quaderno().grafici().vuoto());
    }
}

TEST_CASE("nodo 121: un volo ancora al tavolo non ha telemetria, né grafici né .csv; col rapporto consegnato sì") {
    const Cartella c("tavolo");
    libretto(c, "001", {{finta(100, 1)}, {finta(110, 2, "occhio_della_rhon")}});
    Q q(DATI, nullptr, std::vector<std::uint8_t>(static_cast<std::size_t>(LARGHEZZA_TELA) * ALTEZZA_TELA, 100));
    Q::Contesto k;
    k.cartella = c.c + "/libretti", k.in_uso = "001", k.aperta = finta(110, 2, "occhio_della_rhon").chiave();
    q.apri(k);
    REQUIRE(q.archivio().sortite.at(1).aperta);
    const auto prima = c.tutto();
    q.vai(Q::Sezione::telemetria);
    CHECK(q.telemetria_prima() == 0);
    q.apri_telemetria(1);
    CHECK(q.vista() == Q::Vista::sezione);
    CHECK(q.telemetria_prima() == 0);
    q.confronta(1);
    CHECK_FALSE(q.grafici().a_confronto());
    CHECK(c.tutto() == prima);
    k.aperta.clear();
    q.lascia();
    q.apri(k);
    q.apri_telemetria(1);
    CHECK(q.telemetria_prima() == 1);
    CHECK_FALSE(q.grafici().vuoto());
    CHECK(q.scrive_csv());
    CHECK(fs::exists(c.c + "/v001_2.csv"));
}

TEST_CASE("nodo 121: dal nastro si rifà un pezzo per volta, si può smettere, e torna uguale; poi al replay dall'istante del cursore, e ritorno allo stesso posto") {
    const Cartella c("rifare");
    auto m = gioco(c);
    parti(*m);
    for (int i = 0; i < 60 * 9; ++i) m->passo({}, DT);
    m->passo(fine(), DT);
    const std::string tel = file_tel(m->ultimo_replay());
    const auto vero = byte_di(tel);
    REQUIRE_FALSE(vero.empty());
    fs::remove(tel);
    m->apri_scelta();
    fa(*m, laser()), fa(*m, tasto(2));
    Q& q = m->quaderno();
    REQUIRE(q.grafici().vuoto());
    const Q::Cella* rifai = nullptr;
    for (const Q::Cella& k : q.celle())
        if (k.che == Q::Che::tel_rifai) rifai = &k;
    REQUIRE(rifai);
    const ComandiBanco sul_bottone = clic(mezzo_x(rifai->r), mezzo_y(rifai->r));
    m->passo(sul_bottone, DT);
    CHECK(q.rifacendo());
    CHECK(m->telemetria_da_rifare());
    controlla(*m, "si rifà");
    fa(*m, esc());   // si smette
    CHECK_FALSE(q.rifacendo());
    CHECK_FALSE(m->telemetria_da_rifare());
    CHECK_FALSE(fs::exists(tel));
    CHECK(m->fase() == ScenaMissione::Fase::quaderno);
    m->passo(sul_bottone, DT);
    for (int i = 0; i < 20000 && m->telemetria_da_rifare(); ++i) m->passo({}, DT);
    REQUIRE_FALSE(q.grafici().vuoto());
    CHECK(byte_di(tel) == vero);
    controlla(*m, "rifatta");
    // al replay da lì, e ritorno
    fa(*m, pagina(1));
    q.grafici().cursore(4);
    fa(*m, riparti());
    REQUIRE(m->fase() == ScenaMissione::Fase::replay);
    REQUIRE(m->replay());
    for (int i = 0; i < 20000 && (m->replay()->stato() != ScenaReplay::Stato::riproduzione || !m->replay()->in_pausa()); ++i) m->passo({}, DT);
    CHECK(m->replay()->cursore() == 241u);
    for (int i = 0; i < 10 && m->fase() == ScenaMissione::Fase::replay; ++i) fa(*m, esc());
    REQUIRE(m->fase() == ScenaMissione::Fase::quaderno);
    CHECK(q.sezione() == Q::Sezione::telemetria);
    CHECK(q.grafici().cursore() == 4);
    CHECK(q.grafici().foglio() == F::Foglio::assetto);
}

TEST_CASE("nodo 121: sfogliare a caso con tasti e mouse non cambia un byte di libretti e nastri") {
    const Cartella c("a_caso");
    libretto(c, "001", {{finta(480, 1)}, {finta(520, 2)}, {finta(9, 3)}, {finta(200, 4), false}});
    libretto(c, "002", {{finta(600, 6)}});
    const auto prima = c.tutto();
    auto m = gioco(c, "001");
    std::mt19937 caso(121);
    fa(*m, laser()), fa(*m, tasto(2));
    Tela t;
    int confronti = 0;
    for (int i = 0; i < 3000; ++i) {
        ComandiBanco k;
        const int x = static_cast<int>(caso() % 960), y = static_cast<int>(caso() % 540);
        switch (caso() % 14) {
            case 0: k = tasto(static_cast<int>(caso() % 7)); break;
            case 1: k = freccia(static_cast<int>(caso() % 3) - 1, static_cast<int>(caso() % 3) - 1); break;
            case 2: k = pagina(caso() % 2 ? 1 : -1); break;
            case 3: k = invio(); break;
            case 4: k = confronto(); break;
            case 5: k = manetta(caso() % 2 ? 1 : -1); break;
            case 6: k = pedale(caso() % 2 ? 1 : -1); break;
            case 7: k.ingrandisci = true; break;
            case 8: k = clic(x, y, caso() % 2 ? ClicSchermo::Tipo::ingrandisci : ClicSchermo::Tipo::riduci); break;
            case 9: k = clic(x, y, ClicSchermo::Tipo::trascina); break;
            case 10: if (m->quaderno().vista() != Q::Vista::sezione) k = esc(); break;
            case 11: if (caso() % 8 == 0) k = fine(); break;   // la tabella
            default: k = clic(x, y); break;
        }
        if (m->quaderno().vista() == Q::Vista::titolare) k = esc();   // «usa questo» cambia le opzioni, ed è voluto
        fa(*m, k);
        if (m->fase() == ScenaMissione::Fase::scelta) fa(*m, laser());
        if (m->quaderno().vista() == Q::Vista::sezione && m->quaderno().sezione() != Q::Sezione::telemetria && caso() % 3 == 0) fa(*m, tasto(2));
        REQUIRE(m->fase() == ScenaMissione::Fase::quaderno);   // i nastri finti non si rivedono: lo dice, e resta lì
        confronti += m->quaderno().grafici().a_confronto();
        if (i % 40 == 0) m->disegna(t, 1.0, {});
    }
    CHECK(confronti > 50);
    auto dopo = c.tutto();
    for (auto q = dopo.begin(); q != dopo.end();) q = q->first.ends_with(".csv") || q->first == "opzioni.txt" ? dopo.erase(q) : std::next(q);
    CHECK(dopo == prima);
}

TEST_CASE("nodo 121: il .csv ha una riga per campione con le unità, poi gli eventi, col punto e virgola e la virgola dei decimali") {
    const TelemetriaVolo t = finta(130);
    const std::string s = in_csv(t);
    CHECK(s.starts_with("\xEF\xBB\xBFtempo (s);x (m);y (m);quota (m);"));
    std::vector<std::string> righe;
    for (std::size_t p = 0; p < s.size();) {
        const std::size_t q = s.find("\r\n", p);
        REQUIRE(q != std::string::npos);
        righe.push_back(s.substr(p, q - p)), p = q + 2;
    }
    REQUIRE(righe.size() == 1u + 130u + 1u + 1u + t.eventi.size() + 5u - 1u);   // quattro tratti di radar: tre in traccia, uno sotto tiro
    for (int i = 0; i <= 130; ++i) {
        CHECK(std::count(righe[static_cast<std::size_t>(i)].begin(), righe[static_cast<std::size_t>(i)].end(), ';') == N_CAMPI_TEL + 1);
        CHECK((i == 0 || righe[static_cast<std::size_t>(i)].find('.') == std::string::npos));
    }
    CHECK(righe[131].empty());
    CHECK(righe[132] == "evento;da (s);a (s);durata (s);che cosa");
    CHECK(righe[1].starts_with("0,02;"));
    CHECK(righe[2].starts_with("1,02;"));
    CHECK(righe[1].ends_with(";"));   // il consumo nel primo minuto non c'è
    CHECK_FALSE(righe[100].ends_with(";"));
    CHECK(s.find("KAB-500L") != std::string::npos);
}

// --- i costi ---

TEST_CASE("nodo 121: con un'ora di volo, da sola e a confronto, ogni immagine sta sotto i 16,7 ms, e il file si legge in un attimo") {
    const Cartella c("costo");
    libretto(c, "001", {{finta(480, 1)}, {finta(3700, 2)}, {finta(3800, 3)}});
    const auto ms = [](const std::function<void()>& f) {   // il migliore di cinque
        double m = 1e9;
        for (int k = 0; k < 5; ++k) {
            const auto da = OrologioCpu::now();
            f();
            m = std::min(m, std::chrono::duration<double, std::milli>(OrologioCpu::now() - da).count());
        }
        return m;
    };
    const double leggere = ms([&] { CHECK(leggi_tel(c.c + "/v001_3.tel").buona()); });
    MESSAGE("un'ora di volo si legge in " << leggere << " ms");
    CHECK(leggere < 50.0);
    auto m = gioco(c, "001");
    fa(*m, laser()), fa(*m, tasto(2));
    Q& q = m->quaderno();
    F& f = q.grafici();
    Tela t;
    for (const int seconda : {-1, 1}) {
        q.confronta(seconda);
        for (int g = 0; g < F::N_FOGLI; ++g) {
            f.foglio(static_cast<F::Foglio>(g));
            f.tutto();
            q.messaggio(""), q.disegna(t);   // la carta, la prima volta
            int u = 100;
            const double muovere = ms([&] { f.cursore(u += 7), q.messaggio(""), q.disegna(t); });
            const double zoom = ms([&] { f.ingrandisci(1, u), q.messaggio(""), q.disegna(t); });
            MESSAGE(std::string(seconda < 0 ? "sola, " : "a confronto, ") << std::string(F::nome(f.foglio())) << ": cursore " << muovere << " ms, ingrandire " << zoom << " ms");
            CHECK(muovere < 16.7);
            CHECK(zoom < 16.7);
        }
    }
}
