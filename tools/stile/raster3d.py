"""Rasterizzatore a triangoli per le tavole, a frammenti: per ogni pixel vince il frammento più vicino (z-buffer).

Interpolazione corretta in prospettiva degli attributi. È lento rispetto al motore vero, ma dà lo stesso risultato
a indici di palette: serve a giudicare l'aspetto, non le prestazioni.
"""
import math

import numpy as np


class Camera:
    def __init__(self, x, y, z, prua, beccheggio, larghezza, altezza, focale, cx=None, cy=None):
        self.pos = np.array([x, y, z], float)
        p, b = math.radians(prua), math.radians(beccheggio)
        self.avanti = np.array([math.sin(p) * math.cos(b), math.cos(p) * math.cos(b), math.sin(b)])
        self.destra = np.array([math.cos(p), -math.sin(p), 0.0])
        self.su = np.cross(self.destra, self.avanti)
        self.l, self.a, self.f = larghezza, altezza, focale
        self.cx = larghezza / 2 if cx is None else cx
        self.cy = altezza / 2 if cy is None else cy

    def proietta(self, punti):
        d = punti - self.pos
        fw = d @ self.avanti
        rx = d @ self.destra
        uy = d @ self.su
        sx = self.cx + self.f * rx / np.maximum(fw, 1e-6)
        sy = self.cy - self.f * uy / np.maximum(fw, 1e-6)
        return sx, sy, fw


def frammenti(cam, sx, sy, fw, tri, attributi, vicino=20.0):
    """tri: (N,3) indici dei vertici. attributi: {nome: array per vertice}.
    Restituisce (indice_pixel, triangolo, {nome: valore interpolato}) per il frammento più vicino di ogni pixel."""
    w = 1.0 / np.maximum(fw, 1e-6)
    a, b, c = tri[:, 0], tri[:, 1], tri[:, 2]
    ok = (fw[a] > vicino) & (fw[b] > vicino) & (fw[c] > vicino)
    xa, xb, xc = sx[a], sx[b], sx[c]
    ya, yb, yc = sy[a], sy[b], sy[c]
    x0 = np.floor(np.minimum(np.minimum(xa, xb), xc)).astype(int)
    x1 = np.ceil(np.maximum(np.maximum(xa, xb), xc)).astype(int)
    y0 = np.floor(np.minimum(np.minimum(ya, yb), yc)).astype(int)
    y1 = np.ceil(np.maximum(np.maximum(ya, yb), yc)).astype(int)
    ok &= (x1 >= 0) & (x0 < cam.l) & (y1 >= 0) & (y0 < cam.a)
    area = (xb - xa) * (yc - ya) - (xc - xa) * (yb - ya)
    ok &= np.abs(area) > 1e-9
    x0, y0 = np.maximum(x0, 0), np.maximum(y0, 0)
    x1, y1 = np.minimum(x1, cam.l), np.minimum(y1, cam.a)
    lato = np.maximum(x1 - x0, y1 - y0)
    tutti_pix, tutti_tri, tutti_z, tutti_bary = [], [], [], []
    for s in (2, 4, 8, 16, 32, 64, 128, 256, 512, 1024):
        sel = np.nonzero(ok & (lato <= s) & (lato > s // 2 if s > 2 else lato >= 0))[0]
        if len(sel) == 0:
            continue
        for blocco in np.array_split(sel, max(1, len(sel) * s * s // 4_000_000 + 1)):
            oy, ox = np.mgrid[0:s, 0:s]
            px = x0[blocco, None] + ox.ravel()[None, :]
            py = y0[blocco, None] + oy.ravel()[None, :]
            pcx, pcy = px + 0.5, py + 0.5
            ar = area[blocco, None]
            l0 = ((xb[blocco, None] - pcx) * (yc[blocco, None] - pcy)
                  - (xc[blocco, None] - pcx) * (yb[blocco, None] - pcy)) / ar
            l1 = ((xc[blocco, None] - pcx) * (ya[blocco, None] - pcy)
                  - (xa[blocco, None] - pcx) * (yc[blocco, None] - pcy)) / ar
            l2 = 1 - l0 - l1
            dentro = (l0 >= -1e-6) & (l1 >= -1e-6) & (l2 >= -1e-6) & (px < x1[blocco, None]) & (py < y1[blocco, None])
            ii, jj = np.nonzero(dentro)
            t = blocco[ii]
            bl0, bl1, bl2 = l0[ii, jj], l1[ii, jj], l2[ii, jj]
            iw = bl0 * w[a[t]] + bl1 * w[b[t]] + bl2 * w[c[t]]
            tutti_pix.append(py[ii, jj] * cam.l + px[ii, jj])
            tutti_tri.append(t)
            tutti_z.append(iw)
            tutti_bary.append(np.stack([bl0, bl1, bl2], 1))
    pix = np.concatenate(tutti_pix)
    trs = np.concatenate(tutti_tri)
    iz = np.concatenate(tutti_z)
    bary = np.concatenate(tutti_bary)
    # il più vicino per pixel: ordina per pixel e per 1/w crescente, tieni l'ultimo
    ordine = np.lexsort((iz, pix))
    pix, trs, iz, bary = pix[ordine], trs[ordine], iz[ordine], bary[ordine]
    ultimo = np.r_[pix[1:] != pix[:-1], True][:len(pix)]  # un modello piatto visto di taglio non dà frammenti
    pix, trs, iz, bary = pix[ultimo], trs[ultimo], iz[ultimo], bary[ultimo]
    # attributi corretti in prospettiva: si interpola a/w e si divide per 1/w
    va, vb, vc = a[trs], b[trs], c[trs]
    valori = {}
    for nome, att in attributi.items():
        num = bary[:, 0] * att[va] * w[va] + bary[:, 1] * att[vb] * w[vb] + bary[:, 2] * att[vc] * w[vc]
        valori[nome] = num / iz
    return pix, trs, valori
