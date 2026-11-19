# Progetto: tipo di conflitto, traffico civile, missioni sperimentali

*Del 19/11/2026, sul motore alla 0.84.3 (`main` 9b78eed). Documento di progetto unico per tre voci del catalogo
(`09_catalogo_e_percorso.md`): **F19** (scelta del tipo di conflitto), **F18** (traffico civile: danno collaterale, copertura,
«incidenti») e **F16** (missioni sperimentali). I dati vengono dai dossier 30 §8, 32 §6 e §8, 35 e 36; le decisioni per l'utente
stanno al §1.2. Quando dico STIMA o PROPOSTA DI GIOCO è una scelta di progetto e non un fatto. Vale la regola: **i limiti reali
sono la base, e solo l'utente li allarga**. Questo documento non cambia il catalogo 09, il piano 07, il manuale né il codice: le
modifiche le fa l'orchestratore dopo l'approvazione. Non contiene codice.*

*Prizrak è un simulatore da computer, di gioco e di studio storico. Tutto ciò che segue resta al livello di gioco: profili di volo,
stati del mondo, punteggi, interfaccia. Nessun dettaglio operativo oltre ciò che i dossier già riportano da fonti pubbliche.*

*Nota sul numero: il catalogo (§5, tappa 1 bis) riservava `docs/10` al progetto del rifornimento in volo. Con la decisione di
progettare prima F16, F18 e F19 insieme, il rifornimento diventa `docs/11` (§8.3).*

---

## 1. Sintesi

### 1.1 L'idea in breve

Le tre voci si progettano insieme perché rispondono alla stessa domanda: **in che mondo si vola stanotte**.

- **F19** dà al mondo quattro **gradini di conflitto**: guerra fredda, crisi, guerra limitata, guerra convenzionale. Il gradino non è
  una difficoltà: è un insieme di regole. Decide che cosa ci è permesso (regole d'ingaggio nostre), che cosa è permesso agli altri
  (regole e prontezza di NATO e Patto), che cosa fa l'avversario in volo e a terra (le sue «missioni»), come si giudica il volo (voto,
  penalità, che cosa è fallimento) e quali missioni vengono offerte. A parte, come asse separato, sta la **qualità dell'avversario**:
  non cambia le regole né le macchine, cambia quanto bene le persone le usano.
- **F18** fa del traffico civile una parte del gioco e non uno sfondo: il civile ha i suoi segni, può coprire, può vedere, può
  finire nel fuoco di chiunque per errore. A ogni gradino il cielo civile è diverso (pieno in pace, spostato in crisi, escluso da una
  zona in guerra limitata, chiuso in guerra), e con lui cambia quanto ci si può nascondere e quanto si rischia di far pagare a un
  altro la propria presenza.
- **F16** porta le missioni che non sono bombardamenti: misurare la propria firma, fare da bersaglio alla propria difesa, sparire
  quando il mondo guarda dall'altra parte, obbedire a un annullamento. Quasi tutte vivono al gradino più basso, ed è lì che il
  gioco ha il suo centro.

Il tributo a F-19 Stealth Fighter è l'**idea**: prima del volo si sceglie il tipo di conflitto, e con esso cambiano regole
d'ingaggio, punteggio e missioni (§3.1, con le fonti). Non si prendono nomi, testi, missioni né tabelle di quel gioco, e in due
punti si va apposta in senso contrario: da noi distruggere di più non vale di più, e i civili restano protetti a ogni gradino.

**La regola del progetto non si sposta.** È sempre stata Guerra fredda: l'escalation è il fallimento, si nega ogni responsabilità, si
vola bassi, di notte, per fotografare o per un'azione mirata. Ai gradini alti cambia *che cosa* vuol dire escalation, non il fatto
che sia il fallimento:

| Gradino | Che cosa vuol dire «escalation» | Che cosa si nega | Che cosa resta uguale |
|---|---|---|---|
| Guerra fredda | qualunque prova che siamo stati noi; qualunque arma usata | tutto: il volo non c'è stato | notte, basso profilo, silenzio elettronico, una passata sola |
| Crisi | il fatto che fa precipitare la crisi in guerra | tutto, e costa di più: gli altri sono svegli | come sopra; non si colpisce |
| Guerra limitata | allargare la guerra: colpire fuori dalla zona, un bersaglio non assegnato, un civile, un sito protetto | l'aereo: che esista, che cosa sia | azione mirata, identificazione prima del colpo, nessuna caccia libera |
| Guerra convenzionale | perdere l'aereo dove altri lo raccolgono; colpire ciò che il comando ha vietato | il segreto dell'aereo (rottami, foto, un uomo) | civili e siti protetti; il Prizrak resta un mezzo raro per colpi precisi, non un cacciabombardiere di massa |

### 1.2 Decisioni che spettano all'utente

Ogni decisione ha le alternative e una raccomandazione. Le motivazioni lunghe stanno nei paragrafi indicati.

| # | Decisione | Alternative | Raccomandazione |
|---|---|---|---|
| **U1** | **Dove si sceglie il gradino** (§3.9) | **A**: nelle missioni singole, nella partita veloce e nell'editor si sceglie liberamente fra i gradini che la missione ammette; la campagna resta di Guerra fredda e il suo gradino è lo stato del mondo. **B**: ogni missione ha un gradino fisso, nessuna scelta. **C**: scelta libera dappertutto, anche in campagna | **A**. Tiene la decisione del 6/11/2026 (la guerra aperta è l'esito peggiore della campagna) e dà alla missione singola la scelta che aveva F-19 |
| **U2** | **Quanti gradini** (§3.2) | quattro (con la crisi in mezzo); tre come nel gioco del 1988 | **quattro**: la crisi è già nella visione §10.1, nel concept 05 §5.5 e nel motore (il livello «allerta» del nodo 82) |
| **U3** | **Che cos'è la «guerra limitata» davanti a Fulda nel 1986** (§3.3) | **A**: uno scontro armato locale, chiuso in una **zona delle operazioni** dichiarata, che tutte e due le parti cercano di non allargare (finzione dichiarata: non c'è un caso storico). **B**: una guerra convenzionale con regole nostre più strette e basta. **C**: non offrirla in questo teatro, tenerla per i teatri futuri | **A**, dichiarata PROPOSTA DI GIOCO nel manuale. È la sola forma in cui «l'escalation è il fallimento» resta giocabile a guerra iniziata |
| **U4** | **Le cinque missioni d'attacco oggi «in pace»** (Cintura nord, Occhio spento, Colonna di Hersfeld, Lauda, Waldheide) (§3.8) | **A**: diventano missioni di guerra limitata (Waldheide solo di guerra convenzionale), e ai gradini bassi lo stesso luogo offre una ricognizione. **B**: restano come sono | **A**. Bombardare un sito NATO «in pace» contraddice la regola del progetto; col gradino giusto le stesse missioni tornano coerenti senza perdere un file |
| **U5** | **La qualità dell'avversario** (§3.7) | **A**: quattro livelli, scelti dal giocatore per la NATO; per il Patto la decide lo scenario. **B**: un solo cursore per tutti e due i blocchi. **C**: niente asse separato | **A**. La qualità sposta i valori **dentro** le forbici già dichiarate (ritardi, attenzione, errori); non tocca portate, cinematica né numeri dei reparti |
| **U6** | **Il punteggio** (§3.6) | **A**: resta il voto da 1 a 5 della scala sovietica, con penalità diverse per gradino; in più un **coefficiente della sortita** che pesa il voto nella carriera secondo la qualità dell'avversario e le regole di volo standard. **B**: punti e moltiplicatori come nel 1988. **C**: solo il voto | **A**, col coefficiente che **non** dipende dal gradino: ogni gradino si giudica con le sue regole, e la guerra non deve valere più della pace |
| **U7** | **Armi a bordo ai gradini bassi** (§3.4) | **A**: in guerra fredda di serie niente armi (carico da ricognizione o serbatoio); in crisi sono ammessi i missili d'autodifesa, e usarli è lecito solo dopo che l'altro ha sparato. **B**: sempre armati, e ogni colpo è fallimento. **C**: come dice il foglio di ogni missione, senza regola generale | **A**. Una bomba sovietica intatta in un campo è una prova (06 §6): in pace il modo più sicuro di non lasciarla è non portarla |
| **U8** | **Il gradino cambia durante il volo?** (§3.10) | **A**: no: schieramenti e prontezza si fissano al decollo, come oggi; in volo cambia solo lo stato delle armi (già nel motore), e il passaggio di gradino si decide alla chiusura della sortita. **B**: sì, con reparti che escono dalle caserme a volo iniziato | **A** per ora. B è il lavoro più grosso («il livello che cambia durante il volo» è fra i «non fa ancora» dei nodi 82 e 84) e si può aggiungere dopo |
| **U9** | **La guerra scatenata in campagna** (§3.10) | **A**: come oggi, chiude la campagna come fallita. **B**: la campagna prosegue al gradino più alto, «nel mondo che hai rotto» | **A**. La guerra si vola come scenario scelto, non come premio di consolazione |
| **U10** | **Quanto raro il civile colpito** (§4.4) | **A**: nessun tetto; rarità ottenuta dalle catene di cause e **misurata** con una prova a lotti (soglia proposta: non più di un caso su 500 sortite di prova in guerra fredda, PROPOSTA DI GIOCO); dopo il primo caso è il mondo a ridurre l'esposizione (aerovie spostate, scorte). **B**: in più un tetto fisso di uno per campagna | **A**. Un tetto è un fatto messo a mano, e il progetto del mondo vivo li esclude |
| **U11** | **Che cosa costa al giocatore un civile colpito** (§4.4) | **A**: tre casi distinti. Colpito da un'arma nostra: voto 1 e carriera chiusa. Colpito da una difesa che reagiva a noi: missione fallita (voto non oltre 2) e una nota che resta nella carriera. Colpito senza nesso con noi: nessuna penalità, il mondo cambia. **B**: carriera chiusa in tutti i casi con un nesso (è la lettura più severa del dossier 36, T2) | **A** |
| **U12** | **Come si rendono anonimi i voli civili** (§4.2) | **A**: compagnie e nominativi **inventati**, in stile d'epoca, dichiarati tali nel manuale; i nastri di prima tengono i nomi di allora. **B**: sigle neutre («LINEA 214») | **A**: la radio resta credibile, e nessun relitto porta un nome vero |
| **U13** | **Il reparto di copertura alla Sosna** (P20, §5.1) | una squadriglia di cacciabombardieri (per esempio Su-17); un reparto di elicotteri | **cacciabombardieri**: spiegano la pista, i ricoveri e i voli di notte. Il tipo esatto è una STIMA da confermare col dossier 13 |
| **U14** | **Quanto spesso «Annullata»** (P19, §5.1) | **A**: fra il 3 e il 5% delle missioni vere in guerra fredda e in crisi, dal seme; mai in addestramento; conta come missione eseguita bene. **B**: solo in campagna, scritta a mano in punti scelti | **A**, con la percentuale PROPOSTA DI GIOCO da tarare |
| **U15** | **Dove sta il rifornimento in volo** (C14, F15) (§8.3) | **A**: dopo il primo lotto di F16 (nodi 90–91), col suo progetto `docs/11`. **B**: subito dopo il nodo 85. **C**: dopo tutto questo progetto | **A**: a quel punto ci sono gli ordini in volo e gli eventi di teatro che servono all'appuntamento con la cisterna, e non si lavora sugli stessi file |
| **U16** | **L'ordine delle tappe** (§8) | **A**: prima il gradino e il voto, poi le missioni del primo lotto, poi rifornimento, qualità, zona, civili, avversario. **B**: prima tutto F19 (gradino, qualità, zona, avversario), poi F18, poi F16 | **A**: dà presto missioni nuove da volare e lascia per ultimi i pezzi più grossi e più rischiosi |

---

## 2. Stato di oggi

Letto nel codice e nei documenti il 19/11/2026, alla 0.84.3. Serve a non riprogettare ciò che c'è.

### 2.1 Il conflitto

- **Due stati soli per la missione.** `DatiMissione::guerra` (dal foglio della missione, chiave `guerra`) dice se la missione è di
  guerra aperta. Delle sei missioni in `data/missioni`, una sola lo è («Porta aperta»); le altre cinque sono dichiarate «in pace»
  e sono tutte attacchi con bombe guidate.
- **La tensione del teatro** (`StatoTeatro::tensione`) è un numero che sale coi fatti e cala col tempo. I nomi (`nome_tensione`):
  calma sotto 0,5; qualche domanda sotto 1; allerta sotto 2; crisi sotto 4; guerra da 4 (`TENSIONE_GUERRA`, PROPOSTA DI GIOCO).
  Una missione può chiedere una tensione minima per il suo volo (`[forze] tensione`, dall'editor).
- **La guerra aperta è uno stato del mondo** (`StatoTeatro::guerra_aperta`, nodo 55): la accende una missione di guerra o la
  tensione che arriva a 4. Chiude il cielo civile, spegne le luci, libera le armi.
- **Lo schema NATO a tre livelli** (nodo 82, `SchemaNato`, dal dossier 30 §8.2, PROPOSTA DI GIOCO dichiarata): pace, allerta, guerra.
  Il livello lo dà `VoloProva::livello_nato`: guerra se la missione o il teatro sono in guerra; allerta dalla tensione 1; se no
  pace. Per ogni categoria (SAM, corto raggio, caccia, armi leggere) lo schema dice lo stato delle armi (HOLD, TIGHT, FREE) e
  risponde «può sparare?» col perché; l'autodifesa di chi è attaccato vale sempre. In pace il corto raggio è in caserma e c'è una
  batteria pronta per battaglione.
- **La catena del Patto** (nodo 84, `CatenaPatto`, dal dossier 32 §6 e §8, PROPOSTA DI GIOCO dichiarata) usa gli stessi tre
  livelli: in pace il fuoco lo ordina solo Wünsdorf, dopo che i caccia hanno esaurito segnali, razzi e raffica; in crisi serve
  l'ordine della divisione e le armi a vista decidono con una probabilità divisa per cinque; in guerra fuoco libero fuori dal piano
  dopo l'interrogazione. Dentro il piano della sortita (corridoio, finestra, zona della base) nessuno spara, a qualsiasi livello.
- **L'E-3** (nodo 72) vola in pace sull'aereo del calendario, e dall'allerta e in guerra su orbite proprie.
- **I caccia** si fanno più pronti con la tensione (da 1 e da 2).

**Che cosa manca.** Un terzo e un quarto stato per la missione (crisi e guerra limitata come scelte, non come numeri); una zona in
cui la guerra c'è e fuori no (i due README lo elencano fra i «non fa ancora»: «le retrovie in TIGHT e i corridoi in guerra»); il
livello che cambia durante il volo; le attività dell'avversario oltre l'addestramento di pace e la reazione a noi (nessun pacchetto
d'attacco, nessuna ricognizione sua, nessuna dispersione); una qualità dell'avversario; una schermata in cui scegliere.

### 2.2 Le missioni

- **Un formato solo** (`data/missioni/*.toml`, `DatiMissione`): partenza, rotta coi tempi, obiettivi, finestra, testo dell'ordine.
  **Gli obiettivi sono tutti di distruzione**: elementi di un sito per ruolo, mezzi di una colonna, un punto da colpire, strutture
  di un luogo. Non esiste un obiettivo «misura», «fotografa», «non farti vedere», «segui».
- **Gli esercizi d'addestramento** (nodo 71, `Esercizio`) hanno invece fasi, misure e soglie col voto da 2 a 5: è il pezzo più
  vicino a ciò che serve alle missioni di F16.
- **La scheda degli ordini** (nodo 26) elenca le missioni per numero; la **partita veloce** (nodo 64) genera una missione da un
  seme e da un codice che contiene, fra l'altro, «pace o guerra»; l'**editor** ha le righe DIFESE e TENSIONE.
- **Tutte le missioni portano la data del 17 ottobre 1986**; gli esercizi volano nel giorno del loro foglio (dalla 0.73.1).
- **Gli ordini arrivano solo sul foglio**: in volo il comando non parla al pilota, salvo l'autenticazione (nodo 57) e i segnali
  d'intercettazione (0.84.1–0.84.3).

### 2.3 Il punteggio e le prove

- **Il voto** (`Missione::voto`, PROPOSTA DI GIOCO) va da 5 a 1: nasce dall'esito (riuscita, parziale, fallita) e dal modo in cui è
  finito il volo; si tolgono i punti dei danni civili (edifici e siti protetti, fino a 3) e, **solo in pace**, quelli delle prove
  (sospetto 1, attribuita 2, crisi 3). Se per questo volo è scoppiata la guerra, il voto è 1.
- **Le prove** (nodo 54, `RegistroProve`): ogni indizio ha un grado da 1 a 9 (rumore, traccia, traccia registrata, radio o
  emissione, testimoni terzi, foto, sagoma e frammenti, rottami, un uomo), una parte che lo possiede (NATO, Patto, civili) e quattro
  valori separati (rilevato, correlato, attribuito, intenzione). `giudica` produce la negabilità (piena, dubbi, sospetto,
  attribuita, crisi), le conseguenze nei giorni seguenti e la tensione aggiunta.
- **Il debriefing** ha già le righe di chi ha sparato e con quale permesso (nodi 82 e 84), il fuoco amico col «che cosa è mancato»,
  le battute radar passate «sotto un aereo di linea».

**Che cosa manca.** Un voto che cambi regole secondo il gradino (oggi cambia solo fra pace e guerra, e in guerra le prove non contano
affatto); una penalità per l'arma usata senza autorizzazione o sul bersaglio non assegnato; un giudizio differito ai giorni dopo
con le versioni delle parti; qualunque conseguenza per un aereo civile colpito.

### 2.4 Il traffico civile

- **Il calendario** (nodi 48–51, `CalendarioAereo`, `data/traffico_aereo/rete.toml`): ogni aereo vola perché ha un orario; linea,
  charter, cargo, posta, trasferimenti, aviazione generale, militari. Tre livelli di vita: sul piano, attivo sotto i 40 km, pieno
  sotto gli 8 km. Imprevisti: guasto a terra, riattaccata, rientro, motore, emergenza medica, uccello, **radio persa**, nebbia;
  deviazioni e ritardi che si propagano.
- **Il quadro radar** (nodo 49): ogni radar vede tutti; chi ha il transponder risponde; due quadri (il centro della difesa NATO e
  Francoforte civile) correlano le tracce coi piani. **La cella di risoluzione c'è già** (`Radar::chi_copre`): per chi non risponde,
  dentro fascio e risoluzione, l'eco più debole non esce se l'altra è più forte, salvo una piccola quota di echi doppi. *Il dossier
  36 (T6) dice che la fusione delle echi è da aggiungere: è superato dal codice, e il primo passo del nodo relativo lo verifica.*
- **Chi guarda** (nodo 50, `Controllore`): il controllore civile nota una traccia con una probabilità che dipende dal carico; può
  avvisare, spostare un volo, chiamare i militari. C'è già un tipo di fatto «rapporto» e uno «incontro».
- **Scia, urto e vista** (nodo 51): la scia di ogni volo vicino agisce sul Prizrak; la collisione è vera; un volo vicino può
  vederti e reagire.
- **Un volo può essere colpito** (`CalendarioAereo::colpito`, `danneggiato`): cade, o dichiara l'emergenza e devia. L'illuminatore
  dell'I-HAWK fra due echi a meno di 400 m prende quella sbagliata una volta su tre (nodo 82, STIMA): è la prima «porta» da cui un
  aereo terzo può entrare nel fuoco.
- **Le compagnie di `rete.toml` hanno nominativi d'epoca veri.**

**Che cosa manca.** Regole e conseguenze per un civile colpito (lo dicono i «non fa ancora» dei nodi 82 e 84); l'errore per le
armi diverse dall'I-HAWK; l'identità del civile come somma di segni per le difese del Patto; il rapporto dell'equipaggio che
diventa prova solo se coincide con altro; l'orario dei voli nel briefing; gli eventi (fuori corridoio, dirottamento); il cielo
civile che cambia col gradino oltre il «chiuso in guerra»; i voli anonimi.

---

## 3. F19: il tipo di conflitto

### 3.1 Che cosa offriva F-19 Stealth Fighter, e che cosa se ne prende

Controllato in rete il 19/11/2026 (ricerca autorizzata dall'utente; fonti al §10). In sintesi, con parole nostre:

- Il gioco di MicroProse (1988, MS-DOS; poi altre macchine) faceva scegliere prima di ogni volo la **regione** (quattro: Libia,
  Golfo Persico, Capo Nord, Europa centrale), il **livello di conflitto** (tre: guerra fredda, guerra limitata, guerra
  convenzionale), il **tipo di missione** (contro bersagli a terra o contro aerei, più l'addestramento), la **qualità
  dell'avversario** e il **realismo** del volo e dell'atterraggio.
- Il **punteggio** partiva dal valore dei bersagli e delle azioni, che cambiava col tipo di guerra e con le sue regole
  d'ingaggio, ed era poi moltiplicato secondo le scelte fatte: più difficili le scelte, più alto il moltiplicatore.
- In **guerra fredda** contava soprattutto il segreto: rendevano di più gli obiettivi assegnati e il tempo passato oltre le
  linee; farsi scoprire toglieva punti, colpire bersagli non assegnati ne toglieva, colpire civili o amici ne toglieva molti. In
  **guerra limitata** ogni bersaglio militare era lecito e le penalità erano più lievi. In **guerra convenzionale** i bersagli
  valevano di più, farsi scoprire non costava nulla, gli obiettivi assegnati pesavano meno.
- La **fine del volo** contava: lanciarsi costava una parte del punteggio, tanto più quanto più in territorio ostile. Il gioco
  chiudeva con esiti raccontati (il recupero, il titolo di giornale sul pilota catturato, la protesta di un paese neutrale).
- L'avversario pattugliava e, scoperto l'intruso, passava a una ricerca attiva.

**Che cosa si prende**: la scelta del conflitto prima del volo; il legame fra conflitto, regole d'ingaggio e giudizio; la qualità
dell'avversario come scelta separata; il racconto dell'esito. **Che cosa non si prende**: nomi, testi, missioni, valori e tabelle;
i punti per ogni bersaglio in più; i civili che in guerra diventano bersagli leciti. **Non verificato**: il capitolo sulle regole
d'ingaggio del manuale originale non è stato letto (solo la guida ufficiale del 1989 e l'enciclopedia); le fonti non concordano sul
numero dei livelli di qualità (tre o quattro secondo la versione); non si è trovato che cosa facesse l'avversario oltre a
pattugliare.

### 3.2 I quattro gradini

| Gradino | In una riga | Nel motore di oggi | Novità |
|---|---|---|---|
| **Guerra fredda** | pace armata: il mondo va per conto suo e non sa di noi | `guerra = false`, tensione sotto 1, livello NATO «pace» | nessuna: è il gioco di oggi |
| **Crisi** | le forze escono dalle caserme, nessuno ha ancora sparato | tensione da 1 a 4, livello NATO «allerta» | diventa una scelta, non solo un numero raggiunto |
| **Guerra limitata** | si spara, ma dentro una zona e sotto regole strette | non c'è | **zona delle operazioni** (§3.3) |
| **Guerra convenzionale** | la prima ora dell'operazione aerea di fronte | `guerra = true`, livello NATO «guerra» | nessuna per le regole; molte per l'attività dell'avversario (§3.5) |

Il gradino sta nel foglio della missione, in una sezione nuova (per esempio `[conflitto]`), con due informazioni: i **gradini
ammessi** e quello **di serie**. Un foglio di prima, che ha solo `guerra`, si legge così: `guerra = true` è guerra
convenzionale; `guerra = false` è guerra fredda, o crisi se il foglio chiede una tensione minima da 1 in su.

### 3.3 La guerra limitata e la zona delle operazioni (PROPOSTA DI GIOCO)

Davanti a Fulda nel 1986 una guerra limitata non c'è stata, e nessuna fonte dei dossier la descrive: è **finzione dichiarata**, e
il manuale lo dice. La forma proposta è la più piccola che regge:

- Un fatto d'armi locale (per esempio attorno a un corridoio aereo o a un tratto di confine) ha aperto il fuoco fra reparti dei due
  blocchi. I governi trattano. Le due parti combattono dentro una **zona delle operazioni** e hanno ordine di non uscirne.
- La zona è un poligono sulla carta, scritto nel foglio della missione o nello scenario. **Dentro** valgono le regole di guerra
  (per la NATO la colonna «guerra» del dossier 30 §8.2; per il Patto la riga «guerra» del 32 §6). **Fuori** valgono quelle della
  crisi (colonna «allerta»), con tutti svegli.
- Il cielo civile è escluso dalla zona e continua, spostato, fuori (§4.3).
- Per noi vale la tabella del §1.1: il fallimento è **allargare la guerra**.

La zona risolve anche un debito dei nodi 82 e 84 (le retrovie in TIGHT): è lo stesso meccanismo, uno stato delle armi che dipende
dal luogo. In guerra convenzionale la zona è tutto il teatro, e il comportamento è quello di oggi.

### 3.4 Le nostre regole d'ingaggio

Costruite sul concept 05 §5.5 (identificazione positiva per tensione) e sulla visione §10.5. Tutto PROPOSTA DI GIOCO.

| | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| **Carico di serie** | sensori, serbatoio di baia; niente armi (U7) | come sopra; ammessi missili aria-aria d'autodifesa | armi per il bersaglio assegnato e l'autodifesa | secondo l'ordine |
| **Colpire a terra** | mai | mai | solo il bersaglio assegnato, dentro la zona, con **tutti i criteri d'identificazione** spuntati oppure con l'autorizzazione del comando via radio (è un'emissione, e tarda 1–3 minuti: 05 §5.5) | bersaglio assegnato e secondari dell'ordine, coi criteri del giorno |
| **Colpire in aria** | mai | solo dopo che l'altro ha sparato; resta una prova grave | per autodifesa; un aereo assegnato come bersaglio solo se identificato | per autodifesa e contro i bersagli assegnati |
| **Civili e siti protetti** | intoccabili | intoccabili | intoccabili | intoccabili |
| **Oltre il confine** | solo se l'ordine lo dice, una passata sola | come sopra | dentro la zona | secondo la rotta |
| **Emissioni** | vietate | vietate | vietate, salvo la richiesta d'autorizzazione | vietato il radar salvo ordine; radio per la conferma al gruppo d'urto |
| **Se scoperti** | interrompere e rientrare; mai rispondere al fuoco | come sopra | proseguire solo se l'obiettivo lo vale: decide il pilota, e ne risponde | proseguire |
| **Getto del carico** | è lasciare una prova: ultima risorsa | idem | ammesso dentro la zona | ammesso |

Il briefing scrive queste regole in un punto dell'ordine, generato dal gradino, così che il foglio dica sempre che cosa è permesso
quella notte.

### 3.5 Regole, prontezza e attività degli altri

**La NATO.** Le prime tre righe sono lo schema del nodo 82; la colonna della guerra limitata e le attività sono nuove.

| | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| **Livello dello schema** | pace | allerta | guerra nella zona, allerta fuori | guerra |
| **SAM** | armi ferme; una batteria pronta per battaglione | armi strette; più batterie pronte, spostamenti di notte | libere nella zona, strette fuori | libere lungo il confine, strette nei corridoi amici |
| **Corto raggio** | in caserma | in posizione, criteri a vista | in posizione dappertutto; libero nella zona | libero davanti, stretto nelle retrovie |
| **Caccia** | coppia d'allarme in 5 minuti; identifica e scorta, non spara | pattuglie di giorno guidate dall'E-3; fuoco solo a vista e con autorizzazione | pattuglie di giorno e di notte sulla zona; fuoco nella zona | pattuglie, spazzate, scorta ai pacchetti |
| **E-3** | sull'aereo del calendario | orbite proprie | orbite proprie, arretrate | orbite di guerra |
| **In volo, le sue missioni** | addestramento a bassa quota nelle aree e negli orari veri; voli nei corridoi di Berlino, alcuni dei quali guardano (G11); ricognizione elettronica lungo il confine, dal suo lato; esercitazioni d'autunno | rinforzi in arrivo (trasporti); ricognizione più fitta lungo il confine; pattuglie; meno addestramento | ricognizione armata e colpi mirati **dentro la zona** contro radar, ponti e posti comando del Patto; scorta; soccorso | pacchetti d'attacco a bassa quota contro aeroporti e difese del Patto, **compresa la nostra base**; soppressione delle difese; interdizione delle colonne |
| **A terra, le sue missioni** | guarnigione; colonne d'esercitazione; missioni di collegamento alleate in RDT (G11) | **dispersione**: i lanciatori mobili lasciano i siti noti, i reparti vanno alle posizioni di schieramento, i radar cambiano posto di notte, compaiono le esche | come in crisi, più i reparti in combattimento nella zona | colonne verso le posizioni di difesa, punti di rifornimento avanzati, aerei dispersi (E13) |
| **Dopo che ci ha scoperti** (05 §6.4) | radar accesi più a lungo, attività coperte, esche | dispersione accelerata: le foto invecchiano prima | difese rafforzate attorno ai siti ripresi | sposta i mobili |

**Il Patto.** Come lo ha costruito il nodo 84; la colonna della guerra limitata è nuova.

| | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| **Chi ordina il fuoco** | solo Wünsdorf, dopo segnali, razzi e raffica dei caccia | la divisione per i SAM sovietici (1–3 minuti); Wünsdorf per la RDT | come in guerra nella zona, come in crisi fuori | il posto comando di ciascuno, dopo l'interrogazione |
| **Armi a vista senza interrogatore** | chiuse nei parchi | in posizione; probabilità d'aprire il fuoco divisa per 5 | piene nella zona, divise per 5 fuori | piene (32 §8.5) |
| **Dentro il piano della sortita** | nessuno spara | nessuno spara | nessuno spara | nessuno spara |
| **In volo** | il turno di volo sovietico e della RDT; i Mi-24 di confine; il reparto di copertura della Sosna (P20) | più coppie pronte; pattuglie lungo il confine; ricognitori e aerei d'ascolto più vicini al confine | caccia sulla zona; cacciabombardieri contro i bersagli della zona | l'operazione aerea di fronte: ondate, disturbatori, corridoi, fuoco amico al rientro (E6) |
| **A terra** | caserme; colonne d'esercitazione | reparti nei campi; contraerea sulle colonne | colonne verso la zona | colonne in marcia, contraerea in posizione |
| **Rischio per noi** | l'errore umano, fuori dal piano | le armi a vista sopra le colonne | fuoco amico nella zona, dove tutti sparano a ciò che è basso e veloce | il rientro: corridoio, finestra, codice |

**Regola di costruzione.** Ogni attività della tabella è un insieme di **voli del calendario e di reparti dello scenario**, ognuno
col suo piano, i suoi guasti e la sua radio, come vuole il progetto del mondo vivo (06 §3). Non sono eventi messi davanti al
giocatore: ci sono anche se lui non passa di lì. Il calendario militare ha già quattro generi di missione (area, confine, orbita,
trasferta): se ne aggiungono pochi (pattuglia, pacchetto, ricognizione, rinforzo), e per ogni gradino lo scenario dice quanti e
quando.

### 3.6 Voto, penalità, fallimento, negabilità

Resta il voto da 1 a 5 (U6). L'esito di base nasce come oggi dall'obiettivo e da come finisce il volo; cambiano le penalità.
Tutto PROPOSTA DI GIOCO, da tarare volando.

| Voce | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| **Prove in mano agli altri**: sospetto / attribuita / crisi | −1 / −2 / −3 (come oggi) | −1 / −2 / −3, e la tensione aggiunta pesa una volta e mezza | 0 / −1 / −2, e contano solo le prove **sull'aereo** (dal grado 6: foto, sagoma, rottami, un uomo) | 0 / 0 / −1, e contano solo rottami e uomo (gradi 8 e 9) |
| **Essere tracciati** | conta fra le prove | conta | non conta | non conta |
| **Arma usata senza autorizzazione** | voto 1 | voto 1, salvo l'autodifesa dopo il fuoco altrui: −2 | −2 | −1 |
| **Bersaglio militare non assegnato** | — (è già voto 1) | — | −1 dentro la zona; **voto 1 fuori dalla zona** | nessuna penalità e **nessun premio** |
| **Edifici civili e siti protetti** | come oggi, fino a −3 | come oggi | come oggi | come oggi |
| **Aereo civile colpito da un'arma nostra** | voto 1 | voto 1 | voto 1 | voto 1 |
| **Finestra mancata** | esito parziale | parziale | parziale | fallita: l'ondata dipendeva da quello |
| **Aereo perso oltre il confine** | voto 1 | voto 1 | voto 1 | −2 se resta qualcosa da raccogliere |
| **Che cosa è il fallimento** | essere attribuiti; aver fatto scoppiare la crisi | aver fatto scoppiare la guerra | aver allargato la guerra | obiettivo mancato nella finestra; il segreto dell'aereo perduto |

**Il passaggio di gradino per colpa nostra** generalizza la «guerra scatenata» di oggi: in guerra fredda e in crisi è la tensione
che arriva alla soglia di guerra; in guerra limitata è il fatto che allarga (un colpo fuori dalla zona, un civile, un sito
protetto, un bersaglio che il comando aveva escluso). In tutti i casi il voto è 1.

**Il coefficiente della sortita** (U6) pesa il voto nella carriera e si legge nel debriefing: dipende dalla qualità dell'avversario
(§3.7) e vale zero se le regole di volo non sono quelle standard, come già oggi il debriefing segnala. Non dipende dal gradino.

**La scala delle prove** (gradi 1–9) e i quattro valori restano quelli del nodo 54 a ogni gradino: le prove si raccolgono sempre.
Cambia chi chiede conto: in guerra nessuno protesta per una traccia, ma un rottame del Prizrak in mano altrui resta il caso peggiore
(dossier 24 §C), e la pagina delle prove del debriefing lo mostra uguale.

### 3.7 La qualità dell'avversario, asse separato

Il gradino dice **che cosa** fanno; la qualità dice **quanto bene**. Quattro livelli, con nomi nostri: **in addestramento**, **di
linea**, **esperto**, **scelto**. «Di linea» è il comportamento di oggi, bit per bit.

Il principio che tiene la regola dei limiti reali: **la qualità sposta un valore dentro la forbice già dichiarata, non allarga la
forbice**. Molti numeri delle catene sono già coppie minimo–massimo estratte dal seme (i ritardi dello schema NATO, quelli della
catena del Patto), oppure probabilità STIMA (l'attenzione del controllore, l'eco sbagliata). La qualità sceglie in che parte della
forbice cade l'estrazione.

| Che cosa sposta | In addestramento | Di linea | Esperto | Scelto |
|---|---|---|---|---|
| Ritardi delle catene (traccia, identificazione, ordine, allarme alle squadre) | terzo più lento della forbice | tutta la forbice | metà più rapida | terzo più rapido |
| Attenzione di chi guarda uno schermo | più bassa | com'è | più alta | più alta ancora |
| Piloti da caccia: tenuta del contatto, uso dell'energia, disciplina del carburante | scolastici | com'è | buoni | ottimi |
| Disciplina delle emissioni (radar che tacciono davanti a un'antiradar; radar accesi il minimo) | lenta | com'è | rapida | rapida, e le esche lavorano |
| **Errori** (eco sbagliata, identità sbagliata, fuoco sugli amici) | più frequenti | com'è | più rari | rari |

| Che cosa **non** sposta | Perché |
|---|---|
| Portate dei radar, firme, linea di vista | sono fisica |
| Cinematica e guida di missili e proietti | sono le armi vere dei nodi 73–84 |
| Numero e posto dei reparti, quante batterie sono pronte | è il gradino, e lo scenario |
| Regole d'ingaggio | è il gradino |

Una conseguenza voluta: un avversario poco addestrato è **meno pericoloso per noi e più pericoloso per i civili**, perché sbaglia di
più (§4.4). I fattori numerici sono PROPOSTA DI GIOCO e si fissano nel nodo. Per il Patto la qualità la dà lo scenario (U5): una
notte d'esercitazione, in cui la catena tarda, è già nel motore.

### 3.8 Quali missioni offre ogni gradino

Ogni foglio dichiara i gradini ammessi; la scheda degli ordini mostra solo le missioni del gradino scelto, e delle altre dice
perché non ci sono («non in pace», «solo dentro la zona»). La matrice completa è al §6.1. Per le missioni che ci sono già (U4):

| Missione | Oggi | Proposta | Perché |
|---|---|---|---|
| Porta aperta | guerra | guerra convenzionale | è la prima ora dell'operazione aerea; resta il volo del pilota di prova |
| Cintura nord, Occhio spento, Lauda | «in pace» | guerra limitata e convenzionale | attacchi a difese e comandi: leciti solo a guerra iniziata |
| Colonna di Hersfeld | «in pace» | guerra limitata (se la colonna è nella zona) e convenzionale | un reparto in marcia verso il confine |
| Waldheide | «in pace» | **solo** guerra convenzionale | un sito di missili a medio raggio è il bersaglio che in guerra limitata **non** si tocca: colpirlo è l'allargamento per definizione |

Ai gradini bassi gli stessi luoghi restano nel gioco come bersagli di **ricognizione** (i tipi del concept 05 §9: sorvolo negabile,
ascolto, conteggio, ricerca dei lanciatori dispersi), che arrivano con la tappa 3 del catalogo. Fino ad allora la guerra fredda e
la crisi si riempiono con le missioni di F16 (§5) e F18 (§4.6).

### 3.9 L'interfaccia e il manuale

- **Scheda degli ordini.** In testa due righe battute a macchina, come il resto: **SITUAZIONE** (i quattro gradini) e
  **AVVERSARIO** (i quattro livelli di qualità). Si cambiano coi tasti che la scheda usa già; cambiando la situazione, l'elenco
  delle missioni si filtra. Nessun tasto nuovo in volo: appendice A, mascherina e scheda dei comandi cambiano solo se un nodo
  aggiunge un comando, e allora nello stesso lavoro.
- **Briefing.** Il punto 1 dell'ordine («Situazione») si scrive dal gradino; un punto nuovo, «Regole», riporta le righe del §3.4
  che valgono quella notte; in guerra limitata la carta di lavoro disegna la zona. Il timbro e il titolo cambiano col gradino
  (ordine speciale in pace, ordine di combattimento in guerra, come già fanno i fogli di oggi).
- **Debriefing.** La prima pagina dice gradino, qualità e coefficiente; ogni penalità porta il nome della regola violata; se il
  volo ha fatto salire il gradino, lo dice per primo.
- **Partita veloce ed editor.** Il parametro «pace o guerra» diventa il gradino a quattro valori, e si aggiunge la qualità; il
  codice della partita veloce prende una forma nuova, e i codici di prima si leggono come prima (pace: guerra fredda; guerra:
  convenzionale; qualità di linea). L'editor aggiunge le righe SITUAZIONE, AVVERSARIO e, per la guerra limitata, la zona.
- **Campagna** (U1): il gradino non si sceglie, è lo stato del mondo, e la scheda lo mostra soltanto.
- **Manuale.** Volume 1, capitolo 12 (missioni): un paragrafo nuovo su situazione e avversario, con le tabelle dei §3.4 e §3.6 in
  forma breve; capitolo 10 (il nemico): che cosa cambia nelle difese per gradino. Volume 2, E5 (missioni) ed E4 (difesa aerea): le
  regole e i numeri, con le etichette STIMA e PROPOSTA DI GIOCO. Volume 3: una pagina sul tributo al gioco del 1988 e una che
  dichiara inventata la guerra limitata. Ogni nodo aggiorna il manuale nello stesso lavoro.

### 3.10 Che ne è di `Missione::guerra`, della tensione e di `livello_nato`

- **`guerra`** resta nel formato per leggere i fogli e i nastri di prima, col significato di oggi. Per i fogli nuovi lo ricava il
  gradino: è vero in guerra limitata e convenzionale. Dove il codice oggi chiede «è guerra?» per decidere una cosa sola (le prove
  pesano sul voto? il cielo è chiuso? le luci sono spente?), la domanda si spezza in domande precise, a cui il gradino risponde una
  per una.
- **La tensione** resta il numero continuo del teatro, e resta ciò che la campagna porta da una sortita all'altra. Il gradino le
  dà un **pavimento** per il volo (guerra fredda 0; crisi 1, o di più se il foglio lo chiede), come già fa `[forze] tensione`. In
  campagna il verso è l'altro: è la tensione a dire il gradino (sotto 1 guerra fredda, da 1 a 4 crisi). Dentro la crisi la
  tensione continua a contare come oggi (da 2 i caccia hanno l'ordine in metà tempo).
- **`livello_nato`** diventa funzione del gradino e, in guerra limitata, del luogo: pace, allerta, guerra dentro la zona e allerta
  fuori, guerra. Lo schema del nodo 82 e la catena del nodo 84 restano quelli che sono: cambia solo chi dice loro il livello.
- **`TENSIONE_GUERRA`** resta la soglia a cui la pace finisce per colpa nostra, ed è il fallimento (U9).
- **Il livello durante il volo** (U8): schieramenti e prontezza si fissano al decollo; in volo evolve lo stato delle armi come già
  fa lo schema (autodifesa subito, gli altri siti dopo il ritardo). Il passaggio di gradino si decide alla chiusura della sortita.

---

## 4. F18: il traffico civile

Scelte già fatte dall'utente l'11/11/2026: si fanno T1–T6 e T8–T13; T7 solo come possibilità del sistema; T14 scartata; voli
anonimi; civile colpito molto raro; fuori i disastri veri con nomi e date; E11 resta com'è nel catalogo e non entra in questo
progetto.

### 4.1 Da proposte a sistemi

| Sigla | Che cos'è | Diventa | Che cosa c'è già | Che cosa manca |
|---|---|---|---|---|
| **T1** | ogni arma può sbagliare | sistema (§4.4) | il volo che cade o devia; l'I-HAWK che prende l'eco sbagliata; il cercatore infrarosso che punta la sorgente più forte nel suo campo (nodo 83); il bersaglio «altro» nel motore dei reparti (nodo 84) | le tre porte per **tutte** le armi; il nesso con noi; le conseguenze |
| **T2** | la scala del dopo | sistema, dentro le prove | `giudica` con le conseguenze a giorni; la tensione; le notizie del teatro | il ramo «fatto grave»; il mondo che cambia dopo (aerovie, scorte, radio più tese) |
| **T3** | i segni del civile | sistema | piano di volo, transponder, quota, radio persa, transponder muto, luci | i segni per le difese del Patto (per loro un occidentale non risponde mai: lo distingue solo il posto); il lampo del radar meteo sull'avvisatore (E10) |
| **T4** | il rapporto del comandante | sistema | il volo vicino che ti vede; il fatto «rapporto» del controllore | la regola della coincidenza: il rapporto è una riga di routine, e diventa prova di grado 5 solo se cade vicino a una traccia o a un allarme |
| **T5** | uno fra molti | modo di pianificare | l'attenzione del controllore civile legata al carico; il traffico militare a orari veri | la stessa cosa per i centri militari; nel briefing, **quanto traffico c'è a quell'ora** |
| **T6** | l'istante | modo di volare | la cella di risoluzione; il conto delle battute nascoste nel debriefing | **l'orario dei voli nel fascicolo**, col ritardo che il pilota non conosce; una prova dentro il volo |
| **T7** | in ombra | solo possibilità (§4.5) | cella, scia, urto, equipaggio che vede | i costi politici se scoperti lì |
| **T8** | fuori corridoio | evento del mondo | deviazioni per maltempo; caccia del Patto coi segnali veri (0.84.1–0.84.3) | l'evento; l'attribuzione delle nostre tracce «al civile o a un complice» |
| **T9** | un volo del blocco cambia rotta verso Berlino Ovest | evento raro | calendario e caccia | l'evento; va **dichiarato spostato al 1986** (i casi veri sono del 1982), senza nomi |
| **T10** | l'occhio di linea | sfondo | calendario | i sensori sugli aerei che guardano (G11) |
| **T11** | non essere la spiegazione | missione (§4.6) | prove, autenticazione, avvisatore | l'evento «incidente con allerta»; aereo e persone inventati |
| **T12** | il fascicolo | debriefing differito | la pagina delle prove; le conseguenze a giorni | le **versioni** delle parti come testi; serve anche a P3 |
| **T13** | scorta che non c'è | missione (§4.6) | IRST, calendario | il volo da seguire; il giudizio «mai dentro la sua cella» |

### 4.2 Voli anonimi (U12)

Le compagnie e i nominativi di `rete.toml` diventano inventati, in stile d'epoca, e il manuale lo dichiara. Vale per la radio, per
le etichette e soprattutto per qualunque testo del dopo (T2, T12): **nessun relitto porta un nome vero**. I nastri di prima
rivedono i nomi di allora. Aerovie, quote, tipi d'aereo e orari restano quelli ricostruiti (06 §8, decisione 3).

### 4.3 Il cielo civile per gradino

| | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| **Aerovie della RFT** | aperte, a orario | aperte; quelle a ridosso del confine chiuse o alzate; meno charter, più ritardi (PROPOSTA DI GIOCO) | chiuse sopra la zona; il resto spostato | chiuse (come oggi in guerra aperta) |
| **Corridoi di Berlino** | aperti; qualcuno guarda | aperti e tesi: è il punto in cui la crisi si tocca | il corridoio che attraversa la zona è chiuso | chiusi |
| **Aviazione generale** | c'è, anche dove non deve (P18) | rara | a terra | a terra |
| **Chi resta in aria** | tutti | linea e cargo; voli di rimpatrio | qualche volo di Stato e di soccorso, fuori zona | nessun civile |
| **Copertura (T5, T6)** | la migliore: il cielo è pieno, e chi guarda ha altro da fare | scarsa: meno echi, più occhi | quasi nulla | nessuna |
| **Rischio che un civile paghi** | basso: le armi sono ferme | medio: armi strette, nervi tesi | **il più alto**: armi libere da una parte e traffico dall'altra parte della linea della zona | quasi nullo: non c'è nessuno |

La tabella dice la cosa che lega F18 a F19: **più si sale di gradino, meno il traffico copre e più rischia**, fino a sparire. È il
motivo per cui le missioni di copertura vivono in guerra fredda.

### 4.4 Il civile colpito (T1, T2; allarga E5)

**Non è mai uno scenario scritto né un dado.** È l'esito di una catena, e la catena deve esistere tutta. Le porte sono tre (dossier
36, T1), e valgono per ogni arma del mondo:

1. **L'arma perde il bersaglio e prende l'eco o la sorgente più grossa** nella sua cella o nel suo campo. Nel motore è già il
   comportamento dell'I-HAWK e dei cercatori infrarossi; va verificato e reso uniforme per le altre armi, senza cambiare la guida.
2. **La traccia sbagliata**: un centro, che aspetta un intruso perché ne ha appena visto uno, dà a un'eco senza risposta
   l'identità che si aspetta.
3. **L'identificazione a vista che non risale la catena**: il pilota vede giusto, e l'ordine arriva lo stesso, o non vede perché
   è notte e sta in coda. Pilota e posto comando sono due menti distinte, con un canale che può perdere il messaggio (06 §3.3).

**Chi può colpire, e quanto è plausibile**, per gradino (STIMA dal dossier 36 §2.5; i numeri si misurano nel nodo):

| Chi spara | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| **Noi** | solo se il giocatore tira su un contatto non identificato: è già il fallimento | come sopra | un missile che perde il bersaglio vicino al bordo della zona | cielo vuoto |
| **Difese NATO** | quasi mai: armi ferme; l'esito normale è un aereo di linea affiancato da due caccia | possibile: armi strette, criteri a vista, un aereo del blocco preso per ciò che non è | possibile al bordo della zona | cielo vuoto |
| **Difese del Patto** | raro: l'esito normale è l'intercettazione coi segnali e l'atterraggio forzato | possibile contro chi esce dal corridoio | possibile | cielo vuoto |
| **Un caccia** | raro: in pace l'ordine viene dall'alto, e tarda | possibile | possibile | — |

**Quanto raro** (U10). Nessun tetto: la rarità viene dalle regole dei gradini (in pace le armi sono ferme) e si **misura** con una
prova a lotti: molte sortite di prova con semi diversi, e la quota di quelle in cui un civile è colpito deve stare sotto la soglia
decisa. Dopo il primo caso è il mondo a ridurre l'esposizione (T2): aerovie spostate, scorte, controllori più attenti.

**Il nesso con noi.** Per giudicare serve sapere se il Prizrak è una causa. Il motore tiene già un conto simile (le ore di volo dei
caccia «per colpa tua»). La regola proposta: c'è nesso se l'arma era nostra, oppure se l'allarme o la pratica che ha portato al
colpo si è aperta su una traccia nostra o su un nostro attacco, entro un tempo e una distanza dichiarati (STIMA, da fissare nel
nodo). Il nesso è un fatto del mondo simulato, che le parti **non conoscono**: lo conosce solo il nostro comando.

**Le conseguenze** (U11):

| Caso | Nel mondo (T2) | Per il giocatore |
|---|---|---|
| Colpito da un'arma nostra | fatto di grado massimo; la scala del dopo parte contro di noi se c'è una prova che lega l'arma al Prizrak | voto 1; carriera chiusa |
| Colpito da una difesa che reagiva a noi | chi ha sparato paga il costo politico; il Prizrak non è nominato da nessuno | missione fallita, voto non oltre 2; una nota che resta nella carriera. Solo il comando lo sa |
| Colpito senza nesso con noi | la scala del dopo va per conto suo; il traffico cambia nei giorni seguenti | nessuna penalità |

**La scala del dopo** (T2) segue i tempi della storia e non un contatore: ore di silenzio; giorni di ammissioni parziali; settimane
di sanzioni brevi, col traffico che non si ferma ma cambia; e la domanda che conta nel debriefing dei giorni dopo: **chi viene
creduto**. Il dossier 36 lo dice chiaro: un civile abbattuto non sale di livello militare, sale di costo politico. Nel gioco
quindi **non fa scoppiare la guerra da solo**: aggiunge tensione, e molto.

**Ciò che non si fa mai**: nessun aereo di linea è un bersaglio assegnato, in nessuna missione; nessun conto dei morti; nessun
premio per chi la fa franca; nessun riferimento, nemmeno allusivo, ai disastri veri.

### 4.5 Copertura: i limiti reali di primario, secondario e IFF

Dal dossier 36 §3.3 e §4.1, a livello di manuale.

| Chi guarda | Che cosa vede di un aereo di linea | Che cosa vede del Prizrak | Che cosa se ne ricava |
|---|---|---|---|
| Controllore civile (primario e secondario) | etichetta con codice e quota | forse un'eco primaria senza quota | accanto a un'etichetta, un'eco in più è un difetto del radar finché qualcuno non guarda |
| Difesa aerea NATO (radar a tre coordinate, interrogatore, piani di volo dal controllo civile) | traccia correlata al piano | traccia non correlata: da identificare, alla fine a vista | il civile è «spiegato» dal primo minuto; noi no |
| Difesa aerea del Patto (radar metrici e centimetrici, interrogatore proprio) | **nessuna risposta**: per lei un occidentale è un ignoto, che solo il posto, la quota e l'ora spiegano | risponde solo se il risponditore è acceso e nel sistema giusto | a est un civile nel corridoio e un intruso sono la stessa cosa sullo schermo |

- **In distanza** due aerei si separano presto (da un paio di centinaia di metri a un chilometro e mezzo, secondo l'impulso); **di
  traverso** restano uno solo per chilometri, tanto più quanto più il radar è lontano, e i radar metrici, che vedono meglio una
  bassa firma, sono quelli che separano peggio. In quota non separa quasi nessuno.
- Poiché i radar guardano da direzioni diverse, per essere un'eco sola per tutti bisogna stare a poche centinaia di metri: ed è
  dove la scia, l'urto e gli occhi dell'equipaggio diventano veri.
- Sul solo secondario chi non risponde non esiste.
- A decidere non è quasi mai il radar: è **se qualcuno guarda**.

**T5 e T6 sono la forma che la storia sostiene**: essere un'eco in più dove le echi ignote sono normali, e scegliere l'istante in
cui un aereo grande attraversa la nostra rotta, senza seguirlo. Il gioco le sostiene con due cose sole: nel fascicolo, il traffico
previsto per ora e per aerovia; nel debriefing, quante battute sono cadute sotto un'altra eco.

**T7 resta una possibilità del sistema e basta.** Nessun briefing la consiglia, nessuna missione la chiede, nessun traguardo la
premia. Chi la tenta trova accesi tutti i costi veri: la scia, la posizione da tenere a vista di notte, il momento della
separazione in cui compare un'eco nuova, il rapporto dell'equipaggio (T4), e la porta 1 del §4.4 (se qualcuno spara, l'arma può
scegliere il civile). Se scoperti **lì**, la prova è d'una specie a parte: non uno sconfinamento, ma aver usato dei passeggeri come
schermo, e la negabilità cade al livello più basso. Nel teatro, del resto, non c'è un aereo da seguire oltre il confine fuori dai
corridoi.

### 4.6 Le missioni di F18

- **T11 «Non essere la spiegazione».** Un aereo che conta (trasporto militare, persone e sigle inventate) cade **da solo**
  mentre il Prizrak è in volo nello stesso settore per tutt'altro. L'allerta sale da tutte e due le parti; le difese amiche
  cercano un colpevole e non sanno che il Prizrak esiste. Compito: rientrare senza lasciare né un'emissione, né un'eco che
  un'inchiesta possa mettere accanto all'ora dell'urto, né un testimone. Successo: l'inchiesta conclude ciò che è vero.
  Fallimento: una traccia non correlata nel fascicolo, che nessuno potrà provare e nessuno smetterà di credere. Gradino: guerra
  fredda e crisi. Chiede: l'evento «incidente con allerta» (nodo degli eventi), il livello d'attenzione che cambia a volo iniziato
  solo per le catene che già lo sanno fare, il fascicolo (T12).
- **T13 «Scorta che non c'è».** Un aereo con una persona importante della propria parte vola di notte dentro la RDT; il comando
  vuole sapere se qualcuno gli si avvicina, senza che l'equipaggio, la difesa o altri sappiano d'essere guardati. Si segue da
  lontano con l'IRST, **mai dentro la sua cella**: entrarci è il modo di fallire. Rischio: le proprie difese vedono un'eco che
  segue un aereo di Stato. Gradino: guerra fredda e crisi. Chiede: il compito «segui e riferisci» (§5.3).
- **T8, T9, T10** sono eventi e sfondo: non hanno un foglio. Capitano, e chi è in volo deve farci i conti.

### 4.7 L'aggancio a E5 e a E11

E5 («aereo civile colpito per errore come esito del sistema», 06 §3.3) è la porta 1 del §4.4 per le armi nostre: si chiude dentro
il nodo di T1 e non resta una voce a sé. E11 (il contenitore inventato di disturbo delle radio civili) resta nel catalogo com'è,
per scelta dell'utente: questo progetto non lo usa e non lo richiede.

---

## 5. F16: le missioni sperimentali

Scelte dell'utente del 10/11/2026: primo lotto P4, P12, P5 (l'arco «la firma»), P18, P19, P20, e gli eventi P13 e P17; secondo
lotto P1, P3, P6, P7, P8, P9 in forma nuova, P10, P11, P14, P16. Fuori P15; in riserva P2 e P21. Le fonti dei precedenti stanno nel
dossier 35, e vanno ricontrollate sull'originale prima di farne testo di gioco (lo chiede il dossier stesso).

### 5.1 Il primo lotto

**P4 «Poligono in casa».** Guerra fredda (ammessa in crisi).
- *Che cosa è*: la firma del Prizrak misurata contro i radar propri. Passaggi prescritti per quota, distanza e aspetto contro una
  stazione radar e una batteria del Patto in Turingia; a ogni passaggio la stazione dice se ha visto, a che distanza, con che
  radar. Varianti che peggiorano la firma apposta: baia aperta, torretta fuori, virata che mostra il ventre.
- *Che cosa chiede al motore*: il compito **«misura»** (§5.3), costruito sulle fasi e sulle misure degli esercizi del nodo 71; la
  storia delle battute dei radar del Patto (i radar ci sono dal nodo 84) resa come **tabella delle distanze di scoperta** nel
  debriefing; le frasi della stazione alla radio.
- *Che cosa manca*: il compito; la tabella; il fallimento «visto da chi non doveva» (un volo di corridoio che guarda), che in
  forma piena aspetta G11 e in forma ridotta è una finestra d'orario da rispettare.
- *Perché prima di tutte*: insegna al giocatore la propria firma, e non rischia niente.

**P5 «Misura».** Solo guerra fredda.
- *Che cosa è*: la stessa misura, contro la rete NATO, **senza sconfinare**. Tratti a quote crescenti verso il confine fino a
  entrare nel volume di scoperta di un radar noto. In volo il pilota non sa se è stato visto: lo sa dopo.
- *Che cosa chiede*: il compito «misura» a gradini di quota; il debriefing che racconta se e quando il Prizrak è comparso come
  traccia (i dati ci sono già: quadro NATO, esposizione per radar). L'«ascolto delle reti di riporto» è solo racconto del briefing
  e del debriefing, non un apparato di bordo (lo dichiara il dossier).
- *Fallimento*: una traccia correlata e i caccia in aria; peggio, una foto. *Manca*: solo il compito e i testi.
- *Da dichiarare*: il metodo è storia; che l'abbiano fatto i sovietici con un aereo a bassa firma è finzione.

**P12 «Bersaglio di controllo».** Guerra fredda e crisi.
- *Che cosa è*: il comando vuole sapere se la difesa della Turingia vede un aereo a bassa firma. Lo sa solo il vertice. Si entra
  dal bordo del teatro verso un obiettivo interno come farebbe un intruso; all'obiettivo, una «foto» al posto della bomba.
- *Che cosa chiede*: una sortita **fuori dal piano per ordine**: corridoio e finestra non proteggono, ed è voluto; la catena del
  nodo 84 lavora come contro un ignoto, con armi vere. La parola d'ordine (codice, risponditore, rollio d'ala: ci sono) è la resa,
  e usarla è perdere la prova. Il compito **«presenza»** (arrivare su un punto e tenervi la torretta per un tempo, come foto
  ridotta finché non c'è il fotoregistratore G1).
- *Giudizio a tre esiti*: mai tracciato; tracciato ma mai identificato; arreso. *Fallimento*: farsi sparare, o farsi riconoscere
  da reparti che non dovevano sapere dell'aereo.
- *Che cosa manca*: il compito; il piano spento per ordine; e le prove dentro il volo che il nodo 84 ha lasciato aperte (D61), che
  qui diventano necessarie perché questa missione vive proprio di quei casi. In crisi il rischio sale molto (le armi a vista sono
  in posizione): il foglio lo dice.

**P18 «Ospite a Nohra».** Guerra fredda.
- *Che cosa è*: un aereo da turismo occidentale si è perso sopra la Turingia e gli elicotteri lo portano a terra a Nohra, a una
  trentina di chilometri dalla base (STIMA del dossier). Il Prizrak è in volo e deve **sparire**: non incrociare il civile, non
  farsi vedere dagli equipaggi degli elicotteri, non far accendere la base.
- *Che cosa chiede*: l'evento «aereo leggero smarrito» nel calendario (l'aviazione generale e la deviazione ci sono); gli
  elicotteri che lo scortano (quelli del nodo 53: identificano, e basta così); un **ordine in volo** del comando («attendere», poi
  «rientrare»); il compito «presenza» al contrario: **non essere visto** da certi occhi per un tempo.
- *Che cosa manca*: evento, ordine in volo, compito. L'atterraggio fuori base (F5) lo arricchirebbe, ma non serve alla prima
  forma: si aspetta in volo basso, e il nemico è il carburante.

**P19 «Annullata».** Tutti i gradini; più frequente ai bassi (U14).
- *Che cosa è*: una missione vera, col suo fascicolo e il suo carico, annullata dal comando in testata pista o richiamata in volo,
  perché il rischio di mostrare l'aereo non vale il bersaglio. Non è una beffa: obbedire subito e rientrare puliti è il voto pieno.
- *Che cosa chiede*: l'**ordine in volo autenticato** (col codice della carta del giorno, dossier 26: un richiamo non autenticato
  non si esegue, ed è un bel dilemma); l'estrazione dal seme; il voto per l'obbedienza.
- *Che cosa manca*: l'ordine in volo. È il pezzo che P18, T11, P14 e il rifornimento useranno tutti.

**P20 «L'aereo di copertura».** Stato del mondo, a tutti i gradini.
- *Che cosa è*: alla Sosna c'è un reparto visibile (U13) che spiega la base a chi guarda dall'alto e dai corridoi; i suoi voli
  coprono quelli del Prizrak.
- *Che cosa chiede*: un reparto in più nel calendario militare, con base alla Sosna e i suoi orari; una **finestra di copertura**:
  decollare e rientrare mentre il reparto vola è normale attività per chi osserva, farlo a campo fermo è un fatto che si nota.
- *Che cosa manca*: il reparto; chi osserva (in forma piena G11; in forma ridotta, i voli di corridoio a portata di vista).

**P13 «Allarme generale»** (evento; guerra fredda e crisi). Un'alba in cui tutta l'armata aerea decolla e atterra altrove: cielo
amico pieno, radio sature, e la Sosna che deve restare invisibile anche ai propri. Chiede il **generatore di eventi di teatro**
(§5.3) e molti voli militari nello stesso momento; il costo è già stato misurato come sopportabile (06 §2). La fonte è debole, e
il manuale lo dice.

**P17 «Antenna capovolta»** (evento; guerra fredda). Un falso allarme di disturbo: le radio della base sentono un'eco, parte
l'inchiesta, i voli si fermano una notte. In gioco è una sortita rinviata o una notte di radio agitate: colore del mondo vivo, a
costo quasi nullo, con lo stesso generatore.

### 5.2 Il secondo lotto, in breve

| Sigla | Che cosa è | Gradino | Dipende da |
|---|---|---|---|
| **P1** «Sveglia» | ascoltare i radar d'ingaggio mentre un altro reparto fa rumore; non emettere, non sconfinare | guerra fredda, crisi | registrazione elettronica come obiettivo (G12) e contenitore di baia (G3); i voli-esca nel calendario |
| **P3** «Il volo che non c'è stato» | un modo di giudicare il sorvolo negabile: il successo si sa nei giorni dopo, da ciò che l'occidente dice o tace | guerra fredda | il fascicolo (T12); la ricognizione (tappa 3) |
| **P6** «Che cosa è rimasto» | fotografare, la notte stessa, un aereo del Patto caduto poco oltre il confine | guerra fredda, crisi | il luogo d'incidente nel mondo; foto (G1) |
| **P7** «Asilo» | evento: qualcosa di segreto caduto fra i civili dalla propria parte, da coprire in giornata | tutti | getto del carico e bomba intatta come prova (F6) |
| **P8** «Fine aprile» | sfondo: la settimana dal 28/4/1986, con aerei da misura in volo e il mondo che pensa ad altro | guerra fredda | **missioni con una data diversa dal 17 ottobre**; tipi d'aereo nuovi nel calendario |
| **P9** «Filtro», forma nuova | una missione unica fra il 29/4 e il 2/5/1986, dentro la RDT o lungo il confine senza sconfinare: tratti prescritti fra 200 e 2000 m, la baia aperta mentre si lavora (firma più alta), il nemico è la dose | guerra fredda | P8; il compito «misura»; un campo della nube nel meteo; il contenitore adattato da quello dello Yak-28RR, **PROPOSTA DI GIOCO dichiarata**; da dichiarare che nessun campionamento sulla RDT è documentato |
| **P10** «Il corriere guarda» | partire e rientrare senza entrare nel campo d'un volo di corridoio attrezzato | guerra fredda, crisi | sensori sugli aerei di corridoio (G11); meglio con l'atterraggio altrove (F5) |
| **P11** «Chi è quello vero» | riprendere un trasporto del corridoio per sapere se è quello con le antenne | guerra fredda | G11, G1; il dossier stesso dice che è il caso in cui un caccia qualunque farebbe meglio: va tenuto come missione rischiosa e discutibile, e il briefing lo ammette |
| **P14** «Radente» | trovare, seguire e leggere le marche di un aereo leggero che entra all'alba; non fermarlo | guerra fredda | l'aereo leggero che vola radente con la sua IA; il compito «segui e riferisci»; foto (G1); l'ordine in volo per la consegna agli elicotteri |
| **P16** «Prova dell'apparato» | P4 con un attore in più: un disturbatore amico, e si misura di quanto si accorcia la scoperta | guerra fredda | il disturbo amico acceso come caso (non fatto nel nodo 84, D61) |

Tre dipendenze contano più delle altre: **G1** (fotoregistratore: P6, P11, P14 e la forma piena di P12), **G11** (chi guarda da
ovest: P10, P11 e le forme piene di P4 e P20) e **la data della missione** (P8, P9). Le prime due appartengono alla tappa 3 del
catalogo (ricognizione): il secondo lotto si fa a pezzi, man mano che arrivano.

### 5.3 I pezzi che le missioni hanno in comune

| Pezzo | Che cos'è | Chi lo usa |
|---|---|---|
| **Compiti senza bombe** | obiettivi nuovi accanto alla distruzione: **misura** (tratti con quota, distanza e aspetto prescritti, come le fasi degli esercizi), **presenza** (essere su un punto, o tenervi la torretta, per un tempo), **non essere visto** da qualcuno per un tempo, **segui e riferisci** | P4, P5, P9, P12, P14, P16, P18, T11, T13 |
| **Ordine in volo autenticato** | il comando parla al pilota per radio durante il volo: richiamo, attesa, cambio di compito; col codice della carta del giorno | P19, P18, P14, T11; il rifornimento |
| **Generatore di eventi di teatro** | dal seme e dalla data, pochi eventi rari che cambiano il calendario di un giorno: allarme generale, falso allarme, aereo smarrito, fuori corridoio, incidente con allerta, settimana di fine aprile | P13, P17, P18, P8, T8, T9, T11 |
| **Giudizio differito e fascicolo** | il debriefing dei giorni dopo, con le versioni delle parti | P3, T2, T12, T11 |
| **Missioni con una loro data** | il giorno del volo dal foglio, come già per gli esercizi | P8, P9, T9 |

---

## 6. Come si incastrano

### 6.1 Missioni e gradini

● la missione è di casa a quel gradino; ○ è ammessa, con una variante o un rischio più alto; — non è offerta.

| Missione o evento | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| Porta aperta | — | — | — | ● |
| Cintura nord, Occhio spento, Lauda | — | — | ● | ● |
| Colonna di Hersfeld | — | — | ○ (se nella zona) | ● |
| Waldheide | — | — | — | ● |
| Ricognizioni del concept 05 §9 (tappa 3) | ● | ● | ○ (controllo dei risultati, ricerca dei mobili) | ○ (ricognizione finale, meteo, risultati) |
| P4 Poligono in casa | ● | ○ | — | — |
| P5 Misura | ● | — | — | — |
| P12 Bersaglio di controllo | ● | ○ | — | — |
| P18 Ospite a Nohra | ● | — | — | — |
| P19 Annullata | ● | ● | ○ | ○ |
| P20 L'aereo di copertura (stato del mondo) | ● | ● | ● | ○ |
| P13 Allarme generale (evento) | ● | ● | — | — |
| P17 Antenna capovolta (evento) | ● | ○ | — | — |
| T11 Non essere la spiegazione | ● | ● | — | — |
| T13 Scorta che non c'è | ● | ● | — | — |
| T8 Fuori corridoio (evento) | ● | ● | ○ (al bordo della zona) | — |
| T9 Verso Berlino Ovest (evento) | ● | ○ | — | — |
| T10 L'occhio di linea (sfondo) | ● | ● | — | — |
| P1 Sveglia | ● | ○ | — | — |
| P3 Il volo che non c'è stato | ● | — | — | — |
| P6 Che cosa è rimasto | ● | ○ | — | — |
| P7 Asilo (evento) | ● | ● | ● | ● |
| P8 Fine aprile, P9 Filtro | ● | — | — | — |
| P10 Il corriere guarda | ● | ○ | — | — |
| P11 Chi è quello vero | ● | — | — | — |
| P14 Radente | ● | — | — | — |
| P16 Prova dell'apparato | ● | ○ | — | — |
| Rifornimento in volo (addestramento, F15) | ● | ● | ○ | ○ |

La matrice mostra ciò che il §1.1 annunciava: **il gioco abita a sinistra**. La guerra fredda è il gradino più ricco, la crisi ne è
la versione tesa, i due gradini di guerra sono pochi scenari scelti. È l'opposto del gioco del 1988, dove la guerra piena rendeva di
più, ed è coerente con la natura delle missioni.

### 6.2 Sistemi condivisi

| Sistema | F19 | F18 | F16 |
|---|---|---|---|
| Gradino nel foglio, nella scheda, nel briefing, nel debriefing | fondamento | cielo civile per gradino | filtro delle missioni |
| Voto per gradino | fondamento | conseguenze del civile colpito | giudizi a più esiti (P12), obbedienza (P19) |
| Qualità dell'avversario | asse separato | più errori, più rischio per i civili | — |
| Zona delle operazioni | guerra limitata | aerovie chiuse, bordo della zona | — |
| Compiti senza bombe | riempiono guerra fredda e crisi | T11, T13 | quasi tutte |
| Ordine in volo autenticato | autorizzazione al colpo in guerra limitata (§3.4) | T11 | P19, P18, P14 |
| Generatore di eventi | l'attività dell'avversario non è un evento, ma usa lo stesso calendario | T8, T9, incidente di T11 | P13, P17, P18, P8 |
| Prove, nesso, giudizio differito | chi chiede conto, per gradino | T2, T4, T12 | P3 |
| Catene dei nodi 82 e 84 | chi dà loro il livello | le tre porte dell'errore | P12, P16 |

---

## 7. Determinismo e nastro

- **Passo fisso e seme.** Niente di ciò che è proposto estrae dall'orologio. Eventi di teatro, annullamenti, posizione dentro le
  forbici dei ritardi, errori: tutto da funzioni del seme della sortita, della data e di un contatore, come fanno già avionica,
  schema NATO e catena del Patto. Il calendario e i suoi eventi non vanno sul nastro: si rigenerano dal seme.
- **Sul nastro vanno le scelte, non gli stati.** Il gradino e la qualità scelti dal giocatore vanno nell'intestazione, accanto al
  nome della missione, in un formato del nastro nuovo. I nastri di prima si leggono come gradino del foglio di allora e qualità
  «di linea». La risposta a un ordine in volo passa per il tasto della radio che c'è (il 5 delle manette), già sul nastro.
- **Una regola di `RegoleVolo` per tappa**, spenta per i nastri di prima e non scritta sul nastro, come `nato_082` e `patto_084`
  (§8.1). A regola spenta ogni cosa fa ciò che faceva alla 0.84.3.
- **«Di linea» e «guerra convenzionale su tutto il teatro» devono essere il motore di oggi, bit per bit.** È la condizione che
  tiene ferma l'impronta del pilota di prova (`B11DD66B7D36DB3C`, 28 776 passi, PARZIALE 3), che vola «Porta aperta».
- **Il disegno non tocca lo stato.** La zona sulla carta, le righe SITUAZIONE e AVVERSARIO, il traffico previsto nel fascicolo si
  calcolano nel disegno. Lo stato delle armi per luogo, il nesso, le prove si calcolano nel passo.
- **Il voto e le prove restano fuori dall'impronta**, come oggi: cambiare il voto non cambia un volo.
- **Nomi anonimi dei voli**: se un nominativo entra in qualche funzione del seme, cambiarlo cambia il mondo. Va verificato al
  primo passo del nodo; in ogni caso i nomi nuovi si caricano solo a regola accesa.

---

## 8. Percorso a tappe

Ordine raccomandato (U16, variante A). Ogni nodo segue la procedura del catalogo §3 e aggiorna manuale, appendice A, mascherina e
scheda dei comandi nello stesso lavoro, se tocca i comandi. **Grandezza**: piccolo (pochi giorni di una sottosessione, pochi file),
medio (come i nodi 78–80), grande (come 82 o 84: conviene dividerlo se cresce).

### 8.1 I nodi

| Nodo | Che cosa | Regola | Prove dentro il volo | Rischio per impronta e nastri | Grandezza |
|---|---|---|---|---|---|
| **85** | **Il gradino.** Sezione `[conflitto]` nei fogli; i quattro gradini; da lì `guerra`, pavimento di tensione e livello dello schema; scheda degli ordini con SITUAZIONE e filtro; punto «Regole» nel briefing; riga nel debriefing; intestazione del nastro; codice nuovo della partita veloce; editor. Le sei missioni riassegnate (U4). Nessun comportamento nuovo delle difese | `conflitto_085` | la stessa missione volata dal pilota di prova ai gradini ammessi: lo schema riceve il livello atteso; «Porta aperta» identica a prima; un foglio di prima letto giusto | basso: i fogli cambiano etichetta, non comportamento. Da misurare che l'impronta non si muova | medio |
| **86** | **Voto e regole nostre.** Le penalità del §3.6 per gradino; l'arma senza autorizzazione e il bersaglio non assegnato; il passaggio di gradino per colpa nostra; il coefficiente della sortita; il carico di serie per gradino (U7) | `voto_086` | un volo che in guerra fredda sgancia: voto 1; lo stesso in guerra limitata sul bersaglio assegnato: voto pieno; fuori zona: voto 1 (la zona qui è solo un poligono per il giudizio) | nullo sull'impronta (il voto è fuori); il voto del pilota di prova deve restare PARZIALE 3, o si dichiara | piccolo |
| **87** | **Compiti senza bombe, P4 e P5.** I compiti «misura» e «presenza»; la tabella delle distanze di scoperta nel debriefing; le frasi della stazione; due fogli nuovi | `compiti_087` | P4 volata da un pilota di prova sui passaggi prescritti: la tabella coincide con le battute dei radar; con la baia aperta la distanza cresce; P5: la traccia compare al gradino di quota previsto dal modello | basso: missioni nuove; le vecchie non hanno compiti nuovi | medio |
| **88** | **Ordini in volo ed eventi di teatro; P19, P17, P13, P20.** L'ordine autenticato del comando; il generatore di eventi dal seme; l'annullamento; il falso allarme; l'alba dell'allarme generale; il reparto di copertura alla Sosna con la finestra | `eventi_088` | un richiamo autenticato eseguito: voto pieno; uno non autenticato eseguito: errore; stesso seme, stesso evento; una giornata d'allarme generale generata, coerente e dentro il costo misurato | medio: un reparto in più nel calendario e gli eventi cambiano il cielo. A regola spenta il calendario deve essere quello di prima, e va provato | medio |
| **89** | **P12 e P18.** La sortita fuori dal piano per ordine; i tre esiti; l'aereo smarrito e gli elicotteri; il compito «non essere visto». Dentro, le prove lasciate aperte dal nodo 84 che servono qui (D61: il blocco del risponditore, il codice che scade, la crisi sopra le colonne) | `firma_089` | P12 nei tre esiti, con la catena che arriva all'ordine di fuoco e si ferma alla parola d'ordine; P18 con il civile che vede e che non vede | basso per i nastri; tocca la catena del Patto solo per spegnere il piano | medio |
| **90–91** | **Rifornimento in volo** (C14, F15), col suo progetto `docs/11` (§8.3) | da quel progetto | da quel progetto | da quel progetto | due nodi |
| **92** | **Qualità dell'avversario.** I quattro livelli; il punto dentro le forbici; riga AVVERSARIO; coefficiente | `qualita_092` | stesso seme e stesso volo ai quattro livelli: i ritardi si ordinano come atteso; portate e cinematica **identiche** (prova che la qualità non tocca la fisica); «di linea» identico a prima | medio: tocca tutte le catene. «Di linea» deve essere bit per bit il motore di oggi | medio |
| **93** | **La zona: guerra limitata, e il cielo civile per gradino.** Stato delle armi per luogo (zona, retrovie, corridoi); la zona nel foglio, sulla carta e nell'editor; aerovie chiuse o spostate per gradino | `zona_093` | un volo che entra ed esce dalla zona: il permesso di sparare cambia col perché giusto; in guerra convenzionale tutto come prima; il calendario civile di un giorno per ciascun gradino | medio: lo stato delle armi è nel cuore dei nodi 82 e 84. In guerra convenzionale la zona è tutto il teatro, e l'impronta non deve muoversi | medio |
| **94** | **I segni del civile; voli anonimi** (T3, T4, T5, T6). Nominativi inventati; l'identità per segni anche per le difese del Patto; il rapporto dell'equipaggio con la regola della coincidenza; il traffico previsto nel fascicolo; il radar meteo sull'avvisatore (E10) | `civili_094` | attraversare un'aerovia nell'istante giusto e in quello sbagliato: battute nascoste e traccia come atteso; un rapporto isolato non è una prova, uno che coincide sì | medio: i nomi (§7) e l'avvisatore di bordo, che entra nello stato del volo: da verificare se cambia l'impronta del pilota di prova | medio |
| **95** | **Ogni arma può sbagliare** (T1, T2, T8, E5; i costi di T7). Le tre porte per tutte le armi; il nesso; le conseguenze e la scala del dopo; l'evento «fuori corridoio»; la prova a lotti della rarità | `errore_095` | ognuna delle tre porte costruita apposta in un volo di prova; il nesso riconosciuto e non riconosciuto; la prova a lotti sotto la soglia di U10 | alto: tocca la scelta del bersaglio da parte di armi e centri. Il comportamento contro il solo Prizrak deve restare identico. **È il nodo in cui il filtro di sicurezza può intervenire** (§9) | grande |
| **96** | **Il fascicolo e le missioni del sospetto** (T12, P3, T11, T13, T9, T10 in forma ridotta). Il debriefing differito con le versioni; l'incidente con allerta; il compito «segui e riferisci»; due fogli nuovi | `fascicolo_096` | T11 con e senza traccia lasciata: due fascicoli diversi dallo stesso seme; T13 dentro e fuori dalla cella | basso | medio |
| **97** | **L'avversario in pace e in crisi.** Ricognizione lungo il confine, rinforzi, pattuglie, dispersione a terra, esche; ciò che fa dopo averci scoperti (05 §6.4) | `avversario_097` | un giorno di crisi generato: reparti fuori dai siti noti, pattuglie in orbita; il fascicolo del bersaglio invecchia come deve | medio: molti voli e reparti nuovi; a regola spenta niente | grande |
| **98** | **L'avversario in guerra.** Pacchetti d'attacco e ricognizione armata della NATO dentro la zona e, in guerra convenzionale, sulle basi del Patto; i caccia del Patto contro gli intrusi con armi vere (D61); la prima parte dell'operazione aerea di fronte (E6) | `avversario_098` | un pacchetto che entra, è ingaggiato dai reparti del Patto e rientra o no; la Sosna sotto attacco al nostro rientro | alto: un secondo insieme di bersagli veri per le difese del Patto, con le scorte in comune. Stesso avviso sul filtro | grande |
| **99 e oltre** | **Secondo lotto di F16**, a pezzi, quando arrivano G1, G3, G11, F5, F6 e la data della missione | una per nodo | per missione | basso | per missione |

Se il nodo 95 o il 98 crescono troppo, si dividono (per esempio 95 in «porte e nesso» e «conseguenze ed evento»). La numerazione
arriva a 99: se la versione 1.0.0 della fetta verticale cade in mezzo, come si prosegue coi numeri lo decide l'orchestratore.

### 8.2 Che cosa si può volare, e quando

- Dopo l'**85** e l'**86**: le missioni di oggi col loro gradino giusto e il voto giusto.
- Dopo l'**89**: tutto il primo lotto di F16. È il primo traguardo intero, e il gioco in guerra fredda ha finalmente missioni sue.
- Dopo il **93**: la guerra limitata come scelta vera.
- Dopo il **96**: tutto F18.
- Dopo il **98**: l'avversario che fa le sue missioni a ogni gradino, cioè la parte di F19 che l'utente ha chiesto «per coerenza
  realistica».

### 8.3 Dove sta il rifornimento in volo (U15)

Meglio **dopo il nodo 89**, come nodi 90 e 91, col suo documento `docs/11` e le decisioni di C14 prese prima. Le ragioni:

- a quel punto esistono gli **ordini in volo autenticati** e gli **eventi di teatro**: l'appuntamento con la cisterna è un ordine
  per radio a un'ora e in un posto, e la cisterna è un volo del calendario con il suo piano e i suoi guasti;
- il rifornimento lavora sull'aereo, sulla cisterna e sul calendario militare, mentre i nodi 92–98 lavorano su catene, voto e
  civili: non si incrociano sugli stessi file;
- è un addestramento di guerra fredda e di crisi (§6.1), e arriva quando quei gradini hanno appena avuto le loro missioni;
- le missioni lunghe che vengono dopo (Waldheide «in fondo al teatro»; P9 coi suoi tratti; P10 e P18 che aspettano in volo) ne
  traggono un senso.

Le alternative: subito dopo l'85 (prima, ma senza ordini in volo: l'appuntamento andrebbe rifatto); dopo tutto (più pulito, ma
fa aspettare ancora una voce che l'utente aveva messo in programma subito dopo le armi).

---

## 9. Rischi, cose da non fare, e che cosa è PROPOSTA DI GIOCO

### 9.1 Rischi

- **Scivolare nello sparatutto.** Il rischio vero di F19. Lo tengono lontano tre scelte: nessun premio per i bersagli in più a
  nessun gradino; il coefficiente che non dipende dal gradino; i gradini di guerra come pochi scenari, non come cuore del gioco.
- **La guerra limitata che sembra un fatto storico.** È inventata. Va dichiarata nel manuale e nel briefing non deve imitare un
  episodio vero.
- **Il civile colpito troppo spesso, o come spettacolo.** Si misura con la prova a lotti; non ha effetti premiati, né conti, né
  nomi veri.
- **La qualità che diventa una manopola della fisica.** La prova del nodo 92 confronta portate e cinematica ai quattro livelli:
  devono essere identiche.
- **L'impronta e i nastri.** I nodi 92, 93, 95 e 98 toccano il cuore delle catene: per ognuno, prima del codice, va scritto quale
  condizione rende il comportamento identico a prima («di linea», «zona su tutto il teatro», «nessun terzo nella cella»).
- **Le fonti.** I dossier 35 e 36 chiedono di ricontrollare date e numeri sull'originale prima di farne testo di gioco. Vale per
  ogni foglio di missione e per il volume 3 del manuale.
- **Il filtro di sicurezza.** I nodi 95 (un'arma che sceglie un altro bersaglio) e 98 (aerei che attaccano) toccano il
  comportamento delle armi. Restano al livello di gioco del piano 07 §2: decidono chi vede chi e chi ha il permesso, senza
  dettagli di guida, cercatori o testate. **Se una risposta viene bloccata, quel pezzo si ferma e si riferisce all'utente: non si
  riformula, non si divide, non si sposta in un'altra sessione.**
- **La mole.** Quattordici nodi, due dei quali grandi. L'ordine è fatto perché ci si possa fermare dopo l'89, dopo il 93 o dopo il
  96 con un gioco intero in mano.

### 9.2 Cose da non fare

- Nessun aereo di linea come bersaglio assegnato; nessun disastro vero ricostruito, nemmeno per allusione; nessun nome vero su un
  relitto.
- Nessun apparato inventato per far funzionare una missione, salvo quelli già dichiarati dall'utente (il contenitore di P9, il
  contenitore di baia da ricognizione): niente falsi radiofari, niente contenitori da lancio, niente sfere di calibrazione.
- T7 non entra in nessun briefing, consiglio o traguardo. T14 e P15 non si ripropongono.
- Nessuna missione che chieda al giocatore di cercare l'escalation.
- Niente eventi messi per sorprendere: un evento di teatro è un fatto del calendario, che accade anche se il giocatore è altrove.
- Non copiare dal gioco del 1988 nomi, testi, missioni, valori.

### 9.3 Che cosa è PROPOSTA DI GIOCO o STIMA

| Voce | Natura |
|---|---|
| I quattro gradini come scelta, e il loro legame con regole, voto e missioni | PROPOSTA DI GIOCO (i livelli della visione §10.1 e del concept 05 §5.5, più l'idea del gioco del 1988) |
| La guerra limitata e la zona delle operazioni | PROPOSTA DI GIOCO, senza precedente storico nel teatro |
| Lo schema NATO per livello e la catena del Patto | PROPOSTA DI GIOCO già dichiarata nei nodi 82 e 84, sui fatti dei dossier 30 e 32 |
| Le attività dell'avversario per gradino (§3.5) | PROPOSTA DI GIOCO: quante e quando sono STIMA da fissare nei nodi 97 e 98 |
| Le nostre regole d'ingaggio per gradino (§3.4) e tutte le penalità del §3.6 | PROPOSTA DI GIOCO, da tarare volando |
| I quattro livelli di qualità e i loro fattori | PROPOSTA DI GIOCO; le forbici su cui agiscono sono le STIME già dichiarate |
| Il coefficiente della sortita | PROPOSTA DI GIOCO |
| Il cielo civile in crisi e in guerra limitata (§4.3) | PROPOSTA DI GIOCO: le fonti non dicono come sarebbe cambiato |
| Chi colpisce un civile e quanto spesso; la soglia della prova a lotti; il nesso | STIMA dal dossier 36 §2.5 e PROPOSTA DI GIOCO |
| Le conseguenze per il giocatore di un civile colpito | PROPOSTA DI GIOCO |
| Nominativi e compagnie dei voli civili | inventati, dichiarati |
| P4, P5, P12: che i sovietici abbiano misurato così una bassa firma | finzione dichiarata; il metodo è storia (dossier 35) |
| P19: la percentuale degli annullamenti | PROPOSTA DI GIOCO |
| P20: il tipo del reparto di copertura | STIMA da confermare |
| P9: il contenitore di campionamento e i voli sulla RDT | PROPOSTA DI GIOCO dichiarata; nessun campionamento sulla RDT è documentato |
| T9: lo spostamento al 1986 | dichiarato; i casi veri sono del 1982 |
| T11, T13: aerei e persone | inventati |

---

## 10. Fonti

### 10.1 In rete, sul gioco del 1988 (ricerca del 19/11/2026)

Lette attraverso uno strumento che riassume le pagine: i particolari vanno ricontrollati sull'originale prima di citarli nel
manuale. Dal gioco si prende l'idea, e niente altro.

| Fonte | Che cosa se ne è ricavato | Affidabilità |
|---|---|---|
| *The Official F-19 Stealth Fighter Handbook* (guida ufficiale, 1989), capitolo 7 «Scoring», in linea su flightsimbooks.com: `https://www.flightsimbooks.com/f19stealthfighter/07_2_Scoring.php` | come il punteggio cambia coi tre tipi di guerra e con le loro regole d'ingaggio; l'ordine delle regioni, dei tipi di missione, dei livelli di qualità e del realismo nei moltiplicatori; il costo del lancio col sedile | buona: guida ufficiale; letta la pagina |
| Stessa guida, capitolo 6, «Scoring System» (riguarda la versione precedente per Commodore 64): `https://www.flightsimbooks.com/f19stealthfighter/06_10_Scoring_System.php` | il punteggio come valore dei bersagli per un fattore fatto di più scelte; promozioni e medaglie legate al punteggio; qui i livelli di qualità sono tre | buona, ma è un'altra versione del gioco |
| Stessa guida, indice: `https://www.flightsimbooks.com/f19stealthfighter/` | la struttura della guida; nessun capitolo a sé sulle regole d'ingaggio | — |
| Wikipedia in inglese, voce «F-19 Stealth Fighter»: `https://en.wikipedia.org/wiki/F-19_Stealth_Fighter` | anno, editore, autori, macchine; le quattro regioni; i tre livelli di conflitto; l'incidente diplomatico se scoperti in guerra fredda; gli esiti raccontati; l'avversario che pattuglia e poi cerca | media: enciclopedia |
| Una scheda di appassionati: `https://lilura1.blogspot.com/2022/02/F-19-Stealth-Fighter-MicroProse.html` | conferma di regioni e livelli; nulla sulle regole | bassa |

**Cercati e non letti**: il manuale originale del 1988 (ne esiste una scansione in PDF; l'indice cita un capitolo sulle regole
d'ingaggio, che non è stato aperto); il manuale del seguito del 1991.

### 10.2 Documenti del progetto

- `docs/00_VISIONE.md` §10.1 (livelli di tensione), §10.5 (regole d'ingaggio), §16 (fasi).
- `docs/05_concept_ricognizione.md` §5.5 (identificazione per tensione), §6.3–6.4 (che cosa vuol dire «visti», la reazione del
  mondo), §8 (valore dell'informazione), §9 (tipi di missione).
- `docs/06_progetto_mondo_vivo.md` (architettura, prove ed escalation, decisioni del 6 e 7/11/2026).
- `docs/08_progetto_puntamento_e_cannone.md` (modello di forma).
- `docs/09_catalogo_e_percorso.md` (voci F16, F18, F19, E5, E11, C10, C14, D61–D65, G1, G3, G11, G12, F5, F6, F15, E6, E10, E13).
- Dossier `30_armi_e_ingaggio_nato_1986.md` §8; `32_difese_e_armi_urss_rdt_1986.md` §6 e §8; `35_missioni_poco_note.md`;
  `36_traffico_civile_e_incidenti.md`; richiamati: 13, 14, 18, 23, 24, 26, 34.
- `engine/README.md`, sezioni dei nodi 26, 48–55, 64, 71, 72, 82, 84 e delle correzioni 0.84.1–0.84.3.
- Codice letto, solo per sapere che cosa c'è: `engine/app/missione.{hpp,cpp}`, `prove.{hpp,cpp}`, `stato_teatro.hpp`, `nato.hpp`,
  `patto.hpp`, `volo_nato.cpp`, `regole.hpp`, `traffico_aereo.hpp`, `quadro_radar.hpp`, `controllore.hpp`, `missione_rapida.hpp`,
  `scena_missione.hpp`; dati `data/missioni/*.toml`, `data/traffico_aereo/rete.toml`.

### 10.3 Che cosa non si è potuto verificare

- Il testo del manuale originale del gioco del 1988 sulle regole d'ingaggio, e i valori esatti dei suoi moltiplicatori.
- Se in quel gioco l'avversario avesse missioni proprie oltre alle pattuglie.
- Nel motore: se le armi diverse dall'I-HAWK vedano già i voli del calendario come possibili bersagli sbagliati (porta 1 del
  §4.4); se i nominativi dei voli entrino in qualche funzione del seme (§7); che cosa faccia esattamente la funzione FOTO
  dell'HUD del nodo 76 rispetto alla «foto ridotta» proposta per P12. Sono tre verifiche da primo passo dei nodi 95, 94 e 87–89.
- Il tipo del reparto di copertura plausibile per la Sosna nel 1986 (U13).
- Tutte le date e i numeri dei precedenti storici di F16 e F18, che i dossier 35 e 36 stessi chiedono di rileggere sull'originale.
