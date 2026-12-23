"""Tavole del telaio strutturale del cockpit, lette da data/cockpit/prizrak.toml (docs/03_telaio_cockpit.md).

T1: pianta dell'abitacolo e prospetto del pannello frontale, in stile cianografia.
T2: le viste dello schermo 960×540 con le loro zone, in scala.
"""
import math
import os
import tomllib

import palette as P
from tela import Tela

_T = P.tab()
FONDO = int(_T[5, 3])                 # blu scuro della rampa dell'acqua: la carta da cianografia
RETICOLO = int(_T[5, 5])
LINEA = int(_T[5, 15])
TENUE = int(_T[5, 10])
EVIDENZA = P.spia(P.GIALLO, P.ACCESO)


def carica(radice):
    with open(os.path.join(radice, "data", "cockpit", "prizrak.toml"), "rb") as fh:
        return tomllib.load(fh)


def _foglio(t, f, titolo, sottotitolo):
    t.pix[:, :] = FONDO
    for x in range(0, 640, 16):
        t.tratteggio(x, 28, x, 479, RETICOLO, 1, 3)
    for y in range(32, 480, 16):
        t.tratteggio(0, y, 639, y, RETICOLO, 1, 3)
    t.cornice(4, 4, 632, 472, LINEA)
    t.cornice(6, 6, 628, 468, TENUE)
    f["gost_a14"].disegna(t, 14, 10, titolo, LINEA)
    f["gost_b7"].disegna(t, 626, 14, sottotitolo, TENUE, allinea="destra")
    t.linea(6, 28, 633, 28, TENUE)
    # cartiglio in basso a destra, come un disegno tecnico
    cx, cy = 440, 446
    t.cornice(cx, cy, 194, 28, LINEA)
    t.linea(cx, cy + 14, cx + 194, cy + 14, TENUE)
    t.linea(cx + 120, cy, cx + 120, cy + 28, TENUE)
    f["gost_b7"].disegna(t, cx + 4, cy + 3, "T-6S «PRIZRAK»", LINEA)
    f["gost_b7"].disegna(t, cx + 4, cy + 17, "TELAIO DEL COCKPIT", LINEA)
    f["gost_b7"].disegna(t, cx + 124, cy + 3, "FOGLIO", TENUE)
    f["gost_b7"].disegna(t, cx + 124, cy + 17, "REV. 1", TENUE)


def _numero(t, f, x, y, n, col=EVIDENZA):
    t.disco(x, y, 6, col)
    f["gost_cifre5"].disegna(t, x, y - 2, str(n), FONDO, allinea="centro")


def t1(f, dati):
    pal = P.costruisci("giorno")
    t = Tela()
    _foglio(t, f, "T1 — ABITACOLO: PIANTA E PROSPETTO", "QUOTE IN MM · DA DATA/COCKPIT/PRIZRAK.TOML")
    b7 = f["gost_b7"]
    ab = dati["abitacolo"]
    legenda = []

    # pianta: il pilota guarda verso l'alto del foglio
    s = 0.27
    ox, oy = 150, 46
    b7.disegna(t, 20, 36, "PIANTA", LINEA)
    largh = ab["larghezza_mm"] / 2
    # tettuccio: arco del parabrezza e fianchi
    arco = [(ox + math.sin(a) * largh * s * 1.05, oy + 18 - math.cos(a) * 30) for a in
            [math.radians(g) for g in range(-90, 91, 10)]]
    t.spezzata(arco, TENUE)
    t.linea(ox - largh * s * 1.05, oy + 18, ox - largh * s * 1.05, oy + 16 + ab["lunghezza_mm"] * s, TENUE)
    t.linea(ox + largh * s * 1.05, oy + 18, ox + largh * s * 1.05, oy + 16 + ab["lunghezza_mm"] * s, TENUE)
    for nome, x0, y0, x1, y1 in ab["pianta"]:
        legenda.append(nome)
        n = len(legenda)
        px0, py0 = ox + x0 * s, oy + 20 + y0 * s
        w, h = (x1 - x0) * s, (y1 - y0) * s
        t.cornice(int(px0), int(py0), max(2, int(w)), max(2, int(h)), LINEA)
        _numero(t, f, int(px0 + w / 2), int(py0 + h / 2), n)
    # quote
    y_q = oy + 26 + ab["lunghezza_mm"] * s
    t.linea(ox - largh * s, y_q, ox + largh * s, y_q, TENUE)
    b7.disegna(t, ox, y_q + 3, f"{ab['larghezza_mm']}", TENUE, allinea="centro")
    xq = ox + largh * s * 1.05 + 10
    t.linea(xq, oy + 20, xq, oy + 20 + ab["lunghezza_mm"] * s, TENUE)
    b7.disegna(t, xq + 4, oy + 20 + ab["lunghezza_mm"] * s / 2, f"{ab['lunghezza_mm']}", TENUE)

    # prospetto del pannello frontale
    s2 = 0.36
    px, pz = 470, 330
    b7.disegna(t, 318, 36, "PROSPETTO DEL PANNELLO FRONTALE (VISTO DAL PILOTA)", LINEA)
    for nome, x0, z0, x1, z1 in ab["prospetto"]:
        legenda.append(nome)
        n = len(legenda)
        qx0, qy1 = px + x0 * s2, pz - z0 * s2
        w, h = (x1 - x0) * s2, (z1 - z0) * s2
        t.cornice(int(qx0), int(qy1 - h), int(w), int(h), LINEA)
        _numero(t, f, int(qx0 + w / 2), int(qy1 - h / 2), n)
    # combinatore dell'HUD e tettuccio in prospetto
    t.linea(px - 110 * s2, pz - 760 * s2, px - 130 * s2, pz - 560 * s2, TENUE)
    t.linea(px + 110 * s2, pz - 760 * s2, px + 130 * s2, pz - 560 * s2, TENUE)
    t.spezzata([(px + math.sin(math.radians(g)) * 440 * s2, pz - 560 * s2 - math.cos(math.radians(g)) * 260 * s2)
                for g in range(-80, 81, 8)], TENUE)
    t.linea(px - 410 * s2, pz + 8, px + 410 * s2, pz + 8, TENUE)
    b7.disegna(t, px, pz + 11, "820", TENUE, allinea="centro")

    # legenda
    lx, ly = 318, 334
    b7.disegna(t, lx, ly, "LEGENDA", LINEA)
    for i, nome in enumerate(legenda):
        col, riga = i // 8, i % 8
        x, y = lx + col * 158, ly + 14 + riga * 11
        if x > 600:
            continue
        _numero(t, f, x + 5, y + 3, i + 1)
        b7.disegna(t, x + 14, y, nome[:26], LINEA)
    return t, pal


def t2(f, dati):
    pal = P.costruisci("giorno")
    t = Tela()
    _foglio(t, f, "T2 — VISTE DELLO SCHERMO E ZONE", "960×540 IN SCALA 1:6 · DA DATA/COCKPIT/PRIZRAK.TOML")
    b7 = f["gost_b7"]
    viste = dati["vista"]
    s = 1 / 6
    for i, v in enumerate(viste):
        col, riga = i % 3, i // 3
        x0, y0 = 22 + col * 206, 48 + riga * 136
        b7.disegna(t, x0, y0 - 11, f"{v['tasto']}  {v['nome'].upper()[:30]}", LINEA)
        t.cornice(x0, y0, int(960 * s), int(540 * s), LINEA)
        if "riquadro" in v:  # le viste non ancora ricomposte: 640×480 in cornice
            qx, qy, qw, qh = v["riquadro"]
            t.cornice(int(x0 + qx * s), int(y0 + qy * s), int(qw * s), int(qh * s), TENUE)
        for zid, zx, zy, zw, zh, cosa in v["zone"]:
            rx, ry, rw, rh = int(x0 + zx * s), int(y0 + zy * s), int(zw * s), int(zh * s)
            evidenza = zid in ("mondo", "immagine", "carta")
            if evidenza:
                t.retino(rx + 1, ry + 1, max(1, rw - 1), max(1, rh - 1), FONDO, RETICOLO, 0.5)
            t.cornice(rx, ry, max(2, rw + 1), max(2, rh + 1), TENUE if evidenza else LINEA)
            if rw > 18 and rh > 9:
                b7.disegna(t, rx + 2, ry + 2, zid.upper()[:max(3, (rw - 4) // 5)], EVIDENZA if not evidenza else LINEA)
    # nota sulla grammatica delle viste
    nx, ny = 22 + 206 * 1 - 206, 48 + 136 * 2
    if len(viste) <= 7:
        testo = ["REGOLE DEL TELAIO",
                 "· OGNI ZONA È UN PANNELLO DEL FILE DATI:",
                 "  STESSO PANNELLO, STESSO DISEGNO IN OGNI VISTA",
                 "· SPO-15, EKRAN, V, H E CARBURANTE SEMPRE",
                 "  VISIBILI NELLE VISTE INTERNE",
                 "· IL CLIC SU UNA ZONA LA PORTA IN PRIMO PIANO",
                 "· TASTI F1–F9 PER LE VISTE, COME IN F-19"]
        for k, r in enumerate(testo):
            b7.disegna(t, nx + 206, ny + k * 11, r, LINEA if k == 0 else TENUE)
    return t, pal


def genera(f, radice, uscita):
    dati = carica(radice)
    cartella = os.path.join(uscita, "telaio")
    os.makedirs(os.path.join(cartella, "anteprime_2x"), exist_ok=True)
    for nome, funz in (("t1_pianta_prospetto", t1), ("t2_viste", t2)):
        t, pal = funz(f, dati)
        t.salva(os.path.join(cartella, nome + ".png"), pal, os.path.join(cartella, "anteprime_2x", nome + ".png"))
        print("scritta telaio/" + nome)
