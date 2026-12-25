#!/usr/bin/env python3
"""La pianta del Prizrak per lo schermo del quadro delle armi (nodo 112): dal modello, vista dall'alto col muso in su.

Uso: sagoma_quadro.py [radice] > tabella da incollare in engine/grafica/src/cockpit.cpp (SAGOMA_QUADRO)
     sagoma_quadro.py radice 93 145 coricata > righe di engine/grafica/src/sagoma_sinottico.hpp (nodo 113): più grande, col muso a sinistra
Ogni punto è un gradino del fosforo: '.' fuori, da '1' a '4' le facce secondo la luce, '5' il contorno. Metà a sinistra dell'asse: l'altra si specchia.
"""
import os
import sys
import tomllib

import numpy as np

RADICE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "..")
W, H, FITTO = (int(sys.argv[2]), int(sys.argv[3]), 8) if len(sys.argv) > 3 else (45, 69, 8)   # la misura sullo schermo, e quanti campioni per punto
d = tomllib.load(open(os.path.join(RADICE, "data", "modelli", "prizrak.toml"), "rb"))
v = np.array(d["geometria"]["vertici"], float)
nascoste = set()
for p in d["parti"]:             # carrello, vani, sonda e superfici estese non sono nella pianta
    if p.get("nascosta") and not p["nome"].startswith(("ala", "flap", "elevone", "deriva", "timone")):
        nascoste.update(range(p["facce"][0], p["facce"][1] + 1))
xmax, scala = v[:, 0].max(), (H - 1) / (v[:, 0].max() - v[:, 0].min())
w, h = W * FITTO, H * FITTO
z = np.full((h, w), -1e9)
luce = np.zeros((h, w))
L = np.array([0.45, -0.55, 0.70])   # avanti, sinistra, alto: in alto a sinistra sullo schermo
CORICATA = len(sys.argv) > 4
if CORICATA:                     # col muso a sinistra l'alto dello schermo è l'ala destra
    L[1] = -L[1]
L /= np.linalg.norm(L)
ys, xs = np.mgrid[0:h, 0:w]
px, py = (xs + 0.5) / FITTO, (ys + 0.5) / FITTO
for i, f in enumerate(d["geometria"]["facce"]):
    if i in nascoste:
        continue
    q = v[f]
    n = np.cross(q[1] - q[0], q[2] - q[0])
    if np.linalg.norm(n) < 1e-9:
        continue
    n /= np.linalg.norm(n)
    if n[2] < 0:
        n = -n
    for k in range(1, len(f) - 1):
        a, b, c = q[0], q[k], q[k + 1]
        P = [(W / 2 + r[1] * scala, 0.5 + (xmax - r[0]) * scala, r[2]) for r in (a, b, c)]
        det = (P[1][0] - P[0][0]) * (P[2][1] - P[0][1]) - (P[2][0] - P[0][0]) * (P[1][1] - P[0][1])
        if abs(det) < 1e-9:
            continue
        s = ((px - P[0][0]) * (P[2][1] - P[0][1]) - (P[2][0] - P[0][0]) * (py - P[0][1])) / det
        t = ((P[1][0] - P[0][0]) * (py - P[0][1]) - (px - P[0][0]) * (P[1][1] - P[0][1])) / det
        zz = P[0][2] + s * (P[1][2] - P[0][2]) + t * (P[2][2] - P[0][2])
        m = (s >= 0) & (t >= 0) & (s + t <= 1) & (zz > z)
        z[m] = zz[m]
        luce[m] = max(float(n @ L), 0.0)
pieno = (z > -1e8).reshape(H, FITTO, W, FITTO).mean((1, 3))
somma = np.where(z > -1e8, luce, 0).reshape(H, FITTO, W, FITTO).mean((1, 3))
dentro = pieno >= 0.45
dentro = dentro | dentro[:, ::-1]
medio = np.where(pieno > 0, somma / np.maximum(pieno, 1e-6), 0)
g = np.digitize(medio, np.quantile(medio[dentro], [0.25, 0.5, 0.8])) + 1
righe = []
for y in range(H):
    r = ""
    for x in range(W):
        if not dentro[y, x]:
            r += "."
            continue
        bordo = any(not (0 <= yy < H and 0 <= xx < W) or not dentro[yy, xx] for yy, xx in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)))
        r += "5" if bordo else str(g[y, x])
    righe.append(r)
if CORICATA:
    righe = ["".join(righe[y][W - 1 - x] for y in range(H)) for x in range(W)]
for r in righe:
    print('    "' + r + '",')
