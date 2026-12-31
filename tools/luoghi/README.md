# I luoghi del teatro

Il catalogo unico di ciò che esiste nel teatro di Fulda nel 1986, a lotti. Primo lotto: città, aeroporti, centrali. Secondo: basi e reparti, radar e posti d'ascolto, SAM.

| File | Che cosa fa |
|---|---|
| `catalogo.py` | le voci, ognuna con fazione, anni, confidenza e fonte, e le piante delle centrali |
| `costruisci.py` | controlla le voci coi poligoni CORINE 1990 di `data/grezzi/clc1990_teatro/` e rifà `data/luoghi/luoghi.toml` |

Dalla radice del progetto:

```bash
python3 -I tools/luoghi/costruisci.py                                # lo rifà e lo confronta, mezzo minuto: non scrive
python3 -I tools/luoghi/costruisci.py --scrivi luoghi/luoghi.toml    # lo scrive
```

Servono i poligoni in `data/grezzi/`, fuori da git: se mancano lo dice e si ferma. Voci con pianta o pista solo in fondo (`docs/16` §1).

## Regole

- **Confidenza.** A: fonte primaria o dossier con fonte [A]. M: fonte secondaria o conoscenza consolidata, con la posizione controllata. B: da verificare; la voce lo dice.
- **Aeroporti.** La posizione è il baricentro del poligono CORINE 124 del 1990: una misura, indipendente dal nome. Il nome e l'uso vengono da dossier, `usarmygermany.com`, `mil-airfields.de`, `16va.be` o conoscenza consolidata. Per le basi sovietiche non si scrivono i reggimenti: le fonti non concordano.
- **Piste.** La direzione è quella nota per Francoforte, Ramstein, Norimberga e Kassel; per le altre è il lato lungo del poligono, STIMA, e la lunghezza è l'85% di quel lato, fra 800 e 4000 m.
- **Centrali.** Nomi e anni da dossier 15 e 19 e da de.wikipedia. Le altezze delle torri di Grafenrheinfeld, Biblis, Würgassen e Staudinger sono del dossier 19; tutte le altre piante sono STIMA. La posizione si controlla contro le aree industriali CORINE 121: `Dettingen`, `Arzberg`, `Wölfersheim`, `Buschhaus` e `Veltheim` ne restano oltre 2,5 km e sono da rivedere.
- **Città.** Dai 100 000 abitanti circa in su, più quelle dei dossier; il rango decide la scala a cui si vedono. Coordinate dei centri storici, controllate contro gli abitati CORINE 111 e 112. Popolazioni del 1986: non ancora.
- **Basi, radar, SAM.** `pianta` solo se si conosce il sito, o la STIMA è dichiarata; altrimenti la voce è solo sulla carta, nella città del reparto. A est forze sovietiche e, dal nodo 21, della RDT (dossier 13 §3.4). Il nostro lato è inerte; dei NATO sono vivi solo i siti in `data/scenari/slice_fulda.toml`, quando la missione li accende. Hanno comunque la loro `pianta`: da spenti stanno nel mondo, da accesi il motore toglie quella del catalogo (`VoloProva::istanze_luoghi`).
- **La base del Prizrak** («Oggetto «Sosna»», dossier 26) è un'invenzione di progetto dichiarata: sta in `BASI_DEL_PROGETTO` del catalogo, con posizione, direzione e lunghezza della pista del progetto (le stesse di `engine/app/scena_missione.cpp`), non dal CORINE. Dalla 0.88.1 lo strumento rifà `data/luoghi/luoghi.toml` byte per byte (prima perdeva la Sosna e dava «sam» al FRR-51, corretti a mano nel file).
- Una voce non si aggiunge senza fonte. Dove non si sa, si scrive «da verificare» nell'uso, non si inventa.

## Formato di `data/luoghi/luoghi.toml`

`[[luogo]]`: `nome`, `tipo` (`citta`, `aeroporto`, `centrale`, `base`, `radar`, `sam`), `lat`, `lon`, `rango` (1 a tutto il teatro, 2 sotto i 400 m per pixel, 3 sotto i 120), `fazione` (`nato`, `patto`, `civile_rft`, `civile_rdt`), `conf`, `fonte`. Aeroporti: `uso`, e `pista_prua`, `pista_m` se c'è una pista dura da disegnare. Centrali: `combustibile`, `pianta`, e `mw`, `in_rete`, `chiusa` se noti. `[piante.<nome>]`: `elementi`, modelli con `x` e `y` in metri dal centro.

`segno`, dedotto da nome e uso in `costruisci.py`: il segno sulla carta (dossier 20 §3). `[[toponimo]]`: `nome`, `lat`, `lon`, `genere` (`rilievo`, `acqua`), `rango`, `fonte`, solo scritte sulla carta.
