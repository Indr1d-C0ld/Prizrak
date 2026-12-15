# Capitolo 10 — Il nemico

*Stato: nel gioco dai nodi 4, 5 e 25 (difesa, batterie, centro di Lauda), 36 e 40 (occhi e colonne), 48–55 (cielo, quadri,
controllori, caccia, prove, pace e guerra), 57 (autenticazione) e 72 (E-3), fino alla versione 0.72.0; dalla 0.82.0 le armi della
NATO (§10.11); dalla 0.83.0 le contromisure (§10.12); dalla 0.84.0 le difese amiche con le armi vere e la loro catena
(§10.13); dalla 0.92.0 la qualità dell'avversario, che sposta i tempi delle due difese dentro le loro forbici (§10.14); dalla 0.93.0 la zona delle operazioni per le armi, il cielo civile per gradino e le Alarmrotten della Luftwaffe a terra in pace (§10.15); dalla 0.94.0 i segni del civile e i voli anonimi: i nomi inventati delle compagnie, un piano che all'est spiega un'eco sola, il lampo del radar meteo sulla Beryoza, il rapporto dell'equipaggio che è una prova solo se coincide con un vostro segno (§10.16); dalla 0.95.0 ogni arma può sbagliare: le tre porte da cui un aereo di linea può essere colpito, il nesso con voi, che cosa costa e che cosa cambia nel mondo, il fuori corridoio, l'ombra d'un aereo di linea (§10.17); dalla 0.97.0 l'avversario in pace e in crisi: in crisi le pattuglie, i rinforzi e la ricognizione più fitta nel calendario, meno addestramento NATO, i reparti che lasciano i siti di pace e cambiano posto di notte, le esche, e nei giorni dopo che vi hanno scoperti le reazioni (§10.18); dalla 0.98.0 l'avversario in guerra: in guerra limitata i colpi mirati della NATO dentro la zona, col teatro in guerra aperta il cielo di guerra coi pacchetti della NATO, le ondate del Patto, le scorte in comune delle difese amiche, il fuoco amico al rientro e l'incursione sulla Sosna (§10.19); dalla 0.101.0 l'operazione aerea di fronte: il disturbo, le difese NATO contro le ondate, il fuoco amico fuori dal corridoio (§10.20); dalla 0.102.0 l'identità che scende dal centro alla batteria I-HAWK: amico, sconosciuto, ostile, il ritardo del collegamento, il modo autonomo, gli stati delle armi con l'identità (§10.21); con le correzioni 0.102.1 e 0.102.2 lo schermo dei radar, la portata del secondario e i caccia d'allarme che non perdono più la traccia (§10.2). Riferimenti:*
- *dossier 04 (radar e difesa aerea NATO), 05 (dottrina), 11 (aviazione NATO), 13 (forze del Patto), 23 (traffico, radio, QRA, prove) e 26 (autenticazione);*
- *il codice in `engine/app/`: `quadro_radar`, `controllore`, `caccia`, `difesa`, `prove`, `autenticazione`, `traffico_aereo`, `voli_vivi`, `colonne`, `avversario` (dalla 0.97.0), `volo_guerra.cpp` (dalla 0.98.0);*
- *i dati in `data/scenari/slice_fulda.toml`, `data/traffico_aereo/militari.toml` e `rete.toml`, `data/sensori/awacs.toml`, `data/scenari/avversario_097.toml` (dalla 0.97.0), `data/scenari/avversario_098.toml` (dalla 0.98.0).*

*Il capitolo 6 spiega i radar uno per uno, il 12 le missioni. Qui c'è il quadro d'insieme: chi vi guarda, che cosa sa, che cosa fa,
e quanto costa ogni cosa che lasciate in mano agli altri. Quasi tutti i tempi e le probabilità sono STIMA del dossier 23 o
PROPOSTA DI GIOCO: lo dice la tabella o la riga.*

## 10.1 Chi vi guarda

Nessuno vi aspetta. Il cielo del 1986 è pieno di aerei che hanno un piano, rispondono al transponder e hanno un nome. Voi no: siete
un'eco senza risposta, quando l'eco esce. Il nemico non vede il Prizrak: vede **una traccia**, con un errore, e decide su quella.

| Chi | Dove | Che cosa vi fa |
|---|---|---|
| **Radar a terra** | TPS-43E, PAR e CWAR delle batterie (capitolo 6) | Danno le tracce al quadro della NATO e al centro di Lauda |
| **E-3** | In orbita, alto (§6.4.1) | Lo stesso, dall'alto: il volo radente non lo inganna |
| **Radar civili** | Neunkirchen e Deister, per Francoforte | Tracce al quadro civile |
| **Controllori** | Davanti a ogni quadro | Ci fanno caso, avvisano, chiamano i militari |
| **Caccia d'allarme** | Cinque basi NATO, tre del Patto | Si alzano per una traccia che nessuno sa dire chi sia |
| **Batterie I-HAWK** | Il varco di Fulda e dintorni | Scoprono, agganciano, in guerra tirano (capitolo 6, §6.3) |
| **Ascoltatori** | Wasserkuppe, Hammelburg, un RC-135 | Sentono quel che emettete |
| **Occhi** | Ogni batteria, ogni colonna NATO | Vi vedono, se c'è luce e siete vicini |
| **I nostri** | Centri e caccia dell'est | Vi chiedono chi siete, se non state dove devono aspettarvi |

## 10.2 Il quadro e i centri

*Nodi 49 e 50, versioni 0.49.0 e 0.50.0.* Ogni centro ha un **quadro**: le tracce dei suoi radar, fuse una volta al secondo.

| Centro | Radar | Chi è |
|---|---|---|
| **MCC Lauda** | PAR, CWAR, TPS-43E accesi; dal nodo 72 anche l'E-3 | Il centro militare della NATO |
| **Francoforte** | Neunkirchen, Deister | Civile |
| **Cottbus** | AVIA-B | Civile, della RDT |
| **ZGS Fürstenwalde** | P-37 e P-18 dell'Inselsberg, P-18 del Brocken, P-37 di Nohra, P-19 di Eisfeld | Militare, dell'est |

Le posizioni dell'est sono STIMA, salvo Inselsberg e Brocken (`data/traffico_aereo/rete.toml`).

**Come nasce una traccia sul quadro.** Le battute vicine entro 6 km, con lo stesso codice, sono la stessa traccia. Chi risponde
col codice e ha un piano entro 60 km prende il nome; il codice 7000 è VFR; il resto è **ignoto**. Il civile mette il nome subito.
Il militare confronta IFF e piani in **1–3 minuti**: prima, la traccia è «in corso». Una traccia senza battute per **40 s**
sparisce: quando tornate, siete un'eco nuova, col confronto da rifare. Tutto STIMA del dossier 23.

**Chi resta di là non è un problema di nessuno.** Un ignoto dall'altra parte del confine, per quel quadro, è «oltre», non ignoto.
La NATO si preoccupa di chi non risponde a ovest; l'est di chi non risponde a est.

**Gli errori del quadro** (capitolo 12, §12.1.5, con i numeri):
- **fusione:** a meno di 1,5 km da un volo con codice la vostra traccia può finire sotto la sua etichetta, il 10% al secondo, e sparire;
- **eco nascosta:** dentro la cella di un radar l'eco più forte copre la vostra, salvo una battuta su tredici;
- **echi falsi:** 4 l'ora per radar (STIMA), da 30 a 180 s, fanno traccia e occupano le batterie;
- **transponder guasti:** lo 0,5% dei voli non risponde, e si riconosce solo per posizione, entro 15 km dal piano.

**Chi guarda il quadro.** Una persona, una volta al secondo (`controllore.cpp`, STIMA del dossier 23 §6.7):

| | Civile | Militare |
|---|---|---|
| Quando vi guarda | Dopo 35 s di traccia; poi da 0,5 a 0,1 volte al minuto, secondo quante tracce ha attorno; 1,2 se siete un jet che taglia le rotte in uso | Appena il confronto vi dichiara ignoto |
| Che cosa fa | Avvisa un volo che vi viene incontro (35%) e lo fa virare di 30°; chiama i militari | Passa la traccia al settore |
| Chiamata ai militari | 30% nei feriali dalle 06:45 al tramonto, 10% altrimenti; arriva dopo 2–10 minuti | — |

Una chiamata che arriva mette la difesa NATO **all'erta senza sapere dove siete** (§10.4). Un equipaggio civile che vi vede da
vicino fa rapporto: il controllore, una volta su due, lo passa ai militari.

**I radar hanno uno schermo, e il secondario una portata** (*correzione 0.102.1, regole `portata_01012` e `controllore_01021`*). Dalla 0.102.1
il radar di scoperta della I-HAWK non mostra niente oltre i **100 km** del suo schermo, per grande che sia l'eco (il TPS-43E oltre i 450, il
radar del Patriot oltre i 170), e un radar riceve il codice e la quota d'un aereo solo entro la portata del suo interrogatore (370 km per i
radar civili di Francoforte e per l'IFF della batteria, 400 per il TPS-43E). Per voi vuol dire due cose. Lontano dalle batterie il centro
NATO vi vede più tardi, e i caccia d'allarme arrivano dopo. E il controllore civile **non chiama più i militari per un aereo di linea**
che uno dei suoi radar vede oltre la portata del secondario: se l'eco sta dove dice il piano d'un volo atteso, per lui è un volo noto che
a quel radar non risponde (è una PROPOSTA DI GIOCO: la procedura vera non l'abbiamo trovata). Per voi non cambia: non avete un piano
all'ovest, e chi vi vede vi vede da vicino. Un aereo che esce dal suo piano di più di 15 km resta un'eco ignota anche per lui.
I numeri nel volume 2, capitolo E4, §E4.14.6. L'impronta del pilota di prova su «Porta aperta» cambia, dichiarata: **6A78DFAAD2A08B30**
(28 776 passi, PARZIALE 3, 479,6 s, come prima; fino alla 0.102.0 E85ECF44DFB52EC6).

**Una coppia d'allarme non si perde più dietro a un aereo di linea** (*correzione 0.102.2, regola `allarme_01022`*). Se un aereo di linea
vi passa vicino (meno di un chilometro e mezzo), il centro NATO può mettere la vostra eco sotto la sua etichetta e ritrovarla un attimo dopo
con un numero nuovo, da riesaminare per uno o tre minuti. Fino alla 0.102.1 chi guidava i caccia poteva scambiare la traccia ritrovata
per un altro aereo: la coppia in volo restava senza guida, tornava a casa e dopo cinque minuti ne decollava un'altra. Dalla 0.102.2 la
riprende appena il centro la dice di nuovo ignota. Per voi: passare accanto a un aereo di linea vi dà un paio di minuti in cui la guida
dei caccia tira dritta, non di più. I numeri nel volume 2, capitolo E4, §E4.14.7.

## 10.3 I caccia d'allarme

*Nodo 53, versione 0.53.0.* Il QRA, il turno d'allarme: due aerei pronti, a ogni base. Partono per una traccia che resta ignota sul
quadro militare. La catena è la stessa dalle due parti; le regole no.

**Quando parte una pratica.** Tutte insieme (`caccia.cpp`):
- la traccia è ignota, dalla parte di chi guarda, da **3 minuti** dal primo contatto (1 minuto dall'allerta in su, §10.6);
- va a più di 25 m/s: sotto, è una nuvola o un uccello;
- è entrata di **almeno 5 km**: più vicino al confine è un «avvicinamento pericoloso», si conta e nessuno si alza (nel 1985 furono 93 contro 6 violazioni);
- per parte non ci sono già **due pratiche** aperte.

Persa la traccia per 5 minuti, la pratica si chiude: chi è in aria torna, chi non è partito non parte.

**La catena, in ordine.**

| Passo | NATO | Patto |
|---|---|---|
| **Ordine** | «Alpha scramble», 1–2 minuti dopo | Numero di combattimento alla traccia, 1–3 minuti dopo |
| **Chi** | La base da cui arriva prima, anche di un'altra nazione | Lento (sotto 90 m/s), basso (sotto 1500 m) e di giorno: gli elicotteri; se no lo zveno di turno |
| **In pista** | Pronti in 5 minuti; 10 a Neuburg e Wittmund. Il gregario 15–20 s dopo | 4–5 minuti per i caccia, 7 per gli elicotteri |
| **Guida da terra** | STRAWBASKET, canale 19, ogni 20 s: rilevamento, miglia, quota se c'è | KRUG, canale 20, ogni 30 s: rotta, quota in metri, km |
| **Radar di bordo** | Acceso sotto i 150 km dalla traccia | Lo stesso |
| **Occhi** | Di giorno 5 km; di notte 8 km se avete le luci, **400 m** se spente; mai oltre la visibilità | Lo stesso |
| **Da vicino** (dalla 0.84.1) | Arriva da dietro e dal basso; il capo a sinistra, un po' sopra e davanti, a 300 m; il gregario sopra e dietro. Stringe a 120 m, in 15 s vi identifica, vi fotografa e vi chiama su 121,5; di giorno vi passa sotto e cambia lato; di notte resta a 300 m e accende un faro | Arriva da dietro; capo e gregario negli stessi posti. Stringe, vi identifica, chiede che cosa fare; un sovietico decide in 1–3 minuti |
| **Poi** (dalla 0.84.1) | La serie 1 una volta, con «FOLLOW, FOLLOW». Se non lo seguite vi scorta. **Non spara** | La serie 1 fino a due volte; se lo seguite, la terra cerca chi sa; se no una raffica davanti al muso, una seconda, e l'ordine di fuoco (capitolo 12, §12.1.1, «Se vi intercettano») |
| **Fino alla 0.84.0** | Il capo di fianco a destra, il gregario un miglio dietro; la fotografia e la chiamata | Razzi davanti a voi, poi una raffica di sbarramento, poi in coda spara. Gli **elicotteri** fanno ancora così |
| **Il confine** | Non lo passa: quando ci arrivate, rientra | Lo stesso |
| **Autonomia** | 90 minuti gli F-15, 70 gli F-4 | 35–40 minuti i MiG, 60 i Mi-24 |

Le basi e i tempi sono in `data/traffico_aereo/militari.toml`: Bitburg e Soesterberg (F-15), Wildenrath, Neuburg e Wittmund
(F-4), Köthen (MiG-23), Holzdorf (MiG-21), Nohra (Mi-24). I tempi di Bitburg e della NVA sono testimonianze; gli altri STIMA.
*Dalla 0.93.0* Neuburg e Wittmund, in pace, non decollano per una traccia sopra la RFT: la polizia dell'aria era degli alleati (§10.15).
**I radar di bordo** (*versione 0.72.6*): gli F-15 l'APG-63, Doppler a impulsi, che vede anche verso il basso; i Phantom FGR.2
della RAF a Wildenrath l'AWG-12, anche lui Doppler; gli F-4F della Luftwaffe a Neuburg e Wittmund l'APQ-120 semplificato, a
impulsi, che **verso il basso è quasi cieco** e vede meno lontano (dossier 04 §3.3 e 11). Bassi sotto un F-4F, il suo radar non
vi trova: restano gli occhi. Le portate dell'APQ-120 e dell'AWG-12 sono STIMA, da fonti secondarie. Fino alla 0.72.5 tutti
avevano l'APG-63.
Da Bitburg a Fulda sono circa 16 minuti di volo: dal primo contatto una mezz'ora.

**Li guida la traccia, non voi.** Il controllore li manda dov'era la traccia, più dove andava. Se l'ha persa o sbagliata, arrivano
nel posto sbagliato. Il loro radar ha la stessa fisica di quelli a terra, con la vostra firma: se trova un'eco senza risposta a
meno di 15 km dal punto, si fida di quella. La Beryoza sente il radar di un caccia (capitolo 6, §6.5). Se sul punto, entro 5 km,
non c'è niente per 90 secondi, rientrano: era un eco falso, o ve ne siete andati. Se vi perdono di vista per 20 s, tornano a
cercare sulla traccia.

**Chi spara, spara davvero** (*corretto alla 0.84.2*). Fino alla 0.83 il fuoco dei caccia del Patto e dei SAM dell'est era
un tempo e una probabilità. Non è più vero: dalla 0.82 le armi della NATO e dalla 0.84 quelle del Patto (i SAM, il corto
raggio, i missili e il cannone dei MiG) hanno traiettoria vera e fanno il danno che fanno (§10.11 e §10.13). Restano un
esito estratto solo le raffiche e i razzi d'avvertimento, che non sono tirati per colpire.

**Che cosa sentite.** Sul canale 19 e 20 le frasi della guida, se siete abbastanza alti da riceverle (capitolo 12, §12.1.5). Un
«TALLY ONE» o «BERSAGLIO IN VISTA» vuol dire che vi hanno visto. Su 121,5 la chiamata a un aereo non identificato.
Dalla 0.84.1 il caccia della NATO dice su 121,5 le frasi della tavola dell'ICAO, ognuna due volte: «CALL SIGN, CALL SIGN»
quando vi ha identificato, «FOLLOW, FOLLOW» con la serie 1, «DESCEND, DESCEND» e «YOU LAND, YOU LAND» se lo seguite fino a
una base, «PROCEED, PROCEED» quando vi lascia. Il caccia del Patto su 121,5 non parla: nessun caso vero in cui l'abbia
fatto. Parla col suo posto di guida, sul canale 20, e lì lo sentite riferire i gesti che fa e quelli che vede: «RISPONDE AI
SEGNALI, MI SEGUE», «SEGNALA CHE NON PUÒ ESEGUIRE», «HO SPARATO DAVANTI, NON REAGISCE».

**Di notte, col solo radar** (*dalla 0.84.1*). Fino alla 0.84.0 un caccia che di notte aveva il contatto radar su un aereo a
luci spente gli passava accanto senza vederlo, e non faceva niente. Ora, a meno di 3 km dal contatto, punta dritto, regola la
velocità sulla vostra, **accende un faro**, lo riferisce («CONTATTO RADAR, NON LO VEDO, MI AVVICINO COL FARO») e vi si mette
in coda a mezzo chilometro: nel fascio del faro, entro 900 m e 30° dal suo muso, vi vede anche spenti. Da lì comincia tutto
il resto. Di notte spegnere le luci non basta più a non farsi trovare da chi ha un radar; basta ancora a non farsi **leggere**:
a luci spente i vostri gesti non li vede nessuno, e oltre i 600 m vi perde di vista.

*Alla 0.84.2 l'abbiamo riportato a ciò che radar, firma e visibilità consentono.* **Il contatto** non è a distanza fissa:
viene dal radar di bordo del caccia e dalla vostra firma. Misurato coi radar e la firma del gioco, a 3000 m: il Sapfir-23
del MiG-23 vi tiene da dietro fino a circa 35 km e di fronte fino a 18; l'APG-63 dell'F-15 fino a 80 e 45. I 3 km sono solo
la distanza a cui il pilota, che il contatto l'ha già, si mette in coda. **Il faro** arriva a 900 m col tempo buono, e mai
oltre il 15% della visibilità: con 3 km di visibilità sono 450 m, e il caccia si mette più vicino di così. **A un aereo che
non vede non si mette addosso:** sotto i 150 m non ci va, e con meno d'un chilometro e mezzo di visibilità non ci prova
nemmeno («CONTATTO RADAR, VISIBILITÀ SCARSA, NON POSSO AVVICINARMI»). **Ha un tempo:** due minuti in coda; deve tenervi nel
fascio tre secondi per trovarvi; e se in coda il radar vi perde per otto secondi (alla vostra stessa velocità l'eco finisce
fra quelli fermi: è la fisica del radar che c'era già) l'ha persa. Allora spegne il faro, lo riferisce, torna alla guida da
terra, e riprova dopo un minuto e mezzo; alla terza volta rinuncia. Tutti numeri STIMA. **Che «UN CACCIA CI HA VISTO»**
ora compare solo se quel caccia voi lo vedete: prima compariva anche col caccia a cinque chilometri dietro le spalle.

**Gli elicotteri del Patto** (*0.84.2*) non chiamano più su 121,5: come i caccia, parlano col loro posto di guida.

## 10.4 La difesa a terra

Le batterie I-HAWK, la loro catena e i missili sono al capitolo 6, §6.3; il centro di Lauda al §6.3, e come lo si zittisce al
capitolo 12, §12.1.1. Qui le cose che stanno intorno.

*Dalla 0.102.0 il centro dice alle batterie chi è chi, e una batteria può restare senza collegamento: §10.21.*

**Il centro sa dove siete se:** un PAR, un CWAR o un TPS-43E acceso ha la vostra traccia senza risposta (un radar rotto da una
bomba non riporta più niente, nemmeno la traccia che aveva quando si è rotto: dalla 0.73.1); l'E-3 ce l'ha; due ascoltatori vi
sentono insieme; una batteria vi ha visto a occhio. Dal radar sa dopo 20 s, e l'ordine alla batteria arriva 30 s dopo. Il punto di
ascoltatori e occhi arriva con l'allerta, 20 s dopo, e l'ordine parte subito. Senza niente per 30 s, vi dimentica.

**L'allerta.** Una sola per tutta la difesa NATO, con 20 s di ritardo e 3 minuti di durata dall'ultimo motivo (STIMA).

| Che cosa la accende | Ritardo |
|---|---|
| Un ascoltatore che vi ha identificato | 20 s |
| Una batteria che vi vede a occhio | 20 s |
| Una colonna NATO che vi vede | 80 s |
| Un pezzo di un sito rotto da una bomba | 20 s |
| Una bomba nella RDT a meno di 10 km dal confine: la sentono gli osservatori (dalla 0.73.1, PROPOSTA DI GIOCO) | 20 s |
| La chiamata di un controllore civile | 20 s |
| Un caccia NATO col guasto che rientra entro 150 km da voi | 20 s |

In allerta la batteria valuta in 5 s invece di 15, tira 3 s dopo l'aggancio invece di 6, e gli occhi guardano meglio: β da 50 000
a 140 000. **Non sapete se c'è un'allerta.** Lo dice il debriefing.

**Gli ascoltatori.** Tre, nel file dello scenario: la stazione della Wasserkuppe, la stazione mobile di Hammelburg, un RC-135
fisso a 10 km di quota a ovest del teatro. Posizioni e numeri STIMA: gli ESM terrestri NATO sono una lacuna del dossier 06. Sentono
il **Relyef**, il **radioaltimetro**, il **Doppler**, l'**RSBN** quando è la fonte del FIX e il **radar meteo** (capitolo 11,
§11.6); col terreno di mezzo, no. Dopo 5 secondi di ascolto, 8 per l'RC-135, vi hanno **identificato**: allerta, e una prova
(§10.6). In due insieme danno **il punto**, che va al centro. L'esercizio 9 (capitolo 13) insegna il silenzio.

**Gli occhi.** Ogni batteria guarda il cielo col modello di Andrews (dossier 07 §5.2), una volta al secondo, entro 60 km, se
terreno e nubi non coprono. Conta quanto sembrate grandi (12 m² di fronte, 70 da sotto: STIMA), la distanza, la visibilità e la
luce su di voi. La scia si vede di giorno e con un po' di Luna; di notte contano anche le luci accese e il postbruciatore
(capitolo 11, §11.11–§11.12).
Un bengala sopra di voi vi fa vedere. Se vi vedono: allerta e punto al centro. Il debriefing lo scrive: «visto a occhio».

**Le colonne guardano** (*nodo 40*). Le colonne NATO in marcia guardano dalla testa, entro 30 km, con un terzo degli occhi di una
batteria (STIMA). Se vi vedono danno solo l'allerta, con un minuto in più: non il punto. Non sparano, a meno che non le attacchiate (dalla 0.82, §10.11).

## 10.5 L'E-3

*Versione 0.72.0.* È al capitolo 6, §6.4.1: il radar che vola, la Beryoza che non lo sente, la regola di stargli di fronte o
perfettamente di traverso. Qui conta questo: la sua traccia va **al quadro di Lauda**, quindi ai caccia, e **al centro**, quindi
alle batterie. In pace vola l'E-3 del calendario, quasi ogni feriale, di giorno; dall'**allerta** in su NATO 51, giorno e notte;
in **guerra aperta** anche NATO 52. Quale orbita c'è si decide al decollo, con la tensione di quel momento (§10.6): un E-3 non
arriva in orbita a metà volo.

## 10.6 Le prove e l'escalation

*Nodo 54, versione 0.54.0; nodo 55, 0.55.0.* In volo non c'è un contatore d'allarme. C'è chi ha visto qualcosa e lo tiene in mano.
La scala, i quattro valori e la tabella delle conseguenze sono al capitolo 12, §12.1.5 e §12.5 (pagina PROVE).

**Quanto si può negare.** Conta quel che ha la NATO, più quel che hanno i civili, che prima o poi glielo dicono.

| Livello | Quando | Voto, in pace |
|---|---|---|
| Nessuno ha niente | — | 0 |
| Qualcuno ha visto qualcosa | rilevato almeno 0,5 | 0 |
| Sospettano | attribuito almeno 0,25, o intenzione almeno 0,4 | −1 |
| Sanno chi è stato | attribuito almeno 0,6 | −2 |
| Crisi | un rottame o un uomo a terra dalla loro parte | −3 |

Pesi e soglie sono PROPOSTA DI GIOCO (`prove.cpp`). Due conti che ne vengono, CALCOLO:
- **Una bomba dalla loro parte** lascia frammenti e dice che l'attacco era voluto: almeno «sospettano», −1.
- **Un caccia NATO che vi identifica** lascia una foto e una sagoma letta da vicino: attribuito 0,71, «sanno chi è stato», −2.
  Il caccia NATO non spara, ma il suo danno è questo.

**La tensione.** Resta fra le sortite, si dimezza in circa 10 giorni (CALCOLO dal codice: costante di 14 giorni), e la scheda degli
ordini dice a che punto è.

| Tensione | Nome | Che cosa cambia |
|---|---|---|
| sotto 0,5 | calma | — |
| da 0,5 | qualche domanda | Niente: avvicina la soglia |
| da 1 | allerta | I caccia guardano la traccia dopo 1 minuto invece di 3, e sono pronti in metà tempo; NATO 51 in orbita |
| da 2 | crisi | Anche l'ordine di decollo in metà tempo; i nostri chiedono subito il codice d'emergenza (capitolo 12, §12.1.1) |
| 4 | guerra | È il fallimento: voto 1, e il teatro resta in guerra fino a `R` |

**Che cosa la alza** (PROPOSTA DI GIOCO, `prove.cpp`): un rottame o un uomo a terra +2; il tasto sulla frequenza civile +0,5;
scoppi a un sito +0,5, e con i frammenti altri +0,5; una foto +0,3, e +0,5 se la mostrano (una volta su quattro); un Alpha reale
+0,3; edifici civili +0,2, un sito protetto +0,5; un testimone +0,2; un'emissione sentita +0,1; il terzo punto sulla carta nello
stesso settore +0,5. E una volta ogni 500 ore di caccia in aria per colpa vostra, uno cade al rientro: +0,4.

## 10.7 I nostri dall'altra parte

*Nodo 50, poi 53, 54 e 57.* La difesa dell'est sa che c'è una sortita speciale, non che cosa fa. ZGS di solito vi vede dal primo
minuto: i radar metrici come il P-18 vedono il Prizrak molto meglio di quelli NATO, perché il rivestimento lì non serve. All'est gli
occidentali non rispondono all'interrogatore, e un piano si riconosce solo per posizione, entro 15 km.

**Quando siete un problema per i vostri.** Se ZGS ha la vostra traccia ignota, a est del confine, e non siete nel corridoio né su
una via sicura, vi chiedono il codice. Corridoi, vie sicure, codice di missione, codice d'emergenza, lampo (`D`), i segnali
d'intercettazione e il rigore sono al capitolo 12, §12.1.1. Due cose da ricordare qui:
- **respinti, siete un ignoto come un altro:** numero di combattimento, caccia, i segnali, due raffiche davanti al muso, e poi l'ordine di fuoco (fino alla 0.84.0: razzi, raffica, fuoco); e i SAM
  dell'est, che in pace lanciano solo con quell'ordine (dalla 0.84: §10.13);
- **il lampo emette:** sotto i 150 km dal confine lo sente anche la NATO, ed è una prova (§10.6).

**Il Parol'.** Il selettore IFF su `F9`, acceso col codice del giorno, vi fa rispondere agli interrogatori dei nostri: per ZGS siete
un «proprio» e la traccia non resta ignota. La NATO non lo sente. La lista del blocco (`V`) chiede IFF SPENTO al decollo.
Dalla 0.78 potete anche **interrogare** voi, col tasto `/`: risponde chi ha il Parol', e chi non risponde resta ignoto. Ma
l'interrogazione emette, e i posti d'ascolto la sentono (capitolo 9, §9.14.6).

**I SAM dell'est fino alla 0.83** (*nodo 54*). **Dalla 0.84 non è più così:** le difese amiche hanno i reparti del 1986, le armi
con la traiettoria vera e una catena di comando, e sono tutte al §10.13. Quel che segue vale solo per i nastri registrati prima
della 0.84 (regola `patto_084` spenta). Kub a Ohrdruf e Weimar, Krug a Gotha e Sondershausen, posizioni STIMA (per il 1986 a Gotha
c'era già il Buk, e a Sondershausen niente: dossier 32 §0.1). Accendono il radar di tiro
quando c'è un numero di combattimento sul Prizrak a portata, e la Beryoza li sente come aggancio. Lanciano 6 s dopo l'aggancio, uno
alla volta, solo dentro i loro limiti:

| | Kub | Krug |
|---|---|---|
| Distanza | 4–25 km | 9–50 km |
| Quota sul sito | 20–8000 m | 250–24 000 m |
| Missili | 6 | 8 |

Sono numeri del file (`militari.toml`), STIMA. Il colpo è un esito, senza traiettoria. I siti non si possono colpire.

**Una missione di guerra in un teatro ancora in pace** (la prima «Porta aperta», o una dell'editor con la situazione di guerra) ha
il cielo aperto, e lì i nostri non vi tolgono più dalla lista: se ZGS vi ha ignoto, i caccia si alzano e i SAM non aspettano.
Dalla 0.84 vi salva prima di tutto **il piano della sortita**: dentro il corridoio e la finestra oraria, o su una via sicura,
nessuno spara e nessun caccia si alza, nemmeno in guerra; fuori, il codice accettato vi fa riconoscere, e il Parol' ferma solo chi lo sente (§10.13).
Quando il teatro è in guerra il cielo è chiuso (§10.8), e i nostri non vi chiedono più niente. *Dalla 0.98.0* al posto del cielo chiuso c'è il cielo di guerra, con le ondate dei nostri nei loro corridoi (§10.19).

## 10.8 Il cielo pieno

*Nodi 41, 48, 51–53.* Il traffico è descritto al capitolo 12, §12.1.5: il corridoio per Berlino, Francoforte, i sorvoli, la posta
di notte, la RDT, l'aviazione generale; i militari in pace, l'11° ACR sul confine, i reggimenti sovietici, Tango e Flush. Qui
quel che conta per non farsi vedere.

- **Ogni volo ha un piano e un orario.** Sopra Fulda circa 160 in un giorno feriale; di notte, fra le 2 e le 5, quasi nessuno.
- **Vicino a voi volano davvero** (`voli_vivi.cpp`): sotto i 40 km inseguono il piano, sotto gli 8 km col modello di volo. Chi vi vede
  scansa e lo dice al controllore: è un testimone.
- **Chi vi vede**, se vi avvicinate: di giorno entro 1500 m, sette volte su dieci; di notte, entro 1500 m, sette su dieci
  con le luci di navigazione forti, una su due con quelle deboli o con le luci di formazione; a luci spente entro 300 m,
  una su dieci (STIMA). Fino alla 0.72.5 contavano solo le luci di formazione.
- **Urto e scia.** L'urto chiude tutto e non si nega più niente; sotto un aereo di linea la scia vi fa rollare (capitolo 12, §12.1.5).
- **Nascondersi fra loro** è possibile e difficile: stessa cella, stessa velocità verso il radar per il CWAR, stessa quota per il TPS-43E.

*Dalla 0.93.0* il cielo civile cambia col gradino: in crisi un po' meno pieno, in guerra limitata chiuso sopra la zona delle operazioni e magro fuori (§10.15).

*Dalla 0.94.0* le compagnie si mostrano con nomi inventati; all'est un piano spiega un'eco sola, e accanto a un volo del corridoio restate ignoti; il radar meteo di un aereo di linea davanti a voi accende la Beryoza; il rapporto di chi vi vede è una prova solo se coincide con una vostra traccia o con un allarme per voi (§10.16).

Quando **il teatro è in guerra aperta** il cielo è chiuso: niente civili, niente militari in pace, e con loro niente quadri,
controllori, caccia d'allarme, SAM dell'est (quelli a esito di prima della 0.84) e autenticazione. Restano le batterie, il centro
di Lauda, i radar e l'E-3. Dalla 0.84 dovrebbero restare anche le difese a terra del Patto con la loro catena (§10.13), e non
i caccia del Patto: è una **deduzione dal codice** (il passo delle difese del Patto non dipende dal cielo aperto), che nessun
caso di prova conferma. *Dalla 0.98.0* il teatro in guerra aperta non ha più il cielo chiuso ma il **cielo di guerra**: solo le
missioni di guerra, coi pacchetti della NATO e le ondate del Patto, e niente civili né voli di pace; i caccia d'allarme ci sono (§10.19).

## 10.9 I punti deboli

Quel che il codice concede, detto chiaro.

1. **Il tempo.** Sopra Fulda, con la calma: 3 minuti di traccia, 1–2 per l'ordine, 5 in pista, 16 di volo da Bitburg, cioè una
   mezz'ora; in crisi una ventina di minuti (CALCOLO dai tempi del §10.3). Un'esposizione breve non alza nessuno.
2. **La traccia si perde in 40 s.** Il terreno che vi copre per più di 40 s cancella la traccia: quando ricomparite, il confronto e i
   3 minuti ricominciano da capo.
3. **Il confine.** Entro 5 km dalla linea nessuno si alza; i caccia non lo passano mai; chi vi ha ignoto dall'altra parte non fa niente.
4. **Due pratiche per parte.** Con due tracce ignote già in lavoro, la terza aspetta.
5. **Di notte, a luci spente,** un caccia vi vede solo a 400 m.
6. **La NATO in pace non spara.** Né i caccia, né le batterie, finché non cade una bomba di qua dal confine o su un pezzo suo (capitolo 12,
   §12.1.1). Dalla 0.82 risponde subito solo chi è attaccato; gli altri aspettano 3–10 minuti (§10.11). Dalla 0.73.1 una bomba nella RDT non libera le armi: la NATO non la vede. Entro 10 km dal confine la sentono gli
   osservatori e accende l'allerta, nient'altro. Fino alla 0.73.0 bastava una bomba qualunque, dovunque.
7. **Gli echi falsi** tengono occupato un illuminatore mentre passate (capitolo 12, §12.1.5).
8. **Lauda.** Senza antenne il centro tace e ogni batteria fa da sé (capitolo 12, §12.1.1).
9. **Il silenzio.** Gli ascoltatori sentono solo quel che emettete.
10. **Il tempo atmosferico.** La pioggia acceca la banda X, le nubi coprono gli occhi (capitolo 11).

E quelli vostri: **la Beryoza non sente** il TPS-43E, il PAR e l'E-3, e **non sapete** se c'è un'allerta, se un controllore vi ha
notato, se un equipaggio vi ha visto. Lo sapete dalle reazioni, dalla radio, e dopo, nel debriefing (pagine RADAR, EVENTI e PROVE).

## 10.10 Che cosa non c'è ancora

- **CAP:** in guerra fredda nessun caccia in pattuglia, come nel 1986; la pattuglia di giorno compare solo come notizia, nei giorni dopo una crisi. *Dalla 0.97.0*, in crisi, le pattuglie ci sono nel calendario (F-15 della NATO di giorno, MiG-23 del Patto giorno e notte, §10.18), ma **non intercettano**: per una traccia si alza sempre la coppia d'allarme (§10.3). *Dalla 0.98.0* in guerra le pattuglie e le scorte ci sono (F-15 della NATO, MiG-23 del Patto sopra il corridoio, §10.19), e nemmeno loro intercettano.
- **I caccia NATO** dalla 0.82 hanno le armi e le usano secondo lo schema del §10.11; in guerra aperta però fino alla 0.97 non si alzava nessuno, perché il cielo era chiuso; *dalla 0.98.0* c'è il cielo di guerra, e i caccia d'allarme ci sono (§10.19).
- Nessuna azione dei caccia oltre identificare, scortare, difendersi e, dove lo schema lo permette, sparare: niente atterraggio imposto, niente scorta fino a terra.
- Un solo controllore per centro, senza settori né stanchezza; all'est la chiamata di un controllore resta un fatto, senza seguito.
- Dalla 0.82 l'illuminatore dell'I-HAWK può prendere l'eco sbagliata fra due aerei a meno di 400 m (una volta su tre, STIMA), e il missile va su quella; non ci sono radar sul Baltico né oltre il bordo est. *Dalla 0.102.0* la batteria può anche ingaggiare per scelta un aereo che non è identificato come amico (§10.21); i corridoi degli amici attraverso la fascia dei missili non ci sono, perché quelli veri non si sono trovati.
- Il corridoio concordato per i caccia del Patto c'è nel codice, ma nessuna missione lo usa.
- Le colonne dalla 0.82 rispondono con le armi di reparto solo se attaccate (§10.11); Stinger e Gepard ci sono, ma fermi nelle loro posizioni. *Dalla 0.97.0*, in crisi, il corto raggio dello scenario NATO cambia posto di notte, fra un volo e l'altro, mai durante il volo (§10.18).
- Il TPS-43E e il centro non si spostano, nemmeno in crisi (§10.18); i siti dei SAM dell'est non si colpiscono.
- **Le difese amiche** dalla 0.84 hanno le armi vere e la catena del §10.13. Di loro manca ancora quel che dice il fondo di quel
  paragrafo: i Mi-24 di confine armati, i MiG-29, il livello che cambia durante il volo; il disturbo amico c'è dalla 0.101.0 (§10.20). I caccia del Patto
  contro un intruso NATO ci sono dalla 0.84.1: lo identificano, fanno i segnali e, in guerra, con l'ordine sparano. *Dalla 0.98.0* le scorte sono in comune fra le difese che guardano voi e quelle che
  guardano l'intruso; i caccia del Patto, che in guerra hanno l'ordine e le armi vere dalla 0.84.1, ci sono anche col teatro in guerra aperta; alla 0.98 i disturbatori volavano senza disturbare (§10.19); dalla 0.101.0 disturbano (§10.20).
- Missioni di sola ricognizione e fotografia in pace: ancora no.
- *Dalla 0.94.0* (§10.16): il piano va alla prima eco che arriva al confronto, non alla più vicina. Fino alla 0.98 la voce in cuffia non diceva i nomi nuovi delle compagnie; ora li dice.
- *Dalla 0.95.0* (§10.17): i caccia della NATO non sparano a una pratica creduta; i voli militari non sono fra le eco che un'arma prende per errore. Le armi a canna hanno la porta 1 *dalla 0.100.0* (la linea di tiro); le armi individuali (la «nuvola» della MG3) no.
- *Dalla 0.97.0* (§10.18): l'avversario in guerra (pacchetti, ricognizione armata) c'è dalla 0.98.0 (§10.19); i ricognitori e gli aerei d'ascolto del Patto più vicini al confine non ci sono, perché i loro tipi non ci sono; un radar non cambia posto durante il volo, solo fra un volo e l'altro.

## 10.11 Le armi della NATO: che cosa spara, quando, e come si evita che succeda

*Dalla 0.82.0 (nodo 82, regola `nato_082`). Riferimenti: dossier 30 (armi e ingaggio NATO, 1986); `engine/app/nato.*`,
`data/scenari/nato_fulda.toml`, `data/armi/`. Volume 2, capitolo E4, §E4.9; volume 3, capitolo 5. Lo schema qui sotto
è una **PROPOSTA DI GIOCO** costruita sui manuali pubblici dell'epoca: nessuna fonte lega i livelli d'allerta agli stati delle
armi. Non c'è nessun tasto nuovo: la mascherina e la scheda dei comandi sono quelle di prima.*

**La regola che conta.** Il gioco sta quasi sempre in pace, e in pace **nessuno vi spara se non attaccate**. Le batterie vi
inseguono e si preparano; i caccia vi identificano e vi scortano; il corto raggio è in caserma. Ma **chi è attaccato risponde
subito**: è l'autodifesa, e non la nega nessun ordine.

| | Pace | Allerta (tensione da «allerta» in su) | Guerra |
|---|---|---|---|
| SAM (I-HAWK, Patriot, Nike) | WEAPONS HOLD: inseguono, non lanciano | WEAPONS TIGHT: lanciano se avete attaccato, o se un caccia vi ha identificato | WEAPONS FREE |
| Corto raggio (Roland, Gepard, Chaparral, Vulcan, Stinger, Redeye) | in caserma: non c'è | in posizione; TIGHT, e devono vedervi | FREE |
| Caccia | identificano e scortano: mai il fuoco | solo a vista, dopo avervi identificato, 30–60 s dopo (il SOC) | fuoco, se non rispondete all'IFF |
| Armi di reparto delle colonne | mai | solo se attaccate | solo se attaccate |
| Autodifesa | **sempre** | sempre | sempre |

**Dopo una vostra bomba, in pace.** Il sito colpito (tutto ciò che sta entro 3 km dal colpo) è libero **subito**: se vi teneva
già, il missile parte nel giro di un secondo. Gli altri siti passano a WEAPONS TIGHT dopo **3–10 minuti** (dove cade lo dice il
seme della sortita), e da allora siete ostili per tutti. Fino alla 0.81 bastavano 20 secondi, per tutte le batterie insieme.
In allerta il ritardo è di 1–3 minuti, e dopo 2–10 minuti le armi sono libere. I caccia, in pace, non ricevono mai
l'autorizzazione dentro la missione: la decisione è politica e chiede ore.

**«Lo si segue e non si spara».** In WEAPONS TIGHT un aereo basso, veloce e non identificato che non attacca è un fatto da
riferire, non un bersaglio: lo dice il manuale americano del 1981. Il reparto che vi tiene lo dice alla rete, e nel debriefing
trovate chi era e perché non ha sparato. Per chi indaga è una traccia registrata in più.

**Che cosa c'è, e che cosa serve a ognuno per colpirvi.**

| Arma | Dove | Come vi scopre | Che cosa le serve fino all'impatto | Portata |
|---|---|---|---|---|
| Patriot | Giessen (pronta anche in pace), Hanau | il suo radar, in un settore di 90° | il radar che vi insegue: spento quello, il missile è perso | 3–70 km, 60 m–24 km |
| Nike Hercules | Lich (pronta anche in pace), Schöneck | radar HIPAR | il radar d'inseguimento; un missile alla volta | 9–140 km, sopra i 1000 m |
| I-HAWK | Reiterswiesen e gli altri siti | PAR, CWAR, il centro | l'illuminatore HPI | capitolo 6 |
| Roland 2 | Alsfeld | radar proprio | il radar o, di giorno, l'ottica | 0,5–6,3 km |
| Gepard | Homberg (Efze) | radar proprio | il radar di tiro: di notte e nelle nubi | 3,5 km |
| Chaparral | Schlüchtern | allarme del FAAR per radio, poi occhi o FLIR | il cercatore infrarosso | 0,5–6 km |
| Vulcan | Schlüchtern, Hünfeld | allarme del FAAR, poi occhi | l'occhio del tiratore: solo di giorno, col cielo libero | 1,2 km |
| Stinger | Rasdorf, Schlüchtern | allarme, poi occhi | il cercatore infrarosso; tocca o passa | 0,2–4 km |
| Redeye | Homberg (Efze) | occhi | il cercatore, **solo da dietro** | 0,6–3,5 km |
| Caccia: AIM-7 (o Sky Flash) | F-15, Phantom della RAF | radar di bordo | il radar del caccia che vi tiene | fino a 70 km in quota, meno di 30 in basso |
| Caccia: AIM-9L/M | tutti | — | il cercatore infrarosso | 0,5–18 km |
| Caccia: cannone | tutti | — | il muso su di voi, e vedervi | 900 m |

Le posizioni di guerra del corto raggio sono PROPOSTA DI GIOCO; le sedi sono quelle del 1986.

**Come si evita.**
- **Non attaccate vicino a chi vi tiene.** L'autodifesa vale entro 3 km dal colpo. Una bomba sul sito che vi sta illuminando è
  un missile in volo un secondo dopo.
- **I sensori, non la fortuna.** Nessuna arma ha una probabilità scontata contro di voi: vi colpisce chi vi vede. Il Gepard apre
  la traccia su un aereo normale a oltre 20 km, sul Prizrak di fronte a 7; il Roland a 11 invece di 23; il Patriot a 70 invece
  che a 150 (misure di prova, volume 2 §E4.7). Dentro quelle distanze siete un bersaglio come un altro.
- **Di fianco al radar, e bassi.** Vale quel che vale per gli altri radar (capitolo 6): il Nike sotto i 1000 m non lancia.
- **Di notte, a luci spente, senza postbruciatore.** Vulcan, Stinger, Redeye e le armi di reparto vogliono vedervi. La fiamma
  del postbruciatore vi fa vedere a chilometri, e uno Stinger che di fronte vi aggancia a 1,4 km, con la fiamma lo fa a 5.
- **Il vostro scarico è il punto debole.** I cercatori infrarossi vi agganciano da dietro quasi come un caccia qualunque (4 km
  lo Stinger), di fronte tre volte più vicino. Non date la coda a chi vi ha visto.
- **Le nubi** fermano occhi, ottiche, FLIR e cercatori infrarossi; non fermano i radar.
- **Non volate dritti dentro la portata di un cannone col radar.** Un Gepard su un bersaglio che non manovra mette a segno
  decine di colpi in un passaggio.
- **La Kh-58 fa tacere i radar.** Chi vede il lancio (un radar che tiene l'eco del missile, o chi ne vede la fiamma) lo dice, e
  dopo 4 secondi i radar entro 40 km tacciono per un minuto e mezzo (STIMA). I missili a comando in volo sono persi; il Roland,
  di giorno, continua con l'ottica.

**I caccia.** Hanno un **avvisatore radar**: se li agganciate col radar di bordo, o li illuminate per un R-27R, dopo due secondi
lo sanno, lo dicono al controllore («SPIKED») e virano per mettervi al traverso. Se vedono arrivare un missile (di giorno il
fumo entro 6 km, di notte la fiamma entro 12) rompono a 6 g. In pace non rispondono al fuoco finché non sparate **a loro**: da
quel momento la coppia è libera. Colpiti, cadono o rientrano danneggiati; un volo di linea danneggiato dichiara l'emergenza,
devia e atterra al campo più vicino.

**L'SPO-15** sente i radar nuovi che sono nella sua banda: il Patriot e il radar d'inseguimento del Nike. Non sente il Gepard
e il Roland (bande troppo alte o troppo basse), né il FAAR. **Fino alla 0.82 non c'era un avvisatore di lancio; dalla 0.83 c'è** (§10.12), e vede la fiamma d'un motore a
razzo dietro di voi. Dove non vede, un missile infrarosso non
avverte nessuno.

**Nel debriefing** ogni reparto che vi ha sparato ha la sua riga: chi, con che cosa, da che distanza, **con quale permesso**
(«autodifesa: il reparto è stato attaccato», «WEAPONS TIGHT: ostile, ha attaccato forze amiche», «WEAPONS FREE…») e com'è
finita. Nel registro degli eventi ci sono anche quelli che vi tenevano e non hanno sparato.

**Che cosa non c'è ancora.** Le contromisure ci sono dalla 0.83 (§10.12), le difese e le armi del Patto con la traiettoria
vera dalla 0.84 (§10.13), le regole e le conseguenze per un civile colpito per errore dalla 0.95 (§10.17). I pezzi del corto raggio non si
spostano durante il volo e non hanno ancora il danno a componenti; la Kh-58 non sente i radar dei reparti nuovi.

## 10.12 Le contromisure: quando servono, come si usano, e perché costano

*Dalla 0.83.0 (nodo 83, regola `contromisure_083`). Riferimenti: dossier 31 §6, 06 §6, 02 §4 e §7; `engine/app/contromisure.*`,
`data/sensori/contromisure.toml`. Volume 2, capitolo D4; volume 3, capitolo 7. C'è **un tasto nuovo**, `Bloc Maiusc`
(appendice A): è sulla mascherina e nella scheda dei comandi.*

**La regola che conta.** Ogni contromisura **salva l'aereo e brucia la negabilità**. Un bengala di notte si vede a trenta
chilometri; una nube di chaff è un'eco dove prima non c'era niente; il disturbatore dice a chi vi aggancia in che direzione
siete, e una stazione d'ascolto vicina lo riconosce. Tutto finisce fra le prove (§10.6) e il debriefing lo scrive. Si usano quando il missile è
in volo, non prima.

**Che cosa portate.** Le cartucce del carico (capitolo 9, §9.2): **PPR** di chaff e **PPI** di bengala, nei lanciatori a filo
del dorso; un **disturbatore** interno della classe Gardeniya, spento di serie; un **avvisatore di lancio** infrarosso sul
dorso, della classe Mak-UL. Non c'è un disturbatore infrarosso: nel 1986 gli aerei tattici sovietici non lo avevano.

**L'avvisatore di lancio.** Vede la **fiamma d'un motore a razzo** dietro di voi, entro 9 km: la spia **PUSK** sul pannello
GUERRA EL. (`F9`) lampeggia, si accende PERICOLO, la voce dice «LANCIO» e il registro dice da dove: in coda, a destra, a
sinistra. **Non vede**: un lancio davanti a voi o sotto la pancia; un missile col motore già spento (un Sidewinder lanciato
da lontano arriva muto: il motore brucia cinque secondi); un cannone. Si accende anche per il bengala d'un altro aereo: è
un falso allarme, e il debriefing lo conta a parte. Portata e campo sono STIMA.

**I bengala.** Un cercatore infrarosso guarda il punto più caldo nel suo campo, che è stretto. Il bengala lo porta via se
**pesa più di voi e si stacca da voi**. Ne viene tutto il resto:

- **di fianco** funziona: il bengala resta indietro, il missile lo segue e voi uscite dal campo;
- **in coda e di fronte** il bengala resta sulla linea fra il missile e voi: **bisogna virare** mentre lo si lancia;
- **col postbruciatore acceso** valete più del bengala: prima si toglie il postbruciatore, poi si lancia;
- **nell'ultimo mezzo secondo** è tardi: il missile non ha più tempo d'andarsene. **Prima che il missile parta** è presto:
  il bengala brucia tre secondi e mezzo;
- contro l'**AIM-9M** degli F-15 di Bitburg serve una volta su cinque per bengala: lanciatene tanti. Contro AIM-9L, Stinger,
  Chaparral e Redeye serve quasi sempre.

Dal dorso, in volo livellato, il bengala sale e si spegne in aria. Lanciato **basso mentre scendete o siete inclinati**
arriva a terra acceso, e se sotto c'è erba o bosco e non piove è un incendio: un'altra prova.

**Il chaff.** Inganna i radar che guardano **in distanza** e non quelli che filtrano **in Doppler**: la nube si ferma
nell'aria in tre decimi di secondo, e per un radar Doppler una cosa ferma non c'è. Serve contro il **Nike Hercules** e contro
il radar degli **F-4F**; non serve contro l'I-HAWK, il Patriot, il Roland, il Gepard, gli F-15. La nube resta in aria per
minuti e va col vento.

**Il disturbatore.** Selettore **DISTURBO** sul pannello GUERRA EL. (`F9`): SPE, ATT (si scalda in un minuto e non emette),
ING. In ING **emette solo quando un radar in banda X vi aggancia**, e gli rompe l'aggancio per qualche secondo, a tratti:
non vi nasconde. La spia **DIST.** è verde quando è pronto, rossa quando emette. Contro chi serve:

- lo **Sky Flash** dei Phantom di Wildenrath: sì, senza l'aggancio il missile non ha più l'eco;
- il radar degli **F-4F**: sì; quello degli **F-15** resiste di più;
- l'**I-HAWK**, l'**AIM-7**, il **Nike**: **no**. Puntano la sorgente del disturbo, che è un bersaglio migliore di voi.
  Spegnerlo mentre l'aggancio è rotto li lascia senza niente per qualche secondo: è l'unico uso contro di loro;
- **Patriot, Roland, Gepard**: lavorano fuori dalla sua banda, non li sente.

**I programmi.** Sul pannello CONTROMISURE (`F8`): **SALVA** dice quante cartucce per salva (1, 2, 4, 8); **PROGR.** quante
salve: 1 una; 2 due a due secondi; 3 quattro, una al secondo; 4 otto, due al secondo. **LANCIO**, o `Bloc Maiusc`, fa
partire il programma con chaff e bengala insieme. I tasti 3 e 4 sulla manetta lanciano una salva di soli bengala o di solo
chaff, subito. In **PROGR. 4** i bengala partono da sé all'avviso di lancio. A terra i lanciatori sono bloccati.

| Minaccia | Bengala | Chaff | Disturbatore |
|---|---|---|---|
| AIM-9L, Stinger, Chaparral | sì di fianco; in coda e di fronte virando; non col postbruciatore | — | — |
| AIM-9M | una volta su cinque | — | — |
| Redeye (solo da dietro) | sì | — | — |
| AIM-7 degli F-15 | — | no | no: punta il disturbo |
| Sky Flash | — | no | **sì** |
| I-HAWK | — | no | no: punta il disturbo |
| Nike Hercules | — | **sì** | no |
| Patriot, Roland, Gepard | — | no | no: fuori banda |

**I caccia fanno lo stesso.** Un caccia NATO che vede arrivare un vostro missile lancia bengala e chaff: i bengala portano
via gli R-73 e gli R-60M come i vostri portano via i Sidewinder, e l'IRST agganciato può restare sul bengala. Contro
l'R-27R e il vostro radar, che è Doppler, il loro chaff non serve.

**Nel debriefing.** Una riga dice quante cartucce avete lanciato, se un missile ha seguito un bengala («è quello che ha
salvato l'aereo»), quanto ha emesso il disturbatore e quanti agganci ha rotto, gli avvisi di lancio, gli incendi, e **il
costo**: chi ha visto che cosa. Nel registro degli eventi c'è ogni fatto con la sua ora.

**Dalla 0.82.1, cambiato qui.** Un missile a motore spento che scende sotto Mach 1 non guida più: un Sidewinder lanciato in
coda da troppo lontano si spegne da solo, e le zone di lancio dei vostri missili ne tengono conto. E lo scoppio d'una
testata piccola a pochi metri non «rompe» più l'aereo col solo soffio: lo fanno le schegge, quando lo fanno.

**Che cosa non c'è ancora.** Le difese e gli aerei del Patto non lanciano contromisure loro (non è stato fatto nel nodo
84); un bengala che impedisca
l'aggancio prima del lancio (lo rompe solo in volo); le batterie che cambiano bersaglio se disturbate; i falsi allarmi
dell'avvisatore dal Sole e dagli incendi; i caccia che lanciano chaff al solo aggancio.

## 10.13 Le difese amiche: come si resta protetti e come si perde la protezione

*Dalla 0.84.0 (nodo 84, regola `patto_084`). Riferimenti: dossier 32 (difese e armi di URSS e RDT nel 1986), 13 §8, 26;
`engine/app/patto.*`, `volo_patto.cpp`, `data/scenari/patto_fulda.toml`, `data/armi/`. Volume 2, capitolo E4, §E4.10; volume 3,
capitolo 5. La catena qui sotto è una **PROPOSTA DI GIOCO** costruita sui fatti del dossier 32: le regole scritte sovietiche
non sono state trovate. **Non c'è nessun tasto nuovo**: l'appendice A, la mascherina e la scheda dei comandi sono quelle di
prima. **Non c'è nessuna spia nuova in cabina**: gli avvisi passano per il registro, per la voce e per l'avvisatore di lancio
che c'è già.*

**La regola che conta.** Le difese dell'est sono amiche, e vi vedono meglio di quelle della NATO: la Sosna sta a 7 km dal Kub
di Ohrdruf e a 13 km dall'S-75 della RDT di Seebergen, sotto un radar metrico (dossier 32 §2.1). Nessuno di loro vuole
abbattervi; può succedere **per errore**. Quel che vi protegge non è la bassa firma: è **il piano della sortita**. Dentro il
piano nessuno spara, in pace, in crisi e in guerra. Fuori dal piano siete una traccia ignota, e che cosa vi succede dipende
dalla tensione e da chi vi sta guardando.

**Il piano della sortita.** Siete «oggetto pianificato» quando valgono tutte e due le cose:

- **siete nel posto giusto:** dentro un **corridoio** della missione, o su una **via sicura** (S-1 OVEST, S-2 SUD, S-3 NORD,
  sotto i 2000 m), o nella **zona della base**, cioè entro 20 km dalla Sosna e non più di 3000 m sopra il campo (STIMA): è la
  zona che copre il decollo e l'atterraggio, korobochka compresa. *Dalla 0.88.3*: prima erano 12 km, e la terza e la quarta
  virata del circuito (15 e 13 km dalla base) ne restavano fuori;
- **siete nell'ora giusta:** dentro la **finestra oraria**, che finisce mezz'ora dopo la fine prevista del piano di volo. La
  finestra vale per i corridoi della missione e per la zona della base. **Le vie sicure valgono a qualunque ora**, sotto la
  loro quota, come dal nodo 57: la difesa le conosce sempre.

Corridoi e vie sicure sono sulle carte, a tratteggio blu (capitolo 12, §12.1.1). **Scaduta la finestra il corridoio e la zona
della base non valgono più**: chi rientra tardi è fuori dal piano, a meno che non sia su una via sicura.

**Riconosciuti.** Fuori dal piano c'è una seconda protezione: essere **riconosciuti**. Lo siete per mezz'ora dopo che vi hanno
accettato il **codice** (capitolo 12, §12.1.1), o dopo che la terra, vedendovi rispondere ai segnali e seguire il caccia, ha trovato chi sa della sortita (più sotto; fino alla 0.84.0 bastava che un caccia capisse il vostro rollio d'ala). Un
riconosciuto è trattato come un oggetto pianificato: nessuno spara. Con la 0.84 il codice lo chiedono a chi è fuori dal piano;
prima lo chiedevano a chi era fuori dal corridoio.

**L'IFF: chi sente il Parol' e chi no.** Il Prizrak porta solo il Parol' (`F9`, col codice del giorno). Nel 1986 a est ci sono
due IFF che non si parlano: il Parol', nuovo, e il Kremniy, vecchio. Chi interroga col Parol' e riceve la risposta giusta **non
lancia, a qualsiasi tensione**: la risposta blocca il lancio. Chi interroga col Kremniy non vi sente: per lui siete muti, anche
con l'IFF acceso. Chi non ha un interrogatore non chiede niente.

| | Chi | Che cosa vuol dire per voi |
|---|---|---|
| **Sente il Parol'** | i Buk della 18ª brigata; le squadre Igla-1 che hanno l'apparato | con l'IFF acceso e il codice giusto non vi lanciano mai |
| **Interroga col Kremniy** | gli S-75 della RDT, i Kub, gli Osa, il Krug, gli Strela-10, le Shilka sovietiche, i MiG-23 e i MiG-21 | l'IFF non vi serve: conta solo il piano |
| **Non interroga** | le Shilka della RDT, le ZU-23-2, gli Strela-2M e gli Strela-3, la squadra Igla-1 senza apparato | decidono a vista |

Che il Buk interroghi col Parol' è una PROPOSTA: nessuna fonte aperta nomina il suo interrogatore. Anche i MiG-29 lo sentono,
ma nel gioco nessun sito d'allarme li ha ancora.

**L'IFF costa.** Chi vi tiene e ha un interrogatore vi interroga ogni 20 secondi, fino a 80 km (STIMA). Ogni vostra risposta
è un'emissione: se siete a meno di 150 km dal confine la NATO la conta, ed è una prova (§10.6). Acceso a est vi protegge dai
Buk; va spento prima del confine, come dice la lista.

**La RDT non sa niente.** I battaglioni S-75 della RDT vedono una traccia che non risponde. Dopo 20–60 secondi la compagnia
chiede a **Wünsdorf**, il posto comando sovietico, passando per i suoi posti comando (GGS-51 a Sprötau, GS-31). Wünsdorf
risponde dopo 2–5 minuti in pace, la metà in crisi. Se quel giorno c'è un'esercitazione ogni risposta tarda tre volte tanto.
Sono tutte STIME. Che cosa risponde:

| Voi siete | Tensione | Wünsdorf risponde |
|---|---|---|
| nel piano, o riconosciuti | qualunque | «oggetto proprio, non ingaggiare» |
| fuori dal piano | pace | «traccia non pianificata, non ingaggiare: l'identificano i caccia» |
| fuori dal piano | crisi | «traccia ignota, fuoco autorizzato» |

Dopo una risposta la RDT non richiede per dieci minuti. Voi non sentite niente di tutto questo: lo leggete nel debriefing.
In guerra la RDT non chiede più: spara sugli ignoti fuori dal piano.

**Che cosa cambia con la tensione, fuori dal piano.**

| | Pace | Crisi (tensione da «allerta» in su) | Guerra |
|---|---|---|---|
| S-75 della RDT | il fuoco solo con l'ordine di Wünsdorf, che arriva solo dopo i caccia | aspettano l'ordine di Wünsdorf (sopra) | fuoco sugli ignoti |
| Buk, Kub, Osa, Krug | in caserma, tranne una batteria Kub a Ohrdruf, che fa come gli S-75 | in campo; i sovietici aspettano l'ordine della divisione, 1–3 minuti da quando siete una traccia ignota; quelli della RDT l'ordine di Wünsdorf | fuoco sugli ignoti |
| Armi a vista (Strela-10, Shilka, spalleggiabili, ZU-23-2) | chiuse nei parchi: non ci sono | in posizione; decidono da sé, una volta su cinque rispetto alla guerra (le ZU-23-2 ci sono solo in guerra) | decidono da sé |
| Caccia | identificano, segnali, razzi, raffica; poi l'ordine | lo stesso | lo stesso; l'ordine lo dà il posto di guida |

In pace sono in posizione soltanto tre reparti: gli S-75 di Seebergen e di Blankenburg e la batteria Kub di Ohrdruf. Il
livello vale per tutto il volo: chi è in caserma al decollo ci resta.

**Il caccia mandato a vedere, e i segnali** (*dalla 0.84.1; fino alla 0.84.0 c'era il «rollio d'ala»*). Fuori dal piano e non
riconosciuti, per i nostri siete una pratica aperta: decolla la coppia di turno, MiG-23 da Köthen o MiG-21 da Holzdorf
(capitolo 12, §12.1.5). La guida da terra la porta su di voi. Quello che succede da lì in poi, gesto per gesto, è al capitolo
12, §12.1.1, «Se vi intercettano», e sulla scheda dell'appendice C. In breve:

- **Arriva da dietro**, il capo si mette a sinistra, un po' sopra e davanti, a 300 m; il gregario sopra e dietro. Stringe, vi
  identifica, chiede a terra che cosa fare: la risposta arriva in 1–3 minuti.
- **Poi vi fa la serie 1**: davanti a sinistra, dondola le ali, di notte con le luci. **Dondolate le ali e seguitelo.** Finché
  lo seguite nessuno spara, e la terra cerca chi sa: dentro la finestra della sortita, in pace, in 1–3 minuti lo trova, il
  caccia si stacca in salita (serie 2, «puoi proseguire») e per mezz'ora siete riconosciuti per tutta la catena.
- **Il dondolio da solo non vale più niente.** Non vuol dire «sono dei vostri»: vuol dire «capito, eseguo», e chi non esegue
  ha dato una risposta falsa. Non c'è più il «sette volte su dieci», né i 3 km: il caccia deve **vedervi**, di giorno entro un
  chilometro, di notte solo se avete le luci accese.
- **Fuori dalla finestra, in esercitazione o in crisi** la terra non trova nessuno, e l'ordine è portarvi a terra: vi guida
  a Köthen o a Holzdorf e sopra la pista abbassa il carrello (serie 3).
- **Se non lo seguite:** una **raffica di cannone davanti al muso**; dopo 30–60 secondi una **seconda**; dopo altri 30–60
  secondi l'**ordine di fuoco**. Da lì il caccia usa le **armi vere**: gli R-60M e il cannone GSh-23L il MiG-23, gli R-13M e
  il cannone il MiG-21. I razzi sono rimasti agli elicotteri.
- **Di notte a luci spente** il caccia vi trova lo stesso col radar e col faro (§10.3), ma i vostri gesti non li vede; e una
  volta su tre la sua raffica non ha traccianti, e non la vedete voi.
- **Con l'ordine dei caccia, in pace, arriva anche quello dei SAM:** i reparti in servizio che vi tengono possono lanciare.
  Nel debriefing: «ordine di Wünsdorf: … non ha obbedito ai segnali dei caccia».

Il codice giusto, anche in ritardo, richiama i caccia. I MiG-23 e i MiG-21 interrogano col Kremniy: il Parol' non li ferma.

**Le armi a vista sopra le colonne, in crisi e in guerra.** È il rischio più grosso. Strela-2M, Strela-3, Shilka e ZU-23-2
non hanno modo di chiedervi chi siete, o chiedono in una lingua che non parlate. Se vi vedono fuori dal piano, **decidono da
sé se aprire il fuoco**. La decisione è una sola per incontro; chi vi perde per più d'un minuto, al passaggio dopo decide di
nuovo. Le probabilità sono PROPOSTA DI GIOCO (dossier 32 §8.5):

| Arma | In guerra, di giorno | In guerra, di notte |
|---|---|---|
| Strela-2M, Strela-3 | 0,5 | 0,15 |
| Shilka della RDT (senza interrogatore) | 0,4 | 0,4 |
| ZU-23-2 | 0,4 | 0,1 |
| Strela-10 | 0,25 | 0,1 |
| Shilka sovietica | 0,2 | 0,2 |
| Igla-1 | 0,2 | 0,05 |

In crisi tutte si dividono per 5. La probabilità riguarda **soltanto la decisione di sparare**. Se poi vi colpiscono lo
decidono la traiettoria e i sensori, come per le armi della NATO: nessun colpo è estratto a sorte. In crisi e in guerra **ogni
colonna del Patto** porta uno Strela-2M e una Shilka sul primo mezzo. Quando una di queste armi decide di sparare, il registro
scrive «A TERRA CI HANNO PRESI PER NEMICI».

**Che cosa c'è, e dove.**

| Arma | Di chi, dove | Come vi scopre e vi tiene |
|---|---|---|
| S-75M Volkhov | RDT, FRR-51: Seebergen, Blankenburg, Remda, Dietersdorf | radar metrico P-18, poi il radar di tiro |
| Buk-M1 | URSS, 18ª brigata: Gotha-Trügleben, Bad Langensalza, Meiningen, Mühlhausen | i suoi radar; il missile è guidato finché il radar di tiro vi tiene |
| Kub-M3 | URSS: Ohrdruf (due batterie), Weimar, Naumburg; RDT: Erfurt | radar P-40 e radar di tiro; come il Buk |
| Osa-AKM | URSS, Halle | radar proprio |
| Krug-M1 | RDT, Hohenmölsen | radar P-40 e radar di tiro |
| Strela-10M2 | URSS, Ohrdruf | allarme per radio dal radar del reggimento, poi occhi; cercatore infrarosso |
| Shilka | URSS a Ohrdruf e sulle colonne; RDT a Erfurt | radar proprio: di notte come di giorno |
| Igla-1, Strela-3, Strela-2M | squadre a Ohrdruf, Meiningen, Eisenach, Erfurt; sulle colonne | occhi, poi il cercatore infrarosso |
| ZU-23-2 | RDT, accanto agli S-75 di Seebergen; solo in guerra | occhi: solo di giorno |

Le sedi sono quelle del 1986 dove la fonte le dà (per i Buk la disposizione è del 1988, [B]); le posizioni del corto raggio sono
PROPOSTA DI GIOCO. Le nubi fermano occhi e cercatori infrarossi, non i radar. Velocità e tempi di volo misurati nel gioco sono
nel volume 2, §E4.10.5.

**Il rientro e l'atterraggio.** Al rientro si arriva tardi e da dove capita: è lì che si esce dal piano senza accorgersene.

- **Rientrate nel corridoio prima di tornare a portata dei nostri.** Oltre il confine, sul bersaglio, siete fuori dal piano,
  ma lì nessun'arma del Patto arriva. Conta dove siete quando rientrate sotto i loro radar.
- **Guardate l'orologio.** La finestra finisce mezz'ora dopo la fine prevista del piano. Un giro largo, un'attesa, e il
  corridoio e la zona della base non vi coprono più.
- **Se siete in ritardo, rientrate per una via sicura**, sotto i 2000 m: vale a qualunque ora, anche a radio muta.
- **Se siete in ritardo o fuori rotta, fatevi riconoscere:** rispondete al codice quando lo chiedono (`D`). Accettato il
  codice avete mezz'ora.
- **L'ultimo tratto dentro la zona della base:** entro 20 km dalla Sosna e sotto i 3000 m sul campo siete nel piano anche
  fuori dal corridoio, se la finestra non è scaduta. Ci sta tutta la korobochka della guida: i punti delle virate arrivano
  a 15 km, e le virate vere, anche girate a 600 km/h sul punto, a 18 km. Attenti a chi arriva alla terza virata dalla
  parte opposta (da sud, con la pista per 60°) e deve girare quasi su se stesso: a 450 km/h si arriva a 17–18 km,
  a 500 km/h a quasi 21, a 600 a più di 23, fuori dalla zona. Rallentate prima, o entrate nel circuito dal suo verso.

**IFF PERICOLO.** La leva PERICOLO (capitolo 9, §9.16.7) fa rispondere il Parol' come aereo in emergenza, con qualunque codice.
Chi lo sente non spara, e Wünsdorf avvia il soccorso: lo trovate nel registro. Vale per chi sente il Parol': un S-75 della RDT
o uno Strela-2M non ne sanno niente. E il soccorso avviato è una prova, dalla parte del Patto.

**Il piano spento per ordine** (*dalla 0.89.0*, regola `firma_089`; capitolo 12, §12.1.10). Un ordine può spegnere il piano
apposta, fra un punto d'ingresso e uno d'uscita: è «Bersaglio di controllo» (§12.2.3), la prova della vostra difesa. Lì in mezzo
corridoio, finestra, zona della base e vie sicure non valgono: siete un ignoto per tutti, la terra vi chiede il codice, e la
catena va avanti come qui sopra, fino al fuoco. Vi salvano soltanto il codice accettato o il riconoscimento, che fermano tutti
per mezz'ora; il Parol' e l'IFF PERICOLO fermano solo chi li sente, cioè i Buk. Nel debriefing, se vi hanno sparato, la riga
del fuoco amico dice «piano spento per ordine» al posto di «fuori dal corridoio; fuori dalla finestra oraria».

**Se vi sparano lo stesso.** Vale quel che vale contro la NATO (§10.11, §10.12). L'SPO-15 sente i loro radar. L'avvisatore di
lancio vede anche le fiamme dei missili dei nostri. I bengala ingannano uno Strela-2M come un Redeye. Schegge, soffio e colpi
diretti fanno gli stessi danni. Sul registro compaiono «LANCIO … DA …», «FUOCO DA …», «COLPITI DAI NOSTRI», e alla fine, se
va male, «ABBATTUTO DAI NOSTRI».

**Consigli pratici.**
1. Volate il piano: è quello che vi protegge da tutti, a qualsiasi tensione.
2. Al decollo e all'atterraggio non allargatevi oltre i 20 km dalla base fuori dal corridoio (fino alla 0.88.2: 12 km).
3. Con la tensione alta non sorvolate le colonne amiche fuori dal corridoio.
4. Se un caccia dei nostri vi si mette davanti a sinistra e dondola le ali, dondolate le vostre **e seguitelo**: è il tempo
   che serve alla terra per trovare chi sa. Di notte accendete prima le luci.
5. Di notte, a luci spente, i vostri gesti non li vede nessuno; e non virate via mentre vi fa il segnale: lo legge come una fuga.
6. L'IFF acceso col codice giusto ferma i Buk e nessun altro dei reparti grossi, e ogni risposta si paga.
7. Se rientrate tardi, prendete una via sicura sotto i 2000 m, o rispondete al codice: sono le due cose che vi rimettono a
   posto con tutti.

**Contro la NATO.** Le stesse difese guardano anche un aereo della NATO che passa il confine: in pace lo tengono e nessuno
spara (la RDT chiede, Wünsdorf nega); in guerra i SAM lo ingaggiano. Nel registro: «DIFESE DEL PATTO: ABBATTUTO …» o
«COLPITO …». Un aereo della NATO colpito a est è una prova per la NATO.

**Nel debriefing.** Se i nostri hanno sparato, in testa alle osservazioni c'è la riga «**Fuoco amico:** la protezione non ha
funzionato. **Che cosa è mancato:** …», e poi una riga per ogni reparto che ha sparato, col perché (capitolo 12, §12.5). Chi
ha sparato su un aereo che non conosceva lascia una prova, dalla parte del Patto; i rottami d'un aereo abbattuto in casa ne
lasciano una più grave.

**Che cosa non c'è ancora.** I Mi-24 di confine con le armi vere: restano gli elicotteri di prima, che identificano. (I caccia
del Patto contro un intruso NATO ci sono dalla 0.84.1: lo identificano, fanno i segnali e, in guerra, con l'ordine sparano.) Un sito d'allarme di MiG-29. Gli R-24 e gli R-3S. (Il
disturbo amico c'è dalla 0.101.0, col teatro in guerra aperta: §10.20.) Il livello che cambia durante il volo. I modelli dei pezzi nuovi: il Kub e gli spalleggiabili non si
vedono, Buk e S-75 usano il modello del lanciatore Krug. Le scorte in comune fra le difese che guardano voi e quelle che
guardano l'intruso (*dalla 0.98.0* ci sono, §10.19). Le regole e le conseguenze per un civile colpito (*dalla 0.95.0* ci sono, §10.17).

## 10.14 Quanto bene lavorano: la qualità dell'avversario

*Nodo 92, versione 0.92.0 (regola `qualita_092`). I livelli e le parti delle forbici sono **PROPOSTA DI GIOCO** (`data/scenari/qualita.toml`); le forbici sono le STIME e i dati di questo capitolo, invariati. Come si sceglie nel capitolo 12, §12.1.11; l'elenco completo, con file e valori, nel volume 2, capitolo E4, §E4.12.*

Tutti i tempi di questo capitolo che hanno una forbice (un minimo e un massimo) cadono, a ogni volo, in un punto della forbice deciso dal seme. **La qualità dell'avversario sceglie in quale parte**: di linea tutta, come fino alla 0.91; da esperto la metà più rapida, da scelto il terzo più rapido; in addestramento il terzo più lento. Non allarga mai la forbice. La qualità della NATO la scegliete voi sulla scheda degli ordini; quella dei nostri la dà il foglio della missione, e oggi è di linea in tutti gli ordini del gioco.

| Dove (in questo capitolo) | Che cosa si sposta | La forbice, com'era e com'è |
|---|---|---|
| Il quadro e i centri (§10.2) | il confronto col piano del centro militare: quando la vostra traccia diventa «sconosciuta» | 1–3 minuti (STIMA) |
| | l'attenzione del controllore civile: quanto spesso fa caso a un'eco senza risposta | fra 0,5 volte al minuto a settore scarico e 0,1 a settore carico (STIMA): la qualità sposta il carico che sente; il salto per un jet che taglia le rotte resta |
| | la chiamata del controllore ai militari | 2–10 minuti (STIMA) |
| | il militare che vi chiama su 121,5 | 3–8 minuti dopo l'avviso (STIMA) |
| I caccia d'allarme (§10.3) | l'ordine di decollo della coppia NATO | 1–2 minuti (STIMA), la metà con la tensione da crisi, come prima |
| | per i caccia dei nostri: l'ordine di decollo; il permesso a terra dopo «è vicino, non risponde»; gli avvisi, razzi e raffica; la decisione dopo «mi segue» | 1–3 minuti; 1–3 minuti; 30–60 s fra l'uno e l'altro; 1–3 minuti, il doppio se non avete risposto (STIMA) |
| La difesa a terra (§10.4, §10.11) | lo schema NATO dopo un attacco: gli altri siti a WEAPONS TIGHT, le armi libere, l'allarme alle squadre del corto raggio, l'autorizzazione del caccia | i ritardi del §10.11 |
| | la reazione d'un pezzo, da quando vi tiene al primo colpo | quella di ogni sistema: un Roland 8–10 s, un Gepard 6–10, un Patriot 15–25 |
| Le difese amiche (§10.13) | la catena: la RDT che chiede, Wünsdorf che risponde, l'ordine della divisione in crisi; la reazione dei pezzi | i tempi del §10.13; la notte d'esercitazione resta tre volte più lenta, sopra |

**Che cosa resta uguale a ogni livello.** Chi vi vede, quando e da dove: portate, firma, linea di vista e occhi sono gli stessi. I missili e i proietti, una volta partiti, volano uguali. Le probabilità che hanno un valore solo restano quello: l'eco sbagliata dell'I-HAWK, le tracce fuse o scambiate, il controllore che avvisa e chiama, i segnali visti e capiti, il fuoco a vista delle armi dei nostri, il radar che tace davanti all'antiradar. La batteria I-HAWK della missione lavora uguale. Quanti reparti ci sono e dove, e le regole d'ingaggio: li decide la situazione, non la qualità.

**Che cosa vuol dire per voi.** Contro un avversario scelto il margine fra «mi ha visto» e «mi spara» si accorcia, e la coppia d'allarme si alza prima: le stesse cose del capitolo vanno fatte un po' prima. Contro uno in addestramento c'è più tempo, ma vi vedono uguale. Le regole del voto non cambiano: cambia il coefficiente della sortita (capitolo 12, §12.1.7).

## 10.15 Che cosa cambia nelle difese e nel cielo, gradino per gradino

*Nodo 93, versione 0.93.0 (regola `zona_093`). La zona delle operazioni e il cielo civile per gradino sono **PROPOSTA DI GIOCO** e finzione dichiarata (`data/missioni/*.toml`, `data/scenari/zona_operazioni.toml`, `data/traffico_aereo/cielo_gradini.toml`); le Alarmrotten in pace vengono dai fatti del dossier 30 §1.2 n. 1 [A] e del dossier 23 §3.8 e §4.6 (`data/traffico_aereo/militari.toml`). Come si vola la zona nel capitolo 12, §12.1.12; i numeri nel volume 2, capitolo E5, §E5.3.18, e capitolo E4, §E4.13.*

Il gradino (capitolo 12, §12.1.6) dice a che livello stanno le difese. Dalla 0.93.0 cambia, col gradino, anche **chi vola nel cielo civile**; in guerra limitata le armi delle due parti dipendono **da dove siete**; e in pace le coppie d'allarme della Luftwaffe restano a terra.

| | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| **Armi della NATO** (§10.11) | pace | allerta | **dentro la zona** guerra, **fuori** allerta | guerra |
| **I nostri** (§10.13) | pace: il fuoco lo ordina Wünsdorf | crisi | **dentro la zona** guerra, **fuori** crisi | guerra |
| **Il cielo civile** (sotto) | quello di sempre | meno charter e aviazione generale; le aerovie basse vicino al confine chiuse | chiuso sopra la zona e 10 km attorno; fuori vola una parte | quello di sempre per la sortita; dopo, chiuso |
| **Le coppie d'allarme NATO** (§10.3) | non la Luftwaffe, per una traccia sopra la RFT | chiunque | chiunque | chiunque |

**La zona, per le difese.** Dentro la zona delle operazioni i SAM della NATO, l'I-HAWK della batteria e il corto raggio sono in WEAPONS FREE, e i caccia sparano a chi non risponde al Mode 4; fuori valgono le regole dell'allerta del §10.11, e nel debriefing il permesso porta davanti «fuori dalla zona, allerta: ». Le armi di reparto delle colonne sparano solo se attaccate, dentro e fuori. Per i nostri, fuori dal piano della sortita, dentro è guerra (fuoco sugli ignoti dopo l'interrogazione, armi a vista con la probabilità piena) e fuori è crisi (l'ordine della divisione o di Wünsdorf, armi a vista con la probabilità divisa per 5); dentro il piano nessuno spara. Decide dove sta il bersaglio, non il reparto. L'autodifesa viene sempre prima. Il corto raggio è in posizione dappertutto dal decollo, e l'allarme alle sue squadre ha i ritardi dell'allerta anche dentro la zona.

**Il cielo civile.** Il calendario del giorno si genera come sempre dal seme, con le stesse estrazioni; poi il gradino **toglie chi non vola**. Chi resta in aria non cambia d'un bit: stesso piano, stessi orari, stessa radio. Chi resta a terra ci resta per tutto il giorno, con tutti i voli che quell'aereo avrebbe fatto dopo: l'aereo è fermo dov'è. Si decide aereo per aereo, con un'estrazione sua. I voli militari non cambiano col gradino. Tutti i numeri sono PROPOSTA DI GIOCO.

- **In guerra fredda** il cielo di sempre (§10.8).
- **In crisi** le aerovie occidentali a ridosso del confine: chi è in crociera a meno di 30 km dalla linea, più basso di FL245, sale a FL245 se il suo tipo ci arriva con una salita da linea; se no resta a terra. Le salite e le discese degli aeroporti vicini restano. Dei charter il 30 % resta a terra, dell'aviazione generale il 75 %. I corridoi di Berlino restano aperti, e i voli del Patto non cambiano. Il 17 ottobre 1986, col seme di serie, volano 746 civili su 771, e 25 restano a terra. Nessuno è alzato: le sole linee in crociera sotto FL245 vicino al confine sono le regionali, fra FL160 e FL210, con tipi che a FL245 non arrivano, e restano a terra.
- **In guerra limitata** chi passerebbe dentro la zona delle operazioni, o a meno di 10 km dal bordo, resta a terra: anche il corridoio sud di Berlino, che passa da Fulda e da Mansbach. Charter e aviazione generale a terra. Della linea, del cargo e della posta occidentali fuori dalla zona vola il 35 %. I corridoi che non toccano la zona restano aperti, e i voli del Patto fuori dalla zona non cambiano. Lo stesso giorno, con la zona del settore di Fulda, volano 65 civili su 771: 706 a terra, 302 perché passavano dalla zona, 42 nei corridoi. Senza zona, il cielo del gradino senza le chiusure per luogo.
- **In guerra convenzionale** la sortita è la prima ora delle operazioni, e vola col cielo di sempre; dopo, col teatro in guerra aperta, il cielo è chiuso, come dalla 0.55 (§10.8). *Dalla 0.98.0* il cielo chiuso è un cielo di guerra: solo le missioni di guerra, niente civili (§10.19).

Che cosa vuol dire per voi. In crisi il cielo è quasi quello di sempre. In guerra limitata, sopra la zona, **non c'è nessuno fra cui nascondersi** e nessun testimone civile: ogni eco è un militare, o siete voi. Fuori dalla zona vola circa un aereo di linea su tre.

**Le coppie d'allarme della Luftwaffe in pace.** Fino al 3 ottobre 1990 la polizia dell'aria sopra la Germania Federale, in pace, era delle tre potenze; le *Alarmrotten* della Luftwaffe, a Neuburg e a Wittmund, si alzavano solo in spazio aereo internazionale (volume 3, capitolo 5). Nel teatro del gioco di spazio aereo internazionale non ce n'è: dalla 0.93.0, quando lo schema NATO è in pace (guerra fredda e tensione sotto 1), **NEUBURG e WITTMUND non decollano mai per una traccia**. Decolla la base alleata più pronta: Bitburg al posto di Neuburg, Soesterberg al posto di Wittmund. Dall'allerta in su comandano le autorità alleate, e la coppia può essere di chiunque, come prima. Fino alla 0.92 le due coppie tedesche decollavano anche in pace, se erano le più pronte.

## 10.16 I segni del civile e i voli anonimi

*Nodo 94, versione 0.94.0 (regola `civili_094`). Riferimenti: `docs/10` §4.2 e §4.5; dossier 36 §3.3 e §3.4; dossier 23 §6.1 e §6.13; i dati in `data/traffico_aereo/nomi_inventati.toml` e `segni_civili.toml`. I numeri nel volume 2: capitolo E4, §E4.14 (i segni per il Patto e i nomi); capitolo E5, §E5.3.19 (il rapporto, il briefing, il debriefing); capitolo C5, §C5.3.10 (il radar meteo sull'SPO-15). Nessun tasto nuovo.*

Il cielo pieno (§10.8) non cambia: stessi voli, stessi orari. Cambiano i nomi delle compagnie, che cosa dice di voi chi guarda, e che cosa ne sapete prima e dopo.

**I nomi sono inventati.** Le compagnie del traffico civile si mostrano con nomi inventati, in stile d'epoca: BLUE MERIDIAN, KINGSWAY, RHEINSTERN, NORDKAP, PEGNITZ, ELBFALKE, HABICHT, AIR LUTECE, ZARNITSA, TRANSFRACHT, SPREEFLUG. Il numero del volo resta: BLUE MERIDIAN 630. I nomi nuovi stanno nella striscia della radio, nel goniometro, nel registro di bordo, negli eventi e nel sommario del debriefing, nelle prove, nel verbale e nelle etichette del replay. Aerovie, quote, tipi e orari restano quelli ricostruiti. AEROCLUB e i nominativi militari restano come sono; il trasporto militare sovietico, che in radio si chiamava come la compagnia di bandiera, si mostra ZARNITSA come tutti i testi. Anche la voce in cuffia dice i nomi nuovi, nella lingua del canale (fino alla 0.98.0 li saltava e diceva solo il numero). I nastri di prima della 0.94.0 mostrano i nomi d'allora. Le corrispondenze sono nel volume 2, §E4.14; il perché nel volume 3, capitolo 6.

**Accanto a un volo del corridoio restate ignoti.** Per un radar militare dell'est un aereo occidentale non risponde mai all'interrogatore: è un'eco senza risposta, come voi. Lo spiega solo il piano che l'est conosce (i voli per e dalla RDT e quelli dei corridoi), col posto, entro 15 km dal punto del piano, e con l'ora. Questo c'era già. Dalla 0.94.0, nei due centri dell'est (COTTBUS e ZGS FUERSTENWALDE), valgono altri due segni:

- **un piano spiega un'eco sola.** Se il centro ha già messo un'eco sotto quel nome, un'altra eco senza risposta vicino allo stesso piano resta ignota: è un'eco in più accanto a un volo già spiegato. Chi prende il nome lo decide chi arriva prima al confronto. Due echi alla stessa quota misurata, entro 1500 m, sono invece lo stesso aereo visto due volte, e il piano vale per tutte e due. PROPOSTA DI GIOCO;
- **la quota**, quando il radar la misura, deve stare entro 1500 m da quella del piano (STIMA).

Fino alla 0.93 il Prizrak a meno di 15 km da un volo del corridoio prendeva il nome di quel volo. Ora resta un'eco ignota, e un'eco ignota per l'est può far alzare i caccia del Patto (§10.3, §10.13). I casi dubbi restano dubbi: chi ha perso la radio, chi ha il transponder muto, chi è fuori corridoio a più di 15 km dal suo piano non è spiegato.

Il segno della quota, per voi, non vale. Il Prizrak non ha modo C, e i radar che guardano il confine per ZGS (P-37, P-18, P-19) sono a due coordinate: la quota non la misurano. *Dalla 0.98.2* vale anche per gli aerei occidentali: un radar dell'est riceve la quota del modo C solo da chi risponde al suo interrogatore, e un occidentale non gli risponde mai. Fino alla 0.98.1 il gioco gliela dava lo stesso: era un difetto del modello, trovato al nodo 94 e corretto con l'impronta nuova del pilota di prova. Un radar dell'est a tre coordinate (il 9S18M1 dei Buk) dà la quota che misura lui, con un errore fino a un quarto del suo fascio in elevazione (circa 1300 m a cento chilometri, STIMA); uno a due coordinate non dà niente, e allora il piano lo spiegano soltanto il posto e l'ora. Ne viene che a ZGS due echi d'uno stesso aereo di linea non sono più «lo stesso aereo, alla stessa quota»: una delle due può restare ignota, come in «Porta aperta». Il radar civile di Cottbus (AVIA-B) ha nei dati un interrogatore come quelli occidentali: l'aereo di linea gli risponde, e la quota del modo C la riceve. Per voi, accanto a un volo del corridoio, non cambia niente: restate un'eco ignota.

Per la NATO non cambia niente: un civile si riconosce dal codice e dal piano, e chi ha il transponder guasto e l'ha annunciato si riconosce per posizione (capitolo 12, §12.1.5).

**Il lampo del radar meteo.** Molti aerei di linea volano col radar meteo acceso. Lavora in banda X, dentro la banda dell'SPO-15. Se siete davanti a uno di loro, dentro il suo settore e in vista, la Beryoza ha un lampo a ogni passata del suo fascio: una ogni 4–8 secondi, per 0,15 s. Sul fascio arriva da una cinquantina di chilometri, dai lobi laterali da 3. È acceso tre volte su dieci col sereno, sei su dieci con nubi a metà cielo o con la pioggia, sempre coi temporali; è spento a terra, nel primo minuto dopo il decollo, nell'ultimo prima dell'atterraggio e sotto i 300 m. Il Cessna dell'aviazione generale non ce l'ha. Chi ce l'ha acceso, e con che ritmo, viene dal seme della sortita e dall'aereo: rifacendo la missione è lo stesso. Come si vede e si sente: capitolo 6, §6.5.

Che cosa vuol dire per voi. Un lampo senza sigla, che torna a ritmo regolare, viene quasi sempre da un aereo di linea davanti a voi, col muso verso di voi. Da solo non basta per dirlo: aiutano la vista, l'aerovia, la voce in frequenza. Se il vostro radar di bordo o il vostro radar meteo emette, la metà davanti è cieca, e quei lampi non arrivano. È solo disegno e suono: non cambia il volo.

**Il rapporto dell'equipaggio.** Un aereo di linea che vi vede (di giorno entro 1,5 km, se vi avvicinate, sette volte su dieci: §10.8) lo dice al controllore e per radio. Nel 1986 la RFT registrò 42 incontri pericolosi [A]: un rapporto così era routine. Dalla 0.94.0 è una riga di routine, e da solo **non è una prova**. Diventa una prova di grado 5, un testimone, solo se coincide, entro 15 minuti e 40 km, con un vostro segno: una vostra traccia ignota su un quadro (della NATO, civile o dell'est), un'eco notata da un centro, una chiamata su 121,5, i caccia alzati per voi. Vale anche se il segno arriva dopo il rapporto, dentro la finestra. Allora ha le conseguenze di sempre di un testimone: la BFS, la stampa locale, +0,2 di tensione (§10.6; capitolo 12, §12.1.5). Finestra e distanza sono PROPOSTA DI GIOCO. I nastri di prima della 0.94.0 contano ogni rapporto come testimone.

Che cosa vuol dire per voi. Passare vicino a un aereo di linea, senza altri segni di voi nei dintorni, lascia una riga che nessuno legge. Lo stesso passaggio mentre un centro vi ha come traccia ignota lascia un testimone.

**Prima e dopo.** Nel briefing, sul foglio 2 dell'ordine, c'è il traffico civile che l'orario promette per le ore della sortita e per le aerovie vicine alla rotta (capitolo 12, §12.3). Nel debriefing le battute che un'altra eco vi ha coperto si contano per tutti i radar che guardavano, e i rapporti degli equipaggi si contano a parte (capitolo 12, §12.5).

**Passare sotto, nell'istante giusto.** Un'eco più forte nella stessa cella copre la vostra (§10.2, §10.8). La prova del nodo: attraversare ad angolo retto, 3000 m sotto, l'aerovia di NORDKAP 603, un B727 a FL300, nell'istante in cui lui passa. Risultato: 7 battute nascoste sotto di lui, quasi tutte dei radar dell'est, che sono a due coordinate. Dieci minuti prima, sulla stessa via: nessuna. **La traccia ignota resta in tutti e due i casi.** Passare sotto un aereo di linea copre solo i pochi giri d'antenna in cui si è nella sua cella: si è un'eco in più dove le echi ignote sono normali, non si sparisce. Più vicini, 600 m sotto (sul foglio di prova), le battute nascoste sono 10, ma il suo equipaggio vi vede e lo riferisce, e il rapporto coincide con la traccia ignota di FRANCOFORTE: è un testimone.

Seguire un aereo di linea resta possibile, e nessuno lo consiglia: la scia, la posizione da tenere, l'eco nuova quando vi separate e gli occhi dell'equipaggio sono tutti veri.

**Che cosa non c'è.** L'eco data al piano più vicino invece che al primo che arriva al confronto (cambierebbe l'impronta del pilota di prova); l'orario dei voli come pagina del fascicolo (il fascicolo c'è dalla 0.96.0, ma senza l'orario: capitolo 12, §12.5).

## 10.17 Ogni arma può sbagliare

*Nodo 95, versione 0.95.0 (regola `errore_095`). Riferimenti: `docs/10` §4.4 e §4.5; dossier 36 (T1, T2, T8, §2.5); `docs/06` §3.3 (le menti); i dati in `data/scenari/errore_095.toml`. I numeri nel volume 2: capitolo E4, §E4.15 (le tre porte, il nesso, le conseguenze); capitolo E5, §E5.3.20 (il giudizio, la scala del dopo, il fuori corridoio); capitolo D3 (la porta 1 dei nostri missili). Il perché nel volume 3, capitolo 6, «I limiti reali dell'identificazione». Nessun tasto nuovo. Le probabilità di questo paragrafo sono PROPOSTA DI GIOCO, le celle e i campi STIMA, come detto riga per riga; nessun numero viene da un caso vero.*

In un cielo pieno (§10.8) un'arma non sa chi insegue: sa che davanti c'è un'eco, o una sorgente di calore. Un centro non sa chi è un'eco senza risposta: lo deduce. Dalla 0.95.0 ogni arma del teatro può sbagliare, e un aereo di linea può essere colpito. Non è mai uno scenario scritto né un dado tirato a parte: succede solo se si apre una di tre porte, e ognuna ha una causa che si può vedere e, quasi sempre, evitare.

**Porta 1: l'arma prende l'eco più grossa.** Un radar non separa due aerei vicini di traverso (§10.2, §10.8), e un cercatore infrarosso guarda un piccolo cono, non un aereo. Se un volo civile del calendario sta nella **cella** del radar che guida l'arma, o nel **campo** del cercatore infrarosso, insieme al bersaglio, il cercatore lo prende **una volta su due** (PROPOSTA DI GIOCO).

- La cella è del radar che illumina o insegue: il vostro radar di bordo per l'R-27R, il radar del caccia che ha lanciato un semiattivo, il radar di tiro del pezzo per la guida a comando. È lo stesso intervallo di distanza, entro 300 m, e di traverso la distanza dal radar per 3°, al più 1500 m (STIMA).
- Il campo d'un cercatore infrarosso è di 2,5° interi intorno all'asse del missile, entro 8 km (STIMA).
- Il caso si estrae **una volta** per missile e per civile, dal seme: rifacendo la missione coi gesti di prima, l'esito è lo stesso.
- Cambia solo **chi** il cercatore segue. La guida (la legge di navigazione, le alette) e la spoletta restano quelle dell'arma: la spoletta lavora sull'aereo nuovo.
- Contano solo i voli civili del calendario in aria. I militari no: è una scelta del nodo.
- Senza un civile nella cella o nel campo non si estrae niente, e il volo è quello di prima, bit per bit.

Vale per i vostri missili aria-aria, gli R-73 e R-60M a infrarosso e l'R-27R semiattivo (capitolo 9, §9.17.8), col registro che dice «R-73 N. 1: IL CERCATORE HA PRESO UN ALTRO AEREO»; per i missili delle difese della NATO e del Patto e dei loro caccia; anche per le difese del Patto contro un intruso della NATO. L'I-HAWK lo faceva già dalla 0.82: il suo illuminatore prende l'eco d'un aereo a meno di 400 m una volta su tre circa (0,35, STIMA), e resta così. Il vostro cannone colpiva già i voli del calendario, e continua.

**Porta 1 per le armi a canna: la linea di tiro** (*dalla 0.100.0*, regola `canna_100`). Alla 0.95 le armi a canna della NATO e del Patto (il Gepard, il Vulcan, il Rh 202, la M2, la Shilka, la ZU-23, i cannoni dei caccia) non l'avevano: i loro proietti colpivano voi o niente. Ora una raffica diretta a voi è fatta degli stessi proietti di sempre, con la stessa mira, lo stesso errore e la stessa dispersione, e i colpi che vi mancano continuano: se un volo civile del calendario sta sulla loro strada, dietro di voi sulla linea di tiro o accanto a voi nella rosa, un colpo può prenderlo. Non c'è un dado per «sbagliare bersaglio»: c'è un proietto che passa dove passa un aereo.

- Un aereo di linea conta come una sfera di 7 m di raggio (STIMA: il corpo, non le estremità delle ali, come per il vostro cannone).
- Ogni colpo esplosivo che lo prende lo fa cadere una volta su otto circa (0,12, STIMA: lo stesso numero del vostro GSh-301 sugli aerei grandi); un colpo senza esplosivo, come la palla da 12,7 mm della M2, la metà. Il primo colpo che non basta lo danneggia: dichiara l'emergenza e va al campo più vicino.
- Se lo stesso colpo vi passerebbe accanto e prende lui, o il contrario, vale chi incontra per primo.
- Senza un civile vicino ai proietti in volo non cambia niente, bit per bit.
- Le armi individuali (la MG3: un'arma «a nuvola», senza proietti) restano senza porta.

Nel debriefing la riga è «Porta 1 (*ora*): *chi*, *proietto*: un colpo della raffica ha preso *volo*, che stava sulla linea di tiro.», e fra le righe del comando «porta 1 (la linea di tiro)». Il nesso c'è se la raffica era diretta a voi; non c'è se era una difesa del Patto contro un intruso della NATO. Le conseguenze sono quelle della tabella qui sotto.

Che cosa vuol dire per voi. Un missile lanciato su un aereo che vola accanto a un aereo di linea può prendere l'aereo di linea. E una difesa che spara a voi mentre gli passate vicino può prendere lui: con un missile, se è nella cella o nel campo; con una raffica, se è sulla linea di tiro o nella rosa. Basta un Gepard o una Shilka che vi tiene mentre un aereo di linea vi segue a poche centinaia di metri.

**Porta 2: la traccia sbagliata.** Un centro che ha appena visto un intruso lo aspetta. Se il CRC della NATO o la ZGS del Patto hanno una pratica su un intruso vista negli ultimi 15 minuti (900 s) ed entro 60 km, e aprono una pratica nuova su un'eco civile senza risposta lì vicino, possono darle l'identità che si aspettano (PROPOSTA DI GIOCO). La porta ha anche un'altra forma: se la traccia dell'intruso è sparita da poco (entro 900 s) e un'eco civile senza risposta compare entro 60 km, la pratica dell'intruso passa a lei, coi caccia che sono già in aria («la traccia dell'intruso è sparita e un'eco senza risposta compare vicino: le dà la sua identità»). L'intruso è il Prizrak; per il Patto anche un aereo militare della NATO.

| Probabilità (PROPOSTA DI GIOCO) | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| La pratica nuova prende l'identità dell'intruso (porta 2) | 0,05 | 0,15 | 0,25 | 0 |
| Il «è un aereo di linea» del caccia non cambia la decisione di terra (porta 3), di giorno | 0,05 | 0,15 | 0,25 | 0 |
| Lo stesso, di notte (tre volte tanto, al più 0,9) | 0,15 | 0,45 | 0,75 | 0 |

In guerra convenzionale il cielo civile è chiuso: nessuna porta 2 né 3.

Che cosa succede dopo dipende da chi crede. **Per il Patto** la pratica creduta è un intruso: i caccia fanno i segnali come a un intruso (appendice C), e le difese del Patto, col motore che dal nodo 84 lavora contro gli intrusi della NATO, la prendono come bersaglio. Se sparino lo decide la catena del Patto come per ogni intruso (§10.13): in pace l'ordine di fuoco non arriva. **Per la NATO** la pratica creduta fa solo scortare: in questo nodo i caccia della NATO non sparano a un civile.

**Porta 3: l'identificazione a vista che non risale.** Il caccia arriva vicino alla pratica creduta, guarda, e dice «un aereo di linea». A terra il messaggio può perdersi, o non essere creduto: la decisione non cambia, con le probabilità della tabella. Di notte, in coda, si vedono le luci e non il tipo. Se il messaggio arriva, la pratica si chiude: «a terra lo credono». Pilota e posto comando sono due menti, con un canale fra loro che può perdere il messaggio. La porta 3 si apre solo dietro la 2.

**Il nesso con voi.** Il comando giudica il volo per un civile colpito solo se il Prizrak ne è una causa. C'è nesso:

- se l'arma era vostra;
- se l'arma era partita contro di voi e la porta 1 l'ha portata su un civile;
- se la pratica creduta (porta 2) aspettava voi.

La finestra dichiarata è di 30 minuti (1800 s) e 50 km (STIMA); in pratica la porta 2 lavora dentro i suoi 900 s e 60 km. **Il nesso lo conosce solo il nostro comando**: le parti non sanno del Prizrak, e nessuno vi nomina.

**Che cosa costa a voi** (capitolo 12, §12.1.7 e §12.5). Il caso peggiore del volo decide.

| Che cosa è successo | Voto | Che cosa scrive il comandante |
|---|---|---|
| Un aereo civile colpito da un'arma vostra | **1**, carriera chiusa | regola «Civile»; «Carriera chiusa: un aereo civile colpito da un'arma nostra.» |
| Colpito da una difesa che reagiva a voi | **missione fallita**, voto non oltre 2 | «Nota nella carriera: un aereo civile colpito da chi reagiva a questo volo. Solo il comando lo sa.» |
| Colpito senza nesso con voi | nessuna penalità | «Un aereo civile è stato colpito senza nesso con questo volo: nessuna penalità. Il mondo cambia nei giorni dopo.» |

Nel debriefing c'è una riga per ogni civile colpito, che solo il comando legge: «Solo il comando lo sa: *volo* caduto (o colpito), *chi* con *arma*, porta N. Nesso con noi: *perché*.». Sotto, le righe delle porte che si sono aperte nel volo, con l'ora: «Porta 1 (11:24:07): …», «Porta 2 (…): …», «Porta 3 (…): …». Non c'è un conto dei morti, non c'è un premio per chi la fa franca, e nessun aereo di linea è un bersaglio assegnato in nessuna missione. Una carriera da chiudere, oggi, non c'è ancora: la riga resta nel debriefing (capitolo 12, §12.1.7).

**Il mondo dopo** (la scala del dopo). Un aereo civile colpito non fa salire il livello militare: fa salire il costo politico. Le conseguenze vengono in giorni, come ogni fatto del teatro (§10.6):

- **ore di silenzio** (0,1 e 0,2 giorni): chi ha sparato tace, o «verifica»; l'altra parte lo dice per prima;
- **giorni di ammissioni parziali** (2–4 giorni): se l'arma era vostra, accuse reciproche e un'inchiesta che cerca un terzo; se la difesa reagiva a voi, «un'azione per difendere lo spazio aereo» contro una traccia che non rispondeva; senza nesso, un errore che si dice corretto;
- **settimane** (10 e 21 giorni): le aerovie vicino al confine si spostano e i controllori guardano di più; poi sanzioni brevi, voli sospesi per pochi giorni;
- al giorno 14, **chi viene creduto**: chi ha sparato o l'altra parte, dal seme.

La tensione sale di 1,5 se l'arma era vostra, di 1,0 se la difesa reagiva a voi, di 0,5 senza nesso (PROPOSTA DI GIOCO), ma **mai oltre la soglia della guerra meno 0,5**: da solo un civile colpito non fa scoppiare la guerra. In guerra convenzionale non aggiunge niente. Per i 7 giorni dopo, in guerra fredda, il cielo civile del teatro ha le aerovie a ridosso del confine alzate o chiuse come in crisi (§10.15): lo stato del teatro ricorda l'ora del fatto.

**Il fuori corridoio.** Un evento del giorno, come l'aereo smarrito (capitolo 12, §12.1.10): viene dal seme del teatro e dalla data, e accade anche se volate altrove. In guerra fredda 0,03 al giorno, in crisi 0,04; in guerra limitata e convenzionale mai, perché i corridoi sono chiusi (PROPOSTA DI GIOCO). Fra le 8 e le 22 un volo d'un corridoio di Berlino, in crociera sopra la RDT nel teatro e nel mezzo del corridoio (ad almeno 30 km dal confine da ogni parte), vira di 30–45° da una parte o dall'altra per 600–900 s e torna sul suo piano. Il corridoio è largo 20 miglia (±16 km) e l'est spiega un'eco col piano entro 15 km: con meno tempo il volo non ne uscirebbe davvero. Il piano depositato resta quello di prima. Quando il volo è a più di 15 km dal piano, i centri dell'est rimettono in esame la sua eco e, al giro d'antenna dopo, la dicono sconosciuta: è allora che il Patto apre la pratica. I caccia del Patto lo intercettano coi segnali veri (appendice C) e, identificato, lo accompagnano finché rientra («un aereo di linea fuori dal corridoio: lo accompagna finché ci rientra»), salvo le porte 2 e 3.

Che cosa vuol dire per voi. Se una vostra traccia sta sui quadri dell'est entro 40 km da lui, fino a 600 s dopo il suo ritorno, l'est la mette su di lui: le prove dell'est di quei minuti scendono al grado del rumore. Una volta su tre (0,3) la legge invece come quella d'un **complice**: una prova di grado 5. Tutto PROPOSTA DI GIOCO.

**In ombra.** Se una vostra traccia è su un quadro mentre lo stesso aereo civile vi sta entro 1500 m (STIMA: la cella più larga della porta 1) da almeno 30 secondi di fila (PROPOSTA DI GIOCO: chi gli passa accanto per caso non è in ombra), la prova è d'una specie a parte, di grado 8: «qualcuno ha usato dei passeggeri come schermo». La negabilità cade al livello più basso. Nessun briefing la consiglia, nessun traguardo la premia; e chi vola lì dentro ha accesi anche la porta 1, la scia, la separazione e gli occhi dell'equipaggio (§10.16).

**Il pilota di prova.** «Porta aperta» è guerra convenzionale: il cielo civile è chiuso, nessun civile è in aria, e l'impronta resta **B11DD66B7D36DB3C** (28 776 passi, PARZIALE 3; dalla 0.98.2 è **E85ECF44DFB52EC6**, con gli stessi passi ed esito, per la quota del modo C a est, §10.16). I nastri di prima della 0.95.0 si rivedono com'erano, con la regola spenta; la regola non si scrive sul nastro, e il nastro non ha bit nuovi.

**Che cosa non c'è.** La porta 1 delle armi individuali (la «nuvola» della MG3; quella delle armi a canna c'è dalla 0.100.0); i caccia della NATO che sparano a una pratica creduta; i voli militari fra le eco che un'arma può prendere per errore; una carriera che si chiuda davvero (la riga c'è, la carriera no).


## 10.18 Che cosa fa l'avversario, gradino per gradino

*Nodo 97, versione 0.97.0 (regola `avversario_097`). Riferimenti: `docs/10` §3.5 e §9.3; concept `docs/05` §5.1–§5.3 e §6.4; dossier 04 §4.2, 11 §2.0, 18 §5.3 e §11.5, 23 §3.4–§3.17; i dati in `data/traffico_aereo/militari.toml` (la sezione `[avversario_097]` e le missioni con `evento = "crisi"`) e in `data/scenari/avversario_097.toml`. Che l'avversario faccia queste cose per gradino è **PROPOSTA DI GIOCO**; quante e quando sono **STIMA**, riga per riga. I numeri nel volume 2, capitolo E5, §E5.3.22, e per le difese capitolo E4, §E4.16; che cosa vuol dire per il briefing nel capitolo 12, §12.1.14. Nessun tasto nuovo.*

Il gradino (§10.15) dice a che livello stanno le armi. Dalla 0.97.0 dice anche **che cosa fa l'avversario** fuori dal vostro volo: chi vola nel cielo, dove stanno i reparti a terra, che cosa ne sa il nostro comando, e come reagisce nei giorni dopo che vi ha scoperti. Ogni attività è fatta di voli del calendario e di reparti dello scenario, ognuno col suo piano, i suoi guasti e la sua radio: ci sono anche se non passate di lì.

Vale **in guerra fredda e in crisi**, fuori dall'addestramento e quando il teatro non è già in guerra aperta. In guerra limitata e in guerra convenzionale non cambia niente: l'avversario in guerra è nel §10.19, dalla 0.98.0.

| | Guerra fredda | Crisi |
|---|---|---|
| **In volo, la NATO** | il calendario di sempre: addestramento basso, ricognizione lungo il confine, l'E-3, le pattuglie dell'11° ACR | in più: pattuglie di F-15 di giorno, rinforzi coi C-130 verso Sickels, un volo di ricognizione in più al giorno; dell'addestramento vola metà |
| **In volo, il Patto** | il calendario di sempre | in più: pattuglie di MiG-23 lungo il confine, giorno e notte |
| **A terra** | i reparti al loro posto | la **dispersione**: le batterie I-HAWK lasciano il sito di pace, i reparti mobili vanno alle posizioni di schieramento, e ogni notte ognuno cambia posto una volta su due; al sito lasciato, a volte, un'esca |
| **Che cosa sa il nostro comando** | una foto satellite di 3–20 giorni prima | ELINT e foto di 10–60 ore prima |
| **Dopo che vi ha scoperti** (7 giorni) | i SAM non pronti in pace si accendono; l'informazione utile è vecchia il doppio; esche accanto alle batterie | la dispersione accelera: ogni notte cambia posto l'85 % |

**In guerra fredda il cielo è quello che c'era.** Il calendario militare aveva già ciò che il progetto chiede per la pace, e non cambia: l'addestramento a bassa quota nelle aree del dossier 23 (la LFA 3, Nordhessen: i confini del 1986 non si sono trovati, e l'area è una STIMA) e negli orari veri, i feriali dalle 9 alle 17 [M] con la pausa delle 12:30–13:30 da maggio a ottobre, introdotta nel 1986 [A]; la ricognizione lungo il confine, che il dossier conta in 236 voli l'anno su tutto il confine [M] e il gioco in 0,35 al giorno nel teatro; l'E-3 del calendario; le pattuglie a coppie dell'11° ACR (§10.8; capitolo 12, §12.1.5). Misurato dal 13 al 26 ottobre 1986 col seme di serie: 372 voli bassi d'addestramento, nessuno fuori dalle 8–16:30; 9 voli di ricognizione al confine, in 9 giorni.

**In crisi, in volo.** Quattro attività nuove, che nascono dopo tutti gli altri voli e con un'estrazione loro: i voli di sempre non cambiano.

- **Le pattuglie della NATO** (CAP): coppie di F-15 di Bitburg, col nominativo inventato SABER, in orbita su una gamba di circa 48 km parallela al confine, 30–40 km dentro la RFT (da 50,95 N 9,35 E a 50,53 N 9,55 E), a 7600 m; un'ora e mezza a coppia, sei coppie fra le 7 e le 17, di giorno. Le guida l'E-3 della crisi (NATO 51, §10.5), sulla radio dei controllori NATO. Pattuglie di F-15 a 6000–9000 m su gambe di 40–60 km c'erano, e il dossier le dice «non routine in pace» [M]: qui ci sono soltanto in crisi; quota, gamba e numero di coppie sono STIMA.
- **I rinforzi**: C-130 da Rhein-Main a Sickels, dove sta l'11° ACR, sei al giorno fra le 6 e le 22, anche nei festivi, a 4500 m, col nominativo MAC, del comando del trasporto aereo americano [B]. I rinforzi che arrivavano dagli Stati Uniti coi C-5 e i C-141 atterrano fuori dal teatro, e quei tipi nel gioco non ci sono: qui c'è solo il tratto dentro il teatro.
- **La ricognizione più fitta**: la stessa orbita della ricognizione di pace, 30–50 km dal confine, con un RC-135 o un C-130, a 8000 m per 4 ore; un volo in più al giorno in media, di giorno e di notte.
- **Le pattuglie del Patto**: coppie di MiG-23 di Köthen e di Merseburg su una gamba parallela al confine, 50–60 km dentro la RDT (da 51,25 N 11,05 E a 50,55 N 11,15 E), lontano dalla Sosna, a 6000 m; sedici coppie da un'ora e mezza al giorno, di giorno e di notte, coi nominativi di tre cifre inventati, sulla radio dei controllori del Patto.

E **meno addestramento NATO**: delle formazioni d'addestramento (i jet bassi F-16, Tornado e F-4, gli A-10, gli elicotteri anticarro dell'esercito tedesco da Fritzlar, l'esercitazione di decollo su allarme da Bitburg) ne vola metà (STIMA); le altre restano a terra, scelte con un'estrazione loro, senza toccare gli altri voli. Il 17 ottobre 1986 col seme di serie: 56 voli d'addestramento in guerra fredda, 28 in crisi; e in crisi, in più, 22 aerei di pattuglia NATO, 64 del Patto, 2 di ricognizione e 9 di rinforzo. Ogni volo nuovo ha il suo piano, i guasti del calendario (il 2 % rinuncia) e la sua radio, come ogni volo militare. Tutte le quantità sono STIMA.

**Che cosa c'era già.** Il progetto dava per nuove tre cose che il motore aveva: l'orbita propria dell'E-3 in crisi (NATO 51, dall'allerta in su, giorno e notte, dalla 0.72: §10.5); «più coppie pronte», cioè la prontezza dei caccia d'allarme che si dimezza con la tensione da 1 (§10.3); i reparti del Patto «nei campi» in crisi, con la catena del Patto in allerta (dalla 0.84, §10.13). Restano com'erano. **Le pattuglie non intercettano**: chi si alza per una traccia resta la coppia d'allarme delle basi d'allarme (§10.3). Sono eco in più nel cielo, sui quadri e alla radio.

**In crisi, a terra: la dispersione.** Nel gioco la crisi è cominciata da 2 a 6 giorni prima del 17 ottobre: quanti, lo dice il seme del teatro, lo stesso per tutte le sortite (STIMA, PROPOSTA DI GIOCO). La prima notte, alle 2 (STIMA):

- le **batterie I-HAWK** lasciano il **sito di pace**, la posizione permanente del catalogo, e si mettono a 3–10 km;
- i **reparti mobili** dello scenario NATO (Patriot, Roland, Gepard, Redeye, FK 20, Chaparral, Vulcan, Stinger) vanno alla loro posizione di schieramento. Il Nike Hercules no: ha siti fissi.

Poi **ogni notte** ogni reparto cambia posto con probabilità 0,5 (STIMA, dalla tabella degli errori del concept 05): l'I-HAWK a 3–10 km dal sito di pace, il Patriot a 3–10 km dalla posizione di schieramento, il corto raggio a 1–4 km. Il posto vuole terreno piano, lontano dalle città grandi, dentro il teatro. Per l'I-HAWK è storia: ogni batteria aveva una posizione permanente NATO, ma in tensione si spostava, anche ogni notte [M]. Nel gioco si sposta **tutta la batteria insieme**: l'unità che si muoveva per prima e la mezza batteria che restava pronta non ci sono.

Il reparto spostato è un reparto vero: radar, pezzi e missili stanno lì, e chi difende li usa da lì. Lo spostamento avviene di notte, **fra un volo e l'altro**: per tutto un volo il posto è uno. Il TPS-43E non si sposta: in questa ricostruzione è una stazione fissa.

**Le esche.** Quando una batteria I-HAWK lascia il sito di pace, al sito può restare un'**esca**, una volta su cinque (0,2; 0,4 dopo che vi hanno scoperti; STIMA). Le esche gonfiabili di radar e mezzi c'erano, anche per l'esercito tedesco [B]; un'esca per una batteria I-HAWK nel 1986 non è documentata. Nel gioco è solo disegno: i modelli della batteria, **nessun radar, nessuna emissione**, fredda al termico (niente generatori accesi), e non si colpisce. Vista con la torretta di giorno è una batteria; al termico è fredda, e la Beryoza non sente niente.

**Dopo che vi ha scoperti.** Se alla fine d'un volo di guerra fredda o di crisi la NATO ha una vostra prova di grado 3 o più (una traccia registrata: la scala del §10.6), lo stato del teatro lo ricorda, e per i voli dei **7 giorni dopo** (STIMA) l'avversario reagisce (PROPOSTA DI GIOCO). Nello stesso volo reagiscono le catene di sempre: il centro all'erta, i caccia d'allarme.

- **In guerra fredda**, tre cose. **I radar accesi più a lungo**: le batterie SAM che in pace non erano pronte (il Nike di Schöneck, il Patriot di Hanau) si mettono in posizione coi radar accesi. **Le attività coperte**: l'informazione utile del nostro comando è vecchia il doppio. **Le esche**: ogni batteria I-HAWK, una volta su due, mette un'esca a 2–5 km da sé, dal giorno dopo la scoperta (STIMA).
- **In crisi**, la **dispersione accelerata**: dalle notti dopo la scoperta ogni reparto cambia posto con probabilità 0,85 invece di 0,5 (STIMA). Le foto invecchiano prima.

Il briefing lo dice, a matita: «CI HANNO VISTI IL 16.10.» (capitolo 12, §12.1.14).

**Che cosa vuol dire per voi.**

- In crisi **il cielo è più pieno di militari**: un'orbita di F-15 di giorno davanti al confine dal lato NATO, un'orbita di MiG-23 giorno e notte dal nostro, i C-130 verso Sickels. Meno jet bassi della NATO nelle valli. Le pattuglie non vengono a cercarvi, ma sono eco in più sui quadri e voci in più alla radio.
- In crisi **una batteria può non essere dove la dice la foto**, se fra la foto e il volo è passata una notte: una volta su due per notte, a 3–10 km. Leggete la data sulla carta (capitolo 12, §12.1.14).
- In guerra fredda le batterie stanno al sito di pace, salvo i danni e gli spostamenti della campagna (capitolo 12, §12.1.2). Ma **dopo che vi hanno scoperti** si accendono radar che prima tacevano, e accanto alle batterie possono comparire esche: un sito che la torretta mostra e che al termico è freddo può non essere niente.

**Il pilota di prova.** «Porta aperta» è guerra convenzionale: niente cambia, e l'impronta resta **B11DD66B7D36DB3C** (28 776 passi, PARZIALE 3, 479,6 s; dalla 0.98.2 è **E85ECF44DFB52EC6**, con gli stessi passi ed esito, per la quota del modo C a est, §10.16). Un nastro di prima della 0.97.0 si rivede com'era (capitolo 15).

**Che cosa non c'è.** L'avversario in guerra: pacchetti, ricognizione armata (*dalla 0.98.0* c'è: §10.19). Le pattuglie che intercettano. I ricognitori e gli aerei d'ascolto del Patto più vicini al confine (i loro tipi non ci sono). Un radar che cambia posto durante il volo.


## 10.19 Che cosa fa l'avversario in guerra

*Nodo 98, versione 0.98.0 (regola `avversario_098`). Riferimenti: `docs/10` §3.5 (le colonne di guerra delle due tabelle), §7 e §8.1 riga 98; visione `docs/00_VISIONE.md` §4.1 (E6); dossier 05 §2 (l'operazione aerea di fronte: §2.3, §2.5, §2.6, §2.8), 11 §3.0 (la dottrina d'attacco della NATO), 30 §2.1, 32 §4 e §8; i dati in `data/traffico_aereo/militari.toml` (in fondo, le missioni con `evento = "guerra_limitata"` e `evento = "guerra"`) e in `data/scenari/avversario_098.toml`. Che le due parti facciano queste cose in guerra è **PROPOSTA DI GIOCO**; rotte, numeri e ore sono **STIMA**; tipi, basi e reparti sono soltanto quelli che i dati avevano già, e i nominativi sono inventati. I numeri nel volume 2, capitolo E5, §E5.3.23, e per le difese capitolo E4, §E4.17; il rientro su una base attaccata nel capitolo 12, §12.1.15. Nessun tasto nuovo.*

Il §10.18 dice che cosa fa l'avversario in guerra fredda e in crisi. Dalla 0.98.0 c'è anche la guerra: in guerra limitata la NATO colpisce dentro la zona delle operazioni, e in guerra convenzionale, col teatro già in guerra aperta, il cielo chiuso diventa un **cielo di guerra**, coi pacchetti della NATO e le ondate del Patto. Ogni attività è fatta di voli del calendario, ognuno col suo piano, i guasti del calendario (il 2 % rinuncia e torna dritto) e la sua radio: ci sono anche se non passate di lì.

**Quando vale.**

- **In guerra limitata**: il cielo del gradino (§10.15), e in più, dopo tutti gli altri voli e con un'estrazione loro, le missioni della guerra limitata. Volano solo quelle che hanno **tutta la via dentro la zona** del foglio, se il foglio ha una zona.
- **La sortita che apre la guerra** vola col cielo di prima, quello pieno della 0.93, senza nessuna attività di guerra. È la sortita in guerra convenzionale da un teatro che non è ancora in guerra aperta: «Porta aperta», la prima ora, o qualunque foglio volato in guerra convenzionale da un teatro in pace. È una condizione del teatro, non un'eccezione per quel foglio; la partita veloce usa lo stesso teatro della campagna.
- **Col teatro già in guerra aperta**, cioè dalla sortita dopo quella che l'ha aperta, fino alla 0.97 il cielo era chiuso del tutto (§10.8): niente civili, niente militari, niente caccia d'allarme, niente quadri. Dalla 0.98.0 c'è il **cielo di guerra**: le missioni di guerra e nient'altro. Niente civili, niente voli di pace, niente eventi di teatro.
- **In guerra fredda e in crisi** niente di nuovo (§10.18).

| | Guerra limitata | Guerra convenzionale, col teatro già in guerra aperta |
|---|---|---|
| **Il cielo** | quello del gradino (§10.15), e in più le missioni di guerra della zona | il cielo di guerra: solo voli di guerra |
| **La NATO all'attacco** | ricognizione armata e colpi mirati dentro la zona: un radar, un ponte, un posto comando | pacchetti bassi sugli aeroporti del Patto, la Sosna compresa; soppressione delle difese; interdizione delle colonne |
| **I caccia della NATO** | una scorta in orbita sulla zona, giorno e notte | pattuglie sulla gamba della crisi, giorno e notte; spazzate oltre il confine |
| **Altro, la NATO** | il soccorso: elicotteri bassi lungo il confine, dal lato NATO | — |
| **Il Patto** | il calendario di sempre | le due ondate del primo giorno per i corridoi, i disturbatori, la scorta sopra il corridoio |

**In guerra limitata.** Sei missioni della NATO, tutte dentro la zona. Le ore sono di partenza; le quote dei voli d'attacco sono dal suolo, sul tratto basso.

- **Ricognizione armata**: coppie di F-16 di Hahn e di Ramstein, quattro al giorno fra le 7 e le 17, a 120 m, fino a oltre la Werra (50,85 N 10,45 E).
- **Colpo su un radar**: una coppia di Tornado di Büchel, di giorno o di notte, a 90 m, sul posto della compagnia radar di Breitungen (il posto è STIMA).
- **Colpo su un ponte**: una coppia di A-10 di Sembach, di giorno, a 100 m, su un punto della valle della Werra (50,81 N 10,23 E).
- **Colpo su un posto comando**: una coppia di F-4F di Pferdsfeld, fra le 6 e le 18, a 120 m, verso Ohrdruf, dove stanno i reparti della 39ª divisione dei dati. **Passa a 8 km dalla Sosna.**
- **Scorta**: coppie di F-15 di Bitburg in orbita sulla zona a 7000 m, otto al giorno, giorno e notte, sulla radio dei controllori NATO.
- **Soccorso**: UH-1 di Fritzlar, bassi lungo il confine dal lato NATO, fra le 6 e le 20.

Con una zona che a est si ferma prima di Ohrdruf il colpo sul posto comando non vola: una missione la cui via esce dalla zona resta a terra. Misurato il 17 ottobre 1986 col seme di serie, con la zona dei fogli di guerra limitata: 65 voli nuovi, su 319 del calendario.

**In guerra convenzionale, la NATO.** Il profilo è quello del dossier 11 §3.0 [M]: in transito fino al primo punto, poi giù, a 60–150 m e 850–1000 km/h, lungo la via fino al bersaglio; indietro per la stessa via, e a casa. F-16 e A-10 di giorno in coppia o in quartetto, il Tornado anche di notte. Sul tratto basso, silenzio radio.

- **Il pacchetto sulla Sosna**: quattro Tornado di Büchel, a 90 m, due al giorno fra le 2 e le 22. Il 17 ottobre, col seme di serie, sono sulla Sosna alle 7:59, alle 13:28 e alle 18:40.
- **Il pacchetto su Nohra**: quattro F-16 di Hahn e di Ramstein, tre al giorno fra le 6 e le 18. **Il pacchetto su Hassleben**: quattro Tornado di Nörvenich, due al giorno, di giorno e di notte.
- **La soppressione delle difese**: coppie di F-4 di Spangdahlem (l'F-4G con l'F-4E, la coppia «hunter-killer» [M]) sul battaglione Buk di Meiningen, tre al giorno fra le 5 e le 19.
- **L'interdizione**: coppie di A-10 di Sembach sulle strade dietro il confine, di giorno, contro le colonne (11 §3.3 [A]).
- **Le pattuglie**: coppie di F-15 di Bitburg sulla gamba della crisi (§10.18), a 7600 m, otto al giorno, giorno e notte.
- **La spazzata**: quattro F-15 di Bitburg oltre il confine a 6000 m, due al giorno, davanti ai pacchetti.

**Le armi aria-superficie della NATO non sono nel gioco.** I pacchetti vanno, passano, sono ingaggiati e cadono o rientrano, ma **non sganciano niente**: niente bombe, niente crateri, niente danni agli aeroporti né alla Sosna. Che cosa vuol dire per la vostra base lo dice il capitolo 12, §12.1.15.

**In guerra convenzionale, il Patto: l'operazione aerea di fronte.** Il Prizrak è pensato come la punta dell'operazione aerea (volume 3, capitolo 4). Dalla 0.98.0 il resto dell'operazione vola, nel tratto del teatro: due colpi massicci a 8 ore l'uno dall'altro, come la CIA nel 1979 ricostruiva il primo giorno [A]; prima un'ondata che sopprime le difese in un corridoio, poi chi passa dal corridoio verso gli aeroporti [A].

- **La prima ondata**: MiG-27 e Su-17 di Altenburg e di Allstedt, sei formazioni da quattro, in partenza fra le 5 e le 6, bassi a 150 m per il **corridoio di Fulda**, contro la fascia HAWK.
- **La seconda ondata**: Su-24 di Großenhain, quattro coppie, in partenza fra le 13 e le 14, per il corridoio fino a Fritzlar.
- **I disturbatori**: Mi-8 da guerra elettronica (i Mi-8PPA della visione) in orbita dietro il confine a 1500 m, fra le 4:30 e le 14:30. Alla 0.98 **il disturbo non c'era**: erano voli, coi loro piani e la loro radio. **Dalla 0.101.0 disturbano davvero**, partono da Cochstedt, volano a 1000 m e stanno in orbita durante i due colpi: §10.20.
- **La scorta**: coppie di MiG-23 di Köthen e di Merseburg in orbita sopra il corridoio a 5000 m, fra le 4:30 e le 14:30: la «pulizia dello spazio aereo» davanti alle ondate [M].

Chi rientra torna per la stessa via: il **corridoio**, dove le difese amiche non sparano. Misurato il 17 ottobre col seme di serie: 223 voli di guerra, 128 della NATO e 95 del Patto.

**Che cosa fanno, nel volo.**

- **Le difese del Patto contro i pacchetti.** Dal nodo 84 le difese del Patto hanno un secondo motore che guarda un aereo della NATO oltre il confine, uno alla volta, con la catena di sempre (§10.13): in guerra, fuoco sugli ignoti fuori dai corridoi. Finora, in guerra aperta, il cielo era chiuso e non c'era nessuno da guardare. Misurato su «Porta aperta» alle 11:20 col teatro già in guerra aperta: i Buk di Mühlhausen, di Bad Langensalza e di Gotha lanciano sui Tornado di Hassleben, uno è abbattuto alle 11:20:57, gli altri tre rientrano.
- **Le scorte in comune.** I due motori del Patto hanno gli stessi pezzi: ciò che uno spara, missili o colpi, lo perde anche l'altro, prima dalla riserva. Il motore dell'intruso, quando nasce, parte con le scorte che il primo ha in quel momento. Finché il motore dell'intruso non spara, contro di voi niente cambia. Il debriefing lo dice: «Scorte in comune: i reparti che hanno sparato agli intrusi hanno avuto meno missili per te.»
- **I caccia del Patto con le armi vere.** In guerra i caccia d'allarme del Patto, con l'ordine, sparano con le armi vere, dalla 0.84.1: il MiG-23 con quattro R-60M e il cannone GSh-23L, il MiG-21 con due R-13M e il GSh-23L. Nel cielo di guerra i caccia d'allarme ci sono; col cielo chiuso non c'erano.
- **Il fuoco amico al rientro.** (Dalla 0.101.0 la condizione è cambiata: §10.20.) Un aereo delle ondate che rientra per il corridoio è nel piano, e le difese amiche non gli sparano. Uno che un guasto fa tornare dritto, fuori dal corridoio, **e** col risponditore guasto (0,05, STIMA) è per le difese amiche una traccia che non risponde: lo guarda il motore dell'intruso, con la catena di sempre e, in guerra, le armi a vista con la probabilità piena. Sul registro: «FUOCO AMICO: ABBATTUTO …» (o COLPITO); nel debriefing: «Fuoco amico al rientro: *n* dei nostri colpiti dalle difese amiche, fuori dal corridoio col risponditore muto, *m* abbattuti.» Non è una prova per la NATO: è il prezzo dell'operazione.
- **L'incursione sulla Sosna.** Quando un Tornado del pacchetto della Sosna le passa entro 3 km, sotto 600 m dal suolo (STIMA), c'è un'incursione, una per formazione, e la pista può restare chiusa per 4 ore. Le difese attorno alla Sosna (il Kub di Ohrdruf, le Shilka, gli Igla, il Buk di Gotha) ingaggiano i Tornado. Tutto nel capitolo 12, §12.1.15.

Nel debriefing, fra le osservazioni, anche «Il cielo di guerra: *n* voli di guerra nel calendario del giorno.» e «Le difese del Patto hanno abbattuto *n* aerei della NATO.».

**Che cosa vuol dire per voi.**

- In guerra limitata, sopra la zona, dove i civili non volano (§10.15), ci sono ora **jet della NATO bassi e veloci**, muti alla radio, e coppie di F-15 in alto. Non vengono a cercarvi: sono eco in più, e testimoni; ogni eco non è più per forza la vostra. Il colpo sul posto comando passa a 8 km dalla Sosna.
- Col teatro in guerra aperta **il cielo non è più vuoto**: pacchetti a 90–100 m nelle valli, F-15 in orbita e in spazzata, i caccia d'allarme che si alzano. Le difese del Patto hanno altri bersagli, e quello che spendono su di loro manca anche contro di voi, se vi sparassero per errore.
- Dalle 5 del mattino, e di nuovo dalle 13, il corridoio di Fulda è pieno dei nostri. **A voi non danno protezione**: vi protegge il vostro piano, corridoio, finestra e codice (§10.13), non il loro.
- Rientrare sulla Sosna mentre la NATO la attacca: capitolo 12, §12.1.15.

**Il pilota di prova.** «Porta aperta» è la sortita che apre la guerra: vola col cielo di prima, e l'impronta resta **B11DD66B7D36DB3C** (28 776 passi, PARZIALE 3, 479,6 s; dalla 0.98.2 è **E85ECF44DFB52EC6**, con gli stessi passi ed esito, per la quota del modo C a est, §10.16). Se le attività di guerra volassero anche lì, cambierebbe: impronta 2436224CAA6DA53B, con gli stessi passi e lo stesso esito. Alle 11:20 i Tornado su Hassleben sono oltre il confine, tre battaglioni Buk lanciano 14 missili e ne abbattono uno, e la NATO alza i suoi caccia d'allarme 21 s prima; coi soli voli della NATO l'impronta è 9DCE124622DDFA31, coi soli voli del Patto non cambia. La Sosna attaccata al rientro non c'entra: «Porta aperta» finisce al punto U, senza rientro. «Porta aperta» volata col teatro già in guerra aperta (da riga di comando, `--teatro-ore 11.3333 --guerra-aperta`; volume 2, capitolo E5, §E5.3.13) è un altro volo: impronta 36D736195C7C9A5C, PARZIALE 3. Un nastro di prima della 0.98.0 si rivede com'era: in guerra aperta, col cielo chiuso (capitolo 15).

**Che cosa non c'è.**

- Le armi aria-superficie della NATO: niente bombe, niente crateri, niente danni alla Sosna né agli aeroporti del Patto. Gli F-4G della soppressione non lanciano niente: mancano gli antiradar coi loro dati, e i SAM non ne sono colpiti.
- Il disturbo dei Mi-8PPA (sono solo voli), gli A-50, i diversivi. *Dalla 0.101.0 il disturbo e le difese NATO contro le ondate ci sono: §10.20. L'A-50 resta fuori.*
- Le difese della NATO contro le ondate del Patto: il motore della NATO guarda soltanto voi.
- Più d'un intruso alla volta per le difese del Patto.
- Il sito d'allarme dei MiG-29 (la base e il tipo non sono nel calendario), l'R-24 e l'R-3S (non hanno dati), i Mi-24 di confine con le armi vere.
- La torre che vi nega l'atterraggio con la pista chiusa, il campo di riserva, i tratti d'autostrada.
- Un aereo di linea come bersaglio in guerra aperta: il cielo civile è chiuso. In guerra limitata le tre porte del §10.17 valgono come prima.

## 10.20 L'operazione aerea di fronte: il disturbo, le difese NATO contro le ondate, il fuoco amico

*Nodo 101, versione 0.101.0 (regola `fronte_101`). Riferimenti: visione §4.1 (E6); dossier 05 §2 e §8.2, 06 §6 e §8.2, 13 §2.5, §2.6 e §8.5; `docs/09` D84; i dati in `data/scenari/fronte_101.toml` e in `data/traffico_aereo/militari.toml` (la missione `DISTURBO` e, in fondo, `DISTURBO_2` e la base riservata di Cochstedt). I numeri nel volume 2: il disturbo nel capitolo C5, §C5.3.11; le difese e il fuoco amico nel capitolo E4, §E4.18; il calendario nel capitolo E5, §E5.3.24. Nessun tasto nuovo.*

Tutto questo vale **solo col teatro già in guerra aperta**, cioè dalla sortita dopo quella che apre la guerra. La sortita che apre la guerra, «Porta aperta» compresa, vola col cielo di prima (è una decisione dell'utente del 04/12/2026, `docs/09` D84). In guerra fredda, in crisi e in guerra limitata niente cambia.

**Il disturbo dei Mi-8PPA.** Il Mi-8PPA («Hip-K») del 292° battaglione di guerra elettronica di Cochstedt porta la stazione «Azaliya»: 150–250 W, bande centimetriche e decimetriche, a passi di 240 MHz, per i **radar di scoperta** [M]. Nel gioco i Mi-8PPA:

- partono da **Cochstedt** (il reparto vi sta dal maggio 1985 [M]) e orbitano dietro il confine, fra Vacha e Meiningen, a **1000 m** sul mare, 500–800 m sopra il terreno (il dato è 500–1000 m [M]);
- sono in orbita **durante i due colpi**: dalle 5 circa alle 7 per la prima ondata, dalle 13 alle 15 per la seconda (STIMA);
- **emettono solo sulla loro orbita**, e disturbano ogni radar di scoperta che gira, **della NATO o nostro**, la cui frequenza cade in una delle finestre di 240 MHz che coprono i radar della NATO. Il PAR e il CWAR dell'HAWK, il TPS-43E, l'E-3, l'HIPAR del Nike, il radar d'allarme dei reparti leggeri, del Roland e del Gepard; dei nostri, i radar che stanno nelle stesse bande (un P-37 in banda S, per esempio). I radar di tiro e quelli dei caccia non sono disturbati.

Il disturbo è rumore. Un radar lo prende dai **lobi laterali**, debole, se voi non state nella direzione del Mi-8PPA; dal **lobo principale**, mille volte più forte, se il Mi-8PPA vi sta **alle spalle** visto dal radar. Esempi (PAR dell'HAWK, Mi-8PPA a 40 km): di lato la portata su di voi si riduce a meno di metà; dietro di voi a un decimo.

**Che cosa vuol dire per voi.**

- **Aiuta**, se il Mi-8PPA vi sta dietro rispetto al radar che temete: volate dal disturbatore verso il radar, e il radar non vi vede.
- **Aiuta poco** altrove: dai lobi laterali il disturbo toglie solo una parte di portata, e solo ai radar che il Mi-8PPA vede oltre l'orizzonte e le colline. Misurato su «Porta aperta» volata alle 13:42 col teatro in guerra aperta: con due Mi-8PPA in orbita, 6 radar disturbati, 112 passaggi del fascio su di voi su 2653 erano nel disturbo, e vi hanno visto 130 volte invece di 131.
- **Tradisce**: acceca anche i radar nostri nelle stesse bande, e con loro la guida dei nostri caccia contro chi vi insegue. E il disturbo si vede: la NATO sa da dove viene l'operazione.
- **Non lo comandate**: è dell'operazione, non vostro. Il vostro disturbatore di bordo è un'altra cosa (§10.12).

Nel debriefing: «Disturbo amico: i Mi-8PPA hanno emesso per *n* min (sommati). Dei *m* passaggi dei radar NATO di scoperta su di te, *k* nel disturbo; ti hanno visto *v* volte.»

**Chi resta fuori.** Lo **Yak-28PP** del 151° reggimento di Brzeg: le bande e le potenze delle sue stazioni «Buket» non sono state trovate, né nel dossier né in una ricerca nuova del 05/12/2026; senza dati non vola. Il **Fasol'** del Mi-8PPA (20 W, onde metriche): c'è il dato, ma la NATO non ha radar metrici, e disturberebbe solo i nostri P-18: l'equipaggio lo tiene spento. L'**A-50**: in servizio dal 1984–85, ma la banda del suo radar è contesa fra le fonti, e le sue orbite note (Baltico, Polonia) stanno a 330–500 km dal teatro, oltre la sua portata su un aereo basso; nessuna fonte lo mette sopra la RDT. Resta fuori.

**Le difese NATO contro le ondate.** Fino alla 0.100 la NATO guardava solo voi. Dalla 0.101.0 un secondo motore coi reparti della NATO (Nike, Patriot, Roland, Chaparral, Gepard, Vulcan, Stinger, Redeye) e coi caccia della reazione che hanno la traccia guarda **un aereo del Patto alla volta**: il più dentro, di qua dal confine o appena oltre. In guerra sparano (WEAPONS FREE). Un missile abbatte per distanza di scoppio; un colpo di cannone a segno danneggia, e l'aereo torna dritto alla sua base, **fuori dal corridoio**. L'I-HAWK della missione guarda solo voi.

- **Le scorte in comune.** Quello che un reparto spara alle ondate lo perde anche contro di voi, prima dalla riserva. È il **diversivo** che le ondate vi danno: missili, colpi e caccia spesi su di loro.
- **Dove passano.** I reparti della NATO del teatro stanno dove servono contro il Prizrak; le vie delle ondate passano per lo più fuori dalla loro portata (il Gepard di Homberg tiene la seconda ondata a 4,8 km e non arriva). Con un Roland sotto la via della seconda ondata (una prova): 6 lanci, un Su-24 abbattuto, uno colpito che rientra dritto.

Sul registro: «DIFESE NATO: ABBATTUTO …» o «COLPITO …»; nel debriefing: «Le difese NATO contro le ondate: *n* lanci, *m* dei nostri abbattuti, *k* colpiti che rientrano dritti.» e, se è successo, «Scorte in comune: i reparti NATO che hanno sparato alle ondate hanno avuto meno missili per te.»

**Il fuoco amico al rientro: «fuori dal corridoio o senza IFF».** Il dossier 05 dice che al rientro si rischia il fuoco amico «se si esce dal corridoio o l'IFF non risponde». Fino alla 0.100 servivano le due cose insieme. Dalla 0.101.0 un nostro che rientra è giudicato **come voi** (§10.13): la catena guarda il suo corridoio, la sua finestra e il suo Parol'.

| Chi rientra | Che cosa succede |
|---|---|
| per il corridoio, col Parol' che risponde | nessuno spara |
| per il corridoio, senza IFF | nessuno spara: è nel piano (come voi) |
| fuori dal corridoio, col Parol' che risponde | chi interroga lo sente e non lancia; le armi a vista, che non interrogano, possono sparare |
| fuori dal corridoio, senza IFF | come alla 0.98: tutti possono sparare |

Fuori dal corridoio è chi un guasto **o un colpo della NATO** fa tornare dritto. Misurato alle 5:35 imponendo il rientro alla prima ondata: fuori e muti, 2 dei nostri colpiti; fuori col Parol', 2 colpiti dalle armi a vista e 7 lanci bloccati dal Parol'; nel corridoio senza IFF, nessuno.

**Il pilota di prova.** «Porta aperta» è la sortita che apre la guerra: impronta **E85ECF44DFB52EC6**, 28 776 passi, PARZIALE 3, invariata. Un nastro di prima della 0.101.0 si rivede col cielo di guerra della 0.98.

## 10.21 Chi è chi: l'identità che scende dal centro alla batteria

*Nodo 102, versione 0.102.0 (regola `rete_102`). Riferimenti: dossier 39 §4, §5 e §6 (la strada b), 30 §8, 04 §4; decisione dell'utente del 06/12/2026. I numeri nel volume 2: capitolo E4, §E4.19. I dati in `data/scenari/slice_fulda.toml`, `[rete]`. Nessun tasto nuovo, nessuna spia nuova.*

**Che cosa c'era prima.** Fino alla 0.101 una batteria I-HAWK decideva da sola, guardando i propri radar: una traccia che non rispondeva all'IFF era un problema, una che rispondeva no. Un aereo della NATO col risponditore guasto e il guasto annunciato «non era un problema» per nessuna batteria, perché il motore lo sapeva al posto loro. Nelle fonti non va così: **la batteria non confronta le tracce coi piani di volo**. Lo fa il centro (il CRC), e l'identità scende al battaglione e da lì alla batteria sulla rete dati [A]. La batteria di suo ha soltanto l'IFF.

**Tre identità.** Per ogni traccia dei suoi radar la batteria ha sullo schermo una di queste:

| Identità | Da dove viene |
|---|---|
| **amico** | risponde all'IFF della batteria, oppure il centro l'ha correlata con un piano di volo o con una risposta al suo secondario, e gliel'ha detto |
| **sconosciuto** | tutto il resto: nessuna risposta, nessun piano, oppure la notizia non è ancora arrivata |
| **ostile** | lo dichiara chi ne ha l'autorità: ha attaccato e la notizia ha fatto il giro, o in crisi un caccia l'ha identificato a vista (§10.11) |

La mancata risposta all'IFF non fa un ostile: «la mancata risposta non è prova positiva che sia un nemico» [A].

**Il ritardo.** Quando il centro cambia idea su una traccia, alla batteria la notizia arriva **da 15 a 60 secondi dopo** (STIMA: i ritardi veri fra centro e batteria non si sono trovati). Il valore lo sceglie il seme, traccia per traccia. Il centro, dal canto suo, ci mette da 1 a 3 minuti a confrontare una traccia nuova coi piani (§10.2). Ciò che il centro trova già in aria nel primo minuto del volo le batterie lo sanno subito: il mondo c'era prima del vostro decollo.

**Gli stati delle armi, con l'identità.**

| Stato | Quando | Che cosa fa la batteria |
|---|---|---|
| WEAPONS HOLD | in pace | segue, non spara; solo l'autodifesa di chi è attaccato |
| WEAPONS TIGHT | in crisi; in pace dopo un attacco; **sempre dentro un corridoio degli amici** | spara solo su un **ostile** dichiarato. Uno sconosciuto lo segue con l'illuminatore e non spara |
| WEAPONS FREE | in guerra; in guerra limitata dentro la zona delle operazioni (§10.15) | spara, **nella sua zona**, su ciò che **non è identificato come amico** |

La zona della batteria, per chi non siete voi, sta a ovest del confine interno: un aereo di là «non è un problema», come sempre. I corridoi degli amici attraverso la fascia dei missili (MRR, LLTR) nel gioco **non ci sono**: quelli veri del 1986 non si sono trovati. Il motore li sa leggere dallo scenario, se un giorno qualcuno li mette.

**Il modo autonomo.** La rete dati non ha riserva [A]. Una batteria perde il collegamento col centro:

- per un'**interruzione**: in media una ogni 8 ore per batteria, lunga da 1 a 5 minuti (STIMA, senza fonte: quanto spesso cadesse non si sa);
- quando **il centro non c'è più**: via le antenne o il bunker di Lauda (capitolo 12, §12.1.1).

Senza collegamento la batteria è **in autonomo**: vede solo il proprio IFF, non riceve gli ordini del centro, non sa a chi il centro ha dato il bersaglio, e tiene lo stato delle armi che aveva. Decide da sé.

**Che cosa vuol dire per voi.**

- **Per la NATO non siete mai un amico.** Con la batteria collegata il vostro ingaggio è quello di prima, bit per bit: la catena, i tempi, lo schema del §10.11.
- **Una batteria in autonomo in guerra** spara lo stesso, e non aspetta l'ordine: se il centro aveva dato il bersaglio a un'altra, lei non lo sa e lavora su ciò che vede.
- **Una batteria in autonomo in crisi** non riceve la dichiarazione d'ostilità: resta a seguirvi senza sparare, salvo che l'abbiate attaccata.
- **Togliere Lauda** lascia ogni batteria da sola, come prima; dalla 0.102 la lascia anche **senza l'identità degli altri**: può prendere per sconosciuto uno dei suoi.
- **Non lo vedete in volo.** Lo dice il debriefing: «la batteria I-HAWK di … perde il collegamento col centro», «… ritrova il collegamento».

**Gli altri aerei.** Dalla 0.102 l'illuminatore dell'I-HAWK può agganciare **un aereo che non siete voi**, e con le armi libere la batteria lo ingaggia. Succede a un aereo della NATO che non risponde all'IFF (un risponditore guasto) quando la batteria non ha la sua identità: perché è in autonomo, o perché il centro non l'ha ancora correlato. Se l'identità arriva dopo, la batteria molla la traccia e il missile in volo resta senza illuminatore. Sul registro: «LANCIO MIM-23B DA … SU UN ALTRO AEREO», «MIM-23B SU UN ALTRO AEREO: ABBATTUTO …». Non è colpa vostra, e nel fascicolo non c'è nesso con voi. Gli aerei del Patto restano fuori dalla catena dell'I-HAWK, come prima: contro le ondate lavorano le altre difese (§10.20).

**L'ombra di un guasto annunciato.** Il centro riconosce un volo col risponditore guasto solo per posizione: un'eco senza risposta entro 15 km da dove il piano lo vuole (§10.2). Se quell'eco siete voi, il centro vi dà il suo nome, e dalla 0.102 lo dice anche alle batterie collegate, che non vi cercano. Un volo su duecento ha il guasto (STIMA): non è una tattica, è un caso.

**Il pilota di prova.** «Porta aperta» è guerra convenzionale, WEAPONS FREE, e nel suo cielo nessun aereo della NATO resta senza risposta davanti a una batteria: impronta **E85ECF44DFB52EC6**, 28 776 passi, PARZIALE 3, **invariata**. Un nastro di prima della 0.102.0 si rivede con la catena d'allora.

**Che cosa non c'è.** I corridoi veri. Le procedure di rientro degli amici e le fasce di quota (non trovate). Un collegamento che sbaglia traccia: l'identità arriva alla traccia giusta, o non arriva. Il battaglione come gradino a parte: il ritardo è uno solo, dal centro alla batteria. La portata del PAR e l'IFF della batteria (la correzione rimandata della 0.101.2) vengono dopo questo nodo.
