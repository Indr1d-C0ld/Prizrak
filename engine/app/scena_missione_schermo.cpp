// La proposta di SFUMATA (1.8.0, docs/14 §5.2). Su uno schermo largo almeno 2560 dove i pixel interi coprono meno del 60 % si chiede una volta sola, sopra
// il foglio degli ordini, se riempirlo. La risposta si salva e non si chiede più; tutte e due le uscite restano nelle opzioni.

#include <algorithm>
#include <cmath>
#include <string>

#include "grafica/schermo.hpp"
#include "fogli.hpp"
#include "scena_missione.hpp"
#include "tavolo.hpp"

namespace prizrak {

namespace {

// Uno schermo da tavolo visto di fronte, coi grigi delle fotografie: la cornice, e dentro il gioco grande quanto lo sarebbe davvero
void schermetto(Tela& t, const Rettangolo& r, const Rettangolo& gioco) {
    constexpr int F = tinta::FOTO;
    t.rettangolo_pieno(r.x - 3, r.y - 1, r.w + 10, r.h + 8, tinta::FOGLIO + 9);   // l'ombra sul foglio
    t.rettangolo_pieno(r.x - 6, r.y - 6, r.w + 12, r.h + 12, F + 5);
    t.linea_orizzontale(r.x - 6, r.x + r.w + 5, r.y - 6, F + 11);
    t.linea_verticale(r.x - 6, r.y - 6, r.y + r.h + 5, F + 9);
    t.linea_orizzontale(r.x - 6, r.x + r.w + 5, r.y + r.h + 5, F + 1);
    t.linea_verticale(r.x + r.w + 5, r.y - 6, r.y + r.h + 5, F + 1);
    t.cornice(r.x - 1, r.y - 1, r.w + 2, r.h + 2, F + 2);
    t.rettangolo_pieno(r.x + r.w - 8, r.y + r.h + 1, 4, 2, F + 13);               // la spia
    t.rettangolo_pieno(r.x, r.y, r.w, r.h, F);
    const auto retino = [](int x, int y, double v) { return static_cast<int>(std::floor(v + BAYER4[y & 3][x & 3] / 16.0)); };
    const int g = gioco.x, h0 = gioco.y;
    for (int y = 0; y < gioco.h; ++y)
        for (int x = 0; x < gioco.w; ++x) {
            const double u = (x + 0.5) / gioco.w, v = (y + 0.5) / gioco.h;
            const int px = g + x, py = h0 + y;
            const double terra = 0.40 + 0.025 * std::sin(u * 11.0) + 0.015 * std::sin(u * 27.0 + 1.0);
            double c;
            if (v > 0.69) c = 3.2 - 1.2 * (v - 0.69) / 0.31;                       // il pannello
            else if (v < terra) c = 9.0 + 5.5 * v / 0.4;                           // il cielo, più chiaro all'orizzonte
            else c = 8.2 - 4.5 * (v - terra) / 0.3 + 1.2 * std::sin(u * 40.0 + v * 60.0);
            const double montante = 0.20 + 0.17 * (0.62 - v);
            if (v < 0.66 && (std::abs(u - montante) < 0.013 || std::abs(1.0 - u - montante) < 0.013)) c = 3.0;
            t.pixel(px, py, static_cast<std::uint8_t>(F + std::clamp(retino(px, py, c), 1, 15)));
        }
    // i sei quadri e il vetro dell'HUD
    for (int k = 0; k < 6; ++k) {
        const int x0 = g + gioco.w * k / 6 + 2, x1 = g + gioco.w * (k + 1) / 6 - 2, y0 = h0 + gioco.h * 73 / 100, y1 = h0 + gioco.h - 3;
        t.cornice(x0, y0, x1 - x0 + 1, y1 - y0 + 1, F + 6);
        t.rettangolo_pieno(x0 + 3, y0 + 3, std::max(x1 - x0 - 5, 1), std::max(y1 - y0 - 5, 1), static_cast<std::uint8_t>(F + (k == 2 || k == 3 ? 8 : 1)));
    }
    t.cornice(g + gioco.w * 35 / 100, h0 + gioco.h * 8 / 100, gioco.w * 30 / 100, gioco.h * 50 / 100, F + 4);
}

}  // namespace

void ScenaMissione::proponi_sfumata(int w, int h) {
    if (opzioni_.sfumata_chiesta || w <= 0 || h <= 0) return;
    // chi ha già scelto SFUMATA non ha bisogno della domanda
    if (!opzioni_.uscita_nitida) {
        opzioni_.sfumata_chiesta = true;
        applica_opzioni();
        return;
    }
    proposta_w_ = w, proposta_h_ = h, proposta_riempi_ = true;
}

void ScenaMissione::rispondi_proposta(bool riempi) {
    proposta_w_ = proposta_h_ = 0;
    opzioni_.sfumata_chiesta = true;
    if (riempi) opzioni_.schermo_intero = true, opzioni_.uscita_nitida = false;
    applica_opzioni();
}

void ScenaMissione::comandi_proposta(const ComandiBanco& c) {
    if (c.volo.dir_x != 0 && dir_proposta_ == 0) proposta_riempi_ = c.volo.dir_x < 0;
    dir_proposta_ = c.volo.dir_x;
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
        if (contiene(RIEMPI, c.clic.x, c.clic.y)) return rispondi_proposta(true);
        if (contiene(LASCIA, c.clic.x, c.clic.y)) return rispondi_proposta(false);
    }
    if (c.indietro) return rispondi_proposta(false);
    if (c.conferma) rispondi_proposta(proposta_riempi_);
}

void ScenaMissione::disegna_proposta(Tela& t) {
    namespace ps = proposta_schermo;
    const Rettangolo& fo = ps::FOGLIO;
    // gli ordini restano sotto, in ombra
    for (int y = 0; y < t.altezza(); ++y) {
        std::uint8_t* riga = t.riga(y);
        for (int x = 0; x < t.larghezza(); ++x)
            if (BAYER4[y & 3][x & 3] < 7) riga[x] = static_cast<std::uint8_t>(tinta::LEGNO + 1);
    }
    fogli::foglio(t, fo, 13.8, fogli::Carta::cartoncino, 81);
    fogli::puntina(t, fo.x + 14, fo.y + 13), fogli::puntina(t, destra(fo) - 15, fo.y + 13, fogli::SMALTO_BLU);
    a14_.disegna(t, mezzo_x(fo), fo.y + 12, "LO SCHERMO", tinta::S_NERO, Allinea::centro);
    const int fattore = scala_intera(proposta_w_, proposta_h_), parte = static_cast<int>(std::lround(100.0 * uso_area(proposta_w_, proposta_h_)));
    b10_.disegna(t, mezzo_x(fo), fo.y + 34,
                 "Questo schermo è " + std::to_string(proposta_w_) + " × " + std::to_string(proposta_h_) + ". A pixel interi il gioco, " + std::to_string(fattore) + (fattore == 1 ? " volta " : " volte ") +
                     std::to_string(LARGHEZZA_TELA) + " × " + std::to_string(ALTEZZA_TELA) + ",",
                 tinta::S_NERO, Allinea::centro);
    b10_.disegna(t, mezzo_x(fo), fo.y + 50, "ne copre il " + std::to_string(parte) + " %. Come lo vuoi?", tinta::S_NERO, Allinea::centro);
    for (const bool riempi : {true, false}) {
        const Rettangolo& r = riempi ? ps::RIEMPI : ps::LASCIA;
        const bool qui = riempi == proposta_riempi_;
        if (qui) fogli::riga_scelta(t, r), t.cornice(r.x + 1, r.y + 1, r.w - 2, r.h - 2, tinta::MATITA_ROSSA);
        else t.cornice(r.x, r.y, r.w, r.h, tinta::GRAFITE + 1);
        // lo schermo in proporzione, nel posto del disegnino
        const double k = std::min(static_cast<double>(ps::SCHERMO_W) / proposta_w_, static_cast<double>(ps::SCHERMO_H) / proposta_h_);
        const int w = static_cast<int>(proposta_w_ * k), h = static_cast<int>(proposta_h_ * k);
        const Rettangolo s{r.x + (r.w - w) / 2, r.y + 16 + (ps::SCHERMO_H - h) / 2, w, h};
        const double scala = riempi ? std::min(w / static_cast<double>(LARGHEZZA_TELA), h / static_cast<double>(ALTEZZA_TELA)) : fattore * k;
        const int gw = std::min(w, static_cast<int>(std::lround(LARGHEZZA_TELA * scala))), gh = std::min(h, static_cast<int>(std::lround(ALTEZZA_TELA * scala)));
        schermetto(t, s, {s.x + (w - gw) / 2, s.y + (h - gh) / 2, gw, gh});
        b10_.disegna(t, mezzo_x(r), r.y + 174, riempi ? "SCHERMO PIENO" : "PIXEL INTERI", qui ? tinta::MATITA_ROSSA : tinta::S_NERO, Allinea::centro);
        b7_.disegna(t, mezzo_x(r), r.y + 190, riempi ? "USCITA SFUMATA: BORDI APPENA MORBIDI" : "USCITA NITIDA: CORNICE NERA ATTORNO", tinta::GRAFITE, Allinea::centro);
    }
    b7_.disegna(t, mezzo_x(fo), fo.y + fo.h - 24, "FRECCE: SCEGLI · INVIO CONFERMA · ESC LASCIA COM'È · SI CAMBIA CON F10 E NELLE OPZIONI", tinta::GRAFITE, Allinea::centro);
}

}  // namespace prizrak
