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
constexpr double RIT_ARRIVO_M = 3000.0;   // in RIT, a questa distanza dalla base il SAU passa a girarci attorno: PROPOSTA DI GIOCO
constexpr double R_IPPODROMO_MIN = 2000.0, L_MIN = 4000.0, L_MAX = 40000.0, PASSO_L = 1000.0;
constexpr Rettangolo PIENO_CARTA{0, 40, 640, 400};   // la pagina CART a pieno schermo
constexpr double IPPODROMO_AVANTI_M = 4000.0, IPPODROMO_MARGINE_M = 1500.0;
// il profilo davanti, come lo darebbe il Relyef: portata, angoli e carichi sono STIME, il dossier 02 non li ha. Morbida più lontano e più dolce, dura più vicino e più bassa
struct RegimeSuolo {
    double avanti_s, discesa_deg, nz_min, nz_max;
};
constexpr RegimeSuolo SUOLO_MORBIDA{18.0, 5.0, 0.5, 2.0}, SUOLO_DURA{12.0, 10.0, 0.2, 3.5};
constexpr double SUOLO_AVANTI_MIN_M = 2000.0, SUOLO_AVANTI_MAX_M = 6000.0, SUOLO_PASSO_M = 100.0;
constexpr double SUOLO_SALITA_MAX = 20.0 * std::numbers::pi / 180.0, SUOLO_CABRATA_NZ = 3.5;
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

void VoloProva::trascina_piano(double x, double y) {
    if (punto_preso_ < 0 || punto_preso_ >= static_cast<int>(rotta_.size())) return;
    if (!punto_modificabile(punto_preso_)) {
        annota("ROTTA: QUEL PUNTO NON SI SPOSTA");
        punto_preso_ = -1;
        return;
    }
    // fuori dalla zona buona il punto si ferma all'ultimo posto buono
    if (distanza_limite(x, y) < LIMITE_PUNTO_M) return;
    Punto& p = rotta_[static_cast<std::size_t>(punto_preso_)];
    p.x = x, p.y = y;
    selezionato_ = punto_preso_;
    punto_mosso_ = true;
    ricalcola_tempi(punto_preso_);
}

void VoloProva::rilascia_piano() {
    if (punto_mosso_ && punto_preso_ >= 0 && punto_preso_ < static_cast<int>(rotta_.size())) {
        annota("ROTTA: SPOSTATO IL PUNTO " + rotta_[static_cast<std::size_t>(punto_preso_)].nome);
        selezionato_ = -1;
    }
    punto_preso_ = -1;
    punto_mosso_ = false;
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
    punto_preso_ = vicino;
    punto_mosso_ = false;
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
    // tutta la rotta, la partenza, l'aereo e il percorso del SAU, sulla parte alta della pagina; con lo zoom, un pezzo di quella zona
    double x0 = partenza_xy_[0], x1 = x0, y0 = partenza_xy_[1], y1 = y0;
    const auto dentro = [&](double x, double y) {
        x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
    };
    for (const auto& p : rotta_) dentro(p.x, p.y);
    dentro(aereo_.stato().x, aereo_.stato().y);
    for (const auto& p : tracciato_sau()) dentro(p[0], p[1]);
    cx = (x0 + x1) / 2.0, cy = (y0 + y1) / 2.0;
    scala = std::max({(x1 - x0) / (PIANO_W - 12.0), (y1 - y0) / (PIANO_H - 12.0), 50.0});
    if (piano_zoom_ > 0) scala = std::max(scala / static_cast<double>(1 << piano_zoom_), 12.5);
    // ingrandita o spostata, il centro è quello scelto, dentro il teatro
    if (piano_zoom_ > 0 || piano_mosso_) {
        cx = std::clamp(piano_cx_, terreno_.ovest(), terreno_.est());
        cy = std::clamp(piano_cy_, terreno_.sud(), terreno_.nord());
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
    // la carta segue il mouse: il centro va al contrario
    if (pagina_[0] == CART) {
        const double m = mfd_pieno(0) ? carta_km_ * 1000.0 / 640.0 : carta_km_ * 1000.0 / 128.0 / pixel_per_griglia();
        carta_off_[0] -= dx * m;
        carta_off_[1] += dy * m;
        return;
    }
    if (pagina_[0] != PIAN || piano_elenco_) return;
    // prima si riporta il centro dentro i limiti di griglia_piano
    double cx, cy, scala;
    griglia_piano(cx, cy, scala);
    const double m = scala / pixel_per_griglia();
    piano_cx_ = cx - dx * m;
    piano_cy_ = cy + dy * m;
    piano_mosso_ = true;
}

void VoloProva::sposta_carta(int verso_x, int verso_y) {
    // coi tasti, un quarto di carta per tocco
    if (pagina_[0] == CART) {
        const double passo = carta_km_ * 250.0;
        carta_off_[0] += verso_x * passo;
        carta_off_[1] += verso_y * passo;
        return;
    }
    double cx, cy, scala;
    griglia_piano(cx, cy, scala);
    piano_cx_ = cx + verso_x * scala * PIANO_W / 4.0;
    piano_cy_ = cy + verso_y * scala * PIANO_W / 4.0;
    piano_mosso_ = true;
}

void VoloProva::centra_carta() {
    carta_sposta_ = false;
    if (pagina_[0] == CART) {
        carta_off_ = {0.0, 0.0};
        return;
    }
    // di nuovo il centro del tragitto, allo zoom di adesso
    piano_mosso_ = false;
    const int z = piano_zoom_;
    piano_zoom_ = 0;
    double scala;
    griglia_piano(piano_cx_, piano_cy_, scala);
    piano_zoom_ = z;
}

Rettangolo VoloProva::area_carta() const {
    if (vista_ == "carta" && ingr_.livello != 3) return carta_.area();
    const bool cart = pagina_[0] == CART;
    if (!cart && (pagina_[0] != PIAN || piano_elenco_)) return {};
    if (mfd_pieno(0)) return cart ? PIENO_CARTA : Rettangolo{(640 - 128 * 4) / 2, 40 + (400 - 90 * 4) / 2, PIANO_W * 4, PIANO_H * 4};
    if (ingr_.livello == 3) return {};
    Rettangolo r;
    for (const auto& z : cockpit_.zone_dinamiche(vista_))
        if (z.id == "mfd_s") r = z.r;
    if (r.w == 0) return {};
    const Rettangolo a{r.x + (r.w - 128) / 2, r.y + (r.h - 90) / 2, cart ? 128 : PIANO_W, cart ? 90 : PIANO_H};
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
    // il tasto gira: cerchio, ippodromo sullo stesso punto, spento
    if (ippodromo_.attivo) {
        ippodromo_.attivo = false;
        aereo_.sau(ModoSau::spento);
        annota("IPPODROMO SPENTO");
        return;
    }
    if (aereo_.modo_sau() == ModoSau::circuito) {
        if (!attiva_ippodromo(aereo_.circuito().x, aereo_.circuito().y)) {
            aereo_.sau(ModoSau::spento);
            annota("CIRCUITAZIONE SPENTA");
        }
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
    if (cerchio_regola_ == CERCHIO_LUNGHEZZA) cerchio_regola_ = CERCHIO_RAGGIO;   // è solo dell'ippodromo
    annota("CIRCUITAZIONE SU " + su);
}

void VoloProva::cambia_raggio(int verso) {
    if (ippodromo_.attivo) {
        Ippodromo k = ippodromo_;
        k.raggio = std::clamp(k.raggio + verso * PASSO_R, R_IPPODROMO_MIN, R_MAX);
        cambia_ippodromo(k);
        return;
    }
    if (aereo_.modo_sau() != ModoSau::circuito) return;
    aereo_.circuito_raggio(std::clamp(aereo_.circuito().raggio + verso * PASSO_R, R_MIN, R_MAX));
}

bool VoloProva::ippodromo_nella_zona(const Ippodromo& k) const {
    // gli estremi delle due gambe e il fondo delle due curve, col raggio che l'aereo riesce davvero a volare; lasciando un margine dal limite
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double vh = std::hypot(v[0], v[1]), r = std::max(k.raggio, vh * vh / (9.81 * std::tan(0.9 * aereo_.leggi().sau_rollio_max * std::numbers::pi / 180.0)));
    const double nx = k.uy * k.verso, ny = -k.ux * k.verso;
    for (const double lungo : {-k.lunghezza / 2.0 - r, -k.lunghezza / 2.0, k.lunghezza / 2.0, k.lunghezza / 2.0 + r})
        for (const double lato : {0.0, r, 2.0 * r}) {
            if (std::abs(lungo) > k.lunghezza / 2.0 && lato != r) continue;
            if (distanza_limite(k.x + k.ux * lungo + nx * lato, k.y + k.uy * lungo + ny * lato) < IPPODROMO_MARGINE_M) return false;
        }
    return true;
}

bool VoloProva::attiva_ippodromo(double x, double y) {
    const auto& s = aereo_.stato();
    Ippodromo k = ippodromo_;
    k.x = x, k.y = y;
    const double d = std::hypot(x - s.x, y - s.y);
    if (d > 1000.0) {
        k.ux = (x - s.x) / d, k.uy = (y - s.y) / d;
    } else {
        // già sopra il punto: la rotta di adesso
        const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
        const double vh = std::max(std::hypot(v[0], v[1]), 1.0);
        k.ux = v[0] / vh, k.uy = v[1] / vh;
    }
    k.verso = aereo_.circuito().verso >= 0 ? 1 : -1;
    k.raggio = std::clamp(k.raggio, R_IPPODROMO_MIN, R_MAX);
    k.fase = 0;
    if (!ippodromo_nella_zona(k)) {
        annota("IPPODROMO: FUORI DALLA ZONA");
        return false;
    }
    k.attivo = true;
    ippodromo_ = k;
    aereo_.sau_rotta(x, y);
    annota("IPPODROMO");
    return true;
}

void VoloProva::cambia_ippodromo(const Ippodromo& k) {
    if (!ippodromo_nella_zona(k)) {
        annota("IPPODROMO: FUORI DALLA ZONA");
        return;
    }
    ippodromo_ = k;
    if (aereo_.modo_sau() == ModoSau::circuito) {
        // in curva: il centro dipende dalle misure
        const double nx = k.uy * k.verso, ny = -k.ux * k.verso, fondo = k.fase == 1 ? k.lunghezza / 2.0 : -k.lunghezza / 2.0;
        aereo_.sau_circuito(k.x + k.ux * fondo + nx * k.raggio, k.y + k.uy * fondo + ny * k.raggio, k.raggio, k.verso);
    }
}

void VoloProva::aggiorna_ippodromo() {
    Ippodromo& k = ippodromo_;
    const ModoSau modo = aereo_.modo_sau();
    if (modo != ModoSau::rotta && modo != ModoSau::circuito) {   // la cloche o QUO l'hanno scollegato
        k.attivo = false;
        return;
    }
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double nx = k.uy * k.verso, ny = -k.ux * k.verso;
    const double prua = std::atan2(v[0], v[1]);
    const auto entra_in_curva = [&](double fondo) {
        aereo_.sau_circuito(k.x + k.ux * fondo + nx * k.raggio, k.y + k.uy * fondo + ny * k.raggio, k.raggio, k.verso);
    };
    if (k.fase == 0 || k.fase == 2) {
        // sulla gamba: un punto davanti sulla sua linea, così si rientra dolcemente se si è di lato
        const double segno = k.fase == 0 ? 1.0 : -1.0, ox = k.fase == 0 ? k.x : k.x + nx * 2.0 * k.raggio, oy = k.fase == 0 ? k.y : k.y + ny * 2.0 * k.raggio;
        const double lungo = ((s.x - ox) * k.ux + (s.y - oy) * k.uy) * segno;
        if (lungo >= k.lunghezza / 2.0) {
            ++k.fase;
            entra_in_curva(segno * k.lunghezza / 2.0);
            return;
        }
        const double avanti = lungo + IPPODROMO_AVANTI_M;
        aereo_.sau_rotta(ox + k.ux * segno * avanti, oy + k.uy * segno * avanti);
    } else {
        // in curva fino a puntare la gamba dopo
        const double segno = k.fase == 1 ? -1.0 : 1.0;
        const double errore = std::remainder(std::atan2(k.ux * segno, k.uy * segno) - prua, 2.0 * std::numbers::pi);
        if (std::abs(errore) < 10.0 * std::numbers::pi / 180.0) k.fase = (k.fase + 1) % 4;
    }
}

std::vector<std::array<double, 2>> VoloProva::tracciato_sau() const {
    std::vector<std::array<double, 2>> p;
    constexpr int ARCO = 30;   // i pezzi di un semicerchio
    if (ippodromo_.attivo) {
        // in curva il modo è il cerchio, ma il percorso resta il giro intero. Dal centro del giro: la gamba, poi la curva in fondo; e di nuovo dall'altra parte
        const auto& k = ippodromo_;
        const double nx = k.uy * k.verso, ny = -k.ux * k.verso, mx = k.x + nx * k.raggio, my = k.y + ny * k.raggio;
        const int gamba = std::max(static_cast<int>(std::ceil(k.lunghezza * ARCO / (std::numbers::pi * k.raggio))), 1);
        for (const double segno : {1.0, -1.0}) {
            for (int i = 0; i < gamba; ++i) {
                const double lungo = segno * (-k.lunghezza / 2.0 + k.lunghezza * i / gamba);
                p.push_back({mx - nx * segno * k.raggio + k.ux * lungo, my - ny * segno * k.raggio + k.uy * lungo});
            }
            const double fx = mx + k.ux * segno * k.lunghezza / 2.0, fy = my + k.uy * segno * k.lunghezza / 2.0;
            for (int i = 0; i < ARCO; ++i) {
                const double a = std::numbers::pi * i / ARCO, lato = -segno * k.raggio * std::cos(a), lungo = segno * k.raggio * std::sin(a);
                p.push_back({fx + nx * lato + k.ux * lungo, fy + ny * lato + k.uy * lungo});
            }
        }
    } else if (aereo_.modo_sau() == ModoSau::circuito) {
        const auto& k = aereo_.circuito();
        for (int i = 0; i < 2 * ARCO; ++i) {
            const double a = std::numbers::pi * i / ARCO;
            p.push_back({k.x + k.raggio * std::sin(a), k.y + k.raggio * std::cos(a)});
        }
    }
    if (!p.empty()) p.push_back(p.front());
    return p;
}

void VoloProva::annota(Annotazione::Genere g, double x, double y, double tolleranza_m) {
    // un tocco su una che c'è la toglie: non servono altri comandi
    lista_pronta_ = false;
    const auto vicina = std::find_if(annotazioni_.begin(), annotazioni_.end(), [&](const Annotazione& a) { return std::hypot(a.x - x, a.y - y) <= tolleranza_m; });
    if (!tratto_da_ && vicina != annotazioni_.end()) {
        annotazioni_.erase(vicina);
        return;
    }
    Annotazione a;
    a.genere = g, a.x = x, a.y = y;
    if (g == Annotazione::Genere::tratto) {
        if (!tratto_da_) {
            tratto_da_ = {x, y};
            return;
        }
        a.x = (*tratto_da_)[0], a.y = (*tratto_da_)[1], a.x2 = x, a.y2 = y;
        tratto_da_.reset();
    }
    // il numero più basso libero, per poterle citare
    for (a.numero = 1; std::any_of(annotazioni_.begin(), annotazioni_.end(), [&](const Annotazione& q) { return q.numero == a.numero; }); ++a.numero) {
    }
    annotazioni_.push_back(a);
}

void VoloProva::disegna_annotazioni(Tela& t, const std::function<void(double, double, int&, int&)>& schermo, std::uint8_t colore) const {
    for (const Annotazione& a : annotazioni_) {
        int px, py;
        schermo(a.x, a.y, px, py);
        switch (a.genere) {
            case Annotazione::Genere::croce:
                t.linea(px - 3, py - 3, px + 3, py + 3, colore);
                t.linea(px - 3, py + 3, px + 3, py - 3, colore);
                break;
            case Annotazione::Genere::cerchio:
                for (int g = 0; g < 24; ++g) {
                    const double a_g = g * std::numbers::pi / 12.0;
                    t.pixel(px + static_cast<int>(std::lround(std::sin(a_g) * 5)), py - static_cast<int>(std::lround(std::cos(a_g) * 5)), colore);
                }
                break;
            case Annotazione::Genere::triangolo:
                t.linea(px - 4, py + 3, px, py - 4, colore);
                t.linea(px, py - 4, px + 4, py + 3, colore);
                t.linea(px - 4, py + 3, px + 4, py + 3, colore);
                break;
            case Annotazione::Genere::punto:
                t.linea(px - 3, py, px, py - 3, colore);
                t.linea(px, py - 3, px + 3, py, colore);
                t.linea(px + 3, py, px, py + 3, colore);
                t.linea(px, py + 3, px - 3, py, colore);
                break;
            case Annotazione::Genere::tratto: {
                int qx, qy;
                schermo(a.x2, a.y2, qx, qy);
                t.linea(px, py, qx, qy, colore);
                t.rettangolo_pieno(px - 1, py - 1, 3, 3, colore);
                t.rettangolo_pieno(qx - 1, qy - 1, 3, 3, colore);
                break;
            }
        }
    }
}

void VoloProva::disegna_annotazioni_carta(Tela& t, const std::function<void(double, double, int&, int&)>& schermo, std::uint8_t colore, std::uint8_t alone) const {
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
            if (dx != 0 || dy != 0)
                disegna_annotazioni(t, [&](double x, double y, int& px, int& py) { schermo(x, y, px, py); px += dx, py += dy; }, alone);
    disegna_annotazioni(t, schermo, colore);
    for (const Annotazione& a : annotazioni_) {
        int px, py;
        schermo(a.x, a.y, px, py);
        scrivi_con_alone(t, b7_, px + 7, py + 2, std::to_string(a.numero), colore, alone);
    }
}

void VoloProva::disegna_colonne(Tela& t, const std::function<void(double, double, int&, int&)>& schermo, std::uint8_t nemico, std::uint8_t nostri, int alone) const {
    // dov'erano al briefing e dove andavano: un segno e i primi 15 km di strada con la freccia. Sulla carta non si muovono: è quel che si sapeva
    if (!colonne_) return;
    Luogo segno;
    segno.tipo = Luogo::Tipo::base, segno.segno = "div";
    for (const auto& c : colonne_->colonne()) {
        const auto colore = c.fazione == "patto" ? nostri : nemico;
        const int ic = static_cast<int>(&c - colonne_->colonne().data());
        const auto q = colonne_->testa(ic, 0.0);
        const double s0 = colonne_->fatta_m(ic, 0.0);
        int ax, ay, bx = 0, by = 0, ox = 0, oy = 0;
        schermo(q[0], q[1], ax, ay);
        const int sx = ax, sy = ay;
        bool strada = false;
        for (std::size_t i = 1; i < c.punti.size() && c.lungo[i - 1] < s0 + 15000.0; ++i) {
            if (c.lungo[i] <= s0) continue;
            schermo(c.punti[i][0], c.punti[i][1], bx, by);
            t.linea(ax, ay, bx, by, colore);
            ox = ax, oy = ay;
            ax = bx, ay = by;
            strada = true;
        }
        if (!strada) {   // in fondo alla strada: arrivata
            disegna_simbolo(t, segno, sx, sy, colore, alone);
            continue;
        }
        const double l = std::max(std::hypot(bx - ox, by - oy), 1.0), ux = (bx - ox) / l, uy = (by - oy) / l;
        t.linea(bx, by, bx - static_cast<int>(std::lround(ux * 5.0 - uy * 3.0)), by - static_cast<int>(std::lround(uy * 5.0 + ux * 3.0)), colore);
        t.linea(bx, by, bx - static_cast<int>(std::lround(ux * 5.0 + uy * 3.0)), by - static_cast<int>(std::lround(uy * 5.0 - ux * 3.0)), colore);
        disegna_simbolo(t, segno, sx, sy, colore, alone);
    }
}

void VoloProva::disegna_tracciato_sau(Tela& t, const std::function<void(double, double, int&, int&)>& schermo, std::uint8_t colore) const {
    const auto p = tracciato_sau();
    if (p.empty()) return;
    // i tratti si contano in pixel, così restano uguali a ogni scala
    constexpr double PIENO = 4.0, VUOTO = 3.0;
    bool acceso = true;
    double resto = PIENO;
    int ax, ay, bx, by;
    schermo(p[0][0], p[0][1], ax, ay);
    for (std::size_t i = 1; i < p.size(); ++i, ax = bx, ay = by) {
        schermo(p[i][0], p[i][1], bx, by);
        const double lungo = std::hypot(bx - ax, by - ay);
        for (double da = 0.0; da < lungo;) {
            const double fino = std::min(da + resto, lungo);
            if (acceso) {
                t.linea(ax + static_cast<int>(std::lround((bx - ax) * da / lungo)), ay + static_cast<int>(std::lround((by - ay) * da / lungo)),
                        ax + static_cast<int>(std::lround((bx - ax) * fino / lungo)), ay + static_cast<int>(std::lround((by - ay) * fino / lungo)), colore);
            }
            resto -= fino - da;
            da = fino;
            if (resto <= 0.0) {
                acceso = !acceso;
                resto = acceso ? PIENO : VUOTO;
            }
        }
    }
    // il punto scelto: un rombo, che non si confonde coi punti di rotta, coi radar, coi missili e con la croce del punto guardato
    int px, py;
    if (ippodromo_.attivo) schermo(ippodromo_.x, ippodromo_.y, px, py);
    else schermo(aereo_.circuito().x, aereo_.circuito().y, px, py);
    t.linea(px - 3, py, px, py - 3, colore);
    t.linea(px, py - 3, px + 3, py, colore);
    t.linea(px + 3, py, px, py + 3, colore);
    t.linea(px, py + 3, px - 3, py, colore);
}

bool VoloProva::suolo_automatico() const {
    const ModoSau m = aereo_.modo_sau();
    return suolo_attivo_ && (m == ModoSau::quota || m == ModoSau::rotta || m == ModoSau::circuito);
}

double VoloProva::suolo_minima() const {
    const double w20 = aereo_.turbolenza().w20();
    return (suolo_automatico() ? SUOLO_AUTO_MIN_M : SUOLO_DIRETTORE_MIN_M) + (w20 >= 23.0 ? 200.0 : w20 >= 15.0 ? 100.0 : 0.0);
}

void VoloProva::turbolenza(double w20) {
    turbolenza_base_ = w20;
    aereo_.turbolenza(w20 * regole_.turbolenza, (difesa_ ? difesa_->seme() : 1986u) ^ 0x7E4B01E7ull);
}

void VoloProva::comando_suolo() {
    const auto& s = aereo_.stato();
    if (!suolo_attivo_ && !avionica_.funziona(Avionica::radioaltimetro)) {
        annota("RELYEF: RADIOALTIMETRO MUTO");
        return;
    }
    // il tasto gira: morbida, dura, spento
    if (suolo_attivo_ && !suolo_dura_) {
        suolo_dura_ = true;
        annota("RELYEF: REGOLAZIONE DURA");
        return;
    }
    if (suolo_attivo_) {
        const bool teneva = suolo_automatico();
        suolo_attivo_ = suolo_cabrata_ = false;
        aereo_.sau_traiettoria_via();
        if (teneva) aereo_.quota_impostata(s.z);
        annota("RELYEF SPENTO");
        return;
    }
    suolo_attivo_ = true;
    suolo_dura_ = false;
    suolo_h_ = std::clamp(std::round((s.z - terreno_.quota(s.x, s.y)) / PASSO_Q) * PASSO_Q, suolo_minima(), SUOLO_MAX_M);
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    suolo_v_ = std::hypot(v[0], v[1]);
    suolo_manetta_ = volo_.manetta;
    annota(suolo_automatico() ? "SAU: SEGUE IL SUOLO, RELYEF EMETTE" : "RELYEF: DIRETTORE SULL'HUD, EMETTE");
}

VoloProva::SuoloPrevisto VoloProva::suolo_previsto(double x, double y, double z, double ex, double ey, double vh) const {
    // la stessa regola di aggiorna_suolo, volando diritti e per il solo terreno: torri e ciminiere contano poco qui, e cercarle costa a ogni passo della previsione
    const RegimeSuolo& k = suolo_dura_ ? SUOLO_DURA : SUOLO_MORBIDA;
    const double avanti = std::clamp(std::max(vh, 50.0) * k.avanti_s, SUOLO_AVANTI_MIN_M, SUOLO_AVANTI_MAX_M);
    double gamma = -k.discesa_deg * std::numbers::pi / 180.0;
    for (double d = SUOLO_PASSO_M; d <= avanti; d += SUOLO_PASSO_M)
        gamma = std::max(gamma, std::atan2(terreno_.quota(x + ex * d, y + ey * d) + suolo_h_ - z, d));
    return {std::min(gamma, SUOLO_SALITA_MAX), k.nz_min, k.nz_max};
}

void VoloProva::aggiorna_suolo(const ComandiBanco& c, double dt) {
    if (!suolo_attivo_) return;
    const auto& s = aereo_.stato();
    const bool automatico = suolo_automatico();
    suolo_h_ = std::clamp(suolo_h_, suolo_minima(), SUOLO_MAX_M);
    // la salita che serve per passare a suolo_h_ da ogni punto del profilo davanti, lungo la traiettoria di adesso, anche in virata; vale la più ripida. Da lì l'aereo
    // non scende finché non ha passato il rilievo, come un pattino sul terreno
    const RegimeSuolo& k = suolo_dura_ ? SUOLO_DURA : SUOLO_MORBIDA;
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double vh = std::max(std::hypot(v[0], v[1]), 50.0);
    const double curva = 9.81 * std::tan(std::clamp(aereo_.rollio() * std::numbers::pi / 180.0, -1.2, 1.2)) / (vh * vh);
    const double avanti = std::clamp(vh * k.avanti_s, SUOLO_AVANTI_MIN_M, SUOLO_AVANTI_MAX_M);
    double rotta = std::atan2(v[0], v[1]), x = s.x, y = s.y, gamma = -k.discesa_deg * std::numbers::pi / 180.0;
    for (double d = SUOLO_PASSO_M; d <= avanti; d += SUOLO_PASSO_M) {
        x += std::sin(rotta) * SUOLO_PASSO_M, y += std::cos(rotta) * SUOLO_PASSO_M;
        rotta += curva * SUOLO_PASSO_M;
        // il Relyef vede anche ciò che sporge: torri e ciminiere
        gamma = std::max(gamma, std::atan2(std::max(terreno_.quota(x, y), luoghi_->cima(x, y, 200.0)) + suolo_h_ - s.z, d));
    }
    suolo_gamma_ = std::min(gamma, SUOLO_SALITA_MAX);
    const double suolo = s.z - terreno_.quota(s.x, s.y);
    if (!automatico) {
        // la cloche, H, Q o CIR hanno scollegato il SAU: anche la cabrata finisce, e resta il direttore
        if (suolo_automatico_prima_) annota("SAU SCOLLEGATO: RESTA IL DIRETTORE");
        suolo_automatico_prima_ = suolo_cabrata_ = false;
        aereo_.sau_traiettoria_via();
        return;
    }
    suolo_automatico_prima_ = true;
    // la cabrata automatica (dossier 09 §3.3): sotto metà del minimo, ali livellate e via dal suolo; passata l'altezza impostata lascia il SAU in quota, col Relyef spento.
    // Non dipende dall'altezza impostata: alzandola da bassi si sale, senza cabrare
    if (!suolo_cabrata_ && suolo < 0.5 * suolo_minima()) {
        suolo_cabrata_ = true;
        aereo_.sau(ModoSau::quota);
        annota("CABRATA AUTOMATICA");
    }
    if (suolo_cabrata_) {
        if (suolo >= suolo_h_ + PASSO_Q) {
            suolo_attivo_ = suolo_cabrata_ = false;
            aereo_.sau_traiettoria_via();
            aereo_.quota_impostata(s.z);
            annota("CABRATA FINITA: SAU IN QUOTA, RELYEF SPENTO");
            return;
        }
        aereo_.sau_traiettoria(SUOLO_SALITA_MAX, k.nz_min, SUOLO_CABRATA_NZ);
    } else {
        aereo_.sau_traiettoria(suolo_gamma_, k.nz_min, k.nz_max);
    }
    aereo_.quota_impostata(terreno_.quota(s.x, s.y) + suolo_h_);   // la marca sul nastro
    // la velocità di quando si è inserito: toccando la manetta si sceglie la nuova. Un analogico fermo non conta
    const bool analogica_mossa = c.volo.manetta_analogica && std::abs(c.volo.manetta - suolo_analogica_) > 0.02;
    if (c.volo.manetta_analogica) suolo_analogica_ = c.volo.manetta;
    if (c.volo.manetta_dir != 0 || analogica_mossa) {
        suolo_v_ = vh;
        suolo_manetta_ = volo_.manetta;
    } else {
        const double scarto = suolo_v_ - vh;
        suolo_manetta_ = std::clamp(suolo_manetta_ + 0.002 * scarto * dt, 0.0, 1.0);
        volo_.manetta = std::clamp(suolo_manetta_ + 0.03 * scarto, 0.0, 1.0);
    }
}

void VoloProva::cambia_quota(int verso) {
    if (suolo_attivo_) {
        suolo_h_ = std::clamp(suolo_h_ + verso * PASSO_Q, suolo_minima(), SUOLO_MAX_M);
        return;
    }
    const ModoSau m = aereo_.modo_sau();
    if (m != ModoSau::quota && m != ModoSau::rotta && m != ModoSau::circuito) return;
    // a multipli tondi: da 1234 m, un tocco in su va a 1300
    const double q = aereo_.quota_impostata();
    aereo_.quota_impostata(verso > 0 ? (std::floor(q / PASSO_Q) + 1.0) * PASSO_Q : (std::ceil(q / PASSO_Q) - 1.0) * PASSO_Q);
}

void VoloProva::comando_rotta() {
    const bool da_ippodromo = ippodromo_.attivo;   // da lì si passa alla rotta, come dal cerchio
    ippodromo_.attivo = false;
    if (aereo_.modo_sau() == ModoSau::rotta && !da_ippodromo) {
        aereo_.sau(ModoSau::spento);
        annota("SAU SPENTO");
        return;
    }
    const auto guida = punto_guida();   // in RIT la base
    if (!guida) {
        annota("ROTTA: NESSUN PUNTO DAVANTI");
        return;
    }
    const Punto& p = *guida;
    rotta_abbandona_ = false;
    rotta_rientro_ = 0;
    rotta_rientro_id_ = -1;
    aereo_.sau_rotta(p.x - avionica_.errore_nav_x(), p.y - avionica_.errore_nav_y());   // ci va da dove crede di essere
    annota("SAU ROTTA VERSO " + p.nome);
}

void VoloProva::aggiorna_rotta_sau() {
    if (ippodromo_.attivo) {
        aggiorna_ippodromo();
        return;
    }
    if (aereo_.modo_sau() != ModoSau::rotta) return;
    const auto guida = punto_guida();   // in RIT la base
    if (!guida) {
        const double q = aereo_.quota_impostata();
        aereo_.sau(ModoSau::quota);
        aereo_.quota_impostata(q);
        annota("ROTTA FINITA: SAU IN QUOTA");
        return;
    }
    const Punto& p = *guida;
    // in RIT, sopra la base: il SAU ci gira attorno, a 3 km, e l'atterraggio è del pilota. PROPOSTA DI GIOCO
    if (p.id == -2) {
        const auto& st = aereo_.stato();
        const double dx = p.x - avionica_.errore_nav_x() - st.x, dy = p.y - avionica_.errore_nav_y() - st.y;
        if (std::hypot(dx, dy) < RIT_ARRIVO_M) {
            const auto v = aereo_.verso_mondo({st.u, st.v, st.w});
            aereo_.sau_circuito(p.x - avionica_.errore_nav_x(), p.y - avionica_.errore_nav_y(), RIT_ARRIVO_M, v[0] * dy - v[1] * dx <= 0.0 ? 1 : -1);
            if (cerchio_regola_ == CERCHIO_LUNGHEZZA) cerchio_regola_ = CERCHIO_RAGGIO;
            annota("RIT: SULLA BASE, SAU IN CIRCUITAZIONE");
            return;
        }
    }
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
    aereo_.sau_rotta(p.x - avionica_.errore_nav_x(), p.y - avionica_.errore_nav_y());   // ci va da dove crede di essere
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
