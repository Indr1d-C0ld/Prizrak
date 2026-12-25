# B2 — Motori, carburante, baricentro

*Volume 2, riferimento tecnico. Versione del gioco 0.72.6, 8/11/2026; masse e baricentro del carico (§B2.3.7–B2.3.9) alla 0.75.0; il riempimento dei serbatoi per il rifornimento in volo (§B2.3.10) alla 0.90.0, e il travaso dal cestello che lo chiama alla 0.90.1; riletto alla 0.104.0 (15/12/2026). Fonti: dossier 09 §4–5,
29 §13, 21 §10.2; codice in `engine/nucleo/src/volo.cpp`, `engine/app/sistemi.cpp`, `engine/app/volo_comandi.cpp`, `engine/app/carico.cpp`,
`engine/app/volo_prova.cpp`; dati in `data/aerei/prizrak/aereo.toml`, `baie.toml` e `data/danni/prizrak.toml`. Nel volume 1: capitolo 3, §3.6 e §3.9; capitolo 2, §2.4.*

## B2.1 Cosa simula

I due motori del Prizrak, «izdeliye 99S» (изделие 99С, «prodotto 99S»), derivati sulla carta dall'AL-31F del Su-27.
Ognuno ha i suoi giri, il suo postbruciatore, la sua spinta e il suo stato: acceso, spento in autorotazione, grippato.
La spinta cambia con quota e Mach, il consumo con regime, quota e Mach. Il carburante sta in cinque serbatoi; la massa e
le inerzie seguono quel che resta a bordo, e il baricentro si sposta quando il carburante non si consuma in proporzione.

## B2.2 Stato

| Parte | Stato | Da quando |
|---|---|---|
| Spinta con lapse, dinamica dei giri, postbruciatore, consumi di Mattingly, massa e inerzie col carburante | *nel gioco* | nodo 3, 0.3.0 (3/11/2026) |
| Due motori indipendenti: autorotazione, imbardata da spinta diversa, riaccensione | *nel gioco* | nodo 10, 0.10.0 (4/11/2026) |
| Serbatoi T0–T3 e ali, perdite e isolamento (ISOL) | *nel gioco* | nodo 10, 0.10.0 |
| Pompe P1–P4 dei serbatoi | *nel gioco* | nodo 44, 0.44.0 |
| Carburante chiuso che pesa (`Aereo::chiudi_carburante`), capacità corrette | *nel gioco* | nodo 58, 0.58.0 |
| Motori e serbatoi a stadi: olio, grippaggio, pompaggio, ingestione, `dx_baricentro` | *nel gioco* | 0.58.1 |
| Sequenza dei serbatoi AUT/MAN (leva SEQ.), spia BARIC. collegata | *nel gioco* | 0.72.4 |
| Riempimento dei serbatoi alla stessa frazione col tetto (`rifornisci`), e il difetto del carburante che sale chiuso (§B2.3.10) | *nel gioco*; dalla 0.90.1 lo chiama il travaso dal cestello (regola `rifornimento_0901`) | nodo 90, 0.90.0, regola `rifornimento_090` |
| Temperatura davanti alla turbina, sovraregime, pompaggio di un motore sano, serbatoio-accumulatore a g negativi | *concept* (dossier 09 §4.2): non c'è | — |

I colpi che danneggiano motori e serbatoi, cioè quanti, dove e con che probabilità, sono del capitolo E1. Qui c'è
solo come funziona un motore o un serbatoio già danneggiato.

**Regole per i nastri vecchi** (`RegoleVolo` in `engine/app/regole.hpp`):
- `motori_stadi`: spenta per i nastri di prima della 0.58.1 (`engine/app/scena_replay.cpp:93`). Spenta, un colpo al
  motore lo limita all'80% dei giri, il secondo lo grippa; niente olio, pompaggi, ariete, fuoco ai serbatoi. Si può
  spegnere anche dalle opzioni («MOTORI E SERBATOI A STADI»), e il debriefing lo scrive.
- `comandi_cabina`: spenta per i nastri di prima della 0.72.4 (`scena_replay.cpp:97`). Spenta, la leva SEQ. si muove
  ma non fa niente («SEQUENZA: NON COLLEGATO»).
- `spinta` e `consumo` (opzioni, scheda VOLO): moltiplicano spinta e consumo veri, da 0,1 a 3 e da 0 a 5. Di serie 1.

## B2.3 Il modello

### B2.3.1 La spinta

Per ogni motore, in `Aereo::aggiorna_motore` (`volo.cpp:610`):

    F_secco = F0_secco · L_s(h, M)                    spinta al massimale, kgf
    F_pieno = F0_pb · L_p(h, M)                       spinta a postbruciatore pieno, kgf
    x = m + (1 − m) · n                                spinta relativa a secco
    F = [F_secco·x + (F_pieno − F_secco·x) · b] · k_ghiaccio · k_regola · g0      in N

- F0_secco = 7600 kgf e F0_pb = 12 500 kgf: le spinte al banco (`[motore]` di `aereo.toml`).
- L_s, L_p: la **lapse**, cioè quanto resta della spinta al banco a quella quota h (km) e a quel Mach M. Tabelle
  bilineari, bloccate agli estremi (`Tabella2D`, `volo.cpp:94`). La quota è `s_.z / 1000`, la quota vera: il gioco ha
  solo l'atmosfera ISA, quindi coincide con la quota di densità del dossier.
- m = 0,045: la spinta al minimo, frazione del massimale.
- n: i **giri** del motore, da 0 (minimo) a 1 (massimale). Non sono i giri veri dell'albero: sono la frazione fra
  minimo e massimale, ed è questo che segnano il contagiri del pannello e la percentuale dell'HUD.
- b: la frazione di postbruciatore, da 0 a 1 (§B2.3.2).
- k_ghiaccio = max(1 − 0,012·mm di ghiaccio, 0,85) (`volo_tempo.cpp:134`, capitolo E2); k_regola, la regola
  `spinta`.
- Senza carburante la spinta è zero e i giri scendono al minimo.

**Dove viene la tabella.** La forma è quella delle tabelle MilThrust e AugThrust del motore F100 del progetto JSBSim
(file `engine/F100-PW-229.xml`, licenza LGPL 2.1), riscalata sulle spinte al banco dell'AL-31F: il rapporto
postbruciatore/secco dell'F100, 1,58, è quasi quello dell'AL-31F, 1,61 (dossier 09 §4.2). Dentro c'è già la perdita
della presa a S fissa (dossier 09 §4.3): recupero di pressione 0,95 in subsonico, 0,94 a M 1,4, 0,90 a M 1,7, 0,80 a
M 2,0, con spinta × (1 − 1,2·(1 − recupero)). Per questo al suolo fermo la lapse vale 0,94 e non 1. Lo script
`tools/volo/lapse_f100.py` stampa la tabella; alla 0.72.6 la sua uscita coincide cifra per cifra con `aereo.toml`.

### B2.3.2 I giri e il postbruciatore

Il comando dei giri è la manetta (0 minimo, 1 massimale); col postbruciatore inserito è 1, qualunque sia la manetta.
I giri lo inseguono con un primo ordine (`volo.cpp:628`):

    n ← n + (n_cmd − n) · (1 − e^(−Δt/τ))
    τ = (T_mm / 3) · (1 + max(h, 0) / 11 000 m)      in accelerazione
    τ' = τ / 1,5                                       in decelerazione

- T_mm = 4 s, `tempo_minimo_massimale_s`. Dopo 3τ si è al 95%: minimo → massimale in 4,0 s al suolo, 5,8 s a 5 km,
  8,0 s a 11 km. Si torna giù una volta e mezza più in fretta.
- Il comando non supera `n2_max`, che è 1 da sano e 0,8 con un motore danneggiato (capitolo E1).

**Il postbruciatore** (`volo.cpp:637–643`): si accende solo se il motore è acceso, c'è carburante e i giri superano
0,97. Da lì aspetta il ritardo t_r = 1,2 s, poi b sale linearmente fino a 1 in t_s = 1,0 s. Spento, b torna a 0 in
0,5 s. Con un motore danneggiato a 0,8 il postbruciatore non arriva mai.

### B2.3.3 Il consumo

La forma di Mattingly per i turbofan misti a basso rapporto di diluizione, riscalata sull'AL-31F (dossier 09 §4.2), in
`volo.cpp:655–659`:

    θ = (T / 288,15) · (1 + 0,2·M²)
    TSFC_secco = c_s · (0,9 + 0,30·M)/0,9 · √θ · f(x)
    TSFC_pb    = c_p · (1,6 + 0,27·M)/1,6 · √θ
    f(x) = 0,893 + 1,19·(x − 0,7)²   per x > 0,7
    f(x) = 0,893 + 0,8·(0,7 − x)²    per x ≤ 0,7
    portata (kg/h) = F_secco·x · TSFC_secco · (1 − b) + F_kgf · TSFC_pb · b

- **TSFC**: consumo specifico di spinta, in kg di carburante all'ora per kgf di spinta.
- T: temperatura dell'aria (K) alla quota; c_s = 0,75 e c_p = 1,92: i consumi al banco dell'AL-31F.
- f vale 1 al massimale e 0,893 al 70%, cioè 0,67/0,75: il minimo di crociera dell'AL-31F.
- F_kgf è la spinta del motore in quel momento, postbruciatore compreso.

Il carburante dell'aereo cala della portata dei due motori per il passo, per la regola `consumo` (`volo.cpp:664`). Un
motore spento non consuma.

### B2.3.4 Due motori

Da sani i due motori hanno lo stesso comando e sono identici: il volo è quello di un motore moltiplicato per due. Ognuno
però ha il suo stato (`Aereo::Motore`, `volo.hpp:285`).

- **Spinta diversa, imbardata.** Il momento d'imbardata dei motori è Σ ±1,1 m · F_i, il sinistro a +1,1 m
  (`volo.cpp:662`). Lo compensa lo smorzatore d'imbardata del comando di volo (capitolo B3).
- **Spento.** I giri cadono verso l'autorotazione, 0,15 + 0,10·min(q/40 kPa, 1), con τ = 3 s. La spinta diventa una
  resistenza: F = −q · 0,4 m² (q, la pressione dinamica ½ρV², in Pa).
- **Grippato.** I giri vanno a 0 e la resistenza raddoppia: F = −q · 0,8 m². Non si riaccende più.
- **Riaccensione** (`SistemiAereo::interruttore_motore`, `sistemi.cpp:459`): si chiede col tasto MOT1 o MOT2, o AVVIO
  con la pompa d'accensione. Si può solo sopra 97 m/s (350 km/h), sotto 10 000 m, senza fuoco, con carburante. Dopo
  15 s riesce con probabilità 0,8, estratta dal contatore deterministico dei sistemi.

### B2.3.5 Olio, pompaggio, ingestione

Il modello di funzionamento di un motore danneggiato, in `SistemiAereo::passo` (`sistemi.cpp:390–427`). Vale solo con
la regola `motori_stadi` accesa.

**L'olio.** Il livello o va da 1 a 0. Un colpo all'olio lo fa calare di 1/180 s⁻¹ per un fattore fra 0,5 e 2: vuoto
fra 90 e 360 s. La bassa pressione comincia sotto o = 0,25, oppure a g negativi anche con l'olio pieno.

    t_secco cresce finché manca l'olio, cala altrimenti
    oltre t_lim:  H ← H + (1/120 s⁻¹) · n_c² · Δt,  con n_c = clamp(n, 0,2, 1)
    grippa quando H ≥ −ln u

- t_lim = 30 s con l'olio basso; 10 s a g negativi con l'olio pieno.
- u: un numero fisso per motore, fra 0 e 1, dal seme (`hash01`). Con u = 0,5 serve H = 0,69: 83 s a giri pieni, molto
  di più al minimo, perché il tasso va col quadrato dei giri.
- In vibrazione: 0,02 + 0,08·min(H, 1) g sul sedile.

**Il pompaggio.** Il flusso nel compressore si rovescia per un attimo e la spinta crolla. Nel gioco succede solo a un
compressore colpito o che ha ingoiato qualcosa:

    H_p ← H_p + (1/25 s⁻¹) · n · (1 + max(α, 0)/10°) · Δt
    pompaggio quando H_p ≥ −ln u_k     (u_k nuovo a ogni pompaggio)

Il pompaggio dura 1,5 s: la spinta del motore va al 20% (`Aereo::motore_pompaggio`, `volo.cpp:650–653`) e il sedile
vibra di 0,12 g. Dal terzo in poi, a ognuno il 40% di probabilità che il motore si spenga. A giri pieni e α = 5° ce
n'è uno ogni 17 s circa, in media.

**L'ingestione** (`SistemiAereo::ingerisci`). Un pezzo dell'aereo che si stacca finisce in una presa una volta su
quattro (`volo_comandi.cpp:390–395`); il carburante di T1 o T2 squarciato dall'ariete idraulico, nel 25% dei casi. Il
motore si comporta come col compressore colpito.

### B2.3.6 I serbatoi

Cinque serbatoi, in `SistemiAereo` (`sistemi.cpp:16`): T0 800 kg, T1 2300, T2 2400, T3 2000, ali 1800. A ogni
partenza si riempiono tutti nella stessa proporzione, carburante/9300 (`SistemiAereo::azzera`). Il carburante che
conta per i motori resta un numero solo, in `Aereo`; i serbatoi lo seguono a ogni passo (`SistemiAereo::passo`,
`sistemi.cpp:333–358`):

    bruciato = Σ (serbatoi aperti) − carburante dell'aereo

- **AUT** (di serie): il sequenziatore prende da tutti i serbatoi aperti in proporzione a quel che contengono.
- **MAN** (`SistemiAereo::sequenza_manuale`): il sequenziatore è escluso. Si vuota un serbatoio aperto alla volta,
  nell'ordine T0, T1, T2, T3, ali. L'ordine è PROPOSTA DI GIOCO.
- **Se il bruciato viene negativo** (il carburante dell'aereo è salito): fino alla 0.89.1 la stessa formula gonfiava i serbatoi;
  dalla 0.90.0, a regola `rifornimento_090` accesa, si riempiono come nel §B2.3.10.

La leva SEQUENZA del pannello CARBURANTE (`F7`) e il selettore SEQUENZA delle pompe (`F8`) sono lo stesso comando (`volo_comandi.cpp:570`).

**Pompe e isolamento.** Le pompe P1–P4 sono di T0–T3; le ali non ne hanno una. Una pompa spenta chiude il serbatoio:
il suo carburante esce dal conto dei motori ma resta a bordo come **zavorra**, che pesa e non si brucia
(`Aereo::chiudi_carburante`, `volo.hpp:246`). Riaccesa, il carburante torna, a meno che quel serbatoio perda. ISOL, sulla
pagina STAT, chiude allo stesso modo tutti i serbatoi che perdono.

**Le perdite.** Un serbatoio forato perde a portata costante finché ha carburante o finché lo si isola; la perdita va
tolta sia dal serbatoio sia dall'aereo. Con `motori_stadi` un foro piccolo si richiude da solo in 15 s nel 60% dei casi
(gomma autosigillante); fori, ariete e fuoco sono del capitolo E1.

**Lo scarico** (`VoloProva::scarico_passo`, tasto `'`): 10 kg/s, cioè 600 kg al minuto, tolti dal carburante dell'aereo
e ripartiti come il consumo. Si ferma da solo a 800 kg e non si apre col postbruciatore (dossier 24 §P5).

### B2.3.7 Massa e inerzie

A ogni sotto-passo (`Aereo::aggiorna_masse`, `volo.cpp`):

    m = m_vuoto + m_pilota + m_carico + carburante + zavorra − massa persa
    Ixx, Iyy, Izz, Ixz = interpolazione lineare in m, fra 17 500, 21 650 e 26 300 kg

- Fino alla 0.74, e per i nastri di prima (regola `carico_075` spenta), m_carico = 1391 kg fisso: la configurazione di prova
  (2 KAB-500L, 2 R-73, 150 colpi), che non cala nemmeno quando le bombe partono.
- **Dalla 0.75** m_carico è il carico vero (§B2.3.9), che cala a ogni arma che parte e col serbatoio di baia che si vuota. Le
  tabelle d'inerzia sono quelle dell'aereo col **carico di riferimento** (il consigliato pieno: 2 KAB-500L, 2 R-73 coi trapezi,
  150 cartucce, 1470,8 kg; dossier 09 §7.1). Si leggono alla massa che l'aereo avrebbe con quello, e il carico diverso vi
  aggiunge le sue differenze come masse puntiformi nelle baie:

      I = I_tabella(m − m_carico + m_riferimento) + Σ_carico m·r² − Σ_riferimento m·r²

  con r la distanza dal baricentro di progetto: per Ixx y² + z², per Iyy x² + z², per Izz x² + y², per Ixz x·z.
- La «massa persa» (`ContributoAero::dm`) è quella dei pezzi di struttura che se ne vanno (capitolo E1).
- Fuori dall'intervallo le inerzie restano quelle dell'estremo: sotto i 17 500 kg, cioè con meno di 709 kg a bordo,
  restano quelle dei 17 500.

Con 7000 kg, il pieno della partenza dalla Sosna, la massa è 23 791 kg; con 4650 kg, quello di «Porta aperta», 21 441
kg; col pieno di 9300 kg, 26 091 kg.

### B2.3.8 Il baricentro

Il baricentro di riferimento è fisso a 12,28 m dal muso (`baricentro_x_m` in `configurazione.toml`, dentro il 28,4–33,4%
di c̄ del dossier 09 §5.3). Finché il carburante si prende in proporzione, non si muove. Si sposta quando i serbatoi non
sono più nelle proporzioni del pieno (`SistemiAereo::dx_baricentro`, `sistemi.cpp:202`):

    dx = [Σ s_i·b_i − (Σ s_i) · Σ (C_i/9300)·b_i] / 21 650 kg       in m, positivo in avanti

- s_i: i kg nel serbatoio i, aperto o chiuso; C_i: la sua capacità.
- b_i: il braccio del serbatoio dal baricentro, STIMA: T0 +4,0 m, T1 +1,5, T2 −0,5, T3 −4,0, ali −1,0.
- 21 650 kg: la massa di prova, fissa. Non è la massa del momento.
- Prima che succeda qualcosa (un colpo, una pompa, MAN) dx vale 0 per costruzione.

Lo spostamento entra nel momento di beccheggio (`forze_aereo`, `volo.cpp:289`):

    ΔCm = −CL · dx / c̄       (c̄ = 5,08 m)

Un baricentro che arretra (dx < 0) rende l'aereo più instabile; il comando di volo lo tiene lo stesso (capitolo B3), con
più equilibratore. Si somma allo spostamento dei pezzi di struttura persi (`Struttura::aggiungi_a`, capitolo E1).

**Il carico (0.75).** Al dx del carburante si somma quello del carico, e c'è anche uno spostamento di lato (`VoloProva::applica_carico`):

    dx_carico = (S_x − S_x,riferimento) / m        dy_carico = (S_y − S_y,riferimento) / m

con S i momenti statici del carico rispetto al baricentro di progetto (x avanti, y a destra). Col carico di riferimento valgono
zero esatto. dx entra come sopra; dy entra nel rollio (`forze_aereo`):

    ΔCl = CL · dy / b       (b = 14 m)

Il baricentro spostato a destra lascia la portanza a sinistra di sé: l'aereo rolla a destra, e il comando di rollio lo
compensa. Una KAB-500L sganciata dalla B1 (y = −0,85 m) dà dy ≈ +2,1 cm a 21 650 kg, 4,4 kN·m di rollio (dossier 29 §13.6);
un serbatoio di baia pieno da solo circa 5 cm verso la sua baia. La spia BARIC guarda ancora solo il dx del carburante.

**La spia BARIC.** È verde e accesa quando |dx| < 0,15 m (`volo_comandi.cpp:20`, `:110`). Oltre si spegne. La soglia è
STIMA. Il clic sulla spia dice dx in cm e la sequenza.

### B2.3.9 Il carico di missione e il serbatoio di baia

Il carico (`engine/app/carico.cpp`, regola `carico_075`) è scelto prima del decollo (volume 1, capitolo 9, §9.9) e vive nella scena:
le armi rimaste per baia, il carburante dei serbatoi di baia, i colpi. La massa di una baia è

    m_baia = m_arma · armi_rimaste + adattatori                 (serbatoio: guscio + carburante rimasto)

Gli adattatori sono del carico montato a terra e restano a bordo: 120 kg per missile su eiettore, 34 kg per il trapezio di una
laterale, 60 kg di trave multipla oltre tre bombe (STIMA, dossier 29 §13.1). Le cartucce stanno nella cassetta a 9,5 m dal muso,
0,5 m a sinistra (STIMA). Le baie:

| Baia | x dal muso | y | z sotto il baricentro | Regge |
|---|---|---|---|---|
| B1, B2 | 12,6 m | ∓0,85 m | 0,6 m (STIMA) | 1600 kg |
| L1, L2 | 8,5 m | ∓1,4 m | 0,4 m (STIMA) | 200 kg |

**Il serbatoio di baia** (dossier 21 §10.2): 1600 kg, di cui 150 di guscio (STIMA) e 1450 di carburante. Non è uno dei cinque
serbatoi dei sistemi: dopo il passo dei motori e prima di quello dei sistemi (`VoloProva::carico_carburante`), rimette
nell'aereo quel che i motori hanno preso dai serbatoi aperti, finché ne ha. Così si consuma per primo e la massa totale non
cambia nel passaggio. Le perdite e lo scarico tolgono dai serbatoi dell'aereo e lì non si rimette niente. Con due serbatoi, si
prende da tutti e due in proporzione. La pagina ARMA scrive SB e i chili rimasti.

**Il getto d'emergenza** (volume 1, §9.2.1) e lo sgancio delle KAB-500L tolgono le armi dalle loro baie e richiamano
`applica_carico`: massa, inerzie e baricentro cambiano nel passo stesso. Le armi gettate volano con la balistica della 0.73
(capitolo D1) con una copia dei loro dati senza motore, freno né guida, e la spoletta che non si arma: toccano inerti
(capitolo D2).

### B2.3.10 Il rifornimento in volo: i serbatoi che si riempiono

*Nodo 90, versione 0.90.0; regola `rifornimento_090` (A1, §A1.3.8); progetto `docs/11` §5.3, decisione R12-A. Codice:
`SistemiAereo::rifornisci`, `spazio_serbatoi`, `riempi` (privata) e `riempimento_090` in `engine/app/sistemi.{hpp,cpp}`. Volume 1,
capitolo 16, §16.8. La sonda, la cisterna e il resto del nodo sono nel capitolo E5, §E5.3.16.*

**Il riempimento** (PROPOSTA DI GIOCO). `rifornisci(aereo, kg)` mette i kg arrivati nei serbatoi **aperti e non isolati** (T0 800,
T1 2300, T2 2400, T3 2000, ali 1800 kg) e rimette nell'aereo (`Aereo::riprendi_carburante`) **solo ciò che è entrato**, che restituisce.
`riempi` cerca per bisezione (60 passi) la frazione comune f a cui arrivano i serbatoi che si riempiono:

    serve(f) = Σ max(0, C_i · f − dentro_i)        (sui serbatoi non isolati)
    entra    = min(kg, Σ C_i − Σ dentro_i)
    f tale che serve(f) = entra;  q_i = entra · max(0, C_i · f − dentro_i) / serve(f),  mai oltre C_i

Così si riempiono **prima i più vuoti in proporzione**, finché tutti stanno alla stessa frazione della loro capacità, e poi tutti
insieme; mai oltre la capacità: il tetto è 9300 kg coi cinque serbatoi aperti. Niente caso, niente ordine che dipenda da altro che dai
numeri. `spazio_serbatoi()` dice quanti kg entrano ancora.

- **In AUT** i serbatoi stanno già alla stessa frazione (§B2.3.6): il riempimento la conserva, e il baricentro (`dx_baricentro`, §B2.3.8)
  resta fermo.
- **In MAN**, dove il pilota ha vuotato T0 per primo, il riempimento comincia da T0 e riporta il baricentro verso il nominale.
- **Un serbatoio isolato** (forato e chiuso) non si riempie: il carburante uscirebbe dal foro.
- **Il serbatoio di baia** (§B2.3.9) no: è un carico, collegato all'uscita e non al collettore del rifornimento (STIMA: la fonte non c'è).

**Provato** con un travaso imposto (`engine/test/prove_rifornimento_090.cpp`, caso 3): da 4000 kg, 3000 kg chiesti → 7000 kg, tutti i
serbatoi a 7000/9300 della loro capacità, baricentro fermo, massa +3000 kg; poi 5000 kg chiesti → ne entrano 2300 (il tetto). Il
travaso vero (dal cestello, 1600 l/min, con la portata che cala negli ultimi 500 kg) è della correzione 0.90.1: **alla 0.90.0 nessun
volo chiamava `rifornisci`**, e la parte del Prizrak era pronta e provata da sola.

**Il travaso dal cestello** (*dalla 0.90.1*, regola `rifornimento_0901`; capitolo E5, §E5.3.16, «La correzione 0.90.1»). Agganciati,
`Cestello::passo` dà a ogni passo i kg che la sonda manda: 1600 l/min [M] × 0,8 kg/l (TS-1, STIMA), circa **21,3 kg/s**, che negli ultimi
**500 kg** di `spazio_serbatoi()` calano in proporzione fino al 20% (STIMA: la curva vera non si conosce); mai più di quel che la cisterna
deve ancora dare (`kg` del foglio) né dello spazio. `VoloProva::passo_cestello` li passa a `rifornisci`, e il cestello conta come dati
solo i kg **entrati davvero** (`Cestello::ricevuti`). Quindi valgono tutte le regole di qui sopra: i cinque interni alla stessa frazione,
il baricentro fermo in AUT, il tetto di 9300 kg, il serbatoio di baia escluso. Il travaso finisce a `kg` dati o con meno di mezzo chilo di
spazio. Provato nel volo (`engine/test/prove_rifornimento_0901_volo.cpp`): 3000 kg passati dopo un aggancio del pilota di prova, con la
massa, i serbatoi alla stessa frazione e il baricentro fermo in AUT; partendo con 7500 kg ne entrano meno, fino ai 9300. I kg passati
nella sortita si leggono sul pannello, sotto il display TOT («TRAVASO +n KG», volume 1, capitolo 2, §2.4).

**Il difetto chiuso** (`docs/11` §2.1). Fino alla 0.89.1 `SistemiAereo::passo` ricavava il bruciato come «serbatoi aperti meno carburante
dell'aereo» (§B2.3.6): se il carburante **saliva** senza passare da un riempimento, in AUT la differenza negativa gonfiava ogni serbatoio
in proporzione a quel che conteneva, quelli pieni **oltre la capacità**, e in MAN non entrava da nessuna parte. Non scattava mai (solo il
serbatoio di baia rimette, e rimette quel che s'è appena bruciato). Con la regola accesa (`riempimento_090(true)`, da
`VoloProva::struttura_regole`), un bruciato negativo oltre `RIEMPIMENTO_MINIMO_KG` = 0,001 kg passa da `riempi`: stessa frazione, col
tetto, e quel che non entra **non c'è** (`perdi_carburante`). Sotto il grammo (gli arrotondamenti del serbatoio di baia) resta il conto di
sempre. A regola spenta il difetto è com'era, e non scatta mai: i nastri di prima tornano uguali. Prova: caso 4.

**Massa e baricentro della sonda.** La sonda è **compresa** nei 15 300 kg a vuoto (dossier 09 §5.1, che non la separa): nessun numero
cambia. Con la sonda fuori il baricentro si sposta di meno d'un centimetro (CALCOLO del progetto, `docs/11` §5.1): trascurato,
dichiarato. La resistenza della sonda fuori sta nel `ContributoAero` del passo (capitolo E5, §E5.3.16), non qui.

## B2.4 Parametri

**Motore**, da `data/aerei/prizrak/aereo.toml` `[motore]`, versione 0.72.6, scritta a mano.

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Numero di motori | 2 | — | `numero` | dossier 01 §7.4 | [B] |
| Spinta a secco al banco | 7600 | kgf | `spinta_secco_kgf` | dossier 09 §4.2; AL-31F 7670–7800 | [B] (AL-31F [A]) |
| Spinta col postbruciatore al banco | 12 500 | kgf | `spinta_postbruciatore_kgf` | dossier 09 §4.1 | [A] come AL-31F |
| Spinta al minimo | 0,045 | del massimale | `minimo_frazione` | IdleThrust dell'F100 di JSBSim, §4.2 | [A] file, [B] uso |
| Minimo → massimale, al suolo | 4,0 | s | `tempo_minimo_massimale_s` | AL-31F 3–5 s, §4.1 | [M] base, [B] modello |
| Crescita della costante con la quota | ×(1 + h/11 km) | — | `volo.cpp:628` | tarata su 8 s a 11 km | STIMA |
| Decelerazione più rapida | 1,5 | volte | `volo.cpp:634` | §4.2 | [B] |
| Ritardo del postbruciatore | 1,2 | s | `postbruciatore_ritardo_s` | §4.2: 1–1,5 s | [B] |
| Salita del postbruciatore | 1,0 | s | `postbruciatore_salita_s` | §4.2 | [B] |
| Giri per accenderlo | 0,97 | — | `volo.cpp:637` | — | STIMA |
| Spegnimento del postbruciatore | 0,5 | s | `volo.cpp:642` | §4.2 | [B] |
| Consumo al massimale | 0,75 | kg/(kgf·h) | `consumo_secco` | AL-31F `[AW-SU27]` | [M] |
| Consumo col postbruciatore pieno | 1,92 | kg/(kgf·h) | `consumo_postbruciatore` | AL-31F `[AW-SU27]` | [M] |
| Forma del consumo | Mattingly | — | `volo.cpp:655` | `[MATT]` riscalata | [M] forma, [B] scala |
| Braccio laterale di ogni motore | 1,1 | m | `Y_MOTORE`, `volo.cpp:613` | — | STIMA |
| Autorotazione | 0,15–0,25 | giri | `volo.cpp:631` | §4.2 | [B] |
| Area di resistenza, spento / grippato | 0,4 / 0,8 | m² | `volo.cpp:614` | §4.2 (spento) | STIMA |
| Riaccensione: tempo, probabilità | 15; 0,8 | s; — | `riaccensione_s`, `p_riaccensione` in `data/danni/prizrak.toml` | §4.2: 10–30 s | [B], lacuna |
| Riaccensione: velocità minima, quota massima | 97; 10 000 | m/s; m | `riaccensione_v_min`, `riaccensione_quota_max` | §4.2: 350 km/h, 10 km | [B], lacuna |

**Olio e pompaggio**, da `DatiSistemi` (`sistemi.hpp:32–41`), con `motori_stadi`. Non sono nel file di dati: sono i
valori scritti nel codice.

| Grandezza | Valore | Unità | Fonte | Conf. |
|---|---|---|---|---|
| Svuotamento dell'olio | 180 × (0,5–2) | s | dossier 27, dossier 16 | STIMA |
| Olio basso: soglia; tempo senza danni | 0,25; 30 | —; s | capitolato FAA 1966 (codice) | [M] il tempo |
| A g negativi con l'olio pieno | 10 | s | — | STIMA |
| Tasso di grippaggio a giri pieni | 1/120 | s⁻¹ | dossier 16: 1–5 minuti | STIMA |
| Tasso di pompaggio | 1/25 | s⁻¹ | — | STIMA |
| Durata di un pompaggio; spinta che resta | 1,5; 20% | s; — | — | STIMA |
| Spegnimento dal terzo pompaggio | 0,4 | per pompaggio | — | STIMA |
| Pezzo nella presa | 0,25 | per pezzo | Novak (codice) | STIMA |

**Lapse a secco** L_s, da `aereo.toml` `lapse_secco`, versione 0.72.6, scritta a mano; coincide con l'uscita di
`tools/volo/lapse_f100.py`. Righe: quota in km; colonne: Mach. Presa compresa.

| h \ M | 0 | 0,2 | 0,4 | 0,6 | 0,8 | 1,0 | 1,2 | 1,4 | 1,6 | 1,8 | 2,0 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| −3,05 | 1,184 | 1,101 | 1,081 | 1,110 | 1,183 | 1,287 | 1,387 | 1,479 | 1,428 | 1,339 | 1,212 |
| 0 | 0,940 | 0,878 | 0,866 | 0,894 | 0,959 | 1,053 | 1,149 | 1,244 | 1,201 | 1,126 | 1,018 |
| 3,05 | 0,696 | 0,655 | 0,650 | 0,678 | 0,735 | 0,819 | 0,911 | 1,008 | 0,973 | 0,912 | 0,825 |
| 6,10 | 0,502 | 0,476 | 0,476 | 0,500 | 0,547 | 0,612 | 0,695 | 0,784 | 0,757 | 0,710 | 0,642 |
| 9,14 | 0,350 | 0,334 | 0,336 | 0,355 | 0,392 | 0,446 | 0,509 | 0,583 | 0,563 | 0,528 | 0,477 |
| 12,19 | 0,227 | 0,217 | 0,219 | 0,233 | 0,259 | 0,296 | 0,340 | 0,393 | 0,380 | 0,356 | 0,322 |
| 15,24 | 0,140 | 0,134 | 0,136 | 0,145 | 0,160 | 0,183 | 0,210 | 0,244 | 0,236 | 0,221 | 0,200 |
| 18,29 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

**Lapse col postbruciatore** L_p, da `aereo.toml` `lapse_postbruciatore`, come sopra.

| h \ M | 0 | 0,2 | 0,4 | 0,6 | 0,8 | 1,0 | 1,2 | 1,4 | 1,6 | 1,8 | 2,0 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| −3,05 | 1,111 | 1,063 | 1,048 | 1,061 | 1,100 | 1,167 | 1,241 | 1,333 | 1,408 | 1,453 | 1,392 |
| 0 | 0,940 | 0,902 | 0,891 | 0,901 | 0,935 | 0,990 | 1,051 | 1,127 | 1,188 | 1,225 | 1,193 |
| 3,05 | 0,769 | 0,742 | 0,733 | 0,742 | 0,769 | 0,813 | 0,861 | 0,922 | 0,968 | 0,996 | 0,995 |
| 6,10 | 0,623 | 0,602 | 0,596 | 0,603 | 0,625 | 0,660 | 0,697 | 0,744 | 0,780 | 0,799 | 0,796 |
| 9,14 | 0,496 | 0,481 | 0,477 | 0,483 | 0,499 | 0,526 | 0,554 | 0,590 | 0,616 | 0,630 | 0,624 |
| 12,19 | 0,353 | 0,343 | 0,340 | 0,344 | 0,356 | 0,374 | 0,394 | 0,418 | 0,435 | 0,444 | 0,440 |
| 15,24 | 0,219 | 0,212 | 0,211 | 0,213 | 0,220 | 0,232 | 0,244 | 0,259 | 0,270 | 0,275 | 0,272 |
| 18,29 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

Confidenza: [A] come file JSBSim, [B] come rappresentazione dell'AL-31F; la presa [B]. Lo zero a 18,3 km è il
segnaposto del file, tenuto perché dà la tangenza della §7.1.

**Serbatoi e baricentro**, da `sistemi.cpp` e `volo_comandi.cpp`, versione 0.72.6, scritta a mano.

| Serbatoio | Capacità (kg) | x dal muso, dossier (m) | Braccio nel codice (m) | Pompa | Ordine in MAN |
|---|---|---|---|---|---|
| T0 | 800 | 6,2 | +4,0 | P1 | 1° |
| T1 | 2300 | 9,0 | +1,5 | P2 | 2° |
| T2 | 2400 | 12,0 | −0,5 | P3 | 3° |
| T3 | 2000 | 15,6 | −4,0 | P4 | 4° |
| Ali | 1800 | 14,0 | −1,0 | nessuna | 5° |
| **Totale** | **9300** | | | | |

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Capacità dei serbatoi | tabella sopra | kg | `CAPACITA`, `sistemi.cpp:16` | dossier 09 §5.3 | [B] |
| Bracci dei serbatoi | tabella sopra | m | `dx_baricentro`, `sistemi.cpp:205` | dal dossier 09 §5.3 | STIMA |
| Ordine in MAN | T0, T1, T2, T3, ali | — | `sistemi.cpp:345` | — | PROPOSTA DI GIOCO |
| Spia BARIC. | 0,15 | m | `BARICENTRO_LIMITE_M` | — | STIMA |
| Baricentro di riferimento | 12,28 | m dal muso | `configurazione.toml` | dossier 09 §5.3 | [B] |
| Scarico; fine scarico | 10; 800 | kg/s; kg | `scarico_passo` | dossier 24 §P5 | [B] |
| Pieno alla partenza dalla Sosna | 7000 | kg | `CARBURANTE_DECOLLO`, `scena_missione.cpp:26` | — | STIMA |

**Masse e inerzie**, da `aereo.toml` `[masse]`, versione 0.72.6, scritta a mano.

| Grandezza | Valore | Unità | Fonte | Conf. |
|---|---|---|---|---|
| Vuoto | 15 300 | kg | dossier 09 §5.1 | [B] |
| Pilota | 100 | kg | §5.1 | [B] |
| Carburante massimo | 9300 | kg | §5.3 | [B] |
| Carico di prova | 1391 | kg | §5.2 (26 091 − 15 300 − 100 − 9300) | [B] |
| Ixx a 17 500 / 21 650 / 26 300 kg | 57 000 / 70 000 / 85 000 | kg·m² | §5.4, raggi d'inerzia dell'F-16 | [B] |
| Iyy | 290 000 / 359 000 / 436 000 | kg·m² | §5.4 | [B] |
| Izz | 346 000 / 429 000 / 521 000 | kg·m² | §5.4 | [B] |
| Ixz | 5400 / 6700 / 8000 | kg·m² | §5.4 | [B] |

## B2.5 Cosa si sente in gioco

- **La manetta è lenta in quota.** Al suolo dal minimo al massimale ci vogliono 4 s; a 11 km il doppio. Un motore che
  deve salire in fretta va lasciato alto.
- **Il postbruciatore arriva dopo.** Prima i giri devono passare il 97%, poi 1,2 s di attesa, poi un secondo di
  salita: al suolo, da metà manetta, sono quasi 6 s. Al suolo dà il 65% di spinta in più e brucia 750 kg al minuto con
  due motori, quattro volte il massimale a secco.
- **In basso si consuma il doppio.** A 850 km/h e 100 m l'aereo brucia circa 5,4 kg per km; a 11 km e M 0,85 circa 2,2
  (`tools/volo/prestazioni.py`). I 7000 kg della Sosna fanno circa 1300 km bassi, senza riserva.
- **Un motore spento frena.** In autorotazione dà resistenza, non spinta, e l'aereo imbarda; il comando di volo lo tiene
  dritto, ma la velocità cala. Per riaccenderlo bisogna stare sopra i 350 km/h e sotto i 10 km, e aspettare 15 s.
- **L'olio dà tempo, se si riduce.** Il grippaggio va col quadrato dei giri: al minimo un motore senz'olio dura molto di
  più. Si porta a casa al minimo.
- **Il pompaggio si sente e si vede.** Un secondo e mezzo di spinta al 20%, la vibrazione, la fiammata da fuori. Più giri
  e più incidenza, più pompaggi.
- **MAN sposta il baricentro.** Da 7000 kg in MAN la spia BARIC. si spegne dopo circa 900 kg bruciati, e il baricentro
  arriva a 28 cm indietro. Lo si rimette chiudendo le pompe dei serbatoi davanti, o tornando su AUT, che da lì non
  peggiora ma non raddrizza.
- **Chi chiude un serbatoio non si alleggerisce.** Il carburante isolato pesa e non si brucia: l'aereo resta pesante, e
  il comando di volo con l'aereo pesante concede meno g (capitolo B3).

## B2.6 Limiti noti

**Dove il modello semplifica.**
- I giri n non sono i giri dell'albero: sono la frazione fra minimo e massimale. Il contagiri segna 0% al minimo e
  15–25% in autorotazione, cioè più del minimo: i due numeri non stanno sulla stessa scala.
- La costante dei giri dipende solo dalla quota e dal verso, non dall'ampiezza del salto né dal Mach come vuole il
  dossier (τ(ΔN, quota, M)).
- La spinta al minimo è sempre una frazione positiva del massimale: non diventa resistenza a Mach alto in bassa quota
  come nella tabella IdleThrust dell'F100.
- Solo atmosfera ISA: niente giorno caldo, la quota di densità è la quota.
- Senza carburante il motore resta «acceso» con spinta zero: non va in autorotazione e non fa la sua resistenza.
- La temperatura dei gas sul pannello è una STIMA dai giri (300 + 380·n² + 120·b, `volo_prova.cpp:5034`), non esce dal
  modello del motore.
- Il consumo dei due motori si somma e si toglie da un numero solo; i serbatoi lo seguono un passo dopo.
- Le inerzie seguono la massa totale, non dove sta la massa: un serbatoio vuoto davanti o dietro non le cambia.
- `dx_baricentro` divide per 21 650 kg fissi; con l'aereo pieno lo spostamento è sovrastimato di circa il 20%, quasi
  vuoto sottostimato di circa il 25%.
- Il baricentro non entra nel carico delle gambe del carrello. Dalla 0.75 il carico entra nelle inerzie come masse puntiformi (§B2.3.7), il carburante no.
- **Il rifornimento in volo** (0.90.0 e 0.90.1, §B2.3.10): dalla 0.90.1 il riempimento lo chiama il travaso dal cestello; la curva della
  portata negli ultimi 500 kg è una STIMA. Il serbatoio di baia non si riempie, per scelta. Il baricentro mosso dalla sonda fuori
  (meno d'un centimetro) non è nel modello.

**Che cosa non c'è** (dossier 09 §4.2): limite di temperatura davanti alla turbina (1665 K) e regolatore che riduce il
carburante; sovraregime oltre il 103%; contatore d'usura per la manutenzione; pompaggio di un motore sano per
distorsione (α oltre 30°, |β| oltre 10–12°, gas di missili o cannone); ingestione su piste sporche (§4.3); regimi della
manetta sovietica con lo scatto fra massimale e postbruciatore.

**Discordanze col dossier 09** (vale il codice):
- **Sequenza AUT.** Il dossier §5.3 propone una sequenza bilanciata (T0 con T3, poi T1 con le ali, T2 per ultimo) col
  baricentro che va dal 28,4 al 33,4% di c̄, cioè 25 cm indietro sul volo intero. Il codice prende in proporzione da
  tutti, e il baricentro non si muove (`sistemi.cpp:350–352`).
- **Ordine in MAN.** Il «consumo dal davanti» del dossier è T0, T1, T2, ali, T3; il codice fa T3 prima delle ali
  (`sistemi.cpp:345`).
- **Bracci dei serbatoi.** Dalle posizioni della §5.3 e dal baricentro a 12,28 m verrebbero +6,08, +3,28, +0,28, −3,32 e
  −1,72 m; il codice ha +4,0, +1,5, −0,5, −4,0 e −1,0 (`sistemi.cpp:205`). Col pieno e T0, T1 vuoti il codice dà
  −37 cm, i bracci del dossier −52.
- **Tempo dei giri a 5 km.** Il dossier vuole 5 s; la legge lineare in quota del codice dà 5,8 s (`volo.cpp:628`).
- **A g negativi.** Il dossier propone 10–15 s di autonomia del serbatoio-accumulatore e poi lo spegnimento per mancanza
  di carburante. Il codice non spegne il motore: a g negativi manca l'olio, e dopo 10 s comincia il grippaggio
  (`sistemi.cpp:398–400`). Senza `motori_stadi`, niente.
- **Riaccensione.** Il dossier dà 10–30 s; il codice 15 s fissi.
- **Inerzie.** Il dossier §5.4 le vuole come somma di cellula, serbatoi e carichi, calcolata a ogni passo; il codice
  interpola tre punti per la massa totale (`volo.cpp:784`).
- **Consumo col postbruciatore al suolo.** Il dossier calcola 800 kg al minuto senza la perdita della presa; col 0,94
  della presa il codice dà 752. Il volume 1 (§3.6) riporta «circa 800».

## B2.7 Casi di prova

**Svolti a mano** dalle formule del §B2.3, con uno script nella scratchpad (non sono prove automatiche):

| Caso | Conto | Risultato |
|---|---|---|
| Massimale a secco, suolo fermo, 2 motori | 2 × 7600 × 0,94 = 14 288 kgf; TSFC 0,75·f(1) = 0,75 | 140 kN; 10 716 kg/h = 179 kg/min |
| Postbruciatore pieno, suolo fermo | 2 × 12 500 × 0,94 = 23 500 kgf; TSFC 1,92 | 230 kN; 45 120 kg/h = 752 kg/min; spinta ×1,645 |
| Crociera al 70%, suolo fermo | f(0,7) = 0,893; TSFC 0,67 | 6700 kg/h con 0,7 del massimale |
| Massimale a 11 km, M 0,85 | θ = 0,861; √θ = 0,928 | TSFC 0,893 a secco, 2,04 col postbruciatore |
| Minimo → massimale | 3τ con τ = 1,333·(1 + h/11 km) | 4,0 s al suolo, 5,8 s a 5 km, 8,0 s a 11 km |
| MAN dal pieno, T0 e T1 vuoti (3,1 t) | restano T2 2400, T3 2000, ali 1800 | dx = −0,374 m (il volume 1, §2.4, dice 37 cm) |
| MAN da 7000 kg | a passi di 50 kg | spia spenta dopo ~900 kg; minimo −0,28 m dopo 2500 kg |
| ΔCm con dx = −0,374 m e CL = 0,3 | −0,3·(−0,374)/5,08 | +0,022, cioè 7,4% di c̄ di margine statico in meno |

**Prove automatiche** in `engine/test/`:

| File | `TEST_CASE` | Che cosa controlla |
|---|---|---|
| `prove_volo.cpp` | «motore: il postbruciatore spinge e consuma di più, e arriva dopo il ritardo» | 1000 m, 236 m/s, 4650 kg: dopo 1 s b < 0,05; dopo 10 s b = 1; spinta oltre 1,3 volte il massimale a secco; consumo oltre il doppio |
| `prove_sistemi.cpp` | «sistemi: un motore spento: mezza spinta, l'imbardata la tiene il fly-by-wire, e il carburante cala meno» | dopo 60 s giri fra 0,15 e 0,25, spinta negativa, \|β\| sotto 3°, prua entro 40°, consumo sotto il 75% (misurati β 0,3° e prua 2°, README del motore, nodo 10) |
| `prove_sistemi.cpp` | «sistemi: la riaccensione: 15 s, sopra 350 km/h e sotto 10 km» | non prima di 14 s; fra 65 e 95 riuscite su 100; rifiutata sopra 10 km |
| `prove_sistemi.cpp` | «sistemi: i serbatoi: un foro svuota, isolare ferma la perdita e costa quel che resta dentro» | i serbatoi sommano il carburante dell'aereo; isolato, il carburante cala di colpo di quel che resta chiuso |
| `prove_sistemi.cpp` | «sistemi: l'idraulica: una perdita lascia a secco, uno solo rallenta i comandi, nessuno li blocca» | un motore grippato lascia un impianto solo, e la sua spinta è negativa |
| `prove_danno.cpp` | «motori: un colpo non è sempre uguale. Su tanti semi: distrutti, olio, compressore, di striscio» | su 400 semi: 10%, 20%, 25%, 45%; fuoco 35% |
| `prove_danno.cpp` | «olio: si vuota, bassa pressione, 30 s senza danni, poi i cuscinetti; grippa in pochi minuti; a giri bassi dura di più» | a manetta piena grippa fra 60 e 900 s; al minimo oltre 1,5 volte tanto |
| `prove_danno.cpp` | «compressore: pompaggi, che tolgono spinta e a volte spengono» | nel pompaggio la spinta scende sotto la metà; vibrazione |
| `prove_danno.cpp` | «serbatoi: un foro piccolo a volte si richiude; uno pieno può squarciarsi; il baricentro si sposta se perde da una parte» | su 300 semi più di 1/8 richiusi; dx diverso da 0 con una perdita |
| `prove_danno.cpp` | «serbatoi: in sequenza MAN si vuota T0 per primo e il baricentro arretra; chiudendo T1 si prende dai serbatoi dietro e torna avanti (0.72.4)» | T0 per primo, gli altri fermi; dx < −0,05 m; chiusa P2 dx risale; in AUT \|dx\| non cresce |
| `prove_struttura.cpp` | «massa: chi chiude un serbatoio non si alleggerisce; le capacità fanno il totale» | pieno: 9300 kg, T0 800, T3 2000; P2 chiusa: carburante −2000 kg, massa uguale |
| `prove_rifornimento_090.cpp` | «0.90: il riempimento porta i serbatoi alla stessa frazione, col tetto; il baricentro resta fermo in AUT; l'isolato non si riempie» | 3000 kg imposti da 4000: 7000 kg, ogni serbatoio a 7000/9300, dx fermo, massa +3000; poi su 5000 chiesti ne entrano 2300; in MAN con T0 vuoto si riempie T0 per primo, e i più pieni non si toccano. Il serbatoio isolato è nel titolo della prova ma il caso non lo controlla |
| `prove_rifornimento_0901_volo.cpp` | «0.90.1: un travaso vero di 3000 kg dopo un aggancio del pilota: massa, serbatoi alla stessa frazione, baricentro fermo in AUT; e il tetto dei 9300 kg» | 3000 kg passati dal cestello; partendo con 7500 kg ne entrano meno, fino ai 9300 |
| `prove_rifornimento_090.cpp` | «0.90: il difetto di docs/11 §2.1…» | da 9000 kg, 1000 kg che salgono fuori da `rifornisci`: accesa, nessun serbatoio oltre la capacità, 9300 kg nei serbatoi e nell'aereo (il resto non c'è); spenta, 10 000 kg e i serbatoi pieni oltre la capacità, come prima |
| `prove_pannelli.cpp` | «cockpit col mouse: POT.RID, REG., il modo del calcolatore e la sequenza dei serbatoi (0.72.4)» | leva e selettore SEQ. insieme; dopo 60 s in MAN dx < 0 ma la spia ancora accesa; con `comandi_cabina` spenta non fa niente |

`tools/volo/prestazioni.py` (modello a punto-massa sulle stesse tabelle) dà alla 0.72.6: consumo 5,37 kg/km a 100 m e
M 0,69, 2,21 kg/km a 11 000 m e M 0,85; tangenza 14 940 m a secco, 16 670 m col postbruciatore.

## B2.8 Fonti

- Dossier 09: §4.1 (AL-31F), §4.2 (modello del 99S: spinta, lapse, consumo, giri, limiti, avaria), §4.3 (presa a S),
  §5.1–5.4 (masse, serbatoi, baricentro, inerzie).
- Dossier 24 §P5 (scarico), dossier 27 e dossier 16 (motori e serbatoi a stadi; i colpi sono nel capitolo E1).
- Codice: `engine/nucleo/src/volo.cpp` (`Aereo::aggiorna_motore`, `Aereo::passo`, `forze_aereo`),
  `engine/nucleo/include/nucleo/volo.hpp`, `engine/app/sistemi.cpp` e `.hpp`, `engine/app/volo_comandi.cpp`,
  `engine/app/volo_prova.cpp` (`scarico_passo`).
- Dati: `data/aerei/prizrak/aereo.toml` (`[masse]`, `[motore]`), `data/aerei/prizrak/configurazione.toml`,
  `data/danni/prizrak.toml` (`[sistemi]`).
- Strumenti: `tools/volo/lapse_f100.py`, `tools/volo/prestazioni.py`, `tools/volo/README.md`.
- `engine/README.md`: «Il modello di volo», «I sistemi e i danni (nodo 10)», «Motori, serbatoi, pezzi e suoni (0.58.1)»,
  «I comandi del cockpit collegati (correzione 0.72.4)».
- Volume 1: capitolo 2, §2.4 e §2.9; capitolo 3, §3.6, §3.6.1, §3.9.
