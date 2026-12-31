"""Modelli a facce larghe per il motore (data/modelli/FORMATO.md): solidi chiusi, poligoni convessi, parti mobili.

Stesso metodo del Prizrak (tools/stile/prizrak_modello.py): punti, facce e materiali, poligoni larghi con le linee
vere. In più, perché il motore li legge così come sono:
- ogni primitiva è un solido chiuso; la normale (v1 − v0) × (v2 − v0), calcolata sui numeri del file, esce dal
  solido. Attenzione: x avanti, y a destra, z in alto è una terna sinistrorsa, quindi nel mondo (x est, y nord) la
  stessa faccia appare in senso orario; il motore disegna le facce dai due lati e non ne risente;
- i vertici si saldano per posizione al millimetro, ma mai tra parti diverse: una parte mobile ruota senza strappi;
- le parti si aprono con `with m.parte(...)`; una parte aperta dentro un'altra è annidata (l'elevazione dei missili
  dentro il brandeggio del lanciatore) e il suo intervallo di facce sta dentro quello della madre;
- il materiale «mimetica» diventa verde, marrone o nero secondo un disegno a bande larghe sul baricentro della
  faccia: le macchie del verde NATO a tre colori come poligoni di colore (dossier 14 §10.3, dossier 12 §2.8);
- all'esportazione il modello si centra: origine al suolo, al centro dell'ingombro. `interrato` dice quanti metri del modello stanno sotto il suolo.
"""
import math
from contextlib import contextmanager
from itertools import combinations

import numpy as np

MIMETICA = "mimetica"


def normale(p):
    """Normale di Newell di un poligono (k, 3), non normalizzata."""
    p = np.asarray(p, float)
    q = np.roll(p, -1, axis=0)
    return np.array([np.sum((p[:, 1] - q[:, 1]) * (p[:, 2] + q[:, 2])),
                     np.sum((p[:, 2] - q[:, 2]) * (p[:, 0] + q[:, 0])),
                     np.sum((p[:, 0] - q[:, 0]) * (p[:, 1] + q[:, 1]))])


def _unita(v):
    v = np.asarray(v, float)
    return v / np.linalg.norm(v)


def _senza_allineati(pts, tol=1e-7):
    out = list(pts)
    cambiato = True
    while cambiato and len(out) > 3:
        cambiato = False
        for i in range(len(out)):
            a, b, c = out[i - 1], out[i], out[(i + 1) % len(out)]
            if np.linalg.norm(np.cross(b - a, c - b)) <= tol * max(np.linalg.norm(c - a), 1e-9):
                del out[i]
                cambiato = True
                break
    return np.array(out)


def _terne(P, tol):
    """Le terne che possono stare su una faccia, nell'ordine di combinations: un setaccio largo e veloce. Chi passa si ricalcola uno per uno in `inviluppo`, come
    si è sempre fatto: i numeri dei modelli non cambiano, si saltano solo i conti che finivano nel nulla (nodo 123)."""
    if len(P) < 3:
        return []
    t = np.array(list(combinations(range(len(P)), 3)))
    buone = []
    for a in range(0, len(t), 20000):
        q = t[a:a + 20000]
        n = np.cross(P[q[:, 1]] - P[q[:, 0]], P[q[:, 2]] - P[q[:, 0]])
        lung = np.linalg.norm(n, axis=1)
        q, n = q[lung > 0.5e-9], n[lung > 0.5e-9] / lung[lung > 0.5e-9, None]
        s = n @ P.T - np.sum(n * P[q[:, 0]], axis=1)[:, None]
        buone.append(q[(s.max(1) <= 2 * tol) | (s.min(1) >= -2 * tol)])
    return np.concatenate(buone).tolist()


def inviluppo(punti, tol=1e-6):
    """Inviluppo convesso per forza bruta (bastano poche decine di punti): poligoni con la normale verso fuori."""
    P = np.unique(np.round(np.asarray(punti, float), 9), axis=0)
    piani = []
    for i, j, k in _terne(P, tol):
        n = np.cross(P[j] - P[i], P[k] - P[i])
        lung = np.linalg.norm(n)
        if lung < 1e-9:
            continue
        n /= lung
        d = n @ P[i]
        s = P @ n - d
        if s.max() <= tol:
            pass
        elif s.min() >= -tol:
            n, d = -n, -d
        else:
            continue
        if any(abs(n @ m - 1) < 1e-7 and abs(d - dm) < 1e-6 for m, dm in piani):
            continue
        piani.append((n, d))
    facce = []
    for n, d in piani:
        pts = P[np.abs(P @ n - d) <= tol * 10]
        c = pts.mean(0)
        u = _unita(pts[np.argmax(np.linalg.norm(pts - c, axis=1))] - c)
        w = np.cross(n, u)
        ang = np.arctan2((pts - c) @ w, (pts - c) @ u)
        facce.append(_senza_allineati(pts[np.argsort(ang)]))
    return facce


def base_perpendicolare(asse, su=None):
    """Due versori perpendicolari all'asse; il primo il più vicino possibile a `su` (di norma l'alto)."""
    a = _unita(asse)
    s = np.array([0.0, 0.0, 1.0]) if su is None else np.asarray(su, float)
    if abs(a @ _unita(s)) > 0.99:
        s = np.array([1.0, 0.0, 0.0])
    u = _unita(s - (s @ a) * a)
    return u, np.cross(a, u)


class Modello:
    def __init__(self, nome, categoria, fonti, materiali, seme=0):
        self.nome, self.categoria, self.fonti = nome, categoria, list(fonti)
        self.materiali = dict(materiali)
        self.facce = []        # (punti (k, 3), materiale, pila delle parti aperte)
        self.parti = []        # dizionari: nome, perno, asse, giri_min, pila
        self._pila = ()
        self.seme = seme
        self.interrato = 0.0  # metri sotto il suolo: un terrapieno, non l'origine nel punto più basso

    # --- parti mobili ---
    @contextmanager
    def parte(self, nome, perno, asse, giri_min=0.0, nascosta=False):
        vecchia = self._pila
        self._pila = vecchia + (nome,)
        self.parti.append(dict(nome=nome, perno=np.asarray(perno, float), asse=_unita(asse),
                               giri_min=float(giri_min), pila=self._pila, nascosta=nascosta))
        try:
            yield
        finally:
            self._pila = vecchia

    # --- facce e solidi ---
    def faccia(self, punti, mat, fuori=None):
        p = np.asarray(punti, float)
        if fuori is not None and normale(p) @ np.asarray(fuori, float) < 0:
            p = p[::-1]
        self.facce.append((p, mat, self._pila))

    def _mat(self, mat, p):
        return mat(_unita(normale(p)), p.mean(0)) if callable(mat) else mat

    def solido(self, punti, mat):
        """Solido convesso dai suoi punti. `mat` è un nome o una funzione (normale, baricentro) → nome."""
        for f in inviluppo(punti):
            self.faccia(f, self._mat(mat, f))

    def scatola(self, x0, x1, y0, y1, z0, z1, mat, div=(1, 1, 1)):
        """Parallelepipedo; con `div` le facce si dividono in pannelli (per le macchie della mimetica)."""
        if tuple(div) == (1, 1, 1):
            self.solido([(x, y, z) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)], mat)
            return
        g = [np.linspace(a, b, n + 1) for (a, b), n in zip(((x0, x1), (y0, y1), (z0, z1)), div)]
        for ax in range(3):
            i, j = [k for k in range(3) if k != ax]
            for lato, val in ((-1, g[ax][0]), (1, g[ax][-1])):
                n = np.zeros(3)
                n[ax] = lato
                for a0, a1 in zip(g[i], g[i][1:]):
                    for b0, b1 in zip(g[j], g[j][1:]):
                        q = []
                        for a, b in ((a0, b0), (a1, b0), (a1, b1), (a0, b1)):
                            p = np.zeros(3)
                            p[ax], p[i], p[j] = val, a, b
                            q.append(p)
                        q = np.array(q)
                        self.faccia(q, self._mat(mat, q), fuori=n)

    def anello(self, centro, asse, r, n=8, fase=0.5, su=None):
        u, w = base_perpendicolare(asse, su)
        c = np.asarray(centro, float)
        return [c + r * (math.cos(a) * u + math.sin(a) * w)
                for a in (2 * math.pi * (k + fase) / n for k in range(n))]

    def cilindro(self, c0, c1, r0, r1, mat, n=8, fase=0.5, su=None):
        """Tronco di cono (o cilindro) tra due centri; raggio 0 = punta."""
        c0, c1 = np.asarray(c0, float), np.asarray(c1, float)
        asse = c1 - c0
        pts = []
        for c, r in ((c0, r0), (c1, r1)):
            pts += [c] if r <= 0 else self.anello(c, asse, r, n, fase, su)
        self.solido(pts, mat)

    def fuso(self, anelli, asse_x, mat, n=6, fase=0.5):
        """Corpo di rivoluzione convesso lungo una retta: anelli = [(posizione, raggio)], raggio 0 = punta."""
        o, d = np.asarray(asse_x[0], float), _unita(asse_x[1])
        pts = []
        for s, r in anelli:
            c = o + s * d
            pts += [c] if r <= 0 else self.anello(c, d, r, n, fase)
        self.solido(pts, mat)

    def asta(self, p0, p1, spessore, mat, su=None):
        """Trave a sezione quadrata da p0 a p1."""
        p0, p1 = np.asarray(p0, float), np.asarray(p1, float)
        u, w = base_perpendicolare(p1 - p0, su)
        h = spessore / 2
        self.solido([p + h * (su_ * u + sw * w) for p in (p0, p1) for su_ in (-1, 1) for sw in (-1, 1)], mat)

    def ruota_veicolo(self, x, y, r, larghezza, mat="gomma", n=8, mozzo="metallo"):
        """Ruota con l'asse lungo y, appoggiata al suolo (z = 0), più il mozzo verso l'esterno."""
        zc = r * math.cos(math.pi / n)
        h = larghezza / 2
        self.cilindro((x, y - h, zc), (x, y + h, zc), r, r, mat, n=n, su=(0, 0, 1))
        if not mozzo:
            return
        fuori = 1 if y >= 0 else -1
        yb = y + fuori * h
        self.cilindro((x, yb, zc), (x, yb + fuori * 0.04, zc), r * 0.45, r * 0.38, mozzo, n=6, su=(0, 0, 1))

    def guscio(self, F, B, mat_fronte, mat_retro, mat_bordo):
        """Lastra curva: griglie del fronte F e del retro B (righe, colonne, 3). Le quaterne devono essere piane."""
        F, B = np.asarray(F, float), np.asarray(B, float)
        nr, nc = F.shape[:2]
        for i in range(nr - 1):
            for j in range(nc - 1):
                qf = [F[i, j], F[i, j + 1], F[i + 1, j + 1], F[i + 1, j]]
                qb = [B[i, j], B[i, j + 1], B[i + 1, j + 1], B[i + 1, j]]
                verso = np.mean(qf, 0) - np.mean(qb, 0)
                self.faccia(qf, mat_fronte, fuori=verso)
                self.faccia(qb, mat_retro, fuori=-verso)
        centro = F.reshape(-1, 3).mean(0)
        bordo = ([(0, j) for j in range(nc)] + [(i, nc - 1) for i in range(1, nr)] +
                 [(nr - 1, j) for j in range(nc - 2, -1, -1)] + [(i, 0) for i in range(nr - 2, 0, -1)])
        for (ia, ja), (ib, jb) in zip(bordo, bordo[1:] + bordo[:1]):
            q = [F[ia, ja], F[ib, jb], B[ib, jb], B[ia, ja]]
            m = np.mean(q, 0)
            # verso fuori: dal centro della lastra al lato, tolta la componente lungo lo spessore
            sp = _unita(np.mean([F[ia, ja] - B[ia, ja], F[ib, jb] - B[ib, jb]], 0))
            v = m - centro
            self.faccia(q, mat_bordo, fuori=v - (v @ sp) * sp)

    def piatto(self, centro, asse, r, profondita, spessore, mat_fronte, mat_retro, n=8):
        """Antenna a piatto: cono concavo davanti, cono convesso dietro, bordo comune. `asse` = puntamento."""
        c, a = np.asarray(centro, float), _unita(asse)
        bordo = self.anello(c, a, r, n, 0.5)
        fondo = c - a * profondita
        dorso = c - a * (profondita + spessore)
        stella = (fondo + dorso) / 2
        for k in range(n):
            p, q = bordo[k], bordo[(k + 1) % n]
            for apice, mat in ((fondo, mat_fronte), (dorso, mat_retro)):
                tri = np.array([apice, p, q])
                self.faccia(tri, mat, fuori=tri.mean(0) - stella)

    # --- esportazione ---
    def _mimetica(self, c):
        rng = np.random.default_rng(self.seme + 1986)
        t = 0.0
        for peso, lam in ((1.0, 4.2), (0.7, 2.6)):
            k = rng.normal(size=3) * np.array([1.0, 1.0, 0.6])
            k = k / np.linalg.norm(k) * 2 * math.pi / lam
            t += peso * math.sin(k @ c + rng.uniform(0, 2 * math.pi))
        return "nero" if t < -0.95 else ("marrone" if t < 0.15 else "verde")

    def dati(self):
        """Vertici saldati, facce, materiali e parti, col modello centrato (origine al suolo, centro dell'ingombro)."""
        tutti = np.concatenate([p for p, _, _ in self.facce])
        lo, hi = tutti.min(0), tutti.max(0)
        sposta = np.array([-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2] - self.interrato])
        vertici, chiavi, facce, mats, pile = [], {}, [], [], []
        for p, mat, pila in self.facce:
            q = np.round(p + sposta, 3) + 0.0
            idx = []
            for v in q:
                k = (tuple(v), pila)
                if k not in chiavi:
                    chiavi[k] = len(vertici)
                    vertici.append(v)
                idx.append(chiavi[k])
            facce.append(idx)
            mats.append(self._mimetica(q.mean(0)) if mat == MIMETICA else mat)
            pile.append(pila)
        parti = []
        for pt in self.parti:
            dentro = [i for i, pila in enumerate(pile) if pila[:len(pt["pila"])] == pt["pila"]]
            a, b = min(dentro), max(dentro)
            if dentro != list(range(a, b + 1)):
                raise ValueError(f"{self.nome}: la parte «{pt['nome']}» non ha facce contigue")
            parti.append(dict(nome=pt["nome"], perno=np.round(pt["perno"] + sposta, 3) + 0.0,
                              asse=np.round(pt["asse"], 4) + 0.0, facce=(a, b), giri_min=pt["giri_min"], nascosta=pt.get("nascosta", False)))
        vertici = np.array(vertici)
        dim = vertici.max(0) - vertici.min(0)
        usati = sorted(set(mats))
        return dict(vertici=vertici, facce=facce, mats=mats, parti=parti, dim=dim,
                    materiali={k: self.materiali[k] for k in usati})

    def toml(self, commento=""):
        d = self.dati()

        def tripla(v):
            return "[" + ", ".join(num(c) for c in v) + "]"

        r = [f"# {commento}" if commento else None,
             "# generato da tools/modelli/costruisci.py: non modificare a mano",
             f"# {len(d['facce'])} facce, {len(d['vertici'])} vertici",
             f'nome = "{self.nome}"', f'categoria = "{self.categoria}"', "fonti = ["]
        r = [x for x in r if x is not None]
        r += [f'    "{f}",' for f in self.fonti] + ["]", f"dimensioni_m = {tripla(d['dim'])}", "", "[materiali]"]
        for k, (rampa, g) in sorted(d["materiali"].items()):
            r.append(f'{_chiave(k)} = ["{rampa}", {g}]')
        r += ["", "[geometria]", "vertici = ["]
        r += [f"    {tripla(v)}," for v in d["vertici"]]
        r += ["]", "facce = ["]
        r += ["    [" + ", ".join(str(i) for i in f) + "]," for f in d["facce"]]
        r += ["]", "materiali_facce = ["]
        for k in range(0, len(d["mats"]), 8):
            r.append("    " + " ".join(f'"{m}",' for m in d["mats"][k:k + 8]))
        r.append("]")
        for pt in d["parti"]:
            r += ["", "[[parti]]", f'nome = "{pt["nome"]}"', f"perno = {tripla(pt['perno'])}",
                  f"asse = {tripla(pt['asse'])}", f"facce = [{pt['facce'][0]}, {pt['facce'][1]}]",
                  f"giri_min = {pt['giri_min']:.1f}"]
            if pt["nascosta"]:
                r.append("nascosta = true")
        return "\n".join(r) + "\n", d


def num(x):
    """Numero TOML al millimetro, senza zeri inutili e senza «-0.0»."""
    s = f"{x:.3f}".rstrip("0")
    s = s + "0" if s.endswith(".") else s
    return "0.0" if s == "-0.0" else s


def _chiave(k):
    return k if all(c.isalnum() or c in "_-" for c in k) else f'"{k}"'
