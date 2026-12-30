# Capitolo 15 — Il replay

*Stato: nel gioco il nastro dei comandi, il file, la vista divina con fasci, bolle di scoperta e lobi della firma, la linea
temporale, velocità e salti, il cockpit e la vista esterna nel replay, la ripresa del volo da un istante (nodo 8 del motore,
versione 0.8.1, 4/11/2026); concept il resto: camera libera, camere sui mezzi, segnalibri, statistiche, codice partita. Dalla 0.96.0 la striscia della radio
(§15.4); dalla revisione del 12/12/2026 la scheda della missione letta in memoria dal nastro (§15.1). Riletto contro la 0.104.0. Dalla 1.6.0 il nastro scrive
che cosa vuol dire un clic, non dov'era (§15.4, §15.5). Dalla 1.9.0 il volo chiuso con la finestra si salva (§15.1), quello chiuso dalla pausa si rivede fino in fondo (§15.6) e ogni volo lascia una riga nel **libretto** (§15.8), che dalla 1.14.0 si sfoglia nel gioco con gli obiettivi (§15.9).
Riferimenti: visione §5.4 e §10.4, concept 02 §4.5, dossier 06.*

Il replay è il modo per capire perché vi hanno visti, o perché non vi hanno visti. Non è un filmato: è **lo stesso volo
rifatto**, dalla stessa simulazione, con gli stessi comandi. Per questo potete guardarlo da dove volete, anche da dove in volo
non potevate guardare.

## 15.1 Come si apre

Quando la scheda è inclusa nel nastro, ogni replay ne conserva la propria copia in memoria. Se tornate indietro e riprendete il volo, il nuovo nastro conserva quella stessa scheda. Scegliendo una nuova missione userete invece il suo foglio.

- **Dal debriefing:** `R` rivede il volo appena finito. `Esc` torna al debriefing.
- **Da un file:** a ogni fine missione il gioco salva il nastro in `replay/`, col nome della missione, la data e l'ora, per
  esempio `replay/porta_aperta_20261104_153012.prz`. Lo si riapre così:

```bash
engine/build/prizrak --replay replay/porta_aperta_20261104_153012.prz
```

Il nastro si salva quando la missione finisce.

**Se chiudete il gioco in volo** (*dalla 1.9.0*; prima quel volo andava perso). Chiudere la finestra, o scegliere ESCI DAL GIOCO dalla pausa, vale come **CHIUDI IL VOLO**: la missione finisce lì, *interrotta*,
col suo esito e il suo voto. Il nastro e la riga del libretto si salvano, e il teatro va avanti come sempre. Il debriefing non si apre: per rivedere quel volo c'è il nastro.
- Vale anche in pausa, con le opzioni aperte dalla pausa, e per un volo ripreso da un replay (§15.5), dove fino alla 1.8.0 ESCI DAL GIOCO non faceva niente.
- **Se una fine sta già arrivando** (siete stati abbattuti, o scendete col paracadute) il gioco la aspetta, a tutta velocità e per non più di tre secondi. Se non basta, come quando vi siete lanciati da molto in
  alto, si chiude lo stesso, e quel volo è perso.
- **`F11`** (il banco di prova) butta ancora il volo in corso.

All'apertura compare per un momento **ANALISI DEL NASTRO**: il gioco rifà tutto il volo a tutta velocità, senza disegnarlo, per
costruire la linea temporale e controllare che il volo torni. Un volo di 7 minuti richiede qualche secondo: poco meno di 2 su una macchina scarica, fino a 10 su una carica (volume 2, §E6.6).

## 15.2 La vista divina (`F4`)

È la vista dall'alto, al buio. In alto l'ora della missione, i secondi sul totale e la velocità.

![La vista divina](../../immagini/tela_960/divina.png)

*Dalla 1.13.0* i nomi non si coprono: quello che non ci sta accanto al suo segno si sposta, con un filo che lo riporta lì. Le strisce dei radar sono lunghe quanto la linea del tempo che hanno sotto.

**Sulla carta:**

- il **fascio** di ogni radar di scoperta, verde, che gira col suo ritmo vero; il TPS-43E è lento, il PAR è veloce;
- il **filo rosso** di un illuminatore dal radar all'aereo, finché lo illumina;
- la **bolla di scoperta** di ogni radar, spiegata sotto;
- la rotta prevista tratteggiata, la **scia** volata fin lì in ambra chiaro, una **X rossa** dove un radar vi ha scoperti;
- un filo sottile dal radar all'aereo a ogni passaggio del fascio, con la Pd di quel passaggio se è il radar scelto;
- i missili in volo (quadratini rossi), le bombe (quadratini vuoti), gli impatti (gialli);
- il Prizrak, una freccia bianca sulla prua, dentro i **lobi della firma** in turchese;
- i **voli civili** dove sono davvero, un punto grigio, e il **quadro del centro** (*nodo 49*): un quadratino per traccia, verde con un nome, giallo finché la si sta guardando, rosso se è ignota. In alto nel pannello, quante tracce ha ogni centro, anche della RDT e sovietici, e quante ignote dalla parte loro. Con `--segui` si leggono i nominativi.

**La bolla di scoperta** risponde a questa domanda: *se il Prizrak fosse lì, adesso, alla stessa quota, con la stessa prua, la
stessa velocità e le stesse baie, questo radar avrebbe almeno il 50% di probabilità di vederlo a ogni passaggio?* Dentro il
contorno sì, fuori no. Non è un cerchio, e la sua forma è la lezione:

- **le punte e i rientri** sono i lobi della firma: dove mostrereste il fianco la bolla si allunga, dove mostrereste il muso
  si stringe;
- **i tagli verso il radar** sono il **notch** Doppler: nelle direzioni in cui volereste di traverso rispetto al radar, la velocità
  radiale scende sotto la soglia del filtro e il radar non vi vede;
- **i lembi tagliati netti** sono il terreno: dietro il crinale, a quella quota, siete nascosti. Scendendo, la bolla si
  ritira dietro le colline; salendo, si apre di colpo;
- **il buco attorno al radar** sono i suoi limiti di elevazione. Sopra di lui c'è il cono di silenzio: a 4 km di quota un radar che guarda fino a 30° non vi vede entro 7 km. Se volate più bassi di lui, su un crinale, il limite basso apre un buco ancora più largo: un radar a 950 m che scende di 1° non vede un aereo a 550 m entro 23 km. Lì il pannello dice NASCOSTO;
- **il settore**, per i radar che non girano a 360°.

Il radar scelto ha la bolla piena, a retino; gli altri solo il contorno, rosso se hanno la vostra traccia. Si sceglie con `M`, o
con un clic sul radar, sulla carta o nel pannello. La bolla usa la stessa fisica del passaggio vero (capitolo 6): viene dagli
stessi numeri, non è un disegno a parte. Per ogni direzione mostra il primo tratto visibile, andando dal radar verso fuori: se oltre
un crinale ce n'è un altro, sulla carta non compare, e nemmeno una fessura più stretta dei 5° fra una direzione e l'altra.

**I lobi** mostrano la σ come la vede il radar scelto, nella sua banda e dalla sua elevazione: scala logaritmica, da 0,01 m² vicino
al centro a circa 40 m² sul bordo. La tacca ambra indica la direzione di quel radar. Se la tacca cade su una punta, in quel momento
state mostrando il lato sbagliato.

**A destra**, per ogni radar:

| Riga | Che cosa dice |
|---|---|
| Spia e nome | rossa se ha la traccia, spenta se è fuori uso |
| A destra del nome | adesso: la Pd di un passaggio, o NASCOSTO (terreno, orizzonte, elevazione), NOTCH, SPENTO |
| La barra | la probabilità d'avervi visto **almeno una volta** fin qui: 1 − Π(1 − Pd) su tutti i passaggi. Sale a ogni giro d'antenna e non scende mai |
| Sotto | quanti passaggi, quante scoperte vere, la distanza, la σ verso quel radar |

La barra è una probabilità, le scoperte sono ciò che è successo davvero con le estrazioni di quel volo: si può avere la barra al
60% senza nessuna scoperta. Avete avuto fortuna, e il replay ve lo dice.

## 15.3 La linea temporale

In basso, da sinistra a destra tutto il volo. La riga bianca è dove siete, sopra c'è l'ultimo evento accaduto.

- **Le tacche in alto** sono gli eventi: **più alte quanto più sono gravi**, e per colore come nel debriefing (§12.5). Bianco i punti di rotta, ambra scoperte e perdite di traccia, verde le armi
  del Prizrak (sganci, impatti, laser e, dalla 0.77, i suoi lanci: «LANCIO Kh-58 N. 1 · …» e i «LANCIO NEGATO»; fino alla 0.76 ogni riga che cominciava per «LANCIO» contava come minaccia), rosso i missili nemici («LANCIO MIM-23B DA …», gli scoppi), giallo i danni, turchese caccia e radio.
- **Le strisce** sono una per radar: scure dove il fascio è passato senza speranza, ambra sempre più chiara al crescere della
  Pd, **rosse dove vi ha scoperti**. Si vede a colpo d'occhio chi vi ha visti e quando.
- **La figurina**: quando passa un evento grave, in basso a sinistra sulla carta compare per sei secondi la sua scena o la sua icona, col nome.
- Un clic sulla linea temporale porta a quell'istante.

Per tornare indietro il gioco rifà il volo da capo (**RICERCA SUL NASTRO**, al massimo un paio
di secondi); andare avanti è più rapido.

| Tasto | Nel replay |
|---|---|
| `Spazio` | pausa; a nastro finito, ricomincia |
| Freccia a destra, a sinistra | evento dopo, evento prima (si arriva 2 s prima, per vederlo accadere) |
| Freccia su, giù | più veloce, più lento: 0,25, 0,5, 1, 2, 4, 8, 16 volte (in alto: «×0,5») |
| `G` | la carta segue il Prizrak (100 m per pixel), o torna su tutta la zona. Nel cockpit: la vista del pilota |
| `M`, clic su un radar | sceglie il radar |
| `F4` | vista divina |
| `F1`–`F3`, `F5`–`F9` | cockpit e vista esterna, come in volo |
| `R` | riprende il volo da qui (§15.5) |
| `Esc` | esce: al debriefing, o dal programma se il replay è stato aperto da un file |

## 15.4 Il cockpit nel replay

Con `F1`, `F2`, `F3`, `F5`–`F9` guardate il volo da quella vista, con tutti gli strumenti, gli MFD e le pagine come li teneva il
pilota. La carta `F3` però mostra sempre tutto il teatro. Guardare altrove non cambia il volo: i clic del pilota valgono nella vista in cui li ha fatti. Con `G` seguite
proprio la vista del pilota, con i suoi cambi e i suoi ingrandimenti.

**Che cosa resta di un clic** (*dalla 1.6.0*). Il nastro scrive **che cosa avete fatto** (quale tasto dell'MFD, quale comando del pannello e in che verso, quale punto della
carta, in metri), non dove stava il puntatore. Se in una versione futura un pannello cambia posto, il vostro volo si rivede uguale. Un clic che non prende niente non lascia traccia.
I nastri fino alla 1.5.1 hanno ancora i punti dello schermo: il gioco sa com'era fatto il cockpit di allora, e ogni clic cade sul comando che stava lì
(alla 0.83.1 alcuni comandi dei pannelli avevano già cambiato posto: capitolo 2, §2.9.1). Non c'è niente da convertire.

**La striscia della radio** (*dalla 0.96.0*, D80, solo disegno). Le ultime frasi sentite alla radio, in alto, stanno ora **sotto** la barra del replay, che è alta 16 punti. Fino alla 0.95 la barra le copriva.

## 15.5 Riprendere da un istante

`R` rientra in volo **da quell'istante**: da lì i comandi sono vostri, e la missione va avanti come una missione vera, con la sua
fine, il suo debriefing e il suo voto. Serve per riprovare: tornate 30 secondi prima di quel crinale e passatelo meglio.

Il nastro nuovo contiene il volo vecchio fino a quel punto e il vostro da lì in poi, e si salva a fine missione come tutti gli altri.
Il file da cui siete partiti non cambia.

**Da un nastro vecchio** (*dalla 1.6.0*). Il volo ripreso tiene le regole della versione del nastro da cui viene, anche dopo che avete preso i comandi: è lo stesso mondo, da cima a fondo. I pannelli su cui
cliccate sono quelli di oggi. Il nastro nuovo ricorda di quale versione sono le regole, e si rivede fedele dall'inizio. Fino alla 1.5.1 non lo ricordava, e un volo ripreso da un nastro di
un'altra versione, rivisto, divergeva.

## 15.6 Il nastro è fedele?

Il file contiene i comandi di ogni passo, mai gli stati. Ogni 10 secondi di volo porta anche un'impronta dello stato della
simulazione. All'analisi il gioco le confronta tutte, e in alto a destra dice che cosa ha trovato:

| Scritta | Significato |
|---|---|
| NASTRO FEDELE | tutte le impronte tornano: è lo stesso volo, bit per bit |
| DIVERGE A 11:23:10 | da quell'ora in poi state vedendo un volo diverso da quello registrato |
| ALTRI DATI, STESSO VOLO | il nastro viene da dati diversi (radar, terreno, armi, mondo, strade, voli…), ma le impronte tornano tutte. Dalla 0.73.1 l'impronta dei dati conta anche il mondo, la carta e il traffico aereo; un nastro di prima si confronta con l'impronta calcolata come allora |
| ALTRA VERSIONE, STESSO VOLO | il nastro viene da un'altra versione del gioco, ma le impronte tornano tutte |

Le impronte si controllano tutte all'analisi, all'apertura: la scritta vale per tutto il nastro. Fuori dalla vista divina, se il nastro è fedele, al suo posto c'è «F4 VISTA DIVINA · G IL PILOTA».

Un nastro scritto da una versione più vecchia può divergere: è normale finché il motore cambia. La versione è scritta in alto a sinistra.

Il brandeggio è registrato come comando finale (concept 02 §4.5): un volo fatto col mouse si rivede uguale da chi usa il tastierino e
altre regolazioni. Lo stesso vale per il file di un altro giocatore: basta avere gli stessi dati. Un file rovinato non si apre, e il
messaggio dice perché.

I nastri fino alla versione 0.48 si rivedono senza traffico nei radar: è come erano stati volati, e restano fedeli. Il debriefing lo segnala come regola non standard.

I nastri fino alla 0.54 si rivedono in guerra aperta, com'erano stati volati (§12.1.1).

Allo stesso modo, quel che è cambiato dopo si spegne per i nastri di prima, e non si scrive sul nastro: il carrello lungo
(prima della 0.70), l'E-3 col suo radar (prima della 0.72), i comandi del cockpit collegati (prima della 0.72.4), e le
correzioni della 0.72.6: le luci di navigazione viste dai civili, i radar veri degli F-4, la deriva che cambia con la
sortita, l'RSBN che emette; della 0.72.7 la firma sul bordo fra due settori di una configurazione (capitolo 5); e della
0.73 la balistica comune: le bombe cadono con l'aria e il vento del giorno e lasciano l'aereo più piano (capitolo 9).
Così i nastri vecchi restano fedeli.

**Il passo dei nastri di prima della 0.72.7.** Fino alla 0.72.6 il gioco in finestra calcolava ogni passo con 0,016667 s
invece di 1/60 esatto, come facevano le prove e il pilota di prova: un nastro registrato giocando tornava solo in
finestra. Dalla 0.72.7 tutti vanno a 1/60. Il nastro non dice con che passo è nato, e allora l'analisi prova prima
1/60 e, se le impronte non tornano, rilegge il nastro col passo di allora: ve ne accorgete solo perché l'analisi dura il
doppio. Se non torna con nessuno dei due, il nastro diverge come prima (volume 2, capitolo A1, §A1.3.8).

**Nastri fatti col traffico prima della 0.52.** I nastri delle versioni dalla 0.48 alla 0.51 si aprono, ma possono risultare non fedeli: ora i voli vicini reagiscono e seguono altre rotte a terra, quindi il mondo non è più lo stesso di quando sono stati registrati.

**Tre difetti corretti nella 1.9.0.** Fino alla 1.8.0 un volo chiuso con **CHIUDI IL VOLO** dalla pausa lasciava un nastro che il replay dava per diverso e che non arrivava alla fine: la chiusura non era scritta. E il secondo volo
della stessa partita si portava dietro qualcosa del primo: il conto delle armi, che poteva costare al voto un'arma sganciata nel volo di prima; la torretta e il grilletto com'erano; dopo un ammaraggio, l'aereo già in acqua, e il
volo finiva dopo quattro secondi. Succedeva anche rivedendo più volte lo stesso volo di guerra, che ogni volta contava un aereo abbattuto in più. Ora ogni volo parte da zero. I nastri di allora restano come sono.
Infine, alla 1.8.0 bastava ingrandire con la rotellina la colonna MOTORI o quella ARMI E SAU perché il nastro di quel volo non si aprisse più: ora si apre, compresi quelli già salvati.

## 15.7 Quanto pesa

Si scrivono solo i passi in cui i comandi cambiano. Da tastiera sono pochi byte per ogni tasto premuto o lasciato; con una cloche
analogica, che cambia di continuo, è di più: il volo di prova di 7 minuti, con la cloche che si muove quasi a ogni passo, pesa 345 kB.

Un clic pesa poco di più di prima: da 1 a circa 30 byte, secondo che cosa fa. In compenso quelli a vuoto non pesano niente. «Porta aperta» del pilota di prova, che non clicca, passa da
388 607 a 388 608 byte.

Un nastro della 1.6.0 non si apre con una versione di prima.

## 15.8 Il libretto del pilota (*versione 1.9.0; nel gioco dalla 1.14.0*)

Ogni volo che finisce lascia una riga nel libretto di chi vola: missioni, esercizi, volo libero, partite veloci e missioni dell'editor. Dalla 1.14.0 si sfoglia nel gioco, come un quaderno aperto sul tavolo. I voli fatti prima
della 1.9.0 non ci sono.

**Come si apre.** `L`, o la voce LIBRETTO in fondo alla scheda degli ordini; `L` anche dal debriefing. `L` lo richiude e vi riporta dov'eravate; `Esc` torna indietro d'un passo. In volo `L` resta il laser, e il quaderno non c'è. Finché il
gioco è aperto, il quaderno ricorda la pagina a cui eravate.

**Come si usa.** Tutto con la tastiera o tutto col mouse; in fondo ci sono i tasti della pagina.

| Tasto | Che cosa fa |
|---|---|
| `1`, `2`, `3`, `4` | le linguette LIBRETTO, STATISTICHE, TELEMETRIA (§15.8.1), OBIETTIVI |
| Frecce | scelgono; la scelta ha una cornice a matita rossa |
| `Invio`, o un clic | apre quello che è scelto: la scheda di una sortita, le sortite di un numero, la sortita di un obiettivo |
| `PagSu`, `PagGiù` | il foglio, la categoria, o una pagina d'elenco; anche la rotella fa scorrere gli elenchi |
| `5` | nelle statistiche quali sortite contano; negli obiettivi quali si vedono |
| `6` | PERSONALI o TUTTI I LIBRETTI |
| `0` | il titolare: di chi è il libretto |
| `R` | rivede il nastro della sortita scelta, se c'è ancora; alla fine si torna qui |
| `Esc`; `L` | indietro d'un passo; chiude il quaderno |

![Il libretto nel gioco](../../immagini/quaderno/libretto.png)

*Le figure di questo capitolo vengono da libretti d'esempio: li hanno volati i piloti di prova del gioco, non una persona.*

**A sinistra** il titolare, le ore per condizione (di giorno, di notte, oltre il confine, basso, in traccia) divise fra missioni, esercizi e volo libero, i conti, e durata e voto delle ultime venti sortite. **A destra** il registro intero, dalla più
recente: data, missione, durata, esito, voto, negabilità, tempo in traccia. I segni: `A` regole di volo cambiate, `R` ripreso da un replay, `T` passato dal tavolo luminoso; una stella se quel volo ha dato un obiettivo.

**La scheda di una sortita** (`Invio` su una riga) dice tutto quello che la riga registra; da lì `3` apre la sua telemetria e `R` il suo replay. **«—» non è zero**: vuol dire che quel volo non lo dice, perché lì non aveva senso.

![La scheda di una sortita](../../immagini/quaderno/scheda.png)

**Le statistiche** sono tre fogli, quattro se i libretti sono più d'uno.

| Foglio | Che cosa c'è |
|---|---|
| **VOLO E MEZZO** | ore, distanze, quote, velocità, carico, ritorni, rifornimento; a destra le macchine del reparto |
| **MISSIONI** | per ogni ordine quante volte, l'esito, il voto e la negabilità migliori; a destra tutte le prove di quella scelta |
| **ARMI E AVVERSARI** | per ogni arma quante lasciate, quante a segno, lo scarto mediano e il migliore; cannone e contromisure; i radar che vi hanno tenuti e quanto vicino ci siete passati senza essere visti; chi vi ha sparato; negabilità, e quanto vi hanno visto |
| **PILOTI** | gli stessi numeri, un libretto accanto all'altro |

![Armi e avversari](../../immagini/quaderno/statistiche.png)

- **Ogni numero porta alle sue sortite**: `Invio` o un clic aprono l'elenco dei voli che lo fanno, e da lì la scheda di ognuno. L'elenco dice anche quanti voli quel numero non lo registrano, e quanti restano fuori dal conto: per esempio il carico massimo non guarda i voli in cui l'aereo è andato perso, perché ci sarebbe dentro l'urto.
- `5` sceglie quali sortite contano: tutte, quelle di una situazione, l'addestramento, quelle con le regole cambiate. I voli ripresi da un replay non entrano mai: hanno due righe a parte nel libretto.
- `6` passa da un libretto alla **somma di tutti quelli di questo computer**. Non c'è rete.
- **Le macchine sono del reparto, non del pilota**: quattro, le stesse per tutti, come la guerra. Con un altro libretto cambiano solo le sortite e le ore scritte accanto.
- Le vittorie aeree e i mezzi distrutti stanno in fondo, in piccolo. I civili colpiti si scrivono sempre.

**Il titolare** (`0`). L'elenco dei libretti di questo computer, con sortite e ore: se ne sceglie uno, se ne comincia uno nuovo, si scrive o si cambia il nome. Al più 24 lettere, di qualunque alfabeto; se il nome non va bene il quaderno dice perché. La prima volta che
aprite un libretto senza nome il nome si chiede, e si può lasciare vuoto. Si cambia pilota solo a terra; un volo appena finito, e il suo tavolo luminoso, restano di chi ha volato.

![Il titolare](../../immagini/quaderno/titolare.png)

**Un volo col tavolo luminoso ancora da chiudere** (capitolo 8) sta nel registro, ma senza esito, voto e obiettivi, e non entra nei conti: lo decide il vostro rapporto.

**Che cosa c'è in una riga.** Data e ora, missione, situazione e avversario; com'è finita, esito, voto, negabilità; durata, notte, tempo oltre il confine e in traccia, e di quale tipo di radar; quote, velocità,
quanto siete stati bassi, quanto avete emesso; com'è andato l'atterraggio; per ogni arma quante sganciate, quante a segno e di quanto hanno sbagliato; cannone, contromisure, chi vi ha sparato; ricognizione e tavolo
luminoso; rifornimento; ordini in volo e segnali; il voto dell'esercizio; il nome del nastro. L'elenco intero, con la fonte di ogni voce, è nel volume 2, capitolo E6, §E6.3.10. **Una voce che manca non vuol dire
zero**: vuol dire che in quel volo non aveva senso. Un volo senza il Rakurs non dice «nessuna striscia buona», non dice niente.

**Che cosa non conta due volte.** Rivedere un nastro non aggiunge niente. **Riprendere** il volo da un replay (§15.5) sì: è un volo nuovo, segnato come ripreso, e le sue ore stanno a parte. I voli con le regole
cambiate dalle opzioni ci sono, e sono segnati.

**Il tavolo luminoso** (capitolo 8). La riga si scrive appena il volo finisce, prima che guardiate le foto. Se poi al tavolo il giudizio cambia, il gioco ne aggiunge una seconda con quel che è cambiato, e nei totali
vale quella.

**A gioco chiuso.** Il libretto è un file di testo in `replay/libretti/`.

```bash
engine/build/prizrak --libretto
engine/build/prizrak --libretto copia_del_libretto.txt
```

Stampa i voli, uno per riga, e i totali: ore di giorno, di notte e oltre il confine, esiti, voti, per genere e per missione. Non apre il gioco e non scrive niente. Il file è testo, e si legge anche con un editor.

**Un libretto per nome.** Se in casa si vola in più d'uno, ognuno può avere il suo. Si sceglie nel quaderno, o a gioco chiuso:

```bash
engine/build/prizrak --pilota "Falco"
```

- **Il nome è facoltativo e può arrivare dopo.** Il primo volo comincia il libretto `001`, senza nome. Quando un nome glielo date, i voli già fatti restano suoi.
- Se quel nome c'è già, il gioco torna a quel libretto, e i voli dopo vanno lì. Maiuscole e minuscole non contano: «Falco» e «FALCO» sono lo stesso pilota. Se non c'è, e quello in uso ha già un nome, ne comincia un altro: `002`, `003`…
- Al più 24 lettere, di qualunque alfabeto, spazi compresi; non serve che sia il nome vero. Il gioco dice che cosa ha fatto; se il nome non va bene dice perché, e non cambia niente.
- `--libretto` stampa quello in uso, e sotto l'elenco degli altri con sortite e ore.

Un volo è di chi era in uso **al decollo**. Il teatro, le opzioni e i nastri restano in comune: la guerra è una sola.

**Copiarlo, spostarlo, cancellarlo.** È un file per pilota, col nome scritto dentro: si copia dove volete, si rimette in `replay/libretti/`, si cancella per ricominciare da zero. Non cambiategli il numero: è così che il gioco ricorda qual è in uso. Una **guerra nuova** (capitolo 12) e una versione nuova del gioco non lo
toccano. Resta sul vostro computer: il gioco non lo manda a nessuno, e dentro non ci sono cartelle né il nome dell'utente del sistema.

**Se qualcosa va storto.** Il gioco aggiunge righe in fondo e non riscrive mai quelle che ci sono: un guasto a metà scrittura costa al più l'ultima, che viene saltata e segnalata. Se il disco è pieno o la cartella è in
sola lettura, il debriefing si apre lo stesso e la riga manca. Un libretto di una versione futura si legge per quel che si capisce, ma non ci si scrive.

### 15.8.1 La telemetria di una sortita (*dalla 1.15.0*)

Com'è andato davvero un volo, secondo per secondo, anche mesi dopo: a che quota eravate quando vi hanno agganciati, quanto avete tirato in virata, dove è finito il carburante. E due voli della stessa missione, uno sull'altro.

**Come si apre.** `3` nel quaderno: mostra l'ultima sortita che ha la sua telemetria. Oppure `3`, o il bottone, sulla scheda di una sortita. `Invio` sceglie un'altra sortita senza uscire: accanto all'elenco c'è il profilo di quella evidenziata. Il quaderno ricorda la sortita, il foglio e il punto a cui eravate.

![La telemetria di una sortita, foglio VOLO](../../immagini/quaderno/telemetria_volo.png)

I grafici stanno su una strisciata sola, stesa sulle due pagine. A destra ci sono i valori al cursore e, sotto, il minimo, il massimo e la media **del tratto che si vede**. Tutti i fogli hanno lo stesso asse del tempo e lo stesso cursore: cambiando foglio resta dov'era.

| Foglio (`PagSu`, `PagGiù`) | Che cosa c'è |
|---|---|
| **VOLO** | quota, col suolo sotto; altezza sul suolo; velocità indicata; carico. In fondo tre strisce: quando eravate IN TRACCIA, quando un radar di tiro vi illuminava, quando la Beryoza sentiva qualcuno |
| **ASSETTO** | incidenza (dai 60 km/h in su: più piano è solo il vento sull'aereo fermo), rollio, beccheggio, prua, variometro, Mach |
| **MOTORI** | giri, postbruciatore, carburante, e quanto ne è uscito nei sessanta secondi prima. Nel primo minuto quel numero non c'è |
| **ESPOSIZIONE** | una striscia per ogni radar che vi ha avuti: da quando a quando, e il totale. Il filo nero in cima dice quando vi teneva sotto tiro. Se i radar sono troppi per un foglio, `7` mostra gli altri; se sono pochi, sotto ci sono l'altezza sul suolo e quanti radar sentiva la Beryoza |
| **ROTTA** | la carta con la rotta volata, i minuti segnati (uno per uno, o ogni 2, 5 o 10 nei tratti lunghi), e dove eravate al cursore. Se il volo attraversa il teatro da nord a sud la carta si stende intera, più stretta |

**Leggerla.**

- `←` `→` spostano il cursore d'un secondo; tenute, corre. `↑` `↓` saltano da un evento all'altro: decollo, confine, sganci, prima traccia di ogni radar, ritorno a terra. Col mouse: un clic, o trascinando.
- La **rotella**, `=` e `-` ingrandiscono il tempo; `,` e `.` lo scorrono; `G` torna a tutto il volo. La striscia in fondo mostra sempre il volo intero e quale pezzo state guardando.
- Fra un campione e l'altro c'è un secondo: quello che dura meno può mancare. Sono gli stessi campioni della riga del libretto, e i massimi tornano. Quello che c'è, invece, si vede sempre, anche con un'ora di volo sullo schermo: un picco di un secondo non sparisce.
- «—» vuol dire che il dato non c'è, non che è zero. Un «>» o un «<» davanti a un numero: il valore vero era oltre quello che il file può scrivere.

**Confrontare due voli** (`C`). Si sceglie dall'elenco: in cima le sortite della stessa missione, poi le altre, anche di un altro pilota di questo computer. La prima è la linea rossa piena, la seconda quella blu **tratteggiata**. A destra i due valori e la loro differenza, la seconda meno la prima.

![Due sortite a confronto](../../immagini/quaderno/telemetria_confronto.png)

Le due partono allineate al **decollo**, o all'inizio se la missione comincia già in volo; `5` sceglie un altro momento che hanno tutte e due: il confine, il primo sgancio, la prima traccia, il ritorno a terra. Le scale sono le stesse per tutte e due. `6` le scambia, `C` toglie il confronto. Sul foglio ROTTA ci sono le due tracce.

![Le due rotte sulla carta](../../immagini/quaderno/telemetria_rotta.png)

**Al replay da quell'istante** (`R`). Il nastro si apre fermo al secondo del cursore; `Esc` vi riporta qui, allo stesso foglio e allo stesso punto. Ci vuole il nastro.

**In un foglio di calcolo** (`E`). Il gioco scrive un file `.csv` accanto al nastro, in `replay/`, e in fondo alla pagina dice dove. Una riga per secondo, con le unità nell'intestazione; dopo una riga vuota gli eventi e i tratti in traccia, con l'inizio, la fine e la durata. Le colonne sono separate da punto e virgola e i decimali hanno la virgola: LibreOffice ed Excel in italiano lo aprono così com'è. Se lo aprite in inglese, dite al programma che il separatore è `;` e il decimale `,`.

**I voli di prima.** Il file con la telemetria nasce con la 1.15.0, accanto al nastro, con lo stesso nome e l'estensione `.tel`. Un volo più vecchio non ce l'ha: se il nastro c'è ancora, il quaderno offre di **rifarla**, rigiocandolo senza mostrarlo. C'è una barra, e `Esc` smette quando volete. Per un volo di otto minuti ci vuole circa mezzo minuto, per uno di tre quarti d'ora qualche minuto. Lo stesso vale se il file è rovinato. Senza il nastro resta la scheda della sortita.

- Il `.tel` è solo una copia comoda. Si può cancellare: il libretto, i voti e gli obiettivi non lo guardano mai.
- **Un volo col tavolo luminoso ancora aperto** non ha telemetria finché non consegnate il rapporto: direbbe chi vi ha visti prima di voi.

A gioco chiuso, `--telemetria` la rifà da un nastro; con `--csv` scrive anche la tabella, con `--in` in un'altra cartella:

```bash
engine/build/prizrak --telemetria replay/porta_aperta_20261230_210000.prz --csv
```

## 15.9 Gli obiettivi (*versione 1.10.0*)

Il gioco tiene 184 obiettivi: 42 serie in tre gradi, bronzo, argento e oro, e 58 singoli. Premiano **come** volate: non farsi vedere, non lasciare prove, portare a casa le informazioni, l'aereo e le armi. Nessuno conta gli
aerei abbattuti, i mezzi distrutti o i morti. I loro numeri sono una proposta di gioco e potranno cambiare; quello che avete preso resta vostro.

**Dove si vedono** (*dalla 1.14.0*). Nella pagina OBIETTIVI del quaderno (`4`) (§15.8), e sul tavolo del debriefing quando ne prendete uno.

![La pagina degli obiettivi](../../immagini/quaderno/obiettivi.png)

A sinistra le categorie, in mezzo le spille, a destra la scheda di quella scelta: la condizione intera, i gradi con la data e la sortita, a che punto siete. Se un volo recente non è bastato, dice **quale condizione mancava, coi numeri di quel volo**. `4` gira fra tutti, presi, da prendere
e **i più vicini**; `Invio` su una spilla presa apre la sortita che l'ha data. Con TUTTI I LIBRETTI si vede quanti piloti ce l'hanno.

**Al debriefing** i nuovi si posano come **cartoncini** sul tavolo, accanto al sommario, col rumore della carta: la spilla, il nome, che cosa chiedeva. Al più tre, uno dopo l'altro, poi «E ALTRI 2». Non chiedono niente: un clic, o `L`, porta alla spilla. Se non ce ne sono, lì c'è il libretto
chiuso, con una riga su quel volo. Dopo una ricognizione vengono dopo il tavolo luminoso.

![I cartoncini al debriefing](../../immagini/quaderno/cartoncini.png)

**In pausa** una lastra sotto il menù dice gli obiettivi ancora possibili in quel volo, i più vicini prima. Usa solo quello che potete sapere dalla cabina: se vi hanno in traccia, o com'è andata la missione, lì non c'è scritto.

![Gli obiettivi ancora possibili, in pausa](../../immagini/quaderno/pausa.png)

**In volo**, di serie, niente. Chi lo vuole accende **SEGNO IN VOLO** (OPZIONI, GRAFICA): un cartellino di quattro secondi in alto a destra, muto e senza colori, quando un obiettivo sarebbe preso **se il volo finisse così**. Aspetta che da dieci secondi non abbiate davanti
niente: un contatto della Beryoza, la spia PERICOLO, l'avvisatore di lancio, un avviso sull'HUD; e non viene sotto i 300 m sul suolo. Fra un cartellino e l'altro passano altri dieci secondi. Sopra il teatro la Beryoza sente quasi sempre qualcuno, perciò compare di rado, e spesso solo quando si torna. **Non vuol dire che nessuno vi segue**: guarda la cabina, non i radar, e può venire anche con una traccia addosso che la Beryoza non sente. Per gli obiettivi che dipendono da cose che il pilota non può sapere non viene mai.

![Il segno in volo](../../immagini/quaderno/segno_in_volo.png)

**Le spille.** Ogni obiettivo ne ha una smaltata. La **forma** è la categoria: tondo per l'ombra, scudo per la negabilità, quadrato smussato per la ricognizione, disco con le ali per il volo, rombo per la rotta, esagono per le armi, ottagono
per la casa, stendardo per l'addestramento, rettangolo ad angoli tagliati per gli ordini, bordo smerlato per il mondo, bordo raggiato per il reparto. Il **metallo** è il grado: bronzo, argento, oro; acciaio brunito col filo d'oro per gli
obiettivi che si prendono una volta sola. Una spilla non ancora presa è a matita e si colora dal basso man mano che ci si avvicina. Di un obiettivo nascosto si vede solo la forma, col punto di domanda.

```bash
engine/build/prizrak --obiettivi
engine/build/prizrak --obiettivi copia_del_libretto.txt
```

Stampa, categoria per categoria, quelli presi, col grado, la data e la missione; poi quelli da prendere, con quanto manca: «2 su 5 voli», «12,5 su 45 min». In fondo il conto. Senza un file legge il libretto in uso. Non apre il gioco e
non scrive niente: un obiettivo di voli già fatti che nel libretto non c'è ancora sta sotto la voce «Non ancora scritti nel libretto», e lo scrive il gioco alla fine del prossimo volo.

**Quando si prendono.** A volo finito. Se c'è della pellicola da leggere (capitolo 8) il giudizio può ancora cambiare finché state al debriefing, perché al tavolo luminoso si può tornare: quel volo dà i suoi obiettivi quando lasciate il
debriefing, o chiudete il gioco. Vale il rapporto com'è in quel momento.

**Quali voli contano.** Le missioni e le partite veloci; gli esercizi per la categoria Addestramento e per i quattro obiettivi del rifornimento. Anche i voli della 1.9.0 che sono già nel libretto. **Riuscita** vuol dire missione riuscita, aereo
riportato e nessuna guerra scoppiata per colpa vostra.

**Quali no.**

- I voli con le **regole cambiate** dalle opzioni: ore e sortita si scrivono, obiettivi no.
- I voli **ripresi** da un replay (§15.5).
- Le missioni dell'**editor**, tranne «Carta bianca», che chiede proprio quello.
- Un volo finito in **escalation**, o senza l'aereo.
- Un volo in cui quella cosa **non c'era**: senza una difesa davanti non si è «mai in traccia», senza il Rakurs non ci sono strisce buone.

**Una volta preso, è preso.** Ogni grado si scrive una volta sola, col volo che l'ha dato, e non si toglie: nemmeno se una versione futura lo rende più difficile. Ogni pilota ha i suoi, perché stanno nel suo libretto; un volo è di chi era in uso
al decollo.

**I nascosti** sono 20. Di loro si vede solo quanti ne restano in ogni categoria: il nome e la condizione si scoprono prendendoli.

<!-- elenco degli obiettivi: inizio -->

**Ombra** — 21 obiettivi, di cui 2 nascosti.

| Obiettivo | Che cosa chiede | Bronzo | Argento | Oro |
|---|---|---|---|---|
| Antenne mute | Riuscite con almeno cinque minuti oltre il confine e nemmeno un secondo di emissioni di là | 1 | 5 | 12 |
| Sotto il crinale | Minuti oltre il confine, sotto i 150 metri dal suolo e senza una traccia addosso | 10 min | 45 min | 120 min |
| Mai in traccia | Riuscite con almeno cinque minuti oltre il confine e nessun radar che ti abbia mai avuto in traccia | 1 | 5 | 15 |
| A un passo | Una riuscita senza mai finire sotto un illuminatore, passando così vicino a un radar acceso che non ti ha mai preso | entro 30 km | entro 15 km | entro 8 km |
| Porte chiuse | Riuscite con almeno due armi lasciate e le baie aperte cinque secondi al massimo in tutto il volo | 1 | 5 | 12 |
| Mai stato qui | Una riuscita in guerra fredda con almeno cinque minuti oltre il confine: nessuno ti ha visto e la negabilità è piena | uno solo | | |
| Perduto di vista | Una riuscita con almeno un minuto in traccia, e nessuna traccia negli ultimi dieci minuti | uno solo | | |
| Sotto la cupola | Una riuscita a meno di 150 km da un E-3 in orbita, e non più di cinque minuti nella sua traccia | uno solo | | |
| Cielo pulito | Dieci minuti sopra i 7000 metri, arrivando almeno a 8500, senza lasciare la scia | uno solo | | |

**Negabilità** — 14 obiettivi, di cui 1 nascosto.

| Obiettivo | Che cosa chiede | Bronzo | Argento | Oro |
|---|---|---|---|---|
| Nessuno chiede | Riuscite in guerra fredda o in crisi con la negabilità piena | 1 | 5 | 15 |
| Mani pulite | Riuscite in cui hai lasciato armi, e non hai toccato civili, siti protetti o bersagli fuori dall'ordine | 5 | 15 | 40 |
| Dito fuori dal grilletto | Riuscite in cui ti hanno sparato, e non hai risposto né coi missili aria-aria né col cannone | 1 | 5 | 12 |
| Niente in prima pagina | Una riuscita in guerra fredda: a ovest resta almeno un indizio, e la negabilità è piena lo stesso | uno solo | | |
| Nessuna spiegazione | «Non essere la spiegazione» riuscita, senza niente che ti metta vicino all'incidente | uno solo | | |
| Nessuno alla porta | «La scorta che non c'è» riuscita, senza che il volo seguito si accorga di te | uno solo | | |
| Settimana tranquilla | Sette missioni di fila finite col rientro e con la negabilità piena | uno solo | | |

**Ricognizione** — 24 obiettivi, di cui 2 nascosti.

| Obiettivo | Che cosa chiede | Bronzo | Argento | Oro |
|---|---|---|---|---|
| L'interprete | Riuscite col rapporto del tavolo luminoso consegnato, senza chiamare l'interprete | 1 | 5 | 12 |
| Gomma e aria | Esche riconosciute sulla pellicola e scritte come esche nel rapporto | 1 | 4 | 9 |
| Detto in volo | Dichiarazioni «è lui» giuste, con tutti i criteri del fascicolo spuntati | 1 | 5 | 15 |
| Strisce buone | Secondi di ripresa del Rakurs senza un difetto | 10 s | 45 s | 120 s |
| Orecchio fino | Radar trovati davvero dentro un'ellisse di dieci chilometri o meno | 1 | 6 | 15 |
| Primo piano | Fotogrammi del ФКП che lasciano identificare quello che si vede | 5 | 25 | 75 |
| Cinque su cinque | Tutti gli elementi essenziali coperti, in un ordine che ne chiede almeno cinque | uno solo | | |
| Fascicolo smentito | Una riuscita che corregge almeno una riga del fascicolo | uno solo | | |
| Valore pieno | Almeno nove decimi del valore dell'informazione | uno solo | | |
| Non è lui | Dire «non è lui», e avere ragione | uno solo | | |

**Volo** — 18 obiettivi, di cui 3 nascosti.

| Obiettivo | Che cosa chiede | Bronzo | Argento | Oro |
|---|---|---|---|---|
| Passo lieve | Atterraggi alla Sosna o su una pista amica toccando a un metro al secondo o meno | 5 | 15 | 30 |
| Raso terra | Minuti di fila sotto i 150 metri dal suolo, in un volo solo | 3 min | 8 min | 15 min |
| Mano ferma | Riuscite senza mai passare i 3 g né scendere sotto zero | 1 | 5 | 15 |
| Il filo del suolo | Minuti col SAU che segue il profilo del suolo | 10 min | 45 min | 120 min |
| Sul numero | Toccare fra 250 e 350 metri dopo la soglia, e fermarsi alla Sosna | uno solo | | |
| Zoppo ma a casa | Almeno due minuti in volo con un motore solo, e fermarsi alla Sosna | uno solo | | |
| Aliante | Almeno trenta secondi in volo coi due motori spenti, e fermarsi su una pista nostra | uno solo | | |

**Rotta** — 13 obiettivi, di cui 1 nascosto.

| Obiettivo | Che cosa chiede | Bronzo | Argento | Oro |
|---|---|---|---|---|
| Al minuto | Riuscite passando da tutti i punti della rotta, mai a più di trenta secondi dal tempo previsto | 1 | 5 | 12 |
| Il punto giusto | Correzioni della posizione fatte in volo | 3 | 15 | 40 |
| Carta consumata | Chilometri volati | 1000 km | 5000 km | 20 000 km |
| Sull'attimo | Una riuscita passando sul punto B a non più di cinque secondi dal tempo previsto | uno solo | | |
| Stima cieca | Una riuscita di notte oltre il confine: tutti i punti della rotta, nessuna correzione della posizione e nessuna emissione di là | uno solo | | |
| Dentro le righe | «Zona stretta» riuscita lasciando almeno un'arma, senza uno scoppio fuori dalla zona | uno solo | | |

**Armi** — 20 obiettivi, di cui 1 nascosto.

| Obiettivo | Che cosa chiede | Bronzo | Argento | Oro |
|---|---|---|---|---|
| Uno basta | Riuscite in guerra con tutti i primari distrutti, non più armi che primari e nemmeno un colpo di cannone | 1 | 5 | 12 |
| Tutto a casa | Riuscite in cui hai usato qualche arma, ne hai riportata a casa almeno una e sei rientrato | 1 | 5 | 15 |
| Nel punto | Una riuscita con bombe non guidate, e la più vicina caduta a pochi metri dal bersaglio | entro 30 m | entro 15 m | entro 5 m |
| Ogni chiave | Tipi diversi di arma andati a segno | 3 | 6 | 10 |
| Fumo e stelle | Missili che hanno seguito un bengala invece di te | 1 | 4 | 10 |
| Due con uno | Una riuscita in guerra con più primari distrutti che armi lasciate, senza il cannone | uno solo | | |
| Raffica corta | Una riuscita con almeno un mezzo fermato dal cannone e non più di trenta colpi | uno solo | | |
| Un lampo di laser | Una riuscita in guerra con tutti i primari distrutti, un'arma almeno e il laser acceso quindici secondi al massimo | uno solo | | |
| Rumore bianco | Almeno tre agganci rotti dal disturbatore, e nemmeno un danno | uno solo | | |

**Casa** — 19 obiettivi, di cui 3 nascosti.

| Obiettivo | Che cosa chiede | Bronzo | Argento | Oro |
|---|---|---|---|---|
| Di nuovo a casa | Voli finiti fermi sulla pista della Sosna | 5 | 25 | 100 |
| Aggancio pulito | Agganci al cestello fatti da soli, senza l'aiuto; anche in addestramento | 1 | 10 | 30 |
| Il pieno in volo | Carburante ricevuto dalla cisterna; anche in addestramento | 5000 kg | 20 000 kg | 60 000 kg |
| Come nuovo | Riuscite finite alla Sosna senza un danno | 5 | 20 | 60 |
| Il tè del ritorno | Una riuscita tutta di notte, di almeno 45 minuti, mai in traccia, finita alla Sosna | uno solo | | |
| Al primo colpo | Un solo tentativo al cestello, ed è un aggancio; anche in addestramento | uno solo | | |
| Muto al tubo | Almeno una tonnellata di carburante dalla cisterna senza dire una parola alla radio; anche in addestramento | uno solo | | |
| Ospiti | Una riuscita finita fermi su una pista amica che non è la tua | uno solo | | |

**Addestramento** — 13 obiettivi, di cui 1 nascosto.

| Obiettivo | Che cosa chiede | Bronzo | Argento | Oro |
|---|---|---|---|---|
| Alla lavagna | Esercizi diversi finiti con almeno 3 | 3 | 10 | 18 |
| Cinque in pagella | Esercizi diversi finiti con 5 | 3 | 9 | 18 |
| Ore di scuola | Ore di volo fra esercizi e volo libero | 2 ore | 8 ore | 20 ore |
| Senza sbavature | Un esercizio con 5 in tutte le fasi | uno solo | | |
| Ripetente | Un 5 in un esercizio dove una volta avevi preso 2 | uno solo | | |
| Tutte le Scepka | Almeno 4 in tutti e tre gli esercizi col cestello, il 16, il 17 e il 18 | uno solo | | |

**Ordini** — 10 obiettivi, di cui 2 nascosti.

| Obiettivo | Che cosa chiede | Bronzo | Argento | Oro |
|---|---|---|---|---|
| Ricevuto, eseguo | Ordini autentici del comando eseguiti in volo | 1 | 5 | 12 |
| Pronta risposta | La risposta più svelta a un ordine autentico | entro 30 s | entro 15 s | entro 8 s |
| Annullata | Una missione annullata dal comando a sorpresa: hai obbedito e non hai lasciato niente | uno solo | | |
| Aspettare | Una riuscita tenendo un'attesa ordinata dal comando | uno solo | | |

**Mondo** — 15 obiettivi, di cui 3 nascosti.

| Obiettivo | Che cosa chiede | Bronzo | Argento | Oro |
|---|---|---|---|---|
| Luna nuova | Ore di volo nel buio vero, sotto un centesimo di lux | 1 ore | 5 ore | 15 ore |
| Ogni cielo | Tempi diversi in cui hai avuto una riuscita | 2 | 4 | 6 |
| Occhio allenato | Aerei riconosciuti a vista, almeno per tipo | 10 | 40 | 100 |
| Fra i temporali | Una riuscita col fronte freddo sul teatro, senza mai entrare in una cella temporalesca | uno solo | | |
| Nella nebbia | Fermarsi alla Sosna con la nebbia sul teatro | uno solo | | |
| Dal buio al giorno | Una riuscita a cavallo fra la notte e il giorno, in un verso o nell'altro, con almeno un minuto per parte | uno solo | | |

**Reparto** — 17 obiettivi, di cui 1 nascosto.

| Obiettivo | Che cosa chiede | Bronzo | Argento | Oro |
|---|---|---|---|---|
| Ore di volo | Ore di volo in missione | 10 ore | 50 ore | 200 ore |
| Libretto pieno | Missioni finite col rientro | 10 | 50 | 150 |
| Tutti gli ordini | Missioni diverse riuscite, fra le quindici del gioco | 5 | 10 | 15 |
| Contro i migliori | Riuscite contro un avversario esperto o scelto | 1 | 5 | 15 |
| Quattro gradini | Una riuscita in ogni gradino: guerra fredda, crisi, guerra limitata, guerra convenzionale | uno solo | | |
| Cinque di fila | Cinque missioni di fila col voto 5 | uno solo | | |
| Carta bianca | Una riuscita in una missione fatta da te nell'editor | uno solo | | |
| Ordini volanti | Tre partite veloci riuscite | uno solo | | |

<!-- elenco degli obiettivi: fine -->
Le ore contano dal decollo della simulazione, anche fermi in pista. «Ospiti» si può prendere solo in una ricognizione: nelle altre missioni un atterraggio su un'altra pista non è una riuscita. «Pronta risposta», «A un passo» e «Nel punto» tengono il
vostro risultato migliore, e più è basso meglio è.

## 15.10 Che cosa non c'è ancora

- La camera libera e le camere sui mezzi nemici; per ora c'è la vista esterna del capitolo 2.
- I segnalibri e il codice partita: il seme è quello dello scenario. Un codice c'è solo per la partita veloce (capitolo 14, §14.1); dalla 0.70 il nastro di una missione che non è del gioco porta con sé il suo file (§14.4).
- La pagina REG del registratore resta quella del capitolo 7, con i segni e il tasto RIAV spento: il replay non passa da lì.
- L'immagine del registratore nel debriefing è quella del volo: rivederlo non la cambia.
- I lobi della firma non hanno scritte: i numeri sono nel pannello.
- Le prove automatiche passano dagli eventi di SDL, senza schermo; la prima prova a mano è del 4/11/2026.
