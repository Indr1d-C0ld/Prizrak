# C4 — Firma IR, scoperta visiva, scie

*Volume 2, riferimento tecnico. Scritto alla 0.72.6 (8/11/2026), riletto alla 0.104.0 (15/12/2026). Nel volume 1 la stessa materia, vista da chi gioca, è
al capitolo 5 (§5.8 la scia, §5.9 visti a occhio, §5.10 il termico), al capitolo 10 (§10.3 i caccia, §10.4 gli occhi delle
batterie e delle colonne, §10.8 il cielo pieno) e al capitolo 11 (§11.8 la luce di notte, §11.11 le luci, §11.12 le scie).*

## C4.1 Cosa simula

Chi non ha un radar vi può ancora **vedere**: i serventi delle batterie, le colonne in marcia, i piloti dei caccia d'allarme
e gli equipaggi degli aerei che vi passano vicino. Conta quanto sembrate grandi, la distanza, la foschia, la luce del
giorno, del crepuscolo e della Luna, e le luci che tenete accese. Sopra una certa quota lasciate una **scia di
condensazione**, che da terra si vede da decine di chilometri. La **firma infrarossa** del Prizrak, invece, non è ancora
simulata: in questo capitolo c'è il modello del dossier, separato da ciò che il gioco fa. Dalla 0.78 è simulata quella **degli
altri aerei**, per l'IRST del Prizrak (§C4.3.9).

## C4.2 Stato

| Parte | Stato | Da quando | Dove nel codice |
|---|---|---|---|
| Occhi delle batterie I-HAWK (modello di Andrews, soglia di contrasto con la luce) | *nel gioco* | nodo 36, 0.36.0 | `DifesaAerea::osserva` in `engine/app/difesa.cpp` |
| Scie di condensazione (Schmidt-Appleman) e scia vista da terra | *nel gioco* | nodo 39, 0.39.0 | `scia_si_forma` in `engine/app/meteo.cpp`; `VoloProva::passo_tempo` in `volo_tempo.cpp` |
| Occhi delle colonne NATO; luci di navigazione e di formazione viste da terra | *nel gioco* | nodo 40, 0.40.0 | `DifesaAerea::osserva_colonne`; `luci_bordo` |
| Regola `scie` nelle opzioni | *nel gioco* | nodo 47, 0.47.0 | `RegoleVolo::scie` in `regole.hpp` |
| Equipaggi in volo che vi vedono, scansano e lo dicono | *nel gioco* | nodi 51–52, 0.51–0.52 | `VoloProva::cielo_incontri` in `volo_prova.cpp` |
| Occhi dei caccia d'allarme (TALLY, BERSAGLIO IN VISTA) | *nel gioco* | nodo 53, 0.53.0 | `ReazioneAerea::passo` in `caccia.cpp` |
| Il rollio d'ala visto dal caccia | *nel gioco* | nodo 57, 0.57.0 | `Autenticazione::rollio` in `autenticazione.cpp` |
| Luci di navigazione viste dagli equipaggi in volo | *nel gioco* | correzione 0.72.6 | `cielo_incontri`, regola `correzioni_072` |
| Persistenza della scia (scia breve e scia che resta per ore) | *concept* | — | dossier 07 §4.4 |
| Firma IR del Prizrak, come una classe della tabella degli aerei (`prizrak`), per i cercatori della NATO (e dalla 0.84 del Patto) | *nel gioco* | nodo 82, 0.82.0 | `data/sensori/firma_ir.toml`; `ArmiNato::vista_cercatore` in `nato_armi.cpp` |
| Firma IR del Prizrak col modello del dossier (superfici, pennacchio, trasmittanza) | *concept* | — | dossier 06 §5.1, visione §6 |
| Firma IR degli aerei del mondo, per classe, aspetto, regime e velocità | *nel gioco* | nodo 78, 0.78.0 | `FirmeIR` in `engine/app/irst.cpp`; `data/sensori/firma_ir.toml` |
| IRST sul modello dell'OLS-27: scoperta per contrasto, nubi, Sole, falsi bersagli, telemetro laser, memoria | *nel gioco* | nodo 78, 0.78.0 | `Irst` in `irst.cpp`; `VoloProva::passo_sensori` in `volo_sensori.cpp`; regola `sensori_078` |
| Anello del casco, modi ВС, ОПТ, ШЛЕМ, Фи0, lista aria | *nel gioco* | nodo 78, 0.78.0 | `AnelloCasco`, `volo_sensori.cpp` |
| Cercatori IR nemici (AIM-9, Stinger, Chaparral, Redeye) | *nel gioco*; i bengala dal nodo 83, 0.83.0 | nodo 82, 0.82.0, regola `nato_082` | `vede_ir`; `nato_armi.cpp`; capitoli D3, D4 ed E4 |
| Il suono come scoperta (chi sente passare l'aereo basso) | *concept* | — | visione §6 («Acustica»); il suono è solo per voi, salvo la raffica del cannone dalla 0.79.0 (§C4.3.8) |

## C4.3 Il modello

### C4.3.1 La luce su cui si guarda

La luce non è di questo capitolo (Sole e Luna sono in A2, il cielo coperto in E2), ma la scoperta a occhio ne dipende. Il
volo calcola ogni 10 s di simulazione l'illuminamento al suolo `E`, in lux (`VoloProva::aggiorna_cielo`,
`engine/app/volo_prova.cpp:585` e `:607`):

    E = E_sole(h_s) · k + E_luna(h_l, fase) · e · k + 0,0002 · (1 − 0,5 · c)
    k = 1 − 0,75 · c^3,4

- `E_sole` è la tabella del dossier 07 §8.2 interpolata in logaritmo, `E_luna` la legge di Allen (`lux_sole`, `lux_luna`
  in `engine/app/sole.hpp`); `h_s`, `h_l` le altezze di Sole e Luna, in gradi.
- `c` è la copertura del cielo (0–1, dagli strati del meteo); `k` la luce che passa (Kasten e Czeplak); `e` l'eclissi
  del 17/10/1986, 1 negli altri giorni.
- 0,0002 lux è la luce delle stelle; col coperto pieno scende a 0,0001.

Due soglie decidono che cosa è **notte**, e non sono le stesse per tutti (§C4.6):

- per gli occhi a terra (batterie e colonne): `notte = h_s < −6°` (`volo_prova.cpp:621`), cioè dopo il crepuscolo civile;
- per i caccia e per gli equipaggi in volo: `h_s ≤ 0°` (`volo_prova.cpp:3710` e `:3963`).

### C4.3.2 Gli occhi delle batterie: il modello di Andrews

Ogni batteria I-HAWK della missione guarda il cielo **una volta al secondo** (`passo_notte`, `volo_prova.cpp:805–693`;
`DifesaAerea::osserva`, `difesa.cpp:808`). Il modello è quello del Lincoln Laboratory per la prevenzione delle collisioni
(dossier 07 §5.2), con la soglia di contrasto che sale quando cala la luce (§5.3):

    λ = β_eff · A / r² · exp(−2,996 · r / R)          [1/s]
    β_eff = β · 0,02 / C_s(E)
    C_s(E) = 0,02 · (E / 400)^(−0,215)   se E < 400 lux;   0,02 se E ≥ 400 lux

- `λ`: tasso di avvistamento, cioè la probabilità per secondo quando è piccola.
- `β`: efficacia della ricerca, in 1/(sr·s). **50 000** per una batteria qualunque, **140 000** se la batteria è in
  allerta (`difesa.hpp:416`, `difesa.cpp:831`). L'allerta viene dagli ascoltatori, da una chiamata di un controllore o da un
  avvistamento precedente (capitolo E4).
- `C_s(E)`: la soglia di contrasto dell'occhio con l'illuminamento `E` (`difesa.cpp:812`). Di giorno 0,02; con la Luna
  piena alta 0,10; con le stelle 0,28; col coperto senza Luna 0,45.
- `E`: l'illuminamento del §C4.3.1 **più la luce dei bengala illuminanti** sopra di voi: ogni bengala aggiunge
  `I_b / d²`, con `I_b` = 1 000 000 cd e `d` la distanza dal Prizrak in metri (`volo_prova.cpp:807–811`).
- `r`: distanza in metri fra gli occhi (2 m sopra il primo elemento intatto della batteria) e il Prizrak; nel conto
  `r² ≥ 100`.
- `R`: la visibilità del meteo in metri (`StatoMeteo::visibilita_m`, capitolo E2), almeno 100 m. La costante 2,996 è
  quella della portata ottica meteorologica, definita al 5% di contrasto (dossier 07 §5.1).
- `A`: l'area che chi guarda vede, in m², somma di più termini:

      A = A_f · cos ε + A_p · sin ε + A_scia + [notte] · (A_luci + [postbruciatore] · A_pb)

  - `ε` è l'angolo sopra l'orizzonte di chi guarda; `A_f` = 12 m² l'aereo di fronte o di lato, `A_p` = 70 m² l'aereo
    visto da sotto (`difesa.cpp:825–826`);
  - `A_scia` = 300 000 m² se fate la scia e `E ≥ 0,01 lux`, altrimenti 0 (§C4.3.6);
  - `A_luci` = 2000 m² × (1 con NAVIG. forti, 0,25 con NAVIG. deboli, 0 spente) + 200 m² con FORMAZ. accese
    (`volo_tempo.cpp:161`);
  - `A_pb` = 2000 m² col postbruciatore comandato (`difesa.cpp:830`).

  Luci e fiamma contano solo di notte (`h_s < −6°`). Non hanno un modello di luminanza: sono un'area grande, che passa
  anch'essa per la soglia di contrasto `C_s(E)`.

**Il campo.** Si guarda solo se `r < 60 km`, il terreno non copre la linea (`Radar::linea_di_vista`, capitolo C2) e
nessuna nube sta in mezzo (`VoloProva::nube_fra`, capitolo E2) (`difesa.cpp:823`). Non c'è un settore: la batteria guarda
tutto il cielo.

**Il dado.** Invece di estrarre a ogni secondo, ogni batteria accumula `S = Σ λ · Δt` e confronta `S` con una soglia
`S* = −ln u`, dove `u` (0–1] viene dal seme della missione, dal numero della batteria e da quante volte vi ha già visto
(`difesa.cpp:832–834`, funzione `scarto`). È lo stesso che dire

    P(vista entro t) = 1 − exp(−∫ λ dt)

ma con un risultato **deterministico**: lo stesso volo dà lo stesso avvistamento, e il nastro lo rifà uguale. Quando
`S > S*` la batteria vi ha visto: si azzera `S`, si estrae una soglia nuova.

**Che cosa succede** (`difesa.cpp:835–848`):
- la batteria resta «vi vede» per **30 s** (`vista_tiene_s_`), e intanto passa il punto al centro come i due ascoltatori
  insieme (`DifesaAerea::aggiorna_centro`);
- se non era già in allerta, l'allerta parte dopo **20 s** e dura **180 s** (`[allerta_esm]` in
  `data/scenari/slice_fulda.toml`); con l'allerta il β sale a 140 000, quindi vi rivede più facilmente;
- il debriefing scrive l'evento «visto a occhio da» con il nome della batteria (`missione.cpp:917`). Non resta una prova
  (volume 1, capitolo 5, §5.11).

### C4.3.3 Gli occhi delle colonne

Le colonne NATO in marcia guardano con lo stesso modello, dalla testa di ogni colonna non distrutta, una volta al secondo,
mezzo secondo dopo le batterie (`volo_prova.cpp:827–706`; `DifesaAerea::osserva_colonne`, `difesa.cpp:894`). Le differenze:

| | Batteria | Colonna |
|---|---|---|
| β | 50 000, in allerta 140 000 | 50 000 / 3 ≈ 16 700, sempre (STIMA: guarda la strada) |
| Portata | 60 km | 30 km |
| Luce `E` | col contributo dei bengala | senza i bengala |
| Che cosa dà | allerta dopo 20 s, punto al centro | solo l'allerta, dopo 20 + 60 s; niente punto |
| Debriefing | «visto a occhio da …» | nessun evento proprio |

### C4.3.4 Gli occhi dei caccia d'allarme

I caccia non usano Andrews: hanno **soglie fisse** (`caccia.cpp:26`, `:703–736`), STIME del dossier 23 §3.3 e §6.8. Mentre
il caccia è guidato sulla traccia (fase di vettore), vi vede se tutte queste condizioni valgono insieme:

    d < min(D_luce, R)       |azimut relativo| < 80°       linea di vista libera dal terreno

- `D_luce` = **5000 m** di giorno; di notte (`h_s ≤ 0°`) **8000 m** se avete accese le luci di navigazione o di formazione,
  **400 m** se sono spente. Un bersaglio che non è il Prizrak, di notte, si vede sempre a 8000 m.
- `R` è la visibilità del meteo; le nubi fra voi e lui **non** contano (§C4.6).
- Nessuna probabilità: se le condizioni valgono, il capo pattuglia dice «TALLY ONE» (NATO) o «BERSAGLIO IN VISTA» (Patto)
  e passa alla scorta.
- Di notte, con la regola `segnali_0841` (dalla 0.84.1, E4, §E4.11), il caccia che vi ha solo al radar si mette in coda e
  accende un **faro**: nel fascio (±30°) vi vede anche a luci spente, fino a 900 m. Dalla 0.84.2 (`segnali_0842`) il fascio
  arriva a min(900 m, 0,15 · R) e dovete restarci 3 s prima che l'occhio vi trovi. Il gregario, di notte, vi vede se il suo
  capo in scorta vi ha entro 3 km (`caccia.hpp:133`, `:143`; STIMA).
- In scorta vi perde se state oltre **1,5 · min(D_luce, R)** per più di **20 s** (`caccia.cpp:760–771`), e torna a
  farsi guidare dal quadro.

Fino alla 0.84.0 il caccia vedeva anche il **rollio d'ala** con cui ci si faceva riconoscere dai nostri: tre
inversioni oltre 15° in 20 s, col caccia entro 3 km; di notte solo con le luci accese (`autenticazione.cpp:49`). **Dalla 0.84.1** (regola
`segnali_0841`) al suo posto c'è lo scambio dei segnali d'intercettazione, con la regola del visto e capito nei due sensi: capitolo E4,
§E4.11.2 (un dondolio si legge entro 1000 m di giorno e 1500 m di notte a luci accese; un lampeggio di luci entro 400 m e 5000 m; il
carrello entro 4000 m e solo di giorno; la cabina del Prizrak ha un lato cieco e due montanti). Tutte STIMA.

### C4.3.5 Chi vola sul calendario

Gli aerei del calendario, civili e militari sul loro piano, entro 60 km da voi, vi possono vedere quando vi avvicinate
(`VoloProva::cielo_incontri`, `volo_prova.cpp:3925–4020`; dossier 23 §6.8, §6.10). Anche qui niente Andrews:

1. **Portata.** 1500 m se c'è luce (`h_s > 0°`) o avete accese le luci di formazione o di navigazione; altrimenti 300 m.
   Distanza in tre dimensioni.
2. **Geometria.** Solo se la distanza si sta chiudendo (la velocità relativa punta verso di voi).
3. **Un tiro solo per equipaggio e per volo**, la prima volta che le due condizioni valgono, con la probabilità:

   | Condizione | P |
   |---|---|
   | giorno, oppure NAVIG. forti | 0,7 |
   | FORMAZ. accese, oppure NAVIG. deboli | 0,5 |
   | notte, tutto spento | 0,1 |

   Il tiro viene dal seme della missione e dal numero di coda: lo stesso equipaggio, nello stesso volo, vi vede o no sempre.
4. **Se vi vede**, capisce in **5–12 s** (FAA, AC 90-48), poi vira dalla parte opposta per 20 s (`VoliVivi::evita`) e lo
   dice al controllore della sua parte. Il controllore scrive il rapporto e chiama i militari col **50%**, dopo **2–10
   minuti** (`controllore.cpp:20–22`, `Controllore::rapporto`); la chiamata mette la difesa in allerta senza sapere dove
   siete (capitolo E4).

**Regola di compatibilità.** Le luci di navigazione contano dalla 0.72.6: con la regola `correzioni_072` spenta (i nastri
registrati prima della 0.72.6; non si scrive sul nastro) contano solo le luci di formazione, come prima (`regole.hpp:27`).

> **Un'altra «scia».** In `cielo_incontri` c'è anche la turbolenza di scia, i due vortici dietro un aereo di linea che vi
> scuotono se ci entrate (dossier 23 §6.11; prova `prove_fasi_volo.cpp`, «scia: dietro e sotto un aereo di linea si balla,
> fuori no»). È aria che si muove, non qualcosa che si vede: non è di questo capitolo.

### C4.3.6 La scia di condensazione

**Quando si forma.** Una volta al secondo il volo applica il criterio di Schmidt-Appleman nella forma di Schumann (dossier
07 §4.1; `scia_si_forma`, `meteo.cpp:267`; chiamata in `volo_tempo.cpp:89–93`). Lo scarico porta acqua e calore; mescolandosi
con l'aria, temperatura e pressione del vapore seguono una retta di pendenza

    G = EI · c_p · p / (ε · Q · (1 − η))          [Pa/K]

- `EI` = 1,25 kg d'acqua per kg di cherosene; `c_p` = 1004 J/(kg·K); `ε` = 0,622; `Q` = 43,2 MJ/kg.
- `p`: pressione dell'atmosfera standard alla quota `z`, in Pa: `101 325 · (1 − 2,25577·10⁻⁵ · z)^5,25588` sotto gli
  11 km, `22 632 · exp(−(z − 11 000) / 6341,6)` sopra.
- `η`: rendimento propulsivo. **0,25** a secco, **0,10** col postbruciatore comandato (dossier 07 §4.2, proposta [B]).
  Più basso `η`, più caldo lo scarico, meno facile la scia.

La soglia in aria satura, in °C, con l'approssimazione di Schumann:

    T_LM = −46,46 + 9,43 · ln(G − 0,053) + 0,72 · [ln(G − 0,053)]²

e la soglia con l'umidità `U` (relativa sull'acqua, 0–1) è la temperatura `T_LC` che risolve

    e_L(T_LM) − G · (T_LM − T_LC) = U · e_L(T_LC)

con `e_L` la pressione di vapore saturo sull'acqua di Sonntag (1994). Il codice la trova con 30 passi di bisezione fra
`T_LM − 40` e `T_LM`. **La scia si forma se `T < T_LM` e `T ≤ T_LC(U)`.**

**Con che aria.** La temperatura `T` alla quota viene da `temperatura_aria` (`meteo.cpp:253`): la media di gennaio e quella
di luglio dei radiosondaggi di Meiningen (dossier 07 §2.6), mescolate col giorno dell'anno da un coseno con il massimo il
15 luglio (giorno 196); fra i livelli si interpola in linea retta, e sopra gli 11,8 km la temperatura resta quella di 11,8.
L'umidità `U` è quella del regime meteo (`umidita_quota` in `data/scenari/meteo.toml`, STIMA [B]). Il meteo in sé è nel
capitolo E2.

**Chi la vede.** Se fate la scia e la luce al suolo è almeno **0,01 lux**, la difesa aggiunge **300 000 m²** (5 km × 60 m,
dossier 07 §4.5) all'area `A` delle batterie e delle colonne (`volo_tempo.cpp:17–18`, `:92`). La scia «sta» sull'aereo: la
distanza è quella dal Prizrak. Appena uscite dallo strato, l'area torna zero. I caccia e gli equipaggi in volo non la usano.

**Che cosa resta.** Il gioco disegna la scia ogni quarto di secondo come una particella che dura 20–30 s, da 3 a 18 m di
raggio (`volo_tempo.cpp:148`; `Effetti::scia`, `engine/grafica/src/effetti.cpp:51`): circa 5–7 km dietro di voi. Il volo
conta i secondi di scia (`scia_s_`); oltre i 60 s il debriefing scrive «Scia per N s: ti hanno visto da lontano.»
(`missione.cpp:1248`).

**Regola.** OPZIONI, MONDO, «SCIE DI CONDENSAZIONE» (`RegoleVolo::scie`, `opzioni.cpp:329`): spenta, la scia non si forma
mai, e il debriefing segna il volo come non standard («NIENTE SCIE», `regole.cpp:99`).

### C4.3.7 La firma infrarossa: concept

**Quella del Prizrak c'è dalla 0.82.0** (regola `nato_082`), ma non col modello del dossier: è una classe in più della
tabella degli aerei della 0.78 (§C4.3.9), `prizrak` in `data/sensori/firma_ir.toml`, tutta STIMA. In W/sr, a regime
ridotto, militare e col postbruciatore: coda 220, 700, 8000; fianco 45, 140, 3500; fronte 5, 10, 700; la pelle 20, 60 e
25 a Mach 0,9. La usano i cercatori infrarossi che vi sparano: della NATO (gli AIM-9 dei caccia, Chaparral, Stinger,
Redeye) e, dalla 0.84.0, del Patto quando vi prende per un nemico (Strela, Igla, R-13M), con la stessa legge di contrasto
dell'IRST (`ArmiNato::vista_cercatore`; capitoli D3, D4 ed E4). Nessun IRST vi cerca. Per chi
vi guarda a occhio il calore che conta resta la **fiamma del postbruciatore di notte**, un termine del modello visivo
(`A_pb`, §C4.3.2). L'IRST del Prizrak, sul pannello `F9`, è collegato dalla 0.78 e guarda gli altri.

**Che cos'è termico nel gioco**, e non è la firma del Prizrak:
- `ModelloTermico` (`engine/app/termico.hpp`): il bilancio termico del suolo e dei materiali a terra (erba, suolo,
  asfalto, cemento, acqua, corazza, lamiera) per il canale IR della vostra torretta. È del capitolo C6 (il sensore) e del
  capitolo E2 (il bilancio).
- La **temperatura di recupero** della pelle, `T_w = T + 0,85 · V² / (2 · 1004)`, in °C con `V` in m/s
  (`volo_tempo.cpp:122`): la stessa fisica del riscaldamento aerodinamico, usata però solo per il ghiaccio e per il
  vetro appannato (capitolo E2).

**Il modello del dossier 06 §5**, che il gioco non ha. Lo riassumiamo perché è il riferimento da cui vengono le classi
della tabella; i numeri sono del dossier, non del gioco.

- **Intensità radiante** in una banda, W/sr: la somma delle superfici calde più il pennacchio,

      I = Σ ε_i · M_banda(T_i) · A_i / π + I_pennacchio

  con `ε_i` l'emissività, `A_i` l'area proiettata verso chi guarda, `M_banda(T)` l'emittanza del corpo nero nella banda
  (`σ · T⁴` per la frazione di Planck nella banda: 3–5 µm o 8–12 µm).
- **Ugelli**: visti da dietro sono la sorgente più forte senza postbruciatore (ordine di 0,6–1,9 kW/sr in 3–5 µm per
  700–900 K, CALCOLO [B]); visti di fronte sono nascosti e resta il pennacchio. Il Prizrak ha ugelli rotondi con una
  prolunga dorsale che li copre dall'alto e di lato: il settore posteriore resta il punto debole, al radar e all'IR
  (dossier 01 §7.4).
- **Postbruciatore**: il pennacchio domina in ogni aspetto [A].
- **Pelle scaldata dall'aria**: `T_w = T_a · (1 + r · (γ − 1)/2 · M²)`, `r` ≈ 0,85, `γ` = 1,4 [A]. A Mach 0,9 al livello del
  mare la pelle sale da 288 a 328 K: un aereo veloce e basso è luminoso in 8–12 µm anche a motori ridotti, e lo schermo
  degli ugelli non lo cambia.
- **Aria**: `τ(R) = τ_mol(R, w) · exp(−β_aer · R)`, assorbimento di acqua e CO₂ più la foschia (Kruse). Le nubi non si
  attraversano. L'atmosfera conta più della firma: raddoppiare la firma dà pochi chilometri in aria umida.
- **Scoperta** da un IRST o da un cercatore: `E = ΔI · τ(R) / R² ≥ SNR · NEI`, dove `ΔI` è il contrasto col fondo (cielo
  freddo o terreno caldo) e `NEI` l'irradianza equivalente al rumore del sensore. Come per il radar (capitolo C1), il
  prodotto `SNR · NEI` si tara su una portata nota.
- **Proposta per il gioco [B]**: una tabella `I(banda, aspetto, regime, Mach, quota)` calcolata prima, da poche superfici,
  come la tabella della RCS (capitolo C3).

I cercatori IR dei missili, le loro bande e le contromisure sono dei capitoli D3 e D4.

### C4.3.8 Il suono

`VoloProva::mondo_che_si_sente` (`volo_comandi.cpp:219`) calcola, una volta al secondo, quanto sono vicini a voi jet,
elicotteri, colonne e sirene: serve **solo all'audio** di cabina. Nessuno, nel gioco, vi scopre perché vi sente passare.
La visione (§6) prevede che il passaggio basso si senta dagli osservatori a terra: *concept*. Si sente solo il cannone:
dalla 0.79.0 una raffica è udita da batterie e colonne NATO entro `rumore_m` = 4000 m (STIMA; `DifesaAerea::senti_raffica`,
`volo_cannone.cpp:240`), e diventa una prova (capitolo D1, §D1.3.9).

### C4.3.9 La firma infrarossa degli altri aerei, l'IRST e il casco (0.78)

*Nodo 78, regola `sensori_078`. Codice: `engine/app/irst.{hpp,cpp}` (firma, sensore, anello del casco, chi ha il Parol') e
`volo_sensori.cpp` (nel volo). Dati: `data/sensori/firma_ir.toml`, `irst.toml`, `iff_parol.toml`. Fonti: dossier 06 §5, 33 §3.2–§3.4,
02 §2. È un modello di gioco: soglie, campi e tempi dei dossier, non un modello dell'apparato.*

**La firma.** Ogni aereo del mondo (voli del calendario, caccia decollati, E-3 in orbita) ha una **classe**: caccia, attacco lento,
grandi a getto, turboelica, elicotteri, leggeri. Per classe una tabella dà l'intensità in W/sr nella banda del sensore (3–5 µm):

    I = motore(aspetto, regime) + pelle(aspetto) · g(M),      g(M) = ((1 + 0,17·M²)⁴ − 1) / ((1 + 0,17·0,9²)⁴ − 1)

- **aspetto**: l'angolo fra il muso del bersaglio e la linea verso chi guarda; 0° fronte, 90° fianco, 180° coda, in linea retta fra i tre;
- **regime**: 0 ridotto, 1 militare, 2 postbruciatore. Il mondo non ha manette: si ricava dal volo (0,6 in crociera, 1 in salita, 0 in
  discesa; i caccia d'allarme 2 al decollo, 1 verso la traccia, 0,6 in scorta);
- **pelle**: il riscaldamento dell'aria, come corpo nero alla temperatura di parete del dossier 06 §5.1, riferito a Mach 0,9.

Tutti i numeri sono STIMA d'ordine di grandezza, tranne due **tarati**: il caccia a regime militare vale 1000 W/sr in coda e 37 di fronte
a Mach 0,9, perché con la soglia del sensore diano le portate dichiarate dell'OLS-27.

**L'aria.** L'estinzione in 1/km è la somma di tre termini (06 §5.2):

    β = 0,08·exp(−h/3000) + 0,01  +  (3,912/V)·(0,55/4)^q·exp(−h/1500)  +  pioggia

col secondo termine di Kruse (q = 1,6 oltre 50 km di visibilità, 1,3 fra 6 e 50, 0,585·V^⅓ sotto) e la pioggia 0,3 + 0,07·R, fino a
1/km, sotto la base delle nubi. Lungo la linea di vista si prende la media di Simpson su tre punti. I coefficienti molecolari sono STIMA,
dentro gli ordini di grandezza del dossier.

**La scoperta** è per contrasto (06 §5.3): `E = I·exp(−β·R)/R²` contro una soglia `E₀`, fissata dalla portata dichiarata: 50 km in coda
su 1000 W/sr a 5000 m con 30 km di visibilità (β = 0,0255/km, quindi E₀ = 0,112 W/sr/km²). Sotto l'orizzonte il fondo è il terreno
caldo: la soglia sale fino a 2,5 volte quando la linea di vista scende di 3° (STIMA). L'**aggancio** vuole il segnale del 70% della
portata, cioè 1/0,7² = 2,04 volte la soglia; in ВС 1,2 volte tanto. Misurato: coda 50,0 km, fronte 15,0 km; a 500 m con 5 km di
visibilità 20,0 e 9,0 km.

**Che cosa lo ferma**, nell'ordine in cui `Irst::vede` lo controlla: il campo (±60°, −15…+60°), la cellula (il muso copre sotto −12,7°
sull'asse, misurato sul modello dell'aereo con la testa del sensore a x 7,3 m), il terreno (`Radar::linea_di_vista`), una nube sulla
linea (`VoloProva::nube_fra`, la stessa della torretta), il Sole entro 4° dalla linea, il segnale sotto la soglia.

**La scansione.** La finestra (larga, media, stretta) si percorre da sinistra a destra una volta per ciclo; ogni sorgente si guarda
quando la barra le passa sopra. Vista, è una **traccia** (`TracciaIrst`: numero, direzione con l'errore di 5', stato, età; al più dieci).
Chi non si rivede nel giro va in MEMORIA, e dopo 3 s sparisce. **Aggancio**: una direzione e un raggio (il cerchio di ОПТ, l'anello
del casco, la finestra 3° × 3° attorno a una traccia), dopo il suo tempo; si prende la sorgente più vicina alla direzione fra quelle
abbastanza forti. Agganciata, le altre tracce si perdono; la traccia si misura a ogni passo, e il **telemetro laser** dà la distanza
solo fra 300 m e 3 km (±10 m). Oltre i 25°/s rispetto all'aereo, dietro una nube o fuori campo va in MEMORIA; entro 3 s si riprende se è
entro 3° da dov'era, poi «AGGANCIO PERSO».

**I falsi.** A ogni fine giro, col Sole sopra l'orizzonte: una traccia falsa dove sta il Sole, se è dentro la finestra allargata di 8°
e una nube non lo copre; e `⌊λ + u⌋` falsi dalle nubi illuminate, con λ = 1,5 · copertura · (area della finestra / area del campo) e u
dal generatore, ognuno in una direzione estratta e tenuto solo se quella linea incontra davvero una nube entro 60 km. Un falso dura un
giro. Il generatore è `Casuale` col seme della sortita (`seme_sortita_ ^ 0x07801257`): due voli uguali hanno gli stessi falsi. I numeri
sono STIMA: non se ne sono trovati.

**Il casco** (`AnelloCasco`): un azimut e un'elevazione dall'asse dell'aereo. Parte dal centro della vista fissa, il comando di
brandeggio lo sposta di 10° per campo ma non oltre 20°/s, dentro ±60° e −15…+60° e dentro ±24° e ±14° dal centro della vista
(PROPOSTA DI GIOCO). `AGGANCIO` passa la direzione all'IRST in 0,75 s (STIMA). Sul nastro il brandeggio che va al casco usa lo stesso
bit 55 del cursore dell'HUD: a chi va lo dice il modo, che il nastro rifà.

**La lista aria** (`VoloProva::lista_aria`): le tracce dell'IRST e quelle dei quadri militari dell'est, copiate ogni 10 s (le «tracce da
terra» in ricezione, dossier 02 §6.3), senza quella entro 3 km dalla propria posizione. Una traccia di terra entro 3° da una dell'IRST
è la stessa: le dà una distanza stimata e il piano noto. Di una traccia si sa quel che si è guadagnato (`NotaAria`): la risposta al
Parol', la classe riconosciuta (IRST agganciato entro 3 km per 2 s; occhio di giorno entro 200 aperture alari). L'oggetto vero resta
dentro il motore e non arriva né alla pagina né all'HUD.

### C4.3.10 I bengala: una sorgente in più, e una luce in più (0.83)

Dalla 0.83 i bengala sono oggetti del mondo con un'intensità nel tempo in 3–5 µm (2,5 kW/sr medi un PPI-26, 12,5 un MJU-7:
dossier 31 §6.2). Per i cercatori infrarossi pesano con la stessa legge di contrasto delle firme di questo capitolo
(`E = I·τ/R²` contro la soglia del cercatore), e il cercatore guarda il baricentro di ciò che ha nel campo: il modello, le tre
classi e i casi di prova sono nel capitolo **D4, §D4.3.2**. L'IRST agganciato si comporta come un cercatore di classe II.
Per gli occhi il bengala non passa dal modello di Andrews: è una luce, e la regola è una distanza (30 km di notte, 5 km
di giorno per la scia, PROPOSTA DI GIOCO; D4, §D4.3.7). La firma infrarossa del Prizrak contro i cercatori NATO è la classe
`prizrak` di `firma_ir.toml` (0.82): a secco di fianco 140 W/sr più la pelle, e un PPI-26 la supera di molto; col
postbruciatore 3500 W/sr, e non più.

## C4.4 Parametri

Tabelle scritte a mano dal codice della versione 0.72.6 (`engine/app/difesa.hpp`, `difesa.cpp`, `volo_tempo.cpp`,
`volo_prova.cpp`, `caccia.cpp`, `controllore.cpp`, `meteo.cpp`) e da `data/scenari/slice_fulda.toml` e
`data/scenari/meteo.toml`.

### C4.4.1 La vista

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| β, batteria | 50 000 | 1/(sr·s) | `difesa.hpp:416` `vista_beta_` | 07 §5.2 (proposta per il pilota in pattuglia) | [B] STIMA |
| β, batteria in allerta | 140 000 | 1/(sr·s) | `vista_beta_allerta_` | 07 §5.2, piloti allertati `[AND89]` | [A] adattato |
| β, colonna | 50 000 / 3 | 1/(sr·s) | `difesa.cpp:909` | — | STIMA [B] |
| Soglia di contrasto di giorno | 0,02 | — | `difesa.cpp:812` | 07 §5.3 `[688-COD]` | [B] |
| Esponente della soglia | −0,215 | — | `difesa.cpp:812` | 07 §5.3, CALCOLO | [B] |
| Luce sopra cui la soglia non cambia | 400 | lux | `difesa.cpp:812` | 07 §5.3 | [B] |
| Costante della visibilità | 2,996 | — | `difesa.cpp:832` | 07 §5.1 (MOR al 5%) | [A] |
| Area di fronte o di lato | 12 | m² | `vista_frontale_m2_` | 07 §5.2 (caccia di fronte 10 m²) | STIMA [B] |
| Area dalla verticale | 70 | m² | `vista_pianta_m2_` | 07 §4.5 (pianta 60 m²) | STIMA [B] |
| Area del postbruciatore, di notte | 2000 | m² | `vista_postbruciatore_m2_` | 07 §5.3, solo qualitativo | STIMA [B] |
| Area delle luci NAVIG. forti / deboli | 2000 / 500 | m² | `volo_tempo.cpp:161` | 07 §5.3, solo qualitativo | STIMA [B] |
| Area delle luci FORMAZ. | 200 | m² | `volo_tempo.cpp:161` | — | STIMA [B] |
| Area della scia | 300 000 | m² | `volo_tempo.cpp:17` | 07 §4.5 (5 km × 60 m) | [B] |
| Luce minima per vedere la scia | 0,01 | lux | `volo_tempo.cpp:18` | 07 §4.5 | STIMA [B] |
| Bengala illuminante | 1 000 000 | cd | `data/scenari/luce.toml` `[bengala]` | 07 §5.3 (M485) | [M] |
| Notte per gli occhi a terra | Sole < −6 | ° | `volo_prova.cpp:621` | — | scelta di progetto |
| Portata della batteria | 60 | km | `difesa.cpp:823` | — | STIMA |
| Portata della colonna | 30 | km | `difesa.cpp:903` | — | STIMA |
| Altezza degli occhi | 2 | m | `difesa.cpp:822` | — | STIMA |
| Ritmo del controllo | 1 | Hz | `volo_prova.cpp:805`, `:827` | — | scelta di progetto |
| Durata di «vi vede» | 30 | s | `vista_tiene_s_` | — | STIMA |
| Ritardo dell'allerta | 20 (colonne +60) | s | `slice_fulda.toml` `[allerta_esm]`; `difesa.cpp:918–919` | — | STIMA |
| Durata dell'allerta | 180 | s | `slice_fulda.toml` `[allerta_esm]` | — | STIMA |
| Caccia: vista di giorno | 5000 | m | `caccia.cpp:26` | 23 §3.3, §6.8 | STIMA |
| Caccia: di notte, luci accese / spente | 8000 / 400 | m | `caccia.cpp:26` | 23 §6.8 | STIMA |
| Caccia: campo | ±80 | ° | `caccia.cpp:722` | — | STIMA |
| Caccia: la perde oltre / dopo | 1,5 × portata / 20 | — / s | `caccia.cpp:763–765` | — | STIMA |
| Equipaggi: portata con luce o luci / al buio | 1500 / 300 | m | `volo_prova.cpp:3930` | 23 §6.8 | STIMA |
| Equipaggi: P di giorno o NAVIG. forti / FORMAZ. o NAVIG. deboli / buio | 0,7 / 0,5 / 0,1 | — | `volo_prova.cpp:3967` | 23 §6.8 | STIMA |
| Equipaggi: tempo per capire | 5–12 | s | `volo_prova.cpp:3974` | FAA AC 90-48 (23 §6.8) | [A] |
| Equipaggi: virata per evitare | 20 | s | `volo_prova.cpp:3976` | — | STIMA |
| Controllore: chiama i militari | 0,5, dopo 120–600 s | —, s | `controllore.cpp:20–22` | 23 §1.8 | STIMA |
| Rollio d'ala visto entro | 3000 | m | `autenticazione.cpp:49` | dossier 26 | STIMA |

### C4.4.2 Le scie

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Acqua per kg di cherosene, EI | 1,25 | kg/kg | `meteo.cpp:269` | 07 §4.1 `[SCH96]` | [A] |
| Calore specifico dell'aria, c_p | 1004 | J/(kg·K) | `meteo.cpp:269` | 07 §4.1 | [A] |
| Potere calorifico, Q | 43,2 | MJ/kg | `meteo.cpp:269` | 07 §4.1 | [A] |
| Rapporto delle masse molari, ε | 0,622 | — | `meteo.cpp:269` | 07 §4.1 | [A] |
| Coefficienti di Schumann | −46,46; 9,43; 0,72; 0,053 | — | `meteo.cpp:271` | 07 §4.1 `[SCH96]` | [A] |
| Pressione di vapore saturo | Sonntag 1994 | Pa | `meteo.cpp:274–277` | 07 §4.1 `[SON94]` | [A] |
| Rendimento η, a secco | 0,25 | — | `volo_tempo.cpp:91` | 07 §4.2, proposta | [B] |
| Rendimento η, postbruciatore | 0,10 | — | `volo_tempo.cpp:91` | 07 §4.2, proposta | [B] |
| Ritmo del controllo | 1 | Hz | `volo_tempo.cpp:77` | — | scelta di progetto |
| Particella disegnata: durata | 20–30 | s | `effetti.cpp:57` | 16 §7.2 | STIMA |
| Particella disegnata: ogni | 0,25 | s | `volo_tempo.cpp:148` | — | scelta di progetto |
| Scia nel debriefing oltre | 60 | s | `missione.cpp:1248` | — | scelta di progetto |

La temperatura alla quota, da `meteo.cpp:255–257` (versione 0.72.6, scritta a mano), in °C; fra gennaio e luglio pesa
`0,5 + 0,5 · cos(2π · (giorno − 196) / 365)`:

| Quota (km) | 0 | 1,5 | 3,0 | 5,5 | 9,0 | 10,4 | 11,8 |
|---|---|---|---|---|---|---|---|
| Gennaio | −1,0 | −3,7 | −10,9 | −26,5 | −51,2 | −57,2 | −59,6 |
| Luglio | 17,0 | 9,5 | 1,0 | −14,3 | −41,2 | −49,3 | −52,8 |
| Fonte | STIMA [B] | 07 §2.6 `[IGRA2]` [A] | | | | | |

L'umidità in quota dei regimi, da `data/scenari/meteo.toml` (versione 0.72.6, scritta a mano), STIMA [B]:

| Regime | tavola5 | sereno | strato | prefrontale | settore caldo | fronte freddo | postfrontale |
|---|---|---|---|---|---|---|---|
| U a 8–12 km | 0,3 | 0,2 | 0,4 | 0,7 | 0,6 | 0,8 | 0,4 |

### C4.4.3 La firma IR del dossier (i numeri del gioco sono al §C4.3.7 e al §C4.4.4)

| Grandezza | Valore | Unità | Fonte | Conf. |
|---|---|---|---|---|
| Ugelli caldi visti da dietro, 3–5 µm, 700 / 800 / 900 K | 590 / 1130 / 1910 | W/sr | 06 §5.1, CALCOLO con ε 0,9 e 0,5 m² | [B] |
| Pelle a Mach 0,9 al livello del mare | 328 | K | 06 §5.1, CALCOLO | [A] |
| Pelle, 10 m² a 328 K su fondo a 288 K, 8–12 µm | ~240 | W/sr | 06 §5.1, CALCOLO | [B] |
| Fattore di recupero r | 0,85 | — | 06 §5.1 | [A] |
| Estinzione media su 10–20 km al suolo | 0,05–0,15 inverno secco; 0,15–0,3 estate umida | 1/km | 06 §5.2 | STIMA [B] |
| OLS-27 (ОЛС-27), scoperta in coda | 50 | km su 1000 W/sr | 06 §5.3, 02 §2.1 | [B] |
| OLS-27, scoperta di fronte | 15 | km | 02 §2.2 | [M] |

### C4.4.4 La firma degli aerei e l'IRST (0.78)

Da `data/sensori/firma_ir.toml` (W/sr; coda, fianco, fronte; per ognuno ridotto, militare, postbruciatore; poi la pelle a Mach 0,9):

| Classe | Motore in coda | Motore di fianco | Motore di fronte | Pelle | Natura |
|---|---|---|---|---|---|
| caccia | 300 / 980 / 8000 | 90 / 280 / 3500 | 6 / 12 / 700 | 20 / 60 / 25 | STIMA; militare in coda e di fronte TARATI sull'OLS-27 |
| attacco lento (A-10) | 80 / 250 / 250 | 40 / 100 / 100 | 4 / 8 / 8 | 10 / 30 / 10 | STIMA |
| grandi a getto | 600 / 2500 / 2500 | 300 / 900 / 900 | 20 / 60 / 60 | 150 / 500 / 120 | STIMA |
| turboelica | 100 / 350 / 350 | 60 / 200 / 200 | 8 / 20 / 20 | 50 / 150 / 40 | STIMA |
| elicotteri | 40 / 120 / 120 | 30 / 90 / 90 | 5 / 12 / 12 | 3 / 10 / 3 | STIMA |
| leggeri | 3 / 8 / 8 | 3 / 8 / 8 | 1 / 3 / 3 | 1 / 3 / 1 | STIMA |

Da `data/sensori/irst.toml`:

| Grandezza | Valore | Fonte | Conf. |
|---|---|---|---|
| Campo | ±60°, −15…+60° | 33 §3.2, 02 §2.1 | [M]; elevazione [B] |
| Finestre e tempo di ciclo | 120° × 75° in 18 s; 60° × 10° in 1,5 s; 20° × 5° in 1 s | 33 §3.2; tempi dal KOLS (500 gradi quadri al secondo) | [M]; tempi STIMA |
| Portata di scoperta | 50 km in coda, 15 km di fronte | 33 §3.2 | [M] |
| Riferimento della taratura | 1000 W/sr, 5000 m, 30 km di visibilità | — | STIMA |
| Aggancio | 70% della portata, 3° × 3° | 02 §2.2 | [M] |
| Velocità d'inseguimento | 25°/s | 33 §3.2 («> 25°/s») | [M] |
| Memoria | 3 s | 08 §3.3 | STIMA |
| Telemetro laser | 0,3–3 km in aria (0,3–5 km a terra, non usato), 10 m | 33 §3.2 | [M] |
| Precisione d'angolo | 5' | 02 §2.2 | [M] |
| Fondo di terreno | soglia × 2,5 da 0° a −3° | — | STIMA |
| Falsi | 4°, 8°, 1,5 per giro, un giro | 33 §6: non trovati | STIMA |
| Maschera del muso | −12,7° sull'asse, −14,0° a 5,5°, −15° da 11° | misura sul modello (`tools/stile/prizrak_modello.py`) | misura; sensore a x 7,3 m STIMA |
| ВС | 3°, −10…+50°, 1–3 s | 33 §3.3 (DCS) | [B] |
| ОПТ, anello | 2,5°; 0,3 s | 33 §3.3; tempo e anello | [B]; STIMA |
| Casco | ±60°, −15…+60°, 20°/s; passaggio 0,75 s | 33 §3.4; 08 §3.5 | [M]; STIMA |

## C4.5 Cosa si sente in gioco

**Quanto vi vedono le batterie.** Un esempio svolto a mano con le formule del §C4.3.2 (script nella scratchpad, non è
una prova automatica): Prizrak 300 m sopra gli occhi di una batteria non in allerta, visibilità 45 km, senza scia né
luci, un minuto alla stessa distanza orizzontale.

| Distanza | Giorno (≥ 400 lux) | Fine del crepuscolo civile (3,4 lux) | Luna piena (0,22 lux) | Buio, stelle (0,0002 lux) |
|---|---|---|---|---|
| 1 km | 1,00 | 1,00 | 1,00 | 0,97 |
| 2 km | 1,00 | 0,99 | 0,94 | 0,47 |
| 3 km | 0,99 | 0,84 | 0,64 | 0,20 |
| 5 km | 0,75 | 0,39 | 0,24 | 0,06 |
| 8 km | 0,33 | 0,13 | 0,08 | 0,02 |

Una batteria in allerta guarda 2,8 volte meglio. Sopra di lei, guardando dal basso, sembrate sei volte più grandi che di
lato. Lezioni:

- **Il rilievo vi nasconde meglio della notte.** Nessun avvistamento passa attraverso una collina o una nube.
- **La notte toglie molto, non tutto.** Al buio una batteria a un chilometro vi vede quasi sempre in un minuto.
- **Le luci si pagano care.** Di notte, con le NAVIG. forti o col postbruciatore, a 10 km una batteria vi vede col 75% in
  un minuto, a 20 km col 16%; con le sole FORMAZ., a 5 km col 55%. Spente, di notte, nessuno vi vede da lontano.
- **I bengala lavorano contro di voi.** Tre lux sotto un bengala valgono quanto il crepuscolo.

**La scia è il guaio peggiore.** Con 300 000 m² basta poca luce: di giorno, con 45 km di visibilità, una batteria vi vede
in un minuto a 60 km col 99%; con 30 km di visibilità, a 60 km col 46%, a 40 km sempre. Il rimedio è uscire dallo strato,
quasi sempre **scendendo**. Ridurre la spinta non serve; il postbruciatore alza la base dello strato di 300–500 m, ma di
notte la fiamma si vede. Dove sta lo strato secondo il codice, per l'umidità del regime (svolto a mano con le formule del
§C4.3.6, quota più bassa in cui si forma la scia, η = 0,25):

| Mese | U 0,2 | U 0,3 | U 0,4 | U 0,6 | U 0,7 | U 0,8 |
|---|---|---|---|---|---|---|
| Gennaio (giorno 15) | 8650 m | 8600 | 8500 | 8300 | 8150 | 8000 |
| Aprile (105) | 9850 | 9750 | 9600 | 9300 | 9100 | 8900 |
| Luglio (196) | mai | mai | 11 500 | 10 400 | 10 250 | 10 050 |
| 17 ottobre (290) | 9800 | 9700 | 9550 | 9250 | 9000 | 8850 |

Sotto gli 8 km, in tutti i mesi e in tutti i regimi, la scia non si forma. Voi non la vedete dalla cabina: ve lo dice il
debriefing.

**Una sera senza Luna.** Al crepuscolo la scia conta finché il Sole non scende sotto circa −11,8° (lì la luce al suolo
passa sotto 0,01 lux); con la Luna, quasi sempre. Un quarto di Luna a 30° dà 0,0097 lux più 0,0002 delle stelle: sotto la
soglia, e la scia non conta (svolto a mano, dossier 07 §9.5 caso 9).

**I caccia.** Di giorno vi trovano a 5 km, se il quadro li porta lì e guardano dalla vostra parte; di notte a luci spente
solo a 400 m, e a 8 km se le tenete accese. Dalla 0.84.1 un caccia col contatto radar vi trova anche spenti: vi si mette in coda
e vi vede nel fascio d'un faro, entro 900 m (capitolo E4, §E4.11.5). Ma i vostri gesti, di notte, si leggono solo dalle luci accese.

**Gli aerei di linea.** Non passate davanti a un aereo di linea di giorno: sette volte su dieci vi vede entro 1500 m,
scansa e lo dice; un controllore su due chiama i militari. Di notte, a luci spente, solo entro 300 m e una volta su dieci.

## C4.6 Limiti noti

**Discordanze fra codice e dossier** (vale il codice):

- **β delle batterie.** Il dossier 07 §5.2 propone β = 50 000 per un *pilota da caccia in pattuglia* senza indicazioni; il
  codice lo usa per i serventi a terra (`difesa.hpp:416`).
- **Il contrasto proprio.** Il dossier 07 §5.2–§5.3 moltiplica β per `|C| / 0,5` e dice che lo sfondo conta più della luce
  (sagoma sul cielo del crepuscolo, neve sotto la Luna, bosco scuro). Il codice non ha né il colore del Prizrak né lo
  sfondo: il contrasto è sempre quello medio.
- **La foschia in quota.** Il dossier 07 §5.1 propone un'estinzione che cala con la quota (`β(z) = β₀ · exp(−z/H_a)`,
  `H_a` ≈ 1–1,5 km): sopra lo strato limite si vede oltre 100 km. Il codice usa la visibilità al suolo su tutto il percorso,
  e quindi vede peggio di quanto dovrebbe i bersagli alti, la scia per prima.
- **La scia, quanto lontano.** Il dossier 07 §4.5 la vede da 80 km (P 0,99 con 100 km di visibilità) e oltre; il codice
  taglia a 60 km per le batterie e a 30 per le colonne.
- **La scia, quanto dura.** Il dossier 07 §4.4 distingue la scia breve (secondi, aria sotto la saturazione sul ghiaccio)
  dalla persistente (ore, quando `U ≥ e_I/e_L`, circa 0,61 a −50 °C). Il codice non ha persistenza: l'area da 300 000 m²
  c'è tutta dal primo secondo e sparisce appena uscite dallo strato; la scia disegnata dura 20–30 s. Una scia persistente
  che resta nel cielo e racconta la rotta dopo il passaggio non c'è.
- **La scia, quando non si vede.** Il dossier 07 §4.5: male contro un velo di cirrostrati o guardando verso il Sole. Il
  codice la vede sempre, se c'è luce.
- **La temperatura in quota** è un coseno fra gennaio e luglio, quindi aprile e ottobre sono quasi uguali. Il dossier 07
  §4.6 dà a Meiningen una base mediana dello strato di 8800 m in aprile e 10 100 m in ottobre (U 0,4, η 0,27); il codice dà
  circa 9600 e 9550 m (U 0,4, η 0,25). Il meteo in quota è del capitolo E2.
- **Luci e fiamma.** Il commento nel codice e il dossier 07 §5.3 dicono che le luci e la fiamma «non chiedono contrasto»;
  la formula però le fa passare dalla stessa soglia `C_s(E)`, che di notte le riduce fino a 22 volte (`difesa.cpp:828–831`).
  Il dossier dice che la fiamma si vede «a decine di km»: col codice, di notte, a 10 km si vede col 75% in un minuto, a 20 km
  col 16%.
- **Gli equipaggi in volo.** Il dossier 23 §6.8 dà le probabilità di Andrews per distanza e luce (di giorno, non allertati:
  0,96 a 1 km, 0,76 a 2 km, 0,34 a 5 km). Il codice ha due portate fisse (1500 e 300 m) e un solo tiro con 0,7, 0,5 o 0,1
  (STIMA). Per la notte il dossier non ha dati [B].
- **I caccia** hanno soglie fisse e niente probabilità; il dossier 07 §5.2 avrebbe per un pilota allertato, di fronte, con
  30 km di visibilità, una distanza al 50% di 3,1 km di giorno e 1,0 km con la Luna piena.
- **La firma IR.** Il modello del dossier 06 §5 (superfici, pennacchio, trasmittanza) non ha codice: le firme del gioco
  sono tabelle per classe (§C4.3.9), e quella del Prizrak è una classe in più dalla 0.82.0 (§C4.3.7). L'IRST sul modello
  dell'OLS-27 c'è dalla 0.78.0 (§C4.3.9); l'avvisatore di lancio dalla 0.83.0 (capitolo D4, §D4.3.5).

**Altri limiti:**

- **Due notti.** Gli occhi a terra usano `Sole < −6°`; caccia ed equipaggi in volo `Sole ≤ 0°`. Fra il tramonto e la
  fine del crepuscolo civile i caccia vi vedono già «di notte», le batterie non ancora.
- **I bengala** contano per le batterie, non per le colonne. Il contributo sul Prizrak è `I / d²`, senza l'angolo.
- **Le colonne** che vi vedono non compaiono nel debriefing come avvistamento: si vede solo l'allerta.
- **I caccia** guardano con la visibilità del regime ma attraverso le nubi (anche nel volume 1, capitolo 11, §11.13).
- **Il postbruciatore** conta dal momento in cui lo comandate (`volo_.postbruciatore`), non da quando il motore lo accende,
  sia per la fiamma vista sia per il rendimento della scia.
- **Il Sole** è calcolato nel punto di partenza della missione e al suolo: la scia in quota, illuminata dopo il tramonto
  al suolo (dossier 07 §4.5), è coperta solo in parte dalla soglia di 0,01 lux.
- **Niente abbagliamento** per chi guarda verso il Sole (dossier 07 §5.3), niente visori notturni per il nemico (§5.4),
  niente adattamento al buio di chi guarda. Il vostro adattamento al buio (volume 1, capitolo 11, §11.8) è solo disegno.
- **Il suono** non scopre nessuno, salvo la raffica del cannone (§C4.3.8).

## C4.7 Casi di prova

| Prova | File, `TEST_CASE` | Che cosa controlla |
|---|---|---|
| Firma IR | `prove_sensori.cpp`, «sensori: la firma infrarossa per classe, aspetto, regime e velocità, dai dati» | 1000, 340 e 37 W/sr del caccia; regime, velocità, classi |
| Portata dell'IRST | `prove_sensori.cpp`, «sensori: la portata dell'IRST in coda e di fronte è quella dell'OLS-27…» e «sensori: l'IRST vede in coda fino a 50 km…» | 50,0 e 15,0 km con l'aria limpida; 20,0 e 9,0 km con l'aria fosca; pioggia, nube, Sole, terreno, muso, campo |
| Scansione, aggancio, laser | `prove_sensori.cpp`, «sensori: la scansione fa le tracce…» | due tracce nella finestra media, tre nella larga; 2000 m ±10; niente distanza a 5 km e sotto i 300 m |
| Velocità e memoria | `prove_sensori.cpp`, «sensori: oltre i 25°/s l'IRST non tiene…» | 20°/s tiene, 30°/s memoria e poi perso a 3 s; una nube di 2 s si supera |
| Falsi bersagli | `prove_sensori.cpp`, «sensori: il Sole nel campo e le nubi illuminate danno falsi bersagli, dal seme…» | il Sole davanti, le nubi (3 in 100 giri della finestra media), stesso seme stessi falsi, un falso non si aggancia |
| Casco | `prove_sensori.cpp`, «sensori: l'anello del casco sta nei limiti veri…» e «sensori: ШЛЕМ…» | ±60°, −15…+60°, 20°/s; il passaggio in 0,75 s; le viste |
| Vista delle batterie | `prove_missione.cpp`, «vista, nodo 36: di giorno da vicino si è visti, di notte senza Luna no, e un bengala cambia le cose» | 4 casi, sotto |
| Scie | `prove_missione.cpp`, «meteo: scie, foschia e pioggia secondo le tabelle dei dossier» | soglie a 9160 m, sotto |
| Luci viste dalle colonne | `prove_missione.cpp`, «manopole: UV, navigazione e formazione girano, e le luci di notte si vedono» | 8 km, sotto |
| Luci viste dagli equipaggi | `prove_voli_vivi.cpp`, «voli vivi: di notte le luci di navigazione forti ti fanno vedere come di giorno; spente quasi mai (0.72.6)» | sei incontri di notte, alle 21:00, 21:30, 22:00, 22:30, 23:00 e 02:00, a 6 km davanti a un volo: con le NAVIG. forti i rapporti al controllore sono più di quelli a luci spente, e almeno uno |
| Equipaggi di giorno | `prove_voli_vivi.cpp`, «voli vivi: in volo. Di giorno, chi ti vede arrivare scansa e lo dice alla radio» | dieci incontri: qualcuno vi vede, **tutti** quelli che vi vedono virano, qualcuno lo dice alla radio |
| Chi vi vede scansa | `prove_voli_vivi.cpp`, «voli vivi: chi ti vede scansa, poi torna sul piano» | la virata di 20 s e il ritorno sul piano |
| Caccia di giorno | `prove_militari.cpp`, «militari: lo scramble NATO: Alpha, 5 minuti, decollo a coppie, in zona in 22–30 minuti (§3.10)» | in vista fra 15 e 30 minuti, la chiamata «TALLY», mai un colpo |
| Caccia di notte | `prove_militari.cpp`, «militari: un eco falso: si decolla, si arriva, non c'è niente, si torna. Di notte a luci spente non ti vede da lontano» | dietro un eco falso nessuno «in vista»; di notte, se vi vede, il fatto scrive la distanza |
| Rollio d'ala | `prove_autenticazione.cpp`, «autenticazione: il rollio d'ala: tre inversioni in 20 s, col caccia vicino; di notte con le luci» | a 10 km niente; tre inversioni oltre 15° a 2 km sì; di notte senza luci no |

**Vista, nodo 36.** Una batteria di `slice_fulda.toml`, visibilità 30 km, al massimo 120 s, β = 50 000. Svolto a mano con
le formule del §C4.3.2:

| Caso | r | A | λ | P in 120 s | La prova vuole |
|---|---|---|---|---|---|
| giorno, 46 000 lux, 1500 m di lato e 500 m sopra | 1581 m | 33,4 m² | 0,57/s | 1,00 | visto in meno di 60 s |
| buio, 0,0002 lux, 3000 m e 800 m sopra | 3104 m | 29,6 m² | 0,0050/s | 0,45 | non visto in 120 s |
| lo stesso col postbruciatore | 3104 m | 2029,6 m² | 0,34/s | 1,00 | visto in 120 s |
| sotto un bengala, 3 lux | 3104 m | 29,6 m² | 0,039/s | 0,99 | visto prima che al buio |

Al buio il modello dà il 45%: la prova passa per la soglia che estrae il suo seme, e un altro seme potrebbe darle torto
(§C4.6 e note).

**Scie.** A 9160 m l'atmosfera standard dà `p` = 30 018 Pa. Con η = 0,25: `G` = 1,869 Pa/K, `T_LM` = −40,58 °C,
`T_LC(U = 0)` = −50,17 °C. Con η = 0,10: `G` = 1,558 Pa/K, `T_LC(U = 0)` = −51,91 °C (svolto a mano, stesso codice in
Python). Il dossier 07 §9.5, caso 4: −40,58 °C per `G` = 1,868 Pa/K. La prova controlla:

| T (°C) | U | η | Scia |
|---|---|---|---|
| −51,0 | 0 | 0,25 | sì |
| −49,0 | 0 | 0,25 | no |
| −42,0 | 1 | 0,25 | sì |
| −39,0 | 1 | 0,25 | no |
| −50,5 | 0 | 0,25 | sì |
| −50,5 | 0 | 0,10 | no (il postbruciatore la rende meno probabile) |

Il dossier 07 §4.3 (300 hPa, η = 0,25): −50,2 °C in aria secca, −40,5 in aria satura.

**Luci viste da una colonna.** Una colonna a 8 km dal Prizrak, 0,001 lux, visibilità 45 km, notte, 300 s. Svolto a mano:
`C_s` = 0,32, β della colonna 1040. Senza luci, con 12–70 m², `λ` ≈ 1,1·10⁻⁴–6,7·10⁻⁴/s e P in 300 s del 3–18%: la prova
vuole «non vista». Con 2000 m² di luci, `λ` ≈ 0,019/s e P ≈ 99,7%: la prova vuole «vista».

## C4.8 Fonti

- **Dossier 07**: §4.1–§4.3 (Schmidt-Appleman, rendimento, soglie), §4.4 (persistenza), §4.5 (visibilità della scia),
  §4.6–§4.7 (climatologia, come si evitava), §5.1–§5.3 (visibilità, Andrews, luce), §5.4 (visori), §7.3 (IR e meteo),
  §8.2–§8.3 (luce di Sole e Luna), §9.5 (casi di prova 4, 6–10).
- **Dossier 06**: §5.1 (firma IR), §5.2 (trasmittanza), §5.3 (portata di un IRST o di un cercatore).
- **Dossier 01** §7.4 (motori e ugelli del Prizrak); **dossier 02** §2 (IRST sovietici, OLS-27); **dossier 23** §1.8, §3.3,
  §6.8, §6.10, §6.11 (controllori, caccia, see-and-avoid, turbolenza di scia); **dossier 16** §7.2 (scia disegnata).
- **Visione** (`docs/00_VISIONE.md`) §6 e §7.1; **piano armi** (`docs/07_progetto_armi_e_balistica.md`) §3–§4.
- **Codice**: `engine/app/difesa.hpp`, `difesa.cpp` (`osserva`, `osserva_colonne`); `volo_prova.cpp` (`aggiorna_cielo`,
  `passo_notte`, `cielo_incontri`); `volo_tempo.cpp` (`passo_tempo`); `meteo.cpp` (`temperatura_aria`,
  `scia_si_forma`); `caccia.cpp`; `controllore.cpp`; `autenticazione.cpp`; `sole.hpp`; `termico.hpp`; `missione.cpp`;
  `regole.hpp`; `engine/grafica/src/effetti.cpp`.
- **README del motore** (`engine/README.md`): «Il tempo e gli occhi» (nodo 36), «Vento, celle, ghiaccio, scie e radar
  meteo» (nodo 39), «Colonne che guardano» (nodo 40), «Fasi, imprevisti, separazioni, urto e scia» (nodo 51), «I militari in
  pace e chi si alza» (nodo 53), «I difetti trovati rileggendo il manuale» (correzione 0.72.6).
- **Altri capitoli**: A2 (Sole e Luna), C1 (equazione radar), C2 (linea di vista), C3 (RCS), C6 (torretta e canale IR),
  D3 e D4 (missili IR e contromisure), E2 (meteo e termico), E4 (difesa aerea e allerta).
