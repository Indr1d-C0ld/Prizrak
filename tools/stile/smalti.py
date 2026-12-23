"""Le icone degli obiettivi: spille smaltate da 48×48 (docs/17_progetto_obiettivi_e_statistiche.md). BOZZETTI.

Tutto lavora su indici di palette, mai su RGB. La palette è quella della carta (tools/stile/palette.py, costruisci_carta)
con 44 voci riscritte, 164–207: sono le rampe della scena che le schermate a terra non usano. Metalli e smalti stanno lì.
Una spilla: la forma dice la categoria, il metallo del bordo il grado, lo smalto del fondo è translucido su raggi incisi.
Una luce sola, dall'alto a sinistra; un contorno scuro per oggetto; il retino Bayer solo sullo smalto.
"""
import math

import numpy as np
from scipy import ndimage as nd

import palette as P
from tela import BAYER4

N = 48
TRASP = 254                                   # indice riservato, nero: qui vuol dire «niente»
YY, XX = np.mgrid[0:N, 0:N].astype(float)
XX += 0.5 - N / 2
YY += 0.5 - N / 2
RETINO = np.tile(BAYER4 / 16.0, (N // 4, N // 4))
CROCE = nd.generate_binary_structure(2, 1)

# --- le 44 voci nuove della palette della carta (PROPOSTA): nessuna schermata a terra di oggi le usa
ORO, ARGENTO, BRONZO = 164, 172, 180                      # 8 gradini
SM_ROSSO, SM_BLU, SM_VERDE, SM_NOTTE = 188, 193, 198, 203  # 5 gradini
CHIAVI = [
    (ORO, 8, [(58, 32, 10), (140, 88, 22), (224, 168, 52), (255, 236, 160)]),
    (ARGENTO, 8, [(38, 44, 58), (98, 110, 130), (172, 184, 200), (246, 250, 252)]),
    (BRONZO, 8, [(46, 20, 14), (112, 56, 32), (190, 112, 66), (250, 204, 158)]),
    (SM_ROSSO, 5, [(70, 8, 16), (164, 22, 28), (236, 84, 62)]),
    (SM_BLU, 5, [(10, 26, 72), (28, 74, 156), (96, 162, 222)]),
    (SM_VERDE, 5, [(8, 44, 34), (24, 104, 70), (112, 186, 120)]),
    (SM_NOTTE, 5, [(18, 14, 44), (52, 42, 100), (122, 108, 176)]),
]


def costruisci_smalti():
    p = P.costruisci_carta()
    for base, n, chiavi in CHIAVI:
        p[base:base + n] = [tuple(int(v) for v in c) for c in P.rampa(n, *chiavi)]
    return p


def _r(base, n):
    return list(range(base, base + n))


RAMPE = {
    "oro": _r(ORO, 8), "argento": _r(ARGENTO, 8), "bronzo": _r(BRONZO, 8),
    "rosso": _r(SM_ROSSO, 5), "blu": _r(SM_BLU, 5), "verde": _r(SM_VERDE, 5), "notte": _r(SM_NOTTE, 5),
    "acciaio": _r(P.SUKHOI, 8), "turchese": _r(P.TURCHESE, 8), "nero": _r(P.NERI, 5), "grigio": _r(P.NERI + 1, 7),
    "carta": _r(P.FOGLIO + 5, 11), "cartone": [P.BACHELITE + 1, P.BACHELITE + 2, P.BACHELITE + 3, P.LEGNO + 12, P.LEGNO + 14, P.LEGNO + 15],
    "legno": _r(P.LEGNO + 2, 13), "foto": _r(P.FOTO, 16), "scuro": _r(P.FOTO, 6),
    "fosforo": _r(P.HUD, 8), "ambra": _r(P.AMBRA, 8), "cuoio": _r(P.BACHELITE, 4),
    "fiamma": [P.FUOCO + 8, P.FUOCO + 7, P.FUOCO + 6, P.FUOCO + 5, P.FUOCO + 4, P.FUOCO + 3, P.FUOCO + 2, P.FUOCO + 1],
    "fumo": [P.FUOCO + 12, P.FUOCO + 13, P.FUOCO + 14, P.FUOCO + 15, P.FOTO + 11, P.FOTO + 13, P.FOTO + 15],
    "cielo": [P.CIELO + 1, P.CIELO + 4, P.CIELO + 8, P.CIELO + 11, P.CIELO + 15],
    "gomma": _r(P.NERI, 5), "bianco": [P.FOTO + 9, P.FOTO + 11, P.FOTO + 13, P.FOTO + 14, P.FOTO + 15],
    # gli smalti fatti con le rampe che ci sono già
    "piombo": [P.FOTO + 1, P.FOTO + 3, P.FOTO + 5, P.FOTO + 7, P.FOTO + 9], "azzurro": [P.CIELO, P.CIELO + 2, P.CIELO + 5, P.CIELO + 8, P.CIELO + 11],
    "miele": [P.AMBRA, P.AMBRA + 1, P.AMBRA + 2, P.AMBRA + 3, P.AMBRA + 4], "avorio": [P.FOGLIO + 2, P.FOGLIO + 6, P.FOGLIO + 9, P.FOGLIO + 12, P.FOGLIO + 15],
    "lavagna": [P.SUKHOI, P.SUKHOI + 1, P.SUKHOI + 2, P.SUKHOI + 3, P.SUKHOI + 4],
}
NERO, BIANCO = P.NERI, 248


def ombreggia(m, smusso):
    """Da una sagoma al tono, circa −1…1: il fianco verso la luce sale, quello opposto scende, il piano resta a zero."""
    d = nd.distance_transform_edt(np.pad(m, 2))
    b = max(1.0, smusso)
    u = np.clip(d / (b + 0.5), 0, 1)
    h = nd.gaussian_filter(np.sqrt(np.clip(1 - (1 - u) ** 2, 0, 1)) * b * 0.9, 0.55)
    gy, gx = np.gradient(h)
    return ((gx * 0.55 + gy * 0.78) / np.sqrt(gx * gx + gy * gy + 1) * 1.25)[2:-2, 2:-2]


class Disegno:
    """Un oggetto fatto di sagome semplici; x a destra, y in basso, (0, 0) il centro della spilla."""

    def __init__(self, x=0.0, y=0.0, k=1.0, giro=0.0):
        a = math.radians(giro)
        dx, dy = (XX - x) / k, (YY - y) / k
        self.u, self.v = dx * math.cos(a) + dy * math.sin(a), -dx * math.sin(a) + dy * math.cos(a)
        self.k = k
        self.pix = np.full((N, N), TRASP, np.uint8)
        self.m = np.zeros((N, N), bool)

    # --- sagome
    def ell(self, x, y, rx, ry=None):
        return ((self.u - x) / rx) ** 2 + ((self.v - y) / (ry or rx)) ** 2 <= 1.0

    def ret(self, x, y, w, h, r=0.0):
        qx, qy = np.abs(self.u - x - w / 2) - (w / 2 - r), np.abs(self.v - y - h / 2) - (h / 2 - r)
        if r <= 0:
            return (qx < 1e-3) & (qy < 1e-3)
        return np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) <= r

    def pol(self, punti):
        dentro = np.zeros((N, N), bool)
        for (x0, y0), (x1, y1) in zip(punti, punti[1:] + punti[:1]):
            if y0 != y1:
                dentro ^= ((y0 > self.v) != (y1 > self.v)) & (self.u < (x1 - x0) * (self.v - y0) / (y1 - y0) + x0)
        return dentro

    def lin(self, x0, y0, x1, y1, w=1.4):
        dx, dy = x1 - x0, y1 - y0
        q = np.clip(((self.u - x0) * dx + (self.v - y0) * dy) / max(1e-6, dx * dx + dy * dy), 0, 1)
        return np.hypot(self.u - x0 - q * dx, self.v - y0 - q * dy) <= max(w / 2, 0.56 / self.k)

    def spez(self, punti, w=1.4):
        m = np.zeros((N, N), bool)
        for a, b in zip(punti, punti[1:]):
            m |= self.lin(*a, *b, w)
        return m

    def arco(self, x, y, r, a0, a1, w=1.4):
        d = np.abs(np.hypot(self.u - x, self.v - y) - r) <= max(w / 2, 0.56 / self.k)
        return d & ((np.degrees(np.arctan2(self.v - y, self.u - x)) - a0) % 360 <= ((a1 - a0) % 360 or 360))

    # --- mettere
    def su(self, m, rampa, tono=0.5, smusso=2.0, forza=0.42, stacco=True):
        """tono 0…1 lungo la rampa; smusso 0: piatto."""
        if not m.any():
            return self
        r = RAMPE[rampa]
        if stacco:                                        # il filo scuro che stacca una forma da quella sotto
            filo = nd.binary_dilation(m, CROCE) & ~m & self.m
            self.pix[filo] = r[0]
        t = np.full((N, N), float(tono)) + (ombreggia(m, smusso) * forza if smusso > 0 else 0)
        i = np.clip(np.rint(t * (len(r) - 1)), 0, len(r) - 1).astype(int)
        self.pix[m] = np.array(r, np.uint8)[i][m]
        self.m |= m
        return self

    def tinta(self, m, indice):
        self.pix[m] = indice
        self.m |= m
        return self

    def dentro(self, m, rampa, tono=0.5):
        """Un segno piatto, senza stacco, solo dove l'oggetto c'è già."""
        return self.su(m & self.m, rampa, tono, 0, stacco=False)

    def punto(self, x, y, indice, w=1, h=1):
        """Pixel veri, dal centro della spilla: riflessi, spie."""
        X, Y = int(round(x + N / 2)), int(round(y + N / 2))
        self.pix[Y:Y + h, X:X + w] = indice
        self.m[Y:Y + h, X:X + w] = True
        return self

    def togli(self, m):
        self.m &= ~m
        self.pix[m] = TRASP
        return self


# ---------------------------------------------------------------- la spilla

def _regolare(lati, r, giro=0.0):
    m = np.ones((N, N), bool)
    for i in range(lati):
        a = math.radians(giro + 360.0 / lati * i)
        m &= XX * math.cos(a) + YY * math.sin(a) <= r
    return m


def _forme():
    o = Disegno()
    rr = np.hypot(XX, YY)
    ang = np.arctan2(YY, XX)
    ali = o.pol([(-24, -6), (-14, -8), (14, -8), (24, -6), (22, 0), (15, 8), (-15, 8), (-22, 0)])
    return {
        "ombra": rr <= 22.6,
        "negabilità": o.pol([(-20, -21), (0, -23), (20, -21), (20.5, -2), (17, 9), (9, 18), (0, 23.5), (-9, 18), (-17, 9), (-20.5, -2)]),
        "ricognizione": o.ret(-21.5, -21.5, 43, 43, 6),
        "volo": (rr <= 21.0) | ali,
        "rotta": np.abs(XX) ** 1.5 + np.abs(YY) ** 1.5 <= 24.0 ** 1.5,
        "armi": _regolare(6, 21.4, 30),
        "casa": _regolare(8, 21.8, 0),
        "addestramento": o.pol([(-20.5, -22), (20.5, -22), (20.5, 15), (0, 23.5), (-20.5, 15)]),
        "ordini": o.ret(-23, -19.5, 46, 39) & (np.abs(XX) + np.abs(YY) <= 36.5),
        "mondo": rr <= 21.4 + 1.5 * np.cos(ang * 12),
        "reparto": rr <= 20.2 + 3.4 * np.abs(((ang / (2 * math.pi) * 10 + 0.25) % 1.0) * 2 - 1),
    }


FORMA = _forme()
SMALTO = {"ombra": "nero", "negabilità": "piombo", "ricognizione": "turchese", "volo": "azzurro", "rotta": "verde", "armi": "lavagna", "casa": "miele",
          "addestramento": "blu", "ordini": "avorio", "mondo": "notte", "reparto": "rosso"}
METALLO = {1: "bronzo", 2: "argento", 3: "oro", 0: "acciaio"}       # 0: un obiettivo singolo


def spilla(categoria, grado=0, smalto=None):
    """Il pezzo vuoto: bordo di metallo con lo smusso, gradino interno, smalto sui raggi incisi."""
    s = FORMA[categoria]
    d = nd.distance_transform_edt(np.pad(s, 1))[1:-1, 1:-1]
    largo = 3.0 if grado < 3 else 3.6
    liscio = nd.gaussian_filter(nd.distance_transform_edt(np.pad(s, 4))[4:-4, 4:-4], 1.0)
    gy, gx = np.gradient(liscio)
    luce = (gx * 0.55 + gy * 0.83) / (np.hypot(gx, gy) + 1e-6)
    m = RAMPE[METALLO[grado]]
    t = 0.52 + luce * 0.36
    t = np.where(d > largo - 1.0, 0.44 - luce * 0.40, t)
    pix = np.full((N, N), TRASP, np.uint8)
    pix[s] = np.array(m, np.uint8)[np.clip(np.rint(t * (len(m) - 1)), 0, len(m) - 1).astype(int)][s]
    if grado == 0:                                          # i singoli: un filo d'oro dentro l'acciaio brunito
        filo = s & (d > 1.0) & (d <= 2.0)
        pix[filo] = np.array(RAMPE["oro"], np.uint8)[np.clip(np.rint((0.52 + luce * 0.34) * 7), 0, 7).astype(int)][filo]
    campo = s & (d > largo)
    e = RAMPE[smalto or SMALTO[categoria]]
    e = e if len(e) == 5 else e[:5]
    # la luce entra dall'alto a sinistra e si spegne verso il bordo opposto; i raggi incisi sotto lo smalto
    v = 2.5 - 1.9 * np.clip(np.hypot(XX + 5, YY + 8) / 27, 0, 1)
    raggi = (np.floor((np.arctan2(YY, XX) / (2 * math.pi) + 0.5) * 36) % 2) * 0.55
    v = v + raggi * np.clip(np.hypot(XX, YY) / 12, 0, 1)
    k = np.clip(np.floor(v + RETINO * 0.9), 0, 4).astype(int)
    k = np.where(d <= largo + 1.0, np.minimum(k, 0), k)     # l'ombra del bordo sullo smalto
    pix[campo] = np.array(e, np.uint8)[k][campo]
    bordo = nd.binary_dilation(np.pad(s, 0), CROCE) & ~s
    pix[bordo] = P.NERI
    if grado == 3:                                          # il terzo grado: quattro grani lucidi sul bordo
        for a in (45, 135, 225, 315):
            c = [r for r in np.arange(30, 6, -0.25) if 0 <= int(24 + r * math.cos(math.radians(a))) < N and 0 <= int(24 + r * math.sin(math.radians(a))) < N
                 and s[int(24 + r * math.sin(math.radians(a))), int(24 + r * math.cos(math.radians(a)))]][0] - 1.6
            x, y = int(round(24 + c * math.cos(math.radians(a)))), int(round(24 + c * math.sin(math.radians(a))))
            pix[max(y - 1, 0):y + 1, max(x - 1, 0):x + 1] = ORO + 7
            if 0 <= y < N and 0 <= x < N:
                pix[y, x] = ORO + 3
    return pix, campo


def monta(categoria, grado, oggetti, smalto=None):
    """La spilla con sopra gli oggetti: contorno scuro e un'ombra di un gradino sullo smalto, in basso a destra."""
    pix, campo = spilla(categoria, grado, smalto)
    for o in oggetti:
        m = o.m
        ombra = np.zeros((N, N), bool)
        ombra[2:, 1:] = m[:-2, :-1]
        ombra &= ~m & campo
        e = RAMPE[smalto or SMALTO[categoria]]
        for a, b in zip(e[1:5], e[0:4]):
            pix[ombra & (pix == a)] = b if b != e[0] else e[0]
        contorno = nd.binary_dilation(m, CROCE) & ~m
        pix[contorno] = P.NERI
        pix[m] = o.pix[m]
    return pix


# ---------------------------------------------------------------- i soggetti

SAGOMA = [(0, -38), (5, -26), (9, -8), (38, 20), (38, 26), (12, 22), (16, 33), (5, 30), (0, 32)]


def _aereo(o, x, y, k, rampa="nero", tono=0.55, giro=0.0, smusso=1.5):
    a = math.radians(giro)
    pt = [(px * k, py * k) for px, py in SAGOMA] + [(-px * k, py * k) for px, py in SAGOMA[::-1]]
    pt = [(x + px * math.cos(a) - py * math.sin(a), y + px * math.sin(a) + py * math.cos(a)) for px, py in pt]
    m = o.pol(pt)
    o.su(m, rampa, tono, smusso)
    return m, pt


def mai_stato_qui():
    o = Disegno()
    o.su(o.ell(0, 0, 16.5), "grigio", 0.45, 2.5)
    vetro = o.ell(0, 0, 13.6)
    o.su(vetro, "fosforo", 0.14, 0)
    raggio = np.hypot(XX, YY)
    ang = np.degrees(np.arctan2(YY, XX)) % 360
    for g, t in ((0, .52), (14, .38), (28, .26)):                       # la scia del fascio
        o.dentro(vetro & (((300 - ang) % 360) >= g) & (((300 - ang) % 360) < g + 14), "fosforo", t)
    for r in (5.0, 9.5):
        o.dentro(np.abs(raggio - r) < 0.55, "fosforo", 0.45)
    o.dentro(o.lin(-13, 0, 13, 0, 0.8) | o.lin(0, -13, 0, 13, 0.8), "fosforo", 0.42)
    a = math.radians(300)
    o.dentro(o.lin(0, 0, 13 * math.cos(a), 13 * math.sin(a), 1.2), "fosforo", 0.95)
    pt = [(px * .20 - 5.0, py * .20 + 5.5) for px, py in SAGOMA] + [(-px * .20 - 5.0, py * .20 + 5.5) for px, py in SAGOMA[::-1]]
    orlo = o.spez(pt + pt[:1], 1.0) & ((np.indices((N, N)).sum(0) % 3) > 0)
    o.dentro(orlo, "fosforo", 0.9)                                      # dove sareste: solo un tratteggio
    o.punto(-8, -11, BIANCO, 3, 1), o.punto(-10, -9, BIANCO, 1, 2)
    return [o]


def sotto_il_crinale():
    dentro = np.hypot(XX, YY) < 18.6
    b = Disegno()                                                       # il fascio passa alto, da destra a sinistra
    b.su(b.pol([(12, -10), (-20, -18), (-20, -4)]) & dentro, "ambra", 0.55, 0)
    b.dentro(b.pol([(12, -10), (-20, -14), (-20, -8)]), "ambra", 0.95)
    r = Disegno()
    monte = r.pol([(-20, 15), (-9, 13), (-3, 6), (1, 7), (8, -4), (12, -6), (20, 0), (20, 22), (-20, 22)]) & dentro
    r.su(monte, "verde", 0.42, 2.4)
    r.dentro(r.pol([(8, -3), (12, -5), (20, 1), (20, 6), (13, 1), (8, 12), (5, 20), (2, 20)]), "verde", 0.14)
    r.su(r.ret(10.6, -9, 2.2, 4), "grigio", 0.8, 1), r.su(r.ell(12.2, -11, 4.0, 2.9), "bianco", 0.75, 2)
    a = Disegno()
    _aereo(a, -6.4, 6.0, 0.24, "nero", 0.95, giro=-62, smusso=1.2)
    return [b, r, a]


def antenne_mute():
    o = Disegno(-1, 1)
    o.su(o.pol([(-5, 15), (5, 15), (2.5, 4), (-2.5, 4)]), "grigio", 0.55, 2)
    o.su(o.ret(-8, 13, 16, 3.4, 1), "grigio", 0.7, 1.4)
    p = Disegno(-3, -3, 1, -35)
    p.su(p.ell(0, 0, 6.2, 12.5), "bianco", 0.45, 4, 0.5)
    p.dentro(p.ell(1.8, 0, 4.0, 10.0), "foto", 0.42), p.dentro(p.ell(2.6, 0, 2.8, 7.5), "foto", 0.60)
    p.su(p.lin(2, 0, 9, 0, 1.6), "grigio", 0.8, 1), p.su(p.ell(9.6, 0, 1.9), "rosso", 0.7, 1.5)
    s = Disegno(8, -9)
    s.su(s.lin(-6, -6, 6, 6, 3.4) | s.lin(-6, 6, 6, -6, 3.4), "rosso", 0.7, 1.6)
    return [o, p, s]


def nessuno_chiede():
    o = Disegno(0, 0, 1, -5)
    o.su(o.pol([(-14, -11), (-5, -11), (-3, -8), (14, -8), (14, 13), (-14, 13)]), "cartone", 0.30, 1.5)
    o.su(o.ret(-12, -9.5, 24, 18), "carta", 0.85, 1)
    o.su(o.ret(-14, -6, 28, 19.5, 1.2), "cartone", 0.62, 2)
    o.dentro(o.ret(-10, -2.5, 12, 1.0) | o.ret(-10, 0.2, 8, 1.0), "cartone", 0.15)
    for x in (-1.1, 1.1):
        o.dentro(o.lin(x + 5, -6, x + 5, 13.5, 0.9), "carta", 0.9)
    c = Disegno(4.5, 6.5)
    c.su(c.ell(0, 0, 5.8) | c.ell(3.8, 3.6, 2.6) | c.ell(-4, 3, 2.4), "rosso", 0.62, 2.4)
    c.dentro(c.arco(0, 0, 3.4, 0, 360, 1.0), "rosso", 0.25)
    _stella(c, 0, 0, 2.6, "rosso", 0.95)
    return [o, c]


def _stella(o, x, y, r, rampa, tono, smusso=0.0):
    pt = []
    for i in range(10):
        a, q = math.radians(-90 + 36 * i), r if i % 2 == 0 else r * 0.42
        pt.append((x + q * math.cos(a), y + q * math.sin(a)))
    m = o.pol(pt)
    return o.su(m, rampa, tono, smusso, stacco=smusso > 0)


def niente_in_prima_pagina():
    o = Disegno(0, 0, 1, 6)
    o.su(o.ret(-12.5, -13.5, 27, 29), "carta", 0.30, 1.4)
    o.su(o.ret(-14, -15, 27, 29), "carta", 0.86, 1.4)
    o.dentro(o.ret(-12, -13, 23, 4.2), "foto", 0.16)
    for x in (-10.5, -6.5, -2.5, 1.5, 5.5):
        o.dentro(o.ret(x, -12, 2.6, 2.2), "carta", 0.95)
    o.dentro(o.ret(-12, -7, 13, 10.4) & ~o.ret(-11, -6, 11, 8.4), "foto", 0.30)   # la foto che non c'è
    o.dentro(o.lin(-11, -6, 2, 2.4, 0.8), "foto", 0.62)
    for i in range(5):
        o.dentro(o.ret(2.6, -7 + i * 2.2, 8.4 - (i == 4) * 3, 1.0), "foto", 0.48)
    for i in range(4):
        o.dentro(o.ret(-12, 5.2 + i * 2.2, 11 - (i == 3) * 4, 1.0) | o.ret(0.6, 5.2 + i * 2.2, 10.4, 1.0), "foto", 0.48)
    return [o]


def interprete():
    o = Disegno(-1, 3, 1, -12)
    o.su(o.ret(-17, -8, 34, 15), "nero", 0.55, 1.2)
    for i in range(3):
        o.dentro(o.ret(-15.6 + i * 10.6, -5, 9.6, 9), "foto", 0.80)
        o.dentro(o.pol([(-15.6 + i * 10.6, 4), (-12 + i * 10.6, -1), (-9 + i * 10.6, 2), (-6 + i * 10.6, 0), (-6 + i * 10.6, 4)]), "foto", 0.45)
    for i in range(9):
        o.dentro(o.ret(-16 + i * 3.8, -7.2, 1.7, 1.2) | o.ret(-16 + i * 3.8, 5, 1.7, 1.2), "foto", 0.95)
    l = Disegno(3, -3)
    l.su(l.lin(7, 7, 14, 14, 4.2), "legno", 0.55, 2), l.su(l.lin(6.5, 6.5, 8.5, 8.5, 4.4), "oro", 0.6, 1.5)
    l.su(l.ell(0, 0, 9.6), "oro", 0.55, 1.8)
    l.su(l.ell(0, 0, 7.4), "foto", 0.90, 0)
    l.dentro(l.ret(-7, 1.4, 14, 1) , "foto", 0.55)                       # ingrandito: un lanciatore coi missili
    l.dentro(l.ret(-4.5, -1, 9, 2.4) & l.ell(0, 0, 7.4), "foto", 0.12)
    for x in (-3.4, -0.6, 2.2):
        l.dentro(l.lin(x, -1, x + 2.6, -5.4, 1.5) & l.ell(0, 0, 7.0), "foto", 0.12)
    l.punto(-3, -7, BIANCO, 3, 1), l.punto(-5, -6, BIANCO, 1, 1)
    return [o, l]


def gomma_e_aria():
    o = Disegno(0, 1)
    o.su(o.ret(-15, 7, 30, 6.4, 3), "verde", 0.40, 2.6, 0.5)              # il rimorchio gonfiabile
    for x in (-10, 0, 10):
        o.su(o.ell(x, 13.4, 3.3), "gomma", 0.55, 1.6)
    m = Disegno(1, -2, 1, -28)
    m.su(m.ret(-14, -4.2, 24, 8.4, 4), "verde", 0.70, 3.4, 0.55)
    m.su(m.pol([(9, -4.2), (17, 0), (9, 4.2)]), "verde", 0.78, 2)
    m.su(m.pol([(-14, -4), (-18, -8), (-10, -4)]) | m.pol([(-14, 4), (-18, 8), (-10, 4)]), "verde", 0.45, 1.2)
    for x in (-7, 0, 7):
        m.dentro(m.lin(x, -4, x, 4, 1.0), "verde", 0.22)                  # le cuciture
    m.su(m.ret(-3.6, -2.6, 6.4, 5.2, 1), "cartone", 0.95, 1.2)            # la toppa
    m.dentro(m.lin(-2.0, -1.2, 1.4, 1.4, 0.8) | m.lin(-2.0, 1.4, 1.4, -1.2, 0.8), "cartone", 0.10)
    v = Disegno()
    v.su(v.spez([(-13, 7), (-17, 3), (-16, -2)], 2.0), "ambra", 0.7, 1), v.su(v.ret(-18, -6, 4, 4.4, 1), "oro", 0.6, 1.4)
    return [o, m, v]


def cinque_su_cinque():
    o = Disegno(0, 1)
    o.su(o.ret(-12.5, -15, 25, 31, 1.6), "legno", 0.55, 1.6)
    o.su(o.ret(-10.6, -11.6, 21.2, 25.6), "carta", 0.88, 1)
    for i in range(5):
        y = -8 + i * 4.6
        o.dentro(o.ret(-1.6, y, 10.6 - (i % 2) * 2.6, 1.1), "foto", 0.42)
        o.tinta(o.spez([(-8.6, y + 0.2), (-6.8, y + 2.2), (-3.2, y - 2.6)], 1.5), P.MATITA_ROSSA + 1)
    o.su(o.ret(-6, -18, 12, 5, 1.6), "argento", 0.6, 1.8), o.su(o.ell(0, -17.6, 1.6), "nero", 0.4, 0)
    return [o]


def passo_lieve():
    dentro = np.hypot(XX, YY) < 17.6
    p = Disegno()
    p.su(p.pol([(-20, 10), (20, 10), (20, 21), (-20, 21)]) & dentro, "grigio", 0.42, 1)
    p.dentro(p.ret(-13, 13.4, 7, 1.8) | p.ret(-3, 13.4, 7, 1.8) | p.ret(7, 13.4, 7, 1.8), "bianco", 0.9)
    f = Disegno()
    f.su((f.ell(-9, 8.4, 3.4, 2.6) | f.ell(-13, 7, 2.6, 2.2) | f.ell(-5, 9.4, 3, 1.8)) & dentro, "fumo", 0.85, 2)
    g = Disegno(2, 0)
    g.su(g.lin(0, -2, 9, -13, 2.0), "argento", 0.42, 1.2)
    g.su(g.ret(-2.4, -17, 4.8, 9, 1), "argento", 0.45, 1.8), g.su(g.ret(-1.5, -9, 3, 11), "argento", 0.8, 1.2)
    g.su(g.ell(0, 2.6, 8.2), "gomma", 0.55, 2.6, 0.7), g.su(g.ell(0, 2.6, 4.6), "argento", 0.55, 1.6), g.su(g.ell(0, 2.6, 1.7), "grigio", 0.3, 1)
    for a in range(0, 360, 60):
        g.dentro(g.ell(3.1 * math.cos(math.radians(a)), 2.6 + 3.1 * math.sin(math.radians(a)), 0.7), "argento", 0.12)
    return [p, f, g]


def raso_terra():
    o = Disegno()
    o.su(o.ell(0, 0, 16), "grigio", 0.45, 2.6)
    o.su(o.ell(0, 0, 13.4), "nero", 0.20, 0)
    for i in range(13):
        a = math.radians(-225 + i * 22.5)
        q = 9.8 if i % 3 else 8.4
        o.dentro(o.lin(q * math.cos(a), q * math.sin(a), 12 * math.cos(a), 12 * math.sin(a), 1.1), "bianco", 0.9 if i % 3 == 0 else 0.5)
    o.dentro(o.arco(0, 0, 12.2, 110, 158, 2.0), "fosforo", 0.85)          # il settore basso, verde
    o.dentro(o.arco(0, 0, 12.2, 92, 109, 2.0), "rosso", 0.75)
    a = math.radians(130)
    o.su(o.pol([(11 * math.cos(a), 11 * math.sin(a)), (2 * math.cos(a + 1.57), 2 * math.sin(a + 1.57)), (-4 * math.cos(a), -4 * math.sin(a)),
                (2 * math.cos(a - 1.57), 2 * math.sin(a - 1.57))]), "ambra", 0.92, 0)
    o.su(o.ell(0, 0, 2.3), "grigio", 0.7, 1.6)
    o.dentro(o.ret(3.2, -4.4, 5.2, 1) | o.ret(3.2, -2.4, 3.4, 1), "bianco", 0.6)
    o.punto(-7, -12, BIANCO, 4, 1), o.punto(-9, -10, BIANCO, 2, 1)
    return [o]


def al_minuto():
    o = Disegno()
    o.su(o.ell(0, 1, 14.6), "argento", 0.55, 2.4), o.su(o.ell(0, 1, 12), "nero", 0.18, 0)
    o.su(o.ret(-3, -17, 6, 4, 1), "argento", 0.6, 1.4), o.su(o.lin(10, -10, 12.4, -12.4, 3), "argento", 0.5, 1.2)
    for i in range(12):
        a = math.radians(30 * i - 90)
        o.dentro(o.lin(9 * math.cos(a), 1 + 9 * math.sin(a), 11 * math.cos(a), 1 + 11 * math.sin(a), 1.5 if i % 3 == 0 else 0.9), "bianco", 0.95)
    o.dentro(o.pol([(0, 1), (0, -10.4), (4.4, -9.4)]), "rosso", 0.62)     # il minuto che è concesso
    o.dentro(o.lin(0, 1, 0, -8.4, 1.6), "bianco", 1.0), o.dentro(o.lin(0, 1, 6.2, 4.4, 2.0), "bianco", 1.0)
    o.dentro(o.lin(0, 1, -7.4, 6.2, 0.9), "ambra", 0.95), o.su(o.ell(0, 1, 1.8), "argento", 0.7, 1)
    return [o]


def il_fix():
    o = Disegno()
    for i, (r, t) in enumerate(((13.5, 0.40), (13.5, 0.75))):
        for k in range(4):
            a = math.radians(90 * k + 45 * (1 - i))
            q = r if i else 9.5
            pt = [(q * math.cos(a), q * math.sin(a)), (3.2 * math.cos(a + .785), 3.2 * math.sin(a + .785)), (0, 0), (3.2 * math.cos(a - .785), 3.2 * math.sin(a - .785))]
            o.su(o.pol(pt), "argento" if i == 0 else "oro", t - 0.1, 1)
            o.dentro(o.pol([pt[0], pt[1], pt[2]]), "argento" if i == 0 else "oro", t - 0.36)
    o.su(o.ell(0, 0, 3.8), "rosso", 0.55, 1.6), o.dentro(o.ell(0, 0, 1.3), "bianco", 1.0)
    return [o]


def uno_basta():
    r = Disegno()
    r.su(r.lin(13, -15, 6.4, 10.2, 1.0), "rosso", 0.95, 0)                # il raggio
    r.su(r.pol([(-9, 13), (9, 13), (12, 16), (-12, 16)]), "grigio", 0.5, 1)
    r.su(r.ell(6, 11.6, 2.6), "fiamma", 0.75, 1.6), r.punto(5, 11, BIANCO, 2, 1)
    b = Disegno(-3.4, -3.4, 1, 48)
    b.su(b.ret(-11, -4, 20, 8, 3), "argento", 0.42, 3.4, 0.5)
    b.su(b.pol([(8, -4), (13, -2.4), (14.4, 0), (13, 2.4), (8, 4)]), "ambra", 0.55, 2)
    b.su(b.pol([(-13.5, -9), (-8, -9), (-4, -3.4), (-11, -3.4)]) | b.pol([(-13.5, 9), (-8, 9), (-4, 3.4), (-11, 3.4)]), "argento", 0.30, 1.4)
    b.su(b.pol([(4, -7.4), (7, -7.4), (7.6, -3.8), (3, -3.8)]) | b.pol([(4, 7.4), (7, 7.4), (7.6, 3.8), (3, 3.8)]), "argento", 0.30, 1.2)
    b.dentro(b.ret(-1, -4, 1.6, 8), "rosso", 0.6)
    return [r, b]


def tutto_a_casa():
    b = Disegno(-1, -2, 1, 90)
    b.su(b.ret(-13, -5, 22, 10, 4.4), "verde", 0.50, 3.8, 0.5)
    b.su(b.pol([(8, -5), (13, -2.6), (14.4, 0), (13, 2.6), (8, 5)]), "verde", 0.62, 2.2)
    b.su(b.pol([(-15, -9), (-9, -8), (-6, -4.6), (-14, -4.6)]) | b.pol([(-15, 9), (-9, 8), (-6, 4.6), (-14, 4.6)]), "verde", 0.34, 1.4)
    b.dentro(b.ret(3, -5, 1.6, 10), "ambra", 0.9)
    l = Disegno(8.4, 6)
    l.su(l.arco(0, -3.6, 4.2, 180, 360, 2.4) | l.ret(-5.4, -4, 2.4, 4) | l.ret(3, -4, 2.4, 4), "argento", 0.62, 1.4)
    l.su(l.ret(-7, -1, 14, 11, 1.6), "oro", 0.58, 2.2), l.dentro(l.ell(0, 3.4, 1.7) | l.pol([(-1, 4), (1, 4), (1.7, 7.6), (-1.7, 7.6)]), "oro", 0.02)
    n = Disegno()
    n.su(n.pol([(-6, -11), (-14, -9), (-15, 2), (-11, 0), (-8, 2), (-6, -4)]), "rosso", 0.65, 1.4)
    n.dentro(n.ret(-13, -6, 5, 1) | n.ret(-13, -4, 4, 1), "bianco", 0.9)
    return [b, n, l]


def aggancio_pulito():
    dentro = np.hypot(XX, YY) < 19.0
    giro = 52                                                           # l'asse del tubo: da in alto a destra a in basso a sinistra
    t = Disegno(0, 0, 1, giro)
    t.su(t.ret(-1.7, -26, 3.4, 17) & dentro, "gomma", 0.95, 1.4)
    c = Disegno(0, 0, 1, giro)
    c.su(c.pol([(-3.4, -7), (3.4, -7), (11.6, 6), (-11.6, 6)]), "bianco", 0.55, 2)       # il paracadute del cestello
    for x in (-7.6, -2.6, 2.6, 7.6):
        c.dentro(c.lin(x * 0.34, -7, x, 6, 1.0), "foto", 0.32)
    c.su(c.ret(-4.0, -11, 8, 5, 1.4), "grigio", 0.6, 1.8)
    c.su(c.ell(0, 6, 12.0, 4.4), "rosso", 0.62, 1.6), c.su(c.ell(0, 6, 9.4, 2.9), "nero", 0.05, 0)
    s = Disegno(0, 0, 1, giro)
    s.su(s.ret(-2.0, 5.4, 4.0, 22) & dentro, "argento", 0.60, 2.0), s.su(s.ell(0, 5.8, 2.8, 2.2), "oro", 0.7, 1.4)
    return [t, c, s]


def di_nuovo_a_casa():
    o = Disegno(0, 2)
    o.su(o.ell(0, 9, 17.4, 23) & (YY < 11), "grigio", 0.62, 3.0)
    for r in (0.94, 0.86):
        o.dentro((np.abs(np.hypot(o.u / 17.4, (o.v - 9) / 23) - r) < 0.025) & (YY < 11), "grigio", 0.36)
    vano = o.ell(0, 9, 12.6, 16.6) & (YY < 11)
    o.su(vano, "ambra", 0.62, 0)
    o.dentro(vano & (o.v < -1), "ambra", 0.45), o.dentro(vano & o.pol([(0, -9), (-11, 9), (11, 9)]), "ambra", 0.92)
    o.su(o.ret(-17.4, 9, 34.8, 4), "grigio", 0.36, 1), o.dentro(o.ret(-1, 10.4, 2, 1.6), "bianco", 0.9)
    a = Disegno(0, 5.4)                                                   # di muso, nero contro la luce: le due derive aperte
    a.su(a.pol([(-11.6, 2.0), (-3.6, -1.6), (3.6, -1.6), (11.6, 2.0), (3.6, 3.4), (-3.6, 3.4)]), "nero", 0.30, 1.2)
    a.su(a.lin(-3.4, -1, -6.8, -7.4, 1.9) | a.lin(3.4, -1, 6.8, -7.4, 1.9), "nero", 0.55, 1)
    a.su(a.pol([(-3, 0), (0, -5.4), (3, 0), (2.4, 3.4), (-2.4, 3.4)]), "nero", 0.75, 1.2), a.punto(-1, 3, P.AMBRA + 7, 2, 1)
    a.su(a.ret(-5.4, 3.4, 1.8, 2.4) | a.ret(3.6, 3.4, 1.8, 2.4) | a.ret(-0.9, 3.4, 1.8, 2.4), "gomma", 0.4, 0)
    return [o, a]


def cinque_in_pagella():
    o = Disegno(0, -1, 1, -6)
    o.su(o.ret(-11, -13, 25, 30, 1.4), "blu", 0.35, 1.4), o.su(o.ret(-12, -14, 24.4, 29, 1.2), "carta", 0.90, 1.2)
    for i in range(9):
        o.dentro(o.ret(-12, -10.6 + i * 3, 24.4, 0.9), "cielo", 0.62)
    o.dentro(o.lin(-7.4, -14, -7.4, 15, 0.8), "rosso", 0.8)
    cifra = o.spez([(6.4, -8.6), (-1.6, -8.6), (-2.6, -0.8)], 2.8) | o.arco(1.0, 3.2, 5.6, -125, 140, 2.8)
    o.tinta(cifra, P.MATITA_ROSSA + 1)
    o.tinta(o.spez([(6.4, -9.4), (-1.6, -9.4)], 0.8), P.MATITA_ROSSA + 2)
    o.tinta(o.lin(-5.6, 12.2, 8.6, 11.2, 1.0), P.MATITA_ROSSA + 1)
    return [o]


def circuito_alla_lavagna():
    o = Disegno()
    o.su(o.ret(-16, -14, 32, 24, 1.4), "legno", 0.60, 1.8), o.su(o.ret(-13.8, -11.8, 27.6, 19.6), "verde", 0.16, 0)
    o.dentro(o.arco(-6, -2, 5.6, 90, 270, 1.2) | o.arco(6, -2, 5.6, 270, 90, 1.2) | (o.ret(-6, -8.2, 12, 1.1)), "bianco", 0.85)
    o.dentro((o.ret(-6, 3.1, 12, 1.1)) & (np.floor(XX) % 4 != 0), "bianco", 0.85)
    o.dentro(o.ret(-4, 0.4, 8, 1.8), "bianco", 0.55)
    o.dentro(o.pol([(3, -10.4), (7, -7.6), (3, -4.8)]), "ambra", 0.9)
    o.su(o.ret(-16, 9.6, 32, 2.6, 0.8), "legno", 0.75, 1), o.su(o.ret(-9, 8.0, 5, 1.8), "bianco", 0.8, 0), o.su(o.ret(4, 7.6, 7, 2.4), "cartone", 0.7, 1)
    return [o]


def ricevuto_eseguo():
    f = Disegno()
    f.su(f.pol([(1, -5), (19, -13), (19, 8), (1, 2)]) & FORMA["ordini"] & (np.abs(XX) < 19), "verde", 0.85, 0)
    f.dentro(f.pol([(1, -3.6), (19, -7), (19, 2.6), (1, 0.8)]), "bianco", 0.9)
    o = Disegno(-6, -1)
    o.su(o.ret(-1.6, 7, 3.2, 8), "cuoio", 0.6, 1.4), o.su(o.ret(-4.6, 5.6, 9, 2.6, 1), "grigio", 0.5, 1.2)
    o.su(o.ret(-9, -8.6, 13, 15, 4), "acciaio", 0.45, 3), o.su(o.ret(2.6, -9.6, 5.4, 17, 1.6), "acciaio", 0.62, 1.8)
    o.su(o.ell(7.4, -1.2, 2.0, 7.0), "verde", 0.98, 1), o.su(o.arco(-3, -9, 4, 180, 360, 1.8), "grigio", 0.6, 1)
    for y in (-5, -2, 1, 4):
        o.dentro(o.ret(-7, y, 6, 1), "acciaio", 0.15)
    return [f, o]


def la_voce_sbagliata():
    o = Disegno(0, 0)
    o.su(o.arco(0, 1, 13, 180, 360, 3.2), "cuoio", 0.72, 1.6)
    for s in (-1, 1):
        o.su(o.ell(s * 12.4, 4, 4.4, 7), "nero", 0.6, 2.6), o.su(o.ell(s * 11.2, 4, 2.2, 5), "cuoio", 0.55, 1.4)
    o.su(o.spez([(-12, 10), (-8, 14.4), (-3, 14.6)], 1.6), "grigio", 0.6, 1), o.su(o.ell(-1.4, 14.4, 2.8, 2.0), "nero", 0.75, 1.4)
    p = Disegno(0, 3)
    p.su(p.arco(0, -4, 4.2, 180, 60, 2.6) | p.lin(1.6, -0.6, 0, 2.6, 2.6), "ambra", 0.85, 1.3), p.su(p.ell(0, 6.6, 1.7), "ambra", 0.85, 1.2)
    return [o, p]


def luna_nuova():
    s = Disegno()
    dentro = np.hypot(XX, YY) < 18
    for x, y, c in ((-13, -9, BIANCO), (-8, -14, P.FOTO + 12), (12, -12, BIANCO), (15, -3, P.FOTO + 11), (-16, -1, P.FOTO + 11), (3, -17, P.FOTO + 11), (-11, 1, P.FOTO + 13)):
        s.punto(x, y, c)
    l = Disegno(1, -4.5)
    l.su(l.ell(0, 0, 9.4), "nero", 0.35, 3.4, 0.4)
    l.tinta(l.ell(0, 0, 9.4) & ~l.ell(-1.0, -1.0, 9.0), P.FOTO + 14)      # il filo di luce
    for x, y, r in ((-2, -2, 1.9), (3, 2, 2.3), (-3, 4, 1.4)):
        l.dentro(l.ell(x, y, r), "nero", 0.12)
    m = Disegno()
    m.su(m.pol([(-20, 9), (-12, 5), (-6, 9), (3, 4), (11, 9), (20, 6), (20, 21), (-20, 21)]) & dentro, "acciaio", 0.12, 1.6)
    m.dentro(m.ret(-9, 13, 1.6, 1.4) | m.ret(-6, 14.6, 1.6, 1.4) | m.ret(8, 13.6, 1.6, 1.4), "ambra", 0.9)   # tre finestre accese
    return [s, l, m]


def fra_i_temporali():
    f = Disegno()
    f.su(f.pol([(1, 2), (8, 2), (3.4, 8), (8, 8), (-3, 18.6), (0, 10.4), (-4.4, 10.4)]), "fiamma", 0.86, 1.2)
    n = Disegno(0, -4)
    n.su(n.ell(-8, 2, 7.4, 6) | n.ell(0, -4, 8.8, 8) | n.ell(9, 1, 7, 6) | n.ret(-12, 1, 25, 6.8, 3), "fumo", 0.55, 4.2, 0.55)
    n.dentro(n.ell(-2, 1.2, 4.4, 2.8) & ~n.ell(-2, -0.4, 4.8, 3), "fumo", 0.28), n.dentro(n.ell(8, 3, 4, 2.6) & ~n.ell(8, 1.6, 4.4, 2.6), "fumo", 0.28)
    g = Disegno()
    for x, y in ((-12, 6), (-9, 11), (10, 7), (13, 12), (-14, 12)):
        g.su(g.lin(x, y, x - 1.6, y + 3.4, 1.0), "cielo", 0.6, 0)
    return [g, f, n]


def ore_di_volo():
    o = Disegno(0, 1)
    o.su(o.pol([(-17, -6), (-11, -12.5), (0, -14.5), (11, -12.5), (17, -6), (12, -1), (-12, -1)]), "acciaio", 0.48, 4)
    o.su(o.pol([(-12.4, -2), (12.4, -2), (12.4, 5), (-12.4, 5)]), "blu", 0.62, 1.6)
    o.dentro(o.ret(-12.4, 3.0, 25, 1.2), "oro", 0.8)
    o.su(o.pol([(-13, 4.8), (13, 4.8), (9, 11.4), (0, 13.6), (-9, 11.4)]), "nero", 0.42, 3, 0.7)
    o.dentro(o.arco(0, 0, 11.6, 60, 120, 1.0), "bianco", 0.5)
    o.su(o.ell(0, 1.0, 4.0), "oro", 0.62, 1.4), _stella(o, 0, 1.0, 3.3, "rosso", 0.72)
    o.su(o.pol([(-1.6, -7.6), (1.6, -7.6), (0, -5.4)]) | o.pol([(-9, -9.4), (-1.4, -7), (-1.4, -5.6)]) | o.pol([(9, -9.4), (1.4, -7), (1.4, -5.6)]), "oro", 0.7, 1)
    return [o]


def libretto_pieno():
    o = Disegno(0, 0, 1, -8)
    o.su(o.ret(-11, -13.6, 24, 29, 1.6), "carta", 0.55, 1), o.su(o.ret(-12.6, -15, 24, 29, 1.6), "blu", 0.38, 2)
    o.dentro(o.ret(-12.6, -15, 3.2, 29), "blu", 0.12), o.dentro(o.ret(-7, 6.4, 15, 1.1) | o.ret(-5, 9, 11, 1.1), "oro", 0.7)
    a = [(px * .20 + 1, py * .20 - 4) for px, py in SAGOMA] + [(-px * .20 + 1, py * .20 - 4) for px, py in SAGOMA[::-1]]
    o.su(o.pol(a), "oro", 0.62, 1.2)
    n = Disegno(9, 10)
    n.su(n.pol([(-3, -8), (3, -8), (3, 5), (0, 2.4), (-3, 5)]), "rosso", 0.62, 1.4)
    return [o, n]


def te_del_ritorno():
    o = Disegno(-1, 0)
    o.su(o.ret(-8, -13, 16, 25, 2), "cielo", 0.80, 1.6)
    o.dentro(o.ret(-6.6, -8.6, 13.2, 19), "fiamma", 0.12), o.dentro(o.ret(-6.6, -8.6, 13.2, 2), "fiamma", 0.45), o.dentro(o.ret(-5.4, -6, 2, 14), "fiamma", 0.38)
    c = Disegno(-1, 0)
    c.su(c.ret(-9.4, -3.6, 18.8, 17.4, 2), "argento", 0.50, 3)
    c.su(c.arco(10, 4, 5.6, 270, 90, 2.4), "argento", 0.58, 1.4)
    for y in (-1.4, 11):
        c.dentro(c.ret(-9.4, y, 18.8, 1.0), "argento", 0.18)
    _stella(c, 0, 5, 4.6, "argento", 0.95)
    c.dentro(c.arco(0, 5, 5.8, 0, 360, 0.9), "argento", 0.22)
    s = Disegno()
    s.su(s.lin(1, -9, 7, -17, 1.6), "argento", 0.8, 1)
    v = Disegno()
    v.su(v.spez([(-8, -14.6), (-6.6, -16.4), (-8, -18.4)], 1.2) | v.spez([(-4, -14.6), (-2.6, -16.4), (-4, -18.4)], 1.2), "bianco", 0.9, 0)
    return [v, s, o, c]


def buonasera_torre():
    dentro = np.hypot(XX, YY) < 18.4
    t = Disegno(8.4, 3)
    t.su(t.pol([(-3.6, 16), (3.6, 16), (2.8, -1), (-2.8, -1)]) & dentro, "bianco", 0.45, 1.8)
    t.su(t.pol([(-7, -1), (7, -1), (5.6, -8), (-5.6, -8)]), "turchese", 0.70, 1.4)
    for x in (-2.4, 2.4):
        t.dentro(t.lin(x, -8, x * 1.2, -1, 1.0), "nero", 0.3)
    t.su(t.ret(-6.4, -10.4, 12.8, 2.6, 0.8), "rosso", 0.62, 1), t.su(t.lin(0, -11, 0, -15.4, 1.0), "nero", 0.6, 0)
    a = Disegno(-6.6, 1.4, 1, -26)                                       # di muso, inclinato: dondola le ali
    a.su(a.pol([(-12, 1.4), (-3.4, -1.8), (3.4, -1.8), (12, 1.4), (3.4, 3), (-3.4, 3)]), "nero", 0.45, 1.4)
    a.su(a.lin(-3, -1, -5.8, -6.8, 1.9) | a.lin(3, -1, 5.8, -6.8, 1.9), "nero", 0.7, 1)
    a.su(a.pol([(-2.8, 0.4), (0, -4.8), (2.8, 0.4), (2.2, 3), (-2.2, 3)]), "nero", 0.9, 1.2)
    a.dentro(a.ell(-11, 1.2, 1.2), "rosso", 0.95), a.dentro(a.ell(11, 1.2, 1.2), "fosforo", 0.9)
    b = Disegno(-6.6, 1.4)
    b.su((b.arco(0, 0, 14.4, 172, 200, 1.4) | b.arco(0, 0, 14.4, 300, 326, 1.4)) & dentro, "bianco", 0.9, 0)
    return [t, b, a]


def fascicolo_smentito():
    """La cartella del fascicolo: una riga battuta a macchina cancellata a matita rossa, e quella giusta scritta sotto."""
    f = Disegno(0, 0, 1, -7)
    f.su(f.ret(-14, -13.5, 13, 5, 1.2), "cartone", 0.72, 1.4)
    f.su(f.ret(-14.5, -11, 29, 24, 1.0), "cartone", 0.52, 2.0)
    c = Disegno(1, 1, 1, -3)
    c.su(c.ret(-11, -10, 22, 22), "avorio", 0.86, 1.2)
    for y in (-7, -4):
        c.dentro(c.ret(-8.5, y, 15 if y < -5 else 11, 1.2), "nero", 0.45)
    c.dentro(c.ret(-8.5, 0, 16, 1.6), "nero", 0.35)
    c.dentro(c.lin(-9.8, 2.6, 9.2, -1.8, 1.7) | c.lin(-9.6, -1.4, 9.4, 2.4, 1.3), "rosso", 0.62)
    c.dentro(c.spez([(-8, 7.4), (-5.4, 9.8), (-0.6, 4.6)], 1.8), "rosso", 0.62)
    c.dentro(c.ret(1.6, 6.6, 7, 1.4), "blu", 0.55)
    return [f, c]


# (chiave, nome, categoria, grado, soggetto)
BOZZETTI = [
    ("mai_stato_qui", "Mai stato qui", "ombra", 0, mai_stato_qui),
    ("sotto_il_crinale", "Sotto il crinale", "ombra", 2, sotto_il_crinale),
    ("antenne_mute", "Antenne mute", "ombra", 3, antenne_mute),
    ("nessuno_chiede", "Nessuno chiede", "negabilità", 3, nessuno_chiede),
    ("prima_pagina", "Niente in prima pagina", "negabilità", 0, niente_in_prima_pagina),
    ("interprete", "L'interprete", "ricognizione", 1, interprete),
    ("gomma_e_aria", "Gomma e aria", "ricognizione", 2, gomma_e_aria),
    ("cinque_su_cinque", "Cinque su cinque", "ricognizione", 0, cinque_su_cinque),
    ("fascicolo_smentito", "Fascicolo smentito", "ricognizione", 0, fascicolo_smentito),
    ("passo_lieve", "Passo lieve", "volo", 3, passo_lieve),
    ("raso_terra", "Raso terra", "volo", 1, raso_terra),
    ("al_minuto", "Al minuto", "rotta", 2, al_minuto),
    ("il_fix", "Il punto giusto", "rotta", 1, il_fix),
    ("uno_basta", "Uno basta", "armi", 3, uno_basta),
    ("tutto_a_casa", "Tutto a casa", "armi", 1, tutto_a_casa),
    ("aggancio_pulito", "Aggancio pulito", "casa", 2, aggancio_pulito),
    ("di_nuovo_a_casa", "Di nuovo a casa", "casa", 1, di_nuovo_a_casa),
    ("cinque_in_pagella", "Cinque in pagella", "addestramento", 3, cinque_in_pagella),
    ("lavagna", "Alla lavagna", "addestramento", 1, circuito_alla_lavagna),
    ("ricevuto_eseguo", "Ricevuto, eseguo", "ordini", 2, ricevuto_eseguo),
    ("voce_sbagliata", "La voce sbagliata", "ordini", 0, la_voce_sbagliata),
    ("luna_nuova", "Luna nuova", "mondo", 2, luna_nuova),
    ("fra_i_temporali", "Fra i temporali", "mondo", 0, fra_i_temporali),
    ("ore_di_volo", "Ore di volo", "reparto", 3, ore_di_volo),
    ("libretto_pieno", "Libretto pieno", "reparto", 2, libretto_pieno),
    ("te_del_ritorno", "Il tè del ritorno", "casa", 0, te_del_ritorno),
    ("buonasera_torre", "Buonasera, torre", "volo", 0, buonasera_torre),
]


def icona(voce, grado=None):
    _, _, cat, g, soggetto = voce
    return monta(cat, g if grado is None else grado, soggetto())


def a_matita(pix, fatto=0.0, tono=13):
    """Non ancora ottenuto: la spilla è un disegno a matita sul foglio. `fatto` (0–1) ne colora la parte bassa, a righe intere."""
    pal = np.array(costruisci_smalti(), float)
    lum = (pal @ np.array([0.299, 0.587, 0.114])) / 255.0
    fuori = np.full((N, N), TRASP, np.uint8)
    m = pix != TRASP
    v = 8.6 + lum[pix] * 5.4 + RETINO * 0.9
    fuori[m] = (P.FOGLIO + np.clip(np.floor(v), 7, 15)).astype(np.uint8)[m]
    bordo = m & ~nd.binary_erosion(m, CROCE)
    fuori[bordo] = P.GRAFITE + 1
    riga = N - int(round(np.clip(fatto, 0, 1) * N))
    fuori[riga:] = np.where(m[riga:], pix[riga:], fuori[riga:])
    return fuori


def nascosto(categoria):
    """Un obiettivo nascosto non ancora preso: la forma in grafite e un punto di domanda."""
    s = FORMA[categoria]
    fuori = np.full((N, N), TRASP, np.uint8)
    fuori[s] = P.FOGLIO + 11
    fuori[s & ~nd.binary_erosion(s, CROCE)] = P.GRAFITE + 1
    o = Disegno()
    q = o.arco(0, -5, 6, 180, 70, 3.2) | o.lin(2.2, 0.4, 0, 4.6, 3.2) | o.ell(0, 10.4, 2.1)
    fuori[q] = P.GRAFITE
    return fuori


def posa(t, x, y, pix, ombra=None):
    """Mette la spilla sulla tela; `ombra`: l'indice della sua ombra sul foglio."""
    ys, xs = np.nonzero(pix != TRASP)
    if ombra is not None:
        for b, a in zip(ys, xs):
            t.punto(x + a + 2, y + b + 2, ombra)
    for b, a in zip(ys, xs):
        t.punto(x + a, y + b, int(pix[b, a]))
