# Capitolo 13 — Addestramento e carriera

*Stato: nel gioco gli esercizi a fasi col voto e il volo libero (nodo 71 del motore, versione 0.71.0, 8/11/2026), e dal
nodo 72 (versione 0.72.0) dieci esercizi in più su navigazione, radiofari, SAU, silenzio, torretta, E-3, rientro, emergenze,
temporali e poligono; dalla correzione 0.90.1 (02/12/2026, regola `rifornimento_0901`) l'esercizio 16
«Сцепка a secco», il primo col rifornimento in volo, con le fini e le misure rispetto alla cisterna (§13.4, §13.6; capitolo 16); dal
nodo 91 (0.91.0, 03/12/2026, regola `rifornimento_091`) gli esercizi 17 «Сцепка-1» e 18 «Сцепка-2», il travaso vero di giorno e di
notte, con le misure `carburante`, `radio`, `contatti_sbagliati` e `kg_sortita` e l'esercizio «non giudicato» quando il comando lo
annulla (§13.4, §13.6; capitolo 16, §16.17–§16.22); dalla correzione 0.91.1 (03/12/2026) es17 parte con 2500 kg e senza il
rifornimento non si torna con la riserva, e le fasi d'un esercizio lungo vanno a pagine nel debriefing; da scrivere la carriera: gradi, classi, decorazioni, statistiche (visione §10.6). Riferimenti: dossier 05 §3.2, §3.4 e §4
(il ciclo di reparto, le fasce di quota, le classi), dossier 25 §E1–§E3 (la korobochka, il rientro, le velocità del
T-6S); gli esercizi sono i file di `data/addestramento`, il giudice è `engine/app/esercizio.cpp`.*

Nel reggimento sovietico si vola per esercizi: ognuno ha un numero, un compito diviso in elementi e, per ogni elemento,
gli scarti ammessi per il 5, il 4 e il 3. Dopo il volo l'analisi (разбор полётов) confronta il volato col previsto e dà
il voto, da 2 a 5 (dossier 05 §3.2, §8.1). Le classi di pilota si conquistano così: la 3ª di giorno col tempo semplice
(ПМУ), la 2ª anche col tempo difficile (СМУ) e di notte (dossier 05 §4.1).

## 13.1 Il foglio dell'addestramento

Dalla scheda degli ordini: **ADDESTRAMENTO**, in cima al centro, o il tasto **A**. A sinistra gli esercizi, poi il
**volo libero**; clic, tasto del numero (fino al 10) o **frecce su e giù** per sceglierne uno. Ogni riga ha
numero, nome e classe. Dalla 0.91.0 le righe sono diciannove: diciotto esercizi e il volo libero (alla 0.90.1 erano diciassette). A destra la scheda dell'esercizio scelto: la difficoltà, di che si tratta, le fasi e, per
ogni misura, le tre soglie del 5, del 4 e del 3 (*dalla 1.12.0* in tabella, tutte in vista, con la cartina dell'esercizio accanto; per il volo libero la fascia della luce all'ora scelta). **Invio** o **AL BRIEFING** va al briefing,
**Esc** o **TORNA AGLI ORDINI** torna indietro.

Un esercizio si vola come una missione: il briefing col foglio dell'esercizio, la carta e la foto del primo punto (la
pista, la zona); il volo; il debriefing. Dal debriefing **Invio** torna al foglio dell'addestramento.

**L'addestramento non è una sortita.** Si vola nel teatro com'è in pace, senza quel che la guerra ha già rotto e senza
la tensione delle sortite, e alla fine il teatro non cambia: niente ore che passano, niente pezzi rotti, e la macchina
persa in addestramento non manca alla flotta. Di là dal confine però la NATO c'è, e guarda: ogni esercizio ha la sua
zona, e chi ne esce prende 2. Proposta di gioco: nella realtà una macchina persa è persa.

## 13.2 Come si giudica

Ogni esercizio è fatto di **fasi**, una dopo l'altra. Una fase ha un **compito**, una **condizione** che la chiude e le
**misure** da tenere mentre dura. Per ogni misura il giudice tiene lo **scarto peggiore**: dal valore da tenere, oppure,
per il contatto, la velocità di discesa stessa. Il voto dell'elemento viene dalle soglie: fino alla prima 5, fino alla
seconda 4, fino alla terza 3, oltre 2.

Alcune misure cominciano dopo qualche secondo dall'inizio della fase: il tempo per stabilizzarsi. Le misure continue non
contano negli ultimi 30° di una virata (l'uscita), negli ultimi 200 m di una salita o di una discesa (la richiamata), e in
finale sotto il marker interno (la richiamata prima del contatto). Il contatto, il punto di contatto e il tempo a un
punto si misurano una volta, quando la fase si chiude.

| Misura | Che cosa | Unità |
|---|---|---|
| quota | sul mare | m |
| sul suolo | sopra il terreno sotto l'aereo | m |
| quota (sulla pista) | sopra la pista della Sosna: è quella del circuito | m |
| velocità | indicata | km/h |
| inclinazione | il rollio, a destra o a sinistra | ° |
| prua | | ° |
| vz | velocità verticale, positiva in salita | m/s |
| asse | di lato dall'asse della pista della Sosna | m |
| direzione, sentiero | lo scarto dal localizzatore e dal sentiero di 2°40′, come le barre del PRMG; fra il marker interno e i 12,5 km | ° |
| contatto | la velocità di discesa quando le ruote toccano | m/s |
| dalla mira | dove le ruote toccano, dal punto di mira dopo la soglia | m |
| tempo | al punto della rotta, dal tempo previsto | s |

**Il voto del volo** (proposta di gioco: le norme sovietiche degli anni '80 non le ho trovate, dossier 05 §10):

- un elemento da 2 fa 2 tutto il volo;
- se no conta la media degli elementi: da 4,5 in su è **5**, ma solo se nessun elemento è sotto il 4; da 3,5 è **4**;
  sotto è **3**;
- un esercizio non finito, uscito dalla sua zona o con l'aereo perso è da **2**.

Il debriefing (capitolo 12, §12.5) cambia il foglio dei numeri: al posto di bombe e obiettivi c'è la **scheda
dell'esercizio**, una riga per fase col suo voto e sotto lo scarto peggiore di ogni misura. Poi l'esito (riuscito, se
compiuto con 3 almeno), il giudizio a penna e il voto cerchiato. Le note dicono dove ci si è fermati, o l'elemento
**da curare**: il primo col voto più basso. Ogni fase chiusa va anche nella cronologia, col suo voto. Dalla 0.89.1, se le note non ci stanno fino al fondo del foglio, `PageDown` e `PageUp` mostrano le altre (capitolo 12, §12.5). Dalla 0.91.1 anche le fasi: in un esercizio lungo (es16 ed es17, undici fasi) quelle che non stanno sopra la riga della pagina, con l'esito e il voto, sono alla pagina dopo, dalla cima del foglio.

## 13.3 In volo: la striscia del compito

Sopra il cruscotto, sotto l'HUD, una striscia dice **la fase e il compito**: «FASE 4 DI 7: SOTTOVENTO A 600 M, PRUA 240…».
Sotto, le misure della fase com'è adesso, col valore da tenere fra parentesi: «QUOTA 612 M (600 M)   VELOCITÀ 518 KM/H
(500 KM/H)». Per quelle che contano i secondi, il totale della fase: «IN TRACCIA E-3 12 S». Una misura che adesso non vale
(il sentiero fuori dai suoi 12,5 km, l'E-3 che non c'è) è un trattino. È la voce del direttore dei voli scritta: non va sul nastro e non tocca la simulazione. Nel volo libero dice solo
«VOLO LIBERO: E CHIUDE IL VOLO».

La guida d'atterraggio (tasto `;`, capitolo 3, §3.13) disegna i punti delle quattro virate della korobochka e, in finale,
le barre del PRMG: sono gli stessi punti con cui il giudice chiude le fasi del circuito.

## 13.4 Gli esercizi

| № | Esercizio | Classe e condizioni | Partenza | Fasi |
|---|---|---|---|---|
| 1 | Il circuito | 3ª · 10:00, sereno ad aria ferma | dalla pista della Sosna | decollo sull'asse; salita dritto per 5 km oltre la pista; prima e seconda virata a 600 m e 600 km/h; sottovento a 600 m, prua 240, al traverso 500 km/h e carrello giù; terza e quarta virata a 450 km/h; finale sul sentiero a 340 km/h, contatto a 250 m dalla soglia; corsa sull'asse fino a fermarsi |
| 2 | Pilotaggio in zona | 3ª · 10:30, sereno | in volo, a 3000 m nella zona a est della Sosna | orizzontale a 3000 m e 700 km/h; virata di 360° a sinistra a 45° d'inclinazione; la stessa a destra; salita a 5000 m a 15 m/s; orizzontale; discesa a 3000 m a 20 m/s |
| 3 | Rotta a bassa quota | 2ª · 11:00, alta pressione | in volo, 200 m sul suolo, a est della Sosna | tre punti sopra la Turingia e il rientro alla Sosna, a 200 m sul suolo e 850 km/h, ogni punto a tempo (10 s per il 5) |
| 4 | Avvicinamento nelle nubi | 2ª · 9:00, strato a 350 m | in volo, a 28 km dalla soglia, sull'asse | discesa sull'asse fino a 600 m sulla pista a 12 km, 450 km/h e carrello giù; finale sulle barre; corsa |
| 5 | Il circuito di notte | 2ª · 21:00, sereno | dalla pista della Sosna | come l'esercizio 1 |
| 6 | Navigazione e FIX | 3ª · 10:00, alta pressione | in volo, a est della Sosna | l'istruttore spegne il Doppler e l'inerziale deriva; il SAU in ROTTA ai punti a tempo; il FIX con la torretta sul comando dell'8ª armata a Nohra (punto 2); al punto 3 l'inerziale deve sbagliare meno di 50 m per il 5. Senza FIX ci si arriva a circa 95 m |
| 7 | Il radiofaro | 3ª · 9:30, strato basso | in volo, sopra le nubi | l'ARK sul radiofaro di Erfurt-Bindersleben (410 kHz, RF); l'ago fino al faro; dal faro, l'asse della pista (prua 96) |
| 8 | Il SAU sul suolo | 2ª · 10:45, alta pressione | in volo, a 400 m | il SAU in ROTTA; dal punto 1 il SUO a 100 m sul suolo, sopra la Selva di Turingia, fino al punto 2 |
| 9 | Il silenzio | 2ª · 21:00, sereno | in volo, a 150 m, a 25 km dal confine | tre punti lungo il confine dalla nostra parte, senza emettere (radioaltimetro, Doppler, Relyef, radar meteo), baie chiuse e torretta dentro; contano i secondi in traccia dei radar NATO |
| 10 | La torretta | 2ª · 11:00, sereno | in volo, a 300 m | torretta fuori; la sottostazione di Vieselbach dalla lista e l'aggancio; il riconoscimento; torretta dentro |
| 11 | Di traverso all'E-3 | 2ª · 21:30, allerta | in volo, a 300 m, nella RDT | con l'E-3 di crisi a ovest: al traverso entro 3°, poi di fronte, poi di nuovo al traverso; contano i secondi in traccia dell'E-3 (§13.3, capitolo 6, §6.4.1) |
| 12 | Il rientro | 2ª · 16:00, alta pressione | in volo, vicino al confine | nel corridoio fino alla Sosna, col lampo pronto; alla quarta virata; finale e pista |
| 13 | Un motore solo | 2ª · 14:00, alta pressione | in volo, in sottovento | l'istruttore spegne il motore destro; terza e quarta virata, finale e pista su un motore |
| 14 | Fra i temporali | 2ª · 1° luglio, 15:00, fronte freddo | in volo, a 1700 m sul suolo | il radar meteo sulla pagina MET; al punto B girando attorno alle celle; fuori dal fronte. Conta la pioggia dove si vola. Dalla 0.73.1 si vola d'estate, il 1° luglio: il fronte fisso ha le celle della stagione, e nella zona ce n'è almeno una viva per tutte le fasi |
| 15 | Il poligono | 2ª · 11:30, sereno | in volo, a est di Ohrdruf | al PI in orario; torretta, laser e baie, la KAB-500L al consenso dell'HUD; conta lo scarto della bomba dal bersaglio; poi baie chiuse e via |
| 16 | Scepka a secco («Сцепка») | 1ª · 10:30, sereno, vento 3 m/s | dalla pista della Sosna | *dalla 0.90.1*: a 4000 m verso est, la cisterna 548 all'incontro alle 10:42; attesa scalati a destra, in fila, poi tre agganci «a secco» (la cisterna non cede niente), ognuno col suo distacco; rientro, finale e pista. Le undici fasi e le soglie nel capitolo 16, §16.15 |
| 17 | Scepka-1 («Сцепка-1») | 1ª · 17 ottobre, 10:30, sereno, vento 3 m/s | dalla pista della Sosna, con 2500 kg (dalla 0.91.1; erano 3000) | *dal nodo 91*: la cisterna 548 all'incontro alle 10:44, a 4000 m; in silenzio (radioaltimetro e Doppler spenti, radio muta) attesa e fila, poi tre agganci veri sui tratti dritti, 3000 kg in tutto; rientro con almeno 800 kg, che senza il rifornimento non ci sono; finale e pista. Undici fasi; le soglie nel capitolo 16, §16.22 |
| 18 | Scepka-2 («Сцепка-2») | 1ª · 3 ottobre, 20:30, luna nuova, sereno | dalla pista della Sosna, con 3000 kg | *dal nodo 91*: di notte, la cisterna a 4500 m a luci minime, coi guasti possibili; il ritrovo con l'IRST e col rilevamento del briefing, luci spente, il faro della sonda solo da vicino; due agganci per 2000 kg; rientro con almeno 800 kg. Nove fasi; le soglie nel capitolo 16, §16.22 |

Da dove vengono i numeri:

- **La korobochka** (esercizi 1 e 5) è quella grande del MiG-21 e del MiG-29 (dossier 25 §E2): quattro virate a
  sinistra numerate dal decollo, a 600 m in pianura, 600 km/h, 30° d'inclinazione; al traverso 500 km/h e carrello;
  prima della quarta 450 e i flap; finale da 12 km sul sentiero di 2°40′. I punti delle virate sono quelli della guida:
  5 km oltre la pista, 7 km di lato, 12 km prima della soglia.
- **Le velocità di finale e di contatto** sono quelle calcolate per il T-6S a circa 21 t (dossier 25 §E3): 340 km/h in
  finale. Il punto di mira a 250 m dalla soglia viene dal MiG-21 (dossier 25 §E1, «mira a 200–250 m»).
- **La discesa nelle nubi** (esercizio 4) segue il profilo del MiG-21: 15 m/s fino a 1000 m, 10 fino a 600, poi il
  sentiero (dossier 25 §E1). Lo strato a 350 m viene dal file del meteo.
- **I 200 m sul suolo** (esercizio 3) sono il limite delle quote minime sovietiche, предельно малые высоты (dossier 05
  §3.4).
- **Il FIX** (esercizio 6) è quello con la torretta su una voce della lista, del dossier 02 §6.6: il comando dell'8ª armata ha la posizione più sicura del catalogo (confidenza A, 15–30 m d'errore), e l'inerziale senza Doppler deriva di mezzo metro al secondo (capitolo 4); **il radiofaro** di Erfurt (esercizio 7) è nei fari del
  1986 (`data/sensori/fari.toml`), sull'asse a 4 km dalla soglia; **l'E-3** (esercizio 11) è quello del capitolo 6, §6.4.1.
- Gli esercizi 9 e 11 sono di notte anche per una ragione di gioco: di giorno, in un feriale, c'è anche l'E-3 di pace, e
  le misure non direbbero quel che insegnano.
- **Le posizioni d'attesa e di fila** (esercizi 16, 17 e 18: 100 m dietro, 100 di lato e 50 sotto; poi 100 dietro e 50 sotto, sull'asse) e la
  chiusura di 1,5 m/s vengono dal film didattico del 1989 sul Tu-95MS dietro l'Il-78 [M, una fonte]: per un tattico dietro un Su-24M non
  sono note (capitolo 16; volume 3, capitolo 3).
- **La riserva di 800 kg** degli esercizi 17 e 18 è la STIMA che il gioco usa già per lo scarico del carburante e per la verifica
  dell'editor; il carburante alla partenza (2500 kg in es17 dalla 0.91.1, decisione D77 dell'utente; 3000 in es18) e i numeri misurati col
  pilota di prova sono nel capitolo 16, §16.20.
- Le soglie dei voti, le zone, l'ora e il tempo di ogni esercizio sono **proposta di gioco**.

## 13.5 Il volo libero

L'ultima riga del foglio. A destra si sceglie:

| Riga | Che cosa |
|---|---|
| Partenza | Dalla pista della Sosna, o in volo sopra la Sosna, a 1000 m sul suolo e prua 60 |
| Ora | Alba (7:00), giorno (11:00), tramonto (17:00), notte (22:00) del 17 ottobre |
| Meteo | Il tempo del teatro a quell'ora, o uno dei regimi fissi (come nell'editor, capitolo 14, §14.2) |

Si va dove si vuole, quanto si vuole: **E** chiude il volo, e anche fermarsi su una pista. Il debriefing c'è, senza voto.
Il teatro è in pace e non cambia, come per gli esercizi; e il confine resta il confine. Il file del volo libero si
scrive a ogni partenza in `replay/addestramento/volo_libero.toml`, e il nastro lo porta con sé (capitolo 14, §14.4).

## 13.6 Scrivere un esercizio

Un esercizio è un file di missione (capitolo 12) con la sezione `[esercizio]` al posto degli obiettivi; il gioco legge
tutti quelli di `data/addestramento`, in ordine di `ordine`, che è anche il numero dell'esercizio.

```toml
[esercizio]
numero = "1"
classe = "3ª CLASSE"
zona = { lat = 50.810, lon = 10.840, raggio_km = 30.0 }   # fuori da qui: 2

[[esercizio.fase]]
nome = "Sottovento"                                        # per la scheda
compito = "SOTTOVENTO A 600 M, PRUA 240: ..."              # per la striscia in volo
fine = "korobochka"                                        # che cosa la chiude
valore = 3
misure = [
  { cosa = "sulla_pista", valore = 600, soglie = [50, 100, 150] },
  { cosa = "velocita", valore = 500, soglie = [30, 50, 80], dopo_s = 40 },
]
```

| `fine` | La fase si chiude quando |
|---|---|
| `in_aria` | si è oltre `valore` metri sul suolo, ruote staccate |
| `quota`, `sulla_pista` | si arriva a `valore` metri (sul mare o sulla pista), entro 30 m |
| `virata` | si è girati di `valore` gradi; negativi a sinistra |
| `durata` | sono passati `valore` secondi |
| `punto` | si passa il punto `punto` della rotta, entro `raggio_punto_m` |
| `korobochka` | si arriva entro 2 km dal punto della virata `valore` (1–4) |
| `finale_km` | si è sull'asse, a meno di `valore` km dalla soglia, entro 1,5 km di lato e 30° di prua |
| `contatto` | le ruote toccano |
| `fermo` | ci si ferma sulla pista |
| `fix` | un FIX va a buon fine |
| `ark` | l'ARK è sui `valore` kHz e un faro risponde |
| `sau` | il SAU è nel modo `valore`: 1 orizzonte, 2 quota, 3 circuito, 4 rotta, 5 sul suolo (SUO) |
| `torretta`, `aggancio`, `identificato` | la torretta è fuori; un oggetto è inseguito; la voce guardata è riconosciuta |
| `impatto` | una bomba è scoppiata |
| `attesa` | *dalla 0.90.1*: si è stati `valore` secondi di seguito in attesa, scalati a destra della cisterna: 100 m dietro (±40), 100 di lato (±40), 50 sotto (±20) |
| `in_fila` | *dalla 0.90.1*: `valore` secondi di seguito in fila: 100 m dietro la cisterna (±30), sul suo asse (±20), 50 sotto (±15) |
| `contatto_cestello` | *dalla 0.90.1*: un aggancio col cestello |
| `distacco` | *dalla 0.90.1*: staccati dopo un aggancio, con la testa della sonda ad almeno `valore` metri dal cestello |
| `travaso_kg` | *dalla 0.90.1*: ricevuti dalla sonda, nella fase, almeno `valore` kg (per gli esercizi del nodo 91) |

Le `cosa` delle misure: `quota`, `altezza` (sul suolo), `sulla_pista`, `velocita`, `inclinazione`, `prua`, `vz`, `asse`,
`sentiero`, `course` (la direzione), `contatto`, `soglia` (dalla mira: `valore` è il punto di mira dopo la soglia),
`tempo` (con `valore = -1` il tempo previsto del punto). Dal nodo 72:

- **secondi accumulati** nella fase, dopo `dopo_s`: `traccia_awacs` (in traccia di un E-3), `in_traccia` (di un radar della
  difesa o di un E-3), `emissioni` (radioaltimetro, Doppler, Relyef, radar meteo, e dalla 0.72.6 l'RSBN scelto per il FIX), `fuori_sau` (il SAU non nel modo
  `valore`), `fuori_corridoio`, `configurazione` (baie aperte o torretta fuori);
- `aspetto_awacs`: l'angolo fra la prua e la linea verso l'E-3 più vicino, da 0 (di fronte o di coda) a 90 (al traverso);
- `dbz`: la pioggia del radar meteo dove si vola;
- alla fine della fase: `errore_nav` (l'errore dell'inerziale, m) e `scarto_bomba` (dall'ultimo scoppio al punto della
  fase, m).

Dalla 0.90.1, per i fogli con una cisterna (`[rifornimento]`, capitolo 16):

- **dove si è rispetto alla cisterna**, metri del baricentro del Prizrak dal riferimento della cisterna, nei suoi assi: `cisterna_dietro`,
  `cisterna_lato` (a destra positivo), `cisterna_sotto`; con la cisterna in virata (oltre 10° d'inclinazione) non si misurano;
- **alla fine della fase**: `chiusura` (m/s, quella dell'ultimo tentativo della fase), `tentativi` (quanti nella fase), `arretramento`
  (m/s, all'ultimo distacco della fase), `kg_ricevuti` (passati dalla sonda nella fase);
- **secondi accumulati**: `fuori_verde` (agganciati, ma fuori dalle luci verdi), `luci` (luci di navigazione accese: per la notte,
  dall'esercizio 18).

Dal nodo 91 (regola `rifornimento_091`), **alla fine della fase**:

- `carburante`: i kg a bordo; lo scarto è quanto manca al `valore` (la riserva), e sopra non conta. Con le soglie 1, 2, 3 kg sotto la riserva
  è 2;
- `radio`: le volte che il tasto 5 ha emesso nella fase (con le soglie 0,5, 1,5, 2,5: nessuna 5, una 4, due 3, di più 2);
- `contatti_sbagliati`: il cestello strappato, la punta spezzata e gli urti del cestello sul muso nella fase (capitolo 16, §16.21);
- `kg_sortita`: i kg dati dal cestello in tutta la sortita; lo scarto è dal `valore`.

La sezione `[partenza]` può dire `carburante_kg`, il carburante al decollo (capitolo 14, §14.3): l'esercizio 17 parte con 2500 kg (dalla 0.91.1; alla 0.91.0 3000), il 18 con 3000.
Un esercizio col rifornimento che il comando annulla con l'autentica, chiuso obbedendo (fermi sulla pista della Sosna senza aver
proseguito), **non si giudica**: «Non giudicato: annullato dal comando.» (capitolo 16, §16.17).

Senza la cisterna, o senza un tentativo o un distacco nella fase, la misura non si prende e non dà voto. Le tolleranze di `attesa` e
`in_fila` sono STIMA.

Una fase può avere `guasto = "motore_destro"`, `"motore_sinistro"` o `"doppler"`: all'inizio della fase l'istruttore spegne
quel motore, o il Doppler, con l'interruttore, come negli esercizi 13 e 6. Le soglie sono sempre tre, crescenti. Un file sbagliato si dice all'apertura
del foglio, con la fase e la misura.

## 13.7 Che cosa non c'è ancora

- La carriera: i voti degli esercizi sono nel libretto del pilota (capitolo 15, §15.8), ma le classi non si conquistano e non sbloccano niente.
- Il direttore dei voli che parla: il compito è scritto, non detto alla radio.
- Il volo in coppia: nessun esercizio.
- Il rifornimento in volo: l'esercizio 16, «a secco» e di giorno, dalla 0.90.1; gli esercizi 17 e 18, il travaso vero di giorno e di
  notte, dal nodo 91. Manca la taratura a mano con l'utente, e con la turbolenza del giorno il pilota di prova non li ha volati (capitolo
  16, §16.24). Era stato escluso dal progetto (decisione dell'utente dell'8/11/2026), poi è stato riaperto: c'è dal nodo 90.
