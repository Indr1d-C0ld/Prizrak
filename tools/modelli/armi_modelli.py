"""Le armi del lotto del catalogo (dossier 21 §10.1), più il serbatoio di baia: bombe, cassette, bombe guidate e missili.

Lunghezza e diametro vengono dal dossier 21. Le forme sono proporzioni STIMA [B]: non ho disegni quotati, e la famiglia M-54 e
M-62 si riconosce dal profilo, non da misure di ogni parte. Sono raffigurazioni: nessuna di queste armi diventa usabile perché
ha un modello. Mancano FOTAB-250 e AGITAB-500-300, di cui non ho le misure. L'asse è a z = 0, come la KAB-500L.
"""
import math

from forme import Modello

MATERIALI = {"bomba": ["verde", 10], "cassetta": ["grigio chiaro", 7], "ogiva": ["grigio scuro", 3], "serbatoio": ["grigio chiaro", 9],
             "attacco": ["grigio scuro", 2],
             "finestra": ["grigio-blu", 1], "missile": ["grigio chiaro", 11], "cannone": ["grigio scuro", 4]}
F_MISURE = "dossier 21 §5.1 e §5.6: lunghezza e diametro [M]"
F_MISURE_ARMI = "dossier 03 §2 e §4, dossier 21 §2 e §3: lunghezza, diametro e apertura [M]"
F_RAFFRONTO = "misure: dossier 21 §5.1 e §5.2. FAB-100 da due fonti [M]; FAB-1500 in conflitto [B]; le frenate da una tabella di Wikipedia che ha colonne sfalsate altrove [B]"
F_FORMA = "forma: profilo della famiglia, impennaggi e attacchi in proporzione: STIMA [B]; vernice STIMA [B]"

# Le baie principali: un modello che non ci sta non si costruisce (dossier 03 §8.2)
BAIA = (5.0, 1.6, 0.95)


def _alette(m, x_le, x_te, corda_punta, r0, r1, spessore, mat, fase=45.0):
    """Quattro alette a X: bordo d'attacco a x_le, d'uscita a x_te, dalla radice r0 alla punta r1."""
    for k in range(4):
        a = math.radians(fase + 90 * k)
        cy, cz = math.cos(a), math.sin(a)
        ty, tz = -cz * spessore / 2, cy * spessore / 2
        punti = []
        for x, r in ((x_le, r0), (x_te, r0), (x_te + corda_punta * 0.2, r1), (x_te + corda_punta * 1.2, r1)):
            punti += [(x, r * cy + ty, r * cz + tz), (x, r * cy - ty, r * cz - tz)]
        m.solido(punti, mat)


def _anello_coda(m, x0, x1, r, spessore, mat, fase=45.0):
    """Lo stabilizzatore a scatola: quattro lastre che legano le punte delle alette."""
    punti = [(r * math.cos(math.radians(fase + 90 * k)), r * math.sin(math.radians(fase + 90 * k))) for k in range(4)]
    for k in range(4):
        (ya, za), (yb, zb) = punti[k], punti[(k + 1) % 4]
        nx, nz = (ya + yb) / 2, (za + zb) / 2
        q = math.hypot(nx, nz)
        dy, dz = nx / q * spessore, nz / q * spessore
        m.solido([(x, y, z) for x in (x0, x1) for y, z in ((ya, za), (yb, zb), (ya + dy, za + dz), (yb + dy, zb + dz))], mat)


def _attacchi(m, passo, r):
    # i due golfari sopra, a 250 o 500 mm secondo il calibro
    for x in (-passo / 2, passo / 2):
        m.scatola(x - 0.03, x + 0.03, -0.02, 0.02, r - 0.01, r + 0.035, "attacco")


def _profilo(L, r, passi):
    # dal muso alla coda: (frazione di lunghezza, frazione di raggio); il muso è a +L/2
    return [(L / 2 - f * L, q * r) for f, q in passi]


def _crea(nome, fonti, L, d, profilo, mat, muso=None, passo=0.25, n=10):
    m = Modello(nome, "arma", [F_MISURE, *fonti, F_FORMA], MATERIALI)
    r = d / 2
    m.fuso(_profilo(L, r, profilo), ((0, 0, 0), (1, 0, 0)), lambda nn, c: (muso if muso and c[0] > L / 2 - L * 0.12 else mat), n=n)
    _attacchi(m, passo, r)
    return m


def m62(nome, L, d, altre=(), passo=0.25):
    """Il profilo a bassa resistenza delle M-62: muso ad ogiva lunga, corpo snello, coda rastremata, quattro alette a freccia."""
    m = _crea(nome, altre, L, d, [(0.0, 0.0), (0.03, 0.24), (0.12, 0.62), (0.25, 0.92), (0.33, 1.0), (0.62, 1.0), (0.82, 0.78), (1.0, 0.45)], "bomba", passo=passo)
    r = d / 2
    _alette(m, -L / 2 + 0.32 * L * 0.5, -L / 2 + 0.01, 0.14 * d, r * 0.4, r * 1.28, 0.012, "bomba")
    return m


def m54(nome, L, d, altre=(), passo=0.25):
    """Il profilo tozzo delle M-54: muso corto e tondo, coda conica, stabilizzatore a scatola."""
    m = _crea(nome, altre, L, d, [(0.0, 0.0), (0.012, 0.3), (0.06, 0.7), (0.14, 0.95), (0.2, 1.0), (0.58, 1.0), (0.78, 0.7), (0.92, 0.3)], "bomba", passo=passo)
    r = d / 2
    _alette(m, -L / 2 + 0.3 * L * 0.6, -L / 2, 0.04 * d, r * 0.3, r * 1.15, 0.01, "bomba")
    _anello_coda(m, -L / 2, -L / 2 + 0.2 * L * 0.55, r * 1.15, 0.012, "bomba")
    return m


def ts(nome, L, d, altre=(), passo=0.25):
    """Le bombe a pareti spesse: corte, muso a punta massiccio, poche alette basse. Si vedono per il muso grigio."""
    m = _crea(nome, altre, L, d, [(0.0, 0.0), (0.04, 0.3), (0.18, 0.78), (0.32, 1.0), (0.78, 1.0), (1.0, 0.72)], "bomba", muso="ogiva", passo=passo)
    r = d / 2
    _alette(m, -L / 2 + 0.2 * L, -L / 2 + 0.01, 0.08 * d, r * 0.68, r * 1.25, 0.012, "bomba")
    return m


def rbk(nome, L, d, altre=(), passo=0.25, punta_aletta=1.22):
    """Le cassette: un cilindro lungo a muso tondo, coda rastremata, e alette corte."""
    m = _crea(nome, altre, L, d, [(0.0, 0.0), (0.02, 0.45), (0.07, 0.82), (0.14, 1.0), (0.8, 1.0), (1.0, 0.66)], "cassetta", passo=passo)
    r = d / 2
    _alette(m, -L / 2 + 0.2 * L, -L / 2 + 0.01, 0.1 * d, r * 0.62, r * punta_aletta, 0.012, "cassetta")
    return m


def serbatoio_baia():
    """Il serbatoio di baia, finzione di progetto: 1835 l in 3,6 × 1,0 × 0,66 m a spigoli smussati, attaccato come una bomba."""
    m = Modello("Serbatoio di baia", "arma", [
        "scelta dell'utente del 6/11/2026: 1450 kg di carburante, 1600 kg col guscio, al massimo uno per baia: STIMA di progetto. Dossier 21 §10.2",
        "volume: 1835 l a 0,79 kg/l. Forma STIMA [B]: finzione di progetto, nessun aereo sovietico tattico l'aveva così",
        "precedente: serbatoi amovibili nella baia bombe del Tu-16 (FAS) [M]",
    ], MATERIALI)
    L, a, h, s = 3.6, 0.5, 0.33, 0.12
    punti = []
    for x, k in ((L / 2, 0.55), (L / 2 - 0.5, 1.0), (-L / 2 + 0.5, 1.0), (-L / 2, 0.55)):
        for y, z in ((a - s, h), (a, h - s), (a, -h + s), (a - s, -h)):
            punti += [(x, y * k, z * k), (x, -y * k, z * k)]
    m.solido(punti, "serbatoio")
    _attacchi(m, 0.5, h)
    return m


def frenata(nome, L, d, altre=(), passo=0.25, mat="bomba"):
    """Le bombe frenate per bassa quota: corpo tondo, e dietro il contenitore del paracadute, con alette corte. Il paracadute aperto non c'è."""
    m = _crea(nome, altre, L, d, [(0.0, 0.0), (0.02, 0.42), (0.08, 0.84), (0.16, 1.0), (0.66, 1.0), (0.74, 0.74), (1.0, 0.70)], mat, passo=passo)
    r = d / 2
    _alette(m, -L / 2 + 0.22 * L, -L / 2 + 0.01, 0.1 * d, r * 0.6, r * 1.08, 0.012, mat)
    return m


def betab(nome, L, d, razzo=False, altre=()):
    """Le antipista: lunghe e strette, muso massiccio a punta. Con razzo: coda cilindrica con motore e paracadute."""
    prof = [(0.0, 0.0), (0.05, 0.42), (0.14, 0.82), (0.24, 1.0), (0.8, 1.0), (1.0, 0.74)] if not razzo else [(0.0, 0.0), (0.04, 0.42), (0.12, 0.84), (0.2, 1.0), (0.95, 1.0), (1.0, 0.82)]
    m = _crea(nome, altre, L, d, prof, "bomba", muso="ogiva", passo=0.5)
    r = d / 2
    _alette(m, -L / 2 + 0.14 * L, -L / 2 + 0.01, 0.08 * d, r * 0.7, r * 1.3, 0.012, "bomba")
    return m


def serbatoio_fuoco(nome, L, d, altre=()):
    """I serbatoi incendiari ZB-500: un fuso a lamiera sottile, senza impennaggi e senza carica (dossier 21 §5.4)."""
    return _crea(nome, altre, L, d, [(0.0, 0.0), (0.03, 0.42), (0.12, 0.82), (0.28, 1.0), (0.66, 1.0), (0.86, 0.72), (1.0, 0.2)], "cassetta", passo=0.5)


def odab(nome, L, d, altre=()):
    """La combustibile-aria: un cilindro corto e largo per il suo diametro, muso piatto con la sonda, stabilizzatore corto."""
    m = _crea(nome, altre, L, d, [(0.0, 0.08), (0.03, 0.08), (0.04, 0.72), (0.09, 1.0), (0.78, 1.0), (1.0, 0.7)], "bomba", passo=0.5)
    r = d / 2
    _alette(m, -L / 2 + 0.18 * L, -L / 2 + 0.01, 0.06 * d, r * 0.68, r * 1.02, 0.012, "bomba")
    return m


def guidata(nome, L, d, apertura, testa, altre=(), altezza=None):
    """Le bombe guidate: testa col cercatore, corpo, quattro alette dietro la testa e quattro impennaggi. Testa «laser» a collare, «tv» a cupola larga."""
    r = d / 2
    m = Modello(nome, "arma", [F_MISURE_ARMI, *altre, F_FORMA], MATERIALI)
    rt = r * (0.62 if testa == "laser" else 0.82)
    m.cilindro((L / 2, 0, 0), (L / 2 - 0.12 * L, 0, 0), rt * 0.85, rt, lambda n, c: "finestra" if n[0] > 0.9 else "bomba", n=8)
    m.fuso(_profilo(L, r, [(0.1, 0.72), (0.2, 1.0), (0.82, 1.0), (1.0, 0.66)]), ((0, 0, 0), (1, 0, 0)), "bomba", n=10)
    _alette(m, L / 2 - 0.14 * L, L / 2 - 0.22 * L, 0.03 * L, r * 0.5, r * 1.35, 0.016, "bomba")
    _alette(m, -L / 2 + 0.2 * L, -L / 2 + 0.01, 0.09 * L, r * 0.6, apertura / 2, 0.016, "bomba")
    _attacchi(m, 0.5, r)
    return m


def missile(nome, L, d, ala, timone=None, testa="ogiva", altre=(), fase=45.0):
    """I missili: corpo cilindrico, ali e timoni a X. ala e timone: (apertura, inizio e fine dalla punta in frazioni di L, corda alla punta). Testa «ogiva», «vetro» o «radome»."""
    r = d / 2
    m = Modello(nome, "arma", [F_MISURE_ARMI, *altre, F_FORMA], MATERIALI)
    prof = {"ogiva": [(0.0, 0.0), (0.03, 0.42), (0.08, 0.82), (0.14, 1.0)],
            "vetro": [(0.0, 0.42), (0.008, 0.72), (0.03, 0.96), (0.05, 1.0)],
            "radome": [(0.0, 0.0), (0.05, 0.5), (0.11, 0.86), (0.17, 1.0)]}[testa] + [(0.97, 1.0), (1.0, 0.82)]
    lim = L / 2 - L * (0.04 if testa == "vetro" else 0.1)
    m.fuso(_profilo(L, r, prof), ((0, 0, 0), (1, 0, 0)), lambda nn, c: ("finestra" if testa == "vetro" and c[0] > lim else "ogiva" if testa == "radome" and c[0] > lim else "missile"), n=8)
    for sup in (ala, timone):
        if sup:
            ap, f0, f1, cp = sup
            _alette(m, L / 2 - f0 * L, L / 2 - f1 * L, cp * L, r * 0.72, ap / 2, 0.012, "missile", fase)
    _attacchi(m, 0.25, r)
    return m


def gsh301():
    """Il cannone: la culatta, la canna da 1,5 m col manicotto dell'acqua per il raffreddamento, e l'attacco del nastro. Dettagli: STIMA."""
    m = Modello("GSh-301", "arma", [
        "dimensioni: 1978 × 156 × 185 mm, canna 1500 mm, 46 kg: Wikipedia, GSh-30-1 [M]; un'altra fonte dà 1973 mm",
        "raffreddamento a evaporazione, col serbatoio d'acqua attorno alla canna: dossier 21 §1.1 [M]",
        "forma: culatta squadrata, manicotto e attacco del nastro in proporzione: STIMA [B]",
    ], MATERIALI)
    L, canna = 1.978, 1.50
    xc = L / 2 - canna          # dove la canna esce dalla culatta
    m.scatola(-L / 2, xc, -0.078, 0.078, -0.0925, 0.0925, "cannone", div=(2, 1, 1))
    m.cilindro((xc, 0, 0), (xc + 0.62, 0, 0), 0.05, 0.05, "attacco", n=8)
    m.cilindro((xc + 0.62, 0, 0), (L / 2 - 0.02, 0, 0), 0.026, 0.024, "cannone", n=8)
    m.cilindro((L / 2 - 0.02, 0, 0), (L / 2, 0, 0), 0.028, 0.02, "attacco", n=8)
    m.scatola(-0.72, -0.56, -0.078 - 0.04, -0.078, -0.05, 0.05, "attacco")   # l'attacco del nastro, a sinistra
    return m


def bkf():
    """Un blocco BKF: nel KMGU-2 stanno in 8, due file da 4; qui la cassetta chiusa, con gli attacchi sopra. Finzione di progetto: dispensatore in baia."""
    m = Modello("Blocco BKF", "arma", [
        "KMGU-2: 3700 × 460 × 545 mm, 8 blocchi, 525 kg carico, 170 kg vuoto (Aviaportal 2004) [M]; un'altra fonte dà 3700 × 480 × 485 mm",
        "misure del blocco non trovate: 0,70 × 0,21 × 0,24 m ricavate dal contenitore, circa 44 kg: STIMA [B]",
        "contiene 12 AO-2,5RT o 12 PTM-1: dossier 21 §5.6 [M]",
    ], MATERIALI)
    a, b, c, s = 0.35, 0.105, 0.12, 0.02
    punti = [(x, y * q, z * q) for x, q in ((a, 0.9), (a - s, 1.0), (-a + s, 1.0), (-a, 0.9)) for y in (-b, b) for z in (-c, c)]
    m.solido(punti, "cassetta")
    _attacchi(m, 0.25, c)
    return m


MODELLI = {
    "ofab100_120": lambda: m54("OFAB-100-120", 1.30, 0.273, ["dossier 21 §5.1: 133 kg, 42 kg di esplosivo [M]"]),
    "fab250_m54": lambda: m54("FAB-250 M-54", 1.795, 0.325, ["dossier 21 §5.1: 268 kg, 97 kg di esplosivo [M]"]),
    "fab250_m62": lambda: m62("FAB-250 M-62", 1.924, 0.30, ["dossier 21 §5.1: 227 kg, 100 kg di esplosivo [M]"]),
    "ofab250_270": lambda: m54("OFAB-250-270", 1.456, 0.325, ["dossier 21 §5.1: 266 kg, 94–97 kg di esplosivo [M]"]),
    "fab250ts": lambda: ts("FAB-250TS", 1.50, 0.30, ["dossier 21 §5.1: 260 kg, 61,4 kg di esplosivo [M]"]),
    "fab500_m54": lambda: m54("FAB-500 M-54", 1.79, 0.45, ["dossier 21 §5.1: 528 kg, 201 kg di esplosivo [M]"], passo=0.5),
    "fab500_m62": lambda: m62("FAB-500 M-62", 2.425, 0.40, ["dossier 21 §5.1: 500 kg [M]; la FAB-500T ha le stesse misure esterne e usa questo modello"], passo=0.5),
    "fab500ts": lambda: ts("FAB-500TS", 1.50, 0.40, ["dossier 21 §5.1: 509 kg, 102,1 kg di esplosivo [M]"], passo=0.5),
    "rbk250": lambda: rbk("RBK-250", 1.492, 0.325, ["dossier 21 §5.6: misure della RBK-250 ZAB-2,5M [M]; per le altre RBK-250 le misure mancano e il guscio è una STIMA"]),
    "rbk500": lambda: rbk("RBK-500", 2.50, 0.45, ["dossier 21 §5.6: misure della RBK-500 AO-2,5RT(M) [M]; per ShOAB-0,5 e ZAB-2,5SM mancano e il guscio è una STIMA"], passo=0.5),
    "rbk500_corta": lambda: rbk("RBK-500 PTAB-1M", 1.954, 0.45, ["dossier 21 §5.6: 427 kg, 268 PTAB-1M [M]"], passo=0.5),
    "serbatoio_baia": serbatoio_baia,
    "fab100": lambda: m54("FAB-100", 0.964, 0.267, [F_RAFFRONTO, "dossier 21 §5.1: circa 100 kg [M]"]),
    "fab1500_m54": lambda: m54("FAB-1500 M-54", 2.765, 0.63, [F_RAFFRONTO, "dossier 21 §5.1: 1550 kg, 675,6 kg di esplosivo [M]"], passo=0.5),
    "fab500sh": lambda: frenata("FAB-500ShN", 2.19, 0.45, [F_RAFFRONTO, "dossier 21 §5.2: 513 kg [M]; FAB-500Sh e ShL senza misure proprie usano questo guscio: STIMA"], passo=0.5),
    "ofab250sh": lambda: frenata("OFAB-250ShN", 1.966, 0.325, [F_RAFFRONTO, "dossier 21 §5.2: 275 kg [M]; la ShL senza misure proprie usa questo guscio: STIMA"]),
    "betab500": lambda: betab("BetAB-500", 2.20, 0.35, altre=["dossier 03 §3.4: 350 × 2200 mm [A]"]),
    "betab500shp": lambda: betab("BetAB-500ShP", 2.509, 0.325, razzo=True, altre=["dossier 03 §3.4: 325 × 2500–2509 mm [A]; coda con paracadute e razzo"]),
    "zab500sh": lambda: frenata("ZAB-500Sh", 1.954, 0.45, ["dossier 21 §5.4: 1500 o 1954 × 450 mm [M]: si usa la più lunga"], passo=0.5, mat="cassetta"),
    "zab500v": lambda: m62("ZAB-500V", 2.49, 0.40, ["dossier 21 §5.4: 378 kg [M]"], passo=0.5),
    "fzab500": lambda: m54("FZAB-500", 1.54, 0.45, ["dossier 21 §5.4: 478 kg [M]"], passo=0.5),
    "zb500": lambda: serbatoio_fuoco("ZB-500", 2.503, 0.50, ["dossier 21 §5.4: lungo 2503 mm per Sh e ShM, 2500 per GD [M]; il diametro manca: 0,5 m è una STIMA [B]"]),
    "odab500p": lambda: odab("ODAB-500P", 2.28, 0.50, ["dossier 03 §3.6: 2,28 m × 500 mm [M]"]),
    "kab500kr": lambda: guidata("KAB-500Kr", 3.05, 0.40, 0.75, "tv", ["dossier 03 §2.8: apertura non trovata, si usa quella della KAB-500L: STIMA"]),
    "kab1500l": lambda: guidata("KAB-1500L", 4.60, 0.58, 1.30, "laser", ["dossier 03 §2.9: 4600 × 580 × 1300 mm [M]"]),
    "kab1500tk": lambda: guidata("KAB-1500TK", 4.50, 0.58, 1.30, "tv", ["dossier 03 §2.9: 4500 × 580 × 1300 mm [M]"]),
    "kh25ml": lambda: missile("Kh-25ML", 3.75, 0.275, (0.82, 0.62, 0.86, 0.1), (0.5, 0.06, 0.14, 0.03), "vetro", ["dossier 03 §2.1 [A]"]),
    "kh25mr": lambda: missile("Kh-25MR", 3.83, 0.275, (0.82, 0.62, 0.86, 0.1), (0.5, 0.06, 0.14, 0.03), "ogiva", ["dossier 21 §3 [M]; radiocomando: apertura come la ML, STIMA"]),
    "kh25mp": lambda: missile("Kh-25MP", 4.29, 0.276, (0.82, 0.64, 0.87, 0.09), (0.5, 0.08, 0.15, 0.03), "radome", ["dossier 03 §2.2: 4294 mm con PRGS-2VP [A]"]),
    "kh27ps": lambda: missile("Kh-27PS", 4.36, 0.28, (0.82, 0.64, 0.87, 0.09), (0.5, 0.08, 0.15, 0.03), "radome", ["dossier 21 §3 [M]; diametro e apertura come la Kh-25MP: STIMA"]),
    "kh23m": lambda: missile("Kh-23M", 3.59, 0.275, (0.785, 0.64, 0.92, 0.1), (0.5, 0.05, 0.15, 0.03), "ogiva", ["dossier 21 §3 [M]; diametro e apertura: STIMA [B]"]),
    "kh29l": lambda: missile("Kh-29L", 3.90, 0.38, (1.10, 0.68, 0.92, 0.09), (0.75, 0.08, 0.2, 0.04), "vetro", ["dossier 03 §2.4: 3875–3900 / 380 / 1100 mm, timoni 750 [A]"]),
    "kh29t": lambda: missile("Kh-29T", 3.875, 0.38, (1.10, 0.68, 0.92, 0.09), (0.75, 0.1, 0.22, 0.04), "vetro", ["dossier 03 §2.4: 3875 / 380 / 1100 mm [A]; testa TV"]),
    "kh58": lambda: missile("Kh-58", 4.80, 0.38, (1.17, 0.5, 0.82, 0.1), (0.9, 0.86, 0.99, 0.04), "radome", ["dossier 03 §2.5: 4,8 m / 380 mm / 1,17 m [A]; timoni: STIMA"]),
    "r60m": lambda: missile("R-60M", 2.138, 0.12, (0.39, 0.8, 0.99, 0.06), (0.2, 0.09, 0.13, 0.02), "vetro", ["dossier 03 §4.1: 2138 / 120 / 390 mm [A]"]),
    "r73": lambda: missile("R-73", 2.90, 0.17, (0.51, 0.82, 0.99, 0.06), (0.38, 0.1, 0.17, 0.03), "vetro", ["dossier 03 §4.2: 2,9 m / 165–170 mm / 510 mm, timoni 380 [A]"]),
    "r13m": lambda: missile("R-13M", 2.84, 0.127, (0.53, 0.82, 0.99, 0.06), (0.3, 0.1, 0.16, 0.03), "vetro", ["dossier 21 §2 [M]; diametro: STIMA [B]"]),
    "r27r": lambda: missile("R-27R", 4.08, 0.23, (0.77, 0.26, 0.42, 0.06), (0.972, 0.86, 0.99, 0.05), "radome", ["dossier 03 §4.3: 4,08 m, 230 mm, ali 770, timoni 972 [M]"]),
    "r27t": lambda: missile("R-27T", 3.80, 0.23, (0.77, 0.26, 0.42, 0.06), (0.972, 0.86, 0.99, 0.05), "vetro", ["dossier 03 §4.3: 3,80 m, 230 mm, ali 770, timoni 972 [M]"]),
    "r24r": lambda: missile("R-24R", 4.49, 0.223, (1.0, 0.55, 0.8, 0.07), (0.65, 0.88, 0.99, 0.04), "radome", ["dossier 21 §2: 4,49 × 1,0 m [M]; diametro e timoni: STIMA"]),
    "gsh301": gsh301,
    "bkf": bkf,
    "zab250_200": lambda: m54("ZAB-250-200", 1.50, 0.325, ["325 × 1500 mm, 202 kg, 60 kg di miscela: Wikipedia in russo e in tedesco, che concordano [M]"]),
    "sab250_200": lambda: rbk("SAB-250-200", 1.50, 0.325, ["325 × 1492–1500 mm, alette 406–410 mm, 201 kg: armedconflicts.com, che cita Let-24-5 del 1968 [M]"], punta_aletta=1.26),
    "fotab100_80": lambda: rbk("FOTAB-100-80", 1.052, 0.28, ["1052 × 280 mm, alette 310 mm, 80 kg: armedconflicts.com e Wikipedia in polacco [M]"], punta_aletta=1.107),
    "r24t": lambda: missile("R-24T", 4.19, 0.223, (1.0, 0.55, 0.8, 0.07), (0.65, 0.88, 0.99, 0.04), "vetro", ["dossier 21 §2: 4,19 × 1,0 m [M]; diametro e timoni: STIMA"]),
}
LATERALI = {"r60m", "r73", "r13m"}   # stanno anche in una baia laterale
LATERALE = (3.1, 0.6, 0.6)


def ingombro(m):
    """Lunghezza, larghezza e altezza del modello, in metri."""
    v = m.dati()["vertici"]
    return tuple(max(p[k] for p in v) - min(p[k] for p in v) for k in range(3))


for _nome, _f in MODELLI.items():
    _d = ingombro(_f())
    if any(_d[k] > BAIA[k] for k in range(3)):
        raise ValueError(f"{_nome} non sta in una baia: {_d}")
    if _nome in LATERALI and any(_d[k] > LATERALE[k] for k in range(3)):
        raise ValueError(f"{_nome} non sta in una baia laterale: {_d}")
