"""Tavola 1b: vernici e mimetiche dell'epoca sulla palette (dossier 14 §6 e §10.3).

Dodici schemi reali, ciascuno su una sagoma d'aereo vista dall'alto o su un carro, con la luce che scorre da sinistra
come sul Gouraud a retino. Nella disposizione «12» si usano le sei rampe di vernici; nella «16» le vernici si
prendono in prestito dalle rampe del terreno e del metallo, come nella guida di stile originale: il confronto mostra
cosa si guadagna.
"""
import math

import numpy as np

import palette as P
from tela import BAYER4, Tela

# in prestito nella disposizione «16»: (rampa del disegno originale, scarto di gradino)
PRESTITI = {"grigio chiaro": (7, 4), "grigio-blu": (7, 0), "grigio scuro": (7, -5), "verde": (0, 0),
            "sabbia": (3, 0), "crema": (4, 2)}

SCHEMI = [
    ("USAF «HILL II» (F-16)", "aereo", [("grigio-blu", 9), ("grigio scuro", 9)]),
    ("EUROPEAN I (A-10, F-111)", "aereo", [("verde", 7), ("verde", 11), ("grigio scuro", 8)]),
    ("RAF VERDE E GRIGIO (TORNADO)", "aereo", [("verde", 8), ("grigio scuro", 10)]),
    ("LUFTWAFFE NORM 83", "aereo", [("grigio-blu", 8), ("verde", 9), ("grigio scuro", 7)]),
    ("SUPERIORITÀ AEREA (F-15C)", "aereo", [("grigio chiaro", 9), ("grigio-blu", 10)]),
    ("MIG-29, DUE GRIGI", "aereo", [("grigio chiaro", 11), ("grigio-blu", 11)]),
    ("SU-24 E SU-25 SOVIETICI", "aereo", [("sabbia", 10), ("verde", 9), ("sabbia", 6)]),
    ("IRAN «ASIA MINOR» (F-14)", "aereo", [("sabbia", 11), ("sabbia", 6), ("grigio-blu", 11)]),
    ("PRIZRAK, ANTIRADAR", "uniforme", [("grigio scuro", 9)]),
    ("AEREO DI LINEA, LIVREA", "livrea", [("crema", 13), ("grigio chiaro", 8), ("grigio-blu", 5)]),
    ("NATO TRE COLORI (MEZZI)", "carro", [("verde", 9), ("sabbia", 5), ("grigio scuro", 2)]),
    ("MEZZI SOVIETICI", "carro", [("verde", 8), ("verde", 7)]),
]

AEREO = [(0, -48), (5, -30), (6, -8), (34, 10), (34, 16), (7, 14), (6, 30), (16, 40), (16, 44), (3, 42), (0, 46),
         (-3, 42), (-16, 44), (-16, 40), (-6, 30), (-7, 14), (-34, 16), (-34, 10), (-6, -8), (-5, -30)]


def vernice(nome, g):
    if P.LAYOUT == "12":
        return P.indice(nome, g)
    r, d = PRESTITI[nome]
    return int(P.tab()[r, int(np.clip(g + d, 0, 15))])


def _macchie(xs, ys, n, seme):
    """Campo liscio per le macchie della mimetica: n colori, soglie a quantili."""
    c = np.sin(xs / 7.0 + seme) + np.sin(ys / 9.0 + xs / 13.0 + 2 * seme) + 0.6 * np.sin((xs - ys) / 5.0 + seme)
    soglie = np.quantile(c, np.linspace(0, 1, n + 1)[1:-1]) if n > 1 else []
    return np.digitize(c, soglie)


def _dipingi(t, maschera, x0, y0, colori, luce, livello_di, schema="macchie", cx=77, cy=74):
    ys, xs = np.nonzero(maschera)
    if schema == "uniforme":
        idx_col = np.zeros(len(xs), dtype=int)
    elif schema == "livrea":
        # fusoliera bianca, ali e piani di coda in metallo, impennaggio verticale nel colore della compagnia
        fus = np.abs(xs - cx) <= 7
        coda = fus & (ys > cy + 36)
        idx_col = np.where(coda, 2, np.where(fus, 0, 1))
    else:
        idx_col = _macchie(xs.astype(float), ys.astype(float), len(colori), len(colori) * 1.7)
    base = np.array([vernice(n, g) for n, g in colori])[idx_col]
    lv = livello_di(xs, ys)
    k = np.clip(lv.astype(int), 0, 30)
    sx, sy = xs + x0, ys + y0
    k = np.where(BAYER4[sy % 4, sx % 4] < (lv - k) * 16, k + 1, k)
    t.pix[sy, sx] = luce[k, base]


def disegna(f):
    pal = P.costruisci("giorno")
    luce = P.colormap_luce(pal)
    t = Tela(sfondo=P.NERI + 1)
    chiaro, medio = P.NERI + 7, P.NERI + 5
    b7 = f["gost_b7"]
    f["gost_a14"].disegna(t, 8, 6, f"TAVOLA 1B — VERNICI E MIMETICHE · DISPOSIZIONE {P.LAYOUT}", chiaro)
    b7.disegna(t, 632, 10, "PRIZRAK · GUIDA DI STILE", medio, allinea="destra")
    for i, (titolo, forma, colori) in enumerate(SCHEMI):
        col, riga = i % 4, i // 4
        x0, y0 = 8 + col * 158, 30 + riga * 146
        t.riempi(x0, y0, 154, 140, P.CIELO + 12)
        t.cornice(x0, y0, 154, 140, P.NERI + 3)
        b7.disegna(t, x0 + 4, y0 + 4, titolo, P.NERI)
        m = Tela(154, 140, sfondo=0)
        cx, cy = 77, 74
        if forma in ("aereo", "livrea", "uniforme"):
            m.poligono([(cx + x * 1.35, cy + y * 1.25) for x, y in AEREO], 1)

            def livello(xs, ys):
                return 27 - (xs - cx) / 46 * 9 - np.abs(ys - cy) / 70 * 3
        else:
            m.poligono([(cx - 48, cy - 10), (cx + 48, cy - 10), (cx + 54, cy + 14), (cx - 54, cy + 14)], 1)
            m.poligono([(cx - 22, cy - 30), (cx + 18, cy - 30), (cx + 24, cy - 10), (cx - 26, cy - 10)], 2)
            m.riempi(cx + 18, cy - 24, 40, 4, 2)

            def livello(xs, ys):
                fac = m.pix[ys, xs]
                return np.where(fac == 2, 28.0, np.where(ys > cy + 2, 14.0, 22.0)) - (xs - cx) / 54 * 3
        _dipingi(t, m.pix > 0, x0, y0, colori, luce, livello,
                 schema=forma if forma in ("livrea", "uniforme") else "macchie", cx=cx, cy=cy)
        # ombra portata sul fondo
        ys, xs = np.nonzero(m.pix > 0)
        oy, ox = ys + 6, xs + 6
        dentro = (oy < 140) & (ox < 154)
        sel = (m.pix[np.minimum(oy, 139), np.minimum(ox, 153)] == 0) & dentro
        t.pix[y0 + oy[sel], x0 + ox[sel]] = P.CIELO + 9
        # i colori usati, come campioni sotto la sagoma
        for k, (nome, g) in enumerate(colori):
            t.riempi(x0 + 4 + k * 26, y0 + 124, 22, 10, vernice(nome, g))
    nota = ("LE SEI RAMPE DI VERNICI (GRIGIO CHIARO, GRIGIO-BLU, GRIGIO SCURO, VERDE, SABBIA, CREMA) DA 8 GRADINI"
            if P.LAYOUT == "12" else "VERNICI IN PRESTITO DA TERRENO E METALLO, COME NELLA GUIDA DI STILE ORIGINALE")
    b7.disegna(t, 8, 471, nota, P.NERI + 4)
    return t, pal
