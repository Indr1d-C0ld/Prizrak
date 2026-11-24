# Capitolo 12 — Missioni

*Stato: nel gioco sei missioni con briefing, rotta, obiettivi, esito e debriefing (dal nodo 6 del motore, 3/11/2026), la
tensione fra le sortite (nodi 54–55), la situazione a quattro gradini (nodo 85, §12.1.6), il voto e le regole per gradino (nodo 86, §12.1.7), la partita veloce e l'editor (nodo 64); concept il resto: pianificatore e carriera (visione §10).
Riferimenti: dossier 08 §4.9 (le missioni di prova), visione §10.2–10.3, tavole 7 e 11; il file della missione è
`data/missioni/porta_aperta.toml`.*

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
4. **Debriefing**, sul tavolo: com'è andata e il voto, su sette pagine (§12.5). `Invio` prepara la missione da capo.

In missione `R` non riparte: un aereo perso è una missione fallita, e lo dice il debriefing.

## 12.1.1 Gli ordini

*Nodo 26 del motore, versione 0.26.0.* All'avvio una scheda elenca gli ordini: clic o tasto del numero per scegliere, **Invio** per il briefing. Dalla *0.85.0* in testa al foglio c'è la riga **SITUAZIONE**, che dice in che mondo si vola e filtra gli ordini (§12.1.6). Finita una missione, si torna qui. In cima tre bottoni: **PARTITA VELOCE** (capitolo 14, §14.1), **ADDESTRAMENTO** (capitolo 13, *versione 0.71.0*) ed **EDITOR DELL'ORDINE** (capitolo 14, §14.2). Tutte sono **proposte di gioco**: rotte, tempi e obiettivi non sono storici, i siti sì per quanto li conosciamo.

| № | Missione | Ora del 17 ottobre | Obiettivo | Teatro |
|---|---|---|---|---|
| 9 | Porta aperta | 11:20, di giorno | i due HPI di Reiterswiesen | solo la difesa della missione |
| 10 | Cintura nord | 21:30, Luna piena | i due HPI della batteria belga di Flechtdorf; largo a nord, oltre il radar della Wasserkuppe | tutto acceso |
| 11 | Occhio spento | 23:10, Luna piena | il TPS-43E della Wasserkuppe, con Wildflecken a 13 km | tutto acceso |
| 12 | Colonna di Hersfeld | 20:20, **in piena eclissi** | 2 mezzi del 3° squadrone dell'11° ACR, che intanto si muove | tutto acceso |
| 13 | Waldheide | 03:40, Luna piena | un ricovero del sito dei Pershing II, in fondo al teatro | tutto acceso |
| 14 | Lauda | 02:15, Luna piena | le tre antenne del centro di controllo | tutto acceso |

Col teatro acceso ci sono anche il centro di controllo e le batterie vicine (capitolo 6, §6.3).

**In pace e in guerra** (*nodo 55, versione 0.55.0; rivisto alla 0.85.0*). Fino alla 0.84.3 tutti gli ordini, tranne «Porta aperta», si volavano «in pace», come azioni da negare. Erano però tutti attacchi con le bombe, e bombardare un sito della NATO in pace contraddice la regola di questo gioco: l'escalation è il fallimento. Dalla 0.85.0 ogni ordine dice a quali **situazioni** è offerto (§12.1.6): Cintura nord, Occhio spento, Colonna di Hersfeld e Lauda in guerra limitata e in guerra convenzionale; Waldheide e «Porta aperta» solo in guerra convenzionale. «Porta aperta» resta lo scenario «se salta tutto»: dopo averla volata il teatro resta in guerra aperta. La tabella qui sotto vale ancora: «in pace» è la guerra fredda, «in guerra aperta» la guerra convenzionale; che cosa c'è in mezzo lo dice il §12.1.6.

| | In pace | In guerra aperta |
|---|---|---|
| **HAWK della NATO** | La catena lavora: ti segue e ti aggancia, ma **nessuno lancia** per una traccia. Dopo la prima bomba a ovest del confine, o su un pezzo NATO, passati 20 s, l'allarme fa il giro e si tira. Una bomba nella RDT non libera le armi; entro 10 km dal confine accende l'allerta (dalla 0.73.1) | Si tira |
| **SAM dell'est** | Solo se il caccia ha già sparato | Non aspettano |
| **Cielo** | Traffico civile e militare a ogni sortita; città, piste e siti accesi; i fari dicono la verità | Chiuso quando il teatro è in guerra aperta, dopo la sortita che l'ha scatenata: con lui spariscono quadri, controllori, caccia d'allarme, SAM dell'est e autenticazione; restano la difesa a terra e gli E-3 di guerra (capitolo 6, §6.4.1); oscuramento; strade vuote; i fari dell'altra parte tacciono o mentono |
| **Voto** | Le prove lo abbassano: sospetto −1, attribuito −2, crisi −3 | Le prove si vedono e non contano (dalla 0.86.0 contano rottami e uomo: §12.1.7) |

**La base: l'Oggetto «Sosna».** Il Prizrak ha casa sua: una pista di 2,6 km dentro il poligono sovietico di Ohrdruf, in Turingia, a 8 km dalla città e 48 dal confine: 3,5 minuti dal confine, 5 dalla Wasserkuppe, 6 da Fulda. Sulla carta è un campo di riserva della 16ª armata aerea con un «deposito speciale»; chi fa la guardia crede di custodire testate. Il poligono è vero, tutto il resto è invenzione di progetto. Dal nodo 59 le missioni di pace partono da qui (§3.10), e dal nodo 60 ci si torna ad atterrare (§3.13).

**I nostri e l'autenticazione** (*nodo 57, versione 0.57.0*). La difesa dell'est sa che c'è una sortita speciale, non che cosa fa. Sulle carte, a tratteggio blu, i **corridoi** di questa sortita e le **vie sicure**.

| Dove sei | Che cosa succede |
|---|---|
| Nel corridoio, entro mezz'ora dalla fine prevista del piano | Nessuno chiede niente |
| Su una **via sicura** (S-1 OVEST, S-2 SUD, S-3 NORD), sotto i 2000 m | Nessuno chiede niente, **a qualunque ora**: è quel che serve a radio muta |
| Dalla 0.84: nella **zona della base**, entro 12 km dalla Sosna e 3000 m sopra il campo, dentro la finestra | Nessuno chiede niente: è il decollo e l'atterraggio |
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

Il voto pieno è venuto solo da Occhio spento, una volta. Il pilota non corregge, non cambia rotta e non si difende: un voto basso suo non dice che la missione è impossibile, e uno alto non dice che è facile a mano.

## 12.1.2 Le sortite si seguono

*Nodo 27, versione 0.27.0.* Partendo dalla scheda degli ordini, le sortite si seguono: quel che rompi resta rotto. Il teatro si ricorda di tutto in `replay/teatro.txt`, anche se chiudi il gioco. La scheda mostra le ore di guerra, le sortite e i pezzi fuori uso. **`R`, due volte, sulla scheda:** guerra nuova, teatro intatto. Lo stato di un'altra versione del gioco non si carica.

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
- **Nel briefing:** sotto la foto, una striscia del comando con al massimo tre notizie, in ordine: rivestimento rappezzato, centro muto, radar nemici persi, batterie in moto, ponti interrotti, città al buio, colonne senza carburante.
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

**I radar li vedono** (*nodo 49, versione 0.49.0*). Ogni radar della difesa NATO ha ora il cielo intero davanti, e due radar civili (Neunkirchen e Deister) guardano per Francoforte.

- **Chi ha il transponder risponde.** Tutti i civili rispondono: col codice e la quota, si vedono anche oltre la portata del primario e anche di traverso. Tu non hai transponder: di te esce solo l'eco, se esce.
- **Il quadro di un centro.** I radar danno le tracce, il centro le fonde e le confronta coi piani di volo. Francoforte mette il nome appena il transponder risponde; il centro militare, MCC Lauda, ci mette da 1 a 3 minuti. Chi non risponde resta **ignoto**. Sono stime del dossier 23.
- **Nasconderti fra gli altri.** Dentro la cella di un radar, fascio e distanza, due aerei fanno un'eco sola, quella del più forte. Se stai entro poche centinaia di metri da un aereo di linea, la tua eco non esce, tranne circa una battuta su tredici. Lontano, a 100 km, la cella è larga quasi 2 km. Col radar a onda continua della batteria (CWAR) serve anche la stessa velocità verso il radar, e un 3D come il TPS-43E separa in quota. Nessuno l'ha mai fatto davvero in guerra fredda: sei tu a volerlo, e tenere la posizione è difficile.
- **Quando esci di lì, compare un'eco nuova.**

Le batterie reagiscono solo a chi non risponde all'IFF e non è stato annunciato. Non sparano agli aerei di linea. Nel debriefing vedi per quanto sei stato una traccia ignota per il centro, e quante battute ti ha coperto il traffico; nel replay, i voli e il quadro del centro (§15).

**Chi guarda il quadro** (*nodo 50, versione 0.50.0*). Davanti a ogni quadro c'è una persona, e un'eco ignota per lei è normale.

- **Il controllore civile** non guarda un'eco che dura meno di tre giri d'antenna. Poi ci può fare caso, con più facilità se il settore è scarico. Se sei un jet che taglia le rotte in uso, se ne accorge quasi sempre entro due minuti. Può avvisare un volo che ti viene incontro e farlo virare, ma spesso non lo fa. A volte chiama i militari: di notte e nei festivi molto meno, e la chiamata arriva minuti dopo. A quel punto la difesa si mette all'erta, senza sapere dove sei.
- **Il centro militare** guarda ogni traccia che resta ignota, dopo aver controllato IFF e piani, e la passa al settore. Dal nodo 53 il settore alza i caccia (più sotto, «Se nessuno sa dire chi sei»); dal nodo 72 l'E-3 gli dà anche la sua traccia (capitolo 6, §6.4.1).
- **Echi falsi.** Ogni radar ogni tanto vede qualcosa che non c'è, che dura qualche minuto e fa traccia. Una batteria può perdere tempo a valutarlo e tenerci sopra l'illuminatore mentre tu passi. Non si aggancia e non lancia: dietro non c'è niente.
- **Tracce confuse.** A meno di 1,5 km da un aereo di linea la tua traccia può finire sotto la sua etichetta e sparire dal quadro; quando vi separate è una traccia nuova, da guardare da capo.
- **Transponder guasti.** Circa un volo su duecento non risponde, e l'ha detto. Lo si riconosce solo perché sta dove dice il suo piano; se gli voli vicino, puoi prendere il suo nome.

**L'altra parte** (*nodo 50*). Anche la RDT e i sovietici hanno i loro radar e i loro centri: COTTBUS, civile, e ZGS FUERSTENWALDE, militare, con P-37, P-18 e P-19. Quasi tutte le posizioni sono una stima. I radar metrici come il P-18 ti vedono molto meglio di quelli NATO: il tuo rivestimento lì non serve. All'est gli aerei occidentali non rispondono all'interrogatore: si riconoscono solo per posizione, se hanno un piano che passa di là. Dall'altra parte del confine nessuno si preoccupa di chi non risponde: sei un problema solo dalla parte loro.

**ZGS di solito ti vede già dal primo minuto.** Dal nodo 57 sa che c'è una sortita speciale: nel corridoio o su una via sicura non chiede niente; fuori ti chiede il codice, e se non rispondi o sbagli sei un ignoto come gli altri, e alzano i caccia (§12.1.1, «I nostri e l'autenticazione»). In guerra aperta questa pazienza non c'è: se per loro resti una traccia ignota, si alzano lo stesso; il Parol' acceso col codice giusto ti fa riconoscere (più sotto).

Nel debriefing vedi quando un centro ha avuto la tua eco, chi ci ha fatto caso e quanti echi notati erano falsi. In volo non senti niente di tutto questo.

**Da piazzola a piazzola** (*nodo 51, versione 0.51.0*). Ogni volo parte dalla sua piazzola, rulla, aspetta il suo turno e decolla. All'arrivo gira in pila se serve, atterra su un finale a 3 gradi, rulla e si ferma; resta lì spento fino al volo dopo. A Francoforte circa un volo su tre passa dalla pila, e la pista ha il suo ritmo. Dalla 0.52 ci sono un piazzale e un raccordo di cemento: dalla piazzola al raccordo, lungo il raccordo fino alla testata, e al ritorno fuori dalla pista oltre la sua metà. La pianta è stimata: dietro gli edifici, a lato della pista, nel senso del traffico. **I piazzali veri non si sono trovati**. A Francoforte, Norimberga, Lipsia, Erfurt e Kassel posizione e asse vengono dal catalogo dei luoghi, così i voli atterrano sulla pista che si vede.

**Quando qualcosa va storto.** Ogni tanto un volo non parte, parte tardi per un guasto, torna indietro, spegne un motore, va all'alternato per un malato, riattacca. Con la nebbia gli arrivi girano fino a mezz'ora, poi vanno a Colonia, Stoccarda o Norimberga, e di lì l'aereo riparte: tutto il resto della sua giornata cambia. Chi ha un'emergenza mette 7700 sul transponder. Sono i tassi del dossier, in gran parte moderni o americani e quindi solo ordini di grandezza: pochi voli al giorno. **IMPREVISTI DEI VOLI** nelle opzioni, scheda MONDO, li moltiplica.

**Separati.** In crociera due voli non si avvicinano a meno di 5 miglia e 1000 piedi. In salita e in discesa ci pensa il controllore, e uno vira. Il ritardo arriva al volo dopo della stessa coda, se lo scalo non basta.

**Non sei al sicuro da loro.**

- **Urto.** Nessun dado: se le due sagome si toccano è finita, per te e per loro, e **non si può più negare niente**. Nel 1986 nessuno ha il TCAS.
- **Quasi incontro.** Sotto i 300 m te lo segna il debriefing. Chi vola può vederti: di giorno quasi sempre, di notte a luci spente poco. Se ti vede lo dice al controllore, che può passarlo ai militari.
- **Scia.** Dietro un aereo di linea, fino a poco meno di 3 minuti, restano due vortici che scendono lentamente fino a qualche centinaio di metri sotto la sua rotta. Dentro si balla e l'aereo rolla: il tuo è piccolo, e sotto un 747 è peggio. Sopra la sua rotta non succede niente: è il posto migliore se vuoi stargli vicino.

**In cuffia** (*nodo 52, versione 0.52.0*). Il cielo parla, e la radio R-862 lo ascolta: `F8`, pannello in basso, oppure pagina **NAV**, **RAD**, ultimo campo di **CAM**.

- **La scheda.** Venti canali preimpostati: Rhein, Frankfurt Control, Radar, Departure, Tower, Ground, l'ATIS, Berlin Center, Schoenefeld, Norimberga, Langen, la torre di Nohra e la guida dei caccia delle due parti. **SOCCORSO** è il 121,5, che non è nella scheda: dalla 0.84.3 la leva ha tre posizioni, spento, ascolto insieme al canale scelto, ascolto e trasmissione (§12.1.1). **VOLUME** a zero spegne la radio.
- **La striscia.** Quel che si sente si scrive mentre lo dicono, in alto, in tutte le viste: in ambra chi parla da terra, in verde i piloti, in rosso il soccorso. In cuffia ci sono fruscio e scatto, e le voci del punto qui sotto; con le voci spente, un borbottio.
- **Le voci** (*nodo 63, versione 0.67.0*). In onda si parla la lingua del posto: russo i nostri, tedesco i civili dell'est, inglese all'ovest. La striscia resta in italiano e dice lo stesso. Le voci sono sintetiche (Piper, voci libere), messe in fila parola per parola: un nominativo e un numero si sentono cifra per cifra, come in radio. Una frase che il frasario non conosce resta un borbottio. Dove si sente male le parole si perdono. Si spengono in OPZIONI, GENERALE, VOCI DELLA RADIO. Il russo è nostro e alla buona: è da far rileggere a chi lo parla.
- **Dipende da dove sei.** La radio vede in linea retta, e la Terra è curva. Basso senti **i piloti in alto e non i loro controllori**: mezza conversazione, ma dal read-back capisci l'ordine. Alzandoti senti anche la terra. Dietro un crinale la voce è sporca e perde parole, oltre si chiude.
- **È tutto vero.** Nessuna frase è messa lì. Se senti «CLIPPER 630, SCENDA LIVELLO 90» quell'aereo sta scendendo a livello 90, e puoi andarlo a vedere. La pista, il vento e il QNH sono quelli del tempo che c'è; l'ATIS è un bollettino meteo gratis. Il QNH è una stima: il modello del tempo non ha la pressione.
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

A ogni gradino l'escalation resta il fallimento: cambia che cosa vuol dire. **La guerra limitata è inventata**: davanti a Fulda nel 1986 non c'è stata, e nessuna fonte la descrive (volume 3, capitolo 6).

**La riga SITUAZIONE.** Sta in testa alla scheda degli ordini, battuta a macchina. Si cambia con le **frecce a sinistra e a destra**, o con un clic a sinistra o a destra della riga. A destra dice quanti ordini ci sono a quella situazione.

- **Il filtro.** Gli ordini offerti restano neri; gli altri sbiadiscono, e in rosso dicono perché non ci sono: «NON IN PACE: SI COLPISCE SOLO A GUERRA INIZIATA», «NON OFFERTA: SOLO IN GUERRA CONVENZIONALE», e per Waldheide «IN GUERRA LIMITATA NON SI TOCCA: COLPIRLO VUOL DIRE ALLARGARLA» (un sito di missili a medio raggio è il bersaglio che una guerra limitata lascia stare). Su un ordine non offerto `Invio` non fa niente.
- **In guerra fredda e in crisi oggi non c'è nessun ordine.** Le sei missioni del gioco sono attacchi, e in pace non si colpisce. Gli stessi luoghi torneranno come ricognizioni quando il gioco avrà i compiti senza bombe: fino ad allora i due gradini bassi si guardano e non si volano. Per questo la scheda si apre sulla situazione dell'ordine scelto, la guerra convenzionale di «Porta aperta».
- **Sotto lo stato del mondo non si scende.** Le sortite si seguono (§12.1.2), e il mondo si ricorda: con la tensione da «allerta» in su la situazione più bassa è la crisi; col teatro in guerra aperta è una sola, la guerra convenzionale, e la riga lo mostra soltanto («È LO STATO DEL MONDO»). Non c'è ancora una campagna: quando ci sarà, lì la situazione non si sceglierà affatto.

**Che cosa cambia in volo, per ora.** In questa versione il gradino dice alle difese delle due parti a che livello stare, e niente altro: le difese fanno ciò che facevano già (capitolo 10; la tabella del §12.1.1).

| | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| **Difese NATO e del Patto** | livello «pace»: nessuno tira per una traccia | livello «allerta»: armi strette, il corto raggio in posizione | livello «allerta», dappertutto | livello «guerra»: si tira |
| **Tensione con cui si parte** | quella del teatro | almeno 1 | almeno 2 (STIMA: i caccia hanno l'ordine in metà tempo) | non conta |
| **Dopo la sortita** | il teatro resta in pace, se le prove non lo portano oltre | idem | il teatro **non** passa da solo alla guerra aperta | il teatro è in guerra aperta |
| **Le prove e il voto** | pesano: −1, −2, −3 | pesano, e la tensione che lasciano vale una volta e mezza | pesano solo quelle sull'aereo: 0, −1, −2 | pesano solo rottami e uomo: 0, 0, −1 |

Una cosa della guerra limitata è provvisoria, e va saputa. **La zona delle operazioni** (dentro si combatte, fuori valgono le regole della crisi) per le difese non c'è ancora: vale dappertutto il livello di *fuori* dalla zona, e sulla carta non è disegnata. Dalla 0.86.0 la zona c'è **per il giudizio**: il foglio 2 dell'ordine la dice, e un colpo fuori è il fatto che allarga la guerra (§12.1.7).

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
- **«L'altro aveva già sparato»**: qualcuno, della NATO o dei nostri, aveva aperto il fuoco su di voi prima della vostra prima arma in aria. Un caccia che vi affianca e non spara non vi dà il diritto di tirare.
- **Il cannone a guerra iniziata** conta come arma in aria solo se i colpi arrivano su un aereo; una raffica su una colonna assegnata è un attacco a terra come un altro.
- **Il bersaglio assegnato** è quello dell'ordine tutto intero: il sito (primari, secondari e il resto della batteria), la colonna, il luogo. «Non assegnato» è un altro sito, un'altra colonna, un'altra base. Il punto tolto è uno, quanti che siano; il debriefing dice il primo e quanti altri.
- **In guerra convenzionale distruggere di più non vale di più.** È voluto: il Prizrak è un mezzo raro per colpi precisi, non un cacciabombardiere.
- **A guerra iniziata i resti delle armi non sono prove.** I frammenti di una bomba dicono che si è combattuto, non che cos'è l'aereo. In pace sì, e pesano.

**Il passaggio di gradino per colpa vostra** è il fallimento, a ogni gradino, e il debriefing lo dice **per primo**:

- in guerra fredda e in crisi è la tensione che con questo volo arriva alla soglia di guerra (§12.1.1, «Il fallimento»): «La crisi è precipitata per questo volo: è guerra.» In crisi la tensione che il volo lascia **pesa una volta e mezza**: gli altri sono svegli;
- in guerra limitata è il fatto che la allarga: un colpo fuori dalla zona, un sito protetto colpito. «La guerra si è allargata per questo volo: un colpo fuori dalla zona.» Dopo, il teatro è in guerra aperta, e sulla scheda resta solo la guerra convenzionale;
- in guerra convenzionale non c'è un gradino più su.

Il voto è 1 in tutti i casi.

**La zona delle operazioni** della guerra limitata è il **settore di Fulda**: dal confine interno fino a un centinaio di chilometri a ovest e a una cinquantina a est, dal Sauerland a nord al Tauber a sud. Dentro stanno Kassel, Fulda, Würzburg e i quattro bersagli di guerra limitata; **fuori** Francoforte, il Reno e Heilbronn coi Pershing. È inventata come la guerra limitata, è la stessa per le quattro missioni, e il foglio 2 dell'ordine la dice alla voce «Oltre il confine». **Sulla carta non è ancora disegnata**, e le difese non la conoscono: per ora serve solo a giudicare dove sono cadute le vostre armi. Una missione dell'editor o della partita veloce non ha zona, e lì il «fuori zona» non si giudica.

**Il carico di serie** viene dal gradino (capitolo 9, §9.9): in guerra fredda e in crisi **le baie sono vuote e il cannone è scarico**; in guerra limitata e convenzionale è quello dell'ordine. Una bomba sovietica intatta in un campo è una prova: in pace il modo più sicuro di non lasciarla è non portarla. La schermata del carico vi lascia cambiare, e vi avvisa in rosso se il carico è contro le regole della notte; non ve lo impedisce. Ne risponde il voto, se l'arma si usa.

**Il coefficiente della sortita** sta nel debriefing, accanto all'esito. Pesa il voto nella carriera: **1** con le regole di volo di serie, **0** se le avete cambiate (danni spenti, firma ridotta e così via: capitolo 14). Non dipende dal gradino: ogni gradino si giudica con le sue regole, e la guerra non vale più della pace. Dipenderà anche dalla qualità dell'avversario, quando ci sarà. **Oggi una carriera non c'è**: il coefficiente si legge e basta.

## 12.2 «Porta aperta»

*Lo scenario «se salta tutto»: prima ora della guerra convenzionale, 17 ottobre 1986, ore 11:20.* La batteria I-HAWK di Reiterswiesen copre il
varco della prima ondata del reggimento. Dovete distruggerne i due **HPI**, gli illuminatori: senza di loro i suoi
missili non si guidano. Avete **due KAB-500L** e il laser della torretta. La posizione della batteria è «vecchia di 6
ore»; nel gioco, per ora, è quella vera.

**Le batterie vicine.** Nel 1986 Reiterswiesen non era sola: Schweinfurt è a 15 km, Wildflecken a 30, Kitzingen a 48. Il motore le sa far combattere, ognuna per sé, ma in questa missione **sono spente**, come il TPS-43E di Mehlingen e la batteria belga di Flechtdorf: accese, abbattono il pilota di prova poco dopo il primo sgancio, a qualunque quota provata. Si accendono nel file della missione con `altri_siti = true`, per chi vuole provarci (capitolo 6, §6.3).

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

## 12.3 Il briefing

- **L'ordine** dice situazione, compito, armi, rotta, emissioni e meteo, con il timbro «SEGRETISSIMO» (nelle
  lettere ispirate al cirillico) e la firma del comandante.
- **La zona sul foglio 2** (*dalla 0.86.0*, §12.1.7). Nelle quattro missioni di guerra limitata la voce «Oltre il confine» dice la zona delle operazioni: «dentro la zona: il settore di Fulda, dal Sauerland al Tauber». Sulla carta di lavoro non è ancora disegnata.
- **Situazione e regole** (*dalla 0.85.0*, §12.1.6). Il titolo e il punto 1 li scrive la situazione scelta: «ordine speciale» in guerra fredda e in crisi, «ordine di combattimento» a guerra iniziata. L'ultimo punto, **«Regole: vedi il foglio 2»**, rimanda al retro: **un clic sull'ordine volta il foglio**, e dietro c'è l'allegato con le regole di quella notte, otto voci; un altro clic torna all'ordine. In alto a sinistra il foglio dice quale dei due state guardando. Dalla 0.86.0 una parte è giudicata, e il debriefing chiama ogni penalità col nome della voce (§12.1.7).
- **La carta di lavoro** è fatta dal terreno vero, come una carta dello Stato Maggiore: boschi verdi col bordo puntinato, acqua, abitati, curve di livello con la quinta più grossa, uno sfumo a retino da nord-ovest, le quote delle cime, i nomi di monti e fiumi, autostrade, statali, ferrovie, reticolo ogni 10 km e gradi sulla cornice. A matita rossa la rotta, i punti e il bersaglio (la croce); a matita blu le minacce, con l'anello di 20 km dell'I-HAWK. Si apre sulla zona della missione; la **rotella** ingrandisce fino a ×32 e riduce fino al teatro, il **destro tenuto** la sposta, e le curve passano da 500 m a 200, 100, 40 e 20 secondo la scala. Sotto la carta trovate le curve e la scala di adesso. Non esce dalla zona dei dati. Da lontano si semplifica, come farebbe un cartografo: restano i fiumi grandi, e le ferrovie compaiono da ×2.
- **I segni e la legenda.** *Nodo 22 del motore, versione 0.22.0.* Il nemico è blu e i nostri rossi, come nelle carte sovietiche; la nostra contraerea e i nostri missili sono neri, i civili pure. Il tasto **LEGENDA E FILTRI** sul cartoncino apre la legenda, al posto della foto: ogni riga è un clic che accende o spegne quel genere di segni, un lato o una parte del fondo. Un clic altrove sul foglio la chiude. I filtri valgono per la carta di questa schermata e del debriefing, non per la `F3`.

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
- **La matita.** Il tasto **MATITA** sul cartoncino gira fra spenta, croce, cerchio, triangolo e tratto. Con la matita in mano il clic sulla carta scrive un segno numerato, a matita magenta, e la rotta resta dov'è; il tratto vuole due clic; un tocco su un segno lo cancella. Restano in volo, sulla `F3` e sulle pagine CART e PIAN, e non contano per il volo. Non si può scrivere del testo, e in volo per ora si guardano soltanto. Nel replay non ci sono.
- **Le colonne.** *Nodo 24.* Otto colonne sono in marcia verso il confine, da una parte e dall'altra: 114 mezzi fra carri, cingolati e camion. Sulla carta c'è una bandierina dove stavano al briefing e una freccia sui primi 15 km di strada, e lì restano, perché è quel che si sapeva; nel mondo intanto vanno. Reparti e città di partenza vengono dal catalogo; destinazioni, composizione e orari sono **proposta di gioco**, e i modelli sono semplici. Colpirne una la ferma ai lati della strada; colpire la nostra è scritto come FUOCO AMICO, senza altre conseguenze per ora. Non sparano ancora; dal nodo 40 guardano il cielo (§12.1.4). L'esito della missione ne tiene conto solo quando una colonna è il bersaglio: «Colonna di Hersfeld», o una partita veloce o un ordine dell'editor su una colonna (capitolo 14, §14.1–14.2).
- **La foto di ricognizione** è il sito visto dall'alto e di sbieco, stampato a retino in grigi.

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

## 12.5 Il debriefing

*Dalla versione 0.54.0. L'idea delle tacche e delle figurine viene dal nostro progetto 688; le strisce dei radar restano nostre.*

Sette pagine (sei fino alla 0.84.0): le frecce a sinistra e a destra le sfogliano, o un clic sulla linguetta. Dalla *0.85.0* la prima pagina, accanto al titolo dell'analisi, dice la **situazione** con cui si è volato (§12.1.6): quella scelta, o quella del mondo se era più alta. Le frecce su e giù scelgono l'evento, su tutte le pagine salvo l'ultima, dove scorrono le righe del verbale; si comincia dal più grave.

**La linea del tempo** sta sotto ogni pagina. Ogni evento è una tacca: **più alta quanto più è grave**, con il colore del suo genere. Rosso il pericolo, verde le armi, ambra le scoperte, giallo i danni, turchese caccia e radio, bianco la rotta. Sotto, una striscia dice quando ti avevano: ambra in traccia, rossa illuminato. Un clic sulla linea sceglie l'evento più vicino. La gravità serve solo a farsi leggere (PROPOSTA DI GIOCO): non entra nel voto.

| Pagina | Che cosa c'è |
|---|---|
| **SOMMARIO** | La carta del volo, il registratore, durata, chilometri, quanto sei stato basso, velocità e carico massimi, tempo in traccia, bombe, esito, voto e tutte le osservazioni |
| **EVENTI** | La figurina dell'evento scelto, che cosa faceva l'aereo in quel momento, e tutta la cronologia. La figurina è **la scena**, se c'è qualcosa da vedere, stampata come una foto; **un'icona** per quel che non si vede: un radar, un quadro, la radio |
| **PROFILO** | Quota e suolo con i punti della rotta, quando i radar ti avevano, l'altezza sul suolo con le righe dei 150 e 300 m (il grafico si ferma a 1500 m: serve per il volo basso), la velocità. L'evento scelto è una riga rossa su tutti i grafici |
| **TELEMETRIA** | Carico, incidenza, rollio, beccheggio, variometro, Mach, giri e postbruciatore, carburante: un campione al secondo, col minimo e il massimo |
| **RADAR** | Per ogni radar la probabilità di scoperta nel tempo, in rosso quando ti ha scoperto, i secondi in traccia, i passaggi, la distanza minima. Sotto, che cosa ne sapevano i centri, e la Beryoza |
| **PROVE** | I quattro valori, chi ha che cosa, e quel che succede nei giorni dopo (§12.1.5) |
| **VERBALE** (*dalla 0.84.1*) | Il verbale dell'intercettazione, se c'è stata: una riga per passo, con l'ora. Il gesto fatto; se è stato visto; come è stato letto; che cosa è stato riferito a terra e che cosa ha deciso la terra. **In rosso** ciò che non è stato visto o non è stato capito, **col perché** («era dietro le spalle del pilota», «di notte, a luci spente, non si vede», «di notte, senza traccianti, i colpi non si vedono»). In grigio le note: che cosa si è detto per radio fra il caccia e la terra, e ciò che avete identificato a vista voi |

La scena si scatta nell'istante dell'evento, una per passo: il sito è com'era allora, col fumo e gli aerei di quel momento. Sempre con la luce del giorno, per poterla leggere.

**Nel replay** la linea del tempo ha le stesse tacche, sopra le strisce dei radar. Quando passa un evento grave, in basso a sinistra sulla carta compare per sei secondi la sua figurina (§15.3).

**L'intercettazione nel sommario** (*dalla 0.84.1*). Fra le osservazioni c'è una riga: quanti segnali sono a verbale, quanti non sono stati visti o capiti, e il perché del primo. Le righe del verbale stanno anche nella cronologia della pagina EVENTI, abbreviate. Fra le prove (pagina PROVE) entrano: la fotografia del ventre fatta da un caccia della NATO, grado 6; la sagoma vista di notte, grado 3; le luci che avete acceso per rispondere, grado 4 se le ha viste la NATO e 2 se le hanno viste i nostri; il verbale nel fascicolo dei nostri, grado 4, se siete atterrati su un loro campo.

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

Nelle missioni di pace tolgono punti anche le prove (§12.1.1); il volo che porta alla guerra prende 1.

**Dalla 0.86.0 il voto si dà secondo la situazione** (§12.1.7). Le due tabelle qui sopra restano: sono il voto di base. Sotto «Voto:», a penna, il comandante scrive:

1. **per primo il passaggio di gradino**, se è colpa vostra («La crisi è precipitata…», «La guerra si è allargata…»);
2. come è finito il volo, se è finito male;
3. **una riga per ogni regola violata**, col nome della regola e i punti: «Regola «A terra»: bersaglio militare non assegnato (AN/TPS-43E), e altri 4. Voto -1.», «Regola «Negabilità»: le prove: sospettano. Voto -1.»;
4. le osservazioni di sempre.

Accanto all'esito c'è il **COEFFICIENTE DELLA SORTITA**, 1 o 0 (in rosso se è 0: avete cambiato le regole di volo). La pagina PROVE, a guerra iniziata, dice quali prove contano sul voto: in guerra limitata quelle sull'aereo dal grado 6, in guerra convenzionale solo rottami e uomo. Le prove si raccolgono sempre e si vedono tutte.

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

- **Il gradino di conflitto è a metà** (§12.1.6, §12.1.7): c'è la scelta, il filtro, il livello dato alle difese, il foglio delle regole, e dalla 0.86.0 il voto per gradino, le regole giudicate (una parte), il carico di serie per gradino e la zona della guerra limitata come poligono per il giudizio. Non ci sono ancora: la zona per le difese e sulla carta, i criteri d'identificazione e l'autorizzazione per radio, un bersaglio che il comando esclude per nome, l'aereo civile colpito da un'arma nostra, il cielo civile che cambia col gradino, la qualità dell'avversario, e soprattutto le missioni di guerra fredda e di crisi.
- Niente carriera. Le sortite si seguono (§12.1.2), e la campagna finisce solo quando finiscono le macchine: non si può ancora vincerla, si può solo perderla. L'addestramento c'è (capitolo 13, *versione 0.71.0*), ma non è una sortita e non porta avanti niente.
- Niente fascicolo del bersaglio (capitolo 8). Alla prima sortita le batterie stanno dove dice il briefing; dopo possono spostarsi (§12.1.2).
- Il voto non misura esposizione, emissioni e precisione, che il debriefing mostra soltanto. In pace contano solo per quel che lasciano in mano agli altri: le prove (§12.1.1).
- Il pianificatore del dossier: niente rischio di scoperta per tratto, niente quote di scia, niente quote per punto.
- Il registratore conserva solo l'ultima immagine con una bomba in volo. Dalla *versione 0.72.2* la prende anche se
  l'immagine della torretta non è sullo schermo (vista alta, esterna, un'altra pagina). Per rivedere il volo c'è il
  replay: `R` dal debriefing (capitolo 15).
- L'interfaccia al decollo si sceglie dalla 0.75 nel foglio del carico (capitolo 9, §9.9): pagine dei due MFD, MFD attivo,
  scala della carta, minacce, goniometro, vista; va sul nastro col carico. Quel che lì non c'è riparte sempre uguale: ARK e
  RSBN sulle frequenze di serie.
