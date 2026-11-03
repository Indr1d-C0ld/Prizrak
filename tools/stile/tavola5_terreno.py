"""Tavola 5: il terreno reale del varco di Fulda (Rhön) in tre rese e tre luci (dossier 10 §7.6 punto 5).

Rese: poligoni piatti, Gouraud a retino, Gouraud con texture leggera. Foschia dalle colormap di nebbia.
Camera a sud-ovest della Wasserkuppe, verso nord-est, 250 m sopra il suolo.
"""
import math
import os

import numpy as np

import palette as P
import raster3d
from rilievo import Rilievo
from tela import BAYER4, Tela

LAT0, LON0 = 50.47, 9.86                 # centro della griglia, tra Fulda e la Wasserkuppe
CAMERA_LATLON = (50.405, 9.735)
WASSERKUPPE = (50.4977, 9.9376)
PRUA = 52.0
FOCALE = 8 / math.radians(1)

LUCI = {
    # azimut e elevazione della sorgente, luce ambiente e diffusa in livelli di colormap, visibilità
    "giorno":     dict(az=205, el=30, amb=9, dif=19, visib=45_000),
    "crepuscolo": dict(az=255, el=4, amb=5, dif=17, visib=24_000),
    "notte":      dict(az=140, el=28, amb=1, dif=4, visib=9_000),   # Luna
}
NOMI = {"giorno": "GIORNO, 14:00", "crepuscolo": "CREPUSCOLO, SOLE A 4°", "notte": "NOTTE, LUNA A 28°"}

_cache = {}


def _maglia(cartella):
    if "m" not in _cache:
        r = Rilievo(cartella, LAT0, LON0, 30_000, 90.0)
        # il GLO-90 è un modello di superficie: le chiome alzano i boschi di 20–30 m e i bordi diventano gradini.
        # Due passate di media 3×3 li ammorbidiscono senza perdere le forme del rilievo.
        for _ in range(2):
            zp = np.pad(r.z, 1, mode="edge")
            r.z = sum(zp[1 + dy:zp.shape[0] - 1 + dy, 1 + dx:zp.shape[1] - 1 + dx]
                      for dy in (-1, 0, 1) for dx in (-1, 0, 1)) / 9.0
        n = len(r.x)
        X, Y = np.meshgrid(r.x, r.y)
        v = np.stack([X.ravel(), Y.ravel(), r.z.ravel()], 1)
        i = np.arange(n * n).reshape(n, n)
        a, b, c, d = i[:-1, :-1].ravel(), i[:-1, 1:].ravel(), i[1:, :-1].ravel(), i[1:, 1:].ravel()
        tri = np.concatenate([np.stack([a, b, d], 1), np.stack([a, d, c], 1)])
        # normali dei vertici dal gradiente
        gy, gx = np.gradient(r.z, r.passo)
        nv = np.stack([-gx.ravel(), -gy.ravel(), np.ones(n * n)], 1)
        nv /= np.linalg.norm(nv, axis=1, keepdims=True)
        # normali e materiali delle facce
        e1, e2 = v[tri[:, 1]] - v[tri[:, 0]], v[tri[:, 2]] - v[tri[:, 0]]
        nf = np.cross(e1, e2)
        nf *= np.sign(nf[:, 2:3])
        nf /= np.linalg.norm(nf, axis=1, keepdims=True)
        centro = v[tri].mean(1)
        pendenza = np.degrees(np.arccos(nf[:, 2]))
        h = _hash(np.floor(centro[:, 0] / 700).astype(np.int64), np.floor(centro[:, 1] / 700).astype(np.int64))
        hv = _hash(np.floor(centro[:, 0] / 1300).astype(np.int64), np.floor(centro[:, 1] / 1300).astype(np.int64), 5)
        mat = np.full(len(tri), 1)                                     # prato e campi
        mat[(h % 100 < 32) | (pendenza > 9)] = 0                        # bosco sui pendii e a macchie
        mat[(centro[:, 2] > 760) & (pendenza < 9)] = 1                  # pascoli della Lange Rhön
        mat[(hv % 100 < 4) & (pendenza < 6) & (centro[:, 2] < 600)] = 6  # paesi
        _cache["m"] = (r, v, tri, nv, nf, mat)
    return _cache["m"]


def _hash(a, b, seme=0):
    h = (a * 73856093) ^ (b * 19349663) ^ (seme * 83492791)
    return (h ^ (h >> 13)) * 1274126177 & 0x7fffffff


def render(cartella, variante, larghezza, altezza, resa, pal):
    r, v, tri, nv, nf, mat = _maglia(cartella)
    luce = P.colormap_luce(pal)
    nebbia = P.colormap_nebbia(pal, P.NEBBIE[variante])
    L = LUCI[variante]
    az, el = math.radians(L["az"]), math.radians(L["el"])
    sole = np.array([math.sin(az) * math.cos(el), math.cos(az) * math.cos(el), math.sin(el)])
    cx, cy = r.metri(*CAMERA_LATLON)
    cz = r.quota(cx, cy) + 250
    f = FOCALE * larghezza / 640
    cam = raster3d.Camera(cx, cy, cz, PRUA, -2.0, larghezza, altezza, f, cy=altezza * 0.36)
    sx, sy, fw = cam.proietta(v)
    lv = L["amb"] + L["dif"] * np.clip(nv @ sole, 0, 1)
    lf = L["amb"] + L["dif"] * np.clip(nf @ sole, 0, 1)
    dist = np.linalg.norm(v - cam.pos, axis=1)
    pix, trs, val = raster3d.frammenti(cam, sx, sy, fw, tri,
                                       {"luce": lv, "dist": dist, "x": v[:, 0], "y": v[:, 1]})
    py, px = pix // larghezza, pix % larghezza
    soglia = BAYER4[py % 4, px % 4]
    m = mat[trs]
    gradino = np.full(len(pix), 9)
    if resa == "texture":
        wx, wy = val["x"], val["y"]
        # campi stretti e lunghi; nel bosco una grana di chiome da 30 m
        hc = _hash(np.floor(wx / 70).astype(np.int64), np.floor(wy / 220).astype(np.int64), 2)
        aperto = m == 1
        m = np.where(aperto & (hc % 100 < 30), 3, m)
        gradino = np.where(aperto, 8 + (hc >> 7) % 4, gradino)
        hb = _hash(np.floor(wx / 30).astype(np.int64), np.floor(wy / 30).astype(np.int64), 3)
        gradino = np.where(m == 0, 7 + (hb >> 5) % 3, gradino)
        gradino = np.where(m == 6, 8 + (hb >> 5) % 4, gradino)
    base = P.tab()[m, gradino]
    if resa == "piatta":
        livello = np.clip(np.round(lf[trs]), 0, 31).astype(int)
    else:
        lvl = np.clip(val["luce"], 0, 30.999)
        k = lvl.astype(int)
        livello = np.where(soglia < (lvl - k) * 16, k + 1, k)
    idx = luce[livello, base]
    nf_ = np.clip(val["dist"] / L["visib"] * 15, 0, 14.999)
    kf = nf_.astype(int)
    kf = np.where(soglia < (nf_ - kf) * 16, kf + 1, kf)
    idx = nebbia[kf, idx]
    # cielo
    ys, xs = np.mgrid[0:altezza, 0:larghezza]
    elev = np.degrees(np.arctan2(cam.cy - ys, f)) - 2.0
    fascia = np.clip(15 - elev / 30 * 15, 0, 15)
    kk = np.minimum(fascia.astype(int), 14)
    out = np.where(BAYER4[ys % 4, xs % 4] < (fascia - kk) * 16, P.CIELO + kk + 1, P.CIELO + kk).astype(np.uint8)
    if variante == "notte":
        rng = np.random.default_rng(7)
        stelle = (rng.random(out.shape) < 0.004) & (elev > 4)
        out[stelle] = 7
    out.ravel()[pix] = idx
    return out, cam, r


def disegna(f, cartella, variante):
    pal = P.costruisci(variante)
    t = Tela(sfondo=P.NERI + 1)
    chiaro, medio = P.NERI + 7, P.NERI + 5
    b7 = f["gost_b7"]
    grande, cam, r = render(cartella, variante, 640, 300, "texture", pal)
    t.pix[0:300, :] = grande
    # la Wasserkuppe come prova di georeferenziazione
    wx, wy = r.metri(*WASSERKUPPE)
    sx, sy, fw = cam.proietta(np.array([[wx, wy, r.quota(wx, wy)]]))
    if fw[0] > 0 and 0 <= sx[0] < 640:
        x, y = int(sx[0]), int(sy[0])
        t.linea(x, y - 3, x, y - 14, chiaro)
        b7.disegna(t, x + 3, y - 20, "WASSERKUPPE 950", chiaro, ombra=P.NERI)
    f["gost_a14"].disegna(t, 8, 6, "TAVOLA 5 — TERRENO: RHÖN, 1986", chiaro, ombra=P.NERI)
    b7.disegna(t, 632, 10, NOMI[variante], chiaro, ombra=P.NERI, allinea="destra")
    b7.disegna(t, 8, 288, "GOURAUD A RETINO CON TEXTURE LEGGERA · RILIEVO COPERNICUS GLO-90", chiaro, ombra=P.NERI)
    for i, resa in enumerate(("piatta", "gouraud")):
        img, _, _ = render(cartella, variante, 316, 150, resa, pal)
        x0 = 4 + i * 320
        t.pix[306:456, x0:x0 + 316] = img
        b7.disegna(t, x0, 460, "POLIGONI PIATTI" if resa == "piatta" else "GOURAUD A RETINO", medio)
    b7.disegna(t, 632, 20, "CAMERA 250 M SUL SUOLO · PRUA 052", chiaro, ombra=P.NERI, allinea="destra")
    return t, pal
