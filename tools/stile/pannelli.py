"""Comandi di pannello e le viste F7, F8, F9 del cockpit (docs/03_telaio_cockpit.md §6).

Le zone vengono da data/cockpit/prizrak.toml; il piano alto del pannello frontale è quello delle tavole 3 e 4.
Pannelli blu-grigio della scuola Sukhoi, scritte crema incise in GOST, gruppi contornati di bianco come nei cockpit
sovietici, coperchi rossi sui comandi protetti, strisce gialle e nere sulle emergenze (dossier 10 §3.4).
"""
import math

import numpy as np

import palette as P
import tavola3_cockpit as C
from tela import BAYER4, Tela

FONDO, CHIARO_P, SCURO_P = P.SUKHOI + 2, P.SUKHOI + 4, P.SUKHOI
CREMA, OMBRA = P.NERI + 7, P.SUKHOI
LINEA_GRUPPO = P.NERI + 6


# --- comandi ---

def pannello(t, x, y, w, h, turchese=False):
    base = P.TURCHESE if turchese else P.SUKHOI
    t.smusso(x, y, w, h, base + 4, base, fondo=base + 2)
    for vx, vy in ((x + 3, y + 3), (x + w - 6, y + 3), (x + 3, y + h - 6), (x + w - 6, y + h - 6)):
        t.vite(vx, vy, base + 5, base, base + 1)


def gruppo(t, f, x, y, w, h, titolo):
    b7 = f["gost_b7"]
    t.cornice(x, y, w, h, LINEA_GRUPPO)
    lw = b7.misura(titolo) + 6
    t.riempi(x + 6, y - 1, lw, 3, FONDO)
    b7.disegna(t, x + 9, y - 3, titolo, CREMA, ombra=OMBRA)


def scritta(t, f, x, y, testo, allinea="centro"):
    f["gost_b7"].disegna(t, x, y, testo, CREMA, ombra=OMBRA, allinea=allinea)


def leva(t, f, x, y, su=True, alto="", basso="", protetto=None):
    """Levetta vista da davanti: base tonda e leva verso l'alto o il basso; coperchio rosso se protetta."""
    if protetto:
        if protetto == "chiuso":
            t.riempi(x - 6, y - 11, 13, 22, P.ROSSI + 2)
            t.cornice(x - 6, y - 11, 13, 22, P.ROSSI + 3)
            t.linea(x - 4, y - 9, x + 4, y - 9, P.ROSSI + 3)
        else:
            t.riempi(x - 6, y - 25, 13, 11, P.ROSSI + 2)
            t.cornice(x - 6, y - 25, 13, 11, P.ROSSI + 3)
    if protetto != "chiuso":
        t.disco(x, y, 4, P.NERI + 1)
        t.cerchio(x, y, 4, P.NERI + 4)
        d = -1 if su else 1
        t.riempi(x - 1, min(y, y + d * 9), 3, 10, P.NERI + 5)
        t.disco(x, y + d * 9, 2, P.NERI + 7)
    if alto:
        scritta(t, f, x, y - 21 if protetto != "aperto" else y - 34, alto)
    if basso:
        scritta(t, f, x, y + 14, basso)


def selettore(t, f, x, y, r, posizioni, scelto, titolo="", a0=-120, a1=120):
    """Selettore rotante a barra con le posizioni scritte attorno."""
    n = len(posizioni)
    for i, p in enumerate(posizioni):
        a = math.radians(a0 + (a1 - a0) * i / max(n - 1, 1))
        t.linea(x + math.sin(a) * (r + 1), y - math.cos(a) * (r + 1), x + math.sin(a) * (r + 3),
                y - math.cos(a) * (r + 3), CREMA)
        tx, ty = x + math.sin(a) * (r + 9), y - math.cos(a) * (r + 9) - 3
        f["gost_b7"].disegna(t, round(tx), round(ty), p, CREMA, allinea="centro")
    t.disco(x, y, r, P.NERI + 1)
    t.cerchio(x, y, r, P.NERI + 3)
    a = math.radians(a0 + (a1 - a0) * posizioni.index(scelto) / max(n - 1, 1))
    for o in (-1, 0, 1):
        ox, oy = math.cos(a) * o, math.sin(a) * o
        t.linea(x - math.sin(a) * (r - 2) + ox, y + math.cos(a) * (r - 2) + oy,
                x + math.sin(a) * (r - 2) + ox, y - math.cos(a) * (r - 2) + oy, P.NERI + 4)
    t.linea(x, y, x + math.sin(a) * (r - 1), y - math.cos(a) * (r - 1), P.NERI + 7)
    if titolo:
        scritta(t, f, x, y + r + 6, titolo)


def pulsante(t, f, x, y, w, h, testo, acceso=False, colore=P.VERDE, strisce=False):
    if strisce:
        for k in range(-h, w, 6):
            for d in range(3):
                t.linea(x + k + d, y + h - 1, x + k + d + h - 1, y, P.spia(P.GIALLO, P.ACCESO))
        t.ritaglia(0, 0, t.l, t.a)
        t.cornice(x - 1, y - 1, w + 2, h + 2, P.NERI)
        t.smusso(x + 3, y + 3, w - 6, h - 6, P.NERI + 4, P.NERI, fondo=P.NERI + 2)
    else:
        t.smusso(x, y, w, h, P.NERI + 4, P.NERI, fondo=P.spia(colore, P.ACCESO) if acceso else P.NERI + 2)
    f["gost_b7"].disegna(t, x + w // 2, y + h // 2 - 3, testo, P.NERI if acceso else CREMA, allinea="centro")


def spia(t, f, x, y, colore, acceso, testo="", sotto=True):
    if acceso:
        t.disco(x, y, 4, P.spia(colore, P.ALONE))
    t.disco(x, y, 3, P.spia(colore, P.ACCESO if acceso else P.SPENTO))
    t.cerchio(x, y, 3, P.NERI + 1)
    if testo:
        scritta(t, f, x, y + 6 if sotto else y - 13, testo)


def display(t, f, x, y, w, h, testo, col=P.AMBRA):
    t.riempi(x, y, w, h, P.NERI)
    t.cornice(x - 1, y - 1, w + 2, h + 2, P.NERI + 3)
    f["fosforo_5x7"].disegna(t, x + 3, y + (h - 7) // 2, testo, col + 6)


def quadrante_doppio(t, f, cx, cy, r, v1, v2, vmin, vmax, maggiori, minori, etichette, titolo):
    """Due lancette numerate 1 e 2, come gli strumenti dei bimotori sovietici."""
    C.quadrante(t, f, cx, cy, r, v1, vmin, vmax, -135, 135, maggiori, minori, etichette)
    a = math.radians(-135 + (v2 - vmin) / (vmax - vmin) * 270)
    t.linea(cx, cy, cx + math.sin(a) * (r - 6), cy - math.cos(a) * (r - 6), P.spia(P.GIALLO, P.ACCESO))
    for v, n, col in ((v1, "1", P.NERI + 7), (v2, "2", P.spia(P.GIALLO, P.ACCESO))):
        a = math.radians(-135 + (v - vmin) / (vmax - vmin) * 270)
        f["gost_cifre5"].disegna(t, round(cx + math.sin(a) * (r - 4)) + 2, round(cy - math.cos(a) * (r - 4)) - 6, n,
                                 col)
    scritta(t, f, cx, cy + r + 6, titolo)


def orologio(t, f, cx, cy, r, ore, minuti):
    """Orologio di bordo con il piccolo quadrante del cronometro di volo."""
    t.disco(cx, cy, r + 3, P.NERI + 2)
    t.disco(cx, cy, r, P.NERI)
    for k in range(12):
        a = math.radians(k * 30)
        t.linea(cx + math.sin(a) * (r - 1), cy - math.cos(a) * (r - 1), cx + math.sin(a) * (r - 4),
                cy - math.cos(a) * (r - 4), CREMA)
    f["gost_cifre5"].disegna(t, cx, cy - r + 6, "12", CREMA, allinea="centro")
    t.cerchio(cx, cy + r // 2 - 1, r // 4, P.NERI + 4)
    am = math.radians(minuti * 6)
    ah = math.radians((ore % 12) * 30 + minuti * 0.5)
    t.linea(cx, cy, cx + math.sin(am) * (r - 3), cy - math.cos(am) * (r - 3), CREMA)
    t.linea(cx, cy, cx + math.sin(ah) * (r - 8), cy - math.cos(ah) * (r - 8), CREMA)
    t.disco(cx, cy, 1, P.NERI + 4)


def mondo_laterale(t, sinistra=True, notte=False):
    """Striscia del fianco: cielo, terreno inclinato dalla virata, bordo del tettuccio."""
    ys, xs = np.mgrid[0:120, 0:640]
    pend = 0.08 if sinistra else -0.08
    orizz = 64 + (xs - 320) * pend
    soglia = BAYER4[ys % 4, xs % 4]
    fascia = np.clip(ys / orizz * 15, 0, 15)
    k = np.minimum(fascia.astype(int), 14)
    cielo = np.where(soglia < (fascia - k) * 16, P.CIELO + k + 1, P.CIELO + k)
    campo = P.tab()[np.where(((xs // 26 + (ys - 60) // 5) % 3) == 0, 3, 1), 8]
    if notte:
        # di notte il terreno scende al livello di luce 3, e in cielo compaiono le stelle
        campo = P.colormap_luce(P.costruisci("notte"))[3][campo]
    img = np.where(ys < orizz, cielo, campo)
    if notte:
        rng = np.random.default_rng(11)
        img = np.where((rng.random(img.shape) < 0.005) & (ys < orizz - 6), 7, img)
    t.pix[0:120, :] = img.astype(np.uint8)
    t.riempi(0, 108, 640, 12, P.SUKHOI)
    t.linea(0, 108, 639, 108, P.SUKHOI + 3)
    t.riempi(0, 120, 640, 360, P.NERI + 1)


# --- le viste ---

def zone(dati, vista):
    v = next(x for x in dati["vista"] if x["id"] == vista)
    return {z[0]: z[1:5] for z in v["zone"]}


def _palette(notte):
    return P.costruisci("notte", cockpit_notte=True) if notte else P.costruisci("giorno")


def _piede(t, f, testo, notte):
    f["gost_b7"].disegna(t, 8, 470, testo + (" · NOTTE" if notte else ""), P.NERI + (5 if notte else 4))


def f7(f, dati, notte=False):
    pal = _palette(notte)
    t = Tela(sfondo=P.NERI + 1)
    z = zone(dati, "basso")
    # in alto la vista esterna e il piano alto, presi dalla tavola 3: stesso pannello, stesso disegno
    alto, _ = C.disegna(f, notte=notte)
    fuori = Tela(sfondo=0)
    C.scena(fuori, notte, P.costruisci("notte" if notte else "giorno"))
    C.tettuccio(fuori)
    t.pix[0:62, :] = fuori.pix[118:180, :]
    t.pix[62:242, :] = alto.pix[300:480, :]
    # piano basso
    x, y, w, h = z["armi"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 10, w - 12, 76, "ARMAMENTO")
    leva(t, f, x + 26, y + 50, su=True, alto="INSER.", basso="ARM.", protetto="aperto")
    selettore(t, f, x + 76, y + 48, 9, ["B1", "B2", "L", "CAN"], "B1", titolo="STAZIONE")
    selettore(t, f, x + 128, y + 48, 9, ["AUT", "APR", "CHI"], "AUT", titolo="BAIE", a0=-60, a1=60)
    gruppo(t, f, x + 6, y + 96, w - 12, 48, "CARRELLO")
    t.disco(x + 26, y + 124, 6, P.ROSSI + 2)
    t.cerchio(x + 26, y + 124, 6, P.ROSSI + 3)
    t.riempi(x + 25, y + 110, 3, 14, P.NERI + 5)
    for i, (cx_, col) in enumerate(((x + 46, P.VERDE), (x + 56, P.VERDE), (x + 66, P.VERDE))):
        spia(t, f, cx_, y + 116, col, False)
        spia(t, f, cx_, y + 130, P.ROSSO, False)
    scritta(t, f, x + 56, y + 135, "SU")
    t.riempi(x + 90, y + 112, 16, 5, P.ROSSI + 2)
    t.riempi(x + 96, y + 116, 4, 12, P.ROSSI + 2)
    scritta(t, f, x + 98, y + 131, "PARAC.")
    pulsante(t, f, x + 120, y + 108, 28, 22, "", strisce=True)
    scritta(t, f, x + 134, y + 133, "GETTO")

    x, y, w, h = z["motori"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 10, 124, 134, "MOTORI")
    quadrante_doppio(t, f, x + 36, y + 58, 24, 86, 87, 0, 110, 20, 10,
                     [(0, "0"), (40, "4"), (80, "8"), (100, "10")], "GIRI %")
    quadrante_doppio(t, f, x + 98, y + 58, 24, 620, 640, 300, 900, 100, 50,
                     [(300, "3"), (500, "5"), (700, "7"), (900, "9")], "T GAS ×100")
    quadrante_doppio(t, f, x + 67, y + 116, 16, 210, 205, 0, 300, 100, 50,
                     [(0, "0"), (100, "1"), (200, "2"), (300, "3")], "IDRAUL.")
    gruppo(t, f, x + 138, y + 10, 176, 134, "CARBURANTE")
    # capacità: 9300 kg in tutto (dossier 09 §5); contenuto: 6420 kg, come il contatore della palpebra
    serbatoi = [("T0", 1800, 2000), ("T1", 1300, 1800), ("T2", 1400, 2100), ("T3", 1320, 2200), ("ALI", 600, 1200)]
    for i, (nome, kg, cap) in enumerate(serbatoi):
        bx = x + 150 + i * 24
        t.riempi(bx, y + 24, 14, 70, P.NERI)
        hh = int(68 * kg / cap)
        t.riempi(bx + 1, y + 24 + 69 - hh, 12, hh, P.AMBRA + 5)
        f["gost_cifre5"].disegna(t, bx + 7, y + 98, str(kg // 100), CREMA, allinea="centro")
        scritta(t, f, bx + 7, y + 106, nome)
    display(t, f, x + 150, y + 120, 112, 12, "TOT 6420 KG", P.AMBRA)
    leva(t, f, x + 288, y + 52, su=True, alto="SEQ.", basso="AUT")
    spia(t, f, x + 288, y + 92, P.VERDE, True, "BARIC.")

    x, y, w, h = z["riserva"]
    pannello(t, x, y, w, h, turchese=True)
    gruppo(t, f, x + 6, y + 10, w - 12, 134, "RISERVA")
    C.kpp(t, f, x + 34, y + 46, 18)
    C.quadrante(t, f, x + 84, y + 44, 15, 950, 0, 1600, -135, 135, 400, 200, [(0, "0"), (800, "8")])
    C.quadrante(t, f, x + 126, y + 44, 15, 450, 0, 1000, 0, 360, 200, 100, [(0, "0"), (500, "5")])
    scritta(t, f, x + 84, y + 64, "V")
    scritta(t, f, x + 126, y + 64, "H")
    orologio(t, f, x + 40, y + 110, 20, 2, 49)
    t.riempi(x + 82, y + 98, 60, 22, P.NERI)
    t.cornice(x + 81, y + 97, 62, 24, P.NERI + 3)
    f["gost_b10"].disegna(t, x + 112, y + 104, "24 · 25", CREMA, allinea="centro")
    t.linea(x + 112, y + 98, x + 112, y + 103, P.spia(P.ROSSO, P.ACCESO))
    scritta(t, f, x + 112, y + 126, "BUSSOLA")

    # cloche, con i tasti numerati e la legenda sul pavimento
    x, y, w, h = z["cloche"]
    cx = x + w // 2
    t.poligono([(cx - 26, 480), (cx - 16, y + 60), (cx + 16, y + 60), (cx + 26, 480)], P.NERI + 2)
    t.poligono([(cx - 14, y + 66), (cx - 11, y + 18), (cx + 11, y + 18), (cx + 14, y + 66)], P.NERI + 3)
    t.poligono([(cx - 18, y + 22), (cx - 16, y + 4), (cx + 16, y + 4), (cx + 18, y + 22)], P.NERI + 2)
    t.linea(cx - 16, y + 4, cx + 16, y + 4, P.NERI + 4)
    tasti = [((cx, y + 40), "GRILLETTO: CANNONE E SGANCIO"), ((cx - 4, y + 13), "AGGANCIO A DUE SCATTI"),
             ((cx - 10, y + 9), "CAPPELLO: CURSORE"), ((cx + 9, y + 9), "CAPPELLO: COMPENSATORE"),
             ((cx + 13, y + 18), "AUTOPILOTA FUORI"), ((cx - 13, y + 18), "RITORNO ALL'ORIZZONTE"),
             ((cx + 4, y + 13), "LASER")]
    colori = [P.ROSSI + 2, P.NERI + 6, P.NERI + 5, P.NERI + 5, P.ROSSI + 3, P.spia(P.GIALLO, P.ACCESO), P.NERI + 6]
    # i richiami vanno dalla parte del tasto, in ordine dall'alto: le linee non si incrociano
    lato = {True: [], False: []}
    for i, (((bx, by), testo), col) in enumerate(zip(tasti, colori), 1):
        t.disco(bx, by, 2, col)
        lato[bx <= cx].append((by, bx, i, testo))
    posti = {}
    for sinistra, voci in lato.items():
        for k, (by, bx, i, testo) in enumerate(sorted(voci)):
            posti[i] = (sinistra, 398 + k * 18)
    for i, (((bx, by), testo), col) in enumerate(zip(tasti, colori), 1):
        sinistra, ly = posti[i]
        lx = 236 if sinistra else 404
        t.linea(bx, by, lx, ly + 3, P.NERI + 4)
        f["gost_cifre5"].disegna(t, lx + (-4 if sinistra else 4), ly + 1, str(i), CREMA,
                                 allinea="destra" if sinistra else "sinistra")
        f["gost_b7"].disegna(t, lx + (-12 if sinistra else 12), ly, testo, CREMA,
                             allinea="destra" if sinistra else "sinistra")
    _piede(t, f, "F7 · PANNELLO COMPLETO · LA PARTE ALTA È LA STESSA DELLA VISTA F1", notte)
    return t, pal


def f8(f, dati, notte=False):
    pal = _palette(notte)
    t = Tela(sfondo=P.NERI + 1)
    mondo_laterale(t, sinistra=True, notte=notte)
    z = zone(dati, "console_s")
    x, y, w, h = z["manette"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 22, "MANETTE")
    posizioni = [("PC", 40), ("MAX", 92), ("", 140), ("MIN", 176), ("ARR", 200)]
    for lx in (x + 56, x + 100):
        t.riempi(lx - 2, y + 34, 5, 172, P.NERI)
    for nome, dy in posizioni:
        t.linea(x + 40, y + dy, x + 116, y + dy, CREMA if nome else P.NERI + 4)
        if nome:
            scritta(t, f, x + 26, y + dy - 3, nome)
    t.riempi(x + 44, y + 64, 68, 4, P.ROSSI + 2)          # fermo del postbruciatore
    scritta(t, f, x + 78, y + 70, "FERMO PC")
    # impugnature: due manette affiancate a 86 %
    gy = y + 100
    for lx in (x + 56, x + 100):
        t.riempi(lx - 14, gy, 28, 46, P.NERI + 2)
        t.smusso(lx - 14, gy, 28, 46, P.NERI + 4, P.NERI)
    tasti = [(x + 48, gy + 8, "RADAR EMISS."), (x + 64, gy + 8, "FRENO AER."), (x + 48, gy + 24, "BENGALA"),
             (x + 64, gy + 24, "CHAFF"), (x + 92, gy + 8, "RADIO"), (x + 108, gy + 8, "CAMPO TORR.")]
    for i, (bx, by, testo) in enumerate(tasti, 1):
        t.disco(bx, by, 3, P.ROSSI + 2 if i == 1 else P.NERI + 6)
        f["gost_cifre5"].disegna(t, bx, by + 5, str(i), CREMA, allinea="centro")
    for i, (_, _, testo) in enumerate(tasti, 1):
        f["gost_b7"].disegna(t, x + 14, y + 206 + i * 11, f"{i} {testo}", CREMA, ombra=OMBRA)

    x, y, w, h = z["avviamento"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "AVVIAMENTO")
    leva(t, f, x + 30, y + 50, su=True, alto="MOT 1", basso="ACC")
    leva(t, f, x + 66, y + 50, su=True, alto="MOT 2", basso="ACC")
    leva(t, f, x + 102, y + 50, su=False, alto="POMPA", basso="ACC.")
    pulsante(t, f, x + 128, y + 38, 44, 18, "AVVIO")
    spia(t, f, x + 150, y + 68, P.VERDE, False, "ACCENS.")

    x, y, w, h = z["carburante_pompe"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "POMPE E SEQUENZA")
    for i in range(4):
        leva(t, f, x + 24 + i * 28, y + 50, su=True, alto=f"P{i + 1}")
    selettore(t, f, x + 160, y + 48, 9, ["AUT", "MAN"], "AUT", titolo="SEQ.", a0=-50, a1=50)
    spia(t, f, x + 24, y + 76, P.VERDE, True)
    scritta(t, f, x + 34, y + 73, "BARICENTRO IN LIMITE", allinea="sinistra")

    x, y, w, h = z["contromisure"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "CONTROMISURE")
    selettore(t, f, x + 32, y + 46, 9, ["1", "2", "3", "4"], "2", titolo="PROGR.")
    selettore(t, f, x + 80, y + 46, 9, ["1", "2", "4", "8"], "2", titolo="SALVA")
    display(t, f, x + 108, y + 26, 72, 12, "PPR 24", P.AMBRA)
    display(t, f, x + 108, y + 42, 72, 12, "PPI 18", P.AMBRA)
    pulsante(t, f, x + 108, y + 60, 72, 16, "LANCIO")

    x, y, w, h = z["luci"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "LUCI")
    selettore(t, f, x + 30, y + 46, 9, ["SPE", "DEB", "FOR"], "SPE", titolo="NAVIG.", a0=-90, a1=90)
    selettore(t, f, x + 76, y + 46, 9, ["SPE", "ACC"], "SPE", titolo="FORMAZ.", a0=-45, a1=45)
    selettore(t, f, x + 122, y + 46, 9, ["0", "1", "2", "3"], "2", titolo="UV")
    selettore(t, f, x + 166, y + 46, 9, ["0", "1", "2", "3"], "0", titolo="ROSSA")

    x, y, w, h = z["radio"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "RADIO R-862")
    display(t, f, x + 20, y + 28, 150, 14, "CAN 07  124,350", P.AMBRA)
    selettore(t, f, x + 212, y + 48, 11, ["1", "5", "10", "15", "20"], "5", titolo="CANALE")
    selettore(t, f, x + 268, y + 48, 11, ["0", "", "", "MAX"], "", titolo="VOLUME")
    leva(t, f, x + 324, y + 50, su=True, alto="SOCCORSO", basso="ASCOLTO")
    leva(t, f, x + 372, y + 50, su=True, alto="SILENZIO", basso="RADIO", protetto="aperto")
    spia(t, f, x + 30, y + 66, P.ROSSO, False)
    scritta(t, f, x + 40, y + 63, "TRASMISSIONE: EMETTE", allinea="sinistra")
    _piede(t, f, "F8 · CONSOLE SINISTRA · LA RADIO EMETTE SOLO IN TRASMISSIONE", notte)
    return t, pal


def f9(f, dati, notte=False):
    pal = _palette(notte)
    t = Tela(sfondo=P.NERI + 1)
    mondo_laterale(t, sinistra=False, notte=notte)
    z = zone(dati, "console_d")
    x, y, w, h = z["navigazione_pnk"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "NAVIGAZIONE")
    display(t, f, x + 16, y + 24, 168, 12, "PR 3  12,4 KM  02:47", P.AMBRA)
    display(t, f, x + 16, y + 40, 168, 12, "DERIVA 0,6 KM", P.AMBRA)
    selettore(t, f, x + 32, y + 74, 8, ["NAV", "ATT", "RIT"], "ATT", a0=-90, a1=90)
    for i, s in enumerate(("PR-", "PR+", "FIX", "CORR")):
        pulsante(t, f, x + 58 + i * 32, y + 64, 28, 16, s, acceso=(s == "FIX"), colore=P.GIALLO)

    x, y, w, h = z["radar_pannello"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "RADAR")
    selettore(t, f, x + 34, y + 50, 10, ["SPE", "ATT", "ARIA", "TER", "MAP"], "ATT", titolo="MODO")
    selettore(t, f, x + 86, y + 50, 10, ["10", "30", "60"], "10", titolo="SETTORE", a0=-60, a1=60)
    leva(t, f, x + 124, y + 52, su=True, alto="POT.RID")
    leva(t, f, x + 160, y + 52, su=False, basso="TERRENO", protetto="chiuso")
    spia(t, f, x + 120, y + 80, P.ROSSO, False)
    scritta(t, f, x + 110, y + 77, "EMISSIONE", allinea="destra")

    x, y, w, h = z["guerra_elettronica"]
    pannello(t, x, y, w, h, turchese=True)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "GUERRA ELETTRONICA")
    selettore(t, f, x + 34, y + 50, 10, ["SPE", "ATT", "ING"], "SPE", titolo="DISTURBO", a0=-60, a1=60)
    selettore(t, f, x + 90, y + 50, 10, ["B1", "B2", "B3", "B4"], "B2", titolo="LOCALIZZ.")
    selettore(t, f, x + 144, y + 50, 8, ["0", "", "MAX"], "", titolo="SPO-15", a0=-90, a1=90)
    pulsante(t, f, x + 122, y + 74, 40, 12, "TEST")

    x, y, w, h = z["iff"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "IFF PAROL'")
    selettore(t, f, x + 36, y + 50, 10, ["SPE", "1", "2"], "SPE", titolo="MODO", a0=-60, a1=60)
    display(t, f, x + 72, y + 36, 50, 14, "COD 17", P.AMBRA)
    leva(t, f, x + 160, y + 52, su=False, alto="PERICOLO", protetto="chiuso")
    scritta(t, f, x + 96, y + 60, "RISPONDE: EMETTE")

    x, y, w, h = z["sensori_alimentazione"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "SENSORI")
    leva(t, f, x + 30, y + 52, su=True, alto="TORRETTA")
    leva(t, f, x + 84, y + 52, su=True, alto="TERMICO")
    leva(t, f, x + 138, y + 52, su=True, alto="IRST")
    spia(t, f, x + 30, y + 74, P.VERDE, True, "PRONTA")
    spia(t, f, x + 84, y + 74, P.GIALLO, True, "RAFFR. 3:20")
    spia(t, f, x + 138, y + 74, P.VERDE, True, "PRONTO")

    x, y, w, h = z["elettrico"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "ELETTRICO")
    leva(t, f, x + 30, y + 52, su=True, alto="GEN 1")
    leva(t, f, x + 70, y + 52, su=True, alto="GEN 2")
    leva(t, f, x + 110, y + 52, su=True, alto="BATT.")
    display(t, f, x + 132, y + 44, 38, 14, "27 V", P.AMBRA)

    x, y, w, h = z["ossigeno"]
    pannello(t, x, y, w, h)
    gruppo(t, f, x + 6, y + 12, w - 12, h - 20, "OSSIGENO E CONDIZIONAMENTO")
    C.quadrante(t, f, x + 40, y + 52, 18, 120, 0, 150, -135, 135, 50, 25, [(0, "0"), (50, "5"), (100, "10"),
                                                                        (150, "15")])
    scritta(t, f, x + 40, y + 74, "O2 ×10 BAR")
    spia(t, f, x + 100, y + 48, P.VERDE, True, "FLUSSO")
    leva(t, f, x + 150, y + 52, su=True, alto="100 %", basso="MISTO")
    selettore(t, f, x + 220, y + 50, 10, ["FRED", "", "", "CALD"], "", titolo="TEMPERATURA")
    leva(t, f, x + 290, y + 52, su=True, alto="PRESSUR.")
    gruppo(t, f, x + 330, y + 22, w - 346, 56, "REGISTRATORE")
    display(t, f, x + 344, y + 36, 110, 14, "NASTRO 06:40", P.AMBRA)
    leva(t, f, x + 500, y + 52, su=True, alto="REG.", basso="AUT")
    pulsante(t, f, x + 530, y + 40, 44, 16, "SEGNA")
    _piede(t, f, "F9 · CONSOLE DESTRA · QUASI TUTTI GLI EMETTITORI HANNO QUI IL LORO INTERRUTTORE", notte)
    return t, pal


def genera(f, dati, uscita):
    import os
    cartella = os.path.join(uscita, "cockpit")
    os.makedirs(os.path.join(cartella, "anteprime_2x"), exist_ok=True)
    for nome, funz in (("f7_pannello_completo", f7), ("f8_console_sinistra", f8), ("f9_console_destra", f9)):
        for notte in (False, True):
            t, pal = funz(f, dati, notte=notte)
            n = nome + ("_notte" if notte else "")
            t.salva(os.path.join(cartella, n + ".png"), pal, os.path.join(cartella, "anteprime_2x", n + ".png"))
            print("scritta cockpit/" + n)
