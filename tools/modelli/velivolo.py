"""Il Prizrak T-6S per la vista esterna del motore, e le due armi che si vedono volare: KAB-500L e MIM-23B.

Il Prizrak è quello delle tavole (tools/stile/prizrak_modello.py, vernici in tavola_prizrak.py), rifatto a solidi
chiusi come vuole data/modelli/FORMATO.md: stesse sezioni della fusoliera, stessa ala a diamante, stesse prese, derive,
ugelli e tettuccio. Cambia solo quello che un solido chiuso richiede:
- le facce storte delle tavole (quadrilateri non piani) si spezzano in due triangoli;
- radice dell'ala (da y = 1,70 a 1,0) e piede delle derive (0,5 m più in basso) si prolungano dentro la fusoliera,
  sugli stessi piani: nelle tavole lasciavano una fessura;
- le baie principali (2 × 5,0 × 1,6 m, dossier 03 §8.2; le tavole hanno ancora 1,25 m) non entrano nel ventre piatto, largo 1,6–1,8 m: stanno in
  una carenatura piatta sotto la fusoliera, 4 cm più bassa del ventre, col fondo scuro del vano;
- le stelle rosse sono lastrine spesse 8 cm a cavallo della deriva (spessa 6 cm), visibili dai due lati.

Parti mobili, tutte comandate dal motore (giri_min = 0), angolo 0 = chiuso o rientrato, nell'ordine del file:
porte delle baie (4, a 90° aperte), torretta (a 90° fuori), elevoni (angolo positivo = bordo d'uscita in basso),
timoni (angolo positivo = bordo d'uscita a destra, cioè muso a destra). Le parti sono disgiunte, mai annidate.

Assi in metri: x avanti, y a destra, z in alto; all'esportazione forme.Modello porta l'origine al suolo al centro
dell'ingombro (in posa di riposo).
"""
import math
import os
import sys

import numpy as np

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(QUI, "..", "stile"))

import catalogo  # noqa: E402
import prizrak_modello as PM  # noqa: E402
import tavola_prizrak as TP  # noqa: E402
from forme import Modello, normale  # noqa: E402

T30 = math.tan(math.radians(30))

# le vernici delle tavole; i tre colori fissi (prese e scarichi neri, stella rossa) come indici della palette
MATERIALI_PRIZRAK = {k: (("fisso", TP.FISSI[k]) if v is None else v) for k, v in TP.MATERIALI.items()}
# il carrello (nodo 56): chiaro come le gambe vere, lo stelo lucido, il copertone quasi nero
MATERIALI_PRIZRAK.update({"sezione": ("grigio scuro", 11), "gamba": ("grigio chiaro", 9), "cromo": ("grigio chiaro", 14), "gomma": ("grigio scuro", 1), "cerchio": ("grigio chiaro", 6)})


def _unita(v):
    v = np.asarray(v, float)
    return v / np.linalg.norm(v)


def ruota(p, perno, asse, gradi):
    """Rotazione di Rodrigues di punti (k, 3) attorno a un asse per il perno, come nel motore."""
    a, o = _unita(asse), np.asarray(perno, float)
    v = np.atleast_2d(np.asarray(p, float)) - o
    c, s = math.cos(math.radians(gradi)), math.sin(math.radians(gradi))
    return o + v * c + np.cross(a, v) * s + np.outer(v @ a, a) * (1 - c)


def poligono(m, punti, mat, fuori):
    """Faccia orientata verso `fuori`; se non è piana entro 1 mm si spezza in triangoli a ventaglio.
    `mat` è un nome o una funzione (normale, baricentro) → nome, valutata sulla faccia già orientata."""
    p = np.asarray(punti, float)
    n = normale(p)
    piana = len(p) == 3 or np.abs((p - p.mean(0)) @ (n / np.linalg.norm(n))).max() <= 0.001
    pezzi = [p] if piana else [p[[0, k, k + 1]] for k in range(1, len(p) - 1)]
    for q in pezzi:
        if normale(q) @ np.asarray(fuori, float) < 0:
            q = q[::-1]
        m.faccia(q, mat(_unita(normale(q)), q.mean(0)) if callable(mat) else mat)


def loft(m, anelli, mat):
    """Solido chiuso da una fila di anelli convessi (k, 3) con lo stesso numero di punti; un anello di un punto solo è
    una punta. Le testate si chiudono con un poligono. Ogni faccia guarda dal centro del proprio anello verso fuori."""
    anelli = [np.atleast_2d(np.asarray(a, float)) for a in anelli]
    for A, B in zip(anelli, anelli[1:]):
        cA, cB = A.mean(0), B.mean(0)
        if len(A) == 1 or len(B) == 1:
            R, cR, apice = (B, cB, A[0]) if len(A) == 1 else (A, cA, B[0])
            for k in range(len(R)):
                p, q = R[k], R[(k + 1) % len(R)]
                poligono(m, [apice, p, q], mat, (p + q) / 2 - cR)
            continue
        for k in range(len(A)):
            k1 = (k + 1) % len(A)
            fuori = (A[k] + A[k1]) / 2 - cA + (B[k] + B[k1]) / 2 - cB
            poligono(m, [A[k], A[k1], B[k1], B[k]], mat, fuori)
    for testa, vicino in ((anelli[0], anelli[1]), (anelli[-1], anelli[-2])):
        if len(testa) > 2:
            poligono(m, testa, mat, testa.mean(0) - vicino.mean(0))


def lastra(m, punti, normale_piano, spessore, mat):
    """Poligono convesso piano reso solido: spessore a cavallo del piano."""
    p = np.asarray(punti, float)
    d = _unita(normale_piano) * spessore / 2
    m.solido(np.concatenate([p - d, p + d]), mat)


def stella(m, centro, e1, e2, n, spessore, mat):
    """Stella a cinque punte come lastrina: pentagono centrale e cinque punte, chiusa dai lati."""
    pts = [centro + (0.42 if k % 2 == 0 else 0.17) * (math.cos(a) * e1 + math.sin(a) * e2)
           for k, a in ((k, math.radians(90 + k * 36)) for k in range(10))]
    d = _unita(n) * spessore / 2
    pezzi = [[pts[k] for k in range(1, 10, 2)]] + [[pts[k - 1], pts[k], pts[(k + 1) % 10]] for k in range(0, 10, 2)]
    for pz in pezzi:
        poligono(m, [p + d for p in pz], mat, d)
        poligono(m, [p - d for p in pz], mat, -d)
    for k in range(10):
        a, b = pts[k], pts[(k + 1) % 10]
        poligono(m, [a - d, b - d, b + d, a + d], mat, np.cross(b - a, np.cross(e1, e2)))


# --- ala delle tavole: bordo d'attacco a 48°, bordo d'uscita a freccia inversa (30°), profilo a diamante ---
YR, YT = 1.70, 7.0
LE_R = 1.5
LE_T = LE_R - (YT - YR) * PM.T48
TE_T = LE_T - 1.2
Z_ALA = -0.1


def _ala_punto(y, f, dorso):
    """Punto della superficie dell'ala alla semiapertura y (> 0) e alla frazione di corda f (0 = uscita, 1 = attacco).
    Spessori lineari tra radice e punta come nelle tavole: dorso +0,24 → +0,05 m, ventre −0,30 → −0,08 m."""
    t = (y - YR) / (YT - YR)
    le = LE_R - (y - YR) * PM.T48
    te = TE_T - (YT - y) * T30
    h = (0.24 + (0.05 - 0.24) * t) if dorso else (-0.30 + (-0.08 + 0.30) * t)
    return np.array([te + f * (le - te), y, Z_ALA + h * (1 - abs(2 * f - 1))])


def _ala_anello(y, f0, f1, lato):
    """Sezione di un tratto d'ala tra le frazioni f0 < f1: dorso dal davanti all'indietro, poi ventre all'indietro."""
    fs = [f1] + ([0.5] if f0 < 0.5 < f1 else []) + [f0]
    dorso = [_ala_punto(y, f, True) for f in fs]
    ventre = [_ala_punto(y, f, False) for f in reversed(fs)]
    if f0 == 0:
        ventre = ventre[1:]            # bordo d'uscita: un punto solo
    if f1 == 1:
        ventre = ventre[:-1]           # bordo d'attacco: un punto solo
    return [p * np.array([1, lato, 1]) for p in dorso + ventre]


def _dorso_ventre(n, c):
    return "ventre" if n[2] < -0.9 else "pelle"


# stazioni dell'ala: radice dentro la fusoliera, inizio del bordo mobile, fine dell'elevone, punta; corda del bordo mobile. Dalla radice: flap interno, flap esterno fino a Y_FLAP, elevone
Y_ALA = (1.0, 2.6, 6.2, YT)
F_ELEVONE = 0.2
Y_FLAP = 3.5

# baie principali e carenatura: porte da x 2,6 a −2,4. Larghe 1,6 m dal 6/11/2026 (dossier 03 §8.2), centri a ±0,85 m: le tavole avevano 1,25 m
X_BAIA = (-2.4, 2.6)
Y_BAIA = (0.05, 1.65)
Z_BAIA, S_PORTA = -0.90, 0.04

# torretta delle tavole, fuori: base ottagonale di 0,35 m a x −3,9, punta 0,5 m sotto il ventre
X_TORRETTA = -3.9


def _deriva(lato):
    """Punti della deriva delle tavole, portati su un piano (la punta posteriore si sposta di 1 cm) e col piede
    prolungato di 0,5 m dentro la fusoliera. Restituisce i punti, la normale e la cerniera del timone."""
    su = (math.sin(math.radians(30)), math.cos(math.radians(30)))
    base_le = np.array([-6.4, 1.30 * lato, 0.62])
    base_te = np.array([-10.0, 1.15 * lato, 0.40])
    alt = 2.7
    tip_le = np.array([base_le[0] - alt * PM.T48 * 0.82, base_le[1] + lato * alt * su[0], base_le[2] + alt * su[1]])
    tip_te = tip_le + np.array([-1.25, -0.05 * lato, -0.05])
    n = _unita(np.cross(tip_le - base_le, base_te - base_le))
    if n[1] * lato < 0:
        n = -n                         # normale verso l'esterno
    tip_te = tip_te - ((tip_te - base_le) @ n) * n
    s = 0.5 / alt
    base_le2, base_te2 = base_le - s * (tip_le - base_le), base_te - s * (tip_te - base_te)
    # timone: il 30% posteriore della corda, su tutta l'altezza della deriva fuori dalla fusoliera
    cb, ct = base_te + 0.3 * (base_le - base_te), tip_te + 0.3 * (tip_le - tip_te)
    cb2 = base_te2 + 0.3 * (base_le2 - base_te2)
    return dict(base_le=base_le, base_te=base_te, tip_le=tip_le, tip_te=tip_te, base_le2=base_le2,
                base_te2=base_te2, cb=cb, ct=ct, cb2=cb2, n=n, su=su)


def prizrak():
    m = Modello("T-6S «Prizrak»", "velivolo", [
        "dossier 01 §7.3 e §7.6: 21,5 × 14,0 × 4,6 m col carrello, freccia 48°, derive inclinate di 30°, 2 baie "
        "principali affiancate di 5,0 × 1,6 m (dossier 03 §8.2), torretta ottica retrattile; aereo fittizio, valori di progetto [B]",
        "tools/stile/prizrak_modello.py e tavola_prizrak.py: forme, misure e vernici delle tavole p1 e p2 [B]",
        "dossier 09 §5.3: baricentro al 28–33% di c̄ (c̄ 5,08 m dal punto a 10,71 m dal muso), 12,23 m dal muso al "
        "decollo [B]",
        "solidi chiusi per il motore: radice dell'ala e piede delle derive prolungati dentro la fusoliera, baie in "
        "una carenatura sotto il ventre (il ventre piatto delle tavole è largo 1,6–1,8 m), porte spesse 4 cm: STIMA",
        "parti comandate, 0 = chiuso o rientrato: 4 porte delle baie (90° aperte), torretta (90° fuori), elevoni "
        "(+ = bordo d'uscita in basso), timoni (+ = bordo d'uscita a destra): STIMA",
        "carrello e aerofreno rientrati e nascosti ad angolo zero (nodo 56), quindi l'ingombro è senza carrello (altezza 3,9 m invece di 4,6); "
        "baie laterali e bordi dentellati: STIMA",
    ], MATERIALI_PRIZRAK)

    # fusoliera: le sezioni delle tavole, dalla punta alla coda, chiusa dietro
    loft(m, [[(10.75, 0.0, 0.0)]] + [PM._sezione(*s) for s in PM.SEZIONI[1:]], _dorso_ventre)

    # ala fissa: radice dentro la fusoliera, tratto davanti all'elevone, estremità
    for lato in (1, -1):
        y0, y1, y2, y3 = Y_ALA
        suff = "sx" if lato < 0 else "dx"
        loft(m, [_ala_anello(y0, 0, 1, lato), _ala_anello(YR, 0, 1, lato)], _dorso_ventre)
        # l'ala si rompe a pezzi: interna ed esterna sono parti, che ci sono finché ci sono (nodo 58). Ad angolo zero non si disegnano: l'angolo lo mette chi conosce lo stato
        with m.parte("ala_int_" + suff, perno=(0, 0, 0), asse=(1, 0, 0), nascosta=True):
            loft(m, [_ala_anello(YR, F_ELEVONE, 1, lato), _ala_anello(y1, F_ELEVONE, 1, lato)], _dorso_ventre)   # davanti al flap interno
            loft(m, [_ala_anello(y1, F_ELEVONE, 1, lato), _ala_anello(Y_FLAP, F_ELEVONE, 1, lato)], _dorso_ventre)
        with m.parte("ala_est_" + suff, perno=(0, 0, 0), asse=(1, 0, 0), nascosta=True):
            loft(m, [_ala_anello(Y_FLAP, F_ELEVONE, 1, lato), _ala_anello(y2, F_ELEVONE, 1, lato)], _dorso_ventre)
            loft(m, [_ala_anello(y2, 0, 1, lato), _ala_anello(y3, 0, 1, lato)], _dorso_ventre)

    # prese d'aria sotto i bordi d'attacco, con l'ingresso inclinato nero
    ing = np.array([(3.9, 1.70, -0.20), (3.5, 2.55, -0.30), (3.1, 2.40, -0.98), (3.3, 1.70, -0.98)])
    fine = np.array([(-1.8, 1.70, -0.20), (-1.8, 2.20, -0.30), (-1.8, 2.05, -0.90), (-1.8, 1.70, -0.90)])
    # dietro, dove nelle tavole il condotto restava aperto, una rampa lo raccorda al ventre dell'ala
    rampa = np.array([(-3.4, 1.70, -0.22), (-3.4, 1.95, -0.28), (-3.4, 1.70, -0.34)])
    for lato in (1, -1):
        s = np.array([1, lato, 1])
        m.solido(np.concatenate([ing * s, fine * s]),
                 lambda n, c: "presa" if n[0] > 0.5 else ("pelle" if n[2] > 0.5 else "ventre"))
        m.solido(np.concatenate([fine * s, rampa * s]), "ventre")

    # ugelli tondi sotto la coda a castoro, con lo scarico nero
    for lato in (1, -1):
        cy, cz = 0.72 * lato, -0.18
        m.cilindro((-9.4, cy, cz), (-10.9, cy, cz), 0.52, 0.9 * 0.52,
                   lambda n, c: "scarico" if n[0] < -0.99 else "ugello", n=8, fase=0.0)

    # tettuccio senza montanti, chiuso sotto dentro la fusoliera
    can = [(6.9, 0.0, 0.66), (4.9, 0.0, 1.38), (2.9, 0.0, 0.95), (5.4, 0.56, 0.86), (5.4, -0.56, 0.86),
           (5.4, 0.45, 0.74), (5.4, -0.45, 0.74), (2.9, 0.25, 0.85), (2.9, -0.25, 0.85)]
    m.solido(can, lambda n, c: "vetro" if n[2] > 0.35 else "pelle")

    # derive fisse con le stelle; il timone è una parte a sé più sotto
    D = {lato: _deriva(lato) for lato in (1, -1)}
    for lato, d in D.items():
        with m.parte("deriva_sx" if lato < 0 else "deriva_dx", perno=(0, 0, 0), asse=(1, 0, 0), nascosta=True):
            lastra(m, [d["base_le2"], d["tip_le"], d["ct"], d["cb2"]], d["n"], 0.06, "pelle")
            lastra(m, [d["cb2"], d["cb"], d["base_te"], d["base_te2"]], d["n"], 0.06, "pelle")
            e2 = np.array([0.0, lato * d["su"][0], d["su"][1]])
            c = d["base_le"] + 1.25 * e2 - np.array([1.55, 0, 0])
            c = c - ((c - d["base_le"]) @ d["n"]) * d["n"]
            a1 = _unita(np.array([1.0, 0, 0]) - d["n"][0] * d["n"])
            a2 = np.cross(d["n"], a1)
            a2 = a2 if a2 @ e2 > 0 else -a2
            stella(m, c, a1, a2, d["n"], 0.08, "stella")

    # carenatura delle baie: fondo scuro del vano sotto le porte, rampe davanti e dietro dentro il ventre
    xa, xb = X_BAIA
    yb = Y_BAIA[1]
    car = [(x, s * yb, Z_BAIA) for x in (xa, xb) for s in (1, -1)] + \
          [(x, s * 1.78, -0.10) for x in (xa, xb) for s in (1, -1)] + \
          [(3.4, s * 0.7, -0.80) for s in (1, -1)] + [(-3.2, s * 0.8, -0.80) for s in (1, -1)]
    m.solido(car, lambda n, c: "vano" if n[2] < -0.99 else "ventre")
    m.scatola(xa, xb, -Y_BAIA[0], Y_BAIA[0], Z_BAIA - S_PORTA, Z_BAIA, "ventre")

    def porta_mat(n, c):
        return "ventre" if n[2] < -0.9 else "porta"

    # porte: due per baia, incernierate ai bordi lunghi, aperte verso il basso
    ym = (Y_BAIA[0] + Y_BAIA[1]) / 2
    porte = [("porta_baia_sx_esterna", -Y_BAIA[1], -ym, -Y_BAIA[1], (-1, 0, 0)),
             ("porta_baia_sx_interna", -ym, -Y_BAIA[0], -Y_BAIA[0], (1, 0, 0)),
             ("porta_baia_dx_interna", Y_BAIA[0], ym, Y_BAIA[0], (-1, 0, 0)),
             ("porta_baia_dx_esterna", ym, Y_BAIA[1], Y_BAIA[1], (1, 0, 0))]
    for nome, y0, y1, yc, asse in porte:
        with m.parte(nome, perno=(xa, yc, Z_BAIA), asse=asse):
            m.scatola(xa, xb, y0, y1, Z_BAIA - S_PORTA, Z_BAIA, porta_mat)

    # torretta: disegnata fuori come nelle tavole, poi ruotata dentro la fusoliera attorno al bordo anteriore
    perno, asse_t = np.array([X_TORRETTA + 0.40, 0.0, -0.80]), np.array([0.0, -1.0, 0.0])
    fuori = [(X_TORRETTA + r * math.cos(a), r * math.sin(a), z)
             for z in (-0.80, -0.86) for r in (0.35,) for a in (math.radians(22.5 + 45 * k) for k in range(8))]
    fuori.append((X_TORRETTA, 0.0, -1.36))
    dentro = ruota(fuori, perno, asse_t, -90.0)

    def torretta_mat(n, c):
        nf = ruota([n], (0, 0, 0), asse_t, 90.0)[0]     # la normale com'è a torretta fuori
        return "finestra" if nf[0] < -0.8 and nf[2] < -0.3 else "torretta"

    with m.parte("torretta", perno=perno, asse=asse_t):
        m.solido(dentro, torretta_mat)

    # il cannone sulla spalla sinistra, dietro l'abitacolo e sopra la presa: la volata a x 3,3 (7,5 m dal muso), dietro il bordo della presa, così i gas passano sopra.
    # Il foro e lo sportello stanno sulla superficie inclinata della spalla; 0,6 × 0,2 m, incernierato in alto, 90° aperto. Posizione e misure: STIMA [B].
    # La superficie è misurata sul file finale, centrato e con lo zero al suolo: qui si torna alle coordinate del generatore, 0,075 m e 0,98 m più in là
    def spalla(x, y, sopra=0.0):
        return (x - 0.075, y, 1.275 + 1.075 * (y + 1.2) - 0.15 * (x - 3.3) + sopra - 0.98)

    foro = [spalla(x, y, s) for x in (3.05, 3.55) for y in (-1.17, -1.03) for s in (-0.05, 0.004)]
    m.solido(foro, "vano")
    with m.parte("sportello_cannone", perno=spalla(3.3, -1.0, 0.016), asse=(-1, 0, 0)):  # si apre verso fuori
        m.solido([spalla(x, y, s) for x in (3.0, 3.6) for y in (-1.2, -1.0) for s in (0.008, 0.024)], "pelle")

    # il bordo mobile: il 20% posteriore della corda, più scuro del resto perché le sezioni si vedano anche chiuse; asse verso −y, + = bordo d'uscita in basso
    def bordo_mat(n, c):
        return "ventre" if n[2] < -0.9 else "sezione"

    def bordo(nome, ya, yb, lato):
        A, B = _ala_anello(ya, 0, F_ELEVONE, lato), _ala_anello(yb, 0, F_ELEVONE, lato)
        ca, cb = (A[0] + A[-1]) / 2, (B[0] + B[-1]) / 2          # metà della cerniera alle due estremità
        asse = _unita(cb - ca) if lato < 0 else _unita(ca - cb)
        with m.parte(nome, perno=ca, asse=asse, nascosta=True):
            loft(m, [A, B], bordo_mat)

    for suff, lato in (("sx", -1), ("dx", 1)):
        bordo("flap_int_" + suff, YR + 0.02, Y_ALA[1] - 0.015, lato)
        bordo("flap_est_" + suff, Y_ALA[1] + 0.015, Y_FLAP - 0.015, lato)
        bordo("elevone_" + suff, Y_FLAP + 0.015, Y_ALA[2], lato)

    # timoni: asse dalla punta al piede della cerniera, + = bordo d'uscita a destra (muso a destra)
    for nome, lato in (("timone_sx", -1), ("timone_dx", 1)):
        d = D[lato]
        with m.parte(nome, perno=d["cb"], asse=d["cb"] - d["ct"], nascosta=True):
            lastra(m, [d["cb"], d["ct"], d["tip_te"], d["base_te"]], d["n"], 0.06, "pelle")

    # Carrello, flap e aerofreno (nodo 56; dossier 25 §P1, §P2): parti disegnate rientrate e nascoste ad angolo zero, così fuori dal corpo non stanno nell'ingombro e chiuse
    # non si vedono. Baricentro a x −1,5: anteriore 7,4 m avanti, principali 1,6 m dietro e 2,2 m di lato, ruote 2 m sotto. Le forme sono STIMA [B]: riferimento Su-27 e MiG-29
    X_CG, Z_RUOTA = -1.53, -2.0
    GAMBA, CROMO, GOMMA, CERCHIO = "gamba", "cromo", "gomma", "cerchio"

    def ruota_pneumatico(cx, cy, cz, r, largo):
        # il copertone, il cerchio più stretto e il mozzo che sporge: dodici lati
        def anello(raggio, y0, y1, n=12):
            return [(cx + raggio * math.cos(2 * math.pi * k / n), y, cz + raggio * math.sin(2 * math.pi * k / n)) for k in range(n) for y in (y0, y1)]
        yield anello(r, cy - largo / 2, cy + largo / 2), GOMMA
        yield anello(r * 0.62, cy - largo / 2 - 0.012, cy + largo / 2 + 0.012), CERCHIO
        yield anello(r * 0.22, cy - largo / 2 - 0.04, cy + largo / 2 + 0.04, 8), GAMBA

    def barra(p0, p1, spessore):
        # un'asta a sezione quadrata fra due punti
        p0, p1 = np.asarray(p0, float), np.asarray(p1, float)
        d = _unita(p1 - p0)
        a = _unita(np.cross(d, (0.0, 1.0, 0.0)) if abs(d[1]) < 0.9 else np.cross(d, (1.0, 0.0, 0.0)))
        b = np.cross(d, a)
        return [tuple(p + sa * spessore * a + sb * spessore * b) for p in (p0, p1) for sa in (-1, 1) for sb in (-1, 1)]

    def gamba(nome, x, y, ruote, r, largo, lato):
        # l'ammortizzatore: la canna grossa in alto, lo stelo cromato sotto, il braccio che la tiene, le forbici e, sulle principali, un portello attaccato alla gamba
        perno = np.array([x, y, -0.30])
        asse = np.array([0.0, -1.0, 0.0])        # rientra indietro; 90° = fuori
        z_mozzo = Z_RUOTA + r
        canna = barra((x, y, -0.30), (x, y, z_mozzo + 0.62), 0.075)
        stelo = barra((x, y, z_mozzo + 0.68), (x, y, z_mozzo + 0.02), 0.045)
        puntone = barra((x, y, z_mozzo + 0.95), (x - 1.05, y, -0.42), 0.032)
        forbice = [barra((x + 0.10, y, z_mozzo + 0.62), (x + 0.20, y, z_mozzo + 0.32), 0.016), barra((x + 0.20, y, z_mozzo + 0.32), (x + 0.06, y, z_mozzo + 0.05), 0.016)]
        pezzi = [(canna, GAMBA), (stelo, CROMO), (puntone, GAMBA)] + [(f, GAMBA) for f in forbice]
        pezzi.append((barra((x, y - 0.5 * (ruote > 1) * (largo + 0.06), z_mozzo), (x, y + 0.5 * (ruote > 1) * (largo + 0.06) + 0.001, z_mozzo), 0.035), CROMO))
        cy = [y] if ruote == 1 else [y - (largo + 0.06) / 2, y + (largo + 0.06) / 2]
        if ruote == 1:
            # principali: la forcella di lato alla ruota
            pezzi.append((barra((x, y - lato * (largo / 2 + 0.05), z_mozzo + 0.15), (x, y - lato * (largo / 2 + 0.05), z_mozzo), 0.03), GAMBA))
            pezzi.append((barra((x, y, z_mozzo + 0.12), (x, y - lato * (largo / 2 + 0.05), z_mozzo + 0.15), 0.03), GAMBA))
            # il portello sulla gamba
            pezzi.append(([(x + dx, y + lato * (0.09 + s), z) for dx in (-0.28, 0.20) for s in (0.0, 0.015) for z in (-0.32, z_mozzo + 0.68)], "porta"))
        else:
            # anteriore: il faro di rullaggio
            pezzi.append((barra((x + 0.08, y, z_mozzo + 0.95), (x + 0.20, y, z_mozzo + 0.95), 0.05), "finestra"))
        with m.parte(nome, perno=perno, asse=asse, nascosta=True):
            for pts, mat in pezzi:
                m.solido(ruota(pts, perno, asse, -90.0), mat)
            for c in cy:
                for pts, mat in ruota_pneumatico(x, c, z_mozzo, r, largo):
                    m.solido(ruota(pts, perno, asse, -90.0), mat)

    gamba("gamba_anteriore", X_CG + 7.4, 0.0, 2, 0.30, 0.16, 1)
    gamba("gamba_sinistra", X_CG - 1.6, -2.2, 1, 0.45, 0.28, -1)
    gamba("gamba_destra", X_CG - 1.6, 2.2, 1, 0.45, 0.28, 1)

    # I vani e i portelli. I vani: scuri, fermi, si vedono solo a portello aperto: l'angolo serve a dire che si vedono. I portelli pendono dal bordo esterno, l'interno scuro
    Z_PORTELLO = -0.56
    def porta_vano(nome_vano, xa, xb, y0, y1, portelli):
        with m.parte(nome_vano, perno=(xa, y0, Z_PORTELLO), asse=(0, 1, 0), nascosta=True):
            m.scatola(xa, xb, y0, y1, Z_PORTELLO - 0.012, Z_PORTELLO + 0.005, "vano")
        for nome, ya, yb, yc, asse in portelli:
            with m.parte(nome, perno=(xa, yc, Z_PORTELLO), asse=asse, nascosta=True):
                m.scatola(xa, xb, ya, yb, Z_PORTELLO - 0.04, Z_PORTELLO - 0.015, lambda n, c: "ventre" if n[2] < -0.9 else "porta")

    xa, xb = X_CG + 7.4 - 1.95, X_CG + 7.4 + 0.18
    porta_vano("vano_ant", xa, xb, -0.30, 0.30, [("portello_ant_sx", -0.30, -0.01, -0.30, (-1, 0, 0)), ("portello_ant_dx", 0.01, 0.30, 0.30, (1, 0, 0))])
    xa, xb = X_CG - 1.6 - 2.05, X_CG - 1.6 + 0.30
    porta_vano("vano_sx", xa, xb, -2.62, -1.78, [("portello_sx", -2.62, -1.78, -2.62, (-1, 0, 0))])
    porta_vano("vano_dx", xa, xb, 1.78, 2.62, [("portello_dx", 1.78, 2.62, 2.62, (1, 0, 0))])

    # L'aerofreno: sul dorso, cerniera a 10,5 m dal muso; il bordo d'uscita sale. Il pannello, sotto due costole e il martinetto che sparisce nella fusoliera; il vano scuro, fermo
    x_cerniera, largo, corda, z_dorso = X_CG + 12.28 - 10.5, 2.6 / 1.9 / 2.0, 1.9, 0.89
    with m.parte("aerofreno", perno=(x_cerniera, 0.0, z_dorso), asse=(0, 1, 0), nascosta=True):
        m.scatola(x_cerniera - corda, x_cerniera, -largo, largo, z_dorso, z_dorso + 0.03, lambda n, c: "pelle" if n[2] > 0.9 else "porta")
        for y in (-largo * 0.55, largo * 0.55):
            m.scatola(x_cerniera - corda + 0.05, x_cerniera - 0.02, y - 0.025, y + 0.025, z_dorso - 0.09, z_dorso, GAMBA)
        m.solido(barra((x_cerniera - corda * 0.55, 0.0, z_dorso), (x_cerniera - corda * 0.55, 0.0, z_dorso - 1.0), 0.04), CROMO)
    with m.parte("aerofreno_vano", perno=(x_cerniera, 0.0, z_dorso), asse=(0, 1, 0), nascosta=True):
        m.scatola(x_cerniera - corda, x_cerniera, -largo, largo, z_dorso - 0.02, z_dorso + 0.005, "vano")

    # La sonda del rifornimento in volo (nodo 90; docs/11 §5.1, R5-A): sul muso, a sinistra dell'asse, in una nicchia davanti al parabrezza chiusa
    # da uno sportello. Lo sportello è incernierato sul lato interno e si alza di 95°: in piedi lungo l'asse, il pilota lo vede di taglio. La sonda
    # è una L rigida (braccio e testa) col perno davanti alla nicchia: dentro sta distesa all'indietro; fuori il braccio va avanti, a sinistra e in
    # su e la testa guarda avanti, a 14° a sinistra dell'occhio del pilota, fuori dal vetro dell'HUD (±13°), 3,8° sotto. Tutto STIMA [B]: la forma è
    # quella a L del MiG-31B (dopo il 1986), le misure sono del gioco. In fondo al file, dopo l'aerofreno: le facce e le parti di prima non cambiano.
    # Le quote del dorso del muso sono misurate sul file finale (come la spalla del cannone): qui si torna alle coordinate del generatore
    def muso(x, y, sopra=0.0):
        # il dorso del muso a y = −0,19 e −0,40 (file finale), fra x 7,2 e 9,0: lineare in x, lineare fra i due fianchi
        z_in = 1.643 + (1.350 - 1.643) * (x - 7.2) / 1.8
        z_fuori = 1.548 + (1.085 - 1.548) * (x - 7.2) / 1.8
        f = (y + 0.19) / (-0.40 + 0.19)
        return (x - 0.075, y, z_in + (z_fuori - z_in) * f + sopra - 0.98)

    # il vano scuro, che si vede solo a sportello aperto
    with m.parte("sonda_vano", perno=muso(8.9, -0.30), asse=(0, 1, 0), nascosta=True):
        m.solido([muso(x, y, s) for x in (7.25, 8.95) for y in (-0.21, -0.38) for s in (-0.03, 0.004)], "vano")
    with m.parte("sportello_sonda", perno=muso(7.25, -0.19, 0.012), asse=(-1, 0, 0), nascosta=True):   # + = il lato esterno sale
        m.solido([muso(x, y, s) for x in (7.25, 8.95) for y in (-0.19, -0.40) for s in (0.006, 0.02)], "pelle")
    # la sonda: perno P, gomito E, testa H (file finale); il braccio esce lungo la nicchia ruotando attorno a k = d_dentro × d_fuori
    P, E, H = np.array([8.9, -0.30, 1.22]), np.array([9.9, -1.50, 1.70]), np.array([10.45, -1.50, 1.70])
    d_fuori = _unita(E - P)
    d_dentro = _unita(np.array([7.3, -0.30, 1.56]) - P)
    k = _unita(np.cross(d_dentro, d_fuori))
    giro = math.degrees(math.acos(float(np.clip(d_dentro @ d_fuori, -1.0, 1.0))))
    sposta = np.array([0.075, 0.0, 0.98])

    def dentro(q):   # dal file finale, sonda fuori, alla posa di riposo (dentro) nelle coordinate del generatore
        return ruota(np.asarray(q, float) - sposta, P - sposta, k, -giro)[0]

    with m.parte("sonda", perno=P - sposta, asse=k, nascosta=True):
        m.solido([dentro(P + d) for d in ((0, -0.06, -0.06), (0, 0.06, -0.06), (0, -0.06, 0.06), (0, 0.06, 0.06))]
                 + [dentro(E + d) for d in ((0, -0.05, -0.05), (0, 0.05, -0.05), (0, -0.05, 0.05), (0, 0.05, 0.05))], "porta")
        m.solido([dentro(E + d) for d in ((0, -0.05, -0.05), (0, 0.05, -0.05), (0, -0.05, 0.05), (0, 0.05, 0.05))]
                 + [dentro(H + d) for d in ((-0.08, -0.05, -0.05), (-0.08, 0.05, -0.05), (-0.08, -0.05, 0.05), (-0.08, 0.05, 0.05))], "porta")
        # la testa: un ugello più largo, lucido
        m.solido([dentro(H + d) for d in ((-0.12, -0.07, -0.07), (-0.12, 0.07, -0.07), (-0.12, -0.07, 0.07), (-0.12, 0.07, 0.07),
                                          (0.0, -0.045, -0.045), (0.0, 0.045, -0.045), (0.0, -0.045, 0.045), (0.0, 0.045, 0.045))], CROMO)
    print(f"sonda: giro {giro:.1f}°, asse {np.round(k, 4)}", file=sys.stderr)
    return m


# --- armi ---
MATERIALI_ARMI = {"bomba": TP.MATERIALI["bomba"], "finestra": TP.MATERIALI["finestra"],
                  "missile": catalogo.MATERIALI["missile"], "apertura": catalogo.MATERIALI["apertura"]}


def _alette(m, x_le, x_te, corda_punta, r0, r1, spessore, mat, fase=45.0):
    """Quattro alette trapezie a X: radice da x_le a x_te sul raggio r0 (dentro il corpo), punta sul raggio r1 col
    bordo d'uscita diritto a x_te."""
    for k in range(4):
        a = math.radians(fase + 90 * k)
        rad = np.array([0.0, math.sin(a), math.cos(a)])
        tg = np.array([0.0, math.cos(a), -math.sin(a)]) * spessore / 2
        pts = [np.array([x, 0, 0]) + r * rad for x, r in ((x_le, r0), (x_te, r0), (x_te, r1), (x_te + corda_punta, r1))]
        m.solido([p + s * tg for p in pts for s in (1, -1)], mat)


def kab500l():
    L, r = 3.05, 0.20
    m = Modello("KAB-500L", "arma", [
        "data/armi/kab500l.toml: lunghezza 3,05 m, diametro 400 mm [M]; impennaggi fissi di 0,75 m d'apertura [M]",
        "dossier 03 §2.8: bomba da 500 kg a guida laser semiattiva col cercatore 24N1/27N sul muso [M]",
        "forma: cercatore a collare col vetro scuro, quattro alette canard dietro il cercatore, coda rastremata, "
        "quattro impennaggi a X: proporzioni STIMA [B]",
        "vernice: verde 10, la bomba delle tavole (tools/stile/tavola_prizrak.py) [B]",
    ], MATERIALI_ARMI)
    # cercatore: cilindro più stretto del corpo, vetro sul davanti
    m.cilindro((L / 2, 0, 0), (L / 2 - 0.36, 0, 0), 0.12, 0.14,
               lambda n, c: "finestra" if n[0] > 0.99 else "bomba", n=8)
    m.fuso([(L / 2 - 0.30, 0.15), (L / 2 - 0.62, r), (-L / 2 + 0.55, r), (-L / 2, 0.13)], ((0, 0, 0), (1, 0, 0)),
           "bomba", n=8)
    _alette(m, L / 2 - 0.42, L / 2 - 0.66, 0.08, 0.10, 0.26, 0.02, "bomba")
    _alette(m, -L / 2 + 0.62, -L / 2 + 0.02, 0.30, 0.10, 0.375, 0.02, "bomba")
    return m


def mim23b():
    m = Modello("MIM-23B", "arma", [
        "data/armi/mim23b.toml: lunghezza 5,03 m, diametro 370 mm [M]",
        "lo stesso missile del lanciatore M192 (catalogo.missile_mim23b): quattro ali a delta a X, apertura 1,21 m "
        "(MIM-23A) [M]",
        "ugello scuro del motore M112 in coda, 0,24 m, sporge di 5 mm: STIMA [B]",
    ], MATERIALI_ARMI)
    catalogo.missile_mim23b(m, 0.0, 0.0, 0.0)
    m.cilindro((-5.03 / 2 + 0.01, 0, 0), (-5.03 / 2 - 0.005, 0, 0), 0.12, 0.12, "apertura", n=6)
    return m


MODELLI = {"prizrak": prizrak, "kab500l": kab500l, "mim23b": mim23b}
