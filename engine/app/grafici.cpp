#include "grafici.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "fogli.hpp"
#include "tavolo.hpp"

namespace prizrak::grafici {

namespace {

using fogli::tinta8;

// Il ritaglio per un disegno, e poi com'era
struct Dentro {
    Tela& t;
    Rettangolo prima;
    Dentro(Tela& tela, const Rettangolo& r) : t(tela), prima(tela.ritaglio()) {
        const int x0 = std::max(r.x, prima.x), y0 = std::max(r.y, prima.y), x1 = std::min(r.x + r.w, prima.x + prima.w), y1 = std::min(r.y + r.h, prima.y + prima.h);
        t.imposta_ritaglio({x0, y0, std::max(x1 - x0, 0), std::max(y1 - y0, 0)});
    }
    ~Dentro() { t.imposta_ritaglio(prima); }
};

bool nel_tratteggio(int x) { return (x & 7) < 5; }

// Una riga che, se tratteggiata, si apre solo dov'è quasi piana
void riga(Tela& t, int x0, int y0, int x1, int y1, std::uint8_t c, bool tratteggio) {
    if (!tratteggio || std::abs(y1 - y0) > 2) {
        t.linea(x0, y0, x1, y1, c);
        return;
    }
    const int n = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
    for (int k = 0; k <= n; ++k) {
        const int x = n ? x0 + (x1 - x0) * k / n : x0, y = n ? y0 + (y1 - y0) * k / n : y0;
        if (nel_tratteggio(x)) t.pixel(x, y, c);
    }
}

// I campioni che si vedono, e uno di qua e uno di là: la curva entra ed esce dal riquadro
std::pair<int, int> visti(const Asse& a, int campioni, int sposta) {
    return {std::max(static_cast<int>(std::floor(a.u0)) + sposta - 1, 0), std::min(static_cast<int>(std::ceil(a.u1)) + sposta + 1, campioni - 1)};
}

}  // namespace

int Asse::x_di(double u) const { return x + static_cast<int>(std::lround(std::clamp((u - u0) / (u1 - u0), -4.0, 5.0) * (w - 1))); }
double Asse::u_di(int px) const { return u0 + (u1 - u0) * (px - x) / std::max(w - 1, 1); }

Finestra finestra(int da, int quanti, int primo, int ultimo) {
    const int in_tutto = std::max(ultimo - primo + 1, 1), n = std::clamp(quanti, std::min(Finestra::MINIMA, in_tutto), in_tutto);
    return {std::clamp(da, primo, primo + in_tutto - n), n};
}

Finestra ingrandita(const Finestra& f, int primo, int ultimo, int verso, int fermo) {
    if (verso == 0) return f;
    fermo = std::clamp(fermo, f.da, f.a());
    const double dove = f.quanti > 1 ? static_cast<double>(fermo - f.da) / (f.quanti - 1) : 0.5;
    const int in_tutto = std::max(ultimo - primo + 1, 1);
    int n = verso > 0 ? f.quanti / 2 : f.quanti * 2;
    if (verso < 0 && n * 3 / 2 > in_tutto) n = in_tutto;   // allontanandosi, l'ultimo passo prende tutto
    n = std::clamp(n, std::min(Finestra::MINIMA, in_tutto), in_tutto);
    return finestra(fermo - static_cast<int>(std::lround(dove * (n - 1))), n, primo, ultimo);
}

int Scala::y_di(const Rettangolo& r, double v) const { return r.y + r.h - 1 - static_cast<int>(std::lround((std::clamp(v, lo, hi) - lo) / (hi - lo) * (r.h - 1))); }

void Estremi::metti(double v) {
    if (!std::isfinite(v)) return;
    lo = vuoti ? v : std::min(lo, v), hi = vuoti ? v : std::max(hi, v), vuoti = false;
}
void Estremi::unisci(const Estremi& e) {
    if (!e.vuoti) metti(e.lo), metti(e.hi);
}

Estremi estremi(const std::vector<double>& v, double da, double a, int sposta) {
    Estremi e;
    const int i0 = std::max(static_cast<int>(std::ceil(da)) + sposta, 0), i1 = std::min(static_cast<int>(std::floor(a)) + sposta, static_cast<int>(v.size()) - 1);
    for (int i = i0; i <= i1; ++i) e.metti(v[static_cast<std::size_t>(i)]);
    return e;
}

Scala scala_tonda(Estremi e, int tacche, double minimo) {
    if (e.vuoti) e = {0.0, minimo, false};
    if (e.hi - e.lo < minimo) {
        const double m = (e.hi + e.lo) / 2.0;
        // una serie ferma sta in mezzo; una che parte da zero resta appoggiata allo zero
        if (e.lo >= 0.0 && e.lo < minimo) e.lo = 0.0, e.hi = std::max(e.hi, minimo);
        else e.lo = m - minimo / 2.0, e.hi = m + minimo / 2.0;
    }
    const double grezza = (e.hi - e.lo) / std::max(tacche, 1), p = std::pow(10.0, std::floor(std::log10(grezza)));
    for (const double k : {1.0, 2.0, 5.0, 10.0, 20.0, 50.0}) {
        const double q = k * p, lo = std::floor(e.lo / q + 1e-9) * q, hi = std::ceil(e.hi / q - 1e-9) * q;
        if ((hi - lo) / q <= tacche + 1e-6 && hi > lo) return {lo, hi, q};
    }
    return {e.lo, e.hi, e.hi - e.lo};
}

void curva(Tela& t, const Rettangolo& r, const Asse& a, const Scala& s, const Curva& c) {
    const std::vector<double>& v = *c.v;
    const Dentro d(t, r);
    const auto [i0, i1] = visti(a, static_cast<int>(v.size()), c.sposta);
    const bool radi = a.punti_per_campione() >= 6.0;
    int xp = 0, yp = 0;
    double prima = 0.0;
    bool c_e = false;
    for (int i = i0; i <= i1; ++i) {
        const double q = v[static_cast<std::size_t>(i)];
        if (!std::isfinite(q)) {
            c_e = false;
            continue;
        }
        const int x = a.x_di(i - c.sposta), y = s.y_di(r, q);
        if (c_e && (c.giro <= 0.0 || std::abs(q - prima) < c.giro / 2.0)) riga(t, xp, yp, x, y, c.colore, c.tratteggio);
        else t.pixel(x, y, c.colore);
        // ogni campione è un punto vero; il tratto in mezzo è solo una riga
        if (radi) t.rettangolo_pieno(x - 1, y - 1, 3, 3, c.colore);
        xp = x, yp = y, prima = q, c_e = true;
    }
}

void suolo(Tela& t, const Rettangolo& r, const Asse& a, const Scala& s, const std::vector<double>& v, int sposta) {
    const Dentro d(t, r);
    const int n = static_cast<int>(v.size());
    if (n == 0) return;
    const int giu = r.y + r.h - 1;
    for (int x = r.x; x < r.x + r.w; ++x) {
        // il più alto fra quelli che la colonna copre: una cima non sparisce
        const double ua = a.u_di(x) + sposta, ub = a.u_di(x + 1) + sposta;
        if (ub < 0.0 || ua > n - 1) continue;
        double q = -1e18;
        for (int i = std::max(static_cast<int>(std::ceil(ua)), 0); i <= std::min(static_cast<int>(std::floor(ub)), n - 1); ++i)
            if (std::isfinite(v[static_cast<std::size_t>(i)])) q = std::max(q, v[static_cast<std::size_t>(i)]);
        if (q < -1e17) {
            const int i = std::clamp(static_cast<int>(std::floor(ua)), 0, n - 1), k = std::min(i + 1, n - 1);
            const double p = v[static_cast<std::size_t>(i)], o = v[static_cast<std::size_t>(k)];
            if (!std::isfinite(p) || !std::isfinite(o)) continue;
            q = p + (o - p) * std::clamp(ua - i, 0.0, 1.0);
        }
        if (q < s.lo) continue;
        const int ys = s.y_di(r, q);
        for (int y = ys; y <= giu; ++y) t.pixel(x, y, y < ys + 2 ? tinta8(tinta::T_BOSCO_SCURO) : fogli::sfuma(x, y, tinta::LEGNO, 12.8 - 5.5 * (y - ys) / std::max(giu - ys, 24), 6, 13));
    }
}

void fascia(Tela& t, const Rettangolo& r, const Asse& a, const Scala& s, const std::vector<double>& v, int sposta, double zero, std::uint8_t colore) {
    const Dentro d(t, r);
    const int n = static_cast<int>(v.size()), y0 = s.y_di(r, zero);
    for (int x = r.x; x < r.x + r.w; ++x) {
        const int i = static_cast<int>(std::lround(a.u_di(x))) + sposta;
        if (i < 0 || i >= n || !std::isfinite(v[static_cast<std::size_t>(i)])) continue;
        const int y = s.y_di(r, v[static_cast<std::size_t>(i)]);
        for (int yy = std::min(y0, y); yy <= std::max(y0, y); ++yy)
            if (BAYER4[yy & 3][x & 3] < 4) t.pixel(x, yy, colore);
    }
}

void riquadro(Tela& t, const Carattere& f, const Rettangolo& r, const Asse& a, const Scala& s, int decimali, double zero_tempo, int passo_tempo, bool numeri) {
    t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta8(tinta::FOGLIO + 15));
    if (passo_tempo > 0)
        for (double u = zero_tempo + std::ceil((a.u0 - zero_tempo) / passo_tempo) * passo_tempo; u <= a.u1 + 1e-9; u += passo_tempo)
            for (int y = r.y; y < r.y + r.h; ++y)
                if (y % 3 == 0) t.pixel(a.x_di(u), y, tinta8(tinta::FOGLIO + 10));
    const int n = static_cast<int>(std::lround((s.hi - s.lo) / s.tacca));
    // il numero accanto alla sua riga; quelli in cima e in fondo restano dentro l'altezza del grafico. Se non ci stanno tutti, uno ogni due, ogni tre…, e lo
    // zero c'è sempre: mai dei buchi a caso
    const auto y_numero = [&](int k) { return std::clamp(s.y_di(r, s.lo + k * s.tacca) - 3, r.y, r.y + r.h - 7); };
    const auto tocca = [&](int k, int ogni) { return (static_cast<long>(std::lround(s.lo / s.tacca)) + k) % ogni == 0; };
    int ogni = 1;
    for (bool stretti = true; stretti && ogni <= n; ogni += stretti) {
        stretti = false;
        for (int k = 0, prima = r.y + r.h + 40; k <= n; ++k)
            if (tocca(k, ogni)) stretti |= prima - y_numero(k) < 9, prima = y_numero(k);
    }
    for (int k = 0; k <= n; ++k) {
        const double v = s.lo + k * s.tacca;
        const int y = s.y_di(r, v);
        const bool zero = std::abs(v) < s.tacca * 1e-6;
        for (int x = r.x; x < r.x + r.w; ++x)
            if (zero || (x & 1) == 0) t.pixel(x, y, tinta8(zero ? tinta::GRAFITE + 2 : tinta::FOGLIO + 10));
        if (!numeri || !tocca(k, ogni)) continue;
        char b[32];
        std::snprintf(b, sizeof b, "%.*f", s.tacca < 1.0 ? std::max(decimali, static_cast<int>(std::ceil(-std::log10(s.tacca) - 1e-9))) : 0, zero ? 0.0 : v);
        std::string q = b;
        std::replace(q.begin(), q.end(), '.', ',');
        if (!q.empty() && q[0] == '-') q = "−" + q.substr(1);
        f.disegna(t, r.x - 4, y_numero(k), q, tinta8(tinta::GRAFITE + 1), Allinea::destra);
    }
    t.cornice(r.x, r.y, r.w, r.h, tinta8(tinta::FOGLIO + 7));
}

void tratto_striscia(Tela& t, const Rettangolo& r, const Asse& a, double da, double b, std::uint8_t colore, bool tratteggio) {
    if (b < a.u0 || da > a.u1) return;
    const Dentro d(t, r);
    const int x0 = std::max(a.x_di(da), r.x), x1 = std::min(std::max(a.x_di(b), a.x_di(da) + 1), r.x + r.w);
    for (int x = x0; x < std::max(x1, x0 + 1); ++x)
        for (int y = r.y; y < r.y + r.h; ++y)
            if (!tratteggio || ((x + y) & 3) < 2 || y == r.y || y == r.y + r.h - 1) t.pixel(x, y, colore);
}

void striscia(Tela& t, const Rettangolo& r, const Asse& a, int campioni, int sposta, const std::function<bool(int)>& vero, std::uint8_t colore, bool tratteggio) {
    const auto [i0, i1] = visti(a, campioni, sposta);
    for (int i = i0; i <= i1; ++i) {
        if (!vero(i)) continue;
        int k = i;
        while (k + 1 <= i1 && vero(k + 1)) ++k;
        tratto_striscia(t, r, a, i - sposta, k + 1 - sposta, colore, tratteggio);
        i = k;
    }
}

std::string tempo_a_parole(double secondi, bool segno) {
    const long s = std::lround(std::abs(secondi));
    char b[32];
    if (s >= 3600) std::snprintf(b, sizeof b, "%ld:%02ld:%02ld", s / 3600, s / 60 % 60, s % 60);
    else std::snprintf(b, sizeof b, "%ld:%02ld", s / 60, s % 60);
    return (secondi < 0.0 && s > 0 ? std::string("−") : segno && s > 0 ? std::string("+") : std::string()) + b;
}

int passo_del_tempo(const Asse& a, const Carattere& f, double zero) {
    const int larga = std::max(f.misura(tempo_a_parole(a.u0 - zero)), f.misura(tempo_a_parole(a.u1 - zero))) + 10;
    for (const int p : {1, 2, 5, 10, 15, 30, 60, 120, 300, 600, 900, 1800, 3600, 7200, 21600, 86400})
        if (p * a.punti_per_campione() >= larga) return p;
    return 86400;
}

void tempi(Tela& t, const Carattere& f, const Asse& a, int y, double zero, int passo, std::uint8_t colore) {
    // le tacche piccole: la quinta parte, o la metà, se ci sta
    const int piccola = passo % 5 == 0 && passo / 5 * a.punti_per_campione() >= 4.0 ? passo / 5 : passo % 2 == 0 && passo / 2 * a.punti_per_campione() >= 4.0 ? passo / 2 : passo;
    for (double u = zero + std::ceil((a.u0 - zero) / piccola) * piccola; u <= a.u1 + 1e-9; u += piccola) t.linea_verticale(a.x_di(u), y, y + 1, colore);
    for (double u = zero + std::ceil((a.u0 - zero) / passo) * passo; u <= a.u1 + 1e-9; u += passo) {
        const int x = a.x_di(u);
        t.linea_verticale(x, y, y + 3, colore);
        const std::string s = tempo_a_parole(u - zero);
        const int w = f.misura(s);
        f.disegna(t, std::clamp(x - w / 2, a.x - 8, a.x + a.w + 8 - w), y + 6, s, colore);
    }
}

void cursore(Tela& t, int x, int y0, int y1, std::uint8_t colore) {
    for (int y = y0; y <= y1; ++y)
        if (y % 3) t.pixel(x, y, colore);
}

void punto_al_cursore(Tela& t, const Rettangolo& r, int x, int y, std::uint8_t colore) {
    const Dentro d(t, r);
    t.rettangolo_pieno(x - 1, y - 1, 3, 3, tinta8(tinta::FOGLIO + 15));
    t.cornice(x - 2, y - 2, 5, 5, colore);
}

}  // namespace prizrak::grafici
