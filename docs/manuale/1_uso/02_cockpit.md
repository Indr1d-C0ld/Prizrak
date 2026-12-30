# Capitolo 2 — Il cockpit

*Stato: nel gioco le sette viste, gli strumenti mossi dal modello di volo, HUD, SPO-15 e firma (nodo 5 del motore,
3/11/2026, §2.8), l'ingrandimento delle zone (§2.2) e le pagine degli MFD coi tasti (nodo 7, stesso giorno, §2.3.1);
la notte dal nodo 34 (§2.7), i comandi delle console col mouse dal nodo 44 (§2.9); le scritte dei pannelli rimesse in ordine alla
0.83.1 (§2.9.1); la leva SONDA e il pulsante FARO SONDA del rifornimento in volo dalla 0.90.0 (§2.5, §2.7, §2.9; capitolo 16); la spia «СЦЕПКА» e il
totalizzatore del travaso dalla 0.90.1 (§2.4), e la voce CONTATTO COL CESTELLO fra le regole (§2.10); gli MFD sul tablet Android dalla revisione del 12/12/2026, facoltativi e in collaudo (§2.3.2, `docs/12_mfd_tablet_android.md`). Riletto contro la 0.104.0; **dalla 1.8.0 lo schermo è 960 × 540, 16:9, e la fila principale ha sei colonne** (§2.3); **dalla 1.11.0 lo riempiono tutte le viste di volo** (§2.1, §2.9.1). Le figure sono istantanee del gioco.*

Il Prizrak è un **monoposto**: fate da soli il lavoro che sul Su-24 si dividono pilota e navigatore. Il cockpit è
pensato per questo: le cose che servono in attacco stanno sempre davanti agli occhi o sotto le dita, il resto sta
sulle console e si guarda quando c'è tempo.

## 2.1 Le viste

| Tasto | Vista | Quando usarla |
|---|---|---|
| F1 | **Cockpit frontale**: fuori, HUD, e le sei colonne di strumenti | sempre, è la vista di lavoro |
| F2 | **Vista alta**: il pannello si abbassa, resta una striscia di tre display | bassa quota tra le valli, quando serve vedere fuori |
| F3 | **Carta di tutto il teatro**, con zoom e spostamento col mouse (§6.7) | pianificare, controllare la rotta, ritrovarsi |
| F6 | **Sensore a pieno schermo** | cercare e inseguire un bersaglio con la torretta |
| F7 | **Pannello completo**: lo sguardo in basso | motori, carburante, armamento, carrello, strumenti di riserva |
| F8 | **Console sinistra** | manette, avviamento, pompe, contromisure, luci, radio |
| F9 | **Console destra** | navigazione, radar, guerra elettronica, IFF, sensori, elettrico, ossigeno |
| `[`, `]` | **Viste fisse a sinistra e a destra**, sopra la strumentazione: lo stesso tasto riporta a F1 (§2.9) | guardare fuori di lato: il terreno sotto l'ala in virata, una minaccia al traverso |
| F5 | *Vista esterna* (non è una vista del cockpit): di nuovo `F5` cambia inquadratura | guardare l'aereo, le baie, la bomba in volo |
| F11 | *Banco di prova della torretta* (non è una vista del cockpit) | provare i comandi e leggere la diagnostica dei dispositivi |

![Il cockpit frontale di giorno](../../immagini/tela_960/cabina_frontale_giorno.png)

*Il cockpit frontale (F1) della 1.8.0, di giorno. Da sinistra: motori, volo, i due MFD, minacce e firma, armi e SAU.*

![La vista alta](../../immagini/tela_960/cabina_alta_sera.png)

*La vista alta (F2), di sera: la striscia ha tre display, VOLO, ARMI e MOTORI, e l'SPO-15.*

Altre figure: di notte al §2.7; tutte le viste in scala, con le loro zone, in `tavole/telaio/t2_viste.png`. Le tavole della guida di stile
(`tavole/03_cockpit_giorno.png`, `tavole/04_cockpit_notte.png`, `tavole/cockpit/`) sono i disegni di partenza, a 640 × 480.

**Tutte le viste sono larghe** (*versione 1.11.0*). La tela è 960 × 540 e si vedono **76°** di traverso invece di 64°. Dalla 1.8.0 la riempivano il frontale, la
vista alta, le due di lato e l'esterna; carta, sensore, pannello completo, console e MFD a pieno schermo stavano in una cornice in mezzo. La 1.11.0 li ha ricomposti:
nessun comando nuovo e nessuno tolto, gli stessi tasti. I fogli a terra erano ancora 640 × 480, sul loro tavolo; *dalla 1.12.0* quelli prima del volo sono larghi come la tela.

**Sempre visibili** in ogni vista interna: l'avvisatore SPO-15, la striscia Ekran dei guasti, velocità, quota,
carburante e arma scelta. Sapete sempre dove andate, chi vi vede e cosa avete armato.

## 2.2 Ingrandire una zona

Ogni zona del cockpit si può ingrandire e usare da ingrandita: un MFD, l'SPO-15, il carburante, una console.

- **Rotella avanti** sulla zona: passa a 2×, in una finestra sopra il cockpit; è l'unico modo per ingrandire. I pixel si
  raddoppiano senza filtri e attorno si vedono ancora il mondo e gli altri pannelli.
- Di nuovo: **pieno schermo**, dove è previsto. Solo gli MFD ci arrivano. *Dalla 1.11.0* la pagina è cinque volte, 640 × 450, coi suoi tasti sopra e sotto; a destra
  c'è l'**altro MFD** a 2×, vivo: i suoi tasti si premono, e cambiano la sua pagina. Sotto restano gli strumenti di volo e i motori, e una riga con l'Ekran, l'arma
  e l'SPO-15. Non è una vista: `F3` (la carta di controllo) e `F6` (il sensore) sono altre schermate, che si raggiungono solo coi loro tasti.
- **Esc** o la **rotella indietro** tornano indietro di un livello. Con niente di ingrandito, in volo Esc apre la
  pausa (§2.11), la rotella non fa niente. Un tasto di vista (`F1`…) chiude tutto.

Da ingrandita la zona risponde ai clic come nella sua vista: i tasti dell'MFD si premono dalla finestra e il mouse a
sfera afferra l'immagine dov'è adesso. Un clic dentro la finestra è suo, anche se sotto c'è un'altra zona; un clic con
la rotella fuori dalla finestra apre al suo posto la zona che ha sotto.

Una zona che raddoppiata non entra nello schermo, come la palpebra o la radio, si ingrandisce per la parte attorno al
clic.

![Un MFD a pieno schermo](../../immagini/tela_960/pieno_schermo.png)

*L'MFD destro a pieno schermo, pagina TV; accanto il sinistro sulla carta.*

Non si ingrandiscono il mondo, l'HUD, la cloche e le strisce. Attenzione: a pieno schermo il mondo esterno sparisce,
e a 50 metri dal suolo pochi secondi bastano.

## 2.3 La fila principale (vista F1)

Dalla 1.8.0 le colonne sono **sei**, larghe uguali. Le quattro di mezzo sono quelle di prima, punto per punto; ai lati ci sono **MOTORI** e **ARMI E SAU**, che
fino alla 1.7.0 si guardavano abbassando gli occhi (`F7`). Il §2.3.0 le racconta.

La **palpebra** è la striscia in alto: l'Ekran coi guasti, il **quadrante del punto** (il prossimo punto di rotta e lo scarto sul piano, capitolo 12, §12.4),
le spie PERICOLO e ATTENZIONE, carburante e cartucce. Il quadrante è una scelta di gioco, non la copia di uno strumento documentato.

**Il vetro dell'HUD** (*correzione 0.78.1*). Sopra la palpebra, al centro, sta l'unità di proiezione dell'HUD, e su di essa il
**vetro combinatore**: una lastra inclinata verso di voi, su cui il collimatore fa comparire la simbologia sopra il mondo. Fino
alla 0.78.0 il vetro non si vedeva: la simbologia finiva a un bordo che non c'era. Ora è disegnato, sul modello degli HUD
sovietici dell'epoca (ILS-31). Di esso vedete:

- il **bordo alto** della lastra, libero, con gli angoli appena smussati;
- i due **montanti** ai lati, un filo per tutta l'altezza, doppi nei due terzi bassi dove reggono la lastra;
- la **traversa** sotto, e i due **bracci** che scendono all'unità di proiezione;
- una **tinta** appena percettibile: dentro la lastra il fuori è un filo più scuro che attorno.

La lastra **coincide col campo dell'HUD**: 26,4° per 24,9°, gli stessi gradi di sempre; dalla 1.8.0 sono 288 punti per 271, erano 240 per 226, e
tutto quel che sta sul vetro è più fine. Nessun simbolo si è spostato; il telaio sta tutto fuori dal campo, due punti per parte, e non copre scritte né scale. Bracci e traversa stanno
davanti al muso, che è già scuro. Niente riflessi sulla lastra: le scritte si leggono come prima, col loro bordo scuro (capitolo 3,
§3.5). Con l'HUD **spento o guasto** il vetro resta lì, vuoto. Si vede anche dalla **vista alta** (`F2`), dove i bracci sono più
lunghi perché il pannello è abbassato, e guardando in basso (`F7`), dove nella striscia di mondo passano i due montanti. Dalle
viste di fianco (`[`, `]`) e dalle console (`F8`, `F9`) non si vede: la lastra sta entro 14° dall'asse, e quelle viste guardano
a 90° e a 75°, con 38° e 27° di campo per parte. Nella vista esterna (`F5`) non c'è: il modello dell'aereo non ha l'HUD.
Forma e misure del vetro vero non le ho trovate in una fonte pubblica: telaio, smussi e tinta sono PROPOSTA DI GIOCO, e il campo
del gioco non è stato allargato né ristretto per farli tornare.

**I comandi sull'unità dell'HUD** (*correzione 0.80.1*). La faccia dell'unità di proiezione, sotto il vetro e sopra la palpebra, porta i
comandi dell'HUD. Si usano **col mouse**, come gli altri comandi dei pannelli (§2.9), dal cockpit frontale (`F1`) e dalla vista alta
(`F2`); guardando in basso (`F7`) l'unità è sotto il bordo e non si vede. Da sinistra:

| Scritta | Che cos'è | Che cosa fa |
|---|---|---|
| **ЯРК** (яркость) | manopola a quattro posizioni | la **luminosità** della simbologia: clic a destra più chiaro, a sinistra più scuro. Parte al massimo. Di notte abbassatela |
| **СЕТ** (сетка) | levetta | la **griglia** al posto della mira calcolata (capitolo 9, §9.10): è lo stesso comando del tasto della griglia, e la levetta lo segue anche quando si usa il tasto |
| **Д/Н** (день/ночь) | levetta | il **filtro**: giù giorno, su notte. Di notte la simbologia è un gradino più scura e senza il bordo scuro attorno ai tratti, che al buio non serve |
| **ФКП** (фотоконтрольный прибор) | obiettivo e spia | il **fotoregistratore** dell'HUD: la spia rossa è accesa finché il registratore prende immagini (leva REG. su, `F9`, e nastro non finito). Il clic lo legge, non lo cambia; *dalla 1.1.0* dice anche i fotogrammi rimasti del ФКП e se l'automatico è acceso (lo scatto è `K`, capitolo 8, §8.2.1) |

Luminosità e filtro cambiano **solo quel che si vede**: non entrano nel volo né nel nastro, come la visiera e la luce di cabina. La
griglia sì, come sempre: sul nastro è il clic. Non c'è un tasto nuovo. Che cosa portasse davvero il frontale dell'ILS-31 non l'ho
trovato in una fonte pubblica (una ricerca in rete, il 10/11/2026): i quattro comandi, le sigle e la loro disposizione sono
**PROPOSTA DI GIOCO**. Coi nastri registrati prima della 0.80.1 un clic in quel punto non fa niente, come allora.

Da sinistra a destra, sotto la palpebra:

1. **Motori** (*dalla 1.8.0*): giri, temperatura dei gas, fuoco, postbruciatore, i cinque serbatoi, idraulica e olio (§2.3.0).
2. **Strumenti di volo.** In alto l'orizzonte **KPP** con la convenzione sovietica: il beccheggio si legge su un nastro
   bianco sopra e nero sotto che sale e scende, ma **in virata ruota la sagoma dell'aereo, non l'orizzonte**; la scala
   del rollio è in basso. Se venite da simulatori occidentali, i primi voli sembreranno al contrario: in virata a
   destra la sagoma si inclina a destra e l'orizzonte resta piatto. Sotto, velocità in km/h, quota barometrica in
   metri, quota radar.
3. **MFD sinistro, verde**: la carta con rotta, minacce note e bersaglio; navigazione; piano di volo; RCS; radar.
4. **MFD destro, ambra**: le pagine della torretta (capitolo 7) e del sensore infrarosso.
5. **Minacce e firma**, su un pannello turchese più vecchio: l'**SPO-15** e l'**indicatore di firma**, che mostra
   quanto siete visibili, settore per settore, verso i radar che conoscete. Sotto, le spie del radar (emissione),
   del laser e dell'autopilota.
6. **Armi e SAU** (*dalla 1.8.0*): la sagoma con le stazioni, INSER. ARM., le baie, quattro tasti dell'autopilota, il canale della radio, l'ora e tre spie
   (§2.3.0).

### 2.3.0 Le due colonne nuove (*versione 1.8.0*)

![Le due colonne nuove](../../immagini/tela_960/cabina_colonne.png)

*MOTORI e ARMI E SAU, ingrandite tre volte.*

**Niente è inventato.** Le due colonne non aggiungono apparati: mostrano grandezze che il gioco calcola già e comandi che c'erano già in `F7`, in `F8` o
sulla pagina SAU. Un clic qui e un clic là sono lo stesso comando, col suo scatto, e sul nastro restano uguali. Ogni pezzo ha il suo cartellino; uno strumento col clic
dice il valore esatto. Con la rotella si ingrandiscono come le altre zone (§2.2).

**MOTORI.**

| Pezzo | Che cosa dice o che cosa fa |
|---|---|
| **GIRI %**, **T GAS ×100** | giri e temperatura dei gas, due lancette ciascuno, numerate 1 e 2: gli stessi strumenti di `F7` |
| **FUOCO** 1 e 2 | la spia è anche il pulsante: una scarica dell'estintore di quel motore |
| **PC** 1 e 2 | accese col postbruciatore di quel motore |
| **T0**, **T1**, **T2**, **T3**, **ALI** | quanto è pieno ogni serbatoio (fino alla 1.10.0 le barre erano sbagliate: usavano altre capacità). Il bozzetto ne aveva due, uno per motore: il Prizrak ne ha cinque, e il carburante per motore non esiste |
| **TOT** | il carburante in tutto, in kg |
| **IDRAUL.** | la pressione dei due impianti |
| **OLIO** | quanto olio resta ai due motori, da vuoto a pieno: il gioco conosce il livello, non la pressione. Nel rosso, sotto un quarto, i cuscinetti scaldano |
| **POMPE**, **BARIC.**, **GEN**, **BATT.** | verdi quando va tutto bene: le quattro pompe accese, il baricentro nei limiti, i due generatori e la batteria inseriti. Gli interruttori restano in `F8` e `F9` |

**ARMI E SAU.**

| Pezzo | Che cosa dice o che cosa fa |
|---|---|
| la sagoma | l'aereo dall'alto con quel che resta su ogni stazione, L1, B1, L2, B2; la stazione scelta è in chiaro. Un clic a destra passa alla stazione dopo, a sinistra a quella prima, come **STAZ.** di `F7` |
| **INSER. ARM.** | inserisce e disinserisce l'armamento |
| **BAIE** | AUT, APR, CHI: apre o chiude, come `B` |
| **ORIZZ.**, **QUOTA**, **ROTTA**, **SUOLO** | i modi dell'autopilota: il ritorno all'orizzonte della cloche, la quota di adesso, i punti del piano, l'inseguimento del terreno (che **emette**, §2.6). Verde quello inserito. Di nuovo, si stacca; SUOLO gira fra regolazione morbida, dura e spento (capitolo 3, §3.4) |
| **CANALE** | il canale della radio, come la manopola di `F8`: a destra avanti, a sinistra indietro |
| **ORA** | l'ora di bordo; un clic è quello sull'orologio di riserva, il cronometro |
| **CARR.**, **FLAP**, **FRENO** | tre spie: il carrello (una luce per gamba, verdi giù e bloccate), i flap fuori, l'aerofreno aperto. Si leggono e basta |

Tutti gli MFD hanno la stessa grammatica: cinque tasti sopra e cinque sotto, l'etichetta scritta sullo schermo accanto
al tasto, il tasto PAG sempre in basso a destra.

### 2.3.1 I tasti e le pagine degli MFD

*Nodo 7 del motore (3/11/2026).* Un tasto si preme in due modi:
- **col mouse**, un clic sinistro sul tasto o sulla sua etichetta;
- **con la tastiera**, sull'**MFD attivo**, quello con la cornice accesa: `1`…`5` sono i tasti in alto da sinistra a
  destra, `6`…`0` quelli in basso. `M` passa all'altro MFD; un clic su un MFD lo rende attivo.

L'etichetta dice lo stato: **brillante** il tasto acceso o la pagina scelta, **normale** quello che si può premere,
**tenue** quello che non fa ancora niente. I pulsanti sono lisci: la legenda sullo schermo, accanto a ciascuno, dice che cosa fa in quella pagina. Col puntatore fermo su un tasto per mezzo secondo compare un cartellino: che cosa fa e come si
preme da tastiera. I tasti che agiscono sui sistemi fanno esattamente ciò che fa il loro tasto
della tastiera: laser, baie, campo, asservimento.

**MFD destro, ambra** (le pagine sono nel capitolo 7, §7.5). PAG le percorre in ciclo. Sul pannello completo (`F7`) giri, temperature, pressioni e serbatoi sono quelli veri di ogni sistema, con le spie FUOCO 1 e FUOCO 2.

| Pagina | In alto | In basso |
|---|---|---|
| **TV** | TV o BL (canale, capitolo 7) · campo · SERV (riporta la mira avanti) · LAS · ARMI (va alla pagina ARMA) | REG (va alla pagina REG) · BER (la lista dei bersagli) · INS (aggancia o sgancia la torretta) · STAT (va alla pagina dello stato, anche con `S`: capitolo 3, §3.6.1) · PAG |
| **ARMA** | ARMA (la stazione dopo) · BAIA (baie aperte o chiuse) · М1–МTUT (la serie), oppure **AGG** con una Kh-29T o una KAB-500Kr sulla stazione (AGG. ARMA, dalla 0.77: capitolo 7, §7.9) · МГН o ЗАМ (la spoletta) · TV (torna alla pagina TV) | ВЗР o НЕВ · il modo del cannone · ВПУ · ЗЕМ o ВОЗ (capitolo 9, §9.10 e §9.12) · PAG |
| **LASER** | C- · C+ (il codice del laser, da K1 a K5: vivi dalla 0.77, capitolo 7, §7.9) · AUTO · TEL · DES (laser acceso o spento) · IR (raffreddamento del termico) | PAG |
| **REG** | REG (nastro acceso o fermo) · SEGN (un segno a mano) · RIAV | PAG |
| **BERS** | FIL (il tipo) · SU · GIU · VAI (asserve la torretta) · TV | ANN · PAG |
| **STAT** | MOT1 · MOT2 (spegne o riaccende) · EST1 · EST2 (estintori) · ISOL (isola i serbatoi) | TV · ELE o SAG · AVI o CEL (corrente e apparati, capitolo 3) · PAG |

Dalla 0.79, con la stazione **CAN** la pagina ARMA mostra il cannone completo: colpi rimasti e dotazione, nastro e colpo in camera, modo e stato (ПАУЗА, ATTESA, FERMO, INCEPP., ESPLOSO), sportello coi suoi guasti, ВПУ, la mira con la sorgente e la distanza (ВОЗД. o ЗЕМЛЯ), ПР o ОТВ, l'indice della canna e l'acqua (capitolo 9, §9.15).

Dalla 0.81, con un missile aria-aria sulla stazione (**L** per R-73 e R-60M, **B1** o **B2** per l'R-27R) la pagina ARMA mostra il lanciatore (il trapezio col suo stato, o l'AKU-470 con le baie), il cercatore e chi lo ha designato o perché non vede, la distanza con la zona di lancio (ЗРП) e Dр2 макс, il limite di lancio superato, ПР o ОТВ (capitolo 9, §9.17.7). Nessun tasto nuovo sulla pagina.

**MFD sinistro, verde.** I tasti in alto scelgono la pagina; quelli in basso cambiano con la pagina: CART ha MIN, ORA, + e −; PIAN ha +, −, SEL, TOG e DIR; SAU ha ROT, CIR, QUO, Q+ e Q-.

| Pagina | Che cosa mostra |
|---|---|
| **CART** | La carta col nord in alto: rotta, scia, percorso del SAU a tratti in cerchio e in ippodromo, radar con la portata a Pd 0,5, missili e, a torretta fuori, il **cono della linea di mira** con una croce sul punto guardato: dove state guardando davvero. In basso `+` e `−` cambiano il lato della carta (10, 20, 40, 80 km), MIN toglie e rimette i cerchi dei radar. **SPO** sposta la carta: i tasti diventano **OVE**, **EST**, **NOR**, **SUD**, un quarto di carta per tocco, e **FIN** finisce; **CEN** la riporta sull'aereo. Col **destro tenuto** la si trascina |
| **NAV** | Prua e velocità al suolo; il prossimo punto col suo rilevamento e la distanza; quanto manca, l'arrivo stimato alla velocità di adesso, l'ora prevista e lo scarto (brillante oltre i 30 s) |
| **PIAN** | La carta di tutto il tragitto, che si cambia (capitolo 12, §12.4), col percorso del SAU a tratti in cerchio e in ippodromo. Senza un punto scelto, il tasto che toglie il punto è **SPO** e **CEN**, come su CART; anche il destro tenuto la sposta, a ogni scala, dentro il teatro. Di nuovo PIAN: l'elenco, per ogni punto l'ora prevista e quella in cui l'avete passato; `>` segna il prossimo |
| **SAU** | L'autopilota: il modo, la quota, la rotta o il cerchio (capitolo 3, §3.4.1) |
| **ВОЗД.** | Dalla 0.78, **premendo ancora RCS dalla pagina MET** (RCS, MET, ВОЗД., e di nuovo RCS; il tasto diventa ВОЗ): la lista aria, cioè le tracce dell'IRST e quelle ricevute da terra, col filtro, lo stato dell'IRST e le interrogazioni IFF. In basso FIL, SET, SEL, AGG e FIN; con FIN i primi quattro spostano la finestra dell'IRST (AZ−, AZ+, EL+, EL−). Capitolo 9, §9.14.2 Dalla 0.80 il tasto **MEN** gira fra la lista, la finestra di ricerca e il **radar**, che mostra il suo quadro distanza–azimut coi tasti MOD, SEC, BAR, PAS (capitolo 9, §9.16.2) |
| **RCS** | La firma per settore in banda X con le configurazioni di adesso (baie, torretta), e per i quattro radar accesi più vicini la distanza e la σ che gli mostrate adesso |

### 2.3.2 Portare i due MFD sul tablet Android

*Revisione del 12/12/2026 (I14), **in collaudo**: provata sul tablet con NAV e il ritorno dal PC; restano da misurare la latenza in volo, la tenuta in un volo lungo e la ripresa dopo una caduta del Wi-Fi. È facoltativa: senza `./tablet.sh` il gioco non apre nessun collegamento. Il tablet non aggiunge comandi né bit sul nastro, e non tocca l'impronta (volume 2, §A1.3.10).*

Avviate il gioco dal terminale con `./tablet.sh` nella cartella del progetto. Sul tablet aprite **Prizrak MFD** sulla stessa rete Wi-Fi. Se il PC non compare, scegliete **Rete** e scrivete il suo indirizzo. Confrontate i sedici caratteri dell'impronta sul tablet e sul terminale. Solo se coincidono, spuntate la casella e inserite il PIN di sei cifre, compreso l'eventuale zero iniziale. Il PIN cambia a ogni avvio del gioco. Dopo l'installazione potete disattivare il debug wireless.

Entrate in cabina. Toccate **NAV** sul sinistro e poi **CART** dal PC. Cambia la stessa pagina su entrambi. Vale il pulsante oppure la sua legenda. Il comando parte al rilascio, una volta sola. Per annullare portate il dito fuori dall'area del tasto. Il vetro centrale non riceve tocchi. Con **Coppia** scegliete i due strumenti o uno ingrandito. La vista del pilota resta invariata.

In pausa, fuori volo, in vista esterna e nel replay gli schermi si oscurano. Con il blocco appunti aperto restano in sola lettura. Per tenerli sempre in lettura avviate con `./tablet.sh --sola-lettura`. Per l'installazione consultate la [guida Android](../../../android/PrizrakTablet/README.md).

## 2.4 Il pannello completo (F7)

![Il pannello completo](../../immagini/tela_960/basso_giorno.png)

*`F7`, di giorno (1.11.0). Sopra la fila di `F1`, sotto i pannelli che comandano, in fondo la cloche con le sue due targhe.*

In alto c'è la **stessa fila di sei colonne di `F1`**, coi due MFD vivi. Sotto, i pannelli. La regola è: **in alto si legge, in basso si comanda**. Giri, temperatura dei gas,
idraulica e olio si leggono nella colonna MOTORI (§2.3.0) e non sono ripetuti.

- **Armi**: l'interruttore *armamento inserito* sotto coperchio rosso (dalla 0.76 a carrello compresso non si sgancia né si spara),
  il selettore **STAZIONE** (B1, B2, laterali, cannone: dalla 0.76 sceglie l'arma, capitolo 9, §9.10), il modo delle
  baie (AUT, APR, CHI), lo **SPORTELLO** del cannone (tre spie in riga, CHIUSO, AUT, APERTO, accesa quella di adesso). Due display dicono l'arma scelta e quante ne
  restano per stazione. ВПУ, il modo del cannone e ВОЗД.–ЗЕМЛЯ stanno sulla pagina ARMA.
- **Carrello**: la leva, una spia verde e una rossa per gamba (capitolo 3, §3.8), il paracadute freno, il **getto d'emergenza** a strisce gialle e
  nere, sotto coperchio: due clic in 2 secondi lasciano cadere non armate le armi delle baie (capitolo 9, §9.2.1).
- **Antincendio**: **FUOCO 1** e **FUOCO 2**, che sono spia e pulsante dell'estintore.
- **Carburante**: *dalla 1.11.0* il disegno dell'aereo visto da sopra, coi cinque serbatoi (9300 kg in tutto) con il loro livello (il posto di ognuno nel disegno è una STIMA); il punto verde
  sotto T0–T3 è la pompa accesa. Accanto la **sequenza**. Con la leva **SEQUENZA** su AUT il sequenziatore prende
  da tutti i serbatoi aperti in proporzione e il baricentro resta dov'è. Su **MAN** è escluso: si vuota un serbatoio alla
  volta, T0, T1, T2, T3 e le ali, e il baricentro arretra, fino a 37 cm dopo 3,1 t (l'ordine è PROPOSTA DI GIOCO). La
  spia **BARIC.** si spegne oltre 15 cm (STIMA): si rimedia chiudendo le pompe dei serbatoi davanti (§2.9) o tornando su
  AUT, che da lì in poi non peggiora ma non raddrizza. Anche un serbatoio forato o chiuso sposta il baricentro, e la spia
  lo dice. Il selettore SEQUENZA sulle pompe, in `F8`, è lo stesso comando. *La sequenza non si guasta da sola.*
  *Dalla 0.90.1*, sotto la spia BARIC., la **spia gialla «СЦЕПКА»** («aggancio»): accesa finché il cestello della cisterna è sulla
  sonda. Accanto al totale, in piccolo, **«TRAVASO +n KG»**: i chili passati dalla sonda in questa sortita; compare solo quando
  qualcosa è passato (PROPOSTA DI GIOCO: sul Su-24M non è documentato). Coi nastri di prima della 0.90.1 non si disegnano
  (capitolo 16, §16.11).
- **Strumenti di riserva**: orizzonte, velocità, quota, orologio di bordo, bussola.

In basso, la **cloche** con sette tasti: grilletto (uno solo per l'arma scelta: dalla 0.79 col ВПУ inserito è del cannone, se no lancia o sgancia; sulla tastiera `Alt` e `Ctrl` sinistri per il cannone e `Spazio` per lo sgancio, capitolo 9, §9.12 e §9.15.2), aggancio a due scatti, cappello del cursore,
cappello del compensatore (che non serve: i comandi elettrici compensano da soli), autopilota fuori, **ritorno all'orizzonte** (riporta l'aereo livellato: usatelo quando vi
perdete), laser. *Dalla 1.11.0* i nomi stanno su due targhe ai lati, e si premono anche quelli. Dietro si vedono la struttura, i cablaggi e i pedali: sono disegno.

## 2.5 Le console

![La console sinistra](../../immagini/tela_960/console_s_giorno.png)

*`F8` (1.11.0): a sinistra le manette, a destra i pannelli coi nomi per intero.*

**Console sinistra (F8)**: le **manette** con le posizioni ARR, MIN, MAX e il fermo del postbruciatore, e sei tasti
(emissione del radar, freno aerodinamico, bengala, chaff, radio, campo della torretta); avviamento; pompe e
sequenza; contromisure (programma, salva, cartucce rimaste); luci, da tenere spente in missione; la radio R-862.
*Dalla 0.90.0* sul pannello POMPE E SEQUENZA c'è anche la leva **SONDA** del rifornimento in volo, e sul pannello LUCI il
pulsante **FARO SONDA** (capitolo 16).

![La console destra](../../immagini/tela_960/console_d_sera.png)

*`F9`, di sera.*

**Console destra (F9)**: navigazione (punto di rotta, deriva dell'inerziale, FIX); radar (modo, settore, potenza
ridotta, inseguimento del terreno); guerra elettronica (disturbo, sottobande del localizzatore, volume e prova dell'SPO-15);
IFF; alimentazione della torretta, del canale termico e dell'IRST; elettrico; ossigeno; registratore.

## 2.6 Ogni emissione si paga

Il Prizrak è invisibile solo finché tace. Questi interruttori **emettono**, e la NATO può sentirvi:

| Comando | Dove | Cosa emette |
|---|---|---|
| Radar | console destra e tasto sulla manetta | il radar di bordo, in banda X |
| Inseguimento del terreno | console destra, sotto coperchio | il radar dedicato, sempre in avanti |
| Radioaltimetro | strumenti di volo | verso il basso |
| IFF | console destra | quando risponde a un'interrogazione |
| Interrogazione IFF | tasto `/` | dalla 0.78: un secondo a ogni pressione, in avanti (capitolo 9, §9.14.6) |
| Disturbo | console destra | dalla 0.83: il ripetitore d'inganno, solo quando un radar in banda X vi aggancia (capitolo 10, §10.12) |
| Radio | console sinistra | in trasmissione |

L'indicatore di firma e l'Ekran vi ricordano cosa sta emettendo. Il resto (TV, bassa luminosità, IRST, casco, ricevitori)
è passivo. Il telemetro laser dell'IRST emette come quello della torretta, ma nel 1986 nessuno lo sente. Dalla 0.80 c'è
anche il **radar aria-aria** (pulsante PUL, capitolo 9, §9.16): parte spento, e quando emette è la cosa che si sente da più lontano.

## 2.7 Di notte

![Il cockpit di notte](../../immagini/tela_960/cabina_frontale_notte.png)

*La stessa cabina di notte, con l'ultravioletto a 2.*

Il cockpit è illuminato a luce ultravioletta: pannelli quasi neri, scritte e scale fluorescenti verde-giallo. Display
e spie si attenuano; l'HUD si regola. La manopola **ROSSA** sulla console sinistra (`F8`, pannello LUCI, o il tasto `J`) va da 0 a 3: più è alta, meglio si
legge la carta `F3`, e meno si vede fuori: resta il 60%, il 40% e il 25% della luce, e dopo averla spenta l'occhio torna
in due minuti (stime; capitolo 12, §12.1.3). Sul vetro davanti si riflettono gli MFD accesi. Le altre manopole del pannello, col clic (nodo 40, valori STIMA):
- **NAVIG.**: luci di posizione spente, deboli, forti. Rosso a sinistra, verde a destra, bianco in coda. Di notte chi guarda da terra le vede da lontano, e dal tuo posto non te ne accorgi: fai attenzione.
- **FORMAZIONE**: luci fioche di formazione; da terra si vedono poco, ma si vedono.
- **UV**: l'ultravioletto che fa brillare le scale degli strumenti. A 0, di notte, non leggi gli strumenti. A 3 fuori vedi un po' meno. Parte da 2.
- **FARO SONDA** (*dalla 0.90.0*, un pulsante sotto le manopole): una luce bianca fioca sulla testa della sonda, quando è fuori. Per chi guarda da terra vale come le luci di formazione, da quando è acceso (capitolo 16, §16.4).

### Il radar meteo (pagina MET)

*Nodo 39, versione 0.39.0.* Sull'MFD sinistro: premi `RCS` una seconda volta (o, da `MET`, ancora per tornare). È della famiglia sovietica **Groza**, in banda X; su un aereo d'attacco è una scelta di progetto, perché nessun aereo tattico sovietico del 1986 lo montava (dossier 22).

| Tasto | Che cosa fa |
|---|---|
| `MOD` | GOTOV (pronto, non emette), METEO, RID (3 kW invece di 9), KONTUR, ZEMLIA, SNOS |
| `SCA` | scala di 30, 50, 125 o 250 km: l'immagine si cancella |
| `T+`, `T−` | tilt del fascio, da −15° a +15° a passi di mezzo grado |
| `SET` | settore di ±45° o ±20° |

**Emette, e si sente.** A 9 kW sul lobo principale un ascoltatore ti sente da centinaia di km, e il suo fascio spazza: è la cosa meno furtiva a bordo. In missione è spento fino a quando non premi `MOD`. Compare la scritta `IZL` e si accende la spia `RAD`. RID si sente meno, ma vede meno. La leva **POTENZA RIDOTTA** sul pannello RADAR (`F9`) fa lo stesso in ogni modo, anche in KONTUR o ZEMLIA: 3 kW invece di 9, e sulla pagina compare `POT.RID`. Il debriefing dice se ti hanno identificato.

**Come si legge.** Tre gradi di verde, dal debole al forte. In **KONTUR** il nucleo più forte diventa nero con un bordo vivo: è un buco. **Il nero senza bordo è l'ombra**: dietro una cella forte il fascio non arriva, e dietro c'è forse un'altra cella. Non è aria buona. Il tilt conta: troppo basso e vedi il suolo, troppo alto e passi sopra la cella.

**ZEMLIA** è la mappa del suolo: città e fabbriche forti, acqua nera, ombre dietro le colline. **SNOS** aggiunge l'angolo di deriva.

La regola: 15 km dal bordo di una cella, e un varco di almeno 50 km per passarci in mezzo (dossier 22; la norma è civile e più recente). Le soglie in dBZ sono stime: le fonti sovietiche non le danno.

## 2.8 Che cosa funziona oggi

*Nodo 5 del motore (3/11/2026).* Ogni vista disegna prima il mondo nella sua zona, poi il cockpit sopra, poi le zone
che cambiano a ogni fotogramma.

| Vista | Il mondo | Che cosa si muove |
|---|---|---|
| F1 frontale | sotto il tettuccio, 960 × 360, 76° di campo | HUD; motori, armi e SAU (§2.3.0); MFD sinistro sulla pagina CART (§6.7), MFD destro sull'immagine della torretta (capitolo 7); SPO-15 e indicatore di firma (capitolo 6); strumenti di volo, palpebra con l'Ekran e il carburante |
| F2 alta | 960 × 480, lo sguardo un po' più in basso perché l'asse cada al centro dell'HUD | HUD; la striscia: Ekran, SPO-15 e tre display, **VOLO** (velocità, Mach, quota, radioaltimetro, prua), **ARMI** (la stazione e quel che resta) e **MOTORI** (giri, carburante, modo del SAU, canale, ora) |
| F3 carta | — | la carta di controllo di tutto il teatro, il foglio del piano di volo col profilo del terreno, il margine (§6.7), la striscia |
| F6 sensore | — | l'immagine della torretta, 744 × 432, coi tasti sopra e sotto; ai lati dove guarda, canale e campo, il calore del laser, la distanza, l'arma (capitolo 7); la striscia |
| F7 pannello completo | la striscia sopra la palpebra | la fila principale come in F1; armi, carrello, carburante e antincendio, strumenti di riserva, cloche (§2.4) |
| F8 e F9 console | 960 × 132, 75° di lato con l'orizzonte in vista | sola strumentazione: manette, avviamento, contromisure, radio e gli altri pannelli (§2.5, §2.9) |
| `[` e `]` viste laterali | 960 × 480, 90° di lato e 12° in basso | il fuori, con il davanzale della calotta in basso; striscia come in F2. Lo stesso tasto riporta a F1 |

- **Il mouse a sfera** (tasto sinistro tenuto) afferra l'immagine della torretta dove la vista la mostra: l'MFD destro
  in F1 e F7, lo schermo intero in F6.
- **Le pagine degli MFD** e i loro tasti: §2.3.1. Anche `F6` è un MFD: mostra l'immagine (`F6` riporta l'MFD destro sulla
  pagina TV) e ai bordi ha gli stessi tasti, che si premono. Il mouse a sfera vale solo sulla pagina TV.
- **Gli strumenti** vengono dal modello di volo: velocità indicata, Mach, quota, radioaltimetro, variometro, assetto,
  fattore di carico, giri e manette (i due motori hanno lo stesso comando), carburante (ripartito sui serbatoi),
  ora di bordo (la missione di prova parte alle 11:20). Temperatura dei gas e idraulica sono stime dai giri e dai danni.
- **Le spie** della palpebra: PERICOLO con l'aggancio di un illuminatore, con danni gravi o abbattuti; ATTENZIONE con
  un danno, col laser in raffreddamento, al limite di g o d'incidenza, con la torretta mascherata dalle baie, vicino al limite della zona.
- **La vista esterna** (`F5`, nodo 6) mostra il Prizrak col suo modello a facce piatte, a tutto schermo, con le porte
  delle baie, la torretta e gli elevoni nella loro posizione vera. Le inquadrature, in ciclo con `F5`, mostrano
  tutti i lati dell'aereo e seguono solo la prua, così l'orizzonte resta dritto: **inseguimento** (38 m dietro e 9 m
  sopra), **destra** (32 m a lato, poco avanti), **davanti** (38 m), **sinistra**, **sopra** (45 m, col muso in alto
  sullo schermo), **sotto** (40 m, anche qui col muso in alto: la destra dell'aereo è a sinistra sullo schermo). Se c'è
  un'arma in volo, l'ultima è **dietro l'arma** (la vostra KAB verso il bersaglio designato, o un MIM-23B verso di voi);
  senza armi in volo si salta. Se l'arma finisce mentre la guardate, si passa all'inseguimento. In basso velocità, quota, quota radar e prua; l'Ekran se c'è un guasto. `F1` torna al cockpit.
- **Contromisure** (PPR e PPI, le cartucce del carico): dalla 0.83 escono davvero e fanno effetto, coi programmi, il disturbatore e l'avvisatore di lancio (capitolo 10, §10.12). Le **luci** e la notte ci sono: §2.7.

## 2.9 La calotta e i comandi che si usano col mouse

*Nodo 13 del motore, versione 0.13.0 (4/11/2026).*

**La calotta** non è più un arco disegnato a mano: è il tettuccio del modello del Prizrak (`data/modelli/prizrak.toml`, dossier 01 §7.8), visto dall'occhio del pilota con la stessa camera del mondo. Senza montanti trasversali: in avanti si vedono il davanzale a V e i due montanti obliqui che salgono verso la cima, sopra la testa. *Dalla 1.8.0* i montanti sono tubi verniciati, col riflesso da un lato, l'ombra dall'altro e i bulloni, e passano fuori dal vetro dell'HUD; negli angoli in alto si vede l'arco del tettuccio (STIMA). I pannelli di vetro tingono appena il fuori: pochissimo davanti, dove c'è l'HUD, di più di lato e dietro. Telaio e tinta sono disegno di gioco: lo spessore non viene dal modello, che ha solo le facce. La posizione dell'occhio è una stima (`data/cockpit/prizrak.toml`, sezione `calotta`).

**Niente sguardo libero, per scelta.** Si guarda fuori con viste fisse, come nei simulatori dell'epoca: `[` a sinistra e `]` a destra, sopra la strumentazione. Le viste di sola strumentazione (`F7`, `F8`, `F9`) restano com'erano. Il disegno, stando alla geometria del modello, non mostra le ali: da dove siede il pilota il bordo d'attacco sta fra 140° e 150° dal muso, dietro le spalle.

**Ogni parte del cockpit risponde al mouse** (*nodo 44, versione 0.44.0*). Le leve si invertono col clic. Un selettore gira dalla parte del clic: a destra del centro avanti, a sinistra indietro. Uno strumento col clic dice per qualche secondo il valore esatto, così come lo segna lui: se è guasto, il valore è sbagliato. Le manette si trascinano. Dalle spie PERICOLO e ATTENZIONE, dalla striscia EKRAN e da quella del carburante si va alla pagina STAT; dal quadrante del punto alla pagina PIAN.

**I cartellini di aiuto.** Col puntatore fermo mezzo secondo compare un cartellino, su tutto: un comando dice a che cosa serve e, se non è ancora collegato, perché; un quadrante dice che cos'è, come si legge e che cosa segna adesso; lo sfondo di un pannello dice che pannello è. Ognuno riporta il capitolo del manuale. Non compaiono sul mondo, sull'HUD, sulla carta e dentro gli schermi degli MFD, dove starebbero davanti a quel che guardi. **Si spengono dalle opzioni** (§2.10), o col tasto `I` in qualunque momento. Coi cartellini spenti resta il valore col clic. Quel che si clicca si accende un attimo, per dire che il clic è arrivato.

**I comandi che fanno davvero qualcosa.**

| Dove | Comando | Che cosa fa |
|---|---|---|
| `F1`, MOTORI e ARMI E SAU | **FUOCO**, **INSER. ARM.**, **BAIE**, la sagoma, **ORIZZ. QUOTA ROTTA SUOLO**, **CANALE**, **ORA** | *Dalla 1.8.0*, gli stessi comandi di `F7`, `F8` e della pagina SAU, davanti agli occhi: §2.3.0 |
| `F7`, ARMI | **ARMAMENTO INSERITO** | Inserisce e disinserisce l'armamento. Disinserito, lo sgancio è negato e l'HUD scrive ARMAMENTO DISINSERITO. La missione parte inserita |
| `F7`, ARMI | **BAIE** | Apre o chiude le baie, come `B` |
| `F7`, ARMI | **SPORTELLO** | Lo sportello del cannone, come `U` |
| `F7`, CARRELLO | la leva, **PARAC.** | La leva del carrello, come `C` (capitolo 3, §3.8); il paracadute freno, come `Home` (§3.13) |
| `F7`, ANTINCENDIO | **FUOCO 1**, **FUOCO 2** | La spia è anche il pulsante: una scarica dell'estintore di quel motore |
| `F7`, RISERVA | **orologio** | Il cronometro: parte, si ferma, si azzera |
| `F7`, cloche | **tasti**, anche dalle due targhe | Grilletto come `Spazio` (il clic sgancia; il cannone si spara dai comandi, §9.15.2); aggancio; il cappello del cursore scorre la lista dei bersagli; autopilota fuori; ritorno all'orizzonte; laser |
| `F8`, AVVIAMENTO | **MOTORE 1**, **MOTORE 2** | Acceso lo spegne, spento prova a riaccenderlo |
| `F8`, AVVIAMENTO | **POMPA**, **AVVIO** | AVVIO prova a riaccendere il motore fermo, se la pompa d'accensione (la leva POMPA) è accesa: su, come le leve dei motori. La spia ACCENSIONE dice quando sta provando |
| `F8`, POMPE | **P1**–**P4** | La pompa di T0–T3. Spenta, quel che c'è dentro non arriva ai motori; riaccesa, torna. Chi perde resta chiuso |
| `F8`, MANETTE | la guida, il **FERMO** del postbruciatore | Le manette vanno lì, anche trascinando; il fermo accende o spegne il postbruciatore |
| `F8`, MANETTE | **FLAP**, **CARRELLO EMERGENZA** | I flap, una tacca per clic, come `X` e `Y`; la maniglia del carrello d'emergenza (capitolo 3, §3.8) |
| `F8`, MANETTE | **tasti** sulle impugnature, anche dalla legenda | 1 mette il radar meteo a emettere o in attesa; 2 tiene aperto l'aerofreno (capitolo 3, §3.8); 3 e 4 una salva di bengala o chaff; 5 emette sul canale della radio, se la leva SILENZIO è abbassata (§12.1.5); dalla 0.84.3, con la leva SOCCORSO su TRASMISSIONE, parla su 121,5 (§12.1.1); 6 cambia il campo della torretta |
| `F9`, IFF | **MODO**, **CODICE** | Il Parol': acceso risponde ai nostri; col codice del giorno sei un proprio (§12.1.5) |
| `F8`, RADIO | **CANALE**, **VOLUME**, **SOCCORSO**, **SILENZIO** | I 20 canali della scheda; a volume zero è spenta; **SOCCORSO** è il 121,5, che non è fra i venti canali, e dalla 0.84.3 ha **tre posizioni**, scritte accanto alla leva: **SPENTO**, **ASCOLTO** insieme al canale scelto (com'è di serie), **TRASMISSIONE**, cioè ascolto e trasmissione: il tasto 5 delle manette parla lì. Un clic gira fra le tre: ASCOLTO, TRASMISSIONE, SPENTO, e di nuovo ASCOLTO; a ogni clic una riga dice dov'è. Col silenzio il tasto non emette. Sui canali della scheda si ascolta soltanto; su 121,5 si può dire una frase (§12.1.1). Il goniometro è sulla pagina NAV, RAD: §12.1.5. Sotto il display le quattro ruote dell'autenticazione, il tasto LAMPO e le due spie: §12.1.1 |
| `F8`, CONTROMISURE | **PROGRAMMA**, **SALVA**, **LANCIO** | Dalla 0.83: quante salve e ogni quanto (1 una; 2 due a 2 s; 3 quattro a 1 s; 4 otto a 0,5 s, e i bengala da sé all'avviso di lancio); quante cartucce per salva; LANCIO fa partire il programma, come `Bloc Maiusc` (capitolo 10, §10.12) |
| `F9`, GUERRA ELETTRONICA | **DISTURBO**, spie **PUSK: LANCIO** e **DISTURBATORE** | Dalla 0.83: il disturbatore, SPENTO, ATTESA (si scalda in un minuto), INGANNO; PUSK lampeggia quando l'avvisatore di lancio vede la fiamma d'un missile dietro di voi; DISTURBATORE verde pronto, rossa emette (capitolo 10, §10.12) |
| `F8`, LUCI | **NAVIG.**, **FORMAZIONE**, **UV**, **ROSSA** | Come in §2.8 |
| `F8`, POMPE | **SONDA** | *Dalla 0.90.0*, la leva della sonda del rifornimento in volo, fra P4 e SEQUENZA: su fuori (5 s), giù dentro (7 s), come `Alt+S`. Fuori la firma sale di fronte e da sopra; non oltre 700 km/h (capitolo 16, §16.2). |
| `F8`, LUCI | **FARO SONDA** | *Dalla 0.90.0*, il faro della sonda, acceso o spento (capitolo 16, §16.4) |
| `F9`, NAVIGAZIONE | **PRECEDENTE**, **PROSSIMO**, **FIX**, **CORREZIONE** | Sceglie il punto prima o dopo, corregge l'inerziale, apre la pagina NAV. Le due righe dicono il prossimo punto vero e con che cosa il calcolatore sa dove sei |
| `F9`, NAVIGAZIONE | **NAV / ATTACCO / RITORNO** | Il modo del calcolatore (0.72.4). NAV e ATTACCO guidano al prossimo punto; RITORNO alla Sosna: HUD, righe del pannello, pagine NAV e SAU e SAU in ROTTA, che sopra la base ci gira attorno a 3 km. Il piano resta dov'era. ATTACCO è come NAV: l'attacco sull'HUD lo decide il sistema d'arma. Capitolo 4, §4.8 |
| `F7`, CARBURANTE, e `F8`, POMPE | **SEQUENZA** | La sequenza dei serbatoi, AUT o MAN: §2.4. La leva e il selettore si muovono insieme |
| `F9`, RADAR | **MODO**, **SETTORE**, **TERRENO**, **POTENZA RIDOTTA** | Il radar meteo: spento, attesa, meteo, RID, KONTUR, ZEMLIA, SNOS; settore largo o stretto; il Relyef, sotto il coperchio rosso; la potenza ridotta in ogni modo (§2.4). La spia EMISSIONE è vera |
| `F9`, RADAR | **PUL** | Dalla 0.80 il radar aria-aria: il pulsante gira fra SPE (spento, così alla partenza; fino alla 0.83.0 era scritto SP), GOT (caldo e zitto: emette solo per un aggancio) e IZL (cerca ed emette). Giallo in GOT, rosso in IZL. Dalla 0.80 **POTENZA RIDOTTA** riduce a un terzo anche la sua potenza, e la spia **EMISSIONE** si accende anche per lui (capitolo 9, §9.16) |
| `F9`, IFF | **PERICOLO** | Dalla 0.80, sotto il coperchio: col Parol' acceso risponde agli interrogatori dei nostri come aereo in emergenza, con qualunque codice. A est sapranno che c'era un aereo (capitolo 9, §9.16.7) |
| `F9`, GUERRA ELETTRONICA | **TEST**, **volume SPO-15** | Dice se l'SPO-15 risponde; il volume in cuffia, da 0 a MAX, parte a metà (capitolo 6, §6.5) |
| `F9`, GUERRA ELETTRONICA | **LOCALIZZATORE** | Dalla 0.77 il localizzatore che designa la Kh-58: **SPE** (spento, di serie; fino alla 0.83.0 era scritto SP), **1**, **2**, **1+2**, cioè la prima, la seconda o tutte e due le sottobande montate a terra (capitolo 9, §9.13.4). Non emette. Fino alla 0.76 aveva le posizioni B1–B4 e non era collegato |
| `F7`, ARMI | **STAZIONE** | Dalla 0.76 sceglie la stazione, e con lei l'arma e il modo dell'HUD: B1, B2, L, CAN (capitolo 9, §9.10). Con la Kh-58 sulla stazione l'HUD passa in ПРГ (dalla 0.77) |
| `F9`, SENSORI | **IRST** | Dalla 0.78 accende il cercatore a infrarossi degli aerei (capitolo 9, §9.14.1); parte spento. La spia PRONTO è accesa con lui; l'aiuto sulla spia dice se cerca, quante tracce ha, se ha agganciato |
| `F9`, SENSORI | **TORRETTA**, **TERMICO** | Torretta fuori o dentro; canale fra TV e termico (il BL si sceglie sulla pagina TV). Le spie dicono lo stato vero, e quanto calore ha il laser |
| `F9`, ELETTRICO | **GENERATORE 1**, **GENERATORE 2**, **BATTERIA** | Senza generatori si va a batteria, a 24 V. **Senza generatori e senza batteria i comandi sono morti: l'aereo è a comandi elettrici.** |
| `F9`, OSSIGENO | **APERTO/CHIUSO**, **PRESSURIZZAZIONE**, quadrante O2, **FLUSSO** | L'ossigeno e la pressione in cabina: §3.12. Di serie aperti |
| `F9`, OSSIGENO | **TEMPERATURA** | L'aria calda sul vetro, da FREDDO a CALDO: più calda, si appanna meno e si asciuga prima. Stima |
| `F9`, REGISTRATORE | **AUT/SPENTO**, **SEGNA** | La leva su (AUT) il nastro gira; giù il registratore è spento: nastro fermo, niente segni, e nel debriefing niente immagine della torretta. Rialzata, il nastro riparte se non è finito; il tasto REG della pagina REG non lo riaccende finché è giù. SEGNA mette un segno sul nastro, come SEGN. Il display è il tempo vero del nastro |
| `F1` e `F7`, sotto la firma | **RAD**, **LAS**, **AP** | Il radar meteo, il laser, il SAU scollegato |

**I comandi che si muovono ma non hanno ancora niente dietro.** Restano dove li metti, l'aiuto lo dice e l'HUD scrive NON COLLEGATO. Non è un guasto:

| Comandi | Che cosa manca |
|---|---|
| — | PROGR. e DISTURBO sono collegati dalla 0.83 (riga sopra; capitolo 10, §10.12). Nei nastri di prima dicono ancora NON COLLEGATO |

STAZ. è collegato dalla 0.76, il GETTO dalla 0.75 (capitolo 9, §9.2.1), LOCALIZZ. dalla 0.77, IRST dalla 0.78, PUL e IFF PERICOLO dalla 0.80: sono nella tabella sopra. Nei nastri
di prima restano scollegati come allora.

Il **compensatore** della cloche risponde, ma dice soltanto che non serve. Nei nastri di prima della 0.72.4 POT.RID, REG., il modo del calcolatore e la sequenza restano scollegati come allora, perché il replay torni uguale (capitolo 15).

Fuori da tutto questo restano l'HUD e il mondo, che sono viste e non comandi: l'HUD si spegne dalla pagina AVI.

### 2.9.1 Come si leggono le scritte dei pannelli

*Correzione 0.83.1.* Le scritte di tutti i pannelli seguono le stesse regole, e una prova del motore le controlla a ogni
compilazione, con ogni selettore in ogni posizione e ogni spia accesa:

- **Il nome d'una leva sta sopra la leva; quello d'un selettore, d'uno strumento o d'una spia sta sotto.** I nomi dei comandi
  d'una stessa riga stanno sulla stessa linea. Sotto una leva, quando c'è, sta la seconda parola del nome (ARMAMENTO sopra e INSERITO
  sotto, SILENZIO e RADIO) o la posizione (APERTO sopra e CHIUSO sotto; AUT o MAN sotto SEQUENZA). La leva SOCCORSO, che dalla
  0.84.3 ha tre posizioni, le ha scritte a destra, una per quota (TRASMISSIONE, ASCOLTO, SPENTO), con una tacca ciascuna: la leva punta quella
  scelta, e al centro si vede solo il pomello. Sotto ha GUARDIA, sulla linea di CANALE, VOLUME e RADIO.
- **Le posizioni d'un selettore rotante stanno su un arco attorno alla manopola**, tutte alla stessa distanza: quelle a destra
  cominciano sull'arco, quelle a sinistra ci finiscono, quella in cima è centrata. **La tacca chiara della manopola punta la
  posizione scritta.** *Dalla 1.11.0* il selettore MODO del radar le ha scritte tutte e sette (SPE, GOT, MET, RID, KON, ZEM, SNO); fino alla 1.10.0 c'erano solo le
  tacche e sotto il nome di quella scelta. CANALE della radio ne scrive una ogni cinque. I selettori a tre posizioni con parole lunghe (DISTURBO, il MODO del
  calcolatore, NAVIG., BAIE) le hanno a 60° dalla verticale, non più a 45°: più vicine si leggevano come una parola sola.
- **Una leva protetta ha il coperchio rosso.** Chiuso, copre la leva; aperto, sta ribaltato sopra la leva e sotto il nome,
  che non si sposta.
- **Una spia col nome accanto** lo ha a destra, sulla stessa riga: PUSK: LANCIO, DISTURBATORE, EMISSIONE, ACCENSIONE, BARICENTRO IN LIMITE,
  TRASMISSIONE: EMETTE, e le tre dello sportello.
- **Nessuna scritta esce dalla cornice del suo gruppo, ne tocca un'altra o sta sopra un comando.** Una parola ha una sola
  abbreviazione in tutta la cabina (appendice B); dove c'è posto è scritta intera.

**Che cosa è cambiato di posto alla 1.11.0.** Nessun comando nuovo e nessuno tolto: gli stessi, su tutta la tela, coi nomi per intero.

| Vista | Che cosa |
|---|---|
| `F3` | A tutto il teatro la carta è 492 × 500 e accanto c'è il foglio del **piano di volo**, col profilo del terreno; dal primo ingrandimento la carta prende anche quel posto, 752 × 500. La legenda è scritta tutta. SEGUI L'AEREO è in alto a destra |
| `F6` | L'immagine è 744 × 432 (era 640 × 372) e inquadra gli stessi gradi. Ai lati due colonne che si leggono soltanto. I dieci tasti sono larghi e distanziati |
| `F7` | Sopra, la fila di sei colonne di `F1`. Sotto, **ARMI**, **CARRELLO**, **CARBURANTE**, **ANTINCENDIO**, **RISERVA**. I quadranti dei giri, della temperatura e dell'idraulica non sono più ripetuti in basso: sono nella colonna MOTORI |
| `F8` | Le manette sono alte 300 punti e si trascinano meglio; accanto **FLAP**, la spia dell'aerofreno e il **CARRELLO** d'emergenza. Gli altri pannelli in tre file, la radio in fondo |
| `F9` | Tre file: navigazione, radar, guerra elettronica; IFF, sensori, elettrico; ossigeno e registratore |
| MFD a pieno schermo | La pagina a sinistra, l'altro MFD, gli strumenti di volo e i motori a destra (§2.2) |
| Registratore | La leva REG. ha scritte le due posizioni, **AUT** e **SPENTO** |

**Che cosa è cambiato di posto alla 0.83.1.** Nessun comando nuovo e nessuno tolto: gli stessi, messi in ordine.

| Pannello | Che cosa |
|---|---|
| `F7`, ARMAMENTO | Lo sportello del cannone non è più una colonna di tre spie a destra, stretta contro il bordo: è una riga sotto i selettori, **SPORT.** e le spie CHI, AUT, APR (prima l'ultima era APE). Il selettore BAIE ha le posizioni su un arco. Il gruppo è più alto e CARRELLO comincia sei punti più giù |
| `F7`, CARRELLO | SU o GIÙ, PARAC. e GETTO sulla stessa linea, dentro la cornice |
| `F7`, MOTORI | Le spie FUOCO 1 e FUOCO 2 e il quadrante dell'idraulica hanno i nomi su una linea, dentro la cornice; i due quadranti grandi sono quattro punti più su |
| `F8`, MANETTE | **FERMO PC** sta nella colonna della scala, a sinistra della barra rossa, e non più scritto sopra le guide; le tacche dei flap e CARR. EM. stanno dentro la cornice; nella legenda RADAR EMISSIONE e CAMPO TORRETTA sono scritti interi |
| `F8`, AVVIAMENTO | La leva della pompa d'accensione è **POMPA**, e sotto ha ACC come le leve dei motori (prima ACC.); la spia **ACCENS.** ha il nome accanto, sotto AVVIO |
| `F8`, POMPE | Le posizioni AUT e MAN del selettore SEQ. sull'arco; la spia del baricentro sulla linea dei nomi |
| `F8`, LUCI | Le quattro manopole più larghe fra loro: SPE, DEB, FOR e SPE, ACC non si accavallano più |
| `F8`, RADIO | SILENZIO resta dentro la cornice anche col coperchio aperto; CANALE, VOLUME, ASCOLTO e RADIO su una linea |
| `F9`, NAVIGAZIONE | NAV, ATT, RIT sull'arco, staccati dalla manopola; i quattro tasti quattro punti più a destra |
| `F9`, RADAR | LAR e STR sull'arco; POT.RID e TERRENO sopra le loro leve, sulla stessa linea; la spia EMISSIONE a sinistra col nome accanto; il pulsante scrive **PUL SPE** (prima PUL SP) |
| `F9`, GUERRA ELETTRONICA | SPE, ATT, ING e SPE, 1, 2, 1+2 sull'arco (prima SP); 0 e MAX del volume dell'SPO-15 dentro la cornice; PUSK e DIST. staccati dai nomi di sopra |
| `F9`, IFF | SPE, 1, 2 sull'arco; PERICOLO dentro la cornice anche col coperchio aperto |
| `F9`, SENSORI | PRONTA, il calore del sensore e PRONTO dentro la cornice, sotto le loro spie |
| `F9`, OSSIGENO | **FREDDO** e **CALDO** scritti interi ai due lati della manopola (prima FRED e CALD, sotto la manopola); il nome del quadrante dentro la cornice |

**I nastri di prima.** Fino alla 1.5.1 un clic stava sul nastro come punto dello schermo; dalla 1.6.0 ci sta il comando (capitolo 15, §15.4). Rivedendo un volo registrato fino alla 0.83.0, ogni
clic cade sul comando che stava lì allora, anche se il pannello è disegnato com'è adesso: il volo torna uguale (capitolo 15).

Funzionano anche dentro la finestra a 2×. Il clic è sul nastro, quindi il replay li rifà uguali.

## 2.10 Le opzioni

*Nodi 45, 46 e 47, versioni 0.45.0, 0.46.0 e 0.47.0.* La pagina si apre dalla scheda degli ordini (la riga OPZIONI in fondo, o il tasto `O`) e **in volo dalla pausa**. Si torna con `Esc` o con TORNA. Le scelte restano per la prossima volta in `replay/`. Sul nastro vanno solo le regole di Volo e Mondo, che cambiano il volo: con tutte le altre opzioni un volo si rivede uguale.

Sul valore di una voce: a sinistra indietro, a destra avanti; sul nome, avanti. Da tastiera, le frecce. *Dalla 1.12.0* la metà destra dice della voce scelta che cosa fa, quanto vale adesso e quanto di serie, e la mostra. **VALORI DI SERIE** riporta tutte le opzioni com'erano; nelle schede TASTI e JOYSTICK, i comandi.

![Le opzioni, con l'anteprima viva](../../immagini/tela_960/opzioni.png)

- **GRAFICA e IMMAGINE** hanno un'**anteprima viva**: un pezzo della vista frontale vera, sopra Fulda, punto per punto. Si cambia una voce e si vede lì.
- **GENERALE** ha i livelli del suono, l'onda del Morse all'altezza scelta e il cartellino com'è.
- **VOLO e MONDO** dicono se le regole sono quelle vere, che cosa cambia e quanto del vero vale ogni voce.
- **TORRETTA** ha la prova del comando e la curva dell'asse; **TASTI** la tastiera col tasto della riga scelta in rosso; **JOYSTICK** gli assi e i pulsanti di adesso e le due curve di risposta.

**Generale.** Cartellini di aiuto e la loro attesa, da 0,25 a 2 s (anche `I`, sempre). Il sonoro: volume generale, volume degli effetti (capitolo 3, §3.15), volume e altezza del Morse dell'ARK, le voci della radio (accese, o spente: un borbottio). La missione: partenza dalla base o in volo (capitolo 3, §3.10), fine sulla pista o all'ultimo punto (§3.13). La musica, il suo volume e la scheda sonora (§2.15). Le scritte della mascherina, tastiera italiana o americana.

**Grafica** (*nodo 47, versione 0.47.0*). Uscita nitida o sfumata (anche `F10`), scala della finestra, schermo intero, attesa del monitor, luminosità: §2.10.1. Dettaglio del terreno e del mondo: sopra le città il mondo è quel che pesa di più. Ombre dei modelli e del rilievo, nubi piene o semplici (0.70.0), bordo del casco, riflessi e pioggia sul vetro, la riga delle immagini al secondo. Valgono subito e non cambiano il volo.

**Immagine** (*nodo 65, versione 0.65.0*). Sempre i 960×540 e la palette del gioco, ma di serie **senza scalettatura**: dietro ogni gradino viene ricostruita la linea vera, disegnata a risoluzione più alta. Il retino resta a tutti i suoi livelli, salvo qualche pixel dove finisce contro un altro colore; angoli netti e scritte restano com'erano, e dove non c'è un gradino l'immagine non cambia. SCALETTATURA su ANNI 90 rimette i pixel nudi. I dettagli più sottili di un pixel, come un cavo lontano che compare a tratti, non si possono ricostruire: restano a tratti.

SCHERMO sceglie un tubo dell'epoca, già regolato: MONITOR VGA e MONITOR SVGA da scrivania, TV DA CAVO col colore che sbava, TV D'ANTENNA con la neve e le righe che tremano, FOSFORI VERDI e FOSFORI AMBRA da ufficio. Le righe sotto, A MANO, si regolano una per una: righe di scansione, maschera e suo tipo (griglia, triadi, fessure), curvatura, bagliore, persistenza del fosforo, sbavatura del colore, convergenza, vignetta, rumore, instabilità, colore dei fosfori. Toccandone una, SCHERMO diventa A MANO. Si vede subito, anche su questa pagina, e il puntatore segue il vetro curvo.

Sono solo aspetto: nessuna scelta cambia il volo, il voto o i nastri. *Dalla 1.8.0* bordi lisci e tubi si calcolano su un altro filo, mentre il gioco disegna l'immagine dopo: non rallentano più il disegno, e quel che si vede arriva un'immagine più tardi, un sessantesimo di secondo. Con SCALETTATURA su ANNI 90 e nessun tubo non c'è attesa. Se le immagini al secondo calano, un tubo è la prima cosa da spegnere. La maschera si vede bene solo da 2× in su.

### 2.10.1 Finestra e schermo intero (*versione 1.8.0*)

Il gioco è 960 × 540 e si ingrandisce **a volte intere**, perché i pixel restino quadrati e netti.

- **La finestra** si apre alla scala più grande che entra nello spazio libero dello schermo, tolti il pannello del sistema e il titolo. **SCALA DELLA FINESTRA** su **LA PIÙ GRANDE** la lascia
  fare; un numero da 1 a 6 la fissa, ma mai più grande dello spazio che c'è.
- **Schermo intero, NITIDA** (di serie): la più grande scala intera, in mezzo, con le bande nere attorno.
- **Schermo intero, SFUMATA** (`F10`): il gioco riempie lo schermo fin dove può senza deformarsi; i bordi dei pixel si ammorbidiscono appena.

| Schermo | Volte, NITIDA | Quanto ne copre |
|---|---|---|
| 1280 × 720 | 1 | 56 % |
| 1920 × 1080 | 2 | tutto |
| 1920 × 1200 | 2 | 90 % |
| 2560 × 1440 | 2 | 56 % |
| 3440 × 1440 | 2 | 42 % |
| 3840 × 2160 | 4 | tutto |

**La domanda, una volta sola.** Su uno schermo largo almeno 2560 dove i pixel interi coprono meno del 60 % (il 2560 × 1440 è il caso tipico) il gioco, la prima volta, chiede se vuoi lo **SCHERMO PIENO** o i **PIXEL
INTERI**, con due disegnini di come verrebbe. Clic, oppure frecce e `Invio`; `Esc` lascia com'è. SCHERMO PIENO accende lo schermo intero con l'uscita sfumata. Non lo chiede più: si cambia quando si vuole con `F10` e
nella scheda GRAFICA.

**Schermi che non sono 16:9:** bande nere sopra e sotto o ai lati. L'immagine non si stira mai, e uno schermo più largo non fa vedere di più.

**Le opzioni di prima** restano. Solo la scala della finestra riparte da LA PIÙ GRANDE: quella di prima contava volte 640 × 480, e il gioco la tiene da parte per chi torna a una versione vecchia.

**Volo e Mondo: le regole** (*nodo 47, versione 0.47.0*). Di serie sono quelle vere, e la pagina lo dice a destra. Cambiandole, si vola un'altra cosa:

- **Volo:** spinta, resistenza, consumo; il limite dei G e dell'incidenza del fly-by-wire; danni al Prizrak (veri, non ti abbattono, nessuno); la struttura, col preset e la regolazione fine (capitolo 3, §3.9); il corpo del pilota (§3.12); motori e serbatoi a stadi; schianti; guasti all'avionica; *dalla 0.90.1*, subito dopo, il CONTATTO COL CESTELLO, VERO o INDULGENTE (presa doppia, chiusura fra 0,4 e 3,5 m/s invece di 0,7–2,5: capitolo 16, §16.16).
- **Mondo:** vento, turbolenza, temporali, ghiaccio, appannamento, scie. Firma radar, tempo di allerta delle batterie, tutte le batterie accese. Traffico, voli civili, imprevisti dei voli, voli militari, caccia d'allarme, fuoco che si allarga, strade interrotte.

Valgono **dal decollo dopo**: cambiate in pausa, il volo in corso resta com'è. Stanno sul nastro, quindi il replay rifà il volo con le sue regole, non con quelle di adesso. Il debriefing scrive in rosso REGOLE NON STANDARD, e che cosa è cambiato; il voto si calcola uguale. Un nastro di una versione precedente, volato con le regole vere di allora, non ha quella scritta (fino alla 1.6.0 compariva vuota). Con «non ti abbattono» i colpi continuano a rompere, e la batteria continua a spararti.

Non si regolano bombe, guida e sgancio, né i limiti della torretta e le prestazioni dei radar: il carico si sceglie prima del decollo, nel foglio del carico (capitolo 9, §9.9), e non è un'opzione. I tasti del gioco valgono per tutti i voli. Una difficoltà a parte non c'è: la partita veloce sceglie situazione e difese (capitolo 14, §14.1).

**Torretta.** Verso e sensibilità del mouse a sfera, mouse a leva, velocità massima, tasto lento, zona morta, curva, tocco e rampa del tasto. A destra la **prova del comando**: una mira si muove con la stessa legge della torretta, col tastierino, con lo stick o col mouse tenuto dentro il riquadro, e sotto c'è la curva dell'asse. I limiti della torretta restano quelli veri.

**Tasti e pulsanti.** Tutte le azioni del gioco, con accanto il tasto e il pulsante del joystick. Un clic nella colonna TASTO, poi si preme il tasto; un clic nella colonna PULSANTE, poi si preme il pulsante. Rotella o frecce per scorrere; `Invio` assegna il tasto alla riga scelta. Durante l'attesa `Esc` annulla e `Backspace` toglie quelli che ha. Un tasto o un pulsante fa una cosa sola: se era già preso, l'azione di prima lo perde, e la pagina lo dice. `Esc` è fisso: senza non si torna indietro. Anche `Alt+M`, la musica, è fisso. Un'azione può avere più tasti.

**Joystick.** Si vede il primo collegato, col profilo che gli tocca. A destra i suoi assi e pulsanti, in diretta. Per ogni comando di volo e della mira: a destra della voce si assegna, muovendo l'asse fino in fondo; a sinistra si inverte. Zona morta e curva di cloche e pedaliera. Il cappello muove la mira, o niente. Un joystick col profilo generico, al primo cambiamento, ne prende uno suo: gli altri non cambiano. La leva della manetta comanda solo quando si muove: finché è ferma restano buoni i tasti e il mouse, e all'inizio del volo le manette non saltano.

**Obiettivi** (*dalla 1.14.0*), nella scheda GRAFICA. **CARTONCINI AL DEBRIEFING**, accesi di serie: le spille appena prese si posano sul tavolo. **SEGNO IN VOLO**, spento di serie: un cartellino quando un obiettivo sarebbe preso se il volo finisse così (capitolo 15, §15.9). Valgono subito, e non toccano il volo né il nastro.

**Chi vola** (*dalla 1.9.0*). Si sceglie nel quaderno, alla voce del titolare (`L`, poi `0`; capitolo 15, §15.8), o a gioco chiuso con `prizrak --pilota "NOME"`; il numero sta nella riga `libretto=` di `replay/opzioni.txt`. VALORI DI SERIE non lo tocca.

**Le copie.** Quel che cambi è subito in `replay/comandi.toml`, la tua copia personale, ed è quella che il gioco usa. **SALVA COPIA** ne fa un'altra in `replay/profili/profilo_N.toml`; il pulsante col nome del profilo gira fra le copie e carica quella. I file si possono rinominare: il nome è quello che compare. VALORI DI SERIE torna ai comandi distribuiti e toglie la copia personale, non le altre.

Il gamepad e le tastiere dedicate si cambiano ancora solo nel file.

## 2.11 La pausa

*Nodo 46, versione 0.46.0.* `P`, o `Esc` quando non c'è una zona ingrandita da richiudere, ferma il volo: il tempo non passa, la missione non conta, il nastro non vede niente. Il menù: **RIPRENDI** (anche `Esc` e `P`), **OPZIONI** (anche `O`), **CHIUDI IL VOLO**, che va al debriefing, **ESCI DAL GIOCO**. Si sceglie col mouse, o con le frecce e `Invio`. Da quando c'è la pausa, in volo `Esc` non chiude più il programma di colpo. *Dalla 1.9.0* anche ESCI DAL GIOCO e la chiusura della finestra salvano il volo, come CHIUDI IL VOLO (capitolo 15, §15.1); *dalla 1.12.0* accanto alle voci c'è dove si è rimasti: l'ora di bordo, da quanto si vola, il prossimo punto con la sua ora, il carico al decollo; *dalla 1.14.0*, sotto, una lastra con gli obiettivi ancora possibili in questo volo (capitolo 15, §15.9). *Dalla 1.9.0*, in un volo ripreso da un replay, dove fino alla 1.8.0 ESCI DAL GIOCO non faceva niente, ora esce. E il nastro di un volo chiuso dalla pausa si rivede fino in fondo: prima il replay lo dava per diverso.

## 2.12 Il TCA Sidestick Airbus

*Nodo 46, versione 0.46.0.* Il **Thrustmaster TCA Sidestick Airbus Edition** ha un profilo suo, che parte da solo quando il gioco lo vede: il sistema lo chiama «Thrustmaster T.A320 Pilot». Si cambia e si copia dalle opzioni, come tutto (§2.10).

| Comando | Che cosa fa |
|---|---|
| Stick | la cloche. Curva 1,5: fine al centro (stima, si regola) |
| Torsione | la pedaliera |
| Leva sulla base | le manette |
| Cappello, al centro della testa | la mira della torretta |
| Davanti, grilletto in basso (1) | il grilletto unico (`grilletto_arma`, dalla 0.79): il cannone se il ВПУ è inserito, se no lancio o sgancio |
| Davanti, pulsante nero sopra il grilletto (2) | laser: si designa col dito che poi sgancia |
| Sulla testa, pulsante nero a sinistra (3) | aggancio |
| Sulla testa, pulsante rosso a destra (4) | scollega il SAU, come sull'Airbus |

Sulla base, guardando da dietro. I numeri tra parentesi sono quelli della scheda JOYSTICK:

| | Gruppo sinistro | Gruppo destro |
|---|---|---|
| **In alto, da sinistra** | baie (11), torretta (12), asservire (13) | postbruciatore (7), ritorno all'orizzonte (6), tieni la quota (5) |
| **In basso, da sinistra** | campo in ciclo (16), canale (15), mira lenta (14) | MFD attivo (8), bersaglio dopo (9), pausa (10) |

Il 17 non è un pulsante: il TCA lo tiene premuto con la leva tutta indietro. Non si assegna. I numeri sono stati letti premendo i pulsanti uno per uno. Il selettore sotto la base e i pulsanti per l'altra mano possono cambiarli: nella scheda JOYSTICK si vede quale numero si accende, e nella scheda TASTI E PULSANTI si riassegna premendo.

## 2.13 La mascherina

*Nodo 46, versione 0.46.0.* Un foglio da stampare coi comandi di adesso: `replay/mascherine/mascherina_tastiera.pdf`, e la stessa tastiera in SVG. **Si rifà da solo** ogni volta che cambi un tasto, un pulsante o un profilo; il pulsante MASCHERINA nelle opzioni lo rifà a richiesta, e `prizrak --mascherina <cartella>` lo fa senza aprire il gioco.

- **Foglio 1:** tutta la tastiera in scala, con i gruppi a colori.
- **Foglio 2:** a grandezza vera, da ritagliare: la striscia dei tasti funzione e la carta del tastierino. Si stampa **al 100%**, senza adattare alla pagina: un quadrato di controllo deve misurare 50 mm. Il passo è 19,05 mm, quello comune: alcune tastiere hanno gli spazi un po' diversi.
- **Foglio 3:** i joystick, pulsante per pulsante.

I tasti sono per posizione fisica. Le scritte sono quelle di una tastiera italiana, o americana se lo scegli nelle opzioni.

## 2.14 La carta da stampare

*Nodo 65, versione 0.65.0.* Nella cartella `extra/carta` c'è tutto il teatro da stampare e tenere accanto mentre si vola, coi dati, i colori, i segni e il carattere della carta del gioco.

| File | Che cos'è |
|---|---|
| `carta_teatro_A0.pdf` | Il foglio intero, 841×1189 mm, a 1:500 000 (1 cm = 5 km). Rilievo, boschi, acque, strade, ferrovie, elettrodotti, il confine, le vie sicure, tutti i luoghi coi loro nomi. Sotto: legenda, le 43 piste con prua e lunghezza, i canali radio, le note |
| `carta_teatro_A3.pdf` | Lo stesso, alla stessa scala, su 6 fogli A3 da unire, più il quadro d'unione con la legenda. Va stampato al 100%, senza adattare alla pagina: i fogli si sovrappongono di 10 mm |
| `carta_teatro_ginocchio.pdf` | Tutto il teatro su un solo A3, a circa 1:1 330 000, coi nomi che contano, la legenda, le piste e i canali |
| `carta_teatro_A0.png` | Il foglio intero come immagine, a 200 punti per pollice. Non è nel repository: `python3 -I tools/carta/stampa.py` lo rifà |

Rosso i nostri, blu la NATO; la nostra contraerea e i nostri missili in nero, come i civili. La carta è fissa: la minaccia di una missione può essere diversa, e fa fede il briefing. Non segna le rotte delle missioni. Il segno del confine esiste solo qui: la carta del gioco non lo disegna. Molte posizioni vengono da fonti aperte, altre sono stime.

## 2.15 La musica

*Nodo 63, versione 0.67.0.* La colonna sonora è scritta per il gioco: sei brani, tutti in minore, come la Guerra fredda di allora.

| Brano | Quando |
|---|---|
| Il tema | Menù e opzioni |
| Il briefing | Prima di partire |
| Furtivo | In volo, finché nessuno ti aggancia |
| Azione | Quando si accende la spia PERICOLO, e per mezzo minuto dopo che si spegne |
| Vittoria, sconfitta | Il debriefing, secondo l'esito |

Passa da un brano all'altro sfumando. In OPZIONI, GENERALE: MUSICA accesa o spenta, VOLUME MUSICA, e la SCHEDA SONORA: lo stesso spartito come su un Roland MT-32, con il suo riverbero, o come sulla FM di una Sound Blaster. Sono imitazioni nostre del loro carattere, non registrazioni di quelle macchine. **`Alt+M`** accende o spegne la musica in qualunque momento, e la scelta resta per la prossima volta.

## 2.16 L'intro e il video

*Nodo 64 bis, versione 0.68.0.* A ogni avvio parte un'intro di un minuto, girata dal motore stesso e con una musica sua. **Un tasto qualsiasi, un clic o Esc la saltano.** Le inquadrature stanno in `data/regia/intro.toml`, un file di testo: si possono cambiare senza toccare il programma.

Il video promozionale sta in `extra/video/prizrak_promo.mp4`: ogni aspetto del gioco, girato dal motore, con un riquadro in inglese e il tema come musica. Si rifà con `python3 -I tools/video/monta.py`, dalla regia `data/regia/promo.toml`.
