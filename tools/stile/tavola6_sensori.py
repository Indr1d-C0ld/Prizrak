"""Tavola 6: lo stesso bersaglio nei sensori del Prizrak (dossier 10 §7.6 punto 6; dossier 02 §1, dossier 07 §5).

Bersaglio: una batteria I-HAWK in una radura, vista dall'alto a 8 ingrandimenti. Quattro riquadri:
TV di giorno (tipo Kaira), TV a bassa luminosità di notte (tipo Merkuriy), termico «1989» di notte a bianco caldo,
termico all'alba nel crossover. Valori fisici indicativi (STIME), per giudicare l'aspetto.
"""
import numpy as np

import palette as P
from tela import BAYER4, Tela

W, H = 308, 196

# materiali: (albedo nel visibile, temperatura alle 02:00 di ottobre in °C, temperatura all'alba nel crossover, altezza m)
MAT = {
    "prato":      (0.34, 2.5, 9.0, 0.0),
    "campo":      (0.42, 3.5, 9.4, 0.0),
    "bosco":      (0.16, 6.0, 8.6, 14.0),
    "strada":     (0.13, 9.5, 9.2, 0.0),
    "terrapieno": (0.30, 4.5, 9.3, 1.6),
    "piazzola":   (0.52, 8.0, 9.1, 0.0),
    "rampa":      (0.24, 1.5, 9.0, 2.6),
    "missile":    (0.70, 1.0, 8.8, 3.2),
    "radar":      (0.46, 22.0, 13.0, 4.0),
    "riparo":     (0.28, 17.0, 12.0, 3.0),
    "generatore": (0.22, 58.0, 55.0, 2.8),
    "camion":     (0.24, 44.0, 40.0, 2.6),
    "acqua":      (0.07, 10.0, 9.6, 0.0),
}
NOMI = list(MAT)


def mappa():
    """Mappa dei materiali disegnata con le stesse primitive delle tavole."""
    t = Tela(W, H, sfondo=NOMI.index("prato"))
    rng = np.random.default_rng(11)
    for k in range(9):                              # campi in strisce
        x = 10 + k * 34
        t.poligono([(x, 0), (x + 18, 0), (x - 30, H), (x - 48, H)], NOMI.index("campo") if k % 2 else 0)
    bosco = NOMI.index("bosco")
    t.poligono([(214, 0), (308, 0), (308, 70), (268, 92), (236, 54)], bosco)
    for _ in range(60):                              # bordo del bosco irregolare, alberi isolati
        x, y = rng.integers(200, 308), rng.integers(0, 100)
        t.disco(int(x), int(y), int(rng.integers(2, 5)), bosco)
    t.poligono([(0, 176), (308, 40), (308, 48), (0, 184)], NOMI.index("strada"))
    for i in range(0, 120, 2):                       # ruscello
        y = 120 + i * 0.6
        x = 18 + 8 * np.sin(i / 9)
        t.disco(int(x), int(y), 1, NOMI.index("acqua"))
    t.poligono([(96, 60), (214, 52), (222, 168), (100, 176)], NOMI.index("piazzola"))
    for cx, cy in ((122, 84), (158, 142), (198, 88)):
        t.disco(cx, cy, 15, NOMI.index("terrapieno"))
        t.disco(cx, cy, 11, NOMI.index("piazzola"))
        t.riempi(cx - 6, cy - 3, 13, 7, NOMI.index("rampa"))
        for k in (-2, 0, 2):
            t.linea(cx - 5, cy + k, cx + 5, cy + k, NOMI.index("missile"))
    t.riempi(146, 64, 22, 5, NOMI.index("radar"))      # PAR
    t.riempi(126, 116, 10, 6, NOMI.index("radar"))     # CWAR
    t.disco(184, 120, 5, NOMI.index("radar"))          # illuminatore
    t.riempi(136, 160, 13, 9, NOMI.index("riparo"))    # posto comando
    t.riempi(166, 160, 15, 6, NOMI.index("generatore"))
    t.riempi(52, 160, 13, 5, NOMI.index("camion"))     # sulla strada, motore acceso
    return t.pix.copy()


def _ombre(altezza, dx, dy, passi=8):
    """Ombre portate verso (dx, dy) per pixel di altezza: semplice ricerca lungo la direzione del Sole."""
    ombra = np.zeros_like(altezza, dtype=bool)
    for k in range(1, passi + 1):
        sp = np.roll(np.roll(altezza, k * dy, axis=0), k * dx, axis=1)
        ombra |= sp > altezza + k * 0.9
    return ombra


def _a_display(segnale, rampa, rng, rumore, livelli=8):
    """Controllo automatico del guadagno, rumore, quantizzazione a 8 gradini col retino."""
    s = segnale + rng.normal(0, rumore, segnale.shape)
    lo, hi = np.percentile(s, 1), np.percentile(s, 99.5)
    s = np.clip((s - lo) / max(hi - lo, 1e-6), 0, 1) * (livelli - 1)
    k = np.minimum(s.astype(int), livelli - 2)
    ys, xs = np.mgrid[0:s.shape[0], 0:s.shape[1]]
    return (rampa + np.where(BAYER4[ys % 4, xs % 4] < (s - k) * 16, k + 1, k)).astype(np.uint8)


def _sfoca(a, r=1):
    out = np.zeros_like(a, dtype=float)
    n = 0
    for dy in range(-r, r + 1):
        for dx in range(-r, r + 1):
            out += np.roll(np.roll(a, dy, 0), dx, 1)
            n += 1
    return out / n


def immagini():
    m = mappa()
    alb = np.array([MAT[n][0] for n in NOMI])[m]
    t_notte = np.array([MAT[n][1] for n in NOMI])[m]
    t_alba = np.array([MAT[n][2] for n in NOMI])[m]
    alt = np.array([MAT[n][3] for n in NOMI])[m]
    rng = np.random.default_rng(5)
    alb = alb * (1 + rng.normal(0, 0.08, alb.shape))
    bosco = m == NOMI.index("bosco")
    alb[bosco] *= 0.7 + 0.6 * rng.random(bosco.sum())

    # 1. TV di giorno: Sole da sud-est, ombre verso nord-ovest
    ombra = _ombre(alt, -1, -1)
    tv = alb * np.where(ombra, 0.35, 1.0)
    out = {"tv": _a_display(tv, P.AMBRA, rng, 0.012)}

    # 2. bassa luminosità di notte: Luna debole, guadagno alto, rumore di fotoni, alone delle luci
    ombra_l = _ombre(alt, 1, -1, 5)
    bl = alb * np.where(ombra_l, 0.5, 1.0) * 0.06
    bl = bl + rng.poisson(bl * 900) / 900.0 * 0.6
    luci = np.zeros_like(bl)
    for x, y in ((142, 164), (58, 162)):            # lampada del posto comando, fari del camion
        ys, xs = np.mgrid[0:H, 0:W]
        luci += 0.25 * np.exp(-((xs - x) ** 2 + (ys - y) ** 2) / 30.0)
    bl = np.minimum(bl + luci, 0.2)
    bl = _sfoca(bl, 1)
    out["bl"] = _a_display(bl, P.AMBRA, rng, 0.004)

    # 3 e 4. termico «1989»: rivelatore di 96×64, sfocato, strisce di non uniformità, bianco caldo
    def termico(temp, rumore):
        fy, fx = H / 64.0, W / 96.0
        ys, xs = np.mgrid[0:64, 0:96]
        camp = temp[(ys * fy).astype(int), (xs * fx).astype(int)]
        camp = _sfoca(camp, 1)
        camp += rng.normal(0, rumore, (64, 1))       # strisce: ogni riga del rivelatore ha il suo scarto
        grande = camp[(np.arange(H)[:, None] / fy).astype(int).clip(0, 63),
                      (np.arange(W)[None, :] / fx).astype(int).clip(0, 95)]
        return grande

    # di notte una compressione logaritmica tiene leggibili sia il prato freddo sia il generatore;
    # all'alba, nel crossover, il guadagno automatico insegue i due punti caldi e il resto si appiattisce
    out["termico"] = _a_display(np.log1p(np.maximum(termico(t_notte, 0.35), -0.9) + 1), P.HUD, rng, 0.02)
    out["alba"] = _a_display(termico(t_alba, 0.35), P.HUD, rng, 0.25)
    return out


def _cornice(t, f, x0, y0, testo_alto, testo_basso, col):
    fos = f["fosforo_5x7"]
    cx, cy = x0 + 154, y0 + 98
    for a, b in (((-40, 0), (-10, 0)), ((10, 0), (40, 0)), ((0, -30), (0, -10)), ((0, 10), (0, 30))):
        t.linea(cx + a[0], cy + a[1], cx + b[0], cy + b[1], col + 7)
    t.cornice(cx - 18, cy - 15, 37, 31, col + 7)
    fos.disegna(t, x0 + 4, y0 + 4, testo_alto, col + 7)
    fos.disegna(t, x0 + 304, y0 + 186, testo_basso, col + 7, allinea="destra")


def disegna(f):
    pal = P.costruisci("giorno")
    t = Tela(sfondo=P.NERI + 1)
    chiaro, medio = P.NERI + 7, P.NERI + 5
    b7 = f["gost_b7"]
    f["gost_a14"].disegna(t, 8, 6, "TAVOLA 6 — SENSORI: BATTERIA I-HAWK, ×8", chiaro)
    b7.disegna(t, 632, 10, "PRIZRAK · GUIDA DI STILE", medio, allinea="destra")
    img = immagini()
    riquadri = [
        ("tv", 8, 30, P.AMBRA, "TV ×8", "GIORNO 14:00",
         "TV DI GIORNO (TIPO KAIRA): CONTRASTO PIENO, OMBRE DAL SOLE"),
        ("bl", 324, 30, P.AMBRA, "BL ×8", "NOTTE, LUNA 30%",
         "BASSA LUMINOSITÀ (TIPO MERKURIY): RUMORE E ALONI DELLE LUCI"),
        ("termico", 8, 252, P.HUD, "IR ×8  BIANCO CALDO", "NOTTE 02:00",
         "TERMICO «1989»: 96×64 PUNTI, STRISCE DEL RIVELATORE"),
        ("alba", 324, 252, P.HUD, "IR ×8  BIANCO CALDO", "ALBA, CROSSOVER",
         "ALL'ALBA: SPICCANO SOLO GENERATORE E CAMION ACCESI"),
    ]
    for chiave, x0, y0, col, alto, basso, didascalia in riquadri:
        t.riempi(x0 - 1, y0 - 1, W + 2, H + 2, P.NERI + 3)
        t.pix[y0:y0 + H, x0:x0 + W] = img[chiave]
        _cornice(t, f, x0, y0, alto, basso, col)
        b7.disegna(t, x0, y0 + H + 5, didascalia, medio)
    b7.disegna(t, 8, 471, "IMMAGINI SINTETICHE DA UNA MAPPA DI MATERIALI: ALBEDO, OMBRE, TEMPERATURE STIMATE, RUMORE E GUADAGNO AUTOMATICO",
               P.NERI + 4)
    return t, pal
