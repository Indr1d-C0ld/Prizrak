#!/usr/bin/env python3
"""La rete della carta di lavoro: autostrade, ferrovie principali e grandi fiumi del teatro, da OpenStreetMap, com'era nel 1986.

OSM è di oggi, e la sua cronologia parte dal 2007 (dossier 08 §1.5): il 1986 si ottiene togliendo ciò che si sa più recente.
- Ferrovie: `usage=main`, senza `highspeed=yes`: le nuove linee veloci aprono dal 1988 in poi (dossier 19 §3).
- Autostrade: solo i numeri in AUTOSTRADE_1986, a memoria e da verificare; dei tratti aperti dopo il 1986 di un numero che c'era già non si sa togliere tutto.
- Fiumi: non si spostano; solo quelli grandi, perché da lontano la griglia del suolo li spezza.

Dati © OpenStreetMap contributors, licenza ODbL: data/carta/rete.toml è un database derivato, sotto la stessa licenza.
Scarica una volta in data/grezzi/osm/ e riusa. Uso: python3 -I tools/carta/rete.py
"""
import json
import math
import os
import time
import urllib.error
import urllib.parse
import urllib.request

RADICE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
GREZZI = os.path.join(RADICE, "data", "grezzi", "osm")
USCITA = os.path.join(RADICE, "data", "carta", "rete.toml")
RIQUADRO = "48.95,7.35,52.25,12.45"
URL = "https://overpass-api.de/api/interpreter"

# RFT e RDT, 1986. Via A44 a est di Kassel, A71, A73 a nord di Erlangen, A38, A143 e A14 a nord di Halle: dopo il 1990 (conoscenza consolidata [B])
AUTOSTRADE_1986 = {"A 1", "A 2", "A 3", "A 4", "A 5", "A 6", "A 7", "A 8", "A 9", "A 14", "A 44", "A 45", "A 48", "A 60", "A 61", "A 63", "A 65", "A 66", "A 67", "A 70",
                   "A 81", "A 93", "A 40", "A 46", "A 661", "A 3;A 5", "A 5;A 3"}
# i tratti più recenti di un numero che c'era già: oltre questa longitudine o latitudine, via
ANCORA_NO = {"A 44": lambda la, lo: lo > 9.62, "A 14": lambda la, lo: la > 51.55,
             "A 66": lambda la, lo: lo > 9.37}   # nel 1986 da Hanau a Bad Soden-Salmünster (dossier 08 §4.4 [A])
FIUMI = "Rhein|Main|Mosel|Neckar|Weser|Werra|Fulda|Saale|Elbe|Lahn|Unstrut|Regnitz|Eder|Kinzig|Leine|Mulde|Weiße Elster|Altmühl|Nahe|Sieg|Ruhr"
RICHIESTE = {
    "autostrade": f'way["highway"="motorway"]({RIQUADRO});',
    "ferrovie": f'way["railway"="rail"]["usage"="main"]({RIQUADRO});',
    "fiumi": f'way["waterway"="river"]["name"~"^({FIUMI})$"]({RIQUADRO});',
}
LAT_C, R = 50.6, 6371000.0
SEMPLIFICA_M = {"autostrade": 150.0, "ferrovie": 150.0, "fiumi": 200.0}


def scarica(nome):
    percorso = os.path.join(GREZZI, nome + ".json")
    if os.path.exists(percorso):
        return percorso
    os.makedirs(GREZZI, exist_ok=True)
    q = f"[out:json][timeout:300];({RICHIESTE[nome]});out geom tags;"
    rich = urllib.request.Request(URL, data=urllib.parse.urlencode({"data": q}).encode(), headers={"User-Agent": "prizrak-carta/0.22"})
    for prova in range(6):
        try:
            with urllib.request.urlopen(rich, timeout=360) as r, open(percorso + ".tmp", "wb") as f:
                while b := r.read(1 << 20):
                    f.write(b)
            break
        except urllib.error.HTTPError as e:   # il servizio è condiviso: si riprova con calma, senza insistere
            if prova == 5 or e.code not in (429, 502, 503, 504):
                raise
            time.sleep(60)
    os.replace(percorso + ".tmp", percorso)
    return percorso


def metri(p):
    return (p[1] * math.cos(math.radians(LAT_C)) * math.pi / 180.0 * R, p[0] * math.pi / 180.0 * R)


def semplifica(punti, tol):
    # Douglas-Peucker, sui metri
    if len(punti) < 3:
        return punti
    m = [metri(p) for p in punti]
    tieni = [False] * len(punti)
    tieni[0] = tieni[-1] = True
    pila = [(0, len(punti) - 1)]
    while pila:
        a, b = pila.pop()
        ax, ay = m[a]
        bx, by = m[b]
        l = math.hypot(bx - ax, by - ay) or 1.0
        peggiore, dove = -1.0, -1
        for i in range(a + 1, b):
            d = abs((bx - ax) * (ay - m[i][1]) - (ax - m[i][0]) * (by - ay)) / l
            if d > peggiore:
                peggiore, dove = d, i
        if peggiore > tol:
            tieni[dove] = True
            pila += [(a, dove), (dove, b)]
    return [p for p, k in zip(punti, tieni) if k]


def unisci(tratti):
    # i tratti di OSM si fermano a ogni ponte: quelli che si toccano in punta diventano una linea sola
    capi = {}
    for i, t in enumerate(tratti):
        capi.setdefault(t[0], []).append(i)
    fatti = [False] * len(tratti)
    linee = []
    for i, t in enumerate(tratti):
        if fatti[i]:
            continue
        fatti[i] = True
        linea = list(t)
        while True:
            dopo = [j for j in capi.get(linea[-1], []) if not fatti[j]]
            if not dopo:
                break
            fatti[dopo[0]] = True
            linea += tratti[dopo[0]][1:]
        linee.append(linea)
    return linee


def main():
    righe = ["# generato da tools/carta/rete.py: non modificare a mano. Dati © OpenStreetMap contributors, licenza ODbL; il filtro del 1986 è nel programma.", ""]
    for nome in RICHIESTE:
        with open(scarica(nome), encoding="utf-8") as f:
            el = json.load(f)["elements"]
        tratti, scartati = [], 0
        for w in el:
            tag = w.get("tags", {})
            if nome == "ferrovie" and (tag.get("highspeed") == "yes" or tag.get("service")):
                scartati += 1
                continue
            if nome == "autostrade" and tag.get("ref", "").strip() not in AUTOSTRADE_1986:
                scartati += 1
                continue
            g = w.get("geometry")
            taglio = ANCORA_NO.get(tag.get("ref", "").strip())
            if g and taglio and taglio(g[0]["lat"], g[0]["lon"]):
                scartati += 1
                continue
            if g:
                tratti.append([(round(p["lat"], 5), round(p["lon"], 5)) for p in g])
        linee = [semplifica(l, SEMPLIFICA_M[nome]) for l in unisci(tratti)]
        linee = [l for l in linee if len(l) >= 2]
        print(f"{nome}: {len(el)} tratti, {scartati} scartati, {len(linee)} linee, {sum(len(l) for l in linee)} punti")
        for l in linee:
            righe += ["[[linea]]", f'genere = "{nome}"', "punti = [" + ", ".join(f"{a}, {o}" for a, o in l) + "]", ""]
    os.makedirs(os.path.dirname(USCITA), exist_ok=True)
    with open(USCITA, "w", encoding="utf-8") as f:
        f.write("\n".join(righe))
    print(USCITA, os.path.getsize(USCITA) // 1024, "KB")


if __name__ == "__main__":
    main()
