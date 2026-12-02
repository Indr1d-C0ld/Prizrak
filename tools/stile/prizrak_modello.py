"""Modello 3D a facce larghe del Prizrak T-6S, costruito dai dati dei dossier (01 §7, 09 §5).

Assi del velivolo in metri: x avanti (muso a +10,75), y a destra, z in alto. Ogni faccia è un poligono con un
materiale; le facce si triangolano a ventaglio per il rasterizzatore e restano poligoni per i disegni tecnici.
Dati: lunghezza 21,5 m, apertura 14,0 m, altezza 4,6 m col carrello, freccia del bordo d'attacco 48°, bordo
d'uscita a freccia inversa, derive inclinate di 30° con i bordi paralleli all'ala, fusoliera a sezione romboidale
schiacciata, prese sotto i bordi d'attacco con condotti a S, ugelli tondi coperti dall'alto dalla «coda a castoro»,
due baie principali affiancate e due laterali sotto le prese, torretta ventrale dietro le baie, tettuccio senza
montanti trasversali.
"""
import math

import numpy as np

T48 = math.tan(math.radians(48))


class Modello:
    def __init__(self):
        self.v = []          # vertici
        self.facce = []      # (indici, materiale)

    def punto(self, x, y, z):
        self.v.append((x, y, z))
        return len(self.v) - 1

    def faccia(self, punti, materiale):
        self.facce.append(([self.punto(*p) for p in punti], materiale))

    def specchia(self, punti, materiale):
        """Aggiunge la faccia e la sua gemella speculare rispetto al piano y = 0."""
        self.faccia(punti, materiale)
        self.faccia([(x, -y, z) for x, y, z in reversed(punti)], materiale)

    def triangoli(self):
        v = np.array(self.v, float)
        tri, mat = [], []
        for idx, m in self.facce:
            for k in range(1, len(idx) - 1):
                tri.append((idx[0], idx[k], idx[k + 1]))
                mat.append(m)
        return v, np.array(tri), mat


# sezioni della fusoliera: x, semilarghezza allo spigolo, quota del dorso, quota della chiglia
SEZIONI = [(10.75, 0.0, 0.0, 0.0), (8.6, 0.55, 0.42, -0.36), (6.6, 0.95, 0.74, -0.62), (4.6, 1.30, 0.86, -0.78),
           (2.4, 1.62, 0.92, -0.86), (-2.0, 1.78, 0.88, -0.86), (-6.0, 1.66, 0.78, -0.80), (-8.6, 1.40, 0.62, -0.62),
           (-10.75, 1.05, 0.34, -0.22)]


def _sezione(x, w, zt, zb):
    """Sei punti: dorso piatto, spigolo laterale, ventre piatto (da sinistra a destra, in senso orario)."""
    zc = (zt + zb) * 0.5 - 0.06
    return [(x, -0.45 * w, zt), (x, 0.45 * w, zt), (x, w, zc), (x, 0.5 * w, zb), (x, -0.5 * w, zb), (x, -w, zc)]


def costruisci(baie_aperte=False, torretta_fuori=False, carico=True, sonda_fuori=False):
    m = Modello()
    # fusoliera
    for (xa, wa, ta, ba), (xb, wb, tb, bb) in zip(SEZIONI, SEZIONI[1:]):
        if wa == 0:
            punta = (xa, 0.0, 0.0)
            sb = _sezione(xb, wb, tb, bb)
            for k in range(6):
                m.faccia([punta, sb[(k + 1) % 6], sb[k]], "pelle")
            continue
        sa, sb = _sezione(xa, wa, ta, ba), _sezione(xb, wb, tb, bb)
        for k in range(6):
            mat = "ventre" if k == 3 else "pelle"
            m.faccia([sa[k], sa[(k + 1) % 6], sb[(k + 1) % 6], sb[k]], mat)
    # fondo della coda (sopra gli ugelli la «coda a castoro» chiude)
    sc = _sezione(*SEZIONI[-1])
    m.faccia([sc[0], sc[1], sc[2], sc[3], sc[4], sc[5]], "pelle")

    # ala: bordo d'attacco a 48°, bordo d'uscita a freccia inversa; profilo a diamante (dorso e ventre sfaccettati)
    yr, yt = 1.70, 7.0
    le_r, le_t = 1.5, 1.5 - (yt - yr) * T48
    te_t = le_t - 1.2
    te_r = te_t - (yt - yr) * math.tan(math.radians(30))
    cr_r, cr_t = (le_r + te_r) / 2, (le_t + te_t) / 2
    for segno, mat in ((1, "pelle"), (-1, "ventre")):
        hz_r, hz_t = (0.24, 0.05) if segno > 0 else (-0.30, -0.08)
        m.specchia([(le_r, yr, -0.1), (le_t, yt, -0.1), (cr_t, yt, -0.1 + hz_t), (cr_r, yr, -0.1 + hz_r)], mat)
        m.specchia([(cr_r, yr, -0.1 + hz_r), (cr_t, yt, -0.1 + hz_t), (te_t, yt, -0.1), (te_r, yr, -0.1)], mat)

    # prese d'aria sotto i bordi d'attacco, a sezione trapezia, con l'ingresso inclinato e scuro
    ing = [(3.9, 1.70, -0.20), (3.5, 2.55, -0.30), (3.1, 2.40, -0.98), (3.3, 1.70, -0.98)]
    m.specchia(ing, "presa")
    fine = [(-1.8, 1.70, -0.20), (-1.8, 2.20, -0.30), (-1.8, 2.05, -0.90), (-1.8, 1.70, -0.90)]
    for k in range(4):
        a, b = ing[k], ing[(k + 1) % 4]
        c, d = fine[(k + 1) % 4], fine[k]
        if k != 3:
            m.specchia([a, b, c, d], "pelle" if k == 0 else "ventre")

    # derive inclinate di 30° verso l'esterno, bordi paralleli all'ala
    su = (math.sin(math.radians(30)), math.cos(math.radians(30)))
    for lato in (1, -1):
        base_le = (-6.4, 1.30 * lato, 0.62)
        base_te = (-10.0, 1.15 * lato, 0.40)
        alt = 2.7
        tip_le = (base_le[0] - alt * T48 * 0.82, base_le[1] + lato * alt * su[0], base_le[2] + alt * su[1])
        tip_te = (tip_le[0] - 1.25, tip_le[1] - lato * 0.05, tip_le[2] - 0.05)
        m.faccia([base_le, tip_le, tip_te, base_te], "pelle")
        # stella rossa nel piano della deriva, staccata di pochi centimetri verso l'esterno
        e1 = np.array([1.0, 0.0, 0.0])
        e2 = np.array([0.0, lato * su[0], su[1]])
        nrm = np.array([0.0, lato * su[1], -su[0]])
        c = np.array(base_le) + 1.25 * e2 - 1.55 * e1 + 0.03 * nrm
        stella = []
        for k in range(10):
            a = math.radians(90 + k * 36)
            r = 0.42 if k % 2 == 0 else 0.17
            stella.append(tuple(c + r * math.cos(a) * e1 + r * math.sin(a) * e2))
        for k in range(10):
            m.faccia([tuple(c), stella[k], stella[(k + 1) % 10]], "stella")

    # ugelli tondi sotto la coda a castoro
    for lato in (1, -1):
        cy, cz, r = 0.72 * lato, -0.18, 0.52
        pts_a = [(-9.4, cy + r * math.cos(a), cz + r * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 9)[:-1]]
        pts_b = [(-10.9, cy + 0.9 * r * math.cos(a), cz + 0.9 * r * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 9)[:-1]]
        for k in range(8):
            m.faccia([pts_a[k], pts_a[(k + 1) % 8], pts_b[(k + 1) % 8], pts_b[k]], "ugello")
        m.faccia(list(reversed(pts_b)), "scarico")

    # tettuccio senza montanti trasversali
    can = {"avanti": (6.9, 0.0, 0.66), "cima": (4.9, 0.0, 1.38), "dietro": (2.9, 0.0, 0.95),
           "fs": (5.4, 0.56, 0.86), "fd": (5.4, -0.56, 0.86)}
    for a, b, c in (("avanti", "cima", "fs"), ("avanti", "fd", "cima"), ("cima", "dietro", "fs"),
                    ("cima", "fd", "dietro")):
        m.faccia([can[a], can[b], can[c]], "vetro")

    # baie principali affiancate (5,0 × 1,25 m) e laterali sotto le prese; porte aperte o chiuse
    if baie_aperte:
        for lato in (1, -1):
            y0, y1 = 0.08 * lato, 1.33 * lato
            m.faccia([(2.6, y0, -0.88), (2.6, y1, -0.88), (-2.4, y1, -0.88), (-2.4, y0, -0.88)], "vano")
            # porte incernierate ai bordi, aperte verso il basso, con il bordo dentellato
            for y in (y0, y1):
                m.faccia([(2.6, y, -0.88), (2.4, y, -1.95), (-2.2, y, -1.95), (-2.4, y, -0.88)], "porta")
            if carico:
                bomba(m, x=0.2, y=0.70 * lato, z=-1.35)
            # baia laterale con il trapezio esteso e un R-73
            m.faccia([(1.6, 2.0 * lato, -0.98), (1.6, 2.4 * lato, -0.98), (-1.4, 2.3 * lato, -0.98),
                      (-1.4, 1.9 * lato, -0.98)], "vano")
            if carico:
                missile(m, x=0.1, y=2.15 * lato, z=-1.45)
    if torretta_fuori:
        cx, cz = -3.9, -1.08
        pts = [(cx + 0.35 * math.cos(a), 0.35 * math.sin(a), -0.86) for a in np.linspace(0, 2 * math.pi, 9)[:-1]]
        for k in range(8):
            m.faccia([pts[k], pts[(k + 1) % 8], (cx, 0.0, cz - 0.28)], "torretta")
        m.faccia([(cx - 0.12, -0.18, cz - 0.05), (cx - 0.12, 0.18, cz - 0.05), (cx - 0.36, 0.0, cz - 0.20)],
                 "finestra")
    if sonda_fuori:
        # nodo 90 (docs/11 §5.1, R5-A): la sonda del rifornimento fuori, a L, a sinistra del muso davanti al parabrezza; lo sportello aperto
        # in piedi lungo l'asse. Le stesse misure di tools/modelli/velivolo.py (STIMA [B]), qui nelle coordinate delle tavole
        sp = np.array([0.075, 0.0, 0.98])
        P, E, H = np.array([8.9, -0.30, 1.22]) - sp, np.array([9.9, -1.50, 1.70]) - sp, np.array([10.45, -1.50, 1.70]) - sp

        def asta(a, b, r, mat):
            d = (b - a) / np.linalg.norm(b - a)
            u = np.cross(d, [0.0, 0.0, 1.0])
            u = u / np.linalg.norm(u) * r
            w = np.cross(d, u)
            w = w / np.linalg.norm(w) * r
            ca = [a + u + w, a - u + w, a - u - w, a + u - w]
            cb = [b + u + w, b - u + w, b - u - w, b + u - w]
            for k in range(4):
                m.faccia([tuple(ca[k]), tuple(ca[(k + 1) % 4]), tuple(cb[(k + 1) % 4]), tuple(cb[k])], mat)
            m.faccia([tuple(c) for c in cb], mat)
        asta(P, E, 0.06, "porta")
        asta(E, H, 0.05, "porta")
        asta(H - np.array([0.12, 0.0, 0.0]), H, 0.07, "ugello")
        z_in, z_out = 1.35 - 0.98 + 0.02, 1.09 - 0.98
        m.faccia([(7.25 - 0.075, -0.19, z_in), (8.95 - 0.075, -0.19, z_in), (8.95 - 0.075, -0.19, z_in + 0.21), (7.25 - 0.075, -0.19, z_in + 0.21)], "porta")
        m.faccia([(7.25 - 0.075, -0.20, z_out), (8.95 - 0.075, -0.20, z_out), (8.95 - 0.075, -0.38, z_out), (7.25 - 0.075, -0.38, z_out)], "vano")
    return m


def bomba(m, x, y, z, lunghezza=3.05, r=0.20):
    """KAB-500L: cilindro con ogiva, cercatore laser e alette (dossier 03, 01 §7.6)."""
    anelli = [(x + lunghezza / 2, 0.06), (x + lunghezza / 2 - 0.45, r), (x - lunghezza / 2 + 0.3, r),
              (x - lunghezza / 2, 0.12)]
    cerchi = [[(xa, y + ra * math.cos(a), z + ra * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 7)[:-1]]
              for xa, ra in anelli]
    for ca, cb in zip(cerchi, cerchi[1:]):
        for k in range(6):
            m.faccia([ca[k], ca[(k + 1) % 6], cb[(k + 1) % 6], cb[k]], "bomba")
    for k in range(4):
        a = math.radians(45 + k * 90)
        m.faccia([(x - lunghezza / 2 + 0.6, y + r * math.cos(a), z + r * math.sin(a)),
                  (x - lunghezza / 2, y + 0.38 * math.cos(a), z + 0.38 * math.sin(a)),
                  (x - lunghezza / 2, y + r * math.cos(a), z + r * math.sin(a))], "bomba")


def missile(m, x, y, z, lunghezza=2.9, r=0.085):
    """R-73 sul trapezio esteso."""
    anelli = [(x + lunghezza / 2, 0.02), (x + lunghezza / 2 - 0.3, r), (x - lunghezza / 2, r)]
    cerchi = [[(xa, y + ra * math.cos(a), z + ra * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 7)[:-1]]
              for xa, ra in anelli]
    for ca, cb in zip(cerchi, cerchi[1:]):
        for k in range(6):
            m.faccia([ca[k], ca[(k + 1) % 6], cb[(k + 1) % 6], cb[k]], "missile")
    for k in range(4):
        a = math.radians(k * 90)
        m.faccia([(x - lunghezza / 2 + 0.35, y + r * math.cos(a), z + r * math.sin(a)),
                  (x - lunghezza / 2, y + 0.26 * math.cos(a), z + 0.26 * math.sin(a)),
                  (x - lunghezza / 2, y + r * math.cos(a), z + r * math.sin(a))], "missile")


def ruota(v, beccheggio, rollio, prua):
    """Assi del velivolo → mondo (x est, y nord, z su): rollio attorno a x, beccheggio attorno a y, poi la prua."""
    b, r, p = math.radians(beccheggio), math.radians(rollio), math.radians(prua)
    Rr = np.array([[1, 0, 0], [0, math.cos(r), -math.sin(r)], [0, math.sin(r), math.cos(r)]])
    Rb = np.array([[math.cos(b), 0, -math.sin(b)], [0, 1, 0], [math.sin(b), 0, math.cos(b)]])
    vv = v @ (Rb @ Rr).T
    # x del velivolo verso la prua (0 = nord), y del velivolo a destra
    avanti = np.array([math.sin(p), math.cos(p), 0.0])
    destra = np.array([math.cos(p), -math.sin(p), 0.0])
    return np.outer(vv[:, 0], avanti) + np.outer(vv[:, 1], destra) + np.outer(vv[:, 2], [0, 0, 1.0])
