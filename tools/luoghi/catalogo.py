"""Il catalogo dei luoghi del teatro di Fulda nel 1986, primo lotto: città, aeroporti, centrali.

Ogni voce dice da dove viene. conf: A fonte primaria o dossier con fonte [A]; M fonte secondaria o conoscenza consolidata, posizione controllata
con CORINE 1990; B da verificare. Le coordinate delle città sono i centri storici, a meno di qualche centinaio di metri; quelle degli aeroporti il
baricentro del poligono CORINE 124 del 1990, che è una misura. fazione: nato, patto, civile_rft, civile_rdt. rango: 1 si vede a tutto il teatro, 2 a
scala media, 3 solo da vicino.
"""

import math

# (nome, lat, lon, rango, stato)
CITTA_RFT = """
Francoforte sul Meno 50.110 8.682 1
Kassel 51.317 9.497 1
Norimberga 49.452 11.077 1
Mannheim 49.488 8.466 1
Dortmund 51.514 7.468 1
Bielefeld 52.021 8.532 1
Wiesbaden 50.083 8.240 2
Magonza 49.999 8.273 2
Darmstadt 49.873 8.650 2
Würzburg 49.794 9.929 2
Karlsruhe 49.007 8.404 2
Ludwigshafen 49.481 8.445 2
Heidelberg 49.410 8.695 2
Heilbronn 49.142 9.219 2
Münster 51.960 7.626 2
Koblenza 50.356 7.598 2
Kaiserslautern 49.440 7.750 2
Regensburg 49.013 12.101 2
Erlangen 49.590 11.004 2
Fürth 49.477 10.989 2
Göttingen 51.533 9.935 2
Hildesheim 52.154 9.951 2
Salzgitter 52.150 10.330 2
Siegen 50.875 8.024 2
Paderborn 51.719 8.755 2
Hamm 51.681 7.817 2
Hagen 51.361 7.475 2
Offenbach 50.105 8.766 3
Hanau 50.133 8.917 2
Aschaffenburg 49.977 9.148 3
Giessen 50.584 8.678 2
Marburg 50.810 8.770 3
Fulda 50.5528 9.6753 2
Bad Hersfeld 50.8681 9.7068 3
Schweinfurt 50.045 10.233 2
Bamberg 49.891 10.887 2
Bayreuth 49.945 11.576 2
Coburg 50.259 10.964 3
Hof 50.313 11.912 3
Ansbach 49.300 10.572 3
Weiden 49.675 12.156 3
Amberg 49.445 11.858 3
Worms 49.632 8.359 3
Bad Kreuznach 49.845 7.867 3
Pirmasens 49.200 7.600 3
Neustadt an der Weinstrasse 49.350 8.140 3
Spira 49.317 8.431 3
Wetzlar 50.557 8.504 3
Lippstadt 51.674 8.345 3
Gütersloh 51.906 8.383 3
Detmold 51.936 8.878 3
Herford 52.114 8.671 3
Hameln 52.104 9.357 3
Goslar 51.906 10.428 3
Iserlohn 51.375 7.700 3
Lüdenscheid 51.220 7.630 3
Schwäbisch Hall 49.113 9.737 3
Bad Kissingen 50.1999 10.0767 3
Hammelburg 50.1152 9.8904 3
Hünfeld 50.6731 9.7664 3
Alsfeld 50.7517 9.2711 3
Schlüchtern 50.3485 9.5254 3
Gelnhausen 50.2024 9.1874 3
"""
CITTA_RDT = """
Lipsia 51.340 12.375 1
Halle 51.483 11.970 1
Erfurt 50.978 11.029 1
Magdeburgo 52.130 11.629 1
Dessau 51.835 12.246 2
Gera 50.878 12.083 2
Jena 50.927 11.586 2
Weimar 50.980 11.329 2
Gotha 50.949 10.701 2
Eisenach 50.9747 10.3194 2
Suhl 50.610 10.693 2
Plauen 50.495 12.138 2
Nordhausen 51.505 10.791 2
Halberstadt 51.896 11.047 2
Merseburg 51.355 11.992 2
Bitterfeld 51.623 12.326 2
Mühlhausen 51.209 10.453 3
Quedlinburg 51.790 11.140 3
Wernigerode 51.836 10.785 3
Naumburg 51.151 11.810 3
Weissenfels 51.202 11.970 3
Zeitz 51.050 12.138 3
Sangerhausen 51.470 11.300 3
Eisleben 51.527 11.547 3
Köthen 51.750 11.970 3
Bernburg 51.795 11.739 3
Saalfeld 50.650 11.360 3
Rudolstadt 50.720 11.330 3
Sonneberg 50.360 11.170 3
Greiz 50.655 12.200 3
Altenburg 50.985 12.434 3
Meiningen 50.5676 10.4153 3
Arnstadt 50.835 10.947 3
Schönebeck 52.020 11.730 3
Stassfurt 51.850 11.580 3
Aschersleben 51.755 11.460 3
Bad Salzungen 50.8123 10.2321 3
"""
F_CITTA = "centro storico da conoscenza consolidata, entro qualche centinaio di metri; dossier 08 §4.3 dove c'è; controllata con CORINE 111 e 112 [M]"

# nome, lat, lon del baricentro CORINE, fazione, uso nel 1986, rango, pista 1/0, conf, fonte
F_USA = "usarmygermany.com e mil-airfields.de per l'esistenza e l'uso [M]"
F_16VA = "16va.be, aerodromi della 16ª armata aerea: nome e uso; reggimenti non riportati perché le fonti non concordano [M]"
F_CLC = "nome dalla conoscenza consolidata, posizione dal poligono CORINE 124 del 1990 [M]"
AEROPORTI = [
    ("Francoforte Rhein-Main", 50.031, 8.554, "nato", "aeroporto civile e base USAF: dossier 15 §17.10, dossier 19 §3.2", 1, 1, "M", "dossier 15 §17.10"),
    ("Ramstein", 49.437, 7.600, "nato", "base USAF, comando AAFCE: dossier 04 §523", 1, 1, "A", "dossier 04; dossier 11"),
    ("Sembach", 49.509, 7.870, "nato", "base USAF, 601st Tactical Control Wing", 2, 1, "M", "dossier 04"),
    ("Zweibrücken", 49.213, 7.398, "nato", "base USAF", 2, 1, "M", F_CLC),
    ("Pferdsfeld", 49.859, 7.602, "nato", "base della Luftwaffe", 2, 1, "M", F_CLC),
    ("Gütersloh", 51.925, 8.306, "nato", "base della RAF", 2, 1, "M", F_CLC),
    ("Fritzlar", 51.114, 9.288, "nato", "aviazione dell'esercito tedesco: dossier 08 §4.5", 2, 1, "M", "dossier 08 §4.5"),
    ("Roth", 49.217, 11.099, "nato", "aviazione dell'esercito tedesco", 3, 1, "M", F_CLC),
    ("Niederstetten", 49.392, 9.959, "nato", "aviazione dell'esercito tedesco", 3, 1, "M", F_CLC),
    ("Wiesbaden Erbenheim", 50.050, 8.324, "nato", "aeroporto dell'esercito USA", 2, 1, "M", F_USA),
    ("Hanau", 50.166, 8.957, "nato", "aeroporto dell'esercito USA", 2, 1, "M", F_USA),
    ("Finthen", 49.970, 8.150, "nato", "aeroporto dell'esercito USA", 2, 1, "M", F_USA),
    ("Giebelstadt", 49.652, 9.970, "nato", "aeroporto dell'esercito USA", 2, 1, "M", F_USA),
    ("Kitzingen", 49.743, 10.202, "nato", "aeroporto dell'esercito USA, poco usato dopo il 1981", 3, 1, "M", F_USA),
    ("Schweinfurt Conn", 50.050, 10.170, "nato", "aeroporto dell'esercito USA", 3, 1, "M", F_USA),
    ("Mannheim Coleman", 49.562, 8.464, "nato", "aeroporto dell'esercito USA", 2, 1, "M", F_USA),
    ("Heidelberg", 49.392, 8.653, "nato", "aeroporto dell'esercito USA", 3, 1, "B", F_CLC),
    ("Illesheim", 49.474, 10.386, "nato", "aeroporto dell'esercito USA", 3, 1, "M", F_USA),
    ("Ansbach Katterbach", 49.309, 10.640, "nato", "eliporto dell'esercito USA", 3, 1, "M", F_USA),
    ("Feucht", 49.387, 11.175, "nato", "aeroporto dell'esercito USA", 3, 1, "B", F_CLC),
    ("Grafenwöhr", 49.697, 11.948, "nato", "aeroporto del poligono USA", 3, 1, "B", F_CLC),
    ("Vilseck", 49.635, 11.762, "nato", "aeroporto dell'esercito USA", 3, 1, "B", F_CLC),
    ("Hohenfels", 49.216, 11.837, "nato", "aeroporto del poligono USA", 3, 1, "B", F_CLC),
    ("Schwäbisch Hall Hessental", 49.117, 9.782, "nato", "aeroporto dell'esercito USA", 3, 1, "B", F_CLC),
    ("Babenhausen", 49.951, 8.967, "nato", "aeroporto dell'esercito USA", 3, 1, "B", F_CLC),
    ("Fulda Sickels", 50.542, 9.645, "nato", "elicotteri dell'11° reggimento di cavalleria corazzata: dossier 08 §4.5", 2, 1, "M", "dossier 08 §4.5"),
    ("Hildesheim", 52.177, 9.945, "nato", "aeroporto militare", 3, 1, "B", F_CLC),
    ("Lachen-Speyerdorf", 49.329, 8.216, "civile_rft", "aviosuperficie", 3, 0, "B", F_CLC),
    ("Norimberga", 49.497, 11.081, "civile_rft", "aeroporto civile", 1, 1, "M", F_CLC),
    ("Kassel-Calden", 51.407, 9.379, "civile_rft", "aeroporto civile: dossier 15 §17.10", 2, 1, "M", "dossier 15 §17.10"),
    ("Paderborn-Lippstadt", 51.613, 8.616, "civile_rft", "aeroporto civile", 2, 1, "M", F_CLC),
    ("Münster-Osnabrück", 52.135, 7.686, "civile_rft", "aeroporto civile", 2, 1, "M", F_CLC),
    ("Siegerland", 50.709, 8.081, "civile_rft", "aeroporto civile", 3, 1, "M", F_CLC),
    ("Hof-Pirk", 50.289, 11.855, "civile_rft", "aeroporto civile", 3, 1, "M", F_CLC),
    ("Egelsbach", 49.962, 8.644, "civile_rft", "aviazione generale", 3, 0, "M", F_CLC),
    ("Mannheim Neuostheim", 49.474, 8.515, "civile_rft", "aviazione generale", 3, 0, "M", F_CLC),
    ("Bamberg Breitenau", 49.920, 10.915, "civile_rft", "aviazione generale", 3, 0, "B", F_CLC),
    ("Bayreuth", 49.985, 11.640, "civile_rft", "aviazione generale", 3, 0, "M", F_CLC),
    ("Coburg", 50.265, 10.999, "civile_rft", "aviazione generale", 3, 0, "M", F_CLC),
    ("Karlsruhe Forchheim", 48.981, 8.329, "civile_rft", "aviazione generale", 3, 0, "M", F_CLC),
    ("Wasserkuppe", 50.499, 9.945, "civile_rft", "volo a vela", 3, 0, "A", "dossier 08"),
    ("Allstedt", 51.382, 11.444, "patto", "base aerea sovietica", 2, 1, "M", F_16VA),
    ("Zerbst", 52.001, 12.145, "patto", "base aerea sovietica", 2, 1, "M", F_CLC),
    ("Merseburg", 51.362, 11.957, "patto", "base aerea sovietica", 2, 1, "B", F_CLC),
    ("Köthen", 51.723, 11.962, "patto", "base aerea sovietica", 2, 1, "M", F_CLC),
    ("Cochstedt", 51.859, 11.422, "patto", "base aerea sovietica", 2, 1, "M", F_16VA),
    ("Dessau", 51.832, 12.183, "patto", "aeroporto militare, uso nel 1986 da verificare", 3, 1, "B", F_CLC),
    ("Lipsia-Schkeuditz", 51.416, 12.223, "civile_rdt", "aeroporto dell'Interflug", 1, 1, "M", F_CLC),
    ("Erfurt-Bindersleben", 50.978, 10.961, "civile_rdt", "aeroporto dell'Interflug", 2, 1, "M", F_CLC),
    ("Lipsia-Mockau", 51.392, 12.404, "civile_rdt", "uso nel 1986 da verificare", 3, 1, "B", F_CLC),
    ("Eisenach-Kindel", 50.992, 10.485, "civile_rdt", "aviosuperficie, uso nel 1986 da verificare", 3, 0, "B", F_CLC),
    ("Halle-Oppin", 51.553, 12.055, "civile_rdt", "aviosuperficie, uso nel 1986 da verificare", 3, 0, "B", F_CLC),
    ("Magdeburgo Sud", 52.076, 11.624, "civile_rdt", "aviosuperficie, uso nel 1986 da verificare", 3, 0, "B", F_CLC),
]
# La base del Prizrak (nodo 57, dossier 26): un campo inventato nel poligono di Ohrdruf, che c'è davvero. Non ha un poligono CORINE: posizione,
# direzione e lunghezza della pista sono del progetto (le stesse di engine/app/scena_missione.cpp). Le coordinate restano scritte come nel
# file, con tre decimali. nome, lat, lon, fazione, uso, rango, conf, fonte, pista_prua, pista_m
BASI_DEL_PROGETTO = [
    ("Oggetto «Sosna»", "50.810", "10.840", "patto", "la base del Prizrak; sulla carta, campo di riserva della 16ª armata aerea, con un «deposito speciale»", 1, "B",
     "INVENZIONE DI PROGETTO, dossier 26: il poligono di Ohrdruf è vero, pista, hangar e reparto no", 60.0, 2600.0),
]

# senza poligono CORINE: posizione dalla conoscenza, da verificare. Nohra è nel 16va.be: base di elicotteri con una breve pista dura
AEROPORTI_SENZA_POLIGONO = [
    ("Nohra", 50.982, 11.256, "patto", "base di elicotteri sovietica", 2, 0, "B", F_16VA),
]

W_ST = "de.wikipedia, Liste stillgelegter Kraftwerke in Deutschland [M]"
W_KR = "de.wikipedia, Liste der Kernreaktoren in Deutschland [M]"
# nome, lat, lon, tipo, stato, MW se noto, in rete, chiusa, rango, conf, fonte, schema di pianta
CENTRALI = [
    ("Biblis A e B", 49.710, 8.415, "nucleare", "nato", 2525, 1975, 2011, 1, "M", "dossier 19 §3.4; " + W_KR, "biblis"),
    ("Grafenrheinfeld", 49.984, 10.185, "nucleare", "nato", 1345, 1982, 2015, 1, "A", "dossier 19 §3.4: due torri iperboliche di 143 m, [A] gli anni", "grafenrheinfeld"),
    ("Würgassen", 51.639, 9.392, "nucleare", "nato", 670, 1975, 1994, 2, "M", "dossier 19 §3.4; " + W_KR, "wurgassen"),
    ("Grohnde", 52.035, 9.413, "nucleare", "nato", None, 1985, 2021, 2, "M", W_KR, "grafenrheinfeld"),
    ("Obrigheim", 49.365, 9.076, "nucleare", "nato", None, 1969, 2005, 2, "M", W_KR, "nucleare_fiume"),
    ("Neckarwestheim 1", 49.041, 9.176, "nucleare", "nato", None, 1976, 2011, 2, "M", W_KR, "nucleare_fiume"),
    ("Philippsburg 1 e 2", 49.253, 8.436, "nucleare", "nato", None, 1980, 2019, 2, "M", W_KR, "grafenrheinfeld"),
    ("THTR-300 Schmehausen", 51.679, 7.972, "nucleare", "nato", 308, 1985, 1988, 2, "M", W_ST + "; torre a secco, altezza STIMA", "thtr"),
    ("Staudinger", 50.089, 8.955, "carbone", "nato", None, 1965, None, 1, "M", "dossier 19 §3.2: ciminiera di 250 m, torre di 128 m", "staudinger"),
    ("Grosskraftwerk Mannheim", 49.445, 8.500, "carbone", "nato", None, 1923, None, 2, "B", "conoscenza consolidata; pianta STIMA", "carbone"),
    ("Karlsruhe Rheinhafen", 49.018, 8.303, "carbone", "nato", None, 1955, None, 3, "B", "conoscenza consolidata; pianta STIMA", "carbone"),
    ("Heilbronn", 49.168, 9.210, "carbone", "nato", None, 1950, None, 3, "B", "conoscenza consolidata; pianta STIMA", "carbone"),
    ("Aschaffenburg", 49.973, 9.126, "carbone", "nato", 300, None, 2000, 3, "B", W_ST + "; posizione da verificare", "carbone"),
    ("Dettingen", 50.056, 9.013, "carbone", "nato", 100, None, 2001, 3, "B", W_ST + "; posizione da verificare", "carbone"),
    ("Franken II Erlangen", 49.588, 11.015, "carbone", "nato", 400, None, 2001, 3, "B", W_ST + "; posizione da verificare", "carbone"),
    ("Arzberg", 50.060, 12.185, "lignite", "nato", 193, None, 2003, 3, "M", W_ST, "lignite"),
    ("Schwandorf", 49.330, 12.095, "lignite", "nato", 235, None, 2002, 3, "M", W_ST, "lignite"),
    ("Borken", 51.045, 9.275, "lignite", "nato", 260, 1922, 1991, 2, "M", "dossier 19 §6.2; " + W_ST, "lignite"),
    ("Wölfersheim", 50.400, 8.810, "lignite", "nato", 124, None, 1991, 3, "M", W_ST, "lignite"),
    ("Buschhaus", 52.170, 11.050, "lignite", "nato", 392, 1985, 2020, 2, "M", W_ST, "lignite"),
    ("Veltheim", 52.215, 8.910, "carbone", "nato", None, None, 2015, 3, "B", W_ST + "; posizione da verificare", "carbone"),
    ("Westfalen Schmehausen", 51.682, 7.965, "carbone", "nato", 764, None, 2021, 2, "M", W_ST, "carbone"),
    ("Gersteinwerk Werne", 51.673, 7.722, "carbone", "nato", None, None, None, 2, "B", "conoscenza consolidata; pianta STIMA", "carbone"),
    ("Bergkamen", 51.630, 7.635, "carbone", "nato", 780, 1981, None, 2, "M", "de.wikipedia, Liste fossil-thermischer Kraftwerke [M]", "carbone"),
    ("Gneisenau Dortmund", 51.552, 7.530, "carbone", "nato", 150, None, 1990, 3, "B", W_ST + "; posizione da verificare", "carbone"),
    ("Lünen", 51.620, 7.522, "carbone", "nato", 507, None, 2018, 3, "B", W_ST + "; posizione da verificare", "carbone"),
    ("Vockerode", 51.844, 12.354, "lignite", "patto", 576, None, 1994, 2, "M", W_ST, "lignite"),
    ("Zschornewitz", 51.720, 12.410, "lignite", "patto", 597, None, 1998, 2, "M", W_ST, "lignite"),
    ("Bitterfeld Süd", 51.620, 12.310, "lignite", "patto", 230, None, 1990, 3, "B", W_ST + "; posizione da verificare", "lignite"),
    ("Harbke", 52.190, 11.050, "lignite", "patto", 148, None, 1990, 3, "M", W_ST, "lignite"),
    ("Lippendorf", 51.180, 12.370, "lignite", "patto", 600, None, 2000, 2, "M", W_ST, "lignite"),
    ("Deuben", 51.130, 12.090, "lignite", "patto", 86, None, 2021, 3, "B", W_ST + "; posizione da verificare", "lignite"),
    ("Halle-Trotha", 51.520, 11.960, "lignite", "patto", 40, None, 1993, 3, "B", W_ST + "; posizione da verificare", "lignite"),
    ("Rothensee Magdeburgo", 52.170, 11.660, "carbone", "patto", 103, None, 1999, 3, "B", W_ST + "; posizione da verificare", "carbone"),
]

# le piste di cui si sa la direzione (conoscenza consolidata [M]); le altre, dal lato lungo del poligono CORINE, sono STIMA
PISTE_NOTE = {"Francoforte Rhein-Main": (70.0, 4000.0), "Ramstein": (80.0, 3200.0), "Norimberga": (100.0, 2700.0), "Kassel-Calden": (40.0, 1500.0)}

# le piante delle centrali: (modello, x est, y nord) in metri dal centro. Sono STIMA, salvo il numero e l'altezza delle torri dove il dossier li dice
PIANTE = {
    "grafenrheinfeld": [("torre_iperbolica_143", -280, 120), ("torre_iperbolica_143", -280, -120), ("reattore", 60, 0), ("sala_macchine", 180, 0)],
    "biblis": [("torre_ventilata_80", -280, 230), ("torre_ventilata_80", -280, 80), ("torre_ventilata_80", -280, -80), ("torre_ventilata_80", -280, -230),
               ("reattore", 40, 120), ("reattore", 40, -120), ("sala_macchine", 180, 120), ("sala_macchine", 180, -120), ("ciminiera_100", 90, 0)],
    "wurgassen": [("torre_ventilata_49", -180, 70), ("torre_ventilata_49", -180, -70), ("reattore", 40, 0), ("sala_macchine", 150, 0), ("ciminiera_100", 90, 60)],
    "nucleare_fiume": [("reattore", 0, 0), ("sala_macchine", 120, 0)],
    "thtr": [("torre_secca_180", -220, 0), ("reattore", 50, 0), ("sala_macchine", 140, 0)],
    "staudinger": [("ciminiera_250", 0, 0), ("torre_iperbolica_128", -250, 40), ("sala_macchine", 110, 0), ("sala_macchine", 110, 90)],
    "carbone": [("ciminiera_200", 0, 0), ("sala_macchine", 100, 0)],
    "lignite": [("ciminiera_200", 0, 0), ("ciminiera_100", 40, 60), ("sala_macchine", 100, 0), ("sala_macchine", 100, 70)],
}


# ---------------------------------------------------------------- secondo lotto: basi, radar, SAM
# A est le forze sovietiche e, dal nodo 21, quelle della RDT: dal 5/11/2026 il nostro lato comprende anche loro (dossier 13 §3.4). Fazione «patto», con «RDT» nell'uso.
# pianta None: la posizione è solo la città del reparto, quindi la voce sta sulla carta e nel mondo non si mette niente: la caserma vera non si sa dov'è.
F_V = "en.wikipedia, V Corps (United States): reparto e città [M]"
F_VII = "en.wikipedia, VII Corps (United States), struttura del 1989: reparto e città [M]"
F_8G = "en.wikipedia, 8th Guards Combined Arms Army, ordine di battaglia del 1988; la pagina avverte che altre fonti russe differiscono [M]"
F_CW = "coldwardecoded.blogspot.com, ordine di battaglia del 1989, fonte debole [B]"
F_BW = "conoscenza consolidata, da verificare con una fonte [B]"
F_10 = "usarmygermany.com, 10th ADA Brigade [M]"
F_69 = "usarmygermany.com, 69th ADA Brigade [M]"
F_NVA = "de.wikipedia, Landstreitkräfte der NVA, Distretto militare III: reparto e città [M]"
F_LSK = "en.wikipedia, Air Forces of the National People's Army: reparto e città [M]"
# nome, lat, lon, fazione, uso, rango, conf, fonte, pianta
BASI = [
    ("Comando del V Corpo", 50.123, 8.668, "nato", "Abrams Building, Francoforte; posizione esatta non trovata (dossier 08)", 2, "M", "dossier 08; " + F_V, None),
    ("3ª divisione corazzata", 50.1659, 8.6839, "nato", "Drake Kaserne, Francoforte", 2, "M", "dossier 08 §4", "caserma"),
    ("8ª divisione di fanteria", 49.845, 7.867, "nato", "Bad Kreuznach", 3, "M", F_V, None),
    ("11° reggimento di cavalleria corazzata", 50.558, 9.676, "nato", "Downs Barracks, Fulda; coordinate non trovate (dossier 08 §4.5)", 2, "M", "dossier 08 §4.5", None),
    ("3° squadrone, 11° ACR", 50.8681, 9.7068, "nato", "McPheeters Barracks, Bad Hersfeld; coordinate non trovate", 3, "M", "dossier 08 §4.5", None),
    ("2° squadrone, 11° ACR", 50.1999, 10.0767, "nato", "Daley Barracks, Bad Kissingen; coordinate non trovate", 3, "M", "dossier 08 §4.5", None),
    ("Point Alpha", 50.7237, 9.9323, "nato", "posto d'osservazione USA sul Rasdorfer Berg", 2, "A", "dossier 08 §4.5", "posto"),
    ("Deposito di Eichhof", 50.8556, 9.7233, "nato", "carburante, classe III", 3, "M", "dossier 08 §4.5", "deposito"),
    ("Poligono di Wildflecken", 50.383, 9.835, "nato", "poligono e caserme", 2, "A", "dossier 08 §4.5", "caserma"),
    ("Scuola di fanteria di Hammelburg", 50.1152, 9.8904, "nato", "esercito tedesco; posizione: la città", 3, "M", "dossier 08 §4.3", None),
    ("2° reggimento di cavalleria corazzata", 49.452, 11.077, "nato", "Norimberga", 3, "M", F_VII, None),
    ("1ª divisione corazzata", 49.300, 10.572, "nato", "Ansbach", 2, "M", F_VII, None),
    ("3ª divisione di fanteria", 49.794, 9.929, "nato", "Würzburg", 2, "M", F_VII, None),
    ("72ª brigata d'artiglieria", 49.760, 9.517, "nato", "Wertheim", 3, "M", F_VII, None),
    ("210ª brigata d'artiglieria", 49.570, 10.885, "nato", "Herzogenaurach", 3, "M", F_VII, None),
    ("41ª brigata d'artiglieria", 49.950, 8.960, "nato", "Babenhausen", 3, "M", F_V, None),
    ("42ª brigata d'artiglieria", 50.584, 8.678, "nato", "Giessen", 3, "M", F_V, None),
    ("130ª brigata del genio", 50.133, 8.917, "nato", "Hanau", 3, "M", F_V, None),
    ("Pershing II di Waldheide", 49.1289, 9.2750, "nato", "«Camp Redleg», 56ª brigata; 1983–1990", 1, "M", "dossier 08 §4; dossier 15 §4.1", "pershing"),
    ("GLCM di Wüschheim", 50.0437, 7.4257, "nato", "38ª ala, operativa dal 1986 circa; 6 ricoveri", 1, "M", "dossier 08 §4; dossier 15 §4.2", "gama"),
    ("Poligono di Grafenwöhr", 49.700, 11.900, "nato", "poligono USA; posizione approssimata", 2, "B", F_BW, None),
    ("Poligono di Hohenfels", 49.220, 11.850, "nato", "poligono USA; posizione approssimata", 3, "B", F_BW, None),
    ("III Corpo tedesco", 50.356, 7.598, "nato", "Coblenza", 2, "B", F_BW, None),
    ("2ª divisione tedesca", 51.317, 9.497, "nato", "Kassel", 3, "B", F_BW, None),
    ("5ª divisione corazzata tedesca", 50.370, 8.010, "nato", "Diez", 3, "B", F_BW, None),
    ("12ª divisione corazzata tedesca", 49.830, 9.880, "nato", "Veitshöchheim", 3, "B", F_BW, None),
    ("4ª divisione tedesca", 49.013, 12.101, "nato", "Regensburg", 3, "B", F_BW, None),
    ("Comando dell'8ª armata della Guardia", 50.982, 11.256, "patto", "Weimar-Nohra", 1, "A", "dossier 13 §6, [WP-GSFG]", None),
    ("Comando della 3ª armata", 52.130, 11.629, "patto", "Magdeburgo; nel 1986 3ª d'assalto", 1, "A", "dossier 13 §6, [WP-GSFG]", None),
    ("27ª divisione motorizzata della Guardia", 51.483, 11.970, "patto", "Halle", 2, "M", F_8G, None),
    ("39ª divisione motorizzata della Guardia", 50.827, 10.733, "patto", "Ohrdruf", 2, "M", F_8G, None),
    ("57ª divisione motorizzata della Guardia", 51.151, 11.810, "patto", "Naumburg", 2, "M", F_8G, None),
    ("79ª divisione corazzata della Guardia", 50.927, 11.586, "patto", "Jena", 2, "M", F_8G, None),
    ("7ª divisione corazzata della Guardia", 51.888, 12.241, "patto", "Rosslau", 2, "B", F_CW, None),
    ("10ª divisione corazzata della Guardia", 52.190, 12.210, "patto", "Altengrabow", 2, "B", F_CW, None),
    ("11ª brigata missili", 50.935, 11.605, "patto", "Jena-Forst", 3, "M", F_8G, None),
    ("449ª brigata missili", 50.835, 10.947, "patto", "Arnstadt", 3, "M", F_8G, None),
    ("119° reggimento carri", 51.100, 10.650, "patto", "Bad Langensalza", 3, "M", F_8G, None),
    ("900° battaglione d'assalto aereo", 51.340, 12.375, "patto", "Lipsia", 3, "M", F_8G, None),
    ("Comando del Distretto militare III", 51.340, 12.375, "patto", "RDT, Lipsia", 1, "M", F_NVA, None),
    ("4ª divisione motorizzata", 50.978, 11.029, "patto", "RDT, Erfurt", 2, "M", F_NVA, None),
    ("11ª divisione motorizzata", 51.483, 11.970, "patto", "RDT, Halle", 2, "M", F_NVA, None),
    ("3ª brigata missili", 51.09, 12.45, "patto", "RDT, Tautenhain; posizione del paese da verificare", 3, "B", F_NVA, None),
    ("3° reggimento genio", 50.880, 12.083, "patto", "RDT, Gera", 3, "M", F_NVA, None),
    ("3° reggimento pontieri", 51.835, 12.243, "patto", "RDT, Dessau", 3, "M", F_NVA, None),
    ("3° reggimento d'artiglieria", 51.340, 12.375, "patto", "RDT, Lipsia", 3, "M", F_NVA, None),
    ("3° battaglione radio e radioricognizione", 50.720, 11.340, "patto", "RDT, Rudolstadt", 3, "M", F_NVA, None),
    ("Grenzkommando Süd", 50.978, 11.029, "patto", "RDT, truppe di confine; Erfurt", 2, "B", F_BW, None),
]
RADAR = [
    ("Wasserkuppe", 50.4976, 9.9363, "nato", "stazione radar, fino a quattro radome; nella slice anche il TPS-43E", 1, "A", "dossier 08 §4.6, dossier 15 §5", "radome"),
    ("Lauda", 49.560, 9.710, "nato", "CRC dal 1984–85, con HADR secondo un elenco; bunker «Gustav»", 2, "M", "dossier 04 §1.2 e §4.1; posizione: la città", None),
    ("Erndtebrück", 50.990, 8.250, "nato", "sito MPR probabile, dedotto", 2, "B", "dossier 04 §1.2 [B]; posizione: la città", None),
    ("Auenhausen", 51.750, 9.200, "nato", "sito MPR probabile, dedotto", 3, "B", "dossier 04 §1.2 [B]; posizione: la città", None),
    ("Mehlingen", 49.490, 7.840, "nato", "TPS-43E, 601° stormo USAF; attivo", 2, "M", "dossier 04 §1.2; posizione: il paese", None),
    ("Schneeberg", 50.050, 11.850, "nato", "posto d'ascolto e radar sul Fichtelgebirge", 3, "B", F_BW, "radome"),
    ("Hoher Meissner", 51.210, 9.860, "nato", "posto d'ascolto", 3, "B", F_BW, "radome"),
    ("Brocken", 51.7991, 10.6156, "patto", "posto d'ascolto sovietico, e della RDT, sulla cima", 2, "M", "conoscenza consolidata [M]", "radome"),
    ("Grosser Inselsberg", 50.852, 10.467, "patto", "posto radar e d'ascolto", 3, "B", F_BW, "radome"),
]
SAM = [
    ("Reiterswiesen", 50.1842, 10.0985, "nato", "I-HAWK, A/1-1, poi A/3-52 ADA; è la batteria viva della slice", 2, "M", "dossier 08 §4.6; " + F_10, None),
    ("Wildflecken", 50.390, 9.845, "nato", "I-HAWK, B/1-1 ADA, sul poligono col comando di battaglione; spara se la missione accende gli altri siti", 2, "M", F_10 + "; posizione nel poligono STIMA", "hawk"),
    ("Schweinfurt Conn", 50.056, 10.160, "nato", "I-HAWK, A/3-7, poi B/6-52 ADA, dietro l'aeroporto, fino al 1988; spara se la missione accende gli altri siti", 3, "M", F_69, "hawk"),
    ("Dörrnwasserlos", 49.995, 11.055, "nato", "I-HAWK, C/3-7 ADA, a nord-nord-est di Bamberga; documentata fino al 1985", 3, "B", F_69 + "; posizione: il paese", "hawk"),
    ("Kitzingen", 49.752, 10.190, "nato", "I-HAWK, B/6-52 ADA, poi Patriot dal 1987; nel 1986 ancora HAWK; spara se la missione accende gli altri siti", 3, "B", F_69 + "; posizione STIMA", "hawk"),
    ("Giessen Annerod", 50.5756, 8.7380, "nato", "Patriot, A/4-43 ADA, ex sito HAWK; date in conflitto", 2, "M", "dossier 08 §4.6; " + F_10, None),
    ("Hanau", 50.150, 8.960, "nato", "Patriot, 2/43 ADA; sito non trovato", 3, "B", "dossier 08 §4.6; posizione: la città", None),
    ("Flechtdorf", 51.300, 8.850, "nato", "HAWK belga in prima linea; spara se la missione accende gli altri siti", 3, "M", "dossier 04 §4.2", "hawk"),
    ("18ª brigata contraerea", 50.949, 10.701, "patto", "Gotha; Buk dal 1985 (Krug fino al 1985); battaglioni nel 1988 a Gotha-Trügleben, Bad Langensalza, Meiningen e Mühlhausen", 2, "M", F_8G + "; dossier 32 §2.3 (ww2.dk) [M]", None),
    ("1075° reggimento contraereo", 50.980, 11.329, "patto", "Weimar", 3, "M", F_8G, None),
    ("286° reggimento contraereo della Guardia", 51.483, 11.970, "patto", "Halle", 3, "M", F_8G, None),
    ("915° reggimento contraereo", 50.827, 10.733, "patto", "Ohrdruf", 3, "M", F_8G, None),
    ("901° reggimento contraereo", 51.151, 11.810, "patto", "Naumburg", 3, "M", F_8G, None),
    ("3° reggimento missili contraerei", 51.16, 12.10, "patto", "RDT, Distretto III, Hohenmölsen", 3, "M", F_NVA, None),
    # 0.84 (dossier 32 §2.4): i nomi del 1986. Il reggimento FRR-51 coi battaglioni FRA-511…514; la 51ª brigata e i numeri 5121…5125 sono
    # dell'1/12/1988. Eckolstädt (FRAG-511 con l'S-200, FRA-5125) non è mai stato operativo: fuori dal 1986. Dietersdorf e Blankenburg alle
    # coordinate delle carte del reparto (la Blankenburg di prima era Bad Blankenburg). La posizione di Seebergen resta quella della pianta
    ("FRR-51 «Werner Lamberz»", 51.12, 11.18, "patto", "RDT, reggimento S-75 con comando a Sprötau (GGS-51); 51ª brigata dall'1/12/1988", 2, "M", F_LSK + "; dossier 32 §2.4 (frr-51.de, de.wikipedia) [M]", None),
    ("FRA-513 Seebergen", 50.9223, 10.7885, "patto", "RDT, S-75 Volkhov presso Gotha; FRA 193 dal 1974, FRA-513 dal 1980, numero 5123 dal 1988", 2, "M", "waymarking, posizione missilistica di Seeberg [M]; pianta a sei rampe: mil-airfields, Kroppen [B]", "s75"),
    ("FRA-511 Dietersdorf", 51.520, 11.056, "patto", "RDT, FRR-51, S-75 Volkhov; Südharz; numero 5121 dal 1988", 3, "M", "dossier 32 §2.4: de.wikipedia dalle carte del FRR-51 [M]", None),
    ("FRA-512 Blankenburg", 51.216, 10.770, "patto", "RDT, FRR-51, S-75 Volkhov; presso Bad Langensalza; numero 5122 dal 1988", 3, "M", "dossier 32 §2.4: de.wikipedia dalle carte del FRR-51 [M]", None),
    ("FRA-514 Remda", 50.781, 11.209, "patto", "RDT, FRR-51, S-75 Volkhov; presso Rudolstadt; numero 5124 dal 1988", 3, "M", "dossier 32 §2.4: carta della 1ª divisione di difesa aerea [M]", None),
]
PIANTE.update({
    "caserma": [("blocco_caserma", -70, 50), ("blocco_caserma", 0, 50), ("blocco_caserma", 70, 50), ("blocco_caserma", -70, -50), ("blocco_caserma", 70, -50)],
    "posto": [("torre_guardia", 0, 0), ("hangar", 40, 30)],
    # una sottostazione: dossier 15 §10, piazzale con trasformatori e sbarre; la pianta è STIMA
    "sottostazione": [("trasformatore", -40, 0), ("trasformatore", 0, 0), ("trasformatore", 40, 0), ("portale_at", -40, 40), ("portale_at", 0, 40), ("portale_at", 40, 40)],
    "ponte": [("ponte_stradale", 0, 0)],
    "deposito": [("serbatoio", -40, 40), ("serbatoio", 40, 40), ("serbatoio", -40, -40), ("serbatoio", 40, -40)],
    "pershing": [("hangar", -80, 60), ("hangar", 80, 60), ("hangar", 0, -60), ("torre_guardia", 150, 120), ("torre_guardia", -150, -120)],
    "gama": [("ricovero_gama", -120, 60), ("ricovero_gama", 0, 60), ("ricovero_gama", 120, 60), ("ricovero_gama", -120, -60), ("ricovero_gama", 0, -60), ("ricovero_gama", 120, -60),
             ("torre_guardia", 220, 150), ("torre_guardia", -220, -150)],
    "radome": [("radome", -25, 0), ("radome", 25, 0), ("blocco_caserma", 0, -40)],
    # S-75: sei rampe in cerchio attorno al radar di tiro (mil-airfields, Kroppen, [B]); il raggio è STIMA
    "s75": [("rampa_s75", round(120 * math.sin(math.radians(a))), round(120 * math.cos(math.radians(a)))) for a in range(0, 360, 60)] + [("cabina_fan_song", 0, 0)],
    "hawk": [("an_mpq50_par", 0, 0), ("an_mpq55_cwar", 30, 20), ("an_mpq57_hpi", -60, 60), ("an_mpq57_hpi", 60, -60),
             ("m192_lanciatore", -120, 80), ("m192_lanciatore", -140, 0), ("m192_lanciatore", -120, -80), ("m192_lanciatore", 120, 80), ("m192_lanciatore", 140, 0), ("m192_lanciatore", 120, -80)],
})

# ---------------------------------------------------------------- i nomi geografici della carta (nodo 22)
# Solo scritte: monti e fiumi, in italiano quando il nome italiano si usa. Il posto è dove sta bene il nome, non un punto misurato.
F_GEO = "conoscenza consolidata; posizione del nome STIMA [B]"
# nome, lat, lon, rilievo o acqua, rango
TOPONIMI = [
    ("RHÖN", 50.47, 9.98, "rilievo", 1), ("VOGELSBERG", 50.52, 9.20, "rilievo", 1), ("SPESSART", 50.03, 9.45, "rilievo", 2),
    ("SELVA DI TURINGIA", 50.68, 10.75, "rilievo", 1), ("HARZ", 51.75, 10.60, "rilievo", 1), ("ODENWALD", 49.60, 9.00, "rilievo", 2),
    ("TAUNUS", 50.25, 8.35, "rilievo", 2), ("WESTERWALD", 50.60, 7.95, "rilievo", 2), ("FICHTELGEBIRGE", 50.03, 11.85, "rilievo", 2),
    ("FRANKENWALD", 50.35, 11.50, "rilievo", 2), ("STEIGERWALD", 49.80, 10.50, "rilievo", 2), ("KNÜLL", 50.90, 9.45, "rilievo", 3),
    ("KELLERWALD", 51.07, 9.00, "rilievo", 3), ("SAUERLAND", 51.20, 8.20, "rilievo", 2), ("SOLLING", 51.72, 9.50, "rilievo", 3),
    ("HAINICH", 51.07, 10.42, "rilievo", 3),
    ("Reno", 50.05, 7.75, "acqua", 1), ("Meno", 50.02, 8.90, "acqua", 1), ("Fulda", 51.00, 9.55, "acqua", 2), ("Werra", 50.80, 10.10, "acqua", 2),
    ("Weser", 51.60, 9.55, "acqua", 1), ("Saale", 51.20, 11.85, "acqua", 2), ("Neckar", 49.40, 9.05, "acqua", 2), ("Lahn", 50.60, 8.20, "acqua", 3),
    ("Mosella", 50.05, 7.45, "acqua", 2), ("Elba", 52.10, 11.75, "acqua", 1), ("Sinn", 50.25, 9.72, "acqua", 3), ("Kinzig", 50.20, 9.20, "acqua", 3),
    ("Unstrut", 51.20, 11.10, "acqua", 3), ("Regnitz", 49.75, 10.97, "acqua", 3),
]
