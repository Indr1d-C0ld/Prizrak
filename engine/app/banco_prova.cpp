#include "banco_prova.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>

#include "grafica/tela.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {

constexpr double QUOTA_M = 1500.0;
constexpr double VISIBILITA_M = 20000.0;          // Koschmieder (dossier 07)
constexpr int SX = foglio_banco::SFERA.x, SY = foglio_banco::SFERA.y, SW = foglio_banco::SFERA.w, SH = foglio_banco::SFERA.h;   // immagine del sensore, 4:3
constexpr double GRADI = std::numbers::pi / 180.0;

// Bayer 4×4 (come tools/stile/tela.py)
constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

double hash2(std::int64_t x, std::int64_t y) {
    std::uint64_t h = static_cast<std::uint64_t>(x) * 0x9E3779B97F4A7C15ull ^ static_cast<std::uint64_t>(y) * 0xC2B2AE3D27D4EB4Full;
    h ^= h >> 31;
    h *= 0xBF58476D1CE4E5B9ull;
    h ^= h >> 29;
    return static_cast<double>(h >> 11) * 0x1.0p-53;
}

double rumore(double x, double y) {   // rumore di valore, interpolato con smoothstep
    const double fx = std::floor(x), fy = std::floor(y);
    const auto ix = static_cast<std::int64_t>(fx), iy = static_cast<std::int64_t>(fy);
    double tx = x - fx, ty = y - fy;
    tx = tx * tx * (3 - 2 * tx);
    ty = ty * ty * (3 - 2 * ty);
    const double a = hash2(ix, iy), b = hash2(ix + 1, iy), c = hash2(ix, iy + 1), d = hash2(ix + 1, iy + 1);
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
}

// Oggetto rettangolare del sito di prova: centro, mezze dimensioni, rotazione, luminanza, altezza (per l'ombra)
struct Oggetto {
    double x, y, mx, my, rot, lum, alto;
};

// Una batteria contraerea di prova a 2,6 km davanti all'aereo: sei lanciatori in cerchio, due radar, generatori
const std::vector<Oggetto>& sito() {
    static const std::vector<Oggetto> o = [] {
        std::vector<Oggetto> v;
        for (int i = 0; i < 6; ++i) {
            const double a = i * std::numbers::pi / 3.0 + 0.3;
            v.push_back({60 * std::cos(a), 2600 + 60 * std::sin(a), 1.4, 3.0, a, 0.22, 2.5});
        }
        v.push_back({-8, 2595, 1.5, 4.5, 0.2, 0.30, 3.0});    // radar d'acquisizione
        v.push_back({10, 2608, 1.3, 3.5, 1.1, 0.26, 3.2});    // illuminatore
        v.push_back({28, 2585, 1.2, 2.5, 0.0, 0.40, 2.0});    // generatori
        v.push_back({32, 2585, 1.2, 2.5, 0.0, 0.40, 2.0});
        return v;
    }();
    return o;
}

bool dentro(const Oggetto& o, double x, double y) {
    const double dx = x - o.x, dy = y - o.y;
    const double c = std::cos(o.rot), s = std::sin(o.rot);
    return std::abs(dx * c + dy * s) <= o.mx && std::abs(-dx * s + dy * c) <= o.my;
}

// Luminanza del terreno (0-1) in un punto, di giorno, per il canale TV
double terreno(double x, double y) {
    // campi: particelle di 180 × 140 m con il loro grigio e una leggera variazione (niente solchi fini: moiré)
    const auto cx = static_cast<std::int64_t>(std::floor(x / 180.0)), cy = static_cast<std::int64_t>(std::floor(y / 140.0));
    const double h = hash2(cx, cy);
    double l = 0.34 + 0.40 * h + 0.06 * (rumore(x / 25.0, y / 25.0) - 0.5);
    // boschi: macchie larghe, chiome di 6 m
    if (rumore(x / 420.0, y / 420.0) > 0.62) l = 0.16 + 0.10 * rumore(x / 6.0, y / 6.0);
    // strade
    if (std::abs(x - 140 - 40 * std::sin(y / 700.0)) < 3.5) l = 0.82;
    if (std::abs(y - 1900 - 0.3 * x) < 3.0) l = 0.78;
    // il sito: radura, strada bianca d'accesso da sud, mezzi con le loro ombre (Sole da sud-ovest)
    const double ds = std::hypot(x, y - 2600);
    if (ds < 110) {
        l = 0.58 + 0.04 * rumore(x / 3.0, y / 3.0);
        if (std::abs(x - 4) < 2.5 && y < 2600) l = 0.86;
        for (const auto& o : sito())
            if (dentro(o, x - o.alto * 0.9, y - o.alto * 0.6)) l = 0.24;   // ombra verso nord-est
        for (const auto& o : sito())
            if (dentro(o, x, y)) l = o.lum;
    } else if (std::abs(x - 4) < 2.5 && y < 2600 && y > 1900 + 0.3 * x) {
        l = 0.84;
    }
    return l;
}

}  // namespace

BancoProva::BancoProva(const std::string& d, RegolazioniBrandeggio r)
    : pal_(Palette::carica(d + "/stile/palette_giorno.pal")),
      a14_(Carattere::carica(d + "/stile/caratteri/gost_a14.fnt")),
      b10_(Carattere::carica(d + "/stile/caratteri/gost_b10.fnt")),
      b7_(Carattere::carica(d + "/stile/caratteri/gost_b7.fnt")),
      fosforo_(Carattere::carica(d + "/stile/caratteri/fosforo_5x7.fnt")),
      brandeggio_(r) {
    torretta_.punta(0.0, -30.0);
    precedente_ = torretta_;
}

void BancoProva::passo(const ComandiBanco& c, double dt) {
    precedente_ = torretta_;
    if (c.campo_stretto) torretta_.campo_stretto();
    if (c.campo_largo) torretta_.campo_largo();
    if (c.campo_ciclo) torretta_.campo_ciclo();
    if (c.asservire) torretta_.punta(0.0, -30.0);   // al bersaglio del briefing: il sito di prova
    ultimo_ = Brandeggio::quantizza(brandeggio_.aggiorna(c.brandeggio, dt));
    torretta_.aggiorna(ultimo_, dt);
    ++passi_;
}

void BancoProva::disegna_sensore(Tela& t, double az, double el) const {
    const double a = az * GRADI, e = el * GRADI;
    // linea di mira e assi dell'immagine (x: verso az crescente; y: verso el crescente)
    const double fx = std::sin(a) * std::cos(e), fy = std::cos(a) * std::cos(e), fz = std::sin(e);
    const double rx = std::cos(a), ry = -std::sin(a);
    const double ux = -std::sin(a) * std::sin(e), uy = -std::cos(a) * std::sin(e), uz = std::cos(e);
    const double th = std::tan(torretta_.campo_deg() * GRADI / 2), tv = th * SH / SW;
    for (int py = 0; py < SH; ++py) {
        std::uint8_t* riga = t.riga(SY + py) + SX;
        const double v = (1.0 - 2.0 * (py + 0.5) / SH) * tv;
        for (int px = 0; px < SW; ++px) {
            const double u = (2.0 * (px + 0.5) / SW - 1.0) * th;
            const double dx = fx + u * rx + v * ux, dy = fy + u * ry + v * uy, dz = fz + v * uz;
            double l;
            if (dz < -1e-4) {
                const double k = QUOTA_M / -dz;
                const double d = k * std::sqrt(dx * dx + dy * dy + dz * dz);
                const double tr = std::exp(-3.912 * d / VISIBILITA_M);
                l = terreno(k * dx, k * dy) * tr + 0.80 * (1.0 - tr);
            } else {
                l = 0.86 - 0.25 * std::min(1.0, dz * 4.0);
            }
            const double q = std::clamp((l - 0.12) / 0.80, 0.0, 1.0) * 7.0;   // guadagno del vidicon
            int g = static_cast<int>(q);
            if ((q - g) * 16.0 > BAYER4[(SY + py) & 3][(SX + px) & 3]) ++g;
            riga[px] = static_cast<std::uint8_t>(blocco::AMBRA + std::min(g, 7));
        }
    }
    // reticolo a croce aperta, finestra e scritte dell'MFD
    const int cx = SX + SW / 2, cy = SY + SH / 2;
    const auto chiaro = static_cast<std::uint8_t>(blocco::AMBRA + 7), scuro = static_cast<std::uint8_t>(blocco::AMBRA);
    for (const int s : {-1, 1}) {
        t.linea_orizzontale(cx + s * 8, cx + s * 34, cy, chiaro);
        t.linea_verticale(cx, cy + s * 8, cy + s * 34, chiaro);
        t.linea_orizzontale(cx + s * 8, cx + s * 34, cy + 1, scuro);
    }
    static const char* ZOOM[CAMPI_TV] = {"×1", "×3,5", "×16"};
    b10_.disegna(t, SX + 8, SY + 8, "TV", chiaro, Allinea::sinistra, scuro);
    b10_.disegna(t, SX + SW - 8, SY + 8, ZOOM[torretta_.campo()], chiaro, Allinea::destra, scuro);
    b10_.disegna(t, SX + 8, SY + SH - 18, "AZ " + numero(az, 1, true) + "°   EL " + numero(el, 1, true) + "°", chiaro,
                 Allinea::sinistra, scuro);
    if (torretta_.al_limite()) {
        const int w = b10_.misura("LIMITE") + 10;
        t.rettangolo_pieno(SX + SW - 8 - w, SY + SH - 22, w, 16, chiaro);
        b10_.disegna(t, SX + SW - 13, SY + SH - 18, "LIMITE", scuro, Allinea::destra);
    }
}

void BancoProva::disegna_brandeggio(Tela& t, double az, double el) const {
    // lo spazio 0…−160° × ±90° a un pixel per grado; il punto pieno è la linea di mira, la croce l'obiettivo
    const int bx = foglio_banco::X_BRANDEGGIO, by = foglio_banco::Y_BRANDEGGIO;
    const auto& l = torretta_.limiti();
    const int w = static_cast<int>(l.az_max - l.az_min) + 1, h = static_cast<int>(l.el_max - l.el_min) + 1;
    t.rettangolo_pieno(bx, by, w, h, blocco::NERI + 1);
    t.cornice(bx - 1, by - 1, w + 2, h + 2, blocco::NERI + 5);
    for (int y = by; y < by + h; y += 3) t.pixel(bx + w / 2, y, blocco::NERI + 3);
    t.linea_orizzontale(bx, bx + w - 1, by + 90, blocco::NERI + 3);   // −90°: sotto
    b7_.disegna(t, bx + w + 6, by + 86, "−90°", blocco::NERI + 5);
    b7_.disegna(t, bx + w + 6, by - 2, "0°", blocco::NERI + 5);
    b7_.disegna(t, bx + w + 6, by + h - 6, "−160°", blocco::NERI + 5);
    const int ox = bx + static_cast<int>(std::lround(torretta_.az_obiettivo() - l.az_min));
    const int oy = by + static_cast<int>(std::lround(l.el_max - torretta_.el_obiettivo()));
    t.linea_orizzontale(ox - 3, ox + 3, oy, blocco::TURCHESE + 6);
    t.linea_verticale(ox, oy - 3, oy + 3, blocco::TURCHESE + 6);
    const int px = bx + static_cast<int>(std::lround(az - l.az_min)), py = by + static_cast<int>(std::lround(l.el_max - el));
    t.rettangolo_pieno(px - 1, py - 1, 3, 3, blocco::AMBRA + 7);
}

void BancoProva::disegna(Tela& t, double alfa, const Diagnostica& d) {
    const double az = precedente_.az() + (torretta_.az() - precedente_.az()) * alfa;
    const double el = precedente_.el() + (torretta_.el() - precedente_.el()) * alfa;

    t.riempi(blocco::SUKHOI + 2);
    t.rettangolo_pieno(TELA.x, TAVOLA.y, TELA.w, foglio_banco::TESTATA, blocco::NERI + 1);
    a14_.disegna(t, TAVOLA.x + 12, TAVOLA.y + 7, "ПPИЗPAK · BAИCO DI PЯOVA DEL MOTOЯE", blocco::NERI + 7);
    b7_.disegna(t, destra(TAVOLA) - 12, TAVOLA.y + 11, "NODO 1 · T-6S", blocco::NERI + 5, Allinea::destra);

    // la cornice dell'MFD e l'immagine
    t.rettangolo_pieno(SX - 6, SY - 6, SW + 12, SH + 12, blocco::NERI + 2);
    t.cornice(SX - 6, SY - 6, SW + 12, SH + 12, blocco::NERI + 4);
    disegna_sensore(t, az, el);

    // colonna di destra: brandeggio e valori
    b7_.disegna(t, foglio_banco::COLONNA.x, foglio_banco::COLONNA.y, "BRANDEGGIO", blocco::NERI + 7);
    disegna_brandeggio(t, az, el);
    const auto& tr = torretta_;
    const std::uint8_t et = blocco::NERI + 6, va = blocco::AMBRA + 6;
    int y = foglio_banco::COLONNA.y + 196;
    auto riga = [&](const std::string& nome, const std::string& valore) {
        b7_.disegna(t, foglio_banco::COLONNA.x, y, nome, et);
        b7_.disegna(t, destra(foglio_banco::COLONNA), y, valore, va, Allinea::destra);
        y += 12;
    };
    riga("CAMPO", numero(tr.campo_deg(), 1) + "°");
    riga("VEL AZ", numero(tr.vel_az(), 2, true) + "°/S");
    riga("VEL EL", numero(tr.vel_el(), 2, true) + "°/S");
    riga("COMANDO X", numero(ultimo_.vel_x, 3, true) + " C/S");
    riga("COMANDO Y", numero(ultimo_.vel_y, 3, true) + " C/S");
    riga("PASSI", std::to_string(passi_));
    riga("TEMPO", numero(static_cast<double>(passi_) / 60.0, 1) + " S");
    riga("FOTOGRAMMI/S", numero(d.fps, 0));
    char imp[24];
    std::snprintf(imp, sizeof imp, "%016llX", static_cast<unsigned long long>(impronta()));
    riga("IMPRONTA", imp);

    // in basso: la palette intera e la diagnostica degli ingressi
    for (int i = 0; i < 256; ++i) t.rettangolo_pieno(SX + 2 * i, foglio_banco::Y_PALETTE, 2, 8, static_cast<std::uint8_t>(i));
    b7_.disegna(t, SX + 520, foglio_banco::Y_PALETTE, "PALETTE «12»", blocco::NERI + 5);
    y = foglio_banco::Y_PALETTE + 16;
    for (const auto& r : d.righe) {
        if (y > fondo(TAVOLA) - 12) break;
        b7_.disegna(t, SX, y, r, blocco::NERI + 7);
        y += 11;
    }
}

}  // namespace prizrak
