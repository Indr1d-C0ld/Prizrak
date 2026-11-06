#!/usr/bin/env python3
"""Gli oggetti del mondo da OpenStreetMap, per tutto il teatro. Scarica una volta in data/grezzi/osm/ e riusa.

Dati © OpenStreetMap contributors, licenza ODbL. Uso: python3 -I tools/mondo/scarica_osm.py
"""
import json
import os
import time
import urllib.parse
import urllib.request

RADICE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
USCITA = os.path.join(RADICE, "data", "grezzi", "osm", "mondo_teatro.json")
PEZZI = "mondo_teatro_pezzi"
LAT0, LAT1, LON0, LON1, N_LAT, N_LON = 48.95, 52.25, 7.35, 12.45, 5, 6   # il riquadro intero è troppo per il servizio: a tasselli


def richiesta(R):
    return f"""[out:json][timeout:240];(
nwr["building"~"^(church|cathedral)$"]({R});
nwr["man_made"="chimney"]({R});
nwr["man_made"="water_tower"]({R});
nwr["man_made"="gasometer"]({R});
nwr["man_made"="windmill"]({R});
nwr["man_made"="watermill"]({R});
nwr["man_made"="mineshaft"]({R});
nwr["man_made"="mast"]["height"]({R});
nwr["man_made"="tower"]["tower:type"="communication"]["height"]({R});
nwr["historic"~"^(castle|ruins|monastery)$"]({R});
nwr["railway"="station"]({R});
nwr["amenity"="hospital"]({R});
nwr["leisure"="stadium"]({R});
node["place"~"^(village|hamlet|isolated_dwelling)$"]({R});
);out center tags;"""


def scarica(R, percorso):
    rich = urllib.request.Request("https://overpass-api.de/api/interpreter", data=urllib.parse.urlencode({"data": richiesta(R)}).encode(), headers={"User-Agent": "prizrak-carta/0.37"})
    for prova in range(8):
        try:
            with urllib.request.urlopen(rich, timeout=300) as r, open(percorso + ".tmp", "wb") as f:
                f.write(r.read())
            json.load(open(percorso + ".tmp"))
            os.replace(percorso + ".tmp", percorso)
            return
        except Exception as e:   # il servizio è condiviso: si riprova con calma, senza insistere
            print("riprovo fra 60 s:", R, e, flush=True)
            time.sleep(60)
    raise SystemExit("Overpass non risponde")


def main():
    if os.path.exists(USCITA):
        return
    cartella = os.path.join(os.path.dirname(USCITA), PEZZI)
    os.makedirs(cartella, exist_ok=True)
    visti = {}
    for a in range(N_LAT):
        for b in range(N_LON):
            la0, la1 = LAT0 + (LAT1 - LAT0) * a / N_LAT, LAT0 + (LAT1 - LAT0) * (a + 1) / N_LAT
            lo0, lo1 = LON0 + (LON1 - LON0) * b / N_LON, LON0 + (LON1 - LON0) * (b + 1) / N_LON
            p = os.path.join(cartella, f"{a}_{b}.json")
            if not os.path.exists(p):
                scarica(f"{la0:.3f},{lo0:.3f},{la1:.3f},{lo1:.3f}", p)
                time.sleep(5)
            for e in json.load(open(p))["elements"]:
                visti[(e["type"], e["id"])] = e
            print(a, b, len(visti), flush=True)
    with open(USCITA + ".tmp", "w") as f:
        json.dump({"elements": list(visti.values())}, f)
    os.replace(USCITA + ".tmp", USCITA)
    print(len(visti), "oggetti")


if __name__ == "__main__":
    main()
