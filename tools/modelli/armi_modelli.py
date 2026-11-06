"""Il primo lotto delle armi del catalogo (dossier 21 §5): bombe a caduta libera e cassette, più il serbatoio di baia.

Lunghezza e diametro vengono dal dossier 21. Le forme sono proporzioni STIMA [B]: non ho disegni quotati, e la famiglia M-54 e
M-62 si riconosce dal profilo, non da misure di ogni parte. Sono raffigurazioni: nessuna di queste armi diventa usabile perché
ha un modello. FAB-100 e FAB-1500 M-54 aspettano le misure. L'asse è a z = 0, come la KAB-500L.
"""
import math

from forme import Modello

MATERIALI = {"bomba": ["verde", 10], "cassetta": ["grigio chiaro", 7], "ogiva": ["grigio scuro", 3], "serbatoio": ["grigio chiaro", 9],
             "attacco": ["grigio scuro", 2]}
F_MISURE = "dossier 21 §5.1 e §5.6: lunghezza e diametro [M]"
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


def rbk(nome, L, d, altre=(), passo=0.25):
    """Le cassette: un cilindro lungo a muso tondo, coda rastremata, e alette corte."""
    m = _crea(nome, altre, L, d, [(0.0, 0.0), (0.02, 0.45), (0.07, 0.82), (0.14, 1.0), (0.8, 1.0), (1.0, 0.66)], "cassetta", passo=passo)
    r = d / 2
    _alette(m, -L / 2 + 0.2 * L, -L / 2 + 0.01, 0.1 * d, r * 0.62, r * 1.22, 0.012, "cassetta")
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
}


def ingombro(m):
    """Lunghezza, larghezza e altezza del modello, in metri."""
    v = m.dati()["vertici"]
    return tuple(max(p[k] for p in v) - min(p[k] for p in v) for k in range(3))


for _nome, _f in MODELLI.items():
    _d = ingombro(_f())
    if any(_d[k] > BAIA[k] for k in range(3)):
        raise ValueError(f"{_nome} non sta in una baia: {_d}")
