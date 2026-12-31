# Tavole di prova della guida di stile

Stato al 30/10/2026: fatte tutte le 11 tavole dell'elenco del dossier 10 §7.6. Ogni tavola è un'immagine 640×480 (la misura del gioco fino alla 1.7.0) a 256 colori
indicizzati, generata dal codice e salvata con la sua palette, più un'anteprima ingrandita 2× per gli schermi di oggi.

## Come si rigenerano

```bash
python3 -I tools/stile/tavole.py /home/randolph/Claude/melchior-f19_f117
```

Si possono indicare le tavole volute come argomenti in più (per esempio `1 3`). Servono Python 3 con Pillow e NumPy
(quelli di sistema bastano). Le tavole finiscono in `tavole/`, le anteprime in `tavole/anteprime_2x/`.
In `data/stile/` non scrivono: palette e caratteri del motore li fa `tools/stile/esporta_motore.py` (nodo 123).

| File | Ruolo |
|---|---|
| `tools/stile/tela.py` | Tela indicizzata 640×480 e primitive d'epoca: linee di Bresenham, poligoni a scansione, cerchi, smussi e viti, retino Bayer 4×4 ancorato allo schermo |
| `tools/stile/palette.py` | Palette a blocchi (dossier 10 §7.1) per giorno, crepuscolo e notte, palette notturna del cockpit, colormap di luce e di nebbia |
| `tools/stile/glifi_gost.py` | Glifi a tratto del carattere tecnico sulle proporzioni GOST 2.304 tipo Б: latino, cifre, accenti italiani, dieresi tedesche, ß, segni tecnici, cirillico per il falso cirillico |
| `tools/stile/glifi_fosforo.py` | Glifi a matrice 5×7 dei display a CRT |
| `tools/stile/caratteri.py` | Le famiglie di caratteri ricavate dai glifi, e la funzione del falso cirillico |
| `tools/stile/rilievo.py` | Carica i tasselli Copernicus GLO-90 e li ricampiona su una griglia metrica locale |
| `tools/stile/raster3d.py` | Rasterizzatore a triangoli a frammenti, con z-buffer e attributi corretti in prospettiva |
| `tools/stile/carta.py` | Carta topografica dal rilievo: curve di livello, boschi (dalla ruvidità delle chiome nel GLO-90), corsi d'acqua (riempimento delle conche e accumulo del deflusso) |
| `tools/stile/tavola1_palette.py` … `tavola11_debriefing.py` | Le tavole (la 3 fa anche la 4) |
| `tools/stile/tavole.py` | Punto d'ingresso |

La tavola 5 legge il rilievo da `data/grezzi/dem_glo90/`: i tasselli `Copernicus_DSM_COG_30_N50_00_E009_00_DEM.tif`
e `…_E010_00_DEM.tif` (3,7 MB ciascuno), scaricati il 30/10/2026 da
`https://copernicus-dem-90m.s3.amazonaws.com/`. Copernicus DEM GLO-90: © DLR e.V. 2010–2014 e © Airbus Defence and
Space GmbH 2014–2018, fornito nell'ambito di Copernicus dall'Unione europea e dall'ESA; uso libero con attribuzione
(dossier 08 §1).

## Dati esportati per il motore (`data/stile/`)

| File | Formato |
|---|---|
| `palette_giorno.pal`, `palette_crepuscolo.pal`, `palette_notte.pal` | 768 byte, RGB a 8 bit; cambiano solo le fasce del cielo (224–239). Blocco della scena nella disposizione «12»: 80–151 sei rampe del terreno da 12 (bosco, prato, roccia, sabbia, neve, acqua), 152–159 cemento, 160–207 sei rampe di vernici da 8 (grigio chiaro, grigio-blu, grigio scuro, verde, sabbia, crema) |
| `palette_notte_cockpit.pal` | Come la notte, con il blocco del cockpit, del fosforo e delle spie in versione notturna |
| `luce.cmap` | 32 tabelle da 256 byte: `luce[livello][indice]`, livello 24 = luce piena, sopra schiarisce fino a circa 1,3. Sposta l'indice solo dentro la sua rampa |
| `nebbia_<variante>.cmap` | 16 tabelle da 256 byte verso il colore della foschia della variante, ricerca in CIELAB su scena, fuoco e cielo |

## Le tavole

### 1. Palette e colormap (`01_palette_giorno.png`, `_crepuscolo`, `_notte`)
- Le 256 voci in griglia, con la legenda dei blocchi.
- Le 8 rampe della scena da 16 gradini, i 32 livelli di luce del gradino 10 e la luce continua risolta a retino (il
  «Gouraud con colori a retino»).
- Le 8 rampe che sfumano nella foschia della variante, a 16 livelli e a retino.
- Le fasce del cielo, il fuoco e il fumo, la matrice di Bayer con i mezzi toni fra due gradini.

### 2. Caratteri (`02_caratteri.png`)
- **GOST tecnico** su pannello Sukhoi, inciso con ombra di 1 px: `gost_b10` (maiuscole di 10 px), `gost_b10i`
  (inclinato di un pixel ogni 4 righe), `gost_a14` (tipo А), `gost_b7` (targhette), `gost_cifre5` (scale degli
  strumenti).
- **Fosforo 5×7** in verde (HUD) e ambra (MFD).
- **Stampino** da 16 e 24 px: i ponti si ricavano da soli dove un tratto tocca l'altro, e in alto e in basso negli anelli.
- **Timbri** in falso cirillico.
- **Macchina da scrivere**: ricavata dai tratti GOST con grazie ai piedi dei fusti, passo fisso di 8 px, inchiostro
  irregolare ma riproducibile (seme fisso).
- **Falso cirillico** da far leggere, e **topografico** (città, acque inclinate, regioni spaziate, quote).

### 3. Cockpit di giorno (`03_cockpit_giorno.png`) e 4. di notte (`04_cockpit_notte.png`)
Stesso stato di volo in tutti gli strumenti: 950 km/h, 120 m dal suolo, 450 m di quota, prua 247°, beccheggio −2°,
rollio 10° a destra, attacco a una batteria HAWK a 12,4 km con due KAB-500L.

- **Vista**: cielo a fasce a retino, campi stretti e lunghi come in Assia, strade, colline nella foschia. Il terreno è
  proiettato pixel per pixel col rollio e il beccheggio veri (8 px per grado), quindi orizzonte, scala dell'HUD e KPP
  coincidono. Di notte: luce al livello 3, foschia scura, stelle, Luna di mezzo grado.
- **HUD**: scala di beccheggio, vettore velocità, prua, nastri di velocità e quota, quota radar, Mach e G, modo
  d'attacco, bersaglio designato. Di notte più tenue, con un alone al 25 %.
- **Colonna 1**: KPP con la convenzione sovietica (nastro bianco sopra e nero sotto che resta orizzontale, sagoma
  dell'aereo che ruota, scala del rollio in basso), velocità, quota, quota radar.
- **Colonne 2 e 3**: MFD a pagine, verde (carta con rotta, minacce e bersaglio) e ambra (immagine TV della batteria con
  il reticolo del laser).
- **Colonna 4**, su pannello turchese più vecchio: SPO-15 con il CWAR dell'HAWK avanti a destra a 30° (settore, tipo
  «MED», potenza 5/10) e l'indicatore di firma con la RCS per settore e le tacche dei radar noti.
- **Cornice**: Ekran a sinistra; carburante e cartucce a destra.
- **Notte**: palette notturna del cockpit, pannelli quasi neri, scritte fluorescenti verde-giallo.

### 5. Terreno (`05_terreno_giorno.png`, `_crepuscolo`, `_notte`)
Il rilievo vero della Rhön dal GLO-90, ricampionato a 90 m e reso con il rasterizzatore a triangoli. Camera 250 m
sopra il suolo a sud-ovest della Wasserkuppe, prua 052; la Wasserkuppe è segnata nel punto proiettato dalle sue
coordinate, come prova della georeferenziazione.

- In alto, a 640×300: Gouraud a retino con una texture leggera (campi stretti e lunghi, grana delle chiome nei boschi,
  paesi). In basso, a 316×150: poligoni piatti e Gouraud a retino senza texture.
- Luci: giorno (Sole a 30°), crepuscolo (Sole a 4°, rilievo radente), notte (Luna a 28°, luce al livello 1–5).
  Foschia dalle colormap di nebbia, con visibilità di 45, 24 e 9 km.
- Il GLO-90 è un modello di superficie: le chiome alzano i boschi di 20–30 m. Due passate di media 3×3 ammorbidiscono
  i gradini ai bordi dei boschi.
- I materiali sono ancora procedurali (pendenza, quota, macchie di 700 m): i boschi quadrati sono un limite della
  prova. Nel gioco verranno dalla copertura del suolo del 1990 (dossier 08).

### 6. Sensori (`06_sensori.png`)
La stessa batteria I-HAWK in una radura, vista dall'alto a 8 ingrandimenti, ricavata da una mappa di materiali con
albedo, altezza e due temperature stimate:

- **TV di giorno** (tipo Kaira), in ambra: contrasto pieno e ombre del Sole;
- **TV a bassa luminosità di notte** (tipo Merkuriy): Luna al 30 %, guadagno alto, rumore di fotoni, aloni della
  lampada del posto comando e dei fari del camion;
- **termico «1989» di notte**, in verde, a bianco caldo: rivelatore di 96×64 punti, sfocato, con le strisce di non
  uniformità delle righe. Strada, cemento e bosco restano più caldi del prato; generatore, camion e radar spiccano;
- **termico all'alba, nel crossover** (dossier 07 §5): quasi tutto alla stessa temperatura, il guadagno automatico
  insegue generatore e camion e il resto si appiattisce.

### 7. Briefing (`07_briefing.png`)
Il fascicolo sul tavolo della sala di preparazione, con la palette delle schermate di carta (il blocco della scena
ridefinito con fogli, legno, grigi fotografici, matite e tinte della carta: `palette.costruisci_carta`).

- **Ordine di combattimento** dattiloscritto: righe un po' alte o basse, nastro su due livelli di nero, timbro
  «SEGЯETISSIMO» viola ruotato di 3,5° con stampa incompleta, «Esemplare № 2», una correzione a penna sui dati vecchi
  del radar, l'ora sul bersaglio sottolineata a matita rossa, firma e protocollo.
- **Carta 1:200 000**, foglio M-32-XVI «Fulda», piegato sull'angolo nord-est: curve di livello ogni 40 m con la quinta
  ingrossata, boschi e corsi d'acqua ricavati dal rilievo vero, reticolo chilometrico ogni 4 km con le cifre abbreviate,
  cornice e diciture. Strade e paesi sono **schematici**: nel gioco verranno da OpenStreetMap corretto all'epoca
  (dossier 08).
- **Carta di lavoro** a matite: rotta e punti in rosso, minacce in blu (nemico in blu, convenzione sovietica), e il
  **tratteggio blu** delle zone in cui il radar della Wasserkuppe vede un aereo a 100 m dal suolo, calcolato sul rilievo
  con la terra a 4/3; più fitto dove la scoperta è più probabile. È il pianificatore RCS della visione §10.2 nella sua
  forma più semplice.
- **Foto di ricognizione** in bianco e nero a retino, con la graffetta, e una legenda su un cartoncino.

### 8. Simboli (`08_simboli.png`)
- **Carta di lavoro sovietica**: posti comando a bandierina (triangolo, rettangolo, coda di rondine), carri a rombo,
  difesa aerea con la freccia, radar col semicerchio, finte in verde con la «Л», linee piene e tratteggiate; nostri in
  rosso, difesa aerea in nero, nemico in blu. Aeroporto, aviazione e bersaglio sono disegno nostro (asterisco).
- **Documenti NATO intercettati**: rettangoli con il simbolo della funzione e le taglie (II, III, X, XX), NATO in blu e
  Patto in rosso, oppure doppia linea in monocromia; timbro di traduzione del servizio informazioni.

### 9. Effetti (`09_effetti.png`)
Quattro strisce di quattro fotogrammi a 1/30 s:
- **lampo di notte**: la scena schiarita per un fotogramma, poi il fulmine. Nel motore è un cambio della palette di
  tutto lo schermo; qui, con una palette sola, lo si simula con la colormap di luce;
- **esplosione**: la palla di fuoco scorre lungo la rampa del fuoco fino al fumo, detriti su traiettorie balistiche,
  luce sul terreno vicino che sfuma a retino;
- **fumo**: trasparenza a retino, più rado in quota, più scuro dove è più denso, piegato dal vento;
- **bengala** che cadono dietro l'aereo, e **traccianti** del Gepard con gli scoppi in quota.

### 10. Fluidità (`10_fluidita.png` e `10_fluidita.gif`)
La simulazione avanza a 1/30 s e lo schermo mostra 50 fotogrammi al secondo. La **GIF** (100 fotogrammi da 20 ms, anche
ingrandita in `anteprime_2x/`) mette affiancati i due casi: senza interpolazione il moto scatta, perché alcuni stati
restano a video 40 ms e altri 20; con l'interpolazione fra gli ultimi due stati il moto è regolare, con un passo
(33 ms) di ritardo. La tavola PNG spiega il meccanismo: cronologia di passi e fotogrammi, grafico dello scarto del
bersaglio, quattro fotogrammi consecutivi per metodo. Il moto si giudica solo nella GIF.

### 11. Debriefing (`11_debriefing.png`)
- **Carta** centrata sulla rotta, alla stessa scala nei due sensi (sconfina sul foglio M-32-XVII): rotta prevista a
  matita rossa tratteggiata (azione pianificata), rotta volata a penna, i tre punti in cui il Prizrak è stato scoperto
  in blu e numerati.
- **Filmato del sensore**: il fotogramma della TV due secondi prima dell'impatto, a fosforo ambra.
- **Foglio dell'analisi dei voli** (разбор полётов, dossier 05): cronologia dattiloscritta con i rimandi ai punti della
  carta, esposizione in secondi per minaccia a barre di matita, precisione e carburante, il voto **4** cerchiato a
  matita rossa e la motivazione a penna del comandante di squadriglia.
- Il volo raccontato è inventato ma coerente con i dossier: la Wasserkuppe vede in banda S e l'SPO-15 resta muto;
  la virata larga al punto 2 mostra il fianco al radar.

### Confronto della palette (`tavole/confronto_palette/`)
Proposta del dossier 14 §10.3: nel blocco della scena le rampe del terreno scendono da 16 a 12 gradini, il cemento a 8,
e si liberano **sei rampe di vernici da 8** (grigio chiaro, grigio-blu, grigio scuro, verde, sabbia, crema). La palette
ora ha le due disposizioni (`palette.usa_layout("16" | "12")`), e la tabella `palette.tab()` traduce gli indici, così
ogni tavola funziona con entrambe. Il confronto rigenera con le due disposizioni le tavole 1, 3 e 5 e una tavola nuova,
**1b — vernici e mimetiche**: dodici schemi reali dell'epoca (Hill II, European I, RAF, Luftwaffe Norm 83, F-15C,
MiG-29, Su-24/25, Asia Minor, Prizrak, aereo di linea, NATO tre colori, mezzi sovietici).

Esito: il **terreno a 12 gradini** è praticamente identico a quello a 16 (tavole 3 e 5); le **mimetiche** guadagnano
molto, con verdi militari spenti al posto del verde prato e grigi giusti. **Adottata il 30/10/2026**: la disposizione
«12» è la predefinita, tutte le tavole e i dati di `data/stile/` sono rigenerati con essa; la «16» resta solo per i
confronti.

```bash
python3 -I tools/stile/tavole.py /home/randolph/Claude/melchior-f19_f117 confronto
```

### Il Prizrak nello stile del motore (`tavole/prizrak/`)
Primo modello 3D del T-6S (`tools/stile/prizrak_modello.py`), circa 300 facce, costruito dai dati dei dossier 01 §7 e
09 §5: 21,5 × 14,0 m, freccia di 48°, bordo d'uscita a freccia inversa, derive inclinate di 30°, fusoliera romboidale a
facce larghe, prese sotto i bordi d'attacco, ugelli tondi sotto la coda a castoro, tettuccio senza montanti, due baie
principali e due laterali, torretta ventrale dietro le baie, stelle rosse sulle derive. Facce piatte, perché le
sfaccettature si devono vedere; vernice grigio scuro antiradar dalla rampa di vernici (disposizione «12»).
- `p1_in_volo.png`: in volo sulla Rhön, sul terreno vero della tavola 5, nella vista esterna d'inseguimento; sotto, da
  sotto con le baie aperte (due KAB-500L, R-73 sui trapezi, torretta fuori), da dietro (ugelli tondi, il punto debole) e
  di fronte.
- `p2_tre_viste.png`: tavola tecnica in stile cianografia, pianta, profilo con baie aperte e torretta fuori, fronte, con
  i dati principali.

```bash
python3 -I tools/stile/tavole.py /home/randolph/Claude/melchior-f19_f117 prizrak
```

## Cosa giudicare

1. **Palette**: le rampe della scena (soprattutto prato e bosco, che faranno quasi tutta la Germania) e i colori del
   cockpit, che sono stime da tarare su foto.
2. **Caratteri**: leggibilità del `gost_b7` e del falso cirillico; la macchina da scrivere va bene così o la vogliamo
   più nera?
3. **Cockpit**: la griglia (vista 640×300 e 4 colonne) basta? Gli strumenti di volo nella colonna 1 sono stretti.
4. **Sigle italiane** al posto delle lettere cirilliche dell'SPO-15 (CAC, LUN, MED, COR, SCO, ALT).
5. **Terreno**: quale resa tenere come base (la texture leggera costa poco e dà molta lettura delle distanze); la
   notte lunare è abbastanza leggibile?
6. **Sensori**: deciso il 30/10/2026, degrado realistico come nella tavola, tarato sui dati; l'immagine pulita è
   un'assistenza. Resta da confermare ambra per la TV e verde per il termico.
7. **Briefing**: la carta è ancora fitta a 640×480; nel gioco si potrà ingrandire e spostare. Va bene il tratteggio
   come linguaggio del pianificatore?
8. **Simboli**: le forme disegnate da noi per aeroporto, aviazione e bersaglio.
9. **Effetti**: densità del fumo e durata del lampo.
10. **Fluidità**: la differenza nella GIF si vede bene? Conferma la scelta di interpolare (visione §13).
11. **Debriefing**: quanto mettere sul foglio e quanto in schermate a parte (statistiche, replay).

## Limiti noti

- I colori del cockpit, del fosforo e delle spie non vengono da misure: sono stime del dossier 10 §3.5.
- Il terreno della tavola 3 è un motivo procedurale; quello della tavola 5 è vero, ma con materiali procedurali.
- Le immagini dei sensori sono sintetiche, con temperature e albedo stimati: il modello fisico è nel dossier 07.
- Le etichette dei tasti degli MFD sono provvisorie.
- Il rasterizzatore delle tavole impiega alcuni secondi per immagine: serve a giudicare l'aspetto, non è il motore.
