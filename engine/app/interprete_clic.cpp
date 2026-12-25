#include "interprete_clic.hpp"

#include <algorithm>

namespace prizrak {

namespace {

using T = AzioneInterfaccia::Tipo;
using Pagina = StatoInterfaccia::PaginaCarta;

bool dentro(const Rettangolo& r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }

// la finestra a 2×, se c'è
bool finestra(const GeometriaClic& g, const StatoInterfaccia& s, Rettangolo& so, Rettangolo& fi) { return s.livello == 2 && g.finestra(s.vista, s.zona, s.u, s.v, so, fi); }

bool mfd_s_pieno(const StatoInterfaccia& s) { return s.livello == 3 && s.zona == "mfd_s"; }

// quante volte la pagina sta nel riquadro
int volte(const GeometriaClic& g, const Rettangolo& r) { return std::max(std::min(r.w / g.mfd.griglia_w, r.h / g.mfd.griglia_h), 1); }

// L'altro MFD, accanto a quello a pieno schermo: il punto portato sull'MFD a grandezza naturale, relativo al suo angolo
bool nell_altro(const GeometriaClic& g, const StatoInterfaccia& s, int& x, int& y) {
    if (s.livello != 3 || !dentro(g.pieno_altro, x, y)) return false;
    x = (x - g.pieno_altro.x) / 2, y = (y - g.pieno_altro.y) / 2;
    return true;
}
bool altro_e_sinistro(const GeometriaClic& g, const StatoInterfaccia& s) { return s.livello == 3 && s.zona == "mfd_d" && g.pieno_altro.w > 0; }

// quanti pixel dello schermo vale un punto della griglia: 1, 2 nella finestra o accanto a un pieno schermo, 5 a pieno schermo (4 fino alla 1.10.0)
int pixel_per_griglia(const GeometriaClic& g, const StatoInterfaccia& s) {
    if (altro_e_sinistro(g, s)) return 2;
    if (mfd_s_pieno(s)) return volte(g, g.pieno_pagina);
    return s.livello == 2 && s.zona == "mfd_s" ? 2 : 1;
}

bool punto_in_pagina_piano(const GeometriaClic& g, const StatoInterfaccia& s, int x, int y, AzioneInterfaccia& a) {
    if (s.pagina != Pagina::piano) return false;
    punto_in_sorgente(g, s, x, y);
    Rettangolo r{};
    if (mfd_s_pieno(s)) r = g.pieno_pagina;
    else if (altro_e_sinistro(g, s) && nell_altro(g, s, x, y)) r = g.mfd.schermo;
    else if (s.livello != 3) r = g.interno(s.vista, "mfd_s");
    if (r.w == 0) return false;
    const auto& m = g.mfd;
    const int k = volte(g, r);
    const int gx = (x - (r.x + (r.w - m.griglia_w * k) / 2)) / k, gy = (y - (r.y + (r.h - m.griglia_h * k) / 2)) / k;
    if (x < r.x || y < r.y || gx < 0 || gy < 0 || gx >= m.piano_w || gy >= m.piano_h) return false;
    a.a = s.piano_cx + (gx - m.piano_w / 2.0) * s.piano_scala;
    a.b = s.piano_cy - (gy - m.piano_h / 2.0) * s.piano_scala;
    a.c = m.raggio_piano * s.piano_scala;
    return true;
}

bool punto_in_carta(const GeometriaClic& g, const StatoInterfaccia& s, int x, int y, AzioneInterfaccia& a) {
    // la carta di controllo (F3), alla scala e al centro di adesso
    if (s.vista != "carta" || s.livello == 3 || !s.carta || !s.carta->contiene(x, y)) return false;
    s.carta->mondo(x + 0.5, y + 0.5, a.a, a.b);
    a.c = g.raggio_carta * s.carta->scala();
    return true;
}

AzioneInterfaccia della_carta(const VistaCarta& v, bool segue) {
    AzioneInterfaccia a;
    a.tipo = T::carta, a.a = v.cx(), a.b = v.cy(), a.n = v.livello(), a.segue = segue;
    return a;
}

}  // namespace

void punto_in_sorgente(const GeometriaClic& g, const StatoInterfaccia& s, int& x, int& y) {
    Rettangolo so, fi;
    if (!finestra(g, s, so, fi) || !dentro(fi, x, y)) return;
    x = so.x + (x - fi.x) / 2;
    y = so.y + (y - fi.y) / 2;
}

bool tasto_sotto(const GeometriaClic& g, const StatoInterfaccia& s, int x, int y, int& mfd, int& tasto) {
    mfd = 0;
    if (s.livello == 3) {
        mfd = s.zona == "mfd_s" ? 0 : 1;
        if (nell_altro(g, s, x, y)) {
            mfd = 1 - mfd;
            tasto = g.tasto_in_mfd(x, y);
            return tasto >= 0;
        }
        tasto = g.tasto_fascia(g.pieno_su, g.pieno_giu, x, y);
        return tasto >= 0;
    }
    punto_in_sorgente(g, s, x, y);
    return g.tasto_mfd(s.vista, x, y, mfd, tasto);
}

bool clic_sul_blocco(const GeometriaClic& g, const StatoInterfaccia& s, int x, int y, AzioneInterfaccia& a) {
    a = {};
    const auto& b = g.blocco;
    if (!s.blocco_aperto || !dentro(b.r, x, y)) return false;
    // i fogli, in alto
    if (y < b.r.y + b.testa) {
        a.tipo = T::blocco_foglio;
        a.n = std::clamp((x - b.r.x) * b.fogli / b.r.w, 0, b.fogli - 1);
        return true;
    }
    // il foglio 1 è la carta, senza voci; gli altri tre sono liste
    if (s.blocco_foglio == 1) return true;
    const int voce = (y - b.r.y - b.voci_y) / b.voce_h;
    if (voce < 0 || voce >= b.voci) return true;
    a.tipo = T::blocco_spunta;
    a.n = (s.blocco_foglio == 3 ? 2 : s.blocco_foglio == 2 ? 1 : 0) * b.voci + voce;
    return true;
}

AzioneInterfaccia azione_della_carta(const GeometriaClic& g, const StatoInterfaccia& s, int dx, int dy) {
    // la carta segue il mouse: il centro va al contrario
    AzioneInterfaccia a;
    if (s.vista == "carta") {
        if (!s.carta) return a;
        VistaCarta v = *s.carta;
        v.trascina(dx, dy);
        return della_carta(v, false);
    }
    const int k = pixel_per_griglia(g, s);
    if (s.pagina == Pagina::cart) {
        const double m = mfd_s_pieno(s) ? s.carta_km * 1000.0 / g.pieno_pagina.w : s.carta_km * 1000.0 / g.mfd.griglia_w / k;
        a.tipo = T::carta_mfd;
        a.a = s.carta_off[0] - dx * m;
        a.b = s.carta_off[1] + dy * m;
    } else if (s.pagina == Pagina::piano) {
        const double m = s.piano_scala / k;
        a.tipo = T::piano_sposta;
        a.a = s.piano_cx - dx * m;
        a.b = s.piano_cy + dy * m;
    }
    return a;
}

AzioneInterfaccia azione_ingrandisci(const GeometriaClic& g, const StatoInterfaccia& s, std::string_view zona, int x, int y) {
    AzioneInterfaccia a;
    if (s.livello == 3) return a;
    const int massimo = g.livello_massimo(s.vista, zona);
    if (s.livello == 2 && s.zona == zona) {
        if (massimo < 3) return a;
        a.tipo = T::ingrandisci, a.id = zona, a.n = 3, a.u = s.u, a.v = s.v;
        return a;
    }
    const Rettangolo z = g.zona(s.vista, zona);
    if (massimo < 2 || z.w <= 0) return a;
    // il punto come frazione della zona, dal centro del pixel: GeometriaClic::finestra ritrova lo stesso pixel
    a.tipo = T::ingrandisci, a.id = zona, a.n = 2;
    a.u = static_cast<float>(std::clamp((x - z.x + 0.5) / z.w, 0.0, 1.0));
    a.v = static_cast<float>(std::clamp((y - z.y + 0.5) / z.h, 0.0, 1.0));
    return a;
}

AzioneInterfaccia azione_del_clic(const GeometriaClic& g, const StatoInterfaccia& s, const ClicSchermo& clic) {
    using C = ClicSchermo::Tipo;
    AzioneInterfaccia a;
    const int x = clic.x, y = clic.y;
    if (clic.tipo == C::nessuno) return a;
    if (clic.tipo == C::rilascia) {
        if (s.manetta_presa || s.punto_preso) a.tipo = T::rilascia;
        return a;
    }
    int sx = x, sy = y;
    punto_in_sorgente(g, s, sx, sy);
    if (clic.tipo == C::trascina && s.manetta_presa) {
        // le manette seguono la mano finché il tasto è giù
        const Rettangolo z = g.zona(s.vista, "manette");
        if (z.w > 0) a.tipo = T::manetta, a.a = std::clamp((z.y + g.manette.presa_y - sy) / static_cast<double>(g.manette.corsa), 0.0, 1.0);
        return a;
    }
    if (clic.tipo == C::trascina) {
        if (s.punto_preso && (punto_in_pagina_piano(g, s, x, y, a) || punto_in_carta(g, s, x, y, a))) a.tipo = T::piano_trascina, a.c = 0.0;
        return a;
    }
    // la rotella sulla carta F3: la carta, non le zone del cockpit
    if (s.vista == "carta" && clic.tipo != C::sinistro && s.carta && s.carta->contiene(x, y)) {
        VistaCarta v = *s.carta;
        v.zoom(clic.tipo == C::ingrandisci ? 1 : -1, x, y);
        return v.livello() == s.carta->livello() ? a : della_carta(v, s.carta_segue);
    }
    if (clic.tipo == C::riduci) {
        if (s.livello > 1) a.tipo = T::indietro;
        return a;
    }
    Rettangolo so{}, fi{};
    const bool in_finestra = finestra(g, s, so, fi) && dentro(fi, x, y);
    if (clic.tipo == C::ingrandisci) {
        const std::string zona = in_finestra ? std::string(s.zona) : g.zona_ingrandibile(s.vista, x, y);
        return zona.empty() ? a : azione_ingrandisci(g, s, zona, x, y);
    }
    int mfd = 0, tasto = -1;
    if (tasto_sotto(g, s, x, y, mfd, tasto)) {
        a.tipo = T::tasto, a.parte = mfd, a.n = tasto;
        return a;
    }
    // un comando dei pannelli, anche dentro la finestra a 2×
    if (s.livello != 3)
        // 0.80.1: i comandi sull'unità dell'HUD (`hud_…`) non c'erano: coi nastri di prima lì il clic passa oltre, come allora (correzioni_0801)
        // 0.83.1: coi nastri di prima il clic cade sul comando che stava lì allora (pannelli_0831)
        if (const auto cp = g.comando_sotto(s.vista, sx, sy, &s.manette, !s.pannelli_0831); !cp.id.empty() && (s.correzioni_0801 || cp.id.rfind("hud_", 0) != 0)) {
            a.tipo = T::comando, a.id = cp.id, a.a = cp.valore, a.parte = cp.parte;
            // dove, dentro il rettangolo: nella finestra a 2× anche quale metà del pixel, perché il cartellino della lettura torni sotto il puntatore
            const double mx = in_finestra ? ((x - fi.x) % 2 ? 0.75 : 0.25) : 0.5, my = in_finestra ? ((y - fi.y) % 2 ? 0.75 : 0.25) : 0.5;
            a.u = static_cast<float>((sx - cp.r.x + mx) / cp.r.w);
            a.v = static_cast<float>((sy - cp.r.y + my) / cp.r.h);
            return a;
        }
    if (s.vista == "carta" && s.carta && dentro(g.segui, x, y)) return della_carta(*s.carta, !s.carta_segue);
    // sulla carta del tragitto, o sulla carta a pieno schermo: il gesto sul piano di volo
    if (punto_in_pagina_piano(g, s, x, y, a) || punto_in_carta(g, s, x, y, a)) a.tipo = T::piano_clic;
    return a;
}

}  // namespace prizrak
