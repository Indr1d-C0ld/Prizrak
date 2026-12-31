"""I modelli delle unità del teatro, data/modelli/unita/, da voci.json e forme_*.json: li rifà e li confronta coi file, campo per campo.

Uso, dalla radice del progetto:
  python3 -I tools/modelli/unita/costruisci_unita.py                      controlla tutto, in mezzo minuto o poco più; non scrive
  python3 -I tools/modelli/unita/costruisci_unita.py --scrivi unita/uNNN_nome    scrive quel modello, col suo [corpo]
  python3 -I tools/modelli/unita/costruisci_unita.py --uscita CARTELLA    li scrive tutti altrove
  --solo forme_x.json   soltanto le voci di quel file;  --conta   dice soltanto quante voci sono coperte
Le altre opzioni e le regole: tools/guardia.py e tools/modelli/registro.py. Come si aggiunge un modello: tools/modelli/README.md.
"""
import glob
import json
import os
import re
import sys
import unicodedata

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [QUI, os.path.join(QUI, ".."), os.path.join(QUI, "..", "..", "stile")]
import registro  # noqa: E402  (prima di numpy, che arriva con generatori)
import generatori as G  # noqa: E402


def nome_file(voce):
    """Il nome del file: dal titolo della voce, o dal suo campo `file` se il titolo è cambiato quando il modello era già nel mondo."""
    if voce.get("file"):
        return voce["file"]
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


def sorgenti(solo=None):
    """({nome: funzione che dà il testo senza [corpo]}, errori) delle voci di forme_*.json, più la cisterna."""
    import cisterna_upaz
    voci = carica(solo)
    file = [os.path.join(QUI, solo)] if solo else sorted(glob.glob(os.path.join(QUI, "forme_*.json")))
    fuori, visti, errori, esistenti = {}, {}, [], 0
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
                if registro.leggi(r["esistente"]) is None:
                    errori.append(f"id {i}: il modello esistente {r['esistente']} non c'è")
                esistenti += 1
                continue
            fuori["unita/" + nome_file(voci[i])] = lambda v=voci[i], r=r: G.costruisci(v, r).toml()[0]
    if not solo:
        fuori[cisterna_upaz.NOME] = cisterna_upaz.testo
        mancano = [i for i in voci if i not in visti]
        if mancano:
            print(f"voci senza forma {len(mancano)}: {mancano[:40]}")
    print(f"coperte {len(visti)} voci di {len(voci)} ({esistenti} con un modello che c'era già)")
    return fuori, errori


def main():
    def aggiungi(p):
        p.add_argument("--solo", metavar="FORME", help="un file forme_x.json")
        p.add_argument("--conta", action="store_true", help="dice quante voci sono coperte, e basta")
    o = registro.opzioni(__doc__, aggiungi)
    fuori, errori = sorgenti(o.solo)
    for e in errori:
        print("ERR", e)
    if errori or o.conta:
        return 1 if errori else 0
    return registro.esegui(o, fuori, None if o.solo else lambda p: p.startswith("modelli/unita/"))


if __name__ == "__main__":
    sys.exit(main())
