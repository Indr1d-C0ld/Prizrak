# Il mondo del teatro

Popola tutti i 360 × 367 km. Dalla radice del progetto:

```
python3 -I tools/mondo/scarica_osm.py --scarica          # una volta sola: in data/grezzi/osm/. Senza opzione dice che cosa manca
python3 -I tools/mondo/genera.py                         # confronta traffico.toml: non scrive
python3 -I tools/mondo/genera.py --scrivi mondo/traffico.toml
python3 -I tools/mondo/genera.py --uscita CARTELLA       # rifà tutto altrove, mondo.bin e ostacoli.bin compresi: circa 6 minuti
```

| File | Cosa contiene |
|---|---|
| `genera.py` | Il generatore. Le regole sul 1986 stanno nelle note del codice |
| `singoli.json` | Oggetti con nome, posizione e fonte (o stima) |
| `militare.json` | Famiglie di disposizione delle basi, a chi vanno, linea e dispositivo del confine |
| `data/mondo/ricette.toml` | Che cosa genera il motore in una cella abitata, per classe CORINE |
| `data/mondo/traffico.toml` | Chi gira su strade, ferrovie e fiumi: scritto da `genera.py` |
| `data/mondo/lotti/*.toml` | Gli oggetti aggiunti dalla 1.16.0 in poi, scritti a mano. Sotto, «I lotti» |
| `lotti.py` | Controlla i lotti e guarda che cosa c'è già in un posto. Non scrive niente in `data/` |

> **Dalla 1.16.0 `mondo.bin`, `ostacoli.bin` e `ricette.toml` sono congelati.** Rigenerarli sposta su altri corpi i danni riportati nei nastri, e i nastri divergono. `genera.py` in `data/` non li scrive mai, nemmeno a chiederlo. Oggi si ferma anche con `--uscita`: `militare.json` nomina dei luoghi che il catalogo non ha più, e lo dice prima di cominciare (`docs/16` §1.4). Si aggiunge con un lotto, si toglie con una lapide. Una prova controlla lo SHA-256 dei due file e di ogni lotto pubblicato.

## Formato di `mondo.bin`

Little endian: `MON1`; `u32` modelli, ognuno `u16` lunghezza e nome; `u32` celle, ognuna `u32` con colonna (12 bit), riga (12), codice (4), direzione della strada (4); `u32` punti, ognuno `u16` modello, `u8` prua, un byte libero, `f32` x e y in metri; `u32` linee, ognuna `u8` genere (più 16 nella RDT), tre liberi, `u32` punti, `f32` x e y.

`ostacoli.bin`: `OST1`, `u32` quanti, poi `f32` x, y, raggio, altezza. Solo ciò che è alto 25 m o più. È simulazione: se cambia, può cambiare l'impronta del pilota.

## I lotti

Un lotto è un file di testo in `data/mondo/lotti/`, che il gioco legge all'avvio col teatro. Aggiunge oggetti senza spostare quelli che ci sono. Un modello nuovo si fa prima, come dice `tools/modelli/README.md`; quando entra in un lotto è congelato, e il suo rigo va in `engine/test/modelli_congelati_123.txt`.

```toml
lotto = 2                      # da 1 a 65535, mai riusato
dalla = "1.17.0"               # la versione che lo porta: un nastro di prima non lo vede
nome = "Sickels, i mezzi"

[[posto]]
nome = "Aeroporto di Sickels, parco mezzi"
fonti = ["dossier 08 §4.5 [M]"]        # obbligatorie
natura = "STIMA: numero e disposizione" # obbligatoria: di che natura sono i numeri

[[posto.cosa]]
uid = 1                        # mai riusato e mai cambiato dentro il lotto
modello = "unita/u171_m49_autocisterna"   # sotto data/modelli, senza .toml; più basso di 25 m
parte = "militare"             # o "civile": conta per i civili colpiti e per la foto
lat = 50.542
lon = 9.645
prua = 90                      # gradi, il muso del modello
presenza = [0.8, 1.0, 0.2, 0.1] # guerra fredda, crisi, guerra limitata, guerra convenzionale
ore = [[7, 17], [], [], []]    # facoltativa: la fascia dell'ora del decollo, per gradino; [] sempre
nota = "facoltativa"

[[lapide]]                     # nasconde un corpo che c'è già
motivo = "sta sulla carreggiata"
fonti = ["CONTO: a 2 m dall'asse"]
blocco = 6948                  # un corpo di mondo.bin: i due numeri li dà il gioco, id = blocco << 32 | indice
indice = 64
modello = "unita/u2056_baracca_prefabbricata"   # per controllo
# oppure, per un oggetto di un altro lotto:  lotto = 1  e  uid = 3
```

**Come si fa un lotto**

1. `python3 -I tools/mondo/lotti.py --attorno 50.542 9.645 300` dice che cosa c'è già lì: corpi, catalogo, strade, pendenza, suolo.
2. Si scrive il file. `python3 -I tools/mondo/lotti.py` lo controlla: compenetrazioni, scarpate, carreggiate, acqua, limiti di `docs/16` §5.3, fonti.
3. `--pianta /tmp/p.svg 50.542 9.645 300` disegna la pianta. Poi lo si guarda nel gioco, ai quattro gradini.
4. All'uscita della versione si aggiunge lo SHA-256 (`--sha`) all'elenco in `engine/test/prove_lotti_122.cpp`. **Da lì il file non si tocca più.**

**Per correggere un lotto pubblicato** se ne fa uno nuovo: una lapide sull'oggetto sbagliato e, se serve, l'oggetto giusto.

Un file sbagliato si salta intero, col motivo sul terminale e un avviso nella riga di diagnostica del volo; il resto del mondo resta com'è. Due file con lo stesso numero di lotto si saltano tutti e due.

## Fonti e limiti

- **CORINE 1990** (© EEA) per il tessuto; **OpenStreetMap** (© contributori, ODbL) per oggetti e strade. `mondo.bin` e `ostacoli.bin` sono database derivati, sotto la stessa licenza.
- **OSM è di oggi.** Tolti per regola: pale eoliche; antenne senza nome o in città; pozzi senza torre; gasometri senza nome. Il resto è presunto del 1986, [B]. Le secondarie sono come oggi.
- **Stime [B]:** passo dei tralicci 380 m e posizione lungo il tracciato; densità delle fattorie isolate (una ogni 900 celle di campi); case dei paesi ridotte per il costo di disegno; tutte le disposizioni delle basi; ricette degli abitati.
- **Reparti noti solo per la città:** 40 voci di `militare.json`, non posate: la base finirebbe nell'abitato.
- **Dove il catalogo ha già una pianta** resta quella, perché si rompe: 11 oggetti di `singoli.json` non sono posati (Point Alpha, Wasserkuppe, Brocken, Inselsberg, Borken).
- **Philippsthal–Vacha** non era un valico nel 1986, secondo de.wikipedia e altre fonti: il dossier 08 §4.7 e la voce 434 vanno corretti. Qui sta come tratto di confine.
- **I numeri dei corpi stanno nel gioco salvato:** blocco e posizione nell'elenco identificano un corpo fra una sortita e l'altra e sui nastri. Se si rigenera `mondo.bin`, o cambiano le ricette, quei numeri cambiano: i danni delle partite vecchie finirebbero su corpi diversi.
