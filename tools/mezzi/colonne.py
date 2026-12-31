#!/usr/bin/env python3
"""Le colonne in marcia del teatro di Fulda, all'inizio della guerra: chi va da dove a dove, lungo le autostrade e le statali di data/carta/rete.toml.

I reparti e le città sono quelli del catalogo (tools/luoghi/catalogo.py); le destinazioni, la composizione e gli orari sono PROPOSTA DI GIOCO, non storia: nessuno sa
come sarebbe andata. Velocità e intervalli da dossier 12 §2 (colonna aperta, 100 m e più di giorno; una ventina di mezzi per unità di marcia, FM 55-30 [M], non letto).

Uso, dalla radice del progetto:  python3 -I tools/mezzi/colonne.py   le rifà da data/grezzi/osm/ e le confronta; non scrive
  --scrivi scenari/colonne_fulda.toml   le scrive in data/;  --uscita CARTELLA   altrove;  --scarica   prende da OpenStreetMap i grezzi che mancano
"""
import heapq
import json
import math
import os
import sys

RADICE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(RADICE, "tools", "carta"))
import rete  # noqa: E402
import guardia  # noqa: E402  (la strada di tools/ la mette rete)

GREZZI = os.path.join(RADICE, "data", "grezzi", "osm")
LAT_S, LAT_N, LON_O, LON_E = 49.8, 51.3, 8.5, 11.8   # il pezzo di rete che serve alle colonne
LAT_C = 50.6
GIUNTA_M = 400.0    # i capi si giuntano qui: l'estratto non ha rampe

M1, M2, M113, M35 = "carro_m1", "cingolato_m2", "cingolato_m113", "m35_camion"
T72, BMP, URAL = "carro_t72", "cingolato_bmp", "camion_ural"
# nome, fazione, da (lat, lon), a (lat, lon), partenza in s dal decollo, km/h, intervallo in m, mezzi. Il primo mezzo è in testa
COLONNE = [
    ("Colonna della 3ª corazzata", "nato", (50.20, 9.19), (50.53, 9.68), 0, 35, 100, [M1] * 6 + [M2] * 6 + [M35] * 4),
    ("1° squadrone, 11° ACR", "nato", (50.56, 9.68), (50.72, 9.93), 60, 40, 80, [M1] * 4 + [M2] * 4 + [M113] * 2),
    ("2° squadrone, 11° ACR", "nato", (50.20, 10.08), (50.42, 10.28), 0, 40, 80, [M1] * 4 + [M2] * 4 + [M113] * 2),
    ("3° squadrone, 11° ACR", "nato", (50.87, 9.71), (50.85, 9.96), 120, 40, 80, [M1] * 4 + [M2] * 4 + [M113] * 2),
    ("Colonna dell'8ª di fanteria", "nato", (50.10, 8.90), (50.35, 9.52), 0, 35, 100, [M113] * 8 + [M1] * 4 + [M35] * 6),
    ("Colonna della 39ª motorizzata", "patto", (50.83, 10.73), (50.97, 10.32), 0, 35, 80, [T72] * 4 + [BMP] * 8 + [URAL] * 4),
    ("Colonna della 4ª motorizzata (RDT)", "patto", (50.98, 11.03), (50.97, 10.50), 30, 35, 80, [BMP] * 8 + [T72] * 4 + [URAL] * 4),
    ("Colonna della 79ª corazzata", "patto", (50.93, 11.59), (50.98, 11.33), 0, 35, 100, [T72] * 10 + [BMP] * 4 + [URAL] * 4),
]


def xy(la, lo):
    return (lo * math.cos(math.radians(LAT_C)) * 111194.9, la * 111194.9)


def grafo():
    """Dai tratti interi di OSM, non da quelli semplificati della carta, che perdono gli incroci. Due strade si toccano dove hanno un punto uguale; le rampe non le abbiamo,
    quindi i capi si giuntano al nodo più vicino entro GIUNTA_M."""
    tratti = []
    rete.RICHIESTE["secondarie"] = f'way["highway"="secondary"]({LAT_S},{LON_O},{LAT_N},{LON_E});'
    for genere, peso in (("autostrade", 0.7), ("statali", 1.0), ("secondarie", 1.3)):
        with open(rete.scarica(genere), encoding="utf-8") as f:
            for w in json.load(f)["elements"]:
                tag = w.get("tags", {})
                if genere == "autostrade" and tag.get("ref", "").strip() not in rete.AUTOSTRADE_1986:
                    continue
                g = w.get("geometry")
                if not g:
                    continue
                taglio = rete.ANCORA_NO.get(tag.get("ref", "").strip())
                if taglio and taglio(g[0]["lat"], g[0]["lon"]):
                    continue
                p = [(round(q["lat"], 5), round(q["lon"], 5)) for q in g]
                if all(LAT_S <= a <= LAT_N and LON_O <= o <= LON_E for a, o in p[:1]):
                    tratti.append((p, peso))
    # nodi: i punti condivisi e i capi; fra l'uno e l'altro un arco con la sua geometria
    conta = {}
    for p, _ in tratti:
        for q in p:
            conta[q] = conta.get(q, 0) + 1
    adj = {}
    for p, peso in tratti:
        inizio = 0
        for i in range(1, len(p)):
            if conta[p[i]] > 1 or i == len(p) - 1:
                pezzo = p[inizio:i + 1]
                d = sum(math.hypot(xy(*pezzo[k])[0] - xy(*pezzo[k - 1])[0], xy(*pezzo[k])[1] - xy(*pezzo[k - 1])[1]) for k in range(1, len(pezzo)))
                adj.setdefault(pezzo[0], []).append((pezzo[-1], d * peso, pezzo))
                adj.setdefault(pezzo[-1], []).append((pezzo[0], d * peso, pezzo[::-1]))
                inizio = i
    griglia = {}
    for q in adj:
        x, y = xy(*q)
        griglia.setdefault((int(x // GIUNTA_M), int(y // GIUNTA_M)), []).append(q)
    # giunte fra capi morti e nodi vicini
    capi = [q for q, a in adj.items() if len(a) == 1]
    for q in capi:
        x, y = xy(*q)
        cx, cy = int(x // GIUNTA_M), int(y // GIUNTA_M)
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                for v in griglia.get((cx + dx, cy + dy), ()):
                    if v != q:
                        vx, vy = xy(*v)
                        d = math.hypot(vx - x, vy - y)
                        if d < GIUNTA_M:
                            adj[q].append((v, d * 1.5, [q, v]))
                            adj[v].append((q, d * 1.5, [v, q]))
    # solo il pezzo connesso più grande: i frammenti sono strade che nell'estratto non arrivano da nessuna parte
    visti, meglio = set(), set()
    for q in adj:
        if q in visti:
            continue
        comp, pila = {q}, [q]
        while pila:
            for v, _, _ in adj[pila.pop()]:
                if v not in comp:
                    comp.add(v)
                    pila.append(v)
        visti |= comp
        if len(comp) > len(meglio):
            meglio = comp
    print(len(meglio), "nodi su", len(adj), "nel pezzo più grande")
    return {q: adj[q] for q in meglio}


def percorso(adj, da, a):
    def vicino(p):
        x, y = xy(*p)
        return min(adj, key=lambda q: math.hypot(xy(*q)[0] - x, xy(*q)[1] - y))

    s, t = vicino(da), vicino(a)
    dist, prec, coda = {s: 0.0}, {}, [(0.0, s)]
    while coda:
        d, u = heapq.heappop(coda)
        if u == t:
            break
        if d > dist[u]:
            continue
        for v, w, geo in adj[u]:
            if d + w < dist.get(v, 1e18):
                dist[v] = d + w
                prec[v] = (u, geo)
                heapq.heappush(coda, (d + w, v))
    if t not in dist:
        raise SystemExit(f"nessun percorso da {da} a {a}")
    pezzi, u = [], t
    while u != s:
        u, geo = prec[u]
        pezzi.append(geo)
    punti = []
    for geo in reversed(pezzi):
        punti += geo if not punti else geo[1:]
    return rete.semplifica(punti, 25.0)


def fai(cartella, nomi, _):
    adj = grafo()
    print(len(adj), "nodi")
    r = ["# generato da tools/mezzi/colonne.py: non modificare a mano. Reparti dal catalogo; destinazioni, composizione e orari PROPOSTA DI GIOCO; strade da OpenStreetMap, ODbL.", ""]
    for nome, faz, da, a, part, kmh, inter, mezzi in COLONNE:
        p = percorso(adj, da, a)
        lung = sum(math.hypot(xy(*p[i])[0] - xy(*p[i - 1])[0], xy(*p[i])[1] - xy(*p[i - 1])[1]) for i in range(1, len(p)))
        retta = math.hypot(xy(*da)[0] - xy(*a)[0], xy(*da)[1] - xy(*a)[1])
        print(f"{nome}: {len(p)} punti, {lung / 1000:.1f} km (in linea d'aria {retta / 1000:.1f}), {len(mezzi)} mezzi, {lung / 1000 / kmh * 60:.0f} min")
        r += ["[[colonna]]", f'nome = "{nome}"', f'fazione = "{faz}"', f"partenza_s = {part}", f"velocita_km_h = {kmh}", f"intervallo_m = {inter}",
              "mezzi = [" + ", ".join(f'"{m}"' for m in mezzi) + "]", "punti = [" + ", ".join(f"{la}, {lo}" for la, lo in p) + "]", ""]
    uscita = os.path.join(cartella, "scenari", "colonne_fulda.toml")
    os.makedirs(os.path.dirname(uscita), exist_ok=True)
    with open(uscita, "w", encoding="utf-8") as f:
        f.write("\n".join(r))
    print("colonne_fulda.toml,", os.path.getsize(uscita) // 1024, "KB")


if __name__ == "__main__":
    sys.exit(guardia.esegui(__doc__, ["scenari/colonne_fulda.toml"], fai, grezzi=[f"grezzi/osm/{n}.json" for n in ("autostrade", "statali", "secondarie")], rete=True))
