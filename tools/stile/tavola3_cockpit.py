"""Tavole 3 e 4: il cockpit monoposto del Prizrak, di giorno e di notte (dossier 10 §4.6, §7.3, §7.6 punti 3–4).

Griglia: vista esterna 640×300, cornice 300–311 (Ekran e contatori), pannello 312–479 in 4 colonne da 160 px:
strumenti di volo, MFD sinistro (carta), MFD destro (TV e laser), SPO-15 e indicatore di firma.
Stato di volo fermo e coerente in tutti gli strumenti: 950 km/h, 120 m dal suolo, prua 247°, beccheggio −2°,
inclinazione 10° a destra, attacco a una batteria HAWK a 12,4 km.
"""
import math

import numpy as np

import palette as P
from tela import BAYER4, Tela

# stato di volo comune
V_KMH, H_RADAR, H_BARO, PRUA, BECCHEGGIO, ROLLIO, MACH, G = 950, 120, 450, 247, -2.0, 10.0, 0.78, 1.0
CX, CY = 320, 130                # linea di mira
FOCALE = 8 / math.radians(1)     # 8 px per grado


# --- vista esterna ---

def _hash(a, b, seme=0):
    h = (a * 73856093) ^ (b * 19349663) ^ (seme * 83492791)
    return (h ^ (h >> 13)) * 1274126177 & 0x7fffffff


def scena(t, notte, pal):
    luce = P.colormap_luce(pal)
    nebbia = P.colormap_nebbia(pal, P.NEBBIE["notte" if notte else "giorno"])
    livello = 3 if notte else P.LIVELLO_NORMALE
    visib = 6000.0 if notte else 26000.0
    ys, xs = np.mgrid[0:300, 0:640].astype(float)
    u, v = xs - CX, ys - CY
    fi, th = math.radians(ROLLIO), math.radians(BECCHEGGIO)
    destra = (u * math.cos(fi) - v * math.sin(fi)) / FOCALE
    giu = (u * math.sin(fi) + v * math.cos(fi)) / FOCALE
    avanti = math.cos(th) + giu * math.sin(th)
    basso = -math.sin(th) + giu * math.cos(th)
    soglia = BAYER4[ys.astype(int) % 4, xs.astype(int) % 4]

    # cielo: fascia per elevazione, gradini intermedi a retino
    elev = np.degrees(np.arctan2(-basso, np.hypot(avanti, destra)))
    fascia = np.clip(15 - elev / 30 * 15, 0, 15)
    k = np.minimum(fascia.astype(int), 14)
    cielo = np.where(soglia < (fascia - k) * 16, P.CIELO + k + 1, P.CIELO + k)
    out = cielo.astype(np.uint8)

    # colline lontane, nella foschia
    az = np.degrees(np.arctan2(destra, avanti))
    profilo = 0.55 + 0.35 * np.sin(np.radians(az * 3.1 + 40)) + 0.25 * np.sin(np.radians(az * 7.3))
    collina = (elev >= 0) & (elev < profilo)
    T = P.tab()
    base_coll = T[0, 7]
    liv_coll = 12 if not notte else 13
    out[collina] = nebbia[liv_coll, luce[livello, base_coll]]

    # terreno: campi, boschi, strade
    terra = basso > 1e-4
    tpar = np.where(terra, H_RADAR / np.where(terra, basso, 1), 0)
    fx, fr = tpar * avanti, tpar * destra
    ps = math.radians(PRUA)
    wx = fx * math.sin(ps) + fr * math.cos(ps)
    wy = fx * math.cos(ps) - fr * math.sin(ps)
    # campi stretti e lunghi come nell'Assia, orientati col reticolo delle strade
    cx_, cy_ = np.floor(wx / 90).astype(np.int64), np.floor(wy / 240).astype(np.int64)
    h = _hash(cx_, cy_)
    scelta = h % 100
    rampa = np.select([scelta < 42, scelta < 70, scelta < 88, scelta < 96], [1, 0, 3, 2], 6)
    gradino = 8 + (h >> 8) % 4 - (rampa == 3) * 1
    strada = (np.abs(((wx + 40) % 3100) - 1550) > 1538) | (np.abs(((wy + 900) % 4300) - 2150) > 2139)
    rampa = np.where(strada, 6, rampa)
    gradino = np.where(strada, 9, gradino)
    idx = T[rampa, gradino]
    idx = luce[livello][idx]
    dist = tpar * np.hypot(avanti, destra)
    lf = np.clip(dist / visib * 15, 0, 14.999)
    kf = lf.astype(int)
    a = nebbia[kf, idx]
    b = nebbia[np.minimum(kf + 1, 15), idx]
    fog = np.where(soglia < (lf - kf) * 16, b, a)
    out[terra] = fog[terra]

    if notte:
        # stelle e Luna (0,5°: 4 px di diametro, con un alone a retino)
        cielo_m = ~terra & ~collina
        rng = np.random.default_rng(7)
        stelle = (rng.random(out.shape) < 0.004) & cielo_m & (elev > 4)
        out[stelle] = np.where(rng.random(out.shape) < 0.3, 15, 7)[stelle]
        mx, my = 470, 46
        d = np.hypot(xs - mx, ys - my)
        alone = (d < 9) & cielo_m & (soglia < (9 - d) * 1.2)
        out[alone] = P.CIELO + 15
        out[(d <= 2.3) & cielo_m] = 15
    t.pix[0:300, :] = out


def tettuccio(t):
    """Arco e montanti del tettuccio, unità dell'HUD."""
    scuro, medio = P.SUKHOI, P.SUKHOI + 1
    arco = [(x, 4 + int(((x - 320) / 320) ** 2 * 38)) for x in range(0, 641, 8)]
    t.poligono([(0, 0), (640, 0)] + arco[::-1], scuro)
    t.spezzata([(x, y + 1) for x, y in arco], medio)
    t.poligono([(0, 34), (40, 0), (54, 0), (10, 300), (0, 300)], scuro)
    t.linea(54, 0, 11, 299, medio)
    t.poligono([(640, 34), (600, 0), (586, 0), (630, 300), (640, 300)], scuro)
    t.linea(586, 0, 629, 299, medio)
    # unità dell'HUD e vetro combinatore
    t.poligono([(244, 300), (252, 266), (388, 266), (396, 300)], P.NERI + 1)
    t.linea(252, 266, 388, 266, P.NERI + 3)
    t.linea(258, 266, 248, 212, P.NERI + 2)
    t.linea(382, 266, 392, 212, P.NERI + 2)


# --- HUD a fosforo, con alone di 1 px a retino ---

class Strato:
    """Disegno su maschera, poi composizione sulla tela con colore e alone."""

    def __init__(self):
        self.t = Tela(sfondo=0)

    def componi(self, dest, colore, alone, y_max=300, densita=4):
        m = self.t.pix[:y_max] > 0
        d = m.copy()
        d[1:] |= m[:-1]
        d[:-1] |= m[1:]
        d[:, 1:] |= m[:, :-1]
        d[:, :-1] |= m[:, 1:]
        bordo = d & ~m
        ys, xs = np.nonzero(bordo)
        sel = BAYER4[ys % 4, xs % 4] < densita
        dest.pix[ys[sel], xs[sel]] = alone
        dest.pix[:y_max][m] = colore


def _da_livello(wr, wd):
    """Coordinate nel piano orizzontale (destra, giù) → schermo, rimettendo il rollio."""
    fi = math.radians(ROLLIO)
    u = wr * math.cos(fi) + wd * math.sin(fi)
    v = -wr * math.sin(fi) + wd * math.cos(fi)
    return CX + u, CY + v


def hud(t, f, notte):
    s = Strato()
    h = s.t
    fos = f["fosforo_5x7"]
    h.ritaglia(200, 62, 441, 262)
    # scala di beccheggio
    for p in range(-10, 15, 5):
        wd = -FOCALE * math.tan(math.radians(p - BECCHEGGIO))
        if p == 0:
            for a, b in ((-86, -14), (14, 86)):
                h.linea(*_da_livello(a, wd), *_da_livello(b, wd), 1)
        else:
            for a, b in ((-46, -16), (16, 46)):
                if p < 0:
                    xa, ya = _da_livello(a, wd)
                    xb, yb = _da_livello(b, wd)
                    h.tratteggio(round(xa), round(ya), round(xb), round(yb), 1, 3, 2)
                else:
                    h.linea(*_da_livello(a, wd), *_da_livello(b, wd), 1)
            x, y = _da_livello(-58, wd)
            if not 64 <= y <= 196:
                continue
            fos.disegna(h, round(x) - 6, round(y) - 3, f"{abs(p)}", 1)
            x, y = _da_livello(50, wd)
            fos.disegna(h, round(x), round(y) - 3, f"{abs(p)}", 1)
    # mira fissa e vettore velocità
    h.spezzata([(CX - 12, CY), (CX - 5, CY), (CX - 3, CY + 3), (CX, CY), (CX + 3, CY + 3), (CX + 5, CY),
                (CX + 12, CY)], 1)
    vx, vy = _da_livello(0, -FOCALE * math.tan(math.radians(-3.0 - BECCHEGGIO)))
    vx, vy = round(vx), round(vy)
    h.cerchio(vx, vy, 3, 1)
    h.linea(vx - 9, vy, vx - 4, vy, 1)
    h.linea(vx + 4, vy, vx + 9, vy, 1)
    h.linea(vx, vy - 4, vx, vy - 7, 1)
    # prua in alto
    h.ritaglia(200, 36, 441, 262)
    h.linea(250, 52, 390, 52, 1)
    for gradi in range(225, 271, 5):
        x = CX + (gradi - PRUA) * 6
        if 250 <= x <= 390:
            h.linea(x, 52, x, 48 if gradi % 10 == 0 else 50, 1)
            if gradi % 10 == 0:
                fos.disegna(h, x - 5, 39, f"{gradi // 10:02d}", 1)
    h.linea(CX, 54, CX - 3, 58, 1)
    h.linea(CX, 54, CX + 3, 58, 1)
    # nastro della velocità (km/h) a sinistra
    for val in range(800, 1101, 10):
        y = CY - (val - V_KMH) * 0.8
        if 70 <= y <= 196:
            h.linea(236, round(y), 232 if val % 50 == 0 else 234, round(y), 1)
            if val % 50 == 0 and abs(val - V_KMH) > 12:
                fos.disegna(h, 230, round(y) - 3, f"{val}", 1, allinea="destra")
    h.linea(236, 70, 236, 196, 1)
    h.cornice(203, CY - 6, 26, 13, 1)
    fos.disegna(h, 205, CY - 3, f"{V_KMH}", 1)
    # nastro della quota (m) a destra, quota radar nel riquadro
    for val in range(0, 1001, 20):
        y = CY - (val - H_BARO) * 0.5
        if 70 <= y <= 196:
            h.linea(404, round(y), 408 if val % 100 == 0 else 406, round(y), 1)
            if val % 100 == 0 and abs(val - H_BARO) > 20:
                fos.disegna(h, 412, round(y) - 3, f"{val:04d}", 1)
    h.linea(404, 70, 404, 196, 1)
    h.cornice(410, CY - 6, 28, 13, 1)
    fos.disegna(h, 412, CY - 3, f"{H_BARO:04d}", 1)
    fos.disegna(h, 410, 202, f"R {H_RADAR}", 1)
    # dati a sinistra e in basso
    fos.disegna(h, 206, 202, f"M {MACH:.2f}".replace(".", ","), 1)
    fos.disegna(h, 206, 212, f"G {G:.1f}".replace(".", ","), 1)
    fos.disegna(h, 270, 224, "ATT  KAB-500L ×2", 1)
    fos.disegna(h, 270, 234, "D 12,4  T 01:32", 1)
    # bersaglio designato: rombo sulla posizione del radar HAWK
    bx, by = 356, 142
    h.spezzata([(bx, by - 5), (bx + 5, by), (bx, by + 5), (bx - 5, by), (bx, by - 5)], 1)
    # di giorno il fosforo non ha alone visibile; di notte un alone tenue, al 25 % (dossier 10 §4.3)
    s.componi(t, P.HUD + (5 if notte else 6), P.HUD + 2, densita=4 if notte else 0)


# --- strumenti a quadrante ---

def quadrante(t, f, cx, cy, r, val, vmin, vmax, a0, a1, maggiori, minori, etichette):
    bianco, nero = P.NERI + 7, P.NERI
    t.disco(cx, cy, r + 3, P.NERI + 2)
    t.cerchio(cx, cy, r + 3, P.NERI + 3)
    t.disco(cx, cy, r, nero)

    def ang(x):
        return math.radians(a0 + (x - vmin) / (vmax - vmin) * (a1 - a0))

    for x in np.arange(vmin, vmax + 1e-6, minori):
        a = ang(x)
        lung = 5 if abs((x - vmin) % maggiori) < 1e-6 else 2
        t.linea(cx + math.sin(a) * (r - 1), cy - math.cos(a) * (r - 1),
                cx + math.sin(a) * (r - 1 - lung), cy - math.cos(a) * (r - 1 - lung), bianco)
    for x, testo in etichette:
        a = ang(x)
        tx, ty = cx + math.sin(a) * (r - 10), cy - math.cos(a) * (r - 10)
        f["gost_cifre5"].disegna(t, round(tx), round(ty) - 2, testo, bianco, allinea="centro")
    a = ang(val)
    t.linea(cx - math.sin(a) * 4, cy + math.cos(a) * 4, cx + math.sin(a) * (r - 4), cy - math.cos(a) * (r - 4), bianco)
    t.disco(cx, cy, 2, P.NERI + 4)


def kpp(t, f, cx, cy, r):
    """Orizzonte alla sovietica: il beccheggio si legge sul nastro, per il rollio ruota la sagoma dell'aereo,
    scala del rollio in basso (dossier 02 §5.3, dossier 10 §4.2)."""
    t.disco(cx, cy, r + 5, P.NERI + 2)
    t.cerchio(cx, cy, r + 5, P.NERI + 3)
    t.ritaglia(cx - r, cy - r, cx + r + 1, cy + r + 1)
    px_grado = 2.2
    yo = cy - BECCHEGGIO * px_grado
    # nastro: bianco sopra, nero sotto, l'orizzonte resta orizzontale
    for yy in range(cy - r, cy + r + 1):
        dx = int(math.sqrt(max(0, r * r - (yy - cy) ** 2)))
        t.riempi(cx - dx, yy, 2 * dx + 1, 1, P.SUKHOI + 7 if yy < yo else P.NERI)
    for p in (-20, -10, 10, 20):
        y = round(yo - p * px_grado)
        col = P.NERI if p > 0 else P.SUKHOI + 7
        t.linea(cx - 8, y, cx + 8, y, col)
        f["gost_cifre5"].disegna(t, cx + 11, y - 2, str(abs(p)), col)
    t.linea(cx - r, round(yo), cx + r, round(yo), P.NERI + 4)
    t.senza_ritaglio()
    # sagoma dell'aereo, ruotata del rollio (ala destra giù)
    fi = math.radians(ROLLIO)
    c, s = math.cos(fi), math.sin(fi)

    def rot(x, y):
        return cx + x * c - y * s, cy + x * s + y * c

    arancio = P.spia(P.GIALLO, P.ACCESO)
    for a, b in (((-24, 0), (-6, 0)), ((6, 0), (24, 0)), ((-6, 0), (0, 4)), ((0, 4), (6, 0)), ((0, -2), (0, -6))):
        t.linea(*rot(*a), *rot(*b), arancio)
    t.disco(cx, cy, 1, arancio)
    # scala del rollio in basso, con l'indice che ruota con la sagoma
    for g in (-60, -45, -30, -15, 0, 15, 30, 45, 60):
        a = math.radians(g)
        r0, r1 = r + 1, r + (4 if g % 30 == 0 else 2)
        t.linea(cx - math.sin(a) * r0, cy + math.cos(a) * r0, cx - math.sin(a) * r1, cy + math.cos(a) * r1,
                P.NERI + 7)
    a = math.radians(-ROLLIO)
    ix, iy = cx - math.sin(a) * (r - 3), cy + math.cos(a) * (r - 3)
    t.disco(round(ix), round(iy), 1, arancio)


# --- pannello ---

def pannello(t, f, notte):
    b7 = f["gost_b7"]
    crema, ombra = P.NERI + 7, P.SUKHOI
    # palpebra e cornice superiore
    t.riempi(0, 300, 640, 12, P.NERI + 1)
    t.linea(0, 300, 639, 300, P.NERI + 3)
    t.riempi(0, 312, 640, 168, P.SUKHOI + 2)
    # i pannelli laterali più vecchi in turchese (dossier 10 §3.5)
    t.smusso(0, 312, 160, 168, P.SUKHOI + 4, P.SUKHOI, fondo=P.SUKHOI + 2)
    t.smusso(480, 312, 160, 168, P.TURCHESE + 4, P.TURCHESE + 1, fondo=P.TURCHESE + 2)
    for x0 in (0, 480):
        for x, y in ((x0 + 3, 315), (x0 + 154, 315), (x0 + 3, 474), (x0 + 154, 474)):
            t.vite(x, y, P.SUKHOI + 5, P.SUKHOI, P.SUKHOI + 1)
    # Ekran: striscia dei guasti
    fos = f["fosforo_5x7"]
    t.riempi(4, 302, 250, 9, P.NERI)
    fos.disegna(t, 6, 303, "EKRAN", P.AMBRA + 3)
    fos.disegna(t, 46, 303, "NESSUN GUASTO", P.AMBRA + 6)
    t.riempi(390, 302, 246, 9, P.NERI)
    fos.disegna(t, 392, 303, "CARB 6420 KG  PPR 24  PPI 18", P.AMBRA + 6)

    # colonna 1: strumenti di volo
    kpp(t, f, 80, 356, 34)
    b7.disegna(t, 130, 318, "KPP", crema, ombra=ombra)
    for cx, val, vmin, vmax, a0, a1, mag, mino, et, tit in (
            (28, V_KMH, 0, 1600, -135, 135, 400, 100, [(0, "0"), (400, "4"), (800, "8"), (1200, "12")], "V KM/H"),
            (80, H_BARO % 1000, 0, 1000, 0, 360, 200, 100, [(0, "0"), (200, "2"), (400, "4"), (600, "6"),
                                                            (800, "8")], "H M"),
            (132, H_RADAR, 0, 600, -135, 135, 200, 100, [(0, "0"), (200, "2"), (400, "4"), (600, "6")], "RV M")):
        quadrante(t, f, cx, 436, 21, val, vmin, vmax, a0, a1, mag, mino, et)
        b7.disegna(t, cx, 465, tit, crema, ombra=ombra, allinea="centro")

    # colonne 2 e 3: MFD
    mfd(t, f, 160, notte, sinistro=True)
    mfd(t, f, 320, notte, sinistro=False)

    # colonna 4: SPO-15 e indicatore di firma
    spo15(t, f, 484, 318)
    firma(t, f, 484, 402)


def mfd(t, f, x0, notte, sinistro):
    fos, b7 = f["fosforo_5x7"], f["gost_b7"]
    t.smusso(x0 + 2, 314, 156, 164, P.NERI + 4, P.NERI + 1, fondo=P.NERI + 2)
    sx, sy = x0 + 16, 340
    t.riempi(sx, sy, 128, 112, P.NERI)
    t.cornice(sx - 1, sy - 1, 130, 114, P.NERI + 1)
    tasti_su = ["CART", "NAV", "PIAN", "RCS", "PUL"] if sinistro else ["TV", "BL", "LAS", "AGG", "ARMI"]
    tasti_giu = ["MIN", "ORA", "+", "−", "MENU"] if sinistro else ["×8", "CONT", "INS", "MARC", "PAG"]
    col = P.HUD if sinistro else P.AMBRA
    for i in range(5):
        bx = sx + 4 + i * 25
        for by in (322, 458):
            t.smusso(bx, by, 18, 12, P.NERI + 4, P.NERI, fondo=P.NERI + 3)
        b7.disegna(t, bx + 9, sy + 2, tasti_su[i], col + (7 if i == (0 if sinistro else 2) else 4), allinea="centro")
        b7.disegna(t, bx + 9, sy + 103, tasti_giu[i], col + 4, allinea="centro")
    t.ritaglia(sx, sy + 11, sx + 128, sy + 101)
    if sinistro:
        pagina_carta(t, f, sx, sy, col)
    else:
        pagina_tv(t, f, sx, sy, col, notte)
    t.senza_ritaglio()


def pagina_carta(t, f, sx, sy, col):
    fos = f["fosforo_5x7"]
    ax, ay = sx + 64, sy + 92                # aereo in basso al centro, carta orientata con la prua
    rotta = [(0, 0), (-6, -22), (14, -54), (30, -78), (22, -110)]
    pts = [(ax + x, ay + y) for x, y in rotta]
    t.spezzata(pts, col + 5)
    for x, y in pts[1:]:
        t.cornice(x - 2, y - 2, 5, 5, col + 6)
    tx, ty = ax + 30, ay - 78               # bersaglio: triangolo
    t.spezzata([(tx, ty - 4), (tx + 4, ty + 3), (tx - 4, ty + 3), (tx, ty - 4)], col + 7)
    # minacce note: cerchi tratteggiati (HAWK e Gepard)
    for (mx, my, r, sigla) in ((ax + 36, ay - 74, 26, "HK"), (ax - 34, ay - 50, 12, "GP")):
        for k in range(0, 360, 12):
            a, b = math.radians(k), math.radians(k + 6)
            t.linea(mx + math.cos(a) * r, my + math.sin(a) * r, mx + math.cos(b) * r, my + math.sin(b) * r, col + 3)
        fos.disegna(t, mx - 5, my - 3, sigla, col + 4)
    # strade come puntinato tenue
    for k in range(0, 128, 3):
        t.punto(sx + k, sy + 30 + k // 3, col + 2)
    t.spezzata([(ax - 4, ay + 3), (ax, ay - 5), (ax + 4, ay + 3)], col + 7)
    t.linea(ax - 6, ay, ax + 6, ay, col + 7)
    fos.disegna(t, sx + 2, sy + 13, "N", col + 5)
    t.linea(sx + 4, sy + 22, sx + 4, sy + 28, col + 5)
    fos.disegna(t, sx + 126, sy + 92, "20 KM", col + 5, allinea="destra")
    fos.disegna(t, sx + 2, sy + 92, "PR 3", col + 5)


def pagina_tv(t, f, sx, sy, col, notte):
    """Immagine TV monocroma della batteria HAWK con il reticolo del laser (Kaira, dossier 02 §1.2)."""
    fos = f["fosforo_5x7"]
    rng = np.random.default_rng(3)
    x0, y0, w, h = sx, sy + 11, 128, 90
    ys, xs = np.mgrid[0:h, 0:w]
    base = 2.6 + 0.6 * np.sin(xs / 11.0) * np.cos(ys / 17.0) + rng.normal(0, 0.45 if not notte else 0.8, (h, w))
    # strada e piazzola
    base[np.abs((xs - 20) * 0.35 - (ys - 45)) < 2.0] = 4.6
    piazzola = (np.abs(xs - 70) < 26) & (np.abs(ys - 46) < 18)
    base[piazzola] = 3.9 + rng.normal(0, 0.3, piazzola.sum())
    # tre rampe e il radar
    for lx, ly in ((56, 38), (70, 56), (86, 40)):
        base[ly - 2:ly + 3, lx - 5:lx + 6] = 6.2
        base[ly + 3:ly + 5, lx - 5:lx + 6] = 1.2
    rr = np.hypot(xs - 80, ys - 58) < 4
    base[rr] = 6.6
    base = np.clip(base, 0, 7)
    k = base.astype(int)
    soglia = BAYER4[(ys + y0) % 4, (xs + x0) % 4]
    img = np.where(soglia < (base - k) * 16, np.minimum(k + 1, 7), k)
    t.pix[y0:y0 + h, x0:x0 + w] = (col + img).astype(np.uint8)
    # reticolo e finestra d'inseguimento
    cx, cy = x0 + 70, y0 + 46
    for a, b in (((-30, 0), (-8, 0)), ((8, 0), (30, 0)), ((0, -24), (0, -8)), ((0, 8), (0, 24))):
        t.linea(cx + a[0], cy + a[1], cx + b[0], cy + b[1], col + 7)
    t.cornice(cx - 14, cy - 12, 29, 25, col + 7)
    fos.disegna(t, x0 + 2, y0 + 2, "×8", col + 7)
    fos.disegna(t, x0 + 126, y0 + 2, "D 12,4", col + 7, allinea="destra")
    fos.disegna(t, x0 + 2, y0 + 81, "LASER PRONTO", col + 7)
    fos.disegna(t, x0 + 126, y0 + 81, "AREA", col + 7, allinea="destra")


def spo15(t, f, x0, y0):
    """Avvisatore SPO-15: settori, tipo di emettitore, potenza, aggancio (dossier 02 §4.1).
    Minaccia mostrata: il CWAR della batteria HAWK, avanti a destra a 30°, potenza media."""
    b7 = f["gost_b7"]
    t.smusso(x0, y0, 152, 80, P.NERI + 3, P.NERI, fondo=P.NERI + 1)
    b7.disegna(t, x0 + 4, y0 + 3, "SPO-15", P.NERI + 6)
    cx, cy = x0 + 62, y0 + 38
    # sagoma dell'aereo
    t.linea(cx, cy - 10, cx, cy + 10, P.NERI + 5)
    t.linea(cx - 9, cy + 1, cx + 9, cy + 1, P.NERI + 5)
    t.linea(cx - 4, cy + 9, cx + 4, cy + 9, P.NERI + 5)
    # lampade di settore: avanti 10°, 30°, 50°, 90° per lato, più due posteriori
    accese = {30}
    for lato in (-1, 1):
        for g in (10, 30, 50, 90, 150):
            a = math.radians(g * lato)
            r = 24
            lx, ly = round(cx + math.sin(a) * r), round(cy - math.cos(a) * r)
            stato = P.ACCESO if (lato == 1 and g in accese) else P.SPENTO
            if stato == P.ACCESO:
                t.disco(lx, ly, 3, P.spia(P.ROSSO, P.ALONE))
            t.disco(lx, ly, 2, P.spia(P.ROSSO, stato))
    # emisfero sopra e sotto
    t.riempi(cx - 30, cy + 26, 6, 4, P.spia(P.GIALLO, P.SPENTO))
    t.riempi(cx + 25, cy + 26, 6, 4, P.spia(P.GIALLO, P.ACCESO))
    # tipo di emettitore (sigle nostre al posto delle lettere cirilliche)
    tipi = ["CAC", "LUN", "MED", "COR", "SCO", "ALT"]
    for i, s in enumerate(tipi):
        tx, ty = x0 + 100 + (i % 2) * 24, y0 + 6 + (i // 2) * 14
        acceso = s == "MED"
        t.riempi(tx, ty, 21, 11, P.spia(P.GIALLO, P.ACCESO if acceso else P.SPENTO))
        b7.disegna(t, tx + 11, ty + 2, s, P.NERI if acceso else P.NERI + 4, allinea="centro")
    # scala della potenza: 10 lampade, accese le prime 5
    for i in range(10):
        t.riempi(x0 + 100 + i * 5, y0 + 50, 4, 6, P.spia(P.GIALLO if i < 7 else P.ROSSO, P.ACCESO if i < 5 else P.SPENTO))
    # aggancio e illuminazione continua
    t.riempi(x0 + 100, y0 + 62, 21, 11, P.spia(P.ROSSO, P.SPENTO))
    b7.disegna(t, x0 + 111, y0 + 64, "AGG", P.NERI + 4, allinea="centro")
    t.riempi(x0 + 124, y0 + 62, 21, 11, P.spia(P.ROSSO, P.SPENTO))
    b7.disegna(t, x0 + 135, y0 + 64, "CW", P.NERI + 4, allinea="centro")


def firma(t, f, x0, y0):
    """Indicatore di firma: RCS presentata per settore verso i radar noti, scala logaritmica (dossier 10 §4.6)."""
    b7, fos = f["gost_b7"], f["fosforo_5x7"]
    t.smusso(x0, y0, 152, 74, P.NERI + 3, P.NERI, fondo=P.NERI + 1)
    cx, cy, r = x0 + 36, y0 + 38, 30
    t.disco(cx, cy, r, P.NERI)
    t.cerchio(cx, cy, r, P.NERI + 4)
    t.cerchio(cx, cy, r // 2, P.NERI + 2)
    # RCS stimata in banda X per settore di 30° (dossier 01 §7.9, valori indicativi): m²
    rcs = [0.03, 0.2, 12, 20, 12, 0.5, 0.3, 0.5, 12, 20, 12, 0.2]
    for i, val in enumerate(rcs):
        lung = (math.log10(val) + 2) / 3.6 * (r - 3)        # 0,01 m² al centro, ~40 m² al bordo
        colore = P.spia(P.VERDE if val < 0.1 else P.GIALLO if val < 2 else P.ROSSO, P.ACCESO)
        for k in range(-12, 13, 3):
            a = math.radians(i * 30 + k)
            t.linea(cx, cy, cx + math.sin(a) * lung, cy - math.cos(a) * lung, colore)
    # radar noti: tacche bianche sul bordo (HAWK avanti a destra, TPS-43 a sinistra)
    for g in (30, -75):
        a = math.radians(g)
        t.linea(cx + math.sin(a) * (r - 2), cy - math.cos(a) * (r - 2), cx + math.sin(a) * (r + 3),
                cy - math.cos(a) * (r + 3), P.NERI + 7)
    t.linea(cx, cy - 4, cx, cy + 4, P.NERI + 7)
    t.linea(cx - 4, cy, cx + 4, cy, P.NERI + 7)
    b7.disegna(t, x0 + 74, y0 + 5, "FIRMA", P.NERI + 6)
    fos.disegna(t, x0 + 74, y0 + 16, "0,03 M²", P.spia(P.VERDE, P.ACCESO))
    b7.disegna(t, x0 + 74, y0 + 28, "BAIE CHIUSE", P.NERI + 6)
    b7.disegna(t, x0 + 74, y0 + 38, "CARRELLO SU", P.NERI + 6)
    # spie di stato
    for i, (s, colore, stato) in enumerate((("RAD", P.ROSSO, P.SPENTO), ("LAS", P.VERDE, P.ACCESO),
                                            ("AP", P.VERDE, P.ACCESO))):
        tx = x0 + 74 + i * 25
        t.riempi(tx, y0 + 52, 22, 11, P.spia(colore, stato))
        b7.disegna(t, tx + 11, y0 + 54, s, P.NERI if stato == P.ACCESO else P.NERI + 4, allinea="centro")


def disegna(f, notte):
    pal = P.costruisci("notte" if notte else "giorno", cockpit_notte=notte)
    t = Tela(sfondo=0)
    scena(t, notte, P.costruisci("notte" if notte else "giorno"))
    tettuccio(t)
    hud(t, f, notte)
    pannello(t, f, notte)
    return t, pal
