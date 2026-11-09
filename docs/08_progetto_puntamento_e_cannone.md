# Progetto: puntamento, aggancio e cannone

*Dell'8/11/2026, sessione A5 del programma armi (`07_progetto_armi_e_balistica.md` §6). I dati sono nel dossier 33; le decisioni
per l'utente stanno al §10. Quando dico STIMA o PROPOSTA DI GIOCO è una scelta di progetto e non un fatto. Vale la regola: **i limiti
reali sono la base, e solo l'utente li allarga**. Questo progetto non tocca il piano 07: le modifiche ai nodi le fa l'orchestratore,
dopo l'approvazione.*

## 1. Che cosa vogliamo

La richiesta dell'utente dell'8/11/2026: progettare tutto il sottosistema di **aggancio e puntamento** del Prizrak, e l'uso del
**cannone**, col munizionamento, le caratteristiche tecniche e lo **sportello** dietro cui scompare. Si aggiunge la richiesta del
4/11/2026 del **targeting via HUD**: riquadro di bersaglio e aggancio, torretta che si aggancia se è fuori e il bersaglio è coerente,
cioè di terra; scelta fra ciò che il computer di bordo conosce, con filtro per tipo e foto sull'MFD.

Si aggiunge, su richiesta dell'orchestratore dell'8/11/2026, il posto delle **guidate aria-superficie** (Kh-25ML, Kh-29L/T, Kh-58,
Kh-25MP, KAB-500Kr, KAB-1500) dentro la stessa catena: aggancio TV prima del lancio, designazione laser, memoria dell'antiradar (§3.7,
nodo 77).

Tre principi, presi dalle cabine sovietiche (dossier 33 §1):

- **Un solo gesto per tutti i sensori.** Marca sul bersaglio, AGGANCIO, distanza dalla sorgente migliore, **ПР** quando si può. Il
  pilota impara una volta e vale per torretta, IRST, casco, radar e cercatori.
- **Ogni sensore sa solo quello che può sapere** (06 §1): una traccia ha una sorgente, un errore e un'età. La lista del briefing non
  è una traccia.
- **Ogni modo ha un prezzo leggibile.** Che cosa emette, che cosa apre, che cosa si vede, sta scritto in cabina (HUD, pagina RCS) e
  nel debriefing. Il Prizrak vive di non farsi sentire.

## 2. Da dove si parte

Letto nel codice l'8/11/2026, alla 0.72.6:

| Che cosa | Dove | Stato |
|---|---|---|
| Torretta «Sova» | `nucleo/torretta.*`, `nucleo/brandeggio.*` | brandeggio coi limiti della Kaira, tre campi, servo con massa |
| Inseguimento | `app/volo_bersagli.cpp` | `Insegue` area e punto, contrasto, memoria 8 s, identificazione da Johnson e dalla lista |
| Lista dei bersagli | `lista_bersagli`, pagina BERS, FOTO | elementi della difesa, catalogo, colonne, punti segnati; filtri per tipo; errore per confidenza |
| HUD | `app/volo_hud.cpp` | modi NAV e ATT; quadrato sulla linea di mira; rombi dei sei più vicini col filtro; rombo aperto sullo scelto; indice di sgancio della KAB-500L |
| Pagina ARMA | `volo_mfd.cpp` | c'è; SAL e AGG «non ancora» |
| Armi | `nucleo/armi.*` | KAB-500L e MIM-23B; il nodo 73 porta la balistica comune e i proietti |
| Sportello | `sportello_modo_`, `sportello_`, `B_SPORTELLO`, configurazione `sportello_cannone` della firma | CHIUSO, AUTO, APERTO; AUTO resta chiuso; firma ×4 di fronte e da sopra |
| Emissioni | `VoloProva::emette`, `DifesaAerea` (`Ascoltatore`, `DatiRelyef`), Beryoza (`Contatto::aggancio`) | radioaltimetro, Doppler, Relyef, radar meteo, RSBN; chi ascolta lo scrive nel debriefing |
| Sensori aria-aria | — | **nessuno**: niente radar aria-aria, IRST (comando «non collegato»), casco, firma IR degli aerei |
| Tasti | `data/comandi/comandi.toml` | **tutte le lettere sono occupate**; liberi `Left Ctrl`, `Left Alt`, `Right Alt`, `` ` ``, `\`, `/` e le combinazioni |
| Nastro | `replay.cpp` | bit 0–52 usati; 53–63 liberi; il nodo 75 fa il formato nuovo (carico e interfaccia) |

## 3. La catena d'aggancio

### 3.1 I sensori

| Sensore | Che cosa trova | Genere | Distanza | Emette | Base vera | Quando arriva |
|---|---|---|---|---|---|---|
| **Torretta «Sova»** | punti e oggetti a terra | terra | laser fino a 8 km | solo il laser | Kaira-24 | c'è |
| **IRST** | aerei con firma IR; a terra solo la distanza laser | aria | laser 0,3–3 km in aria, 0,3–5 km a terra | solo il laser | OLS-27, KOLS (33 §3.2) | nodo 78 (§8) |
| **Casco** | nessuno: dà una direzione | aria | — | no | «Щель-3УМ» (33 §3.4) | nodo 78 |
| **Radar aria-aria** | aerei | aria | sì | **sì** | N010, N019 (33 §3.1) | nodo 80 |
| **Localizzatore** | radar a terra accesi | emettitore | no (solo direzione) | no | Fantasmagoriya (33 §2.6) | nodo 77 |
| **Cercatori delle armi** | IR, TV, laser, antiradar | secondo l'arma | — | no (tranne i semiattivi) | 29, 33 §2.5, §3.5 | aria-terra 77, aria-aria 81 |
| **Occhi del pilota** | ciò che si vede fuori | tutti | stima | no | — | c'è, nella resa; nessuna traccia |

### 3.2 La traccia

Un solo tipo per tutti i sensori, nella simulazione e quindi sul nastro come stato derivato (PROPOSTA DI GIOCO):

```
Traccia
  id, sorgente (torretta, irst, radar, localizzatore, lista, cercatore)
  genere: terra | aria | emettitore
  posizione stimata (x, y, z) e velocità stimata; errore (m) e direzione sola se manca la distanza
  distanza: misurata (laser, radar), stimata (quota e beccheggio, base del bersaglio), assente
  qualità 0–1; età (s dall'ultima misura)
  stato: CERCA | INSEGUE | AGGANCIATO | MEMORIA | PERSO
  oggetto vero (se il sensore lo vede davvero; mai mostrato al pilota)
```

**La lista non è una traccia.** Una voce della lista (catalogo, intelligence, punti segnati) ha un errore fisso e non ha età: serve
ad asservire un sensore, come oggi `asservi_a_scelto`. Solo un sensore crea una traccia.

### 3.3 Gli stati

| Stato | Che cosa vuol dire | Torretta (oggi) | IRST | Radar |
|---|---|---|---|---|
| **CERCA** | il sensore guarda dove gli si dice | LIBERA, ASSERV. | scansione del settore, ВС, ОПТ | scoperta (ОБЗ) |
| **INSEGUE** | vede qualcosa e lo segue senza impegnarsi | — | tracce nella scansione | inseguimento durante la scansione (СНП), fino a 10 |
| **AGGANCIATO** | un bersaglio solo, misurato di continuo | AREA, PUNTO | inseguimento con laser | inseguimento continuo (РНП) |
| **MEMORIA** | vista persa, si stima | MEMORIA 8 s | 2–4 s (STIMA) | 2–4 s (STIMA) |
| **PERSO** | finita la memoria | torna ASSERV. | torna CERCA | torna ОБЗ |

Il nome AGGANCIO resta per l'azione del pilota (захват): per la torretta è area e poi punto, come oggi.

### 3.4 La qualità

La qualità scende con: distanza oltre la portata del sensore, poca luce o contrasto (torretta), nubi, pioggia e Sole nel campo (IRST),
notch e clutter (radar), velocità angolare oltre il limite del sensore, mascheramento (baie aperte, ventre, terreno). Sotto una soglia
il sensore passa a MEMORIA. È lo stesso schema del contrasto della torretta di oggi (`CONTRASTO_MIN`, `CONTRASTO_PERSO`), esteso.
Numeri: dai dossier 02, 06, 07 e 33; quelli che mancano sono STIMA e si tarano con le prove.

### 3.5 Il bersaglio designato e i passaggi fra sensori

C'è **un solo bersaglio designato** per volta (come la «метка цели» sovietica). Ogni arma prende da lì. I passaggi sono possibili
solo fra sensori **dello stesso genere** («coerente», nelle parole dell'utente), dentro il campo di chi riceve, e costano tempo:

| Da | A | Quando | Tempo (STIMA) |
|---|---|---|---|
| HUD (cursore, §5.1) | torretta | bersaglio di terra; torretta fuori e il punto nel brandeggio | la torretta ci va alla sua velocità; poi l'aggancio area e punto come oggi |
| HUD | IRST, radar | bersaglio d'aria | come in ОПТ: 2,5° attorno al cursore |
| Casco | IRST, radar, cercatore IR | bersaglio d'aria nel campo del casco | IRST e radar 0,5–1 s; il cercatore subito (33 §3.3) |
| IRST | radar | per avere la distanza lontano | 0,5 s; da qui si emette |
| Radar | IRST | per smettere di emettere | 0,5–1 s, se l'IRST lo vede |
| Torretta | cercatore TV (Kh-29T, KAB-500Kr) | prima del lancio | il cercatore aggancia se luce e contrasto bastano (33 §2.5) |
| Torretta | cercatore laser (Kh-25ML, Kh-29L) | laser acceso, prima del lancio | — |
| Localizzatore | Kh-58, Kh-25MP | ±30°, prima del lancio | — |

Non si passa: torretta → aria, casco → terra, radar → terra. Sono limiti veri (33 §3.4) e restano.

### 3.6 Le liste

- **Terra**: la lista di oggi, invariata, con i suoi filtri (SAM, RADAR, BASI, AEROPORTI, CENTRALI, COLONNE, SEGNATI).
- **Aria** (nuova, nodo 78): le tracce di IRST e radar, più quelle che arrivano da terra in ricezione (Lazur'/Biryuza, 02 §6.3), che
  non emettono. Filtri: TUTTI, CACCIA, GRANDI (AWACS, rifornitori, ricognitori), ELICOTTERI, SCONOSCIUTI. Il tipo si sa solo quando
  si è identificato (IFF, occhio, IRST da vicino): fino ad allora è «ignoto».
- **Emettitori** (nodo 77): ciò che sente il localizzatore, coi tipi della sua libreria.

### 3.7 Le guidate aria-superficie nella catena

Aggiunta dell'8/11/2026, su richiesta dell'orchestratore: il piano 07 non aveva un nodo per queste armi (riga provvisoria «77b»). Qui
c'è come si usano e come si comportano nel gioco, al livello del 07 §2; le armi, le date e i numeri sono nel dossier 29 §5 e nel 33
§2.4–2.6. Il nodo è il **77** (§8). Ogni arma segue lo stesso gesto delle altre: bersaglio designato, aggancio, **ПР**, lancio.

Il lotto (21 §10.1) e come guida ognuna:

| Famiglia | Armi | Aggancio | Dopo il lancio | Emette |
|---|---|---|---|---|
| **TV** | Kh-29T, KAB-500Kr | **prima del lancio**, sull'immagine del cercatore | da sola («lancia e dimentica») | no |
| **Laser, bomba** | KAB-500L (c'è), KAB-1500L (-F, -Pr) | **durante la caduta**, sulla macchia | segue la macchia | no (il laser è della torretta) |
| **Laser, missile** | Kh-25ML, Kh-29L | **prima del lancio**, laser acceso | segue la macchia | no |
| **Antiradar** | Kh-58, Kh-25MP, Kh-27PS; Kh-31P solo dal 1988 | **prima del lancio**, dal localizzatore | segue il radar; se tace, la **memoria** | no |
| **A comando** | Kh-25MR, Kh-23, Kh-23M | nessuno: il pilota guida | il pilota tiene il tracciante sul bersaglio | **sì**, per tutto il volo |
| **TV a comando** | KAB-1500TK | — | collegamento per tutta la caduta | **sì** |

#### 3.7.1 Aggancio TV prima del lancio (Kh-29T, KAB-500Kr)

La sequenza vera della Kaira (33 §2.1) con la torretta del Prizrak:
1. la torretta trova il bersaglio e lo aggancia in PUNTO (la KAB-500Kr, a correlazione, accetta anche l'AREA su una scena contrastata);
2. sulla pagina ARMA, **AGG. ARMA** passa il punto al cercatore: la pagina TV mostra l'**immagine del cercatore**, col suo campo
   (Kh-29T 2,1°×2,8° in inseguimento; KAB-500Kr 3,2° in diagonale) e la sua marca;
3. il cercatore aggancia se: luce ≥ **50 lux**, contrasto ≥ 0,2 (0,15 per la Kr), bersaglio dentro i limiti del cardano (Kr ±40° in
   rotta, +35…−57° in beccheggio), distanza entro la portata d'aggancio (Kh-29T 3–12 km di lancio; Kr fino a 15–17 km con 10 km di
   visibilità), nessuna nube sulla linea (29 §5.1, §5.4);
4. **ПР** quando l'arma è agganciata e i limiti di sgancio della baia vanno bene (29 §13.5); lancio o sgancio.

**Il cercatore in baia non vede.** Un cercatore TV degli anni '80 aggancia solo prima del lancio, e dentro una baia chiusa non vede
niente: le porte vanno aperte **prima** dell'aggancio dell'arma, e restano aperte finché il cercatore non ha preso il bersaglio
(PROPOSTA, decisione 13). Il cercatore vede solo dentro l'apertura della baia: un cono verso il basso e in avanti (STIMA: ±25° attorno
a 45° sotto l'orizzonte, da misurare sulla geometria della baia nel nodo). L'aggancio prende 1–2 s (STIMA, 33 §6). Così una Kh-29T costa
2,5 s d'apertura, 1–2 s d'aggancio, l'espulsione, 2,5 s di chiusura: **circa 7 s di baia aperta** (STIMA), contro i circa 6 s di una
KAB-500L. Il lancio a cercatore non agganciato (aggancio dopo il lancio) non esisteva nel 1983–89: resta fuori, salvo che l'utente lo
voglia come invenzione dichiarata.

Dopo il lancio il cercatore va da solo. Perde il bersaglio se il fumo, la polvere o una nube coprono più del 40% del campo (Kr, 29 §5.1)
o se la luce cala sotto la soglia: allora l'arma va dritta sull'ultima direzione. La KAB-500Kr è **cieca negli ultimi 100 m** [M]: lì
cade senza correzioni. La Kh-29T dopo 0,8 s fa la sua salita programmata [A]/[M]. **Di notte non vanno** [M]: con la BL o il termico
della torretta si trova il bersaglio, ma il cercatore dell'arma non lo vede, e non c'è modo di aggirarlo.

#### 3.7.2 Designazione laser

- **Codici.** Cinque cadenze (33 §2.4). Il codice si sceglie per arma a terra (schermata del carico) e il laser in volo (pagina LASER,
  C− e C+, oggi «non ancora»). Codice sbagliato: l'arma non vede la macchia (concept 02 §6). Di serie lo stesso codice per tutte.
- **Bombe** (KAB-500L, KAB-1500L): come oggi la KAB-500L. Il nodo porta la KAB-1500L con la stessa guida, la sua finestra misurata e
  il suo ingombro (una per baia principale).
- **Missili** (Kh-25ML, Kh-29L): **aggancio prima del lancio, laser acceso** [M]. Il missile deve vedere la macchia dalla baia: porte
  aperte, Kh-29L sull'eiettore AKU-58 (vero), la Kh-25ML no: è fuori dalle baie per decisione dell'8/11, perché il trapezio a rotaia sarebbe stato una FINZIONE (29 §5.7), cercatore nel suo campo di
  2° e dentro i 30° dell'angolo massimo [A]. **ПР** quando il cercatore ha la macchia. Poi il laser resta acceso fino all'impatto:
  la torretta deve tenere il punto dentro i ±35° e il ciclo di 40 s (c'è). Una Kh-25ML a 10 km vola circa 20 s (29 §5.2): si attacca
  diritti o in leggera picchiata, non in uscita.
- **Fumo, polvere, nubi, foschia** fermano il raggio come oggi.
- **Che cosa sente la NATO**: niente nel 1986 (33 §4.1). Si vede il lancio del missile (fiamma, fumo) e l'esplosione.

#### 3.7.3 Antiradar e la sua memoria

- **Il localizzatore** (FINZIONE già prevista, sul modello della Fantasmagoriya, 02 §7, 29 §5.5): ricevitore interno, passivo, che sente
  i radar accesi davanti entro **±30°** dall'asse [B] (DCS) e coerente col cercatore della Kh-58 [M]. Le **due sottobande** si scelgono
  a terra (02 §7). Il comando LOCALIZZ. del pannello, oggi scollegato, lo accende. Errore di direzione 2–3° (STIMA, 02 §7).
- **In cabina** (modo ПРГ, 33 §2.3): sull'HUD un rombo per ogni radar sentito, col tipo della libreria se lo riconosce (la stessa
  libreria della Beryoza, con i suoi errori); il cursore HUD lo sceglie, AGGANCIO; sulla scala della distanza la massima di lancio
  (Kh-58: 40 km da 200 m, 70 km da 5 km [M]); **ПР**; lancio. La distanza si stima: il localizzatore non la misura (STIMA dal rilievo
  successivo e dalla lista dei bersagli, se il radar è una voce nota).
- **La testa dell'arma si sceglie a terra**: per la Kh-25MP la 1VP o la 2VP, per la Kh-58 le bande del PRGS-58 (29 §5.2, §5.5). Una testa
  che non copre la banda del radar non aggancia: **niente ПР**. È una scelta di carico (nodo 75), come il codice laser.
- **La memoria.** Se il radar bersaglio si spegne **dopo il lancio**, l'arma vola verso l'ultima posizione stimata:
  - Kh-58: memoria fino a **15 s** [M]/[A]; poi va sull'ultimo punto, con un errore che cresce col tempo passato al buio (STIMA:
    2–3° di direzione più 1% della distanza volata);
  - Kh-25MP con la 2VP: memoria breve (non dichiarata; STIMA 3–5 s); con la 1VP **riaggancia un altro radar della stessa postazione**
    se ce n'è uno acceso nel suo campo [M] (29 §1, riga 5);
  - se il radar si riaccende entro la memoria, l'arma lo riprende.
- **Prima del lancio** un radar che tace sparisce dal localizzatore: l'aggancio si perde e ПР si spegne. Non si lancia su coordinate.
- **La catena NATO**: chi viene ascoltato e poi vede un missile in arrivo può spegnere il radar (controllo delle emissioni). È IA del
  nodo 82; il nodo 77 dà solo il gancio (`DifesaAerea` accende e spegne i suoi radar, e la memoria lo legge).
- **Che cosa si vede**: la Kh-58 sale prima della picchiata (29 §5.5): **la vedono i radar**, ed è un'eco nuova che arriva dalla
  direzione del Prizrak. È una prova (§6.2).

#### 3.7.4 Armi a comando

Kh-25MR, Kh-23 e Kh-23M sono nel lotto (21 §10.1) ma **emettono per tutto il volo**, e il pilota deve vedere il bersaglio e il tracciante
fino all'impatto [A] (29 §5.3). In cabina: dopo il lancio il comando di brandeggio (o la cloche, come sul vero [M]) sposta il tracciante
verso il bersaglio sull'HUD; l'aereo deve tenere il bersaglio davanti. Il canale di comando è un emettitore in più per gli ascoltatori,
come il Relyef. Di notte serve un bersaglio visibile. Decisione 14: tenerle nel nodo o rimandarle.

La **KAB-1500TK** chiede un collegamento interno inventato che emette (29 §5.1): resta la decisione del 29 §15, punto 2.

## 4. Il cannone

### 4.1 I modi di tiro, riconciliati

La scelta dell'utente del 6/11 (raffica di circa 15 colpi, dieci raffiche, fino a 150 tenendo premuto, acqua e canna) e i tre modi
veri del MiG-29 (automatico fino a 3/4, interrotta a 25, addestramento a 7; almeno 3 s fra due raffiche) si tengono insieme così.
Proposta raccomandata (decisioni 2 e 3 del §10):

| Selettore (pagina ARMA e pannello) | Che cosa fa | Natura |
|---|---|---|
| **ОТСЕЧКА** (interrotta), di serie | **15 colpi** a pressione, circa 0,6 s; poi almeno **3 s** prima della prossima | 15: scelta del 6/11, dentro la raffica corta raccomandata dai costruttori (7–15, [M]); il MiG-29 tagliava a 25 [M]. I 3 s sono veri [M] |
| **АВТ** (automatico) | spara finché si tiene premuto, fino a **3/4 della dotazione** (112 colpi); per il resto si ripreme. Il sistema di tiro **sospende il fuoco da solo** quando la canna è troppo calda | 3/4 e le pause: veri [M] (33 §5.1, §5.3). Le soglie: STIMA |
| **УЧЕБ.** (addestramento) | 7 colpi | vero [M]; utile all'addestramento |

Con i 150 colpi: dieci raffiche in ОТСЕЧКА, come voleva l'utente.

### 4.2 Calore, acqua, usura

Il modello del 29 §3.3, preciso (tutto STIMA dove non detto):

- **Indice della canna** C: +1 a colpo; scende di 4 al secondo finché c'è acqua, di 1 al secondo senza. L'**acqua** (0,7 l, [M]) si
  consuma quando C supera 15: con il tiro normale basta per tutta la dotazione, come dicono i progettisti [M].
- **Pausa automatica**: con C > 40 il sistema di tiro sospende il fuoco per 2–4 s anche col pulsante premuto (vero il principio [M],
  soglia e durata STIMA). Sull'HUD lampeggia «ПАУЗА».
- **Autoaccensione**: con C > 60 c'è una probabilità, dal seme, che il colpo in camera esploda nei 40 s seguenti, anche a tiro finito
  (vero il fatto, giugno 1986 [M]). Danno: sportello e struttura della spalla sinistra, a volte il motore sinistro (dossier 27).
- **Usura della canna**: conta i colpi tirati sopra C = 35. Una canna «usata» allarga la dispersione; una dotazione intera d'un fiato
  la deforma (vero [M]). Nella carriera la canna si cambia a terra.
- **Vibrazioni**: ogni raffica oltre 25 colpi ha una piccola probabilità di mettere «a tratti» un apparato dell'avionica (vero il
  fatto nei primi MiG-29 [M]; probabilità STIMA, 1% per raffica lunga).

### 4.3 Munizioni e nastri, scelti al decollo

Nella schermata del carico del nodo 75, il cannone ha la sua riga: quanti colpi (0, 50, 100, 150; meno colpi, meno massa) e il
**nastro**:

| Nastro | Sequenza | Per che cosa | Natura |
|---|---|---|---|
| **MISTO**, di serie | OFZ, OFZ, BR | tutto; **nessun tracciante** | PROPOSTA del 29 §3.2, sul modello del GSh-6-30A [M] |
| **ALTO ESPLOSIVO** | OFZ | aerei, elicotteri, mezzi leggeri | PROPOSTA |
| **PERFORANTE** | BR, AP-T | mezzi corazzati leggeri, strutture | PROPOSTA |
| **CON TRACCIANTI** | OFZ, OFZT, BR | chi vuole vedere la raffica e accetta che la vedano | come l'esempio di Koll [M] |

Il tracciante dura 1,5–4 s [A]: di notte si vede da lontano, ed è una prova. Ogni colpo ha la sua massa; quel che resta nella cassetta
si conta per il baricentro (la cassetta è davanti, sul MiG-29 [M]: per il Prizrak la posizione è STIMA del modello).

### 4.4 La mira

Sorgenti di distanza, in ordine, scelte da sole come sulla SUV-29 (33 §5.5); quella in uso è scritta sull'HUD:

| Sorgente | Quando c'è | Precisione (STIMA dove non detto) |
|---|---|---|
| **Radar** in aggancio | radar acceso e agganciato (nodo 80) | ±10 m |
| **Laser dell'IRST** | traccia IRST agganciata, 0,3–3 km in aria, 0,3–5 km a terra (33 §3.2) | ±10 m [M] |
| **Laser della torretta** | torretta fuori e sul punto, a terra | ±7 m a 8 km [M] |
| **Quota e beccheggio** | contro terra, col radioaltimetro acceso (emette); terreno piano | ±10–20% |
| **Base del bersaglio** | aria, in coda: l'apertura alare data dal pilota | quanto è giusta la base |
| **Fissa** | nessuna: griglia | — |

I metodi:

- **Aria, con traccia (несинхронный)**: sotto i 1200 m una **croce mobile** con la scala circolare della distanza (0–1200 m);
  si porta la croce sul bersaglio. La croce è il punto dove sarebbero i proietti sparati adesso, dopo il loro tempo di volo alla
  distanza misurata, tenuto conto del moto dell'aereo e della caduta; si ottiene facendo volare un proietto con la stessa balistica del
  nodo 73, come l'indice di sgancio fa con la bomba. È il livello di qualunque simulatore di volo: nessuna legge di tiro più fine.
- **Aria, senza traccia (прогноз-дорожка)**: due linee che seguono la traiettoria prevista dei proietti; la loro distanza, a ogni
  punto, è la **base** del bersaglio a quella distanza. Si spara quando le estremità alari toccano le linee. Solo in coda.
- **Terra**: la **marca di mira** è dove cadrebbero adesso i proietti sul terreno, con la distanza dalla sorgente migliore; **ПР**
  dentro la distanza di tiro (1200–1800 m [M]), **ОТВ** alla minima (STIMA: 400 m sotto i 30° di picchiata, oltre il raggio delle
  schegge del 16).
- **Griglia (сетка)**: graduata in millesimi, centrata sull'asse; sempre disponibile.

**Dispersione**: STIMA 4–6 millesimi per la canna nuova, di più per una usata e in turbolenza; estrazioni dal seme.

### 4.5 Lo sportello

| Posizione | Che cosa fa (PROPOSTA DI GIOCO, decisione 5) |
|---|---|
| **CHIUSO** | il cannone **non spara**: è la sicura più semplice. Lo sportello non si apre per nessun motivo |
| **AUTO**, di serie | si apre al **primo scatto** del grilletto del cannone (come la posizione intermedia del MiG-29, che accende il modo cannone [B]); il fuoco parte solo a sportello aperto (0,4 s); si richiude **2 s** dopo aver lasciato il grilletto |
| **APERTO** | aperto finché lo si tiene così: per sparare subito, a firma alta |

- **Firma**: la configurazione `sportello_cannone` che c'è (×4 di fronte e da sopra), proporzionale all'apertura mentre si muove.
- **Resistenza**: lo sportello aperto aggiunge un'area di resistenza ΔCdA ≈ 0,03 m² (STIMA: il foro di circa 0,2 × 0,3 m con lo
  sportello di traverso; nessun dato trovato, 33 §5.7). A 250 m/s al livello del mare sono circa 1,1 kN: poco, ma si sente sul
  carburante se lo si lascia aperto.
- **Rinculo**: durante la raffica, la spinta media di 12–15 kN all'indietro sull'asse del cannone, con i momenti del 33 §5.4 (a muso a
  sinistra e un poco a cabrare), che il fly-by-wire compensa con un ritardo. Il pilota sente una frenata e un'imbardata leggera.
- **Gas di sparo**: la posizione sopra e dietro la presa è stata scelta per tenerli fuori dal motore (21 §10.3). Nessun caso di stallo
  trovato per MiG-29 e Su-27 (33 §5.7): **nessun effetto** sul motore (decisione 9), salvo con lo sportello danneggiato.
- **Guasti dello sportello**: bloccato chiuso (niente fuoco), bloccato aperto (firma e resistenza fino alla fine), lento (0,4 s → 1,5 s).
  Vengono dai colpi di scheggia nella zona (dossier 27) e da un'autoaccensione; probabilità d'usura per sortita STIMA 0,5%.
- **Ghiaccio**: con `ghiaccio_mm` sopra 2 mm lo sportello può non aprirsi alla prima (STIMA): l'Ekran lo dice.

### 4.6 Guasti del cannone

| Guasto | Che cosa succede | Natura |
|---|---|---|
| Mancata accensione | il colpo non parte; la cartuccia pirotecnica (9-EM-623) riarma: si perde 0,1 s. Dopo tre volte nella stessa sortita il cannone si ferma | vero il meccanismo [A]; numeri STIMA |
| Nastro inceppato | il cannone si ferma fino al rientro | STIMA, rara |
| Acqua finita | il calore sale quattro volte più in fretta | dal §4.2 |
| Autoaccensione | §4.2 | vero [M] |
| Canna deformata | dispersione doppia | vero [M] |
| Colpo nella cassetta | fuoco e cottura delle munizioni (dossier 31 §4.4) | nodo 74 |

### 4.7 I proietti nel mondo

- Volano col motore balistico del nodo 73 (proietti a punto materiale, contenitore a ordine fisso). A 25 colpi al secondo e 1–3 s di
  volo ce ne sono al più un centinaio insieme.
- Colpiscono corpi del mondo, mezzi e aerei con una prova segmento contro volume a ogni sottopasso; l'effetto è del nodo 74 (OFZ:
  scoppio e schegge; BR e AP-T: penetrazione).
- **Bossoli e maglie**: non si sa che cosa facessero MiG-29 e Su-27. PROPOSTA: il Prizrak li **trattiene** a bordo, come l'F-22, perché
  sul terreno sarebbero una prova (decisione 6). La massa resta.
- **Prove a terra**: proietti inesplosi e frammenti di 30×165 restano dove cadono, nello stato del teatro, come i crateri. Il
  debriefing li conta tra le prove.

## 5. In cabina

### 5.1 HUD

L'HUD ha già NAV e ATT. Si aggiungono i modi del sistema d'arma, decisi dall'arma scelta e dal selettore (come sul MiG-29, il modo
segue il volo e l'arma):

| Modo | Quando | Che cosa si vede in più (PROPOSTA; forme da tavola) |
|---|---|---|
| **ATT-ZEM** (attacco a terra) | arma aria-terra o cannone col selettore su TERRA | il **cursore di designazione** (un quadrato aperto); i rombi delle voci della lista filtrata; l'indice di sgancio o la marca di mira; ПР, ОТВ; la sorgente di distanza (Л laser, Р radar, В quota, С griglia) |
| **ATT-VOZ** (attacco aereo) | arma aria-aria o cannone su ARIA | la marca del bersaglio designato; la scala della distanza con Dр макс, Dр2 макс, Dр мин; ПР; il cerchio di ОПТ o la fascia di ВС quando sono accesi |
| **ВПУ** (cannone) | primo scatto del grilletto del cannone | sopra il modo, la croce mobile o la дорожка; colpi rimasti **in quarti** e in numero; «ПАУЗА»; stato dello sportello (CH, AUT, APR) |
| **СЕТКА** | a scelta, o con tutto guasto | la griglia al posto del resto |

**Il targeting via HUD** (richiesta del 4/11): in ATT-ZEM il comando di brandeggio (tastierino, mini-stick, mouse) muove il **cursore
sull'HUD** quando la vista è il cockpit frontale e la torretta non è a pieno schermo, secondo la regola «il comando va dove si guarda»
del concept 02 §4.5. Col cursore su un rombo, AGGANCIO:
1. se la voce è di **terra** e la torretta è **fuori** con il punto nel brandeggio: la torretta si asserve alla voce e prova l'aggancio,
   area e poi punto, con le regole di oggi (contrasto, righe, memoria); il riquadro sull'HUD diventa quello della torretta;
2. se la torretta è **dentro**: la voce diventa il punto asservito, con l'errore della lista; l'Ekran scrive «TORRETTA DENTRO»;
3. se la voce è d'**aria**: va all'IRST o al radar, se accesi (§3.5);
4. fuori dal campo dell'HUD: una freccia, come oggi.

La FOTO della voce sotto il cursore va sull'MFD destro (pagina FOTO), senza togliere la pagina TV se la torretta è agganciata.

### 5.2 MFD

- **Destro, pagina ARMA** (rifatta nel nodo 76): per ogni stazione il simbolo di presenza (giallo nel modello sovietico, qui pieno) e
  di prontezza (lampeggiante); arma, spoletta (МГН/ЗАМ), modo di sgancio e intervallo; il **cannone** con colpi, nastro, modo
  (ОТСЕЧКА, АВТ, УЧЕБ.), sportello, indice della canna e acqua; l'aggancio del cercatore; ПР. Tasti: ARMA ±, BAIA, MODO, SPOL., ВЗРЫВ,
  CANN., NASTRO (solo a terra), PAG.
- **Destro, pagina TV**: invariata; per KAB-500Kr e Kh-29T l'immagine del cercatore (nodo 77, §3.7.1).
- **Sinistro, pagina nuova ВОЗД.** (nodo 78): la lista aria con i filtri, lo stato dell'IRST (settore, scansione, aggancio, laser) e,
  dal nodo 80, del radar (modo, settore, emissione). Il terzo display è stato scartato dall'utente: si sta nei due MFD.
- **Sinistro, pagina RCS**: aggiunge lo sportello e, dal nodo 80, il radar in emissione.

### 5.3 Il casco

**Lo sguardo libero è stato scartato dall'utente** (4/11/2026). Il casco senza sguardo libero (PROPOSTA, decisione 8):
- l'anello del casco è al **centro della vista fissa** in cui si è (frontale, fianchi `[` e `]`, alta), e si sposta dentro quella vista
  col comando di brandeggio, entro i limiti veri ±60° e −15…+60° (33 §3.4) e a 20°/s;
- AGGANCIO col casco: designa al cercatore IR del missile scelto, all'IRST e al radar insieme (33 §3.3);
- si vede solo nelle viste di cabina, come il bordo del casco e la visiera di oggi;
- non designa bersagli di terra (§3.5).

### 5.4 Selettori e sicure

Sul pannello ARMAMENTO di `F7`, che ha già armamento inserito, selettore delle stazioni, modo delle baie, sportello e getto (29 §14.2):

| Comando | Che cosa fa | Natura |
|---|---|---|
| **Armamento inserito** (Главный выключатель), sotto coperchio | senza, niente sgancio armato, lancio o tiro; bloccato col carrello compresso | 29 §14.2, vero il principio [M] |
| **ВПУ** (cannone alimentato), nuovo | il cannone pronto 10 s dopo; spia | sul MiG-21 1–2 min [B]; 10 s PROPOSTA DI GIOCO |
| Modo del cannone, nuovo | ОТСЕЧКА, АВТ, УЧЕБ. | §4.1 |
| ВОЗД.–ЗЕМЛЯ, nuovo | il cannone su aria o terra (la mira) | come il MiG-29 [B] |
| Sportello | CHIUSO, AUTO, APERTO | c'è |
| ВЗРЫВ–НЕВЗРЫВ, modo di sgancio, stazioni | 29 §14.2 | nodo 75 o 76 |

### 5.5 Tasti

Tutte le lettere sono occupate (§2). Proposta (decisione 10), tutto rimappabile:

| Azione | Tastiera | Joystick | Gamepad |
|---|---|---|---|
| Grilletto del cannone (tenuto; il primo istante è il primo scatto) | `Left Alt` | grilletto, a due scatti dove c'è | da assegnare: i pulsanti sono tutti usati |
| Primo scatto da solo (prepara: modo ВПУ, sportello in AUTO) | `Left Ctrl` tenuto | primo scatto | — |
| Pulsante di lancio (bombe e missili) | `Spazio`, come oggi | pulsante di lancio | levetta destra, come oggi |
| AGGANCIO | `Keypad 5`, `F4`, come oggi | aggancio | A, come oggi |
| Modo di combattimento vicino (ВС, ОПТ, ШЛЕМ, Фи0, in ciclo) | `` ` `` | tasto libero | — |
| Griglia | `\` | — | — |
| Interrogazione IFF (emette) | `/` | — | — |

`Left Alt` tenuto insieme a `M` cambierebbe la musica (`Alt+M`): il gioco deve ignorare la combinazione mentre si spara. I modi del cannone e il ВПУ si cambiano col clic sul pannello e sulla pagina ARMA. Ogni tasto nuovo va nel manuale, nell'appendice A,
nella mascherina e nella scheda dei comandi delle opzioni, nello stesso nodo.

### 5.6 La voce

Frasi nuove, con la coda di priorità dell'Almaz (02 §5.5): «LANCIO CONSENTITO», «CANNONE: PAUSA», «CANNONE CALDO», «SPORTELLO BLOCCATO»,
«ACQUA FINITA», «MUNIZIONI: UN QUARTO», «AGGANCIO PERSO». Poche, e solo quelle che il pilota non legge già sull'HUD.

## 6. Firma ed emissioni

### 6.1 Che cosa fa ogni modo nel motore

| Modo | `emette()` | Chi lo sente o lo vede, nel motore | Debriefing |
|---|---|---|---|
| Torretta, TV/BL/IR | no | nessuno; la torretta fuori alza la firma (c'è) | tempo fuori |
| Laser | no | nessuno nel 1986 (33 §4.1) | — |
| IRST e casco | no | nessuno | — |
| IFF, interrogazione | **sì** | ascoltatori di `DifesaAerea` come un emettitore in più (STIMA, 33 §4.1) | sì |
| Radar, scoperta | **sì** | ascoltatori, come il Relyef (`DatiRelyef`-simile col lobo del radar); la Beryoza dei caccia amici; gli RWR dei caccia NATO dal nodo 82 | sì |
| Radar, aggancio e illuminazione | **sì** | come sopra; per chi è agganciato, il segnale d'aggancio | sì |
| Cannone | no | **la vampata** come luce per `osserva` e `osserva_colonne` (come `luci_bordo`), di notte anche lontano; **il rumore** a 3–5 km (STIMA) per siti e colonne, in un canale nuovo «udito»; i traccianti come luce | colpi, dove, chi ha visto o sentito |
| Sportello aperto | no | la firma radar (c'è) | tempo aperto |
| Localizzatore | no | nessuno | — |
| Baia aperta per un cercatore TV o laser (§3.7) | no | la firma della baia aperta (c'è), per tutto il tempo dell'aggancio | tempo aperto |
| Missile in volo (Kh-58, Kh-25, Kh-29) | no | la fiamma e il fumo per `osserva`; i radar che lo illuminano vedono un'eco nuova | sì |
| Armi a comando (Kh-25MR, Kh-23) | **sì**, per tutto il volo | ascoltatori, come il Relyef | sì |

### 6.2 Le prove

Seguono la logica di «prove ed escalation» (06 §3.4): un'emissione in banda X sopra la RFT, una raffica sentita, proietti da 30×165
a terra, un tracciante visto. Ognuna entra nella catena di chi lo sa: un osservatore lo dice al reparto, il reparto alla rete, coi
ritardi del dossier 30 §7.

## 7. Determinismo e nastro

- **Sul nastro**: i comandi, non gli stati. Il grilletto del cannone tenuto e il primo scatto come due bit nuovi (53 e 54); il comando
  del casco e del cursore HUD passano per il comando di brandeggio che c'è (quantizzato), con un bit di destinazione (55); il modo di
  combattimento vicino, la griglia e l'IFF come bit (56–58). I selettori del pannello e della pagina ARMA passano già per i clic.
- **Nel formato nuovo del nodo 75**: colpi e nastro del cannone accanto al carico; il codice laser di ogni arma laser e la testa di ogni antiradar (§3.7); acqua e usura della canna di partenza (carriera).
- **Estrazioni**: dispersione, mancate accensioni, autoaccensioni, guasti dello sportello e vibrazioni da un generatore a contatore
  col seme della sortita, come l'avionica (`Avionica::estrai`); mai dall'orologio.
- **Proietti**: contenitore a ordine fisso del nodo 73; le prove d'urto in ordine di creazione.
- **Regole di `RegoleVolo`**, una per nodo, spenta per i nastri di prima e fuori dal nastro come `awacs` e `correzioni_072`:
  `puntamento_076`, `guidate_077`, `sensori_078`, `cannone_079`, `radar_080`, `aria_aria_081`.
- **Nastri di prima**: n54, n67, n70, n70c, «Porta aperta» non premono il grilletto né il primo scatto: restano fedeli anche con lo
  sportello in AUTO, che si apre solo al grilletto. Il bit `B_SPORTELLO` vale come prima.
- **Impronta del pilota di prova**: il pilota non usa cannone, IRST né radar; l'impronta non deve cambiare. Se cambia (per esempio per
  l'HUD che legge una traccia), si misura e si scrive perché.
- **Il disegno non tocca lo stato**: la croce mobile, la дорожка e la marca si calcolano nel disegno con una previsione, come l'indice di
  sgancio; ПР e la pausa automatica invece sono stato (decidono il tiro) e si calcolano nel passo.

## 8. Scomposizione in nodi

Il piano 07 ha 76 (cannone), 77 (aria-aria) e la riga provvisoria 77b (guidate aria-superficie). Il cannone vuole una sorgente di
distanza per il tiro aria-aria (IRST o radar); tutte le armi vogliono la catena d'aggancio; le guidate aria-superficie usano la torretta
che c'è già e sono le armi delle missioni a basso profilo. Proposta raccomandata (decisione 1): **prima l'aggancio, poi le guidate
aria-superficie, poi i sensori passivi, il cannone, il radar e i missili aria-aria**. I nodi NATO, contromisure e amici scalano di
quattro; la 77b diventa il nodo 77.

**Nota del 9/11/2026.** La riga 77 qui sotto e il §3.7 sono il progetto com'era prima delle decisioni dell'8 e del 9/11. Il lotto del nodo 77 è: Kh-29T, KAB-500Kr, KAB-1500L, Kh-58. Fuori: Kh-25MP, Kh-27PS, Kh-25MR, Kh-23 e Kh-23M (niente armi a comando), e la Kh-29L, tolta dal carico il 9/11 perché dalla baia aperta il suo cercatore non vede la macchia del laser della torretta. Valgono le istruzioni di `docs/07` §6 e il suo registro; lo stato di ogni voce è in `docs/09_catalogo_e_percorso.md`.

| Nodo | Versione | Contenuto | File | Prove | Dipende da |
|---|---|---|---|---|---|
| **76** | 0.76.0 | **Aggancio e puntamento.** `Traccia` e bersaglio designato; stati comuni; la torretta portata dentro senza cambiarne il comportamento; HUD ATT-ZEM col cursore, rombi filtrati, aggancio dall'HUD, FOTO; pagina ARMA vera; ВПУ, ВОЗД.–ЗЕМЛЯ, armamento inserito collegato; grilletto a due scatti e pulsante di lancio; ПР e ОТВ; voce | `app/aggancio.{hpp,cpp}` (nuovo), `volo_bersagli.cpp`, `volo_hud.cpp`, `volo_mfd.cpp`, `volo_comandi.cpp`, `replay.cpp`, `regole.*`, `data/comandi` | traccia e passaggi coerenti e no; aggancio dall'HUD con torretta fuori e dentro; la KAB-500L uguale bit per bit; nastri di prima fedeli; impronta | 75 |
| **77** | 0.77.0 | **Guidate aria-superficie** (la 77b del piano, §3.7): Kh-29T e KAB-500Kr con l'aggancio TV prima del lancio e la baia aperta per vedere; KAB-1500L; Kh-29L con l'aggancio laser prima del lancio (Kh-25ML fuori, decisione dell'8/11); codici laser; localizzatore, Kh-58, Kh-25MP, Kh-27PS (Kh-31P dal 1988) con la scelta della testa e la memoria; se l'utente le tiene, Kh-25MR, Kh-23 e Kh-23M a comando, che emettono | `nucleo/armi.*` (guide `tv`, `laser` con aggancio prima, `antiradar` con `memoria_s`, `comando_vista`, come le chiavi del 29 §2 lette dal nodo 73), `app/aggancio.*`, `app/localizzatore.*` (nuovo), `volo_mfd.cpp` (ARMA, TV col cercatore, LASER coi codici), `volo_hud.cpp` (ПРГ), `difesa.*` (radar che si accendono e si spengono; il canale di comando ascoltato), `data/armi/*.toml`, `data/sensori/localizzatore.toml` | aggancio TV con luce, contrasto, cardano e baia; cieca negli ultimi 100 m; codice giusto e sbagliato; antiradar con radar acceso, spento entro la memoria e oltre; testa senza la banda; ПР; determinismo; nastri di prima; impronta (il pilota usa la KAB-500L) | 73, 74, 75, 76, A1 |
| **78** | 0.78.0 | **IRST e casco.** Firma IR degli aerei (dossier 06 §5, C4 del manuale) per traffico e caccia; IRST col modello di scoperta e il telemetro laser; modi ВС, ОПТ, ШЛЕМ, Фи0 (senza missili: designano e misurano); lista aria e pagina ВОЗД.; IFF Parol' (interrogazione che emette) | `app/irst.*` (nuovo), `aggancio.*`, `volo_hud.cpp`, `volo_mfd.cpp`, `data/sensori/irst.toml`, `difesa.*` (l'IFF ascoltato) | portata in coda e di fronte contro le tabelle del 33; nubi e Sole; casco nei limiti; IFF ascoltato; determinismo | 76 |
| **79** | 0.79.0 | **Cannone GSh-301.** Tutto il §4: modi, calore, acqua, usura, pause, autoaccensione, nastri, mira con le sorgenti (IRST, torretta, quota e beccheggio, base, griglia), sportello AUTO, resistenza, rinculo, guasti, proietti e prove, vampata e rumore | `app/cannone.*` (nuovo), `aggancio.*`, `volo_hud.cpp`, `volo_mfd.cpp`, `volo_prova.*`, `difesa.*`, `data/armi/gsh301.toml` e i proietti del nodo 73 | raffiche e pause; calore e acqua; sportello e firma; rinculo misurato; marca contro terra su un bersaglio fermo (scarto entro la dispersione); croce mobile contro un bersaglio che vira; nastri di prima; impronta | 73, 74, 75, 76, 78 |
| **80** | 0.80.0 | **Radar aria-aria.** Modi ОБЗ, СНП, РНП, АТК; settori e potenza ridotta; emissione agli ascoltatori e alla Beryoza dei caccia amici; mira del cannone dal radar; ЗРП | `app/radar_bordo.*` (nuovo), `data/radar/prizrak_radar.toml`, `difesa.*`, `aggancio.*` | portata contro il 02 §3; ascoltato a distanza; notch; determinismo | 78, 79 |
| **81** | 0.81.0 | **Missili aria-aria** (il vecchio 77): R-60M, R-13M, R-73, R-27R; aggancio del cercatore prima del lancio, trapezio, ПР e zone, lancio dalle baie | `nucleo/armi.*`, `data/armi/*.toml`, `aggancio.*`, `volo_prova.*` | come il piano 07 per il 77 | 75, 78, 80, A1, A3 |
| 82 | 0.82.0 | Armi e IA delle unità NATO (il vecchio 78: caccia con AIM-9, AIM-7 e cannone, Nike e Patriot, difese a corto raggio), con gli RWR dei caccia e il controllo delle emissioni contro gli antiradar | come il piano 07 | | 73, 74, A2 |
| 83 | 0.83.0 | Contromisure (il vecchio 79) | | | 81, 82, A3 |
| 84 | 0.84.0 | Difese e armi amiche (il vecchio 80) | | | 73, 74, 82, A4 |

Il manuale (capitoli 7 e 9 del volume 1, D1–D4 del volume 2), l'appendice A, la mascherina e la scheda dei comandi si aggiornano **dentro**
ogni nodo. Se l'utente vuole il cannone prima, la variante B della decisione 1 lo mette al 77 con la sola mira senza traccia
(дорожка, griglia, torretta, quota e beccheggio), e la croce mobile arriva con l'IRST; le guidate passano al 78.

## 9. Il filtro

Il 5/11/2026 una risposta sul codice di sgancio e guida è stata bloccata da un filtro di sicurezza. In questo progetto la mira del
cannone è una marca sull'HUD costruita facendo volare il proietto del gioco, e le zone di lancio sono tabelle misurate col missile del
gioco: lo stesso livello dell'indice di sgancio che c'è. **Se nei nodi 77–81 una risposta viene bloccata, quel pezzo si ferma e si
riferisce**, come dice il 07 §2.

## 10. Decisioni per l'utente

**Decise l'8/11/2026:** ordine A; raccomandazioni 2–14 accettate tutte; in più la Kh-25ML resta fuori dalle baie (niente trapezio inventato) e la KAB-1500TK fuori. Il registro è nel 07 §7. Più tardi, lo stesso giorno: fuori anche Kh-25MR, Kh-25MP, Kh-27PS e Kh-23 (rotaia APU-68), quindi la decisione 14 decade e il nodo 77 non ha armi a comando; fra le antiradar resta la Kh-58.

| # | Decisione | Opzioni | Raccomandazione |
|---|---|---|---|
| 1 | **Ordine dei nodi** | **A**: 76 aggancio, 77 guidate aria-superficie, 78 IRST e casco, 79 cannone, 80 radar, 81 aria-aria, poi NATO, contromisure, amici (82–84). **B**: 76 aggancio, 77 cannone con la sola mira senza traccia, 78 guidate, poi come A. **C**: lasciare 76 cannone e 77 aria-aria, con l'aggancio dentro il 76 e le guidate in un 77b | **A**: le guidate usano la torretta che c'è e servono alle missioni a basso profilo; il cannone arriva con la mira vera della SUV-29 (KOLS); i sensori passivi vengono prima del radar, che si paga |
| 2 | **Raffica interrotta** | 25 colpi come il MiG-29 (6 raffiche); 15 colpi come la scelta del 6/11 (10 raffiche) | **15**: è la scelta del 6/11 e sta dentro la raffica corta dei costruttori (7–15); il manuale dice che il MiG-29 tagliava a 25 |
| 3 | **Automatico** | fino a 3/4 della dotazione, poi si ripreme (vero), con le pause automatiche; fino a 150 d'un fiato (scelta del 6/11, fatta prima di trovare il dato vero) | **3/4 e pause**: è il limite vero; i 150 si raggiungono lo stesso con una seconda pressione |
| 4 | **Nastri** | uno solo (misto); quattro a scelta al decollo; libero colpo per colpo | **quattro** (§4.3), di serie MISTO senza traccianti |
| 5 | **Sportello in AUTO** | si apre al primo scatto e chiude 2 s dopo; si apre al grilletto e il fuoco parte 0,4 s dopo; resta come APERTO in modo ВПУ | **primo scatto**: è il gesto del MiG-29 e non toglie 0,4 s a ogni raffica |
| 6 | **Bossoli e maglie** | trattenuti (nessuna prova, la massa resta); espulsi (prove a terra) | **trattenuti**, dichiarato come PROPOSTA: per MiG-29 e Su-27 non si è trovato |
| 7 | **Radar aria-aria per data** | sul modello dell'N010 per tutto il periodo, anacronismo dichiarato come il termico (l'antenna a fessure era in prova dal 1982); sul modello dell'N019 fino al 1986 e dell'N010 dal 1987; nessun radar aria-aria prima del 1987 | **N010 per tutto il periodo, dichiarato**: un'antenna parabolica nel muso non è compatibile con un aereo a bassa firma, e la visione l'ha già scelto. La regola delle date vere vale per le armi; per i sensori decide l'utente |
| 8 | **Casco senza sguardo libero** | anello al centro della vista fissa, spostabile col comando di brandeggio entro i limiti veri; anello fisso al centro; niente casco | **anello spostabile** |
| 9 | **Gas di sparo e motore sinistro** | nessun effetto (la posizione è scelta per questo); una piccola probabilità di stallo nelle raffiche lunghe a bassa velocità | **nessun effetto**, salvo sportello danneggiato: nessun caso trovato |
| 10 | **Tasti nuovi** | `Left Alt` grilletto del cannone, `Left Ctrl` primo scatto, `` ` `` modo vicino, `\` griglia, `/` IFF; oppure altri | quelli del §5.5; tutti rimappabili |
| 11 | **Il cannone contro terra** | come in aria, col calore che cresce; vietato come regola; permesso con un avviso del manuale | **come in aria**: il limite vero è il calore, già nel modello; il manuale dice che i sovietici lo sconsigliavano |
| 12 | **Laser invisibile alla NATO del 1986** | come dice il dato (nessun ricevitore laser in servizio); un ricevitore inventato per l'IA | **come il dato**; il manuale lo spiega |
| 13 | **Cercatori TV e laser nella baia** | porte aperte prima dell'aggancio dell'arma, che vede solo dentro l'apertura (circa 7 s di baia aperta per una Kh-29T); un trapezio che porta l'arma fuori dal flusso (più lento); aggancio dopo il lancio (non esisteva nel 1983–89) | **porte aperte prima dell'aggancio**: è il limite vero di un cercatore dell'epoca, e il prezzo si legge nella firma |
| 14 | **Armi a comando** (Kh-25MR, Kh-23, Kh-23M) | nel nodo 77, col canale di comando che emette e il tracciante da tenere sul bersaglio; rimandate a dopo; fuori dal lotto del Prizrak | **nel nodo 77**: sono nel lotto e il loro prezzo (emettono, chiedono la vista) è già una scelta tattica; la KAB-1500TK resta alla decisione del 29 §15 |
