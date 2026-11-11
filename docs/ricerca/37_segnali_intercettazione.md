# 37 — Segnali d'intercettazione fra aerei: la carta del 1986, la pratica delle due parti, proposte

> Ricerca Q11 del catalogo (`docs/09_catalogo_e_percorso.md`, voce F20). Quattro domande: i gesti dell'intercettore; le
> risposte dell'intercettato; la pratica vera di NATO, URSS e RDT negli anni '70–'80; il caso inverso, quando è un
> militare a dover identificare a vista un altro aereo. Poi che cosa vorrebbe dire ognuno di quei segnali per il Prizrak,
> e in fondo, separate, le proposte per il gioco.
>
> Compilato l'11/11/2026. È solo ricerca: codice, `data/`, manuale e gli altri documenti non sono stati toccati. Nessuna
> proposta entra nel gioco per il fatto di essere qui: sceglie l'utente.

---

## 0. Come si legge

**Confidenza** come negli altri dossier: **[A]** fonte primaria o due fonti indipendenti concordi; **[M]** una fonte
affidabile; **[B]** fonte debole o conflitto tra fonti. **PROPOSTA** = scelta di progetto, mai un fatto. **STIMA**,
**CALCOLO** e **DEDUZIONE** = del compilatore.

**Quattro colonne, sempre**, come chiesto dall'incarico: **NORMA** (testo normativo letto, con la data del testo) ·
**TESTIMONE** (pratica riferita da chi c'era: chi, quando) · **IPOTESI** (ragionata, di qualcuno o nostra) · **VOCE**
(circola, senza riscontro). **Ogni dato porta l'anno**: al gioco serve il 1986, e quasi niente di ciò che segue è
*stampato* nel 1986; dove il testo è d'un altro anno è detto.

**Come è stata fatta la ricerca.** Tre sottosessioni di ricerca in rete (italiano, inglese, tedesco, russo, norvegese,
svedese, ceco) l'11/11/2026, più alcune ricerche di controllo del compilatore. Ogni fonte è **(L)** se la pagina è stata
letta, **(S)** se se ne è visto solo l'estratto nei risultati. La lettura passa per uno strumento che riassume: **date,
numeri e citazioni vanno ricontrollati sull'originale prima di farne testo di gioco o di manuale.** Tre testi sono stati
invece letti in copia integrale, scaricata fuori dal repository: l'Annesso 2 dell'ICAO (9ª edizione, 1990, con gli
emendamenti fino al 35), l'*Airman's Information Manual* della FAA nei tre fascicoli del 1986, il Doc 9433 (2ª edizione,
1990); e in immagine le pagine 200–217 del *Gesetzblatt* della RDT del 1982. Due delle tre sottosessioni si sono
fermate prima della fine per il limite d'uso degli strumenti: le ricerche non fatte sono elencate al §10. **Nessuna
risposta è stata bloccata da filtri di sicurezza.** Nessun file è stato scaricato nel repository.

**Il limite più grosso, detto subito.** **Il testo dell'Annesso 2 nell'edizione in vigore nel 1986 (7ª, 1981) non è
stato trovato.** Le tavole del 1986 sono ricostruite da due testimoni indipendenti e concordi: l'AIM americano, che
nei tre fascicoli del 1986 le stampa dichiarandole «ICAO Annex 2 — Appendix A, 2.1 e 2.2», e l'allegato all'ordinanza
della RDT del 25/3/1982, che le traduce in tedesco. Valgono **[A]** per la sostanza, non per la virgola.

**Che cosa non si ripete.** Sta già negli altri dossier, e qui si rimanda:
- la catena dello scramble, i tempi, i siti d'allarme, Alpha e Tango: **23 §3.8–§3.10**; il turno DHS: **23 §3.13**;
- i casi al confine interno 1958–1985 in tabella, e Rust con gli orari: **23 §4.5–§4.6**; le conseguenze: **23 §4.7**;
- KAL 007 e KAL 902 come genesi dell'errore: **36 §2.1**; qui interessano **solo i segnali**;
- che cosa sanno i nostri della sortita, codice e lampo: **26 §3–§4**; regole d'ingaggio del Patto: **32 §6**.

**Che cosa il gioco ha già.** `engine/app/autenticazione.hpp`: il «rollio d'ala» (tre inversioni oltre 15° in 20 s, col
caccia del Patto entro 3 km, di notte con le luci; capito sette volte su dieci; numeri dichiarati STIMA).
`engine/app/caccia.*`: il capo di fianco e il gregario dietro; la NATO identifica, fotografa, chiama su 121,5 («CALL
SIGN, CALL SIGN») e non fa gesti; il Patto chiede il permesso, poi razzi, raffica di sbarramento, fuoco. Manuale
§12.1.1. **Manca lo scambio**: nessun caccia fa un gesto, e il giocatore non ha che una risposta.

**Sigle delle fonti**: elenco al §11. Il `README.md` di radice citato dall'incarico non esiste nel repository: il
contesto è stato preso da `docs/ricerca/README.md` e dai dossier.

---

## 1. Sintesi

1. **Nel 1986 la tavola c'è, è una sola, ed è la stessa dalle due parti del confine.** I segnali visivi sono
   nell'Annesso 2 dal **1975** (emendamento 19). Fino al **19/11/1986** vale la 7ª edizione (1981) con gli emendamenti
   24–26; i segnali stanno in «Appendix A». La RDT li ha pubblicati tali e quali nel suo *Gesetzblatt* nel 1982
   **[A]**. Per l'URSS la tavola d'epoca non si è trovata; il rapporto dell'ICAO sul KAL 007 la giudicò in generale
   conforme **[B]**, solo da un riassunto.
2. **Sei serie.** Tre dell'intercettore: *seguimi* (dondolio delle ali da davanti a sinistra, poi virata lenta), *puoi
   proseguire* (stacco brusco in salita), *atterra qui* (carrello giù sopra la pista). Tre dell'intercettato:
   *aerodromo inadatto* (carrello su passando sulla pista), *non posso eseguire* (tutte le luci accese e spente a ritmo
   **regolare**), *emergenza* (lampeggio **irregolare**). Di notte ogni gesto si doppia con le luci (§2.2).
3. **Il KAL 007 non cambiò i gesti: cambiò il loro rango.** L'articolo 3 bis (10/5/1984) nel 1986 **non è in vigore**
   (lo sarà dal 1998). L'emendamento 27, adottato il 10/3/1986 e applicabile dal **20/11/1986**, porta fra le norme ciò
   che prima era raccomandazione: ultima risorsa, solo per identificare, mai per esercizio. Seguire, 121,5 MHz e codice
   7700 erano già stampati nel gennaio 1986 (§2.1, §2.5).
4. **La tavola vale per gli aerei civili.** Un aereo militare straniero non ha nessuna tavola che lo protegga. Però è
   l'unico linguaggio che le due parti hanno in comune, ed è quello che fu usato davvero con i militari: il MiG-17 col
   ricognitore belga nel 1958, il MiG-19 con l'RB-47 nel 1960 (§4.2).
5. **I razzi e le raffiche d'avvertimento non sono nella tavola di nessuno**, né ICAO né RDT. Sono pratica, documentata
   dal lato del Patto dal 1958 al 1985. L'ICAO i traccianti li sconsiglia (testo del 1990).
6. **Dove la procedura fu fatta per intero e di giorno, fu capita** (1958, 1970). **Dove fallì, fallì per cause che si
   ripetono** e che sono tutte simulabili: il lato sbagliato, la notte, il segnale di pochi secondi, i colpi senza
   traccianti, nessuna frequenza in comune, e soprattutto **la manovra dell'intercettato letta come fuga** (§4.3).
7. **Dal lato NATO sopra il mare il linguaggio vero non era quello dell'ICAO**: accostamento da dietro e dal basso,
   lettura del numero, fotografia, saluti, cartelli, fari negli occhi. **Non si è trovato un solo caso** in cui un
   caccia NATO abbia fatto il «seguimi» a un aereo militare del Patto negli anni '70–'80 (§3.1).
8. **Sopra la RFT la polizia dell'aria era delle Tre Potenze** fino al 3/10/1990; le Alarmrotten tedesche non potevano
   agire contro aerei militari non NATO. Le regole d'ingaggio di pace non sono pubbliche. Il solo caso completo, il
   MiG-23 del 1989, finisce senza un colpo (§3.2).
9. **Il «rollio d'ala» del gioco, come segno di riconoscimento fra aerei dello stesso lato, non ha una fonte per gli
   anni '80.** Il dondolio ha due significati documentati: nell'intercettazione è *seguimi* (se lo fa chi sta davanti)
   e *capito, eseguo* (se lo fa l'altro); nel volo senza radio, il passaggio sulla pista dondolando le ali è *ho la
   radio in avaria* **[B]**. Un «sono dei vostri» fatto con le ali resta **INVENZIONE DI PROGETTO** (§5).
10. **Per il Prizrak ogni serie ha un prezzo diverso da quello d'un civile**, e la sezione §7 lo dice serie per serie.
    Le proposte S1–S11 del §8 rifanno lo scambio coi comandi che già esistono.

---

## 2. La carta: l'ICAO nel 1986

### 2.1 Edizioni ed emendamenti

**NORMA** — Tavola A dell'Annesso 2, letta nella 9ª edizione `[A2-90]` (L). Date: adozione / efficacia / applicabilità.

| Emend. | Ed. | Che cosa tocca dell'intercettazione | Date |
|---|---|---|---|
| 19 | 6ª | Azione dell'intercettato; **segnali visivi**; guida per ridurre le intercettazioni | 4/2/1975 – 4/6/1975 – 9/10/1975 |
| 23 | **7ª** | «Interception of civil aircraft» | 1/4/1981 – 1/8/1981 – 26/11/1981 |
| 25 | | Frase «HIJACK»; segnali per gli elicotteri | 21/3/1983 – 29/7/1983 – 24/11/1983 |
| 26 | | Fra l'altro, la pronuncia delle frasi dell'intercettore | 22/6/1984 – 22/10/1984 – 21/11/1985 |
| 27 | **8ª** | «Identification and interception of civil aircraft» | 10/3/1986 – 27/7/1986 – **20/11/1986** |
| 29 | **9ª** | Fra l'altro, gli elicotteri come intercettori | 12/3/1990 – 30/7/1990 – 14/11/1991 |

**Per il gioco:** una sortita dell'**ottobre 1986** (26 §1) cade sotto la **7ª edizione con l'emendamento 26**; il testo
nuovo è già adottato, stampato in luglio e non ancora applicabile. Dal 20 novembre vale l'8ª. Per chi vola non cambia un
gesto. **[A]** per le date; che i nomi fossero «Appendix A» (segnali) e, da novembre, «Appendix B» (norme) è
**DEDUZIONE** da `[AIM-86]` e `[IFATCA-87]`: «Appendix 1» e «Appendix 2» sono della 9ª edizione.

**Dopo il KAL 007 (1/9/1983).**
- **Articolo 3 bis** della Convenzione di Chicago: adottato all'unanimità il 10/5/1984 **[A]** `[A2-90]` `[D9433]`;
  in vigore dal 1/10/1998 **[M]** (S). **Nel 1986 non vincola nessuno.** Dice che gli Stati si astengono dall'uso delle
  armi contro aerei civili in volo e che, intercettando, non mettono in pericolo le vite a bordo; e riconosce il diritto
  di **esigere l'atterraggio** d'un civile che sorvola senza titolo.
- **Doc 9433**, manuale sull'intercettazione di aerei civili: deciso dal Consiglio il 14/12/1983, 1ª edizione 1984 (non
  trovata), 2ª 1990 (letta) **[A]** `[D9433]`.
- **Emendamento 27**: tocca il §3.8 e l'Appendix A, crea una «Appendix B» di norme, ritocca l'Attachment A **[M]**
  `[IFATCA-87]`. Le norme, come si leggono nel 1990 **[A]**: intercettare solo come **ultima risorsa**; limitarsi a
  **identificare**, salvo dover riportare in rotta, allontanare da una zona o far atterrare; **mai per esercizio** su un
  civile; guida per radio quando si può; l'aerodromo indicato dev'essere adatto; gli Stati pubblicano il loro metodo.
- **Che cosa NON nasce dopo il 1983**: l'obbligo di seguire subito, la chiamata su 121,5 e il codice 7700 sono già
  nell'AIM del 16/1/1986 **[A]** `[AIM-86]`.
- **Altri Annessi** **[M]**/**[B]**: Annesso 11 emendamento 31 (coordinamento fra militari e controllo, aerei smarriti
  o non identificati); Annesso 10 (121,5 MHz come canale comune fra civili e intercettori); Annesso 6 (radio capace di
  121,5 e tavole dei segnali a bordo). Numeri e date per gli Annessi 6 e 10: **non trovati**.

Il Consiglio, adottando i segnali, raccomandò agli Stati di farli rispettare **strettamente dai propri aerei di Stato**
**[A]** `[A2-90]` (nota al §3.8.1): è l'unico punto in cui la carta parla ai caccia.

### 2.2 Le tavole com'erano nel 1986

**NORMA** — testo stampato per tutto il 1986 in `[AIM-86]` (L) come «ICAO Annex 2 — Appendix A»; stesso contenuto, in
tedesco, in `[GBL-82]` (L), in vigore nella RDT dal 1/5/1982. Parafrasi nostra; fra virgolette il significato
convenzionale inglese.

**Segnali dell'intercettore**

| Serie | Gesto | Significato | Risposta dell'intercettato | Significato |
|---|---|---|---|---|
| **1** | **Giorno**: dondola le ali da una posizione **davanti e, di norma, a sinistra**; avuta la risposta, **virata lenta in piano, di norma a sinistra**, sulla prua voluta. **Notte**: lo stesso, più le luci di navigazione lampeggiate a intervalli **irregolari** | «You have been intercepted. Follow me» | **Giorno**: dondola le ali e segue. **Notte**: lo stesso, più le luci di navigazione a intervalli irregolari | «Understood, will comply» |
| **2** | **Giorno o notte**: **stacco brusco**, virata in salita di 90° o più, **senza tagliare** la rotta dell'intercettato | «You may proceed» | Dondola le ali | «Understood, will comply» |
| **3** | **Giorno**: gira sopra l'aerodromo, **abbassa il carrello**, sorvola la pista nel senso d'atterraggio. **Notte**: lo stesso, coi **fari d'atterraggio accesi fissi** | «Land at this aerodrome» | **Giorno**: abbassa il carrello, segue e, se dopo il sorvolo giudica la pista sicura, atterra. **Notte**: lo stesso coi fari fissi, se li ha | «Understood, will comply» |

- *Nota 1*: il tempo o il terreno possono obbligare l'intercettore a mettersi davanti **a destra** e a virare a destra.
- *Nota 2*: se l'intercettato non tiene il passo, l'intercettore fa **circuiti a ippodromo** e dondola le ali a ogni
  passaggio. (La tavola della RDT: «più circuiti di 2×180°».)
- Elicotteri intercettati: «dondolano l'aeromobile» e lampeggiano le luci; voci separate anche nella tavola RDT.

**Segnali dell'intercettato**

| Serie | Gesto | Significato | Risposta dell'intercettore | Significato |
|---|---|---|---|---|
| **4** | **Giorno**: **rialza il carrello** passando sulla pista fra 300 e 600 m sopra l'aerodromo, e continua a girare. **Notte**: **lampeggia i fari d'atterraggio** alle stesse quote; se non può, qualunque altra luce | «Aerodrome you have designated is inadequate» | Se vuole portarlo a un altro campo: rialza il carrello e rifà la serie 1. Se lo lascia: serie 2 | «Understood, follow me» / «Understood, you may proceed» |
| **5** | **Giorno o notte**: accende e spegne **tutte le luci a ritmo regolare**, in modo che non sembrino luci lampeggianti | «Cannot comply» | Serie 2 | «Understood» |
| **6** | **Giorno o notte**: lampeggio **irregolare** di tutte le luci | «In distress» | Serie 2 | «Understood» |

**Tre cose da notare, tutte utili al gioco.**
1. **Non c'è un numero**: né gradi, né quante volte, né in quanti secondi. «Dondolare le ali» è lasciato all'evidenza.
2. **Le serie 5 e 6 esistono solo con le luci.** Di giorno, senza radio, un «non posso» fatto coi gesti **non c'è**.
3. **La risposta alla serie 5 e alla serie 6 è, per la tavola, sempre la serie 2**: «capito», e l'intercettore si
   stacca. La tavola è scritta per un aereo di linea in buona fede. Che cosa succeda se l'intercettore non ci crede non è
   scritto qui: è scritto nelle leggi di ciascuno (§4.1).

### 2.3 Che cosa cambiò dopo (per non sbagliare anno)

**NORMA** — testo dal 14/11/1991 `[A2-90]`: la serie 1 diventa «giorno **o** notte: dondolare **l'aeromobile** e
lampeggiare le luci a intervalli irregolari», da posizione «**leggermente sopra** e davanti, di norma a sinistra»; le
serie 3 e 4 uniscono carrello e fari. **Nel 1986 la tavola distingue ancora giorno e notte e dice «rocking wings», «in
front».** Se «leggermente sopra» fosse già entrato con l'8ª edizione: **non verificato** (IPOTESI: l'AIM americano
d'oggi ha una forma mista che lo fa pensare). In nessun testo ICAO letto (1986, 1990, 1999) i **razzi di segnalazione**
dell'intercettore sono un segnale: l'unico pirotecnico della tavola è **da terra**, proiettili a luci rosse e verdi per
chi sta entrando in una zona vietata. I razzi luminosi che oggi si vedono nelle intercettazioni sono pratica nazionale
posteriore; quando sia cominciata, **non trovato**.

### 2.4 Le manovre dell'intercettore

**NORMA (raccomandazione)** — Attachment A §3 dell'Annesso 2, testo del 1990 `[A2-90]` `[D9433]` (L). Con ogni
probabilità è già dell'emendamento 23 del 1981, ma il testo del 1986 non è stato letto: **[M]** per il 1986.

| Fase | Capocoppia | Gregario |
|---|---|---|
| **I** | Arriva **da dietro**. Si mette **a sinistra, leggermente sopra e davanti**, dentro il campo visivo del pilota, **in principio a non meno di 300 m** | **Ben discosto, preferibilmente sopra e dietro** |
| **II** | **Stringe dolcemente, alla stessa quota**, non più di quanto serve per identificare; non deve spaventare | Resta discosto |
| **III** | Si **stacca dolcemente in leggera picchiata** | Si riunisce al capo |

- **Guidare**: a sinistra, leggermente sopra e davanti, perché i segnali si vedano; a destra se il tempo o il terreno lo
  impongono, sempre restando in vista.
- **Farsi notare**: se la serie 1 ripetuta non basta, altri mezzi, **fino al postbruciatore come ultima risorsa**. Il
  Doc 9433 aggiunge che di notte un equipaggio di linea può metterci **minuti** ad accorgersi d'un caccia.
- **Traccianti**: usarli per attirare l'attenzione «is hazardous» e ci si attende che gli Stati lo evitino `[A2-90]`;
  il Doc 9433: «must be strongly discouraged». Testo del 1990; la frase nel 1986 **non verificata**.
- **Far atterrare**: campo adatto al tipo, carburante sufficiente, per un trasporto una pista equivalente a 2500 m al
  livello del mare; dare tempo all'equipaggio; non in condizioni sotto i minimi del volo a vista.
- **Se l'intercettato non risponde** `[D9433]`: continuare a osservarlo finché atterra o esce, poi il rapporto. **La
  mancata obbedienza non prova intenzioni ostili.**
- **Velocità, gradi, secondi**: nessun numero in nessun testo letto.

**La versione americana del 1986** **[A]** `[AIM-86]` §431, «il metodo tipico di pace»: **due intercettori da poppa**,
quasi in linea di fronte (di notte o in nube, in fila guidati dal radar); il gregario in **posizione di sorveglianza**
mentre il capo stringe piano, non oltre il necessario; **separazione verticale sempre**; **di notte o in nube si
identifica solo il tipo**, e le marche si leggono solo se si può fare in sicurezza; alla fine il capo vira via.

### 2.5 La radio e il transponder

**NORMA** — che cosa deve fare l'intercettato, **subito** **[A]** `[A2-90]`, sostanza già in `[AIM-86]`:
1. seguire le istruzioni dell'intercettore, rispondendo ai segnali;
2. avvisare, se può, il controllo con cui è in contatto;
3. chiamare l'intercettore o il suo controllo con una **chiamata generale su 121,5 MHz**, dicendo chi è e che volo fa; se
   non risponde nessuno, e se può, ripetere su **243 MHz** (l'AIM del 1986 inverte l'ordine: prima 243, poi 121,5);
4. col transponder, **Mode A, codice 7700**, salvo altra istruzione del controllo.

Se un'istruzione ricevuta per radio da altri contraddice l'intercettore, si chiede chiarimento **continuando a
obbedire all'intercettore**. Il caso «la radio dell'intercettore dice una cosa e le sue ali un'altra» non è regolato.

**Le frasi**, per quando la radio c'è e la lingua no; ognuna **si dice due volte** **[A]** per il testo del 1990
`[A2-90]`. La tavola esiste da prima del 1983 (l'emendamento 25 vi aggiunge HIJACK) e l'emendamento 26, applicabile dal
21/11/1985, ne ritoccò le pronunce: **nel 1986 c'è**. Le frasi dell'intercettato sono confermate tali e quali da una
scheda d'epoca `[D9433]`; quelle dell'intercettore nel 1986 identiche: **IPOTESI probabile**.

| Chi | Frase | Pronuncia | Vuol dire |
|---|---|---|---|
| Intercettore | CALL SIGN | KOL SA-IN | Qual è il vostro nominativo? |
| | FOLLOW | FOL-LO | Seguitemi |
| | DESCEND | DEE-SEND | Scendete per atterrare |
| | YOU LAND | YOU LAAND | Atterrate su questo aerodromo |
| | PROCEED | PRO-SEED | Potete proseguire |
| Intercettato | CALL SIGN (nominativo) | KOL SA-IN | Il mio nominativo è… |
| | WILCO | VILL-KO | Capito, eseguo |
| | CAN NOT | KANN NOTT | Non posso eseguire |
| | REPEAT | REE-PEET | Ripetete |
| | AM LOST | AM LOSST | Non so dove sono |
| | MAYDAY | MAYDAY | Sono in pericolo |
| | HIJACK | HI-JACK | Sono stato dirottato |
| | LAND (luogo) | LAAND | Chiedo d'atterrare a… |
| | DESCEND | DEE-SEND | Devo scendere |

CAN NOT e REPEAT stanno al posto di UNABLE e SAY AGAIN apposta, per chi non sa l'inglese `[D9433]`. Nominativi
consigliati: «INTERCEPT CONTROL», «INTERCEPTOR» più il nominativo, «INTERCEPTED AIRCRAFT». L'AIM americano del 1986 la
tavola delle frasi **non la stampa**.

**Il nostro gioco** fa già dire al caccia NATO «CALL SIGN, CALL SIGN» sul canale di soccorso: è la frase giusta, detta
due volte come vuole la tavola.

---

## 3. La pratica: NATO e neutrali, anni '70–'80

### 3.1 Sopra il mare, con Bear e Badger

Tutto **TESTIMONE**, quasi tutto britannico, americano e norvegese; nessun manuale.

| Che cosa | Chi lo dice, quando | Conf. |
|---|---|---|
| **Da dietro e dal basso**, anche attraverso le nubi, perché la vedetta di coda non veda; il **N. 2 a 2000 iarde** mentre il capo chiude a 500 e poi sale accanto alla coda | Carroll, Lightning, fine anni '60–'70 `[LA-QRA]` (L) | [M] |
| Da dietro; si legge il **numero sul portello del carrello anteriore** dell'ultimo e poi del primo; poi ci si mette **sul lato sinistro** del Bear, per ore | Winkles, Phantom del 43° Sqn, 14/7/1987 `[1945-W]` (L) | [M] |
| Si **cambia lato** di continuo, si passa sopra e sotto fotografando; saluto con la mano, ricambiato | Carroll `[LA-QRA]` | [M] |
| **Pentax** col 150 mm nel posto dietro; si fotografano piloni, antenne, lanci di boe: «ogni novità» | Forbes, navigatore, Leuchars dal 1974 `[SSAA]` (L) | [M] |
| **Di notte il bersaglio spegne tutto**: un'intercettazione finita a poche centinaia di iarde senza vedere niente; altre volte **fari puntati negli occhi** | Forbes `[SSAA]`; lo stesso nella US Navy `[AV-F4]` (L) | [M] |
| Di notte **sotto il Bear**, alla luce del suo faro rosso, per leggere il numero; con una torcia | Anderson (S); forum (S) | [B] |
| Il Bear **toglie motore** appena vede il caccia; le armi di coda lo **seguono**; col maltempo **vira contro** | Carroll `[LA-QRA]`; Kline, F-15 di Keflavik dal 1985 `[AV-GIUK]` (L) | [M] |
| L'Il-20 **scappa** al primo segnale radio o radar: lo si prende solo in silenzio | Forbes `[SSAA]` | [M] |
| F-15: inseguimento sul ritorno radar **senza aggancio**, per non rivelarsi e non regalare emissioni | Kline, dal 1985 `[AV-GIUK]` | [M] |
| **Gesti, cartelli, riviste, una bottiglia mostrata**; un tonneau chiesto a gesti dai sovietici | Sihler, F-4 di Keflavik, 1973–74 `[AV-BR]` (L); Greer e Rudloff, US Navy `[AV-F4]` | [M] |
| **Bengala lanciati da due Tu-16** intercettati di notte dagli F-104 dentro lo spazio norvegese | Solli, sul 1972 `[TU-NO]` (L) | [M] |
| Negli anni '80 le due parti seguivano «regole concordate» per questi incontri; 1984: **544 identificati in 200 decolli** | Solli `[TU-NO]` | [M] |
| Le due parti «attente a evitare provocazioni»; **340 intercettazioni** del 57° FIS nel 1985–86 | `[ASF-BEAR]` (L) | [M] |

**Ciò che non si è trovato, e conta:** **nessun caso** in cui un caccia NATO abbia fatto a un aereo **militare** del
Patto i segnali della tavola (dondolio, «seguimi», carrello). Sopra il mare internazionale non c'era niente da
ordinare: si guardava, si fotografava, ci si faceva vedere. **Né si è trovato** il «mostrare le armi» o la pancia come
gesto convenuto, da nessuna delle due parti: **VOCE**, senza fonte in questa ricerca.

**Baltico e Barents, i casi con manovre.**
- **SR-71, 29/6/1987** **[A]**/**[M]** `[AV-SR]` `[ASF-SR]` (L): un motore fermo, in discesa dentro lo spazio svedese,
  transponder su **7700**. Due JA 37 lo affiancano **cinque minuti a circa 30 m**, leggono la matricola, vedono il
  motore fermo; la coppia di rilievo: il capo fa un giro e si mette **sopra e dietro**, il gregario **a destra**.
  Nessun gesto, nessuna radio: la scorta fino allo spazio danese è il messaggio. *È il caso più vicino al nostro: un
  aereo segreto, in avaria, guardato da vicino da chi non doveva vederlo.*
- **Su-27 e P-3B norvegese, 13/9/1987** **[A]** il fatto, **[B]** i dettagli `[GRAMS]` `[EO-P3]` (L): due o tre passaggi
  sempre più stretti; il P-3 **toglie motore due volte** (e per una fonte abbassa il carrello) *per dire* di stare
  lontano; al terzo la deriva tocca un'elica. Non sono segnali d'intercettazione: è intimidazione, ed è finita in urto.
- **Su-15 dietro un Viggen da ricognizione, 7/7/1985** **[B]** (S): segue una manovra a 500 m sul mare e cade.
- **Su-15 e un charter Scanair, 9/8/1984** **[M]** `[CSM-84b]` (L): lo segue per quasi cinque minuti fin dentro lo
  spazio svedese; protesta, Mosca nega.
- **Svezia, norma** **[M]** (S): il regolamento IKFN del 1982 vuole che la forza sia preceduta da un avvertimento, per
  messaggio o, se non si può recapitare, **con colpi d'avvertimento**. È l'unica norma occidentale trovata che nomini i
  colpi d'avvertimento; la prassi del 1986 verso aerei militari non è verificata.

### 3.2 Sopra la RFT

- **Chi poteva** **[M]** `[AC-DE]` (S, pagina non leggibile): per il Trattato di Parigi del 1954 la salvaguardia dello
  spazio aereo tedesco occidentale resta alle **Tre Potenze** fino al 3/10/1990. Le Alarmrotten di Wittmund e Neuburg
  **non potevano** fare polizia dell'aria contro aerei militari non NATO sopra la Germania: uscivano per assistere aerei
  in difficoltà o per osservare in spazio internazionale. Concorda con **23 §3.9** `[RAF-22A]`.
- **Battle Flight** **[M]** `[SSAA]` `[HK-BF]` (L): reagiva agli sconfinamenti lungo il confine interno; si partiva «per
  andare incontro a un disertore o a uno che s'era perso»; di solito si finiva a pattugliare il proprio lato mentre gli
  altri facevano lo stesso di là; «il contatto ravvicinato con altri aerei era praticamente sconosciuto». Quattro
  decolli reali in tre anni.
- **Zona cuscinetto** **[B]** `[TWZ-BZ]` (S): attiva solo sopra i 1500 piedi dal suolo, con procedure speciali per i
  militari; sotto, nessun vincolo. Limiti e larghezza dell'ADIZ, e la procedura «Brass Monkey» parola per parola:
  **non trovati** (23 §1.6 e §4.4 hanno ciò che c'è).
- **Regole d'ingaggio di pace** (weapons hold, se un caccia potesse costringere all'atterraggio o tirare un
  avvertimento sopra la RFT): **non trovate**. Non sono pubbliche.
- **«Diciassette in sei mesi»** **[A]** per la dichiarazione `[NYT-85]` (S): nel 1985 il Pentagono dice che gli
  sconfinamenti di piloti della RDT e cecoslovacchi nella RFT sono «abbastanza comuni», 17 in sei mesi, **senza tensione
  insolita**. Che cosa abbia fatto la NATO per ciascuno: non trovato. **DEDUZIONE [B]**: niente che abbia lasciato
  traccia sui giornali, cioè nessun colpo e nessun atterraggio forzato.
- **MiG-23 senza pilota, 4/7/1989** **[A]** (23 §4.6) `[AV-M23]` (L): due F-15 di Soesterberg, **da dietro**; il capo di
  fianco vede che non ci sono armi ai piloni, né tettuccio, né pilota; il gregario un miglio dietro. Nessun segnale
  possibile. Le versioni sull'ordine discordano (abbatterlo solo se stava per cadere sull'abitato; abbatterlo sul mare;
  solo oltre la Manica); nessuna dice chi lo autorizzò. Non fu sparato. Un racconto dice che ci vollero «15 o 20
  ripetizioni» perché il controllo credesse al rapporto **[B]**.
- **Disertori** (Su-7, 27/5/1973) e **l'aereo agricolo del 19/8/1986** presso Hof `[UPI-86]` (L): nessuno li
  intercettò; bassi, non furono visti.
- **Cobra e L-39, 28/9/1985** (23 §4.5) `[DENIK]` (L): razzi S-5 senza nessun segnale prima; nessun caccia NATO
  intervenne.

**Sintesi onesta.** Di come una coppia NATO si accostasse sopra la terra tedesca a un aereo del Patto negli anni '80
**non c'è un solo testimone** in questa ricerca, perché quasi non accadeva. Ciò che il gioco fa oggi (il capo di fianco,
il gregario un miglio dietro, la fotografia, la chiamata su 121,5, niente armi) viene dal 1989 e dalla pratica sul
mare: è **plausibile [M]**, non documentato per il teatro e l'anno.

---

## 4. La pratica: URSS e RDT

### 4.1 Le norme

**RDT — la fonte migliore di tutto il dossier** **[A]** `[GBL-82]` (L, pagine del *Gesetzblatt*):
- **Grenzgesetz del 25/3/1982, §28**: «La sicurezza di chi viola lo spazio aereo non è garantita.» I trasgressori
  possono essere invitati ad atterrare **con segnali o segni**; se non obbediscono, «nel caso estremo può aversi l'uso
  della forza armata».
- **Allegato 1 all'ordinanza dello stesso giorno** (ministri della Difesa e dell'Interno; in vigore dal 1/5/1982):
  «Segnali e segni e azioni nell'intercettazione di violatori dello spazio aereo da parte di aeromobili». **È la tavola
  dell'ICAO, serie 1–6, con le due note**: dondolio «davanti e di norma a sinistra», virata piatta a sinistra, di notte
  le luci di posizione a intervalli irregolari; stacco in salita; carrello e pista; carrello su a 300–600 m; luci
  regolari; luci irregolari. **Non contiene né razzi né raffiche.**
- Lo stesso vale, per rinvio, per gli **aerei di Stato e militari stranieri** che deviano da rotta e quota (§44).
- Una tavola c'era già nel **1963** (allegato non letto) **[M]**.
- **Dottrina, 1984** **[M]** `[NJ-84]` (L): ogni ingresso non autorizzato è presunto violazione; se è davvero
  un'emergenza lo decide solo il servizio di controllo, e l'unico modo di saperlo è **controllare dopo l'atterraggio**;
  la forza contro chi rifiuta d'atterrare è detta «generalmente riconosciuta come legittima».
- **Chi autorizza il fuoco**: un sovietico (23 §3.13; 32 §6). I regolamenti interni della NVA sul turno d'allarme, i
  colpi d'avvertimento e i razzi: **non trovati**.

**URSS.**
- **Legge sul confine di Stato, 24/11/1982, art. 36**: testo **non letto** (solo (S): esiste, è tradotta, la TASS nel
  1983 la invocò). A memoria del ricercatore, non verificato: armi contro i trasgressori quando la violazione non si può
  far cessare altrimenti.
- **Regolamento dei voli dell'aviazione civile del 1985** **[A]** `[NPP-85]` (L): gli equipaggi sovietici dei voli
  internazionali devono conoscere «i segnali e le procedure internazionali per l'intercettazione di aeromobili civili
  da parte di caccia»; l'aereo che viola il confine o le regole è «trasgressore» ed è **costretto all'atterraggio**.
  Non stampa nessuna tavola.
- **Tavola sovietica d'epoca, AIP, differenze notificate all'ICAO**: **non trovate**. **IPOTESI**: era quella
  dell'ICAO, come nella RDT e come nella tavola russa d'oggi `[RF-138]` (L), che aggiunge solo il nome della manovra
  per i bersagli lenti, «ippodromo», e la frase «Вы перехвачены. Следуйте за мной».
- **Prima del 1983** **[M]** TESTIMONE `[NG-902]` (L): nel 1978 le istruzioni vietavano di aprire il fuoco sui civili,
  da costringere all'atterraggio o da cacciare. **Dopo il 1983** **[B]**: una disposizione che vieta di abbattere aerei
  con passeggeri, senza numero né data `[VM]`; nel 1987 i missili contraerei erano vietati contro l'aviazione non
  militare (gen. Tsarkov) `[BG-R]` (L). Numero e testo: **non trovati**.
- **121,5 MHz** **[A]** per il 1983: nessuna chiamata sovietica al KAL 007, su nessuna frequenza (ICAO 1993, in
  citazione; nota interna sovietica del novembre 1983 pubblicata nel 1992). Se la radio dei caccia sovietici potesse
  materialmente lavorare su 121,5: **non verificato**; nel 1978 fra il Su-15 e il Boeing «potevano solo vedersi»
  `[NG-902]`.

### 4.2 I casi: che cosa fu fatto, che cosa fu capito

| Caso | Segnali fatti (e chi lo dice) | Capiti? | Perché | Conf. |
|---|---|---|---|---|
| **RF-84F belga, 28/5/1958**, giorno | Un MiG-17 **affianca**, un secondo **dietro in posizione di tiro**. Il capo **dondola le ali**. Sul campo il belga riattacca perché la pista gli pare corta: il MiG **spara alcune raffiche** | **Sì, tutto.** Il dondolio capito subito come «seguimi»: carrello e flap giù. Le raffiche capite: «non mi serviva un secondo avviso» | Giorno, militare contro militare, pilota che vuole farsi capire. *E la riattaccata era, senza saperlo, una serie 4: fu letta come rifiuto* | [M] Paulus, 1976 `[16VA-PAU]` (L) |
| **RB-47H, 1/7/1960**, Barents | Il MiG-19 **dondola le ali** perché lo segua | **No**: nessuna risposta | Gli equipaggi americani avevano l'ordine di **non seguire** | [B] Polyakov, 1995 (S) |
| **T-39, 28/1/1964**, Erfurt | TASS: non reagì ai segnali, poi a un colpo d'avvertimento | No | Radio forse in avaria (versione USA) | [M] `[WP-T39]` (L) |
| **RB-66, 10/3/1964** | Invito ad atterrare; **colpi d'avvertimento** (li vede l'altro MiG); l'americano **abbassa i flap e rallenta di colpo**: quasi urto, MiG a 150 m | No | La frenata, forse un tentativo di ubbidire o di farsi superare, **letta come manovra**; poi i razzi S-5 | [M] Huse, radarista NVA `[VST]` (L) |
| **C-47 greco, 11/9/1970** | Un Su-15 affianca e **dondola le ali** | **Sì**: segue e atterra a Belbek, nessun colpo | Giorno, aereo lento, nessun motivo di scappare | [B] (S) |
| **Aero Commander iraniano, 21/6/1973** | «Stretto» fra un Su-15 e un MiG-17 fino a Nasosnaya | Sì | | [M] `[WH]` (L) |
| **Cessna finlandese, 25/7/1976** | Il Su-15 lo **perde di vista** | — | Troppo lento e basso per un intercettore. Dopo: Su-15 d'allarme con gondole cannone | [M] `[WH]` |
| **KAL 902, 20/4/1978**, notte | *Bosov*: **due passaggi sul lato sinistro a 50–60 m**, avanti alla cabina, **dondolando**; «seguimi». *Kim*: il caccia **a destra**, visto per pochi minuti, **nessun segnale visto**; lui riduce la velocità, **accende le luci** (di navigazione; per una fonte, d'atterraggio) e comincia a scendere; chiama sull'emergenza, nessuno risponde | **A metà.** L'equipaggio capisce d'essere intercettato e **risponde**; il «seguimi» non passa. La sua risposta non è capita | **Lato** (dal posto di sinistra un caccia a destra si vede male), **notte**, **nessuna frequenza comune**; la virata di 90° verso la Finlandia **letta come fuga** | [M], versioni in conflitto `[EO-902]` `[HN-902]` `[NG-902]` (L) |
| **CL-44 argentino, 18/7/1981** | Rotta parallela; «ai segnali non rispondeva»; per una fonte i segnali furono dati «vicino al muso» | No | Il Su-15 **al limite dello stallo** accanto a un aereo da 400 km/h; tre rapporti «se ne va» e l'ordine | [M]/[B] `[RG-CL44]` (L) |
| **Piper, 21/5/1983**, RDT | Due elicotteri sovietici: **razzi**; il Piper **passa fra loro a 3–5 m**; raffica di sbarramento; fuoco mirato | **Capiti e rifiutati** | Volo clandestino: non voleva atterrare | [A] 23 §4.5 `[MFS-83b]` |
| **Fuji, 4/8/1983**, RDT | Elicotteri: **due raffiche d'avvertimento** | **Sì**: atterra in 18 minuti | Si era perso | [A] 23 §4.5 `[MFS-83a]` |
| **Mi-24 e aerei da turismo, anni '80** | Il Mi-24 affianca e **muove il cannone di prua**; «di solito bastava»; se no, fuoco nella direzione di marcia; poi atterra accanto | Di solito sì | 3/8/1984, un MS 893 costretto a terra | [M] ex pilota `[16VA-MI24]` (L) |
| **KAL 007, 1/9/1983**, notte | *Osipovich*: **lampeggia le luci** (pochi secondi); **raffiche di cannone** (243 colpi, o «più di 200», o 520: le fonti divergono), **perforanti, senza traccianti**; per una fonte anche un dondolio; interroga l'IFF. **Nessuna chiamata radio.** Quando il 747 sale e rallenta si ritrova **al traverso** e torna indietro | **No: mai visto** | Caccia **dietro e sotto**, non davanti a sinistra; lampeggio breve; **colpi invisibili** (lo dice lui stesso); niente radio; equipaggio che parla con Tokyo; la salita di routine **letta come evasione** | [A] per l'insieme `[ASF-007]` `[ACIG]` `[KH]` (L); il rapporto ICAO del 1993 solo in citazione |
| **Cobra, 28/9/1985**, Šumava | Nessuno: razzi S-5 **senza preavviso** | — | Ordine disputato | [A]/[M] `[DENIK]` |
| **Rust, 28/5/1987**, giorno | Il MiG-23 lo raggiunge, lo vede («sportivo bianco, tipo Yak-12»), chiede il permesso, **negato**. *Rust*: «nessun segno, nessun segnale del pilota perché lo seguissi»; aveva la radio spenta | **Nessun segnale fatto** | Caccia troppo veloce per un Cessna a 180 km/h e 25 m; classificato «violatore del regime dei voli» e non «trasgressore»; dopo il 1983 nessuno decide senza un ordine dall'alto | [M] `[WP-RUST]` `[BG-R]` (L); la frase di Rust (S) |
| **MiG-23 senza pilota, 4/7/1989** | Dal lato del Patto: i caccia mandati a cercarlo **non lo trovano**; dato per caduto in mare | — | | [M] `[TI-M23]` (L) |

L'ICAO nel 1993 concluse che l'URSS **non aveva fatto sforzi esaurienti per identificare** l'aereo e che «il fattore
tempo divenne dominante» **[A]** in citazione `[KH]`.

### 4.3 Perché un segnale non passa: le otto cause

**DEDUZIONE** dai casi, ognuna con il suo esempio:
1. **Il lato.** La tavola dice sinistra perché a sinistra siede il comandante. A destra (1978), o dietro e sotto (1983),
   il caccia non c'è.
2. **La notte.** Di notte un caccia è due o tre luci, e il gesto delle ali non si vede se non si vedono le luci
   muoversi. Il Doc 9433: minuti per accorgersi.
3. **La durata.** Pochi secondi di lampeggio (1983) contro un equipaggio che guarda dentro.
4. **I colpi che non si vedono.** Senza traccianti la raffica d'avvertimento non avverte (1983). Mosca disse che i
   traccianti erano prescritti; il reparto non li aveva **[B]**.
5. **Nessuna frequenza comune** (1978, 1983): chi chiama sull'emergenza non trova nessuno.
6. **La manovra innocente letta come fuga**: la virata (1978), la salita autorizzata da Tokyo (1983), i flap (1964),
   la riattaccata (1958). **È la causa più frequente e la più utile al gioco.**
7. **La differenza di velocità**: l'intercettore non riesce a stare accanto a un aereo lento (1976, 1981, 1987), e la
   tavola non gli dà altro che i circuiti a ippodromo.
8. **L'ordine di non seguire** (1960), o la volontà di non farlo (Piper, 1983): il segnale è capito benissimo.

E una che vale al contrario: **dove nessuno aveva fretta, bastò** (1958, 1970, il Fuji del 1983).

### 4.4 La sequenza del Patto, com'è documentata

**DEDUZIONE [M]** da 4.1 e 4.2, per il 1986, RDT:

1. Arrivo e **rapporto di ciò che si vede** (tipo, insegne, luci): §6.
2. **Serie 1** della tavola del 1982: davanti a sinistra, dondolio, di notte le luci; virata piatta verso il campo.
3. **Serie 3** sopra la pista.
4. Se non segue: **colpi d'avvertimento** davanti (cannone; dagli elicotteri e dagli L-39, **razzi S-5**). Non stanno
   nella tavola: stanno nel «caso estremo» del §28 e nella pratica dal 1958 al 1985.
5. **Fuoco mirato**, deciso da un sovietico, non dal pilota.

Il gioco oggi fa 1, 4 e 5 e salta **2 e 3**: cioè salta proprio la parte scritta nella legge. E chiama «razzi» il primo
avviso anche per i caccia, mentre per i caccia i casi dicono **cannone** (1958, 1964, 1983); i razzi sono degli
elicotteri e degli L-39 (1983, 1985) e del colpo finale all'RB-66.

---

## 5. Segnali fra aerei dello stesso lato

**La domanda dell'utente: il «rollio d'ala» esisteva come convenzione?**

- **«Я свой самолёт»** (dondolio delle ali più razzi del colore del giorno, come si racconta della Seconda guerra
  mondiale): per gli anni '80, nei regolamenti sovietici o nella pratica, **nessuna fonte trovata**. Né per la NVA.
  Resta **IPOTESI**, e il compilatore non la può nemmeno dare per probabile.
- **Aereo sovietico senza radio che rientra** **[B]** TESTIMONE, solo estratto d'un forum: interrompe la missione,
  prende la quota stabilita per l'avaria radio, rientra, **passa sulla pista dondolando le ali, di notte lampeggiando
  le luci di navigazione**, poi il secondo giro e l'atterraggio; continua a trasmettere alla cieca. Nessun testo
  normativo letto.
- **NATO** **[B]** (S): lo STANAG 3379 «In-Flight Visual Signals» unifica i segnali a vista fra aerei e col controllo
  (edizione degli anni '80 non letta); nel manuale americano d'oggi dondolare lentamente le ali **in formazione** vuol
  dire «riunitevi, stringete», e un capitolo a parte dà i segnali dell'intercettore; HEFOE è il codice a dita per dire
  quale impianto è in avaria (idraulica, elettrico, carburante, ossigeno, motore). Il regolamento britannico rimanda
  allo STANAG per l'aereo con la radio guasta.
- **Riconoscersi davvero**, nel 1986, dal lato del Patto, lo fa l'apparato (Kremniy, Parol': 32 §7) e, se l'apparato
  tace, **lo fa l'occhio del pilota che riferisce a terra, e decide la terra** (§6). In nessun caso letto un pilota
  sovietico ha *deciso da sé* chi aveva davanti: Bosov riferisce la gru sulla deriva, e l'ordine viene lo stesso.

**Conclusione.** Il dondolio delle ali è, in ogni fonte, **un gesto dentro uno scambio**: chi sta davanti lo fa per
dire *seguimi*, chi sta dietro lo fa per dire *ho capito*; chi passa sulla pista lo fa per dire *non ho la radio*. **Non
vuol dire «sono dei vostri».** Che un caccia del Patto, vedendo un aereo sconosciuto dondolare le ali, lo prenda per
amico e rientri, **non ha un precedente**: vedrebbe un intercettato che dice «capito, eseguo», e si aspetterebbe che lo
segua.

---

## 6. Il caso inverso: un militare che deve identificare a vista

**NORMA.** Per la carta, l'intercettazione serve **a identificare** e a nient'altro, salvo necessità (§2.1). Che cosa
può *pretendere* un aereo di Stato da un civile: dentro il proprio spazio aereo, **che lo segua e che atterri** (tavola;
leggi nazionali; il 3 bis, quando sarà in vigore, lo dirà in chiaro). **Fuori dal proprio spazio aereo, niente**: può
guardare. Verso un altro aereo di Stato la tavola non dice niente.

**Come si fa** **[A]** `[AIM-86]`, 1986: da poppa; il gregario sorveglia; si stringe piano; quota sempre diversa; **di
notte o in nube si prende solo il tipo**; marche e numeri solo se chiesti e solo se si può.

**Che cosa si riferisce** — TESTIMONE, dai casi (nessuna norma trovata, né sovietica né NATO):

| Chi | Distanza | Che cosa disse a terra |
|---|---|---|
| Bosov, 1978, notte | 50–60 m | Quadrimotore; il simbolo sulla deriva; la scritta sulla fusoliera. Prima forse «RC-135» **[B]** |
| Osipovich, 1983, notte | dietro, poi al traverso | Le luci lampeggianti accese; **non il tipo: «non me lo chiesero»**. Vide due file di finestrini |
| Puchnin, 1987, giorno | passaggio veloce | «Aereo sportivo bianco, tipo Yak-12» |
| Ivannikov, 1964, giorno | fino a 150 m | — |
| Equipaggi RAF, anni '70–'80 | da centinaia di iarde fino a sotto l'aereo | Tipo, **numero sul portello**, ogni novità; fotografie di fianchi e ventre |
| Viggen, 1987, giorno | ~30 m | Matricola; un motore fermo |
| F-15, 1989, giorno | di fianco | Tipo, insegne, niente armi, niente tettuccio, niente pilota; **non creduti** per molti minuti |
| Un agricolo dell'Interflug, 1983 | — | Identifica il Piper prima degli elicotteri (23 §3.15) |

**Tre lezioni.** (1) Si riferisce **ciò che viene chiesto**: la terra che aspetta un ricognitore non chiede se ha i
finestrini. (2) Di notte si identifica **per luci e per sagoma**, cioè male. (3) Il rapporto vero può **non essere
creduto** (1989; il pilota che vide Rust alle 14:36, 23 §4.6).

**Il rischio per chi guarda** è fisico: scia, differenza di velocità, urto (Su-27 e P-3, 1987; l'RB-66 a 150 m; il Su-15
caduto dietro al Viggen). E politico: cinque minuti dietro un charter valgono una protesta (1984).

---

## 7. Il Prizrak intercettato

**Premessa di diritto [A].** La tavola è per gli aerei civili. Il Prizrak è un aereo di Stato, armato, senza permesso:
sopra la RFT è una violazione e basta; sopra la RDT, per chi non sa, è un «violatore dello spazio aereo» a cui il §44
estende il §28. **Nessuna delle sei serie gli dà un diritto.** Gli danno solo **parole**.

**Ciò che segue è DEDUZIONE dalle fonti dove è detto, PROPOSTA dove è detto.**

### 7.1 Se a farli è un caccia NATO sopra la RFT

Avvertenza: **non c'è un precedente** di caccia NATO che faccia la serie 1 a un aereo militare del Patto sopra la RFT
(§3.1, §3.2). La colonna «che cosa provoca» poggia sul 1989, sui «17 in sei mesi» e sul silenzio delle fonti.

| Segnale | Per un civile | Per il Prizrak | Fonte o proposta |
|---|---|---|---|
| **Arrivo da dietro, capo di fianco, gregario dietro; fotografia** | Identificazione | **È già il danno.** Tipo che non sta in nessun libro, fotografato di fianco e di sotto: «ogni novità» era lo scopo dichiarato delle foto | [M] §3.1; di notte a luci spente è molto meno (Forbes) |
| **CALL SIGN su 121,5** | Dire chi si è | Rispondere è dare una voce e un accento al nastro; tacere è ciò che facevano tutti | DEDUZIONE; il silenzio dei Bear è [M] |
| **Serie 1, «seguimi»** | Seguire, 7700 | **Seguire vuol dire consegnare l'aereo.** I precedenti dicono che cosa succede a un aereo militare atterrato dall'altra parte: l'RF-84F del 1958, **smontato** e reso dopo un mese; il MiG-25 di Belenko del 1976, esaminato a fondo e reso in casse | [M] 23 §4.5; Belenko [A] consolidato |
| **Rispondere col dondolio** | «Capito, eseguo» | Una **promessa**: chi dondola e poi non segue ha mentito per gesti. Che cosa ne segua: senza fonte | PROPOSTA |
| **Serie 5, luci a ritmo regolare** | «Non posso»: l'intercettore dovrebbe lasciare | È l'unico **rifiuto dichiarato** della tavola, ed esiste solo con le luci: **bisogna accenderle**, cioè farsi vedere da tutti, di notte | NORMA §2.2; conseguenza PROPOSTA |
| **Serie 6, luci irregolari; 7700** | Emergenza | Vera per un aereo in avaria (l'SR-71 del 1987 mise 7700 e fu scortato, non costretto). Finta: senza fonte | [A] il caso; resto PROPOSTA |
| **Non rispondere e virare a est** | — | **È ciò che la pratica documenta come esito**: il caccia scorta, guarda, e al confine si ferma. In pace, sopra la RFT, **nessun caso trovato di fuoco** NATO su un aereo del Patto negli anni '70–'80; nel 1989 non si sparò nemmeno a un aereo senza pilota diretto sulle città | [M]/[B] §3.2; il gioco fa già così |
| **Serie 3, carrello sopra una base NATO** | Atterrare | Come la serie 1, all'ultimo atto | — |
| **Serie 2, stacco in salita** | Proseguire | Il caccia ha finito: ha il tipo, le foto, o l'ordine di lasciare | — |

**Che cosa provoca il rifiuto, in pace, secondo le fonti:** niente che si veda in volo; **tutto dopo**. Il caso resta
nelle fotografie, nel rapporto, nella protesta (23 §4.7). Che la NATO potesse sparare un avvertimento o costringere a
terra sopra la RFT: **senza fonte** (§3.2). Se il gioco vuole una NATO che «insiste» (postbruciatore davanti al muso,
taglio di rotta), è **PROPOSTA** senza precedente per il teatro: i precedenti di manovre aggressive sono sovietici (1987).

### 7.2 Se a farli è un caccia del Patto che non sa chi ha davanti

Qui i precedenti ci sono, e la tavola è stampata nel *Gesetzblatt*.

| Segnale | Che cosa vuol dire per il Prizrak | Fonte o proposta |
|---|---|---|
| **Arrivo, e rapporto a terra** | Il pilota dice ciò che vede. **Di giorno** vede le stelle rosse e un tipo che non conosce; **di notte** vede luci o niente. Non decide lui (§5, §6) | [M] casi 1978, 1983, 1987 |
| **Serie 1** | Seguire è **ubbidire ai propri**: l'aereo è salvo, ma atterra su un campo dove nessuno doveva vederlo (26 §1: ogni atterraggio fuori base è una prova enorme, verso l'interno) | NORMA `[GBL-82]`; conseguenza PROPOSTA |
| **Rispondere col dondolio e seguire** | È la risposta **giusta per la carta**, e compra tempo: finché segui nessuno spara (1958) | [M] |
| **Dondolare e basta, senza seguire** | Per la tavola è una risposta **incompleta**: ha detto «eseguo» e non esegue. *È ciò che il gioco oggi premia sette volte su dieci.* | NORMA; §5 |
| **Serie 5, luci regolari** | «Non posso»: la tavola direbbe al caccia di lasciare; la legge gli dice che la tua sicurezza «non è garantita» | NORMA §28 |
| **Il lampo col codice** (26 §4) | È la **via vera**: toglie il dubbio a chi decide, cioè a terra, e il caccia viene richiamato. Costa un'emissione | Gioco esistente; coerente con §5 |
| **Virare via** | **Letto come fuga**: è la causa 6 del §4.3, quella che ha fatto sparare nel 1978 e nel 1983 | [A] |
| **Colpi d'avvertimento** | Di giorno si capiscono (1958). **Di notte, senza traccianti, possono non vedersi** (1983): il giocatore può non sapere d'essere stato avvertito | [A] |
| **Serie 3 sopra Köthen o Holzdorf** | Atterrare lì. Una riattaccata è un rifiuto (1958) | [M] |
| **Serie 4, carrello su sopra la pista** | «Campo inadatto»: per la tavola il caccia rifà la serie 1 verso un altro campo | NORMA; mai visto in un caso |

**La regola d'oro del 32 §6 resta in piedi:** in pace l'ordine di fuoco non arriva, perché chi lo darebbe sa della
sortita. Lo scambio dei segnali è ciò che riempie i minuti in cui la terra cerca chi sa.

---

## 8. PROPOSTE per il gioco

Ordinate per **solidità storica** (prima le più solide) e, a parità, per **lavoro** (prima il meno). Forma delle proposte
T del dossier 36. «Coerenza» è il giudizio del compilatore: **solida**, **plausibile**, **stirata**. **Nessun tasto
nuovo** in nessuna proposta: rollio, luci (di navigazione, fari d'atterraggio), carrello, radio sul canale di soccorso,
transponder e ruote del codice ci sono già. Tutti i numeri proposti sono **STIMA**, e va scritto.

**S1 — «Lo scambio del Patto»: le serie 1 e 3 prima dei colpi.** *Che cosa*: il caccia del Patto, arrivato e avuto
l'ordine, non tira subito: si porta **davanti a sinistra** del Prizrak, dondola le ali (di notte lampeggia anche le luci
di navigazione), aspetta la risposta, vira piano a sinistra verso il campo di turno; sopra la pista, carrello giù (di
notte i fari). Solo se il Prizrak non segue vengono i colpi d'avvertimento, poi il resto com'è oggi. Con meteo o rilievo
contrari, a destra. *Usa*: la fase di scorta di `caccia.cpp`, a cui serve un posto «davanti a sinistra» oltre a
«fianco» e «coda»; il carrello e le luci dei caccia, se il loro modello li ha. *Corregge*: oggi dal permesso si va
dritti ai razzi; la parte saltata è proprio quella **scritta nella legge della RDT del 1982**. *Prove*: ogni passo è un
fatto del debriefing, con l'ora. **Solidità: alta** (norma letta, casi 1958 e 1970). **Lavoro: medio. Coerenza: solida.**

**S2 — «Capito, eseguo»: il rollio cambia significato.** *Che cosa*: il dondolio del Prizrak non è più «sono dei
vostri»: è la **risposta alla serie 1**, e vale **solo se poi si segue** la virata del caccia. Chi dondola e segue non
viene toccato, e intanto la terra ha tempo di trovare chi sa: è lì che può arrivare il richiamo. Chi dondola e non segue
ha dato una risposta falsa: il caccia lo riferisce, e si passa ai colpi. *Corregge, punto per punto, ciò che oggi è
dichiarato invenzione*:
- **«tre inversioni oltre 15° in 20 s»**: la carta **non dà numeri**. Si può tenere una soglia per riconoscere il gesto
  (è una necessità del programma), ma va presentata come tale; il compilatore suggerisce di allentarla: due inversioni
  nette bastano a un occhio. STIMA.
- **«entro 3 km»**: troppo. La carta mette il capo **a non meno di 300 m** in principio, e i testimoni stanno fra 30 e
  500 m. Un dondolio si legge a **qualche centinaio di metri** di giorno; di notte **non si legge affatto senza luci**
  e con le luci un po' più in là. PROPOSTA: di giorno entro 1 km **e col caccia che ti ha in vista**; di notte solo a
  luci accese. STIMA.
- **«sette volte su dieci è riconosciuto»**: **non ha fondamento**, perché in nessun caso il pilota ha deciso da sé
  (§5). Si sostituisce con la catena vera: il caccia **vede** (S4), **riferisce**, e **la terra decide** coi suoi tempi,
  che il gioco ha già (permesso in 1–3 minuti).
*Manuale*: §12.1.1 «Il rollio d'ala» va riscritto. **Solidità: alta. Lavoro: basso. Coerenza: solida.**

**S3 — «Non posso» e «emergenza» con le luci.** *Che cosa*: il giocatore ha le serie 5 e 6 coi comandi che ha: accendere
e spegnere le luci **a ritmo regolare** (PROPOSTA: almeno quattro cicli uguali) è «non posso eseguire»; a ritmo
**irregolare** è «emergenza». Il gioco riconosce il ritmo come oggi riconosce le inversioni. *Che cosa capisce l'altro*:
S4. *Il prezzo*: bisogna avere le luci accese, e di notte le vede chiunque (dossier 23 §6.9). *Verso il Patto*: «non
posso» non ferma niente (la legge dice «sicurezza non garantita») ma **è riferito a terra come tale**, e allunga i
tempi; «emergenza» vera, con un guasto vero a bordo, porta la scorta fino al campo (il gioco lo fa già per gli altri).
*Verso la NATO*: §7.1. **Solidità: alta per la tavola, nulla per l'uso da parte d'un militare. Lavoro: basso.
Coerenza: plausibile.**

**S4 — «Che cosa ha visto, che cosa ha capito»: l'equivoco come regola.** *Che cosa*: ogni segnale, in ognuno dei due
sensi, passa per una probabilità d'essere **visto** e poi d'essere **letto giusto**, che dipende dalle otto cause del
§4.3 e non da un dado fisso. PROPOSTA di partenza, tutta **STIMA** da tarare:

| Condizione | Visto | Letto giusto, se visto |
|---|---|---|
| Giorno, caccia davanti a sinistra, 300–500 m | quasi sempre | quasi sempre (1958, 1970) |
| Giorno, caccia a destra o dietro | spesso no | sì |
| Notte, luci accese, lampeggio d'almeno 10 s | sì | spesso |
| Notte, lampeggio di pochi secondi | raramente (1983) | — |
| Notte, luci spente | **mai** | — |
| Colpi d'avvertimento con traccianti | sì, se davanti | sì |
| Colpi senza traccianti, di notte | **no** (1983) | — |
| Manovra dell'intercettato che non è un segnale (virata, salita, frenata, riattaccata) | sì | **letta come fuga o rifiuto** (1958, 1964, 1978, 1983) |

Vale anche per il giocatore: la cabina ha montanti e un lato cieco, e un caccia arrivato dalla parte sbagliata può
dondolare senza che lui lo veda. *Usa*: visibilità, notte, luci, linea di vista, che ci sono. *Difficile*: far capire al
giocatore **perché** non è stato capito: lo dice il debriefing (S10). **Solidità: alta. Lavoro: medio. Coerenza: solida.**

**S5 — «La raffica che non si vede».** *Che cosa*: il primo avviso d'un **caccia** del Patto è il **cannone** davanti al
muso, non i razzi; i razzi S-5 restano agli **elicotteri** e agli L-39. Di giorno o coi traccianti si vede; di notte, se
il reparto non ha i traccianti (PROPOSTA: una volta su tre, STIMA sul solo caso del 1983), il giocatore **non vede
niente** e sente al più il caccia per radio che riferisce d'aver sparato. *Corregge*: «razzi davanti a lui» come primo
passo per tutti. **Solidità: alta. Lavoro: basso. Coerenza: solida.**

**S6 — «Sinistra, sopra, davanti»: le tre fasi per tutti i caccia.** *Che cosa*: tutte le coppie, delle due parti,
arrivano **da dietro**; fase I a non meno di 300 m; fase II stretta lenta alla stessa quota; fase III stacco. Il gregario
**sopra e dietro**, non un miglio in coda alla stessa quota. Di notte la NATO prende **solo il tipo** (AIM 1986) e di
giorno legge e fotografa. *Corregge*: la posizione «di fianco» va spostata un po' avanti e sopra; il resto c'è.
**Solidità: alta** (raccomandazione ICAO e AIM 1986). **Lavoro: basso. Coerenza: solida.**

**S7 — «La NATO guarda e chiama».** *Che cosa*: il caccia NATO, sopra la RFT, fa ciò che i testimoni dicono: arriva dal
basso e da dietro, **cambia lato**, passa sotto, fotografa; chiama due volte CALL SIGN; **di notte accende un faro** sul
Prizrak (attestato sopra il mare). In più, e questo è il passo nuovo, fa **una volta** la serie 1 e la frase FOLLOW: non
perché ci sia un precedente (non c'è, §3.1) ma perché è l'unico linguaggio che ha. Se il Prizrak non segue, **scorta fino
al confine e si ferma**, come oggi. Niente colpi. *Che cosa cambia per il giocatore*: ha le stesse risposte di S2 e S3,
e ognuna è una riga del rapporto NATO; **seguire fino a una base è la fine della partita** (aereo consegnato: livello
massimo di prova, 23 §4.8). *Onestà*: la serie 1 fatta dalla NATO a un militare del Patto è **PROPOSTA**; tutto il resto
è pratica riferita. **Solidità: media. Lavoro: medio. Coerenza: plausibile.**

**S8 — «Sul canale di soccorso».** *Che cosa*: le frasi della tavola, dette due volte, nelle due direzioni, sul canale
che c'è già: l'intercettore NATO dice CALL SIGN, FOLLOW, DESCEND, YOU LAND, PROCEED; il giocatore può rispondere WILCO,
CAN NOT, MAYDAY dal menu radio esistente, **o tacere**. Dal lato del Patto il caccia **non usa 121,5** (nessun caso in
cui l'abbia fatto): parla solo col suo posto di guida, e il giocatore lo sente sul canale dei caccia sovietici, in
russo, mentre riferisce i gesti che fa e quelli che vede. *Il transponder*: 7700 è la risposta di carta; per il Prizrak
è un faro acceso per tutti i radar secondari dell'ovest. **Solidità: alta per le frasi (1986 quasi certo), media per
l'uso. Lavoro: basso (testi). Coerenza: solida.**

**S9 — «Il caso inverso»: il Prizrak va a vedere.** *Che cosa*: quando una missione chiede d'identificare un aereo (un
civile fuori rotta, un ignoto), il giocatore fa ciò che fa un intercettore: da dietro, quota diversa, stringere piano.
Il gioco gli dà **ciò che si vede a quella distanza e con quella luce**: di notte sagoma e luci, il tipo sotto i
300–500 m, le marche sotto i 100 m (STIME sui casi del §6). **Non può pretendere niente**: fuori dallo spazio del Patto
un «seguimi» fatto da un aereo che non esiste non è un ordine, è una confessione. Dentro, può fare la serie 1 a un
intruso lento, coi circuiti a ippodromo, e chiamare gli elicotteri. *Il prezzo*: chi è guardato **guarda** (36, T4: il
rapporto del comandante), e la scia e l'urto sono veri (1987). **Solidità: media. Lavoro: medio. Coerenza: plausibile.**

**S10 — «Il verbale dell'intercettazione» nel debriefing.** *Che cosa*: ogni scambio lascia una riga per ciascun lato,
con l'ora: *gesto fatto — visto o no — come fu letto — che cosa fu riferito a terra — che cosa decise la terra*. Fra le
**prove**: la fotografia NATO di giorno a meno di 500 m è «tipo sconosciuto fotografato» (alto); di notte a luci spente
è «sagoma» (basso); ogni risposta data con le luci o con la radio è una prova in più (le luci viste, la voce
registrata); il silenzio non aggiunge niente. Dal lato del Patto il verbale va nel fascicolo interno: chi ha visto che
cosa, su quale campo. *Usa*: `FattoCaccia`, scala delle prove, debriefing. **Solidità: alta nella logica (ogni caso
storico è stato ricostruito proprio così). Lavoro: basso. Coerenza: solida.**

**S11 — «Senza radio sopra casa».** *Che cosa*: il passaggio sulla pista dondolando le ali (di notte con le luci) come
segnale di **radio in avaria** al rientro alla base: la torre risponde con le luci di pista. È l'unico uso «fra amici»
del dondolio che abbia una traccia, e **debole**. **Solidità: bassa** (un estratto di forum). **Lavoro: basso.
Coerenza: plausibile, da dichiarare.**

### Tabella finale

| # | Nome | Tipo | Solidità storica | Lavoro | Che cosa corregge | Coerenza |
|---|---|---|---|---|---|---|
| S1 | Lo scambio del Patto | sequenza | alta (norma RDT 1982) | medio | dal permesso ai razzi senza gesti | solida |
| S2 | Capito, eseguo | regola | alta | basso | i tre numeri del rollio e il 70% | solida |
| S5 | La raffica che non si vede | regola | alta | basso | «razzi» come primo avviso dei caccia | solida |
| S6 | Sinistra, sopra, davanti | regola | alta | basso | posto del capo e del gregario | solida |
| S10 | Il verbale | debriefing | alta | basso | — | solida |
| S4 | Visto e capito | regola | alta | medio | il dado fisso | solida |
| S8 | Sul canale di soccorso | radio | alta / media | basso | — | solida |
| S3 | Non posso, emergenza | risposte | alta la tavola | basso | — | plausibile |
| S7 | La NATO guarda e chiama | sequenza | media | medio | la NATO senza gesti | plausibile |
| S9 | Il caso inverso | missione | media | medio | — | plausibile |
| S11 | Senza radio sopra casa | segnale | bassa | basso | — | plausibile, dichiarata |

---

## 9. Dove il desiderio non è sostenuto dai dati

- **Un segno di riconoscimento fatto con le ali**, fra aerei dello stesso lato, nel 1986: nessuna fonte. Se il gioco lo
  vuole tenere, è invenzione e va detto com'è detto oggi.
- **Caccia NATO che fanno i gesti dell'ICAO a un aereo del Patto**: nessun caso. S7 lo propone lo stesso, dichiarandolo.
- **«Mostrare le armi», la pancia, il taglio di rotta come gesti convenuti**: voce.
- **Razzi luminosi dell'intercettore** come segnale: non nel 1986, in nessuna tavola.
- **Una NATO che costringe a terra o spara un avvertimento sopra la RFT**: nessuna fonte, né in un senso né nell'altro.
- **La serie 4 («campo inadatto») e la serie 5 usate davvero**: nessun caso trovato in quarant'anni. Esistono sulla
  carta; il solo gesto simile, la riattaccata del 1958, fu preso per un rifiuto.

---

## 10. Domande aperte

1. **Il testo della 7ª edizione dell'Annesso 2** (1981, con gli emendamenti 24–26) e dell'8ª (1986): le tavole parola
   per parola; l'Attachment A com'era (fasi, 300 m, traccianti); le frasi dell'intercettore prima e dopo
   l'emendamento 26; il contenuto degli emendamenti 19 e 23.
2. **Doc 9433, 1ª edizione (1984)**. Emendamenti agli Annessi 6 e 10 dopo il 1983.
3. **Rapporti ICAO sul KAL 007 (1983 e 1993)** in originale: che cosa dicono dei segnali e delle procedure sovietiche
   pubblicate.
4. **URSS**: art. 36 della legge sul confine del 1982; Codice dell'aria del 1983; la tavola dei segnali nell'AIP degli
   anni '80; l'ordine dopo il KAL 007 e quello dopo Rust; se le radio dei caccia lavorassero su 121,5; i traccianti
   nelle dotazioni del turno d'allarme.
5. **NVA**: i regolamenti del turno d'allarme su costrizione all'atterraggio, colpi d'avvertimento e razzi; il §8
   dell'ordinanza del 25/3/1982 e l'allegato del 1963; che cosa doveva riferire il pilota.
6. **NATO sopra la RFT**: regole d'ingaggio di pace; limiti dell'ADIZ; «Brass Monkey» parola per parola; che cosa
   fecero i caccia nei 17 sconfinamenti del 1984–85; come si accostavano Battle Flight e Zulu sopra la terra. Libri da
   aprire: Gledhill, *Phantom in the Cold War*; Pike, *Phantom Boys* e *Lightning Boys*; Davies e Dildy, *F-15 Eagle
   Engaged*; i due articoli del 2021 del comando aereo alleato sulla polizia dell'aria in Germania.
7. **STANAG 3379 e AFR 60-15** nelle edizioni degli anni '80: i segnali a vista fra aerei NATO senza radio.
8. **«Я свой самолёт»** e la procedura sovietica d'avaria radio nei regolamenti degli anni '70–'80.
9. **Accordo USA–URSS sulle attività militari pericolose (12/6/1989)**: ha frequenze e segnali a vista concordati; è
   posteriore al 1986, ma direbbe che cosa le due parti ritenevano mancasse. Testo non letto.
10. **Ricerche non fatte** per il limite d'uso: Finlandia e Danimarca; casi polacchi e ungheresi; C-130 del 1958;
    incontri con RC-135 e Nimrod; disertori del 1986–87; i rapporti dell'MfS del 1983 in originale (ripresi dal 23).

---

## 11. Fonti

**(L)** letta, **(S)** solo estratto. Le voci di Wikipedia valgono **[M]** e rimandano alle proprie fonti. Lette
attraverso sottosessioni di ricerca e uno strumento che riassume, salvo le prime quattro.

### 11.1 Lette

| Sigla | Che cos'è | Indirizzo |
|---|---|---|
| `[A2-90]` | ICAO, Annesso 2, 9ª ed. (1990), con emendamenti fino al 35: Tavola A, §3.8, Appendix 1 §2, Appendix 2, Attachment A. **Copia integrale** | https://law.resource.org/pub/us/cfr/ibr/004/icao.annex.2.1990.pdf |
| `[AIM-86]` | FAA, *Airman's Information Manual*, fascicoli del 16/1, 28/8 e 18/12/1986, §431–432. **Copia integrale (OCR)** | https://archive.org/details/micro_IA41152661_0299 |
| `[D9433]` | ICAO, Doc 9433, *Manual concerning Interception of Civil Aircraft*, 2ª ed. 1990 (ristampa con aggiunte). **Copia integrale** | https://www.wing.com.ua/images/stories/library/ovd/9433.pdf |
| `[GBL-82]` | *Gesetzblatt der DDR* I, 1982, n. 11: Grenzgesetz §17 e §28 (pp. 200–201); ordinanza del 25/3/1982, §44 (p. 215) e Allegato 1 coi segnali (pp. 216–217). **Pagine in immagine** | https://www.gvoon.de/art/dokumente/1982/gesetzblatt-gbl-ddr-teil-1-1982/pdf/gesetzblatt-gbl-ddr-teil-1-1982-seite_216.pdf (e `…seite_200`, `_201`, `_215`, `_217`) |
| `[GBL-63]` | *Gesetzblatt der DDR* II, 1963, p. 580 | https://gvoon.de/art/dokumente/1963/gesetzblatt-gbl-ddr-teil-2-1963/pdf/gesetzblatt-gbl-ddr-teil-2-1963-seite_580.pdf |
| `[NJ-84]` | R. Müller, in *Neue Justiz* 9/1984, pp. 350–351 | https://www.gvoon.de/art/dokumente/1984/zeitschrift-neue-justiz-nj-ddr-1984/pdf/zeitschrift-neue-justiz-nj-ddr-1984-seite_350.pdf |
| `[IFATCA-87]` | IFATCA, WP 60/1987, aspetti di controllo dell'intercettazione di aerei civili | https://ifatca.wiki/kb/wp-1987-60/ |
| `[NPP-85]` | Regolamento dei voli dell'aviazione civile dell'URSS, 1985 (§9.3, §9.5.12) | https://meganorm.ru/Data2/1/4293833/4293833016.htm |
| `[RF-138]` | Regole federali russe del 2010, allegato sui segnali (**non d'epoca**) | https://www.consultant.ru/document/cons_doc_LAW_98957/1f3e6a1c80cdac4234cd2c26f6c3d58fa493288e/ |
| `[LA-QRA]` | B. Carroll, «Northern QRA – The Bear Hunt», Lightning Association | https://www.lightningassociation.co.uk/northern-qra |
| `[SSAA]` | J. Forbes, «Phantom QRA in the Seventies and Eighties» | https://www.aircrew-saltire.org/lib125.html |
| `[1945-W]` | Racconto di A. Winkles (da Pike, *Phantom Boys*), 14/7/1987 | https://www.19fortyfive.com/2026/09/royal-air-force-f-4-phantom-pilot-recalls-shadowing-two-soviet-tu-95-bears-over-france-because-french-fighters-were-grounded-for-bastille-day-celebrations/ |
| `[HK-BF]` | I. Black su Battle Flight, 2020 | https://hushkit.net/2020/11/27/battle-flight-phantoms-of-raf-germany/ |
| `[AV-BR]` `[AV-GIUK]` `[AV-F4]` | The Aviationist: Sihler (1973–74); Kline (dal 1985); F-4 della US Navy | https://theaviationist.com/2017/12/09/barrel-rolls-around-tu-95s-story/ ; https://theaviationist.com/2014/08/04/russian-bears-at-giuk-gap/ ; https://theaviationist.com/2014/08/11/f-4-interceptions-explained/ |
| `[ASF-BEAR]` `[ASF-SR]` `[ASF-007]` | Air & Space Forces Magazine: i Bear; l'SR-71 del 1987; il KAL 007 | https://www.airandspaceforces.com/article/intercepting-the-bear/ ; https://www.airandspaceforces.com/article/saving-a-blackbird/ ; https://www.airandspaceforces.com/article/0113korean/ |
| `[AV-SR]` | The Aviationist, l'SR-71 e i Viggen, 29/6/1987 | https://theaviationist.com/2018/11/29/that-time-a-crippled-sr-71-blackbird-was-intercepted-by-four-swedish-viggens-after-violating-swedens-airspace/ |
| `[AV-M23]` | The Aviationist, il MiG-23 del 4/7/1989 (due articoli) | https://theaviationist.com/2012/10/03/mig23-belgium ; https://theaviationist.com/2026/09/29/phantom-flogger-mig-23-crossed-into-nato-airspace/ |
| `[TI-M23]` | TechInsider, lo stesso dal lato sovietico | https://www.techinsider.ru/history/9348-russkiy-rust-bespilotnik-po-sovetski/ |
| `[TU-NO]` | Tu.no, P. E. Solli sulle intercettazioni norvegesi | https://www.tu.no/artikler/jagerfly-avskjaeringer-i-nord-den-farligste-perioden-var-da-aktiviteten-var-lavest/515004 |
| `[F11]` | Storia interna della ricognizione svedese (F 11) | https://www.f11museum.se/spaning/overall/pdf/spaningsflygets_underrattelseinhamtning_under_kalla_kriget.pdf |
| `[GRAMS]` `[EO-P3]` | Su-27 e P-3B, 13/9/1987 | https://gramsluftfartsblogg.blogspot.com/2014/06/nato-og-su-27-flanker.html ; https://easternorbat.com/html/p-3_orion_accident_eng.html |
| `[RG-P3]` `[RG-CL44]` | Rossijskaja Gazeta: P-3 (2020); CL-44 (2019) | https://rg.ru/2020/09/13/isportil-utrenniuiu-pochtu-kak-su-27-chut-ne-sbil-norvezhskij-orion.html ; https://rg.ru/2019/07/18/reaktivnyj-taran-kak-su-15-sbil-samolet-narushitel-s-voennym-gruzom.html |
| `[CSM-84b]` | Christian Science Monitor, 10/9/1984, Su-15 e charter | https://proof.csmonitor.com/1984/0910/091034.html |
| `[16VA-PAU]` `[16VA-MI24]` | 16va.be: Paulus, 1958; i Mi-24 al confine | https://16va.be/paulus_eng.html ; https://16va.be/4.2_les_mi-24_part2_eng.html |
| `[EO-902]` `[HN-902]` `[NG-902]` `[ENW-902]` | KAL 902: easternorbat; HistoryNet; Novaja Gazeta 2018; Wikipedia | https://easternorbat.com/html/kal_flight_902_incident_eng.html ; https://historynet.com/kal-902-is-down-when-the-soviets-attacked-an-airliner/ ; https://novayagazeta.ru/articles/2018/07/22/77251-tsel-zahvatil-puskayu-raketu ; https://en.wikipedia.org/wiki/Korean_Air_Lines_Flight_902 |
| `[ACIG]` `[KH]` `[CSM-93]` `[ENW-007]` | KAL 007: ACIG (dal NYT 1996); Korea Herald (ICAO 1993 in citazione); Oberg 1993; Wikipedia | https://acig.org/artman/publish/article_300.shtml ; https://www.koreaherald.com/article/3162458 ; https://www.csmonitor.com/1993/0908/08191.html ; https://en.wikipedia.org/wiki/Korean_Air_Lines_Flight_007 |
| `[WP-T39]` `[VST]` | T-39 (Wikipedia); RB-66 (Volksstimme, testimone Huse) | https://en.wikipedia.org/wiki/1964_T-39_shootdown_incident ; https://www.volksstimme.de/sachsen-anhalt/abschuss-uber-der-altmark-594721 |
| `[WH]` | War History, casi sovietici 1973–76 | https://warhistory.org/2016/06/15/18119/ |
| `[DENIK]` | Deník.cz, Cobra e L-39, 28/9/1985 | https://www.denik.cz/historie/letecka-nehoda-vrtulnik-sumava-1985-studena-valka.html |
| `[WP-RUST]` `[BG-R]` | Rust: Wikipedia; gen. Tsarkov | https://en.wikipedia.org/wiki/Mathias_Rust ; https://m.business-gazeta.ru/article/551779 |
| `[VM]` | Večernjaja Moskva, sul divieto dopo il 1983 (vaga) | https://vm.ru/society/351349-ogon-na-porazhenie-v-kakih-sluchayah-voennye-mogut-sbit-grazhdanskij-samolet/amp |
| `[UPI-86]` | UPI, 19/8/1986, la fuga in aereo agricolo | https://www.upi.com/Archives/1986/08/19/East-German-flees-in-crop-duster/7868524808000/ |

### 11.2 Solo dagli estratti di ricerca

| Sigla | Che cos'è | Indirizzo |
|---|---|---|
| `[AC-DE]` | Comando aereo alleato, 2021, la Germania caso speciale della polizia dell'aria | https://ac.nato.int/archive/2021/germany-as-a-special-case-in-the-history-of-nato-air-policing-.aspx |
| `[TWZ-BZ]` | TWZ, un pilota canadese sulla zona cuscinetto | https://www.twz.com/air/hornet-pilots-cold-war-mission-left-him-in-the-buffer-zone-between-east-and-west |
| `[NYT-85]` | Ritaglio del 1985 nell'archivio CIA: 17 sconfinamenti in sei mesi | https://www.cia.gov/readingroom/print/1886856 |
| — | Art. 3 bis in vigore dal 1/10/1998 (ICAO, Doc 10075) | https://www.icao.int/sites/default/files/2025-04/10075_en.pdf |
| — | Riassunto australiano del 1984 del rapporto ICAO sul KAL 007 | https://www.austlii.edu.au/au/journals/AUIntLawNews/1984/32.pdf |
| — | Legge sovietica sul confine, 1982, in *International Legal Materials* | https://cambridge.org/core/journals/international-legal-materials/article/abs/union-of-soviet-socialist-republics-law-on-the-state-boundary-of-the-ussr/704533BB403CD0E290EA2B6922C3968A |
| — | IKFN svedese, 1982:756 | https://lagen.nu/1982:756 |
| — | Anderson, Phantom di notte sotto il Bear (podcast) | https://fyyd.de/episode/29020 |
| — | Brettingen, 331 skv. | https://www.klikk.no/historie/jagerflyberedskapen-pa-bodo-hovedflystasjon-6984465 |
| — | Su-15 caduto il 7/7/1985 | https://asn.flightsafety.org/wikibase/90040 |
| — | Forum: avaria radio nell'aviazione sovietica | https://forum.dcs.world/topic/23223-radioperegovory/ |
| — | STANAG 3379; AFPAM 11-205 (2018); regolamento britannico RA 2350 | https://standards.globalspec.com/std/631572/stanag-3379 ; https://static.e-publishing.af.mil/production/1/af_a3/publication/afpam11-205/afpam11-205.pdf ; https://assets.publishing.service.gov.uk/media/69cb89d4b66990e31f67ea17/RA2350_Issue_6.pdf |
| — | Accordo USA–URSS del 12/6/1989 (scansione, non letta) | https://treaties.un.org/doc/Publication/UNTS/Volume%201566/volume-1566-I-27309-English.pdf |
| — | Rust, la frase «no sign, no signal» (Air & Space, pagina non leggibile); C-47 greco 1970; RB-47 1960 (intervista Polyakov 1995) | estratti senza indirizzo stabile |

### 11.3 Cercate e non raggiunte o non trovate

Annesso 2, 7ª e 8ª edizione; Doc 9433, 1ª edizione; rapporti ICAO sul KAL 007 in originale; AIP dell'URSS; art. 36 della
legge sovietica del 1982; regolamenti NVA del turno d'allarme; regole d'ingaggio NATO di pace; STANAG 3379 e AFR 60-15
d'epoca; AIM 1987–90; i due articoli del comando aereo alleato; PPRuNe; tesi McGill sull'emendamento 27; NYT 1996 e
Izvestija 1991 su Osipovich; i rapporti dell'MfS del 1983.

### 11.4 Affermazioni che poggiano su una fonte sola o debole

- La tavola sovietica «conforme all'ICAO»: un riassunto del 1984, letto solo in estratto, più l'analogia con la RDT.
- Le Alarmrotten tedesche escluse dalla polizia dell'aria: un articolo NATO del 2021, solo estratto; concorda col 23.
- Zona cuscinetto attiva solo sopra 1500 piedi: un testimone, solo estratto.
- I traccianti «prescritti ma non disponibili» nel 1983: Oberg.
- RB-47: il dondolio e l'ordine di non seguire: un'intervista del 1995, solo estratto.
- La procedura sovietica d'avaria radio: un forum.
- KAL 902: il lato del caccia e le luci accese dipendono da versioni opposte; nessuna è verificabile.

### 11.5 Dossier del progetto

`[D13]` §8 · `[D14]` §1.6 · `[D23]` §1.6, §3.8–§3.15, §4.3–§4.8, §6.9 · `[D26]` §3–§4 · `[D32]` §6–§7 · `[D36]` §2, §8.
