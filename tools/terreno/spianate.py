#!/usr/bin/env python3
"""Scrive data/terreno/fulda/spianate.toml: la Sosna sulla sua spianata (nodo 59).
Il DSM da 90 m non è una pista: alberi e rilievi la farebbero saltare. Spianare le altre 42 piste sposta linee di vista e radar, e i nastri vecchi non si rivedono più:
provato il 7/11/2026. Quelle restano a tratti sul terreno, e le ruote sentono i tratti (Luoghi::suolo_pista)."""
import pathlib, re, tomllib

radice = pathlib.Path(__file__).resolve().parents[2]
dati = tomllib.loads((radice / "data/luoghi/luoghi.toml").read_text())
righe = ["# Dove il terreno è spianato. Generato da tools/terreno/spianate.py: non modificare a mano.",
         "# Letto da engine/nucleo/src/terreno.cpp. La Sosna è INVENZIONE DI PROGETTO, dossier 26.", ""]
luoghi = [l for l in dati["luogo"] if l.get("pista_m", 0) > 0 and "Sosna" in l["nome"]]
for l in luoghi:
    righe += ["[[spianata]]", f'nome = "{l["nome"]}"', f'lat = {l["lat"]}', f'lon = {l["lon"]}', f'prua = {float(l.get("pista_prua", 0.0))}',
              f'lunghezza_m = {float(l["pista_m"]) + 200.0}', "larghezza_m = 240.0", "raccordo_m = 500.0", ""]
(radice / "data/terreno/fulda/spianate.toml").write_text("\n".join(righe))
print(len(luoghi), "spianate")
