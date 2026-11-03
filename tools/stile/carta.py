"""Carta topografica in stile Stato Maggiore ricavata dal rilievo vero (dossier 10 §3.7).

Dal GLO-90 si ricavano le curve di livello (equidistanza 40 m alla scala 1:200 000, ogni quinta ingrossata),
i boschi (dove la superficie supera il terreno circostante: il GLO-90 misura le chiome) e i corsi d'acqua
(accumulo del deflusso). Strade e paesi li aggiunge chi disegna la carta.
"""
import numpy as np

import palette as P
from rilievo import carica


class Carta:
    def __init__(self, cartella, lat_s, lat_n, lon_o, lon_e, larghezza, altezza):
        q, lat_top, lon_left, dlat, dlon = carica(cartella)
        self.lat_s, self.lat_n, self.lon_o, self.lon_e = lat_s, lat_n, lon_o, lon_e
        self.l, self.a = larghezza, altezza
        lat = lat_n - (np.arange(altezza) + 0.5) / altezza * (lat_n - lat_s)
        lon = lon_o + (np.arange(larghezza) + 0.5) / larghezza * (lon_e - lon_o)
        rr = ((lat_top - lat) / dlat).astype(int).clip(0, q.shape[0] - 1)
        cc = ((lon - lon_left) / dlon).astype(int).clip(0, q.shape[1] - 1)
        # boschi: chiome sopra il terreno dei dintorni (media su circa 450 m), sul rilievo nativo
        r0, r1 = rr.min() - 4, rr.max() + 5
        c0, c1 = cc.min() - 4, cc.max() + 5
        z = q[r0:r1, c0:c1].astype(float)
        # le chiome rendono la superficie ruvida, i campi sono lisci: ruvidità media su circa 450 m
        ruvido = _media(np.abs(z - _media(z, 1)), 2)
        soglia = np.percentile(ruvido, 60)            # circa il 40 % di bosco, come in Assia e nella Rhön
        bosco = _media((ruvido > soglia)[(rr - r0)[:, None], (cc - c0)[None, :]].astype(float), 1)
        self.bosco = _media(bosco, 1) > 0.5
        # quote della carta: rilievo generalizzato, come alle scale medie
        self.z = _media(_media(z, 2)[(rr - r0)[:, None], (cc - c0)[None, :]], 1)
        self.acqua = _deflusso(_media(self.z, 2)) > 600

    def px(self, lat, lon):
        return ((lon - self.lon_o) / (self.lon_e - self.lon_o) * self.l,
                (self.lat_n - lat) / (self.lat_n - self.lat_s) * self.a)

    def disegna(self, t, x0, y0):
        img = np.full((self.a, self.l), P.FOGLIO + 14, dtype=np.uint8)
        img[self.bosco] = P.T_BOSCO
        bordo = self.bosco & ~(np.roll(self.bosco, 1, 0) & np.roll(self.bosco, -1, 0)
                               & np.roll(self.bosco, 1, 1) & np.roll(self.bosco, -1, 1))
        ys, xs = np.nonzero(bordo)
        img[ys[(xs + ys) % 2 == 0], xs[(xs + ys) % 2 == 0]] = P.T_BOSCO_BORDO   # bordo puntinato
        c = np.floor(self.z / 40)
        curva = np.zeros_like(self.bosco)
        forte = np.zeros_like(self.bosco)
        for dy, dx in ((0, 1), (1, 0)):
            c2 = np.roll(np.roll(c, -dy, 0), -dx, 1)
            diff = c != c2
            curva |= diff
            forte |= diff & ((np.maximum(c, c2) % 5) == 0)
        curva[-1, :] = curva[:, -1] = False
        img[curva] = P.T_CURVE
        img[forte] = P.T_CURVE_FORTI
        img[self.acqua] = P.T_ACQUA_LINEA
        t.pix[y0:y0 + self.a, x0:x0 + self.l] = img


def _media(a, r):
    p = np.pad(a, r, mode="edge")
    n = 2 * r + 1
    out = np.zeros_like(a, dtype=float)
    for dy in range(n):
        for dx in range(n):
            out += p[dy:dy + a.shape[0], dx:dx + a.shape[1]]
    return out / (n * n)


def _riempi_conche(z, eps=0.01):
    """Priority-flood: alza le conche finché l'acqua trova un'uscita verso il bordo, con una pendenza minima."""
    import heapq
    a, l = z.shape
    out = z.copy()
    visto = np.zeros(z.shape, dtype=bool)
    coda = []
    for y in range(a):
        for x in (0, l - 1):
            heapq.heappush(coda, (out[y, x], y, x))
            visto[y, x] = True
    for x in range(1, l - 1):
        for y in (0, a - 1):
            heapq.heappush(coda, (out[y, x], y, x))
            visto[y, x] = True
    while coda:
        h, y, x = heapq.heappop(coda)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                yy, xx = y + dy, x + dx
                if 0 <= yy < a and 0 <= xx < l and not visto[yy, xx]:
                    visto[yy, xx] = True
                    out[yy, xx] = max(out[yy, xx], h + eps)
                    heapq.heappush(coda, (out[yy, xx], yy, xx))
    return out


def _deflusso(z):
    """Accumulo del deflusso D8: ogni cella scarica nella vicina più bassa, dalle più alte alle più basse."""
    z = _riempi_conche(z)
    a, l = z.shape
    acc = np.ones(z.size)
    zp = np.pad(z, 1, mode="edge")
    vicini = [(-1, -1), (-1, 0), (-1, 1), (0, -1), (0, 1), (1, -1), (1, 0), (1, 1)]
    pend = np.stack([(z - zp[1 + dy:1 + dy + a, 1 + dx:1 + dx + l]) / np.hypot(dy, dx) for dy, dx in vicini])
    meglio = pend.argmax(0)
    scende = pend.max(0) > 0
    dy = np.array([v[0] for v in vicini])[meglio]
    dx = np.array([v[1] for v in vicini])[meglio]
    ys, xs = np.mgrid[0:a, 0:l]
    dest = ((ys + dy).clip(0, a - 1) * l + (xs + dx).clip(0, l - 1)).ravel()
    dest = np.where(scende.ravel(), dest, -1)
    for i in np.argsort(-z.ravel()):
        d = dest[i]
        if d >= 0:
            acc[d] += acc[i]
    return acc.reshape(a, l)
