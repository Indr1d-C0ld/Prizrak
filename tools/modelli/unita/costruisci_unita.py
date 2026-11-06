"""Costruisce i modelli delle unità del teatro in data/modelli/unita/ da voci.json e forme_*.json, e li verifica.

Uso, dalla radice del progetto:
  python3 -I tools/modelli/unita/costruisci_unita.py [--solo forme_x.json] [--conta]
--solo costruisce e controlla un file; --conta dice soltanto quante voci sono coperte.
"""
import glob
import json
import os
import re
import sys
import unicodedata

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [QUI, os.path.join(QUI, ".."), os.path.join(QUI, "..", "..", "stile")]
import generatori as G  # noqa: E402

MAX_FACCE = 600


def nome_file(voce):
    s = unicodedata.normalize("NFKD", voce["nome"]).encode("ascii", "ignore").decode().lower()
    s = re.sub(r"[^a-z0-9]+", "_", s).strip("_")[:40].strip("_")
    return f"u{voce['id']:03d}_{s}"


def carica(solo=None):
    """Il censimento più le voci aggiunte, che stanno nel record stesso (`voce`) dei file forme_agg_*.json. Con solo, delle aggiunte legge soltanto quel file."""
    voci = {v["id"]: v for v in json.load(open(os.path.join(QUI, "voci.json"), encoding="utf-8"))}
    aggiunte = sorted(glob.glob(os.path.join(QUI, "forme_agg_*.json")))
    if solo:
        aggiunte = [f for f in aggiunte if os.path.basename(f) == os.path.basename(solo)]
    for f in aggiunte:
        for r in json.load(open(f, encoding="utf-8")):
            voci[r["id"]] = {**r["voce"], "id": r["id"]}
    return voci


def main():
    args = sys.argv[1:]
    solo = args[args.index("--solo") + 1] if "--solo" in args else None
    voci = carica(solo)
    file = [os.path.join(QUI, solo)] if solo else sorted(glob.glob(os.path.join(QUI, "forme_*.json")))
    uscita = os.path.join(QUI, "..", "..", "..", "data", "modelli", "unita")
    os.makedirs(uscita, exist_ok=True)
    visti, errori, esistenti, facce = {}, [], 0, 0
    for f in file:
        for r in json.load(open(f, encoding="utf-8")):
            i = r.get("id")
            if i not in voci:
                errori.append(f"{os.path.basename(f)}: id sconosciuto {i}")
                continue
            if i in visti:
                errori.append(f"id {i} due volte: {visti[i]} e {os.path.basename(f)}")
            visti[i] = os.path.basename(f)
            if r.get("esistente"):
                if not os.path.exists(os.path.join(QUI, "..", "..", "..", "data", "modelli", r["esistente"] + ".toml")):
                    errori.append(f"id {i}: il modello esistente {r['esistente']} non c'è")
                esistenti += 1
                continue
            if "--conta" in args:
                continue
            try:
                m = G.costruisci(voci[i], r)
                testo, d = m.toml()
                if len(d["facce"]) > MAX_FACCE:
                    errori.append(f"id {i} {voci[i]['nome']}: {len(d['facce'])} facce, troppe")
                facce += len(d["facce"])
                with open(os.path.join(uscita, nome_file(voci[i]) + ".toml"), "w", encoding="utf-8") as fh:
                    fh.write(testo)
            except Exception as e:  # una voce sbagliata non ferma le altre
                errori.append(f"id {i} {voci[i]['nome'][:40]}: {type(e).__name__}: {e}")
    print(f"coperte {len(visti)} voci di {len(voci)} ({esistenti} con un modello che c'era già); facce {facce}")
    if not solo:
        mancano = [i for i in voci if i not in visti]
        print("mancano", len(mancano), mancano[:40])
    for e in errori:
        print("ERR", e)
    sys.exit(1 if errori else 0)


if __name__ == "__main__":
    main()
