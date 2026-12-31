#!/usr/bin/env python3
"""Massa e volume di ogni corpo: il blocco [corpo] dei modelli di data/modelli, per il modello di danno.

Il volume viene dalla geometria: la somma dei solidi chiusi del modello, anche per materiale. Dove i solidi si compenetrano conta due volte: è per difetto di modello, non si corregge.
La massa viene da tools/modelli/masse/*.json: una lista di {"modello", "massa_kg" oppure "densita_kg_m3", "massa_max_kg" (facoltativa), "nota", "fonte" oppure "stima", "conf"}.
Dal nodo 123 un generatore scrive il modello già col suo blocco (`con_corpo`): questo strumento serve a controllare i blocchi, o a rifarne uno dopo che una massa è cambiata.

Uso, dalla radice del progetto:
  python3 -I tools/modelli/corpi.py                 confronta ogni [corpo] con la geometria del suo file e con le masse; non scrive
  python3 -I tools/modelli/corpi.py --scrivi NOME   rifà il blocco di quel modello, e solo quello (se è già nel mondo ci vuole anche --anche-congelati)
  python3 -I tools/modelli/corpi.py --volumi f      una riga per modello in f, con nome e volume: serve a cercare le masse
"""
import functools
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


@functools.cache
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


def senza_corpo(testo):
    return re.sub(r"\[corpo\]\n.*?(?=\[materiali\])", "", testo, flags=re.S)


def con_corpo(nome, testo, tab):
    """Il testo di un modello col suo [corpo]. Senza la massa si ferma: un modello non esce mai senza."""
    if nome not in tab:
        raise LookupError(f"manca la massa: si aggiunge una riga per «{nome}» in tools/modelli/masse/*.json")
    testo = senza_corpo(testo)
    vol, per_mat, solidi = volumi(tomllib.loads(testo)["geometria"])
    return testo.replace("[materiali]", blocco(vol, per_mat, solidi, tab[nome]) + "[materiali]", 1)


def main():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import registro   # qui e non in testa: registro importa questo modulo
    o = registro.opzioni(__doc__, lambda p: p.add_argument("--volumi", metavar="FILE", help="scrive l'elenco dei volumi in FILE"))
    if o.volumi:
        with open(o.volumi, "w", encoding="utf-8") as f:
            for p in tutti():
                with open(p, "rb") as h:
                    t = tomllib.load(h)
                vol, _, solidi = volumi(t["geometria"])
                f.write(f"{nome_di(p)}\t{t.get('nome', '?')}\t{t.get('categoria', '?')}\t{'x'.join(str(d) for d in t.get('dimensioni_m', []))}\t{vol:.1f}\t{solidi}\n")
        return 0
    a_mano = {n for n, r in registro.dichiarati().items() if r["campo"] == "tutto"}
    ci_sono = [nome_di(p) for p in tutti()]
    # la sorgente, qui, è il file stesso senza il suo blocco
    esito = registro.esegui(o, {n: (lambda n=n: senza_corpo(registro.leggi(n))) for n in ci_sono if n not in a_mano}, None)
    sconosciuti = sorted(set(masse()) - set(ci_sono))
    for n in sconosciuti if not (o.nomi or o.scrivi or o.uscita) else ():
        print(f"DIVERSO     tools/modelli/masse: {n} ha una massa ma non c'è fra i modelli")
        esito = 1
    return esito


if __name__ == "__main__":
    sys.exit(main())
