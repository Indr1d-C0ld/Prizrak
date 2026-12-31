# Terreno: dati per il motore

Strumenti che preparano rilievo, copertura del suolo e acque delle zone giocabili nel formato che il motore
(`engine/`) legge. Per ora c'è il teatro di Fulda nel 1986: il riquadro della vertical slice (dossier 08 §4) al centro e otto uguali attorno.

| File | Che cosa fa |
|---|---|
| `costruisci_fulda.py` | scarica le fonti che mancano e rifà `quote.ter`, `suolo.ter` e `terreno.toml` |
| `verifica_fulda.py` | rilegge i tre file, controlla quote note e fiumi, confronta `anteprima.png` |
| `spianate.py` | rifà `spianate.toml`: le piste sulle loro spianate, dal catalogo dei luoghi |
| `luoghi.py` | riquadro, luoghi con quota nota, punti di controllo dei fiumi |

## Procedura

Dalla radice del progetto:

```bash
python3 -I tools/terreno/costruisci_fulda.py                         # dice che cosa farebbe: non scrive e non va in rete
python3 -I tools/terreno/costruisci_fulda.py --controlla --scarica   # rifà i tre file e confronta quote.ter e suolo.ter
python3 -I tools/terreno/costruisci_fulda.py --uscita CARTELLA --scarica
```

In `data/` si scrive solo con `--scrivi terreno/fulda/quote.ter …`. Senza opzioni confronta e non scrive; `--scrivi NOME`, `--uscita CARTELLA` e il resto sono in testa a `tools/guardia.py`. `terreno.toml` porta la data in cui si fa, quindi non torna mai uguale.

```bash
python3 -I tools/terreno/verifica_fulda.py
```

- Servono Python 3.11 o successivo, NumPy, Pillow e SciPy (solo per la verifica); nessuna installazione con sudo.
- I download finiscono in `data/grezzi/` (fuori da git), ognuno nella sua cartella: `dem_glo90/` e `clc1990/`. Se
  i file ci sono già, lo script non li riscarica. I file scaricati si leggono soltanto: TIFF con Pillow e JSON con
  `json`.
- Lo script importa in sola lettura il priority-flood di `tools/stile/carta.py` (`_riempi_conche`).
- Tempo: circa 6 minuti con le fonti già scaricate (la parte lenta è il priority-flood in Python puro sulla griglia
  idrografica di 4089 × 4190 celle); la prima volta si aggiunge il download, circa 90 MB di tasselli e 230 MB di poligoni.
- CORINE: il servizio dà errore 500 sulla pagina con i poligoni più grandi, e lo script la chiede a metà. Le pagine e il conteggio differiscono di un poligono.
- Sotto i 50° N i tasselli hanno 3″ in longitudine invece di 4,5″: lo script li riporta a 4,5″ per fare un mosaico solo. Il riquadro di partenza non ne risente.
- I prodotti stanno in `data/terreno/fulda/`. La verifica esce con codice 1 se un controllo fallisce.

## Riquadro, proiezione e griglia

- Teatro: da 48,95° a 52,25° N e da 7,35° a 12,45° E. Il riquadro di partenza (da 50,05° a 51,15° N, da 9,05° a 10,75° E; `docs/00_VISIONE.md` §16, dossier 08 §4.1) è al centro, e le sue celle si ricopiano dal tag `v0.16.0`: la verifica lo controlla. Prima di ricopiarle differivano 0 quote e 115 468 celle di suolo su 1 814 240, cioè la maglia del bosco misto, ancorata alla griglia, e i fiumi ricalcolati.
- Al confine del centro i fiumi combaciano entro pochi passi, ma qualche ruscello nasce esattamente sul confine: sono i tratti che nel vecchio calcolo stavano sotto la soglia del bacino.
- Ai bordi del teatro il bacino è sottostimato: il Reno, il Meno e il Neckar entrano da fuori e all'inizio contano solo i poligoni CORINE, con le linee larghe almeno 100 m.
- L'errore della proiezione: il coseno è quello di 50,6°, quindi le distanze est-ovest sono esatte al centro e sbagliate del 3,5% circa ai bordi nord e sud.
- Piano locale equirettangolare attorno al centro del riquadro (lat_c = 50,6°, lon_c = 9,9°), con gli angoli in
  radianti e R = 6 371 000 m:
  - x = (lon − lon_c) · cos(lat_c) · R, verso est;
  - y = (lat − lat_c) · R, verso nord.
- Celle quadrate da 90 m allineate agli assi, centrate sul centro del riquadro e in numero sufficiente a coprirlo
  tutto: **4000 colonne × 4078 righe** (360 × 367 km). Il centro della cella nord-ovest è a
  x = −179 955 m, y = 183 465 m. Il riquadro di partenza comincia a colonna 1333, riga 1359. La cella (r, c) ha centro x = x₀ + 90·c, y = y₀ − 90·r.
- Le quote si ricampionano in modo bilineare sui centri dei pixel del GLO-90. I tasselli Copernicus sono
  *PixelIsPoint*: il pixel nord-ovest cade esattamente sul grado intero (per esempio 52° N, 9° E per `N51_00_E009`).
  A queste latitudini il passo è 3″ in latitudine e 4,5″ in longitudine (1200 × 800 pixel per tassello).

## Formato

Tutto little endian, senza riempimento fra i campi. Riga 0 = nord, colonna 0 = ovest; le righe si susseguono da nord
a sud e ognuna va da ovest a est (indice = riga · colonne + colonna).

### `quote.ter`

| Byte | Tipo | Campo | Valore a Fulda |
|---|---|---|---|
| 0 | char[4] | firma | `TER1` |
| 4 | u16 | colonne | 4000 |
| 6 | u16 | righe | 4078 |
| 8 | f32 | lato della cella (m) | 90 |
| 12 | f64 | lat_c (gradi) | 50,6 |
| 20 | f64 | lon_c (gradi) | 9,9 |
| 28 | f32 | x della colonna 0 (m, centro della cella) | −59 985 |
| 32 | f32 | y della riga 0 (m, centro della cella) | 61 155 |
| 36 | f32 | scala | 0,1 |
| 40 | f32 | offset | −100 |
| 44 | u16 × colonne × righe | valori | — |

Quota in metri = valore · scala + offset: da −100 m a 6453,5 m a passi di 10 cm. Le quote sono sul geoide EGM2008.
Il file pesa 44 + 2 · colonne · righe byte (3 628 524 a Fulda).

### `suolo.ter`

| Byte | Tipo | Campo |
|---|---|---|
| 0 | char[4] | firma `SUO1` |
| 4 | u16 | colonne |
| 6 | u16 | righe |
| 8 | u8 × colonne × righe | classe, sulla stessa griglia di `quote.ter` |

| Classe | Nome | Codici CORINE 1990 |
|---|---|---|
| 0 | campi | 211–213, 221–223, 241, 242 |
| 1 | prati e pascoli | 142, 231, 243, 244, 321–323, 411, 412, 421 |
| 2 | bosco di latifoglie | 311, 324, metà di 313 |
| 3 | bosco di conifere | 312, metà di 313 |
| 4 | acqua (fiumi, laghi) | 511, 512, 521–523, più i fiumi tracciati sul rilievo |
| 5 | abitato | 111, 112, 141 |
| 6 | industria e cave | 121–124, 131–133, 422 (le discariche di potassa sono 131 o 132) |
| 7 | roccia e terreno nudo | 331–335, 423 |

### `terreno.toml`

Metadati per il motore e per i crediti: riquadro, proiezione, griglia, codifica, quote minima e massima, tabella e
percentuali delle classi, controllo dei fiumi, fonti con URL, licenze, attribuzioni ed epoche.

## Copertura del suolo

- Fonte: **CORINE Land Cover 1990**, vettoriale, dal servizio pubblico dell'EEA (dossier 08 §1.3: per la Germania è la
  fonte più vicina al 1986, con immagini intorno al 1990). I poligoni (unità minima 25 ha) si chiedono in WGS84 a pagine
  da 1000 e si salvano come JSON in `data/grezzi/clc1990/`.
- I poligoni si proiettano sul piano locale e si rasterizzano a 30 m, dal più grande al più piccolo (così le isole
  dentro i buchi restano sopra); ogni cella da 90 m prende la classe più frequente dei suoi 9 punti. Le poche celle
  rimaste senza poligono, nelle fessure fra poligoni vicini, prendono la classe di una vicina.
- Il **bosco misto** (313) non ha una classe sua: si divide a macchie di 3 × 3 celle (270 m), metà latifoglie e metà
  conifere, con un hash fisso (stesso risultato a ogni costruzione).

## Fiumi

CORINE disegna l'acqua solo dove è larga almeno 100 m: Fulda, Werra, Haune, Fliede e Sinn non ci sono. Si tracciano
quindi sul rilievo, come la carta della tavola 7:

1. DEM su una griglia allargata con le stesse celle: 3 km a ovest, 60 km a est (l'alta Werra nasce fuori dal
   riquadro, per questo servono anche i tasselli `N50_E011` e `N51_E011`), 5 km a nord e a sud;
2. una passata di media 3 × 3, per togliere un po' del rumore delle chiome;
3. priority-flood (`_riempi_conche` di `tools/stile/carta.py`): le conche si riempiono con una pendenza minima di
   1 cm per cella, così l'acqua trova sempre un'uscita;
4. D8: ogni cella scarica nella vicina con la pendenza più forte; l'accumulo dà il bacino di ogni cella;
5. diventa acqua ogni cella con un bacino di almeno 50 km²; per i cinque fiumi principali anche il corso a valle del
   primo punto di controllo (`luoghi.py`, agganciato alla cella col bacino più grande entro 1 km), se il bacino lì
   è ancora più piccolo: succede alla Fulda sotto Gersfeld e alla Sinn sotto Wildflecken;
6. dove il corso scende in diagonale si aggiunge la più bassa delle due celle di lato: l'acqua è 4-connessa, senza
   varchi a scacchiera.

Lo script segue ogni fiume principale da monte e misura quanto passa vicino agli abitati che deve attraversare; la
verifica controlla sul file che quei punti tocchino la stessa componente d'acqua. Una cella d'acqua è larga 90 m,
mentre i fiumi veri del riquadro sono larghi 20–60 m.

## Risultati della costruzione del 3/11/2026

- Quote da 108,2 a 985,3 m (attese circa 105–986), mediana 353 m. Wasserkuppe 944 m, Fulda 269 m: le 12 quote note
  di `luoghi.py` stanno entro 12 m dai valori del dossier 08 §4.2.
- Classi: campi 36,3%, prati 15,6%, latifoglie 21,7%, conifere 21,0%, acqua 1,2%, abitato 3,9%, industria e cave
  0,4%, roccia 0%. Monte Kali (Heringen, 504 m nel DSM), le discariche presso Philippsthal e quella di Neuhof-Ellers
  sono classe 6.
- I cinque fiumi passano entro 1,6 km dai loro abitati di controllo e sono continui.

## Limiti noti

- Il GLO-90 è un **modello di superficie** del 2011–2015: le quote comprendono le chiome (20–30 m nei boschi) e gli
  edifici. Il dossier 08 §1.1 propone di sottrarre un'altezza della chioma per classe; qui non si fa.
- Le **discariche di potassa** della Werra (Monte Kali a Heringen) hanno nel DEM la quota di oggi, più alta che nel
  1986 (dossier 08 §1.7, lacuna 13).
- La copertura del suolo è del 1990 circa, non del 1986.
