# Formato delle armi (`data/armi/<nome>.toml`) e della vulnerabilità (`data/danni/<nome>.toml`)

Letti dal motore (`engine/nucleo/armi`): punto materiale a 3 gradi di libertà con resistenza, spinta a fasi e guida.
Unità SI; angoli in gradi; un file per arma. Ogni valore con la fonte e la confidenza [A]/[M]/[B] nei commenti.

## Arma

```toml
nome = "MIM-23B"
tipo = "missile"                 # missile, bomba_guidata, bomba
massa_kg = 635.0                 # al lancio
massa_vuota_kg = 446.0           # a motore esaurito
diametro_m = 0.37                # per l'area di riferimento
lunghezza_m = 5.03
# resistenza: Cd per Mach (sull'area di riferimento π·d²/4)
cd_mach = [0.0, 0.8, 1.0, 1.2, 2.0, 3.0]
cd = [0.30, 0.32, 0.55, 0.50, 0.38, 0.30]
# spinta a fasi (motore a doppia spinta: boost e sostegno); vuoto per le bombe
[[fasi]]
durata_s = 5.0
spinta_n = 0.0
# guida
[guida]
tipo = "sar"                     # sar (semiattiva, serve l'illuminatore), laser, comando, nessuna
navigazione = 4.0                # costante N' della navigazione proporzionale
g_max = 20.0                     # fattore di carico massimo di manovra
finezza_max = 2.0                # facoltativo: portanza su resistenza massima, la portanza costa resistenza indotta
cercatore_cono_deg = 45.0        # semi-angolo entro cui il cercatore vede il bersaglio o la macchia laser
ritardo_guida_s = 0.5            # dopo il lancio o lo sgancio, prima di guidare
portata_min_m = 1500.0
portata_max_m = 40000.0
quota_min_m = 60.0
quota_max_m = 17700.0
tempo_volo_max_s = 80.0          # poi si autodistrugge o cade
# facoltativo: la finestra di sgancio di una bomba guidata (kab500l.toml dice come misurarla)
[finestra]
caduta_s = [14.0, 20.0]          # tempo di caduta senza guida
corto_m = [-2000.0, -2750.0]     # quanto prima del punto balistico, in metri dell'indice di sgancio
lungo_m = [1000.0, 1000.0]       # quanto dopo
laterale_m = [750.0, 1400.0]     # quanto di lato
balistico_m = 50.0               # senza guida
velocita_m_s = 222.0             # al suolo, quella della misura: più piano la finestra si stringe
# spoletta e testata
[testata]
tipo = "frammentazione"          # frammentazione, scoppio, penetrante
massa_esplosivo_kg = 30.0        # TNT equivalente, per lo scoppio (dossier 16)
spoletta = "prossimita"          # prossimita, impatto, ritardo
raggio_spoletta_m = 15.0         # la spoletta di prossimità scatta entro questa distanza
```

## Vulnerabilità (`data/danni/<nome>.toml`)

Per un bersaglio (il Prizrak, o un modello del sito per ruolo): probabilità di distruzione o di danno in funzione della
distanza di passaggio o d'impatto, per tipo di testata, come tabelle.

```toml
nome = "Prizrak"
[[contro]]
testata = "frammentazione"
distanza_m = [0.0, 5.0, 10.0, 15.0, 20.0, 30.0]
p_distruzione = [0.95, 0.85, 0.55, 0.30, 0.12, 0.0]
p_danno = [1.0, 1.0, 0.95, 0.8, 0.5, 0.15]   # danno che non abbatte (per ora: firma e manovra peggiori)
```

Per i modelli del sito, la vulnerabilità sta in `data/danni/sito_ihawk.toml` con una sezione per ruolo
(`[ruoli.hpi]`, `[ruoli.par]`, …) e le stesse tabelle.
