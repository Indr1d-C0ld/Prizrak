"""I modelli della difesa aerea della vertical slice (Fulda 1986): batteria I-HAWK PIP II e AN/TPS-43E.

Set minimo del dossier 04 §6.4. Misure dai dossier 04 §2.3 e §1, 12 §4.3, 15 §6.1 e da fonti pubbliche; dove le
fonti tacciono la misura è una STIMA da foto d'epoca, marcata [B] nel campo `fonti` del modello. Assi del modello in
metri: x avanti (il timone per i rimorchi, il muso per i camion), y a destra, z in alto.

Ogni funzione restituisce un forme.Modello; MODELLI li elenca col nome del file.
"""
import math

import numpy as np

from forme import MIMETICA, Modello

# vernici della palette «12» (tools/stile/palette.py): verde NATO a tre colori (dossier 12 §2.8: FS 34094 verde,
# FS 30051 marrone, FS 37030 nero, dal 1984 circa), grigi per le antenne, nero fisso per le aperture
MATERIALI = {
    "verde": ("verde", 8), "marrone": ("sabbia", 4), "nero": ("grigio scuro", 3),
    "antenna": ("grigio chiaro", 8), "antenna_retro": ("grigio chiaro", 5),
    "metallo": ("grigio scuro", 9), "gomma": ("grigio scuro", 2), "apertura": ("fisso", 32),
    "vetro": ("grigio-blu", 4), "missile": ("crema", 13), "telone": ("verde", 6),
    "erba": ("prato", 7), "terra": ("roccia", 6),
    "oliva": ("verde", 7),
}

F_MIMETICA = "dossier 12 §2.8: verde NATO a tre colori CARC (FS 34094, 30051, 37030) dal 1984 circa [M]; schema " \
             "delle macchie STIMA"
F_HAWK = "dossier 04 §2.3: composizione I-HAWK PIP II, ruoli dei radar, 20 giri/min sincroni PAR e CWAR [M]"
F_FOTO = "foto dell'Esercito USA di pubblico dominio (NARA, DVIDS) come riferimento di forma, nessuna immagine nel " \
         "progetto: proporzioni STIMA [B]"


def rimorchio(m, x0, x1, larghezza, h, assi, r, lr, timone=1.3, martinetti=True, mozzo="metallo"):
    """Rimorchio dell'esercito: pianale, ruote fuori sagoma coi parafanghi, timone ad A, martinetti di livellamento."""
    w = larghezza / 2
    m.scatola(x0, x1, -w, w, h - 0.25, h, MIMETICA, div=(2, 1, 1))
    for xa in assi:
        for s in (1, -1):
            y = s * (w + 0.03 + lr / 2)
            m.ruota_veicolo(xa, y, r, lr, mozzo=mozzo)
            zt = r * math.cos(math.pi / 8) + r + 0.05
            m.scatola(xa - 1.1 * r, xa + 1.1 * r, y - lr / 2 - 0.04, y + lr / 2 + 0.04, zt, zt + 0.04, "metallo")
    if timone:
        punta = (x1 + timone, 0.0, h - 0.35)
        for s in (1, -1):
            m.asta((x1 - 0.3, s * w * 0.6, h - 0.15), punta, 0.1, "metallo")
        m.scatola(punta[0] - 0.05, punta[0] + 0.15, -0.08, 0.08, punta[2] - 0.06, punta[2] + 0.06, "metallo")
        xp = punta[0] - 0.35
        m.asta((xp, 0.0, h - 0.3), (xp, 0.0, 0.1), 0.08, "metallo")
        m.scatola(xp - 0.12, xp + 0.12, -0.12, 0.12, 0.0, 0.1, "metallo")
    if martinetti:
        for xc in (x0 + 0.2, x1 - 0.2):
            for s in (1, -1):
                yc = s * (w - 0.15)
                m.asta((xc, yc, h - 0.25), (xc, yc, 0.08), 0.1, "metallo")
                m.scatola(xc - 0.15, xc + 0.15, yc - 0.15, yc + 0.15, 0.0, 0.08, "metallo")


def bocca_nera(lato):
    """Materiale per un tromba o una griglia: la faccia rivolta lungo `lato` è un'apertura."""
    lato = np.asarray(lato, float)
    return lambda n, c: "apertura" if n @ lato > 0.9 else "metallo"


def riflettore_cilindrico(m, xv, larghezza, z0, altezza, focale, inclinazione, colonne, righe, spessore=0.12):
    """Riflettore curvo in orizzontale (parabola di focale data), inclinato all'indietro; il concavo guarda +x.
    Restituisce le griglie del fronte e del retro."""
    up = np.array([-math.sin(math.radians(inclinazione)), 0.0, math.cos(math.radians(inclinazione))])
    ys = np.linspace(-larghezza / 2, larghezza / 2, colonne + 1)
    hs = np.linspace(0, altezza, righe + 1)
    F = np.zeros((righe + 1, colonne + 1, 3))
    B = np.zeros_like(F)
    for j, y in enumerate(ys):
        base = np.array([xv + y * y / (4 * focale), y, z0])
        n = np.array([1.0, -y / (2 * focale), 0.0])
        n /= np.linalg.norm(n)
        for i, hh in enumerate(hs):
            F[i, j] = base + hh * up
            B[i, j] = base + hh * up - spessore * n
    m.guscio(F, B, "antenna", "antenna_retro", "antenna_retro")
    return F, B


# --- 1. PAR ---
def an_mpq50_par():
    m = Modello("AN/MPQ-50 PAR", "radar", [
        F_HAWK,
        "Wikipedia, MIM-23 Hawk: riflettore ellittico a traliccio di 6,7 × 1,4 m, 20 giri/min [M]; dossier 04 §2.3 "
        "dà 1,6 × 6,7 m [B]",
        "riflettore pieno al posto del traliccio, inclinazione 10°, focale 2,6 m, barra IFF in cima: STIMA [B]",
        "rimorchio a un asse 4,6 × 2,0 m, pianale a 1,0 m, perno dell'antenna a 1,9 m: STIMA da foto [B]",
        F_FOTO, F_MIMETICA,
    ], MATERIALI, seme=50)
    rimorchio(m, -2.3, 2.3, 2.0, 1.0, [-0.5], 0.48, 0.32)
    m.scatola(-2.2, 0.9, -0.95, 0.95, 1.0, 2.2, MIMETICA, div=(3, 2, 1))
    for s in (1, -1):
        m.scatola(-1.9, -0.7, s * 0.95 - (0.02 if s < 0 else 0), s * 0.95 + (0.02 if s > 0 else 0), 1.35, 1.95,
                  "apertura")
    xa = 1.6
    m.cilindro((xa, 0, 1.0), (xa, 0, 1.9), 0.55, 0.45, MIMETICA)
    with m.parte("antenna", perno=(xa, 0, 1.9), asse=(0, 0, 1), giri_min=20.0):
        m.cilindro((xa, 0, 1.9), (xa, 0, 2.25), 0.42, 0.42, "metallo")
        xv, f = 1.25, 2.6
        F, B = riflettore_cilindrico(m, xv, 6.7, 2.32, 1.4, f, 10, colonne=6, righe=2)
        for p in (B[1, 1], B[1, 5], B[1, 3]):
            m.asta((xa, 0, 2.2), p + np.array([0.04, 0, 0]), 0.1, "metallo")
        xf, zf = xv + 0.85 * f, 2.6
        m.asta((xa + 0.3, 0, 2.15), (xf + 0.3, 0, zf), 0.12, "metallo")
        m.cilindro((xf + 0.35, 0, zf), (xf, 0, zf), 0.12, 0.3, bocca_nera((-1, 0, 0)), n=4, fase=0.5)
        zt = F[2, 3][2]
        xt = F[2, 3][0]
        m.scatola(xt - 0.2, xt + 0.0, -2.2, 2.2, zt + 0.06, zt + 0.32, "antenna_retro")
        for s in (1, -1):
            m.asta((xt - 0.1, s * 1.5, zt - 0.05), (xt - 0.1, s * 1.5, zt + 0.08), 0.08, "metallo")
    return m


# --- 2. CWAR ---
def an_mpq55_cwar():
    m = Modello("AN/MPQ-55 CWAR", "radar", [
        F_HAWK,
        "dossier 04 §2.3: onda continua in banda J (X), antenne separate per trasmettere e ricevere, sincrona col "
        "PAR a 20 giri/min [M]",
        "due riflettori a tromba sovrapposti di 1,8 × 0,55 m con l'illuminatore sotto: STIMA da foto [B]",
        "rimorchio a un asse 3,8 × 1,8 m, perno dell'antenna a 1,8 m: STIMA [B]",
        F_FOTO, F_MIMETICA,
    ], MATERIALI, seme=55)
    rimorchio(m, -1.9, 1.9, 1.8, 0.95, [-0.4], 0.42, 0.3)
    m.scatola(-1.8, 0.4, -0.85, 0.85, 0.95, 1.95, MIMETICA, div=(2, 2, 1))
    m.scatola(-1.82, -1.8, -0.5, 0.5, 1.1, 1.8, "apertura")
    xa = 1.1
    m.cilindro((xa, 0, 0.95), (xa, 0, 1.8), 0.45, 0.35, MIMETICA)
    with m.parte("antenna", perno=(xa, 0, 1.8), asse=(0, 0, 1), giri_min=20.0):
        m.cilindro((xa, 0, 1.8), (xa, 0, 2.1), 0.38, 0.38, "metallo")
        m.scatola(xa - 0.45, xa - 0.25, -0.15, 0.15, 2.1, 3.45, "metallo")
        for z0 in (2.2, 2.9):
            dietro, davanti = xa - 0.25, xa + 0.3
            pts = [(dietro, s * 0.65, z) for s in (1, -1) for z in (z0 + 0.1, z0 + 0.45)]
            pts += [(davanti, s * 0.9, z) for s in (1, -1) for z in (z0, z0 + 0.55)]
            m.solido(pts, lambda n, c: "antenna" if n[0] > 0.9 else "antenna_retro")
            m.asta((davanti - 0.05, 0, z0 + 0.02), (davanti + 0.45, 0, z0 + 0.12), 0.08, "metallo")
            m.cilindro((davanti + 0.6, 0, z0 + 0.15), (davanti + 0.4, 0, z0 + 0.15), 0.06, 0.13,
                       bocca_nera((-1, 0, 0)), n=4)
    return m


# --- 3. HPI ---
def an_mpq57_hpi():
    m = Modello("AN/MPQ-57 HPI", "radar", [
        F_HAWK,
        "Wikipedia, MIM-23 Hawk: due grandi antenne a piatto affiancate, una trasmette e una riceve [M]",
        "dossier 04 §2.3: PIP fase II con il TAS (OD-179/TVY), inseguitore TV sopra le antenne [M]",
        "piatti di 1,5 m di diametro, perno del brandeggio a 1,9 m, rimorchio 4,4 × 2,0 m: STIMA [B]",
        "brandeggio comandato dal motore (giri_min = 0); elevazione dei piatti non modellata: STIMA",
        F_FOTO, F_MIMETICA,
    ], MATERIALI, seme=57)
    rimorchio(m, -2.2, 2.2, 2.0, 1.0, [-0.5], 0.48, 0.32)
    m.scatola(-2.1, 0.5, -0.95, 0.95, 1.0, 2.1, MIMETICA, div=(3, 2, 1))
    for s in (1, -1):
        m.scatola(-1.7, -0.5, s * 0.95 - (0.02 if s < 0 else 0), s * 0.95 + (0.02 if s > 0 else 0), 1.3, 1.85,
                  "apertura")
    xa = 1.4
    m.cilindro((xa, 0, 1.0), (xa, 0, 1.9), 0.5, 0.4, MIMETICA)
    with m.parte("brandeggio", perno=(xa, 0, 1.9), asse=(0, 0, 1), giri_min=0.0):
        m.cilindro((xa, 0, 1.9), (xa, 0, 2.15), 0.45, 0.45, "metallo")
        m.scatola(xa - 0.4, xa + 0.3, -0.28, 0.28, 2.15, 2.95, MIMETICA)
        m.asta((xa - 0.05, -0.3, 2.9), (xa - 0.05, 0.3, 2.9), 0.16, "metallo")
        puntamento = np.array([1.0, 0.0, 0.09])
        for s in (1, -1):
            c = np.array([xa + 0.45, s * 0.98, 2.95])
            m.piatto(c, puntamento, 0.75, 0.26, 0.14, "antenna", "antenna_retro", n=8)
            m.asta((xa + 0.2, s * 0.28, 2.9), c - 0.3 * puntamento, 0.12, "metallo")
            m.cilindro(c - 0.24 * puntamento, c + 0.38 * puntamento, 0.07, 0.07, "metallo", n=6)
        m.scatola(xa - 0.3, xa + 0.32, -0.22, 0.22, 2.95, 3.25, "metallo")
        m.scatola(xa + 0.32, xa + 0.35, -0.1, 0.1, 3.02, 3.16, "apertura")
    return m


# --- 4. M192 ---
def missile_mim23b(m, x, y, z):
    """MIM-23B: 5,03 m, corpo di 0,37 m, quattro ali a delta lunghe con gli elevoni, apertura 1,21 m (a X)."""
    L, r = 5.03, 0.185
    m.fuso([(L / 2, 0.0), (L / 2 - 0.32, 0.12), (L / 2 - 0.9, r), (-L / 2, r)], ((x, y, z), (1, 0, 0)), "missile",
           n=6)
    for k in range(4):
        a = math.radians(45 + 90 * k)
        rad = np.array([0.0, math.sin(a), math.cos(a)])
        tg = np.array([0.0, math.cos(a), -math.sin(a)]) * 0.015
        c = np.array([x, y, z])
        radice = [c + np.array([-L / 2 + 0.07, 0, 0]) + 0.15 * rad, c + np.array([-0.75, 0, 0]) + 0.15 * rad]
        punta = [c + np.array([-L / 2 + 0.07, 0, 0]) + 0.605 * rad, c + np.array([-1.85, 0, 0]) + 0.605 * rad]
        m.solido([p + s * tg for p in radice + punta for s in (1, -1)], "missile")


def m192_lanciatore():
    m = Modello("M192 lanciatore trinato", "lanciatore", [
        "dossier 04 §2.3: 6 lanciatori per batteria, 3 missili ciascuno; MIM-23B 5,03 m, 635 kg [M]",
        "Wikipedia, MIM-23 Hawk: MIM-23B lungo 5,03 m, corpo di 0,37 m, apertura alare 1,21 m (MIM-23A) [M]",
        "lanciatore trainato su un asse con quattro stabilizzatori; modello in scala 1:35 lungo 140 mm, cioè "
        "circa 4,9 m [B]",
        "missili affiancati a 0,95 m, quello centrale 0,22 m più alto; perno dell'elevazione a 1,95 m: STIMA [B]",
        "parti: «brandeggio» (asse z) contiene «elevazione» (asse −y: angolo positivo = muso in alto, 0–45° "
        "STIMA); entrambe comandate dal motore",
        F_FOTO, F_MIMETICA,
    ], MATERIALI, seme=192)
    m.scatola(-1.9, 1.9, -0.5, 0.5, 0.45, 0.9, MIMETICA, div=(2, 1, 1))
    for s in (1, -1):
        m.ruota_veicolo(-0.4, s * 0.68, 0.45, 0.3)
    punta = (3.0, 0.0, 0.6)
    for s in (1, -1):
        m.asta((1.6, s * 0.35, 0.7), punta, 0.1, "metallo")
    m.scatola(2.95, 3.15, -0.08, 0.08, 0.54, 0.66, "metallo")
    for sx in (1, -1):
        for sy in (1, -1):
            pad = (sx * 2.3, sy * 1.9)
            m.asta((sx * 1.5, sy * 0.45, 0.6), (pad[0], pad[1], 0.12), 0.12, "metallo")
            m.scatola(pad[0] - 0.22, pad[0] + 0.22, pad[1] - 0.22, pad[1] + 0.22, 0.0, 0.1, "metallo")
    m.cilindro((0, 0, 0.9), (0, 0, 0.98), 0.75, 0.75, "metallo")
    with m.parte("brandeggio", perno=(0, 0, 0.98), asse=(0, 0, 1), giri_min=0.0):
        m.cilindro((0, 0, 0.98), (0, 0, 1.15), 0.8, 0.8, MIMETICA)
        for s in (1, -1):
            m.scatola(-0.35, 0.35, s * 0.22 - (0.16 if s < 0 else 0), s * 0.22 + (0.16 if s > 0 else 0), 1.15, 2.05,
                      MIMETICA)
        zt = 1.95
        with m.parte("elevazione", perno=(0, 0, zt), asse=(0, -1, 0), giri_min=0.0):
            m.asta((0, -0.42, zt), (0, 0.42, zt), 0.18, "metallo")
            m.scatola(-0.6, 0.6, -1.25, 1.25, 2.05, 2.2, MIMETICA)
            for y, dz in ((-0.95, 0.0), (0.0, 0.22), (0.95, 0.0)):
                zc = 2.2 + 0.08 + 0.185 + dz
                m.scatola(-1.9, 1.9, y - 0.06, y + 0.06, 2.2, zc - 0.17, "metallo")
                missile_mim23b(m, 0.3, y, zc)
    return m


# --- 5. BCC ---
def an_tsw8_bcc():
    m = Modello("AN/TSW-8 BCC", "posto_comando", [
        "dossier 04 §2.3: BCC, posto comando di batteria, con l'ICC; l'ufficiale assegna il bersaglio a una sezione "
        "[M]",
        "Wikipedia, MIM-23 Hawk: TSW-8 Battery Control Central dell'Improved Hawk [M]",
        "shelter di 4,3 × 2,1 × 2,0 m su rimorchio a due assi, condizionatore davanti, due antenne a frusta: STIMA "
        "[B]",
        F_FOTO, F_MIMETICA,
    ], MATERIALI, seme=8)
    rimorchio(m, -2.4, 2.4, 2.1, 1.05, [-1.5, 1.5], 0.45, 0.3, timone=1.4)
    m.scatola(-2.3, 2.0, -1.05, 1.05, 1.05, 3.05, MIMETICA, div=(3, 2, 2))
    m.scatola(2.0, 2.45, -0.7, 0.7, 1.6, 2.6, MIMETICA)
    m.scatola(2.45, 2.47, -0.5, 0.5, 1.8, 2.45, "apertura")
    m.scatola(-2.32, -2.3, -0.45, 0.45, 1.2, 2.85, "metallo")
    m.scatola(-2.7, -2.32, -0.4, 0.4, 0.55, 0.65, "metallo")
    m.scatola(-0.4, 0.4, 1.05, 1.07, 2.2, 2.7, "apertura")
    for x, y in ((-1.9, 0.8), (-1.6, -0.8)):
        m.asta((x, y, 3.05), (x, y, 6.0), 0.04, "metallo")
        m.scatola(x - 0.08, x + 0.08, y - 0.08, y + 0.08, 3.05, 3.2, "metallo")
    return m


# --- 6. generatore ---
def generatore():
    m = Modello("gruppo elettrogeno su rimorchio", "generatore", [
        "Wikipedia, MIM-23 Hawk: generatori da 56 kVA a 400 Hz (Hawk base), 60 kW (fase III) [M]",
        "dossier 15 §6.1: generatori sempre caldi, bersaglio termico della batteria [M]",
        "cofano di 2,4 × 1,45 × 1,2 m su rimorchio a un asse, scarico verticale, griglie sui fianchi: STIMA [B]",
        F_FOTO, F_MIMETICA,
    ], MATERIALI, seme=60)
    rimorchio(m, -1.4, 1.4, 1.5, 0.75, [0.0], 0.4, 0.26, timone=1.1)
    m.scatola(-1.3, 1.1, -0.72, 0.72, 0.75, 1.95, MIMETICA, div=(2, 1, 1))
    for s in (1, -1):
        m.scatola(-1.0, -0.2, s * 0.72 - (0.02 if s < 0 else 0), s * 0.72 + (0.02 if s > 0 else 0), 1.05, 1.7,
                  "apertura")
    m.scatola(1.1, 1.12, -0.5, 0.5, 0.95, 1.75, "apertura")
    m.scatola(0.2, 0.9, -0.74, -0.72, 1.1, 1.7, "metallo")
    m.cilindro((-0.9, 0.4, 1.95), (-0.9, 0.4, 2.45), 0.06, 0.06, "metallo", n=6)
    return m


# --- 7. M35 ---
def m35_camion():
    m = Modello("autocarro M35A2 da 2½ t col telone", "veicolo", [
        "dossier 12 §4.3: M35A2 6,7 × 2,4 × 2,9 m con la centina [M]",
        "passo 3,86 m al centro del tandem, assi posteriori a 1,22 m, ruote 9.00-20 (diametro 1,05 m): STIMA [B]",
        "cabina con la capote di tela, cassone col telone su centine: STIMA da foto [B]",
        F_FOTO, F_MIMETICA,
    ], MATERIALI, seme=35)
    m.scatola(-3.3, 3.2, -0.45, 0.45, 0.75, 1.0, "metallo")
    m.scatola(3.2, 3.35, -1.1, 1.1, 0.7, 0.95, MIMETICA)
    m.scatola(3.0, 3.06, -0.45, 0.45, 1.0, 1.6, "apertura")
    m.solido([(3.0, s * 0.5, z) for s in (1, -1) for z in (1.0, 1.6)] +
             [(1.75, s * 0.55, z) for s in (1, -1) for z in (1.0, 1.75)], MIMETICA)
    for s in (1, -1):
        y0, y1 = sorted((s * 0.55, s * 1.15))
        m.scatola(1.75, 3.1, y0, y1, 1.15, 1.22, MIMETICA)
        y0, y1 = sorted((s * 0.75, s * 0.95))
        m.scatola(3.1, 3.16, y0, y1, 1.24, 1.4, "vetro")
    m.scatola(0.65, 1.75, -1.1, 1.1, 1.0, 1.85, MIMETICA, div=(1, 2, 1))
    m.scatola(1.7, 1.75, -1.0, 1.0, 1.88, 2.4, lambda n, c: "vetro" if abs(n[0]) > 0.9 else "metallo")
    m.scatola(0.65, 1.75, -1.1, 1.1, 2.4, 2.55, "telone")
    m.scatola(0.65, 0.72, -1.1, 1.1, 1.85, 2.4, "telone")
    for s in (1, -1):
        y0, y1 = sorted((s * 1.08, s * 1.1))
        m.scatola(0.72, 1.7, y0, y1, 1.85, 2.4, "telone")
    m.scatola(-3.35, 0.5, -1.2, 1.2, 1.0, 1.75, MIMETICA, div=(3, 1, 1))
    profilo = [(-1.2, 1.75), (1.2, 1.75), (1.2, 2.45), (0.85, 2.85), (-0.85, 2.85), (-1.2, 2.45)]
    m.solido([(x, y, z) for x in (-3.35, 0.5) for y, z in profilo], "telone")
    for s in (1, -1):
        m.ruota_veicolo(2.4, s * 1.0, 0.52, 0.3, mozzo=None)
        for xa in (-0.85, -2.07):
            m.ruota_veicolo(xa, s * 0.9, 0.52, 0.55, mozzo=None)
    return m


# --- 8. TPS-43E ---
def an_tps43e():
    m = Modello("AN/TPS-43E", "radar", [
        "dossier 04 §1.1: radar 3D mobile della USAF, banda E-F/S, 6 giri/min, antenna a 8 m (STIMA) [A]",
        "Wikipedia, AN/TPS-43: riflettore di 4,27 × 6,20 m (14 piedi × 20 piedi e 4 pollici), illuminatore a "
        "«organ pipe», sistema sotto i 3400 kg [M]",
        "FortWiki: il TPS-43E è in due blocchi, shelter operativo-elettronico e pallet dell'antenna [M]",
        "riflettore inclinato di 15° sopra lo shelter, perno a 2,75 m, illuminatore davanti in basso, barra IFF in "
        "cima; shelter dell'operatore a 6 m dietro: STIMA [B]",
        "shelter di 3,9 × 2,1 × 2,1 m e 3,7 × 2,2 × 2,2 m su pattini: STIMA [B]",
        "dossier 04 §6.4 e dossier 14 §6.1: mezzi USAF in verde NATO o MERDC [B]", F_FOTO,
    ], MATERIALI, seme=43)
    # shelter dell'antenna
    for s in (1, -1):
        y0, y1 = sorted((s * 0.8, s * 1.0))
        m.scatola(-2.0, 2.0, y0, y1, 0.0, 0.15, "metallo")
    m.scatola(-1.95, 1.95, -1.05, 1.05, 0.15, 2.25, MIMETICA, div=(3, 2, 2))
    m.scatola(-0.5, 0.5, 1.05, 1.07, 0.3, 2.05, "metallo")
    m.scatola(1.95, 1.97, -0.5, 0.5, 1.2, 1.9, "apertura")
    m.cilindro((0, 0, 2.25), (0, 0, 2.75), 0.7, 0.55, "metallo")
    with m.parte("antenna", perno=(0, 0, 2.75), asse=(0, 0, 1), giri_min=6.0):
        m.cilindro((0, 0, 2.75), (0, 0, 3.0), 0.6, 0.6, "metallo")
        xv, f = -0.6, 3.0
        F, B = riflettore_cilindrico(m, xv, 6.2, 3.05, 4.27, f, 15, colonne=6, righe=3)
        for p in (B[0, 3], B[1, 1], B[1, 5], B[2, 3]):
            m.asta((0.0, 0, 2.95), p + np.array([0.05, 0, 0]), 0.12, "metallo")
        xf = xv + 0.95 * f
        m.scatola(xf - 0.25, xf + 0.25, -0.35, 0.35, 3.1, 4.6, "metallo")
        m.scatola(xf - 0.28, xf - 0.25, -0.28, 0.28, 3.2, 4.5, "apertura")
        for s in (1, -1):
            m.asta((0.3, s * 0.4, 2.95), (xf - 0.1, s * 0.3, 3.15), 0.1, "metallo")
            m.asta(F[0, 3 + 2 * s] + np.array([0.05, 0, 0.05]), (xf - 0.1, s * 0.3, 4.5), 0.08, "metallo")
        xt, zt = F[3, 3][0], F[3, 3][2]
        m.scatola(xt - 0.3, xt + 0.0, -2.4, 2.4, zt + 0.08, zt + 0.48, "antenna_retro")
        for s in (1, -1):
            m.asta((xt - 0.15, s * 1.6, zt - 0.1), (xt - 0.15, s * 1.6, zt + 0.1), 0.08, "metallo")
    # shelter dell'operatore
    x0, x1 = -11.6, -7.9
    for s in (1, -1):
        y0, y1 = sorted((s * 0.85, s * 1.05))
        m.scatola(x0 - 0.05, x1 + 0.05, y0, y1, 0.0, 0.15, "metallo")
    m.scatola(x0, x1, -1.1, 1.1, 0.15, 2.35, MIMETICA, div=(3, 2, 2))
    m.scatola(x0 - 0.45, x0, -0.6, 0.6, 0.9, 1.9, MIMETICA)
    m.scatola(x0 - 0.47, x0 - 0.45, -0.45, 0.45, 1.05, 1.75, "apertura")
    m.scatola(-10.2, -9.3, 1.1, 1.12, 0.3, 2.1, "metallo")
    m.scatola(-10.25, -9.25, 1.12, 1.5, 0.2, 0.3, "metallo")
    m.asta((x1 + 0.4, -0.8, 2.35), (x1 + 0.4, -0.8, 5.0), 0.04, "metallo")
    return m


# --- terrapieno dei lanciatori ---
def terrapieno_lanciatore():
    m = Modello("terrapieno a ferro di cavallo del lanciatore", "struttura", [
        "dossier 15 §6.1: ogni lanciatore in un terrapieno a ferro di cavallo nelle posizioni permanenti, pianta "
        "STIMA [B]",
        "piazzola libera di 10 × 10 m, argine alto 1,6 m, base 3,5 m, cresta 1,0 m, aperto dietro (verso −x): "
        "STIMA [B]",
    ], MATERIALI, seme=1)

    def mat(n, c):
        return "erba" if n[2] > 0.9 else "terra"

    prof = [(0.0, 0.0), (3.5, 0.0), (2.25, 1.6), (1.25, 1.6)]
    m.solido([(5.0 + a, y, z) for a, z in prof for y in (-8.5, 8.5)], mat)
    for s in (1, -1):
        m.solido([(x, s * (5.0 + a), z) for a, z in prof for x in (-5.0, 6.75)] +
                 [(-6.2, s * (5.0 + 1.75), 0.0)], mat)
    return m


def _cingolato(m, lung, largh, alto, verde, cingolo=0.55):
    """Scafo e cingoli di un mezzo cingolato, con l'asse x verso la prua: le misure sono le massime, le forme STIMA."""
    w = largh / 2.0
    for s in (1, -1):
        y0, y1 = sorted((s * (w - cingolo), s * w))
        m.scatola(-lung / 2.0, lung / 2.0, y0, y1, 0.1, 1.0, "gomma")
    m.scatola(-lung / 2.0, lung / 2.0 - 0.3, -(w - cingolo), w - cingolo, 0.4, alto, verde, div=(2, 1, 1))
    m.solido([(lung / 2.0 - 0.3, s * (w - cingolo), z) for s in (1, -1) for z in (0.4, alto)] + [(lung / 2.0, s * (w - cingolo), 0.6) for s in (1, -1)], verde)


def _carro(nome, seme, fonti, lung, largh, h_scafo, alto, l_torre, largh_torre, l_cannone, verde):
    m = Modello(nome, "veicolo", fonti, MATERIALI, seme=seme)
    _cingolato(m, lung, largh, h_scafo, verde)
    m.scatola(-l_torre / 2.0 - 0.3, l_torre / 2.0 - 0.3, -largh_torre / 2.0, largh_torre / 2.0, h_scafo, alto, verde)
    m.cilindro((l_torre / 2.0 - 0.3, 0, (h_scafo + alto) / 2.0), (l_torre / 2.0 - 0.3 + l_cannone, 0, (h_scafo + alto) / 2.0), 0.13, 0.11, "metallo", n=6)
    return m


def carro_m1():
    return _carro("carro M1 Abrams", 1, ["dossier 12 §2.2: 7,92 m lo scafo, 9,77 col cannone, 3,66 × 2,44 m [M]", "forme STIMA [B]", F_MIMETICA], 7.92, 3.66, 1.5, 2.44, 3.9, 3.0, 2.2, MIMETICA)


def carro_t72():
    return _carro("carro T-72", 72, ["dossier 13 §6.1: 6,95 m lo scafo, 9,53 col cannone, 3,59 × 2,23 m [M]", "vale anche per T-64 e T-80 finché non hanno il loro; forme STIMA [B]"], 6.95, 3.59, 1.4, 2.23, 3.0, 2.8, 3.0, "oliva")


def cingolato_m2():
    m = Modello("cingolato M2 Bradley", "veicolo", ["dossier 12 §2.3: 6,55 × 3,28 × 2,98 m [M]", "forme STIMA [B]", F_MIMETICA], MATERIALI, seme=2)
    _cingolato(m, 6.55, 3.28, 2.3, MIMETICA, 0.5)
    m.scatola(-0.8, 0.8, -0.9, 0.9, 2.3, 2.98, MIMETICA)
    m.cilindro((0.8, 0, 2.65), (2.6, 0, 2.65), 0.06, 0.05, "metallo", n=5)
    return m


def cingolato_m113():
    m = Modello("cingolato M113A2", "veicolo", ["dossier 12 §2.3: 4,86 × 2,69 × 2,50 m [M]", "forme STIMA [B]", F_MIMETICA], MATERIALI, seme=113)
    _cingolato(m, 4.86, 2.69, 2.1, MIMETICA, 0.42)
    m.scatola(-0.2, 0.3, -0.3, 0.3, 2.1, 2.5, "metallo")
    return m


def cingolato_bmp():
    m = Modello("cingolato BMP", "veicolo", ["dossier 13 §6.2: BMP-2 6,72 × 3,15 × 2,45 m, BMP-1 6,74 × 2,94 × 2,15 [M]", "forme STIMA [B]"], MATERIALI, seme=82)
    _cingolato(m, 6.72, 3.15, 1.75, "oliva", 0.45)
    m.scatola(-0.4, 0.9, -0.85, 0.85, 1.75, 2.45, "oliva")
    m.cilindro((0.9, 0, 2.15), (3.0, 0, 2.2), 0.05, 0.04, "metallo", n=5)
    return m


def camion_ural():
    m = Modello("autocarro Ural-4320", "veicolo", ["dossier 13 §6: 7,37 × 2,50 × 2,87 m [M]", "forme STIMA [B]"], MATERIALI, seme=43)
    for x in (-2.8, -1.6, 2.6):
        for s in (1, -1):
            y0, y1 = sorted((s * 0.75, s * 1.2))
            m.scatola(x - 0.55, x + 0.55, y0, y1, 0.0, 1.1, "gomma")
    m.scatola(-3.6, 3.6, -0.5, 0.5, 0.8, 1.1, "metallo")
    m.scatola(1.4, 3.65, -1.2, 1.2, 1.0, 2.2, "oliva")
    m.scatola(-3.68, 1.2, -1.25, 1.25, 1.1, 1.75, "oliva")
    m.scatola(-3.68, 1.2, -1.25, 1.25, 1.75, 2.87, "telone")
    return m


MODELLI = {
    "an_mpq50_par": an_mpq50_par, "an_mpq55_cwar": an_mpq55_cwar, "an_mpq57_hpi": an_mpq57_hpi,
    "m192_lanciatore": m192_lanciatore, "an_tsw8_bcc": an_tsw8_bcc, "generatore": generatore,
    "carro_m1": carro_m1, "carro_t72": carro_t72, "cingolato_m2": cingolato_m2, "cingolato_m113": cingolato_m113, "cingolato_bmp": cingolato_bmp, "camion_ural": camion_ural,
    "m35_camion": m35_camion, "an_tps43e": an_tps43e, "terrapieno_lanciatore": terrapieno_lanciatore,
}
