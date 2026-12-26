# 14 — Progetto: la tela a 960 × 540

Studio del 22/12/2026, sul motore **1.5.0** (`182613d`). Nessuna riga di `engine/` o `data/` è stata cambiata. I numeri di riga valgono per quel commit: la 1.5.1, unita nel frattempo, ne sposta alcuni in `scena_missione`, `scena_tavolo`, `volo_mfd`, `volo_fkp`.

**La decisione dell'utente** (22/12/2026, `docs/09` L8): C++20 + SDL3, 960 × 540 pixel, 16:9, 256 colori, pixel art estremamente dettagliata e curata. Qui si dice come arrivarci senza rompere i nastri.

Natura di ogni affermazione: **[L]** letta nel codice, **[C]** calcolata, **[M]** misurata per questo studio, **[S]** stima, **[P]** proposta. Dove non c'è sigla, in §3, §4 e §8 tutto è proposta.

## 0. In breve

1. **La griglia del cockpit torna esatta** [C]. 540 = 360 di mondo + 12 di palpebra + 168 di pannello; 960 = 6 colonne da 160. I quattro pannelli di oggi (160 × 168) restano **identici al pixel**, spostati di (+160, +60), e ai lati se ne aggiungono due. Anche il retino coincide, perché 160 e 60 sono multipli di 4.
2. **I clic vecchi restano fedeli** con una tabella congelata della geometria a 640 × 480, usata solo per i nastri di prima. I nastri nuovi registrano **l'azione e non il punto** (I13), e questo si fa **prima** di cambiare la tela.
3. **La misura della tela entra nella simulazione in due modi, non in uno**: coi clic, e con la linea di mira del casco (`centro_vista_casco`). Il secondo caso non era nel catalogo.
4. **Il campo visivo è scritto con formule che coincidono solo a 640 px di larghezza.** Serve una focale sola in pixel, **614,4 px (76°, deciso dall'utente il 22/12/2026)**: stesso campo verticale di oggi, 76° in orizzontale invece di 64°.
5. **Costo** [M]: il mondo del cockpit frontale costa circa **1,5 volte** quello di oggi, non 1,69 né 1,8.
6. **Sette nodi**, ognuno giocabile. Il primo (azioni sul nastro) non cambia un pixel.

Bozzetti, **non istantanee del gioco**, da [`tools/stile/bozzetti_960x540.py`](../tools/stile/bozzetti_960x540.py):

![Bozzetto del cockpit in volo a 960 × 540](immagini/tela_960/bozzetto_cockpit.png)

![Bozzetto del briefing a 960 × 540](immagini/tela_960/bozzetto_briefing.png)

Nel primo il paesaggio è vero: lo ha disegnato il motore 1.5.0 in una tela 960 × 360 (`VoloProva::fotografia`, campo 76°). Le quattro colonne centrali vengono dalla **tavola 3**, che ha la stessa griglia del gioco ma strumenti un po' diversi, con sopra la vernice del §4.5: mostrano la disposizione, non il confronto al pixel. HUD, abitacolo, colonne laterali e dati sono disegnati dallo script. Nel secondo rilievo, boschi e acque vengono dal Copernicus GLO-90; strade, confine e rotta sono schematici; il profilo è calcolato dal rilievo; la «foto» è un ritaglio dello stesso paesaggio, non il sito della batteria.

---

## 1. Censimento

### 1.1 Le costanti usate bene [L]

`LARGHEZZA_TELA` e `ALTEZZA_TELA` stanno in `engine/grafica/include/grafica/tela.hpp:11-12` e compaiono in 47 righe. La classe `Tela` accetta già qualunque misura: è così che si è potuto misurare a 960 senza toccare il motore.

| File | Righe | Uso |
|---|---|---|
| `piattaforma/src/finestra.cpp` | 19–135 | finestra, trama, scala, mouse: tutto |
| `grafica/src/immagine.cpp` | 20–21 | bordi lisci e tubi; bagliore a un quarto di tela |
| `app/volo_mfd.cpp` | 86, 91, 92, 676, 1818, 1825 | finestra a 2×, cornici |
| `app/volo_prova.cpp` | 5243, 5344, 5348, 6130, 6137, 6187, 6197 | vista esterna, scritte ai bordi |
| `app/main.cpp`, `regia.cpp`, `banco_prova.cpp` | 505; 274; 192 | video, bande della regia, banco |
| `app/replay.cpp` | 240–241 | **limiti dei clic: qui la costante è sbagliata** (§2.1) |

Cambiano da sole, salvo `replay.cpp`.

### 1.2 I numeri scritti a mano [L]

33 righe del codice contengono `640` e 22 contengono `480` (app, grafica, piattaforma; commenti di riga esclusi), ma non tutte parlano della tela. `opzioni.cpp:96`, per esempio, è un limite in pixel del mouse e **non va toccato**. Quelle da cambiare:

| Dove | Che cosa |
|---|---|
| `volo_mfd.cpp:52` | tasti e pagina a pieno schermo: `{0,0,640,40}`, `{0,440,640,40}`, `{0,40,640,400}` |
| `volo_rotta.cpp:18, 213, 262, 288` | pagina CART a pieno schermo; metri per pixel `/640` e `/128` |
| `volo_prova.cpp:3254` | campo della camera `CAMPO_MUSO * r.w / 640` (§1.3) |
| `volo_prova.cpp:5386, 6092-6093, 6203-6205` | torretta a pieno schermo; tela d'appoggio dei pannelli per il tablet; scritta dello schianto |
| `cockpit.cpp:169` | **i poligoni si fermano alla riga 480**: a 540 il fondo del cockpit resterebbe vuoto senza alcun errore |
| `cockpit.cpp:565, 762, 859, 1001-1002, 1043-1045, 1332, 2055` | calotta, vetro, posizioni; `:2112` mondo finto di riserva, centro 320, 130 |
| `vista_divina.cpp:24-25, 572` | carta 448, pannello 192, linea del tempo 640 × 96 |
| `scena_debriefing.cpp:18-19, 151, 278` | nove linguette larghe `640 / PAGINE_DEBRIEFING` |
| `scena_missione.cpp:89-94`, `.hpp:584` | tavolo di legno 640 × 480 |
| `scena_tavolo.cpp:81-84, 735-736, 872-927, 1140, 1204`, `scena_editor.cpp:32-46` | righe, bottoni, piani |
| `volo_radio.cpp:438` | blocco appunti `{372, 8, 262, 206}` |
| `scena_carico.cpp:225-258`, `scena_addestramento.cpp:146-252`, `regia.cpp:211, 289-290` | centratura a x = 320 |
| `main.cpp:654-661` | `--filtra` accetta solo 640 × 480 |
| `opzioni.cpp:266` | testo «QUANTE VOLTE 640 PER 480» |

**I rettangoli delle schermate** stanno quasi tutti in `scena_missione.hpp`: `:72` fascicolo, `:154` situazione e ordine, `:192-193` tavolo luminoso, `:223-227` carico e carta del briefing, `:267-330`, `:511` editor, `:554` pausa, `:559` opzioni. Quelli del cockpit stanno nei dati, `data/cockpit/prizrak.toml:249-361`: nove viste con le loro zone.

**Le coordinate dentro le funzioni di disegno** sono la parte lunga. Una ricerca grezza conta le righe con posizioni a mano: `scena_debriefing` 100, `scena_tavolo` 52, `scena_missione` 34, `volo_mfd` 25, `scena_editor` 17, `scena_addestramento` 14, `vista_divina` 14, `cockpit` 13, altri sotto 10. È un ordine di grandezza, non un elenco: il conteggio euristico perde i casi con aritmetica.

### 1.3 Campo visivo e proiezione [L] [C]

La focale di oggi è 320 / tan 32° = **512,1 px**. È scritta con due idee diverse che a 640 danno lo stesso numero:

| Formula | Dove | A 640 | A 960 |
|---|---|---|---|
| campo proporzionale alla larghezza, `64 × w / 640` | `volo_prova.cpp:3254`, `cockpit.cpp:565` | 512 px | 96°, focale 432 px |
| larghezza sul campo fisso, `w / 2 / tan 32°` | `cockpit.cpp:1591` (`sguardo`) | 512 px | 64°, focale 768 px |

Cambiando solo la costante, il mondo e la linea del casco andrebbero **in disaccordo**. Ci vuole una costante sola, in pixel, da cui tutto deriva. Le scelte, col mondo 960 × 360:

| Focale | Orizzontale | Verticale | HUD (oggi 240 × 226) | Giudizio |
|---|---|---|---|---|
| 512 | 86,3° | 38,7° | 240 × 226 | HUD identico, ma bordi molto stirati e niente dettaglio in più sul bersaglio |
| **614,4** | **76,0°** | **32,7°, come oggi** | **288 × 271** | il 20 % di pixel in più su ogni bersaglio; HUD con più aria e gli stessi caratteri |
| 768 | 64° | 26,4° | 360 × 339 | l'HUD occupa tutto il mondo; è anche la più cara (§6) |

**Deciso dall'utente il 22/12/2026: 614,4 px, cioè 76°.** Il vetro 288 × 271 copre ±12° in azimut (131 px su 144) e −11,5° in basso (125 px su 135), cioè i limiti del cursore in `aggancio.hpp:79-82`. L'HUD non si ingrandisce come un'immagine: le sue linee nascono da angoli, i caratteri restano 5 × 7.

### 1.4 HUD, MFD, caratteri [L]

- L'HUD riceve il rettangolo del vetro e ne ricava le zone (`zone_hud`, `volo_prova.hpp:544`): segue la nuova misura, ma i testi vanno rimpaginati.
- Le pagine MFD hanno una griglia nativa di 128 × 90 dentro un pannello di 160 × 168.
- I caratteri sono bitmap a misura fissa e non dipendono dalla tela.
- Il registratore ФКП disegna in una tela sua di **200 × 150** (`volo_fkp.cpp:36`): **non deve cambiare**, perché dettaglio e grado della foto dipendono da quelle righe.

### 1.5 Memoria per pixel [C]

| Memoria | 640 × 480 | 960 × 540 |
|---|---|---|
| tela (1 byte) | 307 200 | 518 400 |
| profondità (`zbuf_`, 4 byte) | 1 228 800 | 2 073 600 |
| strato dell'HUD | 307 200 | 518 400 |
| legno del tavolo | 307 200 | 518 400 |
| immagine a colori verso SDL | 1 228 800 | 2 073 600 |

Circa 2,3 MB in più in tutto: irrilevante. Va invece aggiornata a mano ogni memoria con la misura scritta dentro (`legno_`).

### 1.6 Le prove che contano sulla misura [L]

`640` o `480` compaiono in 54 righe di 23 file di `engine/test`; non tutte sono misure della tela. Dove guardare per primo:

- **tela e immagine**: `prove_grafica` (76, 129, 372–398), `prove_immagine` (16);
- **cockpit, pannelli, tasti**: `prove_cockpit` (95, 125, 174–177, 255), `prove_mfd` (219, 270, 347, 587), `prove_pannelli` (99, 150, 346), `prove_pannelli_scritte` (342–413), `prove_tablet`, `prove_hud` (662), `prove_hud_zone`;
- **clic a coordinate**: `prove_missione` (207, 2431), `prove_prove` (325, 337), `prove_zona_093`, `prove_avversario_097` e `_098`, `prove_fascicolo_096` e `_107`, `prove_radar_d42`, `prove_radio_0843`, `prove_replay`, `prove_tavolo_108`, `prove_ricognizione_109`;
- **un pilota di prova**: `pilota_ricognizione.hpp:84` clicca a coordinate scritte a mano (`160 + 20 + …`, `312 + 16`), mentre `pilota_rifornimento.hpp:239` le ricava dalle zone. Il primo va portato al modo del secondo.

---

## 2. I nastri vecchi

### 2.1 Come entra lo schermo nella simulazione [L]

**a) I clic.** `replay.cpp:236-241` legge tipo, x e y, e li limita a `[−1, LARGHEZZA_TELA]` e `[−1, ALTEZZA_TELA]`. Alzare le costanti non altera un nastro sano, ma un valore 640, che oggi è «fuori», a 960 sarebbe «dentro». I limiti devono dipendere **dal formato del nastro**, non dalla tela.

Il punto poi diventa un'azione in `VoloProva::comandi_interfaccia` (`volo_mfd.cpp:335-455`), che consulta la disposizione: blocco appunti, manetta trascinata, finestra a 2×, tasti MFD, comandi dei pannelli, carta F3, pagina PIAN. Da lì passano comandi veri e **punti di rotta**, e la rotta è nell'impronta. Sul nastro c'è anche il trascinamento della carta in pixel (`carta_dx`, `carta_dy`).

**b) Il casco.** `centro_vista_casco()` (`volo_sensori.cpp:40-43`) chiede a `Cockpit::sguardo` l'angolo fra il centro del mondo e quello dell'HUD, **ricavato dai pixel delle zone**. Lo usano `volo_sensori.cpp:172, 308` e `volo_prova.cpp:2850` per l'anello del casco nel modo ШЛЕМ. Oggi in vista frontale vale 0,11° in basso; con la griglia nuova sarebbe 0,05° [C]. In vista alta oggi è circa 4,1°. È poco, ma basta a cambiare un aggancio al limite, e quindi la fedeltà del nastro.

**c) Che cosa non dipende dalla tela.** Il cursore dell'HUD è in gradi. Il brandeggio della torretta sta sul nastro già quantizzato in frazioni di campo. Le immagini del ФКП nascono a misura fissa. Le marche del tavolo luminoso sono in coordinate del fotogramma, e il file `.tav` non conosce lo schermo. Abbaglio, visiera e bruciature sono solo disegno.

«Porta aperta» si vola col pilota di prova, che non usa clic: la sua impronta non passa da a). Resta l'obbligo di verificarla a ogni nodo.

### 2.2 Le strade

| Strada | Pro | Contro |
|---|---|---|
| **A. Tabella congelata a 640** per interpretare i clic vecchi | fedele; piccola; il precedente c'è già (`Cockpit::elementi_0830()`, regola `pannelli_0831`) | la tabella resta per sempre; rivedendo un nastro vecchio il puntatore va tradotto o nascosto |
| **B. Rivedere i nastri vecchi con tutta la vecchia interfaccia** | si rivede com'era | due interfacce complete da mantenere, per ogni schermata |
| **C. Convertire i nastri** | niente codice vecchio | serve comunque l'interprete a 640; cambia i file dell'utente; un errore si scopre tardi |
| **D. Registrare l'azione, non il punto** | il problema non torna mai più; i pannelli si potranno spostare liberamente | formato nuovo; non serve ai nastri già scritti |

### 2.3 La scelta: A per i vecchi, D per i nuovi [P]

1. **`GeometriaNastro640`**: una struttura immutabile con le zone delle nove viste, i rettangoli a pieno schermo, la carta F3 (area, scala, arrotondamenti), la pagina PIAN, la finestra a 2×, il blocco appunti, la corsa della manetta, i comandi dei pannelli e gli angoli `sguardo`. I valori vanno **copiati nel codice**, non letti da `prizrak.toml`, che cambierà.
2. **L'interprete** diventa una funzione a sé: punto, geometria e stato dell'interfaccia in ingresso; azione in uscita. Coi nastri vecchi la geometria è quella congelata, dal vivo è quella dello schermo.
3. **La simulazione vede solo azioni**: `comando(id, valore)`, `tasto(mfd, n)`, `ingrandisci(zona, livello)`, `piano(gesto, x_m, y_m, raggio_m)`, `carta(centro_m, scala)`, `manetta(valore)`, `blocco(gesto)`. Le posizioni sono metri in doppia precisione, non pixel.
4. **Formato `PRZRPLYA`**: come il 9, con l'azione al posto di clic e trascinamento. I formati da 3 a 9 si leggono come oggi, coi limiti fissi 640 e 480.
5. **Regola `tela_960`** in `RegoleVolo`: accesa, `sguardo` usa la geometria nuova; spenta, gli angoli congelati. Si spegne in `scena_replay.cpp` per i nastri di prima, come le altre: `if (letti >= 2 && (a < 1 || (a == 1 && b < N)))`, con N la minore del nodo che cambia la tela. **L'interpretazione dei clic non dipende dalla regola, ma dal formato del nastro.**
6. **Il replay «ripreso»**: quando il giocatore prende i comandi di un nastro vecchio, il volo tiene le sue regole. I clic nuovi sono già azioni, quindi funzionano con la disposizione nuova. Al momento della ripresa vanno chiuse la finestra a 2× e la carta trascinata, che hanno stato in pixel.
7. **Rivedere un nastro vecchio**: si vede l'interfaccia nuova; i comandi si muovono come allora, perché passano dalle azioni. Il puntatore dei clic vecchi si mostra sul comando toccato, non sul punto.

**Criterio unico**: tutti i nastri di riferimento fedeli, impronta di «Porta aperta» **`6A78DFAAD2A08B30`** a ogni nodo.

---

## 3. Schermata per schermata

Regola generale: **nessun ingrandimento a 1,5×**. Le strade sono tre: *spostare* (stessi pixel), *allargare* (più mondo, più carta, più righe) e *ridisegnare*. Gli ingrandimenti interi (2×, 3×, 5×) restano ammessi per immagini di sensori e pagine MFD.

Con 1920 × 1080 a schermo intero la tela è a 2× sia oggi sia domani. I caratteri hanno quindi **la stessa grandezza fisica**, e lo spazio guadagnato è tutto contenuto.

| Schermata | Lo spazio serve? | Lavoro |
|---|---|---|
| Volo frontale (F1) | sì: mondo più largo, HUD più arioso, due pannelli in più | spostare i quattro pannelli; ridisegnare abitacolo e HUD; due colonne nuove |
| Alta (F2), fianchi, esterna | sì: è la vista del paesaggio | allargare; ridisegnare la striscia |
| Pannelli F7, F8, F9 | sì: scritte oggi strette | spostare in griglia a sei colonne; ridisegnare gli spazi |
| MFD | **molto**: è la scritta più fitta del gioco | pannello uguale; pieno schermo nuovo |
| Briefing e carta | **molto** | ridisegnare |
| Fascicolo | sì | allargare la foto a 1:1 |
| Tavolo luminoso | **molto**: la foto passa da 2× a 3× | ridisegnare il lato |
| Debriefing | **molto**: oggi è la pagina più piena | ridisegnare |
| Vista divina | sì | allargare |
| Editor | sì, la carta | allargare |
| Opzioni | poco | spostare; usare la metà destra |
| Menu, ordini, carico, addestramento | poco | spostare, poi curare |

### 3.1 Volo e cockpit

```
┌────────────────────────────── 960 ──────────────────────────────┐
│                  mondo 960 × 360, focale 614,4                  │ 360
│                     HUD {336, 44, 288, 271}                     │
├──────────────── palpebra: Ekran, spie, contatori ───────────────┤ 12
│  motori  │   volo   │  MFD S   │  MFD D   │ SPO-15 e │  armi e  │ 168
│ (nuova)  │          │          │          │  firma   │ SAU (n.) │
└──────────┴──────────┴──────────┴──────────┴──────────┴──────────┘
   160        160        160        160        160        160
```

- I due MFD finiscono ai due lati del centro, sotto l'HUD, come oggi.
- **Le due colonne nuove** non inventano apparati: motori e carburante, armamento e carrello esistono già nel piano basso di F7 (`motori`, `armi`). Lì sono 320 × 150 e 160 × 150: il primo va riscritto in 160 px.
- **I montanti** oggi tagliano gli angoli alti dell'HUD, dove stanno modo e arma. Con 960 px si portano fuori dal vetro, come nel bozzetto.
- **HUD**: prua in alto, nastri ai lati, blocchi di dati negli angoli, mai sopra la scala di beccheggio. Bordo scuro a retino solo dove dietro c'è la terra.
- **Viste F2 e fianchi**: mondo 960 × 480 e striscia di 60. **Esterna**: tutta la tela.
- **F7**: mondo 62, palpebra 12, piano alto 168, piano basso 150, resto alla cloche e a due pannelli ai lati (fatto: 64, 12, 168, 152 e 144). **F8 e F9**: mondo 960 × 150 (fatto: 148), consolle sotto; ci stanno i nomi per intero al posto delle abbreviazioni.
- **F3**: carta 752 × 500, margine di 208, striscia di 40. **Stessi metri per pixel**: si vede più teatro, non una carta più grossa. **Sbagliato, visto il 24/12/2026**: la carta di oggi mostra già tutto il teatro, e a riquadro pieno 752 × 500 ne taglierebbe un terzo in altezza. Il livello 0 resta il teatro intero. **Fatto dal nodo 113 (1.11.0)**: a livello 0 la carta è 492 × 500 (734 m per pixel, prima 833) e nei 260 px accanto c'è il foglio del piano di volo; dal livello 1 la carta è 752 × 500.
- **F6**: immagine 960 × 432 fra i tasti e la striscia. **Sbagliato anche questo**: il campo orizzontale è della telecamera e il verticale viene dalla forma, quindi un'immagine larga 960 e alta 432 avrebbe mostrato il 23 % in meno in altezza. Il nodo 113 ha fatto **744 × 432**, la forma di prima, coi dati del sensore ai due lati.

### 3.2 MFD

- **Il pannello resta 160 × 168.** Stessi pixel, stessi tasti, stesso protocollo del tablet.
- **Finestra a 2×** (320 × 336): resta, è un multiplo intero.
- **Pieno schermo**: 540 meno due file di tasti da 40 lascia 460 righe: la griglia 128 × 90 ci sta a **5× (640 × 450)**. Avanzano 320 px di lato, giusti per l'altro MFD a 2×. Fino alla 1.10.0 il pieno schermo ne mostrava uno solo; dalla 1.11.0 è così, e sotto l'altro MFD ci sono il volo e i motori.
- **Il passo curato**, più avanti: pagine a pieno schermo disegnate a **griglia doppia, 256 × 180**, con caratteri veri invece di punti da 5 px. Cominciando da CART, PIAN, radar, RIC. Va fatto pagina per pagina.

### 3.3 Briefing e carta

- Ordine a sinistra, 312 px: stesso carattere, stesse righe.
- **Carta 576 × 328 invece di 296 × 262**: quasi due volte e mezzo la superficie a parità di scala. È il guadagno più grande di tutto il passaggio. **Sbagliato per il livello 0**, come per F3: il teatro è 360 × 367 km, e un riquadro solo di 576 × 328 largo quanto lui ne mostrerebbe 205 in altezza, meno dei 319 di prima. **Fatto dal nodo 114 (1.12.0)**: a livello 0 la carta è 296 × 304 col teatro intero, 1216 m per pixel, e accanto c'è il foglio del piano; dal livello 1 è 576 × 328, coi metri per pixel di sempre.
- Sotto: foto, **profilo della rotta**, legenda e bottoni. Il profilo è nuovo e risponde alla domanda del briefing, «dove mi vedono»: terreno, quota prevista, quota sotto cui il radar noto non vede. **La quota prevista nel piano non esiste** (un punto di rotta ha posto, nome e ora): il nodo 114 disegna una riga a 200 m sul terreno, dichiarata, che è l'altezza a cui il SAU sta da solo in SUO. Rossa dove lì si è in vista.
- Da correggere nello stesso lavoro, visti nelle istantanee di oggi: «FASCICOLO DEL BERSAGLIO» tagliato nella barra; righe in alto che toccano il timbro; comandi accanto alla foto tagliati a destra.

### 3.4 Fascicolo del bersaglio

Foglio 944 × 524. La foto del satellite nella 1.5.1 nasce a 384 × 384 (768 × 768 per un aeroporto): qui sta a **1:1**, senza ridurla. Accanto, criteri e fonti insieme, oggi su pagine diverse. **Fatto dal nodo 114**: la finestra è 432 × 432; una foto più larga ci scorre dentro col tasto destro.

### 3.5 Tavolo luminoso

La foto ФКП è 200 × 150: oggi 400 × 300, domani **600 × 450, 3× esatto**. Restano 72 px in alto per la striscia e 324 a destra per lente, misure, marche e velina. Oggi si lavora con la lente quasi sempre aperta. Le marche non cambiano, perché sono in coordinate del fotogramma. **Fatto dal nodo 115 (1.13.0)**, con due aggiunte. Panoramica e IR a righe sono 256 × 56: a 3× farebbero 768 punti, più del foglio, e stanno a 2×. E il clic va riportato alla griglia di prima, se no a 3× si potrebbero mettere marche che a 2× non esistevano.

### 3.6 Debriefing

Nove linguette da 106 px invece di 71: i nomi ci stanno. Carta a sinistra 560 px, foglio a destra 380, cronologia sotto per tutta la larghezza. È la schermata con più coordinate a mano (100 righe): va riscritta per riquadri, non corretta numero per numero. **Fatto dal nodo 115**: carta 560 × 256 nel sommario; le altre pagine usano tutta la larghezza.

### 3.7 Opzioni, menu, carico, addestramento, editor

- **Opzioni**: il foglio ha già la metà destra vuota. Nella metà nuova la spiegazione della voce e, per GRAFICA e IMMAGINE, **un'anteprima viva** di 320 × 180. Correggere il testo della scala (§5). **Fatto dal nodo 114**: l'anteprima è un ritaglio 1:1 della vista frontale vera, non una riduzione, perché rimpicciolita non mostrerebbe i gradini, le righe e la grana di cui la voce parla.
- **Ordini**: elenco a sinistra; a destra l'anteprima dell'ordine scelto (cartina, compito, luce, armi).
- **Carico**: la sagoma del velivolo dall'alto fra le due baie.
- **Addestramento**: centratura nuova, poco altro. (Il nodo 114 l'ha ricomposto: le soglie dei voti in tabella e la cartina dell'esercizio.)
- **Editor**: carta 620 × 470 e colonna degli oggetti da 300. **Sbagliato per il livello 0**, come per F3 e per il briefing: un riquadro solo di 620 × 470 mostrerebbe 360 × 273 km, meno dei 342 × 367 di prima. **Fatto dal nodo 115 (1.13.0)**: al livello 0 la carta è 456 × 464 col teatro intero, 791 m per punto, e accanto c'è il foglio del piano; dal livello 1 è 620 × 464. La colonna è di 284.

---

## 4. Regole di stile

Aggiornano il dossier 10 §7. Dove non dicono niente, vale quello.

### 4.1 Palette

- Restano le **256 voci e i blocchi di oggi**, disposizione «12». I bozzetti usano 126 e 62 colori diversi: non mancano colori, manca lavoro.
- Ogni materiale usa **almeno quattro gradini della sua rampa**: ombra, fondo, luce, spigolo. Una superficie di un solo indice è un difetto.
- Mai un indice fuori rampa per «schiarire». Mai fusione in RGB: solo colormap.
- Le schermate di carta ridefiniscono 80–239, come oggi.

### 4.2 Retino

- Un retino solo, **Bayer 4 × 4 ancorato allo schermo**. Le zone nuove stanno a coordinate multiple di 4, così un pannello spostato resta identico.
- Il retino serve a passare fra **gradini vicini** della stessa rampa. Fra colori lontani diventa rumore.
- Vietato sotto le scritte: il fondo di un testo è pieno.
- Riflessi del vetro: un gradino in più, su non oltre 3 pixel ogni 16.

### 4.3 Caratteri

- Le famiglie del dossier 10, **a 1×**. Mai un carattere ingrandito fuori dagli MFD.
- `gost_b7` per etichette e legende; `gost_b10` per ciò che si legge davvero; macchina da scrivere per gli ordini.
- Colonne di testo fra 30 e 60 caratteri: con 960 px la tentazione è la riga lunga.
- Ogni testo si misura prima di disegnarlo (`misura`). **Nuova prova automatica**: nessuna scritta esce dal suo riquadro.
- Da aggiungere al carattere piccolo i segni che mancano, come «½» (`docs/09` D94).

### 4.4 Bordi, luce e ombre

- Luce **dall'alto a sinistra** ovunque, anche su fogli e bottoni.
- Bordo di un pannello: filo chiaro sopra e a sinistra, scuro sotto e a destra, fuga nera fra due pannelli.
- Ombre portate: scendono lungo la rampa di ciò che sta sotto, sfumate su 5–7 px. Mai un rettangolo nero o di un solo colore.
- Nessun antialias a mano sulle linee dritte. Sulle curve sono ammessi pixel di gradino intermedio, solo verso l'interno.

### 4.5 Pannelli

- **Ghiera** di ogni strumento a cinque gradini secondo la luce, quattro viti, vetro con due fasce di riflesso.
- **Vernice**: grana rada (circa 1 pixel su 100), graffi di 3–10 px chiari sopra e scuri sotto, bordi consumati, ombra della palpebra sulle prime 10 righe.
- L'usura viene da un **seme fisso**, è uguale a ogni avvio e non tocca le scritte.
- Il pannello si disegna una volta sola in una tela di fondo; a ogni fotogramma solo lancette, spie e schermi.
- Il cockpit di notte non è quello di giorno più scuro: la palette notturna spegne la grana e accende le scritte.

### 4.6 Mondo e modelli

A 960 px i difetti di oggi si vedono di più. Nel fondo del bozzetto, disegnato dal motore, il terreno vicino mostra **quadrati piatti larghi decine di pixel** nei campi e nei boschi.

- **Regola del pixel**: da vicino, nessuna macchia di un solo indice più larga di circa 12 px. Sotto quella distanza entra una trama: solchi nei campi, chiome nei boschi, ghiaia ai bordi delle strade.
- **Bordi dei boschi**: niente scalini a blocchi; un margine irregolare di chiome.
- **Edifici**: gronda, ombra a terra e finestre come punti scuri quando la facciata supera i 12 px.
- **Mezzi e aerei**: linee dei pannelli, prese d'aria e insegne nei modelli visti da vicino; sagoma riconoscibile a 16, 32 e 64 px. Il tetto resta quello del dossier 10 §2.11.
- Tutto questo è disegno: **non deve toccare quota, vegetazione o visibilità** usate dalla simulazione.

---

## 5. Finestra e schermo intero

### 5.1 Oggi [L]

`finestra.cpp` offre due uscite: **NITIDA**, multipli interi con bande, e **SFUMATA**, che riempie la finestra portando la tela al multiplo intero superiore (fino a 8) e poi riducendola. L'immagine filtrata lavora con k da 2 a 4. Il meccanismo va bene anche a 960 × 540; cambiano solo i valori.

### 5.2 Per schermo [C]

| Schermo | Scala intera | Resta fuori | Uso dell'area | Oggi |
|---|---|---|---|---|
| 1280 × 720 | 1× | 160 e 90 px per lato | 56 % | 33 % |
| 1920 × 1080 | **2×, esatta** | niente | **100 %** | 59 % |
| 1920 × 1200 | 2× | 60 sopra e sotto | 90 % | 53 % |
| 2560 × 1440 | 2× | 320 e 180 | 56 % | 75 % (3×) |
| 2560 × 1600 | 2× | 320 e 260 | 51 % | 68 % (3×) |
| 3440 × 1440 | 2× | 760 e 180 | 42 % | 56 % (3×) |
| 3840 × 2160 | **4×, esatta** | niente | **100 %** | 59 % |
| 5120 × 2880 | 5× | 160 e 90 | 88 % | 75 % |

**2560 × 1440 è l'unico caso comune che peggiora.** La scala piena sarebbe 2,67×:

- **NITIDA (2×)**: pixel perfetti, cornice nera larga.
- **SFUMATA**: tela a 3× (2880 × 1620) ridotta a 2560 × 1440. Riempie tutto; i pixel sono larghi 2 o 3 punti coi bordi appena mescolati. È il comportamento già scritto.

**Deciso dall'utente il 22/12/2026**: NITIDA resta di serie, tranne quando la scala intera copre meno del 60 % dell'area di uno schermo largo almeno 2560: lì, **al primo avvio soltanto**, si propone SFUMATA. La scelta dell'utente non si tocca più.

**Schermi non 16:9**: bande nere, mai stirare e mai allargare il campo. Un campo legato allo schermo darebbe a chi ha un 21:9 più mondo degli altri, e una geometria diversa. Nelle bande non va messo nulla.

### 5.3 La finestra

`scala_finestra` parte da 2 (`opzioni.hpp:30`), con valori da 1 a 6. A 960 × 540 il 2 è una finestra di **1920 × 1080: su uno schermo 1080p non ci sta**, con barra e titolo. All'avvio va scelta la scala più grande che entra nell'area utile, e un file `opzioni.txt` vecchio non va preso alla lettera. Il testo diventa «QUANTE VOLTE 960 PER 540».

Il video della regia, con k = 2, esce a 1920 × 1080 invece di 1280 × 960: niente più bande per il trailer.

---

## 6. Il costo

### 6.1 Come si è misurato [M]

Libreria `scene` del commit `182613d`, compilata **fuori dal repo** (Release, `-O3`); un programmino chiama `VoloProva::fotografia` su tele di misura diversa, a casi alternati, 42 fotogrammi per caso. Xeon E5-2696 v2 a 2,5 GHz, 24 thread. **La macchina era occupata da un'altra verifica** (carico 14–17): valgono i **rapporti**, non i millisecondi. `fotografia` disegna terreno, modelli, istanze e particelle con la luce del giorno; non disegna HUD, pannelli, torretta e nubi del volo. I sorgenti stanno negli appunti condivisi della sessione, `tela960_*.cpp`.

### 6.2 Il mondo [M]

Mediane in millisecondi:

| Caso | Pixel | Rhön, 120 m | Fulda, 150 m | Rhön, 1500 m | Rapporto con oggi |
|---|---|---|---|---|---|
| **oggi: 640 × 300, f 512** | 192 000 | 19,6 | 23,0 | 13,7 | 1 |
| 960 × 360, f 512 | 345 600 | 30,2 | 39,9 | 19,2 | 1,40–1,73 |
| **960 × 360, f 614** | 345 600 | 30,3 | 34,0 | 20,4 | **1,48–1,54** |
| 960 × 360, f 768 | 345 600 | 39,2 | 45,1 | 21,1 | 1,54–2,00 |
| oggi: 640 × 480, f 512 (esterna) | 307 200 | 22,9 | 30,1 | 16,0 | 1 |
| 960 × 540, f 614 (esterna) | 518 400 | 39,3 | 47,3 | 24,9 | 1,55–1,72 |

I pixel del mondo frontale crescono dell'80 %, il tempo di circa il 50 %: una parte del costo sono i triangoli, non i pixel. La focale conta, perché il dettaglio del terreno dipende da quanti pixel occupa una cella (`resa_terreno.cpp:236`): è un motivo in più contro i 768 px.

### 6.3 L'immagine finita [M]

`Immagine::elabora`, ricompilata fuori dal repo con le due misure (mediane, stesso carico):

| Uscita | 640 × 480 | 960 × 540 | Rapporto |
|---|---|---|---|
| bordi lisci, 2× | 5,4 ms | 8,2 ms | 1,5 |
| bordi lisci, 4× | non rimisurata | 9,3 ms | — |
| tubo SVGA, 2× | 10,8 ms | 18,3 ms | 1,7 |
| tubo SVGA, 4× | non rimisurata | **47 ms** | — |

### 6.4 Il fotogramma intero [S]

Oggi il frontale completo è 23,8 / 32,2 / 16,2 ms sotto carico [M]: il mondo ne è il 70–85 %. Portando il mondo a 1,5 volte e il resto a 1,2, **il frontale cresce di circa il 45 %**.

A macchina libera `engine/README.md:1937` dà 9,9 ms per il frontale: la stima è **14–15 ms**. Disegno ed elaborazione oggi sono in serie sullo stesso filo (`main.cpp:1061`, `finestra.cpp:84`) [L], quindi coi bordi lisci (altri 8 ms) si arriva a circa **22–23 ms**: oltre i 16,7 dei 60 fotogrammi. La simulazione non rallenta, perché ha il passo fisso; calano le immagini al secondo.

### 6.5 I rimedi, in ordine [P]

1. **Elaborare l'immagine su un altro filo**, mentre si disegna il fotogramma dopo: un fotogramma di ritardo, nessun effetto sulla simulazione. Da solo riporta sotto i 16,7 ms il caso tipico [S].
2. **Fondo dei pannelli in cache** (§4.5).
3. **Più fasce**: a 960 px sarebbero 40, ma `fasce_massime` le ferma a 20 (`resa_terreno.cpp:980`), come già succede a 640. Da provare con 24.
4. **Tubi d'epoca a 4×**: calcolarli a 2× e raddoppiare.
5. Ultima risorsa, l'opzione che c'è già: TERRENO da 10 a 12 px.

**Traguardo**: frontale completo sotto i 16,7 ms di mediana, bordi lisci compresi, a macchina libera, nei tre luoghi della tabella.

---

## 7. MFD sul tablet

**Oggi** [L]: `tablet_mfd` spedisce due immagini di 160 × 168 a un byte con la palette: 16 + 768 + 2 × 26 880 = **54 544 byte**. `copia()` rifiuta zone di altra misura. Dal tablet torna **lato e numero del tasto**, non una posizione.

**Che cosa cambia:**

- **Protocollo: niente**, finché il pannello è 160 × 168. Stesso APK, stesse prove di `tools/tablet`.
- **Rettangoli d'origine**: da (160, 312) e (320, 312) a **(320, 372) e (480, 372)**. Quando il pannello è in vista si leggono dalle zone per nome, quindi arrivano da `prizrak.toml`.
- **Pannello fuori vista**: `volo_prova.cpp:6077-6117` disegna su una tela d'appoggio coi numeri 312–480 e 160–480 scritti a mano. Va riscritto con le zone.
- **Retino identico** [C]: 372 e 312 sono multipli di 4, come 160, 320 e 480. Il tablet mostrerà gli stessi pixel: la prova è un confronto byte per byte col motore di prima.
- **I tocchi** sono già azioni: col formato nuovo non cambiano.

**Più avanti**, se le pagine avranno la griglia doppia (§3.2), al tablet conviene mandare quelle: servirà un'intestazione con versione e misure, un APK nuovo e la sostituzione su FileGator. È un nodo a sé e non blocca niente.

---

## 8. Il piano

I numeri di nodo e versione sono indicativi e li assegna l'orchestratore. In ogni nodo valgono: impronta di «Porta aperta» `6A78DFAAD2A08B30`, nastri di riferimento fedeli rigiocati in serie, suite completa, `tools/verifica_slice/verifica.sh`, manuale, README con immagini.

**Il trucco che tiene giocabile ogni passo**: dal nodo 3 le schermate non ancora rifatte si disegnano com'erano in una tela 640 × 480, copiata al centro (+160, **+28**; corretto col nodo 111: 28 è multiplo di 4 e i retini cadono sugli stessi punti, 30 no) sul tavolo di legno allargato. I clic si traducono nello stesso modo. Niente ingrandimenti, niente schermate rotte.

| Nodo | Contenuto | File | Prove proprie | Finito quando |
|---|---|---|---|---|
| **1. Azioni sul nastro** (110, 1.6.0) | interprete dei clic separato; `GeometriaNastro640`; formato `PRZRPLYA`; I13. **Tela ancora 640 × 480** | `replay.*`, `volo_mfd`, `volo_rotta`, `volo_radio`, `scena_replay`, `comandi_dati`, `pilota_ricognizione` | stesso volo come punti e come azioni: stessa impronta; formati 3–9 letti | nessun pixel cambiato; i nastri vecchi fedeli |
| **2. Una misura sola** (111, 1.7.0) | via i numeri a mano; focale unica; rettangoli per schermata in un posto solo. **Ancora 640 × 480** | tutti quelli di §1.2 | istantanee di tutte le schermate **identiche byte per byte** a quelle di prima | la ricerca di 640 e 480 trova solo la geometria congelata e i casi dichiarati |
| **3. La tela** (112, 1.8.0) | 960 × 540; finestra; immagine su un altro filo; frontale, alta, fianchi, esterna; HUD; sei colonne; tablet; regola `tela_960`; il resto in cornice | `tela.hpp`, `finestra`, `immagine`, `cockpit`, `prizrak.toml`, `volo_hud`, `volo_prova`, `volo_sensori`, `tablet` | angoli del casco congelati; quattro pannelli identici spostati; tablet byte per byte; tempi | si vola «Porta aperta» intera a 960 × 540 e i tempi stanno nel traguardo |
| **4. Il resto del cockpit** (113, 1.11.0, **fatto il 25/12/2026**) | F3, F6, F7, F8, F9, pieno schermo a 5× con l'altro MFD | `volo_mfd`, `volo_rotta`, `cockpit`, `prizrak.toml` | ogni comando raggiungibile; nessuna scritta fuori | nessuna vista di volo in cornice |
| **5. Prima del volo** (114, 1.12.0, **fatto il 25/12/2026**) | briefing, carta, profilo della rotta, fascicolo, ordini, carico, addestramento, opzioni, pausa | `scena_missione`, `scena_carico`, `scena_addestramento`, `scena_fascicolo_bersaglio`, `opzioni` | scritte dentro i riquadri; profilo contro il calcolo del radar | dal menu al decollo senza cornici |
| **6. Dopo il volo** (115, 1.13.0, **fatto il 25/12/2026**) | tavolo luminoso a 3×, debriefing, vista divina, editor, regia | `scena_tavolo`, `scena_debriefing`, `vista_divina`, `scena_editor`, `regia` | `.tav` vecchi con le marche allo stesso posto | nessuna cornice nel gioco |
| **7. La mano del disegnatore** (116, 1.14.0, forse due) | vernice e ghiere, trame vicine, chiome, edifici, modelli; pagine MFD a griglia doppia (L5, L6, L7) | `cockpit`, `resa_terreno`, `resa_modelli`, `data/modelli` | la simulazione non legge le trame; tempi | l'utente guarda e approva |

**Le versioni dal nodo 113 in poi slittano**: la 1.9.0 è del nodo 117, il libretto (`docs/17`), scelto dall'utente il 24/12/2026, e la 1.10.0 dei nodi 118 e 119 (gli obiettivi). Il nodo 113 è la **1.11.0**, il 114 la **1.12.0**, il 115 la **1.13.0**. I numeri dei nodi restano.

L'ordine conta. Fatto il nodo 1, tutto il resto è solo disegno, salvo il casco. Fatto il nodo 2, il cambio della costante è una riga e il confronto delle immagini dice subito che cosa manca. Se si può fare una cosa sola, si fa il nodo 1.

### 8.1 Bozza di istruzioni per il primo nodo

#### Nodo 110 — L'azione sul nastro, non il punto (1.6.0)

> *Preambolo comune* (impronta di partenza: **`6A78DFAAD2A08B30`**, 28.776 passi, PARZIALE 3, 479,6 s; nastri del pilota di riferimento in `prova_a_mano/nastri_riferimento/`), poi:
>
> **Compito:** il primo nodo del passaggio a 960 × 540 (`docs/14`, voci **I13** e **L8** di `docs/09`). Oggi i clic stanno sul nastro come punti dello schermo: spostare un pannello rompe i nastri. Da qui il nastro registra **l'azione**. I nastri di prima si leggono con la **geometria a 640 × 480 congelata**. **La tela resta 640 × 480 e non cambia un pixel.** Versione **1.6.0**. Lavori nel tuo worktree, sul ramo del nodo. Il worktree non ha `tools/deps`: collegamento simbolico verso `/media/randolph/Data/Claude/melchior-f19_f117/tools/deps`, da togliere prima della consegna.
>
> **Decisioni da rispettare:**
> - nastri vecchi fedeli bit per bit; i file dell'utente non si convertono;
> - l'interpretazione dei clic dipende dal **formato del nastro**, non da una regola di `RegoleVolo`;
> - la regola `tela_960` **non è di questo nodo**: nasce con la tela nuova.
>
> **Da leggere:**
> - `docs/14` §1.2, §2 per intero, §8;
> - `engine/app/replay.*` (formati da `PRZRPLY3` a `PRZRPLY9`, bit dei comandi, limiti a `replay.cpp:236-250`);
> - `volo_mfd.cpp`, `comandi_interfaccia` per intero, `punto_in_sorgente`, `tasto_sotto`, `usa_comando_pannello`; `volo_rotta.cpp` (carta F3 e PIAN); `volo_radio.cpp` (`clic_blocco`);
> - `scena_replay.cpp` (regole per versione, `ripreso()`), `Cockpit::elementi_0830()` e la regola `pannelli_0831`;
> - i piloti di prova che cliccano: `pilota_ricognizione.hpp`, `pilota_rifornimento.hpp`.
>
> **Che cosa fare, in quest'ordine:**
> 0. **Primo passo, prima del codice:**
>    - (a) l'elenco **completo** di ciò che un clic, un trascinamento o la rotella può fare, con lo stato che legge (vista, pagina, ingrandimento, centro e scala della carta) e lo stato che cambia;
>    - (b) in che punto del passo si traduce il punto in azione, dal vivo e da un nastro vecchio, perché lo stato letto sia **lo stesso**; e quando il registratore scrive, visto che l'azione nasce dentro il passo;
>    - (c) i casi in cui un clic fa **più cose insieme** o niente (per esempio `mfd_attivo_` che cambia prima del tasto, `lettura_x_`): un'azione o due;
>    - (d) quali nastri di riferimento contengono clic, di che tipo, e quali azioni **non sono coperte da nessun nastro**: per quelle si registra un nastro col motore 1.5.1 **prima** di toccare il codice;
>    - (e) grandezza dei nastri nuovi rispetto ai vecchi.
>
>    Se una traduzione non dà la stessa impronta, fermati e riferisci con le misure.
> 1. **`GeometriaNastro640`**: zone delle viste, rettangoli a pieno schermo, carta F3, PIAN, finestra a 2×, blocco appunti, manetta, comandi dei pannelli di oggi (accanto a quelli della 0.83.0), angoli di `sguardo`. Valori nel codice, con una prova che oggi coincidono con `prizrak.toml`.
> 2. **L'interprete**: funzione senza effetti, da punto, geometria e stato a un'azione. Lo usano il gioco dal vivo e la lettura dei nastri vecchi.
> 3. **Le azioni** di `docs/14` §2.3, posizioni in metri in doppia precisione. La simulazione non riceve più coordinate dello schermo.
> 4. **`PRZRPLYA`**: scrive azioni; i formati da 3 a 9 si leggono come oggi, coi limiti **640 e 480 fissi** e non con le costanti della tela.
> 5. **Il replay ripreso**: da un nastro vecchio si prendono i comandi, si clicca, si salva; il nastro nuovo è fedele dall'inizio.
> 6. `pilota_ricognizione.hpp`: le coordinate a mano diventano azioni.
> 7. **Prove:**
>    - per ogni azione: lo stesso volo come punti e come azioni, stessa impronta;
>    - un clic a x = 640 e uno a −1 restano fuori;
>    - un nastro rovinato si rifiuta come oggi;
>    - il nastro nuovo si rigioca uguale **con un pannello spostato apposta** in una geometria di prova: è la ragione del nodo;
>    - il replay ripreso;
>    - «Porta aperta» con l'impronta **`6A78DFAAD2A08B30`** invariata;
>    - i nastri di riferimento fedeli, rigiocati **in serie**;
>    - `tools/verifica_slice/verifica.sh engine/build`; istantanee identiche a prima.
> 8. **Versione e documenti:** versione **1.6.0** in `engine/CMakeLists.txt`; manuale, volume 2 (formato del nastro) e volume 1 dove parla dei replay; README del motore e della radice. Nessun comando nuovo, quindi niente mascherina.
>
> **Non fare:**
> - cambiare la tela, le zone o un solo pixel;
> - la regola `tela_960`, la focale, la finestra;
> - convertire nastri vecchi;
> - modifiche a `docs/07` §7 e a `docs/09`;
> - lanciare `tools/modelli/costruisci.py` o toccare `data/modelli`.
>
> **Filtro di sicurezza:** se una tua risposta viene bloccata, fermati subito e riferisci; non riformulare, non dividere e non spostare il pezzo bloccato.
>
> **Consegna** nella radice del worktree:
> - `nodo_110_consegna.md`: in breve, primo passo, punto per punto, dove il progetto sbagliava, scelte da guardare, non provato, prove vecchie toccate, file, righe per il LEGGIMI;
> - i nastri del punto 0 (d), registrati con la 1.5.1;
> - `v1.6.0_pilota.prz` e un nastro con almeno un'azione di ogni tipo.
>
> I nastri della 1.6.0 vanno **registrati dopo l'ultimo ritocco**. Il voto del pilota di prova su «Porta aperta» resta PARZIALE 3.

---

## 9. Le decisioni dell'utente

| N. | Domanda | Raccomandazione o decisione |
|---|---|---|
| **T1** | **Quanto mondo si vede davanti?** 76° (stesso campo verticale di oggi, bersagli più grandi del 20 %), 86° (più largo, HUD identico) o 64° (più stretto) | **DECISO, 22/12/2026: 76°** (focale 614,4 px) |
| **T2** | **Le due colonne nuove del pannello**: motori e armi sempre in vista con gli MFD come oggi, oppure quattro colonne da 240 px con MFD più grandi, che chiedono di ridisegnare ogni pagina e un'app nuova per il tablet | **DECISO, 22/12/2026: sei colonne**; gli MFD più ricchi arrivano a pieno schermo |
| **T3** | **A 2560 × 1440**: pixel perfetti con una cornice nera larga, oppure schermo pieno coi bordi dei pixel appena ammorbiditi | **DECISO, 22/12/2026: schermo pieno**, proposto una volta sola; l'altra resta nelle opzioni |
| **T4** | **Quando**: tutto il passaggio di seguito, prima di simmetria NATO e mondo popolato, oppure subito i nodi 1 e 2 e il resto dopo | **DECISO, 22/12/2026: nodi 1–3 subito**: ogni schermata nuova fatta prima a 640 × 480 si rifarebbe due volte |

---

## 10. Che cosa non è verificato

- **Nessuna prova del gioco è stata eseguita e nessun nastro è stato rigiocato** per questo studio: la macchina era impegnata. La fedeltà dei nastri è un ragionamento sul codice, da provare nel nodo 1.
- I tempi vengono da una macchina carica. Quelli «a macchina libera» sono stime che partono da numeri vecchi del README.
- Non misurati: nubi, notte, pioggia, torretta e MFD a 960 × 540, memoria di picco.
- Quali nastri di riferimento contengano clic, e di che tipo, non è stato controllato.
- L'elenco delle coordinate a mano è euristico; quello delle prove è una ricerca dei numeri, non una lettura di ognuna.
- Le composizioni di §3 sono provate a vista solo per cockpit frontale e briefing. Le altre sono conti sui rettangoli.
- Le istantanee di opzioni e ordini guardate vengono da un binario 0.102.1; per le altre si sono usate le immagini di `docs/immagini`.
- I bozzetti non sono stati visti su uno schermo a 2× né da chi giocherà.
