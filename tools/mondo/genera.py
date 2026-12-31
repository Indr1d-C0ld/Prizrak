#!/usr/bin/env python3
"""Popola tutto il teatro: rifà mondo.bin (ciò che si vede), ostacoli.bin (ciò che alto 25 m o più si urta) e traffico.toml.

Dalla 1.16.0 mondo.bin e ostacoli.bin sono CONGELATI: in data/ questo strumento non li scrive mai. Si aggiunge con un lotto (tools/mondo/README.md).
Uso, dalla radice del progetto:
  python3 -I tools/mondo/genera.py                                confronta traffico.toml, che è subito fatto; non scrive
  python3 -I tools/mondo/genera.py --scrivi mondo/traffico.toml   scrive quello solo
  python3 -I tools/mondo/genera.py --uscita CARTELLA              rifà tutto altrove, mondo.bin compreso: circa 6 minuti

Tre livelli, come propone il dossier 15 §16.1:
- celle abitate: classe CORINE 1990 e direzione della strada vicina, una riga per cella; le case le genera il motore con un seme per cella (data/mondo/ricette.toml);
- oggetti singoli: chiese, ciminiere, castelli, stazioni e simili da OSM; tralicci lungo le linee di data/carta/rete_elettrica.toml; paesi fuori dai poligoni CORINE;
  oggetti con nome (singoli.json), basi e confine (militare.json);
- strade: autostrade, statali e ferrovie filtrate al 1986 da data/carta/rete.toml; le secondarie di OSM come sono oggi.

OSM è di oggi: ciò che è più recente del 1986 si toglie per regola dove si sa (vedi le note qui sotto), il resto resta [B]. Dati © OpenStreetMap contributors, licenza ODbL,
e © EEA per CORINE. Scarica prima con tools/mondo/scarica_osm.py.
"""
import glob
import json
import math
import os
import random
import re
import struct
import sys
import tomllib

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage

QUI = os.path.dirname(os.path.abspath(__file__))
RADICE = os.path.dirname(os.path.dirname(QUI))
DATI = os.path.join(RADICE, "data")
sys.path.append(os.path.dirname(QUI))
import guardia  # noqa: E402

LAT_C, LON_C, R = 50.6, 9.9, 6371000.0
COS_C = math.cos(math.radians(LAT_C))
COLONNE, RIGHE, CELLA, X0, Y0 = 4000, 4078, 90.0, -179955.0, 183465.0
OSTACOLO_MIN_M = 25.0   # come in engine/app/luoghi.cpp
PASSO_TRALICCI_M = 380.0   # STIMA [B]: campata tipica delle linee a 220 e 380 kV
# Codici delle celle (data/mondo/ricette.toml). Le classi CORINE: dossier 15 §16.2
CODICI = {"111": 1, "112": 2, "121": 3, "122": 4, "123": 5, "131": 6, "132": 7, "133": 8, "141": 9, "142": 10}
GENERE = {"autostrade": 0, "statali": 1, "secondarie": 2, "ferrovie": 3, "fiumi": 4}   # + 16 se sta nella RDT


def metri(lat, lon):
    return math.radians(lon - LON_C) * COS_C * R, math.radians(lat - LAT_C) * R


def cella(x, y):
    return int(round((x - X0) / CELLA)), int(round((Y0 - y) / CELLA))


_esistenti = {}
for _f in glob.glob(os.path.join(QUI, "..", "modelli", "unita", "forme_*.json")):
    with open(_f, encoding="utf-8") as _h:
        for _r in json.load(_h):
            if _r.get("esistente"):
                _esistenti[_r["id"]] = _r["esistente"]


def uni(i):
    if i in _esistenti:
        return _esistenti[i]
    p = glob.glob(os.path.join(DATI, "modelli", "unita", f"u{i:03d}_*.toml"))
    if len(p) != 1:
        raise SystemExit(f"voce {i}: {len(p)} modelli")
    return "unita/" + os.path.basename(p[0])[:-5]


_dim = {}


def dimensioni(modello):
    if modello not in _dim:
        with open(os.path.join(DATI, "modelli", modello + ".toml"), "rb") as f:
            testa = f.read(4000).decode("utf-8", "ignore")
        m = re.search(r"dimensioni_m\s*=\s*\[([^\]]+)\]", testa)
        _dim[modello] = [float(v) for v in m.group(1).split(",")]
    return _dim[modello]


class Mondo:
    def __init__(self):
        self.modelli, self.punti, self.ostacoli, self.contati = [], [], [], {}

    def indice(self, modello):
        if modello not in self.modelli:
            self.modelli.append(modello)
        return self.modelli.index(modello)

    def metti(self, modello, x, y, prua, genere):
        self.punti.append((self.indice(modello), x, y, prua))
        self.contati[genere] = self.contati.get(genere, 0) + 1
        l, w, h = dimensioni(modello)
        if h >= OSTACOLO_MIN_M:
            self.ostacoli.append((x, y, math.hypot(l, w) / 2, h))


def semplifica(punti, tol):
    """Douglas-Peucker, senza ricorsione."""
    if len(punti) < 3:
        return punti
    tieni = [False] * len(punti)
    tieni[0] = tieni[-1] = True
    pila = [(0, len(punti) - 1)]
    while pila:
        a, b = pila.pop()
        ax, ay = punti[a]
        bx, by = punti[b]
        dx, dy = bx - ax, by - ay
        n = math.hypot(dx, dy) or 1.0
        peggio, dove = -1.0, -1
        for i in range(a + 1, b):
            d = abs((punti[i][0] - ax) * dy - (punti[i][1] - ay) * dx) / n
            if d > peggio:
                peggio, dove = d, i
        if peggio > tol:
            tieni[dove] = True
            pila += [(a, dove), (dove, b)]
    return [p for p, k in zip(punti, tieni) if k]


def maschera_rdt():
    """Il territorio della RDT e di quel che le sta a est, sulla griglia: il poligono chiuso dalla linea del confine verso est. None se il confine non c'è."""
    p = os.path.join(QUI, "militare.json")
    if not os.path.exists(p):
        return None
    with open(p, encoding="utf-8") as f:
        linea = json.load(f).get("confine", {}).get("linea")
    if not linea:
        return None
    q = [metri(la, lo) for la, lo in linea]
    q += [(X0 + COLONNE * CELLA * 2, q[-1][1]), (X0 + COLONNE * CELLA * 2, Y0 + 100000.0), (q[0][0], Y0 + 100000.0)]
    im = Image.new("1", (COLONNE, RIGHE), 0)
    ImageDraw.Draw(im).polygon([((x - X0) / CELLA, (Y0 - y) / CELLA) for x, y in q], fill=1)
    return np.asarray(im, dtype=bool)


def segna_lato(linee, rdt):
    """Il genere col 16 se la linea sta nella RDT, a giudicare dal suo punto di mezzo: il traffico è diverso."""
    if rdt is None:
        return linee
    fuori = []
    for g, p in linee:
        x, y = p[len(p) // 2]
        c, r = cella(x, y)
        fuori.append((g | 16 if 0 <= r < RIGHE and 0 <= c < COLONNE and rdt[r, c] else g, p))
    return fuori


def strade():
    """Le linee in metri, per genere: (genere, [(x, y), ...])."""
    fuori = []
    with open(os.path.join(DATI, "carta", "rete.toml"), "rb") as f:
        for ln in tomllib.load(f)["linea"]:
            if ln["genere"] in GENERE:
                p = ln["punti"]
                fuori.append((GENERE[ln["genere"]], [metri(p[i], p[i + 1]) for i in range(0, len(p) - 1, 2)]))
    with open(os.path.join(DATI, "grezzi", "osm", "secondarie.json"), encoding="utf-8") as f:
        for e in json.load(f)["elements"]:
            g = e.get("geometry") or []
            if len(g) >= 2:
                fuori.append((GENERE["secondarie"], semplifica([metri(q["lat"], q["lon"]) for q in g], 35.0)))
    return fuori


def classi_corine():
    """Il codice CORINE di ogni cella, sulla griglia del terreno; 0 dove la classe non interessa. Dal più grande al più piccolo, così un poligono dentro il buco di un altro resta."""
    poli = []
    for p in sorted(glob.glob(os.path.join(DATI, "grezzi", "clc1990_teatro", "*.json"))):
        with open(p, encoding="utf-8") as f:
            for ft in json.load(f).get("features", []):
                cod = str(ft["attributes"].get("code_90"))
                anelli = ft.get("geometry", {}).get("rings")
                if cod in CODICI and anelli:
                    xy = [[((metri(la, lo)[0] - X0) / CELLA + 0.5, (Y0 - metri(la, lo)[1]) / CELLA + 0.5) for lo, la in a] for a in anelli]
                    poli.append((abs(_area(xy[0])), CODICI[cod], xy))
    poli.sort(key=lambda t: -t[0])
    im = Image.new("L", (COLONNE, RIGHE), 0)
    d = ImageDraw.Draw(im)
    for _, cod, xy in poli:
        d.polygon(xy[0], fill=cod)
        for buco in xy[1:]:
            d.polygon(buco, fill=0)
    return np.asarray(im, dtype=np.uint8)


def _area(a):
    return sum(a[i][0] * a[(i + 1) % len(a)][1] - a[(i + 1) % len(a)][0] * a[i][1] for i in range(len(a))) / 2


def direzioni(linee):
    """Per ogni cella la direzione della strada più vicina, in 16 settori da 0 a 15 (mezzo giro basta: una casa guarda la strada dai due lati)."""
    im = Image.new("L", (COLONNE, RIGHE), 255)
    d = ImageDraw.Draw(im)
    for g in (GENERE["secondarie"], GENERE["statali"]):   # le statali sopra
        for gen, p in linee:
            if gen & 15 != g:
                continue
            for (ax, ay), (bx, by) in zip(p, p[1:]):
                s = int(((math.degrees(math.atan2(bx - ax, by - ay)) % 180.0) / 11.25)) % 16
                d.line([((ax - X0) / CELLA, (Y0 - ay) / CELLA), ((bx - X0) / CELLA, (Y0 - by) / CELLA)], fill=s, width=1)
    a = np.asarray(im, dtype=np.uint8)
    # il vicino più prossimo con la trasformata di distanza; le celle lontanissime hanno comunque un verso
    r, c = ndimage.distance_transform_edt(a == 255, return_distances=False, return_indices=True)
    return a[r, c]


def indice_strade(linee):
    """Dove passano le strade, a celle di 180 m: per spostare ciò che finirebbe sulla carreggiata."""
    idx = {}
    for g, p in linee:
        for (ax, ay), (bx, by) in zip(p, p[1:]):
            n = max(int(math.hypot(bx - ax, by - ay) / 90.0), 1)
            for k in range(n + 1):
                x, y = ax + (bx - ax) * k / n, ay + (by - ay) * k / n
                idx.setdefault((int(x // 180), int(y // 180)), set()).add((ax, ay, bx, by))
    return idx


def stacca(idx, x, y, margine):
    """Sposta di lato (x, y) se sta a meno di margine da una strada."""
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            for ax, ay, bx, by in idx.get((int(x // 180) + dx, int(y // 180) + dy), ()):
                ux, uy = bx - ax, by - ay
                n2 = ux * ux + uy * uy or 1.0
                t = max(0.0, min(1.0, ((x - ax) * ux + (y - ay) * uy) / n2))
                qx, qy = x - (ax + t * ux), y - (ay + t * uy)
                d = math.hypot(qx, qy)
                if d < margine:
                    if d < 0.5:
                        qx, qy, d = -uy, ux, math.sqrt(n2)
                    x, y = x + qx / d * (margine - min(d, margine)), y + qy / d * (margine - min(d, margine))
    return x, y


def zone_escluse():
    """Attorno a basi, centrali, piste e siti non si genera niente: lì il mondo è già fatto a mano. (x, y, raggio)."""
    with open(os.path.join(DATI, "luoghi", "luoghi.toml"), "rb") as f:
        lg = tomllib.load(f)["luogo"]
    z = []
    for l in lg:
        x, y = metri(l["lat"], l["lon"])
        if l.get("pista_m"):
            z.append((x, y, l["pista_m"] / 2 + 500.0))
        elif l.get("pianta"):
            z.append((x, y, 700.0))
        elif l["tipo"] in ("base", "radar", "sam"):
            z.append((x, y, 300.0))
    for p in glob.glob(os.path.join(DATI, "scenari", "*.toml")) + glob.glob(os.path.join(DATI, "missioni", "*.toml")):
        with open(p, encoding="utf-8") as f:
            s = f.read()
        for m in re.finditer(r"\blat\s*=\s*([\d.]+)\s*\n\s*lon\s*=\s*([\d.]+)", s):
            x, y = metri(float(m.group(1)), float(m.group(2)))
            z.append((x, y, 500.0))
    return z


def scarta(zone):
    griglia = {}
    for x, y, r in zone:
        n = int(r // 2000) + 1
        for a in range(-n, n + 1):
            for b in range(-n, n + 1):
                griglia.setdefault((int(x // 2000) + a, int(y // 2000) + b), []).append((x, y, r))
    return lambda x, y: any(math.hypot(x - a, y - b) < r for a, b, r in griglia.get((int(x // 2000), int(y // 2000)), ()))


def senza_luogo():
    """I reparti di militare.json che il catalogo dei luoghi non ha più: con uno solo di questi il mondo non si rifà (docs/16 §1.4)."""
    with open(os.path.join(QUI, "militare.json"), encoding="utf-8") as f:
        m = json.load(f)
    with open(os.path.join(DATI, "luoghi", "luoghi.toml"), "rb") as f:
        catalogo = {l["nome"] for l in tomllib.load(f)["luogo"]}
    solo_citta = set(m.get("avvisi", {}).get("posizione_solo_citta", {}).get("luoghi", []))
    return [n for n in m.get("assegna", {}) if n not in solo_citta and n not in catalogo]


def fai(cartella, nomi, _):
    uscita = os.path.join(cartella, "mondo")
    os.makedirs(uscita, exist_ok=True)
    if "mondo/traffico.toml" in nomi:
        scrivi_traffico(uscita)
    if not set(nomi) & set(CONGELATI):
        return
    if no := senza_luogo():
        raise SystemExit("mondo.bin non si rifà: militare.json nomina luoghi che il catalogo non ha più: " + ", ".join(no) + " (docs/16 §1.4)")
    casuale = random.Random(1986)
    with open(os.path.join(DATI, "terreno", "fulda", "suolo.ter"), "rb") as f:
        f.read(8)
        suolo = np.frombuffer(f.read(), dtype=np.uint8).reshape(RIGHE, COLONNE)
    linee = segna_lato(strade(), maschera_rdt())
    print("linee", len(linee), "punti", sum(len(p) for _, p in linee), flush=True)
    corine = classi_corine()
    verso = direzioni(linee)
    idx = indice_strade(linee)
    fuori = scarta(zone_escluse())
    mondo = Mondo()
    print("corine e direzioni fatte", flush=True)

    # Le celle: dove il terreno è abitato o industria. Il suolo decide (è quello che si vede), CORINE dice quale tessuto; dove non lo dice, il più comune
    abit = suolo == 5
    ind = suolo == 6
    cod = corine.copy()
    cod[abit & ~np.isin(corine, [1, 2, 9, 10])] = 2
    cod[ind & ~np.isin(corine, [3, 4, 5, 6, 7, 8])] = 3
    cod[~(abit | ind)] = 0
    r, c = np.nonzero(cod)
    celle = []
    for ri, ci in zip(r.tolist(), c.tolist()):
        x, y = X0 + ci * CELLA, Y0 - ri * CELLA
        if not fuori(x, y):
            celle.append((ri // 32, ci // 32, ci | ri << 12 | int(cod[ri, ci]) << 24 | int(verso[ri, ci]) << 28))
    celle.sort()
    print("celle", len(celle), flush=True)

    # Da OSM. Note sul 1986: chiese, castelli, mulini e pozzi sono vecchi; degli altri la data non si sa [B]. Niente pale eoliche, niente antenne basse, che oggi sono quasi tutte telefonia
    with open(os.path.join(DATI, "grezzi", "osm", "mondo_teatro.json"), encoding="utf-8") as f:
        osm = json.load(f)["elements"]
    for e in osm:
        t = e.get("tags", {})
        la, lo = (e["lat"], e["lon"]) if "lat" in e else (e.get("center", {}).get("lat"), e.get("center", {}).get("lon"))
        if la is None:
            continue
        x, y = metri(la, lo)
        col, rig = cella(x, y)
        if not (0 <= col < COLONNE and 0 <= rig < RIGHE) or fuori(x, y):
            continue
        s = int(suolo[rig, col])
        pr = float(verso[rig, col]) * 11.25
        alto = _altezza(t)
        if t.get("building") in ("church", "cathedral"):
            bav = la < 50.35 and lo > 9.3 and casuale.random() < 0.3   # la cipolla in Baviera: dossier 15 §17.1; la quota è STIMA
            mondo.metti(uni(1053 if bav else 548), x, y, pr, "chiese")
        elif t.get("man_made") == "chimney":
            if alto == 0 or alto >= 30:
                mondo.metti(uni(1112), x, y, 0.0, "ciminiere")
        elif t.get("man_made") == "water_tower":
            mondo.metti(uni(1115), x, y, 0.0, "torri dell'acqua")
        elif t.get("man_made") == "gasometer":
            if t.get("name") or t.get("building") == "gasometer":   # gli altri sono per lo più digestori e serbatoi di oggi
                mondo.metti(uni(1114), x, y, 0.0, "gasometri")
        elif t.get("man_made") == "windmill":
            mondo.metti(uni(1057), x, y, casuale.random() * 360.0, "mulini")
        elif t.get("man_made") == "watermill":
            mondo.metti(uni(1056), x, y, pr, "mulini")
        elif t.get("man_made") == "mineshaft":
            if t.get("headframe") == "yes":   # gli altri sono bocche di pozzo, spesso solo un segno sul terreno
                mondo.metti(uni(571), x, y, pr, "torri d'estrazione")
        elif t.get("man_made") in ("mast", "tower"):
            if not t.get("name") or s in (5, 6):   # senza nome o in città è quasi sempre di oggi, o un errore della mappa
                continue
            if alto >= 150:
                mondo.metti(uni(559), x, y, 0.0, "antenne")
            elif alto >= 60:
                mondo.metti(uni(1102), x, y, 0.0, "antenne")
        elif t.get("historic") == "castle" and t.get("name") and t.get("castle_type") != "motte":
            mondo.metti(uni(1054), x, y, casuale.random() * 360.0, "castelli")
        elif t.get("historic") == "ruins" and t.get("name") and t.get("ruins", "castle") == "castle":
            mondo.metti(uni(1055), x, y, casuale.random() * 360.0, "castelli")
        elif t.get("historic") == "monastery":
            mondo.metti(uni(548), x, y, pr, "chiese")
        elif t.get("railway") == "station":
            grande = "Hbf" in t.get("name", "") or "Hauptbahnhof" in t.get("name", "")
            mondo.metti(uni(1066 if grande else 1065), x, y, pr, "stazioni")
        elif t.get("amenity") == "hospital":
            mondo.metti(uni(1062), x, y, pr, "ospedali")
        elif t.get("leisure") == "stadium":
            mondo.metti(uni(1068), x, y, pr, "campi sportivi")
        elif "place" in t and s not in (5, 6, 4):
            # I paesi che CORINE non vede (sotto i 25 ha): case attorno al punto, con la densità del dossier 15 §16.4 ridotta alla metà per il costo di disegno
            quante = {"village": casuale.randint(10, 24), "hamlet": casuale.randint(3, 8), "isolated_dwelling": 1}.get(t["place"], 0)
            for k in range(quante):
                if t["place"] == "isolated_dwelling":
                    mondo.metti(uni(545), x, y, pr, "fattorie")
                    continue
                a, d = casuale.random() * math.tau, 15.0 + casuale.random() * (70.0 + 9.0 * quante)
                hx, hy = stacca(idx, x + math.sin(a) * d, y + math.cos(a) * d, 14.0)
                mod = casuale.choices([544, 543, 1051, 1052, 545], [50, 25, 10, 10, 5])[0]
                mondo.metti(uni(mod), hx, hy, pr + casuale.choice((0.0, 90.0)), "case dei paesi")

    # Fattorie isolate nei campi, gli Aussiedlerhöfe (dossier 15 §17.1): densità STIMA [B], con la direzione della strada; solo vicino a una strada
    rr, cc = np.nonzero(suolo == 0)
    for i in range(len(rr)):
        if casuale.random() < 1 / 900:
            x, y = X0 + int(cc[i]) * CELLA, Y0 - int(rr[i]) * CELLA
            if not fuori(x, y):
                hx, hy = stacca(idx, x, y, 25.0)
                mondo.metti(uni(545), hx, hy, float(verso[rr[i], cc[i]]) * 11.25, "fattorie")

    # I tralicci lungo le linee: passo costante e posizione lungo il tracciato, STIMA
    with open(os.path.join(DATI, "carta", "rete_elettrica.toml"), "rb") as f:
        tratti = tomllib.load(f).get("tratto", [])
    for tr in tratti:
        p = [metri(tr["punti"][i], tr["punti"][i + 1]) for i in range(0, len(tr["punti"]) - 1, 2)]
        resto = 0.0
        for (ax, ay), (bx, by) in zip(p, p[1:]):
            lung = math.hypot(bx - ax, by - ay)
            if lung < 1.0:
                continue
            prua = math.degrees(math.atan2(bx - ax, by - ay))
            d = resto
            while d < lung:
                x, y = ax + (bx - ax) * d / lung, ay + (by - ay) * d / lung
                mondo.metti(uni(552), x, y, prua, "tralicci")
                d += PASSO_TRALICCI_M
            resto = d - lung

    # Oggetti con nome. Dove il catalogo ha già una pianta (Point Alpha, Wasserkuppe, Brocken, Inselsberg, Borken) resta quella, perché è un bersaglio e si rompe
    with open(os.path.join(DATI, "luoghi", "luoghi.toml"), "rb") as f:
        piante = [metri(l["lat"], l["lon"]) for l in tomllib.load(f)["luogo"] if l.get("pianta")]
    mezzi_fermi(mondo, casuale, suolo, verso, fuori)
    singoli = os.path.join(QUI, "singoli.json")
    if os.path.exists(singoli):
        with open(singoli, encoding="utf-8") as f:
            for o in json.load(f):
                x, y = metri(o["lat"], o["lon"])
                if "Borken" in o["nome"] or any(math.hypot(x - a, y - b) < 500.0 for a, b in piante):
                    mondo.contati["oggetti con nome già in pianta"] = mondo.contati.get("oggetti con nome già in pianta", 0) + 1
                    continue
                mondo.metti(o["modello"], x, y, float(o.get("prua", 0.0)), "oggetti con nome")
    militare(mondo)

    scrivi(uscita, mondo, celle, linee)
    print("modelli", len(mondo.modelli), "punti", len(mondo.punti), "ostacoli", len(mondo.ostacoli))
    for k, v in sorted(mondo.contati.items()):
        print(f"  {k}: {v}")


def mezzi_fermi(mondo, casuale, suolo, verso, fuori):
    """Trattori nei campi, e quel che sta fermo sugli aeroporti e nelle basi. Chi c'è, per fazione e uso, è STIMA [B]: i tipi sono quelli dei dossier 11, 12, 13 e 14."""
    # il lavoro nei campi: una ogni 1500 celle (STIMA [B]); a ottobre si ara e si raccolgono le barbabietole (dossier 19 §9.2)
    rr, cc = np.nonzero(suolo == 0)
    for i in range(len(rr)):
        if casuale.random() < 1 / 1500:
            x, y = X0 + int(cc[i]) * CELLA, Y0 - int(rr[i]) * CELLA
            if not fuori(x, y):
                mondo.metti(uni(casuale.choice((3010, 3010, 3011, 3015, 3014))), x, y, float(verso[rr[i], cc[i]]) * 11.25, "trattori")
    with open(os.path.join(DATI, "luoghi", "luoghi.toml"), "rb") as f:
        lg = tomllib.load(f)["luogo"]
    for l in lg:
        cx, cy = metri(l["lat"], l["lon"])
        uso, faz = l.get("uso", ""), l.get("fazione", "")
        pr = float(l.get("pista_prua", 0.0))
        if l["tipo"] == "aeroporto" and l.get("pista_m"):
            if "elicotteri" in uso or "eliporto" in uso or "esercito USA" in uso:
                voci = [88, 90, 84, 99]
            elif "sovietic" in uso and "elicotteri" not in uso:
                voci = [313, 314, 325]
            elif "elicotteri sovietica" in uso:
                voci = [341, 342]
            elif "esercito tedesc" in uso:
                voci = [100, 90, 85]
            elif "USAF" in uso:
                voci = [3, 2, 1]
            elif "Luftwaffe" in uso:
                voci = [7, 3]
            elif "RAF" in uso:
                voci = [29, 7]
            elif "volo a vela" in uso or "aviazione generale" in uso or "aviosuperficie" in uso:
                voci = [460]
            elif "Interflug" in uso:
                voci = [450, 453]
            elif "civile" in uso:
                voci = [439, 440, 446]
            else:
                continue
            ux, uy = math.sin(math.radians(pr)), math.cos(math.radians(pr))
            quanti = min(int(l["pista_m"] / 180) + 2, 14)
            for k in range(quanti):
                a, b = (k - quanti / 2) * 85.0, 230.0 + 55.0 * (k % 2)   # sul piazzale di fianco alla pista, dal lato degli hangar
                mondo.metti(uni(casuale.choice(voci)), cx + ux * a + uy * b, cy + uy * a - ux * b, pr + 90.0, "aerei fermi")
        elif l["tipo"] == "base":
            voci = {"nato": [170, 174, 178, 133], "patto": [372, 379, 356]}.get(faz)
            if not voci:
                continue
            for k in range(12):
                mondo.metti(uni(casuale.choice(voci)), cx + 120.0 + (k % 4) * 14.0, cy - 140.0 - (k // 4) * 22.0, 90.0, "mezzi nelle basi")


def _altezza(t):
    try:
        return float(re.match(r"[\d.]+", t.get("height", "0")).group(0))
    except (AttributeError, ValueError):
        return 0.0


def militare(mondo):
    """Basi e confine da tools/mondo/militare.json."""
    p = os.path.join(QUI, "militare.json")
    if not os.path.exists(p):
        return
    with open(p, encoding="utf-8") as f:
        m = json.load(f)
    with open(os.path.join(DATI, "luoghi", "luoghi.toml"), "rb") as f:
        catalogo = {l["nome"]: l for l in tomllib.load(f)["luogo"]}
    # Di un reparto noto solo per la sua città non si mette niente nel mondo, come in Luoghi::carica: la base finirebbe dentro l'abitato
    solo_citta = set(m.get("avvisi", {}).get("posizione_solo_citta", {}).get("luoghi", []))
    voci = [(catalogo[n], fam) for n, fam in m.get("assegna", {}).items() if n not in solo_citta]
    voci += [(o, o["famiglia"]) for o in m.get("assegna_omonimi", [])]
    for l, fam in voci:
        cx, cy = metri(l["lat"], l["lon"])
        pr = float(l.get("pista_prua", 0.0))
        ux, uy = math.sin(math.radians(pr)), math.cos(math.radians(pr))
        for el in m["famiglie"][fam]["elementi"]:
            mondo.metti(el["modello"], cx + ux * el["x"] + uy * el["y"], cy + uy * el["x"] - ux * el["y"], pr + float(el.get("prua", 0.0)), "basi")
    conf = m.get("confine")
    if not conf:
        return
    linea = [metri(la, lo) for la, lo in conf["linea"]]
    segno = -1.0   # la linea va da nord a sud-est e la RDT sta a sinistra del verso (militare.json, convenzioni)
    griglia = {}
    for k, ((ax, ay), (bx, by)) in enumerate(zip(linea, linea[1:])):
        for t in range(int(math.hypot(bx - ax, by - ay) // 1000) + 2):
            q = min(t * 1000.0 / max(math.hypot(bx - ax, by - ay), 1.0), 1.0)
            griglia.setdefault((int((ax + (bx - ax) * q) // 3000), int((ay + (by - ay) * q) // 3000)), set()).add(k)

    def dal_lato_rdt(x, y, scarto):
        """Vero se il segmento più vicino vede il punto dal lato della RDT e abbastanza lontano."""
        meglio, lato = 1e18, 1.0
        for a in (-1, 0, 1):
            for b in (-1, 0, 1):
                for k in griglia.get((int(x // 3000) + a, int(y // 3000) + b), ()):
                    (ax, ay), (bx, by) = linea[k], linea[k + 1]
                    ux, uy = bx - ax, by - ay
                    n2 = ux * ux + uy * uy or 1.0
                    t = max(0.0, min(1.0, ((x - ax) * ux + (y - ay) * uy) / n2))
                    d = math.hypot(x - ax - t * ux, y - ay - t * uy)
                    if d < meglio:
                        meglio, lato = d, ((x - ax) * uy - (y - ay) * ux) * segno
        return lato > 0 and meglio > scarto * 0.5
    for el in conf.get("elementi", []):
        passo, scarto = float(el["passo_m"]), float(el.get("scarto_m", 0.0))
        resto = passo / 2
        for (ax, ay), (bx, by) in zip(linea, linea[1:]):
            lung = math.hypot(bx - ax, by - ay)
            if lung < 1.0:
                continue
            ux, uy = (bx - ax) / lung, (by - ay) / lung
            prua = math.degrees(math.atan2(ux, uy))
            d = resto
            while d < lung:
                x, y = ax + ux * d + uy * scarto * segno, ay + uy * d - ux * scarto * segno
                if scarto <= 0.0 or dal_lato_rdt(x, y, scarto):   # ai gomiti della linea lo scarto può passare dall'altra parte
                    mondo.metti(el["modello"], x, y, prua, "confine")
                d += passo
            resto = d - lung
    for v in conf.get("valichi", []):
        cx, cy = metri(v["lat"], v["lon"])
        for el in v.get("elementi", []):
            mondo.metti(el["modello"], cx + el["x"], cy + el["y"], float(el.get("prua", 0.0)), "confine")


def scrivi_traffico(uscita):
    """Chi gira sulle strade. Densità: traffico medio giornaliero STIMA [B] per classe di strada, col massimo orario del dossier 14 §2.4, per corsia. Il traffico vero del 1985 non si è trovato (lacuna del dossier)."""
    # genere, RDT, km/h, mezzi per km al massimo per verso, vagoni, voci con peso
    F = [
        (0, False, 125, 13.0, 0, [(476, 30), (477, 25), (478, 25), (486, 5), (492, 2)]),
        (0, False, 85, 3.0, 0, [(485, 90), (486, 10)]),
        (0, True, 90, 3.0, 0, [(479, 55), (480, 35), (487, 8), (488, 2)]),
        (1, False, 85, 4.0, 0, [(476, 30), (477, 20), (478, 25), (486, 8), (485, 12), (492, 3), (506, 2)]),
        (1, True, 70, 1.2, 0, [(479, 50), (480, 30), (487, 15), (488, 5)]),
        (2, False, 65, 1.0, 0, [(476, 30), (477, 15), (478, 25), (486, 8), (485, 8), (508, 8), (507, 3), (505, 1), (506, 2)]),
        (2, True, 55, 0.4, 0, [(479, 55), (480, 20), (487, 15), (488, 5), (508, 5)]),
        (3, False, 110, 0.08, 7, [(496, 40), (497, 60)]),
        (3, True, 80, 0.06, 7, [(499, 100)]),
        (4, False, 12, 0.3, 0, [(536, 100)]),
        (4, True, 12, 0.1, 0, [(536, 100)]),
    ]
    with open(os.path.join(uscita, "traffico.toml"), "w", encoding="utf-8") as f:
        f.write("# Chi gira sulle strade (tools/mondo/genera.py). genere: 0 autostrada, 1 statale, 2 secondaria, 3 ferrovia, 4 fiume. per_km: mezzi per km e per verso nell'ora di punta: STIMA [B]. Andamento orario e guerra: app/volo_tempo, dossier 14 §2.4 e §2.7.\n")
        for g, rdt, kmh, km, vag, voci in F:
            f.write(f"\n[[flusso]]\ngenere = {g}\nrdt = {'true' if rdt else 'false'}\nkm_h = {kmh}\nper_km = {km}\n")
            if vag:
                f.write(f'vagoni = {vag}\nvagone = "{uni(498)}"\n')
            f.write("voci = [\n")
            for i, w in voci:
                f.write(f'    ["{uni(i)}", {w}],\n')
            f.write("]\n")


def scrivi(uscita, mondo, celle, linee):
    with open(os.path.join(uscita, "mondo.bin"), "wb") as f:
        f.write(b"MON1")
        f.write(struct.pack("<I", len(mondo.modelli)))
        for m in mondo.modelli:
            b = m.encode()
            f.write(struct.pack("<H", len(b)) + b)
        f.write(struct.pack("<I", len(celle)))
        f.write(np.array([c[2] for c in celle], dtype="<u4").tobytes())
        f.write(struct.pack("<I", len(mondo.punti)))
        for m, x, y, pr in mondo.punti:
            f.write(struct.pack("<HBxff", m, int(round(pr % 360.0 / 360.0 * 256.0)) % 256, x, y))
        f.write(struct.pack("<I", len(linee)))
        for g, p in linee:
            f.write(struct.pack("<BxxxI", g, len(p)))
            f.write(np.array(p, dtype="<f4").tobytes())
    with open(os.path.join(uscita, "ostacoli.bin"), "wb") as f:
        f.write(b"OST1" + struct.pack("<I", len(mondo.ostacoli)))
        for x, y, r, h in mondo.ostacoli:
            f.write(struct.pack("<ffff", x, y, r, h))


PERCHE = "congelato dalla 1.16.0: rifarlo sposta su altri corpi i danni riportati nei nastri. Si aggiunge con un lotto, si toglie con una lapide (tools/mondo/README.md)"
CONGELATI = {"mondo/mondo.bin": PERCHE, "mondo/ostacoli.bin": PERCHE}


def grezzi(nomi):
    return ["grezzi/osm/mondo_teatro.json", "grezzi/osm/secondarie.json", "grezzi/clc1990_teatro"] if set(nomi) & set(CONGELATI) else []


if __name__ == "__main__":
    sys.exit(guardia.esegui(__doc__, ["mondo/traffico.toml", *CONGELATI], fai, lenti=CONGELATI, mai=CONGELATI, grezzi=grezzi))
