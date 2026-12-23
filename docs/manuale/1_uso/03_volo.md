# Capitolo 3 — Il volo

*Stato: prima versione giocabile (nodo 3 del motore, 3/11/2026), con la circuitazione dal nodo 9, i danni dal nodo 10, la pagina SAU dal nodo 11 e l'HUD completo dal nodo 12. Riferimenti: dossier 09 (aerodinamica e modello di
volo), `data/aerei/prizrak/`. Flap, aerofreno e carrello ci sono dal nodo 56 (§3.8), il decollo dalla Sosna dal nodo 59 (§3.10), l'atterraggio dal nodo 60 (§3.13).*

## 3.1 Che aereo pilotate

Il Prizrak è un aereo grande per un caccia:
- 21,5 m di lunghezza e 62 m² d'ala, come un Su-27;
- 21–26 tonnellate in missione;
- due motori da 7,6 t a secco e 12,5 t col postbruciatore.

Non è un aereo da duello. Sale e accelera meno di un MiG-29 e vira peggio, ma va lontano e non si vede.

La forma sfaccettata che lo rende difficile da vedere al radar lo rende anche **instabile in beccheggio**: senza
calcolatore divergerebbe in un secondo o due. Lo tiene in volo il **fly-by-wire SDU-6S**, costruito sul modello di
quello del Su-27, l'unico sovietico in servizio negli anni '80.

## 3.2 I comandi

| Comando | Tastiera | Joystick | Gamepad |
|---|---|---|---|
| Cloche (rollio e beccheggio) | frecce: ↑ spinge, ↓ tira | stick | levetta sinistra |
| Pedaliera | `,` e `.` | torsione o pedaliera (da assegnare nelle opzioni) | grilletti |
| Manetta | `=` più, `-` meno | asse della manetta (da assegnare nelle opzioni) | croce su e giù |
| Postbruciatore | `Tab` (acceso o spento) | — | dorsale destro |
| Ritorno all'orizzonte | `H` | — | `Back` |
| Quota barometrica | `Q` | — | `Start` |
| Ripartire dopo uno schianto | `R` | — | — |
| Torretta fuori o dentro | `T` | — | — |
| Viste del cockpit | `F1`–`F3`, `F6`–`F9` (capitolo 2) | — | — |

Con i tasti la cloche non scatta a fondo corsa: si sposta a 3 unità al secondo finché tenete il tasto e torna al
centro quando lo lasciate. Gli assi e i tasti si cambiano dalle opzioni, schede TASTI E PULSANTI e JOYSTICK (capitolo 2,
§2.10): l'asse si assegna muovendolo fino in fondo, e la scheda JOYSTICK mostra assi e pulsanti in diretta.

## 3.3 Che cosa fa il fly-by-wire

- **Beccheggio:** la cloche comanda il **fattore di carico**, non l'equilibratore.
  - Cloche al centro: 1 g, quindi l'aereo tiene la traiettoria che ha.
  - Tutta tirata: 7 g. Tutta spinta: −2,5 g.
  - Inclinati in virata, per non scendere dovete tirare un po'.
- **Limitatore di α:** non lascia superare **24°** di incidenza, nemmeno a bassa velocità col postbruciatore. Vicino
  al limite l'HUD scrive **ANGOLO CRITICO**; vicino al limite di g scrive **SOVRACCARICO**.
- **Rollio:** la cloche comanda la **velocità di rollio**. Lasciata la cloche, l'aereo smette di rollare e resta
  inclinato.
- **Imbardata:** lo smorzatore coordina la virata da solo. I pedali servono per le correzioni fini.

## 3.4 L'autopilota SAU-6S

- **Ritorno all'orizzonte** (`H`): da qualunque assetto, anche rovesciati, livella le ali e porta la traiettoria in
  orizzontale. È il pulsante da premere quando non sapete più dov'è il cielo.
- **Quota barometrica** (`Q`): livella le ali e tiene la quota del momento in cui lo inserite.
- Se muovete la cloche oltre una piccola soglia, l'autopilota si scollega: comandate voi.
- L'HUD mostra il modo inserito fra le righe di stato, in basso a destra (**SAU ORIZZ**, **SAU QUOTA**, **SAU CERCHIO** col raggio, **SAU IPPODROMO**, **SAU ROTTA**, e sotto **SUOLO** con l'altezza e la regolazione se segue il terreno, o **CABRATA AUTOM.**) e la quota impostata sul nastro della quota.

### 3.4.1 La pagina SAU

*Nodi 9 e 11 del motore, versione 0.11.0 (4/11/2026). Dossier 09 §3.3: i modi sono quelli dei SAU reali.* L'autopilota si comanda dalla pagina **SAU** dell'MFD sinistro. Dice il modo, la quota impostata e quella vera,
l'altezza sul suolo, l'inclinazione, e dove state andando. Premere il modo acceso lo spegne; muovere la cloche scollega tutto. `H` e `Q` restano da tastiera.

| Tasto | Che cosa fa |
|---|---|
| **ROT** | Segue i punti del piano in ordine, cambiandoli man mano, alla quota impostata; inclinazione al massimo 40°. Finiti i punti resta in quota con le ali livellate. Cambiate il piano (capitolo 12) e va subito dove dite |
| **CIR** | Gira attorno a un punto, come un AC-130. Un altro tocco: **IPP**, l'ippodromo sullo stesso punto. Un altro: spento |
| **QUO** | Ali livellate e la quota di adesso. Durante la rotta: smette di seguire i punti e tiene la quota impostata |
| **SUO** | Il tasto della pagina SAU, premuto di nuovo, sulla pagina si chiama così: l'**inseguimento del terreno**. Con ROT, CIR, IPP o QUO tiene l'altezza sul suolo invece della quota; a SAU spento è il direttore sull'HUD. Gira fra **MOR**, **DUR** e spento |
| **Q+**, **Q-** | La quota impostata, a multipli di 100 m; ci va in salita o in discesa morbida. Passando fra rotta, cerchio e quota, la quota impostata resta |
| **RAG**, **QUO**, **VER**, **LUN** | In cerchio e in ippodromo, al posto di QUO: sceglie che cosa regolano i due tasti accanto. **RAG**, il raggio (**R+**, **R-**, 500 m per volta), è quello di partenza. **QUO**, la quota di stazionamento (**Q+**, **Q-**, 100 m per volta): l'aereo ci va continuando a girare. **VER**, il verso (**ORA** orario, **ANT** antiorario). **LUN**, solo in ippodromo, la lunghezza delle gambe (**L+**, **L-**, 1 km per volta) |

**La circuitazione.** Il punto è quello a cui la torretta è agganciata, se è fuori (capitolo 7, §7.3); altrimenti il punto di rotta scelto sulla pagina PIAN, altrimenti il prossimo. Il raggio è la
distanza di adesso, fra 1 e 20 km, e cambia di 500 m. Il verso è quello in cui state già andando. L'inclinazione viene dal raggio e dalla velocità, al massimo 55°: un raggio più stretto di quanto si può volare a quella velocità non si
raggiunge, e l'autopilota vola il cerchio più stretto possibile. A 850 km/h sono poco meno di 5 km.

**La torretta in circuitazione.** Il cerchio serve per aspettare e per navigare: la torretta il punto non lo tiene. Il brandeggio è quello reale della Kaira, ±35° di lato, e il ventre, in virata, guarda fuori dal cerchio mentre il punto sta dentro. Per vederlo servirebbero almeno cot²(A/2)·v²/g di quota, dove A è il limite: a ±35° più di 30 km a 630 km/h. Non dipende dal raggio, e nessun valore lo risolverebbe a bassa quota: anche a ±90° sarebbero 3 km. Il punto esce dal brandeggio: la torretta si ferma dov'è, scrive LIMITE e lo riprende quando rientra. Il SAU non regola la manetta: in virata l'aereo rallenta, e se troppo lento cade.

**L'ippodromo.** Premendo di nuovo **CIR** il cerchio diventa un ippodromo sullo stesso punto, e il tasto si chiama **IPP**. Un altro tocco lo spegne. Sono due gambe dritte e due semicerchi. Il punto sta a metà della gamba d'andata, sulla rotta che portava a lui quando l'avete inserito: lo si sorvola a ogni giro, a 1 m dal punto il primo passaggio e poi a 60–90 m, 232 m a 930 km/h, e con le ali livellate la torretta lo tiene da lontano fino a dopo il sorvolo, senza limiti di quota. Col raggio di 2 km la curva esce dal disegno e il passaggio manca il punto di 3,8 km. In curva si perde. Misurati, sul punto entro 8 km, per giro a 890 km/h: 37 s da 300 m, 38 s da 600 m, 51 s da 1000 m, 70 s da 3000 m; a 705 km/h 52, 58, 70 e 98 s. Sotto i 900 m circa, a 850 km/h, la torretta non regge il sorvolo e riprende il punto subito dopo. Volate la gamba sul punto: con ±35° di lato, a 600 m e 890 km/h, un punto a 1,5 km dalla gamba costa un terzo del tempo, a 3 km più di metà. Si regolano col selettore: **RAG** il raggio (6 km all'inizio, almeno 2), **QUO** la quota di stazionamento, **VER** il lato delle curve, **LUN** la lunghezza delle gambe (20 km all'inizio, da 4 a 40). **FUORI DALLA ZONA**: un ippodromo o una misura che uscirebbe dal limite della zona non si accetta, e resta quello di prima. Misurato: 600 s da 3300 m, sorvolo a 1 m dal punto, quota entro 6 m, linea di mira sul punto per il 93% del tempo sulla gamba d'andata entro 9 km, dove i primi secondi dopo la curva sono la torretta che lo riprende a 15°/s. **Sulle carte** (CART, PIAN e `F3`) l'ippodromo è il giro intero a tratti, con un rombo sul punto scelto; il cerchio è disegnato allo stesso modo. Sulla carta PIAN, a tutto il tragitto, il percorso entra sempre nella scala. Il giro disegnato è quello che avete impostato: col raggio di partenza di 6 km l'aereo gli resta entro 240 m. Con un raggio più stretto di quanto l'aereo può virare, in curva esce e rientra sulla gamba: misurati 2,8 km col raggio di 2 km a 690 km/h.

**Seguire il suolo (SUO).** Il radar Relyef guarda avanti e in basso, e dà al SAU il profilo davanti: il SAU sale quanto basta per passare ogni rilievo, anche lungo la virata. Il tasto gira: **MOR** regolazione morbida, **DUR** dura, poi spento e si torna alla quota di adesso. L'altezza parte da quella di adesso, ai 100 m, e si regola con **Q+** e **Q-** fino a 1500 m. In cerchio e in ippodromo serve il selettore su **QUO**. Sull'HUD si legge **SUOLO 300 MOR**, sulla pagina **RELYEF MOR** e **SUOLO IMP**, e la marca sul nastro segue il terreno.

| | Morbida | Dura |
|---|---|---|
| Profilo davanti | 18 s di volo | 12 s di volo |
| Discesa massima | 5° | 10° |
| Carico | da 0,5 a 2 g | da 0,2 a 3,5 g |

Il minimo in automatico è **200 m**, a direttore **100 m** (dossier 09 §3.3, con confidenza bassa). Col vento forte salgono: +100 m da 15 m/s, +200 m da 23 m/s. Tutti i valori della tabella e gli aumenti sono **stime** di gioco, come la portata del radar: il dossier non ha i dati del Relyef.

- **La cloche lo scollega**, cabrata compresa: l'aereo torna vostro e resta il direttore, col Relyef acceso finché non lo spegnete col suo tasto. Fanno lo stesso `H`, `Q` spento e CIR spento. Il dossier 09 §3.3 vuole il contrario, con confidenza bassa: è una scelta di sicurezza.
- **Cabrata automatica.** Sotto metà del minimo il SAU livella le ali, cabra a 3,5 g e toglie il cerchio o la rotta. Passata di 100 m l'altezza impostata, resta in quota col Relyef spento. Provata da 90 m: 5 s, 3,7 g, a 300 m.
- **Direttore.** A SAU spento il tasto SUO accende solo il radar. Sull'HUD compare una **V** dove deve stare il vettore velocità, e **SUOLO 150 DIRETTORE MOR**: la cloche è vostra. Inserendo un modo del SAU diventa automatico, e l'altezza torna ad almeno 200 m.
- **La manetta.** In automatico SUO tiene la velocità di quando l'avete inserito, e la pagina la mostra in **VEL IMP**. Toccando la manetta si sceglie la nuova. È una **proposta di gioco**: il dossier non elenca una manetta automatica nel SAU-6. Fuori da SUO il SAU non tocca la manetta.

Misurati: 972 voli di 1000 s (100 s in rotta), sui tre punti più ripidi provati, in rotta, cerchio e ippodromo, da 200, 300 e 600 m, a 650 e 850 km/h, morbida con vento 0, 7,7, 15 e 23 m/s, dura con 0 e 15. Mai a terra da sé: tutti gli schianti vengono dalle schegge di un Hawk che toglie l'idraulica. Velocità entro il 2,5% in calma, fino al 7% col vento a 23 m/s.

| | Morbida, calma | Dura, calma | Morbida, vento 15 | Morbida, vento 23 |
|---|---|---|---|---|
| Minimo impostabile | 200 m | 200 m | 300 m | 400 m |
| Altezza minima | 197 m | 195 m | 293 m | 376 m |
| Media, da 200 m (o dal minimo) | 254 m | 240 m | 357 m | 478 m |
| Punta sopra le creste | 526 m | 474 m | 747 m | 1038 m |
| Carico fra | 0,35 e 2,2 g | 0 e 2,75 g | −0,05 e 2,45 g | −0,23 e 2,77 g |

**Inserirlo con una cresta davanti.** A 200 m, con una cresta già vicina: nessuno schianto su 3996 prove, ma 10 volte sotto i 100 m, la peggiore a 60 m. Scatta la cabrata di sicurezza, e il Relyef si spegne.

**Torri e ciminiere.** Le centrali hanno le loro torri nel mondo, e ci si sbatte contro: la ciminiera di Staudinger è alta 250 m, e a 120 m sul suolo la si prende. Il Relyef le vede: seguendo il suolo ci passa sopra, misurato a 474 m sul suolo in regolazione dura con 200 impostati, 466 m in morbida. Senza SUO il SAU non le guarda. Le piste sono disegnate a tratti, sul terreno spianato dalla 0.66 (§3.13).

**Gli alberi ci sono già.** Le quote del terreno vengono dal Copernicus GLO-90, che è un modello di **superficie**: comprende le chiome e gli edifici (dossier 08 §1.1). Il SAU, il radioaltimetro e lo schianto vedono tutti la cima del bosco, mediata su celle da 90 m. Un albero o un traliccio singolo non c'è.

**La turbolenza.** Viene dal vento a 6 m della missione (`[meteo] vento_m_s`, 4 m/s in «Porta aperta», cioè appena percettibile; provate a cambiarlo nel file: 7,7 leggera, 15 moderata, 23 forte). Il modello è quello di Dryden della MIL-F-8785C (dossier 09 §1.6), con raffiche lineari e deterministiche. Sopra i 600 m la tabella della norma non è nel dossier: l'intensità resta quella dei 300 m, stima. Il vento medio sposta l'aereo dal nodo 39, tranne in «Porta aperta», dove l'aria è ferma; la bomba non sente né il vento né la raffica.

**Il Relyef emette, e lo sentono.** Davanti a voi, sempre (dossier 02 §3.2): bassi e rumorosi, o più alti e passivi. Il lobo stretto è di 15° attorno all'asse; ai lati si sente solo da vicino. Nella slice ascoltano la **Wasserkuppe**, **Hammelburg** e un **RC-135** fisso a ovest del teatro: la NATO aveva stazioni simili, ma il dossier 06 non ne ha i dati, quindi posizioni e numeri sono **stime**. Voi non lo saprete: lo scopre solo il debriefing.

- Sentito per 5–8 s, il radar è **identificato**. Dopo 20 s la batteria è **in allerta** per 3 minuti: valuta in 5 s invece di 15 e lancia 3 s dopo l'aggancio invece di 6.
- Due ascoltatori insieme danno **il punto**: la batteria punta l'HPI anche senza che PAR e CWAR vi abbiano scoperti. Agganciarvi resta affare del radar, col terreno e la firma di sempre.
- Misurati andando a ovest verso entrambi, per 336 s: da 1000 m, 3 missili dal secondo 153, contro nessuno senza chi ascolta; da 300 e 600 m la batteria cerca coll'HPI ma non aggancia. Sulla rotta di «Porta aperta» il lobo non punta nessuno che abbia la linea di vista, e il Relyef non si sente: conta da dove arrivate.

Il Relyef identificato è una prova per la NATO, come ogni emissione (capitolo 12, §12.1.5): nelle missioni di pace, con le altre prove, può togliere punti al voto.

**La gamba bassa dell'ippodromo.** Da bassi il rilievo copre il punto: quanto lo tiene la torretta dipende da dove arrivate. Sul punto, per giro, a 890 km/h: da 200 m 21 s di mediana, fra 7 e 42; da 300 m 30 s, fra 10 e 42; da 600 m 44 s, fra 23 e 47. A 705 km/h 22, 37 e 63 s. Se da una direzione si vede poco, rifate l'ippodromo arrivando da un'altra.

**Che cosa non fa, in nessun modo:**
- **Non guarda il terreno, senza SUO.** Tiene la quota, non l'altezza. Se davanti c'è una montagna più alta, ci finite dentro: la pagina dice quanto suolo avete sotto, e l'HUD fa lampeggiare TERRA sotto i 150 m in discesa.
- **Non tocca la manetta.** In virata stretta l'aereo perde velocità: lasciata lì, il cerchio si stringe e il margine cala.
- **Non evita niente.** La rotta dell'ordine, seguita da sola in quota costante, vi porta sopra la batteria.

Un punto troppo stretto per la virata, cioè dentro il cerchio che l'aereo può descrivere, non si prende virando: il SAU prosegue dritto finché il punto non ne è uscito, poi torna indietro. Il punto conta come passato solo quando ci si arriva davvero, cioè entro il raggio della missione (2 km): non è un sorvolo esatto. Punti troppo ravvicinati costano giri larghi: a 850 km/h il raggio di virata è quasi 7 km.

**Il limite della zona viene prima del punto.** In ROTTA il SAU calcola se riesce ancora a girarsi verso il centro del teatro senza passare il limite (capitolo 12, §12.4.1). Quando non ha più margine scrive «SAU: LIMITE DELLA ZONA, RIENTRO», vira dalla parte che tiene dentro e riprende appena ha spazio. Se gli capita di nuovo per lo stesso punto, a quella velocità il punto non si prende: scrive «TROPPO VICINO AL LIMITE: SAU IN QUOTA» e lascia a voi. A manetta piena, oltre 1100 km/h, il raggio di virata è di 11 km e succede spesso. Solo ROT è protetto: in QUOTA e a mano il limite resta affar vostro.

## 3.5 L'HUD

*Nodo 12 del motore, versione 0.12.0 (4/11/2026). Tavola 3, concept 02 §4.1. La forma dei simboli del vero ILS-31 non è stata trovata (dossier 10 §4.3): quella che vedete è una proposta, con le sigle in italiano.*

L'HUD sta nella sua zona del cockpit frontale (F1) e della vista alta (F2), al centro del vetro. È **collimato**: la
scala di beccheggio, l'asse, il vettore velocità, il punto di rotta e l'obiettivo sono proiettati sul mondo e lo coprono esattamente.

**Dove finisce il campo** (*correzione 0.78.1*). L'HUD esiste solo dentro il suo **vetro combinatore**, che dalla 0.78.1 è
disegnato (capitolo 2, §2.3): la lastra col bordo alto, i due montanti e la traversa è il campo, punto per punto. Dall'asse
dell'aereo il campo arriva a 13,2° per parte di lato e a 12,4° sopra e sotto. Un collimatore non può mostrare niente fuori dalla
sua lastra, e così è qui:

- i simboli che si muovono col mondo (la scala di beccheggio coi suoi numeri, il vettore velocità, il triangolo del punto, i
  segni dei bersagli) al bordo vengono **tagliati**: un numero della scala può comparire a metà;
- le scritte fisse, i nastri e i riquadri stanno tutti dentro, e il telaio non ne copre nessuno;
- il **cursore** si muove entro ±12° di lato e da +6° a **−11,5°**: in basso si ferma un grado prima del bordo, perché il suo
  quadrato resti tutto dentro la lastra (capitolo 7, §7.8). Negli angoli bassi il quadrato viene tenuto dentro anche di lato;
- quel che sta più in basso del vetro, un radar in ПРГ o un bersaglio sotto il muso, è disegnato **sul bordo basso** (i rombi del
  ПРГ, a −11,5°) o indicato dalla **freccia** con i gradi dall'asse (più sotto).

Con l'HUD spento o guasto la lastra resta vuota: si vola con gli strumenti della fila principale.

Il modo è scritto in alto a sinistra, e lo decide il sistema d'arma. Fino alla 0.75 erano due: **NAV**, e **ATT** quando la torretta è fuori e sana. Dalla 0.76 lo decide l'arma della stazione scelta: NAV, **ATT-ZEM**, **ATT-VOZ**, **ВПУ** e la griglia **СЕТКА** (capitolo 9, §9.10). Dalla 0.77, con la Kh-58 sulla stazione, c'è il modo **ПРГ** (capitolo 9, §9.13.4). Dalla 0.78 **ATT-VOZ** ha i sensori d'aria: ci si entra anche con un modo di combattimento vicino, tasto `` ` `` (capitolo 9, §9.14).

Dalla 0.79 in **ВПУ**, e con la stazione CAN e il ВПУ inserito anche in ATT-ZEM e ATT-VOZ, l'HUD porta la **mira del cannone**: la croce mobile con l'arco della distanza, la дорожка o la marca contro terra, la lettera della sorgente con la distanza, i colpi in quarti e in numero, lo sportello (CH, AUT, APR), **ПАУЗА** quando il sistema di tiro sospende il fuoco, ПР e ОТВ (capitolo 9, §9.15.6). Dalla 0.80.1 le scritte del cannone stanno nelle zone di tutte le altre (qui sotto): non c'è più il riquadro al centro.

**Le zone del vetro** (*correzione 0.80.1*). Fino alla 0.80.0 ogni modo metteva le sue scritte dove trovava posto, e col cannone, il radar,
un avviso e la voce insieme il centro si riempiva. Ora il vetro ha **zone fisse, uguali in ogni modo** (NAV, ATT-ZEM, ATT-VOZ, ВПУ, СЕТКА,
ПРГ): si impara una volta dove guardare. **Al centro non si scrive**: lì stanno solo i simboli.

```
+--------------------------------------------------+
| MODO        |      prua (nastro)     |     ROTTA |
| arma ▮▮▮▮   |                        |  punto, km|
| ПР / ОТВ    |                        |   tempo   |
|-------------+   arco dell'inclinaz.  +-----------|
| manetta     |                        |   C  carb.|
| M  Mach     |                        |  VY  vario|
| G  carico   |                        |   R  radio|
|.............|        CENTRO          |...........|
| nastro      |   solo simboli: asse,  |    nastro |
| della       |   vettore velocità,    |     della |
| velocità    |   scala di beccheggio, |     quota |
|             |   orizzonte, mire      |           |
|-------------------+       +----------------------|
| TIRO  (3 righe)   |canale |  STATO   (7 righe)   |
|-------------------|  dei  |  radar che emette,   |
| AVVISI (5 righe,  |simboli|  sensori, arma, SAU  |
|  16 lettere)      |       |                      |
|                   +-------+----------------------|
|                          VOCE (la frase, a destra)|
+--------------------------------------------------+
```

| Zona | Dove | Che cosa |
|---|---|---|
| **Prua** | in alto, al centro | la prua su un nastro, a decine di gradi (24 = 240°), con una tacca ogni 5°. Sotto, il **cappelletto** verso il prossimo punto di rotta e il **rombo** verso l'obiettivo; arrivati al bordo si fermano lì. Sotto ancora, l'arco dell'inclinazione |
| **Modo** | in alto a sinistra | il modo (**NAV**, **ATT-ZEM**, **ATT-VOZ**, **VPU**, **СЕТКА**, **ПРГ**) e, sotto, l'arma della stazione con quante ne restano lì: **KAB-500L×2**, **CANN 150** coi colpi in quarti (quattro barrette). Un nome che non sta in dieci lettere (**FAB-1500 M-54×2**) è la prima riga dello stato. Sotto l'arma, in grande, il **consenso**: **ПР** che lampeggia, **ОТВ** fisso, **SGANCIO** per la bomba guidata (capitolo 9, §9.5 e §9.10) |
| **Rotta** | in alto a destra | il prossimo punto (**PR B 12,4**: sigla e km) e sotto il tempo per arrivarci; col ritardo (+) o l'anticipo (−) sul piano se la riga sta in dieci lettere, se no il tempo col ritardo (**01:32 +00:12**) è una riga dello stato. **BER** col nome è il bersaglio scelto dalla lista |
| **Valori**, a sinistra | sopra il nastro della velocità | la manetta in percentuale, con **PB** quando il postbruciatore è acceso; il numero di Mach (**M**); il fattore di carico (**G**) |
| **Valori**, a destra | sopra il nastro della quota | il carburante in kg (**C**), la velocità verticale in m/s (**VY**), l'altezza sul terreno dal radioaltimetro (**R**). In un modo del SAU che tiene la quota, sotto c'è il numero della quota impostata, e sul nastro la sua **marca** |
| **Nastri** | ai lati | a sinistra la velocità indicata in km/h, a destra la quota barometrica in metri: nastro e riquadro, una tacca ogni 50, il numero ogni 100. Dalla 0.80.1 sono un poco più corti, per far posto alle righe basse; *dalla 1.8.0*, sul vetro più fitto, sono 118 punti e mostrano più scala |
| **Centro** | fra i nastri, e giù per il canale fra le due colonne basse | il riferimento dell'asse dell'aereo (la «W»), il **vettore velocità** (il cerchietto con le ali: dove sta andando davvero l'aereo), la scala di beccheggio, tratteggiata sotto l'orizzonte (*dalla 1.8.0* più stretta, per non toccare mai le scritte ai lati), il **triangolo** del punto di rotta, il quadrato dell'obiettivo o la freccia, il cursore, le mire, le marche dei bersagli agganciati, la fascia di **ВС** e il cerchio di **ОПТ**. **Nessuna scritta** |
| **Tiro** | in basso a sinistra, tre righe | quel che serve per tirare o per atterrare: con la bomba **CADUTA 15,7 S**, gli scarti **LUN** e **LAT** e che cosa fare (**SGANCIO TRA 0:07**, **VIRA A SINISTRA**, **OLTRE**, **ARM. DISINSERITO**, **TORRETTA: CABRA**; capitolo 9, §9.5); col cannone la sorgente con la distanza (**Л 1685**, **Р 890**) e **ПАУЗА**; in ATT-VOZ le distanze dei bersagli agganciati (**D 0,90 Р**, **D 0,92 Л**); in ПРГ **LOCALIZZ. SPENTO**; con la guida d'atterraggio **PRMG 4,0 K G** e la fase |
| **Avvisi** | in basso a sinistra, sotto il tiro, due righe (più la frase pronta della radio di soccorso) | gli avvisi, uno alla volta, con una **barra chiara** sul bordo che li stacca dal resto: dalla 0.85.0 **una o due righe di sedici lettere, scritte apposta per ogni avviso** («LANCIO NEGATO: / ARM. DISINSERITO», «UN CACCIA A / SINISTRA, 300 M»); fino alla 0.84.3 la frase del registro andava a capo da sé, fino a cinque righe che salivano dall'ultima riga del vetro. La frase intera è nel registro: gli esiti delle armi per qualche secondo, ANGOLO CRITICO, SOVRACCARICO; lampeggiano il fuoco a un motore, **TERRA** sotto i 150 m in discesa e **KAB SENZA LASER**. Fino alla 0.80.0 stavano fra i due nastri, sopra la croce, l'orizzonte, la fascia di ВС e il cerchio di ОПТ |
| **Stato** | in basso a destra, sette righe | solo quello che è acceso, dall'alto: il **radar** (**РЛС ИЗЛ …** in chiaro quando emette, sempre per primo; **РЛС ГОТ**), con la torretta fuori i **dati dell'obiettivo** (qui sotto), in ВПУ il cannone (**ВПУ ОТСЕЧКА 150**, **SPORT. APR**), **VPU**, **CERC …** o **LOC …**, il modo vicino (**ВС**, **ОПТ**, **ШЛЕМ +24 +0**), l'**IRST**, il modo del **SAU**, **SUOLO 100 DIR. MOR** o **CABRATA AUTOM.**, **SOVRACCARICO**, **BAIE APERTE** o **IN MOTO** (la firma sale), **SPORTELLO APERTO**, **TV GUASTA**, **LASER 37** coi secondi che restano o **LASER RAFFR 23**, **AGG +30°** se un radar d'inseguimento ci tiene agganciati, **DIST. Л** (da dove viene la distanza del designato: Л laser, В quota, С griglia), le velocità d'atterraggio e **ESTERNO** o **INTERNO**. Se le righe sono più di sette, le altre vanno nelle righe libere del tiro |
| **Voce** | l'ultima riga, a destra | la frase che la voce di bordo sta dicendo (**RADAR: EMISSIONE**, **CANNONE: PAUSA**), in chiaro |

Dalla 0.81, in ATT-VOZ con un missile aria-aria sulla stazione scelta, fra la scala di beccheggio e il nastro della quota c'è la **scala della distanza** con la zona di lancio: Dр макс, Dр2 макс, Dр мин e il triangolo della distanza di adesso (capitolo 9, §9.17.6). È una scala, come quella del ПРГ: solo segni, nessuna scritta al centro. Le sue scritte stanno nelle zone: **ЗРП 0,3-7,8** e il limite di lancio superato nel tiro; **CERC AGG Л**, **TRAP. ESCE**, **R-27R 12 S ИЛЛ** nello stato.

**Che cosa resta com'era.** Dove una scritta e una linea che si muove col mondo si incontrano (l'orizzonte in cabrata, la scala di beccheggio
in basso, un simbolo che scende sotto il centro), la scritta sta sopra col suo fondo pulito e la linea continua ai lati, come sempre: ma
al centro e nel canale questo non succede più, perché lì non c'è niente di scritto. I numeri della scala di beccheggio non si scrivono
dove coprirebbero una scritta. Le lettere accanto a certi simboli (i gradi della freccia dell'obiettivo, **Х** o **?** accanto ai rombi
del ПРГ, **С** della griglia, i nomi del goniometro) sono parte del simbolo e si muovono con lui.

| Quando | Che cosa c'è in più |
|---|---|
| Con la torretta fuori | il **quadrato** sull'obiettivo, o la **freccia** se è fuori campo, e i **dati dell'obiettivo** nella zona di stato (qui sotto) |
| Con una bomba a bordo, in ATT o a baie aperte | l'indice di sgancio (capitolo 9, §9.5): il cerchio e la linea al centro; la caduta, gli scarti e quanto manca nel tiro; «SGANCIO» sotto l'arma |
| Con una Kh-29T o una KAB-500Kr sulla stazione (dalla 0.77) | la riga **CERC** nello stato: `CERC ...` mentre il cercatore dell'arma aggancia, `CERC AGG` agganciato, `CERC` col motivo se non vede (BAIA CHIUSA, SERVE IL PUNTO, FUORI DALLA BAIA, CARDANO, LUCE, PORTATA, NUBE, FUMO, CONTRASTO: capitolo 9, §9.13.2) |
| Con la Kh-58 sulla stazione (dalla 0.77) | il modo **ПРГ**: «ПРГ» e «Kh-58×1» in alto a sinistra, `LOC SPENTO`, `LOC A`, `LOC C` o `LOC A+C` nello stato; un rombo per ogni radar sentito dal localizzatore, con **Х** (onda continua) o **?**; il cursore; un quadrato sul radar agganciato; fra la scala di beccheggio e il nastro della quota la scala della distanza da 0 a 80 km, con la tacca lunga della massima di lancio e il triangolo della distanza stimata; `LOCALIZZ. SPENTO` nel tiro se è spento (capitolo 9, §9.13.4) |
| In ATT-VOZ (dalla 0.78) | le tracce dell'IRST come segni piccoli, il cursore, il **cerchio** con quattro tacche sul bersaglio agganciato dall'IRST e il **quadrato** su quello agganciato dal radar (o la freccia), **D** con la distanza e la sorgente (**Л** laser, **З** da terra, **Р** radar) nel tiro; la fascia di **ВС** o il cerchio di **ОПТ**; nello stato il modo vicino, l'IRST e il radar (capitolo 9, §9.14.3 e §9.16) |

**L'obiettivo designato.** Il **quadrato** sta sul punto dove la torretta è stabilizzata. Il quadratino che lampeggia al centro è il laser che segna il punto. Se la torretta non è stabilizzata su niente, per esempio appena uscita, guarda avanti e in basso, e del quadrato restano solo gli angoli. L'HUD è stretto, poco più di 26° per 24°, mentre il bersaglio sta spesso molto sotto il muso: allora al posto del quadrato c'è una **freccia** dal centro verso la linea di mira, coi gradi dall'asse dell'aereo.

**I dati dell'obiettivo**, in testa alla zona di stato (fino alla 0.80.0 un riquadro di cinque righe in basso a sinistra), si leggono dall'alto:

| Riga | Che cosa |
|---|---|
| il nome | identificato, in chiaro; **NON IDENTIFICATO** o **SOLO TERRENO** se agganciata senza conferma (capitolo 7, §7.3.1) |
| **D 4,33 T 00:52** | la distanza dall'obiettivo in km, in linea d'aria, e il tempo per sorvolarlo a questa velocità; **T --:--** se non vi state avvicinando |
| **A+12 E−35 PUNTO** | azimut ed elevazione della torretta (i limiti sono ±35° e 0…−160°: da qui si vede quanto manca a perderlo) e lo stato della linea di mira, in cinque lettere: **AREA**, **PUNTO**, inseguendo il terreno o un oggetto, col quadrato e quattro tacche chiare (capitolo 7, §7.3.2); **DERIV**(A), l'area scivola su un terreno uniforme; **MEMOR**(IA), vista persa, tiene a memoria per 8 s; **ASSER**(V), guarda dove dice la lista, non è un aggancio (capitolo 7, §7.3.1); **LIBER**(A), ferma dove l'avete messa, senza punto; **LIMIT**(E), è arrivata al limite e non lo tiene più; **MASCH**(ERATA), le baie aperte coprono la linea di mira; **NUBE**. Gli ultimi tre spengono la macchia dove serve, e vale la pena accorgersene senza guardare giù. La pagina TV li scrive per intero |

Le unità sono quelle sovietiche: km/h e metri. L'incidenza non è più sull'HUD: la mostrano i limitatori (ANGOLO
CRITICO) e, più avanti, la pagina di volo.

**Il disegno** (0.20.0). I caratteri sono quelli a fosforo della proposta del dossier 10 §4.3. Attorno a ogni tratto il mondo si scurisce verso un verde cupo, uguale su tutto l'HUD, per staccarlo dal fondo: un collimatore vero non lo farebbe, è per leggere. Il cerchio è il vettore velocità, la «W» l'asse dell'aereo, e un arco in alto dice l'inclinazione. La forma dei simboli del vero ILS-31 resta una proposta.

**Limiti di questo HUD.** Il tempo dello sgancio e quello del sorvolo valgono «a questa velocità»: se rallentate sono ottimisti. Il vero ILS-31 traccia 120 simboli, o 60 più un raster (dossier 02 §5.1): con tutto acceso qui ci sono circa 160 caratteri, più scale e marche; la fonte non dice come si contano, e il limite non è ancora applicato. La distanza viene dal punto vero sul terreno anche col laser spento, mentre un sistema dell'epoca, senza telemetro, la stimerebbe da quota e angolo. **AGG** sull'HUD è una scelta di gioco: non ho una fonte che ripeta lo SPO-15 sul vetro.

## 3.6 Motori e carburante

- **Accelerazione dei motori:** dal minimo al massimale servono circa 4 secondi al suolo, di più in quota.
- **Postbruciatore:** si accende solo con i motori al massimale e dopo circa un secondo. La spinta sale del 65%, ma il
  consumo si moltiplica: a pieno postbruciatore al suolo, due motori bruciano circa 750 kg al minuto.
- **Riserva:** la missione di prova parte con 4650 kg, metà del pieno.

### 3.6.1 Lo stato del mezzo e i danni

*Nodo 10 del motore, versione 0.10.0 (4/11/2026). Riferimenti: dossier 09 §4.2 e §8, dossier 16 §4; `data/danni/prizrak.toml`. Pesi e tempi sono stime: per i guasti in volo non ci sono
dati aperti.*

I due motori sono due: ognuno ha i suoi giri, la sua spinta, il suo stato. Una scheggia che non vi abbatte colpisce un sistema preciso, e da lì il danno va avanti nel tempo finché non fate
qualcosa. Più vicino lo scoppio, più colpi: 4 entro 15 m, 1 oltre 50 m.

*Dalla 0.74 (nodo 74; volume 2, capitolo E1)* i colpi non si contano più per gradini: vengono dalle schegge vere del MIM-23B, circa
6400 da 6 g, che escono in un anello attorno al missile, piegato in avanti dalla sua velocità. Se lo scoppio vi prende nell'anello, a
15 m arrivano in media 4 colpi ai sistemi, a 11 m 7–8; se il missile vi scoppia davanti al muso molti meno. Ogni colpo va al sistema
dietro il punto che prende, in proporzione alla sua parte dell'aereo; uno su cinquanta può prendere voi (ferito o, più di rado,
fuori combattimento: l'aereo è perso). Il resto, fuoco, perdite e giri, va come qui sotto. *Attenzione:* un motore in fiamme
esplode dopo un minuto, se non lo spegnete e non scaricate l'estintore. Con la regola «non ti abbattono» l'aereo non cade, e il
motore esploso resta spento: si torna su quello che resta.

Si guarda tutto sulla pagina **STAT** dell'MFD destro: `S`, o il tasto STAT dalla pagina TV, o PAG. A sinistra la **sagoma** dell'aereo dall'alto: tenue dov'è sano, a retino dov'è danneggiato, piena dov'è perso, e lampeggia se brucia. Il fosforo è uno solo: gli MFD sono monocromatici, come dice il dossier 02. Le zone sono i motori, l'impianto idraulico 1 sulle superfici di sinistra e il 2 su quelle di destra, i serbatoi, le baie, la torretta e il rivestimento: condotti, serbatoi e impianti sono una PROPOSTA di disegno, il modello ha solo la forma esterna. A destra una riga per sistema. Con **ELE** si passa all'elenco coi valori. L'avionica ha la sua pagina, **AVI** (qui sotto). L'**Ekran** dice la cosa più grave, le spie **PERICOLO** e **ATTENZIONE** si accendono, l'HUD fa lampeggiare il
fuoco, e il tasto STAT brilla quando c'è qualcosa.

### Corrente e apparati

*Nodo 29, versione 0.29.0.* Anche l'avionica ora si rompe, con conseguenze vere. Tutti i valori sono stime, in `data/danni/prizrak.toml`: per un aereo che non esiste non ci sono dati.

Ogni colpo di scheggia ha il 20% di probabilità di prendere anche un apparato. Il primo colpo lo lascia **a tratti**: per circa un terzo del tempo non risponde. Il secondo lo mette **fuori uso**. Un generatore si ferma al primo colpo.

La pagina è sul tasto **AVI** di STAT, e **CEL** torna alla cellula. In cima, BUS e l'errore di posizione. Le sigle sono queste:

| Sigla | Apparato | Che cosa si perde |
|---|---|---|
| GEN1, GEN2 | generatori, uno per motore | uno basta. Al minimo reggono; un motore spento non dà corrente |
| BUS | la corrente | senza generatori si va a batteria, per 20 minuti |
| INS | inerziale | a tratti **sbaglia** di 60 m al minuto col Doppler, 180 senza; fuori uso si va a stima, con 300 m al minuto; senza Doppler o bussola, «NAV PERSA» |
| CALC | calcolatore | indice di sgancio, consenso, SAU in rotta, asservimento alla lista. La bomba cade lo stesso, a occhio |
| RALT | radioaltimetro | l'ago RV sta a zero |
| RELY | Relyef | il volo sul suolo |
| SAU | autopilota | tutti i modi: i tasti non lo riaccendono |
| HUD | collimatore | il vetro resta vuoto |
| MFDS, MFDD | i due MFD | schermo nero, scritte e tasti compresi |
| SPO | SPO-15 | l'avvisatore radar: nessun avviso |
| RSBN | radio, azimut e distanza | il FIX da RSBN |
| ARK | radiogoniometro | l'ago sul faro e il FIX da ARK |
| DOPP | Doppler | aiuta l'inerziale, ed emette |

**A batteria** tacciono tutti gli apparati, anche gli MFD: restano gli strumenti di riserva, l'Ekran e le spie. Il laser si spegne. Dopo 5 secondi senza corrente l'inerziale perde l'allineamento e comincia a sbagliare, e continua anche quando la corrente torna. **Finita la batteria** l'aereo, che è a comandi elettrici, non risponde più alla cloche.

**L'errore dell'inerziale.** Carta CART, pagina NAV, `F3`, punti di rotta sull'HUD e SAU in rotta usano la posizione che l'inerziale crede vera. Con 2 km di errore, il SAU ti porta 2 km a lato del punto e il computer lo dà per passato. Puoi accorgertene guardando fuori, o dalla cifra ERR sulla pagina AVI: nella realtà il pilota non l'avrebbe, è un aiuto del gioco.

**FIX: riallineare su un punto noto.** *Nodo 30, versione 0.30.0.* Il tasto **FIX** sulla pagina NAV dice al calcolatore dove sei (dossier 02 §6.6). Con la fonte **A VISTA**, quella di partenza, vale in due modi:
- **Con la torretta:** torretta su un punto, e una voce scelta nella lista BERS. Il calcolatore conosce la geometria, quindi l'errore che resta è quello della lista, secondo la sua confidenza. Se inquadri la cosa sbagliata, sbaglia anche la posizione.
- **Col sorvolo:** senza voce scelta, FIX prende il prossimo punto della rotta. Premilo quando gli sei sopra: vale quanto il tuo occhio, e se premi 3 km prima la posizione è sbagliata di 3 km.

Una correzione oltre i 10 km viene rifiutata (stima). FIX corregge la posizione, non guarisce la piattaforma: un inerziale che deriva riprende subito a derivare. Non funziona a navigazione persa o col calcolatore muto.

**Le radio di navigazione.** *Nodi 31 e 32, versione 0.32.0.* Il tasto **RAD** sulla pagina NAV apre le radio, che non chiedono niente all'inerziale: puoi confrontarle con la carta per capire se ti sta mentendo. **CAM** sposta il cursore fra la fonte del FIX, le tre cifre dei kHz dell'ARK e il canale dell'RSBN; **+** e **−** cambiano il campo. Sotto c'è la scheda dei fari, come quella che il pilota si porterebbe dietro: i radiofari e, col cursore sul canale, gli RSBN.

**I fari** vengono dalla Military Airfield Directory, letta dall'Internet Archive, perché il sito originale oggi non c'è più. Sul nostro lato i dati sono **degli anni 1980**, con le frequenze in kHz come dice la fonte. Le basi sovietiche non pubblicavano niente: è quel che ne è rimasto, e non sappiamo di quale anno preciso.

| Faro | ARK, LOM | ARK, LMM | RSBN |
|---|---|---|---|
| Merseburg | 614 kHz, DK | 297 kHz, D | canale 23 |
| Köthen | 350 kHz, RZ | 718 kHz, R | |
| Zerbst | 708 kHz, KJ | 345 kHz, K | canale 17 |
| Altenburg | 215 kHz, PN | | canale 7 |
| Falkenberg | 462 kHz, BL | | canale 34 |
| Erfurt | 410 kHz, RF | 330 kHz, R | |
| Lipsia-Schkeuditz | 357 kHz, MA | 425 kHz, M | |
| Allstedt *(1990)* | 365 kHz, LU | 740 kHz, L | |
| Cochstedt *(senza anno)* | 950 kHz, S | 470 kHz, SL | |
| Nohra *(senza anno)* | 860 kHz, ZQ | | |
| Holzdorf, Briest | | | canali 9 e 36 |
| Radiofari di rotta | Machern 335 MRN, Reinsdorf 436 RSF, Karl-Marx-Stadt 380 KMS | | |

Dessau non è nell'elenco: niente faro. Una sigla è incerta: di Köthen la pagina della base dice RC, l'elenco degli anni 1980 RZ, e ho tenuto l'elenco. La scheda mostra i **quattro più vicini**; i LMM non ci sono, ma si sintonizzano lo stesso. Se cade la torre di controllo di una base, il suo faro tace.

- **ARK-19:** è passivo. Sente anche dietro i monti, con un errore di 1,5–2° (dossier 02 §6.1). Sintonizzato sul faro, ne mostra l'identificativo e l'ago. I LOM si sentono fino a 150 km, i LMM fino a 50: portate stimate, perché il dato vero vale per un faro da 500 W. Il FIX da ARK vuole **due pressioni**: un rilevamento, poi risintonizzi su un altro faro e premi di nuovo, entro 5 minuti. Il primo si riporta col tratto fatto intanto, e i due devono incrociarsi di almeno 30°. A 100 km l'errore è di qualche chilometro.
- **RSBN:** dà azimut e distanza, con errori piccoli (circa 0,2° di fonte, 200 m stimati), su 40 canali. Vuole la linea di vista fino a 350 km: da ovest, bassi, non si vede niente. E **trasmette**: finché è la fonte scelta, chi ascolta può sentirti.

**I fari degli altri.** *Nodo 33, versione 0.33.0.* Un ARK punta qualunque trasmettitore a onde lunghe e medie, anche una radio. L'ultimo campo di **CAM** mostra la loro scheda:

| Faro | Frequenza | Dato |
|---|---|---|
| Weiskirchen, radio | 594 kHz | 400 kW fino al 1994 (Wikipedia, voce con fonti insufficienti) |
| Hoher Meißner, radio | 594 kHz | dal 1952, in rete a frequenza unica con Weiskirchen |
| Dillberg, radio | 801 kHz | da questa frequenza dal 1978 |
| Francoforte | 297 kHz, DLF | radiofaro, **1958/59** |
| Metro, Modau | 289 kHz DHN, 310 kHz DLP | radiofari di Francoforte, **1958/59** |
| Norimberga, Würzburg | 415 kHz DIL, 377 kHz DIK | radiofari, **1958/59** |
| Giebelstadt, Ramstein | 325 kHz GB, 362 kHz RL | radiofari americani, **1958/59** |

Per la RFT del 1986 non ho trovato elenchi: i radiofari sono di 28 anni prima, quindi le sigle sono vere ma potrebbero non essere più quelle. Sullo stesso 594 kHz l'ago va al trasmettitore più vicino: è una semplificazione, perché nella realtà due trasmettitori sulla stessa frequenza confonderebbero l'ago. Le portate sono stime. Una radio non ha Morse: la scheda la segna RAD.

**In guerra tacciono o mentono.** Alla prima sortita sono tutti accesi e sinceri. Dalla seconda, sortita per sortita, ognuno ha il 40% di probabilità di tacere e il 20% di **mentire**: un ripetitore sposta l'ago di 20–40°, e dalla cabina non lo si vede. Un FIX da ARK su un faro falso sbaglia di molto: se vuoi fidarti, confronta due fari. Le probabilità sono stime: non ho trovato che cosa avrebbe fatto la RFT nel 1986.

**Il Morse.** *Nodo 33.* Con la pagina radio aperta, il faro sintonizzato si sente in cuffia: il suo identificativo in Morse, a circa 7 parole al minuto, su un tono di 1020 Hz, con 3 secondi di pausa (stime: la norma ICAO non l'ho potuta riscontrare). Una spia sulla riga dell'ARK lo segue, per chi gioca senza audio. Lo confronti con la scheda: sai se hai il faro giusto, ma un faro falso ripete lo stesso identificativo. Gli identificativi sovietici sarebbero in Morse cirillico: qui sono le lettere latine della fonte.

**Il Doppler.** *Nodo 31.* Aiuta l'inerziale, e di serie è acceso. Emette, debole e verso il basso, e chi ascolta può sentirlo (dossier 02 §3.7). Spegnerlo ha un costo: un inerziale sano deriva di 30 m al minuto, uno a tratti di 180 invece di 60. Con l'inerziale fuori uso, Doppler e bussola tengono la navigazione a stima, ma l'errore cresce di 300 m al minuto. Potenze e derive sono stime.

**Gli interruttori.** *Nodo 30.* Sulla pagina AVI, **PREC** e **SUCC** muovono il cursore e **INT** spegne o riaccende l'apparato col cursore, che si legge OFF. Gli strumenti a lancette non hanno interruttore. Questi casi contano:
- **Il radioaltimetro emette** (dossier 02 §3.7): chi ascolta può sentirlo come il Relyef, ma è molto più debole, e guarda in giù. Spegnendolo perdi l'ago RV, la cifra R dell'HUD diventa «R --», e **perdi anche il volo sul suolo**: il Relyef senza radioaltimetro non si accende. Potenza e antenna sono stime.
- **Inerziale:** spento e riacceso ha perso l'allineamento e si legge DERIVA. Non è un guasto: in officina non ci va, ma per quel volo resta così.
- **Generatori:** disinseriti tutti e due, si va a batteria.
- **MFD destro:** spento a mano resta nero, ma INT lo riaccende anche al buio.

**Le lancette.** *Nodo 30.* Non hanno bisogno dei bus, ma si rompono. Stanno sotto il tasto **LAN** della pagina AVI, e **APP** torna agli apparati. Il primo colpo le lascia a tratti, il secondo fuori uso:
- **Pitot:** a tratti velocità e Mach arrivano con 15 s di ritardo; fuori uso restano ferme. L'HUD ha le stesse prese e sbaglia con loro.
- **Presa statica:** a tratti la quota ritarda, fuori uso si ferma e il variometro va a zero. Attenzione: l'altimetro fermo può dirti che sei alto mentre scendi. Se è sano, RV e la cifra R restano la verità.
- **Giroscopio:** a tratti l'orizzonte del KPP si inclina di 0,3° al secondo, fino a 30°; fuori uso resta fermo. Confrontalo con l'HUD.
- **Accelerometro:** a tratti i G si aggiornano solo a sprazzi, fuori uso restano fermi.
- **Bussola** *(nodo 31)*: a tratti se ne va di 0,5° al secondo, fino a 30°; fuori uso resta ferma, e senza bussola non c'è neanche la navigazione a stima.
- **SAU:** pitot o presa statica fuori uso lo spengono, e non si riaccende: prende i dati dalle stesse prese.

Il volo non cambia: cambia solo quel che leggi. Tutti i tempi sono stime.

**I tasti in alto** sulla pagina STAT sono interruttori veri: funzionano anche su un MFD nero, a patto che fosse già su quella pagina. I motori hanno gli stessi comandi sulle console (`F7`, `F8`).

**Dopo il volo.** Dalla scheda degli ordini, una macchina con un apparato colpito resta in officina 12 ore (§12.1.2).

**Che cosa non c'è.** Fari della RFT del 1986 proprio; l'anno preciso di quelli della RDT; il suono delle radio, che qui tacciono; nessun apparato emette di più o di meno quando è a tratti.

| Sistema | Che cosa succede | Che cosa fate |
|---|---|---|
| **Motore colpito** | giri massimi all'80%, niente postbruciatore; il secondo colpo lo grippa, e un motore grippato non si riaccende e frena di più | meno velocità: ripensate il rientro |
| **Fuoco a un motore** | 35% per colpo. A 20 s raggiunge il suo impianto idraulico, **a 60 s il motore esplode e l'aereo è perso** | **MOT1 o MOT2 per spegnerlo, poi EST1 o EST2.** A motore spento basta quasi sempre (90%), acceso di rado (30%). Una scarica per motore. Un motore bruciato non si riaccende |
| **Motore spento** | autorotazione al 15–25%: frena invece di spingere. Il fly-by-wire tiene l'imbardata da solo | di nuovo MOT1 o MOT2 per riaccenderlo: 15 s, sopra 350 km/h e sotto 10 km, riesce 4 volte su 5 |
| **Idraulica forata** | l'impianto si svuota in 40 s. Con **uno solo** gli attuatori vanno a metà velocità. Con **nessuno i comandi restano dove sono**: non c'è più modo di pilotare | non si ripara. La pompa di un impianto è sul suo motore: grippato il motore, niente pressione |
| **Serbatoio forato** | 1,2 kg/s, che fanno circa 70 kg al minuto, e una scia che si vede | **ISOL** chiude i serbatoi che perdono: smette, ma il carburante rimasto dentro non arriva più ai motori |
| **Rivestimento** | la firma raddoppia a ogni colpo, fino a 30 volte: i radar vi vedono da più lontano, e le bolle del replay lo mostrano | niente: il rientro va pensato più basso e più lontano |
| **Torretta guasta** | niente immagine, niente laser | si bombarda senza guida, o si torna a casa |
| **Baia bloccata** | resta aperta: firma e resistenza alte; la vista in avanti della torretta è coperta | le bombe escono ancora |

Ogni colpo aggiunge anche un po' di resistenza. Tutto finisce nel registro della missione, nel debriefing e nel replay.

*Che cosa non c'è ancora.* Ugello bloccato e regolatore in avaria. Un aereo senza idraulica non si pilota più: resta il sedile (§3.14). Struttura, pompaggi e baricentro sono in §3.9, i suoni in §3.15.

## 3.7 Schianto

Se toccate il terreno troppo forte, o entrate in un bosco, in un abitato o in acqua (salvo un ammaraggio riuscito, §3.14), il volo si ferma e compare **SCHIANTO** (o **ABBATTUTO**, se vi ha preso un missile: capitolo
6): `R` riparte dal punto iniziale. Col carrello giù il terreno regge le ruote (§3.10 e §3.13); senza, si può strisciare di pancia (§3.14).

## 3.8 Flap, aerofreno e carrello

*Nodo 56, versione 0.56.0. Numeri e forma sono stime e proposte del dossier 25; ognuno ha il suo riferimento in `data/aerei/prizrak/configurazione.toml`. Ogni forza sta dove sta il pezzo: i momenti vengono da soli.*

**Flap.** Due sezioni per lato sul bordo d'uscita, fra la fusoliera e l'elevone. Quattro posizioni: SU, 10° manovra, 20° decollo, 30° atterraggio. `X` e `Y` una tacca, la leva accanto alle manette con sotto la barretta che dice dove sono davvero, oppure la pagina **CONF** dell'MFD destro. Una corsa intera dura 6 s, il doppio con un solo impianto idraulico; senza idraulica restano dove sono.

| Tacca | CL in più | CD in più | Limite |
|---|---|---|---|
| 10° | +0,047 | +0,003 | 700 km/h indicati |
| 20° | +0,093 | +0,011 | 600 km/h indicati |
| 30° | +0,14 | +0,024 | 500 km/h indicati |

Oltre il limite **l'aria li spinge su**: a 650 km/h, anche con la leva a 30°, ne hai 15, e a 800 nessuno. Se uno è bloccato e non cede, oltre 1,25 volte il limite si danneggia, oltre 1,5 si strappa. Uno giù e l'altro no fa rollare: il comando di volo compensa finché può.

**Aerofreno.** Un pannello di 2,6 m² sul dorso, dietro la cabina. `W` tenuto lo apre, e alla pressione del tasto 2 sulle manette col mouse resta aperto finché non riclicchi. Si apre in 3 s fino a 50°, si chiude in 2. La lampada AER. è accanto alle manette.

- **Frena davvero:** a 900 km/h e al minimo sono circa 0,59 g, da 900 a 500 km/h circa 34 s. Senza pannello 0,20 g.
- **Si chiude da solo:** sopra i 1000 km/h l'aria lo spinge giù (a 1250 restano circa 26°); oltre 15° d'incidenza, e si riapre sotto i 12° se tieni il comando; senza idraulica o senza corrente.
- **Costa:** un po' di muso su, un tremolio leggero a 10 Hz, e soprattutto **la firma**, a tre gradini secondo quanto è aperto: fino a +10 dB di fronte e +15 da sopra, niente da sotto (capitolo 6). Socchiuso costa un terzo.

**Carrello.** `C` o la leva sul pannello ARMAMENTO. Tre gambe indipendenti, ognuna con la sua spia verde (giù e bloccata) e la sua rossa (in moto o guasta). Ci mette circa 8 s: si apre il portello, scende la gamba, si blocca, il portello si richiude. Con un impianto solo ci mette di più; senza idraulica non si muove.

| Quando | Che cosa succede |
|---|---|
| Rientrarlo oltre 500 km/h | Sale sempre più piano |
| Rientrarlo oltre 575 km/h | Si ferma, finché non rallenti |
| Portelli aperti oltre 550 km/h | Soffrono; a 650 il portello se ne va |
| Estrarlo oltre 650 km/h | La gamba s'incastra finché non rallenti |
| Una gamba fuori oltre 800 km/h | Si strappa |

Estrarlo sopra i 650 km/h ha un prezzo in più: come nella prova del T-38, l'impianto idraulico 1 comincia a perdere, e fra 40 s è vuoto. Il limite è sulla velocità indicata **corretta col Mach** (i carichi crescono anche col Mach: prova NASA sul T-38), quindi in quota arriva prima. Fuori, il carrello aggiunge ΔCD 0,022, tira il muso giù, e la firma sale di **17 dB** di fronte e da sotto: è la cosa più visibile che puoi fare.

**Una gamba sola.** Se una scheggia rompe il gancio di una principale, la gamba viene giù da sola e resta fuori. In aria è poco, come dice il conto del dossier: Cn 0,0014, un sedicesimo di un motore in avaria a 350 km/h. A timone libero sarebbero 0,8° di derapata; col comando di volo qui ne restano circa 0,2. **Il pericolo vero è a terra** (§3.10).

**Maniglia d'emergenza.** CARR. EM., accanto alle manette, si può assegnare a un tasto dalle opzioni. Una bombola: tra 280 e 450 km/h ogni gamba si sblocca al 70%, fuori da lì al 30%. Puoi riprovare fino a tre volte, e ogni tentativo, e un g alterno mentre tiri, aggiungono il 20%. Prima l'anteriore, in tutto una dozzina di secondi. Non rientra più.

**La pagina CONF.** Dall'MFD destro, pagina STAT, tasto CONF: per ogni lato i gradi veri dei flap con la barra, l'aerofreno, le tre gambe (SU, GIÙ BLOC., IN MOTO, INCASTRATA, PENDENTE, STRAPPATA). Tasti: FL+ e FL− i flap, CAR il carrello, AER l'aerofreno che resta aperto, STAT torna indietro.

**Da fuori** (`F5`). Si vedono tutti: le gambe con la canna, lo stelo lucido, il puntone e le forbici, due ruote davanti e una grande per parte, il faro di rullaggio; i portelli che si aprono e il vano scuro dietro; le due sezioni dei flap, più scure, che si distinguono anche chiuse; il pannello dell'aerofreno con le costole, il martinetto e il vano sotto. Chi si rompe sparisce. Le forme sono stime, sul modello di Su-27 e MiG-29.

**Guasti.** Il 3% delle schegge che arrivano ai sistemi va su queste parti: un flap o l'aerofreno bloccati o strappati, una gamba col gancio rotto, incastrata o strappata (stima). **Un pezzo che cade è una prova:** per chi ci sta sotto, un frammento dell'aereo (capitolo 12, §12.1.5). Il pezzo si vede cadere e restare a terra (0.58.1).

**Che cosa non c'è ancora.** Il tremolio dell'aerofreno è campionato a 60 Hz. La firma dell'aerofreno sale a gradini, non in continuo. Ruote, freni e paracadute ci sono: §3.10 e §3.13.

## 3.9 La struttura e il danno

*Nodo 58, versione 0.58.0. Dossier 27: norme americane per analogia, perché quelle sovietiche non si sono trovate. Numeri e soglie del T-6S sono stime, in `data/aerei/prizrak/struttura.toml`.*

**L'aereo si può rompere da solo.** Otto zone: ali interne, ali esterne, derive, fusoliera e coda. Ognuna ha un carico adesso, e un pezzo vero con la sua resistenza: due aerei uguali non cedono allo stesso punto, ma lo stesso aereo sì, sempre (il seme). Nessun guasto senza una causa, e il sintomo arriva sempre prima.

| Stadio | Da che cosa | Che cosa senti |
|---|---|---|
| **Sana** | | oltre il 90% del carico limite: uno scricchiolio. Oltre il limite: un colpo secco, e SOVRACCARICO sull'HUD |
| **Deformata** | oltre 1,2 volte il limite, più insisti più in fretta | un tremore a 3 Hz; l'aereo tira un poco, e frena un poco |
| **Cricca** | sotto carico da deformata, o una scheggia | uno scossone a ogni tirata. La cricca cresce col carico: a 1 g quasi niente, a 5,5 g in un paio di minuti cede |
| **Una via persa** | la cricca è cresciuta, o un colpo duro | regge il 60%. Il flutter comincia prima |
| **Ceduta** | oltre l'ultimate di quel pezzo, intorno a 1,6 volte il limite; o la cricca è arrivata in fondo | il pezzo se ne va, anche da fuori |

**Il carico.** Sulle ali: i g, la massa e il rollio (tirare rollando è il caso peggiore). **Da pesanti reggi meno:** il comando di volo concede 7 g fino a 21,65 t, poi massa × g costante: 5,8 g a 26,1 t. Da negativi le ali reggono meno. Sulle derive: pressione e derapata, più il rimbalzo oltre i 24° d'incidenza.

**Il flutter.** Sopra una certa pressione una superficie comincia a vibrare da sola, e cresce: un ronzio a 12 Hz, poi se ne va in un paio di secondi. Da sani comincia a 116 kPa, oltre il limite, meno 20% in transonico. Ma segue la rigidezza che resta: **una deriva con una via persa ci entra a pressioni normali**. Rallenta e passa.

**Il fuoco.** Un motore in fiamme scalda l'ala interna e la deriva dalla sua parte: fino a 200 °C niente, a 300 °C reggono il 30%. Il fuoco non è solo il motore.

**Quel che si perde.** Mezza ala esterna: portanza, comando di rollio, 420 kg, un rollio verso quella parte (mani ferme a 720 km/h, 50° in 10 s; il comando di volo lavora, ma con meno superficie). Una deriva: quasi metà della stabilità di prua. Un'ala interna: quasi certamente non torni. La coda porta via le derive e quasi tutta la stabilità di prua. La fusoliera è la fine. Un'ala che cede apre il suo serbatoio. Massa, baricentro e inerzie cambiano. **Ogni pezzo perso è una prova** per chi ci sta sotto.

**La fatica.** Ogni tirata consuma la vita della macchina, contata solo sui punti di svolta. Una sortita dura vale circa lo 0,4%: in una campagna non rompe niente da sola, ma resta su quella macchina, e si vede. Ogni macchina nasce con la sua età, dal 5 al 30%. Una zona su duecento è fuori disegno, come i longheroni di alcuni F-15: una cricca nascosta che si fa sentire sotto carico.

**Dove si legge.** MFD destro, pagina STAT, CONF, tasto **STRU**: per ogni zona la barra del carico, lo stadio e la fatica. Nel debriefing, eventi e figurine: la catena si ricostruisce.

**I preset** (opzioni, scheda VOLO, STRUTTURA). **REALISTICA**, di serie. **INDULGENTE:** margini più larghi, cricche lente, niente difetti nascosti. **INDISTRUTTIBILE:** non si rompe. Sotto, la regolazione fine: resistenza, cricche, margine al flutter, fatica. Tutto sul nastro, e il debriefing lo dice. I nastri fino alla 0.57 si rivedono indistruttibili, com'erano stati volati.

**Motori a stadi** (*0.58.1*). Un colpo a un motore non è sempre uguale, dipende da dove passa. Su 100: 10 lo distruggono; 20 lasciano una perdita d'olio; 25 prendono il compressore; gli altri passano di striscio. In più, 35 su 100 lo incendiano, come prima.

- **L'olio.** Si vuota in qualche minuto. Sotto un quarto, bassa pressione: 30 s senza danni, poi i cuscinetti scaldano, l'aereo vibra e fuma, e il motore grippa. **Il tempo lo decidi tu:** a manetta piena circa 3 minuti e mezzo, al minimo molto di più. Portalo a casa al minimo. A g negativi manca l'olio anche a un motore sano: 10 s e basta.
- **Il compressore.** Pompaggi: la spinta crolla per un secondo e mezzo, una fiammata, e più sei a giri e incidenza alti più ne hai. Dal terzo in poi può spegnersi. Il motore tiene l'80% dei giri.
- **Un pezzo davanti alla presa.** Un pezzo su quattro di quelli che si staccano finisce in una presa: il compressore è andato.

**Serbatoi a stadi.** I fori sono diversi, da piccoli a grandi. Quelli piccoli a volte si richiudono da soli in 15 s: gomma autosigillante. **L'ariete idraulico:** un serbatoio pieno colpito può squarciarsi, e il carburante finisce nelle prese. **Il fuoco:** 15 su 100, il doppio con un serbatoio quasi vuoto, dove ci sono i vapori. Brucia finché non esplode, un minuto e mezzo col pieno, metà nei vapori, o finché non finisce il carburante. Scalda la struttura. Il carburante che se ne va da una parte **sposta il baricentro**, e chi chiude un serbatoio porta a casa peso che non può bruciare.

**La gamba colpita.** Non si strappa subito: ha gioco nell'attacco e il vento la finisce. A 540 km/h regge meno di un minuto; rallenta.

**Dopo il volo.** L'ispezione trova, e le squadre riparano: 24 ore per una deformazione, 72 per una cricca, una settimana per una via persa, un mese per un pezzo ceduto. La macchina resta ferma per tutto quel tempo. Un'ala interna o la fusoliera non si riparano. **Chi è stato riparato regge il 95%**, per sempre. **Una cricca su cinque sfugge all'ispezione**: resta lì, e ti aspetta alla sortita dopo. La fatica resta sulla macchina.

**Quel che cade.** I pezzi cadono davvero, in un rottame che gira, frenati dall'aria: da 3000 m in meno di un minuto. **La prova è dove atterrano:** un pezzo della tua ala caduto all'ovest è un problema molto più grande di uno caduto all'est. Il pompaggio sputa, l'olio fuma, il serbatoio brucia; si vede da fuori, come il motore in fiamme.

**I suoni.** Il motore in cabina e il fischio da fuori seguono i giri, il vento segue la velocità, il postbruciatore, il respiro nella maschera; i clic di leve, tasti e manopole (*dalla 1.8.0* anche quando li premete col mouse; uno strumento, che si legge soltanto, tace), carrello, flap, aerofreno; gli scoppi, le schegge sul metallo; lo scricchiolio e il colpo secco. Nelle opzioni, scheda GENERALE, VOLUME EFFETTI. Vengono dagli originali di Freesound, **tutti CC0**, più pochi sintetici nostri; elenco in `data/suoni/CREDITI.md`. I volumi sono ancora da tarare a orecchio (§3.15). Lo scricchiolio è il colpo di un interruttore rallentato, in attesa di un suono vero.

**Che cosa non c'è ancora.** Nessuno va davvero a raccogliere il rottame nel mondo vivo: chi arriva dopo la caduta lo racconta il debriefing (§3.14). Per il pilota nessuna voce di allarme. L'SPO-15 suona in cuffia (capitolo 6, §6.5). Aerei e sirene (§3.15), l'eiezione e la musica (capitolo 2, §2.15) si sentono.

## 3.10 A terra e il decollo

*Nodo 59, versione 0.59.0. Molle, freni e rotolamento: dossier 25 §P3 e dossier 09 §6.2, in `data/aerei/prizrak/configurazione.toml`. Il suolo si sente gamba per gamba, nel posto dove sta la ruota.*

**Dove si parte.** Le cinque missioni di pace partono **dalla Sosna**: fermo sulla soglia, prua 60, motori al minimo, carrello giù, freno di stazionamento tirato, 7000 kg di carburante. «Porta aperta» resta in aria: è lo scenario di guerra. Chi preferisce il vecchio modo, in OPZIONI, GENERALE, **PARTENZA: IN VOLO**. Dalla base gli orari del piano si spostano del tempo per arrivare al primo punto: 90 s di decollo (stima) più la strada a 850 km/h. L'ora del giorno non si sposta.

**Le gambe e quel che si vede** (*versione 0.70.0*). La ruota tocca 2,33 m sotto il baricentro con la gamba tutta fuori; fermo, la molla si schiaccia di 0,25 m, e l'aereo è alto 4,6 m come nel dossier 01. Fino alla 0.69 la gamba era di 2,0 m: l'aereo stava 33 cm più basso del modello, e da fuori le ruote affondavano nella pista. Ora la ruota disegnata sta dove tocca: lo stelo rientra quanto la molla è schiacciata, e si vede accorciarsi all'atterraggio. Pancia e coda del modello stanno dove la fisica le fa strisciare. I nastri di prima si rivedono con la gamba di allora.

**La torre non parla.** La Sosna non esiste, e lo Stöberhai ascolta. Dopo un secondo l'Ekran dice LAMPADA ROSSA; a 20 secondi LAMPADA VERDE. Partire prima non ferma nessuno, ma resta scritto.

**Il foglio.** Sul blocco (`V`) c'è il terzo foglio, DECOLLO. In breve:

1. **Flap a 20:** `X` due volte.
2. **Freno via** col tasto `End`, **manetta a fondo**. Sul freno la manetta a secco regge; col postbruciatore no, scivola.
3. **La pedaliera** tiene la riga bianca: ruotino ±31° fino a 50 km/h, ±8° fino a 250, poi niente e fa il timone. **`Backspace`** frena: oltre un quarto di pedaliera il freno scarica l'altra ruota, e giri stretto.
4. **A 290 km/h tira.** Sulle ruote la cloche chiede un rateo di beccheggio, fino a 5°/s a cloche tutta tirata, e lasciata tiene l'assetto. Il ruotino non si stacca prima che l'equilibratore vinca il peso, sopra i 300 km/h con l'aereo pieno.
5. **12°.** A 13° la coda tocca: resta scritto e fa male alla coda.
6. **In salita, carrello su.** Con peso sulle ruote la leva non va. Sale entro i 500 km/h (§3.8): arriva presto.

**Quanto corre.** Con flap 20, misurato: 26,1 t col postbruciatore **780 m**, a secco **1260 m**; 21,65 t **600 m** e **920 m**. Il dossier stimava il 10–18% in meno perché faceva i conti senza il ruotino. La pista è di 2600 m. Da 200 km/h a zero coi freni, circa 575 m.

**Cosa rompe.** Più di 4,5 m/s in discesa al contatto: le gambe che toccano cedono. Fuori dal cemento rotola peggio e frena meno, e la gamba può cedere (§3.13). Senza una gamba tocca lo scafo: §3.14. Dalla 0.66 tutte le 43 piste sono spianate e hanno le righe (§3.13).

**Non sono verificati a mano:** il decollo con cloche e pedaliera vere, e la tenuta della riga col vento al traverso.

## 3.11 Il casco e la visiera

*Nodo 59, versione 0.59.0. Dossier 28. Il dato vero del filtro sovietico non si è trovato: è una stima.*

**La visiera** (`F`). Filtro marrone, uno solo, leva a mano. Tutto si scurisce e vira al marrone: il mondo fuori, ma anche HUD e strumenti, perché li guardi attraverso. Il vero filtro toglie più dell'80%; sullo schermo toglie circa metà, come fa l'occhio che si adatta. Di notte non conviene: ti restano meno di tre decimi e il buio non ha niente da restituire. Sale e scende in 0,4 secondi e non è sul nastro: il replay si vede a visiera su.

**Il Sole.** Quando guardi entro 35° dal Sole tutto si vela, HUD compreso: dipende da dove guardi, da quanto è alto e dalle nubi. Con la visiera giù ne resta un quarto. Vale in ogni vista di cabina, non in quella esterna.

**L'anello del casco** (dalla 0.78). Nel modo ШЛЕМ un anello luminoso segna dove mira il sistema di designazione sul casco: parte dal centro della vista e lo sposta il brandeggio (capitolo 9, §9.14.5). Non c'è lo sguardo libero.

**Il casco.** Il bordo è il retino scuro agli angoli alti del vetro; lo spegni in OPZIONI, GRAFICA, BORDO DEL CASCO. Nella maschera senti il tuo respiro, che sale e accelera con i g.

**I graffi.** Il vetro ha i suoi segni. Di solito non li vedi; col Sole vicino allo sguardo si accendono, sempre gli stessi.

**La visiera si appanna.** Giù, col freddo fuori e la manopola TEMPERATURA (`F9`) su FREDDO o poco sopra, il respiro la bagna dal basso, in un paio di minuti. Più aria calda la tiene pulita; alzata si asciuga in dieci secondi. Nessun dato vero: stima.

## 3.12 Il corpo del pilota

*Versione 0.59.1. Dossier 28. Dati medici occidentali; le soglie, la fatica e la legge di ritardo sono stime. In OPZIONI, VOLO, CORPO DEL PILOTA: VERO, SOLO LA VISTA (mai svenuto) o SPENTO.*

**I g.** Il sangue non scende subito: la riserva dura qualche secondo, quindi i g brevi non costano. Tenuti, prima se ne vanno i colori (da 5,6 g), poi il campo si stringe verso il centro, poi non vedi più (da 6,5 g), ma senti ancora. Da 7,6 g **perdi conoscenza**: schermo nero, per 10–15 secondi nessuno ai comandi, la cloche torna al centro e il comando di volo riporta a 1 g. Lo sforzo costa: sopra i 5 g le soglie scendono piano, fino a 1,5 g, e tornano in un minuto sotto i 3 g.

| Tenendo | Che succede |
|---|---|
| 5 g | niente, per sempre |
| 6 g | colori grigi dopo una ventina di secondi, e peggiora |
| 7 g, il limite del comando di volo | grigio in pochi secondi, buio verso i 15, svenuto verso i 38 |
| 9 g, solo alzando il limite in OPZIONI | svenuto in 8–9 secondi. Mai prima di 5, anche a 15 g |

**Il carico negativo.** Sotto −1,5 g tutto vira al rosso.

**La testa.** Il casco pesa il suo peso per i g: 14–21 kg a 7 g. Passare da una vista all'altra è quasi immediato a 1 g, ma a 5 g ci metti un paio di secondi e a 7 g tre o quattro, e il fuori ci arriva dopo.

**L'ossigeno** (`F9`, pannello OSSIGENO E CONDIZIONAMENTO). La leva **APERTO / CHIUSO** apre la bombola; la spia FLUSSO batte al ritmo del respiro; il quadrante dice quanto ne resta, per oltre tre ore a riposo. La leva **PRESSUR.** tiene la cabina fino a 2000 m come fuori, poi al 40%: a 12.000 m sei a 6000. Senza pressurizzazione, a motori spenti o con la fusoliera aperta la cabina sale alla quota vera: in un minuto, o in cinque secondi se è rotta. **Di serie è tutto aperto e non devi fare niente.** Senza ossigeno il tempo utile è quello della tabella FAA:

| Quota in cabina | Tempo utile |
|---|---|
| sotto 3000 m | nessun limite, ed è da qui che si recupera |
| 5500 m | 25 minuti |
| 7600 m | 4 minuti |
| 9100 m | un minuto e mezzo |
| 12.200 m | 17 secondi |

Dopo un quarto del tempo calano colori, luce e campo, e le mani ritardano, fino a un secondo e mezzo. Finito il tempo svieni, e torni solo scendendo o riaprendo. Ridare ossigeno riporta indietro in un quarto di minuto.

**Il buio.** Di notte l'occhio è abituato. Un lampo o uno scoppio grande e vicino te lo toglie subito, e torna in qualche minuto (il vero è di mezz'ora: scelta di gioco). I bengala entro 5 km e l'ultravioletto o la lampada rossa troppo alti lo tengono giù. Tutto cala di luce fino a metà, sopra quel che fa la visiera. Di giorno non conta.

Quel che vedi cambia solo il disegno; svenire e le mani lente sono simulazione, e stanno nel nastro. I nastri di prima della 0.59.1 si rivedono com'erano.

## 3.13 L'atterraggio

*Nodo 60, versione 0.60.0. Dossier 25 §E, §P3, §P6. Forma e numeri dal MiG-21 e dal MiG-29; per il T-6S sono calcoli. Sull'HUD la guida è come quella vera del Su-27 e del MiG-29, per quel che si è trovato.*

**Le missioni ora finiscono a terra.** Partito dalla Sosna, la missione finisce quando sei **fermo su una pista**, non all'ultimo punto di rotta. Finito il piano l'Ekran dice PIANO FINITO e la guida si accende da sola sulla Sosna. Chi non vuole atterrare: OPZIONI, GENERALE, FINE DELLA MISSIONE: ALL'ULTIMO PUNTO. `E` chiude quando vuoi, ma è un'interruzione.

**La guida** (`;`). Un tasto: la Sosna, poi le tre piste più vicine, poi spenta. Sull'HUD, nel tiro in basso a sinistra: PRMG o VISTA e la distanza, e la fase su due righe (**VIR 1 600 M**, **600 KM/H CARR SU**); nello stato, in basso a destra, le tre velocità per la tua massa (**V** finale, soglia, contatto). Il rombo dice dove andare. La distanza è dell'inerziale: il PRMG è solo ricezione, non emette.

**La korobochka.** Non cercare la pista: vai sul rombo.

| Fase | Che fare |
|---|---|
| VIR 1 | oltre la pista, 5 km dopo: 600 m, 600 km/h, carrello su |
| VIR 2 | a sinistra, 7 km di lato: come sopra |
| VIR 3 | sottovento fino a 12 km prima della soglia: sotto i 500 km/h, **carrello** |
| VIR 4 | sull'asse: flap 20, 450 km/h |
| FINALE | flap 30, velocità di finale |

Se arrivi già sull'asse, la guida salta le prime virate. Se sorvoli la pista in aria si riparte dalla VIR 1: è la riattaccata.

**Il finale.** Il PRMG si aggancia fra 8,3 e 35 km, entro 1,5 km di lato, sotto i 1130 m, con la prua entro 60° dalla pista. Accanto alla distanza compaiono **K** e **G** (c'è il segnale di rotta e di sentiero), e al centro le due barre: **vai verso la barra**, con il quadratino al centro. Oltre ±2,5° e ±0,7° la barra lampeggia. Il sentiero è di 2°40′: 201 m a 4 km, 64 m a 1 km. Il segnale suona e scrive ESTERNO a 4000 m e INTERNO a 1050 m: dalla 0.80.1 è una riga chiara dello stato, in basso a destra, sempre allo stesso posto (prima stava sotto le barre, e con un avviso scendeva). Solo la Sosna e le basi del Patto hanno il PRMG; altrove si fa a vista.

**Il contatto.** Scendi a circa 4,3 m/s con 20 t. Il comando di volo ora vuole carico, non superfici: l'aerofreno aperto (`W`) tiene alto il motore e ti rende più pronto. A 10 m tira piano e togli manetta. Fino a 1,5 m/s è buono, fino a 3 duro, oltre i 4,5 cedono le gambe; sopra le 22 t si toglie 0,3 m/s ogni 1000 kg. L'effetto suolo ti tiene su: se resti alto, finisci lungo.

**Dopo.** Sotto i 320 km/h il **paracadute** (`Home` o la maniglia PARAC.): 1 s di ritardo, 1,5 s per aprirsi, una volta. Più veloce si strappa. `Home` lo sgancia, e resta lì: qualcuno lo raccoglierà. Poi muso giù e **freni** (`Backspace`). Misurato a 20 t con flap 30, dal contatto: **1070 m senza paracadute, 670 m con**. Il dossier ne calcolava 1159 e 684.

**I freni scaldano.** Oltre i 450 °C rendono meno, a 800 metà. Il cerchio si scalda dopo: a 190 °C il tappo cede e la gomma va a terra anche minuti dopo. Senza paracadute a 20 t ci si arriva. Oltre i 420 km/h al suolo per più di 5 s la gomma scoppia. Una gomma a terra frena di colpo da un lato.

**Altrove.** Con la guida su un'altra pista chiedi via radio, se la radio è accesa: si sente. Una base dei nostri risponde AUTORIZZATO. Fermarsi lì è una missione a metà, e molti ti hanno visto. Fermarsi dall'altra parte è la fine: aereo e pilota sono nelle loro mani. Una **pista improvvisata** funziona: su un'autostrada o una statale le ruote reggono; sul prato duro la gamba cede di rado, sul campo molle presto, a partire dal ruotino. Bosco e case non sono un fondo; per l'acqua c'è l'ammaraggio (§3.14).

**Le piste, di notte** (*nodo 66, versione 0.66.0*). Bordi bianchi ogni 60 m, soglia verde davanti a te e rossa in fondo, 900 m di luci d'avvicinamento con due barre, a 300 e a 600 m dalla soglia. In guerra le spegne l'allarme. **La Sosna non esiste:** resta al buio finché non inserisci la guida (`;`) entro 40 km, e allora si accende, anche in guerra; è accesa anche quando devi partire.

**Tutte le 43 piste sono spianate** (*0.66.0*): un nastro d'asfalto piano di traverso, con al massimo l'1% di pendenza lungo l'asse. La Sosna è piana del tutto. I nastri di prima della 0.66 si rivedono sul terreno di allora.

**Non è verificato a mano:** nessun atterraggio con cloche vera; le prove usano un pilota scritto.

## 3.14 La pancia, lo scarico e l'eiezione

*Nodo 61, versione 0.61.0. Dossier 24: fatti dai casi veri, finestra e percentuali in buona parte stime.*

**A pancia.** Senza carrello il suolo non ti butta giù subito: tocca lo scafo in sette punti, e l'attimo del contatto decide.

| | Buono | Duro | Grave | Catastrofico |
|---|---|---|---|---|
| Discesa | ≤ 2 m/s | 2–4 | 4–8 | oltre 8 |
| Velocità sullo stallo | 1,05–1,20 | fino a 1,35, o sotto | fino a 1,6 | oltre 1,6 |
| Beccheggio | +3…+8° | 0…+3° o +8…+12° | −3…0° o oltre 12° | sotto −3° |
| Rollio | ≤ 2° | 2–5° | 5–15° | oltre 15° |
| Derapata | ≤ 3° | 3–10° | 10–25° | oltre 25° |

Vince la peggiore; due gravi fanno catastrofico, ed è uno schianto. Dopo si striscia: sul cemento μ 0,22, sul prato 0,35, altrove 0,55. Misurato sulla Sosna, 18 t a 280 km/h: **1240 m, 690 col paracadute** (il dossier: 1020 e 560; la resistenza del nostro aereo è più bassa di quella che supponeva). Più carburante e motori accesi vogliono dire più fuoco. Chi tocca grave può ferirsi.

**Lo scarico** (`'`). 600 kg al minuto; si ferma da solo a 800 kg, non si apre col postbruciatore. Serve per stare sotto le 22 t e per il fuoco. Lascia una scia.

**L'eiezione** (`Right Ctrl`, **due volte in 2 secondi**). Il sedile K-36DM è zero-zero: anche fermo a terra esce, sale una trentina di metri e arriva con la vela. In picchiata e bassa no: la vela non fa in tempo. Il volo passa alla vista esterna sul pilota; l'aereo va avanti da solo, finché cade. Da fermo a terra conta anche quello. Come sei uscito decide come stai: velocità, margine di quota, rollio, con le percentuali del dossier; il 2% è un guasto del sedile.

**Quel che resta.** Vela e sedile restano dove sei sceso, e il rottame dove cade. Dalla nostra parte qualcuno farà domande. Dall'altra c'è **un uomo con una tuta senza segni**: non si nega più niente. La missione finisce con il pilota a terra.

**Non c'è ancora:** chi va davvero a raccogliere il rottame nel mondo vivo (`docs/06`, §7): l'elicottero che cerca è solo da vedere, e non è nei radar. Ammaraggio e ricerca sono qui sotto. Non provato a mano.

**L'ammaraggio** (*nodo 66, versione 0.66.0*). Si può posare l'aereo sull'acqua, ma è l'ultima scelta: col sedile si esce meglio. Carrello su, muso alto, poco sotto i 300 km/h. Serve un lago o un fiume largo: le rive sono uno schianto.

| Al contatto | Che cosa succede |
|---|---|
| Muso sopra 5°, discesa sotto 3 m/s, ali piane | 3–5 g, salta, si ferma in 100–200 m |
| Muso sotto 5° o discesa oltre 3 m/s | 8–12 g, struttura rovinata, pilota spesso ferito |
| Muso sotto 2°, discesa oltre 5 m/s, rollio oltre 10°, o ruote fuori | L'aereo si spezza |

I motori si spengono subito. L'aereo galleggia da 15 a 60 s: puoi usare il sedile, o aspettare che affondi. In ogni caso è perso, e la missione è fallita. Il relitto in acqua è una prova come le altre: chi lo trova impiega più tempo. Anche sceso col sedile in acqua rischi di più: 10% di ferite e 5% di morte per il freddo in più.

**Dopo la caduta** (*nodo 66, 0.66.0*). Il debriefing racconta chi è arrivato e quando: il primo testimone, i militari, chi ha trovato te. I tempi dipendono da dove sei: da 5 minuti in una città di giorno a un'ora in un bosco di notte, e il pilota si trova da un'ora a un giorno. Oltre il confine, con la radio accesa, ti trovano in un terzo del tempo, e non solo i tuoi. Da noi un Mi-8 ti recupera in 1–6 ore. Oltre il confine, illeso, puoi tentare di tornare a piedi di notte, a 2 km l'ora, 1 se ferito: se ci arrivi prima che ti trovino, hai una possibilità su due. Per due giorni, sul posto, girano gli elicotteri di chi cerca: UH-1 da loro, Mi-8 da noi, e le notizie del comando ne parlano. Tutti questi tempi sono stime, dal dossier 24 §P6.

## 3.15 Quel che si sente

*Nodo 62, versione 0.62.0. Elenco e licenze in `data/suoni/CREDITI.md`. I suoni sono preparati e misurati; nessuno li ha ancora ascoltati in volo, quindi i volumi relativi sono da tarare a orecchio.*

**In cabina** ti arrivano il rombo basso del motore, il vento che sale con la velocità, il respiro in maschera (svelto e pesante con i g, lo stesso con poca aria), i clic dei comandi, gli attuatori di flap e carrello, le ruote e la pioggia sul vetro, il segnale dei marker. **Da fuori** (vista esterna) c'è il fischio dei motori, e il muro del suono.

**Il mondo ha un posto.** Uno scoppio si sente da dove viene, a destra o a sinistra di dove guardi; più è lontano più è basso e **arriva dopo**: 340 m al secondo. Vedi il lampo, poi conti. Da dentro senti soprattutto i bassi. Così il tuono. Aerei ed elicotteri vicini, colonne in marcia e, in guerra, le sirene sopra le città si sentono soprattutto da fuori, e da dentro poco.

I volumi stanno in OPZIONI, GENERALE: VOLUME GENERALE e VOLUME EFFETTI.
