# Capitolo 7 — La torretta ottica e laser

*Stato: concept (30/10/2026); nel gioco il brandeggio, il laser, le pagine dell'MFD di §7.5 (nodi 5 e 7), la lista dei
bersagli (nodo 20), l'inseguimento d'area e di punto (nodo 23), i canali BL e IR (nodi 34 e 35), la catena d'aggancio (nodo 76,
§7.8), dalla 0.77, AGG. ARMA, la pagina TV del cercatore e i codici del laser (nodo 77, §7.9) e, dalla 1.1.0, il fotoregistratore
ФКП, che fotografa lo schermo della torretta (nodo 105, capitolo 8, §8.2.1).
Riferimento: `docs/02_concept_torretta_ottica.md`; figure in `tavole/concept/`.*

## 7.1 Cosa avete (e cosa no)

Avete la torretta «Sova», un prisma retrattile **sotto la fusoliera, dietro le baie**, come la Kaira-24 del Su-24M,
con:

| Canale | Quando | Campi | Come si vede |
|---|---|---|---|
| **TV** | di giorno | 16°×12°, 4,7°×3,3°, 1°×0,75° (16 ingrandimenti) | nitida, con le ombre del Sole |
| **BL**, bassa luminosità | di notte, con la Luna | 7,3°×5,5°, zoom elettronico ×2 | granulosa; i lampi e le luci la abbagliano |
| **IR**, termico sperimentale | di notte e col fumo, quando serve davvero | 3°×2° | grezza, a strisce; vede il caldo, non la luce |

Più un **laser** che illumina il bersaglio per le bombe a guida laser, KAB-500L e KAB-1500L (la misura della distanza non c'è
ancora; il missile a guida laser, la Kh-29L, è fuori dal carico: capitolo 9, §9.13.5).

Il termico è un **anacronismo dichiarato**: nel 1987 nessun aereo d'attacco sovietico ne aveva uno, e il Prizrak lo
ha come apparato sperimentale. Va trattato con cura:
- **raffreddamento**: dall'accensione servono **5 minuti** prima dell'immagine; accendetelo per tempo;
- **riserva**: una bombola di gas lo tiene freddo per **25 minuti** in tutta la missione; finita la bombola, finito
  il termico;
- **uso continuo**: dopo **4 minuti** di fila il rivelatore si scalda e l'immagine si riempie di rumore; servono
  **2 minuti** di pausa;
- **guasti**: circa una volta su dieci se lo tenete acceso per tutta la bombola, di più sotto carico;
- **danni**: se l'aereo viene colpito, la torretta può guastarsi: niente immagine e niente laser, ma rientra ancora
  (capitolo 3, §3.6.1). Perdere un canale solo, la finestra incrinata e la torretta **bloccata fuori** non ci sono ancora.

La pagina LASER mostra lo stato del termico, la bombola e i minuti d'uso continuo; il guasto del termico si legge sopra
l'immagine (`IR GUASTO`), e l'Ekran annuncia la torretta guasta.

## 7.2 Il prezzo di guardare

La torretta **rientrata** non si vede. **Fuori** aumenta la vostra firma: di molto verso il basso, di un po' anche
davanti, proprio verso i radar che vi aspettano. Fuori il meno possibile: estraetela tardi, rientratela appena
finito. Il pannello minacce lo ricorda con l'avviso RCS.

## 7.3 Dove guarda

Il prisma guarda avanti, sotto e **dietro** l'aereo: da 0° (avanti) a −160° (indietro) in elevazione, ma solo
**±35° di lato** (i limiti reali della Kaira, dossier 02). L'indicatore del brandeggio, in basso a sinistra sulla pagina TV, mostra dove sta guardando.

## 7.3.1 La lista dei bersagli e l'identificazione

*Nodo 20 del motore, versione 0.20.0.* **Il computer di bordo non riconosce niente da solo:** nel 1986 nessun apparato lo faceva. Ha la **lista** che l'intelligence ha caricato prima del volo: gli elementi noti della difesa della missione e, dal catalogo dei luoghi, basi, radar, SAM, aeroporti e centrali.

1. **Scegliere.** Sulla pagina TV, **BER** apre la lista, dal più vicino. **FIL** cambia il tipo, **SU** e **GIU** scorrono. Sull'HUD il bersaglio scelto è un rombo aperto, con nome e distanza in alto a destra e una tacca sul nastro della prua.
2. **Asservire.** **VAI** manda la torretta dove la lista dice che sta, e scrive **ASSERV**. **La lista sbaglia:** fino a 30 m per le voci a confidenza A, 150 per le M, 500 per le B, stime, e di un bersaglio mobile può darsi che non ci sia più. Il brandeggio la riprende a mano.
3. **Guardare, correggere, agganciare.** Sull'immagine trovate il bersaglio, ci portate il reticolo e agganciate. Asservita non è agganciata: niente obiettivo e niente consenso.
4. **Identificare.** Solo l'inseguimento di **punto** dà un nome (§7.3.2): sulla pagina e sull'HUD compaiono il nome, oppure **NON IDENTIFICATO** se è troppo lontano per quel campo, o **SENZA NOME** se l'oggetto non è nella lista. In area la scritta è **SOLO TERRENO**. Una volta identificato resta, finché non lasciate il punto. *Dalla 1.3.0* il nome della lista è un'**assistenza dichiarata**, «nome automatico», accesa di serie in tutte le missioni di oggi: spenta (opzioni, scheda GENERALE, «NOME DEL BERSAGLIO: DICHIARATO»), al posto del nome compare la **classe** del pezzo, come la sua forma la fa leggere a quella distanza («STAZIONE RADAR»), e al posto di NON IDENTIFICATO e SENZA NOME compare **RILEVATO**; il tipo lo dichiarate voi sulla pagina FASC (capitolo 8, §8.5). Il volo non cambia.

La distanza segue i criteri di Johnson del dossier 02 §1.6, partendo dal carro riconosciuto a 6 km al campo stretto della Kaira, ed è proporzionale alla grandezza e all'ingrandimento: un sito SAM a 19 km al campo stretto e a poco più di 1 km al largo; le altre grandezze sono stime. Il limite è la visibilità del momento, al più 45 km. Il nome però viene dal punto, che il contrasto ferma prima: 13 km al massimo, con l'aria più limpida. Il nome viene dalla lista: **un bersaglio che non c'è non si identifica**, e alla TV non si vede la differenza fra un sito vero e uno finto: le esche ci sono dalla 0.97, e le tradisce solo il termico, perché sono fredde (capitolo 10, §10.18). Conta anche la luce (*nodo 35*): con poca luce la TV riconosce meno, e di notte servono il BL o il termico (più avanti, «Che cosa riconosci, secondo il canale»).

**La foto.** *Nodo 23.* **FOT**, sulla lista, mostra la foto d'archivio dello scelto, dall'alto e di sbieco, sul sito vero: è ciò con cui confrontare l'immagine per trovarlo. C'è solo dei siti di cui si conosce il posto; degli altri scrive NESSUNA FOTO.

**Segnare un punto.** **SEG**, sulla lista, o `N` segnano dove guarda la torretta. Il punto si chiama S1, S2 e così via, sta sulle carte (`F3`, CART, PIAN), e nella lista, senza errore, col filtro SEGNATI. Anche i segni fatti con la matita del briefing ci finiscono.

**Dall'HUD.** `PageDown` e `PageUp` scorrono la lista, `Insert` asserve la torretta: si fa senza guardare giù, se la torretta è fuori. Scelto un tipo con FIL, sull'HUD compare un rombetto sui sei più vicini di quel tipo entro 40 km, dove la lista dice che stanno. Con TUTTI non ci sono: sarebbero troppi.

## 7.3.2 Area e punto

*Nodo 23 del motore, versione 0.23.0.* L'aggancio ha due gradini, come sulla Kaira. I tasti sono gli stessi: `F4`, `Keypad 5`, INS, A sul gamepad.

| Tocco | Che cosa fa | Sulla TV |
|---|---|---|
| Primo | **Area**: tiene il terreno, per correlazione | quadrato, AREA |
| Secondo | **Punto**: prova a prendere un oggetto, per contrasto | rombo, PUNTO |
| Dal punto, un altro | si torna in area | quadrato |
| Due in fretta (mezzo secondo) | sgancia | LIBERA |

**L'area** vuole terreno vario: su un prato piatto o sull'acqua non ha che cosa tenere e **va alla deriva**, e la pagina scrive DERIVA. Non sa che cosa guarda, e non dà nomi.

**Il punto** vuole tre cose, e se ne manca una resta in area e la riga d'avviso sull'HUD, e il registro, dicono quale:
- **un oggetto vero nella finestra**, un decimo del campo: PUNTO: NIENTE NELLA FINESTRA. Da 5 km al campo stretto sono 9 m: l'errore della lista va corretto prima;
- **abbastanza grande:** almeno 6 righe su 400: PUNTO: TROPPO PICCOLO, STRINGI IL CAMPO;
- **contrasto ≥ 0,2** (dossier 02), che cala con la distanza per la foschia, e con poca luce: PUNTO: CONTRASTO BASSO. Con 45 km di visibilità, il massimo, di giorno, arriva a 13 km su un prato, 10 km su un campo, 5 km su un bosco di latifoglie, 2,5 km su conifere o in un abitato: stime, dal suolo sotto l'oggetto.

Preso il punto, la linea di mira sta sull'oggetto, non su dove l'avevate messa: è il modo per mettere la bomba sul bersaglio. Se il contrasto scende sotto 0,14 lo si perde e si torna in area.

**Correggere.** Inseguendo, il brandeggio corregge il punto, a un quarto della velocità. Uscendo dalla finestra si lascia l'oggetto.

**Memoria.** Se la vista si perde, per le baie aperte, per una nube o al limite del brandeggio, la pagina scrive il motivo, la finestra lampeggia e l'HUD conta i secondi (BAIE: MEMORIA 6 S): per **8 s** il punto resta. Poi la torretta torna ASSERV su quel punto, e va riagganciata: in ippodromo, a ogni curva. **Attenti alle baie:** aperte da lontano, in volo livellato, coprono la linea di mira finché il bersaglio non scende oltre 35° sotto il muso, e in 8 s non ci si arriva. Si sgancia premendo a baie chiuse: si aprono da sole all'ultimo.

**I mezzi in marcia.** *Nodo 24.* Il punto insegue anche un mezzo che si muove: il rombo gli resta addosso, e l'area no, perché tiene il terreno mentre lui se ne va. Bisogna quindi passare in fretta dall'area al punto, o il mezzo esce dalla finestra. Il contrasto di un mezzo su strada vale 10 km circa, stima. Il nome è quello del mezzo. Il consenso allo sgancio ne prevede il cammino, come se tirasse dritto, e qui si accontenta di 15 m invece di 5. Misurati, 60 sganci veri su mezzi di sei colonne, da 1500 a 3500 m e da 7 a 12 km: 58 fuori uso, entro 5 m; 2 più lontani, fino a 47 m. Una svolta dopo lo sgancio può far mancare il mezzo.

Il contrasto minimo viene dal dossier 02; finestra, righe, contrasto per tipo di suolo e deriva sono **STIME**. Il contrasto si calcola dal suolo, dalla distanza e dalla luce, non dall'immagine. Una nube sulla linea di mira lo azzera, e la pagina scrive NUBE (capitolo 12, §12.1.4); il fumo si vede, ma alla torretta non nasconde ancora niente (ai cercatori TV
delle armi sì, dalla 0.77: capitolo 9, §9.13.2).

Conseguenze pratiche:
- sganciate le bombe a guida laser in cabrata (o in volo livellato da almeno 500 m) e illuminatele fino all'impatto
  mentre vi allontanate col bersaglio in coda;
- **dopo lo sgancio non si vira**: una virata inclina l'aereo, e il bersaglio può finire sopra il piano della pancia, dove la torretta non arriva: il laser si perde; e da bassi, con il bersaglio
  in coda, è a −175° circa, oltre i −160°. Si sale ripidi verso il bersaglio finché la bomba cade (capitolo 9, §9.5). Da alti, in coda il prisma lo vede;
- con le **baie aperte** la vista in avanti e in basso è coperta (zona tratteggiata sull'indicatore): agganciate il
  bersaglio prima di aprirle.

## 7.4 I comandi

| Azione | Tastiera | Mouse | Joystick |
|---|---|---|---|
| Torretta fuori / dentro | `T` | — | tasto 5 |
| Muovere la linea di mira (§7.4.1) | tastierino numerico (Maiuscolo: lento) | sinistro tenuto sull'immagine | asse analogico libero, oppure cappello |
| Aggancio: area, poi punto; due volte in fretta: sgancia | `F4`, `5` del tastierino | INS sulla pagina TV | grilletto a metà corsa |
| Campo | `Z`, tastierino `+` e `−` | — | tasto 4 |
| Canale TV, BL, IR | `/` del tastierino | tasto dell'MFD | — |
| Laser: designa (la misura non c'è ancora) | `L`, `Invio` del tastierino | DES sulla pagina LASER | grilletto a fine corsa |
| Asservire: a riposo; al bersaglio della lista | `A`, `.` del tastierino; `Insert` | SERV, VAI | tasto 3 |
| Vista sensore a pieno schermo | `F6` | — | — |
| Registratore: un segno a mano | — | SEGN sulla pagina REG | — |
| Autopilota d'attacco: non c'è ancora | — | — | — |

La colonna del joystick è la proposta del concept: di serie un joystick qualunque non ha pulsanti assegnati, e si
assegnano dalle opzioni (capitolo 2, §2.10). I tasti di serie sono nell'appendice A.

*Nel gioco (dal nodo 5):* `T` torretta, tastierino e mouse per la linea di mira, `Z` e `+`/`−` del tastierino per il
campo, `A` per riportarla a riposo (appena uscita guarda avanti e 20° in basso rispetto alla fusoliera, finché non la si comanda: poi resta dove la
mettete. È una scelta di gioco, non un dato dell'apparato. Da 200 m quel punto è a 550 m, poco più di 2 s di volo: per cercare lontano va
alzata, poco più di 1 s al massimo del servo. Con le baie aperte è coperta. In circuitazione non tiene il punto: capitolo 3 §3.4.1); il **laser** è un designatore che si accende e si spegne con `L` o con l'`Invio` del
tastierino (telemetro e `Maiusc+L` non ci sono ancora), col ciclo di 40 s accesi e 60 s di raffreddamento descritto al
capitolo 9. **Libera o agganciata.** Lasciato il comando, la torretta resta **ferma dove l'avete messa**, rispetto all'aereo: la pagina TV scrive LIBERA. Con **`F4`**, il `5` del tastierino, il tasto **INS** della pagina TV o A sul gamepad si **aggancia** al terreno che sta guardando, e scrive AREA (§7.3.2): ci resta anche quando, sorvolato il
bersaglio, deve guardare dietro (elevazione oltre −90°). Due tocchi in fretta la sganciano, e resta ferma lì; il brandeggio, agganciata, non la sgancia più: corregge il punto, a un quarto della velocità. Senza aggancio non ci sono né obiettivo sull'HUD né consenso allo sgancio, e il laser illumina dove la linea di mira cade. Il prisma ruota attorno all'asse trasversale
dell'aereo (l'elevazione, da avanti a sotto a dietro) e devia di lato dentro quel piano (l'azimut, ±35°): così vede
±35° di lato anche proprio sotto l'aereo. Se il punto scelto esce da questi limiti, la torretta si ferma dov'è e lo riprende quando rientra. In volo il brandeggio va al più a 15°/s: passando sopra il bersaglio a
bassa quota la linea di mira gira più in fretta e la torretta resta indietro (capitolo 9 §9.5.1).

L'**autopilota d'attacco**, quando ci sarà, terrà l'aereo sulla soluzione di sgancio mentre lavorate sulla torretta.
Non schiverà le minacce: l'SPO-15 resterà compito vostro. Oggi non c'è.

### 7.4.1 Muovere la linea di mira

Sull'aereo vero la torretta si muove con un piccolo comando a pollice. Voi potete usare, anche insieme:
- un **asse analogico** libero: la levetta di un gamepad, il mini-stick di una manetta, un asse del joystick. È il più
  vicino al vero;
- il **tastierino numerico**, quello della tastiera o uno USB dedicato (§7.4.2);
- il **cappello** del joystick;
- il **mouse**: tenendo premuto il sinistro sull'immagine, la linea di mira va dove va il mouse, come con le sfere delle consolle
  radar: a destra guarda a destra, in su guarda in su, e l'immagine scorre al contrario. Chi preferisce afferrare il terreno e
  trascinarlo mette `inverti_mouse = true` in `data/comandi/comandi.toml`.

Tre cose da sapere:
1. **Spingete per far girare, non per puntare.** Più spingete, più in fretta gira. Un tocco breve sul tastierino o sul
   cappello sposta di un passo piccolo; tenuto, la velocità cresce.
2. **La velocità segue il campo.** A pieno comando l'immagine scorre di un campo al secondo: nel campo stretto
   (1°) la torretta va piano e precisa, nel largo va veloce. Per la precisione cambiate campo; per i ritocchi tenete
   il tasto **lento** (Maiuscolo, oppure `0` del tastierino).
3. **Se lasciate, resta lì.** La torretta tiene il punto del terreno che stava guardando anche mentre l'aereo vola:
   potete guardare altrove e tornare. Ha anche una sua massa: parte e si ferma con un attimo di ritardo, e la sentite
   ronzare.

Con il bersaglio **agganciato**, il comando non sposta la torretta: corregge il punto inseguito, piano. Così si
affina il punto di mira.

**Cappello e mouse servono anche ad altro.** Nella vista sensore (`F6`) o con l'MFD destro ingrandito muovono la
torretta; nella vista dal cockpit girano lo sguardo e premono i tasti, e passano alla torretta solo finché tenete il
**tasto di cambio** (un tasto del joystick, o il destro del mouse). Tastierino e asse analogico sono sempre della
torretta.

### 7.4.2 Il tastierino come pannello della torretta

Un tastierino USB a sinistra della tastiera vi dà tutta la torretta con una mano, senza lasciare la cloche:

| Tasto | Funzione |
|---|---|
| `8` `2` `4` `6` e diagonali `7` `9` `1` `3` | muovere la linea di mira |
| `5` | aggancio: il primo tocco area, il secondo punto, il terzo torna in area; due tocchi in fretta: sgancia (§7.3.2) |
| `+` / `−` | campo più stretto / più largo |
| `Invio` del tastierino | laser acceso o spento (il telemetro non c'è ancora) |
| `0` tenuto | lento |
| `.` | asservire: a riposo, avanti e 20° in basso |
| `/` | canale TV, BL, IR |
| `*` | scatto del fotoregistratore ФКП, come `K`: uno alla pressione, tenuto uno al secondo (*dalla 1.1.0*; capitolo 8, §8.2.1) |

Funziona con num lock acceso o spento. Tutto si può rimappare nel file `data/comandi/comandi.toml`, commentato. Lì si
assegnano anche:
- gli assi del mini-stick di una manetta o della levetta di un mini pad;
- una mappa propria al tastierino USB, se il sistema lo distingue da quello della tastiera.

Per scoprire l'indice di un asse e se il tastierino viene distinto, aprite il banco di prova (F11): la diagnostica lo
mostra. Nella pagina delle opzioni (capitolo 2, §2.10) c'è anche una prova del comando, per regolare zona morta, curva e velocità
guardando la mira che si muove.

**Assistenza «punta qui»**: un clic sull'immagine e la torretta ci va da sola. È comoda, ma non è come si lavorava, e
le statistiche la segneranno. Non c'è ancora per il giocatore: oggi la usa solo il pilota di prova.

## 7.5 Le pagine dell'MFD destro

- **TV**: l'immagine, il reticolo, la finestra d'inseguimento (quadrato sull'area, rombo sul punto, tratteggiata in
  memoria), il brandeggio, il codice e la distanza del laser, la barra del laser, i secondi all'impatto, gli avvisi
  (RCS, MASCHERATA, LIMITE, MEMORIA, LUCE, SOLE).
- **ARMA**: l'arma, la zona di lancio come barra delle distanze, quota e velocità, la salva, quando accendere il laser.
  Per le bombe a guida TV e per la Kh-29T, l'immagine del cercatore dell'arma.
- **LASER**: il codice di ogni bomba (con il codice sbagliato la bomba è cieca), energia, temperatura, il ciclo
  termico, il tempo di designazione che serve e quello che resta. AUTO accende il laser da solo a 12 secondi
  dall'impatto.
- **REG**: il nastro, con i segni automatici. Al rientro è il filmato del debriefing. Dalla 1.1.0 anche il contatore del
  fotoregistratore ФКП e il suo automatico.

**Che cosa c'è nel gioco** (dal nodo 7, 3/11/2026, con le aggiunte segnate per versione; i tasti sono nel capitolo 2, §2.3.1):
- **TV**: l'immagine e i suoi simboli, in più **T-n**, i secondi all'impatto della bomba più vicina a terra (una stima
  balistica, che la guida può correggere di poco). Dal nodo 23 l'inseguimento d'area e di punto, col contrasto (§7.3.2);
  dai nodi 34 e 35 i canali BL e IR (più avanti). Dalla 0.77, dopo AGG. ARMA, l'immagine del cercatore dell'arma (§7.9).
- **ARMA**: la KAB-500L e le baie che ne hanno ancora una. La **zona di lancio** è una barra con le distanze dal bersaglio buone per
  sganciare adesso, sulla rotta: una stima in volo diritto e livellato (capitolo 9, §9.5), e una linea alla distanza dal
  bersaglio designato: da 2000 m, circa da 3,4 a 7,2 km. Più piano di 800 km/h al suolo la barra si stringe con la finestra. Col laser in raffreddamento si stringe a ±50 m attorno
  alla portata balistica. La barra non guarda lo scarto di lato né la torretta: quelli li dice l'HUD, e quando non coincidono vale l'HUD. Sotto, quota (OK dentro i limiti dell'arma), velocità, chi accende il laser, caduta o impatto.
  **BAIA** apre e chiude le baie. Dalla 0.76 la pagina sceglie anche la stazione, la serie e la spoletta (capitolo 9, §9.10);
  dalla 0.77 la KAB-1500L ha la stessa pagina della KAB-500L, e con una guidata TV o una Kh-58 sulla stazione le righe sono
  quelle del cercatore o del radar agganciato, col tasto **AGG** per le TV (§7.9; capitolo 9, §9.13). Dalla 0.79 ci sono anche i modi
  del cannone (capitolo 9, §9.15), dalla 0.81 le righe dei missili aria-aria (capitolo 9, §9.17.7).
- **LASER**: **PRONTO**, **ACCESO** o **RAFFR**; la barra del **ciclo**, piena da freddo, che si svuota designando; **SERVE
  / DISP**, cioè i secondi di designazione che servono (all'impatto, o la caduta prima dello sgancio) contro quelli che
  restano, brillante se non bastano. **AUTO** accende il laser da solo a T−12 s e lo spegne quando le bombe sono cadute;
  spegnere il laser a mano disinserisce AUTO. Dalla 0.77 il codice del laser si cambia con **C−** e **C+**, da K1 a K5, e la
  pagina dice per ogni baia se il codice dell'arma è quello (§7.9); fino alla 0.76 era K2 per tutti. Dal nodo 35 il tasto
  **IR** accende il raffreddamento del termico (più avanti, «Il termico, come funziona oggi»).
- **STAT**: lo stato del mezzo (capitolo 3, §3.6.1): la sagoma e i sistemi, o con **ELE** l'elenco coi valori. Se è guasta, la torretta qui lo dice, e l'immagine sparisce.
- **REG**: il nastro da 20 minuti, che parte con la missione, con la barra e le tacche dei segni, più gli ultimi sei
  segni con l'ora. Sono automatici al passaggio dei punti di rotta, allo sgancio, all'impatto e all'abbattimento; SEGN
  ne aggiunge uno a mano. Questo nastro registra solo i segni; per rivedere il volo c'è il replay (capitolo 15). Il
  registratore si spegne con la leva **REG.** sul pannello REGISTRATORE (`F9`): giù, il nastro si ferma, i segni non si
  scrivono e il debriefing resta senza l'immagine della torretta; finché è giù il tasto REG della pagina non lo riaccende
  (capitolo 2, §2.9).
  *Dalla 1.1.0* (regola `fkp_105`) la pagina tiene anche il **fotoregistratore ФКП** (capitolo 8, §8.2.1): sopra la barra del
  nastro una tacca corta per ogni fotogramma scattato mentre il nastro girava; in fondo la riga **ФКП 642/700 AUT**, i
  fotogrammi rimasti su 700 e il modo (**AUT** con l'automatico, **MANO** senza, **FINITA** a pellicola finita); il tasto **ФКП**
  (il quarto in alto) accende e spegne l'automatico, acceso al decollo. Gli ultimi segni elencati diventano cinque. Le foto si
  vedono solo dopo, nella pagina FOTO del debriefing: in volo la pagina dice quanti fotogrammi restano, non che cosa valgono.

Tutte si possono ingrandire a 2× e a pieno schermo (capitolo 2, §2.2): a pieno schermo ogni pixel della pagina diventa
5×5 (4×4 fino alla 1.10.0), con i tasti ai bordi e l'altro MFD accanto; sulla pagina TV l'immagine è disegnata a 640 × 400, non ingrandita.

![Il sensore a pieno schermo](../../immagini/tela_960/sensore_giorno.png)

**`F6`, il sensore a pieno schermo** (*versione 1.11.0*). L'immagine è 744 × 432 e inquadra gli stessi gradi di prima: più punti, non più campo. Le due colonne ai lati si leggono
soltanto. A sinistra **BRANDEGGIO** (l'aereo di profilo col settore che la torretta copre, da 0° avanti a −160° indietro, e la linea di mira; sotto, la scala di
lato fra −35° e +35°; i due angoli), **IMMAGINE** (canale, campo, che cosa manca all'immagine: luce, contrasto) e **TORRETTA** (libera, area, punto, limite). A destra **LASER** (lo stato e
la barra del calore, sui 40 secondi), **BERSAGLIO** (distanza e tempo all'impatto) e **ARMA** (quella scelta, quante ne restano, quante in volo). Sono i dati che stavano sopra l'immagine e
sulle altre pagine.

*Figure: `tavole/concept/c1_pagina_tv.png`, `c2_pagine.png`, `c4_vista_sensore.png`.*


**Sull'HUD**, senza guardare giù (capitolo 3, §3.5): il quadrato sull'obiettivo o la freccia verso la linea di mira, in basso a destra, fra le righe di stato, distanza, tempo al sorvolo, angoli e stato (AREA, PUNTO, LIMIT, MASCH: dalla 0.80.1 in cinque lettere), il laser coi secondi che restano. Le pagine servono a lavorare sull'immagine; l'HUD, a volare mentre la torretta lavora.

## 7.6 Un attacco, passo per passo

Di notte, mezza Luna, due KAB-500L su una batteria HAWK (`tavole/concept/c3_sequenza.png`). È la sequenza del concept:
oggi la misura col laser e l'autopilota d'attacco non ci sono (il cambio di codice c'è dalla 0.77, §7.9), e al punto 2 la posizione si
corregge col FIX della torretta su una voce della lista (capitolo 3, §3.6.1).

1. **Sei minuti prima**: torretta pronta ma dentro, asservita al bersaglio. Accendete la bassa luminosità perché si
   scaldi.
2. **Al punto iniziale**: fuori per dieci secondi, misura laser su un incrocio noto, la posizione si corregge, dentro.
   Dieci secondi di firma in più valgono qualche centinaio di metri di errore in meno.
3. **A cinquanta secondi**: fuori. Il bersaglio non sarà al centro: l'inerziale sbaglia. Cercatelo confrontando
   l'immagine con la foto del briefing: la strada, la radura, la piazzola.
4. **Campo medio**, inseguimento d'area sulla radura; poi **campo stretto**, inseguimento sul punto: il radar.
   Misurate la distanza.
5. Passate al **termico** per il campo stretto: radar e generatore caldi spiccano anche dove la bassa luminosità non
   ha contrasto. **Autopilota d'attacco**: richiamata a 4 g fino a 20°, baie aperte due secondi e mezzo, sgancio a
   circa 4,6 km. Le bombe volano venti secondi. A 120 m in volo livellato lo sgancio è negato: la bomba cadrebbe
   sotto di voi.
6. **Salita**: niente virata, restate dietro la bomba salendo a 40–45° verso il bersaglio (capitolo 9, §9.5). Il **laser** si accende negli
   ultimi dodici secondi, con il codice giusto.
7. **Impatto**, registrazione, torretta dentro, via bassi.

## 7.7 Quando non funziona

Le immagini sono imperfette come quelle degli apparati veri dell'epoca: grana, aloni, sfocatura, strisce. È voluto.
L'assistenza «immagine pulita», segnata nel debriefing, non c'è ancora.


- **Nubi, foschia, pioggia** fra voi e il bersaglio: niente immagine e niente laser (capitolo 12, §12.1.4).
- **Fumo e polvere** delle esplosioni precedenti: la seconda bomba potrà non vedere il punto. Per la torretta e il suo laser
  non ancora: oggi il fumo si vede, ma non copre niente. Per i cercatori TV delle armi sì, dalla 0.77: oltre il 40% del campo
  non agganciano, e in volo perdono il punto (capitolo 9, §9.13.2).
- **Poco contrasto**: un radar spento di notte si confonde col terreno, l'inseguimento sul punto non tiene.
- **Troppa luce**: un lampo abbaglia la bassa luminosità, e sopra i 100 lux il BL è accecato (`SOLE`). Il Sole basso
  che chiude l'otturatore della TV non c'è ancora.
- **Il crossover**: a certe ore, nel termico, corazza ed erba hanno la stessa temperatura e spicca solo ciò che è
  acceso (più avanti, «Il termico, come funziona oggi»).
- **Vibrazioni**: oltre i 4 g e in turbolenza l'immagine tremerà. Non c'è ancora.
- **Termico esaurito o guasto**: si torna alla bassa luminosità e alla Luna.

## 7.8 La catena d'aggancio e il cursore dell'HUD

*Dalla 0.76 (nodo 76, regola `aggancio_076`; `docs/08_progetto_puntamento_e_cannone.md` §3 e §5.1).* Un solo gesto per tutti i
sensori: marca sul bersaglio, AGGANCIO, distanza dalla sorgente migliore, **ПР** quando si può. Oggi i sensori sono la torretta e la
lista e, dalla 0.77, il localizzatore per i radar che emettono (modo ПРГ, capitolo 9, §9.13.4); dalla 0.78 l'IRST e il casco per
gli aerei, con lo stesso gesto (capitolo 9, §9.14); dalla 0.80 il radar aria-aria (capitolo 9, §9.16.4).

**La traccia.** Ogni sensore dà una traccia con una sorgente, un errore e un'età, in uno di cinque stati. Per la torretta, che non
cambia di una virgola:

| Stato | Torretta |
|---|---|
| **CERCA** | LIBERA, o ASSERV.: guarda dove le si dice, senza aggancio |
| **AGGANCIATO** | AREA o PUNTO (§7.3.2) |
| **MEMORIA** | vista persa: 8 s, poi torna ASSERV. («AGGANCIO PERSO», capitolo 9, §9.11) |
| **PERSO** | dentro o guasta |

**La lista non è una traccia**: una voce ha l'errore di chi l'ha compilata e non ha età. Serve ad asservire un sensore. **Il bersaglio
designato** è uno solo, e ogni arma prende da lì: la torretta agganciata o asservita, oppure una voce o un punto scelto dall'HUD.

**I passaggi** si fanno solo fra sensori dello stesso genere, terra, aria o emettitori («coerente»): dall'HUD alla torretta sì, per un
bersaglio di terra; la torretta in aria no, il radar e il casco a terra no. Sono i limiti veri del dossier 33 §3.4, e restano. Un passaggio
che non si può fare lo dice l'Ekran («TORRETTA: NON VEDE IN ARIA», «IRST: NON VEDE A TERRA», «RADAR: NON COLLEGATO»).

**Il cursore dell'HUD.** In ATT-ZEM (un'arma aria-terra nella stazione scelta, capitolo 9, §9.10), con la vista **frontale** (`F1`), il
tastierino, il cappello e la levetta **muovono il cursore** dell'HUD, un quadrato aperto, invece della torretta: «il comando va dove si
guarda» (concept 02 §4.5). Si guarda l'HUD, salvo quando l'MFD destro mostra l'**immagine TV della torretta fuori**: lì si guarda la
torretta, e i tasti restano suoi, come prima (PROPOSTA DI GIOCO). Per designare dall'HUD a torretta fuori si mette l'MFD destro su
un'altra pagina, per esempio BERS; dopo l'aggancio dall'HUD la pagina torna TV e si rifinisce lì. Il **mouse** sull'immagine della
torretta muove sempre la torretta. Nelle altre viste i tasti tornano alla torretta. Il cursore sta nel campo dell'HUD, ±12° di lato e da +6° a −11,5° (PROPOSTA DI GIOCO); un campo del brandeggio sono 10°. Il vetro dell'HUD, che dalla 0.78.1 è disegnato (capitolo 2, §2.3), finisce 12,4° sotto l'asse: dalla 0.77.1 il cursore si ferma a −11,5°, col suo quadrato tutto dentro il vetro, dove stanno anche i rombi del ПРГ (capitolo 9, §9.13.4). Fino alla 0.77.0 scendeva a −18°, e sotto il vetro non si vedeva più: nei nastri di prima è ancora così (regola `correzioni_0771`). Negli angoli bassi il quadrato finisce sopra le scritte fisse (M e G a sinistra, la manetta a destra), che lo coprono in parte.
In ПРГ (dalla 0.77) il brandeggio muove il cursore anche quando l'MFD destro mostra la pagina TV.
Quando è su un rombo della lista filtrata (o sul bersaglio scelto), entro 2°, si schiarisce; la **FOTO** di quella voce va sull'MFD
destro, ma non toglie la pagina TV se la torretta è agganciata.

**AGGANCIO col cursore su un rombo** (`Keypad 5`, `F4`):
1. **torretta fuori**, il punto nel brandeggio: la torretta si asserve alla voce, con l'errore della lista, ci va alla sua velocità e prova
   l'aggancio, area e poi punto, con le regole di sempre (contrasto, memoria). Se il punto è fuori dal brandeggio, l'Ekran lo dice;
2. **torretta dentro** (o guasta): la voce diventa il designato, con l'errore della lista: «TORRETTA DENTRO: DESIGNATO …». Le bombe libere
   la usano (capitolo 9, §9.10); quando uscirà, la torretta prende il suo posto;
3. senza rombo sotto il cursore, AGGANCIO resta quello della torretta (due tocchi la liberano); a torretta dentro designa il punto del
   terreno sotto il cursore, con un errore di 10 m più l'1% della distanza (STIMA);
4. un bersaglio d'aria va all'IRST, dalla 0.78: in ATT-VOZ il cursore sta sulle tracce dell'IRST e AGGANCIO le aggancia (capitolo 9,
   §9.14.3); dalla 0.80 anche al radar aria-aria (capitolo 9, §9.16.4);
5. in **ПРГ**, col cursore su un rombo del localizzatore, AGGANCIO aggancia quel radar; senza rombo sotto il cursore lascia
   l'aggancio (capitolo 9, §9.13.4).

## 7.9 AGG. ARMA, la pagina TV del cercatore e i codici del laser

*Dalla 0.77 (nodo 77, regola `guidate_077`). Come si usano le armi è nel capitolo 9, §9.13; qui c'è ciò che cambia sulle pagine
della torretta.*

**AGG. ARMA.** Con una Kh-29T o una KAB-500Kr sulla stazione, il terzo tasto della pagina ARMA è **AGG** (l'aiuto dice «AGG.
ARMA») al posto della serie М1–МTUT. **Passa il punto della torretta al cercatore dell'arma**; premuto di nuovo, lo spegne; è
acceso quando il cercatore è agganciato. La torretta deve tenere il punto in PUNTO (per la KAB-500Kr anche in AREA, §7.3.2): se
no il registro scrive «AGG. ARMA: LA TORRETTA NON HA UN PUNTO». Finché cerca, il cercatore prende il punto dalla torretta; una
volta agganciato lo tiene da sé, e segue anche un mezzo in marcia. **A baie aperte la torretta in avanti è mascherata**: il
cercatore prende il punto dalla memoria degli 8 s (§7.3.2). L'ordine è quindi: torretta in PUNTO, AGG, baie aperte.

**La pagina TV del cercatore.** Dopo AGG. ARMA la pagina TV dell'MFD destro mostra **l'immagine del cercatore dell'arma** invece
di quella della torretta, finché non lo si spegne o l'arma parte:

| Dove | Che cosa |
|---|---|
| In alto | il nome dell'arma e il campo: «Kh-29T 2.8°×2.1°» |
| Al centro | la croce aperta, e il **quadrato**: lampeggia mentre aggancia, resta fermo quando è agganciato |
| In basso a sinistra | lo stato: CERCA, AGGANCIA, AGGANCIATO |
| In basso a destra | il motivo per cui non vede, in negativo (capitolo 9, §9.13.2) |
| | `D` in km, la distanza dal punto, e `ПР` |

A baia chiusa lo schermo è scuro; sotto i 50 lux è nero: è ciò che vede il cercatore, non la torretta. Il campo è quello
dell'arma: 2,8° × 2,1° la Kh-29T [A]/[M], 3,2° in diagonale la KAB-500Kr [M].

**La pagina LASER, coi codici.** I primi due tasti, **C−** e **C+**, cambiano il codice del laser fra K1 e K5: C− scende di uno,
C+ sale, e girano in tondo (da K1 a K5 con C−, da K5 a K1 con C+); alla partenza è K2. La pagina si legge dall'alto:

| Riga | Che cosa |
|---|---|
| `CODICE LASER K2` | il codice con cui il laser illumina adesso |
| `B1 KAB-1500L K2 OK` | una riga per ogni baia con un'arma laser: l'arma, il suo codice (scelto al carico), e **OK** se è quello del laser, **NO** se è diverso |
| `NESSUNA ARMA LASER` | se nelle baie non ce n'è |
| stato, CICLO, `SERVE … DISP … S`, AUTO, IR | come prima (§7.5) |

Con **NO** l'arma non vede la macchia, e cade senza guida (capitolo 9, §9.13.3).

## Il canale: TV o bassa luminosità

*Nodo 34, versione 0.34.0.* Il primo tasto della pagina TV passa dalla **TV** al canale **BL**, un intensificatore d'immagine sul modello del Merkuriy (concept 02). Il nome del canale è in alto sull'immagine, con quel che gli manca.

| Canale | Giorno | Notte | Campo |
|---|---|---|---|
| **TV** | piena sopra i 50 lux | **cieca** sotto 1 lux: `LUCE` | i tre campi |
| **BL** | **abbagliato** sopra i 100 lux: `SOLE` | piena con la Luna; `POCA LUCE` e scintille al buio | 7,3° e, stretto, 3,65° |

Il contrasto dell'inseguimento dipende dalla luce: senza abbastanza luce la torretta non aggancia. Con le sole stelle il BL lascia un quarto del contrasto, e aggancia solo da vicino. Il laser va uguale, di giorno e di notte: la macchia non ha bisogno di luce.

Soglie, guadagno e scintille sono stime, tranne i 50 lux delle armi TV (dossier 03) e i campi (concept 02). 

**Il segno sul tubo.** Un lampo nel campo del BL acceca l'immagine per mezzo secondo e lascia un segno chiaro per 15 secondi; un bengala fa un disco bianco e lascia un segno per 6. Il segno resta fermo sullo schermo, non sul terreno: non è là fuori. È solo immagine: non cambia l'inseguimento. Durate stimate.

## Il termico, come funziona oggi

*Nodo 35, versione 0.35.0.* Il canale `IR` si sceglie col primo tasto della pagina TV o con `Keypad /`, in ciclo: TV, BL, IR. Va acceso prima dalla pagina **LASER**, tasto `IR` (`6`).

| Stato sopra l'immagine | Che cosa vuol dire |
|---|---|
| `IR SPENTO` | il raffreddamento è spento |
| `IR RAFFR 4:12` | si raffredda: quanto manca ai 5 minuti |
| `IR SI SCALDA` | hai spento il gas: il freddo si perde, e poi si ricomincia |
| `IR` da solo | pronto |
| `IR CALDO` | oltre i 4 minuti di fila: il rumore cresce e in un minuto copre tutto. Lasciando il canale si raffredda, e bastano 2 minuti |
| `IR RISERVA` | meno di 2 minuti di bombola |
| `IR BOMBOLA VUOTA` | 25 minuti in tutta la sortita, raffreddamento compreso |
| `IR GUASTO` | il 10% se lo tieni acceso per tutta la bombola, di più sotto carico. Non si ripara in volo |

La pagina LASER mostra lo stato, i minuti di gas e l'uso continuo.

**L'immagine** è 96 × 64 punti su 3° × 2°, con le strisce del rivelatore, rumore e guadagno automatico. Non guarda la luce, quindi va uguale di giorno e di notte, e il fumo non la ferma. Vede la temperatura: ogni materiale ha la sua curva del giorno, calcolata col bilancio termico del dossier 07 per il mese e il luogo, e dal nodo 36 col cielo del momento: le nubi tagliano il Sole di giorno e il raffreddamento di notte.

**Che cosa spicca:** generatori (30 K sopra) e radar accesi (15 K), i mezzi in marcia (40 K, stima), quel che brucia, le strade e le città sui campi. **Che cosa no:** terrapieni, bunker, lanciatori e autocarri fermi.

**Il crossover non è scritto da nessuna parte:** viene dalle curve. Il 17 ottobre a Fulda corazza ed erba si incrociano verso l'una di notte e alle 08:40, e per quasi tutta la notte restano a meno di 1 K. Un autocarro fermo, di notte, non si aggancia.

**Aggancio.** Il contrasto è la differenza di temperatura col suolo sotto, su 5 K (stima), meno quel che assorbe l'aria: 0,2 per km (dossier 06). Ci vuole 1 K che arrivi. Al punto caldo bastano 3 righe invece di 6: un oggetto da 6 m si tiene da circa 3,7 km, uno da 10 m da circa 6 km, se è abbastanza caldo.

**Polarità.** Col canale IR il secondo tasto della pagina TV non è il campo, che è uno solo, ma la polarità: `BC` bianco-caldo, `NC` nero-caldo. Cambia solo come lo vedi.

**Il tempo:** una nube ferma anche il termico; con la pioggia il contrasto quasi sparisce (§12.1.4).

**Non c'è ancora:** i guasti parziali e la finestra incrinata.

## Che cosa riconosci, secondo il canale

*Nodo 35.* Il nome compare solo sotto una certa distanza, e la distanza dipende dal canale. Per un carro, preso con 3,5 m di lato:

| Canale | Portata | Da dove viene |
|---|---|---|
| **TV**, ×16, di giorno | 8,4 km | come prima |
| **TV** con poca luce | meno, in proporzione | a 1 lux, zero: non riconosce niente |
| **BL**, campo stretto, Luna piena | 5,9 km | moltiplicatore 0,7 (dossier 07 §5.4) |
| **BL**, campo stretto, stelle | 2,5 km | moltiplicatore 0,3 |
| **BL**, campo stretto, coperto o eclissi | 0,8 km | moltiplicatore 0,1 |
| **BL**, campo largo | la metà | |
| **IR** | 0,8 km | criteri di Johnson: 4 cicli sui suoi 64 punti |

Quindi il termico **trova**, e non dà il nome da lontano: un generatore si aggancia a chilometri, ma per sapere che cos'è bisogna arrivare sotto il chilometro, o passare alla bassa luminosità se c'è luce. La misura che conta è quella dell'oggetto nella lista: un radar grande si riconosce prima di un autocarro.
