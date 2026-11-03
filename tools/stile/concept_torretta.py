"""Tavole di concept della torretta ottica e laser (docs/02_concept_torretta_ottica.md §10)."""
import os

import numpy as np

import palette as P
import torretta as T
from tela import Tela

CHIARO, MEDIO, SCURO = P.NERI + 7, P.NERI + 5, P.NERI + 3


def _ingrandisci(img, k):
    return np.repeat(np.repeat(img, k, 0), k, 1)


def _testata(t, f, titolo):
    f["gost_a14"].disegna(t, 8, 6, titolo, CHIARO)
    f["gost_b7"].disegna(t, 632, 10, "PRIZRAK · CONCEPT DELLA TORRETTA", MEDIO, allinea="destra")
    t.linea(8, 24, 631, 24, SCURO)


def _righe(t, f, x, y, testo, larghezza, col=MEDIO, passo=10):
    """Va a capo sulle parole, nel carattere gost_b7."""
    b7 = f["gost_b7"]
    riga = ""
    for parola in testo.split():
        prova = (riga + " " + parola).strip()
        if b7.misura(prova) > larghezza and riga:
            b7.disegna(t, x, y, riga, col)
            y += passo
            riga = parola
        else:
            riga = prova
    if riga:
        b7.disegna(t, x, y, riga, col)
        y += passo
    return y


def c1(f):
    pal = P.costruisci("giorno")
    t = Tela(sfondo=P.NERI + 1)
    _testata(t, f, "C1 — PAGINA TV DELLA TORRETTA, 3×")
    img = T.immagine("TV", 0.8, 0, 30, 128, 90, seme=2)
    pagina = T.pagina_tv(f, img, canale="TV", campo="×16", inseguimento="punto", distanza="6,24", codice="K2",
                         laser=0.7, laser_acceso=True, t_impatto=8, avvisi=("RCS",), brandeggio=(-52, 14))
    x0, y0 = 16, 64
    t.riempi(x0 - 6, y0 - 6, 384 + 12, 336 + 12, P.NERI + 2)
    t.pix[y0:y0 + 336, x0:x0 + 384] = _ingrandisci(pagina, 3)
    voci = [
        ((13, 6), "Tasti in alto: canale (TV, BL, IR), campo, asservimento (SERV), laser, pagina armi."),
        ((64, 30), "Reticolo: la linea di mira della torretta."),
        ((72, 56), "Finestra d'inseguimento: rombo sul punto, quadrato sull'area, tratteggio in memoria."),
        ((10, 84), "Brandeggio del prisma ventrale: elevazione 0…−160° (avanti, sotto, dietro), azimut ±35°; con le baie aperte è tratteggiata la zona coperta."),
        ((120, 16), "Codice del laser: deve essere quello delle bombe in baia."),
        ((108, 26), "Distanza misurata dal laser, in km."),
        ((121, 54), "Barra del laser: si svuota designando, si riempie raffreddando."),
        ((10, 16), "Secondi all'impatto delle KAB-L: il laser deve essere acceso negli ultimi 12."),
        ((64, 93), "Avvisi in negativo: RCS, MASCHERATA, LIMITE, MEMORIA, LUCE, SOLE; per il termico RAFFR, CALDO, RISERVA, GUASTO."),
        ((64, 106), "Tasti in basso: registratore, contrasto (CON), inseguimento, aggiorna posizione, pagina."),
    ]
    b7 = f["gost_b7"]
    y = 64
    for i, ((px, py), testo) in enumerate(voci, 1):
        sx, sy = x0 + px * 3, y0 + py * 3
        t.disco(sx, sy, 6, P.spia(P.GIALLO, P.ACCESO))
        f["gost_cifre5"].disegna(t, sx, sy - 2, str(i), P.NERI, allinea="centro")
        t.disco(422, y + 3, 6, P.spia(P.GIALLO, P.ACCESO))
        f["gost_cifre5"].disegna(t, 422, y + 1, str(i), P.NERI, allinea="centro")
        y = _righe(t, f, 434, y, testo, 196) + 6
    b7.disegna(t, 16, 42, "TV DI GIORNO, CAMPO STRETTO, INSEGUIMENTO SUL RADAR PAR, LASER ACCESO, 8 S ALL'IMPATTO", MEDIO)
    b7.disegna(t, 8, 471, "SCHERMO VERO 128×112 A FOSFORO AMBRA: QUI INGRANDITO TRE VOLTE", P.NERI + 4)
    return t, pal


def c2(f):
    pal = P.costruisci("giorno")
    t = Tela(sfondo=P.NERI + 1)
    _testata(t, f, "C2 — LE ALTRE PAGINE DELLA TORRETTA, 2×")
    pagine = [("ARMA", T.pagina_arma(f), 8, 30), ("LASER", T.pagina_laser(f), 272, 30), ("REG", T.pagina_reg(f), 8, 256)]
    for nome, pg, x, y in pagine:
        t.riempi(x - 3, y - 3, 262, 230, P.NERI + 2)
        t.pix[y:y + 224, x:x + 256] = _ingrandisci(pg, 2)
    note = [
        ("ARMA", "Arma e baia; la zona di lancio come barra delle distanze (minima, massima, dove si è); quota, "
                 "velocità, salva e intervallo; da quando accendere il laser; il tempo all'impatto. Per KAB-500Kr e "
                 "Kh-29T al posto delle righe c'è l'immagine del cercatore dell'arma e il suo aggancio."),
        ("LASER E IR", "Il codice per ogni bomba (il codice sbagliato la rende cieca); temperatura e ciclo del "
                       "laser; il tempo di designazione che serve contro quello disponibile; AUTO accende il laser a "
                       "T−12 s. Sotto, il termico: pronto o in raffreddamento, la bombola che si consuma, i minuti "
                       "d'uso continuo prima che il rivelatore si scaldi."),
        ("REG", "Il nastro del registratore, con i segni automatici agli eventi (PI, aggancio, sgancio, impatto). "
                "Al rientro diventa il filmato del debriefing e la prova dei danni."),
    ]
    y = 260
    for nome, testo in note:
        f["gost_b10"].disegna(t, 276, y, nome, CHIARO)
        y = _righe(t, f, 276, y + 14, testo, 352) + 6
    testo = ("Tutte le pagine seguono la stessa grammatica: cinque tasti sopra e cinque sotto, etichette sullo "
             "schermo accanto ai tasti, PAG sempre in basso a destra. Il monoposto trova ogni comando senza "
             "guardare. Quattro pagine bastano: TV (la principale, C1), ARMA, LASER, REG. La carta del sensore, "
             "con il cono della linea di mira, sta sull'MFD sinistro.")
    _righe(t, f, 536, 34, testo, 96, CHIARO)
    return t, pal


def c3(f):
    pal = P.costruisci("notte")
    t = Tela(sfondo=P.NERI + 1)
    _testata(t, f, "C3 — SEQUENZA D'ATTACCO: KAB-500L DI NOTTE, BL E TERMICO")
    # l'incrocio del punto iniziale: le due strade del mondo di prova si incrociano qui
    pi = (-31.0, 342.0)
    quadri = [
        ("T−6 MIN", "Torretta pronta ma rientrata, asservita al bersaglio. BL in riscaldamento, termico in raffreddamento.",
         T.pagina_tv(f, None, canale="BL", campo="×1", rientrata=True, laser=1.0), dict(torretta="DENTRO", rcs=1)),
        ("T−90 S · PI", "Fuori per 10 s: telemetro sull'incrocio noto, la posizione si aggiorna, poi dentro.",
         T.pagina_tv(f, T.immagine("BL", 9.0, pi[0], pi[1], 128, 90, seme=3), canale="BL", campo="×1",
                     inseguimento="area", distanza="5,87", avvisi=("POS AGG",), brandeggio=(-20, 4)),
         dict(torretta="FUORI", rcs=3)),
        ("T−50 S", "Fuori. Il bersaglio non è al centro: l'inerziale sbaglia di 400 m. Si cerca con la foto.",
         T.pagina_tv(f, T.immagine("BL", 13.0, 380, 260, 128, 90, seme=4), canale="BL", campo="×1",
                     avvisi=("RCS",), brandeggio=(-24, 6)), dict(torretta="FUORI", rcs=5)),
        ("T−40 S", "Campo medio sulla radura: inseguimento d'area, poi si stringe.",
         T.pagina_tv(f, T.immagine("BL", 3.0, 0, 0, 128, 90, seme=5), canale="BL", campo="×3,5",
                     inseguimento="area", avvisi=("RCS",), brandeggio=(-32, 9)), dict(torretta="FUORI", rcs=5)),
        ("T−24 S", "Termico, rombo sul PAR. Cabrata a 4 g, baie aperte 2,5 s, sgancio a 4,6 km: davanti la vista è coperta.",
         T.pagina_tv(f, T.immagine("IR", 1.6, 0, 10, 128, 90, seme=6), canale="IR", campo="3°",
                     inseguimento="punto", distanza="6,24", avvisi=("BAIE", "RCS"), brandeggio=(-44, 6),
                     baie_aperte=True), dict(torretta="FUORI", rcs=9, baie=True)),
        ("T−8 S", "Uscita in virata di 150°: il bersaglio resta in coda e il laser lo illumina da dietro. A 90° si perderebbe.",
         T.pagina_tv(f, T.immagine("IR", 1.6, 0, 10, 128, 90, seme=7), canale="IR", campo="3°",
                     inseguimento="punto", distanza="5,60", laser=0.55, laser_acceso=True, t_impatto=8,
                     avvisi=("RCS",), brandeggio=(-157, 2)), dict(torretta="FUORI", rcs=5, laser=True)),
    ]
    b7 = f["gost_b7"]
    for i, (tempo, testo, pagina, stato) in enumerate(quadri):
        x, y = 8 + (i % 3) * 208, 32 + (i // 3) * 218
        t.riempi(x, y, 200, 210, P.NERI + 2)
        t.pix[y + 4:y + 4 + 112, x + 4:x + 4 + 128] = pagina
        # spie di stato a destra della pagina
        sx = x + 138
        b7.disegna(t, sx, y + 6, "TORRETTA", MEDIO)
        acceso = stato["torretta"] == "FUORI"
        t.riempi(sx, y + 16, 56, 10, P.spia(P.GIALLO if acceso else P.VERDE, P.ACCESO))
        b7.disegna(t, sx + 28, y + 18, stato["torretta"], P.NERI, allinea="centro")
        b7.disegna(t, sx, y + 32, "BAIE", MEDIO)
        t.riempi(sx, y + 42, 56, 10, P.spia(P.ROSSO, P.ACCESO if stato.get("baie") else P.SPENTO))
        b7.disegna(t, sx, y + 58, "LASER", MEDIO)
        t.riempi(sx, y + 68, 56, 10, P.spia(P.ROSSO, P.ACCESO if stato.get("laser") else P.SPENTO))
        b7.disegna(t, sx, y + 84, "RCS SOTTO", MEDIO)
        for k in range(10):
            t.riempi(sx + k * 5 + 4, y + 94, 4, 12,
                     P.spia(P.VERDE if k < 3 else P.GIALLO if k < 7 else P.ROSSO,
                            P.ACCESO if k < stato["rcs"] else P.SPENTO))
        f["gost_b10"].disegna(t, x + 4, y + 122, tempo, CHIARO)
        _righe(t, f, x + 4, y + 140, testo, 190)
    b7.disegna(t, 8, 471, "LE PAGINE SONO A GRANDEZZA VERA (128×112); LA BARRA RCS È IL MOLTIPLICATORE DEI SETTORI BASSI",
               P.NERI + 4)
    return t, pal


def c4(f):
    pal = P.costruisci("giorno")
    t = Tela(sfondo=P.NERI)
    img = T.immagine("TV", 0.4, 0, 8, 640, 400, seme=9)
    t.pix[40:440, :] = img
    # simbologia disegnata a 320×200 e raddoppiata, come un generatore di caratteri a CRT
    s = Tela(320, 200, sfondo=0)
    fos = f["fosforo_5x7"]
    cx, cy = 160, 100
    for a, b in (((-60, 0), (-12, 0)), ((12, 0), (60, 0)), ((0, -46), (0, -12)), ((0, 12), (0, 46))):
        s.linea(cx + a[0], cy + a[1], cx + b[0], cy + b[1], 1)
    s.cornice(cx - 22, cy - 18, 45, 37, 1)
    s.cornice(4, 150, 22, 40, 1)
    s.riempi(4 + 11 + 4, 150 + 14, 3, 3, 1)
    fos.disegna(s, 4, 4, "TV  ×3,5  AREA", 1)
    fos.disegna(s, 316, 4, "K2  D 5,62", 1, allinea="destra")
    fos.disegna(s, 316, 190, "T-23  REG", 1, allinea="destra")
    s.cornice(306, 60, 8, 60, 1)
    s.riempi(307, 70, 6, 49, 1)
    grande = _ingrandisci(s.pix, 2)
    t.pix[40:440, :] = np.where(grande[:400] > 0, P.AMBRA + 7, t.pix[40:440, :])
    # tasti ai bordi, come sull'MFD
    b10 = f["gost_b10"]
    for i, (su, giu) in enumerate(zip(["TV", "×3,5", "ASSERV", "LASER", "ARMI"], ["REG", "CONTR", "INS", "POS", "PAG"])):
        x = 64 + i * 128
        t.smusso(x - 40, 4, 80, 30, P.NERI + 4, P.NERI, fondo=P.NERI + 2)
        b10.disegna(t, x, 14, su, P.AMBRA + (7 if i == 0 else 5), allinea="centro")
        t.smusso(x - 40, 444, 80, 30, P.NERI + 4, P.NERI, fondo=P.NERI + 2)
        b10.disegna(t, x, 454, giu, P.AMBRA + 5, allinea="centro")
    # quello che resta sempre visibile: SPO-15, Ekran, velocità, quota, carburante
    t.riempi(0, 412, 640, 28, P.NERI)
    fos.disegna(t, 6, 416, "EKRAN  NESSUN GUASTO", P.AMBRA + 6)
    fos.disegna(t, 6, 428, "V 950  H 120  CARB 3870", P.HUD + 6)
    for k in range(8):
        t.disco(470 + k * 12, 426, 3, P.spia(P.ROSSO, P.ACCESO if k == 5 else P.SPENTO))
    f["gost_b7"].disegna(t, 470, 414, "SPO-15", P.NERI + 6)
    t.riempi(570, 418, 64, 14, P.spia(P.GIALLO, P.ACCESO))
    f["gost_b7"].disegna(t, 602, 421, "MED 30°", P.NERI, allinea="centro")
    return t, pal


def genera(f, uscita):
    cartella = os.path.join(uscita, "concept")
    os.makedirs(os.path.join(cartella, "anteprime_2x"), exist_ok=True)
    for nome, funz in (("c1_pagina_tv", c1), ("c2_pagine", c2), ("c3_sequenza", c3), ("c4_vista_sensore", c4)):
        t, pal = funz(f)
        t.salva(os.path.join(cartella, nome + ".png"), pal, os.path.join(cartella, "anteprime_2x", nome + ".png"))
        print("scritta concept/" + nome)
