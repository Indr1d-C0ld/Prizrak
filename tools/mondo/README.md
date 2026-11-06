# Il mondo del teatro

Popola tutti i 360 × 367 km. Dalla radice del progetto:

```
python3 -I tools/mondo/scarica_osm.py   # una volta sola: in data/grezzi/osm/
python3 -I tools/mondo/genera.py        # circa 6 minuti: data/mondo/mondo.bin e ostacoli.bin
```

| File | Cosa contiene |
|---|---|
| `genera.py` | Il generatore. Le regole sul 1986 stanno nelle note del codice |
| `singoli.json` | Oggetti con nome, posizione e fonte (o stima) |
| `militare.json` | Famiglie di disposizione delle basi, a chi vanno, linea e dispositivo del confine |
| `data/mondo/ricette.toml` | Che cosa genera il motore in una cella abitata, per classe CORINE |
| `data/mondo/traffico.toml` | Chi gira su strade, ferrovie e fiumi: scritto da `genera.py` |

## Formato di `mondo.bin`

Little endian: `MON1`; `u32` modelli, ognuno `u16` lunghezza e nome; `u32` celle, ognuna `u32` con colonna (12 bit), riga (12), codice (4), direzione della strada (4); `u32` punti, ognuno `u16` modello, `u8` prua, un byte libero, `f32` x e y in metri; `u32` linee, ognuna `u8` genere (più 16 nella RDT), tre liberi, `u32` punti, `f32` x e y.

`ostacoli.bin`: `OST1`, `u32` quanti, poi `f32` x, y, raggio, altezza. Solo ciò che è alto 25 m o più. È simulazione: se cambia, può cambiare l'impronta del pilota.

## Fonti e limiti

- **CORINE 1990** (© EEA) per il tessuto; **OpenStreetMap** (© contributori, ODbL) per oggetti e strade. `mondo.bin` e `ostacoli.bin` sono database derivati, sotto la stessa licenza.
- **OSM è di oggi.** Tolti per regola: pale eoliche; antenne senza nome o in città; pozzi senza torre; gasometri senza nome. Il resto è presunto del 1986, [B]. Le secondarie sono come oggi.
- **Stime [B]:** passo dei tralicci 380 m e posizione lungo il tracciato; densità delle fattorie isolate (una ogni 900 celle di campi); case dei paesi ridotte per il costo di disegno; tutte le disposizioni delle basi; ricette degli abitati.
- **Reparti noti solo per la città:** 40 voci di `militare.json`, non posate: la base finirebbe nell'abitato.
- **Dove il catalogo ha già una pianta** resta quella, perché si rompe: 11 oggetti di `singoli.json` non sono posati (Point Alpha, Wasserkuppe, Brocken, Inselsberg, Borken).
- **Philippsthal–Vacha** non era un valico nel 1986, secondo de.wikipedia e altre fonti: il dossier 08 §4.7 e la voce 434 vanno corretti. Qui sta come tratto di confine.
- **I numeri dei corpi stanno nel gioco salvato:** blocco e posizione nell'elenco identificano un corpo fra una sortita e l'altra e sui nastri. Se si rigenera `mondo.bin`, o cambiano le ricette, quei numeri cambiano: i danni delle partite vecchie finirebbero su corpi diversi.
