# Capitolo 14 — Editor, seme e scambio

*Stato: nel gioco la partita veloce col suo codice (nodo 64 del motore, versione 0.69.0), l'editor dell'ordine con
bersaglio, forze, meteo e testo, e lo scambio di missioni e nastri (versione 0.70.0). Fino alla 0.72.4 queste pagine
stavano nel capitolo 12, §12.5.1–12.5.3. Dalla 0.92.0 la riga AVVERSARIO nella partita veloce e nell'editor, la lettera della qualità nel codice, `avversario` e `qualita_patto` in `[conflitto]` (nodo 92); dalla 0.93.0 la zona delle operazioni della guerra limitata nell'editor, coi vertici rossi da spostare, la zona di serie e la riga della VERIFICA (nodo 93); dalla 0.101.1 la riga PATTO, la qualità del Patto, nella partita veloce e nell'editor, con la sua lettera nel codice (correzione 0.101.1, D86); dalla 0.104.0 `[obiettivi.velivoli]` e `[[reparto]]` nel file, che l'editor conserva (§14.3, nodo 104). Riferimenti: visione §10.8; il codice in `engine/app/missione_rapida.cpp`,
`engine/app/scena_editor.cpp` e `engine/app/missione.cpp`.*

Le missioni del gioco (sei alla 0.72, quattordici alla 0.104.0) sono un inizio. Le altre si fanno in tre modi: la **partita veloce** ne genera una da pochi
parametri e da un numero; l'**editor** cambia una missione che c'è e ne salva una nuova; e un file di testo si può
scrivere anche a mano. Tutte e tre si scambiano con un altro giocatore, e i loro nastri si rivedono uguali.

## 14.1 La partita veloce

*Nodo 64, versione 0.69.0.* Dagli ordini: **PARTITA VELOCE**, in alto a sinistra, o il tasto **9**. Scegli:

| Riga | Che cosa |
|---|---|
| Bersaglio | Una batteria HAWK fra le quattro del teatro che non sono di una missione (Wildflecken, Schweinfurt, Kitzingen, Flechtdorf; Reiterswiesen, la batteria di «Porta aperta», no), il radar della Wasserkuppe, il centro di Lauda, una colonna NATO in marcia, un sito militare del catalogo; o a caso |
| Ora | Alba, giorno, tramonto, notte; o a caso |
| Situazione | Dalla 0.85.0 i quattro gradini (capitolo 12, §12.1.6): guerra fredda, crisi, guerra limitata, guerra convenzionale. La partita veloce sa fare solo attacchi, e in pace non si colpisce: **in guerra fredda e in crisi non genera**, e lo scrive sotto il codice. Si apre sulla guerra limitata. *Dalla 0.93.0* la partita veloce **non ha zona delle operazioni**: in guerra limitata le difese stanno all'allerta dappertutto, come alla 0.92, e il «fuori zona» non si giudica |
| Avversario | *Dalla 0.92.0*: la qualità della NATO (capitolo 12, §12.1.11): in addestramento, di linea, esperto, scelto. Si apre su di linea; come le altre righe, a un capo ricomincia dall'altro. Non cambia la missione: rotta, ora, bersaglio, carta del giorno e codice di missione sono gli stessi, cambia solo quanto bene lavora la difesa. Il foglio generato lo scrive in `[conflitto] avversario` (§14.3) |
| Patto | *Dalla 0.101.1* (D86): la qualità del Patto, cioè dei nostri: le nostre difese, i loro ritardi, il fuoco a vista, la guida da terra (capitolo 12, §12.1.11). Gli stessi quattro livelli, si apre su di linea. Come la riga sopra non cambia la missione; il foglio generato la scrive in `[conflitto] qualita_patto` (§14.3), e il nastro la porta col foglio |
| Partenza | Dalla Sosna, o già in volo dalla nostra parte del confine |
| Difese | Tutto il teatro acceso, o solo quella del bersaglio |
| Seme | Un numero: cambia il punto di passaggio, l'ora precisa, il vento, il bersaglio fra quelli del tipo |

*Dalla 1.12.0* a destra c'è **la missione che ne esce**, prima di volarla: la cartina con la rotta e il bersaglio, il compito, l'ora sulla fascia del giorno e il carico. È la stessa che va al briefing.

![La partita veloce](../../immagini/tela_960/partita_veloce.png)

In cima a quel foglio c'è il **codice**, per esempio `R-14PBA-0001J6`. Con gli stessi parametri e lo stesso seme la missione è la stessa: basta scambiarsi il codice. La rotta passa il confine nel punto più vicino al bersaglio, con una corsa d'attacco di 13 km dal PI, e rientra da un altro punto almeno 25 km più in là. I tempi sono a 850 km/h, come nelle missioni del gioco.

**Il codice, cifra per cifra.** `R-` e poi cinque segni: il tipo di bersaglio (0 a caso, 1 batteria HAWK, 2 radar, 3
centro di controllo, 4 colonna in marcia, 5 sito militare), l'ora (0 a caso, 1 alba, 2 giorno, 3 tramonto, 4 notte),
la situazione (`P` guerra fredda, `C` crisi, `L` guerra limitata, `G` guerra convenzionale; fino alla 0.84.3 c'erano solo `P`, «in pace», e `G`, «in guerra», e **i codici di allora si leggono come allora**), `B` dalla base o `V` in volo, `A` tutto il teatro acceso o `S` solo il bersaglio. *Dalla 0.92.0*, subito dopo, **la lettera della qualità, solo se non è di linea**: `A` in addestramento, `E` esperto, `S` scelto. `R-00GBAS-0001J6` (quindici segni) è come `R-00GBA-0001J6` (quattordici), ma contro un avversario scelto. La `L` di «di linea» non si scrive mai: un codice ha una forma sola, e uno con la `L` non si legge. I codici di prima, senza lettera, si leggono di linea e ridanno la stessa missione. *Dalla 0.101.1*, dopo la lettera della NATO (o al suo posto, se la NATO è di linea), **la qualità del Patto: una `P` e la lettera**, solo se non è di linea: `R-00GBAPS-0001J6` (sedici segni) è un Patto scelto contro una NATO di linea, `R-00GBAEPA-0001J6` (diciassette) un Patto in addestramento contro una NATO esperta. Anche qui la `L` non si scrive, e i codici di prima si leggono col Patto di linea. Il nome della missione («Rapida …») e il protocollo dell'ordine vengono dal codice senza la lettera; il nome del file e la riga `codice_rapida` hanno il codice intero. Dopo il
trattino il seme, in sei cifre in base 36 (da `0` a `9`, poi da `A` a `Z`). `R-14PBA-0001J6` è una batteria HAWK, di
notte, in pace, dalla Sosna, col teatro acceso, seme 1986. Il codice non si scrive nel gioco: chi lo riceve rimette
le stesse righe e lo stesso seme, e sotto deve ricomparire lo stesso codice. Il codice va anche nel file, alla riga
`codice_rapida`, e nel nome del file: è da lì che il replay rigenera la missione se il file manca.

**INVIO** la genera e va al briefing; **GENERA E APRI NELL'EDITOR** la apre per cambiarla. Il file va nella cartella `replay/missioni`, accanto ai nastri; il nastro di una partita veloce si rivede anche senza quel file, perché il gioco la rigenera dal codice.

## 14.2 L'editor

![L'editor](../../immagini/tela_960/editor.png)

*Dalla 1.13.0* l'editor prende tutta la tela. Alla scala più larga si vede il teatro intero, e accanto **il foglio del piano**, coi punti, i tempi e le distanze; dal primo ingrandimento la carta prende anche quello spazio. Il foglio del testo ha accanto la spiegazione dei segnaposto. Le etichette dei punti vicini si scostano, con un filo che le riporta al loro punto. I file che ne escono sono gli stessi di prima, byte per byte.

Dagli ordini: **EDITOR DELL'ORDINE**, in alto a destra, o il tasto **0**: apre l'ordine scelto. Sulla carta di lavoro:

- **Clic su un punto** lo sceglie, e diventa rosso. **Clic altrove** ce lo porta: i tempi si rifanno a 850 km/h dalla partenza, e la finestra resta lo stesso margine dopo il bersaglio. Il punto **B** è il bersaglio e non si sposta.
- **I vertici della zona** (*dalla 0.93.0*, regola `zona_093`). Con la SITUAZIONE in guerra limitata la carta disegna la zona delle operazioni a matita rossa, come nel briefing (capitolo 12, §12.1.12), coi vertici segnati da un quadratino rosso pieno. Si usano come i punti: **clic su un vertice** lo sceglie, e un riquadro rosso lo circonda; **clic altrove** ce lo porta. Il vertice cade al centesimo di grado, come nei fogli del gioco. Se il clic è vicino tanto a un punto della rotta quanto a un vertice, vince il punto: i vertici si scelgono dopo i punti. Sotto la carta, a matita rossa, la riga «IN GUERRA LIMITATA ANCHE I VERTICI ROSSI DELLA ZONA: CLIC, POI PORTALO». Nessun tasto nuovo: vertici non se ne aggiungono né se ne tolgono, si spostano soltanto (per cambiarne il numero, il file: §14.3).
- La **rotella** ingrandisce, il **tasto destro** tenuto sposta la carta.
- A destra, dall'alto (*versione 0.70.0* per bersaglio, forze, meteo, testo e scambio):

| Riga | Che cosa |
|---|---|
| **Bersaglio** | Scorre i bersagli veri del teatro dalla parte della NATO, gli stessi della partita veloce: le batterie HAWK, il radar della Wasserkuppe, il centro di Lauda, le colonne in marcia, i siti militari del catalogo. B va sul bersaglio; se il punto prima è PI, PI va sulla corsa d'attacco, 13 km prima. Se l'ordine ha il punto 2 scritto come quelli del gioco, il compito si riscrive da solo |
| **Ora** | Di 10 minuti |
| **Situazione** | Dalla 0.85.0 i quattro gradini (capitolo 12, §12.1.6). Se il foglio ne ammette più d'uno, e quello scelto è fra loro, cambia solo quello di serie; se no la missione diventa di quel gradino solo. Gli obiettivi dell'editor sono tutti di distruzione: con la guerra fredda o la crisi la VERIFICA avvisa, in rosso, «IN PACE NON SI COLPISCE». *Dalla 0.93.0*, scegliendo la guerra limitata, un foglio che non ha la zona delle operazioni prende **quella di serie**, il settore di Fulda delle missioni del gioco (`data/scenari/zona_operazioni.toml`), da spostare poi sulla carta; un foglio che l'ha già la tiene. Con la zona di serie viene anche la riga del foglio 2, «il settore di Fulda, dal Sauerland al Tauber.» *Dalla 0.92.0*, con la riga AVVERSARIO in più, la VERIFICA sta due punti più su e va a capo ogni 10 punti invece di 11 |
| **Avversario** | *Dalla 0.92.0*: la qualità della NATO che il foglio propone (capitolo 12, §12.1.11), scritta in `[conflitto] avversario`. La usa SALVA E PROVA IN VOLO; sulla scheda degli ordini decide la riga AVVERSARIO. Gira fra i quattro livelli. Fino alla 0.101.0 la qualità del Patto si cambiava solo nel file (§14.3): ora c'è la riga sotto |
| **Patto** | *Dalla 0.101.1* (D86): la qualità del Patto, cioè dei nostri (capitolo 12, §12.1.11): le catene delle nostre difese, il fuoco a vista delle nostre armi, la guida da terra. Gira fra i quattro livelli, come la riga sopra, e va in `[conflitto] qualita_patto`; di linea il file non la scrive. Il foglio la porta sul nastro, e il volo la usa da SALVA E PROVA IN VOLO in poi. Sulla scheda degli ordini non c'è una riga sua: la decide il foglio. I fogli del gioco restano tutti di linea |
| **Partenza** | Dalla Sosna, o già in volo |
| **Difese** | Solo quelle del bersaglio, o tutto il teatro acceso |
| **Tensione** | Quella che c'è nel teatro, o almeno *qualche domanda*, *allerta*, *crisi*, le stesse della scheda degli ordini. Con l'allerta chi guida i caccia decide su una traccia sconosciuta tre volte prima, i caccia d'allarme sono pronti in metà tempo e l'E-3 di crisi è in orbita (capitolo 6, §6.4.1); con la crisi l'ordine di decollo arriva in metà tempo, e radio e autenticazione sono quelle di chi è già sveglio. *Qualche domanda* non cambia i caccia: avvicina soltanto la soglia della guerra. Vale per questo volo: dopo, al teatro resta solo quel che il volo ha aggiunto. Se il volo porta la tensione oltre la soglia, è guerra: quella resta |
| **Meteo** | Il tempo del teatro a quell'ora, o un regime fisso, a metà della sua vita: sereno ad aria ferma, alta pressione, strato basso, prefrontale, settore caldo, fronte freddo coi temporali, postfrontale coi cumuli. Nubi, pioggia e radar meteo vengono da lì. Col regime fisso il tempo passa: le nubi vanno col vento, e le celle nascono e muoiono secondo la stagione della data (dalla 0.73.1) |
| **Turbolenza** | Col regime fisso, il vento al suolo da cui viene la turbolenza, di mezzo m/s; parte da quello del regime |
| **Finestra** | Di un minuto |

- **AGGIUNGI** e **TOGLI** un punto: uno nuovo va a metà fra lo scelto e il seguente.
- **TESTO DELL'ORDINE E NOME** apre il foglio: clic su una riga e si scrive; **Invio** fa una riga nuova, le **frecce** salgono e scendono, **Backspace** cancella, e su una riga vuota la toglie; **Esc** chiude. Fino a 24 righe di 34 caratteri, con le lettere che i caratteri del gioco hanno. I segnaposto si scrivono e si vedono fra `<` e `>`: `<ordine>`, `<data>`, `<ora>`, `<finestra>`, `<codice>` li riempie il gioco. Nel file sono fra graffe, come nelle missioni del gioco. La prima riga è il **nome**: il file prende il nome della missione, quindi un nome nuovo è una missione nuova, e quella di prima resta.
- La **verifica** dice lunghezza e durata della rotta, una stima del carburante (1,15 kg/s a 850 km/h e 200 m, misurati sul modello, contro 7000 kg di pieno e 800 di riserva), se la rotta passa il confine, se l'ultimo punto è di nuovo dalla nostra parte. *Dalla 0.93.0*, in guerra limitata, una riga sulla zona: «ZONA: 6 VERTICI, IL BERSAGLIO DENTRO» (col numero dei vertici), «IL BERSAGLIO NON È NELLA ZONA» se il punto B è fuori (colpirlo vorrebbe dire allargare la guerra, voto 1), o «NESSUNA ZONA: FUORI È CRISI DAPPERTUTTO» se il foglio non ne ha. Con la prima, se il resto va bene, sotto c'è ancora «TUTTO IN ORDINE».
- **SALVA** scrive in `replay/missioni`: le missioni del gioco non si sovrascrivono mai. **SALVA E PROVA IN VOLO** va al briefing.

Le missioni salvate compaiono fra gli ordini dopo quelle del gioco. Fino alla 0.89.0 la scheda ne teneva dieci in tutto, e coi dieci ordini del gioco della 0.89.0 non ne restava posto; dalla 0.89.1 la scheda è a pagine di otto righe e le tiene tutte, dopo tutti gli ordini del gioco, con «DALL'EDITOR» sulla riga (`PageDown` e `PageUp` voltano pagina; capitolo 12, §12.1.1).

## 14.3 Il file di una missione

Una missione è un file TOML, lo stesso per le quattordici del gioco (`data/missioni`), per la partita veloce, per l'editor e
per gli esercizi (`data/addestramento`, capitolo 13, §13.6). L'editor lo scrive da solo (`[carico]` compreso dalla 0.88.1, ma senza una pagina per cambiarlo: §14.6); a mano si può fare tutto
quello che l'editor non fa, partendo da `data/missioni/porta_aperta.toml`, che lo spiega riga per riga. Il gioco lo
legge con `engine/app/missione.cpp` e, se qualcosa non va, dice il file e la riga. Posizioni in gradi (lat, lon),
quote in metri sul terreno, tempi in secondi dalla partenza.

| Chiave | Che cosa |
|---|---|
| `nome`, `ordine`, `data` | Il nome della missione, il numero dell'ordine, la data scritta |
| `ora_partenza` | `[ore, minuti, secondi]` all'inizio del volo |
| `scenario` | Il file della difesa in `data/scenari`: oggi `slice_fulda` |
| `altri_siti` | `true`: accese anche le altre batterie del teatro, oltre al sito della missione |
| `guerra` | `true`: la guerra aperta. In pace pesa quel che resta in mano agli altri (capitolo 12, §12.1.1). Dalla 0.85.0 decide `[conflitto]`, e questa riga resta per i fogli e i nastri di prima |
| `[conflitto]` | *Dalla 0.85.0.* `ammessi`: i gradini a cui la missione è offerta, fra `guerra_fredda`, `crisi`, `guerra_limitata`, `guerra_convenzionale`; `di_serie`: quello con cui si apre (se manca, il più basso degli ammessi). Sotto, facoltativi, `[conflitto.<gradino>]` con `situazione` (le righe del punto 1 dell'ordine a quel gradino) e `non_offerta` (perché lì la missione non c'è). **Un foglio senza `[conflitto]`** si legge dal solo `guerra`: vero è guerra convenzionale; falso è guerra fredda, o crisi se `[forze] tensione` è da 1 in su *Dalla 0.86.0*, in `[conflitto.guerra_limitata]`: `zona` (i vertici della zona delle operazioni, `[[lat, lon], …]`, almeno tre) e `zona_testo` (come la dice il foglio 2, in una riga corta). Senza zona il «fuori zona» non si giudica; fino alla 0.92 l'editor non la disegnava e la conservava se c'era. *Dalla 0.93.0* dentro la zona le difese stanno alle regole di guerra e fuori a quelle della crisi (capitolo 12, §12.1.12); l'editor la disegna, ne sposta i vertici e, scegliendo la guerra limitata, la scrive di serie a chi non l'ha (§14.2). I vertici sono al centesimo di grado. Un esempio a mano, con una zona di quattro vertici che non contiene la Sosna, è `data/missioni/zona_stretta.toml` (capitolo 12, §12.2.5). *Dalla 0.92.0*, facoltative, `avversario` (la qualità della NATO proposta dal foglio: la usano la partita veloce, l'editor, la prova in volo e la riga di comando; sulla scheda decide la riga AVVERSARIO) e `qualita_patto` (la qualità del Patto, che dà lo scenario), fra `in_addestramento`, `di_linea`, `esperto`, `scelto`; senza, di linea. Si scrivono solo se non sono di linea; una chiave sconosciuta è un errore del foglio. Nessun foglio del gioco ha l'una o l'altra (capitolo 12, §12.1.11) |
| `sommario`, `difficolta`, `carta` | Le righe della scheda degli ordini e il titolo della carta di lavoro |
| `codice_rapida` | Solo per la partita veloce (§14.1) |
| `[meteo]` | `regime`: vuoto il tempo del teatro, o uno fisso (`tavola5`, `sereno`, `strato`, `prefrontale`, `settore_caldo`, `fronte_freddo`, `postfrontale`; capitolo 11); `vento_m_s`: il vento al suolo da cui viene la turbolenza |
| `[forze]` | `tensione`: la tensione minima per questo volo, da 0 a 2,5 (§14.2, riga TENSIONE) |
| `[partenza]` | `lat`, `lon`, `sul_terreno_m`, `prua`; `decollo = true` parte dalla Sosna, sulla pista, e il punto qui sotto è dove si entra in rotta. *Dal nodo 91*: `carburante_kg`, il carburante al decollo, fra 500 e 9300 (senza, i 7000 di serie); lo usano gli esercizi 17 (2500 kg dalla 0.91.1) e 18 (3000 kg). L'editor non lo riscrive (sotto) |
| `[[rotta]]` | Un blocco per punto, in ordine: `nome`, `lat`, `lon`, `tempo_s`. Almeno uno. `B` è il bersaglio, `PI` il punto iniziale della corsa d'attacco, l'ultimo l'uscita |
| `[obiettivi]` | Che cosa va distrutto e in quanto tempo: sotto |
| `[briefing]` | `timbro`, `esemplare`, `protocollo`, `foto`, e `righe`: il testo dell'ordine, al più 32 caratteri per riga nei file del gioco (l'editor ne accetta 34, §14.2: le righe più lunghe di 32 possono uscire dal foglio), coi segnaposto `{ordine}`, `{data}`, `{ora}`, `{finestra}`, `{codice}` |
| `[esercizio]` | Solo per gli esercizi: capitolo 13, §13.6 |
| `[compiti]` | *Dalla 0.87.0.* I compiti senza bombe (capitolo 12, §12.1.8): `stazione` (chi parla per radio dopo ogni tratto di misura; senza, nessuno), `corridoio_km` (quanto è largo per parte il piano della sortita attorno alla rotta; senza, i 15 km di sempre), `fallisce` (un elenco fra `sconfinamento`, `caccia`, `foto`), e un blocco `[[compiti.tratto]]` per tratto: come una fase d'esercizio (capitolo 13, §13.6), con in più `genere` (`misura`, `presenza`, `transito`), `radar`, `configurazione`, `entro_s`, e una sola `tolleranza` per misura al posto delle tre soglie. Tutte le chiavi sono nel volume 2, §E5.3.12. Un foglio coi compiti non ha bisogno di `primari`; `[compiti]` ed `[esercizio]` insieme sono un errore. **L'editor conserva la sezione quando salva, ma non la mostra e non la cambia**: si scrive a mano, partendo da `data/missioni/poligono_in_casa.toml` |
| `[[reparto]]` | *Dalla 0.104.0* (regola `sickels_104`). Un reparto NATO che c'è solo in questo volo, oltre a quelli dello scenario: `nome`, `sistema` (uno dei sistemi di `data/scenari/nato_fulda.toml`, per esempio `vulcan` o `stinger`), `posto`, `lat`, `lon`, `prua`, `pezzi` (almeno uno), e facoltativi `intervallo_m` e `faar`. Un blocco per reparto. Lo usa «Cavalleria a terra» (capitolo 12, §12.2.8). Un reparto senza nome, senza sistema o senza pezzi fa rifiutare il file |
| `[rifornimento]` | *Dalla 0.90.0.* Il rifornimento in volo (capitolo 16, §16.6): `incontro_dopo_s` (l'incontro con la cisterna, tanti secondi dopo la partenza; di serie 1500), `kg` (quanto cede col travaso; di serie 3000; 0 è «a secco», dalla 0.90.1), e facoltative `quota_m` (fra 2000 e 7500) e `velocita_kmh` (indicata, fra 400 e 600). Fuori da quei limiti il foglio è rifiutato. **L'editor la conserva e la riscrive com'è stata letta, ma non la mostra e non la cambia**: si scrive a mano. Dalla 0.90.1 la usa l'esercizio 16 (`incontro_dopo_s = 720`, `kg = 0`). *Dal nodo 91* tre chiavi in più: `guasti` (i guasti della cisterna e l'incontro spostato, dal seme; di serie no), `luci` (`"normali"` o `"minime"`) e `radio` (la cisterna parla; di serie no); le usano gli esercizi 17 e 18 (capitolo 16, §16.6 e §16.17–§16.22). Anche queste tre, e `carburante_kg` di `[partenza]`, l'editor le riscrive com'erano (solo se non sono quelle di serie) |

**Gli obiettivi.** Uno di questi modi, e il gioco rifiuta il file se non ce n'è nessuno (salvo che abbia `[compiti]`, dalla 0.87.0: allora l'obiettivo sono i tratti):

| Chiave | Che cosa |
|---|---|
| `primari`, `secondari` | I ruoli degli elementi del sito da mettere fuori uso, tutti: `hpi`, `par`, `cwar`, `bcc`, `lanciatore`, `generatore`, `tps43e`, `mcc_antenne`, `mcc_bunker` e gli altri dei file dei siti |
| `sito`, `posto` | Quale sito: `posto` è il nome di uno dei `[[siti_teatro]]` dello scenario; vuoto, quello della missione |
| `colonna`, `mezzi` | Una colonna in marcia, col suo nome, e quanti mezzi fermare |
| `luogo`, `strutture` | Una voce del catalogo dei luoghi e quante sue strutture fuori uso |
| `[obiettivi.punto]` | `lat`, `lon`, `raggio_m`: una bomba entro il raggio. Con `luogo` serve solo a misurare lo scarto |
| `[obiettivi.velivoli]` | *Dalla 0.104.0.* `lat`, `lon`, `raggio_m`, `quanti`: quanti aerei o elicotteri fermi del mondo, entro il raggio dal centro, mettere fuori uso in questo volo (capitolo 12, §12.2.8). Vale prima di `luogo` e del punto; il punto, se c'è, misura lo scarto |
| `nome_primari` | Come si chiamano nel debriefing: «Antenne», «Mezzi» |
| `finestra_s` | Il tempo dalla partenza entro cui i primari vanno distrutti |
| `raggio_punto_m`, `raggio_uscita_m` | A che distanza un punto di rotta è passato (2 km nelle missioni del gioco) e a che distanza dall'ultimo la missione finisce col rientro |

Il gioco controlla quel che sa controllare: che il file si legga, che ci siano rotta e obiettivi. Non controlla che il
bersaglio si possa raggiungere: lo dice la verifica dell'editor (§14.2), e il volo.

## 14.4 Scambiarsi missioni e nastri

*Versione 0.70.0.*

Una missione è un file solo, `replay/missioni/<nome>.toml`: si manda così com'è.

- **COPIA** (a sinistra della riga degli appunti) mette la missione negli appunti del sistema, come testo: si incolla in un messaggio. **INCOLLA** (a destra) la prende dagli appunti.
- **Un file trascinato sulla finestra** del gioco, mentre si è fra gli ordini, nella partita veloce, nell'editor o nel briefing: una missione (`.toml`) si apre nell'editor; un nastro (`.prz`) va nella cartella dei replay.
- Prima di entrare, una missione si controlla: se il gioco non la sa leggere, non entra, e lo dice. Prende il suo nome; se ce n'è già una diversa con quel nome, la nuova prende un numero. I file del gioco non si toccano mai.
- **Il nastro porta la sua missione.** Dalla 0.70 il nastro di una missione che non è del gioco (dell'editor, una partita veloce, una ricevuta) ne contiene il file: si rivede quella volata, anche se dopo è cambiata o se il nastro arriva da un altro giocatore. Il gioco legge la scheda in memoria. Due registrazioni con lo stesso nome possono contenere versioni diverse della missione e si possono rivedere insieme. I nastri di prima si leggono come prima.

## 14.5 Le partite che tornano uguali

Ogni volo è deterministico: stessa missione, stessi comandi, stesso volo, al passo. È quello che fa il replay
(capitolo 15). Quel che lo lega a una missione è il **nome** del file: per le missioni del gioco basta, per le altre
il nastro porta con sé il file (§14.4). La partita veloce ha in più il **codice** (§14.1), che è la missione intera in
quattordici caratteri (quindici, dalla 0.92.0, con la lettera della qualità dell'avversario; fino a diciassette, dalla 0.101.1, con la `P` e la lettera della qualità del Patto).

Non va confuso col **codice di missione** del briefing (`{codice}`, quattro cifre): quello è il codice
d'autenticazione della sortita, da mettere sulle ruote del pannello RADIO (capitolo 12, §12.1.1), e cambia a ogni
sortita.

## 14.6 Che cosa non c'è ancora

Dalla visione (§10.8), non ancora nel gioco:

- **L'editor a strati**: le forze NATO una per una (radar, SAM, caccia in allerta e in pattuglia, orbite degli E-3,
  con allerta, dottrina e intelligence vera o sbagliata), le altre ondate sovietiche, i disturbatori. Oggi si sceglie
  solo quante difese accendere e la tensione.
- **Condizioni di vittoria e di sconfitta, trigger ed eventi** scritti a mano: l'esito lo decidono gli obiettivi.
- **Foto e carta del briefing** proprie. Il **carico consigliato** di una missione, dalla 0.75, si può scrivere nel suo file
  (`[carico]`, valido se le armi ci sono alla data: capitolo 9, §9.9), ma **solo a mano**: l'editor non ha una pagina per il
  carico. Dalla 0.88.1 però **lo conserva**: una missione che lo aveva, aperta e salvata dall'editor o copiata negli appunti,
  lo riscrive com'era, riga per riga (un numero resta un numero, `colpi = 150`; il resto resta testo, `B1 = "kab500l*1"`).
  Fino alla 0.88.0 lo perdeva e tornava al carico di serie.
- **Il codice partita** per una missione fatta a mano: c'è il nastro che porta il file, non un codice da scambiarsi.
- **I pacchetti**: un solo file con missione, foto, anteprima e controllo d'integrità. Oggi la missione è un file di
  testo da sola, e si controlla soltanto che il gioco la sappia leggere.
- **La verifica delle date** di armi e sistemi, e degli altri teatri.
- **Una libreria di missioni pronte** oltre alle quattordici del gioco e ai diciotto esercizi.
- **Gli elicotteri a terra e i reparti del foglio nell'editor** (*0.104.0*): `[obiettivi.velivoli]` e `[[reparto]]` si scrivono a mano; l'editor li conserva e li riscrive, ma non ha righe per cambiarli (§14.3).
- **La zona delle operazioni a mano libera** (*0.93.0*): l'editor ne sposta i vertici, ma non ne aggiunge e non ne toglie; `zona_testo`, la riga del foglio 2, si cambia solo nel file (spostando i vertici resta quella che era). La partita veloce non genera la zona.
- **Il rifornimento nell'editor** (*0.90.0*): la sezione `[rifornimento]` si scrive a mano; l'editor la conserva ma non ha una riga per cambiarla (§14.3).
