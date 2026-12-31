// Nodo 122 (1.16.0): i lotti del mondo popolato. Lo strato 0 congelato, i file di lotto e i loro errori, l'identità, le lapidi, la presenza, e ogni
// punto del gioco che legge un corpo del mondo, uno per prova: disegno, ombre, urti, bombe, cannone, incendi, macerie, foto, fascicolo, conto dei civili.
//
// I lotti di prova stanno in engine/test/lotti e il gioco non li legge: le prove costruiscono una cartella di dati provvisoria, tutta di collegamenti a
// data/, con quei file in più. Il 950 mette dei bersagli in un campo vuoto; il 951 dice di essere della 1.17.0 e li nasconde con le sue lapidi: con la
// versione del mondo si passa dall'uno all'altro senza cambiare dati, come farà un nastro vecchio in una versione futura.
//
// I valori della 1.15.0 vengono dal binario di allora, non da questo motore.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "doctest.h"
#include "grafica/camera.hpp"
#include "grafica/mondo_del_volo.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "stato_teatro.hpp"
#include "volo_prova.hpp"

#ifdef __linux__
#include <unistd.h>
#endif

using namespace prizrak;
namespace fs = std::filesystem;

namespace {
const std::string DATI = PRIZRAK_DATI, LOTTI_DI_PROVA = std::string(PRIZRAK_DATI) + "/../engine/test/lotti";
constexpr double DT = 1.0 / 60.0;
constexpr VersioneMondo V1160{1, 16, 0}, V1170{1, 17, 0};

std::string leggi(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}

// SHA-256 (FIPS 180-4), per i file congelati
std::string sha256(const std::string& s) {
    static constexpr std::uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74,
        0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d,
        0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e,
        0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
        0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    std::array<std::uint32_t, 8> h{0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::string m = s + '\x80';
    while (m.size() % 64 != 56) m += '\0';
    for (int i = 7; i >= 0; --i) m += static_cast<char>(static_cast<std::uint64_t>(s.size()) * 8 >> (8 * i) & 0xFF);
    const auto gira = [](std::uint32_t x, int n) { return x >> n | x << (32 - n); };
    for (std::size_t p = 0; p < m.size(); p += 64) {
        std::uint32_t w[64];
        for (std::size_t i = 0; i < 16; ++i) {
            w[i] = 0;
            for (std::size_t k = 0; k < 4; ++k) w[i] = w[i] << 8 | static_cast<unsigned char>(m[p + i * 4 + k]);
        }
        for (std::size_t i = 16; i < 64; ++i) w[i] = w[i - 16] + (gira(w[i - 15], 7) ^ gira(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (gira(w[i - 2], 17) ^ gira(w[i - 2], 19) ^ w[i - 2] >> 10);
        auto q = h;
        for (std::size_t i = 0; i < 64; ++i) {
            const std::uint32_t a = q[7] + (gira(q[4], 6) ^ gira(q[4], 11) ^ gira(q[4], 25)) + ((q[4] & q[5]) ^ (~q[4] & q[6])) + K[i] + w[i];
            const std::uint32_t b = (gira(q[0], 2) ^ gira(q[0], 13) ^ gira(q[0], 22)) + ((q[0] & q[1]) ^ (q[0] & q[2]) ^ (q[1] & q[2]));
            q = {a + b, q[0], q[1], q[2], q[3] + a, q[4], q[5], q[6]};
        }
        for (std::size_t i = 0; i < 8; ++i) h[i] += q[i];
    }
    std::string r;
    for (const std::uint32_t v : h) {
        char b[16];
        std::snprintf(b, sizeof b, "%08x", v);
        r += b;
    }
    return r;
}

// Una cartella di dati uguale a data/, di soli collegamenti, coi lotti che servono. Sparisce con l'oggetto
struct CartellaDati {
    fs::path c;
    explicit CartellaDati(const std::string& nome, bool eichhof = true) {
#ifdef __linux__
        const std::string mio = std::to_string(getpid());
#else
        const std::string mio = "x";
#endif
        c = fs::temp_directory_path() / ("prizrak_prove_122_" + mio + "_" + nome);
        togli();
        fs::create_directories(c / "mondo" / "lotti");
        const fs::path d = fs::canonical(DATI);
        for (const auto& e : fs::directory_iterator(d))
            if (e.path().filename() != "mondo") fs::create_symlink(e.path(), c / e.path().filename());
        for (const auto& e : fs::directory_iterator(d / "mondo"))
            if (e.path().filename() != "lotti") fs::create_symlink(e.path(), c / "mondo" / e.path().filename());
        if (eichhof) metti(d / "mondo" / "lotti" / "01_eichhof.toml", "01_eichhof.toml");
    }
    CartellaDati(const CartellaDati&) = delete;
    CartellaDati& operator=(const CartellaDati&) = delete;
    ~CartellaDati() { togli(); }
    void togli() const {
        std::error_code e;
        fs::remove_all(c, e);   // non segue i collegamenti
    }
    void metti(const fs::path& da, const std::string& nome) const { fs::copy_file(da, c / "mondo" / "lotti" / nome, fs::copy_options::overwrite_existing); }
    void scrivi(const std::string& nome, const std::string& testo) const { std::ofstream(c / "mondo" / "lotti" / nome, std::ios::binary) << testo; }
    std::string s() const { return c.string(); }
};

// data/ più i lotti 950 e 951
const std::string& mondo_di_prova() {
    static const CartellaDati c("lotti");
    static const std::string s = [] {
        c.metti(LOTTI_DI_PROVA + "/950_bersagli.toml", "950_bersagli.toml");
        c.metti(LOTTI_DI_PROVA + "/951_lapidi.toml", "951_lapidi.toml");
        return c.s();
    }();
    return s;
}

const Terreno& terreno() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}

constexpr std::uint64_t id_di(std::uint32_t blocco, std::uint32_t indice) { return static_cast<std::uint64_t>(blocco) << 32 | indice; }
constexpr std::uint64_t id_lotto(std::uint32_t lotto, std::uint32_t uid) { return id_di(blocco_di_lotto(lotto), uid * 2u); }
// i corpi dello strato 0 che il lotto 951 nasconde: una casa generata a ovest di Fulda e un M35 posato a Eichhof
constexpr std::uint64_t CASA_0 = id_di(8117, 13), M35_0 = id_di(6948, 48);

std::vector<std::uint64_t> presenti(const SceltaLotti& s) {
    std::vector<std::uint64_t> v;
    for (const auto& p : s.posati) v.push_back(id_di(p.blocco, p.indice));
    return v;
}
std::vector<std::uint64_t> presenti(const VoloProva& v) { return presenti(v.mondo().scelta()); }

ContestoLotti contesto(int gradino, int giorno = 290, double ora = 12.0, VersioneMondo ver = V1160) {
    ContestoLotti c;
    c.versione = ver, c.gradino = gradino, c.giorno = giorno, c.ora_h = ora;
    return c;
}

// I quattro casi di ogni riga della tabella: l'oggetto c'è; la presenza lo toglie; una lapide lo nasconde; la regola è spenta
enum class Caso { presente, assente, lapide, spenta };
constexpr const char* NOMI_CASI[] = {"presente", "assente", "sotto una lapide", "regola spenta"};

std::unique_ptr<VoloProva> volo(Caso k, const StatoTeatro* stato = nullptr) {
    auto v = std::make_unique<VoloProva>(mondo_di_prova());
    RegoleVolo r;
    r.lotti_122 = k != Caso::spenta;
    r.lotti_fino = k == Caso::lapide ? V1170 : V1160;
    v->imposta_regole(r);
    v->gradino(k == Caso::assente ? Gradino::crisi : Gradino::guerra_fredda);
    if (stato) v->imposta_stato(*stato);
    v->imposta_partenza(50.20, 10.4422, 500.0, 0.0);
    return v;
}

struct Posto {
    double x = 0, y = 0, z = 0;
};
Posto posto(std::uint64_t id) {
    static const auto m = Popolamento::carica(mondo_di_prova(), terreno());
    ContestoLotti c = contesto(0);
    const SceltaLotti s = m->scegli(c);
    Popolamento::CorpoVicino q;
    REQUIRE(m->corpo(static_cast<std::uint32_t>(id >> 32), static_cast<std::uint32_t>(id), q, &s));
    return {q.x, q.y, q.z};
}

using Vede = std::function<bool(VoloProva&, std::uint64_t)>;
// Una riga della tabella: chi legge vede l'oggetto di lotto solo nel primo caso, e il corpo dello strato 0 in tutti tranne che sotto la lapide
void riga(std::uint32_t uid, std::uint64_t strato0, const Vede& vede) {
    for (const Caso k : {Caso::presente, Caso::assente, Caso::lapide, Caso::spenta}) {
        CAPTURE(NOMI_CASI[static_cast<int>(k)]);
        if (uid) {
            const auto v = volo(k);
            CHECK(vede(*v, id_lotto(950, uid)) == (k == Caso::presente));
        }
        if (strato0 && k != Caso::assente) {
            const auto v = volo(k);
            CHECK(vede(*v, strato0) == (k != Caso::lapide));
        }
    }
}

bool danneggiato(const VoloProva& v, std::uint64_t id) {
    const auto b = v.danni_mondo().find(static_cast<std::uint32_t>(id >> 32));
    return b != v.danni_mondo().end() && b->second.count(static_cast<std::uint32_t>(id)) > 0;
}

void passi(VoloProva& v, int n) {
    ComandiBanco c;
    c.volo.quota = true;
    for (int i = 0; i < n; ++i) v.passo(c, DT);
}

// il fotogramma dei corpi, da ovest dell'oggetto e un po' sopra, a quella distanza
Popolamento::Scena raccolta(const VoloProva& v, const Posto& p, double distanza) {
    Popolamento::Scena s;
    const Camera cam({p.x - distanza, p.y, p.z + distanza * 0.2 + 2.0}, 90.0, -11.0, 0.0, {0, 0, 960, 540}, 60.0);
    v.mondo().raccogli(cam, 45000.0, 0.0, &v.danni_mondo(), nullptr, nullptr, s);
    return s;
}
template <typename L>
bool c_e(const L& lista, const Posto& p) {
    return std::any_of(lista.begin(), lista.end(), [&](const auto& i) { return std::abs(i.x - p.x) < 0.2 && std::abs(i.y - p.y) < 0.2; });
}

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
}  // namespace

// --- 1. lo strato 0 e i lotti congelati ---

TEST_CASE("lotti 1.16.0: mondo.bin e ostacoli.bin non cambiano di un byte") {
    // Se questa prova fallisce, NON aggiornare i numeri qui sotto. Gli id dei danni sono posizioni dentro mondo.bin: cambiarlo sposta su altri
    // corpi i danni riportati in testa ai nastri, e fa divergere quelli che colpiscono il mondo. Per aggiungere si scrive un lotto (data/mondo/lotti), per togliere
    // un lotto con una lapide: tools/mondo/README.md
    INFO("mondo.bin e ostacoli.bin sono congelati dalla 1.16.0: se cambiano, i danni riportati nei nastri finiscono su altri corpi e i nastri divergono. Si aggiunge con un lotto, si toglie con una lapide (tools/mondo/README.md)");
    CHECK(sha256("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(sha256(leggi(DATI + "/mondo/mondo.bin")) == "41e6368b37d3f71093410d0bcc95460f1089a67c8558eea5588cc5201c20f709");
    CHECK(sha256(leggi(DATI + "/mondo/ostacoli.bin")) == "30102ed59c30e75a9e53d93ecd50cea9cf3e365e7a6960bf101ec37d536e9038");
}

TEST_CASE("lotti 1.16.0: un lotto pubblicato non si tocca più") {
    // Un lotto nuovo si aggiunge qui col suo SHA-256 (python3 -I tools/mondo/lotti.py --sha), quando esce la versione che lo porta. Uno che c'è già non si
    // aggiorna mai: si corregge con un lotto nuovo, che lo nasconde con una lapide e mette l'oggetto giusto
    const std::map<std::string, std::string> pubblicati{
        {"01_eichhof.toml", "a2f70629dc3a54b9816d701388a0e186bb176fa563a0b2033ee3e71636800d56"},   // 1.16.0
    };
    std::set<std::string> visti;
    for (const auto& e : fs::directory_iterator(DATI + "/mondo/lotti")) {
        const std::string nome = e.path().filename().string();
        CAPTURE(nome);
        const auto it = pubblicati.find(nome);
        INFO("un lotto pubblicato è congelato: cambiarlo muove o toglie oggetti che i nastri ricordano. Si corregge con un lotto nuovo e una lapide. Se il file è nuovo, va aggiunto all'elenco di questa prova");
        REQUIRE(it != pubblicati.end());
        CHECK(sha256(leggi(e.path())) == it->second);
        visti.insert(nome);
    }
    CHECK(visti.size() == pubblicati.size());   // nessuno è sparito
}

// --- 2. a regola spenta è la 1.15.0; accesa, lo strato 0 è lo stesso ---

namespace {
struct Punto1150 {
    double x, y, raggio;
    std::size_t quanti;
    std::uint64_t somma;
};
// dalla 1.15.0: attorno a 72 punti, quanti corpi e una somma di id, posto, prua, misure e modello, nell'ordine in cui escono
constexpr Punto1150 PUNTI_1150[] = {
    {-12471.3, 28421.4, 400.0, 18, 0x70361D503A4DDAAFull},
    {-15527.3, -5003.8, 1500.0, 1416, 0x407B581A09871D9Cull},
    {79754.1, 42254.1, 3000.0, 7295, 0x4302A1B4CCFD5C4Eull},
    {-86106.2, -54485.5, 400.0, 210, 0xFD0FDAF92EC2B8BEull},
    {2117.4, 13343.4, 1500.0, 391, 0xD91328013FE601F8ull},
    {29643.1, 41142.1, 3000.0, 3032, 0xE9F2AADE2A74D9C1ull},
    {-13410.0, 30022.6, 400.0, 115, 0xF4AC860DE4F31E61ull},
    {-63520.9, -31134.6, 1500.0, 429, 0x149F3E5FC2F301D6ull},
    {-136298.0, -139013.0, 3000.0, 383, 0x86E82F758B188701ull},
    {-97064.0, -138026.0, 400.0, 52, 0x08A5088A12EACF21ull},
    {-64000.0, -137039.0, 1500.0, 631, 0x6B72B35B6BE1376Dull},
    {-24766.0, -136052.0, 3000.0, 62, 0x6A8819D79A04F991ull},
    {14468.0, -135065.0, 400.0, 0, 0x14650FB0739D0383ull},
    {53702.0, -134078.0, 1500.0, 88, 0x9A8C5FADB2F1473Dull},
    {92936.0, -140000.0, 3000.0, 535, 0x2A01D72128727D89ull},
    {126000.0, -139013.0, 400.0, 2, 0xC3FAB68575DB1AE2ull},
    {-138766.0, -100026.0, 1500.0, 120, 0xD028BCD04E37F535ull},
    {-99532.0, -99039.0, 3000.0, 643, 0xC9990940406ED953ull},
    {-60298.0, -98052.0, 400.0, 0, 0x14650FB0739D0383ull},
    {-21064.0, -97065.0, 1500.0, 16, 0x1070231A071B3092ull},
    {12000.0, -96078.0, 3000.0, 255, 0x3C94A70235270742ull},
    {51234.0, -102000.0, 400.0, 0, 0x14650FB0739D0383ull},
    {90468.0, -101013.0, 1500.0, 52, 0x5E39830A927851E8ull},
    {129702.0, -100026.0, 3000.0, 0, 0x14650FB0739D0383ull},
    {-135064.0, -61039.0, 400.0, 0, 0x14650FB0739D0383ull},
    {-102000.0, -60052.0, 1500.0, 19, 0xD00251CDA992CD6Dull},
    {-62766.0, -59065.0, 3000.0, 2545, 0x66EA755542CA4DD3ull},
    {-23532.0, -58078.0, 400.0, 0, 0x14650FB0739D0383ull},
    {15702.0, -64000.0, 1500.0, 12, 0xE9CACB2A832D7E48ull},
    {54936.0, -63013.0, 3000.0, 91, 0x1CC615D5E060B4A0ull},
    {88000.0, -62026.0, 400.0, 1, 0x2A1750829793EFD1ull},
    {127234.0, -61039.0, 1500.0, 47, 0xF117A073EBB942DEull},
    {-137532.0, -22052.0, 3000.0, 442, 0xFBC81925D68E9A26ull},
    {-98298.0, -21065.0, 400.0, 0, 0x14650FB0739D0383ull},
    {-59064.0, -20078.0, 1500.0, 17, 0x4A71A831CD2A227Cull},
    {-26000.0, -26000.0, 3000.0, 1158, 0x336C6B8C4E54B6EFull},
    {13234.0, -25013.0, 400.0, 0, 0x14650FB0739D0383ull},
    {52468.0, -24026.0, 1500.0, 42, 0xB33C2D429531515Full},
    {91702.0, -23039.0, 3000.0, 306, 0x37FCAA279649CD68ull},
    {130936.0, -22052.0, 400.0, 3, 0x6A478679A3CEEB69ull},
    {-140000.0, 16935.0, 1500.0, 372, 0x7C6398EF6475DA60ull},
    {-100766.0, 17922.0, 3000.0, 995, 0x8A7160B6AE26614Dull},
    {-61532.0, 12000.0, 400.0, 0, 0x14650FB0739D0383ull},
    {-22298.0, 12987.0, 1500.0, 239, 0x35747CFAC74B1CADull},
    {16936.0, 13974.0, 3000.0, 860, 0x5406040781A211A9ull},
    {50000.0, 14961.0, 400.0, 0, 0x14650FB0739D0383ull},
    {89234.0, 15948.0, 1500.0, 15, 0x76BE48C7E9B5F7E4ull},
    {128468.0, 16935.0, 3000.0, 857, 0x92175F62D9B8488Eull},
    {-136298.0, 55922.0, 400.0, 0, 0x14650FB0739D0383ull},
    {-97064.0, 50000.0, 1500.0, 6, 0xBCF29DD3C389B9E8ull},
    {-64000.0, 50987.0, 3000.0, 239, 0x4200036633B51397ull},
    {-24766.0, 51974.0, 400.0, 2, 0x21B077DAFD51092Dull},
    {14468.0, 52961.0, 1500.0, 2, 0x8CA0C2F527C10EB4ull},
    {53702.0, 53948.0, 3000.0, 1197, 0x8DF03E8BAB6F6BEEull},
    {92936.0, 54935.0, 400.0, 17, 0x5162660BE32DBC53ull},
    {126000.0, 55922.0, 1500.0, 214, 0x1F1D5D0BB7C373E9ull},
    {-138766.0, 88000.0, 3000.0, 312, 0x495116C96F82B2B9ull},
    {-99532.0, 88987.0, 400.0, 1, 0xFC6676DCCA2B845Aull},
    {-60298.0, 89974.0, 1500.0, 1, 0x2C3B3B3455348679ull},
    {-21064.0, 90961.0, 3000.0, 663, 0x3BAA7EB8D798EF51ull},
    {12000.0, 91948.0, 400.0, 0, 0x14650FB0739D0383ull},
    {51234.0, 92935.0, 1500.0, 13, 0xE63F6E7DCA0C2E73ull},
    {90468.0, 93922.0, 3000.0, 670, 0x59617FDACB9CEC14ull},
    {129702.0, 88000.0, 400.0, 0, 0x14650FB0739D0383ull},
    {-135064.0, 126987.0, 1500.0, 7, 0xB9A685B6FA965203ull},
    {-102000.0, 127974.0, 3000.0, 310, 0xA29A88D30A24A72Full},
    {-62766.0, 128961.0, 400.0, 1, 0xBAE7E8F40B04FB29ull},
    {-23532.0, 129948.0, 1500.0, 107, 0x0533D41C54BF1B30ull},
    {15702.0, 130935.0, 3000.0, 427, 0x98A3DEA5A7EF718Aull},
    {54936.0, 131922.0, 400.0, 0, 0x14650FB0739D0383ull},
    {88000.0, 126000.0, 1500.0, 774, 0xA75EEE06EA4E6002ull},
    {127234.0, 126987.0, 3000.0, 569, 0xBA024FDE18723805ull},
};

std::uint64_t somma(const std::vector<Popolamento::CorpoVicino>& v, std::size_t quanti) {
    std::uint64_t h = 1469598103934665603ull;
    const auto mischia = [&](const void* p, std::size_t q) {
        for (std::size_t i = 0; i < q; ++i) h = (h ^ static_cast<const unsigned char*>(p)[i]) * 1099511628211ull;
    };
    for (std::size_t k = 0; k < std::min(quanti, v.size()); ++k) {
        const auto& c = v[k];
        mischia(&c.blocco, 4), mischia(&c.indice, 4), mischia(&c.x, 4), mischia(&c.y, 4), mischia(&c.z, 4), mischia(&c.prua, 4), mischia(&c.alto, 4), mischia(&c.largo, 4);
        mischia(c.file->data(), c.file->size());
    }
    return h;
}
}  // namespace

TEST_CASE("lotti 1.16.0: attorno a 72 punti gli stessi corpi, nello stesso ordine e con gli stessi id della 1.15.0; i lotti vengono dopo") {
    const auto m = Popolamento::carica(DATI, terreno());
    REQUIRE(m->errori_lotti().empty());
    ContestoLotti c = contesto(1);
    c.accesi = false;
    const SceltaLotti spenta = m->scegli(c), accesa = m->scegli(contesto(1));
    CHECK(spenta.posati.empty());
    REQUIRE(accesa.posati.size() >= 7u);
    std::vector<Popolamento::CorpoVicino> v;
    int con_lotti = 0, non_vuoti = 0;
    for (const Punto1150& p : PUNTI_1150) {
        CAPTURE(p.x);
        CAPTURE(p.y);
        for (const SceltaLotti* s : {static_cast<const SceltaLotti*>(nullptr), &spenta}) {
            m->corpi_vicini(p.x, p.y, p.raggio, v, s);
            CHECK(v.size() == p.quanti);
            CHECK(somma(v, p.quanti) == p.somma);
        }
        m->corpi_vicini(p.x, p.y, p.raggio, v, &accesa);
        CHECK(v.size() >= p.quanti);
        CHECK(somma(v, p.quanti) == p.somma);
        con_lotti += v.size() > p.quanti, non_vuoti += p.quanti > 0;
        for (std::size_t k = p.quanti; k < v.size(); ++k) {
            CHECK((v[k].blocco & LOTTO_BIT) != 0u);
            if (k > p.quanti) CHECK(std::pair{v[k - 1].blocco, v[k - 1].indice} < std::pair{v[k].blocco, v[k].indice});
        }
    }
    CHECK(con_lotti >= 1);
    CHECK(non_vuoti >= 50);
}

TEST_CASE("lotti 1.16.0: i danni riportati scritti dalla 1.15.0 stanno sugli stessi corpi, con e senza lotti") {
    // le righe che la 1.15.0 mette in testa a un nastro, scritte e misurate da lei. (Dalla 1.16.1 anche la campagna in
    // corso passa da una versione all'altra: prove_campagna_1161.cpp)
    const std::string salvato = "T|0.000000|0|0.000000|3\nM|29841432772642|2\nM|29841432772656|3\nM|29841432772668|3\nM|29841432772674|2\nM|34862249541645|3\nM|35416300322835|2\nM|35416300323007|3\n";
    for (const bool lotti : {false, true}) {
        CAPTURE(lotti);
        VoloProva v(DATI);
        RegoleVolo r;
        r.lotti_122 = lotti;
        v.imposta_regole(r);
        v.imposta_stato(StatoTeatro::da_testo(salvato));
        v.imposta_partenza(50.8556, 9.75, 300.0, 270.0);
        CHECK(v.macerie_mondo() == 4);
        CHECK(v.strade_interrotte() == 1);
        CHECK(v.impronta() == 0x5FF2EE1A3E64039Aull);
        for (const auto& [id, stato] : StatoTeatro::da_testo(salvato).corpi) CHECK(v.danni_mondo().at(static_cast<std::uint32_t>(id >> 32)).at(static_cast<std::uint32_t>(id)) == stato);
        passi(v, 300);
        CHECK(v.impronta() == 0x44CE008E27B06577ull);
        CHECK(v.macerie_mondo() == 4);
    }
}

namespace {
void porta_aperta(const std::string& dati, bool accesa) {
    ScenaMissione m(dati, dati + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    m.opzioni_gioco().regole.lotti_122 = accesa;
    PilotaProva p;
    m.passo(invio(), DT);
    while (m.fase() == ScenaMissione::Fase::volo && m.passi() < 60u * 60u * 30u) {
        m.passo(p.comandi(m.volo(), m.missione()), DT);
        if (m.passi() == 600u) CHECK(m.volo().mondo().scelta().posati.empty() == !accesa);
    }
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.passi() == 28776u);
    CHECK(m.impronta() == 0x6A78DFAAD2A08B30ull);
    CHECK(m.missione().esito() == EsitoMissione::parziale);
    CHECK(m.missione().voto() == 3);
    CHECK(m.missione().tempo() == doctest::Approx(479.6).epsilon(0.001));
}
}  // namespace

TEST_CASE("lotti 1.16.0: «Porta aperta» col pilota di prova a regola spenta: impronta 6A78DFAAD2A08B30, 28 776 passi, PARZIALE 3") { porta_aperta(DATI, false); }

TEST_CASE("lotti 1.16.0: «Porta aperta» col pilota di prova a regola accesa, coi lotti di prova in più: la stessa impronta") { porta_aperta(mondo_di_prova(), true); }

// --- 3. i file ---

namespace {
const std::string TESTA = "lotto = 7\ndalla = \"1.16.0\"\n";
const std::string POSTO = "[[posto]]\nnome = \"P\"\nfonti = [\"f\"]\nnatura = \"STIMA\"\n";
const std::string COSA = "[[posto.cosa]]\nuid = 5\nmodello = \"m35_camion\"\nparte = \"militare\"\nlat = 50.5\nlon = 9.9\nprua = 90\npresenza = [1, 0.5, 0, 0]\n";
std::string cambia(std::string s, const std::string& a, const std::string& b) {
    const std::size_t p = s.find(a);
    REQUIRE(p != std::string::npos);
    return s.replace(p, a.size(), b);
}
}  // namespace

TEST_CASE("lotti 1.16.0: ogni file rovinato si salta con un messaggio che dice il file e l'oggetto; quelli buoni restano") {
    const CartellaDati c("rovinati");
    const std::string buono = TESTA + POSTO + COSA, cosa2 = cambia(COSA, "uid = 5", "uid = 6");
    struct Guasto {
        std::string testo;
        std::vector<std::string> deve_dire;
    };
    std::vector<Guasto> g{
        {cambia(buono, "lotto = 7", "lotto = 0"), {"`lotto`"}},
        {cambia(buono, "lotto = 7", "lotto = 70000"), {"`lotto`", "65535"}},
        {cambia(buono, "lotto = 7", "lotto = \"sette\""), {"`lotto`"}},
        {cambia(buono, "lotto = 7", "lotto = 7.5"), {"`lotto`"}},
        {cambia(buono, "lotto = 7\n", ""), {"`lotto`"}},
        {cambia(buono, "1.16.0", "1.16"), {"`dalla`"}},
        {cambia(buono, "1.16.0", "domani"), {"`dalla`"}},
        {cambia(buono, "dalla = \"1.16.0\"\n", ""), {"`dalla`"}},
        {buono + COSA, {"uid 5", "uid doppio"}},
        {buono + POSTO + COSA, {"uid 5", "uid doppio"}},
        {cambia(buono, "uid = 5", "uid = 0"), {"`uid`"}},
        {cambia(buono, "uid = 5", "uid = -5"), {"`uid`"}},
        {cambia(buono, "uid = 5", "uid = 2147483648"), {"`uid`"}},
        {cambia(buono, "uid = 5\n", ""), {"`uid`", "m35_camion"}},
        {cambia(buono, "m35_camion", "camion_che_non_c_e"), {"uid 5", "camion_che_non_c_e", "non c'è"}},
        {cambia(buono, "m35_camion", "../stile/palette"), {"uid 5", "non c'è"}},
        {cambia(buono, "modello = \"m35_camion\"\n", ""), {"uid 5", "senza modello"}},
        {cambia(buono, "m35_camion", std::string(5000, 'a')), {"uid 5", "non c'è"}},   // più lungo di quanto un nome di file possa essere
        {cambia(buono, "lat = 50.5", "lat = 40.0"), {"uid 5", "fuori dal teatro"}},
        {cambia(buono, "lon = 9.9", "lon = 190.0"), {"uid 5", "fuori dal teatro"}},
        {cambia(buono, "lat = 50.5", "lat = nan"), {"uid 5", "`lat`"}},
        {cambia(buono, "lat = 50.5", "lat = inf"), {"uid 5", "`lat`"}},
        {cambia(buono, "lat = 50.5", "lat = \"50\""), {"uid 5", "`lat`"}},
        {cambia(buono, "prua = 90", "prua = 4000"), {"uid 5", "`prua`"}},
        {cambia(buono, "prua = 90\n", ""), {"uid 5", "`prua`"}},
        {cambia(buono, "m35_camion", "unita/u552_traliccio_a_380_kv_con_conduttori"), {"uid 5", "25 m"}},
        {cambia(buono, "[1, 0.5, 0, 0]", "[1, 1.5, 0, 0]"), {"uid 5", "`presenza`"}},
        {cambia(buono, "[1, 0.5, 0, 0]", "[1, -0.1, 0, 0]"), {"uid 5", "`presenza`"}},
        {cambia(buono, "[1, 0.5, 0, 0]", "[1, 0.5, 0]"), {"uid 5", "`presenza`"}},
        {cambia(buono, "[1, 0.5, 0, 0]", "[1, 0.5, nan, 0]"), {"uid 5", "`presenza`"}},
        {cambia(buono, "[1, 0.5, 0, 0]", "0.5"), {"uid 5", "`presenza`"}},
        {cambia(buono, "presenza = [1, 0.5, 0, 0]\n", ""), {"uid 5", "`presenza`"}},
        {buono + "ore = [[17, 7], [], [], []]\n", {"uid 5", "`ore`"}},
        {buono + "ore = [[7, 25], [], [], []]\n", {"uid 5", "`ore`"}},
        {buono + "ore = [7, 17]\n", {"uid 5", "`ore`"}},
        {cambia(buono, "fonti = [\"f\"]\n", ""), {", P", "fonti"}},
        {cambia(buono, "fonti = [\"f\"]", "fonti = []"), {", P", "fonti"}},
        {cambia(buono, "fonti = [\"f\"]", "fonti = [\" \"]"), {", P", "fonti"}},
        {cambia(buono, "natura = \"STIMA\"\n", ""), {", P", "natura"}},
        {cambia(buono, "nome = \"P\"\n", ""), {"`nome`"}},
        {cambia(buono, "parte = \"militare\"", "parte = \"nostra\""), {"uid 5", "`parte`"}},
        {cambia(buono, "parte = \"militare\"\n", ""), {"uid 5", "`parte`"}},
        // lettere non ASCII fuori dalle virgolette, dove toml++ avrebbe un comportamento non definito
        {cambia(buono, "prua = 90", "pr\u0443\u0430 = 90"), {"riga 13", "accentata"}},
        {cambia(buono, "prua = 90", "prua = \u00E8"), {"riga 13", "accentata"}},
        {cambia(buono, "nome = \"P\"", "nome = \"\"\"P\\ \n \u00E8\"\"\""), {"riga 5", "accentata"}},
        {cambia(buono, "nome = \"P\"", "nome = \"\\\u00E8\""), {"riga 4", "accentata"}},
        {buono + "presensa = 1\n", {"uid 5", "presensa"}},
        {TESTA, {"vuoto"}},
        {TESTA + POSTO, {", P", "nessun oggetto"}},
        {TESTA + "posto = 3\n", {"[[posto]]"}},
        {TESTA + "[posto]\nnome = \"P\"\n", {"[[posto]]"}},
        {"", {"`lotto`"}},
        {"lotto = = 3", {"riga 1", "non si legge"}},
        {buono + "nota = \"mai chiusa\n", {"non si legge"}},
        {std::string("\xFF\xFE\x00\x01 lotto", 11), {"non si legge"}},
        {buono.substr(0, buono.size() / 2), {"riga"}},
        {TESTA + "[[lapide]]\nfonti = [\"f\"]\nblocco = 8117\nindice = 13\nmodello = \"unita/u544_casa_unifamiliare_195080\"\n", {"lapide 1", "motivo"}},
        {TESTA + "[[lapide]]\nmotivo = \"m\"\nblocco = 8117\nindice = 13\nmodello = \"unita/u544_casa_unifamiliare_195080\"\n", {"lapide 1", "fonti"}},
        {TESTA + "[[lapide]]\nmotivo = \"m\"\nfonti = [\"f\"]\nblocco = 8117\nindice = 13\nmodello = \"m35_camion\"\n", {"lapide 1", "casa_unifamiliare"}},
        {TESTA + "[[lapide]]\nmotivo = \"m\"\nfonti = [\"f\"]\nblocco = 8117\nindice = 4000001\nmodello = \"m35_camion\"\n", {"lapide 1", "strato 0"}},
        {TESTA + "[[lapide]]\nmotivo = \"m\"\nfonti = [\"f\"]\nblocco = -1\nindice = 0\nmodello = \"m35_camion\"\n", {"lapide 1", "strato 0"}},
        {TESTA + "[[lapide]]\nmotivo = \"m\"\nfonti = [\"f\"]\nblocco = 2147483649\nindice = 2\nmodello = \"m35_camion\"\n", {"lapide 1", "strato 0"}},
        {TESTA + "[[lapide]]\nmotivo = \"m\"\nfonti = [\"f\"]\nlotto = 1\nuid = 999\n", {"lapide 1", "999"}},
        {TESTA + "[[lapide]]\nmotivo = \"m\"\nfonti = [\"f\"]\nlotto = 1\n", {"lapide 1", "`uid`"}},
    };
    (void)cosa2;
    for (std::size_t k = 0; k < g.size(); ++k) {
        // ogni file col suo numero, perché l'unico errore sia il suo
        const std::string n = std::to_string(100 + k);
        std::string t = g[k].testo;
        if (const std::size_t p = t.find("lotto = 7\n"); p != std::string::npos) t.replace(p, 9, "lotto = " + n);
        c.scrivi("g" + n + ".toml", t);
    }
    c.scrivi("doppio_a.toml", cambia(buono, "lotto = 7", "lotto = 60")), c.scrivi("doppio_b.toml", cambia(buono, "lotto = 7", "lotto = 60"));
    c.scrivi("buono.toml", cambia(buono, "lotto = 7", "lotto = 61") + cosa2);
    c.scrivi("appunti.txt", "questo non è un lotto");
    // e dove possono stare non danno fastidio
    c.scrivi("accenti.toml", "\xEF\xBB\xBF# perché\n" + cambia(cambia(buono, "lotto = 7", "lotto = 62"), "nome = \"P\"", "nome = 'Città \\'  # così\n") + "nota = \"\"\"\"più\" di \\\\ una\nriga: è lunga\"\"\"\"\n");
    fs::create_directories(c.c / "mondo" / "lotti" / "cartella.toml");
    fs::create_symlink(c.c / "non_c_e", c.c / "mondo" / "lotti" / "rotto.toml");
    fs::create_symlink("giro.toml", c.c / "mondo" / "lotti" / "giro.toml");   // un collegamento a sé stesso
    const auto m = Popolamento::carica(c.s(), terreno());
    for (std::size_t k = 0; k < g.size(); ++k) {
        const std::string file = "g" + std::to_string(100 + k) + ".toml";
        CAPTURE(file);
        CAPTURE(g[k].testo);
        const auto it = std::find_if(m->errori_lotti().begin(), m->errori_lotti().end(), [&](const std::string& e) {
            return e.find(file) != std::string::npos && std::all_of(g[k].deve_dire.begin(), g[k].deve_dire.end(), [&](const std::string& q) { return e.find(q) != std::string::npos; });
        });
        std::string detti;
        for (const auto& e : m->errori_lotti())
            if (e.find(file) != std::string::npos) detti += e + "\n";
        CAPTURE(detti);
        CHECK(it != m->errori_lotti().end());
    }
    CHECK(std::any_of(m->errori_lotti().begin(), m->errori_lotti().end(), [](const std::string& e) { return e.find("doppio_a.toml e doppio_b.toml") != std::string::npos && e.find("60") != std::string::npos; }));
    std::vector<std::uint32_t> numeri;
    for (const Lotto& l : m->lotti()) numeri.push_back(l.numero);
    CHECK(numeri == std::vector<std::uint32_t>{1, 61, 62});
    CHECK(m->lotti()[1].oggetti.size() == 2u);
    // e il mondo dello strato 0 non se ne accorge
    std::vector<Popolamento::CorpoVicino> v;
    const Punto1150& p = PUNTI_1150[1];
    m->corpi_vicini(p.x, p.y, p.raggio, v);
    CHECK(somma(v, v.size()) == p.somma);
}

TEST_CASE("lotti 1.16.0: 300 file storpiati a caso: nessun arresto, e chi non entra lascia un messaggio") {
    const CartellaDati c("caso", false);
    const std::string da[2] = {leggi(DATI + "/mondo/lotti/01_eichhof.toml"), leggi(LOTTI_DI_PROVA + "/951_lapidi.toml")};
    std::mt19937 g(122);
    for (int k = 0; k < 300; ++k) {
        std::string t = da[k % 2];
        for (int q = 0; q < 1 + k % 6; ++q) {
            const std::size_t p = g() % t.size();
            switch (g() % 4) {
                case 0: t[p] = static_cast<char>(g() % 256); break;
                case 1: t.erase(p, g() % 40); break;
                case 2: t.insert(p, t.substr(g() % t.size(), g() % 60)); break;
                default: t.resize(p + 1); break;
            }
        }
        char nome[32];
        std::snprintf(nome, sizeof nome, "f%03d.toml", k);
        c.scrivi(nome, t);
    }
    const auto m = Popolamento::carica(c.s(), terreno());
    CHECK(m->lotti().size() <= 65535u);
    std::string detti;
    for (const auto& e : m->errori_lotti()) detti += e + "\n";
    std::set<std::string> entrati;
    for (const Lotto& l : m->lotti()) entrati.insert(l.file);
    for (int k = 0; k < 300; ++k) {
        char nome[32];
        std::snprintf(nome, sizeof nome, "f%03d.toml", k);
        CAPTURE(nome);
        CHECK((entrati.count(nome) == 1u || detti.find(nome) != std::string::npos));
    }
    for (int gr = 0; gr < 4; ++gr) (void)m->scegli(contesto(gr, 290, 12.0, {9999, 0, 0}));
}

TEST_CASE("lotti 1.16.0: il gioco non ha errori nei suoi lotti, e il campione di Eichhof sta nei limiti") {
    const auto m = Popolamento::carica(DATI, terreno());
    for (const auto& e : m->errori_lotti()) FAIL_CHECK(e);
    REQUIRE(m->lotti().size() == 1u);
    const Lotto& l = m->lotti()[0];
    CHECK(l.numero == 1u);
    CHECK(l.dalla == V1160);
    CHECK(l.oggetti.size() <= 12u);
    CHECK(l.lapidi.empty());   // nessuna lapide nei dati di gioco di questa versione
    // la storia che racconta: qualche mezzo di giorno, la fila in crisi, quasi nessuno in guerra. La media su un anno, attorno al deposito
    double x = 0.0, y = 0.0;
    terreno().metri(50.8556, 9.7233, x, y);
    const auto medi = [&](int gradino, double ora) {
        int n = 0;
        for (int giorno = 1; giorno <= 365; ++giorno)
            for (const auto& p : m->scegli(contesto(gradino, giorno, ora)).posati) n += std::hypot(p.cosa.x - x, p.cosa.y - y) < 400.0 && m->nome_modello(p.cosa.modello).find("tenda") == std::string::npos;
        return n / 365.0;
    };
    const double pace = medi(0, 12.0), notte = medi(0, 23.0), crisi = medi(1, 12.0), crisi_notte = medi(1, 23.0), limitata = medi(2, 12.0), aperta = medi(3, 12.0);
    CHECK(pace > 1.0);
    CHECK(pace < 3.0);
    CHECK(notte == 0.0);
    CHECK(crisi > 4.0);
    CHECK(crisi_notte == crisi);
    CHECK(limitata < pace);
    CHECK(aperta < limitata);
}

// --- 4. identità, ordine, versioni ---

TEST_CASE("lotti 1.16.0: aggiungere un lotto dopo, o leggere i file in un altro ordine, non cambia gli id del primo né la sua presenza") {
    const auto solo = Popolamento::carica(DATI, terreno());
    const CartellaDati a("ordine_a", false), b("ordine_b", false);
    const std::string uno = leggi(DATI + "/mondo/lotti/01_eichhof.toml"), due = leggi(LOTTI_DI_PROVA + "/950_bersagli.toml"), tre = leggi(LOTTI_DI_PROVA + "/951_lapidi.toml");
    a.scrivi("a.toml", uno), a.scrivi("b.toml", due), a.scrivi("c.toml", tre);
    b.scrivi("z.toml", uno), b.scrivi("m.toml", due), b.scrivi("a.toml", tre);
    const auto ma = Popolamento::carica(a.s(), terreno()), mb = Popolamento::carica(b.s(), terreno());
    CHECK(ma->errori_lotti().empty());
    CHECK(mb->errori_lotti().empty());
    for (int g = 0; g < 4; ++g)
        for (int giorno = 280; giorno < 300; ++giorno) {
            const auto p = presenti(solo->scegli(contesto(g, giorno)));
            for (const VersioneMondo& v : {V1160, V1170}) {
                const SceltaLotti sa = ma->scegli(contesto(g, giorno, 12.0, v)), sb = mb->scegli(contesto(g, giorno, 12.0, v));
                CHECK(presenti(sa) == presenti(sb));
                CHECK(sa.nascosti == sb.nascosti);
                CHECK(std::is_sorted(sa.posati.begin(), sa.posati.end(), [](const auto& q, const auto& r) { return std::pair{q.blocco, q.indice} < std::pair{r.blocco, r.indice}; }));
                std::vector<std::uint64_t> primo;
                for (const std::uint64_t id : presenti(sa))
                    if (id >> 32 == blocco_di_lotto(1)) primo.push_back(id);
                auto attesi = p;
                if (v == V1170) std::erase(attesi, id_lotto(1, 1));   // la lapide del 951
                CHECK(primo == attesi);
            }
        }
    // lo stesso oggetto, lo stesso posto: anche se il suo modello ha un altro numero in quel mondo
    Popolamento::CorpoVicino q, r;
    const SceltaLotti ss = solo->scegli(contesto(1)), sb = mb->scegli(contesto(1));
    REQUIRE(solo->corpo(blocco_di_lotto(1), 4u * 2u, q, &ss));
    REQUIRE(mb->corpo(blocco_di_lotto(1), 4u * 2u, r, &sb));
    CHECK(q.x == r.x);
    CHECK(q.y == r.y);
    CHECK(q.z == r.z);
    CHECK(q.prua == r.prua);
    CHECK(*q.file == *r.file);
}

TEST_CASE("lotti 1.16.0: un nastro vede il mondo della sua versione: un lotto futuro e le sue lapidi restano fuori") {
    CHECK(versione_mondo("1.16.0") == V1160);
    CHECK(versione_mondo("1.9.0") < versione_mondo("1.16.0"));
    CHECK(versione_mondo("2.0.0") > versione_mondo("1.99.9"));
    for (const char* s : {"", "1", "1.16", "1.16.0b", " 1.16.0x", "-1.2.3", "a.b.c"}) CHECK(versione_mondo(s)[0] == -1);
    ScenaMissione m(mondo_di_prova(), mondo_di_prova() + "/missioni/porta_aperta.toml");
    m.passo(invio(), DT);
    for (int i = 0; i < 60; ++i) m.passo({}, DT);
    const auto con = [&](const std::string& versione) {
        RegistroComandi n = RegistroComandi::da_byte(m.registro().in_byte());
        n.testa.versione = versione;
        ScenaReplay q(mondo_di_prova(), RegistroComandi::da_byte(n.in_byte()));
        const RegoleVolo r = q.dal_vivo().opzioni_gioco().regole;
        RegoleVolo senza = r;   // le altre regole di una versione vecchia non sono affar nostro
        senza.lotti_122 = true, senza.lotti_fino = {};
        CHECK(senza.standard() == r.standard());
        CHECK(senza.da_scrivere() == r.da_scrivere());
        q.completa();
        CHECK_FALSE(q.divergenza());   // il volo è lontano dai lotti: lo stesso in ogni versione del mondo
        const SceltaLotti s = q.dal_vivo().volo().mondo().scelta();
        std::set<std::uint32_t> lotti;
        for (const auto& p : s.posati) lotti.insert(p.blocco & ~LOTTO_BIT);
        return std::tuple{r.lotti_122, lotti.count(1u) + lotti.count(950u) > 0, lotti.count(951u) > 0, !s.nascosti.empty()};
    };
    CHECK(con("1.15.0") == std::tuple{false, false, false, false});
    CHECK(con("0.102.0") == std::tuple{false, false, false, false});
    CHECK(con("1.16.0") == std::tuple{true, true, false, false});
    CHECK(con("1.16.3") == std::tuple{true, true, false, false});
    CHECK(std::get<2>(con("1.17.0")));
    CHECK(std::get<3>(con("1.17.0")));
    CHECK(std::get<3>(con("2.0.0")));
}

TEST_CASE("lotti 1.16.0: un lotto in più non fa dire «altri dati» ai nastri di prima") {
    // un nastro vede i lotti fino alla sua versione: per lui un lotto nuovo non è un dato cambiato
    const CartellaDati senza("dati", false);
    const std::uint64_t prima = impronta_dati(senza.s());
    senza.metti(DATI + "/mondo/lotti/01_eichhof.toml", "01_eichhof.toml");
    senza.metti(LOTTI_DI_PROVA + "/950_bersagli.toml", "950_bersagli.toml");
    CHECK(impronta_dati(senza.s()) == prima);
    fs::remove(senza.c / "mondo" / "traffico.toml");   // un altro file del mondo invece conta
    CHECK(impronta_dati(senza.s()) != prima);
}

// --- 5. la presenza ---

TEST_CASE("lotti 1.16.0: la presenza è una funzione pura di oggetto, gradino, giorno, seme e ora; la frequenza è quella scritta") {
    const auto m = Popolamento::carica(mondo_di_prova(), terreno());
    int c_era = 0, cambi = 0;
    bool prima = false;
    for (int giorno = 1; giorno <= 365; ++giorno)
        for (std::uint64_t seme = 1; seme <= 8; ++seme) {
            ContestoLotti c = contesto(2, giorno);
            c.seme = seme;
            const auto a = presenti(m->scegli(c)), b = presenti(m->scegli(c));
            CHECK(a == b);
            const bool ora = std::binary_search(a.begin(), a.end(), id_lotto(950, 8));   // presenza 0,5
            c_era += ora, cambi += ora != prima;
            prima = ora;
            // uno e zero sono certezze
            CHECK(std::binary_search(a.begin(), a.end(), id_lotto(950, 1)));
            c.gradino = 1;
            const auto crisi = presenti(m->scegli(c));
            CHECK_FALSE(std::binary_search(crisi.begin(), crisi.end(), id_lotto(950, 1)));
        }
    CHECK(c_era / 2920.0 == doctest::Approx(0.5).epsilon(0.06));
    CHECK(cambi > 1000);   // e non resta uguale da un giorno all'altro
    // chi c'è con una presenza c'è anche con una più alta: il numero dell'oggetto non dipende dal gradino
    for (std::uint32_t uid = 1; uid <= 12; ++uid)
        for (int giorno = 1; giorno <= 60; ++giorno) {
            const double u = sorte_oggetto(1986, giorno, 1, uid);
            CHECK(u >= 0.0);
            CHECK(u < 1.0);
            CHECK(u == sorte_oggetto(1986, giorno, 1, uid));
            CHECK(u != sorte_oggetto(1986, giorno, 2, uid));
        }
    // le ore: in guerra fredda di notte non c'è nessuno a caricare
    CHECK(presenti(m->scegli(contesto(0, 290, 2.0))).size() < presenti(m->scegli(contesto(1, 290, 2.0))).size() + 8u);
    for (const auto& p : m->scegli(contesto(0, 290, 2.0)).posati) CHECK(p.blocco != blocco_di_lotto(1));
}

TEST_CASE("lotti 1.16.0: la presenza è la stessa nel volo e nel replay ai quattro gradini, e non cambia in volo") {
    // una missione che si offre a tutti e quattro
    std::set<int> provati;
    std::map<int, std::vector<std::uint64_t>> viste;
    for (int g = 0; g < 4; ++g) {
        CAPTURE(g);
        ScenaMissione m(DATI, DATI + "/missioni/occhio_spento.toml");
        m.imposta_gradino(static_cast<Gradino>(g));
        m.passo(invio(), DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        if (m.volo().gradino() != static_cast<Gradino>(g)) continue;
        const auto al_decollo = presenti(m.volo());
        for (int i = 0; i < 90; ++i) m.passo({}, DT);
        m.volo().guerra_aperta(true);   // quel che succede in volo non fa sparire i camion
        CHECK(presenti(m.volo()) == al_decollo);
        ScenaReplay q(DATI, RegistroComandi::da_byte(m.registro().in_byte()));
        q.completa();
        CHECK(presenti(q.dal_vivo().volo()) == al_decollo);
        provati.insert(g), viste[g] = al_decollo;
    }
    CHECK(provati.size() == 4u);
    CHECK(viste[1].size() > viste[0].size());
    CHECK(std::find(viste[2].begin(), viste[2].end(), id_lotto(1, 9)) != viste[2].end());   // la rete ai margini del bosco
}

TEST_CASE("lotti 1.16.0: due sortite dello stesso giorno danno la stessa risposta, anche se la sortita ha un altro seme") {
    const auto scelta = [&](int sortite, double lat, double ora) {
        VoloProva v(DATI);
        StatoTeatro s;
        s.sortite = sortite;
        v.gradino(Gradino::guerra_limitata);
        v.imposta_stato(s);
        v.imposta_partenza(lat, 10.0, 500.0, 0.0);
        v.imposta_sole(290, ora, lat, 10.0);
        return presenti(v);
    };
    const auto a = scelta(0, 50.6, 9.0);
    CHECK_FALSE(a.empty());
    CHECK(scelta(3, 50.6, 9.0) == a);
    CHECK(scelta(1, 50.9, 15.5) == a);
}

TEST_CASE("lotti 1.16.0: due voli aperti insieme con regole diverse non si disturbano") {
    const auto a = volo(Caso::presente), b = volo(Caso::spenta), l = volo(Caso::lapide);
    const Posto casa = posto(id_lotto(950, 1)), vecchia = posto(CASA_0);
    for (int giro = 0; giro < 3; ++giro) {
        passi(*a, 5), passi(*b, 5), passi(*l, 5);
        CHECK(c_e(raccolta(*a, casa, 100.0).modelli, casa));
        CHECK_FALSE(c_e(raccolta(*b, casa, 100.0).modelli, casa));
        CHECK_FALSE(c_e(raccolta(*l, casa, 100.0).modelli, casa));
        CHECK(c_e(raccolta(*a, vecchia, 100.0).modelli, vecchia));
        CHECK(c_e(raccolta(*b, vecchia, 100.0).modelli, vecchia));
        CHECK_FALSE(c_e(raccolta(*l, vecchia, 100.0).modelli, vecchia));
    }
    // uno distrugge la casa: l'altro non lo sa
    a->colpo_mondo(casa.x, casa.y, casa.z, 159.0);
    CHECK(danneggiato(*a, id_lotto(950, 1)));
    CHECK_FALSE(danneggiato(*b, id_lotto(950, 1)));
    CHECK(b->mondo().scelta().posati.empty());
}

// --- 6. i danni: colpito, salvato, ricaricato ---

TEST_CASE("lotti 1.16.0: un'autobotte colpita resta distrutta nella sortita dopo, anche quando la presenza l'avrebbe tolta") {
    VoloProva v(DATI);
    v.gradino(Gradino::crisi);
    v.imposta_partenza(50.8556, 9.75, 300.0, 270.0);
    const std::uint64_t id = id_lotto(1, 4);   // la prima della fila: in guerra fredda non c'è mai
    Popolamento::CorpoVicino c;
    REQUIRE(v.mondo().corpo(static_cast<std::uint32_t>(id >> 32), static_cast<std::uint32_t>(id), c));
    CHECK(c.parte == 0);
    v.colpo_mondo(c.x + 2.0, c.y, c.z, 159.0);
    REQUIRE(danneggiato(v, id));
    CHECK(v.conteggio_mondo().civili == 0);
    const std::string salvato = v.chiudi_sortita(600.0).in_testo();
    CHECK(salvato.find("M|" + std::to_string(id) + "|") != std::string::npos);
    const StatoTeatro s = StatoTeatro::da_testo(salvato);
    REQUIRE(s.corpi.at(id) >= 2);
    for (const Gradino g : {Gradino::crisi, Gradino::guerra_fredda, Gradino::guerra_convenzionale}) {
        CAPTURE(static_cast<int>(g));
        VoloProva w(DATI);
        w.gradino(g);
        w.imposta_stato(s);
        w.imposta_partenza(50.8556, 9.75, 300.0, 270.0);
        w.imposta_sole(300, 23.0, 50.8556, 9.75);
        CHECK(danneggiato(w, id));
        CHECK(w.mondo().corpo(static_cast<std::uint32_t>(id >> 32), static_cast<std::uint32_t>(id), c));
        // si vede, e come relitto
        const auto scena = raccolta(w, {c.x, c.y, c.z}, 60.0);
        const auto it = std::find_if(scena.modelli.begin(), scena.modelli.end(), [&](const Istanza& i) { return std::abs(i.x - c.x) < 0.2 && std::abs(i.y - c.y) < 0.2; });
        REQUIRE(it != scena.modelli.end());
        CHECK(it->relitto);
        // e resta anche nel salvataggio dopo
        CHECK(StatoTeatro::da_testo(w.chiudi_sortita(600.0).in_testo()).corpi.at(id) == s.corpi.at(id));
    }
    // a regola spenta non si vede, ma la riga non si perde: come faceva la 1.15.0
    VoloProva z(DATI);
    RegoleVolo r;
    r.lotti_122 = false;
    z.imposta_regole(r);
    z.imposta_stato(s);
    CHECK_FALSE(z.mondo().corpo(static_cast<std::uint32_t>(id >> 32), static_cast<std::uint32_t>(id), c));
    CHECK(z.chiudi_sortita(600.0).corpi.at(id) == s.corpi.at(id));
}

// --- 7. la tabella del passo 0 (a), una prova per riga: oggetto di lotto presente, assente, sotto una lapide, a regola spenta; corpo dello strato 0 ---

TEST_CASE("lotti 1.16.0, tabella: il disegno, dal modello pieno al puntino") {
    for (const double d : {60.0, 400.0, 1500.0, 7000.0}) {
        CAPTURE(d);
        riga(1, CASA_0, [d](VoloProva& v, std::uint64_t id) {
            const Posto p = posto(id);
            const auto s = raccolta(v, p, d);
            return c_e(s.modelli, p) || c_e(s.puntini, p);
        });
    }
}

TEST_CASE("lotti 1.16.0, tabella: le ombre; e un oggetto di lotto non porta luci") {
    riga(1, CASA_0, [](VoloProva& v, std::uint64_t id) {
        const Posto p = posto(id);
        const auto s = raccolta(v, p, 150.0);
        CHECK(s.luci.empty());
        return c_e(s.vicini, p);
    });
}

TEST_CASE("lotti 1.16.0, tabella: l'immagine del gioco cambia solo se l'oggetto c'è") {
    const auto immagine = [](Caso k) {
        const auto v = volo(k);
        v->imposta_partenza(50.1794772, 10.4418, 25.0, 90.0);   // trenta metri a ovest della casa, verso est
        v->scegli_vista("esterna");
        Tela t;
        v->disegna(t, 1.0, Diagnostica{});
        std::uint64_t h = 1469598103934665603ull;
        for (int y = 0; y < t.altezza(); ++y)
            for (int x = 0; x < t.larghezza(); ++x) h = (h ^ t.at(x, y)) * 1099511628211ull;
        return h;
    };
    const auto senza = immagine(Caso::spenta);
    CHECK(immagine(Caso::presente) != senza);
    CHECK(immagine(Caso::lapide) == senza);
}

TEST_CASE("lotti 1.16.0, tabella: gli scoppi") {
    riga(1, CASA_0, [](VoloProva& v, std::uint64_t id) {
        const Posto p = posto(id);
        v.colpo_mondo(p.x, p.y, p.z, 159.0);
        return danneggiato(v, id);
    });
}

TEST_CASE("lotti 1.16.0, tabella: gli schermi delle esplosioni") {
    riga(1, CASA_0, [](VoloProva& v, std::uint64_t id) {
        const Posto p = posto(id);
        v.colpo_mondo(p.x + 80.0, p.y, p.z, 60.0);
        return c_e(v.schermi_ora(), p);
    });
}

TEST_CASE("lotti 1.16.0, tabella: il crollo in volo e le macerie") {
    riga(1, CASA_0, [](VoloProva& v, std::uint64_t id) {
        const Posto p = posto(id);
        v.colpo_mondo(p.x, p.y, p.z, 159.0);
        const bool cade = v.corpi_in_caduta() > 0;
        passi(v, 60 * 11);
        CHECK((v.macerie_mondo() > 0) == cade);
        return cade;
    });
}

TEST_CASE("lotti 1.16.0, tabella: le macerie di una sortita di prima") {
    // un distrutto c'è sempre, come relitto, qualunque sia la presenza; sotto una lapide o a regola spenta no
    for (const Caso k : {Caso::presente, Caso::assente, Caso::lapide, Caso::spenta}) {
        CAPTURE(NOMI_CASI[static_cast<int>(k)]);
        StatoTeatro s;
        s.corpi[id_lotto(950, 1)] = 3;
        CHECK(volo(k, &s)->macerie_mondo() == (k == Caso::presente || k == Caso::assente ? 1 : 0));
        StatoTeatro z;
        z.corpi[CASA_0] = 3;
        CHECK(volo(k, &z)->macerie_mondo() == (k == Caso::lapide ? 0 : 1));
    }
}

TEST_CASE("lotti 1.16.0, tabella: il fuoco prende e passa al vicino") {
    for (const Caso k : {Caso::presente, Caso::assente, Caso::lapide, Caso::spenta}) {
        CAPTURE(NOMI_CASI[static_cast<int>(k)]);
        const auto v = volo(k);
        const Posto p = posto(id_lotto(950, 5));
        v->colpo_mondo(p.x - 6.0, p.y - 6.0, p.z, 6.0);
        const bool brucia = v->incendi_vivi() > 0;
        CHECK(brucia == (k == Caso::presente));
        if (!brucia) continue;
        const int prima = v->incendi_vivi();
        int secondi = 0;
        while (v->incendi_vivi() <= prima && secondi < 170) passi(*v, 60), ++secondi;
        CHECK(v->incendi_vivi() > prima);
        CHECK((danneggiato(*v, id_lotto(950, 6)) || danneggiato(*v, id_lotto(950, 7))));
    }
}

TEST_CASE("lotti 1.16.0, tabella: la bomba incendiaria") {
    const DatiArma zab = DatiArma::carica(DATI + "/armi/zab500sh.toml");
    riga(5, 0, [&](VoloProva& v, std::uint64_t id) {
        const Posto p = posto(id);
        // più bombe: la probabilità che il legno prenda fuoco non è uno
        for (int i = 0; i < 12 && !danneggiato(v, id); ++i) {
            Ordigno o;
            o.d = &zab, o.x = p.x, o.y = p.y, o.z = p.z, o.vy = 200.0, o.vz = -30.0, o.massa = zab.massa;
            o.ex = p.x, o.ey = p.y, o.ez = p.z, o.esito = EsitoOrdigno::esploso_impatto;
            v.scoppio_ordigno(o);
        }
        return danneggiato(v, id);
    });
}

TEST_CASE("lotti 1.16.0, tabella: il cannone sui corpi del mondo") {
    riga(1, CASA_0, [](VoloProva& v, std::uint64_t id) {
        const Posto p = posto(id);
        const auto c = v.prova_corpo_del_mondo(p.x, p.y, 3.0);
        return c && std::abs((*c)[0] - p.x) < 0.2 && std::abs((*c)[1] - p.y) < 0.2;
    });
}

TEST_CASE("lotti 1.16.0, tabella: la bomba che entra in un corpo, con la balistica di prima e con quella di adesso") {
    riga(1, CASA_0, [](VoloProva& v, std::uint64_t id) {
        const Posto p = posto(id);
        const bool dentro = v.mondo().dentro_un_corpo(p.x, p.y, p.z + 2.0, &v.danni_mondo());
        Popolamento::UrtoCorpo u;
        const bool urta = v.mondo().urto_corpo({p.x, p.y, p.z + 60.0}, {p.x + 0.5, p.y, p.z - 1.0}, &v.danni_mondo(), u);
        CHECK(urta == dentro);
        if (urta) {
            CHECK(u.tetto);
            CHECK(u.base == doctest::Approx(p.z));
        }
        return dentro;
    });
    // giù, non si urta più
    const auto v = volo(Caso::presente);
    const Posto p = posto(id_lotto(950, 1));
    v->colpo_mondo(p.x, p.y, p.z, 300.0);
    REQUIRE(v->danni_mondo().at(blocco_di_lotto(950)).at(2u) == 3);
    CHECK_FALSE(v->mondo().dentro_un_corpo(p.x, p.y, p.z + 2.0, &v->danni_mondo()));
}

TEST_CASE("lotti 1.16.0, tabella: il conto dei civili e dei siti protetti segue la parte scritta nel lotto") {
    const auto conta = [](Caso k, std::uint32_t uid) {
        const auto v = volo(k);
        const Posto p = posto(id_lotto(950, uid));
        v->colpo_mondo(p.x, p.y, p.z, uid == 3 ? 200.0 : 12.0);
        return std::pair{v->conteggio_mondo().civili, v->conteggio_mondo().protetti};
    };
    CHECK(conta(Caso::presente, 2) == std::pair{1, 0});   // un M35 dichiarato civile
    CHECK(conta(Caso::presente, 3) == std::pair{1, 1});   // la scuola
    {
        const auto v = volo(Caso::presente);              // una casa dichiarata militare
        const Posto p = posto(id_lotto(950, 1));
        v->colpo_mondo(p.x, p.y, p.z, 159.0);
        CHECK(danneggiato(*v, id_lotto(950, 1)));
        CHECK(v->conteggio_mondo().civili - (danneggiato(*v, id_lotto(950, 2)) && v->danni_mondo().at(blocco_di_lotto(950)).at(4u) >= 2 ? 1 : 0) == 0);
    }
    for (const Caso k : {Caso::assente, Caso::lapide, Caso::spenta})
        for (const std::uint32_t uid : {2u, 3u}) CHECK(conta(k, uid) == std::pair{0, 0});
}

TEST_CASE("lotti 1.16.0, tabella: i velivoli a terra, per gli obiettivi") {
    riga(4, 0, [](VoloProva& v, std::uint64_t id) {
        const Posto p = posto(id);
        v.colpo_mondo(p.x, p.y, p.z, 159.0);
        return v.velivoli_fuori_uso(p.x, p.y, 100.0) == 1;
    });
}

TEST_CASE("lotti 1.16.0, tabella: la foto del ФКП") {
    const auto foto = [](Caso k, std::uint64_t id) {
        const auto v = volo(k);
        const Posto p = posto(id);
        double lat = 0.0, lon = 0.0;
        terreno().gradi(p.x - 1500.0, p.y, lat, lon);
        v->imposta_partenza(lat, lon, 600.0, 90.0);
        ComandiBanco c;
        c.volo.quota = true, c.torretta = true;
        v->passo(c, DT);
        v->punta_torretta_su(p.x, p.y, p.z + 1.0);
        passi(*v, 4 * 60 + 2);
        REQUIRE(v->torretta_fuori());
        const FotogrammaFkp f = v->fotogramma_fkp(ModoFkp::singolo, false);
        REQUIRE_FALSE(f.cielo);
        return f.oggetti_tutti;
    };
    // la casa è militare perché lo dice il lotto: per il numero del suo modello la foto non la conterebbe
    const int vuota = foto(Caso::spenta, id_lotto(950, 1));
    CHECK(foto(Caso::presente, id_lotto(950, 1)) > vuota);
    CHECK(foto(Caso::assente, id_lotto(950, 1)) == vuota);
    CHECK(foto(Caso::lapide, id_lotto(950, 1)) == vuota);
    CHECK(foto(Caso::lapide, M35_0) < foto(Caso::presente, M35_0));
}

TEST_CASE("lotti 1.16.0, tabella: il fascicolo del bersaglio conta quel che si vede") {
    const auto nel_fascicolo = [](Caso k, std::uint64_t id, const std::string& nome) {
        const auto v = volo(k);
        const Posto p = posto(id);
        VoloProva::RichiestaFascicolo r;
        r.missione = "prova_122", r.classe = "radar", r.x = p.x, r.y = p.y, r.arrivo_s = 600.0;
        v->prepara_fascicolo(r);
        REQUIRE(v->fascicolo_bersaglio().c_e);
        int n = 0;
        for (const ElementoFasc& e : v->fascicolo_bersaglio().elementi)
            if (e.nome.find(nome) != std::string::npos)
                for (const auto& q : e.punti) n += std::hypot(q[0], q[1]) < 1.0;
        return n;
    };
    CHECK(nel_fascicolo(Caso::presente, id_lotto(950, 1), "Casa unifamiliare") == 1);
    CHECK(nel_fascicolo(Caso::assente, id_lotto(950, 1), "Casa unifamiliare") == 0);
    CHECK(nel_fascicolo(Caso::lapide, id_lotto(950, 1), "Casa unifamiliare") == 0);
    CHECK(nel_fascicolo(Caso::spenta, id_lotto(950, 1), "Casa unifamiliare") == 0);
    CHECK(nel_fascicolo(Caso::presente, CASA_0, "Casa unifamiliare") == 1);
    CHECK(nel_fascicolo(Caso::lapide, CASA_0, "Casa unifamiliare") == 0);
}

TEST_CASE("lotti 1.16.0, tabella: l'aereo non urta un oggetto di lotto, come non urta nessun corpo sotto i 25 m") {
    const auto v = volo(Caso::presente);
    for (std::uint32_t uid = 1; uid <= 7; ++uid) {
        const Posto p = posto(id_lotto(950, uid));
        CHECK(v->luoghi().urta(p.x, p.y, p.z + 2.0) == nullptr);
    }
    for (const Lotto& l : v->mondo().condiviso().lotti()) CHECK_FALSE(l.oggetti.empty());
}

TEST_CASE("lotti 1.16.0: le regole: accesa di serie, fuori dal nastro e dal giudizio sul volo standard") {
    RegoleVolo r;
    CHECK(r.lotti_122);
    CHECK(r.lotti_fino == VersioneMondo{});
    const std::string testo = r.in_testo(), avviso = r.avviso();
    r.lotti_122 = false, r.lotti_fino = V1160;
    CHECK(r.standard());
    CHECK_FALSE(r.da_scrivere());
    CHECK(r.in_testo() == testo);
    CHECK(r.avviso() == avviso);
    CHECK(testo.find("lotti") == std::string::npos);
    CHECK(versione_mondo(PRIZRAK_VERSIONE) >= V1160);
}
