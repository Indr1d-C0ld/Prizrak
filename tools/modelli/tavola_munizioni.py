"""La tavola delle munizioni del GSh-301: quattro cartucce da 30 × 165 di profilo, in scala. Dossier 21 §1.3.

Lunghezze, masse e marcatura della OFZ vengono dalle fonti; i profili dei proietti e i colori delle altre sono STIMA, e sulla tavola è scritto.
Uso, dalla radice del progetto:  python3 -I tools/modelli/tavola_munizioni.py .
"""
import os
import sys

import numpy as np

import anteprime as A
import caratteri
import palette as P
from tela import Tela

PX_MM = 1.65
LUNGO = 284.0


def bossolo(x):
    """Il raggio del bossolo in mm, da 0 al fondello a 165 alla bocca. La sagoma: STIMA."""
    if x < 3.0:
        return 23.0
    if x < 7.0:
        return 20.5
    if x < 125.0:
        return 22.0 - 2.0 * x / 125.0
    if x < 140.0:
        return 20.0 - 3.8 * (x - 125.0) / 15.0
    return 16.2


def proietto(x, punta):
    """Il raggio del proietto da 165 a 284 mm. punta: «spoletta» tronca, «ogiva» con cappuccio, «perforante» più affilata."""
    if x < 176.0:
        return 15.6 if x > 168.0 else 15.0
    inizio, fine, r_fine = {"spoletta": (215.0, 284.0, 7.0), "ogiva": (205.0, 284.0, 2.5), "perforante": (195.0, 284.0, 1.5)}[punta]
    if x < inizio:
        return 15.0
    f = (x - inizio) / (fine - inizio)
    return r_fine + (15.0 - r_fine) * (1.0 - f * f)


def disegna(tela, x0, y0, punta, colori):
    """Una cartuccia col fondello a x0 e l'asse a y0; colori: funzione x → rampa di tre indici, dal chiaro allo scuro."""
    for px in range(int(LUNGO * PX_MM)):
        x = px / PX_MM
        r = bossolo(x) if x < 165.0 else proietto(x, punta)
        ri = int(round(r * PX_MM))
        rampa = colori(x)
        for dy in range(-ri, ri + 1):
            q = dy / max(ri, 1)
            tela.pix[y0 + dy, x0 + px] = rampa[0 if -0.75 < q < -0.1 else 2 if q > 0.45 else 1]


def rampa(nome, a, b, c):
    return tuple(P.indice(nome, g) for g in (a, b, c))


def genera(radice):
    f = caratteri.tutti()
    pal = P.costruisci("giorno")
    T = P.tab()
    FONDO, LINEA, TENUE = int(T[5, 3]), int(T[5, 15]), int(T[5, 10])
    tela = Tela(sfondo=FONDO)
    b7, fos = f["gost_b7"], f["fosforo_5x7"]
    A.scrivi(fos, tela, 8, 7, "CARTUCCE DEL GSH-301 - 30 X 165 MM - IN SCALA", P.HUD + 6)
    A.scrivi(fos, tela, 632, 7, "1 MM = 1,65 PX", P.HUD + 6, allinea="destra")

    ottone = rampa("sabbia", 12, 9, 6)
    nero = rampa("grigio scuro", 5, 3, 2)
    grigio = rampa("grigio chiaro", 9, 7, 5)
    grigio_s = rampa("grigio scuro", 9, 7, 5)
    rosso = (P.FUOCO + 7, P.FUOCO + 8, P.FUOCO + 9)
    viola = (P.ROSSI + 2, P.ROSSI + 1, P.ROSSI)
    def ofz(x):
        if x < 165.0: return ottone
        if x < 168.0 or 176.0 <= x < 181.0: return rosso if x >= 176.0 else ottone
        if x < 176.0: return ottone
        if x > 274.0: return viola
        if x > 250.0: return grigio
        return nero
    def corpo(x_spol, testa, resto):
        def c(x):
            if x < 165.0: return ottone
            if x < 176.0: return ottone
            return testa if x > x_spol else resto
        return c
    righe = [
        ("OFZ-30-GSH", "ALTO ESPLOSIVO INCENDIARIO", "389-390 G - CARTUCCIA 832-833 G. BRUNITO, FASCIA ROSSA, PUNTA ROSSO-VIOLA [M]", "spoletta", ofz),
        ("OFZT-30-GSH", "COME SOPRA, TRACCIANTE", "CIRCA 390 G. COLORI NON TROVATI: GRIGIO DI RIPIEGO", "spoletta", corpo(250.0, grigio, grigio_s)),
        ("BR-30-GSH", "PERFORANTE ESPLOSIVO", "FINO A 400 G. COLORI E PUNTA NON TROVATI: STIMA", "ogiva", corpo(400.0, grigio, grigio_s)),
        ("AP-T (9A4511)", "PERFORANTE TRACCIANTE", "400-403 G - CARTUCCIA 844-845 G. COLORI E PUNTA NON TROVATI: STIMA", "perforante", corpo(400.0, grigio, grigio_s)),
    ]
    x0, y = 160, 62
    for nome, tipo, nota, punta, col in righe:
        A.scrivi(fos, tela, 8, y - 16, nome, P.HUD + 6)
        A.scrivi(b7, tela, 8, y - 4, tipo, LINEA)
        disegna(tela, x0, y, punta, col)
        A.scrivi(b7, tela, x0, y + 40, nota, TENUE)
        y += 96
    # il righello, sotto l'ultima
    yr = 425
    tela.linea(x0, yr, x0 + int(LUNGO * PX_MM), yr, LINEA)
    for mm, testo in ((0, "0"), (165, "165 BOSSOLO"), (284, "284 MM")):
        px = x0 + int(mm * PX_MM)
        tela.linea(px, yr - 3, px, yr + 3, LINEA)
        A.scrivi(b7, tela, px, yr + 6, testo, LINEA, allinea="destra" if mm == 284 else "sinistra")
    for i, testo in enumerate(("NASTRO: DI SOLITO 2 OFZ E 1 BR, COME SUL GSH-6-30; NIENTE TRACCIANTI, PER NON TRADIRSI. CIRCA 15 COLPI A RAFFICA, 150 IN TUTTO.",
                               "CALIBRO, LUNGHEZZA E MASSE: DOSSIER 21 PAR. 1.3 [M]. SAGOMA DEL BOSSOLO E DEI PROIETTI: STIMA [B].")):
        A.scrivi(b7, tela, 8, 450 + i * 12, testo, TENUE)
    out = os.path.join(radice, "tavole", "modelli")
    tela.salva(os.path.join(out, "munizioni_30x165.png"), pal, os.path.join(out, "anteprime_2x", "munizioni_30x165.png"))


if __name__ == "__main__":
    genera(os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "."))
