# Appendice C — Scheda dei segnali d'intercettazione

*Dalla 0.84.1 (regola `segnali_0841`; dossier 37), rivista alla 0.84.2 (regola `segnali_0842`) e alla 0.84.3 (regola `radio_0843`: la radio di soccorso sul pannello). Una pagina da tenere accanto. Il
capitolo è il 12, §12.1.1, «Se vi intercettano». La tavola è quella dell'ICAO com'era nel 1986 (Annesso 2, Appendice A), la
stessa della legge della RDT del 25 marzo 1982. Le soglie con cui il gioco riconosce un gesto, le distanze e i tempi sono
STIMA: la carta non dà numeri.*

## Lui a voi

| Serie | Che cosa vedete | Vuol dire | Rispondete così |
|---|---|---|---|
| — | Arriva **da dietro**. Il capo a **sinistra, un po' sopra e davanti, a 300 m**; il gregario **sopra e dietro**. Poi stringe a 120 m | Vi sta identificando | Niente. Di notte il caccia della NATO resta a 300 m e vi punta un faro |
| **1** | **Davanti a sinistra, dondola le ali.** Di notte lampeggia anche le luci, a scatti irregolari. Poi vira piano | «**Seguimi**» | **Dondolate le ali e seguitelo** |
| **1**, se volate piano | Non vi sta accanto: **vi passa a sinistra dondolando le ali**, va avanti, torna indietro largo e ripassa (circuiti a ippodromo) | «**Seguimi**», lo stesso | Dondolate, e **prendete la rotta dei suoi passaggi** |
| **2** | **Si stacca di colpo**, in salita, virando via | «**Puoi proseguire**» | Niente: è finita |
| **3** | Sopra una pista **abbassa il carrello** e la sorvola; di notte coi fari accesi fissi | «**Atterra qui**» | Carrello giù (`C`), seguitelo, atterrate |
| — | Una **raffica davanti al muso** (un caccia del Patto) | L'ultimo avviso prima dell'ordine di fuoco | Dondolate e seguitelo: vale ancora, una volta |

## Voi a lui

| Serie | Come si fa | Vuol dire | Il Patto | La NATO |
|---|---|---|---|---|
| risposta | **Cloche a sinistra, a destra, a sinistra**, e poi le ali in piano: l'ala oltre i 20° **tre volte, da parti alterne**, non più di 4 s fra una e l'altra, senza cambiare prua. **E poi seguirlo** | «Capito, eseguo» | Nessuno spara finché lo seguite; la terra cerca chi sa | Vi porta a una sua base |
| **4** | **Carrello su** (`C`) passando **sopra la pista**, a 300–600 m sul campo; di notte, lì, lampeggiate le luci | «Campo inadatto» | Vi porta a un altro campo, una volta | Lo stesso |
| **5** | **Luci a ritmo regolare**: FORMAZ. o NAVIG. (`F8`), quattro volte accese e spente, **un clic al secondo** | «Non posso eseguire» | Non ferma niente: allunga i tempi d'un minuto e mezzo | Smette di chiedere e vi scorta |
| **6** | **Luci a ritmo irregolare**: quattro volte, **un tocco breve e una pausa lunga, alternati** | «Emergenza» | Vi accompagna al campo più vicino, con pazienza | Vi scorta, non vi costringe |

**La cabina vi dice che cosa ha riconosciuto** (0.84.2; dalla 0.84.3 su due righe corte), in basso a sinistra sull'HUD. Dalla 0.85.0 anche ciò che fa il caccia sta su due righe («UN CACCIA A / SINISTRA, 300 M», «CACCIA DAVANTI: / DONDOLA LE ALI», «CACCIA: CARRELLO / GIÙ SULLA PISTA», «IL CACCIA SI / STACCA IN SALITA»); il registro tiene la frase intera:

| Sul vetro | Nel registro |
|---|---|
| SEGNALE DATO: / DONDOLIO ALI | SEGNALE: DONDOLIO DELLE ALI |
| SEGNALE DATO: / NON POSSO | SEGNALE: NON POSSO ESEGUIRE (LUCI A RITMO REGOLARE) |
| SEGNALE DATO: / EMERGENZA | SEGNALE: EMERGENZA (LUCI A RITMO IRREGOLARE) |
| SEGNALE LUCI: / NON CHIARO | SEGNALE LUCI: RITMO NON CHIARO, RIFARE DOPO UNA PAUSA |
| SEGNALE: SEGUIMI / A … | SEGNALE: «SEGUIMI» (SERIE 1) A … (quando la serie 1 la fate voi) |

Dice che cosa avete fatto voi, non se l'altro l'ha visto: quello lo dice il debriefing.

## Per radio, sul canale di soccorso (121,5 MHz; ogni frase due volte)

| Dice il caccia della NATO | Vuol dire |
|---|---|
| CALL SIGN | Qual è il vostro nominativo? |
| FOLLOW | Seguitemi |
| DESCEND | Scendete per atterrare |
| YOU LAND | Atterrate su questo aerodromo |
| PROCEED | Potete proseguire |

| Dite voi (0.84.3) | Quando il tasto la dice | Vuol dire | Vale come |
|---|---|---|---|
| WILCO | un caccia vi ha fatto la serie 1 e gli state dietro | Capito, eseguo | il dondolio |
| CAN NOT | avete dato «non posso» con le luci | Non posso eseguire | la serie 5 |
| MAYDAY | avete dato «emergenza» con le luci, **e in ogni altro caso**, anche da soli | Sono in pericolo | la serie 6 |

**Come si dice** (0.84.3): nessun tasto nuovo. Sul pannello RADIO (`F8`) la leva **SOCCORSO** ha tre posizioni, scritte accanto:
**SPENTO**, **ASCOLTO** (com'è di serie), **TRASMISSIONE** (ascolta e trasmette); un clic gira fra le tre. Con la leva su
**TRASMISSIONE**, la radio accesa e la leva **SILENZIO abbassata**, il **tasto 5 delle manette** (`F8`, MANETTE, col mouse; capitolo 2,
§2.8) parla su 121,5, sempre, con o senza un intercettore accanto. Con la leva su ASCOLTO o su SPENTO il tasto parla sul canale
scelto, sempre.

**La cabina dice prima che cosa direte:** con la leva su TRASMISSIONE l'ultima riga in basso a sinistra dell'HUD è la frase pronta.

| Sul vetro | Vuol dire |
|---|---|
| 121,5: WILCO, 121,5: CAN NOT, 121,5: MAYDAY | La frase che il tasto direbbe adesso |
| 121,5: SILENZIO | La leva SILENZIO è alzata: il tasto non parlerebbe |
| 121,5: GIÀ DETTO | Quella frase l'avete già detta: si ridice quando un intercettore arriva o se ne va |

Detta la frase, il vetro dice «DETTO SU 121,5: WILCO, WILCO» e il registro «RADIO 121,5: WILCO, WILCO».

- **Da soli si può dire solo MAYDAY.** È una voce su 121,5: chi ascolta quella frequenza la sente, le stazioni a ovest la
  registrano se il raggio arriva (grado 4, come le altre), e resta nel verbale. Nel gioco non muove soccorsi e non devia
  nessuno.
- **Il caccia della NATO la sente**, e per lui vale come il gesto: serve quando il gesto non l'ha visto (di notte a luci
  spente, dal lato sbagliato).
- **Il caccia del Patto no**: non ascolta 121,5, parla solo col suo posto di guida. Con lui la radio non sostituisce niente.
- **È un'emissione, e la sentono tutti.** Le stazioni che ascoltano la frequenza d'emergenza la registrano: una voce è una
  prova in mano alla NATO (grado 4), anche se l'avete detta a un caccia dei nostri.
- **Il 7700 non c'è.** La carta lo chiede, ma il Prizrak non ha un transponder civile: ha il Parol', che risponde solo ai
  nostri. Non ce lo siamo inventato.
- **Tacere** resta ciò che facevano tutti.

## Da ricordare

- **Il dondolio da solo non vuol dire niente.** Non è «sono dei vostri»: è «capito, eseguo», e vale solo se poi lo seguite.
- **Seguire senza dondolare** resta permesso, ma il caccia lo riferisce com'è, «non risponde ai segnali, mi segue», e la terra
  ci mette il doppio a decidere.
- **Un dondolio non è una virata.** Rimettere le ali in piano passando dall'altra parte, o una S di rotta, non vengono più
  presi per un segnale; e dentro una virata non si dondola.
- **Vi deve vedere.** Di giorno entro un chilometro, e non dritto dietro la sua coda. **Di notte solo a luci accese**; il carrello di notte non si vede.
- **Dovete vederlo.** Dietro le spalle, sotto il muso e sotto la pancia la cabina è cieca: se la striscia non dice niente, il segnale non l'avete visto.
- **Non virate via** mentre vi fa il segnale o vi guida: lo legge come una fuga.
- **Seguire un caccia dei nostri** compra tempo: dentro la finestra della sortita, in pace, la terra trova chi sa e vi lasciano andare. Fuori, vi portano a terra a Köthen o a Holzdorf.
- **Seguire un caccia della NATO fino a terra è consegnare l'aereo.** Virate a est: vi scorta fino al confine e lì si ferma. In pace non spara.
- **Per rispondere con le luci bisogna accenderle**, e le luci le vedono tutti. Vale ogni gruppo di luci: potete lampeggiare FORMAZ. anche con NAVIG. accesa.
- **Di notte a luci spente** un caccia col radar vi cerca col faro, da dietro: ha due minuti, e il faro arriva a 900 m col tempo buono, meno in foschia. Con poca visibilità non ci prova.
- **Il lampo col codice giusto** (`D`) vale più d'ogni gesto, coi nostri.
- **Dopo, il debriefing**: pagina VERBALE, riga per riga, col perché di ogni segnale che non è passato, e ogni frase detta per radio.

## Se siete voi a farla (0.84.2)

Mettetevi **davanti e a sinistra** d'un altro aereo (fra 30 e 700 m avanti, entro 400 m di lato, più o meno alla sua quota e
sulla sua rotta) e **dondolate le ali**; di notte con le luci accese. La riga in cabina è «SEGNALE: «SEGUIMI» (SERIE 1) A …».

| Chi è | Che cosa fa | Che cosa resta |
|---|---|---|
| Un civile | Di solito (sette volte su dieci) **vi segue** per due minuti e mezzo e lo dice al suo controllo; se no **chiama su 121,5** | Il rapporto d'un equipaggio che vi ha visti da vicino: una prova, alta di giorno |
| Un militare della NATO | **Non segue**, e riferisce | Lo stesso |
| Un aereo del Patto | **Chiede a terra**; la terra non sa di nessun intercettore lì: «continui» | Una riga in un registro dei nostri |

**Non potete pretendere niente.** Fuori dallo spazio del Patto un «seguimi» fatto da un aereo che non esiste non è un ordine,
è una confessione; e chi è guardato guarda.

## Che cosa è storia e che cosa no

La tavola, le frasi per radio, le tre fasi dell'accostamento, i circuiti a ippodromo attorno a un aereo lento, la fotografia
da sotto, il faro di notte, le raffiche d'avvertimento del Patto, la raffica senza traccianti e la manovra letta come fuga
sono nei documenti e nei casi (volume 3, capitolo 9). **Sono proposte del gioco**, e lo diciamo: un caccia della NATO che fa
la serie 1 a un aereo militare del Patto (nessun caso trovato); il passaggio sulla pista di casa dondolando le ali per dire
«radio in avaria» (un solo racconto); che cosa risponde chi riceve la serie 1 dal Prizrak; il valore di prova d'una voce o
d'un rapporto; le soglie, le distanze e i tempi, tutti.
