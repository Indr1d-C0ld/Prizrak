#!/usr/bin/env python3
"""La rete elettrica ad alta tensione del teatro: sottostazioni a 220 e 380 kV e gli elettrodotti che le uniscono, da OpenStreetMap.

OSM è di oggi (dossier 08 §1.5). Il 1986 si ottiene così, ed è un'approssimazione [B]:
- solo 220 e 380 kV: la dorsale, già in piedi negli anni Ottanta per lo più; quel che è nuovo e non è tolto qui resta un errore noto;
- nessun collegamento fra RFT e RDT: nel 1986 le due reti non erano unite (la prima linea è del 1995 [M]);
- la rete a 110 kV e la distribuzione non ci sono: una città prende dalle sottostazioni vicine (motore, `Luoghi`).

Dati © OpenStreetMap contributors, licenza ODbL: data/carta/rete_elettrica.toml è un database derivato, sotto la stessa licenza.
Uso, dalla radice del progetto:  python3 -I tools/carta/rete_elettrica.py   la rifà da data/grezzi/osm/ e la confronta; non scrive
  --scrivi carta/rete_elettrica.toml   la scrive in data/;  --uscita CARTELLA   altrove;  --scarica   prende da OpenStreetMap i grezzi che mancano
"""
import json
import math
import os
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

RADICE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(RADICE, "tools", "luoghi"))
sys.path.append(os.path.join(RADICE, "tools"))
import guardia  # noqa: E402

GREZZI = os.path.join(RADICE, "data", "grezzi", "osm")
RIQUADRO = "48.95,7.35,52.25,12.45"
URL = "https://overpass-api.de/api/interpreter"
TENSIONI = '"voltage"~"(^|;)(220000|380000)(;|$)"'
RICHIESTE = {
    "elettrodotti": f'way["power"="line"][{TENSIONI}]({RIQUADRO});',
    "sottostazioni": f'way["power"="substation"][{TENSIONI}]({RIQUADRO});relation["power"="substation"][{TENSIONI}]({RIQUADRO});',
}


def scarica(nome):
    percorso = os.path.join(GREZZI, nome + ".json")
    if os.path.exists(percorso):
        return percorso
    os.makedirs(GREZZI, exist_ok=True)
    q = f"[out:json][timeout:300];({RICHIESTE[nome]});out geom tags;"
    rich = urllib.request.Request(URL, data=urllib.parse.urlencode({"data": q}).encode(), headers={"User-Agent": "prizrak-carta"})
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


LAT_C = 50.6
R = 6371000.0


def piano(lat, lon):
    return (lon * math.cos(math.radians(LAT_C)) * math.pi / 180.0 * R, lat * math.pi / 180.0 * R)


def semplifica(punti, tol=800.0):
    """Douglas-Peucker: sulla carta non servono i tralicci uno per uno."""
    if len(punti) < 3:
        return punti
    (ax, ay), (bx, by) = piano(*punti[0]), piano(*punti[-1])
    lung = max(math.hypot(bx - ax, by - ay), 1.0)
    meglio, chi = -1.0, 0
    for i in range(1, len(punti) - 1):
        x, y = piano(*punti[i])
        d = abs((by - ay) * x - (bx - ax) * y + bx * ay - by * ax) / lung
        if d > meglio:
            meglio, chi = d, i
    if meglio <= tol:
        return [punti[0], punti[-1]]
    return semplifica(punti[: chi + 1], tol)[:-1] + semplifica(punti[chi:], tol)


def citta():
    """Le città del catalogo: danno il nome alle sottostazioni che non ce l'hanno e dicono da che parte stanno."""
    import tomllib
    with open(os.path.join(RADICE, "data", "luoghi", "luoghi.toml"), "rb") as f:
        d = tomllib.load(f)
    return [(v["nome"], v["lat"], v["lon"], v["fazione"]) for v in d["luogo"] if v["tipo"] == "citta"]


def nome_pulito(tag, vicino, usati):
    n = (tag.get("name") or "").strip()
    for via in ("Umspannwerk ", "UW ", "Umspannanlage ", "Schaltanlage ", "Schaltwerk ", "Station ", "Kraftwerk "):
        n = n.replace(via, "")
    for via in (" 380kV", " 380 kV", " 220kV", " 220 kV", " 380/110 kV", " 220/110 kV"):
        n = n.replace(via, "")
    n = n.strip(" -/")
    base = "Sottostazione di " + n if n and len(n) <= 24 else "Sottostazione presso " + vicino
    finale, k = base, 2
    while finale in usati:
        finale, k = f"{base} {k}", k + 1
    usati.add(finale)
    return finale


def fai(cartella, nomi, _):
    linee = json.load(open(scarica("elettrodotti"), encoding="utf-8"))["elements"]
    sotto = json.load(open(scarica("sottostazioni"), encoding="utf-8"))["elements"]
    cc = citta()
    nodi, usati = [], set()
    visti = []
    for e in sotto:
        b = e.get("bounds")
        if not b:
            continue
        la, lo = (b["minlat"] + b["maxlat"]) / 2, (b["minlon"] + b["maxlon"]) / 2
        x, y = piano(la, lo)
        if any(math.hypot(x - q[0], y - q[1]) < 1500.0 for q in visti):   # le due tensioni dello stesso impianto
            continue
        if not (48.95 <= la <= 52.25 and 7.35 <= lo <= 12.45):
            continue
        visti.append((x, y))
        c = min(cc, key=lambda q: math.hypot(*(a - b for a, b in zip(piano(q[1], q[2]), (x, y)))))
        kv = 380 if "380000" in e["tags"].get("voltage", "") else 220
        nodi.append(dict(nome=nome_pulito(e["tags"], c[0], usati), lat=round(la, 5), lon=round(lo, 5), kv=kv, lato=c[3], x=x, y=y))
    # il grafo dei tratti: gli estremi vicini si uniscono, e una sottostazione prende gli estremi che ha attorno
    estremi = []
    def gruppo(p):
        for i, q in enumerate(estremi):
            if math.hypot(p[0] - q[0], p[1] - q[1]) < 400.0:
                return i
        estremi.append(p)
        return len(estremi) - 1
    archi, tratti = {}, []
    for w in linee:
        g = w.get("geometry") or []
        if len(g) < 2:
            continue
        a = gruppo(piano(g[0]["lat"], g[0]["lon"]))
        b = gruppo(piano(g[-1]["lat"], g[-1]["lon"]))
        archi.setdefault(a, set()).add(b)
        archi.setdefault(b, set()).add(a)
        tratti.append([(p["lat"], p["lon"]) for p in g])
    a_nodo = {}
    for i, q in enumerate(estremi):
        d, chi = min(((math.hypot(q[0] - n["x"], q[1] - n["y"]), k) for k, n in enumerate(nodi)), default=(1e9, -1))
        if d < 1800.0:
            a_nodo[i] = chi
    # da ogni sottostazione lungo i tratti, fino alla prossima
    coppie = set()
    for i, n in a_nodo.items():
        vista, pila = {i}, [i]
        while pila:
            u = pila.pop()
            for v in archi.get(u, ()):
                if v in vista:
                    continue
                vista.add(v)
                if v in a_nodo:
                    if a_nodo[v] != n:
                        coppie.add((min(n, a_nodo[v]), max(n, a_nodo[v])))
                else:
                    pila.append(v)
    # RFT e RDT non erano unite
    lato = lambda n: "rdt" if nodi[n]["lato"].endswith("rdt") else "rft"
    tolte = {c for c in coppie if lato(c[0]) != lato(c[1])}
    coppie -= tolte
    # senza linee: la sottostazione non serve alla rete del gioco
    con_linee = {k for c in coppie for k in c}
    nuovo = {k: i for i, k in enumerate(sorted(con_linee))}
    # i tratti sulla carta: ognuno semplificato, via quelli a cavallo del confine
    def lato_punto(la, lo):
        c = min(cc, key=lambda q: (q[1] - la) ** 2 + ((q[2] - lo) * 0.63) ** 2)
        return "rdt" if c[3].endswith("rdt") else "rft"
    uscita = os.path.join(cartella, "carta", "rete_elettrica.toml")
    os.makedirs(os.path.dirname(uscita), exist_ok=True)
    with open(uscita, "w", encoding="utf-8") as f:
        f.write("# generato da tools/carta/rete_elettrica.py: non modificare a mano. Dati © OpenStreetMap contributors, licenza ODbL; il filtro del 1986 è approssimato: vedi lo strumento.\n")
        for k in sorted(con_linee):
            n = nodi[k]
            f.write(f'\n[[nodo]]\nnome = "{n["nome"]}"\nlat = {n["lat"]}\nlon = {n["lon"]}\nkv = {n["kv"]}\nlato = "{n["lato"]}"\n')
        for a, b in sorted(coppie):
            f.write(f"\n[[linea]]\na = {nuovo[a]}\nb = {nuovo[b]}\n")
        nt = 0
        for t in tratti:
            if lato_punto(*t[0]) != lato_punto(*t[-1]):
                continue
            p = semplifica(t)
            f.write("\n[[tratto]]\npunti = [" + ", ".join(f"{la:.5f}, {lo:.5f}" for la, lo in p) + "]\n")
            nt += 1
    print(len(nodi), "sottostazioni,", len(con_linee), "con linee;", len(coppie), "linee,", len(tolte), "tolte sul confine;", nt, "tratti;", os.path.getsize(uscita) // 1024, "kB")
    for k in sorted(con_linee)[:12]:
        print(" ", nodi[k]["nome"], nodi[k]["kv"], nodi[k]["lato"])
    # un controllo: quanti pezzi fa la rete
    padre = list(range(len(nodi)))
    def trova(x):
        while padre[x] != x:
            padre[x] = padre[padre[x]]
            x = padre[x]
        return x
    for a, b in coppie:
        padre[trova(a)] = trova(b)
    pezzi = {}
    for k in con_linee:
        pezzi[trova(k)] = pezzi.get(trova(k), 0) + 1
    print("pezzi:", sorted(pezzi.values(), reverse=True))


if __name__ == "__main__":
    sys.exit(guardia.esegui(__doc__, ["carta/rete_elettrica.toml"], fai, grezzi=[f"grezzi/osm/{n}.json" for n in RICHIESTE], rete=True))
