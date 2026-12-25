#include "foglio_carta.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "luoghi.hpp"
#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {
constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
}

FoglioCarta::Tinte FoglioCarta::tinte_da(const Palette& p) {
    const auto vicino = [&](int r, int g, int b) {
        int meglio = 0;
        long minimo = 1L << 40;
        for (int i = 0; i < blocco::RISERVATI; ++i) {
            const auto c = p.rgb(i);
            const long d = (c[0] - r) * (c[0] - r) + (c[1] - g) * (c[1] - g) + (c[2] - b) * (c[2] - b);
            if (d < minimo) minimo = d, meglio = i;
        }
        return static_cast<std::uint8_t>(meglio);
    };
    Tinte t{};
    t.carta = vicino(238, 232, 214), t.ombra = vicino(222, 214, 194), t.ombra_forte = vicino(206, 198, 176);
    t.prato = vicino(226, 230, 192), t.prato_ombra = vicino(208, 214, 174);
    t.bosco = vicino(196, 218, 170), t.bosco_ombra = vicino(168, 198, 144), t.bosco_bordo = vicino(130, 168, 108);
    t.acqua = vicino(164, 206, 228), t.acqua_linea = vicino(58, 112, 180);
    t.citta = vicino(240, 200, 146), t.citta_scura = vicino(186, 112, 66), t.industria = vicino(198, 186, 178), t.industria_bordo = vicino(96, 96, 96);
    t.roccia = vicino(208, 198, 182), t.curva = vicino(202, 166, 128), t.curva_forte = vicino(146, 98, 58), t.nero = vicino(30, 30, 30);
    return t;
}

bool FoglioCarta::prepara(const VistaCarta& v, const Terreno& ter, const Luoghi& luoghi, const Tinte& ti, bool rilievo, bool rete, double curve_m) {
    const Rettangolo& r = v.area();
    const double scala = v.scala();
    const int W = r.w + 2 * MARGINE, H = r.h + 2 * MARGINE;
    if (scala_ == scala && w_ == W && h_ == H && rilievo_ == rilievo && rete_ == rete && curve_ == curve_m && std::abs(v.cx() - cx_) <= MARGINE * scala && std::abs(v.cy() - cy_) <= MARGINE * scala)
        return false;
    scala_ = scala, w_ = W, h_ = H, rilievo_ = rilievo, rete_ = rete, curve_ = curve_m;
    cx_ = v.cx(), cy_ = v.cy();
    const auto mondo_x = [&](double px) { return cx_ + (px - W / 2.0) * scala; };
    const auto mondo_y = [&](double py) { return cy_ - (py - H / 2.0) * scala; };
    // Ogni pixel riassume le celle che copre, invece di prenderne una a caso: da lontano un fiume resta un fiume e un bosco non diventa polvere
    const double lato = ter.lato(), x0 = ter.x(0) - lato / 2.0, y0 = ter.y(0) + lato / 2.0;
    const int n = std::clamp(static_cast<int>(std::lround(scala / lato)), 1, 9), m = n >= 6 ? 2 : std::clamp(n, 1, 3), passo = n >= 6 ? 2 : 1;
    const std::size_t celle = static_cast<std::size_t>(W) * H;
    enum : int { CAMPI, PRATO, BOSCO, ACQUA, ABITATO, INDUSTRIA, ROCCIA };
    std::vector<std::int8_t> classe(celle);
    std::vector<float> quota(celle);
    for (int py = 0; py < H; ++py)
        for (int px = 0; px < W; ++px) {
            const double x = mondo_x(px + 0.5), y = mondo_y(py + 0.5);
            const int c0 = static_cast<int>((x - x0) / lato) - n / 2, r0 = static_cast<int>((y0 - y) / lato) - n / 2;
            int conta[8] = {};
            int tot = 0;
            for (int j = 0; j < n; j += passo)
                for (int i = 0; i < n; i += passo, ++tot)
                    ++conta[std::clamp(static_cast<int>(ter.suolo_cella(std::clamp(c0 + i, 0, ter.colonne() - 1), std::clamp(r0 + j, 0, ter.righe() - 1))), 0, 7)];
            const int boschi = conta[static_cast<int>(Suolo::latifoglie)] + conta[static_cast<int>(Suolo::conifere)];
            const int abitato = conta[static_cast<int>(Suolo::abitato)], industria = conta[static_cast<int>(Suolo::industria)];
            // l'acqua conta anche se è poca, perché i fiumi sono stretti, ma più si è lontani più ne serve: restano i fiumi grandi. Lo stesso per gli abitati
            const int soglia_acqua = n >= 5 ? 4 : n >= 2 ? 6 : 8, soglia_abitato = n >= 5 ? 2 : 3;
            int k = CAMPI;
            if (conta[static_cast<int>(Suolo::acqua)] * soglia_acqua >= tot) k = ACQUA;
            else if ((abitato + industria) * soglia_abitato >= tot) k = industria > abitato ? INDUSTRIA : ABITATO;
            else if (boschi * 2 >= tot) k = BOSCO;
            else if (conta[static_cast<int>(Suolo::roccia)] * 2 >= tot) k = ROCCIA;
            else if (conta[static_cast<int>(Suolo::prati)] * 2 >= tot) k = PRATO;
            classe[static_cast<std::size_t>(py) * W + px] = static_cast<std::int8_t>(k);
            double somma = 0.0;
            for (int j = 0; j < m; ++j)
                for (int i = 0; i < m; ++i) somma += ter.quota(x + (i - (m - 1) / 2.0) * scala / m, y + (j - (m - 1) / 2.0) * scala / m);
            quota[static_cast<std::size_t>(py) * W + px] = static_cast<float>(somma / (m * m));
        }
    // da lontano si generalizza, come fa un cartografo: un pixel solo in mezzo a un'altra tinta se ne va, l'acqua resta. E il rilievo si liscia: il modello
    // di superficie comprende le chiome, che alle curve fanno solo rumore
    if (n >= 2) {
        const std::vector<std::int8_t> prima = classe;
        for (int py = 1; py + 1 < H; ++py)
            for (int px = 1; px + 1 < W; ++px) {
                const std::size_t i = static_cast<std::size_t>(py) * W + px;
                if (prima[i] == ACQUA) continue;
                int conta[7] = {};
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) ++conta[prima[static_cast<std::size_t>(py + dy) * W + px + dx]];
                conta[ACQUA] = 0;
                const int meglio = static_cast<int>(std::max_element(conta, conta + 7) - conta);
                if (conta[prima[i]] <= 2) classe[i] = static_cast<std::int8_t>(meglio);
            }
    }
    for (int passata = 0; passata < 2; ++passata) {
        const std::vector<float> prima = quota;
        for (int py = 0; py < H; ++py)
            for (int px = 0; px < W; ++px) {
                float somma = 0.0f;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) somma += prima[static_cast<std::size_t>(std::clamp(py + dy, 0, H - 1)) * W + std::clamp(px + dx, 0, W - 1)];
                quota[static_cast<std::size_t>(py) * W + px] = somma / 9.0f;
            }
    }
    const auto cl = [&](int px, int py) { return classe[static_cast<std::size_t>(std::clamp(py, 0, H - 1)) * W + std::clamp(px, 0, W - 1)]; };
    const auto qu = [&](int px, int py) { return static_cast<double>(quota[static_cast<std::size_t>(std::clamp(py, 0, H - 1)) * W + std::clamp(px, 0, W - 1)]); };
    const double forza = 2.0 + scala / 120.0;
    pix_.assign(celle, ti.carta);
    abitato_.assign(retino_tela_ && n <= 2 ? celle : 0, 0);
    citta_scura_ = ti.citta_scura;
    for (int py = 0; py < H; ++py)
        for (int px = 0; px < W; ++px) {
            const int k = cl(px, py);
            const double pendenza = ((qu(px - 1, py) - qu(px + 1, py)) + (qu(px, py - 1) - qu(px, py + 1))) / (2.0 * scala);
            // luce da nord-ovest: i versanti verso sud-est prendono il retino
            const double ombra = rilievo ? std::clamp(pendenza * forza, 0.0, 1.0) : 0.0;
            const int soglia = BAYER4[py & 3][px & 3];
            const bool retino = ombra * 16.0 > soglia + 0.5, forte = ombra * 8.0 > soglia + 1.0;
            std::uint8_t c = forte ? ti.ombra_forte : retino ? ti.ombra : ti.carta;
            const bool bordo = cl(px - 1, py) != k || cl(px + 1, py) != k || cl(px, py - 1) != k || cl(px, py + 1) != k;
            switch (k) {
                case BOSCO:
                    c = retino ? ti.bosco_ombra : ti.bosco;
                    if (bordo && (px + py) % 2 == 0) c = ti.bosco_bordo;
                    break;
                case PRATO: c = retino ? ti.prato_ombra : ti.prato; break;
                case ACQUA: c = bordo ? ti.acqua_linea : ti.acqua; break;
                case ABITATO:
                    if (!abitato_.empty()) {
                        c = bordo ? ti.citta_scura : ti.citta;
                        abitato_[static_cast<std::size_t>(py) * W + px] = !bordo;
                        break;
                    }
                    c = bordo || (n <= 2 && (px % 3 == 0 || py % 3 == 0) && (px + py) % 2 == 0) ? ti.citta_scura : ti.citta;
                    break;
                case INDUSTRIA: c = bordo ? ti.industria_bordo : ti.industria; break;
                case ROCCIA: c = ti.roccia; break;
                default: break;
            }
            // le curve: dove sono troppo fitte resta la quinta; niente sull'acqua e negli abitati, dove coprirebbero quel che serve
            if (rilievo && k != ACQUA && k != ABITATO && k != INDUSTRIA && px + 1 < W && py + 1 < H) {
                const double q = qu(px, py), qd = qu(px + 1, py), qb = qu(px, py + 1);
                const auto salti = [&](double p) { return std::max(std::abs(std::floor(q / p) - std::floor(qd / p)), std::abs(std::floor(q / p) - std::floor(qb / p))); };
                if (salti(curve_m * 5.0) >= 1.0) c = ti.curva_forte;
                else if (salti(curve_m) == 1.0) c = ti.curva;
            }
            pix_[static_cast<std::size_t>(py) * W + px] = c;
        }
    // la rete sopra il fondo: i fiumi grandi, che da lontano la griglia spezza; le ferrovie nere; le autostrade a doppio bordo con l'interno arancio (TM 30-548)
    if (rete) {
        const auto punto_a = [&](int px, int py, std::uint8_t c) {
            if (px < 0 || py < 0 || px >= W || py >= H) return;
            pix_[static_cast<std::size_t>(py) * W + px] = c;
            if (!abitato_.empty()) abitato_[static_cast<std::size_t>(py) * W + px] = 0;
        };
        const double vx0 = mondo_x(0), vx1 = mondo_x(W), vy0 = mondo_y(H), vy1 = mondo_y(0);
        const auto a_pixel = [&](const std::array<double, 2>& p, int& px, int& py) {
            px = static_cast<int>(std::lround(W / 2.0 + (p[0] - cx_) / scala));
            py = static_cast<int>(std::lround(H / 2.0 - (p[1] - cy_) / scala));
        };
        const auto per_genere = [&](LineaCarta::Genere g, auto&& punto) {
            int lungo = 0;   // i pixel fatti lungo la linea: il tratteggio segue lei, non la griglia
            for (const LineaCarta& l : luoghi.rete()) {
                if (l.genere != g || l.x1 < vx0 || l.x0 > vx1 || l.y1 < vy0 || l.y0 > vy1) continue;
                for (std::size_t i = 1; i < l.punti.size(); ++i) {
                    int ax, ay, bx, by;
                    a_pixel(l.punti[i - 1], ax, ay);
                    a_pixel(l.punti[i], bx, by);
                    const int passi = std::max({std::abs(bx - ax), std::abs(by - ay), 1});
                    for (int s = 0; s <= passi; ++s) punto(ax + (bx - ax) * s / passi, ay + (by - ay) * s / passi, lungo++);
                }
            }
        };
        if (n >= 3) per_genere(LineaCarta::Genere::fiume, [&](int px, int py, int) { punto_a(px, py, ti.acqua_linea); });
        // a tutto il teatro le ferrovie sono troppe e sporcano: si vedono da ×2 in su, intere. Solo da molto vicino, dove c'è posto, con la tacca chiara dei fogli veri
        if (n < 5) per_genere(LineaCarta::Genere::ferrovia, [&](int px, int py, int i) { punto_a(px, py, n == 1 && i % 8 >= 6 ? ti.carta : ti.nero); });
        // le statali: una riga arancio scuro, da ×2 in su; da vicino un filo più grosso
        if (n < 5) per_genere(LineaCarta::Genere::statale, [&](int px, int py, int) {
            punto_a(px, py, ti.citta_scura);
            if (n == 1) punto_a(px + 1, py, ti.citta_scura);
        });
        // gli elettrodotti: un filo a tratti, solo da vicino
        if (n <= 2) per_genere(LineaCarta::Genere::elettrodotto, [&](int px, int py, int i) { if (i % 6 < 3) punto_a(px, py, ti.nero); });
        const bool larga = n <= 3;
        if (larga) per_genere(LineaCarta::Genere::autostrada, [&](int px, int py, int) {
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) punto_a(px + dx, py + dy, ti.nero);
        });
        per_genere(LineaCarta::Genere::autostrada, [&](int px, int py, int) { punto_a(px, py, larga ? ti.citta : ti.citta_scura); });
    }
    // le cime: la più alta di ogni riquadro di 56 pixel, se lo è davvero per 10 pixel attorno
    cime_.clear();
    constexpr int RIQUADRO = 56, ATTORNO = 10;
    for (int ry = 0; ry + RIQUADRO / 2 < H; ry += RIQUADRO)
        for (int rx = 0; rx + RIQUADRO / 2 < W; rx += RIQUADRO) {
            int mx = -1, my = -1;
            double alta = -1e9;
            for (int py = ry; py < std::min(ry + RIQUADRO, H); ++py)
                for (int px = rx; px < std::min(rx + RIQUADRO, W); ++px)
                    if (qu(px, py) > alta) alta = qu(px, py), mx = px, my = py;
            bool vera = mx > 2 && my > 8 && mx + 28 < W && my + 8 < H;
            for (int py = my - ATTORNO; vera && py <= my + ATTORNO; py += 2)
                for (int px = mx - ATTORNO; vera && px <= mx + ATTORNO; px += 2) vera = qu(px, py) <= alta;
            if (vera) cime_.push_back({mondo_x(mx + 0.5), mondo_y(my + 0.5), static_cast<int>(std::lround(alta))});
        }
    return true;
}

void FoglioCarta::disegna(Tela& t, const VistaCarta& v) const {
    const Rettangolo& r = v.area();
    const int ox = std::clamp(MARGINE + static_cast<int>(std::lround((v.cx() - cx_) / scala_)), 0, 2 * MARGINE);
    const int oy = std::clamp(MARGINE + static_cast<int>(std::lround((cy_ - v.cy()) / scala_)), 0, 2 * MARGINE);
    for (int py = 0; py < r.h; ++py) std::copy_n(pix_.begin() + static_cast<std::ptrdiff_t>(py + oy) * w_ + ox, r.w, t.riga(r.y + py) + r.x);
    if (abitato_.empty()) return;
    for (int y = r.y; y < r.y + r.h; ++y) {
        const std::uint8_t* m = abitato_.data() + static_cast<std::ptrdiff_t>(y - r.y + oy) * w_ + ox;
        std::uint8_t* riga = t.riga(y);
        for (int x = r.x; x < r.x + r.w; ++x)
            if (m[x - r.x] && (x % 3 == 0 || y % 3 == 0) && (x + y) % 2 == 0) riga[x] = citta_scura_;
    }
}

void scrivi_con_alone(Tela& t, const Carattere& f, int x, int y, const std::string& testo, std::uint8_t colore, std::uint8_t alone) {
    // otto vicini e i quattro a due pixel: sui boschi e sulle curve un bordo di un pixel non basta
    for (const auto& o : {std::array<int, 2>{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}, {-2, 0}, {2, 0}, {0, -2}, {0, 2}}) f.disegna(t, x + o[0], y + o[1], testo, alone);
    f.disegna(t, x, y, testo, colore);
}

}  // namespace prizrak
