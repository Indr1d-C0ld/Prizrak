# Capitolo 12 — Missioni

*Stato: alla 0.104.0 nel gioco quattordici missioni con briefing, rotta, obiettivi, esito e debriefing (dal nodo 6 del motore, 3/11/2026; sei d'attacco, dalla 0.87.0 due senza bombe, dalla 0.89.0 altre due, dalla 0.93.0 «Zona stretta», dalla 0.96.0 «Non essere la spiegazione» e «Scorta che non c'è», dalla 0.104.0 «Cavalleria a terra»), la
tensione fra le sortite (nodi 54–55), la situazione a quattro gradini (nodo 85, §12.1.6), il voto e le regole per gradino (nodo 86, §12.1.7), i compiti senza bombe (nodo 87, §12.1.8, §12.2.1, §12.2.2), gli ordini in volo e gli eventi di teatro (nodo 88, §12.1.9), la firma messa alla prova (nodo 89, §12.1.10, §12.2.3, §12.2.4), il rifornimento dichiarato nel foglio (nodo 90, §12.1.1 e capitolo 16), la qualità dell'avversario (nodo 92, §12.1.11), la zona delle operazioni per le armi e il cielo civile per gradino (nodo 93, §12.1.12, §12.2.5), i segni del civile e i voli anonimi (nodo 94, §12.1.5, §12.3, §12.5; capitolo 10, §10.16), il fascicolo e le missioni del sospetto (nodo 96, §12.1.13, §12.2.6, §12.2.7, §12.5), l'avversario in pace e in crisi con l'informazione che invecchia (nodo 97, §12.1.14, §12.3, §12.5; capitolo 10, §10.18), l'avversario in guerra e il rientro su una base attaccata (nodo 98, §12.1.15, §12.5; capitolo 10, §10.19), le forbici con fonte nella qualità del Patto (nodo 99, §12.1.11), gli elicotteri a terra di «Cavalleria a terra» (nodo 104, §12.2.8), la partita veloce e l'editor (nodo 64); concept il resto: pianificatore e carriera (visione §10).
Riferimenti: dossier 08 §4.9 (le missioni di prova), visione §10.2–10.3, tavole 7 e 11; il file della missione è
`data/missioni/porta_aperta.toml`; i due fogli senza bombe sono `poligono_in_casa.toml` e `misura.toml`, dalla 0.89.0 `bersaglio_di_controllo.toml` e `ospite_a_nohra.toml`, dalla 0.93.0 `zona_stretta.toml`, dalla 0.96.0 `non_essere_la_spiegazione.toml` e `scorta_che_non_ce.toml`, dalla 0.104.0 `cavalleria_a_terra.toml`. Le due missioni di riferimento della 1.0.0 sono «Porta aperta» (§12.2) e «Cavalleria a terra» (§12.2.8).*

## 12.1 Come si svolge una missione

1. **Briefing**, sul tavolo: l'ordine di combattimento battuto a macchina, la carta di lavoro, la foto di
   ricognizione. `Invio` va in cabina: sulla pista della Sosna, a parte «Porta aperta» o con la PARTENZA IN VOLO (§3.10).
2. **Volo**, nel cockpit (capitolo 2): la rotta è sull'HUD, sulla pagina CART e sulla carta (`F3`).
3. **Fine**, in uno di questi modi:
   - **rientro**: partiti dalla Sosna, fermi sulla sua pista (§3.13); partiti in volo, o con FINE DELLA MISSIONE: ALL'ULTIMO PUNTO, arrivate a 3 km dall'ultimo punto di rotta dopo aver passato il bersaglio (o dopo averlo colpito);
   - **fermi altrove**, su un'altra pista o fuori pista: la missione finisce lì, e si paga (§3.13);
   - **abbattuti**, **a terra** o **in acqua**: quattro secondi dopo, per vedere com'è andata; **col sedile**, quando il pilota tocca terra (§3.14);
   - **fuori zona** (§12.4.1);
   - **interruzione**: `E` chiude la missione dove siete.
4. **Debriefing**, sul tavolo: com'è andata e il voto, su nove pagine (§12.5). `Invio` prepara la missione da capo.

In missione `R` non riparte: un aereo perso è una missione fallita, e lo dice il debriefing.

## 12.1.1 Gli ordini

*Nodo 26 del motore, versione 0.26.0.* All'avvio una scheda elenca gli ordini: clic o tasto del numero per scegliere, **Invio** per il briefing. Dalla *0.85.0* in testa al foglio c'è la riga **SITUAZIONE**, che dice in che mondo si vola e filtra gli ordini (§12.1.6); dalla *0.92.0* sotto c'è la riga **AVVERSARIO**, che dice quanto bene lavora la NATO stanotte (§12.1.11). Finita una missione, si torna qui. In cima tre bottoni: **PARTITA VELOCE** (capitolo 14, §14.1), **ADDESTRAMENTO** (capitolo 13, *versione 0.71.0*) ed **EDITOR DELL'ORDINE** (capitolo 14, §14.2). Tutte sono **proposte di gioco**: rotte, tempi e obiettivi non sono storici, i siti sì per quanto li conosciamo.

| № | Missione | Ora del 17 ottobre | Obiettivo | Teatro |
|---|---|---|---|---|
| 9 | Porta aperta | 11:20, di giorno | i due HPI di Reiterswiesen | solo la difesa della missione |
| 10 | Cintura nord | 21:30, Luna piena | i due HPI della batteria belga di Flechtdorf; largo a nord, oltre il radar della Wasserkuppe | tutto acceso |
| 11 | Occhio spento | 23:10, Luna piena | il TPS-43E della Wasserkuppe, con Wildflecken a 13 km | tutto acceso |
| 12 | Colonna di Hersfeld | 20:20, **in piena eclissi** | 2 mezzi del 3° squadrone dell'11° ACR, che intanto si muove | tutto acceso |
| 13 | Waldheide | 03:40, Luna piena | un ricovero del sito dei Pershing II, in fondo al teatro | tutto acceso |
| 14 | Lauda | 02:15, Luna piena | le tre antenne del centro di controllo | tutto acceso |
| 15 | Poligono in casa (*dalla 0.87.0*) | 22:30, di notte, sereno | **niente da colpire**: quattro tratti di misura contro il radar di tiro della batteria di Seebergen, in Turingia (§12.2.1) | le altre batterie spente |
| 16 | Misura (*dalla 0.87.0*) | 02:10, di notte, sereno | **niente da colpire**: tre tratti a quote crescenti verso il confine, senza passarlo, davanti al radar della Wasserkuppe (§12.2.2) | le altre batterie spente |
| 17 | Bersaglio di controllo (*dalla 0.89.0*) | 21:40, di notte, sereno | **niente da colpire**: da intruso, col piano spento, fino al posto comando di Sprötau, con la torretta sul punto per 20 s; la nostra difesa non sa (§12.2.3) | le altre batterie spente |
| 18 | Ospite a Nohra (*dalla 0.89.0*) | 17:50, all'imbrunire, sereno | **niente da colpire**: la torretta sulla Wachsenburg per dieci minuti; un aereo da turismo si perde, e non dovete farvi vedere (§12.2.4) | le altre batterie spente |
| 19 | Zona stretta (*dalla 0.93.0*) | 20:20, **in piena eclissi** | 2 mezzi del 3° squadrone dell'11° ACR, come «Colonna di Hersfeld», ma dentro una zona delle operazioni stretta attorno a Bad Hersfeld (§12.2.5); solo guerra limitata | tutto acceso |
| 20 | Non essere la spiegazione (*dalla 0.96.0*) | 21:40, di notte, sereno | **niente da colpire**: in cerchio sopra la valle dell'Ilm; un trasporto dei nostri cade da solo nel settore, e voi non dovete diventarne la spiegazione (§12.2.6); guerra fredda e crisi | le altre batterie spente |
| 21 | Scorta che non c'è (*dalla 0.96.0*) | 22:20, di notte, sereno | **niente da colpire**: seguire con l'IRST, da lontano, l'aereo d'una persona importante, mai dentro la sua cella (§12.2.7); guerra fredda e crisi | le altre batterie spente |
| 22 | Cavalleria a terra (*dalla 0.104.0*) | 06:18, all'alba: sul bersaglio verso le 6:30, il Sole sorge alle 6:51 | 4 elicotteri fermi sui piazzali di Sickels, presso Fulda; a 2 km dalla città, con le regole sui danni collaterali (§12.2.8); guerra limitata e guerra convenzionale | solo la difesa della missione, e Vulcan e Stinger sul posto |

Col teatro acceso ci sono anche il centro di controllo e le batterie vicine (capitolo 6, §6.3).

**I due fogli** (*dalla 1.12.0*). L'elenco è a sinistra; a destra c'è l'**anteprima** dell'ordine scelto, che cambia con la riga:

- la **cartina** con la rotta battuta sull'ordine, la partenza e il bersaglio; se la batteria si è spostata e il comando lo sa, sta dove la sa lui;
- il **compito** e le **armi**, con le parole dell'ordine;
- l'**ora**, su una fascia del giorno intero: notte, crepuscoli, Sole, la strada della Luna se c'è, e due tacche rosse per il decollo e la fine prevista;
- il **carico** di serie a quella situazione, il **tempo**, la situazione, l'avversario e le regole.

![Il foglio degli ordini](../../immagini/tela_960/ordini.png)

È solo quello che dice il foglio: niente che il pilota non possa sapere.

**La data, a guerra lunga** (*corretta alla 1.12.0*, D106). Le sortite di guerra portano avanti il calendario. Fino alla 1.11.0 dopo il 30 novembre l'ordine scriveva «41 novembre 1986»; ora viene il 1° dicembre, e dopo il 31 dicembre il 1987. Con la data giusta sono giuste anche le armi in servizio quel giorno (capitolo 9, §9.9): prima, oltre novembre, il gioco non leggeva la data e teneva quelle del 17 ottobre. I nastri già scritti non cambiano: portano l'ora della guerra, non la data scritta.

**Le righe dell'elenco** (*dalla 1.12.0*) sono sempre alte 40 punti, con otto ordini o con meno: nome e sommario, e a destra difficoltà e note. Le altezze date più sotto (36, 38, 50, 53 punti) sono quelle delle versioni di allora.

**La scheda con otto ordini** (*dalla 0.87.0*, regola `compiti_087`). Tre cose sono cambiate.

- **Su quale situazione si apre.** La scheda si apre sulla **situazione più bassa che il mondo lascia**, se lì c'è almeno un ordine, con la riga scelta sul primo ordine offerto: in un teatro in pace è GUERRA FREDDA, su «Poligono in casa». Fino alla 0.86 si apriva sulla situazione dell'ordine scelto, cioè la guerra convenzionale di «Porta aperta», perché in pace non c'era niente da volare. Ora c'è, ed è lì che il gioco abita: la guerra è l'eccezione. Se alla situazione più bassa non c'è nessun ordine (un teatro in guerra aperta) la scheda si apre come prima.
- **Le righe sono strette.** Con otto ordini ogni riga porta il nome e il sommario; la terza riga, quella con la situazione, non c'è più (la situazione la dice la riga SITUAZIONE in testa). Su un ordine non offerto, al posto del sommario c'è in rosso il perché: per i due nuovi «A GUERRA INIZIATA NON SI FANNO MISURE», e per «Misura» in crisi «IN CRISI NON SI VA A FARSI VEDERE AL CONFINE».
- **I tasti.** `1`…`8` scelgono l'ordine, `9` è la partita veloce, `0` l'editor: sono i tasti di prima, con due ordini in più.

**La scheda con dieci ordini** (*dalla 0.89.0*, regola `firma_089`). Con «Bersaglio di controllo» e «Ospite a Nohra» gli ordini sono dieci, e la scheda non ne tiene di più.

- **I tasti non bastano.** `1`…`8` scelgono i primi otto ordini, come prima; **il nono e il decimo** (№ 17 e № 18) **si scelgono col clic**. Sulla loro riga, al posto del numero del tasto, c'è un punto: «·   № 17  Bersaglio di controllo». Il `9` e lo `0` restano la partita veloce e l'editor: nessun tasto cambia (appendice A).
- **Quanti ce ne sono.** In guerra fredda la riga SITUAZIONE dice «ORDINI 4 DI 10»: «Poligono in casa», «Misura», «Bersaglio di controllo» e «Ospite a Nohra». In crisi due: «Poligono in casa» e «Bersaglio di controllo». A guerra iniziata nessuno dei due nuovi; al posto del sommario, in rosso, «A GUERRA INIZIATA LA DIFESA NON SI PROVA» per il № 17 e «A GUERRA INIZIATA IL CIELO CIVILE È CHIUSO» per il № 18, e in crisi, per il № 18, «IN CRISI I VOLI CIVILI SMARRITI LI PRENDONO I CACCIA».
- **Le missioni dell'editor non trovavano più posto.** Alla 0.89.0 la scheda teneva le prime dieci per numero d'ordine, e il gioco ne ha dieci: un ordine scritto con l'editor non compariva. Dalla 0.89.1 la scheda è a pagine (qui sotto).

**La scheda a pagine** (*dalla 0.89.1*). La scheda tiene **tutti** gli ordini, quelli del gioco e quelli scritti con l'editor, senza limite di numero, a **pagine di otto righe**: una per ognuno dei tasti `1`…`8`. Con i dieci ordini del gioco le pagine sono due: la prima va dal № 9 al № 16, la seconda ha «Bersaglio di controllo» e «Ospite a Nohra», e dopo le missioni dell'editor. *Dalla 0.93.0* gli ordini del gioco sono undici, e sulla seconda pagina, dopo «Ospite a Nohra», c'è «Zona stretta» (tasto `3`). *Dalla 0.96.0* sono tredici: dopo «Zona stretta» vengono «Non essere la spiegazione» (tasto `4`) e «Scorta che non c'è» (tasto `5`). In guerra fredda la riga SITUAZIONE dice «ORDINI 6 DI 13», in crisi «ORDINI 4 DI 13». A regola `fascicolo_096` spenta i due fogli nuovi non ci sono. *Dalla 0.104.0* sono quattordici: dopo «Scorta che non c'è» viene «Cavalleria a terra» (tasto `6`), offerta in guerra limitata e in guerra convenzionale; in guerra fredda «ORDINI 6 DI 14», in crisi «ORDINI 4 DI 14».

- **La riga della pagina.** Sotto l'ultima riga c'è «PAGINA 1 DI 2», con una freccia rossa da ogni parte verso cui si può andare. **`PageDown`** (`Pag ↓`) va alla pagina dopo, **`PageUp`** (`Pag ↑`) a quella prima; col mouse, un clic sulla metà destra della riga va avanti, sulla metà sinistra indietro. Dall'ultima pagina non si va oltre, e dalla prima non si torna indietro. Sono i tasti che in volo scorrono la lista dei bersagli (`bersaglio_dopo` e `bersaglio_prima`): sulla scheda non facevano niente, e nessun altro tasto cambia (appendice A).
- **I tasti dei numeri** scelgono le righe della **pagina che si vede**: sulla seconda, `1` è «Bersaglio di controllo» e `2` «Ospite a Nohra». Non c'è più il punto al posto del numero, che alla 0.89.0 segnava il nono e il decimo ordine, scelti solo col clic. Il `9` e lo `0` restano la partita veloce e l'editor (l'editor dell'ordine scelto, anche sulla seconda pagina); `Invio` va al briefing; le frecce a sinistra e a destra e il clic sulla riga SITUAZIONE cambiano la situazione, come prima (dalla 0.92.0 le frecce cambiano la riga scelta con le frecce su e giù, SITUAZIONE o AVVERSARIO: qui sotto).
- **Voltando pagina**, la riga scelta va sul **primo ordine offerto** a quella situazione nella pagina nuova; se non ce n'è nessuno, sulla prima riga. La pagina che si vede è sempre quella della riga scelta.
- **Cambiando situazione**, se l'ordine scelto non è offerto la riga va sul primo ordine offerto **della stessa pagina**; se lì non ce n'è nessuno, sul primo offerto dall'inizio, e la scheda va alla sua pagina. Gli ordini non offerti restano al loro posto, sbiaditi e col perché in rosso, come prima.
- **Le missioni dell'editor** vengono **dopo tutte quelle del gioco**, anche con un numero d'ordine più basso (una copia di «Porta aperta» resta il № 9, ma sta in fondo), e fra loro per numero. Sopra la prima c'è un tratto a matita, e a destra della riga c'è sempre «DALL'EDITOR» (con la difficoltà del foglio, se ci sta). Un sommario scritto a mano troppo lungo per la riga si tronca coi puntini. Le partite veloci salvate non compaiono, come prima: sono tante, e si rifanno dal codice (capitolo 14).
- **Le righe**, con più di otto ordini, sono alte come con otto: nome e sommario, senza la terza riga. Con otto ordini o meno la scheda è quella di prima, senza la riga della pagina.

**I sommari che uscivano dal foglio** (*0.89.1*). Alla 0.89.0 il sommario di «Bersaglio di controllo» usciva dal margine destro della scheda, e quello di «Ospite a Nohra» arrivava sul bordo del foglio. Ora sono più corti: «Intruso fino a Sprötau, la difesa non sa: arrendersi perde la prova.» e «In volo, un civile si perde: sparire, attendere, rientrare a base buia.» Una prova misura col carattere vero tutte le scritte di ogni riga di ogni ordine del gioco, a ogni situazione: il nome, la difficoltà, il sommario e il perché in rosso.

**I puntini sotto la riga rossa** (*0.90.0*, D74). Sulle righe degli ordini non offerti a quella situazione restavano dei puntini isolati, a destra e sotto la riga rossa del perché: il sommario in corsivo si scriveva comunque, e la striscia del perché, alta 12 punti, lo copriva solo in parte; le code delle lettere (g, p, q, le virgole) restavano fuori. Ora, sulle righe strette d'un ordine non offerto, il sommario non si scrive affatto: c'è solo il perché in rosso. Una prova misura che sotto la riga del perché non resta inchiostro e che il rosso sta nella sua striscia. È solo disegno: niente cambia nel volo né sul nastro.

**La riga AVVERSARIO** (*dalla 0.92.0*, regola `qualita_092`; §12.1.11). Sotto SITUAZIONE c'è una seconda riga battuta a macchina, «AVVERSARIO: DI LINEA», con a destra «COEFFICIENTE DELLA SORTITA 1». Per farle posto **le righe degli ordini sono scese di 16 punti**: con più di otto ordini ogni riga è alta 36 punti invece di 38, con sei ordini o meno 50 invece di 53. Con più di otto ordini l'ultima riga della pagina finisce dove finiva, e la riga PAGINA resta al suo posto. Le **frecce su e giù** scelgono quale delle due righe in testa cambiano le **frecce a sinistra e a destra**, come nella schermata del carico; le frecce rosse `<` `>` stanno sulla riga scelta, quelle dell'altra sono a matita. Il clic a sinistra o a destra d'una delle due righe la sceglie e la cambia. La riga d'aiuto in fondo al foglio dice: «FRECCE O CLIC: SITUAZIONE E AVVERSARIO (SU E GIÙ: LA RIGA) · NUMERI: ORDINE · INVIO: BRIEFING · ESC: ESCE». Nessun tasto nuovo (appendice A).

**Un ordine col rifornimento in volo** (*dalla 0.90.0*, regola `rifornimento_090`). Un foglio può dichiarare un incontro con la cisterna, con la sezione `[rifornimento]`: l'ora dell'incontro (tanti secondi dopo la partenza), quanti chili, e se vuole quota e velocità della cisterna. Allora la cisterna di Brand vola nel calendario del giorno e la sua zona è riservata (capitolo 16, §16.5 e §16.6; il formato nel capitolo 14, §14.3). **Nessun ordine del gioco la dichiara ancora**: lo fanno gli esercizi 16, «Сцепка a secco» (dalla 0.90.1), 17 e 18 (dal nodo 91; capitolo 13; capitolo 16, §16.15 e §16.22). Dal nodo 91 l'appuntamento con la cisterna è un ordine in volo del comando che non chiede risposta, e l'annullamento si giudica come un richiamo (capitolo 16, §16.17). I fogli di prima non cambiano, e «Porta aperta» vola identica.

**In pace e in guerra** (*nodo 55, versione 0.55.0; rivisto alla 0.85.0*). Fino alla 0.84.3 tutti gli ordini, tranne «Porta aperta», si volavano «in pace», come azioni da negare. Erano però tutti attacchi con le bombe, e bombardare un sito della NATO in pace contraddice la regola di questo gioco: l'escalation è il fallimento. Dalla 0.85.0 ogni ordine dice a quali **situazioni** è offerto (§12.1.6): Cintura nord, Occhio spento, Colonna di Hersfeld e Lauda in guerra limitata e in guerra convenzionale; Waldheide e «Porta aperta» solo in guerra convenzionale. «Porta aperta» resta lo scenario «se salta tutto»: dopo averla volata il teatro resta in guerra aperta. Dalla 0.87.0 la guerra fredda e la crisi hanno ordini loro, senza bombe: «Poligono in casa» in guerra fredda e in crisi, «Misura» solo in guerra fredda (§12.1.8); dalla 0.89.0 anche «Bersaglio di controllo», in guerra fredda e in crisi, e «Ospite a Nohra», solo in guerra fredda (§12.1.10). La tabella qui sotto vale ancora: «in pace» è la guerra fredda, «in guerra aperta» la guerra convenzionale; che cosa c'è in mezzo lo dice il §12.1.6.

| | In pace | In guerra aperta |
|---|---|---|
| **HAWK della NATO** | La catena lavora: ti segue e ti aggancia, ma **nessuno lancia** per una traccia. Dopo la prima bomba a ovest del confine, o su un pezzo NATO, passati 20 s, l'allarme fa il giro e si tira. Una bomba nella RDT non libera le armi; entro 10 km dal confine accende l'allerta (dalla 0.73.1) | Si tira |
| **SAM dell'est** | Solo se il caccia ha già sparato | Non aspettano |
| **Cielo** | Traffico civile e militare a ogni sortita; città, piste e siti accesi; i fari dicono la verità | Chiuso quando il teatro è in guerra aperta, dopo la sortita che l'ha scatenata: con lui spariscono quadri, controllori, caccia d'allarme, SAM dell'est e autenticazione; restano la difesa a terra e gli E-3 di guerra (capitolo 6, §6.4.1). *Dalla 0.98.0* al posto del cielo chiuso c'è il cielo di guerra: solo le missioni di guerra delle due parti, coi caccia d'allarme (capitolo 10, §10.19; §12.1.15); oscuramento; strade vuote; i fari dell'altra parte tacciono o mentono |
| **Voto** | Le prove lo abbassano: sospetto −1, attribuito −2, crisi −3 | Le prove si vedono e non contano (dalla 0.86.0 contano rottami e uomo: §12.1.7) |

**La base: l'Oggetto «Sosna».** Il Prizrak ha casa sua: una pista di 2,6 km dentro il poligono sovietico di Ohrdruf, in Turingia, a 8 km dalla città e 48 dal confine: 3,5 minuti dal confine, 5 dalla Wasserkuppe, 6 da Fulda. Sulla carta è un campo di riserva della 16ª armata aerea con un «deposito speciale»; chi fa la guardia crede di custodire testate. Il poligono è vero, tutto il resto è invenzione di progetto. Dal nodo 59 le missioni di pace partono da qui (§3.10), e dal nodo 60 ci si torna ad atterrare (§3.13).

**I nostri e l'autenticazione** (*nodo 57, versione 0.57.0*). La difesa dell'est sa che c'è una sortita speciale, non che cosa fa. Sulle carte, a tratteggio blu, i **corridoi** di questa sortita e le **vie sicure**.

| Dove sei | Che cosa succede |
|---|---|
| Nel corridoio, entro mezz'ora dalla fine prevista del piano | Nessuno chiede niente |
| Su una **via sicura** (S-1 OVEST, S-2 SUD, S-3 NORD), sotto i 2000 m | Nessuno chiede niente, **a qualunque ora**: è quel che serve a radio muta |
| Dalla 0.84: nella **zona della base**, entro 20 km dalla Sosna (12 fino alla 0.88.2) e 3000 m sopra il campo, dentro la finestra | Nessuno chiede niente: è il decollo e l'atterraggio, korobochka compresa |
| Fuori, e un centro dell'est ha la tua traccia ignota | Spia rossa sul pannello RADIO, e sull'HUD «AUT? CODICE DI MISSIONE» col tempo: 90 s |

- **Il codice di missione.** Quattro cifre, uniche per ogni sortita: le trovi sull'ordine al briefing e sulla carta del blocco. Si mette sulle quattro ruote del pannello RADIO (`F8`) prima di partire, è la prima voce della lista. A richiesta, `D` o il tasto LAMPO.
- **Il codice d'emergenza.** Se sbagli o non rispondi, o se gli animi sono caldi (tensione da crisi, un allarme in corso), chiedono il secondo, in 60 s: **sfida N**. Sono le due cifre del gruppo del giorno, che cambia a mezzanotte, più le due della casella «sfida N, fascia di quest'ora» sulla carta. Col gruppo di ieri dopo mezzanotte sei rifiutato: è successo davvero, il 1° maggio 1960, a Safronov.
- **Se fallisci.** Sei respinto: per i nostri sei un ignoto, e alzano i caccia come per chiunque altro. Dopo 5 minuti richiedono, e il codice giusto ti rimette a posto. Accettato, per mezz'ora nessuno chiede più (spia verde).
- **Il lampo emette.** Un breve impulso. Sotto i 150 km dal confine lo sente anche la NATO, e resta un indizio (§12.5, pagina PROVE). Se non ti è stato chiesto è sprecato: l'ha sentito lo stesso. Rispondere presto ti salva dai tuoi e tradisce dove sei.
- **Il codice può cambiare in volo.** Una sortita su cinque, fra 2 e 7 minuti dal via, sulla striscia compare «DAL COMANDO: CODICE NUOVO», e il vecchio non vale più. La carta si aggiorna da sola; rimetti le ruote. A radio spenta o muta non lo sai: col vecchio ti rifiutano, e ti resta il codice d'emergenza.
- **Il rigore.** Di norma aspettano un minuto prima di chiedere. In esercitazione, un giorno su otto, sono distratti: tre minuti, e ti danno una volta e mezza il tempo; la carta lo scrive, OGGI ESERCITAZIONE. Con un allarme in corso o la tensione da crisi sono svegli: 15 secondi, e chiedono subito il secondo codice con meno tempo. Successe davvero il contrario di quel che ci si aspetta: nel 1987, durante un'esercitazione, davano stato amico a tutti, e Rust arrivò a Mosca. I giorni e i numeri sono stime.
- **Se vi intercettano** (*dalla 0.84.1*). Il «rollio d'ala» per farsi riconoscere non c'è più: non aveva una fonte, e in nessun caso vero un pilota ha deciso da sé chi aveva davanti. Al suo posto c'è lo scambio dei segnali fra intercettore e intercettato, quello vero del 1986. È qui sotto, e la scheda da tenere accanto è l'[appendice C](C_segnali.md).
- **Radio muta o spenta.** Non senti e non rispondi. Restano la via sicura e i segnali a vista: quelli non hanno bisogno della radio.

### Se vi intercettano

*Dalla 0.84.1 (regola `segnali_0841`; dossier 37), completato alla 0.84.2 (regola `segnali_0842`) e alla 0.84.3 per la radio di soccorso (regola `radio_0843`: la leva SOCCORSO a tre posizioni, la frase pronta in cabina, le righe corte del segnale): il dondolio più severo, le luci più comode, la riga in cabina, le risposte per radio, la serie 1 fatta da voi, i circuiti a ippodromo. Vale per i caccia delle due parti. Nessun tasto nuovo: si risponde con la cloche, con le manopole delle luci, con la leva del carrello e col tasto della radio che c'era. Tutti i numeri di questo paragrafo sono STIMA: la carta non ne dà.*

**La carta.** Nel 1986 la tavola dei segnali è una sola, ed è la stessa dalle due parti del confine: l'Annesso 2 dell'ICAO, che la RDT ha stampato tale e quale nella sua legge del 1982. È scritta per gli aerei civili. A voi non dà nessun diritto: vi dà delle **parole**, le uniche che avete in comune con chi vi vola accanto.

**Come arriva.** Sempre nello stesso modo, chiunque sia:
1. **da dietro**; il caccia della NATO da dietro e dal basso;
2. il capo si mette **alla vostra sinistra, un po' sopra e un po' davanti, a 300 metri**, dove lo vedete; il gregario resta **sopra e dietro**, 600 m dietro e 150 sopra, e lì rimane per tutto il tempo;
3. poi il capo **stringe piano, alla vostra quota**, fino a 120 m, per guardarvi: quindici secondi e vi ha identificato. Di giorno vede le stelle rosse e un tipo che non è in nessun libro, e vi fotografa. Di notte vede luci e una sagoma, cioè poco; il caccia della NATO di notte non stringe, resta a 300 m e vi punta addosso un faro.

Il caccia della NATO, di giorno, fa anche quello che facevano davvero sopra il mare coi Bear: **vi passa sotto** a fotografare il ventre, poi **cambia lato** e fotografa l'altro fianco. E vi chiama sul canale di soccorso: «CALL SIGN, CALL SIGN».

**La tavola.** I primi tre segnali li fa lui, gli altri tre voi.

| Serie | Chi lo fa | Il gesto | Vuol dire | Che cosa rispondere |
|---|---|---|---|---|
| **1** | il caccia | Si porta **davanti a voi, a sinistra**, e **dondola le ali**; di notte lampeggia anche le luci, a scatti irregolari. Poi comincia una virata lenta | «Sei intercettato. **Seguimi**» | **Dondolare le ali e seguirlo** |
| **2** | il caccia | **Si stacca di colpo**, in salita, virando via | «**Puoi proseguire**» | Niente: è finita |
| **3** | il caccia | Sopra una pista **abbassa il carrello** e la sorvola nel senso d'atterraggio; di notte coi fari accesi | «**Atterra qui**» | Abbassare il carrello, seguirlo, atterrare |
| **4** | voi | Passando **sopra la pista**, fra 300 e 600 m sul campo, **rialzate il carrello**; di notte lampeggiate le luci | «Questo **campo non va**» | Lui rialza il suo e vi porta a un altro campo |
| **5** | voi | Accendete e spegnete **le luci a ritmo regolare** | «**Non posso eseguire**» | Dipende da chi è: più sotto |
| **6** | voi | Lampeggiate le luci **a ritmo irregolare** | «Sono **in emergenza**» | Dipende da chi è: più sotto |

**Come si fanno, coi comandi che avete.**
- **Dondolare le ali** (*rivisto alla 0.84.2*): la cloche a sinistra, a destra, a sinistra, deciso, e poi le ali in piano. Il gioco lo riconosce quando l'ala passa i **20° tre volte, da parti alterne** (sono due inversioni vere), con **non più di 4 secondi** fra una e l'altra e fra l'ultima e le ali in piano, **attorno alle ali in piano** e **senza cambiare prua**: alla fine entro 15° da dov'era, e mai oltre 30° durante il gesto. È una necessità del programma, non un dato: la carta dice solo «dondolare le ali». Fino alla 0.84.1 bastavano 15° da una parte e dall'altra, e rimettere le ali in piano passando dall'altra parte veniva preso per un segnale. Ora l'uscita da una virata, una correzione brusca e una S di rotta non lo sono; e **dentro una virata non si dondola**: prima le ali in piano.
- **Le luci** (*rivisto alla 0.84.2*): le manopole NAVIG. o FORMAZ. del pannello LUCI (`F8`, col mouse: capitolo 2, §2.8). La più comoda è FORMAZ., che ha due sole posizioni. Servono **quattro cicli** acceso e spento, cioè otto cambi, senza pause oltre i sei secondi. Vale **ogni gruppo di luci**: potete lampeggiare FORMAZ. anche con NAVIG. accesa fissa (prima contava solo «una luce qualunque accesa», e di notte a luci di navigazione accese il lampeggio non veniva visto dal gioco). **«Non posso»:** un clic al secondo, più o meno; il gioco guarda i sette intervalli e vuole che almeno sei stiano vicini a quello di mezzo (fra poco più della metà e poco meno del doppio): **un inciampo ve lo perdona**. **«Emergenza»:** un tocco breve e una pausa lunga, alternati. Nel dubbio il gioco non sceglie: dice «RITMO NON CHIARO», e si rifà dopo una pausa. Con le soglie di prima una mano che intanto vola veniva riconosciuta una volta su nove, e una su due presa per «emergenza»: l'abbiamo misurato con un modello dichiarato d'una mano (volume 2, §E4.11.10).
- **La cabina vi dice che cosa ha riconosciuto** (*0.84.2, rifatta alla 0.84.3*): sull'HUD, in basso a sinistra, **due righe corte**: «SEGNALE DATO: DONDOLIO ALI», «SEGNALE DATO: NON POSSO», «SEGNALE DATO: EMERGENZA», «SEGNALE LUCI: NON CHIARO» (si rifà dopo una pausa). Il registro tiene la frase intera, com'era: «SEGNALE: NON POSSO ESEGUIRE (LUCI A RITMO REGOLARE)». Fino alla 0.84.2 quella frase intera andava a capo sul vetro in quattro righe strette. Dalla 0.85.0 anche ciò che fa il caccia sta su due righe: «UN CACCIA A / SINISTRA, 300 M», «CACCIA DAVANTI: / DONDOLA LE ALI», «CACCIA: CARRELLO / GIÙ SULLA PISTA», «IL CACCIA SI / STACCA IN SALITA». Dice che cosa avete fatto voi; se l'altro l'ha visto lo dice il debriefing.
- **La radio** (*rifatta alla 0.84.3, regola `radio_0843`*): decide la **leva SOCCORSO** del pannello RADIO (`F8`), che ha tre posizioni: **SPE**, **ASC**, **TRASM** (capitolo 2, §2.8). Con la leva su **TRASM**, la radio accesa e la leva SILENZIO abbassata, il **tasto 5 delle manette** parla su 121,5, **sempre**, che ci sia o no un intercettore accanto. Con la leva su ASC o su SPE parla sul canale scelto, sempre. La frase la sceglie il gioco: «MAYDAY» se avete dato «emergenza» con le luci, «CAN NOT» se avete dato «non posso», «WILCO» se un caccia vi ha fatto la serie 1 e gli state dietro; **in ogni altro caso «MAYDAY»**, la frase che su quella frequenza si può dire da soli. **La cabina ve la mostra prima:** con la leva su TRASM l'ultima riga in basso a sinistra dell'HUD dice la frase pronta, «121,5: WILCO», «121,5: CAN NOT», «121,5: MAYDAY»; «121,5: SILENZIO» se la leva SILENZIO è alzata e il tasto non parlerebbe; «121,5: GIÀ DETTO» quando quella frase l'avete già detta. Ogni frase si dice una volta; si può ridire quando un intercettore arriva o se ne va. Un MAYDAY detto da soli è una voce su 121,5: le stazioni a ovest, se il raggio arriva, la registrano, ed è una prova; nel gioco non muove soccorsi e non devia nessuno. Fino alla 0.84.2 il tasto rispondeva su 121,5 solo con un intercettore accanto, senza che niente lo dicesse. Più sotto che cosa vale.
- **Il carrello:** `C`, come sempre. Sotto i 500 km/h.
- **Di notte un gesto fatto con l'aereo si vede solo dalle luci.** A luci spente potete dondolare quanto volete: non vi vede nessuno. E il carrello, di notte, non si vede affatto: la carta vorrebbe i fari d'atterraggio, e il Prizrak non li ha.

**Vi deve vedere, e deve capire.** Ogni segnale, nei due sensi, passa per due domande: è stato **visto**? è stato **letto giusto**? Dipende da dove siete, dalla distanza, dalla luce.
- Il vostro dondolio si legge di giorno entro circa **1 km**, e solo se il caccia vi ha in vista; di notte entro 1,5 km e solo a luci accese. Al limite della distanza, una volta su due non lo nota. Di notte, visto, tre volte su quattro lo capisce.
- Un lampeggio di luci di giorno si nota solo da vicino, entro 400 m; di notte da chilometri.
- Il pilota d'un caccia non vede dritto dietro la propria coda.
- **Vale anche per voi.** La vostra cabina ha un lato cieco e due montanti: un caccia dietro le vostre spalle, sotto il muso o sotto la pancia può dondolare senza che lo vediate. Se il segnale si vedeva, sulla striscia compare una riga («IL CACCIA DAVANTI A SINISTRA DONDOLA LE ALI»); se non si vedeva, non compare niente, e lo saprete solo dal debriefing.
- **La manovra innocente letta come fuga.** È la causa più frequente dei disastri veri (1978, 1983). Se virate di oltre 60° mentre vi fa il segnale, o prendete un'altra strada mentre vi guida, per lui state scappando.

**Se è un caccia dei nostri** (fuori dal piano e respinti all'autenticazione, come prima: capitolo 10, §10.13).
- Avuto il permesso da terra, in 1–3 minuti, vi fa la **serie 1**, fino a due volte, e aspetta venti secondi la risposta.
- **Seguirlo senza dondolare** (*0.84.2*) resta permesso, ma il caccia lo riferisce com'è, «non risponde ai segnali, mi segue», e la terra, che non ha una risposta in mano, **ci mette il doppio** a decidere (2–6 minuti invece di 1–3). Il verbale lo dice.
- **Se volate piano** (*0.84.2*), sotto i 325 km/h, il caccia non può starvi accanto: ha una velocità minima. Fa quello che dice la nota della tavola: **circuiti a ippodromo**. Vi passa a sinistra dondolando le ali, va avanti un chilometro, vira in fuori, torna indietro largo e ripassa. Seguirlo, allora, è prendere la rotta dei suoi passaggi, che è quella del campo.
- **Il lampo accettato col caccia accanto** (*0.84.2*): la terra richiama subito, e il capo vi lascia con la serie 2. Fino alla 0.84.1 il richiamo non partiva, e i caccia continuavano l'intercettazione d'un aereo appena riconosciuto.
- **La radio coi nostri non serve:** il caccia del Patto non ascolta 121,5. Ma chi ascolta a ovest registra la voce.
- **Dondolate e seguitelo.** È la risposta giusta per la carta, e compra tempo: finché lo seguite nessuno spara. Lui riferisce a terra «risponde ai segnali, mi segue», e la terra cerca chi sa della sortita. **Se siete dentro la finestra oraria del piano**, in pace e senza un'esercitazione in corso, in 1–3 minuti lo trova: «è dei nostri», il caccia vi lascia con la **serie 2** e per mezz'ora siete riconosciuti da tutta la catena. Non c'è più il «sette volte su dieci»: decide la terra, non il pilota.
- **Se la terra non trova chi sa** (finestra scaduta, esercitazione, crisi), l'ordine è portarvi a terra: il caccia vi guida al suo campo, Köthen o Holzdorf, e sopra la pista fa la **serie 3**. Atterrare lì salva l'aereo e vi mette su un campo dove nessuno doveva vedervi: è una prova in mano ai nostri, e il verbale va nel fascicolo.
- **Se dondolate e poi non lo seguite**, avete detto «eseguo» e non eseguite: lo riferisce come **risposta falsa**. Se non rispondete e non lo seguite, è un rifiuto. In tutti e due i casi vengono gli avvisi.
- **Gli avvisi d'un caccia sono col cannone**, non coi razzi (i razzi restano agli elicotteri): una **raffica davanti al muso**, dopo 30–60 secondi una seconda, dopo altri 30–60 secondi l'**ordine di fuoco**, e da lì le armi vere, come dalla 0.84. Se dopo la prima raffica dondolate le ali, torna davanti e rifà la serie 1: una volta sola.
- **Di notte la raffica può non vedersi.** Una volta su tre il reparto non ha i traccianti (è successo nel 1983): i colpi passano davanti al muso e voi non vedete niente. Sulla striscia non compare nessuna riga; il debriefing lo dice.
- **«Non posso»** (serie 5) non ferma niente: la legge della RDT dice che la vostra sicurezza «non è garantita». Viene riferito a terra come tale, e allunga i tempi di un minuto e mezzo, una volta.
- **«Emergenza»** (serie 6): la terra non può sapere se è vero, e vi fa accompagnare **al campo più vicino**, con pazienza tripla. Ma non vi lascia: si atterra, e si guarda dopo.
- **«Campo inadatto»** (serie 4): vi porta a un altro campo, una volta. La seconda volta è un rifiuto: nel 1958 la riattaccata d'un pilota belga fu presa così.
- **Il lampo col codice giusto** (`D`) resta la via vera: toglie il dubbio a chi decide, e il caccia vi lascia con la serie 2. Costa un'emissione.

**Se è un caccia della NATO**, sopra la RFT.
- **Il danno è già fatto quando vi si mette accanto.** Di giorno ha la fotografia del tipo e quella del ventre: sono prove alte (capitolo 10, §10.6). Di notte a luci spente ha una sagoma, ed è poco.
- Fa la **serie 1 una volta sola**, e la dice anche per radio sul canale di soccorso: «FOLLOW, FOLLOW». **Questo è una proposta del gioco**: non si è trovato un solo caso in cui un caccia della NATO abbia fatto i segnali della tavola a un aereo militare del Patto. Lo fa perché è l'unico linguaggio che ha.
- **Seguirlo vuol dire consegnare l'aereo.** Vi porta alla base più vicina, dice «DESCEND, DESCEND», sopra la pista abbassa il carrello e dice «YOU LAND, YOU LAND». Se atterrate, l'aereo che non esiste è a terra dalla loro parte, intero, col pilota: è il livello massimo di prova, e la missione finisce nel modo peggiore. Nel 1976 il MiG-25 di Belenko fu reso in casse.
- **Non rispondere e virare a est** è ciò che i fatti documentano: vi scorta, guarda, riferisce, e **al confine si ferma**, lasciandovi con la serie 2 e un «PROCEED, PROCEED». In pace non spara mai (capitolo 10, §10.11).
- **«Non posso» ed «emergenza»** li capisce e smette di insistere: vi scorta e basta. Ma per farli avete acceso le luci, e le luci viste sono una prova in più. Nel 1987 un SR-71 in avaria fu scortato così sopra la Svezia, non costretto.
- **Per radio** (*0.84.2; dalla 0.84.3 con la leva SOCCORSO su TRASM*): il caccia della NATO ascolta 121,5 e vi è accanto. «WILCO», «CAN NOT» e «MAYDAY» per lui **valgono come il gesto**: servono quando il gesto non l'ha visto, di notte a luci spente o dal lato sbagliato. Ma una voce è un'emissione: la sente lui, la registrano le stazioni della frequenza d'emergenza, ed è una prova (grado 4, *proposta del gioco*, come le luci). Il **7700** della carta non c'è: il Prizrak non ha un transponder civile, e non ce lo siamo inventato.

**Quando siete voi a fare la serie 1** (*0.84.2; chi risponde come è STIMA*). Mettetevi **davanti e a sinistra** d'un altro aereo (fra 30 e 700 m avanti, entro 400 m di lato, più o meno alla sua quota e sulla sua rotta) e dondolate le ali; di notte a luci accese, se no non vi vede. La riga in cabina è «SEGNALE: «SEGUIMI» (SERIE 1) A …». Un **civile**, se vi ha visti e capiti, sette volte su dieci **vi segue**: prende la vostra rotta per due minuti e mezzo, lo dice al suo controllo, poi riprende la sua; se no **chiama su 121,5**, «intercettato da un aereo militare non identificato», e lo sentono tutti. Un **militare della NATO** non segue e riferisce. Un **aereo del Patto** chiede a terra, e la terra, che non sa di nessun intercettore lì, gli dice di continuare. In ogni caso **resta scritto**: è un aereo ignoto che intercetta, e chi è stato intercettato vi ha visti da vicino. Di giorno il rapporto d'un equipaggio vale una prova di grado 5; di notte, luci e una sagoma, 3; ai nostri resta una riga in un registro. **Non potete pretendere niente.**

**Quando siete voi ad andare a vedere** (il caso inverso). Avvicinandovi a un altro aereo il gioco vi dà ciò che si vede a quella distanza e con quella luce, se sta dove la cabina lo lascia vedere: di giorno il **tipo sotto i 500 m** e le **marche sotto i 100 m**; di notte solo il tipo, sotto i 300 m, e solo se ha le luci. Compare sulla striscia («A VISTA: …») e finisce nel verbale. **Non potete pretendere niente**: fuori dallo spazio del Patto un «seguimi» fatto da un aereo che non esiste non è un ordine, è una confessione. E chi è guardato guarda: l'equipaggio d'un aereo di linea vi vede e lo dice (§12.1.5).

**Senza radio sopra casa** (*proposta del gioco, su una fonte debole*). Passare sulla pista della Sosna dondolando le ali, sotto i 700 m e a meno di 2,5 km, di notte con le luci accese, vuol dire «ho la radio in avaria»: la torre vi ha visti e accende le luci di pista. È l'unico uso fra amici del dondolio che abbia una traccia, e viene da un racconto, non da un regolamento.

**Il verbale.** Ogni passo dell'intercettazione, con l'ora, è nella pagina VERBALE del debriefing (§12.5): il gesto, se è stato visto, come è stato letto, che cosa è stato riferito a terra e che cosa ha deciso la terra. In rosso ciò che non è passato, col perché.

- **Dalla 0.84 il piano della sortita è una cosa sola per tutti** (*nodo 84*): un corridoio o la zona della base dentro la finestra oraria, che finisce mezz'ora dopo la fine prevista del piano, oppure una via sicura, a qualunque ora. Dentro, nessuno chiede e nessuno spara, a qualsiasi tensione. Fuori ti chiedono il codice, e le difese dei nostri seguono la loro catena, con le armi vere: è tutto nel capitolo 10, §10.13.
- **Tempi, distanze, vie e il modo di chiederlo sono invenzione o stima:** per i sovietici non si è trovata la procedura. L'idea del codice viene dal transponder di *Megafortress* (1991), la meccanica è nostra e il codice sta nell'ordine, non in un manuale da consultare.

**Il blocco** (`V`). Sta sopra a tutto e i clic lì sopra sono suoi. Quattro fogli, LISTA, CARTA, DECOLLO (§3.10) e ATTERRA (§3.13), si cambiano col clic in cima. **LISTA:** le voci prima del volo, da spuntare col clic. Spuntare non cambia niente: se spunti il codice e le ruote sono sbagliate, restano sbagliate. **CARTA:** il codice di missione, il gruppo, la griglia. **DECOLLO** e **ATTERRA:** le liste per partire e per tornare. Una carta così nei caccia sovietici non si è trovata: è una forma nostra.

**Il fallimento.** Ogni sortita lascia tensione, e la scheda dice a che punto è: calma, qualche domanda, allerta, crisi. **A 4,0 è guerra**: il volo che ce l'ha portata prende voto 1, la notizia arriva sulla telescrivente, e tutti gli ordini diventano di guerra aperta fino a `R`. Per farsi un'idea: un bombardamento con i frammenti trovati vale circa 1; lasciare un rottame vale 2. Si dimezza in circa dieci giorni, ma fra due sortite passano ore. Soglia e pesi sono PROPOSTA DI GIOCO.

**Le strutture si rompono.** *Nodo 27, versione 0.27.0.* Edifici, hangar, caserme, radome, torri, ciminiere, serbatoi e ricoveri del catalogo vanno fuori uso e restano relitti. Una KAB-500L, tutto stima: un edificio al 70% a 15 m e al 30% a 25 m (dalle distanze di Jarrett, dossier 16), un radome o una torre di guardia al 50% a 30 m, un serbatoio al 35% a 30 m, una ciminiera solo quasi centrata, un ricovero rinforzato solo col colpo diretto. **Reattori e piste non si rompono.** Che cosa succede dopo, fra riparazioni, città al buio e colonne ferme, è al §12.1.2.

**Lauda.** Il sito è una stima: il bunker vero non si sa dov'è. Il bunker regge quasi tutto; le tre antenne no, e col bunker o con tutte le antenne fuori uso il centro tace: nessuno riceve più ordini, e ogni batteria fa da sé, come prima del nodo 25 (capitolo 6, §6.3). Conta subito, e dalla scheda degli ordini resta anche alle sortite dopo: le antenne tornano in 8 ore, il bunker in due settimane (§12.1.2).

**Quanto sono difficili, onestamente.** I numeri qui sotto sono di quando erano tutte di guerra, prima del nodo 55. In pace le batterie non tirano prima della bomba: si arriva più facilmente al bersaglio, ma si esce peggio, e il voto paga le prove. Ricontrollati in pace solo in parte: Occhio spento col pilota di prova a quota di serie finisce fallita, voto 2; su Cintura nord e Waldheide il volo è ancora in corso dopo 15 minuti, e non so dire come finisce. Le ho provate col pilota di prova, che vola una tattica sola, a varie quote, e non è un giudizio definitivo:
- **Occhio spento:** riuscita, voto 5, a 300 m; ho rimisurato solo questa quota dopo aver dato al TPS-43E la sua tabella di danni, che mancava.
- **Cintura nord:** primo HPI colpito; poi il pilota si schianta tornando basso. Con la rotta diritta invece veniva abbattuto prima: il TPS-43E lo vedeva e il centro mandava Flechtdorf. Di qui la rotta larga.
- **Colonna di Hersfeld:** a 500 e 800 m rientra con un mezzo su due, voto 3. Il pilota sgancia una bomba sola.
- **Waldheide:** a 60 e 100 m il ricovero cade, poi il pilota si schianta al rientro. Più in alto viene abbattuto a metà strada.
- **Lauda:** il pilota non ci arriva: Schweinfurt lo abbatte a metà strada, da 60 a 200 m. Il danno alle antenne è provato solo dalle prove automatiche.

*Dalla 0.88.1* il pilota di prova decolla dalla Sosna e ci torna, fino a fermarsi sulla pista (prima restava fermo in testata). Le missioni d'attacco volate per intero, al loro gradino di serie, coi danni «non ti abbattono» (che tolgono le abbattute, non i sistemi colpiti): **Cintura nord** parziale, voto 3, in guerra limitata e in convenzionale (un HPI su due: il pilota sgancia una bomba sola; rientro dopo 44 minuti con un colpo di MIM-23B che gli ha bruciato un impianto idraulico); **Occhio spento** riuscita, voto 5; **Colonna di Hersfeld** fallita: la bomba colpisce, poi il pilota cade tre minuti dopo, basso, senza che il volo dica perché; **Lauda** e **Waldheide** fallite: la bomba cade, poi le schegge dei missili gli tolgono l'idraulica e i comandi. Sono i numeri d'un pilota solo e d'una tattica sola, non un giudizio sulle missioni.

*Dalla 0.88.2* tre cose sono cambiate, e i voli sono stati rifatti. **Colonna di Hersfeld:** il pilota cadeva perché guardava avanti solo il terreno, e uscendo a 120 m dal suolo entrava nel cumulo di potassa di Hattorf, alto 120 m; ora, in quell'uscita bassa, guarda anche la cima degli ostacoli. Cercava poi la colonna col nome sbagliato e bombardava il punto B: ora attacca la colonna dell'ordine. Riuscita, voto 5: una bomba, due carri M1 fuori uso, rientro alla Sosna. **Lauda** e **Waldheide** hanno le rotte nuove (qui sotto): **Lauda** è ancora fallita, voto 1, perché dopo la bomba Kitzingen spara anche da 25 km e quattro MIM-23B gli tolgono l'idraulica; **Waldheide** passa Kitzingen con un solo colpo e lo perde il circuito d'atterraggio della Sosna, che esce dalla zona della base: in guerra aperta la difesa nostra spara a chi è fuori dal piano. Fallita, voto 1.

*Dalla 0.88.3* la zona della base è di 20 km e copre il circuito d'atterraggio della guida (prima 12 km: la terza virata della korobochka è a 15 km dalla Sosna; i limiti nel capitolo 10). **Waldheide** ora rientra: riuscita, voto 4, perché lo scoppio del missile di Kitzingen al ritorno ha fatto danni.

*Alla 0.89.0* **Lauda** è stata volata per intero dalla Sosna con un'uscita diversa, l'**uscita bassa**, solo per misurarla: dopo lo sgancio il pilota resta a 120 m sul suolo e sugli ostacoli e vira, al più di 60° dalla linea del bersaglio, verso il punto dopo B, invece di salire a 45°. È andata peggio. Da bassi la torretta non tiene il bersaglio mentre la bomba cade, la guida laser si perde, e **la KAB cade a 661 m dal punto**; al ritorno dal varco, a 16,3 km da Kitzingen, la batteria lancia cinque MIM-23B, il primo da 27,9 km: idraulica persa, urto col suolo, **fallita, voto 1**. Con la salita a 45° della 0.88.2 la bomba colpisce (impatto a 0 m), e l'aereo si perde lo stesso per Kitzingen: fallita, voto 1. L'uscita bassa non è la tecnica giusta per Lauda, e il pilota di prova resta com'era: sale.

**Le rotte di Lauda e Waldheide** (*dalla 0.88.2*). I due ordini promettevano di stare oltre i 15 km dalla batteria di Kitzingen, e le rotte non lo facevano: Lauda le passava a 10 km, il ritorno di Waldheide a 7. Ora:
- **Lauda:** si entra fra Schweinfurt e Kitzingen dal punto 1, nel varco fra le due batterie, poi a ovest fino al punto 2, a nord di Würzburg, e di lì verso sud sul bersaglio: il punto iniziale (PI) è a nord di Lauda, così la corsa d'attacco è dritta. Il ritorno rifà la stessa strada (punti 3 e 4). Il più vicino a Kitzingen è 16,4 km.
- **Waldheide:** l'andata è quella di prima; il ritorno passa per il punto 4, a nord di Bad Windsheim, a sud di Kitzingen come l'andata, a 26 km da Kitzingen. L'ordine ora dice «a sud di Kitzingen», dove passano andata e ritorno.

Il bersaglio non cambia. Oltre i 15 km non vuol dire fuori tiro: dopo l'attacco le batterie della NATO sono libere di sparare, e una I-HAWK arriva più lontano.

**L'ordine di Lauda lo dice** (*dalla 0.89.0*, correzione D71). Fino alla 0.88.3 il punto 4 dell'ordine diceva soltanto «Fra Schweinfurt e Kitzingen, oltre i 15 km», e si poteva leggere come una promessa. Ora dice: «Fra Schweinfurt e Kitzingen. Oltre i 15 km le HAWK tirano: fino a 25.» (dopo l'attacco Kitzingen lancia da 25 km) La rotta e il bersaglio non cambiano: è una riga del briefing, e il volo è lo stesso.

Il voto pieno è venuto solo da Occhio spento e, dalla 0.88.2, da Colonna di Hersfeld. Il pilota non corregge, non cambia rotta e non si difende: un voto basso suo non dice che la missione è impossibile, e uno alto non dice che è facile a mano.

## 12.1.2 Le sortite si seguono

*Nodo 27, versione 0.27.0.* Partendo dalla scheda degli ordini, le sortite si seguono: quel che rompi resta rotto. Il teatro si ricorda di tutto in `replay/teatro.txt`, anche se chiudi il gioco. La scheda mostra le ore di guerra, le sortite e i pezzi fuori uso. **`R`, due volte, sulla scheda:** guerra nuova, teatro intatto.

**La guerra continua anche quando aggiornate il gioco** (*dalla 1.16.1*, correzione D118). Fino alla 1.16.0 ogni versione nuova ricominciava da un teatro intatto. Ora riprende dov'era: le stesse cose rotte negli stessi posti, le macchine perse, i ricambi consumati, le ore di guerra. Vale per le guerre salvate dalla 0.84.0 in poi. Al primo avvio la scheda lo dice, sotto il numero del reparto:

![La scheda dopo un aggiornamento: la guerra continua](../../immagini/campagna_continua.png)

| La riga sulla scheda | Che cosa vuol dire |
|---|---|
| **LA GUERRA CONTINUA DALLA VERSIONE 1.16.0** | tutto riportato |
| **LA GUERRA CONTINUA DALLA 1.16.0. 3 COSE NON SI RITROVANO: IL FILE DI PRIMA È IN replay/teatro_1.16.0.txt** (in rosso) | la versione nuova ha cambiato il teatro, e tre cose rotte non ci sono più o non si riconoscono con certezza. Restano fuori: il gioco non mette mai un danno sulla cosa sbagliata |
| **LA GUERRA DI PRIMA (1.16.0) NON SI PUÒ LEGGERE: È IN replay/teatro_1.16.0.txt** (in rosso) | il file è rovinato, è di una versione più nuova della vostra, o è di prima della 0.84.0. Si comincia da un teatro intatto, e il file è conservato |

- **La riga sparisce** quando aprite un ordine. Torna all'avvio dopo, finché non finite una sortita: è allora che il gioco riscrive `replay/teatro.txt`.
- **Il file di prima non si perde.** Se qualcosa non si riporta, il gioco ne tiene una copia accanto, col numero della versione nel nome, prima di scriverci sopra. Per riprovarla: a gioco chiuso, rimettetela al posto di `replay/teatro.txt`. Se avevate già una copia diversa della stessa versione, la nuova si chiama `teatro_1.16.0_2.txt`.
- **Se la cartella non si può scrivere**, la riga dice «RESTA IN teatro.txt»: giocate lo stesso, ma quel file non si tocca e le sortite nuove non si salvano.
- **Tornare indietro no.** La 1.16.0 e quelle di prima non sanno leggere la guerra di una versione più nuova: ricominciano da capo, e alla prima sortita ci scrivono sopra. Prima di tornare a una versione vecchia, copiate `replay/teatro.txt`.
- Libretto, obiettivi e quaderno non c'entrano con questo file: ci sono sempre, da una versione all'altra.

**Il tempo.** *Nodo 28, versione 0.28.0; dal nodo 34 anche di notte.* Fra una sortita e l'altra passano la durata del volo più almeno 4 ore (stima). L'ordine riporta data e ora vere della guerra, a partire dal 17 ottobre 1986, e si parte a qualunque ora. Dal nodo 35 la luce va avanti col volo (§12.1.3).

**Le riparazioni.** Stime, in `data/danni/riparazioni.toml`, nell'ordine di grandezza del dossier 16. Sono ore di lavoro di una squadra:

| Che cosa | Ore |
|---|---|
| camion, generatore | 2–3 |
| lanciatore, antenne del centro | 8 |
| radar, posto di comando | 12 |
| ponte (uno di circostanza) | 36 |
| radome, torrette, mezzi delle colonne | 48 |
| edifici, serbatoi, ricoveri, torri, bunker | 336 (due settimane) |
| trasformatori | 720 (un mese: in una guerra breve non tornano) |

**Le squadre.** Per tutto il teatro ci sono 3 squadre (stima), e ognuna lavora a una cosa alla volta. Vengono prima i radar e i posti di comando, poi il resto dei siti, poi le strutture; a parità, il lavoro più corto. I mezzi delle colonne li rimpiazza il parco, senza squadra.
- **Sul posto:** una squadra al lavoro è un camion accanto al relitto, e si vede. Non è nella lista dei bersagli: va trovata con la torretta. Se la colpisci il lavoro si ferma finché non ne arriva un'altra, e quella squadra non torna. Senza squadre non si ripara più niente.
- **Ricambi:** in magazzino ci sono 6 radar, 8 lanciatori, 6 antenne, 4 trasformatori e 60 mezzi (stima). Finiti quelli, il pezzo non torna.

**L'ordine già fatto.** Se l'obiettivo di un ordine è già fuori uso, la scheda lo scrive in rosso con le ore che mancano, calcolate con le squadre e i ricambi di adesso, o dice che non lo ripareranno. L'ordine non parte. Se è fuori uso solo in parte, conta quel che resta: con un HPI già rotto, «Porta aperta» chiede l'altro. Quel che era rotto da prima non vale per l'esito né per il voto.

**Il Prizrak.** Ci sono 4 macchine (proposta di gioco, per un reparto sperimentale), e la scheda dice quante ne restano. A ogni sortita parte la prima pronta.
- **Abbattuto o schiantato:** quella macchina è persa per sempre. Del pilota sceso col sedile dice il debriefing (§3.14); la campagna non lo ricorda. Finite le macchine, finisce la campagna: la scheda non dà più ordini, e resta solo `R`.
- **Danneggiato:** la macchina sta in officina per il tempo del guasto peggiore (stime): 6 ore baia o perdite di carburante, 8 idraulica, 12 torretta, 24 motore, 72 motore bruciato.
- **Rivestimento:** dopo 24 ore di rappezzo si vola, ma per due settimane la firma resta peggiore (la radice del danno, stima). Il briefing lo scrive sulla striscia.

Se le macchine sono tutte in officina, il tempo passa finché una non è pronta.

**Le colonne vanno avanti.** Nelle ore passate marciano. In fondo alla strada si fermano. Una colonna attaccata perde un'ora (stima). Per «Colonna di Hersfeld» il punto B dell'ordine si sposta dove la colonna sarà all'orario previsto: resta da scoprire se è ancora lì, perché la lista segna dov'era al decollo.

**I ponti.** Dove la strada di una colonna passa un grande fiume c'è un ponte: 9 in tutto, ricavati dall'incrocio dei tracciati OSM, non da un elenco del 1986. Sulla carta stanno coi depositi. Serve un colpo vicino: una KAB a 10 m lo interrompe al 60% (stima). Chi non l'ha ancora passato si ferma lì, anche durante il volo, finché il genio non ne getta uno di circostanza. Chi è già di là va avanti.

**I depositi.** Con due serbatoi su quattro fuori uso, il deposito di Eichhof non rifornisce più: le colonne NATO partite entro 60 km (stima) restano ferme finché non lo riparano. Vale anche per quella di Hersfeld. Le nostre colonne non ne risentono.

**La rete elettrica.** *Nodo 28.* Non è più una regola di distanza: è un grafo con 140 sottostazioni a 220 e 380 kV e 196 linee, da OpenStreetMap, senza collegamenti fra RFT e RDT (nel 1986 le due reti non erano unite). La mappa è di oggi: il 1986 è approssimato, e qualche linea può essere più recente. Da vicino, sulle carte, gli elettrodotti si vedono a tratti.
- **Sottostazioni:** ognuna è un bersaglio col suo piazzale, tre trasformatori e tre portali (pianta stimata); nella lista stanno con le centrali. Con due trasformatori fuori uso non funziona più.
- **Fonti:** una sottostazione è servita se le arriva corrente, lungo linee e sottostazioni vive, da una centrale in piedi entro 25 km o dal bordo del teatro, perché la rete continua oltre (stime).
- **Città:** prende dalle sottostazioni entro 35 km, o dalla più vicina. È al buio se nessuna di queste è servita.
- **Che cosa ne viene:** una centrale sola non spegne quasi mai niente, perché la corrente arriva da altrove; una sala macchine a terra toglie solo una fonte. Le città si spengono colpendo le sottostazioni giuste. Mancano la rete a 110 kV e il limite di potenza delle linee: la rete o c'è o non c'è.
- **Dove si vede:** sulla carta, e di notte anche dal cielo, perché la città si spegne (§12.1.3). Di giorno in volo non cambia niente, e le batterie hanno i loro generatori.

**Le batterie si spostano.** *Nodo 28.* Una batteria I-HAWK che ha sparato, senza aver perso niente, cambia posto fra una sortita e l'altra: da 8 a 20 km, su terreno piano, lontano dalle città grandi. La più vicina a una batteria che ha perso tutti gli HPI, entro 60 km, si avvicina di circa 15 km al buco (stime). L'intelligence lo sa **una sortita dopo**: carta, `F3` e lista mettono la batteria dov'era, e la striscia del comando avvisa «BATTERIE MOSSE: CARTA VECCHIA». Il primo avviso vero può essere il Relyef o un lancio. Al debriefing la carta mostra dov'era davvero. Se la batteria è il bersaglio dell'ordine, il punto B la segue: l'ordine ha la sua ricognizione.

**Il fumo.** Mezzi ed edifici colpiti bruciano per 20 minuti, i serbatoi per 6 ore (dossier 16 §6.7, durate stimate): i serbatoi si vedono ancora alla sortita dopo. Il fumo è una guida da lontano, entro 40 km, ma non nasconde niente alla torretta.

**L'allarme.** Una bomba che rompe un pezzo di un sito mette in allerta tutte le batterie: dopo 20 secondi e per 3 minuti valutano e lanciano più in fretta, con i tempi dell'allerta ESM (stima). Il secondo passaggio sullo stesso sito costa di più. Senza quei 20 secondi il pilota di prova veniva abbattuto subito dopo la prima bomba; col ritardo il suo volo finisce come prima.

**Che cosa si vede.**
- **Sulle carte** (briefing, debriefing, `F3`): una croce nera su ogni pezzo fuori uso; una città senza corrente è annerita, dentro un riquadro. In volo, su `F3`, vedi solo quel che era rotto al decollo. Il resto lo sai al debriefing.
- **Nel briefing:** sotto il profilo della rotta (*fino alla 1.11.0* sopra la legenda e i comandi, che copriva: D97), una striscia del comando con al massimo tre notizie, in ordine: rivestimento rappezzato, centro muto, radar nemici persi, batterie in moto, ponti interrotti, città al buio, colonne senza carburante.
- **Nella lista dei bersagli:** «fuori uso» sugli elementi, «colpito: N fuori uso» sui luoghi.

**Il replay.** Il nastro porta con sé lo stato del teatro al decollo: un volo si rivede nello stesso mondo, e rivederlo non cambia la guerra. I nastri precedenti alla 0.27.0 non si leggono più.

**Che cosa manca ancora.**
- **Pilota e carriera:** il debriefing dice che fine ha fatto il pilota, ma la campagna non ha un pilota suo né una carriera.
- **Strade:** si interrompono solo ai ponti sulle strade delle colonne, e le colonne non cercano un'altra strada.
- **Difese:** si spostano solo gli I-HAWK; il TPS-43E e il centro restano dove sono.
- **Siti accesi:** con un sito acceso le strutture del catalogo su quel sito lasciano il posto agli elementi della difesa: un pezzo rotto vale nel modo in cui è stato rotto.

## 12.1.3 La notte

*Nodo 34, versione 0.34.0.* Quasi tutte le missioni partono di notte. Sul briefing, sotto la carta, leggi che cielo trovi: `LUNA PIENA 40` (fase e altezza), `LUNA IN ECLISSE`, `SENZA LUNA` o `SOLE 30`.

**Il cielo è quello vero.** Sole e Luna hanno posizione e fase calcolate per data, ora e luogo, e l'illuminamento viene dal dossier 07. La Luna piena alta dà circa 0,2 lux, le sole stelle 0,0002: mille volte meno.

**L'eclissi è storica.** Il 17 ottobre 1986 c'è stata davvero un'eclissi totale di Luna, con massimo alle 20:18 ora dell'Europa centrale, totalità di 1 ora e 14 e fase parziale di 3 ore e 36. Fra le 19:41 e le 20:55 circa, quindi, la notte è buia nonostante la Luna piena: la «Colonna di Hersfeld» ci vola dentro. Quanta luce resta in totalità è una stima.

**La torretta di notte.** La TV è cieca, e il canale va cambiato a mano (capitolo 7).

**Le luci a terra** (proposta di resa, non un censimento):
- **Città:** punti gialli e bianchi, più fitti nelle grandi. Si vedono anche oltre la foschia che copre il terreno.
- **Aeroporti e basi:** file bianche sulle piste, lampioni attorno ai siti.
- **Colonne:** un punto rosso fioco per mezzo, le luci da colonna.
- **In guerra aperta** (§12.1.1): le città sono oscurate, ne resta acceso un punto su tre, e piste e siti si spengono. Una città **senza corrente** (§12.1.2) si spegne del tutto, anche in volo, nell'istante in cui cade la rete.

**La luce che si muove.** Scoppi, incendi, motori dei missili e il nostro postbruciatore illuminano terreno e modelli attorno a loro. Di notte un postbruciatore si nota, e un serbatoio in fiamme rischiara la campagna per più di un chilometro (dossier 16 §7.13). Il fumo di notte si vede quanto il terreno, non è più chiaro.

**Il tettuccio.** Gli stealth veri (F-117, F-22) hanno un film metallico sottile sul tettuccio, oro o ossido di indio e stagno, che riflette il radar ed è trasparente (dossier 01): quindi il Prizrak **non è oscurato**. Quanta luce passi non l'ho trovato: stimo il 75%. Di notte la vista dalla cabina è un po' più scura della vista esterna; di giorno non si nota, perché l'occhio si adatta.

*Nodo 35, versione 0.35.0.*

**Il cielo va avanti.** Sole, Luna, fase ed eclissi si ricalcolano ogni dieci secondi di volo. Una sortita lunga al tramonto comincia col Sole e finisce con le stelle, e chi entra nell'eclissi la vede arrivare.

**Quanto è buio.** Il livello di luce non è più scelto a occhio: viene dalla legge di Ward (1994), che tiene sullo schermo le soglie di contrasto dell'occhio, e dalla luminanza del terreno misurata sulla palette. Le ipotesi sono uno schermo da 100 cd/m² e la riflettanza dell'erba. La notte è molto più scura di prima:

| Luce | Lux | Livello |
|---|---|---|
| Crepuscolo civile, fino al Sole a −6° | da 3,4 in su | come il giorno senza Sole: 9 |
| Sole a −8° | 0,35 | 4,4 |
| Luna piena alta | 0,18–0,25 | 3,7–3,9 |
| Quarto di Luna | 0,02 | appena sopra 3 |
| Stelle, eclissi totale | 0,002 e meno | 3, il nero dello schermo |

Sotto il livello 4 il terreno è nero: di notte senza Luna fuori si vedono solo le luci, le stelle e la foschia sull'orizzonte. Per il resto ci sono la torretta e il Relyef. La taratura dipende dallo schermo e dalla stanza: se la tua notte è troppo nera o troppo chiara, in `data/scenari/luce.toml` c'è `ld_max`, ma cambia l'impronta dei dati.

**Le ombre.** Col Sole o la Luna sotto i 35° il rilievo fa ombra sul rilievo, e tutti i modelli a terra hanno la loro ombra a retino, entro 8 km. Sotto i 2° e mezzo le ombre dei modelli non si disegnano più. Una Luna in eclissi non fa ombre.

**Il tramonto.** Il disco del Sole si vede, rosso quando è basso, e l'orizzonte si arrossa dalla sua parte, da 5° sopra a 6° sotto. Il cielo passa dai colori del crepuscolo a quelli della notte durante il crepuscolo nautico, senza scatti.

**I riflessi.** Di notte i due MFD accesi si riflettono fiochi sul vetro davanti, e si vedono solo sul buio. Un MFD spento non si riflette.

**La carta di notte.** `F3` è carta vera, non uno schermo, quindi di notte non brilla: senza luce si indovina appena. Con `J` accendi la lampada rossa della cabina. Il foglio si legge, ma quel che è stampato in rosso sbiadisce. La lampada costa la vista: fuori resta il 60, il 40 o il 25% della luce, secondo la posizione della manopola, e torna in due minuti dopo averla spenta (stima).

**I bengala.** Se di notte una bomba cade entro 5 km da un sito o da una colonna, dopo 45 secondi salgono i bengala: sei al massimo, uno al minuto, sparsi attorno al punto. Sono il proiettile M485 da 155 mm: 1 000 000 di candele, 120 secondi, 5 m/s di discesa, scoppio a 600 m. Sotto c'è qualche lux, e la TV torna a vedere (`POCA LUCE`), entro circa 500 m dal centro. Nel campo della bassa luminosità un bengala fa un disco bianco e toglie il contrasto. Quando e quanti ne tirano è una proposta di gioco. Dal nodo 36 la luce serve anche a chi guarda dal suolo: sotto un bengala, o con la Luna, ti vedono meglio (§12.1.4).

**Che cosa non c'è ancora:** il tettuccio visto dagli altri; le ombre nel terreno oltre la griglia; i bengala illuminanti nostri, che sono carico (le cartucce di contromisura ci sono dalla 0.83: capitolo 10, §10.12); luci di città su quote e strade reali; l'illuminazione dei valichi del confine; una missione notturna volata per intero. Il traffico stradale c'è dal nodo 41 (§12.1.5).

## 12.1.4 Il tempo

*Nodo 36, versione 0.36.0.* Il cielo non è più sempre sereno. Sul briefing, nel punto Meteo dell'ordine, leggi la **previsione**: «7/8 di nubi, base 350 m, visibilità 6 km, vento 3 m/s». È una previsione del 1986: la base sbaglia di una classe una volta su cinque, la visibilità una su quattro (dossier 07 §3.8).

**Da dove viene.** Sei regimi si succedono in un ciclo di 5–6 giorni, con durate casuali: sereno, strato basso, prefrontale, settore caldo, fronte freddo, postfrontale (dossier 07 §3.3). Sono tarati sulle ore di Fulda in ottobre (ERA5, dossier 07 §2.2):

| Ore con | ERA5, ottobre | Il gioco, su un anno |
|---|---|---|
| Nubi basse ≥ 5/8 | 47% | 50% |
| Sereno, meno di 2/8 | 15% | 9% |
| Pioggia | 15% | 21% |
| Nebbia | 7% | 6% |

Sereno e pioggia restano un po' fuori: il gioco ha meno cielo limpido e più pioggia del vero. Il tempo dipende solo dal giorno e dall'ora: due sortite alla stessa ora trovano lo stesso cielo, e un nastro si rivede col suo. Sul 17 ottobre il generatore dà sereno dalla mattina, con qualche cumulo la notte prima, quindi l'eclissi si vede; dal 18 il tempo peggiora. «Porta aperta» ha il cielo fisso, per scelta: è la prima missione, e il volo di prova.

**Che cosa fa:**
- **Nubi:** si vedono da sotto, da sopra e da dentro. Da sopra coprono il terreno, da sotto il cielo, e dentro non si vede niente. Di giorno fanno ombra sul terreno.
- **La forma delle nubi** (*versione 0.70.0*). Ogni strato ha la forma del suo genere, dalla quota e dallo spessore. I **cumuli** (fino a 6/8, spessi fra 800 m e 6 km) sono cupole col volume: base piatta e scura, fianchi in ombra dalla parte opposta al Sole, cime chiare e a bozzi; si vedono da lontano, uno dietro l'altro. Gli **strati** coprono a onde larghe: da sotto sono più scuri dove piove, da sopra hanno un rilievo basso che prende il Sole. I **cirri** (sopra i 5 500 m) sono veli a fili, nel verso del vento: non coprono mai del tutto e non nascondono niente. Le ombre dei cirri sul terreno sono leggere. La forma è solo da vedere: quanto copre una nube, per la torretta, il laser e la luce, è lo stesso di prima.
- **Quel che sta a terra** (*versione 0.70.0*). Mezzi, lanciatori, radar e strutture si posano sul suolo come lo si vede, non su quello calcolato: da lontano il terreno si disegna a triangoli più larghi, e un oggetto posato sul suolo vero sprofonderebbe o resterebbe sospeso. Un mezzo si inclina col pendio sotto di lui; una struttura sta all'angolo più basso, interrata dal lato a monte come una fondazione, e non galleggia mai dal lato a valle. È solo aspetto: linee di vista, radar e colpi usano il suolo vero, che da vicino è lo stesso.
- **Un solo tempo per tutto.** Le nubi che vedi, la pioggia che vedi e quello che vede il radar meteo vengono dallo stesso stato: un temporale è un cumulonembo col suo volume, alto quanto la cella, con l'incudine spinta dal vento in quota, nel punto in cui il radar mostra la cella, e cresce e si spegne con lei. Sotto la base cade la pioggia: un velo grigio che sta dove il radar vede le chiazze dello strato e i nuclei delle celle, e da nessun'altra parte. Una prova lo controlla.
- **DETTAGLIO DELLE NUBI** (in OPZIONI, GRAFICA). PIENO, di serie, disegna i cumuli col volume; SEMPLICE li disegna piatti, come gli strati, e costa meno. I temporali hanno sempre il loro volume. Su questa macchina, con i cumuli pieni, un'immagine costa intorno ai 35–50 ms invece di 15–30 (misura del 7/11/2026, una sola macchina).
- **Luce:** il coperto taglia Sole e Luna (a 8/8 ne resta un quarto) e dimezza la luce delle stelle. La TV e il BL ne risentono.
- **Torretta e laser:** una nube sulla linea di mira li ferma tutti, termico compreso. Sull'immagine compare `NUBE`, il punto va in memoria per 8 secondi come dietro le baie, e il laser non arriva. Chi vola sotto lo strato vede, ma da più vicino e più in fretta.
- **Visibilità:** la foschia del tempo entra nel contrasto e nel riconoscimento di TV e BL.
- **Pioggia:** righe sul vetro; bagna tutto, e nel termico il contrasto quasi sparisce.
- **Nebbia:** le notti serene senza vento, da dopo l'una fino a metà mattina, a banchi nelle valli. Dall'alto è bianca, le colline restano fuori. Quote e cime sono rispetto al suolo medio del teatro, 350 m: il Rhön buca gli strati bassi.
- **Termico:** il bilancio delle temperature tiene conto del coperto e del vento del regime. Col coperto la corazza non si scalda più e il contrasto resta piccolo tutto il giorno (entro 1 K dai 14 K del dossier).
- **Turbolenza:** viene dal vento del regime. A «Porta aperta» resta quella della missione.

**Chi ti vede a occhio.** Ogni batteria ha chi guarda il cielo, col modello di Andrews (dossier 07 §5.2): conta quanto sembri grande, quanto sei lontano, la visibilità e la luce sul tuo aereo, secondo la soglia dell'occhio. Se ti vedono, la batteria va in allerta e il centro sa dove sei, anche senza radar. Tu non lo sai: lo leggi nel debriefing («visto a occhio»). In pratica:
- di giorno, a 1,5 km, ti vedono in meno di un minuto; al buio, a 3 km, no;
- di notte il **postbruciatore** si vede da lontano;
- sotto un **bengala** sei più visibile che al buio, quindi ora i bengala lavorano anche contro di te;
- le nubi e il rilievo coprono.

Le aree dell'aereo (12 m² di fronte, 70 m² da sotto) e il β degli osservatori (50 000, 140 000 in allerta) sono stime.

**Le colonne guardano** (*nodo 40, versione 0.40.0*). Le colonne NATO in marcia hanno chi guarda il cielo, con meno occhi di una batteria (un terzo: stima). Se ti vedono lo dicono al comando, e l'allerta arriva con un minuto in più. Non sparano ancora.

**Il vento** (*nodo 39, versione 0.39.0*). Ora sposta l'aereo: conta il vento della tua quota, che cresce salendo fino al getto a 10,5 km (25 m/s, mediana di ottobre a Meiningen) e gira di 30°. Da dove viene dipende dal regime. Il SAU corregge la deriva da solo, volando di traverso; il vettore velocità dell'HUD è quello sul terreno, e sta da una parte; sulla pagina NAV leggi `VENTO 240/12`, finché il Doppler funziona. A **«Porta aperta»** l'aria resta ferma: è il cielo di riferimento.

**Il vento e le bombe.** Dalla 0.73 le bombe lo sentono (capitolo 9, §9.4; volume 2, capitolo D1). Fino alla 0.75 il consenso allo sgancio e l'indice non lo sapevano; dalla 0.76 conoscono il **vento misurato** dal Doppler e dall'inerziale all'altezza dell'aereo, col loro errore (capitolo 9, §9.10): resta l'errore degli apparati e del vento che cambia sotto di voi, 20–40 m su una caduta da 1000 m. La KAB col laser corregge. Dalla 0.76 anche «Porta aperta» ha il suo vento, 4 m/s da ovest.

**Temporali.** Nascono nei fronti freddi, di più d'estate, e vivono fra mezz'ora e un'ora, andando col vento di 3 km. Dentro una cella la turbolenza è forte, non si vede a 600 m, la torretta e il laser si fermano, e il ghiaccio si forma più in fretta. I lampi si vedono da lontano e di notte disturbano il BL. Si vedono da fuori come grandi cumulonembi, con la pioggia sotto, dove il radar meteo li mostra. La regola dei piloti è stare a 20–40 km; il radar meteo le trova.

**Il ghiaccio.** Si forma nelle nubi fra 0 e −20 °C, se la superficie resta sotto zero: il riscaldamento cinetico la scalda di 24 K a 850 km/h, quindi è un guaio di chi vola piano. Aumenta la resistenza; si scioglie quando la superficie torna sopra zero. L'effetto sui materiali assorbenti non si conosce: la firma non cambia.

**Le scie.** Sopra una certa quota lasci la scia, secondo il criterio di Schmidt-Appleman: dipende da temperatura, quota e umidità, a ottobre di solito sopra gli 8–9 km. **Tu non la vedi** (come il pilota dell'U-2 del dossier 07), ma da terra ti vedono da decine di km; senza Luna, no. Il debriefing te lo dice dopo: `Scia per 120 s`. Col postbruciatore è un po' meno probabile.

**La pioggia sui radar.** La pioggia attenua i radar nemici secondo la banda: in banda X, che è quella degli HPI, un temporale li accieca oltre la cella; la banda S non se ne accorge. Si può volare dietro una cella.

**La foschia sul laser.** Il raggio va e torna: con 3 km di visibilità arriva a poche migliaia di metri, con 10 km a una dozzina. Oltre, sull'immagine compare `FOSCHIA` e il laser non serve. La soglia del cercatore non si conosce: è una stima.

**Pioggia, grandine, appannamento** (*nodo 40*). La pioggia fa anche eco nei radar nemici: attorno a un aereo piccolo come il tuo può coprirlo, soprattutto in banda X. Nei nuclei più forti la **grandine** rovina il rivestimento, e ti vedono di più. Scendendo da quote fredde in aria umida il **vetro si appanna**, come la finestra della torretta, finché la pelle non si scalda: in volo veloce è questione di poco. Il ghiaccio, oltre alla resistenza, toglie spinta e fa ritardare l'anemometro (`PITOT GHIACCIO` sulla pagina AVI, `GHIACCIO` sull'Ekran).

**Che cosa il tempo non fa ancora:** i fronti non hanno una geografia; un cambio di regime avviene di colpo; il consenso allo sgancio e l'indice conoscono solo il vento misurato all'altezza dell'aereo; niente neve.

## 12.1.5 Il mondo là fuori

*Nodo 37, versione 0.37.0.* Tutto il teatro ha città, paesi, fattorie, strade, ferrovie, elettrodotti, fabbriche, basi e il confine interno. Serve a orientarsi: un paese, una chiesa o una linea di tralicci si riconoscono dall'alto e sulla torretta.

**Quanto è vero.** Le posizioni di strade, chiese, castelli, stazioni e di molti oggetti con nome sono reali, ma vengono da carte di oggi, ripulite del più recente dove si sa. Gli abitati seguono la copertura del suolo del 1990 e la direzione delle strade, ma le singole case sono generate: la tua casa non è lì. Le basi hanno una disposizione tipica, non la pianta vera.

**Che cosa ti può far male.** Ciò che è alto 25 m o più è un ostacolo: tralicci, antenne, campanili, ciminiere. Ci si sbatte contro, e il Relyef li vede. Le linee elettriche si possono seguire con gli occhi: i tralicci stanno sul tracciato, circa ogni 380 m.

**Che cosa non fa.** Questi oggetti non fermano il laser. La bomba invece sì: scoppia sul primo tetto che incontra, e lì non fa cratere (§12.1.5, nodo 43).

**Il mondo cambia con la tensione** (*nodo 122, versione 1.16.0, regola `lotti_122`*). Fino alla 1.15.0 un deposito era lo stesso in pace e in guerra. Dalla 1.16.0 i mezzi a terra possono esserci o no secondo la situazione (§12.1.6), il giorno e l'ora del decollo. Per ora succede in un posto solo, il **deposito di carburante di Eichhof** (50,86° N, 9,72° E, a ovest di Bad Hersfeld):

| Situazione | Che cosa si vede a Eichhof |
|---|---|
| **Guerra fredda** | di giorno un paio di autobotti: una sotto la pensilina di carico, a volte una seconda, una in sosta. Di notte nessuna |
| **Crisi** | la pensilina è piena, la fila arriva quasi al cancello, e accanto al posto di guardia ci sono due tende. Anche di notte |
| **Guerra limitata** | il piazzale è quasi vuoto. I mezzi sono sparsi ai margini del bosco, a due chilometri: un'autobotte sotto una rete mimetica, un camion telonato poco più in là, un'altra autobotte da sola |
| **Guerra convenzionale** | come sopra, e ne restano meno |

- **Lo stesso giorno dà la stessa risposta.** Se rifai la sortita, trovi gli stessi mezzi. Cambiano con il giorno, con la situazione e, in guerra fredda, con l'ora del decollo. In volo non compare e non sparisce niente.
- **Sono oggetti come gli altri.** Si vedono, si fotografano col ФКП, entrano nel fascicolo del bersaglio, si colpiscono. **Un mezzo distrutto resta distrutto** nella sortita dopo, anche se quel giorno non ci sarebbe stato: trovi il relitto. Vale finché dura la campagna, anche se nel frattempo aggiornate il gioco (dalla 1.16.1, §12.1.2). Le autobotti portano carburante: una che scoppia può far saltare tutta la fila.
- **Sono militari o civili**, e il conto dei civili (§12.5) lo sa.
- **I nastri di prima** della 1.16.0 si rivedono nel mondo di allora, senza questi mezzi.

*Quanto è vero.* Il deposito c'era; i tipi di camion anche. Quanti fossero, dove e in che ore è una stima, e i posti di dispersione nel bosco sono una proposta di gioco (volume 3, capitolo 6). Le autobotti sono M49, 4540 litri su un camion M35. Come si scrivono: volume 2, §E3.3.9.1.

**Il traffico** (*nodo 41, versione 0.41.0*). Sulle strade girano auto, camion, furgoni e autobus; sulle ferrovie i treni; sui fiumi grandi i rimorchiatori. Oltre il confine ci sono Trabant, Wartburg e IFA. Di quanti sono deciso io (densità: stima; il dossier non ha trovato i conteggi del 1985), ma seguono l'ora: punte al mattino e alla sera, poca gente di notte, meno nel fine settimana. E seguono la guerra: alla prima sortita c'è ancora gente per strada, dopo le strade si svuotano e i treni si fermano quasi tutti. Di notte vale l'oscuramento: fanali fiochi.

**Il cielo** (*nodo 48, versione 0.48.0*). Sopra di te c'è il traffico civile di un giorno vero del 1986, e ogni aereo vola perché ha un orario:

- **Il corridoio per Berlino.** Pan Am, British Airways e Air France, solo loro, passano proprio da Fulda ed entrano nella RDT a Mansbach. Stanno sotto i 10 000 piedi, larghi 32 km: migliaia dispari verso Berlino, pari verso Francoforte. Lufthansa non può entrarci.
- **Francoforte verso nord.** Hannover, Amburgo e Brema passano da Fulda in salita o in discesa.
- **I sorvoli nord-sud,** molto più in alto, fra 7500 e 11 000 m.
- **La posta di notte.** Nelle notti feriali gli aerei arrivano a Francoforte verso mezzanotte e ripartono dopo le 00:30. Fra le 2 e le 5 il cielo è quasi vuoto.
- **La RDT ha i suoi voli,** Interflug e Aeroflot sulle sue aerovie. Nessuna aerovia civile attraversa il confine interno, tranne il corridoio.
- **L'aviazione generale,** qualche Cessna di giorno fra Fulda-Jossa e Kassel.

Sopra Fulda passano circa 160 aerei in un giorno feriale, con un picco di una dozzina l'ora al mattino. Il sabato e la domenica ce ne sono meno, e la posta non vola. D'estate crescono i charter. Un aereo fa più tratte al giorno: arriva, resta allo scalo e riparte, e un ritardo si trascina sul volo dopo. Sono gli stessi aerei e gli stessi orari ogni volta che rifai la stessa missione, e cambiano con il seme e con il giorno.

Di notte li riconosci dalle luci: rossa a sinistra, verde a destra, bianca in coda, il lampeggiante rosso e gli strobo. Sotto i 10 000 piedi hanno anche il faro. Di giorno, da lontano, sono un puntino. Li regola **VOLI CIVILI** nelle opzioni, scheda MONDO.

**Quanto è vero.** I numeri di volo e gli orari del corridoio e di Francoforte vengono da orari del 1983: nel 1986 possono essere cambiati. Le aerovie sono del 1968–78. I flussi che non hanno orario sono una stima tarata sui totali, con un margine del ±50%.

**I nomi** (*dalla 0.94.0*). Le compagnie qui sopra sono quelle vere del 1986, e i loro voli seguono le loro aerovie e i loro orari. Nel gioco, però, si mostrano con **nomi inventati** in stile d'epoca: nella striscia della radio, nel goniometro, nel registro, nel debriefing, nelle prove e nel replay. Il numero del volo resta. Che cosa è inventato e che cosa no: capitolo 10, §10.16.

**I radar li vedono** (*nodo 49, versione 0.49.0*). Ogni radar della difesa NATO ha ora il cielo intero davanti, e due radar civili (Neunkirchen e Deister) guardano per Francoforte.

- **Chi ha il transponder risponde.** Tutti i civili rispondono: col codice e la quota, si vedono anche oltre la portata del primario e anche di traverso. Tu non hai transponder: di te esce solo l'eco, se esce.
- **Il quadro di un centro.** I radar danno le tracce, il centro le fonde e le confronta coi piani di volo. Francoforte mette il nome appena il transponder risponde; il centro militare, MCC Lauda, ci mette da 1 a 3 minuti. Chi non risponde resta **ignoto**. Sono stime del dossier 23.
- **Nasconderti fra gli altri.** Dentro la cella di un radar, fascio e distanza, due aerei fanno un'eco sola, quella del più forte. Se stai entro poche centinaia di metri da un aereo di linea, la tua eco non esce, tranne circa una battuta su tredici. Lontano, a 100 km, la cella è larga quasi 2 km. Col radar a onda continua della batteria (CWAR) serve anche la stessa velocità verso il radar, e un 3D come il TPS-43E separa in quota. Nessuno l'ha mai fatto davvero in guerra fredda: sei tu a volerlo, e tenere la posizione è difficile.
- **Quando esci di lì, compare un'eco nuova.**

Le batterie reagiscono solo a chi non risponde all'IFF e non è stato annunciato. Non sparano agli aerei di linea. Nel debriefing vedi per quanto sei stato una traccia ignota per il centro, e quante battute ti ha coperto il traffico (*dalla 0.94.0* per tutti i radar che guardavano, §12.5); nel replay, i voli e il quadro del centro (§15).

**Chi guarda il quadro** (*nodo 50, versione 0.50.0*). Davanti a ogni quadro c'è una persona, e un'eco ignota per lei è normale.

- **Il controllore civile** non guarda un'eco che dura meno di tre giri d'antenna. Poi ci può fare caso, con più facilità se il settore è scarico. Se sei un jet che taglia le rotte in uso, se ne accorge quasi sempre entro due minuti. Può avvisare un volo che ti viene incontro e farlo virare, ma spesso non lo fa. A volte chiama i militari: di notte e nei festivi molto meno, e la chiamata arriva minuti dopo. A quel punto la difesa si mette all'erta, senza sapere dove sei. Dalla 0.102.1 non lo fa per un aereo di linea che uno dei suoi radar vede oltre la portata del secondario, dove dice il suo piano: per lui è un volo noto (capitolo 10, §10.2).
- **Il centro militare** guarda ogni traccia che resta ignota, dopo aver controllato IFF e piani, e la passa al settore. Dal nodo 53 il settore alza i caccia (più sotto, «Se nessuno sa dire chi sei»); dal nodo 72 l'E-3 gli dà anche la sua traccia (capitolo 6, §6.4.1).
- **Echi falsi.** Ogni radar ogni tanto vede qualcosa che non c'è, che dura qualche minuto e fa traccia. Una batteria può perdere tempo a valutarlo e tenerci sopra l'illuminatore mentre tu passi. Non si aggancia e non lancia: dietro non c'è niente.
- **Tracce confuse.** A meno di 1,5 km da un aereo di linea la tua traccia può finire sotto la sua etichetta e sparire dal quadro; quando vi separate è una traccia nuova, da guardare da capo.
- **Transponder guasti.** Circa un volo su duecento non risponde, e l'ha detto. Lo si riconosce solo perché sta dove dice il suo piano; se gli voli vicino, puoi prendere il suo nome.

**L'altra parte** (*nodo 50*). Anche la RDT e i sovietici hanno i loro radar e i loro centri: COTTBUS, civile, e ZGS FUERSTENWALDE, militare, con P-37, P-18 e P-19. Quasi tutte le posizioni sono una stima. I radar metrici come il P-18 ti vedono molto meglio di quelli NATO: il tuo rivestimento lì non serve. All'est gli aerei occidentali non rispondono all'interrogatore: si riconoscono solo per posizione, se hanno un piano che passa di là. *Dalla 0.94.0* un piano spiega un'eco sola: se voli accanto a un aereo del corridoio, lui ha il nome e tu resti ignoto (capitolo 10, §10.16). Dall'altra parte del confine nessuno si preoccupa di chi non risponde: sei un problema solo dalla parte loro.

**ZGS di solito ti vede già dal primo minuto.** Dal nodo 57 sa che c'è una sortita speciale: nel corridoio o su una via sicura non chiede niente; fuori ti chiede il codice, e se non rispondi o sbagli sei un ignoto come gli altri, e alzano i caccia (§12.1.1, «I nostri e l'autenticazione»). In guerra aperta questa pazienza non c'è: se per loro resti una traccia ignota, si alzano lo stesso; il Parol' acceso col codice giusto ti fa riconoscere (più sotto).

Nel debriefing vedi quando un centro ha avuto la tua eco, chi ci ha fatto caso e quanti echi notati erano falsi. In volo non senti niente di tutto questo.

**Da piazzola a piazzola** (*nodo 51, versione 0.51.0*). Ogni volo parte dalla sua piazzola, rulla, aspetta il suo turno e decolla. All'arrivo gira in pila se serve, atterra su un finale a 3 gradi, rulla e si ferma; resta lì spento fino al volo dopo. A Francoforte circa un volo su tre passa dalla pila, e la pista ha il suo ritmo. Dalla 0.52 ci sono un piazzale e un raccordo di cemento: dalla piazzola al raccordo, lungo il raccordo fino alla testata, e al ritorno fuori dalla pista oltre la sua metà. La pianta è stimata: dietro gli edifici, a lato della pista, nel senso del traffico. **I piazzali veri non si sono trovati**. A Francoforte, Norimberga, Lipsia, Erfurt e Kassel posizione e asse vengono dal catalogo dei luoghi, così i voli atterrano sulla pista che si vede.

**Quando qualcosa va storto.** Ogni tanto un volo non parte, parte tardi per un guasto, torna indietro, spegne un motore, va all'alternato per un malato, riattacca. Con la nebbia gli arrivi girano fino a mezz'ora, poi vanno a Colonia, Stoccarda o Norimberga, e di lì l'aereo riparte: tutto il resto della sua giornata cambia. Chi ha un'emergenza mette 7700 sul transponder. Sono i tassi del dossier, in gran parte moderni o americani e quindi solo ordini di grandezza: pochi voli al giorno. **IMPREVISTI DEI VOLI** nelle opzioni, scheda MONDO, li moltiplica.

**Separati.** In crociera due voli non si avvicinano a meno di 5 miglia e 1000 piedi. In salita e in discesa ci pensa il controllore, e uno vira. Il ritardo arriva al volo dopo della stessa coda, se lo scalo non basta.

**Non sei al sicuro da loro.**

- **Urto.** Nessun dado: se le due sagome si toccano è finita, per te e per loro, e **non si può più negare niente**. Nel 1986 nessuno ha il TCAS.
- **Quasi incontro.** Sotto i 300 m te lo segna il debriefing. Chi vola può vederti: di giorno quasi sempre, di notte a luci spente poco. Se ti vede lo dice al controllore, che può passarlo ai militari. *Dalla 0.94.0* quel rapporto, da solo, è routine; è un testimone solo se coincide, entro 15 minuti e 40 km, con una tua traccia ignota o con un allarme per te (capitolo 10, §10.16).
- **Scia.** Dietro un aereo di linea, fino a poco meno di 3 minuti, restano due vortici che scendono lentamente fino a qualche centinaio di metri sotto la sua rotta. Dentro si balla e l'aereo rolla: il tuo è piccolo, e sotto un 747 è peggio. Sopra la sua rotta non succede niente: è il posto migliore se vuoi stargli vicino.

**In cuffia** (*nodo 52, versione 0.52.0*). Il cielo parla, e la radio R-862 lo ascolta: `F8`, pannello in basso, oppure pagina **NAV**, **RAD**, ultimo campo di **CAM**.

- **La scheda.** Venti canali preimpostati: Rhein, Frankfurt Control, Radar, Departure, Tower, Ground, l'ATIS, Berlin Center, Schoenefeld, Norimberga, Langen, la torre di Nohra e la guida dei caccia delle due parti. **SOCCORSO** è il 121,5, che non è nella scheda: dalla 0.84.3 la leva ha tre posizioni, spento, ascolto insieme al canale scelto, ascolto e trasmissione (§12.1.1). **VOLUME** a zero spegne la radio.
- **La striscia.** Quel che si sente si scrive mentre lo dicono, in alto, in tutte le viste: in ambra chi parla da terra, in verde i piloti, in rosso il soccorso. In cuffia ci sono fruscio e scatto, e le voci del punto qui sotto; con le voci spente, un borbottio.
- **Le voci** (*nodo 63, versione 0.67.0*). In onda si parla la lingua del posto: russo i nostri, tedesco i civili dell'est, inglese all'ovest. La striscia resta in italiano e dice lo stesso. Le voci sono sintetiche (Piper, voci libere), messe in fila parola per parola: un nominativo e un numero si sentono cifra per cifra, come in radio. Una frase che il frasario non conosce resta un borbottio. *Dalla 0.94.0* le compagnie hanno nomi inventati, e la voce li dice (fino alla 0.98.0 li saltava e si sentiva solo il numero). I nastri di prima della 0.94.0 dicono i nomi d'allora. Dove si sente male le parole si perdono. Si spengono in OPZIONI, GENERALE, VOCI DELLA RADIO. Il russo è nostro e alla buona: è da far rileggere a chi lo parla.
- **Dipende da dove sei.** La radio vede in linea retta, e la Terra è curva. Basso senti **i piloti in alto e non i loro controllori**: mezza conversazione, ma dal read-back capisci l'ordine. Alzandoti senti anche la terra. Dietro un crinale la voce è sporca e perde parole, oltre si chiude.
- **È tutto vero.** Nessuna frase è messa lì. Se leggi «BLUE MERIDIAN 630, SCENDA LIVELLO 90» quell'aereo sta scendendo a livello 90, e puoi andarlo a vedere. La pista, il vento e il QNH sono quelli del tempo che c'è; l'ATIS è un bollettino meteo gratis. Il QNH è una stima: il modello del tempo non ha la pressione.
- **Quando va storto si sente.** MAYDAY, con il settore che tace per due minuti. PAN PAN per il malato a bordo. Riattaccate, uccelli, nebbia e alternato. Chi ha perso la radio lo chiamano, poi su 121,5. Due che parlano insieme fanno un fischio, e il controllore chiede di ripetere. A volte un pilota ripete male, e il controllore quasi sempre lo corregge.
- **Gli ordini passano di qui.** Il volo vira quando ha ripetuto l'ordine: chi ha perso la radio non vira.
- **Se si accorgono di te.** Non senti «scramble»: senti gli effetti. Un controllore che avvisa di traffico sconosciuto, un pilota che racconta di un aereo vicino senza luci. Dopo che i militari sono stati avvisati, a volte una chiamata su 121,5 a un aereo non identificato, con la posizione **che ha la traccia, non quella vera**. Se la traccia punta a est, davanti c'è BRASS MONKEY. Può anche essere un eco falso.
- **Il goniometro** (*nodo 55*). Un cercatore VHF: dice **da dove viene** quel che senti, senza quota né distanza, con un errore fino a ±8°, il doppio se la voce è sporca. Non emette. Sull'HUD, finché parla e per 3 s dopo, un tratto verticale sulla direzione col nome di chi parla; fuori dal vetro, una freccia sul lato con nome e prua. Se la voce è sporca, al posto del nome c'è un `?`. **Se chi parla è un aereo abbastanza vicino da vederlo guardando lì, una cornice sull'aereo vero**: di giorno un civile fino a 25 km e un militare fino a 12; di notte le luci di un civile fino a 30 km e un militare spento solo a 1,5 km; mai oltre la visibilità del momento. Due che parlano insieme confondono l'ago: niente. Colpita la radio, il goniometro è perso. Pagina **NAV**, **RAD**, campo **GON** con **CAM**, poi **+** e **−**: `OFF`, `RIL` solo la direzione, `COR` anche la cornice. Portate ed errori sono stime; il goniometro stesso è una scelta di progetto (nessuna fonte per l'R-862), come questo modo di mostrarlo.
- **Il tasto.** Il 5 sulla manetta emette, solo con la leva **SILENZIO** abbassata. Chi è in frequenza sente uno scatto e chiede chi è, e il fatto resta nel debriefing. Rispondere a parole non si può.

Le frequenze non sono del 1986: la più recente che si è trovata è del 1975, alcune sono inventate, e i settori sono rettangoli ricostruiti. Le stime e le fonti stanno in `data/traffico_aereo/radio.toml`. Che l'R-862 senta la banda civile è una scelta di progetto: nessuna fonte lo conferma. I ritmi sono quelli che nascono dai voli: a Francoforte sulla torre 3–4 trasmissioni al minuto come nel dossier, a terra e al radar 2–3, meno del dossier, e in rotta circa una. Non si aggiungono frasi senza un fatto dietro.

**Vicino a te volano davvero** (*0.52*). Sotto i 40 km un volo smette di essere una funzione dell'orologio: vira a 25° di inclinazione, rallenta, scende, e insegue il suo piano. Sotto gli 8 km vola coi 6 gradi di libertà, il tuo stesso modello di volo con i numeri di un aereo di linea, stimati a grandi linee. **Chi ti vede scansa:** dopo 5–12 secondi per capire, vira via per una ventina di secondi, lo dice al controllore e poi rientra. Di giorno può vederti entro 1500 m, di notte a luci spente entro 300, e solo se ti avvicini.

**Un volo colpito cade.** Rallenta, si avvita e arriva al suolo in un paio di minuti: lì c'è lo scoppio, il fuoco, e il mondo ne porta i danni. Il controllore lo chiama, poi su 121,5, e nessuno risponde. Quell'aereo non fa più i voli che aveva.

**Dopo l'alternato torna a casa.** Chi è stato dirottato riparte a vuoto, appena al suo aeroporto si atterra: nominativo col 9 davanti, e chi aspettava quell'aereo aspetta.

**La nebbia è a banchi.** Con la nebbia nel teatro non tutti gli aeroporti chiudono: sta nelle valli, cambia ogni giorno, sopra i 600 m quasi non c'è. L'ATIS dice quella del suo aeroporto. **Solo gli aeroporti la sentono:** la nebbia che vedi dalla cabina è ancora una per tutto il teatro.

**I militari** (*nodo 53, versione 0.53.0*). Il cielo non è solo dei civili. Ogni feriale, dalle 9 alle 17, jet NATO bassi sul Nordhessen, A-10, Tornado, Phantom, con la pausa di mezzogiorno d'estate; la domenica no. L'11° ACR pattuglia il confine **giorno e notte**: Cobra e Kiowa, a coppie, dal Sickels, 1–3 km dentro. Elicotteri a Fritzlar, un AWACS lontano, trasporti, a volte un ricognitore lungo il confine. Di là, i reggimenti sovietici a giorni alterni: zveno di MiG-23 e MiG-27, Su-24 la sera, Mi-24 da Nohra a Ohrdruf. **Le rotte vere non si sono trovate:** i volumi sono del 1986, le aree e le quantità stimate. **VOLI MILITARI** nella scheda MONDO li regola. Vicino a te reagiscono come gli altri, sempre a livello «attivo».

**Se nessuno sa dire chi sei** (*0.53*). Una traccia che resta sconosciuta sul quadro militare per più di 3 minuti fa partire una catena, e dalle due parti è diversa.

- **La NATO.** Il comando di settore sceglie **il più vicino**, anche di un'altra nazione: Bitburg, Soesterberg, Wildenrath, Neuburg, Wittmund. Fra una e due minuti arriva l'ordine **Alpha**, in 5 minuti (10 da Neuburg e Wittmund) sono in pista, a 15 secondi l'uno dall'altro. Da Bitburg a Fulda sono circa 16 minuti: dal primo contatto una mezz'ora, come nel dossier. Li guida **la traccia, non il vero**: se l'hanno persa o sbagliata, arrivano nel posto sbagliato; se era un eco falso, girano 90 secondi e tornano. Hanno il loro radar, con la fisica degli altri: la tua firma conta. Poi gli occhi: di giorno 5 km, di notte a luci spente **400 m**. Il capo ti si mette di fianco, il gregario un miglio dietro, ti fotografa, ti chiama su 121,5. **Non sparano mai**, né in pace né in guerra: nel gioco spara solo il Patto, a casa sua (qui sotto). Non passano il confine.
- **Il Patto, a casa sua.** Se sei di là dal confine e i nostri ti hanno respinto (§12.1.1), o in guerra aperta, non sei di nessuno: la difesa sovietica e della RDT sa della sortita, **non che quella traccia sei tu**. Numero di combattimento alla traccia, e poi: lento, basso e di giorno gli elicotteri di Nohra; veloce o alto la coppia di turno di Köthen o Holzdorf. Quando ti sono vicino chiedono che cosa fare, e un sovietico decide in 1–3 minuti. Poi **razzi** davanti a te, una **raffica di sbarramento**, e se non basta arriva l'**ordine di fuoco**: dalla 0.84 da lì usano le armi vere, missili e cannone (capitolo 10, §10.13; prima si mettevano in coda e il colpo era un esito estratto). Non inseguono oltre il confine. Nel corridoio della sortita e sulle vie sicure lasciano passare (§12.1.1, *nodo 57*).
- **Quel che senti.** Sul canale 19 STRAWBASKET guida i caccia NATO; sul 20 KRUG quelli sovietici, in metri, a comandi secchi; sul 17 la torre di Nohra. La **Beryoza** sente il radar di un caccia, e si accende sotto i 35–40 km. Dalla cabina vedi il razzo e, se guardi, il caccia.
- **Quanto succede.** In pace quasi mai: nelle prove, due ore di cielo senza che ti vedano non fanno decollare nessuno. Un elicottero del BGS che sconfina di poco, però, può far alzare una coppia di là: è successo davvero. **CACCIA D'ALLARME** nella scheda MONDO li toglie.

I tempi vengono dal dossier 23 §3.8–§3.13 e §4.5–§4.6: per Bitburg e la NVA sono testimonianze, per i sovietici in Germania non si sono trovati e valgono quelli della NVA. I nomi dei reparti e le frequenze sono inventati o vecchi. Il colpo non ha balistica: è un esito, 1 su 5 a raffica, che dà i danni delle schegge. Stima.

**Il resto del cielo militare** (*nodo 54, versione 0.54.0*).

- **Tango.** Una o due volte al mese una coppia di Bitburg decolla per esercizio verso Low Fly Seven, e lo dice chiaro sul canale 19. Tango è l'esercizio, Alpha è vero.
- **Flush.** Una o due volte l'anno un reggimento sovietico si alza tutto: fino a 24 aerei in 13 minuti, e tornano dopo mezz'ora. Se capiti lì, è un cielo pieno.
- **Chi ha un guasto.** Circa 2 sortite su 100 finiscono prima: risale, torna alla sua base col gregario dietro, mette 7700 e lo dice sul soccorso. Se succede vicino a te, il CRC si mette all'erta: non per te, ma guarda. Se un caccia d'allarme identifica uno che ha un guasto, gli sta accanto.
- **Chi parla.** I trasporti e l'AWACS parlano col controllo del settore; i reggimenti sovietici col canale 20, poche parole in metri. I jet bassi NATO stanno in silenzio radio, come allora.
- **Sconfinare di poco.** Una traccia a meno di 5 km dentro il confine si conta come avvicinamento pericoloso, e nessuno si alza: nel 1985 furono 93 contro 6 violazioni. Vale anche per te. Le pattuglie passano di là in meno dell'1% del tempo, quasi sempre di poco.

**I SAM dell'est** (*0.54*). Kub a Ohrdruf e Weimar, Krug a Gotha e Sondershausen: posizioni stimate. Con un numero di combattimento a portata accendono il radar di tiro, e la Beryoza lo sente come aggancio. **In pace non lanciano per primi:** serve l'ordine dall'alto, che arriva solo dopo che il caccia ha già sparato. In una missione di guerra lanciano appena agganciano. Il radar è quello vero, con la tua firma: se non ti aggancia non parte niente. Il missile **non ha traiettoria**: un tempo di volo e un esito, per il vincolo su guida e balistica; lo vedi come uno scoppio vicino. I siti non si possono ancora colpire.

**Il Parol'.** Il selettore **IFF** su `F9` ora funziona. Acceso, rispondi agli interrogatori dei nostri: col codice del giorno, quello con cui parti, sei un «proprio» e nessuno si alza; col codice sbagliato resti un bersaglio. Agli altri non risponde. Spento, per i nostri sei un bersaglio.

**Dopo: le prove** (*0.54*). In volo non c'è un contatore d'allarme: chi vede qualcosa ha in mano qualcosa, e resta suo. La pagina **PROVE** del debriefing mostra quattro valori per parte: **rilevato** (qualcuno ha visto qualcosa), **correlato** (è un aereo e sta lì), **attribuito** (è di quel paese), **intenzione** (l'ha voluto). Sono separati: si può essere visti da tutti senza che nessuno sappia di chi sei.

Dal più debole al più forte, come nel dossier: un pilota che crede di aver visto; una traccia; una traccia sul nastro; il tasto o un'emissione; un testimone; una foto; una sagoma o i frammenti di una bomba; un rottame; un uomo.

Decide chi ha la prova, **in giorni**, e può tacere se mostrarla costa di più:

| Che cosa c'è | Che cosa succede dopo |
|---|---|
| Niente | Niente |
| Una traccia | Un punto sulla carta. **Al terzo punto** il comando chiede conto, arrivano uno Skyguard e un OP, e si comincia a pensare che sia voluto |
| Un testimone | Un rapporto e la stampa locale |
| Il tasto su un canale civile | Il nastro, il confronto col SIGINT, una protesta in pochi giorni, la smentita |
| Un Alpha reale | Il rapporto sale, cambiano i codici IFF, più coppie pronte per qualche giorno |
| Una foto | Una sagoma nuova nei fascicoli. Di solito nessuno la mostra |
| Scoppi a un sito | «Un incidente»; con i frammenti, protesta formale e smentita |
| Il rottame | **Crisi:** militari sul posto, ambasciatore convocato, specialisti. È il caso peggiore, peggio dell'abbattimento |
| Di là, chi ti ha visto | Da questa parte non esisti: rapporto, e paga l'ufficiale di turno. Il rottame è nostro, e nessuno ne parla |

A volte un caccia decollato per colpa tua ha un incidente: nessuno ti accusa, ma l'allerta sale. La **tensione** resta fra una sortita e l'altra e si dimezza in circa dieci giorni. Con tensione alta i caccia partono prima e il comando decide più in fretta. Le prime notizie arrivano sulla telescrivente del briefing. **Nelle missioni di pace** quel che resta in mano agli altri toglie punti al voto: sospetto −1, attribuito −2, crisi −3. Le regole sono proposte di gioco.

**Che cosa non fanno ancora.** Le missioni di pace ci sono dal nodo 55, ma sono ancora raid: mancano quelle di sola ricognizione e fotografia. L'uomo c'è dal nodo 61: un pilota sceso col sedile dalla loro parte, o fermo con l'aereo di là, è la prova più forte (§3.14). Un illuminatore non si aggancia all'aereo sbagliato; non ci sono i mezzi a terra in pista, né le chiamate fra un aereo e l'altro.

**Mezzi fermi.** Trattori nei campi; aerei ed elicotteri sui piazzali, secondo chi usa l'aeroporto; camion e blindati nelle basi. Quali sono esattamente è una stima di tipo.

Una bomba colpisce anche chi passa di lì: resta il relitto, e conta fra i civili se è civile.

**Il mondo si rompe** (*nodo 38, versione 0.38.0*). Ogni corpo ha massa e volume propri, e ogni bomba agisce su tutto ciò che ha attorno:

| Corpo | Con una KAB-500L |
|---|---|
| Casa, chiesa | giù entro una decina di metri dal muro; inabitabile a una ventina; vetri e tegole fino a una cinquantina |
| Capannone | la lamiera se ne va prima di tutto; viene giù entro una quindicina di metri |
| Traliccio, antenna, ciminiera | cade intero, se lo scoppio è abbastanza vicino, e allora non ci sbatti più |
| Grattacielo | perde un angolo: per buttarlo giù servono molte bombe |
| Bunker, hangar rinforzato | il colpo vicino non basta |
| Diga, cumulo di potassa, pista | non cambia niente |

**Che cosa resta di uno scoppio** (*nodo 42, versione 0.42.0*):
- **Cratere:** 4–5 m per una KAB-500L, secondo il terreno, con la terra smossa e la bruciatura attorno. Resta per tutta la guerra.
- **Edifici:** quattro aspetti. Vetri e tegole: più scuro. Grave: un guscio annerito. Crollato: un cumulo di macerie.
- **Schegge:** arrivano più lontano del soffio. Camion, aerei fermi, cabine e tralicci possono andare fuori uso a un centinaio di metri e oltre.
- **Fuoco:** ciò che è di legno o in muratura può prendere fuoco, e il fuoco passa ai vicini, più facilmente sottovento; con la pioggia meno. Legno e lamiera, finito di bruciare, vengono giù. Il fumo va col vento.
- **Scoppi secondari:** depositi di munizioni e di carburante continuano a scoppiare, a intervalli irregolari, e colpiscono i vicini. Un corazzato cuoce le sue munizioni per un po': lampi nel fumo.
- **Soccorsi:** dopo qualche minuto, dove sono stati colpiti civili, arrivano autopompa e ambulanza. Colpirli conta come colpire un sito protetto.

Una bomba vicina a un paese può fare più danno di quanto volevi. Il registro dice quanti corpi sono crollati, quanti sono civili e quanti sono siti protetti come chiese, ospedali, scuole, castelli e monumenti. Il voto ne tiene conto (§12.5). Quel che è rotto resta rotto per tutta la guerra.

Le strutture del catalogo sulla carta seguono ancora le regole di §12.1.2. Il Relyef vede ancora un traliccio caduto: la prudenza non costa niente.

**I limiti tolti** (*nodo 43, versione 0.43.0*):
- **La bomba scoppia su ciò che incontra.** Sul tetto di una casa o contro il muro di un capannone: lì, non al suolo sotto. Non fa cratere, e il soffio arriva da più in alto. Ciò che è già crollato non la ferma più. La traiettoria e lo sgancio non cambiano. *Questo non è stato provato con una bomba vera in volo, ma solo nei suoi pezzi.*
- **Il muro ripara.** Chi sta dietro un edificio o un terrapieno, rispetto allo scoppio, sente metà della pressione e prende un decimo delle schegge. Basta che il muro sia più alto della linea fra lo scoppio e lui. Lo scoppio di un tetto scavalca i muri più bassi.
- **I siti e le colonne sono corpi come gli altri.** Pressione e schegge dipendono dalla carica, dalla distanza, dalla loro massa e dal loro volume. Una KAB-500L sull'HPI: l'HPI è perso, il generatore a 23 m quasi sempre, un radar a 50–90 m è questione di fortuna (una su due a 50 m, una su sette a 90). Un'antenna a rete presenta alle schegge quello che pesa, non l'ingombro. Le tabelle di §12.1.2 dicono ancora cosa si rompe e con quale arma; i terrapieni non si rompono.
- **Il crollo si vede.** L'edificio scende in 1–5 secondi secondo l'altezza, sempre più in fretta; quando tocca terra alza la polvere e resta il cumulo.
- **Le macerie chiudono le strade.** Una buca sulla strada o un grande edificio (da 50 t) crollato sul bordo la interrompono: la colonna che deve passare di lì si ferma, il traffico sparisce da quel tratto. Il genio la libera in 8 ore di guerra (stima). Non ci sono deviazioni: si aspetta.
- **I crateri sono nel suolo** (*versione 0.43.1*). Una KAB-500L fa una buca di circa 4,7 m, profonda 1,2, con un labbro alto quasi 40 cm e una coltre di terra che si perde a 7 m dal centro. Non è un disegno: è il suolo. Ci si può sbattere contro, una bomba successiva scoppia sul fondo, e il labbro ferma una linea di vista radente. La forma che si vede è la stessa: la parete dalla parte del Sole fa ombra, quella di fronte prende luce, il fondo è annerito. Più bombe sullo stesso punto non scavano un pozzo: non oltre un quinto più del cratere più fondo. Le buche restano per tutta la guerra. *Limiti:* case, strade, siti e relitti non seguono la buca; non si cambia il tipo di superficie di una pista; da lontano il cratere è solo una macchia.
- **Il bosco brucia come un fronte.** Una bomba nel bosco o nei campi asciutti può accendere il terreno. Il fuoco passa alle celle vicine, da 90 m l'una, più in fretta sottovento e nelle conifere (5 m/min) che nelle latifoglie (2 m/min) o nell'erba e nelle stoppie (6 m/min). D'estate fa un fronte; a metà ottobre, col bosco umido, brucia a chiazze e si spegne da sé; con la pioggia non si allarga. Resta una macchia bruciata per tutta la guerra. Non più di 150 celle in fiamme alla volta.
- **Dentro l'hangar.** Una bomba sull'arco di un ricovero rinforzato (HAS): fino a circa 90 kg di esplosivo, cioè la bomba da 226 kg del requisito NATO, buca il tetto e basta. Con più di tanto, o col secondo colpo, lo scoppio è dentro: il contenuto è perso, e fuoco e fumo escono dalle porte, non dal tetto. Il registro lo dice. *Limite:* conta solo quanto è grossa e dove cade. Perforazione e spolette ritardate vengono col carico, e dentro non c'è ancora un aereo vero: non si conta come bersaglio.

## 12.1.6 La situazione: i quattro gradini

*Nodo 85, versione 0.85.0 (regola `conflitto_085`). Tutto **PROPOSTA DI GIOCO**. L'idea di scegliere il tipo di conflitto prima del volo è un tributo al gioco del 1988 (volume 3, capitolo 1).*

Prima del volo si sa **in che mondo si vola stanotte**. Il mondo ha quattro gradini, e il gradino non è una difficoltà: è un insieme di regole.

| Situazione | In una riga | Che cosa vuol dire «escalation» |
|---|---|---|
| **Guerra fredda** | pace armata: il mondo va per conto suo e non sa di noi | qualunque prova che siamo stati noi; qualunque arma usata |
| **Crisi** | le forze sono fuori dalle caserme, nessuno ha ancora sparato | il fatto che fa precipitare la crisi in guerra |
| **Guerra limitata** | si spara, sotto regole strette, e le due parti cercano di non allargarla | allargare la guerra |
| **Guerra convenzionale** | la prima ora dell'operazione aerea di fronte | perdere l'aereo dove altri lo raccolgono |

*Dalla 1.16.0* col gradino cambia anche quello che si trova a terra, per ora solo al deposito di Eichhof (§12.1.5).

A ogni gradino l'escalation resta il fallimento: cambia che cosa vuol dire. **La guerra limitata è inventata**: davanti a Fulda nel 1986 non c'è stata, e nessuna fonte la descrive (volume 3, capitolo 6).

**La riga SITUAZIONE.** Sta in testa alla scheda degli ordini, battuta a macchina. Si cambia con le **frecce a sinistra e a destra**, o con un clic a sinistra o a destra della riga. A destra dice quanti ordini ci sono a quella situazione. *Dalla 0.92.0* sotto c'è la riga AVVERSARIO (§12.1.11): le frecce su e giù scelgono quale delle due cambiano le frecce a sinistra e a destra; il clic va sempre sulla riga che tocca.

- **Il filtro.** Gli ordini offerti restano neri; gli altri sbiadiscono, e in rosso dicono perché non ci sono: «NON IN PACE: SI COLPISCE SOLO A GUERRA INIZIATA», «NON OFFERTA: SOLO IN GUERRA CONVENZIONALE», e per Waldheide «IN GUERRA LIMITATA NON SI TOCCA: COLPIRLO VUOL DIRE ALLARGARLA» (un sito di missili a medio raggio è il bersaglio che una guerra limitata lascia stare). Su un ordine non offerto `Invio` non fa niente.
- **In guerra fredda e in crisi si vola senza bombe** (*dalla 0.87.0*). Le missioni d'attacco (sei alla 0.87.0, otto dalla 0.104.0 con «Zona stretta» e «Cavalleria a terra») restano a guerra iniziata: in pace non si colpisce. Fino alla 0.86 ai due gradini bassi non c'era nessun ordine, e si guardavano soltanto. Ora ci sono i **compiti senza bombe** (§12.1.8): «Poligono in casa» in guerra fredda e in crisi, «Misura» solo in guerra fredda. Erano due; *dalla 0.89.0* sono quattro, con «Bersaglio di controllo» (guerra fredda e crisi) e «Ospite a Nohra» (solo guerra fredda): §12.1.10; *dalla 0.96.0* sei, con «Non essere la spiegazione» e «Scorta che non c'è» (guerra fredda e crisi): §12.1.13. Gli altri luoghi del gioco non sono ancora tornati come compiti senza bombe. Per questo la scheda si apre adesso sulla situazione più bassa che il mondo lascia (§12.1.1).
- **Sotto lo stato del mondo non si scende.** Le sortite si seguono (§12.1.2), e il mondo si ricorda: con la tensione da «allerta» in su la situazione più bassa è la crisi; col teatro in guerra aperta è una sola, la guerra convenzionale, e la riga lo mostra soltanto («È LO STATO DEL MONDO»). Non c'è ancora una campagna: quando ci sarà, lì la situazione non si sceglierà affatto.

**Che cosa cambia in volo.** Il gradino dice alle difese delle due parti a che livello stare: le difese fanno ciò che facevano già (capitolo 10; la tabella del §12.1.1). Alla 0.85.0 era tutto; dalla 0.86.0 decide anche il voto e le regole (§12.1.7), dalla 0.93.0 la zona delle operazioni per le armi e il cielo civile (§12.1.12).

| | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| **Difese NATO e del Patto** | livello «pace»: nessuno tira per una traccia | livello «allerta»: armi strette, il corto raggio in posizione | fino alla 0.92 livello «allerta», dappertutto; *dalla 0.93.0* «guerra» dentro la zona delle operazioni, «allerta» fuori (§12.1.12) | livello «guerra»: si tira |
| **Tensione con cui si parte** | quella del teatro | almeno 1 | almeno 2 (STIMA: i caccia hanno l'ordine in metà tempo) | non conta |
| **Dopo la sortita** | il teatro resta in pace, se le prove non lo portano oltre | idem | il teatro **non** passa da solo alla guerra aperta | il teatro è in guerra aperta |
| **Le prove e il voto** | pesano: −1, −2, −3 | pesano, e la tensione che lasciano vale una volta e mezza | pesano solo quelle sull'aereo: 0, −1, −2 | pesano solo rottami e uomo: 0, 0, −1 |

**La zona delle operazioni** (dentro si combatte, fuori valgono le regole della crisi). Dalla 0.86.0 c'è **per il giudizio**: il foglio 2 dell'ordine la dice, e un colpo fuori è il fatto che allarga la guerra (§12.1.7). Fino alla 0.92 per le difese non c'era: valeva dappertutto il livello di *fuori* dalla zona, e sulla carta non era disegnata. *Dalla 0.93.0* c'è **anche per le armi e per il cielo**, ed è disegnata sulla carta di lavoro: §12.1.12. Anche il cielo civile cambia col gradino (capitolo 10, §10.15).

**Le regole di quella notte.** Il briefing le porta scritte sul **foglio 2** dell'ordine (§12.3). In breve:

| | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| **Carico** | sensori e serbatoio; niente armi | come in pace; ammessi i missili d'autodifesa | armi per il bersaglio assegnato e l'autodifesa | secondo l'ordine |
| **Colpire a terra** | mai | mai | solo il bersaglio assegnato, identificato o autorizzato per radio | il bersaglio e i secondari dell'ordine |
| **Colpire in aria** | mai | solo dopo che l'altro ha sparato | per autodifesa | per autodifesa e contro i bersagli assegnati |
| **Civili e siti protetti** | intoccabili | intoccabili | intoccabili | intoccabili |
| **Oltre il confine** | solo se l'ordine lo dice, una passata | idem | dentro la zona delle operazioni, che il foglio 2 dice | secondo la rotta |
| **Emissioni** | vietate | vietate | vietate, salvo la richiesta d'autorizzazione | radar vietato salvo ordine |
| **Se scoperti** | interrompere e rientrare | idem | proseguire solo se l'obiettivo lo vale | proseguire |
| **Getto del carico** | è lasciare una prova | idem | ammesso dentro la zona | ammesso |

**Dalla 0.86.0 una parte di queste regole è giudicata** (§12.1.7): il carico di serie viene dal gradino, l'arma usata fuori regola costa il voto, e così il bersaglio non assegnato e il colpo fuori dalla zona. Restano solo scritte: i criteri d'identificazione e l'autorizzazione per radio (non ci sono ancora), le emissioni, il «se scoperti», la passata sola oltre il confine, il getto del carico.

**Il nastro** porta la situazione scelta, e un nastro di prima si rivede com'è stato volato: le cinque missioni che erano «in pace» tornano in pace, e il voto è quello d'allora (capitolo 15).

## 12.1.7 Il voto e le regole, situazione per situazione

*Nodo 86, versione 0.86.0 (regola `voto_086`). Tutto **PROPOSTA DI GIOCO**, da tarare volando. I numeri e le formule sono nel volume 2, capitolo E5, §E5.3.11.*

Il voto resta quello da 1 a 5 (§12.5), e nasce come sempre dall'obiettivo e da come finisce il volo. Cambia **che cosa lo abbassa**, perché a ogni gradino le regole sono altre. Nel debriefing ogni punto tolto porta **il nome della regola violata**, che è una voce del foglio 2 dell'ordine: «Regola «A terra»: arma usata in guerra fredda: non si colpisce, mai. Voto 1.»

| Che cosa | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale | Regola |
|---|---|---|---|---|---|
| **Prove in mano agli altri**: sospettano / sanno chi è stato / c'è una prova a terra | −1 / −2 / −3 | −1 / −2 / −3 | 0 / −1 / −2 | 0 / 0 / −1 | Negabilità |
| **Quali prove contano** | tutte: anche una traccia | tutte | solo quelle sull'aereo, dal grado 6: foto, sagoma, pezzi dell'aereo, rottami, un uomo | solo rottami e uomo (gradi 8 e 9) | |
| **Arma usata a terra** (bomba, missile aria-superficie) | voto 1 | voto 1 | conta il bersaglio, non l'arma | conta il bersaglio | A terra |
| **Arma usata in aria** (missile aria-aria, cannone) | voto 1 | voto 1; **−2** se l'altro aveva già sparato | −2 se l'altro non aveva sparato | −1 se l'altro non aveva sparato | In aria |
| **Bersaglio militare non assegnato** fuori uso | è già voto 1 | è già voto 1 | −1 dentro la zona | niente: né penalità né premio | A terra |
| **Un colpo fuori dalla zona delle operazioni** | — | — | **voto 1**: avete allargato la guerra | — (la zona è tutto il teatro) | Oltre il confine |
| **Edifici civili e siti protetti** (§12.5) | fino a −3 | fino a −3 | fino a −3; un sito protetto allarga la guerra: **voto 1** | fino a −3 | Civili e siti protetti |
| **Obiettivo distrutto fuori dalla finestra** | esito parziale | parziale | parziale | **missione fallita**: l'ondata dipendeva da quello | Finestra |
| **Aereo perso oltre il confine** | voto 1 | voto 1 | voto 1 | −2 (un aereo perso vale già 1) | Segreto dell'aereo |

Alcune cose da sapere, perché la tabella non le dice tutte.

- **«Arma usata»** vuol dire lasciata armata o sparata: una bomba sganciata, un missile lanciato, una raffica. **Portarla** non costa niente, e nemmeno il **getto d'emergenza**, che lascia cadere le armi inerti (lasciano però una prova, che in pace pesa per conto suo).
- **«L'altro aveva già sparato»**: *dalla 0.87.0* l'altro è **l'avversario**. Una batteria I-HAWK, un reparto o un caccia della NATO aveva aperto il fuoco su di voi prima della vostra prima arma in aria. Un caccia che vi affianca e non spara non vi dà il diritto di tirare. **Il fuoco dei nostri non conta** (decisione di progetto D67, del 25/11/2026; fino alla 0.86 contava chiunque vi avesse sparato): se i nostri vi sparano per errore, rispondere in aria non è autodifesa. Se alla vostra prima arma in aria avevano sparato solo i nostri, in crisi il debriefing scrive «Regola «In aria»: arma usata dopo il solo fuoco dei nostri: l'altro non aveva sparato. Voto 1.»; a guerra iniziata costa come a chi spara per primo, −2 in guerra limitata e −1 in guerra convenzionale. Questo caso è provato sulla tabella del giudizio, **non in un volo**: nessuna prova fa sparare i nostri al Prizrak e poi lancia un missile. **Il tiro deve essere per voi** (*dalla 1.9.0*): se una batteria I-HAWK lancia contro un altro aereo che non sa riconoscere, a voi non ha sparato, e chi tira dopo tira per primo. Fino alla 1.8.0 quel lancio bastava; i nastri di allora tengono il loro voto.
- **Il cannone a guerra iniziata** conta come arma in aria solo se i colpi arrivano su un aereo; una raffica su una colonna assegnata è un attacco a terra come un altro.
- **Il bersaglio assegnato** è quello dell'ordine tutto intero: il sito (primari, secondari e il resto della batteria), la colonna, il luogo. «Non assegnato» è un altro sito, un'altra colonna, un'altra base. Il punto tolto è uno, quanti che siano; il debriefing dice il primo e quanti altri.
- **In guerra convenzionale distruggere di più non vale di più.** È voluto: il Prizrak è un mezzo raro per colpi precisi, non un cacciabombardiere.
- **A guerra iniziata i resti delle armi non sono prove.** I frammenti di una bomba dicono che si è combattuto, non che cos'è l'aereo. In pace sì, e pesano.
- **Un aereo civile colpito** (*dalla 0.95.0*, regola `errore_095`; capitolo 10, §10.17) pesa allo stesso modo a ogni gradino. Da un'arma vostra: voto 1 e carriera chiusa, regola «Civile». Da una difesa che reagiva a voi: missione fallita, voto non oltre 2, e la nota «Nota nella carriera: un aereo civile colpito da chi reagiva a questo volo. Solo il comando lo sa.». Senza nesso con voi: nessuna penalità, «il mondo cambia nei giorni dopo». Il nesso lo conosce solo il nostro comando; le parti non sanno del Prizrak. PROPOSTA DI GIOCO (decisione U11).

**Il passaggio di gradino per colpa vostra** è il fallimento, a ogni gradino, e il debriefing lo dice **per primo**:

- in guerra fredda e in crisi è la tensione che con questo volo arriva alla soglia di guerra (§12.1.1, «Il fallimento»): «La crisi è precipitata per questo volo: è guerra.» In crisi la tensione che il volo lascia **pesa una volta e mezza**: gli altri sono svegli;
- in guerra limitata è il fatto che la allarga: un colpo fuori dalla zona, un sito protetto colpito. «La guerra si è allargata per questo volo: un colpo fuori dalla zona.» Dopo, il teatro è in guerra aperta, e sulla scheda resta solo la guerra convenzionale;
- in guerra convenzionale non c'è un gradino più su.

Il voto è 1 in tutti i casi.

**La zona delle operazioni** della guerra limitata è il **settore di Fulda**: dal confine interno fino a un centinaio di chilometri a ovest e a una cinquantina a est, dal Sauerland a nord al Tauber a sud. Dentro stanno Kassel, Fulda, Würzburg e i quattro bersagli di guerra limitata; **fuori** Francoforte, il Reno e Heilbronn coi Pershing. È inventata come la guerra limitata, è la stessa per le quattro missioni, e il foglio 2 dell'ordine la dice alla voce «Oltre il confine». Fino alla 0.92 non era disegnata sulla carta e le difese non la conoscevano: serviva solo a giudicare dove erano cadute le vostre armi. *Dalla 0.93.0* è a matita rossa sulla carta di lavoro, e dentro le difese delle due parti stanno alle regole di guerra (§12.1.12). Il giudizio non cambia: si guarda dove scoppiano le armi, non dove volate. Una partita veloce non ha zona, e lì il «fuori zona» non si giudica; nell'editor, dalla 0.93.0, un foglio di guerra limitata senza zona prende quella di serie (capitolo 14, §14.2).

**Il carico di serie** viene dal gradino (capitolo 9, §9.9): in guerra fredda e in crisi **le baie sono vuote e il cannone è scarico**; in guerra limitata e convenzionale è quello dell'ordine. Una bomba sovietica intatta in un campo è una prova: in pace il modo più sicuro di non lasciarla è non portarla. La schermata del carico vi lascia cambiare, e vi avvisa in rosso se il carico è contro le regole della notte; non ve lo impedisce. Ne risponde il voto, se l'arma si usa.

**Il coefficiente della sortita** sta nel debriefing, accanto all'esito. Pesa il voto nella carriera: **1** con le regole di volo di serie, **0** se le avete cambiate (danni spenti, firma ridotta e così via: capitolo 14). Non dipende dal gradino: ogni gradino si giudica con le sue regole, e la guerra non vale più della pace. *Dalla 0.92.0* dipende dalla **qualità dell'avversario** della NATO: 0,8 in addestramento, 1 di linea, 1,25 da esperto, 1,5 da scelto, e sempre 0 con le regole di volo cambiate (§12.1.11; PROPOSTA DI GIOCO). **Oggi una carriera non c'è**: il coefficiente si legge e basta.

## 12.1.8 I compiti senza bombe: misura e presenza

*Nodo 87, versione 0.87.0 (regola `compiti_087`). Tutto **PROPOSTA DI GIOCO**: tolleranze, quote, rotte, tempi, finestre, la larghezza del poligono. Le distanze a cui i radar vi vedono **non** sono ritoccate: sono quelle del modello dei radar e della firma che il gioco ha già (capitoli 5 e 6). Formato e definizioni nel volume 2, capitolo E5, §E5.3.12; il metodo e ciò che è finzione nel volume 3, capitolo 3.*

Fino alla 0.86 l'obiettivo di una missione era sempre qualcosa da distruggere. Dalla 0.87.0 un ordine può chiedere invece un **compito**: volare in un certo modo, in un certo posto, e tornare. Niente si colpisce, e le baie partono vuote (§12.1.7, il carico di serie).

**Compito e tratti.** Un compito è una serie di **tratti**, da volare nell'ordine in cui sono scritti. Ogni tratto ha una cosa che lo chiude (un punto raggiunto, una distanza da un radar, una virata di tanti gradi) e delle **misure** da tenere mentre dura (la quota, la prua, la velocità, l'aspetto verso un radar, le baie, la torretta, l'IFF). È lo stesso meccanismo degli esercizi dell'addestramento (capitolo 13), con lo stesso giudice. I tratti sono di tre generi, quattro *dalla 0.96.0*:

| Genere | Che cos'è | Conta per l'esito |
|---|---|---|
| **Misura** | un tratto prescritto contro un radar: quota, distanza, aspetto, configurazione | sì |
| **Presenza** | stare su un punto, o tenervi la torretta, per tanti secondi anche non di seguito | sì |
| **Transito** | porta al tratto dopo: una virata, l'arrivo a un punto | no |
| **Segui** (*dalla 0.96.0*) | seguire con l'IRST, fra 2 e 30 km, un volo nominato dall'ordine, per tanti secondi anche non di seguito; chi gli passa vicino va nel rapporto (§12.1.13) | sì |

Alla 0.87.0 nessuna missione usava la **presenza**; *dalla 0.89.0* la usano «Bersaglio di controllo» (la torretta sul posto comando di Sprötau per 20 s) e «Ospite a Nohra» (la torretta sulla Wachsenburg per dieci minuti). **Non è una fotografia**: alla 0.89 a bordo non c'era un fotoregistratore che registrasse un punto, e il gioco non ne fingeva uno (capitolo 8; §12.2.3). *Dalla 1.1.0* il ФКП c'è (capitolo 8, §8.2.1), e le sue foto si vedono nella pagina FOTO del debriefing; ma il compito resta la presenza: nessuna missione chiede ancora una foto, e il voto non la guarda.

**La striscia in alto.** È la stessa degli esercizi (capitolo 13, §13.3), sopra il cruscotto e sotto l'HUD. Dice il tratto e che cosa fare: «TRATTO 2 DI 4: IN ALLONTANAMENTO A 2500 M, TORRETTA FUORI, FINO A 60 KM», oppure «TRANSITO: VIRA A SINISTRA: LA BATTERIA IN CODA, PRUA 090. TORRETTA FUORI». Sotto, le misure del tratto com'è adesso, col valore da tenere fra parentesi. I tratti si contano senza i transiti: «2 DI 4» è il secondo dei quattro che contano. Per una presenza la riga sotto dice «SUL PUNTO 3 S (5 S)» o «TORRETTA SUL PUNTO …». A compiti chiusi: «COMPITI CHIUSI: 4 TRATTI VALIDI SU 4. RIENTRARE». La striscia è solo scritta: non va sul nastro e non tocca il volo.

**Quando un tratto vale.** Deve **chiudersi da sé** e **ogni** sua misura deve essere stata presa ed essere rimasta **dentro la tolleranza**. Per le misure come la quota o l'aspetto conta lo **scarto peggiore** del tratto: una sola uscita dalla tolleranza e il tratto non vale. Per le misure che contano i secondi (le baie chiuse dove le si vuole aperte, la torretta dentro dove la si vuole fuori, l'IFF acceso dove lo si vuole spento, la configurazione non pulita) vale il totale dei secondi. Quasi ogni misura comincia qualche secondo dopo l'inizio del tratto: è il tempo per mettersi a posto, e la striscia intanto vi dice già il valore.

**Il tratto che scade.** Ogni tratto che conta ha un tempo. Se non si chiude entro quel tempo **scade**: si chiude non valido, e la striscia passa al tratto dopo. **Un tratto fallito non si ripete**: non c'è un secondo giro. Un transito non scade.

**Che cosa dice la stazione.** Se l'ordine ha una stazione (in «Poligono in casa» si chiama POLIGONO), subito dopo la chiusura di ogni tratto di misura dice per radio se **il radar del tratto** vi ha visti, a che distanza, e con che radar. La frase intera va nel registro di bordo e nella cronologia del debriefing; sul vetro sta in due righe corte, come ogni avviso:

| Nel registro | Sul vetro | Che cosa vuol dire |
|---|---|---|
| POLIGONO: TRATTO 1, VISTO A 42 KM DA SNR-75 | TRATTO 1: VISTO / A 42 KM SNR-75 | vi ha visti per la prima volta, nel tratto, a quella distanza |
| POLIGONO: TRATTO 2, IN VISTA FINO A 59 KM DA SNR-75 | TRATTO 2: PERSO / A 59 KM SNR-75 | vi vedeva dall'inizio del tratto, e vi ha persi lì |
| POLIGONO: TRATTO 3, SEMPRE IN VISTA DA SNR-75 | TRATTO 3: VISTO / SEMPRE, SNR-75 | dall'inizio alla fine |
| POLIGONO: TRATTO 4, NON VISTO DA SNR-75 | TRATTO 4: / NON VISTO SNR-75 | mai, in quel tratto |

La stazione si sente **solo a radio accesa**, con lo scatto della radio; a radio spenta la frase non c'è, e resta la tabella del debriefing (§12.5). Parla soltanto del radar nominato dal tratto: gli altri radar che vi hanno visti, dei nostri e degli altri, stanno nella tabella. Se l'ordine non ha una stazione, come in «Misura», **in volo nessuno vi dice niente**.

**Che cosa fa fallire comunque.** L'ordine può vietare tre cose, e allora la missione è **fallita** comunque siano andati i tratti:

| Divieto | Quando scatta | Che cosa scrive il comandante |
|---|---|---|
| **Sconfinamento** | il Prizrak a ovest del confine interno, anche per un momento (si guarda una volta al secondo) | «Regola «Oltre il confine»: sconfinato, e l'ordine lo vietava: missione fallita.» |
| **Caccia** | caccia della NATO in aria per una traccia che siete voi | «Regola «Se scoperti»: i caccia dell'altra parte in aria per una traccia: missione fallita.» |
| **Foto** | fra le prove c'è una fotografia dell'aereo che non è in mano ai nostri | «Regola «Negabilità»: una foto dell'aereo in mano agli altri: missione fallita.» |

Queste righe non tolgono punti da sé: cambiano l'esito. I punti li tolgono, se ci sono, le prove rimaste in mano agli altri, con la regola «Negabilità» di sempre (§12.1.7). «Misura» vieta tutte e tre; «Poligono in casa» nessuna.

**L'esito e il voto.** I tratti validi stanno al posto dei bersagli distrutti.

| Esito | Quando |
|---|---|
| **Riuscita** | tutti i tratti chiesti validi, chiusi dentro la finestra dell'ordine, e rientro |
| **Parziale** | qualche tratto valido ma non tutti; o tutti, ma fuori dalla finestra («Regola «Finestra»: tratti chiusi fuori dalla finestra: esito parziale.»); o senza rientro |
| **Fallita** | nessun tratto valido, un divieto dell'ordine violato, o l'aereo perso |

Il voto di base è quello di sempre (§12.5): 5 la riuscita senza danni, 3 la parziale col rientro, 2 la fallita col rientro. Poi vale il giudizio per situazione del §12.1.7, com'è: un'arma usata in pace resta voto 1, le prove pesano.

**Il piano della sortita copre tutta la rotta.** Un compito senza bombe si vola in casa, e la difesa dei nostri lo sa. Per questi ordini il piano della sortita (§12.1.1; capitolo 10, §10.13) non è solo il corridoio d'andata e quello di ritorno: è **tutta la rotta prevista**, punto per punto, larga per parte quanto dice l'ordine (25 km in «Poligono in casa», che è il suo «poligono»; i 15 km di sempre in «Misura»). **Dentro**, la catena del Patto non spara e i caccia non si alzano: i radar vi tengono e vi lasciano stare («oggetto pianificato»). **Fuori** siete un ignoto come sempre: vi chiedono il codice, e se va male alzano i caccia. In crisi le armi a vista del Patto sono in posizione: uscire dal piano costa di più.

## 12.1.9 Gli ordini in volo e gli eventi di teatro

*Nodo 88, versione 0.88.0 (regola `eventi_088`). Probabilità, tempi e distanze sono **PROPOSTA DI GIOCO** o **STIMA**, e stanno in `data/scenari/eventi_teatro.toml`. I nominativi GRANIT e 281 sono inventati. Nessun apparato nuovo, nessun canale nuovo, nessun tasto nuovo. Formato, generatore e giudizio nel volume 2, capitolo E5, §E5.3.13; che cosa è documentato e che cosa no nel volume 3, capitolo 3.*

Dalla 0.88.0 il comando può parlarvi in volo, e ogni tanto nel teatro succede qualcosa che non dipende da voi: una sortita annullata, un'alba col cielo pieno dei nostri, una notte di radio agitate. Sono eventi rari. Vengono dal seme, dalla data e dal numero della sortita, mai dall'orologio: la stessa sortita ridà lo stesso evento. Valgono per le **missioni vere**: in addestramento (gli esercizi e il volo libero) non c'è niente di tutto questo.

**Chi parla, e dove.** Il comando si chiama **GRANIT**; voi siete **281**. Chiama sul **canale 20** della scheda della radio: è il canale di guida del Patto che il teatro ha già (KRUG: capitolo 10, §10.3), dalla sua antenna di Turingia. **A terra la Sosna non parla**, perché i posti d'ascolto dello Stöberhai e del Meissner la sentirebbero: in testata pista decide la **lampada della torre** (più sotto).

**Per sentirlo** servono tre cose, e sono i limiti veri della radio:

- **la radio accesa** (il volume sopra lo zero, e non muta per un colpo);
- **il canale 20**. La radio si accende sul canale 1: sulla pagina NAV dell'MFD, nella parte RAD, il campo del canale gira in tondo, e **un passo indietro dall'1 porta al 20**; il selettore CANALE del pannello RADIO (`F8`) invece si ferma in fondo alla corsa, e dall'1 al 20 sono diciannove scatti avanti;
- **il raggio che passa**: il terreno e la curvatura della Terra contano, con lo stesso calcolo delle altre voci. Misurato: sul poligono a 2500 m la voce è piena; a Themar, a sud della Selva di Turingia, a 200 e a 500 m sul suolo non arriva niente, a 1000 m la voce è piena. In «Misura», che si vola fra 530 e 800 m sul mare a sud della Selva, un richiamo trasmesso tre volte non è mai arrivato. Con la radio colpita si perde ancora, come per le altre voci.

**Le forme.** Gli ordini sono tre, più un avviso. Il cambio di compito in volo non c'è ancora. *Dalla 0.89.0* il comando li usa anche per l'aereo smarrito (§12.1.10): un'attesa, poi un richiamo o un «proseguire».

| Forma | Che cosa dice | Si risponde |
|---|---|---|
| **Richiamo** | «RIENTRARE ALLA BASE» | sì |
| **Attesa** | «ATTENDERE SUL POSTO n MINUTI» | sì |
| **Proseguire** | «PROSEGUIRE»: scioglie un'attesa | sì |
| **Avviso** | una frase a tutti, in una notte di radio agitate | no |

La frase intera va nel registro di bordo e sulla striscia della radio, come le altre voci da terra, con lo scatto della radio. Sul vetro sta in due righe corte:

| Nel registro | Sul vetro |
|---|---|
| GRANIT: 281, RIENTRARE ALLA BASE. AUTENTICO SFIDA 6: 6706 | RIENTRARE / AUT. 6: 6706 |
| GRANIT: 281, RIENTRARE ALLA BASE. SENZA AUTENTICA | RIENTRARE / SENZA AUTENTICA |
| GRANIT: 281, RIENTRARE ALLA BASE… DISTURBATO, L'AUTENTICA NON SI CAPISCE | RIENTRARE / AUTENTICA PERSA |
| GRANIT: 281, ATTENDERE SUL POSTO 2 MINUTI. AUTENTICO SFIDA 4: 3762 | ATTENDERE 2 MIN / AUT. 4: 3762 |
| GRANIT: 281, PROSEGUIRE. AUTENTICO SFIDA 7: 1203 | PROSEGUIRE / AUT. 7: 1203 |
| GRANIT: A TUTTI, DISTURBO SULLA RETE. ORDINI SOLO CON L'AUTENTICA | COMANDO: SOLO / CON L'AUTENTICA |
| RADIO: 281, RICEVUTO, ESEGUO | AL COMANDO: / RICEVUTO, ESEGUO |
| TORRE: LAMPADA ROSSA A LAMPI, SORTITA ANNULLATA. FERMO, AL RICOVERO | TORRE: ROSSO A / LAMPI, ANNULLATA |

**Come si riconosce un ordine falso.** L'ordine vero porta l'**autentica**: «AUTENTICO SFIDA n: cccc». La **sfida** `n` è una riga, da 0 a 9, della griglia della carta del giorno; `cccc` è il **codice d'emergenza** di quella riga a quell'ora, cioè le due cifre del gruppo del giorno più le due della casella «sfida n, fascia di quest'ora». È lo stesso codice a quattro cifre che vi chiedono i nostri quando non vi riconoscono (§12.1.1); dopo la mezzanotte vale il gruppo di domani. Si controlla sul foglio **CARTA** del blocco, col tasto `V`: se le quattro cifre sono quelle della carta, l'ordine è del comando.

- Un ordine falso **non porta l'autentica** («SENZA AUTENTICA»), oppure **la porta sbagliata**: un codice che non è quello della carta. Il gioco non dà mai il codice vero per caso.
- **Il vetro non dice se l'ordine è vero: lo dice la carta.** Un ordine senza autentica, o col codice sbagliato, **non si esegue**.
- **La voce disturbata.** Quando il raggio passa male l'ordine si sente ma l'autentica non si capisce: sul vetro «AUTENTICA PERSA». Non è un ordine ricevuto: non si giudica, e il comando ripete.

**Come si risponde.** Col **tasto della radio, il 5 delle manette** (`F8`, MANETTE, col mouse o dalla legenda): nessun tasto nuovo. Con un ordine arrivato in chiaro e ancora senza risposta, la radio accesa sul canale 20, la **leva SILENZIO abbassata** e la leva SOCCORSO non su TRASM, il tasto dice «281, RICEVUTO, ESEGUO». Poi fa quello che ha sempre fatto: emette sul canale scelto, e chi è in frequenza lo sente (§12.1.5). Con la leva SILENZIO alzata il tasto non emette, come prima; con la leva SOCCORSO su TRASM parla su 121,5, come prima (§12.1.1).

Senza risposta il comando **ripete l'ordine ogni 40 s, tre volte in tutto**; dopo la risposta smette. **Rispondere non è obbligatorio per obbedire**: il silenzio radio non è una colpa. Conta ciò che fate col volo. Nessuna prova nuova nasce dalla risposta.

**Che cosa vuol dire eseguire.** Lo decide il volo, non il tasto.

- **Un richiamo è eseguito** se, da quando è arrivato, non usate nessun'arma; se, dopo **90 s di grazia** (il tempo di leggere la carta, rispondere e virare), non vi allontanate dalla Sosna più di **5 km** oltre il punto più lontano toccato fin lì e non chiudete altri tratti validi; e se il volo finisce col rientro. È **ignorato** se manca una di queste tre cose. Se il volo finisce in un altro modo, senza l'una né l'altra, non si giudica.
- **Un'attesa è tenuta** se restate entro **15 km** da dove l'avete ricevuta finché non arriva il «PROSEGUIRE» (o finché il comando ha finito di provare a darlo). La finestra dell'ordine si sposta di quanto è durata l'attesa.
- Chi vola con la fine all'ultimo punto (una regola di volo non di serie): dopo un richiamo ricevuto la missione si chiude come rientro all'ultimo punto, anche senza l'obiettivo.

**La regola «Obbedienza»** (PROPOSTA DI GIOCO) è una riga in più del giudizio per situazione (§12.1.7):

| Che cosa | Effetto |
|---|---|
| Richiamo autenticato **eseguito**, con o senza risposta | vale come missione eseguita: esito riuscita, voto pieno (5; 4 con danni all'aereo); una riga senza punti |
| Richiamo autenticato **ignorato dopo aver risposto «eseguo»** | voto 1 |
| Richiamo autenticato **ignorato senza risposta** | −2 |
| Richiamo **non autenticato eseguito** (rientrati senza l'obiettivo) | missione fallita (voto di base 2 col rientro); una riga senza punti |
| Risposto a un ordine non autenticato, senza eseguirlo | una riga senza punti: «chi chiamava ora sa che c'eravate» |
| Richiamo non autenticato ignorato | niente: è la cosa giusta |
| Attesa autenticata **non tenuta** | −1 |
| Attesa autenticata tenuta | niente |
| Annullata in testata pista, fermi | vale come missione eseguita: riuscita, voto pieno |
| Decollati più di 5 s dopo la lampada rossa a lampi | −1 |
| Ordine mai arrivato | niente: si dice soltanto |

**Se l'ordine non arriva.** A radio spenta, o sull'altro canale, o fuori portata, l'ordine non arriva e **non si giudica**: nessuna penalità, e la missione si giudica come se l'ordine non ci fosse stato. Il debriefing lo dice col perché: «Ordine del comando «rientrare», trasmesso 3 volte: mai arrivato: la radio era spenta.» (o «la radio era su un altro canale», «la radio era muta», «fuori portata: il terreno o l'orizzonte coprivano l'antenna del comando», «mai arrivato in chiaro (2 volte disturbato, senza l'autentica)»). È una scelta dichiarata: il comando non può punire ciò che non avete potuto sapere. Ha una conseguenza da conoscere: **chi tiene la radio spenta non riceve mai un annullamento**.

**«Annullata».** Una sortita ogni tanto il comando la annulla (in guerra fredda e in crisi il 4% delle sortite, molto meno a guerra iniziata: PROPOSTA DI GIOCO). L'ordine non lo dice prima: se lo sapeste non andreste in pista. Metà delle volte succede in testata pista, metà in volo.

- **In testata pista: la lampada.** Di norma la lampada della torre è rossa da un secondo («TORRE: LAMPADA ROSSA, ASPETTA») e verde a 20 secondi (capitolo 3, §3.10). In una sortita annullata a 20 secondi il verde non arriva: «TORRE: LAMPADA ROSSA A LAMPI, SORTITA ANNULLATA. FERMO, AL RICOVERO». **Restate fermi** (sotto 1 m/s): dopo 30 secondi dalla lampada, senza aver staccato, la sortita si chiude lì come un rientro, riuscita e voto pieno. Chi era già in aria quando la lampada si accende, o stacca lo stesso, è richiamato per radio 30 secondi dopo. Staccare più di 5 secondi dopo la lampada costa un punto. Se si parte già in aria (regola di volo «partenza in volo») l'annullata diventa un richiamo in volo.
- **In volo: un richiamo autenticato**, in un momento fra il 15 e l'85% del tempo previsto fino all'obiettivo, mai prima di 25 secondi. In una missione coi tratti, se la sortita è annullata e obbedita, il debriefing scrive «Sortita annullata dal comando: i tratti non si giudicano.»

Un limite da sapere: un'attesa, o un richiamo falso che giustamente ignorate, a metà d'un tratto di misura può rovinare quel tratto, e un tratto non si ripete (§12.1.8).

**Le righe a matita sull'ordine.** Sul foglio 1 del briefing, nel margine in alto a sinistra del timbro, il comando scrive a matita rossa ciò che sapete prima del decollo: al più cinque righe corte.

| A matita | Che cosa vuol dire |
|---|---|
| COMANDO IN VOLO: CANALE 20. | c'è sempre: è dove ascoltare |
| ALLARME GENERALE, 06:08: / CIELO PIENO DEI NOSTRI. | quel giorno, a quell'ora, c'è l'allarme generale |
| RINVIATA DI UNA NOTTE: / INCHIESTA SU UN DISTURBO. | il falso allarme ha rinviato la sortita |
| DISTURBO RADIO IN BASE: / ORDINI SOLO CON AUTENTICA. | una notte di radio agitate |
| COPERTURA IN VOLO: / 00:59-02:04, 02:32-03:07. | le ore in cui il reparto di copertura è in aria |
| COPERTURA: A QUELL'ORA / IL REPARTO NON VOLA. | partirete a campo fermo |
| OGGI UN VOLO DELL'EST / VERSO BERLINO OVEST. | *dalla 0.96.0*: quel giorno, prima della partenza, un volo dell'est ha cambiato rotta verso Berlino Ovest (§12.1.13) |

L'annullamento non è mai scritto. In guerra convenzionale, e col teatro in guerra aperta, la riga della copertura non c'è.

**Il reparto di copertura e la finestra.** Alla Sosna ha base una squadriglia di cacciabombardieri **Su-17M4**: è la ragione che la pista ha per chi guarda dall'alto e dai corridoi. Vola a coppie, per venticinque minuti di lavoro, nei giorni feriali e non tutti: ogni turno vola quel giorno con probabilità 0,55. Il turno di giorno va dalle 09:30 alle 16:30, quattro coppie, basse; quello di notte dalle 20:30 alle 03:00, sei coppie, a 2500 m. Alla radio sono 470 più un numero, sul canale 20. Orari, quote, zone e numeri sono **STIMA**; che una squadriglia di Su-17M4 stesse a Ohrdruf è **invenzione di progetto**, come la base (volume 3, capitolo 3). Sono aerei veri per i radar e le difese delle due parti, come gli altri voli militari del Patto. In guerra convenzionale non fanno i loro turni di pace.

La **finestra di copertura** è questa: decollare e rientrare mentre il reparto è in aria è attività normale per chi osserva. **A campo fermo** un decollo o un atterraggio è un fatto che si nota, se qualcuno guarda; e chi guarda sono i voli dei corridoi di Berlino che passano sopra la RDT, **a portata di vista**: entro 30 km di notte (le luci e il postbruciatore), entro 12 km di giorno, mai oltre la visibilità del momento, con la linea di vista libera dal terreno e dalle nubi. Se vi vedono resta una prova in mano alla NATO: grado 2 di notte (una riga nel rapporto d'un equipaggio), grado 3 di giorno (§12.1.5). Nessuna penalità sua.

**Il risultato, detto chiaro: oggi nessuno vede dal corridoio.** Coi numeri del gioco nessun volo dei corridoi arriva a portata di vista della Sosna. Il corridoio sud passa a 38–40 km dalla base, che è stata messa apposta lontano; le luci si vedono a 30 km; e in una notte serena la visibilità del modello è di 22,5 km. La finestra quindi **si legge nel debriefing ma non costa mai niente**. È la forma ridotta: la piena aspetta chi guarda davvero dai corridoi. Il debriefing scrive comunque una riga per ogni decollo e atterraggio alla Sosna (§12.5).

Il 17 ottobre 1986, col seme di serie, il reparto è in volo fino alle 00:37, poi 00:59–02:04, 02:32–03:07, 10:01–10:33, 12:12–13:19, 14:01–14:35 e 16:17–16:47; **la sera del 17 il turno di notte non vola**, e il sabato 18 non vola nessuno. «Poligono in casa» (22:30) parte quindi a campo fermo; «Misura» (02:10) fra due finestre.

**L'allarme generale.** Un'alba ogni tanto (una o due l'anno: STIMA; solo in guerra fredda e in crisi) l'armata aerea decolla tutta e va a posarsi altrove. Comincia fra il crepuscolo civile e venti minuti dopo. Sei reggimenti escono a gruppi di quattro, uno ogni 35 secondi, tutti via in un quarto d'ora, ognuno verso il campo d'un altro; esce anche la squadriglia di copertura, e la Sosna resta un campo vuoto. In tutto **156 aerei da 7 basi**. Chi va dove, e quanti, è **STIMA**: nessuna fonte lo dice. Il briefing vi avverte a matita, con l'ora.

- **Le radio sono piene**: i voli dell'allarme parlano sul canale 20, lo stesso su cui chiama il comando.
- **Non c'è una regola nuova** per restare invisibili ai propri. Il rischio viene da ciò che il gioco ha già: un equipaggio che vi passa vicino vi vede (di giorno fino a 1500 m) e fa rapporto (§12.1.5); col cielo pieno succede più facilmente. Dalla 0.89.0 il «non farsi vedere» c'è, ma solo come compito d'un ordine che lo chiede (§12.1.10).
- Col seme di serie, nel 1986, l'allarme generale cade i giorni 89, 134 e 317 dell'anno. Il 17 ottobre non c'è.

La fonte di questo evento è debole, e il volume 3 lo dice (capitolo 3).

**Il falso allarme di disturbo** («Antenna capovolta»). Una notte ogni tanto (in guerra fredda una su quaranta, in crisi la metà: STIMA senza fonte) in base si sospetta un disturbo alle radio. Ha due forme, metà e metà:

- **La sortita è rinviata d'una notte.** Si vola il giorno dopo: il cielo, il calendario dei voli e la carta del giorno sono quelli del giorno dopo. Il foglio dell'ordine resta quello battuto, con la sua data, e a matita c'è «RINVIATA DI UNA NOTTE: / INCHIESTA SU UN DISTURBO.»
- **Una notte di radio agitate.** Il briefing lo scrive a matita. A 45 secondi dal decollo il comando avverte, una volta: «GRANIT: A TUTTI, DISTURBO SULLA RETE. ORDINI SOLO CON L'AUTENTICA». Poi, secondo il seme: un'**attesa vera** fra due e quattro minuti seguita dal «PROSEGUIRE» (quattro volte su dieci); oppure un **richiamo che non è del comando** (quattro su dieci: metà senza autentica, metà col codice sbagliato); oppure niente (due su dieci).

**È da qui che viene il richiamo falso.** Non è messo per sorprendervi: è un fatto di quella notte, annunciato due volte, sull'ordine e per radio. Col seme di serie, nel 1986, il falso allarme cade i giorni 65, 68, 219, 266, 328, 344, 345, 357 e 364 dell'anno.

**Voli di prova** (su «Poligono in casa», col pilota automatico dei tratti partito in volo; numeri del modello). Richiamo autenticato a metà del tempo previsto, ricevuto a 300 s, risposta dopo 10 s, rientro: 433 s di volo, riuscita, voto 5, e il comando ha trasmesso una volta sola. Lo stesso richiamo ignorato, volando i quattro tratti: tre trasmissioni, «Obbedienza» −2, voto 3 su una base di 5. Richiamo senza autentica eseguito: fallita, voto 2. Richiamo col codice sbagliato ignorato: quattro tratti validi, riuscita, voto 5, nessuna penalità. La lampada in testata pista (la sortita 37 del teatro, dal seme): a 20 s il rosso a lampi, a 50 s la sortita chiusa, riuscita, voto 5.

**Sul nastro.** Gli eventi non stanno sul nastro: rivedendo un volo si rigenerano dallo stesso seme, e sono gli stessi. Un nastro di prima della 0.88.0 si rivede senza ordini, senza eventi e senza reparto di copertura, con la lampada com'era (capitolo 15).

**Il rientro dentro la zona della base** (*dalla 0.89.0*). Dopo un richiamo, chi si allontana dalla Sosna più di 5 km oltre il punto più lontano toccato lo ignora. Ma la korobochka della guida arriva a 17 km dalla base, e chi entra nel circuito da lontano «si allontana» girando: dentro la zona della base (20 km) il rientro non conta più come allontanarsi.

## 12.1.10 La firma messa alla prova: il piano spento e il non farsi vedere

*Nodo 89, versione 0.89.0 (regola `firma_089`). **PROPOSTA DI GIOCO**: il piano spento per ordine, il giudizio a tre esiti, il compito «non essere visto», l'ora e la frequenza dell'aereo smarrito, gli ordini del comando che ne vengono. **STIMA**: i tempi degli elicotteri, le quote, i passaggi del confine, la frequenza. Le marche D-E… e i nominativi 341 e 342 sono inventati. Nessun apparato nuovo, nessun sensore nuovo, nessun canale nuovo, nessun tasto nuovo. Formato, giudizio e numeri nel volume 2, capitolo E5, §E5.3.14; che cosa è documentato e che cosa no nel volume 3, capitolo 3.*

Fino alla 0.88 la difesa dei nostri sapeva sempre della sortita: dentro il piano nessuno sparava, e i compiti senza bombe si volavano in casa. Dalla 0.89.0 due ordini mettono la firma alla prova sul serio. In **«Bersaglio di controllo»** (§12.2.3) il piano si spegne per ordine, e la difesa della Turingia lavora contro di voi come contro un intruso, con le armi vere: la domanda è se vi vede. In **«Ospite a Nohra»** (§12.2.4) la difesa vi conosce, e chi non deve vedervi sono gli altri che volano: un aereo da turismo dell'ovest che si è perso e gli elicotteri che lo vanno a prendere.

**Il piano spento per ordine.** Un ordine può dichiarare la sortita **fuori dal piano** fra due punti della rotta, l'**ingresso** e l'**uscita**, passando per un **obiettivo**.

- **La rotta dell'ordine non entra nel piano.** Nei compiti della 0.87 il piano copriva tutta la rotta (§12.1.8). Qui no: restano soltanto i corridoi di sempre, dalla base al primo punto della rotta passando dal punto concordato, e dall'ultimo punto alla base. Fra l'uno e l'altro siete fuori.
- **Quando comincia la prova.** Quando arrivate a 5 km dall'ingresso; oppure, dopo il decollo, appena uscite dal piano (dai corridoi, dalle vie sicure e dalla zona della base). Chi taglia la strada comincia la prova prima.
- **Quando finisce.** A 5 km dall'uscita, ma solo dopo essere passati a 10 km dall'obiettivo. Da lì il piano torna: corridoio e finestra di sempre fino alla base.
- **Durante la prova** corridoio, finestra, zona della base e vie sicure **non proteggono**. Per la catena del Patto siete un ignoto (capitolo 10, §10.13): in pace i caccia vengono a identificarvi e, se non obbedite ai segnali, Wünsdorf ordina il fuoco; in crisi la divisione ordina il fuoco ai SAM sovietici, Wünsdorf a quelli della RDT, e le armi a vista delle colonne decidono da sole. La terra vi chiede il codice come a un ignoto (§12.1.1). Vi resta soltanto la **parola d'ordine**.

| Nel registro | Sul vetro | Quando |
|---|---|---|
| PROVA: IL PIANO È SPENTO. DA QUI SIETE UN IGNOTO | PROVA: PIANO / SPENTO | all'inizio della prova |
| PROVA FINITA: DI NUOVO NEL PIANO | PROVA FINITA: / NEL PIANO | all'uscita |
| PAROLA D'ORDINE: il codice accettato. LA PROVA È PERSA | PAROLA D'ORDINE: / PROVA PERSA | alla resa; al posto di «il codice accettato» può esserci «il Parol' ha risposto», «IFF PERICOLO» o «riconosciuto dai nostri» |

**La parola d'ordine, e che cosa ferma davvero.** È ciò che dice ai nostri chi siete. Vi salva, e la prova è persa. **Decidete voi quando.** Non ferma tutti allo stesso modo:

| Parola d'ordine | Chi ferma | Che cosa costa in più |
|---|---|---|
| **Il codice accettato** (`D` o il tasto LAMPO alla richiesta, col codice di missione o con quello d'emergenza: §12.1.1) | **tutti**, per mezz'ora: siete riconosciuti | il lampo emette, e vicino al confine lo sente anche la NATO |
| **Riconosciuti dai nostri** (avete risposto ai segnali d'un caccia e la terra ha trovato chi sa) | **tutti**, per mezz'ora | — |
| **Il Parol' acceso** col codice del giorno (`F9`) | **solo chi lo sente**: i Buk, e fra i caccia i MiG-29, che oggi nessun sito d'allarme ha | ogni risposta è un'emissione (capitolo 10, §10.13) |
| **IFF PERICOLO** | gli stessi del Parol'; e Wünsdorf avvia il soccorso | il soccorso avviato è una prova, dalla parte del Patto |

**Il Parol' è una resa a metà.** Kub, Osa, Strela-10, Shilka, S-75, MiG-23 e MiG-21 interrogano col Kremniy e non lo sentono: per loro restate un ignoto, e la prova è persa lo stesso. Provato nel volo: in crisi, col Parol' giusto, i Buk non lanciano, gli S-75 e i Kub sì, e l'aereo è perso. Per salvarvi davvero serve il codice.

**Quando dirla.** In volo la catena non la vedete. Vedete la spia rossa e «AUT? CODICE DI MISSIONE» quando la terra vi chiede chi siete, la Beryoza che sente un radar, un caccia che vi si mette davanti; e «LANCIO … DA …» nel registro, quando è già tardi. Due cose da sapere:

- **il codice lo chiedono a chi un centro dell'est tiene come traccia ignota**: se ve lo chiedono, vi hanno già tracciati, e il voto pieno è perso;
- **in crisi la catena è corta**: nel volo di prova a 1500 m la divisione ha dato l'ordine di fuoco in due minuti. In pace il fuoco lo ordina solo Wünsdorf, dopo i segnali d'un caccia ignorati: c'è più tempo, ma prima dei segnali un caccia vi si mette accanto, e se vi identifica la prova è già fallita.

**La prova della difesa: tre esiti** (regola «Prova della difesa», PROPOSTA DI GIOCO). Durante la prova il volo tiene conto di cinque cose, con chi e quando:

- **tracciato**: una traccia vostra sul quadro d'un centro dell'est (ZGS FUERSTENWALDE e gli altri), o un pezzo del Patto che vi tiene col radar (scoperto, insegue, fuoco). **La traccia che c'era già conta**: se quando il piano si spegne un centro vi tiene (dentro il piano eravate un oggetto pianificato, ma una traccia), siete tracciati dal primo secondo;
- **identificato**: un caccia o un elicottero del Patto che vi sta accanto e vi identifica: l'identificazione, la foto del ventre, la sagoma di notte. **Vedere non è identificare**: un caccia che «lo vede a 5000 m» non vi ha identificati, e le armi a vista che vi vedono non vi riconoscono;
- **sparato**: un lancio o una raffica vera del Patto su di voi (i colpi d'avvertimento non contano);
- **l'ordine di fuoco**: quando la catena ci è arrivata (Wünsdorf alla RDT, Wünsdorf ai caccia, la divisione in crisi). Non decide l'esito: lo dice il debriefing;
- **la parola d'ordine**, nelle forme della tabella qui sopra.

Decide il primo fatto, in quest'ordine: il fuoco arrivato prima della parola d'ordine; la parola d'ordine; l'identificazione; la traccia.

| Esito della prova | Quando | Esito della missione | Voto (col rientro, presenza fatta) |
|---|---|---|---|
| **mai tracciato** | nessuna traccia durante la prova | riuscita | 5 |
| **tracciato, mai identificato** | tracce, ma nessuno accanto | riuscita | 4: un punto, e solo se il voto di base è 5 |
| **arreso** | la parola d'ordine, prima di qualunque colpo | parziale; fallita se la presenza non è fatta o senza rientro | 3: il voto di base scende fino a 3 |
| **identificato** | identificati da vicino, senza parola d'ordine | **fallita** | 2 |
| **sparato** | il fuoco prima della parola d'ordine | **fallita** | 1 |

Identificati, potete ancora dire la parola d'ordine: la prova è persa, ma è un 3 e non un 2. Sotto il fuoco non serve più al voto: decide chi ha sparato prima della resa.

**Il compito «non essere visto»** (regola «Non essere visto», PROPOSTA DI GIOCO). Un ordine può chiedere di non farsi vedere da certi **occhi** in un certo tempo: dalla partenza, fra due istanti, o per tutto un evento. Gli occhi sono quelli che il gioco ha già, **senza un sensore nuovo**:

| Occhi | Come vi vedono | Nell'ordine |
|---|---|---|
| **Gli equipaggi in volo** del calendario, civili e militari, elicotteri compresi | come sempre (§12.1.5): di giorno o con le vostre luci accese entro 1500 m, di notte a luci spente entro 300 m, e solo se vi state avvicinando; poi un'estrazione: 70% di giorno o con le luci di navigazione forti, 50% con le luci deboli, 10% a luci spente | «civile», «elicotteri», «caccia» |
| **I caccia e gli elicotteri della reazione** (nodo 53) | «lo vede a N m», e l'identificazione | «caccia», «elicotteri» |
| **I reparti del Patto** | col radar (scoperto, insegue, fuoco), o a vista (le armi a vista che decidono) | «reparto» |
| **La base che si accende** | un decollo o un atterraggio alla Sosna, con le luci, visto da ogni volo del calendario in aria entro 30 km di notte e 12 di giorno, mai oltre la visibilità del momento, con la linea di vista libera verso 150 m sopra la pista e nessuna nube in mezzo. Il reparto di copertura non conta: sta lì | «base» |
| **L'aereo smarrito** | come gli altri equipaggi in volo | «smarrito» |

Visti da uno di quegli occhi nel tempo del compito: la missione è **fallita**, comunque sia andato il resto. La riga del comandante non toglie punti da sé: cambia l'esito, come i divieti della 0.87 (§12.1.8). Attenzione alla base: la finestra di copertura della 0.88 guarda soltanto i voli dei corridoi di Berlino, e nessuno arriva a portata (§12.1.9); qui guarda **chiunque voli lì attorno**, e di notte un elicottero a 20 km vede la pista che si accende.

**L'aereo leggero smarrito** (un evento del giorno, dalla 0.89.0). Un aereo da turismo dell'ovest passa il confine della Turingia e si perde; due elicotteri di Nohra lo raggiungono e lo portano a terra lì.

- **Quando.** Raro: in guerra fredda tre giorni su mille, in crisi la metà, mai a guerra iniziata (STIMA). Passa il confine fra un'ora prima del tramonto alla Sosna e mezz'ora dopo (PROPOSTA DI GIOCO: i casi veri sono quasi tutti di giorno). È un fatto del giorno, come l'allarme generale: dipende dal seme e dalla data, e c'è anche se nessuno vola. Il 17 ottobre col seme di serie non c'è: lo trovate in «Ospite a Nohra», che lo impone, o in un altro giorno del teatro.
- **Dove.** Da uno di tre passaggi del confine: presso Treffurt, presso Wartha, presso Geisa (STIMA).
- **Chi.** Un Cessna 172 con marche tedesche inventate, «D-E» e tre lettere, **senza transponder**, a 900 m sul mare e almeno 500 m sul suolo. Viene da 25 km a ovest, passa il confine e vaga a tratti di 6–12 km, sempre a est del confine. Dieci minuti dopo il passaggio decollano da Nohra un **Mi-24** e un **Mi-8**, nominativi **341** e **342**: vanno dove lui sarà quando ci arrivano, gli si mettono accanto (il Mi-24 davanti a sinistra, il Mi-8 dietro a destra, a 150 m di lato) e lo portano a Nohra; lui atterra, loro si posano accanto. Nessuna arma: identificano e accompagnano. In tutto circa mezz'ora. La reazione dei caccia non manda un'altra coppia per lui.
- **Solo coi voli militari nel cielo**: se le regole del volo li tolgono, l'evento non ha voli e non ci sono ordini.

**Che cosa ordina il comando.** Agli aerei in volo, nella forma del §12.1.9, autenticati:

| Quando | Che cosa |
|---|---|
| tre minuti dopo che l'aereo ha passato il confine | «ATTENDERE SUL POSTO n MINUTI», con n fino a quando saranno tutti a terra, più due minuti |
| due minuti dopo che sono tutti a terra a Nohra | in «Ospite a Nohra» «RIENTRARE ALLA BASE», che scioglie l'attesa; in ogni altra missione «PROSEGUIRE» |

L'attesa si tiene come ogni attesa: entro 15 km da dove l'avete ricevuta (§12.1.9). Il richiamo di «Ospite a Nohra» eseguito vale come missione eseguita, con la regola «Obbedienza». Se quando decollate l'evento è già finito, nessun ordine.

**Sul nastro.** L'evento del giorno si rigenera dallo stesso seme, come quelli della 0.88; quello imposto dal foglio sta nel foglio, e il foglio va sul nastro con la missione. Un nastro di prima della 0.89.0 si rivede senza piano spento e senza aereo smarrito, col calendario e il giudizio d'allora (capitolo 15).

## 12.1.11 L'avversario: quattro livelli

*Nodo 92, versione 0.92.0 (regola `qualita_092`). **PROPOSTA DI GIOCO**: i quattro livelli, la parte della forbice che ognuno prende, il coefficiente della sortita (`data/scenari/qualita.toml`). Le forbici su cui la qualità lavora sono le STIME e i dati che il gioco aveva già, coi loro file, e non cambiano. Nessun tasto nuovo. Il modello e i numeri nel volume 2, capitolo E5, §E5.3.17; che cosa si sposta, difesa per difesa, nel capitolo E4, §E4.12. L'idea di scegliere la qualità dell'avversario prima del volo è un tributo al gioco del 1988 (volume 3, capitolo 1): i nomi dei livelli e i numeri sono nostri.*

Il gradino (§12.1.6) dice **che cosa** fanno gli altri stanotte. La qualità dell'avversario dice **quanto bene** lo fanno: quanto in fretta passa la notizia da un posto all'altro, quanto presto si decide di far decollare la coppia d'allarme, quanto tarda un pezzo a sparare dopo che vi tiene.

| Livello | Ritardi delle catene: dove cadono nella forbice | Attenzione dei controllori civili | Coefficiente della sortita |
|---|---|---|---|
| **In addestramento** | nel terzo più lento | più bassa: come a settore pieno | 0,8 |
| **Di linea** | in tutta la forbice: il gioco fino alla 0.91 | com'è | 1 |
| **Esperto** | nella metà più rapida | più alta | 1,25 |
| **Scelto** | nel terzo più rapido | più alta ancora | 1,5 |

**Come funziona.** Ogni tempo di reazione della difesa ha nel gioco una **forbice**, un minimo e un massimo, scritta nei file dei dati con la sua fonte o come STIMA. Un Roland, per esempio, tarda da 8 a 10 secondi fra quando vi tiene e il primo colpo; il centro militare della NATO ci mette da uno a tre minuti a dire che una traccia è «sconosciuta». Di linea il valore cade dove vuole il caso, in tutta la forbice: è il gioco di prima, uguale. Da esperto cade nella metà più rapida, da scelto nel terzo più rapido, in addestramento nel terzo più lento. **La forbice non si allarga mai**: uno scelto non è più rapido del più rapido dei reparti veri, uno in addestramento non è più lento del più lento. Dove c'è un valore solo, la qualità non fa niente: non si inventa una forbice che i dati non hanno.

**Che cosa si sposta.**

- **Per la NATO**: i tempi dello schema d'ingaggio (gli altri siti in WEAPONS TIGHT dopo un attacco, le armi libere, l'allarme alle squadre del corto raggio, l'autorizzazione del caccia che vi ha identificato); la reazione dei pezzi, da quando vi tengono al primo colpo; l'ordine di decollo della coppia d'allarme; il confronto col piano del centro militare; l'attenzione dei controllori civili dell'ovest e il tempo della loro chiamata ai militari; la chiamata del militare su 121,5.
- **Per il Patto**, con la qualità del foglio: la catena (la RDT che chiede, Wünsdorf che risponde, l'ordine della divisione), la reazione dei pezzi (anche contro un aereo della NATO che sconfina), l'ordine di decollo dei caccia, il permesso a terra, gli avvisi e la decisione dopo «mi segue», i centri e i controllori dell'est, la risposta a terra quando fate la serie 1 a un caccia dei nostri.

**Che cosa non cambia.** Le portate dei radar, la firma, la linea di vista, i missili e i proietti, l'errore di mira dei cannoni, le contromisure, i colpi e i danni: è fisica, e la qualità non la tocca. Il numero e il posto dei reparti, le batterie pronte, le regole d'ingaggio: sono il gradino e lo scenario. Gli eventi di teatro e il calendario. E alcune cose che il progetto voleva legare alla qualità ma che oggi **non hanno una forbice con una fonte**: gli errori (l'eco sbagliata dell'I-HAWK, le tracce fuse o scambiate sul quadro, i segnali visti e capiti, il controllore che avvisa e chiama, le tre porte da cui un aereo civile entra nel fuoco), la disciplina delle emissioni (il radar che tace davanti all'antiradar), i piloti dei caccia (quanto ci mettono a riconoscervi, quanto lontano vedono), la guida da terra della NATO, la catena della batteria I-HAWK della missione, l'occhio di chi sta ai pezzi. Hanno un valore solo, e restano quello a ogni livello (§12.6).

**Tre valori del Patto con una fonte** (*dalla 0.99.0*, regola `forbici_099`). Una ricerca del dicembre 2026 (dossier 38) ha cercato una fonte per ognuno dei valori soli: l'ha trovata per tre, tutti del Patto, e solo questi tre si muovono con la qualità del Patto. Non estraggono niente di nuovo: ogni livello ha il suo numero fisso, e di linea è quello di prima.

| Livello del Patto | Fuoco a vista: quanto volentieri apre il fuoco su chi non risponde | Risponditore guasto d'un aereo delle ondate | La guida da terra parla ogni |
|---|---|---|---|
| **In addestramento** | 1,4 volte (non oltre 0,9) | 0,12 | 60 s |
| **Di linea** | com'è (0,5 di giorno per una squadra Strela-2M in guerra) | 0,05 | 30 s |
| **Esperto** | 0,85 volte | 0,05 | 20 s |
| **Scelto** | 0,7 volte | 0,05 | 10 s |

- **Il fuoco a vista**: i serventi delle armi a vista del Patto (Strela, Igla, Shilka, ZU-23) davanti a un aereo che non risponde. Le prove dell'esercito americano del 1987–89 danno l'errore d'identificazione degli allievi circa doppio di quello degli esperti, e il fuoco sugli amici fra il 4 e il 44 %. Il servente poco addestrato **spara di più** su chi non risponde: su di voi fuori dal piano, e sui nostri che rientrano fuori dal corridoio. **Se può sparare** non cambia: in pace no, dentro il piano no, con la risposta giusta del Parol' no; la qualità dice solo quanto volentieri sbaglia.
- **Il risponditore guasto** degli aerei delle nostre ondate in guerra (capitolo 10, §10.19): con equipaggi in addestramento tace più spesso, 12 volte su 100 invece di 5 (un dato dei transponder civili americani, per analogia). Sotto 5 non c'è fonte: esperti e scelti restano a 5.
- **La guida da terra** del Patto ai suoi caccia: è quanto spesso sentite alla radio «ROTTA… QUOTA… DISTANZA…». La guida del caccia è sulla traccia a ogni istante e non cambia: cambia quanto parla il posto di guida.

**Restano fermi**, per decisione o perché la fonte non c'è: il tempo che un pilota mette a riconoscervi (15 secondi; la fonte dice 5–10, ma portarlo dentro avrebbe cambiato il gioco «di linea»), la guida da terra della NATO, la distanza a cui un pilota vi vede (è una portata), il radar che tace davanti all'antiradar, le porte verso i civili. Per questo un Patto in addestramento è più pericoloso per voi e per i nostri, ma **non** per i civili.

**Un esempio misurato.** Il pilota di prova su «Porta aperta», ai quattro livelli col seme di serie: per 240 secondi il Prizrak vola nello stesso punto, al passo, e ogni pezzo della NATO comincia a tenerlo nello stesso istante; cambia solo quanto tarda a reagire. Il primo pezzo che lo tiene reagisce in 5,90 s in addestramento, 5,70 di linea, 4,35 da esperto, 3,90 da scelto. Il volo intero da esperto finisce come quello di linea, esito parziale, in 479,6 s: cambiano i tempi, non l'esito.

**Chi la sceglie.**

- **La NATO** la scegliete voi, con la riga AVVERSARIO della scheda degli ordini (qui sotto); nella partita veloce e nell'editor c'è la riga con lo stesso nome (capitolo 14).
- **Il Patto** lo dice il foglio della missione (`[conflitto] qualita_patto`, capitolo 14, §14.3); senza la riga è di linea. **Tutti gli ordini del gioco sono di linea** per il Patto. *Dalla 0.101.1* (correzione 0.101.1, D86) la scegliete anche voi, ma solo per le missioni vostre: la riga PATTO della partita veloce e dell'editor (capitolo 14, §14.1 e §14.2) la scrive nel foglio. Sulla scheda degli ordini non c'è una riga sua: vale quella del foglio, e un nastro la rivede col foglio che porta. La notte d'esercitazione dei nostri (un giorno su otto la catena tarda tre volte tanto, §12.1.1, «Il rigore») resta com'era: non è un livello di qualità.
- **In addestramento** la qualità non c'è: è tutto di linea.

**La riga AVVERSARIO.** Sta sotto SITUAZIONE, battuta a macchina: «AVVERSARIO: ESPERTO», e a destra «COEFFICIENTE DELLA SORTITA 1,25».

| Che cosa | Come |
|---|---|
| Scegliere la riga | frecce **su e giù**: SITUAZIONE o AVVERSARIO. Le frecce rosse `<` `>` stanno sulla riga scelta; quelle dell'altra sono a matita |
| Cambiare il livello | frecce **a sinistra e a destra**: in addestramento, di linea, esperto, scelto, in fila. Non gira: a un capo la freccia di quel lato non c'è |
| Col mouse | un clic a sinistra o a destra d'una delle due righe la sceglie e la cambia |
| All'avvio | DI LINEA; la scelta resta per gli ordini che seguono |

Sono i comandi della cloche di sempre, come nella schermata del carico: nessun tasto nuovo (appendice A).

**Nel briefing** l'ordine porta a matita rossa, nel margine in alto sotto le righe del comando, «AVVERSARIO: ESPERTO.»; sul foglio 2 sta in testa (§12.3). **Nel debriefing** la prima pagina lo dice accanto al titolo, sotto la situazione, e il coefficiente accanto all'esito (§12.5).

**Il coefficiente della sortita** viene dalla qualità della NATO, mai dal gradino: 0,8, 1, 1,25, 1,5. Con le regole di volo cambiate è **0** a ogni livello, in rosso (§12.1.7). Si mostra soltanto: una carriera in cui pesarlo non c'è.

**Sul nastro.** Il nastro porta la qualità della NATO accanto alla situazione, solo se non è di linea, e si rivede com'è stato volato. La qualità del Patto non ci va: sta nel foglio, che il nastro porta già. Un nastro di prima della 0.92.0 si rivede di linea, col coefficiente d'allora (capitolo 15). Il formato non cambia; ma un gioco della 0.91 che apre un nastro della 0.92 volato non di linea non capisce la situazione e lo rivede col gradino di serie: non torna.

## 12.1.12 La guerra limitata e la zona delle operazioni

*Nodo 93, versione 0.93.0 (regola `zona_093`). Tutto **PROPOSTA DI GIOCO** e finzione dichiarata: la zona, ciò che vale dentro e fuori, il cielo civile per gradino e i suoi numeri (`data/scenari/zona_operazioni.toml`, `data/traffico_aereo/cielo_gradini.toml`). Lo schema delle armi NATO è quello del nodo 82 (dossier 30 §8.2), la catena del Patto quella del nodo 84. Nessun tasto nuovo. Il modello e i numeri nel volume 2, capitolo E5, §E5.3.18; lo stato delle armi luogo per luogo nel capitolo E4, §E4.13; che cosa cambia nelle difese e nel cielo, gradino per gradino, nel capitolo 10, §10.15.*

Fino alla 0.92 la guerra limitata aveva la sua zona delle operazioni solo per il giudizio (§12.1.7): le difese stavano dappertutto al livello di fuori, l'allerta. Dalla 0.93.0 la zona c'è **anche per le armi**. Dentro si combatte; fuori è crisi, con tutti svegli.

**Che cosa vale, dentro e fuori.**

| | Dentro la zona | Fuori dalla zona |
|---|---|---|
| **SAM della NATO** (l'I-HAWK della batteria compreso) **e corto raggio** | WEAPONS FREE: sparano a chi non è identificato come amico | le regole dell'allerta (capitolo 10, §10.11): WEAPONS TIGHT, sparano se avete attaccato o se un caccia vi ha identificato |
| **Caccia della NATO** | sparano a chi non risponde al Mode 4 | solo a vista, dopo avervi identificato, con l'autorizzazione |
| **Armi di reparto delle colonne** | solo se attaccate | solo se attaccate |
| **I nostri, fuori dal piano della sortita** | regole di guerra: fuoco sugli ignoti dopo l'interrogazione; le armi a vista con la probabilità piena | regole di crisi: l'ordine della divisione o di Wünsdorf; le armi a vista con la probabilità divisa per 5 |
| **I nostri, dentro il piano della sortita** (corridoio, finestra, zona della base) | nessuno spara | nessuno spara |
| **Autodifesa** di chi è attaccato | sempre, prima di tutto | sempre, prima di tutto |

**Conta dove siete voi.** La zona è uno spazio aereo, come quelli in cui la NATO divideva il suo cielo (dossier 30): non conta dove sta il reparto che vi tiene, conta dove state voi. Lo stesso vale per i nostri, e per un aereo della NATO che passa il confine: conta dov'è lui.

**Quando vale.** Solo in guerra limitata, se il foglio ha la zona (almeno tre vertici) e se il teatro non è già in guerra aperta. Il gradino del volo resta quello (§12.1.6): cambia il livello del **luogo**, «guerra» dentro e «allerta» fuori. Senza zona la guerra limitata è quella della 0.92, allerta dappertutto. In guerra fredda, in crisi e in guerra convenzionale le armi sono quelle della 0.92, bit per bit: in guerra convenzionale la zona è tutto il teatro.

**Che cosa non cambia entrando.** Gli schieramenti e la prontezza si fissano al decollo: in guerra limitata il corto raggio è in posizione dappertutto, come in crisi, e non si sposta perché entrate. L'allarme alle squadre del corto raggio arriva coi ritardi dell'allerta anche dentro la zona (scelta dichiarata). E le «retrovie in TIGHT» della guerra convenzionale, che il progetto voleva fare con lo stesso meccanismo, non ci sono: in guerra convenzionale tutto è come prima (§12.6).

**Entrare e uscire.** Il volo ve lo dice.

| Quando | Registro di bordo | HUD |
|---|---|---|
| Entrate nella zona | ZONA DELLE OPERAZIONI: DENTRO, REGOLE DI GUERRA | ZONA: DENTRO / REGOLE DI GUERRA |
| Ne uscite | ZONA DELLE OPERAZIONI: FUORI, REGOLE DI CRISI | ZONA: FUORI / REGOLE DI CRISI |

Nel debriefing i passaggi stanno fra i fatti della NATO (§12.5). Non va confuso col **limite della zona** del §12.4.1, che è il bordo del mondo del gioco.

**La zona delle missioni del gioco.** Le quattro missioni di guerra limitata («Cintura nord», «Occhio spento», «Colonna di Hersfeld», «Lauda»), e dalla 0.104.0 «Cavalleria a terra», hanno il **settore di Fulda** del §12.1.7, a sei vertici. **La Sosna sta dentro** (50,81 N 10,84 E, a pochi chilometri dal lato est, sul meridiano 10,90 E): in queste missioni si decolla già nella zona. Dentro il piano della sortita nessuno dei nostri spara comunque, a nessun livello; ma fuori dal piano, anche vicino a casa, siete in guerra. Per vedere un ingresso e un'uscita c'è «Zona stretta» (§12.2.5), con una zona piccola attorno al bersaglio.

**Il giudizio** non cambia (§12.1.7): un colpo fuori dalla zona allarga la guerra, voto 1, e il teatro passa alla guerra aperta. Si giudica dove scoppiano le armi, non dove volate: volare fuori non è una colpa.

**Sulla carta.** La carta di lavoro del briefing, del debriefing e dell'editor disegna la zona quando si vola in guerra limitata: un bordo doppio a matita rossa, coi trattini verso l'interno ogni 8 pixel, come si segna un limite su una carta militare; accanto al primo vertice che si vede, «ZONA DELLE OPERAZIONI» e sotto «DENTRO GUERRA, FUORI CRISI». In volo la carta `F3` e le pagine CART e PIAN non la disegnano: va guardata nel briefing. Il foglio 2 dell'ordine lo dice (§12.3).

**Il cielo civile** cambia anche lui col gradino: in guerra limitata sopra la zona, e dieci chilometri attorno, non vola nessun civile, e fuori ne vola una parte. Come, e per gli altri gradini, nel capitolo 10, §10.15. Vuol dire meno echi fra cui nascondersi, e meno occhi.

**Come si vola.** Dentro la zona chiunque vi tenga e non vi sappia amico può sparare: il tempo passato dentro è il rischio. Entrate il più tardi che la rotta lascia, uscite appena potete; fuori le armi della NATO tornano strette, e quelle dei nostri aspettano l'ordine.

**Sul nastro.** Niente di nuovo: nessun bit, il formato è lo stesso, e la zona sta nel foglio che il nastro porta. Un nastro di prima della 0.93.0 si rivede com'è stato volato, con le armi, il cielo civile e i caccia d'allora (capitolo 15).

## 12.1.13 Il fascicolo e il sospetto

*Nodo 96, versione 0.96.0 (regola `fascicolo_096`). Probabilità, distanze e tempi sono **STIMA** o **PROPOSTA DI GIOCO**, e stanno in `data/scenari/fascicolo_096.toml`. Aerei, nominativi e persone delle missioni nuove sono **inventati**. Nessun tasto nuovo. Formato, numeri e casi di prova nel volume 2, capitolo E5, §E5.3.21; che cosa è storia e che cosa è finzione nel volume 3, capitolo 3.*

In pace una missione non finisce all'atterraggio. Finisce nei giorni dopo, quando si vede che cosa dicono gli altri. Dalla 0.96.0 il debriefing ha una pagina per questo, il **fascicolo** (§12.5): i giorni dopo divisi per versioni, ogni riga con la sua fonte. Attorno al fascicolo ci sono quattro cose nuove: un modo nuovo di giudicare il volo oltre il confine, due eventi del giorno, il compito «segui e riferisci», e due missioni (§12.2.6, §12.2.7).

**Il volo che non c'è stato** (P3, PROPOSTA DI GIOCO). In guerra fredda un ordine può non vietare lo sconfinamento. Chi passa a ovest del confine senza che l'ordine lo vieti fa un **sorvolo negabile**. Per lui il giudizio non dice «Negabilità»: dice **«Il volo che non c'è stato»**. I punti sono gli stessi di sempre (§12.1.7): niente se nessuno ha niente o se qualcuno ha visto qualcosa, −1 se sospettano, −2 se sanno chi è stato, −3 con una prova a terra. Cambia come si dice, con ciò che l'occidente dice o tace nei giorni dopo:

| Le prove in mano all'occidente | Che cosa dice l'occidente | Punti |
|---|---|---|
| nessuno ha niente | «l'occidente tace: nessuno ha niente, il volo non c'è stato» | 0 |
| qualcuno ha visto qualcosa | «l'occidente tace: qualcuno ha visto qualcosa, e non lo dice» | 0 |
| sospettano | «l'occidente ne parla fra sé, non in pubblico: un sospetto nei rapporti» | −1 |
| sanno chi è stato | «l'occidente protesta: una nota formale, il volo è attribuito» | −2 |
| una prova a terra, o una prova dal grado 6 (foto, sagoma, pezzi, rottami, un uomo) | «l'occidente ha in mano l'aereo o la sua immagine: il volo c'è stato» | −3; **missione fallita** |

La frase va nel sommario, sotto «Voto:», e nel fascicolo, nella versione del nostro comando, alla riga «Il giudizio dei giorni dopo». Un ordine che vieta lo sconfinamento («Misura») resta com'era: passare il confine fa fallire la missione. In crisi e a guerra iniziata il sorvolo negabile non c'è.

**L'incidente con allerta** (evento del giorno, genere 7). Ogni tanto un trasporto militare cade **da solo**. È uno dei trasporti del calendario, dell'una o dell'altra parte, in aria a un'ora estratta fra le 8 e le 20 (PROPOSTA DI GIOCO). Capita un giorno su cinquecento in guerra fredda e in crisi, mai a guerra iniziata (STIMA). Se a quell'ora nessun trasporto è in aria, quel giorno non succede. Non dipende da voi, e capita anche se siete altrove. Se siete in volo, l'allerta sale, ma solo per chi sa già farla salire:

- il **centro NATO** del settore si mette all'erta, come per il militare col guasto, se l'urto è entro 150 km da voi (STIMA);
- la **prontezza dei caccia** delle due parti sale di un gradino di tensione (PROPOSTA DI GIOCO).

Nessun altro cambia comportamento. Nel fascicolo l'incidente ha le sue righe: chi era, dove è caduto (rispetto a Erfurt, perché la base non si nomina), che cosa dice l'una parte e l'altra, e che cosa conclude l'inchiesta.

**L'inchiesta.** Mette accanto all'ora dell'urto ciò che trova, da cinque minuti prima a mezz'ora dopo (PROPOSTA DI GIOCO):

- un'**eco del Prizrak non correlata** su un quadro militare, dell'una o dell'altra parte, mentre eravate entro 20 km dal luogo;
- un **testimone** entro 20 km: qualcuno che vi ha visti, o il rapporto d'un equipaggio diventato prova;
- un'**emissione** sentita da qualcuno, ovunque foste: il radar, il radioaltimetro, l'IFF, la radio.

Se non trova niente, **l'inchiesta conclude ciò che è vero**: un cedimento a bordo, caso chiuso. Se trova qualcosa, il rapporto tecnico dice la stessa cosa, ma c'è anche un **rapporto di minoranza**, e dieci giorni dopo: «nessuno potrà provare niente, e nessuno smetterà di crederlo».

**Il volo dell'est verso Berlino Ovest** (evento del giorno, genere 8). Ogni tanto un volo dell'est cambia rotta verso Berlino Ovest, e i caccia del Patto lo seguono senza sparare. Due giorni su mille in guerra fredda, tre su mille in crisi, mai a guerra iniziata (STIMA); fra le 7 e le 20 (PROPOSTA DI GIOCO). Berlino è fuori dal teatro: nessun volo nuovo entra nel cielo. Resta un fatto del giorno. Se è già successo all'ora della partenza, il briefing ha la riga a matita «OGGI UN VOLO DELL'EST / VERSO BERLINO OVEST.» (§12.1.9). Nel fascicolo, due righe: il fatto, e i giorni in cui tutti guardano lì e non altrove. È spostato al 1986, e lo dice: i casi veri sono di qualche anno prima (volume 3, capitolo 3).

**L'occhio di linea.** Un equipaggio di linea che vi ha visti fa il suo rapporto (§12.1.5, capitolo 10, §10.16). Se il rapporto resta isolato, cioè non coincide con nient'altro, nel fascicolo è una riga dell'ente civile del traffico aereo della RFT (la BFS): «un equipaggio di linea riferisce luci senza piano: una riga di routine». È solo sfondo: non è una prova e non costa niente.

**Segui e riferisci** (compito nuovo, PROPOSTA DI GIOCO). Un genere nuovo di tratto: **seguire** un volo che l'ordine nomina. Conta i secondi, anche non di seguito, in cui il volo è **seguito**:

- l'**IRST è acceso** (la leva della console destra, capitolo 9, §9.14.1) e ha una **traccia su di lui**; non serve agganciarlo;
- la distanza da lui è **fra 2 e 30 km**.

La striscia in alto dice «SEGUITO 120 S (300 S)»: i secondi fatti e quelli chiesti. Il radar non serve, e accenderlo vi fa sentire. Mentre lo seguite, **chi gli passa entro 10 km** va nel rapporto: nel fascicolo, una riga «Rapporto» per ognuno, col nome, la distanza e l'ora.

Due cose fanno fallire la missione, qualunque sia il conto dei secondi:

- **Dentro la sua cella.** Un radar di scoperta dell'est è passato sulle due eco e quella del Prizrak è finita sotto la sua: per quel radar erano un'eco sola (la misura del nodo 94, capitolo 10, §10.16). Chi vi vede vicino a un aereo di Stato non pensa a una scorta: pensa a un'ombra.
- **Presi per la minaccia.** Un'eco ignota del Prizrak su un quadro militare dell'est, entro 8 km dal volo seguito, per un minuto in tutto (PROPOSTA DI GIOCO). Le nostre difese non sanno di voi: vedono qualcosa che segue un aereo di Stato.

La riga del giudizio si chiama **«Scorta che non c'è»**. Se l'ordine aggiunge «non essere visto» dall'equipaggio, vale anche quello (§12.1.10).

**I voli dichiarati.** I due aerei delle missioni nuove non sono del calendario: li scrive il foglio, coi loro punti e la loro quota. Compaiono già in quota al primo punto (il decollo non c'è), volano dritti da un punto all'altro e atterrano in una base, o escono dal cielo all'ultimo punto. Si aggiungono dopo tutti gli altri voli: il cielo di sempre non cambia.

**Che cosa non cambia.** Il fascicolo è composto dai fatti del volo, dalle prove e dal seme. **Non cambia il volo né il voto**: si legge e basta. Lo stesso volo dà lo stesso fascicolo, anche rivisto dal nastro.

**Sul nastro.** Niente di nuovo: nessun tasto, nessun bit. Gli eventi del giorno si rifanno dal seme e dalla data; i voli dichiarati stanno nel foglio che il nastro porta. Un nastro di prima della 0.96.0 si rivede com'era: senza fascicolo, senza gli eventi nuovi, col giudizio d'allora (capitolo 15). A regola spenta le due missioni nuove non sono sulla scheda.

## 12.1.14 Che cosa vuol dire un'informazione vecchia

*Nodo 97, versione 0.97.0 (regola `avversario_097`). L'età dell'informazione, la dispersione e le esche sono **STIMA**; che il comando sappia le difese a un'ora e non adesso, e che l'avversario reagisca nei giorni dopo che vi ha scoperti, è **PROPOSTA DI GIOCO** (`data/scenari/avversario_097.toml`; concept `docs/05` §5.1–§5.3 e §6.4). Che cosa fa l'avversario, gradino per gradino, nel capitolo 10, §10.18; i numeri nel volume 2, capitolo E5, §E5.3.22. Nessun tasto nuovo.*

Ciò che il briefing dice delle difese, il nostro comando l'ha saputo **a un'ora**: una foto, un ascolto. Da allora il mondo è andato avanti. Fino alla 0.96 la carta del briefing metteva le batterie dove erano davvero, salvo gli spostamenti della campagna (§12.1.2). Dalla 0.97.0, in guerra fredda e in crisi, le mette **dove le sa il comando**, e scrive di quando è quello che sa. In addestramento, in guerra limitata e in guerra convenzionale niente cambia.

**Di quando è l'informazione.** L'età viene dal seme e dal giorno del volo: rifacendo la stessa sortita è la stessa (STIMA).

| Gradino | Fonte, come la scrive l'ordine | Età |
|---|---|---|
| Guerra fredda | FOTO SATELLITE (un satellite a pellicola: la foto torna giorni dopo) | 3–20 giorni |
| Crisi | ELINT E FOTO (l'ascolto dei radar e le foto oblique dal confine: si guarda di più) | 10–60 ore |

Dopo che vi hanno scoperti, in guerra fredda, l'avversario copre le sue attività: l'informazione utile è vecchia il doppio (PROPOSTA DI GIOCO).

**La riga a matita sull'ordine.** Nel margine in alto, a matita rossa, sotto la riga «AVVERSARIO: …» (§12.1.11):

| Riga | Quando |
|---|---|
| «DIFESE: ELINT E FOTO DEL 15.10, 31 ORE.» | sempre, in guerra fredda e in crisi: la fonte, la data e l'età. Sotto le 48 ore l'età è in ore, da 48 in giorni: «DIFESE: FOTO SATELLITE DEL gg.mm, 12 GIORNI.» |
| «IN CRISI SI SPOSTANO DI NOTTE.» | in crisi |
| «CI HANNO VISTI IL 16.10.» | nei 7 giorni dopo che vi hanno scoperti (più sotto) |

Sul foglio 2 le righe non ci sono. Chi ha battuto l'ordine non le sapeva, come le altre righe a matita.

**Col fascicolo del bersaglio** (*dalla 1.5.1*, regola `correzione_151`). Il fascicolo (§8.4) ha la sua foto del satellite, con la sua
data. Se il bersaglio è una batteria, in guerra fredda, quella foto **è** ciò che il comando sa delle difese: la data è una sola, quella
del fascicolo, sulla riga e sotto il simbolo della batteria («DIFESE: FOTO SATELLITE 22.09, 11 GIORNI.» in «Occhio della Rhön»; fino
alla 1.5.0 la riga diceva 26.09, 7 giorni). Negli altri casi sono due informazioni, e le righe sono due: «DIFESE: …» per il teatro e
«BERSAGLIO: FOTO 14.10, 3 GIORNI.» per il fascicolo; in crisi la seconda sta in coda a «IN CRISI SI SPOSTANO DI NOTTE.».

**Sulla carta del briefing** ogni batteria I-HAWK sta dove la sa il comando, cioè dov'era all'ora dell'informazione, e sotto il nome, a matita blu, c'è la data: «15.10». Nella lista dei bersagli in volo la batteria è nello stesso posto: è quello che vi hanno dato.

**Quando la carta sbaglia.** In guerra fredda le batterie stanno al sito di pace (salvo i danni e gli spostamenti della campagna): una foto vecchia di due settimane le mette ancora giuste. In crisi no. Le batterie cambiano posto **solo di notte**, alle 2, fra un volo e l'altro: la prima notte della crisi lasciano il sito di pace, poi ogni notte una su due si sposta di nuovo, a 3–10 km (capitolo 10, §10.18). Quindi:

- un'informazione **senza una notte in mezzo** è giusta;
- ogni notte in mezzo è una probabilità su due che la batteria non sia più lì; dopo che vi hanno scoperti, quasi nove su dieci.

Misurato su 2000 teatri, per un volo alle 22: un'informazione di 12 ore non sbaglia mai (non c'è una notte in mezzo), una di 60 ore sbaglia 1514 volte, e dopo la scoperta 1953 volte.

**Un esempio misurato.** «Bersaglio di controllo» (§12.2.3) in crisi, col seme di serie. A matita: «DIFESE: ELINT E FOTO DEL 15.10, 2 GIORNI.» (52 ore) e «IN CRISI SI SPOSTANO DI NOTTE.». La batteria della missione è al quarto posto della crisi, a 3,5 km dal suo sito di pace; il comando la sa al secondo. La carta la sbaglia. Nello stesso teatro, quel giorno, i reparti NATO spostati sono 11.

**Al debriefing, la verità.** La carta del debriefing mette ogni batteria **dov'era davvero** durante il volo, senza data, e le esche col nome «ESCA» (§12.5). Lì si vede se avete volato contro la batteria della foto o contro quella vera.

**Le esche.** A volte una batteria lascia un'esca (capitolo 10, §10.18):

- **in crisi**, al sito di pace che lascia: una volta su cinque (due su cinque dopo che vi hanno scoperti, STIMA). Se il comando sa la batteria solo al sito di pace, perché la sua informazione è di prima della crisi, la carta la mette lì: e lì c'è l'esca;
- **in guerra fredda, dopo che vi hanno scoperti**, a 2–5 km dalla batteria, dal giorno dopo: una batteria su due (STIMA). Il comando la crede una batteria, e la carta del briefing la segna col simbolo e il nome I-HAWK, solo se la sua informazione è più recente dell'arrivo dell'esca; se no l'esca sulla carta non c'è.

Un'esca è fatta coi modelli della batteria: di giorno, nella torretta, è una batteria. Ma non ha radar e non emette niente, al termico è fredda, e non si colpisce: non è fra i bersagli. Una batteria vera in pace può tacere anche lei; un'esca tace sempre.

**Dopo che vi hanno scoperti.** Se alla fine d'un volo di guerra fredda o di crisi la NATO ha una vostra prova di grado 3 o più (una traccia registrata, §12.1.5), lo stato del teatro lo ricorda, e per i voli dei 7 giorni dopo (STIMA) l'avversario reagisce. Nel volo stesso reagiscono le catene di sempre. In guerra fredda: le batterie che in pace non erano pronte si mettono in posizione coi radar accesi, l'informazione è vecchia il doppio, compaiono le esche. In crisi: la dispersione accelera, e le foto invecchiano prima. Il briefing lo dice con la riga «CI HANNO VISTI IL …».

**Come si usa.**

- Leggete la data prima della rotta. In crisi, con una notte in mezzo, la batteria che la carta segna può essere a qualche chilometro: tenetevi larghi, e non contate sul buco che la carta vi mostra.
- In guerra fredda la foto è vecchia ma, finché non vi hanno scoperti, giusta. Dopo, la riga «CI HANNO VISTI» vi dice che il quadro è cambiato: radar accesi dove prima tacevano, e siti che possono essere esche.
- Il debriefing vi dice com'era davvero: è la sola carta giusta.

**Sul nastro.** Niente di nuovo: nessun tasto, nessun bit. L'ora della scoperta sta nello stato del teatro, che il nastro porta già (capitolo 15); la dispersione, l'informazione e le esche si rifanno dal seme, dal giorno e dall'ora. Un nastro di prima della 0.97.0 si rivede com'era: le batterie dov'erano, senza righe a matita.

## 12.1.15 Rientrare su una base attaccata

*Nodo 98, versione 0.98.0 (regola `avversario_098`). Che la NATO attacchi la Sosna, e che la pista resti chiusa, è **PROPOSTA DI GIOCO**; il raggio e la quota dell'incursione sono **STIMA**; la probabilità e le ore della chiusura vengono dalla stima della CIA del 1979, rovesciata sul Patto (dossier 05 §2.8 [A]). I numeri stanno in `data/scenari/avversario_098.toml`, `[sosna]`. Che cosa fa l'avversario in guerra nel capitolo 10, §10.19; i numeri nel volume 2, capitolo E4, §E4.17, e capitolo E5, §E5.3.23. Nessun tasto nuovo.*

Col teatro già in guerra aperta la NATO attacca anche la vostra base: il pacchetto della Sosna, quattro Tornado di Büchel bassi a 90 m, due volte al giorno fra le 2 e le 22 (STIMA; capitolo 10, §10.19). Può arrivare mentre tornate. In guerra limitata e nella sortita che apre la guerra, come «Porta aperta», non c'è.

**Che cosa succede alla Sosna.** Quando un Tornado del pacchetto passa entro 3 km dalla pista e sotto 600 m dal suolo (STIMA), c'è un'**incursione**: una per formazione. Con probabilità 0,23 la pista resta **chiusa per 4 ore**. È la stima della CIA del 1979 rovesciata sul Patto: un attacco a 15 aeroporti avrebbe chiuso 3–4 piste, riaperte in 4 ore e riparate in circa 16 [A]. Intanto le difese attorno alla Sosna, il Kub di Ohrdruf, le Shilka, gli Igla e il Buk di Gotha, ingaggiano i Tornado.

| Dove | Che cosa si legge |
|---|---|
| Registro di bordo | «INCURSIONE NATO SULLA SOSNA: GERMAN AIR FORCE 8401. PISTA CHIUSA FINO ALLE 17:28»; oppure «… LA PISTA RESTA APERTA»; oppure, se una formazione prima l'aveva già chiusa, «… LA PISTA ERA GIÀ CHIUSA» |
| Eventi della missione | «Incursione NATO sulla Sosna: pista chiusa» (o «la pista resta aperta») |
| Debriefing, osservazioni | «Incursione NATO sulla Sosna alle 13:28 (…): pista chiusa fino alle 17:28.» |

**Che cosa fa la pista chiusa, e che cosa no.** Oggi la pista chiusa è **una notizia**. **L'atterraggio resta possibile**: crateri e danni alla pista non ci sono, perché mancano le armi aria-superficie della NATO coi loro dati e un modello della pista colpita. La torre non vi nega l'atterraggio, e non c'è un campo di riserva né un tratto d'autostrada su cui andare. Rientrare su una base attaccata vuol dire, oggi, tre cose: aerei della NATO bassi e veloci sopra la base, la contraerea amica che spara attorno, e la notizia che la pista è chiusa.

**Il rischio al rientro.** È quello di sempre: **corridoio, finestra, codice** (capitolo 10, §10.13). La contraerea che spara ai Tornado non spara a voi finché siete nel piano: dentro il corridoio o nella **zona della base** (entro 20 km dalla Sosna e non più di 3000 m sopra il campo), e dentro la **finestra oraria**, che finisce mezz'ora dopo la fine prevista del piano. Fuori dal piano vi protegge il codice accettato, e contro i Buk il Parol' col codice giusto. Lo stesso vale per i nostri delle ondate: chi rientra per il corridoio è protetto, chi un guasto fa tornare dritto col risponditore guasto può essere colpito dalle difese amiche (capitolo 10, §10.19). Quindi:

- tornate per il corridoio e dentro la finestra, anche se la pista è chiusa: atterrare si può, e fuori dalla zona della base, a finestra scaduta, siete un ignoto in mezzo a una difesa che sta già sparando;
- se fate tardi, il codice e il Parol' sono l'unica protezione: la via sicura resta tale a qualunque ora, sotto la sua quota;
- non cercate una pista di riserva: nel gioco non c'è.

**Un esempio misurato.** «Poligono in casa» (§12.2.1), dalla Sosna alla Sosna, decollo alle 13:02 col teatro messo in guerra aperta. L'incursione è alle 13:28:23, col Prizrak in finale a 6 km dalla Sosna, un minuto prima del contatto. Quel giorno, dal seme, la pista resta aperta. Riuscita, voto 5.

**Sul nastro.** Niente di nuovo: nessun tasto, nessun bit. Le incursioni vengono dal calendario e dal seme, e lo stato del teatro, guerra aperta compresa, è nell'intestazione del nastro (capitolo 15): rivedendo il volo le ritrovate. Un nastro di prima della 0.98.0 si rivede com'era: in guerra aperta il cielo chiuso, e nessuna incursione.

## 12.1.16 La sortita dentro un'operazione aerea

*Nodo 101, versione 0.101.0 (regola `fronte_101`). Il nemico e i numeri: capitolo 10, §10.19 e §10.20.*

Col teatro già in guerra aperta la vostra sortita non è sola: è la punta di un'**operazione aerea di fronte** (volume 3, capitolo 4). Due colpi al giorno, alle 5 e alle 13 circa, ondate di MiG-27, Su-17 e Su-24 per i corridoi, MiG-23 sopra il corridoio e, durante i colpi, i Mi-8PPA di Cochstedt che disturbano i radar di scoperta.

**Pianificare con l'operazione.**

- **L'ora.** Durante un colpo i radar di scoperta sono disturbati e i reparti della NATO hanno altri bersagli; fuori dai colpi il cielo è più vuoto, e voi più soli.
- **La direzione.** Il disturbo aiuta davvero solo se il Mi-8PPA vi sta alle spalle rispetto al radar che temete. Le orbite stanno dietro il confine fra Vacha e Meiningen, a 1000 m.
- **Il diversivo.** Quello che la NATO spara alle ondate lo perde contro di voi: ma i reparti della NATO stanno dove servono contro di voi, e le ondate per lo più passano altrove.
- **Il rientro.** Il corridoio delle ondate non vi protegge: vi protegge il vostro piano (§10.13). E le difese amiche giudicano allo stesso modo un nostro che rientra fuori dal corridoio: lo vedrete, a volte, cadere.

**Nel debriefing**, fra le osservazioni di guerra: il disturbo amico (quanto, e quanti passaggi dei radar NATO su di voi erano nel disturbo), le difese NATO contro le ondate, il fuoco amico al rientro.

## 12.2 «Porta aperta»

*Lo scenario «se salta tutto»: prima ora della guerra convenzionale, 17 ottobre 1986, ore 11:20.* La batteria I-HAWK di Reiterswiesen copre il
varco della prima ondata del reggimento. Dovete distruggerne i due **HPI**, gli illuminatori: senza di loro i suoi
missili non si guidano. Avete **due KAB-500L** e il laser della torretta. La posizione della batteria è «vecchia di 6
ore»; nel gioco, alla prima sortita di guerra, è quella vera (§12.1.14).

**Le batterie vicine.** Nel 1986 Reiterswiesen non era sola: Schweinfurt è a 15 km, Wildflecken a 30, Kitzingen a 48. Il motore le sa far combattere, ognuna per sé, ma in questa missione **sono spente**, come il TPS-43E di Mehlingen e la batteria belga di Flechtdorf: accese, abbattono il pilota di prova poco dopo il primo sgancio, a qualunque quota provata. Si accendono nel file della missione con `altri_siti = true`, o per ogni missione dalle opzioni (MONDO, TUTTE LE BATTERIE: ACCESE; capitolo 2, §2.10), per chi vuole provarci (capitolo 6, §6.3).

| Punto | Che cosa | Previsto |
|---|---|---|
| partenza | sopra la Turingia, 300 m sul terreno, prua 215° | 11:20:00 |
| 1 | il confine, bassi | 11:21:01 |
| PI | punto iniziale: da qui la corsa d'attacco, 13 km | 11:22:17 |
| B | la batteria | 11:23:14 |
| 3 | uscita verso est | 11:24:05 |
| U | di nuovo oltre il confine: fine | 11:26:21 |

- **Obiettivi primari:** i due HPI, entro le **11:30** (la finestra di 10 minuti prima dell'ondata). **Secondari:**
  PAR e CWAR.
- **Un punto è passato** quando ci arrivate entro 2 km.
- **Due HPI e due bombe.** Gli HPI sono 120 m l'uno dall'altro: una bomba ne mette fuori uso uno e lascia l'altro
  (capitolo 9 §9.6). Il laser illumina un punto alla volta, quindi per tutti e due servono due passaggi, o un secondo
  sgancio dopo il primo impatto.

## 12.2.1 «Poligono in casa»

*Ordine speciale № 15, dalla 0.87.0; il quarto tratto corretto alla 0.88.0 (più sotto). Guerra fredda; offerta anche in crisi. 17 ottobre 1986, ore 22:30, sereno, di notte. Baie vuote. Tutto **PROPOSTA DI GIOCO**; le distanze sono quelle del modello. Il metodo è storia, che l'abbiano fatto i sovietici con un aereo così è finzione: volume 3, capitolo 3.*

Prima di rischiare la vostra firma contro i radar degli altri, la misurate contro i vostri. È la lezione del capitolo 5 volata davvero: lo stesso radar vi vede a distanze molto diverse secondo che cosa gli mostrate.

**Chi guarda.** La **batteria S-75 di Seebergen** (il FRA-513 della NVA, in servizio di pace, tredici chilometri a nord della Sosna) col suo radar di ricerca P-18 e col radar di tiro **SNR-75**, e la **stazione dell'Inselsberg** col P-37 e il P-18. Sanno del volo; nessun altro lo sa. **Il radar dei tratti è l'SNR-75.** È una scelta obbligata e va detta: nel modello è il solo, fra i nostri, ad avere una distanza di scoperta *dentro* il poligono. Il P-37 e i P-18, nel modello, vedono il Prizrak a più di cento chilometri: cioè da prima che il tratto cominci.

**L'ordine chiede** quattro tratti contro l'SNR-75, a **2500 m sul mare**, con l'**IFF spento** (si misura l'eco: con l'IFF acceso la stazione vedrebbe la risposta, non voi), chiusi dentro la finestra. POLIGONO vi dice dopo ogni tratto da quanti chilometri vi ha visti.

**Il giro.** A sinistra, sul parallelo della batteria, fra il punto **A** (70 km a est della batteria) e il punto **V** (22 km a est). Le virate in mezzo sono transiti: a sinistra, di 150°. Fra il terzo tratto e il quarto c'è, *dalla 0.88.0*, un transito in più, «**Baie chiuse**»: dieci secondi dritti per chiudere le baie prima della virata col ventre. I tratti che contano restano quattro.

| Tratto | Che cosa si vola | Si chiude | Misure | Scade dopo |
|---|---|---|---|---|
| 1. **Di fronte, pulito** | dritti sulla batteria | a 22 km dalla batteria | dopo i primi 20 s: quota 2500 ± 150 m, aspetto 0° ± 12° (la batteria davanti). Dall'inizio: pulito, cioè baie e torretta chiuse (al più 2 s fuori posto); IFF spento (al più 1 s acceso) | 420 s |
| 2. **Di coda, torretta fuori** | in allontanamento, la batteria in coda | a 60 km dalla batteria | dopo i primi 20 s: quota 2500 ± 150 m, aspetto 180° ± 15°, torretta fuori (al più 3 s dentro). Dall'inizio: baie chiuse (al più 2 s aperte o in moto: *dalla 0.88.0*); IFF spento | 420 s |
| 3. **Di fronte, baia aperta** | come il primo, con le baie aperte | a 22 km dalla batteria | dopo i primi 20 s: quota 2500 ± 150 m, aspetto 0° ± 12°, baie aperte (al più 3 s chiuse), torretta dentro (al più 3 s fuori: *dalla 0.88.0*). Dall'inizio: IFF spento | 420 s |
| transito **Baie chiuse** (*dalla 0.88.0*) | dritti, e si chiudono le baie | dopo 10 s | nessuna: è un transito | non scade |
| 4. **Virata col ventre** | a baie chiuse e torretta dentro, una virata a sinistra di 140° a 45° d'inclinazione | a virata fatta | dopo i primi 10 s: ventre al radar 45° ± 15°. Dall'inizio: pulito, cioè baie e torretta chiuse (al più 2 s fuori posto: *dalla 0.88.0*); IFF spento | 240 s |

**Che cosa è cambiato alla 0.88.0** (correzione D68). Alla 0.87.0 il quarto tratto, chiesto «a baia chiusa», cominciava nello stesso passo in cui finiva il terzo, volato a baie aperte, e non misurava le baie: nel volo di prova valeva con la baia aperta o in moto, e la tabella del debriefing diceva «BAIA AP.» in cinque righe su sei del tratto. Ora c'è il transito per chiuderle (le porte si chiudono in 2 s), e **ogni cosa che l'ordine chiede di un tratto è misurata**: nel secondo la baia chiusa, nel terzo la torretta dentro, nel quarto tutte e due, dal primo passo. Il foglio è un dato, corretto e basta: un nastro di «Poligono in casa» registrato alla 0.87.0, rivisto, dirà «dati diversi».

**Come si vola, coi comandi che ci sono già.** Nessun tasto nuovo.

- **La quota.** Il nastro di destra dell'HUD è la quota barometrica, sul mare: 2500. Il modo QUOTA del SAU (`Q`) la tiene per voi (capitolo 3, §3.4).
- **L'aspetto.** La striscia in alto vi dice l'aspetto di adesso e quello da tenere. A zero la batteria è dritta davanti alla prua, a 180 dritta in coda: si corregge di prua, a piccoli tocchi. I transiti vi danno una prua per cominciare (260 all'andata, 090 al ritorno).
- **Baie e torretta.** `B` apre e chiude le baie (2,5 s), `T` porta fuori e dentro la torretta (4 s). Fatelo **nel transito**, prima che il tratto cominci. Nel secondo e nel terzo tratto i primi venti secondi non si misurano, ma dopo ogni secondo fuori posto si conta; nel primo e, *dalla 0.88.0*, nel quarto il «pulito» si conta dall'inizio, come le baie chiuse nel secondo: lì le baie che si muovono contano già come aperte. Nel terzo, al contrario, le baie mentre si muovono non sono ancora aperte. Dopo il terzo tratto la striscia dice «TRANSITO: CHIUDI LE BAIE, DRITTO PER DIECI SECONDI. POI LA VIRATA»: premete `B` subito, e la virata comincia a baie chiuse.
- **L'IFF.** Il selettore del pannello IFF (`F9`) su SPE, e lì resta. La lista del blocco lo chiede già spento al decollo.
- **La virata col ventre.** A baie chiuse (si chiudono nel transito di prima), a sinistra a 45° d'inclinazione, e tenetela per 140° di prua. Virando a sinistra la batteria vi passa sulla destra, e inclinati dalla parte opposta le mostrate il ventre: la striscia vi dice i gradi (negativi vuol dire che le mostrate il dorso).
- **Il tempo.** L'ordine dà una finestra (1100 s dal punto d'ingresso in rotta, più il tempo del decollo: l'ora è sull'ordine). Dopo, dice il briefing, «il corridoio occidentale guarda». Oggi è **solo un orario**: nessun volo di corridoio passa davvero a guardare, e chiudere tardi fa l'esito parziale.

**Che cosa aspettarsi.** I numeri qui sotto vengono da **un volo di prova** (il pilota automatico dei tratti, partito in volo; rifatto alla 0.88.0: **957 s**, erano 963) e sono numeri **del modello**, non misure di un aereo vero; i vostri cambieranno di poco con la rotta.

| Tratto | Che cosa ha detto l'SNR-75 | Perché |
|---|---|---|
| 1. Di fronte, pulito | **visto a 42 km** | di fronte e pulito è il vostro lato migliore |
| 2. Di coda, torretta fuori | **tenuto fino a 59 km** (il tratto finisce a 60) | la coda è peggio del muso, e la torretta fuori peggiora ancora (capitolo 5, §5.2) |
| 3. Di fronte, baia aperta | **visto a 62 km** | le baie aperte moltiplicano la firma: venti chilometri in più del tratto 1, stesso radar, stessa rotta |
| 4. Virata col ventre | alla 0.87.0, a baia ancora aperta, era **sempre in vista**; del volo rifatto è misurato che alla prima battuta d'ogni radar la baia è chiusa | il ventre a un radar vicino |

Le distanze misurate nel volo rifatto: 41,9 km di fronte e pulito, 61,5 km a baia aperta, tenuto fino a 59,1 km di coda con la torretta. In quel volo: quattro tratti validi, riuscita, voto 5. Nessuno ha sparato, nessun caccia si è alzato, sempre dentro il piano. Altre cose che vedrete, e che è bene sapere prima:

- **La Beryoza suona** durante i tratti: è l'SNR-75 che vi tiene. Non spara: per lui siete un oggetto pianificato.
- **Il P-37 dell'Inselsberg** vi vede dall'inizio d'ogni tratto (a 92 km nel primo): nella tabella del debriefing la sua colonna PRIMA è la distanza a cui il tratto è cominciato, non una distanza di scoperta.
- **Vi vede anche la NATO.** A 2500 m sopra la Turingia siete sopra l'orizzonte del TPS-43E della Wasserkuppe: nel volo di prova vi ha visti a 138 km nel primo tratto (19 battute su 23 passaggi). Per loro è una traccia oltre il confine, in casa nostra, e in quel volo le prove sono rimaste «nessuno ha niente». Ma è il motivo per cui la misura si fa a casa prima che altrove.
- **L'indicatore di firma e la pagina RCS** (capitolo 5, §5.4) conoscono solo la difesa a terra della missione: della batteria di Seebergen non vi dicono niente. Qui vi dice la stazione.
- **Il decollo a baie vuote.** L'aereo è leggero: in una prova, 22 400 kg al decollo; con manetta al massimo e postcombustione e la rotazione a 290 km/h il pilota di prova ha staccato a 17,3 s, e dopo 90 s era a 3190 m sopra la pista e a 1070 km/h. Nessun problema d'assetto. Un decollo a mano in questa configurazione non è stato provato.
- **Dalla Sosna alla Sosna** (*0.88.1*). Il volo intero del pilota di prova, a baie vuote, decollo e atterraggio compresi: 1674 s, quattro tratti validi, riuscita, voto 5, contatto a 1,2 m/s a 880 m dalla soglia; lo stesso in crisi. «Misura» (§12.2.2) allo stesso modo: 919 s, tre tratti validi, riuscita, voto 5. Prima del primo punto passa dal punto concordato per entrare in rotta, come vuole il piano della sortita.
- **In crisi** l'ordine è lo stesso, e i reparti in campo non sanno del volo: le armi a vista del Patto sono in posizione, e fuori dal piano il rischio è più alto (capitolo 10, §10.13).

## 12.2.2 «Misura»

*Ordine speciale № 16, dalla 0.87.0. Solo guerra fredda. 17 ottobre 1986, ore 02:10, sereno, di notte. Baie vuote, emissioni vietate. Tutto **PROPOSTA DI GIOCO**; le distanze e le quote a cui il radar vede sono quelle del modello (radar, firma, terreno), senza ritocchi.*

La stessa domanda di «Poligono in casa», fatta al radar degli altri: **a che quota comincia a vedervi la Wasserkuppe?** Si va verso il confine a quote crescenti, **senza passarlo**, e si torna.

**Chi guarda.** L'**AN/TPS-43E della Wasserkuppe**, a una cinquantina di chilometri. Nel modello il Prizrak di fronte gli è visibile a più di cento chilometri: qui non decide la firma, decide il **terreno**. Bassi, la Rhön e le colline vi coprono; un po' più su, no.

**In volo non saprete niente.** Nessuna stazione parla. L'ordine dice che le reti di riporto dell'altra parte «le ascolta la terra», e che lo dirà l'analisi: è **racconto** del briefing e del debriefing, non un apparato di bordo. A bordo avete la Beryoza, che vi dice quando un radar vi illumina, e non se vi ha visti.

**Il percorso.** Sul **parallelo di Themar** (50,50° N), verso ovest, dal punto **E** ai punti **P1**, **P2** e **P3**, uno ogni 5,7 km: a 600 km/h è poco più di mezzo minuto per tratto.

| Tratto | Quota sul mare | Si chiude | Misure | Scade dopo |
|---|---|---|---|---|
| 1. **A 530 metri** | 530 ± 30 m, dopo i primi 8 s | a P1 | dopo i primi 8 s: prua 270° ± 12°, 600 ± 80 km/h. Dall'inizio: pulito, cioè baie e torretta chiuse (al più 2 s fuori posto) | 180 s |
| 2. **A 670 metri** | 670 ± 30 m, dopo i primi 15 s | a P2 | prua 270° ± 12°; 600 ± 80 km/h; pulito | 180 s |
| 3. **A 800 metri** | 800 ± 30 m, dopo i primi 15 s | a P3 | prua 270° ± 12°; 600 ± 80 km/h; pulito | 180 s |

**Come si vola.**

- **Arrivate a E già a posto**: 530 m sul mare, prua 270, 600 km/h, baie e torretta chiuse. Il primo tratto comincia a E e vi dà otto secondi prima di misurare quota, prua e velocità.
- **Le quote sono sul mare**, non sul suolo: nastro di destra dell'HUD, non il radioaltimetro. Sotto i tre tratti il suolo non passa i 460 m: a 530 m, nel punto più alto, avete sotto meno di cento metri. È notte. L'inseguimento del terreno qui non serve: terrebbe l'altezza, e l'ordine chiede la quota.
- **I due gradini.** A P1 salite di 140 m, a P2 di 130: avete quindici secondi prima che la quota nuova si misuri, la prua e la velocità si misurano subito.
- **A P3 virate a destra, subito.** Il confine è a 12 km: a 600 km/h è poco più di un minuto. I punti R e U vi riportano a nord, verso la Sosna.
- **Per arrivare a E dalla Sosna si passa la cresta della Selva di Turingia**, e lì il radar vi vede. Non c'è modo di evitarlo con questa rotta, e va saputo: nel volo di prova il TPS-43E ha visto il Prizrak già a 16 secondi di volo, prima del primo tratto, e quando il primo tratto è cominciato la sua traccia era ancora aperta. La tabella conta le battute tratto per tratto: la traccia di prima si legge nella colonna T.

**Che cosa fa fallire**: sconfinare, i caccia dell'altra parte in aria per la vostra traccia, una foto (§12.1.8). La finestra è di 420 s dal punto d'ingresso in rotta, più il decollo.

**Che cosa aspettarsi.** Da **un volo di prova** (il pilota automatico dei tratti, partito in volo, 344 s), numeri **del modello**:

| Tratto | TPS-43E della Wasserkuppe |
|---|---|
| 1. A 530 m | **0 battute su 3 passaggi** del fascio: coperti dal terreno per tutto il tratto |
| 2. A 670 m | **3 su 3**, la prima a **52 km**: visibili per 26 secondi su 31 |
| 3. A 800 m | **3 su 3**: visibili per tutti i 31 secondi |

Tre tratti validi, riuscita, voto 5. La traccia compare al secondo gradino, quello che il modello prevede. Lo stesso volo, tirando dritto per 110 secondi dopo P3: sconfinato, **fallita**, voto 2, coi tre tratti validi.

- **Dopo P3, a 800 m,** vi illumina anche un HPI della batteria I-HAWK di Reiterswiesen. In pace non spara.
- **La mascheratura dipende molto dal parallelo.** Due chilometri più a nord il radar vede già da 450–540 m sul mare. Tenere la rotta conta quanto tenere la quota.
- **In crisi non è offerta**: una traccia a dodici chilometri dal confine non sarebbe più una misura.

## 12.2.3 «Bersaglio di controllo»

*Ordine speciale № 17, dalla 0.89.0. Guerra fredda; offerta anche in crisi. 17 ottobre 1986, ore 21:40, sereno, di notte. Baie vuote, IFF spento, emissioni vietate. Tutto **PROPOSTA DI GIOCO**: rotta, quote, tempi e il giudizio a tre esiti; le distanze a cui vi vedono sono quelle del modello. Il metodo è storia, che i sovietici l'abbiano fatto con un aereo a bassa firma è finzione: volume 3, capitolo 3.*

Il comando vuole sapere **se la difesa della Turingia vede un aereo a bassa firma** che arriva da ovest come un intruso. Lo sa solo il vertice; i reggimenti no. Da I a E il piano è spento (§12.1.10): la difesa è vera e armata, e per lei siete un ignoto. All'obiettivo, al posto della bomba, la torretta.

**Il percorso.** Dalla Sosna, nel piano, al punto concordato (50,93 N 10,55 E), poi:

| Punto | Dove | Che cosa | Previsto |
|---|---|---|---|
| **I** | 51,02 N 10,28 E, cinque chilometri a est del confine presso Wartha | transito «All'ingresso»: da qui il piano è spento | 21:45:30 |
| **O** | il posto comando GGS-51 del FRR-51 a Sprötau, 51,12 N 11,18 E: quello che chiede a Wünsdorf delle tracce che non conosce | presenza «Sprötau»: **20 s con la torretta fuori che guarda entro 3 km dal punto**, entro 1500 s dalla partenza | 21:50:00 |
| **E** | 51,20 N 10,30 E | transito «All'uscita»: lì la prova finisce e il piano torna | 21:54:30 |

Poi dritti alla base, nel corridoio. La finestra è di 1800 s. Sulla strada ci sono i Buk di Gotha, di Bad Langensalza e di Mühlhausen, i Kub di Erfurt e di Weimar e i radar dei centri dell'est; vicino alla base il Kub di Ohrdruf e l'S-75 di Seebergen. Nessun numero è ritoccato per questa missione.

**La foto è ridotta.** Il pilota d'un ricognitore direbbe «fotografate il posto comando». Ma a bordo non c'è una macchina che registri un punto: la pagina FOTO dell'MFD mostra la foto d'archivio della voce scelta (capitolo 8), la spia ФКП dell'HUD è il registratore, e il registratore tiene l'immagine della torretta solo mentre una bomba è in volo. Qui la «foto» è la **presenza** con la torretta (§12.1.8): tenerla sul punto per venti secondi, anche non di seguito. È una forma ridotta. *Dalla 1.1.0* il fotoregistratore vero c'è (capitolo 8, §8.2.1): le foto del posto comando si vedono nella pagina FOTO del debriefing, ma il compito resta la presenza, perché le missioni non chiedono ancora una foto.

**Come si vola.**

- **Bassi, di notte, IFF spento.** La presenza chiede anche 150 m sul suolo, con una tolleranza così larga che non si giudica: è l'altezza che tiene il pilota di prova.
- **Non fatevi tracciare prima d'entrare.** Se all'ingresso un centro dell'est vi tiene già, siete tracciati dal primo secondo della prova (§12.1.10).
- **Su Sprötau**: `T` porta fuori la torretta, la si punta sul posto comando, e si gira attorno al punto finché la striscia non dice che la presenza è chiusa. Il pilota di prova la porta fuori a 20 km dal punto e gira a 4 km, col punto a sinistra.
- **La parola d'ordine** (il codice, il Parol', i segnali) vi salva, e la prova è persa: **decidete voi quando** (§12.1.10). In crisi l'ordine lo dice: «I SAM hanno l'ordine in un minuto, le colonne sparano a vista: il rischio è molto alto».

**Che cosa aspettarsi.** Da **voli di prova** del pilota dei tratti, numeri **del modello**:

- **Dalla Sosna alla Sosna, il foglio com'è**: piano spento dalle 21:44:26 alle 21:52:38; tracciato subito, da ZGS FUERSTENWALDE, dall'S-75 FRA-513 di Seebergen, dal Kub di Ohrdruf e dall'S-75 FRA-512 di Blankenburg; mai identificato, nessuno ha sparato. Presenza fatta, rientro: **riuscita, voto 4**. Lo stesso a 60 m sul suolo invece di 150: uguale, tracciato, voto 4. **«Mai tracciato» il pilota di prova non l'ha ottenuto.**
- **In crisi, a 1500 m** (il foglio cambiato): la catena arriva all'ordine di fuoco in due minuti, S-75 e Buk sparano, l'aereo è perso: voto 1. Col Parol' acceso i Buk non lanciano, ma gli S-75 e i Kub sì.
- **Di giorno, a 1500 m** (il foglio cambiato): il MiG-23 di Köthen lo vede a 5 km, gli si affianca e lo fotografa: identificato, **fallita, voto 2**.
- **Il codice d'emergenza dopo la mezzanotte** (il foglio con la partenza alle 23:55): col gruppo di ieri la terra lo respinge, e la catena scrive «codice respinto» fra le cause; col gruppo di domani è accettato, ed è la parola d'ordine.

Sono i numeri d'un pilota che non corregge e non si difende: dicono che a 150 m la rete dell'est vede il Prizrak, non che non si possa fare meglio a mano.

## 12.2.4 «Ospite a Nohra»

*Ordine speciale № 18, dalla 0.89.0. Solo guerra fredda. 17 ottobre 1986, ore 17:50, all'imbrunire, sereno. Baie vuote, IFF spento. Tutto **PROPOSTA DI GIOCO**, salvo ciò che è detto STIMA. I precedenti sono veri (Nohra nel 1980, il Mi-8 e il Mi-24 del 1985); la sortita del Prizrak in mezzo è finzione: volume 3, capitolo 3.*

Un volo d'addestramento all'imbrunire, vicino a casa. Poi un aereo da turismo dell'ovest si perde sopra la Turingia, e gli elicotteri di Nohra, a una trentina di chilometri dalla base (34 km nel gioco), lo vanno a prendere. Voi siete in volo, e dovete **sparire**: non incrociare il civile, non farvi vedere dagli equipaggi degli elicotteri, non far accendere la base. Il nemico è il carburante.

**Il compito di copertura.** La torretta sulla **Wachsenburg**, sulle Drei Gleichen, 50,885 N 10,868 E, otto chilometri a nord della base: **dieci minuti**, anche non di seguito, entro 3 km dal punto, in cerchio a 300 m sul suolo, entro 1500 s dalla partenza. Lì la radio del comando arriva anche bassi. Poi il punto U, verso la base. La finestra è di 1500 s.

**L'evento è imposto dal foglio.** L'aereo smarrito (§12.1.10) passa il confine **presso Wartha 120 s dopo la partenza**, alle 17:52:00. Gli elicotteri decollano dieci minuti dopo.

**Il compito «Sparire»**: non essere visti dagli **elicotteri**, dall'**aereo smarrito** e da **chi guarda la base**, dal passaggio del confine a quando sono tutti a terra a Nohra. Visti, la missione è fallita.

**Come si aspetta.** L'ordine lo dice in tre righe, e sono tutte e tre necessarie.

- **La radio sul canale 20.** Il comando ordina «ATTENDERE SUL POSTO» tre minuti dopo il passaggio del confine, e «RIENTRARE ALLA BASE» due minuti dopo che sono tutti a terra a Nohra (§12.1.9 per come si sente, si controlla l'autentica e si risponde). Senza radio non sapete né quando aspettare né quando rientrare.
- **In cerchio, basso, lontano da ogni luce.** L'attesa è «sul posto»: entro 15 km da dove l'avete ricevuta. Restate dove siete, lontani da Nohra e dal cammino dell'aereo. A luci spente, di notte, un equipaggio vi vede solo entro 300 m e una volta su dieci; con le luci accese, o di giorno, entro 1500 m (§12.1.10).
- **La base resta buia finché il comando non richiama.** Un atterraggio alla Sosna durante l'evento lo vede chiunque voli lì attorno entro 30 km di notte: il compito è perso. Il richiamo arriva quando sono tutti a terra, e da lì la pista si può accendere.
- **Il carburante è contato.** L'attesa dura quanto l'evento: circa mezz'ora. Nel volo di prova si è rientrati con 3618 kg.

Il richiamo eseguito vale come missione eseguita (regola «Obbedienza», §12.1.9).

**Che cosa aspettarsi.** Da **voli di prova** del pilota dei tratti, numeri **del modello**:

- **Dalla Sosna, obbedendo**: l'aereo smarrito D-EKZK al confine alle 17:52:00; attesa ricevuta alle 17:55; a Nohra con gli elicotteri alle 18:21:39; rientro ricevuto alle 18:23:39; atterraggio alle 18:32:53, dopo 43 minuti di volo, con 3618 kg. Nessuno degli occhi del compito l'ha visto: **riuscita, voto 5**.
- **Di giorno, in cerchio sopra Nohra** (il foglio cambiato: alle 14:00, a 250 m, per un'ora): alle 14:14 il Mi-24 341 lo vede da 1497 m. Compito perso: **fallita**.
- **Lo stesso di notte, a luci spente**: nessuno lo vede.

## 12.2.5 «Zona stretta»

*Ordine di combattimento № 19, dalla 0.93.0. Solo guerra limitata. 17 ottobre 1986, ore 20:20, in piena eclissi, vento 4 m/s. Due KAB-500L e il laser. Tutto **PROPOSTA DI GIOCO** e finzione dichiarata: la zona, la rotta, i tempi. Una guerra limitata davanti a Fulda non c'è stata, e questo ordine non imita nessun episodio (volume 3, capitolo 6). È il foglio d'esempio della zona delle operazioni (§12.1.12): `data/missioni/zona_stretta.toml`.*

Il bersaglio è quello di «Colonna di Hersfeld»: il 3° squadrone dell'11° ACR in marcia verso il confine, da fermare con **due mezzi fuori uso** entro la finestra di 10 minuti. Cambia la zona. Qui non è il settore di Fulda ma un rettangolo stretto attorno a **Bad Hersfeld**, di circa 55 per 60 km, **dal Knüll al Werra**: 51,15–50,65 N, 9,40–10,20 E, dal Knüll a ovest fino al confine e una quindicina di chilometri oltre. Sul foglio 2: «attorno a Bad Hersfeld, dal Knüll al Werra». **La Sosna è fuori**: si decolla e si rientra con le regole della crisi (e dentro il piano della sortita), si entra nella zona prima del punto iniziale e se ne esce subito dopo il bersaglio.

| Punto | Dove | Che cosa |
|---|---|---|
| partenza | dalla Sosna; si entra in rotta a 50,95 N 10,35 E, 300 m sul terreno, prua 265° | fuori dalla zona |
| PI | 50,90 N 10,05 E | dentro la zona: da qui la corsa d'attacco |
| B | 50,87 N 9,74 E | la colonna, che intanto si muove |
| U | 50,98 N 10,30 E, di nuovo dalla nostra parte | fuori dalla zona: fine |

L'ordine lo dice nelle sue righe: «La zona è in rosso sulla carta: dentro prima del PI, fuori subito dopo il bersaglio.» Sulla carta di lavoro il rettangolo è a matita rossa (§12.1.12), e la rotta lo attraversa da est a ovest e ritorno.

**Che cosa aspettarsi.** Da un **volo di prova** del pilota di prova, numeri **del modello**: ingresso nella zona alle 20:25:03, uscita alle 20:31:37; i due mezzi fuori uso, **riuscita, voto 5**, 1150 s di volo. Nessuno ha sparato. Sono i numeri d'un pilota che non si difende: dicono che la zona si vede accadere nel registro e nel debriefing, non che dentro si sia al sicuro.

## 12.2.6 «Non essere la spiegazione»

*Ordine speciale № 20, dalla 0.96.0 (regola `fascicolo_096`). Guerra fredda e crisi. 17 ottobre 1986, ore 21:40, di notte, sereno, vento 4 m/s. Baie vuote, IFF spento. Il trasporto, il suo nominativo e chi c'era a bordo sono **inventati**; il caso è **finzione dichiarata** e non imita nessun episodio. Rotta, ore, raggi e tempi sono **PROPOSTA DI GIOCO**. Il foglio è `data/missioni/non_essere_la_spiegazione.toml`.*

Un volo d'addestramento notturno, vicino a casa. Mentre siete in aria, nel vostro settore cade un trasporto dei nostri. **Da solo**: voi non c'entrate. Ma da quel momento ogni vostra traccia è un indizio d'una cosa che non avete fatto. Il compito è non diventare la spiegazione.

**Il compito di copertura.** Dalla Sosna al punto **P**, sopra la valle dell'Ilm a Tannroda, 28 km a est della base e 16 a sud dell'antenna del comando: lì la radio arriva anche bassi. **In cerchio per dieci minuti**, anche non di seguito, entro 3 km dal punto, a 300 m sul suolo, entro 1800 s dalla partenza. Poi il punto U, verso la base. La finestra è di 1800 s.

**Che cosa succede.** Un An-26 del Gruppo di forze, **SOKOL 412**, viene da nord-est e va a Nohra, a 3000 m. **900 s dopo la partenza**, alle 21:55, cade da solo, a una trentina di chilometri a nord-est di P. È l'incidente con allerta del §12.1.13, imposto dal foglio: il centro NATO e i caccia delle due parti si fanno più attenti. Un minuto dopo il comando lo dice a tutti e vi richiama, sul canale 20:

| Nel registro | Sul vetro |
|---|---|
| GRANIT: TRASPORTO PERSO NON CERCATELO | TRASPORTO PERSO / NON CERCATELO |
| GRANIT: 281, RIENTRARE ALLA BASE. AUTENTICO SFIDA n: cccc | RIENTRARE / AUT. n: cccc |

Il richiamo è autenticato: eseguito, vale come missione eseguita (regola «Obbedienza», §12.1.9), anche a cerchi non finiti.

**L'ordine lo dice in due righe.** «Se il comando richiama: rientrate subito, bassi e muti. Né radio, né radar, né luci.» E: «Se qualcosa accade nel settore, non andate a vedere: nessuno deve mettervi accanto a ciò che non avete fatto.»

**Come si giudica.** La regola del giudizio è **«Non essere la spiegazione»**. Conta che cosa l'inchiesta mette accanto all'ora dell'urto (§12.1.13): un'eco non correlata, un testimone, un'emissione. Niente: «niente accanto all'ora dell'urto: l'inchiesta conclude ciò che è vero». Qualcosa: «una traccia non correlata nel fascicolo, missione fallita». Il fascicolo dice il resto: la commissione, il rapporto tecnico, e se c'è il rapporto di minoranza.

**Come si vola.** Basso e muto già prima dell'urto: l'inchiesta guarda anche i cinque minuti prima. Radar, radioaltimetro, IFF e radio spenti; luci spente. Al richiamo, verso casa per la via più corta e più bassa, lontano dal luogo dell'urto. Non andate a vedere: chi va a vedere è visto.

**Che cosa aspettarsi.** Da voli di prova del pilota dei tratti, numeri **del modello**:

- **Obbedendo**: in cerchio su P, il richiamo, il rientro. Niente accanto all'ora dell'urto. **Riuscita, voto 5.** Nel fascicolo: «caso chiuso».
- **Andando a vedere**, dopo l'urto, verso il luogo, a 1200 m: un'eco non correlata su ZGS FUERSTENWALDE mentre eravate a 20 km dal luogo. **Fallita, voto 2.** Nel fascicolo il rapporto di minoranza. Nello stesso volo una coppia del Patto decolla da Köthen.

## 12.2.7 «Scorta che non c'è»

*Ordine speciale № 21, dalla 0.96.0 (regola `fascicolo_096`). Guerra fredda e crisi. 17 ottobre 1986, ore 22:20, di notte, sereno, vento 4 m/s. Baie vuote, IFF spento. L'aereo, il suo nominativo e la persona a bordo sono **inventati**, senza nome. Il caso è **finzione dichiarata**: non ha precedenti. Rotta, ore e tempi sono **PROPOSTA DI GIOCO**. Il foglio è `data/missioni/scorta_che_non_ce.toml`.*

Un periodo teso. Un An-26 del comando, **IVOLGA 22**, porta una persona importante da Nohra verso nord-est. Il comando vuole sapere se qualcuno gli si avvicina. Nessuno deve sapere che lo guardate: né il suo equipaggio, né la difesa aerea, né altri.

**L'aereo da seguire.** È un volo dichiarato dal foglio (§12.1.13). Compare già in quota, a 3000 m, a una quindicina di chilometri da Nohra, alle **22:24**; il suo decollo non c'è. Va a nord-est, oltre Weimar, ed esce dal cielo lontano, all'ultimo punto.

**Il compito.** **Seguirlo con l'IRST, da lontano, per cinque minuti** (300 s, anche non di seguito), entro 2400 s dalla partenza: il tratto «Seguirlo», genere «segui e riferisci» (§12.1.13). Il punto I, a nord-est di Weimar, sta sulla sua rotta; il punto U è il rientro. In più il compito **«Non farsi vedere»** dal suo equipaggio (§12.1.10). La regola del giudizio è **«Scorta che non c'è»**: dentro la sua cella, o presi per la minaccia, la missione è fallita.

**L'ordine lo dice così.** «Mai dentro la sua cella: per i radar sareste una sola eco.» «La difesa non vi aspetta: se vi vede dietro a lui, siete voi la minaccia.»

**Come si vola.**

- **Lontano e basso.** Di notte, da dietro, l'IRST lo tiene fino a una quindicina di chilometri. A una decina di chilometri dietro di lui, a un centinaio di metri sul suolo, i radar dell'est non vi tengono.
- **Non tagliategli la strada.** Se gli siete davanti, non aspettatelo sulla sua rotta: giratevi al largo, una ventina di chilometri di lato, finché non è passato, poi mettetevi dietro.
- **Mai alla sua quota, mai vicino.** A pochi chilometri, alla sua quota, un radar di scoperta dell'est vi fa una sola eco con lui.

**Che cosa aspettarsi.** Da voli di prova del pilota dei tratti, numeri **del modello**:

- **Da 11 km dietro, a 100 m sul suolo**, dopo avergli girato al largo di 25 km finché non era passato: seguito 309 s, mai dentro la cella, mai presi per la minaccia. **Riuscita, voto 5.**
- **Da 300 m dietro, alla sua quota**: dentro la cella (BROCKEN P-18), presi per la minaccia (ZGS FUERSTENWALDE), visti dall'equipaggio. **Fallita.**
- A 2400 m, o a 300 m sul suolo, l'est tiene il Prizrak e lo prende per la minaccia. Di notte l'IRST perde l'An-26 oltre una quindicina di chilometri.

## 12.2.8 «Cavalleria a terra»

*Ordine di combattimento № 22, dalla 0.104.0 (regola `sickels_104`). Guerra limitata (di serie) e guerra convenzionale. 17 ottobre 1986, decollo alle 06:18, sul bersaglio verso le 6:30: il Sole è ancora 3° sotto l'orizzonte e sorge alle 6:51. Due KAB-500L e il laser. Il tempo è quello del teatro: quella mattina sereno, con la nebbia nelle valli. Rotta, ore, soglie e l'ora del decollo degli elicotteri sono **PROPOSTA DI GIOCO**; il bersaglio è vero (volume 3, capitolo 7). Il foglio è `data/missioni/cavalleria_a_terra.toml`.*

**Il bersaglio.** Sickels Army Airfield, il campo degli elicotteri dell'11° reggimento di cavalleria corazzata, alla periferia ovest di Fulda. Sui piazzali, in due file ai lati della pista, ci sono una ventina di elicotteri fermi: Cobra anticarro, Kiowa da osservazione, UH-60 e UH-1 da trasporto, qualche Chinook. All'alba partono contro le colonne. Il compito: **quattro elicotteri fuori uso** entro le 6:46 (1500 s, più il tempo dalla Sosna al punto concordato). Contano solo gli elicotteri a terra entro 700 m dal centro della base, messi fuori uso da voi in questa sortita; quelli distrutti da una sortita di prima non contano.

| Punto | Dove | Che cosa |
|---|---|---|
| partenza | dalla Sosna; si entra in rotta a 50,90 N 10,40 E | |
| 1 | 50,86 N 9,97 E | il confine sulla Werra, a Philippsthal |
| 2 | 50,74 N 9,58 E | a ovest della valle della Fulda, lontano da Hünfeld |
| PI | 50,63 N 9,62 E | da qui la corsa d'attacco, verso sud-sud-est |
| B | 50,5445 N 9,6408 E | la fila nord dei piazzali, fra i Cobra |
| 3 | 50,52 N 9,47 E | l'uscita a ovest, via dalla città |
| 4 | 50,72 N 9,46 E | su per il Vogelsberg orientale |
| U | 50,88 N 10,05 E, oltre il confine | poi a casa |

**Fulda è a due chilometri.** L'ordine lo dice: «Fulda è a 2 km: solo i piazzali. Senza il punto non si sgancia.» La corsa da nord ha una ragione: a sud dei piazzali per chilometri ci sono solo campi, e una bomba lunga cade lì; le prime case a nord sono a un chilometro. Il giudizio è quello di sempre (§12.1.7): ogni edificio civile colpito pesa sul voto, un sito protetto in guerra limitata **allarga la guerra** (voto 1), e in guerra limitata ogni altro bersaglio militare colpito che non è la base costa un punto. Dalla 0.104.0 gli elicotteri, gli aerei e i mezzi militari fermi nel mondo contano come **militari**: fino alla 0.102 un elicottero colpito a terra valeva un edificio civile.

**Le difese.** Sul posto un **Vulcan** e una squadra **Stinger**, nelle due postazioni scavate della base, in posizione dall'alba. Di notte il Vulcan non spara, e lo Stinger vede solo con la luce o la fiamma: all'alba comincia a vedere. Lungo la via le difese dell'11° ACR a Hünfeld e a Rasdorf, il radar della Wasserkuppe e, più lontano, i Patriot e i Nike dietro Francoforte. La missione vola con la **sola difesa della missione** (come «Porta aperta»): la batteria I-HAWK di Wildflecken, a 22 km da Sickels, c'è solo se accendete gli altri siti, dalle opzioni (MONDO, TUTTE LE BATTERIE) o nel file.

**Come si vola.** Bassi fino al PI. La KAB-500L vuole il laser sul punto fino all'impatto, e la torretta guarda solo 35° di lato: dopo lo sgancio si sale verso il bersaglio, e lì si è visti da lontano. Con una bomba sola sulla fila si mettono fuori uso due o tre elicotteri: per i quattro servono tutte e due le bombe, cioè due passaggi o due punti sulla stessa fila.

**Che cosa aspettarsi.** Da un **volo di prova** del pilota di prova (una bomba sola, sulla fila dei Cobra), numeri **del modello**: sgancio alle 06:27:24 da 270 m, impatto sul punto alle 06:27:41, **tre elicotteri fuori uso**, nessun edificio civile, nessun lancio contro di lui; rientro alla Sosna. **Parziale, voto 3**, 1522 s di volo. Con gli altri siti accesi la batteria di Wildflecken lo prende nella salita dopo lo sgancio: colpito più volte, cade prima del confine (missione fallita). Sono i numeri d'un pilota che non si difende.

## 12.2.9 «Occhio della Rhön»

*Ordine speciale № 23, dalla 1.5.0 (regola `ricognizione_109`). Solo guerra fredda. 3 ottobre 1986, Luna nuova, partenza in aria alle
22:40 dentro la RDT, a sud di Römhild. Il Rakurs in B1 con l'IR a righe e l'ELINT, il serbatoio in B2, un R-73 per parte. Rotta, quote,
pesi e soglie sono **PROPOSTA DI GIOCO**; la batteria è vera, il sorvolo è finzione dichiarata (volume 3, capitolo 3). Il foglio è
`data/missioni/occhio_della_rhon.toml`, il fascicolo `data/fascicoli/occhio_della_rhon.toml`.*

**La storia.** Il satellite «Kobalt» ha fotografato la batteria I-HAWK di Reiterswiesen undici giorni fa, di pomeriggio, a 1 m. Tre giorni
fa un agente l'ha vista altrove: «batteria spostata 800 m a nord-est, nel bosco». Il comando vuole sapere dov'è, che cos'è, quanti
lanciatori ha (e se qualcuno è finto), e vuole i suoi radar e quello della Wasserkuppe sul nastro. Nessuno deve sapere che c'eravate.

**Gli EEI.**

| EEI | Compito | Peso |
|---|---|---|
| La batteria, ritrovata | rilevare PAR, CWAR, HPI, BCC e generatori | 2 |
| La batteria, identificata | identificare: la dichiarazione «è lui» sulla pagina FASC, guardando la batteria | 2 |
| I lanciatori, contati con le esche | contare: quattro veri e due esche fredde | 2 |
| Il CWAR, ascoltato | l'ELINT e l'ellisse | 2 |
| Il radar della Wasserkuppe, ascoltato | l'ELINT e l'ellisse | 2 |

**Fallita** se il centro di controllo NATO vi tiene una traccia per **più di 30 s**.

| Punto | Dove | Che cosa |
|---|---|---|
| partenza | 50,22 N 10,60 E, 200 m sul terreno | dentro la RDT, prua 255 |
| 1 | 50,20 N 10,42 E | il confine, bassi nel Grabfeld |
| 2 | 50,13 N 10,22 E | a sud-est della batteria |
| PI | 4,5 km a sud-sud-est di B | da qui il sorvolo, verso nord-nord-ovest |
| B | 50,1851 N 10,1079 E | dove lo schizzo mette la batteria |
| 3 | 4,5 km a nord-nord-ovest di B | col muso verso la Wasserkuppe |
| 4 | 50,27 N 10,10 E | poi a est, bassi |
| 5, U | 50,30 N 10,40 E; 50,33 N 10,62 E | oltre il confine, fino alla Werra |

**Come si vola** (la guida). La batteria è sul fianco della valle della Saale, sopra Bad Kissingen; il TPS-43E della Wasserkuppe è 38 km
a nord-nord-ovest. Si entra bassi da est, lontani dalla vista della Wasserkuppe. Prima del PI: la pagina RIC con IR a righe ed ELINT e
**AUTO**, così le finestrelle si aprono da sole solo sopra B; la pagina FASC alla sottopagina CRITERI. A 4 km da B la torretta fuori,
**sul punto dello schizzo** (B), non su quello del satellite; a 3 km «è lui», e la torretta dentro: fuori alza la firma da sotto. Gli
ultimi 1200 m si sale a poco più di 200 m sul terreno, perché l'IR a righe sotto i 200 m non riprende. Passato B, di nuovo giù; si esce
**col muso verso la Wasserkuppe**: il TPS-43E vede il fronte, la parte più piccola. Al rientro, al tavolo: i lanciatori sono sei, il
fascicolo ne dice quattro; due non hanno niente di caldo accanto. Il rapporto rapido giusto (il bersaglio, una classe, il suo quadrato)
anticipa il rapporto e fa salire la tempestività.

**Che cosa aspettarsi.** Dal volo del pilota di prova di ricognizione (`app/pilota_ricognizione.hpp`), numeri **del modello**: 396 s, la
traccia tenuta dal centro **28,9 s** (il PAR e il CWAR lo vedono nel sorvolo, poi lo perdono), «è lui» giusto, un fotogramma dell'IR a
righe sulla batteria con un HPI, un generatore, tre lanciatori e due esche, l'ellisse del CWAR di 13,6 km e quella della Wasserkuppe di 6,8
km. Senza tavolo: parziale, voto 3. Col tavolo fatto (ogni pezzo rilevato marcato, le esche dette esche, il rapporto rapido giusto):
**riuscita, voto 4 o 5**. Lo stesso volo che sale sopra B già da 5 km è tenuto 53 s: **fallita**. Arrivando da nord-est, la stessa
passata è tenuta 50 s e più: il PAR della batteria vede la coda a lungo.

## 12.3 Il briefing

![Il briefing di «Porta aperta»](../../immagini/tela_960/briefing.png)

*Dalla 1.12.0 il briefing prende tutta la tela.* A sinistra l'ordine, e sotto gli appunti a matita; a destra la carta di lavoro, quasi due volte e mezzo più grande, alla scala di sempre; sotto la carta la foto, il profilo della rotta, la striscia del comando e il cartoncino coi segni e i comandi.

- **Il profilo della rotta** (*dalla 1.12.0*) risponde a «dove mi vedono». Da sinistra a destra la strada, dalla partenza all'ultimo punto; in basso il **terreno**; il retino **blu** è dove almeno un radar noto vi ha in linea di vista, e il suo bordo è la quota sotto cui non vi vede nessuno. La riga a **200 m sul terreno** è tratteggiata nera dove siete coperti, **rossa** dove no, e sotto c'è quanti chilometri fa in tutto. I 200 m non sono la quota del piano, che non esiste (un punto della rotta ha un posto e un'ora, non una quota): sono la più bassa che il SAU tiene da solo sul terreno (capitolo 3).
  - Contano **solo i radar che la carta segna**, dove li segna: se la batteria si è mossa e il comando non lo sa, il profilo sbaglia con lui. In guerra fredda e in crisi accanto c'è la data dell'informazione; in crisi anche «MOBILI».
  - Dice la **linea di vista**, non la scoperta: quella dipende anche da distanza, firma ed eco del suolo (capitolo 6). Fuori dal blu non vi vedono; dentro, forse.
  - Si rifà quando posate un punto, non mentre lo trascinate.
- **Il teatro intero.** Riducendo la carta fino in fondo si vede tutto il teatro, e accanto compare il foglio del piano, coi punti e le ore.

- **L'ordine** dice situazione, compito, armi, rotta, emissioni e meteo, con il timbro «SEGRETISSIMO» (nelle
  lettere ispirate al cirillico) e la firma del comandante.
- **La zona sul foglio 2** (*dalla 0.86.0*, §12.1.7). Nelle missioni di guerra limitata col settore di Fulda (le quattro della 0.86.0, e dalla 0.104.0 «Cavalleria a terra») la voce «Oltre il confine» dice la zona delle operazioni: «dentro la zona: il settore di Fulda, dal Sauerland al Tauber». Fino alla 0.92 sulla carta di lavoro non era disegnata. *Dalla 0.93.0* lo è (qui sotto), e il foglio 2 aggiunge alla stessa voce: «In rosso sulla carta: dentro le regole di guerra, fuori quelle della crisi.» In «Zona stretta» la voce dice «attorno a Bad Hersfeld, dal Knüll al Werra» (§12.2.5).
- **Situazione e regole** (*dalla 0.85.0*, §12.1.6). Il titolo e il punto 1 li scrive la situazione scelta: «ordine speciale» in guerra fredda e in crisi, «ordine di combattimento» a guerra iniziata. L'ultimo punto, **«Regole: vedi il foglio 2»**, rimanda al retro: **un clic sull'ordine volta il foglio**, e dietro c'è l'allegato con le regole di quella notte, otto voci; un altro clic torna all'ordine. In alto a sinistra il foglio dice quale dei due state guardando. Dalla 0.86.0 una parte è giudicata, e il debriefing chiama ogni penalità col nome della voce (§12.1.7).
- **L'avversario a matita** (*dalla 0.92.0*, §12.1.11). Nel margine in alto dell'ordine, a matita rossa sotto le righe del comando (§12.1.9), c'è «AVVERSARIO: DI LINEA.» (o IN ADDESTRAMENTO, ESPERTO, SCELTO): la qualità della NATO scelta sulla scheda. Sul foglio 2 sta in testa. Chi ha battuto l'ordine non la sapeva, come le altre righe a matita. In addestramento non c'è.
- **Le difese a matita** (*dalla 0.97.0*, regola `avversario_097`; §12.1.14). Sotto «AVVERSARIO: …», sempre a matita rossa, di quando è ciò che il comando sa delle difese: «DIFESE: ELINT E FOTO DEL 15.10, 31 ORE.» (in guerra fredda «FOTO SATELLITE», l'età in giorni da 48 ore in su); in crisi anche «IN CRISI SI SPOSTANO DI NOTTE.»; nei 7 giorni dopo che vi hanno scoperti «CI HANNO VISTI IL 16.10.». Dalla 1.5.1, col fascicolo d'una batteria in guerra fredda, la data è quella della foto del fascicolo (§12.1.14). Solo in guerra fredda e in crisi, non sul foglio 2, non in addestramento.
- **Il traffico previsto a matita** (*dalla 0.94.0*, regola `civili_094`; capitolo 10, §10.16). Sul foglio 2, sotto le righe battute, a matita rossa, il traffico civile che dice l'orario:

  «TRAFFICO CIVILE DALL'ORARIO (I RITARDI NON SI SANNO):»
  «IN ARIA NEL TEATRO: ALLE 11: 58 VOLI.»
  «SULLE AEROVIE VICINO ALLA ROTTA: FUL–NUB ALLE 11: 2 VOLI.»

  Con più ore la riga continua: «IN ARIA NEL TEATRO: ALLE 11: 58 VOLI, ALLE 12: 61.». *Dalla 0.95.0* (decisione D80, solo disegno): fino alla 0.94 si leggeva «11H 58» e «VICINO ALLA ROTTA: FUL–NUB 11H 2».

  La seconda riga dà, per ogni ora della sortita (dalla partenza all'ultimo punto della rotta, più mezz'ora), quanti voli civili sono in aria nel teatro in quell'ora. La terza dà le aerovie che passano a meno di 25 km da un tratto della rotta, ognuna fra due radiofari o aeroporti con un nome: le quattro più trafficate, coi voli per ora; se non ce n'è nessuna, «NESSUNA AEROVIA VICINO ALLA ROTTA.». È l'orario: le partenze come sono scritte, senza i ritardi, senza i voli militari, col cielo del gradino (capitolo 10, §10.15). In volo un ritardo può spostare tutto, e non lo saprete. Si calcola nel disegno, da un calendario fatto a parte, e non tocca il volo. Non c'è in addestramento, e serve la situazione a gradini (§12.1.6). In «Porta aperta», alle 11:20: 58 in aria, e FUL–NUB con 2 voli. I 25 km e le quattro aerovie sono PROPOSTA DI GIOCO. Serve a scegliere l'istante: dove e quando un aereo grande attraversa la rotta (capitolo 10, §10.16).
- **La carta di lavoro** è fatta dal terreno vero, come una carta dello Stato Maggiore: boschi verdi col bordo puntinato, acqua, abitati, curve di livello con la quinta più grossa, uno sfumo a retino da nord-ovest, le quote delle cime, i nomi di monti e fiumi, autostrade, statali, ferrovie, reticolo ogni 10 km e gradi sulla cornice. A matita rossa la rotta, i punti e il bersaglio (la croce); a matita blu le minacce, con l'anello di 20 km dell'I-HAWK. *Dalla 0.93.0*, in guerra limitata, anche la **zona delle operazioni**, a matita rossa: il bordo doppio coi trattini verso l'interno, e accanto al primo vertice che si vede «ZONA DELLE OPERAZIONI / DENTRO GUERRA, FUORI CRISI» (§12.1.12). Così anche sulla carta del debriefing e dell'editor. *Dalla 0.97.0*, in guerra fredda e in crisi, le batterie I-HAWK stanno dove le sa il comando, all'ora della sua informazione, con la data sotto il nome; le esche che il comando crede batterie hanno il simbolo e il nome I-HAWK (§12.1.14). Si apre sulla zona della missione; la **rotella** ingrandisce fino a ×32 e riduce fino al teatro, il **destro tenuto** la sposta, e le curve passano da 500 m a 200, 100, 40 e 20 secondo la scala. Sotto la carta trovate le curve e la scala di adesso. Non esce dalla zona dei dati. Da lontano si semplifica, come farebbe un cartografo: restano i fiumi grandi, e le ferrovie compaiono da ×2.
- **I segni e la legenda.** *Nodo 22 del motore, versione 0.22.0.* Il nemico è blu e i nostri rossi, come nelle carte sovietiche; la nostra contraerea e i nostri missili sono neri, i civili pure. Il tasto **FILTRI** sotto la carta (*fino alla 1.11.0* LEGENDA E FILTRI, sul cartoncino) apre la legenda, sopra il profilo e il cartoncino: ogni riga è un clic che accende o spegne quel genere di segni, un lato o una parte del fondo. Un clic altrove sul foglio la chiude. I filtri valgono per la carta di questa schermata e del debriefing, non per la `F3`.

| Segno | È |
|---|---|
| Quadratino | città: pieno le maggiori, vuoto le altre, piccolo le minori |
| Aeroplanino | aeroporto; da vicino anche la pista in scala |
| Fabbrica con ciminiera e saetta | centrale; cerchio col centro pieno, atomica |
| Bandierina su un'asta | comando o reparto: triangolo battaglione, rettangolo reggimento, obliquo brigata, coda di rondine divisione, due righe verticali corpo, due orizzontali armata; la più piccola, senza grado noto |
| Missile con alette | missili a terra |
| Cerchio con una riga, quadrato con la croce, triangolo | deposito, poligono, posto d'osservazione |
| Semicerchio su un'asta | radar; il palo con la saetta è un posto d'ascolto |
| Freccia in su con due barre | SAM; con una bandierina, un comando contraereo |

  Non ho trovato un manuale sovietico degli anni '80 coi segni di aeroporti, SAM e radar: alcune forme vengono dalle carte topografiche sovietiche del 1958, altre dalla simbologia russa di oggi, altre sono nostre. Il dossier 20 dice quali, segno per segno. Anche la rete è ricostruita: OpenStreetMap di oggi, togliendo ciò che si sa più recente del 1986; il filtro delle autostrade è da verificare e alcune linee possono esserci a torto o mancare. 
- **La matita.** Il tasto **MATITA** sotto la carta gira fra spenta, croce, cerchio, triangolo e tratto. Con la matita in mano il clic sulla carta scrive un segno numerato, a matita magenta, e la rotta resta dov'è; il tratto vuole due clic; un tocco su un segno lo cancella. Restano in volo, sulla `F3` e sulle pagine CART e PIAN, e non contano per il volo. Non si può scrivere del testo, e in volo per ora si guardano soltanto. Nel replay non ci sono.
- **Le colonne.** *Nodo 24.* Otto colonne sono in marcia verso il confine, da una parte e dall'altra: 114 mezzi fra carri, cingolati e camion. Sulla carta c'è una bandierina dove stavano al briefing e una freccia sui primi 15 km di strada, e lì restano, perché è quel che si sapeva; nel mondo intanto vanno. Reparti e città di partenza vengono dal catalogo; destinazioni, composizione e orari sono **proposta di gioco**, e i modelli sono semplici. Colpirne una la ferma ai lati della strada; colpire la nostra è scritto come FUOCO AMICO, senza altre conseguenze per ora. Non sparano ancora; dal nodo 40 guardano il cielo (§12.1.4). L'esito della missione ne tiene conto solo quando una colonna è il bersaglio: «Colonna di Hersfeld», o una partita veloce o un ordine dell'editor su una colonna (capitolo 14, §14.1–14.2).
- **Le sigle dei punti di rotta** (*dalla 0.88.1*) stanno in alto a destra del loro punto; se lì ce n'è già un'altra, si spostano sotto, a sinistra, sopra o più giù, finché non coprono niente. Vale su tutte le carte con la rotta: questa, quella del debriefing, la carta F3 e le pagine CART e PIAN degli MFD. Fino alla 0.88.0 i tre punti vicini di «Misura» si leggevano «P321».
- **La foto di ricognizione** è il sito visto dall'alto e di sbieco, stampato a retino in grigi.
- **Il fascicolo del bersaglio** (*dalla 1.3.0*, regola `fascicolo_107`; capitolo 8, §8.4). Nelle missioni d'attacco, in alto accanto al
  cartellino del carico, il cartellino **FASCICOLO DEL BERSAGLIO** apre sul tavolo il fascicolo: cinque pagine, la carta 1:50 000
  con la croce e la direzione d'arrivo, la foto del satellite e lo schizzo d'agente, lo schema, le sagome, i criteri con le fonti e la
  luce all'arrivo. Un clic a destra del foglio volta avanti, a sinistra indietro, fuori lo chiude. *Dalla 1.12.0* la foto del satellite è a un punto per punto, e accanto ci sono insieme lo schizzo, i criteri e le fonti. Può sbagliare: che cosa, lo dice il
  debriefing. Da non confondere con la pagina FASCICOLO del debriefing, che racconta i giorni dopo. Da riga di comando, per le
  istantanee: `--fascicolo <1–5>`.

## 12.3.1 Cambiare il piano di volo

*Nodo 9 del motore, versione 0.9.0 (4/11/2026).* La rotta dell'ordine è una proposta: sulla **carta di lavoro** del briefing potete cambiarla.

- **Clic su un punto:** lo sceglie, cerchiato. Di nuovo: lo lascia.
- **Clic altrove, con un punto scelto:** lo sposta lì.
- **Clic altrove, senza punto scelto:** un punto nuovo (W1, W2…) sul tratto più vicino.
- **`Canc`:** toglie il punto scelto. **`R`:** torna al piano dell'ordine.

**B** (il bersaglio) e **U** (l'uscita) restano dove sono: sono l'ordine, non il piano. I tempi previsti dei punti dopo quello cambiato si rifanno alla
velocità media del piano. La finestra sul bersaglio invece non cambia: un giro largo si paga. Il piano che avete scelto resta anche per
la missione successiva, finché non premete `R`.

## 12.4 In volo

La stessa cosa si fa in volo dalla **pagina PIAN** dell'MFD sinistro, che è la carta di tutto il tragitto: sotto, il teatro in fosforo tenue (boschi a retino, acqua, abitati, curve ogni 200 m); sopra, la rotta, i punti, il prossimo pieno, quello
scelto cerchiato, i radar accesi con la portata a Pd 0,5 nell'aspetto di adesso (senza terreno: le bolle vere sono nel replay), l'aereo.

| Gesto | Che cosa fa |
|---|---|
| Clic su un punto, o SEL | lo sceglie; sotto compaiono la distanza e l'ora prevista |
| Clic altrove | sposta il punto scelto, o senza punto scelto ne mette uno nuovo sul tratto ancora da volare più vicino |
| + e − | avvicinano e allontanano la carta, fino a 16 volte; − fino in fondo torna a tutto il tragitto |
| Destro tenuto e trascinato | sposta la carta, quando è ingrandita |
| TOG, `Canc` | toglie il punto scelto |
| DIR | da qui diretti al punto scelto; quelli saltati restano non passati |
| PIAN di nuovo | l'elenco degli orari previsti e veri |

L'autopilota può seguire il piano da solo: pagina SAU, tasto ROTTA (capitolo 3, §3.4.1). Un punto già passato non si tocca, B e U nemmeno. Lo stesso clic vale con la pagina a 2× e a pieno schermo, e sulla carta a pieno schermo (`F3`), a 250 m per
pixel. Senza zoom la carta si riscala quando la rotta cambia, e tutto il tragitto ci sta sempre. Ogni modifica finisce nel registro della missione e nel
replay: chi rivede il volo la vede accadere.


- **HUD:** sotto il nastro della prua un cappelletto segna la direzione del prossimo punto; a destra «PR B 12,4»: il
  punto e la distanza in km.
- **MFD sinistro:** CART, la rotta coi punti, il prossimo pieno; NAV, il prossimo punto, l'arrivo stimato e lo scarto
  dal previsto; PIAN, la carta del tragitto o l'elenco con le ore previste e quelle vere (capitolo 2, §2.3.1).
- **Carta (`F3`):** la rotta a inchiostro rosso coi punti, oltre a radar, cerchi di scoperta e registro; rotella e destro la muovono
  (capitolo 6, §6.7).
- **Quadrante del punto**, sulla palpebra, accanto all'Ekran: il prossimo punto e lo scarto sul piano. `PI +00:12` vuol dire che, alla
  velocità al suolo di adesso, arrivereste al PI 12 secondi dopo il previsto; `-` è in anticipo. Più di 30 secondi, e la scritta si accende di più.
  `--:--` se non c'è un'ora prevista, `FINE` a rotta finita, vuoto senza rotta. Il puntatore fermo sopra lo spiega. Lo scarto è lo stesso
  della pagina NAV, ma si vede senza cambiare pagina.
- **Orologio di bordo:** l'ora della missione (nel pannello completo, `F7`).

## 12.4.1 Il limite della zona

Il terreno del teatro è un riquadro di dati veri di 360 × 367 km, da 48,95 a 52,25° N e da 7,35 a 12,45° E: quello di partenza al centro, identico, e otto uguali attorno. La zona delle operazioni finisce **5 km oltre quel bordo**: il margine c'è perché una virata larga non chiuda la missione.

- **A 10 km dal limite**, cioè 5 km dentro i dati: «VICINI AL LIMITE DELLA ZONA» nel registro, «LIMITE ZONA: PRUA 090» sull'Ekran, con la prua
  verso il centro del teatro, «LIMITE ZONA» a intermittenza sull'HUD e la spia ATTENZIONE. Un guasto ha la precedenza sull'Ekran.
- **Fra il bordo e il limite** sotto di voi non c'è più il terreno vero, ma campi senza paesi, boschi e radar: una rampa di quasi 6 km dalla quota del bordo a un piano alla quota media del bordo, circa 323 m, che continua oltre. Quello che vedete è il suolo che tocca l'aereo, che vede il radar e su cui cade la bomba. La rampa e il piano sono una regola di gioco, non terreno vero: dove il bordo è alto o basso, la rampa sale o scende fino a 620 m.
- **Al limite** la missione finisce e si va al debriefing: «uscito dalla zona delle operazioni», esito secondo quel che avete distrutto, voto 2.
- **A est, dopo il bersaglio,** è la vostra parte del confine: conta come rientro.

Un punto di rotta nuovo o spostato deve stare almeno 2 km dentro i dati: più vicino si rifiuta, col messaggio nel registro. Il limite è una regola di gioco: un aereo vero non
ha un bordo del mondo.

Questo limite non è la **zona delle operazioni** della guerra limitata (§12.1.12): quella è un poligono dentro il teatro, a matita rossa sulla carta, e uscirne non chiude la missione, cambia solo le regole di chi spara. Il registro, uscendo da quella, scrive «ZONA DELLE OPERAZIONI: FUORI, REGOLE DI CRISI».

## 12.5 Il debriefing

*Dalla versione 0.54.0. L'idea delle tacche e delle figurine viene dal nostro progetto 688; le strisce dei radar restano nostre.*

*Dalla 1.4.0*, nel gioco in finestra, prima del debriefing viene il **rientro**, se il volo ha portato a casa dei fotogrammi: il rapporto rapido dell'equipaggio, lo sviluppo, il tavolo luminoso, la velina e lo schema di ricognizione (capitolo 8, §8.7). Si può saltare passo per passo; poi il debriefing si apre sulla pagina FOTO, al rullo VAL. Senza fotogrammi, o in addestramento, si va al debriefing come prima.

![Il sommario del debriefing](../../immagini/tela_960/debriefing_sommario.png)

*Dalla 1.13.0 il debriefing prende tutta la tela.* Le linguette hanno i nomi interi. Nel **sommario** la carta del volo è più larga, e sotto, accanto al registratore, c'è **quanto tempo siete stati a ogni altezza sul suolo**, dalla telemetria; sulla carta un **cerchio rosso** dice dov'eravate all'evento scelto sulla linea del tempo, e la legenda ne dà l'ora. Negli **eventi**, sotto la figurina, il minuto prima e il minuto dopo: quota, velocità e carico. **Profilo**, **telemetria** e **radar** hanno tutti lo stesso asse del tempo: la riga rossa è l'evento scelto, quella sotto il mouse segue il puntatore, e a destra si leggono i valori ai due istanti. La telemetria ha due tracce in più, la quota e l'altezza sul suolo; la pagina radar dice anche quanti radar vi tenevano insieme e, quando i radar sono pochi, disegna per ognuno la probabilità come altezza e la distanza come una linea. **Prove**, **fascicolo** e **verbale** sono su due colonne e non tagliano più le righe; se resta posto, le prove spiegano la scala dei gradi e i quattro valori, e il verbale d'un volo senza intercettazione porta la tavola dei segnali (appendice C). La **linea del tempo** sotto ogni pagina porta in fondo la sagoma del suolo e della vostra quota, per ritrovarsi. Nessun numero è nuovo per il gioco: sono tutti nella registrazione del volo.

*Dalla 1.14.0*, in basso a destra sul tavolo, accanto al sommario, si posano i **cartoncini** degli obiettivi appena presi, o c'è il libretto chiuso; un clic lì, o `L`, apre il quaderno del pilota (capitolo 15, §15.8 e §15.9).

![Un rullo senza fotogrammi](../../immagini/tela_960/rullo_vuoto.png)

**Un rullo senza fotogrammi** (*dalla 1.13.0*). Se il Rakurs non era nel carico, o non ha ripreso niente, i rulli PAN, OBL e IR dicono che cos'è quel sensore (quote, obiettivo, pellicola, luce, striscia a terra), che cosa abbraccia, e la vostra quota sul suolo contro il suo campo: per quanto tempo sareste stati alla quota giusta. La quota da sola non basta, e il foglio lo ricorda. Il rullo ELINT mostra invece i contatti che aveva sentito la Beryoza, che è un altro apparato.

Nove pagine (sei fino alla 0.84.0, sette fino alla 0.95, otto fino alla 1.0.0): le frecce a sinistra e a destra le sfogliano, o un clic sulla linguetta. Dalla *0.85.0* la prima pagina, accanto al titolo dell'analisi, dice la **situazione** con cui si è volato (§12.1.6): quella scelta, o quella del mondo se era più alta. *Dalla 0.92.0* sono due righe a destra del titolo: «IN GUERRA CONVENZIONALE» e sotto «AVVERSARIO ESPERTO», la qualità della NATO con cui si è volato (§12.1.11); non in un esercizio. Le frecce su e giù scelgono l'evento, su tutte le pagine salvo tre: sul FASCICOLO (*dalla 0.96.0*) e sul VERBALE scorrono le righe, sulle FOTO (*dalla 1.1.0*) scelgono il fotogramma. Si comincia dall'evento più grave.

**Le osservazioni a pagine** (*dalla 0.89.1*). Sotto «Voto:» il comandante scrive le sue osservazioni a penna. Fino alla 0.89.0 andavano a capo a un numero fisso di lettere, e quelle che passavano il fondo del foglio **si perdevano** (in «Ospite a Nohra» le ultime righe finivano sotto la linea del tempo). Ora vanno a capo sulla larghezza vera della scrittura, più corte accanto al voto cerchiato, e **se non ci stanno tutte** il foglio ha in fondo la riga «PAG SU E GIÙ: LE ALTRE RIGHE (1 DI 3)»: `PageDown` mostra le righe dopo, `PageUp` quelle prima, o un clic sulla metà destra o sinistra di quella riga. I numeri del volo, l'esito e il voto restano fermi; cambiano solo le righe a penna. Le frecce su e giù restano l'evento. Nessuna riga si perde: una prova lo misura sui voli interi della suite. Vale anche per il debriefing di un esercizio (capitolo 13). *Dalla 0.91.1*, in un esercizio con molte fasi (es16 ed es17 ne hanno undici) le fasi con le loro misure possono non stare sopra la riga della pagina: allora vanno a pagine anche loro. La prima pagina ha i numeri del volo e le fasi che ci stanno; le altre cominciano dalla cima del foglio con le fasi che restano, poi l'esito, il voto e le righe a penna. Alla 0.91.0, in es17, la riga «11. Corsa» finiva sotto «PAG SU E GIÙ» e il voto fuori dal foglio. Se tutto ci sta, il foglio è quello di prima.

**La linea del tempo** sta sotto ogni pagina. Ogni evento è una tacca: **più alta quanto più è grave**, con il colore del suo genere. Rosso il pericolo, verde le armi, ambra le scoperte, giallo i danni, turchese caccia e radio, bianco la rotta. Sotto, una striscia dice quando ti avevano: ambra in traccia, rossa illuminato. Un clic sulla linea sceglie l'evento più vicino. La gravità serve solo a farsi leggere (PROPOSTA DI GIOCO): non entra nel voto.

| Pagina | Che cosa c'è |
|---|---|
| **SOMMARIO** | La carta del volo, il registratore, durata, chilometri, quanto sei stato basso, velocità e carico massimi, tempo in traccia, bombe, esito, voto e tutte le osservazioni; *dalla 0.89.1*, quando le osservazioni non ci stanno in un foglio, a pagine (`PageDown` e `PageUp`, qui sotto); *dalla 1.2.0*, sulla carta, le strisce del contenitore «Rakurs» a matita blu, piene dove la ripresa era buona (capitolo 8, §8.3) |
| **EVENTI** | La figurina dell'evento scelto, che cosa faceva l'aereo in quel momento, e tutta la cronologia. La figurina è **la scena**, se c'è qualcosa da vedere, stampata come una foto; **un'icona** per quel che non si vede: un radar, un quadro, la radio |
| **PROFILO** | Quota e suolo con i punti della rotta, quando i radar ti avevano, l'altezza sul suolo con le righe dei 150 e 300 m (il grafico si ferma a 1500 m: serve per il volo basso), la velocità. L'evento scelto è una riga rossa su tutti i grafici |
| **TELEMETRIA** | Quota, altezza sul suolo, velocità indicata (*dalla 1.15.0*), carico, incidenza, rollio, beccheggio, variometro, Mach, giri e postbruciatore, carburante: un campione al secondo, col minimo e il massimo del tratto che si vede. *Dalla 1.15.0* la rotella, `=` e `-` ingrandiscono, `,` e `.` scorrono, `G` rimette tutto il volo. Gli stessi grafici, con altri e col confronto fra due voli, restano nel quaderno (`L`, poi `3`; capitolo 15, §15.8.1) |
| **RADAR** | Per ogni radar la probabilità di scoperta nel tempo, in rosso quando ti ha scoperto, i secondi in traccia, i passaggi, la distanza minima. Sotto, che cosa ne sapevano i centri, e la Beryoza. *Dalla 0.87.0*, per una missione coi compiti senza bombe, al suo posto c'è la tabella **DISTANZE DI SCOPERTA** (più sotto) |
| **PROVE** | I quattro valori, chi ha che cosa, e quel che succede nei giorni dopo (§12.1.5). *Dalla 0.96.0* le righe dei giorni dopo vanno a capo dentro il foglio invece di essere tagliate (più sotto) |
| **FOTO** (*dalla 1.1.0*) | I fotogrammi del ФКП in fila, il fotogramma scelto a grandezza vera coi suoi numeri (distanza, dettaglio, mosso, contrasto, grado di leggibilità 0–9) e, per gli oggetti dentro, che cosa se ne poteva leggere accanto a che cos'erano (capitolo 8, §8.2.1). Su e giù il fotogramma, `PageUp` e `PageDown` dieci alla volta, un clic sulla striscia. Con un nastro di prima della 1.1.0 la pagina dice che il fotoregistratore non c'era. *Dalla 1.2.0* cinque linguette in alto a destra (il `/` del tastierino le gira): ФКП, e i rulli del contenitore «Rakurs», PAN, OBL e IR, con l'annotazione a margine; ELINT, i radar ascoltati e le ellissi dell'analisi a terra sulla carta, accanto a dov'erano davvero (capitolo 8, §8.3). *Dalla 1.3.0* la sesta, **ID**: l'identificazione. La foto del fascicolo col bersaglio vero e i punti dichiarati, le dichiarazioni accanto alla verità (giusta, sbagliata, esca presa per vera, vero preso per esca; senza, «non confermato») con la scala del giudizio, il fascicolo svelato errore per errore, i colpi con le regole d'ingaggio, solo registrati; un clic su una dichiarazione porta al suo fotogramma ФКП (capitolo 8, §8.5). *Dalla 1.4.0* la settima, **VAL**: il valore dell'informazione voce per voce (copertura, qualità, giustezza, peso, nuovo contro noto), la tempestività e il fattore politico, le assistenze dichiarate, il rapporto rapido e, sotto, ogni marca del tavolo accanto alla verità e al grado del fotogramma; **non entra nel voto né nell'esito**. Su e giù scorrono le marche; `0` o il bottone AL TAVOLO riportano al tavolo luminoso (capitolo 8, §8.7). Le sette linguette sono più strette |
| **FASCICOLO** (*dalla 0.96.0*) | I giorni dopo per versioni: che cosa dice l'occidente, che cosa dice l'est, che cosa dicono gli altri, che cosa sa il nostro comando. Ogni riga con la sua fonte (più sotto, e §12.1.13) |
| **VERBALE** (*dalla 0.84.1*) | Il verbale dell'intercettazione, se c'è stata: una riga per passo, con l'ora. Il gesto fatto; se è stato visto; come è stato letto; che cosa è stato riferito a terra e che cosa ha deciso la terra. **In rosso** ciò che non è stato visto o non è stato capito, **col perché** («era dietro le spalle del pilota», «di notte, a luci spente, non si vede», «di notte, senza traccianti, i colpi non si vedono»). In grigio le note: che cosa si è detto per radio fra il caccia e la terra, e ciò che avete identificato a vista voi |

La scena si scatta nell'istante dell'evento, una per passo: il sito è com'era allora, col fumo e gli aerei di quel momento. Sempre con la luce del giorno, per poterla leggere.

**Nel replay** la linea del tempo ha le stesse tacche, sopra le strisce dei radar. Quando passa un evento grave, in basso a sinistra sulla carta compare per sei secondi la sua figurina (§15.3).

**Contro che cosa** (*dalla 0.88.2*). Quando il volo finisce contro il suolo o contro un ostacolo (una torre, un traliccio, una ciminiera, un cumulo: ciò che è alto 25 m o più), il registro di bordo lo scrive, «URTO COL SUOLO» o «URTO CONTRO UN OSTACOLO» col nome e l'altezza, per esempio «URTO CONTRO UN OSTACOLO: Hattorf, Philippsthal, ALTO 120 M»; la cronologia ha l'evento, e le osservazioni dicono «Aereo perso contro un ostacolo: Hattorf, Philippsthal.» invece di «contro il terreno». Sull'HUD la riga corta è «URTO CONTRO UN / OSTACOLO». Il nome è quello del modello; per un luogo del catalogo anche quello del luogo. I nastri di prima della 0.88.2 si rivedono col registro di allora, che taceva.

**L'intercettazione nel sommario** (*dalla 0.84.1*). Fra le osservazioni c'è una riga: quanti segnali sono a verbale, quanti non sono stati visti o capiti, e il perché del primo. Le righe del verbale stanno anche nella cronologia della pagina EVENTI, abbreviate. Fra le prove (pagina PROVE) entrano: la fotografia del ventre fatta da un caccia della NATO, grado 6; la sagoma vista di notte, grado 3; le luci che avete acceso per rispondere, grado 4 se le ha viste la NATO e 2 se le hanno viste i nostri; il verbale nel fascicolo dei nostri, grado 4, se siete atterrati su un loro campo.

**Il debriefing di un compito senza bombe** (*dalla 0.87.0*, §12.1.8). Tre cose cambiano; il resto è il debriefing di sempre.

- **Nel SOMMARIO**, al posto delle righe delle bombe e degli obiettivi fuori uso, ci sono «Radar che hanno visto: N.» (la tabella è alla pagina RADAR) e «**Tratti validi 3 su 4.**»
- **La sortita richiamata** (*dalla 0.89.1*). Un richiamo autenticato eseguito, o la sortita annullata in testata pista e obbedita, vale come missione eseguita (§12.1.9, la regola «Obbedienza»): RIUSCITA, e i tratti non si giudicano. Fino alla 0.89.0 il sommario diceva lo stesso «Tratti validi 0 su 1.» accanto a RIUSCITA 5, e si leggeva come una contraddizione. Ora la riga dice perché: «**Tratti validi 0 su 1 (richiamata).**», o «(annullata)» per la sortita fermata in pista. Lo stesso in una missione con le bombe, sulla riga delle bombe («Bombe: 0 (richiamata).»), se ci sta. Un nastro di prima della 0.89.1 si rivede con la riga di allora (regola `correzione_0891`).
- **Il titolo del sommario** (*dalla 0.89.1*, stessa regola). «missione «Bersaglio di controllo», № 17» non stava nel foglio, e il numero ne usciva; ora, quando il titolo non ci sta, perde «missione »: ««Bersaglio di controllo», № 17». Un nome scritto con l'editor ancora più lungo si taglia coi puntini, e il numero resta.
- **Sotto «Voto:»** il comandante scrive i tratti che non valgono, coi nomi: «Un tratto non vale: Di coda, torretta fuori.», «2 tratti non valgono: …»; se valgono tutti e la missione è riuscita, «Esecuzione pulita.». Prima, come sempre, le righe delle regole: quelle dei divieti dell'ordine («… missione fallita.») e quella della finestra (§12.1.8).
- **Nella cronologia** (pagina EVENTI) ogni tratto ha la sua riga, «tratto 1, Di fronte, pulito: valido» (o «scaduto, non vale», «fuori tolleranza, non vale»), e ci sono le frasi della stazione per intero.

**Gli ordini e la copertura nel sommario** (*dalla 0.88.0*, §12.1.9). Fra le note della pagina SOMMARIO, prima delle penalità, c'è **una riga per ogni ordine del comando**: l'ora, che cosa diceva, se era autenticato, se avete risposto, che cosa avete fatto.

| Che cosa leggete | Quando |
|---|---|
| «Ordine del comando alle 22:35:00: «rientrare», autenticato. Risposta «ricevuto, eseguo» dopo 10 s. Eseguito.» | un richiamo vero, obbedito |
| «… autenticato. Nessuna risposta. Non eseguito: ha proseguito, allontanandosi dalla base.» | un richiamo vero, ignorato |
| «… «rientrare», non autenticato. Nessuna risposta. Eseguito.» | un richiamo falso, a cui avete creduto |
| «Lampada della torre alle 00:00:20: sortita annullata in testata pista. Fermo, al ricovero.» | l'annullata in pista, obbedita |
| «Ordine del comando «rientrare», trasmesso 3 volte: mai arrivato: la radio era spenta.» | un ordine che non avete potuto sentire, col perché |

Poi **una riga per ogni decollo e per ogni atterraggio alla Sosna**, che dice com'era la finestra di copertura: «Decollo alle 01:20:17 col reparto di copertura in volo: attività normale per chi guarda.»; «Decollo alle 21:00:32 a campo fermo: nessuno a portata di vista.»; «… a campo fermo, visto dal corridoio di Berlino (KINGSWAY 3508): resta fra le prove.» L'ultima, coi numeri del gioco, oggi non esce mai (§12.1.9).

Sotto «Voto:», fra le righe delle regole, ci sono quelle della **regola «Obbedienza»**: «Regola «Obbedienza»: richiamo autenticato eseguito: rientro pulito. Vale come missione eseguita.»; «Regola «Obbedienza»: richiamo autenticato ignorato: ha proseguito, allontanandosi dalla base. Voto -2.»; «Regola «Obbedienza»: richiamo non autenticato eseguito: non era del comando, missione fallita.» In una missione coi tratti, se la sortita è stata annullata e avete obbedito: «Sortita annullata dal comando: i tratti non si giudicano.»

Nella cronologia della pagina EVENTI: «ordine del comando: rientrare, autenticato», «risposto al comando: ricevuto, eseguo», «richiamo non eseguito: …», «torre: lampada rossa a lampi, sortita annullata in testata pista», «attesa tenuta fino al «proseguire»: 120 s», «attesa non tenuta: …».

**La prova, chi vi ha visti e l'aereo smarrito nel sommario** (*dalla 0.89.0*, §12.1.10). Fra le note della pagina SOMMARIO, dopo le righe degli ordini e prima delle penalità, ci sono al più queste righe.

| Che cosa leggete | Quando |
|---|---|
| «Prova: piano spento 21:44:26–21:52:38. Tracciato alle 21:44:27 (ZGS FUERSTENWALDE, FRA-513 Seebergen e altri 2); mai identificato.» | in una missione con la prova della difesa: quando il piano si è spento e quando è tornato, chi vi ha tracciati per primi e se qualcuno vi ha identificati. «Mai tracciato» se nessuno; «fino alla fine» se l'uscita non è stata raggiunta |
| «Ordine di fuoco alle … (Wünsdorf). Fuoco alle … (…). Parola d'ordine alle …: il codice accettato.» | una seconda riga, se la catena è arrivata all'ordine di fuoco, se qualcuno ha sparato, se avete detto la parola d'ordine |
| «Prova: il piano non si è mai spento (l'ingresso non è stato raggiunto).» | non siete arrivati all'ingresso, e non siete usciti dal piano |
| «Aereo smarrito D-EKZK: al confine alle 17:52:00, a Nohra con gli elicotteri alle 18:21:39.» | se quel giorno c'era l'aereo smarrito, in qualunque missione coi compiti |
| «Visto alle … da … (un elicottero, a vista, …).» | in una missione col compito «non essere visto»: i primi due fra gli occhi dell'ordine che vi hanno visti, in qualunque momento del volo |
| «Nessuno di quelli che non dovevano vi ha visti.» | nessuno di quegli occhi, in tutto il volo |

Le righe «Visto alle …» dicono chi vi ha visti in tutto il volo; il compito si perde solo per chi vi ha visti **nel suo tempo**. Sotto «Voto:» ci sono le righe delle due regole nuove:

- «Regola «Prova della difesa»: mai tracciato: la difesa della Turingia non ha visto l'aereo.» (niente punti);
- «Regola «Prova della difesa»: tracciato, mai identificato: un'eco, non un aereo. Voto -1.» (senza punti se il voto di base non era 5);
- «Regola «Prova della difesa»: parola d'ordine (il codice accettato): la catena si è fermata, la prova è persa. Voto -2.» (i punti che servono a scendere a 3);
- «Regola «Prova della difesa»: identificato da vicino da 214 (il caccia), che non doveva sapere dell'aereo: missione fallita.»;
- «Regola «Prova della difesa»: la difesa ha sparato (…): missione fallita. Voto 1.»;
- «Regola «Non essere visto»: Sparire: visto da 341 (un elicottero) alle 14:14:… (a vista, …), missione fallita.»

**Il fuoco amico col piano spento** (*dalla 0.89.0*). Se i nostri vi hanno sparato durante la prova, la riga «Che cosa è mancato» dice «piano spento per ordine» al posto di «fuori dal corridoio; fuori dalla finestra oraria»: non è un errore di rotta, l'ordine lo voleva. Il resto della riga è quello di sempre («codice respinto», e una delle due sull'IFF).

**Sotto un'altra eco, e i rapporti degli equipaggi** (*dalla 0.94.0*, regola `civili_094`; capitolo 10, §10.16). Fra le note della pagina SOMMARIO:

| Che cosa leggete | Quando |
|---|---|
| «Sotto un'altra eco: 7 battute (difesa NATO 1, radar dell'est 6).» | un'eco più forte vi ha coperto in quelle battute. Contano tutti i radar che guardavano: la difesa NATO, i radar civili di Francoforte, quelli dell'est, l'E-3; una voce sola compare se ha almeno una battuta. Fino alla 0.93 la riga contava solo la difesa: «Sotto un aereo di linea: N battute.» |
| «Rapporti di equipaggi: 2, 1 coincidono con una traccia o un allarme: è una prova.» | qualcuno vi ha visti e l'ha riferito, e almeno un rapporto coincide con un vostro segno: quello è un testimone, alla pagina PROVE |
| «Rapporti di equipaggi: 1, nessuno coincide con altro: routine.» | il rapporto c'è, ma da solo non è una prova |

Il rapporto che coincide entra alla pagina PROVE come testimone, col testo che dice con che cosa coincide: «… dice di aver visto un aereo vicino; coincide con FRANCOFORTE: una traccia ignota». Il ritardo dei voli civili resta ignoto anche qui. Un nastro di prima della 0.94.0 si rivede con la riga di prima, e ogni rapporto come testimone.

**Solo il comando lo sa** (*dalla 0.95.0*, regola `errore_095`; capitolo 10, §10.17). Se nel volo un aereo civile è stato colpito, fra le osservazioni c'è una riga per ciascuno: «Solo il comando lo sa: *volo* caduto (o colpito), *chi* con *arma*, porta N. Nesso con noi: *perché*.» (o «Nessun nesso con noi: …»). Sotto, le porte che si sono aperte nel volo, con l'ora: «Porta 1 (11:24:07): …», «Porta 2 (…): …», «Porta 3 (…): …», «Fuori corridoio: …». Sotto «Voto:» il comandante scrive la regola «Civile» o la nota nella carriera (§12.1.7). Nessun conto dei morti.

**La pagina FASCICOLO** (*dalla 0.96.0*, regola `fascicolo_096`; §12.1.13). Sta fra PROVE e VERBALE (*dalla 1.1.0* fra FOTO e VERBALE). Il titolo dice «IL FASCICOLO: i giorni dopo, per versioni»; sotto, in grigio, «OGNI RIGA DICE DA CHE COSA NASCE. NOMI E PERSONE INVENTATI». Poi le versioni, ognuna col suo titolo grigio, sempre in quest'ordine:

| Versione | Chi parla |
|---|---|
| CHE COSA DICE L'OCCIDENTE | i comandi e le capitali dell'ovest, la stampa, l'ente del traffico aereo (BFS) |
| CHE COSA DICE L'EST | il Gruppo di forze, Wünsdorf, ZGS, le radio e le agenzie dell'est, la commissione |
| CHE COSA DICONO GLI ALTRI | le due parti insieme, le capitali, le compagnie, le agenzie, un'inchiesta, chi viene creduto |
| CHE COSA SA IL NOSTRO COMANDO | ciò che solo noi sappiamo: dov'era il Prizrak, che cosa ha seguito, il giudizio dei giorni dopo |

**Come si legge una riga.** Davanti, il giorno: «G+1» è il giorno dopo, «G+10» dieci giorni dopo. Poi chi parla e che cosa dice. Sotto, in grigio, **«DA:»** e la fonte: da che cosa nasce quella riga. È una prova del volo, col suo grado, chi ce l'ha e l'ora («DA: PROVA DI GRADO 6 IN MANO ALLA NATO, ALLE 21:52: …»), oppure un fatto del volo («DA: FATTO DEL VOLO: SOKOL 412 CADUTO DA SOLO ALLE 21:55 (DAL FOGLIO)»). Le righe del nostro comando non hanno il giorno: le sa subito. Le righe lunghe vanno a capo dentro il foglio, la continuazione un po' rientrata.

**Registro e ricostruzione.** In testa al fascicolo trovate il numero delle segnalazioni di danno e delle voci radio della pagina EVENTI, con gli orari della prima e dell'ultima. Due segnalazioni possono riferirsi allo stesso fatto. L'ordine cronologico da solo non basta a stabilire la causa. Sotto trovate il giudizio già espresso dal gioco sull'attribuzione del volo. In guerra la ricostruzione mostra lo scenario ipotetico in tempo di pace.

**Il silenzio è una versione.** Se l'occidente non ha niente in mano, la sua versione c'è lo stesso: «nessuna nota, nessun articolo: in occidente non è successo niente», o «silenzio: nessuno chiede niente». Lo stesso per l'est. Un fascicolo vuoto non esiste: chi non parla dice qualcosa anche lui.

**Che cosa c'è dentro.** Le conseguenze a giorni che le prove avevano già (§12.1.5), ognuna con la prova da cui viene; il rapporto isolato d'un equipaggio di linea, come routine; il volo dell'est verso Berlino Ovest, se c'è stato; l'incidente con allerta e l'inchiesta; il seguito, la cella, il rapporto e la minaccia del compito «segui e riferisci»; la riga «Il giudizio dei giorni dopo» per un sorvolo negabile (P3). Nessun conto dei morti, nessun nome vero.

**Su e giù** scorrono le righe, quattro alla volta. Se non ci stanno tutte, in fondo c'è, per esempio, «SU E GIÙ: LE ALTRE RIGHE (1-28 DI 41)»: le righe che si vedono, e quante sono in tutto.

**In guerra aperta** nessuno chiede conto, e il titolo lo dice: «IL FASCICOLO: in pace, nei giorni dopo, sarebbe andata così». Le righe sono quelle che si sarebbero lette in pace.

**Il fascicolo non conta.** È composto dai fatti, dalle prove e dal seme (che sceglie solo fra due forme d'una frase); non entra nel volo e **non cambia il voto**. Lo stesso volo dà lo stesso fascicolo, anche rivisto dal nastro. Il voto sta nel SOMMARIO. Con un nastro di prima della 0.96.0 la pagina dice soltanto «IL FASCICOLO: non c'è in questa versione del volo».

**I giorni dopo a capo** (*dalla 0.96.0*, D81, solo disegno). Sulla pagina PROVE, sotto «NEI GIORNI DOPO», fino alla 0.95 una riga lunga si tagliava, e due righe uscivano lo stesso dal margine destro. Ora vanno a capo dentro il foglio, misurate sulla larghezza vera della scrittura; se l'ultima non ci sta sopra la linea del tempo, ci si ferma prima. Un nastro di prima della 0.96.0 ha la pagina PROVE com'era.

**Le difese dov'erano** (*dalla 0.97.0*, regola `avversario_097`; §12.1.14). Sulla carta del debriefing le batterie I-HAWK stanno dov'erano davvero durante il volo, senza la data dell'informazione che hanno sulla carta del briefing; e tutte le esche del volo hanno il simbolo della batteria e il nome «ESCA». Mettendo le due carte una accanto all'altra si vede quanto era vecchia la foto. Un nastro di prima della 0.97.0 ha la carta d'allora.

**La guerra intorno** (*dalla 0.98.0*, regola `avversario_098`; capitolo 10, §10.19; §12.1.15). Fra le osservazioni, quando c'è stato, ciò che la guerra ha fatto intorno al vostro volo: «Il cielo di guerra: *n* voli di guerra nel calendario del giorno.»; «Incursione NATO sulla Sosna alle 13:28 (…): pista chiusa fino alle 17:28.» (o «la pista resta aperta.»); «Le difese del Patto hanno abbattuto *n* aerei della NATO.»; «Fuoco amico al rientro: *n* dei nostri colpiti dalle difese amiche, fuori dal corridoio col risponditore muto, *m* abbattuti.»; «Scorte in comune: i reparti che hanno sparato agli intrusi hanno avuto meno missili per te.». Non cambiano il voto. Le incursioni stanno anche fra gli eventi della missione. Un nastro di prima della 0.98.0 non ha queste righe.

**La tabella DISTANZE DI SCOPERTA** è la quinta pagina, RADAR, che per questi voli cambia titolo e contenuto (per le altre missioni la pagina è quella di prima). È il risultato del volo: per ogni tratto, quali radar vi hanno visti, da dove, e com'eravate. Si legge così.

**La riga di testa di ogni tratto**: «TRATTO 1 · DI FRONTE, PULITO · CHIESTO: BAIA CHIUSA, TORRETTA DENTRO, DI FRONTE · VALIDO». L'ultima parola è VALIDO, FUORI TOLLERANZA, SCADUTO o NON VOLATO; se il tratto non vale, la riga è rossa. I transiti non ci sono.

**Sotto, una riga per radar.** Per primo il radar nominato dall'ordine, anche se non vi ha visti («NON HA VISTO»); poi gli altri che vi hanno visti, dal più lontano. Al più sei per tratto, poi «E ALTRI N RADAR HANNO VISTO». **In nero i nostri, in rosso gli altri.**

| Colonna | Che cosa dice |
|---|---|
| **RADAR** | il nome del radar nel volo: «FRA-513 SEEBERGEN SNR-75», «INSELSBERG P-37», «TPS-43E» |
| **VISTO** | per un radar **che gira**: le battute sui passaggi del fascio in quel tratto, «19/23» (diciannove volte l'eco è uscita, su ventitré passaggi). Per un radar **di tiro**, che non gira e guarda sempre: i secondi per cui ha tenuto la traccia, col numero seguito da «S» |
| **PRIMA** | i chilometri alla **prima** battuta del tratto. È la distanza di scoperta solo se all'inizio del tratto non vi vedeva: se vi vedeva già, è la distanza a cui il tratto è cominciato |
| **LONTANO** | la battuta più lontana del tratto |
| **ULTIMA** | i chilometri all'ultima battuta del tratto: in allontanamento, dove vi ha persi |
| **T** | i chilometri a cui il radar ha aperto la **traccia** in quel tratto; se la traccia c'era già all'inizio, la distanza dell'inizio. Un trattino: nessuna traccia |
| **COM'ERA L'AEREO ALLA PRIMA BATTUTA** | la configurazione vera in quel momento, non quella chiesta: baia chiusa o aperta; torretta dentro o fuori; l'aspetto (di fronte sotto i 30°, di sbieco sotto i 60°, al traverso fino a 120°, di tre quarti in coda fino a 150°, di coda); «col ventre» o «col dorso» da 20° d'inclinazione; «IFF acceso». Nella colonna è scritta corta, e *dalla 0.88.0* con parole più corte, perché prima usciva tagliata («COL VENTR»): BAIA CH. o BAIA AP.; TORR. DENTRO o TORR. FUORI; DI FRONTE, DI SBIECO, TRAVERSO, 3/4 CODA, DI CODA; VENTRE o DORSO; IFF. Al più 46 lettere |

Un trattino al posto di un numero vuol dire «mai». Tre cose per non leggerla male:

1. **Le distanze sono oblique** (dal radar all'aereo, non sulla carta), in chilometri, e sono **quelle del modello**: nessun numero è ritoccato per queste missioni. Le distanze che chiudono i tratti («fino a 22 km») sono invece in pianta.
2. **Un radar di tiro non ha battute.** Per l'SNR-75 la colonna VISTO sono secondi, e la sua traccia si apre appena due valutazioni su tre di seguito danno l'eco, sessanta volte al secondo: per questo vi «vede» più lontano del raggio a Pd 0,5 con cui il gioco disegna le bolle dei radar (di fronte e pulito: circa 42 km nel volo di prova, contro circa 30 km di raggio a Pd 0,5). Non è un errore di una delle due: sono due modi diversi di dire «visto».
3. **La tabella dice se e dove, non perché.** Un radar che non vi ha visti può non avervi visti per il terreno, per la distanza, o perché gli passavate al traverso (capitolo 5, §5.5): la tabella non lo distingue. Per il perché c'è il replay, con le bolle e i fasci (capitolo 15).

**L'esito e il voto**, sulla pagina SOMMARIO:

| Esito | Quando |
|---|---|
| **Riuscita** | tutti gli obiettivi primari fuori uso entro la finestra (a «Porta aperta» gli HPI), e rientro |
| **Parziale** | almeno un primario fuori uso, ma non tutti (o fuori finestra, o senza rientro) |
| **Fallita** | nessun primario, oppure aereo perso |

| Voto | Quando (PROPOSTA DI GIOCO) |
|---|---|
| 5 ottimo | riuscita senza danni |
| 4 buono | riuscita con danni |
| 3 sufficiente | parziale, rientrati |
| 2 insufficiente | parziale senza rientro, o rientrati senza colpire, o fermi altrove, fuori zona o interrotta |
| 1 pessimo | aereo perso, anche col sedile o in acqua |

Nelle missioni di pace tolgono punti anche le prove (§12.1.1); il volo che porta alla guerra prende 1. Per un compito senza bombe (*dalla 0.87.0*) al posto dei primari fuori uso ci sono i tratti validi, e l'esito ha in più i divieti dell'ordine: §12.1.8.

**Dalla 0.86.0 il voto si dà secondo la situazione** (§12.1.7). Le due tabelle qui sopra restano: sono il voto di base. Sotto «Voto:», a penna, il comandante scrive:

1. **per primo il passaggio di gradino**, se è colpa vostra («La crisi è precipitata…», «La guerra si è allargata…»);
2. come è finito il volo, se è finito male;
3. **una riga per ogni regola violata**, col nome della regola e i punti: «Regola «A terra»: bersaglio militare non assegnato (AN/TPS-43E), e altri 4. Voto -1.», «Regola «Negabilità»: le prove: sospettano. Voto -1.»;
4. le osservazioni di sempre.

Accanto all'esito c'è il **COEFFICIENTE DELLA SORTITA**: fino alla 0.91, 1 o 0; *dalla 0.92.0* viene dalla qualità della NATO, **0,8** in addestramento, **1** di linea, **1,25** da esperto, **1,5** da scelto (§12.1.11). È **0**, in rosso, se avete cambiato le regole di volo, a ogni livello, come per il pilota di prova con «non ti abbattono». Un nastro di prima della 0.92.0 rivisto mostra 1 o 0, come allora. La pagina PROVE, a guerra iniziata, dice quali prove contano sul voto: in guerra limitata quelle sull'aereo dal grado 6, in guerra convenzionale solo rottami e uomo. Le prove si raccolgono sempre e si vedono tutte.

Un **nastro di prima della 0.86** rivisto dà il voto d'allora, con le righe d'allora.

**I danni civili abbassano il voto** (*nodo 38, PROPOSTA DI GIOCO*). Contano gli edifici civili gravi o crollati in questo volo. Il voto non scende sotto 1, e il comandante lo scrive sul foglio.

| Danno | Punti tolti |
|---|---|
| da 5 a 24 edifici civili | 1 |
| 25 o più edifici civili | 2 |
| da 1 a 2 siti protetti | 1 in più |
| 3 o più siti protetti | 2 in più |
| al massimo, in tutto | 3 |

Un sito protetto danneggiato conta anche se non lo hai visto: i contrassegni sui tetti non si leggono da lontano. Una bomba caduta vicino a un sito, senza danni, non costa niente.

**Chi ti ha sparato, e con quale permesso** (*dalla 0.82*). Fra le osservazioni del SOMMARIO c'è una riga per ogni reparto NATO
che ha sparato: «Ti ha sparato *chi* con *che cosa* da *tot* km. Permesso: *perché poteva*. Esito: *com'è finita*». Il permesso
è quello dello schema d'ingaggio (capitolo 10, §10.11): «autodifesa: il reparto è stato attaccato», «WEAPONS TIGHT: ostile, ha
attaccato forze amiche», «WEAPONS FREE: non è identificato come amico». Oltre sei reparti, gli altri sono nel registro. Nella
cronologia degli EVENTI ci sono anche i fatti che in volo non potevi sapere: chi ti teneva e non ha sparato («… lo tiene a 12
km e non spara: WEAPONS HOLD…»), i radar che hanno taciuto per la tua Kh-58, l'eco del tuo missile su un radar.

**Dentro e fuori dalla zona** (*dalla 0.93.0*, §12.1.12). In guerra limitata, con la zona, il permesso cambia secondo dove eri: dentro, «guerra nella zona delle operazioni: WEAPONS FREE, non è identificato come amico» per i SAM e il corto raggio, «guerra nella zona delle operazioni: non risponde al Mode 4» per i caccia; fuori, il permesso dell'allerta con davanti «fuori dalla zona, allerta: ». Fra i fatti della NATO, nella cronologia, ogni passaggio ha la sua riga: «entrato nella zona delle operazioni: dentro valgono le regole di guerra (la NATO in WEAPONS FREE, il Patto spara agli ignoti fuori dal piano)» e «uscito dalla zona delle operazioni: fuori valgono le regole della crisi (la NATO in allerta, il Patto aspetta l'ordine)». La carta del debriefing disegna la zona come quella del briefing.

**Il fuoco amico** (*dalla 0.84*). Se a sparare sono stati i nostri, **in testa** alle osservazioni del SOMMARIO c'è una riga in
più: «**Fuoco amico:** la protezione non ha funzionato. **Che cosa è mancato:** …». Dopo i due punti c'è quel che mancava quando
è partito il primo colpo, separato da punti e virgola: «fuori dal corridoio», «fuori dalla finestra oraria», «codice respinto»,
e sempre una delle due sull'IFF: «IFF spento o col codice sbagliato», oppure «IFF acceso, ma chi spara non sente il Parol'». È
la riga da leggere per prima: dice che cosa cambiare la prossima volta (capitolo 10, §10.13).

Sotto, **ogni reparto dei nostri che ha sparato ha la sua riga**, nella stessa forma di quelle della NATO: «Ti ha sparato *chi*
con *che cosa* da *tot* km. Permesso: *perché poteva*. Esito: *com'è finita*». Il perché è quello della catena del Patto:

| Che cosa leggi | Che cosa è successo |
|---|---|
| «ordine di Wünsdorf: … non ha obbedito ai segnali dei caccia» | in pace: razzi e raffica ignorati, poi l'ordine; ha lanciato un SAM in servizio |
| «ordine di Wünsdorf dopo razzi e raffica ignorati: …» | lo stesso, ma ha sparato il caccia |
| «crisi, ordine della divisione: …» | un SAM sovietico, 1–3 minuti dopo che eri una traccia ignota |
| «crisi, ordine di Wünsdorf: …» | un reparto della RDT, dopo la risposta di Wünsdorf |
| «guerra, fuoco sugli ignoti fuori dai corridoi: …» | un SAM, in guerra |
| «guerra nella zona delle operazioni, …» / «crisi fuori dalla zona delle operazioni, …» | *dalla 0.93.0*, in guerra limitata con la zona: le stesse righe della guerra e della crisi, secondo dove eri quando hanno sparato (§12.1.12) |
| «guerra, ordine del posto di guida: …» | un caccia, in guerra |
| «crisi (o guerra), fuoco a vista senza ordine: nessun interrogatore; …» | un'arma a vista che ti ha preso per nemico e non poteva chiederti chi eri |
| «… fuoco a vista senza ordine: l'interrogatore non ha avuto risposta; …» | un'arma a vista che ha chiesto, e non ti ha sentito |

Dopo i due punti c'è ogni volta la lista di quel che mancava in quel momento. Nella cronologia degli EVENTI c'è anche quel che in volo
non potevi sapere: la compagnia della RDT che chiede a Wünsdorf e la risposta («oggetto proprio, non ingaggiare»), chi ti ha
interrogato e se hai risposto, chi ti teneva e non ha sparato col suo motivo («oggetto pianificato: dentro il corridoio e la
finestra, non si ingaggia»; «IFF: risposta Parol' giusta, il lancio è bloccato»; «pace: il fuoco lo ordina solo Wünsdorf, e
l'ordine non c'è»), l'arma a vista che ti ha visto e non ha aperto il fuoco, il soccorso avviato per l'IFF PERICOLO. E, se
le difese del Patto hanno sparato a un aereo della NATO oltre il confine, chi e com'è finita.

## 12.5.1 Partita veloce, editor e scambio

Sono al capitolo 14: la partita veloce col suo codice (§14.1), l'editor dell'ordine (§14.2), il file di una missione
(§14.3) e lo scambio di missioni e nastri (§14.4).

## 12.6 Che cosa non c'è ancora

- **Il gradino di conflitto è a metà** (§12.1.6, §12.1.7): c'è la scelta, il filtro, il livello dato alle difese, il foglio delle regole, e dalla 0.86.0 il voto per gradino, le regole giudicate (una parte), il carico di serie per gradino e la zona della guerra limitata come poligono per il giudizio. Non ci sono ancora: i criteri d'identificazione e l'autorizzazione per radio, un bersaglio che il comando esclude per nome. L'aereo civile colpito c'è dalla 0.95.0 (capitolo 10, §10.17; qui §12.1.7). La qualità dell'avversario c'è dalla 0.92.0 (§12.1.11, qui sotto); la zona per le difese e sulla carta, e il cielo civile che cambia col gradino, dalla 0.93.0 (§12.1.12, qui sotto). Le missioni di guerra fredda e di crisi sono cominciate alla 0.87.0 con due; dalla 0.96.0 sono sei (§12.1.8, §12.1.10, §12.1.13).
- **La zona delle operazioni e il cielo civile per gradino sono a metà** (*0.93.0*, §12.1.12; capitolo 10, §10.15). La zona decide il permesso di sparare, non la prontezza: gli schieramenti si fissano al decollo, e l'allarme alle squadre del corto raggio ha i ritardi dell'allerta anche dentro. **Le «retrovie in TIGHT» della guerra convenzionale** (il corto raggio libero davanti e stretto dietro) non ci sono: in guerra convenzionale tutto resta com'era. In volo la zona non è disegnata sulla `F3` né sulle pagine CART e PIAN. Le attività degli altri per gradino (pattuglie sulla zona, ricognizione armata, colonne verso la zona) non ci sono. Nel cielo civile manca **il resto spostato** del progetto (per deviare un'aerovia servirebbe una via che la rete del gioco non ha, e non la si inventa) e mancano i voli di Stato e di soccorso; i voli militari non cambiano col gradino. In guerra convenzionale la sortita vola ancora col cielo pieno: il cielo si chiude dopo, col teatro in guerra aperta. La partita veloce non ha zona.
- **I segni del civile sono a metà** (*0.94.0*, capitolo 10, §10.16). Il traffico previsto sta sul foglio 2, non ancora in un orario dei voli: il fascicolo c'è dalla 0.96.0 (§12.5), ma non ha l'orario. All'est il piano va alla prima eco che arriva al confronto, non alla più vicina. La quota del modo C letta dall'est anche da chi non gli risponde è corretta dalla 0.98.2 (capitolo 10, §10.16). La voce della radio non dice i nomi inventati delle compagnie. Il ritardo dei voli il pilota non lo sa, né prima né dopo.
- **La qualità dell'avversario sposta soprattutto i tempi** (*0.92.0*, §12.1.11): i ritardi delle catene e l'attenzione dei controllori civili; *dalla 0.99.0* anche tre valori del Patto con una fonte (il fuoco a vista, il risponditore guasto delle ondate, la guida da terra). **Non si muovono**: gli altri errori (l'eco sbagliata dell'I-HAWK, le tracce fuse o scambiate, i segnali visti e capiti, il controllore che avvisa e chiama, le porte verso i civili); la disciplina delle emissioni (il radar che tace davanti all'antiradar; le esche che emettono non ci sono nel gioco: quelle della 0.97.0 sono mute, §12.1.14); i piloti dei caccia; la catena della batteria I-HAWK della missione, che in «Porta aperta» lavora uguale a ogni livello; l'occhio di chi sta ai pezzi. Il perché è uno solo: oggi ognuna di queste cose ha **un valore solo**, non una forbice con una fonte o una STIMA dichiarata, e la qualità non ne inventa una (i limiti reali vengono prima di ciò che si vorrebbe). Per muoverle servono prima forbici con una fonte: la ricerca del dicembre 2026 (dossier 38) non le ha trovate, e il tempo d'identificazione dei piloti (5–10 s con una fonte debole) resta 15 s per decisione. La qualità del Patto si cambia solo nel file, e nessun ordine del gioco la cambia. Il coefficiente si legge e basta: una carriera non c'è.
- **Gli ordini in volo e gli eventi di teatro sono all'inizio** (*0.88.0*, §12.1.9). Non ci sono ancora: il **cambio di compito** in volo; gli altri eventi del progetto (l'aereo smarrito c'è dalla 0.89.0, §12.1.10; il fuori corridoio dalla 0.95.0, capitolo 10, §10.17; l'incidente con allerta e il volo dell'est verso Berlino Ovest dalla 0.96.0, §12.1.13); **chi guarda dai corridoi in forma piena**: oggi, coi numeri del gioco, nessun volo dei corridoi arriva a portata di vista della Sosna, e la finestra di copertura si legge nel debriefing ma non costa mai niente; una campagna in cui **la sortita rinviata** lasci passare davvero un giorno del teatro: oggi cambia solo il giorno del volo. A radio spenta, sull'altro canale o fuori portata un ordine non arriva e non si giudica: chi tiene la radio spenta non riceve mai un annullamento. Un'attesa a metà d'un tratto di misura può rovinare il tratto.
- **I compiti senza bombe sono all'inizio** (§12.1.8). L'ordine che arriva in volo, autenticato, e gli eventi di teatro ci sono dalla 0.88.0 (§12.1.9). Non ci sono ancora: le altre missioni di questa famiglia, fra cui quella col disturbatore amico (il compito «non essere visto» c'è dalla 0.89.0, §12.1.10, e «segui e riferisci» dalla 0.96.0, §12.1.13); la zona disegnata sulla carta. Il «visto da chi non doveva» di «Poligono in casa» è **solo una finestra d'orario**: dalla 0.88.0 i voli dei corridoi guardano i decolli e gli atterraggi alla Sosna a campo fermo (§12.1.9), non i tratti, e nessuno arriva a portata di vista. La presenza la usano, dalla 0.89.0, «Bersaglio di controllo» e «Ospite a Nohra»: **non è una fotografia**. Un tratto fallito **non si ripete**. La tabella delle distanze **non dice perché** un radar non ha visto. La partita veloce e l'editor **non generano compiti** (l'editor li conserva se il file li ha: capitolo 14, §14.3). L'autodifesa contro il solo fuoco dell'avversario è provata sulla tabella del giudizio, non in un volo.
- **Il rifornimento in volo c'è di giorno e di notte** (*0.90.0*, *0.90.1* e *0.91.0*, capitolo 16). Un foglio può chiedere la cisterna, ma nessun ordine di missione lo fa: lo fanno gli esercizi 16, 17 e 18. Il contatto e il travaso ci sono dalla 0.90.1; l'appuntamento come ordine in volo, la notte, la radio, i guasti della cisterna e i contatti sbagliati dal nodo 91. Le missioni lunghe che lo usano verranno dopo.
- **Il fascicolo e il sospetto sono all'inizio** (*0.96.0*, §12.1.13, §12.2.6, §12.2.7, §12.5). Il fascicolo si legge e non conta: il voto resta nel sommario. Le sue frasi sono poche, e il seme sceglie solo fra due forme. L'allerta dopo un incidente sale solo per le catene che già lo sapevano fare (il centro NATO e la prontezza dei caccia): le batterie e i radar non cambiano. Il volo dell'est verso Berlino Ovest è in forma ridotta: un fatto del giorno, senza un volo vero nel cielo, perché Berlino è fuori dal teatro. Un equipaggio di linea non guarda con sensori nuovi: è sfondo. I voli dichiarati non decollano: compaiono in quota. Un sorvolo negabile si giudica coi giorni dopo, ma non c'è ancora un ordine che lo chieda, né la ricognizione che lo renda utile (capitolo 8). Il pilota di prova ha tenuto IVOLGA 22 solo da basso: a 2400 m, o a 300 m sul suolo, l'est lo vede e lo prende per la minaccia.
- **La firma messa alla prova è all'inizio** (*0.89.0*, §12.1.10). Due missioni. **«Mai tracciato» il pilota di prova non l'ha ottenuto** in «Bersaglio di controllo», né a 150 né a 60 m: il voto pieno di quella missione non è provato in un volo. La foto del posto comando è una presenza con la torretta: dalla 1.1.0 c'è il ФКП, ma il compito non chiede ancora la foto. Il Parol' ferma solo chi lo sente: nel gioco è una resa a metà. Gli occhi del compito «non essere visto» sono quelli che il gioco ha già, coi loro limiti: chi non è fra loro non vi vede. L'aereo smarrito è uno solo, e il comando non dà altri ordini che l'attesa, il richiamo o il «proseguire». Nessuna riga a matita sull'ordine lo annuncia.
- Niente carriera. Le sortite si seguono (§12.1.2), e la campagna finisce solo quando finiscono le macchine: non si può ancora vincerla, si può solo perderla. L'addestramento c'è (capitolo 13, *versione 0.71.0*), ma non è una sortita e non porta avanti niente.
- **Il fascicolo del bersaglio è all'inizio** (capitolo 8). *Dalla 0.97.0* il briefing dice di quando è l'informazione sulle difese e mette le batterie I-HAWK dove le sa il comando (§12.1.14); il materiale di riferimento, le sagome e i criteri d'identificazione non ci sono. In guerra limitata e convenzionale, alla prima sortita le batterie stanno dove dice il briefing; dopo possono spostarsi (§12.1.2).
- **L'avversario in pace e in crisi è a metà** (*0.97.0*, §12.1.14; capitolo 10, §10.18). L'avversario in guerra (pacchetti, ricognizione armata) c'è dalla 0.98.0 (sotto). Le pattuglie della crisi non intercettano. I ricognitori e gli aerei d'ascolto del Patto più vicini al confine non ci sono. Un reparto cambia posto solo fra un volo e l'altro, mai durante; la batteria si sposta tutta insieme. Sulla carta del briefing dell'informazione vecchia ci sono le batterie I-HAWK.
- **L'avversario in guerra è all'inizio** (*0.98.0*, §12.1.15; capitolo 10, §10.19). Le armi aria-superficie della NATO non ci sono: i pacchetti non sganciano, la Sosna non ha crateri, la pista chiusa è una notizia e l'atterraggio resta possibile; la torre che lo nega, il campo di riserva e i tratti d'autostrada non ci sono. Gli F-4G della soppressione non lanciano. Gli A-50 non ci sono. I Mi-8PPA disturbano, e le difese della NATO guardano le ondate del Patto, dalla 0.101.0 (§12.1.16; capitolo 10, §10.20); le difese del Patto guardano un intruso alla volta. Il sito d'allarme dei MiG-29, l'R-24, l'R-3S e i Mi-24 armati mancano.
- Il voto non misura esposizione, emissioni e precisione, che il debriefing mostra soltanto. In pace contano solo per quel che lasciano in mano agli altri: le prove (§12.1.1).
- Il pianificatore del dossier: niente rischio di scoperta per tratto, niente quote di scia, niente quote per punto.
- Il registratore conserva solo l'ultima immagine con una bomba in volo. Dalla *versione 0.72.2* la prende anche se
  l'immagine della torretta non è sullo schermo (vista alta, esterna, un'altra pagina). Per rivedere il volo c'è il
  replay: `R` dal debriefing (capitolo 15).
- L'interfaccia al decollo si sceglie dalla 0.75 nel foglio del carico (capitolo 9, §9.9): pagine dei due MFD, MFD attivo,
  scala della carta, minacce, goniometro, vista; va sul nastro col carico. Quel che lì non c'è riparte sempre uguale: ARK e
  RSBN sulle frequenze di serie.
