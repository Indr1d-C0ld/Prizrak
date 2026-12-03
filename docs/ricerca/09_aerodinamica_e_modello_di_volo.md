# 09 — Aerodinamica, motori, masse e modello di volo a 6 gradi di libertà (dossier per «Prizrak»)

> Ambito: come costruire il modello di volo del gioco (visione §9) e con quali dati riempirlo. Equazioni del moto,
> integratori, atmosfera, vento e turbolenza, effetto suolo (§1); coefficienti aerodinamici e come stimarli per un aereo
> fittizio (§2); comandi di volo e autopilota sovietici dell'epoca (§3); motore sul modello dell'AL-31F e prese a S (§4);
> masse e baricentro del Prizrak **monoposto** (§5); carrello (§6); tabelle di collaudo (§7); danni e guasti (§8);
> conseguenze per il codice, l'IA e i test (§9); lacune e bibliografia (§10).
> Lo stesso modello vale per tutti gli aerei, amici e nemici (visione §2.7). Passo fisso 1/30 s con sotto-passi.
> Compilato: 30 ottobre 2026. Collegamenti: scheda del Prizrak nel dossier 01 §7, baie nel dossier 03 §8.2, avionica nel
> dossier 02, firme IR nel dossier 06 §5.

---

## 0. Convenzioni e avvertenze

**Unità.** SI: m, kg, s, N, Pa, K, rad. Velocità anche in km/h, spinte anche in kgf (1 kgf = 9,80665 N) dove le fonti
sovietiche le danno così. "q" = pressione dinamica ½·ρ·V². "c̄" = corda media aerodinamica. "MAC" = stessa cosa, in %.

**Confidenza** accanto a ogni dato o formula:
- **[A]** alta: formula da manuale classico verificata, oppure dato con due o più fonti concordi, oppure dato letto
  direttamente in un file o documento primario in questa sessione.
- **[M]** media: una sola fonte affidabile, oppure conoscenza consolidata di testi non riletti per intero qui.
- **[B]** bassa: stima, fonte debole (forum, sito divulgativo), fonti in conflitto.

**STIMA** = valore proposto per il gioco, non dato storico. **CALCOLO** = numero ottenuto in questo dossier con script
Python nello scratchpad (non incluso nel progetto); la confidenza è quella degli ingressi.

**Sigle delle fonti** tra parentesi quadre, es. `[SL]`. Elenco con URL nella §10.2.

**Fatti e invenzione.** I dati di aerei e motori reali stanno nelle tabelle "fatti" e portano la confidenza della fonte.
Tutto ciò che riguarda il Prizrak sta nei paragrafi e nelle tabelle intitolati **"Proposta per il Prizrak"**,
**«SDU-6S»**, **«SAU-6S»**, **«izdeliye 99S»**, nella §5 e nella §7.1: è invenzione motivata, **[B]** per definizione.

**Libri protetti.** Stevens & Lewis, Raymer, Mattingly, Etkin, Currey, Knacke sono libri non liberamente consultabili:
le formule qui sono quelle standard, riformulate. Dove il dato viene da un file aperto che riproduce il libro (codice del
modello F-16 di Stevens & Lewis, modelli JSBSim) lo si dice.

**Notazione sovietica** (importante per leggere airwar.ru, manuali e testi russi) **[M]** `[GOST20058]`: assi corpo
OX in avanti, **OY verso l'alto**, OZ verso l'ala destra. Angoli: attacco α, derapata β, **rollio γ**, beccheggio ϑ,
imbardata ψ. Coefficienti: **Cy = portanza**, Cx = resistenza, Cz = forza laterale; mz = momento di beccheggio,
mx = rollio, my = imbardata. Il gioco usa la convenzione occidentale (z verso il basso, CL, CD, Cm): i dati russi vanno
convertiti con attenzione ai segni.

---

## 1. Architettura del modello di volo

### 1.1 Schema generale

Un passo di simulazione, per ogni aereo, nell'ordine **[A]** (struttura di JSBSim e di Stevens & Lewis) `[JSB-RM]` `[SL]`:

1. **Atmosfera e vento** nel punto dell'aereo: T, p, ρ, a, vento medio, raffica di turbolenza.
2. **Dati d'aria**: velocità rispetto all'aria V, α, β, Mach, q, quota sul terreno (per l'effetto suolo e il radar
   altimetro).
3. **Comandi di volo** (§3): ingressi del pilota o dell'IA → leggi di controllo → attuatori con limiti di posizione e
   velocità → deflessioni delle superfici.
4. **Motori** (§4): leva → regolatore → dinamica dei giri → spinta, consumo, temperature.
5. **Aerodinamica** (§2): coefficienti da tabelle → forze e momenti.
6. **Carrello** (§6) se una ruota è vicina al suolo.
7. **Masse** (§5): massa, baricentro e inerzie con il carburante e i carichi attuali.
8. **Equazioni del moto** (§1.2) → derivate di stato → integratore (§1.3).

Lo stato è lo stesso per tutti gli aerei: posizione, velocità in assi corpo (u, v, w), quaternione d'assetto, velocità
angolari (p, q, r), più gli stati interni (giri dei motori, posizioni degli attuatori, carburante per serbatoio, filtri
della turbolenza, corsa degli ammortizzatori).

### 1.2 Equazioni del moto a 6 gradi di libertà

Corpo rigido, massa che varia lentamente (si trascurano i termini di massa variabile), assi corpo con x avanti, y a
destra, z in basso **[A]** `[SL]` `[JSB-RM]`.

**Traslazione** (X, Y, Z = somma di forze aerodinamiche, di spinta e del carrello in assi corpo; g in assi corpo dal
quaternione):

    u̇ = r·v − q·w + X/m + gx
    v̇ = p·w − r·u + Y/m + gy
    ẇ = q·u − p·v + Z/m + gz

Con gli angoli di Eulero: gx = −g·sinθ, gy = g·cosθ·sinφ, gz = g·cosθ·cosφ.

**Rotazione** con il prodotto d'inerzia Ixz (aereo simmetrico) e il momento angolare dei motori hE lungo x **[A]** `[SL]`:

    Γ  = Ixx·Izz − Ixz²
    ṗ = [ Izz·L + Ixz·N + Ixz·(Ixx − Iyy + Izz)·p·q − (Izz·(Izz − Iyy) + Ixz²)·q·r ] / Γ
    q̇ = [ M + (Izz − Ixx)·p·r − Ixz·(p² − r²) − r·hE ] / Iyy
    ṙ = [ Ixz·L + Ixx·N + (Ixx·(Ixx − Iyy) + Ixz²)·p·q − Ixz·(Ixx − Iyy + Izz)·q·r ] / Γ   (+ termine q·hE)

Il termine giroscopico del motore: −r·hE si somma al momento di beccheggio M; +q·hE si somma al momento d'imbardata N,
quindi entra in ṙ (con Ixx/Γ) e un poco in ṗ (con Ixz/Γ) **[A]** `[SL]` `[AB-F16]`. Nel
modello F-16 di Stevens & Lewis hE = 160 slug·ft² /s ≈ 217 kg·m²/s **[A]** `[AB-F16]`. Per due motori co-rotanti si
sommano. Il verso di rotazione dell'AL-31F non è stato trovato **[lacuna]**.

**Assetto con quaternione** (niente singolarità a ±90° di beccheggio) **[A]**:

    q̇uat = ½ · quat ⊗ (0, p, q, r)

Dopo ogni passo si rinormalizza il quaternione: gli integratori espliciti non ne conservano la norma **[A]** `[USPTO-QUAT]`.
Gli angoli di Eulero (sequenza 3-2-1: imbardata, beccheggio, rollio) si ricavano solo per strumenti e IA.

**Spostamento del baricentro.** Le tabelle aerodinamiche sono riferite a un punto fisso (xref). Con il baricentro in
xcg i momenti si trasportano così **[A]** (è la forma del codice di Stevens & Lewis) `[AB-F16]`:

    Cm_cg = Cm_ref + CZ·(xref − xcg)          (xref, xcg in frazioni di c̄)
    Cn_cg = Cn_ref − CY·(xref − xcg)·c̄/b

**Forze in assi vento → corpo.** Le tabelle danno di solito CL e CD (assi vento) oppure CX e CZ (assi corpo). Conversione
**[A]**: CX = −CD·cosα + CL·sinα; CZ = −CD·sinα − CL·cosα (con β = 0; con β serve la matrice completa).

### 1.3 Integratori e stabilità al passo scelto

**Limiti di stabilità** (regione di stabilità assoluta sull'asse reale negativo e sull'asse immaginario) **[A]**:

| Metodo | Valutazioni per passo | Ordine | Decadimento stabile se \|λ·Δt\| < | Oscillazione (λ = iω) |
|---|---|---|---|---|
| Eulero esplicito | 1 | 1 | 2 | **sempre instabile** (l'ampiezza cresce) |
| Eulero semi-implicito (simplettico: prima le velocità, poi le posizioni) | 1 | 1 | — | stabile se ω·Δt < 2, energia limitata |
| Adams-Bashforth 2 | 1 (riusa il passo prima) | 2 | 1 | instabile debole |
| Runge-Kutta 4 | 4 | 4 | 2,785 | stabile se ω·Δt < 2,83 |

**Che cosa usa JSBSim** **[M]** `[JSB-PROP]`: velocità (traslazione e rotazione) con Adams-Bashforth 2, posizioni e
assetto con regola trapezia; sono disponibili anche Eulero e AB da 2 a 4. Il passo di default è 1/120 s **[M]**
`[JSB-RM]`.

**Tempi caratteristici da coprire** (STIMA per un caccia, ordini di grandezza) **[B]**:

| Dinamica | λ o ω tipici | λ·Δt con Δt = 1/30 s | λ·Δt con Δt = 1/120 s |
|---|---|---|---|
| Corto periodo in beccheggio | ω 3–6 rad/s | 0,1–0,2 | 0,03–0,05 |
| Modo di rollio | λ −2…−10 /s | 0,07–0,33 | 0,02–0,08 |
| Attuatore di un fly-by-wire (τ 0,03–0,05 s) | λ −20…−33 /s | 0,7–1,1 | 0,2–0,3 |
| Ammortizzatore del carrello (F-16 JSBSim: k = 547 kN/m per gamba, ~4,5 t per gamba) | ω ≈ 11 rad/s (CALCOLO) | 0,37 | 0,09 |
| Pneumatico rigido, attrito di rotolamento con strisciamento | ω 30–100 rad/s, λ fino a −200 /s | 1–7 | 0,25–1,7 |
| Motore (dinamica dei giri) | τ 0,5–2 s | < 0,07 | — |

**Proposta [B]** per il Prizrak e per tutti gli aerei:
- **Fotogramma logico a 1/30 s** (visione); **4 sotto-passi da 1/120 s** per la dinamica del velivolo, come JSBSim.
- **RK4** per il corpo rigido in volo (4 valutazioni × 4 sotto-passi = 16 valutazioni per fotogramma).
- **Attuatori e motori** come stati del primo ordine integrati in forma esatta (x ← x_c + (x − x_c)·e^(−Δt/τ)), che è
  stabile per qualunque Δt **[A]**.
- **Carrello a terra**: 8 sotto-passi da 1/240 s con Eulero semi-implicito solo per gli stati delle gambe e delle ruote,
  quando una ruota è entro 5 m dal suolo. Le condizioni di passaggio sono discrete e deterministiche.
- **Aerei lontani** con il modello ridotto della §9.3, 1 sotto-passo.

**Determinismo** (necessario per il replay della visione §10.4) **[A]** come principio, **[B]** come ricetta:
- passo e numero di sotto-passi fissi, mai adattivi su soglie continue;
- stesse opzioni di compilazione su tutte le piattaforme: niente `-ffast-math`, contrazione FMA disattivata
  (`-ffp-contract=off`), stessa libreria matematica (o funzioni trigonometriche nostre);
- turbolenza e guasti casuali dal generatore deterministico della missione, mai dall'orologio;
- ordine fisso di aggiornamento degli aerei (per indice), nessuna dipendenza dall'ordine dei thread.

### 1.4 Sistemi di riferimento

| Sistema | Uso | Nota |
|---|---|---|
| Corpo (x avanti, y destra, z giù) | equazioni del moto, aerodinamica | origine nel punto di riferimento delle tabelle |
| Vento / stabilità | CL, CD, α, β | ruotato di α e β rispetto al corpo |
| Locale NED (nord, est, giù) | assetto, strumenti | si sposta con l'aereo |
| ECEF (centro Terra, WGS-84) in doppia precisione | posizioni di tutti i mezzi | evita errori di flat-earth su teatri da 1000 km |
| Geodetico (lat, lon, quota sull'ellissoide) | mappe, DEM, briefing | conversione con WGS-84 **[A]** |

**Proposta [B]**: posizioni in ECEF a 64 bit; dinamica in assi corpo a 64 bit (in C++ i `double` non costano molto di più
dei `float` per poche decine di aerei); Terra non rotante nel gioco. La Terra rotante (Coriolis ~2·Ω·V ≈ 0,04 m/s² a
300 m/s, **CALCOLO**) si accende solo per i test della NASA (§9.4), che la richiedono **[A]** `[NESC]`.

### 1.5 Atmosfera standard ISA e non standard

**ISA fino a 20 km** (ICAO, US Standard Atmosphere 1976; la norma sovietica GOST 4401-81 corrisponde a ISO 2533 e
lavora sulla quota geopotenziale) **[A]** `[US76]` `[GOST4401]`:

    troposfera (h ≤ 11 000 m): T = 288,15 − 0,0065·h ;  p = 101 325·(T/288,15)^5,25588
    stratosfera (11–20 km):     T = 216,65 ;           p = 22 632·exp(−g·(h − 11 000)/(R·216,65))
    ρ = p/(R·T),  R = 287,053 J/(kg·K),  a = √(1,4·R·T)

CALCOLO di controllo **[A]**: ρ = 1,2250 a 0 m; 1,1116 a 1000 m; 0,7361 a 5000 m; 0,3639 a 11 000 m; 0,1937 a 15 000 m.
a = 340,3 m/s al suolo, 295,1 m/s sopra gli 11 km. Le quote sono geopotenziali: a 15 km la differenza con la quota
geometrica è ~35 m, trascurabile per il gioco **[A]**.

**Atmosfera non standard [A]** come metodo, **[B]** come valori:
- **Giorno caldo o freddo**: T(h) = T_ISA(h) + ΔT, con ΔT costante fino alla tropopausa e poi raccordato. La pressione
  si ottiene integrando l'equazione idrostatica dp/dh = −ρ·g con la T vera.
- **Pressione al suolo**: QNH del meteo di missione; la quota di pressione (quella dell'altimetro) differisce dalla
  quota geometrica. Nella pratica sovietica l'altimetro si regolava sul **QFE** (zero sulla pista) in mm di mercurio
  **[M]**: utile per il cockpit e la fraseologia.
- **Profili per teatro** (dal futuro dossier meteo): Kola d'inverno ΔT ≈ −20…−30 K; Golfo d'estate ΔT ≈ +20…+25 K
  **[B]**. Il caldo riduce molto la spinta (§4.2) e allunga il decollo.
- **Umidità**: effetto trascurabile sul volo; serve per scie, IR e radar (dossier 06 §5.2, futuro dossier meteo).

L'atmosfera è un modulo unico condiviso con radar, IR e balistica.

### 1.6 Vento e turbolenza

**Vento medio**: campo per quota (dal meteo di missione) interpolato nel tempo. Vicino al suolo, profilo logaritmico
**[M]** `[DRY-MW]`:

    V(h) = W20 · ln(h/z0) / ln(6,1/z0)        (W20 = vento a 6,1 m, z0 = rugosità: ~0,05 m pista, 0,5–1 m bosco)

**Turbolenza di Dryden** (MIL-F-8785C, ripresa da MIL-HDBK-1797) **[M]** `[DRY-WP]` `[DRY-MW]`. Filtri formativi
pilotati da rumore bianco unitario:

    Hu(s) = σu·√(2Lu/(π·V)) · 1 / (1 + (Lu/V)·s)
    Hv(s) = σv·√(2Lv/(π·V)) · (1 + 2√3·(Lv/V)·s) / (1 + 2·(Lv/V)·s)²       (Hw uguale con σw, Lw)
    Hp(s) = σw·√(0,8/V)·(π/(4b))^(1/6) / ((2Lw)^(1/3)·(1 + (4b/(π·V))·s))
    Hq(s) = (±s/V) / (1 + (4b/(π·V))·s) · Hw(s)
    Hr(s) = (∓s/V) / (1 + (3b/(π·V))·s) · Hv(s)

(b = apertura alare. Hp è nella forma riportata da Wikipedia; la MIL-F-8785C scrive Lw^(1/3) al posto di (2Lw)^(1/3):
le due forme coincidono una volta scelte le scale della rispettiva norma **[M]** `[DRY-MW]`.)

**Scale e intensità** (forma MIL-F-8785C; quote h in **piedi** nelle formule originali) **[M]** `[DRY-MW]`:
- **Bassa quota (< 1000 ft ≈ 300 m)**: Lw = h; Lu = Lv = h / (0,177 + 0,000823·h)^1,2; σw = 0,1·W20;
  σu = σv = σw / (0,177 + 0,000823·h)^0,4. W20: 15 nodi leggera, 30 moderata, 45 forte. Assi orientati col vento medio.
- **Media e alta quota (> 2000 ft ≈ 600 m)**: Lu = Lv = Lw = 1750 ft (533 m); σ da tabella per quota e probabilità di
  superamento. Assi corpo.
- **Tra 1000 e 2000 ft**: interpolazione lineare.

**Von Kármán** dà spettri più fedeli ma con esponenti frazionari: non ha filtri razionali esatti. Per il gioco basta
Dryden **[M]** `[DRY-MW]`.

**Discretizzazione [B]**: filtri del primo e secondo ordine discretizzati con trasformata bilineare al sotto-passo;
rumore gaussiano dal generatore della missione; varianza del rumore discreto = 1/Δt. La turbolenza si calcola una
volta per aereo per sotto-passo (non per superficie). Le raffiche discrete "1 − coseno" servono per i fronti e i
temporali.

**Effetti di gioco [B]**: a bassa quota il carico alare alto del Prizrak (~420 kg/m²) attenua le raffiche, come sul
Su-24 (la cui ala ha carico alto e dà "un volo stabile a bassa quota e poca risposta alle raffiche") **[M]** `[WP-SU24]`.
Il radar altimetro e l'inseguimento del terreno devono vedere la stessa turbolenza.

### 1.7 Effetto suolo

Vicino al suolo il vortice d'estremità è ostacolato: cala la resistenza indotta e cresce un po' la portanza.

**Resistenza indotta** (Prandtl–Wieselsberger, h = altezza dell'ala sul suolo, b = apertura) **[M]** `[MANTLE]`:

    CDi_suolo = CDi · (1 − σ),   σ = (1 − 1,32·h/b) / (1,05 + 7,4·h/b)     (per h/b ≤ ~0,25–0,5)

CALCOLO di controllo: h/b = 0,1 → riduzione 48%; h/b = 0,25 → 23%. Concorda con i valori divulgativi (47,6% e 23,5%)
**[A]** `[MANTLE]`. Esiste anche la forma di McCormick φ = (16h/b)²/(1 + (16h/b)²), che dà riduzioni minori: i due
modelli non coincidono **[M]**.

**Tabelle già pronte in JSBSim** (fattori moltiplicativi in funzione di h/b) **[A]** (file letti) `[JSB-F16]` `[JSB-C172]`:

| h/b | 0 | 0,1 | 0,2 | 0,3 | 0,4 | 0,5 | 0,6 | 0,8 | 1,0 |
|---|---|---|---|---|---|---|---|---|---|
| Portanza, F-16 | 1,229 | 1,124 | 1,124 | 1,105 | 1,041 | 1,034 | 1,019 | 1,003 | 1,000 |
| Portanza, C172 | 1,203 | 1,127 | 1,073 | 1,046 | 1,028 | 1,019 | 1,013 | 1,006 | 1,002 |
| Resistenza indotta, C172 | 0,480 | 0,515 | 0,709 | 0,815 | 0,882 | 0,928 | 0,962 | 1,000 | — |

Il file F-16 cita prove NASA di effetto suolo dinamico su F-15 e su un'ala a doppia freccia **[A]** `[JSB-F16]`.

**Proposta per il Prizrak [B]**: b = 14 m, ala bassa a ~1,6 m dal suolo con carrello estratto (STIMA): h/b ≈ 0,11
all'atterraggio → +12% di portanza e −45% di resistenza indotta al contatto. Usare la tabella F-16 per la portanza e la
formula di Wieselsberger per la resistenza. C'è anche un momento picchiante in effetto suolo: da tarare in modo che
l'aereo "galleggi" un poco all'arrotondata.

### 1.8 Modelli aperti da usare come base

| Modello | Che cosa dà | Limiti | Conf. |
|---|---|---|---|
| **NASA TP-1538** (Nguyen et al., 1979) | Tabelle aerodinamiche dell'F-16 dalla galleria del vento: α da −20° a 90°, β ±30°, effetti di stabilizzatore, alettoni, timone, flap di bordo d'attacco, derivate di smorzamento; simulazione di stallo e post-stallo a bassa velocità con stabilità longitudinale rilassata | Bassa velocità (niente Mach); un solo aereo | [A] `[TP1538]` |
| **Stevens & Lewis**, *Aircraft Control and Simulation* (Appendice A) | Versione ridotta delle tabelle TP-1538 (α −10…45°, passo 5°), motore F100 a tabelle, codice di riferimento, casi di trim | Copertura minore del TP-1538 | [A] `[SL]` `[AB-F16]` |
| **Morelli (1998)** | Polinomi globali che approssimano le stesse tabelle F-16 | Approssimazione | [M] `[MORELLI]` `[AB-F16]` |
| **JSBSim** (motore di volo aperto, C++) | Struttura completa: atmosfera, propagazione, motori a turbina, carrello, comandi, file XML; modello F-16A Block 32 da TP-1538 con correzioni di Mach, effetto suolo, carrello | Alcuni modelli sono amatoriali | [A] `[JSB-RM]` `[JSB-F16]` |
| **Casi di prova NESC** (NASA/TM-2015-218675) | Casi di confronto per simulatori a 6 gradi di libertà (sfera, mattone che rotola, F-16 in volo livellato subsonico e supersonico, manovre); sette simulatori confrontati, tra cui JSBSim | Richiede Terra rotante e WGS-84 | [A] `[NESC]` |

**Dati di controllo del modello F-16 di Stevens & Lewis** **[A]** (letti nel codice che lo riproduce; ho verificato che
le costanti c5 = (Izz − Ixx)/Iyy = 0,9604 e c7 = 1/Iyy = 1,792·10⁻⁵ sono coerenti con le inerzie) `[AB-F16]`:

| Grandezza | Valore originale | SI (CALCOLO) |
|---|---|---|
| Peso | 20 490 lb (massa 636,9 slug) | 9295 kg |
| S, b, c̄ | 300 ft², 30 ft, 11,32 ft | 27,87 m², 9,144 m, 3,450 m |
| Ixx, Iyy, Izz, Ixz | 9496, 55 814, 63 100, 982 slug·ft² | 12 875, 75 674, 85 552, 1331 kg·m² |
| Baricentro di riferimento | 0,35 c̄ | — |
| hE del motore | 160 slug·ft²/s | 217 kg·m²/s |

Il modello JSBSim dell'F-16 usa le stesse inerzie (con Ixz di segno opposto per la sua convenzione) e 17 400 lb a vuoto
**[A]** `[JSB-F16]`.

---

## 2. Aerodinamica

### 2.1 Struttura dei coefficienti

Forma "a somma di contributi", come TP-1538 e JSBSim **[A]** `[TP1538]` `[JSB-F16]`. Ogni termine è una tabella a 1–3
ingressi interpolata linearmente. Con p̂ = p·b/(2V), q̂ = q·c̄/(2V), r̂ = r·b/(2V), α̇̂ = α̇·c̄/(2V):

    CL = CL(α, M) + ΔCL_δe(α, δe, M) + ΔCL_flap(α, δf) + ΔCL_lef(α, δlef) + CLq·q̂ + CLα̇·α̇̂ ; poi × fattore suolo
    CD = CD(α, M) + ΔCD_δe(α, δe) + ΔCD_Mach(M) + ΔCD_carrello + ΔCD_aerofreno + ΔCD_baie + ΔCD_carichi + ΔCD_danni
    Cm = Cm(α, δe, M) + ΔCm_flap + ΔCm_baie + Cmq·q̂ + Cmα̇·α̇̂ + trasporto del baricentro (§1.2)
    CY = CY(β, α) + CYδa·δa + CYδr·δr + CYp·p̂ + CYr·r̂
    Cl = Cl(α, β, M) + Clδa(α, β)·δa + Clδr(α, β)·δr + Clp(α)·p̂ + Clr(α)·r̂
    Cn = Cn(α, β, M) + Cnδa(α, β)·δa + Cnδr(α, β)·δr + Cnp(α)·p̂ + Cnr(α)·r̂

Forze: L = q·S·CL ecc.; momenti: rollio q·S·b·Cl, beccheggio q·S·c̄·Cm, imbardata q·S·b·Cn.

**Ordini di grandezza dal modello F-16 di Stevens & Lewis** (tabelle lette, α = 0 salvo dove detto) **[A]** `[AB-F16]`:
- CZ(α): −0,100 a 0°, −0,415 a 5°, −1,053 a 15°, −2,248 a 40° → pendenza della portanza ≈ 0,063 /° (3,6 /rad).
- CY = −0,02·β(°) + 0,021·(δa/20°) + 0,086·(δr/30°).
- Derivate di smorzamento a α = 0: Cmq = −5,23; Clp = −0,443; Cnr = −0,378; CZq = −28,9.
- **Anomalia**: la tabella dà Cmq = −0,540 a α = −5°, tra −7,21 e −5,23. Sembra un errore di trascrizione (−5,40?). Da
  controllare sul TP-1538 prima di usare il dato **[B]**.

**Dati d'ingresso per il gioco**: α da −20° a +90° (serve per la vite e la caduta dopo un danno), β da −30° a +30°,
Mach da 0 a 2,0. Tabelle a passo 2–5° in α, 5° in β, 0,1–0,2 in Mach dove cambia tutto (0,8–1,3).

### 2.2 Come stimare i coefficienti di un aereo fittizio

Procedura proposta **[B]** (metodo), con fonti di base **[A]**/**[M]**:

1. **Geometria**: modello 3D semplificato (pianta, sezioni, derive, prese) in OpenVSP. CALCOLO per il Prizrak (ala
   trapezoidale, S = 62 m², b = 14 m, rastremazione 0,2 STIMA): allungamento AR = 3,16; corda alla radice 7,38 m; corda
   d'estremità 1,48 m; **c̄ = 5,08 m** a 2,72 m dall'asse; il bordo d'attacco di c̄ sta 3,02 m dietro quello della radice.
2. **Derivate a piccoli angoli** con metodi semi-empirici (USAF DATCOM e Digital DATCOM, pubblici) **[A]** `[DATCOM]`, e
   con un metodo a pannelli o a vortici (VSPAERO). CALCOLO con la formula DATCOM della pendenza di portanza dell'ala
   (freccia a metà corda 34,6°): **CLα ≈ 3,1 /rad a M 0,2; 3,5 /rad a M 0,8; 3,7 /rad a M 0,9** (ala sola).
3. **Taratura su aerei reali simili**: si confrontano i risultati del metodo 2 applicato all'F-16 con le tabelle TP-1538,
   e si porta lo stesso fattore di correzione sul Prizrak. Lo stesso per le altre derivate.
4. **Forma ad alti angoli** (α > 20°, post-stallo, vite): si prendono le curve dell'F-16 (TP-1538) e si riscalano sui
   valori a piccoli angoli del Prizrak. Per le forme con spigoli si aggiungono i dati NASA sulle fusoliere a spigolo
   (§2.3).
5. **Comprimibilità**: Prandtl–Glauert fino a M 0,7; incremento di resistenza d'onda transonico e supersonico dalla
   regola delle aree (Sears-Haack) o, più semplice, dal profilo F-16 di JSBSim (+0,023 a M 1,1; +0,015 a M 1,8)
   **[A]** `[JSB-F16]` riscalato per la forma meno "affusolata" del Prizrak **[B]**.
6. **Controllo di coerenza**: trim a varie quote e velocità, prestazioni della §7, qualità di volo (corto periodo,
   rollio olandese) entro i limiti delle norme MIL-F-8785C come riferimento qualitativo **[M]**.

**Dati pubblici di aerei simili** (che cosa esiste, in sintesi):

| Aereo | Dati aerodinamici aperti | Uso |
|---|---|---|
| F-16 | Tabelle complete TP-1538, Stevens & Lewis, JSBSim **[A]** | base numerica e forma delle curve |
| Su-27 | Ala di 62,04 m², come il Prizrak **[M]** `[RUW-SU27]`; prestazioni da manuale di volo (§7); coefficienti aperti non trovati | taratura delle prestazioni |
| MiG-29 | Limiti di α e storia della "reazione inversa in rollio" ad alto α **[M]** `[AW-MIG29]`; coefficienti non trovati (esiste il manuale «Практическая аэродинамика МиГ-29», non reperito) | taratura qualitativa |
| Su-24 | Prestazioni e masse **[M]**; coefficienti non trovati | confronto di ruolo |
| F-117 | Pochissimo: nota la struttura sfaccettata, instabile, con fly-by-wire quadruplo **[B]** | solo qualitativo |

### 2.3 Forme sfaccettate o arrotondate

**Fatti fisici [A]** (fonti NASA):
- **Spigoli vivi** (bordi d'attacco affilati, fusoliera a "chine"): la separazione è fissata sullo spigolo. Nascono
  vortici stabili che danno **portanza vorticosa** non lineare. Analogia di Polhamus (NASA TN D-3767) **[A]** `[POLH]`:

      CL = Kp·sinα·cos²α + Kv·cosα·sin²α

  CALCOLO per l'ala del Prizrak (Kp = CLα = 3,1; Kv ≈ 0,8·π, STIMA): a α = 10° CL ≈ 0,51 + 0,08 = 0,59; a 20°
  CL ≈ 0,92 + 0,28 = 1,20. Il termine vorticoso pesa sempre di più al crescere di α.
- **Perdita della depressione di bordo d'attacco**: un bordo affilato non "aspira" il flusso. La resistenza indotta
  cresce. Metodo della depressione di bordo d'attacco (Raymer) **[M]** `[RAY]`:

      K = S·K100 + (1 − S)·K0,   K100 = 1/(π·AR),   K0 = 1/CLα       (S = frazione di depressione recuperata, 0…1)

  CALCOLO per il Prizrak a M 0,6: con S = 0,9 (bordo arrotondato o flap di bordo d'attacco ben regolati) K = 0,121
  (efficienza equivalente e = 0,83); con S = 0,5 K = 0,20 (e = 0,50); con S = 0,2 K = 0,26 (e = 0,38).
- **Fusoliere a spigolo**: stabilità direzionale **non lineare** ad alti α, possibile "wing rock" (rollio oscillante
  autosostenuto); il timone perde efficacia ad alti α **[A]** `[NASA-TM89447]` `[NASA-TP3604]`. La NASA nota che le
  fusoliere a spigolo si scelgono anche perché hanno RCS minore delle fusoliere tonde **[A]** `[NASA-TP3604]`.
- **F-117**: forma dettata dal radar, instabile in beccheggio e imbardata, volabile solo col fly-by-wire quadruplo
  derivato dall'F-16 **[B]** `[MIGFLUG-F117]` (fonte divulgativa; il fatto è comunque largamente riportato).

**Proposta per il Prizrak [B]** (coerente col dossier 01 §7.8: "sfaccettature larghe" e bordi allineati):
- Bordi d'attacco **affilati ma con flap di bordo d'attacco** a cerniera sigillata, comandati da α come sul Su-27
  (sul Su-27 i "noski" si muovono da soli in funzione di α) **[M]** `[AW-SU27]`. Con i flap regolati S ≈ 0,8 fino a
  CL ~0,5; poi la depressione si perde: K sale verso 0,2.
- Fusoliera a sezione romboidale con spigoli laterali: +5–10% di portanza ad alti α (vortici di fusoliera); stabilità
  direzionale che cala oltre α ≈ 20° e cambia segno oltre ~30°; **wing rock** possibile fra 25° e 35° senza
  stabilizzazione automatica.
- **Limite operativo di α = 24°** (come il MiG-29 in servizio) **[M]** `[AW-MIG29]`; CL massimo utile ≈ 1,05 pulito
  (STIMA).
- Derive inclinate di 30° (dossier 01 §7.3): il timone dà anche un momento di beccheggio e la deriva dà un po' di
  rollio con la derapata. Va modellato con i termini incrociati.

### 2.4 Polare proposta per il Prizrak (STIMA [B], per la prima versione del modello)

| Grandezza | Valore | Base |
|---|---|---|
| CD0 pulito, baie chiuse, M ≤ 0,8 | 0,021 (su 62 m²) | ordine dei caccia di quarta generazione; rugosità della vernice RAM inclusa |
| ΔCD d'onda | +0,002 a M 0,9; +0,013 a M 1,0; +0,025 a M 1,1–1,2; +0,019 a M 1,6; +0,017 a M 1,8 | forma del profilo F-16 di JSBSim, aumentata del ~10% |
| K subsonico | 0,126 per CL < 0,55; poi cresce verso 0,2 | §2.3 |
| K supersonico | K = AR·(M² − 1)·cosΛLE / (4·AR·√(M² − 1) − 2) | formula di Raymer **[M]** `[RAY]`; 0,26 a M 1,7 (CALCOLO) |
| CL massimo utile | 1,05 (α 22–24°) | §2.3 |
| CL al decollo e all'atterraggio | 0,85 (limite di assetto per non toccare la coda, ~12–13°) | STIMA |

**Attenzione** (*corretto secondo il dossier 25 §P9 e «Correzioni da fare altrove», 2026-12-04*): la tabella di `data/aerei/prizrak/aereo.toml`, senza flap, raggiunge CL 0,85 solo a
**15,9°**, oltre il limite di coda; a 12° dà CL 0,67. O si aggiungono i flaperoni (ΔCL +0,12–0,15, con fessure e una
voce di firma), o valgono velocità e corse più alte del §7.1 (dossier 25 §C3). La scelta è aperta.

Sensibilità (CALCOLO): con K = 0,126 la virata sostenuta migliore a 1000 m vale 18,6 °/s; con K = 0,16 16,6 °/s; con
K = 0,20 14,8 °/s; con K = 0,25 13,2 °/s (massa 21 650 kg, postbruciatore). **La virata dipende soprattutto da K**:
è il primo parametro da tarare.

### 2.5 Baie aperte e carichi esterni

**Baie aperte** (2 baie principali 5,0 × 1,6 × 0,95 m, dossier 03 §8.2):
- Rapporto lunghezza/profondità L/D ≈ 5,3: cavità "aperta" o di transizione **[M]**. Forte rumore e vibrazione a toni
  discreti (modi di Rossiter) **[M]** `[ROSS]`:

      f_m = (U/L)·(m − 0,25) / (M + 1/0,57),   m = 1, 2, 3…

  CALCOLO: L = 5 m, U = 250 m/s, M = 0,75 → f1 ≈ 15 Hz, f2 ≈ 35 Hz, f3 ≈ 55 Hz. È un suono di gioco perfetto per la
  baia aperta (rombo e tremito della cloche).
- **Resistenza**: ΔCD ≈ 0,010–0,015 per baia aperta con i portelli (su 62 m²) **[B]** (cavità più portelli come
  lastre di traverso; dati reali di F-22, F-35, F-117 non pubblici). Entrambe le baie: ΔCD ≈ 0,02–0,03.
  CALCOLO: con +0,03 la virata sostenuta a 1000 m scende da 16,6 a 15,3 °/s.
- **Momento**: piccolo ΔCm picchiante (baie dietro il baricentro) o cabrante (davanti); buffet che sale con q.
- **Limiti di apertura [B]**: fino a q ≈ 50 kPa (circa 1000 km/h al suolo) e M 1,2; oltre, i portelli rischiano danni.
- Tempo di apertura e chiusura 1–2 s con eiettori (dossier 03 §8.2) **[B]**: in quel tempo valgono resistenza, rumore e
  RCS della baia aperta (dossier 01 §7.9).

**Carichi esterni** sui 4 piloni subalari (dossier 01 §7.6, guerra "a stealth spenta"):
- Metodo **[A]**: ΔCD = Σ(D/q)_i / S, dove D/q è l'area di resistenza di ogni carico con pilone e interferenza.
- Valori **[B]**: pilone vuoto D/q ≈ 0,03–0,05 m²; bomba da 500 kg con pilone 0,06–0,10 m²; serbatoio da 1500 l
  0,10–0,15 m². Sul Prizrak (S = 62 m²) ogni bomba da 500 kg vale ΔCD ≈ 0,001–0,0016.
- Incremento d'onda transonico dei carichi: ×2–3 tra M 0,9 e 1,1 **[B]**.
- Carichi asimmetrici: momento di rollio da massa (§5.5) e da resistenza (momento d'imbardata).

**Carrello estratto**: nel modello F-16 ΔCD = 0,027 su 27,9 m², cioè D/q ≈ 0,75 m² **[A]** `[JSB-F16]`. Per il Prizrak,
con ruotino gemellato e ruote grandi a bassa pressione, D/q ≈ 1,2–1,5 m² → ΔCD ≈ 0,02–0,025 **[B]**.

**Aerofreno** (*corretto secondo il dossier 25 §P9 e «Correzioni da fare altrove», 2026-12-04*): pannello dorsale di 2,6 m² aperto a 50–54°, D/q 2,0–2,5 m², **ΔCD_aerofreno ≈ 0,036**
(0,032–0,041), quasi il doppio del CD0 (CALCOLO del dossier 25 §A2, coefficiente di lastra [B]).

---

## 3. Comandi di volo

### 3.1 Che cosa c'era in URSS (fatti)

| Aereo | Architettura | Dettagli | Conf. |
|---|---|---|---|
| **Su-24 / Su-24M** | Comandi **meccanici** sdoppiati, schema irreversibile con servocomandi idraulici a due camere | Ogni semistabilizzatore ha un attuatore elettroidraulico KAU-120 (KAU-125 sul Su-24M). Nel canale di beccheggio: caricatori a molla, **ARU** (automatismo che cambia il rapporto cloche–stabilizzatore secondo q e quota), trim. Rollio con stabilizzatore differenziale più spoiler (attivi con freccia < 53°). Timone con servocomando BU-190A-2 e smorzatore. | [M] `[RUW-SU24]` `[AW-SU24M]` |
| **MiG-29 (9.12, 9.13)** | **Meccanico** con servocomandi idraulici in tutti i canali; nessun fly-by-wire | Caricatori di sforzo e trim nei tre canali. Servomotori autonomi ARM-150K del SAU-451 in serie. Sistema di segnali di limite **SOS-3M**: avvisa e "spinge" la cloche fino a 17 kgf (167 N) in base alla rapidità con cui cresce α; tarato su **α = 26°**. Rinforzo dei pedali oltre M 0,85. Automatismo sul timone contro la "reazione inversa in rollio" ad alto α. | [M] `[AW-MIG29]` |
| **Su-27** | **Fly-by-wire analogico SDU-10 nel beccheggio**, aereo **staticamente instabile** in subsonico; rollio e imbardata meccanici con aumento di stabilità | Tre modi: "decollo-atterraggio", "volo" (passaggio automatico col carrello), **"collegamento rigido"** (emergenza, scelto dal pilota). In "volo": guadagno della cloche secondo quota e q, prefiltro non lineare, retroazioni di velocità angolare e fattore di carico. **Limitatore OPR**: agisce sulla cloche con una molla che il pilota può forzare; scuote la cloche al limite; limiti di α e g calcolati secondo regime, massa e carichi. Ridondanza: **4 canali nel beccheggio** con voto a maggioranza su 7 tratti; **3 canali** in rollio e imbardata. Requisito: controllo dopo due guasti consecutivi qualsiasi; probabilità di perdita del controllo non oltre 10⁻⁷ (esponente letto da testo OCR, verosimile). Attuatori RPD-100 con quattro servovalvole. Alimentazione a 27 V continui. I flap di bordo d'attacco si muovono in automatico secondo α. | [M] `[AW-SU27]` |
| **F-16 A/B** (confronto) | Fly-by-wire **analogico quadruplo** in tutti i canali, stabilità rilassata; limitatori di 9 g e di α (~25°) | Il digitale arriva col Block 40 | [M] `[WP-F16]` |

**Idraulica**: Su-27 con **2 impianti indipendenti a 280 kgf/cm² (27,5 MPa)**, un impianto per motore, olio AMG-10
**[M]** `[AW-SU27]`. Su-24 con **3 impianti a 210 kgf/cm² (20,6 MPa)**, una pompa per impianto, 65 l di AMG-10
**[M]** `[RUW-SU24]`.

**Storia utile al gioco**: un incidente del programma Su-27 avvenne durante la messa a punto dei rapporti di
trasmissione del fly-by-wire: a bassa quota la risposta alla cloche fu molto più forte del previsto, il pilota entrò in
oscillazione e il fattore di carico superò il limite di rottura **[M]** `[AW-SU27]`. È l'esempio di oscillazione indotta
dal pilota da simulare in un guasto del calcolatore del guadagno.

### 3.2 Proposta per il Prizrak: «SDU-6S» (STIMA [B])

Motivazione: un aereo con forme sfaccettate ha momenti non lineari e stabilità scarsa (§2.3). L'URSS del 1983–89 aveva
**un solo fly-by-wire operativo, quello del Su-27 (servizio dal 1985)** **[M]**. Il Prizrak ne prende la filosofia.

- **Beccheggio: fly-by-wire analogico quadruplo** sul modello SDU-10. Margine statico **−2…−4% di c̄ in subsonico**,
  **+4…+6% in supersonico** (il fuoco aerodinamico arretra col Mach) **[B]**.
- **Rollio e imbardata: meccanici con servocomandi**, più smorzatori e aumento di stabilità a 3 canali (come il Su-27).
- **Modi**: "decollo-atterraggio", "volo", "collegamento rigido" (emergenza). In collegamento rigido l'aereo instabile
  diverge lentamente (tempo di raddoppio 1–2 s in subsonico, STIMA): si vola, male, con tanto lavoro di cloche.
- **Legge del canale di beccheggio** (forma dell'SDU-10, numeri STIMA):

      δe_cmd = Kc(H, q)·Prefiltro(cloche) − Kq(q)·q − Knz(q)·Filtro(nz − 1)
      Kc: tabella in quota e q; Prefiltro: ritardo 0,1–0,2 s e limite di velocità del segnale
      attuatore: primo ordine τ = 0,04 s, velocità massima 60 °/s, escursione +15°/−25°

- **Limitatore OPR** sul modello Su-27: limite di α **24°**, limite di g **+7 / −2,5** (con carichi pesanti +6),
  calcolati da regime, massa e configurazione. Spinge la cloche e la scuote; il pilota può forzarlo (+2 g e +4° oltre il
  limite, con avvisi e rischio di danno strutturale, §8.5).
- **ARU** nel rollio: rapporto cloche–alettoni che cala con q, come sul Su-24.
- **Avvisatore vocale** collegato (dossier 02): "Предельный угол" → in italiano "Angolo critico", "Sovraccarico".

### 3.3 Autopilota: «SAU-6S» (STIMA [B], modi tutti presi da sistemi reali)

| Modo | Che cosa fa | Base reale | Conf. del modello reale |
|---|---|---|---|
| **Smorzamento** | Smorza le oscillazioni di corto periodo nei tre assi; sempre attivo | SAU-451 del MiG-29; SAU-6 del Su-24 | [M] `[AW-MIG29]` `[RUW-SU24]` |
| **Stabilizzazione d'assetto** | Tiene rollio, beccheggio e prua | SAU-451, SAU-10 | [M] |
| **Ritorno all'orizzonte** («приведение к горизонту») | Da qualsiasi assetto, anche in salita o discesa con qualsiasi rollio, porta l'aereo in volo rettilineo orizzontale. Pulsante sulla cloche | SAU-451, SAU-10 (pulsante sulla cloche del Su-27) | [M] `[AW-MIG29]` `[AW-SU27]` |
| **Quota barometrica** | Mantiene la quota | SAU-451, SAU-10 | [M] |
| **Uscita dalla quota pericolosa** | Sotto una quota minima impostata cabra in automatico (solo a carrello retratto) | SAU-451 | [M] `[AW-MIG29]` |
| **Rotta e percorso** | Segue la rotta programmata da inerziale, Doppler e RSBN; ritorno all'aeroporto | SAU-10; SAU-6 col PNS-24 | [M] `[AW-SU27]` `[RUW-SU24]` |
| **Comandi da terra** | Segue i comandi del posto di guida a terra o in volo | SAU-10 | [M] `[AW-SU27]` |
| **Avvicinamento automatico** | Automatico o a direttore fino a 50–60 m | SAU-451 | [M] `[AW-MIG29]` |
| **Inseguimento del terreno automatico** | Segue il profilo del terreno dal radar dedicato: **200 m in automatico, 100 m a direttore** | SAU-6 con radar Relyef del Su-24; quote come nella proposta del dossier 02 | [M] il modo; [B] le quote `[RUW-SU24]` `[D02]` |
| **Sicurezza dell'inseguimento del terreno** | Se il SAU si guasta a bassa quota, attuatori dedicati portano l'aereo via dal suolo e a rollio nullo | Su-24 (attuatori speciali nei canali di beccheggio e rollio) | [M] `[RUW-SU24]` |

**Regole d'interazione [B]**: lo sforzo del pilota sulla cloche oltre una soglia scollega i modi di assetto (non lo
smorzamento); il modo di inseguimento del terreno si scollega solo con il pulsante o con la cabrata automatica. Il
radar del terreno emette sempre (dossier 02, dossier 06): l'automatismo costa visibilità.

**Modello di calcolo dell'autopilota [B]**: anelli PID classici sulle stesse variabili che il SAU reale misurava
(assetto dal girovertical, quota barometrica, radar altimetro, prua). Nessun accesso a dati "perfetti": l'autopilota
usa i sensori simulati con i loro errori, per tutti gli aerei (simmetria).

**Inseguimento del terreno, legge semplice [B]**: il radar dà la quota del terreno in un ventaglio fino a 5–10 km
davanti; il calcolatore genera una traiettoria che resta sopra la curva "terreno + quota impostata" con un limite di
fattore di carico (+3 g in salita, −0,5 g in discesa, valori del tipo "volo morbido"). La legge del radar del terreno è
nel dossier 02.

### 3.4 Che cosa fanno i guasti dei comandi

| Guasto | Effetto nel modello | Conf. |
|---|---|---|
| 1 canale del fly-by-wire | nessuno (voto 3 su 4), spia | [M] (logica SDU-10) |
| 2 canali (consecutivi) | nessuno o quasi; spia rossa | [M] |
| 3 guasti nello stesso tratto | perdita del canale: passaggio al "collegamento rigido" | [M] |
| Calcolatore del guadagno della cloche | guadagno fisso: il pilota lo regola a mano (sul Su-27 con una manopola) | [M] `[AW-SU27]` |
| Sensore di α (uno su più) | limitatore che sbaglia: spinte false o limite assente | [B] |
| 1 impianto idraulico | velocità degli attuatori dimezzata, momento di cerniera disponibile dimezzato per gli attuatori a due camere | [B] |
| 2 impianti idraulici | perdita totale del controllo (servocomandi irreversibili, nessun ritorno manuale): eiezione | [M] |
| Smorzatore d'imbardata | rollio olandese poco smorzato ad alta quota | [B] |
| SAU in inseguimento del terreno | cabrata automatica di sicurezza (§3.3) | [M] |

---

## 4. Motori

### 4.1 AL-31F (fatti)

| Grandezza | Valore | Conf. e fonti |
|---|---|---|
| Spinta al banco, postbruciatore pieno | 12 500 kgf (122,6 kN) | [A] `[AW-SU27]` `[WP-AL31]` `[ACAD-AL31]` |
| Spinta al banco, "massimale" a secco | 7670–7800 kgf (fonti diverse) | [A] intervallo |
| Consumo specifico al massimale / postbruciatore pieno / minimo di crociera | 0,75 / 1,92 / 0,67 kg/(kgf·h) | [M] `[AW-SU27]`; Wikipedia inglese 0,78 e 1,96 |
| Portata d'aria | 110–112 kg/s | [M] |
| Rapporto di compressione | 23 | [A] |
| Rapporto di diluizione | 0,56–0,59 | [M] |
| Temperatura davanti alla turbina | 1665 K | [M] `[AW-SU27]` `[WP-AL31]` |
| Architettura | 4 stadi di bassa pressione con distributore d'ingresso regolabile; 9 stadi di alta pressione (primi 3 a calettamento variabile); turbine monostadio di alta e bassa pressione raffreddate; postbruciatore; ugello convergente-divergente | [M] `[AW-SU27]` |
| Massa a secco; lunghezza; diametro massimo; diametro d'ingresso | 1520–1530 kg; 4950 mm; 1180 mm (altre fonti 1280); 905 mm | [M] |
| Accelerazione dal minimo al massimale | **3–5 s** a bassa quota, **5 s** a media, **8 s** ad alta quota | [M] `[ACAD-AL31]` (una sola fonte, ripresa dalla Wikipedia russa) |
| Giri massimi | 13 300 giri/min (albero non specificato) | [M] `[ACAD-AL31]` |
| Regolazione | Regolatore-limitatore elettronico **analogico** KRD-99, pompa-regolatore idromeccanica NR-31, regolatore dell'ugello e del postbruciatore RSF-31 | [M] `[AW-SU27]` |
| Avviamento | A terra con turbina d'avviamento GTDE-117; in volo per autorotazione, affidabile "quasi in tutto il campo di velocità" | [M] `[AW-SU27]` |
| Durata | 1000 h tra le revisioni (poi 1500 h assegnate) | [M] |
| Minimo a terra | 31–40% dei giri secondo il meteo | [B] (forum) |

Confronto **AL-21F-3** (Su-24, turbogetto): 11 200 / 7800 kgf, consumo 1,86 / 0,86 kg/(kgf·h), minimo 0,76; 104 kg/s;
compressione 14,5; ~1100 °C davanti alla turbina; poco più di 1700 kg **[M]** `[AW-SU24]`.

### 4.2 Modello del motore «izdeliye 99S» del Prizrak (STIMA [B] su base [A]/[M])

Dossier 01 §7.4: 2 × derivato dell'AL-31F, **7600 kgf a secco, 12 500 kgf con postbruciatore**, ~1600 kg ciascuno.

**Stati**: giri dell'albero di alta pressione N2 (in %), stato del postbruciatore (spento, accensione, acceso con
frazione 0–1), temperatura dello scarico, portata di carburante, flag di spegnimento, fuoco, danni.

**Regimi della manetta sovietica** (РУД): STOP, minimo («малый газ»), regimi intermedi, **massimale** (massima a secco),
postbruciatore minimo, **postbruciatore pieno**. La manetta ha uno scatto tra massimale e postbruciatore **[M]**.

**Spinta installata**:

    F = n_mot · F0 · lapse(M, quota, regime) · η_presa(M) · (1 − perdite) · f(N2)

- **Lapse** (variazione con Mach e quota): tabelle normalizzate del motore generico F100 di JSBSim (Mil e Aug, Mach
  0–2,6, quota di densità da −3 a 18 km) **[A]** come file `[JSB-F100]`, **[B]** come rappresentazione dell'AL-31F.
  Esempi del file: a secco 1,00 al suolo fermo, 0,372 a 30 000 ft (9,1 km), 1,12 a M 1,0 al suolo; con postbruciatore
  1,00 / 0,528 / 1,053 e 0,687 a M 1,6 e 30 000 ft. Il rapporto postbruciatore/secco dell'F100 (20 000/12 680 lbf
  nel modello Stevens & Lewis) è 1,58, quasi uguale a quello dell'AL-31F (12 500/7770 = 1,61) **[A]** `[AB-F16]`: per
  questo la forma delle curve si può riusare.
- **Minimo**: 4–5% della spinta di massimale al suolo, negativa (resistenza) a Mach alto in bassa quota (tabella
  IdleThrust del file F100) **[A]** `[JSB-F100]`.
- **Perdita della presa**: §4.3.
- **Giorno caldo** (§1.5): la lapse va indicizzata con la quota di densità, che lo fa da sola in buona parte.

**Consumo**: forma di Mattingly per turbofan misti a basso rapporto di diluizione **[M]** `[MATT]`, riscalata
sull'AL-31F **[B]**:

    θ = (T/288,15)·(1 + 0,2·M²)
    a secco:  TSFC = (0,9 + 0,30·M)·√θ · (0,75/0,9) · f(spinta relativa)      [kg/(kgf·h)]
    postbruciatore: TSFC = (1,6 + 0,27·M)·√θ · (1,92/1,6)
    f = 0,893 + 1,19·(x − 0,7)² per x > 0,7;  f = 0,893 + 0,8·(0,7 − x)² per x < 0,7   (x = spinta/spinta di massimale)

f vale 1 al massimale e 0,893 (cioè 0,67/0,75, il minimo di crociera dell'AL-31F) al 70% **[B]**. Consumo al suolo
fermo con postbruciatore pieno, due motori: 2 × 12 500 × 1,92 = **48 t/h, cioè 800 kg al minuto** (CALCOLO): il
postbruciatore si paga caro.

**Dinamica dei giri [B]**, presa dalla struttura del modello F100 di Stevens & Lewis (primo ordine con costante che
dipende dal salto di potenza; il passaggio al postbruciatore ha una sua costante più rapida) **[A]** `[AB-F16]` e
tarata sui tempi dell'AL-31F **[M]**:

    dN2/dt = (N2_cmd − N2) / τ(ΔN, quota, M)
    τ tarata perché minimo → massimale richieda 4 s al suolo, 5 s a 5 km, 8 s a 11 km; decelerazione ~1,5× più rapida
    accensione del postbruciatore: ritardo 1–1,5 s, poi la spinta sale in ~1 s; spegnimento in ~0,5 s

**Limiti operativi [B]** (su base [M]):
- temperatura davanti alla turbina ≤ 1665 K; il regolatore riduce il carburante prima del limite;
- sovraregime ≤ 103% N2; tempo massimo al massimale e col postbruciatore limitato dalla durata (gioco: contatore
  d'usura per la manutenzione nella campagna);
- **fattore di carico negativo**: il Su-24 ha un serbatoio-accumulatore che alimenta i motori a g quasi nulli o
  negativi **[M]** `[RUW-SU24]`. Proposta: 10–15 s di autonomia a g ≤ 0, poi spegnimento per mancanza di carburante
  **[B]**;
- distorsione all'ingresso: rischio di pompaggio sopra α ≈ 30°, |β| > 10–12°, con i gas di missili lanciati da baie
  vicine o del cannone **[B]**. L'AL-31F è noto per un funzionamento stabile ("in volo usabile a tutti i regimi senza
  limitazioni") **[M]** `[ACAD-AL31]`.

**Avaria e spegnimento [B]**:
- Spegnimento: N2 cala verso l'autorotazione (15–25% secondo q); spinta → resistenza di autorotazione
  ΔD ≈ q·0,4 m² per motore (STIMA).
- Riaccensione: con autorotazione sopra ~350 km/h e sotto ~10 km, 10–30 s; probabilità di successo per tentativo
  dall'RNG di missione. I limiti reali non sono stati trovati **[lacuna]**.
- Pompaggio: colpo, calo di spinta, sale la temperatura; il regolatore riduce; se il pilota insiste → danno della
  turbina.
- Fuoco: rivelatori e estintori (una scarica per motore, STIMA); senza estinzione il fuoco danneggia comandi e
  idraulica vicini (§8).

### 4.3 Prese d'aria a S

**Fatti [A]/[M]**:
- La norma MIL-E-5008B dà una curva di recupero di pressione totale standard: η = ηi·(1 − 0,075·(M − 1)^1,35) per M > 1;
  in subsonico solo ηi (perdite viscose del condotto). È una stima di primo ordine: le prese reali di solito fanno un po'
  peggio **[A]** `[GRC-INLET]`.
- I condotti a S (serpentina) nascondono il compressore al radar ma perdono pressione e distorcono il flusso. Studi
  numerici su condotti a S ottimizzati danno recuperi intorno a 0,97; i generatori di vortici migliorano l'uniformità
  ma possono ridurre il recupero di qualche punto **[M]** `[SDUCT-SPR]` `[SDUCT-AIAA]`.
- Sensibilità della spinta: circa −1,2% di spinta e +0,6% di consumo per ogni −1% di recupero (dato misurato su un
  turboelica; per un turbofan da caccia l'ordine di grandezza è simile ma non verificato) **[B]** `[UKR-INLET]`.

**Proposta per il Prizrak [B]**:
- Prese **fisse** sotto i bordi d'attacco (dossier 01 §7.8), con una rampa fissa di 8° (tipo "caret", come quelle
  fisse dell'F-22) e condotto a S con rivestimento assorbente.
- Recupero subsonico del condotto **0,95** (contro ~0,97–0,98 di una presa diritta).
- Recupero supersonico CALCOLO (urto obliquo da 8° più urto normale, per 0,95): **0,94 a M 1,4; 0,90 a M 1,7; 0,80
  a M 2,0**. Con la sensibilità di 1,3% per punto, a M 1,7 la spinta perde ~11% rispetto a una presa ideale.
  È una buona ragione fisica per il **limite di M 1,7** della scheda: oltre, la presa fissa crolla.
- Distorsione: aggiunge rischio di pompaggio ad alti α e β (§4.2).
- Senza griglie anti-detriti come quelle del MiG-29 (portelli chiusi a terra) **[M]** `[AW-MIG29]`: il ruotino ha il
  parafango (dossier 01 §7.7). A terra su piste sporche c'è rischio di ingestione: evento casuale legato al fondo
  (§6.4).

### 4.4 Scarico e firma IR (ingressi per il dossier 06 §5)

| Grandezza | Valore STIMA [B] | Base |
|---|---|---|
| Gas dopo la turbina, al massimale | 1050–1150 K | TIT 1665 K **[M]** meno il salto delle turbine |
| Gas misto all'uscita (flusso freddo 0,57), al massimale | ~850–900 K | media pesata con aria a ~430 K (CALCOLO) |
| Gas misto al minimo | ~550–650 K | — |
| Pennacchio col postbruciatore pieno | 1900–2100 K | ordine tipico dei postbruciatori |
| Pareti calde dell'ugello viste da dietro, a secco | 700–850 K | in linea con il dossier 06 §5.1 |
| Area proiettata delle parti calde, da dietro | 0,4–0,6 m² per motore (diametro d'uscita ~0,8–0,9 m) | dossier 06 usa 0,5 m² |
| Schermatura «coda di castoro» (dossier 01 §7.4) | da sopra e di lato le parti calde sono nascoste; da dietro e da sotto no | dossier 01 |

Tabella da passare al modello IR: T_ugello(N2), T_pennacchio(N2, frazione di postbruciatore), con tempo di
raffreddamento delle pareti di 20–60 s dopo una riduzione **[B]**.

---

## 5. Masse e baricentro del Prizrak monoposto

### 5.1 Che cosa cambia togliendo il secondo posto

**Fatti di confronto**:
- Su-27UB contro Su-27 (stessa lunghezza 21,935 m): a vuoto **17 500 contro 16 300 kg (+1200 kg)**, stesso carburante
  massimo 9400 kg; derive più alte di ~0,42 m **[M]** `[RUW-SU27]`. I +1200 kg comprendono anche derive maggiori e
  rinforzi: è il **limite superiore** del costo di un secondo posto in tandem.
- F-16B/D contro F-16A/C: il secondo posto ha preso il posto del serbatoio anteriore di fusoliera e dello spazio
  d'avionica; il carburante interno cala di circa il 17% **[M]** il fatto, **[B]** la percentuale `[F16NET]`.
- Seggiolino eiettabile K-36DM con ossigeno e dotazione di sopravvivenza NAZ: **123 kg** **[M]** `[AW-SU27]`.
- Prassi sovietica: per ogni tipo da combattimento c'è una versione biposto d'addestramento (UB) che conserva la cellula
  **[A]** (Su-27UB, MiG-29UB, Su-25UB).

**Scelte [B], motivate**:
1. **Lunghezza invariata: 21,5 m.** La lunghezza la dettano le baie da 5 m e i condotti a S, non il cockpit.
   Accorciare il muso sposterebbe indietro il baricentro delle masse anteriori, ridurrebbe la snellezza (più resistenza
   d'onda) e il braccio delle derive. E soprattutto: la cellula resta quella di una futura **versione d'addestramento
   biposto «T-6SU»**, coerente con la prassi UB. La T-6SU rimette il secondo posto al posto del serbatoio T0, come
   sull'F-16B.
2. **Volume liberato** (~1,6 m di fusoliera, ~1,5 m³ utili, STIMA): **~1,0 m³ per un serbatoio T0 da 800 kg** (cherosene
   T-1/TS-1, densità ~0,78–0,80 kg/l) e **~0,5 m³ per l'avionica degli automatismi** che servono a un pilota solo
   (calcolatore di navigazione e del SAU-6S, avvisatore vocale, secondo MFD) (visione §3.4).
3. **Massa a vuoto: 15 300 kg (−500 kg).** Tolti seggiolino K-36DM (123 kg), tettuccio posteriore e struttura del
   secondo abitacolo pressurizzato, cruscotto e comandi del secondo posto, parte del condizionamento: ~650–750 kg. Aggiunti
   ~150–200 kg di automatismi e il serbatoio T0 vuoto. Netto −500 kg. È meno della metà dei +1200 kg del Su-27UB, perché
   qui le derive non cambiano.
4. **Equipaggio**: 1 pilota con equipaggiamento ≈ 100 kg (prima 2 × 100 kg).

### 5.2 Scheda masse rivista (STIMA [B])

| Voce | Biposto (dossier 01 §7.3) | **Monoposto (proposta)** | Nota |
|---|---|---|---|
| Lunghezza × apertura × altezza | 21,5 × 14,0 × 4,6 m | **21,5 × 14,0 × 4,6 m** | invariate |
| Superficie alare | 62 m² | **62 m²** | come il Su-27 (62,04 m²) **[M]** |
| Massa a vuoto (con eiettori interni delle baie, cannone, seggiolino) | 15 800 kg | **15 300 kg** | §5.1 |
| Carburante interno | 8500 kg | **9300 kg** | +800 kg nel serbatoio T0 |
| Equipaggio | 2 | **1** (~100 kg) | — |
| Decollo normale (2 KAB-500L + 2 R-73 interni, 150 colpi) | ~26 000 kg | **~26 100 kg** (CALCOLO 26 091) | vuoto + carburante + pilota + munizioni + armi |
| Decollo con 2 KAB-1500L + 2 R-73 | — | **~28 100 kg** | — |
| Decollo massimo (piloni esterni) | 32 000 kg | **32 000 kg** | limite strutturale invariato |
| Carico alare al decollo normale | ~420 kg/m² | **421 kg/m²** | Su-24M 607, MiG-29 399 **[M]** |
| Spinta/peso al decollo normale | 0,96 con postbruciatore | **0,96** (25 000/26 100) | MiG-29 1,09 **[M]** |

### 5.3 Ripartizione delle masse e baricentro (STIMA [B], CALCOLO)

Ascissa x dal muso, in metri. Baie principali centrate a x = 12,6 m (vicino al baricentro di progetto), y = ±0,85 m (±0,75 fino al 6/11/2026: con baie da 1,6 m si sovrapponevano);
baie laterali a x = 8,5 m, y = ±1,4 m.

| Componente | Massa (kg) | x (m) |
|---|---|---|
| Radome, radar, avionica del muso | 450 | 1,8 |
| Torretta elettro-ottica | 150 | 3,0 |
| Abitacolo monoposto (seggiolino, tettuccio, cruscotto, condizionamento) | 600 | 4,2 |
| Vano avionica degli automatismi (ex secondo posto) | 300 | 5,8 |
| Cannone GSh-301, sulla spalla sinistra (fino al 6/11/2026 a x 7,0: il totale cambia di meno di 1 cm) | 46 | 8,5 |
| Struttura (fusoliera, ala, derive) | 5600 | 12,6 |
| Vernice RAM | 550 | 11,5 |
| Carrello anteriore / principale | 250 / 950 | 4,8 / 13,8 |
| 2 motori 99S | 3200 | 17,6 |
| Prese, condotti a S, accessori dei motori | 900 | 15,0 |
| Impianti (idraulica, elettrica, carburante, condizionamento) | 1300 | 11,0 |
| Altra avionica (guerra elettronica, navigazione) | 600 | 9,0 |
| Eiettori interni delle baie | 400 | 13,2 |
| **Totale a vuoto** | **15 296** | **12,54** |

Serbatoi: **T0** 800 kg a x 6,2 (nuovo); **T1** 2300 kg a 9,0; **T2** 2400 kg a 12,0 (sopra le baie); **ali** 1800 kg
a 14,0; **T3** 2000 kg a 15,6. Totale 9300 kg.

**Risultati** (CALCOLO; c̄ = 5,08 m; il bordo d'attacco di c̄ è posto a x = 10,71 m perché il decollo normale stia al 30%):

| Caso | Escursione del baricentro |
|---|---|
| Consumo "dal davanti" (T0, T1, T2, ali, T3) | 30,5 → **42,3%** di c̄: troppo indietro, aereo ingovernabile in collegamento rigido |
| Consumo "da dietro" | 20,7 → 33,4%: troppo avanti all'inizio |
| **Sequenza automatica bilanciata** (T0 con T3, poi T1 con le ali, T2 per ultimo) | **28,4 → 33,4%** |
| Stessa, con 2 KAB-1500L | 29,1 → 33,8% |

Il Su-24 consuma il carburante in una sequenza automatica proprio per tenere il baricentro nel campo ammesso **[M]**
`[RUW-SU24]`. Il Prizrak fa lo stesso. **Guasto di gioco**: la pompa di trasferimento di un serbatoio si guasta → il
baricentro esce dalla finestra → il fly-by-wire lavora al limite (§8).

### 5.4 Inerzie (STIMA [B])

Metodo: raggi d'inerzia adimensionali dell'F-16 (Stevens & Lewis) **[A]**, applicati al Prizrak **[B]**.
F-16 (CALCOLO): Rx = 2·kx/b = 0,257; Ry = 2·ky/L = 0,379; Rz = 2·kz/((b + L)/2) = 0,501.

| Massa | Ixx | Iyy | Izz | Ixz |
|---|---|---|---|---|
| 26 300 kg (decollo) | 85 000 kg·m² | 436 000 | 521 000 | ~8000 |
| 21 650 kg (metà carburante, armi a bordo) | 70 000 | 359 000 | 429 000 | ~6700 |
| 17 500 kg (rientro) | 57 000 | 290 000 | 346 000 | ~5400 |

Nel gioco le inerzie si calcolano ogni passo come somma: cellula vuota (tabella fissa) + ogni serbatoio (massa puntiforme
o parallelepipedo) + ogni carico. Così il consumo e lo sgancio cambiano da soli le inerzie.

### 5.5 Sgancio delle armi dalle baie

- **Eiettori**: l'arma è spinta fuori a 5–8 m/s e con una piccola rotazione a picchiare (STIMA [B]); sotto l'aereo c'è un
  flusso disturbato dalla cavità (§2.5). L'AKU-58 pesa 185 kg da vuoto **[M]** (dossier 03).
- **Baricentro** (CALCOLO, a metà carburante): sganciare una KAB-500L sposta il baricentro di −0,15% di c̄ in x e di
  1,9 cm di lato; due KAB-1500L di −0,8% in x; una sola KAB-1500L dà 5,2 cm di spostamento laterale, cioè un momento
  di rollio da compensare (~1500 kg × 0,75 m). Il SAU lo compensa; a mano si sente.
- **Altre conseguenze**: −1500 kg cambiano subito il fattore di carico a parità di assetto (l'aereo "salta"), Ixx cala.
- **Sequenza della missione**: apertura baia (RCS e resistenza su) → sgancio → chiusura. Il dossier 03 §8.2 dà 1–2 s.

---

## 6. Carrello e terra

### 6.1 Dati reali

| Aereo | Principali | Anteriore | Pressione | Altro | Conf. |
|---|---|---|---|---|---|
| Su-24 | 2 ruote frenanti KT-172 950 × 300 mm per gamba | 2 ruote KN-21 660 × 200 mm con parafango | **12 kgf/cm² (1,2 MPa)** | carreggiata 3,31 m, passo 8,51 m; frenatura pneumatica; sci per piste innevate sui primi esemplari; **paracadute freno PTK-6: 2 calotte cruciformi da 25 m²**, usate a ogni atterraggio; contenitore alla base della deriva perché la trazione passi vicino al baricentro | [M] `[AW-SU24]` `[RUW-SU24]` |
| Su-27 | 1 ruota KT-156D 1030 × 350 mm | 1 ruota KN-27 680 × 260 mm con parafango | non trovata | passo 5,8 m, carreggiata 4,34 m; ammortizzatori oleopneumatici | [M] `[AW-SU27]` |
| MiG-29 | 1 ruota KT-150 840 × 290 mm | 2 ruote frenanti KT-100 570 × 140 mm | non trovata | ammortizzatori a due camere AMG-10 e azoto; ruotino ±8° al decollo, ±31° in rullaggio | [M] `[AW-MIG29]` |
| F-16 (JSBSim) | rigidezza 37 500 lbf/ft (547 kN/m), smorzamento 7500 lbf·s/ft (109 kN·s/m) per gamba | 17 250 lbf/ft (252 kN/m), 4250 lbf·s/ft (62 kN·s/m) | — | attrito statico 0,8, dinamico 0,5, di rotolamento 0,02 | [A] `[JSB-F16]` |

### 6.2 Modello proposto (metodo [A], numeri [B])

**Gamba oleopneumatica** (corsa s, velocità di corsa ṡ) **[A]** come forma (testo di Currey) `[CURREY]`:

    F_aria  = p0·A·(V0 / (V0 − A·s))^n        (n = 1,1 lento … 1,4 rapido)
    F_olio  = sign(ṡ)·c·ṡ²                     (orifizio)
    F_gamba = F_aria + F_olio + F_fine_corsa

**Pneumatico**: molla verticale (deflessione), forza longitudinale da scorrimento con curva μ(scorrimento) e antibloccaggio
semplice; forza laterale da angolo di deriva della ruota. Per il gioco basta una curva μ(scorrimento) con picco al 10–15%.

**Attrito di rotolamento e frenata** (valori di Raymer, Tabella 17.1) **[M]** `[RAY]`:

| Fondo | μ rotolamento (freni rilasciati) | μ con freni |
|---|---|---|
| Calcestruzzo o asfalto asciutto | 0,03–0,05 | 0,3–0,5 |
| Calcestruzzo bagnato | 0,05 | 0,15–0,3 |
| Ghiacciato | 0,02 | 0,06–0,10 |
| Prato duro | 0,05 | 0,4 |
| Terra battuta | 0,04 | 0,3 |
| Prato morbido | 0,07 | 0,2 |
| Erba bagnata | 0,08 | 0,2 |

**Prizrak [B]**:
- Principali: 1 ruota grande a bassa pressione per gamba, del tipo Su-27 (1030 × 350 mm); anteriore gemellato con
  parafango (dossier 01 §7.7). Pressione 0,9–1,0 MPa, sotto il Su-24 (1,2 MPa) per le piste semipreparate.
- Carico statico (CALCOLO, 26 t): con il baricentro 1,0 m davanti alle ruote principali e passo 9,0 m, il ruotino porta
  ~11% (2,9 t) e ogni principale ~11,6 t.
- Corsa dell'ammortizzatore 0,30 m principali, 0,25 m anteriore; rigidezza statica tale che a 26 t la corsa sia ~2/3.
- Velocità verticale d'impatto ammessa 3 m/s (norma tipica dei caccia terrestri, STIMA); oltre 4,5 m/s rottura.

**Paracadute freno [M]/[B]**: resistenza D = q·CD0·S0, con CD0 ≈ 0,6–0,8 per calotte cruciformi riferite all'area
nominale **[M]** `[KNACKE]`. Prizrak: 2 calotte da 25 m² come il Su-24 (STIMA). Apertura in ~1,5 s; massima velocità di
apertura **320 km/h**, il limite del manuale sovietico del MiG-21US **[A]** (dossier 25 §0 punto 5 e §B9; prima diceva «~300 km/h,
STIMA»; *corretto secondo il dossier 25 §P9 e «Correzioni da fare altrove», 2026-12-04*; per il MiG-29 un costruttore indica 180 km/h, per il Su-30 250 km/h **[B]** `[GLIDERS]`);
oltre si strappa. Sgancio a fine corsa. Il vento laterale lo fa sbandare: momento d'imbardata.

### 6.3 Piste e superfici semipreparate

- Le piste sovietiche di dispersione erano spesso in terra o in lastre; il Su-27 da progetto doveva decollare da piste
  in terra in 300–500 m **[M]** (requisito del PFI, non dato di servizio) `[AW-SU27]`.
- Modello [B]: ogni superficie ha μ di rotolamento e di frenata (tabella §6.2), **cedevolezza** (affondamento della ruota
  in funzione della pressione del pneumatico e della resistenza del suolo, che aggiunge resistenza di rotolamento
  0,02–0,15), **asperità** (rumore verticale sulla gamba, con ampiezza secondo la qualità del fondo), **detriti**
  (probabilità d'ingestione nelle prese, più alta senza parafango e ad alto regime a bassa velocità).
- Neve e ghiaccio: μ bassi (tabella); il Su-24 aveva perfino gli sci **[M]** `[AW-SU24]`.
- Crateri delle bombe antipista (dossier 03): una ruota in un cratere → rottura della gamba.

### 6.4 Uso in gioco

Corsa di decollo e d'atterraggio, imbardata in rullaggio con vento laterale, frenata differenziale, sterzo del ruotino
limitato con la velocità, scoppio dei pneumatici per frenata a velocità troppo alta, "galleggiamento" in effetto suolo.
Tutto con lo stesso modello per l'IA.

---

## 7. Prestazioni di verifica

Le tabelle servono per i **test automatici** (§9.4): il modello di ogni aereo deve rientrare nella tolleranza indicata.

### 7.1 Prizrak monoposto: valori attesi (STIMA [B], CALCOLO con il modello punto-massa di queste ipotesi)

Ipotesi: polare della §2.4; spinta della §4.2 con presa della §4.3; massa 21 650 kg (metà carburante, 2 KAB-500L e 2
R-73 interni) salvo dove detto; ISA.

| Prova | Valore atteso | Tolleranza | Nota |
|---|---|---|---|
| Velocità massima al suolo | **1250 km/h (M 1,02)** limite di q = 73,8 kPa | ±2% | la spinta basterebbe per M 1,12 |
| A 1000 m | 1310 km/h (M 1,08), limite di q | ±2% | — |
| A 3000 m | 1440 km/h (M 1,22), limite di spinta | ±3% | — |
| A 5000 m | 1610 km/h (M 1,40), limite di q | ±3% | — |
| A 8000 m | 1850 km/h (M 1,67), limite di spinta | ±3% | — |
| Da 11 000 a 15 000 m | **M 1,70 (1800 km/h)** limite di progetto (presa e vernice) | ±2% | la spinta darebbe M 1,8–1,85 |
| Velocità massima a secco | M 1,01 al suolo; M 1,05 a 5 km; M 1,08 a 11 km | ±3% | "supercrociera leggera" del dossier 01 |
| Rateo di salita massimo al suolo | **~230 m/s** (a M 0,9) | ±10% | MiG-29 330, Su-27 300, Su-24M 150 |
| Tangenza (5 m/s) | **~15,5 km a secco**, ~17 km col postbruciatore | ±5% | la scheda tiene 15 500 m |
| Accelerazione a 1000 m 600 → 1100 km/h; 1100 → 1300 km/h | 17,5 s; 13 s | ±10% | MiG-29 13 s e 7 s da progetto **[M]** |
| Virata sostenuta migliore a 1000 m | **16–19 °/s** a M 0,55–0,7 (secondo K) | taratura | MiG-29 ~20–21 °/s **[B]** |
| Virata sostenuta a 5000 m | **11–13 °/s** a M 0,7–0,9 | taratura | — |
| Virata istantanea a 1000 m | **~19 °/s** a 7 g, M 0,6 (raggio ~600 m) | ±10% | MiG-29 26–28 °/s **[B]** |
| Corsa di decollo a 26 100 kg | **~500 m** col postbruciatore pieno; **~880 m** al massimale. Senza flaperoni, col toml: **~709 m** e **~1065 m** (dossier 25 §C3) | ±10% | dossier 01: 800 m |
| Corsa di decollo a 32 000 kg | ~750 m col postbruciatore; senza flaperoni ~985 m | ±10% | — |
| Velocità di distacco | ~320 km/h a 26 t; senza flaperoni **350 km/h a secco, 380 col postbruciatore** | ±5% | Su-24 360–400 **[M]** |
| Corsa d'atterraggio a 20 000 kg | **~750 m** col paracadute; ~1150 m senza | ±10% | dossier 01: 900 m |
| Velocità di contatto | ~290 km/h a 20 t | ±5% | Su-24 285–310 **[M]** |
| Consumo in crociera bassa (100 m, M 0,69 ≈ 850 km/h) | 5,1–5,5 kg/km (L/D ≈ 5) | ±10% | il dossier 01 assumeva L/D 8 e 3,4 kg/km: troppo ottimista |
| Consumo in crociera alta (11 km, M 0,85) | ~2,2 kg/km (L/D ≈ 9) | ±10% | — |
| Raggio lo-lo-lo (interno, 850 km/h, 1600 kg di riserve e combattimento) | **600–700 km** | — | con 9300 kg; dossier 01 diceva 550–650 con 8500 kg |
| Raggio hi-lo-hi (800 km alti + 300 km bassi per tratta) | **1100–1250 km** | — | dossier 01: 1000–1150 |

**Decollo** (*corretto secondo il dossier 25 §P9 e «Correzioni da fare altrove», 2026-12-04*): i valori di prima valgono per CL 0,85, che il toml raggiunge solo oltre il limite di coda
(§2.4). Senza flaperoni la corsa cresce del 20–40 % e il distacco di 30–60 km/h; il dossier 25 §P9 propone di tenere
l'aereo senza flaperoni, come l'F-117, ma la scelta non è ancora fatta.

Lettura: il Prizrak sale e accelera meno di un MiG-29 e vira peggio, come voluto ("caccia onesto, non da duello",
dossier 01 §7.5). Il raggio migliora grazie al serbatoio T0, ma la bassa quota costa più carburante di quanto il
dossier 01 stimava. **Sensibilità**: CD0 +10% → raggio lo-lo-lo −8% circa (CALCOLO, ordine di grandezza).

### 7.2 Su-24M (controllo, aereo d'attacco della stessa classe)

| Prova | Valore | Conf. e fonte |
|---|---|---|
| Masse: a vuoto / normale / massimo / atterraggio massimo | 22 300 / 33 500 / 39 700 / 28 000 kg | [M] `[AW-SU24M]` (la Wikipedia russa dà 32 300 normale per il Su-24) |
| Carburante interno | 9800 kg (11 860 l) | [M] `[AW-SU24M]` `[RUW-SU24]` |
| Ala | 55,16 m² a 16°; 51,0 m² a 69° | [M] |
| Motori | 2 × AL-21F-3: 7800 / 11 200 kgf | [M] |
| Velocità massima in quota | 1700 km/h (M 1,6); Wikipedia inglese 1654 km/h | [M] |
| Velocità massima a 200 m (senza carichi) | 1400 km/h; Wikipedia inglese 1315 km/h al livello del mare | [M] (conflitto) |
| Tangenza | 11 000 m | [A] (più fonti) |
| Rateo di salita | 150 m/s | [B] `[WP-SU24]` |
| Fattore di carico massimo | +6,5 | [M] `[AW-SU24M]` |
| Corsa di decollo / d'atterraggio (massa normale) | 1150–1250 m / 950–1000 m col paracadute | [M] `[RUW-SU24]` |
| Velocità di distacco / di contatto | 360–400 / 285–310 km/h | [M] `[RUW-SU24]` |
| Raggio di combattimento | 390 km senza serbatoi esterni; 560 km con serbatoi a 200 m; Su-24MK 615 km lo-lo-lo con 3 t e serbatoi | [M] `[AW-SU24M]` `[WP-SU24]` |

### 7.3 MiG-29 (9.12)

| Prova | Valore | Conf. e fonte |
|---|---|---|
| Masse: a vuoto / normale / massimo | 10 900 / 15 180–15 300 / 18 100–18 480 kg | [M] `[AW-MIG29]` `[RUW-MIG29]` |
| Carburante interno | 3400–3500 kg (4300 l) | [M] |
| Ala | 38,06 m² | [A] |
| Motori | 2 × RD-33: 5040 / 8300 kgf | [A] |
| Velocità massima in quota / al suolo | 2450 km/h (M 2,3) / 1500 km/h (M 1,26) | [M] (Aerospaceweb dà 1200 km/h al suolo: conflitto) |
| Tangenza | 17 000–18 000 m | [M] (fonti diverse) |
| Rateo di salita | 330 m/s | [M] `[WP-MIG29]` |
| Fattore di carico | +9 | [A] |
| Spinta/peso al decollo normale | 1,09 | [M] `[RUW-MIG29]` |
| Accelerazione a bassa quota (progetto) | 600 → 1100 km/h in 13 s; 1100 → 1300 km/h in 7 s | [M] `[AW-MIG29]` |
| α massimo | segnale SOS-3M a 26°; limite di servizio 24° (all'inizio 21°) | [M] `[AW-MIG29]` |
| Virata sostenuta / istantanea | ~20–21 °/s / 26–28 °/s (quota e massa non chiare) | [B] (forum) |
| Corsa di decollo e d'atterraggio | **non trovate** in fonte affidabile | lacuna |

### 7.4 Su-27 (controllo per il motore e per l'ala da 62 m²)

Dati da manuale di volo del Su-27SK citato dalla Wikipedia russa, salvo dove detto **[M]** `[RUW-SU27]`:

| Prova | Valore |
|---|---|
| Masse: a vuoto / normale / massimo | 16 300 / 22 500 / 30 000 kg (Su-27P); carburante 9400 kg pieno, 5240 kg "normale" |
| Motori | 2 × AL-31F |
| Velocità massima a 11 km / al suolo | 2500 km/h (M 2,35) / 1380 km/h |
| Tangenza | 18 500 m |
| Rateo di salita | 300 m/s (prototipo T-10 da requisito: 345 m/s con 50% di carburante) |
| Corsa di decollo / d'atterraggio | 650–700 m / 620–700 m |
| Velocità d'atterraggio / di stallo | 225–240 / 200 km/h |
| Fattore di carico | +9 (con 50% di carburante nel requisito) **[M]** `[AW-SU27]` |

### 7.5 F-16 (controllo numerico del codice)

| Prova | Valore | Conf. e fonte |
|---|---|---|
| Trim di Stevens & Lewis: V = 502 ft/s (153 m/s), livello del mare, xcg = 0,35 c̄ | manetta 0,1385; equilibratore −0,7588°; α = 2,11° (0,03691 rad) | [M] ricordato dal libro e da molte riproduzioni; **da verificare** al primo collaudo |
| Casi NESC 11 e 12 (F-16, trim subsonico e supersonico, 180 s) | traiettorie di riferimento scaricabili; volo livellato a 10 013 ft, 335,15 nodi veri, rotta 45°, nel caso 11 | [A] `[NESC]` |
| Corsa di decollo F-16A a 13 269 kg (2 AIM-9J, 2 serbatoi da 370 galloni) | 1135 m al massimale; 725 m col postbruciatore | [M] `[MIGFLUG-TO]` (dal foglio USAF SAC del marzo 1984) |
| Velocità d'avvicinamento F-16A | 127–134 nodi | [M] `[MIGFLUG-TO]` |
| Velocità massima | M 2,05 a 40 000 ft | [M] `[WP-F16]` |
| Rateo di rollio | 324 °/s | [M] `[WP-F16]` |
| Fattore di carico; α massimo | +9; ~25° | [M] `[WP-F16]` |
| Virata sostenuta F-16A (4 AIM-9, pieno, livello del mare) | ~17 °/s migliore | [B] (forum) |

**Nota**: il modello TP-1538 non ha effetti di Mach. Va usato per i test a M < 0,6 e per la forma delle curve; le
prestazioni supersoniche dell'F-16 in gioco richiedono le correzioni di Mach (come JSBSim).

---

## 8. Danni e guasti in volo

### 8.1 Principio

Il modello aerodinamico si costruisce **per componenti** (semiala sinistra e destra, semistabilizzatori, derive,
fusoliera, prese) **[B]**. Ogni componente ha le sue tabelle di forza o un fattore di peso nelle tabelle globali. Un danno
scala o toglie il contributo di quel componente e aggiunge una resistenza. Così perdita di portanza, momenti
asimmetrici e resistenza nascono dalla geometria, non da regole a parte.

Ripartizione indicativa dei contributi a piccoli angoli **[B]** (da DATCOM, ordine di grandezza): portanza 80–85% ala,
10–15% fusoliera; Cnβ positivo quasi tutto dalle derive (la fusoliera è destabilizzante); Clβ dalla freccia e dalle
derive; Cmα dalla posizione dell'ala rispetto al baricentro e dagli stabilizzatori.

### 8.2 Superfici

| Danno | Modello | Note di gioco |
|---|---|---|
| Buchi nell'ala (schegge) | ΔCD = Σ(area dei fori × 1,0–1,2)/S; −1–3% di portanza della semiala | rumore, perdite di carburante se c'è un serbatoio |
| Perdita di un tratto di semiala (frazione f dell'area) | CL della semiala × (1 − f·peso spanwise); momento di rollio ΔCl = −ΔCL_semiala·y_c/b, con y_c baricentro del tratto perso; Clp cala | serve alettone e stabilizzatore differenziale pieni; sopra una certa velocità non si compensa |
| Perdita di un semistabilizzatore | Cmδe dimezzato; rollio e imbardata da asimmetria; Cmα meno stabile | col fly-by-wire si vola a q bassa |
| Perdita di una deriva | Cnβ e Cnr ridotti del ~40–50% | rollio olandese poco smorzato; ad alto α instabile |
| Flap di bordo d'attacco bloccato | tabelle con δlef fisso | limite di α più basso; il Su-27 li porta tutti fuori in caso di guasto ad alto α **[M]** `[AW-SU27]` |
| Portello di una baia bloccato aperto | ΔCD della §2.5, buffet, RCS della baia (dossier 01 §7.9) | grave per una missione stealth |
| Vernice RAM danneggiata | nessun effetto aerodinamico apprezzabile | solo RCS (dossier 01 §7.9) |

### 8.3 Impianti idraulici e comandi

- Ogni impianto: pressione, livello del fluido, perdite. Una perdita fa scendere il livello; a vuoto la pompa cavita e
  la pressione cade **[B]**.
- **Attuatore**: momento di cerniera massimo ∝ pressione (somma delle camere attive); velocità ∝ portata disponibile.
  Deflessione raggiungibile **[B]**:

      δ_max_eff = min(δ_max, H_disp / (q·Sc·cc·|Chδ|))

  A q alta e con un solo impianto la superficie non arriva al fondo corsa: l'aereo "non vuole" virare veloce.
- Fili del fly-by-wire tagliati: perdita di canali (§3.4). Gli impianti passano in zone diverse: un colpo può tagliarne
  uno o, se vicini, due.

### 8.4 Carburante

- **Perdita da un foro** (STIMA del modello [B], fisica [A]):

      ṁ = Cd·A·√(2·ρ·Δp),  Δp = pressurizzazione + ρ·n·g·h_liquido
      Cd ≈ 0,6; ρ ≈ 780 kg/m³; pressurizzazione ~20 kPa (Su-24: 0,2 kgf/cm²) [M] `[RUW-SU24]`

  CALCOLO: foro da 2 cm (3,1 cm²), 0,5 m di liquido a 1 g → ~1,2 kg/s, cioè **4,3 t/h**. Un foro piccolo svuota un
  serbatoio in pochi minuti: va isolato (valvole di intercettazione) e la sequenza automatica (§5.3) va corretta.
- **Gas inerte**: il Su-24 mette azoto nei serbatoi contro l'esplosione dopo un colpo **[M]** `[RUW-SU24]`. Proposta
  per il Prizrak: stesso sistema; senza azoto un colpo incendiario ha una probabilità alta di fuoco o esplosione del
  serbatoio **[B]**.
- **Effetti a catena**: baricentro che si sposta (§5.3), autonomia, scia di vapore visibile (firma visiva), fuoco.

### 8.5 Struttura e sovraccarichi

- Carico di robustezza = 1,5 × carico limite: è il coefficiente di sicurezza standard (anche nelle norme sovietiche)
  **[M]**. Prizrak: limite +7 g, rottura ~+10,5 g a massa di progetto.
- Il limite si riferisce a una massa di calcolo; con più massa il g ammesso cala a prodotto massa × g costante (così il
  Su-27 per i casi a pieno carico) **[M]** `[AW-SU27]`.
- Modello [B]: tra 1,0 e 1,25 volte il limite → danno accumulato (manutenzione nella campagna); tra 1,25 e 1,5 →
  deformazioni (+resistenza, fessure di vernice → +RCS); oltre 1,5 → rottura.

### 8.6 Motore

| Guasto | Effetto | Conf. |
|---|---|---|
| Schegge nel compressore | N2 massimo ridotto, vibrazioni, rischio di pompaggio, possibile fuoco | [B] |
| Fuoco | spia, estintore; se non spento, danni a idraulica e comandi vicini; esplosione possibile | [B] |
| Grippaggio | spinta nulla, resistenza dell'ugello e dell'aria ferma (più dell'autorotazione) | [B] |
| Ugello bloccato | aperto: −30% di spinta a secco; chiuso: temperature alte, niente postbruciatore | [B] |
| Regolatore KRD analogico guasto | passaggio al regolatore idromeccanico: risposta lenta, niente limiti elettronici | [B] (architettura [M]) |

Su un bimotore la spinta asimmetrica dà imbardata: Cn_spinta = F·y_motore/(q·S·b), con y_motore ~1,0–1,2 m (STIMA).

---

## 9. Implicazioni per il gioco

### 9.1 File dati di un aereo

Formato testuale documentato (visione §15), generato e controllato da script di pipeline, compilato in binario per il
gioco. Organizzazione ispirata a JSBSim, più semplice **[B]**:

    aerei/prizrak/
      aereo.toml          nome, ruolo, riferimenti: S, b, c̄, xref; elenco dei file
      geometria.toml      punti di contatto, posizioni di motori, baie, piloni, serbatoi, sensori
      masse.toml          cellula vuota (massa, baricentro, inerzie), serbatoi (capacità, posizione, ordine di
                          consumo), equipaggio, munizioni
      aero/               tabelle CSV: una per termine della §2.1, con assi dichiarati (alfa_deg, beta_deg, mach,
                          deflessione) e componente di appartenenza (§8.1)
      motore_99s.toml     lapse a secco e con postbruciatore, minimo, consumi, costanti dei giri, limiti, presa
      comandi.toml        leggi del fly-by-wire e del SAU (guadagni in tabelle q-quota), limiti, attuatori
      carrello.toml       gambe, pneumatici, freni, sterzo, paracadute
      danni.toml          componenti, punti vita, effetti (scala di tabelle, incrementi di resistenza)
      prestazioni.toml    i valori attesi della §7 con tolleranze: li legge il test automatico

Regole: **unità SI nei file** (conversione dei dati russi e americani fatta dagli script, con la fonte annotata);
ogni tabella porta la sua fonte e la confidenza **[A]/[M]/[B]**; nessun aereo ha codice speciale, solo dati.

**Aerei necessari** (stesso formato): Prizrak; MiG-29, Su-27, Su-24M (amici e IA); F-16 (base TP-1538), F-15C,
Tornado, F-4F, Mirage 2000, E-3, aerei rifornitori (nemici). Per molti dei NATO i dati saranno stimati con la procedura
della §2.2: è una lacuna già da ora.

### 9.2 Costo di calcolo

STIMA [B] per un C++ ordinario su un processore desktop:

| Voce | Costo indicativo |
|---|---|
| Una interpolazione in tabella 3D | 30–60 ns |
| Una valutazione completa delle derivate (40–60 tabelle, motori, comandi, equazioni) | 3–6 µs |
| RK4 (4 valutazioni) per sotto-passo | 12–24 µs |
| 4 sotto-passi per fotogramma, 30 fotogrammi al secondo | **1,5–3 ms di CPU al secondo per aereo** |
| 50 aerei con il modello completo | 75–150 ms al secondo, cioè **8–15% di un core** |
| Modello ridotto (§9.3) per aereo | ~0,1 ms al secondo |

Conclusione: decine di aerei completi sono sostenibili. Il modello ridotto serve soprattutto per le centinaia di aerei
"di sfondo" dell'operazione aerea (visione §4.1).

### 9.3 Modello ridotto per aerei lontani, con regole di simmetria

**Modello ridotto [B]**: punto-massa a 3 gradi di libertà (posizione, velocità, angolo di traiettoria e di rotta) più
assetto calcolato (non integrato). Usa tabelle **generate automaticamente dal modello completo** con sweep di trim
offline: per ogni (Mach, quota, massa, configurazione) → resistenza in funzione del fattore di carico, α di trim,
fattore di carico massimo (da α massimo, limite strutturale e limitatore), spinta e consumo per regime, tempi di rollio
da 0 a 90°. È lo stesso principio del modello di Morelli che sostituisce le tabelle F-16 con polinomi **[M]**
`[MORELLI]`.

**Regole perché resti simmetrico**:
1. **Stessa fonte**: le tabelle del ridotto si generano dal completo; vietato ritoccarle a mano.
2. **Criterio di passaggio indipendente dalla parte**: un aereo usa il modello completo se è vicino a un aereo con cui è
   in combattimento, entro la portata visiva o dei sensori del giocatore, sotto 300 m sul terreno, a terra, in
   decollo o atterraggio, o se ha danni asimmetrici. Le soglie valgono per sovietici e NATO allo stesso modo.
3. **Stessi limiti fisici**: fattore di carico, Ps (energia specifica), carburante, sensori e armi sono gli stessi.
   Nessun aereo lontano "taglia" una virata o non consuma.
4. **Passaggio deterministico**: avviene al bordo di un fotogramma; dal ridotto al completo si inizializza con il trim
   (α, equilibratore, manetta) dello stato corrente; il passaggio è registrato nel replay.
5. **Test di equivalenza**: per ogni aereo, manovre standard (accelerazione, salita, virata sostenuta, crociera da 30 min)
   col completo e col ridotto: rateo di virata entro il 3%, Ps entro il 5%, carburante entro il 2% (soglie STIMA).

### 9.4 Test automatici di collaudo

| Gruppo | Test | Riferimento |
|---|---|---|
| Equazioni del moto | Caduta libera senza aria (energia conservata); rotazione libera di un corpo con tre inerzie diverse (momento angolare ed energia conservati; asse intermedio instabile); rotazione pura con quaternione (norma 1) | **[A]** fisica |
| Confronto esterno | Casi NESC: sfera che cade, mattone che rotola, F-16 in volo livellato subsonico (caso 11) e supersonico (caso 12), manovre | **[A]** `[NESC]` (richiede la modalità Terra rotante e WGS-84) |
| Atmosfera | Tabella ISA a 0, 1, 5, 11, 15, 20 km (valori della §1.5) | **[A]** `[US76]` |
| Turbolenza | Varianza e spettro dei filtri di Dryden su 10⁵ campioni contro le formule | **[M]** `[DRY-MW]` |
| Aerodinamica F-16 | Trim di Stevens & Lewis (§7.5); risposta al gradino di equilibratore confrontata con il codice di riferimento | **[M]** `[SL]` `[AB-F16]` |
| Prestazioni | Tutte le righe della §7 per Prizrak, Su-24M, MiG-29, Su-27, F-16, con tolleranze dal file `prestazioni.toml` | §7 |
| Comandi | Limitatore di α e g al gradino di cloche; ritorno all'orizzonte da 135° di rollio e −30° di beccheggio entro un tempo massimo; quota tenuta entro ±15 m in turbolenza moderata | STIMA |
| Masse | Baricentro dentro la finestra in ogni istante della sequenza di consumo, con ogni carico della tabella del dossier 03 §8.3 | §5.3 |
| Carrello | Corsa di decollo e d'atterraggio per fondo; aereo fermo stabile sul carrello a pieno carico; nessuna energia creata dal contatto (rimbalzo smorzato) | §6 |
| Determinismo | Stessa missione due volte → stato identico bit per bit; registrazione e replay → stesso stato finale; due compilatori → stesso stato | visione §10.4 |
| Simmetria | Equivalenza completo/ridotto (§9.3); stessi file e stesse leggi per amici e nemici | visione §2.7 |

---

## 10. Lacune note e bibliografia

### 10.1 Lacune

1. **Coefficienti aerodinamici di aerei sovietici**: nessuna tabella aperta trovata per MiG-29, Su-27, Su-24. Esistono
   manuali come «Практическая аэродинамика МиГ-29» e i manuali di volo, non reperiti. Possibili fonti: TsAGI, articoli
   cinesi sul Su-27, archivi di testpilot.ru.
2. **Corsa di decollo e d'atterraggio del MiG-29** in fonte affidabile: non trovate.
3. **Virate sostenute e istantanee** di MiG-29, Su-27, Su-24 e F-16: solo forum. Servono grafici E-M da manuali
   declassificati (es. il foglio USAF SAC dell'F-16A del 1984 intero; manuali di volo della Germania est per il MiG-29).
4. **AL-31F**: curve di spinta per Mach e quota, involucro di riaccensione in volo, verso di rotazione, temperature allo
   scarico, tempi del postbruciatore. I tempi d'accelerazione (3–5 / 5 / 8 s) vengono da una sola fonte.
5. **Prese a S e presa fissa supersonica**: nessun dato pubblico di F-117, F-22 o MFI; le cifre della §4.3 sono calcoli
   ideali più stime.
6. **Baie aperte**: resistenza, momenti e limiti di velocità reali sono riservati; i valori della §2.5 sono stime.
7. **Pressioni dei pneumatici** di Su-27 e MiG-29, caratteristiche degli ammortizzatori, area e limiti dei paracadute
   (salvo il Su-24).
8. **SDU-10**: guadagni e tabelle reali; il limite di probabilità 10⁻⁷ è letto da un testo OCR incerto.
9. **SAU-6**: quota minima reale dell'inseguimento del terreno (50 m o 200 m: fonti divergenti, vedi dossier 02).
10. **Trim F-16 di Stevens & Lewis** (0,1385; −0,7588°; 0,03691 rad): citato a memoria; eseguire il codice di
    riferimento per conferma al primo collaudo. Anomalia della tabella Cmq a α = −5° da controllare sul TP-1538.
11. **Forme sfaccettate**: nessun dato numerico aperto sulla stabilità dell'F-117; solo studi NASA generici su fusoliere
    a spigolo.
12. **Dryden**: formule prese da fonti secondarie (MathWorks, Wikipedia), non dalla MIL-F-8785C originale; la tabella
    delle intensità ad alta quota per probabilità di superamento non è stata trascritta.
13. **Coefficiente di sicurezza 1,5 nelle norme sovietiche** e **QFE in mm di mercurio**: conoscenza consolidata non
    verificata su fonte primaria in questa sessione.
14. **Prizrak**: tutte le cifre della §5 e della §7.1 sono stime coerenti tra loro ma non validate; vanno ricalcolate
    quando esisterà il primo modello aerodinamico completo (§2.2).

### 10.2 Bibliografia

**Testi classici** (libri protetti; formule standard riformulate, non consultati per intero in questa sessione):

| Sigla | Fonte |
|---|---|
| `[SL]` | B. L. Stevens, F. L. Lewis, E. N. Johnson, *Aircraft Control and Simulation*, 3ª ed., Wiley, 2016 (Appendice A: modello F-16) |
| `[RAY]` | D. P. Raymer, *Aircraft Design: A Conceptual Approach*, AIAA (metodo della depressione di bordo d'attacco; K supersonico; Tabella 17.1 attriti) |
| `[MATT]` | J. D. Mattingly, W. H. Heiser, D. T. Pratt, *Aircraft Engine Design*, 2ª ed., AIAA, 2002 (consumi dei turbofan) |
| `[CURREY]` | N. S. Currey, *Aircraft Landing Gear Design: Principles and Practices*, AIAA, 1988 |
| `[KNACKE]` | T. W. Knacke, *Parachute Recovery Systems Design Manual*, NWC TP 6575, 1991 |
| `[ROSS]` | J. E. Rossiter, *Wind-Tunnel Experiments on the Flow over Rectangular Cavities at Subsonic and Transonic Speeds*, RAE R&M 3438, 1964 |
| `[GOST20058]` | ГОСТ 20058-80, *Динамика летательных аппаратов в атмосфере. Термины, определения и обозначения* (assi e simboli sovietici) |

**Rapporti e documenti aperti**:

| Sigla | Fonte |
|---|---|
| `[TP1538]` | L. T. Nguyen et al., *Simulator Study of Stall/Post-Stall Characteristics of a Fighter Airplane with Relaxed Longitudinal Static Stability*, NASA TP-1538, dicembre 1979: https://ntrs.nasa.gov/citations/19800005879 — PDF: https://ntrs.nasa.gov/api/citations/19800005879/downloads/19800005879.pdf |
| `[NESC]` | D. G. Murri, E. B. Jackson, R. O. Shelton, *Check-Cases for Verification of 6-Degree-of-Freedom Flight Vehicle Simulations*, NASA/TM-2015-218675, 2 voll.: https://ntrs.nasa.gov/citations/20150001263 ; casi e soluzioni: https://nescacademy.nasa.gov/flightsim/2015 ; caso F-16 subsonico: https://nescacademy.nasa.gov/flightsim/2015/atmospheric/acc11 |
| `[US76]` | *U.S. Standard Atmosphere, 1976*, NASA-TM-X-74335: https://ntrs.nasa.gov/citations/19770009539 |
| `[GOST4401]` | ГОСТ 4401-81, *Атмосфера стандартная. Параметры* (corrisponde a ISO 2533): https://meganorm.ru/Index/7/7772.htm |
| `[POLH]` | E. C. Polhamus, *A Concept of the Vortex Lift of Sharp-Edge Delta Wings Based on a Leading-Edge-Suction Analogy*, NASA TN D-3767, 1966: https://ntrs.nasa.gov/archive/nasa/casi.ntrs.nasa.gov/19670003842.pdf |
| `[NASA-TM89447]` | G. E. Erickson, J. M. Brandon, *On the Nonlinear Aerodynamic and Stability Characteristics of a Generic Chine-Forebody Slender-Wing Fighter Configuration*, NASA TM-89447, 1987: https://ntrs.nasa.gov/citations/19870015872 |
| `[NASA-TP3604]` | H. M. Ross, M. J. O'Rourke, *Exploratory Investigation of Forebody Strakes for Yaw Control of a Generic Fighter with a Symmetric 60° Half-Angle Chine Forebody*, NASA TP-3604, 1997: https://ntrs.nasa.gov/citations/19970016457 |
| `[DATCOM]` | USAF Stability and Control Digital DATCOM, AFFDL-TR-79-3032, vol. I–III (1979): https://apps.dtic.mil/sti/pdfs/ADA086557.pdf ; https://apps.dtic.mil/sti/pdfs/ADA086558.pdf ; https://apps.dtic.mil/sti/pdfs/ADA086559.pdf ; riferimenti: https://www.pdas.com/datcomrefs.html |
| `[MORELLI]` | E. A. Morelli, *Global Nonlinear Parametric Modeling with Application to F-16 Aerodynamics*, American Control Conference, 1998 (implementato in `morellif16.py` di `[AB-F16]`) |
| `[GRC-INLET]` | NASA Glenn, *Inlet Performance* (curva MIL-E-5008B): https://www.grc.nasa.gov/www/k-12/airplane/inleth.html |

**Codice e modelli aperti**:

| Sigla | Fonte |
|---|---|
| `[JSB-RM]` | JSBSim Reference Manual: https://jsbsim.sourceforge.net/JSBSimReferenceManual.pdf ; progetto: https://github.com/JSBSim-Team/jsbsim |
| `[JSB-PROP]` | JSBSim, documentazione di FGPropagate (integratori): https://jsbsim.sourceforge.net/JSBSim/classJSBSim_1_1FGPropagate.html |
| `[JSB-F16]` | JSBSim, modello F-16A Block 32 (E. Hofman; cita TP-1538): https://github.com/JSBSim-Team/jsbsim/blob/master/aircraft/f16/f16.xml |
| `[JSB-C172]` | JSBSim, modello C172X (tabelle di effetto suolo): https://github.com/JSBSim-Team/jsbsim/blob/master/aircraft/c172x/c172x.xml |
| `[JSB-F100]` | JSBSim, motore F100-PW-229 (tabelle normalizzate generate da Aero-Matic): https://github.com/JSBSim-Team/jsbsim/blob/master/engine/F100-PW-229.xml |
| `[AB-F16]` | S. Bak et al., AeroBenchVVPython, riproduzione Python del modello F-16 di Stevens & Lewis (Appendice A): https://github.com/stanleybak/AeroBenchVVPython (file `code/aerobench/lowlevel/`) |
| `[USPTO-QUAT]` | Brevetto USA 6 061 611, integrazione in forma chiusa del quaternione (nota sulla perdita di norma): https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6061611 |

**Turbolenza, effetto suolo, prese**:

| Sigla | Fonte |
|---|---|
| `[DRY-WP]` | Wikipedia, «Dryden Wind Turbulence Model»: https://en.wikipedia.org/wiki/Dryden_Wind_Turbulence_Model |
| `[DRY-MW]` | MathWorks, «Dryden Wind Turbulence Model (Continuous)» (scale e intensità MIL-F-8785C e MIL-HDBK-1797): https://www.mathworks.com/help/aeroblks/drydenwindturbulencemodelcontinuous.html ; «Von Karman Wind Turbulence Model»: https://www.mathworks.com/help/aeroblks/vonkarmanwindturbulencemodelcontinuous.html |
| `[MANTLE]` | P. J. Mantle, «Induced drag of wings in ground effect», *The Aeronautical Journal*, 2016 (formula di Wieselsberger): https://www.cambridge.org/core/journals/aeronautical-journal/article/induced-drag-of-wings-in-ground-effect/841FD97490FA9CD15DA0F01921C4E6EF |
| `[SDUCT-SPR]` | Studio numerico su condotti a S con generatori di vortici, *Sādhanā* 2023: https://link.springer.com/article/10.1007/s12046-023-02120-4 |
| `[SDUCT-AIAA]` | Condotto a S di un'ala integrata con soffiaggio, AIAA 2020-3775: https://acfdlab.miami.edu/publications/6.2020-3775.pdf |
| `[UKR-INLET]` | Articolo su recupero di pressione e spinta (turboelica), *Eastern-European Journal of Enterprise Technologies*: https://journals.uran.ua/eejet/article/download/263023/259929/607739 |

**Aerei e motori sovietici**:

| Sigla | Fonte |
|---|---|
| `[AW-SU27]` | airwar.ru, Su-27 (SDU-10, SAU-10, AL-31F, carrello, idraulica, K-36DM): http://www.airwar.ru/enc/fighter/su27.html |
| `[AW-MIG29]` | airwar.ru, MiG-29 (comandi meccanici, SAU-451, SOS-3M, limiti di α, carrello, tabella): http://www.airwar.ru/enc/fighter/mig29.html |
| `[AW-SU24]` | airwar.ru, Su-24 (SAU-6, PNS-24, carrello, PTK-6, AL-21F-3): http://www.airwar.ru/enc/bomber/su24.html |
| `[AW-SU24M]` | airwar.ru, Su-24M (tabella delle prestazioni): http://www.airwar.ru/enc/bomber/su24m.html |
| `[RUW-SU24]` | Wikipedia russa, «Су-24» (comandi, idraulica, carburante, SAU-6, prestazioni): https://ru.wikipedia.org/wiki/Су-24 |
| `[RUW-SU27]` | Wikipedia russa, «Су-27» (tabella da manuale di volo del Su-27SK): https://ru.wikipedia.org/wiki/Су-27 |
| `[RUW-MIG29]` | Wikipedia russa, «МиГ-29»: https://ru.wikipedia.org/wiki/МиГ-29 |
| `[ACAD-AL31]` | Accademik (copia della Wikipedia russa), «АЛ-31Ф» (accelerazione per quota, giri, durata): https://dic.academic.ru/dic.nsf/ruwiki/100411 |
| `[WP-AL31]` | Wikipedia, «Saturn AL-31»: https://en.wikipedia.org/wiki/Saturn_AL-31 |
| `[WP-SU24]` | Wikipedia, «Sukhoi Su-24»: https://en.wikipedia.org/wiki/Sukhoi_Su-24 |
| `[WP-MIG29]` | Wikipedia, «Mikoyan MiG-29»: https://en.wikipedia.org/wiki/Mikoyan_MiG-29 |
| `[GLIDERS]` | Gliders India, paracadute freno per MiG-29 (velocità d'apertura): https://glidersindia.in/products/category/5/product/6 |

**Aerei occidentali**:

| Sigla | Fonte |
|---|---|
| `[WP-F16]` | Wikipedia, «General Dynamics F-16 Fighting Falcon»: https://en.wikipedia.org/wiki/General_Dynamics_F-16_Fighting_Falcon |
| `[MIGFLUG-TO]` | MiGFlug, «Fighter Jet Takeoff and Landing: The Real Numbers» (cita il foglio USAF SAC dell'F-16A, marzo 1984): https://migflug.com/afterburner/fighter-jet-takeoff-landing-distances-speeds-afterburner-drag-chute/ |
| `[MIGFLUG-F117]` | MiGFlug, «Lockheed F-117 Nighthawk»: https://migflug.com/aircraft/f-117-nighthawk/ |
| `[F16NET]` | f-16.net, didascalie e forum sul carburante ridotto dei biposto: https://www.f-16.net/g3/image_block/show/31538 |
| `[WP-F117]` | Wikipedia, «Lockheed F-117 Nighthawk»: https://en.wikipedia.org/wiki/Lockheed_F-117_Nighthawk |

**Dossier del progetto**: `[D01]` 01_stealth_sovietica_e_prizrak.md; `[D02]` 02_sensori_avionica_sovietici.md; `[D03]`
03_armi_aeree_sovietiche.md; `[D06]` 06_modelli_radar_e_guerra_elettronica.md.
