"""Tavola 8: i segni convenzionali sulla carta (dossier 10 §3.8, §5).

A sinistra la convenzione sovietica della carta di lavoro: nostri in rosso, difesa aerea e missili in nero, finte in
verde, nemico in blu. A destra la simbologia NATO dell'epoca come appare nei documenti intercettati (FM 101-5-1 del
1980, APP-6 del 1986): rettangoli per tutte le unità, NATO in blu, Patto in rosso, oppure doppia linea in monocromia.
Le forme segnate con l'asterisco sono disegno nostro: per gli anni '80 non si è trovata una fonte (dossier 10 §8).
"""
import math

import numpy as np

import palette as P
from caratteri import falso_cirillico as fc
from tela import Tela

ROSSO, BLU, NERO, VERDE = P.S_ROSSO, P.S_BLU, P.S_NERO, P.S_FINTA


# --- segni sovietici, centrati in (x, y) ---

def bandiera(t, x, y, col, forma):
    t.linea(x - 6, y + 8, x - 6, y - 8, col)
    if forma == "triangolo":
        t.spezzata([(x - 6, y - 8), (x + 6, y - 4), (x - 6, y)], col)
    elif forma == "rettangolo":
        t.cornice(x - 6, y - 8, 14, 9, col)
    else:   # coda di rondine
        t.spezzata([(x - 6, y - 8), (x + 8, y - 8), (x + 3, y - 4), (x + 8, y), (x - 6, y)], col)


def rombo(t, x, y, col, lettera=None, f=None):
    t.spezzata([(x, y - 7), (x + 10, y), (x, y + 7), (x - 10, y), (x, y - 7)], col)
    if lettera:
        f["gost_b10"].disegna(t, x, y - 5, lettera, col, allinea="centro")


def contraerea(t, x, y, col):
    t.linea(x, y + 8, x, y - 8, col)
    t.linea(x - 4, y - 4, x, y - 8, col)
    t.linea(x + 4, y - 4, x, y - 8, col)
    t.linea(x - 7, y + 8, x + 7, y + 8, col)


def radar(t, x, y, col):
    for g in range(180, 361, 15):
        a = math.radians(g)
        t.punto(int(round(x + math.cos(a) * 8)), int(round(y - 2 + math.sin(a) * 8)), col)
    t.linea(x - 8, y - 2, x + 8, y - 2, col)
    t.linea(x, y - 2, x, y + 8, col)


def aeroporto(t, x, y, col):
    t.cerchio(x, y, 9, col)
    t.linea(x - 6, y + 4, x + 6, y - 4, col)
    t.linea(x - 6, y + 5, x + 6, y - 3, col)


def aereo(t, x, y, col):
    t.linea(x, y - 8, x, y + 8, col)
    t.linea(x - 9, y, x + 9, y, col)
    t.linea(x - 4, y + 7, x + 4, y + 7, col)


def bersaglio(t, x, y, col):
    t.cerchio(x, y, 8, col)
    t.linea(x - 5, y - 5, x + 5, y + 5, col)
    t.linea(x - 5, y + 5, x + 5, y - 5, col)


# --- segni NATO dell'epoca: un rettangolo con il simbolo della funzione ---

def unita_nato(t, x, y, col, funzione, ostile_monocromo=False, taglia=None, f=None):
    t.cornice(x - 13, y - 8, 27, 17, col)
    if ostile_monocromo:
        t.cornice(x - 15, y - 10, 31, 21, col)
    if funzione == "contraerea":
        for g in range(180, 361, 12):
            a = math.radians(g)
            t.punto(int(round(x + math.cos(a) * 11)), int(round(y + 8 + math.sin(a) * 7)), col)
    elif funzione == "missili":
        for g in range(180, 361, 12):
            a = math.radians(g)
            t.punto(int(round(x + math.cos(a) * 11)), int(round(y + 8 + math.sin(a) * 7)), col)
        t.linea(x, y + 6, x, y - 5, col)
        t.linea(x - 2, y - 3, x, y - 5, col)
        t.linea(x + 2, y - 3, x, y - 5, col)
    elif funzione == "corazzati":
        t.cornice(x - 8, y - 4, 17, 9, col)
        t.punto(x - 8, y - 4, P.FOGLIO + 14)
        t.punto(x + 8, y - 4, P.FOGLIO + 14)
        t.punto(x - 8, y + 4, P.FOGLIO + 14)
        t.punto(x + 8, y + 4, P.FOGLIO + 14)
    elif funzione == "fanteria":
        t.linea(x - 13, y - 8, x + 13, y + 8, col)
        t.linea(x - 13, y + 8, x + 13, y - 8, col)
    elif funzione == "artiglieria":
        t.disco(x, y, 2, col)
    elif funzione == "elicotteri":
        t.spezzata([(x - 8, y - 4), (x + 8, y + 4), (x + 8, y - 4), (x - 8, y + 4), (x - 8, y - 4)], col)
    elif funzione == "radar":
        t.linea(x - 6, y + 4, x + 2, y - 4, col)
        for g in range(-30, 150, 20):
            a = math.radians(g)
            t.punto(int(round(x - 2 + math.cos(a) * 6)), int(round(y + math.sin(a) * 6)), col)
        t.spezzata([(x + 4, y - 6), (x + 7, y - 3), (x + 5, y - 3), (x + 8, y)], col)
    elif funzione == "comando":
        t.linea(x - 13, y + 8, x - 13, y + 18, col)
    if taglia and f:
        f["gost_b7"].disegna(t, x, y - 18, taglia, col, allinea="centro")


def disegna(f):
    pal = P.costruisci_carta()
    rng = np.random.default_rng(84)
    t = Tela(sfondo=P.FOGLIO + 14)
    t.retino(0, 0, 640, 480, P.FOGLIO + 14, P.FOGLIO + 13, 0.25)
    b7, b10, b10i, a14 = f["gost_b7"], f["gost_b10"], f["gost_b10i"], f["gost_a14"]
    a14.disegna(t, 8, 6, "TAVOLA 8 — SEGNI CONVENZIONALI", NERO)
    b7.disegna(t, 632, 10, "PRIZRAK · GUIDA DI STILE", P.S_GRIGIO, allinea="destra")
    t.linea(8, 26, 631, 26, NERO)
    t.linea(318, 34, 318, 440, P.S_GRIGIO)

    # --- colonna sinistra: convenzione sovietica ---
    b10.disegna(t, 12, 34, "CARTA DI LAVORO SOVIETICA", NERO)
    b7.disegna(t, 12, 48, "NOSTRI ROSSO · DIFESA AEREA NERO · FINTE VERDE · NEMICO BLU", P.S_GRIGIO)
    voci = [
        (lambda x, y: bandiera(t, x, y, ROSSO, "triangolo"), "posto comando di battaglione", ""),
        (lambda x, y: bandiera(t, x, y, ROSSO, "rettangolo"), "posto comando di reggimento", ""),
        (lambda x, y: bandiera(t, x, y, ROSSO, "coda"), "posto comando di divisione", ""),
        (lambda x, y: rombo(t, x, y, ROSSO), "carri armati", ""),
        (lambda x, y: contraerea(t, x, y, NERO), "difesa aerea propria", ""),
        (lambda x, y: radar(t, x, y, NERO), "radar proprio", ""),
        (lambda x, y: aeroporto(t, x, y, ROSSO), "aeroporto proprio", "*"),
        (lambda x, y: aereo(t, x, y, ROSSO), "reggimento d'aviazione", "*"),
        (lambda x, y: rombo(t, x, y, VERDE, "Л", f), "finta, falso obiettivo", ""),
        (lambda x, y: bersaglio(t, x, y, ROSSO), "bersaglio da colpire", "*"),
        (lambda x, y: contraerea(t, x, y, BLU), "difesa aerea nemica", ""),
        (lambda x, y: radar(t, x, y, BLU), "radar nemico", ""),
        (lambda x, y: aeroporto(t, x, y, BLU), "aeroporto nemico", "*"),
        (lambda x, y: bandiera(t, x, y, BLU, "rettangolo"), "posto comando nemico", ""),
    ]
    for i, (simbolo, testo, nota) in enumerate(voci):
        x, y = 30, 74 + i * 25
        simbolo(x, y)
        b10i.disegna(t, x + 22, y - 5, testo + (" *" if nota else ""), NERO)
    yy = 74 + 14 * 25 - 2
    t.linea(20, yy, 60, yy, ROSSO)
    b10i.disegna(t, 66, yy - 5, "stato attuale, rotta volata", NERO)
    for k in range(20, 60, 6):
        t.linea(k, yy + 16, k + 3, yy + 16, ROSSO)
    b10i.disegna(t, 66, yy + 11, "azione pianificata, rotta prevista", NERO)

    # --- colonna destra: documenti NATO intercettati ---
    b10.disegna(t, 330, 34, "DOCUMENTI NATO INTERCETTATI", NERO)
    b7.disegna(t, 330, 48, "FM 101-5-1 (1980) · APP-6 (1986) · NATO IN BLU, PATTO IN ROSSO", P.S_GRIGIO)
    nato = [("contraerea", "difesa aerea", "II"), ("missili", "SAM (HAWK, PATRIOT)", "II"),
            ("radar", "radar", None), ("corazzati", "corazzati", "III"), ("fanteria", "fanteria", "X"),
            ("artiglieria", "artiglieria", "III"), ("elicotteri", "elicotteri", "II"), ("comando", "comando", "XX")]
    for i, (fun, testo, taglia) in enumerate(nato):
        col, riga = i % 2, i // 2
        x, y = 352 + col * 146, 92 + riga * 44
        unita_nato(t, x, y, BLU, fun, taglia=taglia, f=f)
        b10.disegna(t, x + 20, y - 5, testo if len(testo) < 15 else testo[:3], NERO)
    b10.disegna(t, 330, 270, "IL PATTO VISTO DALLA NATO", NERO)
    unita_nato(t, 352, 300, ROSSO, "corazzati", taglia="XX", f=f)
    b10.disegna(t, 372, 295, "a colori", NERO)
    unita_nato(t, 498, 300, NERO, "corazzati", ostile_monocromo=True, taglia="XX", f=f)
    b10.disegna(t, 520, 295, "doppia linea", NERO)
    b7.disegna(t, 330, 324, "TAGLIE: II BATTAGLIONE · III REGGIMENTO · X BRIGATA · XX DIVISIONE", P.S_GRIGIO)
    b7.disegna(t, 330, 336, "IL ROMBO OSTILE ARRIVA NEL 1994: NEGLI ANNI '80 RETTANGOLI", P.S_GRIGIO)
    # timbro di traduzione del servizio informazioni
    righe = [fc("TRADOTTO"), "UFF. INFORMAZIONI"]
    st = f["stampino16"]
    x0, y0 = 400, 360
    lt = max(st.misura(r) for r in righe) + 14
    t.cornice(x0, y0, lt, 56, P.PENNA + 1)
    t.cornice(x0 + 2, y0 + 2, lt - 4, 52, P.PENNA + 1)
    for i, r in enumerate(righe):
        st.disegna(t, x0 + lt // 2, y0 + 8 + i * 24, r, P.PENNA + 1, allinea="centro")
    ys, xs = np.nonzero(t.pix[y0:y0 + 57, x0:x0 + lt + 1] == P.PENNA + 1)
    via = rng.random(len(ys)) < 0.18
    t.pix[y0 + ys[via], x0 + xs[via]] = P.FOGLIO + 14

    t.linea(8, 448, 631, 448, NERO)
    b7.disegna(t, 8, 454, "* DISEGNO NOSTRO: PER GLI ANNI '80 NON SI SONO TROVATI I SEGNI SOVIETICI DI AEROPORTO, AVIAZIONE E BERSAGLIO",
               P.S_GRIGIO)
    b7.disegna(t, 8, 466, "SCRITTE DELLA CARTA DI LAVORO INCLINATE A 75°, COME PRESCRIVE LA NORMA; DOCUMENTI NATO A CARATTERE DIRITTO",
               P.S_GRIGIO)
    return t, pal
