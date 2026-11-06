"""Fogli di rendering delle unità, uno per categoria e genere: ogni modello con la sua vista, in tavole/unita/.

Uso, dalla radice del progetto:  python3 -I tools/modelli/unita/fogli.py [--solo forme_x.json --uscita cartella]
--solo disegna soltanto le voci di quel file, in un foglio per genere, nella cartella data.
"""
import glob
import json
import os
import sys

from PIL import Image

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [QUI, os.path.join(QUI, ".."), os.path.join(QUI, "..", "..", "stile")]
import anteprime as A  # noqa: E402
import caratteri  # noqa: E402
import costruisci_unita as C  # noqa: E402

RADICE = os.path.abspath(os.path.join(QUI, "..", "..", ".."))
COLONNE, W, H = 6, 214, 160
PER_FOGLIO = 90   # oltre, il foglio si divide in pagine: nome_1, nome_2...


def main():
    args = sys.argv[1:]
    solo = args[args.index("--solo") + 1] if "--solo" in args else None
    voci = C.carica(solo)
    dati = {}
    for f in [os.path.join(QUI, solo)] if solo else sorted(glob.glob(os.path.join(QUI, "forme_*.json"))):
        for r in json.load(open(f, encoding="utf-8")):
            dati[r["id"]] = r
    f = caratteri.tutti()
    uscita = args[args.index("--uscita") + 1] if "--uscita" in args else os.path.join(RADICE, "tavole", "unita")
    os.makedirs(uscita, exist_ok=True)
    gruppi = {}
    for i, v in voci.items():
        if i in dati:
            gruppi.setdefault((v["categoria"], v["genere"]), []).append(i)
    errori = 0
    pagine = {}
    for (cat, gen), ids in gruppi.items():
        nome_f = (cat.split()[0] + "_" + gen.split()[0]).lower()
        n = (len(ids) + PER_FOGLIO - 1) // PER_FOGLIO
        for p in range(n):
            pagine[nome_f + (f"_{p + 1}" if n > 1 else "")] = ids[p * PER_FOGLIO:(p + 1) * PER_FOGLIO]
    for nome_f, ids in pagine.items():
        righe = (len(ids) + COLONNE - 1) // COLONNE
        foglio = Image.new("RGB", (COLONNE * W, righe * H), (16, 20, 28))
        for k, i in enumerate(ids):
            r = dati.get(i)
            if not r:
                continue
            nome = r["esistente"] if r.get("esistente") else os.path.join("unita", C.nome_file(voci[i]))
            percorso = os.path.join(RADICE, "data", "modelli", nome + ".toml")
            try:
                t = A.carica(percorso)
                tela, pal = A.tavola_modello(os.path.basename(nome), t, f)
                prov = os.path.join("/tmp", f"_foglio_{os.getpid()}.png")
                tela.salva(prov, pal, prov + ".2x.png")
                im = Image.open(prov).convert("RGB").crop((0, 0, 640, 300)).resize((W - 2, 100))
                piano = Image.open(prov).convert("RGB").crop((0, 300, 430, 480)).resize((W - 2, H - 102))
                foglio.paste(im, ((k % COLONNE) * W, (k // COLONNE) * H))
                foglio.paste(piano, ((k % COLONNE) * W, (k // COLONNE) * H + 100))
                os.remove(prov), os.remove(prov + ".2x.png")
            except Exception as e:
                errori += 1
                print("ERR", i, voci[i]["nome"][:40], type(e).__name__, str(e)[:70])
        foglio.save(os.path.join(uscita, nome_f + ".png"))
        print("foglio", nome_f, len(ids), flush=True)
    print("errori", errori)


if __name__ == "__main__":
    main()
