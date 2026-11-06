"""Controlla i modelli di data/modelli/ e i siti di data/siti/ secondo data/modelli/FORMATO.md.

Uso: python3 -I tools/modelli/verifica.py [radice del progetto] [file …]
Esce con 1 se trova errori. Legge solo i TOML, non la libreria che li genera.

Modelli:
- campi in cima (nome, categoria, fonti con la confidenza, dimensioni_m uguali all'ingombro, origine al suolo al
  centro dell'ingombro); materiali con una vernice o rampa che il motore conosce e il gradino nei limiti;
- indici dei vertici validi, nessun vertice ripetuto in una faccia, nessun vertice non usato, un materiale definito per
  faccia, al più 600 facce;
- facce piane, convesse, non degeneri (area, lati, vertici allineati);
- superficie chiusa e orientata: ogni lato orientato (a, b) ha il suo opposto (b, a) lo stesso numero di volte;
- normali verso fuori: col numero di avvolgimento della superficie, appena davanti a ogni faccia si è fuori dal
  solido della faccia (≥ 0) e appena dietro si è dentro (≥ 1);
- parti: intervallo di facce valido, parti disgiunte o annidate, asse unitario, giri_min ≥ 0, nessun vertice in comune
  con le facce fuori dalla parte, e ogni parte chiusa da sola.
Siti (le chiavi che legge engine/app/difesa.cpp): campi, modelli esistenti, ruoli, x e y dentro l'area, prua,
ingombri che non si sovrappongono.
"""
import math
import os
import sys
import tomllib
from collections import Counter

import numpy as np

# rampe e vernici della disposizione «12» note al motore (engine/grafica/src/modello.cpp)
RAMPE = {"bosco", "prato", "roccia", "neve", "acqua", "cemento", "grigio chiaro", "grigio-blu", "grigio scuro",
         "verde", "sabbia", "crema", "sabbia terreno"}
CATEGORIE = {"radar", "lanciatore", "veicolo", "generatore", "posto_comando", "struttura", "velivolo", "nave", "arma"}
MAX_FACCE = 600


class Esito:
    def __init__(self, nome):
        self.nome, self.errori, self.avvisi = nome, [], []

    def err(self, s):
        self.errori.append(s)

    def avv(self, s):
        self.avvisi.append(s)


def _newell(p):
    q = np.roll(p, -1, axis=0)
    return np.array([np.sum((p[:, 1] - q[:, 1]) * (p[:, 2] + q[:, 2])),
                     np.sum((p[:, 2] - q[:, 2]) * (p[:, 0] + q[:, 0])),
                     np.sum((p[:, 0] - q[:, 0]) * (p[:, 1] + q[:, 1]))])


def avvolgimento(punti, tri):
    """Numero di avvolgimento generalizzato (angolo solido, Van Oosterom e Strackee) di punti (P, 3)."""
    out = np.zeros(len(punti))
    for k in range(0, len(punti), 128):
        p = punti[k:k + 128, None, :]
        a, b, c = tri[None, :, 0] - p, tri[None, :, 1] - p, tri[None, :, 2] - p
        la, lb, lc = (np.linalg.norm(x, axis=2) for x in (a, b, c))
        num = np.einsum("ptk,ptk->pt", a, np.cross(b, c))
        den = (la * lb * lc + np.einsum("ptk,ptk->pt", a, b) * lc + np.einsum("ptk,ptk->pt", b, c) * la
               + np.einsum("ptk,ptk->pt", c, a) * lb)
        out[k:k + 128] = (2 * np.arctan2(num, den)).sum(1) / (4 * math.pi)
    return out


def _chiusa(facce, sel):
    lati = Counter()
    for i in sel:
        f = facce[i]
        for a, b in zip(f, f[1:] + f[:1]):
            lati[(a, b)] += 1
    return [(a, b) for (a, b), n in lati.items() if lati.get((b, a), 0) != n]


def verifica_modello(percorso):
    e = Esito(os.path.basename(percorso))
    try:
        with open(percorso, "rb") as fh:
            t = tomllib.load(fh)
    except Exception as ex:  # noqa: BLE001
        e.err(f"TOML non valido: {ex}")
        return e, None
    for k, tipo in (("nome", str), ("categoria", str), ("fonti", list), ("dimensioni_m", list)):
        if not isinstance(t.get(k), tipo):
            e.err(f"manca o è sbagliato «{k}»")
    if e.errori:
        return e, None
    if t["categoria"] not in CATEGORIE:
        e.err(f"categoria sconosciuta «{t['categoria']}»")
    if not t["fonti"] or not all(isinstance(f, str) for f in t["fonti"]):
        e.err("fonti vuote")
    elif not all(any(m in f for m in ("[A]", "[M]", "[B]", "STIMA")) for f in t["fonti"]):
        e.err("ogni fonte deve dire la confidenza ([A], [M], [B] o STIMA)")
    mats = t.get("materiali", {})
    for k, v in mats.items():
        if not (isinstance(v, list) and len(v) == 2 and isinstance(v[0], str) and isinstance(v[1], int)):
            e.err(f"materiale «{k}»: serve [vernice, gradino intero]")
        elif v[0] == "fisso":
            if not 0 <= v[1] <= 255:
                e.err(f"materiale «{k}»: indice fisso fuori da 0–255")
        elif v[0] not in RAMPE:
            e.err(f"materiale «{k}»: vernice sconosciuta «{v[0]}»")
        elif not 0 <= v[1] <= 15:
            e.err(f"materiale «{k}»: gradino fuori da 0–15")
    g = t.get("geometria", {})
    V = np.array(g.get("vertici", []), float)
    F = g.get("facce", [])
    M = g.get("materiali_facce", [])
    if V.ndim != 2 or V.shape[1:] != (3,) or not F:
        e.err("[geometria]: vertici o facce mancanti")
        return e, None
    nv = len(V)
    if len(F) > MAX_FACCE:
        e.err(f"{len(F)} facce: oltre il budget di {MAX_FACCE}")
    if len(M) != len(F):
        e.err("materiali_facce: serve un materiale per faccia")
    for m in set(M):
        if m not in mats:
            e.err(f"materiale non definito «{m}»")
    for m in mats:
        if m not in M:
            e.avv(f"materiale «{m}» definito ma non usato")
    usati = set()
    for i, f in enumerate(F):
        if len(f) < 3 or any((not isinstance(k, int)) or k < 0 or k >= nv for k in f):
            e.err(f"faccia {i}: indici non validi")
            return e, None
        if len(set(f)) != len(f):
            e.err(f"faccia {i}: vertice ripetuto")
        usati.update(f)
    if len(usati) != nv:
        e.err(f"{nv - len(usati)} vertici non usati")
    # forma delle facce
    normali, centri = [], []
    for i, f in enumerate(F):
        p = V[f]
        n = _newell(p)
        area = np.linalg.norm(n) / 2
        if area < 1e-4:
            e.err(f"faccia {i}: degenere (area {area:.2e} m²)")
            normali.append(np.zeros(3))
            centri.append(p.mean(0))
            continue
        n = n / (2 * area)
        c = p.mean(0)
        if np.abs((p - c) @ n).max() > 0.003:
            e.err(f"faccia {i}: non piana ({np.abs((p - c) @ n).max() * 1000:.1f} mm)")
        lati = np.roll(p, -1, axis=0) - p
        if np.linalg.norm(lati, axis=1).min() < 0.002:
            e.err(f"faccia {i}: un lato più corto di 2 mm")
        giri = np.cross(lati, np.roll(lati, -1, axis=0)) @ n
        sin = giri / (np.linalg.norm(lati, axis=1) * np.linalg.norm(np.roll(lati, -1, axis=0), axis=1) + 1e-12)
        if sin.min() < -1e-3:
            e.err(f"faccia {i}: non convessa")
        elif np.abs(sin).min() < 1e-3:
            e.err(f"faccia {i}: tre vertici allineati")
        normali.append(n)
        centri.append(c)
    normali, centri = np.array(normali), np.array(centri)
    # chiusura e orientamento
    aperti = _chiusa(F, range(len(F)))
    if aperti:
        e.err(f"superficie non chiusa o non orientata: {len(aperti)} lati senza opposto, es. {aperti[:3]}")
    tri = np.array([(V[f[0]], V[f[k]], V[f[k + 1]]) for f in F for k in range(1, len(f) - 1)])
    d = 0.002
    w_fuori = avvolgimento(centri + d * normali, tri)
    w_dentro = avvolgimento(centri - d * normali, tri)
    sbagliate = [i for i in range(len(F)) if w_fuori[i] < -0.5 or w_dentro[i] < 0.5]
    if sbagliate:
        e.err(f"{len(sbagliate)} facce con la normale verso dentro, es. {sbagliate[:6]}")
    # ingombro e origine
    lo, hi = V.min(0), V.max(0)
    dim = hi - lo
    if len(t["dimensioni_m"]) != 3 or np.abs(np.array(t["dimensioni_m"], float) - dim).max() > 0.02:
        e.err(f"dimensioni_m {t['dimensioni_m']} diverse dall'ingombro {np.round(dim, 3).tolist()}")
    if abs(lo[2]) > 0.005 or abs(lo[0] + hi[0]) > 0.01 or abs(lo[1] + hi[1]) > 0.01:
        e.err("l'origine non è al suolo al centro dell'ingombro")
    # parti
    parti = t.get("parti", [])
    intervalli = []
    for pt in parti:
        nome = pt.get("nome", "?")
        fa = pt.get("facce")
        if not (isinstance(fa, list) and len(fa) == 2 and 0 <= fa[0] <= fa[1] < len(F)):
            e.err(f"parte «{nome}»: intervallo di facce sbagliato")
            continue
        asse = np.array(pt.get("asse", [0, 0, 0]), float)
        if len(pt.get("perno", [])) != 3 or asse.shape != (3,) or abs(np.linalg.norm(asse) - 1) > 1e-3:
            e.err(f"parte «{nome}»: perno o asse sbagliati (l'asse va unitario)")
        if not isinstance(pt.get("giri_min"), (int, float)) or pt["giri_min"] < 0:
            e.err(f"parte «{nome}»: giri_min deve essere ≥ 0")
        a, b = fa
        dentro = set(range(a, b + 1))
        vd = {k for i in dentro for k in F[i]}
        vf = {k for i in range(len(F)) if i not in dentro for k in F[i]}
        if vd & vf:
            e.err(f"parte «{nome}»: {len(vd & vf)} vertici in comune con le facce fuori dalla parte")
        if _chiusa(F, sorted(dentro)):
            e.err(f"parte «{nome}»: non è chiusa da sola")
        for (na, a2, b2) in intervalli:
            disgiunte = b < a2 or b2 < a
            annidate = (a2 <= a and b <= b2) or (a <= a2 and b2 <= b)
            if not (disgiunte or annidate):
                e.err(f"parti «{na}» e «{nome}» si accavallano senza essere annidate")
        intervalli.append((nome, a, b))
    info = dict(facce=len(F), vertici=nv, dim=dim, parti=[(p.get("nome"), p.get("facce"), p.get("giri_min"))
                                                          for p in parti])
    return e, info


def verifica_sito(percorso, cartella_modelli):
    e = Esito(os.path.basename(percorso))
    try:
        with open(percorso, "rb") as fh:
            t = tomllib.load(fh)
    except Exception as ex:  # noqa: BLE001
        e.err(f"TOML non valido: {ex}")
        return e
    for k, tipo in (("nome", str), ("fonti", list), ("dimensioni_m", list), ("elementi", list)):
        if not isinstance(t.get(k), tipo):
            e.err(f"manca o è sbagliato «{k}»")
    if e.errori:
        return e
    if not all(any(m in f for m in ("[A]", "[M]", "[B]", "STIMA")) for f in t["fonti"]):
        e.err("ogni fonte deve dire la confidenza ([A], [M], [B] o STIMA)")
    mezza = np.array(t["dimensioni_m"], float) / 2
    impronte = []
    for i, el in enumerate(t["elementi"]):
        chi = f"elemento {i} ({el.get('ruolo', '?')})"
        num = (int, float)
        for k, tipo in (("modello", str), ("ruolo", str), ("x", num), ("y", num), ("prua", num)):
            if not isinstance(el.get(k), tipo):
                e.err(f"{chi}: manca o è sbagliato «{k}»")
        if any(not isinstance(el.get(k), tipo) for k, tipo in (("modello", str), ("x", num), ("y", num))):
            continue
        pm = os.path.join(cartella_modelli, el["modello"] + ".toml")
        if not os.path.exists(pm):
            e.err(f"{chi}: modello «{el['modello']}» inesistente")
            continue
        with open(pm, "rb") as fh:
            dim = tomllib.load(fh)["dimensioni_m"]
        x, y = el["x"], el["y"]
        if abs(x) > mezza[0] or abs(y) > mezza[1]:
            e.err(f"{chi}: fuori dall'area del sito")
        if not 0 <= el.get("prua", 0) < 360:
            e.err(f"{chi}: prua fuori da 0–360°")
        # le strutture (terrapieni) contengono il loro mezzo: si controllano solo tra loro
        r = 0.5 * math.hypot(dim[0], dim[1]) * 0.8
        impronte.append((chi, x, y, r, el["ruolo"] == "terrapieno"))
    for (ca, xa, ya, ra, sa), (cb, xb, yb, rb, sb) in ((p, q) for i, p in enumerate(impronte)
                                                         for q in impronte[i + 1:]):
        if sa == sb and math.hypot(xa - xb, ya - yb) < ra + rb:
            e.err(f"{ca} e {cb} si sovrappongono")
    return e


def main():
    args = sys.argv[1:]
    radice = args.pop(0) if args and os.path.isdir(args[0]) else "."
    cm, cs = os.path.join(radice, "data", "modelli"), os.path.join(radice, "data", "siti")
    modelli = args or sorted(os.path.join(cm, f) for f in os.listdir(cm) if f.endswith(".toml"))
    siti = [] if args else sorted(os.path.join(cs, f) for f in os.listdir(cs) if f.endswith(".toml")) \
        if os.path.isdir(cs) else []
    errori = 0
    for p in modelli:
        if "siti" in os.path.normpath(p).split(os.sep):
            siti.append(p)
            continue
        e, info = verifica_modello(p)
        stato = "OK " if not e.errori else "ERR"
        extra = (f"{info['facce']:4d} facce {info['vertici']:4d} vertici, "
                 f"{info['dim'][0]:.2f} × {info['dim'][1]:.2f} × {info['dim'][2]:.2f} m"
                 + "".join(f", parte {n} {f} a {g:g} giri/min" for n, f, g in info["parti"])) if info else ""
        print(f"{stato} {e.nome:28s} {extra}")
        for s in e.errori:
            print("     errore:", s)
        for s in e.avvisi:
            print("     avviso:", s)
        errori += len(e.errori)
    for p in siti:
        e = verifica_sito(p, cm)
        print(f"{'OK ' if not e.errori else 'ERR'} {e.nome}")
        for s in e.errori:
            print("     errore:", s)
        errori += len(e.errori)
    print(f"{errori} errori")
    sys.exit(1 if errori else 0)


if __name__ == "__main__":
    main()
