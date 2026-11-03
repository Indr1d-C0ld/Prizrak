"""La torretta ottica e laser del Prizrak per le tavole di concept (docs/02_concept_torretta_ottica.md).

Un piccolo mondo attorno a una batteria I-HAWK in metri, disegnato alla scala chiesta (metri per pixel), poi
visto da un canale (TV, bassa luminosità, termico «1989») e messo in una pagina dell'MFD a 128×112.
"""
import math

import numpy as np

import palette as P
from tavola6_sensori import MAT, NOMI
from tela import BAYER4, Tela

M = {n: i for i, n in enumerate(NOMI)}


def _hash(a, b, seme=0):
    h = (a * 73856093) ^ (b * 19349663) ^ (seme * 83492791)
    return (h ^ (h >> 13)) * 1274126177 & 0x7fffffff


def mondo(scala, cx, cy, w, h):
    """Mappa dei materiali di w×h pixel centrata sul punto (cx, cy) in metri, a `scala` metri per pixel."""
    ys, xs = np.mgrid[0:h, 0:w].astype(float)
    wx = cx + (xs - w / 2) * scala
    wy = cy - (ys - h / 2) * scala
    hc = _hash(np.floor(wx / 70).astype(np.int64), np.floor(wy / 220).astype(np.int64), 1)
    mat = np.where(hc % 100 < 45, M["campo"], M["prato"])
    bosco = (np.sin(wx / 310) + np.sin(wy / 240 + 1.3) + 0.6 * np.sin((wx + wy) / 130)) > 1.1
    mat = np.where(bosco, M["bosco"], mat)
    t = Tela(w, h)
    t.pix = mat.astype(np.uint8)

    def p(x, y):
        return (w / 2 + (x - cx) / scala, h / 2 - (y - cy) / scala)

    def strada(a, b, larg, m):
        (xa, ya), (xb, yb) = p(*a), p(*b)
        lp = max(1.0, larg / scala)
        dx, dy = xb - xa, yb - ya
        n = math.hypot(dx, dy) or 1
        ox, oy = -dy / n * lp / 2, dx / n * lp / 2
        t.poligono([(xa + ox, ya + oy), (xb + ox, yb + oy), (xb - ox, yb - oy), (xa - ox, ya - oy)], m)

    strada((-1500, 900), (1500, -350), 7, M["strada"])
    strada((-1200, -1300), (1400, 1200), 6, M["strada"])
    strada((300, -70), (40, -30), 4, M["strada"])
    # ruscello
    pts = [p(-1400 + k * 40, -600 + 120 * math.sin(k / 6)) for k in range(70)]
    for (xa, ya), (xb, yb) in zip(pts, pts[1:]):
        for o in range(max(1, int(3 / scala))):
            t.linea(xa, ya + o, xb, yb + o, M["acqua"])
    # la batteria: piazzola, tre rampe nei terrapieni, radar, posto comando, generatore
    t.poligono([p(-60, 42), p(60, 46), p(64, -58), p(-58, -62)], M["piazzola"])
    for lx, ly in ((-35, 12), (5, -45), (42, 10)):
        x, y = p(lx, ly)
        t.disco(int(x), int(y), max(1, int(8 / scala)), M["terrapieno"])
        t.disco(int(x), int(y), max(1, int(6 / scala)), M["piazzola"])
        t.riempi(int(x - 3 / scala), int(y - 1.5 / scala), max(1, int(6 / scala)), max(1, int(3 / scala)), M["rampa"])
        if scala < 1.5:
            for k in (-1, 0, 1):
                t.linea(x - 2.6 / scala, y + k / scala, x + 2.6 / scala, y + k / scala, M["missile"])
    for (x0, y0, lw, lh, m) in ((-5.5, 29, 11, 2.5, "radar"), (-24, -20, 5, 3, "radar"), (-10, -46, 6.5, 4.5, "riparo"),
                                (9, -46, 7.5, 3, "generatore"), (240, -60, 6.5, 2.5, "camion")):
        x, y = p(x0, y0)
        t.riempi(int(x), int(y), max(1, int(lw / scala)), max(1, int(lh / scala)), M[m])
    x, y = p(20, -24)
    t.disco(int(x), int(y), max(1, int(2.5 / scala)), M["radar"])
    return t.pix


def immagine(canale, scala, cx, cy, w, h, notte=False, seme=0, luce_luna=0.5):
    """Immagine del canale sui gradini della rampa ambra (TV, BL) o verde (IR), con rumore e guadagno automatico."""
    m = mondo(scala, cx, cy, w, h)
    rng = np.random.default_rng(seme)
    alb = np.array([MAT[n][0] for n in NOMI])[m] * (1 + rng.normal(0, 0.07, m.shape))
    alt = np.array([MAT[n][3] for n in NOMI])[m]
    bosco = m == M["bosco"]
    alb[bosco] *= 0.7 + 0.6 * rng.random(bosco.sum())
    ombra = np.zeros(m.shape, dtype=bool)
    passi = int(min(12, 10 / scala))
    for k in range(1, passi + 1):
        sp = np.roll(np.roll(alt, -k, 0), -k, 1)
        ombra |= sp > alt + k * scala * 0.9
    if canale == "IR":
        temp = np.array([MAT[n][1] for n in NOMI])[m]
        fy, fx = max(1, int(round(h / 64))), max(1, int(round(w / 96)))
        piccolo = temp[::fy, ::fx]
        piccolo = piccolo + rng.normal(0, 0.35, (piccolo.shape[0], 1))
        segnale = np.repeat(np.repeat(piccolo, fy, 0), fx, 1)[:h, :w]
        segnale = np.log1p(np.maximum(segnale, -0.9) + 1)
        rumore, rampa = 0.02, P.HUD
    elif canale == "BL":
        segnale = alb * np.where(ombra, 0.5, 1.0) * 0.06 * luce_luna
        segnale = rng.poisson(segnale * 900) / 900.0
        rumore, rampa = 0.004, P.AMBRA
    else:
        segnale = alb * np.where(ombra, 0.35, 1.0)
        rumore, rampa = 0.012, P.AMBRA
    s = segnale + rng.normal(0, rumore, segnale.shape)
    # il termico ha pochi punti molto caldi: il guadagno li lascia saturare e tiene il resto leggibile
    lo, hi = np.percentile(s, 2 if canale == "IR" else 1), np.percentile(s, 99.9 if canale == "IR" else 99.5)
    s = np.clip((s - lo) / max(hi - lo, 1e-6), 0, 1) * 7
    k = np.minimum(s.astype(int), 6)
    yy, xx = np.mgrid[0:h, 0:w]
    return (rampa + np.where(BAYER4[yy % 4, xx % 4] < (s - k) * 16, k + 1, k)).astype(np.uint8)


# --- pagine dell'MFD destro, a 128×112 ---

W, H = 128, 112


def _tasti(t, f, su, giu, col, acceso=-1):
    b7 = f["gost_b7"]
    for i in range(5):
        bx = 4 + i * 25 + 9
        if su[i]:
            b7.disegna(t, bx, 2, su[i], col + (7 if i == acceso else 4), allinea="centro")
        if giu[i]:
            b7.disegna(t, bx, 103, giu[i], col + 4, allinea="centro")


def _avviso(t, f, x, y, testo, col):
    fos = f["fosforo_5x7"]
    lw = fos.misura(testo) + 4
    t.riempi(x - lw // 2, y, lw, 9, col + 6)
    fos.disegna(t, x, y + 1, testo, P.NERI, allinea="centro")


def pagina_tv(f, img=None, canale="TV", campo="×16", inseguimento=None, distanza=None, codice="K2",
              laser=1.0, laser_acceso=False, t_impatto=None, avvisi=(), brandeggio=(-48, 12), rientrata=False,
              croce=True, centro=(64, 56), baie_aperte=False):
    t = Tela(W, H, sfondo=P.NERI)
    col = P.AMBRA if canale != "IR" else P.HUD
    fos = f["fosforo_5x7"]
    if img is not None and not rientrata:
        t.pix[11:101, :] = img[:90, :128]
    _tasti(t, f, [canale, campo, "SERV", "LAS", "ARMI"], ["REG", "CON", "INS", "POS", "PAG"], col, acceso=0)
    cx, cy = centro
    if rientrata:
        fos.disegna(t, 64, 44, "RIENTRATA", col + 6, allinea="centro")
        fos.disegna(t, 64, 56, "PRONTA", col + 4, allinea="centro")
    elif croce:
        for a, b in (((-26, 0), (-6, 0)), ((6, 0), (26, 0)), ((0, -20), (0, -6)), ((0, 6), (0, 20))):
            t.linea(cx + a[0], cy + a[1], cx + b[0], cy + b[1], col + 7)
    if inseguimento == "area":
        t.cornice(cx - 12, cy - 10, 25, 21, col + 7)
    elif inseguimento == "punto":
        t.spezzata([(cx, cy - 8), (cx + 8, cy), (cx, cy + 8), (cx - 8, cy), (cx, cy - 8)], col + 7)
    elif inseguimento == "memoria":
        for k in range(0, 25, 3):
            t.punto(cx - 12 + k, cy - 10, col + 7)
            t.punto(cx - 12 + k, cy + 10, col + 7)
    # indicatore del brandeggio del prisma ventrale: elevazione 0…−160° in verticale (0 in alto, avanti),
    # azimut ±35° in orizzontale; con le baie aperte è tratteggiata la zona coperta (avanti fino a −35°, ±20°)
    bx, by, bw, bh = 3, 70, 15, 28
    t.riempi(bx, by, bw, bh, P.NERI)
    t.cornice(bx, by, bw, bh, col + 5)

    def punto(el, az):
        return bx + 1 + (az + 35) / 70 * (bw - 3), by + 1 + (-el) / 160 * (bh - 3)

    if baie_aperte:
        mx0, my0 = punto(0, -20)
        mx1, my1 = punto(-35, 20)
        for yy in range(int(my0), int(my1) + 1):
            for xx in range(int(mx0), int(mx1) + 1):
                if (xx + yy) % 2 == 0:
                    t.punto(xx, yy, col + 3)
    el, az = brandeggio
    px, py = punto(el, az)
    t.riempi(int(px) - 1, int(py) - 1, 3, 3, col + 7)
    fos.disegna(t, 125, 14, codice, col + 6, allinea="destra")
    if distanza:
        fos.disegna(t, 125, 24, f"D {distanza}", col + 7, allinea="destra")
    # barra del laser a destra
    t.cornice(119, 34, 6, 40, col + 5)
    h_bar = int(38 * laser)
    t.riempi(120, 35 + 38 - h_bar, 4, h_bar, (P.spia(P.ROSSO, P.ACCESO) if laser < 0.2 else col + 6))
    if laser_acceso:
        fos.disegna(t, 116, 76, "L", col + 7, allinea="destra")
    if t_impatto is not None:
        fos.disegna(t, 3, 14, f"T-{t_impatto:02d}", col + 7)
    for i, a in enumerate(avvisi):
        _avviso(t, f, 64, 90 - i * 11, a, col)
    return t.pix


def pagina_arma(f, img=None):
    t = Tela(W, H, sfondo=P.NERI)
    col = P.AMBRA
    fos, b7 = f["fosforo_5x7"], f["gost_b7"]
    _tasti(t, f, ["ARMA", "BAIA", "SAL", "AGG", "TV"], ["", "", "", "", "PAG"], col, acceso=0)
    fos.disegna(t, 4, 14, "KAB-500L", col + 7)
    fos.disegna(t, 124, 14, "B1 B2", col + 6, allinea="destra")
    # zona di lancio: barra delle distanze con min, max, posizione attuale
    fos.disegna(t, 4, 26, "ZONA DI LANCIO", col + 5)
    t.cornice(4, 36, 120, 10, col + 5)
    dmin, dmax, d = 3.5, 6.0, 5.1
    scala = 120 / 8.0
    t.riempi(4 + int(dmin * scala), 37, int((dmax - dmin) * scala), 8, col + 3)
    x = 4 + int(d * scala)
    t.linea(x, 34, x, 48, col + 7)
    b7.disegna(t, 4 + int(dmin * scala), 49, "3,5", col + 5, allinea="centro")
    b7.disegna(t, 4 + int(dmax * scala), 49, "6,0", col + 5, allinea="centro")
    fos.disegna(t, 124, 26, "5,1", col + 7, allinea="destra")
    righe = ["QUOTA  120 M  OK", "V      950    OK", "SALVA  2  INT 0,3 S", "LASER  DA T-12", "IMPATTO T-23"]
    for i, r in enumerate(righe):
        fos.disegna(t, 4, 60 + i * 9, r, col + 6)
    return t.pix


def pagina_laser(f):
    t = Tela(W, H, sfondo=P.NERI)
    col = P.AMBRA
    fos = f["fosforo_5x7"]
    _tasti(t, f, ["COD-", "COD+", "AUTO", "TEL", "DES"], ["", "", "", "", "PAG"], col, acceso=2)
    righe = ["CODICE   K2", "B1 KAB K2  OK", "B2 KAB K2  OK", "TEMP LASER 41°"]
    for i, r in enumerate(righe):
        fos.disegna(t, 4, 14 + i * 9, r, col + 6)
    fos.disegna(t, 4, 52, "CICLO", col + 5)
    t.cornice(40, 51, 84, 8, col + 5)
    t.riempi(41, 52, 60, 6, col + 6)
    fos.disegna(t, 4, 62, "SERVE 14 S DISP 29 S", col + 7)
    # il termico: raffreddamento, bombola, uso continuo
    fos.disegna(t, 4, 74, "IR PRONTO", col + 7)
    fos.disegna(t, 4, 84, "BOMBOLA", col + 5)
    t.cornice(52, 83, 72, 8, col + 5)
    t.riempi(53, 84, 41, 6, col + 6)
    fos.disegna(t, 4, 94, "CONTINUO 1:40/4:00", col + 6)
    return t.pix


def pagina_reg(f):
    t = Tela(W, H, sfondo=P.NERI)
    col = P.AMBRA
    fos = f["fosforo_5x7"]
    _tasti(t, f, ["REG", "SEGN", "RIAV", "", ""], ["", "", "", "", "PAG"], col, acceso=0)
    fos.disegna(t, 4, 14, "NASTRO 06:40/20:00", col + 7)
    t.cornice(4, 26, 120, 8, col + 5)
    t.riempi(5, 27, 40, 6, col + 6)
    segni = [("PI", 0.10), ("AGG", 0.22), ("SGN", 0.27), ("IMP", 0.33)]
    for s, pos in segni:
        x = 4 + int(pos * 120)
        t.linea(x, 35, x, 39, col + 7)
    eventi = ["02:47:30 PI", "02:48:12 AGG PUNTO", "02:49:01 SGANCIO", "02:49:19 IMPATTO", "02:49:24 ILLUMINATO"]
    for i, e in enumerate(eventi):
        fos.disegna(t, 4, 46 + i * 10, e, col + 6)
    return t.pix
