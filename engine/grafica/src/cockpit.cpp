#include "grafica/cockpit.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <limits>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

namespace prizrak {

// Porto in C++ di tools/stile/tavola3_cockpit.py (piano alto, tettuccio, fuori della tavola 3), pannelli.py (comandi
// di pannello, F7, F8, F9) e concept_torretta.py (vista sensore, tavola C4). Le coordinate sono quelle delle tavole,
// riferite alle zone del telaio: spostando una zona nel file dati si sposta il suo pannello.

namespace {

using namespace blocco;

constexpr int ROSSO = 0, GIALLO = 1, VERDE = 2;
constexpr int SPENTO = 0, ACCESO = 2, ALONE = 3;
constexpr int spia(int colore, int stato) { return SPIE + colore * 4 + stato; }

// pannelli.py
constexpr int CREMA = NERI + 7, OMBRA = SUKHOI, LINEA_GRUPPO = NERI + 6;
constexpr int ARANCIO = spia(GIALLO, ACCESO);

constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
constexpr double PI = 3.14159265358979323846;
constexpr double rad(double g) { return g * PI / 180.0; }
// Arrotondamento al pari come round() di Python: stessi pixel delle tavole
int arr(double v) { return static_cast<int>(std::nearbyint(v)); }
std::uint8_t u8(int c) { return static_cast<std::uint8_t>(c); }

// Numero con la virgola decimale
std::string numero(double v, int decimali) {
    if (std::abs(v) < 0.5 * std::pow(10.0, -decimali)) v = 0.0;
    char b[32];
    std::snprintf(b, sizeof b, "%.*f", decimali, v);
    std::string s = b;
    std::replace(s.begin(), s.end(), '.', ',');
    return s;
}
std::string intero(double v) { return std::to_string(static_cast<long>(std::lround(v))); }

// Tabella delle rampe della scena (palette.py, tab()): rampa del disegno originale e gradino da 0 a 15 → indice
int tab(int rampa, int gradino) {
    // bosco, prato, roccia, sabbia, neve, acqua (12 gradini), cemento (8), metallo = vernice grigio-blu (8)
    constexpr int BASE[8] = {BOSCO, PRATO, ROCCIA, SABBIA, NEVE, ACQUA, CEMENTO, CEMENTO + 8 + 8};
    constexpr int GRADINI[8] = {12, 12, 12, 12, 12, 12, 8, 8};
    return BASE[rampa] + arr(gradino * (GRADINI[rampa] - 1) / 15.0);
}

std::int64_t hash_campo(std::int64_t a, std::int64_t b) {
    const auto mul = [](std::int64_t x, std::int64_t k) {
        return static_cast<std::int64_t>(static_cast<std::uint64_t>(x) * static_cast<std::uint64_t>(k));
    };
    const std::int64_t h = mul(a, 73856093) ^ mul(b, 19349663);
    return mul(h ^ (h >> 13), 1274126177) & 0x7fffffff;
}

// un numero fra 0 e 1 che viene solo dal punto e dal seme
double grana(int x, int y, int seme) { return static_cast<double>(hash_campo(x + seme * 7919 + 13, y + seme * 104729 + 7) % 100000) / 100000.0; }
bool retino(int x, int y, double f) { return BAYER4[y & 3][x & 3] < f * 16.0; }

struct Fonti {
    const Carattere &b7, &b10, &cifre5, &fos;
};

using Punti = std::vector<std::pair<double, double>>;

// Le primitive di tools/stile/tela.py sopra la Tela del motore
class Pennello {
public:
    Pennello(Tela& t, const Fonti& fonti) : t_(t), f(fonti) {}

    void punto(int x, int y, int c) { t_.pixel(x, y, u8(c)); }
    void linea(double xa, double ya, double xb, double yb, int c) { t_.linea(arr(xa), arr(ya), arr(xb), arr(yb), u8(c)); }
    void spezzata(const Punti& p, int c) {
        for (std::size_t i = 1; i < p.size(); ++i) linea(p[i - 1].first, p[i - 1].second, p[i].first, p[i].second, c);
    }
    void riempi(int x, int y, int w, int h, int c) {
        if (w > 0 && h > 0) t_.rettangolo_pieno(x, y, w, h, u8(c));
    }
    void cornice(int x, int y, int w, int h, int c) { t_.cornice(x, y, w, h, u8(c)); }
    // Pannello in rilievo, luce dall'alto a sinistra
    void smusso(int x, int y, int w, int h, int chiaro, int scuro, int fondo = -1) {
        if (fondo >= 0) riempi(x, y, w, h, fondo);
        linea(x, y, x + w - 1, y, chiaro);
        linea(x, y, x, y + h - 1, chiaro);
        linea(x, y + h - 1, x + w - 1, y + h - 1, scuro);
        linea(x + w - 1, y, x + w - 1, y + h - 1, scuro);
    }
    // Vite a testa piatta di 3×3 px
    void vite(int x, int y, int chiaro, int scuro, int taglio) {
        punto(x, y, chiaro);
        punto(x + 1, y, chiaro);
        punto(x, y + 1, chiaro);
        punto(x + 2, y + 1, scuro);
        punto(x + 1, y + 2, scuro);
        punto(x + 2, y + 2, scuro);
        punto(x + 1, y + 1, taglio);
    }
    void cerchio(int cx, int cy, int r, int c) {
        int x = r, y = 0, d = 1 - r;
        while (x >= y) {
            const int p[8][2] = {{x, y}, {y, x}, {-y, x}, {-x, y}, {-x, -y}, {-y, -x}, {y, -x}, {x, -y}};
            for (const auto& q : p) punto(cx + q[0], cy + q[1], c);
            ++y;
            if (d < 0) {
                d += 2 * y + 1;
            } else {
                --x;
                d += 2 * (y - x) + 1;
            }
        }
    }
    void disco(int cx, int cy, int r, int c) {
        for (int yy = cy - r; yy <= cy + r; ++yy) {
            const int dy = yy - cy, q = r * r - dy * dy + r;
            const int w = q >= 0 ? static_cast<int>(std::sqrt(static_cast<double>(q))) : 0;
            riempi(cx - w, yy, 2 * w + 1, 1, c);
        }
    }
    // Riempimento a scansione, regola pari-dispari, centri dei pixel
    // Vetro colorato su quello che c'è già: dentro il poligono e dentro `r`, i pixel della matrice di Bayer sotto `soglia` (0–16) passano al livello di luce `livello`.
    // Il cielo la tabella di luce non lo tocca: lì si sale di `cielo` gradini verso lo zenit, più scuro. La matrice è quella dello schermo, la stessa delle
    // sfumature del cielo: fino alla 1.7.0 era specchiata attorno all'asse, e nelle due metà del parabrezza cadeva in fasi diverse (una giunta in mezzo)
    void tinta(const Punti& p, const Colormap& luce, int livello, int cielo, int soglia, const Rettangolo& r) {
        double ymin = p[0].second, ymax = p[0].second;
        for (const auto& q : p) ymin = std::min(ymin, q.second), ymax = std::max(ymax, q.second);
        std::vector<double> xs;
        for (int yy = std::max(static_cast<int>(std::floor(ymin)), r.y); yy <= std::min(static_cast<int>(std::ceil(ymax)), r.y + r.h - 1); ++yy) {
            const double yc = yy + 0.5;
            xs.clear();
            for (std::size_t i = 0; i < p.size(); ++i) {
                const auto& [xa, ya] = p[i];
                const auto& [xb, yb] = p[(i + 1) % p.size()];
                if ((ya <= yc && yc < yb) || (yb <= yc && yc < ya)) xs.push_back(xa + (yc - ya) * (xb - xa) / (yb - ya));
            }
            std::sort(xs.begin(), xs.end());
            for (std::size_t i = 0; i + 1 < xs.size(); i += 2) {
                const double da = std::max(std::ceil(xs[i] - 0.5), static_cast<double>(r.x)), a = std::min(std::floor(xs[i + 1] - 0.5), r.x + r.w - 1.0);
                if (a >= da) tinta_rettangolo({static_cast<int>(da), yy, static_cast<int>(a - da) + 1, 1}, luce, livello, cielo, soglia, r);
            }
        }
    }

    // La stessa tinta su un rettangolo, riga per riga senza passare dal poligono: per il vetro dell'HUD, che è a ogni fotogramma (0.78.1)
    void tinta_rettangolo(const Rettangolo& v, const Colormap& luce, int livello, int cielo, int soglia, const Rettangolo& r) {
        const int x0 = std::max({v.x, r.x, 0}), x1 = std::min({v.x + v.w, r.x + r.w, t_.larghezza()});
        const int y0 = std::max({v.y, r.y, 0}), y1 = std::min({v.y + v.h, r.y + r.h, t_.altezza()});
        for (int yy = y0; yy < y1; ++yy) {
            std::uint8_t* riga = t_.riga(yy);
            const auto& bayer = BAYER4[yy & 3];
            for (int xx = x0; xx < x1; ++xx) {
                if (bayer[xx & 3] >= soglia) continue;
                const std::uint8_t q = riga[xx];
                riga[xx] = q >= blocco::CIELO && q < blocco::CIELO + 16 ? u8(std::max<int>(q - cielo, blocco::CIELO)) : luce(livello, q);
            }
        }
    }

    // Un poligono riempito punto per punto da una funzione del punto, dentro `r`: colore(x, y)
    template <class C>
    void poligono_a_punti(const Punti& p, const Rettangolo& r, const C& colore) {
        double ymin = p[0].second, ymax = p[0].second;
        for (const auto& q : p) ymin = std::min(ymin, q.second), ymax = std::max(ymax, q.second);
        std::vector<double> xs;
        for (int yy = std::max(static_cast<int>(std::floor(ymin)), r.y); yy <= std::min(static_cast<int>(std::ceil(ymax)), r.y + r.h - 1); ++yy) {
            const double yc = yy + 0.5;
            xs.clear();
            for (std::size_t i = 0; i < p.size(); ++i) {
                const auto& [xa, ya] = p[i];
                const auto& [xb, yb] = p[(i + 1) % p.size()];
                if ((ya <= yc && yc < yb) || (yb <= yc && yc < ya)) xs.push_back(xa + (yc - ya) * (xb - xa) / (yb - ya));
            }
            std::sort(xs.begin(), xs.end());
            for (std::size_t i = 0; i + 1 < xs.size(); i += 2)
                for (int xx = std::max(static_cast<int>(std::ceil(xs[i] - 0.5)), r.x); xx <= std::min(static_cast<int>(std::floor(xs[i + 1] - 0.5)), r.x + r.w - 1); ++xx)
                    t_.pixel(xx, yy, u8(colore(xx, yy)));
        }
    }

    void poligono(const Punti& p, int c) {
        double ymin = p[0].second, ymax = p[0].second;
        for (const auto& q : p) ymin = std::min(ymin, q.second), ymax = std::max(ymax, q.second);
        std::vector<double> xs;
        // i vertici della calotta possono cadere molto fuori dallo schermo
        for (int yy = std::max(static_cast<int>(std::floor(ymin)), 0); yy <= std::min(static_cast<int>(std::ceil(ymax)), t_.altezza()); ++yy) {
            const double yc = yy + 0.5;
            xs.clear();
            for (std::size_t i = 0; i < p.size(); ++i) {
                const auto& [xa, ya] = p[i];
                const auto& [xb, yb] = p[(i + 1) % p.size()];
                if ((ya <= yc && yc < yb) || (yb <= yc && yc < ya)) xs.push_back(xa + (yc - ya) * (xb - xa) / (yb - ya));
            }
            std::sort(xs.begin(), xs.end());
            for (std::size_t i = 0; i + 1 < xs.size(); i += 2) {
                const int xa = static_cast<int>(std::ceil(xs[i] - 0.5)), xb = static_cast<int>(std::floor(xs[i + 1] - 0.5));
                riempi(xa, yy, xb - xa + 1, 1, c);
            }
        }
    }
    void tratteggio(int xa, int ya, int xb, int yb, int c, int pieno, int vuoto) {
        const int n = std::max(std::abs(xb - xa), std::abs(yb - ya));
        for (int i = 0; i <= n; ++i)
            if (i % (pieno + vuoto) < pieno) {
                const double k = n ? static_cast<double>(i) / n : 0.0;
                punto(arr(xa + (xb - xa) * k), arr(ya + (yb - ya) * k), c);
            }
    }
    void ritaglia(int x0, int y0, int x1, int y1) { t_.imposta_ritaglio({x0, y0, x1 - x0, y1 - y0}); }
    void senza_ritaglio() { t_.togli_ritaglio(); }
    // --- l'impaginazione delle scritte (0.83.1): ogni scritta dei pannelli passa di qui ---
    using Riquadro = Cockpit::RiquadroPannello;
    using Genere = Riquadro::Genere;
    std::vector<Riquadro>* riquadri = nullptr;   // dove lasciare i riquadri (Cockpit::impagina); nullptr: si disegna e basta
    bool senza_scritte = false;                  // le scritte si misurano ma non si disegnano
    int interne = 0;                             // > 0: si sta disegnando l'interno di uno strumento, e le sue cifre sono «interne»

    void apri_pannello(std::string_view zona) {
        pannello_ = zona;
        gruppo_ = -1;
    }
    // Un riquadro che non è una scritta: un gruppo, un selettore, un comando che contiene una scritta. L'indice, o −1 se non si registra
    int registra(Genere g, const Rettangolo& r, std::string_view che) {
        if (!riquadri) return -1;
        Riquadro q;
        q.genere = g, q.pannello = pannello_, q.testo = che, q.r = r, q.gruppo = g == Genere::gruppo ? -1 : gruppo_;
        riquadri->push_back(std::move(q));
        if (g == Genere::gruppo) gruppo_ = static_cast<int>(riquadri->size()) - 1;
        return static_cast<int>(riquadri->size()) - 1;
    }
    Riquadro* riquadro(int i) { return riquadri && i >= 0 ? &(*riquadri)[static_cast<std::size_t>(i)] : nullptr; }
    // Il rettangolo dell'inchiostro di una scritta messa in (x, y) con quell'allineamento, più un punto a destra e in basso se ha l'ombra
    static Rettangolo riquadro_scritta(const Carattere& c, int x, int y, std::string_view s, Allinea a, bool ombra) {
        if (a == Allinea::destra) x -= c.misura(s);
        else if (a == Allinea::centro) x -= c.misura(s) / 2;
        const Carattere::Ingombro i = c.ingombro(s);
        if (i.w <= 0) return {x, y, 0, 0};
        return {x + i.dx, y + i.dy, i.w + (ombra ? 1 : 0), i.h + (ombra ? 1 : 0)};
    }
    // Scrive e registra. `dentro`: il comando che contiene la scritta (allora è una lettura). Restituisce l'indice del riquadro, o −1
    int scrivi(const Carattere& c, int x, int y, std::string_view s, int col, Allinea a = Allinea::sinistra, int ombra = -1,
               Genere g = Genere::scritta, int dentro = -1) {
        int indice = -1;
        if (riquadri && !s.empty()) {
            Riquadro q;
            q.genere = interne > 0 ? Genere::interna : dentro >= 0 ? Genere::lettura : g;
            q.pannello = pannello_, q.testo = s, q.r = riquadro_scritta(c, x, y, s, a, ombra >= 0), q.gruppo = gruppo_, q.dentro = dentro;
            if (q.r.w > 0) {
                riquadri->push_back(std::move(q));
                indice = static_cast<int>(riquadri->size()) - 1;
            }
        }
        if (senza_scritte) return indice;
        if (ombra >= 0) c.disegna(t_, x, y, s, u8(col), a, u8(ombra));
        else c.disegna(t_, x, y, s, u8(col), a);
        return indice;
    }

private:
    Tela& t_;
    std::string pannello_;
    int gruppo_ = -1;

public:
    const Fonti& f;
};

// --- comandi di pannello (pannelli.py) ---
//
// LE REGOLE DELLE SCRITTE DEI PANNELLI (correzione 0.83.1, catalogo I12). Valgono per ogni pannello di ogni vista, anche per quelli che verranno;
// le controlla test/prove_pannelli_scritte.cpp sui riquadri di Cockpit::impagina, in ogni posizione dei selettori e con ogni spia accesa.
//   1. Una scritta sta dentro la cornice del suo gruppo (o del pannello, se non ha gruppo) con almeno MARGINE_GRUPPO punti liberi dalla linea.
//   2. Una scritta non tocca niente: fra il suo inchiostro (ombra compresa) e un'altra scritta, un comando, una spia, una linea o il titolo
//      resta almeno DISTACCO punto libero. Una scritta dentro un comando (pulsante, display, lampada) sta tutta dentro, a un punto dal bordo.
//   3. Le posizioni di un selettore rotante stanno su un arco attorno alla manopola, tutte allo stesso raggio (ARCO_SELETTORE punti oltre il
//      bordo: tre di tacca, due liberi, e al sesto comincia la scritta), ancorate dal lato giusto: a destra della manopola cominciano sull'arco, a sinistra ci finiscono, in
//      cima sono centrate; la tacca della manopola punta la posizione scritta (selettore()).
//   4. Le didascalie dei comandi d'una riga stanno sulla stessa linea: ogni pannello dichiara le sue righe (Riga) e i comandi ci si mettono.
//      Il nome d'una leva sta sopra, quello d'un selettore, d'uno strumento o d'una spia sotto.
//   5. Una parola ha una sola abbreviazione in tutta la cabina, la stessa dell'appendice B del manuale; dove c'è posto si scrive intera.
//   6. Una scritta che non ci sta non si rimpicciolisce e non si tronca: si sposta o si allarga il comando o il gruppo, o si abbrevia (regola 5).
//   7. Una scritta non cambia posto con lo stato del comando (il coperchio d'una leva protetta si apre sotto la didascalia, non sopra).
// Chi aggiunge un pannello scrive con scritta(), didascalia(), selettore(), leva(), pulsante(), display(), spia_*(): passano tutte da
// Pennello::scrivi, che registra il riquadro. Se si spostano dei comandi, la tabella di Cockpit::elementi() segue il disegno; quella d'allora
// resta in elementi_0830() per i nastri di prima.
constexpr int MARGINE_GRUPPO = 2, DISTACCO = 1, ARCO_SELETTORE = 6;
constexpr int R_SELETTORE = 8, R_SELETTORE_GRANDE = 11;   // le due misure di manopola

using Genere = Cockpit::RiquadroPannello::Genere;

// Una riga di comandi: la quota dei comandi e le due linee delle didascalie (la sommità delle maiuscole), sopra e sotto
struct Riga {
    int y, sopra, sotto;
};
// La riga di serie attorno a leve e selettori: didascalia sopra a 21 punti dal centro (a 29 se nella riga c'è una leva col coperchio, che si
// apre fra la leva e la scritta), sotto a 14; `giu`: di quanto scende la linea di sotto (le manopole grandi)
constexpr Riga riga(int y, bool coperchio = false, int giu = 0) { return {y, y - (coperchio ? 29 : 21), y + 14 + giu}; }

void pannello(Pennello& p, int x, int y, int w, int h, bool turchese = false) {
    const int base = turchese ? TURCHESE : SUKHOI;
    p.smusso(x, y, w, h, base + 4, base, base + 2);
    for (const auto& [vx, vy] : std::initializer_list<std::pair<int, int>>{{x + 3, y + 3}, {x + w - 6, y + 3}, {x + 3, y + h - 6}, {x + w - 6, y + h - 6}})
        p.vite(vx, vy, base + 5, base, base + 1);
}

// Gruppo contornato di bianco col titolo nell'interruzione della linea; `fondo` è quello del pannello
void gruppo(Pennello& p, int x, int y, int w, int h, std::string_view titolo, int fondo = SUKHOI + 2) {
    p.cornice(x, y, w, h, LINEA_GRUPPO);
    p.riempi(x + 6, y - 1, p.f.b7.misura(titolo) + 7, 3, fondo);
    p.registra(Genere::gruppo, {x, y, w, h}, titolo);
    p.scrivi(p.f.b7, x + 9, y - 3, titolo, CREMA, Allinea::sinistra, OMBRA, Genere::titolo);
}

int scritta(Pennello& p, int x, int y, std::string_view testo, Allinea a = Allinea::centro) {
    return p.scrivi(p.f.b7, x, y, testo, CREMA, a, OMBRA);
}

// La didascalia di un comando, centrata sulla sua x: `verso` −1 sopra, +1 sotto
void didascalia(Pennello& p, int x, int y, std::string_view testo, int verso) {
    if (auto* q = p.riquadro(p.scrivi(p.f.b7, x, y, testo, CREMA, Allinea::centro, OMBRA, Genere::didascalia))) q->riga = verso;
}
void sopra(Pennello& p, int x, const Riga& r, std::string_view testo) { didascalia(p, x, r.sopra, testo, -1); }
void sotto(Pennello& p, int x, const Riga& r, std::string_view testo) { didascalia(p, x, r.sotto, testo, +1); }

enum class Coperchio { nessuno, aperto, chiuso };

// Levetta vista da davanti: base tonda e leva verso l'alto o il basso; coperchio rosso se protetta. Aperto, il coperchio sta ribaltato sopra la
// leva, sotto la didascalia: la scritta resta dov'è
void leva(Pennello& p, int x, const Riga& r, bool su, std::string_view alto = "", std::string_view basso = "",
          Coperchio protetto = Coperchio::nessuno) {
    const int y = r.y;
    if (protetto == Coperchio::chiuso) {
        p.riempi(x - 6, y - 11, 13, 22, ROSSI + 2);
        p.cornice(x - 6, y - 11, 13, 22, ROSSI + 3);
        p.linea(x - 4, y - 9, x + 4, y - 9, ROSSI + 3);
    } else if (protetto == Coperchio::aperto) {
        p.riempi(x - 6, y - 19, 13, 6, ROSSI + 2);
        p.cornice(x - 6, y - 19, 13, 6, ROSSI + 3);
    }
    if (protetto != Coperchio::chiuso) {
        p.disco(x, y, 4, NERI + 1);
        p.cerchio(x, y, 4, NERI + 4);
        const int d = su ? -1 : 1;
        p.riempi(x - 1, std::min(y, y + d * 9), 3, 10, NERI + 5);
        p.disco(x, y + d * 9, 2, NERI + 7);
    }
    if (!alto.empty()) sopra(p, x, r, alto);
    if (!basso.empty()) sotto(p, x, r, basso);
}

// Levetta a tre posizioni (0.84.3, la leva SOCCORSO): giù, al centro, su. La base e la corsa sono quelle della leva a due; i nomi delle tre
// posizioni stanno a destra, uno per quota, e la leva punta quello scelto (al centro si vede solo il pomello). Il nome sta sopra, come per ogni
// leva; sotto, che cosa comanda
void leva_tre(Pennello& p, int x, const Riga& r, int posizione, const std::array<std::string_view, 3>& nomi, std::string_view alto = "", std::string_view basso = "") {
    const int y = r.y, k = std::clamp(posizione, 0, 2);
    p.disco(x, y, 4, NERI + 1);
    p.cerchio(x, y, 4, NERI + 4);
    if (k != 1) {
        const int d = k == 2 ? -1 : 1;
        p.riempi(x - 1, std::min(y, y + d * 9), 3, 10, NERI + 5);
        p.disco(x, y + d * 9, 2, NERI + 7);
    } else {
        p.disco(x, y, 2, NERI + 7);
    }
    for (int i = 0; i < 3; ++i) {
        const int qy = y + (1 - i) * 9;
        p.linea(x + 6, qy, x + 7, qy, CREMA);   // la tacca
        scritta(p, x + 10, qy - 3, nomi[static_cast<std::size_t>(i)], Allinea::sinistra);
    }
    if (!alto.empty()) sopra(p, x, r, alto);
    if (!basso.empty()) sotto(p, x, r, basso);
}

// Selettore rotante a barra con le posizioni scritte attorno, sull'arco a ARCO_SELETTORE punti dal bordo. L'àncora di una posizione è il punto
// dell'arco al suo angolo: la scritta ci comincia se sta a destra, ci finisce se sta a sinistra, ci sta centrata sopra se è in cima (entro 15°
// dalla verticale), e in altezza scivola con l'angolo, tutta sopra l'àncora in cima e centrata ai fianchi. Il titolo va sulla linea di sotto
void selettore(Pennello& p, int x, const Riga& rg, int r, const std::vector<std::string_view>& posizioni, int scelto,
               std::string_view titolo = "", double a0 = -120, double a1 = 120) {
    const int y = rg.y, n = static_cast<int>(posizioni.size()), arco = r + ARCO_SELETTORE;
    const auto gradi = [&](int i) { return a0 + (a1 - a0) * i / std::max(n - 1, 1); };
    const int k = std::clamp(scelto, 0, n - 1);
    const int io = p.registra(Genere::comando, {x - r, y - r, 2 * r + 1, 2 * r + 1}, "selettore");
    if (auto* q = p.riquadro(io)) q->cx = x, q->cy = y, q->raggio = r, q->arco = arco, q->angolo = gradi(k);
    for (int i = 0; i < n; ++i) {
        const double a = rad(gradi(i)), sa = std::sin(a), ca = std::cos(a);
        p.linea(x + sa * (r + 1), y - ca * (r + 1), x + sa * (r + 3), y - ca * (r + 3), CREMA);
        const std::string_view testo = posizioni[static_cast<std::size_t>(i)];
        if (testo.empty()) continue;
        const int ax = arr(x + sa * arco), ay = arr(y - ca * arco);
        const Carattere::Ingombro ink = p.f.b7.ingombro(testo);
        // l'inchiostro, non l'avanzamento: la prima colonna accesa sull'àncora a destra, l'ultima a sinistra
        const int tx = std::abs(sa) < 0.26 ? ax - (ink.w - 1) / 2 - ink.dx : sa > 0 ? ax - ink.dx : ax - ink.w + 1 - ink.dx;
        const int ty = arr(ay - p.f.b7.altezza() / 2.0 - ca * p.f.b7.altezza() / 2.0);
        if (auto* q = p.riquadro(p.scrivi(p.f.b7, tx, ty, testo, CREMA, Allinea::sinistra, -1, Genere::posizione)))
            q->selettore = io, q->cx = ax, q->cy = ay, q->angolo = gradi(i);
    }
    p.disco(x, y, r, NERI + 1);
    p.cerchio(x, y, r, NERI + 3);
    const double a = rad(gradi(k));
    for (int o = -1; o <= 1; ++o) {
        const double ox = std::cos(a) * o, oy = std::sin(a) * o;
        p.linea(x - std::sin(a) * (r - 2) + ox, y + std::cos(a) * (r - 2) + oy, x + std::sin(a) * (r - 2) + ox,
                y - std::cos(a) * (r - 2) + oy, NERI + 4);
    }
    p.linea(x, y, x + std::sin(a) * (r - 1), y - std::cos(a) * (r - 1), NERI + 7);
    if (!titolo.empty()) sotto(p, x, rg, titolo);
}

void pulsante(Pennello& p, int x, int y, int w, int h, std::string_view testo, bool acceso = false,
              int colore = VERDE, bool strisce = false) {
    if (strisce) {
        // strisce gialle e nere delle emergenze, tenute nella cornice del pulsante
        p.ritaglia(x - 1, y - 1, x + w + 1, y + h + 1);
        for (int k = -h; k < w; k += 6)
            for (int d = 0; d < 3; ++d) p.linea(x + k + d, y + h - 1, x + k + d + h - 1, y, spia(GIALLO, ACCESO));
        p.senza_ritaglio();
        p.cornice(x - 1, y - 1, w + 2, h + 2, NERI);
        p.smusso(x + 3, y + 3, w - 6, h - 6, NERI + 4, NERI, NERI + 2);
    } else {
        p.smusso(x, y, w, h, NERI + 4, NERI, acceso ? spia(colore, ACCESO) : NERI + 2);
    }
    if (testo.empty()) return;
    const int io = p.registra(Genere::comando, {x, y, w, h}, "pulsante");
    p.scrivi(p.f.b7, x + w / 2, y + h / 2 - 3, testo, acceso ? NERI : CREMA, Allinea::centro, -1, Genere::lettura, io);
}

void spia_tonda(Pennello& p, int x, int y, int colore, bool acceso) {
    if (acceso) p.disco(x, y, 4, spia(colore, ALONE));
    p.disco(x, y, 3, spia(colore, acceso ? ACCESO : SPENTO));
    p.cerchio(x, y, 3, NERI + 1);
}
// Una spia col nome sotto, sulla linea delle didascalie della riga
void spia_sotto(Pennello& p, int x, const Riga& r, int colore, bool acceso, std::string_view testo) {
    spia_tonda(p, x, r.y, colore, acceso);
    sotto(p, x, r, testo);
}
// Una spia con la scritta a destra, sulla stessa riga: la scritta comincia a 8 punti dal centro. `y` è il centro della spia
void spia_scritta(Pennello& p, int x, int y, int colore, bool acceso, std::string_view testo) {
    spia_tonda(p, x, y, colore, acceso);
    scritta(p, x + 8, y - 3, testo, Allinea::sinistra);
}

// Restituisce l'indice del suo riquadro, per chi ci scrive altre righe
int display(Pennello& p, int x, int y, int w, int h, std::string_view testo, int col = AMBRA) {
    p.riempi(x, y, w, h, NERI);
    p.cornice(x - 1, y - 1, w + 2, h + 2, NERI + 3);
    const int io = p.registra(Genere::comando, {x, y, w, h}, "display");
    p.ritaglia(x, y, x + w, y + h);
    p.scrivi(p.f.fos, x + 3, y + (h - 7) / 2, testo, col + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.senza_ritaglio();
    return io;
}

// --- strumenti a quadrante (tavola3_cockpit.py) ---

struct Etichetta {
    double valore;
    std::string_view testo;
};

// `corta`: la lancetta corta degli altimetri a giri (NaN: nessuna)
void quadrante(Pennello& p, int cx, int cy, int r, double val, double vmin, double vmax, double a0, double a1,
               double maggiori, double minori, const std::vector<Etichetta>& etichette,
               double corta = std::numeric_limits<double>::quiet_NaN()) {
    const int bianco = NERI + 7;
    p.disco(cx, cy, r + 3, NERI + 2);
    p.cerchio(cx, cy, r + 3, NERI + 3);
    p.disco(cx, cy, r, NERI);
    const auto ang = [&](double x) { return rad(a0 + (x - vmin) / (vmax - vmin) * (a1 - a0)); };
    for (int i = 0;; ++i) {
        const double x = vmin + i * minori;
        if (x > vmax + 1e-6) break;
        const double a = ang(x);
        const int lung = std::abs(std::remainder(x - vmin, maggiori)) < 1e-6 ? 5 : 2;
        p.linea(cx + std::sin(a) * (r - 1), cy - std::cos(a) * (r - 1), cx + std::sin(a) * (r - 1 - lung),
                cy - std::cos(a) * (r - 1 - lung), bianco);
    }
    ++p.interne;
    for (const auto& e : etichette) {
        const double a = ang(e.valore);
        const double tx = cx + std::sin(a) * (r - 10), ty = cy - std::cos(a) * (r - 10);
        p.scrivi(p.f.cifre5, arr(tx), arr(ty) - 2, e.testo, bianco, Allinea::centro);
    }
    --p.interne;
    if (!std::isnan(corta)) {
        const double a = rad(a0 + corta * (a1 - a0));
        p.linea(cx, cy, cx + std::sin(a) * (r - 10), cy - std::cos(a) * (r - 10), NERI + 5);
    }
    const double a = ang(std::clamp(val, vmin, vmax));
    p.linea(cx - std::sin(a) * 4, cy + std::cos(a) * 4, cx + std::sin(a) * (r - 4), cy - std::cos(a) * (r - 4), bianco);
    p.disco(cx, cy, 2, NERI + 4);
}

// Orizzonte alla sovietica (dossier 02 §5.3): il beccheggio si legge sul nastro bianco sopra e nero sotto, che sale e
// scende ma resta orizzontale; per il rollio ruota la sagoma dell'aereo; scala del rollio in basso.
void kpp(Pennello& p, int cx, int cy, int r, double beccheggio, double rollio) {
    p.disco(cx, cy, r + 5, NERI + 2);
    p.cerchio(cx, cy, r + 5, NERI + 3);
    p.ritaglia(cx - r, cy - r, cx + r + 1, cy + r + 1);
    constexpr double PX_GRADO = 2.2;
    // a muso giù il nastro sale: la sagoma fissa al centro legge il beccheggio sul nastro
    const double yo = cy + std::clamp(beccheggio, -90.0, 90.0) * PX_GRADO;
    for (int yy = cy - r; yy <= cy + r; ++yy) {
        const int dx = static_cast<int>(std::sqrt(std::max(0, r * r - (yy - cy) * (yy - cy))));
        p.riempi(cx - dx, yy, 2 * dx + 1, 1, yy < yo ? SUKHOI + 7 : NERI);
    }
    for (int g = -80; g <= 80; g += 10) {
        if (g == 0) continue;
        const int y = arr(yo - g * PX_GRADO);
        if (y < cy - r - 4 || y > cy + r + 4) continue;
        const int col = g > 0 ? NERI : SUKHOI + 7;
        p.linea(cx - 8, y, cx + 8, y, col);
        ++p.interne;
        p.scrivi(p.f.cifre5, cx + 11, y - 2, std::to_string(std::abs(g)), col);
        --p.interne;
    }
    p.linea(cx - r, arr(yo), cx + r, arr(yo), NERI + 4);
    p.senza_ritaglio();
    // sagoma dell'aereo, ruotata del rollio (ala destra giù)
    const double c = std::cos(rad(rollio)), s = std::sin(rad(rollio));
    const auto rot = [&](double x, double y) { return std::pair{cx + x * c - y * s, cy + x * s + y * c}; };
    constexpr double SAGOMA[5][4] = {{-24, 0, -6, 0}, {6, 0, 24, 0}, {-6, 0, 0, 4}, {0, 4, 6, 0}, {0, -2, 0, -6}};
    for (const auto& l : SAGOMA) {
        const auto [xa, ya] = rot(l[0], l[1]);
        const auto [xb, yb] = rot(l[2], l[3]);
        p.linea(xa, ya, xb, yb, ARANCIO);
    }
    p.disco(cx, cy, 1, ARANCIO);
    for (int g = -60; g <= 60; g += 15) {
        const double a = rad(g), r0 = r + 1, r1 = r + (g % 30 == 0 ? 4 : 2);
        p.linea(cx - std::sin(a) * r0, cy + std::cos(a) * r0, cx - std::sin(a) * r1, cy + std::cos(a) * r1, NERI + 7);
    }
    const double a = rad(-std::clamp(rollio, -90.0, 90.0));
    p.disco(arr(cx - std::sin(a) * (r - 3)), arr(cy + std::cos(a) * (r - 3)), 1, ARANCIO);
}

// Due lancette numerate 1 e 2, come gli strumenti dei bimotori sovietici. Il titolo va sotto, alla quota `y_titolo`
void quadrante_doppio(Pennello& p, int cx, int cy, int r, double v1, double v2, double vmin, double vmax,
                      double maggiori, double minori, const std::vector<Etichetta>& etichette, std::string_view titolo, int y_titolo) {
    v1 = std::clamp(v1, vmin, vmax);
    v2 = std::clamp(v2, vmin, vmax);
    quadrante(p, cx, cy, r, v1, vmin, vmax, -135, 135, maggiori, minori, etichette);
    const auto ang = [&](double v) { return rad(-135 + (v - vmin) / (vmax - vmin) * 270); };
    p.linea(cx, cy, cx + std::sin(ang(v2)) * (r - 6), cy - std::cos(ang(v2)) * (r - 6), ARANCIO);
    ++p.interne;
    for (const auto& [v, n, col] : {std::tuple{v1, "1", NERI + 7}, std::tuple{v2, "2", ARANCIO}}) {
        const double a = ang(v);
        p.scrivi(p.f.cifre5, arr(cx + std::sin(a) * (r - 4)) + 2, arr(cy - std::cos(a) * (r - 4)) - 6, n, col);
    }
    --p.interne;
    didascalia(p, cx, y_titolo, titolo, +1);
}

// Orologio di bordo con il piccolo quadrante del cronometro di volo
void orologio(Pennello& p, int cx, int cy, int r, double ore, double minuti) {
    p.disco(cx, cy, r + 3, NERI + 2);
    p.disco(cx, cy, r, NERI);
    for (int k = 0; k < 12; ++k) {
        const double a = rad(k * 30);
        p.linea(cx + std::sin(a) * (r - 1), cy - std::cos(a) * (r - 1), cx + std::sin(a) * (r - 4),
                cy - std::cos(a) * (r - 4), CREMA);
    }
    ++p.interne;
    p.scrivi(p.f.cifre5, cx, cy - r + 6, "12", CREMA, Allinea::centro);
    --p.interne;
    p.cerchio(cx, cy + r / 2 - 1, r / 4, NERI + 4);
    const double am = rad(minuti * 6), ah = rad(std::fmod(ore, 12.0) * 30 + minuti * 0.5);
    p.linea(cx, cy, cx + std::sin(am) * (r - 3), cy - std::cos(am) * (r - 3), CREMA);
    p.linea(cx, cy, cx + std::sin(ah) * (r - 8), cy - std::cos(ah) * (r - 8), CREMA);
    p.disco(cx, cy, 1, NERI + 4);
}

// --- tettuccio (tavola3_cockpit.py; dalla 1.8.0 docs/14 §3.1 e §4) ---

// La calotta vista dall'occhio del pilota: i vertici del tettuccio del modello (senza montanti trasversali, dossier 01 §7.8) proiettati con
// la camera della vista, che è fissa rispetto all'aereo, quindi un disegno fermo come nei simulatori dell'epoca. Sotto il davanzale, il
// fianco della cabina; il davanzale ha spessore.
// 1.8.0: i montanti sono tubi con la loro luce, i rivetti e la guarnizione dalla parte del vetro. In cima non si toccano: il modello li fa finire
// in un punto solo, e da lì tagliavano gli angoli del vetro dell'HUD; `arco` è la mezza larghezza dell'archetto che li tiene (STIMA). Il
// parabrezza è una lastra sola, senza la giunzione in mezzo.
// Con `luce` mette soltanto la tinta dei vetri, che dipende dal mondo dietro; senza, soltanto le parti piene, che non cambiano mai (Cockpit::prepara_vetri)
void disegna_calotta(Pennello& p, Tela& t, const Cockpit::Calotta& k, Rettangolo m, double destra, double giu, const Colormap* luce) {
    using P3 = std::array<double, 3>;
    const P3 &occhio = k.occhio, &avanti = k.avanti, &cima = k.cima, &dietro = k.dietro, &fianco = k.fianco, &coda = k.coda;
    const double cd = std::cos(rad(destra)), sd = std::sin(rad(destra)), cg = std::cos(rad(giu)), sg = std::sin(rad(giu));
    const double f = FOCALE_MONDO;
    const double cx = m.x + m.w / 2.0, cy = m.y + m.h / 2.0;
    constexpr double VICINO = 0.08;
    // dagli assi dell'aereo alla camera: x a destra, y in alto, z avanti
    const auto camera = [&](const P3& q) {
        const double a = q[0] - occhio[0], b = q[1] - occhio[1], c = q[2] - occhio[2];
        return P3{-sd * a + cd * b, cd * sg * a + sd * sg * b + cg * c, cd * cg * a + sd * cg * b - sg * c};
    };
    const auto schermo = [&](const P3& q) { return std::pair<double, double>{cx + f * q[0] / q[2], cy - f * q[1] / q[2]}; };
    const auto piega = [](P3 q, double lato) { return P3{q[0], q[1] * lato, q[2]}; };
    // una faccia sullo schermo, ritagliata sul piano vicino
    const auto proietta = [&](std::initializer_list<P3> vertici) {
        std::vector<P3> c;
        for (const auto& q : vertici) c.push_back(camera(q));
        Punti poli;
        for (std::size_t i = 0; i < c.size(); ++i) {
            const P3& u = c[i];
            const P3& w = c[(i + 1) % c.size()];
            if (u[2] >= VICINO) poli.push_back(schermo(u));
            if ((u[2] >= VICINO) != (w[2] >= VICINO)) {
                const double q = (VICINO - u[2]) / (w[2] - u[2]);
                poli.push_back(schermo({u[0] + (w[0] - u[0]) * q, u[1] + (w[1] - u[1]) * q, VICINO}));
            }
        }
        return poli;
    };
    const auto clip = [&](const P3& a, const P3& b, double& xa, double& ya, double& xb, double& yb) {
        P3 u = camera(a), w = camera(b);
        if (u[2] < VICINO && w[2] < VICINO) return false;
        const auto taglia = [&](P3& q, const P3& o) {
            const double s = (VICINO - q[2]) / (o[2] - q[2]);
            q = {q[0] + (o[0] - q[0]) * s, q[1] + (o[1] - q[1]) * s, VICINO};
        };
        if (u[2] < VICINO) taglia(u, w);
        else if (w[2] < VICINO) taglia(w, u);
        std::tie(xa, ya) = schermo(u);
        std::tie(xb, yb) = schermo(w);
        return true;
    };

    // La tinta dei pannelli di vetro, a retino sul mondo: si fa sentire di lato e dietro, dove il vetro si vede di taglio; davanti, dov'è l'HUD, appena
    const auto vetro = [&](std::initializer_list<P3> vertici, int livello, int cielo, int soglia) {
        if (const Punti poli = proietta(vertici); poli.size() >= 3) p.tinta(poli, *luce, livello, cielo, soglia, m);
    };
    if (luce) {
        for (const double lato : {-1.0, 1.0}) {
            const P3 fi = piega(fianco, lato), co = piega(coda, lato), ci{cima[0], k.arco * lato, cima[2]};
            vetro({avanti, fi, ci, cima}, 22, 1, 6);
            vetro({fi, co, ci}, 20, 2, 8);
            vetro({co, dietro, cima, ci}, 18, 3, 12);
        }
        return;
    }

    // Il fianco della cabina sotto il davanzale: rivestimento scuro, più chiaro sotto il bordo dove arriva la luce, con le cuciture dei pannelli
    const auto basso = [](P3 q) { return P3{q[0], q[1], q[2] - 1.2}; };
    // l'altezza del davanzale su una colonna dello schermo, dal segmento a–b
    const auto riempi = [&](const Punti& poli, const auto& colore) {
        if (poli.size() >= 3) p.poligono_a_punti(poli, m, colore);
    };
    for (const double lato : {-1.0, 1.0}) {
        const P3 fi = piega(fianco, lato), co = piega(coda, lato);
        for (const auto& [a, b] : {std::pair{avanti, fi}, std::pair{fi, co}}) {
            double xa, ya, xb, yb;
            if (!clip(a, b, xa, ya, xb, yb)) continue;
            const double pend = std::abs(xb - xa) > 1e-6 ? (yb - ya) / (xb - xa) : 0.0;
            riempi(proietta({a, b, basso(b), basso(a)}), [&, xa, ya, pend](int x, int y) {
                const double sotto = y - (ya + (x - xa) * pend);
                const double g = std::max(0.0, 1.9 - sotto * 0.030);
                int c = retino(x, y, g - std::floor(g)) ? static_cast<int>(g) + 1 : static_cast<int>(g);
                if (const double q = grana(x, y, 61); q < 0.012) ++c;
                else if (q > 0.988) --c;
                return c <= 0 ? (c < 0 ? NERI + 1 : static_cast<int>(SUKHOI)) : SUKHOI + std::min(c, 2);
            });
        }
    }
    // Il davanzale: la sua faccia alta, verso l'interno, con la guarnizione del vetro sul bordo di fuori e il labbro in ombra su quello di dentro
    for (const double lato : {-1.0, 1.0}) {
        const P3 fi = piega(fianco, lato), co = piega(coda, lato);
        const P3 dentro{fi[0] - 0.05, fi[1] * 0.86, fi[2] + 0.03}, c_dentro{co[0] + 0.05, co[1] * 0.7, co[2] + 0.03};
        const P3 a_dentro{avanti[0] - 0.15, 0.0, avanti[2] + 0.03};
        const auto lamiera = [&](int x, int y) {
            const double q = grana(x, y, 67);
            return SUKHOI + (q < 0.02 ? 3 : q > 0.985 ? 1 : retino(x, y, 0.38) ? 1 : 2);
        };
        riempi(proietta({avanti, fi, dentro, a_dentro}), lamiera);
        riempi(proietta({fi, co, c_dentro, dentro}), lamiera);
        const auto filo = [&](const P3& a, const P3& b, int su, int colore) {
            double xa, ya, xb, yb;
            if (clip(a, b, xa, ya, xb, yb)) p.linea(xa, ya + su, xb, yb + su, colore);
        };
        for (const auto& [a, b, da, db] : {std::tuple{avanti, fi, a_dentro, dentro}, std::tuple{fi, co, dentro, c_dentro}}) {
            filo(a, b, -1, NERI), filo(a, b, 0, SUKHOI + 5), filo(a, b, 1, SUKHOI + 3);
            filo(da, db, 0, SUKHOI), filo(da, db, 1, NERI);
        }
    }

    // Un montante: un tubo verniciato, in luce a sinistra e in alto, con la guarnizione nera ai due lati, il filo di luce e un rivetto ogni 22 punti.
    // Il modello ha solo le facce, quindi lo spessore è in punti, non in metri: è un telaio di pochi centimetri che si avvicina all'occhio
    const auto montante = [&](const P3& a, const P3& b, double spesso_basso, double spesso_alto, double piede, int seme) {
        double xa, ya, xb, yb;
        if (!clip(a, b, xa, ya, xb, yb)) return;
        const bool dritto = std::abs(yb - ya) >= std::abs(xb - xa);   // si scorre lungo il lato più lungo: a righe, o a colonne
        if (!dritto) std::swap(xa, ya), std::swap(xb, yb);
        if (ya < yb) std::swap(xa, xb), std::swap(ya, yb), std::swap(spesso_basso, spesso_alto);
        const double lung = ya - yb;
        if (lung < 1.0) return;
        ya += std::min(piede, lung), xa -= (xb - xa) / lung * std::min(piede, lung);   // il piede: scende dentro il davanzale
        const double pend = (xb - xa) / lung, obliquo = std::hypot(1.0, pend);
        // lo spessore cala fra il punto basso e il bordo alto dello schermo, anche se il vertice è molto più su
        const int fine = dritto ? m.y : m.x, inizio = dritto ? m.y + m.h : m.x + m.w;
        const double corsa = std::max(1.0, std::min(lung, ya - fine));
        for (int s = std::max(fine, static_cast<int>(std::ceil(yb))); s <= std::min(inizio - 1, static_cast<int>(std::floor(ya))); ++s) {
            const double d = ya - s, centro = xa + pend * d, mezzo = (spesso_basso + (spesso_alto - spesso_basso) * std::min(d / corsa, 1.0)) / 2.0 * obliquo;
            const int i0 = static_cast<int>(std::ceil(centro - mezzo - 2.5)), i1 = static_cast<int>(std::floor(centro + mezzo + 2.5));
            for (int i = i0; i <= i1; ++i) {
                const int x = dritto ? i : s, y = dritto ? s : i;
                if (x < m.x || x >= m.x + m.w || y < m.y || y >= m.y + m.h) continue;
                const double fuori = std::abs(i - centro) - mezzo;
                int c;
                if (fuori > 0.0) {
                    c = fuori > 1.5 ? NERI + 1 : NERI;
                } else {
                    const double u = (i - centro) / mezzo;                 // da -1, il fianco in luce, a +1
                    const double g = 3.3 - 2.3 * std::abs(u + 0.42) - 0.9 * std::max(0.0, u);
                    const int q = static_cast<int>(std::max(g, 0.0));
                    c = SUKHOI + std::clamp(q + (retino(x, y, g - q) ? 1 : 0), 0, 4);
                    if (std::abs(u + 0.42) * mezzo < 0.5 && grana(s / 5, 5, seme) < 0.80) c = SUKHOI + 5;   // il filo di luce, interrotto
                    if (grana(x, y, seme) > 0.992) c = SUKHOI + (u < 0.0 ? 1 : 0);
                }
                t.pixel(x, y, u8(c));
            }
            if (static_cast<int>(d) % 22 == 9 && mezzo > 3.0) {
                const int i = arr(centro + mezzo * 0.25);
                const int x = dritto ? i : s, y = dritto ? s : i;
                p.punto(x, y, SUKHOI + 5), p.punto(x + 1, y, SUKHOI + 3), p.punto(x + 1, y + 1, NERI), p.punto(x, y + 1, SUKHOI);
            }
        }
    };
    for (const double lato : {-1.0, 1.0}) {
        const P3 fi = piega(fianco, lato), co = piega(coda, lato), ci{cima[0], k.arco * lato, cima[2]};
        montante(co, ci, 12.0, 7.0, 0.0, 71);
        montante(fi, ci, 22.0, 12.0, 14.0, 73);
    }
}

// Il ciglio antiriflesso sopra il pannello, davanti al parabrezza: pelle nera opaca su una costola, cucita, con le grinze. Sta in coordinate
// dell'asse dell'HUD, perché è fermo rispetto all'aereo: `cx` è l'asse, `cresta` la riga della cresta (sotto il vetro dell'HUD), `fondo` dove finisce
int riga_ciglio(int d, int cresta) {
    // piatta entro 70 punti dall'asse, dove sta l'unità dell'HUD, poi scende verso i fianchi
    const double q = std::max(0, d - 70) / 290.0;
    return cresta + arr(d < 360 ? 26.0 * std::pow(q, 1.25) : 26.0 + (d - 360) * 0.05);
}
void ciglio(Tela& t, const Rettangolo& m, int cx, int cresta) {
    const int fondo = m.y + m.h, alto = fondo - cresta;
    for (int x = m.x; x < m.x + m.w; ++x) {
        const int d = x < cx ? cx - 1 - x : x - cx, y0 = riga_ciglio(d, cresta);
        for (int y = std::max(y0, m.y); y < fondo; ++y) {
            const int s = y - y0;
            // la cresta prende la luce del parabrezza; sotto cala in fretta, e risale appena verso il bordo del pannello
            double g = s == 0 ? 3.4 : s == 1 ? 2.8 : std::max(0.55, 2.5 - s * 0.15);
            if (s > 14) g += 0.35 * std::sin((s - 14) * 3.14159 / std::max(20, alto));
            // le pieghe della pelle, larghe e basse, lungo il ciglio
            g += 0.30 * std::sin(x * 0.045 + 1.7 * std::sin(x * 0.011) + s * 0.10) * std::min(1.0, s / 6.0);
            const int q = static_cast<int>(std::max(g, 0.0));
            int c = q + (retino(x, y, g - q) ? 1 : 0);
            if (s > 2) {
                const double r = grana(x, y, 83);
                if (r < 0.020) ++c;
                else if (r > 0.985) c = std::max(c - 1, 0);
            }
            t.pixel(x, y, u8(NERI + std::clamp(c, 0, s < 2 ? 4 : 3)));
        }
        // la cucitura doppia sotto la cresta: tre punti di filo ogni sette
        if (d > 74 && d % 7 < 3 && y0 + 6 < fondo) {
            t.pixel(x, y0 + 5, u8(NERI + 4));
            t.pixel(x, y0 + 6, u8(NERI));
        }
    }
    // le costole che tengono la pelle: una ogni 120 punti, un solco scuro col bordo in luce che segue la fuga verso il parabrezza
    for (const int lato : {-1, 1})
        for (int d0 = 118; d0 < m.w / 2 + 60; d0 += 118)
            for (int s = 9; cresta + s < fondo + 30; ++s) {
                const int d = d0 + s * d0 / 420, x = lato < 0 ? cx - 1 - d : cx + d, y = riga_ciglio(d0, cresta) + s;
                if (y >= fondo || x < m.x + 1 || x >= m.x + m.w - 1) continue;
                t.pixel(x, y, u8(NERI));
                t.pixel(x + 1, y, u8(NERI + (s % 9 == 4 ? 4 : 3)));
            }
}

// L'unità dell'HUD sul bordo basso del fuori e, dalla 0.78.1 (catalogo I10), il vetro combinatore disegnato: una lastra inclinata verso il
// pilota, sul modello degli HUD sovietici dell'epoca (ILS-31). Forma e misure del vetro vero non si sono trovate in fonte pubblica: PROPOSTA DI
// GIOCO. `v` è il campo dell'HUD in questa vista (Cockpit::vetro_hud): la luce della cornice è quel rettangolo, punto per punto, e niente di
// quel che si disegna qui ci entra, così la simbologia resta dov'era e nessuna scritta finisce sotto il telaio. Dall'occhio si vedono:
//   - il bordo alto della lastra, libero: un filo chiaro e, sopra, lo spessore del vetro visto di taglio, con gli angoli smussati di un punto;
//   - i due montanti ai lati, un filo per tutta l'altezza e doppi nei due terzi bassi, dove reggono la lastra;
//   - la traversa sotto il campo e i due bracci che scendono all'unità di proiezione sulla palpebra.
// Montanti e bordo alto coprono due righe e due colonne per parte di mondo; traversa e bracci stanno davanti al muso, che è già scuro.
// Fino alla 0.78.0 c'erano solo due fili dall'unità, che nel frontale cadevano dentro il campo e non si vedevano.
// `dy`: spostamento verticale dell'unità (lo sguardo in basso di F7)
constexpr int VETRO_MONTANTE = 2, VETRO_BORDO_ALTO = 2, VETRO_TRAVERSA = 2;   // punti di telaio fuori dal campo, per parte (PROPOSTA DI GIOCO)
constexpr int VETRO_HUD_LUCE = 22, VETRO_HUD_CIELO = 1, VETRO_HUD_RETINO = 6;   // la tinta: livello di luce, gradini di cielo, punti su 16 (come il parabrezza)
// Il bordo zigrinato di una manopola già disegnata: un dente sì e uno no, in luce dalla parte della luce
void zigrino(Pennello& p, int x, int y, int r) {
    for (int g = 0; g < 360; g += 15) {
        const double a = rad(g), l = -std::sin(a) * 0.62 + std::cos(a) * 0.78;
        p.punto(x + arr(std::sin(a) * r), y - arr(std::cos(a) * r), g % 30 ? NERI : l > 0.35 ? NERI + 5 : l > -0.35 ? NERI + 3 : NERI + 2);
    }
}
// 0.80.1: la faccia dell'unità verso il pilota porta i comandi dell'HUD (`f`: dove, Cockpit::zona(vista, "unita_hud"); vuota: non si disegnano).
// Che cosa portasse davvero il frontale dell'ILS-31 non si è trovato in fonte pubblica (una ricerca in rete, il 10/11/2026): la scelta e la
// disposizione sono PROPOSTA DI GIOCO. Da sinistra: la manopola della luminosità (ЯРК, quattro posizioni), l'interruttore della griglia (СЕТ),
// il filtro di giorno e di notte (Д/Н), l'obiettivo del fotoregistratore con la sua spia (ФКП)
void comandi_unita_hud(Pennello& p, const Rettangolo& f, const StrumentiVolo& s) {
    if (f.w <= 0) return;
    const int x = f.x, y = f.y;
    const auto etichetta = [&](int cx, std::string_view t) { p.scrivi(p.f.fos, cx, y + 1, t, NERI + 5, Allinea::centro); };
    // la manopola: un disco con l'indice, da −120° a +120°
    etichetta(x + 16, "ЯРК");
    p.disco(x + 16, y + 19, 7, NERI + 2);
    p.cerchio(x + 16, y + 19, 7, NERI + 4);
    zigrino(p, x + 16, y + 19, 7);
    p.linea(x + 13, y + 14, x + 18, y + 14, NERI + 3);
    const double an = rad(-120.0 + 80.0 * std::clamp(s.posizione("hud_lum"), 0, 3));
    p.linea(x + 16, y + 19, x + 16 + 6.0 * std::sin(an), y + 19 - 6.0 * std::cos(an), CREMA);
    // i due interruttori a levetta: su è inserito (la griglia) e notte (il filtro)
    const auto levetta = [&](int cx, bool su) {
        p.riempi(cx - 3, y + 12, 7, 15, NERI);
        p.smusso(cx - 3, y + 12, 7, 15, NERI + 2, NERI + 5);   // un incavo: in ombra sopra, in luce sotto
        const int yl = su ? y + 13 : y + 20;
        p.riempi(cx - 1, yl, 3, 6, CREMA);
        p.linea(cx + 1, yl + 1, cx + 1, yl + 5, NERI + 5);
        p.linea(cx - 1, yl + 5, cx + 1, yl + 5, NERI + 4);
    };
    etichetta(x + 46, "СЕТ");
    levetta(x + 46, s.hud_griglia);
    etichetta(x + 76, "Д/Н");
    levetta(x + 76, s.posizione("hud_filtro") != 0);
    // l'obiettivo del fotoregistratore e la spia: rossa accesa quando prende immagini
    etichetta(x + 110, "ФКП");
    p.disco(x + 104, y + 19, 6, NERI);
    p.cerchio(x + 104, y + 19, 6, NERI + 4);
    p.disco(x + 104, y + 19, 2, SUKHOI + 2);
    p.punto(x + 102, y + 17, SUKHOI + 5);
    p.disco(x + 121, y + 19, 2, spia(ROSSO, s.hud_registra ? ACCESO : SPENTO));
}

// cx: l'asse dell'unità, il mezzo della vista
void unita_hud(Pennello& p, int cx, int base, int dy, const Rettangolo& v, const Rettangolo& faccia = {}, const StrumentiVolo* strumenti = nullptr) {
    const auto Y = [dy](double y) { return y + dy; };
    const double b = base;
    p.poligono({{cx - 76, Y(b)}, {cx - 68, Y(b - 34)}, {cx + 68, Y(b - 34)}, {cx + 76, Y(b)}}, NERI + 1);
    // una scatola di lamiera nera: il bordo di sopra doppio in luce, il fianco sinistro chiaro, il destro in ombra, una vite per angolo
    for (int k = 0; k < 34; ++k) {
        const int xs = arr(cx - 68 - k * 8.0 / 34.0), xd = arr(cx + 68 + k * 8.0 / 34.0), y = arr(Y(b - 34 + k));
        p.punto(xs, y, NERI + 4), p.punto(xs + 1, y, NERI + 2);
        p.punto(xd, y, NERI), p.punto(xd - 1, y, NERI);
        p.punto(xs - 1, y, NERI), p.punto(xd + 1, y, NERI);
    }
    p.linea(cx - 68, Y(b - 34), cx + 68, Y(b - 34), SUKHOI + 4);
    p.linea(cx - 67, Y(b - 33), cx + 67, Y(b - 33), NERI + 3);
    if (strumenti)
        for (const auto& [vx, vy] : std::initializer_list<std::pair<int, int>>{{-71, 7}, {69, 7}}) p.vite(cx + vx, arr(Y(b - vy)), NERI + 4, NERI, NERI + 2);
    if (strumenti) comandi_unita_hud(p, faccia, *strumenti);
    if (v.w <= 0) return;
    const int x0 = v.x, x1 = v.x + v.w - 1, y0 = v.y, y1 = v.y + v.h - 1;
    // il bordo alto: il filo chiaro della lastra e il suo spessore; gli angoli restano smussati, perché i montanti cominciano una riga sotto
    p.linea(x0, y0 - 1, x1, y0 - 1, SUKHOI + 5);
    p.linea(x0 + 1, y0 - 2, x1 - 1, y0 - 2, NERI + 2);
    // i montanti
    const int doppio = y0 + v.h / 3;
    for (const int lato : {-1, 1}) {
        const int dentro = lato < 0 ? x0 - 1 : x1 + 1;
        p.linea(dentro, y0, dentro, y1, NERI + 3);
        p.linea(dentro + lato, doppio, dentro + lato, y1, NERI + 1);
    }
    // la traversa e i bracci fino all'unità
    p.riempi(x0 - VETRO_MONTANTE, y1 + 1, v.w + 2 * VETRO_MONTANTE, VETRO_TRAVERSA, NERI + 1);
    p.linea(x0 - VETRO_MONTANTE, y1 + 1, x1 + VETRO_MONTANTE, y1 + 1, NERI + 3);
    const double ya = y1 + 1 + VETRO_TRAVERSA, yu = Y(b - 34);
    if (yu > ya) {
        p.poligono({{x0 - 2.0, ya}, {x0 + 4.0, ya}, {cx - 62, yu}, {cx - 68, yu}}, NERI + 1);
        p.poligono({{x1 + 3.0, ya}, {x1 - 3.0, ya}, {cx + 62, yu}, {cx + 68, yu}}, NERI + 1);
        p.linea(x0 - 2, ya, cx - 68, yu, NERI + 3);
        p.linea(x1 + 2, ya, cx + 67, yu, NERI + 3);
    }
}

// --- piano alto del pannello frontale (tavola3_cockpit.py, pannello) ---

std::string testo_ekran(const StrumentiVolo& s) { return s.ekran.empty() ? "NESSUN GUASTO" : s.ekran; }

// Palpebra: Ekran, spie generali sotto l'unità dell'HUD, contatori di carburante e cartucce
// z: la zona della palpebra o della striscia che la porta in testa; l'Ekran sta a sinistra, i contatori a destra, le spie in mezzo sotto l'unità dell'HUD
// Su tutta la tela (1.8.0) l'Ekran è più lungo, e un guasto si legge intero; gli altri restano com'erano, e fra loro ci sono le feritoie dell'aria
constexpr int PALPEBRA_LARGA = 960, EKRAN_W = 186, EKRAN_LARGO_W = 326;
void feritoie(Pennello& p, int x0, int x1, int y0) {
    for (int x = x0; x + 14 <= x1; x += 18) {
        p.linea(x, y0 + 4, x + 13, y0 + 4, NERI);
        p.linea(x, y0 + 5, x + 13, y0 + 5, NERI);
        p.linea(x + 1, y0 + 6, x + 13, y0 + 6, NERI + 3);
        p.linea(x, y0 + 8, x + 13, y0 + 8, NERI);
        p.linea(x + 1, y0 + 9, x + 13, y0 + 9, NERI + 2);
    }
}
void palpebra(Pennello& p, const Rettangolo& z, const StrumentiVolo& s) {
    const bool larga = z.w >= PALPEBRA_LARGA;
    const int x0 = z.x, y0 = z.y, cx = z.x + z.w / 2, xc = z.x + z.w - 250, we = larga ? EKRAN_LARGO_W : EKRAN_W;
    p.riempi(x0, y0, z.w, 12, NERI + 1);
    p.linea(x0, y0, x0 + z.w - 1, y0, NERI + 3);
    if (larga) {
        // il bordo di gomma: in luce sopra, in ombra sotto
        p.linea(x0, y0 + 1, x0 + z.w - 1, y0 + 1, NERI + 2);
        p.linea(x0, y0 + 11, x0 + z.w - 1, y0 + 11, NERI);
        feritoie(p, x0 + 400, cx - 62, y0);
        feritoie(p, cx + 72, xc - 6, y0);
    }
    p.riempi(x0 + 4, y0 + 2, we, 9, NERI);
    const int ie = p.registra(Genere::comando, {x0 + 4, y0 + 2, we, 9}, "display");
    p.ritaglia(x0 + 4, y0 + 2, x0 + 4 + we, y0 + 11);
    p.scrivi(p.f.fos, x0 + 6, y0 + 3, "EKRAN", AMBRA + 3, Allinea::sinistra, -1, Genere::lettura, ie);
    p.scrivi(p.f.fos, x0 + 46, y0 + 3, testo_ekran(s), AMBRA + (s.ekran.empty() ? 6 : 7), Allinea::sinistra, -1, Genere::lettura, ie);
    p.senza_ritaglio();
    // il quadrante del punto di rotta (nodo 14): il prossimo punto e quanto si è in ritardo o in anticipo sul piano
    const Rettangolo q = Cockpit::quadrante_punto(z);
    p.riempi(q.x, q.y, q.w, q.h, NERI);
    const int iq = p.registra(Genere::comando, {q.x, q.y, q.w, q.h}, "display");
    p.ritaglia(q.x, q.y, q.x + q.w, q.y + q.h);
    p.scrivi(p.f.fos, q.x + 2, y0 + 3, s.punto, AMBRA + (s.punto_fuori_tempo ? 7 : 6), Allinea::sinistra, -1, Genere::lettura, iq);
    p.senza_ritaglio();
    const auto lampada = [&](int x, int w, int colore, bool acceso, std::string_view testo) {
        p.riempi(x, y0 + 2, w, 9, spia(colore, acceso ? ACCESO : SPENTO));
        const int il = p.registra(Genere::comando, {x, y0 + 2, w, 9}, "lampada");
        p.scrivi(p.f.b7, x + w / 2, y0 + 3, testo, acceso ? NERI : NERI + 4, Allinea::centro, -1, Genere::lettura, il);
    };
    lampada(cx - 58, 56, ROSSO, s.spia_pericolo, "PERICOLO");
    lampada(cx + 2, 62, GIALLO, s.spia_attenzione, "ATTENZIONE");
    p.riempi(xc, y0 + 2, 246, 9, NERI);
    const int ic = p.registra(Genere::comando, {xc, y0 + 2, 246, 9}, "display");
    p.scrivi(p.f.fos, xc + 2, y0 + 3,
             "CARB " + intero(s.carburante_kg) + " KG  PPR " + std::to_string(s.ppr) + "  PPI " + std::to_string(s.ppi),
             AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, ic);
}

// Colonna 1: KPP, velocità, quota, quota radar; Mach, accelerometro e variometro ai lati del KPP
void colonna_volo(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    const int x0 = z.x, y = z.y;
    p.smusso(x0, y, 160, 168, SUKHOI + 4, SUKHOI, SUKHOI + 2);
    for (const auto& [vx, vy] : std::initializer_list<std::pair<int, int>>{{3, 3}, {154, 3}, {3, 162}, {154, 162}})
        p.vite(x0 + vx, y + vy, SUKHOI + 5, SUKHOI, SUKHOI + 1);
    kpp(p, x0 + 80, y + 44, 34, s.kpp_becc_deg, s.kpp_rollio_deg);
    scritta(p, x0 + 130, y + 6, "KPP", Allinea::sinistra);
    // Mach e accelerometro a sinistra, variometro a destra
    didascalia(p, x0 + 20, y + 6, "M", -1);
    display(p, x0 + 5, y + 16, 30, 9, numero(s.mach, 2), HUD);
    quadrante(p, x0 + 20, y + 52, 12, s.nz, -3, 9, -135, 135, 3, 1, {});
    didascalia(p, x0 + 20, y + 70, "G", +1);
    quadrante(p, x0 + 140, y + 52, 12, s.variometro_ms, -150, 150, -250, 70, 50, 25, {});
    didascalia(p, x0 + 140, y + 70, "VAR", +1);
    const double h = std::max(0.0, s.quota_m);
    const int dy = y + 124;
    quadrante(p, x0 + 28, dy, 21, s.velocita_kmh, 0, 1600, -135, 135, 400, 100,
              {{0, "0"}, {400, "4"}, {800, "8"}, {1200, "12"}});
    quadrante(p, x0 + 80, dy, 21, std::fmod(h, 1000.0), 0, 1000, 0, 360, 200, 100,
              {{0, "0"}, {200, "2"}, {400, "4"}, {600, "6"}, {800, "8"}}, std::fmod(h, 10000.0) / 10000.0);
    quadrante(p, x0 + 132, dy, 21, s.quota_radar_m, 0, 600, -135, 135, 200, 100,
              {{0, "0"}, {200, "2"}, {400, "4"}, {600, "6"}});
    didascalia(p, x0 + 28, y + 153, "V KM/H", +1);
    didascalia(p, x0 + 80, y + 153, "H M", +1);
    didascalia(p, x0 + 132, y + 153, "RV M", +1);
}

// MFD: cornice, dieci tasti, etichette sullo schermo; l'immagine tra le etichette la disegna la scena
void mfd(Pennello& p, Rettangolo z, bool sinistro, const StrumentiVolo& s) {
    const int x0 = z.x, y = z.y, n = sinistro ? 0 : 1;
    p.smusso(x0 + 2, y + 2, 156, 164, NERI + 4, NERI + 1, NERI + 2);
    const int sx = x0 + 16, sy = y + 28;
    const int col = sinistro ? HUD : AMBRA;
    p.riempi(sx, sy, 128, 11, NERI);
    p.riempi(sx, sy + 101, 128, 11, NERI);
    const int isu = p.registra(Genere::comando, {sx, sy, 128, 11}, "display"), igiu = p.registra(Genere::comando, {sx, sy + 101, 128, 11}, "display");
    p.cornice(sx - 1, sy - 1, 130, 114, s.mfd_attivo == n ? col + 5 : NERI + 1);
    static constexpr std::string_view SU[2][5] = {{"TV", "BL", "LAS", "AGG", "ARMI"}, {"CART", "NAV", "PIAN", "RCS", "PUL"}};
    static constexpr std::string_view GIU[2][5] = {{"×8", "CONT", "INS", "MARC", "PAG"}, {"MIN", "ORA", "+", "−", "MENU"}};
    static constexpr int TINTA[3] = {2, 4, 7};   // per lo stato dell'etichetta
    for (int i = 0; i < 5; ++i) {
        const int bx = sx + 4 + i * 25;
        // i pulsanti sono lisci: la funzione la dice la legenda sullo schermo, accanto a ciascuno, e cambia con la pagina
        for (const int by : {y + 10, y + 146}) p.smusso(bx, by, 18, 12, NERI + 4, NERI, NERI + 3);
        if (s.tasti_mfd_validi) {
            const auto& su = s.tasti_mfd[n][static_cast<std::size_t>(i)];
            const auto& giu = s.tasti_mfd[n][static_cast<std::size_t>(i + 5)];
            p.scrivi(p.f.b7, bx + 9, sy + 2, su.testo, col + TINTA[su.stato], Allinea::centro, -1, Genere::lettura, isu);
            p.scrivi(p.f.b7, bx + 9, sy + 103, giu.testo, col + TINTA[giu.stato], Allinea::centro, -1, Genere::lettura, igiu);
        } else {
            p.scrivi(p.f.b7, bx + 9, sy + 2, SU[sinistro][i], col + (i == s.mfd_acceso[n] ? 7 : 4), Allinea::centro, -1, Genere::lettura, isu);
            p.scrivi(p.f.b7, bx + 9, sy + 103, GIU[sinistro][i], col + 4, Allinea::centro, -1, Genere::lettura, igiu);
        }
    }
}

// Colonna 4: il pannello turchese più vecchio; SPO-15 e firma li disegna la scena
void colonna_minacce(Pennello& p, Rettangolo z) {
    p.smusso(z.x, z.y, 160, 168, TURCHESE + 4, TURCHESE + 1, TURCHESE + 2);
    for (const auto& [vx, vy] : std::initializer_list<std::pair<int, int>>{{3, 3}, {154, 3}, {3, 162}, {154, 162}})
        p.vite(z.x + vx, z.y + vy, SUKHOI + 5, SUKHOI, SUKHOI + 1);
}

void piano_alto(Pennello& p, Rettangolo zpalpebra, Rettangolo zvolo, Rettangolo zs, Rettangolo zd, Rettangolo zm,
                const StrumentiVolo& s) {
    p.apri_pannello("palpebra");
    palpebra(p, zpalpebra, s);
    p.riempi(zvolo.x, zvolo.y, zm.x + zm.w - zvolo.x, zvolo.h, SUKHOI + 2);
    p.apri_pannello("volo");
    colonna_volo(p, zvolo, s);
    p.apri_pannello("mfd_s");
    mfd(p, zs, true, s);
    p.apri_pannello("mfd_d");
    mfd(p, zd, false, s);
    p.apri_pannello("minacce");
    colonna_minacce(p, zm);
}

// --- piano basso e cloche (pannelli.py, f7) ---

int stazione_selettore(int arma) { return std::clamp(arma, 0, 3) >= 2 ? 2 : std::clamp(arma, 0, 1); }

void pannello_armi(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    const int x = z.x, y = z.y, w = z.w, h = z.h;
    pannello(p, x, y, w, h);
    gruppo(p, x + 6, y + 10, w - 12, 84, "ARMAMENTO");
    // la riga dei comandi: la leva protetta e i due selettori
    const Riga r = riga(y + 46, true);
    leva(p, x + 26, r, s.armamento_inserito, "INSER.", "ARM.", s.armamento_inserito ? Coperchio::aperto : Coperchio::chiuso);
    selettore(p, x + 66, r, R_SELETTORE, {"B1", "B2", "L", "CAN"}, s.posizioni ? s.posizione("staz") : stazione_selettore(s.arma_scelta), "STAZ.");
    selettore(p, x + 110, r, R_SELETTORE, {"AUT", "APR", "CHI"}, s.baie_modo, "BAIE", -45, 45);
    // lo sportello del cannone: tre posizioni in riga, con la spia su quella di adesso (0.83.1: erano in colonna, strette contro il bordo)
    static constexpr std::string_view SPORTELLO[3] = {"CHI", "AUT", "APR"};
    scritta(p, x + 11, y + 71, "SPORT.", Allinea::sinistra);
    for (int i = 0; i < 3; ++i) spia_scritta(p, x + 52 + i * 34, y + 74, s.sportello_modo == 2 ? ROSSO : VERDE, s.sportello_modo == i, SPORTELLO[i]);
    // armi rimaste per stazione; la stazione con la baia aperta è segnata
    static constexpr std::string_view NOMI[4] = {"B1", "B2", "L1", "L2"};
    std::string rimaste;
    for (int i = 0; i < 4; ++i) {
        const bool aperta = i < 2 && s.baie_aperte[i];
        rimaste += std::string(NOMI[i]) + (aperta ? "*" : " ") + std::to_string(s.armi_rimaste[i]) + (i < 3 ? " " : "");
    }
    display(p, x + 11, y + 82, w - 22, 9, rimaste);
    gruppo(p, x + 6, y + 102, w - 12, 43, "CARRELLO");
    const Riga rc{y + 120, y + 120, y + 134};
    // leva del carrello col pomello a ruota: su in alto, giù in basso
    const int ly = s.carrello_giu ? y + 129 : y + 121;
    p.riempi(x + 25, ly - 12, 3, 12, NERI + 5);
    p.disco(x + 26, ly, 6, ROSSI + 2);
    p.cerchio(x + 26, ly, 6, ROSSI + 3);
    for (int i = 0; i < 3; ++i) {
        spia_tonda(p, x + 46 + i * 10, y + 115, VERDE, s.gamba_verde[i]);
        spia_tonda(p, x + 46 + i * 10, y + 125, ROSSO, s.gamba_rossa[i]);
    }
    sotto(p, x + 56, rc, s.carrello_giu ? "GIÙ" : "SU");
    // la maniglia del paracadute: tirata, viene in fuori
    const int tirata = s.posizione("parac") ? 3 : 0;
    p.riempi(x + 90, y + 113 - tirata, 16, 5, ROSSI + 2);
    p.riempi(x + 96, y + 117 - tirata, 4, 12 + tirata, ROSSI + 2);
    sotto(p, x + 98, rc, "PARAC.");
    pulsante(p, x + 120, y + 109, 28, 21, "", false, VERDE, true);
    sotto(p, x + 134, rc, "GETTO");
}

// Le capacità dei serbatoi, come nel pannello di F7: 9300 kg in tutto (dossier 09 §5)
constexpr std::array<double, 5> CAPACITA_SERBATOI{2000, 1800, 2100, 2200, 1200};

void pannello_motori(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    const int x = z.x, y = z.y, w = z.w, h = z.h;
    pannello(p, x, y, w, h);
    gruppo(p, x + 6, y + 10, 124, 134, "MOTORI");
    // due righe di strumenti, ognuna con le sue didascalie su una linea: giri e gas a y+84; idraulica e spie del fuoco a y+133
    quadrante_doppio(p, x + 36, y + 54, 24, s.giri[0], s.giri[1], 0, 110, 20, 10,
                     {{0, "0"}, {40, "4"}, {80, "8"}, {100, "10"}}, "GIRI %", y + 84);
    quadrante_doppio(p, x + 98, y + 54, 24, s.temperatura_gas[0], s.temperatura_gas[1], 300, 900, 100, 50,
                     {{300, "3"}, {500, "5"}, {700, "7"}, {900, "9"}}, "T GAS ×100", y + 84);
    quadrante_doppio(p, x + 67, y + 112, 16, s.idraulica_bar[0], s.idraulica_bar[1], 0, 300, 100, 50,
                     {{0, "0"}, {100, "1"}, {200, "2"}, {300, "3"}}, "IDRAUL.", y + 133);
    if (s.tasti_mfd_validi) {
        const Riga rf{y + 120, y + 120, y + 133};
        spia_sotto(p, x + 27, rf, ROSSO, s.fuoco_motore[0], "FUOCO 1");
        spia_sotto(p, x + 107, rf, ROSSO, s.fuoco_motore[1], "FUOCO 2");
    }
    gruppo(p, x + 138, y + 10, 176, 134, "CARBURANTE");
    // capacità: 9300 kg in tutto (dossier 09 §5)
    static constexpr std::string_view NOMI[5] = {"T0", "T1", "T2", "T3", "ALI"};
    double somma = 0.0;
    for (const double kg : s.serbatoi_kg) somma += kg;
    for (int i = 0; i < 5; ++i) {
        const double cap = CAPACITA_SERBATOI[static_cast<std::size_t>(i)];
        const double kg = somma > 0.0 ? s.serbatoi_kg[i] : cap * s.carburante_kg / 9300.0;
        const int bx = x + 150 + i * 24;
        p.riempi(bx, y + 24, 14, 70, NERI);
        const int hh = static_cast<int>(68 * std::clamp(kg / cap, 0.0, 1.0));
        p.riempi(bx + 1, y + 24 + 69 - hh, 12, hh, AMBRA + 5);
        p.scrivi(p.f.cifre5, bx + 7, y + 98, std::to_string(static_cast<int>(std::max(0.0, kg)) / 100), CREMA,
                 Allinea::centro);
        didascalia(p, bx + 7, y + 106, NOMI[i], +1);
    }
    display(p, x + 150, y + 120, 112, 12, "TOT " + intero(s.carburante_kg) + " KG");
    const bool seq = s.posizione("seq_aut") != 0;
    leva(p, x + 288, riga(y + 52), seq, "SEQ.", seq ? "AUT" : "MAN");
    spia_sotto(p, x + 288, Riga{y + 92, y + 92, y + 98}, VERDE, s.baricentro_ok, "BARIC.");
    // 0.90.1: la spia «СЦЕПКА» sotto quella del baricentro, e i kg passati dalla sonda in piccolo sotto il totale (PROPOSTA DI GIOCO)
    if (s.sczepka_mostra) {
        spia_sotto(p, x + 288, Riga{y + 116, y + 116, y + 122}, GIALLO, s.sczepka, "СЦЕПКА");
        if (s.travaso_kg > 0.0) scritta(p, x + 206, y + 135, "TRAVASO +" + intero(s.travaso_kg) + " KG", Allinea::centro);
    }
}

// Un display nel suo incavo (l'ha già fatto il fondo del quadro): la scritta sta in mezzo
void display_quadro(Pennello& p, const Rettangolo& r, std::string_view testo, int colore) {
    const int io = p.registra(Genere::comando, r, "display");
    p.scrivi(p.f.fos, r.x + r.w / 2, r.y + (r.h - 7) / 2, testo, colore, Allinea::centro, -1, Genere::lettura, io);
}
// La leva protetta: la stessa corsa di leva(), col coperchio in lamiera piegata. Aperto, sta ribaltato sopra la leva, sotto la didascalia (regola 7)
void leva_quadro(Pennello& p, int x, const Riga& r, bool su, std::string_view alto, std::string_view basso) {
    const int y = r.y;
    const auto lamiera = [&](int yy, int h) {
        p.riempi(x - 6, yy, 13, h, ROSSI + 2);
        p.linea(x - 6, yy, x + 6, yy, ROSSI + 3), p.linea(x - 6, yy, x - 6, yy + h - 1, ROSSI + 3);
        p.linea(x - 6, yy + h - 1, x + 6, yy + h - 1, ROSSI), p.linea(x + 6, yy, x + 6, yy + h - 1, ROSSI);
        p.linea(x + 5, yy + 1, x + 5, yy + h - 2, ROSSI + 1);
    };
    if (!su) {
        lamiera(y - 11, 23);
        // le nervature del coperchio e la cerniera
        for (int k = 0; k < 4; ++k) p.linea(x - 3, y - 6 + k * 4, x + 3, y - 6 + k * 4, ROSSI + 1), p.linea(x - 3, y - 5 + k * 4, x + 3, y - 5 + k * 4, ROSSI + 3);
        p.linea(x - 5, y - 12, x + 5, y - 12, NERI + 3);
    } else {
        lamiera(y - 18, 5);   // un punto sotto l'ombra della didascalia
        p.disco(x, y, 5, NERI);
        p.disco(x, y, 4, NERI + 2);
        for (int g = 0; g < 360; g += 15) {
            const double a = rad(g), l = -std::sin(a) * 0.62 + std::cos(a) * 0.78;
            p.punto(x + arr(std::sin(a) * 4.4), y - arr(std::cos(a) * 4.4), l > 0.4 ? NERI + 5 : l > -0.3 ? NERI + 3 : NERI + 1);
        }
        p.riempi(x - 1, y - 9, 3, 10, NERI + 5);
        p.linea(x - 1, y - 9, x - 1, y, NERI + 6), p.linea(x + 1, y - 8, x + 1, y, NERI + 3);
        p.disco(x, y - 9, 2, NERI + 6);
        p.punto(x - 1, y - 10, NERI + 7), p.punto(x, y - 10, NERI + 7);
        p.punto(x + 1, y - 7, NERI + 4);
    }
    if (!alto.empty()) sopra(p, x, r, alto);
    if (!basso.empty()) sotto(p, x, r, basso);
}
// Una manopolina zigrinata con l'indice
void manopola(Pennello& p, int x, int y, int r, double gradi) {
    p.disco(x + 1, y + 2, r, SUKHOI);
    p.disco(x, y, r, NERI + 1);
    p.disco(x, y, r - 2, NERI + 2);
    p.linea(x - r / 2, y - r + 3, x + r / 2 - 1, y - r + 3, NERI + 3);
    zigrino(p, x, y, r);
    const double a = rad(gradi);
    p.linea(x + std::sin(a), y - std::cos(a), x + std::sin(a) * (r - 1), y - std::cos(a) * (r - 1), NERI + 7);
}

// --- i materiali delle parti nuove (nodo 112; docs/14 §4) ---
//
// Vernice, ghiere, vetri, incavi e lampade delle due colonne nuove, dell'abitacolo e della cornice. Ogni materiale usa almeno quattro gradini della
// sua rampa; la luce viene dall'alto a sinistra; il retino passa solo fra gradini vicini, sulla matrice di Bayer ferma sullo schermo. L'usura esce da
// un seme fisso: è uguale a ogni avvio, e sotto le scritte non c'è (Cockpit::prepara_fondi la toglie). I gradini chiari dei neri (5–7) di notte
// brillano come le scritte: qui non si usano per il metallo.

// La vernice di un pannello, su fondo base + 2: la luce che entra da sopra a sinistra, l'ombra della palpebra sulle prime dieci righe, il basso più scuro,
// la grana (un punto su cento per parte), i graffi, chiari sopra e scuri sotto, e i bordi consumati
void vernice(Tela& t, const Rettangolo& r, int base, int seme, bool palpebra_sopra = true) {
    for (int y = 0; y < r.h; ++y)
        for (int x = 0; x < r.w; ++x) {
            const int X = r.x + x, Y = r.y + y;
            int c = base + 2;
            const double sopra = palpebra_sopra && y < 10 ? 0.75 * (1.0 - y / 10.0) : 0.0;
            const double sotto = 0.30 * std::max(0.0, (y - r.h * 0.55) / (r.h * 0.45));
            const double luce = palpebra_sopra && y < 12 ? 0.0 : 0.16 * std::max(0.0, 1.0 - std::hypot(x / (r.w * 0.55), (y - 12) / (r.h * 0.45)));
            if (retino(X, Y, sopra + sotto)) c = base + 1;
            else if (retino(X + 2, Y + 1, luce)) c = base + 3;
            const double g = grana(x, y, seme);
            if (g < 0.011) c = base + 3;
            else if (g > 0.989) c = base + 1;
            t.pixel(X, Y, u8(c));
        }
    const auto a_caso = [&](int k, int da, int a) { return da + static_cast<int>(grana(k, 31, seme + 5) * (a - da)); };
    for (int k = 0; k < 10; ++k) {
        const int gx = a_caso(3 * k, 5, r.w - 15), gy = a_caso(3 * k + 1, 12, r.h - 6), n = a_caso(3 * k + 2, 3, 11), giu = k % 3 == 0 ? 2 : 4;
        for (int i = 0; i < n; ++i) {
            t.pixel(r.x + gx + i, r.y + gy + i / giu, u8(base + 4));
            t.pixel(r.x + gx + i, r.y + gy + i / giu + 1, u8(base + 1));
        }
    }
}
// Il bordo di un pannello: filo chiaro sopra e a sinistra, scuro sotto e a destra, coi tratti dove la vernice è andata via
void bordo_pannello(Tela& t, const Rettangolo& r, int base, int seme) {
    for (int x = 0; x < r.w; ++x) {
        t.pixel(r.x + x, r.y, u8(base + (grana(x / 3, 1, seme) < 0.16 ? 6 : 4)));
        t.pixel(r.x + x, r.y + r.h - 1, u8(base));
        if (x > 0 && x < r.w - 1 && grana(x / 4, 2, seme) < 0.07) t.pixel(r.x + x, r.y + r.h - 2, u8(base + 4));
    }
    for (int y = 0; y < r.h; ++y) {
        t.pixel(r.x, r.y + y, u8(base + (grana(y / 3, 3, seme) < 0.14 ? 6 : 4)));
        t.pixel(r.x + r.w - 1, r.y + y, u8(base));
    }
}
// Un incavo nel pannello, col vetro o lo schermo in fondo: il labbro è in ombra dove la luce non arriva, in luce dalla parte opposta
void incavo(Tela& t, const Rettangolo& r, int base) {
    const auto o = [&](int x0, int x1, int y, int c) { t.linea_orizzontale(x0, x1, y, u8(c)); };
    const auto v = [&](int x, int y0, int y1, int c) { t.linea_verticale(x, y0, y1, u8(c)); };
    const int x0 = r.x, y0 = r.y, x1 = r.x + r.w - 1, y1 = r.y + r.h - 1;
    t.rettangolo_pieno(x0, y0, r.w, r.h, u8(NERI));
    o(x0 - 2, x1 + 1, y0 - 2, base + 1), v(x0 - 2, y0 - 2, y1 + 1, base + 1);
    o(x0 - 1, x1 + 2, y1 + 2, base + 4), v(x1 + 2, y0 - 1, y1 + 2, base + 4);
    o(x0 - 1, x1 + 1, y0 - 1, NERI + 1), v(x0 - 1, y0 - 1, y1 + 1, NERI + 1);
    o(x0, x1 + 1, y1 + 1, NERI + 3), v(x1 + 1, y0, y1 + 1, NERI + 3);
}
// La ghiera di uno strumento: un anello smaltato a cinque gradini, che fuori prende la luce e dentro la perde, il quadrante nero e quattro viti
void ghiera(Pennello& p, Tela& t, int cx, int cy, int r) {
    // la sua ombra sul pannello, in basso a destra
    for (int y = -r - 6; y <= r + 7; ++y)
        for (int x = -r - 6; x <= r + 7; ++x) {
            const double d = std::hypot(x - 1.5, y - 2.0);
            if (d < r + 5.2 && std::hypot(x, y) > r + 4.4) {
                const int q = t.at(cx + x, cy + y);
                if (q > SUKHOI && q <= SUKHOI + 7) t.pixel(cx + x, cy + y, u8(std::max(q - (d < r + 4.0 ? 2 : 1), static_cast<int>(SUKHOI))));
            }
        }
    for (int y = -r - 5; y <= r + 5; ++y)
        for (int x = -r - 5; x <= r + 5; ++x) {
            const double d = std::hypot(x, y);
            if (d > r + 4.5) continue;
            const double luce = d > 0.0 ? (-x * 0.62 - y * 0.78) / d : 0.0;   // +1 dalla parte della luce
            int c = NERI;
            if (d > r + 3.4) c = luce > 0.55 ? NERI + 4 : luce > 0.05 ? NERI + 3 : luce > -0.5 ? NERI + 2 : NERI + 1;
            else if (d > r + 1.5) c = luce > 0.8 ? NERI + 3 : luce > -0.2 ? NERI + 2 : NERI + 1;
            else if (d > r + 0.5) c = luce > 0.3 ? NERI : luce > -0.55 ? NERI + 1 : NERI + 3;
            t.pixel(cx + x, cy + y, u8(c));
        }
    // il lampo sullo smalto
    const double a = rad(-38);
    for (int k = -3; k <= 3; ++k) t.pixel(cx + arr(std::sin(a + k * 0.055) * (r + 3.7)), cy - arr(std::cos(a + k * 0.055) * (r + 3.7)), u8(std::abs(k) < 2 ? SUKHOI + 7 : SUKHOI + 5));
    for (const int sx : {-1, 1})
        for (const int sy : {-1, 1}) {
            const int d = arr((r + 6) * 0.76);
            p.vite(cx + sx * d - 1, cy + sy * d - 1, SUKHOI + 6, SUKHOI, SUKHOI + 2);
        }
}
// Le tacche della scala, ferme: le maggiori lunghe e, da un raggio di 16 in su, doppie alla base
void tacche(Pennello& p, int cx, int cy, int r, double vmin, double vmax, double a0, double a1, double maggiori, double minori) {
    for (int i = 0;; ++i) {
        const double v = vmin + i * minori;
        if (v > vmax + 1e-6) break;
        const double a = rad(a0 + (v - vmin) / (vmax - vmin) * (a1 - a0));
        const bool lunga = std::abs(std::remainder(v - vmin, maggiori)) < 1e-6;
        const double dentro = r - (lunga ? (r >= 16 ? 5.0 : 4.0) : 2.0);
        p.linea(cx + std::sin(a) * (r - 0.6), cy - std::cos(a) * (r - 0.6), cx + std::sin(a) * dentro, cy - std::cos(a) * dentro, lunga ? NERI + 7 : NERI + 6);
    }
}
// Il vetro: due fasce diagonali di riflesso, un gradino in più a retino rado (al più 3 punti su 16), solo sui neri e fuori dalle cifre
void riflesso(Tela& t, const Rettangolo& r, double forza = 0.19, int cx = 0, int cy = 0, int raggio = 0) {
    for (int y = 0; y < r.h; ++y)
        for (int x = 0; x < r.w; ++x) {
            const int X = r.x + x, Y = r.y + y;
            if (raggio > 0 && std::hypot(X - cx, Y - cy) > raggio) continue;
            const double d = x + y * 0.7;
            const double f = d > r.w * 0.20 && d < r.w * 0.46 ? forza : d > r.w * 0.56 && d < r.w * 0.64 ? forza * 0.6 : 0.0;
            const int q = t.at(X, Y);
            if (q >= NERI && q < NERI + 3 && retino(X, Y, f)) t.pixel(X, Y, u8(q + 1));
        }
}
// Una targhetta nera avvitata, col titolo inciso: il nome della colonna
Rettangolo targhetta(Pennello& p, Tela& t, int cx, int y, int w) {
    const Rettangolo r{cx - w / 2, y, w, 11};
    t.rettangolo_pieno(r.x, r.y, r.w, r.h, u8(NERI + 1));
    p.smusso(r.x, r.y, r.w, r.h, NERI + 4, NERI);
    p.linea(r.x, r.y + r.h, r.x + r.w, r.y + r.h, SUKHOI);
    p.linea(r.x + r.w, r.y + 1, r.x + r.w, r.y + r.h, SUKHOI + 1);
    for (const int x : {r.x + 3, r.x + r.w - 4}) {
        p.punto(x, r.y + 5, SUKHOI + 5);
        p.punto(x + 1, r.y + 6, NERI);
    }
    return r;
}
// Una scanalatura orizzontale fra due gruppi di comandi
void solco(Pennello& p, int x0, int x1, int y) {
    p.linea(x0, y, x1, y, SUKHOI);
    p.linea(x0 + 1, y + 1, x1 + 1, y + 1, SUKHOI + 4);
}

// Una lampada tonda col suo anello: la gemma ha un punto di luce anche da spenta; accesa, un alone attorno al centro
void gemma(Pennello& p, int cx, int cy, int r, int colore, bool acceso) {
    p.disco(cx, cy, r + 1, NERI + 1);
    for (int g = 0; g < 360; g += 12) {
        const double a = rad(g), luce = -std::sin(a) * 0.62 + std::cos(a) * 0.78;
        p.punto(cx + arr(std::sin(a) * (r + 1.4)), cy - arr(std::cos(a) * (r + 1.4)), luce > 0.5 ? NERI + 4 : luce > -0.2 ? NERI + 3 : NERI);
    }
    p.disco(cx, cy, r, spia(colore, acceso ? ACCESO : SPENTO));
    if (acceso) {
        p.disco(cx, cy, r / 2, spia(colore, ALONE));
        p.linea(cx - r / 2, cy + r, cx + r / 2, cy + r, spia(colore, 1));
        p.linea(cx + r, cy - r / 2, cx + r, cy + r / 2, spia(colore, 1));
    } else {
        p.punto(cx - r / 2, cy - r / 2, spia(colore, 1));
        p.punto(cx - r / 2 + 1, cy - r / 2, spia(colore, 1));
        p.punto(cx - r / 2, cy - r / 2 + 1, spia(colore, 1));
    }
}
// Una lampada rettangolare con la scritta: sotto la scritta il colore è uno solo, il rilievo sta nelle righe di bordo
void lampada_scritta(Pennello& p, int x, int y, int w, int h, int colore, bool acceso, std::string_view testo) {
    p.cornice(x - 1, y - 1, w + 2, h + 2, NERI);
    p.riempi(x, y, w, h, spia(colore, acceso ? ACCESO : SPENTO));
    p.linea(x, y, x + w - 1, y, acceso ? spia(colore, ALONE) : NERI + 2);
    p.linea(x, y + h - 1, x + w - 1, y + h - 1, acceso ? spia(colore, 1) : NERI + 1);
    p.linea(x + 1, y + h + 1, x + w + 1, y + h + 1, SUKHOI + 4);
    const int io = p.registra(Genere::comando, {x, y, w, h}, "lampada");
    p.scrivi(p.f.b7, x + w / 2, y + (h - 7) / 2, testo, acceso ? NERI : NERI + 5, Allinea::centro, -1, Genere::lettura, io);
}
// Un tasto luminoso: sporge dal pannello, e acceso è verde
void tasto_luminoso(Pennello& p, int x, int y, int w, int h, std::string_view testo, bool acceso) {
    p.cornice(x - 1, y - 1, w + 2, h + 2, NERI);
    p.linea(x, y + h + 1, x + w + 1, y + h + 1, SUKHOI);
    p.riempi(x, y, w, h, acceso ? spia(VERDE, ACCESO) : NERI + 2);
    p.linea(x, y, x + w - 1, y, acceso ? spia(VERDE, ALONE) : NERI + 4);
    p.linea(x, y, x, y + h - 1, acceso ? spia(VERDE, ALONE) : NERI + 4);
    for (const int k : {1, 2}) p.linea(x + k, y + h - k, x + w - 1, y + h - k, acceso ? spia(VERDE, 1) : k == 1 ? NERI : NERI + 1);
    p.linea(x + w - 1, y + 1, x + w - 1, y + h - 1, acceso ? spia(VERDE, 1) : NERI);
    const int io = p.registra(Genere::comando, {x, y, w, h}, "pulsante");
    p.scrivi(p.f.b7, x + w / 2, y + (h - 1 - 7) / 2, testo, acceso ? NERI : CREMA, Allinea::centro, -1, Genere::lettura, io);
}
// Una lancetta affusolata, larga alla radice, con la coda
void lancetta(Pennello& p, int cx, int cy, double lunga, double gradi, int c, int c_ombra) {
    const double a = rad(gradi), s = std::sin(a), k = std::cos(a);
    p.linea(cx + 1 - s * 3.0, cy + 1 + k * 3.0, cx + 1 + s * lunga, cy + 1 - k * lunga, c_ombra);
    p.linea(cx - s * 4.0, cy + k * 4.0, cx + s * lunga, cy - k * lunga, c);
    const double ox = k * 0.8, oy = s * 0.8;
    p.linea(cx + ox - s * 2.0, cy + oy + k * 2.0, cx + ox + s * lunga * 0.55, cy + oy - k * lunga * 0.55, c);
}
void mozzo(Pennello& p, int cx, int cy) {
    p.disco(cx, cy, 2, NERI + 3);
    p.punto(cx - 1, cy - 1, SUKHOI + 7);
    p.punto(cx, cy - 1, SUKHOI + 5);
    p.punto(cx + 1, cy + 2, NERI + 1);
    p.punto(cx + 2, cy + 1, NERI + 1);
}

// --- le due colonne nuove del pannello frontale (nodo 112; docs/14 §3.1) ---
//
// Nessun apparato inventato: ogni strumento legge un valore che la simulazione ha già, e ogni comando è uno che c'era (F7, F8, F9 o la pagina SAU).
// Le grandezze coincidono con quelle dei pannelli `motori` e `armi` di F7, e le parole hanno le stesse abbreviazioni.
namespace qm {   // il quadro dei motori: relativo alla sua zona
constexpr int GIRI_X = 31, GAS_X = 129, CY = 45, R = 21, TITOLI_Y = 73;
constexpr int LAMPADA_X[2] = {67, 93}, FUOCO_Y = 36, PC_Y = 56, NUMERI_Y = 65;
constexpr int BARRA_X = 9, PASSO = 15, BARRA_Y = 86, BARRA_W = 10, BARRA_H = 40, NOMI_Y = 129;
constexpr int IDR_X = 105, OLIO_X = 140, PICCOLI_Y = 101, PICCOLO_R = 11, PICCOLI_TITOLI_Y = 119;
constexpr Rettangolo TOTALE{8, 144, 74, 12};
constexpr int SPIA_X[2] = {88, 123}, SPIA_Y[2] = {132, 147}, SPIA_W = 33, SPIA_H = 11;
constexpr double SCALA_DA = -135.0, SCALA_A = 135.0;
}  // namespace qm
namespace qa {   // il quadro delle armi e del SAU
constexpr Rettangolo SCHERMO{7, 19, 90, 81};
constexpr int SAGOMA_X = 30, SAGOMA_Y = 30;   // relativi alla zona
constexpr int LEVA_X = 129, BAIE_Y = 85;
constexpr Riga LEVA{38, 11, 52}, BAIE{BAIE_Y, BAIE_Y, 98};
constexpr int SAU_X = 6, SAU_PASSO = 37, SAU_W = 36, SAU_Y = 112, SAU_H = 14;
constexpr Rettangolo CANALE{44, 132, 18, 12}, ORA{115, 132, 38, 12};
constexpr int MANOPOLA_X = 75, MANOPOLA_Y = 138;
constexpr int SPIE_Y = 155;
}  // namespace qa

// La pianta del Prizrak dal suo modello, coi gradini di luce delle facce: la fa tools/stile/sagoma_quadro.py. 3,14 punti per metro
constexpr int SAGOMA_QW = 45, SAGOMA_QH = 69;
constexpr std::string_view SAGOMA_QUADRO[SAGOMA_QH] = {
    ".............................................",
    "......................5......................",
    "......................5......................",
    "......................5......................",
    ".....................545.....................",
    ".....................545.....................",
    ".....................545.....................",
    ".....................545.....................",
    "....................54415....................",
    "....................54415....................",
    "....................54415....................",
    "....................54415....................",
    "....................54415....................",
    "...................5443115...................",
    "...................5443115...................",
    "...................5443115...................",
    "...................5443115...................",
    "...................5443115...................",
    "...................5441115...................",
    "..................544411115..................",
    "..................544411115..................",
    "..................544411115..................",
    "................5.544411115.5................",
    "...............55.544411115.55...............",
    "...............55.544311115.55...............",
    "...............545444333111515...............",
    "...............544444333111115...............",
    "...............544443333111115...............",
    "...............544443333111115...............",
    "...............544443333111115...............",
    "...............544443333111125...............",
    "...............534443333111135...............",
    "..............53344433331111335..............",
    "..............53344433331111335..............",
    ".............5333444333311113335.............",
    "............543334443333111133325............",
    "...........54333344433333111333225...........",
    "..........5343333444333331113333235..........",
    ".........533433334443333311133332335.........",
    "........54334333344433333111333323335........",
    ".......5433343333444333331113333233325.......",
    "......543333333334442222211133332333325......",
    ".....54433333333344422222111333333333225.....",
    ".....54333333333344422222111333333333325.....",
    "....5433333333333444222221113333333333325....",
    "...544333333333334442222211122333333333225...",
    "..54433333333333334432221111222223333333225..",
    ".5443333333322333344322211112222222223333235.",
    "544433322222223333443222111122222222222222335",
    "533222222222223334443222111122222222222222225",
    "522222222222223334443222111122222222222222115",
    "552222222222223334443222111122222222222221155",
    "..52222222222233344432221111222222222211115..",
    "...552222222223334443222111122222221111155...",
    ".....55333333333331432221111222222222255.....",
    ".......5533333333114322211412222222255.......",
    ".........533333331143222114422222225.........",
    "..........5533331113322211442222255..........",
    "............553311133222114431255............",
    "..............51111442221144435..............",
    "...............511114222114445...............",
    "..............51111131111144445..............",
    "..............51111131111144445..............",
    "..............51111141111144445..............",
    "..............51111141111144445..............",
    "..............55555141111155555..............",
    "...................5311115...................",
    "...................5355515...................",
    "...................55...55...................",
};

void fondo_quadro_motori(Pennello& p, Tela& t) {
    using namespace qm;
    vernice(t, {0, 0, 160, 168}, SUKHOI, 1);
    bordo_pannello(t, {0, 0, 160, 168}, SUKHOI, 1);
    for (const auto& [vx, vy] : std::initializer_list<std::pair<int, int>>{{3, 3}, {154, 3}, {3, 162}, {154, 162}}) p.vite(vx, vy, SUKHOI + 6, SUKHOI, SUKHOI + 1);
    targhetta(p, t, 80, 4, 52);
    for (const int cx : {GIRI_X, GAS_X}) ghiera(p, t, cx, CY, R);
    tacche(p, GIRI_X, CY, R, 0, 110, SCALA_DA, SCALA_A, 20, 10);
    tacche(p, GAS_X, CY, R, 300, 900, SCALA_DA, SCALA_A, 200, 50);
    for (const int cx : {GIRI_X, GAS_X}) riflesso(t, {cx - R, CY - R, 2 * R + 1, 2 * R + 1}, 0.19, cx, CY, R - 1);
    solco(p, 6, 152, 82);
    // i serbatoi: cinque vetri a livello, con le tacche a ogni quarto
    for (int i = 0; i < 5; ++i) {
        const int x = BARRA_X + i * PASSO;
        incavo(t, {x, BARRA_Y, BARRA_W, BARRA_H}, SUKHOI);
        for (int k = 0; k <= 4; ++k) p.linea(x + BARRA_W + 1, BARRA_Y + k * (BARRA_H - 1) / 4, x + BARRA_W + (k % 2 == 0 ? 2 : 1), BARRA_Y + k * (BARRA_H - 1) / 4, CREMA);
    }
    for (const int cx : {IDR_X, OLIO_X}) ghiera(p, t, cx, PICCOLI_Y, PICCOLO_R);
    tacche(p, IDR_X, PICCOLI_Y, PICCOLO_R, 0, 300, SCALA_DA, SCALA_A, 100, 50);
    tacche(p, OLIO_X, PICCOLI_Y, PICCOLO_R, 0, 1, SCALA_DA, SCALA_A, 0.5, 0.125);
    // sotto un quarto d'olio la pressione cala e i cuscinetti scaldano (SistemiAereo::olio_basso): l'arco rosso
    for (double g = SCALA_DA; g <= SCALA_DA + 0.25 * (SCALA_A - SCALA_DA); g += 4.0) p.punto(OLIO_X + arr(std::sin(rad(g)) * (PICCOLO_R - 1.0)), PICCOLI_Y - arr(std::cos(rad(g)) * (PICCOLO_R - 1.0)), spia(ROSSO, ACCESO));
    for (const int cx : {IDR_X, OLIO_X}) riflesso(t, {cx - PICCOLO_R, PICCOLI_Y - PICCOLO_R, 2 * PICCOLO_R + 1, 2 * PICCOLO_R + 1}, 0.19, cx, PICCOLI_Y, PICCOLO_R - 1);
    incavo(t, TOTALE, SUKHOI);
}

void fondo_quadro_armi(Pennello& p, Tela& t) {
    using namespace qa;
    vernice(t, {0, 0, 160, 168}, SUKHOI, 2);
    bordo_pannello(t, {0, 0, 160, 168}, SUKHOI, 2);
    for (const auto& [vx, vy] : std::initializer_list<std::pair<int, int>>{{3, 3}, {154, 3}, {3, 162}, {154, 162}}) p.vite(vx, vy, SUKHOI + 6, SUKHOI, SUKHOI + 1);
    targhetta(p, t, 52, 4, 66);
    incavo(t, SCHERMO, SUKHOI);
    riflesso(t, SCHERMO, 0.17);
    // la pianta: le facce in luce nei gradini bassi del fosforo, il contorno più acceso
    for (int y = 0; y < SAGOMA_QH; ++y)
        for (int x = 0; x < SAGOMA_QW; ++x) {
            const char c = SAGOMA_QUADRO[y][static_cast<std::size_t>(x)];
            if (c == '.') continue;
            constexpr int TINTA[6] = {0, 0, 1, 1, 2, 4};
            const int k = c - '0', X = SAGOMA_X + x, Y = SAGOMA_Y + y;
            t.pixel(X, Y, u8(HUD + TINTA[k] + (k == 1 && retino(X, Y, 0.35) ? 1 : k == 3 && retino(X, Y, 0.35) ? 1 : 0)));
        }
    // il telaio attorno alla leva protetta: una piastra riportata. Il selettore delle baie sta sotto, sulla lamiera: le sue scritte vogliono 57 punti
    const Rettangolo pi{102, 8, 54, 54};
    p.linea(pi.x, pi.y, pi.x + pi.w - 1, pi.y, SUKHOI + 4);
    p.linea(pi.x, pi.y, pi.x, pi.y + pi.h - 1, SUKHOI + 4);
    p.linea(pi.x, pi.y + pi.h - 1, pi.x + pi.w - 1, pi.y + pi.h - 1, SUKHOI);
    p.linea(pi.x + pi.w - 1, pi.y, pi.x + pi.w - 1, pi.y + pi.h - 1, SUKHOI);
    solco(p, 6, 152, 129);
    solco(p, 6, 152, 147);
    incavo(t, CANALE, SUKHOI);
    incavo(t, ORA, SUKHOI);
}

// I pannelli nuovi si disegnano sopra il loro fondo, già pronto
void posa_fondo(Tela& t, const Rettangolo& z, const Tela& fondo) {
    for (int y = 0; y < std::min(z.h, fondo.altezza()); ++y) std::copy_n(fondo.dati() + static_cast<std::ptrdiff_t>(y) * fondo.larghezza(), std::min(z.w, fondo.larghezza()), t.riga(z.y + y) + z.x);
}

// Le cifre della scala e le due lancette, numerate dal loro colore: 1 bianca, 2 arancio
void quadrante_quadro(Pennello& p, int cx, int cy, int r, double v1, double v2, double vmin, double vmax, const std::vector<Etichetta>& etichette) {
    const auto gradi = [&](double v) { return qm::SCALA_DA + (std::clamp(v, vmin, vmax) - vmin) / (vmax - vmin) * (qm::SCALA_A - qm::SCALA_DA); };
    ++p.interne;
    for (const auto& e : etichette) {
        const double a = rad(gradi(e.valore));
        p.scrivi(p.f.cifre5, arr(cx + std::sin(a) * (r - 10)), arr(cy - std::cos(a) * (r - 10)) - 2, e.testo, NERI + 7, Allinea::centro);
    }
    if (r >= 16) {
        p.scrivi(p.f.cifre5, cx - 4, cy + r - 8, "1", NERI + 7, Allinea::centro);
        p.scrivi(p.f.cifre5, cx + 4, cy + r - 8, "2", ARANCIO, Allinea::centro);
    }
    --p.interne;
    const double lunga = r >= 16 ? r - 5.0 : r - 3.0;
    lancetta(p, cx, cy, lunga - (r >= 16 ? 2.0 : 1.0), gradi(v2), ARANCIO, NERI + 1);
    lancetta(p, cx, cy, lunga, gradi(v1), NERI + 7, NERI + 1);
    mozzo(p, cx, cy);
}

void quadro_motori(Pennello& p, Tela& t, const Rettangolo& z, const StrumentiVolo& s, const Tela& fondo) {
    using namespace qm;
    const int x = z.x, y = z.y;
    posa_fondo(t, z, fondo);
    p.scrivi(p.f.b7, x + 80, y + 6, "MOTORI", CREMA, Allinea::centro, -1, Genere::titolo);
    quadrante_quadro(p, x + GIRI_X, y + CY, R, s.giri[0], s.giri[1], 0, 110, {{0, "0"}, {40, "4"}, {80, "8"}, {100, "10"}});
    quadrante_quadro(p, x + GAS_X, y + CY, R, s.temperatura_gas[0], s.temperatura_gas[1], 300, 900, {{300, "3"}, {500, "5"}, {700, "7"}, {900, "9"}});
    didascalia(p, x + GIRI_X, y + TITOLI_Y, "GIRI %", +1);
    didascalia(p, x + GAS_X, y + TITOLI_Y, "T GAS ×100", +1);
    // le lampade del fuoco, che premute scaricano l'estintore, e quelle del postbruciatore
    didascalia(p, x + 80, y + 19, "FUOCO", -1);
    scritta(p, x + 80, y + PC_Y - 3, "PC");
    static constexpr std::string_view NUMERI[2] = {"1", "2"};
    for (std::size_t i = 0; i < 2; ++i) {
        gemma(p, x + LAMPADA_X[i], y + FUOCO_Y, 5, ROSSO, s.fuoco_motore[i]);
        gemma(p, x + LAMPADA_X[i], y + PC_Y, 4, GIALLO, s.postbruciatore[i]);
        didascalia(p, x + LAMPADA_X[i], y + NUMERI_Y, NUMERI[i], +1);
    }
    // i serbatoi: gli stessi numeri del pannello di F7
    static constexpr std::string_view NOMI[5] = {"T0", "T1", "T2", "T3", "ALI"};
    double somma = 0.0;
    for (const double kg : s.serbatoi_kg) somma += kg;
    for (std::size_t i = 0; i < 5; ++i) {
        const double kg = somma > 0.0 ? s.serbatoi_kg[i] : CAPACITA_SERBATOI[i] * s.carburante_kg / 9300.0;
        const int bx = x + BARRA_X + static_cast<int>(i) * PASSO, by = y + BARRA_Y, hh = arr(BARRA_H * std::clamp(kg / CAPACITA_SERBATOI[i], 0.0, 1.0));
        if (hh > 0) {
            // il liquido fa cilindro: in luce a sinistra, in ombra a destra, e il pelo più chiaro
            p.riempi(bx, by + BARRA_H - hh, BARRA_W, hh, AMBRA + 4);
            p.riempi(bx + 1, by + BARRA_H - hh, 3, hh, AMBRA + 5);
            p.riempi(bx + 7, by + BARRA_H - hh, 2, hh, AMBRA + 3);
            p.riempi(bx + 9, by + BARRA_H - hh, 1, hh, AMBRA + 2);
            p.linea(bx, by + BARRA_H - hh, bx + BARRA_W - 1, by + BARRA_H - hh, AMBRA + 7);
            if (hh > 1) p.linea(bx + 1, by + BARRA_H - hh + 1, bx + 5, by + BARRA_H - hh + 1, AMBRA + 6);
        }
        didascalia(p, bx + BARRA_W / 2, y + NOMI_Y, NOMI[i], +1);
    }
    display_quadro(p, {x + TOTALE.x, y + TOTALE.y, TOTALE.w, TOTALE.h}, "TOT " + intero(s.carburante_kg) + " KG", AMBRA + 6);
    // idraulica, uno per motore, e il livello dell'olio
    quadrante_quadro(p, x + IDR_X, y + PICCOLI_Y, PICCOLO_R, s.idraulica_bar[0], s.idraulica_bar[1], 0, 300, {});
    quadrante_quadro(p, x + OLIO_X, y + PICCOLI_Y, PICCOLO_R, s.olio[0], s.olio[1], 0, 1, {});
    didascalia(p, x + IDR_X, y + PICCOLI_TITOLI_Y, "IDRAUL.", +1);
    didascalia(p, x + OLIO_X, y + PICCOLI_TITOLI_Y, "OLIO", +1);
    const bool pompe = !s.pompa_spenta[0] && !s.pompa_spenta[1] && !s.pompa_spenta[2] && !s.pompa_spenta[3];
    const auto lampada = [&](int c, int r, std::string_view testo, bool acceso) { lampada_scritta(p, x + SPIA_X[c], y + SPIA_Y[r], SPIA_W, SPIA_H, VERDE, acceso, testo); };
    lampada(0, 0, "POMPE", pompe);
    lampada(1, 0, "BARIC.", s.baricentro_ok);
    lampada(0, 1, "GEN", s.generatore[0] && s.generatore[1]);
    lampada(1, 1, "BATT.", s.batteria);
}

void quadro_armi(Pennello& p, Tela& t, const Rettangolo& z, const StrumentiVolo& s, const Tela& fondo) {
    using namespace qa;
    const int x = z.x, y = z.y;
    posa_fondo(t, z, fondo);
    p.scrivi(p.f.b7, x + 52, y + 6, "ARMI E SAU", CREMA, Allinea::centro, -1, Genere::titolo);
    // lo schermo: l'arma scelta, la pianta con le quattro baie, e quante ne restano
    const Rettangolo sc{x + SCHERMO.x, y + SCHERMO.y, SCHERMO.w, SCHERMO.h};
    const int io = p.registra(Genere::comando, sc, "display");
    const int posto = s.posizioni ? s.posizione("staz") : stazione_selettore(s.arma_scelta);   // B1, B2, laterali, cannone
    const auto fos = [&](int X, int Y, std::string_view testo, int c, Allinea a = Allinea::sinistra) { p.scrivi(p.f.fos, X, Y, testo, c, a, -1, Genere::lettura, io); };
    fos(sc.x + 3, sc.y + 3, s.arma_nome.empty() ? "VUOTA" : s.arma_nome, s.armamento_inserito ? HUD + 7 : HUD + 4);
    // le baie di data/aerei/prizrak/baie.toml: 5 m le principali, 3,1 le laterali. Il centro della pianta è fra due punti: a destra si parte dopo l'asse
    const int ax = x + SAGOMA_X + SAGOMA_QW / 2, sy = y + SAGOMA_Y;
    static constexpr std::string_view NOMI[4] = {"B1", "B2", "L1", "L2"};
    for (std::size_t i = 0; i < 4; ++i) {
        const bool principale = i < 2, destra = i % 2 == 1;
        const int w = principale ? 5 : 3, h = principale ? 17 : 10, dx = principale ? 1 : 4, by = sy + (principale ? 32 : 22);
        const int bx = destra ? ax + dx : ax - dx - w + 1;
        const bool scelta = principale ? posto == static_cast<int>(i) : posto == 2, aperta = principale && s.baie_aperte[i], piena = s.armi_rimaste[i] > 0;
        p.riempi(bx, by, w, h, NERI);
        p.cornice(bx, by, w, h, aperta ? AMBRA + 6 : scelta ? HUD + 7 : HUD + 4);
        if (piena) {
            // la bomba o i missili, dentro
            p.riempi(bx + (w - 1) / 2 - (principale ? 1 : 0), by + 3, principale ? 3 : 1, h - 6, scelta ? HUD + 6 : HUD + 5);
            p.punto(bx + w / 2, by + 2, scelta ? HUD + 7 : HUD + 5);
            if (principale) p.linea(bx + 1, by + h - 3, bx + w - 2, by + h - 3, scelta ? HUD + 7 : HUD + 5);
        }
        if (aperta) {
            // le porte giù, viste di taglio
            const int px = destra ? bx + w : bx - 2;
            p.riempi(px, by + 1, 2, h - 2, AMBRA + 4);
            p.linea(destra ? px + 1 : px, by + 1, destra ? px + 1 : px, by + h - 2, AMBRA + 6);
        }
        // il nome e quante ne restano, ai lati del muso: la stazione scelta è in negativo
        const std::string testo = std::string(NOMI[i]) + " " + std::to_string(s.armi_rimaste[i]);
        const int ty = sy + (principale ? 10 : 1), tx = destra ? sc.x + sc.w - 28 : sc.x + 3;
        if (scelta) p.riempi(tx - 1, ty - 1, 25, 9, HUD + 5);
        fos(tx, ty, testo, scelta ? HUD : piena ? HUD + 6 : HUD + 3);
    }
    if (posto == 3) {
        // il cannone: la canna è a sinistra del muso (lo sportello del modello)
        p.linea(ax - 3, sy + 15, ax - 3, sy + 25, HUD + 7);
        p.linea(ax - 3, sy + 12, ax - 3, sy + 13, AMBRA + 7);
    }
    // la leva protetta e il selettore delle baie, gli stessi comandi di F7
    leva_quadro(p, x + LEVA_X, {y + LEVA.y, y + LEVA.sopra, y + LEVA.sotto}, s.armamento_inserito, "INSER.", "ARM.");
    selettore(p, x + LEVA_X, {y + BAIE.y, y + BAIE.sopra, y + BAIE.sotto}, R_SELETTORE, {"AUT", "APR", "CHI"}, s.baie_modo, "BAIE", -60, 60);   // a 45°, come in F7, le tre scritte si leggevano come una parola
    zigrino(p, x + LEVA_X, y + BAIE_Y, R_SELETTORE);
    // il SAU: i quattro modi che si chiamano da un tasto. Accesi, il SAU li sta facendo
    const std::pair<std::string_view, bool> SAU[4] = {{"ORIZZ.", s.sau_orizzonte}, {"QUOTA", s.sau_quota}, {"ROTTA", s.sau_rotta}, {"SUOLO", s.sau_suolo}};
    for (int i = 0; i < 4; ++i) tasto_luminoso(p, x + SAU_X + i * SAU_PASSO, y + SAU_Y, SAU_W, SAU_H, SAU[i].first, SAU[i].second);
    // il canale della radio e l'ora
    scritta(p, x + 7, y + 135, "CANALE", Allinea::sinistra);
    char b[8];
    std::snprintf(b, sizeof b, "%02d", std::clamp(s.posizione("canale"), 0, 98) + 1);
    display_quadro(p, {x + CANALE.x, y + CANALE.y, CANALE.w, CANALE.h}, b, AMBRA + 7);
    manopola(p, x + MANOPOLA_X, y + MANOPOLA_Y, 6, -150.0 + 300.0 * std::clamp(s.posizione("canale"), 0, 19) / 19.0);
    scritta(p, x + 94, y + 135, "ORA", Allinea::sinistra);
    std::snprintf(b, sizeof b, "%02d:%02d", std::clamp(static_cast<int>(s.ore), 0, 23), std::clamp(static_cast<int>(s.minuti), 0, 59));
    display_quadro(p, {x + ORA.x, y + ORA.y, ORA.w, ORA.h}, b, AMBRA + 7);
    // carrello, una spia per gamba; flap e aerofreno. Si leggono: i comandi stanno in F7 e F8
    for (int i = 0; i < 3; ++i) gemma(p, x + 10 + i * 9, y + SPIE_Y, 2, s.gamba_rossa[i] ? ROSSO : VERDE, s.gamba_rossa[i] || s.gamba_verde[i]);
    scritta(p, x + 34, y + SPIE_Y - 3, "CARR.", Allinea::sinistra);
    gemma(p, x + 69, y + SPIE_Y, 2, VERDE, s.flap_tacca > 0);
    scritta(p, x + 75, y + SPIE_Y - 3, "FLAP", Allinea::sinistra);
    gemma(p, x + 107, y + SPIE_Y, 2, GIALLO, s.aerofreno_aperto);
    scritta(p, x + 113, y + SPIE_Y - 3, "FRENO", Allinea::sinistra);
}

// Bussola a tamburo: le decine di gradi scorrono sotto la linea di fede rossa
void bussola(Pennello& p, int x, int y, double prua) {
    p.riempi(x, y, 60, 22, NERI);
    p.cornice(x - 1, y - 1, 62, 24, NERI + 3);
    const int cx = x + 30;
    constexpr double PX_GRADO = 3.0;
    prua = std::fmod(std::fmod(prua, 360.0) + 360.0, 360.0);
    p.ritaglia(x, y, x + 60, y + 22);
    ++p.interne;
    const int d0 = static_cast<int>(std::floor(prua / 10.0));
    for (int d = d0 - 2; d <= d0 + 3; ++d) {
        const int px = arr(cx + (d * 10 - prua) * PX_GRADO);
        char b[4];
        std::snprintf(b, sizeof b, "%02d", ((d % 36) + 36) % 36);
        p.scrivi(p.f.b10, px, y + 6, b, CREMA, Allinea::centro);
        p.riempi(arr(cx + (d * 10 + 5 - prua) * PX_GRADO), y + 10, 2, 2, CREMA);
    }
    --p.interne;
    p.senza_ritaglio();
    p.linea(cx, y, cx, y + 5, spia(ROSSO, ACCESO));
}

void pannello_riserva(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    const int x = z.x, y = z.y, w = z.w, h = z.h;
    pannello(p, x, y, w, h, true);
    gruppo(p, x + 6, y + 10, w - 12, 134, "RISERVA", TURCHESE + 2);
    kpp(p, x + 34, y + 46, 18, s.kpp_becc_deg, s.kpp_rollio_deg);
    quadrante(p, x + 84, y + 44, 15, s.velocita_kmh, 0, 1600, -135, 135, 400, 200, {{0, "0"}, {800, "8"}});
    quadrante(p, x + 126, y + 44, 15, std::fmod(std::max(0.0, s.quota_m), 1000.0), 0, 1000, 0, 360, 200, 100,
              {{0, "0"}, {500, "5"}});
    didascalia(p, x + 84, y + 64, "V", +1);
    didascalia(p, x + 126, y + 64, "H", +1);
    orologio(p, x + 40, y + 110, 20, s.ore, s.minuti);
    bussola(p, x + 82, y + 98, s.bussola_deg);
    didascalia(p, x + 112, y + 126, "BUSSOLA", +1);
}

// La cloche, con i tasti numerati e la legenda sul pavimento
// r: il riquadro della vista
void cloche(Pennello& p, Rettangolo z, const Rettangolo& r) {
    const int x = z.x, y = z.y, cx = x + z.w / 2, fondo = r.y + r.h;
    // la legenda sta sul pavimento, a tutta larghezza: il suo «gruppo» è la fascia sotto i pannelli, senza cornice
    p.registra(Genere::gruppo, {r.x - 3, y - 3, r.w + 6, fondo - y + 6}, "");
    p.poligono({{cx - 26, fondo}, {cx - 16, y + 60}, {cx + 16, y + 60}, {cx + 26, fondo}}, NERI + 2);
    p.poligono({{cx - 14, y + 66}, {cx - 11, y + 18}, {cx + 11, y + 18}, {cx + 14, y + 66}}, NERI + 3);
    p.poligono({{cx - 18, y + 22}, {cx - 16, y + 4}, {cx + 16, y + 4}, {cx + 18, y + 22}}, NERI + 2);
    p.linea(cx - 16, y + 4, cx + 16, y + 4, NERI + 4);
    struct Tasto {
        int x, y;
        std::string_view testo;
        int colore;
    };
    const Tasto tasti[7] = {{cx, y + 40, "GRILLETTO: CANNONE E SGANCIO", ROSSI + 2},
                            {cx - 4, y + 13, "AGGANCIO A DUE SCATTI", NERI + 6},
                            {cx - 10, y + 9, "CAPPELLO: CURSORE", NERI + 5},
                            {cx + 9, y + 9, "CAPPELLO: COMPENSATORE", NERI + 5},
                            {cx + 13, y + 18, "AUTOPILOTA FUORI", ROSSI + 3},
                            {cx - 13, y + 18, "RITORNO ALL'ORIZZONTE", ARANCIO},
                            {cx + 4, y + 13, "LASER", NERI + 6}};
    // i richiami vanno dalla parte del tasto, in ordine dall'alto: le linee non si incrociano
    int riga_y[7];
    for (const bool sinistra : {true, false}) {
        std::vector<std::pair<int, int>> voci;   // (y, indice)
        for (int i = 0; i < 7; ++i)
            if ((tasti[i].x <= cx) == sinistra) voci.emplace_back(tasti[i].y, i);
        std::sort(voci.begin(), voci.end());
        for (std::size_t k = 0; k < voci.size(); ++k) riga_y[voci[k].second] = y + 6 + static_cast<int>(k) * 18;
    }
    for (int i = 0; i < 7; ++i) p.disco(tasti[i].x, tasti[i].y, 2, tasti[i].colore);
    for (int i = 0; i < 7; ++i) {
        const bool sinistra = tasti[i].x <= cx;
        const int ly = riga_y[i], lx = sinistra ? cx - 84 : cx + 84;
        const Allinea a = sinistra ? Allinea::destra : Allinea::sinistra;
        p.linea(tasti[i].x, tasti[i].y, lx, ly + 3, NERI + 4);
        p.scrivi(p.f.cifre5, lx + (sinistra ? -4 : 4), ly + 1, std::to_string(i + 1), CREMA, a);
        p.scrivi(p.f.b7, lx + (sinistra ? -12 : 12), ly, tasti[i].testo, CREMA, a);
    }
}

// --- console (pannelli.py, f8 e f9) ---

// Davanzale del tettuccio sotto il fianco fuori, e il fondo della console
void davanzale(Pennello& p, Rettangolo mondo, const Rettangolo& r) {
    const int y = mondo.y + mondo.h;
    p.riempi(r.x, y - 12, r.w, 12, SUKHOI);
    p.linea(r.x, y - 12, r.x + r.w - 1, y - 12, SUKHOI + 3);
    p.riempi(r.x, y, r.w, r.y + r.h - y, NERI + 1);
}

void manette(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    const int x = z.x, y = z.y, w = z.w, h = z.h;
    pannello(p, x, y, w, h);
    gruppo(p, x + 6, y + 12, w - 12, h - 22, "MANETTE");
    for (const int lx : {x + 56, x + 100}) p.riempi(lx - 2, y + 34, 5, 172, NERI);
    // la scala a sinistra delle guide: i nomi centrati in una colonna, le linee fino alle guide
    for (const auto& [nome, dy] : std::initializer_list<std::pair<std::string_view, int>>{
             {"PC", 40}, {"MAX", 92}, {"", 140}, {"MIN", 176}, {"ARR", 200}}) {
        p.linea(x + 40, y + dy, x + 113, y + dy, nome.empty() ? NERI + 4 : CREMA);
        if (!nome.empty()) scritta(p, x + 24, y + dy - 3, nome);
    }
    // il fermo del postbruciatore: la barra rossa, col suo nome nella colonna della scala (0.83.1: stava scritto sopra le guide)
    p.riempi(x + 44, y + 64, 66, 4, ROSSI + 2);
    scritta(p, x + 24, y + 59, "FERMO");
    scritta(p, x + 24, y + 68, "PC");
    // i flap, accanto alle manette: quattro tacche e la leva. La barretta: dove sono davvero
    static constexpr std::string_view TACCHE[4] = {"SU", "10", "20", "30"};
    p.riempi(x + 121, y + 34, 3, 62, NERI);
    for (int i = 0; i < 4; ++i) {
        p.linea(x + 117, y + 40 + i * 17, x + 127, y + 40 + i * 17, CREMA);
        scritta(p, x + 129, y + 37 + i * 17, TACCHE[i], Allinea::sinistra);
    }
    const int ly_flap = y + 40 + std::clamp(s.flap_tacca, 0, 3) * 17;
    p.riempi(x + 116, ly_flap - 3, 12, 6, NERI + 6);
    didascalia(p, x + 122, y + 24, "FLAP", -1);
    p.riempi(x + 116, y + 100, 13, 3, NERI + 2);
    p.riempi(x + 116, y + 100, static_cast<int>(13.0 * std::clamp(s.flap_gradi / 30.0, 0.0, 1.0)), 3, HUD + 6);
    // l'aerofreno: una lampada
    spia_sotto(p, x + 127, Riga{y + 116, y + 116, y + 122}, GIALLO, s.aerofreno_aperto, "AER.");
    // il carrello d'emergenza: la maniglia rossa
    const int em = s.posizione("carr_em") ? 3 : 0;
    p.riempi(x + 120, y + 150 - em, 14, 5, ROSSI + 2);
    p.riempi(x + 125, y + 154 - em, 4, 10 + em, ROSSI + 2);
    scritta(p, x + 127, y + 168, "CARR.");
    scritta(p, x + 127, y + 177, "EM.");
    // impugnature: la sommità a y+100 con la manetta all'86 %, a y+38 sul postbruciatore
    int gy[2];
    for (int i = 0; i < 2; ++i)
        gy[i] = s.postbruciatore[i] ? y + 38 : y + 160 - arr(70 * std::clamp(s.manetta[i], 0.0, 1.0));
    const int lxs[2] = {x + 56, x + 100};
    for (int i = 0; i < 2; ++i) {
        p.riempi(lxs[i] - 13, gy[i], 26, 46, NERI + 2);
        p.smusso(lxs[i] - 13, gy[i], 26, 46, NERI + 4, NERI);
    }
    struct Tasto {
        int x, dy, manetta;
        std::string_view testo;
    };
    const Tasto tasti[6] = {{x + 48, 8, 0, "RADAR EMISSIONE"}, {x + 64, 8, 0, "FRENO AER."}, {x + 48, 24, 0, "BENGALA"},
                            {x + 64, 24, 0, "CHAFF"},          {x + 92, 8, 1, "RADIO"},      {x + 108, 8, 1, "CAMPO TORRETTA"}};
    ++p.interne;   // i numeri stanno sulle impugnature, e si muovono con loro
    for (int i = 0; i < 6; ++i) {
        const int by = gy[tasti[i].manetta] + tasti[i].dy;
        p.disco(tasti[i].x, by, 3, i == 0 ? ROSSI + 2 : NERI + 6);
        p.scrivi(p.f.cifre5, tasti[i].x, by + 5, std::to_string(i + 1), CREMA, Allinea::centro);
    }
    --p.interne;
    for (int i = 0; i < 6; ++i) scritta(p, x + 14, y + 206 + (i + 1) * 11, std::to_string(i + 1) + " " + std::string(tasti[i].testo), Allinea::sinistra);
}

void console_sinistra(Pennello& p, const std::vector<std::pair<std::string, Rettangolo>>& zone,
                      const StrumentiVolo& s) {
    for (const auto& [id, z] : zone) {
        const int x = z.x, y = z.y, w = z.w, h = z.h;
        p.apri_pannello(id);
        if (id == "manette") {
            manette(p, z, s);
        } else if (id == "avviamento") {
            pannello(p, x, y, w, h);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "AVVIAMENTO");
            const Riga r = riga(y + 50);
            leva(p, x + 30, r, !s.motore_fermo[0], "MOT 1", "ACC");
            leva(p, x + 66, r, !s.motore_fermo[1], "MOT 2", "ACC");
            leva(p, x + 102, r, s.posizione("pompa_acc") != 0, "POMPA", "ACC");
            pulsante(p, x + 128, y + 41, 44, 18, "AVVIO");
            spia_scritta(p, x + 136, r.sotto + 3, VERDE, s.accensione, "ACCENS.");
        } else if (id == "carburante_pompe") {
            pannello(p, x, y, w, h);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "POMPE E SEQUENZA");
            const Riga r = riga(y + 50);
            for (int i = 0; i < 4; ++i) leva(p, x + 24 + i * 28, r, !s.pompa_spenta[i], "P" + std::to_string(i + 1));
            selettore(p, x + 163, r, R_SELETTORE, {"AUT", "MAN"}, s.posizione("seq_pompe"), "SEQ.", -45, 45);
            spia_scritta(p, x + 16, r.sotto + 3, VERDE, s.baricentro_ok, s.sonda_mostra ? "BARIC. IN LIMITE" : "BARICENTRO IN LIMITE");   // 0.90: più corta, per la leva SONDA
            // 0.90: la leva della sonda (su: fuori), fra le pompe e la sequenza
            if (s.sonda_mostra) leva(p, x + 130, r, s.sonda_leva, "", "SONDA");
        } else if (id == "contromisure") {
            pannello(p, x, y, w, h);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "CONTROMISURE");
            const Riga r = riga(y + 46);
            selettore(p, x + 32, r, R_SELETTORE, {"1", "2", "3", "4"}, s.posizione("progr"), "PROGR.");
            selettore(p, x + 80, r, R_SELETTORE, {"1", "2", "4", "8"}, s.posizione("salva"), "SALVA");
            display(p, x + 108, y + 26, 72, 12, "PPR " + std::to_string(s.ppr));
            display(p, x + 108, y + 42, 72, 12, "PPI " + std::to_string(s.ppi));
            pulsante(p, x + 108, y + 60, 72, 16, "LANCIO");
        } else if (id == "luci") {
            pannello(p, x, y, w, h);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "LUCI");
            const Riga r = riga(y + 46);
            selettore(p, x + 35, r, R_SELETTORE, {"SPE", "DEB", "FOR"}, s.luci_nav, "NAVIG.", -45, 45);
            selettore(p, x + 93, r, R_SELETTORE, {"SPE", "ACC"}, s.luci_formazione ? 1 : 0, "FORMAZ.", -45, 45);
            selettore(p, x + 139, r, R_SELETTORE, {"0", "1", "2", "3"}, s.uv, "UV");
            selettore(p, x + 173, r, R_SELETTORE, {"0", "1", "2", "3"}, s.luce_rossa, "ROSSA");
            // 0.90: il faro della sonda, sotto le manopole; acceso, il pulsante è acceso
            if (s.sonda_mostra) pulsante(p, x + 62, y + 69, 64, 10, "FARO SONDA", s.faro_sonda, GIALLO);
        } else if (id == "radio") {
            pannello(p, x, y, w, h);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "RADIO R-862");
            // una riga sola per manopole e leve: SILENZIO ha il coperchio, e le manopole grandi vogliono la linea di sotto due punti più giù
            const Riga r = riga(y + 50, true, 2);
            display(p, x + 20, y + 28, 150, 14, s.radio_riga);
            selettore(p, x + 212, r, R_SELETTORE_GRANDE, {"1", "", "", "", "5", "", "", "", "", "10", "", "", "", "", "15", "", "", "", "", "20"}, s.posizione("canale"), "CANALE");
            selettore(p, x + 268, r, R_SELETTORE_GRANDE, {"0", "", "", "MAX"}, s.posizione("volume"), "VOLUME");
            // 0.84.3: la leva SOCCORSO ha tre posizioni, spento, ascolto, ascolto e trasmissione (121,5 non è fra i venti canali: si sceglie qui).
            // Per i nastri di prima resta la leva a due com'era
            if (s.soccorso_due) leva(p, x + 324, r, s.posizione("soccorso") != 0, "SOCCORSO", "ASCOLTO");
            else leva_tre(p, x + 324, r, s.posizione("soccorso"), {"SPE", "ASC", "TRASM"}, "SOCCORSO", "GUARDIA");
            leva(p, x + 372, r, s.posizione("silenzio") != 0, "SILENZIO", "RADIO", s.posizione("silenzio") != 0 ? Coperchio::aperto : Coperchio::chiuso);
            // l'autenticazione: quattro ruote, il lampo, e due spie. Il codice lo dà la carta del giorno
            scritta(p, x + 20, y + 49, "AUT.", Allinea::sinistra);
            ++p.interne;
            for (int i = 0; i < 4; ++i) {
                const std::string nome = "aut_" + std::to_string(i + 1);
                const int qx = x + 42 + i * 15;
                p.riempi(qx, y + 45, 13, 15, NERI);
                p.cornice(qx, y + 45, 13, 15, NERI + 4);
                p.linea(qx + 1, y + 47, qx + 11, y + 47, NERI + 2);
                p.linea(qx + 1, y + 57, qx + 11, y + 57, NERI + 2);
                p.scrivi(p.f.cifre5, qx + 7, y + 50, std::to_string(s.posizione(nome)), CREMA, Allinea::centro);
            }
            --p.interne;
            pulsante(p, x + 106, y + 45, 34, 15, "LAMPO");
            spia_tonda(p, x + 150, y + 52, ROSSO, s.aut_richiesta);
            spia_tonda(p, x + 164, y + 52, VERDE, s.aut_ok);
            spia_scritta(p, x + 24, y + 76, ROSSO, s.trasmette, "TRASMISSIONE: EMETTE");
        }
    }
}

void console_destra(Pennello& p, const std::vector<std::pair<std::string, Rettangolo>>& zone, const StrumentiVolo& s) {
    for (const auto& [id, z] : zone) {
        const int x = z.x, y = z.y, w = z.w, h = z.h;
        p.apri_pannello(id);
        if (id == "navigazione_pnk") {
            pannello(p, x, y, w, h);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "NAVIGAZIONE");
            display(p, x + 16, y + 24, 168, 12, s.nav_riga[0]);
            display(p, x + 16, y + 40, 168, 12, s.nav_riga[1]);
            selettore(p, x + 36, riga(y + 75), R_SELETTORE, {"NAV", "ATT", "RIT"}, s.posizione("nav_modo"), "", -45, 45);
            const std::string_view tasti[4] = {"PR-", "PR+", "FIX", "CORR"};
            for (int i = 0; i < 4; ++i) pulsante(p, x + 62 + i * 32, y + 67, 28, 16, tasti[i], i == 2, GIALLO);
        } else if (id == "radar_pannello") {
            pannello(p, x, y, w, h);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "RADAR");
            const Riga r = riga(y + 50, true);
            // sette posizioni non ci stanno scritte: il nome di quella scelta sta sotto
            selettore(p, x + 32, r, R_SELETTORE, {"", "", "", "", "", "", ""}, s.radar_modo, "MODO " + s.radar_nome);
            selettore(p, x + 80, r, R_SELETTORE, {"LAR", "STR"}, s.radar_stretto, "SETTORE", -45, 45);
            leva(p, x + 113, r, s.posizione("pot_rid") != 0, "POT.RID");
            leva(p, x + 151, r, s.relyef, "TERRENO", "", s.relyef ? Coperchio::aperto : Coperchio::chiuso);
            spia_scritta(p, x + 16, y + 80, ROSSO, s.radar_emette, "EMISSIONE");
            {
                static constexpr std::string_view PUL[3] = {"PUL SPE", "PUL GOT", "PUL IZL"};
                const int q = std::clamp(s.posizione("pul"), 0, 2);
                pulsante(p, x + 126, y + 74, 42, 12, PUL[q], q != 0, q == 2 ? ROSSO : GIALLO);
            }
        } else if (id == "guerra_elettronica") {
            pannello(p, x, y, w, h, true);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "GUERRA ELETTRONICA", TURCHESE + 2);
            const Riga r = riga(y + 50);
            selettore(p, x + 34, r, R_SELETTORE, {"SPE", "ATT", "ING"}, s.posizione("disturbo"), "DISTURBO", -45, 45);
            selettore(p, x + 90, r, R_SELETTORE, {"SPE", "1", "2", "1+2"}, s.posizione("localizz"), "LOCALIZZ.");   // 0.77: spento, le sottobande montate a terra
            selettore(p, x + 144, r, R_SELETTORE, {"0", "", "MAX"}, s.posizione("spo_vol"), "SPO-15", -40, 40);
            // 0.83: l'avvisatore di lancio e il disturbatore
            spia_scritta(p, x + 16, y + 80, ROSSO, s.avviso_lancio, "PUSK");
            spia_scritta(p, x + 58, y + 80, s.disturbo_emette ? ROSSO : VERDE, s.disturbo_emette || s.disturbo_pronto, "DIST.");
            pulsante(p, x + 126, y + 74, 42, 12, "TEST");
        } else if (id == "iff") {
            pannello(p, x, y, w, h);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "IFF PAROL'");
            const Riga r = riga(y + 48, true);
            selettore(p, x + 36, r, R_SELETTORE, {"SPE", "1", "2"}, s.posizione("iff_modo"), "MODO", -45, 45);
            display(p, x + 72, y + 41, 50, 14, s.iff_riga);
            leva(p, x + 160, r, s.posizione("iff_pericolo") != 0, "PERICOLO", "", s.posizione("iff_pericolo") != 0 ? Coperchio::aperto : Coperchio::chiuso);
            scritta(p, x + 97, r.sotto, "RISPONDE: EMETTE");
        } else if (id == "sensori_alimentazione") {
            pannello(p, x, y, w, h);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "SENSORI");
            // due righe: le leve col nome sopra, e sotto ognuna la sua spia col nome sotto
            const Riga r = riga(y + 41), rs{y + 60, y + 60, y + 67};
            leva(p, x + 32, r, s.torretta_fuori, "TORRETTA");
            leva(p, x + 88, r, s.termico, "TERMICO");
            leva(p, x + 144, r, s.posizione("irst") != 0, "IRST");
            spia_sotto(p, x + 32, rs, VERDE, s.torretta_fuori, "PRONTA");
            spia_sotto(p, x + 88, rs, GIALLO, s.sensore_caldo, s.sensore_raffr);
            spia_sotto(p, x + 144, rs, VERDE, s.posizione("irst") != 0, "PRONTO");
        } else if (id == "elettrico") {
            pannello(p, x, y, w, h);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "ELETTRICO");
            const Riga r = riga(y + 50);
            leva(p, x + 30, r, s.generatore[0], "GEN 1");
            leva(p, x + 70, r, s.generatore[1], "GEN 2");
            leva(p, x + 110, r, s.batteria, "BATT.");
            display(p, x + 132, y + 43, 38, 14, s.volt);
        } else if (id == "ossigeno") {
            pannello(p, x, y, w, h);
            gruppo(p, x + 6, y + 12, w - 12, h - 20, "OSSIGENO E CONDIZIONAMENTO");
            const Riga r = riga(y + 50);
            quadrante(p, x + 40, y + 40, 18, s.o2_bar, 0, 150, -135, 135, 50, 25,
                      {{0, "0"}, {50, "5"}, {100, "10"}, {150, "15"}});
            sotto(p, x + 40, r, "O2 ×10 BAR");
            spia_sotto(p, x + 100, r, VERDE, s.o2_flusso, "FLUSSO");
            leva(p, x + 150, r, s.posizione("misto") != 0, "APERTO", "CHIUSO");
            selettore(p, x + 220, r, R_SELETTORE, {"FREDDO", "", "", "CALDO"}, s.posizione("temp"), "TEMPERATURA", -90, 90);
            leva(p, x + 290, r, s.posizione("pressur") != 0, "PRESSUR.");
            gruppo(p, x + 330, y + 22, w - 346, 56, "REGISTRATORE");
            display(p, x + 344, y + 43, 110, 14, s.nastro);
            leva(p, x + 500, r, s.posizione("reg") != 0, "REG.", "AUT");
            pulsante(p, x + 530, y + 42, 44, 16, "SEGNA");
        }
    }
}

// --- strisce delle viste alta, sensore e carta (concept_torretta.py, c4) ---

std::string arma_scelta(const StrumentiVolo& s) {
    static constexpr std::string_view NOMI[4] = {"B1", "B2", "L1", "L2"};
    const int i = std::clamp(s.arma_scelta, 0, 3);
    std::string t = std::string(NOMI[i]) + " ";
    if (!s.arma_nome.empty()) t += s.arma_nome + " ";
    return t + "×" + std::to_string(s.armi_rimaste[i]);
}

// SPO-15 in breve (tavola C4): otto spie d'azimut (sinistra 90°, 50°, 30°, 10°, poi destra) e il riquadro col tipo e
// il settore, rosso se c'è l'aggancio
void spo15_breve(Pennello& p, int x, int y, const StrumentiVolo& s, int dentro) {
    p.scrivi(p.f.b7, x, y, "SPO-15", NERI + 6, Allinea::sinistra, -1, Genere::lettura, dentro);
    int acceso = -1, settore = 0;
    if (s.spo_contatto) {
        const double r = std::remainder(s.spo_rilevamento_deg, 360.0), a = std::abs(r);
        const int k = a <= 20 ? 0 : a <= 40 ? 1 : a <= 70 ? 2 : a <= 110 ? 3 : 4;
        constexpr int SETTORI[5] = {10, 30, 50, 90, 150};   // i posteriori accendono la spia dei 90°
        settore = SETTORI[k];
        acceso = r < 0 ? 3 - std::min(k, 3) : 4 + std::min(k, 3);
    }
    for (int k = 0; k < 8; ++k) p.disco(x + k * 12, y + 12, 3, spia(ROSSO, k == acceso ? ACCESO : SPENTO));
    const int colore = s.spo_aggancio ? ROSSO : GIALLO;
    p.riempi(x + 100, y + 4, 64, 14, spia(colore, s.spo_contatto ? ACCESO : SPENTO));
    const int il = p.registra(Genere::comando, {x + 100, y + 4, 64, 14}, "lampada");
    if (s.spo_contatto)
        p.scrivi(p.f.b7, x + 132, y + 7, (s.spo_tipo.empty() ? "" : s.spo_tipo + " ") + std::to_string(settore) + "°",
                 NERI, Allinea::centro, -1, Genere::lettura, il);
}

std::string riga_volo(const StrumentiVolo& s, bool carburante) {
    std::string t = "V " + intero(s.velocita_kmh) + "  H " + intero(s.quota_m) + "  RV " + intero(s.quota_radar_m);
    if (carburante) t += "  CARB " + intero(s.carburante_kg);
    else t += "  M " + numero(s.mach, 2);
    return t;
}

// Vista sensore (F6): la striscia della tavola C4
void striscia_sensore(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    p.riempi(z.x, z.y, z.w, z.h, NERI);
    const int io = p.registra(Genere::comando, z, "display");
    p.scrivi(p.f.fos, z.x + 6, z.y + 4, "EKRAN  " + testo_ekran(s), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 6, z.y + 16, riga_volo(s, true), HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    spo15_breve(p, z.x + z.w - 170, z.y + 2, s, io);
}

// Carta (F3): come la striscia del sensore, con l'arma e il Mach
void striscia_carta(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    p.riempi(z.x, z.y, z.w, z.h, NERI);
    p.linea(z.x, z.y, z.x + z.w - 1, z.y, NERI + 3);
    const int io = p.registra(Genere::comando, z, "display");
    p.scrivi(p.f.fos, z.x + 6, z.y + 5, "EKRAN  " + testo_ekran(s), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 6, z.y + 16, riga_volo(s, false), HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 6, z.y + 27, "CARB " + intero(s.carburante_kg) + "  " + arma_scelta(s), HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    spo15_breve(p, z.x + z.w - 170, z.y + 8, s, io);
}

// Vista alta (F2) e fianchi: la palpebra del frontale e sotto il bordo del pannello abbassato, con i display sempre visibili. Dalla 1.8.0, larga 960,
// i display sono tre: volo, armi, motori e SAU
namespace qs {   // relativi al bordo del pannello, 12 punti sotto la cima della striscia
constexpr int W = 960, H = 48;
constexpr Rettangolo VOLO{12, 8, 232, 32}, ARMI{256, 8, 232, 32}, MOTORI{500, 8, 232, 32}, SPO{764, 6, 184, 36};
}  // namespace qs
void fondo_striscia_alta(Pennello& p, Tela& t) {
    vernice(t, {0, 0, qs::W, qs::H}, SUKHOI, 3);
    bordo_pannello(t, {0, 0, qs::W, qs::H}, SUKHOI, 3);
    for (const int x : {4, 248, 492, 740, 953})
        for (const int y : {4, qs::H - 7}) p.vite(x, y, SUKHOI + 6, SUKHOI, SUKHOI + 1);
    for (const Rettangolo& r : {qs::VOLO, qs::ARMI, qs::MOTORI, qs::SPO}) incavo(t, r, SUKHOI);
}
void striscia_alta(Pennello& p, Tela& t, Rettangolo z, const StrumentiVolo& s, const Tela& fondo) {
    palpebra(p, z, s);
    const int y = z.y + 12;
    posa_fondo(t, {z.x, y, z.w, z.h - 12}, fondo);
    const auto due_righe = [&](const Rettangolo& r, const std::string& su, const std::string& giu, int colore) {
        const int io = p.registra(Genere::comando, {z.x + r.x, y + r.y, r.w, r.h}, "display");
        p.scrivi(p.f.fos, z.x + r.x + 4, y + r.y + 6, su, colore + 6, Allinea::sinistra, -1, Genere::lettura, io);
        p.scrivi(p.f.fos, z.x + r.x + 4, y + r.y + 19, giu, colore + 6, Allinea::sinistra, -1, Genere::lettura, io);
    };
    due_righe(qs::VOLO, riga_volo(s, false), "G " + numero(s.nz, 1) + "  PRUA " + intero(s.prua_deg), HUD);
    std::string stato = s.baie_aperte[0] || s.baie_aperte[1] ? "BAIE APERTE" : "BAIE CHIUSE";
    stato += s.carrello_giu ? "  CARR. GIÙ" : "  CARR. SU";
    if (s.flap_tacca > 0) stato += "  FLAP";
    due_righe(qs::ARMI, arma_scelta(s), stato, AMBRA);
    char ora[16], canale[8];
    std::snprintf(ora, sizeof ora, "%02d:%02d", std::clamp(static_cast<int>(s.ore), 0, 23), std::clamp(static_cast<int>(s.minuti), 0, 59));
    std::snprintf(canale, sizeof canale, "%02d", std::clamp(s.posizione("canale"), 0, 98) + 1);
    due_righe(qs::MOTORI, "GIRI " + intero(s.giri[0]) + " " + intero(s.giri[1]) + " %  T GAS " + intero(s.temperatura_gas[0]) + " " + intero(s.temperatura_gas[1]),
              "SAU " + s.sau_nome + "  CANALE " + canale + "  " + ora, HUD);
    spo15_breve(p, z.x + qs::SPO.x + 8, y + qs::SPO.y + 4, s, p.registra(Genere::comando, {z.x + qs::SPO.x, y + qs::SPO.y, qs::SPO.w, qs::SPO.h}, "display"));
}

// I tasti di un MFD sopra e sotto l'immagine, ingranditi (vista sensore, pagine a pieno schermo). Larghi TASTO_GRANDE nelle loro colonne, un quinto della fascia
// (erano 80 fino alla 0.83.0); il clic vale su tutta la colonna (GeometriaClic::tasto_fascia)
constexpr int TASTO_GRANDE = 112;
void fasce_tasti(Pennello& p, Rettangolo su, Rettangolo giu, const std::array<EtichettaMfd, 10>& tasti, int col) {
    p.riempi(su.x, su.y, su.w, su.h, NERI);
    p.riempi(giu.x, giu.y, giu.w, giu.h, NERI);
    static constexpr int TINTA[3] = {3, 5, 7};   // per lo stato dell'etichetta
    // 0.83.1: il nome lungo si scrive se sta nel tasto con tre punti per parte; se no la sigla del tasto piccolo, la stessa dell'MFD (prima il
    // nome usciva dal tasto e finiva sopra i vicini)
    auto testo = [&](int k) -> const std::string& {
        const auto& e = tasti[static_cast<std::size_t>(k)];
        return e.lungo.empty() || p.f.b10.misura(e.lungo) > TASTO_GRANDE - 8 ? e.testo : e.lungo;
    };
    const int colonna = su.w / 5;
    for (int i = 0; i < 5; ++i) {
        const int x = su.x + colonna / 2 + i * colonna;
        const int tx = x - TASTO_GRANDE / 2;
        p.smusso(tx, su.y + 4, TASTO_GRANDE, 30, NERI + 4, NERI, NERI + 2);
        p.scrivi(p.f.b10, x, su.y + 14, testo(i), col + TINTA[tasti[static_cast<std::size_t>(i)].stato], Allinea::centro, -1, Genere::lettura,
                 p.registra(Genere::comando, {tx, su.y + 4, TASTO_GRANDE, 30}, "pulsante"));
        p.smusso(tx, giu.y + 4, TASTO_GRANDE, 30, NERI + 4, NERI, NERI + 2);
        p.scrivi(p.f.b10, x, giu.y + 14, testo(i + 5), col + TINTA[tasti[static_cast<std::size_t>(i + 5)].stato], Allinea::centro, -1, Genere::lettura,
                 p.registra(Genere::comando, {tx, giu.y + 4, TASTO_GRANDE, 30}, "pulsante"));
    }
}

// Vista sensore (F6): i tasti dell'MFD destro; senza pagine, le etichette della tavola C4
void tasti_sensore(Pennello& p, Rettangolo su, Rettangolo giu, const StrumentiVolo& s) {
    if (s.tasti_mfd_validi) {
        fasce_tasti(p, su, giu, s.tasti_mfd[1], AMBRA);
        return;
    }
    std::array<EtichettaMfd, 10> t;
    const std::string_view alto[5] = {"TV", s.campo_torretta, "ASSERV", "LASER", "ARMI"};
    const std::string_view basso[5] = {"REG", "CONTR", "INS", "POS", "PAG"};
    for (int i = 0; i < 5; ++i) {
        t[static_cast<std::size_t>(i)] = {std::string(alto[i]), i == s.sensore_acceso ? 2 : 1, ""};
        t[static_cast<std::size_t>(i + 5)] = {std::string(basso[i]), 1, ""};
    }
    fasce_tasti(p, su, giu, t, AMBRA);
}

// Il fondo della cabina attorno alle viste che stanno ancora nel loro riquadro di 640 × 480 (1.8.0): la parete di lamiera, scura, coi pannelli
// avvitati, i giunti e le nervature. Niente strumenti e niente scritte: non c'è niente da leggere
void parete_cabina(Pennello& p, Tela& t) {
    const int W = t.larghezza(), H = t.altezza();
    // la lamiera: più chiara a mezza altezza verso il centro, buia agli angoli
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const double dx = std::abs(x - W / 2.0) / (W / 2.0), dy = std::abs(y - H * 0.42) / (H * 0.58);
            double g = 1.75 - 0.95 * std::max(0.0, dx - 0.55) / 0.45 - 0.75 * dy * dy;
            const double r = grana(x, y, 97);
            if (r < 0.010) g += 1.0;
            else if (r > 0.990) g -= 1.0;
            const int q = static_cast<int>(std::floor(g));
            const int c = q + (retino(x, y, g - q) ? 1 : 0);
            t.pixel(x, y, u8(c < 0 ? NERI + 1 : SUKHOI + std::min(c, 3)));
        }
    // un giunto fra due lamiere: la fuga, il bordo in luce di quella sotto, i rivetti dalle due parti
    const auto rivetto = [&](int x, int y) {
        p.punto(x, y, SUKHOI + 4), p.punto(x + 1, y, SUKHOI + 3), p.punto(x, y + 1, SUKHOI + 3);
        p.punto(x + 1, y + 1, SUKHOI), p.punto(x + 2, y + 1, NERI), p.punto(x + 1, y + 2, NERI);
    };
    const auto giunto_v = [&](int x, int y0, int y1) {
        p.linea(x, y0, x, y1, NERI), p.linea(x + 1, y0, x + 1, y1, SUKHOI + 3);
        for (int y = y0 + 9; y < y1 - 4; y += 18) rivetto(x - 7, y), rivetto(x + 6, y);
    };
    const auto giunto_o = [&](int y, int x0, int x1) {
        p.linea(x0, y, x1, y, NERI), p.linea(x0, y + 1, x1, y + 1, SUKHOI + 3);
        for (int x = x0 + 12; x < x1 - 4; x += 18) rivetto(x, y - 7), rivetto(x, y + 6);
    };
    // una nervatura stampata: un canale lungo coi capi tondi, in ombra sopra e in luce sotto
    const auto nervatura = [&](int x0, int x1, int y) {
        for (int x = x0; x <= x1; ++x) {
            const int s = std::min(x - x0, x1 - x), k = s < 1 ? 2 : s < 2 ? 1 : 0;
            for (int d = k; d < 7 - k; ++d) {
                const int c = d == k ? NERI : d == k + 1 ? NERI + 1 : d == 6 - k ? SUKHOI + 4 : d == 5 - k ? SUKHOI + 2 : SUKHOI + (retino(x, y + d, 0.5) ? 1 : 0);
                t.pixel(x, y + d, u8(c));
            }
        }
    };
    // uno sportellino d'ispezione coi quattro attacchi a quarto di giro
    const auto sportello = [&](int x, int y, int w, int h) {
        p.cornice(x, y, w, h, NERI);
        p.linea(x + 1, y + 1, x + w - 2, y + 1, SUKHOI + 4), p.linea(x + 1, y + 1, x + 1, y + h - 2, SUKHOI + 4);
        p.linea(x + 2, y + h - 2, x + w - 2, y + h - 2, SUKHOI), p.linea(x + w - 2, y + 2, x + w - 2, y + h - 2, SUKHOI);
        for (const int vx : {x + 5, x + w - 10})
            for (const int vy : {y + 5, y + h - 10}) {
                p.disco(vx + 2, vy + 2, 2, SUKHOI + 3);
                p.punto(vx + 1, vy, SUKHOI + 5), p.punto(vx, vy + 1, SUKHOI + 5);
                p.punto(vx + 4, vy + 3, NERI), p.punto(vx + 3, vy + 4, NERI);
                p.linea(vx + 1, vy + 3, vx + 3, vy + 1, NERI);
            }
    };
    for (const int lato : {0, 1}) {
        const int x0 = lato ? W - 160 : 0;
        const auto X = [&](int x) { return lato ? W - 1 - x : x; };
        giunto_v(X(132) - lato, 0, H - 1);
        giunto_o(132, lato ? x0 + 28 : 0, lato ? W - 1 : 131);
        giunto_o(402, lato ? x0 + 28 : 0, lato ? W - 1 : 131);
        for (int k = 0; k < 6; ++k) nervatura(x0 + (lato ? 50 : 22), x0 + (lato ? 137 : 109), 168 + k * 24);
        sportello(x0 + (lato ? 56 : 28), 330, 76, 48);
        for (int k = 0; k < 3; ++k) nervatura(x0 + (lato ? 50 : 22), x0 + (lato ? 137 : 109), 40 + k * 24);
        for (int k = 0; k < 3; ++k) nervatura(x0 + (lato ? 50 : 22), x0 + (lato ? 137 : 109), 436 + k * 24);
    }
}
// Il telaio attorno al riquadro di una vista: il filo nero, lo smusso e l'ombra che il riquadro, più in alto, butta sulla parete
void telaio_riquadro(Pennello& p, Tela& t, const Rettangolo& r) {
    constexpr int BORDO = 4, OMBRA_L = 10;
    const int xd = r.x + r.w + BORDO, yd = r.y + r.h + BORDO;
    for (int y = r.y; y < std::min(yd + OMBRA_L, t.altezza()); ++y)
        for (int x = r.x; x < std::min(xd + OMBRA_L, t.larghezza()); ++x) {
            const int d = std::max(x - xd, y - yd);   // quanto fuori dal telaio
            if (d < 0 || !retino(x, y, 0.9 * (1.0 - static_cast<double>(d) / OMBRA_L))) continue;
            const int q = t.at(x, y);
            if (q >= SUKHOI && q < SUKHOI + 8) t.pixel(x, y, u8(q == SUKHOI ? NERI + 1 : std::max(q - 2, static_cast<int>(SUKHOI))));
        }
    p.cornice(r.x - 1, r.y - 1, r.w + 2, r.h + 2, NERI);
    p.cornice(r.x - 2, r.y - 2, r.w + 4, r.h + 4, NERI + 2);
    p.smusso(r.x - 3, r.y - 3, r.w + 6, r.h + 6, SUKHOI + 5, SUKHOI + 1);
    p.smusso(r.x - 4, r.y - 4, r.w + 8, r.h + 8, SUKHOI + 3, NERI);
}

// --- il fuori di ripiego (tavola3_cockpit.py, scena; pannelli.py, mondo_laterale) ---

double modulo(double a, double b) { return a - b * std::floor(a / b); }

// gli schermi dentro le loro zone: un MFD tra le righe delle etichette, e i due delle minacce
constexpr Rettangolo MFD_SCHERMO{16, 39, 128, 90}, MINACCE_SPO15{4, 6, 152, 80}, MINACCE_FIRMA{4, 90, 152, 74};

}  // namespace

Cockpit::Cockpit(const std::string& d) {
    const std::string p = d + "/cockpit/prizrak.toml";
    toml::table t;
    try {
        t = toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(p + ": " + std::string(e.description()));
    }
    if (const auto* ca = t["calotta"].as_table()) {
        const auto leggi = [&](const char* chi, std::array<double, 3>& q) {
            if (const auto* a = (*ca)[chi].as_array(); a && a->size() == 3)
                for (std::size_t i = 0; i < 3; ++i) q[i] = (*a)[i].value_or(q[i]);
        };
        leggi("occhio", calotta_.occhio);
        leggi("avanti", calotta_.avanti);
        leggi("cima", calotta_.cima);
        leggi("dietro", calotta_.dietro);
        leggi("fianco", calotta_.fianco);
        leggi("coda", calotta_.coda);
        calotta_.arco = (*ca)["arco"].value_or(calotta_.arco);
    }
    if (const auto* vs = t["vista"].as_array())
        for (const auto& n : *vs) {
            const auto* v = n.as_table();
            if (!v) continue;
            Vista vi;
            vi.id = (*v)["id"].value_or(std::string{});
            vi.nome = (*v)["nome"].value_or(std::string{});
            vi.tasto = (*v)["tasto"].value_or(std::string{});
            if (const auto* g = (*v)["sguardo"].as_array(); g && g->size() == 2)
                vi.sguardo = {(*g)[0].value_or(0.0), (*g)[1].value_or(0.0)};
            vi.riquadro = {0, 0, LARGHEZZA_TELA, ALTEZZA_TELA};
            if (const auto* q = (*v)["riquadro"].as_array(); q && q->size() == 4)
                vi.riquadro = {(*q)[0].value_or(0), (*q)[1].value_or(0), (*q)[2].value_or(LARGHEZZA_TELA), (*q)[3].value_or(ALTEZZA_TELA)};
            if (const auto* zs = (*v)["zone"].as_array())
                for (const auto& z : *zs) {
                    const auto* a = z.as_array();
                    if (!a || a->size() < 5) continue;
                    Zona zo;
                    zo.id = (*a)[0].value_or(std::string{});
                    zo.r = {static_cast<int>((*a)[1].value_or(0)), static_cast<int>((*a)[2].value_or(0)),
                            static_cast<int>((*a)[3].value_or(0)), static_cast<int>((*a)[4].value_or(0))};
                    if (a->size() > 5) zo.descrizione = (*a)[5].value_or(std::string{});
                    vi.zone.push_back(std::move(zo));
                }
            viste_.push_back(std::move(vi));
        }
    if (viste_.empty()) throw std::runtime_error(p + ": nessuna [[vista]]");
    if (const auto* in = t["ingrandimento"].as_table())
        for (const auto& [chiave, valore] : *in) ingrandimento_[std::string(chiave.str())] = static_cast<int>(valore.value_or(1));
    const std::string c = d + "/stile/caratteri/";
    b7_ = Carattere::carica(c + "gost_b7.fnt");
    b10_ = Carattere::carica(c + "gost_b10.fnt");
    cifre5_ = Carattere::carica(c + "gost_cifre5.fnt");
    fosforo_ = Carattere::carica(c + "fosforo_5x7.fnt");
    luce_ = Colormap::carica(d + "/stile/luce.cmap", LIVELLI_LUCE);
    nebbia_giorno_ = Colormap::carica(d + "/stile/nebbia_giorno.cmap", LIVELLI_NEBBIA);
    nebbia_notte_ = Colormap::carica(d + "/stile/nebbia_notte.cmap", LIVELLI_NEBBIA);
    prepara_geometria();
    prepara_fondi();
    prepara_vetri();
}

// Le parti che non cambiano mai si disegnano una volta sola (1.8.0): la vernice coi suoi segni, le ghiere e gli incavi dei due quadri, la parete
// attorno ai riquadri. Sotto le scritte la vernice torna liscia: dove stanno lo dice il disegno stesso, con le scritte più lunghe
void Cockpit::prepara_fondi() {
    const Fonti f{b7_, b10_, cifre5_, fosforo_};
    const auto liscia = [&](Tela& fondo, const auto& disegna) {
        std::vector<RiquadroPannello> q;
        Tela prova(fondo.larghezza(), fondo.altezza());
        Pennello p(prova, f);
        p.riquadri = &q, p.senza_scritte = true;
        StrumentiVolo s;
        s.arma_nome = "KAB-1500L-PR";
        s.carburante_kg = 8888.0;
        disegna(p, prova, s);
        for (const auto& r : q) {
            using G = RiquadroPannello::Genere;
            if (r.genere == G::gruppo || r.genere == G::comando) continue;
            const bool nel_vetro = r.genere == G::lettura || r.genere == G::interna;
            for (int y = r.r.y - 1; y < r.r.y + r.r.h + 1; ++y)
                for (int x = r.r.x - 1; x < r.r.x + r.r.w + 1; ++x) {
                    if (x < 0 || y < 0 || x >= fondo.larghezza() || y >= fondo.altezza()) continue;
                    const int c = fondo.at(x, y);
                    if (nel_vetro ? c > blocco::NERI && c < blocco::NERI + 4 : c >= blocco::SUKHOI && c < blocco::SUKHOI + 8) fondo.pixel(x, y, u8(nel_vetro ? blocco::NERI : blocco::SUKHOI + 2));
                }
        }
    };
    {
        Pennello p(fondo_motori_, f);
        fondo_quadro_motori(p, fondo_motori_);
        liscia(fondo_motori_, [&](Pennello& q, Tela& t, const StrumentiVolo& s) { quadro_motori(q, t, {0, 0, 160, 168}, s, fondo_motori_); });
    }
    {
        Pennello p(fondo_armi_, f);
        fondo_quadro_armi(p, fondo_armi_);
        liscia(fondo_armi_, [&](Pennello& q, Tela& t, const StrumentiVolo& s) { quadro_armi(q, t, {0, 0, 160, 168}, s, fondo_armi_); });
    }
    {
        Pennello p(fondo_striscia_, f);
        fondo_striscia_alta(p, fondo_striscia_);
    }
    Pennello p(fondo_cabina_, f);
    parete_cabina(p, fondo_cabina_);
}

// Montanti, davanzale, fianco della cabina e ciglio di ogni vista: fermi rispetto all'aereo, quindi disegnati una volta e poi copiati a tratti.
// Disegnarli a ogni fotogramma costava 4 ms nel frontale e 15 nella vista alta. Quali punti coprono lo dicono due disegni su fondi diversi
void Cockpit::prepara_vetri() {
    const Fonti f{b7_, b10_, cifre5_, fosforo_};
    for (const Vista& v : viste_) {
        const Rettangolo m = zona(v.id, "mondo");
        if (m.w <= 0 || v.id == "console_s" || v.id == "console_d") continue;
        Tela due[2];
        const Sguardo g = sguardo(v.id);
        for (int i = 0; i < 2; ++i) {
            std::fill_n(due[i].riga(0), static_cast<std::size_t>(due[i].larghezza()) * due[i].altezza(), u8(i ? 255 : 0));
            Pennello p(due[i], f);
            p.ritaglia(m.x, m.y, m.x + m.w, m.y + m.h);
            disegna_calotta(p, due[i], calotta_, m, g.destra, g.giu, nullptr);
            // il ciglio è fermo con l'unità dell'HUD: la cresta sta due punti sotto il vetro
            if (const Rettangolo h = zona(v.id, "hud"); h.w > 0) ciglio(due[i], m, h.x + h.w / 2, h.y + h.h + VETRO_TRAVERSA);
        }
        Fermo& fermo = vetri_[v.id];
        for (int y = m.y; y < m.y + m.h; ++y) {
            const std::uint8_t *a = due[0].riga(y), *b = due[1].riga(y);
            for (int x = m.x; x < m.x + m.w; ++x) {
                if (a[x] != b[x]) continue;
                const int da = x;
                while (x < m.x + m.w && a[x] == b[x]) ++x;
                fermo.tratti.push_back({y, da, x - da, fermo.punti.size()});
                fermo.punti.insert(fermo.punti.end(), a + da, a + x);
            }
        }
    }
}

void Cockpit::disegna_cornice(Tela& t, const Rettangolo& r) const {
    t.togli_ritaglio();
    const auto copia = [&](int x0, int y0, int x1, int y1) {
        for (int y = std::max(y0, 0); y < std::min(y1, t.altezza()); ++y)
            if (x1 > x0) std::copy_n(fondo_cabina_.dati() + static_cast<std::ptrdiff_t>(y) * fondo_cabina_.larghezza() + x0, x1 - x0, t.riga(y) + x0);
    };
    copia(0, 0, t.larghezza(), r.y);
    copia(0, r.y + r.h, t.larghezza(), t.altezza());
    copia(0, r.y, r.x, r.y + r.h);
    copia(r.x + r.w, r.y, t.larghezza(), r.y + r.h);
    const Fonti f{b7_, b10_, cifre5_, fosforo_};
    Pennello p(t, f);
    telaio_riquadro(p, t, r);
}

const Cockpit::Vista* Cockpit::vista(std::string_view id) const {
    for (const auto& v : viste_)
        if (v.id == id) return &v;
    return nullptr;
}

std::vector<std::string> Cockpit::viste() const {
    std::vector<std::string> v;
    for (const auto& x : viste_) v.push_back(x.id);
    return v;
}

Rettangolo Cockpit::quadrante_punto(const Rettangolo& palpebra) {
    return {palpebra.x + 196 + (palpebra.w >= PALPEBRA_LARGA ? EKRAN_LARGO_W - EKRAN_W : 0), palpebra.y + 2, 58, 9};
}

std::string Cockpit::tasto(std::string_view vista_id) const {
    const Vista* v = vista(vista_id);
    return v ? v->tasto : std::string{};
}

Rettangolo Cockpit::riquadro(std::string_view vista_id) const {
    const Vista* v = vista(vista_id);
    return v ? v->riquadro : Rettangolo{0, 0, LARGHEZZA_TELA, ALTEZZA_TELA};
}

Rettangolo Cockpit::zona(std::string_view vista_id, std::string_view zona_id) const {
    if (const Vista* v = vista(vista_id))
        for (const auto& z : v->zone)
            if (z.id == zona_id) return z.r;
    // 0.80.1: la faccia dell'unità dell'HUD coi suoi comandi. Non è nel file delle viste: sta in fondo al «mondo», sotto il vetro, dove l'unità
    // si vede (frontale e vista alta; guardando in basso, F7, l'unità è sotto il bordo e non si vede)
    if (zona_id == "unita_hud" && (vista_id == "frontale" || vista_id == "alta"))
        if (const Rettangolo m = zona(vista_id, "mondo"); m.w > 0) return {m.x + m.w / 2 - 66, m.y + m.h - 31, 132, 30};
    return {0, 0, 0, 0};
}

std::vector<Cockpit::ZonaDinamica> Cockpit::zone_dinamiche(std::string_view vista_id) const {
    std::vector<ZonaDinamica> out;
    const Vista* v = vista(vista_id);
    if (!v) return out;
    for (const auto& z : v->zone) {
        const Rettangolo& r = z.r;
        if (z.id == "hud" || z.id == "immagine" || z.id == "carta") {
            out.push_back({z.id, r});
        } else if (z.id == "mfd_s" || z.id == "mfd_d") {
            out.push_back({z.id, {r.x + MFD_SCHERMO.x, r.y + MFD_SCHERMO.y, MFD_SCHERMO.w, MFD_SCHERMO.h}});   // lo schermo tra le righe delle etichette
        } else if (z.id == "minacce") {
            out.push_back({"spo15", {r.x + MINACCE_SPO15.x, r.y + MINACCE_SPO15.y, MINACCE_SPO15.w, MINACCE_SPO15.h}});
            out.push_back({"firma", {r.x + MINACCE_FIRMA.x, r.y + MINACCE_FIRMA.y, MINACCE_FIRMA.w, MINACCE_FIRMA.h}});
        }
    }
    return out;
}

Rettangolo Cockpit::interno(std::string_view vista_id, std::string_view zona_id) const {
    if (zona_id == "minacce") {
        const Rettangolo r = zona(vista_id, "minacce");
        return r.w ? Rettangolo{r.x + 4, r.y + 6, 152, 158} : Rettangolo{};
    }
    for (const auto& z : zone_dinamiche(vista_id))
        if (z.id == zona_id) return z.r;
    return {0, 0, 0, 0};
}

bool Cockpit::tasto_mfd(std::string_view vista_id, int x, int y, int& mfd_n, int& tasto_n) const { return geometria_.tasto_mfd(vista_id, x, y, mfd_n, tasto_n); }

void Cockpit::disegna_fasce(Tela& t, const Rettangolo& su, const Rettangolo& giu, const std::array<EtichettaMfd, 10>& tasti,
                            int colore) const {
    const Fonti f{b7_, b10_, cifre5_, fosforo_};
    Pennello p(t, f);
    fasce_tasti(p, su, giu, tasti, colore);
}

void Cockpit::disegna_vetro(Tela& t, std::string_view vista_id, const Colormap* luce) const {
    const Rettangolo m = zona(vista_id, "mondo");
    if (m.w <= 0 || vista_id == "console_s" || vista_id == "console_d") return;   // nelle console c'è il davanzale
    const Fonti f{b7_, b10_, cifre5_, fosforo_};
    Pennello p(t, f);
    p.ritaglia(m.x, m.y, m.x + m.w, m.y + m.h);
    const Sguardo g = sguardo(vista_id);
    if (luce) disegna_calotta(p, t, calotta_, m, g.destra, g.giu, luce);
    if (const auto v = vetri_.find(vista_id); v != vetri_.end())
        for (const Fermo::Tratto& q : v->second.tratti)
            if (q.y < t.altezza() && q.x + q.n <= t.larghezza()) std::copy_n(v->second.punti.data() + q.da, q.n, t.riga(q.y) + q.x);
    // 0.78.1: la tinta del combinatore, appena percettibile. Gli stessi punti del retino del parabrezza, che dentro la lastra scendono di un
    // altro gradino di luce: nessuna trama nuova dietro le scritte, e il campo si distingue dal vetro attorno. Senza tabella di luce, niente
    if (const Rettangolo v = vetro_hud(vista_id); luce && v.w > 0) {
        p.tinta_rettangolo(v, *luce, VETRO_HUD_LUCE, VETRO_HUD_CIELO, VETRO_HUD_RETINO, m);
    }
    p.senza_ritaglio();
}

// La prima riga del frontale che si vede guardando in basso (F7): il centro dell'HUD, dov'è l'asse dell'aereo, cade in mezzo alla striscia di mondo
int Cockpit::riga_basso() const {
    const Rettangolo h = zona("frontale", "hud"), m = zona("basso", "mondo");
    return h.y + h.h / 2 - m.h / 2;
}

Rettangolo Cockpit::vetro_hud(std::string_view vista_id) const {
    if (const Rettangolo h = zona(vista_id, "hud"); h.w > 0) return h;
    if (vista_id == "basso") {
        // guardando in basso si vedono le righe di mezzo del frontale: il vetro è quello, spostato con loro
        const Rettangolo h = zona("frontale", "hud"), m = zona(vista_id, "mondo");
        if (h.w > 0 && m.w > 0) return {m.x + (m.w - h.w) / 2, h.y + m.y - riga_basso(), h.w, h.h};
    }
    return {};
}

Rettangolo Cockpit::telaio_vetro_hud(std::string_view vista_id) const {
    const Rettangolo v = vetro_hud(vista_id);
    if (v.w <= 0) return {};
    return {v.x - VETRO_MONTANTE, v.y - VETRO_BORDO_ALTO, v.w + 2 * VETRO_MONTANTE, v.h + VETRO_BORDO_ALTO + VETRO_TRAVERSA};
}

Cockpit::Sguardo Cockpit::sguardo(std::string_view vista_id) const {
    const Vista* v = vista(vista_id);
    if (!v) return {};
    Sguardo g = v->sguardo;
    const Rettangolo m = zona(vista_id, "mondo"), h = zona(vista_id, "hud");
    if (h.w > 0 && m.w > 0)
        g.giu = std::atan((m.y + m.h / 2.0 - (h.y + h.h / 2.0)) / FOCALE_MONDO) * 180.0 / PI;
    return g;
}

const std::vector<Cockpit::ElementoPannello>& Cockpit::elementi() {
    // I rettangoli sono quelli che pannello_armi, pannello_motori, manette, le console e gli altri disegnano, relativi alla loro zona; larghi 0: tutta la zona. Vale il primo che combacia.
    // Con le posizioni, è il cockpit che tiene dove sta il comando; senza, lo dice lo stato del simulatore.
    // 0.83.1: i comandi spostati per far posto alle scritte hanno qui il rettangolo nuovo; un selettore rotante ha il centro della manopola al centro
    // del suo rettangolo, perché il clic a sinistra giri da una parte e a destra dall'altra. Gli id sono quelli di elementi_0830(), uno per uno
    using T = TipoElemento;
    static const std::vector<ElementoPannello> RIGHE = {
        // sempre davanti: la palpebra e gli strumenti di volo
        // la palpebra su tutta la tela (frontale, 1.8.0) e quella di F7, larga 640: la riga vale solo nella zona larga così
        {"palpebra", "ekran", 4, 2, 186, 9, T::strumento, 0, 0, 640},
        {"palpebra", "punto", 196, 2, 58, 9, T::strumento, 0, 0, 640},
        {"palpebra", "pericolo", 262, 2, 56, 9, T::strumento, 0, 0, 640},
        {"palpebra", "attenzione", 322, 2, 62, 9, T::strumento, 0, 0, 640},
        {"palpebra", "carb_striscia", 390, 2, 246, 9, T::strumento, 0, 0, 640},
        {"palpebra", "ekran", 4, 2, 326, 9, T::strumento, 0, 0, 960},
        {"palpebra", "punto", 336, 2, 58, 9, T::strumento, 0, 0, 960},
        {"palpebra", "pericolo", 422, 2, 56, 9, T::strumento, 0, 0, 960},
        {"palpebra", "attenzione", 482, 2, 62, 9, T::strumento, 0, 0, 960},
        {"palpebra", "carb_striscia", 710, 2, 246, 9, T::strumento, 0, 0, 960},
        {"volo", "kpp", 46, 10, 68, 68},
        {"volo", "mach", 5, 4, 30, 22},
        {"volo", "g", 8, 40, 24, 36},
        {"volo", "var", 128, 40, 24, 36},
        {"volo", "vel", 7, 103, 42, 56},
        {"volo", "quota", 59, 103, 42, 56},
        {"volo", "rv", 111, 103, 42, 56},
        // F7: armamento e carrello
        {"armi", "inserito", 14, 16, 26, 42, T::leva},
        {"armi", "staz", 48, 28, 36, 36, T::rotante, 4, 0},
        {"armi", "baie", 92, 28, 36, 36, T::rotante},
        {"armi", "sportello", 44, 69, 104, 11, T::rotante},
        {"armi", "armi_display", 11, 82, 138, 9},
        {"armi", "carrello", 16, 108, 22, 30, T::leva},
        {"armi", "carrello_spie", 40, 110, 32, 21},
        {"armi", "parac", 88, 108, 22, 24, T::leva, 2, 0},
        {"armi", "getto", 118, 107, 32, 25, T::pulsante},
        // F7: motori e carburante
        {"motori", "est1", 17, 111, 20, 18, T::pulsante},
        {"motori", "est2", 97, 111, 20, 18, T::pulsante},
        {"motori", "giri", 9, 27, 55, 65},
        {"motori", "tgas", 71, 27, 55, 65},
        {"motori", "idraulica", 48, 93, 39, 48},
        {"motori", "t0", 150, 24, 14, 90},
        {"motori", "t1", 174, 24, 14, 90},
        {"motori", "t2", 198, 24, 14, 90},
        {"motori", "t3", 222, 24, 14, 90},
        {"motori", "t4", 246, 24, 14, 90},
        {"motori", "carb_tot", 150, 120, 112, 12},
        {"motori", "seq_aut", 278, 30, 20, 42, T::leva, 2, 1},
        {"motori", "baricentro", 278, 84, 20, 18},
        // F7: riserva
        {"riserva", "kpp_r", 16, 28, 36, 36},
        {"riserva", "vel_r", 69, 29, 30, 40},
        {"riserva", "quota_r", 111, 29, 30, 40},
        {"riserva", "orologio", 20, 90, 40, 40, T::pulsante},
        {"riserva", "bussola", 82, 98, 60, 32},
        // F7: la cloche e la sua legenda: la zona comincia a x 260, y 392
        {"cloche", "cl_cursore", 46, 5, 8, 8, T::pulsante},
        {"cloche", "cl_aggancio", 52, 9, 8, 8, T::pulsante},
        {"cloche", "cl_orizzonte", 43, 14, 8, 8, T::pulsante},
        {"cloche", "cl_grilletto", 56, 36, 8, 8, T::pulsante},
        {"cloche", "cl_compensa", 65, 5, 8, 8, T::pulsante},
        {"cloche", "cl_laser", 60, 9, 8, 8, T::pulsante},
        {"cloche", "cl_ap", 69, 14, 8, 8, T::pulsante},
        {"cloche", "cl_cursore", -200, 6, 176, 11, T::pulsante},
        {"cloche", "cl_aggancio", -200, 24, 176, 11, T::pulsante},
        {"cloche", "cl_orizzonte", -200, 42, 176, 11, T::pulsante},
        {"cloche", "cl_grilletto", -200, 60, 176, 11, T::pulsante},
        {"cloche", "cl_compensa", 144, 6, 176, 11, T::pulsante},
        {"cloche", "cl_laser", 144, 24, 176, 11, T::pulsante},
        {"cloche", "cl_ap", 144, 42, 176, 11, T::pulsante},
        {"cloche", "cloche", 34, 4, 52, 84},
        // F8: i tasti sulle impugnature stanno in comando_sotto; qui la legenda
        {"manette", "man_radar", 14, 217, 110, 11, T::pulsante},
        {"manette", "man_freno", 14, 228, 110, 11, T::pulsante},
        {"manette", "man_bengala", 14, 239, 110, 11, T::pulsante},
        {"manette", "man_chaff", 14, 250, 110, 11, T::pulsante},
        {"manette", "man_radio", 14, 261, 110, 11, T::pulsante},
        {"manette", "man_campo", 14, 272, 110, 11, T::pulsante},
        {"manette", "flap", 114, 22, 27, 84, T::rotante, 4, 0},
        {"manette", "carr_em", 114, 146, 27, 40, T::leva, 2, 0},
        {"manette", "fermo_pc", 44, 58, 68, 20, T::pulsante},
        {"manette", "manetta", 40, 34, 74, 172, T::pulsante},
        {"avviamento", "mot1", 18, 28, 26, 44, T::leva},
        {"avviamento", "mot2", 54, 28, 26, 44, T::leva},
        {"avviamento", "pompa_acc", 90, 28, 26, 44, T::leva, 2, 0},
        {"avviamento", "avvio", 128, 41, 44, 18, T::pulsante},
        {"avviamento", "accens", 130, 62, 52, 11},
        {"carburante_pompe", "p1", 13, 28, 22, 34, T::leva},
        {"carburante_pompe", "p2", 41, 28, 22, 34, T::leva},
        {"carburante_pompe", "p3", 69, 28, 22, 34, T::leva},
        {"carburante_pompe", "p4", 97, 28, 22, 34, T::leva},
        {"carburante_pompe", "seq_pompe", 145, 32, 36, 36, T::rotante, 2, 0},
        {"carburante_pompe", "baricentro", 10, 63, 112, 10},
        {"carburante_pompe", "sonda", 119, 28, 22, 34, T::leva},          // 0.90: in un posto che era vuoto (nessun clic di prima ci cade su un comando)
        {"contromisure", "progr", 14, 28, 36, 36, T::rotante, 4, 1},
        {"contromisure", "salva", 62, 28, 36, 36, T::rotante, 4, 1},
        {"contromisure", "ppr", 108, 26, 72, 12},
        {"contromisure", "ppi", 108, 42, 72, 12},
        {"contromisure", "lancio", 108, 60, 72, 16, T::pulsante},
        {"luci", "navig", 17, 28, 36, 36, T::rotante},
        {"luci", "formaz", 75, 28, 36, 36, T::rotante},
        {"luci", "uv", 122, 28, 34, 36, T::rotante},
        {"luci", "rossa", 156, 28, 34, 36, T::rotante},
        {"luci", "faro_sonda", 62, 69, 64, 10, T::pulsante},             // 0.90: sotto le manopole, dove non c'era niente
        {"radio", "radio_display", 20, 28, 150, 14},
        {"radio", "trasm", 18, 71, 116, 11},
        {"radio", "aut_1", 42, 45, 13, 15, T::rotante, 10, 0},
        {"radio", "aut_2", 57, 45, 13, 15, T::rotante, 10, 0},
        {"radio", "aut_3", 72, 45, 13, 15, T::rotante, 10, 0},
        {"radio", "aut_4", 87, 45, 13, 15, T::rotante, 10, 0},
        {"radio", "aut_invia", 106, 45, 34, 15, T::pulsante},
        {"radio", "aut_spie", 144, 46, 28, 12},
        {"radio", "canale", 190, 28, 44, 44, T::rotante, 20, 0},
        {"radio", "volume", 246, 28, 44, 44, T::rotante, 4, 1},
        {"radio", "soccorso", 308, 24, 32, 44, T::leva, 3, 1},   // 0.84.3: spento, ascolto, ascolto e trasmissione; lo stesso rettangolo
        {"radio", "silenzio", 356, 14, 32, 54, T::leva, 2, 1},
        // F9
        {"navigazione_pnk", "nav_riga1", 16, 24, 168, 12},
        {"navigazione_pnk", "nav_riga2", 16, 40, 168, 12},
        {"navigazione_pnk", "nav_modo", 18, 57, 36, 30, T::rotante, 3, 0},
        {"navigazione_pnk", "pr_meno", 62, 67, 28, 16, T::pulsante},
        {"navigazione_pnk", "pr_piu", 94, 67, 28, 16, T::pulsante},
        {"navigazione_pnk", "fix", 126, 67, 28, 16, T::pulsante},
        {"navigazione_pnk", "corr", 158, 67, 28, 16, T::pulsante},
        {"radar_pannello", "radar_modo", 14, 32, 36, 36, T::rotante},
        {"radar_pannello", "settore", 62, 32, 36, 36, T::rotante},
        {"radar_pannello", "pot_rid", 103, 28, 20, 36, T::leva, 2, 0},
        {"radar_pannello", "terreno", 141, 20, 20, 44, T::leva},
        {"radar_pannello", "emissione", 10, 74, 60, 13},
        {"radar_pannello", "pul", 126, 74, 42, 12, T::pulsante},   // 0.80: il radar aria-aria. Tre stati a giro: li tiene il volo
        {"guerra_elettronica", "disturbo", 16, 32, 36, 36, T::rotante, 3, 0},
        {"guerra_elettronica", "localizz", 72, 32, 36, 36, T::rotante, 4, 0},   // 0.77: di serie spento
        {"guerra_elettronica", "spo_vol", 128, 32, 32, 36, T::rotante, 3, 1},
        {"guerra_elettronica", "test", 126, 74, 42, 12, T::pulsante},
        {"guerra_elettronica", "pusk", 10, 74, 40, 13},
        {"guerra_elettronica", "dist_emette", 52, 74, 38, 13},
        {"iff", "iff_modo", 18, 30, 36, 36, T::rotante, 3, 0},
        {"iff", "iff_codice", 72, 41, 50, 14, T::pulsante},
        {"iff", "iff_pericolo", 150, 18, 20, 42, T::leva, 2, 0},
        {"iff", "iff_emette", 56, 61, 82, 10},
        {"sensori_alimentazione", "torretta", 22, 19, 20, 36, T::leva},
        {"sensori_alimentazione", "termico", 78, 19, 20, 36, T::leva},
        {"sensori_alimentazione", "irst", 134, 19, 20, 36, T::leva, 2, 0},   // 0.78: collegata, parte spenta (fino alla 0.77 non la leggeva nessuno)
        {"sensori_alimentazione", "pronta", 11, 55, 43, 21},
        {"sensori_alimentazione", "raffr", 64, 55, 48, 21},
        {"sensori_alimentazione", "pronto_irst", 123, 55, 43, 21},
        {"elettrico", "gen1", 20, 28, 20, 36, T::leva},
        {"elettrico", "gen2", 60, 28, 20, 36, T::leva},
        {"elettrico", "batt", 100, 28, 20, 36, T::leva},
        {"elettrico", "volt", 132, 43, 38, 14},
        {"ossigeno", "o2", 19, 19, 42, 54},
        {"ossigeno", "flusso", 90, 42, 20, 30},
        {"ossigeno", "misto", 140, 26, 20, 48, T::leva, 2, 1},
        {"ossigeno", "temp", 202, 32, 36, 36, T::rotante, 4, 1},
        {"ossigeno", "pressur", 280, 28, 20, 36, T::leva, 2, 1},
        {"ossigeno", "nastro", 344, 43, 110, 14},
        {"ossigeno", "reg", 490, 26, 20, 48, T::leva, 2, 1},
        {"ossigeno", "segna", 530, 42, 44, 16, T::pulsante},
        // 0.80.1: i comandi sulla faccia dell'unità dell'HUD (frontale e vista alta). PROPOSTA DI GIOCO: vedi comandi_unita_hud
        {"unita_hud", "hud_lum", 4, 9, 24, 21, T::rotante, 4, 3},     // la luminosità: di serie piena. Solo disegno
        {"unita_hud", "hud_setka", 36, 9, 20, 21, T::pulsante},       // la griglia: lo stato lo tiene il volo, come il tasto
        {"unita_hud", "hud_filtro", 66, 9, 20, 21, T::leva, 2, 0},    // il filtro: giorno, notte. Solo disegno
        {"unita_hud", "hud_fkp", 94, 9, 34, 21},                      // l'obiettivo e la spia del fotoregistratore: si leggono
        // 1.8.0: le due colonne nuove del frontale (quadro_motori, quadro_armi). I comandi sono quelli che c'erano, coi loro nomi; di nuovo ci sono solo
        // i tre tasti del SAU, che fanno quel che fanno i tasti della tastiera e della pagina SAU, e le letture dell'olio e delle spie
        {"quadro_motori", "giri", 5, 19, 52, 62},
        {"quadro_motori", "tgas", 103, 19, 52, 62},
        {"quadro_motori", "est1", 60, 29, 14, 14, T::pulsante},
        {"quadro_motori", "est2", 86, 29, 14, 14, T::pulsante},
        {"quadro_motori", "spie_pc", 60, 50, 40, 25},
        {"quadro_motori", "t0", 8, 85, 14, 52},
        {"quadro_motori", "t1", 23, 85, 14, 52},
        {"quadro_motori", "t2", 38, 85, 14, 52},
        {"quadro_motori", "t3", 53, 85, 14, 52},
        {"quadro_motori", "t4", 68, 85, 14, 52},
        {"quadro_motori", "carb_tot", 8, 144, 74, 12},
        {"quadro_motori", "idraulica", 88, 85, 34, 43},
        {"quadro_motori", "olio", 124, 85, 33, 43},
        {"quadro_motori", "spia_pompe", 88, 132, 33, 11},
        {"quadro_motori", "baricentro", 123, 132, 33, 11},
        {"quadro_motori", "spia_gen", 88, 147, 33, 11},
        {"quadro_motori", "spia_batt", 123, 147, 33, 11},
        {"quadro_armi", "armi_display", 7, 19, 90, 10},
        {"quadro_armi", "staz", 7, 29, 90, 71, T::rotante, 4, 0},
        {"quadro_armi", "inserito", 114, 17, 30, 34, T::leva},
        {"quadro_armi", "baie", 111, 67, 36, 36, T::rotante},
        {"quadro_armi", "cl_orizzonte", 6, 112, 36, 14, T::pulsante},
        {"quadro_armi", "sau_quota", 43, 112, 36, 14, T::pulsante},
        {"quadro_armi", "sau_rotta", 80, 112, 36, 14, T::pulsante},
        {"quadro_armi", "sau_suolo", 117, 112, 36, 14, T::pulsante},
        {"quadro_armi", "radio_display", 44, 132, 18, 12},
        {"quadro_armi", "canale", 66, 130, 19, 17, T::rotante, 20, 0},
        {"quadro_armi", "orologio", 92, 131, 62, 14, T::pulsante},
        {"quadro_armi", "carrello_spie", 6, 149, 56, 13},
        {"quadro_armi", "spia_flap", 65, 149, 36, 13},
        {"quadro_armi", "spia_freno", 103, 149, 42, 13},
        // le strisce delle viste che non hanno il pannello
        {"striscia", "striscia", 0, 0, 0, 0},
    };
    return RIGHE;
}

const std::vector<Cockpit::ElementoPannello>& Cockpit::elementi_0830() {
    // La tabella com'era fino alla 0.83.0 (i nastri di prima della 0.83.1 cliccano qui): NON SI TOCCA.
    // I rettangoli sono quelli che pannello_armi, pannello_motori, manette, le console e gli altri disegnano, relativi alla loro zona; larghi 0: tutta la zona. Vale il primo che combacia.
    // Con le posizioni, è il cockpit che tiene dove sta il comando; senza, lo dice lo stato del simulatore
    using T = TipoElemento;
    static const std::vector<ElementoPannello> RIGHE = {
        // sempre davanti: la palpebra e gli strumenti di volo
        {"palpebra", "ekran", 4, 2, 186, 9},
        {"palpebra", "punto", 196, 2, 58, 9},
        {"palpebra", "pericolo", 262, 2, 56, 9},
        {"palpebra", "attenzione", 322, 2, 62, 9},
        {"palpebra", "carb_striscia", 390, 2, 246, 9},
        {"volo", "kpp", 46, 10, 68, 68},
        {"volo", "mach", 5, 4, 30, 22},
        {"volo", "g", 8, 40, 24, 36},
        {"volo", "var", 128, 40, 24, 36},
        {"volo", "vel", 7, 103, 42, 56},
        {"volo", "quota", 59, 103, 42, 56},
        {"volo", "rv", 111, 103, 42, 56},
        // F7: armamento e carrello
        {"armi", "inserito", 14, 22, 26, 44, T::leva},
        {"armi", "staz", 46, 30, 36, 36, T::rotante, 4, 0},
        {"armi", "baie", 85, 30, 36, 36, T::rotante},
        {"armi", "sportello", 123, 24, 32, 46, T::rotante},
        {"armi", "armi_display", 11, 74, 138, 9},
        {"armi", "carrello", 16, 108, 22, 30, T::leva},
        {"armi", "carrello_spie", 40, 110, 32, 30},
        {"armi", "parac", 88, 108, 22, 28, T::leva, 2, 0},
        {"armi", "getto", 118, 106, 32, 32, T::pulsante},
        // F7: motori e carburante
        {"motori", "est1", 12, 108, 20, 22, T::pulsante},
        {"motori", "est2", 102, 108, 20, 22, T::pulsante},
        {"motori", "giri", 12, 34, 48, 54},
        {"motori", "tgas", 74, 34, 48, 54},
        {"motori", "idraulica", 51, 100, 32, 38},
        {"motori", "t0", 150, 24, 14, 90},
        {"motori", "t1", 174, 24, 14, 90},
        {"motori", "t2", 198, 24, 14, 90},
        {"motori", "t3", 222, 24, 14, 90},
        {"motori", "t4", 246, 24, 14, 90},
        {"motori", "carb_tot", 150, 120, 112, 12},
        {"motori", "seq_aut", 278, 30, 20, 42, T::leva, 2, 1},
        {"motori", "baricentro", 278, 84, 20, 18},
        // F7: riserva
        {"riserva", "kpp_r", 16, 28, 36, 36},
        {"riserva", "vel_r", 69, 29, 30, 40},
        {"riserva", "quota_r", 111, 29, 30, 40},
        {"riserva", "orologio", 20, 90, 40, 40, T::pulsante},
        {"riserva", "bussola", 82, 98, 60, 32},
        // F7: la cloche e la sua legenda: la zona comincia a x 260, y 392
        {"cloche", "cl_cursore", 46, 5, 8, 8, T::pulsante},
        {"cloche", "cl_aggancio", 52, 9, 8, 8, T::pulsante},
        {"cloche", "cl_orizzonte", 43, 14, 8, 8, T::pulsante},
        {"cloche", "cl_grilletto", 56, 36, 8, 8, T::pulsante},
        {"cloche", "cl_compensa", 65, 5, 8, 8, T::pulsante},
        {"cloche", "cl_laser", 60, 9, 8, 8, T::pulsante},
        {"cloche", "cl_ap", 69, 14, 8, 8, T::pulsante},
        {"cloche", "cl_cursore", -200, 6, 176, 11, T::pulsante},
        {"cloche", "cl_aggancio", -200, 24, 176, 11, T::pulsante},
        {"cloche", "cl_orizzonte", -200, 42, 176, 11, T::pulsante},
        {"cloche", "cl_grilletto", -200, 60, 176, 11, T::pulsante},
        {"cloche", "cl_compensa", 144, 6, 176, 11, T::pulsante},
        {"cloche", "cl_laser", 144, 24, 176, 11, T::pulsante},
        {"cloche", "cl_ap", 144, 42, 176, 11, T::pulsante},
        {"cloche", "cloche", 34, 4, 52, 84},
        // F8: i tasti sulle impugnature stanno in comando_sotto; qui la legenda
        {"manette", "man_radar", 14, 217, 110, 11, T::pulsante},
        {"manette", "man_freno", 14, 228, 110, 11, T::pulsante},
        {"manette", "man_bengala", 14, 239, 110, 11, T::pulsante},
        {"manette", "man_chaff", 14, 250, 110, 11, T::pulsante},
        {"manette", "man_radio", 14, 261, 110, 11, T::pulsante},
        {"manette", "man_campo", 14, 272, 110, 11, T::pulsante},
        {"manette", "flap", 117, 30, 24, 76, T::rotante, 4, 0},
        {"manette", "carr_em", 117, 146, 24, 26, T::leva, 2, 0},
        {"manette", "fermo_pc", 44, 58, 68, 20, T::pulsante},
        {"manette", "manetta", 40, 34, 76, 172, T::pulsante},
        {"avviamento", "mot1", 18, 28, 26, 44, T::leva},
        {"avviamento", "mot2", 54, 28, 26, 44, T::leva},
        {"avviamento", "pompa_acc", 90, 28, 26, 44, T::leva, 2, 0},
        {"avviamento", "avvio", 128, 38, 44, 18, T::pulsante},
        {"avviamento", "accens", 132, 60, 36, 22},
        {"carburante_pompe", "p1", 13, 28, 22, 34, T::leva},
        {"carburante_pompe", "p2", 41, 28, 22, 34, T::leva},
        {"carburante_pompe", "p3", 69, 28, 22, 34, T::leva},
        {"carburante_pompe", "p4", 97, 28, 22, 34, T::leva},
        {"carburante_pompe", "seq_pompe", 142, 28, 36, 40, T::rotante, 2, 0},
        {"carburante_pompe", "baricentro", 18, 68, 150, 14},
        {"carburante_pompe", "sonda", 119, 28, 22, 34, T::leva},          // 0.90: come nella tabella di oggi (a regola rifornimento_090 spenta il clic non fa niente)
        {"contromisure", "progr", 14, 26, 36, 38, T::rotante, 4, 1},
        {"contromisure", "salva", 62, 26, 36, 38, T::rotante, 4, 1},
        {"contromisure", "ppr", 108, 26, 72, 12},
        {"contromisure", "ppi", 108, 42, 72, 12},
        {"contromisure", "lancio", 108, 60, 72, 16, T::pulsante},
        {"luci", "navig", 14, 30, 32, 32, T::rotante},
        {"luci", "formaz", 60, 30, 32, 32, T::rotante},
        {"luci", "uv", 106, 30, 32, 32, T::rotante},
        {"luci", "rossa", 150, 30, 32, 32, T::rotante},
        {"luci", "faro_sonda", 62, 69, 64, 10, T::pulsante},             // 0.90: come sopra
        {"radio", "radio_display", 20, 28, 150, 14},
        {"radio", "trasm", 20, 66, 160, 14},
        {"radio", "aut_1", 42, 45, 13, 15, T::rotante, 10, 0},
        {"radio", "aut_2", 57, 45, 13, 15, T::rotante, 10, 0},
        {"radio", "aut_3", 72, 45, 13, 15, T::rotante, 10, 0},
        {"radio", "aut_4", 87, 45, 13, 15, T::rotante, 10, 0},
        {"radio", "aut_invia", 106, 45, 34, 15, T::pulsante},
        {"radio", "aut_spie", 144, 46, 28, 12},
        {"radio", "canale", 190, 26, 44, 44, T::rotante, 20, 0},
        {"radio", "volume", 246, 26, 44, 44, T::rotante, 4, 1},
        {"radio", "soccorso", 308, 24, 32, 44, T::leva, 2, 1},
        {"radio", "silenzio", 356, 14, 32, 54, T::leva, 2, 1},
        // F9
        {"navigazione_pnk", "nav_riga1", 16, 24, 168, 12},
        {"navigazione_pnk", "nav_riga2", 16, 40, 168, 12},
        {"navigazione_pnk", "nav_modo", 14, 58, 38, 32, T::rotante, 3, 0},
        {"navigazione_pnk", "pr_meno", 58, 64, 28, 16, T::pulsante},
        {"navigazione_pnk", "pr_piu", 90, 64, 28, 16, T::pulsante},
        {"navigazione_pnk", "fix", 122, 64, 28, 16, T::pulsante},
        {"navigazione_pnk", "corr", 154, 64, 28, 16, T::pulsante},
        {"radar_pannello", "radar_modo", 14, 30, 40, 40, T::rotante},
        {"radar_pannello", "settore", 66, 30, 40, 40, T::rotante},
        {"radar_pannello", "pot_rid", 114, 30, 20, 36, T::leva, 2, 0},
        {"radar_pannello", "terreno", 150, 30, 20, 40, T::leva},
        {"radar_pannello", "emissione", 60, 74, 66, 14},
        {"radar_pannello", "pul", 130, 76, 42, 12, T::pulsante},   // 0.80: il radar aria-aria. Tre stati a giro: li tiene il volo
        {"guerra_elettronica", "disturbo", 14, 30, 40, 40, T::rotante, 3, 0},
        {"guerra_elettronica", "localizz", 70, 30, 40, 40, T::rotante, 4, 0},   // 0.77: di serie spento
        {"guerra_elettronica", "spo_vol", 128, 30, 32, 38, T::rotante, 3, 1},
        {"guerra_elettronica", "test", 122, 74, 40, 12, T::pulsante},
        {"guerra_elettronica", "pusk", 14, 74, 44, 12},
        {"guerra_elettronica", "dist_emette", 60, 74, 48, 12},
        {"iff", "iff_modo", 16, 30, 40, 40, T::rotante, 3, 0},
        {"iff", "iff_codice", 72, 36, 50, 14, T::pulsante},
        {"iff", "iff_pericolo", 150, 28, 20, 40, T::leva, 2, 0},
        {"iff", "iff_emette", 60, 56, 80, 12},
        {"sensori_alimentazione", "torretta", 20, 30, 20, 36, T::leva},
        {"sensori_alimentazione", "termico", 74, 30, 20, 36, T::leva},
        {"sensori_alimentazione", "irst", 128, 30, 20, 36, T::leva, 2, 0},   // 0.78: collegata, parte spenta (fino alla 0.77 non la leggeva nessuno)
        {"sensori_alimentazione", "pronta", 10, 68, 42, 18},
        {"sensori_alimentazione", "raffr", 60, 68, 50, 18},
        {"sensori_alimentazione", "pronto_irst", 116, 68, 44, 18},
        {"elettrico", "gen1", 20, 30, 20, 36, T::leva},
        {"elettrico", "gen2", 60, 30, 20, 36, T::leva},
        {"elettrico", "batt", 100, 30, 20, 36, T::leva},
        {"elettrico", "volt", 132, 44, 38, 14},
        {"ossigeno", "o2", 22, 34, 36, 46},
        {"ossigeno", "flusso", 90, 40, 20, 18},
        {"ossigeno", "misto", 140, 28, 20, 44, T::leva, 2, 1},
        {"ossigeno", "temp", 200, 30, 40, 40, T::rotante, 4, 1},
        {"ossigeno", "pressur", 280, 30, 20, 36, T::leva, 2, 1},
        {"ossigeno", "nastro", 344, 36, 110, 14},
        {"ossigeno", "reg", 490, 30, 20, 40, T::leva, 2, 1},
        {"ossigeno", "segna", 530, 40, 44, 16, T::pulsante},
        // 0.80.1: i comandi sulla faccia dell'unità dell'HUD (frontale e vista alta). PROPOSTA DI GIOCO: vedi comandi_unita_hud
        {"unita_hud", "hud_lum", 4, 9, 24, 21, T::rotante, 4, 3},     // la luminosità: di serie piena. Solo disegno
        {"unita_hud", "hud_setka", 36, 9, 20, 21, T::pulsante},       // la griglia: lo stato lo tiene il volo, come il tasto
        {"unita_hud", "hud_filtro", 66, 9, 20, 21, T::leva, 2, 0},    // il filtro: giorno, notte. Solo disegno
        {"unita_hud", "hud_fkp", 94, 9, 34, 21},                      // l'obiettivo e la spia del fotoregistratore: si leggono
        // le strisce delle viste che non hanno il pannello
        {"striscia", "striscia", 0, 0, 0, 0},
    };
    return RIGHE;
}

int StrumentiVolo::posizione(std::string_view id) const {
    if (posizioni)
        if (const auto it = posizioni->find(id); it != posizioni->end()) return it->second;
    for (const auto& e : Cockpit::elementi())
        if (e.id == id) return e.iniziale;
    return 0;
}

Cockpit::ComandoPannello Cockpit::comando_sotto(std::string_view vista_id, int x, int y, const StrumentiVolo* s, bool tabella_0830) const {
    if (!s) return geometria_.comando_sotto(vista_id, x, y, nullptr, tabella_0830);
    const GeometriaClic::PosizioneManette m{{s->postbruciatore[0], s->postbruciatore[1]}, {s->manetta[0], s->manetta[1]}};
    return geometria_.comando_sotto(vista_id, x, y, &m, tabella_0830);
}

bool Cockpit::tipo_comando(std::string_view id, TipoElemento& tipo) {
    for (const auto& e : elementi())
        if (e.id == id) return tipo = e.tipo, true;
    // quelli che la tabella non ha: i tasti delle manette ci sono con la legenda; restano le spie sotto la firma e i due schermi delle minacce
    if (id == "rad" || id == "las" || id == "ap") return tipo = TipoElemento::pulsante, true;
    if (id == "firma" || id == "spo15") return tipo = TipoElemento::strumento, true;
    return false;
}

void Cockpit::prepara_geometria() {
    GeometriaClic g;
    for (const Vista& v : viste_) {
        GeometriaClic::Vista q;
        q.id = v.id;
        for (const Zona& z : v.zone) q.zone.push_back({z.id, z.r, livello_massimo(v.id, z.id)});
        q.unita_hud = zona(v.id, "unita_hud");
        const Sguardo sg = sguardo(v.id);
        q.sguardo_destra = sg.destra, q.sguardo_giu = sg.giu;
        g.viste.push_back(std::move(q));
    }
    g.elementi = &elementi();
    g.elementi_0830 = &elementi_0830();
    // il tasto (y+10 e y+146, 18×12) e la sua etichetta sullo schermo (y+28 e y+129, 11 px), con un margine
    g.mfd = {8, 39, 129, 160, 17, 25, 24, MFD_SCHERMO, 128, 90, 128, 66, 5.0};
    g.colonna_fascia = zona("sensore", "tasti_su").w / 5;   // i tasti sono larghi meno, nelle loro colonne; il pieno schermo ha la stessa fascia
    // l'impugnatura è alta 46 e ha la sommità a y+160−70·m, o a y+38 col postbruciatore: la mano la prende a metà, a y+183−70·m
    g.manette = {{{{48, 8, 0, "man_radar"}, {64, 8, 0, "man_freno"}, {48, 24, 0, "man_bengala"}, {64, 24, 0, "man_chaff"}, {92, 8, 1, "man_radio"}, {108, 8, 1, "man_campo"}}}, 8, 38, 160, 70, 183};
    g.minacce = {MINACCE_SPO15, MINACCE_FIRMA, {{{"rad", 74}, {"las", 99}, {"ap", 124}}}, 52, 22, 11};
    g.tela_w = LARGHEZZA_TELA, g.tela_h = ALTEZZA_TELA;
    geometria_ = std::move(g);
}

int Cockpit::livello_massimo(std::string_view vista_id, std::string_view zona_id) const {
    // i pannelli delle console hanno il livello della console intera
    const std::string_view pannello = vista_id == "console_s" || vista_id == "console_d" ? vista_id : zona_id;
    if (zona_id == "mondo") return 1;
    const auto it = ingrandimento_.find(pannello);
    return it == ingrandimento_.end() ? 1 : it->second;
}

std::string Cockpit::pannello_sotto(std::string_view vista_id, int x, int y) const {
    const Vista* v = vista(vista_id);
    if (!v) return {};
    const auto dentro = [&](const Rettangolo& r) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; };
    for (const auto& z : v->zone) {
        if (z.id == "mondo" || z.id == "hud" || z.id == "immagine" || z.id == "carta" || !dentro(z.r)) continue;
        if ((z.id == "mfd_s" || z.id == "mfd_d") && dentro(interno(vista_id, z.id))) return {};
        return z.id;
    }
    return {};
}

std::string Cockpit::zona_ingrandibile(std::string_view vista_id, int x, int y) const { return geometria_.zona_ingrandibile(vista_id, x, y); }

void Cockpit::disegna(Tela& t, std::string_view vista_id, const StrumentiVolo& s) const { disegna_vista(t, vista_id, s, nullptr, false); }

std::vector<Cockpit::RiquadroPannello> Cockpit::impagina(std::string_view vista_id, const StrumentiVolo& s, Tela* nuda) const {
    std::vector<RiquadroPannello> riquadri;
    Tela mia;
    disegna_vista(nuda ? *nuda : mia, vista_id, s, &riquadri, true);
    return riquadri;
}

void Cockpit::disegna_vista(Tela& t, std::string_view vista_id, const StrumentiVolo& s, std::vector<RiquadroPannello>* riquadri, bool senza_scritte) const {
    const Vista* v = vista(vista_id);
    if (!v) return;
    // le zone dinamiche restano come le ha lasciate la scena: si salvano e si rimettono dopo il disegno
    std::vector<Rettangolo> dinamiche;
    for (const auto& z : zone_dinamiche(vista_id)) {
        const int x0 = std::max(0, z.r.x), y0 = std::max(0, z.r.y);
        const int x1 = std::min(t.larghezza(), z.r.x + z.r.w), y1 = std::min(t.altezza(), z.r.y + z.r.h);
        if (x0 < x1 && y0 < y1) dinamiche.push_back({x0, y0, x1 - x0, y1 - y0});
    }
    std::vector<std::uint8_t> salvate;
    for (const auto& r : dinamiche)
        for (int y = r.y; y < r.y + r.h; ++y) salvate.insert(salvate.end(), t.riga(y) + r.x, t.riga(y) + r.x + r.w);

    const Fonti f{b7_, b10_, cifre5_, fosforo_};
    Pennello p(t, f);
    p.riquadri = riquadri, p.senza_scritte = senza_scritte;
    t.togli_ritaglio();
    const auto Z = [&](std::string_view id) { return zona(vista_id, id); };
    const Rettangolo rq = v->riquadro;
    std::vector<std::pair<std::string, Rettangolo>> zone;
    for (const auto& z : v->zone) zone.emplace_back(z.id, z.r);

    if (vista_id == "frontale") {
        const Rettangolo m = Z("mondo");
        p.apri_pannello("unita_hud");
        p.ritaglia(m.x, m.y, m.x + m.w, m.y + m.h);
        unita_hud(p, m.x + m.w / 2, m.y + m.h, 0, vetro_hud(vista_id), Z("unita_hud"), &s);
        p.senza_ritaglio();
        piano_alto(p, Z("palpebra"), Z("volo"), Z("mfd_s"), Z("mfd_d"), Z("minacce"), s);
        p.apri_pannello("quadro_motori");
        quadro_motori(p, t, Z("quadro_motori"), s, fondo_motori_);
        p.apri_pannello("quadro_armi");
        quadro_armi(p, t, Z("quadro_armi"), s, fondo_armi_);
    } else if (vista_id == "alta") {
        const Rettangolo m = Z("mondo");
        p.apri_pannello("unita_hud");
        p.ritaglia(m.x, m.y, m.x + m.w, m.y + m.h);
        unita_hud(p, m.x + m.w / 2, m.y + m.h, 0, vetro_hud(vista_id), Z("unita_hud"), &s);
        p.senza_ritaglio();
        p.apri_pannello("striscia");
        striscia_alta(p, t, Z("striscia"), s, fondo_striscia_);
    } else if (vista_id == "fianco_s" || vista_id == "fianco_d") {
        p.apri_pannello("striscia");
        striscia_alta(p, t, Z("striscia"), s, fondo_striscia_);
    } else if (vista_id == "sensore") {
        p.apri_pannello("tasti_su");
        tasti_sensore(p, Z("tasti_su"), Z("tasti_giu"), s);
        p.apri_pannello("striscia");
        striscia_sensore(p, Z("striscia"), s);
    } else if (vista_id == "carta") {
        p.apri_pannello("striscia");
        striscia_carta(p, Z("striscia"), s);
    } else if (vista_id == "basso") {
        // lo sguardo in basso: in alto le righe di mezzo del fuori del frontale (riga_basso), coi montanti del vetro dell'HUD che le
        // attraversano; poi il piano alto com'è nel frontale
        const Rettangolo m = Z("mondo");
        const Rettangolo frontale = zona("frontale", "mondo");
        p.riempi(rq.x, m.y + m.h, rq.w, rq.y + rq.h - m.y - m.h, NERI + 1);
        p.ritaglia(m.x, m.y, m.x + m.w, m.y + m.h);
        unita_hud(p, m.x + m.w / 2, frontale.y + frontale.h, m.y - riga_basso(), vetro_hud(vista_id));
        p.senza_ritaglio();
        piano_alto(p, Z("palpebra"), Z("volo"), Z("mfd_s"), Z("mfd_d"), Z("minacce"), s);
        p.apri_pannello("armi");
        pannello_armi(p, Z("armi"), s);
        p.apri_pannello("motori");
        pannello_motori(p, Z("motori"), s);
        p.apri_pannello("riserva");
        pannello_riserva(p, Z("riserva"), s);
        p.apri_pannello("cloche");
        cloche(p, Z("cloche"), rq);
    } else if (vista_id == "console_s") {
        davanzale(p, Z("mondo"), rq);
        console_sinistra(p, zone, s);
    } else if (vista_id == "console_d") {
        davanzale(p, Z("mondo"), rq);
        console_destra(p, zone, s);
    }
    t.togli_ritaglio();

    auto da = salvate.cbegin();
    for (const auto& r : dinamiche)
        for (int y = r.y; y < r.y + r.h; ++y, da += r.w) std::copy(da, da + r.w, t.riga(y) + r.x);
}

void Cockpit::disegna_fuori(Tela& t, std::string_view vista_id, const StrumentiVolo& s) const {
    const Rettangolo m = zona(vista_id, "mondo");
    if (m.w <= 0 || m.h <= 0) return;
    const bool notte = s.notte;
    if (vista_id == "console_s" || vista_id == "console_d") {
        // il fianco in virata: cielo a fasce, campi a strisce, di notte le stelle
        const double pend = vista_id == "console_s" ? 0.08 : -0.08;
        for (int y = m.y; y < m.y + m.h; ++y) {
            std::uint8_t* riga = t.riga(y);
            for (int x = m.x; x < m.x + m.w; ++x) {
                const double orizz = m.y + 64 + (x - m.x - m.w / 2) * pend;
                const int soglia = BAYER4[y & 3][x & 3];
                int c;
                if (y < orizz) {
                    const double fascia = std::clamp((y - m.y) / (orizz - m.y) * 15, 0.0, 15.0);
                    const int k = std::min(static_cast<int>(fascia), 14);
                    c = CIELO + k + (soglia < (fascia - k) * 16 ? 1 : 0);
                    if (notte && y < orizz - 6 && hash_campo(x, y + 7777) % 1000 < 5) c = 7;
                } else {
                    const int fx = x / 26, fy = static_cast<int>(std::floor((y - m.y - 60) / 5.0));
                    c = tab(((fx + fy) % 3 + 3) % 3 == 0 ? 3 : 1, 8);
                    if (notte) c = luce_(3, u8(c));
                }
                riga[x] = u8(c);
            }
        }
        return;
    }
    // il fuori del frontale (tavola 3): righe dello schermo spostate per le viste alta e basso
    const Rettangolo hf = zona("frontale", "hud"), h = zona(vista_id, "hud");
    const int dy = vista_id == "basso" ? riga_basso() - m.y : h.w > 0 ? hf.y - h.y : 0;
    const double CX = m.x + m.w / 2.0, CY = hf.y + hf.h / 2.0 - 19;
    constexpr double FOCALE = 8 / (PI / 180.0);
    const Colormap& nebbia = notte ? nebbia_notte_ : nebbia_giorno_;
    const int livello = notte ? 3 : LUCE_NORMALE;
    const double visib = notte ? 6000.0 : 26000.0;
    const double fi = rad(s.rollio_deg), th = rad(s.beccheggio_deg), ps = rad(s.prua_deg);
    const double h_radar = std::max(1.0, s.quota_radar_m > 0 ? s.quota_radar_m : s.quota_m);
    const std::uint8_t collina_c = nebbia(notte ? 13 : 12, luce_(livello, u8(tab(0, 7))));
    for (int y = m.y; y < m.y + m.h; ++y) {
        std::uint8_t* riga = t.riga(y);
        const int ys = y + dy;
        for (int x = m.x; x < m.x + m.w; ++x) {
            const double u = x - CX, v = ys - CY;
            const double destra = (u * std::cos(fi) - v * std::sin(fi)) / FOCALE;
            const double giu = (u * std::sin(fi) + v * std::cos(fi)) / FOCALE;
            const double avanti = std::cos(th) + giu * std::sin(th);
            const double basso = -std::sin(th) + giu * std::cos(th);
            const int soglia = BAYER4[ys & 3][x & 3];
            if (basso > 1e-4) {
                // campi stretti e lunghi come nell'Assia, orientati col reticolo delle strade
                const double tp = h_radar / basso, fx = tp * avanti, fr = tp * destra;
                const double wx = fx * std::sin(ps) + fr * std::cos(ps), wy = fx * std::cos(ps) - fr * std::sin(ps);
                const std::int64_t hh = hash_campo(static_cast<std::int64_t>(std::floor(wx / 90)),
                                                   static_cast<std::int64_t>(std::floor(wy / 240)));
                const std::int64_t scelta = hh % 100;
                int rampa = scelta < 42 ? 1 : scelta < 70 ? 0 : scelta < 88 ? 3 : scelta < 96 ? 2 : 6;
                int gradino = 8 + static_cast<int>((hh >> 8) % 4) - (rampa == 3 ? 1 : 0);
                if (std::abs(modulo(wx + 40, 3100) - 1550) > 1538 || std::abs(modulo(wy + 900, 4300) - 2150) > 2139)
                    rampa = 6, gradino = 9;
                const std::uint8_t idx = luce_(livello, u8(tab(rampa, gradino)));
                const double lf = std::clamp(tp * std::hypot(avanti, destra) / visib * 15, 0.0, 14.999);
                const int kf = static_cast<int>(lf);
                riga[x] = soglia < (lf - kf) * 16 ? nebbia(std::min(kf + 1, 15), idx) : nebbia(kf, idx);
                continue;
            }
            const double elev = std::atan2(-basso, std::hypot(avanti, destra)) * 180.0 / PI;
            const double az = std::atan2(destra, avanti) * 180.0 / PI;
            const double profilo = 0.55 + 0.35 * std::sin(rad(az * 3.1 + 40)) + 0.25 * std::sin(rad(az * 7.3));
            if (elev >= 0 && elev < profilo) {
                riga[x] = collina_c;
                continue;
            }
            const double fascia = std::clamp(15 - elev / 30 * 15, 0.0, 15.0);
            const int k = std::min(static_cast<int>(fascia), 14);
            int c = CIELO + k + (soglia < (fascia - k) * 16 ? 1 : 0);
            if (notte) {
                // stelle e Luna (0,5°: 4 px di diametro, con un alone a retino)
                const std::int64_t hs = hash_campo(x, ys + 5555);
                if (elev > 4 && hs % 1000 < 4) c = hs % 10 < 3 ? 15 : 7;
                const double d = std::hypot(x - CX - 150.0, ys - 46.0);
                if (d < 9 && soglia < (9 - d) * 1.2) c = CIELO + 15;
                if (d <= 2.3) c = 15;
            }
            riga[x] = u8(c);
        }
    }
}

}  // namespace prizrak
