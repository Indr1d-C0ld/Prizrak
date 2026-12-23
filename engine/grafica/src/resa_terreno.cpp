#include "grafica/resa_terreno.hpp"
#include "grafica/squadra.hpp"
#include <climits>
#include <unordered_map>
#include <mutex>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <numbers>
#include <thread>

namespace prizrak {

namespace {

constexpr int BLOCCO = 32;           // celle per lato di un blocco
constexpr int PASSO_MASSIMO = 16;
constexpr double VICINO = 1.0;       // m, piano vicino
constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

// Rampe della scena nella disposizione «12» (tools/stile/palette.py, rampe_scena)
struct Rampa {
    int inizio, gradini;
};
constexpr Rampa BOSCO{blocco::BOSCO, 12}, PRATO{blocco::PRATO, 12}, ROCCIA{blocco::ROCCIA, 12},
    SABBIA{blocco::SABBIA, 12}, ACQUA{blocco::ACQUA, 12}, CEMENTO{blocco::CEMENTO, 8};

// gradino da 0 a 15 come nella tabella tab() delle tavole, poi l'indice nella rampa
inline int indice(Rampa r, int g16) { return r.inizio + (g16 * (r.gradini - 1) * 2 + 15) / 30; }

// lo stesso hash delle tavole (tavola5_terreno._hash), con l'aritmetica a 64 bit che si avvolge come in numpy
inline std::int64_t hash(std::int64_t a, std::int64_t b, std::int64_t seme) {
    auto mul = [](std::int64_t x, std::int64_t k) {
        return static_cast<std::int64_t>(static_cast<std::uint64_t>(x) * static_cast<std::uint64_t>(k));
    };
    const std::int64_t h = mul(a, 73856093) ^ mul(b, 19349663) ^ mul(seme, 83492791);
    return mul(h ^ (h >> 13), 1274126177) & 0x7fffffff;
}

inline std::int64_t cella(double v, double lato) { return static_cast<std::int64_t>(std::floor(v / lato)); }

// Il colore di base (indice della scena) di un punto del suolo: grana dei campi stretti e lunghi, chiome da 30 m
int colore_suolo(std::uint8_t mat, double x, double y) {
    switch (static_cast<Suolo>(mat)) {
        case Suolo::campi: {
            const std::int64_t h = hash(cella(x, 70.0), cella(y, 220.0), 2);
            return indice(h % 100 < 30 ? SABBIA : PRATO, 8 + static_cast<int>((h >> 7) % 4));
        }
        case Suolo::prati: {
            const std::int64_t h = hash(cella(x, 90.0), cella(y, 160.0), 4);
            return indice(PRATO, 9 + static_cast<int>((h >> 7) % 3));
        }
        case Suolo::latifoglie:
            return indice(BOSCO, 7 + static_cast<int>((hash(cella(x, 30.0), cella(y, 30.0), 3) >> 5) % 3));
        case Suolo::conifere:
            return indice(BOSCO, 4 + static_cast<int>((hash(cella(x, 30.0), cella(y, 30.0), 3) >> 5) % 3));
        case Suolo::acqua: return indice(ACQUA, 9);
        case Suolo::abitato:
            return indice(CEMENTO, 8 + static_cast<int>((hash(cella(x, 30.0), cella(y, 30.0), 3) >> 5) % 4));
        case Suolo::industria:
            return indice(ROCCIA, 11 + static_cast<int>((hash(cella(x, 40.0), cella(y, 40.0), 5) >> 5) % 3));
        case Suolo::roccia:
            return indice(ROCCIA, 8 + static_cast<int>((hash(cella(x, 30.0), cella(y, 30.0), 3) >> 5) % 4));
    }
    return indice(PRATO, 9);
}

}  // namespace

namespace {
// Il rumore delle nubi: due ottave di rumore a valori, su una griglia. La soglia si legge da una tabella dei quantili, così la frazione coperta è proprio la copertura
double rumore_valore(double x, double y) {
    const double fx = std::floor(x), fy = std::floor(y);
    const double u = x - fx, v = y - fy, su = u * u * (3.0 - 2.0 * u), sv = v * v * (3.0 - 2.0 * v);
    const auto ix = static_cast<std::int64_t>(fx), iy = static_cast<std::int64_t>(fy);
    const auto g = [](std::int64_t a, std::int64_t b) { return static_cast<double>(hash(a, b, 11) & 0xFFFF) / 65535.0; };
    const double a = g(ix, iy) + (g(ix + 1, iy) - g(ix, iy)) * su, b = g(ix, iy + 1) + (g(ix + 1, iy + 1) - g(ix, iy + 1)) * su;
    return a + (b - a) * sv;
}
double rumore_nube(double x, double y) { return 0.7 * rumore_valore(x, y) + 0.3 * rumore_valore(x * 2.7 + 13.0, y * 2.7 - 7.0); }
double soglia_nube(double copertura) {
    static const std::vector<double> quantili = [] {
        std::vector<double> q;
        q.reserve(10000);
        for (int j = 0; j < 100; ++j)
            for (int i = 0; i < 100; ++i) q.push_back(rumore_nube(i * 0.37 + 101.0, j * 0.41 - 57.0));
        std::sort(q.begin(), q.end());
        return q;
    }();
    return quantili[static_cast<std::size_t>(std::clamp(copertura, 0.0, 1.0) * 9999.0)];
}
}  // namespace

double StratoNube::densita(double x, double y) const {
    if (copertura <= 0.0) return 0.0;
    if (copertura >= 0.995) return 1.0;
    const double d = (soglia_nube(copertura) - rumore_nube((x - scarto_x) / scala, (y - scarto_y) / scala)) / 0.03;
    return std::clamp(d, 0.0, 1.0);
}

// Vertice nello spazio della camera con gli attributi da interpolare
struct ResaTerreno::Vertice {
    double x, y, z;            // camera: destra, su, avanti
    double luce, dist, wx, wy; // livello di luce, distanza, coordinate del mondo
};

// I blocchi che si vedono in questo disegno, coi vertici già in camera e sullo schermo: si calcolano una volta e li leggono tutti i riquadri (1.8.0).
// Un lotto è una riga di blocchi; l'ordine è quello di sempre, da nord a sud e da ovest a est
struct ResaTerreno::Rete {
    struct Blocco {
        V3 spigoli[8];               // la scatola, in camera
        int nx = 0, ny = 0;          // vertici per lato
        std::size_t da = 0;          // i suoi vertici: la griglia nx × ny, poi le gonne dei quattro bordi (su, giù, sinistra, destra)
        bool davanti = false;        // tutti oltre il piano vicino: allora vale il riquadro sullo schermo
        int x0 = 0, x1 = 0, y0 = 0, y1 = 0;
    };
    struct Punto {
        double x, y;                 // sullo schermo
    };
    struct Lotto {
        std::vector<Blocco> blocchi;
        std::vector<Vertice> vertici;
        std::vector<Punto> punti;
    };
    std::vector<Lotto> lotti;
    int usati = 0;
};

ResaTerreno::ResaTerreno(const Terreno& t, const Colormap& luce, const Colormap& nebbia, std::shared_ptr<const Precalcolo> precalcolo)
    : t_(t), luce_(luce), nebbia_(nebbia), pre_(precalcolo ? std::move(precalcolo) : precalcola(t)) {}

std::shared_ptr<const ResaTerreno::Precalcolo> ResaTerreno::precalcola(const Terreno& t) {
    auto pre = std::make_shared<Precalcolo>();
    auto& nx_ = pre->nx;
    auto& ny_ = pre->ny;
    auto& nz_ = pre->nz;
    auto& scatole_ = pre->scatole;
    auto& blocchi_c_ = pre->blocchi_c;
    auto& quota_bordo_ = pre->quota_bordo;
    const int nc = t.colonne(), nr = t.righe();
    const std::size_t n = static_cast<std::size_t>(nc) * nr;
    nx_.resize(n);
    ny_.resize(n);
    nz_.resize(n);
    for (int r = 0; r < nr; ++r)
        for (int c = 0; c < nc; ++c) {
            const int ca = std::max(c - 1, 0), cb = std::min(c + 1, nc - 1);
            const int ra = std::max(r - 1, 0), rb = std::min(r + 1, nr - 1);
            const double dzdx = (t.quota_cella(cb, r) - t.quota_cella(ca, r)) / ((cb - ca) * t.lato());
            const double dzdy = (t.quota_cella(c, ra) - t.quota_cella(c, rb)) / ((rb - ra) * t.lato());   // y verso nord
            const double k = 1.0 / std::sqrt(dzdx * dzdx + dzdy * dzdy + 1.0);
            const std::size_t i = static_cast<std::size_t>(r) * nc + c;
            nx_[i] = static_cast<float>(-dzdx * k);
            ny_[i] = static_cast<float>(-dzdy * k);
            nz_[i] = static_cast<float>(k);
        }
    // quote minime e massime di ogni blocco, con un margine per gli alberi e le gonne
    blocchi_c_ = (nc - 2) / BLOCCO + 1;
    const int blocchi_r = (nr - 2) / BLOCCO + 1;
    scatole_.resize(static_cast<std::size_t>(blocchi_c_) * blocchi_r);
    for (int br = 0; br < blocchi_r; ++br)
        for (int bc = 0; bc < blocchi_c_; ++bc) {
            double zmin = 1e9, zmax = -1e9;
            for (int r = br * BLOCCO; r <= std::min((br + 1) * BLOCCO, nr - 1); ++r)
                for (int c = bc * BLOCCO; c <= std::min((bc + 1) * BLOCCO, nc - 1); ++c) {
                    zmin = std::min<double>(zmin, t.quota_cella(c, r));
                    zmax = std::max<double>(zmax, t.quota_cella(c, r));
                }
            scatole_[static_cast<std::size_t>(br) * blocchi_c_ + bc] = {zmin - 30.0 - PASSO_MASSIMO * t.lato(), zmax + 30.0};
        }
    // la quota media del bordo: lì sta il piano di campi che continua oltre la griglia
    double somma = 0.0;
    for (int c = 0; c < nc; ++c) somma += t.quota_cella(c, 0) + t.quota_cella(c, nr - 1);
    for (int r = 0; r < nr; ++r) somma += t.quota_cella(0, r) + t.quota_cella(nc - 1, r);
    quota_bordo_ = somma / (2.0 * (nc + nr));
    pre->quota_massima = -1e9;
    for (const auto& [zmin, zmax] : scatole_) pre->quota_massima = std::max(pre->quota_massima, zmax);
    return pre;
}

// Dopo il terreno e solo dove non c'è (1.8.0): il cielo costa una radice e un arcoseno per punto
void ResaTerreno::disegna_cielo(Tela& tela, const Camera& cam, const Rettangolo& v) const {
    const auto terra = [&](int py) { return zbuf_.data() + static_cast<std::size_t>(py) * tela.larghezza(); };   // zero: nessun triangolo
    if (il_.termico) {
        const std::uint8_t freddo = ResaTermica::indice(il_.termico->cielo);
        for (int py = v.y; py < v.y + v.h; ++py) {
            const float* zr = terra(py);
            std::uint8_t* riga = tela.riga(py);
            for (int px = v.x; px < v.x + v.w; ++px)
                if (!(zr[px] > 0.0f)) riga[px] = freddo;
        }
        return;
    }
    const double f = cam.focale();
    // il rosso dell'orizzonte: dalla parte del Sole, in una fascia bassa
    const V3 vs = il_.sole_vero;
    const double vh = std::max(std::hypot(vs.x, vs.y), 1e-6);
    for (int py = v.y; py < v.y + v.h; ++py) {
        std::uint8_t* riga = tela.riga(py);
        const float* zr = terra(py);
        const double sv = (cam.cy() - (py + 0.5)) / f;
        for (int px = v.x; px < v.x + v.w; ++px) {
            if (zr[px] > 0.0f) continue;
            const double su = (px + 0.5 - cam.cx()) / f;
            const double dz = cam.avanti().z + cam.destra().z * su + cam.su().z * sv;
            const double elev = std::asin(std::clamp(dz / std::sqrt(1.0 + su * su + sv * sv), -1.0, 1.0)) * 180.0 / std::numbers::pi;
            const double fascia = std::clamp(15.0 - elev / 30.0 * 15.0, 0.0, 15.0);
            const int k = std::min(static_cast<int>(fascia), 14);
            riga[px] = static_cast<std::uint8_t>(blocco::CIELO + k + (BAYER4[py & 3][px & 3] < (fascia - k) * 16 ? 1 : 0));
            if (il_.rosso > 0.0 && elev > -2.0 && elev < 9.0) {
                const V3 d = cam.avanti() + cam.destra() * su + cam.su() * sv;
                const double a = 0.5 + 0.5 * (d.x * vs.x + d.y * vs.y) / (std::max(std::hypot(d.x, d.y), 1e-6) * vh);
                const double alto = 1.0 - std::max(elev, 0.0) / 9.0;
                const double c = il_.rosso * a * a * alto * alto;
                if (c * 16.0 > BAYER4[py & 3][px & 3] + 0.5)
                    riga[px] = static_cast<std::uint8_t>(blocco::FUOCO + (elev < 1.5 ? 9 : elev < 4.0 ? 8 : 7));
            }
        }
    }
}

double ResaTerreno::piu_luce(double x, double y, double z) const {
    double piu = 0.0;
    for (const auto& q : il_.dinamiche) {
        const double dx = x - q.p.x, dy = y - q.p.y, dz = z - q.p.z, d2 = dx * dx + dy * dy + dz * dz, r2 = q.raggio * q.raggio;
        if (d2 < r2) piu += q.livello * (1.0 - d2 / r2);
    }
    return piu;
}

bool ResaTerreno::in_ombra(int c, int r) const {
    // Il raggio verso la sorgente, cella per cella, finché non esce sopra la quota più alta del teatro. Il risultato resta finché la sorgente non si sposta
    const int nc = t_.colonne(), nr = t_.righe();
    const std::size_t i = static_cast<std::size_t>(r) * nc + c;
    std::atomic_ref<std::uint8_t> casella(ombra_[i]);
    const std::uint8_t v = casella.load(std::memory_order_relaxed);
    if (v >> 1 == ombra_giro_) return v & 1;
    const V3& s = il_.sole;
    const double so = std::max(std::hypot(s.x, s.y), 1e-6), lato = t_.lato(), pendenza = s.z / so;
    const double dc = s.x / so, dr = -s.y / so;   // le righe vanno verso sud
    const double z0 = t_.quota_cella(c, r) + 2.0;
    const int massimo = static_cast<int>(std::min((pre_->quota_massima - z0) / std::max(pendenza * lato, 1e-6), 600.0));
    bool scuro = false;
    for (int k = 1, passo = 1; k <= massimo && !scuro; k += passo) {
        if (k > 64) passo = 2;
        const int qc = c + static_cast<int>(std::lround(dc * k)), qr = r + static_cast<int>(std::lround(dr * k));
        if (qc < 0 || qr < 0 || qc >= nc || qr >= nr) break;
        scuro = t_.quota_cella(qc, qr) > z0 + pendenza * lato * k;
    }
    casella.store(static_cast<std::uint8_t>(ombra_giro_ << 1 | (scuro ? 1 : 0)), std::memory_order_relaxed);
    return scuro;
}

double ResaTerreno::quota_disegnata(double x, double y, const Camera& cam) const {
    const int nc = t_.colonne(), nr = t_.righe();
    const double lato = t_.lato();
    const double fc = std::clamp((x - t_.x(0)) / lato, 0.0, nc - 1.0001), fr = std::clamp((t_.y(0) - y) / lato, 0.0, nr - 1.0001);
    // il blocco e il suo passo, come in disegna_banda
    const int c0 = std::min(static_cast<int>(fc) / BLOCCO * BLOCCO, std::max(nc - 2, 0) / BLOCCO * BLOCCO), r0 = std::min(static_cast<int>(fr) / BLOCCO * BLOCCO, std::max(nr - 2, 0) / BLOCCO * BLOCCO);
    const int c1 = std::min(c0 + BLOCCO, nc - 1), r1 = std::min(r0 + BLOCCO, nr - 1);
    const auto& [zmin, zmax] = pre_->scatole[static_cast<std::size_t>(r0 / BLOCCO) * pre_->blocchi_c + c0 / BLOCCO];
    const V3 cp = cam.pos();
    const double xa = t_.x(c0), xb = t_.x(c1), y_a = t_.y(r1), y_b = t_.y(r0);
    const double dx = std::max({xa - cp.x, 0.0, cp.x - xb}), dy = std::max({y_a - cp.y, 0.0, cp.y - y_b}), dz = std::max({zmin - cp.z, 0.0, cp.z - zmax});
    const double d = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
    int s = 1;
    while (s < PASSO_MASSIMO && cam.focale() * lato * (2 * s) / d <= pixel_per_cella) s *= 2;
    // la cella del passo, e i due triangoli con la diagonale da (ci, ri) a (cj, rj)
    const int ci = c0 + static_cast<int>((fc - c0) / s) * s, ri = r0 + static_cast<int>((fr - r0) / s) * s;
    const int cj = std::min(ci + s, c1), rj = std::min(ri + s, r1);
    const double tc = cj > ci ? (fc - ci) / (cj - ci) : 0.0, tr = rj > ri ? (fr - ri) / (rj - ri) : 0.0;
    const double a = t_.quota_cella(ci, ri), b = t_.quota_cella(cj, ri), e = t_.quota_cella(ci, rj), q = t_.quota_cella(cj, rj);
    return tc >= tr ? a + (b - a) * tc + (q - b) * tr : a + (e - a) * tr + (q - e) * tc;
}

Istanza ResaTerreno::posata(const Istanza& ist, const Camera& cam) const {
    if (!ist.modello) return ist;
    const Modello& m = *ist.modello;
    if (m.categoria == "velivolo" || m.categoria == "arma") return ist;
    const double suolo = t_.quota(ist.x, ist.y);
    if (std::abs(ist.z - suolo) > 0.5) return ist;   // in aria, su un ponte, sopra un altro: non è posato sul suolo
    // l'impronta: gli angoli del modello, girato con la sua prua
    float x0 = m.impronta[0], x1 = m.impronta[1], y0 = m.impronta[2], y1 = m.impronta[3];
    if (x0 == x1)   // un modello fatto senza carica(): l'impronta si misura qui
        for (std::size_t i = 0; i + 2 < m.vertici.size(); i += 3)
            x0 = std::min(x0, m.vertici[i]), x1 = std::max(x1, m.vertici[i]), y0 = std::min(y0, m.vertici[i + 1]), y1 = std::max(y1, m.vertici[i + 1]);
    constexpr double G = std::numbers::pi / 180.0;
    const double p = ist.prua * G, ax = std::sin(p), ay = std::cos(p), dx = std::cos(p), dy = -std::sin(p);
    const auto h = [&](double a, double d) { return quota_disegnata(ist.x + ax * a + dx * d, ist.y + ay * a + dy * d, cam); };
    const double av_s = h(x1, y0), av_d = h(x1, y1), di_s = h(x0, y0), di_d = h(x0, y1), qui = quota_disegnata(ist.x, ist.y, cam);
    Istanza r = ist;
    const std::string& k = m.categoria;
    const bool mezzo = k == "veicolo" || k == "mezzo" || k == "lanciatore" || k == "radar" || k == "generatore" || k == "posto_comando";
    const bool struttura = !mezzo || ist.relitto;
    if (struttura) {
        // la fondazione: all'angolo più basso, interrata a monte; dal lato a valle non galleggia mai
        r.z = std::min({av_s, av_d, di_s, di_d, qui});
    } else {
        // un mezzo poggia sulle ruote o sui cingoli: al pendio sotto di lui, inclinato quanto il suolo
        r.z = std::max((av_s + av_d + di_s + di_d) / 4.0, qui - 1.0);
        if (ist.beccheggio == 0.0 && x1 > x0) r.beccheggio = std::clamp(std::atan2((av_s + av_d) - (di_s + di_d), 2.0 * (x1 - x0)) / G, -25.0, 25.0);
        if (ist.rollio == 0.0 && y1 > y0) r.rollio = std::clamp(std::atan2((av_s + di_s) - (av_d + di_d), 2.0 * (y1 - y0)) / G, -25.0, 25.0);
    }
    return r;
}

void ResaTerreno::disegna_ombre(Tela& tela, const Camera& cam, const std::vector<Istanza>& istanze) const {
    // Facce proiettate lungo la luce sul suolo sotto il modello: un retino, non una luce. Una sorgente quasi all'orizzonte stende ombre lunghissime, e lì non si disegnano
    if (il_.termico || il_.ombre_modelli <= 0.0 || il_.sole.z < 0.04) return;
    constexpr double G = std::numbers::pi / 180.0, LONTANO_M = 8000.0;
    const Rettangolo& vv = cam.vista();
    const int W = tela.larghezza();
    const double f = cam.focale();
    const V3 cp = cam.pos(), s = il_.sole;
    std::vector<V3> mondo;
    for (const auto& ist0 : istanze) {
        if (!ist0.modello) continue;
        const Istanza ist = posata(ist0, cam);
        const Modello& m = *ist.modello;
        const V3 centro{ist.x, ist.y, ist.z};
        const double dist_c = norma(centro - cp);
        if (dist_c - m.raggio > std::min(LONTANO_M, il_.visibilita)) continue;
        const double suolo = t_.quota(ist.x, ist.y);
        if (ist.z - suolo > 300.0) continue;
        const double p = ist.prua * G, bc = ist.beccheggio * G, rl = ist.rollio * G;
        const V3 avanti{std::sin(p) * std::cos(bc), std::cos(p) * std::cos(bc), std::sin(bc)};
        const V3 destra0{std::cos(p), -std::sin(p), 0.0};
        const V3 su0 = vettoriale(destra0, avanti);
        const V3 destra = destra0 * std::cos(rl) - su0 * std::sin(rl), su = su0 * std::cos(rl) + destra0 * std::sin(rl);
        const std::size_t nv = m.vertici.size() / 3;
        mondo.resize(nv);
        for (std::size_t i = 0; i < nv; ++i) {
            V3 q = centro + avanti * m.vertici[3 * i] + destra * m.vertici[3 * i + 1] + su * m.vertici[3 * i + 2];
            q = q - s * (std::max(q.z - suolo, 0.0) / s.z);
            q.z = suolo + 0.3;
            mondo[i] = cam.in_camera(q);
        }
        const double copre = il_.ombre_modelli * std::clamp(1.2 - dist_c / std::min(LONTANO_M, il_.visibilita), 0.0, 1.0);
        for (const auto& fc : m.facce)
            for (std::size_t k = 1; k + 1 < fc.size(); ++k) {
                const V3* q[3] = {&mondo[static_cast<std::size_t>(fc[0])], &mondo[static_cast<std::size_t>(fc[k])], &mondo[static_cast<std::size_t>(fc[k + 1])]};
                if (q[0]->z < VICINO || q[1]->z < VICINO || q[2]->z < VICINO) continue;
                double sx[3], sy[3], iw[3];
                for (int j = 0; j < 3; ++j) {
                    iw[j] = 1.0 / q[j]->z;
                    sx[j] = cam.cx() + f * q[j]->x * iw[j];
                    sy[j] = cam.cy() - f * q[j]->y * iw[j];
                }
                const double area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]);
                if (std::abs(area) < 1e-9) continue;
                const int x0 = std::max(static_cast<int>(std::floor(std::min({sx[0], sx[1], sx[2]}))), vv.x), x1 = std::min(static_cast<int>(std::ceil(std::max({sx[0], sx[1], sx[2]}))), vv.x + vv.w);
                const int y0 = std::max(static_cast<int>(std::floor(std::min({sy[0], sy[1], sy[2]}))), vv.y), y1 = std::min(static_cast<int>(std::ceil(std::max({sy[0], sy[1], sy[2]}))), vv.y + vv.h);
                const double kk = 1.0 / area;
                for (int py = y0; py < y1; ++py) {
                    std::uint8_t* riga = tela.riga(py);
                    const float* zr = zbuf_.data() + static_cast<std::size_t>(py) * W;
                    for (int px = x0; px < x1; ++px) {
                        if (copre * 16.0 <= BAYER4[py & 3][px & 3] + 0.5) continue;
                        const double cx = px + 0.5, cy = py + 0.5;
                        const double l0 = ((sx[1] - cx) * (sy[2] - cy) - (sx[2] - cx) * (sy[1] - cy)) * kk;
                        const double l1 = ((sx[2] - cx) * (sy[0] - cy) - (sx[0] - cx) * (sy[2] - cy)) * kk;
                        const double l2 = 1.0 - l0 - l1;
                        if (l0 < -1e-9 || l1 < -1e-9 || l2 < -1e-9) continue;
                        // dietro un rilievo non si vede; il suolo vero può stare poco sopra o sotto il piano dell'ombra
                        if (zr[px] > (l0 * iw[0] + l1 * iw[1] + l2 * iw[2]) * 1.02f) continue;
                        if (zr[px] == 0.0f) continue;
                        riga[px] = static_cast<std::uint8_t>(blocco::NERI + 1);
                    }
                }
            }
    }
}

// ---------- le nubi viste (nodo 70). La simulazione usa StratoNube::densita, che non cambia: qui si disegna soltanto. Tre generi, dal loro strato:
// cumuli (spessi, non coperti del tutto, sotto i 5500 m), strati (il resto) e cirri (alti). I cumuli hanno un volume: un rilievo di nube sopra la base piatta,
// con la cima al sole e la base in ombra. Il rilievo si calcola a tessere di 60 m, una volta, e resta: le nubi si muovono col vento, il rilievo con loro.
namespace {

double rumore_fine(double x, double y) {
    return 0.5 * rumore_valore(x * 4.1 + 3.1, y * 4.1 - 1.7) + 0.3 * rumore_valore(x * 9.3 - 5.2, y * 9.3 + 2.9) + 0.2 * rumore_valore(x * 21.7 + 7.7, y * 21.7 - 4.4);
}

enum class GenereNube { strato, cumulo, cirro };

GenereNube genere_di(const StratoNube& n, bool piene) {
    if (n.base >= 5500.0) return GenereNube::cirro;
    if (!piene) return GenereNube::strato;
    const double h = n.cima - n.base;
    if (h >= 800.0 && h <= 6000.0 && n.copertura <= 0.75) return GenereNube::cumulo;
    return GenereNube::strato;
}

constexpr double CELLA_NUBE = 60.0;
constexpr int LATO_TESSERA = 64;

}  // namespace

struct ResaTerreno::CacheNubi {
    struct Tessera {
        float h[(LATO_TESSERA + 1) * (LATO_TESSERA + 1)];
    };
    std::mutex m;
    std::unordered_map<std::uint64_t, std::unique_ptr<Tessera>> tessere;

    // il rilievo, da 0 (niente) a 1 (la cima dello strato), nelle coordinate dello strato (senza lo spostamento del vento)
    static float rilievo(const StratoNube& n, double u, double y) {
        // la cupola: sale piano dal bordo, e in cima i bozzi del cavolfiore, più piccoli
        const double r = rumore_nube(u / n.scala, y / n.scala) + 0.06 * (rumore_fine(u / n.scala, y / n.scala) - 0.5);
        const double d = std::clamp((soglia_nube(n.copertura) - r) / 0.24, 0.0, 1.0);
        if (d <= 0.0) return 0.0f;
        const double cupola = std::sqrt(std::max(1.0 - (1.0 - d) * (1.0 - d), 0.0));   // il profilo di un mezzo cerchio: fianchi tondi, cima larga
        const double bozzi = rumore_fine(u / (n.scala * 0.4), y / (n.scala * 0.4));
        return static_cast<float>(std::clamp(cupola * (0.8 + 0.2 * bozzi), 0.0, 1.0));
    }
    const Tessera* tessera(const StratoNube& n, std::int64_t ix, std::int64_t iy) {
        const std::uint64_t chiave = (static_cast<std::uint64_t>(ix & 0xFFFFF) << 40) ^ (static_cast<std::uint64_t>(iy & 0xFFFFF) << 20) ^
                                     (static_cast<std::uint64_t>(n.scala) * 2654435761ull) ^ (static_cast<std::uint64_t>(n.copertura * 1000.0) << 8) ^ static_cast<std::uint64_t>(n.base);
        std::lock_guard<std::mutex> g(m);
        auto& t = tessere[chiave];
        if (!t) {
            t = std::make_unique<Tessera>();
            for (int j = 0; j <= LATO_TESSERA; ++j)
                for (int i = 0; i <= LATO_TESSERA; ++i)
                    t->h[j * (LATO_TESSERA + 1) + i] = rilievo(n, (static_cast<double>(ix) * LATO_TESSERA + i) * CELLA_NUBE, (static_cast<double>(iy) * LATO_TESSERA + j) * CELLA_NUBE);
        }
        return t.get();
    }
};

void ResaTerreno::disegna_nubi(Tela& tela, const Camera& cam, const Rettangolo& v) const {
    CacheNubi& cache = *cache_nubi_;   // creata da disegna, prima delle fasce
    const double f = cam.focale();
    const int W = tela.larghezza();
    const V3 cp = cam.pos(), &av = cam.avanti(), &de = cam.destra(), &us = cam.su();
    const auto chiaro = [&](double lv) { return std::clamp(lv, 0.0, 30.999); };
    const double amb = il_.ambiente, dif = il_.diffusa * std::max(il_.sole.z, 0.0);
    const double lv_sotto = chiaro(amb * 0.8 + dif * 0.15), lv_sopra = chiaro(amb + il_.diffusa * std::max(il_.sole.z, 0.25));
    // non bianco pieno: sopra le nubi l'HUD deve restare leggibile
    const auto base_colore = static_cast<std::uint8_t>(blocco::NEVE + 6);
    for (const StratoNube& n : il_.nubi) {
        const GenereNube genere = genere_di(n, il_.nubi_piene);
        const double spessore = std::max(n.cima - n.base, 1.0);
        const bool sotto = cp.z < n.base, sopra = cp.z > n.cima, dentro = !sotto && !sopra && n.copre(cp.x, cp.y);
        const std::uint8_t freddo = il_.termico ? ResaTermica::indice(il_.termico->aria - 6.5 * (n.base - cp.z * 0.0) / 1000.0) : std::uint8_t{0};
        // il rilievo di un cumulo in un punto del mondo, con l'ultima tessera tenuta a mano
        const CacheNubi::Tessera* ultima = nullptr;
        std::int64_t ux = INT64_MIN, uy = INT64_MIN;
        const auto rilievo = [&](double x, double y) {
            const double u = (x - n.scarto_x) / CELLA_NUBE, w = (y - n.scarto_y) / CELLA_NUBE;
            const double fu = std::floor(u), fw = std::floor(w);
            const auto iu = static_cast<std::int64_t>(fu), iw = static_cast<std::int64_t>(fw);
            const std::int64_t tx = iu >= 0 ? iu / LATO_TESSERA : (iu + 1) / LATO_TESSERA - 1, ty = iw >= 0 ? iw / LATO_TESSERA : (iw + 1) / LATO_TESSERA - 1;
            if (tx != ux || ty != uy || !ultima) ultima = cache.tessera(n, tx, ty), ux = tx, uy = ty;
            const int ci = static_cast<int>(iu - tx * LATO_TESSERA), cj = static_cast<int>(iw - ty * LATO_TESSERA);
            const float* h = ultima->h + cj * (LATO_TESSERA + 1) + ci;
            const double a = u - fu, b = w - fw;
            return (h[0] * (1 - a) + h[1] * a) * (1 - b) + (h[LATO_TESSERA + 1] * (1 - a) + h[LATO_TESSERA + 2] * a) * b;
        };
        if (genere == GenereNube::cumulo && !il_.termico) {
            // Il cumulo a blocchi di 2×2: il raggio al centro del blocco, poi i quattro pixel, ognuno col suo z-buffer, il suo retino e la sua foschia
            for (int py0 = v.y; py0 < v.y + v.h; py0 += 2) {
                const double sv = (cam.cy() - (py0 + 1.0)) / f;
                for (int px0 = v.x; px0 < v.x + v.w; px0 += 2) {
                    const double su = (px0 + 1.0 - cam.cx()) / f;
                    const double dx = av.x + de.x * su + us.x * sv, dy = av.y + de.y * su + us.y * sv, dz = av.z + de.z * su + us.z * sv;
                    const double norma = std::sqrt(dx * dx + dy * dy + dz * dz);
                    double t0 = 0.0, t1 = 0.0;
                    if (std::abs(dz) < 1e-6) {
                        if (sotto || sopra) continue;
                        t1 = 60000.0;
                    } else {
                        const double ta = (n.base - cp.z) / dz, tb = (n.cima - cp.z) / dz;
                        t0 = std::max(std::min(ta, tb), 0.0), t1 = std::max(ta, tb);
                    }
                    t1 = std::min(t1, std::min(il_.visibilita * 1.4, 70000.0) / norma);
                    if (t1 <= t0) continue;
                    // c'è già qualcosa più vicino della fetta in tutti e quattro: niente da fare
                    const float w0 = static_cast<float>(1.0 / std::max(t0, 1.0));
                    bool serve = false;
                    for (int q = 0; q < 4; ++q) {
                        const int px = px0 + (q & 1), py = py0 + (q >> 1);
                        if (px < v.x + v.w && py < v.y + v.h && zbuf_[static_cast<std::size_t>(py) * W + px] < w0) serve = true;
                    }
                    if (!serve) continue;
                    const int passi = std::clamp(static_cast<int>((t1 - t0) * norma / 400.0), 5, 28);
                    const double dt = (t1 - t0) / passi;
                    const double sfasa = (BAYER4[py0 & 3][px0 & 3] - 7.5) / 32.0;
                    double prima = t0, colpo = -1.0;
                    const auto pieno = [&](double tt) {
                        const double z = cp.z + dz * tt;
                        if (z < n.base - 1.0) return false;
                        const double h = rilievo(cp.x + dx * tt, cp.y + dy * tt);
                        return h > 0.0 && z <= n.base + h * spessore;
                    };
                    for (int k = 0; k <= passi; ++k) {
                        const double tt = t0 + dt * (k + (k == 0 ? 0.0 : sfasa));
                        if (pieno(tt)) {
                            double a = prima, b = tt;   // tre passi di bisezione: il bordo non fa scalini
                            for (int r = 0; r < 3; ++r) {
                                const double m = 0.5 * (a + b);
                                if (pieno(m)) b = m;
                                else a = m;
                            }
                            colpo = b;
                            break;
                        }
                        prima = tt;
                    }
                    if (colpo < 0.0) continue;
                    const double t = std::max(colpo, 1.0);
                    const double x = cp.x + dx * t, y = cp.y + dy * t, z = cp.z + dz * t;
                    const double h = rilievo(x, y);
                    double lv;
                    if (z <= n.base + 2.0 && dz > 0.0) {
                        lv = chiaro(amb * 0.95 + dif * 0.22 - h * 2.0);   // la base, da sotto: grigia, più scura dove la nube è alta
                    } else {
                        // il fianco e la cima: la normale dal rilievo, la luce del Sole, più scuro verso il basso
                        const double e = 2.0 * CELLA_NUBE;
                        const double gx = (rilievo(x + e, y) - rilievo(x - e, y)) * spessore / (2 * e), gy = (rilievo(x, y + e) - rilievo(x, y - e)) * spessore / (2 * e);
                        const double nn = std::sqrt(gx * gx + gy * gy + 1.0);
                        const double lambert = std::max((-gx * il_.sole.x - gy * il_.sole.y + il_.sole.z) / nn, 0.0);
                        const double alto = std::clamp((z - n.base) / spessore, 0.0, 1.0);
                        // la nube in ombra non è nera: la luce le gira dentro. Più scura verso la base
                        lv = chiaro((amb * 1.25 + il_.diffusa * (0.4 + 0.6 * lambert)) * (0.82 + 0.18 * alto));
                    }
                    const float iw = static_cast<float>(1.0 / t);
                    const double nf = std::clamp(t * norma / il_.visibilita * 15.0, 0.0, 14.999);
                    for (int q = 0; q < 4; ++q) {
                        const int px = px0 + (q & 1), py = py0 + (q >> 1);
                        if (px >= v.x + v.w || py >= v.y + v.h) continue;
                        float& zp = zbuf_[static_cast<std::size_t>(py) * W + px];
                        if (zp >= iw) continue;
                        zp = iw;
                        const int soglia = BAYER4[py & 3][px & 3];
                        int kf = static_cast<int>(nf);
                        if (soglia < (nf - kf) * 16) ++kf;
                        int liv = static_cast<int>(lv);
                        if (soglia < (lv - liv) * 16) ++liv;
                        tela.riga(py)[px] = nebbia_(kf, luce_(liv, base_colore));
                    }
                }
            }
            continue;
        }
        for (int py = v.y; py < v.y + v.h; ++py) {
            std::uint8_t* riga = tela.riga(py);
            float* zr = zbuf_.data() + static_cast<std::size_t>(py) * W;
            const int* bayer = BAYER4[py & 3];
            const double sv = (cam.cy() - (py + 0.5)) / f;
            for (int px = v.x; px < v.x + v.w; ++px) {
                const double su = (px + 0.5 - cam.cx()) / f;
                const double dx = av.x + de.x * su + us.x * sv, dy = av.y + de.y * su + us.y * sv, dz = av.z + de.z * su + us.z * sv;
                const double norma = std::sqrt(dx * dx + dy * dy + dz * dz);
                const int soglia = bayer[px & 3];
                double t = 0.0, densita = 1.0, lv = lv_sotto;
                {
                    if (dentro) {
                        t = 150.0;   // dentro la nube si vede a poche decine di metri
                    } else {
                        if (dz > 1e-5 && cp.z < n.base) t = (n.base - cp.z) / dz;
                        else if (dz > 1e-5 && cp.z <= n.cima) t = (n.cima - cp.z) / dz, lv = lv_sopra;
                        else if (dz < -1e-5 && cp.z > n.cima) t = (n.cima - cp.z) / dz, lv = lv_sopra;
                        else if (dz < -1e-5 && cp.z >= n.base) t = (n.base - cp.z) / dz;
                        else continue;
                        if (t > 400000.0) continue;
                        const float iw = static_cast<float>(1.0 / t);
                        if (zr[px] >= iw) continue;
                        const double x = cp.x + t * dx, y = cp.y + t * dy, yv = y - n.scarto_y;
                        densita = n.densita(x, y);
                        if (genere == GenereNube::cirro) {
                            // filamenti, stirati nel verso del vento: mai pieni, si vede attraverso
                            const double u = (x - n.scarto_x) / n.scala;
                            const double fil = rumore_valore(u * 0.35, yv / n.scala * 3.2) * 0.6 + rumore_fine(u * 0.5, yv / n.scala * 2.0) * 0.4;
                            densita = std::clamp((fil - (1.0 - n.copertura) * 0.55 - 0.12) * 3.0, 0.0, 0.75);
                            lv = chiaro(amb * 1.1 + il_.diffusa * std::max(il_.sole.z, 0.35) * 1.15);
                        } else if (densita > 0.0) {
                            // lo strato: ondulato. Da sotto più scuro dove è spesso, da sopra la luce cambia un poco
                            // le onde dello strato, a due scale: da sotto chiazze più scure dove è spesso, da sopra un rilievo basso che prende il Sole
                            const double u = (x - n.scarto_x), fine = rumore_fine(u / (n.scala * 0.25), yv / (n.scala * 0.25)), largo = rumore_valore(u / (n.scala * 0.8), yv / (n.scala * 0.8));
                            if (lv == lv_sopra) {
                                const double e = n.scala * 0.05;
                                const double gx = rumore_fine((u + e) / (n.scala * 0.25), yv / (n.scala * 0.25)) - fine, gy = rumore_fine(u / (n.scala * 0.25), (yv + e) / (n.scala * 0.25)) - fine;
                                const double luce = std::clamp(0.75 - 4.0 * (gx * il_.sole.x + gy * il_.sole.y), 0.4, 1.1);
                                lv = chiaro((amb + il_.diffusa * std::max(il_.sole.z, 0.25) * luce) * (0.92 + 0.12 * largo));
                            } else {
                                lv = chiaro(lv_sotto * (0.62 + 0.3 * fine + 0.25 * largo) - std::min(spessore / 1500.0, 2.0));
                                if (il_.pioggia_mm) lv = chiaro(lv - std::min(il_.pioggia_mm(x, y) * 0.9, 4.0));   // dove piove la base è più bassa e più scura: la stessa pioggia del radar
                            }
                        }
                        if (densita <= 0.0) continue;
                    }
                    const float iw = static_cast<float>(1.0 / t);
                    if (zr[px] >= iw) continue;
                    if (densita * 16.0 < soglia + 0.5) continue;
                    if (genere != GenereNube::cirro) zr[px] = iw;
                }
                if (il_.termico) {
                    riga[px] = freddo;
                    continue;
                }
                const double dist = t * norma;
                const double nf = std::clamp(dist / il_.visibilita * 15.0, 0.0, 14.999);
                int kf = static_cast<int>(nf);
                if (soglia < (nf - kf) * 16) ++kf;
                int liv = static_cast<int>(lv);
                if (soglia < (lv - liv) * 16) ++liv;
                riga[px] = nebbia_(kf, luce_(liv, base_colore));
            }
        }
    }
}

// Le torri dei temporali (nodo 70): la cella del radar meteo, col suo raggio, la sua base e la sua cima, diventa un cumulonembo col volume.
// Il fusto, un poco più largo in alto, e l'incudine portata dal vento sotto la tropopausa. A blocchi di 2×2, come i cumuli
void ResaTerreno::disegna_torri(Tela& tela, const Camera& cam, const Rettangolo& v) const {
    const double f = cam.focale();
    const int W = tela.larghezza();
    const V3 cp = cam.pos(), &av = cam.avanti(), &de = cam.destra(), &us = cam.su();
    const auto chiaro = [](double lv) { return std::clamp(lv, 0.0, 30.999); };
    const double amb = il_.ambiente;
    const auto base_colore = static_cast<std::uint8_t>(blocco::NEVE + 6);
    for (const Illuminazione::Torre& c : il_.torri) {
        const double R = c.raggio, H = std::max(c.cima - c.base, 1.0);
        // dentro la torre o no: s è la frazione d'altezza, l'incudine si allarga e va col vento
        const auto dentro = [&](double x, double y, double z) {
            const double s = (z - c.base) / H;
            if (s < 0.0 || s > 1.0) return false;
            double cx = c.x, cy = c.y, r;
            if (s < 0.8) r = R * (0.5 + 0.25 * s);
            else if (s < 0.86) r = R * 0.72;
            else {
                const double a = (s - 0.86) / 0.14;
                r = R * (0.72 + 1.9 * std::sqrt(a));
                cx += c.vento_x * R * 1.6 * a, cy += c.vento_y * R * 1.6 * a;
            }
            const double dx = x - cx, dy = y - cy, ang = std::atan2(dy, dx);
            r *= 0.82 + 0.36 * rumore_valore(ang * 2.0 + 7.0 + c.x * 1e-4, s * 9.0);
            return dx * dx + dy * dy < r * r;
        };
        const double raggio_scatola = R * 3.4;
        for (int py0 = v.y; py0 < v.y + v.h; py0 += 2) {
            const double sv = (cam.cy() - (py0 + 1.0)) / f;
            for (int px0 = v.x; px0 < v.x + v.w; px0 += 2) {
                const double su = (px0 + 1.0 - cam.cx()) / f;
                const double dx = av.x + de.x * su + us.x * sv, dy = av.y + de.y * su + us.y * sv, dz = av.z + de.z * su + us.z * sv;
                const double norma = std::sqrt(dx * dx + dy * dy + dz * dz);
                // il cilindro che la contiene, e la fetta fra base e cima
                const double ox = cp.x - c.x, oy = cp.y - c.y;
                const double qa = dx * dx + dy * dy, qb = 2.0 * (ox * dx + oy * dy), qc = ox * ox + oy * oy - raggio_scatola * raggio_scatola;
                if (qa < 1e-12) continue;
                const double disc = qb * qb - 4.0 * qa * qc;
                if (disc < 0.0) continue;
                double t0 = std::max((-qb - std::sqrt(disc)) / (2.0 * qa), 0.0), t1 = (-qb + std::sqrt(disc)) / (2.0 * qa);
                if (std::abs(dz) > 1e-6) {
                    const double ta = (c.base - cp.z) / dz, tb = (c.cima - cp.z) / dz;
                    t0 = std::max(t0, std::min(ta, tb)), t1 = std::min(t1, std::max(ta, tb));
                } else if (cp.z < c.base || cp.z > c.cima) {
                    continue;
                }
                t1 = std::min(t1, 150000.0 / norma);
                if (t1 <= t0) continue;
                const float w0 = static_cast<float>(1.0 / std::max(t0, 1.0));
                bool serve = false;
                for (int q = 0; q < 4; ++q) {
                    const int px = px0 + (q & 1), py = py0 + (q >> 1);
                    if (px < v.x + v.w && py < v.y + v.h && zbuf_[static_cast<std::size_t>(py) * W + px] < w0) serve = true;
                }
                if (!serve) continue;
                const int passi = std::clamp(static_cast<int>((t1 - t0) * norma / (R * 0.12)), 6, 48);
                const double dt = (t1 - t0) / passi;
                double prima = t0, colpo = -1.0;
                const auto pieno = [&](double tt) { return dentro(cp.x + dx * tt, cp.y + dy * tt, cp.z + dz * tt); };
                for (int k = 0; k <= passi; ++k) {
                    const double tt = t0 + dt * k;
                    if (pieno(tt)) {
                        double a = prima, b = tt;
                        for (int r = 0; r < 4; ++r) {
                            const double m = 0.5 * (a + b);
                            if (pieno(m)) b = m;
                            else a = m;
                        }
                        colpo = b;
                        break;
                    }
                    prima = tt;
                }
                if (colpo < 0.0) continue;
                const double t = std::max(colpo, 1.0);
                const double x = cp.x + dx * t, y = cp.y + dy * t, z = cp.z + dz * t, s = (z - c.base) / H;
                double lv;
                if (il_.termico) {
                    lv = 0.0;
                } else if (s < 0.02 && dz > 0.0) {
                    lv = chiaro(amb * 0.55);   // la base: scura, quasi nera, come sotto un temporale
                } else {
                    // il fianco: la normale è orizzontale verso fuori; in cima all'incudine guarda in su
                    double nx = x - c.x, ny = y - c.y;
                    const double nn = std::max(std::hypot(nx, ny), 1.0);
                    nx /= nn, ny /= nn;
                    const double su_cima = std::clamp((s - 0.9) / 0.1, 0.0, 1.0);
                    const double lambert = std::max((nx * il_.sole.x + ny * il_.sole.y) * (1.0 - su_cima) + il_.sole.z * (0.35 + 0.65 * su_cima), 0.0);
                    lv = chiaro((amb * 1.1 + il_.diffusa * (0.3 + 0.7 * lambert)) * (0.7 + 0.3 * s) * (0.85 + 0.15 * c.forza));
                }
                const float iw = static_cast<float>(1.0 / t);
                const double nf = std::clamp(t * norma / il_.visibilita * 15.0, 0.0, 14.999);
                const std::uint8_t freddo = il_.termico ? ResaTermica::indice(il_.termico->aria - 6.5 * (z - cp.z) / 1000.0 - 20.0) : std::uint8_t{0};
                for (int q = 0; q < 4; ++q) {
                    const int px = px0 + (q & 1), py = py0 + (q >> 1);
                    if (px >= v.x + v.w || py >= v.y + v.h) continue;
                    float& zp = zbuf_[static_cast<std::size_t>(py) * W + px];
                    if (zp >= iw) continue;
                    zp = iw;
                    if (il_.termico) {
                        tela.riga(py)[px] = freddo;
                        continue;
                    }
                    const int soglia = BAYER4[py & 3][px & 3];
                    int kf = static_cast<int>(nf);
                    if (soglia < (nf - kf) * 16) ++kf;
                    int liv = static_cast<int>(lv);
                    if (soglia < (lv - liv) * 16) ++liv;
                    tela.riga(py)[px] = nebbia_(kf, luce_(liv, base_colore));
                }
            }
        }
    }
}

// La pioggia vista da lontano: veli grigi fra il suolo e la base delle nubi, dove la pioggia al suolo c'è davvero, la stessa del radar meteo.
// Lungo il raggio, otto campioni sotto i 2000 m sul punto di vista o sotto la base: più pioggia attraversa, più il velo è fitto. A blocchi di 4×4
void ResaTerreno::disegna_pioggia(Tela& tela, const Camera& cam, const Rettangolo& v) const {
    if (il_.termico) return;
    const double f = cam.focale();
    const int W = tela.larghezza();
    const V3 cp = cam.pos(), &av = cam.avanti(), &de = cam.destra(), &us = cam.su();
    double base = 1e9;
    for (const StratoNube& n : il_.nubi) base = std::min(base, n.base);
    for (const auto& c : il_.torri) base = std::min(base, c.base);
    if (base > 1e8) return;   // senza nubi non piove
    const double lv = std::clamp(il_.ambiente * 0.95 + il_.diffusa * 0.12, 0.0, 30.999);
    const auto colore = static_cast<std::uint8_t>(blocco::NEVE + 6);
    for (int py0 = v.y; py0 < v.y + v.h; py0 += 4) {
        const double sv = (cam.cy() - (py0 + 2.0)) / f;
        for (int px0 = v.x; px0 < v.x + v.w; px0 += 4) {
            const double su = (px0 + 2.0 - cam.cx()) / f;
            const double dx = av.x + de.x * su + us.x * sv, dy = av.y + de.y * su + us.y * sv, dz = av.z + de.z * su + us.z * sv;
            const double norma = std::sqrt(dx * dx + dy * dy + dz * dz);
            // fin dove guarda il raggio: il suolo, o la base delle nubi, o 40 km
            double t1 = 40000.0 / norma;
            const float zb = zbuf_[static_cast<std::size_t>(py0 + 2 < v.y + v.h ? py0 + 2 : py0) * W + std::min(px0 + 2, v.x + v.w - 1)];
            if (zb > 0.0f) t1 = std::min(t1, 1.0 / zb);
            if (dz > 1e-5 && cp.z < base) t1 = std::min(t1, (base - cp.z) / dz);
            if (cp.z > base && dz >= 0.0) continue;
            double t0 = 0.0;
            if (cp.z > base) t0 = (base - cp.z) / dz;
            if (t1 <= t0) continue;
            double somma = 0.0;
            for (int k = 0; k < 8; ++k) {
                const double t = t0 + (t1 - t0) * (k + 0.5) / 8.0;
                somma += il_.pioggia_mm(cp.x + dx * t, cp.y + dy * t) * (t1 - t0) * norma / 8.0 / 1000.0;   // mm/h × km
            }
            // velo: da 1 mm/h per 10 km si comincia a vederlo; un temporale da vicino è un muro grigio. STIMA, per l'occhio
            const double velo = std::min(1.0 - std::exp(-somma * 0.025), 0.75);
            if (velo < 0.04) continue;
            const double nf = std::clamp(t1 * norma * 0.5 / il_.visibilita * 15.0, 0.0, 14.999);
            for (int q = 0; q < 16; ++q) {
                const int px = px0 + (q & 3), py = py0 + (q >> 2);
                if (px >= v.x + v.w || py >= v.y + v.h) continue;
                const int soglia = BAYER4[py & 3][px & 3];
                if (velo * 16.0 < soglia + 0.5) continue;
                int kf = static_cast<int>(nf);
                if (soglia < (nf - kf) * 16) ++kf;
                tela.riga(py)[px] = nebbia_(kf, luce_(static_cast<int>(lv), colore));
            }
        }
    }
}

void ResaTerreno::disegna_astri(Tela& tela, const Camera& cam) const {
    // Stelle a punti fissi, le stesse ogni notte, più fitte senza Luna; la Luna col suo disco e la sua fase. Solo dove il terreno non ha scritto
    const Rettangolo& vv = cam.vista();
    const int W = tela.larghezza();
    const double f = cam.focale();
    const auto punto = [&](int px, int py, std::uint8_t c) {
        if (px < vv.x || py < vv.y || px >= vv.x + vv.w || py >= vv.y + vv.h) return;
        if (zbuf_[static_cast<std::size_t>(py) * W + px] != 0.0f) return;
        tela.riga(py)[px] = c;
    };
    if (il_.stelle) {
        const int quante = il_.luna_su && !il_.luna_eclissi ? 500 : 1400;
        for (int i = 0; i < quante; ++i) {
            std::uint64_t h = (static_cast<std::uint64_t>(i) + 1) * 0x9E3779B97F4A7C15ull;
            h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
            h ^= h >> 27;
            const double u = static_cast<double>(h & 0xFFFFF) / 1048575.0, a = static_cast<double>((h >> 20) & 0xFFFFF) / 1048575.0 * 2.0 * std::numbers::pi;
            const double el = std::asin(u), ce = std::cos(el);   // sull'emisfero: uniforme in sin el
            if (u < 0.03) continue;
            const V3 q = cam.in_camera({cam.pos().x + std::sin(a) * ce * 1e6, cam.pos().y + std::cos(a) * ce * 1e6, cam.pos().z + u * 1e6});
            if (q.z <= 0.0) continue;
            const int k = static_cast<int>((h >> 40) & 7);
            punto(static_cast<int>(cam.cx() + f * q.x / q.z), static_cast<int>(cam.cy() - f * q.y / q.z), static_cast<std::uint8_t>(k == 0 ? blocco::SISTEMA + 15 : k < 3 ? blocco::SISTEMA + 7 : blocco::SISTEMA + 8));
        }
    }
    if (il_.sole_disco) {
        const V3& so = il_.sole_vero;
        const V3 q = cam.in_camera({cam.pos().x + so.x * 1e6, cam.pos().y + so.y * 1e6, cam.pos().z + so.z * 1e6});
        if (q.z > 0.0) {
            const double r = std::max(f * std::tan(0.27 * std::numbers::pi / 180.0), 3.0), sx = cam.cx() + f * q.x / q.z, sy = cam.cy() - f * q.y / q.z;
            // basso è rosso, alto è bianco
            const auto c = static_cast<std::uint8_t>(so.z < 0.05 ? blocco::FUOCO + 7 : so.z < 0.17 ? blocco::FUOCO + 3 : blocco::SISTEMA + 15);
            for (int py = static_cast<int>(sy - r); py <= static_cast<int>(sy + r); ++py)
                for (int px = static_cast<int>(sx - r); px <= static_cast<int>(sx + r); ++px)
                    if (std::hypot(px + 0.5 - sx, py + 0.5 - sy) <= r) punto(px, py, c);
        }
    }
    if (il_.luna_su) {
        const V3 q = cam.in_camera({cam.pos().x + il_.luna.x * 1e6, cam.pos().y + il_.luna.y * 1e6, cam.pos().z + il_.luna.z * 1e6});
        if (q.z > 0.0) {
            // mezzo grado di diametro, ma non meno di un disco che si riconosca
            const double r = std::max(f * std::tan(0.26 * std::numbers::pi / 180.0), 3.0), sx = cam.cx() + f * q.x / q.z, sy = cam.cy() - f * q.y / q.z;
            const double t = std::cos(il_.luna_fase * std::numbers::pi / 180.0);   // 1 piena, −1 nuova: dove passa il terminatore
            const std::uint8_t c = il_.luna_eclissi ? static_cast<std::uint8_t>(blocco::ROSSI + 1) : static_cast<std::uint8_t>(blocco::SISTEMA + 15);
            for (int py = static_cast<int>(sy - r); py <= static_cast<int>(sy + r); ++py)
                for (int px = static_cast<int>(sx - r); px <= static_cast<int>(sx + r); ++px) {
                    const double dx = (px + 0.5 - sx) / r, dy = (py + 0.5 - sy) / r;
                    if (dx * dx + dy * dy > 1.0) continue;
                    if (dx > t * std::sqrt(std::max(1.0 - dy * dy, 0.0)) && t < 0.97) continue;
                    punto(px, py, c);
                }
        }
    }
}

void ResaTerreno::disegna_luci(Tela& tela, const Camera& cam, const std::vector<LucePunto>& luci) const {
    const Rettangolo& vv = cam.vista();
    const int W = tela.larghezza();
    const double f = cam.focale();
    for (const auto& l : luci) {
        const V3 q = cam.in_camera({l.x, l.y, l.z});
        if (q.z <= VICINO || q.z > il_.visibilita * 2.0) continue;   // una luce si vede ben oltre la foschia che copre il terreno
        const int px = static_cast<int>(cam.cx() + f * q.x / q.z), py = static_cast<int>(cam.cy() - f * q.y / q.z), lato = l.lato > 0 ? l.lato : q.z < 1500.0 ? 2 : 1;
        const float iw = static_cast<float>(1.0 / q.z);
        for (int y = py; y < py + lato; ++y)
            for (int x = px; x < px + lato; ++x) {
                if (x < vv.x || y < vv.y || x >= vv.x + vv.w || y >= vv.y + vv.h) continue;
                if (zbuf_[static_cast<std::size_t>(y) * W + x] > iw * 1.002f) continue;   // lo copre un rilievo davanti
                tela.riga(y)[x] = l.colore;
            }
    }
}

void ResaTerreno::disegna_oltre(Tela& tela, const Camera& cam, const Rettangolo& v) const {
    // Oltre la griglia: un piano di campi alla quota dell'ultimo giro di celle, con la stessa luce e la stessa foschia, così l'orizzonte non finisce nel
    // vuoto. È lo stesso suolo di Terreno::quota. Solo dove il terreno non ha scritto niente e la foschia non ha già coperto tutto: altrove l'immagine non cambia.
    const double h = cam.pos().z - pre_->quota_bordo;
    if (h <= 1.0) return;
    const std::uint8_t caldo = il_.termico ? ResaTermica::indice(il_.termico->suolo[0]) : 0;
    const double f = cam.focale();
    const int W = tela.larghezza();
    const double lv = std::clamp(il_.ambiente + il_.diffusa * std::max(0.0, il_.sole.z), 0.0, 30.999);
    const int livello = static_cast<int>(lv);
    const V3 &av = cam.avanti(), &de = cam.destra(), &us = cam.su();
    for (int py = v.y; py < v.y + v.h; ++py) {
        std::uint8_t* riga = tela.riga(py);
        const float* zr = zbuf_.data() + static_cast<std::size_t>(py) * W;
        const int* bayer = BAYER4[py & 3];
        const double sv = (cam.cy() - (py + 0.5)) / f;
        for (int px = v.x; px < v.x + v.w; ++px) {
            if (zr[px] != 0.0f) continue;
            const double su = (px + 0.5 - cam.cx()) / f;
            const double dz = av.z + de.z * su + us.z * sv;
            if (dz >= 0.0) continue;
            const double t = h / -dz, dist = t * std::sqrt(1.0 + su * su + sv * sv);
            if (il_.termico) {
                riga[px] = caldo;
                continue;
            }
            const double nf = dist / il_.visibilita * 15.0;
            if (nf >= 15.0) continue;
            const int soglia = bayer[px & 3];
            const double wx = cam.pos().x + t * (av.x + de.x * su + us.x * sv), wy = cam.pos().y + t * (av.y + de.y * su + us.y * sv);
            const auto base = static_cast<std::uint8_t>(colore_suolo(static_cast<std::uint8_t>(Suolo::campi), wx, wy));
            int kf = static_cast<int>(nf);
            if (soglia < (nf - kf) * 16) ++kf;
            riga[px] = nebbia_(kf, luce_(livello + (soglia < (lv - livello) * 16 ? 1 : 0), base));
        }
    }
}

void ResaTerreno::rasterizza(Tela& tela, const Camera& cam, const Vertice* v, Banda& b_) const {
    // proiezione e attributi divisi per w (correzione prospettica)
    struct S { double sx, sy, iw, l, d, x, y; } s[3];
    const double f = cam.focale();
    for (int i = 0; i < 3; ++i) {
        const double iw = 1.0 / v[i].z;
        s[i] = {cam.cx() + f * v[i].x * iw, cam.cy() - f * v[i].y * iw, iw,
                v[i].luce * iw, v[i].dist * iw, v[i].wx * iw, v[i].wy * iw};
    }
    const S &a = s[0], &b = s[1], &c = s[2];
    const double area = (b.sx - a.sx) * (c.sy - a.sy) - (c.sx - a.sx) * (b.sy - a.sy);
    if (std::abs(area) < 1e-9) return;
    const Rettangolo& vv = b_.r;
    const int sinistra = static_cast<int>(std::floor(std::min({a.sx, b.sx, c.sx}))), alto = static_cast<int>(std::floor(std::min({a.sy, b.sy, c.sy})));
    const int x0 = std::max(sinistra, vv.x);
    const int x1 = std::min(static_cast<int>(std::ceil(std::max({a.sx, b.sx, c.sx}))), vv.x + vv.w);
    const int y0 = std::max(alto, vv.y);
    const int y1 = std::min(static_cast<int>(std::ceil(std::max({a.sy, b.sy, c.sy}))), vv.y + vv.h);
    if (x0 >= x1 || y0 >= y1) return;
    // un triangolo a cavallo di più riquadri della stessa fascia si conta una volta sola
    if ((sinistra >= vv.x || vv.x == b_.fascia.x) && (alto >= vv.y || vv.y == b_.fascia.y)) ++b_.triangoli;
    // i pesi si sommano punto dopo punto dal bordo della fascia, non da quello del riquadro: così gli arrotondamenti non dipendono da come è divisa
    const int inizio = std::max(sinistra, b_.fascia.x);
    // coordinate baricentriche lineari nello schermo: l = A x + B y + C
    const double k = 1.0 / area;
    const double A0 = (b.sy - c.sy) * k, B0 = (c.sx - b.sx) * k, C0 = (b.sx * c.sy - c.sx * b.sy) * k;
    const double A1 = (c.sy - a.sy) * k, B1 = (a.sx - c.sx) * k, C1 = (c.sx * a.sy - a.sx * c.sy) * k;
    const int W = tela.larghezza();
    const double gx0 = t_.x(0), gy0 = t_.y(0), lato = t_.lato();
    const int nc = t_.colonne(), nr = t_.righe();
    for (int py = y0; py < y1; ++py) {
        const double pcy = py + 0.5;
        double l0 = A0 * (inizio + 0.5) + B0 * pcy + C0, l1 = A1 * (inizio + 0.5) + B1 * pcy + C1;
        for (int px = inizio; px < x0; ++px) l0 += A0, l1 += A1;
        std::uint8_t* riga = tela.riga(py);
        float* zr = zbuf_.data() + static_cast<std::size_t>(py) * W;
        const int* bayer = BAYER4[py & 3];
        for (int px = x0; px < x1; ++px, l0 += A0, l1 += A1) {
            const double l2 = 1.0 - l0 - l1;
            if (l0 < -1e-9 || l1 < -1e-9 || l2 < -1e-9) continue;
            const double iw = l0 * a.iw + l1 * b.iw + l2 * c.iw;
            if (iw <= zr[px]) continue;
            zr[px] = static_cast<float>(iw);
            const double w = 1.0 / iw;
            const double luce = (l0 * a.l + l1 * b.l + l2 * c.l) * w;
            const double dist = (l0 * a.d + l1 * b.d + l2 * c.d) * w;
            const double wx = (l0 * a.x + l1 * b.x + l2 * c.x) * w;
            const double wy = (l0 * a.y + l1 * b.y + l2 * c.y) * w;
            const int soglia = bayer[px & 3];
            // la classe del suolo per pixel, con uno scarto di mezza cella a macchie di 20 m: bordi irregolari
            // invece dei quadrati della griglia
            const std::int64_t h = hash(cella(wx, 20.0), cella(wy, 20.0), 7);
            const double jx = (static_cast<double>(h & 255) / 255.0 - 0.5) * 0.9;
            const double jy = (static_cast<double>((h >> 8) & 255) / 255.0 - 0.5) * 0.9;
            const int cc = std::clamp(static_cast<int>(std::lround((wx - gx0) / lato + jx)), 0, nc - 1);
            const int cr = std::clamp(static_cast<int>(std::lround((gy0 - wy) / lato + jy)), 0, nr - 1);
            if (il_.termico) {
                // la temperatura al posto del colore: un po' di grana dei campi, e l'aria in mezzo
                const double tau = std::exp(-il_.termico->beta_m * dist);
                const double gradi = il_.termico->suolo[static_cast<std::size_t>(t_.suolo_cella(cc, cr))] + (static_cast<double>((h >> 16) & 255) / 255.0 - 0.5) * 1.5;
                riga[px] = ResaTermica::indice(tau * gradi + (1.0 - tau) * il_.termico->aria);
                continue;
            }
            const auto base = static_cast<std::uint8_t>(colore_suolo(static_cast<std::uint8_t>(t_.suolo_cella(cc, cr)), wx, wy));
            const double lv = std::clamp(luce, 0.0, 30.999);
            int liv = static_cast<int>(lv);
            if (soglia < (lv - liv) * 16) ++liv;
            const double nf = std::clamp(dist / il_.visibilita * 15.0, 0.0, 14.999);
            int kf = static_cast<int>(nf);
            if (soglia < (nf - kf) * 16) ++kf;
            riga[px] = nebbia_(kf, luce_(liv, base));
        }
    }
}

void ResaTerreno::triangolo(Tela& tela, const Camera& cam, const Vertice& a, const Vertice& b, const Vertice& c,
                            Banda& banda) const {
    const bool ia = a.z >= VICINO, ib = b.z >= VICINO, ic = c.z >= VICINO;
    if (ia && ib && ic) {
        const Vertice v[3] = {a, b, c};
        rasterizza(tela, cam, v, banda);
        return;
    }
    if (!ia && !ib && !ic) return;
    // Sutherland-Hodgman sul piano vicino, nello spazio della camera (dove l'interpolazione è lineare)
    const Vertice in[3] = {a, b, c};
    Vertice out[4];
    int n = 0;
    for (int i = 0; i < 3; ++i) {
        const Vertice& p = in[i];
        const Vertice& q = in[(i + 1) % 3];
        const bool pi = p.z >= VICINO, qi = q.z >= VICINO;
        if (pi) out[n++] = p;
        if (pi != qi) {
            const double t = (VICINO - p.z) / (q.z - p.z);
            auto l = [t](double u, double v) { return u + (v - u) * t; };
            out[n++] = {l(p.x, q.x), l(p.y, q.y), VICINO, l(p.luce, q.luce), l(p.dist, q.dist), l(p.wx, q.wx), l(p.wy, q.wy)};
        }
    }
    for (int i = 1; i + 1 < n; ++i) {
        const Vertice v[3] = {out[0], out[i], out[i + 1]};
        rasterizza(tela, cam, v, banda);
    }
}

void ResaTerreno::disegna(Tela& tela, const Camera& cam, const Illuminazione& il) {
    il_ = il;
    // la sorgente si è spostata di più di un quarto di grado: le ombre del rilievo si ricalcolano quando servono
    if (il_.ombre_rilievo && (ombra_.empty() || norma(il_.sole - ombra_luce_) > 0.0045)) {
        ombra_luce_ = il_.sole;
        if (ombra_.empty()) ombra_.assign(static_cast<std::size_t>(t_.colonne()) * t_.righe(), 0);
        if (++ombra_giro_ > 127) {
            std::fill(ombra_.begin(), ombra_.end(), std::uint8_t{0});
            ombra_giro_ = 1;
        }
    }
    if (!il_.nubi.empty()) {
        // la cache del rilievo delle nubi: si crea e si svuota qui, prima che le fasce la usino insieme
        if (!cache_nubi_) cache_nubi_ = std::make_shared<CacheNubi>();
        else if (cache_nubi_->tessere.size() > 6000) cache_nubi_->tessere.clear();
    }
    const Rettangolo& vv = cam.vista();
    zbuf_.resize(static_cast<std::size_t>(tela.larghezza()) * tela.altezza());
    for (int y = vv.y; y < vv.y + vv.h; ++y)
        std::fill_n(zbuf_.begin() + static_cast<std::ptrdiff_t>(y) * tela.larghezza() + vv.x, vv.w, 0.0f);
    // fasce orizzontali in parallelo: righe disgiunte della tela e dello z-buffer, ognuna col suo frustum
    const int n = std::clamp(std::max(vv.w, vv.h) / 24, 1, std::clamp(static_cast<int>(std::thread::hardware_concurrency()), 1, fasce_massime));
    // con l'aereo inclinato oltre 45° il terreno attraversa la vista in verticale: fasce verticali, così ognuna
    // vede una parte del terreno e non tutto
    const bool verticali = std::abs(cam.destra().z) > std::abs(cam.su().z);
    // Il terreno lontano sta tutto nelle due o tre fasce dell'orizzonte: da sole duravano quanto tutto il disegno. Dalla 1.8.0 ogni fascia è divisa
    // per il lungo in riquadri da 160 punti, e i vertici si calcolano una volta per tutti. I pixel sono gli stessi, uno per uno
    const int m = std::clamp((verticali ? vv.h : vv.w) / 160, 1, riquadri_massimi);
    std::vector<Banda> fasce(static_cast<std::size_t>(n) * m);
    for (int i = 0; i < n; ++i) {
        const int x0 = vv.x + vv.w * i / n, x1 = vv.x + vv.w * (i + 1) / n, y0 = vv.y + vv.h * i / n, y1 = vv.y + vv.h * (i + 1) / n;
        const Rettangolo fascia = verticali ? Rettangolo{x0, vv.y, x1 - x0, vv.h} : Rettangolo{vv.x, y0, vv.w, y1 - y0};
        for (int k = 0; k < m; ++k) {
            const int da = (verticali ? vv.h : vv.w) * k / m, a = (verticali ? vv.h : vv.w) * (k + 1) / m;
            Banda& b = fasce[static_cast<std::size_t>(i) * m + k];
            b.fascia = fascia;
            b.r = verticali ? Rettangolo{x0, vv.y + da, x1 - x0, a - da} : Rettangolo{vv.x + da, y0, a - da, y1 - y0};
        }
    }
    static thread_local Rete memoria;   // resta fra un disegno e l'altro: niente da allocare di nuovo
    Rete& rete = memoria;
    prepara_rete(cam, rete);
    squadra_disegno().esegui(n * m, [&](int i) { disegna_banda(tela, cam, fasce[static_cast<std::size_t>(i)], rete); });
    squadra_disegno().esegui(n, [&](int i) {
        const Rettangolo& r = fasce[static_cast<std::size_t>(i) * m].fascia;
        disegna_oltre(tela, cam, r);
        if (il_.pioggia_mm) disegna_pioggia(tela, cam, r);
        if (!il_.torri.empty()) disegna_torri(tela, cam, r);
        if (!il_.nubi.empty()) disegna_nubi(tela, cam, r);
    });
    if (!il_.termico && (il_.stelle || il_.luna_su || il_.sole_disco)) disegna_astri(tela, cam);
    stat_ = {};
    for (const auto& b : fasce) {
        stat_.blocchi = std::max(stat_.blocchi, b.blocchi);
        stat_.triangoli += b.triangoli;
    }
}

void ResaTerreno::prepara_rete(const Camera& cam, Rete& rete) const {
    const double f = cam.focale();
    const Rettangolo& vv = cam.vista();
    // i quattro piani della vista per l'origine della camera, con 2 pixel di margine
    const double xs = (vv.x - 2.0 - cam.cx()) / f, xd = (vv.x + vv.w + 2.0 - cam.cx()) / f;
    const double ya = (cam.cy() - vv.y + 2.0) / f, yb = (cam.cy() - vv.y - vv.h - 2.0) / f;
    const double lontano = std::min(il_.visibilita * 1.05, 90000.0);
    const V3 cp = cam.pos();
    const int nc = t_.colonne(), nr = t_.righe();
    const double lato = t_.lato();

    auto vertice = [&](int c, int r, double abbassa) {
        const std::size_t i = static_cast<std::size_t>(r) * nc + c;
        const V3 p{t_.x(c), t_.y(r), t_.quota_cella(c, r) - abbassa};
        const V3 q = cam.in_camera(p);
        const auto& s = il_.sole;
        double diretta = il_.diffusa * std::max(0.0, pre_->nx[i] * s.x + pre_->ny[i] * s.y + pre_->nz[i] * s.z);
        if (il_.ombre_rilievo && diretta > 0.0 && in_ombra(c, r)) diretta = 0.0;
        // l'ombra delle nubi: il Sole passa dalla nube sopra questo punto
        if (diretta > 0.0 && s.z > 0.05)
            for (const StratoNube& n : il_.nubi)
                if (n.base > p.z && n.copre(p.x + s.x / s.z * (n.base - p.z), p.y + s.y / s.z * (n.base - p.z))) diretta *= n.base >= 5500.0 ? 0.8 : 0.3;   // il cirro lascia passare quasi tutto
        double luce = il_.ambiente + diretta;
        if (!il_.dinamiche.empty()) luce = std::min(luce + piu_luce(p.x, p.y, p.z), 30.9);
        return Vertice{q.x, q.y, q.z, luce, norma(p - cp), p.x, p.y};
    };

    // solo i blocchi che la foschia lascia vedere: su tutto il teatro passarli uno per uno costa più del disegno. Sono gli stessi che lo scarto qui sotto farebbe passare
    const auto blocco_di = [&](double celle, int n) { return std::clamp(static_cast<int>(std::floor(celle)) / BLOCCO * BLOCCO, 0, std::max(n - 2, 0) / BLOCCO * BLOCCO); };
    const int r_da = blocco_di((t_.y(0) - (cp.y + lontano)) / lato - 1.0, nr), r_a = blocco_di((t_.y(0) - (cp.y - lontano)) / lato + 1.0, nr);
    const int c_da = blocco_di((cp.x - lontano - t_.x(0)) / lato - 1.0, nc), c_a = blocco_di((cp.x + lontano - t_.x(0)) / lato + 1.0, nc);
    rete.usati = (r_a - r_da) / BLOCCO + 1;
    if (rete.lotti.size() < static_cast<std::size_t>(rete.usati)) rete.lotti.resize(static_cast<std::size_t>(rete.usati));
    squadra_disegno().esegui(rete.usati, [&](int quale) {
        Rete::Lotto& lotto = rete.lotti[static_cast<std::size_t>(quale)];
        lotto.blocchi.clear();
        lotto.vertici.clear();
        lotto.punti.clear();
        const int r0 = r_da + quale * BLOCCO;
        if (r0 >= nr - 1) return;
        const int r1 = std::min(r0 + BLOCCO, nr - 1);
        std::vector<int> col, rig;
        for (int c0 = c_da; c0 <= c_a && c0 < nc - 1; c0 += BLOCCO) {
            const int c1 = std::min(c0 + BLOCCO, nc - 1);
            // scatola del blocco, e scarto fuori dalla vista. Fuori da un piano della vista vuol dire fuori anche dallo stesso piano di ogni fascia solo
            // davanti all'occhio: un blocco a cavallo dell'occhio lo giudica ogni fascia da sé
            const auto& [zmin, zmax] = pre_->scatole[static_cast<std::size_t>(r0 / BLOCCO) * pre_->blocchi_c + c0 / BLOCCO];
            const double xa = t_.x(c0), xb = t_.x(c1), y_a = t_.y(r1), y_b = t_.y(r0);
            Rete::Blocco b;
            int dentro_vicino = 0, davanti = 0, fuori[4] = {0, 0, 0, 0};
            for (int k = 0; k < 8; ++k) {
                const V3 q = b.spigoli[k] = cam.in_camera({k & 1 ? xb : xa, k & 2 ? y_b : y_a, k & 4 ? zmax : zmin});
                dentro_vicino += q.z >= VICINO;
                davanti += q.z > 0.0;
                fuori[0] += q.x > q.z * xd;
                fuori[1] += q.x < q.z * xs;
                fuori[2] += q.y > q.z * ya;
                fuori[3] += q.y < q.z * yb;
            }
            if (!dentro_vicino || (davanti == 8 && (fuori[0] == 8 || fuori[1] == 8 || fuori[2] == 8 || fuori[3] == 8))) continue;
            const double dx = std::max({xa - cp.x, 0.0, cp.x - xb}), dy = std::max({y_a - cp.y, 0.0, cp.y - y_b});
            const double dz = std::max({zmin - cp.z, 0.0, cp.z - zmax});
            const double d = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
            if (d > lontano) continue;
            int s = 1;
            while (s < PASSO_MASSIMO && f * lato * (2 * s) / d <= pixel_per_cella) s *= 2;

            col.clear();
            rig.clear();
            for (int c = c0; c < c1; c += s) col.push_back(c);
            col.push_back(c1);
            for (int r = r0; r < r1; r += s) rig.push_back(r);
            rig.push_back(r1);
            b.nx = static_cast<int>(col.size()), b.ny = static_cast<int>(rig.size());
            b.da = lotto.vertici.size();
            for (int j = 0; j < b.ny; ++j)
                for (int i = 0; i < b.nx; ++i) lotto.vertici.push_back(vertice(col[static_cast<std::size_t>(i)], rig[static_cast<std::size_t>(j)], 0.0));
            // gonne lungo i quattro bordi: coprono le crepe verso i blocchi con un altro passo
            const double gonna = lato * s * 0.6 + 10.0;
            for (const int r : {rig.front(), rig.back()})
                for (const int c : col) lotto.vertici.push_back(vertice(c, r, gonna));
            for (const int c : {col.front(), col.back()})
                for (const int r : rig) lotto.vertici.push_back(vertice(c, r, gonna));
            // dove cadono sullo schermo: gli stessi conti di rasterizza()
            b.davanti = true;
            double x_min = 1e9, x_max = -1e9, y_min = 1e9, y_max = -1e9;
            for (std::size_t i = b.da; i < lotto.vertici.size(); ++i) {
                const Vertice& v = lotto.vertici[i];
                if (v.z < VICINO) {
                    b.davanti = false;
                    lotto.punti.push_back({0.0, 0.0});
                    continue;
                }
                const double iw = 1.0 / v.z;
                const Rete::Punto p{cam.cx() + f * v.x * iw, cam.cy() - f * v.y * iw};
                lotto.punti.push_back(p);
                x_min = std::min(x_min, p.x), x_max = std::max(x_max, p.x), y_min = std::min(y_min, p.y), y_max = std::max(y_max, p.y);
            }
            const auto intero = [](double q) { return static_cast<int>(std::clamp(q, -1e6, 1e6)); };
            b.x0 = intero(std::floor(x_min)), b.x1 = intero(std::ceil(x_max)), b.y0 = intero(std::floor(y_min)), b.y1 = intero(std::ceil(y_max));
            lotto.blocchi.push_back(b);
        }
    });
}

void ResaTerreno::disegna_banda(Tela& tela, const Camera& cam, Banda& banda, const Rete& rete) const {
    const double f = cam.focale();
    // i quattro piani della fascia per l'origine della camera, con 2 pixel di margine
    const Rettangolo &fa = banda.fascia, &q = banda.r;
    const double xs = (fa.x - 2.0 - cam.cx()) / f, xd = (fa.x + fa.w + 2.0 - cam.cx()) / f;
    const double ya = (cam.cy() - fa.y + 2.0) / f, yb = (cam.cy() - fa.y - fa.h - 2.0) / f;
    const double qx0 = q.x, qx1 = q.x + q.w, qy0 = q.y, qy1 = q.y + q.h;
    for (int l = 0; l < rete.usati; ++l) {
        const Rete::Lotto& lotto = rete.lotti[static_cast<std::size_t>(l)];
        for (const Rete::Blocco& b : lotto.blocchi) {
            // scarto fuori dalla fascia (un blocco tutto oltre un piano è fuori), poi, per i blocchi tutti davanti, fuori dal riquadro
            int fuori[4] = {0, 0, 0, 0};
            for (const V3& p : b.spigoli) {
                fuori[0] += p.x > p.z * xd;
                fuori[1] += p.x < p.z * xs;
                fuori[2] += p.y > p.z * ya;
                fuori[3] += p.y < p.z * yb;
            }
            if (fuori[0] == 8 || fuori[1] == 8 || fuori[2] == 8 || fuori[3] == 8) continue;
            ++banda.blocchi;
            if (b.davanti && (b.x1 <= q.x || b.x0 >= q.x + q.w || b.y1 <= q.y || b.y0 >= q.y + q.h)) continue;
            const Vertice* v = lotto.vertici.data() + b.da;
            const Rete::Punto* p = lotto.punti.data() + b.da;
            const int nx = b.nx, ny = b.ny;
            // quattro vertici che cadono tutti fuori dal riquadro, dalla stessa parte: niente da disegnare
            const auto lontani = [&](int i, int j, int k, int m) {
                if (!b.davanti) return false;
                const Rete::Punto &a = p[i], &e = p[j], &g = p[k], &h = p[m];
                return (a.x < qx0 && e.x < qx0 && g.x < qx0 && h.x < qx0) || (a.x > qx1 && e.x > qx1 && g.x > qx1 && h.x > qx1) ||
                       (a.y < qy0 && e.y < qy0 && g.y < qy0 && h.y < qy0) || (a.y > qy1 && e.y > qy1 && g.y > qy1 && h.y > qy1);
            };
            for (int j = 0; j + 1 < ny; ++j)
                for (int i = 0; i + 1 < nx; ++i) {
                    const int no = j * nx + i, ne = no + 1, so = no + nx, se = so + 1;
                    if (lontani(no, ne, so, se)) continue;
                    triangolo(tela, cam, v[no], v[ne], v[se], banda);
                    triangolo(tela, cam, v[no], v[se], v[so], banda);
                }
            const auto bordo = [&](int primo, int passo, int m, int gonna) {
                for (int k = 0; k + 1 < m; ++k) {
                    const int a = primo + passo * k, e = a + passo, ga = gonna + k, ge = ga + 1;
                    if (lontani(a, e, ga, ge)) continue;
                    triangolo(tela, cam, v[a], v[e], v[ge], banda);
                    triangolo(tela, cam, v[a], v[ge], v[ga], banda);
                }
            };
            const int g = nx * ny;
            bordo(0, 1, nx, g);
            bordo((ny - 1) * nx, 1, nx, g + nx);
            bordo(0, nx, ny, g + 2 * nx);
            bordo(nx - 1, nx, ny, g + 2 * nx + ny);
        }
    }
    disegna_cielo(tela, cam, banda.r);
}

void ResaTerreno::disegna_istanze(Tela& tela, const Camera& cam, const std::vector<Istanza>& istanze, double tempo) {
    triangoli_.clear();
    // i triangoli di ogni istanza: più blocchi di istanze che thread (dalla 1.8.0 quattro volte: le vicine costano molto più delle lontane), ognuno con
    // la sua lista, poi in fila nell'ordine di sempre (0.72.3)
    const int n = istanze.size() < 64 ? 1 : std::min(4 * std::clamp(static_cast<int>(std::thread::hardware_concurrency()), 1, fasce_massime), static_cast<int>(istanze.size() / 16));
    if (n == 1) {
        triangoli_istanze(cam, istanze, 0, istanze.size(), tempo, triangoli_);
    } else {
        std::vector<std::vector<TriangoloSchermo>> parti(static_cast<std::size_t>(n));
        const auto blocco = [&](int i) { return istanze.size() * static_cast<std::size_t>(i) / static_cast<std::size_t>(n); };
        squadra_disegno().esegui(n, [&](int i) { triangoli_istanze(cam, istanze, blocco(i), blocco(i + 1), tempo, parti[static_cast<std::size_t>(i)]); });
        for (const auto& q : parti) triangoli_.insert(triangoli_.end(), q.begin(), q.end());
    }
    rasterizza_triangoli(tela, cam.vista());
}

void ResaTerreno::triangoli_istanze(const Camera& cam, const std::vector<Istanza>& istanze, std::size_t da, std::size_t fino, double tempo, std::vector<TriangoloSchermo>& fuori) const {
    // facce piatte come la tavola del Prizrak: luce per faccia verso la camera (le facce valgono dai due lati),
    // un lampo speculare sulle facce allineate al Sole, foschia per la distanza della faccia
    constexpr double G = std::numbers::pi / 180.0;
    const Rettangolo& vv = cam.vista();
    const double f = cam.focale();
    const V3 cp = cam.pos();
    std::vector<V3> mondo, loc;
    std::vector<char> ruotato;
    std::vector<std::array<int, 2>> nascoste;
    for (std::size_t q = da; q < fino; ++q) {
        const Istanza& ist0 = istanze[q];
        const Istanza ist = posata(ist0, cam);
        const Modello& m = *ist.modello;
        const V3 centro{ist.x, ist.y, ist.z};
        const double dist_c = norma(centro - cp);
        if (dist_c - m.raggio > il_.visibilita) continue;
        const V3 qc = cam.in_camera(centro);
        if (qc.z < -m.raggio) continue;
        if (std::abs(qc.x) - m.raggio > qc.z * (vv.w / 2.0 + 2.0) / f + m.raggio) continue;
        // vertici: prima le parti mobili attorno ai loro perni, poi la prua, poi la posizione
        const std::size_t nv = m.vertici.size() / 3;
        mondo.resize(nv);
        loc.resize(nv);
        for (std::size_t i = 0; i < nv; ++i) loc[i] = {m.vertici[3 * i], m.vertici[3 * i + 1], m.vertici[3 * i + 2]};
        ruotato.assign(nv, 0);
        nascoste.clear();
        for (std::size_t k = 0; k < m.parti.size(); ++k) {
            const auto& pt = m.parti[k];
            double ang = pt.giri_min > 0 ? std::fmod((ist.relitto ? 0.0 : tempo * pt.giri_min * 6.0) + ist.x * 0.01, 360.0)
                                         : (k < ist.angoli.size() ? ist.angoli[k] : 0.0);
            if (pt.nascosta && ang == 0.0) nascoste.push_back({pt.prima, pt.ultima});
            ang *= G;
            V3 a{pt.asse[0], pt.asse[1], pt.asse[2]};
            a = a * (1.0 / std::max(norma(a), 1e-9));
            const V3 o{pt.perno[0], pt.perno[1], pt.perno[2]};
            const double c = std::cos(ang), s = std::sin(ang);
            const double corsa = k < ist.corse.size() ? ist.corse[k] : 0.0;
            for (int fi = pt.prima; fi <= pt.ultima; ++fi)
                for (const int vi : m.facce[static_cast<std::size_t>(fi)]) {
                    auto& r = ruotato[static_cast<std::size_t>(vi)];
                    if (r) continue;
                    r = 1;
                    const V3 v = loc[static_cast<std::size_t>(vi)] - o;   // Rodrigues
                    loc[static_cast<std::size_t>(vi)] = o + v * c + vettoriale(a, v) * s + a * (punto(a, v) * (1 - c));
                    loc[static_cast<std::size_t>(vi)].z += corsa;
                }
        }
        // assi del modello nel mondo: prua, poi beccheggio, poi rollio (come la Camera)
        const double p = ist.prua * G, bc = ist.beccheggio * G, rl = ist.rollio * G;
        const V3 avanti{std::sin(p) * std::cos(bc), std::cos(p) * std::cos(bc), std::sin(bc)};
        const V3 destra0{std::cos(p), -std::sin(p), 0.0};
        const V3 su0 = vettoriale(destra0, avanti);
        const V3 destra = destra0 * std::cos(rl) - su0 * std::sin(rl), su = su0 * std::cos(rl) + destra0 * std::sin(rl);
        if (ist.relitto)   // il relitto: alto la metà e piegato su un fianco
            for (auto& v : loc) {
                v.z *= ist.resta;
                v.z += 0.12 * ist.resta / 0.45 * v.y;
            }
        for (std::size_t i = 0; i < nv; ++i) mondo[i] = centro + avanti * loc[i].x + destra * loc[i].y + su * loc[i].z;

        for (std::size_t fi = 0; fi < m.facce.size(); ++fi) {
            if (!nascoste.empty() && std::any_of(nascoste.begin(), nascoste.end(), [&](const std::array<int, 2>& n) { return static_cast<int>(fi) >= n[0] && static_cast<int>(fi) <= n[1]; })) continue;
            const auto& fc = m.facce[fi];
            const auto& mat = m.materiali[static_cast<std::size_t>(m.materiale_faccia[fi])];
            const V3 a = mondo[static_cast<std::size_t>(fc[0])], b = mondo[static_cast<std::size_t>(fc[1])],
                     c = mondo[static_cast<std::size_t>(fc[2])];
            V3 n = vettoriale(b - a, c - a);
            const double nn = norma(n);
            if (nn < 1e-12) continue;
            n = n * (1.0 / nn);
            V3 bar{0, 0, 0};
            for (const int vi : fc) bar = bar + mondo[static_cast<std::size_t>(vi)];
            bar = bar * (1.0 / static_cast<double>(fc.size()));
            V3 verso = cp - bar;
            const double dist = norma(verso);
            verso = verso * (1.0 / std::max(dist, 1e-9));
            if (m.chiuso && punto(n, verso) > 0) continue;   // le coordinate del modello sono speculari a quelle del mondo: chi è di spalle ha la normale verso la camera
            if (punto(n, verso) < 0) n = n * -1.0;
            std::uint8_t colore = mat.indice;
            if (il_.termico) {
                const double dietro = std::clamp(0.5 - punto(bar - centro, avanti) / std::max<double>(m.raggio, 1.0), 0.0, 1.0);
                const double tau = std::exp(-il_.termico->beta_m * dist);
                colore = ResaTermica::indice(tau * (ist.temperatura + ist.caldo * (0.3 + 0.7 * dietro)) + (1.0 - tau) * il_.termico->aria);
            } else if (!mat.fisso) {
                double lv = il_.ambiente + il_.diffusa * std::max(0.0, punto(n, il_.sole));
                V3 h = il_.sole + verso;
                h = h * (1.0 / std::max(norma(h), 1e-9));
                if (punto(n, h) > 0.985) lv += il_.stelle ? 1.0 : 5.0;   // il riflesso della Luna è poca cosa
                if (!il_.dinamiche.empty()) lv += piu_luce(bar.x, bar.y, bar.z);
                if (ist.relitto) lv *= 0.35;   // bruciato
                lv *= ist.luce;
                colore = luce_(std::clamp(static_cast<int>(std::lround(lv)), 0, 31), colore);
            }
            if (!il_.termico) colore = nebbia_(std::clamp(static_cast<int>(dist / il_.visibilita * 15.0), 0, 15), colore);
            // ventaglio di triangoli, ritagliati sul piano vicino, nello z-buffer
            for (std::size_t k = 1; k + 1 < fc.size(); ++k) {
                V3 tri[3] = {cam.in_camera(a), cam.in_camera(mondo[static_cast<std::size_t>(fc[k])]),
                             cam.in_camera(mondo[static_cast<std::size_t>(fc[k + 1])])};
                V3 poli[4];
                int np = 0;
                for (int i = 0; i < 3; ++i) {
                    const V3& u = tri[i];
                    const V3& w = tri[(i + 1) % 3];
                    if (u.z >= 0.5) poli[np++] = u;
                    if ((u.z >= 0.5) != (w.z >= 0.5)) poli[np++] = u + (w - u) * ((0.5 - u.z) / (w.z - u.z));
                }
                for (int i = 1; i + 1 < np; ++i) {
                    const V3* q[3] = {&poli[0], &poli[i], &poli[i + 1]};
                    double sx[3], sy[3], iw[3];
                    for (int j = 0; j < 3; ++j) {
                        iw[j] = 1.0 / q[j]->z;
                        sx[j] = cam.cx() + f * q[j]->x * iw[j];
                        sy[j] = cam.cy() - f * q[j]->y * iw[j];
                    }
                    const double area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]);
                    if (std::abs(area) < 1e-9) continue;
                    const int x0 = std::max(static_cast<int>(std::floor(std::min({sx[0], sx[1], sx[2]}))), vv.x);
                    const int x1 = std::min(static_cast<int>(std::ceil(std::max({sx[0], sx[1], sx[2]}))), vv.x + vv.w);
                    const int y0 = std::max(static_cast<int>(std::floor(std::min({sy[0], sy[1], sy[2]}))), vv.y);
                    const int y1 = std::min(static_cast<int>(std::ceil(std::max({sy[0], sy[1], sy[2]}))), vv.y + vv.h);
                    if (x0 >= x1 || y0 >= y1) continue;
                    TriangoloSchermo tr;
                    for (int j = 0; j < 3; ++j) tr.sx[j] = sx[j], tr.sy[j] = sy[j], tr.iw[j] = iw[j];
                    tr.kk = 1.0 / area;
                    tr.x0 = x0, tr.x1 = x1, tr.y0 = y0, tr.y1 = y1;
                    tr.colore = colore;
                    fuori.push_back(tr);
                }
            }
        }
    }
}

void ResaTerreno::rasterizza_triangoli(Tela& tela, const Rettangolo& vv) {
    const int W = tela.larghezza();
    const auto fascia = [&](int ya, int yb) {
        for (const TriangoloSchermo& tr : triangoli_) {
            const int y0 = std::max(tr.y0, ya), y1 = std::min(tr.y1, yb);
            const double* sx = tr.sx;
            const double* sy = tr.sy;
            const double* iw = tr.iw;
            const double kk = tr.kk;
            for (int py = y0; py < y1; ++py) {
                std::uint8_t* riga = tela.riga(py);
                float* zr = zbuf_.data() + static_cast<std::size_t>(py) * W;
                for (int px = tr.x0; px < tr.x1; ++px) {
                    const double cx = px + 0.5, cy = py + 0.5;
                    const double l0 = ((sx[1] - cx) * (sy[2] - cy) - (sx[2] - cx) * (sy[1] - cy)) * kk;
                    const double l1 = ((sx[2] - cx) * (sy[0] - cy) - (sx[0] - cx) * (sy[2] - cy)) * kk;
                    const double l2 = 1.0 - l0 - l1;
                    if (l0 < -1e-9 || l1 < -1e-9 || l2 < -1e-9) continue;
                    const double z = l0 * iw[0] + l1 * iw[1] + l2 * iw[2];
                    if (z <= zr[px]) continue;
                    zr[px] = static_cast<float>(z);
                    riga[px] = tr.colore;
                }
            }
        }
    };
    // pochi triangoli: aprire i thread costerebbe più del lavoro. STIMA misurata a occhio
    // Dalla 1.8.0 fasce sottili, otto righe: le città lontane stanno tutte in poche righe attorno all'orizzonte
    const int n = triangoli_.size() < 400 ? 1 : std::clamp(vv.h / 8, 1, 4 * std::clamp(static_cast<int>(std::thread::hardware_concurrency()), 1, fasce_massime));
    if (n == 1) {
        fascia(vv.y, vv.y + vv.h);
        return;
    }
    squadra_disegno().esegui(n, [&](int i) { fascia(vv.y + vv.h * i / n, vv.y + vv.h * (i + 1) / n); });
}

void ResaTerreno::disegna_strade(Tela& tela, const Camera& cam, const std::vector<PezzoStrada>& pezzi, double temperatura) const {
    // A scansione, senza scrivere nello z-buffer: il suolo può stare poco sopra o sotto il nastro, come per le ombre
    static const std::uint8_t BASE[4] = {static_cast<std::uint8_t>(indice_rampa("grigio scuro", 11)), static_cast<std::uint8_t>(indice_rampa("grigio scuro", 12)),
                                         static_cast<std::uint8_t>(indice_rampa("grigio scuro", 13)), static_cast<std::uint8_t>(indice_rampa("sabbia", 4))};
    const Rettangolo& vv = cam.vista();
    const int W = tela.larghezza();
    const double f = cam.focale(), cxs = cam.cx(), cys = cam.cy();
    const double lv = il_.ambiente + il_.diffusa * std::max(0.0, il_.sole.z);
    const V3 cp = cam.pos();
    for (const PezzoStrada& z : pezzi) {
        V3 a{z.ax, z.ay, z.az}, b{z.bx, z.by, z.bz};
        const V3 qa = cam.in_camera(a), qb = cam.in_camera(b);
        constexpr double VICINO_S = 1.0;
        if (qa.z < VICINO_S && qb.z < VICINO_S) continue;
        if (qa.z < VICINO_S) a = a + (b - a) * ((VICINO_S - qa.z) / (qb.z - qa.z));
        else if (qb.z < VICINO_S) b = b + (a - b) * ((VICINO_S - qb.z) / (qa.z - qb.z));
        const double ux = b.x - a.x, uy = b.y - a.y, n = std::hypot(ux, uy);
        if (n < 0.5) continue;
        const double px = -uy / n * z.largo * 0.5, py = ux / n * z.largo * 0.5;
        const V3 ang[4] = {cam.in_camera({a.x + px, a.y + py, a.z}), cam.in_camera({b.x + px, b.y + py, b.z}), cam.in_camera({b.x - px, b.y - py, b.z}), cam.in_camera({a.x - px, a.y - py, a.z})};
        if (ang[0].z < 0.5 || ang[1].z < 0.5 || ang[2].z < 0.5 || ang[3].z < 0.5) continue;
        double sx[4], sy[4], iw[4];
        for (int i = 0; i < 4; ++i) {
            iw[i] = 1.0 / ang[i].z;
            sx[i] = cxs + f * ang[i].x * iw[i];
            sy[i] = cys - f * ang[i].y * iw[i];
        }
        const double xmin = std::min({sx[0], sx[1], sx[2], sx[3]}), xmax = std::max({sx[0], sx[1], sx[2], sx[3]});
        const double ymin = std::min({sy[0], sy[1], sy[2], sy[3]}), ymax = std::max({sy[0], sy[1], sy[2], sy[3]});
        if (xmax < vv.x || xmin > vv.x + vv.w || ymax < vv.y || ymin > vv.y + vv.h) continue;
        const V3 medio = (a + b) * 0.5;
        const double dist = norma(medio - cp);
        std::uint8_t colore;
        if (il_.termico) {
            const double tau = std::exp(-il_.termico->beta_m * dist);
            colore = ResaTermica::indice(tau * temperatura + (1.0 - tau) * il_.termico->aria);
        } else {
            colore = luce_(std::clamp(static_cast<int>(std::lround(lv)), 0, 31), BASE[z.genere & 3]);
            colore = nebbia_(std::clamp(static_cast<int>(dist / il_.visibilita * 15.0), 0, 15), colore);
        }
        const auto metti = [&](int x, int y, double invz) {
            if (x < vv.x || x >= vv.x + vv.w || y < vv.y || y >= vv.y + vv.h) return;
            const float zr = zbuf_[static_cast<std::size_t>(y) * W + x];
            if (zr == 0.0f || zr > invz * 1.02) return;
            tela.riga(y)[x] = colore;
        };
        // Sottile: una linea di un pixel, a tratteggio se è meno di mezzo pixel, per non pesare più di quanto copre
        const double larg_px = f * z.largo * 0.5 * (iw[0] + iw[1]) * 0.5;
        const double diag = std::max(xmax - xmin, ymax - ymin);
        if (larg_px < 1.2 || diag < 1.0) {
            const double x0 = 0.5 * (sx[0] + sx[3]), y0 = 0.5 * (sy[0] + sy[3]), x1 = 0.5 * (sx[1] + sx[2]), y1 = 0.5 * (sy[1] + sy[2]);
            const int passi = std::max(static_cast<int>(std::ceil(std::max(std::abs(x1 - x0), std::abs(y1 - y0)))), 1);
            const int salta = larg_px < 0.5 ? 2 : 1;
            for (int k = 0; k <= passi; k += salta) {
                const double t = static_cast<double>(k) / passi;
                metti(static_cast<int>(std::floor(x0 + (x1 - x0) * t)), static_cast<int>(std::floor(y0 + (y1 - y0) * t)), 0.5 * (iw[0] + iw[3]) * (1.0 - t) + 0.5 * (iw[1] + iw[2]) * t);
            }
            continue;
        }
        const int y0 = std::max(static_cast<int>(std::ceil(ymin - 0.5)), vv.y), y1 = std::min(static_cast<int>(std::ceil(ymax - 0.5)), vv.y + vv.h);
        for (int y = y0; y < y1; ++y) {
            const double cy = y + 0.5;
            double xa = 1e18, xb = -1e18, za = 0, zb = 0;
            for (int i = 0; i < 4; ++i) {
                const int j = (i + 1) & 3;
                if ((sy[i] <= cy) == (sy[j] <= cy)) continue;
                const double t = (cy - sy[i]) / (sy[j] - sy[i]);
                const double x = sx[i] + (sx[j] - sx[i]) * t, w = iw[i] + (iw[j] - iw[i]) * t;
                if (x < xa) xa = x, za = w;
                if (x > xb) xb = x, zb = w;
            }
            if (xb < xa) continue;
            const int xi0 = std::max(static_cast<int>(std::ceil(xa - 0.5)), vv.x), xi1 = std::min(static_cast<int>(std::ceil(xb - 0.5)), vv.x + vv.w);
            for (int x = xi0; x < xi1; ++x) metti(x, y, za + (zb - za) * ((x + 0.5 - xa) / std::max(xb - xa, 1e-6)));
        }
    }
}

void ResaTerreno::disegna_segni(Tela& tela, const Camera& cam, const std::vector<SegnoSuolo>& segni, double temperatura) const {
    const Rettangolo& vv = cam.vista();
    const int W = tela.larghezza();
    const double f = cam.focale(), cxs = cam.cx(), cys = cam.cy();
    const double lv = il_.ambiente + il_.diffusa * std::max(0.0, il_.sole.z);
    const V3 cp = cam.pos();
    constexpr int N = 12;
    for (const SegnoSuolo& g : segni) {
        const V3 c{g.x, g.y, g.z};
        const double dist = norma(c - cp);
        if (dist > il_.visibilita || f * g.raggio / std::max(dist, 1.0) < 0.5) continue;
        const V3 qc = cam.in_camera(c);
        if (qc.z < -g.raggio) continue;
        double sx[N], sy[N], iw[N];
        bool buono = true;
        double ymin = 1e18, ymax = -1e18, xmin = 1e18, xmax = -1e18;
        for (int i = 0; i < N; ++i) {
            const double a = i * 6.283185307179586 / N;
            const V3 q = cam.in_camera({c.x + g.raggio * std::sin(a), c.y + g.raggio * std::cos(a), c.z});
            if (q.z < 0.5) {
                buono = false;
                break;
            }
            iw[i] = 1.0 / q.z;
            sx[i] = cxs + f * q.x * iw[i];
            sy[i] = cys - f * q.y * iw[i];
            ymin = std::min(ymin, sy[i]), ymax = std::max(ymax, sy[i]), xmin = std::min(xmin, sx[i]), xmax = std::max(xmax, sx[i]);
        }
        if (!buono || xmax < vv.x || xmin > vv.x + vv.w || ymax < vv.y || ymin > vv.y + vv.h) continue;
        std::uint8_t colore = g.colore;
        if (il_.termico) {
            const double tau = std::exp(-il_.termico->beta_m * dist);
            colore = ResaTermica::indice(tau * temperatura + (1.0 - tau) * il_.termico->aria);
        } else {
            if (g.luce) colore = luce_(std::clamp(static_cast<int>(std::lround(lv)), 0, 31), colore);
            colore = nebbia_(std::clamp(static_cast<int>(dist / il_.visibilita * 15.0), 0, 15), colore);
        }
        const int y0 = std::max(static_cast<int>(std::ceil(ymin - 0.5)), vv.y), y1 = std::min(static_cast<int>(std::ceil(ymax - 0.5)), vv.y + vv.h);
        for (int y = y0; y < y1; ++y) {
            const double cy = y + 0.5;
            double xa = 1e18, xb = -1e18, za = 0, zb = 0;
            for (int i = 0; i < N; ++i) {
                const int j = (i + 1) % N;
                if ((sy[i] <= cy) == (sy[j] <= cy)) continue;
                const double t = (cy - sy[i]) / (sy[j] - sy[i]);
                const double x = sx[i] + (sx[j] - sx[i]) * t, w = iw[i] + (iw[j] - iw[i]) * t;
                if (x < xa) xa = x, za = w;
                if (x > xb) xb = x, zb = w;
            }
            if (xb < xa) continue;
            const int xi0 = std::max(static_cast<int>(std::ceil(xa - 0.5)), vv.x), xi1 = std::min(static_cast<int>(std::ceil(xb - 0.5)), vv.x + vv.w);
            std::uint8_t* riga = tela.riga(y);
            const float* zr = zbuf_.data() + static_cast<std::size_t>(y) * W;
            for (int x = xi0; x < xi1; ++x) {
                if (g.copre < 16 && BAYER4[y & 3][x & 3] >= g.copre) continue;
                const double invz = za + (zb - za) * ((x + 0.5 - xa) / std::max(xb - xa, 1e-6));
                if (zr[x] == 0.0f || zr[x] > invz * 1.02) continue;
                riga[x] = colore;
            }
        }
    }
}

void ResaTerreno::disegna_conche(Tela& tela, const Camera& cam, const std::vector<ConcaSuolo>& conche, std::uint8_t terra, double temperatura) const {
    // Il suolo disegnato è una maglia da 90 m: una buca non ci sta. Dove la maglia è quella (nello z-buffer, entro la solita tolleranza) ogni pixel segue il suo raggio fin dentro la conca,
    // la stessa parabola di Terreno::profilo, e prende luce e ombra da lì. Davanti al labbro, che è un modello vero, e a chi sta sopra, non si tocca niente
    const Rettangolo& vv = cam.vista();
    const int W = tela.larghezza();
    const double f = cam.focale();
    const V3 cp = cam.pos(), &av = cam.avanti(), &de = cam.destra(), &us = cam.su(), &so = il_.sole;
    for (const ConcaSuolo& q : conche) {
        const double R = q.diametro / 2.0, H = q.diametro / 4.0, L = q.diametro * 0.08, k = (H + L) / (R * R), r0 = R * std::sqrt(H / (H + L));
        const V3 c{q.x, q.y, q.z};
        const double dist = norma(c - cp);
        if (dist > il_.visibilita || f * r0 / std::max(dist, 1.0) < 0.4) continue;
        const double ox = cp.x - q.x, oy = cp.y - q.y, oz = cp.z - q.z - q.gx * ox - q.gy * oy;
        if (oz <= 0.05) continue;   // da sotto il piano la buca non si vede
        // la scatola sullo schermo
        double xmin = 1e18, xmax = -1e18, ymin = 1e18, ymax = -1e18;
        bool davanti = true;
        for (int i = 0; i < 12 && davanti; ++i) {
            const double a = i * 6.283185307179586 / 12.0, dx = 1.1 * r0 * std::sin(a), dy = 1.1 * r0 * std::cos(a);
            const V3 p = cam.in_camera({q.x + dx, q.y + dy, q.z + q.gx * dx + q.gy * dy});
            if (p.z < 0.5) {
                davanti = false;
                break;
            }
            const double sx = cam.cx() + f * p.x / p.z, sy = cam.cy() - f * p.y / p.z;
            xmin = std::min(xmin, sx), xmax = std::max(xmax, sx), ymin = std::min(ymin, sy), ymax = std::max(ymax, sy);
        }
        if (!davanti) {
            if (cam.in_camera(c).z < -2.0 * r0) continue;
            xmin = vv.x, xmax = vv.x + vv.w, ymin = vv.y, ymax = vv.y + vv.h;
        }
        const int x0 = std::max(static_cast<int>(std::floor(xmin)), vv.x), x1 = std::min(static_cast<int>(std::ceil(xmax)) + 1, vv.x + vv.w);
        const int y0 = std::max(static_cast<int>(std::floor(ymin)), vv.y), y1 = std::min(static_cast<int>(std::ceil(ymax)) + 1, vv.y + vv.h);
        if (x0 >= x1 || y0 >= y1) continue;
        // il Sole sul piano; l'ombra delle nubi e del rilievo vale per tutta la conca, come per la maglia attorno
        const double sz = so.z - q.gx * so.x - q.gy * so.y;
        double forza = il_.diffusa;
        if (il_.ombre_rilievo && in_ombra(q.c, q.r)) forza = 0.0;
        if (forza > 0.0 && so.z > 0.05)
            for (const StratoNube& n : il_.nubi)
                if (n.base > q.z && n.copre(q.x + so.x / so.z * (n.base - q.z), q.y + so.y / so.z * (n.base - q.z))) forza *= n.base >= 5500.0 ? 0.8 : 0.3;
        const double tau = il_.termico ? std::exp(-il_.termico->beta_m * dist) : 0.0;
        const auto caldo = il_.termico ? ResaTermica::indice(tau * temperatura + (1.0 - tau) * il_.termico->aria) : std::uint8_t{0};
        const int kf0 = std::clamp(static_cast<int>(dist / il_.visibilita * 15.0), 0, 15);
        for (int py = y0; py < y1; ++py) {
            std::uint8_t* riga = tela.riga(py);
            float* zr = zbuf_.data() + static_cast<std::size_t>(py) * W;
            const double sv = (cam.cy() - (py + 0.5)) / f;
            for (int px = x0; px < x1; ++px) {
                const double su = (px + 0.5 - cam.cx()) / f;
                const double dx = av.x + de.x * su + us.x * sv, dy = av.y + de.y * su + us.y * sv, dz = av.z + de.z * su + us.z * sv;
                const double dp = dz - q.gx * dx - q.gy * dy;
                if (dp >= -1e-6) continue;
                const double tp = -oz / dp, xp = ox + tp * dx, yp = oy + tp * dy;
                if (tp < 0.3 || xp * xp + yp * yp >= r0 * r0) continue;
                if (zr[px] == 0.0f || zr[px] > 1.02 / tp) continue;
                // dentro: dal piano in giù fino alla parabola. La radice più lontana è quella che la parete ferma
                const double a2 = k * (dx * dx + dy * dy), b2 = 2.0 * k * (ox * dx + oy * dy) - dp, c2 = k * (ox * ox + oy * oy) - H - oz;
                const double disc = std::max(b2 * b2 - 4.0 * a2 * c2, 0.0);
                const double t = a2 > 1e-12 ? (-b2 + std::sqrt(disc)) / (2.0 * a2) : -c2 / b2;
                const double X = ox + t * dx, Y = oy + t * dy;
                zr[px] = static_cast<float>(1.0 / std::max(t, 0.3));
                if (il_.termico) {
                    riga[px] = caldo;
                    continue;
                }
                const double nx = -(q.gx + 2.0 * k * X), ny = -(q.gy + 2.0 * k * Y), nn = 1.0 / std::sqrt(nx * nx + ny * ny + 1.0);
                double diretta = forza * std::max(0.0, (nx * so.x + ny * so.y + so.z) * nn);
                // la parete dalla parte del Sole fa ombra: il raggio verso il Sole riprende la parabola sotto il labbro
                if (diretta > 0.0) {
                    const double as = k * (so.x * so.x + so.y * so.y), bs = 2.0 * k * (X * so.x + Y * so.y) - sz;
                    if (as > 1e-12 && bs < 0.0) {
                        const double ts = -bs / as, Xs = X + ts * so.x, Ys = Y + ts * so.y;
                        if (Xs * Xs + Ys * Ys <= R * R) diretta = 0.0;
                    }
                }
                // il fondo è bruciato
                const double fondo = 1.0 - (X * X + Y * Y) / (r0 * r0);
                const double lv = std::clamp((il_.ambiente + diretta) * (1.0 - 0.45 * fondo), 0.0, 30.999);
                const int livello = static_cast<int>(lv), soglia = BAYER4[py & 3][px & 3];
                riga[px] = nebbia_(kf0, luce_(livello + (soglia < (lv - livello) * 16 ? 1 : 0), terra));
            }
        }
    }
}

void ResaTerreno::disegna_puntini(Tela& tela, const Camera& cam, const std::vector<PuntinoMondo>& puntini, double temperatura) {
    const Rettangolo& vv = cam.vista();
    const int W = tela.larghezza();
    const double f = cam.focale(), cxs = cam.cx(), cys = cam.cy();
    const double lv = il_.ambiente + il_.diffusa * std::max(0.0, il_.sole.z) * 0.8;
    const V3 cp = cam.pos();
    for (const PuntinoMondo& p : puntini) {
        const V3 c{p.x, p.y, p.z};
        const V3 q = cam.in_camera(c);
        if (q.z < 1.0) continue;
        const double iw = 1.0 / q.z;
        const double sx = cxs + f * q.x * iw, sy = cys - f * q.y * iw;
        const int largo = std::max(static_cast<int>(std::lround(f * p.largo * iw)), 1), alto = std::max(static_cast<int>(std::lround(f * p.alto * iw)), 1);
        const int x0 = std::max(static_cast<int>(sx) - largo / 2, vv.x), x1 = std::min(static_cast<int>(sx) - largo / 2 + largo, vv.x + vv.w);
        const int y1 = std::min(static_cast<int>(sy) + 1, vv.y + vv.h), y0 = std::max(y1 - alto, vv.y);
        if (x0 >= x1 || y0 >= y1) continue;
        const double dist = norma(c - cp);
        std::uint8_t colore = p.colore;
        if (il_.termico) {
            const double tau = std::exp(-il_.termico->beta_m * dist);
            colore = ResaTermica::indice(tau * temperatura + (1.0 - tau) * il_.termico->aria);
        } else {
            if (!p.fisso) colore = luce_(std::clamp(static_cast<int>(std::lround(lv)), 0, 31), colore);
            colore = nebbia_(std::clamp(static_cast<int>(dist / il_.visibilita * 15.0), 0, 15), colore);
        }
        const float z = static_cast<float>(iw);
        for (int y = y0; y < y1; ++y) {
            std::uint8_t* riga = tela.riga(y);
            float* zr = zbuf_.data() + static_cast<std::size_t>(y) * W;
            for (int x = x0; x < x1; ++x)
                if (z > zr[x]) zr[x] = z, riga[x] = colore;
        }
    }
}

void ResaTerreno::disegna_particelle(Tela& tela, const Camera& cam, const std::vector<Particella>& particelle) const {
    const Rettangolo& vv = cam.vista();
    const int W = tela.larghezza();
    const double f = cam.focale();
    struct Da {
        const Particella* p;
        V3 q;
    };
    std::vector<Da> ordine;
    ordine.reserve(particelle.size());
    for (const auto& p : particelle) {
        const V3 q = cam.in_camera({p.x, p.y, p.z});
        if (q.z > VICINO && q.z < il_.visibilita) ordine.push_back({&p, q});
    }
    std::sort(ordine.begin(), ordine.end(), [](const Da& a, const Da& b) { return a.q.z > b.q.z; });
    for (const auto& [p, q] : ordine) {
        const double fr = std::clamp(p->t / p->durata, 0.0, 1.0);
        const double raggio = p->r0 + (p->r1 - p->r0) * std::sqrt(fr);
        // colore lungo la rampa del fuoco (0 bianco … 11 fumo scuro … 15 fumo chiaro) e copertura del retino
        int gradino = 0;
        double copertura = p->densita;
        switch (p->tipo) {
            case TipoParticella::fuoco:
                gradino = std::min(static_cast<int>(fr * 13.0), 12);
                copertura = fr < 0.7 ? 1.0 : (1.0 - fr) / 0.3;
                break;
            case TipoParticella::fumo:
                gradino = 12 + std::min(static_cast<int>(fr * 3.0), 2);
                copertura = p->densita * (1.0 - fr);
                break;
            case TipoParticella::scia:   // fumo bianco al sole, poi grigio
                gradino = fr < 0.4 ? 0 : 15;
                copertura = p->densita * (1.0 - fr);
                break;
            case TipoParticella::fiamma:
                gradino = 1;
                copertura = 1.0;
                break;
        }
        // nel termico il fumo non c'è e il fuoco è il punto più caldo della scena
        if (il_.termico && (p->tipo == TipoParticella::fumo || p->tipo == TipoParticella::scia)) continue;
        // il fuoco è luce; il fumo e le scie di notte si vedono quanto il terreno
        std::uint8_t base = static_cast<std::uint8_t>(blocco::FUOCO + gradino);
        if (il_.livello_fumo >= 0.0 && (p->tipo == TipoParticella::fumo || p->tipo == TipoParticella::scia)) base = luce_(std::clamp(static_cast<int>(il_.livello_fumo), 0, 31), base);
        const std::uint8_t colore = il_.termico ? std::uint8_t{255} : nebbia_(std::clamp(static_cast<int>(q.z / il_.visibilita * 15.0), 0, 15), base);
        const double sx = cam.cx() + f * q.x / q.z, sy = cam.cy() - f * q.y / q.z;
        // un raggio minimo: da lontano fiamma e scia restano un punto, come a occhio
        const double rp = std::max(raggio * f / q.z, p->tipo == TipoParticella::fiamma ? 1.5 : p->tipo == TipoParticella::scia ? 0.9 : 0.6);
        const float iw = static_cast<float>(1.0 / q.z);
        const int x0 = std::max(static_cast<int>(std::floor(sx - rp)), vv.x), x1 = std::min(static_cast<int>(std::ceil(sx + rp)), vv.x + vv.w);
        const int y0 = std::max(static_cast<int>(std::floor(sy - rp)), vv.y), y1 = std::min(static_cast<int>(std::ceil(sy + rp)), vv.y + vv.h);
        for (int py = y0; py < y1; ++py) {
            std::uint8_t* riga = tela.riga(py);
            const float* zr = zbuf_.data() + static_cast<std::size_t>(py) * W;
            for (int px = x0; px < x1; ++px) {
                if (zr[px] >= iw) continue;   // coperto dal terreno o da un modello
                const double d = std::hypot(px + 0.5 - sx, py + 0.5 - sy) / rp;
                if (d > 1.0) continue;
                const double c = copertura * std::min(1.0, 1.6 * (1.0 - d));
                if (c * 16.0 > BAYER4[py & 3][px & 3] + 0.5) riga[px] = colore;
            }
        }
    }
}

}  // namespace prizrak
