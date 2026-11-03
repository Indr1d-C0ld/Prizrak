"""Tela indicizzata a 8 bit e primitive di disegno in stile d'epoca.

Tutto lavora su indici di palette, mai su RGB: la conversione avviene solo al salvataggio.
"""
import numpy as np
from PIL import Image

LARGHEZZA, ALTEZZA = 640, 480

# Matrice di Bayer 4x4, soglie in sedicesimi (dossier 10 §2.3)
BAYER4 = np.array([[0, 8, 2, 10],
                   [12, 4, 14, 6],
                   [3, 11, 1, 9],
                   [15, 7, 13, 5]], dtype=np.int32)


class Tela:
    def __init__(self, larghezza=LARGHEZZA, altezza=ALTEZZA, sfondo=0):
        self.l = larghezza
        self.a = altezza
        self.pix = np.full((altezza, larghezza), sfondo, dtype=np.uint8)
        self.clip = (0, 0, larghezza, altezza)

    # --- ritaglio ---
    def ritaglia(self, x0, y0, x1, y1):
        self.clip = (max(0, x0), max(0, y0), min(self.l, x1), min(self.a, y1))

    def senza_ritaglio(self):
        self.clip = (0, 0, self.l, self.a)

    # --- pixel e linee ---
    def punto(self, x, y, c):
        x0, y0, x1, y1 = self.clip
        if x0 <= x < x1 and y0 <= y < y1:
            self.pix[y, x] = c

    def linea(self, xa, ya, xb, yb, c):
        """Bresenham intero: niente antialias."""
        xa, ya, xb, yb = int(round(xa)), int(round(ya)), int(round(xb)), int(round(yb))
        dx, dy = abs(xb - xa), -abs(yb - ya)
        sx = 1 if xa < xb else -1
        sy = 1 if ya < yb else -1
        err = dx + dy
        while True:
            self.punto(xa, ya, c)
            if xa == xb and ya == yb:
                break
            e2 = 2 * err
            if e2 >= dy:
                err += dy
                xa += sx
            if e2 <= dx:
                err += dx
                ya += sy

    def spezzata(self, punti, c):
        for (xa, ya), (xb, yb) in zip(punti, punti[1:]):
            self.linea(xa, ya, xb, yb, c)

    def tratteggio(self, xa, ya, xb, yb, c, pieno=3, vuoto=2):
        n = max(abs(xb - xa), abs(yb - ya))
        for i in range(int(n) + 1):
            if i % (pieno + vuoto) < pieno:
                t = i / n if n else 0
                self.punto(int(round(xa + (xb - xa) * t)), int(round(ya + (yb - ya) * t)), c)

    # --- rettangoli ---
    def riempi(self, x, y, l, a, c):
        x0, y0, x1, y1 = self.clip
        xa, ya, xb, yb = max(x, x0), max(y, y0), min(x + l, x1), min(y + a, y1)
        if xa < xb and ya < yb:
            self.pix[ya:yb, xa:xb] = c

    def cornice(self, x, y, l, a, c):
        self.linea(x, y, x + l - 1, y, c)
        self.linea(x, y + a - 1, x + l - 1, y + a - 1, c)
        self.linea(x, y, x, y + a - 1, c)
        self.linea(x + l - 1, y, x + l - 1, y + a - 1, c)

    def smusso(self, x, y, l, a, chiaro, scuro, fondo=None, spessore=1):
        """Pannello in rilievo, luce dall'alto a sinistra."""
        if fondo is not None:
            self.riempi(x, y, l, a, fondo)
        for s in range(spessore):
            self.linea(x + s, y + s, x + l - 1 - s, y + s, chiaro)
            self.linea(x + s, y + s, x + s, y + a - 1 - s, chiaro)
            self.linea(x + s, y + a - 1 - s, x + l - 1 - s, y + a - 1 - s, scuro)
            self.linea(x + l - 1 - s, y + s, x + l - 1 - s, y + a - 1 - s, scuro)

    def vite(self, x, y, chiaro, scuro, taglio):
        """Vite a testa piatta di 3x3 px."""
        self.punto(x, y, chiaro)
        self.punto(x + 1, y, chiaro)
        self.punto(x, y + 1, chiaro)
        self.punto(x + 2, y + 1, scuro)
        self.punto(x + 1, y + 2, scuro)
        self.punto(x + 2, y + 2, scuro)
        self.punto(x + 1, y + 1, taglio)

    # --- cerchi e poligoni ---
    def cerchio(self, cx, cy, r, c):
        x, y, d = r, 0, 1 - r
        while x >= y:
            for px, py in ((x, y), (y, x), (-y, x), (-x, y), (-x, -y), (-y, -x), (y, -x), (x, -y)):
                self.punto(cx + px, cy + py, c)
            y += 1
            if d < 0:
                d += 2 * y + 1
            else:
                x -= 1
                d += 2 * (y - x) + 1

    def disco(self, cx, cy, r, c):
        x0, y0, x1, y1 = self.clip
        ya, yb = max(cy - r, y0), min(cy + r + 1, y1)
        for yy in range(ya, yb):
            dy = yy - cy
            w = int((r * r - dy * dy + r) ** 0.5) if r * r - dy * dy + r >= 0 else 0
            xa, xb = max(cx - w, x0), min(cx + w + 1, x1)
            if xa < xb:
                self.pix[yy, xa:xb] = c

    def poligono(self, punti, c):
        """Riempimento a scansione, regola pari-dispari, centri dei pixel."""
        x0, y0, x1, y1 = self.clip
        ys = [p[1] for p in punti]
        ya, yb = max(int(np.floor(min(ys))), y0), min(int(np.ceil(max(ys))) + 1, y1)
        n = len(punti)
        for yy in range(ya, yb):
            yc = yy + 0.5
            xs = []
            for i in range(n):
                (xa_, ya_), (xb_, yb_) = punti[i], punti[(i + 1) % n]
                if (ya_ <= yc < yb_) or (yb_ <= yc < ya_):
                    xs.append(xa_ + (yc - ya_) * (xb_ - xa_) / (yb_ - ya_))
            xs.sort()
            for i in range(0, len(xs) - 1, 2):
                xa, xb = max(int(np.ceil(xs[i] - 0.5)), x0), min(int(np.floor(xs[i + 1] - 0.5)) + 1, x1)
                if xa < xb:
                    self.pix[yy, xa:xb] = c

    # --- retino ---
    def retino(self, x, y, l, a, c_basso, c_alto, frazione):
        """Mescola due indici col Bayer 4x4 ancorato allo schermo; frazione = quota di c_alto."""
        x0, y0, x1, y1 = self.clip
        xa, ya, xb, yb = max(x, x0), max(y, y0), min(x + l, x1), min(y + a, y1)
        if xa >= xb or ya >= yb:
            return
        yy, xx = np.mgrid[ya:yb, xa:xb]
        soglia = BAYER4[yy % 4, xx % 4]
        f = np.asarray(frazione)
        self.pix[ya:yb, xa:xb] = np.where(soglia < f * 16, c_alto, c_basso).astype(np.uint8)

    def rampa_retinata(self, x, y, l, a, indici, verticale=False):
        """Sfumatura continua lungo una sequenza di indici, coi gradini intermedi a retino."""
        n = len(indici) - 1
        lung = a if verticale else l
        for i in range(lung):
            t = i / max(1, lung - 1) * n
            k = min(int(t), n - 1)
            f = t - k
            if verticale:
                self.retino(x, y + i, l, 1, indici[k], indici[k + 1], f)
            else:
                self.retino(x + i, y, 1, a, indici[k], indici[k + 1], f)

    # --- salvataggio ---
    def salva(self, percorso, palette_rgb, anteprima=None, scala=2):
        img = Image.fromarray(self.pix, mode="P")
        img.putpalette([v for rgb in palette_rgb for v in rgb])
        img.save(percorso)
        if anteprima:
            img.resize((self.l * scala, self.a * scala), Image.NEAREST).save(anteprima)
