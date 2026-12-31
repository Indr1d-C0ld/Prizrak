"""La cisterna del rifornimento in volo (nodo 90; docs/11 §4.1, R1-A): il Su-24M del modello di famiglia (u322) col contenitore UPAZ
all'ottavo punto, sotto la fusoliera, e la sua finestra di coda (da dove esce il tubo). Le facce del Su-24 restano quelle del modello di
famiglia; il contenitore è un prisma ottagonale con l'ogiva davanti e la coda tronca, scura. Misure STIMA [B]: circa 5,8 m e 0,6 m di
diametro (dossier 34 §3.1 non dà il diametro). Il tubo, il cestello e le tre luci sono oggetti del mondo (nodo 90.1), non del modello.

Uso, dalla radice del progetto:  python3 -I tools/modelli/unita/cisterna_upaz.py   la rifà e la confronta con data/modelli/unita/u322_su_24m_upaz.toml; non scrive
  --scrivi unita/u322_su_24m_upaz   la scrive, col suo [corpo] (è nel mondo: ci vuole anche --anche-congelati);  --uscita CARTELLA   altrove
La controlla e la scrive anche costruisci_unita.py, con tutte le altre. La massa sta in masse/aerei.json.
"""
import math
import os
import sys
import tomllib

QUI = os.path.dirname(os.path.abspath(__file__))
RADICE = os.path.dirname(os.path.dirname(os.path.dirname(QUI)))
sys.path.insert(0, os.path.dirname(QUI))

import registro  # noqa: E402

import numpy as np  # noqa: E402
from forme import Modello  # noqa: E402

NOME = "unita/u322_su_24m_upaz"


def testo():
    sorgente = os.path.join(RADICE, "data", "modelli", "unita", "u322_su_24_su_24m.toml")
    with open(sorgente, "rb") as f:
        s = tomllib.load(f)
    g = s["geometria"]
    V = np.asarray(g["vertici"], float)
    materiali = {k: tuple(v) for k, v in s["materiali"].items()}
    materiali["contenitore"] = ("grigio chiaro", 11)
    materiali["finestra_coda"] = ("grigio scuro", 2)
    m = Modello("Su-24M con UPAZ (cisterna)", "velivolo",
                ["il Su-24, Su-24M di famiglia (unita/u322_su_24_su_24m), uguale faccia per faccia",
                 "il contenitore UPAZ sotto la fusoliera: dossier 34 §2.3 e §3.1 [M]; misure e forma STIMA [B]"], materiali)
    for f, mat in zip(g["facce"], g["materiali_facce"]):
        m.faccia(V[f], mat)
    # il contenitore: da x −3,0 (coda) a +2,8 (ogiva), sull'asse, appeso 5 cm sotto il ventre (z 0,27 nel modello di famiglia)
    r, zc, n = 0.30, 0.27 - 0.05 - 0.30, 8
    anello = lambda x, rr: [(x, rr * math.cos(2 * math.pi * (k + 0.5) / n), zc + rr * math.sin(2 * math.pi * (k + 0.5) / n)) for k in range(n)]
    A, B, C = anello(-3.0, r * 0.85), anello(-2.6, r), anello(2.0, r)
    punta = (2.8, 0.0, zc)
    corpo = np.array(A + B + C + [punta])
    m.solido(corpo, lambda nn, c: "finestra_coda" if nn[0] < -0.9 else "contenitore")
    return m.toml()[0]


if __name__ == "__main__":
    sys.exit(registro.esegui(registro.opzioni(__doc__), {NOME: testo}, None))
