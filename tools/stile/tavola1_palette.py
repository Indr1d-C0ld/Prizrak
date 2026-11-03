"""Tavola 1: palette e colormap (dossier 10 §7.6 punto 1), in tre varianti di luce."""
import palette as P
from tela import Tela

TITOLI = {"giorno": "GIORNO", "crepuscolo": "CREPUSCOLO", "notte": "NOTTE"}


def disegna(variante, f):
    pal = P.costruisci(variante)
    luce = P.colormap_luce(pal)
    nebbia = P.colormap_nebbia(pal, P.NEBBIE[variante])
    t = Tela(sfondo=P.NERI + 1)
    chiaro, medio = P.NERI + 7, P.NERI + 5
    titolo, piccolo, cifre = f["gost_a14"], f["gost_b7"], f["gost_cifre5"]

    titolo.disegna(t, 8, 6, f"TAVOLA 1 — PALETTE E COLORMAP · {TITOLI[variante]}", chiaro)
    piccolo.disegna(t, 632, 10, "PRIZRAK · GUIDA DI STILE", medio, allinea="destra")
    t.linea(8, 26, 631, 26, P.NERI + 4)

    # 1. le 256 voci in griglia 16×16
    x0, y0, c = 8, 44, 12
    piccolo.disegna(t, x0, 34, "LE 256 VOCI", chiaro)
    for i in range(256):
        t.riempi(x0 + (i % 16) * c, y0 + (i // 16) * c, c - 1, c - 1, i)
    for k in range(16):
        cifre.disegna(t, x0 + k * c + 4, y0 + 16 * c + 2, f"{k:X}", medio)
    blocchi = [("0–15 SISTEMA", 0), ("16–47 COCKPIT", 16), ("48–63 FOSFORO", 48), ("64–79 SPIE", 64),
               ("80–207 SCENA", 80), ("208–223 FUOCO", 208), ("224–239 CIELO", 224),
               ("240–247 CARTA", 240), ("248–255 RISERVATI", 248)]
    yb = y0 + 16 * c + 12
    for n, (testo, inizio) in enumerate(blocchi):
        xx, yy = x0 + (n // 5) * 98, yb + (n % 5) * 10
        t.riempi(xx, yy, 7, 7, inizio + (6 if 80 <= inizio < 208 else 2))
        piccolo.disegna(t, xx + 11, yy, testo, medio)

    # 2. le rampe della scena nella disposizione attiva: gradini, 32 livelli di luce, luce continua a retino
    xr = 212
    rampe = P.rampe_scena()
    passo = 216 // len(rampe)
    piccolo.disegna(t, xr, 34, f"RAMPE DELLA SCENA ({P.LAYOUT} GRADINI SUL TERRENO) · 32 LIVELLI DI LUCE · LUCE A RETINO",
                    chiaro)
    for r, (nome, base, n) in enumerate(rampe):
        y = 46 + r * passo
        g = base + int(round((n - 1) * 0.66))
        piccolo.disegna(t, xr, y + 1, nome.upper()[:10], medio)
        w = 96 // n
        for k in range(n):
            t.riempi(xr + 56 + k * w, y, w, passo - 7, base + k)
        for liv in range(P.LIVELLI_LUCE):
            t.riempi(xr + 164 + liv * 8, y, 8, passo - 7, int(luce[liv, g]))
        # sfumatura continua: il livello frazionario si risolve col Bayer (dossier 10 §2.2)
        for i in range(364):
            liv_f = i / 363 * (P.LIVELLI_LUCE - 1)
            k = min(int(liv_f), P.LIVELLI_LUCE - 2)
            t.retino(xr + 56 + i, y + passo - 6, 1, 4, int(luce[k, g]), int(luce[k + 1, g]), liv_f - k)
    for liv in (0, 24, 31):
        cifre.disegna(t, xr + 164 + liv * 8 + 2, 265, str(liv), medio)
    piccolo.disegna(t, xr + 56, 265, "GRADINI", medio)

    # 3. nebbia: ogni rampa che sfuma nel colore della foschia della variante
    yn = 306
    t.linea(8, yn - 6, 631, yn - 6, P.NERI + 4)
    piccolo.disegna(t, 8, yn, f"NEBBIA ({TITOLI[variante]}): 16 LIVELLI E SFUMATURA A RETINO VERSO IL COLORE DELLA FOSCHIA",
                    chiaro)
    hn = min(14, 136 // len(rampe))
    for r, (nome, base0, n) in enumerate(rampe):
        y = yn + 14 + r * hn
        base = base0 + int(round((n - 1) * 0.6))
        for liv in range(P.LIVELLI_NEBBIA):
            t.riempi(8 + liv * 9, y, 9, hn - 2, int(nebbia[liv, base]))
        for i in range(200):
            lf = i / 199 * (P.LIVELLI_NEBBIA - 1)
            k = min(int(lf), P.LIVELLI_NEBBIA - 2)
            t.retino(158 + i, y, 1, hn - 2, int(nebbia[k, base]), int(nebbia[k + 1, base]), lf - k)

    # 4. cielo e fuoco: le fasce come sfumatura verticale a retino
    xc = 380
    piccolo.disegna(t, xc, yn + 12, "CIELO", medio)
    t.rampa_retinata(xc, yn + 24, 56, 132, list(range(P.CIELO, P.CIELO + 16)), verticale=True)
    piccolo.disegna(t, xc + 66, yn + 12, "FUOCO", medio)
    t.rampa_retinata(xc + 66, yn + 24, 40, 132, list(range(P.FUOCO, P.FUOCO + 12)), verticale=True)
    piccolo.disegna(t, xc + 116, yn + 12, "FUMO", medio)
    t.rampa_retinata(xc + 116, yn + 24, 24, 132, list(range(P.FUOCO + 11, P.FUOCO + 16)), verticale=True)

    # 5. Bayer 4×4: matrice e mezzi toni tra due gradini vicini
    xb = 532
    piccolo.disegna(t, xb, yn + 12, "BAYER 4×4", medio)
    from tela import BAYER4
    for yy in range(4):
        for xx in range(4):
            f["gost_b7"].disegna(t, xb + xx * 13 + (3 if BAYER4[yy, xx] < 10 else 0), yn + 26 + yy * 11,
                                 str(BAYER4[yy, xx]), chiaro)
    a, b = int(P.tab()[6, 6]), int(P.tab()[6, 8])
    for k in range(5):
        t.retino(xb + k * 18, yn + 74, 16, 32, a, b, k / 4)
        cifre.disegna(t, xb + k * 18 + 2, yn + 110, f"{k * 25}", medio)
    piccolo.disegna(t, xb, yn + 122, "% DEL GRADINO ALTO", medio)

    t.linea(8, 468, 631, 468, P.NERI + 4)
    piccolo.disegna(t, 8, 471, f"DISPOSIZIONE {P.LAYOUT} · LUCE: TABELLE PER RAMPA · NEBBIA: RICERCA IN CIELAB SU SCENA, FUOCO E CIELO",
                    P.NERI + 4)
    return t, pal
