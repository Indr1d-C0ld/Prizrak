#!/usr/bin/env python3
"""Massa e volume di ogni corpo: scrive il blocco [corpo] in ogni modello di data/modelli, per il modello di danno.

Il volume viene dalla geometria: la somma dei solidi chiusi del modello, anche per materiale. Dove i solidi si compenetrano conta due volte: è per difetto di modello, non si corregge.
La massa viene da tools/modelli/masse/*.json: una lista di {"modello", "massa_kg" oppure "densita_kg_m3", "massa_max_kg" (facoltativa), "nota", "fonte" oppure "stima", "conf"}.
Un generatore che riscrive un modello cancella il blocco: si rilancia questo. Una prova del motore controlla che ci sia sempre.

Uso, dalla radice del progetto:
  python3 -I tools/modelli/corpi.py               scrive; errore se a un modello manca la massa
  python3 -I tools/modelli/corpi.py --volumi f    non scrive niente: una riga per modello in f, con nome e volume
"""
import glob
import json
import os
import re
import sys
import tomllib

RADICE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
MODELLI = os.path.join(RADICE, "data", "modelli")
MASSE = os.path.join(RADICE, "tools", "modelli", "masse")


def volumi(g):
    """Volume totale, per materiale, e numero dei solidi: un solido è un gruppo di facce che condividono vertici."""
    v, facce, mats = g["vertici"], g["facce"], g["materiali_facce"]
    padre = list(range(len(v)))

    def radice(i):
        while padre[i] != i:
            padre[i] = padre[padre[i]]
            i = padre[i]
        return i

    for fc in facce:
        for w in fc[1:]:
            padre[radice(w)] = radice(fc[0])
    solidi = {}
    for i, fc in enumerate(facce):
        solidi.setdefault(radice(fc[0]), []).append(i)
    tot, per_mat = 0.0, {}
    for lista in solidi.values():
        vol, aree = 0.0, {}
        for i in lista:
            fc = facce[i]
            a = v[fc[0]]
            for k in range(1, len(fc) - 1):
                b, c = v[fc[k]], v[fc[k + 1]]
                vol += (a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0])) / 6.0
                ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
                wx, wy, wz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
                ar = ((uy * wz - uz * wy) ** 2 + (uz * wx - ux * wz) ** 2 + (ux * wy - uy * wx) ** 2) ** 0.5
                aree[mats[i]] = aree.get(mats[i], 0.0) + ar
        vol = abs(vol)
        tot += vol
        m = max(aree, key=aree.get) if aree else "?"
        per_mat[m] = per_mat.get(m, 0.0) + vol
    return tot, per_mat, len(solidi)


def tutti():
    return sorted(glob.glob(os.path.join(MODELLI, "*.toml")) + glob.glob(os.path.join(MODELLI, "unita", "*.toml")))


def nome_di(p):
    return os.path.relpath(p, MODELLI)[:-5]


def masse():
    fuori = {}
    for f in sorted(glob.glob(os.path.join(MASSE, "*.json"))):
        with open(f, encoding="utf-8") as h:
            for r in json.load(h):
                if r["modello"] in fuori:
                    raise SystemExit(f"{r['modello']}: due masse, {fuori[r['modello']]['_file']} e {os.path.basename(f)}")
                r["_file"] = os.path.basename(f)
                fuori[r["modello"]] = r
    return fuori


def _testo(s):
    return json.dumps(s, ensure_ascii=False)


def blocco(vol, per_mat, solidi, r):
    massa = r["massa_kg"] if "massa_kg" in r else r["densita_kg_m3"] * vol
    righe = ["[corpo]", f"volume_m3 = {vol:.3f}", f"massa_kg = {float(massa):.1f}", f"solidi = {solidi}"]
    if "massa_max_kg" in r:
        righe.append(f"massa_max_kg = {float(r['massa_max_kg']):.1f}")
    if "densita_kg_m3" in r:
        righe.append(f"densita_kg_m3 = {float(r['densita_kg_m3']):.1f}")
    if r.get("nota"):
        righe.append(f"nota = {_testo(r['nota'])}")
    righe.append(f"fonte_massa = {_testo(r['fonte'] + ' [' + r['conf'] + ']')}" if r.get("fonte") else f"fonte_massa = {_testo('STIMA [B]: ' + r['stima'])}")
    righe += ["", "[corpo.volumi_m3]"]
    righe += [f"{m} = {v:.3f}" for m, v in sorted(per_mat.items())]
    return "\n".join(righe) + "\n\n"


def main():
    args = sys.argv[1:]
    if "--volumi" in args:
        with open(args[args.index("--volumi") + 1], "w", encoding="utf-8") as f:
            for p in tutti():
                with open(p, "rb") as h:
                    t = tomllib.load(h)
                vol, _, solidi = volumi(t["geometria"])
                f.write(f"{nome_di(p)}\t{t.get('nome', '?')}\t{t.get('categoria', '?')}\t{'x'.join(str(d) for d in t.get('dimensioni_m', []))}\t{vol:.1f}\t{solidi}\n")
        return
    tab = masse()
    mancano, scritti, usati = [], 0, set()
    for p in tutti():
        n = nome_di(p)
        with open(p, encoding="utf-8") as h:
            testo = h.read()
        t = tomllib.loads(testo)
        if n not in tab:
            mancano.append(n)
            continue
        usati.add(n)
        vol, per_mat, solidi = volumi(t["geometria"])
        nuovo = re.sub(r"\[corpo\]\n.*?(?=\[materiali\])", "", testo, flags=re.S)
        nuovo = nuovo.replace("[materiali]", blocco(vol, per_mat, solidi, tab[n]) + "[materiali]", 1)
        if nuovo != testo:
            with open(p, "w", encoding="utf-8") as h:
                h.write(nuovo)
        scritti += 1
    print(f"modelli con la massa: {scritti}; mancano {len(mancano)}; nomi sconosciuti {len(set(tab) - usati)}")
    for n in mancano[:40]:
        print("MANCA", n)
    for n in sorted(set(tab) - usati)[:40]:
        print("SCONOSCIUTO", n)
    sys.exit(1 if mancano or set(tab) - usati else 0)


if __name__ == "__main__":
    main()
