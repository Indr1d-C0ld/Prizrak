# E2 — Meteo e termico

*Riferimenti: dossier 07 (meteo, scie, scoperta visiva, termico, astronomia) e 22 (radar meteo di bordo); dossier 06 §2.5 per
la pioggia sui radar. Codice: `engine/app/meteo.hpp`, `meteo.cpp`, `volo_tempo.cpp`, `volo_radar_meteo.cpp`, `sole.hpp`,
`termico.hpp`, `volo_prova.cpp` (`aggiorna_cielo`, `livello_per_lux`, `nube_fra`, `passo_notte`), `engine/nucleo/src/radar.cpp`
(`gamma_pioggia_db_km`, `CampoPioggia`), `engine/nucleo/src/volo.cpp` (`Turbolenza`), `engine/grafica/src/resa_terreno.cpp`
(`StratoNube::densita`). Dati: `data/scenari/meteo.toml`, `data/scenari/luce.toml`, `data/sensori/radar_meteo.toml`. Versione
del codice: 0.73.1.*

*L'uso in volo è al volume 1, capitolo 11 e capitolo 12, §12.1.3–§12.1.4: qui non si ripete. Questo capitolo tratta il mezzo:
l'atmosfera, la luce e le temperature di fondo. Come la luce e la visibilità decidono se un occhio o un sensore scopre il
Prizrak (Andrews, soglia di contrasto, firma IR) è in C4; i canali della torretta (TV, BL, termico) e le loro soglie in C6 e
nel volume 1, capitolo 7; l'equazione radar e l'eco della pioggia sui radar NATO in C1 e C2.*

## E2.1 Cosa simula

Un solo stato del tempo per tutto il teatro, funzione del giorno, dell'ora e di un seme: sei regimi sinottici che si
succedono, con nubi a strati, pioggia, nebbia, visibilità, vento in quota, turbolenza e celle temporalesche. Da quello stato,
e dal Sole e dalla Luna calcolati per data, ora e luogo, vengono la luce al suolo, le temperature delle superfici per il
termico, il ghiaccio, la scia e quel che vede il radar meteo di bordo. Le stesse leggi valgono per il Prizrak e per chi lo
cerca.

## E2.2 Stato

*Nel gioco* all'8/11/2026, versione 0.73.1; riletto alla 0.104.0 (15/12/2026), senza cambi nel modello. I sottomodelli sono entrati così:

| Sottomodello | Nodo, versione | Stato |
|---|---|---|
| Sole (posizione, lux) | nodo 28, 0.28.0 | nel gioco |
| Luna, eclissi del 17/10/1986, palette notturne, bengala | nodo 34, 0.34.0 | nel gioco |
| Cielo che avanza in volo, legge di Ward, bilancio termico | nodo 35, 0.35.0 | nel gioco |
| Regimi, nubi, nebbia, luce sotto il coperto, previsione del briefing | nodo 36, 0.36.0 | nel gioco |
| Vento in quota, celle, ghiaccio, scie, radar meteo, attenuazione della pioggia | nodo 39, 0.39.0 | nel gioco |
| Grandine, appannamento, ghiaccio su spinta e anemometro, eco della pioggia | nodo 40, 0.40.0 | nel gioco |
| Nebbia per aeroporto (minimi e ATIS) | 0.52.0 (limiti del nodo 51) | nel gioco |
| Forma visibile delle nubi (cumuli, strati, cirri, cumulonembi, pioggia) | 0.70.0 | nel gioco, solo resa |
| Cielo fisso col tempo che passa e con le celle; nubi col vento a metà strato; previsione con la base più bassa | correzione 0.73.1 | nel gioco |
| Geografia dei fronti, neve, profilo T(z) col regime, persistenza delle scie | — | concept (dossier 07 §3.2, §4.4) |

## E2.3 Il modello

### E2.3.1 Il generatore dei regimi

**Successione dell'anno.** Al caricamento (`Meteo::carica`, `engine/app/meteo.cpp:21`) il generatore stende una sola
successione di tratti dal 1° gennaio alle 00:00 per 370 giorni. Parte dal primo regime marcato `generato` (il sereno) e per
ogni tratto k:

```
durata_k  = max(1 h, D_r · (0,5 + u(seme, k, 1)))              meteo.cpp:87
seguito_k = estratto fra i «dopo» del regime con i loro «pesi», da u(seme, k, 2)   meteo.cpp:91–96
```

- `D_r` è la durata media del regime (`durata_h`); `u(seme, a, b)` è un numero fra 0 e 1 da un hash a 64 bit (SplitMix,
  `estrai`, `meteo.cpp:12`), con `seme = 1986` dal file. La durata è quindi **uniforme** fra metà e una volta e mezzo la
  media.
- La successione non dipende dall'anno: il giorno è il giorno dell'anno, e ogni anno ha lo stesso tempo.

**Lo stato a un'ora.** `Meteo::a(giorno, ora)` (`meteo.cpp:141`) calcola `h = (giorno − 1) · 24 + ora`, trova il tratto che
lo contiene e la frazione di vita del regime

```
f = (h − inizio) / (fine − inizio)          0 all'inizio del regime, 1 alla fine
```

Ogni voce del regime scritta come coppia `[da, a]` vale `da + (a − da) · f`: un prefrontale comincia limpido e finisce
coperto. Al passaggio da un regime all'altro i valori **saltano**: non c'è interpolazione fra regimi. Lo stato dipende solo
da `giorno`, `ora` e dal seme del file: due sortite alla stessa ora trovano lo stesso cielo, e un nastro lo rifà.

**Esempio svolto** (CALCOLO con le formule sopra e il file 0.72.6). Attorno al 17 ottobre (giorno 290):

| Da | A | Regime | Ore |
|---|---|---|---|
| 15/10 09:13 | 15/10 17:03 | fronte freddo | 7,8 |
| 15/10 17:03 | 17/10 04:46 | postfrontale | 35,7 |
| 17/10 04:46 | 18/10 05:15 | sereno | 24,5 |
| 18/10 05:15 | 18/10 19:31 | prefrontale | 14,3 |
| 18/10 19:31 | 19/10 21:06 | settore caldo | 25,6 |

Il 17 è sereno dalle 04:46: l'eclissi della sera si vede (volume 1, §12.1.4). Sull'anno il generatore passa il 14% delle ore
in sereno, 20% in strato, 19% in prefrontale, 19% in settore caldo, 6% in fronte freddo, 22% in postfrontale; i fronti
freddi sono 83 in 370 giorni, **un ciclo ogni 4,5 giorni circa** (CALCOLO; vedi E2.6).

**Il cielo fisso.** È il cielo delle missioni che fissano il regime (editor, volo libero, esercizi, «Porta aperta» col
regime `tavola5`). Dalla 0.73.1 `Meteo::fisso(nome, giorno, ora)` (`meteo.cpp:308`) dà il regime a metà vita, `f = 0,5`, con
i valori delle 12:00 (quindi senza nebbia notturna), ma **col tempo che passa**: `t` è l'ora dell'anno, `(giorno − 1) · 24 +
ora`, come nel tempo del teatro. Così le nubi e le chiazze di pioggia vanno col vento (E2.3.2, E2.3.3), e `aggiungi_celle`
dà le celle del regime a metà vita con la stagione della data (E2.3.8): un FRONTE FREDDO, TEMPORALI fissato il 17 ottobre ha
il 12% delle nascite di luglio, circa 1,8 l'ora in tutto il teatro. Per questo l'esercizio 14 «Fra i temporali» vola il
**1° luglio 1986** (`data/addestramento/es14_temporali.toml`; gli esercizi leggono la data del file dalla 0.73.1, E5): è il
primo giorno di luglio con almeno una cella viva entro 45 km dalla zona per tutti i sei minuti delle fasi, dalle 15:00 alle
15:06 (decisione dell'utente dell'8/11/2026). Fino alla 0.73.0 `fisso(nome)` (`meteo.cpp:320`, ancora usato per i nastri di
prima, regola `correzioni_0731`, ed E6) fermava il tempo a 0: nubi e chiazze ferme e nessuna cella.

### E2.3.2 Le nubi

**Strati.** Ogni regime ha fino a due strati (`[[regime.strato]]`) con base, cima e copertura in ottavi, e una scala del
rumore. Le quote del file sono **sopra il suolo medio del teatro** `suolo_m = 350 m`; lo stato le porta sul livello del mare
(`n.base = 350 + base`, `meteo.cpp:115`). Uno strato con copertura 0 non entra nello stato.

**Copertura del cielo**, per la luce, il termico e la previsione (`StatoMeteo::copertura`, `meteo.hpp:42`): gli strati si
combinano come indipendenti,

```
N = 1 − Π (1 − N_i)          N_i copertura dello strato i, da 0 a 1
```

**Dove c'è la nube** (`StratoNube::densita`, `engine/grafica/src/resa_terreno.cpp:95`). Un rumore a valori fisso,
`r(x, y) = 0,7 · rv(x, y) + 0,3 · rv(2,7x + 13, 2,7y − 7)`, campionato alla scala dello strato (3–15 km). La soglia è il
quantile del rumore pari alla copertura, preso da 10 000 campioni ordinati una volta (`soglia_nube`, riga 82):

```
densità(x, y) = clamp((soglia(N) − r((x − scarto_x)/scala, (y − scarto_y)/scala)) / 0,03, 0, 1)
copre(x, y)   = densità > 0           N ≥ 0,995: copre ovunque; N = 0: mai
```

Così la frazione di piano coperta è la copertura (lo controlla la prova di E2.7). Chi simula e chi disegna leggono lo stesso
campo; dalla 0.70 la resa ne fa cumuli, strati o cirri (`genere_di`: cirro se la base supera 5500 m; cumulo se spesso
800–6000 m e coperto al più 6/8), ma per la simulazione una nube copre o non copre.

**Il moto** (*correzione 0.73.1*, `Meteo::stato`, `meteo.cpp:118–125`). Ogni strato va col vento che c'è a metà della sua
altezza sul suolo, verso dove soffia:

```
(vₑ, vₙ) = vento_a((base + cima) / 2)          m/s, verso est e verso nord (E2.3.6)
scarto_x = vₑ · t · 3600        scarto_y = vₙ · t · 3600          metri
```

con `base` e `cima` sopra il suolo medio e `t` il tempo in ore dall'inizio dell'anno. Il campo si ricalcola a ogni
aggiornamento del cielo, cioè ogni 10 s di volo, e chi simula e chi disegna leggono lo stesso scarto. Con `vento_medio =
false` (la tavola 5) `vento_a` è zero e le nubi stanno ferme come l'aria; la nebbia delle valli resta ferma. *Fino alla
0.73.0*, e per i nastri di prima (regola `correzioni_0731` spenta): `scarto_x = −3 · v₀ · t · 3600`, `scarto_y = 0`, con `v₀`
il vento al suolo: tre volte quello (STIMA) e sempre verso ovest, qualunque fosse la direzione.

**Una nube sulla linea di vista** (`VoloProva::nube_fra`, `volo_prova.cpp:695`), usata da torretta, laser e occhi a terra:

1. per ogni strato che la linea da A a B tocca in quota, nei punti dove la linea **attraversa** il piano della base e quello
   della cima si guarda `copre(x, y)`;
2. se A o B stanno dentro lo strato, si guarda anche lì;
3. per le celle temporalesche, 25 punti lungo la linea: basta che uno stia in una cella (`cella_a`, E2.3.8).

Una sola risposta sì basta. La torretta lo controlla ogni 6 passi (0,1 s): il punto va in memoria per 8 s (`NUBE`, volume 1,
§11.2).

### E2.3.3 Pioggia, riflettività e attenuazione

**La pioggia di uno strato** (`StatoMeteo::pioggia_a`, `meteo.cpp:205`). Il regime dà l'intensità media `R₀` (mm/h).
Nel punto:

```
R_strato(x, y) = R₀ · clamp(2,2 · n − 0,1, 0, 2)
n = chiazza(x − vₑ·t, y − vₙ·t)       rumore bilineare con smussatura, maglia di 30 km
```

`(vₑ, vₙ)` è il vento a 3000 m (E2.3.6): le chiazze vanno col vento. Per `n` uniforme la media del fattore è 1 (CALCOLO):
la media resta quella del regime. Nel settore caldo la pioviggine è «a tratti»: con `pioggia_ore = 0,3`, ogni ora intera
piove solo se `u(seme, ora, 7) ≤ 0,3` (`meteo.cpp:106`). Nel prefrontale la coppia `[−1,5; 1,5]` mm/h fa cominciare la
pioggia a metà regime.

**Riflettività**, legge di Marshall e Palmer (`meteo.cpp:201–202`, dossier 22 §4 [M]):

```
Z = 200 · R^1,6          dBZ = 10 · log10(Z)          R = (10^(dBZ/10) / 200)^(1/1,6)
```

| dBZ | 20 | 30 | 40 | 45 | 50 | 53 | 55 | 60 |
|---|---|---|---|---|---|---|---|---|
| R (mm/h), CALCOLO | 0,65 | 2,7 | 11,5 | 23,7 | 48,6 | 75 | 100 | 205 |

La pioggia dello strato vale fino alla cima dello strato più alto; sopra, −30 dBZ (`dbz_a`, `meteo.cpp:222`). Le celle si
sommano col massimo (E2.3.8).

**Attenuazione**, ITU-R P.838-3 (Unione internazionale delle telecomunicazioni, raccomandazione per l'attenuazione da pioggia;
`gamma_pioggia_db_km`, `engine/nucleo/src/radar.cpp:65`):

```
γ = k · R^α          dB/km, una via
```

`k` e `α` vengono dalla tabella del dossier 06 §2.5 (polarizzazione orizzontale). Fra due righe il codice interpola `ln k`
e `α` sul logaritmo della frequenza; sotto 0,75 GHz e sopra 15 GHz tiene la riga estrema.

| f (GHz) | 0,75 | 1,3 | 3,0 | 5,5 | 10 | 15 |
|---|---|---|---|---|---|---|
| k | 2,5·10⁻⁵ | 3,5·10⁻⁵ | 1,39·10⁻⁴ | 3,9·10⁻⁴ | 0,0122 | 0,0448 |
| α | 0,959 | 0,998 | 1,232 | 1,650 | 1,257 | 1,123 |

CALCOLO con l'interpolazione del codice, dB/km a una via:

| Radar | f (GHz) | 6 mm/h | 12 mm/h | 50 mm/h |
|---|---|---|---|---|
| TPS-43E, P-37 | 3,0 | 0,0013 | 0,0030 | 0,017 |
| E-3 (APY-2) | 3,1 | 0,0014 | 0,0033 | 0,020 |
| Groza-P | 9,37 | 0,086 | 0,21 | 1,36 |
| CWAR, HPI | 10,0 | 0,12 | 0,28 | 1,67 |

**La pioggia vista dai radar nemici** (`CampoPioggia`, `radar.cpp:75`; riempita in `VoloProva::prepara_tempo`,
`volo_tempo.cpp:21`). È più semplice del campo sopra: un'intensità uniforme pari a `R₀` del regime su tutto il percorso, più
un disco per ogni cella viva, di raggio `r_c · (0,5 + 0,5·φ)` e intensità costante pari a quella del nucleo
(`dBZ_c − 20·(1 − φ)`, φ la vita della cella). L'attenuazione a due vie è `2 · γ(R₀) · L + Σ 2 · γ(R_c) · corda`. Come entra
nel rapporto segnale/rumore, e l'eco della pioggia (η = 7·10⁻¹² f⁴ R^1,6) che copre un bersaglio piccolo: C2.

### E2.3.4 La nebbia

**Nel cielo** (`meteo.cpp:129–137`). Solo nel regime con `nebbia_notte` (il sereno), fra le 01:00 e le 09:30 dell'ora
locale (dossier 07 §3.4 [M]: dopo mezzanotte nelle notti serene, fino a metà mattina). Lo stato riceve uno strato in più:

| Voce | Valore |
|---|---|
| base | `suolo_m − 600` = −250 m sul mare |
| cima | `suolo_m + nebbia_cima_m` = 470 m sul mare |
| copertura | 0,55 |
| scala del rumore | 4000 m |
| visibilità del regime | `min(visibilità, nebbia_m)` = al più 6 km |

Il piano della cima è orizzontale: il rilievo sopra i 470 m resta fuori, e la nebbia sta nelle valli. Dentro un banco la
linea di vista è coperta (E2.3.2), quindi «dentro, zero».

**Per gli aeroporti** (`nebbia_locale`, `meteo.cpp:344`), dalla 0.52, solo per i minimi del traffico e per l'ATIS
(Automatic Terminal Information Service): se il regime ha la nebbia, un aeroporto alla quota `z` ce l'ha se

```
f(x, y) + (200 − z) / 1000 > 0,5
f = rumore bilineare su una maglia di 60 km, nuovo ogni giorno dell'anno
```

Senza nebbia, un aeroporto è sotto i minimi se la visibilità del regime è sotto 550 m (RVR, portata visuale di pista, della
categoria I; dossier 23 §1.2). Nessun regime del file ha una visibilità così bassa: in pratica chiude solo la nebbia.

### E2.3.5 Visibilità e foschia

**La visibilità del tempo** è quella del regime, `visibilita_m`, interpolata con `f`. Chi la usa:

| Chi | Quale visibilità | Dove |
|---|---|---|
| Occhi a terra (batterie, colonne) | del regime, `exp(−2,996 r / V)` nel modello di Andrews | `difesa.cpp:832`, C4 |
| Caccia nemici a vista | del regime; le nubi fra loro e voi non contano (C4, §C4.6) | `caccia.cpp:722`, E4 |
| Laser (andata e ritorno) | del regime | `volo_prova.cpp:804` |
| Torretta TV e BL | `min(VISIBILITA_MAX_M, V)` | `volo_bersagli.cpp:316`, C6 |
| Foschia disegnata (`il_.visibilita`) | la minore fra quella della luce e quella del regime, ma quella del regime solo sotto la cima dello strato più alto; in una cella 600 m | `volo_prova.cpp:649–651` |

**La foschia della luce** (`aggiorna_cielo`, `volo_prova.cpp:572`): di giorno 45 km (tavola 5); nel crepuscolo
`16 000 + 29 000 · (el + 6)/12` m, con `el` l'altezza del Sole in gradi; di notte

```
V_notte = 6000 + 10 000 · clamp((log10 E − (−3,7)) / (−0,6 − (−3,7)), 0, 1)   m
```

con `E` i lux al suolo: 6 km sotto 0,0002 lux, 16 km da 0,25 lux in su (`[livelli]` di `luce.toml`, STIMA).

**Il laser a 1,06 µm**, legge di Kruse modificata da Kim (`estinzione_laser_km`, `meteo.cpp:287`; dossier 07 §7.1 [M]):

```
β(λ) = (3,912 / V) · (λ / 0,55 µm)^(−q)         1/km, V in km
q = 1,6 se V > 50;  1,3 se 6 < V ≤ 50;  0,16·V + 0,34 se 1 < V ≤ 6;  V − 0,5 se 0,5 < V ≤ 1;  0 sotto
```

Il percorso è andata e ritorno sulla distanza d fra aereo e punto: `FOSCHIA` se `exp(−2 · β · d) < 0,02`, cioè oltre
`d = ln 50 / (2β) = 3,912 / (2β)`. La soglia del 2% è STIMA [B] (dossier 07 §10.1, lacuna 14). CALCOLO per i regimi:

| V (km) | 2 | 3 | 4 | 6 | 10 | 15 | 30 | 45 |
|---|---|---|---|---|---|---|---|---|
| β (1/km) | 1,27 | 0,76 | 0,51 | 0,28 | 0,17 | 0,11 | 0,056 | 0,037 |
| portata del laser (km) | 1,5 | 2,6 | 3,8 | 7,0 | 11,7 | 17,6 | 35 | 53 |

Fronte freddo 2 km, settore caldo 4 km, strato 6 km, tavola 5 45 km. La nube sulla linea (E2.3.2) ferma il laser in ogni
caso.

### E2.3.6 Vento in quota

`StatoMeteo::vento_a(h)` (`meteo.cpp:181`), con `h` l'altezza sul suolo sotto l'aereo, `v₀` il vento a 6 m del regime e
`a = max(h, 6 m)`:

```
v_basso = v₀ · (min(a, 1000) / 6)^0,143                       legge di potenza di Hellmann, terreno aperto (STIMA [B])
v_getto = 25 · clamp(v₀ / 4, 0,6, 1,6)                        m/s
v(a)    = v_basso                                             a ≤ 1000 m
v(a)    = v_basso + (v_getto − v_basso) · min((a − 1000)/(10 500 − 1000), 1)    sopra
da(a)   = da₀ + 30° · min(a / 10 500, 1)                       la direzione gira salendo
(vₑ, vₙ) = (−v · sin da, −v · cos da)                          verso est, verso nord; «da» è da dove soffia
```

Il getto, 25 m/s a 10,5 km con 30° di rotazione, è la mediana di ottobre a Meiningen (IGRA2, archivio dei radiosondaggi
NOAA; dossier 07 §2.6 [A]); la scala con `v₀/4` e la potenza 0,143 sono STIMA. CALCOLO, m/s:

| v₀ | 6 m | 50 m | 300 m | 1000 m | 3000 m | 6000 m | 10 500 m |
|---|---|---|---|---|---|---|---|
| 1,8 (sereno) | 1,8 | 2,4 | 3,1 | 3,7 | 6,1 | 9,7 | 15,0 |
| 2,5 (strato) | 2,5 | 3,4 | 4,4 | 5,2 | 7,4 | 10,7 | 15,6 |
| 5,0 (settore caldo) | 5,0 | 6,8 | 8,7 | 10,4 | 14,8 | 21,4 | 31,2 |
| 8,0 (fronte freddo) | 8,0 | 10,8 | 14,0 | 16,6 | 21,5 | 28,9 | 40,0 |

Il vento sposta l'aereo (aggiornato una volta al secondo, `volo_tempo.cpp:77–82`); il fumo va col vento a 50 m; nubi e
chiazze di pioggia col vento a 3000 m. Il regime `tavola5` ha `vento_medio = false`: vento nullo a ogni quota, ma la
turbolenza resta. Dalla 0.76 «Porta aperta» lo accende (`vento_dal_076` della missione, regola `aggancio_076`): il consenso allo sgancio
conosce il vento come lo misurano Doppler e inerziale (D1.3.5). Gli esercizi 1, 2 e 5 restano fermi.

### E2.3.7 Turbolenza

Forma di Dryden della MIL-F-8785C (norma militare statunitense sulle qualità di volo; `Turbolenza`,
`engine/nucleo/src/volo.cpp:814–846`; dossier 07 §3.5 [A], dossier 09 §1.6). Ingresso: `W20`, il vento a 6 m (20 piedi).
Con `h` l'altezza sul suolo in piedi, almeno 30:

```
σ_w = 0,1 · W20
σ_u = σ_v = σ_w / (0,177 + 0,000823 · h)^0,4
L_w = h ;   L_u = L_v = h / (0,177 + 0,000823 · h)^1,2          piedi, poi in metri
```

Così fino a 1000 piedi (305 m). Fra 1000 e 2000 piedi le σ restano quelle di 1000 piedi e le scale vanno linearmente a
1750 piedi (533 m); sopra, `L = 533 m` e le σ dei 1000 piedi (STIMA al posto della tabella quota–probabilità che il dossier
non ha riletto). La componente u è un filtro del primo ordine a varianza esatta; v e w un filtro del secondo ordine nella
forma del dossier, con costante `τ = max(L/V, 8 dt)`, `V` la velocità vera (almeno 50 m/s). Il generatore ha un suo seme:
stesso seme, stessa sequenza.

**Da dove viene `W20`.** All'inizio della missione: il vento al suolo del regime del teatro, o il vento scritto nella missione
se il regime è fisso (`scena_missione.cpp:1322`). Il moltiplicatore TURBOLENZA delle opzioni (0–2) lo scala. Dentro una cella
`W20 = max(W20, 23 m/s)`, il livello «forte» della norma (45 nodi). Il Relyef alza la quota minima dell'inseguimento del
terreno di 100 m con `W20 ≥ 15` e di 200 m con `W20 ≥ 23` (`volo_rotta.cpp:632`).

### E2.3.8 Celle temporalesche e lampi

**Nascita** (`Meteo::aggiungi_celle`, `meteo.cpp:153`). Per ogni ora intera, l'ora corrente e quella prima:

```
stagione = 0,12 + 0,88 · max(c, 0)²        c = cos(2π (giorno − 196) / 365)
λ        = celle_ora(f) · stagione          celle nate in quell'ora in tutto il teatro
quante   = ⌊λ⌋ + (1 se u < λ − ⌊λ⌋)
```

Il 15 luglio (giorno 196) `stagione = 1`; da metà ottobre a metà aprile resta 0,12 (CALCOLO): il 17 ottobre un fronte
freddo fa nascere da 0,7 a 2,9 celle l'ora, un postfrontale da 0 a 0,5.

**Una cella**, tutto dal seme dell'ora (STIMA [B] salvo dove detto):

| Voce | Formula | Valori |
|---|---|---|
| nascita | ora + u | nell'ora |
| vita | 0,5 + 0,5·u ore | 30–60 min, dossier 07 §3.7 [M] |
| posto | x ∈ [−180, 180] km, y ∈ [−183, 183] km | il riquadro del teatro |
| raggio del nucleo `r_c` | 2,5 + 7,5·u km | diametro 5–20 km, §3.7 [M] |
| base | 500 + 1000·u m | 0,5–1,5 km, §3.7 [M] |
| cima | 8000 + 4000·u m | 8–12 km, §3.7 [M] |
| riflettività massima | 45 + 15·u dBZ | 45–60 dBZ |
| moto | il vento a 3000 m | — |

**Vita e forma.** `φ(t) = sin(π · (t − nascita) / vita)`, da 0 a 1 e di nuovo a 0. Con `d` la distanza dal centro divisa
per `r_c · (0,5 + 0,5·φ)`:

```
dBZ_cella(d, z) = dBZ_max − 20 · (1 − φ) − 12 · d² − (10 se z > 0,66 · cima)       per d < 2 e z ≤ cima
```

Giovane o morente rende 20 dB meno; sopra i due terzi della cima, ghiaccio, 10 dB meno (STIME [B]). La pioggia al suolo è
la stessa formula senza il termine di quota, tradotta in mm/h.

**Dentro la cella** (`cella_a`, `meteo.cpp:244`): `φ > 0,1`, quota fra metà della base e la cima, distanza dal centro sotto
`r_c · (0,5 + 0,5·φ)`. Effetti: turbolenza almeno forte, foschia disegnata a 600 m (STIMA [B]), nube per ogni linea di vista,
ghiaccio con 1 g/m³, grandine (E2.3.9), «DENTRO LA CELLA» nel registro. Il cumulonembo disegnato ha raggio e base della cella
e cima `cima · (0,75 + 0,25·φ)`, con l'incudine nel verso del vento alla cima (`volo_tempo.cpp:37–42`).

**Lampi** (`volo_tempo.cpp:105–117`). Ogni `3 + 17·u` secondi si sceglie una cella a caso fra quelle dello stato; se `φ > 0,3`
e il centro è entro 40 km, c'è un lampo a metà della cima (luce di raggio 15 km, livello 18, 0,2 s; solo col Sole sotto 6°)
e il tuono, che arriva col ritardo della distanza. Il lampo toglie adattamento all'occhio e lascia il segno sul BL (C6).

### E2.3.9 Ghiaccio, grandine, appannamento

Ogni 6 passi (0,1 s; `volo_tempo.cpp:119–147`), con `T_a` la temperatura dell'aria alla quota (E2.3.10) e `V` la velocità:

**Temperatura della superficie** (riscaldamento cinetico, dossier 07 §3.6 [A]):

```
T_s = T_a + 0,85 · V² / (2 · 1004)          °C; a 850 km/h +23,6 K, a 600 km/h +11,8 K, a 400 km/h +5,2 K
```

**Accumulo e fusione** (`dm/dt = E · LWC · V`, dossier 07 §3.6 [A]):

```
se in nube, T_s < 0 e T_a > −20 °C:   dg/dt = E · w · V / ρ_g          mm/s con w in g/m³
se no, e T_s > 0:                      dg/dt = −0,05 mm/s
g ≤ 12 mm
```

`E = 0,5` (efficienza di cattura, dossier [A] nel campo 0,1–0,9), `w` = 0,3 g/m³ in una nube e 1 g/m³ in una cella
(«leggera» e «moderata» del dossier [M]), `ρ_g = 917 kg/m³`. «In nube»: dentro uno strato dove `copre(x, y)`, o in una cella.
CALCOLO: in nube a 400 km/h 1,1 mm/min, in cella 3,6 mm/min.

**Effetti** (STIMA [B]): resistenza `ΔC_D = 0,0025 per mm` (al massimo 0,03 a 12 mm); spinta `× max(1 − 0,012 · g, 0,85)`;
da 1,5 mm il tubo di Pitot ritarda (`PITOT GHIACCIO`). La firma radar non cambia: l'effetto del ghiaccio sui materiali
assorbenti non si conosce (dossier 07 §10.1, lacuna 17).

**Dove succede in ottobre** (CALCOLO col profilo di E2.3.10): lo zero termico è verso i 2000 m sul mare e i −20 °C verso i
5400 m. A 400 km/h il ghiaccio vuole `T_a < −5,2 °C`, cioè sopra i 3000 m circa; a 600 km/h `T_a < −11,8 °C`, sopra i
4100 m; a 850 km/h servirebbe `T_a < −23,6 °C`, sotto il limite di −20: mai.

**Grandine** (`volo_tempo.cpp:150–158`). Una volta al secondo, dentro una cella con `dBZ_max ≥ 53` e sotto i due terzi della
cima: probabilità 1/30 di colpire il rivestimento («GRANDINE: RIVESTIMENTO DANNEGGIATO»; il danno e la firma sono in E1 e
C3). Ritmo STIMA [B]; 53 dBZ sono circa 75 mm/h.

**Appannamento** (dossier 07 §7.5 [M] per il fenomeno; numeri STIMA [B]). La pelle insegue la temperatura di recupero:

```
T_pelle ← T_pelle + (T_s − T_pelle) · (1 − exp(−Δt / 90 s))
umidità U = 0,95 se piove o c'è almeno uno strato; se no 0,6
rugiada  T_d = T_a − 15 · (1 − U)
```

Se `T_pelle < T_d` il vetro si bagna di `Δt/20 · k_b` al secondo, se no si asciuga di `Δt/15 · k_a`, fra 0 e 1; `k_b` e
`k_a` dipendono dalla manopola TEMPERATURA (posizioni 0–3: 1,3/1,0/0,6/0,2 e 0,7/1,0/1,5/2,5). Il vetro appannato toglie
alla TV e al BL una frazione `0,8 · appannato` della luce (al minimo ne resta il 5%; `fattore_canale_a`,
`volo_prova.cpp:723`).

### E2.3.10 Temperatura in quota e scie

**Il profilo** (`temperatura_aria`, `meteo.cpp:253`): la tabella di Meiningen del dossier 07 §2.6 [A] per gennaio e luglio,
lineare fra i livelli, e fra i due mesi col peso `e = 0,5 + 0,5 · cos(2π (giorno − 196)/365)`. Al suolo −1 e 17 °C (STIMA).
Non dipende dal regime né dall'ora.

| Quota (km) | 0 | 1,5 | 3,0 | 5,5 | 9,0 | 10,4 | 11,8 |
|---|---|---|---|---|---|---|---|
| gennaio (°C) | −1,0 | −3,7 | −10,9 | −26,5 | −51,2 | −57,2 | −59,6 |
| luglio (°C) | 17,0 | 9,5 | 1,0 | −14,3 | −41,2 | −49,3 | −52,8 |
| 17 ottobre (°C), CALCOLO | 7,6 | 2,6 | −5,2 | −20,7 | −46,4 | −53,4 | −56,4 |

**Criterio di Schmidt e Appleman** (`scia_si_forma`, `meteo.cpp:267`; dossier 07 §4.1 [A]), una volta al secondo:

```
p    = 101 325 · (1 − 2,25577·10⁻⁵ · z)^5,25588        Pa, atmosfera standard (sopra 11 km: 22 632 · exp(−(z − 11 000)/6341,6))
G    = EI · c_p · p / (ε · Q · (1 − η))                 Pa/K; EI = 1,25, c_p = 1004, ε = 0,622, Q = 43,2 MJ/kg
T_LM = −46,46 + 9,43 · ln(G − 0,053) + 0,72 · [ln(G − 0,053)]²      °C, soglia in aria satura (Schumann)
T_LC: e_L(T_LM) − G · (T_LM − T_LC) = U · e_L(T_LC)    30 passi di bisezione fra T_LM − 40 e T_LM
scia se T_a ≤ T_LC
```

`e_L` è la pressione di vapore saturo sull'acqua di Sonntag (dossier 07 §4.1 [A]); `U` l'umidità relativa sull'acqua in
quota del regime (`umidita_quota`, 0,2–0,8, STIMA [B]); `η` il rendimento propulsivo, 0,25 a secco e 0,10 col
postbruciatore (dossier 07 §4.2 [B]). Se `G ≤ 0,053` o `T_a ≥ T_LM`, niente scia.

CALCOLO, soglie `T_LC` in °C con U = 0 / 0,4 / 1:

| Quota | p (hPa) | η = 0,25 | η = 0,10 |
|---|---|---|---|
| 7200 m | 399 | −47,4 / −45,7 / −37,5 | −49,2 / −47,5 / −39,5 |
| 9160 m | 300 | −50,2 / −48,5 / −40,6 | −51,9 / −50,3 / −42,5 |
| 10 400 m | 249 | −52,0 / −50,4 / −42,6 | −53,7 / −52,1 / −44,4 |

Quota più bassa con la scia il 17 ottobre (CALCOLO, η = 0,25 e 0,10): sereno (U = 0,2) 9800 e 10 300 m; strato e
postfrontale (0,4) 9550 e 10 050; settore caldo (0,6) 9250 e 9750; prefrontale (0,7) 9000 e 9550; fronte freddo (0,8) 8850 e
9300 m.

**Chi la vede.** Se la scia c'è e i lux al suolo sono almeno 0,01 (dossier 07 §4.5 [B]: senza Luna non si vede), gli occhi a
terra contano un'area in più di 300 000 m², 5 km × 60 m (dossier 07 §4.5), col modello di Andrews (C4). Il debriefing
somma i secondi in scia. Persistenza, larghezza che cresce e scia vista dal crepuscolo in quota non ci sono (E2.6).

### E2.3.11 Il radar meteo «Groza-P»

Solo il modello di gioco; i tasti e la pagina MET sono al volume 1, capitolo 2. Dossier 22: banda, potenza e impulso della
Groza-40 [A/M]; sul Prizrak è una scelta di progetto.

**Scansione** (`volo_radar_meteo.cpp:37`). Il fascio spazza ±45° (stretto ±20°) attorno alla prua a 80°/s; per ogni grado
c'è un raggio di 64 tacche sulla scala scelta (30, 50, 125, 250 km), riscritto a ogni passata. Il tilt va da −15° a +15° a
passi di 0,5° ed è rispetto all'orizzonte.

**Il valore mostrato** in METEO, RID e KONTUR (dossier 22 §6, STIMA tarata sulla regola «oltre 100 km più di 40 dBZ»):

```
z_g   = z_aereo + r · sin(tilt)                              quota del centro del fascio alla tacca g
dBZ_g = max(dBZ(x, y, z_g), dBZ(x, y, z_g ± r · tan 2,5°))     il fascio di 5° ha uno spessore
E_g   = dBZ_g − 20 · log10(max(r, r₀) / r₀) − A_g − RID
A_g   = Σ (tacche precedenti) 2 · γ(9,37 GHz, R(dBZ)) · Δr      attenuazione a due vie già attraversata
```

`r₀` = 10 km (40 km in KONTUR), `RID` = 4,8 dB (da 9 a 3 kW, `10·log10 3`). Tacche: sotto 20 nero, 20–30 tenue, 30–40
medio, da 40 vivo; in KONTUR da 40 in su è un buco con solo il bordo acceso. Dietro una cresta più alta (angolo d'elevazione
del suolo già superato di 0,0005 rad) la tacca è nera: ombra del rilievo. Se il fascio tocca il suolo la tacca vuota prende
il primo grigio. L'attenuazione si paga anche dove la tacca è in ombra.

CALCOLO, senza pioggia in mezzo: una cella da 40 dBZ resta sopra soglia (E ≥ 20) fino a 100 km, 58 km in RID; in KONTUR una
da 50 dBZ fa buco fino a 126 km, una da 45 fino a 71 km (dossier 22 §6).

**ZEMLIA e SNOS**: ventaglio di ±15° attorno al tilt; acqua nera, campi e prati 1, boschi e roccia 2, abitati e industrie 3.
SNOS scrive l'angolo di deriva fra prua e rotta sul suolo.

**Chi lo sente** (`difesa.cpp:729–739`; C5): potenza 9 kW (3 kW in RID o con la leva POT.RID), guadagno 30 dBi nel lobo di
2,5° di semiampiezza attorno all'asse orizzontale che spazza, 9 dBi sui lobi laterali (−21 dB) davanti, −10 dBi dietro,
3 dB di perdite, propagazione nello spazio libero e linea di vista. In GOTOV non emette.

### E2.3.12 Sole, Luna, eclissi

**Sole** (`posizione_sole`, `engine/app/sole.hpp:15`): formule di Spencer (1971), quelle del calcolatore solare della NOAA
(agenzia statunitense per gli oceani e l'atmosfera); dossier 07 §8.1 [A]. Con `ora` nell'ora dell'Europa centrale (MEZ,
UTC + 1, tutto l'anno):

```
g    = 2π/365 · (giorno − 1 + (ora − 1 − 12)/24)                                angolo dell'anno
EoT  = 229,18 · (0,000075 + 0,001868 cos g − 0,032077 sin g − 0,014615 cos 2g − 0,040849 sin 2g)   minuti
δ    = 0,006918 − 0,399912 cos g + 0,070257 sin g − 0,006758 cos 2g + 0,000907 sin 2g − 0,002697 cos 3g + 0,00148 sin 3g
H    = (ora · 60 + EoT + 4 · lon − 60) / 4 − 180                                angolo orario, gradi
sin el = sin φ sin δ + cos φ cos δ cos H
```

**Luna** (`posizione_luna`, `sole.hpp:36`): i termini maggiori dell'Astronomical Almanac (sei per la longitudine, quattro per
la latitudine eclittica), passaggio all'equatore con l'obliquità `23,439 − 0,013 T`, tempo siderale medio di Greenwich,
nessuna parallasse. Fase `i = 180° − elongazione`, con l'elongazione dalla longitudine apparente del Sole (0 piena, 180
nuova).

**Luce del Sole** (`lux_sole`, `sole.hpp:57`): interpolazione in logaritmo sulla tabella del dossier 07 §8.2 [A]; sotto −18°
zero.

| Sole | −18° | −15° | −12° | −9° | −6° | −3° | 0° | 10° | 30° | 90° |
|---|---|---|---|---|---|---|---|---|---|---|
| lux | 0,000645 | 0,00202 | 0,00806 | 0,116 | 3,41 | 79 | 759 | 11 100 | 46 300 | 129 000 |

**Luce della Luna**, legge di Allen (dossier 07 §8.3 [A]; `lux_luna`, `sole.hpp:68`):

```
E = 0,267 · 10^(−0,4 (0,026 |i| + 4·10⁻⁹ i⁴)) · sin h · 10^(−0,4 k (X − 1))       lux, k = 0,25
X = 1 / (sin h + 0,50572 · (h + 6,07995)^(−1,6364))                                  massa d'aria di Kasten e Young
```

CALCOLO: piena a 60° 0,22 lux, a 30° 0,11, a 10° 0,016; quarto (90°) a 30° 0,0097; gibbosa (45°) a 40° 0,051.

**Eclissi del 17 ottobre 1986** (`volo_prova.cpp:597–603`; `[eclissi]` di `luce.toml`, Espenak [A]). Solo il giorno 290, con
`Δt = |ora − 1 − 19,3|` in ore:

```
Δt < 1,23/2:   fattore = 0,002 (STIMA)                               totalità, 19:41–20:55 MEZ
Δt < 3,6/2:    fattore = 0,002 + 0,998 · (Δt − 0,615) / 1,185        parziale, rampa lineare (STIMA)
```

Il fattore moltiplica la luce della Luna; «LUNA IN ECLISSE» in totalità e finché il fattore è sotto 0,5. Una Luna in eclissi
non fa ombre.

### E2.3.13 La luce al suolo e la legge di Ward

**Quanta luce** (`aggiorna_cielo`, `volo_prova.cpp:572`), ricalcolata ogni 10 s di volo:

```
P   = 1 − 0,75 · N^3,4                                          quanto passa sotto il coperto N (Kasten e Czeplak, dossier 07 §6.2 [A])
E   = E_sole(el) · P + E_luna · eclissi · P + 0,0002 · (1 − 0,5 · N)       lux
```

Il termine delle stelle vale 0,0002 lux a cielo sereno e 0,0001 col coperto pieno (dossier 07 §8.2 [A]). CALCOLO di P: 2/8
0,99; 4/8 0,93; 6/8 0,72; 7/8 0,52; 8/8 0,25. Il giorno ha il Sole sopra 6°, il crepuscolo fra +6° e −6°, la notte sotto −6°.

**Dal lux al livello dello schermo**, Ward (1994) (`livello_per_lux`, `volo_prova.cpp:545`; dossier 07 §5.3 [B], la formula
viene da un'implementazione che cita il capitolo):

```
L_w = E · ρ / π                                                  cd/m², ρ = albedo 0,2 (erba)
m   = [(1,219 + (L_dmax/2)^0,4) / (1,219 + L_w^0,4)]^2,5 / L_dmax    L_dmax = 100 cd/m²
Y   = Y₀ + m · L_w                                               luminanza relativa dello schermo
```

Il livello di luce (0–31) è quello in cui la luminanza misurata del terreno sulla palette notturna (media di sette colori del
terreno, sRGB linearizzato) vale `Y`, con `Y₀` il nero dello schermo; fra due livelli si interpola. CALCOLO di `m · L_w`:
0,25 lux → 0,0059; 3,41 lux → 0,046; 759 lux → 0,50; 10 000 lux → 0,71. La tabella lux–livello è al volume 1, §12.1.3.

**Sorgenti locali.** Un bengala (M485, 1 000 000 cd) aggiunge nel punto `I · cos θ / d²` (`lux_a`, `volo_prova.cpp:741`):
2,8 lux sotto, a 600 m; 1,3 lux a 500 m di lato. Sull'aereo, per gli occhi a terra, `I / d²` senza coseno. Quando e quanti
ne tirano: volume 1, §11.11 (PROPOSTA DI GIOCO). Il tettuccio (trasmissione 0,75, STIMA) e la lampada rossa riguardano solo
la vista dalla cabina (volume 1, §11.8).

### E2.3.14 Il bilancio termico

`ModelloTermico::calcola` (`engine/app/termico.hpp:21`), dal dossier 07 §6.2 [B] (modello del dossier, 1D, non validato).
Per sette materiali si integra per quattro giorni a passi di 60 s, finendo al giorno della missione, e si tiene l'ultimo
giorno ogni 10 minuti. Si rifà a ogni cambio di regime.

```
C · dT/dt = α · G + ε · L↓ − ε σ T⁴ − h_c (T − T_a) − LE − G_cond
G   = 1098 · sin h · exp(−0,057 / sin h) · (1 − 0,75 N^3,4)          W/m², Haurwitz e Kasten–Czeplak [A]
L↓  = min(1,24 · (e/T_a)^(1/7) · (1 + 0,22 N²), 1) · σ T_a⁴          Brutsaert [A], fattore di Bolz [M]
e   = UR · 6,11 · exp(17,27 t / (t + 237,3))                          hPa
h_c = 5,7 + 3,8 · u                                                  W/(m²·K), u vento [M]
T_a(ora) = (T_min + T_max)/2 + (T_max − T_min)/2 · (1 − 0,62 N) · cos(2π (ora − 14,5)/24)
```

- **Suolo secco, asfalto, cemento**: equazione del calore in 12 strati da 3 cm, con le proprietà del dossier 07 §6.3 [M]
  (α, ε, k, ρ, c: 0,75/0,92/0,3/1600/800; 0,90/0,95/0,75/2300/920; 0,65/0,92/1,4/2300/880).
- **Erba**: un nodo da 2·10⁴ J/(m²·K), α 0,78, ε 0,975; evapora il 75% della radiazione netta positiva; scambia 5 W/(m²·K)
  con il suolo sotto, che la segue in 6 h (STIME [B] del dossier).
- **Acqua**: strato rimescolato di 2 m, α 0,94, ε 0,98, evaporazione di massa `LE = 1,2 · 2,5·10⁶ · 1,3·10⁻³ · u · (q_s − q_a)`.
- **Corazza** (acciaio 25 mm) e **lamiera** (2 mm): un nodo, α 0,85, ε 0,90; la lamiera scambia per convezione su due facce.

`T_min`, `T_max`, `UR` vengono dalla tabella `clima` di `luce.toml` per il mese (ERA5 a Fulda, 1981–1990, dossier 07 §2.2
[M]); il vento è quello al suolo del regime del teatro, o quello del mese col regime fisso; `N` la copertura del regime. Il
**crossover non è scritto**: viene dalle curve.

**In volo** (`volo_prova.cpp:666–678`): le classi del suolo prendono campi `(erba + secco)/2`, prati erba, boschi
`(erba + aria)/2`, acqua, abitati cemento + 2 K, industria asfalto, roccia suolo secco; il cielo vale `T_a · ε_a^(1/4)`. Con
la pioggia ogni superficie va verso l'aria di `min(R/2, 0,9)` e l'attenuazione del percorso cresce di
`min(0,3 + 0,1 R, 1)` per km. Mezzi, parti calde e contrasto sull'immagine: C4 e C6.

CALCOLO col codice, 17 ottobre, 50,5°N 10°E, MEZ:

| Ora | Aria | Erba | Asfalto | Corazza |
|---|---|---|---|---|
| sereno, vento 1,8 m/s — 02:00 | 6,4 | 2,6 | 4,5 | 2,5 |
| 08:00 | 9,1 | 7,4 | 8,0 | 5,5 |
| 12:00 | 11,9 | 14,8 | 24,0 | 26,7 |
| 18:00 | 11,3 | 8,0 | 11,3 | 13,0 |
| coperto 8/8, vento 5 m/s — 02:00 | 8,3 | 7,7 | 8,0 | 7,6 |
| 12:00 | 10,4 | 10,8 | 12,4 | 12,9 |

A cielo sereno corazza ed erba si incrociano fra le 00:50 e le 01:00 e fra le 08:40 e le 08:50; per 11 ore del giorno stanno
entro 1 K. Col coperto l'escursione della corazza scende da 28 a 6 K.

### E2.3.15 La previsione del briefing

`Meteo::previsione` (`meteo.cpp:320`), dossier 07 §3.8 [B] a 6 ore. Dallo stato vero, con estrazioni dal giorno e dall'ora:

- **copertura** `N · 8` degli strati di nubi, arrotondata; **base** quella dello strato più basso (НГО, il limite inferiore
  delle nubi, dossier 07 §3.8; dalla 0.73.1), meno 350 m: con probabilità 0,2 moltiplicata per 0,6 o 1,5, poi arrotondata
  a 50 m. La nebbia delle valli non è una nube: non entra né nella base né negli ottavi, e con la sola nebbia la previsione
  dice «sereno, … nebbia nelle valli». Fino alla 0.73.0 la base era quella del primo strato del file, nel prefrontale
  quello alto. È solo testo del briefing, fuori dalla regola `correzioni_0731`;
- **visibilità** in km: con probabilità 0,25 moltiplicata per 0,6 o 1,6, almeno 1 km;
- «pioggia» se piove ora, «nebbia nelle valli» se c'è, e il vento al suolo.

L'**ATIS** dà il QNH come `1013 + 14 · (0,5 − N) − 0,4 · (v₀ − 4)` hPa (`radio.cpp:211`, STIMA: il modello non ha la
pressione), e la visibilità del regime.

## E2.4 Parametri

*Tabella scritta a mano da `data/scenari/meteo.toml` (0.73.1, uguale alla 0.72.6).* Basi e cime sopra il suolo medio (350 m); `[a, b]` va
dall'inizio alla fine del regime. Strati e direzioni: dossier 07 §3.3 [M]; visibilità, vento, umidità in quota, celle: STIMA
[B]; durate tarate su ERA5 (E2.7).

| Regime | Durata (h) | Seguiti (pesi) | Strati (base–cima m, ottavi, scala km) | Vis. (km) | Pioggia (mm/h) | Vento (m/s, da °) | U quota | Celle/h a luglio |
|---|---|---|---|---|---|---|---|---|
| tavola5 (fisso) | — | tavola5 | — | 45 | — | 4, 270, **aria ferma** | 0,3 | — |
| sereno | 22 | strato 1, prefrontale 1 | nebbia di notte | 30→15 | — | 1,8, 60 | 0,2 | — |
| strato | 28 | prefrontale 3, sereno 1 | 350–900, 7, 9 | 6 | — | 2,5, 90 | 0,4 | — |
| prefrontale | 20 | settore caldo | 8000→3000 – 9500→5000, 3→8, 15; 1500→500 – 3000→2500, 0→7, 9 | 30→6 | −1,5→1,5 | 3,5→6, 150→190 | 0,7 | — |
| settore caldo | 20 | fronte freddo | 250–1500, 8, 9 | 4 | 0,3 per il 30% delle ore | 5, 220 | 0,6 | — |
| fronte freddo | 6 | postfrontale | 600–9000, 7, 6 | 2 | 6 | 8, 240→290 | 0,8 | 6→24 |
| postfrontale | 24 | sereno 1, strato 1 | 1200–3000, 4→2, 3 | 40 | — | 6→3,5, 300 | 0,4 | 0→4 |

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| seme | 1986 | — | `meteo.toml:4` | STIMA |
| suolo medio del teatro | 350 | m | `meteo.toml:5` | STIMA |
| visibilità sopra i banchi di nebbia | 6000 | m | `meteo.toml:6` | STIMA |
| cima dei banchi sul suolo medio | 120 | m | `meteo.toml:7` | STIMA |
| copertura, base e scala dei banchi | 0,55; −600 m; 4000 m | — | `meteo.cpp:131–133` | STIMA |
| ore della nebbia | 01:00–09:30 | h | `meteo.cpp:129`; 07 §3.4 | [M] fenomeno, STIMA ore |
| vento del getto | 25 | m/s | `meteo.toml:11`; 07 §2.6 | [A] |
| quota del getto | 10 500 | m | `meteo.toml:12`; 07 §2.6 | [A] |
| rotazione del vento fino al getto | 30 | ° | `meteo.toml:13` | STIMA [B] |
| esponente di Hellmann | 0,143 | — | `meteo.cpp:183` | STIMA [B] |
| moto delle nubi | 3 × vento al suolo | — | `meteo.cpp:124` | STIMA |
| maglia delle chiazze di pioggia | 30 | km | `meteo.cpp:210` | STIMA |
| stagione delle celle, inverno | 0,12 | — | `meteo.cpp:155`; 07 §2.2 | STIMA [B] |
| attenuazione di cella giovane o morente | 20 | dB | `meteo.cpp:217` | STIMA [B] |
| calo di riflettività sopra 2/3 della cima | 10 | dB | `meteo.cpp:244` | STIMA [B] |
| `W20` in cella | 23 | m/s | `volo_tempo.cpp:12`; 07 §3.5 | [A] livello, STIMA uso |
| visibilità nel nucleo | 600 | m | `volo_prova.cpp:651` | STIMA [B] |
| intervallo dei lampi | 3–20 | s | `volo_tempo.cpp:132` | STIMA |
| raggio dei lampi visti | 40 | km | `volo_tempo.cpp:114` | STIMA |
| efficienza di cattura | 0,5 | — | `volo_tempo.cpp:14`; 07 §3.6 | [A] campo, STIMA valore |
| acqua in nube / in cella | 0,3 / 1,0 | g/m³ | `volo_tempo.cpp:124,127`; 07 §3.6 | [M] classi |
| recupero cinetico r | 0,85 | — | `volo_tempo.cpp:122`; 07 §3.6 | [A] |
| fusione | 0,05 | mm/s | `volo_tempo.cpp:15` | STIMA [B] |
| resistenza del ghiaccio | 0,0025 per mm, max 0,03 | — | `volo_tempo.cpp:16` | STIMA [B] |
| perdita di spinta | 1,2% per mm, max 15% | — | `volo_tempo.cpp:134` | STIMA [B] |
| Pitot ghiacciato | 1,5 | mm | `volo_tempo.cpp:135` | STIMA [B] |
| grandine | dBZ ≥ 53, 1/30 al s | — | `volo_tempo.cpp:151–154` | STIMA [B] |
| costante della pelle | 90 | s | `volo_tempo.cpp:139` | STIMA [B] |
| η a secco / col postbruciatore | 0,25 / 0,10 | — | `volo_tempo.cpp:91`; 07 §4.2 | [B] |
| area della scia vista | 300 000 | m² | `volo_tempo.cpp:17`; 07 §4.5 | [B] |
| luce minima per vedere la scia | 0,01 | lux | `volo_tempo.cpp:18`; 07 §4.5 | [B] |
| coefficienti ITU-R P.838 | tabella di E2.3.3 | — | `radar.cpp:67`; 06 §2.5 | [A] |
| soglia del laser | 2% | — | `volo_prova.cpp:804` | STIMA [B] |
| estinzione della massa d'aria lunare k | 0,25 | mag | `sole.hpp:70`; 07 §8.3 | [M] |

*Tabella scritta a mano da `data/scenari/luce.toml` (0.73.1, uguale alla 0.72.6)*, solo le voci di questo capitolo; i canali della torretta e
del termico sono in C6.

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| `ld_max`, schermo di riferimento di Ward | 100 | cd/m² | `luce.toml:6`; 07 §5.3 | [B] |
| albedo del terreno | 0,2 | — | `luce.toml:7`; 07 §5.3 | [M] |
| log10 lux del buio / del chiaro | −3,7 / −0,6 | — | `luce.toml:11–12` | [A] lux, STIMA uso |
| foschia di notte, buio / chiaro | 6000 / 16 000 | m | `luce.toml:13–14` | STIMA |
| massimo dell'eclissi | 19,3 (20:18 MEZ) | h UT | `luce.toml:18`; Espenak | [A] |
| totalità / parziale | 1,23 / 3,6 | h | `luce.toml:19–20`; Espenak | [A] |
| luce lunare in totalità | 0,002 | — | `luce.toml:21` | STIMA [B] |
| trasmissione del tettuccio | 0,75 | — | `luce.toml:39` | STIMA [B] |
| bengala: candele, durata, discesa, scoppio | 1 000 000; 120 s; 5 m/s; 600 m | — | `luce.toml:65–68`; 07 §5.3 | [M] |
| bengala: ritardo, ritmo, raggio, quanti | 45 s; 60 s; 5000 m; 6 | — | `luce.toml:69–72` | PROPOSTA DI GIOCO |
| beta del percorso termico | 0,2 | 1/km | `luce.toml:56`; 06 §5.2 | [M] |

*Tabella scritta a mano da `data/scenari/luce.toml` (0.73.1, uguale alla 0.72.6)*, `[termico] clima`: T_min, T_max (°C), umidità, vento (m/s)
per mese, Fulda, ERA5 1981–1990 (dossier 07 §2.2 [M]).

| Mese | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| T_min | −2,9 | −3,6 | 1,0 | 3,6 | 8,1 | 10,8 | 12,8 | 12,6 | 9,7 | 6,4 | 1,5 | −0,4 |
| T_max | 1,3 | 2,1 | 7,1 | 11,5 | 16,8 | 18,8 | 21,6 | 21,4 | 17,4 | 12,5 | 5,9 | 3,1 |
| UR | 0,90 | 0,84 | 0,80 | 0,74 | 0,73 | 0,76 | 0,73 | 0,75 | 0,81 | 0,86 | 0,88 | 0,90 |
| vento | 3,8 | 3,5 | 3,6 | 3,1 | 2,8 | 2,9 | 2,8 | 2,7 | 3,0 | 3,4 | 3,4 | 3,5 |

*Tabella scritta a mano da `data/sensori/radar_meteo.toml` (0.73.1, uguale alla 0.72.6)*, più le costanti di `volo_radar_meteo.cpp:17–22`.

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| frequenza | 9,37 | GHz | `radar_meteo.toml:4`; 22 §2 | [A] |
| potenza di picco (RID) | 9000 (3000) | W | `radar_meteo.toml:5`; 22 §2 e §6 | [A]; RID FINZIONE |
| guadagno | 30 | dBi | `radar_meteo.toml:6`; 22 §6 | STIMA [B] |
| semiampiezza del lobo | 2,5 | ° | `radar_meteo.toml:7`; 22 §6 | STIMA [B] |
| lobi laterali / dietro | −21 / −40 | dB | `radar_meteo.toml:9–10`; 22 §5 | [B] (ARINC-708) |
| perdite | 3 | dB | `radar_meteo.toml:11` | STIMA |
| scale / anelli | 30, 50, 125, 250 / 10, 10, 25, 50 | km | `volo_radar_meteo.cpp:17–18`; 22 §2 | [A] |
| velocità di scansione | 80 | °/s | `volo_radar_meteo.cpp:19`; 22 §6 | CALCOLO |
| settore / stretto | ±45 / ±20 | ° | `volo_radar_meteo.cpp:41`; 22 §6 | [M] / STIMA |
| ventaglio ZEMLIA | 30 | ° | `volo_radar_meteo.cpp:21`; 22 §2 | [B] |
| r₀ METEO / KONTUR | 10 / 40 | km | `volo_radar_meteo.cpp:59`; 22 §6 | STIMA |
| soglie delle tacche | 20, 30, 40 | dB | `volo_radar_meteo.cpp:85–87`; 22 §6 | STIMA |

## E2.5 Cosa si sente in gioco

- **Lo stesso cielo per tutti.** Le nubi che vedete, la pioggia sul radar meteo e quella sui radar NATO vengono dallo stesso
  stato; se rifate la sortita alla stessa ora, il tempo è lo stesso. La previsione invece sbaglia (E2.3.15): la base e la
  visibilità lette al briefing sono indicative.
- **Volare sotto lo strato.** Uno strato a 7/8 è quasi un tetto: la torretta vede solo nei buchi (copertura come frazione
  di piano), la luce della Luna scende alla metà o meno, il termico si appiattisce. Sopra la cima dello strato più alto la
  foschia disegnata sparisce, ma per il laser e per chi vi guarda resta quella del regime.
- **Il vento conta in quota.** Al getto, in un fronte freddo, il vento arriva a 40 m/s: il SAU corregge, il carburante no.
  Basso, il vento è debole e la turbolenza viene dal vento al suolo, decisa al decollo.
- **Celle.** In ottobre sono rare (da una a tre l'ora in un fronte freddo, in tutto il teatro); d'estate otto volte di più.
  Il radar meteo le trova, ma la cella più vicina può nascondere quella dietro: un'ombra nera dietro un'eco forte non è
  aria buona. Dentro: turbolenza forte, ghiaccio, grandine sopra i 53 dBZ.
- **Ghiaccio.** Chi vola a 850 km/h non lo prende mai; sotto i 600 km/h, in nube fra 3 e 5 km d'ottobre, sì.
- **Scie.** Il 17 ottobre in sereno la scia comincia verso i 9800 m (10 300 col postbruciatore): sotto quella quota non c'è.
  Con la Luna sotto 0,01 lux non vi tradisce.
- **Termico.** A cielo sereno, d'ottobre, corazza ed erba stanno entro 1 K per metà della giornata, quasi tutta la notte:
  il termico trova chi ha il motore caldo, non il mezzo fermo. Col coperto o con la pioggia il contrasto sparisce.
- **Notte.** La legge di Ward rende la notte scura come il vero: sotto la Luna piena il terreno è appena sopra il nero.
  L'eclissi del 17 ottobre spegne la Luna fra le 19:41 e le 20:55.

## E2.6 Limiti noti

**Differenze fra codice e dossier** (vale il codice):

- **Ciclo dei regimi.** Dossier 07 §3.1: durate gamma, ciclo di 5–6 giorni, passo di 1 h con anomalie AR(1). Codice: durate
  uniformi fra 0,5 e 1,5 volte la media, nessuna anomalia, valori lineari dentro il regime e salto al cambio
  (`meteo.cpp:87`, `meteo.cpp:146`); il ciclo medio è di 4,6 giorni (CALCOLO; 83 fronti freddi in 370 giorni), anche se il
  commento di `meteo.toml:3` dice 5–6.
- **Profilo di temperatura.** Dossier 07 §3.2: profilo del mese e dell'ora più l'anomalia del regime. Codice: solo la media
  climatologica fra gennaio e luglio, uguale per tutti i regimi e tutte le ore (`meteo.cpp:253`).
- **Struttura dei fronti.** Dossier 07 §3.2: un fronte è una linea che si muove a 8–15 m/s. Codice: lo stato vale per tutto
  il teatro.
- **Ghiaccio, intervallo.** Dossier 07 §3.2 e §3.6: ghiaccio significativo fra 0 e −12/−15 °C, raro sotto −15. Codice: fra 0
  e −20 °C (`volo_tempo.cpp:151`).
- **Ghiaccio, effetti.** Dossier 07 §7.5: anche perdita di portanza. Codice: solo resistenza, spinta e Pitot
  (`volo_tempo.cpp:132–135`).
- **Turbolenza sopra 600 m.** Dossier 07 §3.5: tabella quota–probabilità di superamento. Codice: le σ di 300 m
  (`volo.cpp:822–827`). Turbolenza convettiva, in aria chiara e orografica (§3.5) non ci sono.
- **Visibilità in quota.** Dossier 07 §5.1: β cala con la quota (scala 1–1,5 km). Codice: il laser e gli occhi a terra usano
  la visibilità del regime a ogni quota (`volo_prova.cpp:804`, `:814`); solo la foschia disegnata si toglie sopra le nubi.
- **Nebbia.** Dossier 07 §3.4: si scioglie 1–3 h dopo l'alba. Codice: alle 09:30 in ogni stagione (`meteo.cpp:129`).
- **Luna.** Dossier 07 §8.3: Meeus cap. 47 ridotto. Codice: termini maggiori dell'Astronomical Almanac, senza parallasse
  (fino a circa 1° di altezza; `sole.hpp:36`); stesso ordine di errore.
- **Coperto di notte.** Dossier 07 §8.2: il progetto gemello toglie fino all'85% di Luna e stelle. Codice: Luna × 0,25 a 8/8
  (Kasten e Czeplak), stelle × 0,5 (`volo_prova.cpp:604–607`).
- **Termico sotto il coperto basso.** Dossier 07 §6.2 e §6.5: `L↓ ≈ σ T_base⁴`, e la nebbia porta le superfici all'aria.
  Codice: fattore di Bolz limitato a 1; la nebbia non entra nel bilancio (`termico.hpp:40`). La pioggia porta le superfici
  verso l'aria, non verso il bulbo umido (`volo_prova.cpp:676`).
- **Aria nel giorno.** Dossier 07 §3.4: minimo all'alba. Codice: minimo alle 02:30 e massimo alle 14:30 in ogni stagione
  (`termico.hpp:85`, STIMA).
- **Crossover di luglio.** Dossier 07 §6.6: 06:20. Codice: fra le 06:30 e le 06:40 (prova di E2.7, tolleranza 5,8–7,2 h).
- **Scie.** Dossier 07 §4.4–§4.5: persistenza con la sovrassaturazione sul ghiaccio, scia illuminata in quota al crepuscolo.
  Codice: solo la formazione, area fissa, luce al suolo (`volo_tempo.cpp:91–92`).
- **Previsione.** Dossier 07 §3.8: «±1 classe», errori che crescono con l'orizzonte. Codice: fattori 0,6/1,5 e 0,6/1,6,
  sempre a 6 ore (`meteo.cpp:333`, `:337`).
- **Radar meteo.** Dossier 22 §6: avvio di 3 min, persistenza di due cicli, avviso ОБХОД 15 КМ. Codice: pronto subito,
  ogni raggio riscritto a ogni passata, nessun avviso (`volo_radar_meteo.cpp`).

**Altri limiti del modello:**

- **Il cielo fisso** resta a metà vita e a mezzogiorno: niente nebbia notturna, e i valori non vanno dall'inizio alla fine
  del regime. Il 17 ottobre un fronte freddo fissato ha poche celle (circa 1,8 l'ora in tutto il teatro): per questo
  l'esercizio 14 vola a luglio, e di solito un'altra missione d'ottobre non incontra temporali.
- **Moto delle nubi.** Si aggiorna ogni 10 s, a scatti di 10 s di vento (`10 · v` metri). I filamenti dei cirri restano stirati
  lungo x, non lungo il vento (solo disegno, `resa_terreno.cpp:541`).
- **Linea di vista negli strati.** `nube_fra` guarda solo dove la linea taglia base e cima e gli estremi: una linea che corre
  dentro uno strato fra due buchi non è coperta (`volo_prova.cpp:697–707`).
- **Due campi di pioggia.** Radar meteo, resa e fuoco leggono le chiazze; i radar NATO una pioggia uniforme più dischi a
  intensità costante (`volo_tempo.cpp:22`, `:35`). Nello stesso punto le due piogge possono differire.
- **Attenuazione.** Interpolazione fra le righe della tabella, non la regressione ITU-R; solo polarizzazione orizzontale.
- **Turbolenza fissata al decollo.** `W20` non cambia col regime durante il volo; cambia solo entrando e uscendo da una cella.
- **Ora legale.** Sole e Luna usano MEZ tutto l'anno; nell'estate del 1986 in Germania valeva l'ora legale.
- **Nessuna neve**, nessun riflesso delle città sulle nubi, nessuna aurora; gli altri mesi non sono tarati come ottobre.
- **Un solo tempo per la cabina**: la nebbia per aeroporto vale per minimi e ATIS, non si vede.

## E2.7 Casi di prova

Tutti in `engine/test/`; i numeri sono quelli che le prove controllano o stampano alla 0.72.6, salvo i due casi della
0.73.1; alla 0.73.1 le prove passano tutte.

- **`prove_missione.cpp`, "meteo, nodo 36: le frequenze dell'anno tornano con ERA5 a Fulda in ottobre, e lo stesso giorno
  è lo stesso cielo".** Su 360 giorni × 24 ore: nubi basse (base sotto 2350 m) ≥ 5/8 il 50,2% delle ore (ERA5 47%,
  tolleranza 25%); sereno sotto 2/8 l'8,8% (15%, tolleranza 60%); pioggia il 21,3% (15%, 50%); nebbia il 5,7% (7%, 60%).
  Due caricamenti danno lo stesso regime e la stessa copertura il 17/10 alle 20:18. Uno strato a 0,5 su 40 000 punti copre
  il 50% ± 15%.
- **`prove_missione.cpp`, "meteo, nodo 36: il coperto toglie luce e linea di vista; sopra lo strato si vede, e il bilancio
  termico si appiattisce".** Settore caldo il 17/10 alle 23:30: lux sotto il 40% del sereno (8/8: P = 0,25); visibilità 4000 m;
  una linea che attraversa lo strato 8/8 è coperta, una sotto o sopra no. Termico di luglio coperto 8/8: escursione della
  corazza 14,7 K (dossier 14, tolleranza 50%), dell'aria 4,94 K (5, tolleranza 10%; `(25 − 12)·0,38 = 4,94`).
- **`prove_missione.cpp`, "meteo: il vento cresce con la quota e viene dal regime".** v₀ = 4 m/s da 270°, senza rotazione: a
  6 m (4, 0); a 1000 m più del doppio (CALCOLO 8,3); a 10 500 m 25 m/s; con `vento_medio = false` zero.
- **`prove_missione.cpp`, "meteo, 0.73.1: col regime fisso il tempo passa e i temporali ci sono; le nubi vanno col vento in
  quota, nella sua direzione".** Fronte freddo il 15 luglio (giorno 196): `fisso(nome)` non ha celle; `fisso(nome, 196, h +
  0,5)` ne ha almeno 5 l'ora sommate sulle 24 ore. Per ogni regime, `fisso(nome, 290, 4:00)` ha vento, visibilità e copertura
  di `fisso(nome)` e niente nebbia. Strato, prefrontale e fronte freddo dalle 12 alle 13: lo scarto cresce di `vento_a(metà
  strato) · 3600` m in x e in y (a 10⁻⁹), e la densità in `(x + dx, y + dy)` è quella di un'ora prima in `(x, y)` su una
  griglia di 9 × 9 punti da −30 a +30 km. Lo strato, che viene da est, va verso ovest; il fronte freddo verso est. Con la
  regola spenta, `scarto_y = 0` e `scarto_x = −3 · v₀ · t · 3600`, salvo la nebbia, che sta ferma.
- **`prove_missione.cpp`, "meteo, 0.73.1: la previsione dà la base più bassa, e la nebbia delle valli non è una nube".**
  Prefrontale a metà vita, strato alto a 5500 m e basso a 1000 m: in 60 giorni la base è sempre 1000, 600 o 1500 m, e almeno
  36 volte 1000 m (il 20% d'errore). Uno stato con la sola nebbia: la previsione comincia con «sereno,» e dice «nebbia nelle
  valli».
- **`prove_addestramento.cpp`, "addestramento, 0.73.1: l'esercizio 14 vola d'estate, e nella sua zona c'è almeno una cella
  viva per tutte le fasi".** Il file dice giorno 182, mese 7; con la regola spenta il volo è il giorno 290. Dalle 15:00 per
  360 s, ogni 10 s, `fisso("fronte_freddo", 182, ora)` ha almeno una cella con vita > 0,1 entro il raggio della zona.
- **`prove_missione.cpp`, "meteo: scie, foschia e pioggia secondo le tabelle dei dossier".** A 9160 m, η = 0,25: scia a
  −51 °C in aria secca, non a −49 (soglia −50,2); a −42 in aria satura, non a −39 (−40,6); a −50,5 in aria secca sì con
  η = 0,25 e no con 0,10. Kim: β(10 km) = 0,17 e β(5 km) = 0,37 (±3%). ITU: 1,66 dB/km a 10 GHz e 50 mm/h; un nucleo di
  5 km di raggio a 50 mm/h attraversato per 10 km fa 33 dB a due vie, una linea fuori 0. Profilo: −51,2 °C a 9 km il 15
  gennaio, −41,2 il 15 luglio.
- **`prove_missione.cpp`, "meteo: la cella scuote, oscura e si rivede uguale; il ghiaccio si forma solo a chi va piano".**
  Cella da 55 dBZ sopra l'aereo: dopo 2 s `W20 ≥ 23`; più di 40 dBZ e più di 20 mm/h nel punto; nessuna cella a 20 km di
  quota; a 850 km/h ghiaccio zero.
- **`prove_missione.cpp`, "radar meteo: non emette finché non lo si accende, vede la cella, e dietro c'è l'ombra".** Celle
  da 58 dBZ a 20 km e da 45 dBZ a 38 km sulla prua: la prima dà tacche ≥ 2 fra 15 e 22 km, la seconda nessuna fra 34 e 42 km,
  benché valga più di 30 dBZ nel suo centro.
- **`prove_missione.cpp`, "meteo: la pioggia bagna il radar nel punto e l'eco nasconde chi è piccolo".** `CampoPioggia` con
  1 mm/h e un nucleo di 40 mm/h e 5 km: 40 al centro, 1 a 9 km.
- **`prove_missione.cpp`, "meteo: scendendo freddo in aria umida il vetro si appanna, e poi si scalda".** Pioggia 1 mm/h,
  pelle a −40 °C: dopo 20 s appannato oltre 0,5 (al ritmo di 1/20 al secondo); poi torna a zero.
- **`prove_volo.cpp`, "turbolenza: le scale della MIL-F-8785C, la varianza dei filtri e la sequenza che si ripete".**
  W20 = 15 m/s a 100 m: σ_w = 1,5 m/s, L_w = 100 m, σ_u = 2,07 m/s; a 1500 m L_w = 533,4 m. Su 400 000 passi a 250 m/s le σ
  misurate sono 2,03, 2,09 e 1,53 m/s (tolleranze 5–8%). Stesso seme, stessa sequenza.
- **`prove_missione.cpp`, "notte: Sole e Luna veri; il 17 ottobre 1986 c'è l'eclissi; di giorno la scena è quella di
  sempre".** Il 17/10 alle 20:18 la Luna è piena (fase sotto 3°) e sopra 15°; una settimana dopo la fase supera 60°.
  `lux_sole(−6) = 3,41`, `lux_sole(−12) = 0,00806`, `lux_luna(60°, piena) = 0,22`, `lux_luna(30°, 90°) = 0,0097`. Alle 23:30
  circa 0,18 lux; alle 20:18 meno di un centesimo: «LUNA IN ECLISSE»; il 18 alle 21:00 no.
- **`prove_missione.cpp`, "notte, nodo 35: la taratura viene dalla legge di Ward, sale con la luce e non ha salti".** Il
  livello cresce da 0,0002 a 759 lux; Luna piena (0,25) più di 0,3 livelli sopra le stelle (0,002) e sotto 5; dalle 17 alle
  20 del 17/10, minuto per minuto, il livello del terreno non salta di 3 o più.
- **`prove_missione.cpp`, "notte, nodo 35: il bilancio termico torna coi conti del dossier 07, e il crossover viene da
  sé".** Luglio, 50°N, sereno, vento 2: corazza alle 12 = 52,9 °C ± 6% (il codice dà 54,8), erba 30,1 ± 10%, asfalto
  47,9 ± 6%, corazza alle 4 = 8,7 ± 20%; crossover corazza/erba del mattino fra 5,8 e 7,2 h.
- **`prove_missione.cpp`, "notte, nodo 35: i bengala fanno luce dove sono, si spengono, e di giorno non salgono".** A 500 m
  sotto il bengala più di 2 lux (CALCOLO 4 lux), e la TV vede; a 30 km meno di 0,01.
- **`prove_missione.cpp`, "nodo 36: un bengala nel campo del BL lascia il segno, … la nebbia sta nelle valli".** Fra il
  giorno 280 e il 340 c'è un'ora di nebbia; la visibilità resta sopra 3 km, l'ultimo strato ha la cima sotto 700 m e la
  copertura sotto 0,7.
- **`prove_fasi_volo.cpp`, "fasi: la nebbia è a banchi. Un giorno di nebbia non chiude tutti gli aeroporti, e sta nelle
  valli".** Su 60 giorni, 58 con aeroporti chiusi e aperti insieme; a 100 m la nebbia c'è 40 volte, a 800 m mai.
- **`prove_grafica.cpp`, "nubi: la torre del temporale sta dove il radar meteo vede la cella, e il velo di pioggia solo dove
  piove".** Con la cella, più di 40 dBZ a 3000 m nel suo punto e 22 092 pixel cambiati davanti; con la cella alle spalle
  nessuno; la pioggia cambia 16 863 pixel.
- **`prove_missione.cpp`, "vista, nodo 36: …"** (scoperta a occhio con luce e bengala): in C4.
- **Senza prova propria:** generatore delle celle (numero e stagione), grandine, ghiaccio a bassa velocità (solo il caso
  negativo), previsione del briefing, QNH dell'ATIS, profilo del vento con la rotazione, posizione del Sole in sé (solo
  attraverso i lux), lampi.

## E2.8 Fonti

- Dossier 07: §2.2 (ERA5 a Fulda), §2.6 (profili e getto a Meiningen), §3.1–§3.8 (generatore, strati, nebbia, turbolenza,
  ghiaccio, temporali, previsione), §4.1–§4.5 (scie), §5.1 e §5.3 (visibilità, luce, Ward), §6.1–§6.7 (termico), §7.1 e
  §7.5 (laser, ghiaccio, appannamento), §8.1–§8.3 (Sole, lux, Luna), §9.5 (casi di prova), §10.1 (lacune).
- Dossier 22: Groza, modi, scale, regole di evitamento, valore mostrato.
- Dossier 06 §2.5: coefficienti ITU-R P.838-3; §3.1: eco della pioggia (in C2).
- Dossier 23 §1.2: minimi di pista per la nebbia.
- Volume 1: capitolo 11 (uso), capitolo 12 §12.1.3–§12.1.4 (notte e tempo in missione), capitolo 7 (canali), capitolo 2
  (pagina MET).
