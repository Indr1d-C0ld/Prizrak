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

Terreno Terreno::carica(const std::string& cartella, int margine) {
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
    t.calcola_estremi();
    return t;
}

void Terreno::allarga(int margine) {
    if (margine <= 0) return;
    double somma = 0.0;
    for (int c = 0; c < colonne_; ++c) somma += quota_cella(c, 0) + quota_cella(c, righe_ - 1);
    for (int r = 0; r < righe_; ++r) somma += quota_cella(0, r) + quota_cella(colonne_ - 1, r);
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
            const double z = quota_cella(cd, rd);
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
    return t;
}

Terreno Terreno::piatto(int lato_celle, double lato_m, double quota) {
    Terreno t;
    t.colonne_ = t.righe_ = lato_celle;
    t.lato_ = lato_m;
    t.x0_ = -(lato_celle - 1) * lato_m / 2;
    t.y0_ = (lato_celle - 1) * lato_m / 2;
    const std::size_t n = static_cast<std::size_t>(lato_celle) * lato_celle;
    t.quote_.assign(n, static_cast<float>(quota));
    t.suolo_.assign(n, static_cast<std::uint8_t>(Suolo::prati));
    t.origine_ = "piatto";
    t.calcola_estremi();
    return t;
}

void Terreno::calcola_estremi() {
    const auto [a, b] = std::minmax_element(quote_.begin(), quote_.end());
    zmin_ = a == quote_.end() ? 0.0 : *a;
    zmax_ = b == quote_.end() ? 0.0 : *b;
}

double Terreno::quota(double x, double y) const {
    const double fc = std::clamp((x - x0_) / lato_, 0.0, colonne_ - 1.0001);
    const double fr = std::clamp((y0_ - y) / lato_, 0.0, righe_ - 1.0001);
    const int c = static_cast<int>(fc), r = static_cast<int>(fr);
    const double tc = fc - c, tr = fr - r;
    return (quota_cella(c, r) * (1 - tc) + quota_cella(c + 1, r) * tc) * (1 - tr) +
           (quota_cella(c, r + 1) * (1 - tc) + quota_cella(c + 1, r + 1) * tc) * tr;
}

void Terreno::metri(double lat, double lon, double& x, double& y) const {
    constexpr double G = std::numbers::pi / 180.0;
    x = (lon - lon_c_) * G * std::cos(lat_c_ * G) * R_TERRA;
    y = (lat - lat_c_) * G * R_TERRA;
}

}  // namespace prizrak
