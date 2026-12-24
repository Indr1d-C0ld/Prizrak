"""Le icone degli obiettivi: spille smaltate da 48×48 (docs/17_progetto_obiettivi_e_statistiche.md §4.3 e §5).

Tutto lavora su indici di palette, mai su RGB. La palette è quella della carta (tools/stile/palette.py, costruisci_carta):
metalli e smalti stanno alle voci 164–207, che le altre schermate a terra non usano.
Una spilla: la forma dice la categoria, il metallo del bordo il grado, lo smalto del fondo è translucido su raggi incisi.
Una luce sola, dall'alto a sinistra; un contorno scuro per oggetto; il retino Bayer solo sullo smalto.
I cento soggetti sono funzioni che danno una lista di Disegno, dal più lontano al più vicino; SPILLE in fondo è il catalogo.
Il file per il motore, i controlli e i fogli da guardare li fa tools/stile/spille.py.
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
DENTRO = np.maximum(np.abs(XX), np.abs(YY)) < 22                      # dove si disegna: un pixel di contorno e uno vuoto intorno

ORO, ARGENTO, BRONZO = P.SP_ORO, P.SP_ARGENTO, P.SP_BRONZO                        # 8 gradini
SM_ROSSO, SM_BLU, SM_VERDE, SM_NOTTE = P.SP_ROSSO, P.SP_BLU, P.SP_VERDE, P.SP_NOTTE  # 5 gradini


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
    "cielo16": _r(P.CIELO, 16), "acqua": [P.MATITA_BLU, P.T_ACQUA_LINEA, P.MATITA_BLU + 2, P.T_ACQUA],
    "pelle": [P.BACHELITE + 1, P.BACHELITE + 2, P.BACHELITE + 3, P.T_CURVE_FORTI, P.T_CURVE, P.T_CITTA],
    "avana": [P.LEGNO + 9, P.LEGNO + 13, P.T_CURVE_FORTI, P.T_CITTA_SCURA, P.T_CURVE, P.FOGLIO + 9],
    "penna": _r(P.PENNA, 4), "matita_r": _r(P.MATITA_ROSSA, 4), "matita_b": _r(P.MATITA_BLU, 4),
    "bosco": [P.T_BOSCO_BORDO, P.T_BOSCO_SCURO, P.T_BOSCO], "rame": [BRONZO, P.ROSSI, P.ROSSI + 1, BRONZO + 2, BRONZO + 3, BRONZO + 4, BRONZO + 5, BRONZO + 6],
    # gli smalti fatti con le rampe che ci sono già
    "piombo": [P.FOTO + 1, P.FOTO + 3, P.FOTO + 5, P.FOTO + 7, P.FOTO + 9], "azzurro": [P.CIELO, P.CIELO + 2, P.CIELO + 5, P.CIELO + 8, P.CIELO + 11],
    "miele": [P.AMBRA, P.AMBRA + 1, P.AMBRA + 2, P.AMBRA + 3, P.AMBRA + 4], "avorio": [P.FOGLIO + 2, P.FOGLIO + 6, P.FOGLIO + 9, P.FOGLIO + 12, P.FOGLIO + 15],
    "lavagna": [P.SUKHOI, P.SUKHOI + 1, P.SUKHOI + 2, P.SUKHOI + 3, P.SUKHOI + 4],
}
NERO, BIANCO = P.NERI, 248


LETTERE = {c: r.split("/") for c, r in {
    "0": "###/#.#/#.#/#.#/###", "1": ".#./##./.#./.#./###", "2": "##./..#/.#./#../###", "3": "##./..#/.#./..#/##.", "4": "#.#/#.#/###/..#/..#", "5": "###/#../##./..#/##.",
    "6": ".##/#../###/#.#/###", "7": "###/..#/.#./.#./.#.", "8": "###/#.#/###/#.#/###", "9": "###/#.#/###/..#/##.", "A": ".#./#.#/###/#.#/#.#", "C": ".##/#../#../#../.##",
    "G": ".##/#../#.#/#.#/.##", "I": "###/.#./.#./.#./###", "N": "##./#.#/#.#/#.#/#.#", "O": "###/#.#/#.#/#.#/###", "S": ".##/#../.#./..#/##.", "T": "###/.#./.#./.#./.#.",
    "U": "#.#/#.#/#.#/#.#/###", "-": ".../.../###/.../..."}.items()}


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
        self.k, self.giro = k, a
        self.pix = np.full((N, N), TRASP, np.uint8)
        self.m = np.zeros((N, N), bool)
        self.contorno = True                               # falso: un segno tracciato sullo smalto, senza contorno né ombra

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

    def tratti(self, punti, pieno=3.0, vuoto=2.0, w=1.2, chiuso=False):
        """Una spezzata tratteggiata: il passo corre lungo tutta la linea, anche sugli angoli."""
        m, s = np.zeros((N, N), bool), 0.0
        for (x0, y0), (x1, y1) in zip(punti, punti[1:] + (punti[:1] if chiuso else [])):
            q = math.hypot(x1 - x0, y1 - y0)
            t = 0.0
            while t < q:
                fase = (s + t) % (pieno + vuoto)
                fine = min(q, t + (pieno - fase if fase < pieno else pieno + vuoto - fase))
                if fase < pieno:
                    m |= self.lin(x0 + (x1 - x0) * t / q, y0 + (y1 - y0) * t / q, x0 + (x1 - x0) * fine / q, y0 + (y1 - y0) * fine / q, w)
                t = fine + 1e-6
            s += q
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

    def toni(self, m, rampa, t, stacco=True):
        """Come su(), ma il tono è una tavola 0…1 già fatta: sfumature a gradini, mai a retino."""
        if stacco:
            self.pix[nd.binary_dilation(m, CROCE) & ~m & self.m] = RAMPE[rampa][0]
        r = RAMPE[rampa]
        i = np.clip(np.rint(np.broadcast_to(t, (N, N)) * (len(r) - 1)), 0, len(r) - 1).astype(int)
        self.pix[m] = np.array(r, np.uint8)[i][m]
        self.m |= m
        return self

    def verso(self, x0, y0, x1, y1, a=0.0, b=1.0):
        """Una sfumatura lineare: a nel primo punto, b nel secondo."""
        dx, dy = x1 - x0, y1 - y0
        return a + (b - a) * np.clip(((self.u - x0) * dx + (self.v - y0) * dy) / (dx * dx + dy * dy), 0, 1)

    def canna(self, x0, y0, x1, y1, w0, rampa, a=0.10, b=0.95, w1=None, stacco=True):
        """Un cilindro (o un cono, con w1) visto di fianco: la luce gli corre lungo, dalla parte in alto a sinistra."""
        dx, dy = x1 - x0, y1 - y0
        q = math.hypot(dx, dy)
        nx, ny = -dy / q, dx / q
        lungo, largo = ((self.u - x0) * dx + (self.v - y0) * dy) / q, (self.u - x0) * nx + (self.v - y0) * ny
        w = w0 + ((w1 if w1 is not None else w0) - w0) * np.clip(lungo / q, 0, 1)
        m = (lungo >= 0) & (lungo <= q) & (np.abs(largo) <= w / 2)
        ca, sa = math.cos(self.giro), math.sin(self.giro)
        sx, sy = nx * ca - ny * sa, nx * sa + ny * ca                  # la normale sullo schermo
        verso = 1.0 if sx * -0.55 + sy * -0.83 > 0 else -1.0
        s = np.clip(largo / (w / 2 + 1e-6), -1, 1) * verso            # 1: il fianco verso la luce
        return self.toni(m, rampa, a + (b - a) * np.clip(1.0 - np.abs(s - 0.35) / 1.35, 0, 1) ** 1.15, stacco)

    def palla(self, x, y, r, rampa, a=0.05, b=0.95, ry=None, stacco=True):
        """Una sfera, o una calotta schiacciata: il lume cade in alto a sinistra."""
        ry = ry or r
        d = np.hypot((self.u - x) / r + 0.38, (self.v - y) / ry + 0.42)
        return self.toni(self.ell(x, y, r, ry), rampa, b - (b - a) * np.clip(d / 1.5, 0, 1) ** 1.2, stacco)

    def mappa(self, x, y, righe, legenda):
        """Un disegno punto per punto: le righe sono testo, la legenda dice l'indice di ogni segno; spazio e punto sono vuoti."""
        for j, r in enumerate(righe):
            for i, c in enumerate(r):
                if c not in " .":
                    self.punto(x + i, y + j, legenda[c])
        return self

    def scritta(self, x, y, testo, indice, passo=4):
        """Lettere da 3×5, punto per punto."""
        for i, c in enumerate(testo):
            self.mappa(x + i * passo, y, LETTERE[c], {"#": indice})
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
    """Le undici forme. Stanno in ±22: col contorno resta un pixel vuoto tutto intorno ai 48."""
    o = Disegno()
    rr = np.hypot(XX, YY)
    ang = np.arctan2(YY, XX)
    ali = o.pol([(-22, -6), (-14, -8), (14, -8), (22, -6), (20.6, 0), (15, 8), (-15, 8), (-20.6, 0)])
    f = {
        "ombra": rr <= 22.0,
        "negabilità": o.pol([(-20, -20), (0, -22), (20, -20), (20.5, -2), (17, 9), (9, 17), (0, 22), (-9, 17), (-17, 9), (-20.5, -2)]),
        "ricognizione": o.ret(-21.5, -21.5, 43, 43, 6),
        "volo": (rr <= 21.0) | ali,
        "rotta": np.abs(XX) ** 1.5 + np.abs(YY) ** 1.5 <= 22.6 ** 1.5,
        "armi": _regolare(6, 20.6, 30),
        "casa": _regolare(8, 21.8, 0),
        "addestramento": o.pol([(-20.5, -22), (20.5, -22), (20.5, 14), (0, 22), (-20.5, 14)]),
        "ordini": o.ret(-22, -19.5, 44, 39) & (np.abs(XX) + np.abs(YY) <= 36),
        "mondo": rr <= 20.5 + 1.5 * np.cos(ang * 12),
        "reparto": rr <= 18.9 + 3.1 * np.abs(((ang / (2 * math.pi) * 10 + 0.25) % 1.0) * 2 - 1),
    }
    return {c: m & DENTRO for c, m in f.items()}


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
        m = o.m & DENTRO
        if not o.contorno:
            pix[m] = o.pix[m]
            continue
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


def _prizrak(o, x, y, k, giro=0.0, rampa="grigio", chiaro=0.42, scuro=0.16):
    """Il Prizrak dall'alto, a faccette: il lato verso la luce, quello in ombra, la gobba, le due derive."""
    a = math.radians(giro)
    q = lambda pt: [(x + (px * math.cos(a) - py * math.sin(a)) * k, y + (px * math.sin(a) + py * math.cos(a)) * k) for px, py in pt]      # noqa: E731
    meta = [(0, -38), (6, -24), (10, -8), (38, 20), (38, 26), (13, 20), (16, 33), (5, 28), (0, 32)]
    luce = -0.55 * math.cos(a) - 0.83 * math.sin(a) > 0                  # quale ala guarda la luce
    for s, t in ((-1, scuro if luce else chiaro), (1, chiaro if luce else scuro)):
        o.toni(o.pol(q([(s * px, py) for px, py in meta])), rampa, t, stacco=False)
        o.toni(o.pol(q([(s * 0, -30), (s * 6, -14), (s * 7, 14), (0, 26)])), rampa, min(1.0, t + 0.20), stacco=False)
        o.toni(o.lin(*q([(s * 7, 12)])[0], *q([(s * 14, 29)])[0], max(1.1, 3.4 * k)), rampa, min(1.0, t + 0.42), stacco=False)
    o.toni(o.lin(*q([(0, -24)])[0], *q([(0, -13)])[0], max(1.2, 5 * k)), "ambra", 0.70, stacco=False)
    return q(meta + [(-px, py) for px, py in meta[::-1]])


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
    _prizrak(a, -6.2, 6.4, 0.25, -58, "grigio", 0.74, 0.42)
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
    """Il punto stimato e il punto vero, uno sopra l'altro: la rosa sul cerchio del riporto."""
    g = Disegno()
    g.su(g.ell(0, 0, 14.6) & ~g.ell(0, 0, 11.8), "carta", 0.86, 1.0)     # la corona graduata
    for i in range(36):
        a = math.radians(10 * i)
        q = 12.0 if i % 9 == 0 else 12.8
        g.dentro(g.lin(q * math.cos(a), q * math.sin(a), 13.9 * math.cos(a), 13.9 * math.sin(a), 0.8), "nero", 0.1 if i % 3 == 0 else 0.8)
    o = Disegno()
    for i in (0, 1):
        for k in range(4):
            a = math.radians(90 * k + 45 * (1 - i))
            q, w = (16.6, 4.6) if i else (9.8, 4.0)
            t = 0.90 if math.cos(a + math.radians(125)) > 0 else 0.70
            c = "oro" if i else "argento"
            punta, x, y = (q * math.cos(a), q * math.sin(a)), (w * math.cos(a + .785), w * math.sin(a + .785)), (w * math.cos(a - .785), w * math.sin(a - .785))
            o.toni(o.pol([punta, x, (0, 0)]), c, t - 0.52), o.toni(o.pol([punta, y, (0, 0)]), c, t + 0.08, stacco=False)
    r = Disegno()
    r.su(r.ell(0, 0, 4.0), "rosso", 0.60, 1.8), r.dentro(r.ell(0, 0, 1.5), "bianco", 1.0)
    return [g, o, r]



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
    """Un'ombra che passa davanti alla torre e scuote le ali."""
    dentro = np.hypot(XX, YY) < 18.0
    t = Disegno(8.0, 2.4)
    t.canna(0, -1, 0, 18, 6.6, "bianco", 0.10, 1.0, w1=8.2), t.dentro(t.ret(-0.8, 4, 1.8, 2.6) | t.ret(-0.8, 9.4, 1.8, 2.6), "nero", 0.1)
    t.su(t.pol([(-8.2, 0.2), (8.2, 0.2), (6.2, -8.0), (-6.2, -8.0)]), "cielo16", 0.55, 0)
    t.dentro(t.pol([(-7.6, -2.2), (7.6, -2.2), (8.2, 0.2), (-8.2, 0.2)]), "ambra", 0.85), t.dentro(t.pol([(-6.0, -7.4), (-3.4, -7.4), (-5.6, -2.4), (-7.2, -2.4)]), "bianco", 1.0)
    for x in (-3.4, 0, 3.4):
        t.dentro(t.lin(x * 0.9, -8, x * 1.25, 0, 1.0), "nero", 0.3)
    t.su(t.ret(-7.2, -10.6, 14.4, 2.8, 0.8), "rosso", 0.62, 1), t.su(t.ret(-8.8, 0, 17.6, 1.8, 0.6), "bianco", 0.70, 0.8)
    t.su(t.lin(0, -11, 0, -15.8, 1.0), "argento", 0.8, 0), t.punto(8, -13, P.SPIE + 2)
    t.togli(~dentro & (YY > 0))
    a = Disegno(-6.6, 5.0, 0.80, -26)                                    # di muso, inclinato
    for s in (-1, 1):
        a.su(a.pol([(s * 2.0, -1.4), (s * 5.0, -8.8), (s * 7.0, -8.4), (s * 4.6, -0.6)]), "grigio", 0.62 if s < 0 else 0.36, 0.8)
        a.su(a.pol([(s * 2, -2.0), (s * 14.4, 1.8), (s * 14.0, 3.0), (s * 3, 3.4)]), "grigio", 0.48 if s < 0 else 0.26, 1.0)
    a.su(a.pol([(-4.0, 1.0), (-1.4, -5.0), (1.4, -5.0), (4.0, 1.0), (2.6, 4.2), (-2.6, 4.2)]), "grigio", 0.44, 1.8), a.su(a.pol([(-1.4, -1.0), (0, -4.6), (1.4, -1.0)]), "ambra", 0.75, 0)
    a.dentro(a.ell(-13.0, 2.0, 1.4), "rosso", 0.95), a.dentro(a.ell(13.0, 2.0, 1.4), "fosforo", 0.95)
    return [t, a]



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


# --- Ombra

def mai_in_traccia():
    """Lo schermo ambra, e la gomma che ci passa sopra: dove è passata non c'è più niente."""
    o = Disegno(-0.5, -0.5)
    o.su(o.ell(0, 0, 17.0), "grigio", 0.42, 2.6)
    vetro = o.ell(0, 0, 14.2)
    o.toni(vetro, "ambra", 0.22)
    raggio = np.hypot(o.u, o.v)
    for r in (4.5, 9.0, 13.2):
        o.dentro(vetro & (np.abs(raggio - r) < 0.62), "ambra", 1.0)
    o.dentro(vetro & (o.lin(-13, 0, 13, 0, 0.8) | o.lin(0, -13, 0, 13, 0.8)), "ambra", 0.84)
    for i in range(24):
        a = math.radians(15 * i)
        o.dentro(o.lin(15 * math.cos(a), 15 * math.sin(a), 16 * math.cos(a), 16 * math.sin(a), 0.8), "bianco", 0.75 if i % 6 == 0 else 0.0)
    g = Disegno(3.5, 3.5, 1, 45)                                         # il capo che cancella è in (0, 0)
    o.dentro(vetro & (np.abs(g.v) < 4.8) & (g.u < 4), "ambra", 0.0)      # la passata, larga quanto la gomma
    for i, (x, y, w, h) in enumerate(((-3, 2, 2, 1), (1, -1, 1, 1), (-1, 5, 2, 1), (4, -2, 1, 2), (-6, -2, 1, 1), (1, 8, 1, 1))):
        o.punto(x, y, SM_ROSSO + (4 if i % 2 == 0 else 3), w, h)         # le briciole
    for a, b, r, sopra, sotto in ((0, 6, "rosso", 0.80, 0.30), (6, 12, "bianco", 0.95, 0.10), (12, 17, "blu", 0.85, 0.30)):
        g.toni(g.ret(a, -4.5, b - a, 6), r, sopra, stacco=False), g.toni(g.ret(a, 1.5, b - a, 3), r, sotto, stacco=False)
    g.dentro(g.ret(6, 1.5, 6, 3), "carta", 0.40)
    return [o, g]


def a_un_passo():
    """La rotella metrica: la fettuccia si svolge e il gancio tocca il piede dell'antenna."""
    cx, cy = -5.5, -5.5
    n = Disegno()
    n.toni(n.ret(-6, 5, 16, 9), "ambra", np.where(YY > 13, 0.62, np.where(YY < 6, 0.70, 1.0)), stacco=False)
    n.scritta(-7, 6, "1234", SM_ROSSO + 1)
    for i in range(15):                                                  # le tacche, una lunga ogni quattro
        for j in range((2, 0, 3, 0)[i % 4]):
            n.punto(8 - i, 13 - j, P.NERI + 1)
    n.su(n.ret(10, 3, 2, 12), "argento", 0.80, 0.8)
    a = np.degrees(np.arctan2(YY - cy, XX - cx)) % 360                   # il capo si stacca dalla bobina a spirale
    capo = (np.hypot(XX - cx, YY - cy) <= 10 + 9.6 * np.clip((150 - a) / 60, 0, 1) ** 0.8) & (a >= 90) & (a <= 150) & (XX < cx + 1)
    n.toni(capo & ~n.m, "ambra", 0.86, stacco=False)
    n.tinta(capo & ~nd.binary_erosion(capo | n.m, CROCE) & (YY > cy + 3), P.AMBRA + 4)
    t = Disegno()
    t.mappa(12, -4, ["..RrR..", "..RRR..", "...W...", "...W...", "..WNM..", "..WLM..", "..WNM..", "..WNM..", "..WLM..", ".WNNNM.", ".WLLLM.", ".WNNNM.", ".WNNNM.", "WWLLLMM", "WNNNNNM",
                     "WNNNNNM", "WWNNNMM"], {"W": ARGENTO + 7, "L": ARGENTO + 5, "M": ARGENTO + 4, "R": SM_ROSSO + 3, "r": SM_ROSSO + 4, "N": P.NERI})
    f = Disegno()
    f.contorno = False
    f.tinta(f.arco(15.5, -3, 5.0, 138, 222, 1.3), P.AMBRA + 7), f.tinta(f.arco(15.5, -3, 8.0, 138, 222, 1.3), P.AMBRA + 5)
    b = Disegno(cx, cy)
    b.su(b.ell(0, 0, 11.2), "argento", 0.50, 3.0, 0.5), b.su(b.ell(0, 0, 8.6), "rosso", 0.62, 2.0), b.su(b.ell(0, 0, 2.6), "argento", 0.70, 1.2)
    b.su(b.pol([(-1.2, -1.2), (6.6, -7.8), (8.2, -6.2), (1.2, 1.2)]), "argento", 0.95, 0), b.su(b.ell(7.6, -7.2, 2.0), "ambra", 0.95, 1.0)      # la manovella
    return [f, t, n, b]


def porte_chiuse():
    """I portelli della baia, a denti di sega, chiusi; e il tempo che sono stati aperti."""
    dentro = np.hypot(XX, YY) < 17.6
    o = Disegno()
    sega = [(1.8 if i % 2 else -1.8, -18 + i * 4.0) for i in range(10)]
    s, d = o.pol([(-19, -18)] + sega + [(-19, 18)]) & dentro, o.pol([(19, -18)] + sega + [(19, 18)]) & dentro
    o.toni(s | d, "grigio", 0.20)
    o.su(s & (o.u < 30), "acciaio", 0.50, 1.6, 0.55), o.su(d, "acciaio", 0.38, 1.6, 0.55)
    o.tinta(o.spez(sega, 1.0) & dentro, P.NERI)                          # la fessura
    for x0 in (-12, 11):
        for y in range(-10, 13, 5):
            o.punto(x0, y, P.SUKHOI + 7), o.punto(x0 + 1, y + 1, P.SUKHOI)
    for y in (-7.6, 5.0):                                               # le cerniere
        for x in (-16, 13):
            o.su(o.ret(x, y, 3.4, 5, 0.8), "argento", 0.45, 1.2)
    o.dentro(o.lin(-8.6, -12, -8.6, 13, 0.8) | o.lin(8.6, -12, 8.6, 13, 0.8), "acciaio", 0.12)
    o.dentro(o.ret(-7, -9.6, 3.4, 1) | o.ret(-7, -7.6, 3.4, 1), "rosso", 0.95)
    c = _cronometro(8.6, 8.2, 8.2, "oro", "carta", 40, 1.4)
    return [o, c]


def _cronometro(x, y, r, cassa, fondo, gradi, punta=1.6):
    """Un cronometro da tasca: cassa, corona, pulsante, quadrante chiaro, una lancetta."""
    c = Disegno(x, y)
    c.su(c.ret(-1.4, -r - 3.0, 2.8, 4), cassa, 0.5, 1.0), c.su(c.ret(-2.6, -r - 4.0, 5.2, 2.6, 0.8), cassa, 0.72, 1.2)
    c.su(c.lin(r * 0.66, -r * 0.66, r * 0.86, -r * 0.86, 2.4), cassa, 0.55, 1)
    c.su(c.ell(0, 0, r), cassa, 0.55, 2.0, 0.5), c.su(c.ell(0, 0, r - 2.0), fondo, 0.95, 0)
    c.dentro(c.ell(0, 0, r - 2) & ~c.ell(0.7, 0.8, r - 2), fondo, 0.45)
    for i in range(12):
        a = math.radians(30 * i)
        q = r - 2.5
        c.dentro(c.ell(q * math.cos(a), q * math.sin(a), 0.62), "nero", 0.2 if i % 3 == 0 else 0.9)
    a = math.radians(gradi - 90)
    c.dentro(c.lin(-1.6 * math.cos(a), -1.6 * math.sin(a), (r - 3) * math.cos(a), (r - 3) * math.sin(a), punta), "rosso", 0.55)
    c.dentro(c.ell(0, 0, 1.2), "nero", 0.3)
    return c


def _matita(o, x0, y0, x1, y1, w, rampa, tono=(0.15, 0.95), testa="rosso", punta="nero"):
    """Una matita dalla testa (x0, y0) alla punta (x1, y1): gommino, ghiera, fusto a spigoli, legno, grafite."""
    q = math.hypot(x1 - x0, y1 - y0)
    e = lambda t: (x0 + (x1 - x0) * t / q, y0 + (y1 - y0) * t / q)      # noqa: E731
    if testa:
        o.canna(*e(0), *e(2.6), w, testa, 0.35, 1.0), o.canna(*e(2.6), *e(4.8), w, "oro", 0.2, 0.95)
    o.canna(*e(4.8 if testa else 0), *e(q - 1.6 * w), w, rampa, *tono)
    o.canna(*e(q - 1.6 * w), *e(q), w, "avana", 0.45, 1.0, w1=0.6, stacco=False)
    o.canna(*e(q - 0.62 * w), *e(q + 0.3), w * 0.42, punta, 0.1, 0.6, w1=0.9, stacco=False)
    return o


def _carta(o, m, tono=0.86, smusso=1.2):
    """Un foglio di carta topografica: crema, boschi, acqua e curve li mette chi chiama."""
    return o.su(m, "carta", tono, smusso)


def perduto_di_vista():
    """Sulla carta la traccia rossa si spezza, si dirada e finisce."""
    c = Disegno(-1, -1, 1, -9)
    f = c.ret(-14, -13, 28, 26)
    _carta(c, f)
    c.tinta(f & (c.ell(-12, -11, 10, 8) | c.ell(10, 13, 9, 5)) & ~c.ret(-14, -13, 28, 1) & ~c.ret(-14, -13, 1, 26), P.T_BOSCO)
    c.tinta(f & (np.abs(np.hypot((c.u + 12) / 10, (c.v + 11) / 8) - 1) < 0.07), P.T_BOSCO_BORDO)
    for r in (5, 9, 13):
        c.tinta(f & (np.abs(np.hypot(c.u - 11, (c.v + 4) * 1.3) - r) < 0.55), P.T_CURVE)
    for q in (-5, 4):
        c.dentro(c.ret(q, -13, 0.9, 26) | c.ret(-14, q, 28, 0.9), "carta", 0.62)
    rotta = [(-12, 9.6), (-7, 4.4), (-3.6, 4.6)]
    c.tinta(c.spez(rotta, 2.0), P.MATITA_ROSSA)
    for a, b, w in (((-1.4, 3.0), (0.8, 0.4), 1.8), ((3.0, -2.2), (4.2, -3.8), 1.6), ((6.4, -6.6), (6.6, -6.9), 1.5)):
        c.tinta(c.lin(*a, *b, w), P.MATITA_ROSSA)
    c.punto(8, -11, P.MATITA_ROSSA + 1), c.tinta(c.ell(-12, 9.6, 2.0), P.MATITA_ROSSA)
    c.dentro(c.ell(-12, 9.6, 0.9), "carta", 1.0)
    m = _matita(Disegno(), 17.2, 13.2, 0.6, 2.8, 5.0, "matita_r", (0.0, 0.75), None, "matita_r")
    m.togli(np.hypot(XX, YY) > 18.6)
    return [c, m]


def sotto_la_cupola():
    """L'E-3 visto da sotto e di fianco: il disco con la fascia chiara, i due sostegni, la fusoliera."""
    f = Disegno(0, 0, 1, -7)
    f.su(f.pol([(10.6, 5), (15.6, -5.6), (18.4, -5.6), (17.0, 5)]), "argento", 0.55, 1.4)      # la deriva
    f.su(f.pol([(11, 6.4), (18.6, 9.6), (18.0, 11), (9, 8)]), "argento", 0.30, 1)
    f.canna(-12.6, 6.4, 13, 5.6, 6.6, "argento", 0.12, 1.0), f.su(f.ell(-12.6, 6.4, 5.0, 3.3), "argento", 0.66, 2.2, stacco=False)
    f.su(f.pol([(12, 2.4), (18.4, 4.0), (18.4, 5.2), (12, 8.8)]), "argento", 0.42, 1.4, stacco=False)
    f.dentro(f.ret(-15.6, 4.0, 3.0, 1.4), "nero", 0.1)
    for x in range(-8, 12, 3):
        f.dentro(f.ret(x, 5.0, 1, 1), "argento", 0.12)
    a = Disegno(0, 0, 1, -7)
    a.su(a.pol([(-5, 8.0), (4, 8.0), (11.6, 17.0), (7.6, 17.4)]), "argento", 0.36, 1.2)          # l'ala verso di noi
    for x, y in ((-1.0, 12.4), (3.6, 16.0)):
        a.canna(x - 3.4, y, x + 2.4, y, 3.2, "argento", 0.10, 0.90), a.su(a.ell(x - 3.4, y, 0.9, 1.6), "nero", 0.1, 0)
    s = Disegno(0, 0, 1, -7)
    s.canna(0.6, -5, 2.0, 4, 2.0, "argento", 0.2, 0.8), s.canna(8.0, -5, 6.8, 4, 2.0, "argento", 0.1, 0.65)
    d = Disegno(0, 0, 1, -7)
    d.su(d.ell(4, -7.6, 14.6, 5.4), "foto", 0.36, 3.0, 0.62)
    fascia = d.ell(4, -7.6, 13.8, 4.7) & (np.abs(d.u - 4) < 5.4)         # la fascia chiara, di scorcio
    d.toni(fascia, "bianco", 0.95 - 0.55 * np.clip((d.v + 12) / 9, 0, 1), stacco=False)
    d.dentro(d.ell(4, -7.6, 13.8, 4.7) & (np.abs(np.abs(d.u - 4) - 5.6) < 0.6), "foto", 0.06)
    d.dentro(d.arco(4, -7.6, 1.6, 0, 360, 1.0), "foto", 0.3)
    return [f, a, s, d]


def cielo_pulito():
    """Un tondo di cielo alto, e dove ci sarebbe la scia solo un tratteggio."""
    o = Disegno()
    o.su(o.ell(0, 0, 17.4), "argento", 0.34, 2.2)
    vetro = o.ell(0, 0, 15.2)
    o.toni(vetro, "cielo16", np.clip((YY + 15) / 30 * 0.92, 0, 1))
    o.dentro(vetro & ~o.ell(0.9, 1.1, 15.2), "cielo16", 0.0)
    for x, y, r, t in ((-9, 11.4, 4.4, 0.95), (-3.6, 12.8, 4.6, 1.0), (2.4, 13.6, 4.0, 0.95), (9, 12.6, 3.4, 0.9)):
        o.dentro(vetro & o.ell(x, y, r, r * 0.62), "bianco", t)
        o.dentro(vetro & o.ell(x, y + 1.6, r, r * 0.45), "cielo16", 0.86)
    for k in range(4):                                                  # la scia che non c'è: due file di tratti lungo la rotta, a 45 gradi
        x, y = 0.2 - k * 3.7, 0.0 + k * 3.7
        for s in (-1.7, 1.7):
            o.dentro(vetro & o.lin(x + s, y + s, x - 1.6 + s, y + 1.6 + s, 1.4), "bianco", 1.0 - 0.18 * k)
    b = Disegno()
    _prizrak(b, 5.4, -5.4, 0.235, 45, "grigio", 0.40, 0.14)
    return [o, b]


PUNTO_INT = ("..###..", ".#####.", "##...##", "##...##", "....##.", "...##..", "..##...", "..##...", ".......", "..##...", "..##...")


def traccia_ignota():
    """Il quadro di plexiglas del centro di controllo: cerchi a matita grassa e un bollino col punto di domanda."""
    q = Disegno(0, -1)
    for x in (-10, 8):
        q.canna(x + 1, 11, x + (-1 if x < 0 else 3), 18, 2.2, "argento", 0.1, 0.7)
    q.su(q.ret(-16.5, -13, 33, 26, 1.6), "argento", 0.55, 1.8)
    vetro = q.ret(-14.4, -11, 28.8, 21.8)
    q.toni(vetro, "turchese", 0.30 - 0.16 * np.clip((q.u + q.v + 24) / 48, 0, 1))
    r = np.hypot(q.u + 9, q.v - 8)
    for a in (7, 13, 19):
        q.dentro(vetro & (np.abs(r - a) < 0.55), "turchese", 0.72)
    q.dentro(q.lin(-9, 8, 14, -9, 0.8) | q.lin(-9, 8, -9, -11, 0.8) | q.lin(-9, 8, 14, 8, 0.8), "turchese", 0.55)
    q.dentro(vetro & (q.lin(-13, -4, -6, -11, 1.3) | q.lin(-13, -1, -3, -11, 0.9)), "turchese", 0.95)      # il riflesso
    for x, y in ((-6, 3), (-3, 5), (-7, -5)):                           # le tracce che hanno un nome: piccole croci bianche
        q.dentro(q.lin(x - 1.5, y, x + 1.5, y, 1.0) | q.lin(x, y - 1.5, x, y + 1.5, 1.0), "bianco", 1.0)
    b = Disegno(4.4, -1.6)
    b.su(b.ell(0, 0, 8.6), "ambra", 0.86, 1.6, 0.4)
    b.dentro(b.ell(0, 0, 8.0) & ~b.ell(0, 0, 7.0), "ambra", 0.62)
    b.mappa(1, -7, PUNTO_INT, {"#": P.NERI + 1})
    b.su(b.pol([(3.6, 7.6), (7.8, 3.2), (4.4, 3.8)]), "carta", 0.95, 0)   # l'angolo che si stacca
    return [q, b]


def altra_eco():
    """L'oscilloscopio di un operatore: la gobba grande, e sotto, dentro, la nostra."""
    o = Disegno()
    o.su(o.ret(-17, -13.5, 34, 27, 3), "acciaio", 0.46, 2.4)
    vetro = o.ret(-14.5, -11, 22, 20, 2.4)
    o.su(o.ret(-15.5, -12, 24, 22, 2.8), "nero", 0.3, 0), o.toni(vetro, "fosforo", 0.13)
    for x in range(-10, 7, 4):
        o.dentro(vetro & o.ret(x, -11, 1, 20), "fosforo", 0.28)
    for y in range(-8, 9, 4):
        o.dentro(vetro & o.ret(-14.5, y, 22, 1), "fosforo", 0.28)
    base = 5.6
    grande = base - 14.0 * np.exp(-((o.u + 3.0) / 3.6) ** 2) + 0.7 * np.sin(o.u * 2.1) * (np.abs(o.u + 3) > 6)
    piccola = base - 6.6 * np.exp(-((o.u + 1.2) / 2.1) ** 2)
    o.dentro(vetro & (o.v > grande) & (o.v < base + 0.6), "fosforo", 0.42)
    o.dentro(vetro & (o.v > piccola) & (o.v < base + 0.6) & (o.u > -5.4) & (o.u < 3), "ambra", 0.80)
    gy, gx = np.gradient(grande - o.v)
    o.dentro(vetro & (np.abs(o.v - grande) / np.hypot(gx, gy) < 0.75), "fosforo", 1.0)
    gy, gx = np.gradient(piccola - o.v)
    o.dentro(vetro & (np.abs(o.v - piccola) / np.hypot(gx, gy) < 0.62) & (o.u > -5.0) & (o.u < 3.0), "ambra", 1.0)
    o.punto(-13, -10, BIANCO, 3, 1), o.punto(-14, -9, BIANCO, 1, 2)
    for y, t in ((-8, "rosso"), (-1.4, "argento"), (5.4, "argento")):
        o.su(o.ell(12.4, y, 2.6), "nero", 0.35, 1), o.su(o.ell(12.4, y, 2.0), t, 0.62, 1.4)
        o.dentro(o.lin(12.4, y, 13.6, y - 1.6, 0.8), "nero", 0.1)
    o.dentro(o.ret(-12, 10.8, 8, 1), "acciaio", 0.9)
    return [o]


# --- Negabilità

def _guanto(o, s, rampa="pelle", base=0.06):
    """Una mano di guanto dritta: s = 1 il pollice a destra, −1 a sinistra."""
    o.canna(s * 4.0, 5.0, s * 9.0, -1.6, 4.0, rampa, 0.05 + base, 0.85 + base), o.su(o.ell(s * 9.0, -1.8, 2.0), rampa, 0.6 + base, 1.6, stacco=False)
    for i, (x, y) in enumerate(((-5.4, -7.2), (-1.9, -10.4), (1.8, -10.8), (5.3, -8.6))):
        x *= s
        o.canna(x * 0.92, 2, x * 1.16, y, 3.1, rampa, 0.20 + base, 1.0 + base), o.su(o.ell(x * 1.16, y, 1.55, 1.9), rampa, 0.74 + base, 1.4, stacco=False)
    o.su(o.ret(-6.2, -0.6, 12.4, 10, 2.6), rampa, 0.52 + base, 2.8, 0.5)
    for x in (-3.2, 0, 3.2):                                            # le cuciture sul dorso
        o.dentro(o.lin(x * s, 0.6, x * s * 0.8, 5, 0.8), rampa, 0.12)
    o.su(o.pol([(-6.4, 9), (6.4, 9), (7.4, 15), (-7.4, 15)]), rampa, 0.66 + base, 1.6)
    o.dentro(o.ret(-7, 10.4, 14, 1.2), rampa, 0.10), o.su(o.ret(-2 * s - 1.4, 9.6, 2.8, 2.8), "argento", 0.75, 1)
    return o


def mani_pulite():
    """Il paio di guanti di volo, puliti, uno sull'altro."""
    a = _guanto(Disegno(5.2, -1.0, 0.98, 22), 1, base=-0.10)
    b = _guanto(Disegno(-4.8, 0.8, 1.0, -15), -1)
    return [a, b]


def dito_fuori():
    """L'impugnatura della cloche con la sicura rossa abbassata sul grilletto."""
    o = Disegno(1, 0)
    o.su(o.pol([(-6, 14), (8, 14), (10, 18), (-8, 18)]), "grigio", 0.45, 1.6)
    o.su(o.pol([(-4.6, 14.6), (-5.4, 8), (-3.6, 3), (-5.4, -3), (-6.6, -8.4), (-4.4, -13), (1, -15.4), (8.4, -14.6), (11.2, -11), (9.8, -7.2), (6.6, -4.6), (6.4, 1), (8.2, 7), (7.4, 14.6)]),
         "grigio", 0.30, 4.2, 0.62)
    for y in (0.4, 3.6, 6.8, 10):                                       # gli incavi delle dita
        o.dentro(o.lin(3.0, y + 0.6, 7.6, y - 0.4, 1.0), "grigio", 0.06)
    o.dentro(o.arco(-9.6, 4, 7.4, -42, 30, 1.2), "grigio", 0.62)
    o.su(o.ell(5.4, -12.6, 3.0, 2.2), "grigio", 0.62, 1.4), o.su(o.ell(5.4, -13.4, 1.5, 1.2), "grigio", 0.9, 1)
    o.su(o.ell(-1.4, -12.6, 2.2, 1.9), "ambra", 0.72, 1.4)
    g = Disegno(1, 0)                                                   # il grilletto, fermo dietro la sicura
    g.su(g.pol([(-6, -6.4), (-10.2, -5.0), (-10.8, 1.2), (-8.6, 1.6), (-8.0, -2.6), (-5, -3)]), "argento", 0.62, 1.3)
    r = Disegno(1, 0)
    r.su(r.pol([(-5.0, -9.6), (-10.4, -9.4), (-14.8, -5.4), (-15.4, 3.4), (-12.4, 5.4), (-11.8, -2.6), (-8.8, -5.8), (-5.0, -6.0)]), "rosso", 0.66, 2.4, 0.55)
    r.su(r.ell(-5.6, -7.6, 2.1), "argento", 0.72, 1.3), r.dentro(r.lin(-6.6, -8.6, -4.6, -6.6, 0.8), "argento", 0.1)
    return [o, g, r]


def nessuna_spiegazione():
    """Il timbro e la sua impronta: causa ignota."""
    f = Disegno()
    f.su(f.ret(-14, -4, 28, 17), "carta", 0.88, 1.2)
    rosso, chiaro = P.MATITA_ROSSA + 1, P.MATITA_ROSSA + 2
    f.tinta(f.ret(-13, -3, 26, 15) & ~f.ret(-12, -2, 24, 13), rosso)
    f.scritta(-10, -1, "CAUSA", rosso, 4), f.scritta(-12, 5, "IGNOTA", rosso, 4)
    for x, y in ((-13, 7), (-8, 11), (3, -1), (8, 3), (10, 8), (-1, 11)):    # dove l'inchiostro non ha preso
        f.punto(x, y, chiaro)
    t = Disegno(3.4, -10.8, 1, 12)
    t.canna(0, -4.0, 0, 1.8, 3.8, "avana", 0.1, 0.85, w1=7.0)
    t.palla(0, -5.4, 4.0, "avana", 0.10, 1.0, 3.6)
    t.su(t.ret(-9, 1.6, 18, 3.6, 1.0), "avana", 0.45, 1.4), t.su(t.ret(-8.4, 5.0, 16.8, 2.0), "rosso", 0.42, 0.8)
    t.dentro(t.ret(-7, 2.6, 8, 1), "avana", 0.9)
    return [f, t]


def nessuno_alla_porta():
    """L'aereo di linea, e sotto la stessa sagoma vuota: c'era qualcuno, e nessuno l'ha visto."""
    pieno = ["............................WWW", "...........................WWWL", "..........................WWWL.", ".........................WWWLL.", "...WWWWWWWWWWWWWWWWWWWWWWWWWLL.",
             ".WWBWWWWWWWWWWWWWWWWWWWWWWWLLL.", "WBBWNWNWNWNWNWNWNWNWNWNWNWLLM..", "WWWWWWWWWWWWWWWWWWWWWWWWLLLMMM.", ".LLLLLLLWWWWWWLLLLLLLLLLLMM....", "...MMMMMLWWWWWWLMMMMMMMM.......",
             ".........LLLWWWWWL.............", "..........MMMLWWWWL............", "..........MDDDLLWWWL...........", "...............LLLLL..........."]
    tratti = ["............................###", "...........................#...", "..........................#...#", "..............................#", ".....####..####..####..##....#.",
              "..##........................#..", ".#.............................", "#..............................", "#..........................#...", ".#..####...............####....",
              "..........#.......#............", "...........#.......#...........", "............#.......#..........", "..............#####............"]
    a = Disegno()
    a.mappa(-16, -17, pieno, {"W": BIANCO, "L": P.FOTO + 13, "M": P.FOTO + 10, "D": P.FOTO + 6, "N": P.MATITA_BLU, "B": P.CIELO + 8})
    p = Disegno()
    p.contorno = False
    p.mappa(-16, 0, pieno, dict.fromkeys("WLMDNB", P.FOTO + 1)), p.mappa(-16, 0, tratti, {"#": BIANCO})
    return [a, p]


def settimana_tranquilla():
    """Sette giorni, sette segni."""
    o = Disegno(0, 0.0)
    for k in (2, 1):
        o.su(o.ret(-13 + k, -11 + k * 1.5, 26, 25), "carta", 0.35 + 0.2 * (k == 1), 1)
    o.su(o.ret(-13, -11, 26, 24.4), "carta", 0.92, 1)
    o.su(o.ret(-13, -14, 26, 7), "rosso", 0.60, 1.6)
    for x in (-9, -3, 3, 8):
        o.su(o.ret(x, -16.4, 2, 5, 1), "argento", 0.78, 1)
    o.dentro(o.ret(-9, -10, 17, 1.0), "bianco", 1.0)
    caselle = [(-11 + i * 6, -5) for i in range(4)] + [(-11 + i * 6, 2) for i in range(3)]
    for x, y in caselle:
        o.dentro(o.ret(x, y, 5, 6), "cielo16", 0.95), o.dentro(o.ret(x, y, 5, 1), "carta", 0.42)
        o.tinta(o.spez([(x + 0.8, y + 3.4), (x + 2.2, y + 5.0), (x + 5.2, y + 0.8)], 1.5), P.MATITA_BLU)
    o.dentro(o.ret(7, 2, 5, 6), "carta", 0.70), o.dentro(o.ret(7, 2, 5, 1), "carta", 0.42)
    o.dentro(o.ret(-11, 10.0, 16, 1), "foto", 0.5)
    return [o]


def senza_pubblico():
    """Il binocolo coi tappi: nessuno ha guardato."""
    o = Disegno(0, 1)
    for s in (-1, 1):
        o.canna(s * 5.0, -13.6, s * 5.0, -9.8, 6.4, "nero", 0.2, 1.0)
        o.canna(s * 5.2, -10, s * 7.6, 0, 7.4, "grigio", 0.0, 0.70, w1=12.4)
        o.canna(s * 7.8, -0.4, s * 7.8, 8.4, 13.0, "grigio", 0.02, 0.66)
        for y in (1.6, 3.6, 5.6):
            o.dentro(o.ret(s * 7.8 - 6.4, y, 12.8, 0.9), "grigio", 0.08)   # la zigrinatura
        o.canna(s * 7.8, 8.2, s * 7.8, 13.6, 14.2, "cuoio", 0.05, 1.0)       # il tappo di cuoio
        o.su(o.ret(s * 7.8 - 1.6, 7.0, 3.2, 6.4), "cuoio", 0.7, 1.0), o.su(o.ell(s * 7.8, 9.4, 1.2), "oro", 0.85, 1)
    o.su(o.ret(-3, -8, 6, 10, 1.4), "grigio", 0.44, 1.8), o.su(o.ell(0, -8.4, 3.0, 2.2), "argento", 0.6, 1.4)
    for x in (-2, 0, 2):
        o.dentro(o.lin(x, -9.6, x, -7.4, 0.8), "argento", 0.1)
    c = Disegno(0, 1)
    c.su(c.spez([(-9.6, -11), (-14.6, -8), (-16.0, 0), (-15.6, 7)], 1.4), "cuoio", 0.95, 0)
    return [c, o]


# --- Ricognizione

def detto_in_volo():
    """La scheda dei criteri, e il microfono in cui si dice."""
    c = Disegno(-3.4, -0.6, 1, -7)
    c.su(c.ret(-11.5, -14, 22, 27, 1.2), "carta", 0.90, 1.2)
    c.dentro(c.ret(-10, -12.4, 13, 2.2), "nero", 0.35)
    for i in range(6):
        y = -8 + i * 3.4
        c.dentro(c.ret(-9.6, y, 2.6, 2.4) & ~c.ret(-8.8, y + 0.8, 1, 0.8), "nero", 0.7)
        c.dentro(c.ret(-5.6, y + 0.8, 13 - (i * 5) % 4, 1.0), "foto", 0.52)
        if i < 5:
            c.tinta(c.spez([(-9.8, y + 0.8), (-8.4, y + 2.2), (-5.8, y - 1.4)], 1.3), P.MATITA_ROSSA + 1)
    m = Disegno(7.0, 5.0, 1, 38)
    m.canna(0, 0, 0, 14.5, 6.0, "nero", 0.1, 1.0, w1=4.2), m.su(m.ret(-1.0, 3, 2, 3.4, 0.6), "rosso", 0.8, 0.8)
    m.su(m.ret(-4.6, -2.4, 9.2, 3.2, 1), "argento", 0.66, 1.4)
    m.palla(0, -6.6, 6.2, "argento", 0.10, 1.0, 5.8)
    testa = m.ell(0, -6.6, 5.6, 5.2)
    m.dentro(testa & ((np.floor(XX) + np.floor(YY)) % 3 == 0), "argento", 0.12)      # la reticella
    m.dentro(m.ret(-6.2, -6.9, 12.4, 1.2), "argento", 0.85)
    return [c, m]


def _panorama(o, m, x0, x1, y0, y1):
    """Un paesaggio in grigio da una sponda all'altra: cielo, monti, un bosco fitto, campi, un fiume."""
    q, alto = (o.u - x0) / (x1 - x0), y1 - y0
    monti = y0 + alto * (0.30 + 0.12 * np.sin(q * 8.0 + 0.4) + 0.05 * np.sin(q * 23))
    bosco = y0 + alto * (0.50 + 0.05 * np.sin(q * 11 + 2) + 0.05 * np.abs(np.sin(q * 46)))
    fiume = y0 + alto * (0.80 + 0.09 * np.sin(q * 7.5 + 0.6))
    o.dentro(m, "foto", 0.94), o.dentro(m & (o.v > monti), "foto", 0.56), o.dentro(m & (o.v > monti) & (o.v < monti + 1.1), "foto", 0.36)
    o.dentro(m & (o.v > bosco), "foto", 0.16), o.dentro(m & (o.v > bosco + alto * 0.17), "foto", 0.66)
    o.dentro(m & (np.abs(o.v - fiume) < alto * 0.075), "foto", 1.0), o.dentro(m & (np.abs(o.v - fiume - alto * 0.10) < 0.5), "foto", 0.34)


def strisce_buone():
    """La striscia panoramica appena stampata, coi due capi che si arrotolano."""
    o = Disegno(0, 0, 1, -8)
    o.su(o.pol([(-13, -8.4), (13, -8.4), (13, 8.4), (-13, 8.4)]), "foto", 0.95, 1.0)
    dentro = o.ret(-13, -6.6, 26, 13.2)
    _panorama(o, dentro, -15, 15, -6.6, 6.6)
    for x in range(-12, 13, 4):
        o.dentro(o.ret(x, -8.0, 2, 1) | o.ret(x, 7.4, 2, 1), "foto", 0.05)
    for s in (-1, 1):                                                   # i due rotoli
        o.canna(s * 14.6, -10.6, s * 14.6, 10.6, 5.6, "foto", 0.24, 1.0)
        o.su(o.ell(s * 14.6, -10.6, 2.8, 1.6), "foto", 0.62, 0), o.dentro(o.ell(s * 14.6, -10.6, 1.3, 0.8), "foto", 0.05)
        o.dentro(o.ret(s * 14.6 - 2.8, 8.4, 5.6, 1.0), "foto", 0.12)
    return [o]


def orecchio_fino():
    """Tre rilevamenti che si incrociano in un'ellisse stretta, e la cuffia di chi ascoltava."""
    c = Disegno(-1.4, -2.4, 1, -6)
    f = c.ret(-14, -13, 28, 25)
    _carta(c, f)
    orlo = f & ~c.ret(-14, -13, 28, 1) & ~c.ret(-14, -13, 1, 25)
    c.tinta(orlo & (c.ell(-12, 8, 9, 6) | c.ell(12, -12, 8, 6)), P.T_BOSCO)
    c.tinta(orlo & (np.abs(c.v - 3 - 2.4 * np.sin(c.u * 0.35)) < 0.7), P.T_ACQUA_LINEA)
    for q in (-6, 3):
        c.dentro(c.ret(q, -13, 0.9, 25) | c.ret(-14, q - 1, 28, 0.9), "carta", 0.60)
    for a, b in (((-13, 10), (9, -11)), ((-13, -3.4), (13, -4.6)), ((0, 11), (1.6, -12))):
        c.tinta(c.lin(*a, *b, 0.9) & f, P.MATITA_BLU + 1)
    e = Disegno(-0.2, -6.4, 1, -40)
    e.m |= c.m
    e.pix[:] = c.pix
    e.tinta(e.ell(0, 0, 7.4, 4.0) & ~e.ell(0, 0, 5.8, 2.5), P.MATITA_ROSSA + 1)
    e.tinta(e.ell(0, 0, 1.2), P.MATITA_ROSSA)
    k = Disegno(5.0, 9.6)
    k.su(k.arco(0, 0.4, 8.6, 182, 358, 2.6), "grigio", 0.42, 1.4)
    for s in (-1, 1):
        k.su(k.ell(s * 8.4, 2.4, 3.2, 5.0), "grigio", 0.32, 2.4, 0.6), k.su(k.ell(s * 7.0, 2.4, 1.6, 3.8), "cuoio", 0.80, 1.2)
        k.dentro(k.ell(s * 9.4, 1.4, 0.8, 1.8), "grigio", 0.75)
    return [e, k]


def primo_piano():
    """La stampa in bianco e nero col bersaglio cerchiato a matita grassa."""
    r = Disegno(1.6, 1.4, 1, 9)
    r.su(r.ret(-13.5, -13, 27, 26), "foto", 0.60, 1)                    # la stampa di sotto
    o = Disegno(-0.6, -0.4, 1, -5)
    o.su(o.ret(-14, -13.5, 28, 27), "foto", 0.98, 1.0)
    f = o.ret(-12.4, -12, 24.8, 21.4)
    o.toni(f, "foto", 0.66 - 0.16 * np.clip((o.v + 12) / 21, 0, 1), stacco=False)
    o.dentro(f & o.ell(0.2, -0.6, 9.6, 8.0), "foto", 0.84)              # la radura
    for x, y, q in ((-10.4, -9.4, 3.0), (-5.6, -11.4, 2.4), (10.4, -9.6, 3.0), (-11.4, 6.0, 2.8), (10.8, 7.0, 3.0), (5, -11.8, 2.2)):
        o.dentro(f & o.ell(x + 1, y + 1, q, q), "foto", 0.06), o.dentro(f & o.ell(x, y, q, q), "foto", 0.26), o.dentro(f & o.ell(x - 0.8, y - 0.8, q * 0.45), "foto", 0.48)
    o.dentro(o.pol([(-5, 5.0), (6.6, 4.4), (8.4, 6.4), (-3.4, 6.8)]), "foto", 0.42)      # l'ombra a terra
    o.dentro(o.ret(-6.4, 1.0, 12.6, 3.0, 0.8), "foto", 0.12), o.dentro(o.ret(-6.4, 1.0, 12.6, 1.0), "foto", 0.42)
    for x in (-4.2, 0.0, 4.2):
        o.dentro(o.ell(x, 4.4, 1.5), "foto", 0.0), o.dentro(o.ell(x, 4.4, 0.6), "foto", 0.7)
    for x in (-4.6, -1.4, 1.8):                                         # i tre missili sulla rampa
        o.dentro(o.lin(x, 0.6, x + 4.4, -5.6, 1.7), "foto", 0.10), o.dentro(o.lin(x + 0.6, -1.4, x + 3.6, -5.6, 0.8), "foto", 0.62)
    k = o.ell(0.2, -0.6, 10.4, 8.8) & ~o.ell(0.2, -0.6, 8.6, 7.0)
    o.tinta(k & o.m, P.MATITA_ROSSA + 1), o.tinta(k & (o.u + o.v < -4) & ~o.ell(0.2, -0.6, 9.6, 8.0) & o.m, P.MATITA_ROSSA + 2)
    o.dentro(o.ret(-12, 10.8, 9, 1) | o.ret(4, 10.8, 8, 1), "foto", 0.35)
    return [r, o]


def valore_pieno():
    """La busta del corriere, coi cinque bolli di ceralacca."""
    o = Disegno(0, 0, 1, -6)
    o.su(o.ret(-16, -11.5, 32, 23.6, 1.0), "avana", 0.86, 1.8, 0.5)
    for a, b, t in (((-16, -11.5), (0, 1.6), 0.38), ((16, -11.5), (0, 1.6), 0.38), ((-16, 12), (-2.6, 0.2), 0.52), ((16, 12), (2.6, 0.2), 0.52)):
        o.dentro(o.lin(*a, *b, 1.0), "avana", t)
    o.dentro(o.lin(-15, -11.4, 0, 0.6, 0.8) & ~o.lin(-16, -11.5, 0, 1.6, 1.0), "avana", 1.0)
    b = Disegno(0, 0, 1, -6)
    for x, y, q in ((0, 1.2, 4.6), (-11, -6.6, 3.5), (11, -6.6, 3.5), (-11, 7.2, 3.5), (11, 7.2, 3.5)):
        b.su(b.ell(x, y, q) | b.ell(x + q * 0.7, y + q * 0.6, q * 0.42) | b.ell(x - q * 0.75, y + q * 0.5, q * 0.40), "rosso", 0.60, 2.0, 0.6)
        b.dentro(b.arco(x, y, q * 0.56, 0, 360, 0.9), "rosso", 0.12)
        b.dentro(b.arco(x, y, q * 0.9, 200, 260, 0.9), "rosso", 1.0)
    b.dentro(b.lin(-1.4, 1.2, 1.4, 1.2, 1.0) | b.lin(0, -0.2, 0, 2.6, 1.0), "rosso", 0.95)
    return [o, b]


def non_e_lui():
    """La sagoma di un carro sotto il divieto: guardato bene, e non è il bersaglio."""
    c = Disegno()
    c.su(c.ell(0, 0, 16.4), "carta", 0.92, 1.4)
    o = Disegno(0, 1)
    o.tinta(o.ret(-11.6, 1.4, 23, 4.0, 1.8), P.NERI + 1)
    o.tinta(o.pol([(-10.6, 2), (-8.4, -1.6), (10, -1.6), (11.8, 2)]), P.NERI + 2)
    o.tinta(o.pol([(-5.6, -1.4), (-4.2, -5.6), (3.4, -5.6), (6.4, -1.4)]), P.NERI + 1), o.tinta(o.lin(-4, -3.6, -14.0, -5.0, 1.6), P.NERI + 1)
    o.tinta(o.ret(-1.4, -7.4, 3.6, 2), P.NERI + 1), o.tinta(o.lin(3.6, -5.6, 5.4, -10, 0.9), P.NERI + 1)
    for x in range(-9, 11, 4):
        o.tinta(o.ell(x, 4.2, 1.9), P.NERI + 1), o.tinta(o.ell(x, 4.2, 0.9), P.NERI + 4)
    o.tinta(o.lin(-4, -5.2, 3, -5.2, 0.9) | o.lin(-8, -1.2, 9.6, -1.2, 0.9), P.NERI + 4)
    d = Disegno()
    d.su((d.ell(0, 0, 17.4) & ~d.ell(0, 0, 13.6)) | (d.lin(-9.8, -9.8, 9.8, 9.8, 3.6)), "rosso", 0.66, 1.8, 0.5)
    c.pix[o.m], c.m = o.pix[o.m], c.m | o.m
    return [c, d]


def ultimo_fotogramma():
    """La bobina quasi nuda e la coda della pellicola, tagliata dopo l'ultimo scatto."""
    p = Disegno()
    p.su(p.pol([(-6, 9), (10, 9), (18, 5.6), (18, 15.6), (10, 18.6), (-6, 18.6)]) & (np.abs(XX) < 19), "nero", 0.42, 1.2)
    b = Disegno(-4.4, -3.6)
    b.su(b.ell(0, 0, 13.6), "argento", 0.50, 2.6, 0.5)
    for i in range(5):                                                  # le finestre della flangia, con dentro il poco che resta
        a = math.radians(-90 + 72 * i)
        x, y = 7.4 * math.cos(a), 7.4 * math.sin(a)
        b.su(b.ell(x, y, 3.5), "argento", 0.10, 0)
        b.dentro(b.ell(x, y, 3.0) & b.ell(0, 0, 8.0), "nero", 0.55), b.dentro(b.ell(x, y, 3.0) & ~b.ell(0, 0, 8.0), "nero", 0.05)
    b.su(b.ell(0, 0, 2.9), "argento", 0.72, 1.4), b.dentro(b.ell(0, 0, 1.2), "nero", 0.1)
    b.dentro(b.lin(0, 0, 0, -2.4, 0.9), "nero", 0.1)
    f = Disegno()
    f.su(f.pol([(-7, 8.6), (17.6, 8.6), (15.6, 11), (18, 13.4), (15.8, 16), (17.6, 18.4), (-7, 18.4)]) & (np.hypot(XX, YY) < 24), "nero", 0.46, 1.0)
    for x in range(-6, 17, 3):
        f.dentro(f.ret(x, 9.6, 1.6, 1.2) | f.ret(x, 16.4, 1.6, 1.2), "foto", 0.92)
    f.dentro(f.ret(-3.4, 11.6, 12, 4.0), "foto", 0.92)                  # l'ultimo
    f.dentro(f.pol([(-3.4, 15.6), (0.4, 13.0), (3.0, 14.4), (5.6, 12.6), (8.6, 14.8), (8.6, 15.6)]), "foto", 0.40), f.dentro(f.ell(6.6, 12.8, 0.8), "foto", 1.0)
    f.dentro(f.ret(-7, 11.6, 2.4, 4.0), "foto", 0.45)
    return [p, b, f]


def da_lontano():
    """Il cannocchiale d'ottone, aperto in tutte e tre le canne."""
    o = Disegno(0, 0, 1, -34)
    o.canna(-18, 0, -14.6, 0, 6.0, "nero", 0.2, 1.0)
    o.canna(-15, 0, -7, 0, 5.6, "oro", 0.05, 1.0), o.canna(-8, 0, -6, 0, 7.6, "oro", 0.2, 1.0)
    o.canna(-6.4, 0, 3, 0, 7.6, "oro", 0.0, 0.95), o.canna(2, 0, 4.2, 0, 10.0, "oro", 0.2, 1.0)
    o.canna(4, 0, 15, 0, 10.0, "cuoio", 0.0, 1.0)
    for x in (6.6, 9.4, 12.2):
        o.dentro(o.lin(x, -5, x, 5, 0.8), "cuoio", 0.05)                # le cuciture del cuoio
    o.canna(14.6, 0, 18.6, 0, 12.4, "oro", 0.05, 1.0)
    o.su(o.ell(18.6, 0, 2.6, 6.2), "oro", 0.45, 1), o.su(o.ell(18.8, 0, 1.8, 4.9), "cielo", 0.70, 0)
    o.dentro(o.ell(18.6, -1.8, 0.9, 2.0), "cielo", 1.0)
    return [o]


# --- Volo

def mano_ferma():
    """La tazza piena fino all'orlo, sul cruscotto: neanche una goccia nel piattino."""
    dentro = np.hypot(XX, YY) < 18.0
    p = Disegno()
    p.su(p.pol([(-24, 9), (24, 9), (24, 24), (-24, 24)]) & dentro, "grigio", 0.22, 1.6)
    for x in (-10.4, 0, 10.4):
        p.su(p.ell(x, 17.2, 3.6) & dentro, "grigio", 0.5, 1.2), p.dentro(p.ell(x, 17.2, 2.4), "nero", 0.05), p.dentro(p.lin(x, 17.2, x + 1.4, 15.6, 0.8), "bianco", 1)
    t = Disegno(-1, 0)
    t.su(t.ell(0, 9.4, 14.0, 3.6), "bianco", 0.66, 2.2), t.dentro(t.ell(0, 8.8, 11, 2.2), "bianco", 0.32)
    t.su(t.arco(10.4, 1.0, 4.8, 270, 110, 2.6), "bianco", 0.66, 1.4)
    corpo = t.pol([(-11, -6), (11, -6), (10.2, 1), (7.4, 7), (4.6, 9.4), (-4.6, 9.4), (-7.4, 7), (-10.2, 1)])
    t.toni(corpo, "bianco", 1.0 - 0.75 * np.clip((t.u + 8.0) / 19, 0, 1) ** 1.3)
    t.dentro(corpo & (np.abs(t.v - 0.2 - 0.02 * t.u ** 2) < 1.0), "blu", 0.62)
    t.su(t.ell(0, -6, 11.4, 4.2), "bianco", 0.95, 0)
    t.dentro(t.ell(0, -6, 10.2, 3.3), "cuoio", 0.40), t.dentro(t.ell(0.6, -5.4, 8.8, 2.4), "fiamma", 0.12)   # il tè è pari col bordo
    t.dentro(t.ell(-4.4, -6.8, 3.0, 0.8), "fiamma", 0.62)
    v = Disegno(-1, 0)
    v.su(v.spez([(-4, -11), (-2.6, -13), (-4, -15), (-2.6, -17)], 1.2) | v.spez([(2.4, -11), (3.8, -13), (2.4, -15), (3.8, -17)], 1.2), "bianco", 0.95, 0)
    return [v, p, t]


def filo_del_suolo():
    """Il profilo del terreno in sezione, e la rotta che lo ricalca alla stessa altezza."""
    dentro = np.hypot(XX, YY) < 18.0
    x = np.array([-24, -17, -12, -7, -3, 1, 5, 9, 13, 18, 24.0])
    y = np.array([10, 9.4, 5.0, 6.8, 12.0, 11.0, 4.0, 0.6, 3.6, 7.0, 8.0])
    suolo = np.interp(XX, x, y)
    t = Disegno()
    m = dentro & (YY > suolo)
    t.su(m, "legno", 0.52, 0)
    t.dentro(m & (YY > suolo + 5.0 + 0.8 * np.sin(XX * 0.6)), "legno", 0.32), t.dentro(m & (YY > suolo + 9.4 + 0.8 * np.sin(XX * 0.5 + 2)), "legno", 0.16)
    t.dentro(m & (YY < suolo + 2.4), "verde", 0.72), t.dentro(m & (YY < suolo + 1.1), "verde", 1.0)
    for a, h in ((-15.6, 3), (-13.6, 4), (-1.4, 4), (0.6, 3), (15.4, 4)):                      # gli abeti
        b = float(np.interp(a, x, y))
        t.su(t.pol([(a - 1.8, b + 1), (a, b - h), (a + 1.8, b + 1)]) & dentro, "verde", 0.35, 0.8, stacco=False)
    r = Disegno()
    alto = [(float(a), float(np.interp(a, x, y)) - 9.0) for a in np.arange(-17.0, 6.6, 1.0)]
    alto = [(a, sum(q for _, q in alto[max(0, i - 1):i + 2]) / len(alto[max(0, i - 1):i + 2])) for i, (a, _) in enumerate(alto)]
    r.su(r.tratti(alto, 3.4, 1.8, 1.8) & dentro, "ambra", 0.98, 0)
    a = Disegno(9.4, -10.4, 1, -30)                                     # di fianco, che scavalca la cresta
    a.su(a.pol([(-5.4, -1.0), (-9.8, -6.2), (-7.4, -6.2), (-1.6, -1.6)]), "grigio", 0.50, 0.8)
    a.su(a.pol([(10.4, 0.9), (4.0, -1.6), (1.4, -2.9), (-1.6, -2.6), (-4, -1.4), (-9.4, -0.6), (-9.4, 1.1), (3, 2.0)]), "grigio", 0.30, 1.0, 0.7)
    a.dentro(a.pol([(3.6, -1.4), (1.4, -2.5), (-0.6, -2.2), (0.6, -1.0)]), "ambra", 0.85), a.dentro(a.lin(-7, 0.4, 7, 0.6, 0.8), "grigio", 0.62)
    return [t, r, a]


def sul_numero():
    """La soglia della pista dal sentiero: i tasti, lo 06, e il segno di dove si tocca."""
    dentro = np.hypot(XX, YY) < 18.2
    o = Disegno()
    colli = -8.6 - 1.5 * np.sin(XX * 0.31 + 0.8) - 0.9 * np.sin(XX * 0.83)
    o.su(dentro & (YY > colli) & (YY < -5), "azzurro", 0.0, 0), o.dentro(dentro & (YY > colli) & (YY < colli + 1), "azzurro", 0.5)      # le colline
    o.su(dentro & (YY > -6.4), "verde", 0.50, 0, stacco=False)
    o.dentro((YY > -6.4) & (np.sin(YY * 1.1) > 0.35), "verde", 0.62), o.dentro((YY > -7.4) & (YY < -5.0), "verde", 0.30)
    pista = o.pol([(-2.6, -6.4), (2.6, -6.4), (17.0, 24), (-17.0, 24)]) & dentro
    o.su(pista, "grigio", 0.36, 0)
    o.dentro(pista & (np.abs(np.abs(XX) - (2.3 + (YY + 6.4) * 0.45)) < 0.6), "bianco", 0.8)
    for i in range(-3, 4):                                              # i tasti della soglia
        if i:
            x0, x1 = i * 1.55, i * 2.35
            o.dentro(o.pol([(x0 * 1.5 - 0.7, 9.6), (x0 * 1.5 + 0.7, 9.6), (x1 * 1.5 + 1.0, 17.4), (x1 * 1.5 - 1.0, 17.4)]), "bianco", 1.0)
    o.mappa(-6, 0, ("####..####", "#..#..#...", "#..#..####", "#..#..#..#", "#..#..#..#", "####..####"), {"#": BIANCO})
    for s in (-1, 1):
        o.dentro(o.pol([(s * 1.2, -3.6), (s * 2.0, -3.6), (s * 2.4, -1.6), (s * 1.4, -1.6)]), "bianco", 1.0)
    for s in (-1, 1):
        for y in (-4, 0, 5, 11):
            x = s * (3.8 + (y + 6.4) * 0.47)
            o.su(o.ell(x, y, 1.0) & dentro, "ambra", 0.95, 0)
    o.dentro(o.lin(-4.6, 7.4, -4.2, 8.6, 1.4) | o.lin(4.6, 7.4, 4.2, 8.6, 1.4), "nero", 0.0)
    return [o]


def _ugello(o, acceso):
    """Un ugello da dietro: petali, anello, e dentro il fuoco o il freddo."""
    o.su(o.ell(0, 0, 9.4), "acciaio", 0.55, 2.0, 0.5)
    for i in range(12):
        a = math.radians(30 * i + 15)
        o.dentro(o.lin(6.2 * math.cos(a), 6.2 * math.sin(a), 9.2 * math.cos(a), 9.2 * math.sin(a), 0.9), "acciaio", 0.12)
    if acceso:
        r = np.hypot(o.u + 0.4, o.v + 0.4)
        o.toni(o.ell(0, 0, 6.4), "fiamma", 1.0 - 0.72 * np.clip(r / 6.4, 0, 1) ** 1.3)
        o.dentro(o.ell(-0.6, -0.6, 2.0), "bianco", 1.0)
    else:
        o.su(o.ell(0, 0, 6.4), "nero", 0.12, 0)
        o.dentro(o.ell(0, 0, 4.6) & ~o.ell(0.7, 0.8, 4.4), "nero", 0.75), o.dentro(o.ell(0, 0, 2.6), "nero", 0.5), o.dentro(o.ell(0, 0, 1.1), "nero", 0.0)
        for i in range(6):
            a = math.radians(60 * i)
            o.dentro(o.lin(1.6 * math.cos(a), 1.6 * math.sin(a), 4.4 * math.cos(a), 4.4 * math.sin(a), 0.8), "nero", 0.4)
        o.dentro(o.arco(0, 0, 8.4, 185, 265, 1.2), "bianco", 0.95)      # la brina
    return o


def un_motore():
    """Da dietro: un ugello acceso, uno freddo."""
    c = Disegno()
    c.su(c.pol([(-18, -1), (-13, -9), (13, -9), (18, -1), (14, 9), (-14, 9)]), "nero", 0.45, 2.0)
    c.su(c.pol([(-12, -8), (-17, -15), (-14, -16), (-7, -8)]), "nero", 0.75, 1.0), c.su(c.pol([(12, -8), (17, -15), (14, -16), (7, -8)]), "nero", 0.45, 1.0)
    a = _ugello(Disegno(-8.8, 1, 0.94), True)
    b = _ugello(Disegno(8.8, 1, 0.94), False)
    f = Disegno()
    f.su(f.ell(-8.8, 13.6, 2.4, 1.0), "fiamma", 0.7, 0)
    return [c, a, b]


def aliante():
    """Il Prizrak con le ali che gli servirebbero: lunghe, strette, bianche."""
    a = Disegno(0, 1, 1, 24)
    for s in (-1, 1):
        t = 0.98 if s < 0 else 0.70
        a.su(a.pol([(s * 1, -3.6), (s * 11, -3.0), (s * 19.4, -1.2), (s * 19.4, 0.2), (s * 11, 0.8), (s * 1, 1.6)]), "bianco", t, 0)
        a.dentro(a.pol([(s * 1, 0.2), (s * 11, -0.6), (s * 19.6, -0.6), (s * 19.6, 0.8), (s * 11, 1.2), (s * 1, 2)]), "bianco", t - 0.42)
        a.dentro(a.pol([(s * 14.8, -4), (s * 20, -4), (s * 20, 2), (s * 14.8, 2)]), "rosso", 0.85 if s < 0 else 0.55)
    b = Disegno()
    _prizrak(b, 0.4, 0.8, 0.27, 24, "grigio", 0.44, 0.14)
    return [a, b]


def sette_g():
    """L'accelerometro nella sua cassa quadrata, con la lancetta appoggiata al 7."""
    o = Disegno()
    o.su(o.ret(-15, -15, 30, 30, 4), "grigio", 0.40, 2.4)
    for x in (-13, 11):
        for y in (-13, 11):
            o.su(o.ell(x + 1, y + 1, 1.7), "argento", 0.6, 1.2), o.dentro(o.lin(x, y + 2, x + 2, y, 0.8), "nero", 0.1)
    o.su(o.ell(0, 0, 13.2), "nero", 0.42, 0), o.su(o.ell(0, 0, 12), "nero", 0.12, 0)
    for i in range(10):                                                 # da −2 a 7, in senso orario
        a = math.radians(150 + i * 26.6)
        o.dentro(o.lin(9.2 * math.cos(a), 9.2 * math.sin(a), 11.4 * math.cos(a), 11.4 * math.sin(a), 1.2), "bianco", 0.95)
    o.dentro(o.arco(0, 0, 10.4, 336, 32, 2.6), "rosso", 0.85)
    o.mappa(-6, 1, ("#####", "#####", "...##", "...##", "..##.", "..##.", ".##..", ".##.."), {"#": BIANCO})
    o.mappa(1, 5, (".##.", "#...", "#.##", "#..#", ".##."), {"#": P.NERI + 6})
    a = math.radians(28)
    o.su(o.pol([(10.6 * math.cos(a), 10.6 * math.sin(a)), (1.7 * math.cos(a + 1.57), 1.7 * math.sin(a + 1.57)), (-4 * math.cos(a), -4 * math.sin(a)), (1.7 * math.cos(a - 1.57), 1.7 * math.sin(a - 1.57))]),
         "ambra", 0.95, 0)
    o.su(o.ell(0, 0, 2.2), "grigio", 0.7, 1.4)
    o.punto(-8, -9, BIANCO, 4, 1), o.punto(-9, -8, BIANCO, 1, 2)
    return [o]


def sulla_pancia():
    """Di fianco, senza carrello, posato sul tappeto di schiuma."""
    dentro = np.hypot(XX, YY) < 18.4
    a = Disegno(0.4, 0.6, 1.0, 3)
    a.su(a.pol([(9.6, -4.4), (13.8, -12.6), (17.0, -12.4), (15.4, -3.4)]), "grigio", 0.42, 1.2)      # la deriva
    a.su(a.pol([(-17.6, 3.4), (-8, -1.6), (-4.4, -5.0), (0.6, -6.0), (6, -4.4), (16.4, -2.8), (17.6, 1.6), (13, 6.6), (-9, 6.6)]), "grigio", 0.26, 2.6, 0.6)
    a.dentro(a.pol([(-17.6, 3.4), (-4, -1.2), (16.8, -1.0), (17.4, 1.6), (-6, 3.2)]), "grigio", 0.44)
    a.dentro(a.pol([(-7.4, -1.8), (-4.2, -4.6), (-0.4, -5.2), (-1.6, -2.0)]), "ambra", 0.72), a.dentro(a.lin(-4.2, -4.6, -4.8, -2, 0.8), "nero", 0.2)
    a.dentro(a.pol([(-3, 3.0), (12.6, 1.6), (15, 5), (2, 5.4)]), "grigio", 0.12)
    s = Disegno()
    s.su(s.pol([(-24, 10), (24, 10), (24, 24), (-24, 24)]) & dentro, "bianco", 0.62, 0)
    for x, y, r in ((-15.6, 8.8, 3.6), (-9.8, 7.4, 3.9), (-3.4, 8.4, 3.4), (2.2, 7.4, 3.7), (8.4, 8.0, 3.5), (14.4, 7.4, 3.8), (-13.0, 12.4, 4.0), (-6.2, 12.2, 3.8), (0.4, 12.6, 4.2),
                    (7.2, 12.0, 4.0), (13.0, 12.0, 3.6), (-9, 16.4, 3.8), (-1.6, 17.0, 4.0), (5.8, 16.6, 3.8)):
        s.palla(x, y, r, "foto", 0.62, 1.0, r * 0.92, stacco=False), s.dentro(s.arco(x, y, r, 10, 120, 1.0) & dentro, "foto", 0.58)
    s.togli(~dentro)
    g = Disegno()
    for x, y, r in ((-16.4, 3.6, 1.6), (-13.4, 0.2, 1.1), (16.4, 3.4, 1.5), (-10, -3.4, 0.9)):       # gli spruzzi
        g.su(g.ell(x, y, r) & dentro, "bianco", 0.95, 0)
    return [g, a, s]


# --- Rotta

def carta_consumata():
    """La carta aperta mille volte: le pieghe a fisarmonica, uno strappo, il nastro, il cerchio della tazza."""
    o = Disegno(0, 0, 1, -7)
    m = o.pol([(-17, -12), (-5.6, -9.4), (5.6, -12), (11.6, -10.6), (12.4, -7.6), (17, -7.0), (17, 12.4), (5.6, 9.6), (-5.6, 12.4), (-10, 11.4), (-9.0, 8.0), (-11.6, 11.0), (-17, 9.6)])
    o.su(m, "carta", 0.84, 1.2)
    for x0, x1, t in ((-17, -5.6, 0.0), (-5.6, 5.6, -0.30), (5.6, 17, 0.0)):          # le tre facce della piega
        f = m & o.ret(x0, -14, x1 - x0, 28)
        o.toni(f, "carta", 0.94 + t - 0.12 * np.clip((o.v + 12) / 24, 0, 1), stacco=False)
        o.tinta(f & (o.ell(-13, -7, 7, 5) | o.ell(12, 10, 8, 5.4)), P.T_BOSCO)
        o.tinta(f & (np.abs(o.v - 2.6 - 2.6 * np.sin(o.u * 0.27)) < 1.0), P.T_ACQUA_LINEA)
        o.tinta(f & (np.abs(o.v + 4.6 + 0.30 * o.u) < 0.62), P.MATITA_ROSSA + 1)
    for x in (-5.6, 5.6):
        o.dentro(o.lin(x, -12, x, 12.4, 1.0), "carta", 0.25), o.dentro(o.lin(x + 1, -12, x + 1, 12.4, 0.8), "carta", 1.0)
    o.dentro(o.lin(-17, -1.2, 17, 0.6, 0.9), "carta", 0.34)
    o.dentro(m & (np.abs(np.hypot(o.u - 10.6, o.v - 3.0) - 4.6) < 0.62), "cuoio", 0.75)      # la tazza c'è passata
    for x, y in ((-5.6, -0.6), (5.6, 0.0)):                               # i buchi agli incroci delle pieghe
        o.tinta(o.ell(x, y, 1.3), P.NERI + 1)
    n = Disegno(-6.4, -6.0, 1, -38)
    r = n.ret(-7.6, -2.6, 15.2, 5.2)
    n.toni(r, "fiamma", 0.0, stacco=True), n.toni(r, "ambra", 0.92 - 0.14 * np.clip((n.v + 2.6) / 5.2, 0, 1), stacco=False)      # il nastro adesivo
    n.dentro(r & (np.abs(n.u) > 6.7) & (np.floor(YY) % 2 == 0), "ambra", 0.55), n.dentro(n.ret(-5.4, -1.4, 8, 0.9), "ambra", 1.0)
    return [o, n]


def sull_attimo():
    """Uno spicchio di quadrante, da vicino: la lancetta sul tratto rosso, né prima né dopo."""
    o = Disegno(-1, 13.4)
    r = np.hypot(o.u, o.v)
    ang = np.degrees(np.arctan2(o.u, -o.v))                             # 0 in alto, positivo a destra
    fan = (np.abs(ang) < 47) & (r < 28.6) & (r > 2)
    o.su((np.abs(ang) < 50) & (r < 30.4) & (r > 0.5) | o.ell(0, 0, 5.2), "argento", 0.50, 1.8, 0.5)
    o.toni(fan, "bianco", 0.98 - 0.35 * np.clip((ang + 47) / 94, 0, 1), stacco=False)
    o.dentro(fan & (r > 27.0), "bianco", 0.25)
    o.dentro(fan & (ang > 2) & (ang < 21) & (r > 19.4) & (r < 27), "rosso", 0.72)      # l'attimo
    o.dentro(fan & (ang > 2) & (ang < 21) & (r > 25.6) & (r < 27), "rosso", 1.0)
    for i in range(-4, 5):
        a = math.radians(i * 10.5 - 90)
        g = i % 2 == 0
        o.dentro(o.lin((21.4 if g else 23.6) * math.cos(a), (21.4 if g else 23.6) * math.sin(a), 26 * math.cos(a), 26 * math.sin(a), 1.7 if g else 0.9) & fan, "nero", 0.1)
    a = math.radians(11.4 - 90)
    l = Disegno(-1, 13.4)
    l.su(l.pol([(25.0 * math.cos(a), 25.0 * math.sin(a)), (1.8 * math.cos(a + 1.57), 1.8 * math.sin(a + 1.57)), (-1.8 * math.cos(a + 1.57), -1.8 * math.sin(a + 1.57))]), "nero", 0.42, 1.0)
    l.su(l.ell(0, 0, 3.8), "oro", 0.60, 1.8), l.dentro(l.lin(-1.4, 1.4, 1.4, -1.4, 0.9), "oro", 0.05)
    return [o, l]


def stima_cieca():
    """Il regolo e la matita incrociati, di notte, senza chiedere niente a nessuno."""
    n = Disegno()
    n.su(n.ell(0, 0, 15.6), "notte", 0.24, 1.6)
    n.dentro(n.ell(0, 0, 14.6) & ~n.ell(1.4, 1.6, 15), "notte", 0.55)
    for x, y, c in ((-3, -12, BIANCO), (3, -9, P.FOTO + 11), (11, 1, P.FOTO + 12), (-12, -2, P.FOTO + 11), (-2, 11, BIANCO), (4, 12, P.FOTO + 10), (-11, 5, P.FOTO + 12), (0, -14, P.FOTO + 9)):
        n.punto(x, y, c)
    m = _matita(Disegno(), 13.0, -13.0, -13.0, 13.0, 4.8, "ambra", (0.35, 1.0))
    r = Disegno(0, 0, 1, 45)
    r.su(r.ret(-18, -4.4, 36, 8.8, 0.8), "carta", 0.90, 1.2)
    r.dentro(r.ret(-18, -1.6, 36, 3.2), "carta", 0.62), r.dentro(r.ret(-18, -1.8, 36, 0.8) | r.ret(-18, 1.3, 36, 0.8), "nero", 0.6)
    for i in range(18):
        x = -17 + 34 * math.log10(1 + i * 0.5)
        if x < 17:
            r.dentro(r.lin(x, -4.0, x, -2.2 if i % 2 else -1.8, 0.8) | r.lin(x, 2.2, x, 3.8, 0.8), "nero", 0.3)
    r.dentro(r.lin(-9, -0.6, -9, 0.8, 0.8) | r.lin(-3, -0.6, -3, 0.8, 0.8) | r.lin(9, -0.6, 9, 0.8, 0.8) | r.lin(13, -0.6, 13, 0.8, 0.8), "rosso", 0.7)
    c = Disegno(0, 0, 1, 45)
    c.su(c.ret(-1.4, -6.0, 7.6, 12.0, 1.0), "argento", 0.66, 1.4), c.dentro(c.ret(0.2, -4.4, 4.4, 8.8), "cielo16", 0.86)
    c.dentro(c.lin(2.4, -4.4, 2.4, 4.4, 0.8), "rosso", 0.62)
    return [n, m, r, c]


def dentro_le_righe():
    """La zona ordinata, a tratteggio rosso sulla carta: gli scoppi sono tutti dentro."""
    c = Disegno(0, 0, 1, 4)
    f = c.ret(-14.5, -13.5, 29, 27)
    _carta(c, f)
    orlo = f & ~c.ret(-14.5, -13.5, 29, 1) & ~c.ret(-14.5, -13.5, 1, 27)
    c.tinta(orlo & (c.ell(-13, -10, 9, 7) | c.ell(13, 12, 8, 8) | c.ell(-12, 12, 5, 4)), P.T_BOSCO)
    c.tinta(orlo & (np.abs(c.v + c.u * 0.7 - 11 + 1.4 * np.sin(c.u * 0.5)) < 1.0), P.T_ACQUA)
    for q in (-6, 5):
        c.dentro(c.ret(q, -13.5, 0.9, 27) | c.ret(-14.5, q, 29, 0.9), "carta", 0.60)
    zona = [(-9.6, -5.6), (1.6, -10.0), (10.8, -4.2), (9.0, 7.0), (-3.6, 9.6), (-10.6, 3.6)]
    c.tinta(c.pol(zona) & orlo & ((np.indices((N, N)).sum(0) % 4) == 0), P.MATITA_ROSSA + 3)
    c.tinta(c.tratti(zona, 4.0, 4.2, 2.0, True), P.MATITA_ROSSA)
    s = Disegno(0, 0, 1, 4)
    for x, y, q in ((-3.4, -2.6, 4.2), (4.6, -1.6, 3.6), (0.6, 4.6, 3.8)):
        s.su(_scoppio(s, x, y, q), "fiamma", 0.62, 1.4), s.dentro(_scoppio(s, x, y, q * 0.55), "fiamma", 1.0)
    return [c, s]


def _scoppio(o, x, y, r, punte=8, dentro=0.56):
    pt = []
    for i in range(punte * 2):
        a, q = math.radians(180.0 / punte * i + 11), r if i % 2 == 0 else r * dentro
        pt.append((x + q * math.cos(a), y + q * math.sin(a)))
    return o.pol(pt)


def spaccato():
    """Il cronometro fermato esattamente sullo zero."""
    c = _cronometro(0, 2.4, 14.6, "argento", "bianco", 0, 2.0)
    c.mappa(-3, 5, (".####.", "##..##", "##..##", "##..##", "##..##", "##..##", ".####."), {"#": P.NERI + 1})
    for i in range(60):
        a = math.radians(6 * i)
        if i % 5:
            c.dentro(c.ell(12.0 * math.cos(a), 12.0 * math.sin(a), 0.5), "foto", 0.5)
    c.punto(-9, -6, BIANCO, 3, 1), c.punto(-10, -5, BIANCO, 1, 2)
    s = Disegno()
    for a in (-62, -118):                                               # il clic
        q = math.radians(a)
        s.su(s.lin(18.4 * math.cos(q), 3 + 18.4 * math.sin(q), 21.0 * math.cos(q), 3 + 21.0 * math.sin(q), 1.6), "ambra", 0.95, 0)
    return [s, c]


# --- Armi

def nel_punto():
    """Il compasso con la punta nel centro del bersaglio."""
    b = Disegno(0, 5.0)
    b.su(b.ell(0, 0, 14.6, 12.4), "bianco", 0.92, 1.2)
    for r, c, t in ((12.0, "nero", 0.35), (9.4, "bianco", 0.95), (6.6, "rosso", 0.66), (3.8, "bianco", 0.95), (1.7, "rosso", 0.60)):
        b.dentro(b.ell(0, 0, r, r * 0.85), c, t)
    k = Disegno()
    k.canna(5.0, -14.4, 0.2, 4.6, 3.4, "argento", 0.10, 1.0, w1=1.0)
    k.canna(5.4, -14.4, 13.4, 5.6, 3.4, "argento", 0.05, 0.85, w1=2.2)
    k.canna(12.2, 2.6, 14.0, 7.2, 3.0, "rosso", 0.2, 0.9, w1=1.0)       # la mina
    k.canna(5.2, -20.0, 5.2, -15.0, 2.6, "oro", 0.1, 1.0), k.su(k.ell(5.2, -13.6, 3.4), "oro", 0.62, 1.8), k.su(k.ell(5.2, -13.6, 1.2), "oro", 0.15, 0)
    k.su(k.arco(5.2, -13.6, 11.4, 66, 104, 1.8), "oro", 0.72, 0.8)
    return [b, k]


def _chiave(o, rampa, denti, testa="tonda"):
    """Una chiave appesa per la testa in (0, 0), la canna in giù."""
    if testa == "tonda":
        o.su(o.ell(0, 0, 4.4), rampa, 0.60, 1.6, 0.5)
    elif testa == "trifoglio":
        o.su(o.ell(-2.6, 0.4, 2.7) | o.ell(2.6, 0.4, 2.7) | o.ell(0, -2.4, 2.7) | o.ret(-1.6, -1, 3.2, 4), rampa, 0.60, 1.5, 0.5)
    else:
        o.su(o.ret(-4.2, -3.8, 8.4, 7.4, 1.6), rampa, 0.60, 1.6, 0.5)
    o.togli(o.ell(0, -0.6, 1.5))
    o.canna(0, 3.4, 0, 17.0, 2.4, rampa, 0.10, 1.0), o.su(o.ret(-1.8, 3.8, 3.6, 1.6), rampa, 0.8, 0.8)
    for y, w in denti:
        o.su(o.ret(0.9, y, w, 1.9), rampa, 0.55, 0.8, stacco=False)
    return o


def ogni_chiave():
    """L'anello dell'armeria: quattro chiavi, nessuna uguale."""
    a = Disegno(0, -8.6)
    a.su(a.ell(0, 0, 8.4) & ~a.ell(0, 0, 6.2), "argento", 0.60, 1.4, 0.5)
    c1 = _chiave(Disegno(-6.6, -3.4, 1, 34), "bronzo", ((13.0, 3.6), (15.4, 2.6)), "quadra")
    c2 = _chiave(Disegno(-2.4, -0.6, 1, 11), "oro", ((12.4, 3.2), (15.0, 4.2)), "tonda")
    c3 = _chiave(Disegno(3.0, -0.6, 1, -13), "argento", ((11.4, 4.0), (13.4, 2.4), (15.4, 4.0)), "trifoglio")
    c4 = _chiave(Disegno(7.0, -3.4, 0.94, -38), "oro", ((13.2, 4.2),), "quadra")
    f = Disegno(0, -8.6)
    f.su(f.arco(0, 0, 7.3, 200, 340, 2.0), "argento", 0.85, 0.8)
    return [a, c1, c4, c2, c3, f]


def fumo_e_stelle():
    """Il bengala che brucia, e il missile che ha creduto a lui."""
    f = Disegno()
    for x, y, r, t in ((14.4, -14.2, 2.2, 0.55), (15.0, -10.6, 2.6, 0.72), (13.4, -7.4, 2.4, 0.9)):
        f.su(f.ell(x, y, r), "fumo", t, 1.8, stacco=False)
    for x, y, r, t in ((-15.4, 11.4, 2.8, 0.66), (-12.4, 12.6, 2.6, 0.80), (-16.4, 6.8, 1.8, 0.5)):
        f.su(f.ell(x, y, r), "fumo", t, 1.8, stacco=False)
    s = Disegno(8.6, -1.8)
    s.su(_scoppio(s, 0, 0, 9.0, 8, 0.44), "fiamma", 0.60, 0), s.dentro(_scoppio(s, 0, 0, 6.6, 8, 0.5), "fiamma", 0.86)
    s.dentro(s.ell(0, 0, 3.2), "fiamma", 1.0), s.dentro(s.ell(0, 0, 1.8), "bianco", 1.0)
    for x, y in ((8, 10), (3, 12), (11, 5)):                            # le gocce che cadono
        f.su(f.ell(x, y, 1.1), "fiamma", 0.8, 0)
    m = Disegno(-5.6, 6.0, 1, -29)
    m.canna(-11.6, 0, -8.6, 0, 3.4, "fiamma", 0.5, 1.0)
    for v in (-1, 1):
        m.su(m.pol([(-8.6, v * 1.6), (-10.6, v * 5.8), (-6.8, v * 5.8), (-4.0, v * 1.6)]), "argento", 0.70 if v < 0 else 0.35, 0.9)
        m.su(m.pol([(3.0, v * 1.6), (2.4, v * 4.2), (4.6, v * 4.2), (6.4, v * 1.6)]), "argento", 0.75 if v < 0 else 0.35, 0.7)
    m.canna(-9, 0, 7.4, 0, 4.4, "bianco", 0.05, 1.0), m.canna(7.2, 0, 12.0, 0, 4.4, "nero", 0.2, 1.0, w1=1.2)
    m.dentro(m.ret(-2.4, -2.4, 1.6, 4.8), "rosso", 0.72), m.dentro(m.ret(5.4, -2.4, 1.2, 4.8), "ambra", 0.85)
    return [f, s, m]


CARRO = ("......cccc.....", ".....cCCCCcaaaaa", ".....CCCCCCc....", ".vVVVVVVVVVVVv..", "vVVVVVVVVVVVVVv.", "nnnnnnnnnnnnnnn.", "nogonogonogonon.", "ngGgngGgngGgngn.", ".nnnnnnnnnnnnn..")


def due_con_uno():
    """Uno scoppio solo, e le due sagome ai lati spente insieme."""
    dentro = _regolare(6, 17.8, 30)
    t = Disegno()
    t.su(t.pol([(-24, 6), (24, 6), (24, 24), (-24, 24)]) & dentro, "legno", 0.44, 0)
    t.dentro(t.pol([(-24, 6), (24, 6), (24, 7.2), (-24, 7.2)]), "legno", 0.75)
    for x, y in ((-12, 14), (-6, 16), (7, 15), (12, 13), (3, 17)):
        t.punto(x, y, P.LEGNO + 11, 2, 1)
    v = Disegno(0, -1)
    v.su(_scoppio(v, 0, -3.0, 14.4, 9, 0.50), "fiamma", 0.30, 0), v.dentro(_scoppio(v, 0, -2.4, 11.0, 9, 0.52), "fiamma", 0.66)
    v.dentro(_scoppio(v, 0, -1.8, 7.4, 9, 0.6), "fiamma", 0.95), v.dentro(v.ell(0, -1.0, 3.2), "bianco", 1.0)
    colori = {"c": SM_VERDE + 4, "C": SM_VERDE + 3, "a": SM_VERDE + 4, "v": SM_VERDE + 3, "V": SM_VERDE + 2, "n": P.NERI + 2, "o": P.NERI + 4, "g": P.NERI + 5, "G": P.FOTO + 12}
    a, b = Disegno(), Disegno()
    a.mappa(-20, 0, tuple(r[::-1] for r in CARRO), colori), b.mappa(5, 0, CARRO, colori)
    c = Disegno(0, 12.4)
    c.su(c.ell(0, 0, 6.4, 2.8), "legno", 0.90, 1.2), c.su(c.ell(0, 0.3, 4.8, 1.7), "nero", 0.05, 0), c.dentro(c.ell(0, 0.9, 3.0, 0.8), "fiamma", 0.62)
    return [t, v, a, b, c]


def raffica_corta():
    """Un bossolo da 30, ancora caldo."""
    f = Disegno()
    f.su(f.spez([(9.0, -9.6), (12.4, -11.6), (11.6, -14.6), (14.4, -16.0)], 3.0) | f.ell(11.6, -11.8, 2.4), "fumo", 0.88, 1.6)
    f.su(f.spez([(7.4, -11.4), (7.0, -14.4), (9.0, -17.2)], 2.0), "fumo", 0.62, 1.2)
    o = Disegno(-1.4, 1.4, 1, 40)
    o.canna(0, -13.4, 0, -7.6, 6.0, "oro", 0.0, 1.0), o.canna(0, -7.8, 0, -4.4, 6.0, "oro", 0.0, 1.0, w1=9.6, stacco=False)
    o.canna(0, -4.6, 0, 12.2, 9.6, "oro", 0.0, 1.0, w1=10.4, stacco=False)
    o.canna(0, 12.0, 0, 13.4, 8.4, "oro", 0.0, 0.4), o.canna(0, 13.2, 0, 16.0, 11.0, "oro", 0.0, 1.0)
    o.su(o.ell(0, -13.4, 3.0, 1.3), "oro", 0.85, 0), o.dentro(o.ell(0, -13.4, 2.1, 0.8), "nero", 0.0)
    o.dentro(o.ret(-6, 8.6, 12, 1.2), "rosso", 0.60)
    return [f, o]


def lampo():
    """Il punto del laser, per un attimo, fra i quattro angoli di mira."""
    a = Disegno()
    for sx in (-1, 1):
        for sy in (-1, 1):
            a.su(a.lin(sx * 13.0, sy * 12.4, sx * 7.4, sy * 12.4, 2.2) | a.lin(sx * 13.0, sy * 12.4, sx * 13.0, sy * 6.8, 2.2), "bianco", 0.90, 0)
    s = Disegno()
    s.su(_scoppio(s, 0, 0, 10.4, 4, 0.22) | _scoppio(Disegno(0, 0, 1, 45), 0, 0, 7.0, 4, 0.30), "rosso", 0.42, 0)
    r = np.hypot(s.u, s.v)
    s.toni(s.ell(0, 0, 6.6), "rosso", 0.92 - 0.5 * np.clip(r / 6.6, 0, 1), stacco=False)
    s.dentro(_scoppio(s, 0, 0, 8.6, 4, 0.12), "rosso", 1.0)
    s.dentro(s.ell(0, 0, 3.4), "fiamma", 0.86), s.dentro(s.ell(0, 0, 2.0), "bianco", 1.0)
    return [a, s]


def rumore_bianco():
    """Il monitor pieno di neve: l'aggancio non c'è più."""
    o = Disegno()
    for x in (-9, 7):
        o.canna(x + 1, 12, x + 1, 16.4, 3.4, "nero", 0.2, 0.9)
    o.su(o.ret(-16.5, -13.5, 33, 27, 3), "grigio", 0.46, 2.4), o.su(o.ret(-14.5, -11.5, 23, 22, 3.6), "nero", 0.3, 0)
    vetro = o.ret(-13.5, -10.5, 21, 20, 3.0)
    caso = np.random.default_rng(1986).random((N, N))
    fasce = 0.62 + 0.24 * np.sin(YY * 0.62 + 0.8) - 0.10 * np.clip(np.hypot(XX + 6, YY + 5) / 14, 0, 1)
    o.toni(vetro, "foto", np.clip(fasce + (caso - 0.5) * 1.05, 0.02, 1.0))
    o.dentro(vetro & (YY > 2) & (YY < 4), "foto", 0.98), o.dentro(vetro & (YY > 4) & (YY < 5), "foto", 0.1)      # la riga che scorre
    for y, t in ((-8, 0.95), (-1.6, 0.62)):
        o.su(o.ell(12.0, y, 2.6), "nero", 0.45, 1.4), o.dentro(o.lin(12.0, y, 13.0, y - 1.8, 1.0), "bianco", 1.0)
    for y in (4, 6, 8):
        o.dentro(o.ret(10, y, 4.4, 1), "nero", 0.1)
    o.punto(11, 10, P.SPIE + 2, 2, 1)
    return [o]


def sordina():
    """La volata del cannone fasciata con un panno, legato stretto."""
    o = Disegno(0, 0, 1, -32)
    o.canna(-22, 0, 4, 0, 7.4, "acciaio", 0.0, 1.0), o.canna(-13, 0, -9, 0, 10.4, "acciaio", 0.0, 1.0), o.canna(-19.6, 0, -17.6, 0, 9.4, "acciaio", 0.0, 0.8)
    o.togli(np.hypot(XX, YY) > 20.4)
    p = Disegno(0, 0, 1, -32)
    p.su(p.pol([(-4.6, -5.4), (2, -6.4), (9, -7.0), (15.4, -5.4), (17.6, -0.6), (15.6, 5.2), (9.6, 7.4), (2, 6.2), (-4.6, 5.6), (-6.2, 0)]), "carta", 0.76, 4.0, 0.62)
    for a, b, t in (((3, -5.6), (14.6, -3.4), 0.42), ((3.2, 1.6), (16.6, 1.0), 0.36), ((3, 5.0), (13.4, 4.4), 0.30), ((4, -2.2), (12, -1.2), 1.0), ((-4, -3), (0, -2.2), 0.5), ((-4.4, 3), (0, 2.4), 0.36)):
        p.dentro(p.lin(*a, *b, 1.0), "carta", t)
    p.su(p.pol([(0.4, -7.0), (3.4, -7.4), (3.6, 7.0), (0.8, 7.0)]), "rosso", 0.60, 1.4)      # la legatura
    n = Disegno(0, 0, 1, -32)
    n.su(n.pol([(2.4, 5.6), (-2.6, 13.4), (0.8, 13.0), (4.0, 7.0)]), "rosso", 0.72, 1.2), n.su(n.pol([(2.6, 5.6), (5.0, 13.6), (7.2, 11.4), (4.4, 6)]), "rosso", 0.46, 1.2)
    n.su(n.ell(2.4, 6.2, 2.5), "rosso", 0.78, 1.6)
    return [o, p, n]


# --- Casa

def _goccia(o, x, y, r, rampa="ambra", tono=0.70):
    o.su(o.ell(x, y, r) | o.pol([(x - r * 0.86, y - r * 0.45), (x, y - r * 2.3), (x + r * 0.86, y - r * 0.45)]), rampa, tono, 1.6)
    o.dentro(o.ell(x - r * 0.35, y - r * 0.05, r * 0.30, r * 0.42), "bianco", 1.0)


def pieno_in_volo():
    """La pistola del rifornimento, il tubo e una goccia."""
    t = Disegno()
    for a, b in (((-10.4, 4), (-13.4, 9.4)), ((-13.4, 9.4), (-9.6, 14.6)), ((-9.6, 14.6), (-2, 15.4)), ((-2, 15.4), (4, 12.6))):
        t.canna(*a, *b, 4.2, "nero", 0.1, 1.0)
    p = Disegno(0, -2)
    p.canna(5, -4.6, 11.6, -4.6, 4.4, "argento", 0.05, 1.0), p.canna(11.2, -4.6, 15.4, 1.0, 4.2, "argento", 0.05, 1.0), p.canna(15.4, 0.6, 15.4, 5.0, 4.0, "argento", 0.05, 1.0)
    p.su(p.ell(11.4, -4.6, 2.2), "argento", 0.72, 1.4, stacco=False), p.dentro(p.ret(13.4, 4.0, 4, 1.0), "argento", 0.0)
    p.su(p.pol([(-6.6, 1.6), (-1.0, 8.2), (5.6, 7.6), (6.2, 1.0), (4.4, 1.0), (4.0, 5.6), (-0.4, 6.0), (-4.6, 1.4)]), "argento", 0.45, 1.0)      # il ponticello
    p.su(p.pol([(-2.0, 1.0), (0.4, 1.0), (1.4, 4.4), (-0.2, 5.0)]), "nero", 0.6, 0.8)
    p.su(p.pol([(-13, 7.4), (-9.4, -3.4), (-7, -7.6), (4.2, -8.6), (6.6, -7.0), (6.6, -1.6), (4, 1.4), (-4.4, 1.6), (-7.0, 8.4)]), "rosso", 0.60, 3.2, 0.55)
    p.su(p.ret(-3.6, -11.0, 6.0, 3.0, 1), "argento", 0.62, 1.2)
    p.dentro(p.lin(-6, -5.8, 3.4, -6.6, 1.0), "rosso", 1.0), p.dentro(p.ret(-2.4, -3.8, 5.6, 2.6), "bianco", 0.95), p.dentro(p.ret(-1.6, -2.8, 4, 0.8), "nero", 0.2)
    g = Disegno()
    _goccia(g, 15.0, 10.6, 2.7)
    return [t, p, g]


def come_nuovo():
    """La chiave inglese tornata al suo gancio, e lo straccio pulito."""
    s = Disegno(8.0, 1)
    s.su(s.pol([(-3.4, -10.6), (3.0, -10.6), (5.4, -3), (4.2, 3.4), (6.4, 10.4), (2.8, 9.4), (0.6, 12.6), (-2.4, 9.6), (-5.6, 11.4), (-4.4, 2.4), (-5.6, -3)]), "rosso", 0.56, 3.0, 0.6)
    for a, b, t in (((-1.6, -9.6), (-2.8, 7.6), 0.12), ((1.6, -9.6), (2.4, 7.4), 0.22), ((-0.2, -8.6), (0.0, 9), 0.92)):
        s.dentro(s.lin(*a, *b, 1.0), "rosso", t)
    b = Disegno()
    b.su(b.ret(-15.4, -14.6, 30.8, 3.6, 1.2), "legno", 0.70, 1.2), b.dentro(b.ret(-14, -13.8, 27, 0.9), "legno", 1.0)
    b.su(b.ret(5.6, -13.0, 4.6, 4.6, 1.8), "oro", 0.66, 1.4)
    k = Disegno(-5.0, 0.6, 1, 9)
    k.su(k.ell(0, -8.4, 4.9), "argento", 0.58, 1.8, 0.5), k.togli(k.ell(0, -8.6, 2.2))
    k.canna(0, -4.4, 0, 6.6, 4.6, "argento", 0.05, 1.0, w1=5.6), k.dentro(k.ret(-0.9, -2.6, 1.8, 7.0), "argento", 0.28)
    k.su((k.ell(0, 10.0, 6.6) | k.pol([(-6.6, 10), (-5.4, 17.0), (-2.4, 17.0), (-2.6, 10), (2.6, 10), (2.4, 16.4), (5.4, 16.4), (6.6, 10)])) & ~k.pol([(-2.6, 18), (-2.6, 11.6), (0, 9.6), (2.6, 11.6), (2.6, 18)]),
         "argento", 0.56, 2.0, 0.55)
    g = Disegno()
    g.su(g.spez([(-3.6, -13), (-3.6, -8.4), (-5.2, -6.8), (-6.8, -8.0)], 2.0), "oro", 0.85, 0.9)
    return [s, b, k, g]


def al_primo_colpo():
    """Il cestello visto dalla sonda, col fiocco di un regalo."""
    o = Disegno(0, 1.6)
    r, a = np.hypot(o.u, o.v), np.degrees(np.arctan2(o.v, o.u)) % 360
    o.su(o.ell(0, 0, 14.6), "bianco", 0.88, 2.2, 0.55)
    o.dentro(o.ell(0, 0, 14.6) & (r > 11.0) & (a % 30 < 5), "foto", 0.45)            # gli spicchi della corona
    o.toni(o.ell(0, 0, 11.0), "nero", 0.35 - 0.3 * np.clip((o.u + o.v) / 14, -1, 1) * 0.5)
    for i in range(12):
        q = math.radians(30 * i + 15)
        o.canna(3.6 * math.cos(q), 3.6 * math.sin(q), 11.0 * math.cos(q), 11.0 * math.sin(q), 1.3, "argento", 0.35, 0.95, stacco=False)
    o.dentro((np.abs(r - 11.2) < 0.6), "argento", 0.55)
    o.su(o.ell(0, 0, 4.4), "argento", 0.55, 1.8), o.su(o.ell(0, 0, 2.3), "ambra", 0.80, 1.2)
    f = Disegno(6.6, -8.8, 1, 18)
    f.su(f.pol([(-1, 0.6), (-6.6, 9.0), (-3.4, 8.6), (-2.2, 11.4), (1.2, 1.4)]), "rosso", 0.42, 1.4), f.su(f.pol([(1, 0.6), (5.4, 9.6), (3.0, 9.0), (1.2, 11.6), (-1.2, 1.4)]), "rosso", 0.30, 1.4)
    for s in (-1, 1):
        f.su(f.pol([(0, 0), (s * 4.0, -4.6), (s * 8.4, -4.4), (s * 9.2, 0), (s * 7.4, 3.6), (s * 3.4, 2.8)]), "rosso", 0.66 if s < 0 else 0.52, 2.2, 0.6)
        f.dentro(f.pol([(s * 4.4, -2.0), (s * 7.0, -2.0), (s * 7.2, 0.8), (s * 4.6, 0.8)]), "rosso", 0.12)
    f.su(f.ell(0, 0, 2.7), "rosso", 0.82, 1.6)
    return [o, f]


def muto_al_tubo():
    """Il microfono barrato, e sopra le tre luci dell'agganciatore: ha parlato solo quella verde."""
    p = Disegno(0, -15)
    p.su(p.ret(-9.5, -3.5, 19, 7, 3), "acciaio", 0.42, 1.6)
    for x, luce, riflesso in ((-6, SM_ROSSO + 1, SM_ROSSO + 3), (0, P.AMBRA + 1, P.AMBRA + 3), (6, P.HUD + 6, BIANCO)):
        p.tinta(p.ret(x - 1.5, -1.5, 3, 3), luce), p.punto(x - 1, -16, riflesso)
    m = Disegno(0, 3.2)
    m.su(m.arco(0, -0.4, 10.4, 0, 180, 2.0), "argento", 0.30, 0.8)
    m.canna(0, 9, 0, 14, 3.0, "argento", 0.1, 0.7), m.su(m.ret(-7, 13, 14, 2.8, 1.2), "argento", 0.36, 1.2)
    testa = m.ret(-7, -11, 14, 19.4, 6.9)
    m.su(testa, "argento", 0.42, 3.8, 0.7)
    for y in range(-8, 1, 2):
        m.dentro(testa & m.ret(-5.4, y - 0.2, 10.8, 0.9), "argento", 0.0)
    m.dentro(m.ret(-7, 1.8, 14, 1.3) & testa, "argento", 0.80)
    x = Disegno(0, 2.8)
    x.su(x.lin(-11.5, 11.5, 11.5, -11.5, 3.2), "rosso", 0.74, 1.4)
    return [p, m, x]


def pista_non_sua():
    """La scaletta di un altro aeroporto, col tappeto rosso."""
    o = Disegno(0, 0.6)
    scalini = [(-15.0 + 3.9 * i, 9.4 - 3.7 * i) for i in range(6)]
    profilo = [(-15.0, 13.0)]
    for x, y in scalini:
        profilo += [(x, y), (x + 3.9, y)]
    for x in (-9.0, 9.4):
        o.su(o.ell(x, 14.0, 3.2), "nero", 0.35, 1.4), o.dentro(o.ell(x, 14.0, 1.2), "argento", 0.9)
    o.su(o.pol(profilo + [(14.6, -9.1), (14.6, 13.0)]), "blu", 0.62, 1.4)
    o.dentro(o.pol([(3.6, 11.0), (11.6, 11.0), (11.6, 3.6)]), "nero", 0.0), o.dentro(o.lin(3.4, 11.2, 11.8, 3.4, 1.4), "blu", 0.95)
    for x, y in scalini:                                                # il tappeto, scalino per scalino
        o.dentro(o.pol([(x, y), (x + 3.9, y), (x + 3.9, y + 1.8), (x, y + 1.8)]), "rosso", 0.90), o.dentro(o.pol([(x, y + 1.6), (x + 1.4, y + 1.6), (x + 1.4, y + 4.4), (x, y + 4.4)]), "rosso", 0.40)
    r = Disegno(0, 0.6)
    r.su(r.spez([(-13.6, 2.4), (6.4, -16.0), (14.0, -16.0)], 1.6) | r.lin(-13.4, 9, -13.4, 2.4, 1.4) | r.lin(-3.6, 0, -3.6, -6.6, 1.2) | r.lin(6.2, -9, 6.2, -16, 1.2) | r.lin(13.8, -9, 13.8, -16, 1.4),
         "bianco", 0.92, 0)
    t = Disegno(0, 0.6)
    t.su(t.pol([(-19, 13.6), (-13.6, 13.6), (-12.6, 16.2), (-19, 16.2)]), "rosso", 0.62, 0.8)
    return [t, r, o]


def gocce():
    """L'indicatore del carburante sullo zero, la spia accesa, e l'ultima goccia."""
    o = Disegno(0, 4.6)
    r, a = np.hypot(o.u, o.v), np.degrees(np.arctan2(-o.v, o.u))
    fan = (o.v < 3.0) & (r < 17.6)
    o.su(fan, "argento", 0.48, 2.2, 0.55)
    dentro = (o.v < 0.8) & (r < 15.2)
    o.su(dentro, "nero", 0.12, 0)
    o.dentro(dentro & (r > 11.0) & (r < 14.2) & (a > 142) & (a <= 180), "rosso", 0.72)
    for i in range(9):
        q = math.radians(180 - 22.5 * i)
        o.dentro(o.lin((10.2 if i % 4 == 0 else 12.0) * math.cos(q), -(10.2 if i % 4 == 0 else 12.0) * math.sin(q), 14.2 * math.cos(q), -14.2 * math.sin(q), 1.6 if i % 4 == 0 else 0.9) & dentro, "bianco", 1.0)
    o.scritta(-11, -2, "0", BIANCO)
    q = math.radians(170)
    o.su(o.pol([(12.4 * math.cos(q), -12.4 * math.sin(q)), (1.4, -1.8), (1.6, 1.4)]), "ambra", 0.98, 0)
    o.su(o.ell(0, 0, 3.0), "argento", 0.66, 1.4)
    o.su(o.ell(7.0, -4.8, 2.9), "argento", 0.45, 0.8), o.toni(o.ell(7.0, -4.8, 2.1), "rosso", 1.0, stacco=False), o.punto(6, -1, BIANCO)
    g = Disegno()
    _goccia(g, 0, 14.0, 2.9)
    return [o, g]


def _stivale(o, s=0.0):
    """Uno stivale di fianco, la punta a sinistra."""
    o.su(o.pol([(-1.4, -13.6), (7.4, -13.6), (7.0, 5), (8.0, 9.6), (-2, 9.6), (-12.6, 9.6), (-13.4, 6.4), (-11.4, 3.2), (-5.6, 1.4), (-2.2, -2.4)]), "cuoio", 0.55 + s, 3.4, 0.62)
    o.dentro(o.ret(-1.6, -13.6, 9.2, 2.4), "cuoio", 0.95 + s), o.dentro(o.ret(-1.6, -11.4, 9.2, 0.9), "cuoio", 0.0)
    for y in (-7.6, -4.8, -2.0):                                        # i lacci
        o.dentro(o.lin(-1.8, y, 2.4, y - 1.2, 1.0), "carta", 0.75)
    o.dentro(o.lin(-10.4, 4.2, -5.6, 2.8, 1.0), "cuoio", 1.0 + s)
    o.su(o.pol([(-13.8, 9.0), (8.6, 9.0), (8.6, 12.4), (3.0, 12.4), (2.4, 11.0), (-2.4, 11.0), (-3.0, 12.4), (-13.4, 12.4)]), "nero", 0.30, 1.0)
    fango = o.v > 7.0 + 1.3 * np.sin(o.u * 1.3) + 0.9 * np.sin(o.u * 2.7 + 1)
    m = o.m & fango & (o.v < 11.4)
    o.dentro(m, "avana", 0.42), o.dentro(m & ((np.floor(XX) * 3 + np.floor(YY) * 5) % 7 == 0), "avana", 0.72), o.dentro(m & (o.v > 10.2), "avana", 0.18)
    return o


def a_piedi():
    """Gli stivali di chi è tornato camminando."""
    a = _stivale(Disegno(5.2, -2.4, 0.95, 6), -0.25)
    b = _stivale(Disegno(-1.4, 1.8, 1.0, 0))
    z = Disegno()
    for x, y, r in ((-14.0, 15.2, 1.3), (9.6, 15.0, 1.6), (13.0, 13.4, 1.0)):
        z.su(z.ell(x, y, r, r * 0.8), "avana", 0.45, 0.8)
    return [z, a, b]


def _cemento():
    """La piazzola chiara, dentro la cornice dell'ottagono."""
    g = Disegno()
    g.toni(_regolare(8, 18.4) & (YY > 13), "foto", np.where(YY < 14, 0.96, 0.80 - 0.02 * (YY - 13)))
    for x, y, w in ((-9, 16, 3), (6, 15, 2), (1, 17, 3), (-4, 15, 1), (10, 16, 2)):
        g.dentro(g.ret(x, y - 0.5, w, 1), "foto", 0.62)
    return g


def _fianco(o, m, cerchio, tono):
    """Il fianco di uno pneumatico, qualunque sia la sagoma: gonfio a metà strada fra il cerchio e l'orlo."""
    d1, d2 = nd.distance_transform_edt(~cerchio), nd.distance_transform_edt(np.pad(m, 1))[1:-1, 1:-1]
    u = d1 / np.maximum(d1 + d2, 1e-6)
    gy, gx = np.gradient(nd.gaussian_filter(np.sqrt(np.clip(1 - (2 * u - 1) ** 2, 0, 1)) * np.minimum(d1 + d2, 12) * 0.55, 0.9))
    o.toni(m, "foto", np.clip(tono + 0.42 * (gx * 0.55 + gy * 0.83) / np.sqrt(1 + gx * gx + gy * gy), 0.12, 0.80))


def _cerchione(o, x, y, r, k=1.0, foro=1.35):
    """Il cerchio di una ruota d'aereo: l'orlo lucido, la gola, il disco con sei fori, il mozzo. k: quanto lo si vede di sbieco."""
    luce = ((o.u - x) / k * 0.55 + (o.v - y) * 0.83) / r
    for q, a, b in ((r, 0.84, -0.24), (r - 1.4, 0.16, 0.20), (r - 2.5, 0.74, -0.26)):
        o.toni(o.ell(x, y, q * k, q), "argento", np.clip(a + b * luce, 0, 1), stacco=q == r)
    for i in range(6):
        a, q = math.radians(60 * i + 90), (r - 2.5) * 0.60
        o.dentro(o.ell(x + q * k * math.cos(a), y + q * math.sin(a), foro * max(k, 0.8), foro), "nero", 0.0)


def gomma_a_terra():
    """Di fianco: il cerchio è sceso a toccare il cemento, la gomma è alta sopra e si spande ai due lati."""
    t = Disegno()
    m = (t.ell(0, -0.8, 15.4) & (YY < 6)) | ((t.ell(-13.4, 9.4, 6.9, 5.0) | t.ell(13.4, 9.4, 6.9, 5.0) | t.ret(-13.4, 6.4, 26.8, 9)) & (YY < 13))
    _fianco(t, m, t.ell(0, 4, 9.4), 0.46)
    t.dentro((np.abs(np.hypot(XX, YY + 0.8) - 12.8) < 0.5) & (YY < 3), "foto", 0.24)       # la costola
    for s in (-1, 1):                                                    # le pieghe, dove il fianco cede
        t.dentro(t.spez([(s * 9.6, 2.8), (s * 13.0, 3.8), (s * 15.4, 5.8)], 1.0), "foto", 0.12)
        t.dentro(t.spez([(s * 10.4, 8.8), (s * 14.0, 8.6), (s * 17.0, 9.8)], 1.0), "foto", 0.16)
    for i in range(3):
        t.punto(-9 + i, -11 - i, P.FOTO + 12)                            # il lume sulla spalla
    _cerchione(t, 0, 4, 9.0)
    t.su(t.ell(0, 4, 1.9), "argento", 0.9, 1.0)
    return [_cemento(), t]


# --- Addestramento

def ore_di_scuola():
    """La campanella della scuola di volo, a metà rintocco."""
    o = Disegno(0, -0.6, 1, -22)
    b = Disegno(0, -0.6, 1, -22)
    b.palla(3.0, 11.6, 2.8, "oro", 0.0, 0.85)                            # il batacchio
    o.canna(0, -16.6, 0, -6.6, 3.6, "legno", 0.2, 1.0, w1=4.8), o.palla(0, -16.4, 2.6, "legno", 0.3, 1.0), o.canna(0, -7.4, 0, -5.4, 6.2, "oro", 0.1, 1.0)
    corpo = o.pol([(-3.4, -5.6), (3.4, -5.6), (6.2, -3.0), (7.2, 2), (8.0, 6), (11.0, 9.4), (11.0, 11.4), (-11.0, 11.4), (-11.0, 9.4), (-8.0, 6), (-7.2, 2), (-6.2, -3.0)])
    larg = np.interp(o.v, [-6, -3, 2, 6, 9.4, 12], [3.4, 6.2, 7.2, 8.0, 11.0, 11.0])
    q = np.clip(o.u / larg, -1, 1)
    o.toni(corpo, "oro", np.clip(0.98 - 0.62 * np.abs(q + 0.42) ** 0.9 - 0.12 * (q > 0.7), 0.04, 1))
    o.dentro(corpo & (np.abs(o.v - 7.4) < 0.6), "oro", 0.12), o.dentro(corpo & (o.v > 10.4), "oro", 0.16), o.dentro(corpo & (np.abs(o.v + 1.8) < 0.5), "oro", 0.25)
    o.dentro(o.lin(-3.4, -2.6, -4.2, 5.4, 1.4), "bianco", 1.0)
    return [b, o]


CORSIVO = ("..#...#.......#...", ".#.#.#.#.....#.#..", ".#.#.#.#.##..#.#.#", "#..##..##..##.##.#", "...#...#.......#..")


def senza_sbavature():
    """Una pagina di bella scrittura, il pennino, il calamaio: neanche una macchia."""
    f = Disegno()
    f.su(f.pol([(-14, -13.6), (10.4, -14.4), (11, 11), (-13.4, 12)]), "carta", 0.94, 1.2)
    for i in range(5):
        y = -7 + 5 * i
        f.dentro(f.ret(-13, y, 23, 1) & (YY < 11), "cielo16", 0.88)
    for i, (x, fine) in enumerate(((-6, 18), (-9, 18), (-9, 18), (-9, 8))):       # il corsivo: anelli regolari sul rigo
        r = CORSIVO if i % 2 == 0 else tuple(q[7:] + q[:7] for q in CORSIVO)
        f.mappa(x, -11 + 5 * i, tuple(q[:fine - (3 if i == 0 else 0)] for q in r), {"#": P.PENNA})
    f.dentro(f.ret(-11, -13, 1, 24), "rosso", 0.95)
    c = Disegno(8.8, 7.8)
    c.su(c.pol([(-5.0, -3.0), (5.0, -3.0), (7.2, 0.6), (7.0, 5.6), (5.6, 6.8), (-5.6, 6.8), (-7.0, 5.6), (-7.2, 0.6)]), "cielo16", 0.62, 2.8, 0.6)
    c.dentro(c.pol([(-6.0, 1.2), (6.0, 1.2), (5.8, 5.0), (-5.8, 5.0)]), "penna", 0.05), c.dentro(c.lin(-5.2, -0.6, -5.4, 4.4, 1.2), "bianco", 1.0)
    c.canna(0, -5.2, 0, -2.4, 7.4, "argento", 0.1, 1.0), c.su(c.ell(0, -5.2, 3.7, 1.4), "argento", 0.85, 0), c.dentro(c.ell(0, -5.2, 2.5, 0.8), "penna", 0.0)
    p = Disegno(0, 0)
    p.canna(15.4, -14.4, 10.0, -1.8, 2.8, "rosso", 0.1, 1.0), p.canna(10.4, -2.6, 9.2, 0.4, 2.8, "oro", 0.2, 1.0), p.canna(9.4, 0.2, 8.4, 3.0, 2.8, "argento", 0.2, 1.0, w1=0.8)
    return [f, p, c]


CIFRA_2 = (".######.", "########", "##....##", "......##", ".....###", "...####.", "..###...", ".###....", "##......", "########", "########")
CIFRA_5 = ("########", "########", "##......", "##......", "#######.", "########", "......##", "......##", "##....##", "########", ".######.")


def ripetente():
    """Il due di ieri, barrato, e il cinque di oggi accanto."""
    o = Disegno(0, -0.8, 1, 0)
    o.su(o.ret(-14, -14.4, 28, 27), "carta", 0.96, 1.2)
    for q in range(-12, 14, 4):
        o.dentro(o.ret(q, -14, 0.9, 26.2) | o.ret(-13.6, q, 27, 0.9), "cielo16", 0.90)
    o.dentro(o.ret(-14, -14.4, 28, 1), "carta", 1.0)
    o.mappa(-11, -12, CIFRA_2, {"#": P.MATITA_BLU + 1})
    r = Disegno(0, 0)
    r.su(r.lin(-13.4, 0.4, -0.6, -13.0, 2.0), "rosso", 0.72, 0.8)
    o.mappa(3, -4, CIFRA_5, {"#": P.MATITA_ROSSA + 1})
    o.tinta(o.spez([(0.6, 9.6), (5, 8.8), (12.4, 9.4)], 1.4), P.MATITA_ROSSA + 1)
    return [o, r]


def _anello(o, rampa, r=7.4, w=2.0):
    m = o.ell(0, 0, r + w) & ~o.ell(0, 0, r - w)
    d = np.hypot(o.u, o.v) - r
    a = np.arctan2(o.v, o.u)
    luce = np.cos(a + math.radians(125)) * np.clip(d / w, -1, 1) * 0.55
    o.toni(m, rampa, np.clip(0.56 + luce - 0.10 * np.abs(d) / w, 0.02, 1))
    return m


def tre_scepka():
    """Tre anelli agganciati l'uno nell'altro."""
    c = ((0.0, -7.6, "oro"), (-6.8, 3.6, "argento"), (6.8, 3.6, "bronzo"))
    A, B, C = (Disegno(x, y) for x, y, _ in c)
    for o, (_, _, rampa) in zip((A, B, C), c):
        _anello(o, rampa, 7.6, 2.2)
    # ogni anello passa sopra il successivo in uno dei due incroci: A su B, B su C, C su A
    def sopra(o, x, y, rampa, dove):
        p = Disegno(x, y)
        _anello(p, rampa, 7.6, 2.2)
        p.togli(~dove)
        return p
    return [C, B, A, sopra(B, *c[1][:2], "argento", (XX < -4.4) & (YY < 0) & (YY > -8)), sopra(C, *c[2][:2], "bronzo", (XX > -3) & (XX < 4.0) & (YY > 3.4)),
            sopra(C, *c[2][:2], "bronzo", (XX > 0) & (XX < 5.6) & (YY > -7.4) & (YY < 2.4) & (np.hypot(XX, YY + 7.6) > 9))][:5]


def da_capo():
    """Dieci stanghette col gesso, e il mozzicone che ne resta."""
    s = Disegno(0, -4.6)
    for g in (0, 1):
        x0 = -13.6 + 14.4 * g
        for i in range(4):
            s.tinta(s.lin(x0 + 1.4 + 3.1 * i, -7.6 + (i % 2) * 0.8, x0 + 0.8 + 3.1 * i, 5.4 - (i % 3) * 0.5, 1.7), BIANCO)
        s.tinta(s.lin(x0 - 0.8, 3.0, x0 + 12.0, -4.6, 1.8), BIANCO)
    grana = s.m & (((np.floor(XX) * 7 + np.floor(YY) * 13) % 11) < 2)
    s.pix[grana] = P.FOTO + 10
    p = Disegno(0, 0)
    for x, y in ((-10, 9), (-8, 11), (-6, 9), (4, 13), (6, 11), (-3, 13), (8, 9), (-11, 7), (1, 14), (-1, 15), (9, 7), (-7, 13)):
        p.punto(x, y, P.FOTO + 14), p.punto(x + 1, y, P.FOTO + 11)
    c = Disegno(0.4, 9.4, 1, -16)
    c.canna(-6.4, 0, 5.4, 0, 6.2, "bianco", 0.0, 1.0), c.su(c.pol([(5.0, -3.1), (7.4, -1.6), (6.6, 0.4), (8.2, 1.6), (5.2, 3.1)]), "bianco", 0.92, 0)
    c.su(c.ell(-6.4, 0, 1.6, 3.1), "bianco", 0.70, 0)
    return [s, p, c]


# --- Ordini

def pronta_risposta():
    """Il dito in guanto che ha già premuto il tasto della radio."""
    o = Disegno(-3.4, 5.0)
    o.su(o.lin(-10.6, -6, -10.6, -19.0, 1.4), "argento", 0.75, 0), o.su(o.ell(-10.6, -19.0, 1.3), "rosso", 0.8, 0.8)      # l'antenna
    o.su(o.ret(-13.4, -7.0, 27.4, 17.0, 2.4), "acciaio", 0.46, 2.6, 0.55)
    o.su(o.ret(-11.4, -4.6, 12.0, 12.2, 1.4), "nero", 0.35, 0)
    for y in range(6):
        o.dentro(o.ret(-10.4, -3.6 + 2 * y, 10, 1.0), "acciaio", 0.85)
    o.su(o.ret(2.6, 2.4, 9.2, 5.0, 0.8), "ambra", 0.80, 0), o.dentro(o.lin(6.4, 6.6, 9.4, 3.4, 0.9), "nero", 0.1)
    o.su(o.ret(3.4, -8.4, 7.6, 2.6, 0.8), "argento", 0.55, 0.8)
    t = Disegno(3.9, -4.4)
    t.su(t.ret(-2.8, -1.4, 5.6, 2.8, 0.8), "rosso", 0.72, 1.0)
    g = Disegno(4.0, -5.4, 1, 28)
    g.su(g.pol([(-4.6, -17), (7.4, -17), (7.4, -26), (-4.6, -26)]), "cuoio", 0.55, 1.6)
    g.su(g.ret(-2.6, -17.0, 11.4, 9.6, 3.4), "pelle", 0.60, 3.4, 0.6)      # il pugno
    for x in (2.4, 5.4):
        g.dentro(g.lin(x, -10.6, x, -7.6, 1.0), "pelle", 0.05)
    g.canna(-0.6, -11, -0.6, 0.6, 4.4, "pelle", 0.10, 1.0), g.su(g.ell(-0.6, 0.4, 2.2, 2.0), "pelle", 0.72, 1.6, stacco=False)
    g.dentro(g.lin(-2.6, -5.0, 1.4, -5.0, 1.0), "pelle", 0.05), g.dentro(g.ret(-2.6, -17.2, 11.4, 1.2), "pelle", 0.0)
    g.togli((np.abs(XX) > 19) | (YY < -15.4))
    s = Disegno(-14.0, -13.0)                                            # l'antenna che trasmette
    for r in (4.4, 7.8):
        s.su(s.arco(0, 0, r, -20, 62, 1.6), "rosso", 0.70, 0)
    return [s, o, t, g]


def annullata():
    """L'ordine battuto a macchina, barrato da cima a fondo e firmato."""
    o = Disegno(0, 0, 1, 3)
    o.su(o.ret(-11.4, -14.6, 22.8, 29), "bianco", 0.95, 1.2)
    o.dentro(o.ret(-9, -12.4, 9, 2.0), "nero", 0.05), o.dentro(o.ret(4, -12.4, 5, 1), "nero", 0.6)
    for i in range(6):
        y = -8.0 + 2.6 * i
        for x, w in (((-9, 5), (-3, 7), (5, 4)), ((-9, 8), (0, 3), (4, 5)), ((-9, 3), (-5, 9), (5, 3)), ((-9, 7), (-1, 5), (5, 4)), ((-9, 4), (-4, 4), (1, 8)), ((-9, 6), (-2, 5)))[i]:
            o.dentro(o.ret(x, y, w, 1.0), "nero", 0.45)
    o.tinta(o.spez([(0.4, 11.6), (2.0, 9.0), (3.0, 12.0), (4.6, 9.4), (5.4, 11.8), (8.8, 10.6)], 1.1), P.MATITA_BLU)
    x = Disegno(0, -1.4)
    x.su(x.lin(-13.6, -11.4, 13.6, 10.6, 3.6), "rosso", 0.62, 1.4), x.su(x.lin(13.6, -11.4, -13.6, 10.6, 3.6), "rosso", 0.68, 1.4)
    return [o, x]


def attesa():
    """Il circuito d'attesa ripassato a matita, un giro dopo l'altro."""
    c = Disegno(0, 0, 1, -4)
    f = c.ret(-15.6, -12.6, 31.2, 25.2)
    _carta(c, f, 0.80)
    orlo = f & ~c.ret(-15.6, -12.6, 31.2, 1) & ~c.ret(-15.6, -12.6, 1, 25.2)
    c.tinta(orlo & (c.ell(-14, -11, 9, 6) | c.ell(14, 11, 9, 6)), P.T_BOSCO), c.tinta(orlo & (c.ell(-10, 13, 7, 4)), P.T_ACQUA)
    for q in (-5, 5):
        c.dentro(c.ret(q, -12.6, 0.9, 25) | c.ret(-15.6, q, 31, 0.9), "carta", 0.52)
    d = Disegno(0, 0, 1, -24)
    d.m |= c.m
    d.pix[:] = c.pix
    for x, y, r, tono in ((0.8, 1.0, 6.6, 2), (-0.6, -0.8, 6.0, 1), (0.0, 0.0, 6.4, 0)):
        q = np.hypot(np.maximum(np.abs(d.u - x) - 5.4, 0), d.v - y)
        d.tinta((np.abs(q - r) < (1.05 if tono == 0 else 0.6)) & d.m, P.MATITA_BLU + tono)
    d.tinta(d.pol([(-1.0, -9.4), (4.4, -6.4), (-1.0, -3.4)]), P.MATITA_BLU), d.tinta(d.pol([(1.0, 9.4), (-4.4, 6.4), (1.0, 3.4)]), P.MATITA_BLU)
    t = Disegno(0.4, 0.2)                                               # il punto su cui si aspetta
    t.su(t.pol([(0, -4.4), (4.4, 3.4), (-4.4, 3.4)]), "rosso", 0.66, 1.2), t.dentro(t.ell(0, 0.8, 1.2), "bianco", 1.0)
    return [d, t]


def luce_rossa():
    """La lampada rossa puntata dalla torre: non atterrare."""
    r = Disegno(0, 0)
    for i in range(12):
        a = math.radians(30 * i + 15)
        r.su(r.lin(13.2 * math.cos(a), 11.6 * math.sin(a), 19.0 * math.cos(a), 15.4 * math.sin(a), 2.0) & (np.abs(YY) < 15.6) & (np.abs(XX) < 19.6), "rosso", 0.70, 0)
    o = Disegno(0, 0)
    o.su(o.ell(0, 0, 13.0), "grigio", 0.42, 2.6, 0.55)
    for i in range(6):
        a = math.radians(60 * i)
        o.dentro(o.ell(11.4 * math.cos(a), 11.4 * math.sin(a), 0.9), "bianco", 0.8)
    q = np.hypot(o.u + 1, o.v + 1.2)
    lente = o.ell(0, 0, 9.6)
    o.tinta(o.ell(0, 0, 10.4), P.NERI), o.toni(lente, "rosso", 1.0 - 0.72 * np.clip(q / 10, 0, 1) ** 1.6, stacco=False)
    for s in (3.4, 6.6):
        o.dentro(lente & (np.abs(np.hypot(o.u, o.v) - s) < 0.5), "rosso", 0.30)   # gli anelli della lente
    o.dentro(o.ell(-1, -1.2, 2.8), "fiamma", 0.86), o.dentro(o.ell(-1, -1.2, 1.6), "bianco", 1.0)
    o.dentro(o.arco(0, 0, 8.0, 205, 250, 1.4), "bianco", 1.0)
    return [r, o]


# --- Mondo

def ogni_cielo():
    """Il barometro da parete: sole, nuvola, pioggia."""
    o = Disegno(0, 0.4)
    o.su(o.ret(-3, -17.4, 6, 5, 2), "oro", 0.62, 1.4)
    o.su(o.ell(0, 0, 14.4), "legno", 0.62, 3.0, 0.5)
    r = np.hypot(o.u, o.v)
    o.dentro(o.ell(0, 0, 14.0) & (r > 11.6) & (np.sin(np.arctan2(o.v, o.u) * 9 + r * 1.4) > 0.55), "legno", 0.40)
    o.su(o.ell(0, 0, 11.2), "oro", 0.60, 1.0), o.toni(o.ell(0, 0, 9.8), "bianco", 0.98 - 0.18 * np.clip((o.u + o.v + 8) / 16, 0, 1))
    for i in range(13):
        a = math.radians(180 + 15 * i)
        o.dentro(o.lin(8.2 * math.cos(a), 8.2 * math.sin(a), 9.4 * math.cos(a), 9.4 * math.sin(a), 0.8), "nero", 0.2)
    o.mappa(3, -5, ("#.#.#", ".ooo.", "#ooo#", ".ooo.", "#.#.#"), {"#": P.AMBRA + 5, "o": P.AMBRA + 6})
    o.mappa(-3, -8, (".##..", "#####", "#####"), {"#": P.FOTO + 9})
    o.mappa(-8, -4, (".##.", "####", "o.o.", ".o.o"), {"#": P.FOTO + 6, "o": P.MATITA_BLU + 1})
    a = math.radians(-52)
    o.su(o.pol([(8.0 * math.cos(a), 8.0 * math.sin(a)), (1.4 * math.cos(a + 1.57), 1.4 * math.sin(a + 1.57)), (-5.0 * math.cos(a), -5.0 * math.sin(a)), (1.4 * math.cos(a - 1.57), 1.4 * math.sin(a - 1.57))]), "nero", 0.35, 0)
    o.su(o.ell(0, 0, 2.0), "oro", 0.72, 1.2), o.dentro(o.ret(-3.6, 5.4, 7.4, 1.0), "nero", 0.6)
    return [o]


AEREI_7 = (("...#...", "...#...", "..###..", ".#####.", "###.###", "...#...", "..###.."), ("...#...", "..###..", "..###..", "#######", "#..#..#", "...#...", "..###.."),
           ("...#...", "...#...", "#######", "#######", "...#...", "...#...", ".#####."), ("..#.#..", "...#...", "..###..", ".#####.", "#######", "..#.#..", "..#.#.."),
           ("...#...", "..###..", "..###..", ".#####.", "#######", "##.#.##", "..#.#.."), ("...#...", "#..#..#", "#######", ".#####.", "...#...", "...#...", "..###.."),
           (".#.#.#.", "..###..", ".##.##.", "##...##", ".##.##.", "..###..", "...#..."), ("...#...", "..###..", "#######", ".#.#.#.", "...#...", "...#...", ".#####."),
           ("...#...", "...#...", ".#.#.#.", "..###..", ".#####.", "##.#.##", "..###.."))


def occhio_allenato():
    """Il cartello del riconoscimento: nove sagome, una segnata."""
    o = Disegno()
    o.su(o.ret(-13, -13, 27, 27), "carta", 0.90, 1.0)
    for i, s in enumerate(AEREI_7):
        x, y = -11 + 8 * (i % 3), -11 + 8 * (i // 3)
        o.mappa(x, y, s, {"#": P.NERI + 1})
    for q in (-4, 4):
        o.dentro(o.ret(q, -12, 1, 25) | o.ret(-12, q, 25, 1), "carta", 0.50)
    r = Disegno(0.5, 0.5)
    r.su(r.ell(0, 0, 6.8) & ~r.ell(0, 0, 5.1), "rosso", 0.70, 0.8)
    for x in (-12.4, 11.4):
        o.su(o.ell(x + 1, -12, 1.2), "ambra", 0.9, 0)
    return [o, r]


def nella_nebbia():
    """Le luci della pista che si sciolgono nel lattiginoso."""
    dentro = np.hypot(XX, YY) < 15.6
    scacchi = (np.indices((N, N)).sum(0) % 2) == 0
    o = Disegno()
    o.toni(dentro, "foto", np.clip(0.30 + 0.34 * np.clip((YY + 15) / 30, 0, 1) + 0.05 * np.sin(YY * 0.9 + 1.6 * np.sin(XX * 0.22)), 0, 1))
    pista = dentro & o.pol([(-0.6, -8), (0.6, -8), (11.0, 16), (-11.0, 16)])
    o.dentro(pista, "foto", 0.24), o.dentro(pista & (YY < -1), "foto", 0.32)
    for y, h, w in ((-3, 1, 1), (1, 2, 1), (6, 3, 2), (12, 4, 2)):
        o.dentro(o.ret(-w / 2, y, w, h) & dentro, "foto", 0.86)
    for y0, t, h in ((-7.6, 0.62, 1.6), (-1.2, 0.60, 1.0), (4.6, 0.70, 1.2), (10.4, 0.76, 1.3)):         # i banchi, davanti alla pista
        o.dentro(dentro & (np.abs(YY - y0 - 1.2 * np.sin(XX * 0.26 + y0)) < h), "foto", t)
    for y, w, r in ((-6.0, 1.9, 0.6), (-3.0, 3.6, 0.9), (1.6, 6.0, 1.3), (8.4, 9.6, 1.9)):
        for s in (-1, 1):
            x = s * w
            q = np.hypot(XX - x, YY - y)
            o.dentro(dentro & (q < r * 2.5) & scacchi, "ambra", 0.52), o.dentro(dentro & (q < r * 1.9), "ambra", 0.52)
            o.dentro(dentro & (q < r * 1.35), "ambra", 0.86), o.dentro(q < max(0.72, r * 0.72), "bianco", 1.0)
    o.su(dentro & ~nd.binary_erosion(dentro, CROCE), "foto", 0.30, 0, stacco=False)
    return [o]


def dal_buio():
    """Il Sole che spunta dal bordo dell'ala, e la notte dietro."""
    dentro = np.hypot(XX, YY) < 15.6
    o = Disegno()
    d = np.hypot(XX + 3.4, (YY - 2.0) * 1.15)
    o.toni(dentro, "cielo16", np.clip(0.86 - d / 26, 0, 1))
    for lim, r, t in ((12.6, "matita_r", 1.0), (10.2, "fiamma", 0.52), (8.0, "fiamma", 0.72), (6.6, "fiamma", 0.90)):
        o.dentro(dentro & (d - 0.8 * ((np.floor(XX) + np.floor(YY)) % 2) < lim), r, t)
    o.dentro(o.ell(-3.4, 2.0, 5.2), "fiamma", 1.0), o.dentro(o.ell(-3.4, 2.0, 3.6), "bianco", 1.0)
    for x, y in ((9, -10), (12, -5), (5, -14), (-10, -11)):
        o.punto(x, y, BIANCO)
    a = Disegno()
    ala = a.pol([(-24, 9.0), (-9.6, 4.4), (12.4, -4.6), (17.0, -4.4), (17.0, -0.6), (8, 24), (-24, 24)]) & dentro
    a.su(ala, "nero", 0.10, 0)
    a.dentro(a.lin(-24, 9.4, -9.6, 4.8, 1.4) | a.lin(-9.6, 4.8, 3, -0.4, 1.6), "fiamma", 0.95), a.dentro(a.lin(3, -0.4, 12.4, -4.2, 1.2), "fiamma", 0.50)      # il filo di luce
    for p in (((-9.0, 5.6), (-1.0, 14.6)), ((-1.0, 2.4), (8.6, 8.4)), ((-1.0, 14.6), (8.6, 8.4)), ((6.6, -1.0), (12.4, 3.0))):
        a.dentro(a.lin(*p[0], *p[1], 1.0), "nero", 0.85)
    a.dentro(a.pol([(-8.4, 6.6), (-1.4, 3.4), (6.6, 8.6), (-0.8, 13.0)]), "nero", 0.42)
    return [o, a]


def luna_rossa():
    """La Luna piena nell'ombra della Terra, color del rame."""
    s = Disegno()
    for x, y in ((-15, -5), (14, -7), (-8, -15), (12, 11), (-13, 9), (8, -14)):
        s.punto(x, y, BIANCO)
    for x, y in ((15, 3), (-15, 3), (3, -16), (-3, 15)):
        s.punto(x, y, P.FOTO + 9)
    o = Disegno()
    r = np.hypot(o.u, o.v)
    m = o.ell(0, 0, 12.8)
    o.toni(m, "rame", np.clip(0.98 - 0.048 * np.hypot(o.u + 6.4, o.v + 6.6), 0.04, 1))
    for x, y, q, k in ((-4.4, -3.6, 4.0, 3.2), (3.6, -5.4, 3.0, 2.2), (-1.6, 4.4, 5.0, 3.0), (6.0, 2.4, 2.6, 3.4), (-8.0, 2.6, 2.0, 2.6)):       # i mari
        z = m & o.ell(x, y, q, k)
        o.dentro(z, "rame", 0.42 if x + y < 0 else 0.16)
    for x, y in ((1, 8), (-7, -7), (7, -2), (3, 0), (-4, 9)):
        o.dentro(o.ell(x, y, 1.3), "rame", 0.95), o.dentro(o.ell(x + 0.4, y + 0.4, 0.7), "rame", 0.40)
    o.dentro(m & (r > 11.4) & (o.u + o.v < -10), "fiamma", 0.86), o.dentro(m & (r > 10.2) & (r <= 11.4) & (o.u + o.v < -11), "rame", 1.0)
    return [s, o]


def _caccia(o, x, y, k, giro, rampa="argento", chiaro=0.90, scuro=0.50):
    """Un caccia di taglia grossa visto dall'alto: ala a freccia, due derive, due motori. Non è nessuno in particolare."""
    a = math.radians(giro)
    q = lambda pt: [(x + (px * math.cos(a) - py * math.sin(a)) * k, y + (px * math.sin(a) + py * math.cos(a)) * k) for px, py in pt]      # noqa: E731
    luce = -0.55 * math.cos(a) - 0.83 * math.sin(a) > 0
    for s, t in ((-1, scuro if luce else chiaro), (1, chiaro if luce else scuro)):
        o.toni(o.pol(q([(0, -44), (s * 4, -30), (s * 6, -14), (s * 32, 10), (s * 32, 17), (s * 9, 16), (s * 9, 22), (s * 18, 30), (s * 18, 35), (s * 7, 33), (s * 6, 36), (0, 36)])), rampa, t, stacco=False)
        o.toni(o.lin(*q([(s * 9, 12)])[0], *q([(s * 11, 30)])[0], 1.2), rampa, 0.05, stacco=False)
    o.toni(o.lin(*q([(0, -28)])[0], *q([(0, -17)])[0], 1.7), "cielo16", 0.15, stacco=False)
    o.toni(o.lin(*q([(-4, 35)])[0], *q([(4, 35)])[0], 1.2), "nero", 0.1, stacco=False)


def in_ala():
    """Un'ombra e un caccia di guardia, per un minuto fianco a fianco."""
    a, b = Disegno(), Disegno()
    _caccia(a, 6.0, -3.6, 0.27, 0)
    _prizrak(b, -6.0, 4.6, 0.25, 0, "grigio", 0.66, 0.16)
    s = Disegno()
    for x, y in ((-12, -8), (-6, -12), (13, 10), (7, 13), (-14, -3), (-2, -14)):
        s.punto(x, y, BIANCO if x % 2 else P.FOTO + 9)
    return [s, a, b]


def un_saluto():
    """Da dietro, mentre dondola le ali: due archi con la freccia da tutte e due le parti."""
    arco = ["........#########........", ".....###############.....", "#...####.........####...#", "#..##...............##..#", "#.##.................##.#", "###...................###", "#####...............#####"]
    f = Disegno()
    f.mappa(-12, -17, arco, {"#": BIANCO}), f.mappa(-12, 11, arco[::-1], {"#": BIANCO})
    o = Disegno(0, 0.5, 1.03, -20)
    for x in (-1, 1):
        o.su(o.pol([(x * 3, -0.8), (x * 14.5, -0.4), (x * 14.5, 1.6), (x * 3, 3.0)]), "argento", 0.95 if x < 0 else 0.66, 0)
        o.su(o.pol([(x * 2.4, -1.4), (x * 4.4, -9.6), (x * 6.4, -9.6), (x * 4.8, -0.8)]), "argento", 0.85 if x < 0 else 0.55, 0)
    o.su(o.ret(-6, -2.4, 12, 6.0, 2.6), "argento", 0.55, 2.0)
    for x in (-2.9, 2.9):
        o.su(o.ell(x, 0.8, 2.5), "nero", 0.3, 0), o.dentro(o.ell(x, 0.8, 1.7), "fiamma", 0.75), o.dentro(o.ell(x, 0.8, 0.8), "fiamma", 1.0)
    o.dentro(o.ret(-15, -0.6, 2.0, 2.4), "rosso", 1.0), o.dentro(o.ret(13, -0.6, 2.0, 2.4), "fosforo", 0.95)
    return [f, o]


# --- Reparto

def tutti_gli_ordini():
    """La pila degli ordini eseguiti, col timbro del comando."""
    o = Disegno(0, 1, 1, 0)
    for i in range(6):
        d = ((-0.8, 0.6, -0.4, 1.0, -1.0, 0.2)[i])
        o.su(o.pol([(-12.6 + d, 11.6 - 2 * i), (0.6 + d, 14.6 - 2 * i), (13.0 + d, 10.2 - 2 * i), (13.0 + d, 11.8 - 2 * i), (0.6 + d, 16.2 - 2 * i), (-12.6 + d, 13.2 - 2 * i)]), "carta", (0.40, 0.72, 0.50, 0.85, 0.45, 0.75)[i], 0)
    f = Disegno(0, -2.4, 1, 0)
    f.su(f.pol([(-12.6, 4.4), (-0.4, -11.6), (13.0, -4.6), (1.0, 11.4)]), "carta", 0.94, 1.2)
    v = Disegno(0, -2.4, 1, 0)
    v.m |= f.m
    v.pix[:] = f.pix
    for i in range(4):
        x0, y0 = -8.4 + 2.6 * i, 3.6 - 3.4 * i
        v.dentro(v.lin(x0 + 1.0, y0 + 0.8, x0 + 6.0 - (i % 2) * 1.6, y0 + 3.4 - (i % 2) * 0.8, 0.9), "nero", 0.4)
    t = Disegno(4.6, -4.2)
    anello = np.hypot(t.u, t.v * 1.12)
    v.tinta(v.m & (np.abs(anello - 5.6) < 0.8), P.PENNA + 1), v.tinta(v.m & (np.abs(anello - 3.4) < 0.45), P.PENNA + 2)
    v.tinta(v.m & (_scoppio(t, 0, 0, 2.6, 5, 0.5)), P.PENNA)
    return [o, v]


CASCO = ("....CCCCC....", "..CCCLLLCCC..", ".CCLLLCCCCCc.", ".CLLCCCCCCCc.", "CCLCCCvvvvvvv", "CCCCCvVVLLVVv", "CCCCCvVLLVVVv", "CCCCCvVVVVVv.", "CCooCcvvvvvm.", "CoOOocmMMMmmm", "CoOOocmMmmMmm", ".CoocccmmmmM.",
         ".ccccc..mmm..", "..ccc....tm..", ".........tt..")


def contro_i_migliori():
    """Due caschi faccia a faccia."""
    a, b = Disegno(), Disegno()
    pezzi = {"m": P.NERI + 1, "M": P.NERI + 4, "t": P.NERI + 3, "o": P.NERI + 2}
    a.mappa(-14, -5, CASCO, {**pezzi, "C": P.FOTO + 13, "L": BIANCO, "c": P.FOTO + 9, "v": P.AMBRA + 1, "V": P.AMBRA + 4, "O": SM_ROSSO + 3})
    b.mappa(1, -5, tuple(r[::-1] for r in CASCO), {**pezzi, "C": SM_VERDE + 2, "L": SM_VERDE + 4, "c": SM_VERDE, "v": P.CIELO + 1, "V": P.CIELO + 7, "O": P.AMBRA + 5})
    for x, y in ((-6, 1), (-7, 1), (-6, 0)):
        a.punto(x, y, P.AMBRA + 7)
    for x, y in ((6, 1), (7, 1), (6, 0)):
        b.punto(x, y, P.CIELO + 14)
    s = Disegno(-0.6, -9.0)
    s.su(s.pol([(-0.4, -5.6), (3.4, -5.6), (1.4, -1.6), (4.0, -1.6), (-1.6, 5.6), (0.0, 0.6), (-2.8, 0.6)]), "ambra", 0.98, 0)
    return [a, b, s]


def quattro_gradini():
    """La scala di legno coi suoi quattro pioli; l'ultimo è d'oro."""
    o = Disegno()
    for x in (-1, 1):
        o.canna(x * 7.4, 15.6, x * 5.4, -15.6, 3.4, "legno", 0.15, 1.0)
    for i in range(4):
        y, w = 9.5 - 7.0 * i, 7.0 - 0.45 * i
        r = "oro" if i == 3 else "avana"
        o.canna(-w - 1.6, y, w + 1.6, y, 3.0, r, 0.10, 1.0)
        for x in (-1, 1):
            o.dentro(o.ell(x * (w + 0.4), y, 0.8), "nero", 0.1)
    return [o]


def cinque_di_fila():
    """Cinque stelle cucite su un nastro."""
    c = Disegno()
    for s in (-1, 1):
        c.su(c.pol([(s * 12, -1), (s * 19.6, -1), (s * 16.6, 4.4), (s * 19.6, 10), (s * 12, 10)]), "blu", 0.25, 1.2)
        c.dentro(c.pol([(s * 12, 5.6), (s * 16, 5.6), (s * 12, 9.8)]), "blu", 0.0)
    o = Disegno()
    m = o.ret(-16, -6, 32, 12)
    o.toni(m, "blu", np.clip(0.60 + 0.22 * np.cos((o.u + 9) * 0.22), 0, 1))
    o.dentro(o.ret(-16, -5, 32, 1) | o.ret(-16, 4, 32, 1), "oro", 0.70), o.dentro(o.ret(-16, -6, 32, 1), "blu", 1.0), o.dentro(o.ret(-16, 5, 32, 1), "blu", 0.0)
    for i in range(5):
        o.mappa(-14 + 6 * i, -3, ("..#..", "..#..", "#####", ".ooo.", ".o.o.", "o...o"), {"#": SP_ORO_CHIARO, "o": SP_ORO_MEDIO})
    return [c, o]


SP_ORO_CHIARO, SP_ORO_MEDIO = ORO + 6, ORO + 4


def carta_bianca():
    """Il foglio vuoto, e la matita già pronta."""
    f = Disegno(-1.6, -0.6, 1, -8)
    f.su(f.pol([(-9.6, -13), (6.0, -13), (11.0, -8), (11.0, 13), (-9.6, 13)]), "bianco", 1.0, 1.2)
    f.toni(f.ret(-9, -12, 19.4, 24.4) & f.pol([(-9.6, -13), (6.0, -13), (11.0, -8), (11.0, 13), (-9.6, 13)]), "bianco", 1.0 - 0.26 * np.clip((f.u + f.v + 6) / 26, 0, 1), stacco=False)
    f.su(f.pol([(6.0, -13), (11.0, -8), (6.0, -8)]), "bianco", 0.30, 0)
    m = _matita(Disegno(), 13.6, -7.0, -3.6, 11.4, 5.0, "ambra", (0.30, 1.0))
    return [f, m]


def ordini_volanti():
    """La telescrivente, col foglio che esce ancora caldo."""
    f = Disegno(0, -8.0)
    f.su(f.ret(-7.6, -9.0, 15.2, 14), "carta", 0.95, 1.0)
    for i, w in enumerate((11, 8, 11, 6)):
        f.dentro(f.ret(-5.6, -6.6 + 2.6 * i, w, 1.0), "nero", 0.35)
    o = Disegno(0, 5.0)
    o.canna(-13.4, -6.6, 13.4, -6.6, 5.0, "nero", 0.0, 1.0)              # il rullo
    o.su(o.ell(-14.0, -6.6, 1.8, 3.0), "argento", 0.66, 1.0), o.su(o.ell(14.0, -6.6, 1.8, 3.0), "argento", 0.45, 1.0)
    o.su(o.pol([(-11.6, -5.4), (11.6, -5.4), (14.2, 8.4), (-14.2, 8.4)]), "acciaio", 0.62, 2.2, 0.55)
    o.dentro(o.ret(-9.6, -3.4, 19.2, 1.4), "nero", 0.0)
    for r, (y, x0, n) in enumerate(((-0.4, -9.6, 7), (2.4, -10.6, 7), (5.2, -9.6, 7))):
        for i in range(n):
            x = x0 + 3.1 * i
            o.dentro(o.ret(x, y, 2.2, 2.0), "nero", 0.15), o.dentro(o.ret(x, y, 2.2, 1.0), "bianco", 0.92)
    o.dentro(o.ret(8.2, 5.2, 2.4, 1.2), "rosso", 0.9)
    return [f, o]


def porta_aperta():
    """Una porta lasciata socchiusa, e la luce oltre la soglia."""
    o = Disegno(0, 0)
    o.su(o.ret(-10.6, -14.6, 21.2, 27.6, 0.8), "legno", 0.42, 1.8)
    vano = o.ret(-8, -12, 16, 25)
    o.toni(vano, "ambra", np.clip(1.05 - 0.040 * np.hypot(o.u - 6, (o.v - 2) * 0.8), 0, 1))
    o.dentro(o.pol([(4.0, -12), (8.0, -12), (8.0, 13), (4.0, 13)]), "fiamma", 1.0)
    p = Disegno(0, 0)
    anta = p.pol([(-8.2, -12), (3.4, -9.6), (3.4, 15.2), (-8.2, 13)])
    p.su(anta, "legno", 0.60, 1.4)
    for y0, y1 in ((-8.4, -0.6), (2.4, 11.0)):                           # i pannelli
        q = p.pol([(-6.0, y0), (1.4, y0 + 1.4), (1.4, y1 + 1.2), (-6.0, y1)])
        p.dentro(q, "legno", 0.30), p.dentro(q & ~nd.shift(q.astype(float), (1, 1), order=0).astype(bool), "legno", 0.08), p.dentro(q & ~nd.shift(q.astype(float), (-1, -1), order=0).astype(bool), "legno", 0.85)
    p.dentro(p.lin(3.0, -9.6, 3.0, 15, 0.9), "ambra", 1.0), p.su(p.ell(1.2, 2.2, 1.3), "oro", 0.85, 0.8)
    l = Disegno()
    l.su(l.pol([(3.6, 13), (8.2, 13), (13.6, 17.0), (3.0, 17.0)]) & (np.hypot(XX, YY) < 18.6), "ambra", 0.92, 0)
    return [l, o, p]


# ---------------------------------------------------------------- il catalogo: docs/17 §4.3, nello stesso ordine

SERIE, SINGOLO = (1, 2, 3), (0,)
SPILLE = [  # (chiave, nome, categoria, gradi, nascosto, soggetto)
    ("antenne_mute", "Antenne mute", "ombra", SERIE, False, antenne_mute),
    ("sotto_il_crinale", "Sotto il crinale", "ombra", SERIE, False, sotto_il_crinale),
    ("mai_in_traccia", "Mai in traccia", "ombra", SERIE, False, mai_in_traccia),
    ("a_un_passo", "A un passo", "ombra", SERIE, False, a_un_passo),
    ("porte_chiuse", "Porte chiuse", "ombra", SERIE, False, porte_chiuse),
    ("mai_stato_qui", "Mai stato qui", "ombra", SINGOLO, False, mai_stato_qui),
    ("perduto_di_vista", "Perduto di vista", "ombra", SINGOLO, False, perduto_di_vista),
    ("sotto_la_cupola", "Sotto la cupola", "ombra", SINGOLO, False, sotto_la_cupola),
    ("cielo_pulito", "Cielo pulito", "ombra", SINGOLO, False, cielo_pulito),
    ("traccia_ignota", "Traccia ignota", "ombra", SINGOLO, True, traccia_ignota),
    ("altra_eco", "Sotto un'altra eco", "ombra", SINGOLO, True, altra_eco),
    ("nessuno_chiede", "Nessuno chiede", "negabilità", SERIE, False, nessuno_chiede),
    ("mani_pulite", "Mani pulite", "negabilità", SERIE, False, mani_pulite),
    ("dito_fuori", "Dito fuori dal grilletto", "negabilità", SERIE, False, dito_fuori),
    ("prima_pagina", "Niente in prima pagina", "negabilità", SINGOLO, False, niente_in_prima_pagina),
    ("nessuna_spiegazione", "Nessuna spiegazione", "negabilità", SINGOLO, False, nessuna_spiegazione),
    ("nessuno_alla_porta", "Nessuno alla porta", "negabilità", SINGOLO, False, nessuno_alla_porta),
    ("settimana_tranquilla", "Settimana tranquilla", "negabilità", SINGOLO, False, settimana_tranquilla),
    ("senza_pubblico", "Senza pubblico", "negabilità", SINGOLO, True, senza_pubblico),
    ("interprete", "L'interprete", "ricognizione", SERIE, False, interprete),
    ("gomma_e_aria", "Gomma e aria", "ricognizione", SERIE, False, gomma_e_aria),
    ("detto_in_volo", "Detto in volo", "ricognizione", SERIE, False, detto_in_volo),
    ("strisce_buone", "Strisce buone", "ricognizione", SERIE, False, strisce_buone),
    ("orecchio_fino", "Orecchio fino", "ricognizione", SERIE, False, orecchio_fino),
    ("primo_piano", "Primo piano", "ricognizione", SERIE, False, primo_piano),
    ("cinque_su_cinque", "Cinque su cinque", "ricognizione", SINGOLO, False, cinque_su_cinque),
    ("fascicolo_smentito", "Fascicolo smentito", "ricognizione", SINGOLO, False, fascicolo_smentito),
    ("valore_pieno", "Valore pieno", "ricognizione", SINGOLO, False, valore_pieno),
    ("non_e_lui", "Non è lui", "ricognizione", SINGOLO, False, non_e_lui),
    ("ultimo_fotogramma", "L'ultimo fotogramma", "ricognizione", SINGOLO, True, ultimo_fotogramma),
    ("da_lontano", "Da lontano", "ricognizione", SINGOLO, True, da_lontano),
    ("passo_lieve", "Passo lieve", "volo", SERIE, False, passo_lieve),
    ("raso_terra", "Raso terra", "volo", SERIE, False, raso_terra),
    ("mano_ferma", "Mano ferma", "volo", SERIE, False, mano_ferma),
    ("filo_del_suolo", "Il filo del suolo", "volo", SERIE, False, filo_del_suolo),
    ("sul_numero", "Sul numero", "volo", SINGOLO, False, sul_numero),
    ("un_motore", "Zoppo ma a casa", "volo", SINGOLO, False, un_motore),
    ("aliante", "Aliante", "volo", SINGOLO, False, aliante),
    ("buonasera_torre", "Buonasera, torre", "volo", SINGOLO, True, buonasera_torre),
    ("sette_g", "Sette", "volo", SINGOLO, True, sette_g),
    ("sulla_pancia", "Sulla pancia", "volo", SINGOLO, True, sulla_pancia),
    ("al_minuto", "Al minuto", "rotta", SERIE, False, al_minuto),
    ("il_fix", "Il punto giusto", "rotta", SERIE, False, il_fix),
    ("carta_consumata", "Carta consumata", "rotta", SERIE, False, carta_consumata),
    ("sull_attimo", "Sull'attimo", "rotta", SINGOLO, False, sull_attimo),
    ("stima_cieca", "Stima cieca", "rotta", SINGOLO, False, stima_cieca),
    ("dentro_le_righe", "Dentro le righe", "rotta", SINGOLO, False, dentro_le_righe),
    ("spaccato", "Spaccato", "rotta", SINGOLO, True, spaccato),
    ("uno_basta", "Uno basta", "armi", SERIE, False, uno_basta),
    ("tutto_a_casa", "Tutto a casa", "armi", SERIE, False, tutto_a_casa),
    ("nel_punto", "Nel punto", "armi", SERIE, False, nel_punto),
    ("ogni_chiave", "Ogni chiave", "armi", SERIE, False, ogni_chiave),
    ("fumo_e_stelle", "Fumo e stelle", "armi", SERIE, False, fumo_e_stelle),
    ("due_con_uno", "Due con uno", "armi", SINGOLO, False, due_con_uno),
    ("raffica_corta", "Raffica corta", "armi", SINGOLO, False, raffica_corta),
    ("lampo", "Un lampo di laser", "armi", SINGOLO, False, lampo),
    ("rumore_bianco", "Rumore bianco", "armi", SINGOLO, False, rumore_bianco),
    ("sordina", "Sordina", "armi", SINGOLO, True, sordina),
    ("di_nuovo_a_casa", "Di nuovo a casa", "casa", SERIE, False, di_nuovo_a_casa),
    ("aggancio_pulito", "Aggancio pulito", "casa", SERIE, False, aggancio_pulito),
    ("pieno_in_volo", "Il pieno in volo", "casa", SERIE, False, pieno_in_volo),
    ("come_nuovo", "Come nuovo", "casa", SERIE, False, come_nuovo),
    ("te_del_ritorno", "Il tè del ritorno", "casa", SINGOLO, False, te_del_ritorno),
    ("al_primo_colpo", "Al primo colpo", "casa", SINGOLO, False, al_primo_colpo),
    ("muto_al_tubo", "Muto al tubo", "casa", SINGOLO, False, muto_al_tubo),
    ("pista_non_sua", "Ospiti", "casa", SINGOLO, False, pista_non_sua),
    ("gocce", "Gocce", "casa", SINGOLO, True, gocce),
    ("a_piedi", "A piedi", "casa", SINGOLO, True, a_piedi),
    ("gomma_a_terra", "Gomma a terra", "casa", SINGOLO, True, gomma_a_terra),
    ("lavagna", "Alla lavagna", "addestramento", SERIE, False, circuito_alla_lavagna),
    ("cinque_in_pagella", "Cinque in pagella", "addestramento", SERIE, False, cinque_in_pagella),
    ("ore_di_scuola", "Ore di scuola", "addestramento", SERIE, False, ore_di_scuola),
    ("senza_sbavature", "Senza sbavature", "addestramento", SINGOLO, False, senza_sbavature),
    ("ripetente", "Ripetente", "addestramento", SINGOLO, False, ripetente),
    ("tre_scepka", "Tutte le Scepka", "addestramento", SINGOLO, False, tre_scepka),
    ("da_capo", "Da capo", "addestramento", SINGOLO, True, da_capo),
    ("ricevuto_eseguo", "Ricevuto, eseguo", "ordini", SERIE, False, ricevuto_eseguo),
    ("pronta_risposta", "Pronta risposta", "ordini", SERIE, False, pronta_risposta),
    ("annullata", "Annullata", "ordini", SINGOLO, False, annullata),
    ("attesa", "Aspettare", "ordini", SINGOLO, False, attesa),
    ("voce_sbagliata", "La voce sbagliata", "ordini", SINGOLO, True, la_voce_sbagliata),
    ("luce_rossa", "Luce rossa", "ordini", SINGOLO, True, luce_rossa),
    ("luna_nuova", "Luna nuova", "mondo", SERIE, False, luna_nuova),
    ("ogni_cielo", "Ogni cielo", "mondo", SERIE, False, ogni_cielo),
    ("occhio_allenato", "Occhio allenato", "mondo", SERIE, False, occhio_allenato),
    ("fra_i_temporali", "Fra i temporali", "mondo", SINGOLO, False, fra_i_temporali),
    ("nella_nebbia", "Nella nebbia", "mondo", SINGOLO, False, nella_nebbia),
    ("dal_buio", "Dal buio al giorno", "mondo", SINGOLO, False, dal_buio),
    ("luna_rossa", "Luna rossa", "mondo", SINGOLO, True, luna_rossa),
    ("in_ala", "In ala", "mondo", SINGOLO, True, in_ala),
    ("un_saluto", "Un saluto", "mondo", SINGOLO, True, un_saluto),
    ("ore_di_volo", "Ore di volo", "reparto", SERIE, False, ore_di_volo),
    ("libretto_pieno", "Libretto pieno", "reparto", SERIE, False, libretto_pieno),
    ("tutti_gli_ordini", "Tutti gli ordini", "reparto", SERIE, False, tutti_gli_ordini),
    ("contro_i_migliori", "Contro i migliori", "reparto", SERIE, False, contro_i_migliori),
    ("quattro_gradini", "Quattro gradini", "reparto", SINGOLO, False, quattro_gradini),
    ("cinque_di_fila", "Cinque di fila", "reparto", SINGOLO, False, cinque_di_fila),
    ("carta_bianca", "Carta bianca", "reparto", SINGOLO, False, carta_bianca),
    ("ordini_volanti", "Ordini volanti", "reparto", SINGOLO, False, ordini_volanti),
    ("porta_aperta", "Porta aperta", "reparto", SINGOLO, True, porta_aperta),
]


VOCI = {v[0]: v for v in SPILLE}


def icona(chiave, grado=None):
    """La spilla di un obiettivo; senza grado, l'oro di una serie o il pezzo unico di un singolo."""
    _, _, cat, gradi, _, soggetto = VOCI[chiave]
    return monta(cat, gradi[-1] if grado is None else grado, soggetto())


def a_matita(pix, fatto=0.0, tono=13):
    """Non ancora ottenuto: la spilla è un disegno a matita sul foglio. `fatto` (0–1) ne colora la parte bassa, a righe intere."""
    pal = np.array(P.costruisci_carta(), float)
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
