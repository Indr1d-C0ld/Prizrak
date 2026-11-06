# 06 — Modelli fisici di radar, propagazione, firme IR, guerra elettronica e guida dei missili (dossier per «Prizrak»)

> Ambito: le leggi fisiche che il motore deve applicare a ogni radar, sensore IR, disturbatore e missile, per entrambi i
> lati (IA simmetrica, visione §5, §6, §9). Per ogni modello: formula, parametri, approssimazione calcolabile a passo
> fisso di 1/30 s per decine di radar e bersagli, casi di prova numerici. Le RCS del Prizrak vengono dal dossier 01
> §4.3 e §7.9 e non sono rifatte qui. I parametri dei singoli radar NATO (catene di ingaggio, date per teatro) saranno
> nel dossier sui radar NATO: qui servono solo come esempio.
> Compilato: 30 ottobre 2026. Riferimenti alla visione: §5, §6, §9 di `docs/00_VISIONE.md`.

---

## 0. Convenzioni e avvertenze

**Unità.** SI: m, s, W, Hz, m², K. Distanze in km nei testi e nelle tabelle quando più leggibile. dB = 10·log10 di una
potenza; dBsm = dB rispetto a 1 m²; dBW, dBm = dB rispetto a 1 W e 1 mW. "S/N" = rapporto segnale/rumore.

**Confidenza** (marcata accanto a ogni dato o formula):
- **[A]** alta: formula da manuale classico, riconosciuta e verificata numericamente; oppure dato con due o più fonti
  indipendenti concordi.
- **[M]** media: una sola fonte affidabile, oppure conoscenza consolidata dei testi classici non riletta per intero in
  questa sessione.
- **[B]** bassa: stima, fonte debole o di seconda mano, fonti in conflitto.

**STIMA** = valore proposto per il gioco, non dato storico. **CALCOLO** = numero ottenuto in questo dossier con le
formule indicate (script di verifica in Python, non incluso nel progetto); la confidenza è quella dei dati d'ingresso.

**Sigle delle fonti** tra parentesi quadre, es. `[SKOL]`. Elenco con URL nella §10.

**Avvertenza sui testi classici.** Skolnik, Barton, Richards, Stimson, Nathanson, Blake sono libri protetti e non
liberamente consultabili: le formule qui sono quelle standard che compaiono in tutti questi testi, riformulate. Dove
una formula è stata controllata numericamente in questa sessione (Monte Carlo, coerenza interna) lo si dice. I numeri
di pagina non sono indicati.

**Avvertenza sui parametri dei radar reali.** Potenza, guadagno, PRF e perdite dei radar militari dell'epoca restano in
gran parte riservati. Le fonti aperte danno di solito una **portata di scoperta contro una RCS nota**. Il metodo proposto
(§1.9) è quindi di **calibrare** una costante del radar su quella portata, invece di inventare cinque parametri.

---

## 1. Equazione radar e scoperta

### 1.1 Equazione monostatica

Potenza ricevuta da un bersaglio puntiforme **[A]** `[SKOL]` `[BART]` `[RICH]`:

    P_r = P_t · G_t · G_r · λ² · σ · F_t² · F_r² / ( (4π)³ · R⁴ · L )

- `P_t` potenza di picco [W]; `G_t`, `G_r` guadagni d'antenna in trasmissione e ricezione (uguali se l'antenna è una);
  `λ = c/f` [m]; `σ` RCS [m²]; `R` distanza [m]; `L ≥ 1` perdite totali (sistema, atmosfera, elaborazione).
- `F_t`, `F_r` **fattori di propagazione** (multipath, diffrazione, mascheramento; §2). Nello spazio libero valgono 1.
- Rumore termico in ricezione **[A]** `[SKOL]`:  `N = k · T_0 · F_n · B`, con `k = 1,38·10⁻²³ J/K`, `T_0 = 290 K`,
  `F_n` cifra di rumore, `B` banda del ricevitore (≈ 1/τ per un impulso non compresso di durata `τ`).
- Forma in energia, utile per radar a compressione d'impulso e Doppler **[A]** `[BART]` `[RICH]`:

      S/N = P_av · T_d · G_t · G_r · λ² · σ · F⁴ / ( (4π)³ · R⁴ · k · T_0 · F_n · L )

  `P_av` potenza media, `T_d` tempo di permanenza coerente (dwell) sul bersaglio. Non dipende da durata d'impulso né
  da banda: conta solo l'energia messa sul bersaglio.

### 1.2 Perdite di sistema

Valori tipici da sommare in dB **[M]** `[BART]` `[SKOL]`:

| Perdita | Valore tipico | Note |
|---|---|---|
| Trasmissione e ricezione (guide, radome, duplexer) | 1–3 dB | |
| Forma del fascio (bersaglio non al centro) | 1,6 dB in scansione a una dimensione; ~3 dB in due | `[BART]` |
| Campionamento in distanza e Doppler ("straddle") | 1–2 dB | |
| CFAR | 1–2 dB (§1.7) | |
| MTI / filtri Doppler | 0,5–3 dB, più le velocità cieche (§3.2) | |
| Integrazione non coerente | dalla formula di Albersheim (§1.4) | |
| Operatore umano su schermo PPI (radar anni '50–'70) | 2–6 dB | **[B]** |
| Atmosfera e pioggia | §2.5 | dipende da percorso e banda |

Totale per un radar terrestre dell'epoca: **8–15 dB** **[M]** `[BART]`. Nei file dati conviene un solo numero `L_sys`
(dB) più le perdite variabili calcolate (atmosfera, pioggia, fascio, MTI).

### 1.3 Integrazione degli impulsi

- **Coerente** (fase conservata, filtri Doppler/FFT): guadagno `N` sugli `N` impulsi, se il bersaglio resta coerente
  **[A]** `[RICH]`.
- **Non coerente** (somma delle ampiezze rivelate, schermo PPI): guadagno minore di `N`; si ricava direttamente dalle
  formule di Albersheim o Shnidman (§1.4), che includono `N` **[A]** `[RICH]`.
- **Impulsi per scansione** di un radar rotante **[A]** `[SKOL]`:  `n = θ_az · PRF / ω_scan` (θ_az larghezza del
  fascio a −3 dB [°], ω_scan velocità di rotazione [°/s]). Esempio PAR HAWK, θ ≈ 4°, 20 giri/min (120°/s), PRF 800 Hz:
  **n ≈ 27** **CALCOLO [B]** (larghezza del fascio stimata da 1,2·λ/D con D = 6,7 m, l'antenna del predecessore MPQ-35
  `[WP-MILEL]`).
- Larghezza del fascio: `θ_3dB ≈ 1,2 · λ / D` rad (antenna con rastremazione) **[A]** `[SKOL]`.
- Guadagno: `G ≈ 4π · η · A / λ²`, efficienza `η ≈ 0,5–0,7` **[A]** `[SKOL]`.

### 1.4 S/N richiesto per Pd e Pfa date

**Albersheim** (bersaglio non fluttuante, rivelatore lineare, N impulsi non coerenti), in dB **[A]** `[ALB]` `[RICH]`:

    A = ln(0,62 / Pfa)        B = ln( Pd / (1 − Pd) )
    SNR_1(dB) = −5·log10(N) + (6,2 + 4,54/√(N + 0,44)) · log10( A + 0,12·A·B + 1,7·B )

Valida per 10⁻⁷ ≤ Pfa ≤ 10⁻³, 0,1 ≤ Pd ≤ 0,9, 1 ≤ N ≤ 8096 **[M]** `[RICH]`. Dà lo S/N **per impulso**.

**Shnidman** (estende ai casi di Swerling 0–4) **[A]** `[SHN]`, verificata in questa sessione con un Monte Carlo
(errore ≤ 0,03 in Pd sui casi della tabella seguente):

    K = ∞ (SW0), 1 (SW1), N (SW2), 2 (SW3), 2N (SW4);   α = 0 se N < 40, altrimenti 0,25
    η  = √(−0,8·ln(4·Pfa·(1−Pfa))) + sgn(Pd − 0,5)·√(−0,8·ln(4·Pd·(1−Pd)))
    X∞ = η · ( η + 2·√(N/2 + α − 1/4) )
    C1 = (((17,7006·Pd − 18,4496)·Pd + 14,5339)·Pd − 3,525) / K
    C2 = (1/K)·( exp(27,31·Pd − 25,14) + (Pd − 0,8)·(0,7·ln(10⁻⁵/Pfa) + (2N − 20)/80) )
    C_dB = C1 se Pd ≤ 0,872;  C1 + C2 se 0,872 < Pd ≤ 0,99
    SNR_1 = 10^(C_dB/10) · X∞ / N

**Valori di riferimento**, Pfa = 10⁻⁶ (S/N per impulso, dB) **CALCOLO [A]**:

| N | Pd | Albersheim | SW0 | SW1 | SW2 | SW3 | SW4 |
|---|---|---|---|---|---|---|---|
| 1 | 0,5 | 11,2 | 11,2 | 12,5 (esatto 12,8) | — | 11,8 | — |
| 1 | 0,9 | 13,1 | 13,1 | 21,3 (esatto 21,1) | — | 17,2 | — |
| 10 | 0,5 | 3,6 | 3,7 | 5,1 | 3,9 | 4,4 | 3,8 |
| 10 | 0,9 | 5,0 | 5,3 | 13,6 | 6,2 | 9,5 | 5,7 |

Lettura: con un bersaglio che fluttua lentamente (SW1) servono **8 dB in più** per passare da Pd 0,5 a 0,9. È
l'effetto che rende "a sprazzi" la scoperta di un aereo ai limiti di portata.

**Forme chiuse per il motore** (da S/N a Pd, senza tabelle) **[A]** `[RICH]`, verificate con Monte Carlo:
- **SW1, un solo "colpo"** (S/N già integrato coerentemente):  `Pd = Pfa^( 1 / (1 + SNR) )`.  Esatta.
- **SW3, un colpo**:  `T = ln(1/Pfa)`;  `Pd = exp(−T/(1 + SNR/2)) · (1 + (SNR/2)·T / (1 + SNR/2)²)`.  Esatta.
- **SW0, un colpo** (approssimazione di North):  `Pd ≈ ½·erfc( √(ln(1/Pfa)) − √(SNR + ½) )`.  Errore < 0,01 sui casi
  provati.

### 1.5 Fluttuazione: quale Swerling

| Caso | Modello | Quando | Conf. |
|---|---|---|---|
| SW0 (Marcum) | eco costante | sfera, bersaglio di calibrazione | [A] `[SKOL]` |
| SW1 | molti diffusori simili; costante in una scansione, indipendente tra scansioni | aereo convenzionale, radar a frequenza fissa | [A] `[SKOL]` |
| SW2 | come SW1 ma indipendente da impulso a impulso | radar ad agilità di frequenza (Patriot) | [A] `[SKOL]` |
| SW3 | un diffusore dominante più molti piccoli; lento | missili, aerei con un riflettore dominante | [A] `[SKOL]` |
| SW4 | come SW3, veloce | idem con agilità di frequenza | [A] `[SKOL]` |

**Proposta per il Prizrak [B]**: SW1 nei settori "laterale" e "posteriore" (molti contributi comparabili); SW3 vicino ai
picchi dei bordi (un contributo dominante); SW2/SW4 contro radar ad agilità di frequenza. Motivo: una forma a
sfaccettature concentra l'eco in pochi lobi; fuori dai lobi restano diffrazioni di bordi e punte di simile entità.

### 1.6 Più scansioni e apertura della traccia

- **Probabilità cumulativa** (scansioni indipendenti, SW1) **[A]** `[SKOL]`:
  `P_c(n) = 1 − Π_{i=1..n} (1 − Pd_i)`. Con `Pd_i` ricalcolata a ogni passaggio del fascio (distanza, aspetto,
  propagazione cambiano).
- **Logica M su N** per aprire una traccia (es. 2 su 3, 3 su 5) **[A]** `[POMR]`:
  `P_track = Σ_{k=M..N} C(N,k) · Pd^k · (1 − Pd)^(N−k)`.
  Esempi CALCOLO: Pd = 0,5 → 2/3 = 0,50; 3/5 = 0,50. Pd = 0,7 → 2/3 = 0,78; 3/5 = 0,84. Pd = 0,3 → 2/3 = 0,22; 3/5 = 0,16.
  La logica M su N **premia i bersagli forti e punisce quelli deboli**: un bersaglio stealth ai limiti della portata
  "lampeggia" ma non diventa traccia.
- **Falsi allarmi**: con Pfa = 10⁻⁶ per cella e 2 su 3, una falsa traccia per cella ha probabilità ≈ 3·Pfa² = 3·10⁻¹²
  per finestra **CALCOLO [A]**. Il motore può quindi generare false tracce solo da clutter, chaff e inganno, non dal
  rumore puro.
- **Tempo di traccia**: radar rotante, una conferma per giro. PAR HAWK a 20 giri/min: 3 s a giro, 2 su 3 richiede da 6
  a 9 s. E-3 a 6 giri/min: 10 s a giro **[M]** `[WP-HAWK]` `[WP-E3]`.

### 1.7 CFAR (soglia adattiva)

- **CA-CFAR**: la soglia è `α` volte la media di `N_ref` celle di riferimento; per ottenere Pfa voluta
  **[A]** `[RICH]`:  `α = N_ref · (Pfa^(−1/N_ref) − 1)`.
- Perdita CFAR rispetto alla soglia ideale: **circa 2 dB con N_ref = 16, circa 1 dB con N_ref = 32** a Pfa = 10⁻⁶
  **CALCOLO [M]**.
- Effetti da modellare **[M]** `[RICH]`: (1) un forte bersaglio o una nube di chaff nelle celle di riferimento alza la
  soglia e **maschera** i bersagli vicini; (2) al bordo del clutter (costa, bordo di un bosco) aumentano i falsi allarmi
  o si perdono bersagli. Nel gioco: perdita fissa `L_CFAR` più un termine di mascheramento se un'altra eco forte o il
  chaff cade a meno di `N_ref/2` celle in distanza.

### 1.8 Cenni bistatici

- Equazione **[A]** `[SKOL]`: `P_r = P_t·G_t·G_r·λ²·σ_B / ((4π)³ · R_t² · R_r² · L)`; le curve a S/N costante sono
  ovali di Cassini attorno a trasmettitore e ricevitore.
- `σ_B` RCS bistatica. Vicino alla **diffusione in avanti** (angolo bistatico ≈ 180°) vale `σ_FS ≈ 4π·A²/λ²` (A =
  sagoma proiettata), in un cono stretto di ampiezza ~λ/D, **indipendente dalla forma e dai RAM** **[A]** `[KNOTT]`.
  Esempio CALCOLO: sagoma di 20 m² a 150 MHz (λ = 2 m) → ~1300 m². Per la finestra 1983–89 è curiosità: nessun sistema
  bistatico operativo da modellare **[B]**.

### 1.9 Versione per il gioco (equazione radar)

**Costante del radar** pre-calcolata al caricamento:

    K_r = P_av · T_d · G² · λ² / ( (4π)³ · k · T_0 · F_n · L_sys )      [m²; poi SNR = K_r · σ · F⁴ / (R⁴ · L_var)]

Se i parametri non sono noti, **calibrarla** su una portata pubblicata `R_ref` contro `σ_ref` con Pd_ref:
`K_r = SNR_req(Pd_ref, Pfa, Swerling) · R_ref⁴ / σ_ref`. Le portate di Jane's per il PAR HAWK contro 3,0, 2,4 e 1,0 m²
seguono esattamente la legge `R ∝ σ^(1/4)` (scarto < 1 km) **CALCOLO [A]** su dati `[WP-HAWK]`: è la conferma che la
calibrazione è legittima.

Ad ogni passaggio del fascio sul bersaglio:
1. Visibilità: orizzonte e maschera del terreno (§2.2), tabellata → O(1).
2. `σ` dalla tabella del bersaglio per banda, azimut ed elevazione relativi (§4.5) → 2–6 letture e un'interpolazione.
3. `F⁴` multipath (§2.3) → un seno; `L_var` atmosfera e pioggia (§2.5) → una moltiplicazione.
4. `SNR = K_r · σ · F⁴ / (R⁴ · L_var)`; se c'è disturbo, `SNR = S / (N + J)` (§6.4).
5. Filtro Doppler (§3): se il bersaglio cade nel notch o in una velocità cieca → SNR ridotto o nullo.
6. `Pd` dalla forma chiusa (SW1/SW3) → un `pow` o un `exp`.
7. Estrazione: `u < Pd` con `u` da un generatore **a contatore** `hash(seme_missione, id_radar, id_bersaglio,
   n_scansione)`. Così il risultato non dipende dall'ordine di valutazione: determinismo e replay garantiti.

**Costo**: ~50 operazioni in virgola mobile per coppia radar-bersaglio **per passaggio del fascio**, non per tick. 30 radar
× 40 bersagli con scansioni da 3–10 s danno **meno di 1000 valutazioni al secondo**: trascurabile. I radar a scansione
elettronica (Patriot) hanno un "budget" di dwell: valutare al ritmo dei dwell, non a ogni tick.

**Parametri per il file dati del radar**: `f` [Hz] (o banda e intervallo d'agilità), `P_peak`, `P_av` o `duty`,
`G` [dBi], `θ_az`, `θ_el`, `livello lobi laterali` [dB], `F_n`, `L_sys`, `PRF` (o lista), `τ`, `rapporto di compressione`,
`n_impulsi o T_d`, `ω_scan` o `tempo di rivisita`, `settore`, `Pfa`, `logica M/N`, `tipo MTI/PD`, `velocità minima
rilevabile`, `quota antenna` sul terreno, oppure **(R_ref, σ_ref, Pd_ref)** per la calibrazione.

---

## 2. Propagazione

### 2.1 Orizzonte radar e terra di raggio 4/3

- Atmosfera standard: il gradiente di rifrattività (−40 N/km) curva i raggi; equivale a una Terra di raggio
  `k·a = 4/3 · 6371 km ≈ 8495 km` **[A]** `[ITU-453]` `[SKOL]`.
- Orizzonte tra antenna a quota `h_r` e bersaglio a quota `h_t` (metri, su terreno liscio) **[A]** `[SKOL]`:

      d = √(2·k·a·h_r) + √(2·k·a·h_t)  ≈  4,12 · (√h_r + √h_t)   [km, h in m]

- Esempi CALCOLO: antenna a 4 m e Prizrak a 100 m → **49,5 km**; a 3000 m → **234 km**. E-3 a 9000 m e bersaglio a
  100 m → **432 km**.
- Abbassamento apparente di un punto a distanza `x`: `Δh = x² / (2·k·a)` (a 50 km ≈ 147 m) **[A]**.

### 2.2 Mascheramento dal terreno con un DEM

**Modello fisico.** Lungo il profilo radar-bersaglio, per ogni campione a distanza `x`, altezza efficace
`h_eff(x) = h_DEM(x) + x·(D − x)/(2·k·a)` (curvatura). Il bersaglio è visibile se la retta radar-bersaglio passa sopra
tutti i campioni **[A]** `[ITU-526]`.

**Diffrazione oltre l'ostacolo** (lama di coltello singola, ITU-R P.526) **[A]** `[ITU-526]`:

    ν = h · √( 2·(d1 + d2) / (λ · d1 · d2) )        (h altezza dell'ostacolo sopra la retta; negativa se sotto)
    J(ν) = 6,9 + 20·log10( √((ν − 0,1)² + 1) + ν − 0,1 )  dB,  per ν > −0,78;  altrimenti 0

Valori CALCOLO: J(0) = 6,0 dB (raggio che sfiora la cresta: −6 dB in una via); J(1) = 13,9 dB; J(2) = 19,0 dB; J(5) =
26,8 dB. La perdita va **raddoppiata in dB** per l'andata e ritorno (F⁴). La diffrazione rende la scoperta dietro una
cresta **graduale**, più marcata alle frequenze basse (λ grande → ν piccolo): i radar VHF e UHF "vedono" un po' dietro
le colline, quelli in banda X no **[A]**. Per più creste: metodo di Deygout (somma delle perdite delle creste principali)
**[M]** `[ITU-526]`.

**Versione per il gioco.**
- Radar fissi: **pre-calcolare al caricamento** una tabella di maschera `ε_mask(az, r)`: per 1440 azimut (0,25°) e
  64–128 celle di distanza, l'angolo di elevazione minimo visibile e il `ν` massimo. ~100–200 mila valori per sito.
  Costo di consultazione: O(1).
- Radar mobili e aerei (E-3, caccia): marcia del raggio sul DEM con passo di 100–200 m, eseguita **solo al passaggio del
  fascio**; 1000–2000 campioni a 200 km. Con decine di coppie al secondo resta nel budget.
- Dalla stessa marcia si ottiene il `ν` massimo → perdita J(ν) senza costo aggiuntivo.

### 2.3 Multipath e lobi d'interferenza

Due raggi: diretto e riflesso dalla superficie. **Fattore di propagazione** **[A]** `[BLAKE]` `[SKOL]`:

    F = | 1 + ρ · D · exp(−j·Δφ) |,      Δφ ≈ 4π · h_r' · h_t' / (λ · R)   (terra piatta)
    F⁴ entra nell'equazione radar (andata e ritorno)

- `h_r'`, `h_t'` **altezze efficaci** sopra il piano tangente al punto di riflessione: `h' = h − d_i²/(2·k·a)`, con `d_i`
  distanza dell'antenna dal punto di riflessione (≈ `R·h_r/(h_r+h_t)` dal radar) **[A]** `[BLAKE]`.
- `ρ = ρ_0 · ρ_s`: `ρ_0` coefficiente di Fresnel (a radenza bassa tende a −1 per entrambe le polarizzazioni sul mare;
  per terreno 0,3–0,9 in modulo) **[A]** `[BLAKE]`; `ρ_s` rugosità (Ament) **[A]** `[AMENT]`:
  `ρ_s = exp( −2 · (2π · σ_h · sin ψ / λ)² )`, `σ_h` deviazione standard delle altezze, `ψ` angolo di radenza.
- `D` fattore di divergenza della Terra curva (≤ 1); ~1 a breve distanza **[A]** `[BLAKE]`.
- **Primo lobo** a elevazione `θ_1 ≈ λ / (4·h_r)`: PAR HAWK (λ = 0,4 m, h_r = 4 m) → **1,4°** CALCOLO. Sotto θ_1
  il bersaglio è nella **regione d'interferenza**: `F ≈ Δφ` e il segnale cala come `R⁻⁸` invece di `R⁻⁴`.
- Portata in regione d'interferenza (ρ = −1) **[A]** `[BLAKE]`: `R ≈ √( R_0 · 4π·h_r'·h_t'/λ )`, con `R_0` portata in
  spazio libero. È la ragione fisica della bassa quota.

**Rugosità e banda (CALCOLO, ψ = 0,2°, σ_h = 1 m)**: a 0,75 GHz `ρ_s ≈ 0,99` (il terreno è uno specchio per l'UHF); a
15 GHz `ρ_s ≈ 0,09` (il terreno è diffuso). Le bande basse soffrono di più il multipath a bassa quota **[A]**.

**Versione per il gioco**: una chiamata `sin` per coppia e passaggio. Valori di `ρ` per tipo di superficie nel file del
teatro **STIMA [B]**: mare calmo −1,0; mare mosso −0,5…−0,8 (secondo stato del mare e banda); pianura coltivata −0,5…−0,9
in UHF/L, −0,2…−0,5 in X; collina e bosco 0…−0,3. Tutti moltiplicati per `ρ_s` di Ament. Vicino all'orizzonte il modello
a due raggi non vale: sostituirlo con la diffrazione sferica (P.526) o, più semplicemente, con J(ν) del §2.2 calcolato
sulla curvatura **[M]** `[ITU-526]`.

### 2.4 Condotti e anomalie

- **Condotto di evaporazione** sul mare: strato di pochi metri a poche decine di metri (tipico 10–20 m alle medie
  latitudini) **[M]** `[ITU-834]` `[SKOL]`. Intrappola bene le bande X e Ku, parzialmente la S, non l'UHF e il VHF **[M]**.
  Effetto: radar navali e costieri vedono bersagli bassissimi **oltre l'orizzonte**; anche i ricevitori ESM.
- **Condotti di superficie e sopraelevati** (inversioni termiche notturne, avvezione di aria calda sul mare freddo):
  portate anomale di centinaia di km, "buchi" sopra il condotto **[M]** `[ITU-834]`.
- **Subrifrazione** (k < 4/3): orizzonte più corto **[M]** `[ITU-453]`.

**Versione per il gioco [B]**: un parametro meteo per zona: `k` efficace (1,0–2,0, default 4/3) e, sul mare, `h_duct`
(0–40 m). Se radar e bersaglio sono entrambi sotto `h_duct` e `f ≥ 3 GHz`, sostituire la perdita oltre l'orizzonte con
un'attenuazione di 0,1–0,5 dB/km (propagazione guidata) **STIMA [B]**. Da tarare con un modello parabolico offline (es.
codici della famiglia AREPS/TEMPER) se servirà: **lacuna**.

### 2.5 Attenuazione atmosferica e da pioggia

**Gas (ossigeno e vapore)**, livello del mare, 7,5 g/m³, una via **[M]** (lettura delle curve `[ITU-676]` `[BLAKE]`):

| Banda | f | γ_gas (dB/km, una via) |
|---|---|---|
| UHF | 0,75 GHz | ~0,006 |
| S | 3 GHz | ~0,007 |
| C | 5,5 GHz | ~0,008 |
| X | 10 GHz | ~0,011 |
| Ku | 15 GHz | ~0,02–0,03 |

La densità cala con la quota (scala ~2 km per il vapore, ~6–8 km per l'ossigeno): su percorsi obliqui l'attenuazione
**satura**. Per un radar di sorveglianza in banda S a 300 km a elevazione ~0° la perdita totale andata-ritorno è di
**2–3 dB** **[M]** `[BLAKE]`. Versione per il gioco: tabella pre-calcolata `L_gas(banda, elevazione, R)` con 8 × 16 × 32
valori, integrata offline con `γ(h) = γ_0·exp(−h/H)`.

**Pioggia**, ITU-R P.838-3: `γ_R = k · R^α` [dB/km, una via], `R` intensità [mm/h] **[A]** `[ITU-838]`. Coefficienti
calcolati in questa sessione con le formule di regressione della raccomandazione (implementazione `[ITUR-PY]`;
controllo: a 10 GHz `k_H = 0,01217`, `α_H = 1,2571`, identici alla tabella `[ITU-838]`) **CALCOLO [A]**:

| Banda | f (GHz) | k_H | α_H | γ a 4 mm/h | γ a 16 mm/h | γ a 50 mm/h |
|---|---|---|---|---|---|---|
| UHF | 0,75 | 2,5·10⁻⁵ | 0,959 | 0,0001 | 0,0004 | 0,001 |
| L | 1,3 | 3,5·10⁻⁵ | 0,998 | 0,0001 | 0,0005 | 0,002 |
| S | 3,0 | 1,39·10⁻⁴ | 1,232 | 0,0008 | 0,004 | 0,017 |
| C | 5,5 | 3,9·10⁻⁴ | 1,650 | 0,004 | 0,038 | 0,25 |
| X | 10 | 0,0122 | 1,257 | 0,07 | 0,40 | 1,66 |
| Ku | 15 | 0,0448 | 1,123 | 0,21 | 1,01 | 3,63 |

Valori in dB/km **una via**: per il radar raddoppiare. Esempio CALCOLO: 20 km di pioggia moderata (4 mm/h) in banda X
costano 2 × 20 × 0,07 = **2,8 dB** (portata −15%); in banda Ku 8,5 dB (−39%); in banda S e sotto, nulla. Un temporale
(50 mm/h) su 10 km toglie 33 dB in banda X: il radar è cieco oltre la cella. La pioggia produce anche **clutter di
volume** (eco della pioggia), trattato nel §3.1.

**Versione per il gioco**: per ogni cella meteo con intensità `R_i`, lunghezza della corda attraversata `ℓ_i` →
`L_rain = 2 · Σ k·R_i^α·ℓ_i`. `k` e `α` pre-calcolati per ogni radar al caricamento. Costo: una marcia sul reticolo
meteo, condivisibile con quella del DEM.

---

## 3. Clutter e Doppler

### 3.1 Riflettività del terreno e del mare

**Definizione**: `σ_c = σ_0 · A_c`, `A_c = R · θ_az · (c·τ/2) · sec ψ` (area della cella illuminata a radenza bassa)
**[A]** `[SKOL]`. Il clutter compete con il bersaglio come una RCS nella stessa cella di distanza e Doppler.

**Terreno, modello a γ costante**: `σ_0 = γ · sin ψ` **[A]** `[BART]` `[MW-LAND]`. Valido per radenza medie (Barton:
20–60°, 1–10 GHz); a radenza molto bassa (< 2°) sovrastima e serve un modello empirico (Billingsley) **[A]** `[MW-LAND]`
`[BILL]`. Valori di `γ` **[B]** (ordine di grandezza dei testi; un solo punto verificato: "Urban" a 10 GHz e 20° dà
σ_0 = 0,108, cioè γ ≈ −5 dB, `[MW-LAND]`):

| Terreno | γ (dB) | Note |
|---|---|---|
| Montagne aspre, città | −5 | |
| Colline boscose | −10 | |
| Boschi, colline ondulate | −12…−15 | |
| Campi coltivati | −15 | |
| Deserto, pianura | −20…−25 | |
| Superficie liscia (lago, pista) | −30 | specchio: la maggior parte va nel multipath |

Dipendenza dalla frequenza: debole, circa +0…+5 dB per decade **[B]** `[BART]`.

**Radenza molto bassa (radar terrestri)**: il clutter è "a macchie" (solo le facce rivolte al radar) ed è spesso
espresso come `σ_0·F⁴` medio: −20…−40 dB in campagna a bassa rilievo **[M]** `[BILL]`. Proposta **[B]**: usare la stessa
maschera del DEM (§2.2): le celle visibili rendono clutter con `γ` del tipo di terreno, quelle in ombra no.

**Mare, modello NRL** (Gregers-Hansen e Mittal, 2012; 0,5–35 GHz, stato del mare 0–6, radenza 0,1–60°, scarto medio
2,2–2,6 dB) **[M]** `[MW-SEA]` `[NRL-SEA]`:

    σ_0(dB) = c1 + c2·log10(sin ψ) + (27,5 + c3·ψ)·log10(f_GHz)/(1 + 0,95·ψ)
              + c4·(1 + SS)^(1/(2 + 0,085·ψ + 0,033·SS)) + c5·ψ²       (ψ in gradi)
    H: c1 = −73,0  c2 = 20,78  c3 = 7,351  c4 = 25,65  c5 = 0,0054
    V: c1 = −50,79 c2 = 25,93  c3 = 0,7093 c4 = 21,58  c5 = 0,00211

Coefficienti riportati dalla letteratura secondaria, **non riletti sul rapporto originale [B]**; i valori ottenuti
sono coerenti con le tabelle classiche (CALCOLO, banda X, stato del mare 3, ψ = 1°: −43 dB in H, −41 dB in V;
Nathanson dà valori dello stesso ordine). Tabella CALCOLO per il gioco (dB, polarizzazione H, ψ = 0,5° / 1° / 5°):

| Banda | SS 1 | SS 3 | SS 5 |
|---|---|---|---|
| S (3 GHz) | −70 / −65 / −56 | −57 / −53 / −45 | −48 / −44 / −38 |
| C (5,5 GHz) | −64 / −61 / −53 | −51 / −48 / −42 | −42 / −39 / −35 |
| X (10 GHz) | −59 / −56 / −50 | −46 / −43 / −39 | −37 / −35 / −33 |

**Pioggia (clutter di volume)**: `η = 7·10⁻¹² · f⁴ · R^1,6` m²/m³ (f in GHz, R in mm/h), approssimazione classica
**[M]** `[NATH]` `[SKOL]`. Cresce con f⁴: la pioggia "brilla" in banda X e Ku, quasi invisibile in banda S e sotto.

**Versione per il gioco**: tabelle `σ_0(banda, tipo_terreno, ψ)` di 6 × 10 × 16 valori e `σ_0(banda, SS, ψ, pol)` per il
mare. Il clutter in una cella è calcolato **solo** per la cella del bersaglio (e, per i radar aviotrasportati, per la
sua cella Doppler). Non serve una mappa completa del clutter, salvo per la resa grafica dello schermo PPI (che può usare
la stessa tabella su una griglia rada).

### 3.2 MTI e velocità cieche

- MTI a due o tre impulsi: cancella gli echi a Doppler nullo. Risposta del cancellatore a due impulsi
  **[A]** `[SKOL]`: `|H(f_d)| = 2·|sin(π·f_d / PRF)|`.
- **Velocità cieche**: `v_b = n · λ · PRF / 2`, n = 1, 2, ... **[A]** `[SKOL]`. Esempi CALCOLO: λ = 0,4 m (UHF, PAR
  HAWK), PRF 800 Hz → **160 m/s**; PRF 667 Hz → 133 m/s. In banda S con PRF 300 Hz → 15 m/s (inaccettabile, servono
  PRF scaglionate).
- **PRF scaglionate** (staggered): spostano la prima velocità cieca a multipli alti; residui di cecità del 10–20% su
  bande strette **[M]** `[SKOL]`.
- **Velocità minima rilevabile** (MDV): metà larghezza del notch attorno a zero; per i radar terrestri dell'epoca
  ~10–30 m/s di velocità radiale **[B]** `[STIM]`.
- **Miglioramento del rapporto segnale/clutter** (MTI improvement factor) 20–40 dB per gli MTI digitali degli anni '80
  **[M]** `[SKOL]`.

**Per il gioco**: se `|v_r| < MDV` oppure `|v_r − v_b,n| < MDV` → SNR ridotto del fattore `|H|²` (non azzerato, la
risposta è continua). Il PAR HAWK ha MTI digitale dalla fase I **[M]** `[WP-HAWK]` `[MOBRAD]`.

### 3.3 Radar a impulsi Doppler: PRF bassa, media, alta

Ambiguità **[A]** `[STIM]` `[RICH]`:
- distanza non ambigua `R_u = c / (2·PRF)`;
- velocità non ambigua (intervallo totale) `Δv_u = λ · PRF / 2`, cioè ±λ·PRF/4.

| Regime | PRF tipica | Distanza | Velocità | Uso |
|---|---|---|---|---|
| Bassa (LPRF) | 0,25–4 kHz | non ambigua | molto ambigua | scoperta a grande distanza, mappatura; inadatta al look-down |
| Media (MPRF) | 8–30 kHz (banda X) | ambigua | ambigua | caccia: tutti gli aspetti; risolve con 3 su 8 PRF |
| Alta (HPRF) | 100–300 kHz (banda X) | molto ambigua | non ambigua | caccia e AWACS: grandi distanze di fronte |

Fonti **[A]** `[STIM]`. Esempi CALCOLO: per avere velocità non ambigue fino a ±1000 m/s servono 133 kHz in banda X e 41
kHz in banda S; a 10 kHz la distanza non ambigua è 15 km.

### 3.4 Look-down, spettro del clutter e notch Doppler

Spettro del clutter visto da un radar che vola a velocità `v_p` **[A]** `[STIM]`:
- **clutter del lobo principale** (MLC) a `f_MLC = 2·v_p·cos θ_ML / λ` (θ_ML angolo tra la direzione di volo e il
  fascio); larghezza `Δf ≈ 2·v_p·sin θ_ML·θ_az / λ`;
- **clutter dei lobi laterali**: tutto l'intervallo `±2·v_p/λ`, più debole;
- **linea di quota** (eco del terreno sotto l'aereo) a Doppler ≈ 0.

**Il notch.** Il radar sopprime il MLC con un filtro (notch) largo almeno quanto il MLC più un margine. Un bersaglio
con velocità radiale **rispetto al terreno** vicina a zero ha lo stesso Doppler del terreno dietro di lui → cade nel
notch e **sparisce**. Condizione **[A]** `[STIM]`:

    | v_t · cos(β) | < v_n          β = angolo tra velocità del bersaglio e linea di vista; v_n = semi-larghezza del notch

Semi-ampiezza dell'aspetto "cieco" attorno a 90°: `Δβ = asin(v_n / v_t)`. CALCOLO:

| v_n (m/s) | v_t = 200 m/s | 250 m/s | 300 m/s |
|---|---|---|---|
| 10 | ±2,9° | ±2,3° | ±1,9° |
| 15 | ±4,3° | ±3,4° | ±2,9° |
| 25 | ±7,2° | ±5,7° | ±4,8° |

Valori di `v_n` non pubblicati per i radar reali: **STIMA [B]** 10–30 m/s (include il filtro dei veicoli terrestri,
"ground moving target rejection"). Larghezza intrinseca del MLC per un E-3 a 180 m/s e fascio di ~1° di fianco: ~3 m/s
CALCOLO: il limite vero è il filtro dei veicoli, non la fisica del clutter **[B]**.

- **Vale per tutti** (visione §5.1): radar aviotrasportati a impulsi Doppler (E-3, F-15, F-16, MiG-29, Su-27), illuminatori
  CW (HAWK HPI e CWAR), cercatori semiattivi Doppler (HAWK, AIM-7F/M, R-27R) **[A]** `[STIM]`.
- **Non vale** per radar a impulsi senza Doppler (molti radar di scoperta terrestri): il "beaming" li influenza solo tramite
  l'MTI (velocità radiale nulla = soppresso), effetto analogo ma con MDV diversa **[A]**.
- **HPRF e coda**: un bersaglio che si allontana più lentamente del radar cade nel clutter dei lobi laterali; la HPRF vede
  bene di fronte, male di coda **[A]** `[STIM]`.

**Per il gioco**: calcolare `v_r` del bersaglio rispetto al terreno nel punto del bersaglio (non rispetto al radar).
Se il radar è a terra la regola è la stessa con `v_p = 0`. Costo: un prodotto scalare.

---

## 4. RCS

### 4.1 Dipendenza dalla frequenza

Parametro `k·a = 2π·a/λ` (a = dimensione caratteristica) **[A]** `[KNOTT]` `[SKOL]`:
- **Rayleigh** (`k·a ≪ 1`): `σ ∝ f⁴` (sfera: `σ ≈ 9π·a²·(k·a)⁴`). Riguarda dettagli piccoli (antenne, punte) alle bande
  basse.
- **Risonanza** (`k·a ≈ 1–10`): oscillazioni, picchi fino a ~4 volte il valore ottico (sfera a `k·a ≈ 1`). Il VHF
  contro un aereo da caccia: le sagomature non funzionano e i RAM sottili non assorbono (dossier 01 §4.3) **[A]**.
- **Ottica** (`k·a ≫ 10`): riflessione speculare (`σ = 4π·A²/λ²` per una lastra piana di area A vista di fronte, cresce
  con f²), diffrazione di bordi e punte (Ufimtsev, PTD), onde rampanti. Una forma stealth lavora qui: allontana i lobi
  speculari dalle direzioni di minaccia **[A]** `[KNOTT]`.

### 4.2 Fluttuazione

Si veda il §1.5. Due fatti in più **[A]** `[SKOL]` `[KNOTT]`:
- La decorrelazione in frequenza avviene in `Δf ≈ c / (2·L)` (L lunghezza radiale del bersaglio): 15 m → 10 MHz.
  Un radar ad agilità più larga di così vede impulsi indipendenti (SW2/SW4).
- La decorrelazione in angolo avviene in `Δθ ≈ λ / (2·L)`: in banda X e 15 m, 0,06°: anche un aereo stabile fluttua da
  una scansione all'altra.

### 4.3 Cavità aperte: baie e prese d'aria

- Una cavità chiusa da un fondo riflettente (compressore, fondo della baia) restituisce l'energia entrata
  dall'apertura con molte riflessioni; l'eco si stima con l'area dell'apertura **[A]** `[KNOTT]`:
  `σ_cav ≈ 4π·A_ap²/λ²` vicino all'asse, che cade con l'angolo come il diagramma dell'apertura (larghezza ~λ/D).
  Oltre l'asse, il contributo è diffuso su un ampio cono e circa costante **[M]** `[KNOTT]`.
- Esempio CALCOLO: apertura di una presa di 0,4 m² in banda X (λ = 3 cm) → `4π·0,16/0,0009 ≈ 2200 m²` sull'asse senza
  trattamento. Il condotto a S e il RAM interno (dossier 01 §7.8) servono a togliere 20–30 dB: ogni rimbalzo sul RAM
  toglie il suo coefficiente di riflessione **[B]**.
- Baia aperta: cavità profonda e larga, risonante su molte frequenze; i moltiplicatori ×30–100 del dossier 01 §7.9 sono
  coerenti con questa fisica **[B]**.

### 4.4 Come interpolare la tabella del dossier 01

La tabella 01 §7.9 dà intervalli per settore e banda. Proposta **[B]**:

1. **Valore centrale**: media geometrica dell'intervallo (es. 0,02–0,05 → 0,032 m²). La dispersione del settore entra
   nella fluttuazione, non nel valore medio.
2. **Frequenza**: interpolare **in dB e in log10(f)** tra le bande della tabella. CALCOLO con le medie geometriche:

   | Settore | 0,75 GHz (PAR HAWK) | 3,1 GHz (E-3) | 5,5 GHz (Patriot) |
   |---|---|---|---|
   | Frontale | 0,27 m² | 0,07 m² | 0,042 m² |
   | Laterale (60°–120°) | 2,3 m² | 1,0 m² | 0,55 m² |
   | Picco al traverso (90° ±2°) | 20 m² | 17 m² | 14 m² |

3. **Angolo**: base continua più picchi.
   - Base `σ_base(az, el)` su griglia di 10° in azimut e 10° in elevazione, in dB, interpolata con spline cubica
     periodica (Catmull-Rom) in azimut e lineare in elevazione. Simmetria sinistra-destra.
   - Picchi come lobi **sommati in potenza**: `σ = σ_base + Σ_k σ_k · exp(−½·((az − az_k)/w_k)²) · g_k(el)`, con
     `az_k` = ±48° (bordi d'attacco), ±90° (fianchi), ±132° (bordi d'uscita), `w_k ≈ 1–2°` (ampiezza della tabella;
     il lobo fisico è più stretto, λ/L, ma va mediato sulla risoluzione del modello), `g_k` attenuazione in elevazione.
   - Elevazione oltre ±30°: fattore 3–10 del dossier 01, raccordato in modo continuo (es. lineare in dB tra 10° e 30°).
4. **Configurazioni**: moltiplicatori e addendi del dossier 01 applicati in **potenza** per settore (baie, carrello,
   piloni, RAM danneggiato).
5. **Pre-calcolo**: al caricamento della missione, per ogni banda effettivamente presente (5–8 bande), costruire la
   tabella 36 × 19 di `σ_base` e la lista dei picchi. Costo per consultazione: una spline, 4–6 esponenziali. Le
   configurazioni cambiano raramente: ricalcolare solo al cambio (baia che si apre).

**Esempio di uso del "picco in virata"** (visione §6): in virata a 60° di inclinazione, un radar al traverso vede il
ventre o il dorso, cioè elevazioni relative di ±60°: RCS ×3–10. Il modello lo produce da solo se l'elevazione è calcolata
nel riferimento dell'aereo.

---

## 5. Firma IR e scoperta IR

### 5.1 Modello di firma

Intensità radiante in una banda [W/sr] **[A]** `[HUD]`:

    I = Σ_superfici  ε_i · M_band(T_i) · A_proj,i / π   +   I_pennacchio

- `M_band(T)` emittanza del corpo nero nella banda = `σ_SB·T⁴ · frazione(T, banda)`. Frazioni CALCOLO (integrale di
  Planck) **[A]**:

  | T (K) | 3–5 µm | 8–12 µm |
  |---|---|---|
  | 288 | 1,0% | 25% |
  | 330 | 2,4% | 28% |
  | 400 | 6,5% | 29% |
  | 600 | 23% | 21% |
  | 800 | 34% | 14% |
  | 900 | 36% | 11% |

- **Parti calde dell'ugello** (700–900 K, viste da dietro): CALCOLO con ε = 0,9 e area proiettata 0,5 m²:
  **590 W/sr a 700 K, 1130 a 800 K, 1910 a 900 K** in 3–5 µm. Ordine di grandezza dei motori militari senza
  postbruciatore **[B]**. Visto di fronte l'ugello è nascosto: resta il pennacchio.
- **Pennacchio**: CO₂ e H₂O caldi emettono soprattutto a 4,2–4,5 µm (CO₂) e 2,7 µm. La CO₂ dell'atmosfera assorbe al
  centro della banda: arriva lontano solo il "bordo rosso" a 4,4–4,6 µm **[A]** `[HUD]` `[PAT-5282013]`. Con
  postbruciatore il pennacchio domina in tutti gli aspetti **[A]**.
- **Riscaldamento aerodinamico**: temperatura di parete `T_w = T_a · (1 + r·(γ−1)/2 · M²)`, `r ≈ 0,85`, `γ = 1,4`
  **[A]** `[HUD]`. CALCOLO: Mach 0,9 al livello del mare (288 K) → **328 K** (+40 K); Mach 0,9 a 223 K → 254 K;
  Mach 1,5 in stratosfera (217 K) → 300 K; Mach 2 → 364 K.
- **Contrasto in 8–12 µm**: CALCOLO, 10 m² di pelle a 328 K su fondo a 288 K, ε = 0,9 → ~240 W/sr. Un aereo veloce a
  bassa quota è luminoso in banda lunga anche a motori ridotti. Un ugello stealth (schermato, raffreddato) non riduce
  questa componente.
- **Proposta per il Prizrak [B]**: tabella `I(banda, aspetto, regime motore, Mach, quota)` precalcolata offline da
  poche superfici (ugelli, pennacchio, pelle anteriore, pelle laterale), come per la RCS.

### 5.2 Trasmittanza atmosferica

- Modello per bande **[M]** `[HUD]` `[DTIC-LOWTRAN]`: `τ(R) = τ_mol(R, w) · exp(−β_aer · R)`.
  - **Molecolare**: assorbimento di H₂O e CO₂. In una banda larga non è esponenziale (righe sature): una forma
    `τ_mol = exp(−(a·w·R)^b)` con `b ≈ 0,5–0,7` riproduce bene le curve LOWTRAN; `w` acqua precipitabile per km.
    Coefficienti da tarare offline: **lacuna**.
  - **Aerosol** (foschia) da visibilità `V` [km] con la relazione di Kruse **[M]** `[KRUSE]`:
    `β_aer(λ) = (3,912 / V) · (0,55/λ_µm)^q`, `q = 1,6` se V > 50 km, `1,3` se 6 < V < 50, `0,585·V^(1/3)` se V < 6.
    CALCOLO: V = 23 km → 0,013/km a 4 µm, 0,004/km a 10 µm; V = 5 km → 0,11/km e 0,04/km.
- **Regola qualitativa** **[M]** `[DTIC-LOWTRAN]` `[PAT-5282013]`: l'umidità alta penalizza soprattutto 8–12 µm; la
  foschia penalizza di più 3–5 µm. Aria secca e fosca favorisce 8–12; aria limpida e umida favorisce 3–5.
- **Ordine di grandezza** del coefficiente medio di estinzione su 10–20 km al livello del mare **STIMA [B]**:
  0,05–0,15/km in inverno secco, 0,15–0,3/km in estate umida; in quota (> 6 km) < 0,02/km.
- **Nubi**: estinzione 10–100/km: un sensore IR **non vede attraverso** una nube (visione §9, dossier 02 §2.2) **[A]**.
  Pioggia: 0,3–1/km **[B]**.

**Per il gioco**: tabella `τ(banda, quota media, R)` per ogni stato meteo della missione, pre-calcolata (16 × 32 × 2
valori); test booleano di intersezione con le nubi lungo la linea di vista.

### 5.3 Portata di un IRST o di un cercatore

Il sensore rivela il **contrasto** di irradianza **[A]** `[HUD]`:

    E = ΔI · τ(R) / R²        scoperta se  E ≥ SNR_req · NEI

`ΔI = I_bersaglio − L_fondo·A_proj` (contrasto rispetto al cielo o al terreno), `NEI` irradianza equivalente di rumore
del sensore [W/m²]. Si risolve per R (iterazione o bisezione, oppure tabella).

**Calibrazione**: come per il radar, si fissa `NEI·SNR_req` dalla portata di specifica. Esempio **CALCOLO [B]**:
OLS-27 "50 km in coda" (dossier 02 §2.1) assunto su 1000 W/sr con β = 0,05/km. Allora:

| I (W/sr) | β = 0,05/km | β = 0,15/km | β = 0,3/km | β = 1/km (foschia densa) |
|---|---|---|---|---|
| 1000 | 50 km | 26 km | 16 km | 6,6 km |
| 300 | 38 | 21 | 13 | 5,7 |
| 100 | 28 | 16 | 11 | 4,9 |
| 30 | 19 | 12 | 8,5 | 4,0 |

Lettura: l'atmosfera conta più della firma. Raddoppiare la firma porta pochi km in aria umida.

**Per il gioco**: per ogni coppia sensore IR–bersaglio, una consultazione di `I` (tabella), una di `τ`, un confronto.
Il campo di ricerca e il tempo di ciclo (dossier 02 §2.1) decidono quando si fa il controllo. Fondo: cielo freddo
(contrasto alto) o terreno caldo (contrasto basso), dal vettore di vista.

---

## 6. Guerra elettronica

### 6.1 RWR ed ESM: il vantaggio della via singola

Potenza ricevuta da un ricevitore passivo (una sola via) **[A]** `[ADAMY]` `[SCHL]`:

    P_i = P_t · G_t(direzione) · G_i · λ² / ( (4π)² · R² · L_i )       portata  R_i = √( P_t·G_t·G_i·λ² / ((4π)²·S_min·L_i) )

- Il radar dipende da `R⁻⁴`, il ricevitore da `R⁻²`: chi ascolta vede il radar molto prima di essere visto **[A]**.
- Sensibilità tipiche **[M]** `[ADAMY]`: RWR a cristallo video −40…−50 dBm (grande banda, nessun oscillatore); ESM
  supereterodina −60…−80 dBm (banda stretta, scansione in frequenza). Sensibilità della Beryoza: **non trovata**
  (lacuna; dossier 02 §4.1 ne dà la dinamica di 30 dB).
- Esempio CALCOLO [B] (Patriot, potenza di picco 10–100 kW secondo la fonte, G = 40,7 dB; RWR −45 dBm, 0 dBi, 3 dB di
  perdite): lobo principale **190–600 km** (oltre l'orizzonte: conta l'orizzonte); lobi laterali a −30 dB: 6–19 km; a
  −40 dB: 2–6 km. Lo stesso Patriot vede il Prizrak di fronte a ~70–130 km (§9.4). Il Prizrak sente il fascio principale
  ben prima, ma i lobi laterali solo da vicino: **un radar che non lo sta guardando è quasi muto**.
- Viceversa (visione §5.3): un radar d'attacco sovietico di 20 kW di picco e 33 dB di guadagno (STIMA) è intercettato
  sul lobo principale da un ESM NATO (−60 dBm, 10 dBi) a ~1070 km (molto oltre l'orizzonte: conta l'orizzonte) e sui lobi
  laterali a −25 dB a ~60 km, a 10 GHz con 3 dB di perdite CALCOLO [B]. Corretto il 6/11/2026: qui c'era scritto ~700 e ~40 km,
  che la formula sopra non dà.

**Per il gioco**: il RWR/ESM riceve ogni emettitore a ogni tick in cui il fascio lo illumina (o in cui il lobo laterale
supera la soglia). Il calcolo è lo stesso del radar, una via sola; orizzonte e maschera del terreno si riusano.
Parametri: `banda coperta`, `S_min`, `settori e precisione` (dossier 02 §4.1), `libreria` (con errori), `tempo di
identificazione`.

### 6.2 Disturbo di rumore: barrage e spot

- **Spot**: tutta la potenza nella banda del radar (pochi MHz). Efficace ma battuto da agilità di frequenza **[A]**
  `[SCHL]`.
- **Barrage**: potenza distribuita su una banda larga `B_j` (centinaia di MHz): solo la frazione `B_r/B_j` entra nel
  ricevitore **[A]** `[SCHL]`.
- **Sweep** / a passi: come l'Azaliya del Mi-8PPA, che scandisce la banda a passi di 240 MHz con permanenze variabili
  **[M]** `[16VA-MI8]`. Modello: barrage con ciclo di presenza < 1.

### 6.3 Disturbo d'inganno

- **RGPO** (range gate pull-off): il ripetitore cattura la finestra in distanza ripetendo l'eco più forte e la trascina
  via (ritardo crescente, poi spegnimento). Il radar perde la traccia e deve riacquisire **[A]** `[SCHL]` `[ADAMY]`.
- **VGPO** (velocity gate pull-off): lo stesso in Doppler, contro radar e cercatori Doppler/CW **[A]** `[SCHL]`.
- **False tracce**: copie ritardate dell'eco; nel fascio principale con poca potenza, nei lobi laterali con molta **[A]**.
- **Inganno angolare** (cross-eye, modulazione inversa del guadagno contro radar a scansione conica): rompe l'aggancio
  angolare; i radar monopulso sono molto più resistenti **[A]** `[SCHL]`. Il Siren' sovietico agiva sull'aggancio
  angolare di radar di tiro e cercatori semiattivi **[B]** (dossier 02 §4.2).
- J/S per un ripetitore coerente: il segnale ripetuto ottiene lo stesso guadagno di elaborazione dell'eco vero, quindi
  conta il **J/S grezzo** (vedi §6.4) **[A]** `[SCHL]`.
- **Difese (ECCM)** **[M]** `[SCHL]`: inseguimento del fronte d'onda in salita (leading edge) contro RGPO; controllo di
  coerenza distanza/velocità (la derivata della distanza deve coincidere col Doppler) contro RGPO+VGPO non coordinati;
  agilità di frequenza da impulso a impulso contro il "pull-in" (il ripetitore non può anticipare un impulso di cui non
  conosce la frequenza).

**Modello di gioco [B]**: macchina a stati del radar inseguitore: `TRACCIA → CATTURATO (se J/S > J/S_cattura, 0–10 dB
secondo ECCM) → TRASCINATO (velocità di trascinamento entro i limiti del filtro) → PERSO (allo sgancio) → RIACQUISIZIONE
(tempo 2–10 s secondo radar)`. Probabilità di riuscita per ciclo come funzione logistica di `J/S − J/S_cattura` e delle
ECCM del radar, non un dado arbitrario.

### 6.4 Formula J/S e burn-through

**Autoprotezione (SSJ)**, disturbo dalla stessa direzione del bersaglio, rumore in banda `B_j` **[A]** `[SCHL]`
`[ADAMY]`. In forma di energia (vale anche per radar a compressione e Doppler):

    S/J = P_av · T_d · G_r · σ · B_j / ( 4π · P_j · G_j · R² · L_s )
    burn-through:  R_bt = √( P_av · T_d · G_r · σ · B_j / ( 4π · P_j · G_j · L_s · SNR_req ) )

- `P_j·G_j` ERP del disturbatore, `L_s` perdite che colpiscono il solo segnale. Il rumore del disturbo non riceve il
  guadagno d'integrazione del radar; l'eco sì.
- Conseguenze chiave **[A]**: `R_bt ∝ √σ`. **Stealth e disturbo si sommano**: a parità di disturbatore, una RCS 100 volte
  più piccola riduce di 10 volte la distanza di burn-through. E `R_bt ∝ √B_j`: un radar ad agilità che costringe al
  barrage largo paga meno.

**Scorta a distanza (SOJ)** dai lobi laterali, disturbatore a distanza `R_j` dal radar e lobo laterale `G_sl`
**[A]** `[SCHL]`:

    R_bt⁴ = P_av · T_d · G_r · σ · R_j² · B_j / ( 4π · P_j · G_j · G_sl · L_s · SNR_req )

Il radar difende con lobi laterali bassi, cancellatori e soppressori di lobo laterale (SLC, SLB) **[A]** `[SCHL]`.

**Rivelazione del disturbo**: il radar disturbato vede una "striscia" (strobo) nella direzione del disturbatore.
Rapporto disturbo/rumore termico **[A]**:  `J/N = P_j·G_j·G_r·λ² / ((4π)²·R²·B_j·k·T_0·F_n)`. Esempio CALCOLO [B]:
400 W di ERP su 500 MHz contro il Patriot (G = 40,7 dB, F_n = 5 dB) a 100 km nel lobo principale → **J/N ≈ +31 dB**.
Disturbare si vede a centinaia di km: è la "scelta pesante" della visione §5.2. Più radar sullo stesso strobo
triangolano la posizione.

### 6.5 Disturbo dai lobi laterali, home-on-jam, agilità di frequenza

- **Lobi laterali**: il disturbo entra con `G_sl`; tipico −20…−30 dB per antenne a riflettore degli anni '60–'70,
  −35…−45 dB per schiere e riflettori a lobi bassi (E-3, Patriot) **[B]** `[SKOL]`. Il disturbatore di scorta copre una
  direzione larga; il bersaglio vero deve restare **dentro** il cono dei lobi laterali del radar per essere coperto.
- **Home-on-jam (HOJ)**: quando il disturbo nasconde la distanza, il missile insegue l'angolo della sorgente di rumore,
  che è un'ottima sorgente per la navigazione proporzionale (§7.1). Il disturbatore di autoprotezione **diventa un
  bersaglio migliore** **[A]** `[SCHL]`. Disponibile su missili semiattivi e a comando dell'epoca (HAWK migliorato,
  Patriot, AIM-7F/M) **[B]** (dettagli per missile nel dossier sui radar NATO).
- **Agilità di frequenza**: il Patriot è descritto come radar G/H (4–8 GHz) ad agilità di frequenza **[M]** `[RT-PAT]`.
  Effetti: obbliga al barrage su tutta la banda d'agilità; rende SW2/SW4 la fluttuazione (§1.5); blocca i ripetitori
  "anticipatori".

### 6.6 Chaff

- **Dipolo a mezz'onda**: lunghezza λ/2. RCS massima ~0,86·λ² (di traverso); **media su orientazioni casuali
  ≈ 0,15·λ²** **[A]** `[PAT-5212488]` `[SKOL]`.
- **Nube**: `σ_nube ≈ 0,15 · N · λ²` per N dipoli risonanti non mascherati **[M]** `[PAT-5212488]`. CALCOLO:

  | Banda | 10⁵ dipoli risonanti | 10⁶ dipoli risonanti |
  |---|---|---|
  | S (3 GHz) | 150 m² | 1500 m² |
  | C (5,5 GHz) | 45 m² | 450 m² |
  | X (10 GHz) | 14 m² | 135 m² |

  Una cartuccia contiene dipoli tagliati su più lunghezze: solo una frazione è risonante a una banda data. Numero di
  dipoli nelle cartucce PPR-26 e APP-50: **non trovato** (lacuna, già nel dossier 03 §9).
- **Fioritura**: decine o centinaia di millisecondi; i chaff "a fioritura rapida" nascono proprio perché i radar usavano
  il tempo di fioritura per riconoscere il chaff **[M]** `[PAT-5212488]`.
- **Caduta**: ~0,3 m/s al livello del mare per fibra di vetro alluminata, più veloce in quota **[M]** `[PAT-5212488]`.
- **Decelerazione**: la nube perde la velocità dell'aereo in ~0,1–0,5 s e poi si muove col vento **[B]**.
- **Dispersione**: il volume cresce col vento e la turbolenza; quando la nube supera la cella di risoluzione, la RCS per
  cella cala come `V_cella/V_nube` **[M]** `[DTIC-CHAFF]`.
- **Contro radar Doppler**: dopo la decelerazione il chaff ha Doppler del vento → nel notch insieme al clutter. È utile
  contro un radar Doppler **solo se** anche il bersaglio è nel notch (manovra a 90°) o nel primo istante dopo il lancio.
  Contro radar a impulsi semplici e inseguitori in distanza (RGPO naturale) funziona **[M]** (dossier 03, `[STIM]`).

**Per il gioco**: ogni nube è un oggetto con `N_eff(banda)`, posizione, velocità (esponenziale verso il vento con τ ≈
0,3 s), raggio crescente (`r = r_0 + k_d·√t`, STIMA), vita di alcuni minuti. Contribuisce alla cella del bersaglio se cade
nella stessa cella distanza-angolo-Doppler; può catturare la finestra del radar inseguitore con la stessa macchina a stati
del §6.3.

### 6.7 Bengala contro cercatori IR dell'epoca ed esche

- **Bengala MTV** (magnesio-teflon-viton): corpo grigio a ~2000 K, emissione massima a ~1,5 µm, molto più forte in 1–3
  µm che in 3–5 µm **[M]** `[HUD]`. Il rapporto tra le due bande è la base della discriminazione a due colori.
- Intensità, tempo di salita e durata dei bengala sovietici e NATO: **non trovati** (lacuna, già nel dossier 03 §9).
  **STIMA [B]**: picco di alcuni kW/sr in 3–5 µm, salita 0,1–0,2 s, durata 3–5 s, decelerazione forte (resistenza
  aerodinamica) e caduta.
- **Cercatori** (dettagli nel dossier 03): AIM-9L (dal 1977 circa) senza logica anti-bengala; AIM-9M (dal 1982–83) con
  rifiuto per spettro e cinematica; Stinger di base (1981) e Stinger-POST (1987, IR/UV) **[M]** (dossier 03).
- **Modello di gioco**: il cercatore punta il **baricentro d'intensità** nel suo campo istantaneo (pesato con la sua
  banda). Se un bengala entra nel campo, il baricentro si sposta; se il bersaglio esce dal campo mentre il cercatore
  segue il bengala, l'aggancio è perso. È fisico ed emerge dalla geometria (separazione, angolo di lancio, intensità).
  Per i cercatori con contromisure: probabilità di rifiuto per bengala come funzione di rapporto spettrale e
  accelerazione relativa, **STIMA [B]** 0,7–0,9 per AIM-9M, 0,9+ per Stinger-POST.
- **Esche trainate e a perdere**: esche radar trainate come l'ALE-50 sono **fuori finestra** (anni '90) **[M]**; nella
  finestra le esche sono chaff, bengala e, a terra, i simulatori di radar (emettitori civetta) **[B]**.

---

## 7. Guida dei missili

### 7.1 Navigazione proporzionale

Accelerazione comandata **[A]** `[ZARCH]`:

    a_c = N' · V_c · dλ/dt          (λ angolo della linea di vista, V_c velocità di avvicinamento, N' = 3–5)

- Variante "aumentata" (APN) per bersagli che manovrano: `a_c = N'·V_c·dλ/dt + N'·a_T⊥/2` **[A]** `[ZARCH]`.
- Limiti fisici: accelerazione massima (HAWK MIM-23B: 15 g **[M]** `[WP-HAWK]`), tempo di risposta dell'autopilota
  (0,2–0,5 s), velocità decrescente dopo lo spegnimento del motore, limiti del giunto del cercatore e della velocità
  di inseguimento.
- **Distanza di passaggio** (miss distance) emergente dall'integrazione a 30 Hz. Fonti principali di errore **[A]**
  `[ZARCH]`: manovra del bersaglio vicino all'impatto, rumore angolare del cercatore, costante di tempo del missile,
  glint.

### 7.2 Semiattiva con illuminazione continua (HAWK, AIM-7, R-27R)

- L'illuminatore (HPI del HAWK: banda J, 10–20 GHz, CW **[M]** `[WP-HAWK]`) illumina il bersaglio; il cercatore riceve
  l'eco e un riferimento diretto dall'illuminatore (antenna posteriore) e insegue in Doppler **[A]** `[STIM]`.
- S/N al cercatore (bistatica, §1.8): `P_ill·G_ill·σ·A_seeker / ((4π)²·R_ill²·R_m²)`. Migliora mentre il missile si avvicina.
- **Perdita**: illuminatore che perde il bersaglio o si spegne; bersaglio nel notch (velocità radiale rispetto
  all'illuminatore e al missile vicina a quella del clutter); VGPO; chaff nella stessa cella Doppler.
- Rumore angolare monopulso **[A]** `[BART]`: `σ_θ ≈ θ_3dB / (k_m · √(2·SNR))`, `k_m ≈ 1,6`. Glint: deviazione standard
  della posizione apparente ≈ L/6–L/3 (L apertura del bersaglio), cioè `σ_glint ≈ L/(4·R)` in angolo **[M]** `[BART]`.

### 7.3 Comando (Nike Hercules, Rapier, Roland in modo radar)

- Un radar segue il bersaglio, uno (o lo stesso) il missile; il calcolatore comanda via radio **[A]** `[SKOL]`.
- L'errore cresce con la distanza: `σ_miss ≈ R · σ_θ` (σ_θ errore angolare relativo bersaglio-missile). Esempio CALCOLO:
  1 mrad a 40 km = 40 m. Per questo il Nike Hercules aveva testate grandi **[A]**.
- Vulnerabile al disturbo sul radar di inseguimento del bersaglio; poco sensibile alle contromisure sul missile.

### 7.4 Passivo IR, antiradiazione

- **IR**: §5.3 per l'aggancio; §6.7 per i bengala. Il cercatore a reticolo o a scansione conica dell'epoca ha campo
  istantaneo di ~1–3° **[B]**.
- **Antiradiazione (ARM)**: segue l'angolo della sorgente; serve emissione continua nella banda del cercatore (Kh-58: una
  sottobanda per variante, dossier 02 §4.3). Se il radar si spegne, il missile vola sull'ultima posizione: errore che
  cresce con il tempo trascorso e con la velocità angolare all'istante della perdita. Modello **[B]**:
  `σ_miss(t) = σ_0 + v_drift · t`, con `σ_0` errore angolare del cercatore × distanza e `v_drift` dall'inerziale.
  Contro: radar "lampeggianti", emettitori civetta, spegnimento coordinato.

### 7.5 Quando il missile perde il bersaglio e come calcolare la Pk

Proposta **[B]** al posto dei tiri di dado arbitrari: **simulare il missile** e calcolare la letalità dalla distanza di
passaggio.
1. Il missile vola con la sua guida a 30 Hz. Il cercatore ha uno stato `AGGANCIATO / MEMORIA / PERSO`.
2. **AGGANCIATO → MEMORIA** se: SNR del cercatore < soglia (distanza, RCS, notch, disturbo); oppure la finestra è catturata
   da chaff o inganno; oppure il baricentro IR esce verso un bengala. In MEMORIA il missile estrapola la linea di vista
   per 1–3 s (STIMA) e cerca di riagganciare.
3. **MEMORIA → PERSO** se il tempo di memoria scade. Il missile prosegue balistico e si autodistrugge.
4. **Spoletta di prossimità**: si attiva se la distanza minima < raggio della spoletta (STIMA 10–20 m per missili
   superficie-aria medi).
5. **Letalità**: `P_k = 2^(−(m/r_50)²)`, con `m` distanza di passaggio e `r_50` distanza a cui l'aereo ha 50% di
   probabilità di essere distrutto. Dipende dalla testata e dalla robustezza del bersaglio. **STIMA [B]**: 5–8 m per
   missili aria-aria corti, 10–15 m per HAWK, 20–30 m per Nike Hercules convenzionale. Da sostituire con i dati del
   dossier armi e con il modello dei danni a componenti (visione §9): la distanza e la direzione della scheggia
   determinano quali componenti colpire.

Il risultato è una Pk che **emerge** da geometria, manovra, contromisure e fisica del sensore. Le "Pk dichiarate" dei
manuali (es. 0,7–0,9 per singolo colpo) diventano un test di taratura: lanci in condizioni nominali, senza contromisure,
devono dare valori simili.

---

## 8. Mezzi di guerra elettronica 1983–89 (livello di sistema)

Solo i parametri utili ai modelli. Le schede complete dei radar NATO andranno nel dossier dedicato; quelle dei
disturbatori di bordo sovietici sono nel dossier 02 §4.2.

### 8.1 NATO

| Mezzo | Ruolo | Parametri utili | Date / schieramento | Conf. |
|---|---|---|---|---|
| **EF-111A Raven** | disturbatore di scorta e d'accompagnamento (supersonico, senza armi) | AN/ALQ-99E derivato dal sistema dell'EA-6B; trasmettitori nella carenatura ventrale di ~4,9 m; ricevitori in cima alla deriva; ~2700 kg di impianto; 2 di equipaggio | primo volo 1977; consegne dal 1981; IOC 1983; 42 costruiti; 20th TFW a Upper Heyford (Regno Unito), in combattimento nel 1986 | [A] `[WP-EF111]` |
| — ALQ-99E | | bande, numero di trasmettitori e potenza: **non trovati** | | lacuna |
| **EC-130H Compass Call** | disturbo delle comunicazioni (voce e dati) e dei collegamenti di comando | colpisce le radio dei centri GCI e i datalink sovietici (dossier 02 §6.3): degrada la guida da terra del Prizrak | primo volo 1981; IOC 1983; in Europa il 43rd ECS a Sembach dal 1986 | [M] `[WP-EC130H]` `[WP-43ECS]` |
| **AN/ALQ-119** | pod di autoprotezione | doppio modo rumore/inganno; primo disturbatore USA "dual-mode" prodotto in serie; nato come QRC-552 (1970) | anni '70–'80; F-4, F-16, A-10 e altri | [M] `[MP-ALQ119]` |
| **AN/ALQ-131** | pod di autoprotezione | modulare, da 1 a 5 bande; tecniche rumore, ripetitore, transponder; sviluppato dall'ALQ-119 | anni '70–'80; F-16, F-111, A-10 e alleati | [M] `[NMUSAF-ALQ131]` `[MP-ALQ131]` |
| **AN/ALQ-184** | pod di autoprotezione | ALQ-119 ammodernato (Raytheon) con elettronica digitale e più ERP nelle bande medie e alte | data di entrata in servizio **non confermata** (fine anni '80?) | [B] `[FAS-ALQ184]` |
| **RC-135V/W Rivet Joint** | ELINT e COMINT a distanza | registra e localizza le emissioni; il radar del Prizrak acceso finisce nella libreria NATO | dettagli di schieramento non verificati | [B] |
| **E-3A NATO / E-3 USAF** | scoperta (S, impulsi Doppler) | rotodome di 9,1 m, 6 giri/min; > 400 km su bersagli bassi alla quota operativa; modo oltre l'orizzonte ~650 km su bersagli medio-alti; PDNES come modo principale | primo E-3A NATO consegnato nel gennaio 1982 (Geilenkirchen) | [M] `[WP-E3]` `[AFT-E3]` |
| **Tornado ECR** | SEAD con ELS | — | prima consegna 21 maggio 1990: **fuori finestra** | [M] `[WP-JBG32]` |
| **Patriot (MPQ-53)** | radar multifunzione a schiera | banda G/H (4–6 GHz secondo una fonte), agilità di frequenza, settore di 90° in ricerca; picco 10 kW o 100 kW secondo la fonte | nell'esercito USA in Germania dal 1985 | [B] `[RT-PAT]` `[MOBRAD]` `[WP-MILEL]`; data [M] `[GS-32AADCOM]` |
| **I-HAWK: PAR AN/MPQ-50** | scoperta a impulsi | 0,5–1 GHz (lettera NATO C), 450 kW di picco, MTI digitale; portata 104 km (PRF alta) / 96 km (PRF bassa) su 3,0 m²; 20 ±2 giri/min (fase III) | in servizio negli anni '80 | [M] `[WP-HAWK]` `[WP-MILEL]` `[MOBRAD]` |
| **I-HAWK: CWAR AN/MPQ-48/55** | scoperta a onda continua per la bassa quota | banda J (10–20 GHz), 400 W (MPQ-55); ~69–70 km su 3,0 m² | idem | [M] `[WP-HAWK]` |
| **I-HAWK: HPI AN/MPQ-46/57** | illuminatore CW | banda J; 99/93 km su 3,0 m² | idem | [M] `[WP-HAWK]` |
| **I-HAWK: ROR AN/MPQ-51** | telemetro anti-disturbo | 15,5–17,5 GHz, 120 kW, 0,6 µs, 1600 Hz; 83 km su 3,0 m² | idem | [M] `[WP-HAWK]` `[MOBRAD]` |

ESM terrestri NATO (sistemi dell'esercito USA e tedesco per localizzare radar di bordo): **non documentati in questa
sessione** (lacuna).

### 8.2 Unione Sovietica e Patto di Varsavia

| Mezzo | Ruolo | Parametri utili | Date / schieramento | Conf. |
|---|---|---|---|---|
| **Yak-28PP** | disturbo di gruppo | una stazione «Buket» per aereo (SPS-22-28, SPS-33-28, SPS-44-28 o SPS-55-28, scelta secondo i radar nemici attesi); «Fasol» (SPS-5/5M) a rumore, acceso a orari pianificati; «Siren'» (SPS-141/142/143) d'autoprotezione; chaff con razzi S-5P e cartucce KDS-19. Disturbava anche i radar amici. Bande e potenze **non trovate** | 84 costruiti 1969–71; ritirato dalla VVS nel 1993 | [M] `[AC-YAK28PP]` `[WP-YAK28]` |
| **Tu-16P** | disturbo di scorta a distanza | complesso «Buket» nella carenatura ventrale | anni '60–'80 | [M] `[WP-YAK28]` (via ricerca) |
| **An-12PP** | disturbo a distanza | stazioni «Buket», chaff dalla coda | anni '70–'80 | [B] `[WP-AN12V]` |
| **Mi-8SMV** («Hip-J») | protezione dell'aviazione dai radar di guida SAM (HAWK compreso) | SPS-88 «Smal'ta-V»: rimanda ai radar CW il loro segnale modificato, disturbo diretto ai radar a impulsi; 7 direzioni, 10 frequenze, 4 h; provato contro un HAWK israeliano nel 1972 | dal 1971 | [M] `[16VA-MI8]` |
| **Mi-8PPA** («Hip-K») | disturbo dei radar di scoperta | «Azaliya» (SPS-63 o SPS-66, ~200 kg): bande centimetriche e decimetriche, **150–250 W**, copertura 360°, scansione della banda a passi di 240 MHz, fino a 10 h, senza ricevitore; «Fasol'» (SPS-5M2): bande metriche, 20 W, passi di 20 MHz. Efficacia (fonte ex sovietica): quasi totale a 20–70 km dai radar, metà a 10–20 km; quota 500–1000 m | 292° battaglione REB ad Allstedt dal 1981, a Cochstedt dal maggio 1985 | [M] `[16VA-MI8]` |
| **SPN-4** (1RL248-4), a terra | disturbo dei radar di bordo (SLAR, attacco, inseguimento del terreno) | 6,0–8,5 GHz; 1250–2500 W; disturbo dei radar di tiro ≥ 40–60 km, dei TFR ≥ 30–50 km | data di servizio **non trovata** | [B] `[APA-REB]` |
| **SPN-2 / SPN-3**, a terra | idem | SPN-3: 8,5–10,2 GHz | data non trovata | [B] `[APA-REB]` |
| **SPN-30**, a terra | idem | 8–12 GHz; 68 dBW (fascio stretto), 54 dBW (largo) | data non trovata | [B] `[APA-REB]` |
| **Pelena-1**, a terra | contro l'E-3 (APY-1/2) | banda S; efficace fino a 250 km dal radar disturbato | data **probabilmente fuori finestra** (non trovata) | [B] `[APA-REB]` |
| **KRTP-81 Ramona** (Cecoslovacchia) | localizzazione passiva (ESM) | inseguimento semi-automatico di 20 bersagli | dal 1979 | [M] `[WP-RAMONA]` |
| **KRTP-86 Tamara** | localizzazione passiva (ESM) | — | 1987 (una fonte) o 1989 (altre): in conflitto | [B] `[WP-TAMARA]` |

**Simmetria per il gioco.** Ramona e Tamara fanno contro gli aerei NATO ciò che l'ESM NATO fa contro il Prizrak: ogni
radar di bordo e ogni disturbatore acceso viene localizzato per triangolazione. La stessa equazione del §6.1, la stessa
libreria con errori.

---

## 9. Implicazioni per il gioco e casi di prova

### 9.1 Riepilogo dei modelli e dei costi

| Modello | Formula del gioco | Pre-calcolo | Costo in esecuzione | Conf. del modello |
|---|---|---|---|---|
| Equazione radar | `SNR = K_r·σ·F⁴/(R⁴·L_var)` | `K_r` per radar (o calibrazione) | ~10 flop per passaggio del fascio | [A] |
| Pd | forme chiuse SW1/SW3/SW0 | — | 1 `pow`/`exp` | [A] |
| Cumulativa, M su N | contatori per coppia | — | O(1) | [A] |
| Orizzonte e terreno | tabella `ε_mask(az, r)` + J(ν) | 100–200 mila valori per sito fisso | O(1); marcia del raggio per radar mobili | [A] |
| Multipath | due raggi con altezze efficaci e Ament | `ρ` per tipo di superficie | 1 `sin` | [A] fisica, [B] parametri |
| Atmosfera, pioggia | tabelle + `k·R^α` | `k`, `α` per radar | 1 marcia sulla griglia meteo | [A] |
| Clutter | `σ_0` tabellato + cella del bersaglio | tabelle 6×10×16 | O(1) | [M] |
| Doppler / notch / MTI | prodotto scalare + soglia | `MDV`, `v_n`, PRF | O(1) | [A] fisica, [B] soglie |
| RCS | spline + picchi gaussiani per banda | tabella 36×19 + lista picchi per banda presente | ~10 flop + 4–6 `exp` | [B] (dati 01) |
| IR | `I` tabellata, `τ` tabellata, `E ≥ NEI·SNR` | tabelle per meteo | O(1) + test nubi | [M] |
| RWR / ESM | una via, stessa geometria | — | O(1) per emettitore | [A] |
| Disturbo | `S/(N+J)` con J dal §6.4 | — | O(1) per disturbatore attivo | [A] |
| Inganno, chaff, bengala | macchine a stati con soglie fisiche | — | O(1) | [B] |
| Missili | PN integrata a 30 Hz + Pk(m) | — | ~100 flop per missile per tick | [A] guida, [B] letalità |

**Determinismo.** Ogni estrazione casuale (fluttuazione, Pd, cattura della finestra) usa un generatore a contatore
indicizzato dagli identificativi e dal numero di scansione. Nessun `rand()` globale. Valori in doppia precisione nel
calcolo fisico, ordine di somma fissato.

### 9.2 Caso di prova 1 — PAR HAWK contro il Prizrak

**Ipotesi.** PAR AN/MPQ-50: f = 0,75 GHz (centro della banda 0,5–1 GHz), λ = 0,4 m; calibrazione su 96 km contro
3,0 m² (PRF bassa, Jane's via `[WP-HAWK]`), interpretata come **Pd = 0,5 per scansione, Pfa = 10⁻⁶, SW1** **[B]**
(Jane's non dice la Pd). Antenna a 4 m sul terreno **[B]**. 20 giri/min (3 s a giro). RCS del Prizrak interpolata a 0,75
GHz (§4.4): frontale 0,27 m², laterale 2,3 m², picco al traverso 20 m². Velocità del Prizrak 250 m/s. Tre superfici:
spazio libero (nessuna riflessione), terreno (ρ = −0,3), mare calmo (ρ = −1). Tutto **CALCOLO**.

**Portate in spazio libero** (`R ∝ σ^(1/4)`): frontale **52,6 km**, laterale 90 km, traverso 155 km.

**Pd per singola scansione, Prizrak a 100 m** (orizzonte a 49,5 km):

| Aspetto | Superficie | 15 km | 20 | 25 | 30 | 35 | 40 | 45 km |
|---|---|---|---|---|---|---|---|---|
| Frontale | spazio libero | 1,00 | 0,98 | 0,96 | 0,93 | 0,87 | 0,79 | 0,68 |
| Frontale | terreno | 0,99 | 0,95 | 0,87 | 0,74 | 0,57 | 0,39 | ~0 |
| Frontale | mare | 0,98 | 0,76 | 0,07 | 0,00 | 0,00 | 0,00 | 0,00 |
| Laterale | terreno | 1,00 | 0,99 | 0,98 | 0,97 | 0,93 | 0,89 | ~0 |
| Laterale | mare | 1,00 | 0,97 | 0,69 | 0,03 | 0 | 0 | 0 |
| Traverso | mare | 1,00 | 1,00 | 0,96 | 0,59 | 0 | 0 | 0 |

**Pd per singola scansione, Prizrak a 3000 m** (orizzonte a 234 km):

| Aspetto | Superficie | 40 km | 60 | 80 | 100 | 120 | 150 km |
|---|---|---|---|---|---|---|---|
| Frontale | spazio libero | 0,79 | 0,32 | 0,05 | 0,00 | 0,00 | 0,00 |
| Frontale | terreno | 0,92 | 0,04 | 0,18 | 0,07 | 0,00 | 0,00 |
| Frontale | mare | 0,98 | 0,00 | 0,68 | 0,56 | 0,20 | 0,00 |
| Laterale | spazio libero | 0,97 | 0,87 | 0,64 | 0,36 | 0,14 | 0,02 |
| Laterale | mare | 1,00 | 0,05 | 0,95 | 0,93 | 0,81 | 0,17 |
| Traverso | spazio libero | 1,00 | 0,98 | 0,95 | 0,88 | 0,77 | 0,54 |

**Avvicinamento frontale** (250 m/s, una scansione ogni 750 m), distanza a cui la Pd cumulativa raggiunge 0,9 e a cui
una logica **2 su 3** apre la traccia con probabilità 0,9:

| Quota | Superficie | P_cum = 0,9 | Traccia 2/3 |
|---|---|---|---|
| 100 m | spazio libero | 48 km (orizzonte) | 38 km |
| 100 m | terreno | 39 km | 27 km |
| 100 m | mare | 21 km | 19 km |
| 3000 m | spazio libero | 68 km | 38 km |
| 3000 m | terreno | 89 km | 43 km |
| 3000 m | mare | 119 km | 47 km |

**Lettura.**
- A 100 m sul mare il multipath dimezza la portata (regione d'interferenza, `R⁻⁸`); sul terreno toglie un quarto. Il
  terreno reale toglie molto di più per mascheramento (non incluso: dipende dal DEM).
- A 3000 m i lobi del multipath creano **buchi** (60 km nei casi "terreno" e "mare") e **rinforzi** (fino a ×2 in
  distanza sul mare). La traccia 2/3 è più stabile della cumulativa: i lampi isolati non bastano.
- Di fianco il Prizrak torna un aereo normale per il PAR (UHF: la sagomatura rende poco, dossier 01 §4.3).
- Il PAR è anche il radar meno pericoloso: la bassa quota per HAWK la copre il **CWAR** (onda continua, banda J). Calcolo
  rapido con la stessa calibrazione (69 km su 3 m²) e RCS di banda X–Ku: frontale ~0,03 m² → **~22 km**; laterale 0,55 m²
  → ~45 km. Il CWAR è un radar Doppler: **in beaming (§3.4) il Prizrak scompare del tutto** CALCOLO [B].

### 9.3 Caso di prova 2 — E-3 contro il Prizrak in beaming

**Ipotesi.** E-3 in banda S (3,1 GHz) a 9000 m; 6 giri/min (10 s a giro); fascio azimutale ~0,9° (dwell ~25 ms per giro)
CALCOLO; calibrazione: **400 km su bersaglio basso** `[WP-E3]` interpretati come 5 m², Pd = 0,5 per giro, SW1 **[B]**.
RCS del Prizrak in banda S (§4.4): frontale 0,07 m², laterale 1,0 m², traverso 17 m². Prizrak a 100 m, 250 m/s.
Notch `v_n = 15 m/s` **STIMA [B]**. Look-down sul terreno: clutter nel lobo principale soppresso dal notch, clutter dei
lobi laterali trascurato per un bersaglio con Doppler fuori dal notch (HPRF, bersaglio in avvicinamento).

| Aspetto rispetto all'E-3 | RCS | Portata Pd 0,5 per giro | Note |
|---|---|---|---|
| Frontale | 0,07 m² | **137 km** | come nel dossier 01 §7.10 |
| Laterale, fuori dal notch | 1,0 m² | **265 km** | |
| Traverso esatto (90° ±2°) | 17 m² | 544 km → limitato dall'orizzonte a **432 km** | picco dei fianchi |
| **Beaming**: 90° ±3,4° | 17 m² | **0 km** (nel notch) | `|v_r| = 250·cos β < 15 m/s` |

**Lettura.** Il picco al traverso (±2°) cade **dentro** la finestra del notch (±3,4° a 250 m/s): un beaming preciso
nasconde proprio la direzione peggiore. Ma basta sbagliare di 4–5° perché il Prizrak mostri 1–17 m² con Doppler fuori
dal notch: visibile a 265–430 km. La regola per il giocatore: **o perfettamente di fianco, o di fronte**. A velocità più
alta la finestra si stringe (±2,9° a 300 m/s); più lenti la allargano. L'E-3 non si sente: la Beryoza non copre la banda S
(dossier 02 §4.1).

**Costo.** Per ogni bersaglio, una volta ogni 10 s: marcia del raggio sul DEM (~2000 campioni), consultazione RCS,
prodotto scalare per il notch. Un E-3 con 50 tracce: ~5 valutazioni al secondo.

### 9.4 Caso di prova 3 — Burn-through di un disturbatore contro il Patriot

**Ipotesi [B]** (parametri non pubblicati): f = 5,5 GHz; antenna di 2,44 m, η = 0,6 → **G = 40,7 dB**, fascio 1,5°
CALCOLO; `P_av = 5 kW`; dwell `T_d` = 1 ms (ricerca) o 10 ms (inseguimento); `L_s = 4 dB`; SNR richiesto 13 dB. Prizrak di
fronte in banda C: 0,042 m². Confronto: caccia convenzionale di 5 m².

**Senza disturbo** (F_n = 5 dB, L = 8 dB): Prizrak a **73 km** (1 ms) e **129 km** (10 ms); caccia da 5 m² a 240–426 km
CALCOLO.

**Autoprotezione** (disturbatore sul Prizrak, guadagno 6 dB, barrage su tutta la banda d'agilità `B_j`):

| P_j | B_j | Dwell | R_bt Prizrak (0,042 m²) | R_bt caccia (5 m²) |
|---|---|---|---|---|
| 100 W | 500 MHz | 1 ms | **2,2 km** | 24 km |
| 100 W | 500 MHz | 10 ms | **7,1 km** | 77 km |
| 100 W | 50 MHz (spot largo) | 10 ms | 2,2 km | 24 km |
| 20 W (classe Siren') | 500 MHz | 10 ms | 16 km | 172 km |

Nota: con `B_j` più stretto il disturbo è **più** concentrato e il burn-through **più corto**; il 50 MHz funziona solo se
il radar non salta fuori da quella banda. Con agilità su 500 MHz serve il barrage largo.

**Scorta a distanza** (disturbatore nei lobi laterali; Prizrak di fronte):

| Disturbatore | Distanza dal radar | Lobi laterali | R_bt (1 ms) | R_bt (10 ms) |
|---|---|---|---|---|
| Classe Mi-8PPA: 200 W, 5 dB, 240 MHz | 40 km | −35 dB | 53 km | 94 km |
| idem | 40 km | −45 dB | 94 km (≥ portata: inefficace) | 166 km (inefficace) |
| 1 kW, 15 dB, 500 MHz | 80 km | −35 dB | 34 km | 60 km |

**Lettura.**
- **Stealth e autoprotezione sono complementari**: lo stesso disturbatore che protegge un caccia normale solo oltre 77
  km protegge il Prizrak fino a 7 km. Ma il disturbo si vede (J/N ≈ +31 dB a 100 km, §6.4), dà l'angolo al radar e attira
  l'home-on-jam: nega la distanza, non la direzione.
- Il disturbatore di scorta dipende tutto dai lobi laterali del radar: contro una schiera moderna a lobi bassi un
  elicottero di disturbo non basta; contro radar vecchi sì. È la differenza HAWK–Patriot da far sentire.

### 9.5 Parametri per i file dati (riassunto)

- **Radar**: §1.9. Più: `tipo di elaborazione` (MTI, PD LPRF/MPRF/HPRF, CW), `v_n`/`MDV`, `PRF` per velocità cieche,
  `livello lobi laterali`, `SLC/SLB`, `agilità` (banda), `leading edge`, `controllo coerenza R/Ṙ`, `HOJ`, `tempo di
  riacquisizione`.
- **Bersaglio**: tabella RCS per banda (base + picchi, §4.4), moltiplicatori di configurazione, modello Swerling per
  settore, tabella IR `I(banda, aspetto, regime, Mach)`, apertura L per il glint.
- **Disturbatore**: bande coperte, `P_j`, `G_j` e diagramma, `B_j` istantanea, modalità (spot, barrage, a passi,
  RGPO, VGPO, false tracce), ciclo di lavoro, reazione (con o senza ricevitore).
- **Ricevitore RWR/ESM**: bande, `S_min`, precisione per settore, libreria, tempi.
- **Teatro e meteo**: DEM, tipo di superficie (per `γ`, `ρ`, `σ_h`), stato del mare, `k` efficace, `h_duct`, celle di
  pioggia (mm/h), visibilità, umidità per quota, strati di nubi.
- **Missile**: guida (PN/APN/comando/SARH/IR/ARM), `N'`, limiti di g, cercatore (banda, campo, `θ_3dB`, sensibilità, logica
  anti-contromisure), tempo di memoria, spoletta, `r_50`.

### 9.6 Altri controlli di regressione consigliati

- `Pd(SNR richiesto da Shnidman)` deve restituire la Pd di partenza entro 0,03 (tabella del §1.4).
- Portate del PAR HAWK su 3,0 / 2,4 / 1,0 m²: 96 / 91 / 73 km (PRF bassa) entro 1 km.
- Orizzonte 4 m – 100 m: 49,5 km; 9000 m – 100 m: 432 km.
- Pioggia 10 GHz, 16 mm/h: 0,40 dB/km una via.
- Velocità cieca PAR (0,75 GHz, 800 Hz): 160 m/s.
- `J(0) = 6,0 dB`, `J(−0,78) = 0`.

---

## 10. Lacune note e bibliografia

### 10.1 Lacune

1. **Parametri dei radar NATO**: potenza, PRF, guadagno, perdite del PAR MPQ-50 (a parte 450 kW e la banda); potenza di
   picco del Patriot (10 o 100 kW secondo la fonte) e banda d'agilità; parametri dell'APY-1/2 (potenza, PRF, larghezza del
   notch, lobi laterali). Qui sono calibrati su portate pubblicate: **la Pd associata alle portate di Jane's e di
   Wikipedia è ignota** e cambia tutti i casi di prova di ±15–20% in distanza.
2. **Larghezza del notch** (`v_n`) e MDV dei radar Doppler reali: solo stime.
3. **ALQ-99E**: bande, numero di trasmettitori, potenza. **ALQ-184**: data di servizio. **Buket**: bande e potenze.
4. **ESM terrestri NATO** degli anni '80 e loro precisione.
5. **Sensibilità della Beryoza** (dBm) e di altri RWR dell'epoca.
6. **Pelena-1, SPN-2/3/4/30**: date di servizio (probabilmente in parte fuori finestra); Kolchuga.
7. **Chaff e bengala**: numero di dipoli per cartuccia, intensità e tempi dei bengala (già lacune del dossier 03).
8. **Coefficienti del modello di mare NRL** riportati da fonte secondaria: da verificare sul rapporto NRL/MR/5310-12-9346.
9. **Valori di γ di Barton** per tipo di terreno: verificato un solo punto.
10. **Trasmittanza IR**: servono tabelle LOWTRAN/MODTRAN per i climi dei teatri (Europa centrale estate e inverno,
    Mediterraneo, Scandinavia). Coefficienti `a`, `b` della forma `exp(−(a·w·R)^b)` da tarare.
11. **Condotti**: soglie di frequenza e attenuazione in condotto, da un modello parabolico offline.
12. **Letalità delle testate** (`r_50`) e raggi delle spolette: solo stime.
13. **Firma IR del Prizrak**: temperature degli ugelli e area proiettata da definire nella scheda (dossier 01 non le dà).

### 10.2 Bibliografia

**Testi classici** (libri protetti; citati per formule standard, non consultati per intero in questa sessione):

| Sigla | Fonte |
|---|---|
| `[SKOL]` | M. I. Skolnik, *Introduction to Radar Systems*, 3ª ed., McGraw-Hill, 2001; e *Radar Handbook*, 3ª ed., 2008 |
| `[BART]` | D. K. Barton, *Radar Equations for Modern Radar*, Artech House, 2013; *Radar System Analysis and Modeling*, 2005 |
| `[RICH]` | M. A. Richards, *Fundamentals of Radar Signal Processing*, McGraw-Hill, 2005 (2ª ed. 2014) |
| `[POMR]` | M. A. Richards, J. A. Scheer, W. A. Holm (a cura di), *Principles of Modern Radar: Basic Principles*, SciTech, 2010 |
| `[STIM]` | G. W. Stimson, *Introduction to Airborne Radar*, 2ª ed., SciTech, 1998 |
| `[NATH]` | F. E. Nathanson et al., *Radar Design Principles*, 2ª ed., McGraw-Hill 1991 / SciTech 2004 |
| `[BLAKE]` | L. V. Blake, *Radar Range-Performance Analysis*, Lexington Books, 1980 (rist. Munro 1986) |
| `[BILL]` | J. B. Billingsley, *Low-Angle Radar Land Clutter*, SciTech/IEE, 2002 |
| `[KNOTT]` | E. F. Knott, J. F. Shaeffer, M. T. Tuley, *Radar Cross Section*, 2ª ed., Artech House, 1993 |
| `[ZARCH]` | P. Zarchan, *Tactical and Strategic Missile Guidance*, AIAA (varie edizioni dal 1990) |
| `[SCHL]` | D. C. Schleher, *Electronic Warfare in the Information Age*, Artech House, 1999 |
| `[ADAMY]` | D. Adamy, *EW 101: A First Course in Electronic Warfare*, Artech House, 2001 |
| `[HUD]` | R. D. Hudson, *Infrared System Engineering*, Wiley, 1969 |
| `[KRUSE]` | P. W. Kruse, L. D. McGlauchlin, R. B. McQuistan, *Elements of Infrared Technology*, Wiley, 1962 |
| `[ALB]` | W. J. Albersheim, «A Closed-Form Approximation to Robertson's Detection Characteristics», *Proc. IEEE* 69(7), 1981 |
| `[SHN]` | D. A. Shnidman, «Determination of Required SNR Values», *IEEE Trans. AES* 38(3), 2002 |
| `[AMENT]` | W. S. Ament, «Toward a Theory of Reflection by a Rough Surface», *Proc. IRE* 41(1), 1953 |

**Fonti in rete** (lette in questa sessione salvo "via ricerca", cioè solo estratto del motore di ricerca):

| Sigla | Fonte | URL |
|---|---|---|
| `[ITU-838]` | ITU-R P.838-3, coefficienti per l'attenuazione da pioggia | https://www.itu.int/rec/R-REC-P.838/en |
| `[ITUR-PY]` | Libreria `itur`, implementazione di P.838-3 (coefficienti di regressione) | https://itu-rpy.readthedocs.io/en/latest/_modules/itur/models/itu838.html |
| `[ITU-676]` | ITU-R P.676, attenuazione dei gas atmosferici (non letta in questa sessione) | https://www.itu.int/rec/R-REC-P.676/en |
| `[ITU-526]` | ITU-R P.526, propagazione per diffrazione (non letta in questa sessione) | https://www.itu.int/rec/R-REC-P.526/en |
| `[ITU-453]` | ITU-R P.453, rifrattività radio (non letta in questa sessione) | https://www.itu.int/rec/R-REC-P.453/en |
| `[ITU-834]` | ITU-R P.834, effetti della rifrazione troposferica (non letta in questa sessione) | https://www.itu.int/rec/R-REC-P.834/en |
| `[MW-SEA]` | MathWorks, `seareflectivity` (modello NRL, validità e scarti) | https://www.mathworks.com/help/radar/ref/seareflectivity.html |
| `[NRL-SEA]` | V. Gregers-Hansen, R. Mittal, *An Improved Empirical Model for Radar Sea Clutter Reflectivity*, NRL/MR/5310-12-9346, 2012 (citato da `[MW-SEA]`, non letto) | — |
| `[MW-LAND]` | MathWorks, `landreflectivity` (modelli Barton, Billingsley, Nathanson; esempio a γ costante) | https://www.mathworks.com/help/radar/ref/landreflectivity.html |
| `[WP-HAWK]` | Wikipedia, MIM-23 Hawk (radar PAR, CWAR, HPI, ROR con portate di Jane's) | https://en.wikipedia.org/wiki/MIM-23_Hawk |
| `[WP-MILEL]` | Wikipedia, List of military electronics of the United States: M–Z | https://en.wikipedia.org/wiki/List_of_military_electronics_of_the_United_States:_M%E2%80%93Z |
| `[MOBRAD]` | Mobile Radar, descrizioni dei radar (MPQ-50, MPQ-51, MPQ-53) | https://mobileradar.org/radar_descptn_2.html |
| `[16VA-HAWK]` | 16va.be, HAWK in Belgio (portate e sequenza di ingaggio) | https://16va.be/hawk_eng_part2.html |
| `[RT-PAT]` | radartutorial.eu, AN/MPQ-53 (pagina 404 al momento; via ricerca) | https://www.radartutorial.eu/19.kartei/06.missile/karte003.en.html |
| `[GS-32AADCOM]` | GlobalSecurity, 32nd AADCOM (Patriot in Germania dal 1985; via ricerca) | https://www.globalsecurity.org/military/agency/army/32aamdc.htm |
| `[WP-E3]` | Wikipedia, Boeing E-3 Sentry | https://en.wikipedia.org/wiki/Boeing_E-3_Sentry |
| `[AFT-E3]` | Airforce Technology, E-3 (PDNES; via ricerca) | https://www.airforce-technology.com/projects/e3/ |
| `[WP-EF111]` | Wikipedia, EF-111A Raven | https://en.wikipedia.org/wiki/General_Dynamics%E2%80%93Grumman_EF-111A_Raven |
| `[WP-EC130H]` | Wikipedia, EC-130H Compass Call (via ricerca) | https://en.wikipedia.org/wiki/Lockheed_EC-130H_Compass_Call |
| `[WP-43ECS]` | Wikipedia, 43rd Electronic Combat Squadron (via ricerca) | https://en.wikipedia.org/wiki/43rd_Electronic_Combat_Squadron |
| `[MP-ALQ119]` | Military Periscope, AN/ALQ-119 (via ricerca) | https://www.militaryperiscope.com/weapons/sensorselectronics/electronic-support-measureselectronic-warfare/analq-119v/overview |
| `[MP-ALQ131]` | Military Periscope, AN/ALQ-131 (via ricerca) | https://www.militaryperiscope.com/weapons/sensorselectronics/electronic-support-measureselectronic-warfare/analq-131/ |
| `[NMUSAF-ALQ131]` | National Museum of the USAF, ALQ-131 ECM Pod (via ricerca) | https://www.nationalmuseum.af.mil/Visit/Museum-Exhibits/Fact-Sheets/Display/Article/197590/alq-131-ecm-pod/ |
| `[FAS-ALQ184]` | FAS, AN/ALQ-184 (via ricerca) | https://man.fas.org/dod-101/sys/ac/equip/an-alq-184.htm |
| `[WP-JBG32]` | Wikipedia, Jagdbombergeschwader 32 (Tornado ECR; via ricerca) | https://en.wikipedia.org/wiki/Jagdbombergeschwader_32 |
| `[AC-YAK28PP]` | Armedconflicts, Jak-28PP (dotazione EW, produzione, tattica) | https://origin.armedconflicts.com/topic/view/101969 |
| `[WP-YAK28]` | Wikipedia, Yakovlev Yak-28 (Yak-28PP, Buket; via ricerca) | https://en.wikipedia.org/wiki/Yakovlev_Yak-28 |
| `[WP-AN12V]` | Wikipedia, List of Antonov An-12 variants (via ricerca) | https://en.wikipedia.org/wiki/List_of_Antonov_An-12_variants |
| `[16VA-MI8]` | 16va.be, Mi-8 del GSFG, parte 4 (Mi-8SMV, Mi-8PPA, Smal'ta, Azaliya, Fasol') | https://16va.be/4.5_les_mi-8_part4_eng.html |
| `[APA-REB]` | Air Power Australia, sistemi REB russi (SPN-2/3/4/30, Pelena) | https://ausairpower.net/APA-REB-Systems.html |
| `[WP-RAMONA]` | Wikipedia, Ramona passive sensor (via ricerca) | https://en.wikipedia.org/wiki/Ramona_passive_sensor |
| `[WP-TAMARA]` | Wikipedia, Tamara passive sensor (via ricerca) | https://en.wikipedia.org/wiki/Tamara_passive_sensor |
| `[PAT-5212488]` | Brevetto US 5212488, «Ellipsoidal chaff» (0,15·λ², caduta 0,3 m/s, fioritura; via ricerca) | https://patents.justia.com/patent/5212488 |
| `[DTIC-CHAFF]` | DTIC ADA105893 (moto dei dipoli e statistica della nube), ADA133967 (sezioni bistatiche di nubi), ADA135928 (bibliografia sul chaff); solo sommari, via ricerca | https://apps.dtic.mil/sti/pdfs/ADA105893.pdf |
| `[DTIC-LOWTRAN]` | DTIC ADA049448, calcoli LOWTRAN per 3–5 e 8–12 µm (via ricerca) | https://apps.dtic.mil/sti/tr/pdf/ADA049448.pdf |
| `[PAT-5282013]` | Brevetto US 5282013, telemetria passiva per IRST (bande 3–5 e 8–12 µm; via ricerca) | https://patents.justia.com/patent/5282013 |

**Dossier interni**: 01 (RCS del Prizrak §4.3, §7.8–7.10), 02 (Beryoza §4.1, disturbatori §4.2, IRST §2), 03 (contromisure
e cercatori IR §§ finali).

**Note sulle fonti.**
- Le formule del §1 (Albersheim, Shnidman, forme chiuse SW0/SW1/SW3) sono state **verificate con un Monte Carlo** in questa
  sessione: per questo sono **[A]** anche senza aver riletto gli articoli.
- I coefficienti P.838-3 sono stati ricalcolati dall'implementazione `[ITUR-PY]` e controllati contro il valore tabulato
  a 10 GHz.
- Le portate di Jane's per l'I-HAWK arrivano tramite Wikipedia: **[M]**; la loro coerenza con la legge `R ∝ σ^(1/4)` è
  verificata.
- Le fonti "via ricerca" valgono **[B]** finché non vengono lette per intero.
