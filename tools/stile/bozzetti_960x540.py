"""Bozzetti fermi della tela 960×540 (docs/14_progetto_tela_960x540.md). NON sono istantanee del gioco.

1. cockpit in volo: mondo 960×360, HUD 288×271, palpebra 12, sei colonne da 160×168 (le quattro di oggi, invariate, più
   motori a sinistra e armi a destra);
2. briefing: ordine a sinistra, carta larga, foto, profilo della rotta e legenda.

Uso: python3 -I tools/stile/bozzetti_960x540.py <radice del progetto> <cartella dem_glo90> [cockpit] [briefing]
Il fondo del cockpit (docs/immagini/tela_960/fondo_mondo_960x360.png) viene dal motore 1.5.0, `VoloProva::fotografia` in
una tela 960×360 col campo orizzontale di 76°: il disegno del mondo accetta già qualunque misura. Tutto il resto è qui.
"""
import math
import os
import sys
import tempfile

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import caratteri  # noqa: E402
import palette as P  # noqa: E402
import pannelli as W  # noqa: E402
import tavola3_cockpit as C  # noqa: E402
import tavola7_briefing as B  # noqa: E402
from carta import Carta  # noqa: E402
from tela import BAYER4, Tela  # noqa: E402

L, A = 960, 540
FOCALE = 512.0 * 1.2                  # px: stesso campo verticale di oggi (32,7°) con un mondo alto 360 invece di 300
MIRA_X, MIRA_Y = 480, 180
BECCHEGGIO = -3.0                     # quello con cui il motore ha disegnato il fondo
HUD = (336, 44, 288, 271)
CREMA, OMBRA = P.NERI + 7, P.SUKHOI


# ---------------------------------------------------------------- strumenti comuni

def sposta(t, x, y, w, h, base, n, passi, densita):
    """Schiarisce o scurisce a retino, di `passi` gradini, i pixel che stanno nella rampa [base, base+n)."""
    x0, y0, x1, y1 = max(x, 0), max(y, 0), min(x + w, t.l), min(y + h, t.a)
    ys, xs = np.mgrid[y0:y1, x0:x1]
    q = t.pix[y0:y1, x0:x1].astype(int)
    sel = (q >= base) & (q < base + n) & (BAYER4[ys % 4, xs % 4] < np.asarray(densita) * 16)
    q[sel] = np.clip(q[sel] + passi, base, base + n - 1)
    t.pix[y0:y1, x0:x1] = q.astype(np.uint8)


def vernice(t, x, y, w, h, base, rng):
    """Vernice vera di un pannello: luce che cala verso il basso, ombra sotto la palpebra, grana, graffi, bordi consumati."""
    for i in range(10):
        sposta(t, x, y + i, w, 1, base, 8, -1, 0.75 * (1 - i / 10))
    for i in range(h // 2):
        sposta(t, x, y + h // 2 + i, w, 1, base, 8, -1, 0.42 * i / (h / 2))
    q = t.pix[y:y + h, x:x + w]
    fondo = (q >= base + 1) & (q <= base + 2)
    r = rng.random(q.shape)
    q[fondo & (r < 0.012)] = base + 3
    q[fondo & (r > 0.990)] = base + 1
    for _ in range(9):
        gx, gy, n = int(rng.integers(4, w - 16)), int(rng.integers(8, h - 6)), int(rng.integers(3, 10))
        for k in range(n):
            yy, xx = gy + k // 3, gx + k
            if fondo[min(yy, h - 1), min(xx, w - 1)]:
                q[yy, xx] = base + 4
                if yy + 1 < h and fondo[yy + 1, xx]:
                    q[yy + 1, xx] = base + 1
    for _ in range(26):
        gx = int(rng.integers(2, w - 4))
        q[int(rng.choice([0, 1])), gx:gx + int(rng.integers(1, 4))] = base + 6


def riflesso(t, x, y, w, h, base, n, forza=0.19):
    """Vetro: due fasce diagonali appena più chiare, a retino rado."""
    ys, xs = np.mgrid[y:y + h, x:x + w]
    d = (xs - x) + (ys - y) * 0.7
    f = np.where((d > w * 0.18) & (d < w * 0.42), forza, 0) + np.where((d > w * 0.50) & (d < w * 0.56), forza * 0.6, 0)
    q = t.pix[y:y + h, x:x + w].astype(int)
    sel = (q >= base) & (q < base + n - 1) & (BAYER4[ys % 4, xs % 4] < f * 16)
    q[sel] += 1
    t.pix[y:y + h, x:x + w] = q.astype(np.uint8)


def ghiera(t, cx, cy, r):
    """Anello di uno strumento: chiaro in alto a sinistra, scuro in basso a destra, quattro viti."""
    for g in range(0, 360, 1):
        a = math.radians(g)
        luce = math.cos(a - math.radians(225))
        col = P.NERI + (5 if luce > 0.75 else 4 if luce > 0.2 else 3 if luce > -0.4 else 1)
        t.punto(round(cx + math.cos(a) * (r + 3)), round(cy + math.sin(a) * (r + 3)), col)
        t.punto(round(cx + math.cos(a) * (r + 4)), round(cy + math.sin(a) * (r + 4)), P.NERI + (4 if luce > 0.2 else 0))
    for sx in (-1, 1):
        for sy in (-1, 1):
            d = round((r + 5) * 0.76)
            t.vite(cx + sx * d - 1, cy + sy * d - 1, P.NERI + 6, P.NERI + 1, P.NERI + 3)


# ---------------------------------------------------------------- 1. cockpit

def abitacolo(t, rng):
    """Montanti e ciglio. Oggi i montanti tagliano gli angoli alti del vetro dell'HUD: qui restano fuori."""
    S0 = P.SUKHOI
    for lato in (-1, 1):
        def px(d):
            return MIRA_X + lato * d
        for y in range(0, 352):
            m = 172 + (y / 348.0) * 188                   # mezzeria del montante, dalla linea di mira
            largo = 6 + y * 0.022
            for k in range(-int(largo), int(largo) + 1):
                u = k * -lato / largo                      # -1 il fianco in luce (sinistra dello schermo)
                f = (0.6 - u) * 1.9
                g = int(f)
                g = g + 1 if BAYER4[y % 4, int(px(m + k)) % 4] < (f - g) * 16 else g
                t.punto(int(px(m + k)), y, S0 + min(max(g, 0), 3))
            t.punto(int(px(m - largo - 1)), y, P.NERI)     # guarnizione verso il vetro
            t.punto(int(px(m - largo - 2)), y, P.NERI + 1)
            t.punto(int(px(m + largo + 1)), y, P.NERI)
            if y % 22 == 9:                                # rivetti
                t.punto(int(px(m)), y, S0 + 5)
                t.punto(int(px(m)) + 1, y + 1, S0)
    # ciglio antiriflesso: nero opaco, più chiaro sulla cresta
    xs = np.arange(L)
    d = np.abs(xs - MIRA_X)
    cresta = np.where(d < 66, 318, 318 + 26 * (np.maximum(d - 66, 0) / 290.0) ** 1.25)
    cresta = np.where(d > 356, 351 + (d - 356) * 0.05, cresta).astype(int)
    for x in range(L):
        for y in range(max(cresta[x], 0), 360):
            p = y - cresta[x]
            f = 2.6 - p * 0.16 if p > 0 else 4.2
            k = int(max(f, 0))
            t.punto(x, y, P.NERI + min(k + (1 if BAYER4[y % 4, x % 4] < (max(f, 0) - k) * 16 else 0), 4))
    r = rng.random((360 - 318, L))
    zona = t.pix[318:360]
    zona[(r < 0.02) & (zona == P.NERI + 1)] = P.NERI + 2
    # cuciture del rivestimento
    for x in range(8, L - 8, 7):
        y = int(cresta[x]) + 5
        if y < 356 and abs(x - MIRA_X) > 70:
            t.linea(x, y, x + 3, y, P.NERI + 4)
            t.linea(x, y + 1, x + 3, y + 1, P.NERI)


def vetro_hud(t, f):
    x, y, w, h = HUD
    # vetro combinatore: velo verde rado dentro, cornice sottile, staffe
    for ax, lato in ((x - 2, 1), (x + w + 1, -1)):
        t.linea(ax, y, ax, y + h + 6, P.NERI + 1)
        t.linea(ax + lato, y, ax + lato, y + h + 6, P.NERI + 4)
        for k in (0, h // 2, h - 6):
            t.riempi(ax - 2, y + k, 5, 7, P.NERI + 2)
            t.punto(ax, y + k + 3, P.NERI + 6)
    t.linea(x - 2, y, x + w + 1, y, P.NERI + 3)
    t.punto(x, y + 1, P.CIELO + 15)
    # proiettore e pannellino di comando sul ciglio
    t.poligono([(398, 360), (414, 322), (546, 322), (562, 360)], P.NERI + 1)
    t.linea(414, 322, 546, 322, P.NERI + 5)
    t.linea(414, 323, 546, 323, P.NERI + 3)
    for k in range(38):
        t.punto(round(414 - k * 0.42), 322 + k, P.NERI + 4)
        t.punto(round(546 + k * 0.42), 322 + k, P.NERI)
    b7 = f["gost_b7"]
    for cx, s in ((432, "LUM"), (464, "SET"), (496, "G/N"), (528, "FKP")):
        b7.disegna(t, cx, 327, s, CREMA, allinea="centro")
    for cx in (432, 528):
        t.disco(cx, 346, 6, P.NERI + 2)
        t.cerchio(cx, 346, 6, P.NERI + 5)
        t.cerchio(cx, 346, 7, P.NERI)
        for g in range(0, 360, 45):
            t.punto(round(cx + 6 * math.cos(math.radians(g))), round(346 + 6 * math.sin(math.radians(g))), P.NERI + 1)
        t.linea(cx, 346, cx + 3, 342, P.NERI + 7)
    for cx, su in ((464, 1), (496, 0)):
        t.smusso(cx - 4, 338, 9, 17, P.NERI, P.NERI + 4, fondo=P.NERI)
        t.smusso(cx - 2, 339 if su else 346, 5, 8, P.NERI + 7, P.NERI + 3, fondo=P.NERI + 5)
    t.disco(546, 346, 3, P.spia(P.ROSSO, P.ALONE))
    t.disco(546, 346, 2, P.spia(P.ROSSO, P.ACCESO))


class Strato960(C.Strato):
    def __init__(self):
        self.t = Tela(L, A, sfondo=0)


def hud(t, f):
    s = Strato960()
    h, fos = s.t, f["fosforo_5x7"]
    X, Y, w, a = HUD
    cx, cy = MIRA_X, MIRA_Y

    def yb(gradi):
        return cy - FOCALE * math.tan(math.radians(gradi - BECCHEGGIO))
    # scala di beccheggio: il passo di 5° vale 54 px, ne entrano quattro senza toccare i dati
    h.ritaglia(X + 62, Y + 44, X + w - 62, Y + a - 62)
    for g in (-5, 0, 5):
        y = round(yb(g))
        if g == 0:
            h.linea(cx - 80, y, cx - 16, y, 1)
            h.linea(cx + 16, y, cx + 80, y, 1)
            continue
        for lato in (-1, 1):
            if g < 0:
                h.tratteggio(cx + lato * 20, y, cx + lato * 52, y, 1, 4, 3)
            else:
                h.linea(cx + lato * 20, y, cx + lato * 52, y, 1)
            h.linea(cx + lato * 52, y, cx + lato * 52, y + (4 if g > 0 else -4), 1)
            fos.disegna(h, cx + lato * 62, y - 3, str(abs(g)), 1, allinea="centro")
    h.senza_ritaglio()
    # prua
    by = Y + 34
    h.linea(cx - 84, by, cx + 84, by, 1)
    for g in range(56, 85):
        x = cx + (g - 70) * 6
        if abs(x - cx) <= 84:
            if g % 5 == 0:
                h.linea(x, by, x, by - (6 if g % 10 == 0 else 4), 1)
            else:
                h.linea(x, by, x, by - 1, 1)
            if g % 10 == 0:
                fos.disegna(h, x, by - 16, f"{g:03d}", 1, allinea="centro")
    h.spezzata([(cx - 4, by + 7), (cx, by + 2), (cx + 4, by + 7)], 1)
    # mira fissa e vettore di velocità
    h.spezzata([(cx - 14, cy), (cx - 6, cy), (cx - 3, cy + 4), (cx, cy), (cx + 3, cy + 4), (cx + 6, cy), (cx + 14, cy)], 1)
    vy = round(yb(-1.1))
    h.cerchio(cx + 6, vy, 4, 1)
    h.linea(cx - 6, vy, cx + 2, vy, 1)
    h.linea(cx + 10, vy, cx + 18, vy, 1)
    h.linea(cx + 6, vy - 5, cx + 6, vy - 9, 1)
    # nastri di velocità e quota
    yt0, yt1 = Y + 58, Y + a - 74
    xs, xd = X + 46, X + w - 47
    for v in range(600, 1100, 10):
        y = round(cy - (v - 819) * 0.75)
        if yt0 <= y <= yt1:
            h.linea(xs, y, xs - (6 if v % 50 == 0 else 3), y, 1)
            if v % 50 == 0 and abs(y - cy) > 17:
                fos.disegna(h, xs - 9, y - 3, str(v), 1, allinea="destra")
    for q in range(0, 1200, 20):
        y = round(cy - (q - 588) * 0.45)
        if yt0 <= y <= yt1:
            h.linea(xd, y, xd + (6 if q % 100 == 0 else 3), y, 1)
            if q % 100 == 0 and abs(y - cy) > 17:
                fos.disegna(h, xd + 9, y - 3, f"{q:4d}".strip(), 1)
    h.linea(xs, yt0, xs, yt1, 1)
    h.linea(xd, yt0, xd, yt1, 1)
    for x0, testo in ((X + 6, "819"), (X + w - 40, "588")):
        h.riempi(x0 - 1, cy - 8, 36, 17, 0)
        h.cornice(x0, cy - 7, 34, 15, 1)
        h.cornice(x0 + 2, cy - 5, 30, 11, 0)
        fos.disegna(h, x0 + 17, cy - 3, testo, 1, allinea="centro")
    # blocchi di dati: una colonna per lato, righe da 10 px, mai sopra la scala
    for i, r in enumerate(("ATT-ZEM", "KAB-500L×2")):
        fos.disegna(h, X + 5, Y + 5 + i * 10, r, 1)
    for i, r in enumerate(("RV 160", "C 4644")):
        fos.disegna(h, X + w - 5, Y + 5 + i * 10, r, 1, allinea="destra")
    base = Y + a - 48
    for i, r in enumerate(("M 0,69", "G 1,0", "CADUTA 5,6 S", "BAIE CHIUSE")):
        fos.disegna(h, X + 5, base + i * 11, r, 1)
    for i, r in enumerate(("D 6,2 KM", "T 00:27", "LASER PRONTO", "TV PUNTO")):
        fos.disegna(h, X + w - 5, base + i * 11, r, 1, allinea="destra")
    # bersaglio designato e linea di caduta
    bx, by_ = 534, 251
    h.spezzata([(bx, by_ - 8), (bx + 8, by_), (bx, by_ + 8), (bx - 8, by_), (bx, by_ - 8)], 1)
    h.punto(bx, by_, 1)
    h.tratteggio(cx + 8, vy + 6, bx - 6, by_ - 7, 1, 5, 4)
    # bordo scuro a retino solo dove dietro c'è la terra: sul cielo il fosforo si legge da sé
    cielo = (t.pix[:360] >= P.CIELO) & (t.pix[:360] < P.CIELO + 16)
    prima = t.pix[:360].copy()
    s.componi(t, P.HUD + 6, P.HUD, y_max=360, densita=10)
    via = cielo & (t.pix[:360] == P.HUD)
    t.pix[:360][via] = prima[via]


def palpebra(t, f):
    fos = f["fosforo_5x7"]
    t.riempi(0, 360, L, 12, P.NERI + 1)
    t.linea(0, 360, L - 1, 360, P.NERI + 4)
    t.linea(0, 371, L - 1, 371, P.NERI)
    for x, w, testo, col in ((8, 300, "EKRAN  NESSUN GUASTO", P.AMBRA + 6), (652, 300, "CARB 4644 KG   PPR 24   PPI 18   R-862 K20", P.AMBRA + 6)):
        t.riempi(x, 362, w, 9, P.NERI)
        fos.disegna(t, x + 4, 363, testo, col)
        riflesso(t, x, 362, w, 9, P.NERI, 8, 0.12)
    b7 = f["gost_b7"]
    for i, (testo, col) in enumerate((("INCENDIO", P.ROSSO), ("PERICOLO", P.ROSSO), ("ATTENZIONE", P.GIALLO), ("BAIE", P.GIALLO), ("LASER", P.VERDE))):
        x = 322 + i * 65
        acceso = testo == "LASER"
        t.smusso(x, 361, 60, 10, P.NERI + 4, P.NERI, fondo=P.spia(col, P.ACCESO if acceso else P.SPENTO))
        b7.disegna(t, x + 30, 362, testo, P.NERI if acceso else P.NERI + 4, allinea="centro")


def colonna_motori(t, f, x0, y0):
    W.pannello(t, x0, y0, 160, 168)
    b7 = f["gost_b7"]
    b7.disegna(t, x0 + 80, y0 + 5, "MOTORI", CREMA, ombra=OMBRA, allinea="centro")
    et = [(0, "0"), (20, "2"), (40, "4"), (60, "6"), (80, "8"), (100, "10")]
    et2 = [(0, "0"), (300, "3"), (600, "6"), (900, "9")]
    for cx, v1, v2, vmax, mag, mino, e, tit in ((34, 84, 85, 110, 20, 10, et, "N %"), (126, 640, 655, 1000, 300, 100, et2, "T °C")):
        ghiera(t, x0 + cx, y0 + 42, 22)
        W.quadrante_doppio(t, f, x0 + cx, y0 + 42, 22, v1, v2, 0, vmax, mag, mino, e, tit)
    # due colonne del carburante
    for i, (n, liv) in enumerate((("1", 0.61), ("2", 0.57))):
        bx = x0 + 68 + i * 15
        t.smusso(bx - 1, y0 + 20, 11, 58, P.NERI, P.NERI + 4, fondo=P.NERI)
        alto = int(54 * liv)
        t.riempi(bx + 1, y0 + 76 - alto, 7, alto, P.spia(P.VERDE, P.MEDIO))
        t.linea(bx + 1, y0 + 76 - alto, bx + 7, y0 + 76 - alto, P.spia(P.VERDE, P.ALONE))
        for k in range(0, 55, 9):
            t.linea(bx + 6, y0 + 22 + k, bx + 8, y0 + 22 + k, CREMA)
        b7.disegna(t, bx + 4, y0 + 81, n, CREMA, ombra=OMBRA, allinea="centro")
    # olio, idraulica
    for i, (tit, v) in enumerate((("OLIO 1", 0.6), ("OLIO 2", 0.62), ("IDR 1", 0.7), ("IDR 2", 0.68))):
        cx = x0 + 22 + i * 39
        ghiera(t, cx, y0 + 108, 11)
        C.quadrante(t, f, cx, y0 + 108, 11, v, 0, 1, -120, 120, 0.5, 0.25, [])
        b7.disegna(t, cx, y0 + 126, tit, CREMA, ombra=OMBRA, allinea="centro")
    for i, (s, col, on) in enumerate((("FORS 1", P.GIALLO, 0), ("FORS 2", P.GIALLO, 0), ("POMPE", P.VERDE, 1), ("GEN", P.VERDE, 1))):
        x = x0 + 6 + i * 37
        t.smusso(x, y0 + 146, 36, 13, P.NERI + 4, P.NERI, fondo=P.spia(col, P.ACCESO if on else P.SPENTO))
        b7.disegna(t, x + 18, y0 + 149, s, P.NERI if on else P.NERI + 4, allinea="centro")


def colonna_armi(t, f, x0, y0):
    W.pannello(t, x0, y0, 160, 168)
    b7, fos = f["gost_b7"], f["fosforo_5x7"]
    b7.disegna(t, x0 + 80, y0 + 5, "ARMI E SAU", CREMA, ombra=OMBRA, allinea="centro")
    # il ventre in sagoma con le due baie
    t.smusso(x0 + 6, y0 + 16, 92, 84, P.NERI, P.NERI + 4, fondo=P.NERI)
    cx, cy = x0 + 52, y0 + 57
    sag = [(0, -38), (5, -26), (9, -8), (38, 20), (38, 26), (12, 22), (16, 33), (5, 30), (0, 32)]
    punti = [(cx + x, cy + y) for x, y in sag] + [(cx - x, cy + y) for x, y in sag[::-1]]
    t.poligono(punti, P.NERI + 2)
    t.spezzata(punti + punti[:1], P.HUD + 4)
    for lato in (-1, 1):
        bx = cx - 7 if lato < 0 else cx + 1
        t.cornice(bx, cy - 10, 7, 26, P.HUD + 5)
        t.riempi(bx + 2, cy - 7, 3, 20, P.HUD + 6)
        t.punto(bx + 3, cy - 8, P.HUD + 7)
        t.linea(cx + lato * 25, cy + 12, cx + lato * 25, cy + 20, P.AMBRA + 6)
    fos.disegna(t, x0 + 10, y0 + 20, "KAB", P.HUD + 6)
    fos.disegna(t, x0 + 10, y0 + 89, "R-73", P.AMBRA + 6)
    fos.disegna(t, x0 + 94, y0 + 89, "2+2", P.AMBRA + 6, allinea="destra")
    riflesso(t, x0 + 7, y0 + 17, 90, 82, P.NERI, 6)
    W.leva(t, f, x0 + 128, y0 + 46, su=False, alto="ARMI", basso="SICURA", protetto="aperto")
    W.leva(t, f, x0 + 128, y0 + 86, su=True, basso="BAIE")
    for i, (s, on) in enumerate((("ORIZZ", 0), ("QUOTA", 1), ("ROTTA", 1), ("TERR", 0))):
        W.pulsante(t, f, x0 + 6 + i * 37, y0 + 110, 36, 14, s, acceso=bool(on))
    b7.disegna(t, x0 + 8, y0 + 133, "CANALE", CREMA, ombra=OMBRA)
    W.display(t, f, x0 + 50, y0 + 130, 24, 13, "20")
    b7.disegna(t, x0 + 84, y0 + 133, "ORA", CREMA, ombra=OMBRA)
    W.display(t, f, x0 + 104, y0 + 130, 50, 13, "11:24:06")
    for i, s in enumerate(("CARR", "FLAP", "FRENO")):
        x = x0 + 8 + i * 50
        t.disco(x + 4, y0 + 154, 3, P.spia(P.VERDE, P.SPENTO))
        t.cerchio(x + 4, y0 + 154, 4, P.NERI + 1)
        b7.disegna(t, x + 12, y0 + 151, s, CREMA, ombra=OMBRA)


def cockpit(radice, f):
    rng = np.random.default_rng(1986)
    pal = P.costruisci("giorno")
    t = Tela(L, A, sfondo=P.NERI + 1)
    fondo = Image.open(os.path.join(radice, "docs", "immagini", "tela_960", "fondo_mondo_960x360.png"))
    if fondo.mode != "P" or fondo.size != (L, 360):
        raise SystemExit("il fondo dev'essere 960×360 a 256 colori")
    t.pix[:360] = np.array(fondo)
    abitacolo(t, rng)
    vetro_hud(t, f)
    hud(t, f)
    # le quattro colonne di oggi, pixel per pixel, spostate di (+160, +60)
    C.V_KMH, C.H_RADAR, C.H_BARO, C.BECCHEGGIO, C.ROLLIO = 819, 160, 588, BECCHEGGIO, 0.0
    v = Tela(640, 480)
    C.pannello(v, f, False)
    t.pix[372:540, 160:800] = v.pix[312:480]
    palpebra(t, f)
    colonna_motori(t, f, 0, 372)
    colonna_armi(t, f, 800, 372)
    for x in range(0, L, 160):
        vernice(t, x, 372, 160, 168, P.TURCHESE if x == 640 else P.SUKHOI, rng)
    for x in range(160, L, 160):                       # fughe tra i pannelli
        t.linea(x - 1, 372, x - 1, 539, P.NERI)
        t.linea(x, 372, x, 539, P.SUKHOI + 5)
    ghiera(t, 240, 416, 35)
    for cx in (188, 240, 292):
        ghiera(t, cx, 496, 21)
        riflesso(t, cx - 20, 476, 40, 30, P.NERI, 4)
    for x0, base in ((336, P.HUD), (496, P.AMBRA)):    # vetro dei due MFD
        riflesso(t, x0, 400, 128, 112, P.NERI, 3)
        riflesso(t, x0, 400, 128, 112, base, 8, 0.10)
    f["gost_b7"].disegna(t, 6, 5, "BOZZETTO 960×540, NON È UN'ISTANTANEA", P.NERI + 7, ombra=P.NERI)
    return t, pal


# ---------------------------------------------------------------- 2. briefing

MX, MY, ML, MA = 354, 42, 576, 328
PX_KM = 8.0
LAT_N, LON_O = 50.655, 9.27
LAT_S, LON_E = LAT_N - MA / PX_KM / 110.95, LON_O + ML / PX_KM / 71.0
PAESI_EST = [(50.402, 10.006, "Bischofsheim", False), (50.322, 10.216, "Bad Neustadt", False), (50.520, 10.146, "Fladungen", False),
             (50.572, 9.995, "Hilders", False), (50.460, 10.232, "Ostheim", False)]
CONFINE = [(50.655, 10.02), (50.61, 10.06), (50.565, 10.055), (50.548, 10.10), (50.535, 10.19), (50.51, 10.215), (50.475, 10.225),
           (50.482, 10.2843)]
STRADE_EST = [[(50.377, 9.912), (50.402, 10.006), (50.322, 10.216)], [(50.402, 10.006), (50.520, 10.146)],
              [(50.322, 10.216), (50.460, 10.232)], [(50.575, 10.0), (50.520, 10.146)]]
ROTTA = [((50.628, 10.235), "U", (8, -4)), ((50.590, 10.120), "1", (-4, -18)), ((50.500, 10.080), "2", (9, -5)),
         ((50.425, 10.050), "PI", (9, -2)), ((50.377, 9.905), "B", (-16, 6)), ((50.330, 9.975), "3", (4, 8)),
         ((50.390, 10.150), "4", (8, 2)), ((50.530, 10.262), "R", (6, -12))]


def legno(t, rng):
    """Tavole di legno larghe 90 px con venature, fughe, nodi e l'usura del bordo."""
    ys, xs = np.mgrid[0:A, 0:L]
    tavola = ys // 90
    fase = np.array([0.0, 2.1, 4.4, 1.2, 5.3, 3.0])[tavola]
    ven = 5.2 + 1.9 * np.sin(ys / 5.0 + np.sin(xs / 120.0 + fase) * 3.2 + fase) + 0.8 * np.sin(ys / 1.7 + xs / 210.0 + fase)
    ven += np.array([0, .7, -.5, .4, -.3, .6])[tavola] + rng.normal(0, 0.35, (A, L))
    for nx, ny in ((338, 392), (944, 22), (700, 536), (4, 6)):
        d = np.hypot((xs - nx) / 2.2, ys - ny)
        ven = np.where(d < 16, 3.0 + 2.4 * np.sin(d * 1.3), ven)
    ven = np.where(ys % 90 == 0, 1.0, np.where(ys % 90 == 1, ven + 2.5, ven))
    k = np.clip(ven.astype(int), 0, 14)
    t.pix[:] = np.where(BAYER4[ys % 4, xs % 4] < (ven - k) * 16, P.LEGNO + k + 1, P.LEGNO + k).astype(np.uint8)


def ombra(t, x, y, w, h, n=7):
    """Ombra portata morbida: la rampa del legno scende di quattro gradini, sfumata a retino."""
    for i in range(n, 0, -1):
        sposta(t, x + i, y + i, w, h, P.LEGNO, 16, -1, 0.62)


def foglio(t, x, y, w, h, tono, rng, pieghe_x=(), pieghe_y=()):
    ombra(t, x, y, w, h)
    ys, xs = np.mgrid[y:y + h, x:x + w]
    f = tono + 0.45 + rng.normal(0, 0.18, (h, w)) - 0.9 * np.exp(-np.minimum.reduce([xs - x, x + w - 1 - xs, ys - y, y + h - 1 - ys]) / 5.0)
    k = np.clip(f.astype(int), 0, 14)
    t.pix[y:y + h, x:x + w] = np.where(BAYER4[ys % 4, xs % 4] < (f - k) * 16, P.FOGLIO + k + 1, P.FOGLIO + k).astype(np.uint8)
    t.linea(x, y, x + w - 1, y, P.FOGLIO + 15)
    t.linea(x, y, x, y + h - 1, P.FOGLIO + 15)
    t.linea(x, y + h - 1, x + w - 1, y + h - 1, P.FOGLIO + 7)
    t.linea(x + w - 1, y, x + w - 1, y + h - 1, P.FOGLIO + 7)


def piega(t, x, y, lung, verticale):
    """Piega della carta: un filo chiaro a retino e accanto un filo scuro, sopra qualunque inchiostro."""
    for i in range(lung):
        a, b = (x, y + i) if verticale else (x + i, y)
        if BAYER4[b % 4, a % 4] < 11:
            t.punto(a, b, P.FOGLIO + 15)
        c, d = (a + 1, b) if verticale else (a, b + 1)
        if BAYER4[d % 4, c % 4] < 7:
            t.punto(c, d, P.FOGLIO + 9)


def carta(t, f, dem, rng):
    b7, b10, b10i, a14, c5 = (f[n] for n in ("gost_b7", "gost_b10", "gost_b10i", "gost_a14", "gost_cifre5"))
    # la matita e il calcolo radar della tavola 7 leggono la finestra della carta dalle costanti del modulo
    B.MX, B.MY, B.ML, B.MA = MX, MY, ML, MA
    B.LAT_S, B.LAT_N, B.LON_O, B.LON_E = LAT_S, LAT_N, LON_O, LON_E
    foglio(t, MX - 22, 8, ML + 44, MA + 54, 13, rng)
    # sopra e sotto i 50° N i tasselli hanno un numero diverso di colonne: qui bastano quelli a nord
    with tempfile.TemporaryDirectory() as solo_nord:
        for nome in os.listdir(dem):
            if "_N50_00_E009_" in nome or "_N50_00_E010_" in nome:
                os.symlink(os.path.abspath(os.path.join(dem, nome)), os.path.join(solo_nord, nome))
        c = Carta(solo_nord, LAT_S, LAT_N, LON_O, LON_E, ML, MA)
    c.disegna(t, MX, MY)
    # lumeggiatura del rilievo: i versanti a sud-est scendono a un tono più scuro del loro colore, a retino
    gy, gx = np.gradient(c.z)
    ombre = np.clip((gx + gy) / 26.0, 0, 0.55)
    ys, xs = np.mgrid[0:MA, 0:ML]
    q = t.pix[MY:MY + MA, MX:MX + ML]
    scuro = BAYER4[(ys + MY) % 4, (xs + MX) % 4] < ombre * 16
    q[scuro & (q == P.T_BOSCO)] = P.T_BOSCO_SCURO
    q[scuro & (q == P.FOGLIO + 14)] = P.T_PRATO_OMBRA
    for nkm in range(int(LAT_S * 110.95) + 1, int(LAT_N * 110.95) + 1):
        if nkm % 4 == 0:
            y = round(MY + (LAT_N - nkm / 110.95) * 110.95 * PX_KM)
            t.linea(MX, y, MX + ML - 1, y, P.S_GRIGIO)
            for x, al in ((MX - 5, "destra"), (MX + ML + 5, "sinistra")):
                b7.disegna(t, x, y - 3, f"{nkm % 100:02d}", P.S_NERO, allinea=al)
    for ekm in range(int(2500 + (LON_O - 9) * 71.0) + 1, int(2500 + (LON_E - 9) * 71.0) + 1):
        if ekm % 4 == 0:
            x = round(MX + ((ekm - 2500) / 71.0 + 9 - LON_O) * 71.0 * PX_KM)
            t.linea(x, MY, x, MY + MA - 1, P.S_GRIGIO)
            b7.disegna(t, x, MY - 11, f"{ekm % 100:02d}", P.S_NERO, allinea="centro")
    for m in (1, 3, 4):
        t.cornice(MX - m, MY - m, ML + 2 * m, MA + 2 * m, P.S_NERO)
    b10.disegna(t, MX, 14, "M-32-XVI, XVII   FULDA, BAD NEUSTADT", P.S_NERO)
    b7.disegna(t, MX + ML, 16, "PER USO D'UFFICIO", P.S_NERO, allinea="destra")
    ym = MY + MA + 9
    b7.disegna(t, MX, ym, "1:200 000 · EDIZIONE 1983 · CURVE OGNI 40 M", P.S_NERO)
    for k in range(4):                                     # scala grafica: 5 km = 40 px
        x = MX + ML - 200 + k * 40
        t.riempi(x, ym + 1, 40, 5, P.S_NERO if k % 2 == 0 else P.FOGLIO + 14)
        t.cornice(x, ym + 1, 40, 5, P.S_NERO)
    b7.disegna(t, MX + ML - 34, ym, "20 KM", P.S_NERO)

    t.ritaglia(MX, MY, MX + ML, MY + MA)

    def pk(lat, lon):
        x, y = c.px(lat, lon)
        return MX + x, MY + y
    vis, dist = B._visibile_dal_radar(c, *B.RADAR_WK)
    prob = np.clip(1 - dist / 70_000.0, 0, 1) * vis
    passo = np.where(prob > 0.66, 7, np.where(prob > 0.45, 11, 16))
    sel = np.nonzero((prob > 0.25) & (((xs - ys) % passo) == 0) & (BAYER4[ys % 4, xs % 4] < 12))
    t.pix[MY + sel[0], MX + sel[1]] = P.MATITA_BLU + 2
    for strada in B.STRADE + STRADE_EST:
        pts = [pk(*p) for p in strada]
        for (xa, ya), (xb, yb) in zip(pts, pts[1:]):
            t.linea(xa, ya + 1, xb, yb + 1, P.S_GRIGIO)
            t.linea(xa, ya, xb, yb, P.T_STRADA)
    pts = [pk(*p) for p in B.AUTOSTRADA]
    for (xa, ya), (xb, yb) in zip(pts, pts[1:]):
        for o in (-2, 2):
            t.linea(xa + o, ya, xb + o, yb, P.S_NERO)
        for o in (-1, 0, 1):
            t.linea(xa + o, ya, xb + o, yb, P.T_CITTA)
    pts = [pk(*p) for p in CONFINE]
    for (xa, ya), (xb, yb) in zip(pts, pts[1:]):
        for o in (2, 3, 4):
            t.tratteggio(round(xa) + o, round(ya) + o, round(xb) + o, round(yb) + o, P.MATITA_ROSSA + 3, 1, 1)
        t.tratteggio(round(xa), round(ya), round(xb), round(yb), P.S_NERO, 7, 3)
    for lat, lon, nome, grande in B.PAESI + PAESI_EST:
        x, y = (int(v) for v in pk(lat, lon))
        if grande:
            r = np.random.default_rng(3)
            for dx, dy in r.normal(0, 6, (60, 2)):
                t.riempi(int(x + dx), int(y + dy), int(r.integers(2, 5)), int(r.integers(2, 4)), P.T_CITTA_SCURA if r.random() < 0.3 else P.T_CITTA)
            t.cerchio(x, y, 15, P.S_GRIGIO)
            a14.disegna(t, x - 62, y - 8, nome, P.S_NERO, ombra=P.FOGLIO + 15)
        else:
            for dx, dy, w, h in ((0, 0, 4, 2), (4, 2, 2, 3), (-3, 3, 3, 2), (1, -4, 2, 3), (-4, -2, 2, 3), (3, -3, 3, 2)):
                t.riempi(x + dx - 1, y + dy - 1, w, h, P.S_NERO)
            ovest = x + 10 + b7.misura(nome) > MX + ML              # il nome non esce dalla cornice
            b7.disegna(t, x - 8 if ovest else x + 8, y - 3, nome, P.S_NERO, ombra=P.FOGLIO + 15, allinea="destra" if ovest else "sinistra")
    wx, wy = pk(50.4977, 9.9376)
    for k in range(5):
        t.linea(wx - k, wy + k - 2, wx + k, wy + k - 2, P.S_NERO)
    b7.disegna(t, int(wx) - 62, int(wy) - 10, "Wasserkuppe", P.S_NERO, ombra=P.FOGLIO + 15)
    c5.disegna(t, int(wx) - 18, int(wy) + 1, "950", P.T_CURVE_FORTI)
    for i, ch in enumerate("RHÖN"):
        a14.disegna(t, MX + 330 + i * 26, MY + 132 + i * 13, ch, P.T_CURVE_FORTI)
    # minacce a matita blu
    for (lat, lon), r_km, sigla, dx, dy in ((B.HAWK, 20, "I-HAWK", 8, -16), (B.GEPARD, 4, "GEPARD", 20, 16), (B.RADAR_WK[:2], 0, "RADAR", 8, -4)):
        x, y = pk(lat, lon)
        rp = r_km * PX_KM
        if rp:
            for g in range(0, 360, 5):
                a1, a2 = math.radians(g), math.radians(g + 3)
                for o in (0, 1):
                    B._matita(t, x + math.cos(a1) * (rp + o), y + math.sin(a1) * (rp + o), x + math.cos(a2) * (rp + o), y + math.sin(a2) * (rp + o),
                              P.MATITA_BLU + 1, 14 - o * 7)
        t.linea(x, y + 7, x, y - 7, P.MATITA_BLU)
        t.linea(x - 4, y - 3, x, y - 7, P.MATITA_BLU)
        t.linea(x + 4, y - 3, x, y - 7, P.MATITA_BLU)
        b10i.disegna(t, int(x) + dx, int(y) + dy, sigla, P.MATITA_BLU, ombra=P.FOGLIO + 15)
    # rotta a matita rossa, tratto di 2–3 px con la grana
    pts = [(pk(*p), nome, off) for p, nome, off in ROTTA]
    for ((xa, ya), _, _), ((xb, yb), _, _) in zip(pts, pts[1:]):
        for ox, oy, d in ((0, 0, 14), (1, 0, 11), (0, 1, 8), (-1, 0, 4)):
            B._matita(t, xa + ox, ya + oy, xb + ox, yb + oy, P.MATITA_ROSSA + 1, d)
    tempi = {"1": "11:14", "2": "11:17", "PI": "11:21", "B": "11:23", "3": "11:25", "4": "11:29"}
    for (x, y), nome, (dx, dy) in pts:
        t.disco(int(x), int(y), 3, P.FOGLIO + 14)
        t.cerchio(int(x), int(y), 5, P.MATITA_ROSSA)
        t.punto(int(x), int(y), P.MATITA_ROSSA)
        b10i.disegna(t, int(x) + dx, int(y) + dy, nome, P.MATITA_ROSSA, ombra=P.FOGLIO + 15)
        if nome in tempi:
            b7.disegna(t, int(x) + dx + b10i.misura(nome) + 4, int(y) + dy + 3, tempi[nome], P.MATITA_ROSSA, ombra=P.FOGLIO + 15)
    bx, by = pk(*B.HAWK)
    for o in (0, 1):
        t.linea(bx - 8 + o, by - 8, bx + 8 + o, by + 8, P.MATITA_ROSSA)
        t.linea(bx - 8 + o, by + 8, bx + 8 + o, by - 8, P.MATITA_ROSSA)
    t.senza_ritaglio()
    for x in (MX + 124, MX + 274, MX + 424):
        piega(t, x, 9, MA + 52, True)
    piega(t, MX - 21, 204, ML + 42, False)
    return c


def ordine(t, f, rng):
    ox, oy, ol, oa = 10, 12, 312, 518
    foglio(t, ox + 5, oy + 5, ol, oa, 10, rng)              # il foglio sotto, sfalsato
    foglio(t, ox, oy, ol, oa, 12, rng)
    for y in (oy + 130, oy + 388):                          # fori del raccoglitore
        t.disco(ox + 7, y, 3, P.LEGNO + 3)
        t.cerchio(ox + 7, y, 3, P.FOGLIO + 6)
    b10 = f["gost_b10"]
    B._timbro(t, f, ox + 222, oy + 28, [caratteri.falso_cirillico("SEGRETISSIMO")], P.PENNA + 1, 3.5, rng)
    b10.disegna(t, ox + 16, oy + 14, "Foglio 1 di 2", P.PENNA + 1)
    b10.disegna(t, ox + 16, oy + 32, "Esemplare № 1", P.PENNA + 1)
    righe = ["ORDINE DI COMBATTIMENTO № 9", "al pilota del T-6S", "17 ottobre 1986, ore 10:20", "",
             "1. Situazione: prima ora delle", "   operazioni. La batteria I-HAWK", "   di Wildflecken copre il varco",
             "   della prima ondata. Posizione", "   vecchia di sei ore.", "2. Compito: distruggere i due",
             "   illuminatori della batteria", "   entro le 11:30; poi il radar", "   di scoperta.", "3. Armi: 2 KAB-500L, 2 R-73.",
             "4. Bassi per 1 e 2, attacco in", "   cabrata da PI, rientro per", "   3 e 4.", "5. Emissioni radar vietate",
             "   oltre il confine.", "6. Meteo: sereno, foschia a", "   45 km, vento 250° 4.", "7. Regole: vedi il foglio 2.", "",
             "Il comandante del reggimento", "colonnello"]
    y = oy + 74
    for r in righe:
        B._scrivi(t, f, ox + 22, y, r, rng)
        y += 16
    uy = oy + 74 + 11 * 16 + 12
    for o in (0, 1):
        B._matita(t, ox + 46, uy + o, ox + 142, uy + o, P.MATITA_ROSSA + 1, 14 - 6 * o)
    fx, fy = ox + 112, oy + 74 + 24 * 16 + 6
    t.spezzata([(fx + i * 2, fy + int(7 * math.sin(i * 0.9) + 3 * math.sin(i * 2.3))) for i in range(52)], P.PENNA)
    B._scrivi(t, f, ox + 22, oy + oa - 24, "Prot. № 0151/S   17.10.86", rng)
    piega(t, ox + 1, oy + 259, ol - 2, False)


def foto(t, f, radice, rng):
    """La stampa di ricognizione: una veduta del fondo del cockpit portata in grigio, coi bordi della stampa."""
    x, y, w, h = 334, 404, 188, 128
    foglio(t, x, y, w, h, 14, rng)
    im = Image.open(os.path.join(radice, "docs", "immagini", "tela_960", "fondo_mondo_960x360.png")).convert("L")
    g = np.array(im)[196:196 + 100, 440:440 + 176].astype(float)
    g = (g - g.min()) / (g.max() - g.min()) * 13.5 + rng.normal(0, 0.5, g.shape)
    ys, xs = np.mgrid[0:100, 0:176]
    k = np.clip(g.astype(int), 0, 14)
    t.pix[y + 6:y + 106, x + 6:x + 182] = (P.FOTO + np.where(BAYER4[ys % 4, xs % 4] < (g - k) * 16, k + 1, k)).astype(np.uint8)
    t.cornice(x + 5, y + 5, 178, 102, P.FOTO + 1)
    for o in (0, 1):
        t.cerchio(x + 100, y + 60, 15 + o, P.MATITA_ROSSA)
    f["gost_b10i"].disegna(t, x + 122, y + 40, "BERS.", P.MATITA_ROSSA, ombra=P.FOTO + 14)
    B._scrivi(t, f, x + 10, y + 111, "Foto 2  17.10.86", rng)
    t.riempi(x + 24, y - 6, 5, 26, P.GRAFITE + 2)
    t.cornice(x + 22, y - 8, 9, 30, P.GRAFITE)
    t.linea(x + 23, y - 7, x + 23, y + 20, P.GRAFITE + 3)


def profilo(t, f, c, rng):
    """Il profilo della rotta, dal rilievo vero: terreno, 100 m di margine, quota sotto cui la Wasserkuppe non vede."""
    x, y, w, h = 532, 404, 244, 128
    b7 = f["gost_b7"]
    foglio(t, x, y, w, h, 13, rng)
    b7.disegna(t, x + 8, y + 5, "PROFILO DELLA ROTTA, DA 1 A 4", P.S_NERO)
    gx, gy, gw, gh = x + 26, y + 18, w - 34, h - 47
    tratti, nomi = [], []
    for (pa, na, _), (pb, _, _) in zip(ROTTA[1:6], ROTTA[2:7]):
        nomi.append((len(tratti), na))
        (xa, ya), (xb, yb) = c.px(*pa), c.px(*pb)
        n = max(int(math.hypot(xb - xa, yb - ya)), 1)
        tratti += [(xa + (xb - xa) * i / n, ya + (yb - ya) * i / n) for i in range(n)]
    nomi.append((len(tratti) - 1, "4"))
    idx = np.linspace(0, len(tratti) - 1, gw).astype(int)
    px = np.array([tratti[i] for i in idx])
    z = c.z[px[:, 1].astype(int).clip(0, MA - 1), px[:, 0].astype(int).clip(0, ML - 1)]
    rx, ry = c.px(*B.RADAR_WK[:2])
    zr = c.z[int(ry), int(rx)] + B.RADAR_WK[2]
    vede = []
    for (qx, qy) in px:                                    # quota minima vista dal radar, terra a 4/3
        d = math.hypot(qx - rx, qy - ry) / PX_KM * 1000
        m = 0.0
        for k in range(1, 60):
            s = k / 60
            zz = c.z[int(ry + (qy - ry) * s), int(rx + (qx - rx) * s)] + s * d * (d - s * d) / (2 * 8_500_000.0)
            m = max(m, zr + (zz - zr) / s)
        vede.append(m)
    zmin, zmax = 200.0, 1100.0

    def yy(q):
        return round(gy + gh - 1 - (q - zmin) / (zmax - zmin) * (gh - 1))
    for q in (400, 600, 800, 1000):
        t.tratteggio(gx, yy(q), gx + gw - 1, yy(q), P.S_GRIGIO, 1, 3)
        f["gost_cifre5"].disegna(t, gx - 4, yy(q) - 2, str(q), P.S_NERO, allinea="destra")
    volo = z + 100
    volo = np.array([volo[max(0, i - 5):i + 6].max() for i in range(gw)])
    for i in range(gw):
        for q in range(gy, yy(min(max(vede[i], z[i]), zmax)) + 1):
            if (i - q) % 5 == 0:
                t.punto(gx + i, q, P.MATITA_BLU + 2)
        base = yy(z[i])
        for q in range(base, gy + gh):
            f_ = min((q - base) / 14.0, 1.0)
            t.punto(gx + i, q, P.T_CURVE_FORTI if q == base else P.T_CURVE if BAYER4[q % 4, (gx + i) % 4] < 9 - f_ * 6 else P.FOGLIO + 12)
        if i:
            scoperto = volo[i] > vede[i]
            t.linea(gx + i - 1, yy(volo[i - 1]), gx + i, yy(volo[i]), P.MATITA_ROSSA)
            if scoperto:
                t.punto(gx + i, yy(volo[i]) - 1, P.MATITA_ROSSA)
                t.punto(gx + i, yy(volo[i]) - 2, P.MATITA_ROSSA + 1)
    t.cornice(gx - 1, gy - 1, gw + 2, gh + 2, P.S_NERO)
    for i, nome in nomi:
        xx = gx + int(i / (len(tratti) - 1) * (gw - 1))
        t.linea(xx, gy + gh, xx, gy + gh + 2, P.S_NERO)
        b7.disegna(t, xx, gy + gh + 5, nome, P.MATITA_ROSSA, allinea="centro")
    b7.disegna(t, x + 8, y + h - 10, "ROSSO SPESSO: IN VISTA DEL RADAR", P.MATITA_ROSSA)


def legenda(t, f, rng):
    x, y, w, h = 786, 404, 164, 128
    b7 = f["gost_b7"]
    foglio(t, x, y, w, h, 14, rng)
    b7.disegna(t, x + 8, y + 6, "CARTA DI LAVORO", P.S_NERO)
    t.linea(x + 8, y + 16, x + w - 9, y + 16, P.S_NERO)
    voci = [("ROTTA, COI TEMPI", 0), ("PORTATA NOTA", 1), ("VISTO DAL RADAR A 100 M", 2), ("BERSAGLIO", 3), ("CONFINE", 4), ("BOSCO", 5)]
    for i, (testo, k) in enumerate(voci):
        yy = y + 23 + i * 13
        if k == 0:
            B._matita(t, x + 8, yy + 3, x + 28, yy + 3, P.MATITA_ROSSA + 1, 14)
            B._matita(t, x + 8, yy + 4, x + 28, yy + 4, P.MATITA_ROSSA + 1, 8)
        elif k == 1:
            t.tratteggio(x + 8, yy + 3, x + 28, yy + 3, P.MATITA_BLU + 1, 4, 3)
        elif k == 2:
            t.ritaglia(x + 8, yy - 1, x + 29, yy + 9)
            for q in range(-10, 24, 4):
                t.linea(x + 8 + q, yy + 9, x + 18 + q, yy - 1, P.MATITA_BLU + 2)
            t.senza_ritaglio()
        elif k == 3:
            t.linea(x + 14, yy - 1, x + 22, yy + 7, P.MATITA_ROSSA)
            t.linea(x + 14, yy + 7, x + 22, yy - 1, P.MATITA_ROSSA)
        elif k == 4:
            t.tratteggio(x + 8, yy + 3, x + 28, yy + 3, P.S_NERO, 7, 3)
            t.tratteggio(x + 8, yy + 5, x + 28, yy + 5, P.MATITA_ROSSA + 3, 1, 1)
        else:
            t.riempi(x + 8, yy - 1, 21, 9, P.T_BOSCO)
            t.cornice(x + 8, yy - 1, 21, 9, P.T_BOSCO_BORDO)
        b7.disegna(t, x + 36, yy, testo, P.S_NERO)
    for i, testo in enumerate(("CARICO", "DECOLLO")):
        bx = x + 8 + i * 76
        t.riempi(bx, y + h - 22, 72, 15, P.FOGLIO + 15)
        t.cornice(bx, y + h - 22, 72, 15, P.S_NERO)
        t.linea(bx + 1, y + h - 7, bx + 72, y + h - 7, P.S_GRIGIO)
        b7.disegna(t, bx + 36, y + h - 18, testo, P.S_NERO, allinea="centro")


def briefing(radice, dem, f):
    rng = np.random.default_rng(1986)
    pal = P.costruisci_carta()
    t = Tela(L, A, sfondo=P.LEGNO + 6)
    legno(t, rng)
    c = carta(t, f, dem, rng)
    ordine(t, f, rng)
    foto(t, f, radice, rng)
    profilo(t, f, c, rng)
    legenda(t, f, rng)
    f["gost_b7"].disegna(t, MX + 292, 16, "BOZZETTO 960×540, NON È UN'ISTANTANEA", P.MATITA_ROSSA)
    return t, pal


def main():
    radice, dem = sys.argv[1], sys.argv[2]
    scelte = set(sys.argv[3:]) or {"cockpit", "briefing"}
    uscita = os.path.join(radice, "docs", "immagini", "tela_960")
    f = caratteri.tutti()
    for nome, disegna in (("cockpit", lambda: cockpit(radice, f)), ("briefing", lambda: briefing(radice, dem, f))):
        if nome in scelte:
            t, pal = disegna()
            t.salva(os.path.join(uscita, f"bozzetto_{nome}.png"), pal)
            print("scritto", nome, "colori usati:", len(np.unique(t.pix)))


if __name__ == "__main__":
    main()
