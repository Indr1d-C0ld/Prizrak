# Prizrak

**Un simulatore di volo della Guerra fredda, dal lato sovietico. Fulda, autunno 1986.**

*A Cold War flight simulator seen from the Soviet side, set in the Fulda Gap in autumn 1986. You fly the I-6S «Prizrak», a fictional low-observable strike aircraft. The goal is a sortie no one can prove happened: low profile, night, few emissions, and a world that reacts, with NATO and Warsaw Pact air defences, civil traffic, radar centres and controllers with their own chains of command. The engine is written from scratch in C++20 with SDL3, software rendering, a fixed 1/60 s step and bit-for-bit determinism, so every flight can be replayed exactly. Everything is in Italian: the game, the code and a three-volume manual. Version 1.0.0 is the «vertical slice»: two reference missions plus twelve more, eighteen training exercises, an editor, a quick mission generator, a deferred debriefing and an optional Android tablet for the two cockpit MFDs. Version 1.1.0 opens the reconnaissance stage: a gun-camera style recorder (ФКП) photographs the targeting-pod screen, and the debriefing grades what each frame really allowed you to read. Version 1.2.0 adds the «Rakurs» reconnaissance pod in the main bay (panoramic camera, 1000 mm oblique camera, infrared line scanner and ELINT), its RIC page, coverage strips on the map and a ground analysis of the ELINT tape at the debriefing. Version 1.3.0 gives every target its folder (map, a satellite photo drawn by the engine as the world was days earlier, an agent's sketch, layout, silhouettes, sources with their age, identification criteria), which can be wrong; the pilot ticks the criteria and declares the identification, and only the debriefing tells the truth. Version 1.5.0 makes reconnaissance a mission type: essential elements of information with their tasks and weights, a score and an outcome taken from the value of the intelligence and from whether NATO saw you, the identification declared by the pilot, and the first real reconnaissance mission, «Occhio della Rhön», where a moved I-HAWK battery with two cold decoys must be found by night without the control centre holding a track for more than 30 seconds. Version 1.5.1 is a correction: a sharper satellite print that never beats its source resolution, believable folder errors, one date for one photograph. Version 1.10.0 adds the achievements: 184 of them, twenty hidden, plain data files judged after landing from the logbook, rewarding how you fly and never what you destroy. Each has its own 48×48 badge drawn by code on the 256-colour palette; the game prints them with `--obiettivi` and will show the badges in the in-game book. Version 1.9.0 is the pilot's logbook: every finished flight leaves one line in a plain-text file on your computer, closing the window in mid-air no longer loses the flight, and `--libretto` prints flights and totals; the in-game book comes next. Version 1.8.0 is the wide canvas: 960×540 at 16:9, still 256 colours, a 76° field of view, a six-column cockpit with engines and weapons always in sight, a redrawn canopy, a finer HUD, integer window scaling with an optional full-screen output, and the final image filters on their own thread; every older tape still replays bit for bit. Version 1.7.0 changes nothing on screen either: canvas size, focal length and every layout rectangle now come from one place, so the move to 960×540 (76° field of view, six cockpit columns) becomes a one-line switch plus the redrawing. Version 1.6.1 is a correction: the dashed autopilot track on the map could freeze the game, and now always ends; fractions print as decimals; the debriefing footer speaks of non-standard rules only when someone chose them. Version 1.16.1 carries your campaign over when you update the game: the same things stay broken in the same places, back to saves from version 0.84.0; whatever cannot be matched with certainty is left out, reported on the orders sheet, and the old file is kept. Version 1.16.0 lets the world change with the tension: objects can now be added in numbered batches without moving anything already there, each with its own chance of being present at each of the four conflict levels, on a given day and at a given hour; the first batch is the Eichhof fuel depot, quiet by day in the Cold War, crowded in a crisis, dispersed along the woods in war, and a tanker you destroy is still a wreck on the next sortie. Version 1.15.0 adds flight telemetry to the logbook: every sortie, even months old, on five sheets sharing one time axis (flight, attitude, engines, radar by radar exposure, route on the map), with a cursor, zoom, two flights overlaid and aligned at take-off, a jump to the replay at any instant and a `.csv` export; same flight, bit for bit. Version 1.14.0 puts the pilot's logbook in the game: an open notebook with every sortie, statistics where each number opens the flights behind it, 184 achievements with their enamel pins, one logbook per pilot, and cards on the debriefing table when a new pin is earned; same flight, bit for bit. Version 1.13.0 finishes the job after landing: the light table shows the frame at an exact 3× with lens, measurements and marks always in view, the debriefing is rebuilt on nine full-width pages whose graphs share one time axis, the god's-eye map no longer stacks its labels, and the mission editor shows the whole theatre beside its plan sheet; same scores, same tapes, same flight, bit for bit. Version 1.12.0 rebuilds everything before take-off for the 960×540 canvas: an orders sheet with a live preview of each mission, a briefing map two and a half times larger with a route profile showing where the known radars can see you, the satellite print at one-to-one beside its criteria and sources, a top view of the aircraft with what really hangs in its bays, and options with a live preview; same controls, same flight, bit for bit. Version 1.11.0 finishes the wide cockpit: the theatre map with a flight-plan sheet and terrain profile, the turret sensor, the full instrument panel, both side consoles and full-screen MFDs now fill the 960×540 canvas, with the same controls and the same flight, bit for bit. Version 1.6.0 changes nothing on screen: replay tapes now store what a click means rather than where it landed, which clears the way for a 960×540 canvas while every older tape still replays bit for bit. Version 1.4.0 brings the film home: a quick crew report, the development time jump, a light table with film strips per sensor, magnifiers that show grain rather than invented detail, a flicker comparison with the target folder and interpreter marks (detected, recognised, identified), an optional regimental photo interpreter who makes the classic mistakes, the overlay and the reconnaissance sketch of Soviet manuals, and a value of the intelligence shown item by item, kept outside the scoring of strike missions.*

![Il briefing di «Cavalleria a terra»](docs/immagini/briefing_cavalleria_a_terra.png)

---

## Che cos'è

Prizrak (in russo «fantasma») è un I-6S, un aereo d'attacco a bassa osservabilità **inventato**, come lo era l'F-19 dei videogiochi degli anni '80. Tutto il resto cerca di essere vero: il terreno, le basi, i radar, le batterie, gli aerei di linea e le regole d'ingaggio della Germania del 1986, ricostruiti da fonti aperte e dichiarati uno per uno.

Il gioco non premia chi distrugge di più. Premia chi torna senza essere stato provato. L'escalation è il fallimento: in pace nessuno spara senza un ordine, ogni emissione lascia una traccia, e ogni traccia finisce in un fascicolo che le parti leggono nei giorni dopo.

| | |
|---|---|
| ![La torretta sul bersaglio all'alba](docs/immagini/cabina_torretta_alba.png) | ![Il debriefing](docs/immagini/debriefing.png) |
| La cabina all'alba sui piazzali di Sickels: HUD, MFD, torretta, SPO-15 | Il debriefing: rotta prevista e volata, punti in cui si è stati scoperti, voto |
| ![Il fascicolo dei giorni dopo](docs/immagini/fascicolo_giorni_dopo.png) | ![Il cielo di guerra](docs/immagini/cielo_di_guerra.png) |
| Il fascicolo: che cosa dicono l'occidente, l'est e il nostro comando | Lo stesso giorno in guerra limitata e in guerra aperta: NATO in blu, Patto in rosso |

## La correzione 1.16.1: la guerra continua quando aggiornate il gioco

Le sortite partite dagli ordini si seguono: quel che rompi resta rotto, le macchine perse sono perse. Fino alla 1.16.0, però, ogni versione nuova del gioco ricominciava da capo. **Ora la campagna riprende dov'era**, coi danni sulle stesse cose, anche per chi l'ha salvata con una versione dalla 0.84.0 in poi.

![La scheda degli ordini dopo un aggiornamento](docs/immagini/campagna_continua.png)

- **La scheda lo dice**, in una riga, e dice anche se qualcosa non si è potuto riportare.
- **Nel dubbio una cosa resta fuori**: mai un danno sull'oggetto sbagliato. E il file di prima non si perde: ne resta una copia accanto, col numero della versione.
- Il volo non cambia di un bit.

## La versione 1.16.0: il mondo cambia con la tensione

Fino alla 1.15.0 un deposito era lo stesso in pace e in guerra. Ora i mezzi a terra possono esserci o no, secondo la situazione, il giorno e l'ora. Si comincia da un posto solo, il **deposito di carburante di Eichhof**, vicino a Bad Hersfeld.

![Eichhof in crisi: la fila alla pensilina, le tende della guardia](docs/immagini/mondo/eichhof_crisi.png)

- **In guerra fredda** un paio di autobotti, di giorno. **In crisi** la fila arriva quasi al cancello, e ci sono le tende della guardia. **In guerra** il piazzale si svuota e i mezzi si spargono ai margini del bosco, uno sotto una rete.
- **Quel che rompi resta rotto**: il relitto c'è ancora nella sortita dopo, anche se quel giorno l'autobotte non ci sarebbe stata.
- **Il mondo di prima non si sposta.** Gli oggetti nuovi arrivano a lotti, file di testo con fonti e natura di ogni numero. Le registrazioni di volo già fatte rivedono il mondo di allora, bit per bit.
- **È una fondazione.** I dodici oggetti di Eichhof provano il meccanismo; le zone attorno alle missioni verranno coi prossimi lotti ([docs/16](docs/16_progetto_mondo_popolato.md)).

| | |
|---|---|
| ![Eichhof in guerra fredda](docs/immagini/mondo/eichhof_guerra_fredda.png) | ![I mezzi dispersi](docs/immagini/mondo/eichhof_dispersi.png) |
| Lo stesso posto in guerra fredda, alle dieci del mattino | In guerra limitata: al margine del bosco, uno sotto la rete |
| ![Eichhof dalla torretta](docs/immagini/mondo/eichhof_torretta_crisi.png) | ![Il relitto](docs/immagini/mondo/eichhof_relitto.png) |
| La fila in crisi, dalla torretta | La sortita dopo: i relitti della fila sono ancora lì |

*Il deposito c'era davvero; quanti camion, dove e a che ora è una stima.*

## La versione 1.15.0: la telemetria nel quaderno

Nel quaderno mancava una pagina: com'è andato davvero un volo, secondo per secondo. Ora c'è, per l'ultima sortita e per quelle di mesi fa, e **due voli della stessa missione si mettono uno sull'altro**. Il volo non cambia di un bit.

![La telemetria di una sortita](docs/immagini/quaderno/telemetria_volo.png)

- **Cinque fogli sullo stesso asse del tempo**: volo, assetto, motori, i radar che ci hanno avuti uno per uno, e la rotta sulla carta. Un cursore li attraversa tutti; a destra i valori, e minimo, massimo e media del tratto che si vede.
- **Si ingrandisce e si salta da un evento all'altro.** Un picco di un secondo si vede anche con un'ora di volo sullo schermo.
- **Il confronto**: due sortite allineate al decollo, al confine o al primo sgancio, una a matita rossa e una blu tratteggiata, coi valori affiancati e la differenza. Anche con un altro pilota dello stesso computer.
- **Da ogni istante al replay**, e ritorno allo stesso punto. **Un `.csv`** per chi vuole i numeri in un foglio di calcolo.
- **I voli di prima** la riavranno dal loro nastro, se c'è ancora: il gioco lo rigioca senza mostrarlo.

| | |
|---|---|
| ![Due sortite a confronto](docs/immagini/quaderno/telemetria_confronto.png) | ![Le due rotte](docs/immagini/quaderno/telemetria_rotta.png) |
| Due voli della stessa missione, allineati all'inizio | Le due rotte sulla carta |
| ![I radar](docs/immagini/quaderno/telemetria_esposizione.png) | ![La telemetria del debriefing](docs/immagini/quaderno/telemetria_debriefing.png) |
| Radar per radar, da quando a quando | La pagina del debriefing, con gli stessi grafici |

*I voli delle figure li hanno fatti i piloti di prova del gioco.*

## La versione 1.14.0: il quaderno del pilota

Il gioco teneva già un libretto, le statistiche e 184 obiettivi, ma si leggevano solo dalla riga di comando. Ora sono **un quaderno aperto sul tavolo**: `L` dalla scheda degli ordini o dal debriefing. Il volo non cambia di un bit.

![Il libretto del pilota](docs/immagini/quaderno/libretto.png)

- **Il libretto**: ore per condizione, conti, le ultime venti sortite e il registro intero. Ogni riga apre la sua **scheda**, con tutto quello che quel volo ha registrato, e di lì il replay.
- **Le statistiche** su tre fogli: volo e mezzo, missioni, armi e avversari. **Ogni numero porta alle sortite che lo fanno.** Quel che un volo non dice è «—», non zero.
- **Gli obiettivi**, ognuno con la sua spilla: a matita finché non è preso, che si colora man mano. La scheda dice perché l'ultimo volo non è bastato, coi suoi numeri; i venti nascosti restano nascosti.
- **Al debriefing** i nuovi si posano sul tavolo come cartoncini. In pausa si leggono quelli ancora possibili in quel volo. In volo niente, se non si accende l'opzione SEGNO IN VOLO: e anche allora solo da quel che si può sapere in cabina.
- **Più piloti**: un libretto per nome, da scegliere e nominare nel quaderno, e la somma di tutti quelli del computer. Niente rete.

| | |
|---|---|
| ![Gli obiettivi](docs/immagini/quaderno/obiettivi.png) | ![Armi e avversari](docs/immagini/quaderno/statistiche.png) |
| Le spille, a matita e a colori, con la scheda di quella scelta | Armi e avversari: per arma, per radar, e quanto ci hanno visto |
| ![La scheda di una sortita](docs/immagini/quaderno/scheda.png) | ![I cartoncini al debriefing](docs/immagini/quaderno/cartoncini.png) |
| La scheda di una sortita | Un obiettivo nuovo, posato sul tavolo del debriefing |

*I libretti delle figure li hanno volati i piloti di prova del gioco.*

## La versione 1.13.0: dopo il volo

Era l'ultimo pezzo ancora fermo a 640 × 480: il tavolo luminoso, il debriefing, la vista divina, l'editor e il banco di prova. Ora ogni schermata del gioco prende tutti i **960 × 540** punti. Gli stessi tasti, gli stessi voti, lo stesso volo bit per bit; i tavoli già lavorati si riaprono con ogni segno al suo posto.

![Il tavolo luminoso](docs/immagini/tavolo_luminoso.png)

- **Il tavolo luminoso** tiene la foto a tre volte esatte, la pellicola in alto con nove fotogrammi, e a destra, sempre in vista, lente, misure, marca e strumenti: prima si aprivano uno sull'altro. Oltre quello che la pellicola ha visto la lente mostra la grana, non dettagli.
- **Il debriefing** è scritto di nuovo. Il sommario dice quanto tempo siete stati a ogni altezza sul suolo; gli eventi mostrano il minuto prima e quello dopo; profilo, telemetria e radar hanno lo stesso asse del tempo, e il valore si legge sotto il cursore. Sulla carta un cerchio rosso dice dov'eravate all'evento scelto. Un rullo senza foto mostra il suo sensore e se eravate alla quota giusta per usarlo. Tutti i numeri vengono dalla registrazione del volo.
- **La vista divina** non sovrappone più i nomi, e le strisce dei radar arrivano in fondo alla loro linea del tempo.
- **L'editor** mostra il teatro intero col foglio del piano accanto: punti, tempi, distanze.
- **Corretti:** al tavolo la pagina ELINT diceva già chi era davvero ogni radar, prima del debriefing; una frase usciva dal foglio nei voli di prima della 1.4.0; il retino delle città si muoveva trascinando la carta.

| | |
|---|---|
| ![Il sommario del debriefing](docs/immagini/tela_960/debriefing_sommario.png) | ![La telemetria](docs/immagini/tela_960/debriefing_telemetria.png) |
| Il sommario | La telemetria, coi valori all'evento scelto |
| ![L'editor](docs/immagini/tela_960/editor.png) | ![La vista divina](docs/immagini/tela_960/divina.png) |
| L'editor | La vista divina |
| ![Il rullo della panoramica, vuoto](docs/immagini/tela_960/rullo_vuoto.png) | ![Il rullo ELINT, vuoto](docs/immagini/tela_960/rullo_vuoto_elint.png) |
| Un rullo senza fotogrammi: il sensore, e la quota del volo contro il suo campo | Il rullo ELINT vuoto: che cosa ascolta, e i contatti della Beryoza |

## La versione 1.12.0: prima del volo

Ordini, briefing, fascicolo, carico, opzioni, partita veloce, addestramento e pausa stavano ancora su un foglio piccolo in mezzo al tavolo. Ora prendono tutti i **960 × 540** punti, ognuno col suo foglio e il suo carattere. Gli stessi tasti, gli stessi bottoni: lo stesso piano dà lo stesso volo, bit per bit.

![Il briefing di «Porta aperta»](docs/immagini/tela_960/briefing.png)

- **La carta del briefing** è quasi due volte e mezzo più grande, alla stessa scala. Sotto c'è una cosa nuova, il **profilo della rotta**: il terreno lungo la strada, in blu dove i radar che conoscete vi hanno in vista, in rosso i tratti in cui vi vedrebbero a 200 metri dal suolo. Sa solo quello che sa la carta.
- **Gli ordini** hanno l'anteprima: cartina con la rotta, compito, armi, e l'ora su una fascia che mostra notte, crepuscoli, Sole e Luna.
- **Il fascicolo del bersaglio** mostra la foto del satellite a un punto per punto, con schizzo, criteri e fonti accanto.
- **Il carico** ha la pianta del velivolo con le baie aperte: dentro ci sono le armi scelte, alla stessa scala.
- **Le opzioni** spiegano la voce scelta e la fanno vedere: per grafica e immagine c'è un pezzo di mondo vivo che cambia subito.
- **Il calendario** non scrive più «41 novembre»: dopo il 30 viene dicembre, e dopo dicembre il 1987.

| | |
|---|---|
| ![Gli ordini](docs/immagini/tela_960/ordini.png) | ![Il fascicolo del bersaglio](docs/immagini/tela_960/fascicolo.png) |
| Gli ordini, con l'anteprima | Il fascicolo del bersaglio |
| ![Il carico](docs/immagini/tela_960/carico.png) | ![Le opzioni](docs/immagini/tela_960/opzioni.png) |
| Il carico, con la pianta del velivolo | Le opzioni, con l'anteprima viva |
| ![La partita veloce](docs/immagini/tela_960/partita_veloce.png) | ![L'addestramento](docs/immagini/tela_960/addestramento.png) |
| La partita veloce | L'addestramento |

## La versione 1.11.0: il resto della cabina

La 1.8.0 aveva allargato il cockpit frontale; carta, sensore, pannello completo, console e MFD a pieno schermo stavano ancora in una cornice in mezzo. Ora ogni vista di volo riempie i **960 × 540** punti. Gli stessi comandi, gli stessi tasti, e il volo non cambia di un bit.

![Il pannello completo, F7](docs/immagini/tela_960/basso_giorno.png)

- **Il pannello completo (`F7`)** ha in alto le stesse sei colonne del frontale, coi due MFD vivi, e in basso quel che si comanda: armi, carrello, antincendio, strumenti di riserva, e un disegno dell'aereo coi cinque serbatoi al loro posto. In fondo la cloche con le sue due targhe.
- **Le console (`F8`, `F9`)** hanno i nomi per intero: ATTESA e INGANNO, non ATT e ING. Le manette sono alte e si trascinano meglio. Restano poche sigle, dove il posto non c'è.
- **La carta (`F3`)** mostra sempre tutto il teatro, e accanto ha il foglio del piano di volo, con prua, distanza e ora di ogni punto e il profilo del terreno lungo la rotta. Dal primo ingrandimento la carta si prende anche quello spazio.
- **Il sensore (`F6`)** è più grande e inquadra gli stessi gradi: più punti, non più campo. Ai lati dove guarda la torretta, il calore del laser, la distanza e l'arma.
- **Un MFD a pieno schermo** è a cinque volte, e accanto resta l'altro, vivo e cliccabile, con gli strumenti di volo e i motori: non si vola più alla cieca.
- **Le barre dei serbatoi**, nella colonna MOTORI, segnano il livello giusto: fino alla 1.10.0 usavano capacità sbagliate.
- **I nastri di prima restano fedeli**, e il tablet riceve gli stessi byte.

| | |
|---|---|
| ![La carta di controllo](docs/immagini/tela_960/carta_giorno.png) | ![Il sensore](docs/immagini/tela_960/sensore_giorno.png) |
| La carta di tutto il teatro, col piano di volo e il profilo del terreno | Il sensore della torretta su un bersaglio |
| ![La console sinistra](docs/immagini/tela_960/console_s_giorno.png) | ![Un MFD a pieno schermo](docs/immagini/tela_960/pieno_schermo.png) |
| La console sinistra | Un MFD a pieno schermo, con l'altro accanto |

## La versione 1.10.0: gli obiettivi

Il secondo passo dopo il libretto: **184 obiettivi**, 42 serie in bronzo, argento e oro e 58 singoli, in undici categorie. Il gioco li valuta a volo finito e li scrive nel libretto. Dalla 1.14.0 si vedono nel quaderno e sul tavolo del debriefing. Il volo non cambia di un bit.

- **Premiano come si vola.** Non farsi vedere, non lasciare prove, portare a casa le informazioni, l'aereo e le armi; e poi navigazione, atterraggi, rifornimento, addestramento, ordini obbediti, il cielo e la notte. Nessuno conta aerei abbattuti, mezzi distrutti o morti.
- **`prizrak --obiettivi`** stampa quelli presi, con data e missione, e quanto manca agli altri. Venti sono nascosti: si vede solo quanti ne restano per categoria.
- **I voli della 1.9.0 contano.** Il primo volo con la 1.10.0 scrive anche gli obiettivi che quelli di prima avevano già meritato.
- **Le regole cambiate non aiutano.** Un volo facilitato dalle opzioni, ripreso da un replay o finito in escalation lascia ore e sortita, nessun obiettivo.
- **Una volta preso, è preso.** Resta anche se una versione futura alza la soglia. Ogni pilota ha i suoi.
- **La ricognizione aspetta il tavolo luminoso.** Finché il rapporto si può cambiare niente è deciso; quando si lascia il debriefing vale quello consegnato.
- **Sono dati, non codice.** Il catalogo è in `data/obiettivi/`, un file di testo per categoria: un obiettivo nuovo è una voce in più, e un errore si ferma dicendo file e riga.

- **Ogni obiettivo ha la sua spilla.** 100 soggetti e 184 spille da 48 × 48 punti, disegnate dal codice sulla palette da 256 colori del gioco. La forma dice la categoria, il metallo del bordo il grado: bronzo, argento, oro, oppure acciaio brunito con un filo d'oro per gli obiettivi singoli. Prima di essere presa, una spilla è un disegno a matita che si colora dal basso.

![Le spille degli obiettivi](docs/immagini/obiettivi/spille_pubblico.png)

*Le spille degli obiettivi, coi venti nascosti coperti.*

![Gli stati di una spilla](docs/immagini/obiettivi/spille_stati.png)

*Una spilla presa, in parte colorata, ancora a matita, e nascosta.*

## La versione 1.9.0: il libretto del pilota

Ogni volo che finisce lascia una riga in un libretto. È il primo passo verso statistiche e obiettivi, e il volo non cambia di un bit; dalla 1.14.0 si sfoglia nel gioco. Insieme arrivano cinque difetti corretti.

- **Una riga per volo**, con più di cento voci possibili: com'è finita, ore di notte e oltre il confine, quanto vi hanno visto e quali radar, quote e velocità, quanto avete emesso, l'atterraggio, ogni arma coi suoi scarti, chi vi ha sparato, la ricognizione, il rifornimento, gli ordini, l'esercizio. Quel che in un volo non aveva senso non è zero: non c'è.
- **Chiudere la finestra in volo non butta più il volo.** Vale come CHIUDI IL VOLO: nastro, esito e riga si salvano, e il teatro va avanti.
- **Niente si conta due volte.** Rivedere un nastro non aggiunge niente; un volo ripreso da un replay ha la sua riga, segnata, e le sue ore stanno a parte.
- **Il tavolo luminoso corregge.** Se il giudizio di una ricognizione cambia dopo il volo, il libretto aggiunge la correzione senza riscrivere la riga.
- **Uno per nome.** Chi vola in più d'uno ha un libretto a testa: `prizrak --pilota "Falco"`. Il nome si può dare dopo, e i voli già fatti restano suoi.
- **È vostro.** Un file di testo in `replay/libretti/`, che si copia, si sposta e si cancella; resta sul vostro computer e sopravvive alle versioni nuove.
- **`prizrak --libretto`** stampa i voli e i totali.

**I difetti corretti.**

- **Il secondo volo di una partita non paga più il primo.** Il conto delle armi, la torretta, il grilletto e perfino l'aereo in acqua dopo un ammaraggio passavano al volo dopo: poteva costare il voto, o finire tutto in quattro secondi.
- **Chi chiude il volo dalla pausa si rivede il nastro intero.** Prima il replay lo dava per diverso e non arrivava alla fine.
- **L'autodifesa vale solo se hanno sparato a voi.** Un missile lanciato contro un altro aereo non basta più. I nastri di prima tengono il loro voto.
- **Un nastro non si perde più per una rotellata.** Ingrandire le colonne MOTORI o ARMI E SAU rendeva illeggibile il nastro intero. Ora si apre, anche quelli già scritti dalla 1.8.0.
- E da un volo ripreso, ESCI DAL GIOCO ora esce.

## La versione 1.8.0: la tela larga

Lo schermo passa da 640 × 480 a **960 × 540**, in 16:9, sempre a 256 colori. Il volo non cambia di un bit.

![Il cockpit a sei colonne, di giorno](docs/immagini/tela_960/cabina_frontale_giorno.png)

- **Si vede di più.** 76° di traverso invece di 64°, nel frontale, nella vista alta e di lato (75° da fuori). Le cose lontane sono anche un poco più grandi: la focale passa da 512 a 614 punti.
- **Sei colonne di strumenti.** Le quattro di prima, identiche punto per punto, e due nuove: **MOTORI** (giri, gas, fuoco, postbruciatore, i cinque serbatoi, idraulica, olio) e **ARMI E SAU** (la sagoma con le stazioni, le baie, i modi dell'autopilota, il canale della radio, l'ora). Mostrano e comandano soltanto quel che il gioco aveva già.
- **L'abitacolo è ridisegnato**: montanti a tubo coi bulloni e il riflesso, il davanzale, l'unità dell'HUD con la manopola zigrinata. Passano tutti fuori dal vetro dell'HUD, che copre gli stessi gradi con quasi una volta e mezza i punti.
- **La finestra** si apre alla scala intera più grande che entra. Dove i pixel interi riempiono poco lo schermo (2560 × 1440) il gioco chiede una volta sola se lo vuoi pieno. Mai stirato: su uno schermo d'altra forma ci sono bande nere.
- **I comandi si sentono.** Il mouse fa scattare pulsanti, leve, manopole e tasti degli MFD, ognuno col suo suono; prima erano muti.
- **Bordi lisci e tubi d'epoca** si calcolano mentre il gioco disegna l'immagine dopo.
- **Più svelto, con il 69 % di punti in più**: un fotogramma costa circa il 60 % del tempo della 1.7.0 (17,7 ms invece di 32,7 bassi su Fulda, sulla macchina di sviluppo).
- **I nastri di prima restano fedeli**, e gli MFD sul tablet ricevono gli stessi byte: l'app non cambia.

| | |
|---|---|
| ![La vista alta di sera](docs/immagini/tela_960/cabina_alta_sera.png) | ![Il cockpit di notte](docs/immagini/tela_960/cabina_frontale_notte.png) |
| La vista alta, di sera: la striscia coi tre display | Di notte, coi quadranti all'ultravioletto |

La carta, il sensore, il pannello completo, le console e i fogli a terra erano ancora quelli di prima, in cornice in mezzo allo schermo: la 1.11.0 ha ricomposto le viste di volo, la 1.12.0 i fogli prima del volo, la 1.13.0 quelli del dopo volo.

## La versione 1.7.0: una misura sola

Il secondo passo verso la tela a 960 × 540. Anche questo non si vede: nessun comando nuovo, nessun pixel cambiato, lo stesso volo.
- **La misura della tela è una riga del codice.** Prima 640 e 480 erano scritti a mano in una ventina di file. Ora ogni schermata ha i suoi rettangoli in un posto solo, che vengono dalla tela o dal foglio che li contiene.
- **Il disegno e il clic usano gli stessi rettangoli.** Nel debriefing e sul tavolo luminoso erano scritti due volte.
- **Una focale sola** per il mondo, l'HUD e la mira del casco.
- **Uno strumento che guarda tutto il gioco**, `tools/verifica_schermate/`: disegna 16 928 immagini, ogni schermata, pagina e vista, con due versioni, e dice quali punti cambiano. Fra la 1.6.1 e la 1.7.0 cambia solo la scritta che dice da quale versione viene un nastro.
- **Una controprova a 960 × 540**, fuori dal gioco: il motore disegnava già ogni schermata sulla tela nuova senza errori di memoria.

## La versione 1.6.1: un blocco del gioco e due scritte

Una correzione. Il volo non cambia, e i nastri della 1.6.0 si aprono.
- **Il gioco non si blocca più sulla carta.** Con l'autopilota in circuito attorno a un punto, il tratteggio del percorso poteva non finire mai di disegnarsi e fermare tutto. Succedeva anche nelle versioni di prima.
- **Le frazioni si leggono.** «½» e «¼» uscivano come «?»: ora sono decimali, «2,5 T» nel debriefing e «×0,5» nella velocità del replay.
- **Il debriefing di un nastro vecchio** non scrive più «REGOLE NON STANDARD:» senza niente dopo.

## La versione 1.6.0: l'azione sul nastro, non il punto

Il primo passo verso la tela a 960 × 540. Chi gioca non vede niente di diverso: nessun comando nuovo, nessun pixel cambiato, lo stesso volo.
- **Il nastro scrive che cosa vuol dire un clic, non dov'era.** Fino alla 1.5.1 un clic era un punto dello schermo: spostando un pannello, un volo registrato sarebbe cambiato. Ora è un'azione: quel tasto, quel comando, quel punto della carta in metri.
- **I nastri di prima restano fedeli.** Il gioco conserva nel codice la geometria del cockpit a 640 × 480 e traduce i loro punti con quella. Non si converte niente.
- **Un volo ripreso da un nastro vecchio resta fedele.** Il nastro nuovo ricorda di quale versione segue le regole; fino alla 1.5.1 non lo ricordava, e rivisto divergeva.
- **Un nastro della 1.6.0** (`PRZRPLYA`) non si apre con le versioni di prima.

## La versione 1.5.1: le piccole incoerenze della ricognizione

Una correzione, senza funzioni nuove. Il volo non cambia.
- **La foto del satellite si legge.** La stampa è più fitta (384 × 384 punti, 768 × 768 per un aeroporto), col contrasto steso, le ombre del Sole di quell'ora e la grana fine: si contano i terrapieni e i mezzi. La risoluzione resta quella vera della fonte, 0,5–2 m: due cose più vicine restano una macchia.
- **Il fascicolo sbaglia in modo credibile.** Dopo la foto possono arrivare mezzi, difese mobili e costruzioni leggere, non i terrapieni di una batteria; un aeroporto non si sposta, ma i suoi elicotteri potevano essere via.
- **Una data sola nel briefing** quando le difese e il fascicolo vengono dalla stessa foto; due righe distinte quando no.
- **Il valore d'una ricognizione** è quello degli EEI anche nel rullo VAL e da riga di comando.
- **Le foto del posto comando** si giudicano con la tabella sovietica, come quelle dei radar accanto.

## La versione 1.5.0: le missioni di ricognizione e «Occhio della Rhön»

La 1.5.0 chiude la parte di missione della ricognizione (tappa 3). La ricognizione diventa **un tipo di missione**, con i suoi compiti e il suo voto:
- l'ordine elenca gli **EEI**, gli elementi d'informazione che il comando vuole, ognuno col suo compito (**rilevare, riconoscere, identificare, contare, ascoltare**) e il peso della sua categoria (nucleari, aeroporti, difese, riserve);
- **il voto viene dal valore dell'informazione** del tavolo luminoso, portato sugli EEI, e dal livello **«visti»**: la parte del valore pieno contro soglie dichiarate (PROPOSTA DI GIOCO). Un'informazione che smentisce il fascicolo vale il doppio;
- **l'identificazione la dichiara il pilota**: una dichiarazione giusta in volo, sulla pagina FASC, vale l'identificazione. Nelle ricognizioni l'assistenza «nome automatico» è **spenta di serie**;
- in guerra fredda farsi **tracciare** è il fallimento: se il centro di controllo NATO tiene una traccia più a lungo di quanto l'ordine ammette, la missione fallisce comunque siano le foto.

**«Occhio della Rhön»** è la prima. Guerra fredda, 3 ottobre 1986, notte senza Luna. Il satellite ha fotografato la batteria I-HAWK di Reiterswiesen undici giorni fa; un agente la dice spostata **800 m a nord-est, nel bosco**. Nel mondo di questa sola missione la batteria è davvero lì, e **due dei sei lanciatori sono esche fredde**. Col «Rakurs» (IR a righe ed ELINT), il serbatoio e due R-73 bisogna ritrovarla, identificarla, contarne i lanciatori, ascoltare il CWAR e il radar della Wasserkuppe, e uscire **senza che il centro vi tenga più di 30 s**. Il motore ha insegnato una cosa: il PAR della batteria vede la coda del Prizrak a lungo, e chi arriva dalla parte sbagliata è tenuto un minuto.

| ![Il briefing di «Occhio della Rhön»](docs/immagini/occhio_della_rhon_briefing.png) | ![Lo schizzo d'agente nel fascicolo](docs/immagini/occhio_della_rhon_schizzo.png) |
|---|---|
| L'ordine speciale № 23 e la carta di lavoro: la batteria dov'era (22.09) e il punto B dello schizzo | Il fascicolo: il satellite «Kobalt» di 11 giorni, con le ombre del pomeriggio, e lo schizzo d'agente con le sue parole |
| ![L'IR a righe sulla batteria, al tavolo](docs/immagini/occhio_della_rhon_tavolo.png) | ![Il debriefing col voto della ricognizione](docs/immagini/occhio_della_rhon_debriefing.png) |
| Al tavolo, l'IR a righe sopra la batteria: quattro marche e un'esca detta esca | Il debriefing: il voto dal valore degli EEI, la traccia tenuta, la dichiarazione che smentisce il satellite |

## La versione 1.4.0: il rientro e il tavolo luminoso

La 1.4.0 è il quarto passo della ricognizione (tappa 3). Dopo il volo il pilota **porta a casa il materiale e lo legge**:
- **il rapporto rapido** dell'equipaggio, un modulo battuto a macchina dove si sceglie da elenchi che cosa si è visto e dove (il bersaglio, la classe, il quadrato della carta, l'ora): se è giusto, è il primo rapporto e porta la sua ora;
- **lo sviluppo**, un salto di 30–60 minuti; il film arriva al laboratorio un'ora dopo l'atterraggio, come nelle esercitazioni sovietiche. Al tavolo l'orologio è fermo: le missioni sono singole;
- **il tavolo luminoso**: le strisce di pellicola, una per sensore (il ФКП, e col «Rakurs» la panoramica, l'obliqua, l'IR a righe e il nastro ELINT); le **lenti** 2×, 4×, 8× e 10× con la scala, che oltre il dettaglio del fotogramma mostrano la grana e non inventano niente; il **lampo** col satellite del fascicolo; il **termico in negativo**; la **marcatura**: un clic e rilevato, riconosciuto (la classe) o identificato (il tipo, dalle sagome del fascicolo), col numero, che dai dieci pezzi ha la tolleranza del 10 % dei manuali. Il fotogramma non impedisce di sbagliare;
- **l'interprete del reggimento**, assistenza dichiarata: marca da solo, conta le esche quando la forma è giusta, non vede sotto le reti, scambia i tipi al limite; in pace è un soldato di leva, in crisi e in guerra un ufficiale (un dato del 1962, dichiarato);
- **il rapporto completo**: la **velina** sul fotogramma con l'intestazione dei manuali («Восковка дешифрирования аэроснимка…», il foglio della carta sovietica e la scala) e lo **schema di ricognizione**, i dati aerei in blu e le altre fonti in marrone;
- **il valore dell'informazione**, al debriefing, voce per voce e marca per marca accanto alla verità e al grado del fotogramma: copertura, qualità, giustezza, peso, nuovo contro noto, tempestività e fattore politico. È una STIMA da tarare e **non entra nel voto né nell'esito** delle missioni di oggi: conterà con le missioni di ricognizione e nella campagna.

Le marche non sono comandi di volo: il nastro non cambia, e il lavoro del tavolo si conserva in un file accanto (`.tav`) che si rilegge rigiocando il nastro.

| ![Il tavolo luminoso con la lente e le marche](docs/immagini/tavolo_luminoso.png) | ![Il valore dell'informazione nel debriefing](docs/immagini/tavolo_valore.png) |
|---|---|
| Il tavolo luminoso: la striscia del ФКП, la lente 10× con la scala e le marche del pilota sopra la batteria di Reiterswiesen | Al debriefing il rullo VAL: il valore voce per voce e ogni marca accanto alla verità, fuori dal voto |
| ![La velina](docs/immagini/tavolo_velina.png) | ![L'interprete del reggimento](docs/immagini/tavolo_interprete.png) |
| La velina d'interpretazione, con l'intestazione dei manuali del 1957 | Le marche dell'interprete del reggimento, in blu: dalla 1.5.1 il BCC è riconosciuto come posto comando, e non più scambiato per un HPI |

## La versione 1.3.0: il fascicolo del bersaglio

La 1.3.0 è il terzo passo della ricognizione (tappa 3). Ogni bersaglio d'attacco ha il suo **fascicolo**, il materiale che il pilota studia prima e porta in cabina (da non confondere con la pagina FASCICOLO del debriefing, che dice i giorni dopo):
- **la carta** 1:50 000 con la croce e la direzione d'arrivo; **la foto del satellite** a pellicola «Kobalt», che il motore disegna com'era il mondo al passaggio, giorni prima, con la luce di quell'ora, le nubi e la grana; **lo schizzo d'agente**; **lo schema** coi pezzi e le misure; **le sagome** del tipo e delle esche note; **le fonti** con età e qualità; **i criteri d'identificazione**; **la luce all'arrivo**;
- **il fascicolo può sbagliare**, dal seme e più spesso in crisi e in guerra: un mobile che al passaggio stava altrove, un'esca presa per il vero, una difesa arrivata dopo, le coordinate sbagliate, lo schizzo superato. Il mondo del volo non cambia: cambia ciò che il fascicolo dice;
- **nel briefing** si sfoglia sul tavolo; **in volo** sta sulla pagina **FASC** dell'MFD sinistro, dove il riferimento si ruota, si scala e si sposta (non si allinea da solo), e sulla pagina **CRITERI** il pilota spunta ciò che ha visto e **dichiara**: è lui, un'esca, non è lui. Nessun automatismo dice «è lui»;
- l'**assistenza «nome automatico»**, accesa di serie nelle missioni di oggi: spenta, torretta e HUD danno solo ciò che la fisica permette, «rilevato» o la classe;
- **al debriefing**, sulla pagina FOTO, il rullo **ID**: ogni dichiarazione accanto alla verità (giusta, sbagliata, esca presa per vera, vero preso per esca, non confermato), la scala del giudizio, il fascicolo svelato errore per errore e i colpi con le regole d'ingaggio, per ora solo registrate.

| ![Il fascicolo nel briefing](docs/immagini/fascicolo_briefing_foto.png) | ![La pagina FASC in volo](docs/immagini/fascicolo_pagina_fasc.png) |
|---|---|
| Il fascicolo di «Porta aperta» sul tavolo: la foto del satellite di otto giorni prima e lo schizzo d'agente | La pagina FASC dell'MFD sinistro: due criteri spuntati e le tre dichiarazioni |
| ![Il rullo ID del debriefing](docs/immagini/fascicolo_debriefing_id.png) | ![La foto del satellite in cabina](docs/immagini/fascicolo_pagina_foto.png) |
| Al debriefing: le dichiarazioni accanto alla verità e il fascicolo svelato | La foto del fascicolo sull'MFD, ruotata e ingrandita a mano |

## La versione 1.2.0: il contenitore «Rakurs»

La 1.2.0 è il secondo passo della ricognizione (tappa 3). Nella baia principale, al posto delle armi, il Prizrak può portare il **contenitore «Rakurs»**: il nome e il contenitore sono inventati, ogni sua parte è una macchina vera della ricognizione sovietica degli anni Ottanta.
- **quattro sensori**: la panoramica dell'AP-402M (800 fotogrammi, 150–2000 m, di giorno), l'obliqua da 1000 mm dell'AFA-42/100 (a destra o a sinistra, 3–15 km di quota, ali livellate), l'IR a righe dello Zima (200–1000 m, anche di notte), l'ELINT del Tangazh, che ascolta i radar e ne dice solo il lato;
- **tre finestrelle** con otturatore: aperte, la firma da sotto sale di due volte e mezzo;
- **la pagina RIC** dell'MFD destro coi suoi tasti: i sensori, il lato dell'obliqua, le finestrelle, e AUTO, che riprende da sé sopra i bersagli del piano;
- **le strisce sulla carta**: dove avete ripreso, larghe quanto il campo a terra, piene se la ripresa è buona, tratteggiate se mosso, luce, foschia o quota la rovinano. Che cosa c'era, si vede al rientro;
- **al debriefing**, sulla pagina FOTO, i fotogrammi del contenitore con la fisica e l'annotazione a margine, e l'**analisi a terra dell'ELINT**: un'ellisse di 10–30 km per una passata, che si stringe con le passate e coi due lati.

| ![La pagina RIC in volo](docs/immagini/rakurs_pagina_ric.png) | ![Le strisce sulla carta](docs/immagini/rakurs_strisce.png) |
|---|---|
| La pagina RIC: panoramica ed ELINT in ripresa, le finestrelle aperte e l'avviso della firma | La striscia della panoramica sulla carta dell'MFD sinistro |
| ![Un fotogramma della panoramica](docs/immagini/rakurs_panoramica.png) | ![L'ELINT al debriefing](docs/immagini/rakurs_elint.png) |
| Un fotogramma della panoramica sopra la batteria, con l'annotazione a margine e la lettura degli oggetti | L'analisi a terra dell'ELINT: le ellissi e dov'erano davvero i radar |

## La versione 1.1.0: il fotoregistratore

La 1.1.0 è il primo passo della ricognizione (tappa 3). Il Prizrak porta a casa un'immagine:
- **il ФКП**, il fotoregistratore dei caccia sovietici del tempo (quello del MiG-29, 1983), che sul Prizrak fotografa lo schermo della torretta: 700 fotogrammi, `K` per uno scatto e tenuto uno al secondo, l'automatico quando la torretta è asservita o agganciata, la raffica a 9 al secondo quando parte un'arma;
- **la fisica dell'immagine**: per ogni fotogramma il dettaglio sul terreno, il mosso nella posa di 1/20 s, la foschia, la luce, il calore al termico, e un grado di leggibilità da 0 a 9;
- **la pagina FOTO del debriefing**: i fotogrammi in fila e, per gli oggetti dentro, che cosa se ne poteva leggere (rilevato, riconosciuto, identificato) accanto a che cos'erano davvero, esche comprese. In volo nessuno vi dice che cosa vale una foto.

![La pagina FOTO del debriefing](docs/immagini/debriefing_foto.png)

## La versione 1.0.0

La 1.0.0 è la *vertical slice* della [visione del progetto](docs/00_VISIONE.md) (§16): un'esperienza completa su Fulda, dalla scelta della missione al debriefing e al replay.

- **Due missioni di riferimento.**
  - **«Porta aperta»:** prima ora della guerra convenzionale. Si accecano i radar di una batteria I-HAWK con le KAB-500L a guida laser.
  - **«Cavalleria a terra»:** un colpo all'alba sugli elicotteri di Sickels, vicino a Fulda, con le regole sui danni collaterali.
- **Altre dodici missioni e diciotto esercizi d'addestramento**, compreso il rifornimento in volo di giorno e di notte.
- **Quattro gradini di conflitto:** guerra fredda, crisi, guerra limitata dentro una zona, guerra convenzionale. Per ciascuno cambiano le regole delle difese, il cielo civile, i voli militari e il voto.
- **Un mondo vivo:**
  - un calendario aereo civile e militare con piani di volo, guasti, ritardi e radio;
  - i quadri radar e i controllori civili;
  - lo schema di difesa NATO (centri, I-HAWK, Patriot, Nike, Gepard, caccia d'allarme), con l'identità delle tracce che arriva alle batterie dalla rete;
  - la catena di comando delle difese del Patto;
  - il disturbo elettronico, le ondate e il fuoco amico al rientro;
  - armi che possono sbagliare bersaglio, e le conseguenze se sbagliano.
- **La qualità dell'avversario:** dall'addestramento ai reparti scelti, con margini presi solo da fonti.
- **Briefing su carta, debriefing a pagine, fascicolo dei giorni dopo, replay fedele** con salti avanti e indietro e ripresa del volo da qualunque punto.
- **Editor delle missioni e partita veloce.**
- **Gli MFD sul tablet Android** (in collaudo): i due display della cabina su un tablet in rete locale, comandati al tocco.

![La cabina coi due MFD](docs/immagini/mfd_tablet.png)

*I due MFD al centro del pannello, gli stessi che arrivano sul tablet: a sinistra la foto del satellite, a destra la torretta.*

## Che cosa viene dopo

Quattro progetti sono scritti. Della tela resta solo la finitura:
- **le statistiche e gli obiettivi** ([docs/17](docs/17_progetto_obiettivi_e_statistiche.md)): il libretto (1.9.0), il catalogo e le spille (1.10.0), il quaderno (1.14.0) e la telemetria (1.15.0) ci sono; il progetto continua;
- **la tela a 960 × 540** ([docs/14](docs/14_progetto_tela_960x540.md)): dopo le azioni sul nastro (1.6.0), la misura unica (1.7.0), la tela larga col cockpit a sei colonne (1.8.0), il resto della cabina (1.11.0), i fogli prima del volo (1.12.0) e quelli dopo (1.13.0), resta la mano del disegnatore: vernici, trame, modelli;
- **la NATO guarda noi** ([docs/15](docs/15_progetto_simmetria_ricognizione.md)): i ricognitori e il satellite che cercano il Prizrak alla sua base, e tre missioni di ricognizione nuove;
- **il mondo popolato** ([docs/16](docs/16_progetto_mondo_popolato.md)): unità aggiunte a lotti attorno alle missioni, senza spostare quelle che ci sono. Le fondamenta e il campione di Eichhof ci sono (1.16.0); le zone delle missioni vengono dopo.

## Il motore

- **C++20 e SDL3**, resa in software su una tela a 256 colori, 960 × 540, col disegno dell'immagine finita su un altro filo.
- **Fisica di volo a sei gradi di libertà** col fly-by-wire, passo fisso di 1/60 s e RK4.
- **Determinismo bit per bit:** il caso viene solo dal seme, e si compila con `-ffp-contract=off`. Un volo si riproduce identico da un nastro che registra solo i comandi; dalla 1.6.0 anche i clic sono azioni, non punti dello schermo.
- **Impronta di riferimento.** Il pilota di prova vola «Porta aperta» a ogni cambiamento; la sua impronta (`6A78DFAAD2A08B30` dalla 0.102.1 alla 1.16.1) e un centinaio di nastri di riferimento (112 alla 1.16.1) devono restare uguali. Ogni comportamento nuovo sta dietro una regola che si spegne per i nastri vecchi.
- **1328 prove automatiche** (doctest), lanciate a fette in parallelo.
- **Gli strumenti che fanno i dati si lanciano senza danno** (`tools/`): senza opzioni confrontano e non scrivono; per scrivere si nomina il file. I modelli già nel mondo sono congelati, e `tools/verifica_strumenti/verifica.sh` prova tutto su una copia.
- **Terreno di 360 × 367 km** a 90 m, dal Copernicus DEM, con la copertura del suolo e gli oggetti del 1986.

## Compilare e giocare

Il progetto si compila su Linux senza installare niente nel sistema. Le dipendenze stanno in `tools/deps/`, fuori da git:
- CMake e Ninja;
- SDL3 3.2.10 dai pacchetti Debian estratti;
- doctest e toml++, già inclusi in `engine/terzi/`.

I passi esatti sono in [`engine/README.md`](engine/README.md#compilazione-senza-sudo).

```bash
engine/costruisci.sh          # compila e lancia le prove
engine/build/prizrak          # il gioco
engine/build/prizrak --libretto   # i voli fatti, coi totali
engine/build/prizrak --obiettivi  # quelli presi, e quanto manca agli altri
engine/build/prizrak --pilota "Falco"   # di chi sono i prossimi voli
engine/build/prizrak --telemetria replay/un_volo.prz --csv   # la telemetria di un nastro, anche in tabella
engine/build/prizrak --versione
```

Col tablet Android:

```bash
./tablet.sh
```

La guida dell'app è in [`android/PrizrakTablet/README.md`](android/PrizrakTablet/README.md).

## Il manuale

[`docs/manuale/`](docs/manuale/README.md) ha tre volumi, in italiano:
1. **Uso:** cabina, armi, nemico, missioni, editor, replay, e l'appendice A con tutti i tasti.
2. **Riferimento:** il motore, le formule, i numeri, ciascuno con la sua natura (dato con fonte, STIMA o PROPOSTA DI GIOCO).
3. **Storia:** che cosa era vero nel 1986 e che cosa è ricostruito o inventato.

La ricerca su cui si appoggia il gioco è in [`docs/ricerca/`](docs/ricerca/): quaranta dossier su teatro, difese, armi, traffico, rifornimento, identificazione e ricognizione, con le fonti e la loro confidenza.

## Come è stato costruito

Prizrak è stato scritto con [Claude Code](https://claude.com/claude-code), a nodi:
- ogni nodo ha istruzioni scritte prima del codice, un sottoagente che lo realizza e una verifica da build pulita dell'orchestratore;
- ogni nodo diventa una versione, da `v0.1.0` a `v1.0.0`; dopo la 1.0.0 ogni nodo è una minore (`v1.1.0` il nodo 105, `v1.2.0` il nodo 106, `v1.3.0` il nodo 107, `v1.4.0` il nodo 108, `v1.5.0` il nodo 109, `v1.6.0` il nodo 110, `v1.7.0` il nodo 111, `v1.8.0` il nodo 112, `v1.9.0` il nodo 117, `v1.10.0` il nodo 118, `v1.11.0` il nodo 113, `v1.12.0` il nodo 114, `v1.13.0` il nodo 115, `v1.14.0` il nodo 120, `v1.15.0` il nodo 121, `v1.16.0` il nodo 122), e una correzione cambia la terza cifra (`v1.5.1`, `v1.16.1`);
- le decisioni dell'utente e lo stato di ogni voce stanno nel [registro](docs/07_progetto_armi_e_balistica.md) e nel [catalogo](docs/09_catalogo_e_percorso.md).

Alcuni lavori sono stati fermati dal filtro di sicurezza dell'API: uno è andato in porto al secondo tentativo, gli altri sono rimasti fuori dal gioco. Sono elencati nel catalogo, voce D89, e nella sezione §4.T.

## Licenze

- **Codice e documenti:** [GPL-3.0](LICENSE).
- **Terze parti incluse:** doctest e toml++ (MIT), nelle loro cartelle in `engine/terzi/`.
- **Suoni:** originali da Freesound in CC0, più alcuni sintetici del gioco. Autori e pagine sono in [`data/suoni/CREDITI.md`](data/suoni/CREDITI.md).
- **Voci della radio:** modelli Piper in CC0 e CC-BY 4.0. Gli autori sono in [`data/voci/CREDITI.md`](data/voci/CREDITI.md).
- **Musica:** scritta e sintetizzata per il gioco ([`data/musica/CREDITI.md`](data/musica/CREDITI.md)).
- **Terreno:** Copernicus DEM GLO-90, © DLR e Airbus, fornito nell'ambito del programma Copernicus; uso libero con attribuzione.
- **Altri dati geografici:** le fonti sono citate nei dati e nei dossier.

Prizrak è un gioco. L'aereo, i personaggi e le missioni sono inventati; i sistemi d'arma e le difese sono descritti al livello di un simulatore di gioco, da fonti aperte, senza dati riservati né procedure operative.
