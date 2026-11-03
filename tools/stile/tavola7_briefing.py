"""Tavola 7: il briefing sul tavolo (dossier 10 §3.6, §3.7, §7.5; visione §10.2).

Ordine di combattimento dattiloscritto con timbro, carta 1:200 000 dal rilievo vero (foglio M-32-XVI, piegato),
carta di lavoro a matite colorate con rotta, minacce e zone viste dal radar, foto di ricognizione a retino.
Strade e paesi sono schematici: nel gioco verranno dalla pipeline del dossier 08.
"""
import math
import os

import numpy as np

import palette as P
import tavola6_sensori
from carta import Carta
from caratteri import falso_cirillico as fc
from tela import BAYER4, Tela

# finestra della carta: l'angolo nord-est del foglio M-32-XVI (50°00′–50°40′ N, 9°–10° E)
LAT_S, LAT_N, LON_O, LON_E = 50.28, 50.6667, 9.30, 10.0
MX, MY, ML, MA = 322, 30, 300, 252

PAESI = [  # lat, lon, nome, città sopra i 50 000 abitanti
    (50.5558, 9.6808, "FULDA", True), (50.452, 9.915, "Gersfeld", False), (50.455, 9.617, "Neuhof", False),
    (50.309, 9.787, "Bad Brückenau", False),
    (50.377, 9.912, "Wildflecken", False), (50.495, 9.697, "Eichenzell", False), (50.593, 9.541, "Großenlüder", False),
    (50.423, 9.567, "Flieden", False), (50.586, 9.835, "Hofbieber", False),
    (50.349, 9.525, "Schlüchtern", False),
]
AUTOSTRADA = [(50.6667, 9.705), (50.60, 9.705), (50.54, 9.72), (50.49, 9.74), (50.43, 9.765), (50.37, 9.79),
              (50.30, 9.81), (50.28, 9.815)]
STRADE = [
    [(50.5558, 9.6808), (50.47, 9.73), (50.38, 9.77), (50.309, 9.787)],
    [(50.5558, 9.6808), (50.50, 9.80), (50.452, 9.915), (50.40, 10.0)],
    [(50.5558, 9.6808), (50.455, 9.617), (50.40, 9.57), (50.349, 9.525), (50.30, 9.42)],
    [(50.5558, 9.6808), (50.548, 9.81), (50.575, 10.0)],
    [(50.452, 9.915), (50.377, 9.912), (50.309, 9.787)],
    [(50.5558, 9.6808), (50.593, 9.541), (50.6667, 9.48)],
]
# punti di rotta: posizione, sigla, dove scriverla rispetto al punto (i tempi sono nell'ordine)
ROTTA = [((50.625, 10.0), "", (0, 0)), ((50.60, 9.95), "1", (-12, -4)), ((50.53, 9.975), "2", (-12, -4)),
         ((50.43, 9.975), "PI", (-20, -4)), ((50.377, 9.905), "B", (-14, 4)), ((50.335, 9.975), "3", (-12, -4)),
         ((50.30, 10.0), "", (0, 0))]
RADAR_WK = (50.4977, 9.9376, 20.0)      # posto radar della Wasserkuppe: lat, lon, antenna sul suolo in m
HAWK = (50.377, 9.905)
GEPARD = (50.556, 9.71)


def _pk(c, lat, lon):
    x, y = c.px(lat, lon)
    return MX + x, MY + y


def _matita(t, xa, ya, xb, yb, col, densita=12):
    """Tratto di matita: pieno al 75 % col retino, si vede la grana della carta."""
    n = int(max(abs(xb - xa), abs(yb - ya))) + 1
    for i in range(n):
        x = int(round(xa + (xb - xa) * i / max(n - 1, 1)))
        y = int(round(ya + (yb - ya) * i / max(n - 1, 1)))
        if BAYER4[y % 4, x % 4] < densita:
            t.punto(x, y, col)


def _visibile_dal_radar(c, lat, lon, h_ant, quota_volo=100.0, campioni=64):
    """Vista del radar su un aereo a quota_volo sul suolo, con la terra a 4/3 e il rilievo della carta."""
    rx, ry = c.px(lat, lon)
    km_x = (LON_E - LON_O) * 71.0 / ML
    km_y = (LAT_N - LAT_S) * 110.95 / MA
    zr = c.z[int(ry), int(rx)] + h_ant
    ys, xs = np.mgrid[0:MA, 0:ML]
    zt = c.z + quota_volo
    dist = np.hypot((xs - rx) * km_x, (ys - ry) * km_y) * 1000.0
    libero = np.ones((MA, ML), dtype=bool)
    for k in range(1, campioni):
        f = k / campioni
        sx = np.clip((rx + (xs - rx) * f).astype(int), 0, ML - 1)
        sy = np.clip((ry + (ys - ry) * f).astype(int), 0, MA - 1)
        d = dist * f
        linea = zr + (zt - zr) * f - d * (dist - d) / (2 * 8_500_000.0)
        libero &= c.z[sy, sx] <= linea
    return libero, dist


def _timbro(t, f, x, y, righe, col, angolo_gradi, rng):
    """Timbro a doppia cornice, ruotato e con stampa incompleta."""
    st = f["stampino16"]
    lt = max(st.misura(r) for r in righe) + 16
    at = 24 * len(righe) + 8
    s = Tela(lt, at, sfondo=0)
    s.cornice(0, 0, lt, at, 1)
    s.cornice(2, 2, lt - 4, at - 4, 1)
    for i, r in enumerate(righe):
        st.disegna(s, lt // 2, 8 + i * 24, r, 1, allinea="centro")
    a = math.radians(angolo_gradi)
    ca, sa = math.cos(a), math.sin(a)
    cx, cy = lt / 2, at / 2
    raggio = int(math.hypot(lt, at) / 2) + 2
    for yy in range(-raggio, raggio):
        for xx in range(-raggio, raggio):
            ux, uy = xx * ca + yy * sa + cx, -xx * sa + yy * ca + cy
            if 0 <= ux < lt and 0 <= uy < at and s.pix[int(uy), int(ux)] and rng.random() > 0.18:
                t.punto(x + xx, y + yy, col)


def _scrivi(t, f, x, y, testo, rng, inchiostro=(P.NERI + 1, P.NERI + 2)):
    """Macchina da scrivere con i difetti controllati: righe un po' alte o basse, nastro che si scarica."""
    mac = f["macchina"]
    for i, ch in enumerate(testo):
        if ch != " ":
            dy = int(rng.choice([0, 0, 0, 1, -1]))
            mac.disegna(t, x + i * 8, y + dy, ch, inchiostro[int(rng.random() < 0.3)])


def disegna(f, cartella):
    pal = P.costruisci_carta()
    rng = np.random.default_rng(1986)
    t = Tela(sfondo=P.LEGNO + 6)
    # il tavolo: venature del legno a retino
    ys, xs = np.mgrid[0:480, 0:640]
    ven = 5 + 2.2 * np.sin(ys / 7.0 + np.sin(xs / 90.0) * 3) + rng.normal(0, 0.5, (480, 640))
    k = np.clip(ven.astype(int), 0, 14)
    t.pix[:, :] = np.where(BAYER4[ys % 4, xs % 4] < (ven - k) * 16, P.LEGNO + k + 1, P.LEGNO + k).astype(np.uint8)

    # --- la carta 1:200 000, piegata: si vede l'angolo nord-est del foglio ---
    t.riempi(MX - 20 + 4, 8 + 4, ML + 38, MA + 40, P.LEGNO + 2)          # ombra
    t.riempi(MX - 20, 8, ML + 38, MA + 40, P.FOGLIO + 13)
    c = Carta(cartella, LAT_S, LAT_N, LON_O, LON_E, ML, MA)
    c.disegna(t, MX, MY)
    b7, b10, b10i, a14 = f["gost_b7"], f["gost_b10"], f["gost_b10i"], f["gost_a14"]
    # reticolo chilometrico Gauss-Krüger, ogni 4 km (2 cm alla scala), cifre abbreviate sulla cornice
    for nkm in range(int(LAT_S * 110.95) + 1, int(LAT_N * 110.95) + 1):
        if nkm % 4 == 0:
            y = MY + (LAT_N - nkm / 110.95) / (LAT_N - LAT_S) * MA
            t.linea(MX, y, MX + ML - 1, y, P.S_GRIGIO)
            b7.disegna(t, MX + ML + 3, int(y) - 3, f"{nkm % 100:02d}", P.S_NERO)
    for ekm in range(int(2500 + (LON_O - 9) * 71.0) + 1, int(2500 + (LON_E - 9) * 71.0) + 1):
        if ekm % 4 == 0:
            x = MX + ((ekm - 2500) / 71.0 + 9 - LON_O) / (LON_E - LON_O) * ML
            t.linea(x, MY, x, MY + MA - 1, P.S_GRIGIO)
            b7.disegna(t, int(x), MY - 9, f"{ekm % 100:02d}", P.S_NERO, allinea="centro")
    t.cornice(MX - 1, MY - 1, ML + 2, MA + 2, P.S_NERO)
    t.cornice(MX - 3, MY - 3, ML + 6, MA + 6, P.S_NERO)
    b10.disegna(t, MX + 2, 12, "M-32-XVI   FULDA", P.S_NERO)
    b7.disegna(t, MX + ML, 13, "PER USO D'UFFICIO", P.S_NERO, allinea="destra")
    b7.disegna(t, MX + ML + 2, MY + MA + 6, "10°00′", P.S_NERO, allinea="destra")
    b7.disegna(t, MX + 2, MY + MA + 6, "1:200 000 · EDIZIONE 1983", P.S_NERO)
    t.ritaglia(MX, MY, MX + ML, MY + MA)
    # --- carta di lavoro: zone viste dal radar della Wasserkuppe a 100 m sul suolo, tratteggio blu ---
    vis, dist = _visibile_dal_radar(c, *RADAR_WK)
    prob = np.clip(1 - dist / 70_000.0, 0, 1) * vis
    passo = np.where(prob > 0.66, 4, np.where(prob > 0.45, 7, 11))
    ys, xs = np.mgrid[0:MA, 0:ML]
    tratto = (prob > 0.25) & (((xs - ys) % passo) == 0)
    sel = np.nonzero(tratto)
    t.pix[MY + sel[0], MX + sel[1]] = P.MATITA_BLU + 2
    # strade: autostrada arancio a doppio tratto, statali gialle
    for strada in STRADE:
        pts = [_pk(c, *p) for p in strada]
        for (xa, ya), (xb, yb) in zip(pts, pts[1:]):
            t.linea(xa, ya, xb, yb, P.T_STRADA)
    pts = [_pk(c, *p) for p in AUTOSTRADA]
    for (xa, ya), (xb, yb) in zip(pts, pts[1:]):
        for o in (-1, 1):
            t.linea(xa + o, ya, xb + o, yb, P.S_NERO)
        t.linea(xa, ya, xb, yb, P.T_CITTA)
    # paesi: blocchi neri, città grande in arancio
    for lat, lon, nome, grande in PAESI:
        x, y = _pk(c, lat, lon)
        x, y = int(x), int(y)
        if grande:
            t.disco(x, y, 9, P.T_CITTA)
            t.cerchio(x, y, 9, P.S_NERO)
            a14.disegna(t, x - 20, y + 12, nome, P.S_NERO)
        else:
            for dx, dy in ((0, 0), (3, 1), (-2, 2), (1, -3)):
                t.riempi(x + dx - 1, y + dy - 1, 3, 3, P.S_NERO)
            b7.disegna(t, x + 5, y - 3, nome, P.S_NERO)
    wx, wy = _pk(c, 50.4977, 9.9376)
    t.spezzata([(wx - 3, wy + 2), (wx, wy - 3), (wx + 3, wy + 2), (wx - 3, wy + 2)], P.S_NERO)
    b7.disegna(t, int(wx) - 46, int(wy) - 4, "Wasserkuppe", P.S_NERO)
    f["gost_cifre5"].disegna(t, int(wx) - 14, int(wy) + 4, "950", P.T_CURVE_FORTI)
    a14.disegna(t, MX + 196, MY + 150, "R H Ö N", P.T_CURVE_FORTI)
    fx, fy = _pk(c, 50.62, 9.665)
    b10i.disegna(t, int(fx), int(fy), "Fulda", P.T_ACQUA_LINEA)

    # minacce a matita blu: anelli tratteggiati e sigle inclinate (convenzione sovietica: nemico in blu)
    for (lat, lon), r_km, sigla in ((HAWK, 20, "I-HAWK"), (GEPARD, 4, "GEPARD"), (RADAR_WK[:2], 0, "RADAR")):
        x, y = _pk(c, lat, lon)
        rp = r_km * ML / ((LON_E - LON_O) * 71.0)
        if rp:
            for g in range(0, 360, 8):
                a1, a2 = math.radians(g), math.radians(g + 5)
                _matita(t, x + math.cos(a1) * rp, y + math.sin(a1) * rp,
                        x + math.cos(a2) * rp, y + math.sin(a2) * rp, P.MATITA_BLU + 1, 16)
        # simbolo: semicerchio col palo per il radar, freccia in su per la contraerea
        if sigla == "RADAR":
            for g in range(180, 361, 20):
                t.punto(int(x + math.cos(math.radians(g)) * 4), int(y + math.sin(math.radians(g)) * 4), P.MATITA_BLU)
            t.linea(x, y, x, y + 4, P.MATITA_BLU)
        else:
            t.linea(x, y + 4, x, y - 4, P.MATITA_BLU)
            t.linea(x - 2, y - 2, x, y - 4, P.MATITA_BLU)
            t.linea(x + 2, y - 2, x, y - 4, P.MATITA_BLU)
        b10i.disegna(t, int(x) + 5, int(y) + 3, sigla, P.MATITA_BLU)
    # rotta a matita rossa, con i punti e i tempi
    pts = [(_pk(c, *p), nome, off) for p, nome, off in ROTTA]
    for ((xa, ya), _, _), ((xb, yb), _, _) in zip(pts, pts[1:]):
        _matita(t, xa, ya, xb, yb, P.MATITA_ROSSA + 1)
        _matita(t, xa + 1, ya, xb + 1, yb, P.MATITA_ROSSA + 1, 6)
    for (x, y), nome, (dx, dy) in pts:
        if nome:
            t.cerchio(int(x), int(y), 4, P.MATITA_ROSSA)
            b10i.disegna(t, int(x) + dx, int(y) + dy, nome, P.MATITA_ROSSA)
    bx, by = _pk(c, *HAWK)
    t.linea(bx - 4, by - 4, bx + 4, by + 4, P.MATITA_ROSSA)
    t.linea(bx - 4, by + 4, bx + 4, by - 4, P.MATITA_ROSSA)
    t.senza_ritaglio()

    # --- l'ordine dattiloscritto, sopra la carta ---
    ox, oy, ol, oa = 6, 18, 300, 456
    t.riempi(ox + 4, oy + 4, ol, oa, P.LEGNO + 2)
    t.riempi(ox, oy, ol, oa, P.FOGLIO + 12)
    t.retino(ox, oy, ol, oa, P.FOGLIO + 12, P.FOGLIO + 13, 0.5)
    _timbro(t, f, ox + 222, oy + 30, [fc("SEGRETISSIMO")], P.PENNA + 1, 3.5, rng)
    b10.disegna(t, ox + 168, oy + 58, "Esemplare № 2", P.PENNA + 1)
    righe = [
        "ORDINE DI COMBATTIMENTO № 7",
        "al pilota del T-6S",
        "16 ottobre 1986, ore 21:30",
        "",
        "1. Situazione: la NATO tiene in",
        "   allerta gli HAWK della Rhön.",
        "   Radar Wasserkuppe attivo",
        "   (dati del 12/10).",
        "2. Compito: distruggere la",
        "   batteria I-HAWK di Wildflecken",
        "   prima del secondo scaglione.",
        "3. Armi: 2 KAB-500L, 2 R-73.",
        "4. Decollo 02:20, sul bersaglio",
        "   alle 02:49.",
        "5. Emissioni radar vietate oltre",
        "   il confine. Rientro basso",
        "   sulla rotta 3.",
        "6. Meteo: nubi 4/8 a 1500 m,",
        "   Luna al 30 %, vento 250° 15.",
        "",
        "Il comandante del reggimento",
        "colonnello",
    ]
    y = oy + 82
    for r in righe:
        _scrivi(t, f, ox + 14, y, r, rng)
        y += 16
    # correzione a penna: la data dei dati vecchi
    cy = oy + 82 + 7 * 16
    t.linea(ox + 36, cy + 5, ox + 140, cy + 5, P.PENNA)
    b10i.disegna(t, ox + 170, cy - 2, "15/10 !", P.PENNA)
    # sottolineatura a matita rossa dell'ora sul bersaglio
    uy = oy + 82 + 13 * 16 + 12
    _matita(t, ox + 34, uy, ox + 132, uy, P.MATITA_ROSSA + 1, 14)
    # firma
    fx0, fy0 = ox + 104, oy + 82 + 21 * 16 + 6
    firma = [(fx0 + i * 3, fy0 + int(5 * math.sin(i * 1.3) + 2 * math.sin(i * 3.1))) for i in range(30)]
    t.spezzata(firma, P.PENNA)
    _scrivi(t, f, ox + 14, oy + oa - 22, "Prot. № 0147/S   16.10.86", rng)

    # --- foto di ricognizione, stampa a retino, con la graffetta ---
    px0, py0 = 330, 316
    t.riempi(px0 + 4, py0 + 4, 158, 124, P.LEGNO + 2)
    t.riempi(px0, py0, 158, 124, P.FOGLIO + 15)
    m = tavola6_sensori.mappa()
    alb = np.array([tavola6_sensori.MAT[n][0] for n in tavola6_sensori.NOMI])[m]
    alt = np.array([tavola6_sensori.MAT[n][3] for n in tavola6_sensori.NOMI])[m]
    foto = alb * np.where(tavola6_sensori._ombre(alt, -1, -1), 0.4, 1.0)
    foto = foto[40:40 + 110 * 1, 70:70 + 150]
    foto = (foto - foto.min()) / (foto.max() - foto.min()) * 14
    ys, xs = np.mgrid[0:foto.shape[0], 0:foto.shape[1]]
    kk = foto.astype(int)
    img = np.where(BAYER4[ys % 4, xs % 4] < (foto - kk) * 16, kk + 1, kk)
    t.pix[py0 + 4:py0 + 4 + foto.shape[0], px0 + 4:px0 + 4 + foto.shape[1]] = (P.FOTO + img).astype(np.uint8)
    _scrivi(t, f, px0 + 6, py0 + 108, "Foto 3  11.10.86", rng)
    t.riempi(px0 + 20, py0 - 4, 4, 22, P.GRAFITE + 2)
    t.cornice(px0 + 18, py0 - 6, 8, 26, P.GRAFITE)

    # --- legenda della carta di lavoro su un cartoncino ---
    lx, ly = 496, 316
    t.riempi(lx + 4, ly + 4, 140, 150, P.LEGNO + 2)
    t.riempi(lx, ly, 140, 150, P.FOGLIO + 14)
    b7.disegna(t, lx + 6, ly + 6, "CARTA DI LAVORO", P.S_NERO)
    voci = [("rotta", P.MATITA_ROSSA + 1, "linea"), ("portata", P.MATITA_BLU + 1, "anello"),
            ("visto dal radar", P.MATITA_BLU + 2, "tratteggio"), ("bersaglio", P.MATITA_ROSSA, "croce"),
            ("punti di rotta", P.MATITA_ROSSA, "cerchio")]
    for i, (testo, col, tipo) in enumerate(voci):
        y = ly + 22 + i * 18
        if tipo == "linea":
            _matita(t, lx + 6, y + 4, lx + 26, y + 4, col)
        elif tipo == "anello":
            for k in range(0, 20, 4):
                t.linea(lx + 6 + k, y + 4, lx + 8 + k, y + 4, col)
        elif tipo == "tratteggio":
            for k in range(0, 20, 3):
                t.linea(lx + 6 + k, y + 8, lx + 10 + k, y, col)
        elif tipo == "croce":
            t.linea(lx + 12, y, lx + 20, y + 8, col)
            t.linea(lx + 12, y + 8, lx + 20, y, col)
        else:
            t.cerchio(lx + 16, y + 4, 4, col)
        b10i.disegna(t, lx + 32, y, testo, col if tipo != "tratteggio" else P.MATITA_BLU)
    b7.disegna(t, lx + 6, ly + 114, "NEMICO BLU · NOSTRI ROSSO", P.S_NERO)
    b7.disegna(t, lx + 6, ly + 126, "TRATTEGGIO FITTO: SCOPERTA", P.S_NERO)
    b7.disegna(t, lx + 6, ly + 136, "PIÙ PROBABILE (A 100 M)", P.S_NERO)
    return t, pal
