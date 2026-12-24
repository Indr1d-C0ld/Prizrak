"""Palette a 256 voci e colormap di luce e nebbia (dossier 10 §2.1, §2.2, §7.1).

Valori RGB a 8 bit. I colori del cockpit sono STIME da tarare su foto (dossier 10 §3.5).
"""
import numpy as np

# --- blocchi (dossier 10 §7.1) ---
SISTEMA = 0          # 0–15
COCKPIT = 16         # 16–47
SUKHOI, TURCHESE, NERI, BACHELITE, ROSSI = 16, 24, 32, 40, 44
FOSFORO = 48         # 48–63
HUD, AMBRA = 48, 56
SPIE = 64            # 64–79: rosso, giallo, verde, bianco × (spento, medio, acceso, alone)
SCENA = 80           # 80–207: 8 rampe da 16
FUOCO = 208          # 208–223
CIELO = 224          # 224–239, dallo zenit all'orizzonte
CARTA = 240          # 240–247
RISERVATI = 248      # 248–255

RAMPE_SCENA = ["bosco", "prato", "roccia", "sabbia", "neve", "acqua", "cemento", "metallo"]
NOMI_RAMPE = {"bosco": "bosco", "prato": "prato e campi", "roccia": "roccia e terra", "sabbia": "sabbia e steppa",
              "neve": "neve e ghiaccio", "acqua": "acqua", "cemento": "cemento e asfalto",
              "metallo": "metallo e vernici"}
ROSSO, GIALLO, VERDE, BIANCO = 0, 1, 2, 3
SPENTO, MEDIO, ACCESO, ALONE = 0, 1, 2, 3
CARTA_BIANCO, CARTA_VERDE, CARTA_BLU, CARTA_MARRONE, CARTA_ARANCIO, CARTA_GIALLO, INCHIOSTRO, TIMBRO = range(240, 248)
TRASPARENTE = 250


def rampa(n, *chiavi):
    """n gradini interpolati linearmente tra colori chiave (dal più scuro al più chiaro)."""
    chiavi = np.array(chiavi, dtype=float)
    t = np.linspace(0, len(chiavi) - 1, n)
    k = np.minimum(t.astype(int), len(chiavi) - 2)
    f = (t - k)[:, None]
    return np.rint(chiavi[k] * (1 - f) + chiavi[k + 1] * f).astype(int).tolist()


def spia(i, stato):
    return SPIE + i * 4 + stato


# Le rampe scaldano la tinta verso i chiari e tengono la saturazione al centro (dossier 10 §2.1)
CHIAVI_SCENA = {
    "bosco":   [(6, 12, 8), (30, 54, 28), (86, 116, 62), (150, 168, 112)],
    "prato":   [(12, 18, 8), (66, 90, 34), (136, 156, 70), (204, 204, 136)],
    "roccia":  [(14, 11, 9), (84, 68, 52), (150, 130, 100), (214, 200, 170)],
    "sabbia":  [(22, 16, 9), (118, 96, 60), (190, 166, 118), (238, 222, 184)],
    "neve":    [(30, 36, 50), (120, 132, 154), (196, 204, 218), (252, 252, 250)],
    "acqua":   [(3, 8, 16), (22, 46, 68), (68, 106, 128), (150, 180, 190)],
    "cemento": [(10, 10, 12), (68, 68, 70), (138, 136, 130), (216, 212, 204)],
    "metallo": [(8, 10, 12), (64, 74, 80), (128, 140, 146), (222, 226, 228)],
}

# --- disposizione del blocco della scena (dossier 14 §10.3) ---
# «12» (predefinita dal 30/10/2026): 6 rampe del terreno da 12, cemento da 8 e 6 rampe di vernici da 8 per le
# mimetiche. «16»: 8 rampe da 16, la guida di stile originale, tenuta per i confronti. La tabella tab() traduce
# (rampa, gradino da 0 a 15) nell'indice della disposizione attiva, così le tavole funzionano con entrambe.
LAYOUT = "12"
VERNICI = ["grigio chiaro", "grigio-blu", "grigio scuro", "verde", "sabbia", "crema"]
CHIAVI_VERNICI = {
    "grigio chiaro": [(44, 48, 52), (122, 128, 132), (196, 200, 202), (236, 238, 236)],
    "grigio-blu":    [(22, 28, 36), (78, 92, 106), (150, 164, 176)],
    "grigio scuro":  [(10, 11, 13), (50, 53, 56), (112, 114, 116)],
    "verde":         [(10, 16, 9), (46, 60, 34), (112, 126, 82)],
    "sabbia":        [(28, 20, 11), (116, 90, 54), (208, 182, 134)],
    "crema":         [(58, 56, 50), (178, 174, 162), (250, 248, 240)],
}


def usa_layout(nome):
    global LAYOUT
    LAYOUT = nome


def rampe_scena():
    """[(nome, primo indice, gradini)] del blocco della scena nella disposizione attiva."""
    if LAYOUT == "16":
        return [(n, SCENA + i * 16, 16) for i, n in enumerate(RAMPE_SCENA)]
    out, b = [], SCENA
    for n in RAMPE_SCENA[:6]:
        out.append((n, b, 12))
        b += 12
    out.append(("cemento", b, 8))
    b += 8
    for n in VERNICI:
        out.append((n, b, 8))
        b += 8
    return out


def tab():
    """Tabella 8×16: (rampa del disegno originale, gradino 0–15) → indice nella palette attiva.
    Nella disposizione «12» il metallo diventa la vernice grigio-blu."""
    info = {n: (b, k) for n, b, k in rampe_scena()}
    t = np.zeros((len(RAMPE_SCENA), 16), dtype=np.int64)
    for r, nome in enumerate(RAMPE_SCENA):
        b, k = info.get(nome, info.get("grigio-blu"))
        t[r] = b + np.rint(np.arange(16) * (k - 1) / 15).astype(np.int64)
    return t


def indice(nome, gradino16):
    b, k = {n: (b, k) for n, b, k in rampe_scena()}[nome]
    return b + int(round(gradino16 * (k - 1) / 15))


CIELI = {
    # dallo zenit all'orizzonte
    "giorno":     [(52, 92, 156), (96, 136, 190), (150, 178, 210), (196, 208, 222)],
    "crepuscolo": [(30, 32, 70), (84, 64, 104), (176, 100, 96), (244, 160, 92)],
    "notte":      [(3, 4, 10), (8, 10, 22), (16, 20, 36), (30, 34, 52)],
}

# Colore della foschia per ogni variante (dossier 10 §2.2)
NEBBIE = {"giorno": (188, 198, 210), "crepuscolo": (150, 108, 104), "notte": (20, 24, 38)}

EGA = [(0, 0, 0), (0, 0, 170), (0, 170, 0), (0, 170, 170), (170, 0, 0), (170, 0, 170), (170, 85, 0),
       (170, 170, 170), (85, 85, 85), (85, 85, 255), (85, 255, 85), (85, 255, 255), (255, 85, 85),
       (255, 85, 255), (255, 255, 85), (255, 255, 255)]


def costruisci(variante="giorno", cockpit_notte=False):
    """Restituisce la palette (256 terne RGB) per la variante di luce indicata."""
    p = [(0, 0, 0)] * 256
    p[0:16] = EGA
    # cockpit
    if not cockpit_notte:
        p[SUKHOI:SUKHOI + 8] = rampa(8, (20, 30, 34), (58, 82, 90), (96, 128, 136), (168, 194, 196))
        p[TURCHESE:TURCHESE + 8] = rampa(8, (14, 52, 50), (40, 120, 114), (64, 176, 168), (170, 230, 222))
        p[NERI:NERI + 8] = [(8, 9, 10), (20, 22, 24), (36, 38, 40), (58, 60, 62), (88, 90, 90),
                            (128, 128, 126), (180, 180, 172), (232, 230, 216)]
        p[BACHELITE:BACHELITE + 4] = [(30, 18, 12), (58, 36, 24), (92, 60, 40), (132, 94, 64)]
        p[ROSSI:ROSSI + 4] = [(60, 8, 8), (120, 16, 14), (180, 36, 28), (232, 92, 72)]
        p[HUD:HUD + 8] = rampa(8, (6, 18, 6), (40, 110, 24), (110, 210, 60), (200, 255, 130))
        p[AMBRA:AMBRA + 8] = rampa(8, (22, 10, 2), (90, 50, 6), (190, 130, 30), (255, 210, 100))
        spie = [[(60, 14, 12), (150, 30, 24), (255, 60, 40), (255, 170, 140)],
                [(58, 48, 10), (160, 130, 20), (255, 220, 40), (255, 245, 170)],
                [(10, 40, 14), (30, 120, 40), (80, 230, 90), (190, 255, 190)],
                [(46, 46, 46), (130, 130, 130), (235, 235, 230), (255, 255, 255)]]
    else:
        # notte: pannelli quasi neri blu-verdi, scritte fluorescenti verde-giallo pallido (dossier 10 §4.5)
        p[SUKHOI:SUKHOI + 8] = rampa(8, (2, 4, 5), (6, 10, 12), (10, 16, 18), (22, 32, 32))
        p[TURCHESE:TURCHESE + 8] = rampa(8, (2, 6, 6), (6, 14, 14), (10, 24, 22), (24, 44, 40))
        p[NERI:NERI + 8] = [(2, 2, 3), (4, 5, 6), (8, 9, 10), (12, 14, 14), (20, 24, 20),
                            (52, 72, 44), (120, 168, 96), (176, 222, 140)]
        p[BACHELITE:BACHELITE + 4] = [(4, 3, 2), (8, 6, 4), (14, 10, 8), (22, 16, 12)]
        p[ROSSI:ROSSI + 4] = [(10, 2, 2), (24, 4, 4), (44, 8, 8), (70, 20, 16)]
        p[HUD:HUD + 8] = rampa(8, (3, 9, 3), (20, 60, 12), (56, 120, 30), (110, 170, 70))
        p[AMBRA:AMBRA + 8] = rampa(8, (10, 5, 1), (46, 26, 4), (100, 68, 16), (150, 120, 56))
        spie = [[(14, 3, 3), (60, 12, 10), (150, 36, 24), (170, 80, 60)],
                [(14, 12, 3), (64, 52, 8), (150, 128, 24), (160, 140, 70)],
                [(3, 10, 4), (12, 48, 16), (40, 130, 50), (80, 150, 80)],
                [(10, 10, 10), (44, 44, 44), (120, 120, 116), (140, 140, 136)]]
    for i, s in enumerate(spie):
        p[SPIE + i * 4:SPIE + i * 4 + 4] = s
    # scena, nella disposizione attiva
    for nome, b, k in rampe_scena():
        p[b:b + k] = rampa(k, *(CHIAVI_SCENA.get(nome) or CHIAVI_VERNICI[nome]))
    # fuoco: bianco, giallo, arancio, rosso, poi fumo
    p[FUOCO:FUOCO + 16] = [(255, 255, 230), (255, 245, 170), (255, 225, 110), (255, 200, 60), (255, 170, 30),
                           (250, 135, 20), (230, 100, 15), (200, 70, 10), (165, 45, 10), (125, 30, 10),
                           (90, 24, 12), (64, 30, 24), (52, 48, 46), (76, 74, 72), (104, 102, 98),
                           (132, 130, 126)]
    p[CIELO:CIELO + 16] = rampa(16, *CIELI[variante])
    p[CARTA:CARTA + 8] = [(232, 226, 206), (186, 206, 160), (150, 186, 210), (190, 150, 110), (230, 170, 100),
                          (240, 220, 140), (96, 60, 140), (190, 40, 40)]
    p[RISERVATI:RISERVATI + 8] = [(255, 255, 255), (255, 220, 0), (255, 0, 255), (0, 255, 255), (255, 128, 0),
                                  (128, 128, 255), (0, 0, 0), (255, 255, 255)]
    return [tuple(int(v) for v in c) for c in p]


# --- schermate di carta (briefing, carte, debriefing): ridefiniscono il blocco della scena (dossier 10 §7.1) ---
FOGLIO, LEGNO, FOTO = 80, 96, 112                      # rampe da 16
MATITA_ROSSA, MATITA_BLU, GRAFITE, PENNA = 128, 132, 136, 140   # 4 gradini ciascuno, dal più scuro
T_BOSCO, T_BOSCO_BORDO, T_ACQUA, T_ACQUA_LINEA, T_CURVE, T_CURVE_FORTI, T_CITTA, T_STRADA = range(144, 152)
S_NERO, S_GRIGIO, S_FINTA, S_ROSSO, S_BLU = range(152, 157)
T_PRATO, T_PRATO_OMBRA, T_BOSCO_SCURO, T_CITTA_SCURA, T_INDUSTRIA, T_ROCCIA, T_ANNOTA = range(157, 164)
# le spille degli obiettivi (docs/17 §5.3): 44 voci, 164–207, che nessuna schermata a terra usava. Metalli da 8 gradini, smalti da 5, dal più scuro
SP_ORO, SP_ARGENTO, SP_BRONZO = 164, 172, 180
SP_ROSSO, SP_BLU, SP_VERDE, SP_NOTTE = 188, 193, 198, 203
CHIAVI_SPILLE = [
    (SP_ORO, 8, [(58, 32, 10), (140, 88, 22), (224, 168, 52), (255, 236, 160)]),
    (SP_ARGENTO, 8, [(38, 44, 58), (98, 110, 130), (172, 184, 200), (246, 250, 252)]),
    (SP_BRONZO, 8, [(46, 20, 14), (112, 56, 32), (190, 112, 66), (250, 204, 158)]),
    (SP_ROSSO, 5, [(70, 8, 16), (164, 22, 28), (236, 84, 62)]),
    (SP_BLU, 5, [(10, 26, 72), (28, 74, 156), (96, 162, 222)]),
    (SP_VERDE, 5, [(8, 44, 34), (24, 104, 70), (112, 186, 120)]),
    (SP_NOTTE, 5, [(18, 14, 44), (52, 42, 100), (122, 108, 176)]),
]


def costruisci_carta():
    p = costruisci("giorno")
    p[FOGLIO:FOGLIO + 16] = rampa(16, (120, 112, 94), (196, 188, 166), (246, 240, 222))
    p[LEGNO:LEGNO + 16] = rampa(16, (26, 14, 8), (78, 46, 26), (150, 100, 62))
    p[FOTO:FOTO + 16] = rampa(16, (14, 14, 14), (120, 120, 116), (236, 236, 230))
    p[MATITA_ROSSA:MATITA_ROSSA + 4] = [(150, 30, 30), (196, 46, 40), (220, 90, 80), (236, 150, 140)]
    p[MATITA_BLU:MATITA_BLU + 4] = [(30, 50, 140), (50, 80, 190), (100, 130, 210), (160, 180, 230)]
    p[GRAFITE:GRAFITE + 4] = [(70, 70, 74), (110, 110, 112), (150, 150, 150), (190, 190, 188)]
    p[PENNA:PENNA + 4] = [(52, 36, 100), (86, 56, 140), (130, 104, 176), (176, 160, 208)]
    p[T_BOSCO:T_BOSCO + 8] = [(196, 218, 170), (130, 168, 108), (164, 206, 228), (58, 112, 180), (202, 166, 128),
                              (146, 98, 58), (240, 200, 146), (238, 210, 112)]
    p[T_PRATO:T_PRATO + 7] = [(230, 234, 196), (212, 218, 178), (168, 198, 144), (186, 112, 66), (198, 186, 178), (208, 198, 182), (176, 24, 136)]
    p[S_NERO:S_NERO + 5] = [(30, 30, 30), (96, 96, 96), (40, 140, 60), (200, 40, 40), (40, 80, 180)]
    for base, n, chiavi in CHIAVI_SPILLE:
        p[base:base + n] = rampa(n, *chiavi)
    return [tuple(int(v) for v in c) for c in p]


# --- spazio percettivo ---
def _lab(rgb):
    c = np.asarray(rgb, dtype=float) / 255.0
    c = np.where(c > 0.04045, ((c + 0.055) / 1.055) ** 2.4, c / 12.92)
    m = np.array([[0.4124, 0.3576, 0.1805], [0.2126, 0.7152, 0.0722], [0.0193, 0.1192, 0.9505]])
    xyz = c @ m.T / np.array([0.9505, 1.0, 1.089])
    f = np.where(xyz > 216 / 24389, np.cbrt(xyz), (24389 / 27 * xyz + 16) / 116)
    return np.stack([116 * f[..., 1] - 16, 500 * (f[..., 0] - f[..., 1]), 200 * (f[..., 1] - f[..., 2])], -1)


def _vicino(target_rgb, candidati, palette):
    lab_p = _lab([palette[i] for i in candidati])
    d = ((lab_p - _lab(target_rgb)) ** 2).sum(-1)
    return candidati[int(np.argmin(d))]


LIVELLI_LUCE = 32
LIVELLO_NORMALE = 24   # fattore 1,0; i livelli sopra schiariscono fino a circa 1,3


def colormap_luce(palette):
    """luce[livello][indice]: la luce sposta l'indice solo dentro la sua rampa (dossier 10 §2.1)."""
    cm = np.tile(np.arange(256, dtype=np.uint8), (LIVELLI_LUCE, 1))
    for _, b, k in rampe_scena():
        rampa_idx = list(range(b, b + k))
        for liv in range(LIVELLI_LUCE):
            f = liv / LIVELLO_NORMALE
            for i in rampa_idx:
                target = np.clip(np.array(palette[i]) * f, 0, 255)
                cm[liv, i] = _vicino(target, rampa_idx, palette)
    return cm


LIVELLI_NEBBIA = 16


def colormap_nebbia(palette, colore):
    """nebbia[livello][indice]: verso il colore di nebbia, cercando in scena, fuoco e cielo."""
    cm = np.tile(np.arange(256, dtype=np.uint8), (LIVELLI_NEBBIA, 1))
    candidati = list(range(SCENA, CIELO + 16))
    for liv in range(1, LIVELLI_NEBBIA):
        t = liv / (LIVELLI_NEBBIA - 1)
        for i in range(SCENA, CIELO + 16):
            target = np.array(palette[i]) * (1 - t) + np.array(colore) * t
            cm[liv, i] = _vicino(target, candidati, palette)
    return cm


def salva_dati(cartella):
    """Esporta palette e colormap in formati semplici per il motore."""
    import os
    os.makedirs(cartella, exist_ok=True)
    for var in CIELI:
        pal = costruisci(var)
        with open(os.path.join(cartella, f"palette_{var}.pal"), "wb") as f:
            f.write(bytes(v for c in pal for v in c))
        colormap_nebbia(pal, NEBBIE[var]).tofile(os.path.join(cartella, f"nebbia_{var}.cmap"))
    pal_notte = costruisci("notte", cockpit_notte=True)
    with open(os.path.join(cartella, "palette_notte_cockpit.pal"), "wb") as f:
        f.write(bytes(v for c in pal_notte for v in c))
    colormap_luce(costruisci("giorno")).tofile(os.path.join(cartella, "luce.cmap"))
    # la palette del tavolo di briefing e debriefing (tavole 7 e 11): legno, foglio, foto, matite, tinte della carta
    with open(os.path.join(cartella, "palette_carta.pal"), "wb") as f:
        f.write(bytes(v for c in costruisci_carta() for v in c))
