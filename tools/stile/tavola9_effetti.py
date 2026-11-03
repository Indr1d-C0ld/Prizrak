"""Tavola 9: effetti in strisce di fotogrammi (dossier 10 §2.9, §7.6 punto 9).

Lampo notturno, esplosione col ciclo della rampa del fuoco, fumo trasparente a retino, bengala, contraerea.
Nel motore il lampo cambia la palette di tutto lo schermo per poche decine di millisecondi; qui, con una palette
sola per tavola, lo si simula schiarendo i fotogrammi con la colormap di luce.
"""
import math

import numpy as np

import palette as P
from tela import BAYER4, Tela

FW, FH = 150, 96


def _fondo(notte, pal_luce, seme=0):
    """Cielo e terreno semplici in un fotogramma; di notte la scena è scurita con la colormap di luce."""
    ys, xs = np.mgrid[0:FH, 0:FW]
    soglia = BAYER4[ys % 4, xs % 4]
    orizzonte = 58
    f = np.clip(ys / orizzonte * 15, 0, 15)
    k = np.minimum(f.astype(int), 14)
    cielo = np.where(soglia < (f - k) * 16, P.CIELO + k + 1, P.CIELO + k)
    rng = np.random.default_rng(seme)
    T = P.tab()
    campo = T[np.where(((xs + (ys - orizzonte) * 3) // 22) % 3 == 0, 3, 1), 9]
    campo = np.where((ys > orizzonte + 12) & ((xs // 30 + ys // 9) % 4 == 0), T[0, 8], campo)
    img = np.where(ys < orizzonte, cielo, campo)
    # colline lontane
    prof = orizzonte - 3 - (2.5 * np.sin(xs / 13.0 + seme) + 1.5 * np.sin(xs / 5.0))
    img = np.where((ys >= prof) & (ys < orizzonte), T[0, 6], img)
    if notte:
        img = np.where(ys < orizzonte, np.where(soglia < 2, P.NERI + 1, P.NERI), pal_luce[4][img])
        stelle = (rng.random((FH, FW)) < 0.006) & (ys < orizzonte - 6)
        img = np.where(stelle, 7, img)
    return img.astype(np.uint8)


def lampo(luce, i):
    img = _fondo(True, luce, 1)
    if i in (1, 2):
        # il lampo: tutta la scena schiarita, poi il fulmine
        livello = 26 if i == 1 else 14
        base = _fondo(False, luce, 1)
        img = np.where(np.arange(FH)[:, None] < 58, P.CIELO + 12 if i == 1 else P.CIELO + 4, luce[livello][base])
        img = img.astype(np.uint8)
        t = Tela(FW, FH)
        t.pix = img
        rng = np.random.default_rng(3)
        x, y = 92, 0
        while y < 56:
            nx, ny = x + int(rng.integers(-6, 7)), y + int(rng.integers(4, 9))
            t.linea(x, y, nx, ny, 15)
            t.linea(x + 1, y, nx + 1, ny, P.CIELO + 15)
            if rng.random() < 0.25:
                t.linea(nx, ny, nx + int(rng.integers(-10, 10)), ny + 7, P.CIELO + 14)
            x, y = nx, ny
        img = t.pix
    return img


def esplosione(luce, i):
    """Palla di fuoco: l'intensità decade col tempo e col raggio; l'indice scorre lungo la rampa del fuoco."""
    img = _fondo(False, luce, 2).copy()
    ys, xs = np.mgrid[0:FH, 0:FW]
    cx, cy = 75, 60
    rng = np.random.default_rng(10)
    t = i / 3.0
    r_fuoco = 8 + 22 * math.sqrt(t + 0.05)
    d = np.hypot(xs - cx, (ys - cy) * 1.3)
    rumore = rng.random((FH, FW)) * 4
    intens = np.clip((r_fuoco - d + rumore) / r_fuoco, 0, 1) * (1.15 - 0.55 * t)
    sale = ys < cy + 4
    k = np.clip(((1 - intens) * 11 + t * 5).astype(int), 0, 15)
    fuoco = intens > 0.05
    img = np.where(fuoco & (sale | (d < r_fuoco * 0.6)), P.FUOCO + k, img)
    # detriti: punti scuri su traiettorie balistiche
    for _ in range(26):
        a = rng.uniform(0.15 * math.pi, 0.85 * math.pi)
        v = rng.uniform(20, 55)
        tt = 0.4 + t * 1.2
        px = int(cx + math.cos(a) * v * tt)
        py = int(cy - math.sin(a) * v * tt + 25 * tt * tt)
        if 0 <= px < FW and 0 <= py < FH:
            img[py, px] = P.FUOCO + (2 if i == 0 else 11)
    # luce dell'esplosione sul terreno vicino
    if i < 2:
        # sfuma col retino: più luce vicino al punto di scoppio
        soglia = BAYER4[ys % 4, xs % 4]
        forza = np.clip(1 - d / 50, 0, 1) * (2 - i) * 3.5
        alza = (soglia < (forza % 1) * 16) + forza.astype(int)
        vicino = ~fuoco & (ys > 58) & (alza > 0)
        lv = np.minimum(24 + alza, 31)
        img = np.where(vicino, luce[lv, img], img)
    return img.astype(np.uint8)


def fumo(luce, i):
    """Colonna di fumo trasparente a retino: la densità cala con la quota, il vento la piega."""
    img = _fondo(False, luce, 3).copy()
    ys, xs = np.mgrid[0:FH, 0:FW]
    soglia = BAYER4[ys % 4, xs % 4]
    rng = np.random.default_rng(20)
    dens = np.zeros((FH, FW))
    for k in range(60):
        eta = (k * 0.37 + i * 0.9) % 6
        px = 40 + eta * 14 + rng.normal(0, 2)
        py = 70 - eta * 11
        r = 4 + eta * 2.2
        dens += np.exp(-((xs - px) ** 2 + (ys - py) ** 2) / (2 * r * r)) * (1.0 - eta / 6.5) * 0.16
    dens = np.clip(dens, 0, 1)
    # dove il fumo è più denso è anche più scuro
    img = np.where(soglia < dens * 16, P.FUOCO + 14 - np.clip((dens * 3).astype(int), 0, 2), img)
    base = (np.hypot(xs - 40, ys - 72) < 4)
    img = np.where(base, P.FUOCO + 4 + (i % 2), img)
    return img.astype(np.uint8)


def bengala(luce, i):
    img = _fondo(True, luce, 4).copy()
    t = Tela(FW, FH)
    t.pix = img
    ax, ay = 110 - i * 10, 22 + i * 2
    t.spezzata([(ax - 10, ay), (ax + 8, ay - 2), (ax + 10, ay + 1), (ax - 10, ay)], P.NERI + 3)
    rng = np.random.default_rng(30)
    for k in range(6):
        eta = i + 1 - k * 0.6
        if eta <= 0:
            continue
        bx = ax + 6 + eta * 9 + k * 2
        by = ay + eta * eta * 3 + k
        for s in range(int(eta * 6)):
            sx, sy = int(bx - s * 1.5), int(by - s * 0.8 + rng.integers(-1, 2))
            t.punto(sx, sy, P.FUOCO + min(4 + s // 3, 11))
        t.disco(int(bx), int(by), 2, P.FUOCO + 1)
        t.punto(int(bx), int(by), P.FUOCO)
    return t.pix


def contraerea(luce, i):
    """Traccianti del Gepard e scoppi in quota (il 35 mm ha la spoletta di prossimità solo dagli anni '90:
    qui scoppi d'autodistruzione)."""
    img = _fondo(True, luce, 5).copy()
    t = Tela(FW, FH)
    t.pix = img
    rng = np.random.default_rng(40 + i)
    for k in range(7):
        x0 = 20 + k % 2 * 4
        ang = math.radians(48 + rng.normal(0, 3) + i * 2)
        dist = 20 + k * 11 + i * 9
        x1, y1 = x0 + math.cos(ang) * dist, 90 - math.sin(ang) * dist
        t.linea(x1, y1, x1 - math.cos(ang) * 6, y1 + math.sin(ang) * 6, P.FUOCO + 3 + k % 3)
    for k in range(i + 1):
        cx, cy = 90 + k * 14 - i * 3, 24 + (k * 7) % 15
        r = 2 + (i - k)
        t.disco(int(cx), int(cy), r + 1, P.FUOCO + 13)
        t.disco(int(cx), int(cy), r, P.FUOCO + 12)
        if i - k == 0:
            t.disco(int(cx), int(cy), 1, P.FUOCO + 1)
    return t.pix


def disegna(f):
    pal = P.costruisci("giorno")
    luce = P.colormap_luce(pal)
    t = Tela(sfondo=P.NERI + 1)
    chiaro, medio = P.NERI + 7, P.NERI + 5
    b7 = f["gost_b7"]
    f["gost_a14"].disegna(t, 8, 6, "TAVOLA 9 — EFFETTI", chiaro)
    b7.disegna(t, 632, 10, "PRIZRAK · GUIDA DI STILE", medio, allinea="destra")
    file = [
        ("LAMPO DI NOTTE: SCENA SCHIARITA PER UN FOTOGRAMMA, POI IL FULMINE", lampo, [0, 1, 2, 3]),
        ("ESPLOSIONE: LA PALLA DI FUOCO SCORRE LUNGO LA RAMPA DEL FUOCO, DETRITI BALISTICI", esplosione, [0, 1, 2, 3]),
        ("FUMO: TRASPARENZA A RETINO, PIÙ RADO IN QUOTA, PIEGATO DAL VENTO", fumo, [0, 1, 2, 3]),
        ("BENGALA (A SINISTRA) E TRACCIANTI CON SCOPPI DI CONTRAEREA (A DESTRA)", None, [0, 1, 2, 3]),
    ]
    for r, (testo, funz, fotogrammi) in enumerate(file):
        y0 = 30 + r * 110
        b7.disegna(t, 8, y0, testo, medio)
        for j, i in enumerate(fotogrammi):
            x0 = 8 + j * 158
            img = funz(luce, i) if funz else (bengala(luce, i) if j < 2 else contraerea(luce, i - 2))
            t.pix[y0 + 10:y0 + 10 + FH, x0:x0 + FW] = img
            t.cornice(x0 - 1, y0 + 9, FW + 2, FH + 2, P.NERI + 3)
            f["gost_cifre5"].disegna(t, x0 + FW - 2, y0 + 12 + FH - 8, str(j + 1), chiaro, allinea="destra")
    b7.disegna(t, 8, 471, "FOTOGRAMMI A 1/30 S · NEL MOTORE IL LAMPO È UN CAMBIO DI PALETTE DI TUTTO LO SCHERMO",
               P.NERI + 4)
    return t, pal
