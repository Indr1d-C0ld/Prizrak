# Formato dei modelli 3D (`data/modelli/<nome>.toml`)

Letto dal motore (`engine/grafica`, resa a facce piatte come la tavola del Prizrak). Un file per modello.

```toml
nome = "AN/MPQ-57 HPI"                 # nome leggibile
categoria = "radar"                     # radar, lanciatore, veicolo, generatore, posto_comando, struttura,
                                        # velivolo, arma, nave
fonti = ["dossier 12 §…", "…"]          # da dove vengono misure e forme, con la confidenza
dimensioni_m = [6.1, 2.4, 3.5]          # lunghezza (x), larghezza (y), altezza (z) d'ingombro

# materiali: vernice e gradino da 0 a 15 come nelle tavole (tools/stile/palette.py: indice(nome, gradino)),
# oppure un indice fisso della palette senza luce
[materiali]
pelle = ["verde", 9]
antenna = ["grigio chiaro", 11]
ombra = ["fisso", 32]

[geometria]
# metri; x avanti (per i veicoli il muso), y a destra, z in alto; origine al suolo al centro dell'ingombro
vertici = [[0.0, 0.0, 0.0], [1.0, 0.0, 0.0], ...]
# poligoni convessi, vertici in senso antiorario visti da fuori (la normale esce dal solido)
facce = [[0, 1, 2, 3], ...]
materiali_facce = ["pelle", ...]       # uno per faccia

# parti mobili (facoltative): un intervallo di facce che ruota attorno a un perno
[[parti]]
nome = "antenna"
perno = [0.0, 0.0, 2.8]
asse = [0.0, 0.0, 1.0]                  # rotazione col verso della regola della mano destra
facce = [40, 95]                        # dalla faccia 40 alla 95 compresa
giri_min = 20.0                         # rotazione continua; 0 = la comanda il motore (brandeggio dell'HPI)
```

Regole: niente facce degeneri, niente vertici non usati, al massimo circa 600 facce per modello (budget del dossier 14).

Il file `data/siti/<nome>.toml` dispone i modelli di un sito: per ogni elemento modello, posizione in metri rispetto
al centro del sito (x est, y nord), prua in gradi e un ruolo («par», «cwar», «hpi», «lanciatore», «bcc», …).
