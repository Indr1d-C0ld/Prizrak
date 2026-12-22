# C6 — Sensori elettro-ottici e laser

*Volume 2, riferimento tecnico. Corrisponde al volume 1, capitolo 7 (la torretta) e capitolo 8 (la ricognizione). Fonti:
dossier 02 §1 e §7; concept della torretta, `docs/02_concept_torretta_ottica.md` (qui «concept 02»). Codice e dati
della versione 0.72.6.*

## C6.1 Cosa simula

La torretta «Sova» (Сова, «civetta»; nome fittizio) è il sensore d'attacco del Prizrak: un prisma retrattile sotto la
fusoliera, dietro le baie, sul modello della Kaira-24 (Кайра) del Su-24M. Guarda avanti, sotto e dietro con una
telecamera TV di giorno, un intensificatore d'immagine (BL, bassa luminosità) di notte e un termico sperimentale, e ha
un laser che illumina il bersaglio per le bombe a guida laser. Il capitolo descrive la meccanica (dove guarda, quanto
in fretta, come resta sul terreno), i canali, il contrasto e la risoluzione che decidono che cosa si aggancia e che cosa
si riconosce, l'immagine e il laser.

## C6.2 Stato

*Scritto all'8/11/2026, versione 0.72.6; riletto alla 0.104.0 (15/12/2026); il fotoregistratore ФКП e la fisica dell'immagine alla 1.1.0 (§C6.3.13).*

| Parte | Stato | Da quando |
|---|---|---|
| Uscita e rientro in 4 s; stabilizzazione sul terreno con l'anticipo | *nel gioco* | nodo 4 |
| Brandeggio da tutte le sorgenti, servo con velocità e accelerazione, tre campi TV, laser designatore col suo ciclo | *nel gioco* | nodo 5 |
| Pagine TV, ARMA, LASER, REG; laser AUTO a T−12 s | *nel gioco* | nodo 7 |
| Azimut ±35°; col punto fuori dai limiti la torretta si ferma | *nel gioco* | nodo 16 (0.16.0) |
| Lista dei bersagli e asservimento | *nel gioco* | nodo 20 (0.20.0) |
| Inseguimento d'area e di punto, contrasto, identificazione | *nel gioco* | nodo 23 (0.23.0); mezzi in marcia, nodo 24 |
| Canale BL | *nel gioco* | nodo 34 (0.34.0) |
| Canale IR (termico) e riconoscimento secondo il canale | *nel gioco* | nodo 35 (0.35.0) |
| Nube sulla linea di mira | *nel gioco* | nodo 36 (0.36.0) |
| Foschia sul laser | *nel gioco* | nodo 39 (0.39.0) |
| Finestra appannata | *nel gioco* | nodo 40 (0.40.0) |
| Immagine della torretta per il debriefing anche fuori schermo | *nel gioco* | 0.72.2; leva REG. dalla 0.72.4 |
| Codici del laser K1–K5, C− e C+ sulla pagina LASER (§C6.3.11) | *nel gioco* | nodo 77 (0.77.0) |
| Telemetro laser, macchia con la sua grandezza, portata di designazione | *concept* | — |
| Riscaldamento di TV e BL, vibrazioni sopra 4 g, otturatore contro il Sole, fumo che copre | *concept* | — |
| Fotoregistratore ФКП: tre modi e la raffica, 700 fotogrammi, il segno sul nastro; la fisica dell'immagine (dettaglio, mosso, contrasto, grado 0–9, lettura degli oggetti); la pagina FOTO del debriefing (§C6.3.13) | *nel gioco* (regola `fkp_105`); dalla 0.80.1 sull'unità dell'HUD c'era già l'obiettivo del ФКП con la spia (PROPOSTA DI GIOCO) | nodo 105 (1.1.0) |
| Contenitore «Rakurs» (§C6.4.5), dichiarazione d'identificazione (E5, §E5.3.26), tavolo luminoso con le lenti e il valore dell'informazione (E5, §E5.3.27) | *nel gioco* (regole `rakurs_106`, `fascicolo_107`, `tavolo_108`); stereo e altezza dall'ombra al tavolo *concept* | nodi 106, 107, 108 (1.2.0–1.4.0) |
| Guasti parziali, finestra incrinata, torretta bloccata fuori | *concept* | — |

## C6.3 Il modello

### C6.3.1 Dove guarda

La linea di mira ha due angoli negli assi dell'aereo (`verso_torretta`, `engine/app/volo_prova.hpp:104`): l'**elevazione**
`el`, rotazione attorno all'asse trasversale, da 0° (avanti) a −90° (sotto) a −160° (dietro); l'**azimut** `az`, la
deviazione di lato **dentro quel piano**, ±35°. Il versore, con x avanti, y a destra, z in basso:

```
d = ( cos(az)·cos(el),  sin(az),  −cos(az)·sin(el) )
```

Così la torretta vede ±35° di lato anche proprio sotto l'aereo. L'inversa (`stabilizza_torretta`,
`volo_prova.cpp:2641–2642`) è `az = asin(d_y)`, `el = −atan2(d_z, d_x)`, continua da avanti a dietro.

L'occhio sta **2 m sotto** il punto di riferimento dell'aereo (`s.z − 2`). La linea di mira tocca terra dove
`punto_a_terra` (`volo_prova.cpp:2572`) la trova: passi di 25 m fino a 40 km, poi 20 bisezioni. Oltre 40 km, o verso il
cielo, non tocca niente.

**Le baie la coprono** (`VoloProva::mascherata`, `volo_prova.cpp:2132`): con le baie aperte o in moto sono coperti gli
angoli `|az| ≤ 20°` con `−35° ≤ el ≤ 0°`. La pagina scrive MASCHERATA.

### C6.3.2 Uscita e rientro

`T` inverte `torretta_fuori_` e fa partire un conto di **4 s** (`volo_prova.cpp:2796–2801`).
Mentre il conto corre `T` non fa niente. La torretta è utilizzabile (`torretta_fuori()`, `volo_prova.hpp:328`) solo
fuori e ferma: immagine, aggancio e laser aspettano la fine dell'uscita, e la pagina scrive IN USCITA o IN RIENTRO.
Per la firma, invece, conta come fuori **per tutti i 4 s**, sia in uscita sia in rientro (§C6.3.12). Appena uscita
la torretta va **a riposo** (`metti_avanti`): az 0°, el −20°, finché non la si comanda. È una scelta di gioco
(`LimitiTorretta::el_riposo`).

### C6.3.3 Il brandeggio: dalle sorgenti al comando

`Brandeggio::aggiorna` (`engine/nucleo/src/brandeggio.cpp:13`) trasforma ogni sorgente nello **stesso comando**: una
velocità in **campi al secondo** e un passo in **campi**, sui due assi (concept 02 §4.5). Un campo è la larghezza del
campo di vista di adesso.

| Sorgente | Regola |
|---|---|
| **Asse analogico**, e mouse a leva (scarto in pixel / 80) | deflessione radiale `m`; `v = ((m − 0,06)/(1 − 0,06))² · 1` campo/s, nella direzione dell'asse |
| **Tastierino, cappello** | al cambio di direzione un passo di 1/16 di campo; tenuto oltre 0,2 s, velocità che sale da 0,15 a 1 campo/s in 1,2 s; le diagonali valgono 0,71 per asse |
| **Mouse a sfera** | 400 conteggi = 1 campo, nel verso del mouse (`inverti_mouse` lo rovescia) |
| **Lento** (Maiuscolo, `0` del tastierino) | tutto × 0,25 |

Le sorgenti si sommano. Poi `Brandeggio::quantizza` (`brandeggio.cpp:64`) arrotonda: velocità a 1/4096 di campo/s,
passi a 1/65536 di campo. È **questo** comando che va sul nastro del replay, non i movimenti dei dispositivi: un volo
fatto col mouse si rivede uguale con qualunque comando.

### C6.3.4 Il servo

`Torretta::aggiorna` (`engine/nucleo/src/torretta.cpp:23`) muove prima l'**obiettivo** (la linea di mira comandata),
poi la linea di mira vera lo insegue.

```
az_ob ← clamp( az_ob + clamp(v_x · k, ±15) · dt + p_x · k ,  −35, +35 )
el_ob ← clamp( el_ob + clamp(v_y · k, ±15) · dt + p_y · k ,  −160, 0 )
```

con `k` il campo in gradi, `v` e `p` velocità e passo del comando. Se il clamp ha tagliato, `al_limite` è vero e la
pagina scrive LIMITE. Poi, per ogni asse, il servo (`torretta.cpp:12`):

```
e     = obiettivo − posizione
v_des = clamp( anticipo + segno(e) · min( 15, |e|/τ, √(2·a·|e|) ),  ±15 )
v     ← v + clamp(v_des − v, ±a·dt)
se |v·dt| > |e| e v va verso l'obiettivo:  v = e/dt      (l'ultimo passo non supera)
posizione ← posizione + v·dt
```

| Simbolo | Che cos'è | Valore |
|---|---|---|
| 15 | velocità massima (`vel_max`) | °/s |
| a | accelerazione massima (`acc_max`) | 60 °/s² |
| τ | prontezza (`tau`) | 0,08 s |
| √(2·a·\|e\|) | la velocità da cui si riesce ancora a frenare entro l'errore | °/s |

A pieno comando l'immagine scorre di un campo al secondo: 1°/s nel campo stretto, 4,7°/s nel medio; nel largo i 16°/s
chiesti diventano 15. Un giro di 90° a pieno servo dura circa 6,25 s (6 s a 15°/s più un quarto di secondo per
accelerare e frenare; CALCOLO).

### C6.3.5 Libera, a riposo, asservita, agganciata

La logica sta in `VoloProva::passo` (`volo_prova.cpp:2795–2850`) e in `stabilizza_torretta` (`:2626`).

| Stato (pagina TV) | Che cosa tiene | Come ci si arriva |
|---|---|---|
| a riposo | az 0°, el −20° rispetto all'aereo | all'uscita; `A`, `.` del tastierino, SERV |
| **LIBERA** | ferma **rispetto all'aereo**, dove l'avete lasciata | un comando di brandeggio da riposo; due tocchi d'aggancio entro 0,5 s |
| **ASSERV** | un punto a terra: quello della lista, con il suo errore | VAI, `Insert` (capitolo 7, §7.3.1, del volume 1) |
| **AREA**, **PUNTO**, **MEMORIA**, **DERIVA** | un punto a terra, agganciato | `F4`, `5` del tastierino, INS (§C6.3.8) |

Con un punto a terra (asservita o agganciata) e nessun comando, a ogni passo si calcolano gli angoli verso il punto e
si danno al servo con `Torretta::stabilizza` (`torretta.cpp:36`):

```
anticipo = clamp( (nuovo obiettivo − obiettivo di prima) / dt , ±15 °/s )
```

L'anticipo entra nel `v_des` del servo al passo dopo: è ciò che fanno i giroscopi della piattaforma, e la linea di mira
non resta indietro mentre l'aereo vola. Al primo passo dopo un aggancio o dopo un comando si usa `punta`, senza anticipo.
**Il punto fuori dal brandeggio**: la torretta si ferma al limite in azimut e lascia l'elevazione dov'è
(`volo_prova.cpp:2646`). Seguirla, col punto di lato, le farebbe percorrere tutta la corsa senza inquadrare niente.

**Agganciata, il comando non la sgancia**: corregge il punto, con il comando × 0,25 (`volo_prova.cpp:2841–2847`),
e `corregge_punto` (`volo_bersagli.cpp:519`) sposta il punto dove cade la nuova linea di mira.

### C6.3.6 Canali, campi, ingrandimento

| Canale | Campo orizzontale (`campo_vista`, `volo_prova.cpp:751`) | Ingrandimento scritto | Righe |
|---|---|---|---|
| **TV** | 16°, 4,7°, 1,0° (`CAMPO_TV_DEG`, `torretta.hpp:23`) | ×1, ×3,5, ×16 | 400 |
| **BL** | 7,3° coi campi largo e medio della TV; 3,65° (zoom elettronico ×2) col campo stretto | — | 400 |
| **IR** | 3° × 2°, uno solo | — | 64 (96 × 64 punti) |

`/` del tastierino gira TV → BL → IR. Il campo verticale lo dà la forma del riquadro: la telecamera ha il campo
orizzontale, e l'immagine è raddrizzata, senza rollio (`disegna_torretta`, `volo_prova.cpp:4350`).

**Quanto il canale lascia del contrasto** con la luce di adesso, `fattore_canale_a(lux)` (`volo_prova.cpp:723`), da 0 a 1:

```
TV:   1 sopra 50 lux;  0 sotto 1 lux;  in mezzo  ln(E / 1) / ln(50 / 1)
BL:   0 sopra 100 lux (abbagliato, SOLE);  1 sopra 0,25 lux;
      sotto,  0,25 + 0,75 · clamp( (log10 E + 3,7) / (log10 0,25 + 3,7), 0, 1 )
IR:   0 se non è pronto (freddo, gas, guasto);  altrimenti  1 − clamp( (uso − 240 s) / 60 s, 0, 1 )
```

`E` sono i lux nel punto guardato (`lux_a`, con i bengala illuminanti come sorgenti: candele / d², per il coseno).
Con la **finestra appannata** TV e BL hanno meno luce: `E · max(1 − 0,8·appannato, 0,05)` (STIMA, dossier 07 §7.5).
Il termico e i suoi tempi (5 min di raffreddamento, 25 min di gas, 4 min d'uso continuo) sono nel volume 1, capitolo 7,
e il suo bilancio termico nel capitolo E2.

### C6.3.7 Il contrasto

`VoloProva::contrasto_a` (`engine/app/volo_bersagli.cpp:420`), per TV e BL, è la legge di Koschmieder (concept 02 §6):

```
C = C_0 · f_c · exp( −3,912 · d / V )
```

| Simbolo | Che cos'è |
|---|---|
| C_0 | contrasto dell'oggetto sul suo sfondo, dal suolo sotto di lui: prato 0,6; acqua 0,7; roccia 0,4; latifoglie 0,3; conifere, abitato, industria 0,25; altro 0,5. Un mezzo su strada: 0,5. Tutto STIMA |
| f_c | `fattore_canale_a` nel punto (§C6.3.6); col BL, × 0,3 se un bengala sta nel campo |
| d | distanza dall'aereo all'oggetto, m |
| V | visibilità meteo, al più 45 km |
| 3,912 | `−ln(0,02)`: la visibilità è dove il contrasto scende al 2% |

Una nube fra l'aereo e il punto azzera tutto. Per il termico il contrasto è un altro
(`contrasto_termico`, `volo_bersagli.cpp:399`): `min(ΔT / 5 K, 1) · f_c · exp(−β·d)`, con ΔT fra oggetto e suolo e
β = 0,2/km.

### C6.3.8 Area, punto, memoria

L'aggancio ha due gradini, come sulla Kaira (`comando_aggancio`, `volo_prova.cpp:2590`; `volo_bersagli.cpp:476–595`).

**Area**: il punto a terra dove cade la linea di mira. Tiene il terreno per correlazione. Se il terreno è uniforme va
alla deriva:

```
trama  = (1 − n_dominante / 25) + clamp( Δquota / raggio, 0, 1 )     su 5×5 campioni attorno al punto
deriva = (1 − trama / 0,1) · 5·10⁻⁴ · d    m/s, se trama < 0,1
```

con raggio `max(2,5 · finestra, 2 · cella)`. A 5 km su un prato piatto la deriva è 2,5 m/s (CALCOLO). Si controlla una
volta al secondo.

**Punto** (`prova_punto`): prende un oggetto vero (un modello del mondo: sito, luogo, mezzo; le piste no) se passa tre
prove, e se ne manca una resta in area e il registro dice quale.

| Prova | Regola | Scritta |
|---|---|---|
| Nella finestra | l'oggetto più vicino entro `0,1 · d · campo` dal punto | PUNTO: NIENTE NELLA FINESTRA |
| Abbastanza grande | `D / (d · campo) · 400 ≥ 6` righe (IR: `D / (d · 2°) · 64 ≥ 3`) | PUNTO: TROPPO PICCOLO, STRINGI IL CAMPO |
| Contrasto | `C ≥ 0,2` (IR: il contrasto termico ≥ 0,2) | PUNTO: CONTRASTO BASSO |

`D` è la grandezza dell'oggetto: due volte il raggio massimo del suo modello. Preso il punto, la linea di mira va
sull'oggetto, non dove l'avevate messa. Si perde, tornando in area, se il contrasto scende sotto **0,14** (controllo
una volta al secondo) o se la correzione esce dalla finestra.

**Memoria** (`aggiorna_inseguimento`, `volo_bersagli.cpp:537`): se la vista si perde (baie, limite del brandeggio,
nube) il punto resta per **8 s**; poi la torretta torna ASSERV sul punto, da riagganciare.

Il nome viene dal punto: `aggiorna_identificazione` (`volo_bersagli.cpp:332`), due volte al secondo, dà il nome della
voce della lista più piccola che contiene l'oggetto, se la distanza è sotto la portata di riconoscimento (§C6.3.9).
Altrimenti NON IDENTIFICATO; fuori dalla lista SENZA NOME; in area SOLO TERRENO.

### C6.3.9 Risoluzione e riconoscimento

**Portata di riconoscimento** (`portata_riconosce`, `volo_bersagli.cpp:311`), per un oggetto di lato `D`:

```
TV:  R = 6000 m · (D / 2,5 m) / campo(°) · f_c
BL:  R = 6000 m · (D / 2,5 m) · m(E) · 3,65 / campo(°)
IR:  R = D · 64 / (2 · 4 · 2° in radianti)                × f_c
```

poi `R ≤ min(45 km, V)` (TV e BL) o `R ≤ 45 km` (IR). `m(E)` è il moltiplicatore della notte (dossier 07 §5.4 [B]): 0,7
sopra 0,25 lux; da 0,3 a 0,7 fra 0,002 e 0,25 lux; da 0,1 a 0,3 fra 0,0002 e 0,002 lux (in logaritmo). Nel BL la luce
conta solo se c'è: il fattore del canale deve essere sopra zero, ma non moltiplica.

Da dove vengono:
- la **TV** scala dal carro (2,5 m di dimensione critica) riconosciuto a **6 km** al campo stretto. Il 6 km è della
  Kaira (dossier 02 §1.1 [M]); il campo stretto da 1° è quello proposto per il Prizrak (dossier 02 §7, FINZIONE: «carro
  riconosciuto a 5–7 km»). Svolto a mano: 2,5 m a 6 km sono 0,024°, cioè 9,5 righe su 400 in un campo da 1°, circa
  **4,8 coppie di righe**: fra il riconoscimento (4) e l'identificazione (6,4) dei criteri di Johnson;
- l'**IR** usa Johnson alla lettera: **4 cicli**, cioè 8 righe, sul suo campo verticale da 2° a 64 righe (concept 02 §6);
- il **BL** è la TV scalata col moltiplicatore della notte, sul suo campo stretto.

Per un mezzo la prova usa `D = 3,5 m` («i criteri di Johnson del carro: 3,5 m di lato»); per un sito la `dimensione_m`
della sua voce.

**Risoluzione al suolo (GRD).** Il codice non la calcola per nome. La quantità che usa è la riga: `d · campo / 400`
metri per riga. Svolto a mano, con 400 righe:

| Distanza | Largo, 16° | Medio, 4,7° | Stretto, 1° |
|---|---|---|---|
| 2 km | 1,40 m | 0,41 m | 0,09 m |
| 5 km | 3,49 m | 1,03 m | 0,22 m |
| 10 km | 6,98 m | 2,05 m | 0,44 m |

Per riga, non per coppia: il GRD del dossier 18 (metri per coppia di linee) è il doppio. Il disegno sullo schermo ha meno
punti di 400 righe (l'MFD ne ha poco più di cento), ma la simulazione non legge l'immagine: legge questi numeri.

### C6.3.10 L'immagine

`disegna_torretta` (`volo_prova.cpp:4350`) disegna il mondo con una camera all'occhio della torretta, campo orizzontale
del canale, e lo porta a **8 livelli d'ambra** col retino di Bayer 4×4, come un vidicon. Col BL guadagno automatico,
scintille che crescono col buio (`0,06 + 0,25·(1 − f_c)`), abbagliamento sopra 100 lux; i lampi lo accecano per 0,5 s
e lasciano un segno per 15 s, un bengala nel campo un disco con un segno per 6 s (STIME). Con poca luce la TV alza il
guadagno fino a tre volte (`1 / (0,33 + 0,67·f_c)`). Il termico ha la sua resa. Sono soltanto immagine: la simulazione
non la legge.

**Il registratore** (`volo_prova.cpp:4523–4532`; `:6030–4871`): mentre una bomba è in volo, e per un secondo dopo
l'impatto, l'ultima immagine della torretta si conserva per il debriefing. Se la torretta non è sullo schermo la si
disegna a parte, 200 × 150 punti (dalla 0.72.2). Con la leva **REG.** giù non si registra niente (0.72.4). Il nastro
della pagina REG dura 20 min e registra solo i segni. Il **fotoregistratore ФКП** (`K`, `*` del tastierino) c'è dalla 1.1.0
(§C6.3.13); il contenitore «Rakurs» no: volume 1, capitolo 8.

### C6.3.11 Il laser

**Il ciclo termico** (`volo_prova.cpp:2205–2217`; costanti in `volo_prova.hpp:397`):

```
acceso:  calore ← calore + dt;  a 40 s si spegne e va in RAFFR
spento:  calore ← max(0, calore − dt · 40/60)
RAFFR finisce quando calore = 0
```

40 s di calore, smaltiti in 60 s. Il raffreddamento **blocca** il laser solo se si è arrivati a 40 s: spento prima, si
riaccende subito, con `40 − calore` secondi a disposizione. La pagina LASER mostra la barra del ciclo e SERVE / DISP:
i secondi che servono (all'impatto, o la caduta prima dello sgancio) contro quelli che restano.

**Quando si accende**: `L`, `Invio` del tastierino o DES, con la torretta fuori, sana e non in RAFFR. Si spegne da solo
se la torretta rientra o si guasta. **AUTO** lo accende a T−12 s dall'impatto della bomba più vicina a terra e lo spegne
quando le bombe sono cadute; spegnere a mano disinserisce AUTO.

**La macchia** (`volo_prova.cpp:2218–2219`): a ogni passo, se il laser è acceso, è il punto dove la linea di mira
**vera** (non l'obiettivo) tocca terra, `punto_guardato()`. Non c'è macchia se:
- le baie coprono la linea di mira (MASCHERATA);
- una nube sta fra l'aereo e il punto agganciato (`nube_mira_`, controllo ogni 6 passi);
- la foschia mangia il segnale (`foschia_laser_`, `volo_prova.cpp:804`). Andata e ritorno a 1,06 µm, con la legge di
  Kim (`estinzione_laser_km`, `engine/app/meteo.cpp:287`):

```
β(V) = 3,912 / V · (1,06 / 0,55)^(−q)          km⁻¹, V visibilità in km
q = 1,6 (V > 50);  1,3 (V > 6);  0,16·V + 0,34 (V > 1);  V − 0,5 (V > 0,5);  0
niente macchia se  exp(−β · 2R) < 0,02          (soglia del cercatore STIMA [B], dossier 07 §7.1)
```

La macchia è un punto, senza grandezza. La guida delle bombe sulla macchia (cono del cercatore, codice) è del
capitolo D1. Fino alla 0.76 il **codice** era K2 per tutti e non si cambiava; dalla 0.77 il laser ha il suo, da K1 a K5 (K2 alla
partenza, C− e C+ sulla pagina LASER), e un'arma riceve la macchia solo se il suo codice è lo stesso (capitolo D1, §D1.3.7).

**Il telemetro non c'è.** La `D` in alto a destra sulla pagina TV è la distanza geometrica dal punto agganciato, scritta
anche col laser spento.

### C6.3.12 La firma della torretta fuori

La configurazione `torretta_fuori` di `data/aerei/prizrak/firma.toml` (righe 186–201) aggiunge, in tutte le bande:
+1,14 dB (× 1,3) davanti, entro 30° dal muso e ±10° d'elevazione; +1,76 dB (× 1,5) di lato e dietro; +6,99 dB (× 5)
da sotto, fra −10° e −90°. Vale da quando si preme `T` per uscire fino alla fine del rientro. Il modello della firma è nel
capitolo C3.

### C6.3.13 Il fotoregistratore ФКП e la fisica dell'immagine (1.1.0)

*Regola `fkp_105` (accesa; spenta nei nastri di prima della 1.1.0: il confronto guarda anche il primo numero della
versione). Codice: `engine/app/fkp.hpp`, `fkp.cpp` (dati e formule), `volo_fkp.cpp` (lo stato del volo); dati:
`data/sensori/fkp.toml`; fonti: dossier 40 §2.1, §4.3, R1–R4, R18; dossier 18 §8.2 e §10; concept 05 §2.1 e §3.*

**Lo scatto.** Uno al più per passo, a passo finito (dopo il resto del passo), in quest'ordine:

| Modo | Quando | Cadenza | Natura |
|---|---|---|---|
| Raffica | un'arma parte: `bombe_lanciate_` (bombe e missili) o i colpi del cannone cambiano | 9 al secondo, fino a 2 s dopo l'ultima partenza | ФКП-ЕУ al grilletto, 8–10/s e 2 s dopo il rilascio [A] dossier 40 §2.1; 9 è il mezzo |
| Singolo | `K` o `*` premuti (il fronte del bit 62 del nastro) | uno | [A], come il pulsante |
| Serie | `K` o `*` tenuti | uno al secondo dopo il primo | [A] 1/s nei modi ottici |
| Automatico | torretta fuori, intera, asservita (`asservito_`) o agganciata (`punto_`: AREA, PUNTO, MEMORIA, DERIVA); acceso al decollo, tasto ФКП della pagina REG | 1,75 s asservita, 1 s agganciata | [A] radar in emissione 1,75 s, agganciato 1 s; la corrispondenza fra modi del radar e della torretta è PROPOSTA DI GIOCO |

Senza corrente sulla barra (`avionica_.bus()`) non scatta. A pellicola finita non scatta e lo annota nel registro di bordo
(«ФКП: PELLICOLA FINITA»), una volta alla fine e a ogni pressione a vuoto. Ogni fotogramma tiene il punto del nastro
REG, se gira (`nastro_s`, −1 se fermo). Il tasto è tenuto nel nastro del replay: bit 62 (`B_SCATTO`, formato PRZRPLY9
invariato; un motore di prima della 1.1.0 rifiuta un nastro che lo usa).

**L'immagine** è quella che `disegna_torretta` farebbe in un riquadro di 200 × 150 (il riquadro del registratore), dalla
posa e dalla torretta del passo, con una resa sua (`resa_fkp_`, rifatta a ogni partenza: la resa tiene memorie di disegno),
ridotta a 16 grigi dalla luminanza della palette di quel passo. Lo stato di solo disegno che `disegna_torretta` tocca si
rimette com'era. È uguale nel volo e nel replay con le stesse opzioni di grafica. 700 fotogrammi da 30 000 byte: 21 MB al più,
in memoria, non nel nastro.

**I numeri del fotogramma** vengono dallo stato del volo, non dai punti dell'immagine. Il centro è dove la linea di mira
tocca il terreno (`punto_a_terra`): distanza `D`, depressione `δ`, luce in lux.

```
coppia di righe, lungo la vista:   g⊥ = 2 · (θv / N) · D             θv campo verticale in rad, N righe del canale
sul terreno:                        gs = g⊥ / sin(max(δ, 0,5°))
mosso nella posa:                   m  = |(u − u′) − (l − l′)| / Δt · τ · D
dettaglio che resta:                g  = √(G² + m²) · max(1, √(0,3 / C))    infinito se C < 0,02
del fotogramma:                     G  = √(g⊥ · gs)                         degli oggetti: G = g⊥
```

`u` e `u′` sono la direzione dall'aereo al punto adesso e al passo prima, `l` e `l′` la linea di mira; `Δt` = 1/60 s, `τ`
la posa. `θv` è 0,75 × il campo per TV e BL (4:3), i 2° del termico per l'IR; `N` le righe del canale (400 la TV, 64 il
termico). Niente fattore di Kell, come il dossier 18. La media geometrica del dettaglio lungo la vista e sul terreno è
quella della GIQE. Il contrasto `C`: in TV e BL quello di `contrasto_a` al centro (fondo, luce del canale, Koschmieder,
nube); al termico la resa del rivelatore per `exp(−β·D)`, 0 dietro una nube.

**Il grado di leggibilità**, 0–9, su una scala tipo NIIRS: il primo gradino che `g` raggiunge.

| Grado | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
|---|---|---|---|---|---|---|---|---|---|---|
| `g` fino a (m) | 0,10 | 0,20 | 0,40 | 0,75 | 1,2 | 2,5 | 4,5 | 9 | oltre | niente |

Le soglie sono la NIIRS visibile civile ridotta al GRD (STIMA del gioco, dossier 18 §10): uno strumento per ordinare i
fotogrammi, non un dato sovietico.

**Gli oggetti.** Dentro il riquadro: le difese, le esche, le colonne, la NATO, le armi del Patto, i luoghi (non le piste) e,
attorno al centro (al più 3 km), i corpi del mondo militari, i velivoli e le reti mimetiche. Si proiettano con la camera
del disegno; il terreno fra l'aereo e l'oggetto lo copre (a passi di 25 m). Per ciascuno:
- la **dimensione critica** `d`: la più piccola fra lunghezza, larghezza e altezza del modello (STIMA, come il «carro 2,3 m» del dossier 18 §10.5);
- `g` con `G = g⊥` alla sua distanza, il suo mosso e il suo contrasto (al termico: i mezzi delle colonne e le difese col loro
  calore; le esche e la lamiera fredde, +10 K i relitti; le strutture cemento +3 K);
- **rilevato** se `d / g ≥ 1` (Johnson, una coppia di righe); **riconosciuto** se `g` è sotto la soglia grossa della classe;
  **identificato** se è sotto la fine. Sotto una rete mimetica (entro 15 m) `g` vale una volta e mezzo.

| Classe | Riconosce (m) | Identifica (m) | Fonte |
|---|---|---|---|
| Posto comando | 0,83 | 0,42 | dalla 1.5.1 «trincee e fossi» 1:8000–1:10 000 [A], CALCOLO; usarla per un posto comando è una STIMA (la tabella non ha la voce). Prima 1,5 e 1,0, [B] dossier 18 §8.2 |
| Opere (trincee, terrapieni) | 0,83 | 0,42 | tabella del 1957, 1:8000–1:10 000 [A], CALCOLO |
| Radar | 0,58 | 0,26 | «stazioni radar» 1:5000–1:7000 [A], CALCOLO |
| Rampe | 0,50 | 0,21 | «rampe di missili guidati» 1:4000–1:6000 [A], CALCOLO |
| Velivoli | 1,5 | 1,0 | [B] dossier 18 §8.2 |
| Mezzi in marcia | 0,67 | 0,31 | «in marcia» 1:6000–1:8000 [A], CALCOLO |
| Mezzi fermi | 0,50 | 0,21 | «in buca» 1:4000–1:6000 [A], CALCOLO |
| Strutture | 0,83 | 0,31 | «aeroporti; industrie» 1:6000–1:10 000 [A], CALCOLO |
| Oggetto (il resto) | 0,50 | 0,21 | PROPOSTA DI GIOCO |

Il CALCOLO della tabella del 1957 (dossier 40 §4.3): la scala a cui la classe «si decifra senza difficoltà» per la
risoluzione della pellicola dà il capo grosso; il capo fine diviso per 1,6 (6,4 cicli contro 4) dà l'identificazione.

**Perché il posto comando è cambiato** (regola `correzione_151`). Con la tabella NATO il furgone BCC a 0,86 m di dettaglio era
«identificato» e l'HPI accanto, con le soglie sovietiche, solo «rilevato». Ora la stessa foto dà lo stesso gradino a tutti e due. I
velivoli restano sulla tabella NATO: la riga sovietica «aeroporti» è dell'impianto, non dell'aereo. Coi nastri prima della 1.5.1 valgono
le soglie di prima (`riconosce_prima_m`, `identifica_prima_m`).

**In volo il gioco non dice che cosa vale una foto** (decisione C8): la pagina REG conta i fotogrammi, il debriefing li
giudica. Niente di questo entra nell'impronta: la regola non cambia il volo, cambia ciò che resta.

### C6.3.14 Il contenitore «Rakurs»: panoramica, obliqua, IR a righe ed ELINT (1.2.0)

*Regola `rakurs_106` (accesa; spenta nei nastri di prima della 1.2.0, col confronto anche sul primo numero). FINZIONE dichiarata,
con un modello vero per ogni parte (volume 3). Codice: `engine/app/rakurs.hpp`, `rakurs.cpp` (dati, formule, analisi a terra),
`volo_rakurs.cpp` (il volo, la pagina RIC, le strisce, l'ELINT), `carico.cpp` (la massa), `volo_comandi.cpp` (la firma), la pagina
FOTO in `scena_debriefing.cpp`; dati: `data/sensori/rakurs.toml`, `data/aerei/prizrak/firma.toml` («finestrelle»); fonti: concept 05
§2.2, §2.3, §3, §4.1, §4.2; dossier 40 §2.2–§2.5, §3, R6–R13; dossier 18 §3.2–3.3, §3.8, §10.*

**Che cosa entra nel volo.** La massa: 750 kg al baricentro della baia B1 o B2, nel conto delle masse e delle inerzie del
carico (`massa_baia`, `masse_carico`), sul nastro come riga di carico «B1=rakurs» o «B2=rakurs». Le finestrelle: aperte o in
moto, la configurazione `finestrelle` della firma (×2,5 da sotto, −90…−10° in elevazione, a ogni azimut, +3,98 dB; STIMA [B] da
«2–3 volte», concept 05 §2.2), dal passo dopo; l'otturatore apre e chiude in 1 s. Nient'altro: fotogrammi, strisce e righe ELINT
stanno fuori dall'impronta, come il ФКП. Senza il Rakurs nel carico la regola non tocca niente.

**La geometria.** L'asse della panoramica e dell'IR segue la prua e il beccheggio (`becc − 90°`, mai oltre −89,5°) e non il
rollio: stabilizzato in rollio (STIMA: lo stabilizzatore dell'AP-402M non è descritto). L'obliqua è fissa sulla cellula:
`corpo_a_mondo(prua, becc, rollio, (0, ±cos 15°, sin 15°))`, 15° sotto l'orizzonte, a destra o a sinistra. Il centro del fotogramma
è dove l'asse tocca il terreno.

**La coppia di linee.**

```
pellicola:   g⊥ = D / (f · R)                   f focale in m, R linee/mm resa in volo (dossier 18 §10.1)
IR a righe:  g⊥ = 2 · IFOV · D                   come la coppia di righe della torretta
sul terreno: gs = g⊥ / sin(max(δ, 0,5°))
```

La panoramica a 200 m, 25 linee/mm: 8,8 cm; l'obliqua a 50 km, 20 linee/mm: 2,5 m; l'IR a 500 m: 1,5 m (CALCOLO).

**Il mosso.** Per la pellicola, dalla linea di vista al punto `u`, `u′` (adesso e un passo fa) e dall'asse `a`, `a′`:

```
m = |(u − u′) · (1 − k) − (a − a′)| / Δt · τ · D        k = compensazione · min(1, (V/H)max / (V/H))
```

La compensazione del moto in avanti toglie lo scorrimento dovuto al volo (k = 0,95, STIMA), non quello della rotazione dell'asse:
in virata l'obliqua si muove. Oltre (V/H)max = 2 rad/s (STIMA) la compensazione della panoramica non tiene dietro. Per l'IR a righe
non c'è posa: lo specchio fa 1000 righe al secondo (STIMA) e fra due righe, oltre V/H = IFOV × righe/s = 1,5 rad/s, resta un buco
`max(0, V / righe_s − IFOV · H)`, più la rotazione dell'asse in un periodo di riga per `D`. Il rateo dell'asse `|a − a′| / Δt` in °/s
è quello della pagina RIC.

**Il contrasto.** Per la pellicola: `contrasto_fondo` (il suolo della cella; 0,5 su strada per i mezzi delle colonne) × la luce ×
Koschmieder `exp(−3,912 · D / V)`, 0 dietro una nube. La luce: 1 sopra la soglia della pellicola (6300 lux la panoramica, 12 600
l'obliqua: CALCOLO del dossier 40 §2.5 per una pellicola tipo ISO 400), sotto scende con `1 + log10(E / Emin) / 1,5` fino a 0
cinque diaframmi sotto (STIMA). Per l'IR: `min(|T − Tsuolo| / 5 K, 1) × 0,6 × exp(−β · D)`, con 0,6 la sensibilità minore dello Zima
senza raffreddamento a bombola (STIMA); il centro del fotogramma usa la lamiera d'un mezzo fermo, gli oggetti la loro temperatura
come il ФКП (§C6.3.13).

**Il grado e gli oggetti** sono quelli del ФКП: `g = √(G² + m²) · max(1, √(0,3 / C))`, `G = √(g⊥ · gs)` per il fotogramma e
`g⊥` per gli oggetti; il grado dalla scala del §C6.3.13; per ogni oggetto dentro il riquadro della camera (la stessa raccolta,
`pezzi_nel_riquadro`), rilevato, riconosciuto, identificato con la tabella delle classi.

**I difetti della ripresa** (la pagina RIC e le strisce; C8: la qualità della ripresa, non il valore di ciò che si è visto):

| Difetto | Quando |
|---|---|
| QUOTA | la quota sul suolo fuori dal campo del sensore, o l'asse che non tocca il terreno |
| LUCE | la pellicola sotto la soglia di lux al centro |
| MOSSO | il mosso più grande della coppia di linee |
| FOSCHIA | pellicola: il contrasto sotto 0,1 senza nube né buio (PROPOSTA DI GIOCO) |
| TERMICO | IR: il contrasto sotto 0,05, cioè 0,4 K fra un mezzo fermo e il suolo (il crossover; PROPOSTA DI GIOCO) |
| NUBE | una nube fra l'aereo e il centro |
| RATEO | l'obliqua oltre 0,5°/s |
| V/H | la panoramica oltre la compensazione, l'IR oltre lo specchio |

**La cadenza.** Panoramica: un fotogramma ogni `0,75 · H · (1 − 0,15) / V` (la copertura del fotogramma 68 mm / 90,5 mm, il 15 % di
sovrapposizione), mai meno di 0,25 s (STIMA). Obliqua: `2 · D · tan(8,5°) · (1 − 0,6) / V` col 60 % per la coppia stereo, mai meno di 1 s.
IR: un'immagine ogni 2 s di striscia (PROPOSTA DI GIOCO: la pellicola è continua), e la pellicola si consuma a secondi. Le macchine
riprendono solo con le finestrelle tutte aperte. Le **strisce**: un tratto ogni 0,5 s per sensore in ripresa, largo `10 · H` la
panoramica, `2 · H · tan 60°` l'IR, e per l'obliqua da `H / tan(15° + 8,5°)` a `H / tan(15° − 8,5°)` dalla sua parte.

**AUTO.** Un sensore scelto riprende se un punto del piano il cui nome comincia per «B» cade nella sua striscia (con 200 m di
margine) fra 1,5 km prima e 1,5 km dopo (per l'obliqua, metà della copertura del fotogramma se è di più); le finestrelle si
aprono quando questo succederà entro `V · (1 s + apertura)`. PROPOSTA DI GIOCO.

**L'ELINT.** Ogni secondo, per ogni radar acceso della difesa e dei reparti NATO (non quelli che volano, non i nostri), in banda
2–18 GHz, entro ±25° d'elevazione (più il rollio), in vista:

```
Pr = 10 · log10(Pt) + Gt + Gr − perdite + 20 · log10(λ / 4πR) + (lobo principale ? 0 : lobi laterali)     ≥ −70 dBm
```

con `Gr` = 6 dBi, perdite 3 dB, soglia −70 dBm (STIME). Il lobo principale: un illuminatore se guarda il Prizrak; un radar che gira
se il fascio ci è passato sopra nell'ultimo secondo. La riga tiene la frequenza, il regime di ripetizione (dal tipo d'elaborazione:
CW l'onda continua, BASSA la scoperta, MEDIA un impulsi-Doppler a terra; i numeri veri delle PRF restano riservati, dossier 06 §0) e
**il lato** (destra o sinistra della prua). In volo la pagina RIC elenca solo questo, degli ultimi 10 s.

**L'analisi a terra** (`analisi_elint`, al debriefing): le righe di un radar in passate (un silenzio di 60 s ne chiude una); la base
è la strada fatta mentre lo si sentiva, la più lunga. Il semiasse lungo:

```
a = max( (30 − 20 · min(base / 50 km, 1)) / √passate · (due lati ? 0,5 : 1),  2 km )        b = a / 2
```

di traverso alla rotta della passata più lunga (la distanza si sa peggio della direzione); il centro è la verità spostata fino a
sette decimi dei semiassi, dal seme della sortita. Una passata dà 10–30 km [M] (dossier 40 §3.2); il resto è PROPOSTA DI GIOCO. Le
esche radar e i radar dismessi non ci sono ancora nel motore: quando ci saranno, ingannano anche l'ELINT.

## C6.4 Parametri

Da `engine/nucleo/include/nucleo/torretta.hpp`, `brandeggio.hpp`, `engine/app/volo_prova.hpp`, `volo_bersagli.cpp` e
`data/scenari/luce.toml`, versione 0.72.6, scritta a mano.

### C6.4.1 Meccanica e brandeggio

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Elevazione | 0 … −160 | ° | `LimitiTorretta::el_min/el_max` | dossier 02 §1.2 (Kaira) | [A] |
| Azimut | ±35 | ° | `az_min/az_max` | dossier 02 §1.2 | [A] |
| Riposo | az 0, el −20 | ° | `el_riposo` | scelta di gioco | STIMA |
| Velocità massima | 15 | °/s | `vel_max` | concept 02 §2 | [B] |
| Accelerazione massima | 60 | °/s² | `acc_max` | concept 02 §4.5 | STIMA |
| Prontezza | 0,08 | s | `tau` | — | STIMA |
| Uscita e rientro | 4 | s | `volo_prova.cpp:2798` | concept 02 §2 | [B] |
| Occhio sotto il riferimento | 2 | m | `s.z − 2` | — | STIMA |
| Maschera delle baie | \|az\| ≤ 20, el 0 … −35 | ° | `mascherata` | concept 02 §2 | [B] |
| Fondo scala | 1 | campo/s | `RegolazioniBrandeggio::fondo_scala` | concept 02 §4.5 | STIMA |
| Zona morta, esponente | 0,06; 2 | — | `zona_morta`, `esponente` | concept 02 §4.5 | STIMA |
| Passo di un tocco | 1/16 | campo | `passo_campi` | concept 02 §4.5 | STIMA |
| Tocco / rampa | 0,2 s; 0,15 → 1 campo/s in 1,2 s | — | `tocco_s`, `rampa_*` | concept 02 §4.5 | STIMA |
| Mouse a sfera | 400 | conteggi/campo | `conteggi_per_campo` | concept 02 §4.5 | STIMA |
| Mouse a leva | 80 | pixel a fondo scala | `pixel_fondo_scala` | concept 02 §4.5 | STIMA |
| Lento | × 0,25 | — | `lento` | concept 02 §4.5 | STIMA |
| Correzione agganciata | × 0,25 | — | `volo_prova.cpp:2845` | concept 02 §4.5 | STIMA |
| Quantizzazione | 1/4096 campo/s; 1/65536 campo | — | `Brandeggio::quantizza` | — | scelta di progetto |

### C6.4.2 Canali, contrasto, inseguimento

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Campi TV (larghezza) | 16; 4,7; 1,0 | ° | `CAMPO_TV_DEG` | dossier 02 §1.2 (16° e 4°40′), §7 (1°) | [M]; 1° FINZIONE |
| TV piena / cieca | 50 / 1 | lux | `luce.toml` `[canali]` | 50 lux delle armi TV, dossier 03; 1 lux STIMA | [M] / STIMA |
| BL abbagliato / pieno | 100 / 0,25 | lux | idem | — | STIMA |
| BL, minimo sotto le stelle | 0,25 | — | `bl_minimo` | — | STIMA |
| Campi BL | 7,3; 3,65 | ° | `bl_campo_largo`, `bl_campo_stretto` | concept 02 (Merkuriy 7,3°×5,5°); zoom ×2 | [B] |
| Moltiplicatori BL del riconoscimento | 0,7 / 0,3 / 0,1 | — | `bl_portata_*` | dossier 07 §5.4 | [B] |
| Campo IR, righe | 3 × 2; 64 | °; righe | `luce.toml` `[termico]` | concept 02 §2 (Khod) | [B] |
| Righe TV e BL | 400 | — | `RIGHE_TV` | concept 02 §8 | STIMA |
| Righe minime sull'oggetto | 6 (IR: 3) | — | `RIGHE_MIN`, `righe_min` | — | STIMA |
| Contrasto per agganciare / per perdere | 0,2 / 0,14 | — | `CONTRASTO_MIN`, `CONTRASTO_PERSO` | dossier 02 §1.2 (0,2) | [M] / STIMA |
| Contrasto per suolo | 0,25 … 0,7 | — | `contrasto_a` | — | STIMA |
| Finestra | 0,1 del campo | — | `finestra_m` | — | STIMA |
| Memoria | 8 | s | `MEMORIA_S` | concept 02 §3 | [B] |
| Deriva dell'area | trama < 0,1; 5·10⁻⁴ rad/s | — | `TRAMA_MIN`, `DERIVA_RAD_S` | — | STIMA |
| Carro riconosciuto | 6000 m per 2,5 m al campo stretto | m | `CARRO_RICONOSCIUTO_M`, `CARRO_M` | dossier 02 §1.1 | [M] |
| Visibilità massima | 45 | km | `VISIBILITA_MAX_M` | — | STIMA |
| Attenuazione IR | 0,2 | km⁻¹ | `beta_km` | dossier 06 §5.2 | [M] |
| Contrasto IR pieno | 5 | K | `contrasto_pieno_k` | dossier 07 §6.1 | STIMA |

### C6.4.3 Laser

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Acceso al massimo | 40 | s | `LASER_MAX_S` | concept 02 §2 | [B] |
| Raffreddamento | 60 | s | `LASER_RAFFREDDA_S` | concept 02 §2 | [B] |
| AUTO | T−12 | s | `LASER_AUTO_S` | concept 02 §4.3 | STIMA |
| Lunghezza d'onda per l'estinzione | 1,06 | µm | `estinzione_laser_km` | dossier 02 §1.2 (neodimio) | [M] |
| Soglia di trasmissione, andata e ritorno | 0,02 | — | `volo_prova.cpp:804` | dossier 07 §7.1 | STIMA [B] |
| Codice | K1–K5, K2 alla partenza (fino alla 0.76 K2, uno solo) | — | pagina LASER | — | — |
| Portata della linea di mira | 40 | km | `punto_a_terra` | — | limite di calcolo |

### C6.4.4 Fotoregistratore ФКП (1.1.0)

Da `data/sensori/fkp.toml`.

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Fotogrammi | 700 | — | `[pellicola] fotogrammi` | 20 m da 35 mm, passo di 6 perforazioni (dossier 40 §2.1) | CALCOLO su [A] |
| Posa | 1/20 | s | `posa_s` | ФКП-ЕУ | [A] |
| Raffica | 9 | /s | `raffica_hz` | 8–10/s | [A] |
| Raffica dopo l'ultima partenza | 2 | s | `raffica_dopo_s` | ФКП-ЕУ | [A] |
| Serie | 1 | s | `serie_s` | modi ottici | [A] |
| Automatico, asservita / agganciata | 1,75 / 1 | s | `automatico_s`, `automatico_aggancio_s` | radar in emissione / agganciato | [A]; la corrispondenza PROPOSTA DI GIOCO |
| Automatico al decollo | acceso | — | `automatico` | — | PROPOSTA DI GIOCO |
| Contrasto di riferimento / minimo | 0,3 / 0,02 | — | `[immagine]` | come la soglia della torretta | STIMA |
| Rilevato | 1 coppia di righe | — | `johnson_rileva` | Johnson | [M] |
| Mimetizzato | × 1,5 | — | `mimetizzato`, `rete_m` 15 m | — | STIMA |
| Soglie del grado | 9 · 4,5 · 2,5 · 1,2 · 0,75 · 0,40 · 0,20 · 0,10 | m | `niirs_m` | NIIRS ridotta al GRD | STIMA |
| Oggetti per fotogramma | 24 | — | `oggetti_max` | — | limite di calcolo |
| Raggio dei corpi del mondo | 3000 | m | `raggio_max_m` | portata utile del ФКП-ЕУ, 3 km [A] | limite di calcolo |

### C6.4.5 Il contenitore «Rakurs» (1.2.0)

Da `data/sensori/rakurs.toml`.

| Grandezza | Valore | Dove | Natura |
|---|---|---|---|
| Massa | 750 kg | `[contenitore] massa_kg` | STIMA sul KKR-1 (800 kg pieno [M]) |
| Finestrelle: apertura, firma da sotto | 1 s, × 2,5 | `[finestrelle]`, firma «finestrelle» | STIMA [B] |
| Panoramica: focale, diaframma, campo | 90,5 mm, f/3,5, 160° | `[panoramica]` | [M] AP-402M |
| Qualità piena, striscia | ±60°, 10 × quota | `utile_deg`, `striscia_quota` | PROPOSTA DI GIOCO; [B] 2fly |
| Resa in volo | 25 linee/mm | `linee_mm` | 20–30 [M], il mezzo STIMA |
| Carica | 800 fotogrammi | `fotogrammi` | CALCOLO su [M] (240 m) |
| Quote | 150–2000 m | `quota_m` | [M] |
| Posa, compensazione, V/H max | 1/1000 s, 0,95, 2 rad/s | | CALCOLO §2.5; STIMA; STIMA |
| Soglia di luce | 6300 lux (Sole a 5–7°) | `lux_min` | CALCOLO §2.5, ISO 400 |
| Copertura, sovrapposizione, ciclo | 0,75 × quota, 15 %, 0,25 s | | CALCOLO; CALCOLO; STIMA |
| Obliqua: focale, diaframma, resa | 1000 mm, f/7, 20 linee/mm | `[obliqua]` | FINZIONE su [M] (Телемар-7М); 15–25 CALCOLO/STIMA |
| Campo, depressione | 17°, 15° | `campo_deg`, `depressione_deg` | CALCOLO (30 cm a 1000 mm); PROPOSTA DI GIOCO |
| Quote, rateo massimo | 3000–15 000 m, 0,5°/s | | R8; STIMA che regge (CALCOLO §2.5) |
| Posa, soglia di luce, Sole | 1/500 s, 12 600 lux, 12° | | concept 05; CALCOLO §2.5; STIMA dentro 10–15° |
| Carica, sovrapposizione | 250, 60 % | | concept 05 (non verificabile); PROPOSTA DI GIOCO |
| IR a righe: IFOV, campo, quote | 1,5 mrad, ±60°, 200–1000 m | `[ir_righe]` | [B] Zima |
| Pellicola, righe/s, sensibilità | 15 min, 1000, × 0,6 | | non verificabile; STIMA; STIMA |
| ELINT: banda, soglia, guadagno | 2–18 GHz, −70 dBm, 6 dBi | `[elint]` | [B] non verificata; STIMA; STIMA |
| Settori, elevazione, pellicola | 25–30°, ±25°, 5–10 h | | [M] |
| Analisi: 8 h per ora registrata | | `analisi_h_per_h` | [M] |
| Ellisse: 30 → 10 km con la base fino a 50 km, ÷√passate, × 0,5 coi due lati, minimo 2 km, b = a/2, pausa 60 s | | `[elint.analisi]` | 10–30 km [M]; il resto PROPOSTA DI GIOCO |
| Immagini | 256 × 56 (panoramica, IR), 128 × 128 (obliqua), 16 grigi | `immagine` | PROPOSTA DI GIOCO |

## C6.5 Cosa si sente in gioco

- **Spingete per far girare.** Il comando è una velocità in campi al secondo: nel campo stretto la torretta è lenta e
  precisa (1°/s), nel largo va al massimo dei 15°/s. Per cercare: campo largo; per mirare: stretto, col tasto lento.
- **La torretta ha massa.** Parte e si ferma con un quarto di secondo d'inerzia. Passando bassi sopra il bersaglio la
  linea di mira gira più in fretta di 15°/s e la torretta resta indietro (volume 1, capitolo 9, §9.5.1).
- **Lasciata, resta ferma rispetto all'aereo**; sul terreno resta solo agganciata. Agganciata, segue il punto anche
  dietro, oltre −90°, finché resta entro ±35° di lato: una virata dopo lo sgancio porta il bersaglio di lato o sopra
  il piano della pancia, e il laser si perde.
- **Il punto vuole tre cose.** Da 5 km un oggetto di 8 m è poco più di 2 righe su 400 nel campo largo, 37 nel campo
  stretto: si aggancia solo stretto. Con 45 km di visibilità il contrasto tiene fino a 13 km su un prato e a 2,6 km
  su conifere; con 10 km di visibilità a 2,8 e 0,6 km (CALCOLO).
- **Di notte la TV è cieca sotto 1 lux**, e scende in logaritmo sotto i 50. Il BL vede con la Luna (fattore 1 sopra
  0,25 lux, 0,66 a 0,01 lux, 0,25 sotto le stelle) ma si acceca di giorno.
- **Il nome arriva tardi.** Un carro si riconosce a 8,4 km in TV al campo stretto, 1,8 km al medio, 0,5 km al largo;
  5,9 km col BL stretto e la Luna piena; 0,8 km col termico (CALCOLO, gli stessi numeri del volume 1).
- **Il laser** dura 40 s di fila. Acceso troppo presto, vi lascia al buio per un minuto proprio nell'ultima parte della
  caduta: AUTO lo accende negli ultimi 12 s. Con 10 km di visibilità la foschia lo ferma oltre 11,7 km; con 5 km oltre
  5,3 km; con 2 km oltre 1,5 km (CALCOLO, andata e ritorno).
- **Fuori il meno possibile**: da sotto la torretta quintuplica la firma per tutti i 4 s di ogni manovra.

## C6.6 Limiti noti

**Il modello semplifica.**
- La torretta non trema: né le vibrazioni sopra 4 g o in turbolenza, né lo stabilizzatore che riduce il tremolio di 60
  volte (dossier 02 §1.2). Un tremolio della struttura c'è, ma solo nella vista del pilota.
- TV e BL sono pronti subito: il riscaldamento del concept (TV 20 s, BL 30 s) non c'è. Né l'otturatore contro il Sole
  basso.
- Il contrasto si calcola da suolo, distanza e luce, non dall'immagine. Il fumo si vede ma non copre niente, né la
  torretta né il laser.
- La **macchia è un punto**: niente divergenza (concept 02 §6: circa 1 m a 5 km [B]), niente energia al cercatore,
  niente codici diversi da quelli della pagina LASER (dalla 0.77, §C6.3.11). Il punto non «salta» in memoria.
- **Nube e foschia sul laser si controllano solo con un punto a terra** (asservita o agganciata): a torretta LIBERA
  `nube_mira_` e `foschia_laser_` restano falsi e la macchia c'è comunque dove la linea di mira tocca terra
  (`volo_prova.cpp:802–804`). Senza aggancio non c'è consenso allo sgancio, quindi pesa poco; segnalato nelle note.
- Il brandeggio lavora anche a torretta rientrata (`Torretta::aggiorna` gira sempre), ma all'uscita la torretta torna
  a riposo, quindi non si vede.
- Il registratore conserva solo l'ultima immagine utile per il debriefing; nessuna foto, nessun nastro video da
  rivedere.
- Guasti: la torretta guasta (danni, capitolo E1) perde immagine e laser e rientra ancora; mancano i guasti parziali, la
  finestra incrinata e la torretta bloccata fuori.

**Discordanze fra codice e dossier** (vale il codice).

| Che cosa | Codice | Dossier o concept |
|---|---|---|
| Soglia di luce della TV | cieca a 1 lux, piena da 50 (`luce.toml`) | `lux_minimi = 10` (concept 02 §8) |
| Portata di designazione del laser | nessuna, salvo foschia e i 40 km del calcolo | 8 km (dossier 02 §1.2 e §7 [M]; concept 02 §8) |
| Telemetro | non c'è; la distanza scritta è geometrica | ±7 m a 8 km, «un impulso aggiorna distanza e posizione» (dossier 02 §1.2 [M]; concept 02 §3) |
| Codici del laser | cinque, K1–K5, dalla 0.77 (fino alla 0.76 uno, K2) | cinque cadenze (dossier 02 §1.2 [M]) |
| Campo stretto della TV | 1,0° (×16) | Kaira: 4°40′ × 3°20′, circa ×3,5 (dossier 02 §1.2 [M]); l'1° è la proposta per il Prizrak (§7, FINZIONE) |
| Velocità fine | nessuna velocità fine: la precisione viene dal campo (1°/s, 0,25°/s col lento) | «fine 0,5°/s» (concept 02 §2) |
| Ricevitore laser | assente | 0 … −40° d'elevazione sulla Kaira (dossier 02 §1.2 [M]) |
| Firma della torretta fuori | × 1,3 davanti, × 1,5 di lato, × 5 sotto | dossier 01: +0,2–0,5 m² frontale-inferiore; vale il concept, più recente (`firma.toml:186`) |
| Riconoscimento TV | proporzione lineare dal carro a 6 km | criteri di Johnson su righe e cicli (concept 02 §6; dossier 02 §1.6) |

## C6.7 Casi di prova

**Brandeggio** (`engine/test/prove_nucleo.cpp`, passo di 1/60 s):
- «brandeggio: un tocco del tastierino è un passo di 1/16 di campo»: `passo_x = 0,0625`, `vel_x = 0`; rilasciato, niente.
- «brandeggio: tenuto, la velocità sale da 0,15 a 1 campo/s in 1,2 s dopo il tocco»: 0,15 a 0,2 s, 1,0 a 1,6 s.
- «brandeggio: le diagonali non sono più veloci e il lento divide per quattro»: il passo in diagonale ha modulo 1/16;
  l'asse pieno col lento dà 0,25.
- «brandeggio: zona morta e curva dell'asse analogico»: 0,05 → 0; 0,53 → 0,25 (metà corsa utile, al quadrato); −1 → −1.
- «brandeggio: 400 conteggi del mouse a sfera spostano di un campo».

**Torretta** (`prove_nucleo.cpp`):
- «torretta: la velocità è limitata a 15°/s anche nel campo largo»: chiesti 16°/s, la velocità arriva a 15,0.
- «torretta: si ferma sull'obiettivo senza superarlo e segnala il limite»: verso 10°, massimo ≤ 10° + 10⁻⁶; spinta a
  destra, `al_limite` e obiettivo a 35°.
- «torretta: nel campo stretto un passo è 1/16 di grado».
- «torretta: determinismo, stessa impronta dagli stessi comandi»: 1000 passi col comando quantizzato.

**Stabilizzazione** (`prove_grafica.cpp`, «volo: la torretta agganciata resta sul punto del terreno mentre l'aereo
vola»): agganciata, dopo 3 s di volo, circa 700 m, il punto guardato è entro 5 m da quello agganciato. Senza l'anticipo
resterebbe indietro.

**Riposo, libera, agganciata** (`prove_mfd.cpp`):
- «volo: appena uscita la torretta guarda avanti e 20° in basso, finché non la si comanda»: az 0, el −20; con le baie
  aperte è MASCHERATA; il comando la libera; SERV la riporta a −20° in 12 s.
- «torretta: lasciata la mano resta ferma dove l'ho messa, volando; agganciata segue il punto; INS e il comando la
  sganciano»: un minuto di volo, 14 km, e gli angoli non cambiano di 10⁻⁶; agganciata con INS, dopo 3 s guarda entro
  30 m dal punto; due tocchi la liberano.

**Inseguimento** (`prove_mfd.cpp`):
- «inseguimento: il punto vuole l'oggetto nella finestra, abbastanza grande e con contrasto; solo lui dà il nome». Verso
  l'HPI della sezione A, a 5 km e 2000 m più in alto. A 400 + 400 m dall'oggetto: NIENTE. Sull'oggetto al campo largo:
  PICCOLO (il commento della prova dice 3 righe; con 8 m sono 2,3, CALCOLO). Al campo stretto: PUNTO, entro 1 m
  dall'HPI, e il nome «HPI della sezione A». Un altro tocco: area, SOLO TERRENO.
- «inseguimento: nascosta per più di 8 s la memoria finisce, e la torretta torna asservita».

**Limiti del brandeggio** (`prove_hud.cpp`):
- «torretta: col punto fuori dal brandeggio si ferma al limite, non percorre tutta la corsa, e lo riprende quando
  rientra»: oltre 30 s fuori, l'elevazione non si muove; rientrato, guarda entro 30 m dal punto.
- «torretta: i limiti sono quelli reali, ±35°, e in circuitazione il punto non si tiene né alto né basso»: meno del 5%
  del tempo sul punto, da 5000 e da 1500 m.

**Canali e riconoscimento** (`prove_missione.cpp`):
- «notte: la TV è cieca, il canale BL vede ma non di giorno; il campo cambia col canale»: a mezzogiorno TV 1,0 e BL 0;
  a mezzanotte con la Luna piena BL > 0,8 e campo ≤ 7,3°; nell'eclissi fra 0,25 e 0,5.
- «notte, nodo 35: il riconoscimento dipende dal canale e dalla luce»: di notte la TV dà 0; il BL fra 0 e 8400 m;
  nell'eclissi meno.

**Laser** (`prove_armi_scena.cpp`, «volo: baie, laser a 40 s con 60 s di raffreddamento, sgancio negato sotto la quota
minima»): con la torretta dentro non si accende; fuori sì; acceso a 39 s, spento e in RAFFR a 40,5 s; riacceso, resta
spento; in RAFFR dopo altri 59 s, libero dopo 61,5 s. E `prove_mfd.cpp`, «mfd: AUTO accende il laser a T−12 e la bomba
arriva guidata; il nastro segna gli eventi»: con più di 12,5 s all'impatto il laser aspetta; si accende fra 11 e 12 s
prima; la bomba cade entro 15 m dall'HPI; dopo, il laser si spegne da solo.

**Fotoregistratore ФКП** (`engine/test/prove_fkp_105.cpp`, 1.1.0): i dati e le formule (2 coppie di righe a 1000 m nel
campo ×3,5: `g⊥ = 0,31 m`; il grado cala col dettaglio; il carro di 2,3 m rilevato, riconosciuto, identificato,
mimetizzato); `K` uno e tenuto uno al secondo, l'automatico agganciato uno al secondo, il segno sul nastro e il nastro
fermo, la pellicola che finisce e lo dice; la raffica allo sgancio (19 fotogrammi in 2 s); il grado che cala con la
distanza (4 → 2 → 1 a 1,2, 4,4 e 9,6 km), col mosso (la torretta a riposo, bassa: 3,7 m di mosso, grado 3 invece di 4), con la
foschia (4 km di visibilità: contrasto 0,34 → 0,008, grado 2 → 0) e di notte in TV (grado 0), e che al termico di notte tiene
(grado 4); l'esca fredda al termico (contrasto 0,10 contro 0,79 dell'HPI vero); «Porta aperta» con `K` (impronta
6A78DFAAD2A08B30, 28 776 passi, PARZIALE 3), i fotogrammi uguali nel replay e i nastri di prima senza ФКП; il bit 62.

**Esempio svolto a mano** (ФКП): TV ×3,5 (4,7° × 0,75 = 3,525° = 0,0615 rad), 400 righe, D = 2000 m, δ = 30°, torretta
stabilizzata (m = 0), C = 0,45. `g⊥ = 2 · 0,0615 / 400 · 2000 = 0,615 m`; `gs = 0,615 / 0,5 = 1,23 m`; `G = √(0,615 · 1,23) =
0,87 m`; `C > 0,3`, quindi `g = 0,87 m`: grado 5 (fino a 1,2 m). Un HPI (3,3 m) a 2000 m ha `g = 0,615 m`: rilevato (3,3 / 0,615
= 5,4), non riconosciuto (0,615 > 0,58); col campo ×16, `g = 0,13 m`, identificato.

**Registratore** (`prove_missione.cpp`, «registratore: con la bomba in volo prende l'immagine della torretta anche se
sullo schermo non c'è (0.72.2)»): dalla vista esterna, l'immagine registrata ha larghezza e tempo.

**Esempi svolti a mano.**
- *Koschmieder*: prato, `C_0 = 0,6`, V = 45 km. `0,2 = 0,6 · exp(−3,912·d/45)` → `d = 45 · ln 3 / 3,912 = 12,6 km`.
- *Laser nella foschia*: V = 10 km, q = 1,3. `β = 0,3912 · 1,927^(−1,3) = 0,167 km⁻¹`. Su 8 km, una via, passa il 26%
  (il dato del concept 02 §6). La macchia sparisce dove `exp(−0,167·2R) < 0,02`, cioè oltre `R = 3,912 / (2·0,167) =
  11,7 km`.
- *Riconoscimento IR*: carro, 3,5 m. `R = 3,5 · 64 / (8 · 0,0349) = 802 m`.

**Il contenitore «Rakurs»** (`engine/test/prove_rakurs_106.cpp`, 1.2.0):
- i dati e le formule: GRD della panoramica a 200 m 0,088 m e dell'obliqua a 50 km 2,5 m; la carica copre circa 500 × quota; a 200 m e
  950 km/h un fotogramma ogni 0,48 s, 6–7 minuti di carica; il traverso dell'obliqua da 5000 m;
- l'analisi ELINT: una passata di 15 km da un lato, un'ellisse di 24 × 12 km; due passate dai due lati, 8,5 × 4,3 km; la verità dentro;
- il carico: «B2=rakurs» va e torna dal testo; due Rakurs o uno in una laterale non passano; 750 kg al baricentro della baia;
- la firma: ×2,5 da sotto, uguale di lato; nel volo il bit con le finestrelle in moto e aperte, non chiuse;
- i sensori dentro e fuori dal loro campo, a mezzogiorno, col Sole a 2° e a 8°, di notte; la carica che finisce; il mosso dell'obliqua
  in virata (rateo da 0,08 a 2,7°/s); l'IR dal crossover alla notte; l'ELINT che sente la batteria dal lato giusto e non la sente spenta;
  AUTO sopra un punto B; le strisce piene e tratteggiate;
- «Porta aperta» col pilota di prova: impronta `6A78DFAAD2A08B30` a regola accesa e spenta; col Rakurs i fotogrammi, le strisce e
  le righe ELINT uguali nel replay.

## C6.8 Fonti

- Dossier 02 §1.1–§1.6 (Kaira, Klen, Shkval, Merkuriy, Khod; criteri di Johnson), §7 (dotazione proposta).
- Concept 02, `docs/02_concept_torretta_ottica.md`: §2 (il sistema), §2.1 (il termico), §3 (stati), §4.5 (brandeggio),
  §6 (fisica e limiti), §8 (schema dei dati).
- Dossier 07 §5.4 (moltiplicatori della notte), §6.1 (contrasto termico), §7.1 (soglia del laser), §7.5 (appannamento);
  dossier 06 §5.2 (attenuazione IR); dossier 18 (GRD, §8.2, §10).
- Dossier 40 §2.1 (il ФКП-ЕУ del MiG-29), §4.3 (la tabella di decifrabilità del 1957), R1–R4, R18 (1.1.0); §2.2–§2.5, §3, R6–R13
  (il contenitore «Rakurs», 1.2.0).
- Dati: `data/scenari/luce.toml` (`[canali]`, `[termico]`), `data/aerei/prizrak/firma.toml` (`torretta_fuori`),
  `data/comandi/comandi.toml` (tasti e `inverti_mouse`).
- Codice: `engine/nucleo/include/nucleo/torretta.hpp`, `brandeggio.hpp`; `engine/nucleo/src/torretta.cpp`,
  `brandeggio.cpp`; `engine/app/volo_prova.hpp`, `volo_prova.cpp` (`stabilizza_torretta`, `comando_aggancio`,
  `punto_a_terra`, `fattore_canale_a`, `campo_vista`, `mascherata`, `disegna_torretta`, il laser in `passo_armi`),
  `volo_bersagli.cpp` (`contrasto_a`, `contrasto_termico`, `portata_riconosce`, `prova_punto`,
  `aggiorna_inseguimento`), `volo_mfd.cpp` (pagina LASER), `meteo.cpp` (`estinzione_laser_km`).
- Volume 1: capitolo 7 (tutto), capitolo 8, capitolo 9 (§9.5), capitolo 11 (§11.9, §11.10), appendice A.
- Capitoli di questo volume: C3 (firme), C4 (firma IR), D1 (armi guidate), E1 (danni), E2 (meteo e termico).
