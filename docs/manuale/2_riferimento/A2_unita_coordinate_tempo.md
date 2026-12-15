# A2 — Unità, coordinate, tempo, astronomia

## A2.1 Cosa simula

Questo capitolo dice in che lingua parlano i numeri della simulazione: in che unità sono scritti, dove sta lo zero del
mondo e da che parte vanno gli assi, come si passa dalla latitudine e longitudine di un faro ai metri del piano, che ora
è e che giorno, e dove stanno il Sole e la Luna. Non c'è un modello da pilotare: c'è la cornice in cui tutti gli altri
modelli si scrivono. Per chi gioca conta soprattutto l'ultima parte: la notte, la Luna e l'eclissi del 17 ottobre 1986
sono quelle vere.

## A2.2 Stato

*Nel gioco, scritto alla 0.72.6 (8/11/2026), riletto alla 0.104.0 (15/12/2026).*

| Parte | Nodo e versione | Dove nel codice |
|---|---|---|
| Unità SI e assi del volo | nodo 3 (0.3.0) | `engine/nucleo/include/nucleo/volo.hpp`, `engine/nucleo/src/volo.cpp` |
| Piano locale e file `.ter` | nodo 3; teatro 3×3 dal nodo 17 (0.17.0) | `engine/nucleo/src/terreno.cpp`, `tools/terreno/` |
| Passo fisso a 60 Hz | nodo 1 | `engine/nucleo/include/nucleo/orologio.hpp` (il motore è il capitolo A1) |
| Posizione del Sole | nodo 28 (0.28.0) | `engine/app/sole.hpp`, `posizione_sole` |
| Luna, lux, eclissi | nodo 34 (0.34.0) | `sole.hpp`: `posizione_luna`, `lux_sole`, `lux_luna`; `data/scenari/luce.toml` |
| Cielo che va avanti in volo | nodo 35 (0.35.0) | `VoloProva::aggiorna_cielo`, `passo_notte` in `engine/app/volo_prova.cpp` |
| Orologio del teatro e data sull'ordine | nodo 28; data che cambia dal nodo 34 | `StatoTeatro::orologio_h`, `DatiMissione::quando` in `engine/app/missione.cpp` |

*Non ci sono*: la prua magnetica, l'ora di Mosca, l'ora legale, una data fuori da ottobre–novembre 1986 nelle missioni
(§A2.6). Il terreno in sé è al capitolo E3; il meteo e il termico, che usano la stessa data e la stessa ora, al
capitolo E2.

## A2.3 Il modello

### A2.3.1 Le unità

Dentro la simulazione tutto è **SI**: metri, secondi, chilogrammi, kelvin (o °C per l'aria), radianti nei conti.
Le eccezioni sono poche e sempre dichiarate nel nome:

| Dove | Unità | Esempio |
|---|---|---|
| Stato del volo (`StatoVolo`) | m, m/s, rad/s, quaternione | `x`, `y`, `z`; `u`, `v`, `w`; `p`, `qr`, `r` |
| Angoli che escono dall'aereo | **gradi** | `Aereo::prua()`, `beccheggio()`, `rollio()` |
| File di `data/` | quella del suffisso | `rsbn_portata_km`, `batteria_min`, `ark_errore_gradi`, `f_ghz`, `potenza_w`, `tas_kt` |
| Caricamento | si converte subito in SI | `DatiAvionica::carica`: `_km` × 1000, `_min` × 60 (`engine/app/avionica.cpp`) |

**I display** parlano come il cockpit sovietico del 1986, in metrico:

| Grandezza | Sul display | Conversione |
|---|---|---|
| Velocità indicata | km/h (HUD, strumenti) | v [m/s] × 3,6 |
| Quota, altezza radar | m | — |
| Variometro, vento sulla pagina NAV | m/s | — |
| Distanze | km con un decimale | m / 1000 |
| Prua, rilevamenti | gradi interi, 0–360 | — |
| Ore | hh:mm:ss | `VoloProva::orologio` |

**Piedi e nodi** compaiono solo dove parla la NATO o il traffico civile: le radio (`engine/app/radio.cpp`: «QUOTA 3500
PIEDI», «LIVELLO 290», il vento in nodi, il QNH in hPa), il traffico aereo e l'E-3 (`tas_kt`). Le costanti:

    1 ft = 0,3048 m        1 NM = 1852 m        1 kt = 0,51444 m/s

### A2.3.2 Gli assi

Ci sono due terne, legate dal quaternione d'assetto (`engine/nucleo/include/nucleo/volo.hpp`).

| Terna | Origine | Assi | Usata da |
|---|---|---|---|
| **Assi corpo** | baricentro dell'aereo | x avanti, y a destra, z in basso | velocità `u, v, w`, velocità angolari `p, q, r`, forze, firma, torretta |
| **NED** (nord, est, giù) | baricentro | nord, est, giù | solo nei conti dell'assetto |
| **Piano locale** del terreno | centro del teatro, 50,6° N 9,9° E, quota 0 | **x verso est, y verso nord, z verso l'alto** | posizione di tutto: aereo, siti, fari, punti di rotta, nubi |

Il quaternione `q = (q0, q1, q2, q3)`, con q0 scalare, porta dagli assi corpo al NED. La matrice NED → corpo è quella
classica (struttura `Dcm` in `engine/nucleo/src/volo.cpp`). La velocità nel piano locale:

    (v_nord, v_est, v_giù) = Cᵀ · (u, v, w)
    dx/dt = v_est + vento_est      dy/dt = v_nord + vento_nord      dz/dt = −v_giù

Il quaternione si integra col metodo di Runge-Kutta del quarto ordine (RK4) a sotto-passi di 1/120 s e si
**rinormalizza** a ogni sotto-passo (`Aereo::passo`). Gli **angoli di Eulero** si ricavano solo per leggerli,
nell'ordine prua–beccheggio–rollio (`Aereo::prua`, `beccheggio`, `rollio`):

    ψ (prua)       = atan2(2(q0·q3 + q1·q2), 1 − 2(q2² + q3²))     da 0 a 360°, dal nord in senso orario
    θ (beccheggio) = asin(2(q0·q2 − q3·q1))                         positivo a muso in su
    φ (rollio)     = atan2(2(q0·q1 + q2·q3), 1 − 2(q1² + q2²))     positivo con l'ala destra in basso

All'inverso, `quaternione(ψ, θ, φ)` serve solo a mettere l'aereo in volo (`Aereo::inizia`). Il volo vive di
quaternione: non c'è il blocco cardanico a ±90° di beccheggio, che resta solo nella lettura degli angoli. La dinamica
è al capitolo B1.

**Le direzioni nel piano.** Tutti i rilevamenti e le prue del gioco si contano allo stesso modo: dal nord, in senso
orario, `atan2(Δx, Δy)`. Il vento si conserva **verso dove va** (`Aereo::vento()`, componenti est e nord in m/s) e si
scrive **da dove viene**, come fanno i meteorologi: «VENTO 240/12» sulla pagina NAV è `atan2(−v_est, −v_nord)`, in
gradi, e il modulo in m/s (`engine/app/volo_mfd.cpp`, pagina NAV).

**La prua è vera.** Nel piano locale il nord è l'asse y dappertutto (§A2.3.3), e la prua dell'HUD, della pagina NAV e
della bussola è quella vera. Non c'è una prua magnetica né una declinazione: nel 1986, nell'Assia orientale, la
declinazione era dell'ordine di un grado verso ovest (STIMA, da controllare sul modello IGRF), meno
dell'errore di una bussola a tratti (capitolo C7).

**La quota.** `z` è la quota sul livello del mare. Le quote del terreno sono sul geoide EGM2008 (formato del file,
§A2.3.4); l'aereo usa la stessa `z`, e l'atmosfera standard internazionale (ISA) si calcola su di essa (capitolo
B1). L'altezza sul suolo è `z − Terreno::quota(x, y)`: è quella del radioaltimetro (capitolo C7) e del Relyef.

### A2.3.3 Dalla latitudine e longitudine al piano, e ritorno

I dati geografici (luoghi, fari, punti di rotta, partenza delle missioni) sono scritti in gradi del sistema geodetico
WGS84, quello dei GPS. Il motore li porta nel piano locale con una **proiezione equirettangolare** attorno al centro del
teatro (`Terreno::metri` e `Terreno::gradi` in `engine/nucleo/src/terreno.cpp`):

    x = (λ − λc) · cos(φc) · R          verso est
    y = (φ − φc) · R                     verso nord
    φ = φc + y / R        λ = λc + x / (cos(φc) · R)

con φ e λ latitudine e longitudine in radianti, φc = 50,6° e λc = 9,9° il centro, scritti nell'intestazione di
`quote.ter`, e R = 6 371 000 m, il raggio medio della Terra sferica (`R_TERRA`, `terreno.cpp:19`). Il coseno è quello
del centro, **fisso**: le linee di longitudine costante sono rette verticali, quelle di latitudine costante rette
orizzontali, e il nord del piano è il nord vero in ogni punto.

**L'errore.** Il piano è esatto lungo i meridiani e lungo il parallelo di 50,6°. Altrove sbaglia in est-ovest del
rapporto fra il coseno della latitudine vera e quello del centro, più la differenza fra la sfera e l'ellissoide:

| Latitudine | Scala est-ovest del piano | 1° di longitudine: piano | sull'ellissoide WGS84 | Errore |
|---|---|---|---|---|
| 48,95° (bordo sud) | 1,035 | 70 579 m | 73 172 m (a 49°) | −3,5% |
| 50,6° (centro) | 1,000 | 70 579 m | 70 800 m | −0,3% |
| 52,25° (bordo nord) | 0,965 | 70 579 m | 68 372 m (a 52,2°) | +3,2% |

Calcolo fatto per questo capitolo sull'ellissoide WGS84, integrato a passi: non è nel codice né nelle prove. In nord-sud l'errore è dello 0,04%. Gli
angoli si deformano con la scala: un rilevamento di 45° ai bordi nord e sud del teatro è sbagliato di circa 1°. Il
README di `tools/terreno/` lo dice: «circa 3,5%» ai bordi, lasciato com'è dal nodo 17.

Dentro il gioco l'errore non si vede: le quote del terreno, i luoghi e i fari passano tutti per la stessa proiezione, e
il mondo è coerente con sé stesso. Si vede solo confrontando una distanza del gioco con una carta vera: Fulda–RSBN di
Zerbst fa 237,4 km nel piano e 236,0 sull'ellissoide (+0,6%, CALCOLO).

### A2.3.4 Il teatro 3×3 e i file `.ter`

Il teatro di Fulda è il riquadro della slice (dossier 08 §4.1) al centro e otto riquadri uguali attorno, dal nodo 17:
da 48,95° a 52,25° N e da 7,35° a 12,45° E. La griglia è di celle quadrate da 90 m allineate agli assi del piano, con
la **riga 0 a nord** e la **colonna 0 a ovest**; il centro della cella (riga r, colonna c) è

    x = x₀ + 90·c        y = y₀ − 90·r

Due file binari little endian li scrive `tools/terreno/costruisci_fulda.py`: `quote.ter` (firma `TER1`) e `suolo.ter`
(`SUO1`); i metadati in `terreno.toml`. L'intestazione di `quote.ter`, letta da `Terreno::carica` e riletta per questo
capitolo dal file della 0.72.6:

| Campo | Tipo | Valore a Fulda |
|---|---|---|
| colonne × righe | u16 × u16 | 4000 × 4078 (360 × 367 km) |
| lato della cella | f32 | 90 m |
| φc, λc | f64 | 50,6°, 9,9° |
| x₀, y₀ (centro della cella nord-ovest) | f32 | −179 955 m, 183 465 m |
| scala, offset | f32 | 0,1 m, −100 m: quota = valore u16 · 0,1 − 100 |

Attorno ai dati il motore aggiunge 64 celle di margine (`MARGINE_CELLE`), una rampa fino a un piano che continua
oltre; i bordi della zona dei dati sono `Terreno::ovest()`, `est()`, `nord()`, `sud()`. Come il terreno si costruisce,
si interpola e si rompe è al capitolo E3; la Terra di raggio 4/3 che la linea di vista dei radar aggiunge sopra il
piano è al capitolo C2.

### A2.3.5 Il tempo

**Il passo.** La simulazione avanza a passi fissi di 1/60 s (`Orologio`, capitolo A1). Il volo conta i passi
(`passi_`) e da lì ricava ogni tempo:

| Tempo | Formula | Dove |
|---|---|---|
| Dal decollo (o da `R`) | t = passi / 60 s | `VoloProva::tempo()` |
| Ora del giorno, in ore | h = h₀ + passi / 216 000 | `VoloProva::ora_del_giorno()`; h₀ = `cielo_ora0_` |
| Orologio di bordo | (secondi di partenza + t) modulo 24 h | `VoloProva::orologio`, da `ora_partenza_` |

Ora di partenza e ora del cielo vengono dallo stesso campo della missione, `ora_partenza = [hh, mm, ss]`
(`ScenaMissione`: `imposta_ora` e `imposta_sole`). Senza missione l'orologio parte alle 14:00, l'ora della luce della
tavola 5, e il cielo non si calcola.

**L'ora è una sola: quella dell'Europa centrale** (MEZ, UTC+1), che nell'ottobre 1986 era quella di entrambe le
Germanie: l'ora legale era finita il 28 settembre. Il gioco non ha un'ora di Mosca né un'ora legale; dove serve il
tempo universale (Sole, Luna, eclissi), lo ricava come **UT = MEZ − 1 h** (`engine/app/sole.hpp`). I voli militari
sovietici del calendario passano agli orari d'inverno dal 1° novembre, giorno 305 (`CalendarioAereo::genera_militari`,
`traffico_aereo.cpp:1996`: «l'ora legale del 1986, più o meno», STIMA).

**Il calendario.** Il giorno è il **numero del giorno dell'anno 1986**, da 1 (1° gennaio) in su: il **290 è il 17
ottobre**, il primo giorno della campagna. L'orologio del teatro (`StatoTeatro::orologio_h`) conta le ore dalla
mezzanotte del 17 ottobre; fra una sortita e l'altra passano la durata del volo e 4 ore (`fra_le_sortite_h` in
`data/danni/riparazioni.toml`), e si parte a qualunque ora (`sole_minimo_gradi = −91`). Una missione rigenerata per
quell'ora riceve giorno e data da `DatiMissione::quando`:

    giorni = ⌊ore / 24⌋      giorno dell'anno = 290 + giorni
    data = 17 + giorni ottobre, oppure (giorni − 14) novembre da giorni ≥ 15

Il giorno della settimana è `(giorno + 2) mod 7`, con 0 la domenica: il 1° gennaio 1986 era mercoledì, e il 17
ottobre è un venerdì (`traffico_aereo.cpp`, `volo_prova.cpp`). Se il volo passa la mezzanotte il giorno non cambia:
l'ora va oltre 24, e le formule del Sole e della Luna, che contano il tempo in modo continuo, restano giuste.

### A2.3.6 Il Sole

`posizione_sole(N, h, φ, λ)` in `engine/app/sole.hpp`: le formule di Spencer (1971), quelle del calcolatore solare
della NOAA, con N il giorno dell'anno, h l'ora MEZ, φ e λ in gradi. Tutti gli angoli in radianti salvo dove detto.

    γ = 2π/365 · (N − 1 + (h − 1 − 12)/24)                               anno frazionario, con h − 1 = UT
    EoT = 229,18 · (0,000075 + 0,001868 cos γ − 0,032077 sin γ
                    − 0,014615 cos 2γ − 0,040849 sin 2γ)                 equazione del tempo, minuti
    δ = 0,006918 − 0,399912 cos γ + 0,070257 sin γ − 0,006758 cos 2γ
        + 0,000907 sin 2γ − 0,002697 cos 3γ + 0,00148 sin 3γ             declinazione
    t = 60·h + EoT + 4·λ − 60                                            tempo solare vero, minuti
    H = t/4 − 180                                                        angolo orario, gradi
    sin e = sin φ sin δ + cos φ cos δ cos H                              elevazione
    Az = atan2(sin H, cos H sin φ − tan δ cos φ) + 180°                  azimut dal nord, in senso orario

L'errore è di qualche decimo di grado (dossier 07 §8.1 [A]). Non c'è la rifrazione: l'elevazione è geometrica, del
centro del disco.

### A2.3.7 La Luna

`posizione_luna(N, h, φ, λ)`: i termini maggiori della teoria lunare, come nell'Astronomical Almanac (il dossier 07
§8.3 cita la stessa riduzione dal Meeus, capitolo 47). Il tempo:

    JD = 2 446 431,5 + (N − 1) + (h − 1)/24          (2 446 431,5 è il 1° gennaio 1986 a 0 h UT)
    d = JD − 2 451 545        T = d / 36 525

Longitudine e latitudine eclittiche, in gradi, con S(a, b) = sin(a + b·T):

    λ☾ = 218,32 + 481 267,881 T + 6,29 S(135,0; 477 198,87) − 1,27 S(259,3; −413 335,36)
         + 0,66 S(235,7; 890 534,22) + 0,21 S(269,9; 954 397,74) − 0,19 S(357,5; 35 999,05) − 0,11 S(186,5; 966 404,03)
    β☾ = 5,13 S(93,3; 483 202,02) + 0,28 S(228,2; 960 400,89) − 0,28 S(318,3; 6 003,15) − 0,17 S(217,6; −407 332,21)

Poi equatoriali con l'obliquità ε = 23,439 − 0,013 T, e l'angolo orario dal tempo siderale
`GMST = 280,46061837 + 360,98564736629·d`; elevazione e azimut con le stesse formule del Sole. **La fase** è l'angolo
i fra Sole e Terra visto dalla Luna, approssimato col complemento dell'elongazione:

    M = 357,529 + 35 999,050 T          λ☉ = 280,459 + 36 000,770 T + 1,915 sin M + 0,020 sin 2M
    i = 180° − arccos(cos β☾ · cos(λ☾ − λ☉))          0 = piena, 180 = nuova

Sull'HUD e nel registro la fase si legge per fasce (`VoloProva::testo_cielo`): i < 30° «LUNA PIENA», < 75° «GIBBOSA»,
< 105° «QUARTO», oltre «FALCE»; Luna sotto l'orizzonte «SENZA LUNA».

### A2.3.8 Quanta luce

**Il Sole** (`lux_sole`): la tabella del dossier 07 §8.2 a cielo sereno, interpolata in logaritmo fra le voci; sotto
−18° vale zero.

**La Luna** (`lux_luna`): la legge di Allen con l'estinzione dell'aria (dossier 07 §8.3, Krisciunas e Schaefer):

    E☾ = 0,267 · 10^(−0,4·(0,026·|i| + 4·10⁻⁹·i⁴)) · sin h · 10^(−0,4·k·(X − 1))
    X = 1 / (sin h + 0,50572 · (h + 6,07995)^(−1,6364))          massa d'aria di Kasten e Young, h in gradi

con i la fase in gradi, h l'altezza della Luna, k = 0,25 magnitudini per massa d'aria; zero con la Luna sotto
l'orizzonte.

**Il totale** sul piano orizzontale, in `VoloProva::aggiorna_cielo` (`volo_prova.cpp:607`):

    E = E☉(e) · p + E☾ · f_ecl · p + 0,0002 · (1 − 0,5·c)
    p = 1 − 0,75 · c^3,4                       la luce che passa il coperto (Kasten e Czeplak)

con c la copertura del cielo da 0 a 1, che viene dal meteo (capitolo E2), e 0,0002 lux le sole stelle. Come il lux
diventa un livello dello schermo (la legge di Ward, `[taratura]` di `luce.toml`) è al capitolo G.

**Le soglie** che cambiano la scena (`aggiorna_cielo`):

| Condizione | Soglia |
|---|---|
| Giorno | Sole sopra +6° |
| Crepuscolo | fra +6° e −6°; la palette sfuma fra +5° e +7° e fra −5° e −9° |
| Notte, con le stelle | Sole sotto −6° |
| Disco del Sole disegnato | sopra −0,8° |
| Luna in cielo | Luna sopra 0° e Sole sotto 6° |
| Ombre del rilievo | dalla sorgente fra 0° e 35°, abbastanza forte |

**Il cielo va avanti col volo**: si ricalcola ogni 600 passi, 10 s (`passo_notte`, `volo_prova.cpp:798`), nel passo
della simulazione e non nel disegno, perché la luce entra nella torretta e nella scoperta visiva, e il nastro deve
rifarla uguale. In 10 s il Sole si sposta di 0,04°.

### A2.3.9 L'eclissi del 17 ottobre 1986

È un **dato**, non un calcolo: le formule della Luna non conoscono l'ombra della Terra. In `aggiorna_cielo`, solo per
il giorno 290:

    Δ = |h − 1 − 19,3|                           ore dal massimo, in UT
    f_ecl = 0,002                                 se Δ < 1,23/2   (totalità)
    f_ecl = 0,002 + 0,998 · (Δ − 0,615) / 1,185   se Δ < 3,6/2    (parziale, rampa lineare)
    f_ecl = 1                                     altrimenti

Il massimo alle 19:18 UT, cioè alle 20:18 sull'orologio di bordo; la totalità di 1 h 14 min, dalle 19:41 alle 20:55;
la parziale di 3 h 36 min, dalle 18:30 alle 22:06. Con f_ecl sotto 0,5 il cielo è «LUNA IN ECLISSE» e la Luna non fa
ombre.

## A2.4 Parametri

Da `engine/app/sole.hpp`, `data/scenari/luce.toml`, `engine/nucleo/src/terreno.cpp` e dall'intestazione di
`data/terreno/fulda/quote.ter`, versione 0.72.6, scritta a mano.

| Grandezza | Valore | Unità | Dove nel codice/dati | Fonte | Conf. |
|---|---|---|---|---|---|
| Raggio della Terra | 6 371 000 | m | `terreno.cpp:19`, `R_TERRA` | raggio medio, conoscenza consolidata | [A] |
| Centro del piano | 50,6 N; 9,9 E | gradi | `quote.ter`, `terreno.toml` `[proiezione]` | dossier 08 §4.1, visione §16 | [A] |
| Cella del terreno | 90 | m | `quote.ter` | dossier 08 §5.3 propone 30–60 m: scelta del nodo 3 | STIMA |
| Griglia | 4000 × 4078 | celle | `quote.ter` | `tools/terreno/README.md` | [A] |
| Quota: scala e offset | 0,1 e −100 | m | `quote.ter` | formato TER1 | [A] |
| Datum delle quote | geoide EGM2008 | — | `tools/terreno/README.md` | Copernicus GLO-90 | [A] |
| Margine attorno ai dati | 64 | celle | `Terreno::MARGINE_CELLE` | scelta di gioco | STIMA |
| Passo | 1/60 | s | `Orologio` | visione §15 (capitolo A1) | — |
| Ricalcolo del cielo | 600 | passi (10 s) | `volo_prova.cpp:798` | scelta di gioco | — |
| Fuso orario | UTC+1, senza ora legale | h | `sole.hpp` | ora legale 1986 finita il 28/9, conoscenza consolidata | [M] |
| Primo giorno | 290 = 17/10/1986 | giorno | `missione.hpp`, `StatoTeatro` | scelta del progetto: la sera dell'eclissi | — |
| Ore fra le sortite | 4 | h | `riparazioni.toml` `[tempo]` | — | STIMA |
| Sole a −18, −15, −12, −9, −6, −3, 0 | 0,000645; 0,00202; 0,00806; 0,116; 3,41; 79; 759 | lux | `lux_sole` | dossier 07 §8.2 `[SCHL]` | [A] |
| Sole a 10, 30, 90 | 11 100; 46 300; 129 000 | lux | `lux_sole` | dossier 07 §8.2 | [A] |
| Luna piena allo zenit | 0,267 | lux | `lux_luna` | dossier 07 §8.2 | [A] |
| Legge di Allen | 0,026 e 4·10⁻⁹ | mag/grado, mag/grado⁴ | `lux_luna` | dossier 07 §8.3 `[KS91]` | [A] |
| Estinzione k | 0,25 | mag per massa d'aria | `lux_luna` | dossier 07 §8.3: 0,2–0,3 | [M] |
| Stelle | 0,0002 | lux | `aggiorna_cielo` | dossier 07 §8.2 | [A] |
| Coperto: stelle | × (1 − 0,5·c) | — | `aggiorna_cielo` | dossier 07 §8.2: 0,0001 lux coperto | [A] |
| Coperto: Sole e Luna | 1 − 0,75·c^3,4 | — | `aggiorna_cielo` | Kasten e Czeplak, dossier 07 §6.2 | [A] |
| Eclissi: massimo | 19,3 | h UT | `luce.toml` `[eclissi]` | Espenak, eclipsewise.com | [A] |
| Eclissi: totalità, parziale | 1,23; 3,6 | h | `luce.toml` | Espenak | [A] |
| Luce della Luna in totalità | 0,002 | frazione | `luce.toml` `resta` | — | STIMA [B] |
| Giorno senza missione | 196 (15 luglio) | giorno | `volo_tempo.cpp`, `volo_danni.cpp` | valore di riserva | — |
| Piede, miglio, nodo | 0,3048; 1852; 0,51444 | m, m, m/s | `radio.cpp`, `traffico_aereo.cpp`, `caccia.cpp` | definizioni | [A] |

## A2.5 Cosa si sente in gioco

- **Le distanze sono vere entro il 3%.** Una tratta letta sulla carta `F3` o sulla pagina NAV è quella che volate. Ai
  bordi nord e sud del teatro le tratte est-ovest sono un po' più lunghe o più corte di quelle di una carta vera; nel
  riquadro di Fulda la differenza non arriva all'1%.
- **Il nord è uno solo.** Prua dell'HUD, bussola e rilevamenti delle radio sono tutti in gradi veri: non c'è da
  sommare una declinazione.
- **L'ora è quella di bordo.** Le ore del piano, dell'ordine e del registro sono in ora dell'Europa centrale, la stessa
  con cui si calcolano il Sole e la Luna.
- **La notte segue il calendario.** Il 17 ottobre 1986, alla Sosna (50,81° N, 10,84° E), con le formule del gioco: il
  Sole sorge alle 06:46 e tramonta alle 17:17; il giorno del gioco (Sole sopra 6°) va dalle 07:26 alle 16:37; la notte
  (Sole sotto −6°) comincia alle 17:55; il crepuscolo nautico finisce alle 18:33 e l'astronomico alle 19:12 (CALCOLO
  con `posizione_sole`, centro del disco senza rifrazione). Quella sera la Luna è piena e sale: a 26° alle 20:00, a
  49° alle 23:30, con 0,18 lux. Il 25 ottobre è all'ultimo quarto e dà un decimo della luce; il 2 novembre, verso le
  7, è nuova (CALCOLO con `posizione_luna`; le effemeridi danno le 06:02 UT).
- **L'eclissi.** Dalle 18:30 la luce della Luna cala; dalle 19:41 alle 20:55 ne resta lo 0,2%, e la notte è buia come
  senza Luna: la TV è cieca, il BL ha poco contrasto (capitolo 11, §11.7). «Colonna di Hersfeld» ci vola dentro.
- **Il cielo cambia in volo.** In una sortita di due ore al crepuscolo la luce passa dal giorno alla notte mentre
  volate, a scatti di 10 s che non si vedono.

## A2.6 Limiti noti

- **Il cielo si calcola nel punto di partenza**, non dove siete (`cielo_lat_`, `cielo_lon_` fissati da
  `imposta_sole`). Il teatro è largo 5,1° di longitudine: fra i bordi est e ovest il Sole sorge con 20 minuti di
  differenza, e il gioco fa sorgere per tutti il Sole della Sosna o del punto di partenza.
- **Niente rifrazione e niente parallasse.** Il Sole all'orizzonte è più basso di circa mezzo grado di quello vero; la
  Luna, senza la parallasse (fino a circa 1°), è più alta di quel che si vedrebbe da terra. L'alba e il tramonto del
  gioco cadono qualche minuto dopo e prima di quelli delle effemeridi (CALCOLO §A2.5: 06:46 col centro a 0°, 06:41 col
  bordo a −0,833°).
- **La luce del Sole salta a −18°**: `lux_sole` dà 0,000645 lux subito sopra e zero sotto. Il salto è di 0,0006 lux,
  tre volte la luce delle stelle; si vede solo come un piccolo scatto alla fine del crepuscolo astronomico.
- **La fase della Luna è approssimata.** L'angolo di fase si prende come complemento dell'elongazione: sbaglia di
  qualche decimo di grado, e alla Luna nuova non arriva a 180°: la latitudine lunare lo ferma, il 2 novembre 1986 a
  178°.
- **L'eclissi è una sola**, a una data scritta nel codice (`giorno_anno == 290`); un'altra eclissi non c'è. Fuori
  dalla totalità la luce cresce in modo lineare, non come la parte del disco coperta.
- **La proiezione** sbaglia fino al 3,5% in est-ovest ai bordi del teatro (§A2.3.3), e la sfera da 6371 km toglie lo
  0,3% alle distanze est-ovest. I rilevamenti fra punti lontani sono quelli del piano, non dell'arco di cerchio massimo:
  a 200 km di distanza differiscono di circa un grado (CALCOLO, convergenza dei meridiani).
- **La data.** Il calendario va dal 17 ottobre in avanti e conosce solo ottobre e novembre: oltre il 30 novembre
  `DatiMissione::quando` scriverebbe «31 novembre». Il codice lo dice («una guerra non arriva a dicembre»). La Luna,
  che conta i giorni dal 1° gennaio 1986, resterebbe giusta.
- **Senza missione** (banco di prova, volo libero senza `--ora`) il cielo non si calcola, e meteo, scie e ghiaccio
  usano il giorno 196, il 15 luglio.
- **Tre valori del nodo.** Il nodo vale 0,51444 m/s nel traffico aereo, 0,514444 nell'E-3 e 0,5144 nelle radio:
  differenze di un decimillesimo, senza effetto.
- **Discordanze fra codice e dossier.**
  - Il dossier 08 §5.1 propone una proiezione **azimutale equidistante** centrata sul riquadro; il codice usa
    l'**equirettangolare** col coseno del centro (`terreno.cpp:314`). Vale il codice; l'azimutale non avrebbe l'errore del
    3,5% in est-ovest.
  - Il dossier 08 §5.3 propone celle da 30 m nella slice e 60 m nel teatro; il codice ha 90 m dappertutto.
  - Il dossier 07 §8.3 dà la Luna «dal Meeus, capitolo 47»; il commento di `sole.hpp` dice «Astronomical Almanac». Le
    formule sono la stessa riduzione ai termini maggiori.
  - L'indice del volume 2 dà come fonte di questo capitolo il dossier 07 §7, che tratta gli effetti del tempo su armi e
    sensori; l'astronomia è al §8.
  - La tabella del formato in `tools/terreno/README.md` dà ancora x₀ = −59 985 m, y₀ = 61 155 m e 3 628 524 byte, i
    valori del riquadro singolo prima del nodo 17; il file e il testo dello stesso README dicono −179 955, 183 465 e
    32 624 044 byte.

## A2.7 Casi di prova

| Prova | File, `TEST_CASE` | Numeri |
|---|---|---|
| Il Sole del 17 ottobre | `prove_missione.cpp`, «teatro: l'ora va avanti col Sole, si parte anche di notte, e la data sull'ordine cambia» | `posizione_sole(290, 12, 50,5, 10)`: elevazione 30° ± 3% (il codice dà 30,5°); alle 7 sotto 5° (1,7°); alle 9 azimut sotto 150° (131°); alle 15 sopra 210° (226°); alle 22 sotto zero (−41°) |
| L'orologio del teatro | stessa prova | partenza alle 14:45, volo di 1800 s, 4 h fra le sortite: l'orologio segna 19:15 |
| La data sull'ordine | stessa prova | `quando(24 + 8,5)`: «18 ottobre 1986», giorno 291; `quando(15·24 + 9,5)`: «1 novembre 1986», mese 11, ore 09:30 |
| Luna e lux | `prove_missione.cpp`, «notte: Sole e Luna veri; il 17 ottobre 1986 c'è l'eclissi; di giorno la scena è quella di sempre» | `posizione_luna(290, 20,3, 50,5, 10)`: fase sotto 3° (0,4°), altezza sopra 15° (28,7°); giorno 297, stessa ora: fase oltre 60°. `lux_sole(−6)` = 3,41; `lux_sole(−12)` = 0,00806; `lux_luna(60, 0)` = 0,22 ± 5% (0,223); `lux_luna(30, 90)` = 0,0097 ± 10% (0,00966); `lux_luna(−5, 0)` = 0 |
| Eclissi | stessa prova | alle 23:30 del giorno 290: notte, 0,18 lux ± 30%, «LUNA PIENA»; alle 20:18: meno di un centesimo, «LUNA IN ECLISSE»; il giorno 291 alle 21:00 non c'è eclissi |
| Il piano locale | `prove_terreno.cpp`, «terreno di Fulda: quote e georeferenziazione» | `metri(50,6, 9,9)` = (0, 0); Wasserkuppe (50,4977; 9,9376) a 940 m ± 6%; Brocken (51,7991; 10,6156) a 1141 m ± 3%; Großer Feldberg (50,2319; 8,4575) a 880 m ± 3%; cella 90 m; bordi oltre ±179 km |
| Il passo | `prove_nucleo.cpp`, «orologio: passi interi senza perdite e limite ai passi per fotogramma» | i passi si contano in 16 667 µs interi: in un secondo ne entrano 59 o 60; la simulazione riceve 1/60 esatto (0.72.7); un fotogramma lungo conta al massimo 0,25 s, 15 passi |

**Esempio svolto a mano** (CALCOLO, con le formule del §A2.3.6 in uno script Python che ricopia `sole.hpp`): il 17
ottobre (N = 290) l'equazione del tempo è +14,8 minuti e la declinazione −8,9°. Alla Sosna (λ = 10,84°) il Sole
culmina quando t = 720 min, cioè 60·h = 720 − 14,8 − 43,4 + 60: h = 12,03, le 12:02 MEZ, a 30,2° d'altezza
(90° − 50,81° − 8,94°).

**Esempio svolto a mano**, la proiezione: 1° di longitudine al bordo nord (52,2° N) nel piano vale
(π/180)·cos 50,6°·6 371 000 = 70 579 m; sull'ellissoide WGS84 vale 68 372 m. Il piano è più lungo del 3,2%.

## A2.8 Fonti

- Dossier 07 §0 (convenzioni e unità) e §8 (astronomia: §8.1 Sole e crepuscoli, §8.2 illuminamento, §8.3 la Luna).
- Dossier 08 §0 (coordinate WGS84), §4.1 (il riquadro della slice), §5 (la pipeline del terreno: proiezione, celle,
  formati).
- Dossier 09 §1.3 (il sotto-passo di 1/120 s), per gli assi del volo; il capitolo B1.
- `engine/app/sole.hpp`; `engine/app/volo_prova.cpp`: `imposta_sole`, `aggiorna_cielo`, `passo_notte`, `testo_cielo`;
  `engine/app/volo_tempo.cpp`; `engine/app/missione.cpp`: `DatiMissione::quando`; `engine/app/stato_teatro.hpp`.
- `engine/nucleo/src/terreno.cpp`: `Terreno::carica`, `metri`, `gradi`; `engine/nucleo/src/volo.cpp`: `Dcm`,
  `quaternione`, `Aereo::prua`, `beccheggio`, `rollio`, `verso_mondo`.
- `data/scenari/luce.toml`, `data/terreno/fulda/terreno.toml`, `tools/terreno/README.md`.
- `engine/README.md`: nodo 17 (il teatro 3×3), nodo 34 (la notte), nodo 35 (il cielo in volo).
- Volume 1: capitolo 11, §11.7 (Sole e Luna) e §11.8 (la luce); capitolo 12, §12.1.2 (le sortite si seguono) e
  §12.1.3 (la notte).
