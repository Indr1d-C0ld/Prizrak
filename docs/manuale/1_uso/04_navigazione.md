# Capitolo 4 — Navigazione

*Stato: nel gioco il piano di volo e il SAU in rotta (nodi 9 e 11, versioni 0.9.0 e 0.11.0), la carta `F3` (nodo 14),
l'ippodromo (nodo 16), l'avionica che si rompe (nodo 29), il FIX e gli interruttori (nodo 30), radio, Doppler e bussola
(nodo 31), i fari veri (nodi 32 e 33), il vento (nodo 39), il goniometro (nodo 55) e gli esercizi 6 e 7 (nodo 72, versione
0.72.0). Riferimenti:*
- *dossier 02 §6.1 e §6.6, gli apparati sovietici e il FIX su un punto noto;*
- *i dati in `data/danni/prizrak.toml` (sezione `[avionica]`), `data/sensori/fari.toml`, `data/sensori/doppler.toml` e
  `data/sensori/rsbn.toml`;*
- *il codice in `engine/app/avionica.cpp`, `volo_bersagli.cpp` (FIX e fari), `volo_rotta.cpp` (SAU), `volo_mfd.cpp`
  (pagine NAV e RAD).*

*Quanto sbagliasse davvero un inerziale sovietico del 1986 non si è trovato (dossier 02 §6.1, lacuna): tutte le derive di
questo capitolo sono STIME [B].*

Il Prizrak naviga come un Su-24: una piattaforma inerziale, il Doppler che la aiuta, le radio dei fari dalla nostra parte
del confine e l'occhio del pilota sui punti noti. Oltre il confine non ci sono fari amici. Si vola a inerziale e Doppler,
e si corregge quando si può.

## 4.1 Dove crede di essere il calcolatore

Il calcolatore non sa dove siete: sa dove **crede** l'inerziale. La differenza è l'**errore di navigazione**. Tutto
quello che vi guida usa la posizione creduta:

| Che cosa | Usa la posizione creduta |
|---|---|
| Pagina **CART** | l'aereo al centro della carta sta dove crede l'inerziale |
| Carta **`F3`** | la freccia dell'aereo |
| Pagina **NAV** | rilevamento (RIL) e distanza del prossimo punto |
| **HUD** | il cappelletto sul nastro della prua, il triangolo sul terreno, «PR B 12,4» |
| **SAU in ROTTA** | ci va «da dove crede di essere» |
| **Punti di rotta** | un punto è passato quando l'inerziale crede di esservi entro il raggio della missione |

Con 2 km di errore il SAU vi porta 2 km a lato del punto, e il calcolatore lo dà per passato.

**Come ve ne accorgete.** Guardando fuori: il triangolo dell'HUD sta sul terreno dove l'inerziale mette il punto, e se il
punto è un paese o un incrocio che riconoscete, lo vedete spostato. Oppure con le radio (§4.5), che non chiedono niente
all'inerziale. Il gioco ha anche due aiuti che il pilota vero non avrebbe: la cifra **ERR**, in km, in cima alla pagina
AVI (`S`, poi `8`; capitolo 3, §3.6.1), e la **scia** su CART e `F3`, che è disegnata dove siete passati davvero: se la
freccia non sta in fondo alla scia, l'inerziale sbaglia di quanto le separa.

## 4.2 L'inerziale e la sua deriva

Con l'inerziale e il Doppler sani **l'errore resta zero**: il gioco non conta la piccola deriva di un sistema in ordine.
L'errore nasce solo quando qualcosa non va:

| Stato | Deriva | Al minuto |
|---|---|---|
| Inerziale sano, Doppler sano | 0 | 0 |
| Inerziale sano, Doppler spento o guasto | 0,5 m/s | 30 m |
| Inerziale a tratti, o senza allineamento, col Doppler | 1 m/s | 60 m |
| Inerziale a tratti, o senza allineamento, senza Doppler | 3 m/s | 180 m |
| Inerziale fuori uso o spento: a stima, con Doppler e bussola (§4.3) | 5 m/s | 300 m |

L'errore cresce sempre nella stessa direzione, per tutto il volo. Quale direzione dipende dalla sortita: dal punto e
dall'ora di partenza, dal numero della sortita e dalla macchina (*versione 0.72.6*; prima era la stessa in ogni volo). Dopo un'ora a 3 m/s siete a quasi 11 km da dove credete (CALCOLO).

**L'allineamento.** La piattaforma perde l'allineamento in due modi: se resta **5 secondi senza corrente** (generatori
persi, capitolo 3, §3.6.1), o se la **spegnete e riaccendete** dalla pagina AVI. Da lì deriva come una a tratti, e
continua anche quando la corrente torna. Sull'Ekran «INERZIALE IN DERIVA», sulla pagina AVI «DERIVA». In officina non ci
va: per quel volo resta così.

## 4.3 A stima col Doppler

Il Doppler (sul modello del DISS-7, dossier 02 §6.1) misura la velocità sul terreno e la deriva. Fa due cose:
- **aiuta l'inerziale**: senza, anche un inerziale sano comincia a sbagliare;
- **sostituisce l'inerziale** quando questo è fuori uso o spento: con Doppler e bussola il calcolatore va **a stima**, e
  l'errore cresce di 300 m al minuto.

Senza Doppler, o con la bussola fuori uso, non si va neanche a stima: **NAV PERSA**. Una bussola a tratti basta alla
stima, ma la sua lancetta sugli strumenti di riserva (`F7`) se ne va di 0,5° al secondo, fino a 30°.

**Il vento.** Finché il Doppler funziona, la pagina NAV scrive in basso a destra `VENTO 240/12`: da dove viene, in gradi,
e quanto, in m/s. Senza Doppler la riga sparisce. Il SAU in rotta corregge da solo lo scarroccio del vento.

**Il prezzo.** Il Doppler emette verso il basso, e chi ascolta lo può sentire (capitolo 5, §5.6). Spegnerlo dalla pagina
AVI toglie l'emissione e costa 30 m di errore al minuto, con l'inerziale sano.

**Gli stati del calcolatore.** La seconda riga del pannello NAVIGAZIONE sulla console destra (`F9`) dice con che cosa il
calcolatore sa dove siete: **NAV INERZIALE**, **NAV NON ALLINEATA**, **NAV A STIMA**, **NAV PERSA**. La pagina RAD scrive
in alto a destra «A STIMA» o «NAV PERSA».

## 4.4 Il FIX: «sono qui»

Il FIX dice al calcolatore dove siete davvero (dossier 02 §6.6). Si preme dalla pagina **NAV** dell'MFD sinistro
(attivo con `M`; `2`, poi `6`) o col pulsante **FIX** del pannello NAVIGAZIONE (`F9`). La **fonte** si sceglie sulla pagina RAD (§4.5), nel
primo campo: **A VISTA** (quella di partenza), **RSBN**, **ARK**.

| Fonte | Come | Che errore resta | Emette? |
|---|---|---|---|
| A VISTA, con la torretta | torretta fuori e **agganciata** (`Keypad 5`) sull'oggetto, una voce scelta nella lista | quello della lista: fino a 30 m per la confidenza A, 150 per la M, 500 per la B (STIME) | no |
| A VISTA, per sorvolo | senza voce scelta (o con la torretta non agganciata): il prossimo punto di rotta, premendo quando gli siete sopra | quanto il vostro occhio: 3 km prima, 3 km d'errore | no |
| RSBN | il faro sul canale, in vista | circa 0,2° in azimut e 200 m in distanza (STIMA) | **sì** |
| ARK | due rilevamenti su due fari diversi | 1,75° per rilevamento: a 100 km qualche chilometro | no |

**Con la torretta.** È il FIX migliore. Scegliete la voce nella lista (`PageDown`, `PageUp`, o BER sulla pagina TV),
asservite (`Insert`), trovate l'oggetto vero sull'immagine, portateci il reticolo e **agganciate**: asservita non basta,
serve l'aggancio in area o in punto (capitolo 7, §7.3.1 e §7.3.2). Il calcolatore conosce la geometria della linea di
mira, quindi resta solo l'errore della lista. Se inquadrate la cosa sbagliata, sbaglia anche la posizione. I punti
segnati da voi (S1, S2…) e le colonne non valgono. L'asservimento alla lista oggi non risente dell'errore dell'inerziale:
la torretta va dove la lista mette l'oggetto anche con l'inerziale lontano.

**Per sorvolo: attenzione al raggio.** Un punto si dà per passato appena l'inerziale crede di esservi entro il raggio
della missione (2 km di solito), e da lì il «prossimo» è quello dopo. Se l'errore è più piccolo del raggio, quando siete
davvero sopra il punto il calcolatore è già passato al successivo, e il FIX prende quello: oltre 10 km viene rifiutato,
più vicino sbaglia di quanto dista. Premete FIX per sorvolo solo su un punto che la pagina NAV dà ancora come **PUNTO**.

**I limiti.** Una correzione di più di **10 km** il calcolatore la rifiuta (STIMA): «FIX RIFIUTATO: 12,4 KM SONO TROPPI».
Il FIX corregge la posizione, **non guarisce la piattaforma**: un inerziale che deriva riprende subito a derivare.
Non funziona a NAV PERSA («FIX: INERZIALE MUTO») né col calcolatore guasto. Ogni FIX scrive nel registro di quanti metri
ha corretto: «FIX SORVOLO DI 2: CORRETTA DI 420 M».

## 4.5 Le radio di navigazione: RSBN e ARK

Il tasto **RAD** della pagina NAV (`7`) apre le radio. `8` (**CAM**) sposta il cursore fra i campi, `9` e `0` (**+** e
**−**) li cambiano, `7` (**NAV**) torna alla pagina di prima. I campi, in ordine:

1. la **fonte** del FIX;
2. le tre cifre dei **kHz** dell'ARK, da 150 a 1300 kHz (la banda dell'ARK-9: quella dell'ARK-19 non si è trovata);
3. il **canale** dell'RSBN, da 1 a 40;
4. la **scheda dei fari degli altri** (§4.9);
5. il **canale VHF** della R-862, con la sua scheda (capitolo 12, §12.1.5);
6. il **goniometro** (§4.6).

Sotto le righe c'è la **scheda dei fari**, come quella che il pilota si porta dietro: i **quattro più vicini**. Col
cursore sul canale RSBN la scheda mostra gli RSBN, sul campo 4 i fari degli altri, sul canale VHF i canali della radio,
negli altri campi i nostri radiofari. Un faro che tace è scritto `TACE`. Le radio **non chiedono niente all'inerziale**: azimut e distanza sono quelli veri, da confrontare con la carta.

**L'ARK-19** è un radiogoniometro passivo. Sente anche dietro i monti, perché l'onda media gira attorno al rilievo: conta
solo la portata. Sulla sua riga legge l'identificativo del faro e il rilevamento verso il faro, in gradi veri, con un
errore che oscilla lento fino a 1,75° (dossier 02 §6.1: 1,5–2° [M]). Con la pagina RAD aperta il faro si sente in Morse
in cuffia, e una spia sulla riga lo segue per chi gioca senza audio (capitolo 3, §3.6.1). Una radio di radiodiffusione non
ha Morse: la scheda la segna `RAD`. Sulla stessa frequenza risponde il trasmettitore più vicino.

**Il FIX da ARK** vuole **due pressioni**: un rilevamento («FIX ARK: PRIMO RILEVAMENTO, MERSEBURG. ORA UN ALTRO FARO»),
poi risintonizzate su un **altro** faro e premete di nuovo entro **5 minuti**. Il primo rilevamento si riporta col tratto
volato intanto. I due devono incrociarsi di almeno **30°**, o «I DUE FARI SI INCROCIANO TROPPO POCO». In alto a destra
della pagina, `1 RIL` ricorda che il primo è in memoria.

**L'RSBN** dà azimut e distanza dal faro (dossier 02 §6.1), con errori piccoli. Vuole due cose:
- **la linea di vista**, entro 350 km: bassi, il faro non si vede, e la riga scrive `NO VISTA`;
- **trasmettere**: per avere la distanza l'aereo interroga il faro. **Finché RSBN è la fonte scelta, il Prizrak emette**,
  anche senza premere FIX (capitolo 5, §5.6). Rimettete la fonte su A VISTA appena fatto il FIX.

Gli RSBN della scheda sono sei, tutti nella RDT e lontani dal confine; quattro stanno oltre il bordo della carta. Dove si
vedono, a che quota sul loro terreno (CALCOLO con la Terra di raggio 4/3 e il faro a 20 m dal suolo; il rilievo in mezzo
accorcia ancora):

| Quota | Portata in vista |
|---|---|
| 100 m | 60 km |
| 300 m | 90 km |
| 1000 m | 149 km |
| 3000 m | 244 km |
| 6000 m | 338 km |

| RSBN | Canale | Da Fulda | Quota per vederlo da Fulda |
|---|---|---|---|
| Merseburg | 23 | 184 km | circa 1600 m |
| Altenburg | 7 | 205 km | circa 2000 m |
| Zerbst | 17 (di partenza) | 236 km | circa 2800 m |
| Falkenberg | 34 | 272 km | circa 3800 m |
| Holzdorf | 9 | 278 km | circa 4000 m |
| Briest | 36 | 285 km | circa 4200 m |

I radiofari per l'ARK (Merseburg, Köthen, Zerbst, Erfurt, Lipsia e gli altri) sono nella tabella del capitolo 3, §3.6.1, e
tutti in `data/sensori/fari.toml`, ognuno con l'anno della sua fonte. I radiofari esterni (LOM) si sentono fino a
150 km, quelli interni (LMM) fino a 50, i radiofari di rotta fino a 200: portate STIMA [B]. I LMM non sono nella
scheda, ma si sintonizzano. All'avvio l'ARK è su 614 kHz (Merseburg) e l'RSBN sul canale 17 (Zerbst).

**Un faro tace** se cade la torre di controllo del suo aeroporto (capitolo 12, §12.1.2).

## 4.6 Il goniometro

Sulla stessa pagina, l'ultimo campo: **GON**, `OFF`, `RIL` o `COR` (all'avvio `COR`). È un cercatore VHF: dice da dove
viene la voce che sentite sulla R-862, con un errore fino a ±8°, il doppio se la voce è sporca. Non emette. Il rilevamento
compare sulla riga GON e sull'HUD. Non è una fonte del FIX: serve a capire dove stanno un controllore o un altro aereo. I
dettagli sono al capitolo 12, §12.1.5.

## 4.7 Le carte

| Carta | Dove | Per navigare |
|---|---|---|
| **`F3`**, carta di controllo | a tutto schermo | tutto il teatro, la rotta a matita rossa, la scia, i segni a matita, ×1–×32 con la rotella. La freccia sta dove crede l'inerziale (capitolo 6, §6.7) |
| **CART** | MFD sinistro, `1` | la carta in fosforo col nord in alto, da 10 a 80 km (`8` e `9`), centrata sull'aereo creduto. A NAV PERSA scrive solo «NAV PERSA» (capitolo 2, §2.3.1) |
| **PIAN** | MFD sinistro, `3` | la carta di tutto il tragitto, dove si cambia il piano; di nuovo `3`, l'elenco delle ore previste e vere (capitolo 12, §12.4) |
| **NAV** | MFD sinistro, `2` | prua, velocità (VS), il prossimo punto col suo numero, rilevamento e distanza, il tempo per arrivarci, l'ora stimata, quella prevista e lo scarto (brillante oltre i 30 s) |

Di notte la `F3` è carta, e non si legge senza la lampada rossa (`J`, capitolo 12, §12.1.3).

## 4.8 I punti di rotta e il SAU

**I punti.** La rotta dell'ordine si cambia nel briefing e in volo (capitolo 12, §12.3.1 e §12.4): al massimo 24 punti;
il bersaglio, l'uscita e i punti già passati non si toccano. Un punto è passato quando l'inerziale crede di esservi entro
il **raggio della missione**: 2 km in tutte le missioni, 1,5 o 2,5 km in qualche esercizio. Passato non vuol dire
sorvolato. Il pannello NAVIGAZIONE (`F9`) ha **PR-** e **PR+** per scegliere un punto, come SEL sulla pagina PIAN, e
**CORR**, che apre la pagina NAV.

**Il SAU.** Qui solo quel che serve a navigare: il resto è al capitolo 3, §3.4.

| Modo | Tasto (pagina SAU, `5`) | Per la navigazione |
|---|---|---|
| **ROT** | `6` | segue i punti in ordine, alla quota impostata, **dalla posizione creduta**. Un punto dentro il cerchio di virata lo prende tirando dritto e tornando. Vicino al limite della zona si gira prima verso il centro del teatro |
| **CIR** | `7` | gira attorno al punto agganciato dalla torretta, o al punto scelto sulla PIAN, o al prossimo: col raggio di adesso, fra 1 e 20 km |
| **IPP** | `7` di nuovo | l'ippodromo sullo stesso punto, con la gamba d'andata sulla rotta che vi portava lì |
| **QUO** | `8` | quota e ali livellate: non segue niente |

Con l'inerziale muto (NAV PERSA) o col calcolatore guasto, ROT e CIR si spengono e l'ippodromo con loro: resta QUO. Il
cerchio e l'ippodromo, oggi, girano sulle coordinate vere del punto, senza l'errore dell'inerziale.

**Il modo del calcolatore** (0.72.4). Il selettore **NAV / ATT / RIT** sul pannello NAVIGAZIONE (`F9`) dice verso dove
guida il calcolatore. In **NAV**, quello di partenza, e in **ATT** al prossimo punto: l'attacco sull'HUD lo decide il
sistema d'arma, non questo selettore. In **RIT** alla **Sosna**, dalla posizione creduta come ogni altro punto: la
stanghetta sul nastro della prua e il triangolo sull'HUD, la prima riga del pannello («PR RIT»), le pagine NAV e SAU
(«VERSO LA BASE») e il SAU in ROTTA, che cambia meta da solo. A 3 km dalla base il SAU passa in CIR e ci gira attorno, a
3 km (PROPOSTA DI GIOCO): l'atterraggio è vostro (capitolo 3). Il piano resta dov'era: tornati in NAV, si riprende dal
prossimo punto, e i punti si passano solo arrivandoci. In un teatro senza la Sosna RIT lo dice e guida come NAV.

## 4.9 In guerra: fari che tacciono e fari che mentono

**I nostri** fari, nella RDT, restano sinceri. Tacciono solo se un attacco abbatte la torre del loro aeroporto.

**I fari degli altri** (campo 4 della pagina RAD) sono le radio di Weiskirchen, Hoher Meißner e Dillberg e i radiofari
della RFT del 1958/59 (capitolo 3, §3.6.1). Un ARK li punta come i nostri. In pace sono accesi e sinceri. Quando il
teatro è in **guerra aperta** (capitolo 12, §12.1.1), sortita per sortita ognuno ha il **40%** di probabilità di tacere e
il **20%** di **mentire**: un ripetitore sposta l'ago di **20–40°**, da una parte o dall'altra (STIME [B]; non si è
trovato che cosa avrebbe fatto la RFT nel 1986).

Un faro che mente:
- ripete lo **stesso identificativo** in Morse: dal suono non lo riconoscete;
- dà un FIX da ARK sbagliato di molto: a 100 km, 20° sono più di 30 km di lato (CALCOLO). Se la correzione supera i 10 km, il
  calcolatore la rifiuta: è un indizio;
- si scopre **confrontando**: tre fari, tre rette; o un faro con la carta e con un punto che vedete.

La regola, in guerra, oltre il confine: navigate a inerziale e Doppler, e correggete con la torretta su un punto noto.
Il FIX da torretta non chiede niente a nessuno e non emette.

## 4.10 I guasti che toccano la navigazione

| Guasto | Che cosa succede | Che cosa fate |
|---|---|---|
| **Inerziale a tratti** | deriva di 60 m al minuto col Doppler, 180 senza; continua a funzionare | FIX più spesso |
| **Inerziale fuori uso** | a stima: 300 m al minuto | FIX; tenete acceso il Doppler |
| **Allineamento perso** (5 s senza corrente, o spento e riacceso) | come a tratti, per tutto il volo | come sopra |
| **Doppler a tratti o fuori uso** | l'inerziale sano deriva di 30 m al minuto quando il Doppler tace; senza inerziale, NAV PERSA | FIX; niente più vento sulla pagina NAV |
| **Bussola fuori uso** | senza inerziale, niente stima: NAV PERSA | — |
| **Calcolatore guasto** | niente FIX, niente SAU in rotta o in cerchio, niente asservimento della torretta | a mano, sulla carta |
| **RSBN o ARK** | a tratti tacciono a sprazzi; fuori uso «MUTO» sulla loro riga, e niente FIX da quella fonte | l'altra fonte, o a vista |
| **MFD sinistro** | schermo nero: niente CART, NAV, PIAN, né radio | FIX e scelta dei punti dal pannello `F9`; la `F3` resta |
| **A batteria** | tutti gli apparati tacciono; dopo 5 s l'inerziale perde l'allineamento | rimettete i generatori (capitolo 3, §3.6.1) |

**NAV PERSA** vuol dire che il calcolatore non sa più dove siete: la pagina CART lo scrive al posto della carta, il FIX
non si fa, e ROT e CIR si spengono. Tornati il Doppler o l'inerziale, si riparte da dove era rimasto l'errore: un FIX lo
azzera. Tutti i tempi e le derive sono STIME [B], in `data/danni/prizrak.toml`.

**Per esercitarsi:** l'esercizio 6, «Navigazione e FIX», e il 7, «Il radiofaro» (capitolo 13, §13.4).

## 4.11 Che cosa non c'è ancora

- **La deriva di un inerziale sano col Doppler**: è zero. Senza un guasto, un allineamento perso o il Doppler spento,
  l'errore non nasce.
- **Alcune viste non sentono ancora l'errore**: sulla pagina PIAN l'aereo sta dove è davvero; la prima riga del pannello
  NAVIGAZIONE (`F9`) e il tempo per arrivare della pagina NAV contano la distanza vera; CIR e IPP girano sul punto vero;
  l'asservimento della torretta alla lista va dove la lista dice, senza passare dall'inerziale.
- **VS** sulla pagina NAV non conta il vento: è la velocità sull'aria.
- **Il FIX da radar**, che il dossier 02 §6.6 elenca: il Prizrak non ha un radar di mappatura che lo faccia (la pagina MET
  in ZEMLIA mostra il suolo, ma non corregge niente).
- **I fari NATO del 1986** e l'anno preciso di quelli della RDT; due trasmettitori sulla stessa frequenza che confondono
  l'ago; il Morse cirillico.
- **Il riallineamento in volo** della piattaforma: il FIX corregge la posizione, la deriva resta.
- **La navigazione iperbolica a lungo raggio** (A-720 «Skip-2» del Su-24M, dossier 02 §6.1) e il datalink da terra.
