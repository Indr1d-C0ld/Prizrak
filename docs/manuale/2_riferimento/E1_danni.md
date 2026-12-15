# E1 — Danni: testate, schegge, componenti, fuoco

*Volume 2, riferimento tecnico. Scritto alla 0.74.0 (8/11/2026), riletto alla 0.104.0 (15/12/2026). Fonti: dossier 16 (§2.2–2.12, §3, §5.9, §6.1, §7.6, §9.5), 27 §3–4,
29 §5.6, 31 (§2, §4, §5). Codice: `engine/nucleo/src/testate.cpp` (le leggi), `engine/app/danno_componenti.cpp` (sagome, componenti,
secondarie, fuoco), `engine/app/danni_mondo.cpp` (`DanniCorpi::valuta`, `diametro_cratere_profondo`), `engine/app/volo_effetti.cpp`
(l'arma che arriva nel volo), `engine/app/difesa.cpp` e `colonne.cpp` (siti e colonne). Dati: `data/danni/sagome.toml`, `data/danni/fuoco.toml`,
`data/danni/corpi.toml`, la sezione `[testata]` di `data/armi/*.toml`. Dove e quando un'arma scoppia è del capitolo D2. Nel volume 1:
capitoli 3 (§3.6.1) e 9.*

## E1.1 Cosa simula

Che cosa fa uno scoppio a ciò che ha intorno. Il **soffio** rompe ciò che è vicino; le **schegge** arrivano più lontano e passano o no la
pelle di un bersaglio secondo massa, velocità e spessore; dietro la pelle stanno dei **componenti** (motore, serbatoio, equipaggio,
elettronica, munizioni) che si danneggiano e si perdono un colpo alla volta. Il carburante forato può prendere fuoco, le munizioni
colpite cuociono e scoppiano più tardi, il fuoco passa da una casa all'altra e corre nei prati secondo l'umidità, il vento e il pendio.
Le incendiarie accendono una striscia; il combustibile-aria fa una nube che scoppia tutta insieme. Tutto viene dal seme: lo stesso volo
si rivede uguale.

## E1.2 Stato

| Parte | Stato | Da quando |
|---|---|---|
| Soffio di Kingery-Bulmash, soglie per classe di corpo, crolli, crateri, fuoco a celle, cotture a ritmo | *nel gioco*, regola spenta | nodi 42–43, 0.42–0.43 |
| Tabelle per distanza per il sito I-HAWK, le colonne e il Prizrak | *nel gioco*, regola spenta | nodi 5, 10, 43 |
| Testata intera dai dati dell'arma: Fisher, Gurney, Mott per quantili, THOR, spessore equivalente | *nel gioco* | nodo 74, 0.74.0 |
| Sagome a componenti per siti, colonne, corpi del mondo con schegge, traffico e Prizrak in volo | *nel gioco* | nodo 74 |
| Cratere dalla profondità dello scoppio, camouflet, scoppio confinato dentro un corpo, hangar perforato | *nel gioco* | nodo 74 |
| Nube del combustibile-aria; striscia delle incendiarie | *nel gioco*; dalla 0.76.0 l'ODAB-500P e le incendiarie (ZB, ZAB, FZAB) si sganciano armate come bombe libere e frenate (volume 1, capitolo 9, §9.10) | nodo 74; sgancio dal nodo 76 |
| Fuoco dei prati e dei boschi con Rothermel e i modelli di Anderson | *nel gioco* | nodo 74 |
| Esplosioni secondarie e cotture col processo unico | *nel gioco* | nodo 74 |
| Effetto grafico per evento (suolo, aria, acqua, nube, incendiaria) | *nel gioco*, solo disegno | nodo 74 |
| Cariche cave delle sottomunizioni, cassette | *fuori* (registro di `docs/07` §7, decisione dell'utente dell'8/11/2026) | — |
| Proietti del cannone sul bersaglio (perforanti, esplosivi incendiari) | *nel gioco* dalla 0.79: OFZ e BR con la loro testata nel motore delle schegge e del soffio; BT e aerei con regole di gioco dichiarate (sotto) | 0.79.0 |
| Anelli di barre degli aria-aria contro gli aerei | *nel gioco* nella difesa; dalla 0.81 i missili aria-aria del Prizrak decidono l'esito sull'aereo con una probabilità sulla distanza dello scoppio, non con le schegge sulle sagome (capitolo D3, §D3.3.6) | nodi 74 e 81 |

La regola è `effetti_074` in `RegoleVolo`: accesa di serie, spenta per i nastri di prima della 0.74 (`ScenaReplay`), non scritta sul
nastro. Spenta, ogni cosa va come alla 0.73: tabelle per distanza, `p_schegge`, TNT della KAB a 159 kg.

## E1.3 Il modello

### E1.3.1 La testata

`Testata::di` legge dalla sezione `[testata]` dell'arma l'esplosivo vero C, l'involucro M e, se ci sono, la RE, il √(2E) di Gurney e la
parete. Due pesi di TNT (16 §2.2):

    W_aria    = C · RE · (0,6 + 0,4 / (1 + 2M/C))          (correzione di Fisher)
    W_cratere = C · RE

Se l'arma non dice la RE, la RE si ricava dal TNT della 0.73 (`massa_esplosivo_kg`), così che W_aria resti uguale. Per tutte le armi del
lotto è così, salvo la KAB-500L, che dice la sua (§E1.4.1).

**Schegge.** Velocità iniziale di Gurney per un cilindro e numero di Mott (16 §2.7):

    V0  = √(2E) / √(M/C + 1/2)
    M_A = B · t^(5/6) · d^(1/3) · (1 + t/d)       N0 = M / (2·M_A²)

con t la parete e d il diametro interno. B = 3,8 per il TNT e 2,70 per la Composizione B. Le masse **non si estraggono a caso**: la
scheggia di posto i ha √m_i = M_A·ln(N0/i) (31 §2.1 a), e il motore divide i posti da 1 a N0 in 16 classi di uguale ampiezza
logaritmica, ognuna col suo numero di schegge e la massa a metà classe. Così le grosse, poche e pericolose, hanno classi loro.

**La fascia.** Il 65% delle schegge esce in una fascia di ±15° attorno al piano normale all'asse dell'ordigno, il resto sul resto della
sfera (16 §2.7). La velocità dell'ordigno rispetto al bersaglio si somma a quella di Gurney e piega la fascia in avanti dell'angolo
atan(v/V0). Un bersaglio grande, vicino, sta in parte dentro e in parte fuori: conta la parte del suo ingombro angolare che cade nella
fascia. La densità a distanza R è

    n = N · [ f · 0,65 / sin 15° + (1 − f) · 0,35 / (1 − sin 15°) ] / (4πR²)

con f la parte del bersaglio nella fascia. Una bomba che cade in verticale fa una fascia orizzontale; un missile che insegue manda la
fascia avanti, e il bersaglio davanti al muso, sull'asse, ne prende poche.

**Il volo delle schegge.** v(R) = v0·exp(−R/L), L = 2m/(ρ·A), A = 0,0047·m^(2/3) (16 §2.7, Cd = 1). La densità dell'aria è quella
dell'ISA alla quota dello scoppio: in quota le schegge vanno più lontano.

**THOR.** Il limite balistico e la velocità residua delle equazioni THOR del 1961 (31 §2.2), per acciaio dolce e duro, alluminio, titanio,
magnesio e acciaio cementato:

    V50 = 10^c1 · e^α1 · m^β1 · (sec θ)^γ1
    Vr  = V − 10^c · e^α · m^β · (sec θ)^γ · V^λ

(e in pollici, m in grani, V in ft/s; il motore converte). Le schegge naturali sono meno compatte dei cilindri di THOR: lo spessore da
passare si moltiplica per 1,25 (31 §2.2, PROPOSTA). Gli altri materiali si convertono in acciaio dolce equivalente dividendo per un
fattore: alluminio 2,1, calcestruzzo armato 4,5, calcestruzzo e mattoni 6, legno 11, terra 13, terra satura 26, neve 60, vetro 3 (31 §2.3).

### E1.3.2 Il bersaglio: sagoma e componenti

Una **sagoma** (`data/danni/sagome.toml`) ha una pelle (metallo e spessore), un'area esposta (o quella che viene dal volume del corpo,
come alla 0.73) e dei componenti. Ogni componente ha la sua parte dell'area, la protezione dopo la pelle in mm d'acciaio, la P(k|h), se
sta fuori dalla pelle, e che cosa fa la sua perdita. Per ogni classe di schegge:

1. i colpi attesi sulla sagoma: λ = n·A, un decimo dietro un riparo (16 §2.5);
2. la velocità all'arrivo; sotto 79 J la scheggia non conta (16 §2.7);
3. THOR sulla pelle, poi THOR sulla protezione del componente; se arriva con 79 J o più, il componente prende λ·parte.

I colpi su un componente si contano rovesciando la Poisson con un solo numero tratto dal seme, e si applicano **uno alla volta**: un
componente sano colpito si perde con la sua P(k|h), altrimenti resta danneggiato; uno danneggiato si perde con il doppio (31 §5.1).
Gli stati restano: un secondo scoppio trova i componenti come li ha lasciati il primo. Le perdite fanno l'esito:

| Effetto del componente perso | Esito |
|---|---|
| mobilità, armi, sensori, equipaggio | **fuori uso** (M-kill, F-kill; per un radar F-kill è fuori uso) |
| munizioni | fuori uso; nel 65% dei casi incendio o scoppio (31 §5.2): **distrutto**, e le cotture |
| struttura, pilota | **distrutto** |
| carburante forato | l'innesco del 31 §4.2, per ogni colpo; acceso: **distrutto**, e il fuoco |
| sistema (Prizrak) | un colpo a quel sistema di `SistemiAereo`, che fa da sé il resto (capitolo B2) |

Il soffio resta quello della 0.73 (`DanniCorpi::esito`, soglie di `corpi.toml`). Un corpo è fuori uso se il soffio lo fa grave o
crollato, o se lo dicono i componenti; danneggiato se l'uno o gli altri l'hanno toccato.

### E1.3.3 Dove è scoppiata

- **Profondità** (D2, Young): il cratere viene da W_cratere e dalla profondità λ = h/W^(1/3) (16 §6.1): k = 0,8 al contatto, sale fino a
  1,35 a λ = 0,45, poi cala; oltre λ = 1 è un **camouflet**, senza conca. D = k·W^(1/3)·f_terreno.
- **Dentro un corpo** (ha passato un tetto o una parete): lo scoppio è confinato. Le soglie di quel corpo valgono un terzo (STIMA,
  16 §3.4), e agli altri le schegge non escono (riparo). Un hangar rinforzato perforato scoppia dentro qualunque sia la carica.
- **In aria** (prossimità, quota): niente cratere, la palla di fuoco senza colonna di terra.

### E1.3.4 Combustibile-aria e incendiarie

**Nube** (16 §2.11): la BLU-73 con 34 kg fa 18 × 2,4 m; a forma fissa ogni misura va con la radice cubica della massa. Dentro la nube la
pressione è 1800 kPa, uguale dappertutto; fuori cala come lo scoppio di W kg di TNT che parte dal bordo, senza salti. Il corpo prende la
pressione del suo bordo vicino. *Correzione al dossier 16*: il 16 dava 40–45 m per 193 kg scalando l'area; scalando il volume sono circa
32 m.

**Incendiaria** (16 §2.10): niente soffio. Una striscia di 30 × 115 m per 200 kg di riempimento, che va con la radice della massa,
lungo la direzione di volo. Le celle che bruciano dentro la striscia si accendono nel 90% dei casi; i corpi che bruciano e gli aerei
prendono fuoco con le probabilità della sottomunizione incendiaria del 31 §4.2 (0,6 e 0,7). La pioggia ne spegne due terzi. Il
fuoco dura 5–10 minuti.

### E1.3.5 Il fuoco dei campi: Rothermel

Ogni 30 s il fronte prova a passare da una cella alle quattro vicine. La velocità è quella di Rothermel nella forma ridotta (31 §4.6):

    R = R_rif · η_M(r) / η_M(r_rif) · (1 + φ_w + φ_s) / (1 + φ_w,rif)
    η_M(r) = 1 − 2,59·r + 5,11·r² − 3,52·r³,  r = umidità del morto / umidità d'estinzione
    φ_w = C·U^B·(β/β_op)^(−E),  φ_s = 5,275·β^(−0,3)·tan²φ

con R_rif la velocità del modello di Anderson all'8% e 8 km/h. U è il vento verso la cella nuova a mezza fiamma (0,4 di quello a 10 m
all'aperto, 0,15 sotto le chiome); φ il pendio verso la cella. La probabilità di passare in 30 s è R·0,5 min / lato della cella. Prati e
campi sono il modello 1 (erba corta, 26 m/min), le conifere l'8 (0,5 m/min), le latifoglie il 9 (2,5 m/min).

L'umidità del combustibile morto è PROPOSTA DI GIOCO: 5% nel pieno dell'estate, 25% con la stagione umida, 40% con la pioggia.
Sopra l'umidità d'estinzione il fronte non avanza: a ottobre l'erba (12%) non lo porta, la lettiera di conifere (30%) sì, piano;
con la pioggia niente.

### E1.3.6 Esplosioni secondarie: il processo unico

Ogni cosa che brucia con munizioni o carburante ha un processo (31 §4.7): il primo evento viene dall'inizio del fuoco, i successivi dal
precedente, ognuno con un suo u = hash(seme, oggetto, numero d'evento). Niente dipende dal passo o dall'ordine.

| Genere | Primo evento | Poi |
|---|---|---|
| testata nel fuoco di carburante | lognormale, mediana 3 min, 10% a 90 s (*Forrestal*, 31 §4.4) | tasso del genere |
| munizioni di un mezzo | lognormale, mediana 4 min, 10% a 2 min (31 §4.3) | 0,3 al minuto |
| deposito di munizioni | tasso costante dall'inizio, 12% al minuto (16 §5.9: 5–20%) | lo stesso |
| serbatoio | lognormale, mediana 10 min, 10% a 5 min (STIMA) | 10% al minuto |

Fra un evento e l'altro: t + (−ln(1 − u))·60/tasso.

### E1.3.7 Il Prizrak in volo

Lo scoppio di un MIM-23B: le schegge della sua testata con la fascia piegata dalla velocità del missile rispetto al Prizrak, sulla sagoma
`prizrak` (45 m², ingombro 20 m, pelle come 2 mm d'alluminio). I componenti sono i sistemi del capitolo B2 (motori, idraulica, serbatoi,
rivestimento, torretta, baia), più il pilota e la struttura. Un colpo a un sistema è un colpo di `SistemiAereo`, con le sue catene (fuoco,
perdite, giri); un colpo alla struttura va a una zona della struttura del nodo 58; il pilota perso è l'aereo abbattuto. Le barre
continue tagliano la struttura dentro il loro anello (3,5 m per l'R-73, scalato con la radice cubica della carica) nell'80% dei casi.

## E1.4 Parametri

### E1.4.1 Il TNT della KAB-500L

| Grandezza | Valore | Fonte e confidenza |
|---|---|---|
| Testata | 360 kg | dossier 29 §1 [A] |
| Esplosivo C, involucro M | 180 + 180 kg | STIMA [B]: M/C = 1, bomba d'uso generale (16 §2.2: 1–1,5) |
| RE, √(2E) | 1,1; 2,70 km/s | Composizione B, 16 §2.2 [M] e §2.7 [A]; il riempimento è STIMA |
| Parete | 15 mm | la riga di Mott del 16 §2.7, STIMA |
| W_aria | **145 kg** (prima 159) | CALCOLO, 29 §5.6: 117–145 |
| W_cratere | 198 kg | CALCOLO |
| Schegge | V0 2205 m/s, M_A 0,061, circa 24 000 | CALCOLO |

La scelta: M/C = 1 è l'estremo della forchetta che si scosta meno dalla 0.73, e il cratere al contatto resta 4,7 m.

### E1.4.2 Testate (CALCOLO dai file)

| Arma | C / M (kg) | W_aria | V0 (m/s) | N0 | Note |
|---|---|---|---|---|---|
| FAB-500M-62 | 200 / 300 | 140 | 1725 | circa 17 000 | parete del 4% del diametro, STIMA |
| KAB-500L | 180 / 180 | 145 | 2205 | circa 24 000 | §E1.4.1 |
| MIM-23B | 36 / 38 | 30 | 2150 | circa 6400 da 6 g | parete 9 mm, CALCOLO su ipotesi [B] |
| ODAB-500P | 150 di combustibile | 230 | — | — | nube di 30 × 4 m |
| ZAB-500Sh | 195 di riempimento | — | — | — | striscia di 30 × 113 m |
| R-73 | 2,45 / 4,95 | 1,8 | — | — | barre, anello di 3,5 m |

### E1.4.3 Sagome

Tutti i valori di `data/danni/sagome.toml` sono STIMA [B] dentro le forchette del 31 §5.2–5.3; gli unici P(k|h) pubblici sono quelli
dell'A-20 (motore 0,3, attuatore 0,35, idraulica 0,5 [M]).

| Sagoma | Pelle | Componenti principali (parte, P(k\|h)) |
|---|---|---|
| carro | acciaio duro 80 mm | equipaggio 0,15/0,55; munizioni 0,10/0,20; gasolio 0,15; motore 0,20/0,40; torretta 0,15/0,30; cingoli e ottiche fuori |
| cingolato | alluminio 35 mm | truppa 0,30/0,65; munizioni 0,05/0,30; gasolio 0,10; motore 0,15/0,50; armi 0,10/0,40; cingoli fuori |
| camion | acciaio 1,5 mm | autista 0,08/0,50; motore 0,15/0,40 dietro 3 mm; gasolio 0,04; gomme fuori 0,10/0,10 |
| antenna | alluminio 2 mm | riflettore fuori 0,50/0,30; elettronica 0,25/0,35 |
| shelter | alluminio 2 mm | elettronica 0,45/0,35; operatori 0,15/0,50 |
| generatore | acciaio 2 mm | motore 0,45/0,40; gasolio 0,10; alternatore 0,20/0,35 |
| lanciatore | acciaio 3 mm | missili fuori 0,40/0,30 (munizioni); meccanismo 0,30/0,35 |
| aereo a terra | alluminio 1,5 mm | motori 0,15/0,30; serbatoi JP-8 0,35; avionica 0,10/0,35; struttura 0,30/0,03 |
| traliccio | — | cavi fuori 0,30/0,30; aste fuori 0,50/0,02 dietro 6 mm |
| prizrak | alluminio 2 mm | i sistemi di B2, pilota 0,02/0,70, struttura 0,06; efficacia 0,047 |

**Innesco** (31 §4.2): gasolio freddo 0,02 per scheggia lenta e 0,05 veloce (sopra 1000 m/s), JP-8 e cherosene 0,04 e 0,10, JP-4 e
benzina 0,15 e 0,30; per un colpo incendiario 0,6, 0,7 e 0,9.

**L'efficacia del Prizrak, TARATURA, PROPOSTA DI GIOCO.** Con Gurney e Mott la testata del MIM-23B manda sul Prizrak, a 15 m nella
fascia, circa 90 colpi che passano la pelle. La 0.73 ne dava 4 a quella distanza (`colpi_numero` di `prizrak.toml`), e il dossier 06 §7.5
vuole r_50 = 10–15 m [B]. L'efficacia dice quale parte dei colpi raggiunge qualcosa che conta; 0,047 dà 4 sistemi colpiti a 15 m nella
fascia, meno di 2 davanti al muso, meno di 1 a 50 m (la prova la controlla). A 1, la fisica sola, il MIM-23B rovinerebbe quasi sempre
il Prizrak fino a 30–40 m.

**Il pilota di prova** (decisione dell'utente dell'8/11/2026): dal nodo 74 vola con «non ti abbattono». Coi danni veri il primo MIM-23B, a
11 m, gli incendia il motore 1, che esplode un minuto dopo: una prova a parte controlla proprio questo volo (FALLITA). Con «non ti abbattono»
il motore esploso resta spento e il pilota rientra su un motore: PARZIALE, voto 3, 30.544 passi, impronta CFDB6DAE5E08FE1B.

## E1.5 Cosa si sente in gioco

- La KAB rompe l'HPI che ha sotto, il generatore accanto; le schegge toccano tutta la batteria, e il PAR a 50 m cade più spesso di
  prima. Il CWAR e i lanciatori lontani restano spesso solo danneggiati: la sezione B di solito resta.
- Un missile che vi scoppia a 10–15 m quasi sempre vi colpisce qualcosa: un motore che prende fuoco, un serbatoio forato. Il fuoco al
  motore va spento (pagina STAT, capitolo 3): in un minuto il motore esplode.
- Un camion a 100 m da una bomba da 500 kg prende qualche scheggia; un carro a 30 m quasi niente, salvo cingoli e ottiche.
- Un corazzato colpito che brucia cuoce le sue munizioni minuti dopo, a lampi isolati; un deposito scoppia a rosario per ore.
- D'estate un prato acceso col vento corre; a ottobre no; nelle abetaie il fuoco cammina mezzo metro al minuto.

## E1.6 Limiti noti

- Le schegge sono per classi di massa, non per raggi con la loro direzione: niente ombra di un corpo su un altro oltre agli schermi.
- Il soffio non ha impulso né riflessioni, e non cambia con la quota (Sachs c'è nella libreria, non nel danno).
- Le sagome non hanno geometria: ogni componente è una parte dell'area da tutte le direzioni.
- Nessuna carica cava, nessuna cassetta (decisione dell'utente).
- **I proietti del cannone (0.79.0).** Un OFZ o un BR armato che tocca il suolo, un corpo del mondo, un mezzo o un elemento di un sito
  scoppia lì con la sua testata (38 g e 11 g di TNT equivalente, le schegge di Gurney e Mott dal suo involucro) e passa per lo stesso
  motore delle bombe: soffio per classe, schegge sulle sagome a componenti, munizioni e carburante. Tre differenze, tutte dichiarate:
  niente cratere e niente strada interrotta; l'erba e il bosco secchi si accendono 2 volte su 100 (STIMA: l'OFZ è anche incendiario);
  la difesa di un sito è toccata solo se il colpo cade entro 60 m da un suo elemento (un proietto in un campo non libera le armi di
  nessuno; la raffica sentita mette in allerta). Dove il motore non arriva valgono regole di gioco, STIMA: il **BT** senza carica mette
  fuori uso un mezzo 3 volte su 10 se fora la sua corazza (20 mm a 700 m/s, con la velocità alla 1,43; corazza 3 mm per camion e
  cisterne, 12 per i cingolati leggeri, 100 per i carri); un **aereo** preso da un OFZ armato cade una volta su tre se è piccolo, una su
  otto se è grande, la metà con un perforante o un colpo non armato. Limite noto: per il motore un mezzo «fuori uso» è un relitto,
  quindi anche un carro può esserlo dopo colpi da 30 mm alle sue parti esterne (ottiche, cingoli; dalla 0.82.0 il carro resta
  immobilizzato, sotto). Alla 0.79 i caccia della reazione colpiti si contavano e non cadevano; dalla 0.82.0 (regola `nato_082`, D49)
  il colpo che basterebbe li fa cadere e il primo che non basta li manda a casa danneggiati (`volo_cannone.cpp:471`).
- **Sul Prizrak (0.79.0).** L'autoaccensione del colpo in camera dà un colpo alla radice dell'ala sinistra, blocca lo sportello e 3
  volte su 10 colpisce il motore sinistro; una scheggia su quattro di quelle che prendono la radice dell'ala sinistra guasta lo
  sportello (STIMA).
- Le colonne non hanno ancora il fuoco delle incendiarie, solo quello delle loro schegge.
- Rothermel è il fuoco di superficie: niente fuoco di chioma. Nelle abetaie (modello 8, 0,5 m/min) un fronte non esce dalla sua cella
  in un quarto d'ora nemmeno d'estate; alla 0.73 ci andava a 5 m/min.
- L'efficacia del Prizrak è una taratura, non un dato.

## E1.7 Casi di prova

Gli stessi di `engine/test/prove_effetti.cpp`:

| Caso | Ingresso | Atteso |
|---|---|---|
| Fisher | C 200, M 300 | 0,70 |
| Gurney | FAB-500, KAB-500L (TNT), OFAB-250 | 1725, 1844, 1600 m/s |
| Mott | FAB-500 TNT 12/376 mm | M_A 0,071, N0 circa 30 000, circa 7300 oltre i 10 g |
| Rallentamento | 10 g, 1700 m/s, 100 m | 380–520 m/s, oltre 79 J |
| THOR | 10 g, acciaio, 1200 m/s; 10 g dopo 6 mm a 700/1200/1800 | 14,3 mm; 150/640/1240 m/s |
| Equivalenza | 380 mm di calcestruzzo | 63 mm d'acciaio |
| Sachs | 30 kg a 10 km | a pari Z circa 4 volte meno |
| Nube | BLU-73; ODAB-500P | 18 × 2,4 m; pressione continua al bordo |
| Rothermel | η_M a r = 0,2/0,4/0,8/1 | 0,66/0,56/0,40/0 |
| Cottura | mediana 180 s, decimo 90 s | u = 0,5 → 180 s, u = 0,1 → 90 s |
| Cratere | FAB-500, W_cr 250 kg a 0/3/6,5 m | 5,0 m; 8,5 m; camouflet |
| Sagome | KAB-500L contro camion e carro a 30 m | camion colpito, carro solo fuori |
| Prizrak | MIM-23B a 15 m nella fascia | 4 sistemi colpiti attesi |
| Scena | KAB sull'HPI A | HPI fuori uso, schegge su più elementi, due corse uguali |
| Scena | ODAB-500P sull'HPI | HPI fuori uso |
| Scena | otto case colpite, mezzo minuto dopo | danni, fuochi e impronta uguali in due corse |
| Scena | prato acceso a luglio, ottobre, con la pioggia | luglio più di una cella; ottobre e pioggia una |
| Scena | «Porta aperta» col pilota di prova e i danni veri | MIM-23B a 11 m: fuoco al motore 1, motore 2 e T1 colpiti; il motore esplode 60 s dopo; FALLITA |

## E1.8 Fonti

Dossier 16 §2.2 (TNT e Fisher), §2.3 (Sachs), §2.5 (schermi), §2.6 (soglie), §2.7 (Gurney, Mott, rallentamento, letalità), §2.10
(incendiarie), §2.11 (combustibile-aria), §2.12 (testate antiaeree), §3 (mezzi), §5.9 (fuoco e secondarie), §6.1 (crateri), §7.6
(effetti); dossier 27 §3–4 (danno a stadi); 29 §5.6 (TNT della KAB-500L); 31 §2 (quantili di Mott, THOR, spessori equivalenti), §4
(combustibili, innesco, cotture, Rothermel, processo unico), §5 (componenti).

## Aggiunta della 0.82.0: le armi della NATO sul Prizrak, e il carro immobilizzato

*Nodo 82, regola `nato_082`. Il dettaglio è nel capitolo E4, §E4.9.5 e §E4.9.6; qui quel che riguarda il danno.*

- **Le testate dei missili NATO** (AIM-9, AIM-7, Sky Flash, Nike, Patriot, Roland, Chaparral) fanno sul Prizrak quel che fa il
  MIM-23B: le schegge di Gurney e Mott sulla sagoma a componenti `prizrak`, con la fascia piegata dalla velocità relativa, e
  l'anello delle barre continue dove la testata le ha (`ArmiNato::esito_scoppio`, `danno_prizrak`, in `nato_armi.cpp`). Gli stati
  dei componenti li tiene `ArmiNato` per conto suo, separati da quelli del MIM-23B in `DifesaAerea`: la progressione vera la fa
  `SistemiAereo`, colpo per colpo.
- **Il soffio in quota.** In più, per le armi del nodo 82: la sovrappressione di Sachs (§ del soffio in quota) alla distanza
  dello scoppio. Sopra 40 kPa l'aereo è perso; sopra 12 kPa due colpi alla cellula. Le soglie sono STIMA dentro le fasce del
  dossier 16 §2.5 per un aereo all'aperto (10–15 kPa pannelli e tettuccio, 30–50 kPa distrutto). Il MIM-23B non ce l'ha: è
  rimasto com'era.
- **Il colpo che tocca** (`colpo_diretto`): un proietto di cannone, lo Stinger, il Redeye. La testata, se c'è, scoppia a mezzo
  metro dal centro della sagoma e manda le sue schegge; il corpo del colpo vale un colpo sulla sagoma, che trova un componente
  con la probabilità della sua parte d'area. Tocca se la traiettoria passa dentro il disco della sagoma: √(45 m²/π) = 3,8 m
  (STIMA: un disco uguale da ogni lato).
- **La palla delle armi individuali** (`colpo_palla`): mezzo colpo sulla sagoma (STIMA).
- **I pezzi a corto raggio della NATO** non hanno ancora una sagoma: uno scoppio li mette fuori uso sopra 50 kPa
  (`ArmiNato::colpo_a_terra`, STIMA).
- **D37, il carro immobilizzato** (`Colonne::colpo`, `calibro_leggero`). Un corazzato messo fuori uso solo nei componenti
  esterni da una testata sotto i 40 mm resta intero: `Mezzo::immobilizzato`, fermo, con la colonna ferma dietro di lui; il
  registro dice «IMMOBILIZZATO», il rapporto del cannone conta `mezzi_immobilizzati`. Il soffio di una bomba, o la perdita del
  mezzo (equipaggio, munizioni), fanno il relitto come prima. Nella prova un M1 sotto 400 colpi da 30 mm sulla scocca resta
  immobilizzato; alla 0.81 diventava un relitto.
