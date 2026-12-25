#pragma once
// La carta dei fogli prima del volo (nodo 114): fogli con la grana e il bordo, graffette, puntine, timbri, bottoni di cartoncino, schede col taglio. La luce
// viene dall'alto a sinistra; i retini sono fermi sulla griglia dello schermo (docs/14 §4). Solo disegno, sulla palette della carta.
//
// Ogni foglio e ogni bottone si dichiara alla spia delle scritte (grafica/caratteri.hpp), che di serie è spenta: così le prove sanno su che cosa sta una riga.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "disegno_modello.hpp"
#include "grafica/caratteri.hpp"
#include "tavolo.hpp"

namespace prizrak::fogli {

// le rampe delle spille, che la carta ha dalla 1.10.0: qui sono graffette, puntine, viti
inline constexpr int OTTONE = 164, ACCIAIO = 172, RAME = 180, SMALTO_ROSSO = 188, SMALTO_BLU = 193, SMALTO_VERDE = 198;

inline std::uint8_t tinta8(int k) { return static_cast<std::uint8_t>(k); }
// un gradino di una rampa col retino: v = 3,4 dà il gradino 3 e, quattro punti su dieci, il 4
inline std::uint8_t sfuma(int x, int y, int base, double v, int minimo, int massimo) {
    const int k = static_cast<int>(std::floor(v + (BAYER4[y & 3][x & 3] + 0.5) / 16.0));
    return tinta8(base + std::clamp(k, minimo, massimo));
}

// l'ombra sul legno: piena sotto il foglio, a retino dove si spegne
// `sopra`: il colore più scuro di quel che c'è sotto, il legno o un altro foglio
inline void ombra(Tela& t, const Rettangolo& r, int quanto = 5, int sopra = tinta::LEGNO + 1) {
    for (int y = r.y + quanto; y < r.y + r.h + quanto + 2; ++y)
        for (int x = r.x + quanto; x < r.x + r.w + quanto + 2; ++x) {
            if (x < r.x + r.w && y < r.y + r.h) continue;
            if (x < 0 || y < 0 || x >= t.larghezza() || y >= t.altezza()) continue;
            const int fuori = std::max(x - (r.x + r.w + quanto - 1), y - (r.y + r.h + quanto - 1));
            if (fuori > 0 && BAYER4[y & 3][x & 3] >= 12 - 5 * fuori) continue;
            t.pixel(x, y, tinta8(sopra + (fuori > 0 ? 1 : 0)));
        }
}

enum class Carta { liscia, macchina, millimetrata, quadretti, cartoncino };

// Un foglio: `chiaro` è il gradino di mezzo (13 la carta comune). La luce scende di mezzo gradino dall'angolo in alto a sinistra a quello in basso a destra
inline void foglio(Tela& t, const Rettangolo& r, double chiaro, Carta carta = Carta::liscia, std::uint64_t seme = 1, bool su_carta = false) {
    if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
    ombra(t, r, su_carta ? 2 : carta == Carta::cartoncino ? 4 : 5, su_carta ? tinta::FOGLIO + 8 : tinta::LEGNO + 1);
    // lo stesso foglio si ridisegna a ogni fotogramma: la grana si conta una volta sola, e poi si copia
    struct Pronto {
        Rettangolo r;
        double chiaro;
        Carta carta;
        std::uint64_t seme;
        std::vector<std::uint8_t> pix;
    };
    static thread_local std::vector<Pronto> pronti;
    for (const Pronto& p : pronti)
        if (p.r.x == r.x && p.r.y == r.y && p.r.w == r.w && p.r.h == r.h && p.chiaro == chiaro && p.carta == carta && p.seme == seme) {
            for (int y = 0; y < r.h; ++y) std::copy_n(p.pix.begin() + static_cast<std::ptrdiff_t>(y) * r.w, r.w, t.riga(r.y + y) + r.x);
            return;
        }
    for (int y = r.y; y < r.y + r.h; ++y) {
        std::uint8_t* riga = t.riga(y);
        for (int x = r.x; x < r.x + r.w; ++x) {
            const double giu = static_cast<double>(x - r.x) / r.w * 0.35 + static_cast<double>(y - r.y) / r.h * 0.45;
            double v = chiaro + 0.35 - giu;
            const double g = rumore(static_cast<std::uint64_t>(x - r.x), static_cast<std::uint64_t>(y - r.y), seme * 131 + 7);
            if (carta == Carta::macchina) v += g < 0.035 ? -1.0 : g > 0.985 ? 0.8 : 0.0;        // carta povera: le fibre
            else if (carta == Carta::cartoncino) v += g < 0.012 ? -0.8 : 0.0;
            else v += g < 0.006 ? -0.8 : 0.0;
            riga[x] = sfuma(x, y, tinta::FOGLIO, v, 6, 15);
        }
    }
    if (carta == Carta::millimetrata || carta == Carta::quadretti) {
        const int passo = carta == Carta::millimetrata ? 4 : 8, forte = 5;
        for (int y = r.y + 4; y < r.y + r.h - 3; ++y)
            for (int x = r.x + 4; x < r.x + r.w - 3; ++x) {
                const int gx = (x - r.x) / passo, gy = (y - r.y) / passo;
                const bool vx = (x - r.x) % passo == 0, vy = (y - r.y) % passo == 0;
                if (!vx && !vy) continue;
                const bool g = (vx && gx % forte == 0) || (vy && gy % forte == 0);
                if (g || ((x + y) & 1) == 0) t.pixel(x, y, tinta8(tinta::FOGLIO + (g ? 10 : 11)));
            }
    }
    // il taglio: il filo di luce sopra e a sinistra, quello scuro sotto e a destra
    t.linea_orizzontale(r.x, r.x + r.w - 1, r.y, tinta8(tinta::FOGLIO + 15));
    t.linea_verticale(r.x, r.y, r.y + r.h - 1, tinta8(tinta::FOGLIO + 15));
    t.linea_orizzontale(r.x + 1, r.x + r.w - 1, r.y + r.h - 1, tinta8(tinta::FOGLIO + 8));
    t.linea_verticale(r.x + r.w - 1, r.y + 1, r.y + r.h - 1, tinta8(tinta::FOGLIO + 9));
    if (pronti.size() >= 16) pronti.erase(pronti.begin());
    Pronto p{r, chiaro, carta, seme, std::vector<std::uint8_t>(static_cast<std::size_t>(r.w) * r.h)};
    for (int y = 0; y < r.h; ++y) std::copy_n(t.riga(r.y + y) + r.x, r.w, p.pix.begin() + static_cast<std::ptrdiff_t>(y) * r.w);
    pronti.push_back(std::move(p));
}

// una piega: il filo in luce e quello in ombra, col retino che si spegne ai lati
inline void piega_verticale(Tela& t, const Rettangolo& r, int x) {
    for (int y = r.y + 1; y < r.y + r.h - 1; ++y) {
        if (BAYER4[y & 3][x & 3] < 12) t.pixel(x, y, tinta8(tinta::FOGLIO + 15));
        if (BAYER4[y & 3][(x + 1) & 3] < 9) t.pixel(x + 1, y, tinta8(tinta::FOGLIO + 10));
        if (BAYER4[y & 3][(x + 2) & 3] < 4) t.pixel(x + 2, y, tinta8(tinta::FOGLIO + 11));
    }
}
inline void piega_orizzontale(Tela& t, const Rettangolo& r, int y) {
    for (int x = r.x + 1; x < r.x + r.w - 1; ++x) {
        if (BAYER4[y & 3][x & 3] < 12) t.pixel(x, y, tinta8(tinta::FOGLIO + 15));
        if (BAYER4[(y + 1) & 3][x & 3] < 9) t.pixel(x, y + 1, tinta8(tinta::FOGLIO + 10));
        if (BAYER4[(y + 2) & 3][x & 3] < 4) t.pixel(x, y + 2, tinta8(tinta::FOGLIO + 11));
    }
}

// i due buchi del raccoglitore: si vede il legno, col bordo in ombra
inline void foro(Tela& t, int cx, int cy) {
    for (int y = -4; y <= 4; ++y)
        for (int x = -4; x <= 4; ++x) {
            const int d = x * x + y * y;
            if (d > 18) continue;
            t.pixel(cx + x, cy + y, d > 11 ? (x + y < 0 ? tinta8(tinta::FOGLIO + 4) : tinta8(tinta::FOGLIO + 15)) : tinta8(tinta::LEGNO + (x + y < -1 ? 1 : 4)));
        }
}

// la graffetta d'acciaio, a cavallo del bordo di sopra: due giri di filo, il lume a sinistra
inline void graffetta(Tela& t, int x, int y) {
    const auto filo = [&](int dx, int dy, int c) { t.pixel(x + dx, y + dy, tinta8(c)); };
    for (const int ombra : {1, 0}) {
        const auto tratto = [&](int dx, int da, int a, int luce) {
            for (int k = da; k <= a; ++k)
                if (ombra) { if (y + k > 0) filo(dx + 2, k + 1, tinta::FOGLIO + 7); }
                else filo(dx, k, ACCIAIO + luce), filo(dx + 1, k, ACCIAIO + luce - 3);
        };
        tratto(0, 3, 22, 7), tratto(9, 3, 25, 6), tratto(3, 7, 25, 6), tratto(6, 7, 19, 7);
        if (ombra) continue;
        // i gomiti: in alto il giro grande, a metà il piccolo, in basso il ritorno
        for (int k = 2; k <= 8; ++k) filo(k, 0, ACCIAIO + 7), filo(k, 1, ACCIAIO + 4);
        filo(1, 1, ACCIAIO + 7), filo(1, 2, ACCIAIO + 7), filo(9, 1, ACCIAIO + 5), filo(9, 2, ACCIAIO + 5);
        for (int k = 4; k <= 6; ++k) filo(k, 5, ACCIAIO + 7), filo(k, 6, ACCIAIO + 3);
        for (int k = 4; k <= 9; ++k) filo(k, 26, ACCIAIO + 5), filo(k, 27, ACCIAIO + 2);
    }
}

// una puntina smaltata, vista dall'alto: il lume a sinistra in alto e l'ombra corta
inline void puntina(Tela& t, int cx, int cy, int smalto = SMALTO_ROSSO) {
    for (int y = -5; y <= 5; ++y)
        for (int x = -5; x <= 5; ++x)
            if (x * x + y * y <= 26 && BAYER4[(cy + y + 3) & 3][(cx + x + 3) & 3] < 11) t.pixel(cx + x + 3, cy + y + 3, tinta8(tinta::FOGLIO + 6));
    for (int y = -5; y <= 5; ++y)
        for (int x = -5; x <= 5; ++x) {
            const double d = std::sqrt(static_cast<double>(x * x + y * y));
            if (d > 5.2) continue;
            const double luce = (-(x + y) * 0.32 + 2.0) - (d > 4.2 ? 1.3 : 0.0) + (d < 2.4 ? 0.4 : 0.0);
            t.pixel(cx + x, cy + y, sfuma(cx + x, cy + y, smalto, luce, 0, 4));
        }
    t.pixel(cx - 2, cy - 2, tinta8(ACCIAIO + 7)), t.pixel(cx - 1, cy - 2, tinta8(ACCIAIO + 6));
}

// un timbro a doppia cornice, dove l'inchiostro non prende dappertutto; restituisce il suo rettangolo. `x` è il bordo destro
inline Rettangolo timbro(Tela& t, const Carattere& f, int x, int y, const std::string& testo, int inchiostro = tinta::PENNA + 1, std::uint64_t seme = 5) {
    const int l = f.misura(testo) + 16;
    const Rettangolo r{x - l, y, l, 30};
    std::vector<std::uint8_t> sotto(static_cast<std::size_t>(r.w) * r.h);
    for (int j = 0; j < r.h; ++j)
        for (int i = 0; i < r.w; ++i) sotto[static_cast<std::size_t>(j) * r.w + i] = t.at(r.x + i, r.y + j);
    t.cornice(r.x, r.y, r.w, r.h, tinta8(inchiostro));
    t.cornice(r.x + 2, r.y + 2, r.w - 4, r.h - 4, tinta8(inchiostro));
    f.disegna(t, r.x + r.w / 2, r.y + 8, testo, tinta8(inchiostro), Allinea::centro);
    for (int j = 0; j < r.h; ++j)
        for (int i = 0; i < r.w; ++i)
            if (t.at(r.x + i, r.y + j) == inchiostro) {
                const double q = rumore(static_cast<std::uint64_t>(i), static_cast<std::uint64_t>(j), seme) + 0.10 * std::sin(i / 23.0 + j / 9.0 + static_cast<double>(seme));
                if (q < 0.16) t.pixel(r.x + i, r.y + j, sotto[static_cast<std::size_t>(j) * r.w + i]);
                else if (q < 0.30) t.pixel(r.x + i, r.y + j, tinta8(inchiostro + 1));
            }
    return r;
}

// Un bottone: un cartellino in rilievo sul foglio. `acceso`: premuto o scelto
inline void bottone(Tela& t, const Carattere& f, const Rettangolo& r, const std::string& testo, int colore = tinta::S_NERO, bool acceso = false) {
    if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
    for (int y = r.y; y < r.y + r.h; ++y)
        for (int x = r.x; x < r.x + r.w; ++x) t.pixel(x, y, sfuma(x, y, tinta::FOGLIO, (acceso ? 12.2 : 15.2) - 1.6 * (y - r.y) / std::max(r.h - 1, 1), 9, 15));
    t.linea_orizzontale(r.x + 2, r.x + r.w, r.y + r.h, tinta8(tinta::FOGLIO + 7));
    t.linea_verticale(r.x + r.w, r.y + 2, r.y + r.h, tinta8(tinta::FOGLIO + 7));
    t.cornice(r.x, r.y, r.w, r.h, tinta8(colore));
    t.linea_orizzontale(r.x + 1, r.x + r.w - 2, r.y + 1, tinta8(tinta::FOGLIO + 15));
    f.disegna(t, r.x + r.w / 2, r.y + (r.h - 7) / 2, testo, tinta8(colore), Allinea::centro);
}

// la riga scelta di una lista: carta più chiara e il riquadro a matita rossa, coi due angoli ripassati
inline void riga_scelta(Tela& t, const Rettangolo& r) {
    t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta8(tinta::FOGLIO + 15));
    t.cornice(r.x, r.y, r.w, r.h, tinta8(tinta::MATITA_ROSSA));
    for (int k = 0; k < 5; ++k) t.pixel(r.x + 1 + k, r.y + 1, tinta8(tinta::MATITA_ROSSA + 1)), t.pixel(r.x + r.w - 2 - k, r.y + r.h - 2, tinta8(tinta::MATITA_ROSSA + 1));
}

// un disegno del modello sul foglio: la vernice d'acciaio all'acquerello, a retino, gli spigoli a matita e il contorno a china
inline void stendi(Tela& t, const DisegnoModello& d, int x0, int y0, int base, double scuro, double chiaro, int minimo, int massimo, int spigolo, int contorno, bool specchia = false) {
    for (int y = 0; y < d.h; ++y)
        for (int x = 0; x < d.w; ++x) {
            const int xx = specchia ? d.w - 1 - x : x;
            const std::uint8_t l = d.a(xx, y);
            if (!l) continue;
            const std::uint8_t s = d.tratto(xx, y);
            t.pixel(x0 + x, y0 + y, s == 2 ? tinta8(contorno) : s == 1 ? tinta8(spigolo) : sfuma(x0 + x, y0 + y, base, scuro + (chiaro - scuro) * l / 255.0, minimo, massimo));
        }
}

// un titolo di sezione col filo fino al bordo
inline void sezione(Tela& t, const Carattere& f, int x, int y, int x1, const std::string& testo, int colore = tinta::MATITA_ROSSA) {
    const int fine = f.disegna(t, x, y, testo, tinta8(colore));
    for (int k = fine + 4; k < x1; ++k)
        if ((k & 1) == 0) t.pixel(k, y + 4, tinta8(tinta::GRAFITE + 1));
}

// a capo sulla larghezza vera del carattere, a parole intere; le continuazioni rientrano di `rientro` spazi
inline std::vector<std::string> a_capo_punti(const Carattere& f, const std::string& testo, int larghezza, int rientro = 0) {
    std::vector<std::string> out;
    std::string riga;
    bool vuota = true;
    for (std::size_t p = 0; p <= testo.size();) {
        const std::size_t q = std::min(testo.find(' ', p), testo.size());
        const std::string parola = testo.substr(p, q - p);
        p = q + 1;
        if (parola.empty()) continue;
        const std::string prova = vuota ? riga + parola : riga + " " + parola;
        if (!vuota && f.misura(prova) > larghezza) {
            out.push_back(riga);
            riga = std::string(static_cast<std::size_t>(rientro), ' ') + parola;
        } else {
            riga = prova;
        }
        vuota = false;
    }
    if (!vuota) out.push_back(riga);
    return out;
}

// la riga tagliata coi puntini, a caratteri interi, se non sta in `larghezza`
inline std::string entro(const Carattere& f, std::string s, int larghezza) {
    if (f.misura(s) <= larghezza) return s;
    while (!s.empty() && f.misura(s + "...") > larghezza) {
        while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back();
        if (!s.empty()) s.pop_back();
    }
    return s + "...";
}

inline std::string maiuscole(std::string s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c >= 'a' && c <= 'z') s[i] = static_cast<char>(c - 32);
        else if (c == 0xC3 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) >= 0xA0 && static_cast<unsigned char>(s[i + 1]) != 0xB7) s[i + 1] = static_cast<char>(static_cast<unsigned char>(s[i + 1]) - 0x20);
    }
    return s;
}

}  // namespace prizrak::fogli
