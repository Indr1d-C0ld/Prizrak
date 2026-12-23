#include "grafica/immagine.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <functional>
#include <mutex>
#include <numbers>
#include <thread>

#include "grafica/tela.hpp"

namespace prizrak {

namespace {

constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;
constexpr int BW = W / 4, BH = H / 4;          // il bagliore: un quarto della tela basta, è una cosa larga
constexpr int SOGLIA_DIVERSI = 18;             // somma dei tre canali: sotto, due colori vicini della stessa rampa non fanno un gradino da lisciare

inline int canale_r(std::uint32_t c) { return (c >> 16) & 255; }
inline int canale_g(std::uint32_t c) { return (c >> 8) & 255; }
inline int canale_b(std::uint32_t c) { return c & 255; }
inline std::uint32_t colore(int r, int g, int b) { return 0xFF000000u | (static_cast<std::uint32_t>(r) << 16) | (static_cast<std::uint32_t>(g) << 8) | static_cast<std::uint32_t>(b); }
inline int satura(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

// fra due colori; f da 0 a 256
inline std::uint32_t mescola(std::uint32_t a, std::uint32_t b, int f) {
    const std::uint32_t rb = (((a & 0xFF00FFu) * static_cast<std::uint32_t>(256 - f) + (b & 0xFF00FFu) * static_cast<std::uint32_t>(f)) >> 8) & 0xFF00FFu;
    const std::uint32_t g = (((a & 0xFF00u) * static_cast<std::uint32_t>(256 - f) + (b & 0xFF00u) * static_cast<std::uint32_t>(f)) >> 8) & 0xFF00u;
    return 0xFF000000u | rb | g;
}

// Un generatore solo per la neve dello schermo: non è quello della simulazione e non ci entra
inline std::uint32_t casuale(std::uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

// Lungo il gradino: quanto la linea vera si stacca dal confine, in pixel della tela, al punto u da 0 a 1 del tratto
inline double scarto(double u, double sx, double dx) { return u < 0.5 ? sx * (1.0 - 2.0 * u) : dx * (2.0 * u - 1.0); }

}  // namespace

// I rami che si dividono le righe dell'immagine. Solo aspetto: l'ordine non può cambiare niente, ognuno scrive le sue righe
struct Immagine::Rami {
    explicit Rami(int n) {
        for (int i = 0; i < n; ++i) fili.emplace_back([this] { lavora(); });
    }
    ~Rami() {
        {
            std::lock_guard<std::mutex> g(m);
            basta = true;
        }
        cv.notify_all();
        for (std::thread& t : fili) t.join();
    }
    void prendi() {
        for (;;) {
            const int i = prossima.fetch_add(1, std::memory_order_relaxed);
            if (i >= fette) break;
            (*compito)(i * righe / fette, (i + 1) * righe / fette);
        }
    }
    void lavora() {
        std::uint64_t visto = 0;
        for (;;) {
            {
                std::unique_lock<std::mutex> g(m);
                cv.wait(g, [&] { return basta || giro != visto; });
                if (basta) return;
                visto = giro;
                ++attivi;
            }
            prendi();
            {
                std::lock_guard<std::mutex> g(m);
                --attivi;
            }
            fine.notify_one();
        }
    }
    void dividi(int quante, const std::function<void(int, int)>& f) {
        if (fili.empty() || quante < 64) {
            f(0, quante);
            return;
        }
        {
            // chi si è svegliato tardi per il giro di prima guarda ancora questi numeri: si cambiano quando è uscito. Fino alla 1.7.0 si contavano le
            // fette finite, e un ramo in ritardo poteva finirne una fra i due azzeramenti: il conto non tornava più e il gioco restava ad aspettare
            std::unique_lock<std::mutex> g(m);
            fine.wait(g, [&] { return attivi == 0; });
            compito = &f;
            righe = quante;
            fette = static_cast<int>(fili.size() + 1) * 4;
            prossima.store(0);
            ++giro;
        }
        cv.notify_all();
        prendi();
        // qui le fette sono finite o in mano a un ramo attivo
        std::unique_lock<std::mutex> g(m);
        fine.wait(g, [&] { return attivi == 0; });
    }
    std::vector<std::thread> fili;
    std::mutex m;
    std::condition_variable cv, fine;
    const std::function<void(int, int)>* compito = nullptr;
    int righe = 0, fette = 0, attivi = 0;
    std::atomic<int> prossima{0};
    std::uint64_t giro = 0;
    bool basta = false;
};

void OpzioniImmagine::scegli_tubo(int t) {
    tubo = std::clamp(t, 0, N_TUBI - 1);
    if (tubo == a_mano) return;
    const auto valori = [this](int mt, int f, double ri, double ma, double cu, double ba, double pe, double sb, double co, double vi, double ru, double in) {
        maschera_tipo = mt, fosfori = f, righe = ri, maschera = ma, curvatura = cu, bagliore = ba, persistenza = pe, sbavatura = sb, convergenza = co, vignetta = vi, rumore = ru, instabilita = in;
    };
    switch (tubo) {
        case nessuno: valori(griglia, a_colori, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0); break;
        // il monitor da scrivania a 31 kHz: la riga si vede appena, il fosforo è corto, l'immagine è ferma
        case vga: valori(griglia, a_colori, 0.3, 0.3, 0.2, 0.2, 0.1, 0, 0.1, 0.2, 0, 0); break;
        case svga: valori(griglia, a_colori, 0.1, 0.2, 0.1, 0.1, 0.1, 0, 0, 0.1, 0, 0); break;
        // il televisore di casa, da cavo: il colore sbava e le righe sono larghe
        case tv_composito: valori(triadi, a_colori, 0.6, 0.5, 0.5, 0.4, 0.3, 0.6, 0.3, 0.4, 0.1, 0.1); break;
        case tv_antenna: valori(fessure, a_colori, 0.6, 0.5, 0.6, 0.5, 0.3, 0.9, 0.4, 0.5, 0.4, 0.4); break;
        case verdi: valori(griglia, fosfori_verdi, 0.4, 0, 0.2, 0.4, 0.6, 0, 0, 0.3, 0, 0); break;
        case ambra: valori(griglia, fosfori_ambra, 0.4, 0, 0.2, 0.4, 0.5, 0, 0, 0.3, 0, 0); break;
        default: break;
    }
}

bool OpzioniImmagine::schermo() const {
    return fosfori != a_colori || righe > 0 || maschera > 0 || curvatura > 0 || bagliore > 0 || persistenza > 0 || sbavatura > 0 || convergenza > 0 || vignetta > 0 || rumore > 0 || instabilita > 0;
}

Immagine::Immagine() : diverso_(65536, 0) {
    const int n = std::clamp(static_cast<int>(std::thread::hardware_concurrency()) - 1, 0, 5);
    rami_ = std::make_unique<Rami>(n);
}
Immagine::~Immagine() = default;

void Immagine::curva(double curvatura, double& u, double& v) {
    const double c = 0.11 * curvatura * (u * u + v * v);
    const double f = (1.0 + c) * (1.0 + 0.012 * curvatura);   // appena più stretta, così il tubo si vede intero
    u *= f, v *= f;
}

void Immagine::prepara_colori(const std::uint32_t* lut, const OpzioniImmagine& o) {
    if (std::memcmp(lut, lut_grezza_, sizeof lut_grezza_) != 0) {
        std::memcpy(lut_grezza_, lut, sizeof lut_grezza_);
        // chi è diverso da chi lo si guarda sui colori veri, non sugli indici: due indici possono essere quasi lo stesso colore
        for (int a = 0; a < 256; ++a)
            for (int b = 0; b < 256; ++b) {
                const int d = std::abs(canale_r(lut[a]) - canale_r(lut[b])) + std::abs(canale_g(lut[a]) - canale_g(lut[b])) + std::abs(canale_b(lut[a]) - canale_b(lut[b]));
                diverso_[static_cast<std::size_t>(a) << 8 | static_cast<std::size_t>(b)] = d >= SOGLIA_DIVERSI;
            }
    }
    for (int i = 0; i < 256; ++i) {
        const std::uint32_t c = lut[i];
        if (o.fosfori == OpzioniImmagine::a_colori) {
            colori_[i] = c;
            continue;
        }
        const int l = (77 * canale_r(c) + 150 * canale_g(c) + 29 * canale_b(c)) >> 8;
        switch (o.fosfori) {
            case OpzioniImmagine::fosfori_verdi: colori_[i] = colore(l * 20 / 100, l, l * 35 / 100); break;
            case OpzioniImmagine::fosfori_ambra: colori_[i] = colore(l, l * 68 / 100, l * 10 / 100); break;
            default: colori_[i] = colore(l, l, l * 94 / 100); break;
        }
    }
}

void Immagine::sorgente(const std::uint8_t* indici, const OpzioniImmagine& o) {
    fonte_.resize(static_cast<std::size_t>(W) * H);
    rami_->dividi(H, [&](int y0, int y1) {
        std::vector<int> yy, ii, qq, somma;
        if (o.sbavatura > 0) yy.resize(W), ii.resize(W), qq.resize(W), somma.resize(W + 1);
        for (int y = y0; y < y1; ++y) {
            std::uint32_t* d = &fonte_[static_cast<std::size_t>(y) * W];
            const std::uint8_t* s = indici + static_cast<std::size_t>(y) * W;
            for (int x = 0; x < W; ++x) d[x] = colori_[s[x]];
            if (o.sbavatura > 0) {
                // Il segnale composito: il colore passa da una banda stretta e sbava di lato, la luce fa un'eco sui bordi, e dove cambia in fretta si colora un poco
                for (int x = 0; x < W; ++x) {
                    const int r = canale_r(d[x]), g = canale_g(d[x]), b = canale_b(d[x]);
                    yy[x] = 77 * r + 150 * g + 29 * b;
                    ii[x] = 153 * r - 70 * g - 83 * b;
                    qq[x] = 54 * r - 134 * g + 80 * b;
                }
                const auto sfoca = [&](std::vector<int>& v, int raggio) {
                    somma[0] = 0;
                    for (int x = 0; x < W; ++x) somma[x + 1] = somma[x] + v[x];
                    for (int x = 0; x < W; ++x) {
                        const int a = std::max(x - raggio, 0), b = std::min(x + raggio + 1, W);
                        v[x] = (somma[b] - somma[a]) / (b - a);
                    }
                };
                const int fase = (y + static_cast<int>(fotogramma_ & 1)) * 2;
                const std::vector<int> y_prima = yy;
                sfoca(yy, 1);
                sfoca(ii, 1 + static_cast<int>(o.sbavatura * 3.0));
                sfoca(qq, 2 + static_cast<int>(o.sbavatura * 6.0));
                const int eco = static_cast<int>(o.sbavatura * 90.0);
                const int arcobaleno = static_cast<int>(o.sbavatura * 28.0);
                static constexpr int ONDA[4] = {1, 0, -1, 0};
                for (int x = 0; x < W; ++x) {
                    const int alto = y_prima[x] - yy[x];
                    const int l = yy[x] + (alto * eco >> 8) + (o.sbavatura < 0.5 ? alto >> 1 : 0);
                    const int i = ii[x] + (alto * arcobaleno >> 8) * ONDA[(x + fase) & 3];
                    const int q = qq[x] + (alto * arcobaleno >> 8) * ONDA[(x + fase + 1) & 3];
                    d[x] = colore(satura((l + (245 * i >> 8) + (159 * q >> 8)) >> 8), satura((l - (70 * i >> 8) - (166 * q >> 8)) >> 8), satura((l - (283 * i >> 8) + (436 * q >> 8)) >> 8));
                }
            }
            if (o.rumore > 0) {
                std::uint32_t seme = static_cast<std::uint32_t>(y + 1) * 2654435761u ^ static_cast<std::uint32_t>(fotogramma_ * 40503u + 1u);
                const int ampiezza = static_cast<int>(o.rumore * 64.0);
                for (int x = 0; x < W; ++x) {
                    const int n = static_cast<int>(casuale(seme) & 255u) * (2 * ampiezza + 1) / 256 - ampiezza;
                    d[x] = colore(satura(canale_r(d[x]) + n), satura(canale_g(d[x]) + n), satura(canale_b(d[x]) + n));
                }
            }
        }
    });
    if (o.persistenza > 0) {
        fosforo_.resize(fonte_.size(), 0xFF000000u);
        const int resta = static_cast<int>(o.persistenza * 225.0);
        rami_->dividi(H, [&](int y0, int y1) {
            for (std::size_t i = static_cast<std::size_t>(y0) * W; i < static_cast<std::size_t>(y1) * W; ++i) {
                const std::uint32_t c = fonte_[i], p = fosforo_[i];
                const std::uint32_t q = colore(std::max(canale_r(c), canale_r(p) * resta >> 8), std::max(canale_g(c), canale_g(p) * resta >> 8), std::max(canale_b(c), canale_b(p) * resta >> 8));
                fosforo_[i] = q;
                fonte_[i] = q;
            }
        });
    } else if (!fosforo_.empty()) {
        fosforo_.clear();
    }
}

// Il retino del gioco è il Bayer 4×4, legato allo schermo: lì ogni pixel è uguale a quelli a 4 pixel di distanza, nei due versi. Un gradino no: a 4 pixel il confine si è già spostato.
// Così si riconosce il retino di qualunque livello, anche quelli che fanno diagonali e sembrano linee. Al suo orlo manca un lato: lì basta un lato per verso, ma attaccato al retino vero.
// E un puntino isolato non è mai un gradino. La sola eccezione è una linea sottile a 45°: due vicini in diagonale, da parti opposte
void Immagine::segna_retino(const std::uint8_t* s) {
    retino_.assign(static_cast<std::size_t>(W) * H, 0);
    const auto uguali = [&](std::size_t a, std::size_t b) { return !diverso_[static_cast<std::size_t>(s[a]) << 8 | s[b]]; };
    std::vector<std::uint8_t> un_lato(retino_.size(), 0);
    rami_->dividi(H, [&](int r0, int r1) {
        for (int y = r0; y < r1; ++y)
            for (int x = 0; x < W; ++x) {
                const std::size_t i = static_cast<std::size_t>(y) * W + x;
                // deve cambiare qualcosa qui attorno, e nei due versi: una riga o una colonna dritte non sono un retino
                bool cambia_x = false, cambia_y = false;
                if (x > 0 && !uguali(i, i - 1)) cambia_x = true;
                if (x + 1 < W && !uguali(i, i + 1)) cambia_x = true;
                if (y > 0 && !uguali(i, i - W)) cambia_y = true;
                if (y + 1 < H && !uguali(i, i + W)) cambia_y = true;
                if (!cambia_x && !cambia_y) continue;
                const bool sx = x >= 4 && uguali(i, i - 4), dx = x + 4 < W && uguali(i, i + 4), su = y >= 4 && uguali(i, i - 4 * static_cast<std::size_t>(W)), giu = y + 4 < H && uguali(i, i + 4 * static_cast<std::size_t>(W));
                if (sx && dx && su && giu) retino_[i] = 1;
                else if ((sx || dx) && (su || giu)) un_lato[i] = 1;
                if (x < 1 || x + 1 >= W || y < 1 || y + 1 >= H) continue;
                // il puntino isolato
                const std::uint8_t* c = s + i;
                const std::size_t q = static_cast<std::size_t>(c[0]) << 8;
                if (!diverso_[q | c[-1]] || !diverso_[q | c[1]] || !diverso_[q | c[-W]] || !diverso_[q | c[W]]) continue;
                const bool a = !diverso_[q | c[-W - 1]], b = !diverso_[q | c[-W + 1]], c2 = !diverso_[q | c[W - 1]], d2 = !diverso_[q | c[W + 1]];
                if (!((a && d2 && !b && !c2) || (b && c2 && !a && !d2))) retino_[i] = 1;
            }
    });
    // l'orlo: due passi dentro chi ha un solo lato, se tocca il retino
    for (int passo = 0; passo < 2; ++passo) {
        std::vector<std::size_t> nuovi;
        for (int y = 1; y + 1 < H; ++y)
            for (int x = 1; x + 1 < W; ++x) {
                const std::size_t i = static_cast<std::size_t>(y) * W + x;
                if (un_lato[i] && !retino_[i] && (retino_[i - 1] || retino_[i + 1] || retino_[i - W] || retino_[i + W] || retino_[i - W - 1] || retino_[i - W + 1] || retino_[i + W - 1] || retino_[i + W + 1])) nuovi.push_back(i);
            }
        for (const std::size_t i : nuovi) retino_[i] = 1;
    }
}

// Il tratto fra due righe della tela: dove finisce, se il confine continua più su o più giù, la linea vera passa a metà del gradino.
// Un angolo di un rettangolo non continua da nessuna parte, un retino continua da tutte e due: restano come sono
void Immagine::bordi_orizzontali(const std::uint8_t* s) {
    const auto dif = [this](std::uint8_t a, std::uint8_t b) { return diverso_[static_cast<std::size_t>(a) << 8 | b] != 0; };
    const auto px = [s](int x, int y) { return s[static_cast<std::size_t>(y) * W + x]; };
    const auto punto = [this](int x, int y) { return retino_[static_cast<std::size_t>(y) * W + x] != 0; };
    // ogni confine tocca al più mezzo pixel di qua e di là: due confini vicini non si pestano, e si possono fare insieme
    rami_->dividi(H - 1, [&](int y0, int y1) {
    for (int y = y0; y < y1; ++y) {
        int x = 0;
        while (x < W) {
            const std::uint8_t a0 = px(x, y), b0 = px(x, y + 1);
            if (!dif(a0, b0) || punto(x, y) || punto(x, y + 1)) {
                ++x;
                continue;
            }
            const int x0 = x++;
            while (x < W && !dif(px(x, y), a0) && !dif(px(x, y + 1), b0) && !punto(x, y) && !punto(x, y + 1)) ++x;
            const int x1 = x;   // escluso
            const auto salto = [&](int xv) {
                if (xv < 0 || xv >= W) return 0.0;
                const bool su = y >= 1 && !dif(px(xv, y), b0) && !dif(px(xv, y - 1), a0);
                const bool giu = y + 2 < H && !dif(px(xv, y + 1), a0) && !dif(px(xv, y + 2), b0);
                return su == giu ? 0.0 : su ? 0.5 : -0.5;
            };
            const double sx = salto(x0 - 1), dx = salto(x1);
            if (sx == 0.0 && dx == 0.0) continue;
            const int yb = (y + 1) * k_;
            const double lungo = static_cast<double>(x1 - x0) * k_;
            for (int X = x0 * k_; X < x1 * k_; ++X) {
                const double d = scarto((X + 0.5 - x0 * k_) / lungo, sx, dx) * k_;
                const int xs = X / k_;
                const std::uint32_t a = fonte_[static_cast<std::size_t>(y) * W + xs], b = fonte_[static_cast<std::size_t>(y + 1) * W + xs];
                if (d > 0) {
                    const double confine = yb - d;
                    for (int R = static_cast<int>(std::floor(confine)); R < yb; ++R)
                        grande_[static_cast<std::size_t>(R) * w_ + X] = mescola(a, b, static_cast<int>(std::clamp(R + 1 - confine, 0.0, 1.0) * 256.0));
                } else if (d < 0) {
                    const double confine = yb - d;
                    for (int R = yb; R < std::ceil(confine); ++R)
                        grande_[static_cast<std::size_t>(R) * w_ + X] = mescola(b, a, static_cast<int>(std::clamp(confine - R, 0.0, 1.0) * 256.0));
                }
            }
        }
    }
    });
}

void Immagine::bordi_verticali(const std::uint8_t* s) {
    const auto dif = [this](std::uint8_t a, std::uint8_t b) { return diverso_[static_cast<std::size_t>(a) << 8 | b] != 0; };
    const auto px = [s](int x, int y) { return s[static_cast<std::size_t>(y) * W + x]; };
    const auto punto = [this](int x, int y) { return retino_[static_cast<std::size_t>(y) * W + x] != 0; };
    rami_->dividi(W - 1, [&](int c0, int c1) {
    for (int x = c0; x < c1; ++x) {
        int y = 0;
        while (y < H) {
            const std::uint8_t a0 = px(x, y), b0 = px(x + 1, y);
            if (!dif(a0, b0) || punto(x, y) || punto(x + 1, y)) {
                ++y;
                continue;
            }
            const int y0 = y++;
            while (y < H && !dif(px(x, y), a0) && !dif(px(x + 1, y), b0) && !punto(x, y) && !punto(x + 1, y)) ++y;
            const int y1 = y;
            const auto salto = [&](int yv) {
                if (yv < 0 || yv >= H) return 0.0;
                const bool su = x >= 1 && !dif(px(x, yv), b0) && !dif(px(x - 1, yv), a0);
                const bool giu = x + 2 < W && !dif(px(x + 1, yv), a0) && !dif(px(x + 2, yv), b0);
                return su == giu ? 0.0 : su ? 0.5 : -0.5;
            };
            const double sx = salto(y0 - 1), dx = salto(y1);
            if (sx == 0.0 && dx == 0.0) continue;
            const int xb = (x + 1) * k_;
            const double lungo = static_cast<double>(y1 - y0) * k_;
            for (int Y = y0 * k_; Y < y1 * k_; ++Y) {
                const double d = scarto((Y + 0.5 - y0 * k_) / lungo, sx, dx) * k_;
                const int ys = Y / k_;
                const std::uint32_t a = fonte_[static_cast<std::size_t>(ys) * W + x], b = fonte_[static_cast<std::size_t>(ys) * W + x + 1];
                std::uint32_t* riga = &grande_[static_cast<std::size_t>(Y) * w_];
                if (d > 0) {
                    const double confine = xb - d;
                    for (int R = static_cast<int>(std::floor(confine)); R < xb; ++R) riga[R] = mescola(a, b, static_cast<int>(std::clamp(R + 1 - confine, 0.0, 1.0) * 256.0));
                } else if (d < 0) {
                    const double confine = xb - d;
                    for (int R = xb; R < std::ceil(confine); ++R) riga[R] = mescola(b, a, static_cast<int>(std::clamp(confine - R, 0.0, 1.0) * 256.0));
                }
            }
        }
    }
    });
}

void Immagine::ingrandisci(const std::uint8_t* indici, const OpzioniImmagine& o) {
    grande_.resize(static_cast<std::size_t>(w_) * h_);
    rami_->dividi(H, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            std::uint32_t* d = &grande_[static_cast<std::size_t>(y) * k_ * w_];
            const std::uint32_t* s = &fonte_[static_cast<std::size_t>(y) * W];
            if (k_ == 1) {
                std::memcpy(d, s, W * sizeof(std::uint32_t));
                continue;
            }
            std::uint32_t* q = d;
            for (int x = 0; x < W; ++x)
                for (int j = 0; j < k_; ++j) *q++ = s[x];
            for (int r = 1; r < k_; ++r) std::memcpy(d + static_cast<std::size_t>(r) * w_, d, static_cast<std::size_t>(w_) * sizeof(std::uint32_t));
        }
    });
    if (o.bordi_lisci && k_ > 1) {
        segna_retino(indici);
        bordi_orizzontali(indici);
        bordi_verticali(indici);
    }
}

void Immagine::calcola_bagliore() {
    bagliore_.assign(static_cast<std::size_t>(BW) * BH * 3, 0);
    appoggio_.assign(bagliore_.size(), 0);
    rami_->dividi(BH, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y)
            for (int x = 0; x < BW; ++x) {
                int r = 0, g = 0, b = 0;
                for (int j = 0; j < 4; ++j) {
                    const std::uint32_t* s = &fonte_[static_cast<std::size_t>(y * 4 + j) * W + x * 4];
                    for (int i = 0; i < 4; ++i) {
                        // a splendere è quel che è molto chiaro: un cielo chiaro non deve lattare tutta l'immagine e coprire l'HUD
                        const int cr = std::max(canale_r(s[i]) - 150, 0), cg = std::max(canale_g(s[i]) - 150, 0), cb = std::max(canale_b(s[i]) - 150, 0);
                        r += cr * cr >> 6, g += cg * cg >> 6, b += cb * cb >> 6;
                    }
                }
                std::uint16_t* d = &bagliore_[(static_cast<std::size_t>(y) * BW + x) * 3];
                d[0] = static_cast<std::uint16_t>(r >> 4), d[1] = static_cast<std::uint16_t>(g >> 4), d[2] = static_cast<std::uint16_t>(b >> 4);
            }
    });
    // due passate di sfocatura a scatola, nei due versi
    for (int passata = 0; passata < 2; ++passata) {
        rami_->dividi(BH, [&](int y0, int y1) {
            for (int y = y0; y < y1; ++y)
                for (int c = 0; c < 3; ++c) {
                    int s = 0;
                    for (int x = -3; x <= 3; ++x) s += bagliore_[(static_cast<std::size_t>(y) * BW + std::clamp(x, 0, BW - 1)) * 3 + c];
                    for (int x = 0; x < BW; ++x) {
                        appoggio_[(static_cast<std::size_t>(y) * BW + x) * 3 + c] = static_cast<std::uint16_t>(s / 7);
                        s += bagliore_[(static_cast<std::size_t>(y) * BW + std::min(x + 4, BW - 1)) * 3 + c] - bagliore_[(static_cast<std::size_t>(y) * BW + std::max(x - 3, 0)) * 3 + c];
                    }
                }
        });
        rami_->dividi(BW, [&](int x0, int x1) {
            for (int x = x0; x < x1; ++x)
                for (int c = 0; c < 3; ++c) {
                    int s = 0;
                    for (int y = -3; y <= 3; ++y) s += appoggio_[(static_cast<std::size_t>(std::clamp(y, 0, BH - 1)) * BW + x) * 3 + c];
                    for (int y = 0; y < BH; ++y) {
                        bagliore_[(static_cast<std::size_t>(y) * BW + x) * 3 + c] = static_cast<std::uint16_t>(s / 7);
                        s += appoggio_[(static_cast<std::size_t>(std::min(y + 4, BH - 1)) * BW + x) * 3 + c] - appoggio_[(static_cast<std::size_t>(std::max(y - 3, 0)) * BW + x) * 3 + c];
                    }
                }
        });
    }
}

// Si somma alla misura della tela, prima di ingrandire: è una cosa larga, e così costa un nono
void Immagine::aggiungi_bagliore(double forza) {
    const int f = static_cast<int>(forza * 256.0);
    rami_->dividi(H, [&](int y0, int y1) {
        std::vector<int> riga(static_cast<std::size_t>(BW + 1) * 3);
        for (int y = y0; y < y1; ++y) {
            const double py = (y + 0.5) / 4.0 - 0.5;
            const int a = std::clamp(static_cast<int>(std::floor(py)), 0, BH - 1), b = std::min(a + 1, BH - 1);
            const int fy = std::clamp(static_cast<int>((py - a) * 256.0), 0, 256);
            for (int x = 0; x < BW; ++x)
                for (int c = 0; c < 3; ++c) riga[static_cast<std::size_t>(x) * 3 + c] = (bagliore_[(static_cast<std::size_t>(a) * BW + x) * 3 + c] * (256 - fy) + bagliore_[(static_cast<std::size_t>(b) * BW + x) * 3 + c] * fy) >> 8;
            for (int c = 0; c < 3; ++c) riga[static_cast<std::size_t>(BW) * 3 + c] = riga[static_cast<std::size_t>(BW - 1) * 3 + c];
            std::uint32_t* d = &fonte_[static_cast<std::size_t>(y) * W];
            for (int x = 0; x < W; ++x) {
                const int i = x >> 2, fx = (x & 3) * 64;
                const int* p = &riga[static_cast<std::size_t>(i) * 3];
                const int r = (p[0] * (256 - fx) + p[3] * fx) >> 8, g = (p[1] * (256 - fx) + p[4] * fx) >> 8, bl = (p[2] * (256 - fx) + p[5] * fx) >> 8;
                d[x] = colore(satura(canale_r(d[x]) + (r * f >> 8)), satura(canale_g(d[x]) + (g * f >> 8)), satura(canale_b(d[x]) + (bl * f >> 8)));
            }
        }
    });
}

void Immagine::trema_e_converge(const OpzioniImmagine& o) {
    const double t = static_cast<double>(fotogramma_) / 60.0;
    const int conv = o.convergenza > 0 ? std::max(1, static_cast<int>(std::lround(o.convergenza * k_ * 0.7))) : 0;
    rami_->dividi(H, [&](int y0, int y1) {
        std::vector<std::uint32_t> copia(static_cast<std::size_t>(w_));
        for (int y = y0; y < y1; ++y) {
            int sposta = 0;
            if (o.instabilita > 0) {
                const double a = o.instabilita * k_;
                sposta = static_cast<int>(std::lround(a * (0.9 * std::sin(t * 2.7 + y * 0.021) + 0.45 * std::sin(t * 19.0 + y * 0.31))));
                // una fascia che ogni tanto scorre in su e strappa
                const double fascia = std::fmod(t * 37.0, static_cast<double>(H) * 1.6);
                if (std::abs(y - fascia) < 7.0) sposta += static_cast<int>(a * 3.0);
            }
            if (sposta == 0 && conv == 0) continue;
            for (int r = 0; r < k_; ++r) {
                std::uint32_t* d = &grande_[static_cast<std::size_t>(y * k_ + r) * w_];
                std::memcpy(copia.data(), d, static_cast<std::size_t>(w_) * sizeof(std::uint32_t));
                for (int X = 0; X < w_; ++X) {
                    const int xg = std::clamp(X - sposta, 0, w_ - 1), xr = std::clamp(xg - conv, 0, w_ - 1), xb = std::clamp(xg + conv, 0, w_ - 1);
                    d[X] = colore(canale_r(copia[xr]), canale_g(copia[xg]), canale_b(copia[xb]));
                }
            }
        }
    });
}

void Immagine::righe_e_maschera(const OpzioniImmagine& o) {
    // La riga vera è più luminosa al centro: fra due righe il buio. Con k = 2 una riga sì e una no, come sul monitor raddoppiato
    std::vector<double> luce_riga(static_cast<std::size_t>(k_), 1.0);
    if (o.righe > 0) {
        const int centro = (k_ - 1) / 2;
        for (int j = 0; j < k_; ++j) {
            const double d = std::abs(j - centro) / static_cast<double>(k_);
            luce_riga[static_cast<std::size_t>(j)] = 1.0 - o.righe * (1.0 - std::exp(-(d * d) / (0.3 * 0.3)));
        }
    }
    double media = 0.0;
    for (const double l : luce_riga) media += l;
    media /= k_;
    const double scuro = 1.0 - o.maschera * 0.7;
    const double media_maschera = (1.0 + 2.0 * scuro) / 3.0;
    // Riportare su quel che righe e maschera tolgono, finché non satura: sul tubo vero il cannone spinge di più
    const double guadagno = std::min(1.0 / (media * media_maschera), 1.4);
    rami_->dividi(h_, [&](int y0, int y1) {
        for (int Y = y0; Y < y1; ++Y) {
            const int l = static_cast<int>(luce_riga[static_cast<std::size_t>(Y % k_)] * guadagno * 256.0);
            int m[6][3];
            for (int f = 0; f < 6; ++f) {
                int fase = f % 3;
                double buio = 1.0;
                if (o.maschera > 0) {
                    if (o.maschera_tipo == OpzioniImmagine::triadi) fase = (f + (Y % 2)) % 3;
                    if (o.maschera_tipo == OpzioniImmagine::fessure && Y % 4 == (f / 3 ? 2 : 0)) buio = scuro;
                }
                for (int c = 0; c < 3; ++c) m[f][c] = static_cast<int>(l * buio * (o.maschera > 0 ? (c == fase ? 1.0 : scuro) : 1.0));
            }
            std::uint32_t* d = &grande_[static_cast<std::size_t>(Y) * w_];
            for (int X = 0, f = 0; X < w_; ++X, f = f == 5 ? 0 : f + 1) {
                const int* q = m[f];
                const std::uint32_t c = d[X];
                d[X] = colore(satura(canale_r(c) * q[0] >> 8), satura(canale_g(c) * q[1] >> 8), satura(canale_b(c) * q[2] >> 8));
            }
        }
    });
}

void Immagine::vetro(const OpzioniImmagine& o) {
    if (k_mappa_ != k_ || curvatura_mappa_ != o.curvatura || vignetta_mappa_ != o.vignetta) {
        k_mappa_ = k_, curvatura_mappa_ = o.curvatura, vignetta_mappa_ = o.vignetta;
        mappa_.resize(static_cast<std::size_t>(w_) * h_);
        rami_->dividi(h_, [&](int y0, int y1) {
            for (int Y = y0; Y < y1; ++Y)
                for (int X = 0; X < w_; ++X) {
                    double u = 2.0 * (X + 0.5) / w_ - 1.0, v = 2.0 * (Y + 0.5) / h_ - 1.0;
                    const double r2 = u * u + v * v;
                    double luce = std::clamp(1.0 - o.vignetta * 0.75 * r2 * r2 * 0.5 - o.vignetta * 0.25 * r2 * 0.5, 0.0, 1.0);
                    if (o.curvatura > 0) curva(o.curvatura, u, v);
                    const double sx = (u + 1.0) * 0.5 * w_ - 0.5, sy = (v + 1.0) * 0.5 * h_ - 0.5;
                    Punto& p = mappa_[static_cast<std::size_t>(Y) * w_ + X];
                    p.dentro = 0;
                    const bool fuori = o.curvatura > 0 && (std::abs(u) >= 1.0 || std::abs(v) >= 1.0);
                    if (fuori) continue;
                    // gli angoli del tubo sono tondi, e il bordo sfuma
                    if (o.curvatura > 0) {
                        const double raggio = 0.07 * (0.4 + o.curvatura), ax = std::max(std::abs(u) - (1.0 - raggio), 0.0), ay = std::max(std::abs(v) - (1.0 - raggio), 0.0);
                        const double oltre = std::hypot(ax, ay) - raggio;
                        if (oltre >= 0.0) continue;
                        luce *= std::clamp(-oltre / 0.012, 0.0, 1.0);
                    }
                    const int ix = std::clamp(static_cast<int>(std::floor(sx)), 0, w_ - 2), iy = std::clamp(static_cast<int>(std::floor(sy)), 0, h_ - 2);
                    p.da = iy * w_ + ix;
                    p.fx = static_cast<std::uint8_t>(std::clamp((sx - ix) * 255.0, 0.0, 255.0));
                    p.fy = static_cast<std::uint8_t>(std::clamp((sy - iy) * 255.0, 0.0, 255.0));
                    p.luce = static_cast<std::uint8_t>(luce * 255.0);
                    p.dentro = 1;
                }
        });
    }
    curvo_.resize(grande_.size());
    const bool piega = o.curvatura > 0;
    rami_->dividi(h_, [&](int y0, int y1) {
        for (int Y = y0; Y < y1; ++Y) {
            const Punto* p = &mappa_[static_cast<std::size_t>(Y) * w_];
            std::uint32_t* d = &curvo_[static_cast<std::size_t>(Y) * w_];
            for (int X = 0; X < w_; ++X, ++p) {
                if (!p->dentro) {
                    d[X] = 0xFF000000u;
                    continue;
                }
                std::uint32_t c;
                if (piega) {
                    const std::uint32_t* s = &grande_[static_cast<std::size_t>(p->da)];
                    c = mescola(mescola(s[0], s[1], p->fx + (p->fx >> 7)), mescola(s[w_], s[w_ + 1], p->fx + (p->fx >> 7)), p->fy + (p->fy >> 7));
                } else {
                    c = grande_[static_cast<std::size_t>(Y) * w_ + X];
                }
                const int l = p->luce + 1;
                d[X] = colore(canale_r(c) * l >> 8, canale_g(c) * l >> 8, canale_b(c) * l >> 8);
            }
        }
    });
}

void Immagine::elabora(const std::uint8_t* indici, const std::uint32_t* lut, const OpzioniImmagine& o, int k) {
    k_ = std::clamp(k, 1, 8);
    w_ = W * k_, h_ = H * k_;
    ++fotogramma_;
    prepara_colori(lut, o);
    sorgente(indici, o);
    if (o.bagliore > 0) {
        calcola_bagliore();
        aggiungi_bagliore(o.bagliore);
    }
    ingrandisci(indici, o);
    if (o.instabilita > 0 || o.convergenza > 0) trema_e_converge(o);
    if (o.righe > 0 || o.maschera > 0) righe_e_maschera(o);
    uscita_ = grande_.data();
    if (o.curvatura > 0 || o.vignetta > 0) {
        vetro(o);
        uscita_ = curvo_.data();
    }
}

void Immagine::salva_bmp(const std::string& percorso) const {
    std::FILE* f = std::fopen(percorso.c_str(), "wb");
    if (!f) return;
    const int passo = (w_ * 3 + 3) & ~3;
    const std::uint32_t dati = static_cast<std::uint32_t>(passo) * static_cast<std::uint32_t>(h_);
    std::uint8_t t[54] = {'B', 'M'};
    const auto u32 = [&t](int at, std::uint32_t v) { for (int i = 0; i < 4; ++i) t[at + i] = static_cast<std::uint8_t>(v >> (8 * i)); };
    u32(2, 54 + dati);
    u32(10, 54);
    u32(14, 40);
    u32(18, static_cast<std::uint32_t>(w_));
    u32(22, static_cast<std::uint32_t>(h_));
    t[26] = 1, t[28] = 24;
    u32(34, dati);
    std::fwrite(t, 1, 54, f);
    std::vector<std::uint8_t> riga(static_cast<std::size_t>(passo), 0);
    for (int y = h_ - 1; y >= 0; --y) {
        const std::uint32_t* s = uscita_ + static_cast<std::size_t>(y) * w_;
        for (int x = 0; x < w_; ++x) {
            riga[static_cast<std::size_t>(x) * 3] = static_cast<std::uint8_t>(canale_b(s[x]));
            riga[static_cast<std::size_t>(x) * 3 + 1] = static_cast<std::uint8_t>(canale_g(s[x]));
            riga[static_cast<std::size_t>(x) * 3 + 2] = static_cast<std::uint8_t>(canale_r(s[x]));
        }
        std::fwrite(riga.data(), 1, riga.size(), f);
    }
    std::fclose(f);
}

}  // namespace prizrak
