# G — Grafica e audio d'epoca

*Stato: scritto alla versione 0.73.1 (8/11/2026), riletto alla 0.104.0 (15/12/2026). Riferimenti: dossier 10 (grafica e interfaccia d'epoca, §1, §2, §4,
§6, §7), `docs/01_tavole_di_prova.md` (le undici tavole della guida di stile, la 10 della fluidità),
`docs/03_telaio_cockpit.md`. Dalla 1.7.0 la misura della tela, la focale e le disposizioni in un posto solo (§G.3.1.1,
§G.3.6), senza un pixel cambiato. Codice: `engine/grafica/` (tela, palette, caratteri, camera, resa del terreno, modelli,
popolamento, effetti, cockpit, immagine, squadra), `engine/piattaforma/` (finestra e audio SDL3, miscelatore),
`engine/app/miscelatore.hpp`, `sintesi_radio.hpp`, `voci_radio.hpp`, `morse.hpp`, `regia.*`, `scena_intro.hpp`,
`opzioni.*`, `volo_hud.cpp`, `volo_mfd.cpp`. Dati: `data/stile/`, `data/modelli/`, `data/suoni/`, `data/musica/`,
`data/voci/`, `data/regia/`, `data/scenari/luce.toml`. Strumenti: `tools/stile/`, `tools/modelli/`, `tools/suoni/`,
`tools/musica/`, `tools/voci/`, `tools/video/`.*

L'uso (opzioni, viste, musica, intro) è nel volume 1: capitolo 2 (§2.7 di notte, §2.10 le opzioni, §2.15 la musica,
§2.16 l'intro e il video), capitolo 3 (§3.12 il corpo del pilota, §3.15 quel che si sente), capitolo 11 (le nubi, la luce
di notte), capitolo 12 (§12.1.4 il dettaglio delle nubi, §12.1.5 le voci della radio). Qui ci sono il come e il quanto.

**Omaggio, non copia.** Lo stile richiama i simulatori per PC di fine anni '80 e primi '90 (VGA a 320×200 e 640×480,
256 colori indicizzati, musica da Roland MT-32 o da Sound Blaster) e in particolare *F-19 Stealth Fighter* (1988) e
*F-117A Nighthawk* (1991) di MicroProse. Di quei giochi e dei loro manuali non è ripreso niente: palette, caratteri,
modelli, suoni, musica e voci sono nostri o di licenza libera, e il motore è scritto da zero. Il dossier 10 §1 racconta
che cosa facevano gli originali; qui si descrive soltanto il nostro modello.

## G.1 Cosa simula

Un'immagine e un suono «d'epoca» prodotti da un motore moderno: tutto si disegna in software su una tela di 960×540 pixel
a 256 colori indicizzati, con poligoni a facce piatte, luce e foschia ottenute da tabelle (colormap) e mezzi toni a
retino ordinato, come si faceva nel 1995; il computer di oggi serve a farlo a ritmo pieno, non a cambiare l'aspetto.
L'audio mescola suoni campionati di licenza libera, una musica scritta e sintetizzata per il gioco in due «schede»
(il carattere di un MT-32 e quello di una FM da Sound Blaster), e una radio in banda stretta con voci sintetiche.
Niente di questo capitolo entra nella simulazione: la grafica e l'audio leggono lo stato, non lo scrivono, e l'impronta
dei voli e i nastri non dipendono da loro.

## G.2 Stato

*Nel gioco* all'8/11/2026, versione 0.73.1; riletto alla 0.104.0 (15/12/2026). Le parti sono entrate per nodi:

| Parte | Versione | Note |
|---|---|---|
| Tela, palette, colormap, caratteri FNT2, istantanee BMP, camera | nodi 1–4 | ripresa la struttura di melchior-688, guida di stile del 30/10/2026 |
| Resa del terreno, modelli a facce piatte | nodi 4–6 | tavola 5 portata nel motore |
| Cockpit (pannelli, strumenti, zone), HUD, MFD a fosforo | nodi 5, 7, 12, 13, 44 | tavole 3, 4, F7–F9, C4 |
| Notte: palette e foschia per giorno, crepuscolo e notte, astri, luci, ombre | 0.34.0–0.36.0 | taratura di Ward |
| Effetti (fuoco, fumo, scie) | nodo 6 e seguenti | tavola 9 |
| Popolamento del teatro | nodo 37 (0.37.0) | case, strade, traffico |
| Suoni Freesound e miscelatore | 0.58.1, 0.62.0 | originali scaricati il 7/11/2026 |
| Immagine finita: bordi lisci e tubi d'epoca | 0.65.0, corretta 0.66.1 | nodo 65 |
| Musica e voci della radio | 0.67.0 | nodo 63 |
| Regia: intro e video | 0.68.0 | nodo 64 bis |
| Nubi in volume, torri, pioggia (solo resa) | 0.70.0 | |
| Disegno più svelto (squadra di thread, istanze a blocchi) | 0.72.3 | immagine identica al pixel |
| Alone dell'HUD rifatto al cambio di palette; nubi portate dal vento anche verso nord | 0.73.1 | correzione |
| Vetro combinatore dell'HUD disegnato: telaio fuori dal campo, tinta a retino dentro (§G.3, sotto l'ordine di disegno) | 0.78.1 | correzione; forma PROPOSTA DI GIOCO |
| Voce di bordo: cicalino e frase scritta sull'HUD | 0.76.0 | nodo 76; nessun file di voce |
| HUD a zone fisse uguali in tutti i modi; comandi sull'unità dell'HUD (luminosità, griglia, filtro giorno/notte, ФКП) | 0.80.1 | correzione; volume 1, §2.3 |

*In arrivo* o *concept*: vedi §G.6 (texture leggere, voce d'allarme, opzione «Sound Blaster 1989», color cycling del
fuoco).

## G.3 Il modello

### G.3.1 La tela e la presentazione

Tutto il gioco disegna su una sola tela `Tela` di **960×540 byte** (640×480 fino alla 1.7.0), uno per pixel, ciascuno un indice di palette
(`grafica/tela.hpp`; dalla 1.7.0 la misura è scritta solo lì, §G.3.1.1). La tela ha un rettangolo di ritaglio e le primitive d'epoca: rettangoli pieni, cornici, linee
orizzontali e verticali, linee di Bresenham (`tela.cpp:52`). Un'istantanea si salva come BMP a 8 bit con la sua palette
(intestazione 14 + 40 byte, palette 1024 byte, righe dal basso; file di 14 + 40 + 1024 + 960·540 = 519 478 byte,
`tela.cpp:65`).

I colori diventano RGB solo alla presentazione (`piattaforma/finestra.cpp`): la palette dà una tabella di 256 colori
ARGB, la luminosità passa per una tabella di gamma

    lut(i) = round(255 · (i / 255)^(1/γ))         (finestra.cpp:144)

con γ fra 0,7 e 1,8 (opzione LUMINOSITÀ; a 1 i colori del gioco). L'uscita **nitida** (di serie) ingrandisce a multipli
interi senza filtri; l'uscita **sharp bilinear** (`F10`) porta la tela al multiplo intero che copre la finestra e poi
sfuma linearmente fino alla misura della finestra. Se l'opzione immagine non è neutra, la tela passa prima da
`Immagine::elabora` (§G.3.13) a k volte la sua misura, con k = clamp(s, 2, 4), s la scala della finestra
(`Finestra::presenta`), dalla 1.8.0 su un altro filo.

**La scala della finestra** (*1.8.0*, `grafica/schermo.hpp`: conti senza SDL, provati su tutti gli schermi della tabella). Con S = (w, h) la misura dello schermo e U la sua area utile, tolti pannello del sistema, titolo e bordi:

    k(w, h) = max(1; min(⌊w/960⌋; ⌊h/540⌋))            la scala intera
    uso(S)  = min(w; 960k) · min(h; 540k) / (w·h)      quanta parte dello schermo copre
    finestra: k(U) con LA PIÙ GRANDE (scelta 0), se no min(scelta; k(U)), al più 6
    si propone SFUMATA se w ≥ 2560 e uso(S) < 0,60, una volta sola

| Schermo | k | uso | Si propone? |
|---|---|---|---|
| 1280 × 720 | 1 | 56 % | no: è stretto |
| 1920 × 1080 | 2 | 100 % | no |
| 1920 × 1200 | 2 | 90 % | no |
| 2560 × 1440 | 2 | 56 % | **sì** |
| 2560 × 1600 | 2 | 51 % | **sì** |
| 3440 × 1440 | 2 | 42 % | **sì** |
| 3840 × 2160 | 4 | 100 % | no |
| 5120 × 2880 | 5 | 88 % | no |

Il titolo della finestra, finché il sistema non dice il suo, conta 32 punti (STIMA). La domanda sta sul foglio degli ordini (`scena_missione_schermo.cpp`); la risposta si salva in `opzioni.txt` (`sfumata_chiesta=1`).
La chiave vecchia `scala_finestra` contava volte 640 × 480: si legge e si riscrive com'era, per chi torna indietro, e la scelta nuova sta in `scala_finestra_960`.

#### G.3.1.1 Una misura sola: la tela, la focale, le disposizioni (*dal nodo 111, 1.7.0*)

**Perché.** Fino alla 1.6.1 i 640 e 480 della tela erano scritti a mano in una ventina di file, col campo visivo in due formule che coincidono solo a 640 punti di larghezza. Dalla 1.7.0 la misura
è una riga, e tutto il resto ne viene. Dalla **1.8.0** (nodo 112) quella riga dice **960 × 540**.

**La misura** (`grafica/tela.hpp`). `MisuraTela` tiene larghezza, altezza e focale:

| Costante | Larghezza | Altezza | Focale | Campo di traverso | |
|---|---|---|---|---|---|
| `TELA_960` | 960 | 540 | 614,4 punti | 76° | **quella del gioco** dalla 1.8.0, decisa il 22/12/2026 |
| `TELA_640` | 640 | 480 | 512,107 punti (320 / tan 32°, `0x1.000db3ca8e8a3p+9`) | 64° | quella fino alla 1.7.0: resta per le prove |

`MISURA_TELA` dice quale vale. Da lì `LARGHEZZA_TELA`, `ALTEZZA_TELA` e `FOCALE_MONDO` (§G.3.6). La focale entra nella simulazione in un punto solo, la linea di mira del casco: per i nastri di prima quella linea ha gli
angoli di allora, scritti nel codice (regola `tela_960`, capitolo A1, §A1.3.8).

**Le disposizioni** (`app/disposizioni.hpp`). Per ogni schermata i suoi rettangoli, in un posto solo, coi nomi che usano sia il disegno sia il clic:

- le schermate **in volo** vengono da `TELA`: la pagina a pieno schermo e i suoi tasti, il blocco appunti, la scritta dello schianto, la striscia del compito, la vista divina;
- le schermate **prima del volo** (ordini, opzioni, partita veloce, addestramento, carico, briefing, fascicolo, proposta dello schermo, pausa) vengono da `TELA` anche loro, dalla 1.12.0;
- anche quelle **dopo il volo** (rapporto rapido, sviluppo, tavolo luminoso, velina, schema, debriefing), l'editor e il banco di prova, dalla 1.13.0. Fino alla 1.12.0 stavano su `TAVOLA`, un riquadro di 640 × 480 in mezzo alla tela, che non c'è più;
- ogni foglio sta nella tela, ogni riquadro nel suo foglio: `in(FOGLIO, x, y, w, h)`. Per spostare una schermata si sposta il foglio.

I pannelli del cockpit restano in `data/cockpit/prizrak.toml` (§G.3.12): sono dati.

**Niente più in cornice** (*1.11.0*). Fino alla 1.10.0 `F3`, `F6`, `F7`, `F8`, `F9` e il pieno schermo dell'MFD erano le viste di 640 × 480 spostate di (+160, +28), con una lamiera attorno. Il nodo 113 le ha
ricomposte; il campo `riquadro` del file dati e il fondo di cabina non esistono più. Le misure:

| Vista | Zone |
|---|---|
| `F3` | carta 752 × 500 e margine 208 × 500, striscia 960 × 40. Al livello 0 la carta usa 492 × 500 (`CARTA_TEATRO_W`): il teatro è 360 × 367 km, quasi quadrato, e a riquadro pieno ne resterebbe fuori un terzo in altezza. I 260 punti accanto sono il foglio del piano (`disegna_foglio_piano`, `volo_viste.cpp`). `VistaCarta` ha due riquadri e sceglie dal livello |
| `F6` | tasti 960 × 40 sopra e sotto, immagine **744 × 432**, due lati di 108, striscia 960 × 28. L'immagine conserva la forma di prima (640 × 372, 1,72): il campo orizzontale è della telecamera, il verticale viene dalla forma, quindi non si vede un grado in più. Un'immagine larga 960 ne avrebbe tagliato il 23 % in altezza |
| `F7` | mondo 960 × 64, palpebra 12, le sei colonne di `F1` alte 168, tre pannelli di 320 × 152, la cloche in 120 × 144 |
| `F8`, `F9` | mondo 960 × 148, manette 288 × 364, pannelli di 304 × 108 e uno largo in fondo |
| MFD a pieno schermo | `app/disposizioni.hpp`, `PIENO_*`: pagina 640 × 450 (5×) fra due fasce di 40, altro MFD 320 × 336 (2×), volo e motori 160 × 168, una striscia di 320 × 36. La TV è 640 × 400, come prima |

**Prima del volo** (*1.12.0*, nodo 114). I fogli con angoli a multipli di quattro punti, perché il retino 4 × 4 è ancorato allo schermo:

| Schermata | Zone |
|---|---|
| Ordini | elenco 532 × 516, anteprima 380 × 516 con cartina 348 × 176 |
| Briefing | ordine 312 × 428, appunti 312 × 76, carta 576 × 328 (al livello 0 296 × 304, tutto il teatro, e accanto il foglio del piano), foto 160 × 148, profilo 256 × 112, comando 256 × 32, cartoncino 176 × 148 |
| Fascicolo | foglio 944 × 524, carta 624 × 436, foto 432 × 432 a 1:1 |
| Carico | foglio 928 × 516, pianta 432 × 332, cartiglio 432 × 80 |
| Opzioni | foglio 928 × 500, spiegazione 432 × 120, anteprima 320 × 180 |
| Partita veloce, addestramento | 444 e 468 × 516; 404 e 508 × 516 |
| Proposta, pausa | 640 × 324; 424 × 220 |

- **La carta** segue la regola di `F3`: due riquadri, con gli stessi metri per punto di prima a ogni livello (1216 al livello 0, poi la metà). Lo stesso punto del foglio dà gli stessi metri, quindi segni e punti di rotta non cambiano.
- **Il profilo della rotta** (`app/profilo_rotta.*`): 232 campioni, uno per colonna. Per ogni radar noto risolve per la quota la stessa visibilità di `Radar::linea_di_vista` (griglia del terreno, crateri, Terra di raggio 4/3) dentro i limiti in elevazione dell'antenna. Un ostacolo alto h a una frazione s della strada lascia passare solo sopra z_r + (h − z_r)/s; il massimo su tutti gli ostacoli è la quota cercata. Si rifà solo quando cambiano la rotta o i radar.
- **L'anteprima delle opzioni** (`app/scena_opzioni.cpp`) è un secondo `VoloProva`, fermo sopra Fulda, creato la prima volta che serve: la vista frontale vera, di cui si copia un ritaglio di 320 × 180. Non è una riduzione, che non mostrerebbe i gradini di cui la voce parla. Il volo della missione non lo tocca nessuno.
- **I disegni dai modelli** (`app/disegno_modello.hpp`): la pianta del velivolo, le armi e le sagome del fascicolo sono proiezioni ortogonali dei modelli del gioco, con luce dall'alto a sinistra e gli spigoli a inchiostro.
- **La carta di ogni foglio** (`app/fogli.hpp`): liscia, cartoncino, quadretti, millimetrata, con la grana a seme fisso, tenuta pronta fra un fotogramma e l'altro.
- **Il retino degli abitati** (D98) si conta dalla tela, non dal foglio: spostando la carta non cambia fase. Dalla 1.12.0 nel briefing, dalla 1.13.0 anche in `F3`, nell'editor e nel debriefing.

**Dopo il volo** (*1.13.0*, nodo 115):

| Schermata | Zone |
|---|---|
| Rapporto rapido, sviluppo | modulo 604 × 516 e quadrati 308 × 516; orario 460 × 516 e camera oscura 452 × 516 |
| Tavolo luminoso | striscia 944 × 56; foto 600 × 450; a destra, larghi 336, strumenti 104, lente e misure 164, marca 88, segnate 80 |
| Velina, schema | foto 600 × 450; carta 496 × 496 |
| Debriefing | linguette 936 × 24, pagina 944 × 432, linea del tempo 944 × 48. Carta del sommario 560 × 256, numeri 352 × 432, grafici larghi 696 |
| Vista divina | teatro 768 × 428, pannello 192 × 428, tempo 960 × 96 |
| Editor | carta 620 × 464 (al livello 0 456 × 464, tutto il teatro, e accanto il foglio del piano), colonna 284 |
| Banco di prova | torretta 512 × 384, brandeggio, valori, palette, ingressi |

**Il quaderno del pilota** (*1.14.0*, nodo 120): copertina 936 × 484 di tela blu, due pagine 456 × 476 con 424 punti di testo, linguette 120 × 24 in alto, piede coi comandi. Obiettivi: categorie 108, griglia di sette spille per quattro file, scheda a destra. Le spille sono a 48 × 48 e nella
scheda a 96 × 96, il doppio esatto; quella non presa è a matita e si colora dal basso. La pagina composta si tiene su una tela a parte e si rifà solo quando cambia qualcosa: rifarla costa fra 1 e 5 ms, copiarla 0,04. I metalli delle spille sono nella carta a terra: in volo il segno ne disegna solo il contorno, 16 × 16.

**La telemetria nel quaderno** (*1.15.0*, nodo 121): una strisciata di carta millimetrata, 680 × 404, stesa sulle due pagine, e a destra una colonna di numeri da 204. I grafici attraversano la cucitura, che sotto la strisciata è solo una piega chiara: tenerli su una pagina sola avrebbe dimezzato il tempo che si vede. Due colori soltanto, matita rossa piena per la prima sortita e matita blu tratteggiata per la seconda; il tratteggio si apre solo dove la curva è piana. La carta della rotta si stende su un altro filo.

- **La foto del tavolo** è sempre a un ingrandimento intero: 3× il ФКП (200 × 150) e l'obliqua (128 × 128), 2× la panoramica e l'IR (256 × 56). Il clic diventa un punto del fotogramma sulla **griglia della 1.12.0**, `u = (⌊u·s₀⌋ + 0,5) / s₀` con `s₀ = min(400/w, 300/h)`: le marche possibili sono le stesse, e un `.tav` di prima si apre uguale.
- **I grafici** hanno un asse del tempo solo, e il valore a destra è letto dalla telemetria nell'istante della riga, non dal disegno. *Dalla 1.15.0* il disegno è uno solo (`app/grafici.*`) per il quaderno e per la pagina TELEMETRIA: la curva passa per ogni campione visibile, così dove un punto dello schermo ne copre tanti il tratto va dal minimo al massimo; dove un campione manca la curva si interrompe; le tacche si scelgono perché le scritte non si tocchino.
- **Le scritte delle marche** al tavolo e sulla velina, e le etichette dei punti nell'editor, si posano dopo i segni, nel primo posto libero.
- **La vista divina** scrive i minuti uno ogni due, cinque o dieci quando il volo è lungo, e raccoglie i nomi da scrivere, poi li posa uno per uno dove non coprono gli altri, con un filo se si allontanano dal loro segno.

**Che cosa resta di 640 × 480 nel codice**: solo `GeometriaNastro640`, che è la geometria dei nastri di allora (capitolo E6, §E6.3.2.1).

#### G.3.1.2 Lo strumento delle schermate (`tools/verifica_schermate/`)

Disegna ogni schermata, pagina e vista del gioco con un motore già compilato, senza finestra, e confronta due motori byte per byte (indici e palette).

    disegna.sh <radice> <build> <uscita> [filtro]      le immagini, in una cartella nuova
    confronta.py <prima> <dopo> [--centrata]           quali immagini cambiano, quanti punti e in quale riquadro

- I lavori sono indipendenti e vanno in parallelo (`PARI`, 12 di serie): missioni intere col pilota di prova, dieci e più nastri di riferimento, la vista divina, la regia, ogni vista del cockpit di giorno,
  di sera e di notte, ogni pagina degli MFD con ogni tasto, l'HUD coi bersagli, i guasti, ogni briefing, l'editor, le opzioni, il debriefing e il tavolo.
- **L'orologio è fermo nello strumento, non nel gioco**: il programma ha il suo `steady_clock::now()`, e il tempo di resa scritto in alto è sempre lo stesso.
- `--centrata` confronta le schermate a terra di una tela più grande con quelle di 640 × 480: guarda il riquadro in mezzo (fino alla 1.11.0).
- `schermate.cpp` usa solo ciò che i due motori hanno tutti e due: una schermata nuova si aggiunge lì. I clic vengono dai rettangoli di `disposizioni.hpp`; per disegnare con un motore di prima della 1.13.0 ci vuole `OPZIONI=-DPRIMA_DEL_115`.

### G.3.2 La palette a blocchi

La palette ha 256 voci RGB a 8 bit, divise in **blocchi** che non si mescolano (dossier 10 §7.1; `grafica/palette.hpp:12-26`,
`tools/stile/palette.py:8-18`):

| Indici | Blocco | Contenuto |
|---|---|---|
| 0–15 | sistema | i 16 colori EGA (nero, grigi, bianco, base) |
| 16–23 | Sukhoi | blu-grigio dei pannelli, 8 gradini |
| 24–31 | turchese | pannelli più vecchi, 8 gradini |
| 32–39 | neri | nero degli strumenti, grigi, crema delle scritte |
| 40–43, 44–47 | bachelite, rossi | maniglie, coperchi |
| 48–55 | HUD | fosforo verde, 8 gradini |
| 56–63 | ambra | fosforo ambra, 8 gradini |
| 64–79 | spie | rosso, giallo, verde, bianco × spento, medio, acceso, alone |
| 80–207 | scena | disposizione «12»: bosco 80, prato 92, roccia 104, sabbia 116, neve 128, acqua 140 (12 gradini ciascuna), cemento 152 (8), vernici 160–207 (grigio chiaro, grigio-blu, grigio scuro, verde, sabbia, crema, 8 ciascuna) |
| 208–223 | fuoco | bianco, giallo, arancio, rosso, poi quattro grigi di fumo |
| 224–239 | cielo | 16 fasce, dallo zenit (224) all'orizzonte (239) |
| 240–247 | carta | bianco carta, pastelli della carta, inchiostro viola e rosso del timbro |
| 248–255 | riservati | cursore e prove; nel volo diventano la rampa della lampada rossa (§G.3.4) |

Ogni rampa va dal più scuro al più chiaro, interpolata linearmente fra 3–4 colori chiave (`palette.py:30-36`), con la
tinta che si scalda verso i chiari e la saturazione al centro (dossier 10 §2.1). La luce sposta l'indice **dentro** la
rampa; il colore non cambia mai rampa. Un materiale di un modello si scrive come «vernice e gradino da 0 a 15», e il
gradino si porta sulla rampa vera con

    indice = inizio + (g · (n − 1) · 2 + 15) div 30          (modello.cpp:33; resa_terreno.cpp:30)

dove g è il gradino 0–15, n i gradini della rampa (12 o 8): è l'arrotondamento intero di g·(n − 1)/15.

I file stanno in `data/stile/` e li scrive `tools/stile/esporta_motore.py`:

| File | Che cosa | Differenze dalla palette del giorno |
|---|---|---|
| `palette_giorno.pal` | 768 byte RGB | — |
| `palette_crepuscolo.pal` | 768 byte | solo il cielo, 224–239 |
| `palette_notte.pal` | 768 byte | solo il cielo; non la usa il motore (§G.6) |
| `palette_notte_cockpit.pal` | 768 byte | cockpit, fosforo e spie (16–79) e cielo (224–239): 80 voci |
| `palette_carta.pal` | 768 byte | il blocco della scena (80–163) ridefinito con foglio, legno, foto, matite, tinte della carta |

*Tabella scritta a mano da `data/stile/*.pal` (0.72.6), confrontando i file byte per byte.*

### G.3.3 Colormap di luce e nebbia, e il retino

Luce e foschia non mescolano colori: **rimappano indici**, come le tabelle COLORMAP di *Doom* (dossier 10 §2.2).

- **Luce** (`luce.cmap`, 32 × 256 byte): `luce[l][i]`, con l da 0 a 31. Il livello 24 è la luce piena e lascia l'indice
  com'è; sopra schiarisce fino a 31/24 ≈ 1,29 (`palette.py:213-227`). Per ogni indice di una rampa della scena e ogni
  livello si calcola il colore voluto `RGB(i) · l/24` e si cerca il più vicino **nella stessa rampa**, in CIELAB. Gli
  indici fuori dalla scena (0–79, 208–255) restano sé stessi a ogni livello.
- **Nebbia** (`nebbia_giorno|crepuscolo|notte.cmap`, 16 × 256 byte): `nebbia[k][i]`, verso il colore della foschia della
  variante con t = k/15, cercando il più vicino in CIELAB fra scena, fuoco e cielo (80–239) (`palette.py:233-242`). Il
  livello 0 è l'identità; fuori da 80–239 (cockpit, fosforo, spie, carta, riservati) l'indice resta com'è.

Colori della foschia (`palette.py:116`): giorno (188, 198, 210), crepuscolo (150, 108, 104), notte (20, 24, 38).

Il valore continuo di luce o di nebbia si porta a un indice intero col **retino di Bayer 4×4** ancorato allo schermo
(`resa_terreno.cpp:20`):

    B = | 0  8  2 10 |
        |12  4 14  6 |
        | 3 11  1  9 |
        |15  7 13  5 |

    l = parte intera di L;  se B[y mod 4][x mod 4] < (L − l) · 16, allora l = l + 1

dove L è il livello continuo e (x, y) il pixel. La grana resta ferma sullo schermo mentre il mondo si muove, e non
tremola. È il «Gouraud a colori a retino» del dossier 10 §2.2: si interpola il livello di luce, non il colore. Il pixel
del terreno è infine `nebbia[k][luce[l][base]]`.

### G.3.4 Il passaggio fra le palette

**Giorno, crepuscolo, notte.** Ogni 10 s di simulazione (600 passi, `passo_notte`, `volo_prova.cpp:798`; il Sole fa un
quarto di grado al minuto) il volo sceglie palette e foschia dall'elevazione del Sole e_s (`aggiorna_cielo`,
`volo_prova.cpp:621-655`):

| e_s | Palette | Foschia | Luce del terreno |
|---|---|---|---|
| ≥ 6° | giorno | nebbia del giorno | ambiente 9, diffusa 19 (tavola 5) |
| −6° … 6° | crepuscolo | nebbia del crepuscolo | ambiente dalla legge di Ward, diffusa = max(0, e_s)/6 · 19; visibilità 16 + 29·f km, f = (e_s + 6)/12 |
| < −6° | notte (quella del cockpit) | nebbia della notte | dai lux di Luna e stelle con la legge di Ward (capitolo E2); visibilità 6–16 km |

Le transizioni non scattano: fra −9° e −5° la palette è `mescola(notte, crepuscolo, (e_s + 9)/4)`, fra 5° e 7°
`mescola(crepuscolo, giorno, (e_s − 5)/2)`, con

    mescola(a, b, f)[c] = round(a[c] + (b[c] − a[c]) · f)       per ognuno dei 768 byte  (palette.hpp:32-36)

È il «DAC d'epoca»: cambia tutto lo schermo a costo zero per pixel (dossier 10 §2.9, livello A). Di notte il cockpit
cambia con la scena perché usa gli stessi indici e la palette notturna li ridefinisce: pannelli quasi neri, scritte
fluorescenti verde-giallo, fosforo e spie attenuati (dossier 10 §4.5). Il disegno non cambia (`cockpit.hpp:11-12`).

**La palette del viso.** Sopra quella del cielo, `VoloProva` costruisce una palette per gli occhi del pilota
(`volo_prova.cpp:5885-5909`), ancora a livello di DAC:

    T  = 0,28 + 0,22 · clamp((e_s + 6)/12, 0, 1)            tinta della visiera abbassata
    rf = 1 + (1,15 T − 1) v,  gf = 1 + (T − 1) v,  bf = 1 + (0,8 T − 1) v
    r, g, b = R · rf, G · gf, B · bf;   L = 0,3 r + 0,59 g + 0,11 b
    s  = 1 − clamp(0,85 · gr + 0,6 · ip, 0, 1)              saturazione rimasta
    c  = occhio · (1 − 0,3 · ip) · (1 − 0,25 · gr)          luce rimasta
    r, g, b = (L + (r − L) s) c, (L + (g − L) s) c, (L + (b − L) s) c
    r = r + (255 − r) · 0,45 · ro;   g = g · (1 − 0,6 ro);   b = b · (1 − 0,6 ro)
    infine ogni canale x = x + (250 − x) · w,   w = abbaglio · (1 − 0,75 v)

dove R, G, B è il colore della palette del cielo, v la visiera abbassata (0–1), gr, ip, ro grigio, ipossia e rosso dal
modello del corpo (volume 1 §3.12), «occhio» l'adattamento al buio che un lampo toglie, «abbaglio» il Sole vicino allo
sguardo (fino a 0,45 entro 35°). Il campo che si stringe (grigio, buio) è invece a retino, dal bordo verso l'HUD (`vista_stretta`,
`volo_prova.cpp:5958-5978`).

**La lampada rossa e la carta.** Gli otto indici riservati 248–255 diventano una rampa rossa
R = 3 + 4i², G = ⌊i²/3⌋, B = ⌊i²/4⌋ per i = 0…7 (`volo_prova.cpp:193`). Di notte la carta F3 si ridisegna su quella
rampa con un retino: luminanza del giorno pesata sul rosso (0,7R + 0,15G + 0,15B), per la forza della manopola
(0,3 – 0,5 – 0,75 – 1,0), meno 45% verso i bordi (`carta_al_buio`, `volo_prova.cpp:4239-4259`).

**Le schermate di carta** (briefing, debriefing, editor) usano `palette_carta.pal`, che ridefinisce il blocco della
scena: lì non c'è il mondo 3D (dossier 10 §7.1).

### G.3.5 I caratteri FNT2

I caratteri sono bitmap nostri, disegnati sulle proporzioni della norma GOST 2.304-81 tipo Б (dossier 10 §3.1–3.3) da
`tools/stile/glifi_gost.py` e `glifi_fosforo.py`, ed esportati in **FNT2** (`tools/stile/esporta_motore.py:5-10`,
little endian):

    "FNT2"  u8 altezza  u8 interlinea  u8 spazio  u8 spaziatura  u8 monospazio  u16 glifi
    per glifo: u32 codepoint  u8 larghezza  u8 altezza  i8 riga
               poi le righe del bitmap, ceil(larghezza/8) byte per riga, bit 7 = colonna 0

«riga» è lo scarto dalla sommità delle maiuscole (negativo per gli accenti sopra le maiuscole); «monospazio» 0 vuol dire
proporzionale. L'avanzamento è il monospazio, oppure larghezza del glifo + spaziatura; lo spazio vale «spazio»; un glifo
mancante si disegna come «?» (`caratteri.cpp:79`). Il testo è UTF-8. L'opzione «ombra» disegna prima il glifo
spostato di 1 px in basso a destra in un altro colore: l'incisione delle targhette.

*Tabella scritta a mano dalle intestazioni di `data/stile/caratteri/*.fnt` (0.72.6).*

| File | Altezza (px) | Interlinea | Spazio | Spaziatura | Mono | Glifi | Uso nel gioco |
|---|---|---|---|---|---|---|---|
| `gost_b10` | 10 | 17 | 6 | 2 | — | 140 | etichette, menu, testi della regia |
| `gost_b10i` | 10 | 17 | 6 | 2 | — | 140 | inclinato di 1 px ogni 4 righe (75°): carte, note |
| `gost_b7` | 7 | 12 | 4 | 1 | — | 140 | targhette, spie |
| `gost_a14` | 14 | 22 | 6 | 2 | — | 140 | titoli di pannello e di carta |
| `gost_cifre5` | 5 | 7 | 3 | 1 | — | 22 | scale degli strumenti |
| `fosforo_5x7` | 7 | 9 | 6 | 1 | 6 | 116 | HUD, MFD, Ekran, SPO-15 |
| `macchina` | 10 | 16 | 8 | 0 | 8 | 123 | ordini, briefing, testo battuto della regia |
| `stampino16` | 16 | 24 | 8 | 3 | — | 95 | timbri, titoli di sezione |
| `stampino24` | 24 | 36 | 12 | 4 | — | 95 | titoli della regia |

Le proporzioni del tipo Б con il tratto d = 1 px (h = 10 d, spazio fra le lettere 2 d, fra le parole 6 d, passo di riga
17 d) cadono esatte in `gost_b10` (dossier 10 §3.3 [A] per la norma; il disegno è STIMA).

### G.3.6 La camera e la catena di resa

**Camera** (`grafica/camera.hpp`). Assi del mondo: x a est, y a nord, z in alto. Dati prua ψ (dal nord, oraria),
beccheggio θ e rollio φ:

    avanti  = (sin ψ cos θ, cos ψ cos θ, sin θ)
    destra0 = (cos ψ, −sin ψ, 0),  su0 = destra0 × avanti
    destra  = destra0 cos φ − su0 sin φ,   su = su0 cos φ + destra0 sin φ
    f = (w/2) / tan(campo/2)              focale in pixel
    punto p: q = ((p−o)·destra, (p−o)·su, (p−o)·avanti);  x_s = cx + f q_x/q_z,  y_s = cy − f q_y/q_z

con o la posizione, w la larghezza della vista e (cx, cy) il suo centro. *Dalla 1.8.0* f = **614,4 px** (scelta di progetto, `docs/14` §3), 10,7 px per grado al centro: la vista larga 960 ha 2·atan(480/614,4) = 76°, e dalla 1.11.0 sono larghe 960 tutte. Fino alla 1.7.0 la vista larga 640 aveva 64°: f = 320/tan 32° ≈ **512 px**, circa 8,9 px per grado. Gli esempi più vecchi di questo capitolo usano f = 512.

**Una focale sola** (*dalla 1.7.0*). `FOCALE_MONDO` (`grafica/tela.hpp`) vale per ogni vista di cabina, e la usano in quattro: la camera del mondo (`Focale`, `volo_prova.cpp`), il vetro della calotta
(`cockpit.cpp`), lo sguardo della vista con l'HUD (`Cockpit::sguardo`) e la linea di mira del casco, che ne viene. Una zona del mondo più larga vede di più, non più grande. Fino alla 1.6.1 le formule erano due:
il campo proporzionale alla larghezza (64° · w/640) per il mondo, 64° fissi per lo sguardo. Danno lo stesso numero solo quando la vista è larga 640, com'era allora ogni vista di cabina.
La vista esterna, la torretta e la foto del satellite hanno il loro campo in gradi. L'esterna (*1.8.0*) ha 2·atan(tan 30° · 0,75 · w/h) = 75,2° di traverso: in altezza mostra quanto prima, 46,8°, e di lato di più.

**Ordine di disegno di un fotogramma del volo** (`volo_prova.cpp:4143-4168`, `cockpit.hpp:6-12`):

1. `ResaTerreno::disegna`: per ogni fascia, cielo, terreno, piano oltre il bordo, pioggia, torri, nubi; poi astri;
2. strade, crateri e bruciature, conche (a scansione, senza scrivere la profondità);
3. ombre dei modelli (a retino, senza profondità);
4. modelli del mondo popolato, puntini, siti, difesa, colonne, voli (nello z-buffer);
5. luci a terra (leggono la profondità);
6. particelle di fuoco e fumo (leggono la profondità, dal lontano al vicino);
7. calotta e vetro, poi `Cockpit::disegna` (pannelli, strumenti, cornici) fuori dalle zone dinamiche;
8. le zone dinamiche: HUD, interni degli MFD, SPO-15 e firma, immagine del sensore, carta.

**Il vetro combinatore dell'HUD** (*correzione 0.78.1*, `cockpit.cpp`: `unita_hud`, `Cockpit::vetro_hud`,
`Cockpit::telaio_vetro_hud`, `Pennello::tinta_rettangolo`). Sta nei passi 7 e 8, senza un passo nuovo e senza toccare lo stato:

| Parte | Dove si disegna | Punti | Natura |
|---|---|---|---|
| Lastra | è la zona `hud` della vista (`data/cockpit/prizrak.toml`): 288 × 271, a (336, 44) nel frontale e (336, 60) nella vista alta; in F7 quella del frontale, spostata con la sua striscia di mondo. Fino alla 1.7.0 240 × 226 | con f = 614,4: ±13,2° di lato, ±12,4° in altezza | il campo dell'HUD, invariato |
| Tinta | `disegna_vetro`, dentro la lastra, dopo la calotta | i 6 punti su 16 del retino del parabrezza (gli stessi; fino alla 1.7.0 specchiati sull'asse, e in mezzo si vedeva la giunta) scendono al livello di luce 22 un'altra volta; il cielo sale di un gradino verso lo zenit | PROPOSTA DI GIOCO |
| Bordo alto | `Cockpit::disegna`, fuori dalla lastra | 2 righe: il filo della lastra (SUKHOI + 5) e sopra lo spessore (NERI + 2), un punto più corto per parte: gli angoli restano smussati | PROPOSTA DI GIOCO |
| Montanti | idem | 1 colonna per tutta l'altezza (NERI + 3), una seconda nei due terzi bassi (NERI + 1) | PROPOSTA DI GIOCO |
| Traversa e bracci | idem, sotto la lastra | 2 righe di traversa, poi due bracci fino agli angoli alti dell'unità di proiezione | PROPOSTA DI GIOCO |

`Cockpit::disegna` salva e rimette le zone dinamiche, quindi niente del telaio entra nella lastra; la simbologia si
disegna dopo, ritagliata sulla lastra, e il suo alone non esce. Con l'HUD spento `disegna_hud` torna subito e resta il
vetro vuoto. Forma e misure del combinatore dell'ILS-31 non si sono trovate in fonte pubblica (cercate il 10/11/2026):
tutto il disegno è PROPOSTA DI GIOCO. Costo misurato: il cockpit frontale (calotta, vetro e pannelli) passa da 1,58 a
1,72 ms, su un fotogramma che ne dura più di venti. Prove in `prove_aggancio.cpp` («vetro dell'HUD: …»).

**Visibilità.** Uno z-buffer a virgola mobile grande quanto la tela tiene 1/w = 1/q_z (`resa_terreno.hpp:171`): un pixel si scrive
se il suo 1/w è maggiore. È lo schema ibrido del dossier 10 §2.4: terreno e oggetti nello z-buffer, trasparenze a retino
senza ordinamento, cockpit e HUD sopra senza profondità; solo le particelle si ordinano (algoritmo del pittore).

**Ritaglio.** Sul piano vicino a 1 m per il terreno (Sutherland–Hodgman nello spazio della camera, `resa_terreno.cpp:929-957`)
e a 0,5 m per i modelli (`resa_terreno.cpp:1218`): si vola bassi senza buchi.

**Rasterizzazione.** Per ogni triangolo si calcolano le coordinate baricentriche lineari sullo schermo
(λ_i = A_i x + B_i y + C_i) e si interpolano gli attributi divisi per w, riportandoli poi con w = 1/Σλ_i (1/w_i): è la
**correzione prospettica** per pixel. Un pixel appartiene al triangolo se i tre λ sono ≥ 0, campionato al centro
(x + 0,5, y + 0,5) (`resa_terreno.cpp:859-927`).

**Parallelismo.** Tre passi, ognuno in parallelo (`ResaTerreno::disegna`, riscritto nella 1.8.0 senza cambiare un pixel):

1. `prepara_rete`: per ogni riga di blocchi, quali si vedono, e i loro vertici già in camera, illuminati e proiettati, gonne
   comprese. Si calcolano **una volta sola**; prima ogni fascia rifaceva i suoi.
2. `disegna_banda`: la vista si divide in n fasce orizzontali, n = clamp(max(w, h)/24, 1, min(thread, 20)), e ogni fascia in
   riquadri larghi 160 punti: il terreno lontano sta tutto nelle due o tre fasce dell'orizzonte, che da sole duravano quanto
   l'intero disegno. Righe e punti disgiunti della tela e dello z-buffer; il cielo si calcola alla fine, solo dove nessun
   triangolo è passato. Con il rollio oltre 45° (|destra_z| > |su_z|) fasce e riquadri si scambiano.
3. Montagne oltre il bordo, pioggia, torri dei temporali e nubi, a fasce intere.

I pesi di un triangolo si sommano sempre dal bordo della **fascia**, non da quello del riquadro, e una fascia scarta gli stessi
blocchi di prima: così gli arrotondamenti e le gonne non dipendono da come è diviso il lavoro. I modelli si preparano a
blocchi di istanze in parallelo (da 64 istanze in su) e si rasterizzano a fasce di otto righe (da 400 triangoli in su), sempre
nello stesso ordine: l'immagine è identica a quella disegnata in un filo solo. I lavori vanno a una **squadra** di
thread fissa (`grafica/squadra.hpp`), con thread − 1 operai più chi chiama.

**Le parti ferme della cabina** (1.8.0, `Cockpit::prepara_vetri`): montanti, davanzale, fianco e ciglio di ogni vista sono fermi
rispetto all'aereo. Si disegnano una volta sola, all'avvio, e a ogni fotogramma si copiano a tratti di riga; resta da calcolare la tinta dei vetri, che dipende dal mondo dietro.

### G.3.7 Il terreno

**Griglia.** Il terreno di Fulda è una griglia di 4000 × 4078 celle da 90 m (dal Copernicus GLO-90; capitolo E3). La
resa la divide in **blocchi di 32 × 32 celle** (`BLOCCO`, `resa_terreno.cpp:17`) con una scatola di quota precalcolata
(minimo − 30 m − 16·90 m per le gonne, massimo + 30 m) e le normali dei vertici dalle differenze centrali
(`precalcola`, condivisa fra scene).

**Livello di dettaglio.** Per ogni blocco che tocca la fascia e sta entro la distanza massima

    d_max = min(1,05 · V, 90 000 m)                          (resa_terreno.cpp:1009)

dove V è la visibilità, il passo s (in celle) parte da 1 e raddoppia, fino a 16, finché una cella del nuovo passo
resterebbe sotto `pixel_per_cella` pixel (opzione DETTAGLIO TERRENO, di serie 10):

    finché s < 16 e f · lato · 2s / d ≤ p_c:  s = 2s       (resa_terreno.cpp:1058)

con d la distanza dalla scatola del blocco. **Esempio** (CALCOLO, f = 512, lato 90 m, p_c = 10): s = 1 fino a 9,2 km,
2 fino a 18,4 km, 4 fino a 36,9 km, 8 oltre; di giorno (V = 45 km, d_max = 47,25 km) il passo 16 non si usa. Le
**gonne** scendono lungo i quattro bordi di ogni blocco di lato·s·0,6 + 10 m (64 m a passo 1, 442 m a passo 8) e coprono
le crepe fra blocchi di passo diverso (`resa_terreno.cpp:1078`).

**Luce per vertice** (`resa_terreno.cpp:1016-1030`):

    L_v = a + d · max(0, n · s) · ombra · nubi + Σ luci dinamiche          (limite 30,9)

con a l'ambiente (di giorno 9 livelli), d la diffusa (19), n la normale, s il verso della sorgente (Sole, o Luna di
notte). «ombra» è 0 se il raggio verso la sorgente incontra il rilievo (§sotto), «nubi» 0,3 sotto uno strato e 0,8 sotto
un cirro (base ≥ 5500 m). Il massimo, 28, è un pendio rivolto al Sole; un suolo piano col Sole a 30° fa 9 + 19 · 0,5 =
18,5, metà pixel a 18 e metà a 19 col retino. Ogni luce dinamica (lampi, bengala, città di notte) aggiunge
livello·(1 − d²/r²) entro il suo raggio r.

**Ombre del rilievo** (`in_ombra`, `resa_terreno.cpp:200-221`): da ogni vertice si avanza verso la sorgente cella per
cella (a passi di 2 oltre la 64ª, al massimo 600), partendo da 2 m sopra il suolo; se il terreno supera il raggio il
vertice è in ombra. Il risultato resta finché il versore della sorgente non si sposta di più di 0,0045 (circa un quarto di
grado, `resa_terreno.cpp:962`). Si accendono solo con la sorgente fra 0° e 35°, forza > 0,1 e l'opzione accesa
(`volo_prova.cpp:663`).

**Colore del suolo per pixel** (`colore_suolo`, `resa_terreno.cpp:44-67`). Non ci sono texture bitmap: la classe del suolo
si legge per pixel dalle coordinate del mondo interpolate, con uno scarto pseudocasuale di mezza cella a macchie di
20 m (bordi irregolari invece dei quadrati della griglia), e un hash deterministico dà la «grana»:

| Classe | Rampa e gradino (0–15) | Grana |
|---|---|---|
| campi | 30% sabbia, 70% prato, gradini 8–11 | strisce di 70 × 220 m |
| prati | prato 9–11 | 90 × 160 m |
| latifoglie | bosco 7–9 | chiome di 30 m |
| conifere | bosco 4–6 | 30 m |
| acqua | acqua 9 | — |
| abitato | cemento 8–11 | 30 m |
| industria | roccia 11–13 | 40 m |
| roccia | roccia 8–11 | 30 m |

*Tabella scritta a mano da `engine/grafica/src/resa_terreno.cpp:44-67` (0.72.6).*

**Foschia.** Per pixel del terreno: k = clamp(D/V · 15, 0, 14,999), a retino come la luce, con D la distanza del punto
interpolata (`resa_terreno.cpp:921`). Di giorno, con V = 45 km, ogni livello di nebbia vale 3 km.

**Cielo** (`disegna_cielo`, `resa_terreno.cpp:160-189`): per ogni pixel l'elevazione e (in gradi) della sua direzione,
anche col rollio, e la fascia

    fascia = clamp(15 − e/2, 0, 15)        indice = 224 + fascia, mezzi toni a retino

quindi le 16 voci del cielo coprono da 0° a 30° di elevazione, 2° ciascuna, e sopra i 30° è tutto zenit. Al tramonto un
velo rosso del blocco del fuoco (gradini 7–9) si stende dalla parte del Sole fino a 9° di elevazione, con forza
`rosso = 0,6 · clamp(1 − |e_s + 0,5|/5,5) · (1 − copertura²)` (`volo_prova.cpp:612`).

**Oltre il bordo dei dati** (`disegna_oltre`): dove il terreno non ha scritto e la foschia non è piena, un piano di campi
alla quota media del bordo, con la stessa luce e la stessa foschia: l'orizzonte non finisce nel vuoto.

**Astri** (`disegna_astri`, `resa_terreno.cpp:748-801`), solo dove lo z-buffer è vuoto: **1400 stelle** fisse senza Luna,
500 con la Luna (uniformi in sin e, sopra 1,7°), bianche 1/8, grigio chiaro 2/8, grigio scuro 5/8; il **Sole** come disco
di raggio max(f · tan 0,27°, 3) px, rosso sotto 0,05 di seno dell'elevazione, arancio sotto 0,17, poi bianco; la **Luna**
di raggio max(f · tan 0,26°, 3) px con la fase (il terminatore in x = cos(fase)·√(1 − y²)), rossa in eclissi. Con
f = 512 i dischi hanno il raggio minimo di 3 px (CALCOLO).

**Luci a terra** (`disegna_luci`): un quadrato di 2 px entro 1500 m, di 1 px oltre, visibile fino a 2V, nascosto se il
rilievo davanti ha 1/w più grande di 1,002 volte: le luci sono **emissive**, fuori dalla colormap della luce.

### G.3.8 I modelli a facce piatte

**Formato** (`data/modelli/FORMATO.md`, letto da `grafica/src/modello.cpp`): TOML con `nome`, `categoria`, `fonti`,
`dimensioni_m`, il blocco `[corpo]` (massa e volume per il capitolo E1), `[materiali]` come `[vernice, gradino]` o
`["fisso", indice]`, `[geometria]` con vertici in metri (x avanti, y a destra, z in alto, origine al suolo), facce
convesse in senso antiorario viste da fuori e un materiale per faccia, e le `[[parti]]` mobili (perno, asse, intervallo
di facce, `giri_min` per la rotazione continua o 0 se comandata, `nascosta` se ad angolo zero sta dentro).

**Resa** (`triangoli_istanze`, `resa_terreno.cpp:1114-1245`). Prima le parti ruotano attorno al perno (formula di
Rodrigues), poi il modello si orienta come la camera (prua, beccheggio, rollio) e si posa sul suolo **disegnato**
(`posata`: un mezzo segue il pendio, una struttura si interra a monte). Per ogni faccia:

    n   = normale della faccia, girata verso la camera (le facce valgono dai due lati, se il modello non è chiuso)
    lv  = a + d · max(0, n · s)
    se n · h > 0,985 (h = bisettrice fra sorgente e vista): lv += 5 di giorno, +1 di notte   lampo speculare
    lv += luci dinamiche;   relitto: lv · 0,35;   annerito: lv · luce
    colore = nebbia[clamp(⌊D/V · 15⌋, 0, 15)][ luce[clamp(round(lv), 0, 31)][materiale] ]

**Una tinta per faccia**, senza retino: le sfaccettature si devono vedere, come vuole lo stile del Prizrak (dossier 10
§2.5). Un modello chiuso (verificato da `tools/modelli/verifica.py`) scarta le facce di spalle. Le parti a giri
continui ruotano di `tempo · giri_min · 6` gradi più uno sfasamento dalla posizione, ferme nei relitti. Il relitto è alto
il 45% (o quanto dice `resta`) e piegato su un fianco.

**Budget.** `FORMATO.md` fissa circa 600 facce per modello (dossier 14). Nei 1206 file di `data/modelli/` (con le
1111 unità del censimento in `unita/`) la mediana è di 104 facce; il più grande dopo il Prizrak ha 588 facce; il
Prizrak ne ha **802** (CALCOLO sui file, 0.72.6). Il dossier 10 §2.11 proponeva 300–800 triangoli per un aereo vicino,
50–200 per un mezzo, 20–100 per un edificio (STIMA [B]).

### G.3.9 Il popolamento

`Popolamento` (`grafica/popolamento.*`) mette nel mondo case, oggetti singoli e strade di tutto il teatro da
`data/mondo/` (capitolo E3 per i dati). Qui conta solo **come si sceglie che cosa disegnare**. Per ogni modello si
preparano tre livelli: **pieno** (il file), **medio** (le 36 facce più grandi, bilanciate fra i cinque versi ±x, ±y,
sopra) e **basso** (una scatola col tetto di otto facce, o le 12 facce più grandi se l'edificio non riempie il suo
ingombro) (`popolamento.cpp:64-118, 337-347`). Con D_m il dettaglio del mondo (opzione, di serie 1) e

    px = f · raggio / distanza            (pixel occupati dal raggio del modello)

| Condizione (px · D_m) | Si disegna | Tetto (× D_m) |
|---|---|---|
| ≥ 28 | pieno | 90 |
| ≥ 9 | medio | 380 |
| ≥ 2,5 | basso | 1500 |
| px ≥ 0,6 | puntino: una macchiolina larga e alta come l'ingombro, nello z-buffer | 24 000 |
| < 0,6 | niente | — |

*Tabella scritta a mano da `engine/grafica/src/popolamento.cpp:21-32, 721-772` (0.72.6).* Chi è alto 40 m o più ha
300 posti di riserva oltre i tetti: serve a navigare (dossier 15 §16.1). Le ombre si disegnano col livello basso per i
60 modelli più vicini entro 700 m. **Esempio** (CALCOLO, f = 512, D_m = 1): una casa di raggio 7 m è piena entro 128 m,
media entro 398 m, bassa entro 1,43 km, un puntino fino a 5,97 km. Le strade si disegnano entro 16 km (autostrade, 28 m),
9 km (statali, 9 m), 6 km (secondarie, 6 m; ferrovie, 7 m). Le case di un blocco si generano dal seme della cella solo
quando si vedono, al massimo 256 blocchi in memoria: il mondo è uguale a ogni partita.

### G.3.10 Effetti e luci

**Particelle** (`grafica/effetti.*`). Quattro tipi: fuoco, fumo, scia, fiamma; ognuna con posizione, velocità, età t,
vita T, raggio da r₀ a r₁, densità. Avanzano col passo della scena e le estrazioni vengono da un contatore (splitmix64
sul seme 1986), quindi sono deterministiche (`effetti.cpp:9-15`):

| Evento | Particelle | Vita (s) | Raggio (m) | Altro |
|---|---|---|---|---|
| esplosione di raggio R: palla di fuoco | 7 (un nucleo e 6 lobi) | 0,6–1,1 | nucleo 0,6R→1,1R, lobi 0,35R→0,7R | velocità R·(1,2–2,2) m/s, frenata e^(−4 dt) |
| esplosione: fumo | 9 a terra, 5 in aria | 25–35 a terra, 15–25 in aria | 0,5R → 3R (2R in aria) | densità 0,95 / 0,8; sale 2–5 m/s a terra |
| scia di un missile | 1 a sbuffo | 20–30 | 3 → 18 | densità 0,8 (dossier 16 §7.2: 20–60 s) |
| fiamma dell'ugello | 1 a passo | 1/60 | 2 | rimessa a ogni passo |
| colonna di un relitto | 1 a sbuffo | 30–40 | 3 → 30 | sale 4–6 m/s, densità 0,9 |

*Tabella scritta a mano da `engine/grafica/src/effetti.cpp:17-90` (0.72.6).* Il fumo prende il vento,
v ← v + (v_vento − v) · 0,5 · dt, con un vento di serie di (3; 1,5) m/s che la scena sostituisce col suo.

**Disegno** (`disegna_particelle`, `resa_terreno.cpp:1545-1607`): dischi a retino, dal più lontano al più vicino, dietro
quel che li copre (lo z-buffer si legge e non si scrive). Con f_r = t/T:

    raggio  = r₀ + (r₁ − r₀) · √f_r;   raggio a schermo ≥ 1,5 px (fiamma), 0,9 (scia), 0,6 (il resto)
    fuoco:  gradino = min(⌊13 f_r⌋, 12) della rampa del fuoco; copertura 1 fino a f_r = 0,7, poi (1 − f_r)/0,3
    fumo:   gradino 12 + min(⌊3 f_r⌋, 2);  copertura = densità · (1 − f_r)
    scia:   bianco (gradino 0) fino a f_r = 0,4, poi grigio chiaro (15); copertura = densità · (1 − f_r)
    pixel a distanza δ dal centro (in raggi): c = copertura · min(1; 1,6 (1 − δ));  acceso se 16c > B + 0,5

Il fuoco è luce e non passa dalla colormap; di notte fumo e scie si scuriscono al livello del terreno
(`livello_fumo`). Nel canale termico il fumo sparisce e il fuoco è il punto più caldo.

**Lampi.** Uno scoppio di notte o al crepuscolo non cambia la palette: aggiunge una **luce dinamica** sui vertici e sulle
facce entro il suo raggio per la sua durata (per esempio 2500 m, 20 livelli, 0,4 s per una bomba,
`volo_prova.cpp:935-941, 2322`), e toglie adattamento all'occhio (palette del viso, §G.3.4).

### G.3.11 Le nubi e la pioggia (solo la resa)

Il campo delle nubi (`StratoNube`) è lo stesso che legge la simulazione (capitolo E2): densità da un rumore a valori a due
ottave con la soglia presa dai quantili, così la frazione coperta è la copertura. Il campo scorre col vento a metà
dello strato, verso est e verso nord (`scarto_x`, `scarto_y`; dalla 0.73.1, prima solo verso ovest: E2, §E2.3.2), e la resa
sposta allo stesso modo tessere, onde e filamenti (`resa_terreno.cpp:418`, `:537`). I filamenti dei cirri restano stirati
lungo x, non lungo il vento. La resa (0.70.0, `resa_terreno.cpp:346-746`)
sceglie il genere da quota, spessore e copertura:

- **cirro** se la base è ≥ 5500 m: fili anisotropi, densità al massimo 0,75, fuori dallo z-buffer;
- **cumulo** se lo spessore è fra 800 e 6000 m, la copertura ≤ 0,75 e l'opzione DETTAGLIO DELLE NUBI è su PIENO: un campo
  di altezze per tessere da 64 × 64 celle di 60 m (in una cache), attraversato a blocchi di 2 × 2 pixel con 5–28 passi
  di circa 400 m e 3 bisezioni sul bordo, il passo sfasato col retino; normale dal campo, base scura e cima al Sole;
- **strato** negli altri casi: onde a due scale, più scuro da sotto dove piove.

Le **torri** dei temporali stanno dove sono le celle del radar meteo (fusto, incudine sopra l'86% dell'altezza spinta dal
vento, scatola di 3,4 R, 4 bisezioni); la **pioggia** è un velo a blocchi di 4 × 4 pixel, al massimo 0,75 di copertura,
da otto campioni del campo `pioggia_a` sotto la base. Le nubi scrivono nello z-buffer (tranne i cirri) e coprono stelle,
terreno e modelli. Il colore di base è la neve al gradino 6, non il bianco pieno, perché sopra le nubi l'HUD resti leggibile.

### G.3.12 Il cockpit, l'HUD e gli MFD

**Il disegno.** `Cockpit` (`grafica/cockpit.*`) è il porto in C++ di `tools/stile/tavola3_cockpit.py`, `pannelli.py` e
`concept_torretta.py`: stesse coordinate, stesso arrotondamento al pari di Python (`cockpit.cpp:38-40`), stessi pixel.
Le zone vengono da `data/cockpit/prizrak.toml` (telaio, `docs/03_telaio_cockpit.md`): spostando una zona nel file si
sposta il pannello. Le primitive sono quelle d'epoca (`cockpit.cpp:63-186`): smusso con la luce dall'alto a sinistra
(bordo chiaro sopra e a sinistra, scuro sotto e a destra), viti a testa piatta di 3 × 3 px, cerchi col punto medio,
riempimenti a scansione con la regola pari-dispari ai centri dei pixel, tratteggi. Ogni colore è un indice dei blocchi
del cockpit; il cockpit non scrive mai nelle zone dinamiche (prova in §G.7). Costava circa **0,2 ms** a fotogramma
(misura della 0.72.3, a 640 × 480).

**Le due colonne nuove, l'abitacolo e la striscia larga** (*1.8.0*, `quadro_motori`, `quadro_armi`, `abitacolo`, `striscia_alta`). Seguono le regole di `docs/14` §4: ogni materiale ha almeno quattro gradini della sua
rampa, la luce viene dall'alto a sinistra, ghiere, viti, usura e ombre sono disegnate, niente superfici di un colore solo. Le parti ferme (vernice, ghiere, tacche, lamiera) si disegnano **una volta** su tele a parte
(`fondo_motori_`, `fondo_armi_`, `fondo_striscia_`, dalla 1.11.0 `fondi_viste_`, uno per vista) e a ogni fotogramma si copiano; sopra vanno lancette, spie e cifre. I colori sono indici dei blocchi del cockpit, quindi la notte è la stessa
palette notturna. I quattro pannelli di mezzo sono quelli di prima, punto per punto: li confronta una prova con l'impronta presa dalla 1.7.0 (§G.7). Da dove viene ogni valore:

| Pezzo | Valore | Comando |
|---|---|---|
| giri, gas, idraulica | gli stessi campi degli strumenti di `F7` | lettura |
| OLIO | `Sistemi::olio(i)`, 0–1: quanto ne resta. Rosso sotto 0,25, dove i cuscinetti cominciano a scaldare | lettura |
| FUOCO, PC | incendio del motore; `postbruciatore[i]` | FUOCO: `est1`, `est2` |
| T0–T3, ALI, TOT | i cinque serbatoi e il totale | lettura |
| POMPE, BARIC., GEN, BATT. | pompe spente, baricentro nei limiti, generatori, batteria | lettura |
| sagoma | armi rimaste per stazione, stazione scelta | `staz` |
| INSER., BAIE | armamento, modo delle baie | `inserito`, `baie` |
| ORIZZ., QUOTA, ROTTA, SUOLO | `Aereo::modo_sau`, l'inseguimento del terreno | `cl_orizzonte`, e i tre nomi nuovi `sau_quota`, `sau_rotta`, `sau_suolo`: la stessa strada dei tasti della pagina SAU |
| CANALE, ORA | canale della radio, ora di bordo | `canale`, `orologio` |
| CARR., FLAP, FRENO | gambe, tacca dei flap, aerofreno | lettura |

**I pannelli di `F7`, `F8` e `F9`** (*1.11.0*). Ogni pannello si scrive una volta con la classe `Quadro`, che lo percorre due volte: la prima disegna le parti ferme sul fondo della vista (lamiera, viti, usura a seme fisso,
cornici, tacche), la seconda quel che cambia (leve, manopole, spie, cifre). Le consolle sono superfici inclinate: il bordo lontano prende la luce, quello vicino l'ombra. Le regole delle scritte
(sopra una leva il nome, sotto un selettore; niente fuori cornice o sovrapposto) valgono per ogni pannello e le controlla la prova. Che cosa mostra ciò che è nuovo:

| Pezzo | Valore o comando che c'era già |
|---|---|
| sinottico del carburante (`F7`) | `serbatoi_kg` e `pompa_spenta`; ogni serbatoio sta dov'è nel modello di volo, con le capacità di `app/sistemi.cpp`. La sagoma viene dal modello (`tools/stile/sagoma_quadro.py` → `sagoma_sinottico.hpp`) |
| targhe della cloche | i sette tasti `cl_*`: il clic sul nome vale il tasto |
| lati di `F6` | brandeggio, canale, campo, avviso del canale, stato e identificazione della torretta; calore del laser, distanza, tempo all'impatto, arma e bombe in volo: tutto era già sull'immagine o sulle pagine ARMA e LASER |
| foglio del piano di `F3` | i punti di rotta con la prua, la distanza e l'ora che la pagina PIAN calcola; il profilo legge il terreno del gioco lungo le tratte |
| strisce di `F3`, `F6` e pieno schermo | `StrumentiVolo`, come la striscia della vista alta |
| struttura, cablaggi, cinghie, pedali | disegno: nessun nome, nessun comando |

**Il vetro** (`disegna_vetro`). La calotta è quella del modello (`[calotta]`, `cockpit.hpp:156-159`), proiettata con la
camera della vista. I pannelli di vetro tingono il mondo a retino, senza coprirlo: un pixel passa al livello di luce
indicato se B è sotto la soglia, e il cielo, che la colormap non tocca, sale di qualche gradino verso lo zenit:

| Pannello | Livello di luce | Gradini di cielo | Soglia (di 16) |
|---|---|---|---|
| davanti (dove c'è l'HUD) | 22 | 1 | 6 |
| di fianco | 20 | 2 | 8 |
| dietro | 18 | 3 | 12 |

*Tabella scritta a mano da `engine/grafica/src/cockpit.cpp:660-664` (0.72.6).* Di notte il mondo dietro il vetro si
ridisegna con la luce moltiplicata per la trasmissione del film del tettuccio (0,75, `luce.toml [canopy]`, STIMA [B])
e per il costo della lampada e dell'ultravioletto (`volo_prova.cpp:4169-4184`); sul vetro davanti si riflettono gli MFD
accesi, a retino 2/16 sui pixel con luminanza < 0,18.

**L'HUD** (`volo_hud.cpp`) si disegna su uno strato a parte e poi si posa sul mondo: i tratti sono `HUD + 6` e
`HUD + 7` del fosforo verde nel carattere `fosforo_5x7` e a linee, e attorno a ogni tratto il mondo si scurisce verso un
verde cupo (10, 50, 20), del 45% sui quattro vicini e del 18% in diagonale, con una tabella indice → indice calcolata sulla
palette (`volo_hud.cpp:970-1018`). Dalla 1.8.0 il vetro è 288 × 271: i nastri sono alti 118 punti (74 prima), la fascia delle prue ha 4 punti per grado (3 prima) e i tratti della scala di beccheggio si fermano a 4° dall'asse (5° prima), così non arrivano
mai alle colonne di scritte. I caratteri sono gli stessi. Dalla 0.73.1 la tabella si rifà ogni volta che la palette cambia (`alone_palette_`,
`Palette::operator==`): fra giorno, crepuscolo e notte e in ogni mescolanza del crepuscolo; prima restava quella del primo
fotogramma. È solo disegno, fuori dalla regola `correzioni_0731`. Di notte è più tenue perché la palette notturna ridefinisce il blocco
(per esempio `HUD + 6`: (161, 236, 100) di giorno, (87, 149, 53) di notte).

**Gli MFD** (`volo_mfd.cpp`). Ogni pagina si disegna su una griglia di **128 × 90** pixel in `fosforo_5x7`, tutta in una
sola rampa: verde (48–55) per l'MFD sinistro, ambra (56–63) per il destro. Il fondo è il gradino 0, scritte e tratti
stanno sui gradini più alti, le cose tenui (la carta sotto CART, i tasti che non funzionano ancora) su quelli bassi. Nell'ingrandimento a 2× i pixel si raddoppiano senza filtri; a pieno schermo la pagina è ×5, 640 × 450 px da
(0, 45) (×4, 512 × 360, fino alla 1.10.0), e a destra l'altro MFD è a 2×: si disegna su una tela a parte e si raddoppia, e un suo clic passa dalla stessa strada (`nell_altro`, `interprete_clic.cpp`). La carta a fosforo sotto la pagina CART si rifà solo quando cambia la scala.

### G.3.13 L'immagine finita: bordi lisci e tubi d'epoca

`Immagine` (`grafica/immagine.*`, nodo 65) lavora **dopo** la tela e prima dello schermo, sui colori RGB: non tocca gli
indici, quindi né la simulazione né i nastri. Il lavoro si divide per righe su al più 5 thread.

**Su un altro filo** (*1.8.0*, `grafica/filo_immagine.*`). Fino alla 1.7.0 il gioco aspettava l'immagine finita prima di disegnare il fotogramma dopo; a 960 × 540 i punti sono 1,7 volte quelli di prima. Ora `FiloImmagine`
riceve una **copia** della tela, dei 256 colori e delle opzioni, e torna subito: il gioco disegna il fotogramma n + 1 mentre l'altro filo finisce il fotogramma n.

    presenta(n):  prendi l'immagine di n − 1 (se c'è, aspettando che finisca) → consegna n → mostra n − 1

- **Un fotogramma di ritardo**, solo quando un filtro è acceso. Coi pixel nudi (SCALETTATURA su ANNI 90 e nessun tubo) la tela va diritta allo schermo, come prima.
- **Nessun fotogramma si perde**: ogni consegna si prende, in ordine. Spegnendo i filtri si mostra prima quello in viaggio, poi il primo diretto; la chiusura aspetta e mostra l'ultimo. Le istantanee vengono dalla tela, non da qui.
- **La simulazione non ne sa niente**: il filo non vede né la scena né SDL. Un errore dell'altro filo esce dalla `prendi` di chi chiama.
- Lo stesso lavoro dà gli stessi punti sul filo solo o sull'altro (prova in §G.7). ThreadSanitizer: 78 fotogrammi con cambi di opzioni, di misura e sei chiusure a metà, nessuna segnalazione (23/12/2026).
- Rifacendo la divisione per righe si è tolto un possibile blocco, che c'era anche prima: due contatori azzerati in due tempi potevano far perdere una fetta e aspettarla per sempre.

**Bordi lisci** (di serie). Due colori sono «diversi» se la somma delle differenze dei tre canali è ≥ 18
(`SOGLIA_DIVERSI`, `immagine.cpp:22`): sotto, due gradini vicini della stessa rampa non fanno un bordo. Per ogni tratto
di confine fra due righe (o due colonne) di pixel, se ai capi il confine continua un pixel più su o più giù, la linea
vera passa a metà del gradino: il tratto si ridisegna a k volte con la mescolanza dei due colori lungo la linea
ricostruita. Un angolo che non continua resta netto. Il **retino** non si liscia: il Bayer 4 × 4 è legato allo schermo,
quindi ogni suo pixel è uguale a quelli a 4 pixel di distanza nei due versi, mentre un gradino no (`segna_retino`,
correzione 0.66.1). Misure del README (nodo 65), scarto quadratico medio del confine dalla linea vera, in pixel della
tela, pixel nudi → lisci: pendenza 0,05: 0,29 → 0,01; 0,21: 0,29 → 0,05; 0,53: 0,32 → 0,14; 1,07: 0,39 → 0,25; 2,61:
0,31 → 0,08. Costo: circa 5 ms a immagine (volume 1 §2.10).

**Tubi d'epoca.** Una catena di passi, ognuno con un parametro da 0 a 1:

| Passo | Che cosa fa |
|---|---|
| fosfori | monocromo: L = (77R + 150G + 29B)/256, verdi (0,2L; L; 0,35L), ambra (L; 0,68L; 0,1L), bianchi (L; L; 0,94L) |
| sbavatura | segnale composito: Y, I, Q con sfocature orizzontali di 1, 1 + 3s, 2 + 6s px, eco della luce sui bordi e un poco di «arcobaleno» |
| rumore | ±64·r livelli per pixel, diverso a ogni fotogramma |
| persistenza | max(nuovo; vecchio · 225p/256) per canale |
| bagliore | a un quarto di risoluzione, solo da ciò che supera 150 per canale, (c − 150)²/64, riportato con interpolazione |
| instabilità, convergenza | righe spostate da due sinusoidi e una fascia che scorre; R e B spostati di ±0,7·c·k px |
| righe | luce della sottoriga 1 − r·(1 − e^(−d²/0,09)), d la distanza dal centro della riga |
| maschera | griglia, triadi o fessure; i canali fuori fase scendono a 1 − 0,7m; guadagno di compenso ≤ 1,4 |
| vetro curvo | u, v ∈ [−1, 1] → (u, v) · (1 + 0,11 c (u² + v²)) · (1 + 0,012 c); vignetta |

*Tabella scritta a mano da `engine/grafica/src/immagine.cpp:147-587` (0.72.6).* I tubi preimpostati (`scegli_tubo`,
`immagine.cpp:111-129`):

| Tubo | Maschera | Fosfori | Righe | Masch. | Curv. | Bagl. | Pers. | Sbav. | Conv. | Vign. | Rum. | Inst. |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| nessuno (di serie) | — | colori | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| monitor VGA | griglia | colori | 0,3 | 0,3 | 0,2 | 0,2 | 0,1 | 0 | 0,1 | 0,2 | 0 | 0 |
| monitor SVGA | griglia | colori | 0,1 | 0,2 | 0,1 | 0,1 | 0,1 | 0 | 0 | 0,1 | 0 | 0 |
| TV da cavo | triadi | colori | 0,6 | 0,5 | 0,5 | 0,4 | 0,3 | 0,6 | 0,3 | 0,4 | 0,1 | 0,1 |
| TV d'antenna | fessure | colori | 0,6 | 0,5 | 0,6 | 0,5 | 0,3 | 0,9 | 0,4 | 0,5 | 0,4 | 0,4 |
| fosfori verdi | griglia | verdi | 0,4 | 0 | 0,2 | 0,4 | 0,6 | 0 | 0 | 0,3 | 0 | 0 |
| fosfori ambra | griglia | ambra | 0,4 | 0 | 0,2 | 0,4 | 0,5 | 0 | 0 | 0,3 | 0 | 0 |

Tutti i valori sono STIMA di gusto, regolati a occhio. Il puntatore del mouse segue il vetro curvo
(`finestra.cpp:55-57`). `prizrak --filtra dentro.bmp fuori.bmp k tubo [nudi]` passa un'istantanea e ne misura il costo.

### G.3.14 La fluidità: passo fisso e interpolazione

La simulazione avanza a passo fisso di 1/60 s, contato in microsecondi interi (16 667 µs) perché un passo non si perda
negli arrotondamenti; il tempo reale di un fotogramma si limita a 0,25 s e i passi per fotogramma a 600 (spirale della
morte; `nucleo/orologio.hpp:16-37`). Il disegno usa

    α = accumulato / passo      (0 ≤ α < 1)
    posa = posa_prec + (posa − posa_prec) · α,   angoli per la via più corta: a + rem(b − a, 360°) · α

per posizione, prua, beccheggio, rollio e brandeggio della torretta (`volo_prova.cpp:6078-6086`). Lo stato logico non si
interpola: il replay resta deterministico. La **tavola 10** della guida di stile (`tools/stile/tavola10_fluidita.py`)
mostra perché: con la simulazione a 1/30 s e lo schermo a 50 Hz, senza interpolazione alcuni stati restano a video
40 ms e altri 20, e il moto scatta; con l'interpolazione il moto è regolare, al prezzo di un passo di ritardo. Il gioco
usa lo stesso metodo con il passo a 1/60 s. I ritmi «d'epoca» restano dove sono un segnale: i lampeggi delle spie e
l'SPO-15 vanno a frequenze fisse.

### G.3.15 Il miscelatore e i flussi audio

L'audio passa da **due flussi SDL3** (`piattaforma/audio.cpp`), sommati dal sistema:

| Flusso | Frequenza | Canali | Riserva | Che cosa |
|---|---|---|---|---|
| effetti | 44 100 Hz | 2 | 80 ms (3675 campioni) | il `Miscelatore`: anelli, suoni brevi, musica |
| radio | 22 050 Hz | 1 | 50 ms (1102 campioni) | il Morse dell'ARK e la radio in cuffia |

A ogni immagine si riempie quel che manca alla riserva. I campioni sono in virgola mobile a 32 bit; i `.wav` si
convertono al caricamento alla frequenza del flusso (`SDL_ConvertAudioSamples`, `audio.cpp:40-59`).

**Il miscelatore** (`app/miscelatore.hpp`, `piattaforma/src/miscelatore.cpp`):

- **suoni brevi**: al massimo **24** voci insieme; ognuna con guadagno g, altezza (passo di lettura, interpolazione
  lineare) e pan p ∈ [−1, 1] a potenza costante, g_s = √(1 − p), g_d = √(1 + p) (`miscelatore.cpp:106`): al centro 1 e
  1, tutto a destra 0 e √2. «Ovattato» (da dentro la cabina, o da oltre 3 km) passa per un polo
  y ← y + 0,07 (x − y), cioè un passa-basso a circa **509 Hz** (CALCOLO: f_c = −ln(1 − 0,07) · 44 100/2π);
- **anelli**: un suono continuo per id, con guadagno e altezza che inseguono il valore voluto di 0,0004 per campione
  (costante di tempo 2500 campioni, 57 ms: niente scatti);
- **musica**: due brani, uno che sale e uno che scende, con una dissolvenza lineare di **2,5 s**; fuori dal volume
  degli effetti; i brani finali (vittoria, sconfitta) non girano ad anello;
- **limitatore** a fine mescola: se il picco per il guadagno supera 0,95 il guadagno scende subito a 0,95/picco, poi
  risale di (1 − r) · 10⁻⁴ a campione (costante di tempo 10 000 campioni, 0,23 s).

I volumi delle opzioni (0–10) si moltiplicano: effetti = generale · effetti / 100, musica = generale · musica / 100,
Morse = generale · Morse / 100, radio = generale / 10 (`main.cpp:886-890`).

**Gli anelli** del volo (`Miscelatore::stato`, `miscelatore.cpp:22-39`), con g = 1 se c'è un volo e le grandezze
0–1 date dalla scena (giri, postbruciatore, vento, respiro e il mondo intorno):

| Anello | In cabina: guadagno | Da fuori: guadagno | Altezza |
|---|---|---|---|
| motore_cabina | 0,15 + 0,35 giri | 0 | 0,75 + 0,5 giri |
| motore_fuori | 0 | 0,1 + 0,45 giri | 0,7 + 0,6 giri |
| postbruciatore | 0,3 pb | 0,7 pb | 1 |
| vento | 0,35 v | 0,5 v | 0,8 + 0,5 v |
| respiro, respiro_forte | 0,1 + 0,1 r; 0,45 r | 0 | 1 + 0,3 r; 1 |
| rotolamento | 0,5 | 0,5 | 0,7 + 0,6 |
| pioggia | 0,35 | 0,2 | 1 |
| rotore, jet_lontano, cingoli, sirena | 0,2 · intensità | 0,7 · intensità | 1 |

*Tabella scritta a mano da `engine/piattaforma/src/miscelatore.cpp:25-38` (0.72.6); «a orecchio» nel codice, quindi
STIMA.*

**Suoni nel mondo** (`VoloProva::suono_a`, `volo_comandi.cpp:202-217`). Un evento a distanza D:

    g   = guadagno · min(1, D_vicino / D)          (si scarta sotto 0,01)
    g   = g · 0,5 in cabina
    pan = clamp(laterale / max(D, 50 m), −1, 1) · 0,8      rispetto alla prua
    ritardo = D / 340 m/s;   ovattato in cabina o oltre 3000 m

Il mondo intorno (aerei entro 6 km, elicotteri entro 3 km, colonne, sirene) si ricalcola una volta al secondo.

### G.3.16 I suoni

`data/suoni/` ha **37 file** a 44,1 kHz e 16 bit: 30 da originali di **Freesound**, tutti **CC0**, e 7 sintetici nostri
(rotolamento, gomme e vela da rumore filtrato; marker esterno a 400 Hz e interno a 1300 Hz; SPO-15: scoperta con due note
a 900 e 1200 Hz, aggancio con un trillo 1500/1800 Hz). Elenco, autori e pagine in `data/suoni/CREDITI.md`. Gli originali
(30 file, 163 MB) stanno in `pre_assets/suoni_originali/`, nel progetto ma non nel repository; il registro della ricerca
(151 candidati con licenza, durata e frequenza d'origine) è `docs/ricerca/suoni_registro_licenze.tsv`.

`tools/suoni/prepara.py` fa i file del gioco (`prepara.py:1-60`): converte con ffmpeg a 44,1 kHz in virgola mobile (gli
originali hanno 24 bit), per gli anelli sceglie il **tratto più uniforme** (finestre da mezzo secondo a passi di un
quarto, minima deviazione del livello e non nel silenzio) e lo chiude con un incrocio di 0,4 s; porta ogni suono al suo
livello RMS (da −12 dB per l'esplosione grande e il muro del suono a −26 dB per pioggia e pompa); rilegge la licenza dalla pagina di Freesound e
rifiuta ciò che non è CC0. Lo strumento non ascolta: controlla picco, livello e salto alla giunta.

### G.3.17 La musica

Sette brani scritti per il gioco (`tools/musica/brani.py`, spartiti come stringhe «NOTA:battiti»), tutti in minore, e
sintetizzati da `tools/musica/rendi.py` in **due versioni dello stesso spartito**, senza campioni:

| Brano | Tonalità | bpm | Anello | Durata (s) | Quando |
|---|---|---|---|---|---|
| tema | la minore armonica | 100 | sì | 67,2 | menu, opzioni, partita veloce, editor, addestramento |
| briefing | sol minore | 84 | sì | 57,1 | briefing; debriefing senza esito |
| furtivo | re minore | 76 | sì | 50,5 | in volo, finché nessuno aggancia |
| azione | mi minore | 138 | sì | 34,8 | in pericolo, e 30 s dopo |
| intro | la minore | 92 | no | 64,3 | l'intro |
| vittoria | la (con terza maggiore e minore) | 92 | no | 17,3 | debriefing riuscito |
| sconfitta | re minore | 58 | no | 21,6 | debriefing fallito |

*Tabella scritta a mano da `tools/musica/brani.py`, `rendi.py:263` (scale), `data/musica/*/*.wav` (durate) e
`engine/app/scena_missione.cpp:475-379` (0.72.6).*

| Scheda | Sintesi | Effetti | Uscita |
|---|---|---|---|
| **MT-32** (imitazione del carattere, non emulazione) | corpo sottrattivo: due denti di sega scordati di 4‰ con un passa-basso aperto all'attacco che si richiude in circa 0,2 s (il «graffio»), vibrato lento a 5,2 Hz | riverbero: 4 filtri a pettine per canale (29,7–45,3 ms), tempo 1,4 s, e 2 passa-tutto (5,0 e 1,7 ms, g = 0,7), mescolato al 5,6% | 32 kHz, 16 bit col bit più basso azzerato (**15 bit**) |
| **Sound Blaster** (FM a due operatori, come l'OPL) | portante sinusoidale modulata, sin(2πf t + I · sin(2π r f t)), inviluppi secchi; batteria di rumore | nessun riverbero; passa-basso del secondo ordine a 11 kHz come il filtro d'uscita della scheda | 32 kHz, 16 bit |

In entrambe: pan a potenza costante (cos, sin di (p + 1)π/4), passa-alto a 30 Hz, picco normalizzato a 0,8, coda
dell'anello rimessa in testa così che la giunta non abbia stacco; i brani finali sfumano in 1,5 s
(`rendi.py:207-259`). Lo strumento controlla che ogni nota stia nella scala del brano e che ogni battuta duri 4 battiti.
I file pesano 40 MB per scheda; il gioco carica solo la scheda scelta.

### G.3.18 La radio: suono e voci

**Il suono della radio** (`SintesiRadio`, `app/sintesi_radio.hpp`, a 22 050 Hz). Con lo squelch chiuso tace; all'apertura
e alla chiusura una coda di fruscio (0,02 s e 0,09 s, metà ampiezza); l'inviluppo sale e scende di 0,005 a campione.

- **La voce vera**, se c'è: passa-alto a circa 300 Hz e passa-basso a circa 2800 Hz a un polo (CALCOLO dai coefficienti
  0,082 e 0,55 a 22 050 Hz), poi una saturazione tanh(3x). Livello 0,55 · (1 − 0,5 · rumore); con rumore > 0,5 nelle
  pause dell'inviluppo sillabico scende a 0,05: dove si sente male le parole si perdono (`sintesi_radio.hpp:54-65`).
- **Il borbottio**, senza voce: un dente di sega all'altezza di chi parla (di serie 130 Hz) per due risuonatori
  (formanti 500–1000 Hz e 1100–2400 Hz, polo 0,97), a sillabe di 0,13–0,25 s, una su sette circa muta, livello 0,35.
- **Il fruscio**: rumore bianco filtrato, ampiezza 0,05 + 0,45 · rumore.
- **Il fischio** di due trasmissioni insieme (in AM non c'è cattura): un tono a 1100 Hz, ampiezza 0,25.

**Le voci** (`VociRadio`, `app/voci_radio.hpp`). Il testo della striscia è in italiano; in onda si parla la lingua del
canale (inglese a ovest, tedesco per i civili dell'est, russo per i nostri; `CanaleRadio::lingua`). Per ogni frase si
cerca il **pezzo più lungo** che il frasario conosce (fino a 9 parole), le cifre si dicono una a una, la virgola fra due
cifre si dice («VIRGOLA»), le altre virgole e i punti sono pause. Se non si conosce niente, o se le parole ignote sono
più di un terzo delle note, resta il borbottio (`voci_radio.hpp:68, 103`). La frase si compone mettendo in fila i
campioni a 11 025 Hz, letti a passo 11 025/22 050 · a con interpolazione lineare, dove

    a = 0,94 + 0,12 · ((37 · scelta) mod 8) / 7                (voci_radio.hpp:105)

è l'altezza che fa di poche voci tante persone; pausa di 0,16 s per una virgola, 0,035 s dopo ogni pezzo.

**Il formato `.vox`** (`voci_radio.hpp:131-152`): «VOX1», u32 frequenza (11 025), u32 numero di voci; per voce u16
lunghezza della chiave, la chiave UTF-8, u32 numero di campioni, i campioni int16.

**Come si generano** (`tools/voci/genera.py`, `frasario.py`). Il frasario traduce le chiavi italiane in fraseologia ICAO
inglese, in tedesco e in russo (il russo è nostro e alla buona: STIMA); i nomi di stazioni, basi, punti e nominativi
vengono dai dati del traffico. Piper 1.8.0 (GPL-3.0, usato solo per generare: non si distribuisce) sintetizza ogni chiave
con `length_scale` 0,92; il silenzio ai capi si taglia al 3% del picco lasciando 220 e 660 campioni (10 e 30 ms a
22 050 Hz), si dimezza la frequenza a 11 025 Hz (la radio passa da 300 a 3000 Hz) e si normalizza a 0,85. Otto voci,
45 MB (46,6 milioni di byte). Piper non dà due volte gli stessi campioni per la stessa chiave (provato: tre sintesi di
«Clipper», tre lunghezze diverse), quindi rifare tutto cambia tutti i file. Per le parole nuove c'è
`python3 -I tools/voci/genera.py --scrivi voci/ru_denis.vox … --solo-mancanti`, coi file da toccare: rilegge ogni `.vox`, sintetizza solo le chiavi che non ha e ricopia le
altre byte per byte. Così sono entrati i nomi inventati delle compagnie (0.94.0, E4 §E4.14.2): 11 chiavi per voce,
+1,5 MB. A regola `civili_094` spenta la striscia ha i nomi d'allora, e la voce dice quelli, che restano nella banca:

| File | Lingua | Modello | Licenza |
|---|---|---|---|
| `ru_denis`, `ru_dmitri` | russo | ru_RU-denis-medium, ru_RU-dmitri-medium | CC0 |
| `de_thorsten` | tedesco | de_DE-thorsten-medium | CC0 |
| `de_mls` | tedesco | de_DE-mls-medium, voce 3 | CC-BY 4.0 |
| `en_joe` | inglese | en_US-joe-medium | CC0 |
| `en_norman`, `en_john` | inglese | en_US-norman-medium, en_US-john-medium | pubblico dominio |
| `en_vctk` | inglese | en_GB-vctk-medium, voce 11 | CC-BY 4.0 |

*Tabella scritta a mano da `data/voci/CREDITI.md` (0.72.6).*

### G.3.19 Il Morse

L'identificativo di un radiofaro (`app/morse.hpp`): punto **0,17 s**, linea 3 punti, 1 punto fra i segni, 3 fra le
lettere, poi **3 s** di pausa e si ricomincia. Un punto di 0,17 s corrisponde a circa 7 parole al minuto (CALCOLO, con la
parola «PARIS» di 50 unità: 1,2/7 = 0,171 s). Velocità e pausa sono STIMA: l'Annesso 10 dell'ICAO non è stato
riscontrato. Il tono è una sinusoide di ampiezza 0,15 all'altezza scelta (di serie 1020 Hz, quella dell'ARK; opzioni
600–1500 Hz), con un inviluppo che insegue acceso e spento di 0,01 a campione (circa 4,5 ms) per non fare clic
(`audio.cpp:100-106`). La radio si somma sopra, a metà volume generale.

### G.3.20 La regia: la parte di resa

`Riproduttore` (`app/regia.*`) gira un elenco di inquadrature da `data/regia/*.toml` (intro: 8 inquadrature, 64,3 s, col
brano «intro»; video promozionale: 42). Ogni inquadratura costruisce la sua scena (un volo, la missione col pilota di
prova, un nastro, le opzioni, un cartello), quindi ciò che si vede è il motore stesso. Sopra la scena (`regia.cpp:269-315`):

- **bande da cinema** nere di 56 px sopra e sotto, se la regia lo chiede;
- **dissolvenza a retino**: nei primi e negli ultimi 0,6 s di ogni inquadratura i pixel con B < (1 − luce) · 16 diventano
  neri, con luce = min(t/0,6, (T − t)/0,6);
- **titolo** in `stampino24` al centro (y 260, o 240 col sottotitolo in `gost_b10`), intestazione in `gost_b10`, testo
  battuto in `macchina` a **22 caratteri al secondo** dopo 0,4 s, tutti con l'ombra di 1 px;
- la palette di base è quella del giorno; un'inquadratura può imporre un tubo d'epoca.

Dal vivo l'intro si salta con un tasto; con `--regia <toml> <video> <tempi> [k]` la stessa regia si registra a
30 fotogrammi al secondo in ffmpeg, e `tools/video/monta.py` monta il video a 1920 × 1080 (la tela due volte, senza bande dalla 1.8.0) con riquadri e musica.

## G.4 Parametri

I parametri dei sottomodelli più lunghi sono nelle tabelle di §G.3 (blocchi della palette §G.3.2, caratteri §G.3.5, suolo
§G.3.7, popolamento §G.3.9, particelle §G.3.10, vetro §G.3.12, tubi §G.3.13, anelli §G.3.15, musica §G.3.17, voci
§G.3.18). Qui il resto.

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Tela | 960 × 540, 8 bit (640 × 480 fino alla 1.7.0) | px | `tela.hpp`, `TELA_960`; `docs/14` | scelta di progetto (22/12/2026) |
| Livelli di luce; luce piena | 32; 24 | — | `palette.hpp:64`; dossier 10 §2.2 (*Doom*: 32 livelli [M]) | STIMA |
| Schiarimento massimo | 31/24 ≈ 1,29 | — | `palette.py:214` | CALCOLO |
| Livelli di nebbia | 16 | — | `palette.hpp:64` | STIMA |
| Colore della foschia: giorno, crepuscolo, notte | (188,198,210), (150,108,104), (20,24,38) | RGB | `palette.py:116` | STIMA |
| Cielo, zenit → orizzonte, giorno | (52,92,156) → (196,208,222) | RGB | `palette.py:110` | STIMA |
| Retino | Bayer 4 × 4 ancorato allo schermo | — | `resa_terreno.cpp:20`; dossier 10 §2.3 [A] | [A] |
| Passaggio notte–crepuscolo; crepuscolo–giorno | −9° … −5°; 5° … 7° di Sole | ° | `volo_prova.cpp:654-655` | STIMA |
| Focale, una per ogni vista di cabina | 614,4 (512,107 fino alla 1.7.0) | px | `tela.hpp`, `FOCALE_MONDO`; `docs/14` §3 | scelta di progetto |
| Campo di traverso delle viste di cabina, larghe 960 (fino alla 1.10.0 quelle in cornice, larghe 640: 55) | 76 | ° | 2·atan(w / 2f) | CALCOLO |
| Vista esterna, campo di traverso | 75,2 | ° | `volo_prova.cpp`, `disegna_esterna` | CALCOLO: la stessa altezza di prima |
| Schermo da cui si propone SFUMATA; parte coperta | 2560; < 60 % | px; — | `schermo.hpp` | scelta dell'utente |
| Titolo della finestra, prima di saperlo | 32 | px | `finestra.cpp`, `TITOLO_STIMA` | STIMA |
| Piano vicino: terreno, modelli | 1; 0,5 | m | `resa_terreno.cpp:19, 1218` | STIMA |
| Blocco del terreno; passo massimo | 32 celle; 16 celle | — | `resa_terreno.cpp:17-18` | STIMA |
| Pixel per cella (dettaglio terreno) | 10 (opzioni 5, 7, 10, 14, 20) | px | `resa_terreno.hpp:146`; `opzioni.cpp:258` | STIMA |
| Gonna | lato · s · 0,6 + 10 | m | `resa_terreno.cpp:1078` | STIMA |
| Distanza massima del terreno | min(1,05 V; 90 km) | m | `resa_terreno.cpp:1009` | STIMA |
| Luce di giorno: ambiente, diffusa | 9; 19 | livelli | `volo_prova.cpp:106-107`; tavola 5 | STIMA |
| Visibilità di giorno (cielo sereno) | 45 | km | `volo_prova.cpp:108`; tavola 5 | STIMA |
| Visibilità di notte: buio, chiaro | 6; 16 | km | `luce.toml [livelli]` | STIMA |
| Luce sotto uno strato; sotto un cirro | ×0,3; ×0,8 | — | `resa_terreno.cpp:1026` | STIMA |
| Ombre del rilievo: elevazione della sorgente | 0°–35°, ricalcolo ogni ≈ 0,26° | ° | `volo_prova.cpp:662`; `resa_terreno.cpp:962` | STIMA |
| Lampo speculare dei modelli | n·h > 0,985; +5 (giorno), +1 (notte) | livelli | `resa_terreno.cpp:1202` | STIMA |
| Relitto | luce × 0,35; altezza 45% | — | `resa_terreno.cpp:1204`; `modello.hpp:54` | STIMA |
| Facce per modello | ≈ 600 al massimo | — | `data/modelli/FORMATO.md`; dossier 14 | STIMA |
| Stelle senza Luna; con la Luna | 1400; 500 | — | `resa_terreno.cpp:759` | STIMA |
| Raggio di Sole e Luna | 0,27°; 0,26° (minimo 3 px) | ° | `resa_terreno.cpp:777, 789` | [A] astronomia |
| Trasmissione del tettuccio | 0,75 | — | `luce.toml [canopy]` | STIMA [B] |
| Soglia dei colori «diversi» (bordi lisci) | 18 | somma RGB | `immagine.cpp:22` | STIMA |
| Ingrandimento dell'immagine | 2–4 | × | `Finestra::presenta` | STIMA |
| Passo della simulazione | 1/60 esatto, contato in 16 667 µs interi | s | `orologio.hpp:16`, `:36` | scelta di progetto |
| Tempo reale massimo per fotogramma; passi massimi | 0,25 s; 600 | — | `orologio.hpp:16, 22` | STIMA |
| Effetti: frequenza, canali | 44 100; 2 | Hz; — | `miscelatore.hpp:28` | qualità SB16 (dossier 10 §6.1 [A]) |
| Radio e Morse: frequenza, canali | 22 050; 1 | Hz; — | `sintesi_radio.hpp:28` | STIMA |
| Voci contemporanee | 24 | — | `miscelatore.cpp:10` | STIMA |
| Polo dell'ovattato | 0,07 (≈ 509 Hz) | — | `miscelatore.cpp:113` | STIMA; CALCOLO |
| Limitatore: soglia, rilascio | 0,95; 10⁻⁴/campione | — | `miscelatore.cpp:125` | STIMA |
| Dissolvenza della musica | 2,5 | s | `miscelatore.cpp:73` | STIMA |
| Velocità del suono per il ritardo | 340 | m/s | `volo_comandi.cpp:216` | [A] |
| Banda della radio | 300–3000 (filtri a ≈300 e ≈2800) | Hz | `sintesi_radio.hpp:60-62`; dossier 10 §6.3 | [B] proposta |
| Fischio di battimento | 1100 | Hz | `sintesi_radio.hpp:71` | STIMA |
| Voci: frequenza dei file; altezza | 11 025 Hz; 0,94–1,06 | — | `voci_radio.hpp:17, 105` | STIMA |
| Morse: punto, pausa, tono | 0,17 s; 3 s; 1020 Hz | — | `morse.hpp:11`; `opzioni.hpp:29` | STIMA (tono [M], ARK) |
| Musica: frequenza, bit | 32 kHz; 16 (15 per l'MT-32) | — | `rendi.py:16, 253` | MT-32: 15 bit [M] |
| Regia: dissolvenza, macchina, bande | 0,6 s; 22 car/s; 56 px | — | `regia.cpp:272-295` | STIMA |

**Prestazioni misurate** (una macchina: Xeon E5-2696 v2, 24 thread, spesso carica; README del motore e volume 1):

| Misura | Valore | Quando |
|---|---|---|
| Volo dal muso 640 × 236 con HUD più torretta 256 × 192 | 12–18 ms, 25 000–50 000 triangoli | nodo 4 |
| Cockpit frontale, vista alta, sensore, esterna, a 500 m (carico ≈ 8) | 23, 16, 15, 14 ms | nodo 6 |
| Solo il cockpit | 0,2 ms | 0.72.3 |
| Erfurt, Francoforte, vista esterna (carico 25), prima → dopo la squadra | 50,6 → 39,2; 56,3 → 46,4; 33,3 → 28,5 ms | 0.72.3 |
| Nubi in strato, a confronto col sereno | 9–14 ms, come il sereno | 0.36.0 |
| Un'immagine coi cumuli pieni, contro quelli semplici | 35–50 ms contro 15–30 | 7/11/2026 |
| Bordi lisci; un tubo a finestra 2× | ≈ 5 ms; 7–9 ms | 0.65.0 |

## G.5 Cosa si sente in gioco

- **La grana sta ferma.** Il retino è legato allo schermo: virando, il terreno scorre sotto una trama fissa. È voluto.
  Con i bordi lisci il retino resta com'è; spariscono solo i gradini delle linee.
- **La foschia misura la distanza.** Di giorno ogni gradino di nebbia è 3 km: una collina che «sbianca» è lontana. Di
  notte la visibilità scende a 6–16 km e il terreno oltre è nero.
- **Il cielo dice l'assetto.** Le fasce valgono 2° di elevazione ciascuna: col muso giù di 10° il cielo si vede
  all'orizzonte del vetro in cinque fasce sole.
- **Le facce del Prizrak lampeggiano** quando una faccia si allinea fra Sole e occhio (+5 livelli): in vista esterna,
  girando, le sfaccettature si accendono a turno.
- **Il dettaglio si paga sopra le città.** Il mondo popolato è la voce più cara: se le immagini al secondo calano,
  scendete prima con DETTAGLIO MONDO (0,5 dimezza i tetti e accorcia le distanze), poi col terreno (14 o 20 px),
  poi le nubi semplici, poi spegnete il tubo.
- **Le case diventano puntini** oltre poche centinaia di metri; una ciminiera o un traliccio alto restano modelli più
  a lungo, perché servono a navigare.
- **I suoni hanno un posto e un tempo.** Un'esplosione a 3,4 km si sente 10 s dopo il lampo, ovattata, dal lato giusto
  (pan al massimo 0,8). In cabina tutto ciò che viene da fuori è a metà volume.
- **La musica non insegue le spie.** Dopo un aggancio l'azione dura almeno 30 s anche se la spia si spegne.
- **La radio sporca mangia le parole**: col rumore sopra metà, nelle pause della frase resta solo il fruscio; il
  borbottio vuol dire che il frasario non conosce la frase, non che il canale è disturbato.
- **Il Morse si conta**: un identificativo di tre lettere dura 3–4 s più 3 s di pausa.

## G.6 Limiti noti

**Semplificazioni del modello.**

- Nessuna texture bitmap: la «texture leggera» della tavola 5 è una grana procedurale per pixel (`colore_suolo`). Le
  texture prospettiche 32 × 32 o 64 × 64 del dossier 10 §2.6 non ci sono.
- I modelli sono tutti a facce piatte, anche le superfici curve vicine, e la loro foschia non ha retino (un gradino per
  faccia).
- Il terreno si disegna blocco per blocco nell'ordine della griglia, non dal vicino al lontano: lo z-buffer scarta i
  pixel coperti, ma il lavoro dei blocchi dietro una collina si fa lo stesso.
- La luce per vertice del terreno si ricalcola a ogni fotogramma; solo le ombre del rilievo sono in memoria.
- L'alone dell'HUD si rifà a ogni cambio di palette (0.73.1): nel crepuscolo, dove la palette si mescola a ogni
  aggiornamento del cielo, sono 2 × 256 × 256 confronti in più per ogni mescolanza nuova. Non guardato a schermo.
- I suoni sono preparati e misurati ma non tarati a orecchio in volo (volume 1 §3.15); i guadagni degli anelli sono
  «a orecchio» nel codice.
- Musica e voci non sono state giudicate da chi ascolta: gli strumenti controllano scala, battute, picchi e giunte.
- Non ci sono: voce d'allarme del pilota (la «Rita» del dossier 02: dalla 0.76 la voce di bordo è un tocco di cicalino e la
  frase scritta sull'HUD, perché i file `voce_<frase>.wav` non ci sono, `volo_comandi.cpp:314`), color cycling del fuoco, lampo come cambio di
  palette, danni al cockpit come rimappatura, opzione «Sound Blaster 1989» a 8 bit, effetto Doppler sui suoni.

**Differenze fra dossier e codice** (vale il codice).

- Dossier 10 §7.1: scena a 8 rampe da 16 gradini. Codice: disposizione «12», sei rampe del terreno da 12, cemento da 8 e
  sei vernici da 8, adottata il 30/10/2026 (`palette.py:59`, `palette.hpp:18-25`).
- Dossier 10 §2.2: tabelle di nebbia ricalcolate al minuto verso un colore che segue ora e meteo. Codice: tre tabelle
  fisse (giorno, crepuscolo, notte) con un colore fisso per variante (`palette.py:116`), scelte dall'elevazione del Sole
  (`volo_prova.cpp:534-539`).
- Dossier 10 §2.8: le 16 voci del cielo ridefinite ogni minuto. Codice: tre palette fisse, mescolate linearmente in due
  finestre di elevazione (`volo_prova.cpp:654-655`), ricalcolate ogni 10 s.
- Dossier 10 §2.5: Gouraud per fusoliere e cupole vicine. Codice: una tinta per faccia per ogni modello
  (`resa_terreno.cpp:1196-1208`).
- Dossier 10 §2.7: piastrelle di 33 × 33 vertici da DEM a 30 m, 4–5 livelli scelti per errore sullo schermo, luce cotta
  ogni pochi minuti, oltre i 40–60 km una sagoma dei monti. Codice: blocchi di 32 celle da 90 m, passo per distanza
  (pixel per cella), luce a ogni fotogramma, oltre la griglia un piano di campi (`resa_terreno.cpp:1003-1097, 821-857`).
- Dossier 10 §2.9: lampo di un'esplosione come palette spinta al bianco, fuoco col color cycling. Codice: lampo come luce
  dinamica sui vertici, solo di notte e al crepuscolo (`volo_prova.cpp:935-941`); il fuoco scorre la rampa con l'età
  della particella (`resa_terreno.cpp:1568`).
- Dossier 10 §2.10: orientamenti come quaternioni con slerp. Codice: prua, beccheggio e rollio interpolati come angoli,
  per la via più corta (`volo_prova.cpp:6080-6083`). Vicino alla verticale l'interpolazione degli angoli può deviare.
- Dossier 10 §4.3: fosforo dell'HUD con alone di 1 px. Codice: alone che scurisce il mondo verso un verde cupo, non che
  lo schiarisce (`volo_hud.cpp:981`), «un solo stile» su cielo e terreno per leggibilità.
- Dossier 10 §7.2: fosforo 5 × 7 e 7 × 9; macchina da scrivere 8 × 14. Codice: solo `fosforo_5x7`; `macchina` alta 10 px
  con passo di riga 16 e avanzamento 8 (intestazione di `macchina.fnt`).
- Dossier 10 §6.3: musica FM con la libreria ymfm, solo nei menu, in volo niente musica. Codice: musica pre-renderizzata
  in WAV da una sintesi nostra in Python, in due schede (MT-32 e Sound Blaster), e in volo i brani furtivo e azione
  (`rendi.py`, `scena_missione.cpp:484-489`).
- Dossier 10 §6.3: effetti sintetizzati, poveri di strati. Codice: 30 originali Freesound CC0 e 7 sintetici
  (`data/suoni/CREDITI.md`); scelta del 7/11/2026.
- Dossier 10 §6.3: voci in italiano (Rita, controllo da terra). Codice: voci in inglese, tedesco e russo secondo il canale;
  l'italiano resta sulla striscia (`voci_radio.hpp:17`).
- Dossier 10 §2.11 (300–800 triangoli per un aereo) e `FORMATO.md` (circa 600 facce): `data/modelli/prizrak.toml` ha 836
  facce dalla 0.90.0 (802 dalla 0.58.0 alla 0.89; in più la sonda); `tools/modelli/README.md` gliene attribuisce ancora 362.
- `engine/README.md` (nodo 63): musica di 61 MB. I file di oggi sono 80 MB, 40 per scheda.
- `engine/README.md` (nodo 64 bis): dissolvenze nel primo e nell'ultimo mezzo secondo. Codice: 0,6 s (`regia.cpp:278`).
- Tavola 10: simulazione a 1/30 s e schermo a 50 Hz. Nel gioco il passo è 1/60 s; la tavola mostra il principio.
- Tavola 3: 8 px per grado. Nel motore, con f = 512, circa 8,9 px per grado al centro della vista.
- `palette_notte.pal` esiste in `data/stile/` ma il motore non la carica: di notte usa `palette_notte_cockpit.pal`, che ha
  lo stesso cielo.
- `sintesi_radio.hpp:40` dice 4–6 sillabe al secondo; con durate di 0,13–0,25 s sono 4–7,7.

## G.7 Casi di prova

Da `engine/test/`. Dove un sottomodello non ha prove, è detto in fondo.

**Palette, caratteri, tela** (`prove_grafica.cpp`)
- «palette e colormap della guida di stile»: in `palette_giorno.pal` l'indice 0 è il nero EGA; `luce[24][PRATO + 6]` =
  PRATO + 6 (la luce piena lascia l'indice), `luce[0][PRATO + 6]` = PRATO (al buio si scende al fondo della rampa,
  indice 92); caricare `luce.cmap` come palette fallisce (8192 byte invece di 768).
- «caratteri: misura come tools/stile/caratteri.py, glifi mancanti come «?»»: `fosforo_5x7` misura «ABC» = 18 px
  (3 × monospazio 6); `gost_b7` ha «Я» e «°»; la «Ж», assente, si disegna come «?».
- «utf8: decodifica di lettere accentate e cirillico»: «aèЯ°» dà quattro codepoint.
- «tela: ritaglio e linee»: con ritaglio (2, 2, 4, 4) un rettangolo pieno tocca solo (2…5, 2…5); la diagonale di
  Bresenham arriva a (9, 0).
- «banco di prova: si disegna senza finestra e resta deterministico»: due corse uguali danno la stessa impronta e lo
  stesso hash FNV-1a dei 307 200 pixel della tela; «volo: la scena intera è deterministica» controlla l'impronta del volo.
- «nubi: la torre del temporale sta dove il radar meteo vede la cella, e il velo di pioggia solo dove piove»: cella di
  55 dBZ a 14 km a ovest, strato fra 2800 e 3700 m con copertura 0,6; guardando a ovest cambiano più di 3000 pixel nel
  riquadro (220–420, 40–200), girati a est meno di un decimo; 4 mm/h di pioggia cambiano più di 2000 pixel sotto la base.

**Resa** (`prove_carta.cpp`, `prove_missione.cpp`)
- «resa: oltre il bordo dei dati il suolo continua, e dove il terreno c'è l'immagine non cambia»: a 1500 m appena dentro
  il bordo ovest, guardando fuori, nessun pixel del cielo sotto l'orizzonte (righe 330–450).
- «mondo: il teatro è popolato e le case sono uguali a ogni partita»: più di 500 000 celle, 100 000 punti e 100 000
  pezzi di strada; tre blocchi (Francoforte, Fulda, Lipsia) hanno le stesse cose, nelle stesse posizioni, da due
  caricamenti, comunque si chiedano; nessuna casa a più di 15 m dal suolo.
- «notte, nodo 35: la taratura viene dalla legge di Ward, sale con la luce e non ha salti» (capitolo E2 per i numeri).

**Cockpit e vetro** (`prove_cockpit.cpp`, `prove_pannelli.cpp`, `prove_mfd.cpp`)
- «cockpit: disegna non scrive dentro le zone dinamiche»: su una tela riempita di `RISERVATI + 2`, in ogni vista, di
  giorno e di notte, nessun pixel delle zone dinamiche cambia; fuori dal mondo ne cambiano più di 4000.
- «tela 112: …» (`prove_tela_112.cpp`, *1.8.0*): i quattro pannelli di mezzo e il pacchetto del tablet hanno l'impronta presa **dalla 1.7.0** con lo stesso codice, alle 11, alle 17 e
  alle 23, con ogni pagina degli MFD; ogni pezzo delle colonne nuove risponde al puntatore, ha il cartellino e sta nel suo pannello; un clic su ognuno fa la stessa cosa del comando che c'era già, e
  rivisto dal nastro dà lo stesso volo; le zone di ogni vista stanno nella tela e non si toccano; gli angoli del casco dei nastri di prima sono quelli della 1.7.0 bit per bit; la scala della finestra e la domanda su SFUMATA
  su tutti gli schermi della tabella; un `opzioni.txt` vecchio; lo scatto dei comandi premuti col mouse, e il silenzio di strumenti e manette; il filo dell'immagine, uguale e in ordine, e la chiusura con un fotogramma in mano.
- «cockpit: gli strumenti seguono i valori»: ogni strumento cambia solo nel suo rettangolo (dalla 1.11.0 lo dà la tabella del cockpit), per esempio velocità a
  400 km/h in (164, 472, 49, 49), Ekran «GENERATORE 1» sulla palpebra, carburante a 2100 kg: più di 200 pixel nei
  serbatoi.
- «cockpit: le istantanee di ogni vista, di giorno e di notte»: ogni BMP misura 14 + 40 + 1024 + 960 · 540 byte.
- «calotta: i montanti sono tubi verniciati, fuori dal vetro dell'HUD, e il vetro tinge il mondo senza
  coprirlo»: ogni pixel tinto è `luce[22]`, `luce[20]` o `luce[18]` del colore di sotto, mai un colore fisso; davanti,
  dov'è l'HUD, la frazione tinta è minore che di lato; il cielo scurisce salendo nella sua rampa.
- «nodo 115: …» (`prove_dopo_il_volo_115.cpp`, *1.13.0*): nessuna scritta fuori posto dopo un volo d'attacco, di guerra, di ricognizione, finito a terra e di un esercizio, nell'editor per ogni ordine, nella vista divina e al banco; clic uguali ai tasti; le marche sulla griglia della 1.12.0; al tavolo nessun nome d'oggetto che il pilota non abbia segnato; il foglio dell'editor uguale prima e dopo; il segno dell'evento sulla carta del sommario; la lente dentro il fotogramma; la scheda dei rulli vuoti;
- «nodo 114: …» (`prove_prima_del_volo_114.cpp`, *1.12.0*): per ogni ordine, ogni esercizio, ogni voce delle opzioni e ogni casella della partita veloce nessuna scritta esce dal suo foglio o sta sopra un'altra (`spia_scritte`, `caratteri.hpp`); bottoni uguali ai tasti; il profilo contro `Radar::linea_di_vista`; il calendario oltre novembre; il retino della carta;
- «cabina 113: …» (`prove_cabina_113.cpp`, *1.11.0*): ogni vista di volo riempie la tela; a pieno schermo l'altro MFD è quello del frontale a due volte, e i suoi dieci tasti rispondono; l'immagine della torretta ha la forma e il
  campo di prima; le scritte dei lati, delle fasce e del foglio del piano stanno nei loro riquadri, anche ai limiti e coi guasti; un volo che clicca ogni comando di `F7`, `F8`, `F9`, `F3`, `F6` e dell'altro MFD si rifà uguale dal nastro.
- «mfd: ogni pagina si disegna nell'MFD e, uguale ×5, a pieno schermo»: ogni pixel dell'MFD destro sta in 56–63
  (ambra), del sinistro in 48–55 (verde), con più di 100 pixel accesi; a pieno schermo il pixel (x, y) della pagina è
  uguale a (5x + k, 45 + 5y + k) per k = 0 e 4: zero errori.
- «ingrandimento: 2× a pixel raddoppiati, pieno schermo, Esc torna indietro»: la finestra dell'MFD destro è 320 × 336 in
  (240, 144) e ogni suo pixel è uguale all'originale raddoppiato.

**Immagine** (`prove_immagine.cpp`)
- «bordi lisci: la linea vera dietro i gradini, a ogni pendenza»: per pendenze 0,047, 0,213, 0,53, 1,07, 2,61 e 7,9, a
  k = 4, lo scarto del confine dalla linea vera coi bordi lisci è meno del 70% di quello coi pixel nudi.
- «bordi lisci: un rettangolo, due retini e una riga di un pixel restano come sono»: nell'immagine compaiono solo i
  grigi di partenza (0, 60, 100, 140, 180, 200, 220); l'angolo del rettangolo resta netto.
- «bordi lisci: il retino Bayer del gioco resta com'è a tutti i suoi 16 livelli, e dove due livelli si toccano»: per i
  livelli 1–15 nessun pixel mescolato.
- «bordi lisci: il retino non ferma i gradini veri, nemmeno quelli che vi corrono accanto» e «… una linea sottile
  inclinata non si spezza e non perde luce»: la luce totale della linea a pendenza 0,13 resta entro il 5%, e ogni
  colonna ha un massimo sopra 150.
- «i tubi: tutti reggono, un'immagine nera resta nera, e di serie non c'è nessun tubo»: per ogni tubo e k = 2, 3, 4 il
  nero resta nero (fino a 64 col rumore).
- «il vetro curvo: il centro non si muove, gli angoli cadono fuori»: con curvatura 1, (0,95; 0,95) diventa circa
  (1,15; 1,15): c = 0,11 · 1,805 = 0,199, fattore 1,199 · 1,012 = 1,213 (CALCOLO).

**Fluidità** (`prove_nucleo.cpp`)
- «orologio: passi interi senza perdite e limite ai passi per fotogramma»: 100 fotogrammi da 10 ms danno 59 o 60 passi
  (16 667 µs non divide 1 s); un fotogramma di 10 s ne dà 15, perché il tempo si limita a 0,25 s.

**Audio** (`prove_danno.cpp`, `prove_radio.cpp`, `prove_sistemi.cpp`)
- «suoni: il miscelatore somma i brevi una volta sola e tiene gli anelli senza scatti; senza dati tace»: un campione di
  0,5 al centro dà 0,5 a sinistra e a destra; un suono con pan 1 dà meno di 0,01 a sinistra e più di 0,5 a destra (0,5 ·
  √2 ≈ 0,71); cinque suoni a 1,0 non superano mai 1; l'anello del vento parte da meno di 0,01 e dopo 40 000 campioni
  arriva a 0,35 in cabina (± 10%).
- «suoni: tutti i file si leggono, tutti hanno la licenza scritta; gli eventi nascono da quel che succede»: almeno 30
  wav, tutti in `CREDITI.md`, CC0 presente; i 34 id che il gioco chiama ci sono, mono o stereo, con più di 1000 campioni;
  la leva del carrello fa «carrello», una struttura che cede fa «esplosione».
- «radio: il suono. Chiuso tace; aperto c'è il fruscio e la voce; il fischio si sente»: RMS 0 a squelch chiuso, fra
  0,01 e 0,7 aperto, di più col fischio, 0 a volume zero.
- «voci: il frasario copre quel che si dice in un giorno, in ogni lingua»: più del 95% delle frasi di un giorno di radio
  ha la voce (8691 frasi secondo il README).
- «voci: le cifre una a una, la virgola della frequenza si dice, la lingua viene dal canale»: «RHEIN CONTROL, CLIPPER 630,
  CONTATTI FRANKFURT RADAR 125,6» dà 14 pezzi (…, «6», «3», «0», …, «1», «2», «5», «VIRGOLA», «6») senza parole ignote;
  una frase sconosciuta dà il borbottio; la stessa persona ha la stessa voce, un'altra no.
- «Morse: i tratti, la pausa, e il tono solo sulla pagina radio col faro che si sente»: «S» = 1,1,1,1,1,3 unità,
  «K» = 3,1,1,1,3,3; per «S» il tono suona a 0,5 p, tace a 1,5 p, suona a 2,5 p … e ricomincia dopo 6 p + 3 s.

**Regia** (`prove_regia.cpp`)
- «regia: l'intro dura quanto la sua musica, e ha la sua musica»: brano «intro», durata 64,3 s ± 2%.
- «regia: ogni inquadratura dell'intro si gira» e «… del video promozionale si gira, e ha il suo riquadro»: ogni
  inquadratura, accorciata a 0,1 s, dà almeno 3 fotogrammi a 30 al secondo; ognuna delle 42 del video ha didascalia o
  titolo.

**Senza prove automatiche**: la mescolanza delle palette fra giorno, crepuscolo e notte (solo istantanee), la palette
del viso, le particelle, il popolamento per livelli di dettaglio, l'alone dell'HUD, la musica (lo strumento controlla
solo scala e battute) e l'ascolto dei suoni. Il miscelatore in volo e la regia sono stati giudicati sulle istantanee e
sul video.

## G.8 Fonti

- **Dossier 10**, *Grafica e interfaccia d'epoca*: §1 (simulatori 1988–1995, omaggio), §2.1–2.11 (rampe, colormap,
  retino, z-buffer, terreno, cielo, effetti, interpolazione, budget), §3.1–3.3 (GOST 2.304-81 e caratteri), §4
  (cockpit, HUD, MFD, notte), §6 (audio d'epoca), §7 (guida di stile).
- **`docs/01_tavole_di_prova.md`**: le undici tavole (1 palette, 2 caratteri, 3–4 cockpit, 5 terreno, 9 effetti, 10
  fluidità), il confronto delle palette «16» e «12».
- **`docs/03_telaio_cockpit.md`**: zone, viste, ingrandimento.
- **`engine/README.md`**: §«La resa del terreno», «Il cockpit (nodo 5)», «La notte» (nodi 34–36), «Il suono» (nodo 62),
  «Musica e voci della radio» (nodo 63), «La regia» (nodo 64 bis), «L'immagine» (nodo 65), «Le nubi» (0.70.0),
  «Il disegno più svelto» (0.72.3).
- **`data/suoni/CREDITI.md`**, **`data/voci/CREDITI.md`**, **`data/musica/CREDITI.md`**, `docs/ricerca/suoni_registro_licenze.tsv`.
- Capitoli collegati: A1 (passo fisso e determinismo), E2 (luce, nubi, legge di Ward), E3 (terreno e dati del mondo),
  E1 (relitti e danni al mondo), C6 (immagine dei sensori e canale termico), E5 (missioni e brani), E6 (replay).
