# tools/armi — armi della vertical slice e controllo delle traiettorie

Strumento per controllare i dati del nodo 5 (missili e bombe) prima che li legga il motore C++. Il formato dei file è in
[data/armi/FORMATO.md](../../data/armi/FORMATO.md). Riferimenti:
- dossier 04 §2.3 e §2.13 per il MIM-23B (I-HAWK);
- dossier 03 §2.8, dossier 17 §8.5 e [docs/02_concept_torretta_ottica.md](../../docs/02_concept_torretta_ottica.md) §5
  per la KAB-500L;
- dossier 06 §7 per la guida e la letalità;
- dossier 16 §2.4, §2.6, §2.7, §3.2 e §9.4 per i danni.

```bash
python3 -I tools/armi/traiettorie.py
```

| File | Che cosa fa |
|---|---|
| `traiettorie.py` | legge `data/armi/mim23b.toml`, `kab500l.toml` (sezioni 1–5 coi valori della 0.72), `fab500shn.toml`, `fab500m62.toml`, `ofz30gsh.toml` (sezione 6, la 0.73), `data/danni/prizrak.toml`, `sito_ihawk.toml` e `data/siti/batteria_ihawk.toml`; stampa la tabella prova / atteso / calcolato / esito / fonte. Esce con 1 se una prova non passa. Le righe «info» non sono prove. Ci mette circa 35 s (le ricerche per bisezione dei lanci HAWK) |

Dati controllati:

| File | Che cos'è |
|---|---|
| `data/armi/mim23b.toml` | il missile della batteria I-HAWK |
| `data/armi/kab500l.toml` | la bomba a guida laser del Prizrak |
| `data/danni/prizrak.toml` | vulnerabilità del Prizrak in volo, contro la frammentazione dell'HAWK |
| `data/danni/sito_ihawk.toml` | vulnerabilità degli elementi della batteria per ruolo, contro lo scoppio della KAB-500L |

## Formule (le stesse di `engine/nucleo/src/armi.cpp`)

Lo strumento rifà il punto materiale del motore riga per riga: se cambia il motore, va cambiato anche qui.

### Atmosfera e resistenza

- ISA fino a 20 km: troposfera con gradiente −6,5 K/km fino a 11 km, poi isoterma a 216,65 K.
  `ρ = p/(R·T)`, `a = √(1,4·R·T)`, R = 287,053.
- `D = ½·ρ·v²·S·Cd(M)`, con `S = π·d²/4` e `Cd` interpolato in modo lineare nella tabella `cd_mach`/`cd`, costante
  fuori dagli estremi.

### Spinta e massa

- Spinta a fasi: la fase in corso dà la sua spinta, finite le fasi la spinta è zero.
- La massa cala in modo **lineare** dalla massa al lancio alla massa vuota lungo tutto il tempo di combustione (somma
  delle durate), anche se la spinta forte brucia in realtà più in fretta. Le spinte del MIM-23B sono tarate con questa
  regola.
- Impulso specifico di controllo: `Isp = Σ(durata·spinta) / ((massa − massa_vuota)·g₀)`.

### Guida (dossier 06 §7.1)

Navigazione proporzionale in forma vettoriale, con `r` dal missile al punto da inseguire e `w` la velocità relativa:

    Vc = −(r·w)/|r|            ω = (r × w)/|r|²            a = N'·Vc·(ω × r̂) + g₀·ẑ

- Si tiene solo la parte di `a` perpendicolare alla velocità (le superfici non spingono avanti).
- Limite: `|a| ≤ g_max·g₀`, compensazione della gravità compresa.
- Guida solo se `t ≥ ritardo_guida_s` e se il punto è dentro `cercatore_cono_deg` attorno alla **velocità** (non
  all'asse: è un punto materiale).
- Semiattiva (`sar`): il punto è il bersaglio, finché l'illuminatore lo illumina. Laser: il punto è la macchia, finché
  il designatore è acceso.

### Integrazione e spoletta

- Eulero semi-implicito (prima la velocità, poi la posizione) a 240 Hz.
- Spoletta di prossimità: in ogni sotto-passo, moto relativo lineare tra le due posizioni; si prende il punto di
  massimo avvicinamento dentro il passo e si scoppia **al primo passo** in cui è entro `raggio_spoletta_m`. Contro un
  bersaglio in avvicinamento il missile scoppia quindi a 11–15 m anche se passerebbe più vicino (riga «distanza di
  scoppio»): la letalità del Prizrak tiene conto di questo.
- Impatto: quando la quota scende sotto il terreno. Lo strumento usa un suolo piatto a quota 0 (ISA del livello del
  mare); Fulda sta a 300–500 m, la differenza nei tempi è sotto l'1%.

### La balistica comune della 0.73 (`simula_073`, `forze_073`, `young`)

Dal nodo 73 il motore ha due integrazioni: quella sopra resta per i nastri di prima (regola `balistica_073` spenta, la
KAB coi valori di `[prima_della_073]`: 525 kg); quella nuova vale per tutto ciò che cade o si spara. Lo strumento le
rifà tutte e due; le prove di `engine/test/prove_balistica.cpp` confrontano il motore coi numeri della sezione 6.

- **RK4** a sotto-passi di 1/120 s sullo stato (x, y, z, vx, vy, vz); la massa e la spinta seguono il tempo di ogni stadio.
- **Aria relativa**: `v_r = v − w`, con w il vento medio (est, nord) per altezza sul suolo. Resistenza `½·ρ·v_r²·S·Cd(M_r)`
  lungo `v_r`; spinta lungo `v_r`. Con la resistenza lungo l'aria relativa la **regola del ritardo** `d = W·(t − x/V₀)`
  è esatta (dossier 31 §7.3): le prove la usano come controllo.
- **Aria vera**: pressione dell'ISA alla quota, temperatura dal meteo del giorno (`temperatura_aria`, dossier 07 §2.6),
  `ρ = p/(R·T)`, `a = √(1,4·R·T)`. Lo strumento usa l'ISA.
- **Freno**: `½·ρ·v_r²·Cd_f·A_f·k(t)`, con k che cresce da 0 a 1 fra `apertura_s` e `apertura_s + piena_s`.
- **Motore**: le fasi partono dopo `ritardo_accensione_s`; finché spinge, il Cd prende `cd_motore_acceso`.
- **Guida**: la legge della 0.72 (sopra), sulla velocità rispetto al suolo; solo per `sar`, `laser` e `comando`.
- **Impatto**: interpolato nel sotto-passo sul segmento fra i due stati (il motore lo cerca per bisezione sul terreno
  vero e coi corpi del mondo; lo strumento ha il suolo piatto a quota 0).
- **Young** (dossier 16 §2.9): `D = 0,000018·S·N·K·(m/A)^0,7·(V − 30,5)` sopra 61 m/s, `0,0008·S·N·K·(m/A)^0,7·ln(1 +
  2,15·10⁻⁴·V²)` sotto; K = 0,46·m^0,15 per m < 182 kg su roccia e calcestruzzo (S < 5), 0,27·m^0,4 per m < 27 kg nei
  suoli, altrimenti 1.

## Ipotesi dello strumento (non sono nei dati)

### KAB-500L: richiamata e sgancio (dossier 17 §8.5)

Aereo a velocità costante (950 km/h) che tira `n` g da volo livellato fino alla salita γ:

    dγ/dt = g₀·(n − cos γ)/V        dx/dt = V·cos γ        dz/dt = V·sin γ

La bomba parte con la velocità dell'aereo (l'eiettore, 6 m/s verso il basso, è trascurato). Per la prova guidata il
laser si accende 12 s prima dell'impatto balistico (concept §5: «servono 12 s») su un punto a 4,6 km dallo sgancio, e
su punti spostati di ±200 m (errore di sgancio). Il motore guida senza rumore: l'errore viene sotto il metro. Il CEP di
7 m del dossier 03 dovrà venire dal tremolio della macchia e dall'inseguimento della torretta, non dalla bomba.

### MIM-23B: lancio

- Lanciatore a 3 m dal suolo; uscita dalla rotaia a 30 m/s; puntato al punto d'incontro stimato a 700 m/s medi più
  5° in elevazione, mai sotto 10° (STIMA [B]: la logica vera del lanciatore la deciderà `engine/app/difesa.cpp`).
- Bersaglio in volo rettilineo a quota costante e 250 m/s, in avvicinamento.
- «Incontro a 40 km»: bisezione sulla distanza di lancio finché lo scoppio avviene a 40 km obliqui dal lanciatore.

### Taratura del MIM-23B

Il dossier 04 §2.13 chiede 40 km in ~55 s (700 m/s medi) e Mach 2,5. Con un impulso specifico plausibile (~245 s) il
missile arriva a Mach 2,5–2,6 alla fine della spinta forte e poi deve tenere la velocità. Con Cd supersonici «da
manuale» (0,3–0,4 sull'area del corpo) a 3–6 km di quota perde circa 400 m/s nei 30 s dopo lo spegnimento e impiega
65–70 s. Per stare nei tempi del dossier:
- Cd supersonico basso: 0,30 a Mach 1,2, 0,19 a Mach 2, 0,16 a Mach 3;
- mantenimento forte: 8,5 kN per 21 s;
- bersaglio di riferimento a 10 km, cioè in quota come dice il dossier 04 §2.3. A 6 km servono 60 s.

È una taratura di gioco, non aerodinamica: è scritta come tale nel file.

## Vulnerabilità

### Prizrak contro l'HAWK (dossier 06 §7.5)

    P_distruzione = 2^(−(m/r₅₀)²)      r₅₀ = 15 m
    P_danno       = 2^(−(m/r_d)²)      r_d = 40 m

`m` è la distanza di scoppio. r₅₀ è l'estremo alto dei 10–15 m del dossier, perché la spoletta del motore scoppia a
11–15 m. Con lo scoppio a 11,8 m del caso a 40 km si ha Pk 0,65 per missile e 0,88 per «Ripple Two», contro le Pk
dichiarate di 0,7–0,9 del dossier 06 §7.5.

### Sito I-HAWK contro la KAB-500L

Carica: W_aria = 159 kg TNT (dossier 16 §2.2), scoppio al suolo.

- **Soffio** (dossier 16 §2.4), Kingery-Bulmash nella forma di Swisdak, pressione incidente al suolo:

      Z = R/W^(1/3)        ΔP = exp(Σ cᵢ·(ln Z)ⁱ)  kPa        (coefficienti nel dossier 16 §2.4)

  Controllo: 75,8 kPa a 20 m (dossier 16 §9.5 caso 4: 76). Raggi per 159 kg: 200 kPa a 12,6 m; 140 a 14,9; 100 a
  17,4; 70 a 20,8; 35 a 30,7; 20 a 44,0; 10 a 73,2.
- **Soglie** (dossier 16 §2.6): danno grave per antenne 35–70 kPa, shelter 70–140 kPa, mezzi 100–200 kPa; danno
  lieve per antenne 10–20, shelter 20–35, mezzi 35–70. Prova: il 50% di «fuori uso» cade fra i raggi del danno grave
  (per generatori e lanciatori fino a 1,5 volte il raggio esterno, per l'incendio); il 50% di «danno» non è più vicino
  del raggio del danno lieve.
- **Schegge** (dossier 16 §2.7): per la KAB-500L circa 6500 schegge oltre 10 g, il 65% nella fascia laterale
  (f_Ω ≈ 0,26):

      n(R) ≈ 6500·0,65/(4π·R²·0,26) ≈ 1300/R²   schegge per m²        P_colpo = 1 − exp(−n·A·k)

  A è l'area esposta e k la probabilità che un colpo rompa qualcosa che serve (STIMA per ruolo, nei commenti del
  file). Il danno combina soffio lieve e schegge: `P_danno = 1 − (1 − P_soffio)·(1 − P_schegge)`, smorzato oltre i
  150 m (rallentamento delle schegge) e zero a 300 m.
- **Scenario del dossier 16 §9.4** (KAB sull'HPI della sezione A, a 7 m): HPI distrutto, PAR a 53 m danneggiato con
  buona probabilità, qualche lanciatore danneggiato, l'HPI della sezione B intatto (la batteria resta con una sezione).

## Che cosa non c'è

- Rumore del cercatore, glint, tremolio della macchia laser: la guida è perfetta e la distanza di passaggio viene
  solo dai limiti di g e di cono.
- Contromisure, notch Doppler e perdita dell'illuminatore: stanno nel motore (difesa e radar), non nell'arma.
- Scalatura delle tabelle di danno con la carica (Hopkinson): le tabelle del sito valgono per la KAB-500L.
