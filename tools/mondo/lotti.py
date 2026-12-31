#!/usr/bin/env python3
"""Controlla i lotti del mondo popolato (data/mondo/lotti/*.toml) contro lo strato 0, il catalogo, il terreno e le strade. NON SCRIVE NIENTE in data/.

Uso, dalla radice del progetto:
  python3 -I tools/mondo/lotti.py                          controlla tutti i lotti del gioco, uno contro l'altro
  python3 -I tools/mondo/lotti.py <file.toml> ...          controlla questi soli, contro quelli del gioco che vengono prima
  python3 -I tools/mondo/lotti.py --attorno LAT LON [M]    che cosa c'è già attorno a un punto: strato 0, catalogo, strade, pendenza, suolo
  python3 -I tools/mondo/lotti.py --pianta FILE.svg LAT LON [M]   la pianta di quel posto, coi lotti (il file deve stare fuori da data/)
  python3 -I tools/mondo/lotti.py --sha                    lo SHA-256 di ogni lotto e dello strato 0, per la prova dei file congelati

Errori (uscita 1): forma, uid o numeri doppi, modello mancante, 25 m o più, fuori dal teatro, fonti assenti, due oggetti che si compenetrano nello
stesso gradino, un pezzo dentro lo strato 0 o il catalogo, sulla carreggiata, sulla scarpata, nell'acqua, limiti di docs/16 §5.3.
Avvisi: un doppione dello stesso modello lì accanto, un oggetto in una cella di bosco fitto o di abitato, un oggetto che non c'è mai.
Le case generate dal motore non si vedono da qui (nascono da un seme, nel gioco): nelle celle abitate lo strumento avvisa, e lo dice la prova del motore.
"""
import glob
import hashlib
import math
import os
import re
import struct
import sys
import tomllib

QUI = os.path.dirname(os.path.abspath(__file__))
RADICE = os.path.dirname(os.path.dirname(QUI))
DATI = os.path.join(RADICE, "data")
LAT_C, LON_C, R = 50.6, 9.9, 6371000.0   # come tools/mondo/genera.py e Terreno::metri
COS_C = math.cos(math.radians(LAT_C))
OSTACOLO_MIN_M = 25.0
LARGHEZZA = {0: 28.0, 1: 9.0, 2: 6.0, 3: 7.0}   # m, come popolamento.cpp: autostrada, statale, secondaria, ferrovia
SUOLI = ["campi", "prati", "latifoglie", "conifere", "acqua", "abitato", "industria", "roccia"]   # Suolo di nucleo/terreno.hpp
GRADINI = ["guerra fredda", "crisi", "guerra limitata", "guerra convenzionale"]
MAX_LOTTO, MAX_VICINI, RAGGIO_VICINI = 300, 120, 1500.0   # docs/16 §5.3
PENDENZA_MAX = 0.12      # 12%: oltre, un mezzo fermo sta sulla scarpata (STIMA)
SCALINO_MAX = 1.0        # m fra gli angoli dell'ingombro e il centro: oltre, si vede sospeso o interrato (STIMA)
PIATTO_M = 0.5           # un piazzale più basso di così non si urta: i mezzi ci stanno sopra


def metri(lat, lon):
    return math.radians(lon - LON_C) * COS_C * R, math.radians(lat - LAT_C) * R


class Terreno:
    def __init__(self):
        with open(os.path.join(DATI, "terreno", "fulda", "quote.ter"), "rb") as f:
            b = f.read()
        self.c, self.r, self.lato = struct.unpack_from("<HHf", b, 4)
        _, _, self.x0, self.y0, self.scala, self.offset = struct.unpack_from("<ddffff", b, 12)
        self.q = memoryview(b)[44:].cast("H")
        with open(os.path.join(DATI, "terreno", "fulda", "suolo.ter"), "rb") as f:
            self.s = f.read()[8:]

    def dentro(self, x, y):
        return self.x0 <= x <= self.x0 + (self.c - 1) * self.lato and self.y0 - (self.r - 1) * self.lato <= y <= self.y0

    def quota(self, x, y):   # bilineare, senza le spianate delle piste
        u, v = (x - self.x0) / self.lato, (self.y0 - y) / self.lato
        i, j = min(max(int(u), 0), self.c - 2), min(max(int(v), 0), self.r - 2)
        a, b = u - i, v - j
        g = lambda ii, jj: self.q[jj * self.c + ii] * self.scala + self.offset
        return (g(i, j) * (1 - a) + g(i + 1, j) * a) * (1 - b) + (g(i, j + 1) * (1 - a) + g(i + 1, j + 1) * a) * b

    def suolo(self, x, y):
        i, j = round((x - self.x0) / self.lato), round((self.y0 - y) / self.lato)
        return self.s[min(max(j, 0), self.r - 1) * self.c + min(max(i, 0), self.c - 1)]


_dim = {}


def modello(nome):
    """(x0, x1, y0, y1, altezza, nome) dai vertici: l'asse x del modello è la sua prua. None se il file non c'è."""
    if nome not in _dim:
        p = os.path.join(DATI, "modelli", nome + ".toml")
        if not os.path.exists(p):
            _dim[nome] = None
        else:
            with open(p, "rb") as f:
                t = tomllib.load(f)
            v = t["geometria"]["vertici"]
            if v and not isinstance(v[0], list):
                v = [v[i:i + 3] for i in range(0, len(v), 3)]
            _dim[nome] = (min(p[0] for p in v), max(p[0] for p in v), min(p[1] for p in v), max(p[1] for p in v), max(p[2] for p in v), t.get("nome", nome))
    return _dim[nome]


_fac = {}


def _facce(nome):
    """Il riquadro di ogni faccia nel riferimento del modello: u0, u1, v0, v1, z0, z1."""
    if nome not in _fac:
        with open(os.path.join(DATI, "modelli", nome + ".toml"), "rb") as f:
            g = tomllib.load(f)["geometria"]
        v = g["vertici"]
        if v and not isinstance(v[0], list):
            v = [v[i:i + 3] for i in range(0, len(v), 3)]
        _fac[nome] = [tuple(f(v[i][k] for i in fc) for k in range(3) for f in (min, max)) for fc in g["facce"]]
    return _fac[nome]


class Pezzo:
    """Un corpo posato: l'ingombro è il rettangolo del modello, girato della sua prua (gradi dal nord, senso orario)."""

    def __init__(self, nome, x, y, prua, chi, presenza=None):
        self.nome, self.x, self.y, self.prua, self.chi, self.presenza = nome, x, y, prua, chi, presenza
        d = modello(nome)
        self.alto = d[4] if d else 0.0
        self.chiaro = d[5] if d else nome
        p = math.radians(prua)
        ax, ay = (math.sin(p), math.cos(p)), (-math.cos(p), math.sin(p))   # avanti; a sinistra
        self.assi = (ax, ay)
        self.angoli = [(x + ax[0] * u + ay[0] * v, y + ax[1] * u + ay[1] * v) for u, v in ((d[0], d[2]), (d[1], d[2]), (d[1], d[3]), (d[0], d[3]))] if d else [(x, y)] * 4
        self.raggio = max(math.hypot(a - x, b - y) for a, b in self.angoli)

    def entra(self, altro):
        """Quanto si compenetrano in pianta, in metri (assi separatori); 0 o meno se non si toccano."""
        if math.hypot(self.x - altro.x, self.y - altro.y) > self.raggio + altro.raggio:
            return 0.0
        meno = 1e9
        for ax in self.assi + altro.assi:
            a = [q[0] * ax[0] + q[1] * ax[1] for q in self.angoli]
            b = [q[0] * ax[0] + q[1] * ax[1] for q in altro.angoli]
            meno = min(meno, max(a) - min(b), max(b) - min(a))   # quanto bisogna spostarli per staccarli: vale anche per una faccia sottile tutta dentro
        return meno

    def facce_basse(self, alto):
        """I riquadri in pianta delle facce che un corpo alto così può toccare: niente soletta a terra, niente tetto più in alto di lui."""
        for u0, u1, v0, v1, z0, z1 in _facce(self.nome):
            if z1 > PIATTO_M and z0 < alto:
                f = Pezzo.__new__(Pezzo)
                (ax, ay), mu, mv = self.assi, (u0 + u1) / 2, (v0 + v1) / 2
                f.assi = self.assi
                f.x, f.y = self.x + ax[0] * mu + ay[0] * mv, self.y + ax[1] * mu + ay[1] * mv
                f.angoli = [(self.x + ax[0] * u + ay[0] * v, self.y + ax[1] * u + ay[1] * v) for u, v in ((u0, v0), (u1, v0), (u1, v1), (u0, v1))]
                f.raggio = math.hypot(u1 - u0, v1 - v0) / 2
                yield f

    def insieme(self, altro):
        """I gradini in cui possono esserci tutti e due."""
        a, b = self.presenza or [1] * 4, altro.presenza or [1] * 4
        return [g for g in range(4) if a[g] > 0 and b[g] > 0]


class Strato0:
    def __init__(self):
        with open(os.path.join(DATI, "mondo", "mondo.bin"), "rb") as f:
            b = f.read()
        p = 4
        n, = struct.unpack_from("<I", b, p)
        p += 4
        self.modelli = []
        for _ in range(n):
            l, = struct.unpack_from("<H", b, p)
            self.modelli.append(b[p + 2:p + 2 + l].decode())
            p += 2 + l
        n, = struct.unpack_from("<I", b, p)
        self.celle = {(c & 0xFFF, c >> 12 & 0xFFF): c >> 24 & 0xF for c, in struct.iter_unpack("<I", b[p + 4:p + 4 + 4 * n])}
        p += 4 + 4 * n
        n, = struct.unpack_from("<I", b, p)
        self.punti = [(m, q, x, y) for m, q, x, y in struct.iter_unpack("<HBxff", b[p + 4:p + 4 + 12 * n])]
        p += 4 + 12 * n
        n, = struct.unpack_from("<I", b, p)
        p += 4
        self.linee = []
        for _ in range(n):
            g, k = struct.unpack_from("<BxxxI", b, p)
            v = struct.unpack_from(f"<{2 * k}f", b, p + 8)
            self.linee.append((g & 15, v[::2], v[1::2]))
            p += 8 + 8 * k
        with open(os.path.join(DATI, "luoghi", "luoghi.toml"), "rb") as f:
            t = tomllib.load(f)
        self.catalogo = []
        for l in t["luogo"]:
            if not l.get("pianta"):
                continue
            cx, cy = metri(l["lat"], l["lon"])
            for e in t["piante"][l["pianta"]]["elementi"]:
                self.catalogo.append((e["modello"], cx + e.get("x", 0.0), cy + e.get("y", 0.0), l.get("prua", 0.0), l["nome"]))

    def vicini(self, x, y, raggio):
        v = [Pezzo(self.modelli[m], px, py, q * 360.0 / 256.0, "strato 0") for m, q, px, py in self.punti if abs(px - x) < raggio and abs(py - y) < raggio and math.hypot(px - x, py - y) < raggio]
        return v + [Pezzo(m, px, py, q, f"catalogo, {chi}") for m, px, py, q, chi in self.catalogo if math.hypot(px - x, py - y) < raggio]

    def tratti(self, x, y, raggio):
        for g, xs, ys in self.linee:
            if g > 3:
                continue
            for i in range(len(xs) - 1):
                if min(xs[i], xs[i + 1]) - raggio < x < max(xs[i], xs[i + 1]) + raggio and min(ys[i], ys[i + 1]) - raggio < y < max(ys[i], ys[i + 1]) + raggio:
                    yield g, (xs[i], ys[i]), (xs[i + 1], ys[i + 1])


def dal_segmento(p, a, b):
    ux, uy = b[0] - a[0], b[1] - a[1]
    n = ux * ux + uy * uy or 1.0
    t = min(max(((p[0] - a[0]) * ux + (p[1] - a[1]) * uy) / n, 0.0), 1.0)
    return math.hypot(a[0] + t * ux - p[0], a[1] + t * uy - p[1])


def versione(t):
    m = re.fullmatch(r"(\d+)\.(\d+)\.(\d+)", str(t))
    return tuple(int(v) for v in m.groups()) if m else None


def numero(v):
    return isinstance(v, (int, float)) and not isinstance(v, bool) and math.isfinite(v)


def leggi(percorso, errori):
    """Il lotto coi suoi pezzi; ogni cosa che non va finisce in errori col nome del file e dell'oggetto."""
    nome = os.path.basename(percorso)
    try:
        with open(percorso, "rb") as f:
            t = tomllib.load(f)
    except (OSError, tomllib.TOMLDecodeError, UnicodeDecodeError) as e:
        errori.append(f"{nome}: non si legge: {e}")
        return None
    lotto = {"file": nome, "numero": t.get("lotto"), "dalla": versione(t.get("dalla")), "pezzi": [], "lapidi": t.get("lapide", [])}
    if not isinstance(lotto["numero"], int) or not 1 <= lotto["numero"] <= 65535:
        errori.append(f"{nome}: `lotto` deve essere un numero da 1 a 65535")
    if not lotto["dalla"]:
        errori.append(f"{nome}: `dalla` deve essere la versione da cui il lotto esiste, come \"1.16.0\"")
    visti = {}
    for posto in t.get("posto", []):
        dove = posto.get("nome", "un posto senza nome")
        if not posto.get("fonti"):
            errori.append(f"{nome}, {dove}: mancano le fonti")
        if not posto.get("natura"):
            errori.append(f"{nome}, {dove}: manca la natura dei numeri (STIMA, PROPOSTA DI GIOCO, fonte)")
        for c in posto.get("cosa", []):
            uid, m = c.get("uid"), c.get("modello", "")
            chi = f"{nome}, {dove}, uid {uid} ({m})"
            if not isinstance(uid, int) or not 1 <= uid <= 0x7FFFFFFF:
                errori.append(f"{chi}: l'uid deve essere un numero da 1 in su")
            elif uid in visti:
                errori.append(f"{chi}: uid doppio, l'ha già {visti[uid]}")
            visti[uid] = m
            if c.get("parte") not in ("militare", "civile"):
                errori.append(f"{chi}: `parte` deve essere «militare» o «civile»")
            pr = c.get("presenza")
            if not isinstance(pr, list) or len(pr) != 4 or not all(numero(v) and 0 <= v <= 1 for v in pr):
                errori.append(f"{chi}: `presenza` vuole quattro numeri da 0 a 1, uno per gradino")
                pr = [1.0] * 4
            if not (numero(c.get("lat")) and numero(c.get("lon")) and numero(c.get("prua"))):
                errori.append(f"{chi}: mancano lat, lon o prua")
                continue
            d = modello(m) if m else None
            if d is None:
                errori.append(f"{chi}: il modello non c'è in data/modelli")
                continue
            if d[4] >= OSTACOLO_MIN_M:
                errori.append(f"{chi}: alto {d[4]:.1f} m; da {OSTACOLO_MIN_M:.0f} m in su un lotto non può")
            # la prua del gioco è di un byte: passi di 1,4°
            pz = Pezzo(m, *metri(c["lat"], c["lon"]), int(c["prua"] % 360 / 360 * 256 + 0.5) % 256 * 360 / 256, f"{nome} uid {uid}", pr)
            pz.dove, pz.uid, pz.testo = dove, uid, chi
            lotto["pezzi"].append(pz)
    return lotto


def controlla(lotti, controllati, ter, s0):
    errori, avvisi = [], []
    per_numero = {}
    for l in lotti:
        if l["numero"] in per_numero:
            errori.append(f"{l['file']}: il lotto {l['numero']} c'è già in {per_numero[l['numero']]}")
        per_numero[l["numero"]] = l["file"]
    tutti = [p for l in lotti for p in l["pezzi"]]
    for l in controllati:
        if len(l["pezzi"]) > MAX_LOTTO:
            errori.append(f"{l['file']}: {len(l['pezzi'])} oggetti, il limite è {MAX_LOTTO} (docs/16 §5.3)")
        for p in l["pezzi"]:
            if not ter.dentro(p.x, p.y):
                errori.append(f"{p.testo}: fuori dal teatro")
                continue
            n = sum(math.hypot(p.x - q.x, p.y - q.y) < RAGGIO_VICINI for q in tutti)
            if n > MAX_VICINI:
                errori.append(f"{p.testo}: {n} oggetti di lotto entro {RAGGIO_VICINI:.0f} m, il limite è {MAX_VICINI}")
            # il terreno: pendenza sul lato di una cella, scalino sotto l'ingombro
            z = ter.quota(p.x, p.y)
            pend = math.hypot(ter.quota(p.x + 45, p.y) - ter.quota(p.x - 45, p.y), ter.quota(p.x, p.y + 45) - ter.quota(p.x, p.y - 45)) / 90.0
            scal = max(abs(ter.quota(*a) - z) for a in p.angoli)
            if pend > PENDENZA_MAX or scal > SCALINO_MAX:
                errori.append(f"{p.testo}: sulla scarpata, pendenza {pend * 100:.0f}%, scalino {scal:.1f} m sotto l'ingombro")
            su = ter.suolo(p.x, p.y)
            if SUOLI[su] == "acqua":
                errori.append(f"{p.testo}: nell'acqua")
            if s0.celle.get((round((p.x + 179955.0) / 90.0), round((183465.0 - p.y) / 90.0))) is not None:
                avvisi.append(f"{p.testo}: in una cella abitata, dove il motore genera case: guardarlo nel gioco")
            for g, a, b in s0.tratti(p.x, p.y, p.raggio + 40.0):
                d = min(dal_segmento(q, a, b) for q in p.angoli + [(p.x, p.y)])
                if d < LARGHEZZA[g] / 2:
                    errori.append(f"{p.testo}: sulla {'ferrovia' if g == 3 else 'carreggiata'}, a {d:.1f} m dall'asse")
                    break
            for q in s0.vicini(p.x, p.y, p.raggio + 260.0):
                if q.alto > PIATTO_M and p.entra(q) > 0.0:
                    # il rettangolo di un pezzo d'insieme (una pensilina, un recinto) è più grande di ciò che c'è: si guarda faccia per faccia
                    e = max((p.entra(f) for f in q.facce_basse(p.alto)), default=0.0)
                    if e > 0.0:
                        errori.append(f"{p.testo}: entra per {e:.1f} m in «{q.chiaro}» ({q.chi})")
                    else:
                        avvisi.append(f"{p.testo}: sta dentro l'ingombro di «{q.chiaro}» ({q.chi}) senza toccarne le facce: guardarlo nel gioco")
                elif q.nome == p.nome and math.hypot(p.x - q.x, p.y - q.y) < 3.0 * max(p.raggio, 3.0):
                    avvisi.append(f"{p.testo}: un altro «{q.chiaro}» a {math.hypot(p.x - q.x, p.y - q.y):.0f} m ({q.chi})")
            for q in tutti:
                if q is p or (q in l["pezzi"] and q.uid < p.uid):
                    continue
                g = p.insieme(q)
                if not g or p.entra(q) <= 0.0:
                    continue
                reti = ["rete_mimetica" in z.nome for z in (p, q)]
                if reti[0] != reti[1]:   # sotto una rete ci sta il mezzo, è fatta per quello: ma non attraverso i suoi pali
                    r, sotto = (p, q) if reti[0] else (q, p)
                    if any(sotto.entra(f) > 0.0 for f in r.facce_basse(0.5)):
                        errori.append(f"{sotto.testo}: un palo di {r.testo} lo attraversa ({', '.join(GRADINI[k] for k in g)})")
                    continue
                errori.append(f"{p.testo}: entra in {q.testo} ({', '.join(GRADINI[k] for k in g)})")
            if not any(p.presenza):
                avvisi.append(f"{p.testo}: presenza zero a ogni gradino, non si vede mai")
        for lap in l["lapidi"]:
            if not lap.get("motivo"):
                errori.append(f"{l['file']}: una lapide senza `motivo`")
    return errori, avvisi


def file_del_gioco():
    return sorted(glob.glob(os.path.join(DATI, "mondo", "lotti", "*.toml")))


def attorno(lat, lon, raggio, ter, s0):
    x, y = metri(lat, lon)
    print(f"attorno a {lat}, {lon} (x {x:.0f}, y {y:.0f}), quota {ter.quota(x, y):.1f} m, suolo {SUOLI[ter.suolo(x, y)]}; est e nord in metri dal punto")
    for p in sorted(s0.vicini(x, y, raggio), key=lambda p: math.hypot(p.x - x, p.y - y)):
        print(f"  E {p.x - x:7.1f}  N {p.y - y:7.1f}  prua {p.prua:5.1f}  raggio {p.raggio:5.1f}  alto {p.alto:5.1f}  {p.chi:32s} {p.nome}")
    for g, a, b in s0.tratti(x, y, raggio):
        d = dal_segmento((x, y), a, b)
        if d < raggio:
            print(f"  strada genere {g}: da E {a[0] - x:.0f} N {a[1] - y:.0f} a E {b[0] - x:.0f} N {b[1] - y:.0f}, a {d:.0f} m")
    for dy in range(int(raggio) // 45 * 45, -int(raggio) - 1, -45):
        print("  " + " ".join(f"{ter.quota(x + dx, y + dy) - ter.quota(x, y):6.1f}/{ter.suolo(x + dx, y + dy)}" for dx in range(-int(raggio) // 45 * 45, int(raggio) + 1, 45)) + f"   N {dy}")


def pianta(uscita, lat, lon, raggio, s0, lotti):
    if os.path.abspath(uscita).startswith(os.path.join(RADICE, "data") + os.sep):
        raise SystemExit("la pianta va fuori da data/: questo strumento non ci scrive")
    x, y = metri(lat, lon)
    k = 480.0 / raggio
    pol = lambda p, c, extra="": f'<polygon points="{" ".join(f"{(a - x) * k + 480:.1f},{480 - (b - y) * k:.1f}" for a, b in p.angoli)}" fill="{c}" {extra}/>'
    o = ['<svg xmlns="http://www.w3.org/2000/svg" width="960" height="960" font-family="sans-serif" font-size="11"><rect width="960" height="960" fill="#e8e6d8"/>']
    for g, a, b in s0.tratti(x, y, raggio * 1.5):
        o.append(f'<line x1="{(a[0] - x) * k + 480:.1f}" y1="{480 - (a[1] - y) * k:.1f}" x2="{(b[0] - x) * k + 480:.1f}" y2="{480 - (b[1] - y) * k:.1f}" stroke="#b9a27a" stroke-width="{LARGHEZZA[g] * k:.1f}"/>')
    for p in s0.vicini(x, y, raggio * 1.5):
        o.append(pol(p, "#c9c9c9" if p.alto <= PIATTO_M else "#8a8f98", 'fill-opacity="0.8" stroke="#555"'))
    for l in lotti:
        for p in l["pezzi"]:
            if math.hypot(p.x - x, p.y - y) < raggio * 1.4:
                o.append(pol(p, "#2f7d32", 'fill-opacity="0.75" stroke="#000"') + f'<text x="{(p.x - x) * k + 486:.1f}" y="{476 - (p.y - y) * k:.1f}">{p.uid}: {"/".join(f"{v:g}" for v in p.presenza)}</text>')
    o.append(f'<line x1="20" y1="940" x2="{20 + 50 * k:.0f}" y2="940" stroke="#000" stroke-width="2"/><text x="20" y="934">50 m, nord in alto</text></svg>')
    with open(uscita, "w", encoding="utf-8") as f:
        f.write("\n".join(o))


def main():
    a = sys.argv[1:]
    if a and a[0] == "--sha":
        for f in [os.path.join(DATI, "mondo", n) for n in ("mondo.bin", "ostacoli.bin")] + file_del_gioco():
            with open(f, "rb") as h:
                print(hashlib.sha256(h.read()).hexdigest(), os.path.relpath(f, DATI))
        return 0
    if a and a[0].startswith("-") and a[0] not in ("--attorno", "--pianta"):
        print(__doc__)
        return 2
    ter, s0 = Terreno(), Strato0()
    if a and a[0] == "--attorno":
        attorno(float(a[1]), float(a[2]), float(a[3]) if len(a) > 3 else 200.0, ter, s0)
        return 0
    errori = []
    gioco = [l for l in (leggi(f, errori) for f in file_del_gioco()) if l]
    if a and a[0] == "--pianta":
        pianta(a[1], float(a[2]), float(a[3]), float(a[4]) if len(a) > 4 else 200.0, s0, gioco)
        return 0
    if a:
        errori = []
        reali = {os.path.realpath(f) for f in a}
        scelti = [l for l in (leggi(f, errori) for f in a) if l]
        altri = [l for f, l in zip(file_del_gioco(), gioco) if os.path.realpath(f) not in reali]
        lotti = altri + scelti
    else:
        scelti = lotti = gioco
    e, avvisi = controlla(lotti, scelti, ter, s0)
    errori += e
    for l in scelti:
        attesi = [sum(p.presenza[g] for p in l["pezzi"]) for g in range(4)]
        print(f"{l['file']}: lotto {l['numero']}, {len(l['pezzi'])} oggetti; in media " + ", ".join(f"{GRADINI[g]} {attesi[g]:.1f}" for g in range(4)))
    for t in avvisi:
        print("AVVISO  " + t)
    for t in errori:
        print("ERRORE  " + t)
    print("a posto" if not errori else f"{len(errori)} errori")
    return 1 if errori else 0


if __name__ == "__main__":
    sys.exit(main())
