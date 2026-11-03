"""Tavola 11: il debriefing, l'analisi del volo all'uso sovietico (dossier 10 §7.5; dossier 05 «разбор полётов»).

Sulla stessa carta del briefing: la rotta prevista a matita e quella volata a penna, i punti in cui il Prizrak è stato
scoperto, un fotogramma del filmato del sensore. Accanto, il foglio dell'analisi: cronologia, esposizioni per
minaccia, risultato e voto da 2 a 5. Il volo raccontato è inventato ma coerente con i dossier 04 e 06.
"""
import math

import numpy as np

import palette as P
import tavola6_sensori
import tavola7_briefing as B
from carta import Carta
from tela import BAYER4, Tela

MX, MY, ML, MA = 18, 36, 300, 252
# finestra centrata sulla rotta, alla stessa scala nei due sensi (circa 8,5 px per km): sconfina sul foglio M-32-XVII
LAT_S, LAT_N, LON_O, LON_E = 50.345, 50.614, 9.62, 10.12

# rotta volata: allarga la virata al punto 2 (fianco verso la Wasserkuppe) e arriva tardi al PI
VOLATA = [(50.625, 10.0), (50.603, 9.948), (50.56, 9.955), (50.535, 9.99), (50.50, 9.985), (50.432, 9.972),
          (50.40, 9.94), (50.377, 9.905), (50.355, 9.94), (50.335, 9.975), (50.30, 10.0)]
SCOPERTE = [(50.548, 9.968, "1"), (50.512, 9.988, "2"), (50.405, 9.945, "3")]

CRONOLOGIA = [
    "02:38:40 confine passato a 90 m",
    "02:41:12 (1) visto dal radar della",
    "         Wasserkuppe, 14 s; SPO-15",
    "         muto (banda S)",
    "02:43:05 (2) virata larga al p. 2:",
    "         fianco al radar, 9 s",
    "02:46:50 CWAR HAWK sull'SPO-15",
    "02:47:30 PI con 18 s di ritardo",
    "02:48:55 baie aperte per 6 s",
    "02:49:01 sgancio 2 KAB-500L",
    "02:49:19 impatto: PAR distrutto,",
    "         una rampa danneggiata",
    "02:49:24 (3) illuminato dall'HPI,",
    "         nessun lancio",
    "02:51:10 uscita bassa, rotta 3",
]
ESPOSIZIONI = [("Wasserkuppe", 23), ("CWAR HAWK", 31), ("HPI HAWK", 4), ("Gepard", 0)]


def disegna(f, cartella):
    pal = P.costruisci_carta()
    rng = np.random.default_rng(1017)
    t = Tela(sfondo=P.LEGNO + 6)
    ys, xs = np.mgrid[0:480, 0:640]
    ven = 5 + 2.2 * np.sin(ys / 7.0 + np.sin(xs / 90.0) * 3) + rng.normal(0, 0.5, (480, 640))
    k = np.clip(ven.astype(int), 0, 14)
    t.pix[:, :] = np.where(BAYER4[ys % 4, xs % 4] < (ven - k) * 16, P.LEGNO + k + 1, P.LEGNO + k).astype(np.uint8)
    b7, b10, b10i = f["gost_b7"], f["gost_b10"], f["gost_b10i"]

    # --- la carta, con la rotta prevista a matita e quella volata a penna ---
    t.riempi(MX - 14 + 4, 12 + 4, ML + 30, MA + 44, P.LEGNO + 2)
    t.riempi(MX - 14, 12, ML + 30, MA + 44, P.FOGLIO + 13)
    c = Carta(cartella, LAT_S, LAT_N, LON_O, LON_E, ML, MA)
    c.disegna(t, MX, MY)

    def pk(lat, lon):
        x, y = c.px(lat, lon)
        return MX + x, MY + y

    t.cornice(MX - 1, MY - 1, ML + 2, MA + 2, P.S_NERO)
    b10.disegna(t, MX, 18, "M-32-XVI E XVII", P.S_NERO)
    b7.disegna(t, MX + ML, 19, "ANALISI DEL VOLO DEL 17.10.86", P.S_NERO, allinea="destra")
    t.ritaglia(MX, MY, MX + ML, MY + MA)
    for lat, lon, nome, grande in B.PAESI:
        x, y = pk(lat, lon)
        if grande:
            t.disco(int(x), int(y), 9, P.T_CITTA)
            t.cerchio(int(x), int(y), 9, P.S_NERO)
        else:
            t.riempi(int(x) - 1, int(y) - 1, 3, 3, P.S_NERO)
            if nome in ("Gersfeld", "Wildflecken", "Hofbieber", "Bad Brückenau"):
                b7.disegna(t, int(x) + 4, int(y) - 3, nome, P.S_NERO)
    # prevista: matita rossa tratteggiata, come le azioni pianificate (dossier 10 §3.8)
    prev = [pk(*p) for p, _, _ in B.ROTTA]
    for (xa, ya), (xb, yb) in zip(prev, prev[1:]):
        n = int(max(abs(xb - xa), abs(yb - ya)))
        for i in range(0, n, 5):
            q0, q1 = i / max(n, 1), min(i + 3, n) / max(n, 1)
            for o in (0, 1):
                t.linea(xa + (xb - xa) * q0 + o, ya + (yb - ya) * q0, xa + (xb - xa) * q1 + o, ya + (yb - ya) * q1,
                        P.MATITA_ROSSA + 1)
    # volata: penna, linea continua doppia
    vol = [pk(*p) for p in VOLATA]
    for (xa, ya), (xb, yb) in zip(vol, vol[1:]):
        t.linea(xa, ya, xb, yb, P.PENNA)
        t.linea(xa + 1, ya, xb + 1, yb, P.PENNA)
    # scoperte: cerchietti blu numerati (il nemico ci ha visti)
    for lat, lon, n in SCOPERTE:
        x, y = pk(lat, lon)
        t.cerchio(int(x), int(y), 5, P.MATITA_BLU)
        b10i.disegna(t, int(x) - 16, int(y) - 5, n, P.MATITA_BLU)
    bx, by = pk(*B.HAWK)
    t.linea(bx - 4, by - 4, bx + 4, by + 4, P.MATITA_ROSSA)
    t.linea(bx - 4, by + 4, bx + 4, by - 4, P.MATITA_ROSSA)
    wx, wy = pk(*B.RADAR_WK[:2])
    for g in range(180, 361, 20):
        t.punto(int(wx + math.cos(math.radians(g)) * 4), int(wy + math.sin(math.radians(g)) * 4), P.MATITA_BLU)
    t.linea(wx, wy, wx, wy + 4, P.MATITA_BLU)
    t.senza_ritaglio()
    b10i.disegna(t, MX, MY + MA + 6, "prevista", P.MATITA_ROSSA)
    for k in range(0, 20, 5):
        t.linea(MX + 50 + k, MY + MA + 11, MX + 53 + k, MY + MA + 11, P.MATITA_ROSSA + 1)
    b10i.disegna(t, MX + 80, MY + MA + 6, "volata", P.PENNA)
    t.linea(MX + 122, MY + MA + 11, MX + 142, MY + MA + 11, P.PENNA)
    b10i.disegna(t, MX + 152, MY + MA + 6, "scoperto", P.MATITA_BLU)
    t.cerchio(MX + 206, MY + MA + 11, 4, P.MATITA_BLU)

    # --- il filmato del sensore: un fotogramma a fosforo, come sull'MFD ---
    fx, fy = 18, 320
    t.riempi(fx - 4, fy - 4, 308, 156, P.NERI + 2)
    t.riempi(fx, fy, 300, 148, P.NERI)
    img = tavola6_sensori.immagini()["tv"][24:24 + 148, 4:4 + 300]
    t.pix[fy:fy + 148, fx:fx + 300] = img
    fos = f["fosforo_5x7"]
    cx, cy = fx + 150, fy + 74
    for a, b in (((-30, 0), (-8, 0)), ((8, 0), (30, 0)), ((0, -24), (0, -8)), ((0, 8), (0, 24))):
        t.linea(cx + a[0], cy + a[1], cx + b[0], cy + b[1], P.AMBRA + 7)
    fos.disegna(t, fx + 4, fy + 4, "REG. TV  02:49:17", P.AMBRA + 7)
    fos.disegna(t, fx + 296, fy + 138, "2 S ALL'IMPATTO", P.AMBRA + 7, allinea="destra")

    # --- il foglio dell'analisi ---
    ox, oy, ol, oa = 334, 12, 298, 462
    t.riempi(ox + 4, oy + 4, ol, oa, P.LEGNO + 2)
    t.riempi(ox, oy, ol, oa, P.FOGLIO + 12)
    t.retino(ox, oy, ol, oa, P.FOGLIO + 12, P.FOGLIO + 13, 0.5)
    B._scrivi(t, f, ox + 10, oy + 10, "ANALISI DEI VOLI", rng)
    B._scrivi(t, f, ox + 10, oy + 26, "pilota del T-6S, missione № 7", rng)
    y = oy + 48
    for r in CRONOLOGIA:
        B._scrivi(t, f, ox + 10, y, r, rng)
        y += 15
    # esposizioni per minaccia: barre a matita
    y += 6
    B._scrivi(t, f, ox + 10, y, "Esposizione (s):", rng)
    y += 16
    for nome, sec in ESPOSIZIONI:
        b10i.disegna(t, ox + 14, y, nome, P.GRAFITE)
        for k in range(0, sec * 3, 2):
            t.linea(ox + 120 + k, y + 8, ox + 124 + k, y, P.MATITA_BLU + 1)
        b10i.disegna(t, ox + 128 + sec * 3, y, str(sec), P.MATITA_BLU)
        y += 13
    y += 6
    B._scrivi(t, f, ox + 10, y, "CEP 3,8 m. Carb. al rientro 2140", rng)
    y += 15
    B._scrivi(t, f, ox + 10, y, "kg. Bersaglio: neutralizzato.", rng)
    # il voto a matita rossa, cerchiato, con la motivazione a penna
    vx, vy = ox + 236, oy + oa - 64
    f["stampino24"].disegna(t, vx - 8, vy - 12, "4", P.MATITA_ROSSA)
    for g in range(0, 360, 6):
        a1, a2 = math.radians(g), math.radians(g + 6)
        B._matita(t, vx + math.cos(a1) * 22, vy + math.sin(a1) * 19, vx + math.cos(a2) * 22,
                  vy + math.sin(a2) * 19, P.MATITA_ROSSA + 1, 14)
    b10i.disegna(t, ox + 12, oy + oa - 80, "Voto: buono.", P.PENNA)
    b10i.disegna(t, ox + 12, oy + oa - 64, "Virata al p. 2 larga,", P.PENNA)
    b10i.disegna(t, ox + 12, oy + oa - 50, "fianco al radar;", P.PENNA)
    b10i.disegna(t, ox + 12, oy + oa - 36, "ritardo al PI.", P.PENNA)
    firma = [(ox + 120 + i * 3, oy + oa - 18 + int(4 * math.sin(i * 1.7))) for i in range(22)]
    t.spezzata(firma, P.PENNA)
    b7.disegna(t, ox + 12, oy + oa - 14, "IL COMANDANTE DI SQUADRIGLIA", P.S_GRIGIO)
    return t, pal
