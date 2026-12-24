"""Bozzetti fermi del libretto del pilota (docs/17_progetto_obiettivi_e_statistiche.md). NON sono istantanee del gioco.

Tele da 960×540 a 256 colori, palette della carta con le 44 voci nuove di smalti.py. Tutti i numeri sono SIMULATI e i
bozzetti lo dicono. Escono in docs/immagini/obiettivi/: foglio_icone, libretto, statistiche, telemetria, obiettivi,
notifica (sopra l'istantanea vera docs/immagini/occhio_della_rhon_debriefing.png) e segno_in_volo (sopra tela_960/cabina_frontale_giorno.png).

Uso: python3 -B tools/stile/bozzetti_obiettivi.py <radice del progetto> [nome …]
"""
import math
import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bozzetti_960x540 as Z  # noqa: E402
import caratteri  # noqa: E402
import palette as P  # noqa: E402
import smalti as S  # noqa: E402
import tavola7_briefing as B  # noqa: E402
from tela import BAYER4, Tela  # noqa: E402

L, A = 960, 540
NERO, GRIGIO = P.NERI + 2, P.GRAFITE + 1
ROSSO, BLU, PENNA = P.MATITA_ROSSA + 1, P.MATITA_BLU + 1, P.PENNA
RIGA = P.FOGLIO + 9                                      # le righe stampate del quaderno
GRADI = {0: "SINGOLO", 1: "BRONZO", 2: "ARGENTO", 3: "ORO"}
SEZIONI = ["LIBRETTO", "STATISTICHE", "TELEMETRIA", "OBIETTIVI"]
VOCI = S.VOCI
# le ventisette dei bozzetti, col grado che mostrano
SCELTE = {"mai_stato_qui": 0, "sotto_il_crinale": 2, "antenne_mute": 3, "nessuno_chiede": 3, "prima_pagina": 0, "interprete": 1, "gomma_e_aria": 2,
          "cinque_su_cinque": 0, "fascicolo_smentito": 0, "passo_lieve": 3, "raso_terra": 1, "al_minuto": 2, "il_fix": 1, "uno_basta": 3,
          "tutto_a_casa": 1, "aggancio_pulito": 2, "di_nuovo_a_casa": 1, "cinque_in_pagella": 3, "lavagna": 1, "ricevuto_eseguo": 2,
          "voce_sbagliata": 0, "luna_nuova": 2, "fra_i_temporali": 0, "ore_di_volo": 3, "libretto_pieno": 2, "te_del_ritorno": 0,
          "buonasera_torre": 0}
SX, DX, ALTO, LARGA, ALTA = 20, 484, 36, 456, 478         # le due pagine



def icona(chiave, grado=None):
    return S.icona(chiave, SCELTE[chiave] if grado is None else grado)


# ---------------------------------------------------------------- il quaderno

def testo(t, f, x, y, s, c=NERO, allinea="sinistra", car="gost_b7"):
    f[car].disegna(t, x, y, s, c, allinea=allinea)


def capo(f, s, largo, car="gost_b7"):
    righe, r = [], ""
    for p in s.split():
        q = (r + " " + p).strip()
        if f[car].misura(q) > largo and r:
            righe.append(r)
            q = p
        r = q
    return righe + [r]


def quaderno(f, rng, attiva, tasti):
    """Legno, copertina di tela blu, due pagine, le quattro linguette in alto. Tutte le sezioni stanno qui dentro."""
    t = Tela(L, A, sfondo=P.LEGNO + 6)
    Z.legno(t, rng)
    x = SX + 8
    for i, nome in enumerate(SEZIONI):                   # le linguette: quella aperta sta davanti
        su = i == attiva
        w = f["gost_b10"].misura(nome) + 22
        y = 10 if su else 14
        for r in range(26):
            t.linea(x + (r < 2) * (2 - r), y + r, x + w - 1 - (r < 2) * (2 - r), y + r, P.FOGLIO + (13 if su else 9))
        t.linea(x + 2, y, x + w - 3, y, P.FOGLIO + 15)
        t.linea(x + w - 1, y + 2, x + w - 1, y + 25, P.FOGLIO + 5)
        testo(t, f, x + 11, y + 7, nome, NERO if su else GRIGIO, car="gost_b10")
        if su:
            for o in (0, 1):
                B._matita(t, x + 10, y + 19 + o, x + w - 12, y + 19 + o, ROSSO, 13 - 6 * o)
        x += w + 4
    Z.ombra(t, SX - 8, ALTO - 4, 936, ALTA + 10)
    ys, xs = np.mgrid[ALTO - 4:ALTO + ALTA + 6, SX - 8:SX + 928]
    trama = 1.2 + 0.7 * ((xs + ys) % 3 == 0) + rng.normal(0, 0.25, xs.shape)
    k = np.clip(trama.astype(int), 0, 3)
    t.pix[ALTO - 4:ALTO + ALTA + 6, SX - 8:SX + 928] = np.where(BAYER4[ys % 4, xs % 4] < (trama - k) * 16, S.SM_BLU + np.minimum(k + 1, 4), S.SM_BLU + k).astype(np.uint8)
    for px in (SX, DX):
        for o in (3, 2, 1):                              # i fogli sotto
            q = px - o if px == SX else px + LARGA - 1 + o
            t.linea(q, ALTO + o, q, ALTO + ALTA - 1 - o, P.FOGLIO + (6 if o % 2 else 12))
        ys, xs = np.mgrid[ALTO:ALTO + ALTA, px:px + LARGA]
        v = 13.3 + rng.normal(0, 0.16, xs.shape)
        dorso = np.abs(xs - (DX - 4))                     # la carta scende verso la cucitura
        v -= 4.2 * np.exp(-dorso / 7.0) + 0.7 * np.exp(-np.minimum(ys - ALTO, ALTO + ALTA - 1 - ys) / 4.0)
        k = np.clip(v.astype(int), 0, 14)
        t.pix[ALTO:ALTO + ALTA, px:px + LARGA] = np.where(BAYER4[ys % 4, xs % 4] < (v - k) * 16, P.FOGLIO + k + 1, P.FOGLIO + k).astype(np.uint8)
    t.riempi(DX - 8, ALTO, 8, ALTA, P.FOGLIO + 6)
    for y in range(ALTO, ALTO + ALTA):
        t.punto(DX - 5, y, P.FOGLIO + 3), t.punto(DX - 4, y, P.FOGLIO + (2 if y % 12 < 8 else 8))
        t.punto(DX - 8, y, P.FOGLIO + 8), t.punto(DX - 1, y, P.FOGLIO + 9)
    testo(t, f, 948, 6, "BOZZETTO 960×540, NON È UN'ISTANTANEA", P.FOGLIO + 6, "destra")
    testo(t, f, 948, 18, "TUTTI I NUMERI SONO SIMULATI", P.FOGLIO + 6, "destra")
    testo(t, f, SX, 525, tasti, P.FOGLIO + 6)
    return t


def titolo(t, f, x, y, s, sotto=""):
    testo(t, f, x, y, s, NERO, car="gost_a14")
    if sotto:
        testo(t, f, x + LARGA - 32, y + 6, sotto, GRIGIO, "destra")
    t.linea(x, y + 18, x + LARGA - 32, y + 18, NERO)


def barra(t, x, y, w, h, colore, chiaro):
    """Barra a matita: piena a retino, filo pieno in cima e a destra, base ferma a sinistra."""
    if w < 1:
        return
    for a in range(x, x + w):
        for b in range(y, y + h):
            t.punto(a, b, colore if BAYER4[b % 4, a % 4] < 11 or b == y or a >= x + w - 1 else chiaro)


def spillina(t, x, y, chiave, grado=None, ombra=True):
    S.posa(t, x, y, icona(chiave, grado), P.FOGLIO + 7 if ombra else None)


# ---------------------------------------------------------------- 1. foglio delle icone

def foglio_icone(radice, f):
    rng = np.random.default_rng(48)
    t = Tela(L, A, sfondo=P.LEGNO + 6)
    Z.legno(t, rng)
    Z.foglio(t, 12, 12, 934, 514, 13, rng)
    testo(t, f, 28, 22, "SPILLE DEGLI OBIETTIVI, 48 × 48", NERO, car="gost_a14")
    testo(t, f, 930, 28, "BOZZETTO, NON È UN'ISTANTANEA. LA FORMA DICE LA CATEGORIA, IL METALLO IL GRADO", GRIGIO, "destra")
    t.linea(28, 41, 930, 41, NERO)
    for i, (k, grado) in enumerate(SCELTE.items()):
        v = VOCI[k]
        cx, y = 28 + 50 + (i % 9) * 100, 50 + (i // 9) * 92
        S.posa(t, cx - 24, y, icona(k), P.FOGLIO + 7)
        testo(t, f, cx, y + 54, v[1].upper(), NERO, "centro")
        testo(t, f, cx, y + 64, v[2].upper(), GRIGIO, "centro")
        testo(t, f, cx, y + 73, GRADI[grado], GRIGIO, "centro")
    y = 334
    t.linea(28, y - 6, 930, y - 6, RIGA)
    testo(t, f, 28, y, "LA STESSA SERIE NEI TRE GRADI", NERO)
    for g in (1, 2, 3):
        x = 28 + (g - 1) * 66
        spillina(t, x, y + 16, "aggancio_pulito", g)
        testo(t, f, x + 24, y + 70, ("BRONZO", "ARGENTO", "ORO")[g - 1], GRIGIO, "centro")
    testo(t, f, 246, y, "NON ANCORA PRESA: A MATITA, SI COLORA DAL BASSO", NERO)
    for i, q in enumerate((0.0, 0.33, 0.66, 1.0)):
        x = 246 + i * 66
        S.posa(t, x, y + 16, S.a_matita(icona("aggancio_pulito"), q) if q < 1 else icona("aggancio_pulito"), P.FOGLIO + 9)
        testo(t, f, x + 24, y + 70, f"{round(q * 100)} %", GRIGIO, "centro")
    testo(t, f, 530, y, "NASCOSTA", NERO)
    S.posa(t, 530, y + 16, S.nascosto("mondo"), P.FOGLIO + 9)
    testo(t, f, 554, y + 70, "MONDO", GRIGIO, "centro")
    testo(t, f, 28, y + 92, "LE UNDICI FORME", NERO)
    for i, (cat, m) in enumerate(S.FORMA.items()):
        cx = 28 + 28 + i * 56
        S.posa(t, cx - 24, y + 104, S.monta(cat, 2, []), P.FOGLIO + 7)
        testo(t, f, cx, y + 156 + 9 * (i % 2), cat.upper(), GRIGIO, "centro")
    testo(t, f, 672, y, "NELLA SCHEDA, A 96", NERO)
    for i, k in enumerate(("mai_stato_qui", "ore_di_volo")):
        S.posa(t, 672 + i * 124, y + 24, np.kron(icona(k), np.ones((2, 2), np.uint8)), P.FOGLIO + 7)
        testo(t, f, 672 + 48 + i * 124, y + 128, VOCI[k][1].upper(), NERO, "centro")
    for r, s in enumerate(("Ingrandite solo a multipli interi. Luce dall'alto", "a sinistra, contorno scuro, retino Bayer", "solo sullo smalto.")):
        testo(t, f, 672, y + 146 + r * 11, s.upper(), GRIGIO)
    return t, P.costruisci_carta()


# ---------------------------------------------------------------- 2. libretto

SORTITE = [  # №, data di guerra, missione, durata s, esito, voto, negabilità, traccia s, segni, spilla
    (31, "17.10", "OCCHIO SPENTO", 3012, "RIUSCITA", 5, "PIENA", 0, "", "antenne_mute"), (30, "17.10", "CINTURA NORD", 2741, "PARZIALE", 3, "DUBBI", 48, "", None),
    (29, "—", "ES. 8 IL SAU SUL SUOLO", 1105, "RIUSCITA", 5, "—", 0, "", "lavagna"), (28, "17.10", "OSPITE A NOHRA", 2288, "RIUSCITA", 4, "PIENA", 0, "", "buonasera_torre"),
    (27, "17.10", "LAUDA", 3344, "RIUSCITA", 4, "SOSPETTO", 21, "", None), (26, "3.10", "OCCHIO DELLA RHÖN", 3120, "RIUSCITA", 5, "PIENA", 9, "T", "cinque_su_cinque"),
    (25, "3.10", "OCCHIO DELLA RHÖN", 2904, "PARZIALE", 3, "DUBBI", 131, "T", None), (24, "17.10", "MISURA", 2015, "RIUSCITA", 4, "PIENA", 0, "", "al_minuto"),
    (23, "17.10", "WALDHEIDE", 2650, "INTERROTTA", 0, "—", 12, "", None), (22, "17.10", "COLONNA DI HERSFELD", 2433, "RIUSCITA", 4, "DUBBI", 40, "A", None),
    (21, "—", "ES. 13 UN MOTORE SOLO", 960, "RIUSCITA", 4, "—", 0, "", None), (20, "17.10", "PORTA APERTA", 1804, "FALLITA", 2, "ATTRIBUITA", 210, "", None),
    (19, "17.10", "PORTA APERTA", 1777, "PARZIALE", 3, "DUBBI", 66, "R", None), (18, "17.10", "POLIGONO IN CASA", 1530, "RIUSCITA", 5, "PIENA", 0, "", "uno_basta"),
]


def ms(s):
    return f"{int(s) // 60}:{int(s) % 60:02d}"


def libretto(radice, f):
    rng = np.random.default_rng(2)
    t = quaderno(f, rng, 0, "SINISTRA E DESTRA: SEZIONE   SU E GIÙ: RIGA   INVIO: TELEMETRIA DELLA SORTITA   R: RIVEDE IL NASTRO   ESC: ORDINI")
    x, y = SX + 14, ALTO + 12
    titolo(t, f, x, y, "LIBRETTO DI VOLO", "PAGINA 1")
    y += 28
    for r, (a, b) in enumerate((("TITOLARE", "non ancora scritto"), ("VELIVOLO", "T-6S «Prizrak»"), ("PRIMO VOLO", "sortita 1, Es. 1 Il circuito"), ("ULTIMO", "sortita 31, Occhio spento"))):
        testo(t, f, x, y + 3 + r * 17, a, GRIGIO)
        testo(t, f, x + 78, y + r * 17, b, PENNA if r else P.GRAFITE + 2, car="gost_b10i")
        for a_ in range(x + 76, x + 300, 2):
            t.punto(a_, y + 12 + r * 17, P.FOGLIO + 7)
    spillina(t, x + 372, y + 2, "ore_di_volo", 1)
    testo(t, f, x + 396, y + 55, "10 ORE DI MISSIONE", GRIGIO, "centro")
    # ore di volo
    y += 82
    colonne = [("", 0), ("MISSIONI", 206), ("ESERCIZI", 276), ("VOLO LIBERO", 352), ("TOTALE", 424)]
    testo(t, f, x, y, "ORE DI VOLO", NERO)
    for n, cx in colonne[1:]:
        testo(t, f, x + cx, y, n, GRIGIO, "destra")
    t.linea(x, y + 11, x + 424, y + 11, NERO)
    tab = [("DI GIORNO", 151, 206, 88), ("DI NOTTE", 527, 64, 0), ("SOTTO I 300 M SUL SUOLO", 402, 71, 12), ("SOTTO I 150 M SUL SUOLO", 97, 18, 4), ("IN TRACCIA A UN RADAR", 13, 0, 0)]
    for r, (n, *v) in enumerate(tab):
        yy = y + 17 + r * 14
        testo(t, f, x, yy, n)
        for q, (_, cx) in zip((*v, sum(v)), colonne[1:]):
            testo(t, f, x + cx, yy, f"{q // 60}:{q % 60:02d}", NERO if q else GRIGIO, "destra")
        t.linea(x, yy + 10, x + 424, yy + 10, RIGA)
    # conti
    y += 100
    testo(t, f, x, y, "IN TUTTO", NERO)
    t.linea(x, y + 11, x + 424, y + 11, NERO)
    conti = [("SORTITE", "31"), ("ATTERRAGGI IN PISTA", "27"), ("AEREI PERSI", "1"), ("VOTO MEDIO", "3,9"), ("SENZA MAI ESSERE IN TRACCIA", "12 DI 24"), ("NEGABILITÀ PIENA", "11 DI 24"), ("PRESE DAL CESTELLO", "6 DI 9"), ("OBIETTIVI", "23 DI 184")]
    for i, (n, v) in enumerate(conti):
        cx, yy = x + (i % 2) * 218, y + 17 + i // 2 * 14
        testo(t, f, cx, yy, n), testo(t, f, cx + 206, yy, v, NERO, "destra")
        t.linea(cx, yy + 10, cx + 206, yy + 10, RIGA)
    # le sortite, una colonna per volo: altezza la durata, sopra il voto
    y += 88
    testo(t, f, x, y, "DURATA DELLE ULTIME 20 SORTITE, IN MINUTI", NERO)
    testo(t, f, x + 424, y, "SOPRA, IL VOTO", GRIGIO, "destra")
    base, alto = y + 108, 72
    for m in (0, 20, 40, 60):
        yy = base - round(m / 60 * alto)
        t.linea(x + 18, yy, x + 424, yy, NERO if m == 0 else RIGA)
        testo(t, f, x + 13, yy - 3, str(m), GRIGIO, "destra")
    voli = [(1200, 3), (1420, 4), (980, 0), (1610, 3), (2240, 4), (1530, 4)] + [(q[3], q[5]) for q in reversed(SORTITE)]
    for i, (d, v) in enumerate(voli):
        h = round(d / 3600 * alto)
        cx = x + 24 + i * 20
        for a in range(cx, cx + 14):
            for b in range(base - h, base):
                t.punto(a, b, BLU if BAYER4[b % 4, a % 4] < 11 or b == base - h else P.MATITA_BLU + 3)
        testo(t, f, cx + 7, base - h - 10, str(v) if v else "—", NERO, "centro")
        if i in (0, 9, 19):
            testo(t, f, cx + 7, base + 5, str(12 + i), GRIGIO, "centro")
    testo(t, f, x + 424, base + 16, "SORTITA №", GRIGIO, "destra")
    # pagina destra: il registro
    x, y = DX + 16, ALTO + 12
    titolo(t, f, x, y, "REGISTRO DELLE SORTITE", "31 RIGHE, LE ULTIME 14")
    c = [("№", 14), ("DATA", 22), ("MISSIONE", 58), ("DURATA", 216), ("ESITO", 224), ("VOTO", 290), ("NEGABILITÀ", 318), ("TRACCIA", 418)]
    y += 26
    for n, cx in c:
        testo(t, f, x + cx, y, n if n != "VOTO" else "V.", GRIGIO, "destra" if n in ("№", "DURATA", "TRACCIA", "VOTO") else "sinistra")
    t.linea(x, y + 11, x + 424, y + 11, NERO)
    for r, (n, d, m, s, e, v, g, tr, segno, sp) in enumerate(SORTITE):
        yy = y + 16 + r * 23
        if r == 0:                                        # la riga scelta: una matita rossa in margine
            for o in (0, 1):
                B._matita(t, x - 8 + o, yy - 3, x - 8 + o, yy + 13, ROSSO, 14)
        testo(t, f, x + 14, yy + 2, str(n), GRIGIO, "destra"), testo(t, f, x + 22, yy + 2, d, GRIGIO)
        testo(t, f, x + 58, yy + 2, m)
        testo(t, f, x + 216, yy + 2, ms(s), NERO, "destra")
        testo(t, f, x + 224, yy + 2, e, ROSSO if e == "FALLITA" else NERO)
        testo(t, f, x + 290, yy, str(v) if v else "—", ROSSO if v == 2 else PENNA, "destra", "gost_b10i")
        testo(t, f, x + 318, yy + 2, g, ROSSO if g == "ATTRIBUITA" else NERO if g != "—" else GRIGIO)
        testo(t, f, x + 418, yy + 2, ms(tr) if tr else "MAI", NERO if tr else GRIGIO, "destra")
        testo(t, f, x + 300, yy + 2, segno, PENNA)
        if sp:                                            # c'è un obiettivo in quella riga: una stellina d'oro
            for a, b, k in ((0, -2, 6), (-1, -1, 5), (0, -1, 7), (1, -1, 5), (-2, 0, 4), (-1, 0, 6), (0, 0, 7), (1, 0, 5), (2, 0, 3), (-1, 1, 4), (0, 1, 5), (1, 1, 3), (0, 2, 3)):
                t.punto(x + 382 + a, yy + 5 + b, S.ORO + k)
        t.linea(x, yy + 16, x + 424, yy + 16, RIGA)
    yy = y + 16 + 14 * 23 + 6
    for r, s in enumerate(("A  CON LE REGOLE DI VOLO CAMBIATE: NON CONTA PER GLI OBIETTIVI", "R  RIPRESO DA UN REPLAY: ORE A PARTE, NON CONTA    T  GIUDICATO AL TAVOLO LUMINOSO", "LA STELLA: IN QUEL VOLO È STATO PRESO UN OBIETTIVO")):
        testo(t, f, x, yy + r * 12, s, GRIGIO)
    # la riga scelta, aperta
    yy += 44
    t.cornice(x, yy, 425, 44, GRIGIO)
    testo(t, f, x + 8, yy + 6, "SORTITA 31, OCCHIO SPENTO: PRESO «ANTENNE MUTE», ORO. NASTRO PRESENTE.", NERO)
    testo(t, f, x + 8, yy + 18, "GUERRA LIMITATA, AVVERSARIO DI LINEA. EMISSIONI: NESSUNA. ARMI: 2 KAB-500L.", NERO)
    testo(t, f, x + 8, yy + 30, "VERSIONE 1.8.0, REGOLE STANDARD.", GRIGIO)
    return t, P.costruisci_carta()


# ---------------------------------------------------------------- 3. statistiche

def statistiche(radice, f):
    rng = np.random.default_rng(3)
    t = quaderno(f, rng, 1, "SINISTRA E DESTRA: SEZIONE   1–3: FOGLIO   F: FILTRO   SU E GIÙ: RIGA   INVIO: LE SORTITE DI QUELLA RIGA   ESC: ORDINI")
    x, y = SX + 14, ALTO + 12
    titolo(t, f, x, y, "ARMI", "TUTTE LE SORTITE, REGOLE STANDARD")
    cx = x
    for i, n in enumerate(("1 VOLO E MEZZO", "2 MISSIONI", "3 ARMI E AVVERSARI")):
        w = f["gost_b7"].misura(n) + 14
        t.cornice(cx, y + 25, w, 14, NERO if i == 2 else P.GRAFITE + 2)
        testo(t, f, cx + 7, y + 29, n, NERO if i == 2 else GRIGIO)
        if i == 2:
            B._matita(t, cx + 2, y + 40, cx + w - 3, y + 40, ROSSO, 14)
        cx += w + 5
    y += 52
    testo(t, f, x, y, "ARMA", GRIGIO), testo(t, f, x + 132, y, "SGANCIATE", GRIGIO, "destra"), testo(t, f, x + 142, y, "A SEGNO", GRIGIO)
    testo(t, f, x + 356, y, "SCARTO MEDIANO", GRIGIO, "destra"), testo(t, f, x + 424, y, "IL MIGLIORE", GRIGIO, "destra")
    t.linea(x, y + 11, x + 424, y + 11, NERO)
    armi = [("KAB-500L", 21, 18, 3.1, 0.6), ("KAB-1500L", 4, 3, 4.4, 1.9), ("KAB-500Kr", 6, 5, 2.8, 1.1), ("Kh-29T", 5, 4, 2.2, 0.9), ("Kh-58", 3, 2, 7.5, 5.2), ("FAB-250 M-62", 12, 4, 31.0, 8.4),
            ("BetAB-500ShP", 4, 4, 14.2, 6.0), ("R-73", 3, 1, None, None), ("R-27R", 1, 0, None, None)]
    for r, (n, a, b, sc, me) in enumerate(armi):
        yy = y + 18 + r * 20
        testo(t, f, x, yy, n), testo(t, f, x + 132, yy, str(a), NERO, "destra")
        w = round(a / 21 * 92)                            # la cornice sono le sganciate, il pieno quelle a segno: stessa scala
        t.cornice(x + 142, yy - 2, w + 2, 11, P.GRAFITE + 1)
        barra(t, x + 143, yy - 1, round(b / 21 * 92), 9, BLU, P.MATITA_BLU + 3)
        testo(t, f, x + 142 + w + 8, yy, f"{b}", NERO)
        testo(t, f, x + 356, yy, f"{sc:.1f} M".replace(".", ",") if sc else "—", NERO if sc else GRIGIO, "destra")
        testo(t, f, x + 424, yy, f"{me:.1f} M".replace(".", ",") if me else "—", NERO if me else GRIGIO, "destra")
        t.linea(x, yy + 13, x + 424, yy + 13, RIGA)
    yy = y + 18 + 9 * 20 + 2
    testo(t, f, x, yy, "CORNICE: SGANCIATE. PIENO: A SEGNO. LO SCARTO È LA DISTANZA DAL PUNTO DI MIRA.", GRIGIO)
    # il cannone e le contromisure
    yy += 20
    testo(t, f, x, yy, "CANNONE GSH-301", NERO), testo(t, f, x + 218, yy, "CONTROMISURE", NERO)
    t.linea(x, yy + 11, x + 206, yy + 11, NERO), t.linea(x + 218, yy + 11, x + 424, yy + 11, NERO)
    for r, (a, b, c_, d) in enumerate((("COLPI", "186", "BENGALA", "34"), ("RAFFICHE", "9", "CHAFF", "22"), ("SUL BERSAGLIO", "41", "MISSILI SEDOTTI", "3"), ("RAFFICHE VISTE DA TERRA", "4", "AGGANCI ROTTI", "5"), ("SPORTELLO APERTO", "0:52", "AVVISI FALSI", "2"))):
        q = yy + 17 + r * 14
        testo(t, f, x, q, a), testo(t, f, x + 206, q, b, NERO, "destra"), testo(t, f, x + 218, q, c_), testo(t, f, x + 424, q, d, NERO, "destra")
        t.linea(x, q + 10, x + 206, q + 10, RIGA), t.linea(x + 218, q + 10, x + 424, q + 10, RIGA)
    yy += 100
    testo(t, f, x, yy, "RIPORTATE A CASA: 38 ARMI SU 97 IMBARCATE.", NERO)
    B._matita(t, x, yy + 10, x + 214, yy + 10, ROSSO, 13)
    # pagina destra: gli avversari
    x, y = DX + 16, ALTO + 12
    titolo(t, f, x, y, "AVVERSARI", "QUANTO CI HANNO VISTO")
    y += 28
    testo(t, f, x, y, "RADAR", GRIGIO), testo(t, f, x + 148, y, "SORTITE", GRIGIO, "destra"), testo(t, f, x + 158, y, "TEMPO IN TRACCIA", GRIGIO), testo(t, f, x + 424, y, "PIÙ VICINO, MAI VISTI", GRIGIO, "destra")
    t.linea(x, y + 11, x + 424, y + 11, NERO)
    radar = [("AN/TPS-43E", 22, 318, 14.2), ("AN/APY-2 (E-3)", 24, 201, 88.0), ("AN/MPQ-50 PAR", 17, 122, 11.6), ("GRS 3100", 12, 64, 18.9), ("AN/MPQ-57 HPI", 17, 48, 9.7), ("AN/MPQ-55 CWAR", 17, 31, 6.1), ("APG-63 (F-15)", 9, 22, 7.4), ("AN/MPQ-53", 3, 0, 31.5)]
    for r, (n, s, tr, d) in enumerate(radar):
        yy = y + 18 + r * 20
        testo(t, f, x, yy, n), testo(t, f, x + 148, yy, str(s), NERO, "destra")
        w = round(tr / 318 * 130)
        barra(t, x + 158, yy - 1, w, 9, ROSSO, P.MATITA_ROSSA + 3)
        testo(t, f, x + 158 + w + 6, yy, ms(tr) if tr else "MAI", NERO if tr else GRIGIO)
        testo(t, f, x + 424, yy, f"{d:.1f} KM".replace(".", ","), NERO, "destra")
        t.linea(x, yy + 13, x + 424, yy + 13, RIGA)
    yy = y + 18 + 8 * 20 + 2
    testo(t, f, x, yy, "PIÙ VICINO, MAI VISTI: LA DISTANZA MINIMA IN UNA SORTITA SENZA TRACCIA DA QUEL RADAR.", GRIGIO)
    yy += 22
    testo(t, f, x, yy, "CHI HA SPARATO AL PRIZRAK", NERO)
    t.linea(x, yy + 11, x + 424, yy + 11, NERO)
    for r, (a, b, c_, d) in enumerate((("MIM-23B I-HAWK", "5 lanci", "nessuno a segno", "PORTA APERTA"), ("AIM-7M", "3 lanci", "1 vicino, danni", "CINTURA NORD"), ("AIM-9M", "2 lanci", "sedotti dai bengala", "LAUDA"), ("35 mm KDA (Gepard)", "4 raffiche", "nessuna a segno", "COLONNA DI HERSFELD"))):
        q = yy + 17 + r * 14
        testo(t, f, x, q, a), testo(t, f, x + 122, q, b.upper()), testo(t, f, x + 190, q, c_.upper()), testo(t, f, x + 424, q, d, GRIGIO, "destra")
        t.linea(x, q + 10, x + 424, q + 10, RIGA)
    yy += 88
    testo(t, f, x, yy, "CHE COSA SANNO DI NOI, DOPO 24 MISSIONI", NERO)
    t.linea(x, yy + 11, x + 424, yy + 11, NERO)
    neg = [("PIENA", 11), ("DUBBI", 7), ("SOSPETTO", 4), ("ATTRIBUITA", 2), ("CRISI", 0)]
    for r, (n, v) in enumerate(neg):
        q = yy + 18 + r * 15
        testo(t, f, x + 60, q, n, NERO, "destra")
        barra(t, x + 68, q - 1, v * 24, 9, BLU, P.MATITA_BLU + 3)
        testo(t, f, x + 68 + v * 24 + 6, q, str(v), NERO if v else GRIGIO)
    t.linea(x + 67, yy + 14, x + 67, yy + 18 + 5 * 15 - 4, NERO)
    return t, P.costruisci_carta()


# ---------------------------------------------------------------- 4. telemetria

def volo_finto(seme, durata):
    """Una sortita inventata, campionata ogni 5 s come la direbbe la telemetria del gioco (che è a 1 Hz)."""
    r = np.random.default_rng(seme)
    s = np.linspace(0, 1, durata // 5)
    liscio = lambda n, k: np.convolve(r.normal(0, 1, n + 4 * k), np.hanning(2 * k + 1) / k, "same")[2 * k:2 * k + n]  # noqa: E731
    n = len(s)
    suolo = 330 + 130 * np.sin(s * 9 + seme) * np.sin(s * 3.1) + 26 * liscio(n, 9) + 9 * liscio(n, 3)
    agl = np.interp(s, [0, .02, .07, .16, .26, .32, .44, .47, .50, .55, .70, .78, .90, .97, .985, 1], [0, 0, 900, 1500, 1200, 220, 170, 900, 1000, 210, 200, 900, 1300, 350, 0, 0]) * (1 + 0.05 * liscio(n, 5))
    ias = np.interp(s, [0, .015, .06, .2, .32, .45, .5, .58, .8, .93, .985, 1], [0, 270, 560, 700, 840, 830, 760, 880, 740, 520, 260, 0]) + 7 * liscio(n, 6)
    nz = 1 + 0.13 * liscio(n, 2) + 1.7 * np.exp(-((s - .462) / .004) ** 2) + 2.5 * np.exp(-((s - .505) / .006) ** 2) - 0.7 * np.exp(-((s - .478) / .006) ** 2)
    return s * durata, suolo, suolo + np.maximum(agl, 0), np.maximum(ias, 0), nz


def telemetria(radice, f):
    rng = np.random.default_rng(4)
    t = quaderno(f, rng, 2, "SINISTRA E DESTRA: CURSORE   SU E GIÙ: EVENTO   ROTELLA: SCALA DEL TEMPO   C: CONFRONTA   R: RIVEDE DA QUI   E: SCRIVE IL CSV   ESC: LIBRETTO")
    x, y = SX + 14, ALTO + 12
    testo(t, f, x, y, "SORTITA 31, OCCHIO SPENTO", NERO, car="gost_a14")
    t.linea(x, y + 18, x + 424, y + 18, NERO)
    x0, x1 = x + 34, DX + 252                             # i grafici passano sopra la cucitura: stesso asse del tempo per tutti
    ta, su, za, va, ga = volo_finto(11, 3012)
    tb, _, zb, vb, gb = volo_finto(5, 2741)
    px = lambda s: x0 + s / 3012 * (x1 - x0)              # noqa: E731
    cur = 1521.0
    # la legenda delle due sortite, coi segni accanto al nome
    ly = y + 26
    for lx, c, n in ((x0, ROSSO, "31 OCCHIO SPENTO"), (x0 + 150, BLU, "30 CINTURA NORD, A CONFRONTO")):
        t.riempi(lx, ly + 2, 14, 2, c)
        testo(t, f, lx + 20, ly, n)
    eventi = [(188, "DECOLLO"), (905, "CONFINE"), (1392, "BAIE"), (1449, "SGANCIO 1"), (1530, "SGANCIO 2"), (2130, "CONFINE"), (2951, "TOCCA")]
    fasce = [("QUOTA, M", 0, 2000, (0, 500, 1000, 1500, 2000), za, zb, 104), ("VELOCITÀ INDICATA, KM/H", 0, 1000, (0, 250, 500, 750, 1000), va, vb, 82), ("FATTORE DI CARICO, G", -1, 5, (-1, 1, 3, 5), ga, gb, 66)]
    yy = y + 58
    cima = yy
    for s, n in eventi:                                   # i nomi degli eventi in due file, perché non si tocchino
        k = {"BAIE": 1, "SGANCIO 2": 1}.get(n, 0)
        testo(t, f, int(px(s)), y + 38 + 9 * k, n, GRIGIO, "destra" if n in ("BAIE",) else "centro" if n != "SGANCIO 2" else "sinistra")
    for nome, lo, hi, tacche, a, b, h in fasce:
        fy = lambda v: yy + h - 1 - (np.clip(v, lo, hi) - lo) / (hi - lo) * (h - 1)  # noqa: E731,B023
        for v in tacche:
            t.linea(x0, round(fy(v)), x1, round(fy(v)), P.FOGLIO + 8 if v != lo else GRIGIO)
            testo(t, f, x0 - 5, round(fy(v)) - 3, str(v), GRIGIO, "destra")
        if nome.startswith("QUOTA"):                      # il suolo: grafite piena sotto la rotta
            for q in range(x0, x1):
                v = np.interp((q - x0) / (x1 - x0) * 3012, ta, su)
                for r in range(round(fy(v)), yy + h):
                    t.punto(q, r, P.FOGLIO + 6 if BAYER4[r % 4, q % 4] < 10 else P.FOGLIO + 9)
        for tt, v, c in ((tb, b, BLU), (ta, a, ROSSO)):
            pt = [(round(px(q)), round(fy(w))) for q, w in zip(tt, v)]
            t.spezzata(pt, c), t.spezzata([(q, r + 1) for q, r in pt], c)
        testo(t, f, x0 + 4, yy + 3, nome, NERO)
        yy += h + 10
    # chi ci vede: una striscia per sortita
    testo(t, f, x0 + 4, yy, "IN TRACCIA A UN RADAR", NERO)
    for r, (c, ch, pezzi, n) in enumerate(((ROSSO, P.MATITA_ROSSA + 3, [], "31"), (BLU, P.MATITA_BLU + 3, [(1310, 1331), (1602, 1629)], "30"))):
        q = yy + 13 + r * 13
        t.cornice(x0, q, x1 - x0, 10, P.GRAFITE + 2)
        testo(t, f, x0 - 5, q + 2, n, GRIGIO, "destra")
        for a, b in pezzi:
            barra(t, round(px(a)), q + 1, round(px(b) - px(a)) + 1, 8, c, ch)
        if not pezzi:
            testo(t, f, (x0 + x1) // 2 + 60, q + 2, "MAI", GRIGIO, "centro")
    fondo = yy + 40
    for m in range(0, 51, 10):
        q = round(px(m * 60))
        t.linea(q, fondo, q, fondo + 3, GRIGIO)
        testo(t, f, q, fondo + 6, f"{m} MIN", GRIGIO, "centro")
    t.linea(x0, fondo, x1, fondo, GRIGIO)
    for s, _ in eventi:
        for q in range(cima, fondo, 4):
            t.punto(round(px(s)), q, P.GRAFITE + 1)
    for q in range(cima - 4, fondo + 1):
        t.punto(round(px(cur)), q, NERO)
    # a destra: i numeri al cursore, poi l'intera sortita
    x, y = DX + 268, ALTO + 12
    testo(t, f, x, y + 4, "AL CURSORE", NERO, car="gost_b10"), testo(t, f, x + 172, y + 6, "25:21", NERO, "destra")
    t.linea(x, y + 18, x + 172, y + 18, NERO)
    testo(t, f, x + 118, y + 24, "31", ROSSO, "destra"), testo(t, f, x + 172, y + 24, "30", BLU, "destra")
    v = lambda q, tt, d=0: f"{np.interp(cur, tt, q):.{d}f}".replace(".", ",")  # noqa: E731
    righe = [("QUOTA, M", v(za, ta), v(zb, tb)), ("SUL SUOLO, M", v(za - su, ta), "—"), ("VELOCITÀ, KM/H", v(va, ta), v(vb, tb)), ("MACH", "0,68", "0,72"), ("CARICO, G", v(ga, ta, 1), v(gb, tb, 1)), ("INCIDENZA, °", "4,1", "3,0"), ("PRUA, °", "212", "168"), ("GIRI, %", "91", "88"), ("CARBURANTE, KG", "3 940", "3 610"), ("RADAR IN TRACCIA", "0", "0"), ("MISSILI IN ARRIVO", "0", "0")]
    for r, (n, a, b) in enumerate(righe):
        q = y + 36 + r * 14
        testo(t, f, x, q, n), testo(t, f, x + 118, q, a, NERO, "destra"), testo(t, f, x + 172, q, b, NERO, "destra")
        t.linea(x, q + 10, x + 172, q + 10, RIGA)
    y += 210
    testo(t, f, x, y, "TUTTA LA SORTITA", NERO, car="gost_b10")
    t.linea(x, y + 14, x + 172, y + 14, NERO)
    for r, (n, a, b) in enumerate((("DURATA", "50:12", "45:41"), ("PERCORSI, KM", "512", "468"), ("SUL SUOLO, MEDIA", "588", "611"), ("SUL SUOLO, MINIMA", "139", "126"), ("SOTTO 300 M", "18:20", "16:02"), ("SOTTO 150 M", "2:05", "3:11"), ("VELOCITÀ MASSIMA", "905", "921"), ("CARICO MASSIMO, G", "3,4", "3,9"), ("IN TRACCIA", "MAI", "0:48"), ("EMISSIONI", "MAI", "0:12"), ("AL RIENTRO, KG", "1 420", "1 105"))):
        q = y + 20 + r * 14
        testo(t, f, x, q, n), testo(t, f, x + 118, q, a, NERO, "destra"), testo(t, f, x + 172, q, b, NERO, "destra")
        t.linea(x, q + 10, x + 172, q + 10, RIGA)
    y += 188
    testo(t, f, x, y, "ALTRI FOGLI", GRIGIO)
    for r, s in enumerate(("ASSETTO: ROLLIO, BECCHEGGIO", "MOTORI: GIRI, CARBURANTE", "ESPOSIZIONE: RADAR UNO PER UNO")):
        testo(t, f, x, y + 13 + r * 11, s, NERO)
    return t, P.costruisci_carta()


# ---------------------------------------------------------------- 5. obiettivi

def obiettivi(radice, f):
    rng = np.random.default_rng(5)
    t = quaderno(f, rng, 3, "FRECCE: SCEGLIE   PAG SU E GIÙ: CATEGORIA   F: TUTTI, PRESI, DA PRENDERE   INVIO: LA SORTITA IN CUI È STATO PRESO   ESC: ORDINI")
    x, y = SX + 14, ALTO + 12
    titolo(t, f, x, y, "OBIETTIVI", "23 PRESI SU 184")
    cat = [("TUTTI", 23, 184), ("OMBRA", 4, 21), ("NEGABILITÀ", 2, 14), ("RICOGNIZIONE", 3, 24), ("VOLO", 3, 18), ("ROTTA", 2, 13), ("ARMI", 2, 20), ("CASA", 3, 19), ("ADDESTRAMENTO", 1, 13), ("ORDINI", 0, 10), ("MONDO", 1, 15), ("REPARTO", 2, 17)]
    for i, (n, a, b) in enumerate(cat):
        q = y + 30 + i * 26
        if i == 0:
            for o in (0, 1):
                B._matita(t, x - 6 + o, q - 3, x - 6 + o, q + 16, ROSSO, 14)
        testo(t, f, x, q, n, NERO), testo(t, f, x + 104, q, f"{a}/{b}", GRIGIO, "destra")
        t.cornice(x, q + 10, 105, 5, P.GRAFITE + 2)
        barra(t, x + 1, q + 11, round(103 * a / b), 3, BLU, P.MATITA_BLU + 3)
    testo(t, f, x, y + 352, "ORDINE", GRIGIO), testo(t, f, x, y + 364, "PRIMA I PIÙ VICINI")
    testo(t, f, x, y + 384, "NASCOSTI", GRIGIO), testo(t, f, x, y + 396, "1 PRESO SU 20")
    # chiave: (grado in mostra, quanto ne è fatto)
    presi = {"mai_stato_qui": (0, 1), "antenne_mute": (3, 1), "nessuno_chiede": (2, .6), "prima_pagina": (0, 0), "interprete": (1, 1), "gomma_e_aria": (2, .75), "cinque_su_cinque": (0, 1),
             "fascicolo_smentito": (0, 1), "passo_lieve": (2, .8), "raso_terra": (1, 1), "al_minuto": (1, 1), "il_fix": (1, 1), "uno_basta": (1, 1), "tutto_a_casa": (2, .4), "aggancio_pulito": (2, .6),
             "di_nuovo_a_casa": (2, 1), "cinque_in_pagella": (1, .33), "lavagna": (1, 1), "ricevuto_eseguo": (1, 0), "luna_nuova": (2, .4), "fra_i_temporali": (0, 0), "ore_di_volo": (2, .22),
             "libretto_pieno": (2, .62), "te_del_ritorno": (0, 0), "buonasera_torre": (0, 1), "sotto_il_crinale": (2, .6)}
    griglia = ["antenne_mute", "mai_stato_qui", "passo_lieve", "gomma_e_aria", "cinque_su_cinque", "interprete", "uno_basta", "libretto_pieno", "nessuno_chiede", "aggancio_pulito",
               "sotto_il_crinale", "raso_terra", "al_minuto", "il_fix", "di_nuovo_a_casa", "lavagna", "buonasera_torre", "fascicolo_smentito", "tutto_a_casa", "luna_nuova", "?mondo",
               "cinque_in_pagella", "ore_di_volo", "te_del_ritorno", "ricevuto_eseguo", "fra_i_temporali", "prima_pagina", "?casa"]
    # la griglia: quattro colonne a sinistra della cucitura, quattro a destra
    colonne = [x + 124 + i * 77 for i in range(4)] + [DX + 14 + i * 77 for i in range(3)]
    for i, k in enumerate(griglia):
        gx, gy = colonne[i % 7], ALTO + 44 + (i // 7) * 104
        if k[0] == "?":
            S.posa(t, gx + 12, gy, S.nascosto(k[1:]), P.FOGLIO + 9)
            nome, stato = "NASCOSTO", k[1:].upper()
        else:
            v, (g, q) = VOCI[k], presi[k]
            pix = icona(k, g)
            S.posa(t, gx + 12, gy, pix if q >= 1 else S.a_matita(pix, q), P.FOGLIO + (7 if q >= 1 else 9))
            nome, stato = v[1].upper(), GRADI[g]
            if 0 < q < 1:
                stato = f"{GRADI[g]}, {round(q * 100)} %"
            elif q == 0:
                stato = "DA PRENDERE"
        righe = capo(f, nome, 68)
        for r, s in enumerate(righe):
            testo(t, f, gx + 36, gy + 54 + r * 9, s, NERO if k[0] != "?" else GRIGIO, "centro")
        testo(t, f, gx + 36, gy + 55 + len(righe) * 9, stato, GRIGIO, "centro")
        if i == 0:
            for a, b, c, d in ((4, -5, 68, -5), (68, -5, 68, 52), (68, 52, 4, 52), (4, 52, 4, -5)):
                for o in (0, 1):
                    B._matita(t, gx + a + o, gy + b + o, gx + c + o, gy + d + o, ROSSO, 13 - 4 * o)
    # la scheda di quello scelto
    x, y, w = DX + 258, ALTO + 12, 184
    t.linea(x - 10, y, x - 10, y + 454, RIGA)
    S.posa(t, x + 44, y + 2, np.kron(icona("antenne_mute"), np.ones((2, 2), np.uint8)), P.FOGLIO + 7)
    testo(t, f, x + w // 2, y + 108, "ANTENNE MUTE", NERO, "centro", "gost_a14")
    testo(t, f, x + w // 2, y + 128, "OMBRA · ORO, 3° GRADO SU 3", GRIGIO, "centro")
    q = y + 146
    for r in capo(f, "Missioni riuscite con almeno 5 minuti oltre il confine e nessuna emissione: né radar, né interrogatore, né radioaltimetro, né doppler.".upper(), w):
        testo(t, f, x, q, r)
        q += 11
    q += 8
    for i, (n, a, s) in enumerate((("BRONZO", 1, "SORTITA 9"), ("ARGENTO", 5, "SORTITA 22"), ("ORO", 12, "SORTITA 31"))):
        base = (S.BRONZO, S.ARGENTO, S.ORO)[i]              # il grado: una borchia del suo metallo
        t.disco(x + 5, q + 4, 5, P.NERI), t.disco(x + 5, q + 4, 4, base + 4), t.disco(x + 4, q + 3, 2, base + 6), t.punto(x + 3, q + 2, base + 7)
        testo(t, f, x + 16, q + 1, n), testo(t, f, x + 80, q + 1, str(a), NERO, "destra"), testo(t, f, x + w, q + 1, s, GRIGIO, "destra")
        t.linea(x, q + 12, x + w, q + 12, RIGA)
        q += 17
    q += 4
    testo(t, f, x, q, "PRESO", GRIGIO), testo(t, f, x + w, q, "ORDINE № 11, 17.10.86", NERO, "destra")
    testo(t, f, x, q + 12, "IL NASTRO", GRIGIO), testo(t, f, x + w, q + 12, "PRESENTE", NERO, "destra")
    q += 34
    testo(t, f, x, q, "I PIÙ VICINI", NERO)
    t.linea(x, q + 11, x + w, q + 11, NERO)
    for i, (k, s) in enumerate((("passo_lieve", "12 TOCCHI LIEVI SU 15"), ("gomma_e_aria", "3 ESCHE SU 4"), ("libretto_pieno", "31 SORTITE SU 50"))):
        g, fatto = presi[k]
        S.posa(t, x, q + 16 + i * 52, S.a_matita(icona(k, g), fatto), P.FOGLIO + 9)
        testo(t, f, x + 56, q + 30 + i * 52, VOCI[k][1].upper()), testo(t, f, x + 56, q + 42 + i * 52, s, GRIGIO)
    return t, P.costruisci_carta()


# ---------------------------------------------------------------- 6. la notifica sul tavolo

def in_indici(percorso, pal):
    """Un'istantanea vera del gioco, riportata agli indici di `pal`: ogni suo colore deve esserci."""
    im = np.array(Image.open(percorso).convert("RGB"))
    dove = {}
    for i, c in enumerate(pal):
        dove.setdefault(tuple(int(v) for v in c), i)
    colori, inv = np.unique(im.reshape(-1, 3), axis=0, return_inverse=True)
    mappa = np.array([dove[tuple(int(v) for v in c)] for c in colori], np.uint8)
    return mappa[inv.reshape(-1)].reshape(im.shape[:2])


def cartoncino(t, f, rng, x, y, chiave, grado, nome, riga, perche):
    """Il cartoncino con la spilla appuntata, 146×150: sta nel margine del tavolo, non copre il debriefing."""
    w, h = 146, 150
    Z.foglio(t, x, y, w, h, 13, rng)
    t.cornice(x + 4, y + 4, w - 8, h - 8, P.FOGLIO + 7)
    spillina(t, x + 49, y + 12, chiave, grado)
    testo(t, f, x + w // 2, y + 68, nome, NERO, "centro", "gost_b10")
    testo(t, f, x + w // 2, y + 82, riga, GRIGIO, "centro")
    for r, s in enumerate(capo(f, perche.upper(), w - 20)):
        testo(t, f, x + w // 2, y + 98 + r * 10, s, NERO, "centro")


def notifica(radice, f):
    rng = np.random.default_rng(6)
    pal = P.costruisci_carta()
    t = Tela(L, A, sfondo=P.LEGNO + 6)
    Z.legno(t, rng)
    t.pix[28:508, 160:800] = in_indici(os.path.join(radice, "docs", "immagini", "occhio_della_rhon_debriefing.png"), pal)
    cartoncino(t, f, rng, 807, 40, "gomma_e_aria", 1, "GOMMA E ARIA", "RICOGNIZIONE, BRONZO", "La prima esca riconosciuta e detta")
    cartoncino(t, f, rng, 807, 204, "fascicolo_smentito", 0, "FASCICOLO SMENTITO", "RICOGNIZIONE, SINGOLO", "Una riga del fascicolo smentita da ciò che avete riportato")
    testo(t, f, 880, 366, "L: IL LIBRETTO", P.FOGLIO + 6, "centro")
    for r, s in enumerate(("BOZZETTO: IL", "DEBRIEFING AL", "CENTRO È", "UN'ISTANTANEA", "VERA, I CARTONCINI", "SONO DISEGNATI")):
        testo(t, f, 80, 40 + r * 11, s, P.FOGLIO + 6, "centro")
    return t, pal


# ---------------------------------------------------------------- 7. il segno in volo (spento di serie)

def segno_in_volo(radice, f):
    """Sopra l'istantanea vera della cabina: un cartellino di carta nell'angolo in alto a destra, fuori da HUD e strumenti."""
    im = Image.open(os.path.join(radice, "docs", "immagini", "tela_960", "cabina_frontale_giorno.png"))
    pal = np.array(im.getpalette(), np.uint8).reshape(-1, 3)
    t = Tela(L, A)
    t.pix[:] = np.array(im)
    crema, scuro = P.NERI + 7, P.NERI
    x, y, w = 806, 8, 146
    for b in range(26):
        for a in range(w):
            t.punto(x + a, y + b, P.NERI + (2 if BAYER4[(y + b) % 4, (x + a) % 4] < 6 else 1))
    t.cornice(x, y, w, 26, P.NERI + 4)
    m = S.FORMA["ombra"][::3, ::3]
    for b, a in zip(*np.nonzero(m)):                      # solo la forma della categoria, senza metalli: nella scena quei colori non ci sono
        orlo = not m[max(b - 1, 0):b + 2, max(a - 1, 0):a + 2].all() or a in (0, 15) or b in (0, 15)
        t.punto(x + 5 + a, y + 5 + b, crema if orlo else scuro)
    testo(t, f, x + 28, y + 5, "ANTENNE MUTE", crema)
    testo(t, f, x + 28, y + 15, "SE FINISCE COSÌ", P.NERI + 6)
    t.riempi(x, 37, w, 11, scuro)
    testo(t, f, x + 5, 39, "BOZZETTO SU UN'ISTANTANEA", P.NERI + 6)
    return t, [tuple(int(v) for v in c) for c in pal]


def main():
    radice = sys.argv[1]
    f = caratteri.tutti()
    tutti = {"foglio_icone": foglio_icone, "libretto": libretto, "statistiche": statistiche, "telemetria": telemetria, "obiettivi": obiettivi, "notifica": notifica, "segno_in_volo": segno_in_volo}
    uscita = os.path.join(radice, "docs", "immagini", "obiettivi")
    os.makedirs(uscita, exist_ok=True)
    for nome in sys.argv[2:] or tutti:
        t, pal = tutti[nome](radice, f)
        t.salva(os.path.join(uscita, nome + ".png"), pal)
        print("scritto", nome, t.l, "×", t.a, "colori usati:", len(np.unique(t.pix)))


if __name__ == "__main__":
    main()
