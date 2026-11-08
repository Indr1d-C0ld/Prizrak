# Progetto: il mondo vivo

*Del 6/11/2026; le decisioni prese stanno al §8. Dati: dossier 23 (traffico, radio, sensori, disturbo) e 24 (pancia, eiezione, aereo segreto). Quando dico STIMA o PROPOSTA, è una scelta di progetto e non un fatto.*

## 1. Che cosa vogliamo

Il mondo del Prizrak è **Guerra fredda**: esiste, va avanti da solo, e non sa niente di noi. La missione riesce se l'obiettivo è raggiunto e **nessuno può dire che siamo stati noi**. L'escalation è il fallimento da evitare. Ogni persona e mezzo ha un ruolo, sa solo ciò che può sapere, agisce secondo la sua natura, e a volte sbaglia.

Tre conseguenze sul motore:

- **Niente eventi messi per sorprendere:** catene di cause. Il caccia decolla perché un ufficiale lo ha ordinato, perché un CRC ha una traccia che non correla, perché tu sei passato lì.
- **Ognuno ha il suo sapere.** Le informazioni viaggiano per radio e telefono, con ritardi ed errori. La negabilità nasce da qui, non da un contatore.
- **Tutto deterministico:** stesso seme e stessi comandi, stesso mondo. Niente modelli linguistici: regole, dottrine e stati dentro il motore. I replay restano esatti.

## 2. Da dove si parte

Letto nel codice il 6/11/2026:

- **Nel cielo c'è un aereo solo.** `DifesaAerea::passo` riceve un solo `BersaglioRadar`. Non esiste un quadro radar con più tracce, né una correlazione coi piani di volo.
- **Il traffico oggi** è una legge del tempo sulle strade (`Popolamento::veicoli_del_pezzo`): bella e senza stato, ma senza mente.
- **Il catalogo** ha 197 velivoli con massa e volume; `Aereo` è il modello di volo del solo Prizrak.

**Costi misurati** su questa macchina (compilazione -O2):

| Che cosa | Costo | Su 200 aerei a 60 Hz |
|---|---|---|
| `Aereo::passo`, 6 gradi di libertà | 4,15 µs a passo | **5% di un passo da 16,7 ms** |
| Posizione da legge del tempo, con quota | 0,05 µs | trascurabile |
| `Radar::linea_di_vista` su 60 km | 36 µs | il vero costo: 600 al secondo fanno il 2% |

**Quindi il limite non è il volo.** Cento o duecento aerei in volo nel teatro (STIMA dal dossier 23 §2.6) stanno comodi. Il costo da tenere d'occhio è il prodotto radar × aerei, e il disegno.

## 3. L'architettura

Quattro strati, ognuno provabile da solo.

### 3.1 Il calendario

All'inizio del teatro, da seme, data e stato: **il piano di ogni velivolo**, tratta per tratta. Coda fissa; l'arrivo di una tratta è nella partenza della seguente, con lo scalo minimo del tipo; il ritardo si propaga e in parte si assorbe (dossier 23 §8.4). Tipi di volo: linea, charter, cargo, posta notturna, addestramento, ricognizione, AWACS, trasferimento, QRA di turno. Un aereo esiste perché ha un orario. Il calendario **non va sul nastro**: si rigenera dal seme.

### 3.2 I voli

- **Sul piano:** posizione calcolata dal piano in ogni istante, senza stato. Così chi è lontano costa niente, e se ci arrivi è dove deve essere.
- **Attivo:** cinematica con fasi vere: rullaggio, salita, crociera, discesa, attesa, avvicinamento. Passa qui se è vicino a qualcuno che conta o se qualcosa ha cambiato il suo piano.
- **Pieno:** 6 gradi di libertà col suo pilota IA, se è vicino al giocatore o in manovra. Il costo lo consente.

Il passaggio fra i livelli non deve mai contraddire quel che si è visto: è una prova automatica.

**Stato alla 0.52:** i tre livelli ci sono. Sul piano chi è lontano, con rullaggio, attesa, pile, riattaccate, imprevisti e deviazioni. Attivo sotto i 40 km dal Prizrak, pieno sotto gli 8 km, con la reazione di chi ti vede (`app/voli_vivi.*`). Le prove controllano che il passaggio non contraddica quel che si è visto. I dati del livello pieno sono stime.

### 3.3 Le menti

Ogni equipaggio, controllore, operatore radar, ufficiale di turno è un **agente**: ruolo, compito, sapere, stato (stanchezza, carico di lavoro), regole della sua dottrina, e un generatore di numeri suo, per restare deterministico. Reti: settori ATC, CRC, SOC, 4ATAF; dall'altra parte GCI, posti comando, Wünsdorf. Comunicano con **messaggi su canali** (radio, linea a terra), con ritardo e possibilità di errore.

Il `DifesaAerea` di oggi si scompone: ogni radar produce **tracce**; un centro le correla coi piani di volo; quel che non correla è un problema, per chi se ne accorge. **Il Prizrak può nascondersi nel traffico per davvero**, perché nessuno ha un cursore su di lui.

Si riempie per famiglie: traffico civile e controllori; NATO; Patto di Varsavia, che **non sa nemmeno che il Prizrak esiste**; mezzi a terra e persone.

**Un aereo civile può finire in mezzo a un attacco** (scelta dell'utente del 6/11/2026): quando la sorveglianza a terra e i suoi missili saranno completi, un missile o un razzo a ricerca può colpirne uno per errore, se la traccia è sbagliata o il cercatore prende il bersaglio più grosso. Non è uno scenario scritto: è un esito possibile del sistema, e va pesato nelle prove e nell'escalation (§3.4). Da fare dopo il nodo 53, quando ci sono le catene di tutte e due le parti.

### 3.4 Le prove e l'escalation

*Fatto nel nodo 54: `app/prove.*`, quattro valori, sequenze per livello, tensione che persiste. Si paga dal nodo 55: missioni di pace, soglia di guerra.*

Ogni fatto del mondo ha quattro valori separati (dossier 23 §8.1): **rilevato, correlato, attribuito, intenzione**. L'escalation la decide chi ha le prove, in giorni, non il simulatore in tempo reale. Ognuno può tacere se rivelare i suoi sensori costa di più. Il caso peggiore non è l'abbattimento ma **lasciare un pezzo o qualcuno** (dossier 24 §C). Il caso più bello: nessuno ti accusa, ma un caccia decollato per colpa tua ha un incidente.

## 4. Radio

*Fatto nel nodo 52: testo, borbottio e ascolto. Mancano le voci vere, i militari (nodo 53), il goniometro e la possibilità di rispondere a parole.* Generate dagli eventi, non da una lista di frasi: chi parla è un agente vero che sta facendo quella cosa. Canale AM, uno alla volta, le doppie trasmissioni fanno un fischio. Ritmo, read-back ed errori dai rapporti FAA (dossier 23 §5.8–5.9).

**Il Prizrak ascolta**: basso sente i piloti e non la torre, ma dal read-back capisce l'ordine (§5.11). L'allarme non si sente come «scramble»: se ne sentono gli effetti, come deviazioni e chiamate su 121,5 (§8.3). Rispondere emette e identifica.

Tutte le voci in italiano, come da scelta del 30/10/2026. Le frequenze e le aerovie del 1986 non si sono trovate tutte: si usa un piano a partire da quelle del 1968–75, dichiarato tale.

## 5. Sensori, vista, disturbo

- **Vista:** nessun TCAS nel 1986. Di notte un aereo scuro si vede a poche centinaia di metri (estrapolazione [B]), le luci di un 737 a 10–40 km. Scia e collisione vere (§6.8–6.12).
- **Radar civili:** primario sullo schermo o no è il conflitto aperto più pesante (C1): da decidere con una stima dichiarata.
- **SPO-15:** di un aereo di linea sente solo il radar meteo.
- **Disturbo:** Geran' e Gardeniya non toccano la VHF civile. Emettere rivela chi emette, e colpire un canale di sicurezza civile porta ai governi in pochi giorni (Berlino 1962).
- **Dietro un aereo di linea:** nessun precedente verificato, fisica plausibile entro 400–800 m, con la scia come costo. Si può fare, a rischio tuo.

## 6. Pancia ed eiezione

Dal dossier 24, Parte P. Prima il carrello e l'atterraggio, poi: finestra di contatto a classi, attrito per suolo, quattro cause di morte (rateo, ostacolo, ala a terra, fuoco), solco, polvere e scintille; scarico del carburante; sequenza K-36 con esito calcolato su quota, rateo, assetto, velocità. Poi la ricerca del rottame e del pilota, che entra nella scala delle prove. Dipende dal blocco solo per il getto d'emergenza.

**Getto del carico prima della pancia** (richiesta dell'utente del 6/11/2026): come misura estrema, insieme allo scarico del carburante, si sganciano a peso morto, disarmate, le bombe nelle baie. Serve: baie apribili in quelle condizioni (con l'idraulica persa?), massa che scende e pancia libera da ciò che esploderebbe o sfonderebbe. **Una bomba sovietica intatta in un campo è una prova**, quindi entra nella scala del §3.4. Il comando GETTO è già sul pannello, a strisce gialle e nere, non collegato: aspetta il lavoro su carico e sgancio, che è fermo.

## 6.1 Aerofreno, decollo, atterraggio

*Richiesta dell'utente del 6/11/2026, da progettare prima del nodo 56; serve una ricerca (dossier 25).*

- **Aerofreno:** un pannello a comando idraulico sul dorso, dietro la cabina e verso la coda. Da progettare in modo fisicamente coerente: resistenza aggiunta, momento di beccheggio, limite di velocità e forza dell'attuatore, tempo di apertura, dipendenza dall'idraulica, guasti, **firma radar che sale a pannello aperto**, modello e vista esterna. Il tasto 2 sulla manetta e la voce FRENO AER. di oggi, non collegati, diventano veri.
- **Carrello e freni:** comandi per estrarlo e metterlo in sede, con la leva sul pannello già presente e un tasto; tempi, spie, limite di velocità, resistenza che il volo sente, guasti. **Un carrello guasto mentre è estratto cambia l'aerodinamica:** una gamba fuori sola dà resistenza asimmetrica, imbardata e problemi di stabilità. **Freni alle ruote**, da assegnare a tasto e pulsante: nei dati della pista, con surriscaldamento, attrito secondo il fondo, e frenata differenziale se la ricerca la conferma.
- **Flap:** veri, gestiti dal pilota, con le loro velocità limite e i loro tempi, e danneggiabili con le loro conseguenze (scelta dell'utente del 6/11/2026). Scioglie il punto aperto del dossier 25 §P9: il modello di oggi non ha flap, e senza non regge i numeri di decollo del dossier 09. I valori si rifanno con i flap in configurazione.
- **Decollo:** dalla sua base, con la torre: chiamata, rullaggio, autorizzazione, decollo, in italiano e dagli stessi agenti del §3.3. Rullaggio, corsa, rotazione, carrello.
- **Lista di controllo:** un blocco appunti da spuntare in cabina prima del rullaggio e del decollo, nello stile grafico del gioco; dopo, altre liste per atterraggio ed emergenze. Saltare una voce ha le sue conseguenze.
- **Atterraggio:** finestre di rientro, guida su HUD di tipo pseudo-ILS con deviazioni verticale e laterale, sistema sovietico vero (RSBN/PRMG) da verificare nel dossier; pista, flare, frenata, paracadute freno, carrello coi suoi limiti.

Si legge insieme al §6 (pancia ed eiezione), e usa quanto c'è già per le fasi attive del nodo 51.

## 7. In che ordine

| Nodo | Che cosa | Come si prova |
|---|---|---|
| 48 | **Calendario e voli sul piano:** aerei veri nel cielo, con luci e modelli; aeroporti con movimenti | Un giorno intero generato: orari coerenti, scali, stesso seme stesso giorno, conteggi sopra Fulda dal §2.6 |
| 49 | **Tracce e quadro radar:** più bersagli, correlazione, il Prizrak fra gli altri | L'impronta cambia: dichiarato. Costo misurato con 200 aerei |
| 50 | **Chi guarda il quadro:** il primo agente, il controllore; falsi allarmi, scambi di traccia, transponder guasti; radar e centri della RDT e sovietici | Statistiche del §6.7 del dossier 23; la catena non si aggancia a un eco falso |
| 51 | **Fasi attive:** rullaggio, decollo, attesa, ILS, imprevisti, guasti e sinistri, separazioni; collisione e scia con il Prizrak | Catene: un guasto cambia il piano e le rotazioni dopo |
| 52 | **Radio** | Ogni frase viene da un evento vero; ascolto per linea di vista |
| 53 | **Militari in pace:** bassa quota, QRA, scramble, scorte, il turno sovietico | I casi storici del §4 rifatti come prova: stessa sequenza, stessi tempi |
| 54 | **Prove ed escalation:** quattro valori, dopo-missione | Sequenza di eventi attesa per ogni livello |
| 55 | **Riallineamento del gioco:** scheda, missioni, campagna; il cielo non si chiude più alla prima sortita, ma secondo lo stato del mondo | Le missioni di pace, da decidere al §8 |
| 56 | **Flap, aerofreno e carrello in volo:** forze per gamba e per pannello, limiti, guasti, firma | Fatto, §P8 del dossier 25 |
| 57 | **La base e l'autenticazione:** Oggetto «Sosna», carta di missione, vie sicure, blocco | Fatto, dossier 26 |
| 58 | **Massa, struttura, danno e preset del volo.** Il fulcro: integrità strutturale, sovraccarichi e fatica; un motore di danno avanzatissimo, con perdita di parti, liquidi, cedimenti strutturali e tutto ciò che ne consegue, coerente con forze e sistemi, con cedimenti a stadi progressivi, dinamici e probabilistici secondo tutte le variabili raccolte; realistico di serie, preset e regolazione fine nelle opzioni avanzate, senza frustrazione | Dossier da scrivere con documentazione accademica. Probabilmente più di un nodo |
| 59 | **A terra:** suolo, ruote, sterzo, freni, decollo con la torre dalla Sosna, liste sul blocco; il casco e la visiera (dossier 28) | Fatto, §P8.9 del dossier 25: più lungo del dossier del 10–18%, dichiarato |
| 60 | **Atterraggio** con guida su HUD, paracadute, korobochka; anche altrove, con l'autorizzazione via radio o su pista improvvisata | Fatto, §P6 del dossier 25. Le altre piste e le luci nel nodo 66 |
| 61 | **Pancia ed eiezione** | Fatto, dossier 24. Ammaraggio e ricerca nel nodo 66 |
| 62 | **Il suono:** 35 suoni a 44,1 kHz, stereo dove la sorgente lo è, livelli uniformi, anelli incrociati, limitatore (`tools/suoni/prepara.py`), posto, distanza e ritardo del suono, cabina che si mangia gli alti, rotolamento, gomme, vela, marker, eiezione, tuono, boom, chi passa vicino | Fatto, ma non ascoltato. Sorgenti: anteprime alte di Freesound (gli originali chiedono un accesso); licenze rilette dalla pagina. Registro in `docs/ricerca/suoni_registro_licenze.tsv`. Restano originali veri, voci radio, treni, cani, porti e il mondo più largo |
| 63 | **La musica e le voci della radio (fatto, 0.67.0):** sei brani nostri in minore, su MT-32 e su Sound Blaster, scelti dalla situazione, disattivabili da opzioni e con Alt+M; voci Piper per lingua (russo i nostri, tedesco i civili dell'est, inglese all'ovest), parola per parola, striscia in italiano | Nessuno ha ascoltato. Il russo è da far rileggere |
| 64 | **Partita veloce ed editor (fatto, 0.69.0).** Missione da un seme e un codice, sui bersagli veri del teatro; editor sulla carta di lavoro: punti, ora, situazione, partenza, difese, finestra, verifica di carburante e confine, salvataggio in una cartella propria | Dalla 0.70: bersaglio, forze (difese e tensione), meteo, testo dell'ordine, scambio per appunti e file trascinati, nastri con la loro missione. Restano i pacchetti di più missioni |
| 64 bis | **Intro e video promozionale (fatto, 0.68.0; richiesta dell'utente del 7/11/2026).** L'intro all'avvio, girata dal motore, drammatica, saltabile; il video promozionale con ogni aspetto e un riquadro in inglese, col tema | Nessuno l'ha visto in movimento sullo schermo vero né sentito |
| 65 | **L'immagine (fatto, 0.65.0; richiesta dell'utente del 7/11/2026).** Di serie niente scalettatura, tenendo i 640×480, la palette e il retino: la linea vera dietro ogni gradino, ridisegnata a risoluzione più alta (MMPX e FXAA provati sulla carta e scartati, perché lasciano i gradini lunghi). Scheda IMMAGINE delle opzioni: bordi lisci o anni 90; monitor VGA e SVGA, TV da cavo e d'antenna, fosfori verdi e ambra; a mano righe, maschera, curvatura, bagliore, persistenza, sbavatura, convergenza, vignetta, rumore, instabilità. Non tocca simulazione, impronta né nastri. | Scarto dalla linea vera misurato; immagini a confronto; testo e HUD ancora leggibili |
| 65 bis | **La carta da stampare (fatto, 0.65.0; richiesta dell'utente del 7/11/2026).** Tutto il teatro a 1:500 000 in `extra/carta`: A0, sei A3 da unire, un A3 unico, coi dati, i segni e il carattere del gioco, generata da `tools/carta/stampa.py`. | Guardata nei PDF a video; non ancora stampata |
| 66 | **Piste, luci, ammaraggio, ricerca (richiesta dell'utente del 7/11/2026).** Tutte le 43 piste spianate, nastri vecchi sul terreno di allora; luci di pista di notte, la Sosna solo con la guida; ammaraggio del dossier 24 §P2; chi arriva dopo la caduta, §P6 | Fatto, 0.66.0. Resta: il soccorso solo da vedere non è nei radar; missione di comando sul proprio rottame |
| 70 | **Nubi, tempo e radar insieme; il punto U di «Porta aperta» (richieste dell'utente dell'8/11/2026).** Cumuli col volume, strati a onde, cirri a fili, il cumulonembo nel punto della cella del radar meteo, la pioggia sotto la base dallo stesso campo del radar; DETTAGLIO DELLE NUBI in OPZIONI. Il punto U spostato al di qua del confine, i nastri di prima col punto vecchio. L'editor col bersaglio, le forze, il meteo, il testo e lo scambio; i nastri portano la missione. Ruote sulla pista (gamba del dossier, stelo che si schiaccia) e oggetti a terra sul suolo disegnato | Prova: torre davanti e non alle spalle, velo solo dove piove; impronta nuova del pilota di prova |
| 72 | **L'E-3 e gli esercizi di tutto il gioco (fatto, 0.72.0; richiesta dell'utente dell'8/11/2026).** L'E-3 col suo radar: in pace sull'aereo del calendario, dall'allerta e in guerra su orbite proprie; banda S che la Beryoza non sente, notch al traverso, traccia al quadro NATO e al centro della difesa, orbite sulle carte, esposizione nel debriefing. Dieci esercizi in più: navigazione e FIX, radiofaro, SAU sul suolo, silenzio, torretta, di traverso all'E-3, rientro nel corridoio, un motore solo, temporali, poligono | Le orbite vere del 1986 non si sono trovate: proposta. I SAM sovietici e della RDT restano fermi per scelta dell'utente; il video non si rigira per ora. Nessuno ha volato gli esercizi nuovi a mano |
| 71 | **Addestramento e volo libero (fatto, 0.71.0).** Gli esercizi numerati a fasi, col voto da 2 a 5 dalle soglie di ogni misura: il circuito (korobochka del dossier 25), il pilotaggio in zona, la rotta a bassa quota a tempo, l'avvicinamento nelle nubi, il circuito di notte; la striscia del compito in volo, la scheda nel debriefing. Il volo libero con partenza, ora e meteo. Non sono sortite: il teatro non cambia | Le soglie sono proposta di gioco; nessuno ha volato gli esercizi a mano. Restano la carriera, il direttore dei voli che parla, il rifornimento in volo |

Ogni nodo: prove, manuale, commit a richiesta dell'utente.

**Limite onesto:** «ai massimi livelli per ogni persona e mezzo» non arriva in un colpo solo. L'architettura sì; il riempimento è per famiglie e continuerà a lungo. Il dato più debole su cui ci si appoggia è il lato sovietico nel 1986, e il ritardo fra controllore e CRC.

## 8. Decisioni

Prese con l'utente il 6/11/2026:

1. **La guerra nel gioco:** le missioni normali sono di pace e tensione; la campagna è una serie di operazioni in Guerra fredda, con tensione e prove che persistono; la guerra aperta è **l'esito peggiore**, e «Porta aperta» resta come scenario «se salta tutto», non come partenza.
2. **Radio:** prima una striscia di testo in italiano con tono e fruscio, poi le voci.
3. **Dati mancanti del 1986:** aerovie, frequenze e settori **ricostruiti** da quelli veri del 1968–75, dichiarati tali.
4. **Disturbo alle radio civili:** il Prizrak di serie non può; per certe missioni un **contenitore speciale**, dichiarato inventato, con le conseguenze politiche del caso.

Confermate dall'utente il 7/11/2026:

5. **I nostri.** *Cambiata il 7/11/2026, dopo una prima conferma contraria:* la difesa sovietica e della RDT è avvisata della sortita, non dei dettagli. Corridoi di sortita, vie sicure, e a richiesta un codice di missione e uno d'emergenza: dossier 26. Chi non risponde resta un ignoto, e viene trattato come tale.
6. **La radio di bordo** (dossier 23 §8.5, punto 5). L'R-862 copre la banda civile, una sintonia più il soccorso, venti canali preimpostati, **con goniometro VHF**, e sull'HUD chi parla: una direzione, e una cornice sull'aereo solo se si può vedere. Nessuna fonte lo dice: scelta di progetto, stime dichiarate.
7. **Lingua in cuffia** (dossier 23 §8.5, punto 6). Tutto in italiano, salvo la brevity NATO, che resta in inglese: BOGEY, ANGELS, AIRBORNE.
8. **Le missioni** (§8, punto 1). Tutte di pace tranne «Porta aperta»; la guerra si raggiunge da una soglia di tensione ed è il fallimento.
