# Capitolo 9 — Le armi

*Stato: nel gioco la KAB-500L col laser della torretta, le baie e i danni al sito I-HAWK (nodo 5 del motore,
3/11/2026); dalla 0.75 il carico di missione scelto prima del decollo, con masse e baricentro veri, il serbatoio di baia e il
getto d'emergenza (§9.9); dalla 0.76 la stazione scelta, lo sgancio armato delle bombe libere e frenate col vento misurato,
ПР e ОТВ, il grilletto a due scatti e lo sportello in AUTO (§9.10–§9.12). Riferimenti:*
- *dossier 29 §12–§14 e 21 §10, il lotto, le date, le baie, il serbatoio, i comandi in cabina; i dati in
  `data/aerei/prizrak/baie.toml`;*
- *dossier 03 §2.8 e §8.1, la KAB-500L e il suo cercatore;*
- *dossier 16 §2 e §9.4, scoppio, schegge e danni a una batteria HAWK; dossier 31 §2, §4 e §5, schegge contro materiali, fuoco e componenti (dalla 0.74);*
- *dossier 17 §8.5, sganci in volo livellato e in cabrata;*
- *`docs/02_concept_torretta_ottica.md` §2 e §5, baie, laser e sequenza d'attacco;*
- *i dati in `data/armi/kab500l.toml` e `data/danni/sito_ihawk.toml`, controllati da `tools/armi/traiettorie.py`.*

## 9.1 Che cosa portate

Il carico **consigliato** di ogni missione, quello con cui si decolla se non lo cambiate, è **una KAB-500L in ognuna delle due
baie principali, un R-73 in ognuna delle due laterali e 150 colpi** nel cannone: la configurazione con cui sono misurate le
prestazioni dell'aereo (volume 2, capitolo B1). Le KAB-500L sono bombe da 534 kg a guida laser semiattiva. Le guida la macchia del
laser della torretta (capitolo 7): voi illuminate il bersaglio, la bomba ci cade sopra. Prima del decollo il carico si cambia
nella schermata del carico (§9.9), fra le armi in servizio alla data della missione. **Dalla 0.76 si sganciano armate la
KAB-500L e le bombe libere e frenate** (§9.10); le bombe guidate TV e i missili pesano, spostano il baricentro e cadono col getto
d'emergenza, ma si lanciano coi nodi 77 e 81; lo sportello del cannone si apre (`U`, e in AUTO col primo scatto, §9.12), ma il
cannone spara col nodo 79. Chaff e bengala si lanciano e
le cartucce calano, ma i missili non li sentono ancora (capitolo 2, §2.9).

## 9.2 Le baie

| Comando | Tasto | Gamepad |
|---|---|---|
| Baie aperte / chiuse | `B` | pressione della levetta sinistra |

- Aprire o chiudere le baie richiede **2,5 secondi**. Sull'indicatore di firma: BAIE CHIUSE, BAIE IN MOTO, BAIE
  APERTE; sul pannello completo (F7) il selettore va su APR quando le aprite a mano, resta su AUT nello sgancio
  automatico.
- **Il prezzo è la firma.** Dal primo istante di apertura all'ultimo di chiusura la vostra firma radar è **10 volte**
  più grande davanti e **circa 50 volte** dai lati e da sotto (capitolo 6). Aprite all'ultimo, chiudete subito.
- **Le baie coprono la torretta.** Aperte (o in moto) nascondono gli angoli in avanti fino a 35° sotto l'orizzonte
  entro 20° d'azimut: l'MFD della torretta mostra «MASCHERATA» e il laser non arriva al suolo. Guardate il bersaglio
  prima di aprire, o da più in basso.
- **Sgancio automatico.** Se premete lo sgancio con le baie chiuse, le baie si aprono, la bomba parte appena sono
  aperte e un secondo dopo si richiudono da sole. Le baie aperte a mano restano aperte finché non premete `B`.

### 9.2.1 Il getto d'emergenza

| Comando | Tasto | Cabina |
|---|---|---|
| Getto d'emergenza dei carichi | `Alt+B`, **due volte entro 2 secondi** | pulsante a strisce sotto coperchio, pannello basso (F7): due clic |

Serve ad alleggerire l'aereo quando conta solo tornare: prima di un atterraggio sulla pancia, con un motore perso, con la
struttura che scricchiola. La prima pressione alza il coperchio («GETTO: COPERCHIO ALZATO»), la seconda entro 2 secondi lo
avvia. Le baie si aprono (2,5 s), le armi di tutte e quattro le baie partono **una ogni 0,15 secondi**, a coppie una per lato
perché l'aereo resti in equilibrio, e un secondo dopo l'ultima le baie si richiudono. Il getto è sempre **«на невзрыв», non
armato**: le spolette non si armano e le armi arrivano a terra inerti (nel registro: «A TERRA, INERTE»). Non serve l'armamento
inserito. Il serbatoio di baia non si sgancia e resta a bordo. Con le ruote a terra il getto è negato, come i circuiti d'arma col
carrello compresso dei caccia sovietici.

Le baie aperte costano firma come in ogni sgancio. E un'arma sovietica caduta intatta in un campo dell'Assia è una prova: il
mondo non la cerca ancora, ma il manuale non vi promette che resti così.

## 9.3 Il laser

| Comando | Tasto | Gamepad |
|---|---|---|
| Designatore acceso / spento | `L` oppure `Invio` del tastierino | B |

- Funziona solo con la **torretta fuori** (`T`, 4 s). Rientrando, si spegne.
- La **macchia** cade dove guarda la linea di mira vera della torretta, cioè sul punto del terreno su cui è
  stabilizzata. Sull'MFD il centro del reticolo lampeggia in un puntino pieno quando la macchia è al suolo.
- **Il calore.** Il laser scalda: ogni secondo acceso è un secondo di calore, fino a **40 s**. A 40 s si spegne da solo
  e resta bloccato finché non si è raffreddato del tutto: **60 s**. Spento prima, smaltisce il calore con lo stesso
  ritmo (40 s di calore in 60 s). Sull'MFD della torretta, in basso a sinistra: «LASER PRONTO», «LASER 23» (i secondi che
  restano), «RAFFR 41» (i secondi di raffreddamento); lungo il bordo sinistro, la barra del calore. La spia LAS
  dell'indicatore di firma è accesa finché il laser lo è.
- **Quando accenderlo.** La KAB guida solo negli ultimi secondi: bastano **12 s** di macchia prima dell'impatto.
  Accendete dopo lo sgancio e dopo aver richiuso le baie, non prima.

## 9.4 La KAB-500L

| Dato | Valore |
|---|---|
| Massa | 534 kg (dalla 0.73; prima 525), testata di 360 kg, 145 kg di TNT equivalente nello scoppio (dalla 0.74; prima 159) |
| Cercatore | laser semiattivo, vede la macchia entro 30° dalla sua direzione di volo |
| Guida | navigazione proporzionale, al più 4 g, finezza massima 2 (STIMA, §9.5): la portanza costa velocità, quindi non plana |
| Sgancio | da 200 m a 5000 m sul terreno; sotto o sopra lo sgancio è negato («SGANCIO NEGATO: QUOTA…») |
| Spoletta | a impatto, armata un secondo dopo lo sgancio (se tocca prima il registro scrive «IMPATTO KAB N. 1 INERTE: SPOLETTA NON ARMATA»); sul tetto di una casa scoppia sul tetto |

Dove arriva, a 950 km/h, senza eiettore e in aria standard senza vento (dossier 17 §8.5; li verifica `tools/armi/traiettorie.py` e li riproduce il motore, volume 2, capitolo D1). Nel gioco la bomba esce dalla baia con **4 m/s** verso il ventre (dalla 0.73; prima 6 m/s), e cade circa 90 m prima e 0,4 s prima:

| Sgancio | Distanza | Caduta |
|---|---|---|
| livellato a 500 m | 2,55 km | 10,3 s |
| livellato a 1000 m | 3,56 km | 14,7 s |
| livellato a 3000 m | 5,97 km | 26,0 s |
| livellato a 5000 m | 7,59 km | 34,1 s |
| cabrata a 4 g da 120 m fino a 15° | 3,77 km | 16,1 s |
| cabrata fino a 20° (sgancio a 261 m) | **4,58 km** | **20,5 s** |
| cabrata fino a 30° | 5,81 km | 28,9 s |
| cabrata fino a 45° | 6,50 km | 40,2 s |

**L'aria del giorno.** Dalla 0.73 la bomba vola nell'aria vera: la temperatura del giorno cambia la densità, e d'estate la bomba va più lontano che d'inverno (fino al 15% di densità fra −10 e +30 °C al suolo). Il **vento** medio della missione la sposta: una KAB senza guida da 3000 m a 800 km/h con 10 m/s di vento di traverso cade 25 m sottovento. L'indice di sgancio e il consenso **non conoscono il vento**: la KAB guidata lo corregge finché vede la macchia, ma senza laser la riga LUN non ne tiene conto. In «Porta aperta» non c'è vento medio.

La cabrata a 20° è la manovra della slice: arrivate bassi a 120 m, a 5,4 km dal bersaglio tirate 4 g, a 20° di
salita sganciate (siete a circa 260 m), richiudete, virate e illuminate.

## 9.5 Lo sgancio e l'indice nell'HUD

| Comando | Tasto | Gamepad |
|---|---|---|
| Sgancio | `Spazio` | pressione della levetta destra |

Finché c'è una bomba nelle baie, in modo ATT (torretta fuori) o a baie aperte, l'HUD mostra l'**indice di sgancio**. Con la torretta dentro e le baie chiuse è spento, per non sporcare il vetro durante la navigazione. Con la torretta guasta resta il cerchio, per lo sgancio senza guida.
- un **cerchio** dove cadrebbe ora la bomba senza guida, ricalcolato dieci volte al secondo con lo stesso modello che
  la fa volare;
- una **linea tratteggiata** dal cerchio al **quadrato** dell'obiettivo (capitolo 3, §3.5), quando si vedono entrambi;
- sotto, tre righe. «**CADUTA 20,5 S**»: quanto durerebbe la caduta. «**LUN −340 LAT +80**»: gli scarti dell'impatto dal bersaglio, in metri (oltre il chilometro, in km: −9,0K). **LUN** è lungo la rotta: negativo, la bomba cadrebbe corta; positivo, lunga. **LAT** è di lato: positivo, cadrebbe a destra. L'ultima dice che cosa fare:

| Riga | Che cosa vuol dire |
|---|---|
| **SGANCIO TRA 00:37** | mancano tanti secondi, in volo diritto a questa velocità |
| **VIRA A DESTRA**, **VIRA A SINISTRA** | senza guida la bomba cadrebbe a lato oltre la finestra: su questa rotta l'HUD non dà il consenso |
| **TORRETTA NON TIENE: CABRA** | la bomba ci arriverebbe, ma lasciando la cloche da qui la torretta perderebbe la macchia: fuori dal brandeggio, o più veloce dei suoi 15°/s |
| **OLTRE** | il punto buono è passato |
| **SOTTO 200 M**, **SOPRA 5000 M** | l'altezza sul suolo è fuori dai limiti dell'arma: lo sgancio verrebbe negato |

- **«SGANCIO»** lampeggia in grande quando il computer ha **simulato lo sgancio di adesso**, con lo stesso modello che fa volare la bomba, e la bomba cade sul punto. Lo fa dieci volte al secondo, in due casi: col laser acceso subito e col laser a T−12 s, e li vuole buoni entrambi. Tirando in cabrata il cerchio corre in avanti verso il quadrato.

**Che cosa suppone.** Che premiate adesso, che le baie si richiudano un secondo dopo lo sgancio e che dopo **lasciate la cloche**: 1 g, senza virare, con la salita che si incurva e la velocità che cala. La torretta deve tenere il punto dentro il brandeggio e sotto i suoi 15°/s, e il laser non deve superare i 40 s di calore. A baie chiuse conta i 2,5 s in cui si aprono: il cerchio sarà più avanti. Sotto i 430 km/h al suolo non dà il consenso, perché lì l'aereo cade e il volo previsto non vale. Se la torretta non ce la fa, l'HUD scrive TORRETTA NON TIENE: CABRA, per esempio in volo livellato sotto i 900 m a 850 km/h, dove sorvolando il bersaglio la linea di mira gira troppo in fretta.

**Che cosa non può sapere.** La manovra che farete. Salire a 45° come fa il pilota di prova va bene: nessun falso. Se **dopo lo sgancio tornate livellati o scendete**, il consenso non vale: bassi, la torretta non regge il sorvolo. Lo stesso vale per le baie aperte a mano che dimenticate di chiudere, che coprono la linea di mira (§9.2). In volo livellato sotto i 900 m la torretta non regge il sorvolo: se la previsione la perde prima dell'impatto il consenso non c'è, per la stessa ragione che trovate qui sotto per il suolo. Misurati, da 600 a 1200 m, 687 sganci caduti con 0 falsi, salvo 14 con le schegge di un Hawk che bloccano la baia aperta.

**Col SAU che segue il suolo.** Se è il SAU a seguire il suolo, la simulazione vola il profilo del Relyef, con le sue salite, i suoi carichi e la velocità tenuta, per il solo terreno: torri e ciminiere non le guarda. Il rischio è la linea di mira: passando sul punto bassi, la torretta non regge, il laser resta acceso e la macchia cammina, con la bomba dietro. Quindi **non c'è consenso sotto gli 800 m** seguendo il suolo. Scollegato il SAU con la cloche, si torna alla supposizione di 1 g. Misurati, sganci veri su punti e regolazioni diverse: a 800 m 38 consensi, a 1000 m 358, a 1500 m 344, a 2000 m 344, a 3000 m 351, tutti entro 0,9 m. Prima, a 600 m, 68 consensi su 70 erano falsi, fino a 412 m.

**Il margine.** Il consenso vale solo se la simulazione va bene anche premendo 200 m prima: al bordo corto della finestra è troppo sensibile. Il pilota di prova è rimasto identico. Misurato dalla sonda della sessione dei post, 144 sganci per modo premendo alla prima luce: prima 55, 45 e 18 falsi, fino a 308 m, ora 12 per modo, fino a 17 m, tutti su un unico punto di terreno uniforme, dove l'area va alla deriva. Il laser acceso insieme al tasto a baie chiuse scalda per i 2,5 s in cui si aprono, e ora si conta.

**In cabrata.** Il consenso non dipende più dalla sola distanza: con 19° di salita e 1130 km/h al suolo copre il cerchio da 3100 m prima a 1460 m oltre il bersaglio. Durante una tirata continua il cerchio corre di più di un chilometro al secondo, e il consenso dura meno di un secondo (circa 1 s al pilota di prova, a manetta piena). **Smettete di tirare e avete molti secondi**: a 1130 km/h 11–12 s tenendo 15°, 8–11 s a 19°, quasi 8 s a 25°. Sopra i 30° di salita il consenso si fa stretto e a 45° non c'è più: lasciata la cloche, la salita continua a incurvarsi e la torretta perde il punto. A 34° non fidatevi troppo: lasciando la cloche, in una griglia più fitta, 18 consensi su 352 sono falsi, fino a 190 m.

**Senza laser** (in raffreddamento, RAFFR sull'MFD) non si guida niente. La finestra è di **±50 m** attorno al cerchio, e la riga LUN dice dove cadrà davvero la bomba.

**La finestra, come stima.** Sulla pagina ARMA (capitolo 7, §7.5) e per le righe SGANCIO TRA e OLTRE resta una tabella, per il volo diritto e livellato. Decide sempre la simulazione, quindi il conto alla rovescia può sbagliare di un secondo e la tabella può non coincidere con «SGANCIO». A 800 km/h al suolo o più:

| Caduta senza guida | Circa da | Il bersaglio oltre il cerchio | Il bersaglio prima del cerchio | Di lato |
|---|---|---|---|---|
| 14 s | 1000 m | 2000 m | 1000 m | 750 m |
| 17 s | 1500 m | 2500 m | 1000 m | 1000 m |
| 20 s | 2000 m | 2750 m | 1000 m | 1400 m |
| 25 s | 3000 m | 3000 m | 1000 m | 1600 m |
| 30 s | 4000 m | 2500 m | 1000 m | 1800 m |
| 34 s | 5000 m | 2000 m | 1000 m | 1800 m |

Più piano si stringe: con k = velocità/800 km/h, il primo limite si moltiplica per k³, il secondo per k², il lato per k. Più si è di lato, più si stringe anche lungo la rotta.

**Rimisurata alla 0.73**, con l'eiettore a 4 m/s, la bomba di 534 kg e l'aria del giorno: 5940 sganci veri sulla stessa griglia, e 2970 con la balistica di prima per confronto. Con lo stesso criterio, a 1000, 2520 e 4800 m le due finestre coincidono: la differenza sta sotto i 125 m lungo la rotta e i 200 m di lato della griglia, e la tabella resta.

**Che cosa è misurato.** Sganci veri col motore, contati come falsi se il consenso c'era e la bomba cade oltre 5 m:

| Griglia | Sganci | Consensi | Falsi | Peggiore |
|---|---|---|---|---|
| Volo diritto, circa 800 km/h, da 1000 a 4800 m | 5940 | 2304 | 5 | 6,6 m |
| Dodici punti del teatro, laser a T−12 | | 1700 | 0 | 0,9 m |
| Dodici punti del teatro, laser subito | | 1700 | 2 | 6,2 m |
| Da 430 a 1030 km/h, altre quote, altri punti | 9120 | 3854 | 12 | 67 m |
| Cabrata, 5 salite e 3 velocità, poi lasciando la cloche | 1620 | 288 | 5 | 80 m |
| Stessa griglia, poi salendo a 45° | 1620 | 288 | 0 | sotto i 5 m |
| Stessa griglia, poi tornando livellati | 1620 | 288 | 72 | 1229 m |
| Cabrata con altri valori, lasciando la cloche | 216 | 120 | 0 | sotto i 5 m |

Questa tabella è misurata prima del margine dei 200 m, che può solo togliere consensi al bordo corto: i conteggi possono essere un po' più alti del vero.

Sono **misure del motore, non dati storici**, e dipendono da una **STIMA**: la finezza massima 2 della bomba, per cui non ci sono dati pubblici. Non vanno prese per le prestazioni della KAB-500L vera. Il consenso è prudente: nella griglia in volo diritto, su 2830 sganci caduti bene l'HUD ne aveva approvati 2299. Anche **OLTRE** può essere prudente: in cabrata 34 su 492 cadono comunque bene, lasciando la cloche.

Fuori finestra la bomba manca davvero: da 2000 m e 5000 m prima cade a 3,4 km dal bersaglio, da 1000 m e 5000 m prima a 3,5 km, da 2000 m e 1500 m oltre a 1,5 km; a 600 m in volo livellato, con la torretta che non regge, a 128 m. Prima di questa versione il consenso era un cerchio di ±250 m, una regola di gioco, e la guida era gratis: da 1000 m la bomba planava per 8 km.

Con una bomba in volo, l'ultima riga diventa **KAB T−18**, i secondi all'impatto della prima che cade, con una **G** quando il cercatore vede la macchia. Negli ultimi 12 secondi, se non c'è una macchia, lampeggia **KAB SENZA LASER**.

Le bombe rimaste sono sulle strisce delle viste alta, sensore e carta e sul selettore delle stazioni (F7: B1, B2; la
prima parte dalla baia 1). Sull'MFD della torretta, per ogni bomba in volo: «KAB T+8» (secondi dallo sgancio), con una
G quando il cercatore vede la macchia; a sinistra «T-12», i secondi all'impatto della prima che cade, stimati (capitolo 7,
§7.5, che dice anche della pagina ARMA e di AUTO, il laser che si accende da solo a T−12 s).

### 9.5.1 Tenere la macchia fino all'impatto

La bomba guida solo se vede la macchia, e la macchia sta dove guarda la torretta. Tre cose la fanno scappare (le
prove del nodo 6 le hanno trovate tutte):
- **Le baie aperte** coprono la torretta in avanti e in basso (MASCHERATA): richiudetele appena la bomba è partita.
- **Il sorvolo.** Passando sopra il bersaglio la linea di mira gira di V/h radianti al secondo: a 600 m e 950 km/h
  sono 25°/s, più dei 15°/s del brandeggio. La torretta resta indietro e la macchia corre sul terreno, e la bomba le
  va dietro. La bomba vola più lenta dell'aereo: se dopo lo sgancio andate dritti, sorvolate il bersaglio poco prima
  dell'impatto. L'HUD lo avverte prima dello sgancio: «TORRETTA NON TIENE: CABRA» (§9.5).
- **La linea di mira radente.** Bassi e lontani, il raggio sfiora il terreno: la macchia finisce sul primo rilievo
  davanti al bersaglio, anche centinaia di metri prima.

Che cosa funziona: dopo lo sgancio in cabrata, **continuate a salire ripidi** (40–45°) verso il bersaglio e togliete
manetta. Restate dietro la bomba, il bersaglio resta davanti e sotto, e la linea di mira gira piano. Il prezzo è
l'altezza: siete visibili ai radar della batteria per quei venti secondi. Se la bomba mette fuori uso l'HPI che vi
illumina, i suoi missili perdono la guida.

*Perché non si vira via.* In coda, a bassa quota, il bersaglio è a −175° circa, oltre i −160° del brandeggio, che è quello vero della Kaira. La
scelta è presa (4/11/2026): i limiti restano realistici, e la tattica è questa.

## 9.6 Che cosa fa una KAB a una batteria HAWK

*Dalla 0.74 (nodo 74) il danno è quello del volume 2, capitolo E1: le schegge vere della testata e i pezzi dentro ogni elemento.* La
bomba ha 180 kg d'esplosivo in 180 kg d'acciaio: circa 24 000 schegge che partono a 2200 m/s in un anello attorno alla bomba, più
fitte di lato. Ogni elemento della batteria ha una pelle e dei pezzi dietro: un radar ha il riflettore e l'elettronica, un generatore
il motore e il gasolio, un lanciatore i missili. Una scheggia che passa la pelle e arriva al pezzo con abbastanza energia lo può
rompere; un pezzo rotto mette fuori uso l'elemento, il gasolio forato può prendere fuoco. Con la KAB del pilota di prova sull'HPI della
sezione A vanno fuori uso l'HPI, il generatore a 23 m e il PAR a 53 m; il CWAR e tre lanciatori restano danneggiati. La tabella e il
paragrafo qui sotto valgono per la 0.73 e per i nastri di prima.

La bomba scoppia sul primo oggetto che incontra o al suolo. *Dal nodo 43* ogni elemento della batteria è un corpo con la sua massa e il suo volume, come il resto del mondo (dossier 16): il soffio rompe ciò che è molto vicino, le schegge (circa 6500 oltre i 10 g) arrivano fino a 200 m e, poche, a 400. Dietro un terrapieno o un altro corpo più alto della linea di tiro la pressione è la metà e le schegge un decimo. L'esito di ogni elemento si estrae una volta per colpo.

| Elemento | Metà probabilità di fuori uso, allo scoperto, con una KAB-500L, a | Che cosa succede se è fuori uso |
|---|---|---|
| PAR | 50 m | il radar si spegne: niente più scoperta da lui |
| CWAR | 42 m | il radar si spegne: niente più scoperta da lui |
| HPI | 46 m | **non illumina più**: i missili della sua sezione perdono la guida, la sezione non ingaggia |
| BCC con l'ICC | 61 m | se è l'unico, la batteria non valuta più bersagli nuovi |
| lanciatore M192 | 37 m | i suoi missili sono persi; spesso prende fuoco |
| generatore | 39 m | prende fuoco (per ora senza altre conseguenze) |
| camion M35 | 62 m | prende fuoco |
| terrapieni | — | non si rompono |

Le distanze vengono dal volume di ciascuno e dalla densità di schegge; che una su quattro basti è una stima. Fino a circa il doppio di quella probabilità l'elemento può restare solo **danneggiato**: il registro lo annota («DANNEGGIATO»), ma per ora continua a funzionare come prima. Una KAB sull'HPI della sezione A lo distrugge sempre, e quasi sempre il generatore a 23 m. Il PAR a 53 m cade poco meno di una volta su due, il CWAR a 87 m una su sette, l'HPI della sezione B a 120 m una su dieci: di solito la batteria resta con una sezione, e per chiuderla serve la seconda bomba, ma la fortuna esiste.

Gli elementi fuori uso diventano **relitti** anneriti e piegati, e ogni relitto fa una colonna di fumo nero che il
vento piega; generatori, lanciatori e camion esplodono anche in una palla di fuoco. L'esito di ogni colpo compare per qualche secondo nell'HUD e resta nel registro della missione.

## 9.7 Esplosioni, fumo e scie

Gli effetti usano la rampa del fuoco della palette (tavola 9):
- la **palla di fuoco** scorre dal bianco al giallo, all'arancio, al rosso e diventa fumo; a terra solleva una nube di
  polvere e terra che dura mezzo minuto;
- lo **scoppio di un MIM-23B** in aria è più piccolo, con una nube grigia che resta un quarto di minuto;
- la **scia del MIM-23B** è bianca, sbuffi ogni trentesimo di secondo per tutta la combustione (26 s), che restano
  20–30 s: da lontano vedete da dove arriva e dove va;
- la **fiamma all'ugello** è un punto giallo finché il motore brucia;
- il fumo è a retino, più rado ai bordi e col tempo, e si confonde nella foschia con la distanza; il terreno e i
  modelli lo coprono.

## 9.8 Che cosa non c'è ancora

- Tremolio della macchia, codici del laser, telemetro, fumo che ferma il laser. Nubi e foschia fitta lo fermano già
  (capitolo 12, §12.1.4).
- Autopilota d'attacco, salva di due bombe.
- Effetti sugli elementi del sito danneggiati ma non distrutti: dalla 0.74 i loro pezzi restano rotti, e un secondo colpo li trova
  così, ma l'elemento funziona finché un pezzo che conta non è perso. I danni al Prizrak contano già (capitolo 3, §3.6.1).
- Altre bombe guidate e missili **in cabina** (KAB-500Kr, KAB-1500L, Kh-29, Kh-58 col nodo 77; aria-aria col nodo 81) e il tiro del
  cannone (nodo 79): il motore li fa volare e si caricano, ma non si lanciano. L'effetto di chaff e bengala sui missili.
- La voce di bordo parlata: le frasi ci sono, in coda e sull'HUD, ma i suoni no (§9.11).
- Il rimbalzo delle bombe sganciate basse; che cosa fa al bersaglio una bomba scoppiata dentro un edificio o sotto terra
  (nodo 74): oggi lo scoppio vale come in superficie, nel punto dove avviene.

## 9.9 Il carico: la schermata prima del decollo

Dal briefing, il cartellino **CARICO E INTERFACCIA** sul tavolo, sopra l'ordine, o il tasto `0`, aprono il foglio del carico.
`Invio` (o DECOLLO) decolla con quel carico; `Esc` (o TORNA AL BRIEFING) torna all'ordine e il carico resta quello scelto.
Le frecce su e giù scelgono la riga, a sinistra e a destra la cambiano; col mouse, un clic a sinistra della metà di una riga
torna indietro, a destra va avanti. CARICO CONSIGLIATO rimette quello della missione e l'interfaccia di serie.

**Le armi e le date.** Si vedono solo le armi del lotto (dossier 21 §10.1) **in servizio il giorno della missione**: dove si sa
solo l'anno, dal primo gennaio. Il 17 ottobre 1986 c'è quasi tutto; manca la KAB-1500L, dal 1987. In una missione del 1983 non ci
sono R-73, KAB-500Kr, R-27R, FAB-500ShL né il cannone, che è del 14 aprile 1984. Fuori dal lotto per scelta: cassette e
dispensatori, R-27T, R-24, le armi della rotaia APU-68 (Kh-25M, Kh-27PS, Kh-23), la KAB-1500TK.

**Le baie.** Solo interne, niente piloni:

| Baia | Dove | Regge | Che cosa ci va |
|---|---|---|---|
| B1, B2 principali | sotto la fusoliera, 0,32 m dietro il baricentro, a 0,85 m dall'asse | 1600 kg | bombe, bombe guidate, Kh-29, Kh-58, R-27R; oppure il serbatoio di baia |
| L1, L2 laterali | 3,8 m davanti al baricentro, a 1,4 m dall'asse | 200 kg | un R-73 o un R-13M, due R-60M, sul trapezio |

Per ogni baia tre righe: **l'arma** (o VUOTA, o il SERBATOIO), **quante** (la riga dice anche quanto pesa la baia contro quanto
regge: una baia piena di OFAB-100-120 ne prende 11, non 12, per il peso), e **la scelta** dell'arma: il **codice laser** K1–K5 per
le armi a guida laser (di serie K2, quello della pagina LASER), la **banda della testa** (A, A', B, C) per la Kh-58. Codici e
teste sono solo dati fino al nodo 77: oggi la KAB-500L vede la macchia comunque. Nel peso di una baia contano gli adattatori: 120
kg per ogni missile su eiettore, 34 kg per il trapezio di una laterale, 60 kg per la trave multipla oltre tre bombe. Restano a
bordo quando le armi se ne vanno.

**Il cannone.** I colpi (0, 50, 100 o 150; 0,832 kg ciascuno) e il nastro: MISTO (OFZ, OFZ, BR, di serie, senza traccianti), ALTO
ESPLOSIVO, PERFORANTE, CON TRACCIANTI. Il nastro serve al nodo 79; i colpi pesano già.

**Il serbatoio di baia.** Prende il posto del carico di una baia principale: 1600 kg col guscio, 1450 kg di carburante. Si
**consuma per primo**: finché ha carburante, i serbatoi dell'aereo non scendono (la pagina ARMA dice SB e i chili rimasti). Non si
sgancia, non apre le porte, non aggiunge firma. Un serbatoio solo **sbilancia di lato**: pieno, sposta il baricentro di circa 5 cm
verso la sua baia e l'aereo tende a rollare da quella parte, finché il comando di volo lo compensa.

**I totali.** In fondo al foglio il carico in kg, la massa al decollo e **lo spostamento del baricentro** rispetto al carico
consigliato, in percentuale della corda media (+ è avanti) e in centimetri di lato (+ è a destra). Col consigliato è zero: è il
carico su cui sono tarati il modello di volo e il comando. Una KAB-500L sganciata dalla B1 sposta il baricentro di 2 cm a destra
e lascia un piccolo rollio da compensare; per questo le KAB partono dalla B1 e poi dalla B2, e il getto va a coppie.

**L'interfaccia al decollo.** Le ultime sette righe dicono da che cosa parte la cabina: le pagine dei due MFD, quale MFD è attivo,
la scala della carta (10, 20, 40, 80 km), le minacce sulla carta, il goniometro, la vista. Di serie CART e TV, il destro attivo,
40 km, minacce e cornice accese, vista frontale. Valgono a ogni decollo finché non le cambiate.

**Sul nastro.** Carico e interfaccia vanno sul nastro del volo (capitolo 15): un volo si rivede col carico con cui è stato volato,
anche se cambiano i consigliati. I nastri di prima della 0.75 si rivedono come allora: col carico fisso di 1391 kg, due KAB-500L,
e l'interfaccia di serie.

## 9.10 La stazione scelta e le bombe libere e frenate

*Dalla 0.76 (nodo 76, regola `aggancio_076`; `docs/08_progetto_puntamento_e_cannone.md` §5). I numeri senza fonte sono PROPOSTA DI
GIOCO o STIMA, come scritto.*

**La stazione.** Il selettore **STAZ.** del pannello ARMAMENTO (F7), che prima non era collegato, e il tasto **ARMA** della
pagina ARMA scelgono la stazione: **B1**, **B2**, **L** (le due laterali insieme) o **CAN** (il cannone). L'arma è quella della
stazione; se la stazione è vuota, la prossima che ha qualcosa, B1, B2, poi le laterali. Così, con due KAB-500L, dopo la prima
tocca alla seconda come prima. L'HUD scrive in alto a sinistra il modo e l'arma: «ATT-ZEM FAB-500 M-62 ×3».

**Il modo dell'HUD** lo decide l'arma (08 §5.1, come sul MiG-29):

| Modo | Quando |
|---|---|
| **NAV** | nessuna arma, torretta dentro |
| **ATT-ZEM** | un'arma aria-terra, o il cannone con ВОЗД.–ЗЕМЛЯ su ЗЕМЛЯ: il cursore dell'HUD (capitolo 7, §7.8), l'indice, ПР e ОТВ |
| **ATT-VOZ** | un missile aria-aria (R-73, R-60M, R-27R), o il cannone su ВОЗД.: per ora solo il nome, i sensori arrivano col nodo 78 |
| **ВПУ** | il primo scatto del grilletto tenuto (§9.12) |
| **СЕТКА** | la griglia (`\`): in millesimi, centrata sull'asse, al posto del resto |

**Lo sgancio.** `Spazio`, come per la KAB-500L. Con le baie chiuse le apre e lo sgancio aspetta i 2,5 s. Le bombe libere e
frenate partono dall'eiettore della loro baia con la velocità al suolo dell'aereo. Sulla pagina ARMA:

| Tasto | Che cosa sceglie |
|---|---|
| **М1, М2, М4, МTUT** | quante a ogni pressione: una, due, quattro o tutte quelle della stazione, **una ogni 0,1 s** (PROPOSTA DI GIOCO). Fra le laterali, da quella che ne ha di più |
| **МГН / ЗАМ** | la spoletta: istantanea, o ritardata di 0,08 s (STIMA [B], dossier 29 §6.3: 0,05–0,1 s), se la bomba ha i due modi |
| **ВЗР / НЕВ** | ВЗРЫВ: armate; НЕВЗРЫВ («на невзрыв»): cadono inerti, come col getto (§9.2.1) |

Lo sgancio è negato con l'armamento disinserito e **a carrello compresso**. Sotto la quota di sicurezza non è negato: c'è ОТВ.

**L'indice.** Il cerchio è dove cadrebbe adesso la bomba scelta, fatta volare dal calcolatore con lo stesso modello che la fa cadere
davvero (volume 2, D1.3.5). La linea tratteggiata va al **designato**: la torretta agganciata o asservita, oppure la voce o il punto
che avete scelto dall'HUD a torretta dentro (§7.8). Sotto: il nome e la caduta in secondi, lo scarto dal designato in metri.

**ПР** (пуск разрешён, «lancio consentito») lampeggia a destra del centro quando lo sgancio di adesso — dritti finché le baie si aprono,
poi la caduta — passa sul designato **entro 15 m lungo la rotta** e **non più di 30 m di lato** (PROPOSTA DI GIOCO). Il calcolatore dà il
momento; tenere la marca sulla linea tocca a voi. La voce dice «LANCIO CONSENTITO». Senza designato ПР non c'è.

**ОТВ** (отворот, «allontanati») resta acceso quando la bomba libera, sganciata adesso o già in caduta, scoppierebbe sotto di voi più vicino
della **quota di sicurezza dalle sue schegge**: 110 m per la radice cubica dei kg di TNT, STIMA tarata sui 570 m [M] della FAB-500 M-62
(dossier 29 §6.3). Fa 570 m per una FAB-500, 450 per una FAB-250, 340 per una FAB-100. Le frenate non lo accendono: il paracadute vi dà
il tempo di andare via. Lo sgancio non è negato: è un avviso.

**Il vento che il calcolatore conosce** (decisione dell'utente dell'8/11/2026). Indice e consenso non sanno il vento vero: sanno quello
che misurano il **Doppler** (la velocità al suolo) e l'**inerziale** con l'anemometro (la velocità nell'aria), uno meno l'altro,
all'altezza dell'aereo, e lo tengono uguale fino al suolo. Gli errori di questi apparati sono fissati per sortita (STIMA: Doppler 0,3% e
0,15° di deriva, anemometro 0,5%, prua 0,1°, liscio in 10 s): a 900 km/h l'errore sul vento è di 1–3 m/s. Sulla caduta di 15 s da 1000 m
sono **20–40 m sul terreno**: misurato nelle prove, 40 m da 1000 m a cielo fermo, 19 m con 12 m/s di vento in coda, una FAB-500ShN frenata
da 200 m a 10 m. Senza Doppler il calcolatore non sa il vento (pagina ARMA: «VENTO --»), e lo tiene a zero. Senza inerziale la prua viene
dalla bussola, e sbaglia di più. Il vento che cambia sotto di voi non lo sa nessuno: è l'errore che resta.

**La KAB-500L** fa come prima (§9.4, §9.5), con una differenza: dalla 0.76 la sua previsione conosce anche lei il vento misurato, e la
bomba parte con la velocità al suolo (fino alla 0.75 con quella nell'aria: col vento le mancava il vento). A cielo fermo il consenso
arriva allo stesso istante di prima. Dalla 0.76 «Porta aperta» vola col suo vento, 4 m/s da ovest (volume 2, E2): il consenso lo conosce
misurato, e il pilota di prova colpisce lo stesso a 0 m.

## 9.11 La voce di bordo

Una voce sola per le frasi che non leggete già sull'HUD (08 §5.6, dossier 02 §5.5): una coda per priorità, al più 16 frasi, ognuna
ripetuta non prima di 6 s (PROPOSTA DI GIOCO). Dalla 0.76 si dicono **LANCIO CONSENTITO** (al primo ПР) e **AGGANCIO PERSO** (quando la
memoria della torretta finisce senza che abbiate toccato niente, capitolo 7). Le frasi del cannone (PAUSA, CALDO, SPORTELLO BLOCCATO,
ACQUA FINITA, MUNIZIONI: UN QUARTO) arrivano col nodo 79. La frase si legge sull'HUD, sopra gli avvisi, con un tocco di cicalino. **Le
registrazioni non ci sono ancora**: serve una voce, in italiano e femminile come quella vera, con una licenza libera; il gioco suona
`data/suoni/voce_<frase>.wav` se c'è.

## 9.12 Il grilletto, ВПУ e lo sportello

| Comando | Tasto | Che cosa fa |
|---|---|---|
| Grilletto del cannone, tenuto | `Alt` sinistro | il primo istante è il primo scatto; il tiro col nodo 79 |
| Primo scatto, tenuto | `Ctrl` sinistro | modo ВПУ sull'HUD; lo sportello in AUTO si apre |
| ВПУ (cannone alimentato) | pagina ARMA, `8` | pronto **10 s** dopo (PROPOSTA DI GIOCO; sul MiG-21 1–2 minuti [B]) |
| Modo del cannone | pagina ARMA, `7` | ОТСЕЧКА (15 colpi), АВТ (fino a 3/4), УЧЕБ. (7): si sceglie già, conta col nodo 79 |
| ВОЗД.–ЗЕМЛЯ | pagina ARMA, `9` | la mira del cannone in aria o a terra; decide ATT-VOZ o ATT-ZEM con la stazione CAN |

**Lo sportello in AUTO** (decisione 5 del progetto 08) si apre al primo scatto, in 0,4 s, e si richiude **2 s** dopo che lo lasciate;
CHIUSO non si apre per nessun motivo; APERTO resta aperto. Aperto, la firma sale di fronte e da sopra come prima. Col grilletto l'Ekran
dice perché il cannone non spara: armamento disinserito, carrello compresso, ВПУ spento o non ancora pronto, sportello chiuso; se tutto è
a posto, «TIRO DEL CANNONE: NON COLLEGATO».

**Alt sinistro è anche quello di `Alt+M` e `Alt+B`.** Premuti in fretta (il grilletto tenuto da meno di 0,3 s), vince la combinazione e
il grilletto si lascia; a grilletto tenuto da più, la combinazione non vale. Il getto d'emergenza resta `Alt+B` due volte in 2 s.

