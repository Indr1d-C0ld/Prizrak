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

#include "sagoma_sinottico.hpp"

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
    void fuori_gruppo() { gruppo_ = -1; }   // quel che segue sta direttamente sul pannello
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
// Chi aggiunge un pannello scrive coi comandi di Quadro (nodo 113), o con scritta(), didascalia(), selettore(), display(): passano tutti da
// Pennello::scrivi, che registra il riquadro. Se si spostano dei comandi, la tabella di Cockpit::elementi() segue il disegno; quella d'allora
// resta in elementi_0830() per i nastri di prima.
constexpr int ARCO_SELETTORE = 6;   // MARGINE_GRUPPO è 2 e DISTACCO 1: li misura la prova
constexpr int R_SELETTORE = 8, R_SELETTORE_GRANDE = 11;   // le due misure di manopola

using Genere = Cockpit::RiquadroPannello::Genere;

// Una riga di comandi: la quota dei comandi e le due linee delle didascalie (la sommità delle maiuscole), sopra e sotto
struct Riga {
    int y, sopra, sotto;
};
// La riga di serie attorno a leve e selettori: didascalia sopra a 21 punti dal centro (a 29 se nella riga c'è una leva col coperchio, che si
// apre fra la leva e la scritta), sotto a 14; `giu`: di quanto scende la linea di sotto (le manopole grandi)
constexpr Riga riga(int y, bool coperchio = false, int giu = 0) { return {y, y - (coperchio ? 29 : 21), y + 14 + giu}; }

int scritta(Pennello& p, int x, int y, std::string_view testo, Allinea a = Allinea::centro) {
    return p.scrivi(p.f.b7, x, y, testo, CREMA, a, OMBRA);
}

// La didascalia di un comando, centrata sulla sua x: `verso` −1 sopra, +1 sotto
void didascalia(Pennello& p, int x, int y, std::string_view testo, int verso) {
    if (auto* q = p.riquadro(p.scrivi(p.f.b7, x, y, testo, CREMA, Allinea::centro, OMBRA, Genere::didascalia))) q->riga = verso;
}
void sopra(Pennello& p, int x, const Riga& r, std::string_view testo) { didascalia(p, x, r.sopra, testo, -1); }
void sotto(Pennello& p, int x, const Riga& r, std::string_view testo) { didascalia(p, x, r.sotto, testo, +1); }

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

// Le capacità dei serbatoi T0, T1, T2, T3 e ali, le stesse di app/sistemi.cpp e del sinottico di F7: 9300 kg in tutto (dossier 09 §5.3)
constexpr std::array<double, 5> CAPACITA_SERBATOI{800, 2300, 2400, 2000, 1800};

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

// Il fondo di una vista intera, dalla riga `y0` in giù
void posa_fondo_da(Tela& t, const Tela& fondo, int y0) {
    for (int y = y0; y < t.altezza(); ++y) std::copy_n(fondo.dati() + static_cast<std::ptrdiff_t>(y) * fondo.larghezza(), t.larghezza(), t.riga(y));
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

// --- i pannelli delle viste F7, F8 e F9 (nodo 113; docs/14 §3.1 e §4) ---
//
// Ogni pannello è descritto una volta sola e percorso due volte: la prima (`fondo`) disegna quel che non cambia mai, vernice, viti, linee dei gruppi,
// incavi, ghiere, dadi delle leve, e resta da parte (Cockpit::prepara_fondi); la seconda, a ogni fotogramma, mette sopra leve, manopole, lampade,
// lancette e scritte. Così un comando sta in un posto solo del codice, e il fondo sotto di lui non può restare indietro.
// Nessun apparato inventato: ogni strumento, spia e comando è uno che c'era nella stessa vista fino alla 1.10.0, o nelle colonne del frontale.
class Quadro {
public:
    Quadro(Pennello& pennello, Tela& tela, const Rettangolo& zona, bool di_fondo, int seme_, int base_ = SUKHOI)
        : p(pennello), t(tela), z(zona), fondo(di_fondo), seme(seme_), base(base_) {}
    Pennello& p;
    Tela& t;
    const Rettangolo z;
    const bool fondo;
    const int seme, base;

    int X(int x) const { return z.x + x; }
    int Y(int y) const { return z.y + y; }
    Riga su(const Riga& r) const { return {r.y + z.y, r.sopra + z.y, r.sotto + z.y}; }

    // La lamiera del pannello coi quattro fermi a quarto di giro
    void lamiera() {
        if (!fondo) return;
        vernice(t, z, base, seme, false);
        bordo_pannello(t, z, base, seme);
        for (const int fx : {4, z.w - 5})
            for (const int fy : {4, z.h - 5}) fermo(X(fx), Y(fy));
    }
    void fermo(int x, int y) {
        p.disco(x + 1, y + 1, 2, base);
        p.disco(x, y, 2, base + 3);
        for (int g = 0; g < 360; g += 15) {
            const double a = rad(g), l = -std::sin(a) * 0.62 + std::cos(a) * 0.78;
            p.punto(x + arr(std::sin(a) * 2.0), y - arr(std::cos(a) * 2.0), base + (l > 0.4 ? 6 : l > -0.3 ? 4 : 1));
        }
        const bool giu = grana(x, y, seme) < 0.5;
        p.linea(x - 1, y + (giu ? -1 : 1), x + 1, y + (giu ? 1 : -1), NERI);
    }
    // La linea bianca attorno a un gruppo di comandi: stampata, con gli angoli tagliati e un'ombra sotto; il titolo sta nell'interruzione
    void gruppo(int x, int y, int w, int h, std::string_view titolo) {
        const int x0 = X(x), y0 = Y(y), x1 = x0 + w - 1, y1 = y0 + h - 1;
        if (!fondo) {
            p.registra(Genere::gruppo, {x0, y0, w, h}, titolo);
            p.scrivi(p.f.b7, x0 + 11, y0 - 3, titolo, CREMA, Allinea::sinistra, OMBRA, Genere::titolo);
            return;
        }
        const auto linee = [&](int d, int c) {
            p.linea(x0 + 3 + d, y0 + d, x1 - 3 + d, y0 + d, c), p.linea(x0 + 3 + d, y1 + d, x1 - 3 + d, y1 + d, c);
            p.linea(x0 + d, y0 + 3 + d, x0 + d, y1 - 3 + d, c), p.linea(x1 + d, y0 + 3 + d, x1 + d, y1 - 3 + d, c);
            for (const int k : {1, 2}) {
                p.punto(x0 + k + d, y0 + 3 - k + d, c), p.punto(x1 - k + d, y0 + 3 - k + d, c);
                p.punto(x0 + k + d, y1 - 3 + k + d, c), p.punto(x1 - k + d, y1 - 3 + k + d, c);
            }
        };
        linee(1, base + 1);
        linee(0, LINEA_GRUPPO);
        // dove la vernice della linea è andata via
        for (int k = 0; k < w; ++k)
            if (grana(k / 2, y, seme + 11) < 0.05) p.punto(x0 + k, y1, base + 3);
        p.riempi(x0 + 7, y0 - 1, p.f.b7.misura(titolo) + 8, 4, base + 2);
    }
    void scritta(int x, int y, std::string_view testo, Allinea a = Allinea::sinistra) {
        if (!fondo) prizrak::scritta(p, X(x), Y(y), testo, a);
    }
    void didascalia(int x, int y, std::string_view testo) {
        if (!fondo) prizrak::didascalia(p, X(x), Y(y), testo, +1);
    }
    // Una manopola col suo arco di posizioni
    void selettore(int x, const Riga& r, int raggio, const std::vector<std::string_view>& posizioni, int scelto, std::string_view titolo = "", double a0 = -120, double a1 = 120) {
        if (fondo) {
            p.disco(X(x) + 2, Y(r.y) + 3, raggio, base);
            return;
        }
        prizrak::selettore(p, X(x), su(r), raggio, posizioni, scelto, titolo, a0, a1);
        zigrino(p, X(x), Y(r.y), raggio);
        // il labbro della faccia: un arco in luce dalla parte della luce. Non dove passa la tacca
        const double k = rad(a0 + (a1 - a0) * std::clamp(scelto, 0, std::max(static_cast<int>(posizioni.size()) - 1, 0)) / std::max<double>(static_cast<double>(posizioni.size()) - 1.0, 1.0));
        for (int g = -85; g <= 10; g += 8) {
            const double a = rad(g), rr = raggio - 2.0;
            if (std::abs(std::sin(a - k)) * rr < 3.0) continue;
            p.punto(X(x) + arr(std::sin(a) * rr), Y(r.y) - arr(std::cos(a) * rr), NERI + 3);
        }
    }
    // Il dado di una leva, che è avvitato al pannello, e la leva: un gambo tornito con la punta a pallina
    void dado(int x, int y) {
        p.disco(X(x) + 2, Y(y) + 2, 5, base);
        p.disco(X(x), Y(y), 5, NERI + 1);
        for (int g = 0; g < 360; g += 12) {
            const double a = rad(g), l = -std::sin(a) * 0.62 + std::cos(a) * 0.78;
            p.punto(X(x) + arr(std::sin(a) * 5.0), Y(y) - arr(std::cos(a) * 5.0), l > 0.45 ? base + 6 : l > -0.2 ? base + 4 : NERI);
            p.punto(X(x) + arr(std::sin(a) * 3.6), Y(y) - arr(std::cos(a) * 3.6), l > 0.3 ? NERI + 4 : l > -0.4 ? NERI + 3 : NERI + 2);
        }
    }
    void gambo(int x, int y, int verso) {   // −1 su, +1 giù, 0 al centro
        const int cx = X(x), cy = Y(y);
        p.disco(cx, cy, 2, NERI);
        if (verso != 0) {
            const int y0 = verso < 0 ? cy - 8 : cy, y1 = verso < 0 ? cy : cy + 8;
            p.linea(cx - 1, y0, cx - 1, y1, NERI + 6);
            p.linea(cx, y0, cx, y1, NERI + 5);
            p.linea(cx + 1, y0, cx + 1, y1, NERI + 3);
        }
        const int py = cy + verso * 9;
        p.disco(cx, py, 2, NERI + 6);
        p.punto(cx - 1, py - 1, NERI + 7), p.punto(cx, py - 1, NERI + 7), p.punto(cx - 1, py, NERI + 7);
        p.punto(cx + 1, py + 2, NERI + 4), p.punto(cx + 2, py + 1, NERI + 4), p.punto(cx, py + 2, NERI + 4);
    }
    void leva(int x, const Riga& r, bool in_su, std::string_view alto = "", std::string_view basso = "") {
        if (fondo) return dado(x, r.y);
        gambo(x, r.y, in_su ? -1 : 1);
        if (!alto.empty()) sopra(p, X(x), su(r), alto);
        if (!basso.empty()) sotto(p, X(x), su(r), basso);
    }
    void leva_protetta(int x, const Riga& r, bool aperta, std::string_view alto = "", std::string_view basso = "") {
        if (fondo) {
            // il telaietto del coperchio, avvitato
            p.riempi(X(x) - 9, Y(r.y) - 10, 21, 26, base + 1);
            dado(x, r.y);
            return;
        }
        leva_quadro(p, X(x), su(r), aperta, alto, basso);
    }
    // Tre posizioni in verticale, coi nomi a destra
    void leva_tre(int x, const Riga& r, int posizione, const std::array<std::string_view, 3>& nomi, std::string_view alto, std::string_view basso) {
        if (fondo) return dado(x, r.y);
        gambo(x, r.y, 1 - std::clamp(posizione, 0, 2));
        for (int i = 0; i < 3; ++i) {
            const int qy = Y(r.y) + (1 - i) * 9;
            p.linea(X(x) + 7, qy, X(x) + 9, qy, CREMA);
            prizrak::scritta(p, X(x) + 12, qy - 3, nomi[static_cast<std::size_t>(i)], Allinea::sinistra);
        }
        sopra(p, X(x), su(r), alto);
        sotto(p, X(x), su(r), basso);
    }
    void tasto(int x, int y, int w, int h, std::string_view testo, bool acceso = false, int colore = VERDE) {
        if (fondo) {
            p.riempi(X(x) + 1, Y(y) + h, w + 1, 2, base);
            return;
        }
        const int x0 = X(x), y0 = Y(y);
        p.cornice(x0 - 1, y0 - 1, w + 2, h + 2, NERI);
        p.riempi(x0, y0, w, h, acceso ? spia(colore, ACCESO) : NERI + 2);
        const int chiaro = acceso ? spia(colore, ALONE) : NERI + 4, scuro = acceso ? spia(colore, 1) : NERI + 1;
        p.linea(x0, y0, x0 + w - 1, y0, chiaro), p.linea(x0, y0, x0, y0 + h - 1, chiaro);
        p.linea(x0 + 1, y0 + h - 1, x0 + w - 1, y0 + h - 1, acceso ? scuro : static_cast<int>(NERI)), p.linea(x0 + w - 1, y0 + 1, x0 + w - 1, y0 + h - 1, acceso ? scuro : static_cast<int>(NERI));
        p.linea(x0 + 2, y0 + h - 2, x0 + w - 2, y0 + h - 2, scuro);
        const int io = p.registra(Genere::comando, {x0, y0, w, h}, "pulsante");
        p.scrivi(p.f.b7, x0 + w / 2, y0 + (h - 1 - 7) / 2, testo, acceso ? NERI : CREMA, Allinea::centro, -1, Genere::lettura, io);
    }
    void schermo(const Rettangolo& r, std::string_view testo, int colore = AMBRA + 6, Allinea a = Allinea::sinistra) {
        const Rettangolo q{X(r.x), Y(r.y), r.w, r.h};
        if (fondo) {
            incavo(t, q, base);
            riflesso(t, q, 0.15);
            return;
        }
        const int io = p.registra(Genere::comando, q, "display");
        p.ritaglia(q.x, q.y, q.x + q.w, q.y + q.h);
        p.scrivi(p.f.fos, a == Allinea::centro ? q.x + q.w / 2 : q.x + 4, q.y + (q.h - 7) / 2, testo, colore, a, -1, Genere::lettura, io);
        p.senza_ritaglio();
    }
    // Una lampada tonda: col nome a destra, o sotto
    void lampada(int x, int y, int colore, bool acceso, std::string_view testo) {
        if (fondo) return;
        gemma(p, X(x), Y(y), 3, colore, acceso);
        if (!testo.empty()) prizrak::scritta(p, X(x) + 8, Y(y) - 3, testo, Allinea::sinistra);
    }
    void lampada_sotto(int x, const Riga& r, int colore, bool acceso, std::string_view testo) {
        lampada(x, r.y, colore, acceso, "");
        if (!fondo) sotto(p, X(x), su(r), testo);
    }
    // Uno strumento a lancetta nella sua ghiera
    void strumento(int cx, int cy, int r, double v, double vmin, double vmax, double a0, double a1, double maggiori, double minori, const std::vector<Etichetta>& cifre,
                   double corta = std::numeric_limits<double>::quiet_NaN()) {
        const int x = X(cx), y = Y(cy);
        if (fondo) {
            ghiera(p, t, x, y, r);
            tacche(p, x, y, r, vmin, vmax, a0, a1, maggiori, minori);
            riflesso(t, {x - r, y - r, 2 * r + 1, 2 * r + 1}, 0.19, x, y, r - 1);
            return;
        }
        const auto gradi = [&](double q) { return a0 + (std::clamp(q, vmin, vmax) - vmin) / (vmax - vmin) * (a1 - a0); };
        ++p.interne;
        for (const auto& e : cifre) {
            const double a = rad(gradi(e.valore));
            const Carattere& f = r >= 24 ? p.f.b7 : p.f.cifre5;
            const double d = r - (r >= 24 ? 11.0 : 10.0);
            p.scrivi(f, arr(x + std::sin(a) * d), arr(y - std::cos(a) * d) - (r >= 24 ? 3 : 2), e.testo, NERI + 7, Allinea::centro);
        }
        --p.interne;
        if (!std::isnan(corta)) lancetta(p, x, y, r * 0.5, a0 + corta * (a1 - a0), NERI + 5, NERI + 1);
        lancetta(p, x, y, r - 4.0, gradi(v), NERI + 7, NERI + 1);
        mozzo(p, x, y);
    }
    // un vetro che riempie la scena
    void vetro(const Rettangolo& r) {
        if (fondo) incavo(t, {X(r.x), Y(r.y), r.w, r.h}, base);
    }
    // le feritoie dell'aria: lamiera tagliata e piegata
    void griglia(int x, int y, int w, int h) {
        if (!fondo) return;
        for (int k = 0; k + 5 <= h; k += 7) {
            p.riempi(X(x), Y(y + k), w, 4, NERI);
            p.linea(X(x) + 1, Y(y + k), X(x + w) - 2, Y(y + k), base + 1);
            p.linea(X(x), Y(y + k) + 4, X(x + w) - 1, Y(y + k) + 4, base + 5);
            p.punto(X(x), Y(y + k), base + 2), p.punto(X(x + w) - 1, Y(y + k), base + 2);
        }
    }
    void solco_o(int x0, int x1, int y) {
        if (!fondo) return;
        p.linea(X(x0), Y(y), X(x1), Y(y), base), p.linea(X(x0) + 1, Y(y) + 1, X(x1) + 1, Y(y) + 1, base + 4);
    }
    // Una maniglia da tirare: il pomello a T rosso e il gambo. Tirata, viene in fuori
    void maniglia(int cx, int y, bool tirata) {
        const int x = X(cx), yy = Y(y) - (tirata ? 4 : 0);
        if (fondo) {
            p.riempi(x - 4, Y(y) + 12, 10, 6, base);
            p.riempi(x - 5, Y(y) + 11, 10, 6, NERI + 1);
            p.smusso(x - 5, Y(y) + 11, 10, 6, base + 5, NERI);
            return;
        }
        p.riempi(x - 2, yy + 5, 4, tirata ? 12 : 8, NERI + 4);
        p.linea(x - 2, yy + 5, x - 2, yy + (tirata ? 16 : 12), NERI + 6);
        p.linea(x + 1, yy + 5, x + 1, yy + (tirata ? 16 : 12), NERI + 2);
        p.riempi(x - 10, yy, 20, 6, ROSSI + 2);
        p.linea(x - 9, yy - 1, x + 8, yy - 1, ROSSI + 3), p.linea(x - 10, yy, x + 9, yy, ROSSI + 3);
        p.linea(x - 10, yy + 5, x + 9, yy + 5, ROSSI + 1), p.linea(x - 9, yy + 6, x + 8, yy + 6, ROSSI);
        p.linea(x + 9, yy + 1, x + 9, yy + 5, ROSSI + 1);
    }
};

std::string intera(int n) { return std::to_string(n); }

// F7, a sinistra: i comandi delle armi e del carrello. Che cosa resta nelle baie si legge sulla pianta della colonna ARMI E SAU, qui sopra: qui si comanda
void pannello_armi(Quadro& q, const StrumentiVolo& s) {
    q.lamiera();
    q.gruppo(6, 11, 210, 131, "ARMI");
    const Riga r = riga(52, true, 3);
    q.leva_protetta(42, r, s.armamento_inserito, "ARMAMENTO", "INSERITO");
    q.selettore(106, r, R_SELETTORE_GRANDE, {"B1", "B2", "L", "CAN"}, s.posizioni ? s.posizione("staz") : stazione_selettore(s.arma_scelta), "STAZIONE");
    q.selettore(172, r, R_SELETTORE_GRANDE, {"AUT", "APR", "CHI"}, s.baie_modo, "BAIE", -60, 60);
    q.solco_o(14, 206, 83);
    // lo sportello del cannone: tre posizioni in riga, con la spia su quella di adesso
    static constexpr std::string_view SPORTELLO[3] = {"CHIUSO", "AUT", "APERTO"};
    static constexpr int SPORTELLO_X[3] = {79, 128, 162};
    q.scritta(14, 91, "SPORTELLO");
    for (int i = 0; i < 3; ++i) q.lampada(SPORTELLO_X[i], 94, s.sportello_modo == 2 ? ROSSO : VERDE, s.sportello_modo == i, SPORTELLO[i]);
    // l'arma scelta e quante ne restano per stazione; la stazione con la baia aperta è segnata
    static constexpr std::string_view NOMI[4] = {"B1", "B2", "L1", "L2"};
    std::string rimaste;
    for (int i = 0; i < 4; ++i) {
        const bool aperta = i < 2 && s.baie_aperte[i];
        rimaste += std::string(NOMI[i]) + (aperta ? "*" : " ") + std::to_string(s.armi_rimaste[i]) + (i < 3 ? "  " : "");
    }
    q.schermo({14, 105, 194, 13}, s.arma_nome.empty() ? "STAZIONE VUOTA" : s.arma_nome, AMBRA + 7);
    q.schermo({14, 123, 194, 13}, rimaste);

    q.gruppo(222, 11, 92, 131, "CARRELLO");
    // la leva del carrello, col pomello a ruota: corre in una feritoia, su in alto e giù in basso
    const int lx = q.X(244), alto = q.Y(26), basso = q.Y(66);
    if (q.fondo) {
        incavo(q.t, {lx - 2, alto - 2, 5, basso - alto + 5}, SUKHOI);
        for (const int y : {alto, basso}) q.p.linea(lx + 6, y, lx + 9, y, CREMA);
    } else {
        const int ly = s.carrello_giu ? basso : alto;
        q.p.disco(lx + 1, ly + 2, 8, SUKHOI);
        q.p.disco(lx, ly, 8, NERI + 1);
        for (int g = 0; g < 360; g += 6) {
            const double a = rad(g), l = -std::sin(a) * 0.62 + std::cos(a) * 0.78;
            q.p.punto(lx + arr(std::sin(a) * 8.0), ly - arr(std::cos(a) * 8.0), l > 0.4 ? NERI + 4 : l > -0.3 ? NERI + 2 : NERI);
            q.p.punto(lx + arr(std::sin(a) * 7.0), ly - arr(std::cos(a) * 7.0), g % 24 < 12 ? NERI + 3 : NERI + 1);   // il battistrada
        }
        q.p.disco(lx, ly, 4, ROSSI + 2);
        q.p.punto(lx - 2, ly - 2, ROSSI + 3), q.p.punto(lx - 1, ly - 2, ROSSI + 3), q.p.punto(lx - 2, ly - 1, ROSSI + 3);
        q.p.punto(lx + 2, ly + 2, ROSSI), q.p.punto(lx + 1, ly + 3, ROSSI), q.p.punto(lx + 3, ly + 1, ROSSI);
        q.p.disco(lx, ly, 1, NERI + 1);
    }
    q.scritta(256, 23, "SU"), q.scritta(256, 63, "GIÙ");
    // una lampada verde e una rossa per gamba, messe come le gambe: l'anteriore davanti
    static constexpr int GAMBA_X[3] = {291, 280, 302}, GAMBA_Y[3] = {28, 48, 48};
    for (std::size_t i = 0; i < 3; ++i) {
        q.lampada(GAMBA_X[i], GAMBA_Y[i], VERDE, s.gamba_verde[i], "");
        q.lampada(GAMBA_X[i], GAMBA_Y[i] + 10, ROSSO, s.gamba_rossa[i], "");
    }
    q.solco_o(230, 306, 83);
    q.maniglia(246, 96, s.posizione("parac") != 0);
    q.didascalia(246, 122, "PARAC.");
    if (q.fondo) {
        // le strisce gialle e nere attorno al getto d'emergenza
        const Rettangolo g{q.X(274), q.Y(92), 34, 26};
        q.t.rettangolo_pieno(g.x, g.y, g.w, g.h, u8(NERI + 1));
        for (int y = 0; y < g.h; ++y)
            for (int x = 0; x < g.w; ++x)
                if ((x + y) % 8 < 4) q.t.pixel(g.x + x, g.y + y, u8(y == 0 || x == 0 ? spia(GIALLO, ALONE) : spia(GIALLO, ACCESO)));
        q.p.cornice(g.x - 1, g.y - 1, g.w + 2, g.h + 2, NERI);
    }
    if (!q.fondo) {
        const int gx = q.X(280), gy = q.Y(97);
        q.p.cornice(gx - 1, gy - 1, 24, 18, NERI);
        q.p.smusso(gx, gy, 22, 16, ROSSI + 3, ROSSI, ROSSI + 2);
        q.p.disco(gx + 11, gy + 8, 5, ROSSI + 1);
        q.p.cerchio(gx + 11, gy + 8, 5, ROSSI);
        q.p.linea(gx + 8, gy + 4, gx + 11, gy + 3, ROSSI + 3);
    }
    q.didascalia(291, 122, "GETTO");
}

// F7, in mezzo: il sinottico del carburante, coi serbatoi sulla pianta, le pompe e i due motori; e l'antincendio. Giri, gas, idraulica e olio si leggono nella
// colonna MOTORI, qui sopra. I serbatoi stanno in fila sull'asse come li numera la sequenza (dossier 09 §5.3), le ali fuori: la forma delle celle è una STIMA di
// disegno. Le capacità sono quelle di SistemiAereo
namespace sf {
constexpr Rettangolo LASTRA{14, 20, 154, 96};
constexpr int PIANTA_X = 18, PIANTA_Y = 21;
struct Cella {
    int x, y, w, h;
    double capacita;
};
// T0…T3, e le ali in due metà uguali
constexpr std::array<Cella, 6> CELLE{{{48, 61, 13, 14, 800.0}, {67, 57, 20, 22, 2300.0}, {93, 57, 20, 22, 2400.0}, {119, 57, 17, 22, 2000.0}, {106, 28, 30, 13, 900.0}, {106, 95, 30, 13, 900.0}}};
}  // namespace sf
void pannello_motori(Quadro& q, const StrumentiVolo& s) {
    using namespace sf;
    Pennello& p = q.p;
    q.lamiera();
    q.gruppo(6, 11, 220, 131, "CARBURANTE");
    // la lastra nera avvitata con la pianta incisa
    const Rettangolo l{q.X(LASTRA.x), q.Y(LASTRA.y), LASTRA.w, LASTRA.h};
    if (q.fondo) {
        incavo(q.t, l, SUKHOI);
        for (int y = 0; y < SINOTTICO_H; ++y)
            for (int x = 0; x < SINOTTICO_W; ++x) {
                const char c = SAGOMA_SINOTTICO[y][static_cast<std::size_t>(x)];
                if (c == '.') continue;
                const int k = c - '0', X = q.X(PIANTA_X + x), Y = q.Y(PIANTA_Y + y);
                q.t.pixel(X, Y, u8(k == 5 ? SUKHOI + 4 : k >= 3 ? (retino(X, Y, k == 4 ? 0.8 : 0.35) ? SUKHOI + 1 : static_cast<int>(SUKHOI)) : retino(X, Y, 0.35) ? NERI + 1 : static_cast<int>(SUKHOI)));
            }
        // le tubazioni: dalle celle al collettore, e dal collettore ai due motori
        const auto tubo = [&](int x0, int y0, int x1, int y1) {
            p.linea(q.X(x0), q.Y(y0), q.X(x1), q.Y(y1), AMBRA + 3);
            if (y0 == y1) p.linea(q.X(x0), q.Y(y0) + 1, q.X(x1), q.Y(y1) + 1, AMBRA + 1);
            else p.linea(q.X(x0) + 1, q.Y(y0), q.X(x1) + 1, q.Y(y1), AMBRA + 1);
        };
        for (std::size_t i = 0; i < 4; ++i) tubo(CELLE[i].x + CELLE[i].w / 2, CELLE[i].y + CELLE[i].h + 1, CELLE[i].x + CELLE[i].w / 2, 83);
        tubo(54, 83, 141, 83), tubo(141, 61, 141, 83), tubo(141, 61, 146, 61), tubo(141, 75, 146, 75);
        tubo(120, 41, 120, 52), tubo(116, 52, 120, 52), tubo(116, 52, 116, 83), tubo(120, 83, 120, 94);
        for (const Cella& c : CELLE) {
            p.riempi(q.X(c.x), q.Y(c.y), c.w, c.h, NERI);
            p.cornice(q.X(c.x) - 1, q.Y(c.y) - 1, c.w + 2, c.h + 2, NERI + 5);
        }
        // i motori: due cerchi con la croce delle pale
        for (const int y : {61, 75}) {
            p.disco(q.X(151), q.Y(y), 5, NERI + 1);
            p.cerchio(q.X(151), q.Y(y), 5, NERI + 5);
            for (int g = 20; g < 360; g += 45) p.punto(q.X(151) + arr(std::sin(rad(g)) * 3.0), q.Y(y) - arr(std::cos(rad(g)) * 3.0), NERI + 4);
        }
        riflesso(q.t, l, 0.12);
    } else {
        const int io = p.registra(Genere::comando, l, "display");
        double somma = 0.0;
        for (const double kg : s.serbatoi_kg) somma += kg;
        for (std::size_t i = 0; i < CELLE.size(); ++i) {
            const Cella& c = CELLE[i];
            const double kg = somma > 0.0 ? (i < 4 ? s.serbatoi_kg[i] : s.serbatoi_kg[4] / 2.0) : c.capacita * s.carburante_kg / 9300.0;
            const int x = q.X(c.x), y = q.Y(c.y), pieno = arr(c.h * std::clamp(kg / c.capacita, 0.0, 1.0));
            if (pieno > 0) {
                p.riempi(x, y + c.h - pieno, c.w, pieno, AMBRA + 4);
                p.linea(x, y + c.h - pieno, x, y + c.h - 1, AMBRA + 5);
                p.linea(x + c.w - 1, y + c.h - pieno, x + c.w - 1, y + c.h - 1, AMBRA + 2);
                p.linea(x, y + c.h - pieno, x + c.w - 1, y + c.h - pieno, AMBRA + 7);
            }
            // la pompa della cella, sul suo tubo: verde se gira. Le ali scendono da sole
            if (i < 4) {
                const int px = x + c.w / 2;
                p.disco(px, q.Y(87), 3, NERI);
                p.disco(px, q.Y(87), 2, s.pompa_spenta[i] ? spia(ROSSO, ACCESO) : spia(VERDE, ACCESO));
                p.punto(px - 1, q.Y(86), s.pompa_spenta[i] ? spia(ROSSO, ALONE) : spia(VERDE, ALONE));
            }
        }
        for (std::size_t i = 0; i < 2; ++i) p.disco(q.X(151), q.Y(i == 0 ? 61 : 75), 1, s.motore_fermo[i] ? spia(ROSSO, ACCESO) : spia(VERDE, ACCESO));
        // i nomi, sopra le celle, in chiaro sulla lastra
        static constexpr std::string_view NOMI[4] = {"T0", "T1", "T2", "T3"};
        for (std::size_t i = 0; i < 4; ++i) p.scrivi(p.f.b7, q.X(CELLE[i].x + CELLE[i].w / 2) + 1, q.Y(CELLE[i].y) - 10, NOMI[i], NERI + 6, Allinea::centro, NERI, Genere::lettura, io);
        p.scrivi(p.f.b7, q.X(100), q.Y(31), "ALI", NERI + 6, Allinea::destra, NERI, Genere::lettura, io);
        p.scrivi(p.f.b7, q.X(100), q.Y(98), "ALI", NERI + 6, Allinea::destra, NERI, Genere::lettura, io);
    }
    q.schermo({14, 122, 98, 13}, "TOTALE " + intero(s.carburante_kg) + " KG");
    // 0.90.1: la spia «СЦЕПКА» e i kg passati dalla sonda, accanto al totale (PROPOSTA DI GIOCO)
    if (s.travaso_kg > 0.0 && s.sczepka_mostra) q.scritta(118, 125, "TRAVASO +" + intero(s.travaso_kg) + " KG");
    const bool seq = s.posizione("seq_aut") != 0;
    q.leva(197, riga(52), seq, "SEQUENZA", seq ? "AUT" : "MAN");
    q.lampada_sotto(197, {84, 84, 91}, VERDE, s.baricentro_ok, "BARIC.");
    if (s.sczepka_mostra) q.lampada_sotto(197, {106, 106, 113}, GIALLO, s.sczepka, "СЦЕПКА");

    q.gruppo(232, 11, 82, 131, "ANTINCENDIO");
    // due tasti quadrati sotto un vetrino: la lampada del fuoco è il tasto stesso, e premuto scarica l'estintore di quel motore
    for (int i = 0; i < 2; ++i) {
        const int x = q.X(251), y = q.Y(22 + i * 60);
        if (q.fondo) {
            p.riempi(x - 3, y - 3, 50, 42, NERI + 1);
            for (int yy = 0; yy < 42; ++yy)
                for (int xx = 0; xx < 50; ++xx)
                    if ((xx + yy) % 8 < 4) p.punto(x - 3 + xx, y - 3 + yy, spia(GIALLO, 1));
            p.smusso(x - 3, y - 3, 50, 42, SUKHOI + 5, NERI);
            continue;
        }
        const bool f = s.fuoco_motore[i];
        p.cornice(x + 1, y + 1, 42, 34, NERI);
        p.riempi(x + 2, y + 2, 40, 32, f ? spia(ROSSO, ACCESO) : ROSSI + 1);
        p.linea(x + 2, y + 2, x + 41, y + 2, f ? spia(ROSSO, ALONE) : ROSSI + 3), p.linea(x + 2, y + 2, x + 2, y + 33, f ? spia(ROSSO, ALONE) : ROSSI + 3);
        p.linea(x + 3, y + 33, x + 41, y + 33, ROSSI), p.linea(x + 41, y + 3, x + 41, y + 33, ROSSI);
        const int io = p.registra(Genere::comando, {x + 2, y + 2, 40, 32}, "pulsante");
        p.scrivi(p.f.b7, x + 22, y + 9, "FUOCO", f ? NERI : CREMA, Allinea::centro, -1, Genere::lettura, io);
        p.scrivi(p.f.b10, x + 22, y + 19, i == 0 ? "1" : "2", f ? NERI : CREMA, Allinea::centro, -1, Genere::lettura, io);
    }
}

// F7, a destra: gli strumenti di riserva, sul turchese dei pannelli vecchi
void pannello_riserva(Quadro& q, const StrumentiVolo& s) {
    q.lamiera();
    q.gruppo(6, 11, 308, 131, "RISERVA");
    if (q.fondo) ghiera(q.p, q.t, q.X(64), q.Y(76), 47);
    else kpp(q.p, q.X(64), q.Y(76), 41, s.kpp_becc_deg, s.kpp_rollio_deg);
    q.strumento(152, 52, 24, s.velocita_kmh, 0, 1600, -135, 135, 400, 100, {{0, "0"}, {400, "4"}, {800, "8"}, {1200, "12"}, {1600, "16"}});
    const double h = std::max(0.0, s.quota_m);
    q.strumento(214, 52, 24, std::fmod(h, 1000.0), 0, 1000, 0, 360, 100, 50, {{0, "0"}, {200, "2"}, {400, "4"}, {600, "6"}, {800, "8"}}, std::fmod(h, 10000.0) / 10000.0);
    q.didascalia(152, 86, "V KM/H");
    q.didascalia(214, 86, "H M");
    // l'orologio di bordo, col piccolo quadrante del cronometro
    const int ox = q.X(276), oy = q.Y(52);
    if (q.fondo) {
        ghiera(q.p, q.t, ox, oy, 24);
        tacche(q.p, ox, oy, 24, 0, 12, 0, 360, 3, 1);
        riflesso(q.t, {ox - 24, oy - 24, 49, 49}, 0.19, ox, oy, 23);
    } else {
        q.p.cerchio(ox, oy + 11, 6, NERI + 4);
        ++q.p.interne;
        q.p.scrivi(q.p.f.b7, ox, oy - 17, "12", NERI + 7, Allinea::centro);
        --q.p.interne;
        lancetta(q.p, ox, oy, 12.0, std::fmod(s.ore, 12.0) * 30 + s.minuti * 0.5, NERI + 7, NERI + 1);
        lancetta(q.p, ox, oy, 20.0, s.minuti * 6, NERI + 7, NERI + 1);
        mozzo(q.p, ox, oy);
    }
    q.didascalia(276, 86, "OROLOGIO");
    // la bussola magnetica nella sua scatola
    if (q.fondo) {
        const Rettangolo b{q.X(177), q.Y(98), 74, 29};
        q.p.riempi(b.x + 2, b.y + 3, b.w, b.h - 2, q.base);
        q.p.smusso(b.x, b.y, b.w, b.h, NERI + 4, NERI, NERI + 2);
        for (const int vx : {b.x + 2, b.x + b.w - 5})
            for (const int vy : {b.y + 2, b.y + b.h - 5}) q.p.vite(vx, vy, NERI + 4, NERI, NERI + 1);
    } else {
        bussola(q.p, q.X(184), q.Y(101), s.bussola_deg);
    }
    q.didascalia(214, 131, "BUSSOLA");
}

// --- la cloche e il pozzetto (F7) ---

// Un tubo o un'impugnatura, riga per riga: `centro` e `mezzo` danno l'asse e la mezza larghezza a ogni riga; quattro o più gradini della rampa, in luce a sinistra
template <class C, class M>
void tornito(Tela& t, int y0, int y1, const C& centro, const M& mezzo, int base, int scuro, int chiaro, int seme) {
    for (int y = y0; y < y1; ++y) {
        const double c = centro(y), m = mezzo(y);
        for (int x = static_cast<int>(std::ceil(c - m)); x <= static_cast<int>(std::floor(c + m)); ++x) {
            const double u = m > 0.5 ? (x - c) / m : 0.0;
            double g = chiaro - (chiaro - scuro) * (std::abs(u + 0.38) / 1.38) * 1.15;
            if (std::abs(u) > 0.93) g -= 0.8;
            if (const double q = grana(x, y, seme); q < 0.012) g += 0.8;
            else if (q > 0.988) g -= 0.8;
            const int k = static_cast<int>(std::floor(g));
            t.pixel(x, y, u8(base + std::clamp(k + (retino(x, y, g - k) ? 1 : 0), scuro, chiaro)));
        }
    }
}

namespace cl {   // relativi alla zona «cloche», 120 × 144
struct Tasto {
    int x, y, r;
    std::string_view testo;
    int colore;
    bool cappello;
};
constexpr std::array<Tasto, 7> TASTI{{{60, 62, 6, "GRILLETTO: CANNONE E SGANCIO", ROSSI + 2, false},
                                      {60, 38, 5, "AGGANCIO A DUE SCATTI", NERI + 5, false},
                                      {43, 24, 5, "CAPPELLO: CURSORE", NERI + 5, true},
                                      {77, 24, 5, "CAPPELLO: COMPENSATORE", NERI + 5, true},
                                      {80, 47, 4, "AUTOPILOTA FUORI", ROSSI + 3, false},
                                      {40, 47, 4, "RITORNO ALL'ORIZZONTE", ARANCIO, false},
                                      {60, 16, 4, "LASER", NERI + 6, false}}};
// le due targhe della legenda: il posto di ogni voce, relativo alla zona
constexpr int TARGA_W = 204, TARGA_S = -404, TARGA_D = 320, VOCE_Y = 30, VOCE_H = 20;
constexpr std::array<std::pair<int, int>, 7> VOCI{{{0, 3}, {0, 1}, {0, 0}, {1, 0}, {1, 2}, {0, 2}, {1, 1}}};   // targa e riga
}  // namespace cl

// Il pozzetto sotto il pannello: il fondo buio, le ordinate, i cablaggi, la pedaliera con le cinghie, la base della cloche. Struttura, niente da leggere
void fondo_pozzetto(Pennello& p, Tela& t, const Rettangolo& zc) {
    const int W = t.larghezza(), H = t.altezza();
    // la paratia, buia sotto il pannello, e il pavimento che prende la luce verso il pilota
    constexpr int PIEGA = 84;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const double lato = std::abs(x - W / 2.0) / (W / 2.0);
            double g = y < PIEGA ? 0.15 + 0.95 * std::min(1.0, y / 60.0) : 0.7 + 1.5 * (y - PIEGA) / (H - PIEGA);
            g -= 0.9 * lato * lato * lato;
            if (y < 10) g -= 0.8 * (1.0 - y / 10.0);
            if (const double q = grana(x, y, 131); q < 0.010) g += 1.0;
            else if (q > 0.990) g -= 1.0;
            const int k = static_cast<int>(std::floor(g)), c = k + (retino(x, y, g - k) ? 1 : 0);
            t.pixel(x, y, u8(c < 0 ? NERI + 1 : SUKHOI + std::min(c, 3)));
        }
    p.linea(0, PIEGA, W - 1, PIEGA, NERI), p.linea(0, PIEGA + 1, W - 1, PIEGA + 1, SUKHOI + 3);
    // le ordinate della paratia, coi fori d'alleggerimento, e le giunte del pavimento verso il punto di fuga
    for (int k = -4; k <= 4; ++k) {
        const int x = W / 2 + k * 112 + (k < 0 ? -1 : 0);
        if (k != 0) {
            p.riempi(x - 3, 0, 7, PIEGA, SUKHOI + 1);
            p.linea(x - 4, 0, x - 4, PIEGA - 1, SUKHOI + 3), p.linea(x + 4, 0, x + 4, PIEGA - 1, NERI);
            for (int y = 14; y < PIEGA - 6; y += 16) p.disco(x, y, 2, NERI), p.punto(x + 1, y + 2, SUKHOI + 3), p.punto(x, y + 2, SUKHOI + 3);
        }
        p.linea(W / 2 + k * 112, PIEGA + 1, W / 2 + k * 168, H - 1, NERI);
        p.linea(W / 2 + k * 112 + 1, PIEGA + 2, W / 2 + k * 168 + 1, H - 1, SUKHOI + 3);
    }
    // i cablaggi: due fasci appesi con le fascette
    const auto cavo = [&](int x0, int x1, int y0, double freccia, int c0, int seme) {
        for (int x = x0; x < x1; ++x) {
            const double u = std::fmod(x - x0, 112.0) / 112.0, y = y0 + freccia * 4.0 * u * (1.0 - u);
            for (int d = 0; d < 4; ++d) p.punto(x, arr(y) + d, d == 0 ? c0 + 3 : d == 1 ? c0 + 2 : d == 2 ? c0 + 1 : static_cast<int>(NERI));
            if (static_cast<int>(x - x0) % 112 < 4) p.riempi(x, arr(y) - 1, 1, 6, SUKHOI + (static_cast<int>(x - x0) % 112 == 0 ? 5 : 3));
            else if (grana(x / 3, y0, seme) < 0.06) p.punto(x, arr(y) + 1, c0 + 3);
        }
    };
    cavo(32, 368, 20, 9.0, NERI, 5), cavo(32, 368, 27, 11.0, ROSSI, 6);
    cavo(592, 928, 20, 9.0, NERI, 7), cavo(592, 928, 27, 11.0, NERI + 1, 8);
    // la pedaliera: i bracci, le pedane di lamiera coi battistrada e le cinghie
    for (const int cx : {W / 2 - 122, W / 2 + 122}) {
        for (const int d : {-26, 26}) tornito(t, 0, 40, [&](int) { return cx + d + 0.0; }, [](int) { return 3.0; }, SUKHOI, 0, 4, 21);
        const int x0 = cx - 44, y0 = 34, w = 88, h = 62;
        // l'ombra sul pavimento
        for (int y = y0 + 6; y < y0 + h + 12; ++y)
            for (int x = x0 + 5; x < x0 + w + 10; ++x)
                if (retino(x, y, 0.75)) t.pixel(x, y, u8(NERI + 1));
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const double g = 3.4 - 1.5 * y / h - 0.6 * x / w;
                const int k = static_cast<int>(g);
                t.pixel(x0 + x, y0 + y, u8(SUKHOI + k + (retino(x0 + x, y0 + y, g - k) ? 1 : 0)));
            }
        bordo_pannello(t, {x0, y0, w, h}, SUKHOI, 40 + cx % 7);
        for (int y = y0 + 8; y < y0 + h - 8; y += 7) {
            p.riempi(x0 + 8, y, w - 16, 3, NERI + 1);
            p.linea(x0 + 8, y, x0 + w - 9, y, NERI + 3), p.linea(x0 + 9, y + 3, x0 + w - 8, y + 3, SUKHOI + 4);
            for (int x = x0 + 10; x < x0 + w - 10; x += 4) p.punto(x, y + 1, NERI + 2);
        }
        // la cinghia che tiene lo stivale: pelle, con la cucitura e la fibbia
        for (int x = -6; x < w + 6; ++x) {
            const double u = (x - w / 2.0) / (w / 2.0 + 6.0);
            const int y = y0 + 20 - arr(9.0 * (1.0 - u * u));
            for (int d = 0; d < 9; ++d) p.punto(x0 + x, y + d, d == 0 ? NERI + 4 : d == 8 ? static_cast<int>(NERI) : d == 2 || d == 6 ? (x % 4 < 2 ? NERI + 4 : NERI + 1) : NERI + 2);
        }
        p.cornice(x0 + w / 2 + 17, y0 + 11, 13, 13, SUKHOI + 6), p.cornice(x0 + w / 2 + 18, y0 + 12, 11, 11, SUKHOI + 3);
        p.linea(x0 + w / 2 + 23, y0 + 12, x0 + w / 2 + 23, y0 + 22, SUKHOI + 5);
    }
    // le targhe della legenda: nere, avvitate alla paratia
    for (const int tx : {zc.x + cl::TARGA_S, zc.x + cl::TARGA_D}) {
        const Rettangolo r{tx, zc.y - 396 + 20, cl::TARGA_W, tx < zc.x ? 94 : 74};
        for (int y = r.y + 3; y < r.y + r.h + 5; ++y)
            for (int x = r.x + 3; x < r.x + r.w + 5; ++x)
                if (!(x < r.x + r.w && y < r.y + r.h) && retino(x, y, 0.8)) t.pixel(x, y, u8(NERI));
        p.riempi(r.x, r.y, r.w, r.h, NERI);
        p.smusso(r.x, r.y, r.w, r.h, NERI + 4, NERI);
        p.linea(r.x + 1, r.y + 1, r.x + r.w - 2, r.y + 1, NERI + 3);
        for (const int vx : {r.x + 3, r.x + r.w - 6})
            for (const int vy : {r.y + 3, r.y + r.h - 6}) p.vite(vx, vy, SUKHOI + 6, NERI, SUKHOI + 2);
    }
    // la cloche: la cuffia di gomma, il gambo, il poggiamano, l'impugnatura
    const int cx = zc.x + 60, y0 = zc.y - 396;
    for (int k = 0; k < 6; ++k) {
        const int y = y0 + 112 + k * 6, m = 20 + k * 5;
        tornito(t, y, y + 6, [&](int) { return cx + 0.0; }, [&](int yy) { return m + 3.0 - std::abs(yy - y - 2.5); }, NERI, 0, k < 2 ? 3 : 4, 23);
        p.linea(cx - m, y + 5, cx + m, y + 5, NERI);
    }
    tornito(t, y0 + 94, y0 + 116, [&](int) { return cx + 0.0; }, [](int) { return 9.0; }, SUKHOI, 0, 6, 24);
    // il profilo dell'impugnatura: larga in testa, stretta sotto il grilletto, e il poggiamano che sporge
    const auto mezzo = [&](int y) {
        const double d = y - y0;
        if (d < 12) return 14.0 + 17.0 * std::sqrt(std::max(0.0, 1.0 - (12.0 - d) * (12.0 - d) / 64.0));
        if (d < 46) return 31.0 - 1.0 * (d - 12) / 34.0;
        if (d < 62) return 30.0 - 12.0 * std::sin((d - 46) / 16.0 * PI / 2.0);
        if (d < 86) return 18.0 + 1.5 * std::sin((d - 62) / 24.0 * PI);
        return 18.0 + 10.0 * std::min(1.0, (d - 86) / 5.0);
    };
    for (int y = y0 + 8; y < y0 + 104; ++y)   // l'ombra sulla paratia
        for (int x = cx; x < cx + arr(mezzo(std::max(y - 5, y0 + 4))) + 7; ++x)
            if (retino(x, y, 0.8)) t.pixel(x, y, u8(NERI));
    tornito(t, y0 + 4, y0 + 97, [&](int) { return cx + 0.0; }, mezzo, NERI, 0, 4, 25);
    p.linea(cx - 13, y0 + 4, cx + 10, y0 + 4, NERI + 4);
    p.linea(cx - 27, y0 + 96, cx + 27, y0 + 96, NERI);
    // le zigrinature dove si stringono le dita
    for (int y = y0 + 72; y < y0 + 86; y += 3)
        for (int x = cx - 13; x <= cx + 13; x += 2) p.punto(x, y, x < cx - 2 ? NERI + 4 : NERI), p.punto(x + 1, y + 1, NERI);
}

// Il volo: i tasti e i loro numeri, e la legenda sulle targhe
void cloche(Pennello& p, const Rettangolo& z) {
    const Rettangolo targa[2] = {{z.x + cl::TARGA_S, z.y + 20, cl::TARGA_W, 94}, {z.x + cl::TARGA_D, z.y + 20, cl::TARGA_W, 74}};
    const int io[2] = {p.registra(Genere::comando, targa[0], "targa"), p.registra(Genere::comando, targa[1], "targa")};
    for (std::size_t i = 0; i < cl::TASTI.size(); ++i) {
        const cl::Tasto& k = cl::TASTI[i];
        const int x = z.x + k.x, y = z.y + k.y, chiaro = k.colore == ARANCIO ? spia(GIALLO, ALONE) : k.colore + 1, scuro = k.colore == ARANCIO ? spia(GIALLO, 1) : k.colore - 2;
        p.disco(x + 1, y + 2, k.r, NERI);
        if (k.cappello) {
            // un cappello a quattro vie: la croce zigrinata sulla sua base
            p.disco(x, y, k.r + 1, NERI + 1);
            p.cerchio(x, y, k.r + 1, NERI + 3);
            p.riempi(x - 4, y - 1, 9, 3, k.colore - 1), p.riempi(x - 1, y - 4, 3, 9, k.colore - 1);
            p.linea(x - 4, y - 1, x + 4, y - 1, k.colore + 1), p.linea(x - 1, y - 4, x + 1, y - 4, k.colore + 1);
            p.linea(x - 4, y + 1, x + 4, y + 1, k.colore - 3), p.punto(x + 1, y + 4, k.colore - 3), p.punto(x, y, k.colore - 3);
        } else {
            p.disco(x, y, k.r, k.colore);
            p.cerchio(x, y, k.r, NERI + 1);
            p.linea(x - k.r / 2, y - k.r + 1, x + k.r / 2 - 1, y - k.r + 1, chiaro), p.punto(x - k.r + 1, y - 1, chiaro);
            p.linea(x - k.r / 2 + 1, y + k.r - 1, x + k.r / 2, y + k.r - 1, scuro);
        }
        ++p.interne;
        p.scrivi(p.f.cifre5, x + k.r + 4, y - 2, intera(static_cast<int>(i) + 1), CREMA);
        --p.interne;
        const auto [quale, riga_n] = cl::VOCI[i];
        const Rettangolo& r = targa[quale];
        const int vy = z.y + cl::VOCE_Y + riga_n * cl::VOCE_H;
        p.disco(r.x + 14, vy + 3, 3, k.colore);
        p.punto(r.x + 13, vy + 1, chiaro), p.punto(r.x + 15, vy + 5, scuro);
        p.scrivi(p.f.b7, r.x + 23, vy, intera(static_cast<int>(i) + 1), NERI + 6, Allinea::sinistra, -1, Genere::lettura, io[quale]);
        p.scrivi(p.f.b7, r.x + 33, vy, k.testo, CREMA, Allinea::sinistra, -1, Genere::lettura, io[quale]);
    }
}

// --- le colonne della vista sensore (F6) ---
void lato_sensore(Quadro& q, bool sinistro) {
    using L = Cockpit::LatiSensore;
    q.lamiera();
    const auto voce = [&](const Rettangolo& r, std::string_view nome) {
        q.vetro(r);
        q.scritta(r.x, r.y - 11, nome);
    };
    if (sinistro) {
        q.gruppo(4, 10, 100, 148, "BRANDEGGIO");
        for (const Rettangolo& r : {L::PIANTA, L::AZIMUT, L::AZ, L::EL}) q.vetro(r);
        q.gruppo(4, 166, 100, 104, "IMMAGINE");
        voce(L::CANALE, "CANALE"), voce(L::CAMPO, "CAMPO"), voce(L::AVVISO, "CHE COSA MANCA");
        q.gruppo(4, 278, 100, 54, "TORRETTA");
        q.vetro(L::STATO), q.vetro(L::IDENTITA);
    } else {
        q.gruppo(4, 10, 100, 148, "LASER");
        q.vetro(L::LASER), q.vetro(L::CALORE);
        for (int k = 0; k <= 4; ++k) {
            const int y = L::CALORE.y + L::CALORE.h - 3 - k * (L::CALORE.h - 5) / 4;
            if (q.fondo) q.p.linea(q.X(40), q.Y(y), q.X(45), q.Y(y), CREMA);
            q.scritta(49, y - 3, intera(k * 10) + (k == 4 ? " S" : ""));
        }
        q.scritta(16, 146, "CALORE");
        q.gruppo(4, 166, 100, 74, "BERSAGLIO");
        voce(L::DISTANZA, "DISTANZA"), voce(L::IMPATTO, "ALL'IMPATTO");
        q.gruppo(4, 248, 100, 90, "ARMA");
        for (const Rettangolo& r : {L::ARMA, L::RIMASTE, L::BOMBE}) q.vetro(r);
    }
    q.griglia(16, sinistro ? 344 : 350, 76, sinistro ? 78 : 72);
}

// --- le console (F8 e F9) ---

// Il davanzale del tettuccio: il corrimano sotto il vetro, con la guarnizione, i rivetti e il gancio
constexpr int DAVANZALE_H = 16;
void fondo_davanzale(Pennello& p, Tela& t, int y0) {
    const int W = t.larghezza();
    for (int y = 0; y < DAVANZALE_H; ++y)
        for (int x = 0; x < W; ++x) {
            const double g = y < 2 ? -1.0 : y < 5 ? 4.2 - (y - 2) * 0.4 : 3.2 - (y - 5) * 0.32;
            const int k = static_cast<int>(std::max(g, 0.0));
            int c = SUKHOI + k + (retino(x, y0 + y, g - k) ? 1 : 0);
            if (y < 2) c = y == 0 ? NERI : NERI + 2;
            else if (const double q = grana(x, y, 141); q < 0.014) ++c;
            else if (q > 0.986) --c;
            t.pixel(x, y0 + y, u8(y < 2 ? c : std::max(c, static_cast<int>(SUKHOI))));
        }
    for (int x = 0; x < W; ++x)
        if (grana(x / 5, 7, 142) < 0.8) t.pixel(x, y0 + 3, u8(SUKHOI + 6));
    p.linea(0, y0 + DAVANZALE_H - 2, W - 1, y0 + DAVANZALE_H - 2, SUKHOI), p.linea(0, y0 + DAVANZALE_H - 1, W - 1, y0 + DAVANZALE_H - 1, NERI);
    for (int x = 14; x < W; x += 28) p.punto(x, y0 + 9, SUKHOI + 6), p.punto(x + 1, y0 + 9, SUKHOI + 4), p.punto(x, y0 + 10, SUKHOI + 4), p.punto(x + 1, y0 + 10, SUKHOI), p.punto(x + 2, y0 + 11, SUKHOI);
}

// La console sotto il davanzale. Due superfici: la spalla inclinata in alto, che guarda il pilota e prende luce, e il piano; fra le due uno spigolo. I pannelli
// sono infilati nelle rotaie, coi fermi a quarto di giro, e fanno ombra; in alto la parete coi cablaggi, in fondo il labbro arrotondato
void fondo_console(Pennello& p, Tela& t, const std::vector<Rettangolo>& pannelli, int y0, int spigolo, const std::vector<std::pair<int, int>>& rotaie) {
    const int W = t.larghezza(), H = t.altezza();
    constexpr int PARETE = 12, LABBRO = 8;
    for (int y = y0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const double lato = std::abs(x - W / 2.0) / (W / 2.0);
            double g;
            if (y < y0 + PARETE) g = 0.25;
            else if (y < spigolo) g = 2.7 - 0.9 * (y - y0 - PARETE) / (spigolo - y0 - PARETE);
            else if (y < H - LABBRO) g = 1.9 - 0.9 * (y - spigolo) / (H - LABBRO - spigolo);
            else g = 2.6 - (y - H + LABBRO) * 0.42;
            g -= 0.8 * lato * lato * lato;
            if (const double q = grana(x, y, 151); q < 0.012) g += 1.0;
            else if (q > 0.988) g -= 1.0;
            const int k = static_cast<int>(std::floor(g)), c = k + (retino(x, y, g - k) ? 1 : 0);
            t.pixel(x, y, u8(c < 0 ? NERI + 1 : SUKHOI + std::min(c, 4)));
        }
    // i cablaggi lungo la parete, con le fascette
    static constexpr int CAVI[3] = {NERI, NERI + 1, ROSSI};
    for (int k = 0; k < 3; ++k)
        for (int x = 0; x < W; ++x) {
            const int y = y0 + 1 + k * 3 + (k == 1 && x % 88 > 60 && x % 88 < 112 - 40 ? 1 : 0);
            p.punto(x, y, CAVI[k] + 3 - (k == 1 ? 1 : 0)), p.punto(x, y + 1, CAVI[k] + 1), p.punto(x, y + 2, NERI);
        }
    for (int x = 40; x < W; x += 88) {
        p.riempi(x, y0, 6, PARETE - 1, SUKHOI + 3);
        p.linea(x, y0, x, y0 + PARETE - 2, SUKHOI + 5), p.linea(x + 5, y0, x + 5, y0 + PARETE - 2, SUKHOI);
        p.punto(x + 2, y0 + 5, SUKHOI + 6), p.punto(x + 3, y0 + 6, NERI);
    }
    p.linea(0, y0 + PARETE - 1, W - 1, y0 + PARETE - 1, NERI), p.linea(0, y0 + PARETE, W - 1, y0 + PARETE, SUKHOI + 5);
    // lo spigolo fra la spalla e il piano, consumato dalla manica
    for (int x = 0; x < W; ++x) {
        const double q = grana(x / 3, 9, 153);
        t.pixel(x, spigolo - 1, u8(SUKHOI + 1)), t.pixel(x, spigolo, u8(SUKHOI + (q < 0.22 ? 6 : 5))), t.pixel(x, spigolo + 1, u8(SUKHOI + 3)), t.pixel(x, spigolo + 2, u8(SUKHOI + 1));
    }
    p.linea(0, H - LABBRO, W - 1, H - LABBRO, SUKHOI + 5);
    // le rotaie: un canale con le sedi dei fermi ogni 20 punti
    for (const auto& [x, w] : rotaie) {
        for (int y = y0 + PARETE + 2; y < H - LABBRO - 1; ++y)
            for (int k = 0; k < w; ++k) t.pixel(x + k, y, u8(k == 0 ? NERI : k == w - 1 ? SUKHOI + 4 : k == 1 ? NERI + 1 : k == w - 2 ? SUKHOI + 3 : SUKHOI + (retino(x + k, y, 0.4) ? 1 : 0)));
        for (int y = y0 + PARETE + 10; y < H - LABBRO - 8; y += 20) {
            const int cx = x + w / 2;
            p.disco(cx, y, 2, NERI);
            p.punto(cx + 1, y + 2, SUKHOI + 5), p.punto(cx + 2, y + 1, SUKHOI + 5), p.punto(cx, y + 2, SUKHOI + 4);
        }
        // lo spigolo passa anche sulla rotaia
        p.linea(x, spigolo, x + w - 1, spigolo, SUKHOI + 4);
    }
    // l'ombra dei pannelli, che stanno in rilievo
    for (const Rettangolo& r : pannelli)
        for (int y = r.y + 3; y < std::min(r.y + r.h + 5, H); ++y)
            for (int x = r.x + 3; x < std::min(r.x + r.w + 5, W); ++x) {
                if (x < r.x + r.w && y < r.y + r.h) continue;
                const int d = std::max(x - r.x - r.w, y - r.y - r.h), c = t.at(x, y);
                if (c >= SUKHOI && c < SUKHOI + 8 && retino(x, y, d < 2 ? 1.0 : d < 4 ? 0.6 : 0.3)) t.pixel(x, y, u8(std::max(c - 2, static_cast<int>(SUKHOI))));
            }
}

namespace mn {   // le manette, relative alla zona: 288 × 364
constexpr int GUIDA_X[2] = {92, 164}, GUIDA_SU = 34, GUIDA_GIU = 288;
constexpr int PC_Y = 40, MINIMO_Y = 212, CORSA = 124, IMPUGNATURA_W = 56, IMPUGNATURA_H = 62;   // la sommità col postbruciatore e al minimo; quanto scorre
constexpr int TASTO = 14, FERMO_Y = 76;
constexpr int SCALA_X = 40, FLAP_X = 232, FLAP_Y = 44, FLAP_PASSO = 26;
constexpr int LEGENDA_Y = 308, LEGENDA_H = 15, LEGENDA_X[2] = {16, 148}, LEGENDA_W = 126;
struct Tasto {
    int x, dy, manetta;
    std::string_view testo;
};
constexpr std::array<Tasto, 6> TASTI{{{GUIDA_X[0] - 14, 14, 0, "RADAR EMISSIONE"}, {GUIDA_X[0] + 14, 14, 0, "AEROFRENO"}, {GUIDA_X[0] - 14, 40, 0, "BENGALA"},
                                      {GUIDA_X[0] + 14, 40, 0, "CHAFF"}, {GUIDA_X[1] - 14, 14, 1, "RADIO"}, {GUIDA_X[1] + 14, 14, 1, "CAMPO TORRETTA"}}};
// la riga di una tacca della scala: il mezzo dell'impugnatura quando la manetta è lì
constexpr int tacca(double manetta) { return MINIMO_Y - static_cast<int>(CORSA * manetta) + IMPUGNATURA_H / 2; }
}  // namespace mn

void manette(Quadro& q, const StrumentiVolo& s) {
    using namespace mn;
    Pennello& p = q.p;
    q.lamiera();
    q.gruppo(6, 12, 200, 284, "MANETTE");
    if (q.fondo) {
        for (const int gx : GUIDA_X) {
            incavo(q.t, {q.X(gx) - 4, q.Y(GUIDA_SU), 9, GUIDA_GIU - GUIDA_SU}, SUKHOI);
            // il soffietto dentro la feritoia
            for (int y = GUIDA_SU + 1; y < GUIDA_GIU - 1; y += 4) p.linea(q.X(gx) - 3, q.Y(y), q.X(gx) + 3, q.Y(y), NERI + 2), p.linea(q.X(gx) - 3, q.Y(y) + 1, q.X(gx) + 1, q.Y(y) + 1, NERI + 1);
        }
        for (int k = 0; k <= 10; ++k) {
            const int y = q.Y(tacca(k / 10.0)), w = k % 5 == 0 ? 10 : 6;
            p.linea(q.X(56) - w, y, q.X(56), y, CREMA);
            p.linea(q.X(128) - w / 2, y, q.X(128) + w / 2, y, CREMA);
        }
        const int pc = q.Y(PC_Y + IMPUGNATURA_H / 2 - 9);
        p.linea(q.X(46), pc, q.X(56), pc, CREMA);
    }
    q.scritta(SCALA_X, PC_Y + IMPUGNATURA_H / 2 - 12, "PC", Allinea::destra);
    q.scritta(SCALA_X, tacca(1.0) - 3, "MAX", Allinea::destra);
    q.scritta(SCALA_X, tacca(0.0) - 3, "MIN", Allinea::destra);
    q.scritta(SCALA_X, tacca(0.0) + 25, "ARR", Allinea::destra);
    if (q.fondo) p.linea(q.X(46), q.Y(tacca(0.0) + 28), q.X(56), q.Y(tacca(0.0) + 28), CREMA);
    // il fermo del postbruciatore: una barra rossa davanti alle guide
    if (q.fondo) {
        p.riempi(q.X(60), q.Y(FERMO_Y) + 2, 138, 6, SUKHOI);
        p.riempi(q.X(58), q.Y(FERMO_Y), 138, 6, ROSSI + 2);
        p.linea(q.X(58), q.Y(FERMO_Y), q.X(195), q.Y(FERMO_Y), ROSSI + 3), p.linea(q.X(58), q.Y(FERMO_Y) + 5, q.X(195), q.Y(FERMO_Y) + 5, ROSSI);
        for (const int vx : {61, 126, 190}) p.vite(q.X(vx), q.Y(FERMO_Y) + 1, SUKHOI + 6, NERI, ROSSI);
    }
    q.scritta(48, FERMO_Y, "FERMO", Allinea::destra);
    // i flap: la leva a paletta sulle sue quattro tacche; la barretta sotto dice dove sono davvero
    q.gruppo(212, 12, 70, 132, "FLAP");
    static constexpr std::string_view TACCHE[4] = {"SU", "10°", "20°", "30°"};
    if (q.fondo) {
        incavo(q.t, {q.X(FLAP_X) - 2, q.Y(FLAP_Y) - 8, 5, 3 * FLAP_PASSO + 17}, SUKHOI);
        for (int i = 0; i < 4; ++i) p.linea(q.X(FLAP_X) + 6, q.Y(FLAP_Y + i * FLAP_PASSO), q.X(FLAP_X) + 13, q.Y(FLAP_Y + i * FLAP_PASSO), CREMA);
    } else {
        for (int i = 0; i < 4; ++i) prizrak::scritta(p, q.X(FLAP_X) + 21, q.Y(FLAP_Y + i * FLAP_PASSO) - 3, TACCHE[i], Allinea::sinistra);
        const int y = q.Y(FLAP_Y + std::clamp(s.flap_tacca, 0, 3) * FLAP_PASSO), x = q.X(FLAP_X);
        p.riempi(x - 9, y - 3, 21, 9, NERI);
        p.smusso(x - 11, y - 5, 22, 9, NERI + 6, NERI + 1, NERI + 4);
        p.linea(x - 9, y - 1, x + 8, y - 1, NERI + 3), p.linea(x - 9, y + 1, x + 8, y + 1, NERI + 5);
    }
    if (q.fondo) incavo(q.t, {q.X(222), q.Y(136), 50, 3}, SUKHOI);
    else p.riempi(q.X(222), q.Y(136), static_cast<int>(50.0 * std::clamp(s.flap_gradi / 30.0, 0.0, 1.0)), 3, HUD + 6);
    p.fuori_gruppo();
    q.lampada_sotto(247, {164, 164, 172}, GIALLO, s.aerofreno_aperto, "AEROFRENO");
    q.gruppo(212, 194, 70, 102, "CARRELLO");
    q.maniglia(247, 218, s.posizione("carr_em") != 0);
    q.didascalia(247, 248, "EMERGENZA");
    if (q.fondo) {
        // la targa a strisce attorno alla maniglia
        for (int y = 0; y < 22; ++y)
            for (int x = 0; x < 56; ++x)
                if ((x < 6 || x >= 50) && (x + y) % 8 < 4) p.punto(q.X(219) + x, q.Y(212) + y, spia(GIALLO, 1));
    }
    // la legenda dei sei tasti
    p.fuori_gruppo();
    if (!q.fondo) {
        for (std::size_t i = 0; i < TASTI.size(); ++i)
            prizrak::scritta(p, q.X(LEGENDA_X[i / 3]), q.Y(LEGENDA_Y + static_cast<int>(i % 3) * LEGENDA_H), intera(static_cast<int>(i) + 1) + "  " + std::string(TASTI[i].testo), Allinea::sinistra);
        // le impugnature: gomma nera tornita, con la spalla in luce, sul braccio che esce dalla guida
        for (int i = 0; i < 2; ++i) {
            const int cx = q.X(GUIDA_X[i]), y = q.Y(s.postbruciatore[i] ? PC_Y : MINIMO_Y - arr(CORSA * std::clamp(s.manetta[i], 0.0, 1.0)));
            const int x0 = cx - IMPUGNATURA_W / 2;
            for (int yy = y + 6; yy < y + IMPUGNATURA_H + 6; ++yy)
                for (int xx = x0 + 6; xx < x0 + IMPUGNATURA_W + 6; ++xx)
                    if ((xx >= x0 + IMPUGNATURA_W || yy >= y + IMPUGNATURA_H) && retino(xx, yy, 0.75)) p.punto(xx, yy, NERI);
            tornito(q.t, y, y + IMPUGNATURA_H, [&](int) { return x0 + (IMPUGNATURA_W - 1) / 2.0; },
                    [&](int yy) { const int d = std::min(yy - y, y + IMPUGNATURA_H - 1 - yy); return (IMPUGNATURA_W - 1) / 2.0 - (d < 5 ? (5 - d) * (5 - d) / 5.0 : 0.0); }, NERI, 1, 4, 27 + i);
            p.linea(x0 + 6, y, x0 + IMPUGNATURA_W - 9, y, NERI + 4);
            p.linea(x0 + 6, y + IMPUGNATURA_H - 1, x0 + IMPUGNATURA_W - 7, y + IMPUGNATURA_H - 1, NERI);
            // le coste antiscivolo in fondo, e il numero del motore
            for (int k = 0; k < 3; ++k) p.linea(x0 + 5, y + 53 + k * 3, x0 + IMPUGNATURA_W - 6, y + 53 + k * 3, NERI), p.linea(x0 + 5, y + 54 + k * 3, x0 + IMPUGNATURA_W - 7, y + 54 + k * 3, NERI + 3);
        }
        ++p.interne;   // i numeri stanno sulle impugnature, e si muovono con loro
        for (std::size_t i = 0; i < TASTI.size(); ++i) {
            const Tasto& k = TASTI[i];
            const int cx = q.X(k.x), cy = q.Y(s.postbruciatore[k.manetta] ? PC_Y : MINIMO_Y - arr(CORSA * std::clamp(s.manetta[k.manetta], 0.0, 1.0))) + k.dy;
            const int c = i == 0 ? ROSSI + 2 : NERI + 5;
            p.disco(cx + 1, cy + 1, 7, NERI);
            p.disco(cx, cy, 6, c);
            for (int g = 0; g < 360; g += 8) {
                const double a = rad(g), l = -std::sin(a) * 0.62 + std::cos(a) * 0.78;
                p.punto(cx + arr(std::sin(a) * 6.0), cy - arr(std::cos(a) * 6.0), l > 0.35 ? c + 1 : l > -0.35 ? c - 1 : i == 0 ? static_cast<int>(ROSSI) : NERI + 2);
            }
            p.scrivi(p.f.b7, cx, cy - 3, intera(static_cast<int>(i) + 1), i == 0 ? CREMA : static_cast<int>(NERI), Allinea::centro);
        }
        --p.interne;
    }
}

void pannello_console(Quadro& q, std::string_view id, const StrumentiVolo& s) {
    Pennello& p = q.p;
    if (id == "manette") return manette(q, s);
    q.lamiera();
    const int w = q.z.w, h = q.z.h;
    const auto cornice = [&](std::string_view titolo) { q.gruppo(6, 12, w - 12, h - 20, titolo); };
    // i comandi grandi stanno sulla stessa riga; un punto più giù dove c'è un coperchio, che vuole più posto sopra
    const Riga r = riga(52, false, 3), rc = riga(54, true, 3);
    if (id == "avviamento") {
        cornice("AVVIAMENTO");
        q.leva(44, r, !s.motore_fermo[0], "MOTORE 1", "ACCESO");
        q.leva(104, r, !s.motore_fermo[1], "MOTORE 2", "ACCESO");
        q.leva(164, r, s.posizione("pompa_acc") != 0, "POMPA", "ACCESA");
        q.tasto(204, 39, 84, 24, "AVVIO");
        q.lampada(212, 79, VERDE, s.accensione, "ACCENSIONE");
    } else if (id == "carburante_pompe") {
        cornice("POMPE E SEQUENZA");
        for (int i = 0; i < 4; ++i) q.leva(28 + i * 30, r, !s.pompa_spenta[i], "P" + intera(i + 1), "T" + intera(i));
        // 0.90: la leva della sonda (su: fuori), fra le pompe e la sequenza
        if (s.sonda_mostra) q.dado(160, r.y), q.leva(160, r, s.sonda_leva, "SONDA", "FUORI");
        q.selettore(240, r, R_SELETTORE_GRANDE, {"AUT", "MAN"}, s.posizione("seq_pompe"), "SEQUENZA", -45, 45);
        q.lampada(22, 89, VERDE, s.baricentro_ok, "BARICENTRO IN LIMITE");
    } else if (id == "contromisure") {
        cornice("CONTROMISURE");
        q.selettore(56, r, R_SELETTORE_GRANDE, {"1", "2", "3", "4"}, s.posizione("progr"), "PROGRAMMA");
        q.selettore(136, r, R_SELETTORE_GRANDE, {"1", "2", "4", "8"}, s.posizione("salva"), "SALVA");
        q.schermo({186, 22, 104, 13}, "CHAFF    " + std::to_string(s.ppr));
        q.schermo({186, 41, 104, 13}, "BENGALA  " + std::to_string(s.ppi));
        q.tasto(186, 65, 104, 24, "LANCIO");
    } else if (id == "luci") {
        cornice("LUCI");
        q.selettore(48, r, R_SELETTORE_GRANDE, {"SPE", "DEB", "FOR"}, s.luci_nav, "NAVIG.", -60, 60);
        q.selettore(122, r, R_SELETTORE_GRANDE, {"SPE", "ACC"}, s.luci_formazione ? 1 : 0, "FORMAZIONE", -45, 45);
        q.selettore(192, r, R_SELETTORE_GRANDE, {"0", "1", "2", "3"}, s.uv, "UV");
        q.selettore(256, r, R_SELETTORE_GRANDE, {"0", "1", "2", "3"}, s.luce_rossa, "ROSSA");
        // 0.90: il faro della sonda, sotto le manopole; acceso, il pulsante è acceso
        if (s.sonda_mostra) q.tasto(104, 84, 96, 12, "FARO SONDA", s.faro_sonda, GIALLO);
    } else if (id == "radio") {
        cornice("RADIO R-862");
        q.schermo({18, 24, 190, 16}, s.radio_riga);
        // l'autenticazione: quattro ruote, il lampo, e due spie. Il codice lo dà la carta del giorno
        q.scritta(18, 50, "AUTENTICAZIONE");
        for (int i = 0; i < 4; ++i) {
            const int x = q.X(18 + i * 22), y = q.Y(62);
            if (q.fondo) {
                incavo(q.t, {x, y, 16, 19}, SUKHOI);
                continue;
            }
            // la ruota zigrinata che sporge dalla feritoia: in luce in mezzo
            static constexpr int RUOTA[19] = {1, 2, 1, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 1, 2, 1};
            for (int k = 0; k < 19; ++k) p.linea(x + 1, y + k, x + 14, y + k, NERI + RUOTA[k]);
            const int io = p.registra(Genere::comando, {x, y + 4, 16, 11}, "ruota");
            p.scrivi(p.f.b7, x + 8, y + 6, std::to_string(s.posizione("aut_" + intera(i + 1))), CREMA, Allinea::centro, -1, Genere::lettura, io);
        }
        q.tasto(112, 62, 48, 19, "LAMPO");
        q.lampada(172, 65, ROSSO, s.aut_richiesta, "CHIEDE");
        q.lampada(172, 78, VERDE, s.aut_ok, "AMICO");
        q.lampada(23, 98, ROSSO, s.trasmette, "TRASMISSIONE: EMETTE");
        const Riga rr{58, 26, 85};
        q.selettore(272, rr, 17, {"1", "", "", "", "5", "", "", "", "", "10", "", "", "", "", "15", "", "", "", "", "20"}, s.posizione("canale"), "CANALE");
        q.selettore(362, rr, 14, {"0", "", "", "MAX"}, s.posizione("volume"), "VOLUME");
        // 0.84.3: la leva SOCCORSO ha tre posizioni, spento, ascolto, ascolto e trasmissione (121,5 non è fra i venti canali: si sceglie qui).
        // Per i nastri di prima resta la leva a due com'era
        if (s.soccorso_due) q.leva(444, rr, s.posizione("soccorso") != 0, "SOCCORSO", "ASCOLTO");
        else q.leva_tre(444, rr, s.posizione("soccorso"), {"SPENTO", "ASCOLTO", "TRASMISSIONE"}, "SOCCORSO", "GUARDIA");
        q.leva_protetta(576, {58, 26, 85}, s.posizione("silenzio") != 0, "SILENZIO", "RADIO");
    } else if (id == "navigazione_pnk") {
        cornice("NAVIGAZIONE");
        q.schermo({16, 22, 166, 13}, s.nav_riga[0]);
        q.schermo({16, 40, 166, 13}, s.nav_riga[1]);
        static constexpr std::string_view TASTI[4] = {"PRECEDENTE", "PROSSIMO", "FIX", "CORREZIONE"};
        for (int i = 0; i < 4; ++i) q.tasto(16 + i % 2 * 84, 60 + i / 2 * 18, 82, 14, TASTI[i], i == 2, GIALLO);
        q.selettore(234, r, R_SELETTORE_GRANDE, {"NAV", "ATTACCO", "RITORNO"}, s.posizione("nav_modo"), "MODO", -60, 60);
    } else if (id == "radar_pannello") {
        cornice("RADAR");
        // con questo posto le sette posizioni sono scritte tutte
        q.selettore(56, rc, R_SELETTORE_GRANDE, {"SPE", "GOT", "MET", "RID", "KON", "ZEM", "SNO"}, s.radar_modo, "MODO");
        q.selettore(134, rc, R_SELETTORE_GRANDE, {"LAR", "STR"}, s.radar_stretto, "SETTORE", -45, 45);
        q.leva(200, rc, s.posizione("pot_rid") != 0, "POTENZA", "RIDOTTA");
        q.leva_protetta(262, rc, s.relyef, "TERRENO", "INSERITO");
        q.lampada(22, 91, ROSSO, s.radar_emette, "EMISSIONE");
        static constexpr std::string_view PUL[3] = {"PUL SPE", "PUL GOT", "PUL IZL"};
        const int k = std::clamp(s.posizione("pul"), 0, 2);
        q.tasto(104, 84, 64, 13, PUL[k], k != 0, k == 2 ? ROSSO : GIALLO);
    } else if (id == "guerra_elettronica") {
        cornice("GUERRA ELETTRONICA");
        q.selettore(72, r, R_SELETTORE_GRANDE, {"SPENTO", "ATTESA", "INGANNO"}, s.posizione("disturbo"), "DISTURBO", -60, 60);
        q.selettore(174, r, R_SELETTORE_GRANDE, {"SPE", "1", "2", "1+2"}, s.posizione("localizz"), "LOCALIZZATORE");   // 0.77: spento, le sottobande montate a terra
        q.selettore(252, r, R_SELETTORE_GRANDE, {"0", "", "MAX"}, s.posizione("spo_vol"), "SPO-15", -40, 40);
        // 0.83: l'avvisatore di lancio e il disturbatore
        q.lampada(22, 89, ROSSO, s.avviso_lancio, "PUSK: LANCIO");
        q.lampada(112, 89, s.disturbo_emette ? ROSSO : VERDE, s.disturbo_emette || s.disturbo_pronto, "DISTURBATORE");
        q.tasto(222, 83, 64, 13, "TEST");
    } else if (id == "iff") {
        cornice("IFF PAROL'");
        q.selettore(76, rc, R_SELETTORE_GRANDE, {"SPENTO", "1", "2"}, s.posizione("iff_modo"), "MODO", -60, 60);
        q.schermo({140, 46, 76, 16}, s.iff_riga, AMBRA + 7);
        q.didascalia(178, 71, "CODICE");
        q.leva_protetta(262, rc, s.posizione("iff_pericolo") != 0, "PERICOLO", "INSERITO");
        q.scritta(16, 88, "RISPONDE: EMETTE");
    } else if (id == "sensori_alimentazione") {
        cornice("SENSORI");
        const Riga ra = riga(46), rs{74, 74, 82};
        q.leva(56, ra, s.torretta_fuori, "TORRETTA"), q.leva(152, ra, s.termico, "TERMICO"), q.leva(248, ra, s.posizione("irst") != 0, "IRST");
        for (const int x : {103, 199})
            if (q.fondo) p.linea(q.X(x), q.Y(24), q.X(x), q.Y(94), SUKHOI), p.linea(q.X(x) + 1, q.Y(24), q.X(x) + 1, q.Y(94), SUKHOI + 4);
        q.lampada_sotto(56, rs, VERDE, s.torretta_fuori, "PRONTA");
        q.lampada_sotto(152, rs, GIALLO, s.sensore_caldo, s.sensore_raffr);
        q.lampada_sotto(248, rs, VERDE, s.posizione("irst") != 0, "PRONTO");
    } else if (id == "elettrico") {
        cornice("ELETTRICO");
        q.leva(54, r, s.generatore[0], "GENERATORE 1", "ACCESO");
        q.leva(136, r, s.generatore[1], "GENERATORE 2", "ACCESO");
        q.leva(208, r, s.batteria, "BATTERIA", "ACCESA");
        q.schermo({242, 44, 46, 16}, s.volt, AMBRA + 7, Allinea::centro);
        q.didascalia(265, 69, "RETE");
    } else if (id == "ossigeno") {
        cornice("OSSIGENO E CONDIZIONAMENTO");
        const Riga ro{62, 36, 90};
        q.strumento(62, 54, 26, s.o2_bar, 0, 150, -135, 135, 50, 10, {{0, "0"}, {50, "5"}, {100, "10"}, {150, "15"}});
        q.didascalia(62, 90, "O2 ×10 BAR");
        q.lampada_sotto(136, {78, 78, 90}, VERDE, s.o2_flusso, "FLUSSO");
        q.leva(212, ro, s.posizione("misto") != 0, "APERTO", "CHIUSO");
        q.selettore(324, ro, 14, {"FREDDO", "", "", "CALDO"}, s.posizione("temp"), "TEMPERATURA", -90, 90);
        q.leva(436, ro, s.posizione("pressur") != 0, "PRESSURIZZAZIONE", "INSERITA");
        q.gruppo(520, 26, 390, 80, "REGISTRATORE");
        q.schermo({538, 53, 160, 18}, s.nastro);
        q.leva(748, ro, s.posizione("reg") != 0, "AUT", "SPENTO");
        q.tasto(806, 51, 88, 22, "SEGNA");
    }
}

// Un pannello di F7, F8 o F9: il suo fondo, o quel che cambia
void disegna_pannello(Pennello& p, Tela& t, std::string_view id, const Rettangolo& z, const StrumentiVolo& s, bool fondo, int seme) {
    static constexpr std::string_view ALTROVE[] = {"mondo", "tasti_su", "tasti_giu", "immagine", "striscia", "palpebra", "quadro_motori", "volo", "mfd_s", "mfd_d", "minacce", "quadro_armi"};
    if (std::find(std::begin(ALTROVE), std::end(ALTROVE), id) != std::end(ALTROVE)) return;
    p.apri_pannello(id);
    if (id == "cloche") {
        if (!fondo) cloche(p, z);
        return;
    }
    Quadro q(p, t, z, fondo, 200 + seme, id == "riserva" || id == "guerra_elettronica" ? TURCHESE : SUKHOI);
    if (id == "armi") pannello_armi(q, s);
    else if (id == "motori") pannello_motori(q, s);
    else if (id == "riserva") pannello_riserva(q, s);
    else if (id == "lato_s" || id == "lato_d") lato_sensore(q, id == "lato_s");
    else pannello_console(q, id, s);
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

// Le strisce delle viste senza cruscotto, larghe quanto la tela dalla 1.11.0: a sinistra Ekran e volo, come sempre; in mezzo il punto di rotta e il SAU,
// quel che dicono la palpebra e la vista alta; a destra lo SPO-15
void mezzo_striscia(Pennello& p, const Rettangolo& z, int y, int passo, const StrumentiVolo& s, int io) {
    char ora[24];
    std::snprintf(ora, sizeof ora, "CANALE %02d  %02d:%02d", std::clamp(s.posizione("canale"), 0, 98) + 1, std::clamp(static_cast<int>(s.ore), 0, 23), std::clamp(static_cast<int>(s.minuti), 0, 59));
    const auto riga = [&](int x, int k, std::string_view testo, int colore) { p.scrivi(p.f.fos, z.x + x, z.y + y + k * passo, testo, colore + 6, Allinea::sinistra, -1, Genere::lettura, io); };
    for (const int x : {278, 486, 646}) p.linea(z.x + x, z.y + 4, z.x + x, z.y + z.h - 5, NERI + 3);
    riga(290, 0, s.nav_riga[0], AMBRA), riga(290, 1, s.nav_riga[1], HUD);
    riga(498, 0, "SAU " + s.sau_nome, HUD), riga(498, 1, ora, HUD);
}

// Vista sensore (F6)
void striscia_sensore(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    p.riempi(z.x, z.y, z.w, z.h, NERI);
    const int io = p.registra(Genere::comando, z, "display");
    p.scrivi(p.f.fos, z.x + 6, z.y + 4, "EKRAN  " + testo_ekran(s), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 6, z.y + 16, riga_volo(s, true), HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    mezzo_striscia(p, z, 4, 12, s, io);
    p.scrivi(p.f.fos, z.x + 658, z.y + 4, "CHAFF " + std::to_string(s.ppr), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 658, z.y + 16, "BENGALA " + std::to_string(s.ppi), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, io);
    spo15_breve(p, z.x + z.w - 170, z.y + 2, s, io);
}

// Carta (F3): come la striscia del sensore, con l'arma e il Mach
void striscia_carta(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    p.riempi(z.x, z.y, z.w, z.h, NERI);
    p.linea(z.x, z.y, z.x + z.w - 1, z.y, NERI + 3);
    const int io = p.registra(Genere::comando, z, "display");
    p.scrivi(p.f.fos, z.x + 6, z.y + 5, "EKRAN  " + testo_ekran(s), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 6, z.y + 16, riga_volo(s, false), HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 6, z.y + 27, "CARB " + intero(s.carburante_kg) + "  G " + numero(s.nz, 1) + "  PRUA " + intero(s.prua_deg), HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    mezzo_striscia(p, z, 5, 11, s, io);
    p.scrivi(p.f.fos, z.x + 290, z.y + 27, "GIRI " + intero(s.giri[0]) + " " + intero(s.giri[1]) + " %", HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 498, z.y + 27, arma_scelta(s), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 658, z.y + 5, "CHAFF " + std::to_string(s.ppr), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 658, z.y + 16, "BENGALA " + std::to_string(s.ppi), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 658, z.y + 27, s.carrello_giu ? "CARR. GIÙ" : "CARR. SU", HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    spo15_breve(p, z.x + z.w - 170, z.y + 8, s, io);
}

// Sotto l'MFD accanto a quello a pieno schermo: i guasti, l'arma, lo SPO-15
void striscia_pieno(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    p.riempi(z.x, z.y, z.w, z.h, NERI);
    p.linea(z.x, z.y, z.x + z.w - 1, z.y, NERI + 3);
    const int io = p.registra(Genere::comando, z, "display");
    p.scrivi(p.f.fos, z.x + 6, z.y + 8, testo_ekran(s), AMBRA + (s.ekran.empty() ? 6 : 7), Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, z.x + 6, z.y + 21, arma_scelta(s), HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    spo15_breve(p, z.x + z.w - 168, z.y + 8, s, io);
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
            if (r.genere == G::interna && (r.pannello == "cloche" || r.pannello == "manette")) continue;   // i numeri sulle impugnature: sotto c'è la gomma
            const bool nel_vetro = r.genere == G::lettura || r.genere == G::interna;
            for (int y = r.r.y - 1; y < r.r.y + r.r.h + 1; ++y)
                for (int x = r.r.x - 1; x < r.r.x + r.r.w + 1; ++x) {
                    if (x < 0 || y < 0 || x >= fondo.larghezza() || y >= fondo.altezza()) continue;
                    const int c = fondo.at(x, y);
                    const bool smalto = c >= blocco::SUKHOI && c < blocco::SUKHOI + 8, turchese = c >= blocco::TURCHESE && c < blocco::TURCHESE + 8;
                    if (nel_vetro) {
                        if ((c > blocco::NERI && c < blocco::NERI + 4) || (r.pannello == "motori" && smalto)) fondo.pixel(x, y, u8(blocco::NERI));
                    } else if (smalto || turchese) {
                        fondo.pixel(x, y, u8((turchese ? blocco::TURCHESE : blocco::SUKHOI) + 2));
                    }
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
    // le viste ricomposte dal nodo 113: il fondo di tutta la vista, coi pannelli già al loro posto
    for (const Vista& v : viste_) {
        const bool basso = v.id == "basso", sinistra = v.id == "console_s", destra = v.id == "console_d", sensore = v.id == "sensore";
        if (!basso && !sinistra && !destra && !sensore) continue;
        Tela& t = fondi_viste_[v.id];
        Pennello p(t, f);
        if (basso) {
            const Rettangolo z = zona(v.id, "cloche");
            Tela pozzetto(LARGHEZZA_TELA, ALTEZZA_TELA - z.y);
            Pennello q(pozzetto, f);
            fondo_pozzetto(q, pozzetto, z);
            posa_fondo(t, {0, z.y, pozzetto.larghezza(), pozzetto.altezza()}, pozzetto);
        } else if (!sensore) {
            const Rettangolo m = zona(v.id, "mondo");
            std::vector<Rettangolo> pannelli;
            for (const Zona& z : v.zone)
                if (z.id != "mondo") pannelli.push_back(z.r);
            fondo_davanzale(p, t, m.y + m.h - DAVANZALE_H);
            using Rotaie = std::vector<std::pair<int, int>>;
            fondo_console(p, t, pannelli, m.y + m.h, 278, sinistra ? Rotaie{{2, 12}, {306, 12}, {626, 12}, {946, 12}} : Rotaie{{2, 12}, {946, 12}});
        }
        for (std::size_t i = 0; i < v.zone.size(); ++i) disegna_pannello(p, t, v.zone[i].id, v.zone[i].r, StrumentiVolo{}, true, static_cast<int>(i));
        for (int k = 0; k < 3; ++k)
            liscia(t, [&](Pennello& q, Tela& prova, const StrumentiVolo& base) {
                StrumentiVolo s = base;
                s.sonda_mostra = k > 0, s.sczepka_mostra = k > 0, s.travaso_kg = k > 0 ? 8888.0 : 0.0, s.soccorso_due = k == 2;
                s.nav_riga[0] = "PR 12  123,4 KM  99:59", s.nav_riga[1] = "NAV NON ALLINEATA";
                s.sensore_raffr = k == 0 ? "PRONTO" : k == 1 ? "RAFFR. 60" : "FREDDO";
                const std::map<std::string, int, std::less<>> posizioni{{"seq_aut", k % 2}};
                s.posizioni = &posizioni;
                for (std::size_t i = 0; i < v.zone.size(); ++i) disegna_pannello(q, prova, v.zone[i].id, v.zone[i].r, s, false, static_cast<int>(i));
            });
    }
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

void Cockpit::disegna_zona(Tela& t, std::string_view id, const Rettangolo& z, const StrumentiVolo& s) const {
    const Fonti f{b7_, b10_, cifre5_, fosforo_};
    Pennello p(t, f);
    if (id == "volo") {
        p.riempi(z.x, z.y, z.w, z.h, SUKHOI + 2);
        colonna_volo(p, z, s);
    } else if (id == "quadro_motori") quadro_motori(p, t, z, s, fondo_motori_);
    else if (id == "mfd_s" || id == "mfd_d") mfd(p, z, id == "mfd_s", s);
    else if (id == "striscia_pieno") striscia_pieno(p, z, s);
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
        {"palpebra", "ekran", 4, 2, 326, 9},
        {"palpebra", "punto", 336, 2, 58, 9},
        {"palpebra", "pericolo", 422, 2, 56, 9},
        {"palpebra", "attenzione", 482, 2, 62, 9},
        {"palpebra", "carb_striscia", 710, 2, 246, 9},
        {"volo", "kpp", 46, 10, 68, 68},
        {"volo", "mach", 5, 4, 30, 22},
        {"volo", "g", 8, 40, 24, 36},
        {"volo", "var", 128, 40, 24, 36},
        {"volo", "vel", 7, 103, 42, 56},
        {"volo", "quota", 59, 103, 42, 56},
        {"volo", "rv", 111, 103, 42, 56},
        // F7: armamento e carrello
        {"armi", "inserito", 29, 32, 26, 36, T::leva},
        {"armi", "staz", 86, 32, 40, 40, T::rotante, 4, 0},
        {"armi", "baie", 152, 32, 40, 40, T::rotante},
        {"armi", "sportello", 12, 88, 196, 13, T::rotante},
        {"armi", "armi_display", 14, 105, 194, 31},
        {"armi", "carrello", 232, 16, 24, 62, T::leva},
        {"armi", "carrello_spie", 273, 21, 37, 45},
        {"armi", "parac", 233, 90, 26, 26, T::leva, 2, 0},
        {"armi", "getto", 274, 92, 34, 26, T::pulsante},
        // F7: il sinottico del carburante e l'antincendio. Giri, gas e idraulica si leggono nella colonna MOTORI, nella stessa vista
        {"motori", "est1", 251, 22, 44, 36, T::pulsante},
        {"motori", "est2", 251, 82, 44, 36, T::pulsante},
        {"motori", "t0", 46, 46, 17, 46},
        {"motori", "t1", 66, 46, 22, 46},
        {"motori", "t2", 92, 46, 22, 46},
        {"motori", "t3", 118, 46, 19, 46},
        {"motori", "t4", 82, 27, 55, 16},
        {"motori", "t4", 82, 94, 55, 16},
        {"motori", "carb_tot", 14, 122, 98, 13},
        {"motori", "seq_aut", 184, 28, 26, 46, T::leva, 2, 1},
        {"motori", "baricentro", 178, 78, 38, 22},
        // F7: riserva
        {"riserva", "kpp_r", 20, 32, 88, 88},
        {"riserva", "vel_r", 124, 24, 56, 72},
        {"riserva", "quota_r", 186, 24, 56, 72},
        {"riserva", "orologio", 248, 24, 56, 72, T::pulsante},
        {"riserva", "bussola", 177, 99, 74, 41},
        // F7: i tasti sulla cloche, e le voci della legenda sulle due targhe ai lati
        {"cloche", "cl_cursore", 36, 17, 14, 14, T::pulsante},
        {"cloche", "cl_aggancio", 53, 31, 14, 14, T::pulsante},
        {"cloche", "cl_orizzonte", 33, 40, 14, 14, T::pulsante},
        {"cloche", "cl_grilletto", 53, 55, 14, 14, T::pulsante},
        {"cloche", "cl_compensa", 70, 17, 14, 14, T::pulsante},
        {"cloche", "cl_laser", 53, 9, 14, 14, T::pulsante},
        {"cloche", "cl_ap", 73, 40, 14, 14, T::pulsante},
        {"cloche", "cl_cursore", -396, 26, 188, 15, T::pulsante},
        {"cloche", "cl_aggancio", -396, 46, 188, 15, T::pulsante},
        {"cloche", "cl_orizzonte", -396, 66, 188, 15, T::pulsante},
        {"cloche", "cl_grilletto", -396, 86, 188, 15, T::pulsante},
        {"cloche", "cl_compensa", 328, 26, 188, 15, T::pulsante},
        {"cloche", "cl_laser", 328, 46, 188, 15, T::pulsante},
        {"cloche", "cl_ap", 328, 66, 188, 15, T::pulsante},
        {"cloche", "cloche", 26, 4, 68, 140},
        // F8: i tasti sulle impugnature stanno in comando_sotto; qui la legenda
        {"manette", "man_radar", 12, 305, 128, 14, T::pulsante},
        {"manette", "man_freno", 12, 320, 128, 14, T::pulsante},
        {"manette", "man_bengala", 12, 335, 128, 14, T::pulsante},
        {"manette", "man_chaff", 144, 305, 128, 14, T::pulsante},
        {"manette", "man_radio", 144, 320, 128, 14, T::pulsante},
        {"manette", "man_campo", 144, 335, 128, 14, T::pulsante},
        {"manette", "flap", 216, 32, 62, 98, T::rotante, 4, 0},
        {"manette", "carr_em", 218, 210, 58, 48, T::leva, 2, 0},
        {"manette", "fermo_pc", 56, 74, 142, 11, T::pulsante},
        {"manette", "manetta", 58, 34, 140, 254, T::pulsante},
        {"avviamento", "mot1", 31, 28, 26, 46, T::leva},
        {"avviamento", "mot2", 91, 28, 26, 46, T::leva},
        {"avviamento", "pompa_acc", 151, 28, 26, 46, T::leva, 2, 0},
        {"avviamento", "avvio", 204, 39, 84, 24, T::pulsante},
        {"avviamento", "accens", 206, 73, 82, 13},
        {"carburante_pompe", "p1", 15, 28, 26, 46, T::leva},
        {"carburante_pompe", "p2", 45, 28, 26, 46, T::leva},
        {"carburante_pompe", "p3", 75, 28, 26, 46, T::leva},
        {"carburante_pompe", "p4", 105, 28, 26, 46, T::leva},
        {"carburante_pompe", "seq_pompe", 220, 32, 40, 40, T::rotante, 2, 0},
        {"carburante_pompe", "baricentro", 14, 83, 126, 13},
        {"carburante_pompe", "sonda", 147, 28, 26, 46, T::leva},          // 0.90
        {"contromisure", "progr", 36, 32, 40, 40, T::rotante, 4, 1},
        {"contromisure", "salva", 116, 32, 40, 40, T::rotante, 4, 1},
        {"contromisure", "ppr", 186, 22, 104, 13},
        {"contromisure", "ppi", 186, 41, 104, 13},
        {"contromisure", "lancio", 186, 65, 104, 24, T::pulsante},
        {"luci", "navig", 28, 32, 40, 40, T::rotante},
        {"luci", "formaz", 102, 32, 40, 40, T::rotante},
        {"luci", "uv", 172, 32, 40, 40, T::rotante},
        {"luci", "rossa", 236, 32, 40, 40, T::rotante},
        {"luci", "faro_sonda", 104, 84, 96, 12, T::pulsante},             // 0.90
        {"radio", "radio_display", 18, 24, 190, 16},
        {"radio", "trasm", 16, 92, 140, 13},
        {"radio", "aut_1", 18, 62, 16, 19, T::rotante, 10, 0},
        {"radio", "aut_2", 40, 62, 16, 19, T::rotante, 10, 0},
        {"radio", "aut_3", 62, 62, 16, 19, T::rotante, 10, 0},
        {"radio", "aut_4", 84, 62, 16, 19, T::rotante, 10, 0},
        {"radio", "aut_invia", 112, 62, 48, 19, T::pulsante},
        {"radio", "aut_spie", 166, 59, 60, 26},
        {"radio", "canale", 246, 32, 52, 52, T::rotante, 20, 0},
        {"radio", "volume", 340, 36, 44, 44, T::rotante, 4, 1},
        {"radio", "soccorso", 430, 36, 28, 44, T::leva, 3, 1},   // 0.84.3: spento, ascolto, ascolto e trasmissione
        {"radio", "silenzio", 562, 38, 28, 42, T::leva, 2, 1},
        // F9
        {"navigazione_pnk", "nav_riga1", 16, 22, 166, 13},
        {"navigazione_pnk", "nav_riga2", 16, 40, 166, 13},
        {"navigazione_pnk", "nav_modo", 214, 32, 40, 40, T::rotante, 3, 0},
        {"navigazione_pnk", "pr_meno", 16, 60, 82, 14, T::pulsante},
        {"navigazione_pnk", "pr_piu", 100, 60, 82, 14, T::pulsante},
        {"navigazione_pnk", "fix", 16, 78, 82, 14, T::pulsante},
        {"navigazione_pnk", "corr", 100, 78, 82, 14, T::pulsante},
        {"radar_pannello", "radar_modo", 36, 34, 40, 40, T::rotante},
        {"radar_pannello", "settore", 114, 34, 40, 40, T::rotante},
        {"radar_pannello", "pot_rid", 187, 30, 26, 46, T::leva, 2, 0},
        {"radar_pannello", "terreno", 248, 34, 28, 40, T::leva},
        {"radar_pannello", "emissione", 14, 85, 80, 13},
        {"radar_pannello", "pul", 104, 84, 64, 13, T::pulsante},   // 0.80: il radar aria-aria. Tre stati a giro: li tiene il volo
        {"guerra_elettronica", "disturbo", 52, 32, 40, 40, T::rotante, 3, 0},
        {"guerra_elettronica", "localizz", 154, 32, 40, 40, T::rotante, 4, 0},   // 0.77: di serie spento
        {"guerra_elettronica", "spo_vol", 232, 32, 40, 40, T::rotante, 3, 1},
        {"guerra_elettronica", "test", 222, 83, 64, 13, T::pulsante},
        {"guerra_elettronica", "pusk", 14, 83, 88, 13},
        {"guerra_elettronica", "dist_emette", 104, 83, 100, 13},
        {"iff", "iff_modo", 56, 34, 40, 40, T::rotante, 3, 0},
        {"iff", "iff_codice", 140, 46, 76, 16, T::pulsante},
        {"iff", "iff_pericolo", 248, 34, 28, 40, T::leva, 2, 0},
        {"iff", "iff_emette", 14, 85, 110, 12},
        {"sensori_alimentazione", "torretta", 42, 20, 28, 44, T::leva},
        {"sensori_alimentazione", "termico", 138, 20, 28, 44, T::leva},
        {"sensori_alimentazione", "irst", 234, 20, 28, 44, T::leva, 2, 0},   // 0.78: collegata, parte spenta
        {"sensori_alimentazione", "pronta", 20, 66, 72, 26},
        {"sensori_alimentazione", "raffr", 116, 66, 72, 26},
        {"sensori_alimentazione", "pronto_irst", 212, 66, 72, 26},
        {"elettrico", "gen1", 40, 28, 28, 46, T::leva},
        {"elettrico", "gen2", 122, 28, 28, 46, T::leva},
        {"elettrico", "batt", 194, 28, 28, 46, T::leva},
        {"elettrico", "volt", 242, 44, 46, 16},
        {"ossigeno", "o2", 28, 24, 68, 76},
        {"ossigeno", "flusso", 114, 70, 44, 30},
        {"ossigeno", "misto", 198, 34, 28, 66, T::leva, 2, 1},
        {"ossigeno", "temp", 302, 40, 44, 44, T::rotante, 4, 1},
        {"ossigeno", "pressur", 422, 34, 28, 66, T::leva, 2, 1},
        {"ossigeno", "nastro", 538, 53, 160, 18},
        {"ossigeno", "reg", 734, 34, 28, 66, T::leva, 2, 1},
        {"ossigeno", "segna", 806, 51, 88, 22, T::pulsante},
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
        // la mano prende l'impugnatura a metà
    g.manette.tasto = mn::TASTO, g.manette.pc_y = mn::PC_Y, g.manette.minimo_y = mn::MINIMO_Y, g.manette.corsa = mn::CORSA, g.manette.presa_y = mn::MINIMO_Y + mn::IMPUGNATURA_H / 2;
    static constexpr std::string_view NOMI[6] = {"man_radar", "man_freno", "man_bengala", "man_chaff", "man_radio", "man_campo"};
    for (std::size_t i = 0; i < 6; ++i) g.manette.tasti[i] = {mn::TASTI[i].x, mn::TASTI[i].dy, mn::TASTI[i].manetta, NOMI[i]};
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
        for (const char* id : {"lato_s", "lato_d"}) {
            const Rettangolo z = Z(id);
            const Tela& fondo = fondi_viste_.at(v->id);
            for (int y = z.y; y < z.y + z.h; ++y) std::copy_n(fondo.dati() + static_cast<std::ptrdiff_t>(y) * fondo.larghezza() + z.x, z.w, t.riga(y) + z.x);
            disegna_pannello(p, t, id, z, s, false, 0);
        }
        p.apri_pannello("tasti_su");
        tasti_sensore(p, Z("tasti_su"), Z("tasti_giu"), s);
        p.apri_pannello("striscia");
        striscia_sensore(p, Z("striscia"), s);
    } else if (vista_id == "carta") {
        p.apri_pannello("striscia");
        striscia_carta(p, Z("striscia"), s);
    } else if (vista_id == "basso") {
        // lo sguardo in basso: in alto le righe di mezzo del fuori del frontale (riga_basso), coi montanti del vetro dell'HUD che le
        // attraversano; poi il piano alto com'è nel frontale, le sei colonne; sotto i pannelli dei comandi e il pozzetto con la cloche
        const Rettangolo m = Z("mondo");
        const Rettangolo frontale = zona("frontale", "mondo");
        p.ritaglia(m.x, m.y, m.x + m.w, m.y + m.h);
        unita_hud(p, m.x + m.w / 2, frontale.y + frontale.h, m.y - riga_basso(), vetro_hud(vista_id));
        p.senza_ritaglio();
        piano_alto(p, Z("palpebra"), Z("volo"), Z("mfd_s"), Z("mfd_d"), Z("minacce"), s);
        p.apri_pannello("quadro_motori");
        quadro_motori(p, t, Z("quadro_motori"), s, fondo_motori_);
        p.apri_pannello("quadro_armi");
        quadro_armi(p, t, Z("quadro_armi"), s, fondo_armi_);
        posa_fondo_da(t, fondi_viste_.at(v->id), Z("armi").y);
        for (std::size_t i = 0; i < v->zone.size(); ++i) disegna_pannello(p, t, v->zone[i].id, v->zone[i].r, s, false, static_cast<int>(i));
    } else if (vista_id == "console_s" || vista_id == "console_d") {
        const Rettangolo m = Z("mondo");
        posa_fondo_da(t, fondi_viste_.at(v->id), m.y + m.h - DAVANZALE_H);
        for (std::size_t i = 0; i < v->zone.size(); ++i) disegna_pannello(p, t, v->zone[i].id, v->zone[i].r, s, false, static_cast<int>(i));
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
