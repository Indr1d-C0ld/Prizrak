"""Tavola 10: fluidità con la simulazione a passo fisso (dossier 10 §2.10, §7.6 punto 10).

La simulazione avanza a 1/30 s; lo schermo mostra 50 fotogrammi al secondo (la GIF non va più veloce).
A sinistra ogni fotogramma mostra l'ultimo stato calcolato: alcuni stati restano a video due fotogrammi, altri uno,
e il moto scatta. A destra si interpola fra gli ultimi due stati: il moto è regolare, con un passo di ritardo.
Si giudica a occhio nella GIF `10_fluidita.gif`; la tavola PNG spiega il meccanismo.
"""
import math
import os

import numpy as np
from PIL import Image

import palette as P
from tela import BAYER4, Tela

DT = 1 / 30            # passo della simulazione
FOTOGRAMMA = 0.02      # 50 al secondo
DURATA = 2.0
PW, PH = 316, 200
FOCALE = 6 / math.radians(1)


def stato(k):
    """Stato della simulazione al passo k: rollio, distanza percorsa, scarto laterale del bersaglio."""
    t = k * DT
    return np.array([28.0 * math.sin(2 * math.pi * t / DURATA),          # gradi
                     260.0 * t,                                          # metri percorsi
                     40.0 * math.sin(2 * math.pi * t / DURATA * 2)])     # pixel


def stato_a_video(t, interpola):
    k = int(t / DT + 1e-9)
    if not interpola:
        return stato(k)
    a = (t - k * DT) / DT
    return stato(k - 1) * (1 - a) + stato(k) * a


def pannello(s, luce, nebbia):
    rollio, percorso, scarto = s
    ys, xs = np.mgrid[0:PH, 0:PW].astype(float)
    cx, cy = PW / 2, PH * 0.42
    fi = math.radians(rollio)
    u, v = xs - cx, ys - cy
    destra = (u * math.cos(fi) - v * math.sin(fi)) / FOCALE
    giu = (u * math.sin(fi) + v * math.cos(fi)) / FOCALE + math.radians(3)
    soglia = BAYER4[ys.astype(int) % 4, xs.astype(int) % 4]
    elev = np.degrees(np.arctan(-giu))
    fascia = np.clip(15 - elev / 30 * 15, 0, 15)
    kk = np.minimum(fascia.astype(int), 14)
    img = np.where(soglia < (fascia - kk) * 16, P.CIELO + kk + 1, P.CIELO + kk)
    terra = giu > 1e-4
    dist = np.where(terra, 150.0 / np.where(terra, giu, 1), 0)
    wx = destra * dist
    wy = dist + percorso
    campo = (np.floor(wx / 60) + np.floor(wy / 90)) % 2
    strada = np.abs(wx) < 6
    T = P.tab()
    idx = np.where(strada, T[6, 9], np.where(campo == 0, T[1, 9], T[3, 9]))
    idx = luce[P.LIVELLO_NORMALE][idx]
    # foschia a retino: toglie il moiré dei campi lontani
    lf = np.clip(dist / 5000 * 15, 0, 14.999)
    kf = lf.astype(int)
    kf = np.where(soglia < (lf - kf) * 16, kf + 1, kf)
    idx = nebbia[kf, idx]
    img = np.where(terra, idx, img).astype(np.uint8)
    t = Tela(PW, PH)
    t.pix = img
    # mira e scala di beccheggio che ruota col rollio, bersaglio che si sposta
    for p in (-5, 5):
        wd = -FOCALE * math.tan(math.radians(p + 3))
        for a, b in ((-40, -12), (12, 40)):
            xa = cx + a * math.cos(fi) + wd * math.sin(fi)
            ya = cy - a * math.sin(fi) + wd * math.cos(fi)
            xb = cx + b * math.cos(fi) + wd * math.sin(fi)
            yb = cy - b * math.sin(fi) + wd * math.cos(fi)
            t.linea(xa, ya, xb, yb, P.HUD + 6)
    t.spezzata([(cx - 10, cy), (cx - 4, cy), (cx - 2, cy + 3), (cx, cy), (cx + 2, cy + 3), (cx + 4, cy),
                (cx + 10, cy)], P.HUD + 6)
    bx, by = int(cx + scarto), int(cy + 40)
    t.spezzata([(bx, by - 5), (bx + 5, by), (bx, by + 5), (bx - 5, by), (bx, by - 5)], P.HUD + 7)
    return t.pix


def gif(f, cartella, pal):
    luce = P.colormap_luce(pal)
    nebbia = P.colormap_nebbia(pal, P.NEBBIE["giorno"])
    b7 = f["gost_b7"]
    fotogrammi = []
    n = int(DURATA / FOTOGRAMMA)
    for i in range(n):
        t_s = i * FOTOGRAMMA + DT          # si parte dal secondo passo, così c'è sempre uno stato precedente
        tela = Tela(640, 224, sfondo=P.NERI + 1)
        for j, interp in enumerate((False, True)):
            x0 = 4 + j * 320
            tela.pix[20:20 + PH, x0:x0 + PW] = pannello(stato_a_video(t_s, interp), luce, nebbia)
            b7.disegna(tela, x0, 6, "SENZA INTERPOLAZIONE" if not interp else "CON INTERPOLAZIONE", P.NERI + 7)
        b7.disegna(tela, 636, 6, "SIMULAZIONE 1/30 S · SCHERMO 1/50 S", P.NERI + 5, allinea="destra")
        img = Image.fromarray(tela.pix, mode="P")
        img.putpalette([v for c in pal for v in c])
        fotogrammi.append(img)
    percorso = os.path.join(cartella, "10_fluidita.gif")
    fotogrammi[0].save(percorso, save_all=True, append_images=fotogrammi[1:], duration=20, loop=0)
    grandi = [im.resize((1280, 448), Image.NEAREST) for im in fotogrammi]
    grandi[0].save(os.path.join(cartella, "anteprime_2x", "10_fluidita.gif"), save_all=True,
                   append_images=grandi[1:], duration=20, loop=0)
    print("scritta 10_fluidita.gif")


def disegna(f, cartella):
    pal = P.costruisci("giorno")
    gif(f, cartella, pal)
    luce = P.colormap_luce(pal)
    nebbia = P.colormap_nebbia(pal, P.NEBBIE["giorno"])
    t = Tela(sfondo=P.NERI + 1)
    chiaro, medio, scuro = P.NERI + 7, P.NERI + 5, P.NERI + 3
    b7, c5 = f["gost_b7"], f["gost_cifre5"]
    f["gost_a14"].disegna(t, 8, 6, "TAVOLA 10 — FLUIDITÀ A PASSO FISSO", chiaro)
    b7.disegna(t, 632, 10, "PRIZRAK · GUIDA DI STILE", medio, allinea="destra")

    # 1. cronologia: passi della simulazione e fotogrammi dello schermo, su 200 ms
    x0, y0, scala = 40, 50, 2.6            # px per ms
    b7.disegna(t, 8, 32, "PASSI DELLA SIMULAZIONE (1/30 S) E FOTOGRAMMI DELLO SCHERMO (1/50 S) IN 200 MS", medio)
    t.linea(x0, y0 + 20, x0 + int(200 * scala), y0 + 20, scuro)
    for k in range(7):
        x = x0 + int(k * DT * 1000 * scala)
        t.linea(x, y0 + 8, x, y0 + 20, P.spia(P.GIALLO, P.ACCESO))
        b7.disegna(t, x, y0, f"S{k}", P.spia(P.GIALLO, P.ACCESO), allinea="centro")
    for i in range(11):
        x = x0 + int(i * FOTOGRAMMA * 1000 * scala)
        t.linea(x, y0 + 20, x, y0 + 32, P.HUD + 6)
        k = int(i * FOTOGRAMMA / DT + 1e-9)
        b7.disegna(t, x, y0 + 35, f"S{k}", P.HUD + 6, allinea="centro")
    b7.disegna(t, x0 + int(200 * scala) + 8, y0 + 12, "SIMULAZIONE", P.spia(P.GIALLO, P.ACCESO))
    b7.disegna(t, x0 + int(200 * scala) + 8, y0 + 30, "SCHERMO", P.HUD + 6)
    b7.disegna(t, 8, y0 + 46, "SENZA INTERPOLAZIONE OGNI FOTOGRAMMA MOSTRA L'ULTIMO STATO: S0 S0 S1 S1 S2 S3 S3 S4...",
               medio)
    b7.disegna(t, 8, y0 + 56, "ALCUNI STATI RESTANO A VIDEO 40 MS, ALTRI 20: IL MOTO SCATTA DUE VOLTE OGNI 100 MS",
               medio)

    # 2. grafico: posizione del bersaglio sullo schermo nel tempo
    gx, gy, gl, ga = 40, 132, 560, 96
    t.cornice(gx, gy, gl, ga, scuro)
    b7.disegna(t, gx, gy - 10, "SCARTO DEL BERSAGLIO SULLO SCHERMO (PX) NEL PRIMO MEZZO SECONDO", medio)
    for interp, col in ((False, P.spia(P.ROSSO, P.ACCESO)), (True, P.HUD + 6)):
        prec = None
        for i in range(26):
            tt = i * FOTOGRAMMA + DT
            s = stato_a_video(tt, interp)[2]
            px = gx + int(i / 25 * (gl - 1))
            py = gy + ga // 2 - int(s * 1.2)
            if prec:
                if interp:
                    t.linea(prec[0], prec[1], px, py, col)
                else:
                    t.linea(prec[0], prec[1], px, prec[1], col)
                    t.linea(px, prec[1], px, py, col)
            t.disco(px, py, 1, col)
            prec = (px, py)
    b7.disegna(t, gx + 6, gy + ga - 22, "ROSSO: SENZA INTERPOLAZIONE, A SCALINI IRREGOLARI", P.spia(P.ROSSO, P.ACCESO))
    b7.disegna(t, gx + 6, gy + ga - 11, "VERDE: CON INTERPOLAZIONE, REGOLARE, UN PASSO (33 MS) IN RITARDO", P.HUD + 6)

    # 3. quattro fotogrammi consecutivi per ciascun metodo
    yf = 236
    b7.disegna(t, 8, yf, "QUATTRO FOTOGRAMMI CONSECUTIVI (RIDOTTI): IN ALTO SENZA, IN BASSO CON INTERPOLAZIONE", medio)
    passi = []
    for j, interp in enumerate((False, True)):
        for i in range(4):
            tt = (10 + i) * FOTOGRAMMA + DT
            if not interp:
                passi.append(int(tt / DT + 1e-9))
            img = pannello(stato_a_video(tt, interp), luce, nebbia)[::2, ::2]
            x, y = 4 + i * 158, yf + 12 + j * 102
            t.pix[y:y + img.shape[0], x:x + img.shape[1]] = img
            c5.disegna(t, x + 2, y + 2, f"{int(round(tt * 1000))}", chiaro)
    sequenza = " ".join(f"S{k}" for k in passi)
    b7.disegna(t, 8, 471, f"IL MOTO SI GIUDICA NELLA GIF 10_FLUIDITA.GIF · IN ALTO GLI STATI SONO {sequenza}: DUE COPPIE UGUALI",
               P.NERI + 4)
    return t, pal
