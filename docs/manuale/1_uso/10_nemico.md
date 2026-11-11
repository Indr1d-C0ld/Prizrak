# Capitolo 10 — Il nemico

*Stato: nel gioco dai nodi 4, 5 e 25 (difesa, batterie, centro di Lauda), 36 e 40 (occhi e colonne), 48–55 (cielo, quadri,
controllori, caccia, prove, pace e guerra), 57 (autenticazione) e 72 (E-3), fino alla versione 0.72.0; dalla 0.82.0 le armi della
NATO (§10.11); dalla 0.83.0 le contromisure (§10.12). Riferimenti:*
- *dossier 04 (radar e difesa aerea NATO), 05 (dottrina), 11 (aviazione NATO), 13 (forze del Patto), 23 (traffico, radio, QRA, prove) e 26 (autenticazione);*
- *il codice in `engine/app/`: `quadro_radar`, `controllore`, `caccia`, `difesa`, `prove`, `autenticazione`, `traffico_aereo`, `voli_vivi`, `colonne`;*
- *i dati in `data/scenari/slice_fulda.toml`, `data/traffico_aereo/militari.toml` e `rete.toml`, `data/sensori/awacs.toml`.*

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
| **Da vicino** | Il capo vi si mette di fianco, il gregario un miglio dietro. Dopo 15 s entro 600 m vi fotografa e vi chiama su 121,5 | Chiede che cosa fare; un sovietico decide in 1–3 minuti |
| **Poi** | Vi scorta. **Non spara** | Razzi davanti a voi, poi una raffica di sbarramento, poi in coda spara (§12.1.5) |
| **Il confine** | Non lo passa: quando ci arrivate, rientra | Lo stesso |
| **Autonomia** | 90 minuti gli F-15, 70 gli F-4 | 35–40 minuti i MiG, 60 i Mi-24 |

Le basi e i tempi sono in `data/traffico_aereo/militari.toml`: Bitburg e Soesterberg (F-15), Wildenrath, Neuburg e Wittmund
(F-4), Köthen (MiG-23), Holzdorf (MiG-21), Nohra (Mi-24). I tempi di Bitburg e della NVA sono testimonianze; gli altri STIMA.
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

**L'esito è un esito.** Il fuoco del caccia del Patto e i missili dei SAM dell'est non hanno traiettoria: un tempo e una
probabilità, che dà i danni delle schegge (capitolo 12, §12.1.5). Lo stesso vale per tutto quel che vi spara in questo capitolo,
salvo i MIM-23B delle batterie HAWK (capitolo 6, §6.3.1).

**Che cosa sentite.** Sul canale 19 e 20 le frasi della guida, se siete abbastanza alti da riceverle (capitolo 12, §12.1.5). Un
«TALLY ONE» o «BERSAGLIO IN VISTA» vuol dire che vi hanno visto. Su 121,5 la chiamata a un aereo non identificato.

## 10.4 La difesa a terra

Le batterie I-HAWK, la loro catena e i missili sono al capitolo 6, §6.3; il centro di Lauda al §6.3, e come lo si zittisce al
capitolo 12, §12.1.1. Qui le cose che stanno intorno.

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
una via sicura, vi chiedono il codice. Corridoi, vie sicure, codice di missione, codice d'emergenza, lampo (`D`), rollio d'ala e
rigore sono al capitolo 12, §12.1.1. Due cose da ricordare qui:
- **respinti, siete un ignoto come un altro:** numero di combattimento, caccia, razzi, raffica, fuoco; e i SAM dell'est, che in pace
  lanciano solo dopo che il caccia ha già sparato;
- **il lampo emette:** sotto i 150 km dal confine lo sente anche la NATO, ed è una prova (§10.6).

**Il Parol'.** Il selettore IFF su `F9`, acceso col codice del giorno, vi fa rispondere agli interrogatori dei nostri: per ZGS siete
un «proprio» e la traccia non resta ignota. La NATO non lo sente. La lista del blocco (`V`) chiede IFF SPENTO al decollo.
Dalla 0.78 potete anche **interrogare** voi, col tasto `/`: risponde chi ha il Parol', e chi non risponde resta ignoto. Ma
l'interrogazione emette, e i posti d'ascolto la sentono (capitolo 9, §9.14.6).

**I SAM dell'est** (*nodo 54*). Kub a Ohrdruf e Weimar, Krug a Gotha e Sondershausen, posizioni STIMA. Accendono il radar di tiro
quando c'è un numero di combattimento sul Prizrak a portata, e la Beryoza li sente come aggancio. Lanciano 6 s dopo l'aggancio, uno
alla volta, solo dentro i loro limiti:

| | Kub | Krug |
|---|---|---|
| Distanza | 4–25 km | 9–50 km |
| Quota sul sito | 20–8000 m | 250–24 000 m |
| Missili | 6 | 8 |

Sono numeri del file (`militari.toml`), STIMA. Il colpo è un esito, senza traiettoria. I siti non si possono colpire.

**Una missione di guerra in un teatro ancora in pace** (la prima «Porta aperta», o una dell'editor con la situazione di guerra) ha
il cielo aperto, e lì i nostri non vi tolgono più dalla lista: se ZGS vi ha ignoto, i caccia si alzano e i SAM non aspettano. Il
Parol' e il codice giusto vi salvano dai vostri. Quando il teatro è in guerra il cielo è chiuso (§10.8), e i nostri non vi chiedono
più niente.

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

Quando **il teatro è in guerra aperta** il cielo è chiuso: niente civili, niente militari in pace, e con loro niente quadri,
controllori, caccia d'allarme, SAM dell'est e autenticazione. Restano le batterie, il centro di Lauda, i radar e l'E-3.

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

- **CAP:** nessun caccia in pattuglia. La pattuglia di giorno compare solo come notizia, nei giorni dopo una crisi.
- **I caccia NATO** dalla 0.82 hanno le armi e le usano secondo lo schema del §10.11; in guerra aperta però non si alza nessuno, perché il cielo è chiuso.
- Nessuna azione dei caccia oltre identificare, scortare, difendersi e, dove lo schema lo permette, sparare: niente atterraggio imposto, niente scorta fino a terra.
- Un solo controllore per centro, senza settori né stanchezza; all'est la chiamata di un controllore resta un fatto, senza seguito.
- Dalla 0.82 l'illuminatore dell'I-HAWK può prendere l'eco sbagliata fra due aerei a meno di 400 m (una volta su tre, STIMA), e il missile va su quella; non ci sono radar sul Baltico né oltre il bordo est.
- Il corridoio concordato per i caccia del Patto c'è nel codice, ma nessuna missione lo usa.
- Le colonne dalla 0.82 rispondono con le armi di reparto solo se attaccate (§10.11); Stinger e Gepard ci sono, ma fermi nelle loro posizioni.
- Il TPS-43E e il centro non si spostano; i siti dei SAM dell'est non si colpiscono.
- Missioni di sola ricognizione e fotografia in pace: ancora no.

## 10.11 Le armi della NATO: che cosa spara, quando, e come si evita che succeda

*Dalla 0.82.0 (nodo 82, regola `nato_082`). Riferimenti: dossier 30 (armi e ingaggio NATO, 1986); `engine/app/nato.*`,
`data/scenari/nato_fulda.toml`, `data/armi/`. Volume 2, capitolo E4, §E4.3.18–§E4.3.21; volume 3, capitolo 5. Lo schema qui sotto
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
e il Roland (bande troppo alte o troppo basse), né il FAAR. **Non c'è un avvisatore di lancio**: un missile infrarosso non
avverte nessuno.

**Nel debriefing** ogni reparto che vi ha sparato ha la sua riga: chi, con che cosa, da che distanza, **con quale permesso**
(«autodifesa: il reparto è stato attaccato», «WEAPONS TIGHT: ostile, ha attaccato forze amiche», «WEAPONS FREE…») e com'è
finita. Nel registro degli eventi ci sono anche quelli che vi tenevano e non hanno sparato.

**Che cosa non c'è ancora.** Le contromisure ci sono dalla 0.83 (§10.12). Mancano le difese e le armi del Patto con la
traiettoria vera (nodo 84); le regole e le conseguenze per un civile colpito per errore; i pezzi del corto raggio non si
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

**Che cosa non c'è ancora.** Le contromisure delle difese e degli aerei del Patto (nodo 84); un bengala che impedisca
l'aggancio prima del lancio (lo rompe solo in volo); le batterie che cambiano bersaglio se disturbate; i falsi allarmi
dell'avvisatore dal Sole e dagli incendi; i caccia che lanciano chaff al solo aggancio.
