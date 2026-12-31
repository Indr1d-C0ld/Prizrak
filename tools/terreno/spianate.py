#!/usr/bin/env python3
"""Rifà data/terreno/fulda/spianate.toml: le piste sulle loro spianate.
Il DSM da 90 m non è una pista: alberi e rilievi la farebbero saltare. La Sosna (nodo 59) è piana. Le altre 42 (nodo 66) seguono il terreno com'è stato costruito l'aeroporto:
la retta migliore lungo l'asse, entro l'1% (pendenza massima di una pista d'attacco, ICAO Annesso 14), e niente di traverso. Fascia di 240 m, raccordo di 400.
Spostano linee di vista e radar: `dal` le toglie ai nastri di prima, che si rivedono sul terreno di allora (scena_replay.cpp).

Uso, dalla radice del progetto:  python3 -I tools/terreno/spianate.py   lo rifà e lo confronta; non scrive
  --scrivi terreno/fulda/spianate.toml   lo scrive in data/;  --uscita CARTELLA   altrove"""
import pathlib, sys, tomllib

radice = pathlib.Path(__file__).resolve().parents[2]
sys.path.append(str(radice / "tools"))
import guardia  # noqa: E402


def fai(cartella, nomi, _):
    dati = tomllib.loads((radice / "data/luoghi/luoghi.toml").read_text())
    righe = ["# Dove il terreno è spianato. Generato da tools/terreno/spianate.py: non modificare a mano.",
             "# Letto da engine/nucleo/src/terreno.cpp. La Sosna è INVENZIONE DI PROGETTO, dossier 26.", ""]
    luoghi = sorted((l for l in dati["luogo"] if l.get("pista_m", 0) > 0), key=lambda l: ("Sosna" not in l["nome"], l["nome"]))
    for l in luoghi:
        righe += ["[[spianata]]", f'nome = "{l["nome"]}"', f'lat = {l["lat"]}', f'lon = {l["lon"]}', f'prua = {float(l.get("pista_prua", 0.0))}',
                  f'lunghezza_m = {float(l["pista_m"]) + 200.0}', "larghezza_m = 240.0"]
        righe += ["raccordo_m = 500.0", ""] if "Sosna" in l["nome"] else ["raccordo_m = 400.0", "pendenza_max = 0.01", "dal = 66", ""]
    uscita = pathlib.Path(cartella) / "terreno/fulda/spianate.toml"
    uscita.parent.mkdir(parents=True, exist_ok=True)
    uscita.write_text("\n".join(righe))
    print(len(luoghi), "spianate")


if __name__ == "__main__":
    sys.exit(guardia.esegui(__doc__, ["terreno/fulda/spianate.toml"], fai))
