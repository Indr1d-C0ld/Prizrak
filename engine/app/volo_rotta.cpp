// Il computer di bordo (nodo 9): il piano di volo che si cambia, nel briefing e in volo, e la circuitazione attorno a un punto.
// Il punto B (il bersaglio) e l'ultimo (l'uscita) restano dove sono, e un punto già passato non si tocca. In volo si passa solo
// da clic e tasti, che vanno sul nastro come tutti i comandi; il piano del briefing va nell'intestazione del nastro.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr int MAX_PUNTI = 24;
constexpr double R_MIN = 1000.0, R_MAX = 20000.0, PASSO_R = 500.0, PASSO_Q = 100.0;
}  // namespace

bool VoloProva::punto_modificabile(int i) const {
    const int n = static_cast<int>(rotta_.size());
    return i >= prossimo_ && i < n - 1 && rotta_[static_cast<std::size_t>(i)].nome != "B";
}

void VoloProva::ricalcola_tempi(int da) {
    // da quel punto in poi, a partire dall'ora del punto prima, alla velocità del piano; quelli prima non cambiano
    if (v_piano_ <= 0.0) return;
    double xp = partenza_xy_[0], yp = partenza_xy_[1], t = 0.0;
    if (da > 0) {
        const Punto& q = rotta_[static_cast<std::size_t>(da - 1)];
        xp = q.x, yp = q.y, t = std::max(q.tempo_s, 0.0);
    }
    for (std::size_t i = static_cast<std::size_t>(da); i < rotta_.size(); ++i) {
        t += std::hypot(rotta_[i].x - xp, rotta_[i].y - yp) / v_piano_;
        rotta_[i].tempo_s = t;
        xp = rotta_[i].x, yp = rotta_[i].y;
    }
}

int VoloProva::inserisci_punto(int i, double x, double y) {
    // nuovo punto all'indice i, prima di quello che c'era; col primo numero libero
    if (static_cast<int>(rotta_.size()) >= MAX_PUNTI || rotta_.empty()) {
        annota("ROTTA: TROPPI PUNTI");
        return -1;
    }
    i = std::clamp(i, prossimo_, static_cast<int>(rotta_.size()) - 1);
    std::string nome;
    for (int k = 1; nome.empty(); ++k) {
        const std::string prova = "W" + std::to_string(k);
        if (std::none_of(rotta_.begin(), rotta_.end(), [&](const Punto& p) { return p.nome == prova; })) nome = prova;
    }
    int id = 0;
    for (const auto& p : rotta_) id = std::max(id, p.id);
    rotta_.insert(rotta_.begin() + i, Punto{nome, x, y, -1.0, id + 1});
    passati_.insert(passati_.begin() + i, -1.0);
    ricalcola_tempi(i);
    annota("ROTTA: NUOVO PUNTO " + nome);
    return i;
}

void VoloProva::togli_punto(int i) {
    if (i < 0 || i >= static_cast<int>(rotta_.size()) || !punto_modificabile(i)) return;
    const std::string nome = rotta_[static_cast<std::size_t>(i)].nome;
    rotta_.erase(rotta_.begin() + i);
    passati_.erase(passati_.begin() + i);
    ricalcola_tempi(i);
    annota("ROTTA: TOLTO IL PUNTO " + nome);
    selezionato_ = -1;
}

void VoloProva::clic_piano(double x, double y, double raggio) {
    const int n = static_cast<int>(rotta_.size());
    if (n == 0) return;
    // su un punto: lo sceglie, o lo lascia se era già scelto
    int vicino = -1;
    double d_min = raggio;
    for (int i = 0; i < n; ++i) {
        const double d = std::hypot(rotta_[static_cast<std::size_t>(i)].x - x, rotta_[static_cast<std::size_t>(i)].y - y);
        if (d < d_min) d_min = d, vicino = i;
    }
    if (vicino >= 0) {
        selezionato_ = selezionato_ == vicino ? -1 : vicino;
        return;
    }
    // un punto sul limite della zona porterebbe fuori, e la missione finirebbe lì
    if (distanza_limite(x, y) < LIMITE_PUNTO_M) {
        annota("ROTTA: TROPPO VICINO AL LIMITE DELLA ZONA");
        return;
    }
    // altrove, con un punto scelto: lo sposta lì
    if (selezionato_ >= 0) {
        if (punto_modificabile(selezionato_)) {
            Punto& p = rotta_[static_cast<std::size_t>(selezionato_)];
            p.x = x, p.y = y;
            ricalcola_tempi(selezionato_);
            annota("ROTTA: SPOSTATO IL PUNTO " + p.nome);
        } else {
            annota("ROTTA: QUEL PUNTO NON SI SPOSTA");
        }
        selezionato_ = -1;
        return;
    }
    // altrove, senza punto scelto: un punto nuovo, sul tratto ancora da volare più vicino
    const auto& s = aereo_.stato();
    int migliore = prossimo_;
    d_min = 1e18;
    for (int i = prossimo_; i < n; ++i) {
        const double ax = i > prossimo_ ? rotta_[static_cast<std::size_t>(i - 1)].x : s.x;   // il primo tratto parte dall'aereo
        const double ay = i > prossimo_ ? rotta_[static_cast<std::size_t>(i - 1)].y : s.y;
        const double bx = rotta_[static_cast<std::size_t>(i)].x, by = rotta_[static_cast<std::size_t>(i)].y;
        const double l2 = (bx - ax) * (bx - ax) + (by - ay) * (by - ay);
        const double f = l2 > 0.0 ? std::clamp(((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / l2, 0.0, 1.0) : 0.0;
        const double d = std::hypot(ax + f * (bx - ax) - x, ay + f * (by - ay) - y);
        if (d < d_min) d_min = d, migliore = i;
    }
    inserisci_punto(migliore, x, y);
}

void VoloProva::scegli_prossimo_selezionabile() {
    // SEL: il prossimo punto ancora da volare, in giro; dopo l'ultimo, nessuno
    const int n = static_cast<int>(rotta_.size());
    if (n == 0) return;
    if (selezionato_ < prossimo_) selezionato_ = std::min(prossimo_, n - 1);
    else selezionato_ = selezionato_ + 1 < n ? selezionato_ + 1 : -1;
}

void VoloProva::diretto_al_selezionato() {
    if (selezionato_ < 0 || selezionato_ >= static_cast<int>(rotta_.size())) return;
    prossimo_ = selezionato_;
    annota("ROTTA: DIRETTI AL PUNTO " + rotta_[static_cast<std::size_t>(prossimo_)].nome);
    selezionato_ = -1;
}

void VoloProva::griglia_piano(double& cx, double& cy, double& scala) const {
    // tutta la rotta, la partenza e l'aereo, sulla parte alta della pagina; con lo zoom, un pezzo di quella zona
    double x0 = partenza_xy_[0], x1 = x0, y0 = partenza_xy_[1], y1 = y0;
    const auto dentro = [&](double x, double y) {
        x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
    };
    for (const auto& p : rotta_) dentro(p.x, p.y);
    dentro(aereo_.stato().x, aereo_.stato().y);
    cx = (x0 + x1) / 2.0, cy = (y0 + y1) / 2.0;
    scala = std::max({(x1 - x0) / (PIANO_W - 12.0), (y1 - y0) / (PIANO_H - 12.0), 50.0});
    if (piano_zoom_ > 0) {
        scala = std::max(scala / static_cast<double>(1 << piano_zoom_), 12.5);
        // il centro resta dentro la zona del tragitto, con un margine: non ci si perde fuori carta
        const double mx = (x1 - x0) * 0.25 + 5000.0, my = (y1 - y0) * 0.25 + 5000.0;
        cx = std::clamp(piano_cx_, x0 - mx, x1 + mx);
        cy = std::clamp(piano_cy_, y0 - my, y1 + my);
    }
}

void VoloProva::zoom_carta_piano(int verso) {
    const int nuovo = std::clamp(piano_zoom_ + verso, 0, PIANO_ZOOM_MAX);
    if (nuovo == piano_zoom_) return;
    if (piano_zoom_ == 0) {
        // si parte dal centro di adesso; se un punto è scelto, da lui: è lì che si vuole guardare
        double cx, cy, scala;
        griglia_piano(cx, cy, scala);
        piano_cx_ = cx, piano_cy_ = cy;
        if (selezionato_ >= 0 && selezionato_ < static_cast<int>(rotta_.size())) {
            piano_cx_ = rotta_[static_cast<std::size_t>(selezionato_)].x;
            piano_cy_ = rotta_[static_cast<std::size_t>(selezionato_)].y;
        }
    }
    piano_zoom_ = nuovo;
}

int VoloProva::pixel_per_griglia() const {
    if (mfd_pieno(0)) return 4;
    return ingr_.livello == 2 && ingr_.zona == "mfd_s" ? 2 : 1;
}

void VoloProva::trascina_carta_piano(int dx, int dy) {
    if (pagina_[0] != PIAN || piano_elenco_ || piano_zoom_ == 0) return;
    // la carta segue il mouse: il centro va al contrario. Prima si riporta il centro dentro i limiti di griglia_piano
    double cx, cy, scala;
    griglia_piano(cx, cy, scala);
    const double m = scala / pixel_per_griglia();
    piano_cx_ = cx - dx * m;
    piano_cy_ = cy + dy * m;
}

Rettangolo VoloProva::area_carta() const {
    if (vista_ == "carta" && ingr_.livello != 3) return carta_.area();
    if (pagina_[0] != PIAN || piano_elenco_) return {};
    if (mfd_pieno(0)) return {(640 - 128 * 4) / 2, 40 + (400 - 90 * 4) / 2, PIANO_W * 4, PIANO_H * 4};
    if (ingr_.livello == 3) return {};
    Rettangolo r;
    for (const auto& z : cockpit_.zone_dinamiche(vista_))
        if (z.id == "mfd_s") r = z.r;
    if (r.w == 0) return {};
    const Rettangolo a{r.x + (r.w - 128) / 2, r.y + (r.h - 90) / 2, PIANO_W, PIANO_H};
    if (ingr_.livello == 2 && ingr_.zona == "mfd_s") {
        const Rettangolo& so = ingr_.sorgente;
        const Rettangolo& fi = ingr_.finestra;
        return {fi.x + (a.x - so.x) * 2, fi.y + (a.y - so.y) * 2, a.w * 2, a.h * 2};
    }
    return a;
}

bool VoloProva::punto_in_pagina_piano(int x, int y, double& mx, double& my, double& raggio) const {
    if (pagina_[0] != PIAN || piano_elenco_) return false;
    // dentro la finestra a 2× vale il punto che la finestra sta mostrando
    if (ingr_.livello == 2) {
        const Rettangolo& fi = ingr_.finestra;
        if (x >= fi.x && y >= fi.y && x < fi.x + fi.w && y < fi.y + fi.h) {
            x = ingr_.sorgente.x + (x - fi.x) / 2;
            y = ingr_.sorgente.y + (y - fi.y) / 2;
        }
    }
    Rettangolo r;
    if (mfd_pieno(0)) r = {0, 40, 640, 400};
    else if (ingr_.livello != 3)
        for (const auto& z : cockpit_.zone_dinamiche(vista_))
            if (z.id == "mfd_s") r = z.r;
    if (r.w == 0) return false;
    const int k = std::max(std::min(r.w / 128, r.h / 90), 1);
    const int gx = (x - (r.x + (r.w - 128 * k) / 2)) / k, gy = (y - (r.y + (r.h - 90 * k) / 2)) / k;
    if (x < r.x || y < r.y || gx < 0 || gy < 0 || gx >= PIANO_W || gy >= PIANO_H) return false;
    double cx, cy, scala;
    griglia_piano(cx, cy, scala);
    mx = cx + (gx - PIANO_W / 2.0) * scala;
    my = cy - (gy - PIANO_H / 2.0) * scala;
    raggio = 5.0 * scala;
    return true;
}

bool VoloProva::punto_in_carta(int x, int y, double& mx, double& my, double& raggio) const {
    // la carta di controllo (F3), alla scala e al centro di adesso
    if (vista_ != "carta" || ingr_.livello == 3 || !carta_.contiene(x, y)) return false;
    carta_.mondo(x + 0.5, y + 0.5, mx, my);
    raggio = 6.0 * carta_.scala();
    return true;
}

void VoloProva::comando_circuito() {
    if (aereo_.modo_sau() == ModoSau::circuito) {
        aereo_.sau(ModoSau::spento);
        annota("CIRCUITAZIONE SPENTA");
        return;
    }
    // attorno al punto che la torretta guarda; se non ne guarda uno, al punto scelto o al prossimo della rotta
    const auto& s = aereo_.stato();
    double x, y;
    std::string su;
    if (torretta_fuori() && punto_) {
        x = (*punto_)[0], y = (*punto_)[1], su = "PUNTO GUARDATO";
    } else if (selezionato_ >= 0 && selezionato_ < static_cast<int>(rotta_.size())) {
        const Punto& p = rotta_[static_cast<std::size_t>(selezionato_)];
        x = p.x, y = p.y, su = p.nome;
    } else if (prossimo_ < static_cast<int>(rotta_.size())) {
        const Punto& p = rotta_[static_cast<std::size_t>(prossimo_)];
        x = p.x, y = p.y, su = p.nome;
    } else {
        annota("CIRCUITAZIONE: NESSUN PUNTO");
        return;
    }
    // il raggio è la distanza di adesso, se sta nei limiti: così si comincia senza strappi. Il verso è quello in cui si sta già andando
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double dx = x - s.x, dy = y - s.y;
    const int verso = v[0] * dy - v[1] * dx <= 0.0 ? 1 : -1;   // il centro a destra della velocità: senso orario
    const double raggio = std::clamp(std::hypot(dx, dy), R_MIN, R_MAX);
    aereo_.sau_circuito(x, y, raggio, verso);
    annota("CIRCUITAZIONE SU " + su);
}

void VoloProva::cambia_raggio(int verso) {
    if (aereo_.modo_sau() != ModoSau::circuito) return;
    aereo_.circuito_raggio(std::clamp(aereo_.circuito().raggio + verso * PASSO_R, R_MIN, R_MAX));
}

void VoloProva::cambia_quota(int verso) {
    const ModoSau m = aereo_.modo_sau();
    if (m != ModoSau::quota && m != ModoSau::rotta) return;
    // a multipli tondi: da 1234 m, un tocco in su va a 1300
    const double q = aereo_.quota_impostata();
    aereo_.quota_impostata(verso > 0 ? (std::floor(q / PASSO_Q) + 1.0) * PASSO_Q : (std::ceil(q / PASSO_Q) - 1.0) * PASSO_Q);
}

void VoloProva::comando_rotta() {
    if (aereo_.modo_sau() == ModoSau::rotta) {
        aereo_.sau(ModoSau::spento);
        annota("SAU SPENTO");
        return;
    }
    if (prossimo_ >= static_cast<int>(rotta_.size())) {
        annota("ROTTA: NESSUN PUNTO DAVANTI");
        return;
    }
    const Punto& p = rotta_[static_cast<std::size_t>(prossimo_)];
    rotta_abbandona_ = false;
    rotta_rientro_ = 0;
    rotta_rientro_id_ = -1;
    aereo_.sau_rotta(p.x, p.y);
    annota("SAU ROTTA VERSO " + p.nome);
}

void VoloProva::aggiorna_rotta_sau() {
    if (aereo_.modo_sau() != ModoSau::rotta) return;
    if (prossimo_ >= static_cast<int>(rotta_.size())) {
        const double q = aereo_.quota_impostata();
        aereo_.sau(ModoSau::quota);
        aereo_.quota_impostata(q);
        annota("ROTTA FINITA: SAU IN QUOTA");
        return;
    }
    const Punto& p = rotta_[static_cast<std::size_t>(prossimo_)];
    // Il limite della zona viene prima del punto: il SAU si gira verso il centro del teatro, dalla parte scelta da verso_rientro, e ci va finché non ha spazio
    // per tornare indietro. Se per lo stesso punto torna qui una seconda volta, a questa velocità il punto non si prende: finito il rientro lo dice e passa in quota
    if (rotta_rientro_ == 0) {
        rotta_rientro_ = verso_rientro();
        if (rotta_rientro_ != 0) {
            rotta_abbandona_ = rotta_rientro_id_ == p.id;
            rotta_rientro_id_ = p.id;
            annota("SAU: LIMITE DELLA ZONA, RIENTRO");
        }
    }
    if (rotta_rientro_ != 0) {
        const auto& st = aereo_.stato();
        const double xc = (terreno_.ovest() + terreno_.est()) / 2.0, yc = (terreno_.sud() + terreno_.nord()) / 2.0;
        const double errore = std::remainder(std::atan2(xc - st.x, yc - st.y) * 180.0 / std::numbers::pi - aereo_.prua(), 360.0);
        if (std::abs(errore) > RIENTRO_PRUA_DEG) {
            // virando dalla parte scelta, anche se verso il centro l'altra fosse più corta
            const double a = (aereo_.prua() + rotta_rientro_ * 90.0) * std::numbers::pi / 180.0;
            aereo_.sau_rotta(st.x + std::sin(a) * 20000.0, st.y + std::cos(a) * 20000.0);
            return;
        }
        aereo_.sau_rotta(xc, yc);
        if (distanza_limite() <= raggio_virata_sau() + RIENTRO_SPAZIO_M || (!rotta_abbandona_ && punto_dentro_virata(p, 1.05))) return;
        rotta_rientro_ = 0;
        if (rotta_abbandona_) {
            const double q = aereo_.quota_impostata();
            aereo_.sau(ModoSau::quota);
            aereo_.quota_impostata(q);
            annota("ROTTA: " + p.nome + " TROPPO VICINO AL LIMITE: SAU IN QUOTA");
        }
        return;
    }
    // un punto dentro il cerchio di virata non si prende virando: dritti, finché il punto non ne esce con un po' di margine, poi si torna.
    // Così ogni punto si sorvola davvero, anche se costa un giro
    if (rotta_diritta_) rotta_diritta_ = punto_dentro_virata(p, 1.3);
    else rotta_diritta_ = punto_dentro_virata(p, 1.05);
    if (rotta_diritta_) {
        const auto& st = aereo_.stato();
        const auto v = aereo_.verso_mondo({st.u, st.v, st.w});
        const double vh = std::max(std::hypot(v[0], v[1]), 1.0);
        aereo_.sau_rotta(st.x + v[0] / vh * 20000.0, st.y + v[1] / vh * 20000.0);
        return;
    }
    aereo_.sau_rotta(p.x, p.y);
}

double VoloProva::raggio_virata_sau() const {
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double vh = std::max(std::hypot(v[0], v[1]), 50.0);
    return vh * vh / (9.81 * std::tan(aereo_.leggi().sau_rollio_rotta * 3.14159265358979 / 180.0));
}

bool VoloProva::punto_dentro_virata(const Punto& p, double margine) const {
    // il cerchio tangente alla rotta di adesso e passante per il punto: se è più stretto del raggio di virata, virando il punto resta dentro
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double dx = p.x - s.x, dy = p.y - s.y, vh = std::max(std::hypot(v[0], v[1]), 50.0);
    const double di_lato = std::abs(dx * v[1] - dy * v[0]) / vh;
    return (dx * dx + dy * dy) < 2.0 * di_lato * raggio_virata_sau() * margine;
}

int VoloProva::verso_rientro() const {
    // Le due virate a inclinazione piena da qui alla prua verso il centro del teatro: si guarda quanto ognuna si avvicina al limite, partendo un po' più avanti
    // sulla rotta (l'entrata in virata). Finché una delle due ha margine si va avanti; quando l'ultima sta per perderlo, si vira da quella parte. Lontano dai
    // bordi non serve contare
    const double raggio = raggio_virata_sau();
    if (distanza_limite() > 3.0 * raggio + RIENTRO_ENTRATA_M) return 0;
    constexpr double G = std::numbers::pi / 180.0;
    const auto& s = aereo_.stato();
    const double h = aereo_.prua() * G, x0 = s.x + std::sin(h) * RIENTRO_ENTRATA_M, y0 = s.y + std::cos(h) * RIENTRO_ENTRATA_M;
    const double xc = (terreno_.ovest() + terreno_.est()) / 2.0, yc = (terreno_.sud() + terreno_.nord()) / 2.0;
    const double verso_centro = std::atan2(xc - x0, yc - y0);
    auto margine = [&](int lato) {
        const double arco = std::fmod(lato * (verso_centro - h) + 4.0 * std::numbers::pi, 2.0 * std::numbers::pi);
        double m = distanza_limite(x0, y0);
        for (double d = 0.0; d < arco + 5.0 * G; d += 5.0 * G) {
            const double u = h + lato * std::min(d, arco);
            m = std::min(m, distanza_limite(x0 + lato * raggio * (std::cos(h) - std::cos(u)), y0 + lato * raggio * (std::sin(u) - std::sin(h))));
        }
        return m;
    };
    const double destra = margine(1), sinistra = margine(-1);
    if (std::max(destra, sinistra) > RIENTRO_MARGINE_M) return 0;
    return destra >= sinistra ? 1 : -1;
}

}  // namespace prizrak
