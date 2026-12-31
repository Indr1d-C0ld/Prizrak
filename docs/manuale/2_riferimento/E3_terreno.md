# E3 — Terreno e dati geografici

*Riferimenti: dossier 08 (§1, §4, §5), 15 §16–17, 16 §6.1 e §6.6, 19 §2–3, 20 §4–5, 24 §A3.3; `docs/01_tavole_di_prova.md`
(tavole 5 e 7). Codice: `engine/nucleo/include/nucleo/terreno.hpp`, `engine/nucleo/src/terreno.cpp`,
`engine/nucleo/src/radar.cpp` (linea di vista), `engine/app/luoghi.*`, `engine/app/foglio_carta.*`, `engine/app/vista_carta.hpp`,
`engine/app/stato_teatro.*`, `engine/grafica/src/popolamento.cpp`. Dati: `data/terreno/fulda/` (`quote.ter`, `suolo.ter`,
`terreno.toml`, `spianate.toml`), `data/luoghi/luoghi.toml`, `data/mondo/` (`mondo.bin`, `ostacoli.bin`, `ricette.toml`,
`traffico.toml`), `data/carta/` (`rete.toml`, `rete_elettrica.toml`). Strumenti: `tools/terreno/`, `tools/luoghi/`,
`tools/mondo/`, `tools/carta/`.*

Questo capitolo descrive il dato geografico e il modo in cui il motore lo legge: quote, classi del suolo, piste, crateri,
linea di vista, luoghi, oggetti del mondo, ostacoli, reti. Come si usano in volo la carta, il FIX e i fari è nel volume 1
(capitoli 4 e 12); qui ci sono formule, numeri, formati e fonti. La propagazione radar e il mascheramento dal terreno
sono in C2, la navigazione in C7, l'inseguimento del terreno (Relyef) in B3, i danni in D2 ed E1, il termico in E2.

## E3.1 Cosa simula

Un rettangolo di 360 × 367 km attorno a Fulda, com'era nel 1986: il rilievo vero, da un modello satellitare a 90 m; la
copertura del suolo del 1990 in otto classi; 414 luoghi con nome, fonte e confidenza; circa 1,2 milioni di celle abitate e
345 000 oggetti singoli; strade, ferrovie, fiumi ed elettrodotti; 46 000 ostacoli alti più di 25 m. Il suolo che si vede
è quello che si tocca: ci si schianta contro il rilievo, gli alberi (che il modello comprende), le torri e le ciminiere,
e le bombe scavano crateri che restano da una sortita all'altra.

## E3.2 Stato

*Nel gioco*, all'8/11/2026 (versione 0.73.1; terreno e mondo sono quelli della 0.72.6); riletto alla 0.104.0 (15/12/2026). Le tappe:

| Che cosa | Nodo, versione | Data |
|---|---|---|
| Terreno della slice (122 × 121 km), formato `TER1`/`SUO1`, resa 3D | nodo 2 | 3/11/2026 |
| Carta del teatro, limite della zona, rampa oltre il bordo | nodo 14, 0.14.0; 0.15.1 | 4/11/2026 |
| Teatro 3×3 (360 × 367 km) | nodo 17, 0.17.0 | 5/11/2026 |
| Catalogo dei luoghi, ostacoli dei luoghi | nodi 18, 19, 21 | 5/11/2026 |
| Carta di lavoro e rete da OpenStreetMap | nodo 22, 0.22.0 | 5/11/2026 |
| Rete elettrica a 220 e 380 kV | nodo 28, 0.28.0 | 5/11/2026 |
| Mondo di tutto il teatro (`mondo.bin`, `ostacoli.bin`) | nodo 37, 0.37.0 | 6/11/2026 |
| Crateri nel suolo della simulazione | correzione 0.43.1 | 6/11/2026 |
| Spianata della Sosna; le altre 42 piste spianate | nodo 59, 0.59.0; nodo 66, 0.66.0 | 7/11/2026 |
| Oggetti a terra sul suolo disegnato | 0.70.0 | 8/11/2026 |
| Strato 0 congelato, lotti, identità, lapidi, presenza (§E3.3.9.1) | nodo 122, 1.16.0 | 31/12/2026 |

*Concept* (dossier 08 §3): gli altri teatri (fianco nord, Turchia, Iran, Golfo). *Non previsto per ora*: celle più fini
della slice, chiome tolte dal modello di superficie (E3.6).

## E3.3 Il modello

### E3.3.1 Il teatro: riquadro, proiezione, griglia

Il teatro è il riquadro di partenza del dossier 08 §4.1 (50,05–51,15° N, 9,05–10,75° E) con otto riquadri uguali
attorno: da **48,95 a 52,25° N** e da **7,35 a 12,45° E**. Le celle del riquadro centrale sono identiche a quelle del tag
`v0.16.0` (`tools/terreno/costruisci_fulda.py`, `rimetti_centro`).

**Proiezione.** Piano locale equirettangolare attorno al centro (`Terreno::metri`, `terreno.cpp:314`):

```
x = (lon − lon_c) · cos(lat_c) · R        verso est, metri
y = (lat − lat_c) · R                      verso nord, metri
```

con gli angoli in radianti, *lat_c* = 50,6°, *lon_c* = 9,9°, *R* = 6 371 000 m (`terreno.cpp:19`). La quota *z* è in metri
sul geoide EGM2008 (il modello del geoide terrestre del 2008, a cui il Copernicus riferisce le quote); latitudine e
longitudine sono WGS84 (il sistema di riferimento geodetico mondiale del 1984). `Terreno::gradi` fa l'inverso. Il coseno
è quello del centro: le distanze est-ovest sono esatte a 50,6° e sbagliate ai bordi, del −3,3% a 48,95° N (il piano le
accorcia) e del +3,7% a 52,25° N (le allunga) (CALCOLO: cos(lat)/cos(50,6°) = 1,035 e 0,965).

**Griglia.** Celle quadrate di **90 m**, allineate agli assi: **4000 colonne × 4078 righe**, cioè 360,0 × 367,0 km e
16 312 000 celle. Riga 0 a nord, colonna 0 a ovest; la cella (r, c) ha centro

```
x = x₀ + 90 · c        y = y₀ − 90 · r        con x₀ = −179 955 m, y₀ = 183 465 m
```

Nel motore la griglia si allarga di un margine (E3.3.3): x₀ e y₀ si spostano di 64 celle, e i bordi della zona coi dati
restano a x = ±180 000 m, y = ±183 510 m (`Terreno::ovest`, `est`, `nord`, `sud`).

### E3.3.2 Dalla fonte al file

`tools/terreno/costruisci_fulda.py` fa tutto in un passaggio (circa 6 minuti con le fonti già scaricate). Come ogni strumento che
fa dei file di `data/`, senza opzioni non scrive: `--scrivi` coi nomi dei file, `--uscita` per un'altra cartella (`tools/guardia.py`). I passi:

1. **Rilievo.** Scarica 30 tasselli 1° × 1° del Copernicus DEM GLO-90 (DEM: modello digitale di elevazione; GLO-90: la
   versione mondiale a 3″, circa 90 m) da 48 a 52° N e da 7 a 12° E. I tasselli sono *PixelIsPoint*: il pixel
   nord-ovest cade sul grado intero. Sopra i 50° N il passo è 3″ × 4,5″; sotto, 3″ × 3″, e lo script li riporta a 4,5″
   con un'interpolazione lineare per fare un mosaico solo. Ricampiona in modo **bilineare** sui centri delle celle.
2. **Copertura del suolo.** Scarica dal servizio pubblico dell'EEA (l'Agenzia europea dell'ambiente) i poligoni del
   CORINE Land Cover 1990 (CLC1990: la carta europea dell'uso del suolo, 44 classi, unità minima 25 ha), 61 915 poligoni
   in WGS84. Li proietta e li rasterizza a **30 m** dal più grande al più piccolo (le isole dentro i buchi restano sopra);
   ogni cella da 90 m prende la classe più frequente dei suoi 9 punti; le 763 celle senza poligono prendono quella di una
   vicina. Il bosco misto (CLC 313) si divide a macchie di 3 × 3 celle (270 m), metà latifoglie e metà conifere, con un
   hash fisso.
3. **Fiumi.** CORINE disegna l'acqua solo dove è larga almeno 100 m. Su una griglia allargata (3 km a ovest, 5 km
   negli altri lati) il DEM si media 3 × 3, si riempiono le conche col *priority-flood* (che dà a ogni conca un'uscita con
   1 cm di pendenza per cella) e si calcola il deflusso D8 (ogni cella scarica nella vicina più in pendenza). Diventa
   acqua ogni cella con un bacino di almeno **50 km²**; per Fulda, Werra, Haune, Fliede e Sinn anche il corso a valle del
   loro primo punto di controllo. I tratti diagonali si rendono 4-connessi.
4. **Centro.** Rimette identiche le celle del riquadro di partenza (prima di rimetterle differivano 0 quote e
   115 468 celle di suolo su 1 814 240: il bosco misto e i fiumi ricalcolati).
5. **Scrive** `quote.ter`, `suolo.ter` e `terreno.toml` (metadati, statistiche, fonti, licenze, attribuzioni).

`tools/terreno/verifica_fulda.py` rilegge i file, controlla quote note e continuità dei fiumi e confronta `anteprima.png`.
`tools/terreno/spianate.py` fa `spianate.toml` dal catalogo dei luoghi (E3.3.5). I dati grezzi stanno in
`data/grezzi/` (fuori da git, non si distribuiscono): `dem_glo90/` (124 MB), `clc1990/` e `clc1990_teatro/` (304 MB),
`osm/` (251 MB).

**Formato `quote.ter`** (little endian, senza riempimento; `Terreno::carica`, `terreno.cpp:38`):

| Byte | Tipo | Campo | Valore nel file |
|---|---|---|---|
| 0 | char[4] | firma | `TER1` |
| 4 | u16 | colonne | 4000 |
| 6 | u16 | righe | 4078 |
| 8 | f32 | lato della cella, m | 90 |
| 12 | f64 | lat_c, gradi | 50,6 |
| 20 | f64 | lon_c, gradi | 9,9 |
| 28 | f32 | x della colonna 0 (centro), m | −179 955 |
| 32 | f32 | y della riga 0 (centro), m | 183 465 |
| 36 | f32 | scala | 0,1 |
| 40 | f32 | offset | −100 |
| 44 | u16 × colonne × righe | valori, riga per riga da nord, ogni riga da ovest | — |

*quota = valore · scala + offset*: da −100 a 6453,5 m a passi di 10 cm. Il file pesa 44 + 2 · 16 312 000 =
32 624 044 byte. **`suolo.ter`**: `SUO1`, u16 colonne, u16 righe, poi un u8 per cella con la classe (16 312 008 byte).
Il motore rifiuta un file troncato, di firma sbagliata o con una griglia diversa dalle quote.

### E3.3.3 La quota: interpolazione, maglia, bordo

**Il suolo della simulazione** è la griglia più i crateri (`Terreno::quota`, `terreno.hpp:42`):

```
quota(x, y) = quota_griglia(x, y) + rilievo(x, y)
```

**Interpolazione bilineare** (`quota_griglia`, `terreno.cpp:245`). Con *L* = 90 m:

```
fc = clamp((x − x₀) / L, 0, C − 1,0001)     fr = clamp((y₀ − y) / L, 0, R − 1,0001)
c = ⌊fc⌋, r = ⌊fr⌋, tc = fc − c, tr = fr − r
z = [q(c,r)·(1−tc) + q(c+1,r)·tc]·(1−tr) + [q(c,r+1)·(1−tc) + q(c+1,r+1)·tc]·tr
```

*q(c, r)* è la quota della cella, *C* e *R* colonne e righe. Al centro di una cella si legge la sua quota; fuori dalla
griglia la quota resta quella dell'ultima cella.

**La maglia disegnata** (`quota_maglia`, `terreno.cpp:254`) non è bilineare: la resa taglia ogni cella in due triangoli
lungo la diagonale da (c, r) a (c+1, r+1). Al centro di una cella la differenza fra le due vale
(q(c+1,r) + q(c,r+1) − q(c,r) − q(c+1,r+1)) / 4. La usano solo il disegno e gli oggetti posati a vista (0.70.0): urti,
ruote, bombe, radioaltimetro e linea di vista leggono la bilineare.

**Il margine** (`Terreno::allarga`, `terreno.cpp:143`). Attorno ai dati si aggiungono **64 celle** per lato (5760 m;
multiplo di 32, così i blocchi della resa non si spostano). La quota del piano oltre il bordo, *z_oltre*, è la media delle
celle del perimetro dei dati: **271,3 m** a Fulda (CALCOLO sul file). Una cella del margine a *d* celle (distanza di
Čebyšëv, il massimo fra le due) dalla cella dei dati più vicina, di quota *z_b*, vale

```
s = d / 64          z = z_b + (z_oltre − z_b) · s² · (3 − 2s)          (d = 64: z = z_oltre)
```

e ha classe *campi*. Oltre il margine la quota resta bloccata all'ultimo giro, cioè al piano. Il limite della zona è
**5 km** oltre il bordo dei dati, l'avviso 10 km prima, e un punto di rotta deve stare 7 km dentro quel limite
(`volo_prova.hpp:1184`): l'aereo esce di missione prima di finire oltre la rampa.

**Gli estremi** (`calcola_estremi`, dopo il margine e le spianate): nel teatro da **−28,9 m** (la cella più bassa è a
52,14° N 11,00° E, nelle miniere di lignite a cielo aperto presso Helmstedt, che il GLO-90 vede com'erano nel 2011–2015)
a **1138,1 m** (Brocken); mediana 306,6 m, media 307,9 m, 5° e 95° percentile 77,2 e 567,2 m (`terreno.toml`).

**Il terreno è condiviso.** Fatta la griglia, `sigilla` la sposta in una parte comune (`Griglia`, `shared_ptr`): copiare
un `Terreno` non duplica la griglia (4128 × 4206 celle col margine, circa 87 MB in memoria fra quote e classi,
CALCOLO), e ogni copia ha i suoi crateri. Un teatro si carica una volta per cartella di dati
(`teatro()`, `volo_prova.cpp:66`), insieme a luoghi, mondo e resa; i nastri di prima della 0.66 caricano «il terreno di
allora», senza le 42 spianate (E3.3.5).

### E3.3.4 Le classi del suolo e chi le legge

*Tabella scritta a mano da `data/terreno/fulda/terreno.toml` (0.72.6).*

| Classe | Nome | Codici CORINE 1990 | Teatro |
|---|---|---|---|
| 0 | campi | 211–213, 221–223, 241, 242 | 46,18% |
| 1 | prati e pascoli | 142, 231, 243, 244, 321–323, 411, 412, 421 | 10,51% |
| 2 | bosco di latifoglie | 311, 324, metà di 313 | 15,75% |
| 3 | bosco di conifere | 312, metà di 313 | 18,55% |
| 4 | acqua (fiumi, laghi) | 511, 512, 521–523, più i fiumi tracciati sul rilievo | 1,57% |
| 5 | abitato | 111, 112, 141 | 6,11% |
| 6 | industria e cave | 121–124, 131–133, 422 | 1,28% |
| 7 | roccia e terreno nudo | 331–335, 423 | 0,05% |

Il raggruppamento delle 44 classi CORINE in 8 è una scelta di progetto; le percentuali sono ricontate sul file (CALCOLO,
identiche a quelle del `terreno.toml`). `suolo_a(x, y)` dà la classe della cella più vicina (`terreno.cpp:130`).

**Chi legge la classe, e che cosa ne fa.** Le classi non entrano nella rivelazione dei radar NATO: lì non c'è un clutter
per classe del suolo (C2).

| Chi | Che cosa fa con la classe | Dove | Capitolo |
|---|---|---|---|
| Schianto a terra | a più di 60 km/h al suolo, fuori da piste e strade, bosco (2, 3), abitato (5) e acqua (4, se l'ammaraggio non vale) sono uno schianto; campi, prati, industria e roccia no | `volo_prova.cpp:5472` | volume 1, §3.7 |
| Pancia | attrito μ: 0,22 su cemento e strade, 0,35 sui prati, 0,55 altrove; 1,8 in acqua con l'ammaraggio | `volo_prova.cpp:5397` | volume 1, §3.14 |
| Ruote fuori pista | sui prati la gamba cede con ritmo 0,05/s sopra 150 km/h, +0,3/s sopra 260 km/h; su ogni altra classe 0,5/s sopra 100 km/h; la soglia è casuale, 1 la prima volta, poi 0,3 − ln *u* | `volo_prova.cpp:5457` | volume 1, §3.13 |
| Cratere | in acqua niente cratere ma una colonna d'acqua; sulla roccia diametro ×0,5, con la pioggia ×1,2 | `volo_prova.cpp:1660` | D2 |
| Fuoco | una bomba accende il bosco o il campo (conifere 50%, altro 25%, senza pioggia); il fronte passa alle celle vicine con peso conifere 5, latifoglie 2, prati e campi 6, il resto 0 | `volo_prova.cpp:1674`, `volo_danni.cpp:255` | E1 |
| Termico | temperatura dello sfondo per classe: campi media di erba e suolo secco, prati erba, boschi media di erba e aria, acqua, abitato cemento + 2 K, industria asfalto, roccia suolo secco | `volo_prova.cpp:674` | E2 |
| Torretta | contrasto dello sfondo (STIMA): campi 0,5, prati 0,6, latifoglie 0,3, conifere 0,25, abitato e industria 0,25, acqua 0,7, roccia 0,4; la «trama» conta le classi su 5 × 5 punti | `volo_bersagli.cpp:447`, `:459` | C6 |
| Radar meteo, modo ZEMLIA | ritorno del suolo: acqua 0, campi e prati 1, boschi e roccia 2, abitato e industria 3 | `volo_radar_meteo.cpp:76` | E2 |
| Ricerca del pilota | frazione di bosco e di abitato (×4) su 13 × 13 punti a 500 m attorno | `volo_prova.cpp:5764` | E1 |
| Sirena | in guerra aperta, sopra l'abitato: volume 1 − *h*/1500 m | `volo_comandi.cpp:241` | — |
| Mondo | le celle 5 e 6 diventano celle abitate (E3.3.9) | `tools/mondo/genera.py` | — |
| Carta e CART | tinte del fondo (E3.3.12) | `foglio_carta.cpp`, `volo_mfd.cpp:1163` | C7 |
| Resa | la tinta del suolo, letta con uno scarto di mezza cella perché i bordi non siano quadrati | `resa_terreno.cpp:917` | G |

### E3.3.5 Le spianate e le piste

Il DSM non è una pista: alberi e dossi la farebbero saltare. `spianate.toml` ha **43 spianate**, una per ogni luogo con
`pista_m` (`Terreno::spiana`, `terreno.cpp:72`, applicate prima di sigillare). Per ognuna:

- un rettangolo centrato sulla pista, lungo *pista_m* + 200 m e largo 240 m, orientato con la prua *ψ*:
  *u* = (sin ψ, cos ψ) lungo l'asse; *ℓ* è la coordinata lungo l'asse;
- la **quota**: senza `pendenza_max`, *z₀* = media delle celle dentro il rettangolo, arrotondata al metro (la Sosna,
  piana del tutto); con `pendenza_max` = 0,01, la retta ai minimi quadrati lungo l'asse, *z = z₀ + b·ℓ*, con
  |*b*| ≤ 0,01 (pendenza massima di una pista, ICAO Annesso 14) e niente pendenza di traverso;
- il **raccordo** (400 m, 500 per la Sosna): una cella a distanza *d* dal rettangolo prende

```
f = 1 − d / raccordo          peso = f² · (3 − 2f)
q ← q + (z₀ + b · clamp(ℓ, −L/2, L/2) − q) · peso
```

- le celle dentro il rettangolo diventano **prati**.

Le 42 piste diverse dalla Sosna hanno `dal = 66`: i nastri di prima le ignorano.

**La pista per le ruote** (`Luoghi::carica`, `luoghi.cpp:97`). Ogni pista si disegna a tratti di 300 m
(*n* = round(*pista_m*/300)); fuori da una spianata ogni tratto sta alla quota più alta di sei punti sotto di lui
(±140 m lungo l'asse, ±20 m di traverso); su una spianata, a quota − 0,9 m. `suolo_pista` (`luoghi.cpp:415`) vale entro
26 m dall'asse e fino a 60 m oltre le testate, e interpola fra le cime dei tratti (quota del tratto + 1 m): le ruote
toccano `max(z_pista, quota)` (`suolo_ruote`, `volo_prova.cpp:5508`). Accanto alle piste dei luoghi di rango 1 e 2, a
destra del verso della pista, la torre a 350 m dall'asse e tre hangar a 455 m (STIMA). Sulle spianate ci sono anche le
righe di vernice: mezzeria ogni 60 m, soglie di 8 strisce.

### E3.3.6 I crateri: il suolo che cambia

Una cella da 90 m non contiene una buca da 5 m: sopra la griglia ci sono i **timbri** (dossier 16 §6.6, PROPOSTA). Un
timbro ha centro arrotondato a 10 cm e diametro *D* al centimetro, come il teatro li salva (`timbra`, `terreno.cpp:279`).
Il profilo (`profilo`, `terreno.cpp:264`), con *R* = *D*/2, *H* = *D*/4, *L* = 0,08·*D*:

```
r ≤ R:           Δz = −H + (H + L) · (r/R)²                  conca parabolica: −H al centro, +L sull'orlo
R < r < 3R:      Δz = L · ((R/r)³ − 1/27) · 27/26            coltre di materiale che cala a zero a 3R
r ≥ 3R:          Δz = 0
```

`rilievo(x, y)` somma i timbri che toccano il punto, in ordine di creazione (cercati in una griglia di riquadri da 64 m),
con un limite: un tappeto di bombe non scava pozzi, e la somma non scende sotto **−1,2 volte** la profondità del cratere
più fondo fra quelli sommati (dossier 16 §6.6 punto 6, STIMA).

Il **diametro** viene dal danno: *D* = 0,8 · ∛(1,25·*W*) · *f* (`danni_mondo.hpp:78`, dossier 16 §6.1), con *W* i kg di
TNT (tritolo equivalente) della testata e *f* il fattore del terreno di E3.3.4; il cratere nasce solo se la bomba scoppia a
meno di 3 m dal suolo (`volo_prova.cpp:1660`). Per la KAB-500L (159 kg di TNT) su un campo asciutto *D* = 4,67 m,
profondo 1,17 m (CALCOLO). I 159 kg sono il valore fino alla 0.73, ricavato da una testata di 450 kg; la testata vera è di
360 kg [A] (dossier 29 §1, correzione 2, che supera il conflitto 450/360 del dossier 03 §2.8), e dalla 0.74 (regola
`effetti_074`) il cratere viene da W_cratere = 198 kg e dalla profondità dello scoppio (E1): al contatto resta di 4,7 m.
I dettagli dello scoppio sono in D2.

**Chi lo sente.** Ogni lettore di `quota()`: urto, ruote, bombe, Relyef, radioaltimetro, mezzi. Luoghi e mondo no: gli
oggetti restano sul terreno del teatro e non sprofondano. Ogni volo ha la sua copia del terreno coi suoi timbri; al massimo
**400 crateri** per volo (`volo_danni.cpp:14`). Fra una sortita e l'altra i crateri stanno in `StatoTeatro::crateri`
(«K|x|y|D», `stato_teatro.cpp:151`) e si ritimbrano all'inizio della sortita dopo; un diametro negativo è una bruciatura
di bosco o campo. Una buca a meno di 5 m da una strada la interrompe per 8 ore (`ORE_GENIO`, STIMA, dossier 16 §5.5).

### E3.3.7 La linea di vista generica

Una sola funzione, `Radar::linea_di_vista` (`radar.cpp:360`), dice se due punti si vedono sopra il terreno. La usano i
radar NATO (C2), gli ascoltatori di emissioni e il Beryoza (C5), gli osservatori a vista e i caccia (C4, E4), l'RSBN (C7).
La radio VHF ha un suo modello con la diffrazione sui crinali (`radio.cpp`, volume 1 §12.1.5).

Fra A = (x_a, y_a, z_a) e B = (x_b, y_b, z_b), a distanza orizzontale *d*, si prendono *n* = max(2, ⌊*d* / 67,5 m⌋)
passi (tre quarti della cella) e si guardano i punti interni *s = i/n*, *i* = 1 … *n*−1:

```
d₁ = s·d,  d₂ = d − d₁
rigonfio = d₁ · d₂ / (2 · k · R)          k = 4/3, R = 6 371 000 m  (k·R = 8 494 667 m)
vista interrotta se  quota_griglia(punto) + rigonfio > z_a + (z_b − z_a) · s
```

Il rigonfio è la Terra curva che si alza in mezzo, col raggio efficace 4/3 della rifrazione standard (dossier 06 §2.1).
Poi i **crateri**, più piccoli del passo: per ogni timbro il cui cerchio di 1,5·*D* la linea attraversa, la si campiona
con passo *D*/16 contro `quota()` (griglia più crateri). Sul piano, due punti alti *h₁* e *h₂* si vedono fino a circa
√(2kRh₁) + √(2kRh₂) = 4,12·(√*h₁* + √*h₂*) km con *h* in metri.

La linea di vista guarda **solo il suolo**: non vedono gli edifici, i tralicci, gli ostacoli, né le nubi (queste le
aggiunge chi la chiama, con `nube`).

### E3.3.8 Il catalogo dei luoghi

`data/luoghi/luoghi.toml` è scritto da `tools/luoghi/costruisci.py`, che controlla le voci di `catalogo.py` sui poligoni
CORINE 1990. Ogni voce ha nome, tipo, lat e lon, rango, fazione, confidenza e fonte; gli aeroporti uso, `pista_prua` e
`pista_m`; le centrali combustibile, `pianta`, `mw`, `in_rete`, `chiusa`; `segno` è il simbolo sulla carta (dossier 20
§3). In più, 18 piante e 30 toponimi (solo scritte).

*Tabella scritta a mano da `data/luoghi/luoghi.toml` (0.72.6), contata di nuovo alla 0.104.0: il nodo 84 (0.84.0) ha
tolto un SAM del Patto (FRA 5121 Dietersdorf) e corretto alcune voci della RDT.*

| Tipo | Voci | | Confidenza | Voci | | Fazione | Voci |
|---|---|---|---|---|---|---|---|
| città | 100 | | A | 8 | | `nato` | 227 |
| aeroporti | 55 | | M | 346 | | `civile_rft` | 77 |
| centrali e sottostazioni | 174 (140 sottostazioni) | | B | 60 | | `patto` | 67 |
| basi e reparti | 57 | | | | | `civile_rdt` | 43 |
| radar e posti d'ascolto | 9 | | | | | | |
| SAM | 19 | | | | | | |
| **totale** | **414** | | | | | | |

Ranghi: 24 voci di rango 1, 103 di rango 2, 287 di rango 3. Hanno qualcosa nel mondo 200 voci (con `pianta`) e 43 hanno
una pista. Le **regole di posizione** (README di `tools/luoghi`): un aeroporto sta nel baricentro del suo poligono
CORINE 124; la direzione della pista è nota per Francoforte, Ramstein, Norimberga e Kassel, per gli altri è il lato lungo
del poligono e la lunghezza l'85% di quel lato, fra 800 e 4000 m (STIMA); le città stanno a meno di 2 km da un abitato
CORINE; un reparto noto solo per la sua città sta solo sulla carta, senza niente nel mondo.

`Luoghi::carica` (`luoghi.cpp:25`) proietta ogni voce con `Terreno::metri`, posa i modelli della pianta alla quota del
suolo (3600 modelli in tutto, `Luoghi::istanze`), legge rete, rete elettrica e ostacoli (E3.3.10, E3.3.11). Su una carta un
luogo si vede secondo la scala: sopra 400 m per pixel solo il rango 1, sopra 120 m anche il 2, sotto tutti
(`si_vede`, `luoghi.hpp:114`).

### E3.3.9 Il mondo popolato

`tools/mondo/genera.py` (con `scarica_osm.py`, che scarica da OpenStreetMap a 30 tasselli) scrive `data/mondo/mondo.bin`
e `ostacoli.bin`. Dalla 1.16.0 i due file sono congelati: lo strumento li scrive solo in un'altra cartella. Tre livelli, come propone il dossier 15 §16.1:

1. **Celle abitate**: dove il suolo è 5 o 6, il codice CORINE (1–10, sotto) e la direzione della strada più vicina in 16
   settori di 11,25°. Le case non sono nel file: il motore le genera.
2. **Punti**: modello, prua e posizione di ogni oggetto posato.
3. **Linee**: strade e ferrovie per genere, col 16 aggiunto se il punto di mezzo sta nella RDT.

**Formato `mondo.bin`**: `MON1`; `u32` modelli, ognuno `u16` lunghezza e nome; `u32` celle, ognuna un `u32` con colonna
(12 bit), riga (12), codice (4), direzione (4); `u32` punti, ognuno `u16` modello, `u8` prua (256 passi per giro), un
byte libero, `f32` x e y; `u32` linee, ognuna `u8` genere, tre byte liberi, `u32` punti, `f32` x e y.
**`ostacoli.bin`**: `OST1`, `u32` quanti, poi `f32` x, y, raggio, altezza.

*Contato sul file `data/mondo/mondo.bin` (0.72.6).*

| Contenuto | Numero |
|---|---|
| Modelli diversi | 243 |
| Celle abitate | 1 179 100 (codice 2: 955 394; 3: 116 716; 6: 54 319; 9: 18 628; 1: 10 745; 7: 7598; 4: 7025; 8: 3820; 10: 2481; 5: 2374) |
| Punti | 345 490 (fra gli altri: 107 751 case unifamiliari, 53 785 case a graticcio, 23 963 fattorie, 20 291 tralicci a 380 kV, 16 187 chiese, 2742 castelli, 2200 ciminiere, 1476 stazioni; 59 000 circa del confine interno) |
| Linee | 75 299: autostrade 368 + 46 nella RDT, statali 10 123 + 2390, secondarie 42 632 + 13 872, ferrovie 4479 + 1057, fiumi 266 + 66 |

**Da dove.** Le celle vengono dal suolo del terreno (che decide se c'è abitato) e da CORINE 1990 (che dice quale
tessuto: dove non lo dice, 112 per l'abitato e 121 per l'industria). I punti: chiese, ciminiere (dai 30 m, o senza
altezza), torri dell'acqua, gasometri con nome, mulini, torri d'estrazione con castelletto, antenne con nome fuori dalle
città (dai 60 m), castelli, stazioni, ospedali, stadi da OSM; i paesi che CORINE non vede (*village* 10–24 case, *hamlet*
3–8, *isolated_dwelling* una fattoria); una fattoria isolata ogni 900 celle di campi e un trattore ogni 1500 (STIME [B]);
i tralicci ogni **380 m** lungo gli elettrodotti (STIMA [B]); aerei e mezzi fermi su aeroporti e basi; 126 oggetti con
nome e posizione (`singoli.json`, 137 voci meno 11 che il catalogo ha già in pianta); le famiglie delle basi e il
confine interno (`militare.json`: la linea da OSM, 1046 punti semplificati a 150 m, con recinzioni ogni 40 m, torri,
bunker e 13 posti di passaggio: 11 valichi del 1986, 6 stradali e 5 ferroviari, e 2 tratti che non lo erano, il muro di
Mödlareuth e Philippsthal–Vacha, dove il ponte sulla Werra resta chiuso dal 1962 al 12/11/1989 e c'è solo il confine
illuminato; dossier 08 §4.7). Attorno a piste, piante, siti e punti delle missioni non si genera niente (`zone_escluse`).

**Le ricette** dicono che cosa il motore genera in una cella abitata.

*Tabella scritta a mano da `data/mondo/ricette.toml` (0.72.6).*

| Codice | CORINE | Posti per cella | Pieno | Voci principali (peso) |
|---|---|---|---|---|
| 1 | 111 tessuto continuo | 4 | 0,95 | isolato del centro storico 70, condominio e torre 12, condominio a lastra 10 |
| 2 | 112 tessuto discontinuo | 4 | 0,9 | casa unifamiliare 56, casa a graticcio 14, case a schiera 9 |
| 3 | 121 industria | 2 | 0,8 | capannone 48, fabbrica a shed 30, parcheggio 10 |
| 4 | 122 reti stradali e ferroviarie | 1 | 0,1 | posto di manovra 50, officina delle locomotive 30 |
| 5 | 123 porti | 1 | 0,5 | capannone di banchina 70, gru a portale 30 |
| 6 | 131 cave e miniere | 1 | 0,08 | cava a gradoni 50, frantoio 50 |
| 7 | 132 discariche | 1 | 0,05 | discarica 100 |
| 8 | 133 cantieri | 1 | 0,25 | gru a torre 50, capannone 50 |
| 9 | 141 verde urbano | 1 | 0,03 | monumento ai caduti 100 |
| 10 | 142 sport | 1 | 0,2 | campo sportivo con fari 100 |

Pesi e posti sono STIMA [B]: il dossier 15 §16.4 dà 8–20 edifici per ettaro nei paesi, qui 4–5 per il costo di disegno.

**La generazione** (`Popolamento::genera_celle`, `popolamento.cpp:388`). Il teatro è diviso in blocchi di 32 × 32 celle
(2880 m), gli stessi della resa; un blocco si genera al primo uso, e ne restano in memoria 256. Per ogni cella:

```
h = murmur3(colonna · 4099 + riga · 65521 + 1986)        il seme della cella
```

e da *h* una sequenza di numeri. Gli *n* posti stanno su una griglia di ⌈√*n*⌉ per lato; ogni posto è pieno con
probabilità `pieno`, il modello si sceglie coi pesi, la posizione cade a caso nel 60% centrale del suo quadretto, la prua
è la direzione della strada più 0° o 90°. Un oggetto si scarta su una scarpata (più di 10 m fra la quota del punto e la
più bassa sotto l'ingombro) o sulla carreggiata (entro metà larghezza della strada più il raggio, al massimo 14 m). Ogni
oggetto sta alla quota più bassa fra il centro e quattro punti a min(raggio, 14 m) (`quota_sotto`, `popolamento.cpp:370`),
così su un pendio si interra un poco invece di galleggiare. Le strade stanno 0,4 m sopra il suolo, a pezzi di una cella
al più; larghezze: autostrada 28 m, statale 9, secondaria 6, ferrovia 7 (`popolamento.cpp:31`).

Il mondo è **uguale a ogni partita** e non dipende da chi chiede prima un blocco. Entra nella simulazione per i danni e
per le bombe: `corpi_vicini` e `corpo` danno a ogni oggetto un numero (blocco, indice) che resta fra le sortite;
`dentro_un_corpo` fa scoppiare una bomba sul primo tetto; `strada_vicina` decide se una buca interrompe una strada. Il
**traffico** (`traffico.toml`: genere, lato RFT o RDT, km/h, mezzi per km nell'ora di punta, modelli con peso; STIMA [B])
è una legge del tempo lungo ogni linea, senza stato: è descritto con il mondo vivo (volume 1, §12.1.5).

### E3.3.9.1 I lotti: aggiungere al mondo senza spostarlo

*Nodo 122, versione 1.16.0, regola `lotti_122`. Codice: `grafica/lotti.hpp`, `grafica/mondo_del_volo.hpp`, `lotti.cpp`,
`popolamento.cpp`, `VoloProva::scegli_lotti`. Dati: `data/mondo/lotti/*.toml`. Strumento: `tools/mondo/lotti.py`. Prove:
`engine/test/prove_lotti_122.cpp`.*

**Il problema.** L'identità di un corpo è la sua posizione in `mondo.bin`. Un oggetto in più, o un seme diverso, sposta
tutti gli altri: i danni riportati in testa a un nastro finirebbero su altri corpi, e un nastro che colpisce il mondo divergerebbe.

**La soluzione.** `mondo.bin`, `ostacoli.bin` e le ricette sono lo **strato 0**, congelato. Il resto si aggiunge con i
**lotti**, file di testo letti col teatro. Una prova controlla lo SHA-256 dei due file binari e di ogni lotto pubblicato.

**Il file.** `lotto` (1–65535, mai riusato), `dalla` (la versione che lo porta), `nome`. Ogni `[[posto]]` ha `nome`,
`fonti` e `natura` (di che natura sono i numeri: DATO, CONTO, STIMA o PROPOSTA DI GIOCO), tutti obbligatori, e le sue
`[[posto.cosa]]`:

| Chiave | Che cosa dice |
|---|---|
| `uid` | numero dell'oggetto nel lotto, da 1 a 2³¹−1: mai riusato, mai cambiato |
| `modello` | un file di `data/modelli`, senza `.toml`; più basso di 25 m |
| `parte` | `militare` o `civile`: decide il conto dei civili e la foto del ФКП. Nello strato 0 lo si deduce dal numero del modello |
| `lat`, `lon`, `prua` | gradi; la prua è quella del modello, 0 a nord |
| `presenza` | quattro probabilità da 0 a 1: guerra fredda, crisi, guerra limitata, guerra convenzionale |
| `ore` | facoltativa: per ogni gradino, la fascia `[da, a]` in cui può esserci, sull'ora del **decollo**; `[]` sempre |

Un file sbagliato si salta **intero**: il motivo va sul terminale, col nome del file, del posto e dell'oggetto, e la riga
di diagnostica del volo dice che un lotto è sbagliato. Il resto del mondo non cambia. Due file con lo stesso numero si
saltano tutti e due, perché non si può sapere quale sia quello dei nastri. L'ordine dei file non conta.

**L'identità.** `blocco` = 2³¹ + numero del lotto, `indice` = 2 · `uid`. I blocchi dello strato 0 sono circa 17 000, quindi
il bit più alto è libero. La riga `M|id|stato` dei danni riportati non cambia forma. `corpi_vicini` dà prima lo strato 0, nel
suo ordine di sempre, poi i lotti per numero e `uid`.

**Le lapidi.** Una `[[lapide]]` (con `motivo` e `fonti`) nasconde un corpo dello strato 0 (`blocco`, `indice`, e il
`modello` per controllo) o di un altro lotto (`lotto`, `uid`). Nascosto vuol dire nascosto per tutti: disegno, ombre, urti,
bombe, incendi, macerie, foto, fascicolo. Alla 1.16.0 i dati del gioco non ne hanno nessuna.

**La presenza.** Un oggetto c'è se `sorte(seme, giorno, lotto, uid) < presenza[gradino]`, dentro la fascia delle ore.
`sorte_oggetto` è una mescolanza di interi tradotta in [0, 1): non consuma nessuna serie di numeri casuali del volo.

- Il **seme** è quello del teatro (1986), non quello della sortita: due sortite dello stesso giorno danno la stessa risposta.
- La sorte **non dipende dal gradino**: chi c'è con una presenza c'è anche con una più alta.
- Tutto si decide **prima del primo passo** e resta fermo per l'intero volo, anche se in volo la guerra si apre.
- **Un oggetto distrutto** (stato 2 o 3) in una sortita di prima c'è sempre, come relitto. Lo ricordano il nastro e la campagna in
  corso, che dalla 1.16.1 passa da una versione all'altra (§E5.3.4). Un corpo di un lotto che la versione non conosce resta scritto nello
  stato: non fa niente, e torna a valere se il lotto torna.

**Volo e replay.** Il teatro è condiviso fra più voli; la scelta (`SceltaLotti`) sta nel volo (`MondoDelVolo`), così due voli
con regole diverse non si disturbano. Il nastro porta già gradino, giorno e ora, e la sua versione dice quali lotti
esistevano (`dalla`): prima della 1.16.0 la regola è spenta, e un nastro della 1.16.0 non vedrà i lotti di domani.

*Limiti.* Gli oggetti di lotto stanno fermi, non hanno luci proprie, non emettono e non sparano; sotto i 25 m non sono
ostacoli per l'aereo e non coprono la linea di vista dei sensori, come ogni corpo basso dello strato 0. Per gli obiettivi
di missione contano come gli altri velivoli a terra.

### E3.3.10 Gli ostacoli

Un ostacolo è un **cilindro**: centro, raggio, cima (quota sul mare). Ne fa uno (`Luoghi::carica`):

- ogni modello di una pianta del catalogo alto almeno **25 m** (`OSTACOLO_MIN_M`, `luoghi.cpp:19`), col raggio del
  vertice più lontano dall'asse e la cima *z* + altezza del modello;
- ogni record di `ostacoli.bin` (46 314, scritti da `genera.py` per ogni oggetto alto almeno 25 m), con raggio pari a
  metà della diagonale della pianta del modello e cima = `quota(x, y)` + altezza; si saltano quelli su una spianata.

In tutto **46 425 ostacoli** (misurato dalla prova del catalogo, E3.7). Nel file: 20 291 tralicci da 50,2 m (raggio
43,6 m, conduttori compresi), 18 929 chiese e monasteri da 45 m, 2207 ciminiere da 62 m, 45 antenne e torri da 220 m; il più
alto è di 331 m sul suolo.

`urta(x, y, z)` (`luoghi.cpp:430`) cerca nel riquadro da 1 km che contiene il punto e restituisce il primo cilindro con
distanza orizzontale < raggio e *z* < cima: è lo schianto (`volo_prova.cpp:2744`). `cima(x, y, m)` dà la cima più alta
fra gli ostacoli il cui quadrato di lato raggio + *m* contiene il punto: il Relyef la legge con *m* = 200 m
(`volo_rotta.cpp:696`, B3). Un ostacolo crollato non si urta più, ma il Relyef lo vede ancora.

### E3.3.11 Reti: strade, ferrovie, fiumi, elettrodotti

**`data/carta/rete.toml`** (`tools/carta/rete.py`, da OSM via Overpass): 18 795 linee in WGS84, semplificate con
Douglas-Peucker a 150 m (autostrade, ferrovie) e 200 m (statali, fiumi). Il filtro del 1986 (dossier 20 §5):

| Genere | Linee | Da OSM | Filtro del 1986 |
|---|---|---|---|
| autostrade | 414 | `highway=motorway` | solo i numeri esistenti nel 1986; tagliati i tratti recenti di A4, A6, A14, A44, A63, A66 (a est di 9,37° E), A70, A93 [M]; gli altri numeri non controllati tratto per tratto [B] |
| ferrovie | 5536 | `railway=rail`, `usage=main` | senza `highspeed=yes` [M]; le linee dismesse mancano |
| statali | 12 513 | `trunk`, `primary` | nessuno: come sono oggi [B] |
| fiumi | 332 | 21 fiumi per nome | non si spostano |

La rete serve alla carta, a `Luoghi::su_strada` (entro 15 m da un'autostrada o una statale: una pista improvvisata per
ruote e pancia, controllata ogni mezzo secondo, `luoghi.cpp:403`) e, con le secondarie di OSM come sono oggi, al mondo.

**`data/carta/rete_elettrica.toml`** (`tools/carta/rete_elettrica.py`): 140 sottostazioni a 220 e 380 kV (voci del
catalogo), 196 collegamenti fra sottostazioni e 3191 tratti di elettrodotto. Niente rete a 110 kV, nessun collegamento fra
RFT e RDT (il primo è del 1995 [M]); il resto è OSM di oggi [B]. I collegamenti fanno il grafo per i blackout
(`aggiorna_rete`, E1); i tratti danno i tralicci del mondo e il filo a tratti della carta.

### E3.3.12 La carta: dal dato al foglio

Il fondo della carta di lavoro e della `F3` è lo stesso foglio (`FoglioCarta::prepara`, `foglio_carta.cpp:36`), fatto
una volta su un foglio largo 48 pixel in più per lato e poi fatto scorrere. La `F3` ha sei livelli (`VistaCarta`,
`LIVELLO_MAX` = 5): a livello 0 tutto il teatro in 492 × 500 pixel, **734 m per pixel** (fino alla 1.10.0 432 × 440, 834 m); dal livello 1 la carta prende 752 × 500, e ogni livello dimezza, fino a
**23 m** (CALCOLO).

- Ogni pixel riassume *n* × *n* celle, *n* = clamp(round(scala/90 m), 1, 9) (a passo 2 da *n* = 6). La classe del pixel:
  acqua se le celle d'acqua sono almeno 1/*k* del totale (*k* = 8 da vicino, 6 da *n* = 2, 4 da *n* = 5), poi abitato o
  industria (1/3, da *n* = 5 1/2), poi bosco, roccia, prato se sono almeno la metà, altrimenti campi.
- Da *n* = 2 un filtro toglie i pixel isolati (non l'acqua). La quota si media su *m* × *m* punti e si liscia due volte
  3 × 3, perché il GLO-90 comprende le chiome.
- Sfumo a retino Bayer 4 × 4 con la luce da nord-ovest; curve di livello con equidistanza secondo la scala (sopra 500 m
  per pixel 500 m, sopra 250 200 m, sopra 120 100 m, sopra 50 50 m sulla `F3` e 40 m sulla carta di lavoro, sotto 20 m),
  la quinta ingrossata; niente curve su acqua e abitati.
- La rete sopra: fiumi grandi da *n* = 3, ferrovie e statali sotto *n* = 5, elettrodotti fino a *n* = 2, autostrade sempre.
- Le cime: la più alta di ogni riquadro di 56 pixel, se lo è per 10 pixel attorno, con la quota scritta.

### E3.3.13 Terreni per le prove

`Terreno::procedurale` (`terreno.cpp:172`): sei ottave di rumore di valore su un reticolo 66 × 66, con frequenza ×2,03 a
ottava, *z* = 250 + 650 · clamp(somma/1,9, 0, 1)^1,6 m; suolo prati sopra 760 m, acqua sotto 262 m, latifoglie,
conifere, abitato o campi da un secondo rumore. Seme 1986, 513 celle per lato di default. Serve alle prove e se mancano
i file di Fulda. `Terreno::piatto` (`terreno.hpp:28`): tutto alla stessa quota, prati di serie; dal nodo 73 la classe si
sceglie, per le prove dell'acqua (D2).

## E3.4 Parametri

*Tabelle scritte a mano da `data/terreno/fulda/terreno.toml` e `spianate.toml` e dal codice (0.72.6).*

**Terreno e proiezione**

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Riquadro del teatro | 48,95–52,25 N; 7,35–12,45 E | gradi | `terreno.toml`; dossier 08 §4.1 (centro) | PROPOSTA |
| Centro della proiezione | 50,6 N; 9,9 E | gradi | `terreno.toml` | CALCOLO |
| Raggio terrestre | 6 371 000 | m | `terreno.cpp:19` | [A] |
| Lato della cella | 90 | m | `terreno.toml`; GLO-90 | [A] fonte |
| Griglia | 4000 × 4078 | celle | `quote.ter` | CALCOLO |
| Codifica delle quote | scala 0,1, offset −100 | m | `quote.ter`, byte 36–43 | — |
| Margine attorno ai dati | 64 | celle | `terreno.hpp:24` | STIMA |
| Quota del piano oltre il bordo | 271,3 | m | media del perimetro | CALCOLO |
| Limite della zona oltre il bordo | 5000 | m | `volo_prova.hpp:1184` | STIMA |
| Errore est-ovest ai bordi sud e nord | −3,3 / +3,7 | % | `tools/terreno/README.md` | CALCOLO |
| Quote nel teatro | −28,9 / 1138,1 | m | `terreno.toml` | [A] fonte |
| Soglia del bacino per un fiume | 50 | km² | `terreno.toml` | STIMA |
| Rasterizzazione di CORINE | 30 | m | `costruisci_fulda.py` | — |
| Macchie del bosco misto | 270 | m | `costruisci_fulda.py` | STIMA |

**Spianate e piste**

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Spianate | 43 | — | `spianate.toml` | — |
| Lunghezza della spianata | pista + 200 | m | `tools/terreno/spianate.py` | STIMA |
| Larghezza | 240 | m | `spianate.toml` | STIMA |
| Raccordo | 400 (Sosna 500) | m | `spianate.toml` | STIMA |
| Pendenza massima lungo l'asse | 0,01 (Sosna 0) | — | ICAO Annesso 14 | [M] |
| Tratto della pista disegnata | 300 | m | `luoghi.cpp:20` | — |
| Cemento per le ruote | ±26 m di traverso, +60 m oltre le testate | m | `luoghi.cpp:420` | STIMA |
| Strada come pista | entro 15 | m | `luoghi.cpp:409` | STIMA |

**Crateri e linea di vista**

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Profondità del cratere | *D*/4 | m | dossier 16 §6.1 | [M] |
| Labbro | 0,08·*D* | m | dossier 16 §6.6 | PROPOSTA |
| Estensione della coltre | 3 *R* | m | dossier 16 §6.6 | PROPOSTA |
| Limite dei crateri sovrapposti | 1,2 × il più fondo | — | dossier 16 §6.6 | STIMA |
| Riquadri della ricerca dei timbri | 64 | m | `terreno.cpp:273` | — |
| Crateri per volo | 400 | — | `volo_danni.cpp:14` | — |
| Ore per riaprire una strada | 8 | h | `volo_danni.cpp:17`; dossier 16 §5.5 | STIMA [B] |
| Raggio efficace della Terra | 4/3 · 6 371 000 | m | dossier 06 §2.1 | [A] |
| Passo della linea di vista | 0,75 · 90 = 67,5 | m | `radar.cpp:362` | — |
| Passo sui crateri | *D*/16 | m | `radar.cpp:377` | — |

**Mondo e ostacoli**

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Altezza minima di un ostacolo | 25 | m | `luoghi.cpp:19`; `genera.py:33` | STIMA |
| Riquadri degli ostacoli | 1000 | m | `luoghi.cpp:22` | — |
| Margine del Relyef sugli ostacoli | 200 | m | `volo_rotta.cpp:696` | STIMA |
| Passo dei tralicci | 380 | m | `genera.py:34`; dossier 15 §17.7 (circa 400) | STIMA [B] |
| Altezza del traliccio a 380 kV | 50,2 | m | modello u552; dossier 15 §17.7 (40–60) | STIMA [B] |
| Fattorie isolate | 1 ogni 900 celle di campi | — | `genera.py` | STIMA [B] |
| Blocco del mondo | 32 × 32 celle | — | `popolamento.cpp:21` | — |
| Blocchi in memoria | 256 | — | `popolamento.cpp:24` | — |
| Scarpata su cui non si costruisce | 10 | m | `popolamento.cpp:429` | STIMA |
| Larghezze: autostrada, statale, secondaria, ferrovia | 28, 9, 6, 7 | m | `popolamento.cpp:31` | STIMA |
| Altezza sotto cui sta ogni oggetto di lotto | 25 | m | `LOTTO_ALTEZZA_MAX`, `lotti.hpp` | PROPOSTA |
| Presenze e ore del lotto 1 | nel file | — | `data/mondo/lotti/01_eichhof.toml` | STIMA |
| Ricette delle celle | tabella di E3.3.9 | — | `ricette.toml`; dossier 15 §16.4 | STIMA [B] |

Le classi del suolo con i loro effetti sono nella tabella di E3.3.4; le confidenze del catalogo dei luoghi, voce per voce,
nel file.

## E3.5 Cosa si sente in gioco

- **Il rilievo è vero.** La conca di Fulda fra Vogelsberg e Rhön, le valli della Fulda, della Haune e della Werra sono i
  corridoi del dossier 08 §4.2. Una cresta che nasconde dalla Wasserkuppe nasconde davvero: lo decide la stessa funzione
  per tutti (E3.3.7), con la Terra curva.
- **Gli alberi ci sono già.** Il GLO-90 è un modello di superficie (DSM): i boschi sono 20–30 m più alti del suolo. Il
  radioaltimetro e il Relyef leggono la cima delle chiome mediata su 90 m; un albero singolo non c'è. Sopra un bosco si è
  meno alti sul «suolo» di quanto sembri sulla carta, e una valle boscosa è meno profonda.
- **Dove si può atterrare.** Campi, prati, industria e roccia sono un fondo; bosco, abitato e acqua no. Sui prati la gamba
  regge più a lungo. Un'autostrada o una statale, entro 15 m dall'asse, è una pista.
- **Gli ostacoli** sono dove la carta mostra elettrodotti, paesi (le chiese, 45 m) e fabbriche (le ciminiere, 62 m). Un
  elettrodotto è una fila di tralicci alti 50 m, uno ogni 380 m: sotto i 50 m sul suolo va scavalcato. Il Relyef li vede;
  il SAU in quota no.
- **La linea di vista non guarda le case.** Un radar o un osservatore vede attraverso un paese o una fila di tralicci:
  nascondersi conta solo dietro il rilievo.
- **I crateri restano.** Una seconda sortita sullo stesso bersaglio trova le buche della prima, e il radioaltimetro le sente.
- **Ai bordi** il teatro non finisce in un precipizio: una rampa di campi porta a un piano a 271 m. 5 km oltre il bordo dei
  dati la missione finisce.

## E3.6 Limiti noti

**Del modello**

- **Le chiome nel suolo.** Il dossier 08 §1.1 propone di sottrarre un'altezza della chioma per classe: non si fa. Crateri,
  mezzi e ruote stanno sulla cima dei boschi; una bomba nel bosco scava sulla chioma.
- **La copertura del suolo è del 1990 circa** (immagini Landsat 1986–1998), il rilievo del 2011–2015: miniere a cielo aperto
  e discariche di potassa hanno la forma di oggi (Monte Kali più alto che nel 1986, dossier 08 lacuna 13).
- **Fiumi larghi 90 m.** Una cella d'acqua è larga 90 m; i fiumi veri del riquadro di partenza sono larghi 20–60 m. Ai bordi
  del teatro Reno, Meno e Neckar entrano da fuori e il loro bacino è sottostimato: contano solo i poligoni CORINE.
- **La proiezione** sbaglia del 3,3–3,7% le distanze est-ovest ai bordi nord e sud (E3.3.1).
- **Bilineare e maglia** non coincidono dentro una cella: l'urto legge la bilineare, la resa disegna i triangoli. Su un
  pendio ripido ci si può schiantare un poco sopra o sotto il suolo disegnato.
- **La linea di vista** campiona a 67,5 m, quindi una cresta più stretta di una cella può sfuggire; non guarda edifici,
  tralicci né ostacoli.
- **Gli ostacoli sono cilindri.** Un traliccio coi conduttori è un cilindro di 43,6 m di raggio alto 50,2 m; i fili fra un
  traliccio e l'altro non ci sono (il dossier 15 §17.7 propone la collisione coi conduttori e la catenaria). Gli stralli
  delle antenne alte nemmeno (dossier 19 §2).
- **Le classi non fanno clutter** per i radar NATO, che il dossier 08 §5.4 proponeva (classe di clutter per cella): C2.
- **Schianto per classe.** L'industria (classe 6) è un fondo come i campi, anche dove ci sono capannoni; un'area
  industriale non fa schianto a 60 km/h, una casa sì.
- **Le ruote** usano l'attrito dell'erba su ogni classe fuori dal cemento e dalle strade (`configurazione.toml`): il campo
  arato frena come il prato, cambia solo quanto presto cede la gamba.
- **I crateri** non cambiano il tipo di superficie di strade e piste (dossier 16 §6.6 punto 7): le strade hanno le
  interruzioni, le piste no. Case, strade, siti e relitti non seguono la buca. Oltre 400 crateri in un volo, i nuovi non
  si scavano.
- **Il mondo**: 4–5 edifici per ettaro contro gli 8–20 veri; lato RDT stessi modelli di case; le secondarie, le statali e
  quasi tutti gli oggetti OSM sono di oggi, ripuliti solo per regola ([B]); i ponti hanno lunghezza fissa.
- **L'impronta dei dati** (`impronta_dati`, `replay.cpp:455`) comprende `terreno` e `luoghi` e, dalla 0.73.1, anche
  `mondo`, `carta` e `traffico_aereo`, perché `ostacoli.bin` decide gli urti, `mondo.bin` i tetti e le strade interrotte, `rete.toml` le
  strade come piste (E5, §E5.3.9). Fino alla 0.73.0 un nastro rifatto su un mondo rigenerato non lo diceva.
- **Il commento in testa a `popolamento.hpp`** dice che niente del mondo entra nella simulazione: non è più vero dal nodo
  38 (danni, tetti, strade), anche se il mondo resta deterministico.

**Codice e dossier non concordano** (vale il codice)

- Proiezione: il dossier 08 §5.1 propone l'azimutale equidistante; il codice usa l'equirettangolare locale
  (`terreno.cpp:314`).
- Cella: il dossier 08 §5.3–5.4 propone 30 m nella slice e 60 m nel teatro, con livelli più grossolani a blocchi compressi;
  il codice ha 90 m ovunque, un file solo non compresso (`quote.ter`).
- Passo delle quote: il dossier 08 §5.2 propone 0,25 m; il codice 0,1 m (`quote.ter`, scala).
- Classi: il dossier 08 §5.4 propone circa 16 classi (paludi, frutteti, neve, cave…); il codice ne ha 8 (`terreno.hpp:16`).
- Margine: il dossier 08 §5.2 propone di ritagliare 10 km di dati veri oltre il riquadro; il codice aggiunge una rampa
  sintetica di 5,76 km (`terreno.cpp:143`).
- Visibilità radar: il dossier 08 §5.4 propone una maschera precalcolata per ogni radar fisso; il codice calcola la linea di
  vista a ogni chiamata (`radar.cpp:360`).
- Quote: il dossier 08 §4.2 dà 105–986 m e mediana 353 m nel riquadro di partenza; la costruzione dà 108,2–985,3 m e
  353 m lì, e −28,9–1138,1 m nel teatro (`terreno.toml`).
- Tralicci: il dossier 15 §17.7 vuole le posizioni esatte da OSM (`power=tower`) e una campata di circa 400 m; il codice li
  mette a passo fisso di 380 m lungo il tracciato (`genera.py:34`).
- Crateri: il dossier 16 §6.6 vuole centri e quote a interi in cm e un profilo tabellato; il codice arrotonda il centro a
  10 cm e calcola il profilo in virgola mobile, in ordine fisso (`terreno.cpp:281`). Il dossier 16 §6.1 dà *k* secondo
  quota e profondità di scoppio; fino alla 0.73 il codice aveva solo il contatto (*k* = 0,8, entro 3 m dal suolo;
  `volo_prova.cpp:1660`). Dalla 0.74 *k* segue la profondità sotto il suolo (0,8 al contatto, fino a 1,35, nessuna conca
  oltre il camouflet: `DanniCorpi::diametro_cratere_profondo`, E1); uno scoppio più alto di 3 m sul suolo resta senza cratere.
- Fattore del terreno: il dossier 16 §6.1 lo dà per tipo di suolo (sabbia 0,8, argilla bagnata 1,2–1,4, gelato 0,6…);
  il codice ha roccia 0,5, pioggia 1,2, altrimenti 1 (`volo_prova.cpp:1669`).
- Equidistanza delle curve: sotto 120 m per pixel la `F3` usa 50 m (`volo_prova.cpp:4687`) e la carta di lavoro 40 m
  (`scena_missione.cpp:1643`), come i fogli sovietici 1:200 000 (dossier 08 §5.5).

**Documentazione da riallineare** (non è codice): `tools/terreno/README.md`, tabella del formato, dà ancora x₀ = −59 985,
y₀ = 61 155 e 3 628 524 byte (la slice), la griglia idrografica «60 km a est» e i risultati della slice del 3/11;
`engine/README.md`, tabella dei dati, «griglia 1334 × 1360».

## E3.7 Casi di prova

I test sono in `engine/test/`; i numeri qui sotto sono quelli che controllano, svolti dove si può.

- `prove_terreno.cpp`, «terreno procedurale: quote nel campo e interpolazione bilineare»: su 129 celle le quote stanno fra
  240 e 910 m (il campo è 250–900); al centro della cella (10, 20) la quota è quella della cella; a metà fra (10, 20) e
  (11, 20) è la loro media, come vuole la bilineare con *tc* = 0,5, *tr* = 0.
- `prove_terreno.cpp`, «terreno di Fulda: quote e georeferenziazione»: Wasserkuppe (50,4977 N, 9,9376 E) 940 m ±6%, nel
  file **944,4 m**; Brocken (51,7991 N, 10,6156 E) 1141 m ±3%, nel file **1137,5 m**; Großer Feldberg (50,2319 N,
  8,4575 E) 880 m ±3%, nel file **874,8 m** (CALCOLO con la bilineare sul file). Quote fra −50 e 1200 m; (50,6 N, 9,9 E)
  va in (0, 0); ovest < −179 000 m, est > 179 000 m.
- `prove_terreno.cpp`, «terreno: dentro i dati non cambia niente; attorno, una rampa fino al piano che continua oltre»: col
  margine e senza, i bordi dei dati coincidono, e ogni cella dei dati ha la stessa quota, la stessa classe e la stessa *x*;
  le colonne crescono di 128. A 40 km oltre ogni lato e negli angoli la quota è *z_oltre*. Il salto fra due celle della
  rampa non supera 1,5 · (1138,1 − (−28,9)) / 64 = 27,4 m (CALCOLO del limite).
- `prove_terreno.cpp`, «resa: oltre il bordo, bassi sul suolo, sotto l'orizzonte c'è sempre terreno»: 288 viste (3 distanze
  oltre il bordo × 24 punti × 4 prue), a 60 m sul suolo, senza un pixel di cielo nella parte bassa.
- `prove_terreno.cpp`, «oggetti a terra: sul suolo disegnato…»: da vicino la quota disegnata è `quota_maglia`; sul punto
  più ripido del terreno procedurale (13,2% nell'ultima esecuzione) un carro si inclina di più di 2° e nessun angolo di una
  caserma resta sopra il suolo disegnato.
- `prove_carta.cpp`, «oltre il bordo: il suolo dello schianto è quello disegnato…»: 8 km a est del bordo, 150 m sopra
  *z_oltre*, 30 s in quota: nessuno schianto, il suolo sotto è *z_oltre* e l'altezza resta 150 m ±10%.
- `prove_radar.cpp`, «linea di vista: orizzonte della Terra 4/3 su terreno piatto»: piano a 200 m, antenna a 10 m, bersaglio a
  100 m. √(2 · 8 494 667 · 10) = 13,03 km più √(2 · 8 494 667 · 100) = 41,22 km fa **54,25 km**: a 50 km si vede, a
  58 km no.
- `prove_missione.cpp`, «rilievo: il cratere sta nel suolo, con conca e labbro…»: su un piano a 300 m un timbro di
  *D* = 4,8 m: *H* = 1,2 m, *L* = 0,384 m. Al centro 298,8 m; sull'orlo (*r* = 2,4 m) 300,384 m; a *r* = 4 m la coltre
  vale 0,384 · (0,6³ − 1/27) · 27/26 = 0,071 m, cioè fra 300 e 300,384; a *r* = 7,3 m (oltre 3*R* = 7,2) 300 m. Cinque
  timbri in più sullo stesso punto: 300 − 1,2 · 1,2 = 298,56 m. `quota_griglia` e la copia intatta restano a 300. Sulla
  maglia di Fulda, sulla diagonale a metà cella, la quota è la media dei due capi.
- `prove_missione.cpp`, «rilievo: la linea di vista radente si ferma sul labbro, quella alta no»: due punti a 300,2 m a 66 m
  l'uno dall'altro si vedono; con un cratere di 4,8 m in mezzo (labbro a 300,384 m) no; a 301 m sì; 20 m di lato sì.
- `prove_missione.cpp`, «rilievo: una bomba scava il suolo di quel volo, non degli altri…»: una KAB-500L (159 kg) a
  50,4505 N 9,7905 E scava più di 0,5 m sotto la griglia; l'altro volo non ha la buca; dopo il salvataggio della sortita i
  due timbri e la quota tornano uguali; con un teatro nuovo il suolo è intero.
- `prove_suolo.cpp`, «ruote: la Sosna è spianata, e fuori no»: da −1300 a +1300 m lungo l'asse (prua 60°) la quota resta
  entro 0,2 m da quella del centro; 3 km a est non c'è spianata.
- `prove_suolo.cpp`, «piste: tutte spianate, entro l'1%, senza scalini; il terreno di allora non le ha»: 43 piste, tutte
  su una spianata; nel terreno di prima della 0.66 solo la Sosna. Pendenza peggiore lungo l'asse a passi di 100 m sotto il
  3%, dislivello di traverso a ±25 m sotto 1 m. Nell'ultima esecuzione: **1,00002%** e **0,00075 m**.
- `prove_carta.cpp`, «luoghi: il catalogo sta nel teatro, ogni voce dice la fonte…»: ogni voce dentro i bordi, con fonte,
  confidenza A, M o B e fazione nota, senza doppioni; almeno 90 città, 50 aeroporti, 30 centrali, 35 basi, 8 radar,
  12 SAM; ogni centrale in rete entro il 1986 e chiusa non prima; piste fino a 4000 m; almeno un luogo in ognuno dei 9
  riquadri; il rango 2 non si vede a 833 m per pixel e si vede a 200. Nell'ultima esecuzione: 100 città, 55 aeroporti,
  174 centrali, 57 basi, 9 radar, 20 SAM, 3600 modelli, 46 425 ostacoli.
- `prove_carta.cpp`, «luoghi: contro la ciminiera di Staudinger ci si schianta, sopra si passa, e il Relyef la vede»: da
  8 km a ovest, a 120 m sul suolo ci si schianta, a 600 m no; col Relyef in regolazione dura a 200 m si passa sopra la
  ciminiera da 250 m a più di 250 m: **471,0 m** nell'ultima esecuzione (il volume 1, §3.4, e il README del nodo 18 dicono
  474 m, la misura di allora).
- `prove_carta.cpp`, «carta di lavoro: ogni luogo ha il suo segno, … la rete è quella del 1986»: ogni luogo ha un segno,
  almeno 20 toponimi; nessuna autostrada entro 3 km da 50,45 N 9,60 E (la A66 Neuhof–Fulda, 2003–2014) e nessuna ferrovia
  entro 500 m dall'imbocco del Landrücken (cantiere nel 1986); più di 100 autostrade, 1000 ferrovie, 50 fiumi. Nell'ultima
  esecuzione 414, 5536, 332.
- `prove_missione.cpp`, «mondo: il teatro è popolato e le case sono uguali a ogni partita»: più di 500 000 celle, 100 000
  punti e 100 000 pezzi di strada; tre blocchi (Francoforte, Fulda, Lipsia) con più di 100 oggetti ciascuno, identici fra
  due caricamenti e in qualunque ordine, nessuno a più di 15 m dal suolo.
- `prove_missione.cpp`, «mondo: gli ostacoli sono cercati a riquadri e il risultato è quello di tutti»: per un ostacolo
  ogni 97, 1 m sotto la cima è un urto, la cima entro 200 m è almeno la sua, a 100 km di quota niente; lontano dal teatro
  la cima è −∞.
- `prove_carta.cpp`, «carta: la vista resta dentro la zona, a ogni livello…», «resa: oltre il bordo dei dati il suolo
  continua…»: la carta non esce dal teatro a nessun livello; appena dentro il bordo ovest, guardando fuori, niente cielo
  sotto l'orizzonte.

**Senza test propri**: la costruzione dei dati (la verifica è `tools/terreno/verifica_fulda.py`, fuori dalle prove del
motore), le tabelle di E3.3.4 sugli effetti per classe (provate nei capitoli che le usano), il fondo della carta pixel per
pixel, `Terreno::gradi`.

## E3.8 Fonti

- **Dossier 08** §1.1 (DEM, DSM e chiome), §1.3 (CORINE 1990), §1.5 (OSM e il filtro del 1986), §1.7 (che cosa è
  cambiato), §4 (la slice: riquadro, quote, abitati, strade del 1986), §5 (la pipeline proposta), §6 (lacune 5 e 13).
- **Dossier 15** §16 (come si genera il mondo, classi CORINE utili, densità), §17.7 (tralicci e linee).
- **Dossier 16** §5.5 (strade interrotte), §6.1 (crateri), §6.6 (timbri sulla heightmap), §6.7 (persistenza).
- **Dossier 19** §2–3 (ostacoli segnalati, antenne della Rhön), §6.1 (potassa).
- **Dossier 20** §4–5 (cartografia e rete del 1986). **Dossier 24** §A3.3 (attrito della pancia). **Dossier 06** §2.1
  (Terra 4/3).
- `docs/01_tavole_di_prova.md`, tavola 5 (il terreno vero della Rhön) e tavola 7 (la carta del briefing).
- **Dati e licenze** (in `terreno.toml` e nelle testate dei file):
  - Copernicus DEM GLO-90 (DGED, release 2021), TanDEM-X 2011–2015, da `copernicus-dem-90m.s3.amazonaws.com`, scaricato
    il 30/10, il 3/11 e il 5/11/2026. Licenza Copernicus DEM, uso libero anche commerciale con attribuzione: «© DLR e.V.
    2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all
    rights reserved».
  - CORINE Land Cover 1990, vettoriale, servizio pubblico EEA, scaricato il 3 e il 5/11/2026. Politica dei dati
    Copernicus (regolamento delegato UE 1159/2013), accesso libero con attribuzione: «© European Union, Copernicus Land
    Monitoring Service 1990, European Environment Agency (EEA)».
  - OpenStreetMap, via Overpass e l'API di OSM (5–6/11/2026), licenza ODbL (Open Database License): `rete.toml`,
    `rete_elettrica.toml`, `mondo.bin` e `ostacoli.bin` sono database derivati sotto la stessa licenza, e chi pubblica il
    gioco deve dirlo: «© OpenStreetMap contributors».
