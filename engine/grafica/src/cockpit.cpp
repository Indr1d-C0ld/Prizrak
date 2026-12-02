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
    // Il cielo la tabella di luce non lo tocca: lì si sale di `cielo` gradini verso lo zenit, più scuro. La matrice è specchiata attorno a `asse`, così il disegno
    // resta simmetrico
    void tinta(const Punti& p, const Colormap& luce, int livello, int cielo, int soglia, int asse, const Rettangolo& r) {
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
                for (int xx = std::max(static_cast<int>(std::ceil(xs[i] - 0.5)), r.x); xx <= std::min(static_cast<int>(std::floor(xs[i + 1] - 0.5)), r.x + r.w - 1); ++xx) {
                    const int mx = xx < asse ? asse - 1 - xx : xx - asse;
                    if (BAYER4[yy & 3][mx & 3] >= soglia) continue;
                    const std::uint8_t q = t_.at(xx, yy);
                    const bool sopra = q >= blocco::CIELO && q < blocco::CIELO + 16;
                    t_.pixel(xx, yy, sopra ? u8(std::max<int>(q - cielo, blocco::CIELO)) : luce(livello, q));
                }
        }
    }

    // La stessa tinta su un rettangolo, riga per riga senza passare dal poligono: per il vetro dell'HUD, che è a ogni fotogramma (0.78.1)
    void tinta_rettangolo(const Rettangolo& v, const Colormap& luce, int livello, int cielo, int soglia, int asse, const Rettangolo& r) {
        const int x0 = std::max({v.x, r.x, 0}), x1 = std::min({v.x + v.w, r.x + r.w, t_.larghezza()});
        const int y0 = std::max({v.y, r.y, 0}), y1 = std::min({v.y + v.h, r.y + r.h, t_.altezza()});
        for (int yy = y0; yy < y1; ++yy) {
            std::uint8_t* riga = t_.riga(yy);
            const auto& bayer = BAYER4[yy & 3];
            for (int xx = x0; xx < x1; ++xx) {
                const int mx = xx < asse ? asse - 1 - xx : xx - asse;
                if (bayer[mx & 3] >= soglia) continue;
                const std::uint8_t q = riga[xx];
                riga[xx] = q >= blocco::CIELO && q < blocco::CIELO + 16 ? u8(std::max<int>(q - cielo, blocco::CIELO)) : luce(livello, q);
            }
        }
    }

    void poligono(const Punti& p, int c) {
        double ymin = p[0].second, ymax = p[0].second;
        for (const auto& q : p) ymin = std::min(ymin, q.second), ymax = std::max(ymax, q.second);
        std::vector<double> xs;
        // i vertici della calotta possono cadere molto fuori dallo schermo
        for (int yy = std::max(static_cast<int>(std::floor(ymin)), 0); yy <= std::min(static_cast<int>(std::ceil(ymax)), 480); ++yy) {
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

// --- tettuccio (tavola3_cockpit.py) ---

// La calotta vista dall'occhio del pilota: i vertici del tettuccio del modello (senza montanti trasversali, dossier 01 §7.8) proiettati con
// la camera della vista, che è fissa rispetto all'aereo, quindi un disegno fermo come nei simulatori dell'epoca. Sotto il davanzale, il
// fianco della cabina; il davanzale ha spessore, mentre fra le facce di vetro c'è solo la giunzione.
void disegna_calotta(Pennello& p, const Cockpit::Calotta& k, Rettangolo m, double destra, double giu, const Colormap* luce) {
    using P3 = std::array<double, 3>;
    const P3 &occhio = k.occhio, &avanti = k.avanti, &cima = k.cima, &dietro = k.dietro, &fianco = k.fianco, &coda = k.coda;
    const double cd = std::cos(rad(destra)), sd = std::sin(rad(destra)), cg = std::cos(rad(giu)), sg = std::sin(rad(giu));
    const double f = m.w / 2.0 / std::tan(rad(Cockpit::CAMPO_MUSO * m.w / 640.0 / 2.0));
    const double cx = m.x + m.w / 2.0, cy = m.y + m.h / 2.0;
    constexpr double VICINO = 0.08;
    // dagli assi dell'aereo alla camera: x a destra, y in alto, z avanti
    const auto camera = [&](const P3& q) {
        const double a = q[0] - occhio[0], b = q[1] - occhio[1], c = q[2] - occhio[2];
        return P3{-sd * a + cd * b, cd * sg * a + sd * sg * b + cg * c, cd * cg * a + sd * cg * b - sg * c};
    };
    const auto schermo = [&](const P3& q) { return std::pair<double, double>{cx + f * q[0] / q[2], cy - f * q[1] / q[2]}; };
    const auto piega = [](P3 q, double lato) { return P3{q[0], q[1] * lato, q[2]}; };
    // una faccia, ritagliata sul piano vicino
    const auto faccia = [&](std::initializer_list<P3> vertici, int colore) {
        std::vector<P3> c;
        for (const auto& q : vertici) c.push_back(camera(q));
        Punti poli;
        for (std::size_t i = 0; i < c.size(); ++i) {
            const P3& u = c[i];
            const P3& w = c[(i + 1) % c.size()];
            if (u[2] >= VICINO) poli.push_back(schermo(u));
            if ((u[2] >= VICINO) != (w[2] >= VICINO)) {
                const double t = (VICINO - u[2]) / (w[2] - u[2]);
                poli.push_back(schermo({u[0] + (w[0] - u[0]) * t, u[1] + (w[1] - u[1]) * t, VICINO}));
            }
        }
        if (poli.size() >= 3) p.poligono(poli, colore);
    };
    const auto basso = [](P3 q) { return P3{q[0], q[1], q[2] - 1.2}; };
    for (const double lato : {-1.0, 1.0}) {
        const P3 fi = piega(fianco, lato), co = piega(coda, lato);
        // il fianco della cabina sotto il davanzale, poi il davanzale: la sua faccia alta, verso l'interno
        faccia({avanti, fi, basso(fi), basso(avanti)}, SUKHOI);
        faccia({fi, co, basso(co), basso(fi)}, SUKHOI);
        const P3 dentro{fi[0] - 0.05, fi[1] * 0.86, fi[2] + 0.03}, c_dentro{co[0] + 0.05, co[1] * 0.7, co[2] + 0.03};
        const P3 a_dentro{avanti[0] - 0.15, 0.0, avanti[2] + 0.03};
        faccia({avanti, fi, dentro, a_dentro}, SUKHOI + 1);
        faccia({fi, co, c_dentro, dentro}, SUKHOI + 1);
    }
    // Un montante fra due facce di vetro: una fascia scura con il bordo chiaro dalla parte della cabina, che si assottiglia salendo. Il modello ha solo le facce,
    // quindi lo spessore è in pixel, non in metri: visto da qui, il montante vero è un telaio di pochi centimetri che si avvicina all'occhio
    const auto clip = [&](const P3& a, const P3& b, double& xa, double& ya, double& xb, double& yb) {
        P3 u = camera(a), w = camera(b);
        if (u[2] < VICINO && w[2] < VICINO) return false;
        const auto taglia = [&](P3& q, const P3& o) {
            const double t = (VICINO - q[2]) / (o[2] - q[2]);
            q = {q[0] + (o[0] - q[0]) * t, q[1] + (o[1] - q[1]) * t, VICINO};
        };
        if (u[2] < VICINO) taglia(u, w);
        else if (w[2] < VICINO) taglia(w, u);
        std::tie(xa, ya) = schermo(u);
        std::tie(xb, yb) = schermo(w);
        return true;
    };
    const auto montante = [&](const P3& a, const P3& b, double spessore_basso, double spessore_alto, double verso_cabina) {
        double xa, ya, xb, yb;
        if (!clip(a, b, xa, ya, xb, yb)) return;
        const double n = std::max(std::hypot(xb - xa, yb - ya), 1.0), ox = -(yb - ya) / n, oy = (xb - xa) / n;
        // lo spessore cala fra il punto basso e il bordo alto dello schermo, anche se il vertice è molto più su
        const double t_alto = std::abs(yb - ya) > 1.0 ? std::clamp((m.y - ya) / (yb - ya), 0.0, 1.0) : 1.0;
        const double xc = xa + (xb - xa) * t_alto, yc = ya + (yb - ya) * t_alto;
        const auto lato = [&](double d0, double d1) { return Punti{{xa + ox * d0, ya + oy * d0}, {xc + ox * d1, yc + oy * d1}}; };
        const double s0 = spessore_basso / 2.0, s1 = spessore_alto / 2.0;
        const Punti l1 = lato(-s0, -s1), l2 = lato(s0, s1);
        p.poligono({l1[0], l1[1], l2[1], l2[0]}, NERI + 1);
        // il bordo è una striscia riempita come la fascia, non una linea: così è uguale dalle due parti dello schermo
        const double v = verso_cabina > 0.0 ? 1.0 : -1.0;
        const Punti b1 = lato(v * s0, v * s1), b2 = lato(v * (s0 - 1.3), v * (s1 - 1.3));
        p.poligono({b1[0], b1[1], b2[1], b2[0]}, SUKHOI + 5);
    };
    // una giunzione fra due facce di vetro, un filo; col passo > 1 a tratti, perché il centro del vetro resti libero
    const auto giunzione = [&](const P3& a, const P3& b, int colore, int passo) {
        double xa, ya, xb, yb;
        if (!clip(a, b, xa, ya, xb, yb)) return;
        if (passo <= 1) {
            p.linea(xa, ya, xb, yb, colore);
            return;
        }
        const double n = std::max(std::abs(xb - xa), std::abs(yb - ya));
        if (n < 1.0) return;
        for (int i = 0; i <= static_cast<int>(n); ++i)
            if (i % passo == 0) p.punto(arr(xa + (xb - xa) * i / n), arr(ya + (yb - ya) * i / n), colore);
    };
    // La tinta dei pannelli di vetro, a retino sul mondo: si fa sentire di lato e dietro, dove il vetro si vede di taglio; davanti, dov'è l'HUD, appena
    const auto vetro = [&](std::initializer_list<P3> vertici, int livello, int cielo, int soglia) {
        if (!luce) return;
        std::vector<P3> c;
        for (const auto& q : vertici) c.push_back(camera(q));
        Punti poli;
        for (std::size_t i = 0; i < c.size(); ++i) {
            const P3& u = c[i];
            const P3& w = c[(i + 1) % c.size()];
            if (u[2] >= VICINO) poli.push_back(schermo(u));
            if ((u[2] >= VICINO) != (w[2] >= VICINO)) {
                const double t = (VICINO - u[2]) / (w[2] - u[2]);
                poli.push_back(schermo({u[0] + (w[0] - u[0]) * t, u[1] + (w[1] - u[1]) * t, VICINO}));
            }
        }
        if (poli.size() >= 3) p.tinta(poli, *luce, livello, cielo, soglia, m.x + m.w / 2, m);
    };
    for (const double lato : {-1.0, 1.0}) {
        const P3 fi = piega(fianco, lato), co = piega(coda, lato);
        vetro({avanti, fi, cima}, 22, 1, 6);
        vetro({fi, co, cima}, 20, 2, 8);
        vetro({co, dietro, cima}, 18, 3, 12);
    }
    giunzione(avanti, cima, SUKHOI + 1, 2);
    giunzione(cima, dietro, SUKHOI + 1, 2);
    for (const double lato : {-1.0, 1.0}) {
        const P3 fi = piega(fianco, lato), co = piega(coda, lato);
        montante(co, cima, 4.0, 2.0, lato);
        montante(fi, cima, 8.0, 3.0, -lato);
        giunzione(avanti, fi, SUKHOI + 3, 1);
        giunzione(fi, co, SUKHOI + 3, 1);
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
constexpr int FUORI_BASSO_RIGA = 118;                                           // la prima riga del frontale che si vede guardando in basso (F7)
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
    const double an = rad(-120.0 + 80.0 * std::clamp(s.posizione("hud_lum"), 0, 3));
    p.linea(x + 16, y + 19, x + 16 + 6.0 * std::sin(an), y + 19 - 6.0 * std::cos(an), CREMA);
    // i due interruttori a levetta: su è inserito (la griglia) e notte (il filtro)
    const auto levetta = [&](int cx, bool su) {
        p.riempi(cx - 3, y + 12, 7, 15, NERI);
        p.cornice(cx - 3, y + 12, 7, 15, NERI + 4);
        p.riempi(cx - 1, su ? y + 13 : y + 20, 3, 6, CREMA);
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

void unita_hud(Pennello& p, int base, int dy, const Rettangolo& v, const Rettangolo& faccia = {}, const StrumentiVolo* strumenti = nullptr) {
    const auto Y = [dy](double y) { return y + dy; };
    const double b = base;
    p.poligono({{244, Y(b)}, {252, Y(b - 34)}, {388, Y(b - 34)}, {396, Y(b)}}, NERI + 1);
    p.linea(252, Y(b - 34), 388, Y(b - 34), NERI + 3);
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
        p.poligono({{x0 - 2.0, ya}, {x0 + 4.0, ya}, {258, yu}, {252, yu}}, NERI + 1);
        p.poligono({{x1 + 3.0, ya}, {x1 - 3.0, ya}, {382, yu}, {388, yu}}, NERI + 1);
        p.linea(x0 - 2, ya, 252, yu, NERI + 3);
        p.linea(x1 + 2, ya, 387, yu, NERI + 3);
    }
}

// --- piano alto del pannello frontale (tavola3_cockpit.py, pannello) ---

std::string testo_ekran(const StrumentiVolo& s) { return s.ekran.empty() ? "NESSUN GUASTO" : s.ekran; }

// Palpebra: Ekran, spie generali sotto l'unità dell'HUD, contatori di carburante e cartucce
void palpebra(Pennello& p, int y0, const StrumentiVolo& s) {
    p.riempi(0, y0, 640, 12, NERI + 1);
    p.linea(0, y0, 639, y0, NERI + 3);
    p.riempi(4, y0 + 2, 186, 9, NERI);
    const int ie = p.registra(Genere::comando, {4, y0 + 2, 186, 9}, "display");
    p.ritaglia(4, y0 + 2, 190, y0 + 11);
    p.scrivi(p.f.fos, 6, y0 + 3, "EKRAN", AMBRA + 3, Allinea::sinistra, -1, Genere::lettura, ie);
    p.scrivi(p.f.fos, 46, y0 + 3, testo_ekran(s), AMBRA + (s.ekran.empty() ? 6 : 7), Allinea::sinistra, -1, Genere::lettura, ie);
    p.senza_ritaglio();
    // il quadrante del punto di rotta (nodo 14): il prossimo punto e quanto si è in ritardo o in anticipo sul piano
    const Rettangolo q = Cockpit::QUADRANTE_PUNTO;
    p.riempi(q.x, y0 + q.y, q.w, q.h, NERI);
    const int iq = p.registra(Genere::comando, {q.x, y0 + q.y, q.w, q.h}, "display");
    p.ritaglia(q.x, y0 + q.y, q.x + q.w, y0 + q.y + q.h);
    p.scrivi(p.f.fos, q.x + 2, y0 + 3, s.punto, AMBRA + (s.punto_fuori_tempo ? 7 : 6), Allinea::sinistra, -1, Genere::lettura, iq);
    p.senza_ritaglio();
    const auto lampada = [&](int x, int w, int colore, bool acceso, std::string_view testo) {
        p.riempi(x, y0 + 2, w, 9, spia(colore, acceso ? ACCESO : SPENTO));
        const int il = p.registra(Genere::comando, {x, y0 + 2, w, 9}, "lampada");
        p.scrivi(p.f.b7, x + w / 2, y0 + 3, testo, acceso ? NERI : NERI + 4, Allinea::centro, -1, Genere::lettura, il);
    };
    lampada(262, 56, ROSSO, s.spia_pericolo, "PERICOLO");
    lampada(322, 62, GIALLO, s.spia_attenzione, "ATTENZIONE");
    p.riempi(390, y0 + 2, 246, 9, NERI);
    const int ic = p.registra(Genere::comando, {390, y0 + 2, 246, 9}, "display");
    p.scrivi(p.f.fos, 392, y0 + 3,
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
    palpebra(p, zpalpebra.y, s);
    p.riempi(0, zvolo.y, 640, 168, SUKHOI + 2);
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
    static constexpr double CAPACITA[5] = {2000, 1800, 2100, 2200, 1200};
    double somma = 0.0;
    for (const double kg : s.serbatoi_kg) somma += kg;
    for (int i = 0; i < 5; ++i) {
        const double cap = CAPACITA[i];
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
void cloche(Pennello& p, Rettangolo z) {
    const int x = z.x, y = z.y, cx = x + z.w / 2;
    // la legenda sta sul pavimento, a tutta larghezza: il suo «gruppo» è la fascia sotto i pannelli, senza cornice
    p.registra(Genere::gruppo, {-3, y - 3, 646, 480 - y + 6}, "");
    p.poligono({{cx - 26, 480}, {cx - 16, y + 60}, {cx + 16, y + 60}, {cx + 26, 480}}, NERI + 2);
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
        for (std::size_t k = 0; k < voci.size(); ++k) riga_y[voci[k].second] = 398 + static_cast<int>(k) * 18;
    }
    for (int i = 0; i < 7; ++i) p.disco(tasti[i].x, tasti[i].y, 2, tasti[i].colore);
    for (int i = 0; i < 7; ++i) {
        const bool sinistra = tasti[i].x <= cx;
        const int ly = riga_y[i], lx = sinistra ? 236 : 404;
        const Allinea a = sinistra ? Allinea::destra : Allinea::sinistra;
        p.linea(tasti[i].x, tasti[i].y, lx, ly + 3, NERI + 4);
        p.scrivi(p.f.cifre5, lx + (sinistra ? -4 : 4), ly + 1, std::to_string(i + 1), CREMA, a);
        p.scrivi(p.f.b7, lx + (sinistra ? -12 : 12), ly, tasti[i].testo, CREMA, a);
    }
}

// --- console (pannelli.py, f8 e f9) ---

// Davanzale del tettuccio sotto il fianco fuori, e il fondo della console
void davanzale(Pennello& p, Rettangolo mondo) {
    const int y = mondo.y + mondo.h;
    p.riempi(0, y - 12, 640, 12, SUKHOI);
    p.linea(0, y - 12, 639, y - 12, SUKHOI + 3);
    p.riempi(0, y, 640, 480 - y, NERI + 1);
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
    p.scrivi(p.f.fos, 6, z.y + 4, "EKRAN  " + testo_ekran(s), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, 6, z.y + 16, riga_volo(s, true), HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    spo15_breve(p, 470, z.y + 2, s, io);
}

// Carta (F3): come la striscia del sensore, con l'arma e il Mach
void striscia_carta(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    p.riempi(z.x, z.y, z.w, z.h, NERI);
    p.linea(z.x, z.y, z.x + z.w - 1, z.y, NERI + 3);
    const int io = p.registra(Genere::comando, z, "display");
    p.scrivi(p.f.fos, 6, z.y + 5, "EKRAN  " + testo_ekran(s), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, 6, z.y + 16, riga_volo(s, false), HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    p.scrivi(p.f.fos, 6, z.y + 27, "CARB " + intero(s.carburante_kg) + "  " + arma_scelta(s), HUD + 6, Allinea::sinistra, -1, Genere::lettura, io);
    spo15_breve(p, 470, z.y + 8, s, io);
}

// Vista alta (F2): la palpebra del frontale e sotto il bordo del pannello abbassato, con i display sempre visibili
void striscia_alta(Pennello& p, Rettangolo z, const StrumentiVolo& s) {
    palpebra(p, z.y, s);
    const int y = z.y + 12;
    p.smusso(0, y, 640, z.h - 12, SUKHOI + 4, SUKHOI, SUKHOI + 2);
    for (const int vx : {3, 634}) p.vite(vx, y + 3, SUKHOI + 5, SUKHOI, SUKHOI + 1);
    const int iv = display(p, 12, y + 8, 200, 32, "", HUD);
    p.scrivi(p.f.fos, 15, y + 12, riga_volo(s, false), HUD + 6, Allinea::sinistra, -1, Genere::lettura, iv);
    p.scrivi(p.f.fos, 15, y + 23, "G " + numero(s.nz, 1) + "  PRUA " + intero(s.prua_deg), HUD + 6, Allinea::sinistra, -1, Genere::lettura, iv);
    const int ia = display(p, 224, y + 8, 200, 32, "", AMBRA);
    p.scrivi(p.f.fos, 227, y + 12, arma_scelta(s), AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, ia);
    std::string stato = s.baie_aperte[0] || s.baie_aperte[1] ? "BAIE APERTE" : "BAIE CHIUSE";
    stato += s.carrello_giu ? "  CARR. GIÙ" : "  CARR. SU";
    if (s.flap_tacca > 0) stato += "  FLAP";
    p.scrivi(p.f.fos, 227, y + 23, stato, AMBRA + 6, Allinea::sinistra, -1, Genere::lettura, ia);
    p.riempi(450, y + 6, 184, 36, NERI + 1);
    p.cornice(449, y + 5, 186, 38, NERI + 3);
    spo15_breve(p, 458, y + 10, s, p.registra(Genere::comando, {450, y + 6, 184, 36}, "display"));
}

// I tasti di un MFD sopra e sotto l'immagine, ingranditi (vista sensore, pagine a pieno schermo). Larghi TASTO_GRANDE nelle loro colonne da 128
// (erano 80 fino alla 0.83.0); il clic vale su tutta la colonna (Cockpit::tasto_fascia)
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
    for (int i = 0; i < 5; ++i) {
        const int x = su.x + 64 + i * 128;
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

std::int64_t hash_campo(std::int64_t a, std::int64_t b) {
    const auto mul = [](std::int64_t x, std::int64_t k) {
        return static_cast<std::int64_t>(static_cast<std::uint64_t>(x) * static_cast<std::uint64_t>(k));
    };
    const std::int64_t h = mul(a, 73856093) ^ mul(b, 19349663);
    return mul(h ^ (h >> 13), 1274126177) & 0x7fffffff;
}

double modulo(double a, double b) { return a - b * std::floor(a / b); }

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
        if (const Rettangolo m = zona(vista_id, "mondo"); m.w > 0) return {254, m.y + m.h - 31, 132, 30};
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
            out.push_back({z.id, {r.x + 16, r.y + 39, 128, 90}});   // lo schermo tra le righe delle etichette
        } else if (z.id == "minacce") {
            out.push_back({"spo15", {r.x + 4, r.y + 6, 152, 80}});
            out.push_back({"firma", {r.x + 4, r.y + 90, 152, 74}});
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

int Cockpit::tasto_fascia(const Rettangolo& su, const Rettangolo& giu, int x, int y) {
    const bool sopra = y >= su.y && y < su.y + su.h, sotto = y >= giu.y && y < giu.y + giu.h;
    if ((!sopra && !sotto) || x < su.x || x >= su.x + su.w) return -1;
    const int i = (x - su.x) / 128;   // i tasti sono larghi 80 px nelle loro colonne da 128: conta tutta la colonna
    return i > 4 ? -1 : (sopra ? i : i + 5);
}

bool Cockpit::tasto_mfd(std::string_view vista_id, int x, int y, int& mfd_n, int& tasto_n) const {
    if (vista_id == "sensore") {
        tasto_n = tasto_fascia(zona(vista_id, "tasti_su"), zona(vista_id, "tasti_giu"), x, y);
        mfd_n = 1;
        return tasto_n >= 0;
    }
    for (int n = 0; n < 2; ++n) {
        const Rettangolo z = zona(vista_id, n == 0 ? "mfd_s" : "mfd_d");
        if (z.w == 0) continue;
        // il tasto (y+10 e y+146, 18×12) e la sua etichetta sullo schermo (y+28 e y+129, 11 px), con un margine
        const bool sopra = y >= z.y + 8 && y < z.y + 39, sotto = y >= z.y + 129 && y < z.y + 160;
        if (!sopra && !sotto) continue;
        for (int i = 0; i < 5; ++i) {
            const int bx = z.x + 20 + i * 25;
            if (x >= bx - 3 && x < bx + 21) {
                mfd_n = n;
                tasto_n = sopra ? i : i + 5;
                return true;
            }
        }
    }
    return false;
}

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
    disegna_calotta(p, calotta_, m, g.destra, g.giu, luce);
    // 0.78.1: la tinta del combinatore, appena percettibile. Gli stessi punti del retino del parabrezza, che dentro la lastra scendono di un
    // altro gradino di luce: nessuna trama nuova dietro le scritte, e il campo si distingue dal vetro attorno. Senza tabella di luce, niente
    if (const Rettangolo v = vetro_hud(vista_id); luce && v.w > 0) {
        p.tinta_rettangolo(v, *luce, VETRO_HUD_LUCE, VETRO_HUD_CIELO, VETRO_HUD_RETINO, m.x + m.w / 2, m);
    }
    p.senza_ritaglio();
}

Rettangolo Cockpit::vetro_hud(std::string_view vista_id) const {
    if (const Rettangolo h = zona(vista_id, "hud"); h.w > 0) return h;
    if (vista_id == "basso") {
        // guardando in basso si vedono le righe di mezzo del frontale: il vetro è quello, spostato con loro
        const Rettangolo h = zona("frontale", "hud"), m = zona(vista_id, "mondo");
        if (h.w > 0 && m.w > 0) return {h.x, h.y + m.y - FUORI_BASSO_RIGA, h.w, h.h};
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
        g.giu = std::atan((m.y + m.h / 2.0 - (h.y + h.h / 2.0)) / (m.w / 2.0 / std::tan(rad(CAMPO_MUSO / 2.0)))) * 180.0 / PI;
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
    const auto dentro = [&](const Rettangolo& r) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; };
    // i tasti sulle impugnature, che stanno sopra la guida: dove li mette manette()
    if (const Rettangolo z = zona(vista_id, "manette"); z.w > 0 && s) {
        struct Tasto {
            int x, dy, manetta;
            std::string_view id;
        };
        static constexpr Tasto TASTI[6] = {{48, 8, 0, "man_radar"}, {64, 8, 0, "man_freno"}, {48, 24, 0, "man_bengala"}, {64, 24, 0, "man_chaff"}, {92, 8, 1, "man_radio"}, {108, 8, 1, "man_campo"}};
        for (const Tasto& k : TASTI) {
            const int gy = s->postbruciatore[k.manetta] ? z.y + 38 : z.y + 160 - arr(70 * std::clamp(s->manetta[k.manetta], 0.0, 1.0));
            const Rettangolo r{z.x + k.x - 4, gy + k.dy - 4, 8, 8};
            if (dentro(r)) return {std::string(k.id), 0.0, TipoElemento::pulsante, r};
        }
    }
    for (const auto& e : tabella_0830 ? elementi_0830() : elementi()) {
        const Rettangolo z = zona(vista_id, e.zona);
        if (z.w <= 0) continue;
        const Rettangolo r = e.w > 0 ? Rettangolo{z.x + e.x, z.y + e.y, e.w, e.h} : z;
        if (!dentro(r)) continue;
        ComandoPannello c{std::string(e.id), 0.0, e.tipo, r};
        if (e.id == "manetta") c.valore = std::clamp((z.y + 183 - y) / 70.0, 0.0, 1.0);   // la sommità dell'impugnatura a y+160−70·m, alta 46
        if (e.tipo == TipoElemento::rotante) c.valore = x < r.x + r.w / 2 ? -1.0 : 1.0;
        return c;
    }
    // sotto la firma le spie a pulsante: RAD, LAS e AP; il resto si legge
    const Rettangolo f = interno(vista_id, "firma");
    if (f.w > 0) {
        for (const auto& [id, dx] : {std::pair<const char*, int>{"rad", 74}, {"las", 99}, {"ap", 124}})
            if (const Rettangolo r{f.x + dx, f.y + 52, 22, 11}; dentro(r)) return {id, 0.0, TipoElemento::pulsante, r};
        if (dentro(f)) return {"firma", 0.0, TipoElemento::strumento, f};
    }
    if (const Rettangolo k = interno(vista_id, "spo15"); k.w > 0 && dentro(k)) return {"spo15", 0.0, TipoElemento::strumento, k};
    return {};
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

std::string Cockpit::zona_ingrandibile(std::string_view vista_id, int x, int y) const {
    if (const Vista* v = vista(vista_id))
        for (const auto& z : v->zone)
            if (x >= z.r.x && y >= z.r.y && x < z.r.x + z.r.w && y < z.r.y + z.r.h && livello_massimo(vista_id, z.id) >= 2)
                return z.id;
    return {};
}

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
    std::vector<std::pair<std::string, Rettangolo>> zone;
    for (const auto& z : v->zone) zone.emplace_back(z.id, z.r);

    if (vista_id == "frontale") {
        const Rettangolo m = Z("mondo");
        p.apri_pannello("unita_hud");
        p.ritaglia(m.x, m.y, m.x + m.w, m.y + m.h);
        unita_hud(p, m.y + m.h, 0, vetro_hud(vista_id), Z("unita_hud"), &s);
        p.senza_ritaglio();
        piano_alto(p, Z("palpebra"), Z("volo"), Z("mfd_s"), Z("mfd_d"), Z("minacce"), s);
    } else if (vista_id == "alta") {
        const Rettangolo m = Z("mondo");
        p.apri_pannello("unita_hud");
        p.ritaglia(m.x, m.y, m.x + m.w, m.y + m.h);
        unita_hud(p, m.y + m.h, 0, vetro_hud(vista_id), Z("unita_hud"), &s);
        p.senza_ritaglio();
        p.apri_pannello("striscia");
        striscia_alta(p, Z("striscia"), s);
    } else if (vista_id == "fianco_s" || vista_id == "fianco_d") {
        p.apri_pannello("striscia");
        striscia_alta(p, Z("striscia"), s);
    } else if (vista_id == "sensore") {
        p.apri_pannello("tasti_su");
        tasti_sensore(p, Z("tasti_su"), Z("tasti_giu"), s);
        p.apri_pannello("striscia");
        striscia_sensore(p, Z("striscia"), s);
    } else if (vista_id == "carta") {
        p.apri_pannello("striscia");
        striscia_carta(p, Z("striscia"), s);
    } else if (vista_id == "basso") {
        // lo sguardo in basso: in alto le righe 118–180 del fuori del frontale (FUORI_BASSO_RIGA), coi montanti del vetro dell'HUD che le
        // attraversano; poi il piano alto com'è nel frontale
        const Rettangolo m = Z("mondo");
        p.riempi(0, m.y + m.h, 640, 480 - m.y - m.h, NERI + 1);
        p.ritaglia(m.x, m.y, m.x + m.w, m.y + m.h);
        unita_hud(p, 300, m.y - FUORI_BASSO_RIGA, vetro_hud(vista_id));
        p.senza_ritaglio();
        piano_alto(p, Z("palpebra"), Z("volo"), Z("mfd_s"), Z("mfd_d"), Z("minacce"), s);
        p.apri_pannello("armi");
        pannello_armi(p, Z("armi"), s);
        p.apri_pannello("motori");
        pannello_motori(p, Z("motori"), s);
        p.apri_pannello("riserva");
        pannello_riserva(p, Z("riserva"), s);
        p.apri_pannello("cloche");
        cloche(p, Z("cloche"));
    } else if (vista_id == "console_s") {
        davanzale(p, Z("mondo"));
        console_sinistra(p, zone, s);
    } else if (vista_id == "console_d") {
        davanzale(p, Z("mondo"));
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
                const double orizz = 64 + (x - 320) * pend;
                const int soglia = BAYER4[y & 3][x & 3];
                int c;
                if (y < orizz) {
                    const double fascia = std::clamp(y / orizz * 15, 0.0, 15.0);
                    const int k = std::min(static_cast<int>(fascia), 14);
                    c = CIELO + k + (soglia < (fascia - k) * 16 ? 1 : 0);
                    if (notte && y < orizz - 6 && hash_campo(x, y + 7777) % 1000 < 5) c = 7;
                } else {
                    const int fx = x / 26, fy = static_cast<int>(std::floor((y - 60) / 5.0));
                    c = tab(((fx + fy) % 3 + 3) % 3 == 0 ? 3 : 1, 8);
                    if (notte) c = luce_(3, u8(c));
                }
                riga[x] = u8(c);
            }
        }
        return;
    }
    // il fuori del frontale (tavola 3): righe dello schermo spostate per le viste alta e basso
    const int dy = vista_id == "basso" ? 118 - m.y : vista_id == "alta" ? -24 : 0;
    constexpr double CX = 320, CY = 130, FOCALE = 8 / (PI / 180.0);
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
                const double d = std::hypot(x - 470.0, ys - 46.0);
                if (d < 9 && soglia < (9 - d) * 1.2) c = CIELO + 15;
                if (d <= 2.3) c = 15;
            }
            riga[x] = u8(c);
        }
    }
}

}  // namespace prizrak
