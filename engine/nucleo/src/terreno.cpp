#include "nucleo/terreno.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <numbers>
#include <stdexcept>
#include <utility>

#include "nucleo/casuale.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {

constexpr double R_TERRA = 6'371'000.0;

std::vector<std::uint8_t> leggi(const std::string& percorso) {
    std::ifstream f(percorso, std::ios::binary);
    if (!f) throw std::runtime_error("impossibile aprire " + percorso);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}

template <typename T>
T valore(const std::vector<std::uint8_t>& b, std::size_t& p, const std::string& percorso) {
    if (p + sizeof(T) > b.size()) throw std::runtime_error(percorso + ": file troncato");
    T v;
    std::memcpy(&v, b.data() + p, sizeof(T));   // little endian, come la macchina (x86-64)
    p += sizeof(T);
    return v;
}

}  // namespace

Terreno Terreno::carica(const std::string& cartella, int margine, bool tutte_le_piste) {
    Terreno t;
    const std::string pq = cartella + "/quote.ter", ps = cartella + "/suolo.ter";
    const auto q = leggi(pq);
    if (q.size() < 4 || std::memcmp(q.data(), "TER1", 4) != 0) throw std::runtime_error(pq + ": non è TER1");
    std::size_t p = 4;
    t.colonne_ = valore<std::uint16_t>(q, p, pq);
    t.righe_ = valore<std::uint16_t>(q, p, pq);
    t.lato_ = valore<float>(q, p, pq);
    t.lat_c_ = valore<double>(q, p, pq);
    t.lon_c_ = valore<double>(q, p, pq);
    t.x0_ = valore<float>(q, p, pq);
    t.y0_ = valore<float>(q, p, pq);
    const float scala = valore<float>(q, p, pq), offset = valore<float>(q, p, pq);
    const std::size_t n = static_cast<std::size_t>(t.colonne_) * t.righe_;
    if (q.size() - p != n * 2) throw std::runtime_error(pq + ": dimensione dei dati diversa da colonne × righe × 2");
    t.quote_.resize(n);
    for (std::size_t i = 0; i < n; ++i) t.quote_[i] = valore<std::uint16_t>(q, p, pq) * scala + offset;

    const auto s = leggi(ps);
    if (s.size() < 8 || std::memcmp(s.data(), "SUO1", 4) != 0) throw std::runtime_error(ps + ": non è SUO1");
    p = 4;
    if (valore<std::uint16_t>(s, p, ps) != t.colonne_ || valore<std::uint16_t>(s, p, ps) != t.righe_)
        throw std::runtime_error(ps + ": griglia diversa da quella delle quote");
    if (s.size() - p != n) throw std::runtime_error(ps + ": dimensione dei dati diversa da colonne × righe");
    t.suolo_.assign(s.begin() + static_cast<std::ptrdiff_t>(p), s.end());
    t.origine_ = cartella;
    t.allarga(margine);
    t.spiana(cartella + "/spianate.toml", tutte_le_piste);
    t.calcola_estremi();
    t.sigilla();
    return t;
}

void Terreno::spiana(const std::string& percorso, bool tutte_le_piste) {
    std::ifstream prova(percorso);
    if (!prova) return;
    prova.close();
    toml::table tab;
    try {
        tab = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    const auto* el = tab["spianata"].as_array();
    if (!el) return;
    for (const auto& e : *el) {
        const toml::node_view<const toml::node> n{e};
        if (!tutte_le_piste && n["dal"].value_or(0) > 0) continue;
        Spianata sp;
        metri(n["lat"].value_or(0.0), n["lon"].value_or(0.0), sp.x, sp.y);
        const double prua = n["prua"].value_or(0.0) * std::numbers::pi / 180.0;
        sp.ux = std::sin(prua), sp.uy = std::cos(prua);
        sp.meta_l = n["lunghezza_m"].value_or(0.0) / 2.0, sp.meta_w = n["larghezza_m"].value_or(0.0) / 2.0;
        const double raccordo = n["raccordo_m"].value_or(300.0), pendenza_max = n["pendenza_max"].value_or(0.0);
        // solo le celle che può toccare: sono 16 milioni, e le piste 43
        const double raggio = std::hypot(sp.meta_l, sp.meta_w) + raccordo + lato_;
        const int c0 = std::clamp(static_cast<int>(std::floor((sp.x - raggio - x(0)) / lato_)), 0, colonne_ - 1), c1 = std::clamp(static_cast<int>(std::ceil((sp.x + raggio - x(0)) / lato_)), 0, colonne_ - 1);
        const int r0 = std::clamp(static_cast<int>(std::floor((y(0) - sp.y - raggio) / lato_)), 0, righe_ - 1), r1 = std::clamp(static_cast<int>(std::ceil((y(0) - sp.y + raggio) / lato_)), 0, righe_ - 1);
        // La quota: la media di quel che c'è sotto. Una pista vera può salire un poco lungo l'asse, mai di traverso: la retta migliore, entro la pendenza che regge
        double somma = 0.0, somma_s = 0.0, somma_ss = 0.0, somma_sq = 0.0;
        int quanti = 0;
        for (int r = r0; r <= r1; ++r)
            for (int c = c0; c <= c1; ++c) {
                const double dx = x(c) - sp.x, dy = y(r) - sp.y, lungo = dx * sp.ux + dy * sp.uy;
                if (std::abs(lungo) <= sp.meta_l && std::abs(dx * sp.uy - dy * sp.ux) <= sp.meta_w) {
                    const double q = quote_[indice(c, r)];
                    somma += q, somma_s += lungo, somma_ss += lungo * lungo, somma_sq += lungo * q, ++quanti;
                }
            }
        if (quanti == 0) continue;
        double b = 0.0, z0 = std::round(somma / quanti);
        if (pendenza_max > 0.0) {
            const double det = quanti * somma_ss - somma_s * somma_s;
            b = det > 0.0 ? std::clamp((quanti * somma_sq - somma_s * somma) / det, -pendenza_max, pendenza_max) : 0.0;
            z0 = (somma - b * somma_s) / quanti;
        }
        for (int r = r0; r <= r1; ++r)
            for (int c = c0; c <= c1; ++c) {
                const double dx = x(c) - sp.x, dy = y(r) - sp.y, lungo = dx * sp.ux + dy * sp.uy;
                const double da = std::max(std::abs(lungo) - sp.meta_l, 0.0), db = std::max(std::abs(dx * sp.uy - dy * sp.ux) - sp.meta_w, 0.0);
                const double d = std::hypot(da, db);
                if (d >= raccordo) continue;
                const double f = 1.0 - d / raccordo, peso = f * f * (3.0 - 2.0 * f);
                float& q = quote_[indice(c, r)];
                q = static_cast<float>(q + (z0 + b * std::clamp(lungo, -sp.meta_l, sp.meta_l) - q) * peso);
                if (d <= 0.0) suolo_[indice(c, r)] = static_cast<std::uint8_t>(Suolo::prati);
            }
        spianate_.push_back(sp);
    }
}

Suolo Terreno::suolo_a(double px, double py) const {
    const int c = std::clamp(static_cast<int>(std::lround((px - x0_) / lato_)), 0, colonne_ - 1), r = std::clamp(static_cast<int>(std::lround((y0_ - py) / lato_)), 0, righe_ - 1);
    return suolo_cella(c, r);
}

bool Terreno::spianata(double px, double py) const {
    for (const Spianata& sp : spianate_) {
        const double dx = px - sp.x, dy = py - sp.y;
        if (std::abs(dx * sp.ux + dy * sp.uy) <= sp.meta_l && std::abs(dx * sp.uy - dy * sp.ux) <= sp.meta_w) return true;
    }
    return false;
}

void Terreno::allarga(int margine) {
    if (margine <= 0) return;
    double somma = 0.0;
    for (int c = 0; c < colonne_; ++c) somma += quote_[indice(c, 0)] + quote_[indice(c, righe_ - 1)];
    for (int r = 0; r < righe_; ++r) somma += quote_[indice(0, r)] + quote_[indice(colonne_ - 1, r)];
    quota_oltre_ = somma / (2.0 * (colonne_ + righe_));
    const int nc = colonne_ + 2 * margine, nr = righe_ + 2 * margine;
    std::vector<float> quote(static_cast<std::size_t>(nc) * nr);
    std::vector<std::uint8_t> suolo(quote.size(), static_cast<std::uint8_t>(Suolo::campi));
    for (int r = 0; r < nr; ++r)
        for (int c = 0; c < nc; ++c) {
            // la cella dei dati più vicina e quante celle ne dista: 0 dentro i dati, il margine sull'ultimo giro, che è tutto alla quota del piano
            const int cd = std::clamp(c - margine, 0, colonne_ - 1), rd = std::clamp(r - margine, 0, righe_ - 1);
            const int d = std::max(std::abs(c - margine - cd), std::abs(r - margine - rd));
            const std::size_t i = static_cast<std::size_t>(r) * nc + c;
            const double z = quote_[indice(cd, rd)];
            const double s = static_cast<double>(d) / margine;
            quote[i] = static_cast<float>(d == margine ? quota_oltre_ : z + (quota_oltre_ - z) * s * s * (3.0 - 2.0 * s));
            if (d == 0) suolo[i] = suolo_[indice(cd, rd)];
        }
    x0_ -= margine * lato_;
    y0_ += margine * lato_;
    colonne_ = nc;
    righe_ = nr;
    margine_ = margine;
    quote_ = std::move(quote);
    suolo_ = std::move(suolo);
}

Terreno Terreno::procedurale(int lato_celle, double lato_m, std::uint64_t seme) {
    // rumore frattale (somma di ottave di rumore di valore) con valli scavate: un terreno collinare tipo Rhön
    Terreno t;
    t.colonne_ = t.righe_ = lato_celle;
    t.lato_ = lato_m;
    t.x0_ = -(lato_celle - 1) * lato_m / 2;
    t.y0_ = (lato_celle - 1) * lato_m / 2;
    Casuale rng(seme);
    const int g = 66;   // reticolo dei valori casuali
    std::vector<double> reticolo(static_cast<std::size_t>(g) * g);
    for (auto& v : reticolo) v = rng.uniforme();
    auto rumore = [&](double u, double v) {
        u = std::fmod(u, g - 1.0);
        v = std::fmod(v, g - 1.0);
        const int i = static_cast<int>(u), j = static_cast<int>(v);
        double a = u - i, b = v - j;
        a = a * a * (3 - 2 * a);
        b = b * b * (3 - 2 * b);
        auto r = [&](int ii, int jj) { return reticolo[static_cast<std::size_t>(jj) * g + ii]; };
        return (r(i, j) * (1 - a) + r(i + 1, j) * a) * (1 - b) + (r(i, j + 1) * (1 - a) + r(i + 1, j + 1) * a) * b;
    };
    const std::size_t n = static_cast<std::size_t>(lato_celle) * lato_celle;
    t.quote_.resize(n);
    t.suolo_.resize(n);
    for (int r = 0; r < lato_celle; ++r)
        for (int c = 0; c < lato_celle; ++c) {
            const double u = c * lato_m / 9000.0, v = r * lato_m / 9000.0;
            double z = 0.0, amp = 1.0, f = 1.0;
            for (int o = 0; o < 6; ++o, amp *= 0.5, f *= 2.03) z += amp * rumore(u * f + o * 7.1, v * f + o * 3.3);
            z = 250.0 + 650.0 * std::pow(std::clamp(z / 1.9, 0.0, 1.0), 1.6);
            t.quote_[t.indice(c, r)] = static_cast<float>(z);
            const double h = rumore(u * 9.0 + 40.0, v * 9.0 + 40.0);
            Suolo s = z > 760 ? Suolo::prati : h < 0.3 ? Suolo::latifoglie : h < 0.38 ? Suolo::conifere : Suolo::campi;
            if (z < 262) s = Suolo::acqua;
            else if (h > 0.9 && z < 600) s = Suolo::abitato;
            t.suolo_[t.indice(c, r)] = static_cast<std::uint8_t>(s);
        }
    t.origine_ = "procedurale";
    t.calcola_estremi();
    t.sigilla();
    return t;
}

Terreno Terreno::piatto(int lato_celle, double lato_m, double quota, Suolo suolo) {
    Terreno t;
    t.colonne_ = t.righe_ = lato_celle;
    t.lato_ = lato_m;
    t.x0_ = -(lato_celle - 1) * lato_m / 2;
    t.y0_ = (lato_celle - 1) * lato_m / 2;
    const std::size_t n = static_cast<std::size_t>(lato_celle) * lato_celle;
    t.quote_.assign(n, static_cast<float>(quota));
    t.suolo_.assign(n, static_cast<std::uint8_t>(suolo));
    t.origine_ = "piatto";
    t.calcola_estremi();
    t.sigilla();
    return t;
}

void Terreno::calcola_estremi() {
    const auto [a, b] = std::minmax_element(quote_.begin(), quote_.end());
    zmin_ = a == quote_.end() ? 0.0 : *a;
    zmax_ = b == quote_.end() ? 0.0 : *b;
}

void Terreno::sigilla() {
    auto g = std::make_shared<Griglia>();
    g->quote = std::move(quote_);
    g->suolo = std::move(suolo_);
    q_ = g->quote.data();
    s_ = g->suolo.data();
    griglia_ = std::move(g);
}

double Terreno::quota_griglia(double x, double y) const {
    const double fc = std::clamp((x - x0_) / lato_, 0.0, colonne_ - 1.0001);
    const double fr = std::clamp((y0_ - y) / lato_, 0.0, righe_ - 1.0001);
    const int c = static_cast<int>(fc), r = static_cast<int>(fr);
    const double tc = fc - c, tr = fr - r;
    return (quota_cella(c, r) * (1 - tc) + quota_cella(c + 1, r) * tc) * (1 - tr) +
           (quota_cella(c, r + 1) * (1 - tc) + quota_cella(c + 1, r + 1) * tc) * tr;
}

double Terreno::quota_maglia(double x, double y) const {
    const double fc = std::clamp((x - x0_) / lato_, 0.0, colonne_ - 1.0001);
    const double fr = std::clamp((y0_ - y) / lato_, 0.0, righe_ - 1.0001);
    const int c = static_cast<int>(fc), r = static_cast<int>(fr);
    const double tc = fc - c, tr = fr - r;
    const double a = quota_cella(c, r), d = quota_cella(c + 1, r + 1);
    // la diagonale va da (c, r) a (c + 1, r + 1), come i due triangoli di ResaTerreno::disegna_banda
    return tc >= tr ? a + (quota_cella(c + 1, r) - a) * tc + (d - quota_cella(c + 1, r)) * tr : a + (quota_cella(c, r + 1) - a) * tr + (d - quota_cella(c, r + 1)) * tc;
}

double Terreno::profilo(double r, double diametro) {
    const double R = diametro / 2.0, H = diametro / 4.0, L = diametro * 0.08;
    if (r >= 3.0 * R) return 0.0;
    if (r <= R) return -H + (H + L) * (r / R) * (r / R);
    const double u = R / r;
    return L * (u * u * u - 1.0 / 27.0) * 27.0 / 26.0;
}

namespace {
constexpr double CELLA_TIMBRI_M = 64.0;
std::int64_t chiave_timbri(double x, double y) {
    return static_cast<std::int64_t>(std::floor(x / CELLA_TIMBRI_M)) * 4294967296LL + static_cast<std::int64_t>(std::floor(y / CELLA_TIMBRI_M));
}
}  // namespace

void Terreno::timbra(double x, double y, double diametro) {
    if (diametro <= 0.0) return;
    x = std::round(x * 10.0) / 10.0;
    y = std::round(y * 10.0) / 10.0;
    diametro = std::round(diametro * 100.0) / 100.0;
    const double raggio = 1.5 * diametro;
    const int indice_timbro = static_cast<int>(timbri_.size());
    if (timbri_.empty()) tx0_ = x - raggio, tx1_ = x + raggio, ty0_ = y - raggio, ty1_ = y + raggio;
    timbri_.push_back({x, y, diametro});
    tx0_ = std::min(tx0_, x - raggio), tx1_ = std::max(tx1_, x + raggio), ty0_ = std::min(ty0_, y - raggio), ty1_ = std::max(ty1_, y + raggio);
    for (double a = std::floor((x - raggio) / CELLA_TIMBRI_M); a <= std::floor((x + raggio) / CELLA_TIMBRI_M); a += 1.0)
        for (double b = std::floor((y - raggio) / CELLA_TIMBRI_M); b <= std::floor((y + raggio) / CELLA_TIMBRI_M); b += 1.0)
            celle_timbri_[chiave_timbri(a * CELLA_TIMBRI_M, b * CELLA_TIMBRI_M)].push_back(indice_timbro);
}

void Terreno::togli_timbri() {
    timbri_.clear();
    celle_timbri_.clear();
}

double Terreno::somma_timbri(double x, double y) const {
    const auto it = celle_timbri_.find(chiave_timbri(x, y));
    if (it == celle_timbri_.end()) return 0.0;
    double somma = 0.0, piu_fondo = 0.0;
    for (const int i : it->second) {
        const Timbro& t = timbri_[static_cast<std::size_t>(i)];
        const double r = std::hypot(x - t.x, y - t.y);
        if (r >= 1.5 * t.diametro) continue;
        somma += profilo(r, t.diametro);
        piu_fondo = std::max(piu_fondo, t.diametro / 4.0);
    }
    // un tappeto di bombe non scava pozzi: non oltre il cratere più fondo, più un quinto (§6.6, STIMA)
    return std::max(somma, -1.2 * piu_fondo);
}

void Terreno::metri(double lat, double lon, double& x, double& y) const {
    constexpr double G = std::numbers::pi / 180.0;
    x = (lon - lon_c_) * G * std::cos(lat_c_ * G) * R_TERRA;
    y = (lat - lat_c_) * G * R_TERRA;
}

void Terreno::gradi(double x, double y, double& lat, double& lon) const {
    constexpr double G = std::numbers::pi / 180.0;
    lat = lat_c_ + y / R_TERRA / G;
    lon = lon_c_ + x / (std::cos(lat_c_ * G) * R_TERRA) / G;
}

}  // namespace prizrak
