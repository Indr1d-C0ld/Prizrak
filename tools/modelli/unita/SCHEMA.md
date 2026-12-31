# Le forme delle unità del teatro

`voci.json` è il censimento: 655 voci. Per ogni voce c'è un record in un file `forme_<gruppo>.json`, che è una lista di oggetti JSON.

## Il record

```json
{"id": 12, "famiglia": "aereo", "L": 15.03, "La": 9.45, "H": 5.09, "vernice": "grigio_aereo",
 "fonte": "dossier 11 §2.2", "conf": "M", "forma": {"tipo": "caccia", "n": 1}}
```

- `id`: quello di `voci.json`.
- `file` (nella voce, non nel record; facoltativo): il nome del modello, quando il titolo è cambiato dopo che il modello era già nel mondo. Senza, il nome viene dal titolo.
- `famiglia`: `aereo`, `elicottero`, `corazzato`, `veicolo`, `difesa`, `nave`, `struttura`.
- `L`, `La`, `H`: metri. Lunghezza, larghezza o apertura, altezza. Numeri, mai intervalli: di un intervallo prendi il valore centrale.
- `fonte`: da dove vengono le misure: il dossier o un URL che hai letto davvero. `conf`: `A`, `M` o `B`.
- Se non c'è nessuna fonte: niente `fonte`, e `"stima": "perché: scafo del Leopard 1, come dice il dossier"`, con `conf` `B`. Mai URL inventati, mai una stima spacciata per fonte.
- `vernice`: un materiale della lista qui sotto.
- `rappresenta`: se la riga elenca più mezzi, quali altri questo modello copre.
- `nome`: facoltativo, se il nome della voce è troppo lungo o composto.
- Una voce che ha già un modello esatto: `{"id": 12, "esistente": "an_tps43e"}`, il nome del file in `data/modelli/`. Una col segno ≈ è solo un surrogato: fanne una vera.

## Materiali

`mimetica` (NATO a tre colori), `oliva`, `oliva_chiaro`, `telone`, `khaki`, `deserto`, `metallo`, `gomma`, `apertura`, `vetro`, `antenna`, `missile`, `grigio_aereo`, `grigio_scuro_aereo`, `grigio_chiaro`, `argento`, `bianco`, `crema`, `blu`, `rosso`, `giallo`, `arancio`, `scafo_grigio`, `scafo_scuro`, `scafo_nero`, `scafo_rosso`, `calcestruzzo`, `calcestruzzo_scuro`, `edificio`, `intonaco`, `mattone`, `tetto`, `tetto_scuro`, `legno`, `acciaio`, `pista`, `erba`, `terra`, `roccia`, `acqua`.

## `forma`, per famiglia

Tutto facoltativo salvo `tipo`. Leggi `generatori.py`. In ogni famiglia `extra` aggiunge primitive libere.

- **aereo**: `tipo` `caccia`, `attacco`, `bombardiere`, `linea`, `trasporto`, `turboelica`, `leggero`. Poi: `pos` (ala `bassa`, `media`, `alta`), `freccia` (gradi), `punta` (rastremazione, corda in punta su corda alla radice), `ala_x` (dove inizia l'ala, frazione di L dal muso), `corda` (frazione di L), `fus_d` (diametro, m), `muso`, `coda`, `n` (motori), `mot` (`fus_coda`, `coda_lato`, `coda_centro`, `ala`, `elica_ala`, `elica_muso`), `mot_d`, `elica_d`, `coda_tipo` (`normale`, `T`, `senza`), `derive` (1 o 2), `der_inclina` (m), `rotodome` (diametro, m), `prese` (true), `tettuccio` (true o false), `stab_ap` (apertura del piano di coda, m). Delta: `punta` piccola, `corda` grande, `coda_tipo` `senza`. Geometria variabile: la freccia a metà e la `La` a metà.
- **elicottero**: `L` è la fusoliera con la coda, `La` il diametro del rotore. `tipo` `attacco` per i sottili. `fus_l`, `fus_a`, `fus_la`, `corpo_f`, `rotore_d`, `rotore_coda_d`, `carrello` (`pattini`, `ruote`), `stub` (apertura delle alette armate, m). Rotori in tandem o coassiali: `extra`.
- **corazzato**: `L` senza cannone. `treno` (`cingoli`, `ruote`), `assi`, `ruota_r`, `scafo_h`, `pendenza`, `torretta` (`carro`, `piccola`, `casamatta`, `nessuna`), `torre_x`, `torre_l`, `torre_la`, `cannone_l` (m, oltre la torretta), `cannone_r`, `casamatta_da`.
- **veicolo**: `tipo` `camion_telone`, `camion_furgone`, `cisterna`, `pianale`, `autobus`, `auto`, `jeep`, `locomotiva`, `vagone`. `assi`, `ruota_r`, `cabina_l`, `cabina_f`, `cassone` (materiale), `tetto`, `capote`.
- **difesa**: `base` (`cingoli`, `ruote`, `rimorchio`, `fissa`, `nessuna`), `base_h`, `base_r`, `assi`, e `apparati`, una lista dal basso in alto: `{"tipo":"cabina","l","la","h"}`; `{"tipo":"radar_lastra","la","h","z","giri","x","nome"}`; `{"tipo":"radar_piatto", ...}`; `{"tipo":"missili","n","l","r","elev","passo","x","z"}`; `{"tipo":"cannoni","n","l","h","la","elev","x"}`. Per i posti a terra: `base` `nessuna`. `nome` diverso per ogni antenna.
- **nave**: z = 0 è il mare, `H` è l'altezza massima sopra il mare, non il pescaggio. `tipo` `fregata`, `motovedetta`, `dragamine`, `mercantile`, `petroliera`, `traghetto`, `sbarco`, `sottomarino`. `bordo` (m), `prua_f`, `sovrastrutture` (lista di `[x_frazione, lunghezza_frazione, larghezza_frazione, altezza_frazione]`), `sov_m`, `albero`, `albero_x`, `cannone`, `stive`, `fumaiolo`, `fumaiolo_x`, `falsatorre_l`.
- **struttura**: `tipo` `casa`, `capannone`, `blocco`, `hangar`, `torre`, `ciminiera`, `serbatoio`, `traliccio`, `ponte`, `vuoto` (solo `extra`). `muro_f`, `tetto`, `rastrema`, `piani`, `piloni`, `punta`.

## `extra`: primitive libere

Coordinate in metri, x avanti, y a destra, z in alto, z = 0 al suolo. Per le strutture x e y sono centrate: da −L/2 a L/2. `m` è un materiale.

- `{"p":"scatola","da":[x,y,z],"a":[x,y,z],"m":"..."}`
- `{"p":"cilindro","da":[x,y,z],"a":[x,y,z],"r0":1,"r1":0.5,"n":8,"m":"..."}`
- `{"p":"tetto","da":[x,y,z],"a":[x,y,z],"h":3,"m":"..."}` (colmo lungo x)
- `{"p":"cupola","c":[x,y,z],"r":5,"m":"..."}`
- `{"p":"asta","da":[x,y,z],"a":[x,y,z],"s":0.1,"m":"..."}`
- `{"p":"solido","punti":[[x,y,z],...],"m":"..."}` (inviluppo convesso)
- `{"p":"parte","nome":"antenna","perno":[x,y,z],"asse":[0,0,1],"giri_min":6,"pezzi":[...]}` (una parte che ruota)

Massimo 600 facce a modello; un cilindro da 8 fa 10 facce. Le cose note e di forma particolare (il Duomo di Francoforte, la Fernsehturm, il Ponte del Bosforo) meritano `tipo: vuoto` ed `extra`: che si riconoscano, in poche forme giuste.

## Una voce che elenca più cose

Fai un modello che le rappresenti: il più tipico, e `rappresenta` per gli altri. Un sito («Fascia di confine», «Cava, campo sportivo») diventa un piccolo insieme con `extra`, con la dimensione vera dell'insieme. Una voce nel censimento va coperta sempre.

## Le voci aggiunte

Il censimento in `voci.json` riunisce più cose in una riga. Le cose che meritano un modello proprio, o che nel censimento non c'erano, stanno nei file `forme_agg_<gruppo>.json`, con un id da 1000 in su e la voce dentro il record:

```json
{"id": 1001, "voce": {"nome": "Mulino ad acqua", "categoria": "Civile", "genere": "Strutture", "teatro": "Fulda", "dossier": "15 §17.1", "da_voce": 604},
 "famiglia": "struttura", "L": 14, "La": 9, "H": 11, "vernice": "intonaco", "stima": "perché...", "conf": "B", "forma": {"tipo": "casa"}}
```

`categoria` e `genere` sono quelli del censimento. `da_voce` è la voce composta da cui viene, se c'è. La voce composta resta: raffigura il sito o il tipo insieme.
