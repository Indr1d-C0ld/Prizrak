"""Riquadro della vertical slice di Fulda, luoghi con quota nota e punti di controllo dei fiumi.

Coordinate dal dossier 08 §4.3 (Nominatim/OpenStreetMap, 30/10/2026); la Wasserkuppe dalla tavola 5. Rotenburg an der
Fulda è il centro storico sul fiume: il punto del dossier (51,0181; 9,7488) cade 2,7 km a nord-est. Quote attese:
dossier 08 §4.2, misurate sullo stesso Copernicus GLO-90 (cella da 90 m, quote con le chiome).
"""

# il riquadro di partenza (docs/00_VISIONE.md §16, dossier 08 §4.1), che resta identico al centro, e il teatro: otto riquadri uguali attorno a lui
CENTRO_LAT_S, CENTRO_LAT_N = 50.05, 51.15
CENTRO_LON_O, CENTRO_LON_E = 9.05, 10.75
LAT_S, LAT_N = 48.95, 52.25
LON_O, LON_E = 7.35, 12.45

# (nome, lat, lon, quota attesa in m)
QUOTE_NOTE = [
    ("Wasserkuppe", 50.4977, 9.9376, 946),
    ("Fulda", 50.5528, 9.6753, 267),
    ("Bad Hersfeld", 50.8681, 9.7068, 218),
    ("Hünfeld", 50.6731, 9.7664, 278),
    ("Schlüchtern", 50.3485, 9.5254, 209),
    ("Lauterbach", 50.6375, 9.3964, 304),
    ("Gersfeld", 50.4506, 9.9194, 490),
    ("Wildflecken", 50.3769, 9.9084, 523),
    ("Neuhof", 50.4547, 9.6161, 275),
    ("Eisenach", 50.9747, 10.3194, 228),
    ("Meiningen", 50.5676, 10.4153, 292),
    ("Point Alpha", 50.7237, 9.9323, 407),
]

# fiumi principali: punti da monte a valle per cui il corso deve passare (abitati sul fiume, entro TOLLERANZA_FIUMI)
FIUMI = {
    "Fulda": [("Gersfeld", 50.4506, 9.9194), ("Fulda", 50.5528, 9.6753), ("Bad Hersfeld", 50.8681, 9.7068),
              ("Rotenburg an der Fulda", 50.9956, 9.7272)],
    "Werra": [("Meiningen", 50.5676, 10.4153), ("Bad Salzungen", 50.8123, 10.2321), ("Vacha", 50.8273, 10.0214),
              ("Philippsthal", 50.8457, 9.9803), ("Heringen", 50.9059, 9.9908)],
    "Haune": [("Hünfeld", 50.6731, 9.7664), ("Bad Hersfeld", 50.8681, 9.7068)],
    "Fliede": [("Neuhof", 50.4547, 9.6161), ("Fulda", 50.5528, 9.6753)],
    "Sinn": [("Wildflecken", 50.3769, 9.9084), ("Bad Brückenau", 50.3070, 9.7770)],
}
TOLLERANZA_FIUMI = 2500.0   # m: distanza massima fra il centro dell'abitato e il corso d'acqua
