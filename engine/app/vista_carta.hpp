#pragma once
// Una carta su un riquadro dello schermo, dentro la zona in cui ci sono i dati (nodo 14): la carta di controllo F3 e la carta di lavoro del
// briefing. Il riquadro è sempre tutto coperto: al livello 0 la zona lo riempie, ogni livello raddoppia la scala, e il centro non può
// portare fuori dalla zona. Il grigio di «qui non c'è niente» non esiste più.
//
// La carta F3 ha due riquadri (1.11.0): la zona è più larga del teatro, che è quasi quadrato. Al livello 0 il teatro intero sta in quello stretto, e
// accanto c'è il foglio del piano di volo; dal livello 1 la carta prende tutta la zona.

#include <algorithm>
#include <cmath>

#include "disposizioni.hpp"
#include "grafica/tela.hpp"

namespace prizrak {

class VistaCarta {
public:
    static constexpr int LIVELLO_MAX = 5;   // su tutto il teatro: oltre, una cella da 90 m sarebbe più di tre pixel, più grande e non più dettagliata

    VistaCarta() = default;
    VistaCarta(double x0, double y0, double x1, double y1, Rettangolo r)
        : x0_(x0), y0_(y0), x1_(x1), y1_(y1), r_(r), base_(std::min((x1 - x0) / r.w, (y1 - y0) / r.h)), cx_((x0 + x1) / 2.0), cy_((y0 + y1) / 2.0) {
        limita();
    }
    // Con due riquadri: al livello 0 il teatro ci sta tutto in `intero`, dal livello 1 la carta riempie `larga`. Stesso angolo in alto a sinistra
    VistaCarta(double x0, double y0, double x1, double y1, Rettangolo intero, Rettangolo larga)
        : x0_(x0), y0_(y0), x1_(x1), y1_(y1), r_(intero), larga_(larga), base_(std::max((x1 - x0) / intero.w, (y1 - y0) / intero.h)), cx_((x0 + x1) / 2.0), cy_((y0 + y1) / 2.0) {
        limita();
    }

    const Rettangolo& area() const { return livello_ > 0 && larga_.w > 0 ? larga_ : r_; }
    int livello() const { return livello_; }
    double scala() const { return base_ / static_cast<double>(1 << livello_); }   // metri per pixel
    double cx() const { return cx_; }
    double cy() const { return cy_; }
    bool contiene(int px, int py) const {
        const Rettangolo& r = area();
        return px >= r.x && py >= r.y && px < r.x + r.w && py < r.y + r.h;
    }

    void mondo(double px, double py, double& x, double& y) const {
        x = cx_ + (px - (area().x + area().w / 2.0)) * scala();
        y = cy_ - (py - (area().y + area().h / 2.0)) * scala();
    }
    void schermo(double x, double y, int& px, int& py) const {
        // si arrotonda contando da ORIGINE_FOGLI: una cima o un segno a matita stanno su un mezzo punto esatto, e l'arrotondamento deve
        // cadere dalla stessa parte dovunque stia il foglio sulla tela (1.8.0)
        px = ORIGINE_FOGLI_X + static_cast<int>(std::lround(area().x - ORIGINE_FOGLI_X + area().w / 2.0 + (x - cx_) / scala()));
        py = ORIGINE_FOGLI_Y + static_cast<int>(std::lround(area().y - ORIGINE_FOGLI_Y + area().h / 2.0 - (y - cy_) / scala()));
    }

    // un gradino di zoom, tenendo fermo sullo schermo il punto (px, py)
    void zoom(int verso, int px, int py) {
        const int nuovo = std::clamp(livello_ + verso, 0, LIVELLO_MAX);
        if (nuovo == livello_) return;
        double x, y;
        mondo(px + 0.5, py + 0.5, x, y);
        livello_ = nuovo;   // da qui area() può essere l'altra
        cx_ = x - (px + 0.5 - (area().x + area().w / 2.0)) * scala();
        cy_ = y + (py + 0.5 - (area().y + area().h / 2.0)) * scala();
        limita();
    }
    // la carta segue il mouse: il centro va al contrario
    void trascina(int dx, int dy) {
        cx_ -= dx * scala();
        cy_ += dy * scala();
        limita();
    }
    void centra(double x, double y) {
        cx_ = x, cy_ = y;
        limita();
    }
    // Quell'ingrandimento e quel centro: rimessi da livello(), cx() e cy() danno la stessa carta, al bit (limita() lascia com'è un centro già limitato)
    void imposta(int livello, double x, double y) {
        livello_ = std::clamp(livello, 0, LIVELLO_MAX);
        centra(x, y);
    }
    // Il livello più alto che mostra tutto il rettangolo dato, e il centro su di lui
    void adatta(double xa, double ya, double xb, double yb) {
        for (livello_ = LIVELLO_MAX; livello_ > 0; --livello_)
            if (xb - xa <= area().w * scala() && yb - ya <= area().h * scala()) break;
        centra((xa + xb) / 2.0, (ya + yb) / 2.0);
    }

private:
    void limita() {
        // il centro su un multiplo del pixel: la carta non tremola, e il fondo si ridisegna solo quando si è mossa di un pixel intero
        const double s = scala(), mx = area().w * s / 2.0, my = area().h * s / 2.0;
        cx_ = mx * 2.0 >= x1_ - x0_ ? (x0_ + x1_) / 2.0 : std::clamp(cx_, x0_ + mx, x1_ - mx);
        cy_ = my * 2.0 >= y1_ - y0_ ? (y0_ + y1_) / 2.0 : std::clamp(cy_, y0_ + my, y1_ - my);
        cx_ = std::round(cx_ / s) * s;
        cy_ = std::round(cy_ / s) * s;
    }

    double x0_ = 0.0, y0_ = 0.0, x1_ = 1.0, y1_ = 1.0;
    Rettangolo r_{0, 0, 1, 1}, larga_{0, 0, 0, 0};
    double base_ = 1.0, cx_ = 0.0, cy_ = 0.0;
    int livello_ = 0;
};

}  // namespace prizrak
