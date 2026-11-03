"""Rilievo reale dai tasselli Copernicus GLO-90 (dossier 08 §1), ricampionato su una griglia metrica locale.

Fonte: Copernicus DEM GLO-90, © DLR e.V. 2010–2014 e © Airbus Defence and Space GmbH 2014–2018, fornito nell'ambito
di Copernicus dall'Unione europea e dall'ESA. È un modello di superficie: le quote comprendono alberi ed edifici.
"""
import glob
import math
import os

import numpy as np
from PIL import Image

R_LAT = 110_540.0          # metri per grado di latitudine (approssimazione locale)
R_LON = 111_320.0          # metri per grado di longitudine all'equatore


def carica(cartella):
    """Unisce i tasselli 1°×1° presenti nella cartella. Restituisce (quote, lat_nord, lon_ovest, passo_lat, passo_lon)."""
    tasselli = {}
    for p in glob.glob(os.path.join(cartella, "Copernicus_DSM_COG_30_*_DEM.tif")):
        nome = os.path.basename(p).split("_")
        lat = int(nome[4][1:]) * (1 if nome[4][0] == "N" else -1)
        lon = int(nome[6][1:]) * (1 if nome[6][0] == "E" else -1)
        tasselli[(lat, lon)] = np.array(Image.open(p), dtype=np.float32)
    lats = sorted({k[0] for k in tasselli}, reverse=True)
    lons = sorted({k[1] for k in tasselli})
    righe = [np.hstack([tasselli[(la, lo)] for lo in lons]) for la in lats]
    q = np.vstack(righe)
    a0 = tasselli[(lats[0], lons[0])]
    return q, lats[0] + 1, lons[0], 1.0 / a0.shape[0], 1.0 / a0.shape[1]


class Rilievo:
    """Griglia metrica centrata su (lat0, lon0): x verso est, y verso nord, in metri."""

    def __init__(self, cartella, lat0, lon0, mezzo_lato_m, passo_m):
        q, lat_n, lon_o, dlat, dlon = carica(cartella)
        self.lat0, self.lon0 = lat0, lon0
        self.coslat = math.cos(math.radians(lat0))
        n = int(2 * mezzo_lato_m / passo_m) + 1
        self.passo = passo_m
        self.x = np.linspace(-mezzo_lato_m, mezzo_lato_m, n)
        self.y = np.linspace(-mezzo_lato_m, mezzo_lato_m, n)
        X, Y = np.meshgrid(self.x, self.y)
        lat = lat0 + Y / R_LAT
        lon = lon0 + X / (R_LON * self.coslat)
        fr = (lat_n - lat) / dlat - 0.5
        fc = (lon - lon_o) / dlon - 0.5
        r0 = np.clip(np.floor(fr).astype(int), 0, q.shape[0] - 2)
        c0 = np.clip(np.floor(fc).astype(int), 0, q.shape[1] - 2)
        tr, tc = fr - r0, fc - c0
        self.z = ((q[r0, c0] * (1 - tc) + q[r0, c0 + 1] * tc) * (1 - tr)
                  + (q[r0 + 1, c0] * (1 - tc) + q[r0 + 1, c0 + 1] * tc) * tr)

    def metri(self, lat, lon):
        return (lon - self.lon0) * R_LON * self.coslat, (lat - self.lat0) * R_LAT

    def quota(self, x, y):
        c = np.interp(x, self.x, np.arange(len(self.x)))
        r = np.interp(y, self.y, np.arange(len(self.y)))
        r0, c0 = int(r), int(c)
        tr, tc = r - r0, c - c0
        z = self.z
        return float((z[r0, c0] * (1 - tc) + z[r0, c0 + 1] * tc) * (1 - tr)
                     + (z[r0 + 1, c0] * (1 - tc) + z[r0 + 1, c0 + 1] * tc) * tr)
