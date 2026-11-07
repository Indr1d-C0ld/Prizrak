#!/usr/bin/env python3
"""La carta da stampare di tutto il teatro: gli stessi dati, gli stessi segni, gli stessi colori e la stessa scrittura della carta di lavoro del gioco
(engine/app/foglio_carta.cpp, engine/app/luoghi.cpp, engine/app/scena_missione.cpp), ma a 1:500 000 e non più a pixel.

Uso: python3 -I tools/carta/stampa.py [cartella]      di serie extra/carta
Scrive: carta_teatro_A0.pdf       il foglio intero, 841×1189 mm, a 1:500 000, con legenda, piste e canali radio
        carta_teatro_A3.pdf       lo stesso, alla stessa scala, a fogli A3 da unire con 10 mm di sovrapposizione, più il quadro d'unione
        carta_teatro_ginocchio.pdf  tutto il teatro su un A3, solo i nomi che contano: da tenere accanto mentre si vola
        carta_teatro_A0.png       l'immagine del foglio intero, a 200 punti per pollice

Fondo in raster a 10 pixel al millimetro; strade, segni e scritte a vettori nei PDF. Le scritte sono i tratti di tools/stile/glifi_gost.py: il carattere del gioco.
Non tocca niente del gioco: legge solo. Nessun numero casuale: stessi dati, stessa carta."""
import argparse, io, math, os, struct, sys, tomllib

import cairo
import contourpy
import numpy as np
from PIL import Image
from scipy import ndimage

RADICE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(RADICE, "tools", "stile"))
import glifi_gost as glifi  # noqa: E402

DATI = os.path.join(RADICE, "data")
PT = 72.0 / 25.4
Image.MAX_IMAGE_PIXELS = None

# I colori della carta (tools/stile/palette.py, costruisci_carta)
def rgb(r, g, b):
    return (r / 255.0, g / 255.0, b / 255.0)


FOGLIO = (239, 233, 215)
PRATO = (230, 234, 196)
BOSCO, BOSCO_BORDO = (196, 218, 170), (130, 168, 108)
ACQUA, ACQUA_LINEA = (164, 206, 228), (58, 112, 180)
ABITATO, ABITATO_BORDO = (240, 200, 146), (186, 112, 66)
INDUSTRIA, INDUSTRIA_BORDO = (198, 186, 178), (96, 96, 96)
ROCCIA = (208, 198, 182)
CURVE, CURVE_FORTI = (202, 166, 128), (146, 98, 58)
NERO = rgb(30, 30, 30)
ROSSO, BLU = rgb(150, 30, 30), rgb(30, 50, 140)
MATITA_BLU = rgb(50, 80, 190)
RETICOLO = rgb(150, 142, 122)
STRADA = rgb(186, 112, 66)
AUTOSTRADA = rgb(240, 200, 146)
CARTA = rgb(*FOGLIO)

SCALA = 500000.0                # 1:500 000
MM_PER_M = 1000.0 / SCALA       # millimetri sul foglio per metro sul terreno
PX_MM = 10                      # il raster


# ---------- i dati ----------
class Teatro:
    def __init__(self):
        t = tomllib.load(open(f"{DATI}/terreno/fulda/terreno.toml", "rb"))
        self.lat_c, self.lon_c = t["proiezione"]["lat_c"], t["proiezione"]["lon_c"]
        self.R = t["proiezione"]["raggio_m"]
        self.coslat = math.cos(math.radians(self.lat_c))
        self.riquadro = t["riquadro"]
        self.fonti = t["fonti"]
        b = open(f"{DATI}/terreno/fulda/quote.ter", "rb").read()
        _, self.col, self.rig, self.cella, _, _, self.x0, self.y0, sc, off = struct.unpack_from("<4sHHfddffff", b)
        self.quote = np.frombuffer(b, "<u2", self.col * self.rig, 44).reshape(self.rig, self.col).astype(np.float32) * sc + off
        s = open(f"{DATI}/terreno/fulda/suolo.ter", "rb").read()
        self.suolo = np.frombuffer(s, np.uint8, self.col * self.rig, 8).reshape(self.rig, self.col)
        self.luoghi = tomllib.load(open(f"{DATI}/luoghi/luoghi.toml", "rb"))
        self.rete = tomllib.load(open(f"{DATI}/carta/rete.toml", "rb"))["linea"]
        self.elettrica = tomllib.load(open(f"{DATI}/carta/rete_elettrica.toml", "rb"))["tratto"]
        self.aria = tomllib.load(open(f"{DATI}/traffico_aereo/rete.toml", "rb"))
        self.militari = tomllib.load(open(f"{DATI}/traffico_aereo/militari.toml", "rb"))
        self.radio = tomllib.load(open(f"{DATI}/traffico_aereo/radio.toml", "rb"))
        self.corridoi = tomllib.load(open(f"{DATI}/aerei/prizrak/corridoi.toml", "rb"))["via"]
        self.scenario = tomllib.load(open(f"{DATI}/scenari/slice_fulda.toml", "rb"))
        # il foglio della carta, in metri nel piano locale
        self.x_min, self.y_max = self.x0 - self.cella / 2, self.y0 + self.cella / 2
        self.largo_m, self.alto_m = self.col * self.cella, self.rig * self.cella

    def xy(self, lat, lon):
        x = math.radians(lon - self.lon_c) * self.coslat * self.R
        y = math.radians(lat - self.lat_c) * self.R
        return x, y


# Il fondo, come fa foglio_carta.cpp a n = 1 ma senza retino: le stesse tinte, l'ombra da nord-ovest continua, il bordo di boschi e abitati
def fondo(t):
    print("il fondo…", flush=True)
    s = t.suolo
    classi = {0: FOGLIO, 1: PRATO, 2: BOSCO, 3: BOSCO, 4: ACQUA, 5: ABITATO, 6: INDUSTRIA, 7: ROCCIA}
    # latifoglie e conifere fanno un solo bosco. Una maggioranza su 3×3 toglie i pixel isolati; l'acqua resta sempre, come nel gioco
    gruppi = np.where(s == 3, 2, s).astype(np.uint8)
    pesi = np.stack([ndimage.uniform_filter((gruppi == c).astype(np.float32), 3, mode="nearest") for c in range(8)])
    pulito = np.argmax(pesi, axis=0).astype(np.uint8)
    pulito[gruppi == 4] = 4
    piano = np.zeros(s.shape + (3,), np.float32)
    for c, tinta in classi.items():
        piano[pulito == c] = tinta
    for c, bordo in ((2, BOSCO_BORDO), (4, ACQUA_LINEA), (5, ABITATO_BORDO), (6, INDUSTRIA_BORDO)):
        m = pulito == c
        orlo = m & ~ndimage.binary_erosion(m, border_value=1)
        peso = 0.55 if c == 2 else 0.9
        piano[orlo] = piano[orlo] * (1 - peso) + np.array(bordo, np.float32) * peso
    # L'ombra: la stessa pendenza verso nord-ovest. La superficie è un DSM, con le chiome: si liscia un poco
    q = ndimage.gaussian_filter(t.quote, 1.3, mode="nearest")
    p = ((np.roll(q, 1, 1) - np.roll(q, -1, 1)) + (np.roll(q, 1, 0) - np.roll(q, -1, 0))) / (2.0 * t.cella)
    ombra = np.clip(-p * 2.4, -0.2, 0.34)
    luce = np.where(ombra > 0, 1.0 - ombra * 0.8, 1.0 - ombra * 0.12)[..., None]
    piano = np.where((pulito == 4)[..., None], piano, np.clip(piano * luce, 0, 255))
    h, w = int(round(t.alto_m * MM_PER_M * PX_MM)), int(round(t.largo_m * MM_PER_M * PX_MM))
    fatt = (h / t.rig, w / t.col)
    print(f"  {w} × {h} pixel", flush=True)
    grande = np.stack([ndimage.zoom(piano[..., c], fatt, order=1, mode="nearest", grid_mode=True) for c in range(3)], axis=-1)
    grande = np.clip(grande, 0, 255).astype(np.uint8)
    # Le curve ogni 100 m, la quinta più forte, tranne su acqua, abitato e industria: come nel gioco
    print("le curve…", flush=True)
    liscia = ndimage.gaussian_filter(t.quote, 2.0, mode="nearest").astype(np.float64)
    gen = contourpy.contour_generator(z=liscia, name="serial")
    strato = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
    c = cairo.Context(strato)
    c.scale(w / t.col, h / t.rig)
    c.translate(0.5, 0.5)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    for z in np.arange(0, 1200, 100):
        forte = int(z) % 500 == 0
        c.set_source_rgb(*rgb(*(CURVE_FORTI if forte else CURVE)))
        c.set_line_width((0.24 if forte else 0.13) * PX_MM / (w / t.col))
        for linea in gen.lines(float(z)):
            if len(linea) < 12:
                continue
            c.move_to(*linea[0])
            for px, py in linea[1:]:
                c.line_to(px, py)
            c.stroke()
    strato.flush()
    # cairo tiene BGRA premoltiplicato
    a = np.ndarray((h, w, 4), np.uint8, strato.get_data())
    vieta = ndimage.zoom(np.isin(pulito, (4, 5, 6)).astype(np.float32), fatt, order=1, mode="nearest", grid_mode=True) > 0.5
    alfa = (a[..., 3].astype(np.float32) / 255.0) * (~vieta)
    for i in range(3):
        grande[..., i] = np.clip(grande[..., i] * (1 - alfa) + a[..., 2 - i] * (~vieta), 0, 255).astype(np.uint8)
    return grande


def cime(t, passo_mm=19.0, ampio_mm=10.0):
    """La più alta per riquadro, se è la massima anche intorno: foglio_carta.cpp, «le quote»."""
    q = ndimage.gaussian_filter(t.quote, 1.0, mode="nearest")
    passo = int(passo_mm / (t.cella * MM_PER_M))
    ampio = int(ampio_mm / (t.cella * MM_PER_M))
    massimi = ndimage.maximum_filter(q, size=2 * ampio + 1, mode="nearest")
    uscita = []
    for r0 in range(0, t.rig, passo):
        for c0 in range(0, t.col, passo):
            blocco = q[r0:r0 + passo, c0:c0 + passo]
            i = np.unravel_index(np.argmax(blocco), blocco.shape)
            r, co = r0 + i[0], c0 + i[1]
            if q[r, co] >= massimi[r, co] and t.suolo[r, co] != 4 and q[r, co] > 80:
                uscita.append((t.x0 + co * t.cella, t.y0 - r * t.cella, float(t.quote[r, co])))
    return uscita


# ---------- la scrittura del gioco, a tratti ----------
def misura(testo, h):
    u = h / 10.0
    x = 0.0
    for car in testo:
        x += (5.0 if car == " " else glifi.tratti(car)[0] + 1.5 if car in glifi.GLIFI or car in glifi.ACCENTATE else 6.0) * u
    return x


def _via(testo):
    return testo.replace("ª", "a").replace("©", "(C)")


def tratti_testo(c, x, y, testo, h, inclina=0.0):
    """y è la base delle maiuscole; h l'altezza delle maiuscole in mm."""
    u = h / 10.0
    for car in testo:
        if car == " ":
            x += 5.0 * u
            continue
        if car not in glifi.GLIFI and car not in glifi.ACCENTATE:
            x += 6.0 * u
            continue
        w, tr = glifi.tratti(car)
        for pts in tr:
            sx = lambda p: x + (p[0] + 0.5 + (9 - p[1]) * inclina) * u
            sy = lambda p: y + (p[1] - 9.5) * u
            c.move_to(sx(pts[0]), sy(pts[0]))
            if len(pts) == 1:
                c.line_to(sx(pts[0]) + 0.01, sy(pts[0]))
            for p in pts[1:]:
                c.line_to(sx(p), sy(p))
        x += (w + 1.5) * u


def scrivi(c, x, y, testo, h, colore=NERO, allinea=0.0, alone=None, peso=1.0, inclina=0.0):
    testo = _via(testo)
    x -= misura(testo, h) * allinea
    c.save()
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    tratto = h * 0.105 * peso
    if alone is not None:
        tratti_testo(c, x, y, testo, h, inclina)
        c.set_source_rgb(*alone)
        c.set_line_width(tratto + h * 0.26)
        c.stroke()
    tratti_testo(c, x, y, testo, h, inclina)
    c.set_source_rgb(*colore)
    c.set_line_width(tratto)
    c.stroke()
    c.restore()


def scrivi_cirillico(c, x, y, testo, h, colore=NERO, allinea=0.0):
    c.save()
    c.select_font_face("Liberation Sans Narrow", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
    c.set_font_size(h * 1.38)
    ext = c.text_extents(testo)
    c.move_to(x - ext.x_advance * allinea, y)
    c.set_source_rgb(*colore)
    c.show_text(testo)
    c.restore()


# ---------- i segni: luoghi.cpp, gli stessi tratti, in unità che sul gioco erano pixel ----------
class Penna:
    def __init__(self, c, x, y, u, colore):
        self.c, self.x, self.y, self.u, self.col = c, x, y, u, colore
        self.pieni = []

    def l(self, x0, y0, x1, y1):
        c, u = self.c, self.u
        c.move_to(self.x + (x0 + 0.5) * u, self.y + (y0 + 0.5) * u)
        c.line_to(self.x + (x1 + 0.5) * u, self.y + (y1 + 0.5) * u)

    def poli(self, pts, chiudi=False):
        c, u = self.c, self.u
        c.move_to(self.x + (pts[0][0] + 0.5) * u, self.y + (pts[0][1] + 0.5) * u)
        for p in pts[1:]:
            c.line_to(self.x + (p[0] + 0.5) * u, self.y + (p[1] + 0.5) * u)
        if chiudi:
            c.close_path()

    def o(self, x, y, w, h):
        self.c.rectangle(self.x + (x + 0.5) * self.u, self.y + (y + 0.5) * self.u, (w - 1) * self.u, (h - 1) * self.u)

    def cerchio(self, r, cx=0.0, cy=0.0):
        self.c.new_sub_path()
        self.c.arc(self.x + (cx + 0.5) * self.u, self.y + (cy + 0.5) * self.u, r * self.u, 0, 2 * math.pi)

    def pieno(self, x, y, w, h):
        self.pieni.append((self.x + x * self.u, self.y + y * self.u, w * self.u, h * self.u))

    def riempi(self):
        for r in self.pieni:
            self.c.rectangle(*r)
        if self.pieni:
            self.c.fill()


def _segno(p, segno, rango):
    """Il corpo del segno. Il tratto lo fa chi chiama."""
    if segno == "citta":
        if rango == 1:
            p.pieno(-2, -2, 5, 5)
        elif rango == 2:
            p.o(-2, -2, 5, 5)
        else:
            p.o(-1, -1, 3, 3)
    elif segno == "aeroporto":
        p.l(0, -5, 0, 4); p.l(-5, -1, 5, -1); p.l(-3, -2, 3, -2); p.l(-2, 4, 2, 4)
    elif segno == "centrale":
        p.o(-4, -2, 8, 6); p.l(2, -6, 2, -2); p.poli([(-1, -1), (-2, 1), (0, 1), (-1, 3)])
    elif segno == "atomica":
        p.cerchio(4); p.pieno(-1, -1, 3, 3)
    elif segno == "sottostazione":
        p.o(-3, -3, 7, 7); p.poli([(1, -2), (-1, 0), (1, 0), (-1, 2)])
    elif segno == "radar":
        p.poli([(5 * math.sin(math.radians(g)), -5 + 4 * math.cos(math.radians(g))) for g in range(-90, 91, 15)])
        p.l(0, -1, 0, 3); p.l(-2, 3, 2, 3)
    elif segno == "ascolto":
        p.l(0, -6, 0, 2); p.l(-1, 2, 1, 2); p.poli([(-3, -6), (0, -4), (-3, -2)]); p.poli([(3, -6), (0, -4), (3, -2)])
    elif segno in ("sam", "sam_comando"):
        p.l(0, -8, 0, 3); p.l(-3, -5, 0, -8); p.l(3, -5, 0, -8); p.l(-3, 1, 3, 1); p.l(-3, 3, 3, 3)
        if segno == "sam_comando":
            p.pieno(1, -3, 4, 3)
    elif segno == "missili":
        p.l(0, -8, 0, 3); p.l(1, -7, 1, 3); p.l(-2, 3, 0, 0); p.l(3, 3, 1, 0); p.l(-2, 5, 3, 5)
    elif segno == "ponte":
        p.l(-3, -2, 3, -2); p.l(-3, 2, 3, 2)
        for sx in (-1, 1):
            for sy in (-1, 1):
                p.l(sx * 3, sy * 2, sx * 5, sy * 4)
    elif segno == "deposito":
        p.cerchio(3); p.l(-3, 0, 3, 0)
    elif segno == "poligono":
        p.o(-4, -4, 9, 9); p.l(-4, -4, 4, 4); p.l(4, -4, -4, 4)
    elif segno == "posto":
        p.poli([(-4, 3), (0, -4), (4, 3)], True)
    else:   # i reparti: l'asta e la bandiera
        p.l(0, -9, 0, 1); p.l(-1, 1, 1, 1)
        if segno == "crp":
            p.o(1, -9, 9, 6); p.l(4, -9, 4, -4); p.l(7, -9, 7, -4)
        elif segno == "arm":
            p.o(1, -10, 9, 7); p.l(1, -8, 9, -8); p.l(1, -6, 9, -6)
        elif segno == "rgt":
            p.pieno(1, -9, 8, 5)
        elif segno in ("btg", "brg", "div"):
            fine = {"btg": (3, 5, 7, 5, 3), "brg": (8, 7, 6, 5, 4), "div": (8, 7, 5, 7, 8)}[segno]
            for i, f in enumerate(fine):
                p.pieno(1, -9 + i, f, 1)
        else:   # caserma
            p.pieno(1, -9, 5, 3)


def segno(c, x, y, nome, rango, colore, u, alone=True):
    if alone:
        # l'alone color foglio, come negli 8 vicini del gioco
        p = Penna(c, x, y, u, CARTA)
        c.set_source_rgb(*CARTA)
        _segno(p, nome, rango)
        for r in p.pieni:
            c.rectangle(*r)
        c.set_line_width(u * 2.6)
        c.set_line_cap(cairo.LINE_CAP_ROUND)
        c.stroke()
    c.set_source_rgb(*colore)
    p = Penna(c, x, y, u, colore)
    _segno(p, nome, rango)
    c.set_line_width(u * 1.05)
    c.set_line_cap(cairo.LINE_CAP_BUTT)
    c.set_line_join(cairo.LINE_JOIN_MITER)
    c.stroke()
    p.riempi()


def colore_luogo(l):
    # Nostri in rosso, nemico in blu, ma la nostra contraerea e i nostri missili in nero; i civili in nero. scena_missione.cpp
    fz = l.get("fazione", "")
    nostra_nera = fz == "patto" and (l.get("tipo") == "sam" or l.get("segno") == "missili")
    return BLU if fz == "nato" else ROSSO if fz == "patto" and not nostra_nera else NERO


def tutti_i_luoghi(t):
    """luoghi.toml, più i siti e i radar delle altre liste che sono nel teatro e non ci sono già."""
    tutti = [dict(l) for l in t.luoghi["luogo"]]
    def manca(lat, lon, tipo, m=2500.0):
        x, y = t.xy(lat, lon)
        for l in tutti:
            if l["tipo"] == tipo or (tipo == "sam" and l.get("segno") == "missili"):
                xl, yl = t.xy(l["lat"], l["lon"])
                if math.hypot(x - xl, y - yl) < m:
                    return False
        return True
    # Anche i SAM del Patto: la loro lista è nei voli militari. Tutti i nomi veri dei siti di teatro, le batterie della NATO dallo scenario
    for s in t.militari.get("sam", []):
        if manca(s["lat"], s["lon"], "sam"):
            tutti.append({"nome": s["nome"], "tipo": "sam", "lat": s["lat"], "lon": s["lon"], "rango": 2, "fazione": "patto", "segno": "sam"})
    for s in t.scenario.get("siti_teatro", []):
        if manca(s["lat"], s["lon"], "sam"):
            tutti.append({"nome": s["nome"], "tipo": "sam", "lat": s["lat"], "lon": s["lon"], "rango": 2, "fazione": "nato", "segno": "sam"})
    for s in t.aria.get("radar", []):
        if manca(s["lat"], s["lon"], "radar", 4000.0):
            tutti.append({"nome": s["nome"].title(), "tipo": "radar", "lat": s["lat"], "lon": s["lon"], "rango": 3, "fazione": "civile_rft", "segno": "radar"})
    return tutti


# ---------- la carta, su qualunque contesto ----------
class Vista:
    """x, y: dove sta sul foglio l'angolo nord-ovest. mm: millimetri per metro. u: l'unità dei segni. fino: rango massimo delle scritte."""

    def __init__(self, t, x, y, mm, u, fino=3, corpo=1.0, finestra=None, solo_rango=None):
        self.t, self.x, self.y, self.mm, self.u, self.fino, self.corpo, self.solo_rango = t, x, y, mm, u, fino, corpo, solo_rango
        self.w, self.h = t.largo_m * mm, t.alto_m * mm
        self.finestra = finestra or (x, y, x + self.w, y + self.h)

    def p(self, xm, ym):
        return self.x + (xm - self.t.x_min) * self.mm, self.y + (self.t.y_max - ym) * self.mm

    def pll(self, lat, lon):
        return self.p(*self.t.xy(lat, lon))

    def visibile(self, px, py, margine=6.0):
        f = self.finestra
        return f[0] - margine <= px <= f[2] + margine and f[1] - margine <= py <= f[3] + margine


def linea_piatta(c, v, punti, chiudi=False):
    n = len(punti) // 2
    pts = [v.pll(punti[2 * i], punti[2 * i + 1]) for i in range(n)]
    if not any(v.visibile(x, y, 20.0) for x, y in pts):
        return False
    c.move_to(*pts[0])
    for q in pts[1:]:
        c.line_to(*q)
    return True


def rete(c, v, scala_tratti=1.0):
    t = v.t
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    k = scala_tratti
    per_genere = {g: [l for l in t.rete if l["genere"] == g] for g in ("fiumi", "ferrovie", "statali", "autostrade")}
    # i fiumi
    c.set_source_rgb(*rgb(*ACQUA_LINEA))
    c.set_line_width(0.28 * k)
    for l in per_genere["fiumi"]:
        if linea_piatta(c, v, l["punti"]):
            c.stroke()
    # le statali
    c.set_source_rgb(*STRADA)
    c.set_line_width(0.22 * k)
    for l in per_genere["statali"]:
        if linea_piatta(c, v, l["punti"]):
            c.stroke()
    # le ferrovie: nero, con la tacca color carta
    c.set_line_cap(cairo.LINE_CAP_BUTT)
    for larg, col, tratti_ in ((0.42, NERO, None), (0.20, CARTA, [1.4 * k, 1.4 * k])):
        c.set_source_rgb(*col)
        c.set_line_width(larg * k)
        c.set_dash(tratti_ or [])
        for l in per_genere["ferrovie"]:
            if linea_piatta(c, v, l["punti"]):
                c.stroke()
    c.set_dash([])
    # gli elettrodotti, neri a tratti
    c.set_source_rgba(*NERO, 0.75)
    c.set_line_width(0.10 * k)
    c.set_dash([1.0 * k, 0.8 * k])
    for l in t.elettrica:
        if linea_piatta(c, v, l["punti"]):
            c.stroke()
    c.set_dash([])
    # le autostrade: il bordo nero, poi l'anima
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    for larg, col in ((0.62, NERO), (0.36, AUTOSTRADA)):
        c.set_source_rgb(*col)
        c.set_line_width(larg * k)
        for l in per_genere["autostrade"]:
            if linea_piatta(c, v, l["punti"]):
                c.stroke()


def confine(c, v, k=1.0):
    """Il confine fra le due Germanie: nessuna carta del gioco lo disegna, questo segno è nato per la stampa. Tratto e croce, nero sopra una fascia rossa tenue."""
    punti = v.t.aria["confine"]["linea"]
    pts = [v.pll(a, b) for a, b in punti]
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.move_to(*pts[0])
    for q in pts[1:]:
        c.line_to(*q)
    c.set_source_rgba(*rgb(176, 24, 136), 0.22)
    c.set_line_width(2.0 * k)
    c.stroke_preserve()
    c.set_source_rgb(*NERO)
    c.set_line_width(0.34 * k)
    c.set_dash([3.0 * k, 1.2 * k, 0.5 * k, 1.2 * k])
    c.stroke()
    c.set_dash([])


def reticolo(c, v, k=1.0, etichette=True):
    t = v.t
    c.set_source_rgba(*RETICOLO, 0.75)
    c.set_line_width(0.08 * k)
    c.set_dash([0.5 * k, 0.8 * k])
    x_km = math.ceil(t.x_min / 10000.0)
    while x_km * 10000.0 <= t.x_min + t.largo_m:
        px, _ = v.p(x_km * 10000.0, 0)
        c.move_to(px, v.y)
        c.line_to(px, v.y + v.h)
        x_km += 1
    y_km = math.ceil((t.y_max - t.alto_m) / 10000.0)
    while y_km * 10000.0 <= t.y_max:
        _, py = v.p(0, y_km * 10000.0)
        c.move_to(v.x, py)
        c.line_to(v.x + v.w, py)
        y_km += 1
    c.stroke()
    c.set_dash([])
    # croci ogni 30' di latitudine e di longitudine
    c.set_source_rgb(*NERO)
    c.set_line_width(0.14 * k)
    r = t.riquadro
    lat = math.ceil(r["lat_sud"] * 2) / 2
    while lat <= r["lat_nord"]:
        lon = math.ceil(r["lon_ovest"] * 2) / 2
        while lon <= r["lon_est"]:
            px, py = v.pll(lat, lon)
            if v.x < px < v.x + v.w and v.y < py < v.y + v.h:
                c.move_to(px - 2.0 * k, py); c.line_to(px + 2.0 * k, py)
                c.move_to(px, py - 2.0 * k); c.line_to(px, py + 2.0 * k)
            lon += 0.5
        lat += 0.5
    c.stroke()


def cornice(c, v, k=1.0):
    t = v.t
    r = t.riquadro
    fuori = 6.0 * k
    c.set_source_rgb(*NERO)
    c.set_line_width(0.5 * k)
    c.rectangle(v.x, v.y, v.w, v.h)
    c.stroke()
    c.set_line_width(0.9 * k)
    c.rectangle(v.x - fuori, v.y - fuori, v.w + 2 * fuori, v.h + 2 * fuori)
    c.stroke()
    c.set_line_width(0.2 * k)
    h = 2.5 * k
    # le tacche in gradi e primi: ogni 5', più lunghe e col numero ogni 30'
    primi = math.ceil(r["lon_ovest"] * 12)
    while primi / 12.0 <= r["lon_est"]:
        lon = primi / 12.0
        px, _ = v.pll(t.lat_c, lon)
        if v.x <= px <= v.x + v.w:
            lungo = primi % 6 == 0
            for y0, y1 in ((v.y, v.y - (fuori * (1.0 if lungo else 0.35))), (v.y + v.h, v.y + v.h + (fuori * (1.0 if lungo else 0.35)))):
                c.move_to(px, y0); c.line_to(px, y1)
            if lungo:
                nome = f"{int(lon)}°{int(round((lon % 1) * 60)):02d}'E"
                scrivi(c, px + 0.8 * k, v.y - 1.4 * k, nome, h, NERO)
                scrivi(c, px + 0.8 * k, v.y + v.h + 3.9 * k, nome, h, NERO)
        primi += 1
    primi = math.ceil(r["lat_sud"] * 12)
    while primi / 12.0 <= r["lat_nord"]:
        lat = primi / 12.0
        _, py = v.pll(lat, t.lon_c)
        if v.y <= py <= v.y + v.h:
            lungo = primi % 6 == 0
            for x0, x1 in ((v.x, v.x - fuori * (1.0 if lungo else 0.35)), (v.x + v.w, v.x + v.w + fuori * (1.0 if lungo else 0.35))):
                c.move_to(x0, py); c.line_to(x1, py)
            if lungo:
                nome = f"{int(lat)}°{int(round((lat % 1) * 60)):02d}'N"
                c.save(); c.translate(v.x - 1.4 * k, py - 0.8 * k); c.rotate(-math.pi / 2)
                scrivi(c, 0, 0, nome, h, NERO)
                c.restore()
                c.save(); c.translate(v.x + v.w + 3.9 * k, py - 0.8 * k); c.rotate(-math.pi / 2)
                scrivi(c, 0, 0, nome, h, NERO)
                c.restore()
        primi += 1
    c.stroke()


def scala_grafica(c, x, y, mm_per_km, k=1.0):
    """La scala a barre: km, a blocchi alterni."""
    c.set_line_width(0.2 * k)
    h = 1.8 * k
    passo = 10
    for i in range(0, 5):
        c.set_source_rgb(*(NERO if i % 2 == 0 else CARTA))
        c.rectangle(x + i * passo * mm_per_km, y, passo * mm_per_km, h)
        c.fill_preserve()
        c.set_source_rgb(*NERO)
        c.stroke()
    for i in range(0, 6):
        scrivi(c, x + i * passo * mm_per_km, y - 0.9 * k, str(i * passo), 2.2 * k, NERO, 0.5)
    scrivi(c, x + 5 * passo * mm_per_km + 2.0 * k, y + 1.8 * k, "KM", 2.2 * k, NERO)
    # miglia nautiche sotto: la radio e gli strumenti stranieri parlano così
    y2 = y + h + 0.0
    nm = 1.852 * mm_per_km * 5
    for i in range(0, 5):
        c.set_source_rgb(*(CARTA if i % 2 == 0 else NERO))
        c.rectangle(x + i * nm, y2, nm, h * 0.7)
        c.fill_preserve()
        c.set_source_rgb(*NERO)
        c.stroke()
    for i in range(0, 6):
        scrivi(c, x + i * nm, y2 + h * 0.7 + 2.9 * k, str(i * 5), 2.2 * k, NERO, 0.5)
    scrivi(c, x + 5 * nm + 2.0 * k, y2 + h * 0.7 + 2.9 * k, "NM", 2.2 * k, NERO)


class Posti:
    """I nomi non si coprono: una griglia a 0,5 mm di quel che è già occupato."""

    def __init__(self, v):
        self.v = v
        self.n = 2.0
        self.w, self.h = int(v.w * self.n) + 2, int(v.h * self.n) + 2
        self.g = np.zeros((self.h, self.w), bool)

    def _i(self, x0, y0, x1, y1):
        a = int((x0 - self.v.x) * self.n), int((y0 - self.v.y) * self.n), int((x1 - self.v.x) * self.n) + 1, int((y1 - self.v.y) * self.n) + 1
        return a

    def libero(self, x0, y0, x1, y1):
        a, b, cc, d = self._i(x0, y0, x1, y1)
        if a < 0 or b < 0 or cc >= self.w or d >= self.h:
            return False
        return not self.g[b:d, a:cc].any()

    def prendi(self, x0, y0, x1, y1):
        a, b, cc, d = self._i(x0, y0, x1, y1)
        self.g[max(b, 0):max(d, 0), max(a, 0):max(cc, 0)] = True


def altezza_nome(l, corpo):
    r = l.get("rango", 3)
    if l.get("tipo") == "citta":
        return {1: 3.4, 2: 2.6, 3: 1.9}.get(r, 1.9) * corpo
    if l.get("segno") == "sottostazione":
        return 1.45 * corpo
    return {1: 2.4, 2: 2.0, 3: 1.75}.get(r, 1.75) * corpo


def luoghi_e_nomi(c, v, tutti, picchi=None):
    t = v.t
    posti = Posti(v)
    importanza = lambda l: l.get("rango", 3) * 2 + (0 if l.get("tipo") == "citta" else 1) + (3 if l.get("segno") == "sottostazione" else 0)
    ordinati = sorted(tutti, key=importanza)
    # chi sta fuori dal teatro non va sulla carta: Cottbus, che esiste solo per i voli
    ordinati = [l for l in ordinati if t.riquadro["lat_sud"] < l["lat"] < t.riquadro["lat_nord"] and t.riquadro["lon_ovest"] < l["lon"] < t.riquadro["lon_est"]]
    if v.solo_rango:
        ordinati = [l for l in ordinati if l.get("rango", 3) <= v.solo_rango and l.get("segno") != "sottostazione"]
    u = v.u
    # prima tutti i segni, che i nomi non devono coprire. Anche le piste, in scala
    disegnati = []
    for l in reversed(ordinati):
        px, py = v.pll(l["lat"], l["lon"])
        disegnati.append((l, px, py))
        posti.prendi(px - 5 * u, py - 8 * u, px + 6 * u, py + 5 * u)
    for l, px, py in disegnati:
        if not v.visibile(px, py):
            continue
        if l.get("pista_m"):
            a = math.radians(l.get("pista_prua", 0.0))
            mezza = l["pista_m"] * 0.5 * v.mm
            dx, dy = math.sin(a) * mezza, -math.cos(a) * mezza
            c.set_line_cap(cairo.LINE_CAP_BUTT)
            c.set_line_width(max(0.5 * u, 0.35))
            c.set_source_rgb(*CARTA)
            c.move_to(px - dx * 1.08, py - dy * 1.08); c.line_to(px + dx * 1.08, py + dy * 1.08)
            c.set_line_width(max(0.5 * u, 0.35) + 0.3)
            c.stroke()
            c.set_source_rgb(*NERO)
            c.set_line_width(max(0.5 * u, 0.35))
            c.move_to(px - dx, py - dy); c.line_to(px + dx, py + dy)
            c.stroke()
        segno(c, px, py, l.get("segno", "citta"), l.get("rango", 3), colore_luogo(l), u)
    # i nomi: quattro posti come nel gioco, poi quattro di riserva più lontani. Chi non trova posto salta, e si conta
    saltati = []
    for l in ordinati:
        if l.get("rango", 3) > v.fino:
            continue
        px, py = v.pll(l["lat"], l["lon"])
        h = altezza_nome(l, v.corpo)
        nome = _via(l["nome"])
        L = misura(nome, h)
        sx, sd = 8.9 * u, 7.9 * u      # il segno occupa da -5 a +6 di lato, da -8 a +5 in altezza; la griglia è di 0,5 mm
        su, giu = py - 10.6 * u, py + 7.0 * u + h
        candidati = [(px + sx, py + h * 0.5), (px - sd - L, py + h * 0.5), (px - L * 0.5, su), (px - L * 0.5, giu),
                     (px + sx, su), (px + sx, giu), (px - sd - L, su), (px - sd - L, giu)]
        fatto = False
        for x0, yb in candidati:
            box = (x0 - 0.3, yb - h - 0.3, x0 + L + 0.3, yb + 0.5)
            if posti.libero(*box):
                posti.prendi(*box)
                if v.visibile(x0, yb, L + 2):
                    scrivi(c, x0, yb, nome, h, colore_luogo(l) if l.get("tipo") != "citta" else NERO, alone=CARTA)
                fatto = True
                break
        if not fatto:
            # più lontano, col filo: ogni posto deve avere il suo nome
            for raggio in (9.0, 13.0, 18.0, 24.0, 32.0, 45.0, 60.0):
                for g in range(0, 360, 30):
                    xf, yf = px + raggio * math.cos(math.radians(g)), py + raggio * math.sin(math.radians(g))
                    x0 = xf if math.cos(math.radians(g)) >= 0 else xf - L
                    box = (x0 - 0.3, yf - h - 0.3, x0 + L + 0.3, yf + 0.5)
                    if posti.libero(*box):
                        posti.prendi(*box)
                        if v.visibile(x0, yf, L + 2):
                            c.set_source_rgb(*(colore_luogo(l) if l.get("tipo") != "citta" else NERO))
                            c.set_line_width(0.09)
                            c.move_to(px, py); c.line_to(xf if math.cos(math.radians(g)) >= 0 else xf, yf - h * 0.4); c.stroke()
                            scrivi(c, x0, yf, nome, h, colore_luogo(l) if l.get("tipo") != "citta" else NERO, alone=CARTA)
                        fatto = True
                        break
                if fatto:
                    break
        if not fatto:
            saltati.append(nome)
    # i toponimi: l'inclinato del gioco, blu sull'acqua, bruno sui rilievi, larghi
    for tp in t.luoghi["toponimo"]:
        if v.solo_rango and tp.get("rango", 3) > v.solo_rango:
            continue
        px, py = v.pll(tp["lat"], tp["lon"])
        h = ({1: 5.5, 2: 4.0}.get(tp.get("rango", 3), 3.0)) * v.corpo
        col = rgb(*ACQUA_LINEA) if tp.get("genere") in ("acqua", "fiume", "lago") else rgb(*CURVE_FORTI)
        # allargato e spaziato, come sulle carte vere
        testo = " ".join(tp["nome"])  if tp.get("rango", 3) == 1 and len(tp["nome"]) < 16 else tp["nome"]
        L = misura(testo, h)
        for dx, dy in ((0, 0), (0, -2.0 * h), (0, 2.0 * h), (L * 0.4, 0), (-L * 0.4, 0), (L * 0.4, -2.0 * h), (-L * 0.4, 2.0 * h), (0, -4.0 * h), (0, 4.0 * h)):
            qx, qy = px + dx, py + dy
            if posti.libero(qx - L / 2, qy - h, qx + L / 2, qy + 0.3):
                posti.prendi(qx - L / 2, qy - h, qx + L / 2, qy + 0.3)
                if v.visibile(qx, qy, L):
                    scrivi(c, qx, qy, testo, h, col, 0.5, alone=CARTA, peso=0.85, inclina=0.2)
                break
    # le quote: il triangolino e il numero
    for xm, ym, q in picchi or []:
        px, py = v.p(xm, ym)
        h = 1.7 * v.corpo
        testo = str(int(round(q)))
        L = misura(testo, h)
        if posti.libero(px - 1, py - 2.2, px + 1.2 + L, py + 1.0):
            posti.prendi(px - 1, py - 2.2, px + 1.2 + L, py + 1.0)
            if v.visibile(px, py):
                c.set_source_rgb(*rgb(*CURVE_FORTI))
                c.move_to(px - 0.7, py + 0.4); c.line_to(px, py - 0.75); c.line_to(px + 0.7, py + 0.4); c.close_path(); c.fill()
                scrivi(c, px + 1.1, py + 0.6, testo, h, rgb(*CURVE_FORTI), alone=CARTA, peso=0.8)
    if saltati:
        print("  nomi senza posto:", saltati, flush=True)
    return saltati


def corridoi(c, v, k=1.0):
    """Le vie sicure: a tratti lunghi, il blu dei nostri del gioco. Col nome."""
    c.set_source_rgb(*MATITA_BLU)
    c.set_line_width(0.4 * k)
    c.set_dash([3.0 * k, 1.0 * k])
    for via in v.t.corridoi:
        pts = [v.pll(a, b) for a, b in via["punti"]]
        c.move_to(*pts[0])
        for q in pts[1:]:
            c.line_to(*q)
        c.stroke()
    c.set_dash([])
    for via in v.t.corridoi:
        a, b = via["punti"][0], via["punti"][-1]
        px, py = v.pll(a[0] + (b[0] - a[0]) * 0.62, a[1] + (b[1] - a[1]) * 0.62)
        scrivi(c, px + 1.5, py - 1.0, via["nome"], 2.2 * k, MATITA_BLU, alone=CARTA)


def punti_radio(c, v, k=1.0):
    """I punti delle rotte civili che si sentono alla radio: FUL, MAS, ... Un triangolino vuoto."""
    punti = v.t.aria.get("punti", {})
    for nome, (lat, lon) in punti.items():
        px, py = v.pll(lat, lon)
        if not (v.x < px < v.x + v.w and v.y < py < v.y + v.h):
            continue
        c.set_source_rgb(*BLU)
        c.set_line_width(0.2 * k)
        c.move_to(px - 1.1 * k, py + 0.8 * k); c.line_to(px, py - 1.1 * k); c.line_to(px + 1.1 * k, py + 0.8 * k); c.close_path(); c.stroke()
        scrivi(c, px + 1.5 * k, py + 2.2 * k, nome, 1.6 * k, BLU, alone=CARTA)


def disegna_raster(c, v, sup):
    c.save()
    c.rectangle(v.x, v.y, v.w, v.h)
    c.clip()
    c.translate(v.x, v.y)
    c.scale(v.w / sup.get_width(), v.h / sup.get_height())
    c.set_source_surface(sup, 0, 0)
    c.get_source().set_filter(cairo.FILTER_BILINEAR)
    c.paint()
    c.restore()


def carta_intera(c, v, sup, tutti, picchi, k=1.0):
    disegna_raster(c, v, sup)
    c.save()
    c.rectangle(v.x, v.y, v.w, v.h)
    c.clip()
    rete(c, v, k)
    confine(c, v, k)
    reticolo(c, v, k)
    corridoi(c, v, k)
    punti_radio(c, v, k)
    luoghi_e_nomi(c, v, tutti, picchi)
    c.restore()
    cornice(c, v, k)


# ---------- il cartiglio e i margini del foglio grande ----------
def intestazione(c, x, y, largo, k=1.0):
    scrivi_cirillico(c, x, y + 14 * k, "ПРИЗРАК", 15 * k, NERO)
    scrivi(c, x + 100 * k, y + 7 * k, "CARTA DI TUTTO IL TEATRO", 7.5 * k, NERO, peso=1.1)
    scrivi(c, x + 100 * k, y + 15 * k, "GERMANIA CENTRALE, 1986 - FULDA", 5.0 * k, NERO)
    scrivi(c, x + largo, y + 7 * k, "SCALA 1:500 000", 6.0 * k, NERO, 1.0, peso=1.1)
    scrivi(c, x + largo, y + 13 * k, "1 CM = 5 KM", 3.6 * k, NERO, 1.0)
    # Il timbro, tondo come quelli veri non è: un riquadro rosso
    c.save()
    c.translate(x + largo - 142 * k, y + 1 * k)
    c.rotate(-0.035)
    c.set_source_rgb(*ROSSO)
    c.set_line_width(0.7 * k)
    c.rectangle(0, 0, 66 * k, 15 * k)
    c.stroke()
    scrivi_cirillico(c, 33 * k, 6.3 * k, "СОВЕРШЕННО СЕКРЕТНО", 3.8 * k, ROSSO, 0.5)
    scrivi_cirillico(c, 33 * k, 12.1 * k, "ЭКЗ. № 1  ·  ОБЪЕКТ «СОСНА»", 3.0 * k, ROSSO, 0.5)
    c.restore()


def legenda(c, x, y, largo, k=1.0):
    scrivi(c, x, y, "LEGENDA", 4.2 * k, NERO, peso=1.1)
    y += 3.0 * k
    c.set_line_width(0.3 * k); c.set_source_rgb(*NERO); c.move_to(x, y); c.line_to(x + largo, y); c.stroke()
    u = 0.42 * k
    h = 2.6 * k
    colonne = 3
    passo_y = 8.0 * k
    voci = [
        ("citta", 1, NERO, "CITTÀ PRINCIPALE"), ("citta", 2, NERO, "CITTÀ"), ("citta", 3, NERO, "CITTÀ MINORE"),
        ("aeroporto", 1, ROSSO, "AEROPORTO DEL PATTO, CON LA PISTA"), ("aeroporto", 1, BLU, "AEROPORTO DELLA NATO"), ("aeroporto", 1, NERO, "AEROPORTO CIVILE"),
        ("centrale", 1, NERO, "CENTRALE ELETTRICA"), ("atomica", 1, NERO, "CENTRALE ATOMICA"), ("sottostazione", 1, NERO, "SOTTOSTAZIONE"),
        ("radar", 1, BLU, "RADAR"), ("ascolto", 1, BLU, "POSTO D'ASCOLTO"), ("sam", 1, BLU, "SAM DELLA NATO"),
        ("sam", 1, NERO, "SAM NOSTRO: IN NERO"), ("sam_comando", 1, BLU, "SAM, COMANDO DI BATTERIA"), ("missili", 1, NERO, "MISSILI NOSTRI"), ("missili", 1, BLU, "MISSILI NATO"),
        ("btg", 1, BLU, "BATTAGLIONE"), ("rgt", 1, BLU, "REGGIMENTO"), ("brg", 1, BLU, "BRIGATA"), ("div", 1, ROSSO, "DIVISIONE"), ("crp", 1, ROSSO, "CORPO"), ("arm", 1, ROSSO, "ARMATA"), ("caserma", 1, BLU, "CASERMA"),
        ("ponte", 1, NERO, "PONTE"), ("deposito", 1, BLU, "DEPOSITO"), ("poligono", 1, BLU, "POLIGONO"), ("posto", 1, BLU, "POSTO DI CONFINE"),
    ]
    larg_col = largo / colonne
    for i, (s, r, col, nome) in enumerate(voci):
        cx = x + 6 * k + (i % colonne) * larg_col
        cy = y + 7 * k + (i // colonne) * passo_y
        segno(c, cx, cy, s, r, col, u, alone=False)
        scrivi(c, cx + 7 * k, cy + 1.2 * k, nome, h, NERO)
    yy = y + 7 * k + ((len(voci) + colonne - 1) // colonne) * passo_y
    # le linee
    def linea(col_i, riga, disegna, nome):
        x0 = x + 1 * k + col_i * larg_col
        y0 = yy + riga * passo_y
        disegna(x0, y0, 11 * k)
        scrivi(c, x0 + 14 * k, y0 + 1.2 * k, nome, h, NERO)
    def trat(col, larg, dash=None, cap=cairo.LINE_CAP_BUTT):
        def f(x0, y0, l):
            c.set_line_cap(cap); c.set_source_rgb(*col); c.set_line_width(larg * k); c.set_dash(dash or [])
            c.move_to(x0, y0); c.line_to(x0 + l, y0); c.stroke(); c.set_dash([])
        return f
    def due(a, b):
        def f(x0, y0, l):
            a(x0, y0, l); b(x0, y0, l)
        return f
    def confine_l(x0, y0, l):
        c.set_source_rgba(*rgb(176, 24, 136), 0.22); c.set_line_width(2.0 * k); c.move_to(x0, y0); c.line_to(x0 + l, y0); c.stroke()
        trat(NERO, 0.34, [3.0 * k, 1.2 * k, 0.5 * k, 1.2 * k])(x0, y0, l)
    linee = [(due(trat(NERO, 0.62), trat(AUTOSTRADA, 0.36)), "AUTOSTRADA"), (trat(STRADA, 0.22), "STATALE"), (due(trat(NERO, 0.42), trat(CARTA, 0.2, [1.4 * k, 1.4 * k])), "FERROVIA"),
             (trat(NERO, 0.10, [1.0 * k, 0.8 * k]), "ELETTRODOTTO"), (trat(rgb(*ACQUA_LINEA), 0.28), "FIUME"), (confine_l, "CONFINE FRA LE DUE GERMANIE"),
             (trat(MATITA_BLU, 0.4, [3.0 * k, 1.0 * k]), "VIA SICURA PER RIENTRARE"), (trat(rgb(*CURVE), 0.13), "CURVA OGNI 100 M"), (trat(rgb(*CURVE_FORTI), 0.24), "CURVA OGNI 500 M")]
    for i, (f, nome) in enumerate(linee):
        linea(i % colonne, i // colonne, f, nome)
    yy2 = yy + ((len(linee) + colonne - 1) // colonne) * passo_y
    tinte = [(FOGLIO, "CAMPI"), (PRATO, "PRATI"), (BOSCO, "BOSCO"), (ACQUA, "ACQUA"), (ABITATO, "ABITATO"), (INDUSTRIA, "INDUSTRIA"), (ROCCIA, "ROCCIA")]
    for i, (col, nome) in enumerate(tinte):
        x0 = x + 1 * k + (i % colonne) * larg_col
        y0 = yy2 + (i // colonne) * (passo_y - 1.5 * k)
        c.set_source_rgb(*rgb(*col)); c.rectangle(x0, y0 - 2 * k, 11 * k, 4 * k); c.fill_preserve()
        c.set_source_rgb(*NERO); c.set_line_width(0.12 * k); c.stroke()
        scrivi(c, x0 + 14 * k, y0 + 1.2 * k, nome, h, NERO)
    return yy2 + 3 * (passo_y - 1.5 * k)


def tavola_piste(c, x, y, largo, t, k=1.0):
    scrivi(c, x, y, "LE PISTE", 4.2 * k, NERO, peso=1.1)
    y += 3.0 * k
    c.set_line_width(0.3 * k); c.set_source_rgb(*NERO); c.move_to(x, y); c.line_to(x + largo, y); c.stroke()
    y += 4.6 * k
    piste = [l for l in t.luoghi["luogo"] if l.get("pista_m")]
    ordine = {"patto": 0, "civile_rdt": 1, "nato": 2, "civile_rft": 3}
    piste.sort(key=lambda l: (ordine.get(l.get("fazione"), 9), l["nome"]))
    h = 2.25 * k
    r = 4.0 * k
    n_col = 3
    lc = largo / n_col
    per = math.ceil(len(piste) / n_col)
    for i, l in enumerate(piste):
        cx = x + (i // per) * lc
        cy = y + (i % per) * r
        col = colore_luogo(l)
        scrivi(c, cx, cy, _via(l["nome"])[:32], h, col)
        p = l.get("pista_prua", 0.0)
        ric = (p + 180.0) % 360.0
        scrivi(c, cx + lc - 3 * k, cy, f"{int(round(min(p, ric))):03d}/{int(round(max(p, ric))):03d}  {int(l['pista_m'])} M", h, col, 1.0)
    y += per * r + 1.0 * k
    scrivi(c, x, y, "ROSSO NOSTRI, BLU NATO, NERO CIVILI. PRUA VERA IN GRADI; LUNGHEZZA IN METRI. IN GIOCO: TASTO ; PER LA GUIDA ALL'ATTERRAGGIO.", h * 0.9, NERO)
    return y + 4 * k


def tavola_radio(c, x, y, largo, t, k=1.0):
    scrivi(c, x, y, "I CANALI RADIO", 4.2 * k, NERO, peso=1.1)
    y += 3.0 * k
    c.set_line_width(0.3 * k); c.set_source_rgb(*NERO); c.move_to(x, y); c.line_to(x + largo, y); c.stroke()
    y += 4.6 * k
    h = 2.25 * k
    r = 4.0 * k
    canali = t.radio["canale"]
    n_col = 2
    lc = largo / n_col
    per = math.ceil((len(canali) + 1) / n_col)
    righe = [(f"{t.radio['soccorso_khz'] / 1000.0:.3f}", "GUARDIA, SOCCORSO", "")] + [(f"{ca['khz'] / 1000.0:.3f}", ca["stazione"], ca.get("genere", "").upper()) for ca in sorted(canali, key=lambda q: q["khz"])]
    for i, (mhz, nome, gen) in enumerate(righe):
        cx = x + (i // per) * lc
        cy = y + (i % per) * r
        scrivi(c, cx, cy, mhz, h, NERO, peso=1.1)
        scrivi(c, cx + 15 * k, cy, nome[:24], h, NERO)
        scrivi(c, cx + lc - 3 * k, cy, gen[:9], h * 0.85, NERO, 1.0)
    return y + per * r + 2 * k


def note(c, x, y, largo, t, k=1.0):
    scrivi(c, x, y, "NOTE", 4.2 * k, NERO, peso=1.1)
    y += 3.0 * k
    c.set_line_width(0.3 * k); c.set_source_rgb(*NERO); c.move_to(x, y); c.line_to(x + largo, y); c.stroke()
    y += 4.8 * k
    righe = [
        "QUOTE IN METRI. CURVE OGNI 100 M, SUL MODELLO DI SUPERFICIE DEL GIOCO: COMPRENDONO LE CHIOME DEL BOSCO.",
        "LA CARTA È IN PROIEZIONE EQUIRETTANGOLARE ATTORNO A 50°36'N 9°54'E: QUELLA DEL GIOCO. NORD IN ALTO.",
        "IL RETICOLO È OGNI 10 KM SUL PIANO LOCALE DEL GIOCO; LE CROCI SONO OGNI 30' DI LATITUDINE E DI LONGITUDINE.",
        "SITI E REPARTI SONO QUELLI DEL 1986 NEL GIOCO. MOLTE POSIZIONI VENGONO DA FONTI APERTE, ALTRE SONO STIME.",
        "L'OGGETTO «SOSNA» E IL PRIZRAK SONO INVENZIONI DEL GIOCO. CARTA DI UN GIOCO: NON SERVE PER NAVIGARE.",
        "LA MINACCIA DI UNA MISSIONE PUÒ ESSERE DIVERSA DA QUELLA QUI SEGNATA: FA FEDE IL BRIEFING.",
        "IL CONFINE NON SI VEDE SULLE CARTE DEL GIOCO: IL SUO SEGNO È SOLO DI QUESTA STAMPA.",
        "DATI: COPERNICUS GLO-90 PER IL RILIEVO, CORINE LAND COVER PER IL SUOLO. PRODOTTI CON DATI COPERNICUS.",
        "STRADE, FERROVIE, FIUMI, ELETTRODOTTI: © OPENSTREETMAP CONTRIBUTORS, ODBL. GENERATA DA TOOLS/CARTA/STAMPA.PY.",
    ]
    for r in righe:
        scrivi(c, x, y, r, 2.25 * k, NERO)
        y += 4.1 * k
    return y


def foglio_a0(t, sup, tutti, picchi, c):
    # 841×1189. La carta a 1:500 000 è 720 per 734 mm
    x_carta = (841.0 - t.largo_m * MM_PER_M) / 2.0
    v = Vista(t, x_carta, 88.0, MM_PER_M, 0.32)
    c.set_source_rgb(*rgb(246, 241, 226))
    c.paint()
    largo = v.w
    intestazione(c, v.x, 34.0, largo, 1.45)
    carta_intera(c, v, sup, tutti, picchi)
    # i margini sotto la carta
    y0 = v.y + v.h + 26.0
    # scala
    scala_grafica(c, v.x + largo - 130.0, v.y + v.h + 12.0, MM_PER_M * 1000.0, 1.3)
    legenda(c, v.x, y0, largo * 0.5, 1.6)
    x2 = v.x + largo * 0.53
    largo2 = largo * 0.47
    ypiste = tavola_piste(c, x2, y0, largo2, t, 1.5)
    yr = tavola_radio(c, x2, ypiste + 8.0, largo2, t, 1.5)
    note(c, x2, yr + 8.0, largo2, t, 1.5)
    return v


def scrivi_a0(t, sup, jpeg, tutti, picchi, cartella):
    percorso = f"{cartella}/carta_teatro_A0.pdf"
    print("il foglio intero, PDF…", flush=True)
    s = cairo.PDFSurface(percorso, 841 * PT, 1189 * PT)
    s.set_metadata(cairo.PDF_METADATA_TITLE, "Prizrak: carta di tutto il teatro, 1:500 000")
    s.set_metadata(cairo.PDF_METADATA_SUBJECT, "Germania centrale, 1986. Carta di un gioco")
    c = cairo.Context(s)
    c.scale(PT, PT)
    v = foglio_a0(t, sup, tutti, picchi, c)
    s.finish()
    print("  ", percorso, os.path.getsize(percorso) // 1000000, "MB", flush=True)
    # la stessa cosa a pixel
    print("il foglio intero, PNG…", flush=True)
    dpi = 200
    scala = dpi / 25.4
    w, h = int(841 * scala), int(1189 * scala)
    im = cairo.ImageSurface(cairo.FORMAT_RGB24, w, h)
    c = cairo.Context(im)
    c.scale(scala, scala)
    foglio_a0(t, sup, tutti, picchi, c)
    im.flush()
    a = np.ndarray((h, w, 4), np.uint8, im.get_data())[..., [2, 1, 0]]
    Image.fromarray(a).save(f"{cartella}/carta_teatro_A0.png", dpi=(dpi, dpi), optimize=False, compress_level=6)
    print("  ", os.path.getsize(f"{cartella}/carta_teatro_A0.png") // 1000000, "MB", flush=True)
    return v


def scrivi_a3(t, sup, tutti, picchi, cartella):
    """Lo stesso foglio, fogli A3 orizzontali, alla stessa scala: per la stampante di casa. Margine di 8 mm per la stampante, 10 di sovrapposizione."""
    print("i fogli A3…", flush=True)
    percorso = f"{cartella}/carta_teatro_A3.pdf"
    W, H = 420.0, 297.0
    m = 8.0
    utile_w, utile_h = W - 2 * m, H - 2 * m - 8.0
    x_carta = 0.0
    v0 = Vista(t, x_carta, 0.0, MM_PER_M, 0.32)
    passo_w, passo_h = utile_w - 10.0, utile_h - 10.0
    n_c = math.ceil((v0.w - 10.0) / passo_w)
    n_r = math.ceil((v0.h - 10.0) / passo_h)
    s = cairo.PDFSurface(percorso, W * PT, H * PT)
    s.set_metadata(cairo.PDF_METADATA_TITLE, "Prizrak: carta del teatro a fogli A3, 1:500 000")
    c = cairo.Context(s)
    # prima pagina: il quadro d'unione, con legenda
    c.save()
    c.scale(PT, PT)
    c.set_source_rgb(*rgb(246, 241, 226)); c.paint()
    scrivi_cirillico(c, m + 2, m + 12, "ПРИЗРАК", 9)
    scrivi(c, m + 62, m + 7, "CARTA DEL TEATRO, 1:500 000", 4.6, NERO, peso=1.1)
    scrivi(c, m + 62, m + 13, f"{n_c * n_r} FOGLI A3 DA UNIRE: STAMPARE AL 100%, SENZA ADATTARE. 10 MM DI SOVRAPPOSIZIONE.", 2.6, NERO)
    vq = Vista(t, m + 2, m + 26, 180.0 / t.largo_m, 0.2, solo_rango=1, corpo=0.8)
    disegna_raster(c, vq, sup)
    for i in range(n_c):
        for j in range(n_r):
            k = vq.mm / MM_PER_M
            x0, y0 = vq.x + i * passo_w * k, vq.y + j * passo_h * k
            c.set_source_rgb(*ROSSO); c.set_line_width(0.3)
            c.rectangle(x0, y0, min(utile_w * k, vq.x + vq.w - x0), min(utile_h * k, vq.y + vq.h - y0)); c.stroke()
            scrivi(c, x0 + 2, y0 + 5.5, f"{j + 1}{chr(65 + i)}", 3.8, ROSSO, alone=CARTA)
    legenda(c, m + 2 + 196, m + 30, 200, 0.92)
    c.restore()
    c.show_page()
    for j in range(n_r):
        for i in range(n_c):
            c.save()
            c.scale(PT, PT)
            c.set_source_rgb(1, 1, 1); c.paint()
            ox, oy = m - i * passo_w, m - j * passo_h
            finestra = (m, m, m + utile_w, m + utile_h)
            v = Vista(t, ox, oy, MM_PER_M, 0.32, finestra=finestra)
            c.rectangle(m, m, utile_w, utile_h)
            c.clip()
            c.rectangle(v.x, v.y, v.w, v.h)
            c.clip()
            disegna_raster(c, v, sup)
            rete(c, v)
            confine(c, v)
            reticolo(c, v)
            corridoi(c, v)
            punti_radio(c, v)
            luoghi_e_nomi(c, v, tutti, picchi)
            c.reset_clip()
            c.set_source_rgb(*NERO)
            c.set_line_width(0.2)
            c.rectangle(m, m, utile_w, utile_h)
            c.stroke()
            scrivi(c, m, H - m - 1.5, f"PRIZRAK, CARTA DEL TEATRO 1:500 000. FOGLIO {j + 1}{chr(65 + i)}. A DESTRA {j + 1}{chr(66 + i) if i + 1 < n_c else '-'}, SOTTO {j + 2 if j + 1 < n_r else '-'}{chr(65 + i)}. © OPENSTREETMAP, COPERNICUS", 2.6, NERO)
            c.restore()
            c.show_page()
    s.finish()
    print("  ", percorso, os.path.getsize(percorso) // 1000000, "MB", n_c, "×", n_r, flush=True)


def scrivi_ginocchio(t, sup, tutti, cartella):
    """Tutto il teatro su un A3 verticale, solo i nomi di rango 1 e 2: da tenere accanto mentre si vola."""
    print("il foglio da ginocchio…", flush=True)
    percorso = f"{cartella}/carta_teatro_ginocchio.pdf"
    W, H = 297.0, 420.0
    s = cairo.PDFSurface(percorso, W * PT, H * PT)
    s.set_metadata(cairo.PDF_METADATA_TITLE, "Prizrak: il teatro su un foglio A3")
    c = cairo.Context(s)
    c.scale(PT, PT)
    c.set_source_rgb(*rgb(246, 241, 226)); c.paint()
    largo = W - 26.0
    mm = largo / t.largo_m
    v = Vista(t, 13.0, 34.0, mm, 0.19, fino=2, corpo=0.82, solo_rango=2)
    k = 0.62
    scrivi_cirillico(c, v.x, 22, "ПРИЗРАК", 10, NERO)
    scrivi(c, v.x + 66, 16, "IL TEATRO", 5.0, NERO, peso=1.1)
    scala = 1.0 / (mm / 1000.0) / 1.0
    scrivi(c, v.x + 66, 22, f"SCALA 1:{int(round(scala / 1000.0)) * 1000:,}".replace(",", " "), 3.0, NERO)
    carta_intera(c, v, sup, tutti, [], k)
    scala_grafica(c, v.x + 2, v.y + v.h + 11, mm * 1000.0, 0.8)
    scrivi(c, v.x + largo, v.y + v.h + 13, "ROSSO NOSTRI, BLU NATO, NERO CIVILI E NOSTRI SAM. © OPENSTREETMAP, COPERNICUS", 2.2, NERO, 1.0)
    y0 = v.y + v.h + 21
    legenda(c, v.x, y0, largo * 0.52, 0.58)
    tavola_piste(c, v.x + largo * 0.55, y0, largo * 0.45, t, 0.56)
    tavola_radio(c, v.x + largo * 0.55, y0 + 44, largo * 0.45, t, 0.56)
    s.finish()
    print("  ", percorso, os.path.getsize(percorso) // 1000000, "MB", flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cartella", nargs="?", default=os.path.join(RADICE, "extra", "carta"))
    ap.add_argument("--prova", action="store_true", help="solo il foglio intero in PNG, per vedere")
    a = ap.parse_args()
    os.makedirs(a.cartella, exist_ok=True)
    t = Teatro()
    pixel = fondo(t)
    h, w = pixel.shape[:2]
    print("il JPEG del fondo…", flush=True)
    b = io.BytesIO()
    Image.fromarray(pixel).save(b, "JPEG", quality=92, subsampling=0, optimize=True, dpi=(254, 254))
    jpeg = b.getvalue()
    print("  ", len(jpeg) // 1000000, "MB", flush=True)
    # una sola immagine per tutte le pagine dei PDF: il JPEG, e cairo non la ripete
    bgr = np.zeros((h, w, 4), np.uint8)
    bgr[..., 0], bgr[..., 1], bgr[..., 2], bgr[..., 3] = pixel[..., 2], pixel[..., 1], pixel[..., 0], 255
    sup = cairo.ImageSurface.create_for_data(bgr, cairo.FORMAT_RGB24, w, h)
    sup.set_mime_data(cairo.MIME_TYPE_JPEG, jpeg)
    sup.set_mime_data(cairo.MIME_TYPE_UNIQUE_ID, b"prizrak-fondo-teatro")
    tutti = tutti_i_luoghi(t)
    print("luoghi:", len(tutti), flush=True)
    picchi = cime(t)
    print("quote:", len(picchi), flush=True)
    scrivi_a0(t, sup, jpeg, tutti, picchi, a.cartella)
    if not a.prova:
        scrivi_a3(t, sup, tutti, picchi, a.cartella)
        scrivi_ginocchio(t, sup, tutti, a.cartella)


if __name__ == "__main__":
    main()
