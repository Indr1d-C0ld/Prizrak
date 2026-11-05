# Studio di concept: la torretta ottica e laser del Prizrak e il suo MFD

Stato al 30/10/2026. Il «pod FLIR» del Prizrak, cioè il sensore di puntamento: com'è fatto, come si usa in volo, cosa
mostra l'MFD, quali limiti fisici fa sentire. Base dei dati: dossier 02 §1 e §7 (sensori), 03 §2.8 (bombe guidate),
06 (propagazione), 07 §5–6 (termico, meteo, laser). Valori **[B]** = STIMA di progetto da tarare. Tavole di concept:
`tavole/concept/` (§10).

## 1. Premessa: un termico che la storia non aveva

Nel 1983–89 nessun aereo tattico sovietico di reparto aveva un sensore termico a immagine per l'attacco (dossier 02
§1.5). Il Prizrak ha una torretta **TV e laser** derivata da Kaira-24 (Su-24M, 1983) e Shkval (Su-25T, in prova),
con un secondo canale a **bassa luminosità** (tipo Merkuriy) e, **per scelta di gioco del 30/10/2026**, un canale
**termico in dotazione da subito**. È un **anacronismo dichiarato**: un apparato sperimentale sul modello del Khod
(ordinato nel 1984, visto solo nel 1993) che un programma segreto di primo piano avrebbe potuto avere in anticipo. Il
manuale lo dice apertamente.

Il termico c'è, ma non è il FLIR dell'F-117: è grezzo, va raffreddato prima dell'uso, non regge l'uso continuo,
consuma una riserva limitata per missione e si guasta (§2.1). Il carattere del gioco resta: di giorno il Prizrak vede
bene; di notte usa il termico con parsimonia, e quando il termico non c'è più dipende dalla Luna e dalla bassa
luminosità.

## 2. Il sistema: complesso di puntamento ottico-laser «Sova» (nome fittizio)

| Parte | Descrizione | Valori | Conf. |
|---|---|---|---|
| **Torretta** | **Ventrale, a metà fusoliera dietro le baie** (scelta definitiva del 30/10/2026), come la Kaira-24 sul Su-24M: prisma in carenatura **retrattile** con finestra sfaccettata. Rientrata non conta nella RCS; fuori sì, soprattutto nei settori bassi | Uscita e rientro 4 s | [B] |
| **Brandeggio** | Il prisma guarda avanti, in basso e indietro sotto la fusoliera | Elevazione 0…−160° (0 = avanti, −90° = sotto, −160° = indietro), azimut ±35°; con le **baie aperte** sono coperti gli angoli in avanti fino a −35° entro ±20° d'azimut; velocità 15°/s, fine 0,5°/s | [A] (angoli Kaira) / [B] (maschera, velocità) |
| **Canale TV** | Vidicon stabilizzato, tre campi | 16°×12°, 4,7°×3,3°, 1,0°×0,75° (16×) | [M] (Kaira, Shkval) |
| **Canale BL** | Intensificatore d'immagine, un campo più zoom elettronico ×2 | 7,3°×5,5°; ottica non stabilizzata | [B] (Merkuriy) |
| **Canale IR** | Termico 8–12 µm sperimentale, solo campo stretto (§2.1) | 3°×2°, 96×64 punti | [B] (Khod) |
| **Laser** | Neodimio 1,06 µm, raffreddato a liquido; telemetro e designatore | Cinque cadenze (codici); distanza ±7 m a 8 km; designazione fino a 8 km | [M] (Kaira) |
| **Ciclo del laser** | Il raffreddamento limita la designazione continua | 40 s accesi, poi 60 s a raffreddare (barra sull'MFD) | [B] |
| **Stabilizzazione** | Giroscopio | Riduce il tremolio 60 volte; peggiora oltre 4 g e in turbolenza | [M] / [B] |
| **Registratore** | Nastro video di bordo, per la prova dei danni e il replay | 20 min | [B] |

**Costo stealth.** Con la torretta fuori la RCS dei settori inferiori sale di 3–10 volte, quella frontale e laterale
poco (cavità e finestra sotto la fusoliera) **[B]**. La torretta va fuori il più tardi possibile e rientra appena
finito: è una decisione, come aprire le baie.

**Perché dietro le baie.** È la soluzione del Su-24M: a metà fusoliera vibra meno, e il prisma vede anche
**sotto e dietro** l'aereo. Si sgancia una KAB-L in cabrata (o in volo livellato da almeno 500 m, dossier 03 §2.8)
e la si illumina fino all'impatto mentre l'aereo si allontana e il bersaglio resta in coda. I limiti:
- **azimut ±35°**, i limiti reali della Kaira (confermati il 4/11/2026; provati ±90° per la ricognizione in circuitazione, riportati a ±35° dall'utente il 5/11/2026: a bassa quota non aiutavano, misure al capitolo 3 §3.4.1 del manuale; da bassi, l'uscita in virata non basta, §5): l'uscita va fatta **per intero**. Una virata di 135–180° tiene il bersaglio a pochi gradi dalla
  coda; una virata di soli 90° lo porta a 40° di lato e il laser si perde (dossier 17 §8.5, caso 7);
- con le **baie aperte** gli angoli in avanti e in basso sono coperti: si acquisisce prima di aprire, e lo sgancio
  si fa con il bersaglio già agganciato.

### 2.1 Il canale termico e i suoi limiti

| Limite | Comportamento | Valori (STIMA) |
|---|---|---|
| **Raffreddamento iniziale** | Dal comando di accensione il rivelatore si raffredda; prima non c'è immagine | 5 min |
| **Riserva di raffreddamento** | Una bombola di gas compresso raffredda il rivelatore: finita la bombola, finito il termico per la missione | 25 min di funzionamento per sortita, sulla pagina LASER/IR come barra |
| **Uso continuo** | Oltre il limite il rivelatore si scalda: il rumore cresce fino a rendere l'immagine inutile; serve una pausa | 4 min continui, poi 2 min di pausa |
| **Guasti** | Probabilità di guasto per missione che cresce con il tempo d'uso, il carico e le vibrazioni: canale spento, strisce peggiori, raffreddamento perso | circa 10 % per sortita, più con uso intenso |
| **Danno da combattimento** | La torretta, sotto la fusoliera, è esposta alle schegge: canali persi, finestra incrinata (immagine degradata), sfera bloccata in una posizione, **torretta bloccata fuori** (RCS alta fino al rientro) | secondo il modello dei danni (dossier 09 §8) |
| **Prestazioni** | Grezze: 96×64 punti, sfocato, strisce del rivelatore, crossover all'alba e al tramonto | carro a 2–3 km |

Gli stessi guasti e danni valgono, con le loro probabilità, per TV, bassa luminosità e laser: la torretta è un
apparato delicato. L'Ekran li annuncia; il debriefing li registra.

## 3. Stati e modi

```
SPENTA → RISCALDAMENTO (TV 20 s, BL 30 s, IR 5 min di raffreddamento) → PRONTA RIENTRATA ⇄ FUORI
(Nel motore, dal nodo 20: LIBERA, ASSERV dalla lista dei bersagli, STAB agganciata al terreno; area e punto come fasi distinte non ci sono ancora.)
FUORI:  ASSERVITA (al punto di rotta o al bersaglio, dall'inerziale)
        ↓ cursore
        RICERCA (comando manuale della linea di mira)
        ↓ AGG
        INSEGUIMENTO AREA (correlazione dell'immagine: tiene il terreno)
        ↓ AGG sul punto
        INSEGUIMENTO PUNTO (contrasto: tiene un oggetto)
        ↳ se la vista si perde (baie aperte, limite d'azimut, nubi, fumo): MEMORIA (inerziale, fino a 8 s), poi RICERCA
LASER:  SPENTO · TELEMETRO (un impulso, aggiorna la distanza e la posizione) · DESIGNA (cadenza del codice scelto)
ARMI:   per KAB-500Kr e Kh-29T l'immagine passa al cercatore dell'arma: AGGANCIO ARMA prima dello sgancio
```

- **Asservita.** All'uscita la torretta guarda dove l'inerziale crede che sia il bersaglio. Con la deriva di 1–2 km/h
  (dossier 02 §7) dopo 30 minuti senza aggiornamenti l'errore è di 0,5–1 km: il bersaglio non è al centro. **Il
  primo lavoro è ritrovarlo**, confrontando l'immagine con la foto del briefing.
- **Aggiornamento della posizione.** Una misura laser su un punto noto (incrocio, ponte, punto di rotta fotografato)
  azzera l'errore dell'inerziale, come il «Tubus» a correlazione TV (dossier 02 §7). Si consiglia di farlo sul PI.
- **Inseguimento area e punto.** L'area tiene anche se il bersaglio si confonde col terreno, ma va alla deriva sulle
  superfici uniformi (prato, acqua, nebbia). Il punto vuole contrasto ≥ 0,2 (dossier 02 §1.2): un radar in un prato
  di giorno sì, un carro mimetizzato al crepuscolo no.

## 4. L'interfaccia

### 4.1 Dove si vede
- **MFD destro** (128×112, ambra): le pagine della torretta, sempre disponibili.
- **Ingrandimento dell'MFD** (scelta del 30/10/2026): un clic o un tasto ingrandisce l'MFD sopra il cockpit, a 2×
  o a pieno schermo, e lo si usa da lì; vale per ogni MFD e per ogni zona del cockpit (`docs/03_telaio_cockpit.md`
  §4.1). La **vista sensore a pieno schermo** è l'ingrandimento massimo della pagina TV: 640×372 con i tasti ai
  bordi. In questa vista il mondo esterno sparisce, che per un monoposto è un rischio vero (quota, minacce); restano
  visibili SPO-15, Ekran, velocità, quota, carburante.
- **HUD**: un quadrato sulla linea di mira della torretta, la distanza, la marca del punto di sgancio, il conto alla
  rovescia. Fuori dal campo dell'HUD, una freccia verso la linea di mira.

### 4.2 Comandi
Il monoposto fa tutto: comandi pochi e sempre uguali, ispirati ai tasti d'impugnatura sovietici («захват», aggancio).

| Azione | Tastiera | Mouse | Joystick |
|---|---|---|---|
| Torretta fuori / dentro | `T` | — | tasto 5 |
| Muovere la linea di mira (§4.5) | tastierino numerico, anche dedicato; frecce (con Maiuscolo: fine) | trascinare sull'immagine (a sfera) | asse analogico libero, oppure cappello |
| Aggancio: area, poi punto; due volte = sgancia l'aggancio | `Invio` | clic | grilletto a metà corsa |
| Campo largo / medio / stretto | `Z` | — (la rotella ingrandisce le zone del cockpit) | tasto 4 |
| Canale TV / BL / IR | `C` | tasto dell'MFD | — |
| Laser: telemetro (tocco) / designa (tenuto o commutato) | `L` / `Maiusc+L` | tasti dell'MFD | grilletto a fine corsa |
| Asservire al punto di rotta, all'HUD, al bersaglio | `A` (ciclo) | tasti dell'MFD | tasto 3 |
| Vista sensore a pieno schermo | `F6` | doppio clic sull'MFD | — |
| Registratore | `R` | tasto dell'MFD | — |
| Autopilota d'attacco (tiene rotta e quota verso il punto di sgancio) | `Ctrl+A` | — | tasto 2 |

L'**autopilota d'attacco** (modi reali dei SAU sovietici, dossier 09) è il compagno del monoposto: tiene l'aereo sulla
soluzione di sgancio mentre il pilota lavora sulla torretta. Non schiva le minacce.

### 4.3 Le pagine dell'MFD destro
Cinque tasti sopra e cinque sotto (dossier 10 §4.6), etichette scritte sullo schermo accanto ai tasti.

| Pagina | Contenuto | Tasti principali |
|---|---|---|
| **TV** (principale) | Immagine del canale scelto; reticolo; finestra d'inseguimento; indicatore del brandeggio; campo; distanza laser; stato laser e codice; tempo all'impatto; avvisi (MASCHERATA, LIMITE, MEMORIA, RCS) | TV/BL/IR · campo · ASSERV · LASER · ARMI / REG · CONTR · INS · AGGIORNA POS · PAG |
| **ARMA** | Arma scelta e baia; zona di lancio (distanza minima e massima, ora e dove si è); quota e velocità di sgancio; per le KAB-L: quando accendere il laser; per KAB-Kr e Kh-29T: immagine del cercatore e stato dell'aggancio | ARMA ± · BAIA · SALVA (1 o 2) · AGG. ARMA / PAG |
| **LASER** | Codice (cadenza) per ogni arma; energia; temperatura e barra del ciclo; tempo di designazione previsto contro quello disponibile; per il termico: stato del raffreddamento, riserva della bombola, minuti d'uso continuo | CODICE ± · AUTO (accende da solo a T−12 s) / PAG |
| **REG** | Nastro: tempo usato, segni automatici agli eventi (sgancio, impatto, aggancio), riascolto al rientro | REG · SEGNA · RIAVVOLGI / PAG |
| **CARTA del sensore** | La carta del MFD sinistro con il cono della linea di mira e il punto guardato: dove sto guardando davvero? | — |

### 4.4 Simbologia della pagina TV
- **Reticolo** a croce aperta; **finestra d'inseguimento**: quadrato (area) o rombo (punto), tratteggiata in memoria.
- **Indicatore del brandeggio**: un rettangolo in basso a sinistra che rappresenta lo spazio 0…−160° × ±35°, con la
  zona coperta dalle baie aperte tratteggiata quando sono aperte, e un punto per la linea di mira; il punto lampeggia
  vicino ai limiti.
- **Campo** («×1», «×3,5», «×16»), **canale** («TV», «BL», «IR»), **distanza laser** («D 6,24»), **codice** («K2»).
- **Barra del laser**: piena = pronto; si svuota designando; rossa e lampeggiante sotto il 20 %.
- **Conto alla rovescia** all'impatto per le KAB-L («T−14»), con la marca del momento in cui accendere il laser.
- **Avvisi** in negativo: «MASCHERATA» (baie, carrello), «LIMITE» (brandeggio), «MEMORIA», «RCS» (torretta fuori),
  «LUCE» (troppo poca per il canale), «SOLE» (otturatore chiuso); per il termico «RAFFR» (in raffreddamento), «CALDO»
  (uso continuo oltre il limite), «RISERVA» (bombola quasi vuota), «GUASTO».

### 4.5 Muovere la linea di mira senza il comando a pollice

Sugli aerei veri la linea di mira si muove con un piccolo comando dedicato: un mini-stick a pollice sulla manetta o,
sul Su-24M, una maniglia del navigatore **[B]**. Chi gioca di solito non ce l'ha. Proposta del 3/11/2026: quattro
sorgenti a scelta, anche insieme, tutte riportate allo **stesso comando** e tarate perché si sentano come lo stesso
apparato.

**Il comando è di velocità, non di posizione.** Come sul vero: lo spostamento della sorgente decide quanto in fretta
gira la linea di mira, non dove va. Tre regole valgono per tutte le sorgenti:
1. **Velocità proporzionale al campo.** Il comando si misura in «campi al secondo»: a pieno comando l'immagine
   scorre di un campo al secondo in qualunque campo. Nel campo stretto (1°) è 1°/s, nel largo (16°) è limitato dai
   15°/s della torretta. Così il campo stretto è preciso senza un tasto «fine».
2. **Linea di mira stabilizzata sul terreno.** In RICERCA, senza comando, la torretta resta sul punto del terreno
   che sta guardando (inerziale e giroscopio), non sulla direzione dell'aereo. Lasciare il comando non fa perdere il
   punto: si può guardare un altro strumento e tornare.
3. **La torretta ha massa.** Accelerazione massima di circa 60°/s² e velocità massima di 15°/s (STIMA): l'immagine
   parte e si ferma con un attimo d'inerzia. Si sentono i servomotori, con un sibilo che sale con la velocità e un
   colpo sordo ai fine corsa (LIMITE).

In **INSEGUIMENTO** il comando non sposta la torretta ma **corregge il punto inseguito**, a un quarto della velocità:
è il modo vero di affinare il punto di mira sul bersaglio agganciato. In **MEMORIA** il comando corregge la stima.

#### Le quattro sorgenti

| Sorgente | Come funziona | Taratura proposta (STIMA) |
|---|---|---|
| **Asse analogico** (mini-stick della manetta, levetta destra di un gamepad, assi liberi di un joystick) | Il più vicino al vero: deflessione = velocità | zona morta 6 %; curva esponenziale (velocità ∝ deflessione²); fondo scala 1 campo/s |
| **Tastierino numerico** (quello della tastiera o uno USB dedicato) | 8 direzioni; un tocco breve = un passo; tenuto = velocità che cresce | tocco (< 0,2 s): 1/16 di campo; tenuto: da 0,15 a 1 campo/s in 1,2 s; diagonali a 0,71 per asse |
| **Cappello del joystick** | Come il tastierino, 8 direzioni | stessa rampa del tastierino |
| **Mouse a sfera** | Lo spostamento del mouse ruota la linea di mira nello stesso verso, come le sfere delle consolle radar dell'epoca (a scelta si «afferra» il terreno e lo si trascina) | 400 conteggi = un campo (sensibilità regolabile); inversione a scelta; nessun limite di velocità oltre quello della torretta |
| **Mouse a leva** (variante) | Tasto tenuto: lo scarto dal punto di pressione fa da deflessione di uno stick | 80 pixel = fondo scala; stessa curva dell'asse analogico |

Le sorgenti si sommano: un tocco del tastierino affina mentre il mouse sposta. Il tasto **lento** (Maiuscolo, `0` del
tastierino o un tasto del joystick) moltiplica tutto per 0,25.

#### Chi riceve il comando

Il cappello del joystick e il mouse servono anche ad altro (guardarsi intorno, i tasti del cockpit). Regola: **il
comando va dove si guarda**.
- **Vista sensore a pieno schermo** (`F6`) **o MFD destro ingrandito**: cappello e mouse muovono la torretta.
- **Vista dal cockpit**: il cappello gira lo sguardo e il mouse preme i tasti; tenendo il **tasto di cambio** (un
  tasto del joystick, o il destro del mouse) cappello e mouse passano alla torretta finché lo si tiene.
- **Tastierino e asse analogico** sono sempre della torretta (si possono rimappare).

#### Il tastierino dedicato

Un tastierino USB da pochi euro, a sinistra della tastiera o accanto alla manetta, diventa il **pannello della
torretta**: tutta la torretta con una mano, senza staccare l'altra dalla cloche.

```
┌──────┬──────┬──────┬──────┐
│ BLOC │ CAN  │ SCAT │ CAMPO│      BLOC  num lock: libero (non assegnato)
│      │  /   │  *   │  −   │      CAN   canale TV, BL, IR
├──────┼──────┼──────┼──────┤      SCAT  scatto del fotoregistratore (tenuto: serie)
│  ↖   │  ↑   │  ↗   │ CAMPO│      CAMPO − largo, + stretto
│  7   │  8   │  9   │  +   │
├──────┼──────┼──────┤      │      frecce: brandeggio (tocco: un passo; tenuto: velocità)
│  ←   │ AGG  │  →   │      │      AGG   aggancio: area, poi punto; due tocchi: sgancia
│  4   │  5   │  6   │      │
├──────┼──────┼──────┼──────┤
│  ↙   │  ↓   │  ↘   │ LASER│      LASER tocco: telemetro; tenuto: designa
│  1   │  2   │  3   │ Invio│
├──────┴──────┼──────┤      │
│    LENTO    │ ASS  │      │      LENTO tenuto: velocità × 0,25
│      0      │  .   │      │      ASS   asservire: punto di rotta, HUD, bersaglio (ciclo)
└─────────────┴──────┴──────┘
```

- Il gioco legge i tasti **per posizione fisica** (codici di scansione), quindi funziona con num lock acceso o
  spento, e anche con i tastierini che mandano num lock da soli. Gli eventuali tasti in più (Esc, Tab, Backspace,
  «000») si possono assegnare: proposta Backspace = torretta fuori/dentro.
- **Riconoscere il tastierino dedicato** rispetto a quello della tastiera, per dargli una mappa diversa: SDL3
  distingue le tastiere per dispositivo dove il sistema lo permette (da verificare: Windows sì; su Linux dipende da
  X11 o Wayland). Se non si può, i due tastierini fanno la stessa cosa, il che va comunque bene.
- **Mascherina stampabile** per i tasti, con le scritte nei caratteri del gioco: un tocco d'immersione a costo
  quasi nullo (da disegnare).

#### Assistenze e regolazioni

- Pagina delle opzioni con una **prova del comando**: l'immagine finta della torretta, la curva disegnata, la zona
  morta, la rampa; si regola guardando.
- **Assistenza «punta qui»** (dichiarata nelle statistiche): un clic sull'immagine e la torretta ci va da sola, con
  la sua velocità. Comoda, ma non è come si lavorava.

#### Replay e determinismo

Il replay registra, a ogni passo della simulazione, il **comando finale** (velocità in campi al secondo, quantizzata),
non i movimenti grezzi dei dispositivi: un replay fatto col mouse si rivede uguale da chi usa il tastierino, e il
risultato non dipende dalla frequenza del mouse.

## 5. Sequenza d'attacco tipo: KAB-500L su una batteria HAWK, di notte con mezza Luna

| Tempo | Fase | Cosa fa il pilota | Cosa conta |
|---|---|---|---|
| T−6 min | avvicinamento | torretta pronta, rientrata, asservita al bersaglio; BL in riscaldamento, **termico in raffreddamento** (5 min) | RCS minima; la bombola del termico comincia a consumarsi |
| T−90 s | PI | torretta fuori 10 s, **telemetro su un incrocio noto**, posizione aggiornata, dentro | 10 s di RCS in più contro un errore di 600 m in meno |
| T−50 s | uscita | torretta fuori; BL, campo largo; il bersaglio è dove l'inerziale dice | finestra sfaccettata verso il basso: RCS inferiore ×5 |
| T−40 s | ricerca | confronto con la foto: strada, radura, piazzola; campo medio; **inseguimento area** | il fumo di una prima ondata può coprire tutto |
| T−30 s | aggancio | passa al **termico**, campo stretto: generatore e radar caldi spiccano; **inseguimento punto** sul PAR; telemetro: D 6,24 | il termico vede il caldo anche dove la BL non ha contrasto; si contano i minuti d'uso |
| T−24 s | cabrata e sgancio | autopilota d'attacco: richiamata a 4 g fino a 20° da 120 m e 950 km/h; baie aperte 2,5 s; sgancio di 2 KAB-500L a circa 260 m di quota e 4,6 km dal bersaglio; le bombe volano 20 s | baie aperte: RCS ×30–100 nei settori bassi; in cabrata si mostra il ventre ai radar davanti |
| T−21 s | uscita (corretta il 4/11/2026: **niente virata**, si sale a 40–45° verso il bersaglio; la virata di 150° da bassi porta il bersaglio a −175°, oltre i −160° reali) | il prisma segue il bersaglio davanti e sotto | **azimut ±35°**: una virata porta il bersaglio di lato e la torretta può perderlo per pochi secondi; a virata finita torna a 1–2° dalla coda |
| T−12 s | laser | designazione automatica, codice K2, in salita verso il bersaglio | ciclo del laser: servono 12 s, ce ne sono 40 |
| T 0 | impatto | registrazione; la seconda bomba trova il fumo della prima | fumo e polvere attenuano il laser |
| T+5 s | rientro | torretta dentro, bassa quota, rotta di rientro | ogni secondo fuori è RCS |

Profilo e numeri dal dossier 17 §8.5 (casi 2 e 7), con la KAB-500L sganciata in cabrata: in volo livellato a 120 m
la bomba cadrebbe 1,3 km avanti in 5 s, con l'aereo sopra le schegge, e lo sgancio va negato (caso 1).

## 6. Fisica e limiti simulati

- **Scoperta, riconoscimento, identificazione** con i criteri di Johnson: cicli sul bersaglio (1, 4, 6,4 per il 50 %)
  in funzione di campo, risoluzione del canale e distanza **[M]** (dossier 02 §1.6). Un radar HAWK si riconosce prima
  di un camion, un camion prima di un uomo.
- **Atmosfera**: contrasto apparente che cala con la distanza secondo la visibilità (Koschmieder), più foschia,
  nubi, pioggia (dossier 07). Il laser ha la sua trasmissione a 1,06 µm (dossier 07: 0,26 su 8 km con 10 km di
  visibilità).
- **Luce**: soglie in lux per TV e BL; il Sole basso abbaglia; i lampi saturano la BL e lasciano «bruciature»
  temporanee sul vidicon.
- **Termico**: temperature dei materiali e crossover (dossier 07 §5): all'alba spiccano solo i motori accesi.
  Raffreddamento, riserva, uso continuo e guasti come in §2.1.
- **Linea di vista**: la torretta vede avanti, sotto e dietro entro ±35° d'azimut; baie aperte e carrello la
  mascherano in avanti; le nubi tra l'aereo e il bersaglio fermano tutto.
- **Laser**: divergenza e dimensione del punto (circa 1 m a 5 km **[B]**); energia che arriva al cercatore della bomba;
  codice sbagliato = la bomba non vede; ciclo termico; il punto «salta» sul terreno se l'inseguimento è in memoria.
- **Fumo e polvere** delle esplosioni precedenti: oscurano TV, BL e laser per decine di secondi, a seconda del vento.
- **Simmetria**: gli stessi modelli valgono per i sensori NATO (Pave Tack dell'F-111F, ottiche dei Tornado e degli
  A-10, termici degli elicotteri) quando l'IA li usa.

## 7. Assistenze

Il realismo è il predefinito (scelta del 30/10/2026): le immagini hanno il degrado fisico delle tavole 6 e C3 (grana e
aloni della bassa luminosità, risoluzione, sfocatura e strisce del termico, foschia, vibrazioni), tarato sui dati
dei dossier 02 e 07. Assistenze separate, segnate nel debriefing e nelle statistiche:
- immagine pulita (meno rumore, niente strisce, contrasto fisso);
- marca del bersaglio sempre visibile nell'immagine;
- inseguimento che non va alla deriva;
- laser senza ciclo termico;
- inerziale senza deriva.

## 8. Dati del sensore (schema proposto)

```toml
[torretta]
nome = "Sova"
uscita_s = 4.0
posizione = "ventrale, dietro le baie"
brandeggio_el = [-160.0, 0.0]
brandeggio_az = [-35.0, 35.0]
maschera_baie_aperte = { az = [-20.0, 20.0], el = [-35.0, 0.0] }
velocita_deg_s = 15.0
rcs_fuori_moltiplicatore = { frontale = 1.3, inferiore = 5.0, laterale = 1.5 }
guasto_per_sortita = 0.05                                       # TV, BL, laser; il termico ha il suo

[[torretta.canale]]
nome = "TV"
campi_deg = [[16.0, 12.0], [4.7, 3.3], [1.0, 0.75]]
righe = 400
lux_minimi = 10.0
contrasto_minimo = 0.2
riscaldamento_s = 20

[[torretta.canale]]
nome = "IR"
campi_deg = [[3.0, 2.0]]
punti = [96, 64]
raffreddamento_s = 300
riserva_s = 1500              # bombola di gas: minuti di funzionamento per sortita
uso_continuo_max_s = 240
pausa_s = 120
guasto_per_sortita = 0.10

[brandeggio]                     # §4.5: tutte le sorgenti danno un comando di velocità in campi al secondo
fondo_scala_campi_s = 1.0
accelerazione_deg_s2 = 60.0
lento = 0.25
inseguimento_correzione = 0.25
analogico = { zona_morta = 0.06, esponente = 2.0 }
digitale = { passo_campi = 0.0625, tocco_s = 0.2, rampa = [0.15, 1.0], rampa_s = 1.2 }
mouse_sfera = { conteggi_per_campo = 400, inverti = false }
mouse_leva = { pixel_fondo_scala = 80 }

[brandeggio.tastierino]          # per codice di scansione: vale con num lock acceso o spento
KP_8 = "su"
KP_2 = "giu"
KP_4 = "sinistra"
KP_6 = "destra"
KP_7 = "su_sinistra"
KP_9 = "su_destra"
KP_1 = "giu_sinistra"
KP_3 = "giu_destra"
KP_5 = "aggancio"
KP_0 = "lento"
KP_PERIOD = "asservire"
KP_ENTER = "laser"
KP_PLUS = "campo_stretto"
KP_MINUS = "campo_largo"
KP_DIVIDE = "canale"
KP_MULTIPLY = "scatto"

[laser]
lunghezza_onda_um = 1.06
codici = 5
portata_designazione_m = 8000
errore_distanza_m = 7
ciclo = { acceso_max_s = 40, raffreddamento_s = 60 }
```

## 9. Domande aperte

Decise il 30/10/2026:
1. **Torretta ventrale dietro le baie** (§2), dopo aver valutato e scartato la posizione sotto il muso (vibrazioni,
   firma frontale, niente vista dietro).
2. **Termico in dotazione da subito**, anacronismo dichiarato, con raffreddamento, riserva, limite d'uso continuo,
   guasti e danni (§2.1).
3. **Ingrandimento degli MFD**, a 2× o a pieno schermo, per ogni MFD e zona del cockpit; la vista sensore a pieno
   schermo resta come ingrandimento massimo (§4.1).

Proposta del 3/11/2026, da confermare: il brandeggio senza comando a pollice (§4.5), con asse analogico, tastierino
anche dedicato, cappello e mouse a sfera, tutti come comando di velocità proporzionale al campo.

Ancora aperte: i valori di RCS della torretta fuori e il ciclo del laser, da tarare quando ci sarà il modello di firma
nel motore.

## 10. Tavole di concept (`tavole/concept/`)

| File | Contenuto |
|---|---|
| `c1_pagina_tv.png` | La pagina TV ingrandita 3× con la simbologia annotata |
| `c2_pagine.png` | Le pagine ARMA, LASER e REG, ingrandite 2× |
| `c3_sequenza.png` | La sequenza d'attacco del §5 in sei quadri |
| `c4_vista_sensore.png` | La vista sensore a pieno schermo |
