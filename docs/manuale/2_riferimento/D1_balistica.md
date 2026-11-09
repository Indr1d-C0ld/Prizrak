# D1 — Balistica: tutto ciò che cade o si spara

*Volume 2, riferimento tecnico. Versione del gioco 0.73.0, 8/11/2026. Fonti: dossier 29 §2–§13, 31 §7.3, 16 §2.9, 17 §1 e
§8.5, 07 §7.4; codice in `engine/nucleo/src/armi.cpp`, `engine/app/volo_prova.cpp` (`passo_armi`), `engine/app/volo_tempo.cpp`
(`prepara_ambiente_armi`), `engine/app/difesa.cpp`; dati in `data/armi/*.toml`, formato in `data/armi/FORMATO.md`; controllo in
`tools/armi/traiettorie.py`. Spolette, contatti e penetrazione sono nel capitolo D2. Nel volume 1: capitolo 9.*

## D1.1 Cosa simula

Il volo di ogni bomba, missile e proietto del teatro, da quando lascia l'aereo, il lanciatore o la canna a quando tocca
qualcosa. È un punto materiale con la sua massa, la sua resistenza per Mach, il suo freno se è una frenata, il suo motore se è un
missile e la sua guida se ne ha una. Vola nell'aria del giorno, con la temperatura del meteo, e il vento medio lo sposta.

## D1.2 Stato

| Parte | Stato | Da quando |
|---|---|---|
| Punto materiale con Cd per Mach, spinta a fasi, navigazione proporzionale (semiattiva, laser) | *nel gioco* | nodo 5, 0.5.0 (3/11/2026) |
| Finezza massima della KAB, finestra di sgancio misurata | *nel gioco* | nodo 15, 0.15.0 (4/11/2026) |
| **Motore comune** per famiglie: bomba, frenata, bomba guidata, missile, proietto; RK4 a 1/120 s; aria e vento del meteo; eiettore a 4 m/s; proietti in raffica | *nel gioco* | nodo 73, 0.73.0 (8/11/2026) |
| File del lotto del Prizrak (dossier 29 §15) e proietti di GSh-301 e M61 | *nel gioco come dati*: li sgancia solo il nodo 75 (carico e baie) e li spara il nodo 76 (cannone) | 0.73.0 |
| Guide `ir`, `tv`, `antiradar`, `banderuola`, `comando_vista`, `comando_sar`; illuminatore sul caccia; operatore; stadi | *in arrivo*: si leggono e si controllano, ma non guidano (nodi 77–78) | — |
| Cassette e sottomunizioni, R-27T, R-24, KAB-1500TK; Kh-25ML, MR e MP, Kh-27PS, Kh-23 (la rotaia APU-68 vorrebbe un trapezio inventato) | fuori dal lotto (registro del 07 §7; le ultime tolte dall'utente l'8/11) | — |

**La regola** `balistica_073` (`RegoleVolo`, `engine/app/regole.hpp`). Accesa di serie. Spenta per i nastri di prima della 0.73
(`engine/app/scena_replay.cpp`) e non scritta sul nastro: spenta, la KAB-500L e il MIM-23B volano bit per bit come alla 0.72.6
(Eulero semi-implicito a 1/240 s, ISA, niente vento, eiettore a 6 m/s, KAB di 525 kg, la bomba che entra in un corpo scoppia dove
è entrata).

## D1.3 Il modello

### D1.3.1 Lo stato e l'integrazione

Lo stato è la posizione (x, y, z) nel piano locale (x est, y nord, z in alto) e la velocità rispetto al suolo. A ogni passo della
simulazione (1/60 s) l'ordigno fa due sotto-passi di h = 1/120 s con Runge-Kutta del quarto ordine (`rk4`, `armi.cpp`):

    k₁ = f(t, s)    k₂ = f(t + h/2, s + h/2·k₁)    k₃ = f(t + h/2, s + h/2·k₂)    k₄ = f(t + h, s + h·k₃)
    s(t + h) = s + h/6·(k₁ + 2k₂ + 2k₃ + k₄)

f dà la derivata: la velocità e l'accelerazione (§D1.3.2). Massa, spinta e freno seguono il tempo di ogni stadio. Fino alla 0.72
l'integrazione era Eulero semi-implicito a 1/240 s: a parità di dati, con RK4 a 1/120 s la KAB della cabrata (20 s di caduta)
arriva 0,3 m più in là. L'aria e il vento sono quelli del punto all'inizio del sotto-passo, per i quattro stadi: in 1/120 s la
quota cambia di qualche metro e la densità dello 0,04%.

L'indice di sgancio e il conto all'impatto sono una previsione: lo stesso RK4 a passi di 1/30 s, senza i corpi del mondo. Sbaglia di
centimetri e costa 0,38 ms per una caduta di 26 s, contro gli 0,81 dell'Eulero della 0.72.

### D1.3.2 Le forze

    v_r = v − w                                   la velocità rispetto all'aria; w è il vento medio (est, nord), zero in verticale
    q = ½·ρ·|v_r|²                                pressione dinamica
    D = q·S·[Cd(M) + ΔCd_motore] + q·A_f·Cd_f·k(t)  resistenza del corpo e del freno, lungo −v_r
    a = (F − D)/m · v_r/|v_r| − g₀·ẑ + a_guida

- S = π·d²/4, la sezione maestra; Cd(M) dalla tabella `cd_mach`/`cd` del file, lineare e bloccata agli estremi; M = |v_r|/a.
- ΔCd_motore = `cd_motore_acceso` finché il motore spinge: un missile acceso non ha la scia di fondo (dossier 29 §2, STIMA).
- F, la spinta della fase in corso, lungo l'aria relativa; le fasi partono dopo `ritardo_accensione_s` (i missili espulsi si
  accendono sotto l'aereo, dossier 29 §13.4).
- m cala in modo lineare dalla massa al lancio a quella a vuoto lungo la combustione.
- k(t) è il freno: 0 prima di `apertura_s`, poi cresce in modo lineare fino a 1 in `piena_s` (STIMA del motore: la calotta che si
  gonfia). A_f e Cd_f sono area e coefficiente della calotta o delle alette.
- a_guida è la navigazione proporzionale della 0.72, uguale: `N'·Vc·(ω × r̂) + g₀·ẑ`, solo la parte perpendicolare alla
  velocità, limitata a `g_max`; la portanza costa resistenza indotta con la finezza massima. Guida solo per `sar`, `laser` e
  `comando`, se il punto da inseguire è dentro il cono del cercatore (capitolo D3 per la guida, quando arriverà).

### D1.3.3 L'aria e il vento

L'aria delle armi (`Ambiente`, `armi.hpp`) si rifà una volta al secondo dal meteo (`VoloProva::prepara_ambiente_armi`):

    T(z) = temperatura_aria(giorno, z) + 273,15        la media del giorno a Meiningen, 1981–1990 (dossier 07 §2.6), capitolo E2
    p(z) = p_ISA(z)                                     la pressione resta quella dell'ISA
    ρ = p/(R·T),  a = √(1,4·R·T),  R = 287,053 J/(kg·K)

Fra −10 °C e +30 °C al suolo la densità cambia del 15% (dossier 07 §7.4): una bomba sganciata d'estate va più lontano. Il vento è
quello medio del meteo (`StatoMeteo::vento_a`, legge di Hellmann fino a 1000 m e poi verso il getto), lo stesso che sente l'aereo,
campionato a 16 altezze sul suolo fra 0 e 15 km e interpolato all'altezza dell'ordigno. Con la regola `vento` spenta è calma. Il
cielo `tavola5` di «Porta aperta» non ha vento medio.

**La regola del ritardo** (dossier 31 §7.3). Con la resistenza lungo l'aria relativa, un vento traverso costante W sposta il punto
di caduta di

    d = W·(t − x/V₀)

dove t è il tempo di volo, x la distanza lungo la rotta e V₀ la velocità iniziale. Nel motore è esatta, perché la resistenza non
cambia il rapporto fra le componenti orizzontali della velocità rispetto all'aria: le prove la usano come controllo.

### D1.3.4 Le famiglie

| `tipo` | Che cosa ha in più | Esempi del lotto |
|---|---|---|
| `bomba` | solo la resistenza | FAB-250, FAB-500 M-62, FAB-1500, BetAB-500, incendiarie, SAB e FOTAB |
| `frenata` | il freno `[frenata]` | FAB-500Sh, ShN, ShL, OFAB-250ShN e ShL, BetAB-500ShP, ODAB-500P |
| `bomba_guidata` | la guida | KAB-500L, KAB-500Kr, KAB-1500L |
| `missile` | le fasi del motore e la guida | MIM-23B, R-60M, R-73, R-13M, R-27R, Kh-29, Kh-58 |
| `proietto` | la velocità alla bocca `v0_m_s` | OFZ, OFZT, BR e BT del GSh-301; i 20 mm dell'M61 |

### D1.3.5 L'eiettore e l'indice di sgancio

La bomba lascia la baia a 1,5 m sotto il baricentro, con la velocità dell'aereo più quella dell'eiettore verso il ventre. Dalla 0.73
l'eiettore dà **4 m/s** a una KAB-500L (`EIETTORE_073_M_S`): il dossier 29 §13.4 propone 3,5–4,5 m/s a 500–700 kg per un eiettore
a cartucce del 1985, sul modello dei BRU-46/47 (4,4–4,9 m/s a 227 kg, 3,1–4,5 a 454 kg). Fino alla 0.72 era 6 m/s, il valore dei
missili leggeri.

L'indice di sgancio dell'HUD e il conto all'impatto (KAB T−18, il laser AUTO a T−12) volano la bomba senza guida con lo stesso
integratore e la stessa aria. Fino alla 0.75 **senza vento**. **Dalla 0.76** (regola `aggancio_076`) l'indice e il consenso volano
nell'aria del calcolatore (`VoloProva::ambiente_misurato`, `ambito_misurato`): la temperatura del giorno e il **vento misurato**
(`VentoMisurato`, `app/aggancio.*`), cioè la velocità al suolo del Doppler meno quella nell'aria dell'anemometro girata con la prua
dell'inerziale, all'altezza dell'aereo, liscia in 10 s, misurata una volta al secondo e **uguale a ogni altezza**. Gli errori sono
fissati per sortita dal seme dell'avionica: un coefficiente fra −1 e 1 per apparato, per Doppler 0,3% della velocità al suolo e
0,15° di deriva, anemometro 0,5%, prua 0,1° (1° a stima, dalla bussola), tutto STIMA [B]. Lungo la rotta l'errore è
`V·(ε_dop − ε_anem)`, di traverso `V·(δ_der + δ_prua)`: a 250 m/s 1–3 m/s. Senza Doppler il vento non si sa e vale zero.
La previsione della KAB-500L passa all'integratore della 0.73 (RK4 a 1/60 s) su quest'aria; l'aereo, nella previsione,
si sposta anche col vento misurato, e la bomba parte con la velocità al suolo che il calcolatore crede. La bomba vera parte con
la velocità al suolo vera (`aereo_.vento()` sommato: fino alla 0.75 partiva con quella nell'aria, e col vento le mancava il vento).

**Il consenso delle bombe libere e frenate** (`calcola_consenso_libera`): lo sgancio di adesso, dritti alla velocità al suolo
creduta finché le baie si aprono, poi `impatto_balistico` nell'aria del calcolatore. ПР se la caduta prevista è entro
`CONSENSO_LIBERA_M` = 15 m dal designato lungo la rotta ed entro `CONSENSO_LATERALE_M` = 30 m di lato (PROPOSTA DI GIOCO); dieci
volte al secondo, a ogni passo quando mancano meno di 300 m. Misurato (`prove_aggancio.cpp`): FAB-500 M-62 da 1000 m a 250 m/s,
40 m dall'HPI a cielo fermo e 19 m con 12 m/s in coda; FAB-500ShN da 200 m, 10 m. L'errore è quello del vento misurato.

### D1.3.6 I proietti

I colpi di cannone stanno in un contenitore a ordine fisso (`Proietti`, `armi.hpp`): un vettore compatto, in ordine di sparo, da cui
i colpi arrivati escono senza cambiare l'ordine degli altri. Ogni colpo è un punto materiale con sola resistenza e gravità, sullo
stesso RK4 e sulla stessa aria; quando tocca, va nell'elenco degli arrivati con il punto, la superficie, la velocità e il tempo dello
scoppio (capitolo D2). Basta per raffiche di centinaia di colpi: è il contenitore del cannone del nodo 76 e delle armi dei nodi 78 e
80.

## D1.4 Parametri

| Parametro | Valore | Fonte, confidenza |
|---|---|---|
| Passo della simulazione; sotto-passo delle armi | 1/60 s; 1/120 s, RK4 | progetto (A1) |
| Eiettore delle bombe (KAB-500L) | 4 m/s | dossier 29 §13.4, STIMA [B] sui BRU-46/47 [M] |
| Eiettore fino alla 0.72 | 6 m/s | dossier 17 §1.2, STIMA [B] |
| Distacco dalla baia | 1,5 m sotto il baricentro | dossier 17 §1.4 |
| KAB-500L, massa | 534 kg (525 fino alla 0.72) | dossier 29 §1 [A] |
| Temperatura dell'aria | media del giorno per quota | dossier 07 §2.6 |
| Vento delle armi | medio del meteo, 16 altezze da 0 a 15 km | capitolo E2 |
| Cd delle bombe d'uso generale | forme M-62, M-54, M-46 | dossier 29 §6.2, STIMA [B] |
| Cd dei missili del lotto | forma comune da tarare | dossier 29 §2, STIMA [B] |
| Cd dell'OFZ-30-GSh | 0,20 a M 0,8, 0,40 a M 1, 0,26 a M 3 | dossier 29 §3.2, STIMA [M] dalle velocità residue |
| Freno della FAB-500ShN | calotta di 6 m², Cd 0,62 | dossier 29 §7, CALCOLO dalla discesa a 47 m/s |

I valori di ogni arma sono nei file di `data/armi`, ognuno con la fonte e la confidenza accanto.

## D1.5 Cosa si sente in gioco

- **La KAB-500L cade un po' più corta**: con l'eiettore a 4 m/s esce più piano verso il basso, e pesa 9 kg in più. L'indice di
  sgancio ne tiene conto, e il consenso anche.
- **D'estate le bombe vanno più lontano** che d'inverno, a parità di sgancio: l'aria è meno densa.
- **Il vento sposta le bombe libere**, e l'indice non lo sa: in una missione col vento una bomba libera da 3000 m con 10 m/s di
  traverso cade 18 m sottovento (§D1.7), una KAB senza laser 25 m. La KAB guidata lo corregge finché ha il laser e il margine di manovra.
- **Una frenata cade dietro l'aereo** e lo lascia lontano dalle schegge: da 150 m a 950 km/h l'aereo è a più di un chilometro quando
  scoppia, senza paracadute a qualche decina di metri.
- Le armi del lotto diverse dalla KAB-500L **non si caricano ancora**: arrivano con la schermata del carico (nodo 75).

## D1.6 Limiti noti

- Punto materiale: niente assetto, oscillazioni, rotazione dei proietti né deriva da rotazione; niente separazione con il flusso
  della baia (dossier 17 §1.3).
- La pressione è quella dell'ISA: il meteo cambia solo la temperatura; niente umidità (dossier 31 §7.3: meno del 2%).
- Il vento è quello medio: le raffiche e la turbolenza non spostano le armi. Le celle temporalesche non hanno vento proprio.
- Il consenso conosce il vento solo come lo misurano Doppler e inerziale all'altezza dell'aereo (dalla 0.76, §D1.3.5): come cambia
  sotto non lo sa (dossier 07 §7.4), e l'errore che resta è proprio quello. Coi nastri di prima della 0.76 vola ancora la previsione
  della 0.72, senza vento.
- I Cd dei missili sono la forma comune del dossier 29 §2, non tarati sulle velocità e le portate pubblicate: va fatto con la guida
  (nodi 77–78).
- Le guide nuove non guidano: un R-73 o un Kh-29T lanciati oggi volerebbero dritti.
- La temperatura non cambia la combustione dei motori a razzo (dossier 31 §7.3 la propone).

## D1.7 Casi di prova

Gli stessi di `engine/test/prove_balistica.cpp`, sul suolo piatto a quota 0 e in ISA salvo dove detto; lo strumento
`tools/armi/traiettorie.py` (sezione 6) dà gli stessi numeri.

| Caso | Motore | Atteso |
|---|---|---|
| KAB-500L livellata da 1000 m a 950 km/h | 3558 m in 14,69 s | 3,55 km in 14,7 s (dossier 17 §8.5) |
| KAB-500L, cabrata a 4 g fino a 20° (sgancio a 261 m) | 4580 m in 20,47 s, apice 649 m | 4,57 km, 20,5 s, 649 m |
| La stessa guidata, laser a T−12 su un punto a 4,6 km e a ±200 m | sotto i 7 m | CEP 7–10 m (dossier 29 §5.1) |
| L'eiettore a 4 m/s, livellata da 1000 m | cade 91 m e 0,4 s prima | — |
| MIM-23B lanciato a 46 km contro un bersaglio a 10 km di quota che viene a 250 m/s | scoppia a 35,16 km dopo 49,11 s (716 m/s medi), Mach 2,65, a 4 m dallo scoppio della 0.72 | 700 m/s medi, Mach 2,5 (dossier 04 §2.13) |
| FAB-500ShN da 150 m a 950 km/h | 7,67 s, 678 m, 54,7°, 42,9 m/s; l'aereo 1345 m avanti | 7,8 s, 790 m, 52°, 44 m/s, l'aereo 1,25 km avanti (dossier 17 §2.3) |
| La stessa senza paracadute | 5,63 s; l'aereo 79 m avanti | l'aereo solo 60 m avanti |
| FAB-500 M-62 da 3000 m a 800 km/h, 10 m/s di vento traverso | 25,43 s, 5244 m, deriva 18,34 m, uguale alla regola | d = W·(t − x/V₀) esatta |
| FAB-500 M-62, tempo caratteristico (2000 m, 40 m/s) | 20,40 s, 196 m/s | 20,40 s (dossier 29 §6.2) |
| OFZ-30-GSh da 1000 m, bocca più 800 km/h, a 1, 2, 3 km | 1,05 s e 831 m/s, 2,47 s e 601 m/s, 4,49 s e 408 m/s; cade di 4,9, 24,7 e 73,2 m | — |
| OFZ al livello del mare, V₀ 980 m/s, a 2000 m | 2,93 s, 475 m/s | 2,9 s e 472 m/s (dossier 29 §3.2) |
| OFZ, 1000 m con 10 m/s di traverso | 1,96 m, uguale alla regola | circa 2,5 m (dossier 31 §7.3) |
| Raffica di 300 colpi in picchiata | arrivano tutti, nell'ordine di sparo | — |
| Due corse con vento, freni guasti dal seme, casa e raffica | uguali bit per bit | determinismo |

## D1.8 Fonti

Dossier 29 (lo schema delle chiavi §2, le armi §3–§11, le date §12, le baie e gli eiettori §13), 31 §7.3 (vento e densità sulle
traiettorie), 07 §7.4 (le bombe col vento), 17 §1 e §8.5 (sgancio e casi della KAB), 16 §2.9 (Young, nel capitolo D2), 04 §2.13
(MIM-23B). Il formato è in `data/armi/FORMATO.md`, le formule dello strumento in `tools/armi/README.md`.
