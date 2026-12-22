# 15 — Progetto: la NATO guarda noi (G11) e le prossime ricognizioni

Progetto della voce **G11** di `docs/09` e dei tipi di missione di `docs/05` §9 rimasti fuori dalla 1.5.0. È un documento: il codice non è
stato toccato. Scritto il 22/12/2026. I rimandi `file:riga` valgono al commit **182613d** (1.5.0); la 1.5.1, già in `main`, sposta qualche riga
in `volo_fascicolo_bersaglio.cpp`, `scena_missione.cpp`, `scena_tavolo.cpp` e `fkp.cpp`.

**Come leggere le etichette.** **[A]** fonte primaria o ufficiale, **[M]** fonte secondaria seria, **[B]** fonte debole o letta solo di seconda
mano. **CALCOLO**: conto fatto qui su dati dichiarati. **STIMA**: numero plausibile senza fonte. **PROPOSTA DI GIOCO**: scelta nostra.
«Dossier N» è `docs/ricerca/N_…`. Le fonti nuove, cercate per questo documento, sono in fondo (§9) con la sigla `[W…]`.

## 0. In breve

1. **Chi guarda la Sosna nell'ottobre 1986 è poco e prevedibile**, e questo fa il gioco: un solo satellite ottico, di mattina; il C-130E del
   corridoio di Berlino, di giorno, a 23–39 km; il TR-1 col radar, anche di notte; l'RF-4C con la lunga focale, di giorno, a 76–96 km.
2. **Oggi la finestra di copertura non costa mai niente** (`docs/09` D69): gli unici osservatori sono gli aerei di linea, che passano a 38–40 km
   con una portata di vista di 30. G11 le dà gli occhi che mancano.
3. **La luce che serve a noi serve anche a loro.** È l'idea che lega le due metà: la foto obliqua dal confine si fa di giorno, quindi è la prima
   missione in cui essere fotografati alla base è un rischio vero.
4. **Tre missioni**: «Luce di sponda» (obliqua dal confine), «Orecchio sul crinale» (solo ascolto), «Il posto vuoto» (in crisi, ritrovare una
   batteria che si è dispersa).
5. **Cinque nodi**, tutti senza campagna. Il primo («Chi ci guarda») ha già la bozza di istruzioni (§7). Alla tappa 7 restano la memoria della
   NATO fra una sortita e l'altra e la SOXMIS come fonte stabile.
6. **Quattro decisioni** per l'utente (§8). La più importante: un Prizrak fotografato alla base fa fallire la missione o abbassa il voto?

## 1. Che cosa c'è già e si riusa

### 1.1 Chi vola e chi guarda

| Pezzo | Dove | Come serve a G11 |
|---|---|---|
| Calendario dei voli militari, per missione, base, ore, giorni | `engine/app/traffico_aereo.hpp:177` (`CalendarioAereo`), dati in `data/traffico_aereo/militari.toml` | i ricognitori sono righe nuove del calendario |
| Voli d'evento aggiunti **dopo** gli altri, con serie propria | `traffico_aereo.cpp:1052`, `:1079`, `:1087`, `:1090` (`SALE_EVENTI`, `SALE_097`, `SALE_098`, `SALE_101`) | il modo già collaudato di aggiungere voli senza cambiare quelli vecchi |
| Interruttori del giorno | `traffico_aereo.hpp:129` (`EventiCalendario`), voli dichiarati dal foglio `:155` | un campo in più per i ricognitori; un foglio può imporne uno |
| Ricognizione lungo il confine, già in cielo | `militari.toml:678` (0,35 al giorno, ore 8–15, 8000 m), in crisi `:1265` (1 al giorno, 24 ore) | oggi vola e non guarda: le si danno gli occhi |
| Ricognizione armata in guerra limitata | `militari.toml:1317` | resta com'è |
| Reparto di copertura Su-17 alla Sosna | `militari.toml:1029` (giorno, 9:30–16:30) e `:1048` (notte, 20:30–03:00), feriali, turno 0,55 | è lo scudo: chi vola con lui è attività normale |
| Finestra di copertura, forma ridotta | `volo_ordini.cpp:168` (`copertura_passo`), fatto in `eventi_teatro.hpp:175`, dati in `data/scenari/eventi_teatro.toml` `[copertura]` | si estende: gli osservatori diventano anche i ricognitori |
| Linea di vista e nubi | `Radar::linea_di_vista` e `nube_fra` (`volo_prova.hpp:1037`), già usate in `copertura_passo` | decidono se chi guarda vede |
| Confine interno | `traffico_aereo.hpp:120` (`ConfineInterno`), `:302` `a_est`, `:303` `dal_confine`; linea in `data/traffico_aereo/rete.toml:430` | «non sconfinare» e distanza dei siti dal confine |
| Modelli tridimensionali | `data/modelli/unita/`: `u006` RF-4C/E, `u034` RC-135, `u045` TR-1A/U-2R, `u046` SR-71A, `u054` OV-1D, `u055` Guardrail | ci sono già. **Mancano i `[[tipo]]`** di questi aerei in `militari.toml` (c'è solo `RC135`, riga 126) |
| Basi nel calendario | `militari.toml`: Ramstein `:366`, Hahn `:373`, Rhein-Main | mancano Zweibrücken, Alconbury e Mildenhall |

### 1.2 Che cosa succede quando ci vedono

| Pezzo | Dove | Come serve |
|---|---|---|
| Registro delle prove, gradi 1–9, parte, chiave unica | `prove.hpp:15` (`Indizio`), `:54` (`RegistroProve`) | la foto del ricognitore è una prova di **grado 6**, come quella dei caccia (`volo_prova.cpp:3772`, `:3781`) |
| «Ci hanno scoperti» | scritto in `volo_prova.cpp:1417`, letto in `volo_avversario.cpp:65`, salvato in `stato_teatro.cpp:114` | una foto alla base accende la stessa reazione, senza meccanismi nuovi |
| La reazione | `data/scenari/avversario_097.toml` `[scoperti]`: 7 giorni, SAM pronti, più esche e più spostamenti | già scritta e provata |
| Prova dal grado 6 nel sorvolo negabile | `giudizio.hpp:101` (`prova_dal_sei`) | **attenzione**: oggi una prova di grado 6 fa fallire quel giudizio. Vedi decisione 1 |
| Fascicolo dei giorni dopo | `fascicolo.hpp:101` (`RigaFascicolo`), `:108` (`componi_fascicolo`), frasi in `data/scenari/fascicolo_096.toml` | righe nuove: che cosa hanno visto, che cosa ne hanno capito |
| Eventi del giorno, imponibili da riga di comando | `eventi_teatro.hpp:24` (generi 1–8; **il 9 è libero**), `:119` `caso_evento`, `:191` `forza_evento` | i casi rari e le prove ripetibili |
| Righe a matita nel briefing | `scena_missione.cpp:813` (`righe_difese`, disegnate a `:2272`) ed `eventi_teatro.hpp:114` (`riga_briefing`) | «chi guarda oggi» |

### 1.3 Le immagini

| Pezzo | Dove | Come serve |
|---|---|---|
| **Foto satellitare disegnata dal motore**, 256 × 256, 16 grigi, con luce, ombre, nubi e grana | `volo_fascicolo_bersaglio.cpp:329` (`fasc_satellite`) | la stessa macchina, puntata sulla Sosna, dà «la foto che hanno loro» |
| Risoluzione al suolo, contrasto, grado di leggibilità | `fkp.hpp:68` (`grd_perpendicolare`), `:75`; soglie per classe in `data/sensori/fkp.toml` | che cosa si riconosce da una foto si calcola con le stesse regole per noi e per loro |
| Obliqua da 1000 mm del Rakurs | `rakurs.hpp:64` e `:66`; dati in `data/sensori/rakurs.toml` `[obliqua]` | pronta: nessun foglio di missione la chiede ancora |
| Ascolto elettronico | `rakurs.hpp:45–48`, `:132`; `rakurs.toml` `[elint]` | pronto |
| Sole, Luna, luce | `sole.hpp:15`, `:36`, `:57`; `eventi_teatro.hpp:122` e `:124` (alba e tramonto) | quando può guardare chi usa la pellicola |

### 1.4 Le missioni di ricognizione

`[ricognizione]` si legge in `missione.cpp:355–393`; compiti, soglie, traccia ammessa e giudizio sono in `ricognizione.hpp:25–59`. Tre fatti
decidono il costo dei tipi nuovi:

- **`[compiti]` e `[ricognizione]` non stanno nello stesso foglio** (`missione.cpp:391`). «Non sconfinare» esiste già, ma solo per i compiti
  (`missione.cpp:738`, `giudizio.cpp:359`): va reso disponibile anche alla ricognizione.
- **Le emissioni proprie sono già contate**: radar (`volo_prova.hpp:729`), tasti che trasmettono (`:1085`), disturbatori (`:319`). Manca solo
  chi le giudica.
- **In crisi i reparti si spostano già** (`avversario_097.toml` `[crisi]`: I-HAWK a 3–10 km dal sito di pace, esche al 20 %). Una missione che
  li cerca usa un mondo che c'è.

### 1.5 Idee già scritte altrove, qui assorbite

`docs/10` §5.2 ha **P10 «Il corriere guarda»** (partire e rientrare fuori dal campo di un volo di corridoio attrezzato), **P20** in forma piena e
**T10**: i primi due diventano il nodo A (§6), T10 ne esce da sé. **P1 «Sveglia»** (ascoltare mentre un altro fa rumore) è la seconda versione
di «Orecchio sul crinale». **P11 «Chi è quello vero»** resta fuori: lo stesso `docs/10` lo dice discutibile.

## 2. I ricognitori della NATO nel 1986

### 2.1 Le distanze che contano (CALCOLO sui dati del gioco)

| Da | Alla Sosna |
|---|---|
| punto più vicino del confine interno | 46 km |
| asse del corridoio sud di Berlino (retta Mansbach–Tegel) | 39 km; dal bordo del corridoio, largo 32 km, 23 km |
| ricognitore che vola parallelo a 30–50 km dal confine (dossier 23 §3.7 [M]) | 76–96 km |
| orbita `RICOGNIZIONE` di oggi | 98 km |

### 2.2 Chi c'è, che cosa vede

| Aereo | Reparto e base | Sensore | Di notte | Che cosa può sapere della Sosna |
|---|---|---|---|---|
| **C-130E** | 7405th OS, Rhein-Main; tre aerei [M] `[W1]` | macchine fotografiche, infrarosso, ascolto, nascosti in un trasporto qualunque [M] `[W1]` `[W2]` | in parte | è l'occhio più vicino. Con una focale da 48 pollici (documentata sul C-97 che lo precedeva [M] `[W1]`; sul C-130E è STIMA): **0,75 m a 23 km, 1,3 m a 39 km** (CALCOLO, 25 linee/mm). Di giorno riconosce un aereo sul piazzale |
| **TR-1A** | 95th RS, 17th RW, Alconbury [M] | radar ASARS-2: prima missione operativa da Alconbury il **9/7/1985**, con l'ascolto insieme dal **16/7/1985** [M] `[W3]` | **sì, e con le nubi** | vede piste, edifici, mezzi e movimento, non colori né forma fine. La risoluzione del 1986 non è trovata: 3–1 m in ricerca e 0,9–0,3 m a punto sono della versione successiva [B] `[W4]` |
| **RF-4C** | 38th TRS, 26th TRW, Zweibrücken [M] `[W5]`; 1st TRS, Alconbury [M] | macchine tattiche; lunga focale KS-127A, 1676 mm (dossier 18 [M]). Che l'avesse Zweibrücken nel 1986 **non è confermato** | poco (infrarosso, solo da vicino) | da 76–96 km: **1,8–2,3 m** (CALCOLO). «C'è un aereo», non «quale». Serve aria limpidissima |
| **RF-4E** | AG 51 Bremgarten, AG 52 Leck [M] `[W6]` | come sopra, senza lunga focale | poco | in pace niente: da ovest del confine è troppo lontano |
| **Mirage F1CR** | 33ᵉ escadre, **Strasburgo** [M] `[W7]`; in conversione: l'ER 1/33 riceve il primo aereo il 27/11/1985 e comincia a passarci il 23/5/1986 [M] `[W8]` | Omera 33 o 40, infrarosso Super Cyclope, radar laterale Raphaël [M] `[W9]` | sì, col radar | come il TR-1 ma più basso e più vicino al confine. Voli lungo il confine: non documentati |
| **SR-71A** | Det. 4, Mildenhall [M] | radar e ottica, 24 km di quota | sì | 1–2 missioni NATO a settimana, circa un'ora lungo il confine (dossier 23 [M]) |
| **RC-135, Gabriel, Guardrail, OV-1D** | Mildenhall e altri [M] | ascolto; l'OV-1D ha un radar laterale e pattugliava il confine [B] `[W10]` | sì | **non fotografano la base**: sentono radio e radar. Riguardano le nostre emissioni, che il gioco già giudica |

**Fuori dal 1986:** Tornado GR1A (dal 1989 circa). **Fuori portata:** i Chipmunk BRIXMIS, che volano entro circa 22 km attorno a Berlino [M]
`[W11]`.

**Quanti.** La RDT contò 236 voli lungo **tutto** il confine in dodici mesi (dossier 23 [M]), 0,65 al giorno. Il gioco ne fa già volare 0,35:
per rispettare il numero vero, i tipi nuovi insieme non possono superare **0,30 al giorno**. I voli di corridoio sono un altro conto: oltre
10.000 missioni in circa 44 anni [M] `[W2]` fanno **circa 0,6 al giorno** (CALCOLO) sui tre corridoi.

### 2.3 Che cosa farebbero, per gradino

Le frequenze sono STIMA entro i limiti di sopra; i comportamenti sono PROPOSTA DI GIOCO.

| | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale |
|---|---|---|---|---|
| **C-130E** | 0,3 al giorno feriale nel corridoio sud, 8–16 | 0,6, tutti i giorni, anche di notte | corridoio chiuso dentro la zona: non vola | non vola |
| **TR-1A** | 0,08 al giorno, 4 ore d'orbita, a ogni ora | 1 al giorno, soprattutto di notte | come in crisi, più arretrato | come sopra |
| **RF-4C** | 0,08 al giorno, solo con luce, a ovest del confine | 0,5 | entra nella zona: 1–2 aerei, 150–300 m, uno o due passaggi | prima e dopo i pacchetti: vedi sotto |
| **SR-71A** | 0,14 al giorno (uno a settimana) | 0,3 | sfondo | sfondo |

In guerra convenzionale c'è già un pacchetto NATO che attacca la Sosna (`avversario_098.toml:9`). Un RF-4C un'ora prima e uno dopo sono la
conseguenza naturale: annunciano l'attacco e ne controllano i danni. È un seguito, non fa parte del primo nodo.

**Limiti da non allargare.** Nessuno di questi aerei passa il confine in guerra fredda e in crisi. La pellicola non vede di notte. Il radar del
TR-1 non identifica il Prizrak: dice «un aereo, su un campo che doveva essere fermo». Nessuno di loro guida un'arma.

## 3. Satelliti, maskirovka, missioni di collegamento

### 3.1 Un solo satellite ottico, di mattina

**Correzione al dossier 26 §«Satelliti».** Il dossier parla di «buco reale» nell'ottobre 1986. Il buco c'è, ma non è totale:

- l'ultimo satellite a pellicola KH-9 fu perso al lancio il 18/4/1986, un KH-11 il 28/8/1985; il successivo partì il 26/10/1987 [M] `[W12]` `[W13]`;
- **un KH-11 era però in orbita**: USA-6 (1984-122A), lanciato il 4/12/1984, 335 × 758 km, 98° [M] `[W12]`;
- i KH-11 lavorano su due piani: quello ovest passa di **mattina**, quello est di **pomeriggio**. USA-6 era nel piano ovest; quello est era
  vuoto dal 13/8/1985 [M] `[W12]`.

Quindi nell'ottobre 1986 **gli americani fotografano la Sosna solo di mattina**. È un fatto poco noto e perfetto per il gioco.

| Grandezza | Valore | Natura |
|---|---|---|
| Ora del passaggio | fra le 10:00 e le 12:30 ora locale | STIMA: lanciato per le 10 circa; l'orbita può aver spostato l'ora fino a 2 h 30 min in due anni (CALCOLO con l'inclinazione arrotondata a 98°) |
| Giri al giorno | 15,07 | CALCOLO |
| Spostamento della traccia | circa 116 km al giorno | CALCOLO |
| Quando passa bene (entro 350 km, oltre 50° sull'orizzonte) | **sei giorni di fila su quattordici o quindici** | CALCOLO |
| Durata del passaggio utile | meno di 2 minuti | CALCOLO |
| Dettaglio | 0,10–0,26 m (limite dello specchio) | CALCOLO su uno specchio di 2,3–2,4 m, misura non ufficiale |
| Arrivo a terra dell'immagine | quasi subito; interpretata in 1–3 giorni | il primo dato [M], il secondo STIMA |

**Come entra nel gioco (PROPOSTA DI GIOCO).** Il giorno e il seme danno la fase del ciclo; da lì, con una formula e senza casualità in volo, si
sa se il satellite passa e a che ora. Il nostro comando lo sa: i reparti sovietici avevano 1–3 giorni di preavviso (dossier 40 R33 [A], fonti
degli anni '60–'70). Le nubi sono quelle del meteo del gioco.

**Che cosa vede**, sempre con le regole d'immagine del motore: pista, hangar, Su-17 sul piazzale, mezzi. **Il Prizrak solo se è fuori
dall'hangar nei minuti del passaggio.** Hangar chiuso: il satellite vede un hangar. Non gli si fa dedurre altro.

I satelliti civili (SPOT-1, 10 m, dal 22/2/1986 [M] `[W14]`; Landsat) vedrebbero la pista e mai l'aereo: **solo una riga di colore** nel
fascicolo. Il primo satellite radar americano è del dicembre 1988 (dossier 26): di notte e con le nubi non c'è rischio dallo spazio. Il canale
infrarosso notturno del KH-11 è [B] e resta fuori.

### 3.2 L'hangar

Oggi gli hangar della Sosna sono oggetti fissi (`luoghi.cpp:121`) e la base di giorno è «pista vuota, hangar chiusi» (dossier 26). Serve un solo
stato: **il Prizrak è dentro o fuori**. È fuori dal rullaggio al decollo e dall'atterraggio fino al ricovero, **15 minuti dopo l'arresto**
(STIMA: traino e chiusura). Nessun comando nuovo per il giocatore: l'hangar lo chiude la base. Il giocatore decide **quando** si trova fuori.

### 3.3 Se il Prizrak viene fotografato

Tre livelli, presi dalle regole d'immagine e non da un dado:

| Che cosa hanno | Quando | Prova | Che cosa succede |
|---|---|---|---|
| **Attività** | TR-1 in orbita, o C-130E di notte, e campo che doveva essere fermo | grado 2 | una riga nel fascicolo; niente penalità |
| **Un aereo che non torna** | si rileva ma non si riconosce (RF-4C da lontano, foto velata) | grado 3 | «ci hanno scoperti»: 7 giorni di difese all'erta (regola che c'è già) |
| **La fotografia** | si riconosce (C-130E di giorno, satellite) | **grado 6** | come sopra, più la foto nel debriefing e l'effetto sul voto (decisione 1) |

Con il reparto di copertura in volo il primo livello sparisce: è la ragione per cui i Su-17 sono lì. **La foto no**: chi vede la sagoma non si
lascia ingannare da un Su-17 vicino.

È un danno di segreto, non un'escalation: un aereo parcheggiato a casa propria non provoca nessuno. Per questo la tensione non sale.

### 3.4 Maskirovka: solo ciò che si vede giocando

| Tenuto | Come si vede |
|---|---|
| **Preavviso dei passaggi** | la riga nel briefing (§4) |
| **Reparto di copertura** | ci sono voli Su-17 veri; si decolla e si rientra insieme a loro |
| **Lampada rossa** | se il giocatore è in testata mentre arriva un occhio previsto, la torre lo ferma con la lampada che c'è già, e poi lo libera |
| **Sagoma finta di Su-17 sul piazzale** | solo colore, nella foto che hanno loro |

**Scartati**, perché non cambiano nulla per chi gioca: fumo, reti da stendere a mano, turni di mimetizzazione, falsi radar alla base. Gli aerei
finti per nascondere il Prizrak non servono: è già in un hangar.

### 3.5 Le missioni di collegamento

- **Alleate in RDT** (BRIXMIS, USMLM, MMFL). Le loro auto potevano girare fuori dalle zone vietate [M] `[W11]`. Se Ohrdruf fosse in una zona
  vietata permanente **non è stato trovato**; per un poligono è probabile (STIMA). In gioco: **un evento raro** (genere 9, 1–2 % dei giorni,
  PROPOSTA DI GIOCO): «un'auto della missione alleata sulla strada di Crawinkel». La torre tiene il Prizrak fermo qualche minuto; chi decolla
  lo stesso lascia una prova di grado 5, di notte 2. Mai violenza contro di loro: nel marzo 1985 un maggiore americano fu ucciso, e in gioco
  sarebbe il fallimento.
- **SOXMIS**, la nostra in Germania Ovest. Diventa gioco come **fonte del fascicolo**: accanto a «agente» in `fascicolo_bersaglio.hpp:100` un
  genere «missione», con foto da terra, recente, ma solo di siti raggiungibili da una strada e fuori dalle zone vietate. Va bene per
  «quanti mezzi in caserma», mai per una posizione esatta. Una rete di fonti che cresce nel tempo è della tappa 7.

## 4. Che cosa ne vede il giocatore

### 4.1 Briefing

Due righe a matita accanto a `DIFESE:` (oggi 27 lettere al massimo):

- `SATELLITE: 10:40. HANGAR.` oppure `SATELLITE: OGGI NON PASSA.`
- `CORRIDOIO: OCCHI 8–16.`

E nel testo dell'ordine la finestra di rientro, quando la missione ne ha una: «rientro fra le 9:30 e le 10:00, col 470° in volo».

Con la tela a 960 × 540 diventano **una striscia oraria** sotto la carta: le ventiquattro ore, la luce, il turno dei Su-17, i passaggi, i voli di
corridoio, e sopra la sortita. Si capisce in un'occhiata quando si è coperti. Va disegnata in pixel art col resto della schermata, nel nodo che
rifà il briefing, non prima.

### 4.2 In volo

- Il ricognitore è **un aereo vero del calendario**: lo si vede, lo si sente all'allarme radar se ha un radar che ci arriva, lo si può evitare.
- **Un avviso solo**, sul canale del comando che c'è già: «281, occhi sul corridoio, attendere». Solo se il giocatore è entro 40 km dalla base e
  l'osservatore può vedere la pista nei prossimi 10 minuti. Chi ha la radio spenta non lo riceve, come oggi.
- **L'attesa costa carburante.** È la scelta: aspettare fuori, o scendere e farsi fotografare.
- In testata pista, la lampada rossa.

### 4.3 Debriefing

- Una riga per osservatore, con ora, distanza e perché ha visto o no: «09:52 — ASK 41, corridoio, 31 km: pista coperta dalle nubi».
- Se la foto c'è, **si vede**: la Sosna ripresa da loro, col Prizrak sul piazzale, nello stile dell'altra parte. La disegna `fasc_satellite()`
  col punto di vista giusto. È l'effetto più forte di G11: per una volta il bersaglio sul tavolo luminoso siamo noi.

### 4.4 Il fascicolo dei giorni dopo

Righe nuove in «CHE COSA DICE L'OCCIDENTE» (testi da scrivere, uno per livello):

- giorno 1: «Rapporto di un equipaggio: attività notturna su un campo a sud di Erfurt.»
- giorno 2–3: «Un velivolo non identificato accanto a due Fitter. Si chiede un secondo passaggio.»
- nessuno ha visto: **si dice anche questo**, se c'era chi poteva: «Il passaggio delle 10:40 mostra due Fitter e quattro hangar chiusi.»
  È il premio di chi ha rispettato la finestra.

## 5. Le prossime missioni

### 5.1 L'ordine consigliato

| Tipo di `docs/05` §9 | Costo | Scelta |
|---|---|---|
| **Foto obliqua dal confine** | medio: «non sconfinare» nella ricognizione, missione di giorno | **prima**: usa un sensore pronto che nessuna missione chiede, e dà un senso a G11 |
| **Ascolto elettronico** | basso: giudicare emissioni già contate | **seconda** |
| **Trovare i dispersi**, in crisi | medio-basso: la dispersione c'è già | **terza**, con gli I-HAWK al posto dei Pershing |
| Controllo dei risultati | medio: i danni del mondo esistono, manca il confronto | dopo; ideale come seguito di una missione d'attacco |
| Conteggio di un'esercitazione | alto: serve un'esercitazione nel mondo | dopo il mondo popolato (`docs/16`) |
| Rotta e buchi radar | il guadagno si vede solo in un'altra missione | tappa 7 |
| Ricognizione finale, meteo | servono un gruppo d'urto e un ordine che dipende da noi | tappa 7 |
| Pershing dispersi | i siti sono lontani e il bersaglio è nucleare: rischio di escalation alto | tappa 7 |
| Navale | altro teatro | fuori |

**Correzione a `docs/05` §9.** «Conteggio di REFORGER, settembre–novembre» non vale per il 1986: REFORGER 86 si tenne dal **20 al 30 gennaio
1986** [M] `[W15]`. In autunno ci furono altre manovre: dal 22 settembre 1986 circa 115.000 uomini in Germania Ovest, con «Fränkischer Schild»
attorno a Würzburg, circa 58.000 uomini [B] `[W16]` (letto solo nel riassunto della ricerca; le date finali non concordano). Würzburg è a 68 km
oltre il confine. La missione va rinominata «Conteggio delle manovre d'autunno».

### 5.2 «Luce di sponda» — foto obliqua dal confine

**Ordine 24, solo guerra fredda, martedì 14 ottobre 1986, di mattina.** Restare in casa, in quota, di giorno, e fotografare oltre
la linea.

- **La fisica che decide l'orario.** L'obliqua vuole il Sole sopra 12°: dalle **8:05** circa (CALCOLO). Al mattino il Sole è a sud-est, dietro
  la macchina che guarda a ovest: i bersagli sono in piena luce. I Su-17 cominciano alle **9:30**; il satellite può passare dalle **10:00**.
  **La finestra di rientro è di mezz'ora.**
- **Volo.** Decollo alle 9:00, prima che i Su-17 volino: chi guarda in quel momento conta. Salita a 7000 m; tratto A–B di 22 km, da
  50,62 N 10,29 E a 50,80 N 10,17 E, sempre ad almeno **9 km dal confine** (CALCOLO). Due passate, la seconda più vicina se l'aria è velata.
  In volo 35–50 minuti, attesa del rientro compresa (CALCOLO: circa 160 km a 800 km/h, più salita, virate e attesa).
- **Che cosa si può leggere davvero** (CALCOLO coi dati del Rakurs, 7000 m):

| Bersaglio | Distanza obliqua | Dettaglio | Compito possibile |
|---|---|---|---|
| Point Alpha | 20 km | 1,0 m | rilevare e contare i mezzi |
| Wasserkuppe | 29 km | 1,5 m | rilevare e contare i radome |
| Caserma di Bad Hersfeld | 34 km | 1,7 m | contare i mezzi in cortile |
| Wildflecken, batteria I-HAWK | 41 km | 2,1 m | rilevare: è al suo posto o no |
| Fulda-Sickels, elicotteri | 46 km | 2,3 m | contare quelli sul piazzale |

- **EEI** (pesi dalle categorie che ci sono): i radome della Wasserkuppe (contare); gli elicotteri a Sickels (contare); la batteria di
  Wildflecken (rilevare); i mezzi a Bad Hersfeld (contare). **Nessun «identificare»**: a queste distanze nessuna soglia di `fkp.toml` lo
  permette, e non si allarga la macchina per farcelo stare.
- **Rischi.** Di giorno in quota i radar NATO ci cercano, e le finestrelle aperte alzano la firma dal basso di 2,5 volte. La foschia: si vince con
  la distanza, non con la quota. Il rateo oltre 0,5°/s rovina la striscia. Un C-130E nel corridoio al rientro.
- **Fallita** se si passa il confine, anche per un momento; se la traccia supera 60 s (PROPOSTA DI GIOCO: più larga di «Occhio della Rhön»,
  perché un'eco sopra la RDT è meno grave); se si è identificati. La foto alla base segue la decisione 1.
- **Diversa da «Occhio della Rhön»**: giorno invece di notte, quota invece di bassa quota, casa invece di sorvolo, fermezza della mano invece
  di agilità. Il pericolo peggiore è **a casa, all'atterraggio**.

### 5.3 «Orecchio sul crinale» — solo ascolto

**Ordine 25, guerra fredda, notte del 14 ottobre 1986, 23:30.** Niente foto. L'aereo è un'antenna e deve tacere.

- **Volo.** Tratto lungo il confine, da est di Meiningen a est di Heringen, a 3000–6000 m, due o tre passate. L'ellisse dell'ascolto si stringe
  solo con una base lunga: 50 km per la misura piena, e almeno due passate (`rakurs.hpp:48`). 25–35 minuti (CALCOLO: 200–250 km).
- **EEI, tutti «ascoltare»**: il TPS-43E della Wasserkuppe; il CWAR di Wildflecken; il CWAR di Reiterswiesen; la stazione mobile di Hammelburg.
  Uno di loro **non è dove dice il fascicolo**: vale il doppio (regola che c'è già).
- **La tensione.** Chi ascolta sente anche quando lo cercano. Più ci si avvicina e si sale, meglio si misura e più ci si espone.
- **Fallita** se si trasmette qualunque cosa: radar, disturbatore, radio. Il lampo di riconoscimento verso le nostre difese **non conta**: è
  un segnale luminoso. Fallita se si sconfina; se la traccia supera 45 s (PROPOSTA DI GIOCO).
- **Vuole una modifica al volo, non solo al giudizio**: con la radio muta il controllo sovietico non risponde. La rotta va accordata prima e il
  briefing deve dirlo.
- **Diversa da «Occhio della Rhön»**: là l'ascolto era un di più, qui è tutto, e la disciplina delle emissioni diventa la regola del gioco.
- **Seconda versione** (P1 «Sveglia»): una coppia di Su-17 va verso il confine e fa accendere chi di solito tace. Dopo, non insieme.

### 5.4 «Il posto vuoto» — ritrovare chi si è disperso

**Ordine 26, crisi (gradino 1), 17 ottobre 1986, 1:30.** È la ricognizione che viene prima di «Occhio spento»: stesso luogo, altro scopo.

- **Situazione.** La batteria I-HAWK di Wildflecken ha lasciato il sito di pace. Al suo posto c'è qualcosa, forse un'esca. Il comando deve
  sapere dov'è prima che qualcuno decida.
- **EEI.** Il sito di pace: vuoto o esca (identificare). La batteria vera: ritrovata entro 10 km (rilevare), identificata (identificare),
  lanciatori contati (contare). Il suo CWAR (ascoltare), che dà la direzione in cui cercare.
- **Il metodo**: prima si ascolta, poi si va a vedere. L'ellisse dell'ascolto dice dove passare con l'infrarosso a righe. È la prima missione
  in cui un sensore guida l'altro.
- **Il tempo conta.** Alle 2:00 la batteria può spostarsi ancora (`avversario_097.toml`, `ora_spostamento`, probabilità 0,5): chi arriva tardi
  porta a casa una foto vera e già vecchia, e il debriefing lo dice.
- **Rischi.** In crisi: pattuglie in aria, TR-1 in orbita di notte, difese che si preparano. Uno sconfinamento scoperto adesso pesa più che in
  guerra fredda.
- **Fallita** come «Occhio della Rhön» (30 s di traccia, identificati). Durata: 20–30 minuti (CALCOLO: 85 km all'andata, altrettanti al
  ritorno, 40 di ricerca).
- **Diversa da «Occhio della Rhön»**: là il fascicolo sbagliava di 800 m, qui non sa niente. È una ricerca, non una conferma.
- **Limite dichiarato**: nel gioco la batteria si sposta tutta insieme. È una semplificazione già scritta in `avversario_097.toml`.

## 6. Il piano a nodi

In sequenza. I numeri li assegna l'orchestratore: qui sono lettere, perché anche `docs/14` e `docs/16` ne chiedono. Ogni nodo è una versione
minore, con la sua regola spenta nei nastri vecchi.

| Nodo | Che cosa | Regola | File principali | Finito quando |
|---|---|---|---|---|
| **A «Chi ci guarda»** | tipi e voli dei ricognitori, passaggi del satellite, copertura piena, prove, briefing, debriefing e fascicolo **a parole** | `occhi_nato` | `traffico_aereo.*`, `volo_ordini.cpp`, un file nuovo `occhi_nato.*`, `scena_missione.cpp`, `fascicolo.cpp`, `militari.toml`, `data/scenari/occhi_nato.toml` | a campo fermo un occhio previsto lascia la sua prova; coi Su-17 in volo no; impronta e nastri invariati |
| **B «Luce di sponda»** | «non sconfinare» nella ricognizione; la missione | `obliqua_confine` | `ricognizione.*`, `missione.cpp`, foglio e fascicolo nuovi, pilota di prova | il pilota di prova la riesce nella finestra; un passaggio del confine la fa fallire |
| **C «La foto che hanno loro»** | l'immagine della Sosna nel debriefing; la striscia oraria nel briefing | `foto_sosna` | `volo_fascicolo_bersaglio.cpp`, `scena_debriefing.cpp`, `scena_missione.cpp` | la foto mostra il Prizrak solo se era fuori; il disegno non tocca lo stato |
| **D «Orecchio sul crinale»** | giudizio delle emissioni; la missione | `silenzio_radio` | `ricognizione.*`, foglio e fascicolo | un tasto di trasmissione la fa fallire, il lampo no |
| **E «Il posto vuoto»** | la missione in crisi; SOXMIS come fonte del fascicolo; auto della missione alleata (evento 9) | `posto_vuoto` | foglio e fascicolo, `fascicolo_bersaglio.*`, `eventi_teatro.*` | batteria trovata con semi diversi; missioni vecchie identiche |

**Rispetto alla tela a 960 × 540 (`docs/14`).** A, B, D ed E scrivono solo righe in schermate che ci sono: possono andare prima o dopo. **C va
dopo**: disegna un'immagine e una striscia nuove, e farle a 640 × 480 vuol dire rifarle.

**Che cosa si fa senza campagna:** tutto quanto sopra. Ogni effetto si vede nella stessa sortita, fra briefing, volo, debriefing e fascicolo.

**Che cosa aspetta la tappa 7:** una NATO che ricorda più di 7 giorni e mette insieme le foto; difese e pattuglie spostate per causa loro; il
satellite che torna sul campo sospetto; le nostre foto come fonte delle missioni dopo; la SOXMIS che cresce o viene espulsa; spostare i voli per
aspettare i giorni senza satellite. Il ciclo di 14,5 giorni è già pronto per quest'ultima.

**Prove comuni a ogni nodo:** `engine/costruisci.sh`; impronta `6A78DFAAD2A08B30`; 85 nastri di riferimento fedeli, in serie;
`tools/verifica_slice/verifica.sh engine/build`, con `attesi.tsv` toccato solo per le righe nuove.

## 7. Bozza di istruzioni per il primo nodo

Nella forma di `docs/07` §6. `NNN` e `1.X.0` li mette l'orchestratore.

#### Nodo NNN — Chi ci guarda: i ricognitori della NATO e la finestra di copertura piena (1.X.0, G11)

> *Preambolo comune* (§5), con l'impronta di partenza **`6A78DFAAD2A08B30`** e gli 85 nastri di `prova_a_mano/nastri_riferimento/`.
>
> **Compito.** Dare occhi alla NATO: i ricognitori del 1986 volano nel calendario, il satellite passa a ore calcolate, e chi vede il Prizrak
> alla Sosna lascia una prova. Versione **1.X.0**, regola **`occhi_nato_NNN`**. Se nel worktree manca `tools/deps`, collegalo a quello del repo
> principale e togli il collegamento alla fine.
>
> **Decisioni dell'utente.** Quelle di `docs/15` §8. Se una manca, vale la raccomandazione e lo scrivi nella consegna.
>
> **Da leggere:** `docs/15` §1–§4 e §9; `docs/09` D69 e G11; `docs/10` P10 e P20; dossier 23 §3.7 e §4.8, dossier 26; `volo_ordini.cpp`
> (`copertura_passo`), `traffico_aereo.cpp` (`genera_militari` e le serie), `volo_prova.cpp` attorno a `scoperti_h`.
>
> **Che cosa fare, in quest'ordine.**
>
> 0. **Primo passo, prima del codice.** Riferisci:
>    - a) come si aggiungono i `[[tipo]]` senza spostare gli indici di quelli vecchi, e una serie nuova dopo tutte le altre;
>    - b) basi fuori dal teatro (Zweibrücken, Alconbury, Mildenhall): se si possono dichiarare, o se il volo deve nascere già in quota come i
>      voli dichiarati della 0.96;
>    - c) che cosa accade dall'arresto alla fine della sortita, e dove mettere i 15 minuti fuori dall'hangar senza allungare i nastri;
>    - d) chi legge le prove di grado 6: ogni punto in cui `foto:` o `prova_dal_sei` cambierebbe l'esito di una missione di oggi;
>    - e) come il motore tratta la foschia su 20–100 km fra quote diverse;
>    - f) «Porta aperta» parte alle 11:20, dentro l'ora del satellite: mostra che resta identica.
>
>    Se un punto non si fa senza rompere l'impronta, i nastri o il formato, fermati e riferisci.
> 1. **I tipi e i voli.** `RF4C`, `TR1`, `SR71` coi modelli che ci sono, e il C-130E di corridoio. Frequenze e ore di `docs/15` §2.3, solo
>    guerra fredda e crisi. Lungo il confine, vecchi e nuovi insieme, **non più di 0,65 voli al giorno** in guerra fredda.
> 2. **Il satellite.** Una funzione pura: giorno e seme danno se passa, a che ora, con che elevazione. Ciclo di 14,5 giorni, ore 10:00–12:30,
>    utile sopra 50°. Nessuna estrazione durante il volo.
> 3. **Chi vede.** Estendi `copertura_passo`: per ogni occhio, distanza, linea di vista, nubi, luce e dettaglio al suolo contro le soglie di
>    `fkp.toml` per i velivoli. Escono i tre livelli di `docs/15` §3.3. Le chiavi delle prove sono nuove e proprie (`occhi:sosna:…`).
>    L'osservazione vale anche a terra, fuori dall'hangar. I voli di linea restano com'erano.
> 4. **Che cosa ne segue.** Grado 3 o più: `scoperti_h`, senza altro codice. Grado 6: l'effetto della decisione 1, con la riga nel debriefing.
>    La tensione non cambia.
> 5. **Che cosa si vede.** Le due righe del briefing; l'avviso del comando in volo e la lampada in testata; le righe del debriefing, anche
>    quando nessuno ha visto e perché; quelle del fascicolo. Nessuna schermata nuova.
> 6. **Riga di comando.** Con `--evento`: `occhio_corridoio`, `occhio_tr1`, `occhio_satellite`, `nessun_occhio`.
> 7. **Prove** (`engine/test/prove_occhi_nato_NNN.cpp`):
>    - il satellite: sei giorni utili di fila su un ciclo, mai fuori dalle ore, stesso risultato con lo stesso seme;
>    - le frequenze su un anno entro i limiti di §2.2;
>    - a regola accesa, i voli vecchi identici uno per uno;
>    - di notte nessuna foto; con l'hangar chiuso nessuna prova; coi Su-17 in volo nessuna prova di attività, ma la foto resta;
>    - nubi e rilievi che coprono;
>    - in guerra limitata e convenzionale niente di nuovo;
>    - regola spenta: tutto come alla versione di partenza;
>    - impronta, nastri in serie, `verifica.sh` con gli avvii nuovi spiegati.
> 8. **Versione e documenti:** `engine/CMakeLists.txt`; manuale nei tre volumi (volume 1: la finestra e chi guarda; volume 2: numeri e natura;
>    volume 3: i ricognitori del 1986, il satellite rimasto solo e che cosa è ricostruito); appendice A solo se cambia un tasto; README del
>    motore e della radice, con almeno un'immagine nuova.
>
> **Non fare:** missioni nuove; la foto disegnata e la striscia oraria (nodo C); ricognitori che passano il confine; ricognizione in guerra; auto
> delle missioni di collegamento e SOXMIS; memoria oltre i 7 giorni che ci sono; comandi per l'hangar; modifiche ai voli `RICOGNIZIONE` di oggi;
> modifiche a `docs/07` §7 e a `docs/09`; `data/modelli`.
>
> **Filtro di sicurezza:** se ferma una risposta, quel pezzo si ferma e lo riferisci, senza riformularlo.
>
> **Consegna:** `nodo_NNN_consegna.md` con file toccati, impronta prima e dopo, prove, numeri nuovi con la loro natura e scelte da guardare;
> istantanee di briefing, debriefing e fascicolo nei tre livelli; un nastro per il caso «coperto» e uno per il caso «fotografato», registrati
> dopo l'ultimo ritocco. Niente commit, tag o push.

**Fine del nodo:** lo stesso rientro, alla stessa ora, dà «nessuno ha notato» coi Su-17 in volo e una riga di sospetto senza; una mattina con il
C-130E a vista dà la fotografia; tutto il resto del gioco è identico.

## 8. Decisioni per l'utente

1. **Un Prizrak fotografato alla propria base fa fallire la missione?**
   *Raccomandazione: no.* Il voto non supera 3 e la NATO resta all'erta per 7 giorni. È un segreto perso, non un'escalation. Fallire per una foto
   dopo un volo perfetto sembrerebbe un castigo; ma il danno deve pesare.
2. **Da dove si comincia: da chi ci guarda (nodo A) o da una missione nuova?**
   *Raccomandazione: dal nodo A.* «Luce di sponda» ha senso solo se qualcuno guarda la base. Se si vuole subito qualcosa da giocare, «Orecchio
   sul crinale» è la più economica e non dipende da niente.
3. **Prima o dopo la tela a 960 × 540?**
   *Raccomandazione: A e B quando serve, C solo dopo la tela.* Così le immagini nuove si disegnano una volta sola.
4. **«Il posto vuoto» cerca gli I-HAWK o i Pershing?**
   *Raccomandazione: gli I-HAWK.* La loro dispersione c'è già nel gioco. I Pershing sono armi nucleari: cercarli in crisi è già quasi
   l'escalation che il gioco punisce, e meritano la campagna.

## 9. Fonti nuove e che cosa non è verificato

Consultate il 22/12/2026. Nessun file scaricato è stato messo nel repo.

| Sigla | Fonte | Uso | Come |
|---|---|---|---|
| `[W1]` | [Target: Iron Curtain, 16va.be, 2010](https://www.16va.be/TargetIronCurtain-JanvanWaarde2010.pdf) | 7405th, tre C-130E, sensori, focale del C-97 | letta in parte |
| `[W2]` | [The Berlin for Lunch Bunch, Air & Space Forces, 2012](https://www.airandspaceforces.com/article/0712berlin/) | sensori del C-130E, oltre 10.000 missioni | letta in parte |
| `[W3]` | [Cronologia U-2, anni '80, blackbirds.net](https://blackbirds.net/u2/u2-timeline/u2tl80.html) | date dell'ASARS-2 ad Alconbury | letta |
| `[W4]` | [ASARS-2, GlobalSecurity](https://www.globalsecurity.org/intell/systems/asars-2.htm) e [FAS](https://irp.fas.org/program/collect/asars-2.htm) | che cos'è il radar; risoluzione della versione successiva | lette tutte e due: **non danno i numeri**, che vengono dal riassunto della ricerca, senza pagina certa |
| `[W5]` | [38th TRS, Wikipedia](https://en.wikipedia.org/wiki/38th_Tactical_Reconnaissance_Squadron) | Zweibrücken fino al 1991 | letta in parte |
| `[W6]` | [AG 51, Wikipedia](https://en.wikipedia.org/wiki/Aufkl%C3%A4rungsgeschwader_51) | RF-4E a Bremgarten e Leck | letta in parte |
| `[W7]` | [33ᵉ escadre de reconnaissance, Wikipedia](https://fr.wikipedia.org/wiki/33e_escadre_de_reconnaissance) | Strasburgo 1960–1993, F1CR dal 1983 | letta in parte |
| `[W8]` | [Escadron de reconnaissance 1/33 Belfort, Techno-Science](https://www.techno-science.net/fr/definitions/escadron-de-reconnaissance-1-33-belfort) | conversione del 1985–86 | letta in parte |
| `[W9]` | [Scheda Mirage F1CR, Traditions-Air](https://www.traditions-air.fr/texte/documents_pdf/CP_MirageF1CR.pdf) | sensori | letta |
| `[W10]` | [OV-1D, didascalia, AirHistory.net](https://airhistory.net/photo/361643/67-18898/18898) | pattuglie lungo il confine | riassunto della ricerca; la pagina non si è aperta |
| `[W11]` | [BRIXMIS, Wikipedia](https://en.wikipedia.org/wiki/BRIXMIS) | missioni, zone vietate, Chipmunk | letta in parte |
| `[W12]` | [KH-11 KENNEN, Wikipedia](https://en.wikipedia.org/wiki/KH-11_KENNEN) | orbita di USA-6, piani ovest ed est, date | letta in parte |
| `[W13]` | [KENNEN / CRYSTAL, designation-systems.net](https://designation-systems.net/dusrm/app3/kennen.html) | lanci e perdite; dà orbite un po' diverse, 270 × 1000 km | letta in parte |
| `[W14]` | [SPOT, Wikipedia](https://en.wikipedia.org/wiki/SPOT_%28satellite%29) | SPOT-1 | letta in parte |
| `[W15]` | [32ª brigata di fanteria, REFORGER 86](https://www.32nd-division.org/?p=454) | date di REFORGER 86 | letta in parte |
| `[W16]` | [UPI, 22/9/1986](https://www.upi.com/amp/Archives/1986/09/22/About-115000-NATO-troops-on-maneuvers-in-Germany/8446527745600/) e [Reuters](https://reuters.screenocean.com/record/496288) | manovre d'autunno 1986 | riassunto della ricerca; nessuna delle due pagine ha mostrato il testo |

**Non verificato:**

- l'**ora esatta** dei passaggi di USA-6 nell'ottobre 1986: servirebbero i suoi dati orbitali di quei giorni. La finestra 10:00–12:30 è STIMA;
- la **macchina obliqua del C-130E**: dedotta dal C-97 che l'ha preceduto;
- la **lunga focale a Zweibrücken** nel 1986 e la frequenza dei voli dell'RF-4C lungo il confine;
- la **risoluzione dell'ASARS-2** del 1986 e l'orbita del TR-1 davanti alla Turingia;
- voli del **Mirage F1CR** lungo il confine;
- **Ohrdruf nelle zone vietate** alle missioni di collegamento;
- **regole sovietiche di preavviso** sui satelliti negli anni '80 in Germania: cercate anche in russo, niente di nuovo oltre al dossier 40;
- la regola precisa di **Tonopah** sugli hangar e i satelliti: attestata solo in generale;
- nel gioco: quanti **elicotteri e mezzi** ci sono davvero a Sickels, Bad Hersfeld e Point Alpha. Se i piazzali sono vuoti, gli EEI di
  «Luce di sponda» vanno cambiati o quei luoghi riempiti (`docs/16`). Da provare nel motore anche se i dettagli di §5.2 bastano a «rilevare»
  e «contare» con la foschia di ottobre;
- **niente è stato compilato o provato**: rotte, distanze e orari sono conti fatti fuori dal motore coi suoi dati.
