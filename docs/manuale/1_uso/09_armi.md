# Capitolo 9 — Le armi

*Stato: nel gioco la KAB-500L col laser della torretta, le baie e i danni al sito I-HAWK (nodo 5 del motore,
3/11/2026); dalla 0.75 il carico di missione scelto prima del decollo, con masse e baricentro veri, il serbatoio di baia e il
getto d'emergenza (§9.9); dalla 0.76 la stazione scelta, lo sgancio armato delle bombe libere e frenate col vento misurato,
ПР e ОТВ, il grilletto a due scatti e lo sportello in AUTO (§9.10–§9.12); dalla 0.77 le guidate aria-superficie: Kh-29T,
KAB-500Kr, KAB-1500L e Kh-58, coi codici del laser e il localizzatore (§9.13); dalla 0.78 i sensori d'aria: IRST, modi di
combattimento vicino, casco e interrogazione IFF (§9.14); dalla 0.79 il cannone (§9.15); dalla 0.80 il radar aria-aria (§9.16);
dalla 0.81 i missili aria-aria R-27R, R-73 e R-60M, col trapezio delle baie laterali, le zone di lancio, il designato unico e il radar
stabilizzato (§9.17). Riferimenti:*
- *dossier 29 §12–§14 e 21 §10, il lotto, le date, le baie, il serbatoio, i comandi in cabina; i dati in
  `data/aerei/prizrak/baie.toml`;*
- *dossier 29 §5 e 33, cercatori, codici e antiradar; `docs/08_progetto_puntamento_e_cannone.md` §3.7; i dati in
  `data/armi/` e `data/sensori/localizzatore.toml`;*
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
KAB-500L e le bombe libere e frenate** (§9.10). **Dalla 0.77 si lanciano le guidate aria-superficie** (§9.13): la Kh-29T e la
KAB-500Kr a guida TV, la KAB-1500L a guida laser (dal 1987), la Kh-58 antiradar. I missili aria-aria pesano, spostano il
baricentro, cadono col getto d'emergenza e **dalla 0.81 si lanciano** (§9.17); lo sportello del cannone si apre (`U`, e in AUTO col primo
scatto, §9.12), e dalla 0.79 il cannone spara (§9.15). Chaff e bengala dalla 0.83
escono davvero e fanno effetto: capitolo 10, §10.12.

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

**L'aria del giorno.** Dalla 0.73 la bomba vola nell'aria vera: la temperatura del giorno cambia la densità, e d'estate la bomba va più lontano che d'inverno (fino al 15% di densità fra −10 e +30 °C al suolo). Il **vento** medio della missione la sposta: una KAB senza guida da 3000 m a 800 km/h con 10 m/s di vento di traverso cade 25 m sottovento. Fino alla 0.75 l'indice di sgancio e il consenso non conoscevano il vento; **dalla 0.76 conoscono il vento misurato** dal Doppler e dall'inerziale, col loro errore (§9.10). La KAB guidata corregge il resto finché vede la macchia. In «Porta aperta» dalla 0.76 c'è il suo vento, 4 m/s da ovest (§9.10).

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
- nella zona del **tiro**, in basso a sinistra (dalla 0.80.1; prima in basso al centro), tre righe. «**CADUTA 20,5 S**»: quanto durerebbe la caduta. «**LUN −340 LAT +80**»: gli scarti dell'impatto dal bersaglio, in metri (oltre il chilometro, in km: −9,0K; con tutti e due oltre il chilometro le sigle si accorciano, «LU−4,5K LA+1,2K», per stare in sedici lettere). **LUN** è lungo la rotta: negativo, la bomba cadrebbe corta; positivo, lunga. **LAT** è di lato: positivo, cadrebbe a destra. L'ultima dice che cosa fare:

| Riga | Che cosa vuol dire |
|---|---|
| **SGANCIO TRA 0:37** | mancano tanti secondi, in volo diritto a questa velocità (dalla 0.80.1 senza lo zero dei minuti) |
| **VIRA A DESTRA**, **VIRA A SINISTRA** | senza guida la bomba cadrebbe a lato oltre la finestra: su questa rotta l'HUD non dà il consenso |
| **TORRETTA: CABRA** (fino alla 0.80.0 «TORRETTA NON TIENE: CABRA») | la bomba ci arriverebbe, ma lasciando la cloche da qui la torretta perderebbe la macchia: fuori dal brandeggio, o più veloce dei suoi 15°/s |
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
  dell'impatto. L'HUD lo avverte prima dello sgancio: «TORRETTA: CABRA» (§9.5).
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

- Tremolio della macchia, telemetro, fumo che ferma il laser e l'immagine della torretta (i cercatori TV delle armi il fumo
  lo sentono, §9.13.2). Nubi e foschia fitta fermano già il laser (capitolo 12, §12.1.4). I codici del laser ci sono dalla 0.77
  (§9.13.3).
- Autopilota d'attacco, salva di due bombe.
- Effetti sugli elementi del sito danneggiati ma non distrutti: dalla 0.74 i loro pezzi restano rotti, e un secondo colpo li trova
  così, ma l'elemento funziona finché un pezzo che conta non è perso. I danni al Prizrak contano già (capitolo 3, §3.6.1).
- I missili aria-aria si lanciano dalla 0.81 (§9.17). Il cannone spara dalla 0.79 (§9.15).
  Dalla 0.78 l'IRST e il casco trovano e agganciano un aereo (§9.14); il radar aria-aria c'è dalla 0.80 (§9.16). L'effetto di chaff e bengala sui missili c'è dalla 0.83 (capitolo 10, §10.12).
- Per le guidate (§9.13): dalla 0.82 i radar si spengono contro la Kh-58, e l'eco del missile e l'avvistamento della sua fiamma
  entrano nelle prove e nel debriefing (§9.13.6); la Kh-58 sente solo i radar della difesa, non quelli dei reparti della NATO
  (capitolo 10, §10.11); non esiste il lancio su coordinate, senza cercatore agganciato. La Kh-29L resta fuori dal carico (§9.13.5).
- La voce di bordo parlata: le frasi ci sono, in coda e sull'HUD, ma i suoni no (§9.11).
- Il rimbalzo delle bombe sganciate basse; che cosa fa al bersaglio una bomba scoppiata dentro un edificio o sotto terra
  (nodo 74): oggi lo scoppio vale come in superficie, nel punto dove avviene.

## 9.9 Il carico: la schermata prima del decollo

Dal briefing, il cartellino **CARICO E INTERFACCIA** sul tavolo, sopra l'ordine, o il tasto `0`, aprono il foglio del carico.
`Invio` (o DECOLLO) decolla con quel carico; `Esc` (o TORNA AL BRIEFING) torna all'ordine e il carico resta quello scelto.
Le frecce su e giù scelgono la riga, a sinistra e a destra la cambiano; col mouse, un clic a sinistra della metà di una riga
torna indietro, a destra va avanti. CARICO CONSIGLIATO rimette quello della missione e l'interfaccia di serie.

![Il foglio del carico](../../immagini/tela_960/carico.png)

*Dalla 1.12.0* a destra c'è la **pianta del velivolo**, con le baie aperte e dentro le armi scelte, alla stessa scala dell'aereo: si vede quanto
posto resta. Attorno, baia per baia, l'arma di fianco, il peso contro quel che la baia regge e quante ce ne stanno; la baia della riga scelta è in
rosso. Il cerchio bianco e nero è il baricentro. Sotto, il cartiglio coi totali.

**Il carico di serie viene dalla situazione** (*dalla 0.86.0*, regola `voto_086`; capitolo 12, §12.1.7; PROPOSTA DI GIOCO). In
guerra limitata e in guerra convenzionale è quello dell'ordine, come sempre. **In guerra fredda e in crisi le baie sono vuote e
il cannone è scarico**: in pace non si colpisce, e un'arma che non si porta non si può lasciare in un campo. Il serbatoio di
baia resta una scelta vostra (uno solo sposta il baricentro di lato di 5 cm; due pesano 3200 kg). Potete cambiare tutto lo
stesso: se il carico è contro le regole della notte, sotto i totali compare in rosso **«CONTRO LE REGOLE DELLA NOTTE: IN GUERRA
FREDDA NIENTE ARMI A BORDO. NE RISPONDE IL VOTO»** (in crisi: «…SOLO I MISSILI ARIA-ARIA D'AUTODIFESA…»; anche i colpi del cannone
fanno scattare l'avviso). Si decolla comunque: l'avviso non impedisce niente, e il voto risponde solo dell'arma **usata**.

**Le armi e le date.** Si vedono solo le armi del lotto (dossier 21 §10.1) **in servizio il giorno della missione**: dove si sa
solo l'anno, dal primo gennaio. Il 17 ottobre 1986 c'è quasi tutto; manca la KAB-1500L, che si carica dal 1987 (l'unica data
trovata, [B]: STIMA dichiarata), una per baia principale. In una missione del 1983 non ci
sono R-73, KAB-500Kr, R-27R, FAB-500ShL né il cannone, che è del 14 aprile 1984. Fuori dal lotto per scelta: cassette e
dispensatori, R-27T, R-24, le armi della rotaia APU-68 (Kh-25M, Kh-27PS, Kh-23) e ogni arma a comando, la KAB-1500TK. Dalla 0.77
anche la **Kh-29L** non è più fra le scelte delle baie (§9.13.5).

**Le baie.** Solo interne, niente piloni:

| Baia | Dove | Regge | Che cosa ci va |
|---|---|---|---|
| B1, B2 principali | sotto la fusoliera, 0,32 m dietro il baricentro, a 0,85 m dall'asse | 1600 kg | bombe, bombe guidate, Kh-29, Kh-58, R-27R; oppure il serbatoio di baia; dalla 1.2.0, in una sola, il contenitore «Rakurs» |
| L1, L2 laterali | 3,8 m davanti al baricentro, a 1,4 m dall'asse | 200 kg | un R-73 o due R-60M, sul trapezio (l'R-13M è fuori dal carico dalla 0.81, §9.17.9) |

Per ogni baia tre righe: **l'arma** (o VUOTA, o il SERBATOIO), **quante** (la riga dice anche quanto pesa la baia contro quanto
regge: una baia piena di OFAB-100-120 ne prende 11, non 12, per il peso), e **la scelta** dell'arma: il **codice laser** K1–K5 per
le armi a guida laser (di serie K2, quello con cui parte il laser), la **banda della testa** (A, A', B, C) per la Kh-58. **Dalla
0.77 codici e teste contano**: un'arma laser vede solo la macchia col suo codice (§9.13.3), e una Kh-58 si lancia solo su un radar
nella banda della sua testa (§9.13.4). Nel peso di una baia contano gli adattatori: 120
kg per ogni missile su eiettore, 34 kg per il trapezio di una laterale, 60 kg per la trave multipla oltre tre bombe. Restano a
bordo quando le armi se ne vanno.

**Il cannone.** I colpi (0, 50, 100 o 150; 0,832 kg ciascuno) e il nastro: MISTO (OFZ, OFZ, BR, di serie, senza traccianti), ALTO
ESPLOSIVO, PERFORANTE, CON TRACCIANTI. Dalla 0.79 il nastro decide che colpo parte, uno dopo l'altro (§9.15.4); a ogni colpo escono il proietto e la carica, e bossolo e maglia restano a bordo.

**Il serbatoio di baia.** Prende il posto del carico di una baia principale: 1600 kg col guscio, 1450 kg di carburante. Si
**consuma per primo**: finché ha carburante, i serbatoi dell'aereo non scendono (la pagina ARMA dice SB e i chili rimasti). Non si
sgancia, non apre le porte, non aggiunge firma. Un serbatoio solo **sbilancia di lato**: pieno, sposta il baricentro di circa 5 cm
verso la sua baia e l'aereo tende a rollare da quella parte, finché il comando di volo lo compensa.

**Il contenitore «Rakurs».** *Dalla 1.2.0* (regola `rakurs_106`) una baia principale può portare il contenitore da ricognizione
al posto delle armi: 750 kg al baricentro della baia, uno solo per aereo. Non si sgancia, non apre le porte; le sue finestrelle sì
aggiungono firma, quando sono aperte. Che cosa fa: capitolo 8, §8.2.2.

**I totali.** In fondo al foglio il carico in kg, la massa al decollo e **lo spostamento del baricentro** rispetto al carico
consigliato, in percentuale della corda media (+ è avanti) e in centimetri di lato (+ è a destra). Col consigliato è zero: è il
carico su cui sono tarati il modello di volo e il comando. Una KAB-500L sganciata dalla B1 sposta il baricentro di 2 cm a destra
e lascia un piccolo rollio da compensare; per questo le KAB partono dalla B1 e poi dalla B2, e il getto va a coppie.

**L'interfaccia al decollo.** Sette righe, dalla quindicesima alla ventunesima, dicono da che cosa parte la cabina: le pagine dei
due MFD, quale MFD è attivo,
la scala della carta (10, 20, 40, 80 km), le minacce sulla carta, il goniometro, la vista. Di serie CART e TV, il destro attivo,
40 km, minacce e cornice accese, vista frontale. Valgono a ogni decollo finché non le cambiate.

**Il localizzatore.** Dalla 0.77 l'ultima riga del foglio, la ventiduesima: sezione **LOCALIZZATORE**, **SOTTOBANDE**, col valore
«1: A · 2: C». Sono le due sottobande che i tecnici montano a terra sul localizzatore (§9.13.4), e in volo non si cambiano: la
riga gira fra le dodici coppie di A, A', B e C. Di serie A e C. Vanno scelte insieme alle teste delle Kh-58: il localizzatore
deve sentire la banda che la testa insegue.

**Sul nastro.** Carico e interfaccia vanno sul nastro del volo (capitolo 15): un volo si rivede col carico con cui è stato volato,
anche se cambiano i consigliati. I nastri di prima della 0.75 si rivedono come allora: col carico fisso di 1391 kg, due KAB-500L,
e l'interfaccia di serie.

## 9.10 La stazione scelta e le bombe libere e frenate

*Dalla 0.76 (nodo 76, regola `aggancio_076`; `docs/08_progetto_puntamento_e_cannone.md` §5). I numeri senza fonte sono PROPOSTA DI
GIOCO o STIMA, come scritto.*

**La stazione.** Il selettore **STAZIONE** del pannello ARMI (F7), che prima non era collegato, e il tasto **ARMA** della
pagina ARMA scelgono la stazione: **B1**, **B2**, **L** (le due laterali insieme) o **CAN** (il cannone). L'arma è quella della
stazione; se la stazione è vuota, la prossima che ha qualcosa, B1, B2, poi le laterali. Così, con due KAB-500L, dopo la prima
tocca alla seconda come prima. L'HUD scrive in alto a sinistra il modo, «ATT-ZEM», e l'arma con quante ne restano: «KAB-500L×2» sotto il modo, oppure, se il nome non sta in dieci lettere, «FAB-500 M-62×3» in testa alle righe di stato in basso a destra (dalla 0.80.1; capitolo 3, §3.5).

**Il modo dell'HUD** lo decide l'arma (08 §5.1, come sul MiG-29):

| Modo | Quando |
|---|---|
| **NAV** | nessuna arma, torretta dentro |
| **ATT-ZEM** | un'arma aria-terra, o il cannone con ВОЗД.–ЗЕМЛЯ su ЗЕМЛЯ: il cursore dell'HUD (capitolo 7, §7.8), l'indice, ПР e ОТВ |
| **ATT-VOZ** | un modo di combattimento vicino (`` ` ``), un missile aria-aria (R-73, R-60M, R-27R) o il cannone su ВОЗД.: le tracce dell'IRST, il cursore, il bersaglio agganciato e la sua distanza (§9.14.3) |
| **ПРГ** | dalla 0.77, la Kh-58 sulla stazione: i radar sentiti dal localizzatore, il cursore, la scala della distanza (§9.13.4) |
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
memoria della torretta finisce senza che abbiate toccato niente, capitolo 7). Dalla 0.77 LANCIO CONSENTITO si dice anche al ПР
delle guidate, e AGGANCIO PERSO anche quando cade il cercatore dell'arma o tace il radar agganciato (§9.13). Dalla 0.79 le frasi del cannone: **CANNONE: PAUSA**,
**CANNONE CALDO**, **SPORTELLO BLOCCATO**, **ACQUA FINITA**, **MUNIZIONI: UN QUARTO** (§9.15). La frase si legge sull'HUD, sopra gli avvisi, con un tocco di cicalino. **Le
registrazioni non ci sono ancora**: serve una voce, in italiano e femminile come quella vera, con una licenza libera; il gioco suona
`data/suoni/voce_<frase>.wav` se c'è.

## 9.12 Il grilletto, ВПУ e lo sportello

| Comando | Tasto | Che cosa fa |
|---|---|---|
| Grilletto del cannone, tenuto | `Alt` sinistro | il primo istante è il primo scatto; dalla 0.79 spara (§9.15) |
| Grilletto unico della cloche, tenuto | joystick e gamepad (`grilletto_arma`) | dalla 0.79: il cannone se il ВПУ è inserito, se no lancio o sgancio (§9.15.2) |
| Primo scatto, tenuto | `Ctrl` sinistro | modo ВПУ sull'HUD; lo sportello in AUTO si apre |
| ВПУ (cannone alimentato) | pagina ARMA, `8` | pronto **10 s** dopo (PROPOSTA DI GIOCO; sul MiG-21 1–2 minuti [B]) |
| Modo del cannone | pagina ARMA, `7` | ОТСЕЧКА (15 colpi), АВТ (fino a 3/4), УЧЕБ. (7): §9.15.3 |
| ВОЗД.–ЗЕМЛЯ | pagina ARMA, `9` | la mira del cannone in aria o a terra; decide ATT-VOZ o ATT-ZEM con la stazione CAN |

**Lo sportello in AUTO** (decisione 5 del progetto 08) si apre al primo scatto, in 0,4 s, e si richiude **2 s** dopo che lo lasciate;
CHIUSO non si apre per nessun motivo; APERTO resta aperto. Aperto, la firma sale di fronte e da sopra come prima. Col grilletto l'Ekran
dice perché il cannone non spara: armamento disinserito, carrello compresso, ВПУ spento o non ancora pronto, sportello chiuso; dalla 0.79 anche nessun colpo, cannone fermo, pausa, e i secondi che mancano
alla prossima raffica. Fino alla 0.78, se tutto era a posto, «TIRO DEL CANNONE: NON COLLEGATO»: lo dicono ancora i nastri di allora.

**Alt sinistro è anche quello di `Alt+M` e `Alt+B`.** Premuti in fretta (il grilletto tenuto da meno di 0,3 s), vince la combinazione e
il grilletto si lascia; a grilletto tenuto da più, la combinazione non vale. Il getto d'emergenza resta `Alt+B` due volte in 2 s.

## 9.13 Le guidate aria-superficie

*Dalla 0.77 (nodo 77, regola `guidate_077`; `docs/07_progetto_armi_e_balistica.md` §6, `docs/08_progetto_puntamento_e_cannone.md`
§3.7, §5.2 e §6.1). Cercatori, guida e memoria sono soglie e tempi dei dossier, al livello di gioco del piano 07 §2. Ogni numero
porta il suo marchio: un dato con la confidenza [A], [M] o [B], STIMA, PROPOSTA DI GIOCO; la tabella è al §9.13.8. Coi nastri di
prima della 0.77 la regola è spenta e tutto resta com'era: «NON ANCORA COLLEGATA».*

### 9.13.1 Che cosa si lancia

| Arma | Guida | In servizio | Distanza di lancio | Quota di lancio |
|---|---|---|---|---|
| **Kh-29T** | TV, agganciata prima del lancio | 1980 [A] | 3–12 km [A]/[M] | 200–10 000 m [A]/[M] |
| **KAB-500Kr** | TV, agganciata prima dello sgancio | 1984 [A] | 1,5–9 km (STIMA [B]) | 500–5000 m [A] |
| **KAB-1500L** | laser, aggancia dopo lo sgancio come la KAB-500L | 1987 (STIMA dichiarata) | la sua finestra (§9.13.3) | 1000–8000 m [B] |
| **Kh-58** | antiradar, col localizzatore | 1980 | da 10 km (STIMA) a 40–70 km secondo la quota [M] | 200–10 000 m [M] |

Si lanciano con **`Spazio`**, come le bombe, con la stazione sull'arma (§9.10). L'arma lascia la baia dall'eiettore, a 4 m/s verso
il ventre come le bombe (la spinta dell'eiettore AKU-58 non è pubblicata: STIMA), con la velocità al suolo dell'aereo; i missili
accendono il motore sotto l'aereo.

**Quante.** Nelle baie principali, B1 e B2: **una** Kh-29T, **una** KAB-1500L, **una** Kh-58, oppure **due** KAB-500Kr per baia
(1040 kg dei 1600 della baia). Ogni `Spazio` ne lascia una: la serie М1–МTUT della pagina ARMA vale solo per le bombe libere e frenate.

**La spoletta non si sceglie.** МГН/ЗАМ e ВЗРЫВ/НЕВЗРЫВ (§9.10) sono solo delle bombe libere e frenate: con una guidata sulla
stazione i due tasti sono spenti, e l'arma parte sempre armata con la spoletta del suo file, a impatto (la Kh-58 anche di
prossimità, entro 5 m). La KAB-500Kr nel suo file ha anche la ritardata, ma dalla cabina oggi non si può chiedere.

**Le baie.** Per le TV le aprite e le chiudete voi (`B`), prima del lancio: il cercatore deve guardare fuori. Per la Kh-58 si
aprono da sole al lancio e si richiudono. La KAB-1500L fa come la KAB-500L (§9.2).

**Il lancio è negato**, col motivo nel registro, con l'armamento disinserito, a carrello compresso, sotto o sopra la quota
dell'arma, col cercatore non agganciato, senza un radar agganciato o con una testa che non copre la banda del radar. Il lancio
«su coordinate», senza cercatore agganciato, non esiste.

**Il consenso è ПР** (§9.10), a destra del centro dell'HUD e sulla pagina ARMA, con la voce «LANCIO CONSENTITO». Per tutte vuole
anche i limiti di sgancio dalla baia: **inclinazione non oltre 30°** e **non oltre Mach 1,2** (dossier 29 §13.5).
**ПР è un consenso, non un blocco**: fuori dalla distanza, oltre i 30° o oltre Mach 1,2 ПР non c'è, ma `Spazio` lancia lo stesso,
se non vale uno dei motivi del lancio negato qui sopra. Fuori dalle sue distanze l'arma può non arrivare.

### 9.13.2 Le TV: Kh-29T e KAB-500Kr

Il cercatore televisivo dell'arma va agganciato **prima** del lancio; poi l'arma va da sola, e voi potete chiudere e andarvene. Non
serve il laser. Il cercatore però vuole vedere:

| Che cosa vuole | Kh-29T | KAB-500Kr | Natura |
|---|---|---|---|
| Luce | almeno 50 lux: **di notte no** | almeno 50 lux | dato [A]/[M] |
| Contrasto del bersaglio | almeno 0,2 | almeno 0,15 | dato [M] |
| Campo dell'immagine | 2,8° × 2,1° | 3,2° in diagonale | dato [A]/[M]; [M] la Kr |
| Cardano: quanto può guardare fuori asse | 30° | 40° | STIMA la T; dato [M] la Kr |
| Portata d'aggancio con 10 km di visibilità | 12 km | 16 km | la massima di lancio [A]/[M]; dato [M] la Kr |
| Con meno di 10 km di visibilità | in proporzione | in proporzione | STIMA |
| Fumo e polvere nel campo | non oltre il 40% | non oltre il 40% | STIMA la T; dato [M] la Kr |
| Tempo d'aggancio | 1,5 s di fila | 1,5 s di fila | STIMA |
| Vista dalla baia aperta, in avanti | da **23,4° sotto l'asse** in giù | da 13,7° in giù | misura sulla geometria (sotto) |

**La baia è il limite vero.** L'arma sta dentro la baia, e la linea dalla sua testa al bersaglio deve uscire dall'apertura. Con
le misure della baia (5,0 × 1,6 × 0,95 m, STIMA [B]), l'arma a metà dell'altezza (STIMA) e a poppa (PROPOSTA DI GIOCO), la Kh-29T,
lunga 3,9 m, vede in avanti solo da 23,4° sotto l'asse in giù; la KAB-500Kr, lunga 3,05 m, da 13,7°; di lato da 30,7°. Il cardano
della Kh-29T arriva a 30°: le resta la fascia **fra 23,4° e 30° sotto l'asse**. Si lancia quindi **da vicino e dall'alto**: da
2000 m, a 4,8 km dal bersaglio. La KAB-500Kr ha una fascia più larga.

**I limiti di sgancio della KAB-500Kr.** Non ha una finestra misurata col motore come le KAB a laser: per lei vale ПР. Vuole il
cercatore agganciato; la **distanza dal punto fra 1,5 e 9 km** (STIMA [B], in linea d'aria e non lungo il suolo); la **quota sul
terreno fra 500 e 5000 m** [A], fuori dalla quale lo sgancio è negato; inclinazione e Mach nei limiti della baia. Dentro questi
limiti nessuna misura dice che arrivi sempre: plana poco (finezza 2, 4 g: STIMA [B]) e vola al più 60 s (STIMA [B]), e la sua
finestra è ancora da misurare.

**Il gesto.**

1. **La stazione** sull'arma (STAZ. o il tasto ARMA): l'HUD scrive «ATT-ZEM Kh-29T ×1».
2. **La torretta sul bersaglio, in PUNTO** (capitolo 7, §7.3.2); per la KAB-500Kr basta anche l'AREA.
3. **AGG**, il terzo tasto della pagina ARMA (**AGG. ARMA**): passa il punto della torretta al cercatore dell'arma scelta. Il
   registro scrive «AGG. ARMA: PUNTO AL CERCATORE Kh-29T». Premuto di nuovo, spegne il cercatore.
4. **Baie aperte** (`B`, 2,5 s). A baie aperte la torretta in avanti è mascherata (§9.2): il cercatore prende il punto dalla
   **memoria** degli 8 s della torretta (capitolo 7, §7.3.2). I 2,5 s delle baie più gli 1,5 s dell'aggancio ci stanno, ma non
   c'è tempo da perdere.
5. Il cercatore passa da **CERCA** ad **AGGANCIA** e, dopo 1,5 s di fila in cui vede, ad **AGGANCIATO** («CERCATORE Kh-29T:
   AGGANCIATO»). Da lì tiene il punto da sé, e segue anche un mezzo in marcia.
6. **ПР**: cercatore agganciato, distanza fra la minima e la massima, quota nei limiti dell'arma, inclinazione e Mach nei limiti
   della baia.
7. **`Spazio`**, poi **chiudete le baie**.

Se una condizione cade prima del lancio, il cercatore torna a cercare: «CERCATORE Kh-29T: PERSO (FUMO)», e la voce dice «AGGANCIO
PERSO». **L'aggancio non sopravvive alla baia chiusa**: le baie restano aperte, con la loro firma (§9.2), per tutto l'aggancio.

**I motivi del cercatore.** Li scrivono la pagina ARMA, la pagina TV del cercatore e la riga CERC dell'HUD, nell'ordine in cui
si sistemano:

| Motivo | Che cosa manca |
|---|---|
| **BAIA CHIUSA** | il cercatore non guarda fuori: aprite le baie |
| **SERVE IL PUNTO** | la torretta non ha un punto da passare: PUNTO (o AREA per la Kr), poi AGG |
| **FUORI DALLA BAIA** | la linea al bersaglio non esce dall'apertura: il bersaglio è troppo alto sull'orizzonte, o troppo di lato |
| **CARDANO** | il bersaglio è oltre l'angolo che la testa può guardare |
| **LUCE** | meno di 50 lux |
| **PORTATA** | troppo lontano per la visibilità del momento |
| **NUBE** | una nube sulla linea di vista |
| **FUMO** | fumo o polvere su più del 40% del campo |
| **CONTRASTO** | il bersaglio non stacca abbastanza dal fondo |

**Sulla pagina ARMA**, con una TV sulla stazione: `CERC SPENTO`, `CERCA`, `AGGANCIA` o `AGGANCIATO`; sotto, il motivo, oppure
`BAIA APERTA` o `BAIA CHIUSA`; `D 4.8 / 3-12 KM`, la distanza dal punto contro la minima e la massima; `QUOTA … M`; `ПР` a destra.
Il tasto AGG è acceso quando il cercatore è agganciato. **Sulla pagina TV** compare l'immagine del cercatore (capitolo 7, §7.9).
**Sull'HUD** una riga: `CERC ...` mentre aggancia, `CERC AGG` agganciato, `CERC` col motivo se non vede.

**Dopo il lancio** l'arma segue il suo punto. Lo perde per il fumo, per una nube, se la luce scende sotto la soglia o se il punto
esce dal cardano: «Kh-29T N. 1: BERSAGLIO PERSO (FUMO), VA DRITTA». Dopo l'aggancio il contrasto non si controlla più (PROPOSTA
DI GIOCO). In più:
- la **Kh-29T**, da 0,8 s dal lancio [A]/[M], per 1,5 s punta più in alto dell'8% della distanza: è la salita programmata (durata
  e altezza STIMA). La sua batteria dura 40 s [A]: oltre, «BATTERIA FINITA, SI PERDE»;
- la **KAB-500Kr** negli ultimi 100 m dal punto non corregge più [M].

Misurato nelle prove del motore: la Kh-29T, da AGG. ARMA all'impatto, a 0 m dal punto; col fumo sul bersaglio dopo il lancio la
perde dopo 3 s e cade a 1442 m; con una nube dopo il lancio cadono a 2063 m la Kh-29T e a 844 m la KAB-500Kr; la KAB-500Kr cieca
negli ultimi 100 m arriva a 1,2 m.

### 9.13.3 La KAB-1500L e i codici del laser

**La KAB-1500L** è una KAB-500L tre volte più pesante (1560 kg [M]), e si usa allo stesso modo (§9.3–§9.5): indice, consenso
«SGANCIO», laser negli ultimi 12 s, AUTO. Aggancia la macchia **dopo** lo sgancio, a baie richiuse. Una per baia principale, dal
1987, da 1000 a 8000 m sul terreno. Sulla pagina ARMA ha la pagina della KAB-500L. La sua finestra è **misurata col motore** come
quella della KAB-500L (§9.5): sganci veri a 800 km/h da nove quote fra 1000 e 6000 m, tenuto ciò che cade entro 5 m col laser
dallo sgancio e a T−12.

| Caduta senza guida | Il bersaglio oltre il cerchio | Il bersaglio prima del cerchio | Di lato |
|---|---|---|---|
| da 14,1 s (1000 m) a 36,3 s (6000 m) | fino a 2125–2625 m | fino a 1125–1500 m | 1200–2100 m |

Con la massa tripla si allunga meno della KAB-500L. **Da 8000 m nessuno sgancio va**: la caduta dura 43 s e il laser 40. Come
quella della KAB-500L, sono misure del motore e non dati storici. Non è stata rimisurata dopo la prima volta.

**I codici.** Ogni arma a guida laser ha un codice, da **K1** a **K5** [M], scelto al carico (§9.9); di serie K2. Anche il laser
della torretta ne ha uno: parte in K2 e si cambia in volo con **C−** e **C+** sulla pagina LASER (capitolo 7, §7.9): **C− scende**
di un codice e **C+ sale**, e girano in tondo (da K1 con C− si va a K5, da K5 con C+ a K1); il registro scrive «CODICE LASER K3». **Un'arma vede la macchia solo col suo codice**: con un codice diverso non la vede e cade senza guida.
La pagina LASER scrive il codice del laser e, per ogni baia con un'arma laser, il suo, con **OK** o **NO**: guardatela prima di
sganciare. Il cercatore laser vede la macchia fino a 10 km (STIMA). Misurato con la KAB-1500L: col codice giusto a 0 m dal punto,
col codice sbagliato a 1396 m, col laser spento un secondo dopo averlo acceso a 1302 m.

### 9.13.4 La Kh-58, il localizzatore e il modo ПРГ

La Kh-58 insegue l'emissione di un radar. Per lanciarla serve qualcuno che le dica dov'è il radar e in che banda: sul Prizrak è il
**localizzatore**.

**Il localizzatore** è un ricevitore passivo interno, **FINZIONE dichiarata** sul modello della Fantasmagoriya del Su-24M, che
stava in un contenitore: il Prizrak non ha piloni, quindi sta dentro (dossier 03 §8.3, 29 §5.5). **Non emette**: tenerlo acceso non
costa firma.
- **Che cosa sente.** I radar accesi della difesa che ha davanti: entro ±30° di lato [B] e da +10° a −47° in elevazione [M], a
  linea di vista, nella sottobanda accesa. La potenza che gli arriva è quella che arriva all'SPO-15: il lobo principale per i
  radar che girano e per l'illuminatore che vi guarda, se no i lobi laterali (sensibilità −65 dBm, antenna 10 dBi: STIMA [B]).
  Oltre i 150 km niente (STIMA).
- **La direzione** ha un errore di 2,5° (STIMA), uno per radar, fisso per tutta la sortita.
- **Il tipo** viene dalla libreria dell'SPO-15: riconosce l'onda continua dell'HAWK, **Х**; tutto il resto è **?**.
- **La distanza non la misura.** Se il radar è una voce della lista dei bersagli vale quella, con l'errore della lista. Se no la
  stima da sé dopo 10 s che lo sente, quando il rilievo è cambiato di almeno 3°, col 15% d'errore (STIMA).
- **Chi tace sparisce** subito dall'HUD.

**Le sottobande.** Il cercatore della Kh-58 esiste in quattro teste, **A, A', B, C** [M]; dove stiano i confini non è pubblicato,
e quelli del gioco sono una PROPOSTA DI GIOCO:

| Sottobanda | Frequenze | Che cosa ci trovate nel teatro |
|---|---|---|
| **A** | 1,2–3,5 GHz | i radar di scoperta in banda S e L |
| **A'** | 3,5–6 GHz | |
| **B** | 6–8,5 GHz | |
| **C** | 8,5–11 GHz | l'HAWK: il CWAR e l'illuminatore HPI |

Il PAR dell'HAWK (0,5–1 GHz) è fuori da tutte: non si sente e non si attacca. Il localizzatore ne porta **due**, montate a terra
(§9.9: di serie A e C); ogni Kh-58 ha **una testa**, scelta al carico. Contro una batteria HAWK servono la C sul localizzatore e
la testa C.

**Il selettore LOCALIZZ.**, sul pannello GUERRA ELETTRONICA della console destra (`F9`), ha quattro posizioni: **SPE** (spento, di serie), **1**, **2**,
**1+2**: la prima sottobanda montata, la seconda, tutte e due. Il registro scrive «LOCALIZZATORE: SOTTOBANDA C» o «LOCALIZZATORE:
SOTTOBANDE A E C».

**Il modo ПРГ.** Con la Kh-58 sulla stazione l'HUD passa in ПРГ:

| Dove | Che cosa |
|---|---|
| In alto a sinistra | «ПРГ Kh-58 ×1» e sotto `LOC SPENTO`, `LOC A`, `LOC C` o `LOC A+C` |
| Sul vetro | un **rombo** per ogni radar sentito, con **Х** o **?** |
| | il **cursore** dell'HUD, che si muove coi tasti del brandeggio (capitolo 7, §7.8), anche con la pagina TV accesa |
| | un **quadrato** sul radar agganciato |
| Fra la scala di beccheggio e il nastro della quota | la **scala della distanza**, da 0 a 80 km: la **tacca lunga** è la massima di lancio da questa quota, il **triangolo** la distanza stimata del radar agganciato |
| In basso | `LOCALIZZ. SPENTO`, se lo è |
| A destra del centro | **ПР** |

Si porta il cursore sul rombo (entro 2°) e si preme **AGGANCIO** (`Keypad 5`, `F4`): «ПРГ: AGGANCIATO, BANDA C, ONDA CONTINUA».
AGGANCIO **senza un rombo sotto il cursore** fa due cose diverse: se un radar era agganciato lo lascia, «ПРГ: AGGANCIO LASCIATO»;
se non ce n'era nessuno non succede niente, e il registro lo dice, «ПРГ: NESSUN RADAR SOTTO IL CURSORE». Per passare da un radar
a un altro basta AGGANCIO sul rombo nuovo. **Un radar più in basso del vetro**, che finisce 12,4° sotto l'asse, sta sul bordo
basso, a −11,5° (PROPOSTA DI GIOCO), e lo si prende lì: da 5000 m è così per tutto ciò che sta entro una ventina di chilometri.
Dalla 0.77.1 anche il cursore si ferma a −11,5° (capitolo 7, §7.8).
Se il radar agganciato tace prima del lancio: «ПРГ: IL RADAR TACE, AGGANCIO PERSO».

**ПР** vuole la testa che copre la banda del radar, una distanza stimata, e che questa stia fra la minima (10 km, STIMA) e la
massima. **La massima** dipende dalla quota: 40 km da 200 m e 70 km da 5000 m [M], in proporzione fra le due; sopra i 5000 m
resta 70 km (STIMA: i 100 km da 10 km delle fonti [M] il missile del gioco non li fa).

**Sulla pagina ARMA**: `TESTA C · LOC A+C`; `NESSUN RADAR` oppure `RADAR BANDA C`, con `NO` se la testa non la copre;
`D 30 / MAX 70 KM`; `QUOTA … M`; `ПР`.

**In volo** il missile sale a 20° e picchia quando il radar è 27° sotto la sua rotta (il profilo è un dato [A], gli angoli sono
STIMA tarati sulle portate). Sente il suo radar finché è acceso, nella banda della testa ed entro 50° dalla rotta (STIMA).

**La memoria.** Se il radar tace, la Kh-58 vola verso l'ultima posizione sentita: «Kh-58 N. 1: IL RADAR TACE, MEMORIA». Se il
radar torna **entro 15 s** [M]/[A] lo riprende. Oltre, «MEMORIA FINITA, VA SULL'ULTIMO PUNTO»: ci va con un errore di 2,5° più
l'1% di quanto ha volato al buio (STIMA), e non riprende più. La spoletta è di prossimità, e scoppia come all'urto. La batteria
dura 200 s [A].

Misurato nelle prove: sul CWAR acceso a 4 m; spento per 10 s e ripreso, a 4 m; spento per sempre, a 182 m. Da 200 m fa 40 km in
107 s; da 5000 m, 70 km in 173 s. Queste misure sono di prima della 0.82, coi radar che non si
spegnevano. **Dalla 0.82 i radar si difendono**: chi vede il lancio lo dice, e dopo 4 s i radar entro 40 km tacciono per
un minuto e mezzo (STIMA; capitolo 10, §10.11).

### 9.13.5 La Kh-29L: fuori dal carico

La Kh-29L, la sorella a guida laser della Kh-29T, **non si carica** (decisione dell'utente del 9/11/2026). Il suo cercatore deve
vedere la macchia **prima** del lancio, dalla baia aperta; ma a baie aperte le porte coprono proprio in avanti il laser della
torretta (§9.2), e le due zone non si toccano: col suo laser il Prizrak non la porta all'aggancio. Per rimediare servirebbe un
eiettore abbassato di 15 cm, inventato, e resterebbe un'arma con uno o due secondi per lanciare. Il suo mestiere lo fanno le
KAB-500L e 1500L, che agganciano dopo lo sgancio, e la Kh-29T. Dati e guida restano nel motore: un nastro della 0.75 o della 0.76
che la getta si rivede uguale.

### 9.13.6 Che cosa vede il nemico

- **Le baie aperte** per tutto l'aggancio di una TV: è la firma del §9.2, e dura quanto ci mettete.
- **Il localizzatore non emette.**
- **Il missile si vede.** Ha la fiamma finché il motore spinge e la scia per tre secondi dopo. Chi sta nelle batterie lo guarda
  una volta al secondo: di giorno vede il fumo (30 m², STIMA [B]) finché il motore spinge e per 10 s dopo (STIMA); di notte la
  fiamma, come il vostro postbruciatore; entro 60 km (STIMA), a linea di vista e senza nubi in mezzo. **Chi lo vede mette la
  batteria in allerta.**
- **Il missile è un'eco.** Per i radar ogni missile è un'eco nuova di 0,1 m² (STIMA [B]). Nella prova il
  CWAR apre la traccia sulla Kh-58 quando è salita di 357 m sopra la quota di lancio.

*Dalla 0.82* non finisce lì: l'eco e l'avvistamento entrano fra le prove (una traccia registrata, grado 3) e nel debriefing, e
contro la Kh-58 i radar tacciono (§9.13.4; capitolo 10, §10.11).

### 9.13.7 I messaggi del registro

Compaiono sull'Ekran e nel registro della missione, e per quattro secondi nella zona degli avvisi dell'HUD, in basso a sinistra (dalla
0.80.1, uguale in ogni modo: capitolo 3, §3.5): dalla 0.85.0 ogni messaggio ha sul vetro la sua **forma corta, una o due righe di sedici lettere**: restano il nome dell'arma, il numero o
il motivo, e il resto si legge nel registro, che tiene la frase intera qui sotto. Per esempio `LANCIO Kh-58 N. 12 · B2 · QUOTA 10000 M · TESTA A'`
diventa «LANCIO B2 N. 12 / Kh-58», e `LANCIO NEGATO: QUOTA SOTTO 300 M` diventa «NEGATO: QUOTA / SOTTO 300 M». Fino alla 0.84.3 la frase
andava a capo da sé, fino a cinque righe, e oltre finiva con «…».

| Messaggio | Quando |
|---|---|
| `AGG. ARMA: PUNTO AL CERCATORE <arma>` | AGG premuto: il cercatore comincia a cercare |
| `AGG. ARMA: CERCATORE SPENTO` | AGG premuto di nuovo |
| `AGG. ARMA: LA TORRETTA NON HA UN PUNTO` | AGG senza che la torretta tenga un punto |
| `AGG. ARMA: L'ARMA NON HA CERCATORE TV` | AGG con un'altra arma sulla stazione |
| `CERCATORE <arma>: AGGANCIATO` | dopo 1,5 s di fila in cui vede |
| `CERCATORE <arma>: PERSO (<motivo>)` | una condizione è caduta prima del lancio |
| `CODICE LASER K<n>` | C− o C+ sulla pagina LASER |
| `LOCALIZZATORE: SPENTO` · `SOTTOBANDA <x>` · `SOTTOBANDE <x> E <y>` | il selettore LOCALIZZ. |
| `ПРГ: AGGANCIATO, BANDA <x>` (con `, ONDA CONTINUA`) | AGGANCIO col cursore su un rombo |
| `ПРГ: AGGANCIO LASCIATO` | AGGANCIO senza un rombo sotto il cursore, quando un radar era agganciato: lo lascia |
| `ПРГ: NESSUN RADAR SOTTO IL CURSORE` | AGGANCIO senza un rombo sotto il cursore, quando non era agganciato nessun radar |
| `ПРГ: IL RADAR TACE, AGGANCIO PERSO` | il radar agganciato si è spento prima del lancio |
| `LANCIO <arma> N. <n> · <baia> · QUOTA <q> M` (con ` · TESTA <x>`) | il lancio |
| `SGANCIO KAB-1500L N. <n> · QUOTA … · SCARTO …` | lo sgancio, come per la KAB-500L |
| `LANCIO NEGATO: ARMAMENTO DISINSERITO` · `CARRELLO COMPRESSO` · `QUOTA SOTTO <q> M` · `QUOTA SOPRA <q> M` | §9.13.1 |
| `LANCIO NEGATO: CERCATORE NON AGGANCIATO (<motivo>)` | una TV senza aggancio |
| `LANCIO NEGATO: NESSUN RADAR AGGANCIATO` · `LA TESTA <x> NON COPRE LA BANDA DEL RADAR` | la Kh-58 |
| `<arma> N. <n>: BERSAGLIO PERSO (<motivo>), VA DRITTA` | una TV in volo che non vede più |
| `Kh-58 N. <n>: IL RADAR TACE, MEMORIA` · `IL RADAR È TORNATO, LO RIPRENDE` · `MEMORIA FINITA, VA SULL'ULTIMO PUNTO` | la memoria |
| `<arma> N. <n>: BATTERIA FINITA, SI PERDE` | oltre il tempo di volo dell'arma |

### 9.13.8 I numeri e la loro natura

| Valore | Natura |
|---|---|
| Luce minima 50 lux; contrasto 0,2 (Kh-29T) e 0,15 (KAB-500Kr); campo 2,8° × 2,1° (T) e 3,2° in diagonale (Kr); cardano della Kr 40°; aggancio della Kr a 16 km con 10 km di visibilità; Kr cieca negli ultimi 100 m; salita della T da 0,8 s | dato [A]/[M], dossier 29 §5.1 e §5.4 |
| Aggancio TV in 1,5 s; fumo oltre il 40% anche per la T; portata in proporzione alla visibilità; salita della T per 1,5 s e dell'8% della distanza; cardano della T 30° | STIMA |
| Dopo l'aggancio il contrasto non si rifà | PROPOSTA DI GIOCO |
| Vista dalla baia: 23,4° (Kh-29), 13,7° (Kr), 30,7° di lato | misura sulla geometria; la baia è STIMA [B], l'arma a poppa PROPOSTA DI GIOCO |
| Codici K1–K5, di serie K2 | dato [M], dossier 33 §2.4 |
| Portata del cercatore laser 10 km | STIMA |
| Limiti di sgancio dalla baia: 30° d'inclinazione, Mach 1,2 | dossier 29 §13.5 |
| Localizzatore: ±30° di lato [B], da +10° a −47° [M] | dato |
| Localizzatore: errore 2,5°, −65 dBm, 10 dBi, 150 km; distanza dopo 10 s e 3°, col 15% | STIMA |
| Sottobande A 1,2–3,5, A' 3,5–6, B 6–8,5, C 8,5–11 GHz | i nomi sono un dato [M]; i confini PROPOSTA DI GIOCO |
| Kh-58: memoria 15 s; massima 40 km da 200 m e 70 km da 5 km | dato [M]/[A]; [M] |
| Kh-58: sopra i 5 km la massima resta 70 km; minima 10 km; salita a 20°, picchiata a 27°, cono di 50° dopo il lancio; errore oltre la memoria 2,5° più l'1% | STIMA |
| Radar sotto il vetro dell'HUD presi sul bordo a −11,5° (il vetro finisce a −12,4°, misurato); dalla 0.77.1 è anche il limite basso del cursore | PROPOSTA DI GIOCO |
| Kh-29T: picco di 438 m/s lanciata a 250 m/s da 1000 m (dichiarati 450 [B]) | STIMA tarata, misurata |
| Kh-58: 40 km da 200 m in 107 s, con un picco di 590 m/s; 70 km da 5 km in 173 s, con un picco di 669 m/s (massimo dichiarato 1195 [M], che con quel motore non si raggiunge) | STIMA tarata, misurata col profilo di volo del gioco |
| Finestra della KAB-1500L (nove quote) | misura col motore |
| KAB-1500L dal 1987 | STIMA dichiarata |
| KAB-500Kr: sgancio fra 1,5 e 9 km dal punto; due per baia principale | STIMA [B]; calcolo sulle masse (dossier 29 §13.2) |
| Eco del missile 0,1 m² | STIMA [B], dossier 06 §4 |
| Fumo del missile 30 m², visibile 10 s dopo il motore, entro 60 km | STIMA |

Le Kh-29 e la Kh-58 restano sotto le velocità dichiarate anche dopo la taratura: coi motori delle fonti quelle velocità non si
raggiungono (volume 2, D1.3.7).

## 9.14 I sensori d'aria: IRST, casco e IFF

*Versione 0.78.0 (nodo 78). Fonti: dossier 33 §3.2–§3.4, §4 e §6; 02 §2 e §6.2–§6.3; 06 §5; 32 §7; `docs/08_progetto_puntamento_e_cannone.md`
§3, §5.1–§5.3, §6.1. I dati stanno in `data/sensori/irst.toml`, `firma_ir.toml` e `iff_parol.toml`; il modello è nel volume 2, capitolo
C4 (§C4.3.9). I sensori **trovano, designano e misurano**; a che cosa designano è nei paragrafi dopo: il cannone (§9.15, dalla 0.79), il
radar (§9.16, dalla 0.80), i missili aria-aria (§9.17, dalla 0.81).*

### 9.14.1 L'IRST

È il cercatore a infrarossi degli aerei, sul modello dell'**OLS-27** del Su-27: un sistema solo, coi suoi limiti. Vede il calore dei motori
e della pelle degli altri aerei, **non emette niente** e nessuno sa che state guardando. Si accende con la leva **IRST** della console destra
(`F9`, pannello SENSORI); alla partenza è spenta.

| Che cosa | Quanto | Natura |
|---|---|---|
| Campo | ±60° di lato, da −15° a +60° in alto | dato [M]; l'elevazione [B] |
| Che cosa copre il muso | sull'asse sotto −12,7°; da 11° di lato in poi niente | misura sul modello dell'aereo (posizione del sensore: STIMA) |
| Scoperta di un caccia | **50 km in coda, 15 km di fronte**, a quota media e con l'aria limpida | dato [M] |
| Aggancio | al 70% della portata di scoperta, in una finestra di 3° × 3° | dato [M] |
| Inseguimento | fino a 25°/s | dato [M] |
| Memoria | 3 s | STIMA |
| Telemetro laser | da 0,3 a 3 km contro aerei, 10 m di precisione | dato [M] |
| Precisione d'angolo | 5 primi | dato [M] |

**Quanto lontano vede dipende dall'aria più che dal bersaglio.** In coda un caccia si scopre a 50 km a 5000 m con l'aria limpida, ma a 500 m
con 5 km di visibilità a 20 km, e sotto la pioggia a meno della metà. **Una nube sulla linea di vista lo acceca**, a qualunque distanza.
Di fronte un aereo mostra poco (i motori sono dietro): 15 km, a meno che non abbia il postbruciatore acceso. Contro il terreno caldo serve più
segnale che contro il cielo freddo: un aereo più basso di voi si scopre più vicino.

**I falsi bersagli.** Col Sole dentro la finestra di ricerca, o appena fuori, c'è una traccia falsa dove sta lui, e attorno al Sole (4°) non si
vede niente. Di giorno le nubi illuminate ne danno altre, qua e là, che durano un giro di scansione e poi non ci sono più: un bersaglio vero
resta. Un falso non si aggancia («IRST: NESSUN BERSAGLIO LÌ»). Quanti siano nel vero non si è trovato: i numeri sono STIMA.

**Le finestre di ricerca.** Tre, col tasto **SET** della pagina ВОЗД.: **LARGA** (tutto il campo, un giro in 18 s), **MEDIA** (60° × 10°, 1,5 s),
**STRETTA** (20° × 5°, 1 s). Le dimensioni sono un dato [M], i tempi STIMA. Una traccia si rinfresca a ogni giro: con la finestra larga la sua
direzione è vecchia fino a 18 s. Il centro delle finestre media e stretta si sposta con **FIN** e poi **AZ−**, **AZ+**, **EL+**, **EL−** (10° e
5° per tocco).

**La distanza.** Nella scansione una traccia ha **la direzione sola**. Agganciata, il telemetro laser dà la distanza solo fra 300 m e 3 km:
oltre, niente distanza. Il laser emette, ma nel 1986 nessun aereo della NATO ha un ricevitore che lo senta.

### 9.14.2 La pagina ВОЗД. e la lista aria

Sull'MFD sinistro, **premendo RCS tre volte**: RCS è la firma, di nuovo è il radar meteo (MET), di nuovo è ВОЗД. (il tasto diventa **ВОЗ**); ancora, e torna la firma. In alto il filtro e lo stato dell'IRST
(**SP** spento, **CER** cerca, **ВС**, **...** sta agganciando, **AGG** agganciato, **MEM** in memoria); sotto la finestra col suo centro e la
distanza del laser (**Л**); una barra che scorre è la scansione. Poi la lista, sei righe per volta:

| Colonna | Che cosa dice |
|---|---|
| numero | della traccia |
| sorgente | **I** l'IRST, **З** ricevuta da terra, **И** tutte e due |
| identità | **?** ignoto, **N** ha risposto al Parol', **P** a terra ha un piano di volo noto |
| classe | **CAC** caccia, **GRA** grandi, **ELI** elicotteri, **ALT** altri, **---** non riconosciuta |
| azimut, elevazione | in gradi dall'asse dell'aereo |
| distanza | in km: misurata dal laser, oppure stimata da terra (con la **З**), oppure **--** |

In fondo **TR**, quante tracce, e **IFF** con le interrogazioni fatte e le risposte avute (**EM** mentre emette).

**Il tipo non c'è mai.** Una traccia è **ignota** finché non la identificate, e anche allora sapete la **classe**, non il tipo: l'IRST agganciato
dentro i 3 km la riconosce in due secondi; di giorno la riconoscete a occhio entro 200 volte la sua apertura alare (un caccia a 2–3 km, un
aereo di linea a 8–10). È una PROPOSTA DI GIOCO coi numeri STIMA.

**Le tracce da terra.** I centri di guida dell'est vi mandano le loro tracce ogni 10 s (STIMA), in sola ricezione: non emettete per averle.
Hanno posizione e distanza, ma l'errore dei radar di terra; se una sta nella stessa direzione di una traccia dell'IRST (3°) diventano una
riga sola.

**I tasti.** **FIL** gira il filtro (TUTTI, CACCIA, GRANDI, ELICOTTERI, SCONOSCIUTI), **SET** la finestra, **SEL** sceglie la traccia dopo,
**AGG** aggancia la scelta (una traccia di terra asserve l'IRST in quella direzione) o lascia l'aggancio, **FIN** sposta la finestra.

### 9.14.3 L'HUD in ATT-VOZ

L'HUD passa in **ATT-VOZ** con un modo di combattimento vicino, col cannone su ВОЗД. o con un missile aria-aria sulla stazione. Mostra:
- le tracce dell'IRST come **segni piccoli**, dove le ha viste;
- il **cursore** (il quadrato aperto di ATT-ZEM), mosso dal brandeggio dei tasti: su una traccia, `Keypad 5` o `F4` la aggancia;
- il bersaglio agganciato: un **cerchio con quattro tacche**, col punto al centro quando il laser misura; lampeggia in memoria; fuori dal
  vetro una freccia;
- nel tiro, in basso a sinistra, **D** con la distanza e la sua sorgente: **Л** il laser, **З** stimata da terra, **--** nessuna;
- fra le righe di stato, in basso a destra, il modo vicino e l'IRST: «IRST LARGA», «IRST ...», «IRST AGG», «IRST MEM 2».

Dalla 0.80.1 gli avvisi non passano più sopra la fascia di ВС né sopra il cerchio di ОПТ: stanno nella loro zona, in basso a sinistra, e
fra le due colonne basse resta un canale libero dove la fascia arriva fino in fondo.

La scala della distanza con le zone di lancio c'è dalla 0.81, con un missile aria-aria sulla stazione scelta (§9.17.6). In ATT-VOZ `AGGANCIO` **non va mai alla torretta**: non si passa da
un bersaglio d'aria a uno di terra. Con un bersaglio agganciato, `AGGANCIO` lo lascia.

### 9.14.4 I modi di combattimento vicino

Il tasto `` ` `` li gira: **ВС**, **ОПТ**, **ШЛЕМ**, **Фи0**, niente. Vogliono l'IRST acceso (altrimenti lo dicono).

| Modo | Che cosa fa | Numeri |
|---|---|---|
| **ВС** (scansione verticale) | una **fascia verticale** davanti all'aereo, disegnata sull'HUD: ci mettete il bersaglio col muso, e l'aggancio viene da solo | larga 3°, da −10° a +50°; aggancio in 1–3 s [B] |
| **ОПТ** | un **cerchio** sull'asse, che il brandeggio sposta: bersaglio nel cerchio e `AGGANCIO` | 2,5° [B]; 0,3 s (STIMA); aggancia un po' più lontano che in ВС |
| **ШЛЕМ** (casco) | l'**anello del casco**: bersaglio nell'anello e `AGGANCIO`; il passaggio all'IRST prende 0,75 s (STIMA) | §9.14.5 |
| **Фи0** | solo il cercatore del missile, senza i sensori dell'aereo | dalla 0.81, con un R-73 o un R-60M sulla stazione scelta: «ФИ0: IL CERCATORE GUARDA SULL'ASSE», e aggancia da sé col trapezio fuori (§9.17.3). Senza: «ФИ0: NESSUN CERCATORE» |

### 9.14.5 Il casco

Il sistema di designazione sul casco («Щель-3УМ») mostra un **anello** luminoso davanti all'occhio destro. Nel gioco **non c'è lo sguardo
libero**: in ШЛЕМ l'anello parte dal **centro della vista** in cui siete (`F1`, `F2`, `[`, `]`) e lo sposta il **comando di brandeggio**
(tastierino, cappello, levetta), dentro quella vista. I limiti sono quelli veri: **±60°** di lato, da **−15° a +60°** in alto, e la linea
di mira non va oltre i **20°/s** [M]. Nelle viste di fianco, che guardano a 90°, l'anello sta sul limite dei 60°. Cambiando vista torna al
centro. Si vede solo nelle viste di cabina, e **non designa bersagli a terra**. Il casco non emette.

### 9.14.6 L'interrogazione IFF

Il tasto `/` interroga col **Parol'** (il selettore IFF di `F9` dev'essere acceso). È un treno d'impulsi in avanti, entro 60° dall'asse e
80 km (STIMA). **Risponde solo chi ha il Parol'**: nel 1986 i reparti sovietici coi tipi che lo montano. Non rispondono i MiG-21 della NVA
(hanno il Kremniy), i civili, e mai la NATO. Chi risponde prende la **N** sulla lista. **Chi non risponde resta ignoto: non diventa un
nemico**, e in pace nessuno spara a un ignoto.

**Interrogare emette.** Ogni pressione è un secondo di emissione a 1,5 GHz, che i posti d'ascolto della NATO sentono come il Relyef o il
radar meteo: dopo cinque secondi d'ascolto la identificano, e la batteria va in allerta. Che cosa la NATO ascoltasse davvero del Parol' non
si è trovato: è una STIMA. Il debriefing conta le interrogazioni e dice se qualcuno le ha ascoltate.

### 9.14.7 I messaggi del registro

| Messaggio | Quando |
|---|---|
| «IRST ACCESO: CERCA, NON EMETTE», «IRST SPENTO» | la leva |
| «ВС: FASCIA VERTICALE», «ОПТ: CERCHIO SULL'ASSE», «ШЛЕМ: ANELLO DEL CASCO» (con «· IRST SPENTO» se lo è), «COMBATTIMENTO VICINO: SPENTO» | il tasto `` ` `` |
| «ФИ0: NESSUN CERCATORE» | entrando in Фи0 e a ogni `AGGANCIO`, senza un missile infrarosso sulla stazione scelta (con: §9.17.12) |
| «IRST: AGGANCIATO» (col modo), «IRST: AGGANCIO LASCIATO» | l'aggancio preso e lasciato |
| «IRST: NESSUN BERSAGLIO LÌ» | niente nel cerchio, nell'anello o sulla traccia, o troppo debole per l'aggancio |
| «IRST: AGGANCIO PERSO» | finita la memoria; la voce dice «AGGANCIO PERSO» |
| «AGGANCIO: IRST SPENTO», «AGGANCIO: NESSUNA TRACCIA SOTTO IL CURSORE», «AGGANCIO: NESSUNA TRACCIA SCELTA», «AGGANCIO: LA TRACCIA È FUORI DAL CAMPO DELL'IRST» | `AGGANCIO` che non può |
| «ВС: AGGANCIA DA SOLO NELLA FASCIA» | `AGGANCIO` in ВС senza bersaglio |
| «ШЛЕМ: SOLO NELLE VISTE DI CABINA» | `AGGANCIO` col casco fuori dalle viste di cabina |
| «IFF: INTERROGAZIONE n · TRACCE t · RISPOSTE r · EMETTE» | il tasto `/` |
| «IFF SPENTO: NESSUNA INTERROGAZIONE», «IFF: SENZA CORRENTE» | il tasto `/` che non può |

### 9.14.8 I numeri e la loro natura

| Valore | Natura |
|---|---|
| Campo 120° × 75°; finestre 60° × 10° e 20° × 5°, aggancio 3° × 3°; 50 km in coda e 15 di fronte; aggancio al 70%; oltre 25°/s; laser 0,3–3 km, 10 m; 5' | dato [M], dossier 33 §3.2 e 02 §2.1–§2.2 |
| Elevazione da −15° a +60° | [B] |
| Tempi di ciclo 18, 1,5 e 1 s | STIMA, dalla velocità di scansione del KOLS |
| Condizioni di riferimento della portata: 5000 m, 30 km di visibilità | STIMA |
| Firma infrarossa per classe (W/sr) | STIMA d'ordine di grandezza; le due del caccia a regime militare, in coda e di fronte, tarate sulle portate dell'OLS-27 |
| Estinzione dell'aria: 0,08/km al suolo che cala con 3000 m di scala, più 0,01; foschia da Kruse a 4 µm; pioggia da 0,3 a 1/km | STIMA dentro gli ordini di grandezza del dossier 06 §5.2; Kruse [M] |
| Terreno caldo dietro il bersaglio: soglia per 2,5 | STIMA |
| Memoria 3 s; dieci tracce nella scansione | STIMA |
| Falsi: 4° ciechi attorno al Sole, traccia falsa col Sole entro 8° dalla finestra, 1,5 falsi per giro sul campo intero a cielo coperto, durata un giro | STIMA: nessun numero trovato (ricerca del 10/11/2026) |
| Muso che copre sotto −12,7° sull'asse | misura sul modello; la posizione del sensore è STIMA |
| ВС 3°, −10…+50°, 1–3 s; ОПТ 2,5°; casco ±60°, −15…+60°, 20°/s | [B] DCS per i modi; [M] per il casco |
| ОПТ in 0,3 s; ВС con soglia per 1,2; anello di 2,5°; passaggio dal casco in 0,75 s | STIMA: il tempo di designazione dal casco non si è trovato (ricerca del 10/11/2026) |
| L'anello entro ±24° e ±14° dal centro della vista; classe riconosciuta dall'IRST entro 3 km in 2 s e a occhio entro 200 aperture; tracce di terra entro 3 km dalla propria posizione non mostrate | PROPOSTA DI GIOCO |
| Tracce da terra ogni 10 s | STIMA |
| Parol': interrogazione a 1,532 GHz; nella NVA solo alla fine degli anni '80; Su-24 col Parol' | dato [M]/[A], dossier 32 §7 |
| Parol' su MiG-23, MiG-27, Su-17, Mi-24, Mi-8, An-26 sovietici | STIMA: «comune a tutte le forze armate sovietiche» [M], tipo per tipo non trovato |
| Interrogatore: 500 W, 6 dBi, lobo di 60°; un secondo per pressione; 80 km | STIMA |

## 9.15 Il cannone GSh-301

*Dalla 0.79.0 (nodo 79, regola `cannone_079`). Progetto 08 §4; dati in `data/armi/gsh301.toml`, ognuno con la sua fonte o con la
scritta STIMA. È un modello di gioco: cadenza, modi, un indice di calore, una marca di mira fatta volando il proietto del gioco.*

Il GSh-301 è l'ultima risorsa, non l'arma del Prizrak: 150 colpi da 30 mm, dieci raffiche. Ogni raffica apre lo sportello (firma),
fa una vampata che di notte si vede e un rumore che a terra si sente, e lascia sul terreno proietti di un calibro che la NATO non ha.
Usatelo sapendo che cosa costa (§9.15.9).

### 9.15.1 Prima di sparare

1. **Colpi e nastro** si scelgono a terra, nella schermata del carico (§9.9): 0, 50, 100 o 150 colpi, e uno dei quattro nastri (§9.15.4).
2. **Armamento inserito**, in volo (col carrello compresso non si spara).
3. **ВПУ** sulla pagina ARMA (`8`): il cannone è pronto 10 s dopo.
4. **Sportello** in AUTO o APERTO (`U`). CHIUSO è la sicura: non spara.
5. **ВОЗД.–ЗЕМЛЯ** (`9` sulla pagina ARMA): la mira per un bersaglio in aria o a terra.
6. La stazione **CAN** (selettore STAZ. o tasto ARMA) porta la mira sull'HUD senza toccare il grilletto; col primo scatto (`Ctrl`
   sinistro) c'è comunque, nel modo ВПУ.

### 9.15.2 Il grilletto

Sulla tastiera restano i due tasti: `Alt` sinistro è il grilletto del cannone (tenuto), `Ctrl` sinistro il primo scatto, `Spazio` il
lancio e lo sgancio. Su joystick e gamepad c'è **un grilletto solo per l'arma scelta**, come sulla cloche del MiG-29 (decisione B3 del
10/11/2026): l'azione `grilletto_arma`. Se il ВПУ è inserito è il grilletto del cannone, e spara finché lo tenete; se è spento è il
pulsante di lancio e sgancio, una volta per pressione. Di serie sta sul grilletto del TCA (quello che prima sganciava) e sul clic della
levetta destra del gamepad; si rimappa dalle opzioni come ogni altro comando, e chi preferisce due pulsanti separati assegna `sgancio`
e `grilletto`. Il nastro non cambia: registra il grilletto del cannone e lo sgancio, come prima.

In AUTO lo sportello si apre alla pressione e **il fuoco parte solo a sportello aperto, 0,4 s dopo**: col primo scatto tenuto prima,
il ritardo non c'è.

### 9.15.3 I tre modi

| Modo | Che cosa fa | Natura |
|---|---|---|
| **ОТСЕЧКА**, di serie | 15 colpi a pressione, in 0,6 s; per la prossima serve lasciare il grilletto e aspettare **3 s** | 15: scelta dell'utente; il MiG-29 tagliava a 25 [M]; i 3 s [M] |
| **АВТ** | spara finché tenete, fino a **3/4 della dotazione** (112 colpi su 150); per il resto si ripreme. Quando la canna è calda il sistema di tiro **sospende il fuoco da sé** | 3/4 e le pause [M]; soglia e durata STIMA |
| **УЧЕБ.** | 7 colpi | [M] |

La cadenza è di 1500 colpi al minuto [M]: uno ogni 0,04 s, il primo 0,05 s dopo il grilletto (STIMA: il colpo è già in camera e non
c'è un rotore da avviare).

### 9.15.4 I nastri

| Nastro | Sequenza | Per che cosa |
|---|---|---|
| **MISTO**, di serie | OFZ, OFZ, BR | tutto; nessun tracciante |
| **ALTO ESPLOSIVO** | OFZ | aerei, mezzi leggeri, antenne |
| **PERFORANTE** | BR, BT | mezzi protetti, strutture |
| **CON TRACCIANTI** | OFZ, OFZT, BR | vedere la raffica, e farla vedere |

OFZ è l'esplosivo incendiario (49 g di esplosivo, spoletta che si arma a 150 m); BR il perforante con una piccola carica; BT il
perforante tracciante senza carica; OFZT l'esplosivo tracciante. Il tracciante brucia da 1,5 a 4 s [A]: di notte lo vedete voi e lo
vede chi sta a terra. La pagina ARMA dice che colpo c'è in camera. Le sequenze sono PROPOSTA DI GIOCO sul modello di nastri veri.

### 9.15.5 Calore, acqua, pausa

La pagina ARMA mostra l'**indice della canna** (CANNA) e l'**acqua** rimasta (ACQUA, 0,70 l alla partenza [M]).

- Ogni colpo alza l'indice di uno; scende di 4 al secondo finché c'è acqua, di 1 senza.
- L'acqua evapora solo sopra 15: con le raffiche di 15 distanziate di 3 s non si tocca, e basta per tutta la dotazione. Tenendo
  premuto in АВТ fino in fondo finisce: **ACQUA FINITA**.
- Oltre 30 la voce dice **CANNONE CALDO**. Oltre **40** il sistema di tiro sospende il fuoco per 2–4 s, anche col grilletto tenuto:
  sull'HUD lampeggia **ПАУЗА**, la voce dice **CANNONE: PAUSA**, ПР si spegne.
- Sopra 35 ogni colpo **consuma la canna**: la dispersione cresce, fino al doppio con la canna deformata («DEF.» sulla pagina).
- I 3 s, i 3/4 e la pausa li fa il **calcolatore**. Se è spento o guasto, in АВТ il cannone spara finché tenete: la canna passa i 60
  e il colpo rimasto in camera **può esplodere da solo** nei 40 s seguenti, anche a tiro finito (è successo davvero a un MiG-29 nel
  giugno 1986 [M]). Si perdono il cannone e lo sportello, la radice dell'ala sinistra prende un colpo, a volte anche il motore sinistro.

Tutte le soglie sono STIMA; vero è il principio.

### 9.15.6 La mira

*Dalla 0.80.1 le scritte del cannone stanno nelle zone dell'HUD (capitolo 3, §3.5): in alto a sinistra «VPU» e «CANN 150» coi colpi in
quarti (quattro barrette), e sotto ПР o ОТВ; nel tiro, in basso a sinistra, la lettera della sorgente con la distanza e «ПАУЗА»; nello
stato, in basso a destra, «ВПУ ОТСЕЧКА 150» (il modo coi colpi) e «SPORT. CH», «SPORT. AUT» o «SPORT. APR». Fino alla 0.80.0 erano un
riquadro al centro, sopra la scala di beccheggio.*

La distanza la sceglie il sistema da sé, e la lettera sull'HUD dice da dove viene:

| Lettera | Sorgente | Quando |
|---|---|---|
| **Л** | laser dell'IRST | in aria con un aereo agganciato dall'IRST entro 3 km; contro terra con l'IRST acceso, da 0,3 a 5 km lungo la linea di tiro |
| **Л** | laser della torretta | contro terra, torretta fuori col laser sul punto (la pagina ARMA scrive quale dei due) |
| **В** | quota e beccheggio | contro terra, col radioaltimetro acceso (che emette): il terreno come un piano. Sbaglia dove il terreno non è piano |
| **Б** | base del bersaglio | in aria senza traccia: 20 m d'apertura alare |
| **С** | nessuna | la marca a 600 m, senza ПР; o la griglia |
| **Р** | radar | in aria con un aereo agganciato dal radar (dalla 0.80) |

- **In aria con la traccia**, sotto i 1200 m: la **croce mobile**, con attorno l'arco della distanza (pieno a 1200 m, tacche ogni
  300). La croce è dove saranno i proietti sparati adesso quando avranno fatto quella distanza, vista dall'aereo che intanto continua
  la sua virata. Portate la croce sul bersaglio e sparate. Non conosce il moto del bersaglio: è giusta su un aereo che vira con voi, in
  coda; su uno che taglia dovete anticipare a occhio. **ПР** fra 200 e 1200 m, **ОТВ** sotto i 200.
- **In aria senza traccia**: la **дорожка**, due linee lungo la traiettoria prevista, larghe a ogni distanza quanto un aereo di 20 m
  d'apertura. Sparate quando le estremità alari toccano le linee. Vale solo in coda. Niente ПР.
- **Contro terra**: la **marca** (un cerchio col punto) è dove cadrebbero adesso i proietti. **ПР** fra 1800 m e la minima; **ОТВ**
  sotto i 400 m (di più se scendete ripidi): richiamate. I sovietici sconsigliavano il GSh-301 contro terra, per il calore [M]: qui è
  permesso, e il limite è la canna.
- **Griglia** (`\`): in millesimi, sempre disponibile, e l'unica senza calcolatore.

La dispersione è di 5 millesimi di diametro per l'80% dei colpi (STIMA): a 800 m sono 4 m.

### 9.15.7 Lo sportello

Aperto costa firma (di fronte e da sopra, come prima) e un poco di resistenza (STIMA: 0,03 m², circa 1 kN a 250 m/s al livello del
mare). Può guastarsi: **bloccato chiuso** (niente fuoco), **bloccato aperto** (firma e resistenza fino al rientro), **lento** (1,5 s
invece di 0,4). Succede di rado per usura (STIMA, una sortita su duecento), per una scheggia nella radice dell'ala sinistra, o per
un'autoaccensione. Col **ghiaccio** sopra i 2 mm può non aprirsi alla prima: riprova da sé un secondo dopo. Con lo sportello
danneggiato i gas di sparo possono far pompare il motore sinistro; altrimenti mai.

### 9.15.8 Il rinculo e i guasti

Mentre spara, il cannone frena l'aereo (una raffica di 15 toglie circa 0,35 m/s) e spinge il muso a sinistra e un poco in su; il
fly-by-wire lo riprende in un paio di secondi. In una raffica lunga le scosse possono mettere a tratti un apparato dell'avionica
(vero per i primi MiG-29 [M]; 1% per raffica oltre i 25 colpi, STIMA).

| Guasto | Che cosa succede |
|---|---|
| Mancata accensione | il colpo è perso con un decimo di secondo; alla terza il cannone si ferma |
| Nastro inceppato | fermo fino al rientro (raro) |
| Acqua finita, canna deformata, autoaccensione | §9.15.5 |

### 9.15.9 Che cosa costa: firma e prove

- **Lo sportello aperto** alza la firma radar per tutto il tempo, e il debriefing scrive quanti secondi.
- **La vampata** di notte è una luce: chi vi guarda da una batteria o da una colonna NATO vi vede molto più facilmente finché
  sparate, e coi traccianti finché bruciano. Di giorno non conta.
- **Il rumore**: batterie e colonne NATO entro 4 km (STIMA) sentono la raffica e si mettono in allerta.
- **I proietti** volano col loro peso e la loro resistenza, cadono, e scoppiano su quel che trovano: terreno, edifici, mezzi, antenne,
  aerei. Dopo 12 s di volo si perdono. Quelli a terra **restano** nello stato del teatro, come i crateri. Se qualcuno ha motivo di
  cercare (ha sentito, ha visto, o è stato colpito) sono una prova di grado alto: un calibro 30 × 165 lo ha solo il Patto.
- Bossoli e maglie restano a bordo (PROPOSTA DI GIOCO): non cadono, e pesano.
- Il **debriefing** dice i colpi, le raffiche, quanti a terra e quanti a ovest del confine, a segno, chi ha visto e chi ha sentito.

### 9.15.10 I messaggi del registro

«CANNONE: RAFFICA DI 15 · RESTANO 135 · CANNA 12», «CANNONE: PAUSA AUTOMATICA DI 2,7 S», «CANNONE: ACQUA FINITA», «CANNONE: MANCATA
ACCENSIONE, RIARMATO», «CANNONE: NASTRO INCEPPATO», «CANNONE: COLPO ESPLOSO IN CAMERA», «SPORTELLO BLOCCATO CHIUSO», «SPORTELLO BLOCCATO
APERTO», «SPORTELLO: GHIACCIO», «CANNONE: A SEGNO SU UN AEREO», «DANNEGGIATO: … · CANNONE», «FUORI USO: … · CANNONE», «ABBATTUTO A
CANNONATE: …».

### 9.15.11 Che cosa non c'è ancora

- L'anticipo calcolato sul moto del bersaglio: la croce conosce solo il vostro. (La distanza dal radar, «Р», c'è dalla 0.80: §9.16.5.)
- Il suono vero della raffica: per ora un campione provvisorio. La voce parlata (§9.11).
- (I caccia della reazione colpiti, e gli E-3 in orbita, dalla 0.82 cadono o rientrano danneggiati, capitolo 10, §10.11; un volo
  del calendario cade.)
- L'usura della canna non passa da una sortita all'altra: a ogni decollo la canna è nuova e l'acqua piena.
- Il colpo nemico nella cassetta delle munizioni.

### 9.15.12 I numeri e la loro natura

| Valore | Natura |
|---|---|
| 1500 colpi/min; 0,7 l d'acqua; 3 s fra le raffiche; 3/4 in automatico; 7 colpi d'addestramento; masse e cariche dei proietti; armamento a 150 m; tracciante 1,5–4 s; gittata utile 1200–1800 m a terra; croce sotto i 1200 m | dato [M]/[A], dossier 29 §3 e 33 §5 |
| 15 colpi in ОТСЕЧКА; i quattro nastri; bossoli trattenuti; sportello al primo scatto, 2 s; ВПУ pronto in 10 s; la marca a 600 m senza distanza | scelta dell'utente o PROPOSTA DI GIOCO (progetto 08 §10) |
| 870 m/s alla bocca | PROPOSTA del dossier 29 [B] |
| Primo colpo dopo 0,05 s | STIMA; cercata in rete il 10/11/2026 senza esito (si trova solo che non c'è un rotore da avviare) |
| Indice della canna: +1 a colpo, −4/s con l'acqua e −1/s senza; soglie 15, 30, 35, 40, 60; pausa 2–4 s; 0,006 l per punto; autoaccensione 1% per punto oltre 60, fino al 50%, fra 5 e 40 s; canna deformata dopo 75 colpi a caldo | STIMA |
| Dispersione: 5 millesimi di diametro all'80%, doppia a canna deformata | STIMA; cercata in rete il 10/11/2026 senza esito |
| Sportello: 0,03 m² di resistenza; 1,5 s da lento; 0,5% di guasto per sortita; ghiaccio oltre 2 mm, una volta su due | STIMA; la resistenza cercata in rete il 10/11/2026 senza esito |
| Rinculo: 492 N·s a colpo (proietto più una volta e mezza la carica), braccio 1,1 m a sinistra e 0,5 m sopra | CALCOLO del dossier 33 §5.4, bracci STIMA |
| Mancata accensione 0,2% a colpo; nastro inceppato 0,2% a raffica; scosse 1% a raffica lunga | STIMA |
| Vampata come 2000 m² di notte; traccianti 100 m²; rumore fino a 4 km | STIMA |
| ОТВ a 400 m contro terra, a 200 m in aria; ПР in aria da 200 m | STIMA; 200 m [B] |
| Aerei: un OFZ a segno abbatte una volta su tre un aereo piccolo, una su otto uno grande; perforanti la metà; bersaglio largo 0,2 aperture | STIMA di gioco |
| BT: 20 mm a 700 m/s, esponente 1,43; corazze per ruolo 3, 12 e 100 mm; fuori uso 3 volte su 10 | [M] per i 20 mm a 700 m del proietto terrestre; il resto STIMA |
| Un OFZ nell'erba secca accende 2 volte su 100 | STIMA |

## 9.16 Il radar aria-aria

*Dalla 0.80.0 (nodo 80, regola `radar_080`). Fonti: dossier 02 §3.4–§3.8, 33 §3.1, §3.3, §4 e §6, 06 §3.4 e §6.1;
`docs/08_progetto_puntamento_e_cannone.md` §3, §4.4, §5, §6.1. I dati stanno in `data/radar/prizrak_radar.toml`, ognuno con la sua fonte o
con la scritta STIMA; il modello è nel volume 2, capitolo C1 (§C1.3.11) e C5 (§C5.3.6). È sul modello dell'**N010 «Žuk»** del MiG-29M, che
volò solo dal 1987: nel gioco c'è per tutto il periodo, ed è un **anacronismo dichiarato**, come il canale termico (volume 3, capitolo 7).
Il radar **scopre, insegue, aggancia, misura, dà la distanza al cannone** e, dalla 0.81, **illumina per l'R-27R** e dà la zona di
lancio (§9.17); la sua scansione è riferita all'orizzonte (§9.17.11). Non ha modi contro terra.*

Il radar è il contrario del Prizrak. Vede lontano, di giorno e di notte, dentro le nubi, e dà la distanza dove l'IRST dà solo una
direzione. Ma **emette**, e chi ascolta lo sente da molto più lontano di quanto lui veda. Parte spento. Accenderlo è una scelta, e ha un
prezzo che si legge nel debriefing (§9.16.7).

### 9.16.1 Accenderlo: PUL

Sul pannello RADAR della console destra (`F9`), in basso a destra, il pulsante **PUL** gira fra tre stati:

| Stato | Che cosa fa |
|---|---|
| **PUL SPE** | Spento. È così alla partenza |
| **PUL GOT** (ГОТ) | Acceso, caldo e **zitto**. Non cerca. Emette solo quando gli chiedete un aggancio (§9.16.4), e finito l'aggancio tace di nuovo |
| **PUL IZL** (ИЗЛ) | Cerca nel suo settore ed **emette** di continuo |

Da spento ci mette **30 secondi** a scaldarsi: in quel tempo non fa niente, e l'HUD conta i secondi. Vuole la corrente dei generatori:
a batteria si spegne e perde il caldo. A terra si scalda ma non emette. Quando comincia a emettere la voce dice «RADAR: EMISSIONE», la spia
EMISSIONE del pannello si accende e l'HUD scrive **РЛС ИЗЛ**, in chiaro, nella prima riga dello stato in basso a destra; la frase della
voce sta nell'ultima riga a destra (dalla 0.80.1: prima tutte e due passavano al centro, sopra la croce e l'orizzonte).

### 9.16.2 I modi

| Modo | Che cosa fa |
|---|---|
| **ОБЗ** (scoperta), di serie | Il fascio spazza il settore. Ogni aereo visto è un'**eco**: una distanza e un azimut, che durano un quadro. Nessuna traccia |
| **СНП** (inseguimento durante la scansione) | Come ОБЗ, ma chi viene visto due volte su tre diventa una **traccia**, con la velocità e la qualità. Ne tiene **dieci**, le più pericolose (chi arriva prima). Gli altri restano echi. Una traccia non rivista va in memoria e poi si perde |
| **РНП** (inseguimento continuo) | Dopo l'AGGANCIO: il radar guarda **un bersaglio solo** e perde tutti gli altri. Misura la distanza a ±10 m e la velocità d'avvicinamento. Chi è agganciato, se ha un avvisatore, lo sa |
| **АТК** (attacco) | È РНП con l'armamento inserito e il cannone su ВОЗД.: la distanza va alla mira (§9.16.5) |

**ЗРП**, la zona dei lanci consentiti, c'è dalla 0.81 con un missile aria-aria sulla stazione scelta: §9.17.6.

Il modo si sceglie sulla pagina ВОЗД. dell'MFD sinistro (§9.14.2): il tasto **MEN** gira fra tre menu, la lista, la finestra di ricerca
e il radar. Nel menu del radar la pagina mostra il **quadro** (§9.16.3) e i tasti sono:

| Tasto | Che cosa fa |
|---|---|
| **MOD** | ОБЗ o СНП |
| **SEC** | Il settore in azimut: STRETTO 20°, MEDIO 50° (di serie), LARGO 120° |
| **BAR** | Le barre: 1, 2 o 4 (di serie). Ogni barra è una passata del fascio a una quota diversa: quattro barre coprono 11° in elevazione, una sola 3,5° |
| **PAS** | Il passaggio fra i sensori (§9.16.4) |
| **MEN** | Torna alla lista |

Più largo il settore e più barre, più cielo guardate e più lento il quadro: 50° con quattro barre sono circa **4 secondi**, 120° con
quattro barre 8,6, 20° con una barra mezzo secondo. Il settore **si sposta** col centro della finestra di ricerca (menu della finestra,
AZ−, AZ+, EL+, EL−): è lo stesso centro dell'IRST, e si ferma dove si ferma il suo, a ±60° di lato e da −15° a +60° in elevazione. Col
settore medio il radar arriva così a ±85°, col largo a ±90°. I limiti dell'antenna, **±90°** di lato e da **−40° a +56°** in elevazione,
valgono per intero quando insegue un bersaglio agganciato.

### 9.16.3 Che cosa vede, e che cosa no

| Bersaglio (un caccia di 3 m²) | Scoperta | Aggancio |
|---|---|---|
| Viene incontro, contro il cielo | **80 km** | 56 km |
| Si allontana (in coda) | **40 km** | 28 km |
| Viene incontro, e lo guardate dall'alto (il terreno dietro) | **48 km** | 34 km |
| Si allontana, dall'alto | 24 km | 17 km |

Sono le distanze a cui lo vede una volta su due per passata: più vicino quasi sempre, più lontano ogni tanto. Un aereo grande si vede
più lontano (un F-15, 25 m², a 136 km incontro), uno piccolo meno. La pioggia fra voi e lui accorcia.

- **Chi vola al traverso sparisce.** Il radar distingue gli aerei dal terreno per la velocità con cui si avvicinano o si allontanano. Chi
  vola di traverso alla vostra linea di vista (entro circa 6° dal traverso, a 250 m/s) per il radar ha la velocità del terreno, e il
  filtro lo toglie. È la «tacca Doppler». Un bersaglio agganciato che vira al traverso va in **memoria**; se entro 3 secondi non torna,
  l'aggancio è perso.
- **Il terreno copre.** Dietro un rilievo o sotto l'orizzonte non c'è eco.
- **La potenza ridotta.** La leva **POT.RID** del pannello RADAR, che già riduce il radar meteo, toglie due terzi della potenza anche a
  questo: vede a tre quarti della distanza (61 km invece di 80), ma chi ascolta lo sente a poco più di metà.
- **Mai il tipo.** Il radar dà distanza, direzione, velocità. Agganciato da due secondi dà la classe (caccia, grande, elicottero). Chi è,
  lo dice solo l'IFF, e solo per i nostri (§9.14.6).

**Il quadro** della pagina ВОЗД. ha la distanza in su e l'azimut di lato, da −90° a +90°. Le due linee punteggiate sono il settore, il
trattino che corre in basso è il fascio. Un punto è un'eco, un quadretto una traccia (col trattino in giù se si avvicina, in su se si
allontana), il quadrato pieno l'agganciato. In alto il modo e lo stato (SP, ГОТ, ИЗЛ; «1/3» con la potenza ridotta), sotto il settore,
le barre, il centro e la scala (20, 40 o 80 km, scelta da sé). In basso le tracce sul totale degli echi e, in aggancio, **D** la distanza
in km e **V** la velocità d'avvicinamento in m/s. Nella lista (menu LISTA) le tracce del radar hanno la lettera **Р**.

**Sull'HUD** in ATT-VOZ un'eco è un trattino, una traccia un quadretto aperto in alto. Dalla 0.80.1 ogni sensore ha **la sua marca**
sull'agganciato: il radar un **quadrato**, l'IRST il **cerchio** con le quattro tacche. Agganciati tutti e due sullo stesso bersaglio si
vede il cerchio nel quadrato, e nel tiro, in basso a sinistra, le due distanze: **D … Р** del radar e **D … Л** del laser dell'IRST.
La **prima riga dello stato**, in basso a destra, dice sempre che cosa fa il radar, **in chiaro quando emette**: **РЛС ГОТ**,
**РЛС ИЗЛ ОБЗ** o **РЛС ИЗЛ СНП** col **settore disegnato accanto**, **РЛС ИЗЛ РНП**, **РЛС ИЗЛ АТК**; sotto, **IRST AGG** ha la sua riga.
Il disegno del settore è una barretta di 25 punti che vale ±90°: il rettangolo è largo quanto l'azimut che il radar spazza (20°, 50° o
120°), sta dov'è il centro della ricerca ed è alto quanto le barre (una, due o quattro); il tratto chiaro che lo percorre è il fascio.
I numeri («50/4» fino alla 0.80.0) restano sulla pagina ВОЗД. Il radar che emette porta l'HUD in ATT-VOZ, salvo con la torretta fuori.

**Il settore non è stabilizzato sull'orizzonte**: è riferito all'asse dell'aereo, come la finestra dell'IRST. Con quattro barre copre
±5,5° dall'asse. In alto e piano il muso sta parecchi gradi sopra l'orizzonte (a diecimila metri e 850 km/h, sei o sette), e un aereo
alla vostra quota resta **sotto** il settore: abbassate il centro della ricerca dal menu FINESTRA (visto con le prove della 0.80.1).

### 9.16.4 AGGANCIO e i passaggi fra i sensori

Il gesto è quello di sempre (§9.14): marca sul bersaglio, **AGGANCIO**. Chi risponde:

- **La traccia del radar sotto il cursore** dell'HUD, o scelta nella lista con SEL e AGG: il radar. Su una traccia di СНП un secondo, su
  un'eco un secondo e mezzo.
- **In ОПТ e in ШЛЕМ, prima il sensore zitto.** Se l'IRST è acceso prova lui. Se non vede niente lì, e il radar è pronto (ГОТ o ИЗЛ), il
  registro scrive «IRST: NON LO VEDE · AL RADAR» e il radar prova lui: **da quel momento emettete**.
- **Con l'IRST spento**, il cerchio di ОПТ, l'anello del casco (0,75 s) e la fascia di ВС (solo in ИЗЛ) vanno al radar.
- AGGANCIO con un bersaglio agganciato lo lascia: prima quello del radar, poi quello dell'IRST.

**PAS**, nel menu del radar, passa il bersaglio da un sensore all'altro:

| Da | A | Perché | Tempo |
|---|---|---|---|
| IRST | radar | Per avere la distanza oltre i 3 km del laser. **Da lì si emette** | 0,5 s |
| radar | IRST | Per smettere di emettere. Riesce solo se l'IRST lo vede; allora il radar lo lascia e il **PUL torna su ГОТ** | 0,75 s |
| casco | radar | Con AGGANCIO in ШЛЕМ | 0,75 s |

**Verso terra il radar non passa niente**: non ha modi aria-superficie, non designa alla torretta e non dà la distanza al cannone su ЗЕМЛЯ.

### 9.16.5 La distanza al cannone: Р

Col radar agganciato e il cannone su ВОЗД., la mira del cannone (§9.15.6) prende la distanza dal radar: sull'HUD la sorgente è **Р**,
a ±10 m, e sotto i 1200 m c'è la croce mobile. Il radar viene prima del laser dell'IRST nell'ordine delle sorgenti: Р, Л, poi la base.

### 9.16.6 Guasti

Il radar è un apparato come gli altri. Una scheggia nel muso lo mette **a tratti** (vede a 0,7 della sua portata; sul quadro un «!»
accanto a ИЗЛ), una seconda **fuori uso**. Può guastarsi da solo mentre emette, di rado. Il registro lo dice: «RADAR COLPITO: A TRATTI»,
«RADAR: GUASTO, FUORI USO».

### 9.16.7 Che cosa costa

- **Chi ascolta a terra lo sente** come sente il Relyef, e molto di più: nel fascio da oltre cento chilometri, se c'è la linea di vista;
  sui lobi laterali, cioè di lato al settore, a una ventina di chilometri; di dietro quasi mai. Dopo qualche secondo l'ha identificato.
- Un radar da caccia in banda X, di tipo sovietico, sopra la Germania Ovest è **una prova per conto suo**, più pesante del Relyef, e più
  ancora se ha agganciato.
- **Chi è agganciato** lo sa: dalla 0.82 i caccia della NATO hanno l'avvisatore radar, lo dicono al controllore e virano; il loro
  avvisatore registra il vostro radar, ed è una prova (capitolo 10, §10.11).
- **I nostri vi sentono.** L'avvisatore di un MiG o di un Su sovietico o tedesco orientale sente il vostro radar come sentirebbe quello
  di un nemico. A est qualcuno saprà che c'era un radar che nessuno aveva in volo.
- Il debriefing scrive: «Il radar è stato ascoltato per … s da …», quanti aerei avete agganciato e per quanto, quanti avvisatori dei
  nostri vi hanno sentito. Se nessuno l'ha sentito, lo dice.

La pagina RCS scrive **РЛС IN EMISSIONE**, lampeggiante, in testa ai radar noti.

**PERICOLO dell'IFF.** La leva PERICOLO del pannello IFF (`F9`), sotto il suo coperchio, col Parol' acceso fa rispondere il vostro
risponditore come **aereo in emergenza**: gli interrogatori dei nostri vi riconoscono qualunque codice abbiate. Serve se state rientrando
danneggiati e non volete essere presi per un intruso. Il prezzo: a est sanno che c'era un aereo, e resta scritto.

### 9.16.8 I messaggi del registro

| Messaggio | Che cosa vuol dire |
|---|---|
| PUL: ГОТ… / PUL: ИЗЛ… / PUL: RADAR SPENTO | Il pulsante PUL |
| RADAR: EMETTE | Ha cominciato a emettere (anche in ГОТ, per un aggancio) |
| RADAR: AGGANCIATO · РНП | Un bersaglio agganciato |
| RADAR: NESSUN BERSAGLIO LÌ | Niente abbastanza forte dove avete chiesto: troppo lontano per l'aggancio, al traverso, coperto |
| RADAR: AGGANCIO PERSO / LASCIATO | Finita la memoria, o lasciato da voi |
| IRST: NON LO VEDE · AL RADAR | L'IRST non ha trovato niente e il radar prova lui: emettete |
| IRST → RADAR: EMETTE / RADAR → IRST / RADAR → IRST: IL RADAR TACE / L'IRST NON LO VEDE | I passaggi di PAS (sul vetro, dalla 0.85.0, «RADAR > IRST» e «IRST > RADAR»: il carattere dell'HUD non ha la freccia) |
| RADAR COLPITO… / RADAR: GUASTO… | §9.16.6 |
| IFF: PERICOLO… | La leva PERICOLO |

Con la regola spenta (i nastri di prima della 0.80) PUL e IFF PERICOLO dicono «NON COLLEGATO».

### 9.16.9 Che cosa non c'è ancora

- I missili aria-aria, le zone di lancio (ЗРП) e l'illuminazione per l'R-27R ci sono dalla 0.81: §9.17.
- Gli avvisatori dei caccia NATO e la loro reazione a un aggancio ci sono dalla 0.82 (capitolo 10, §10.11). Disturbo e contromisure:
  dalla 0.83, capitolo 10, §10.12.
- Echi falsi, e due aerei vicini che fanno un'eco sola: il radar di bordo non li ha.
- L'HUD in ATT-VOZ era affollato: dalla 0.80.1 è a zone fisse, col centro libero (capitolo 3, §3.5).
- L'IRST non è ancora un apparato che si guasta.

### 9.16.10 I numeri e la loro natura

| Valore | Natura |
|---|---|
| 80 km su un caccia; ±90° in azimut; banda X; Doppler a impulsi; in volo dal 1987 | dato [M], dossier 02 §3.6 |
| Riferito a 3 m² | STIMA [B] (02 §3.8); una fonte in rete dà 90 km su 5 m² |
| +56°/−40° in elevazione | [B]: è il dato dello Žuk-M; per l'N010 non trovato (ricerca del 10/11/2026) |
| Dieci tracce in СНП | dato [M] |
| In coda la metà; guardando in basso 0,6; aggancio a 0,7 della scoperta | dall'N019 del MiG-29 ([B] 70 e 35 km; [M] 40 su 60–70; [M] 40–50 su 60–70): per l'N010 non trovati |
| Quattro barre, settore di 50° che il pilota sposta | [B], dall'N019; i settori di 20° e 120° e le barre 1 e 2 sono STIMA |
| Fascio 3,5°; 2,5° fra le barre; 60°/s; 0,15 s a ogni inversione | STIMA |
| Tacca Doppler ±25 m/s | STIMA [B] dentro i 10–30 m/s del dossier 06 §3.4 |
| Aggancio in 1,5 s e 1 s; memoria 3 s; antenna a 60°/s; ±10 m e ¼ di grado in РНП; 150 m e 1° nella scoperta | STIMA; i tempi d'aggancio cercati in rete il 10/11/2026 senza esito |
| IRST → radar 0,5 s; radar → IRST e casco → radar 0,75 s | STIMA del progetto 08 §3.5 |
| ВС: 3°, da −10° a +50°, 1–3 s; ОПТ 2,5° | [B] (DCS), come per l'IRST |
| 30 s per scaldarsi; ГОТ che emette solo per l'aggancio; a terra non emette; POT.RID a un terzo; la classe dopo 2 s; il PUL che torna su ГОТ | PROPOSTA DI GIOCO |
| 5 kW di picco; 33 dBi; lobi laterali −25 dB, dietro −40 dB | STIMA |
| Guasto ogni 50 ore d'emissione; una scheggia su venti; a tratti 0,7 | STIMA |
| PERICOLO che vale con qualunque codice | PROPOSTA DI GIOCO; il segnale esiste [M] (02 §6.2) |

## 9.17 I missili aria-aria

*Dalla 0.81.0 (nodo 81, regola `aria_aria_081`). Fonti: dossier 29 §4, §12, §13 e §15, 33 §3.3–§3.6, 17 §1.2;
`docs/08_progetto_puntamento_e_cannone.md` §3.1–§3.6, §5.1–§5.6, §6, §7. I dati stanno in `data/armi/{r27r,r73,r60m}.toml` e in
`data/sensori/aria_aria.toml`, ognuno con la sua fonte o con la scritta STIMA; il modello è nel volume 2, capitolo D3. È un gioco: i
missili sono oggetti del gioco, un punto che vola con spinta e resistenza e insegue quel che il suo cercatore tiene.*

Il Prizrak porta tre missili aria-aria. Non è un caccia: li ha per difendersi e per le poche missioni in cui un aereo solo deve
sparire dal cielo. **Abbattere un aereo in pace è l'escalation, cioè il fallimento** (§9.17.8): il gioco lo permette e lo fa pagare.

| Missile | Guida | Dove sta | Quanti | Portata dichiarata | Dal |
|---|---|---|---|---|---|
| **R-27R** | radar semiattiva: il vostro radar deve illuminare il bersaglio fino all'impatto | baie principali, eiettore AKU-470 | 2 per baia | 2–42,5 km | 1984 |
| **R-73** | infrarosso, tutti gli aspetti, fino a 45° fuori asse | baie laterali, trapezio | 1 per baia | 0,3–30 km | 22/6/1984 |
| **R-60M** | infrarosso, fino a 17° fuori asse | baie laterali, trapezio | 2 per baia | 0,2–10 km | 1982 |

L'**R-13M** non si carica più (§9.17.9).

### 9.17.1 Il trapezio e l'eiettore

L'**R-27R** sta in una baia principale ed esce come una bomba: le baie si aprono (2,5 s), l'eiettore **AKU-470** lo spinge sotto
l'aereo, il motore si accende 0,3 s dopo, le baie si richiudono. L'AKU-470 è vero: era il lanciatore a espulsione del Su-27.

**R-73** e **R-60M** stanno nelle baie laterali su un **trapezio a rotaia**: la porta laterale si apre (0,5 s), il trapezio porta
il missile fuori, nel flusso (0,7 s), e solo lì il cercatore vede. Il motore si accende sulla rotaia. Dopo il lancio il trapezio rientra
(0,9 s) e la porta si chiude (0,5 s). **Il trapezio è una finzione dichiarata**: nessun aereo sovietico ne aveva uno, è parte dell'aereo
inventato, sul precedente vero delle baie laterali dell'F-22 (volume 3, capitolo 7).

### 9.17.2 Il gesto: due volte il pulsante di lancio

Scegliete la stazione (`STAZIONE` sul pannello `F7`, o `ARMA` sulla pagina ARMA): **L** per i missili delle laterali, **B1** o **B2** per
l'R-27R. L'HUD passa in **ATT-VOZ**.

**R-73 e R-60M:**
1. designate il bersaglio: con l'IRST, col radar, col casco o sull'asse (§9.17.3);
2. **`Spazio`**: esce il trapezio. L'Ekran scrive «TRAPEZIO L1: FUORI, IL CERCATORE GUARDA»;
3. dopo 1,2 s il missile è fuori e il cercatore cerca dove gli avete detto: in cuffia un **tono basso e rado**. Quando aggancia (0,3 s),
   il tono diventa **alto e fitto**, l'HUD scrive **CERC AGG** e, se siete dentro la zona, lampeggia **ПР**;
4. **`Spazio`** di nuovo: lancio. Il trapezio rientra da sé.

In tutto la porta laterale resta aperta circa **tre secondi e mezzo**. Se portate fuori il trapezio e non lanciate, dopo **12 secondi
rientra da solo**. Cambiare stazione lo fa rientrare subito.

**R-27R:**
1. radar in **РНП** sul bersaglio (§9.16.4): è lui il «cercatore». L'HUD mostra la zona e **ПР**;
2. **`Spazio`**: le baie si aprono, il missile parte 2,5 s dopo;
3. **tenete il radar agganciato fino all'impatto.** L'HUD scrive «R-27R 12 S ИЛЛ» finché il radar illumina.

Non si lancia senza aggancio: «LANCIO NEGATO: CERCATORE NON AGGANCIATO», «LANCIO NEGATO: SERVE РНП». Nel 1986 un missile che si aggancia
da solo dopo il lancio non c'era.

### 9.17.3 Chi dice al cercatore dove guardare

| Sorgente | Come | Distanza e zona | Sull'HUD |
|---|---|---|---|
| **IRST** agganciato | `AGGANCIO` con l'IRST (§9.14) | sì entro 3 km (telemetro laser); oltre no | CERC AGG **Л** |
| **Radar** in РНП | `AGGANCIO` col radar (§9.16.4) | sì, sempre; ma emette | CERC AGG **Р** |
| **Casco** (ШЛЕМ) | l'anello sul bersaglio; il cercatore va lì **qualunque cosa abbiano agganciato IRST e radar** | no | CERC AGG **Ш** |
| **Asse** (Фи0) | il bersaglio sotto l'asse dell'aereo, entro 2,5° | no | CERC AGG **Ф** |

Col casco l'**R-73** aggancia fino a 45° dall'asse. L'**R-60M** solo entro 17°, e col casco **il bersaglio va tenuto nell'anello fino al
lancio**. Senza designazione il cercatore non sa dove guardare: «NO DESIGNAZIONE».

**Senza distanza non c'è zona** (casco, Фи0, IRST oltre i 3 km). Allora **ПР vuol dire solo «il cercatore vede»**, e la distanza la
stimate a occhio: l'HUD scrive «D -- SENZA ЗРП».

### 9.17.4 Che cosa vede il cercatore infrarosso, e quando perde

- **In coda vede lontano, di fronte poco.** Un caccia a regime militare: l'R-73 lo aggancia a 20 km da dietro e a 4 km di fronte;
  l'R-60M a 10 e a 2 km. Col postbruciatore di più, col motore al minimo di meno.
- **Guardando in basso** il terreno caldo sta dietro al bersaglio, e serve il doppio del segnale: si aggancia più vicino.
- **Una nube** sulla linea lo acceca. **La pioggia** accorcia.
- **Il Sole**: entro 5° (R-73) o 6° (R-60M) dal Sole il cercatore prende il Sole.
- **Troppo veloce**: se la linea di mira corre più di 60°/s (R-73) o 35°/s (R-60M) il cercatore non le sta dietro.

Quando perde, l'Ekran dice perché («CERCATORE R-73: PERSO (NUBE)») e la voce dice «AGGANCIO PERSO». Dopo il lancio vale lo stesso: un
missile che perde il bersaglio per più di mezzo secondo **va dritto** e non riaggancia.

### 9.17.5 L'R-27R e l'illuminazione

L'R-27R segue il riflesso del vostro radar. Finché il radar è in РНП su quell'aereo, il missile guida. Lo perdete, e il missile va
dritto, se:
- **spegnete il radar** o lo mettete in ГОТ;
- il bersaglio **vira al traverso** e cade nella tacca Doppler (§9.16.3);
- il terreno lo copre, o esce dai **limiti dell'antenna** (virando via voi, per esempio);
- agganciate **un altro** bersaglio.

Se l'illuminazione torna entro **2 secondi** il missile riprende. Oltre, è perso: «R-27R N. 1: BERSAGLIO PERSO (SENZA ILLUMINAZIONE), VA
DRITTO». Non si lancia col bersaglio oltre 50° dall'asse («FUORI ASSE»).

Vuol dire fino a un minuto di radar agganciato, in volo verso il bersaglio. È il contrario di come vive il Prizrak.

### 9.17.6 La zona di lancio sull'HUD

A destra, fra la scala di beccheggio e il nastro della quota, c'è la **scala della distanza**. Il fondo scala dipende dal missile:
10 km per l'R-60M, 20 km per l'R-73, 60 km per l'R-27R.

| Segno | Che cos'è |
|---|---|
| tacca lunga in alto | **Dр макс**: da più lontano il missile non arriva, anche se il bersaglio va dritto |
| tacca corta | **Dр2 макс**: da qui arriva anche se il bersaglio vira via a 6 g |
| tacca lunga col punto, in basso | **Dр мин**: da più vicino la spoletta non fa in tempo ad armarsi |
| linea verticale accanto alla scala | la zona, fra Dр мин e Dр макс |
| triangolo | la distanza di adesso |

Nelle righe del tiro, in basso a sinistra: «ЗРП 0,3-7,8» (minima e massima in km) e la distanza con la sua sorgente. Sulla pagina ARMA
c'è anche Dр2 макс.

La zona **non è una tabella**: il calcolatore fa volare il missile del gioco contro il bersaglio designato, come fa con la bomba per
l'indice di sgancio, e la rifà ogni secondo. Cambia con la vostra quota e velocità e con la rotta del bersaglio:

| Missile | In coda, in basso | In coda, in quota | Di fronte, in quota |
|---|---|---|---|
| R-60M | 3,6 km a 500 m | 9,6 km a 12 km | 10 km (ma il cercatore di fronte vede a 2) |
| R-73 | 4,6 km a 1 km | 11,6 km a 10 km | 30 km (ma il cercatore di fronte vede a 4) |
| R-27R | 7,8 km a 1 km | 19,6 km a 10 km | 42,5 km |

- **ПР** lampeggia quando il cercatore è agganciato, siete dentro la zona e nessun limite di lancio è superato. La voce dice «LANCIO
  CONSENTITO».
- **ОТВ** quando siete sotto Dр мин: troppo vicini, allontanatevi.
- Fuori zona ma col cercatore agganciato potete lanciare lo stesso: l'Ekran scrive «LANCIO FUORI ZONA».

**I limiti di lancio**: inclinazione entro 30°, Mach entro 1,2 (sono quelli delle baie); carico entro 7 g per l'R-60M, 8 g per l'R-73,
5 g per l'R-27R, che non vuole nemmeno un rollio oltre 50°/s. Se uno è superato, è scritto fra le righe del tiro e sulla pagina ARMA, e
il lancio è negato.

### 9.17.7 La pagina ARMA e il carico

Sulla **pagina ARMA**, con un missile aria-aria sulla stazione: il lanciatore («TRAP L1 FUORI», «AKU-470 BAIE CHIUSE»), il cercatore
(«CERC AGGANCIATO Л», o perché non vede), la distanza con la zona, Dр2 макс, il limite di lancio superato, ПР o ОТВ.

Nella **schermata del carico** i missili dicono da dove partono («LANCIATORE: TRAPEZIO A ROTAIA», «EIETTORE AKU-470»). Ogni R-73 pesa
105 kg più 34 kg di trapezio; due R-60M 88 kg più il trapezio; ogni R-27R 253 kg più 120 kg di eiettore. Lanciato un missile da una
parte sola, l'aereo resta sbilanciato e il SAU compensa.

### 9.17.8 Che cosa costa

- **La porta laterale aperta** alza la firma radar: sette volte di lato e da sotto, due di fronte, per i tre secondi e mezzo del lancio.
  Il pannello della firma scrive «PORTA LATERALE» al posto di «BAIE CHIUSE», e la pagina RCS «PORTA LAT.».
  Un trapezio guasto che resta fuori la tiene alta fino all'atterraggio.
- **Il radar acceso** per l'R-27R è sentito da ogni ascoltatore (§9.16.7), in aggancio, per tutto il volo del missile.
- **La fiamma del lancio** di notte si vede: chi vi stava guardando ha visto partire un missile.
- **I resti del missile** arrivano sempre a terra, con le marche sovietiche: una prova di grado 7. Un missile caduto intero, senza
  scoppiare, di grado 8.
- **Un aereo abbattuto** lascia i rottami con le barre della testata: grado 8, la negabilità se ne va e la tensione sale. Un aereo
  **danneggiato** rientra con le schegge dentro (grado 7) e dichiara l'emergenza.
- **Un aereo di linea accanto al bersaglio** (*dalla 0.95.0*, regola `errore_095`; capitolo 10, §10.17): il cercatore può prendere lui. Per un missile a infrarosso (R-73, R-60M) basta che stia nel campo del cercatore, 2,5° intorno all'asse ed entro 8 km; per l'R-27R nella cella del vostro radar che illumina, entro 300 m in distanza e, di traverso, entro la distanza per 3°, al più 1500 m (STIMA). Allora lo prende una volta su due (PROPOSTA DI GIOCO), dal seme; il registro scrive «R-73 N. 1: IL CERCATORE HA PRESO UN ALTRO AEREO», e la spoletta lavora sull'aereo nuovo. Un'arma vostra su un civile vale voto 1 e la carriera chiusa (capitolo 12, §12.1.7).

Il debriefing scrive ogni lancio con la distanza, ogni esito, quanti secondi d'illuminazione, quanto è stato fuori il trapezio e chi ha
visto.

Che cosa succede all'aereo dipende da dove scoppia la testata: dentro il raggio letale (3,5 m per l'R-73, 2,5 m per l'R-60M, 10 m per
l'R-27R) cade; poco oltre può cadere o restare danneggiato. Gli aerei grandi reggono meglio, soprattutto contro l'R-60M.

### 9.17.9 L'R-13M

L'R-13M è nei dati del gioco ma **non si carica**. Il suo cercatore vuole il freon dal lanciatore: sul trapezio del Prizrak, che è già
un'invenzione, sarebbe un'invenzione in più (decisione del 10/11/2026). Un nastro di prima che lo portava si rivede lo stesso.

### 9.17.10 I guasti

A ogni uscita il trapezio può guastarsi (raro): **lento** (tre volte il tempo), **bloccato dentro** («TRAPEZIO L1: BLOCCATO, NON
ESCE»: quel missile non si lancia), **bloccato fuori** (dopo il lancio non rientra, e la firma resta alta). L'HUD scrive «TRAP.
BLOCCATO».

### 9.17.11 Il designato unico e il radar stabilizzato

Due cose cambiano insieme ai missili (regola `aria_aria_081`):

- **Un solo bersaglio designato.** È d'aria se state puntando un missile aria-aria o il cannone su ВОЗД., di terra con le bombe, le
  guidate aria-superficie e il cannone su ЗЕМЛЯ. Un bersaglio d'aria non passa mai a un'arma di terra, né il contrario. Per le bombe
  non cambia niente.
- **Il radar guarda l'orizzonte.** Fino alla 0.80.1 il settore di ricerca seguiva il muso: a diecimila metri, col muso sei gradi su, un
  aereo alla vostra quota usciva dal settore e bisognava abbassare a mano il centro. Ora la scansione è riferita all'orizzonte e alla
  prua: il centro che mettete è un angolo sopra o sotto l'orizzonte, e resta lì anche in virata. I limiti dell'antenna restano quelli,
  dal muso (±90°, da −40° a +56°): tirando molto su, quel che sta sotto esce lo stesso.

### 9.17.12 I messaggi del registro

| Messaggio | Quando |
|---|---|
| «TRAPEZIO L1: FUORI, IL CERCATORE GUARDA» | al primo `Spazio` |
| «TRAPEZIO L1: RIENTRA, NESSUN LANCIO» | dopo 12 s fuori senza lanciare |
| «TRAPEZIO L1: BLOCCATO, NON ESCE», «…: BLOCCATO FUORI» | guasto |
| «CERCATORE R-73: AGGANCIATO · IRST» (o RADAR, CASCO, ФИ0) | il cercatore ha preso il bersaglio |
| «CERCATORE R-73: PERSO (NUBE)» (o SOLE, DEBOLE, FUORI CAMPO, TERRENO, TROPPO VELOCE, FUORI ANELLO, SPARITO) | lo ha perso |
| «R-27R: SENZA ILLUMINAZIONE (RADAR SPENTO)» (o SERVE РНП, RADAR IN MEMORIA, FUORI ASSE) | il radar non tiene più il bersaglio |
| «LANCIO R-73 N. 1 · L1 · QUOTA 5000 M · D 2,5 KM» | lancio; «D --» se la distanza non si sapeva |
| «LANCIO R-27R N. 2 · B1 · … · IL RADAR ILLUMINA» | lancio dell'R-27R |
| «LANCIO NEGATO: …» | cercatore non agganciato, serve РНП, o un limite di lancio |
| «LANCIO FUORI ZONA» | lanciato col cercatore agganciato ma fuori dalla zona |
| «R-73 N. 1: BERSAGLIO PERSO (…), VA DRITTO» | in volo |
| «R-73 N. 1: IL CERCATORE HA PRESO UN ALTRO AEREO» | *dalla 0.95.0*: un aereo di linea nel campo del cercatore, o nella cella del radar per l'R-27R, ha preso il posto del bersaglio (§9.17.8; capitolo 10, §10.17) |
| «AEREO CIVILE ABBATTUTO: …», «AEREO CIVILE COLPITO: …» | *dalla 0.95.0*: un'arma vostra ha colpito un volo civile |
| «R-73 N. 1: ABBATTUTO RHEINSTERN 963 · A 1,2 M» | l'aereo cade; *dalla 0.94.0* il registro scrive le compagnie civili coi nomi inventati (capitolo 10, §10.16) |
| «R-73 N. 1: A SEGNO, DANNEGGIATO … · A 4,1 M» | colpito, non cade |
| «R-60M N. 1: AUTODISTRUZIONE · MANCATO DI 340 M» | fine del volo |
| «R-27R N. 1: A TERRA», «…: A TERRA NON ARMATO, INTERO» | il missile è arrivato al suolo |

### 9.17.13 Che cosa non c'è ancora

- Le **contromisure**: dalla 0.83 i bengala dei caccia portano via R-73 e R-60M, e l'IRST può restare sul bengala (capitolo 10, §10.12). Dalla 0.83 un missile a motore spento sotto Mach 1 non guida più, e la zona di lancio ne tiene conto.
- I **caccia NATO** dalla 0.82 sanno di essere agganciati o illuminati, rompono se vedono il missile e, attaccati, rispondono;
  colpiti, cadono o rientrano danneggiati, e così gli E-3 in orbita (capitolo 10, §10.11). I voli del calendario cadono.
- Le **porte laterali e il trapezio** non sono nel modello dell'aereo: dalla vista esterna si vedono la fiamma e la scia.
- Il **rumore** del lancio non lo sente nessuno a terra; la fiamma si vede solo di notte.
- Il motore dell'R-27R che non si accende dopo l'espulsione.

### 9.17.14 I numeri e la loro natura

| Valore | Natura |
|---|---|
| Masse, misure, portate dichiarate, date, 40 g dell'R-73, 42–47 g dell'R-60M, 7 g e 5 g al lancio, rollio < 50°/s, autodistruzione dell'R-60M a 25 s, volo dell'R-27R 60 s | dati [A] e [M], dossier 29 §4.1 |
| Fuori asse ±45° (R-73) [A], ±17° (R-60M) [B], ±50° (R-27R) [M]; inseguimento 60°/s [M] e 35°/s [M]; giroscopio ±75° (R-73) [A] | dossier 29 §4.1, 33 §3.5 |
| Raggio letale dell'R-73: 3,5 m | [M]/[A], dossier 16 §2.12 |
| Spinte e durate dei motori; resistenza; costante di navigazione 4; carico dell'R-27R 25 g; finezza 5 | STIMA. L'R-27R tarato alla 0.81: 6 s e 70 kg di propellente [B] (un forum, dalla ricerca in rete) |
| Portata d'aggancio dei cercatori (20 e 10 km in coda); campo istantaneo 2,5° e 2°; aggancio in 0,3 s; Sole 5° e 6°; fondo ×2 e ×2,5 | STIMA |
| Giroscopio dell'R-60M 35°; volo e autodistruzione dell'R-73 40 s; raggi delle spolette (12, 5, 5 m); raggi letali di R-27R (10 m) e R-60M (2,5 m); carico al lancio dell'R-73 (8 g) | STIMA: non trovati |
| Trapezio: 0,5 s, 0,7 s, 0,9 s, 0,5 s; rientro 0,3 s dopo il lancio | STIMA [B], dossier 17 §1.2 e 29 §13.5. Il trapezio è FINZIONE dichiarata |
| AKU-470: 6 m/s | STIMA [B] dentro i 5–7 m/s del dossier 29 §13.4: corsa e velocità vere non trovate |
| Porta laterale: firma ×7 di lato e da sotto | [B], dentro il ×5–10 del dossier 01 §7.9; ×2 di fronte è STIMA |
| Due pressioni del pulsante; rientro da solo dopo 12 s; una zona al secondo; fondo scala 10, 20, 60 km; il tono in cuffia | PROPOSTA DI GIOCO |
| Bersaglio che manovra a 6 g per Dр2 макс; margine del 3% sulla zona; memoria 2 s e 0,5 s | STIMA |
| Esito: probabilità lineare fra il raggio letale e 1,2 volte il raggio della spoletta; fattori sui grandi 0,9, 0,6, 0,4 | STIMA di gioco |
| Gradi delle prove: 8 rottami e missile intero, 7 resti e schegge, 3 la fiamma vista | scelta di gioco, sulla scala del dossier 23 §4.8 |
