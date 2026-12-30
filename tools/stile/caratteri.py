"""Le sei famiglie di caratteri bitmap della guida di stile (dossier 10 §7.2), generate dai glifi a tratto e a matrice.

Ogni carattere ha glifi {car: (bitmap, riga_alta, avanzamento)}: la riga 0 è la sommità delle maiuscole.
"""
import numpy as np

import glifi_fosforo
import glifi_gost


class Carattere:
    def __init__(self, nome, altezza, interlinea, spazio, spaziatura):
        self.nome = nome
        self.altezza = altezza          # altezza delle maiuscole
        self.interlinea = interlinea
        self.spazio = spazio            # spazio tra parole
        self.spaziatura = spaziatura    # spazio tra lettere
        self.glifi = {}
        self.monospazio = None

    def avanzamento(self, car):
        if car == " ":
            return self.monospazio or self.spazio
        g = self.glifi.get(car) or self.glifi.get("?")
        return self.monospazio or (g[0].shape[1] + self.spaziatura)

    def misura(self, testo):
        return sum(self.avanzamento(c) for c in testo) - (0 if self.monospazio else self.spaziatura)

    def disegna(self, tela, x, y, testo, colore, ombra=None, allinea="sinistra"):
        """Scrive una riga; y è la sommità delle maiuscole. ombra = indice per l'ombra di 1 px (incisione)."""
        x, y = int(round(x)), int(round(y))
        if allinea == "destra":
            x -= self.misura(testo)
        elif allinea == "centro":
            x -= self.misura(testo) // 2
        for car in testo:
            if car != " ":
                g = self.glifi.get(car) or self.glifi.get("?")
                bmp, riga, _ = g
                dx = (self.monospazio - bmp.shape[1]) // 2 if self.monospazio else 0
                ys, xs = np.nonzero(bmp)
                if ombra is not None:
                    for yy, xx in zip(ys, xs):
                        tela.punto(x + dx + xx + 1, y + riga + yy + 1, ombra)
                for yy, xx in zip(ys, xs):
                    tela.punto(x + dx + xx, y + riga + yy, colore)
            x += self.avanzamento(car)
        return x

    def paragrafo(self, tela, x, y, righe, colore, **kw):
        for i, r in enumerate(righe):
            self.disegna(tela, x, y + i * self.interlinea, r, colore, **kw)
        return y + len(righe) * self.interlinea


# --- rasterizzazione dei tratti ---

def _linea_pixel(xa, ya, xb, yb):
    xa, ya, xb, yb = int(round(xa)), int(round(ya)), int(round(xb)), int(round(yb))
    out = []
    dx, dy = abs(xb - xa), -abs(yb - ya)
    sx, sy = (1 if xa < xb else -1), (1 if ya < yb else -1)
    err = dx + dy
    while True:
        out.append((xa, ya))
        if xa == xb and ya == yb:
            return out
        e2 = 2 * err
        if e2 >= dy:
            err += dy
            xa += sx
        if e2 <= dx:
            err += dx
            ya += sy


def _tratto_pixel(pts, pennello=1):
    pix = set()
    if len(pts) == 1:
        pts = pts * 2
    for (xa, ya), (xb, yb) in zip(pts, pts[1:]):
        for px, py in _linea_pixel(xa, ya, xb, yb):
            for oy in range(pennello):
                for ox in range(pennello):
                    pix.add((px + ox, py + oy))
    return pix


def _bitmap(pixel):
    """Da un insieme di pixel a (bitmap, riga_alta, colonna_sinistra)."""
    xs = [p[0] for p in pixel]
    ys = [p[1] for p in pixel]
    x0, y0 = min(xs), min(ys)
    bmp = np.zeros((max(ys) - y0 + 1, max(xs) - x0 + 1), dtype=bool)
    for px, py in pixel:
        bmp[py - y0, px - x0] = True
    return bmp, y0, x0


def _mappa_y(tabella):
    """Mappa lineare a tratti delle righe del disegno base: [(y_base, y_nuova), ...]."""
    ya = [t[0] for t in tabella]
    yb = [t[1] for t in tabella]
    return lambda y: float(np.interp(y, ya, yb, left=yb[0] + (y - ya[0]) * (yb[1] - yb[0]) / (ya[1] - ya[0])))


def _gost(nome, altezza, interlinea, spazio, spaziatura, mappa_y=None, scala_x=1.0, inclina=0, base=9, nomi=False):
    car = Carattere(nome, altezza, interlinea, spazio, spaziatura)
    fy = mappa_y or (lambda y: y)
    for c in list(glifi_gost.GLIFI) + list(glifi_gost.ACCENTATE) + (list(glifi_gost.GLIFI_NOMI) + list(glifi_gost.ACCENTATE_NOMI) if nomi else []):
        if c == "ı":
            continue
        w, tratti = glifi_gost.tratti(c)
        pix = set()
        for t in tratti:
            pix |= _tratto_pixel([(x * scala_x, fy(y)) for x, y in t])
        if inclina:
            yb = round(fy(base))
            pix = {(px + (yb - py) // inclina, py) for px, py in pix}
        bmp, riga, col = _bitmap(pix)
        # i tratti partono da x=0; la colonna minima può essere negativa solo per l'inclinazione
        car.glifi[c] = (bmp, riga, None)
    return car


def gost_b10():
    return _gost("gost_b10", 10, 17, 6, 2, nomi=True)


def gost_b10i():
    # inclinato a 75°: un pixel ogni 4 righe (dossier 10 §3.3)
    return _gost("gost_b10i", 10, 17, 6, 2, inclina=4, nomi=True)


def gost_a14():
    # tipo А: minuscola 10/14, tratto h/14 = 1 px
    m = _mappa_y([(0, 0), (3, 4), (9, 13), (12, 17)])
    return _gost("gost_a14", 14, 22, 6, 2, mappa_y=m)


def gost_b7():
    m = _mappa_y([(0, 0), (3, 2), (9, 6), (12, 8)])
    return _gost("gost_b7", 7, 12, 4, 1, mappa_y=m, scala_x=0.8, nomi=True)


# --- stampino: tratto largo con i ponti dove i tratti si incontrano ---

def _dist_segmento(p, a, b):
    p, a, b = np.array(p, float), np.array(a, float), np.array(b, float)
    ab = b - a
    t = 0.0 if not ab.any() else np.clip(np.dot(p - a, ab) / np.dot(ab, ab), 0, 1)
    return np.linalg.norm(p - (a + t * ab))


def _stampino(nome, altezza, pennello, ponte):
    s = (altezza - pennello) / 9.0
    car = Carattere(nome, altezza, int(altezza * 1.5), int(altezza * 0.5), max(2, pennello + 1))
    for c in glifi_gost.GLIFI:
        if c.islower() or c == "ı":
            continue
        w, tratti = glifi_gost.tratti(c)
        pezzi = []
        for i, t in enumerate(tratti):
            pts = [(x * s, y * s) for x, y in t]
            pix = _tratto_pixel(pts, pennello)
            tagli = []
            for estremo in (t[0], t[-1]) if len(t) > 1 else ():
                for j, u in enumerate(tratti):
                    if j != i and any(_dist_segmento(estremo, a, b) < 0.6 for a, b in zip(u, u[1:] or u)):
                        tagli.append((estremo[0] * s, estremo[1] * s))
            if len(t) > 2 and t[0] == t[-1]:
                # anello chiuso: ponti in alto e in basso
                segs = list(zip(t, t[1:]))
                alto = min(segs, key=lambda ab: ab[0][1] + ab[1][1])
                basso = max(segs, key=lambda ab: ab[0][1] + ab[1][1])
                for a, b in (alto, basso):
                    tagli.append(((a[0] + b[0]) / 2 * s, (a[1] + b[1]) / 2 * s))
            for tx, ty in tagli:
                pix = {(px, py) for px, py in pix
                       if abs(px + pennello / 2 - 0.5 - tx) > ponte or abs(py + pennello / 2 - 0.5 - ty) > ponte}
            pezzi.append(pix)
        tutto = set().union(*pezzi)
        if tutto:
            bmp, riga, _ = _bitmap(tutto)
            car.glifi[c] = (bmp, riga, None)
    return car


def stampino16():
    return _stampino("stampino16", 16, 2, 1.6)


def stampino24():
    return _stampino("stampino24", 24, 3, 2.4)


# --- macchina da scrivere: tratti GOST più grazie, passo fisso, inchiostro irregolare ---

def macchina():
    car = Carattere("macchina", 10, 16, 8, 0)
    car.monospazio = 8
    rng = np.random.default_rng(1987)
    for c in list(glifi_gost.GLIFI) + list(glifi_gost.ACCENTATE):
        if c == "ı" or c in "ЯИДЦФШБГЛПЖЗЧЫЭЮЙ":
            continue
        w, tratti = glifi_gost.tratti(c)
        sx = 5 / (w - 1) if w > 6 else 1.0
        tr = [[(x * sx, y) for x, y in t] for t in tratti]
        pix = set()
        for t in tr:
            pix |= _tratto_pixel(t)
        # grazie orizzontali alle estremità dei fusti verticali
        righe_grazia = {0, 9, 12}
        x_min = min(x for t in tr for x, _ in t)
        for t in tr:
            for k, (x, y) in enumerate(t):
                # all'altezza delle minuscole solo il fusto di sinistra (i, m, n, p, r, u), non quello di a, d, q
                grazia = y in righe_grazia or (y == 3 and c.islower() and abs(x - x_min) < 0.01)
                if (k == 0 or k == len(t) - 1) and len(t) > 1 and grazia:
                    vicino = t[1] if k == 0 else t[-2]
                    if abs(vicino[0] - x) < 0.01:
                        xi = int(round(x))
                        pix |= {(xi - 1, y), (xi + 1, y)}
        # inchiostro: qualche pixel che manca, qualcuno che sbava a destra
        pix = {p for p in pix if rng.random() > 0.03}
        pix |= {(px + 1, py) for px, py in pix if rng.random() < 0.06}
        bmp, riga, _ = _bitmap(pix)
        car.glifi[c] = (bmp, riga, None)
    return car


# --- fosforo 5×7 ---

def fosforo():
    car = Carattere("fosforo_5x7", 7, 9, 6, 1)
    car.monospazio = 6
    for c, (inizio, righe) in glifi_fosforo.glifi().items():
        bmp = np.array([[ch == "#" for ch in r] for r in righe], dtype=bool)
        car.glifi[c] = (bmp, inizio, None)
    return car


# --- cifre 3×5 per le scale degli strumenti ---

CIFRE5 = {
    "0": ["###", "#.#", "#.#", "#.#", "###"], "1": [".#.", "##.", ".#.", ".#.", "###"],
    "2": ["##.", "..#", ".#.", "#..", "###"], "3": ["##.", "..#", ".#.", "..#", "##."],
    "4": ["#.#", "#.#", "###", "..#", "..#"], "5": ["###", "#..", "##.", "..#", "##."],
    "6": [".##", "#..", "###", "#.#", "###"], "7": ["###", "..#", ".#.", ".#.", ".#."],
    "8": ["###", "#.#", "###", "#.#", "###"], "9": ["###", "#.#", "###", "..#", "##."],
    ".": ["...", "...", "...", "...", ".#."], ",": ["...", "...", "...", ".#.", "#.."],
    "-": ["...", "...", "###", "...", "..."], "+": ["...", ".#.", "###", ".#.", "..."],
    "?": ["##.", "..#", ".#.", "...", ".#."],
    "A": [".#.", "#.#", "###", "#.#", "#.#"], "B": ["##.", "#.#", "##.", "#.#", "##."],
    "C": [".##", "#..", "#..", "#..", ".##"], "D": ["##.", "#.#", "#.#", "#.#", "##."],
    "E": ["###", "#..", "##.", "#..", "###"], "F": ["###", "#..", "##.", "#..", "#.."],
}


def cifre5():
    car = Carattere("gost_cifre5", 5, 7, 3, 1)
    for c, righe in CIFRE5.items():
        car.glifi[c] = (np.array([[ch == "#" for ch in r] for r in righe], dtype=bool), 0, None)
    return car


def _con_ordinale(car):
    """«ª», alta e piccola, ridotta dalla «a»: i nomi dei reparti la usano («39ª divisione») e nessun carattere ce l'aveva."""
    g = car.glifi.get("a") or car.glifi.get("A")
    if "ª" in car.glifi or g is None:
        return car
    bmp = g[0]
    h, w = max(3, int(round(car.altezza * 0.6))), max(3, int(round(bmp.shape[1] * 0.7)))
    righe = (np.arange(h) * bmp.shape[0] / h).astype(int)
    colonne = (np.arange(w) * bmp.shape[1] / w).astype(int)
    car.glifi["ª"] = (bmp[righe][:, colonne], 0, None)
    return car


def tutti():
    return {c.nome: _con_ordinale(c) for c in (f() for f in (gost_b10, gost_b10i, gost_a14, gost_b7, cifre5, fosforo, macchina,
                                                             stampino16, stampino24))}


# --- falso cirillico (dossier 10 §3.9) ---

def falso_cirillico(testo, titolo=False):
    """Sostituzioni leggibili: Я per R e И per N; nei titoli, dove queste mancano, una tra Д e Ц.
    Massimo due per parola, nessuna nelle parole di tre lettere o meno, mai И a ridosso di una I."""
    out = []
    for parola in testo.upper().split(" "):
        lettere = list(parola)
        if sum(ch.isalpha() for ch in lettere) > 3:
            fatte = 0
            for src, dst in (("R", "Я"), ("N", "И")):
                for i, ch in enumerate(lettere):
                    if fatte < 2 and ch == src and not (dst == "И" and "I" in lettere[max(0, i - 2):i]):
                        lettere[i] = dst
                        fatte += 1
            if titolo and fatte == 0:
                # secondarie solo dove le primarie mancano, una per parola
                for src, dst in (("A", "Д"), ("U", "Ц")):
                    if src in lettere:
                        lettere[lettere.index(src)] = dst
                        break
        out.append("".join(lettere))
    return " ".join(out)
