# E6 — Replay e statistiche

*Riferimenti: visione §10.3–10.4 e §15; concept della torretta (`docs/02_concept_torretta_ottica.md` §4.5, «Replay e
determinismo»); dossier 09 §1.3 (ricetta del determinismo); dossier 06 (la fisica delle bolle). Codice:
`engine/app/replay.*` (il nastro e il file `.prz`), `scena_replay.*`, `vista_divina.cpp`, `scena_missione.cpp`
(registrazione), `missione.*` (telemetria, esposizione, cronologia), `scena_debriefing.cpp`, `eventi_volo.hpp`,
`libretto.*`, `fatti_sortita.*`, `scena_libretto.cpp` (il libretto), `main.cpp` (riga di comando), `engine/nucleo/include/nucleo/orologio.hpp`. Volume 1: capitolo 15, capitolo 12 §12.5.*

## E6.1 Cosa simula

Il replay non è un filmato: è lo stesso volo rifatto dalla stessa simulazione con gli stessi comandi. Il file (il
**nastro**) contiene i comandi di ogni passo e mai lo stato; ogni 10 s di volo vi è scritta un'**impronta** dello
stato, che chi rivede confronta con la sua per sapere se sta guardando davvero quel volo. Le statistiche del
debriefing vengono dalla missione mentre vola, e nel replay dalla stessa missione rifatta: per questo sono uguali.

Il passo fisso, l'ordine degli aggiornamenti e l'interpolazione del disegno sono il fondamento di tutto questo e
stanno nel capitolo A1; qui si tratta del nastro, del suo controllo e di quel che se ne ricava.

## E6.2 Stato

| Funzione | Stato | Da |
|---|---|---|
| Nastro dei comandi, file `.prz`, controllo delle impronte, vista divina, linea temporale, salti, velocità, cockpit nel replay, ripresa da un istante | *nel gioco* | nodo 8 (0.8.1, 4/11/2026) |
| Regole del volo sul nastro (`PRZRPLY4`) | *nel gioco* | nodo 47 (0.47.0) |
| Stato del teatro sul nastro | *nel gioco* | nodo 27 (0.27.0) |
| Debriefing a sei pagine, telemetria a 1 Hz, tacche e figurine anche nel replay | *nel gioco* | nodo 54 (0.54.0) |
| Il file della missione sul nastro (`PRZRPLY7`) | *nel gioco* | 0.70.0 |
| Il carico e l'interfaccia al decollo sul nastro (`PRZRPLY8`); il gradino di conflitto (`PRZRPLY9`, fino alla 1.5.1) | *nel gioco* | 0.75.0; 0.85.0 |
| **Le azioni al posto dei punti dello schermo**, e la versione delle regole di un volo ripreso (`PRZRPLYA`, il formato di oggi; §E6.3.2.1) | *nel gioco* | nodo 110 (1.6.0) |
| La striscia della radio sotto la barra del replay (D80) | *nel gioco* | 0.96.0 |
| La scheda della missione letta in memoria dal nastro, conservata alla ripresa (D78); il registro del fascicolo (§E6.3.8) | *nel gioco* | revisione del 12/12/2026, sulla 0.102.1 |
| Camera libera, camere sui mezzi, segnalibri | *concept* | visione §10.4 |
| **Il libretto del pilota**: una riga per ogni volo finito, coi totali da `--libretto`; il volo chiuso con la finestra si salva (§E6.3.10) | *nel gioco*, senza schermate | nodo 117 (1.9.0) |
| **Gli obiettivi**: il catalogo in `data/obiettivi`, chi li valuta, le righe `O`, `--obiettivi` (§E6.3.11) | *nel gioco*, senza schermate né avvisi | nodo 118 (1.10.0) |
| Il quaderno: libretto, statistiche, obiettivi (§E6.3.12); la telemetria di ogni sortita e il confronto (§E6.3.13) | *nel gioco* | nodi 120 e 121 (1.14.0, 1.15.0); `docs/17`, visione §10.3 |
| Codice partita nell'intestazione | *concept* | visione §10.4, §10.8 (capitolo E5, §E5.3.9) |

Stato all'8/11/2026, versione 0.73.1; le righe dopo la 0.73.1 aggiunte alla rilettura della 0.104.0 (15/12/2026). Le regole di ogni versione, coi nastri di prima, sono nel §E6.3.1 e nel capitolo A1, §A1.3.8. Dalla 0.96.0 il debriefing ha otto pagine, dalla 1.1.0 nove (la FOTO, fra PROVE e FASCICOLO).

## E6.3 Il modello

### E6.3.1 Che cosa si registra

A ogni passo della fase di volo `ScenaMissione::passo` (`scena_missione.cpp:939–949`) fa, in quest'ordine:

```
cv = puliti(comandi del passo)
volo.passo(cv, dt);  missione.passo(volo, dt);  (guasto d'esercizio dal passo dopo)
registro.aggiungi(cv, brandeggio finale usato da questo passo)
se la missione è finita: fine_volo()   (impronta finale, esito, voto; salva il file)
se passi del nastro mod 600 = 0: registro.controllo(impronta della scena)
```

**I comandi puliti** (`RegistroComandi::puliti`, `replay.cpp:244`) sono `ComandiBanco` senza quel che non tocca la
simulazione: Invio, lampada della cabina, visiera, aiuti, opzioni, pausa, ripartenza; e con gli assi analogici
(cloche x e y, pedaliera, manetta) portati in `float` a 32 bit, che il file conserva esatti. Il brandeggio della
torretta si registra come **comando finale** già quantizzato (`Brandeggio::quantizza`: velocità a 1/4096 di campo al
secondo, passi a 1/65 536 di campo), non come movimenti di mouse, tastierino o asse (concept 02 §4.5): chi rivede con
altre regolazioni vede lo stesso volo.

**Solo i cambi.** `aggiungi` (`replay.cpp:260`) tiene un elenco di coppie (passo, comandi) e aggiunge una voce solo se
i comandi sono diversi da quelli dell'ultima; il comando di un passo è quello dell'ultimo cambio non successivo
(`al_passo`, ricerca binaria). Il passo 0 è sempre un cambio.

**Che cosa non c'è.** Nessuno stato, nessuna istantanea, nessun numero casuale: tutto si rifà dagli ingressi
(capitolo E5, §E5.3.2). Il briefing e la pausa non sono sul nastro: il nastro comincia al decollo e non vede i passi
fermi.

**Gli eventi di teatro non stanno sul nastro** (*dalla 0.88.0*, regola `eventi_088`; capitolo E5, §E5.3.13). L'annullamento, il falso allarme, l'allarme generale, gli ordini in volo che ne vengono e i turni del reparto di copertura **si rigenerano** dal seme, dalla data e dal numero della sortita: rivedendo il nastro sono gli stessi (provato sull'annullata in testata pista: il nastro rivisto è fedele e ridà lo stesso evento). La regola non è scritta sul nastro e non aggiunge bit: il formato resta `PRZRPLY9`, e la risposta a un ordine è il tasto della radio di sempre. Un nastro di versione più bassa della 0.88.0 si rivede a regola spenta: senza ordini, senza eventi, senza reparto di copertura, col calendario di allora. **Un evento forzato da riga di comando** (`--evento`) non sta sul nastro: un nastro registrato così, rivisto, non lo ritrova. Un nastro di «Poligono in casa» registrato alla 0.87.0 dice «dati diversi»: il foglio è stato corretto alla 0.88.0 (D68), e un foglio è un dato.

**La firma messa alla prova** (*dalla 0.89.0*, regola `firma_089`; capitolo E5, §E5.3.14). Un nastro di versione più bassa della 0.89.0 si rivede a regola spenta (`scena_replay.cpp`): senza piano spento, senza aereo smarrito, col calendario e il giudizio della 0.88.3. La regola non è scritta sul nastro e non aggiunge bit: il formato resta `PRZRPLY9`. **L'aereo smarrito del giorno** si rigenera dal seme e dalla data, come gli eventi della 0.88, e rivedendo il nastro è lo stesso. **Quello imposto dal foglio** («Ospite a Nohra», `[compiti] evento = "aereo_smarrito"`) sta nel foglio, e il foglio viaggia col nastro: rivisto, il nastro lo ritrova. **Quello forzato da riga di comando** (`--evento aereo_smarrito[:ora[:passaggio]]`) non sta sul nastro: un nastro registrato così, rivisto, non lo ritrova.

**La qualità dell'avversario** (*dalla 0.92.0*, regola `qualita_092`; capitolo E5, §E5.3.17). La qualità della NATO scelta per il volo sta nel campo «conflitto» dell'intestazione, dopo la chiave del gradino: «guerra_convenzionale;avversario=esperto»; di linea il campo è quello di prima, «guerra_convenzionale». La qualità del Patto non ci va: la dà il foglio, che il nastro porta per nome, o per testo se è dell'editor. La regola non è scritta sul nastro e non aggiunge bit: il formato resta `PRZRPLY9`. Un nastro di versione più bassa della 0.92.0 si rivede a regola spenta (`scena_replay.cpp`): tutto di linea, col coefficiente della sortita 1 o 0. Le forbici spostate prendono le stesse estrazioni del seme, e rivedendo il nastro i tempi sono gli stessi (provato con un nastro da scelto: fedele). **Avvertenza**: un gioco della 0.91 che apre un nastro della 0.92 non di linea non riconosce la chiave del gradino e vola col gradino di serie: il nastro diverge.

**Il rifornimento in volo, prima metà** (*dalla 0.90.0*, regola `rifornimento_090`; capitolo E5, §E5.3.16). Un nastro di versione più bassa della 0.90.0 si rivede a regola spenta (`scena_replay.cpp`): senza sonda, senza cisterna, con l'urto a cilindro per tutti e i serbatoi di prima. La regola non è scritta sul nastro. **Un bit nuovo, il formato no**: la leva della sonda col tasto (`Alt+S`) va nel **bit 61** (`B_SONDA`), che nel formato `PRZRPLY9` era libero; i nastri di prima non l'hanno, e un passo senza la leva si scrive come prima. I clic sulla leva SONDA e sul FARO SONDA vanno sul nastro come punti dello schermo, e stanno in posti che erano vuoti. **La cisterna non sta sul nastro**: è un volo del calendario, e si rigenera dal seme e dal foglio (`[rifornimento]`, che viaggia col nastro se il foglio non è del gioco). Quella dichiarata da riga di comando per le istantanee (`--rifornimento <minuti>`) non sta sul nastro. Coi dati cambiati alla 0.90.0 (`firma.toml`, `prizrak.toml`, `militari.toml`, il modello della cisterna) i nastri di prima dicono «dati diversi» e restano fedeli.

**Il cestello e il contatto** (*dalla 0.90.1*, regola `rifornimento_0901`; capitolo E5, §E5.3.16, «La correzione 0.90.1»). Un nastro di versione più bassa della 0.90.1 (la 0.90.0 compresa) si rivede a regola spenta (`scena_replay.cpp`): la cisterna vola senza tubo e segue l'orologio senza vento, come alla 0.90.0. La regola non è scritta sul nastro e non aggiunge bit: il formato resta `PRZRPLY9`. **Il cestello non sta sul nastro**: il suo stato, la turbolenza che lo muove e l'estrazione della frusta si rifanno dal seme della sortita e dai comandi, e rivedendo il nastro gli esiti dei tentativi sono gli stessi (provato su es16 col pilota di prova). Il suo stato entra nell'impronta del volo, ed è zero senza la cisterna d'un foglio. **La regola scelta `rifornimento_aiuto` sta invece sul nastro**, con le altre regole di Volo: la chiave `r_rifornimento_aiuto` nel testo delle regole (§A1.3.8), una riga in più; un nastro senza la riga vale «contatto vero». Il file nuovo `data/aerei/cisterne/upaz.toml` sta in `data/aerei`, che è fra le cartelle dell'impronta dei dati (`impronta_dati`): i nastri di prima dicono «dati diversi». L'esercizio 16 sta in `data/addestramento`, che non è nell'impronta.

**L'appuntamento, la notte, la radio, i guasti** (*dal nodo 91*, regola `rifornimento_091`; capitolo E5, §E5.3.16, «Il nodo 91»). Un nastro di versione più bassa della 0.91.0 si rivede a regola spenta (`scena_replay.cpp`): la cisterna e il cestello della 0.90.1, senza appuntamento, guasti, luci minime, radio del rifornimento né contatti sbagliati, e col carburante di serie alla partenza. La regola non è scritta sul nastro e non aggiunge bit: il formato resta `PRZRPLY9`. **Gli eventi della cisterna non stanno sul nastro**: il guasto del giorno, l'incontro spostato e la quota per le nubi si rifanno dal seme della sortita, dal foglio e dal meteo, come gli eventi di teatro del nodo 88; i contatti sbagliati dal seme del cestello e dai comandi. Le frasi della radio vengono dal tasto 5, che sta sul nastro. Gli ordini, le frasi e le prove della radio stanno fuori dall'impronta del volo. Rivedendo i nastri di es17 ed es18 del pilota di prova il volo torna (provato). I dati cambiati (`upaz.toml`, `firma.toml`, in `data/aerei`) fanno dire «dati diversi» ai nastri di prima; `eventi_teatro.toml` sta in `data/scenari`; es17 ed es18 stanno in `data/addestramento`, che non è nell'impronta.

**Il fascicolo e le missioni del sospetto** (*dalla 0.96.0*, regola `fascicolo_096`; capitolo E5, §E5.3.21). Un nastro di versione più bassa della 0.96.0 si rivede a regola spenta (`scena_replay.cpp`): senza fascicolo (la pagina dice che non c'è), senza l'incidente con allerta e il volo verso Berlino Ovest, col calendario e il giudizio della 0.95, e con la pagina PROVE com'era. La regola non è scritta sul nastro e non aggiunge bit: il formato resta `PRZRPLY9`. **Gli eventi del giorno nuovi non stanno sul nastro**: si rifanno dal seme del teatro e dalla data, come gli altri. **I voli dichiarati e l'incidente del foglio** stanno nel foglio («Non essere la spiegazione», «Scorta che non c'è»), e il foglio viaggia col nastro. **Quelli forzati da riga di comando** (`--evento incidente[:ora]`, `--evento tempelhof[:ora]`) non ci stanno: un nastro registrato così, rivisto, non li ritrova. **Il fascicolo** non entra nell'impronta: si ricompone a fine volo dai fatti e dal seme, e lo stesso volo rivisto dal nastro dà lo stesso fascicolo (provato su «Non essere la spiegazione»). Con `--irst` il pilota dei tratti accende l'IRST col suo interruttore, e quel comando sta sul nastro come un clic. L'impronta del pilota di prova su «Porta aperta» è invariata: un suo nastro dichiarato 0.96.0 o 0.95.0 è fedele in tutti e due i casi.

**L'avversario in pace e in crisi** (*dalla 0.97.0*, regola `avversario_097`; capitolo E5, §E5.3.22). Un nastro di versione più bassa della 0.97.0 si rivede a regola spenta (`scena_replay.cpp`): il calendario, i reparti e il briefing della 0.96, senza missioni di crisi, senza dispersione né esche, senza righe «DIFESE». La regola non è scritta sul nastro e non aggiunge bit: il formato resta `PRZRPLY9`. **La dispersione, l'informazione e le esche non stanno sul nastro**: si rifanno dal seme del teatro, dal giorno e dall'ora, come gli eventi del giorno. **L'ora della scoperta** sta nello stato del teatro, che va già nell'intestazione del nastro (`testa.stato`): dalla 0.97 il testo dello stato può avere la riga `Y|<ore>`, scritta solo se la NATO ci ha scoperti (capitolo E5, §E5.3.4). Un volo di crisi intero rigiocato dal nastro torna fedele (provato in `prove_avversario_097.cpp`).

**L'avversario in guerra** (*dalla 0.98.0*, regola `avversario_098`; capitolo E5, §E5.3.23; E4, §E4.17). Un nastro di versione più bassa della 0.98.0 si rivede a regola spenta (`scena_replay.cpp`): col teatro in guerra aperta il cielo chiuso della 0.55, senza missioni di guerra, scorte separate, nessuna incursione e nessun fuoco amico al rientro; in guerra limitata il calendario della 0.97. La regola non è scritta sul nastro e non aggiunge bit: il formato resta `PRZRPLY9`. **Il cielo di guerra, le incursioni e il fuoco amico non stanno sul nastro**: si rifanno dal seme e dal calendario del giorno; la guerra aperta sta nello stato del teatro, nell'intestazione del nastro (`testa.stato`). Un volo nel cielo di guerra rigiocato dal nastro torna fedele, con gli stessi abbattuti, e «Porta aperta» rigiocata da un nastro dichiarato 0.98.0 o 0.97.0 pure (provato in `prove_avversario_098.cpp`). Da riga di comando `--guerra-aperta`, con `--teatro-ore`, mette il teatro già in guerra aperta (E5, §E5.3.13).

### E6.3.2 Il file `.prz`

Formato in fondo a `replay.cpp:434–442`, scritto da `in_byte` (`:280`) e letto da `da_byte` (`:325`). Tutti i numeri
interi in little endian (byte meno significativo prima); **varint**: 7 bit per byte, il bit alto dice «continua»;
**zigzag** per gli interi con segno, `(v << 1) ⊕ (v >> 63)`, così i piccoli negativi restano corti; testi come
varint della lunghezza + byte UTF-8.

| Campo | Codifica | Note |
|---|---|---|
| Magia | 8 byte `PRZRPLYA` | si leggono anche `3`–`9` (sotto) |
| Versione del motore | testo | `1.6.0`, ≤ 64 byte |
| Missione | testo | nome del file senza estensione; solo `A–Z a–z 0–9 _ -`, ≤ 64 byte |
| Impronta dei dati | u64 | capitolo E5, §E5.3.9: 14 cartelle dalla 0.73.1, 11 prima |
| Seme della difesa | u64 | quello dello scenario, 1986 |
| Impronta finale | u64 | della scena alla fine; 0 se il volo non è finito |
| Fine, esito, voto | 3 × u8 | `FineMissione`, `EsitoMissione`, 0–5 |
| Passi | u32 | 1 … 5 184 000 (24 h a 60 passi al secondo) |
| Piano al decollo | varint n ≤ 64, poi per punto: nome (testo), x, y, tempo (3 × double IEEE 754), id (varint ≤ 10⁶) | la rotta come l'ha lasciata il briefing |
| Stato del teatro | varint + byte, ≤ 1 MiB | testo di `StatoTeatro` (E5, §E5.3.4); vuoto: teatro intatto |
| Regole | varint + byte, ≤ 4096 | `chiave=valore`; vuoto: quelle vere (E5, §E5.3.7) |
| File della missione | varint + byte, ≤ 256 KiB | solo per le missioni che non sono in `data/missioni` |
| Gradino di conflitto (formato 9) | varint + byte, ≤ 64 byte | dopo il carico e l'interfaccia al decollo del formato 8 (due testi, varint + byte, che questa tabella non elencava): la chiave del gradino (E5, §E5.3.10); dalla 0.92.0 seguita da «;avversario=<chiave>» se la qualità della NATO non è di linea, al più 48 byte in tutto (E5, §E5.3.17); vuoto nei nastri di prima |
| Versione delle regole (formato A) | varint + byte, solo cifre e punti | di quale versione il volo segue le regole; vuota: di quella che ha scritto il nastro. Più bassa solo in un volo ripreso da un nastro di prima (§E6.3.6) |
| Controlli | varint n, poi n × u64 | n deve essere ⌊passi / 600⌋ |
| Cambi | varint n (1 ≤ n ≤ passi), poi per cambio: passi dal cambio prima (varint; 0 il primo, > 0 gli altri), bit (varint), parti | |

**I bit di un cambio** (`enum Bit`, in testa a `replay.cpp`; 53 bit, dal bit 0, fino alla 0.74; alla 0.90 i bit 0–61):

| Bit | Che cosa |
|---|---|
| 0–8 | campo stretto, largo, in ciclo; asservire; torretta; baie; laser; sgancio; fine della missione |
| 9–14 | altro MFD; ingrandisci (G); indietro; postbruciatore; orizzonte; quota |
| 15–17 | cloche, pedaliera, manetta analogiche (quale dispositivo comanda) |
| 18 | segue un byte di direzioni: x, y, pedale, manetta, 2 bit ciascuna (valore + 1; 3 è un errore) |
| 19 | segue il brandeggio finale: 4 zigzag (vel_x, vel_y × 4096; passo_x, passo_y × 65 536) |
| 20–23 | seguono gli assi diversi da zero: cloche x, cloche y, pedaliera, manetta, `float` a 4 byte |
| 24 | segue l'azione del clic, del trascinamento o della rotella (§E6.3.2.1). Fino al formato 9: il punto, tipo (u8, 1–5), x, y (zigzag, tagliati a −1…640 e −1…480: limiti fissi, della tela di allora) |
| 25 | segue il tasto dell'MFD (u8, 0–9) |
| 26 | segue la vista scelta (testo) |
| 27 | segue un «punta la torretta qui» (3 double) |
| 28–31 | circuitazione; togli il punto; pagina dello stato; segue l'azione della carta trascinata col destro (fino al formato 9: 2 zigzag, ±100 000 punti) |
| 32–39 | aggancio; bersaglio dopo; prima; asservi allo scelto; segna il punto; canale; sportello; SAU fuori |
| 40–52 | carrello, flap giù, flap su, aerofreno, carrello d'emergenza, autenticazione, blocco, freni, freno fermo, paracadute, guida all'atterraggio, scarico, eiezione |
| 53–58 | dalla 0.76: grilletto, primo scatto, brandeggio al cursore dell'HUD, modo vicino, griglia, IFF (capitolo A1, §A1.3.7) |
| 59, 60 | il getto (0.75); il lancio delle contromisure (0.83) |
| 61 | dalla 0.90: la leva della sonda (`B_SONDA`) |
| 62 | dalla 1.1.0: lo scatto del ФКП tenuto (`B_SCATTO`; `K`, `*` del tastierino, X del gamepad). Libero 63. Un motore di prima della 1.1.0 rifiuta un nastro che lo usa |
| — | dalla 1.2.0 nessun bit nuovo: i comandi del «Rakurs» sono i tasti della pagina RIC (`B_TASTO`), il contenitore è una riga del carico nell'intestazione («B1=rakurs»). Un motore di prima della 1.2.0 rifiuta quel carico (`verifica`: «l'arma rakurs non c'è») |
| — | dalla 1.3.0 nessun bit nuovo: la pagina FASC, le spunte e le dichiarazioni sono tasti dell'MFD (`B_TASTO`); l'assistenza «nome automatico» spenta va nelle regole dell'intestazione (`r_nome_automatico=0`), che si scrivono anche quando il resto è di serie. Un motore di prima della 1.3.0 la ignora (resta di serie) |
| — | dalla 1.4.0 nessun bit nuovo: il rientro e il tavolo luminoso stanno dopo il volo, e il loro lavoro va nel file `.tav` accanto al nastro (sotto). L'assistenza «fascicolo senza errori» accesa va nelle regole dell'intestazione (`r_fascicolo_esatto=1`), solo quando è accesa: le regole scritte prima restano uguali byte per byte. Un motore di prima della 1.4.0 la ignora |

**Il controllo all'apertura** (`da_byte`): la lettura si ferma alla prima incoerenza e lancia un errore con la causa
(«il file è tagliato», «un passo con bit sconosciuti», «i passi dei comandi non tornano», «ci sono byte in più in fondo
al file»…). Il nome della missione diventa un percorso, quindi niente `/` né `..`. Un file con un byte cambiato o si
rifiuta o resta un nastro leggibile coi campi nei loro intervalli: non si apre mai a metà.

**Le versioni del formato.** Le magie dicono che cosa c'è e come rivederlo com'era stato volato:

| Magia | Fino a | Differenze alla lettura |
|---|---|---|
| `PRZRPLY3` | nodo 46 | senza regole; si aggiunge `r_traffico_aereo=0`, `r_traffico_militare=0`, `r_caccia=0` |
| `PRZRPLY4` | nodo 48 | con le regole; stesso traffico spento |
| `PRZRPLY5` | nodo 52 | senza i militari: `r_traffico_militare=0`, `r_caccia=0` |
| `PRZRPLY6` | 0.69 | uguale al 7, senza il file della missione |
| `PRZRPLY7` | 0.70 | col file della missione |
| `PRZRPLY8` | 0.75 | col carico di missione e l'interfaccia al decollo |
| `PRZRPLYA` | oggi (1.6.0) | con le azioni al posto dei punti, e con la versione delle regole (§E6.3.2.1). Un motore di prima della 1.6.0 lo rifiuta |
| `PRZRPLY9` | 1.5.1 (dalla 0.85) | col gradino di conflitto scelto (capitolo E5, §E5.3.10); dalla 0.92.0 nello stesso campo, dopo il gradino, «;avversario=<chiave>» se la qualità della NATO non è di linea (E5, §E5.3.17): il formato non cambia |

I formati 1 e 2 (prima del nodo 27) non si leggono più: «non è un file di replay di questa versione».

#### E6.3.2.1 Le azioni, non i punti (*dal nodo 110, 1.6.0*)

**Perché.** Fino alla 1.5.1 un clic stava sul nastro come punto della tela 640 × 480: spostato un pannello, lo stesso punto cadeva su un altro
comando e il volo cambiava. Dalla 1.8.0 la tela è 960 × 540 e tutto il cockpit ha cambiato posto (`docs/14` §2): i nastri di prima restano fedeli. Dalla 1.11.0 hanno cambiato posto e misura anche la carta `F3`, le console e il pieno schermo (il nodo 113). Dalla 1.6.0 sul nastro va **che cosa
vuol dire** il clic. La simulazione (`VoloProva::applica`) non riceve più coordinate dello schermo.

**La strada di un clic.**

```
punto della tela + stato dell'interfaccia + geometria  →  interprete  →  azione  →  applica  →  stato
                                                                          └→ nastro
```

- L'**interprete** (`engine/app/interprete_clic.*`) è una funzione senza effetti: legge vista, ingrandimento, pagina, carta, posizioni e le due
  prese (il punto del piano, la manetta), e dà un'azione, o niente. Lavora **dentro** il passo, dove prima si eseguiva il clic, perché un tasto o un cambio di vista
  dello stesso passo valgono prima del clic.
- La **geometria** (`grafica/geometria_clic.hpp`) è l'elenco dei rettangoli. Ce ne sono due: quella dello schermo di oggi (`geometria_schermo`, dal
  cockpit e da `prizrak.toml`), per chi gioca; e **`GeometriaNastro640`** (`geometria_nastro_640.cpp`), coi numeri della tela 640 × 480 **scritti nel
  codice**, per i punti dei nastri fino alla 1.5.1 e, dalla 1.8.0, per gli angoli di mira del casco dei nastri fino alla 1.7.0 (regola `tela_960`). La seconda non si cambia più, e una prova ne tiene l'impronta; per i nastri di prima della 0.83.1 ha anche la tabella dei pannelli di allora.
- Un clic che non prende niente (fuori dalla tela, sul mondo, su un pannello senza comandi) **non lascia traccia**. Un tasto cliccato è **una** azione sola,
  anche se cambia pure l'MFD attivo.
- Un passo ha al più **due** azioni: quella del clic (bit 24) e quella del trascinamento col destro (bit 31, solo le tre delle carte), che vale per prima.

| N. | Azione | Sul nastro dopo il tipo (u8) | Da che cosa nasce |
|---|---|---|---|
| 1 | `tasto` | u8: 10 · MFD + tasto | clic su un tasto degli MFD, nella vista, nella finestra a 2× o a pieno schermo (dalla 1.11.0 anche sull'altro MFD, accanto) |
| 2 | `comando` | nome, quale rettangolo (u8), verso (u8: 0 indietro, 1 premuto, 2 avanti, 3 segue la posizione 0–1, `double`), u, v (`float`) | clic su un comando o uno strumento di un pannello. u e v, da 0 a 1 dentro il rettangolo, servono solo al cartellino della lettura |
| 3 | `ingrandisci` | zona, livello (u8, 2 o 3), u, v (`float`) | rotella avanti su una zona: attorno a quale punto si apre la finestra |
| 4 | `indietro` | — | rotella indietro: un livello in meno |
| 5 | `manetta` | posizione 0–1 (`double`) | manetta trascinata nella F8 |
| 6 | `rilascia` | — | tasto lasciato dopo un trascinamento, con un punto o la manetta in mano |
| 7 | `piano_clic` | x, y, raggio (3 `double`, metri) | clic su una carta: prende il punto entro il raggio, o ne fa uno |
| 8 | `piano_trascina` | x, y (`double`, metri) | il punto preso segue la mano |
| 9 | `piano_sposta` | x, y del centro (`double`, metri) | destro sulla pagina PIAN |
| 10 | `carta` | x, y del centro (`double`, metri), u8: 2 · livello (0–5) + segue | carta F3: rotella, destro, tasto SEGUI |
| 11 | `carta_mfd` | x, y (`double`, metri) | destro sulla pagina CART: di quanto è scostata dall'aereo |
| 12 | `blocco_foglio` | u8, 0–3 | linguetta del blocco appunti |
| 13 | `blocco_spunta` | u8, 0–26 | voce della lista |

Le posizioni sul mondo sono in **metri, in doppia precisione**: è il numero che la simulazione usava già, calcolato dal punto, quindi l'impronta non cambia. Per la carta F3
c'è il **livello** d'ingrandimento e non i metri per pixel, che sono di una tela; il centro è quello già fermato ai bordi. *Dalla 1.11.0* il riquadro della carta è un altro, e lo stesso livello mostra un po' più o un po' meno teatro: chi rivede un nastro della 1.10.0 vede la stessa
zona, coi punti del piano negli stessi metri. Per i nastri a punti il volo tiene una seconda carta nel riquadro di allora (`carta_640_`), mossa insieme alla prima.

**Alla lettura** ogni campo si controlla: tipo da 1 a 13, comando e zona che esistono, posizioni e frazioni fra 0 e 1, metri finiti e sotto 10⁸, livelli e voci nei
loro intervalli; altrimenti il nastro si rifiuta con la causa.

**I nastri di prima** (formati 3–9) si leggono come sempre, coi punti: li traduce l'interprete con `GeometriaNastro640`, un passo alla volta, con lo stato di
quel momento. Non si convertono e il file non si tocca. Il cartellino della lettura e il lampo del comando premuto si disegnano dove il comando sta **oggi**: nei nastri di prima della
0.83.1 possono quindi cadere in un altro punto rispetto ad allora. È solo disegno.

**La grandezza.** Un clic a punti costa 3–5 byte; un'azione da 1 byte (`indietro`) a 25 (`piano_clic`), un comando di solito 15–25. Misure del 22/12/2026, stessi gesti registrati con le due versioni: un volo di
1401 passi con ogni gesto passa da 3864 a 5523 byte; quattro voli di circa 9000 passi con clic a caso, per lo più a vuoto, da circa 46 000 a circa 18 000; «Porta aperta» del pilota di prova, che non
clicca, da 388 607 a 388 608 (il campo delle regole, vuoto).

### E6.3.3 Quanto pesa

```
dimensione ≈ intestazione (≈ 60 byte con la magia + circa 28 per punto del piano) + stato + regole + missione
             + 8 · ⌊passi/600⌋ + Σ_cambi (1 + |varint dei bit| + parti)
```

Un cambio da tastiera (un tasto premuto o lasciato) costa 2–4 byte; un passo con la cloche analogica che si muove
porta i suoi assi, 4 byte l'uno. Misure dell'8/11/2026:

| Nastro | Passi | Cambi | Byte | Byte per cambio |
|---|---|---|---|---|
| «Porta aperta» col pilota di prova, 0.73.0 (`--salva-replay`) | 26 520 (442,0 s) | 26 498 | 358 381 | 13,5 |
| «Porta aperta» col pilota di prova, 0.72.6 | 26 514 (441,9 s) | 26 492 | 358 287 | 13,5 |
| «Porta aperta» della regia, 0.67.0 (`data/regia/porta_aperta.prz`) | 25 478 (424,6 s) | 25 456 | 344 802 | 13,5 |
| Solo intestazione, «Porta aperta», 0 passi | 0 | 0 | 201 | — |

Il pilota di prova cambia i comandi quasi a ogni passo: è il caso peggiore, circa 0,8 kB per secondo di volo. Il
file non è compresso.

### E6.3.4 Che cosa rende il nastro fedele

Il nastro funziona perché, dati gli stessi ingressi, la simulazione arriva allo stesso stato bit per bit. Le
condizioni generali (passo fisso, ordine fisso degli aggiornamenti, niente FMA con `-ffp-contract=off`, nessuna
dipendenza dall'orologio della macchina) sono nel capitolo A1 e nel dossier 09 §1.3. Quel che riguarda il nastro:

1. **Lo stesso punto di partenza.** `ScenaMissione::decolla` (`scena_missione.cpp:711`) rifà la missione come al primo
   decollo senza ricaricare i dati: `nuova()` rimette partenza, regole, interfaccia (`azzera_interfaccia`: vista dal
   muso, pagine CART e TV, carta a 40 km, frequenze di serie), rotta, carta del giorno, ora, meteo, Sole, turbolenza.
   Il replay rimette prima le regole del nastro, lo stato del teatro e il piano di volo al decollo
   (`ScenaReplay::ScenaReplay`, `scena_replay.cpp:41–107`).
2. **La stessa missione.** Dalla versione 7 del formato la scheda, quando presente, ha la precedenza e si legge in memoria. Si conserva anche alla ripresa. Per i nastri senza scheda si cerca prima in `data/missioni`, poi in `replay/missioni`. Se manca il file di una partita veloce si prova a rigenerarlo dal codice. Senza una missione valida il replay non si apre.
3. **Le stesse regole del mondo di allora.** Quel che è cambiato dopo si spegne secondo la versione scritta nel
   nastro, senza scriverlo sul nastro (`scena_replay.cpp:66–103`):

| Versione del nastro | Come si rivede |
|---|---|
| < 0.55 | guerra aperta forzata |
| < 0.58 | struttura indistruttibile (`struttura = 2`) |
| < 0.58.1 | motori e serbatoi semplificati |
| < 0.59 | partenza in volo, senza ruote sul suolo |
| < 0.59.1 | fisiologia spenta |
| < 0.66 | senza ammaraggio; terreno spianato solo alla Sosna |
| < 0.70 | carrello di 2,0 m; l'uscita U dov'era (`uscita_fino_alla_0_69`) |
| < 0.72 | senza l'E-3 col suo radar |
| < 0.72.4 | comandi del cockpit scollegati |
| < 0.72.6 | senza le correzioni della 0.72.6 (luci viste dai civili, radar degli F-4, deriva dal seme della sortita, RSBN che emette) |
| < 0.72.7 | la firma sui bordi delle configurazioni come allora (`correzioni_0727`, C3); il passo lo sceglie l'analisi (`passo_esatto`, punto 6) |
| < 0.73 | la balistica della 0.72: Eulero semi-implicito senza meteo, eiettore a 6 m/s, la KAB di prima (`balistica_073`, D1 e D2) |
| < 0.73.1 | senza le correzioni della 0.73.1 (`correzioni_0731`): cielo fisso fermo e senza celle, nubi a tre volte il vento al suolo verso ovest, radar distrutti che informano centro e catena, ogni bomba che libera le armi NATO, esercizi al 17 ottobre (E2, E4, E5) |

4. **Estrazioni che non dipendono dall'ordine.** I numeri casuali sono funzioni pure di seme e chiavi (E5, §E5.3.2):
   aggiungere un sottosistema non sposta le estrazioni degli altri.
5. **Fuori dall'impronta** quel che è solo per chi guarda o ascolta: disegno e bolle della vista divina, suoni, voci,
   radio in cuffia, il registro delle prove, la telemetria del debriefing, la striscia del compito degli esercizi.
6. **Lo stesso passo `dt`.** Il nastro non scrive il `dt`, perché lo dice la versione. Dalla 0.72.7 ogni strada,
   finestra, istantanee, prove e regia, dà alla simulazione 1/60 s esatto (`Orologio::passo()`, `orologio.hpp:34`;
   l'orologio conta ancora in 16 667 µs interi). Fino alla 0.72.6 la finestra dava 16 667 µs = 0,016667 s, e un nastro
   registrato giocando tornava solo in finestra: misurato l'8/11/2026, 70 s di «Porta aperta» rivisti con l'altro passo
   **divergevano a 10 s**, al primo controllo. Per un nastro di prima della 0.72.7 l'analisi lo prova a 1/60 e, se un
   controllo o l'impronta finale non torna, lo rilegge da capo a 16 667 µs (regola `passo_esatto` spenta,
   `ScenaReplay::riprova_passo`); se non torna nessuno dei due, lo rivede a 1/60 e lo dice divergente. Chi guarda vede
   solo la barra dell'analisi, che non torna indietro. Il meccanismo è nel capitolo A1, §A1.3.8.

### E6.3.5 L'impronta della scena e il controllo

**L'impronta** (`ScenaMissione::impronta`, `scena_missione.cpp:904`):

```
I_scena = I_volo ⊕ (fase << 56) ⊕ fine
I_volo  = I_aereo ⊕ I_torretta ⊕ passi ⊕ I_difesa ⊕ I_colonne ⊕ I_strutture ⊕ I_avionica
          → poi, per ogni bomba in volo, ogni punto di rotta, il punto prossimo, ogni radar civile,
            ogni centro (quadro ⊕ controllore << 1):   h ← (h ⊕ valore) · 1099511628211
          ⊕ I_sistemi ⊕ I_configurazione ⊕ I_autenticazione ⊕ I_struttura
          ⊕ (KAB rimaste << 48) ⊕ (danni << 52)                              (volo_prova.cpp:2436)
I_aereo = FNV-1a a parole di 64 bit sui bit di x, y, z, u, v, w, q₀–q₃, p, q, r, carburante, giri, deflessione
          (+ w della turbolenza se attiva)                                    (volo.cpp:780)
```

Per una bomba e un punto di rotta entra la somma delle coordinate (`x + y + z`, `x + y`), non le coordinate una per
una. Molti sottosistemi danno 0 finché non succede niente («da integri l'impronta è zero»): così un sottosistema
nuovo che resta a riposo non cambia l'impronta dei voli in cui non interviene.

**I controlli.** Ogni 600 passi (`PASSI_CONTROLLO`, 10 s) il registro aggiunge `I_scena`; alla fine del volo, prima del
salvataggio, scrive `impronta finale`, fine, esito e voto. Il numero dei controlli deve essere ⌊passi/600⌋: l'ultimo
spezzone sotto i 10 s è coperto solo dall'impronta finale.

**L'analisi.** All'apertura `ScenaReplay` rifà tutto il nastro senza disegnarlo (`avanza_fino`, `scena_replay.cpp:139`):
a ogni passo multiplo di 600 confronta la sua impronta con quella scritta; la prima differenza fissa `divergenza` al
tempo di quel controllo; alla fine confronta l'impronta finale (se non è 0) e, se non torna, la divergenza è la durata
(`fine_analisi`, `:122`). Poi ricava eventi e strisce, e riparte da capo per la riproduzione. Il controllo si fa solo
in analisi: la scritta in alto vale per tutto il nastro.

| Condizione, nell'ordine | Scritta |
|---|---|
| `divergenza` | DIVERGE A hh:mm:ss (l'ora della missione al controllo che non torna) |
| impronta dei dati del nastro ≠ quella dei dati di chi guarda (per un nastro < 0.73.1, quella calcolata come allora) | ALTRI DATI, STESSO VOLO |
| versione del nastro ≠ versione del gioco | ALTRA VERSIONE, STESSO VOLO |
| vista diversa dalla divina | F4 VISTA DIVINA · G IL PILOTA |
| altrimenti | NASTRO FEDELE |

(`vista_divina.cpp:560–564`.) Dalla 0.73.1 l'impronta dei dati conta anche `mondo`, `carta` e `traffico_aereo`: per un nastro
di versione < 0.73.1 `ScenaReplay` (`scena_replay.cpp:78–83`) la confronta con `impronta_dati_0730`, quella delle undici
cartelle di allora, calcolata nella stessa lettura; così un nastro di prima sugli stessi dati non scrive ALTRI DATI.
L'impronta dei dati non entra nell'impronta della scena: controlli e fedeltà non cambiano. «Stesso volo» vuol dire che tutte le impronte sono tornate pur con dati o versione
diversi.

**Che cosa garantisce.** Con 44 controlli su 442,0 s, un nastro alterato viene scoperto entro 10 s di volo dal punto
in cui il volo comincia a cambiare; due stati diversi con la stessa impronta a 64 bit sono possibili ma improbabili, e
l'impronta non copre tutto lo stato (la telemetria, le prove e la radio no). Il controllo dice che *questo* volo è
quello del nastro, non che il nastro sia autentico: non c'è firma.

### E6.3.6 Rigiocare, saltare, riprendere

`ScenaReplay` ha quattro stati (`scena_replay.hpp`): **analisi**, **riproduzione**, **ricerca**, **ripreso**.

- **Analisi e ricerca a pezzi**: a ogni passo della finestra si rifanno passi del nastro per al più 10 ms
  (`BUDGET_MS`, `scena_replay.cpp:279`), controllando l'orologio ogni 32 passi: la finestra resta viva e la barra
  avanza. `completa()` finisce tutto in una volta (lo usano prove e istantanee).
- **Riproduzione**: `accumulo += velocità` a ogni passo della finestra, e si rifà un passo del nastro per ogni unità
  intera: a ×¼ un passo ogni quattro, a ×16 sedici per passo. L'interpolazione del disegno tiene conto della velocità:
  `α = clamp(accumulo + α_finestra · velocità, 0, 1)`, 1 in pausa e in ricerca.
- **Salti** (`salta`, `:160`): l'obiettivo è `lround(secondi · 60)` tagliato fra 0 e la durata. Avanti si prosegue;
  indietro si rifà da capo (`decolla()`, cursore 0), perché gli stati non si salvano. Agli eventi si arriva 2 s prima
  (`ANTICIPO_SALTO_S`).
- **Ripresa** (`riprendi`, `:203`): solo se la missione rifatta è ancora in volo. Da lì `ScenaReplay::passo` passa i
  comandi di chi gioca alla missione viva, che li aggiunge al **suo** registro: il registro conteneva già i passi del
  nastro rifatti fin lì, quindi il nastro nuovo è il volo vecchio fino a quel passo e quello nuovo dopo, con controlli
  e impronta finale propri. Il file d'origine non si tocca. *Dalla 1.6.0* il nastro nuovo è sempre ad azioni, anche per la parte che viene da un nastro a punti, e porta la
  **versione delle regole** del nastro d'origine: chi lo rivede spegne le stesse regole (e lo stesso terreno, la stessa guerra, la stessa uscita), e il volo è fedele dall'inizio. Chi riprende clicca sui
  pannelli di oggi. Fino alla 1.5.1 il nastro ripreso da uno di una versione più bassa portava solo la versione nuova, si rivedeva con tutte le regole accese e divergeva.
- **Dal debriefing**, `R` apre un `ScenaReplay` sul registro in memoria (`scena_missione.cpp:1022`): non rilegge il
  file.

### E6.3.7 Vista divina e linea del tempo (per quel che serve al modello)

Il disegno non tocca lo stato: le prove lo verificano disegnando tutte le viste e ritrovando le stesse impronte (§E6.7).

- **La bolla di scoperta** di un radar è `Radar::bolla` (`radar.cpp:393`) con 72 raggi, uno ogni 5°
  (`vista_divina.cpp:132`): per ogni direzione il primo tratto di distanze in cui un bersaglio come il Prizrak adesso
  (quota, assetto, velocità, baie) avrebbe Pd ≥ 0,5 a un passaggio. Usa `Radar::stima`, cioè la stessa fisica del
  passaggio vero senza l'estrazione: SNR richiesta per Pd 0,5 e la Pfa del radar, distanza trovata raddoppiando da 2 km
  e poi con 9 bisezioni, notch Doppler guardato a 20 km, limiti di elevazione, terreno su 12 campioni e due bordi
  raffinati. La fisica è nel capitolo C1 (e C2 per terreno e Doppler). Si rifanno 16 raggi a fotogramma, a turno;
  dopo un salto tutte.
- **La probabilità cumulata** del pannello, per radar: `P = 1 − Π_k (1 − Pd_k)` su tutti i passaggi del fascio fin
  qui (`vista_divina.cpp:412`); sale a ogni giro e non scende. Le scoperte sono il conto delle estrazioni vere.
- **I lobi della firma**: 72 direzioni, raggio `34 px · clamp((log₁₀ σ + 2) / 3,6, 0,03, 1)`, cioè da 0,01 m² al
  centro a 10^1,6 ≈ 40 m² sul bordo (`vista_divina.cpp:226`), con σ nella banda e dall'elevazione del radar scelto
  (capitolo C3).
- **Le strisce dei radar** sulla linea del tempo: 576 colonne su tutta la durata; per colonna il livello più alto fra
  i passaggi che vi cadono: 1 valutato, 2 Pd ≥ 0,05, 3 ≥ 0,25, 4 ≥ 0,5, 5 ≥ 0,75, 6 scoperto (`scena_replay.cpp:155–166`).
- **La striscia della radio** (le ultime frasi sentite) nelle viste del pilota ed esterne del replay scende di 16 punti, sotto la barra in alto (`VoloProva::testata_replay(16)`; *dalla 0.96.0*, D80, solo disegno); nel volo ripreso da un istante, dove la barra non c'è, resta in cima. Fino alla 0.95 la barra la copriva.
- **Le tacche** sono gli eventi della cronologia della missione rifatta, classificati da `classifica_evento`
  (`eventi_volo.hpp:28`): una regola di testo dà genere, gravità (da 15 a 100) e figurina; l'altezza della tacca è
  piena da 70, ⅔ da 50, ⅓ da 30, un punto sotto. È la stessa regola del debriefing. La gravità non entra nel voto ed è
  una scelta d'aspetto senza fonte.

### E6.3.8 Statistiche e debriefing

Il fascicolo riassume le righe DANNI e RADIO della cronologia di EVENTI. Per ogni gruppo mostra il numero di righe e il primo e ultimo orario, oppure un solo orario per la voce unica. Il conteggio riguarda annotazioni, anche più di una nello stesso secondo. L’attribuzione del volo riprende il giudizio delle prove nel fascicolo, distinto dal voto di missione. Il resoconto non deduce chi ha causato un danno.

Tutto quel che il debriefing mostra viene da `Missione` mentre vola (`missione.cpp:216–390`), quindi anche dal replay,
che rifà la missione: è il senso della visione §10.4, «statistiche e debriefing nascono dalla stessa traccia del
replay». Niente di questo entra nell'impronta.

**La telemetria** (dalla 1.15.0 resta anche in un file, §E6.3.13): un `CampioneVolo` al secondo, al primo passo di ogni secondo (`passi mod 60 = 1`,
`missione.cpp:222`), con posizione, quota del suolo, velocità indicata, Mach, variometro, fattore di carico,
incidenza, rollio, beccheggio, prua, giri, postbruciatore, carburante (in `float`) e tre contatori: radar con la
traccia (più gli E-3), illuminatori agganciati, contatti della Beryoza. Anche la scia della rotta (`traccia`) è al
secondo.

**La pagina SOMMARIO** (`scena_debriefing.cpp:271–297`), su n campioni:

```
durata                 = tempo della missione
percorsi (km)          = Σ_i √((x_i − x_{i−1})² + (y_i − y_{i−1})²) / 1000         (orizzontale, campioni a 1 s)
sul suolo: media       = Σ (z − suolo) / n;     minima = min (z − suolo)
sotto 300 m, sotto 150 = numero di campioni con z − suolo < 300 (< 150), in secondi
velocità massima       = max IAS · 3,6 km/h e max Mach;   fattore di carico = min nz / max nz
in traccia             = numero di campioni con almeno un radar (o E-3) in traccia, in secondi
carburante al rientro  = carburante all'ultimo passo
bombe                  = impatti, e per ognuno la distanza dal primario più vicino (o dal punto, o dal mezzo della colonna)
```

**L'esposizione** (pagina RADAR): per radar i secondi con la traccia (`Σ dt` a ogni passo), il primo istante, i
passaggi, le scoperte, la distanza minima; gli E-3 in coda, uno per nome. **La cronologia** è l'unione, ordinata in modo
stabile per tempo, degli eventi della missione (punti, scoperte, perdite di traccia, illuminazioni, fasi, fine) e del
registro della scena (sganci, impatti, danni, lanci, radio…) (`cronologia`, `missione.cpp:558`).

**Le prove** (pagina PROVE) vengono dal registro delle prove del volo, giudicato a fine volo (capitolo E4); **il
voto** e l'esito sono quelli di E5, §E5.3.8.

### E6.3.9 Strumenti da riga di comando

Non c'è un programma a parte per i nastri: `engine/build/replay` è la cartella in cui il gioco salva i nastri quando
lo si lancia da `engine/build`, non un eseguibile. Tutto passa da `engine/build/prizrak` (`main.cpp:414–536`):

| Opzione | Che cosa fa |
|---|---|
| `--replay <file.prz>` | apre il gioco sul nastro; Esc esce dal programma |
| `--istantanea-replay <out.bmp> <file.prz> [s]` | senza finestra: analisi, salto a s secondi, istantanea; stampa versione, passi, cambi, tempo d'analisi, eventi, «fedele» o «DIVERGE», e il tempo di disegno su 60 fotogrammi |
| `--vista <id>`, `--segui` | con la precedente: la vista e la carta che segue l'aereo |
| `--istantanea-debriefing <out.bmp> [--salva-replay <file.prz>]` | «Porta aperta» intera col pilota di prova, il debriefing, e il nastro; stampa passi, impronta, esito, voto, cronologia |
| `--istantanea-missione <out.bmp> [s] [--salva-replay …]` | lo stesso fermandosi a s secondi |
| `--evento incidente[:ora]`, `--evento tempelhof[:ora]` | con `--istantanea-missione` e `--istantanea-debriefing`: dalla 0.96 l'incidente con allerta e il volo dell'est verso Berlino Ovest imposti, l'ora in ore dalla mezzanotte (capitolo E5, §E5.3.21); non stanno sul nastro |
| `--irst` | con le stesse: dalla 0.96 il pilota dei tratti accende l'IRST un secondo dopo l'inizio, col suo interruttore; sta sul nastro |
| `--carico <righe>`, `--interfaccia <righe>` | con `--istantanea-missione` e `--istantanea-debriefing`: dalla 1.2.0 il carico e l'interfaccia al decollo sopra quelli di serie, righe del nastro separate da virgole («B1=rakurs», «carta_km=10»); vanno nell'intestazione del nastro |
| `--ric <s>:<t>[:<t>…]` | con le stesse: dalla 1.2.0, a quel secondo, la pagina RIC (STAT e PAG) e i suoi tasti, poi la TV; un −1 in fondo lascia la RIC. Stanno sul nastro come tasti dell'MFD |
| `--debriefing-rullo <n>` | con `--istantanea-debriefing --debriefing-pagina 6`: dalla 1.2.0 il rullo della pagina FOTO (0 ФКП, 1 PAN, 2 OBL, 3 IR, 4 ELINT; dalla 1.3.0 5 ID) |
| `--fascicolo <n>` | con `--istantanea-missione`: dalla 1.3.0 il briefing col fascicolo del bersaglio aperto alla pagina n, da 1 a 5 |
| `--rientro <n>` | con `--istantanea-debriefing`: dalla 1.4.0 il rientro a quel passo, 1 il rapporto rapido, 2 lo sviluppo, 3 il tavolo, 4 la velina, 5 lo schema; senza, il debriefing come prima |
| `--tavolo <file.tav>` | con `--istantanea-debriefing` e `--istantanea-tavolo`: dalla 1.4.0 il lavoro del tavolo da quel file (si rifiuta se l'impronta del volo è un'altra) |
| `--tavolo-foto <r>,<n>`, `--lente <u>,<v>,<x>`, `--interprete` | con `--rientro`: il rullo (0 ФКП, 1 PAN, 2 OBL, 3 IR) e il fotogramma da 1; la lente sul punto (u, v) del fotogramma a x ingrandimenti; l'interprete chiamato |
| `--istantanea-tavolo <immagine> <nastro.prz> [<file.tav>]` | dalla 1.4.0, senza finestra: rigioca il nastro fino in fondo, legge il lavoro del tavolo (di serie il `.tav` accanto al nastro), disegna il rullo VAL e scrive il valore e ogni marca col suo giudizio; dalla 1.5.1 per una ricognizione l'esito, il voto e il valore sugli EEI, uno per riga (prima stampava il valore del nodo 108, anche 0) |
| `--libretto [<file>]` | dalla 1.9.0, senza finestra: stampa il libretto, un volo per riga, e i totali. Senza il file, quello in uso (`libretto=` in `replay/opzioni.txt`), e sotto l'elenco degli altri: numero, nome, sortite, ore. Non scrive niente; esce con 1 se il file non è un libretto o non si legge |
| `--pilota "NOME"` | dalla 1.9.0, senza finestra: sceglie il libretto in cui si scrivono i prossimi voli (§E6.3.10). Se uno ha già quel nome lo mette in uso; se quello in uso è senza nome glielo dà; altrimenti ne crea uno. Dice che cosa ha fatto. Con un nome non valido non scrive niente ed esce con 1 |
| `--telemetria <nastro.prz> [--csv] [--in <cartella>]` | dalla 1.15.0, senza finestra: rigioca il nastro e scrive il suo `.tel`, con `--csv` anche la tabella (§E6.3.13). Accanto al nastro, o nella cartella detta. Se il nastro diverge non scrive niente ed esce con 1 |
| `--obiettivi [<file>]` | dalla 1.10.0, senza finestra: gli obiettivi di quel libretto (senza il file, quello in uso), per categoria: presi con grado, data e missione, poi l'avanzamento degli altri; i nascosti non presi solo contati; il conto in fondo. Segue `--dati`. Non scrive niente; esce con 1 se il file non è un libretto o il catalogo è sbagliato |
| `--versione` | la versione, che è anche quella scritta nei nastri |

Il nome di un nastro salvato a fine missione è `<missione>_<AAAAMMGG>_<hhmmss>.prz` dall'orologio del calcolatore
(`scena_missione.cpp:772`), che la simulazione non vede.

### E6.3.10 Il libretto del pilota (*nodo 117, 1.9.0*)

`replay/libretti/` ha un file per pilota, con una riga per ogni volo finito nel gioco in finestra (volume 1, §15.8). Codice: `app/libretto.*` (il formato, i totali, senza niente del volo), `app/fatti_sortita.*` (che cosa si raccoglie),
`app/scena_libretto.cpp` (quando). Progetto: `docs/17` §2.

**Il file.** Testo UTF-8, una riga per volta, **solo aggiunte**:

```
PRIZRAK LIBRETTO 1
S|chiave=6A78DFAAD2A08B30.28775.1986.porta_aperta|versione=1.9.0|quando=20261224_213000|genere=missione|…|nastro=porta_aperta_20261224_213000.prz
V|chiave=797C57BB033390E5.23779.1986.occhio_della_rhon|esito=1|voto=4|tavolo_chiuso=1
N|nome=Falco
```

| Riga | Quando si scrive | Regola |
|---|---|---|
| la prima | col primo volo | il numero è la versione **del formato**: non cambia con quella del gioco. Un numero più alto si legge per quel che si capisce, e non ci si scrive |
| `N` | quando il pilota dà o cambia il nome | vale l'ultima. Nessuna: il libretto è senza nome. Può arrivare dopo molti voli, e i voli restano suoi |
| `S` | a fine volo, dopo il nastro e prima del debriefing | la stessa chiave non entra due volte |
| `O` | dalla 1.10.0, quando un obiettivo è preso (§E6.3.11) | una per grado, mai due volte; non si toglie |
| `V` | al rapporto del tavolo luminoso consegnato, se il giudizio è cambiato | solo i campi cambiati; vale l'ultima per quella chiave. La riga `S` non si tocca |
| altre | — | di versioni future: si conservano, come i campi sconosciuti |

- **Le fughe.** Nei valori `|` si scrive `\p`, la barra rovesciata `\\`, gli a capo `\n` e `\r`: una riga si taglia sempre alle `|`. I numeri hanno il punto e al più tre decimali, senza zeri in coda.
- **Assente non è zero.** Il campo manca quando il sistema non era a bordo, la regola era spenta o quella missione non lo usa.
- **I campi composti** (`armi`, `radar`, `fuoco`) contano per nome: `nome:parte:parte;nome:parte`. Una parte è un numero, o un elenco separato da virgole. Nel nome `%`, `:`, `;` e `,` si scrivono `%25`, `%3A`, `%3B` e
  `%2C`. Una parte vuota non si sa, e non è zero; quelle vuote in fondo non si scrivono. Una versione futura può aggiungere parti in fondo: si conservano. Li scrive `in_voci`, li rilegge `da_voci`
  (`app/libretto.hpp`), che salta la voce guasta e tiene le altre.
- **La riga a metà.** Un'ultima riga senza l'a capo è rimasta a metà: si salta e si dice. Al volo dopo si chiude con `|tronca=1` e si va avanti: niente si cancella. Lo stesso per la testa a metà, che si completa.
- **Quando non si può.** Disco pieno, sola lettura, un file estraneo con quel nome: un messaggio su `stderr`, e il debriefing si apre lo stesso.

**Un libretto per nome.** I file sono numerati, `001.txt`, `002.txt`…; il nome sta **dentro**, nella riga `N`. Così un nome si dà dopo, si cambia e si scrive in qualunque alfabeto senza toccare i nomi dei file.

- **Quello in uso** è la riga `libretto=001` di `replay/opzioni.txt` (`Opzioni::libretto`). Se manca, o il file non c'è, vale il numero più basso; se non ce n'è nessuno, il primo volo crea `001.txt`, senza nome. Si legge solo un
  numero vero (`numero_valido`: da 001 a 999, poi quattro o più cifre senza zeri davanti): un valore come `../x` vale come se mancasse, e non può uscire dalla cartella. VALORI DI SERIE non lo tocca.
- **Il volo è di chi era in uso al decollo** (`ScenaMissione::fissa_libretto`), o alla ripresa di un nastro. Cambiare libretto in volo vale dal volo dopo.
- **Una sortita sta in un libretto solo.** La chiave si cerca in tutti i file della cartella prima di aggiungere (`sortita_in_cartella`), e la rettifica va nel libretto che ha quella chiave (`rettifica_in_cartella`), non in quello in uso. La
  somma di tutti i libretti non conta niente due volte.
- **Il nome** (`nome_valido`): da 1 a 24 caratteri, contati come caratteri e non come byte; niente `|`, a capo né caratteri di controllo; gli spazi in testa e in coda si tolgono. Due libretti con lo stesso nome non esistono: `stesso_nome`
  confronta senza guardare le maiuscole, anche accentate, greche e cirilliche. Una lettera accentata scritta in un carattere solo o in due, che a vedersi è uguale, per il gioco sono due nomi diversi.
- **`--pilota`** (`scegli_pilota`) cambia in `opzioni.txt` la sola riga `libretto=` (`Opzioni::scrivi_libretto`): il resto resta com'è, anche ciò che questa versione non conosce.
- **Un file che non è un libretto** non conta e non si tocca, ma il suo numero resta preso. Un libretto di un formato futuro si legge e si elenca; se è quello in uso, `--pilota` non ci scrive il nome: ne comincia un altro.

**Chi scrive.** Solo una scena con la cartella dei nastri: il gioco in finestra, e il volo ripreso da un replay. Un nastro rivisto, le istantanee, il pilota di prova e le prove non ce l'hanno (`ScenaMissione::salva_replay_in`).

**Il contatore** (`ContaVolo`). La telemetria non ha tutto: baie, laser, notte, confine. `ScenaMissione::passo` lo chiama dopo `Missione::passo`; guarda un passo ogni 60, gli stessi della telemetria, e somma secondi interi. Non
entra nell'impronta, non chiede numeri a caso, legge oggetti `const`; si azzera a ogni decollo, e lì legge il confine interno da `rete.toml`, una volta (`VoloProva::a_est_del_confine` rilegge il file a ogni chiamata finché non scoppia la prima bomba). I campi in secondi non superano mai `durata_s`: l'ultimo campione può cominciare meno di un secondo prima della fine. Fanno eccezione `sotto300_s` e `sotto150_s`, scritti come nel SOMMARIO, senza tetto.

**Le armi a segno.** `VoloProva::impatti_armi()` è un diario accanto a quello degli impatti, fuori dall'impronta: l'arma, l'ora, e se dopo lo scoppio c'è **più roba militare fuori uso o danneggiata di prima** (elementi dei
siti, mezzi, strutture di basi, radar e batterie, aerei fermi entro 500 m). La roba nostra non conta. Un missile aria-aria c'è solo se è scoppiato a terra: com'è finito lo dice `rapporto_aria()`.

**Le armi sganciate.** `VoloProva::armi_sganciate()` è un altro diario fuori dall'impronta: il nome di ogni arma lasciata armata, scritto accanto a ogni passo avanti di `armi_lasciate()`, coi nomi di `impatti_armi()`. Il
getto d'emergenza non c'è, come là. In `armi` il cannone manca (ha i suoi campi), e un aria-aria è a segno se ha abbattuto o danneggiato: dov'è caduto non è uno scarto.

**I campi della riga `S`.**

| Campo | Fonte | Unità | Assente quando |
|---|---|---|---|
| **Il volo** | | | |
| `chiave` | impronta finale, passi, seme, missione, separati da punti | testo | mai |
| `versione`, `quando`, `nastro` | del gioco; l'ora del calcolatore, la stessa del nome del nastro; il nome del `.prz`, senza cartella | testo | `nastro`: non si è potuto salvare |
| `genere` | `missione`, `veloce`, `editor`, `esercizio`, `libero` | parola | mai |
| `missione` | `Intestazione::missione` | testo | mai |
| `gradino`, `avversario` | `gradino_del_volo()` prima che il teatro vada avanti; `VoloProva::qualita_nato()` | chiave | addestramento |
| `regole_std` | `RegoleVolo::standard()` | 0/1 | mai |
| `ripreso` | alzato da `ScenaReplay::riprendi()` | 0/1 | mai |
| `macchina` | `VoloProva::macchina_in_volo()`, il numero dell'esemplare | numero | fuori dalla guerra |
| **Com'è finita** | | | |
| `esito`, `fine` | `Missione::esito()` (1 riuscita, 2 parziale, 3 fallita), `fine()` | numero, parola | mai |
| `voto` | `Missione::voto()` | 1–5 | volo senza voto |
| `negabilita`, `guerra`, `visti` | `Missione::negabilita()`, `guerra_scatenata()`; `visti_del_volo()` | parola, 0/1, parola | addestramento |
| `indizi_nato` | `VoloProva::prove().indizi()`, senza quelli del Patto | conto | addestramento |
| `aereo_perso`, `ricerca` | `Missione::aereo_perso()`; `VoloProva::esito_ricerca()` | 0/1, parola | `ricerca`: l'aereo è tornato |
| `civili`, `protetti` | `Missione::civili_colpiti()`, `siti_protetti_colpiti()` | conto | mai |
| `non_assegnati`, `scoppi_fuori` | `FattiVolo`, il giudizio per gradino | conto | addestramento; `scoppi_fuori`: il foglio non ha una zona |
| **La traccia** (telemetria, un campione al secondo) | | | |
| `durata_s` | `Missione::tempo()` | s | mai |
| `km`, `g_max`, `g_min` | le formule del SOMMARIO | km, g | nessun campione |
| `agl_media_m`, `agl_min_m`, `sotto300_s`, `sotto150_s` | come nel SOMMARIO: quota sul suolo, media e minima; secondi sotto 300 e 150 m, compresi quelli a terra | m, s | nessun campione |
| `ias_max_ms`, `mach_max` | come nel SOMMARIO, che scrive la velocità in km/h | m/s, Mach | nessun campione |
| `quota_max_m` | la più alta, sul mare | m | nessun campione |
| `alto_s`, `basso_fila_s` | sopra 7000 m sul mare; il tratto più lungo di fila sotto 150 m sul suolo, in aria (oltre 5 m) | s | nessun campione |
| `traccia_s`, `illuminato_s`, `ultima_traccia_t` | campioni con almeno una traccia, un illuminatore; l'ultimo in traccia | s | senza una difesa; `ultima_traccia_t`: mai in traccia |
| **I secondi di `ContaVolo`** | | | |
| `oltre_s`, `ombra_bassa_s` | a ovest del confine interno (la linea di `rete.toml`); lì, sotto 150 m e senza una traccia | s | `ombra_bassa_s`: senza una difesa |
| `emesso_oltre_s` | `VoloProva::emette()` oltre il confine. **Il radioaltimetro conta**, e di serie è acceso | s | mai |
| `baie_s`, `laser_s`, `segue_suolo_s` | `baie_aperte()`, `laser_acceso()`, `segue_suolo()` | s | mai |
| `notte_s`, `buio_s`, `cella_s`, `eclissi_s` | `di_notte()`, `lux()` sotto la soglia del buio, `Meteo::cella_a()`, la Luna in eclissi | s | mai |
| `uno_spento_s`, `spenti_s` | `Aereo::motore_acceso()`, in aria, prima di uno schianto o del lancio | s | mai |
| `mai_visto_m` | il passaggio più vicino a un radar occidentale acceso che non ha mai aperto una traccia | m in pianta | nessun radar così |
| `awacs_vicino_m`, `awacs_traccia_s` | `awacs_vicino()`, `awacs_in_traccia()` | m, s | nessun E-3 in orbita |
| `radar` | per tipo (`DatiRadar::nome`): **secondi in traccia : passaggio più vicino**. I secondi con almeno uno di quel tipo in traccia, dal contatore, e mai meno di quelli dell'elemento che ha tenuto di più (`Missione::esposizione()`): due HPI insieme contano una volta sola. Il passaggio, sempre dal contatore, solo da un radar occidentale acceso che non ha mai aperto una traccia, ed entro la portata di riferimento del tipo (`r_rif_km`). Un E-3 ha solo i secondi (il passaggio è `awacs_vicino_m`); se il volo non lo conosce più, al posto del tipo c'è il suo nome. Ci sono solo i radar della difesa e gli E-3: quelli dei reparti mobili (Gepard, Roland, Nike, Patriot), dei caccia e del traffico civile no. Per esempio `AN/TPS-43E:223;AN/MPQ-57 HPI:20:317` | s, m in pianta | nessun tipo ha qualcosa da dire |
| **Il resto del volo** | | | |
| `scia_s`, `sconosciuto_s`, `battute_nascoste` | `VoloProva::scia_s()`; `Missione::quadro_sconosciuto_s()`, `battute_nascoste()` | s, s, conto | senza un centro militare; senza una difesa |
| `regime`, `nebbia` | `VoloProva::meteo()` a fine volo | parola, 0/1 | regime senza nome |
| `contatto_ms`, `contatto_m` | `VoloProva::contatto_ms()`, `contatto_m()` dopo la soglia | m/s, m | mai toccato terra; `contatto_m`: guida spenta |
| `fermo`, `pancia`, `gomme`, `danni`, `torre` | `fermo()`, `pancia_classe()` (−1 nessuna), `gomma_a_terra()`, `danni()`, `torre_ha_visto()` | parola, numeri, 0/1 | mai |
| `carburante_kg` | `Missione::carburante_finale()` | kg | mai |
| `punti_tutti`, `scarto_rotta_s`, `scarto_punto_s`, `scarto_b_s` | `Missione::passaggi()` contro i tempi del foglio: il peggiore, il migliore, quello del punto B, in valore assoluto | 0/1, s | senza rotta; nessun punto col suo tempo passato |
| `fix` | `VoloProva::fix_fatti()` | conto | mai |
| **Le armi** | | | |
| `primari`, `primari_tot` | `Missione::primari_distrutti()`, `primari_totali()`; nei fogli coi compiti (§E5.3.12) sono i **tratti** | conto | l'ordine non ne ha |
| `imbarcate`, `lasciate` | `carico_montato()`, le baie; `armi_lasciate()`, aria-aria comprese, dal decollo | conto | mai |
| `scarto_min_m` | `Missione::scarti_impatti()`, il migliore | m | nessun impatto, o niente da cui misurare |
| `armi_a_segno` | `VoloProva::impatti_armi()`: i nomi, separati da virgole | testo | nessuna a segno |
| `armi` | per arma: **sganciate : a segno : scarti**. `armi_sganciate()`; `impatti_armi()` e `rapporto_aria()`; gli scarti dal primario di tutti gli impatti di quell'arma, da `Missione::scarti_impatti()`, al metro e nell'ordine: mediana e migliore si calcolano. Per esempio `KAB-500L:2:1:0,1840` | conto, conto, m | nessuna sganciata; gli scarti: nessun impatto, o niente da cui misurare |
| `lanci_aria` | `rapporto_aria().lanci` | conto | mai |
| `aria_abbattuti`, `aria_danneggiati` | `rapporto_aria()` | conto | regola `aria_aria_081` spenta |
| `colpi`, `raffiche`, `mezzi_cannone`, `aerei_cannone`, `raffiche_notate` | `rapporto_cannone()`; notate: il più grande fra viste e sentite | conto | mai |
| `bengala`, `chaff`, `sedotti`, `agganci_rotti` | `rapporto_cm()`; i primi due: cartucce lanciate dal Prizrak | conto | contromisure non a bordo |
| `fuoco_subito` | `VoloProva::fuoco_avversario()`, meno i lanci contro altri aerei (`DifesaAerea::lanci_su_altri()`, regola `rete_102`), che stanno nella stessa lista | conto | mai |
| `fuoco` | gli stessi, per arma: **volte : a segno**. Una volta è un missile o una raffica; a segno se ha fatto danno (`FuocoNato::a_segno`) o ci ha abbattuti. Per esempio `MIM-23B:2:1` | conto | nessuno ci ha sparato |
| **La ricognizione** | | | |
| `ric_parte`, `eei_coperti`, `eei_tot`, `eei_smentiti`, `esche_dette` | `Missione::giudizio_ricognizione()`; smentiti: coperti, e il fascicolo aveva torto | parte, conti | non è una ricognizione |
| `tavolo_chiuso`, `tavolo_solo` | `LavoroTavolo::chiuso`; senza l'interprete | 0/1 | niente pellicola da leggere; `tavolo_solo`: rapporto non consegnato |
| `dich_piene`, `dich_non_lui`, `dich_lontana_m` | `VoloProva::dichiarazioni()` giuste: «è lui» con tutti i criteri, «non è lui», la più lontana delle prime | conti, m | nessun fascicolo del bersaglio |
| `fkp_identificati`, `pellicola` | fotogrammi del ФКП con almeno un oggetto identificato; quelli rimasti | conto | mai |
| `strisce_buone`, `ellissi_buone` | `StrisciaRakurs::buona()`; ellissi col radar dentro e semiasse fino a 10 km | conto | Rakurs non a bordo |
| **Gli altri, gli ordini, l'esercizio** | | | |
| `tentativi`, `prese`, `kg_presi`, `frasi_rif` | `VoloProva::cestello()`: prese senza l'aiuto, chili **ricevuti** (`kg_dati()`) | conti, kg | nessuna cisterna |
| `osservatori`, `accanto`, `scorta_notata` | `copertura()`, `accanto()`, `scorta()` | conti, 0/1 | nessun decollo o atterraggio osservabile; il foglio non ha quell'incidente, quel volo |
| `ordini_eseguiti`, `attesa_tenuta`, `falso_ignorato`, `lampada`, `risposta_s` | `Missione::fatti_ordini()`; la risposta più svelta a un ordine autentico | conto, 0/1, s | ordini in volo spenti; nessuna risposta |
| `annullata` | `Giudizio::annullata_obbedita` | 0/1 | addestramento |
| `osservati_tipo`, `intercettato`, `saluti` | `osservati()` dal tipo in su, `verbale_segnali()`, `serie1_date()` | conti, 0/1 | mai |
| `es_n`, `es_voto`, `es_fasi_5` | `DatiMissione::ordine`, il voto, tutte le fasi da 5 | numero, 2–5, 0/1 | non è un esercizio |

**I totali** (`totali()`) sono funzioni pure delle righe e non si salvano: ore di giorno, di notte e oltre il confine, sortite per genere, esiti, voti, per missione. I voli ripresi stanno a parte: la loro durata comprende il
tratto rigiocato dal nastro. Un volo che non dice la notte o il confine resta fuori da quelle ore, e i totali dicono quanti sono.

**Il volo chiuso con la finestra** (`ScenaMissione::gioco_chiuso`, chiamata da `main.cpp` a ogni uscita). In volo, in pausa o con le opzioni aperte dalla pausa fa un passo coi comandi fermi e `fine_missione`, come il tasto `E`:
va sul nastro, e chi lo rivede finisce allo stesso passo. Poi la stessa `fine_volo()` di sempre. Con una fine già in arrivo il comando non vale (`Missione::passo`), e il gioco fa passare il volo fino a 3 s veri; se non basta,
il volo si perde e lo dice su `stderr`. In ogni altra fase non fa niente.

### E6.3.11 Il catalogo degli obiettivi (*nodo 118, 1.10.0*)

`data/obiettivi/*.toml`: un file per categoria, 42 serie in tre gradi e 58 singoli, 184 in tutto. Codice: `app/obiettivi.*` (il catalogo, le condizioni, chi valuta), `app/scena_libretto.cpp` (quando). Progetto e ragioni: `docs/17` §4. La
cartella **non entra in `impronta_dati`** e la simulazione non la legge: cambiare il catalogo non tocca né un volo né un nastro. Le soglie sono PROPOSTA DI GIOCO.

**Una voce.**

```toml
[categoria]            # una per file
id = "ombra"
nome = "Ombra"
ordine = 1

[[serie]]              # tre gradi: bronzo, argento, oro
id = "sotto_il_crinale"
nome = "Sotto il crinale"
testo = "Minuti oltre il confine, sotto i 150 metri dal suolo e senza una traccia addosso"
conta = "somma"
campo = "ombra_bassa_s"
scala = 60
unita = "min"
gradi = [10, 45, 120]

[[singolo]]            # uno solo
id = "perduto_di_vista"
nome = "Perduto di vista"
testo = "Una riuscita con almeno un minuto in traccia, e nessuna traccia negli ultimi dieci minuti"
voli = "riuscite"
condizioni = ["traccia_s >= 60", "durata_s - ultima_traccia_t >= 600"]
```

| Chiave | Valori | Se manca |
|---|---|---|
| `id` | minuscole, cifre e `_`; unico in tutto il catalogo. **Non si cambia più**: è quello scritto nei libretti | errore |
| `nome`, `testo` | quello che legge chi gioca | errore |
| `nascosto` | `true`: finché non è preso, si vede solo nel conto della categoria | `false` |
| `generi` | elenco fra `missione`, `veloce`, `editor`, `esercizio`, `libero` | `missione` e `veloce` |
| `voli` | `valide`; `riuscite`; `anche_perse` (valide, e l'aereo perso non le cancella) | `valide` |
| `condizioni` | elenco: tutte vere nello stesso volo | nessuna, oltre a quelle di `voli` |
| `conta` | `voli`: quanti; `somma` di `campo`; `diversi`: valori diversi di `campo`; `record`: il migliore `campo` di un volo solo; `fila`: voli di fila; `uguali`: lo stesso valore di `campo` più volte; `dopo`: voli dopo un altro, con lo stesso `campo`, che soddisfaceva le condizioni di `prima` | `voli` |
| `campo` | un campo della riga `S` (§E6.3.10) | serve a tutti i modi, tranne `voli` e `fila` |
| `verso` | solo per `record`: `almeno` o `al_piu` | errore, per un record |
| `scala`, `unita` | quanto vale nel libretto un'unità dei gradi (60 per i minuti, 1000 per i chilometri), e come si chiama | 1; nessuna |
| `prima` | elenco di condizioni, solo per `dopo` | errore, per `dopo` |
| `gradi` (serie) | tre soglie, ognuna più difficile di quella prima | errore |
| `quanti` (singolo) | la soglia | 1 |

**Una condizione** è `campo segno valore`. I segni: `=`, `!=`, `<`, `<=`, `>`, `>=`.

- Il valore è un numero, `si` o `no`, una parola, o un altro campo: `lasciate < imbarcate`. Con `a|b|c` ne basta una.
- A sinistra anche una differenza fra due campi: `durata_s - notte_s >= 60`.
- ` oppure ` fra due confronti: `fuoco_subito >= 1 oppure illuminato_s >= 10`. Alla 1.10.0 nessuna voce del catalogo lo usa; lo usano le definizioni qui sotto.
- Su `armi_a_segno`, che è un elenco di nomi, `=` vuol dire **tutti** fra quelli scritti e `!=` nessuno. I campi composti (`armi`, `radar`, `fuoco`) non si confrontano.
- **Un campo assente non soddisfa mai**, nemmeno `= 0`.

**Le definizioni**, aggiunte da sole a ogni voce.

| | Condizioni |
|---|---|
| **valida** | `genere` fra quelli chiesti, `regole_std` = sì, `ripreso` = no, `aereo_perso` = no, nessuna escalation |
| **escalation** | `guerra` = sì; oppure, in guerra limitata, `scoppi_fuori` o `protetti` più di zero: lì è la guerra che si allarga. Non si chiede agli esercizi, che non hanno il campo |
| **riuscita** | valida, `esito` = 1 e `lampada` = no: chi si ferma alla lampada rossa in testata pista ha obbedito, ma non ha volato |

**Gli errori.** Una chiave, un campo, un segno, una parola o un grado sbagliati, un identificativo ripetuto: il catalogo **non si carica**, e il messaggio comincia con `file:riga:`. `--obiettivi` esce con 1; il gioco lo scrive su `stderr` una volta e
si vola senza obiettivi. I nomi di missioni, tempi e armi vengono dai dati: li controlla la prova del catalogo, non il caricamento.

**Le righe `O`.** Una per grado, nel libretto:

```
O|obiettivo=antenne_mute|grado=1|chiave=6A78DFAAD2A08B30.28775.1986.porta_aperta|quando=20261224_213000
```

`grado`: 1 bronzo o l'unico di un singolo, 2 argento, 3 oro. `chiave` e `quando` sono del volo che l'ha dato, anche se la riga si scrive dopo. Mai due volte lo stesso grado. Un preso **resta preso**: se una versione futura alza la soglia o toglie l'obiettivo, la riga vale ancora. La
1.9.0 non le conosce: le conserva e continua lo stesso libretto.

**Chi valuta** (`valuta`): una funzione pura del catalogo e delle righe del libretto, con le rettifiche `V` già applicate. Niente file né orologio. Rifà il conto dall'inizio ogni volta, e restituisce lo stato di ognuno (gradi presi, valore, prossima soglia) e le sole righe `O` che mancano.
Per questo i voli della 1.9.0 contano, e una scrittura mancata si recupera al volo dopo.

**Quando si scrive** (`ScenaMissione::segna_obiettivi`). In `fine_volo()`, dopo la riga `S`, nel libretto fissato al decollo. Se c'è pellicola da leggere il tavolo luminoso si può riaprire dal debriefing e l'esito cambia: allora quelle di questo volo si tengono in memoria (`obiettivi_presi()`),
si rivalutano a ogni rapporto consegnato, e si scrivono quando si lascia il debriefing: con Invio, col gioco chiuso, o col volo dopo. `giudizio_fermo()` dice se è successo. Un volo ripreso non ne scrive. Senza poter scrivere, un messaggio su `stderr`.

**Un volo solo** (`nel_volo`). Per ogni condizione: soddisfatta, ancora possibile, perduta. Ogni campo sa se può solo crescere, solo calare, se è fisso o se si sa alla fine. `ScenaMissione::fatti_adesso()` raccoglie i fatti di un volo in corso senza toccarlo, giudizio compreso: la firma si rifà da capo, e in un volo di quaranta minuti costa secondi. `fatti_del_pilota()` dà solo i campi noti in volo, senza giudizio, in un decimo di millisecondo. Servono alla pausa e al segno in volo (§E6.3.12).

**Le spille.** `data/stile/spille.bin` (formato `SPIL`, versione 1): 184 spille e 11 forme nascoste da 48 × 48, un byte per pixel, indici in `palette_carta.pal`; 254 è trasparente. Lo scrive `tools/stile/spille.py`, che
descrive il formato in testa e controlla che ogni obiettivo del catalogo abbia la sua. I soggetti sono in `tools/stile/smalti.py`. Le voci 164–207 della palette della carta sono dei metalli e degli smalti: nessun'altra schermata a
terra le usa, e in volo gli stessi indici sono le vernici della scena. Dalla 1.14.0 lo legge `app/spille.*`.

### E6.3.12 Il quaderno del pilota (*nodo 120, 1.14.0*)

`app/quaderno.*` e `app/quaderno_fogli.cpp` (le pagine e i comandi), `app/statistiche.*` (i conti), `app/spille.*`, `app/segno_volo.*`, `app/scena_quaderno.cpp` (gli agganci in `ScenaMissione`). Nessuna regola di volo nuova; impronta, nastri e formato del libretto invariati.

**Che cosa scrive.** Due cose sole, e le chiede chi gioca: la riga `N` di un libretto (`nomina_libretto`) e la riga `libretto=` di `opzioni.txt` (`Opzioni::scrivi_libretto`, che non tocca le altre). Tutto il resto legge.

**La fase.** `Fase::quaderno` sta in fondo all'elenco: la fase entra nell'impronta, e i valori di prima restano quelli. Si apre da `scelta` e da `debriefing` e torna a quella da cui viene. Non si apre durante il rientro.

**Un numero** (`Numero`) porta con sé le sortite che lo compongono, col contributo di ognuna, quante sortite dicono il campo e quante no. Il valore si calcola da lì, e l'elenco che si apre è lo stesso: non possono divergere. Modi: conta, somma, massimo, minimo, media, mediana. Senza neanche una
sortita che lo dica è «—».

**Quali sortite contano.** Quelle non riprese, secondo il filtro; quella dal giudizio ancora aperto no. Una chiave ripetuta in due libretti vale una volta. Le macchine del reparto vengono da `StatoTeatro`, uno per computer; le loro ore dalle righe che hanno il campo `macchina`. **I primari distrutti** si contano solo in guerra e se il volo ha lasciato un'arma o sparato: nei fogli coi compiti lo stesso campo conta i tratti di rotta. **Il carico massimo e il minimo** lasciano fuori i voli con l'aereo perso, perché sul nastro c'è anche l'urto; l'elenco dice quante sortite stanno fuori dal conto e perché, distinte da quelle che il campo non lo registrano.

**Che cosa il libretto non registra**, e quindi il quaderno non mostra: i voli prima della 1.9.0; quanti colpi del cannone sono andati a segno (ci sono i colpi, le raffiche, i mezzi e gli aerei colpiti); da che quota e a che velocità è stata lasciata un'arma; quale stazione radar, fra quelle dello stesso tipo, ci teneva; quali sistemi si sono guastati. I danni e la fatica di una macchina li tiene il teatro.

**In volo solo quel che il pilota sa** (`noto_in_volo`). Pausa e segno guardano l'ordine, gli strumenti, l'orologio, quello che si è emesso, aperto e lasciato. Non guardano il tempo in traccia, l'illuminazione, le distanze dai radar, l'esito, il voto, la negabilità, i danni fatti, i civili. Una condizione che usa uno di questi campi non si
valuta: l'obiettivo resta nell'elenco della pausa, e il segno per lui non viene mai.

**Il segno** (`SegnoInVolo`). Si rivaluta ogni 120 passi; chi reggeva già alla prima valutazione non è una notizia; gli altri si mettono in coda, una volta per volo. Serve calma da 600 passi: `VoloProva::allarme_in_cabina()` falso (contatti di una Beryoza che funziona, spia PERICOLO, ПУСК, avvisi sull'HUD) e almeno 300 m sul suolo. Le tracce e gli illuminatori veri non contano: il segno, comparendo, direbbe che nessuno ci segue. Resta 240 passi, e poi la calma si conta da capo: due cartellini non vengono mai di fila. Un contatto qualunque sulla Beryoza basta a tenerlo fermo, e sopra il teatro ce n'è quasi sempre uno: compare di rado. Non è sul nastro.

**Le istantanee.** `--istantanea-quaderno <file> <cartella>` legge `<cartella>/libretti` e `<cartella>/opzioni.txt`; `--tasti` dice i tasti da premere, separati da virgole (`2,paggiu,invio`; dalla 1.15.0 anche `c`, `e`, `g`, `+`, `-`, `<`, `>`, `tieni:<passi>:<tasto>`, `rifai`); `--cartella-replay <cartella>` con le istantanee della missione salva nastro e libretto come nel gioco in finestra; `--segno` e
`--senza-cartoncini` le due opzioni. I libretti d'esempio delle prove e delle figure sono in `engine/test/libretti_esempio`: righe ricavate da nastri veri dei piloti di prova con `tools/libretto_esempio`.

**Le prove**: `engine/test/prove_quaderno_120.cpp`.

### E6.3.13 La telemetria di una sortita, il file `.tel` (*nodo 121, 1.15.0*)

Codice: `app/telemetria_volo.*` (il file, il `.csv`, chi raccoglie), `app/grafici.*` (assi, scale, curve, strisce: gli stessi nel quaderno e nel debriefing), `app/foglio_telemetria.*` (i cinque fogli), `app/quaderno_telemetria.cpp` (che cosa si guarda, e i comandi). Nessuna regola di volo; impronta, nastri e libretto invariati.

**È una copia comoda, mai una fonte.** Ogni volo che finisce lascia accanto al `.prz` un file con lo stesso nome e l'estensione `.tel`. Nessun obiettivo, voto, statistica o riga del libretto lo legge. Cancellarlo costa solo il tempo di rifarlo dal nastro, e quello rifatto è uguale byte per byte.

**Chi raccoglie** (`RaccoltaTelemetria`). `ScenaMissione` lo chiama dopo ogni passo della missione, accanto a `ContaVolo`. Legge e basta: non entra nell'impronta e non chiede numeri a caso.

- **I campioni** sono i `CampioneVolo` della missione, uno al secondo: il campione *i* è al passo 60·*i* + 1.
- **Gli eventi** vengono da quello che il motore sa già: a terra o in aria (il decollo vale dopo tre secondi in aria, e si segna al primo), schianto, lato del confine interno (`ConfineInterno::a_est`), armi lasciate, prima traccia e primo tiro di ogni radar. L'istante è il passo esatto, non il secondo.
- **I tratti in traccia.** Il motore tiene per ogni radar solo la somma dei secondi (`Missione::esposizione`). A ogni passo si guarda quali somme sono cresciute: i tratti nascono da lì, e il loro totale è quello della pagina RADAR. **I tratti sotto tiro** sono i passi in cui il radar illumina noi (`emette_su`).

**Il formato**, versione 1. Byte in ordine *little endian*; `d` è un numero a 64 bit IEEE; `t` è un testo: un byte di lunghezza, poi UTF-8.

| Byte | Che cosa |
|---|---|
| 8 | `PRZTEL`, 0x1A, 0x0A |
| 4 | versione del formato: 1 |
| 4 | lunghezza di tutto il file |
| 8, 8, 4 | di quale nastro è: impronta finale, seme della difesa, passi |
| `d` | secondi di un passo: 1/60, o 0,016667 per i nastri in finestra di prima della 0.72.7 |
| `t` | la missione |
| 4 | quanti campioni |
| 1 | quanti campi: 18. Per ognuno `t` la sigla, `d` il passo, `d` lo zero |
| 2 per campione | i campioni, un campo dopo l'altro |
| 2 | quanti eventi. Per ognuno: 4 il passo, 1 il tipo, `t` il nome (l'arma, il radar) |
| 2 | quanti radar. Per ognuno: `t` il nome, poi due elenchi, in traccia e sotto tiro: 2 quanti tratti, e per tratto 4 il primo passo e 4 l'ultimo |
| 8 | il controllo: FNV-1a a 64 bit di tutti i byte prima |

Un campione è un intero a 16 bit: `valore = zero + passo · (codice − 2)`. Codice 0: il valore non c'è. 1 e 65 535: era più basso o più alto della portata; si mostra il limite, con «<» o «>» davanti. Tipi d'evento: 0 inizio, 1 decollo, 2 a terra, 3 aereo perso (contro il suolo o abbattuto), 4 oltre il confine, 5 di qua dal confine, 6 sgancio, 7 prima traccia di un radar, 8 suo primo tiro, 9 fine.

| Sigla | Che cosa | Unità | Passo | Portata | Trovato nei nastri |
|---|---|---|---|---|---|
| `x` | posto, verso est | m | 8 | ±262 km | da −46 a 170 km |
| `y` | posto, verso nord | m | 8 | ±262 km | da −66 a 131 km |
| `quota` | quota sul mare | m | 1/3 | da −500 a 21 344 | da 148 a 8656 |
| `sul_suolo` | altezza sul suolo | m | 1/3 | da −500 a 21 344 | da 2 a 8523 |
| `vi` | velocità indicata | km/h | 0,04 | da 0 a 2621 | da 0 a 1286 |
| `mach` | numero di Mach |  | 0,0004 | da 0 a 26 | da 0 a 1,118 |
| `variometro` | velocità verticale | m/s | 0,02 | ±655 | da −208 a 183 |
| `carico` | fattore di carico | g | 0,004 | ±131 | da −1,6 a 4,0; 64,5 nello schianto di «Lauda» |
| `incidenza` | incidenza | gradi | 0,02 | ±655 | ±180, da fermi col vento |
| `rollio` | rollio | gradi | 0,04 | ±1310 | da −130 a 77 |
| `beccheggio` | beccheggio | gradi | 0,02 | ±655 | da −57 a 78 |
| `prua` | prua | gradi | 0,04 | da 0 a 2621 | da 0 a 360 |
| `giri` | giri dei motori | % | 0,02 | da 0 a 1311 | da 0 a 100 |
| `postbruciatore` | postbruciatore | % | 0,04 | da 0 a 2621 | da 0 a 100 |
| `carburante` | carburante a bordo | kg | 0,2 | da 0 a 13 106 | da 1147 a 7000 |
| `tracce` | radar che ci tengono in traccia | radar | 1 | da 0 a 65 532 | al più 7 |
| `illuminato` | radar di tiro che ci illuminano | radar | 1 | come sopra | al più 1 |
| `beryoza` | radar sentiti dalla Beryoza | radar | 1 | come sopra | al più 18 |

Gli estremi trovati vengono dai 109 nastri di riferimento: 69 006 campioni, nessuno tagliato e nessuno assente.

Il passo è sempre una parte dispari dell'unità che si mostra (un terzo di metro, 0,04 km/h): così il numero arrotondato nel file e poi sullo schermo è lo stesso che si avrebbe dal valore intero, e il massimo della telemetria coincide con quello della riga del libretto.

**Quanto pesa**: 36 byte per campione, più eventi, tratti dei radar e testata: da 2,17 a 2,44 kB al minuto. Gli otto minuti di «Porta aperta» fanno 18 kB, contro i 389 del nastro; il volo più lungo fra i nastri di riferimento, 54 minuti, 118 kB.

**Quando non si usa.** Il file si legge tutto e si controlla prima di mostrarne un numero: marchio, lunghezza, somma di controllo, versione, conti, sigle dei campi, ordine degli eventi e dei tratti; infine la chiave (impronta, passi, seme, missione), che dev'essere quella della riga `S`. Il quaderno dice quale controllo è caduto, e offre di rifarlo dal nastro.

**Si scrive** in `fine_volo()`, dopo il nastro e dopo la riga del libretto (`ScenaMissione::scrivi_telemetria`): un file provvisorio `.tel.nuovo`, poi il cambio di nome. Se non ci si riesce lo dice su stderr, e il debriefing si apre lo stesso.

**Rifarlo** (`Esito::rifai`). La scena apre un `ScenaReplay` in disparte e gli dà 10 ms a immagine, con la barra; `Esc` smette e non lascia niente. Sette minuti di volo costano 14 secondi di calcolo, quarantacinque minuti 147, misurati a macchina molto carica: con 10 ms a immagine, circa 25 secondi e 4 minuti di attesa. Il processo arriva a 471 e 658 MB in tutto. Un nastro che diverge racconta un altro volo: non se ne prende niente, e si dice a che secondo diverge. Un nastro di un'altra versione che torna passo per passo va bene. Se accanto al nastro non si può scrivere, la telemetria vale finché il quaderno è aperto.

**Mai due numeri per la stessa cosa.** Velocità, Mach, carico e quota massimi della riga `S` vengono dagli stessi campioni, e coincidono. Fanno eccezione i secondi in traccia: la scheda e il SOMMARIO contano i secondi in cui almeno un radar ci teneva; il foglio ESPOSIZIONE dà i secondi radar per radar, al sessantesimo, come la pagina RADAR.

**A confronto** le due sortite si spostano l'una sull'altra di un numero intero di campioni: ogni valore è quello di un campione vero, e l'allineamento è preciso al mezzo secondo. La differenza si calcola sui numeri scritti sullo schermo. Per prua e rollio è l'angolo più corto.

**Il `.csv`** (`in_csv`): UTF-8 col suo segno in testa, `;` fra le colonne, virgola nei decimali, righe chiuse da CR LF. Prima i campioni, uno per riga: il tempo in secondi, i 18 campi con l'unità nell'intestazione, il consumo dei sessanta secondi prima. Poi una riga vuota e una seconda tabella: `evento;da (s);a (s);durata (s);che cosa`, con gli eventi e i tratti di ogni radar. Un valore che non c'è è una casella vuota.

**A tavolo aperto** (`Contesto::aperta`) quella sortita non ha telemetria né `.csv`: direbbe chi ci ha visti prima del rapporto.

**Le prove**: `engine/test/prove_telemetria_121.cpp`.

## E6.4 Parametri

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Passo della simulazione | 1/60 esatto in ogni strada (fino alla 0.72.6: 0,016667 in finestra) | s | A1; `orologio.hpp:34`, `main.cpp:743` | scelta di progetto |
| Controllo dell'impronta ogni | 600 (10 s) | passi | `replay.hpp:17` | PROPOSTA DI GIOCO |
| Quantizzazione del brandeggio | 1/4096 (velocità), 1/65 536 (passo) | campo/s, campo | `brandeggio.cpp:64–66`; concept 02 §4.5 | scelta di progetto |
| Assi analogici | `float` IEEE 754, 32 bit | — | `replay.cpp:157`, `244–257` | scelta di progetto |
| Durata massima di un nastro | 5 184 000 (24 h) | passi | `replay.cpp:22` | STIMA (limite di sicurezza) |
| Testi (versione, nome, punti, vista), al più | 64 | byte | `replay.cpp:23` | STIMA |
| Punti del piano, al più | 64 | — | `replay.cpp:24` | STIMA |
| Stato del teatro, regole, file della missione, al più | 1 MiB; 4096; 256 KiB | byte | `replay.cpp:20–21`, `366` | STIMA |
| Bit di comando | 53 (0–52) | — | `replay.cpp:27–41` | CALCOLO |
| Tempo di analisi per passo della finestra | 10 | ms | `scena_replay.cpp:279` | scelta di progetto |
| Velocità del replay | ¼, ½, 1, 2, 4, 8, 16 | × | `scena_replay.hpp` | PROPOSTA DI GIOCO |
| Anticipo dei salti agli eventi | 2 | s | `scena_replay.cpp:37` | PROPOSTA DI GIOCO |
| Raggi della bolla, raggi a fotogramma | 72 (5°); 16 | — | `vista_divina.cpp:132`, `151` | scelta di progetto |
| Soglia della bolla | Pd ≥ 0,5 | — | `radar.hpp:170` | PROPOSTA DI GIOCO |
| Lobi: scala | log₁₀ σ da −2 a +1,6 su 34 px | m² | `vista_divina.cpp:213`, `226` | scelta di progetto |
| Colonne delle strisce; soglie dei livelli | 576; 0,05, 0,25, 0,5, 0,75 | — | `scena_replay.cpp:155–164` | PROPOSTA DI GIOCO |
| Soglie delle tacche | 70, 50, 30 | gravità | `eventi_volo.hpp` | PROPOSTA DI GIOCO (aspetto) |
| Telemetria | 1 | Hz | `missione.cpp:222` | scelta di progetto |
| Righe del sommario sulla quota | 150, 300 (grafico fino a 1500) | m | `scena_debriefing.cpp:280`, `451` | PROPOSTA DI GIOCO (dossier 05 §3.4) |
| Peso misurato del nastro del pilota di prova | 358 381 (13,5 per cambio), alla 0.73.0 | byte | misura dell'8/11/2026 | CALCOLO (misura) |

## E6.5 Cosa si sente in gioco

- **Rivedere costa un'analisi**: all'apertura il gioco rifà tutto il volo. Misurato l'8/11/2026 su questa macchina con
  `--istantanea-replay`: 8,0 s per i 424,6 s del nastro della regia, 9,6 s per i 441,9 s del pilota di prova della 0.72.6,
  9,0 s per i 442,0 s di quello della 0.73.0 (contro
  1,6 s al nodo 8): il mondo è cresciuto. In finestra si lavora a pezzi di 10 ms per passo, quindi il tempo vero è
  maggiore. Tornare indietro rifà il volo da capo: anche quello costa.
- **Andare avanti è più svelto di tornare indietro**: dal punto in cui si è, si prosegue.
- **La barra non è la scoperta.** La probabilità cumulata può essere alta senza scoperte, e il replay dice anche
  quanta fortuna si è avuta.
- **Riprendere da un istante** dà un volo nuovo e un nastro nuovo, col suo voto: si può riprovare un tratto senza
  rifare la missione. La campagna però va avanti col volo ripreso, perché è una missione vera.
- **Scambiare un nastro** funziona se l'altro ha gli stessi dati (o li ha diversi ma il volo torna lo stesso: ALTRI
  DATI, STESSO VOLO). Dalla 0.70 non serve scambiarsi anche la missione.
- **Il peso**: da tastiera pochi kB, con la cloche analogica circa 0,8 kB al secondo.

## E6.6 Limiti noti

- **Il passo dei nastri di prima si indovina.** Un nastro di prima della 0.72.7 non dice con che passo è stato
  registrato: l'analisi lo trova dai controlli, al costo di una seconda lettura. Un nastro di prima che diverge per
  un'altra ragione si legge tre volte prima di dirlo.
- **Fra piattaforme diverse non è garantito.** Il nastro dipende dalla libreria matematica (seno, esponenziale…), dal
  compilatore e da `std::hash` per il codice di missione (capitolo E5, §E5.6); la ricetta del dossier 09 §1.3 chiede
  «stessa libreria matematica (o funzioni trigonometriche nostre)», e oggi è la libreria del sistema. Provato solo su
  Linux con GCC.
- **Il volo chiuso con la finestra** si salva dalla 1.9.0 (§E6.3.10), salvo un lancio da molto in alto, che dura più dei 3 s d'attesa. Si perde ancora con `F11` (il banco di prova) e se il programma cade.
- **I nastri chiusi dalla pausa fino alla 1.8.0** (CHIUDI IL VOLO) non hanno la fine a comando sull'ultimo passo: il replay dice **DIVERGE** e il volo non finisce. Dalla 1.9.0 la chiusura va sul nastro. Quelli vecchi restano come sono, ma si
  riconoscono: la testa dice *interrotta*, l'ultimo passo non ha la fine a comando, a nastro finito la scena è ancora in volo, e l'impronta del volo, con la fase e la fine della testa, è quella finale del nastro.
- **La seconda sortita della stessa partita, fino alla 1.8.0**, partiva con qualcosa di quella prima (il conto delle armi, l'aereo in acqua, la torretta che insegue, il grilletto tenuto): il suo nastro può divergere, perché il replay parte sempre da un volo
  nuovo. Dalla 1.9.0 ogni decollo riparte da capo. Vale anche per chi rivede: il replay decolla di nuovo a ogni salto all'indietro, e un volo di guerra rivisto alla 1.8.0 contava ogni volta un aereo della NATO abbattuto in più, e non era più quel volo.
- **Il primo giro dell'analisi, dalla seconda sortita di una guerra in poi**, calcola il seme della sortita con l'ora del foglio e non con quella della guerra (`ScenaMissione::nuova`: l'ora si imposta dopo la partenza). Se in quel volo il
  seme conta, per esempio con un'avaria per danno, il replay può dire DIVERGE di un nastro buono; il volo rifatto da un salto all'indietro è quello giusto. Non corretto alla 1.9.0.
- **I segni a matita sulla carta** (briefing, `F3`, `SEG`) restano per tutta la partita, entrano nella lista dei bersagli e non vanno sul nastro: se la torretta si asserve dalla lista, un nastro volato con segni fatti prima del decollo può
  puntarla altrove e divergere. Non corretto alla 1.9.0.
- **Una rotellata in avanti sulle colonne MOTORI o ARMI E SAU** scriveva, alla 1.8.0, un'azione che la lettura rifiutava («una zona del cockpit che non esiste»), e il nastro intero non si apriva. Dalla 1.9.0 la lettura conosce anche quelle
  zone (`ZONE_NUOVE`, `replay.cpp`): si aprono anche i nastri già scritti. La 1.8.0 continua a rifiutarli.
- **Nessuna firma**: le impronte dicono se il volo rifatto è quello del nastro, non chi l'ha volato; un nastro
  ricostruito da zero con comandi diversi e impronte ricalcolate sarebbe «fedele».
- **L'impronta non copre tutto**: telemetria, prove, radio e disegno ne sono fuori per scelta; la fedeltà del
  debriefing rifatto si regge sul determinismo, non sul controllo. Per bombe e punti di rotta entra la somma delle
  coordinate: due stati con le coordinate scambiate darebbero la stessa impronta.
- **L'ultimo spezzone** del volo, sotto i 10 s, è controllato solo dall'impronta finale; un nastro non finito (impronta
  finale 0) non ha nemmeno quella.
- **Nessuna compressione**; un nastro col pilota di prova pesa circa 0,8 kB al secondo.
- **Tempo d'analisi**: per 7 minuti di volo, poco meno di 2 secondi alla prima misura; l'8/11/2026 se ne misurano 8–10
  senza finestra (macchina con carico ≈ 3 su 24 thread). Il volume 1, §15.1, dà la forbice; non è stato rimisurato alla 0.104.0.
- **Camera libera, camere sui mezzi e segnalibri** non ci sono. La telemetria è a 1 Hz: picchi di carico più brevi di un secondo possono mancare dal massimo del sommario.
- **«Percorsi»** misura in orizzontale fra campioni a 1 s: in virata stretta sottostima di poco.
- **Il messaggio del nastro ricevuto** rimanda a un «menu dei replay» che non esiste (`scena_editor.cpp:418`).

## E6.7 Casi di prova

In `engine/test/prove_replay.cpp`, salvo dove detto.

- **`prove_correzioni_117.cpp`** (*nodo 117, 1.9.0*), nove casi: la seconda sortita di una partita contro la stessa in una partita nuova dallo stesso stato del teatro (impronta a ogni passo, voto, penalità, riga del libretto, registro, teatro), col pilota di
  prova e coi comandi lasciati premuti; la bomba di un volo che non pesa sul voto di quello dopo; il volo dopo un ammaraggio; CHIUDI IL VOLO dalla pausa con tastiera e mouse a sei durate, uguale al tasto `E`, e con la fine già in arrivo; l'autodifesa a regola accesa e spenta e nella scena che prepara un nastro
  della 1.8.0; ESCI DAL GIOCO in un volo ripreso.
- **`prove_obiettivi_118.cpp`** (*nodo 118, 1.10.0*): il conto del catalogo, categoria per categoria; un testimone e un quasi per ognuno dei 184 gradi, e ogni condizione guastata da sola; regole cambiate, ripreso, editor, escalation, aereo perso, lampada e campo assente
  su ogni obiettivo; il catalogo sbagliato in 33 modi, con file e riga, e la cartella che non c'è; il ricalcolo che non aggiunge; il preso che resta preso; le condizioni di un volo in corso; le righe `O` con la sola lettura e il disco pieno; i voli della 1.9.0, due piloti, il volo ripreso; la ricognizione col tavolo riaperto;
  chiedere i fatti in volo non cambia l'impronta; 1.10.0 viene dopo 1.9.0.
- **`prove_libretto_117.cpp`** (*nodo 117, 1.9.0*), ventiquattro casi, più uno in `prove_libretto_117_finestra.cpp` con SDL e il driver finto: il nome (24 caratteri, `|`, controlli, UTF-8 rotto; maiuscole con accenti e cirillico), due nomi due file, il nome dato dopo i primi voli, cambiato, ripetuto; le opzioni senza libretto, con uno che non c'è o storto (`../x`); la stessa chiave in un altro libretto; i valori coi
  separatori; assente e zero; il file nuovo, a metà, futuro, estraneo, in sola lettura, col disco che finisce; la rettifica e i totali; un volo una riga, un nastro rivisto nessuna, un volo ripreso la sua; la finestra chiusa in volo, in pausa e con le
  opzioni aperte, con lo stesso teatro di CHIUDI IL VOLO; «Porta aperta» con la stessa impronta a raccolta accesa e spenta, e i campi uguali alle formule del SOMMARIO; il nastro rigiocato che racconta gli stessi fatti, e il volo dopo che non eredita quelli di prima; la ricognizione col tavolo e le sue rettifiche; la guerra nuova.
- **`prove_azioni_110.cpp`** (*nodo 110, 1.6.0*), sette casi: l'impronta di `GeometriaNastro640` è quella presa dalla 1.7.0, e ogni comando di allora c'è ancora con lo stesso nome (fino alla 1.7.0 si confrontava col cockpit di oggi, che dalla 1.8.0 è un altro); l'interprete (x = 640, y = 480 e −1 sono fuori in
  ogni vista; ogni punto della finestra a 2× torna nel suo pixel); ogni azione scritta e riletta esatta, il file tagliato in ogni punto e coi byte cambiati; un nastro a punti che
  resta formato 9 coi limiti fissi; lo stesso volo registrato a punti e ad azioni, tutti e tredici i tipi: stessa impronta, tutti e due fedeli, e dal primo si ricava il secondo byte per byte; **gli
  stessi due nastri con un cockpit spostato apposta** (MFD, strumenti di volo, carta F3, pompe, luci, radio, manette): stessa impronta; la ripresa da un nastro a punti della 1.5.1 e da uno della 0.83.0,
  salvata e riletta fedele.

- **«replay: il file conserva ogni comando, esatto»**: un nastro con tutti i campi accesi, assi 0,1, −0,7, 1/3, 0,9,
  due azioni (un punto sulla carta e la pagina PIAN spostata; fino alla 1.5.1 il clic e la carta −37, 512), vista, punta, brandeggio quantizzato, poi 1300 passi vuoti: 1303 passi, 3 cambi (due
  aggiunte uguali fanno un cambio solo); riletto, ogni campo torna, i comandi a ogni passo sono uguali e `in_byte`
  è identico byte per byte.
- **«…un file rovinato o malevolo si rifiuta con la causa, mai a metà»**: tagliato in ogni punto si rifiuta; «non è
  un file», «in più» per un byte in fondo, «nome della missione» per `../../segreti`; ogni byte dall'ottavo in poi
  messo a 0x00, 0xFF o 0x80 dà un rifiuto o un nastro con almeno un passo e tasto dell'MFD ≤ 9.
- **«…la missione intera rigiocata dal file dà lo stesso volo»**: il volo del pilota di prova ha ⌊passi/600⌋ controlli,
  versione e impronta finale giuste; riletto e rigiocato, nessuna divergenza, stessi dati, stessa versione, stessi
  eventi nello stesso ordine; in fondo, debriefing, stessa impronta, stesso voto, e il registro rifatto è identico al
  nastro byte per byte.
- **«…ogni decollo è uguale al primo, anche se quello prima ha cambiato l'interfaccia»**: 900 passi, poi pagina RCS,
  vista console, fine, Invio: al nuovo decollo vista frontale, pagine CART e TV, stessa impronta e stesso nastro.
- **«…il brandeggio è il comando finale, le regolazioni di chi guarda non contano»**: rivisto con fondo scala 7,
  3 conteggi per campo, passo 0,5: nessuna divergenza, stessa impronta.
- **«…salti avanti e indietro, viste e disegni non cambiano il volo»**: a 120 s il cursore è 7200; le impronte a 120 e
  210 s sono diverse fra loro e tornano uguali dopo avere disegnato sedici viste e saltato avanti e indietro; 5 s in
  vista frontale o divina danno la stessa impronta.
- **«…pausa, velocità, eventi, clic sulla linea temporale, Esc»**: dopo 60 passi il cursore è 60; in pausa non si
  muove; a ×¼ 40 passi della finestra fanno 10 del nastro, a ×16 10 ne fanno 160; destra porta a 2 s prima del
  prossimo evento; un clic a metà della linea (x = 56 + 288) porta a metà durata entro l'1 %; a nastro finito Spazio
  riavvolge sotto i 60 passi.
- **«…R riprende il volo da quell'istante, e il nuovo nastro continua da lì»**: ripreso a 100 s (passo `qui`), 300 passi
  di virata e fine: il nastro nuovo ha `qui + 301` passi, coincide col vecchio prima di `qui`, ha la virata dopo; e
  rigiocato è fedele e arriva alla stessa impronta.
- **«…un nastro alterato o scritto con altri dati si denuncia»**: cambiata la cloche nel novecentesimo cambio (il pilota
  cambia i comandi quasi a ogni passo: verso i 15 s), la divergenza è segnalata prima di 60 s; con l'impronta dei dati cambiata di un bit e versione «0.1.0»,
  `dati_diversi` e `versione_diversa`; con una missione che non esiste, errore col suo nome.
- **«…l'impronta dei dati cambia coi dati, non coi comandi»**: cambiare `comandi/c.toml` non la cambia, cambiare
  `radar/a.toml` sì. Dalla 0.73.1: senza `mondo`, `carta` e `traffico_aereo` l'impronta e quella di allora coincidono;
  cambiare un file in una di quelle tre cartelle cambia l'impronta e lascia uguale quella di allora.
- **«…un nastro alterato o scritto con altri dati si denuncia»**, parte della 0.73.1: sui dati del gioco l'impronta nuova
  e quella di allora differiscono; un nastro «0.73.0» con quella di allora non è ALTRI DATI, lo stesso nastro con la
  versione del gioco sì, e un nastro «0.73.0» con l'impronta nuova sì.
- **Bolle**: «radar: la stima è il passaggio vero, senza estrazioni; la bolla ha lobi, notch e terreno», «radar: la
  bolla rispetta i limiti di elevazione…», «replay: sul volo vero la bolla dice le stesse cose della stima…»: i numeri
  sono nel capitolo C1. «replay: la vista divina disegna fasci, bolle, lobi e linea temporale».
- **Regole sul nastro**: «regole del volo: di serie quelle vere; cambiano la fisica, vanno sul nastro e il replay le
  rifà» (E5, §E5.7).
- **Stato sul nastro**: `prove_missione.cpp`, «teatro: dalla scheda le sortite si seguono, e il nastro porta con sé il
  mondo in cui è partito» (E5, §E5.7); «notte: … il nastro di notte si rifà uguale», «nodo 35: il cielo va avanti in
  volo, anche sul nastro».
- **File della missione sul nastro**: `prove_editor.cpp`, «nastro: porta il file della missione; i nastri di prima si
  leggono senza»: il nastro della regia (formato 6) non ha il file; con un testo aggiunto e riletto in formato 7 il
  testo, i passi e le regole tornano.
- **Configurazione**: `prove_configurazione.cpp`, «configurazione: un volo con carrello, flap e aerofreno si rivede
  dal nastro uguale, fino all'impronta».
- **Orologio**: `prove_nucleo.cpp`, «orologio: passi interi senza perdite e limite ai passi per fotogramma»: 100 volte
  0,01 s danno 59 o 60 passi (contati in 16 667 µs); un fotogramma di 10 s si taglia a 0,25 s; il passo che la scena
  riceve è 1/60 esatto (0.72.7).
- **Il passo**: «replay: in finestra e in regia il passo è lo stesso, 1/60 esatto (0.72.7)»; «replay: un nastro
  registrato come in finestra torna fedele per tutte e due le strade, con una lettura sola»; «replay: i nastri di prima
  della 0.72.7 tornano col passo di allora, che si riconosce dai controlli» (a 16 667 µs due letture, a 1/60 una; sotto i
  10 s lo decide l'impronta finale); «replay: un nastro di prima che non torna con nessuno dei due passi diverge, come
  prima» (tre letture, rivisto a 1/60).

*Esempio svolto dell'8/11/2026*, col binario della 0.73.0. `--istantanea-debriefing … --salva-replay pilota.prz`:
26 521 passi della scena, impronta E31E14DB4DDD1603; il nastro ha 26 520 passi (442,0 s), 26 498 cambi,
⌊26 520 / 600⌋ = 44 controlli, 358 381 byte; magia `PRZRPLY7`, versione 0.73.0, impronta dei dati FFA563A660EDCC39,
seme 1986, fine 1 (rientro), esito 2 (parziale), voto 3, stato, regole e missione vuoti. `--istantanea-replay …
pilota.prz 120`: 45 eventi, «fedele», «passo 1/60 (1 letture)». Lo stesso per il nastro della regia (0.67.0, formato 6),
«fedele» in una lettura, e per quello della finestra della 0.72.6
(`prova_a_mano/nastri_riferimento/v0.72.6_finestra.prz`, impronta 49B27DFDB89A8891), «fedele» con «passo 16 667 µs (2
letture)». Alla 0.72.6 lo stesso volo dava 26 515 passi, impronta 104F47F961AB2EEA, 358 287 byte.

Senza prova automatica: il salvataggio a fine missione dal gioco in
finestra, il trascinamento di un `.prz` fino alla riproduzione, le pagine del debriefing nei loro numeri (solo
disegnate).

## E6.8 Fonti

- Visione §10.4 (il replay: codice partita e ingressi, viste, tempo, ripresa, scambio, statistiche dalla traccia),
  §10.3 (debriefing e statistiche), §15 (riuso da 688 di orologio, generatore, statistiche, replay).
- Dossier 09 §1.3: determinismo come principio [A] e ricetta [B].
- Concept della torretta, `docs/02_concept_torretta_ottica.md` §4.5: il comando finale quantizzato sul nastro.
- Dossier 06: la fisica dietro bolle, notch e lobi (capitoli C1–C3).
- `engine/README.md`: «Il replay (nodo 8)», «Il debriefing a pagine e la linea del tempo (nodo 54)», «L'editor cresce
  (0.70.0)» (formato 7), le voci delle correzioni 0.72.4 e 0.72.6 (regole spente per i nastri vecchi).
- Volume 1: capitolo 15 (uso del replay), capitolo 12 §12.5 (debriefing). Volume 2: A1 (passo fisso e
  interpolazione), E5 (seme, impronta dei dati, missioni), C1 (Pd e bolla), E4 (prove).


## Il lavoro del tavolo accanto al nastro (dalla 1.4.0)

Le marche del tavolo luminoso, il rapporto rapido e le assistenze del tavolo non sono comandi di volo: il nastro non li tiene. A rientro
consegnato il gioco scrive, accanto al nastro del volo, un file di testo con lo stesso nome e `.tav` al posto di `.prz` (formato nel
capitolo E5, §E5.3.27). **Come si rigioca un tavolo**: si rigioca il nastro, che rifà gli stessi fotogrammi del ФКП e del Rakurs
(provato nodo per nodo dalla 1.1.0), poi si rilegge il file: le marche cadono sugli stessi punti degli stessi fotogrammi, e il giudizio e
il valore tornano uguali (la prova lo controlla marca per marca). L'interprete si rifà dal seme della sortita. Un file d'un altro volo
(un'altra impronta finale) si rifiuta. Da riga di comando: `prizrak --istantanea-tavolo <immagine> <nastro.prz>`.
