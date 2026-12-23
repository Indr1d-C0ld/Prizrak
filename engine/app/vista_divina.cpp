// La vista divina del replay (visione §5.4, §10.4): la carta dall'alto al buio, i fasci dei radar che girano, le bolle di
// scoperta del Prizrak in questo istante, i lobi della firma attorno all'aereo; a destra, per ogni radar, la probabilità
// d'averlo visto almeno una volta, che sale a ogni passaggio; sotto, la linea temporale degli eventi e dei radar.

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <numbers>
#include <numeric>
#include <sstream>
#include <vector>

#include "grafica/tela.hpp"
#include "nucleo/terreno.hpp"
#include "disposizioni.hpp"
#include "scena_replay.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;
using divina::ATTESA, divina::CARTA, divina::PANNELLO, divina::STRISCE, divina::TEMPO, divina::TESTATA;
constexpr int BLOCCO_H = 46;                                                      // un radar nel pannello
constexpr double SCALA_SEGUI = 100.0;                                             // m per pixel quando la carta segue l'aereo
constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

constexpr std::uint8_t ROSSO = blocco::SPIE + 2, ROSSO_CUPO = blocco::ROSSI + 1, GIALLO = blocco::SPIE + 6, VERDE = blocco::SPIE + 10,
                       BIANCO = blocco::NERI + 7, GRIGIO = blocco::NERI + 5, SCURO = blocco::NERI + 3;
constexpr std::uint8_t BOLLA = blocco::AMBRA + 5, BOLLA_TENUE = blocco::AMBRA + 2, FASCIO = blocco::HUD + 6, LOBI = blocco::TURCHESE + 6;

std::string maiuscolo(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

// un triangolo a retino: un pixel ogni quattro, fermo sulla griglia dello schermo, così la carta si vede sotto
void retino(Tela& t, int x0, int y0, int x1, int y1, int x2, int y2, std::uint8_t c) {
    const Rettangolo& r = t.ritaglio();
    const int ya = std::max({std::min({y0, y1, y2}), r.y}), yb = std::min({std::max({y0, y1, y2}), r.y + r.h - 1});
    const auto lato = [](int xa, int ya_, int xb, int yb_, int y, double& lo, double& hi) {
        if ((ya_ <= y && yb_ > y) || (yb_ <= y && ya_ > y)) {
            const double x = xa + static_cast<double>(y - ya_) * (xb - xa) / (yb_ - ya_);
            lo = std::min(lo, x);
            hi = std::max(hi, x);
        }
    };
    for (int y = ya + (ya & 1); y <= yb; y += 2) {
        double lo = 1e9, hi = -1e9;
        lato(x0, y0, x1, y1, y, lo, hi);
        lato(x1, y1, x2, y2, y, lo, hi);
        lato(x2, y2, x0, y0, y, lo, hi);
        if (lo > hi) continue;
        int xa = std::max(static_cast<int>(std::ceil(lo)), r.x);
        xa += xa & 1;
        const int xb = std::min(static_cast<int>(std::floor(hi)), r.x + r.w - 1);
        std::uint8_t* riga = t.riga(y);
        for (int x = xa; x <= xb; x += 2) riga[x] = c;
    }
}

}  // namespace

void ScenaReplay::a_schermo(double x, double y, int& px, int& py) const {
    px = CARTA.x + CARTA.w / 2 + static_cast<int>(std::lround((x - cx_) / scala_));
    py = CARTA.y + CARTA.h / 2 - static_cast<int>(std::lround((y - cy_) / scala_));
}

void ScenaReplay::disegna_sfondo(Tela& t, double scala, double cx, double cy) {
    // il terreno al buio: rilievo in ombra dal nord-ovest, boschi verde scuro, acqua, abitati, curve ogni 100 m (ogni 200 a
    // piccola scala). Si rifà solo quando la carta si sposta di un pixel intero
    const long long kx = std::llround(cx / scala), ky = std::llround(cy / scala);
    cx_ = static_cast<double>(kx) * scala;
    cy_ = static_cast<double>(ky) * scala;
    scala_ = scala;
    if (sfondo_.empty() || scala != sfondo_scala_ || kx != sfondo_x_ || ky != sfondo_y_) {
        sfondo_.resize(static_cast<std::size_t>(CARTA.w) * CARTA.h);
        sfondo_scala_ = scala, sfondo_x_ = kx, sfondo_y_ = ky;
        const Terreno& ter = live_->volo().terreno();
        const double x0 = ter.x(0) - ter.lato() / 2, y0 = ter.y(0) + ter.lato() / 2;
        std::vector<double> quote(static_cast<std::size_t>(CARTA.w + 1) * (CARTA.h + 1));
        const double curve = scala > 120.0 ? 200.0 : 100.0;
        const auto mondo_x = [&](int px) { return cx_ + (px - CARTA.w / 2.0) * scala; };
        const auto mondo_y = [&](int py) { return cy_ - (py - CARTA.h / 2.0) * scala; };
        for (int py = 0; py <= CARTA.h; ++py)
            for (int px = 0; px <= CARTA.w; ++px) quote[static_cast<std::size_t>(py) * (CARTA.w + 1) + px] = ter.quota(mondo_x(px), mondo_y(py));
        for (int py = 0; py < CARTA.h; ++py)
            for (int px = 0; px < CARTA.w; ++px) {
                const double x = mondo_x(px), y = mondo_y(py);
                const int col = static_cast<int>((x - x0) / ter.lato()), rig = static_cast<int>((y0 - y) / ter.lato());
                std::uint8_t c = blocco::NERI;
                if (col >= 0 && rig >= 0 && col < ter.colonne() && rig < ter.righe()) {
                    const double* q = &quote[static_cast<std::size_t>(py) * (CARTA.w + 1) + px];
                    const double qa = q[0], qd = q[1], qb = q[CARTA.w + 1];
                    // ombra: il pendio verso sud-est è scuro; le rampe sono cupe, perché sopra si leggano bolle e fasci
                    const double ombra = std::clamp(1.0 + ((qa - qd) + (qa - qb)) / scala * 4.0, 0.0, 2.0);
                    const int k = static_cast<int>(ombra);
                    const int passo = (ombra - k) * 16.0 > BAYER4[py & 3][px & 3] ? k + 1 : k;
                    switch (ter.suolo_cella(col, rig)) {
                        case Suolo::latifoglie: case Suolo::conifere: c = static_cast<std::uint8_t>(blocco::HUD + std::min(passo, 1)); break;
                        case Suolo::acqua: c = blocco::TURCHESE; break;
                        case Suolo::abitato: case Suolo::industria: c = (px + py) % 2 == 0 ? static_cast<std::uint8_t>(blocco::NERI + 4) : static_cast<std::uint8_t>(blocco::NERI + 2); break;
                        default: c = static_cast<std::uint8_t>(blocco::NERI + std::min(passo, 2)); break;
                    }
                    if (static_cast<int>(qa / curve) != static_cast<int>(qd / curve) || static_cast<int>(qa / curve) != static_cast<int>(qb / curve))
                        c = blocco::NERI + 2;
                }
                sfondo_[static_cast<std::size_t>(py) * CARTA.w + px] = c;
            }
    }
    for (int py = 0; py < CARTA.h; ++py)
        std::copy_n(sfondo_.begin() + static_cast<std::ptrdiff_t>(py) * CARTA.w, CARTA.w, t.riga(CARTA.y + py) + CARTA.x);
}

std::vector<std::size_t> ScenaReplay::radar_nel_pannello(const DifesaAerea& d, const BersaglioRadar& b) const {
    // il pannello ne tiene cinque: i più vicini al Prizrak, nell'ordine dello scenario così non saltano a ogni fotogramma
    std::vector<std::size_t> v(d.radar().size());
    std::iota(v.begin(), v.end(), std::size_t{0});
    const auto distanza = [&](std::size_t i) { return std::hypot(d.radar()[i]->x() - b.x, d.radar()[i]->y() - b.y); };
    std::stable_sort(v.begin(), v.end(), [&](std::size_t p, std::size_t q) { return distanza(p) < distanza(q); });
    v.resize(std::min<std::size_t>(v.size(), 5));
    std::sort(v.begin(), v.end());
    return v;
}

void ScenaReplay::aggiorna_bolle() {
    const VoloProva& v = live_->volo();
    const DifesaAerea* d = v.difesa();
    if (!d) return;
    constexpr int RAGGI = 72;
    const std::size_t n = d->radar().size();
    if (bolle_.size() != n) {
        bolle_.assign(n, {});
        bolle_vecchie_ = true;
    }
    const BersaglioRadar b = v.bersaglio();
    if (bolle_vecchie_) {
        for (std::size_t i = 0; i < n; ++i) {
            const Radar& rd = *d->radar()[i];
            if (rd.acceso()) bolle_[i] = rd.bolla(b, v.firma(), v.terreno(), RAGGI);
            else bolle_[i].clear();
        }
        bolle_vecchie_ = false;
        return;
    }
    // cambiano piano, e in quota costano: pochi raggi a fotogramma, a turno, così nessun fotogramma paga un radar intero;
    // ferma la simulazione, ferme le bolle
    if (pausa_ || n == 0) return;
    constexpr int RAGGI_A_FOTOGRAMMA = 16;
    for (int k = 0; k < RAGGI_A_FOTOGRAMMA; ++k) {
        const std::size_t i = prossima_bolla_ / RAGGI % n;
        const int raggio = static_cast<int>(prossima_bolla_ % RAGGI);
        const Radar& rd = *d->radar()[i];
        if (!rd.acceso()) bolle_[i].clear();
        else if (bolle_[i].size() != RAGGI) bolle_[i] = rd.bolla(b, v.firma(), v.terreno(), RAGGI);
        else bolle_[i][static_cast<std::size_t>(raggio)] = rd.raggio_bolla(b, v.firma(), v.terreno(), raggio, RAGGI);
        ++prossima_bolla_;
    }
}

void ScenaReplay::disegna_bolle(Tela& t) {
    const VoloProva& v = live_->volo();
    const DifesaAerea* d = v.difesa();
    if (!d) return;
    // prima il retino del radar scelto, poi tutti i contorni: rossi quelli con la traccia
    for (int passata = 0; passata < 2; ++passata)
        for (std::size_t i = 0; i < bolle_.size() && i < d->radar().size(); ++i) {
            const Radar& rd = *d->radar()[i];
            const auto& bo = bolle_[i];
            if (bo.empty()) continue;
            const bool scelto = static_cast<int>(i) == scelto_, traccia = rd.traccia(1);
            if (passata == 0 && !scelto) continue;
            const std::uint8_t colore = passata == 0 ? (traccia ? ROSSO_CUPO : static_cast<std::uint8_t>(blocco::AMBRA + 2))
                                                     : (traccia ? ROSSO : scelto ? BOLLA : BOLLA_TENUE);
            const auto punto = [&](const Radar::RaggioBolla& q, double r, int& px, int& py) {
                a_schermo(rd.x() + r * std::sin(q.az * G), rd.y() + r * std::cos(q.az * G), px, py);
            };
            // ogni raggio è un tratto da «dentro» a «fuori»: tra due raggi pieni un settore di corona, con i due archi; dove il
            // vicino è vuoto (notch, settore, terreno) il bordo si chiude lungo il raggio
            for (std::size_t k = 0; k < bo.size(); ++k) {
                const auto& q0 = bo[k];
                const auto& q1 = bo[(k + 1) % bo.size()];
                const bool p0 = q0.r > 0.0, p1 = q1.r > 0.0;
                if (!p0 && !p1) continue;
                int ax0, ay0, ax1, ay1, bx0, by0, bx1, by1;
                punto(q0, q0.dentro, ax0, ay0);
                punto(q0, q0.r, ax1, ay1);
                punto(q1, q1.dentro, bx0, by0);
                punto(q1, q1.r, bx1, by1);
                if (p0 && p1) {
                    if (passata == 0) {
                        retino(t, ax0, ay0, ax1, ay1, bx1, by1, colore);
                        retino(t, ax0, ay0, bx1, by1, bx0, by0, colore);
                    } else {
                        t.linea(ax1, ay1, bx1, by1, colore);
                        t.linea(ax0, ay0, bx0, by0, colore);
                    }
                } else if (passata == 1) {
                    if (p0) t.linea(ax0, ay0, ax1, ay1, colore);
                    else t.linea(bx0, by0, bx1, by1, colore);
                }
            }
        }
}

void ScenaReplay::disegna_lobi(Tela& t, int px, int py) {
    // la firma come la vede il radar scelto: σ per aspetto, in scala logaritmica (0,01 m² al centro, ~40 m² al bordo),
    // girata con la prua; la tacca è il radar scelto
    const VoloProva& v = live_->volo();
    const DifesaAerea* d = v.difesa();
    constexpr int RAGGIO = 34;
    double f = 10.0, el = -5.0;
    const BersaglioRadar b = v.bersaglio();
    const double prua = v.aereo().prua();
    const Radar* rd = d && scelto_ < static_cast<int>(d->radar().size()) ? d->radar()[static_cast<std::size_t>(scelto_)].get() : nullptr;
    if (rd) {
        f = rd->dati().f_ghz;
        el = std::atan2(rd->z() - b.z, std::hypot(rd->x() - b.x, rd->y() - b.y)) / G - v.aereo().beccheggio();
    }
    int ax = 0, ay = 0, primo_x = 0, primo_y = 0;
    for (int k = 0; k < 72; ++k) {
        const double az = k * 5.0;
        const double sigma = v.firma().sigma(f, std::remainder(az, 360.0), el, b.configurazioni);
        const double l = std::clamp((std::log10(std::max(sigma, 1e-3)) + 2.0) / 3.6, 0.03, 1.0) * RAGGIO;
        const int x = px + static_cast<int>(std::lround(std::sin((prua + az) * G) * l)), y = py - static_cast<int>(std::lround(std::cos((prua + az) * G) * l));
        if (k == 0) primo_x = x, primo_y = y;
        else t.linea(ax, ay, x, y, LOBI);
        ax = x, ay = y;
    }
    t.linea(ax, ay, primo_x, primo_y, LOBI);
    if (rd) {
        const double ril = std::atan2(rd->x() - b.x, rd->y() - b.y);
        t.linea(px + static_cast<int>(std::lround(std::sin(ril) * RAGGIO)), py - static_cast<int>(std::lround(std::cos(ril) * RAGGIO)),
                px + static_cast<int>(std::lround(std::sin(ril) * (RAGGIO + 5))), py - static_cast<int>(std::lround(std::cos(ril) * (RAGGIO + 5))), BOLLA);
    }
}

void ScenaReplay::disegna_divina(Tela& t) {
    const VoloProva& v = live_->volo();
    const auto& s = v.aereo().stato();
    t.riempi(blocco::NERI);
    // la zona: tutta quella della missione, o attorno all'aereo
    const auto& lim = live_->limiti_carta();
    if (segui_) disegna_sfondo(t, SCALA_SEGUI, s.x, s.y);
    else disegna_sfondo(t, std::ceil(std::max((lim[2] - lim[0]) / CARTA.w, (lim[3] - lim[1]) / CARTA.h)), (lim[0] + lim[2]) / 2.0, (lim[1] + lim[3]) / 2.0);
    aggiorna_bolle();
    t.imposta_ritaglio(CARTA);
    disegna_bolle(t);
    int px, py, qx, qy;
    // la rotta prevista
    const auto& rotta = v.rotta();
    for (std::size_t i = 0; i < rotta.size(); ++i) {
        a_schermo(rotta[i].x, rotta[i].y, px, py);
        if (i > 0) {
            a_schermo(rotta[i - 1].x, rotta[i - 1].y, qx, qy);
            const double l = std::hypot(px - qx, py - qy);
            for (double k = 0; k < l; k += 6.0) {
                const double f0 = k / l, f1 = std::min(k + 3.0, l) / l;
                t.linea(static_cast<int>(qx + (px - qx) * f0), static_cast<int>(qy + (py - qy) * f0), static_cast<int>(qx + (px - qx) * f1),
                        static_cast<int>(qy + (py - qy) * f1), GRIGIO);
            }
        }
        t.cornice(px - 2, py - 2, 5, 5, GRIGIO);
        b7_.disegna(t, px + 5, py - 3, rotta[i].nome, GRIGIO);
    }
    // la scia di ciò che ha volato fin qui
    const auto& scia = v.scia();
    for (std::size_t i = 1; i < scia.size(); ++i) {
        a_schermo(scia[i - 1][0], scia[i - 1][1], qx, qy);
        a_schermo(scia[i][0], scia[i][1], px, py);
        t.linea(qx, qy, px, py, blocco::AMBRA + 7);
    }
    // il cielo: i voli dove sono, e quel che ne sa il centro. Un quadrato per traccia: verde col nome, giallo se si sta guardando, rosso se non si sa chi è
    for (std::size_t i = 1; i < v.bersagli_cielo().size(); ++i) {
        a_schermo(v.bersagli_cielo()[i].x, v.bersagli_cielo()[i].y, px, py);
        t.pixel(px, py, GRIGIO);
    }
    if (const QuadroRadar* q = v.quadro_militare())
        for (const TracciaQuadro& k : q->tracce()) {
            a_schermo(k.x, k.y, px, py);
            const std::uint8_t c = k.stato == Correlazione::sconosciuta ? ROSSO : k.stato == Correlazione::in_corso ? GIALLO : VERDE;
            t.cornice(px - 2, py - 2, 5, 5, c);
            if (segui_ && !k.nominativo.empty()) b7_.disegna(t, px + 5, py - 3, v.mostra(k.nominativo), c);   // 0.94: coi nomi inventati
        }
    if (const DifesaAerea* d = v.difesa()) {
        const double ora = tempo();
        std::vector<std::array<int, 2>> sigle;   // i radar di un sito stanno a pochi pixel: le sigle si mettono in colonna
        for (std::size_t i = 0; i < d->radar().size(); ++i) {
            const Radar& rd = *d->radar()[i];
            int rx, ry;
            a_schermo(rd.x(), rd.y(), rx, ry);
            // dove l'ha scoperto: una X per passaggio (gli illuminatori guardano sempre, basta il filo)
            const auto& storia = rd.storia(1);
            if (rd.dati().tipo != TipoRadar::inseguimento)
                for (const auto& p : storia)
                    if (p.scoperto) {
                        a_schermo(p.x, p.y, px, py);
                        t.linea(px - 2, py - 2, px + 2, py + 2, ROSSO);
                        t.linea(px - 2, py + 2, px + 2, py - 2, ROSSO);
                    }
            if (rd.acceso()) {
                if (rd.dati().tipo == TipoRadar::inseguimento) {
                    if (rd.emette_su(1)) {
                        a_schermo(s.x, s.y, px, py);
                        t.linea(rx, ry, px, py, ROSSO);
                    }
                } else {
                    // il fascio, con la coda che sfuma. Lungo quanto la bolla più lunga, e mai meno di 40 pixel
                    double lung = 40.0 * scala_;
                    if (i < bolle_.size())
                        for (const auto& q : bolle_[i]) lung = std::max(lung, q.r * 1.15);
                    for (int k = 3; k >= 0; --k) {
                        const double a = (rd.antenna() - k * 2.5) * G;
                        a_schermo(rd.x() + lung * std::sin(a), rd.y() + lung * std::cos(a), px, py);
                        t.linea(rx, ry, px, py, k == 0 ? FASCIO : static_cast<std::uint8_t>(blocco::HUD + 4 - k));
                    }
                }
                // il passaggio appena fatto: il filo dal radar a dove era l'aereo, con la sua Pd
                if (!storia.empty() && rd.dati().tipo != TipoRadar::inseguimento && ora - storia.back().t < 0.6) {
                    a_schermo(storia.back().x, storia.back().y, px, py);
                    t.linea(rx, ry, px, py, storia.back().scoperto ? ROSSO : GRIGIO);
                    if (static_cast<int>(i) == scelto_)
                        fosforo_.disegna(t, px + 6, py + 6, "PD " + numero(storia.back().pd, 2), storia.back().scoperto ? ROSSO : BIANCO, Allinea::sinistra, blocco::NERI);
                }
            }
            t.rettangolo_pieno(rx - 2, ry - 2, 5, 5, !rd.acceso() ? SCURO : rd.traccia(1) ? ROSSO : FASCIO);
        }
        // le sigle sopra a tutto
        for (std::size_t i = 0; i < d->radar().size(); ++i) {
            const Radar& rd = *d->radar()[i];
            int rx, ry;
            a_schermo(rd.x(), rd.y(), rx, ry);
            int sy = ry - 3;
            for (const auto& q : sigle)
                if (std::abs(q[0] - rx) < 30 && std::abs(q[1] - sy) < 9) sy = q[1] + 9;
            sigle.push_back({rx, sy});
            const bool scelto = static_cast<int>(i) == scelto_;
            b7_.disegna(t, rx + 5, sy, i < corsie_.size() ? maiuscolo(corsie_[i].nome) : rd.dati().nome, !rd.acceso() ? GRIGIO : scelto ? BOLLA : BIANCO, Allinea::sinistra, blocco::NERI);
        }
        for (const auto& m : d->missili()) {
            a_schermo(m.o.x, m.o.y, px, py);
            t.rettangolo_pieno(px - 1, py - 1, 3, 3, ROSSO);
        }
    }
    for (const auto& b : v.bombe()) {
        a_schermo(b.x, b.y, px, py);
        t.cornice(px - 2, py - 2, 5, 5, BIANCO);
    }
    // 0.83 (solo disegno): le nubi di chaff, che restano dove sono state lanciate e vanno col vento, e i bengala finché bruciano; e i missili
    // dei reparti e dei caccia del nodo 82, che qui non si vedevano
    if (v.cm_attive()) {
        int scritte = 0;
        for (const NubeCM& n : v.contromisure().nubi()) {
            a_schermo(n.x, n.y, px, py);
            t.cornice(px - 3, py - 3, 7, 7, BOLLA);
            if (scritte++ % 4 == 0) b7_.disegna(t, px + 6, py - 3, n.di_chi == 1 ? "CHAFF" : "CHAFF NATO", BOLLA, Allinea::sinistra, blocco::NERI);
        }
        for (const BengalaCM& b : v.contromisure().bengala()) {
            a_schermo(b.x, b.y, px, py);
            t.rettangolo_pieno(px - 1, py - 1, 3, 3, GIALLO);
        }
    }
    if (v.nato())
        for (const MissileNato& m : v.nato()->missili()) {
            a_schermo(m.o.x, m.o.y, px, py);
            t.rettangolo_pieno(px - 1, py - 1, 3, 3, ROSSO);
        }
    for (const auto& p : v.impatti()) {
        a_schermo(p[0], p[1], px, py);
        t.rettangolo_pieno(px - 1, py - 1, 3, 3, GIALLO);
    }
    // il Prizrak: la freccia sulla prua e i lobi della firma
    a_schermo(s.x, s.y, px, py);
    disegna_lobi(t, px, py);
    const double pr = v.aereo().prua() * G;
    t.linea(px, py, px + static_cast<int>(std::lround(std::sin(pr) * 9)), py - static_cast<int>(std::lround(std::cos(pr) * 9)), BIANCO);
    t.rettangolo_pieno(px - 1, py - 1, 3, 3, BIANCO);
    // scala
    const double km = segui_ ? 5.0 : 20.0;
    const int l = static_cast<int>(km * 1000.0 / scala_);
    t.linea_orizzontale(CARTA.x + 8, CARTA.x + 8 + l, CARTA.y + CARTA.h - 8, BIANCO);
    b7_.disegna(t, CARTA.x + 8, CARTA.y + CARTA.h - 19, numero(km, 0) + " KM", BIANCO);
    b7_.disegna(t, CARTA.x + CARTA.w - 6, CARTA.y + CARTA.h - 19, "BOLLE: PD 0,5 ORA · QUOTA " + numero(s.z, 0) + " M", GRIGIO, Allinea::destra);
    t.togli_ritaglio();
    disegna_testata(t);
    disegna_pannello(t);
    disegna_tempo(t);
    disegna_figurina_evento(t);
}

void ScenaReplay::disegna_pannello(Tela& t) {
    t.rettangolo_pieno(PANNELLO.x, PANNELLO.y, PANNELLO.w, PANNELLO.h, blocco::NERI + 1);
    t.linea_verticale(PANNELLO.x, PANNELLO.y, PANNELLO.y + PANNELLO.h - 1, SCURO);
    const VoloProva& v = live_->volo();
    const DifesaAerea* d = v.difesa();
    if (!d) return;
    const BersaglioRadar b = v.bersaglio();
    int y = PANNELLO.y + 4;
    if (d->ha_centro()) {
        std::string riga = d->nome_centro() + ": " + (d->batteria_assegnata() >= 0 ? d->nome_batteria(d->batteria_assegnata()) : d->centro_sa() ? "NESSUNA A TIRO" : "NON SA");
        b7_.disegna(t, PANNELLO.x + 6, y - 2, maiuscolo(riga), GRIGIO);
    }
    y += 8;
    for (int i = 0; i < v.quanti_centri(); ++i) {
        const QuadroRadar& q = v.quadro_del_centro(i);
        b7_.disegna(t, PANNELLO.x + 6, y - 2, maiuscolo(q.nome()) + ": " + std::to_string(q.tracce().size()) + " TR, " + std::to_string(q.quante(Correlazione::sconosciuta)) + " IGNOTE", q.quante(Correlazione::sconosciuta) > 0 ? ROSSO : GRIGIO);
        y += 8;
    }
    if (const VoliVivi* w = v.voli_vivi()) {
        // chi vola da sé attorno al Prizrak, e quante trasmissioni ci sono nell'aria adesso
        int in_aria = 0;
        if (const EtereRadio* e = v.etere())
            for (const Trasmissione& q : e->recenti())
                if (q.t0 <= v.ora_cielo() * 3600.0 && q.t1 > v.ora_cielo() * 3600.0) ++in_aria;
        b7_.disegna(t, PANNELLO.x + 6, y - 2, "VIVI " + std::to_string(w->attivi()) + "+" + std::to_string(w->pieni()) + ", RADIO " + std::to_string(in_aria) + " IN ARIA", GRIGIO);
        y += 8;
    }
    b7_.disegna(t, PANNELLO.x + 6, y, "VISTO ALMENO UNA VOLTA", GRIGIO);
    y += 12;
    for (const std::size_t i : radar_nel_pannello(*d, b)) {
        const Radar& rd = *d->radar()[i];
        const bool scelto = static_cast<int>(i) == scelto_;
        if (scelto) t.cornice(PANNELLO.x + 3, y - 2, PANNELLO.w - 6, BLOCCO_H - 2, BOLLA);
        // la probabilità cumulata: 1 − Π(1 − Pd) sui passaggi fin qui
        const auto& storia = rd.storia(1);
        double mai = 1.0;
        int scoperte = 0;
        for (const auto& p : storia) {
            mai *= 1.0 - p.pd;
            scoperte += p.scoperto ? 1 : 0;
        }
        const double cum = 1.0 - mai;
        const Passaggio ora = rd.stima(b, v.firma(), v.terreno());
        const int x = PANNELLO.x + 8;
        t.rettangolo_pieno(x, y + 1, 5, 5, !rd.acceso() ? SCURO : rd.traccia(1) ? ROSSO : blocco::NERI + 4);
        b7_.disegna(t, x + 9, y, i < corsie_.size() ? maiuscolo(corsie_[i].nome) : rd.dati().nome, rd.acceso() ? BIANCO : GRIGIO);
        std::string stato = !rd.acceso() ? "SPENTO" : !ora.visibile ? "NASCOSTO" : ora.nel_notch ? "NOTCH" : "PD " + numero(ora.pd, 2);
        const std::uint8_t cs = !rd.acceso() ? GRIGIO : !ora.visibile ? VERDE : ora.nel_notch ? VERDE : ora.pd >= 0.5 ? ROSSO : ora.pd >= 0.1 ? GIALLO : VERDE;
        fosforo_.disegna(t, PANNELLO.x + PANNELLO.w - 8, y, stato, cs, Allinea::destra);
        // la barra
        constexpr int BARRA = 136;
        t.rettangolo_pieno(x, y + 13, BARRA, 7, blocco::NERI);
        t.cornice(x, y + 13, BARRA, 7, SCURO);
        const int riempita = static_cast<int>(std::lround(cum * (BARRA - 2)));
        t.rettangolo_pieno(x + 1, y + 14, riempita, 5, cum >= 0.5 ? ROSSO : BOLLA);
        fosforo_.disegna(t, PANNELLO.x + PANNELLO.w - 8, y + 12, numero(cum * 100.0, 0) + "%", cum >= 0.5 ? ROSSO : BOLLA, Allinea::destra);
        // i passaggi, le scoperte, la distanza, la σ verso quel radar
        b7_.disegna(t, x, y + 24, std::to_string(storia.size()) + " PASS · " + std::to_string(scoperte) + " SCOP · " + numero(ora.distanza / 1000.0, 0) + " KM · " +
                                      numero(ora.sigma, ora.sigma < 1.0 ? 3 : 1) + " M²", GRIGIO);
        y += BLOCCO_H;
    }
    y += 2;
    t.linea_orizzontale(PANNELLO.x + 6, PANNELLO.x + PANNELLO.w - 7, y, SCURO);
    y += 5;
    static constexpr const char* LEGENDA[] = {"AMBRA  BOLLA DI SCOPERTA", "ROSSO  TRACCIA, SCOPERTA", "VERDE  FASCIO, TRACCIA CON NOME", "TURCHESE  LOBI DELLA FIRMA"};
    static constexpr std::uint8_t COLORI[] = {BOLLA, ROSSO, FASCIO, LOBI};
    for (std::size_t i = 0; i < std::size(LEGENDA) && y + 9 < PANNELLO.y + PANNELLO.h; ++i, y += 10) b7_.disegna(t, PANNELLO.x + 8, y, LEGENDA[i], COLORI[i]);
}

void ScenaReplay::disegna_figurina_evento(Tela& t) {
    // L'ultimo evento grave resta qualche secondo in un angolo della carta, con la sua figurina: la scena o l'icona. In grigi, perché la palette è quella della carta
    constexpr double RESTA_S = 6.0;
    constexpr int GRAVE = 60, W = 112, H = 72;
    int scelto = -1;
    for (int i = 0; i < static_cast<int>(eventi_.size()); ++i) {
        const auto& e = eventi_[static_cast<std::size_t>(i)];
        if (e.t <= tempo() && tempo() - e.t < RESTA_S && e.classe.gravita >= GRAVE) scelto = i;
    }
    if (scelto < 0) return;
    const auto& e = eventi_[static_cast<std::size_t>(scelto)];
    // il testo tutto, a capo sulle parole: il riquadro cresce verso l'alto
    std::vector<std::string> righe;
    std::string riga;
    std::istringstream parole(maiuscolo(e.testo));
    for (std::string p; parole >> p;) {
        const std::string prova = riga.empty() ? p : riga + " " + p;
        if (!riga.empty() && b7_.misura(prova) > W) {
            righe.push_back(riga);
            riga = p;
        } else {
            riga = prova;
        }
    }
    if (!riga.empty()) righe.push_back(riga);
    constexpr int H_RIGA = 9;
    const int alto_testo = 4 + static_cast<int>(righe.size()) * H_RIGA;
    const int x = CARTA.x + 6, y = CARTA.y + CARTA.h - H - alto_testo - 6;
    t.rettangolo_pieno(x - 2, y - 2, W + 4, H + alto_testo + 4, blocco::NERI);
    t.cornice(x - 2, y - 2, W + 4, H + alto_testo + 4, e.classe.gravita >= 70 ? ROSSO : BOLLA);
    if (e.classe.icona == IconaEvento::scena_aereo || e.classe.icona == IconaEvento::scena_terra) {
        if (figurina_evento_ != scelto) {
            figurina_evento_ = scelto;
            VoloProva& v = live_->volo();
            const auto& s = v.aereo().stato();
            Tela foto;
            v.fotografia_aereo(foto, {0, 0, W, H}, s.x, s.y, s.z, v.aereo().prua(), v.aereo().beccheggio(), v.aereo().rollio());
            const Palette& pal = v.palette_giorno();
            figurina_.assign(static_cast<std::size_t>(W) * H, 0);
            for (int yy = 0; yy < H; ++yy)
                for (int xx = 0; xx < W; ++xx) {
                    const auto c = pal.rgb(foto.at(xx, yy));
                    const double l = std::clamp((0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]) / 255.0, 0.0, 1.0) * 7.0;
                    figurina_[static_cast<std::size_t>(yy) * W + xx] = static_cast<std::uint8_t>(blocco::NERI + std::lround(l));
                }
        }
        for (int yy = 0; yy < H; ++yy) std::copy_n(figurina_.data() + static_cast<std::size_t>(yy) * W, W, t.riga(y + yy) + x);
    } else {
        disegna_icona(t, x, y, W, H, e.classe.icona, blocco::NERI + 1, e.classe.gravita >= 70 ? ROSSO : BOLLA);
    }
    for (std::size_t i = 0; i < righe.size(); ++i) b7_.disegna(t, x, y + H + 3 + static_cast<int>(i) * H_RIGA, righe[i], BIANCO);
}

void ScenaReplay::disegna_tempo(Tela& t) {
    t.rettangolo_pieno(TEMPO.x, TEMPO.y, TEMPO.w, TEMPO.h, blocco::NERI + 1);
    t.linea_orizzontale(TEMPO.x, TEMPO.x + TEMPO.w - 1, TEMPO.y, SCURO);
    const auto& dati = live_->missione().dati();
    const auto colonna = [&](double s) { return STRISCE.x + static_cast<int>(s / std::max(durata(), 1.0) * (STRISCE.w - 1)); };
    // l'ultimo evento accaduto
    std::string ultimo;
    for (const auto& e : eventi_)
        if (e.t <= tempo()) ultimo = dati.orologio(e.t) + "  " + maiuscolo(e.testo);
    b7_.disegna(t, 8, TEMPO.y + 4, ultimo, BIANCO);
    // i minuti, sotto le strisce; e sopra le tacche degli eventi: più alte quanto più gravi, come nel progetto 688. La nostra individuazione resta nelle strisce
    const int y_ev = STRISCE.y - 17;
    for (double m = 0.0; m <= durata(); m += 60.0) {
        const int x = colonna(m);
        t.linea_verticale(x, STRISCE.y, STRISCE.y + STRISCE.h, blocco::NERI + 2);
        if (x + 34 < STRISCE.x + STRISCE.w) b7_.disegna(t, x + 2, STRISCE.y + STRISCE.h, dati.orologio(m).substr(0, 5), GRIGIO);
    }
    std::vector<TaccaTempo> tacche;
    for (const auto& e : eventi_) {
        std::uint8_t c = GRIGIO;
        switch (e.tipo) {
            case TipoEvento::rotta: c = BIANCO; break;
            case TipoEvento::scoperta: c = BOLLA; break;
            case TipoEvento::arma: c = VERDE; break;
            case TipoEvento::minaccia: c = ROSSO; break;
            case TipoEvento::danno: c = GIALLO; break;
        }
        tacche.push_back({e.t / std::max(durata(), 1.0), c, e.classe.gravita});
    }
    disegna_tacche(t, STRISCE.x, y_ev, STRISCE.w, 15, tacche, tempo() / std::max(durata(), 1.0), SCURO, GRIGIO, BIANCO);
    // le strisce dei radar: la Pd per colonna; rosso dove l'hanno scoperto. Solo quelli che in questo volo hanno avuto una possibilità
    std::vector<std::size_t> strisce;
    for (std::size_t i = 0; i < corsie_.size(); ++i)
        if (std::any_of(corsie_[i].pd.begin(), corsie_[i].pd.end(), [](std::uint8_t k) { return k > 0; })) strisce.push_back(i);
    const int alto = strisce.empty() ? 0 : std::min(STRISCE.h / static_cast<int>(strisce.size()), 9);
    for (std::size_t riga = 0; riga < strisce.size(); ++riga) {
        const std::size_t i = strisce[riga];
        const int y = STRISCE.y + static_cast<int>(riga) * alto;
        // sette lettere: per i siti del teatro le prime tre del posto e le ultime tre del radar
        std::string sigla = maiuscolo(corsie_[i].nome);
        if (sigla.size() > 7) sigla = sigla.substr(0, 3) + " " + sigla.substr(sigla.size() - 3);
        b7_.disegna(t, 8, y + std::max(0, alto - 9) / 2, sigla, static_cast<int>(i) == scelto_ ? BOLLA : GRIGIO);
        t.rettangolo_pieno(STRISCE.x, y + 1, STRISCE.w, alto - 2, blocco::NERI);
        for (std::size_t x = 0; x < corsie_[i].pd.size(); ++x) {
            const int k = corsie_[i].pd[x];
            if (k == 0) continue;
            const std::uint8_t c = k == 6 ? ROSSO : k == 1 ? static_cast<std::uint8_t>(blocco::NERI + 2) : static_cast<std::uint8_t>(blocco::AMBRA + k - 1);
            t.linea_verticale(STRISCE.x + static_cast<int>(x), y + 1, y + alto - 2, c);
        }
    }
    // dove siamo
    const int x = colonna(tempo());
    t.linea_verticale(x, y_ev, STRISCE.y + STRISCE.h, BIANCO);
    b7_.disegna(t, 8, TEMPO.y + TEMPO.h - 11, "SPAZIO PAUSA · SINISTRA E DESTRA EVENTI · SU E GIÙ VELOCITÀ · G SCALA · M RADAR · F1–F9 COCKPIT · R RIPRENDI · ESC ESCE", GRIGIO);
}

void ScenaReplay::disegna_testata(Tela& t) {
    const int xd = TELA.w - 6;   // il margine a destra
    t.rettangolo_pieno(0, 0, TELA.w, TESTATA, blocco::NERI + 1);
    t.linea_orizzontale(0, TELA.w - 1, TESTATA - 1, SCURO);
    const auto& dati = live_->missione().dati();
    b7_.disegna(t, 6, 4, "REPLAY · " + maiuscolo(dati.nome) + " · V" + nastro_.testa.versione, BIANCO);
    const std::string vel = velocita() == 0.25 ? "×¼" : velocita() == 0.5 ? "×½" : "×" + numero(velocita(), 0);
    const std::string quando = dati.orologio(tempo()) + "  " + numero(tempo(), 0) + "/" + numero(durata(), 0) + " S  " + (pausa_ ? std::string("PAUSA") : vel);
    fosforo_.disegna(t, mezzo_x(TELA), 3, quando, pausa_ ? GIALLO : static_cast<std::uint8_t>(blocco::HUD + 6), Allinea::centro);
    if (divergenza_) b7_.disegna(t, xd, 4, "DIVERGE A " + dati.orologio(*divergenza_), ROSSO, Allinea::destra);
    else if (dati_diversi_) b7_.disegna(t, xd, 4, "ALTRI DATI, STESSO VOLO", GIALLO, Allinea::destra);
    else if (versione_diversa_) b7_.disegna(t, xd, 4, "ALTRA VERSIONE, STESSO VOLO", GIALLO, Allinea::destra);
    else if (vista_ != "divina") b7_.disegna(t, xd, 4, "F4 VISTA DIVINA · G IL PILOTA", GRIGIO, Allinea::destra);
    else b7_.disegna(t, xd, 4, "NASTRO FEDELE", VERDE, Allinea::destra);
}

void ScenaReplay::disegna_attesa(Tela& t) {
    // l'analisi all'apertura e i salti: si rigioca a tutta velocità, senza disegnare, con la sua barra
    const bool analisi = stato_ == Stato::analisi;
    const std::uint32_t meta = analisi ? nastro_.passi() : obiettivo_;
    if (analisi) t.riempi(blocco::NERI);
    constexpr int W = ATTESA.w, H = ATTESA.h, x = ATTESA.x, y = ATTESA.y;
    t.rettangolo_pieno(x, y, W, H, blocco::NERI + 1);
    t.cornice(x, y, W, H, GRIGIO);
    a14_.disegna(t, mezzo_x(ATTESA), y + 8, analisi ? "ANALISI DEL NASTRO" : "RICERCA SUL NASTRO", BIANCO, Allinea::centro);
    t.cornice(x + 16, y + 32, W - 32, 10, GRIGIO);
    const double f = meta > 0 ? static_cast<double>(analisi ? std::max(cursore_, letto_) : cursore_) / meta : 1.0;
    t.rettangolo_pieno(x + 17, y + 33, static_cast<int>(std::clamp(f, 0.0, 1.0) * (W - 34)), 8, static_cast<std::uint8_t>(blocco::HUD + 5));
}

void ScenaReplay::clic(const ClicSchermo& k) {
    // sulla linea temporale: si salta lì. Su un radar, nel pannello o sulla carta: lo si sceglie
    if (k.x >= STRISCE.x && k.x < STRISCE.x + STRISCE.w && k.y >= STRISCE.y - 12 && k.y < STRISCE.y + STRISCE.h) {
        salta(static_cast<double>(k.x - STRISCE.x) / (STRISCE.w - 1) * durata());
        return;
    }
    const DifesaAerea* d = live_->volo().difesa();
    if (!d) return;
    const int n = static_cast<int>(d->radar().size());
    if (k.x >= PANNELLO.x && k.y >= PANNELLO.y + 22) {
        const auto nel_pannello = radar_nel_pannello(*d, live_->volo().bersaglio());
        const auto i = static_cast<std::size_t>((k.y - (PANNELLO.y + 22)) / BLOCCO_H);
        if (i < nel_pannello.size()) scelto_ = static_cast<int>(nel_pannello[i]);
        return;
    }
    if (k.x < CARTA.x + CARTA.w && k.y >= CARTA.y && k.y < CARTA.y + CARTA.h)
        for (int i = 0; i < n; ++i) {
            int px, py;
            a_schermo(d->radar()[static_cast<std::size_t>(i)]->x(), d->radar()[static_cast<std::size_t>(i)]->y(), px, py);
            if (std::abs(px - k.x) <= 8 && std::abs(py - k.y) <= 8) scelto_ = i;
        }
}

}  // namespace prizrak
