# 16 — Effetti grafici e fisica dei danni: testate, mezzi, aerei, strutture, terreno (dossier per «Prizrak»)

> Ambito: la fisica di ciò che succede quando un'arma colpisce (testate, onda d'urto, schegge, penetrazione, fuoco), i
> danni che restano a mezzi, aerei, strutture e terreno, e il catalogo degli effetti grafici di ogni sorgente con la loro
> resa a 256 colori. Risponde alla richiesta del committente del catalogo `docs/04_catalogo_mezzi_e_armi.md` §2c:
> **ogni effetto nasce da una causa fisica e lascia conseguenze che il mondo ricorda**, e nessuna animazione di danno è
> fissa. Compilato: 30 ottobre 2026.
>
> **Non ripete:** le schede delle armi sovietiche e l'accoppiamento arma–bersaglio (dossier 03 §2–7); chaff, bengala e
> guida dei missili (dossier 06 §6.6–6.7, §7); scie di condensazione, termico, visibilità, luce naturale (dossier 07
> §4–6, §8); il modello aerodinamico dei danni in volo al Prizrak (dossier 09 §8); le tecniche di base a 256 colori
> (dossier 10 §2). Riusa con citazione il dossier gemello di 688, `melchior-688/docs/ricerca/07_danni_affondamento_esplosioni.md`
> (sigla `[688-07]`): metodo (due TNT equivalenti, fiducia per dato, tabelle compatte «numeri per il motore»), colore
> del fumo per materiale (§4.3), tempi degli incendi (§4.2), esplosioni in acqua (§1–2, §11.2).

---

## 0. Convenzioni e avvertenze

**Unità.** SI: m, s, kg, Pa (kPa, MPa), J, W. W = massa di carica in **kg di TNT equivalente**. R = distanza dal centro
della carica in m. Z = R/W^(1/3) = **distanza scalata** in m/kg^(1/3). Impulsi in kPa·ms (= Pa·s). «ln» = logaritmo
naturale.

**Confidenza** (accanto a ogni dato e formula):
- **[A]** alta: formula da manuale o rapporto tecnico letto in questa sessione, oppure dato con due fonti indipendenti
  concordi.
- **[M]** media: una sola fonte affidabile, oppure formula classica nota ma non riletta sull'originale (*n.v.*).
- **[B]** bassa: stima, forum, deduzione del compilatore, fonti in conflitto. **Parametro di taratura**, non dato.

**STIMA** = valore proposto per il gioco. **PROPOSTA** = scelta di design. **CALCOLO** = numero ottenuto qui con le
formule indicate (script Python nello scratchpad, non nel progetto); la confidenza è quella degli ingressi.

**Sigle delle fonti** tra parentesi quadre, es. `[SWIS94]`. Elenco con URL nella §12.

**Metodo, ripreso da `[688-07]` §0.** (1) Due pesi equivalenti: W_aria per onda d'urto e impulso, W_cratere per crateri
e lavoro sul terreno (§2.2). (2) Ogni costante empirica porta il campo di validità. (3) Le tabelle della §10 sono
quelle da codificare; il testo spiega da dove vengono. (4) Le cifre [B] sono manopole del bilanciamento, non verità.

**Avvertenza.** I manuali di protezione USA più completi (UFC 3-340-01, la parte armi di TM 5-855-1, ConWep) sono a
diffusione limitata o non scaricabili in automatico (DTIC risponde 403). Qui si usano le loro forme pubbliche: i
polinomi di Kingery-Bulmash nella versione di Swisdak, le equazioni di penetrazione di Young (Sandia, pubbliche), il
manuale USAF di riparazione delle piste. Dove servirebbe il manuale limitato, il dato è nelle lacune (§11).

---

## 1. Sintesi: i modelli scelti

| Fenomeno | Modello scelto | Costo | Conf. |
|---|---|---|---|
| Onda d'urto al suolo | Kingery-Bulmash in forma di Swisdak (polinomi in ln Z), scoppio emisferico | 1 µs a valutazione | [A] |
| Onda d'urto in aria libera | Kinney-Graham (forma chiusa); quota con la scalatura di Sachs | idem | [M] |
| Equivalente TNT e involucro | RE dell'esplosivo × correzione di Fisher per la massa del corpo | tabella | [M] |
| Schegge | Gurney (velocità), Mott (numero e masse), decadimento esponenziale per resistenza, soglia di 79 J sulle persone | tabelle per arma | [A] formule / [B] parametri |
| Penetrazione | Young 1997 (suolo, roccia, calcestruzzo, ghiaccio) | 1 formula | [A] |
| Cratere | D = k(profondità di scoppio, terreno) · W^(1/3), tarato su Kinney-Graham, Ambrosini e FAB-500 | 1 formula | [M]/[B] |
| Danno a edifici | Distanze di Jarrett per categoria; stati discreti per tipo | tabella | [M] |
| Danni a mezzi e aerei | Componenti con stati, **processi a tempo** (perdite, fuoco, idraulica, struttura) e catene causali | eventi | [B] (architettura) |
| Incendi | Velocità di combustione per area, altezza di fiamma di Heskestad, risalita del pennacchio di Briggs | 10–100 µs per incendio al secondo | [M] |
| Terreno | Elenco persistente di «timbri» analitici (crateri, scavi) sommati alla heightmap; colore da strati | per richiesta | PROPOSTA |
| Aleatorietà | Generatore a contatore indicizzato da (seme, evento, componente, canale): stesso replay, stesso esito | ns | PROPOSTA |

---

## 2. Fisica delle testate

### 2.1 Cronologia di uno scoppio in aria **[A]** `[GD77]` `[SWIS94]`

1. **Detonazione** (µs): l'esplosivo diventa gas a decine di GPa. L'involucro si gonfia fino a circa 1,5–2 volte il
   diametro e si spacca in schegge.
2. **Palla di fuoco** (decine di ms): i gas caldi si espandono. Il TNT è povero d'ossigeno: i prodotti bruciano
   ancora nell'aria («afterburning») e lasciano fuliggine nera **[M]**.
3. **Onda d'urto**: un fronte ripido che si stacca dalla palla di fuoco e corre più veloce del suono, poi rallenta
   verso 340 m/s. Dietro il fronte la pressione cala, va sotto l'ambiente (fase negativa) e torna normale.
4. **Schegge**: partono a 1,2–2,5 km/s; superano l'onda d'urto entro pochi metri e la precedono **[A]** (Gurney, §2.7).
5. **Suolo**: se lo scoppio tocca o è sotto il terreno, il cratere si forma in 0,1–1 s; il materiale espulso ricade in
   2–6 s; la polvere fine resta in aria per minuti **[B]**.

### 2.2 TNT equivalente e correzione per l'involucro

**Due pesi** (metodo di `[688-07]` §0):
- **W_aria** = m_esplosivo × RE_pressione × f_Fisher. Serve per pressione, impulso, danni da soffio.
- **W_cratere** = m_esplosivo × RE (senza correzione d'involucro: l'energia finisce comunque nel terreno). Serve per
  crateri e terreno smosso. **[B]** (scelta del compilatore, coerente con la taratura della §6.1).

**Correzione di Fisher** per l'energia spesa a rompere e lanciare il corpo **[M]** *n.v.* (Fisher 1953, ripresa nei
manuali di protezione USA):

    W_eff = C · (0,6 + 0,4 / (1 + 2·M/C))        C = massa d'esplosivo, M = massa del corpo metallico

Per una bomba d'uso generale (M/C ≈ 1–1,5) la correzione vale 0,70–0,73: un terzo dell'energia va nelle schegge.

**RE degli esplosivi** (rapporti di pressione e impulso rispetto al TNT, scoppio in aria) **[M]** *n.v.* (tabella dei
manuali UFC 3-340-02 come ricordata, da verificare): TNT 1,00/1,00; Composizione B 1,11/0,98; H-6 1,38/1,15; tritonal
1,07/0,96; HBX-1 1,17/1,16. Per l'acqua valgono gli RBE di `[688-07]` §1.5.

**Riempimenti sovietici** **[B]**: nelle fonti aperte compaiono TNT, TGA (TNT/RDX/alluminio) e A-IX-2 (RDX/alluminio).
Per il gioco: RE = 1,0 per le FAB, 1,1 per le testate dei missili e delle KAB, 1,25 per le BetAB e le testate
penetranti alluminizzate (STIMA).

**Tabella delle armi del dossier 03** (CALCOLO; masse d'esplosivo dal dossier 03 con la sua confidenza):

| Arma | Esplosivo C (kg) | Corpo M (kg, STIMA) | RE (STIMA) | W_aria (kg TNT) | W_cratere (kg TNT) | Conf. |
|---|---|---|---|---|---|---|
| FAB-250 M-62 | 100 | 127 | 1,0 | 72 | 100 | [M] C / [B] resto |
| FAB-500 M-62 | **200–213** (prima 200–300; *corretto secondo il dossier 29 §1 n. 10, 2026-12-04*) | 287–300 | 1,0 | **140–151** | **200–213** | [M] C / [B] resto |
| FAB-500ShN | 221 | 260 | 1,0 | 158 | 221 | [M] C / [B] |
| OFAB-250-270 | 94–97 | 172 | 1,0 | 63 | 95 | [M] C / [B] |
| FAB-1500 M-54 | 676 | 870 | 1,0 | 480 | 676 | [M] C / [B] |
| BetAB-500ShP | 77 | 300–350 | 1,27 | 64 | 98 | [M] C / [B] |
| KAB-500L | 200–360 (conflitto, dossier 03 §2.8). **Testata di 360 kg in tutto**, esplosivo non pubblicato: con C 150–180 kg e involucro 360 − C, W_aria **117–145** (CALCOLO del 29 §5.6); il motore tiene 159 kg finché il nodo 74 non rivede il danno — *corretto secondo il dossier 29 §1 n. 2, 2026-12-04* | 165–250 | 1,1 | 159–324 | 220–400 | [B] |
| KAB-500Kr | n.d.; testata 380 kg perforante | — | 1,1 | 100–150 (STIMA) | 120–180 | [B] |
| KAB-1500L-F | ~1100 di testata, esplosivo n.d. | — | 1,1 | 500–700 (STIMA) | 600–900 | [B] |
| Kh-29L/T | 116 | 200 | 1,1 | 89 | 128 | [A] C / [B] |
| Kh-25ML | 90 di testata (conflitto 90/140) | — | 1,1 | 30–40 (STIMA) | 45–60 | [B] |
| Kh-58 | 58,5 | 90 | 1,1 | 42 | 64 | [M] C / [B] |
| R-73 (barre) | ≈ 3,5 (STIMA) di 7,4 kg | 3,9 | 1,1 | 2,5 | — | [B] |
| ODAB-500P | circa 150 di ossido di etilene (prima 193, che sarebbero della PM; *corretto secondo il dossier 29 §1 n. 12, 2026-12-04*) | — | v. §2.11 | 300–600 nella nube (STIMA) | piccolo | [B] |

### 2.3 Scalatura di Hopkinson-Cranz e di Sachs

- **Hopkinson-Cranz** (similitudine al cubo): due cariche danno la **stessa pressione** alla stessa distanza scalata
  Z = R/W^(1/3); tempi e impulsi scalano con W^(1/3) **[A]** `[SWIS94]`. Esempio: 8 volte la carica, stessa pressione
  al doppio della distanza.
- **Sachs** (quota): con pressione ambiente P₀ e temperatura T₀ diverse dal livello del mare **[M]** *n.v.*:

      ΔP = P₀ · f(Z·(P₀/101,3 kPa)^(1/3))  con f = ΔP/P₀ al livello del mare
      tempi e impulsi × (P₀/101,3)^(-1/3)·(T₀/288)^(-1/2) e × (P₀/101,3)^(2/3)·(T₀/288)^(-1/2)

  Conseguenza: a 10 km di quota (P₀ ≈ 26 kPa) l'onda d'urto di una testata antiaerea è circa 4 volte più debole in kPa
  a parità di Z. In quota uccidono le **schegge**, non il soffio **[M]**.

### 2.4 Sovrappressione e impulso

**Kingery-Bulmash, forma di Swisdak** (scoppio emisferico al suolo, TNT; ogni grandezza Y = exp(Σ cᵢ·(ln Z)ⁱ)) **[A]**
`[SWIS94]` tramite l'implementazione pubblica `[KB-PY]` (coefficienti metrici; Swisdak dichiara un errore entro l'1%
rispetto alle curve di Kingery):

| Grandezza (unità) | Campo di Z | c₀ | c₁ | c₂ | c₃ | c₄ | c₅ | c₆ |
|---|---|---|---|---|---|---|---|---|
| Pressione incidente (kPa) | 0,2–2,9 | 7,2106 | −2,1069 | −0,3229 | 0,1117 | 0,0685 | | |
| | 2,9–23,8 | 7,5938 | −3,0523 | 0,40977 | 0,0261 | −0,01267 | | |
| | 23,8–198,5 | 6,0536 | −1,4066 | | | | | |
| Impulso incidente / W^(1/3) (kPa·ms) | 0,2–0,96 | 5,522 | 1,117 | 0,6 | −0,292 | −0,087 | | |
| | 0,96–2,38 | 5,465 | −0,308 | −1,464 | 1,362 | −0,432 | | |
| | 2,38–33,7 | 5,2749 | −0,4677 | −0,2499 | 0,0588 | −0,00554 | | |
| | 33,7–158,7 | 5,9825 | −1,062 | | | | | |
| Pressione riflessa (kPa) | 0,06–2,0 | 9,006 | −2,6893 | −0,6295 | 0,1011 | 0,29255 | 0,13505 | 0,019736 |
| | 2,0–40 | 8,8396 | −1,733 | −2,64 | 2,293 | −0,8232 | 0,14247 | −0,0099 |
| Arrivo / W^(1/3) (ms) | 0,06–1,5 | −0,7604 | 1,8058 | 0,1257 | −0,0437 | −0,0310 | −0,00669 | |
| | 1,5–40 | −0,7137 | 1,5732 | 0,5561 | −0,4213 | 0,1054 | −0,00929 | |
| Durata positiva / W^(1/3) (ms) | 0,2–1,02 | 0,5426 | 3,2299 | −1,5931 | −5,9667 | −4,0815 | −0,9149 | |
| | 1,02–2,8 | 0,5440 | 2,7082 | −9,7354 | 14,3425 | −9,7791 | 2,8535 | |
| | 2,8–40 | −2,4608 | 7,1639 | −5,6215 | 2,2711 | −0,44994 | 0,03486 | |
| Velocità del fronte / 1000 (m/s) | 0,06–1,5 | 0,1794 | −0,956 | −0,0866 | 0,109 | 0,0699 | 0,01218 | |
| | 1,5–40 | 0,2597 | −1,326 | 0,3767 | 0,0396 | −0,0351 | 0,00432 | |

- **Scoppio in aria libera:** si usa la stessa tabella con **W/1,8** (il suolo quasi raddoppia l'effetto; Kingery usa
  un fattore di riflessione di circa 1,8) **[M]** *n.v.*, oppure Kinney-Graham:

      ΔP/P₀ = 808·[1 + (Z/4,5)²] / √{[1 + (Z/0,048)²]·[1 + (Z/0,32)²]·[1 + (Z/1,35)²]}     [M] n.v. `[KG85]`

  CALCOLO di controllo: a Z = 1 Kinney-Graham dà 1009 kPa in aria libera; con 2W (suolo ideale) 1643 kPa; Kingery al
  suolo 1354 kPa. Coerenti entro il fattore di riflessione.
- **Formula sovietica di Sadovskij** (utile per i testi del gioco, viene dai manuali russi) **[M]** *n.v.* `[SAD]`:

      aria libera:  ΔP = 0,084/Z + 0,27/Z² + 0,7/Z³  (MPa)
      al suolo:     ΔP = 0,106/Z + 0,43/Z² + 1,4/Z³  (MPa)   (= aria libera con 2W)

  CALCOLO: a Z = 3,42 dà 103 kPa contro 88 di Kingery al suolo; scarto 15–20% fino a Z ≈ 30. Non serve nel motore,
  serve per la coerenza delle schede «sovietiche» del museo e del briefing.
- **Forma della pressione nel tempo** (Friedlander) **[A]**: p(t) = ΔP·(1 − t/t₊)·e^(−b·t/t₊), con b scelto in modo che
  l'integrale dia l'impulso. Per il gioco basta un triangolo con lo stesso impulso: durata efficace = 2·I/ΔP **[B]**.

**Valori tipici** (CALCOLO con Kingery al suolo):

| Carica (W_aria) | R = 10 m | 20 m | 30 m | 50 m | 100 m | 200 m |
|---|---|---|---|---|---|---|
| 89 kg (Kh-29) | 288 kPa | 66 | 32 | 15 | 6,2 | 2,4 |
| 159 kg (KAB-500L bassa) | 341 | 76 | 36 | 17 | 6,9 | 2,8 |
| 250 kg | 484 | 103 | 47 | 21 | 8,2 | 3,3 |
| 324 kg (KAB-500L alta) | 590 | 123 | 55 | 23 | 9,0 | 3,6 |

**Raggi per soglia** (CALCOLO, Kingery al suolo; R in m):

| W (kg) | 700 kPa | 200 | 100 | 70 | 35 | 20 | 10 | 7 | 3,5 | 1 |
|---|---|---|---|---|---|---|---|---|---|---|
| 10 | 2,9 | 5,0 | 6,9 | 8,3 | 12 | 18 | 29 | 39 | 65 | 159 |
| 50 | 5,0 | 8,6 | 12 | 14 | 21 | 30 | 50 | 66 | 112 | 273 |
| 100 | 6,3 | 11 | 15 | 18 | 26 | 38 | 63 | 83 | 141 | 343 |
| 200 | 7,9 | 14 | 19 | 23 | 33 | 47 | 79 | 105 | 178 | 433 |
| 700 | 12 | 21 | 29 | 34 | 50 | 72 | 120 | 159 | 270 | 657 |

### 2.5 Riflessione, ombra e vento d'urto

- **Riflessione**: su un muro investito di fronte la pressione cresce 2–8 volte e più da vicino (tabella riflessa
  sopra) **[A]** `[SWIS94]`. Le facciate rivolte allo scoppio cedono prima.
- **Ombra**: dietro un edificio o un argine la pressione cala, ma l'onda gira gli spigoli. PROPOSTA: un fattore 0,5
  sulla pressione per bersagli in ombra geometrica entro 3 altezze dell'ostacolo **[B]**.
- **Vento d'urto**: è la pressione dinamica che ribalta mezzi leggeri e abbatte alberi e antenne. A pari picco, la
  durata conta: le soglie di Glasstone (nucleari, fasi di secondi) sono **troppo basse** per le bombe convenzionali
  (fasi di 10–40 ms). Per noi: soglia = coppia (pressione, impulso) **[A]** per il principio, **[B]** per i numeri.

### 2.6 Soglie di danno da soffio

**Persone** (onda breve, persona in piedi) **[M]** *n.v.* (curve di Bowen, letteratura medica): rottura dei timpani
dal 35 kPa (soglia) al 100 kPa (50%); soglia di danno polmonare 70–100 kPa; letale al 50% intorno a 300–500 kPa per
fasi di pochi ms. Proiezione e schegge uccidono molto più lontano del soffio.

**Edifici in muratura** — distanze di **Jarrett** (case inglesi colpite da V-1 e bombe) **[M]** *n.v.* (da letteratura
di sicurezza industriale):

    R = k · W^(1/3) / [1 + (3175/W)²]^(1/6)       W in kg TNT, R in m

| Categoria | k | Significato | R per W = 64 / 159 / 250 / 700 kg (CALCOLO) |
|---|---|---|---|
| A | 3,8 | demolizione quasi completa | 4 / 8 / 10 / 20 m |
| B | 5,6 | 50–75% dei muri esterni crollati | 6 / 11 / 15 / 30 m |
| Cb | 9,6 | inabitabile, tetto in parte crollato | 10 / 19 / 26 / 51 m |
| Ca | 28 | danni strutturali minori | 31 / 56 / 76 / 149 m |
| D | 56 | riparabile, vetri e tegole | 61 / 112 / 151 / 298 m |

**Mezzi e impianti** (STIMA per il gioco, tarata su Glasstone corretto per l'onda breve) **[B]**:

| Bersaglio | Danno leggero | Danno grave / fuori uso |
|---|---|---|
| Aereo parcheggiato all'aperto | 10–15 kPa (pannelli, tettuccio) | 30–50 kPa |
| Antenna radar, parabola, traliccio leggero | 10–20 kPa | 35–70 kPa |
| Shelter elettronico (cabina in alluminio) | 20–35 kPa | 70–140 kPa |
| Camion, auto | 35–70 kPa (vetri, ribaltamento) | 100–200 kPa |
| Corazzato | 200–400 kPa (ottiche, cingoli) | > 700 kPa o contatto |
| Vetri | 1–5 kPa | — |

### 2.7 Frammentazione

**Velocità iniziale (Gurney)** **[A]** `[WP-GUR]`:

    cilindro:  V₀ = √(2E) · (M/C + 1/2)^(−1/2)
    sfera:     V₀ = √(2E) · (M/C + 3/5)^(−1/2)

√(2E) in km/s: TNT 2,44; Composizione B 2,70; RDX 2,83; tritonal 2,32 **[A]** `[WP-GUR]`. Precisione circa 10% per
0,1 < M/C < 10; involucri fragili danno circa l'80% del valore **[A]** `[WP-GUR]`.

CALCOLO: FAB-500 (C 200, M 300) 1725 m/s; KAB-500L (200/250) 1844 m/s; OFAB-250 (94/172) 1600 m/s; testata a
barre dell'R-73 circa 2100 m/s; proietto da 30 mm OFZ (49 g in 340 g) circa 900 m/s.

**Numero e masse (Mott)** **[M]** `[MOTT-SC]` `[MOTT-AR]`:

    N(> m) = N₀ · exp(−√m / M_A)          N₀ = M_corpo / (2·M_A²)        massa media = 2·M_A²
    M_A = B · t^(5/6) · d^(1/3) · (1 + t/d)     t = spessore, d = diametro interno (m), M_A in kg^(1/2)

B per la Composizione B = 2,70 kg^(1/2)·m^(−7/6) `[MOTT-SC]`; per il TNT circa 3,8 (CALCOLO: 0,0779 in unità
anglosassoni `[MOTT-AR]` × 48,9) **[M]** / [B] per il TNT. CALCOLO:

| Arma | t / d (mm) | M_A | N₀ totale | massa media | N > 1 g | N > 10 g | N > 100 g |
|---|---|---|---|---|---|---|---|
| FAB-500 M-62, TNT | 12 / 376 | 0,071 | ≈ 30 000 | 10 g | 19 000 | 7 300 | 350 |
| FAB-500, parete 18 mm | 18 / 370 | 0,10 | ≈ 15 000 | 20 g | 11 000 | 5 500 | 640 |
| OFAB-250 | 20 / 280 | 0,10 | ≈ 8 200 | 21 g | 6 000 | 3 100 | 370 |
| KAB-500L, Comp. B (STIMA) | 15 / 370 | 0,061 | ≈ 34 000 | 7 g | 20 000 | 6 500 | 190 |

Questi numeri sono l'ordine di grandezza giusto per il gioco **[B]**; le bombe reali hanno anelli e fondelli che danno
anche pezzi da chilogrammi.

**Direzione.** In una bomba cilindrica il 60–70% delle schegge esce in una fascia laterale di ±10–15° attorno alla
normale all'asse; ogiva e fondello danno due coni più radi **[M]** *n.v.*. Una bomba che cade a 60° sparge un anello
inclinato: fitto da un lato, rado dall'altro. È la ragione per cui gli effetti cambiano con l'angolo d'impatto.

**Rallentamento in aria** **[A]** per la forma, **[B]** per i coefficienti:

    v(x) = v₀ · exp(−x/L)      L = 2·m / (C_d · ρ · A)      A ≈ k·m^(2/3), k ≈ 0,0045–0,005 m²/kg^(2/3), C_d ≈ 1

CALCOLO al livello del mare, v₀ = 1700 m/s: scheggia da 1 g, L ≈ 35 m, a 100 m va a circa 100 m/s; da 10 g, L ≈ 75 m,
a 100 m circa 450 m/s; da 100 g, L ≈ 160 m, a 300 m ancora 250–300 m/s. A 10 km di quota L è circa 3 volte più lungo.

**Letalità.** Criterio classico: una scheggia con energia ≥ 79 J è considerata incapacitante per una persona **[M]**
*n.v.*. CALCOLO: la distanza a cui una scheggia scende sotto 79 J è circa 50 m per 1 g, 190–210 m per 10 g,
420–470 m per 50 g, 580–650 m per 100 g. Pericolo per le persone allo scoperto da una bomba da 500 kg: fino a
600–1000 m per i pezzi grossi **[B]**.

**Densità** (proposta di calcolo): n(R) = N_fascia / (4π·R²·f_Ω), con f_Ω ≈ 0,26 per una fascia di ±15° **[B]**.
CALCOLO per FAB-500 (≈ 7 000 schegge > 10 g, 65% nella fascia): circa 3 per m² a 20 m, 0,5 a 50 m, 0,13 a 100 m.
Un camion (≈ 10 m² esposti) a 100 m prende in media 1–2 schegge da almeno 10 g.

**Perforazione di lamiere** (regola di gioco) **[B]**: una scheggia d'acciaio da 10 g a 1500 m/s attraversa circa 8–10 mm
di acciaio dolce; a 500 m/s circa 2–3 mm. PROPOSTA: spessore perforato h ∝ (½mv²)/(A·σ), tarato su questi due punti.

### 2.8 Cariche cave e submunizioni

- **Carica cava**: il getto di rame penetra nell'acciaio per P ≈ L_getto·√(ρ_getto/ρ_bersaglio) (teoria idrodinamica)
  **[A]** per la forma; in pratica 4–7 diametri della carica negli anni '80 **[M]**. Danno dietro la corazza: getto e
  schegge di parete in un cono stretto; uccide equipaggio, munizioni e carburante sulla linea del getto.
- **PTAB-2,5M** (RBK-250, 42 pezzi; dossier 03 §3.5): carica cava piccola contro il **tetto** dei carri, che è sottile.
  Penetrazione intorno a 100 mm di acciaio **[B]**; nel gioco un colpo sul tetto = probabilità alta di danno interno.
- **AO-2,5RT** (frammentazione, 108 per RBK-500): ciascuna circa 2,5 kg, schegge a 500–700 m/s (CALCOLO Gurney con
  poco esplosivo) **[B]**; area coperta da una cassetta a 300–500 m di quota: un'ellisse di circa 150–250 × 60–100 m
  **[B]**.
- **Effetto visivo**: una cassetta non fa un'esplosione, fa una **pioggia** di 40–270 lampi piccoli in 1–2 s su
  un'ellisse, con un tappeto di polvere e fumo grigio a chiazze. È uno degli effetti più riconoscibili del gioco.
- **Bombette inesplose** (2–10% è un valore ricorrente per le cassette dell'epoca) **[B]**: restano come oggetti nel
  mondo e nella campagna (§6.7).

### 2.9 Penetrazione nel terreno e nel calcestruzzo: Young 1997

**Equazioni di Young**, unità SI **[A]** `[YOUNG97]` App. A:

    V < 61 m/s:   D = 0,0008 · S · N · (m/A)^0,7 · ln(1 + 2,15·10⁻⁴·V²)
    V ≥ 61 m/s:   D = 0,000018 · S · N · (m/A)^0,7 · (V − 30,5)

D = lunghezza del percorso (m), m = massa (kg), A = sezione (m²), V = velocità d'impatto (m/s).
- **Correzione per penetratori leggeri**: suolo K_s = 0,27·m^0,4 se m < 27 kg; roccia e calcestruzzo
  K_h = 0,46·m^0,15 se m < 182 kg **[A]**.
- **Coefficiente d'ogiva**: N = 0,18·√(CRH − 0,25) + 0,56 (ogiva tangente) **[A]**; CALCOLO: CRH 1,5 → 0,76; 2 → 0,80;
  3 → 0,86.
- **S del calcestruzzo**: S = 0,085·K_e·(11 − P)·(t_c·T_c)^(−0,06)·(35/f_c′)^0,3, con P = % volumetrica d'armatura,
  t_c = anni di stagionatura (≤ 1), T_c = spessore in calibri (≤ 6), f_c′ in MPa **[A]**. Se mancano i dati,
  S = 0,9. CALCOLO: lastra di pista da 35 MPa senza armatura, spessore 1,2 calibri → S ≈ 0,92.
- **S dei suoli** **[A]** `[YOUNG97]` Tab. 4-2: sabbia cementata o caliche 2–4; ghiaia e argilla secca 4–6; sabbia
  sciolta 6–9; riporto 8–10; limo e argilla asciutti 5–10; **limo e argilla umidi, terreno vegetale 10–20**; argilla
  satura 20–30. Ghiaccio 4,5; suolo saturo gelato 2,75 **[A]**.
- **Limiti** **[A]**: penetratore intatto e traiettoria stabile; meno di 1200 m/s; non vale per acqua, aria e corazze;
  incerto sotto 3 calibri di penetrazione; precisione circa ±20% insieme alla scelta di S.

CALCOLO (percorsi, non profondità verticali):

| Caso | V (m/s) | S | D (m) |
|---|---|---|---|
| FAB-500 in campo arato umido | 290 | 12 | 14 |
| FAB-500 in terreno compatto | 290 | 8 | 9,4 |
| KAB-500L in prato | 330 | 10 | 15 |
| FAB-500 su calcestruzzo spesso | 290 | 0,9 | 1,1 |
| KAB-500Kr su calcestruzzo | 330 | 0,9 | 1,7 (dossier 03: «fino a 1,5 m») |
| BetAB-500ShP su calcestruzzo | 257 | 1,3 | 1,8 percorso; la lastra di 0,3–0,45 m viene attraversata |
| KAB-1500L-Pr su calcestruzzo | 350 | 0,9 | 3,2 (dossier 03: «fino a 2 m») |

**Lettura.** Nel suolo morbido una bomba arriva lontano: il percorso piega a uncino («J-hook») e la profondità
verticale è circa D·sin(angolo)·0,6–0,8 **[B]**. Così la **spoletta** decide il cratere: istantanea → scoppio quasi in
superficie; ritardo di 0,01–0,05 s → scoppio a 2–8 m; ritardo lungo → *camouflet* (cavità senza cratere, §6.1).
Altre formule (Petry, NDRC, ACE, quelle di ConWep) danno lo stesso ordine di grandezza; Young è l'unica pubblica e con
suolo, calcestruzzo e ghiaccio nello stesso schema **[M]**.

**Velocità d'impatto** (CALCOLO, nel vuoto, sgancio in volo orizzontale a 250 m/s): da 200 m 258 m/s a 14° sull'orizzonte
(rimbalza: per questo esistono le bombe frenate); da 1000 m 287 m/s a 29°; da 5000 m 401 m/s a 51°. La resistenza
dell'aria riduce le velocità del 5–20% **[B]**. **BetAB-500ShP**: paracadute, poi razzo di +210 m/s acceso a circa
150 m (dossier 03 §3.4) → circa 250–260 m/s quasi in verticale **[B]**.

### 2.10 Incendiarie

- **Termite e magnesio** (bombette ZAB-2,5 delle RBK): 2200–2500 °C, bruciano 1–3 minuti, attraversano lamiere sottili
  e incendiano legno, tetti, carburante **[M]** *n.v.*. Effetto visivo: decine di punti bianchi abbaglianti, fumo
  bianco, poi focolai arancioni dove trovano esca.
- **Liquidi gelificati** (ZAB grandi, tipo napalm): coprono una striscia di circa 20–40 × 80–150 m, bruciano 5–10
  minuti, fumo nero denso **[B]**.
- Regola: l'incendiaria non ha soffio; il danno è il **fuoco che si propaga** (§5.9) e dipende da materiale, umidità e
  vento.

### 2.11 Combustibile-aria (ODAB)

- **Funzionamento**: una carica disperde il combustibile in una nube; una seconda la fa detonare (dossier 03 §3.6).
- **Dimensioni**: la BLU-73 americana, con circa 34 kg di ossido d'etilene, faceva una nube di circa 18 m di diametro e
  2,4 m di spessore **[M]** `[GS-CBU72]`. Scalando il volume con la massa (193 kg nell'ODAB-500) → nube di circa
  40–45 m × 5–6 m **[B]** (CALCOLO). Il raggio efficace di 30 m del dossier 03 è coerente.
- **Pressione**: dentro la nube detonata circa 1,5–2 MPa (pressione di Chapman-Jouguet di una miscela idrocarburo-aria)
  **[M]**; **uguale in tutta la nube**, poi cala come un'esplosione normale fuori dal bordo. Impulso lungo: devasta
  aerei parcheggiati, antenne, alberi, ripari leggeri; quasi nulla contro hangar rinforzati.
- **Effetto visivo** **[B]**: 1) piccolo scoppio e nube grigio-bianca che si allarga a disco basso in 0,1–0,2 s; 2) lampo
  arancione che riempie tutta la nube in un istante; 3) onda di polvere circolare; 4) fumo scuro e poco detrito. Senza
  ossigeno la nube non detona (quota alta, pioggia forte, vento > 10–15 m/s: probabilità di fallimento più alta,
  STIMA).

### 2.12 Testate antiaeree e quota

| Testata | Massa e tipo | Effetto | Conf. |
|---|---|---|---|
| R-73 (sovietica) | 7,4–8 kg a barre; raggio letale circa 3,5 m | anello di barre che taglia la struttura | [A] dossier 03 |
| R-27 | 39 kg a barre | idem, raggio maggiore | [A] dossier 03 |
| Patriot MIM-104A/B (1985–90) | circa 90 kg, schegge da circa 2 g | nube fitta di schegge piccole | [M] `[DS-PAT]` |
| Patriot MIM-104C (PAC-2, dal 1990) | schegge da circa 45 g | fuori periodo salvo il 1989 sperimentale | [M] `[DS-PAT]` |
| HAWK MIM-23B | circa 75 kg, alto esplosivo a frammentazione | | [B] *n.v.* |
| Stinger | circa 1 kg | colpo diretto o quasi | [B] *n.v.* |
| AIM-9L/M | 9,4 kg, anulare a frammentazione | | [M] *n.v.* |
| AIM-7F/M | circa 39–40 kg | | [M] *n.v.* |
| Proietto Gepard 35 mm | circa 0,55 kg, esplosivo incendiario | autodistruzione a fine traiettoria | [B] |

CALCOLO, Patriot A/B vicino al Prizrak: circa 40 kg di schegge da 2 g = 20 000 schegge; fascia di ±10° (f_Ω ≈ 0,17);
densità ≈ 23/m² a 20 m, 3,7/m² a 50 m, 0,9/m² a 100 m. A 8 km di quota (ρ ≈ 0,53 kg/m³) L ≈ 105 m: a 50 m la
scheggia viaggia ancora a circa 1200 m/s (più la velocità del missile). Con 20 m² esposti: centinaia di colpi a 20 m,
70–80 a 50 m, una ventina a 100 m. Ogni scheggia da 2 g a 1200 m/s porta 1,4 kJ: fora pannelli d'alluminio di 2–3 mm
**[B]**.

---

## 3. Danni ai mezzi

### 3.1 Modello a componenti

Ogni mezzo è un insieme di **componenti** con posizione, volume, protezione equivalente (mm d'acciaio) e soglie
(pressione e impulso, energia di scheggia, penetrazione). Il danno non scala un punteggio unico: rompe componenti
**[B]** (architettura comune ai modelli di vulnerabilità come quelli citati da `[DSIAC]`).

| Gruppo | Componenti tipici | Effetto della perdita |
|---|---|---|
| Mobilità | motore, trasmissione, cingoli o ruote, serbatoio | **M-kill**: fermo |
| Armamento | arma, torretta, munizioni pronte, lanciatori, missili sulla rampa | **F-kill**: non spara |
| Sensori | radar, antenne, illuminatori, ottiche, cavi | cieco; per un SAM equivale a un F-kill |
| Equipaggio | posti dei serventi, cabina | inefficiente o fermo |
| Carburante | serbatoi, tubazioni | perdita, incendio |
| Munizioni | deposito, rastrelliere | esplosione o incendio interno |
| Struttura | scafo, telaio, cabina | **K-kill** se ceduta |

**Categorie di uccisione** dei mezzi terrestri: M (mobilità), F (fuoco), K (catastrofica) **[A]** (terminologia
corrente). Per i SAM conta lo stato del sistema: una batteria HAWK senza HPI non ingaggia anche se le rampe sono
intatte (dossier 04).

**Raccolta del danno** (PROPOSTA): per ogni esplosione si calcolano (1) pressione e impulso al baricentro di ogni
componente, con riflessione e ombra; (2) il ventaglio di schegge come raggi campionati (32–256 per esplosione, peso =
numero di schegge rappresentato) contro i volumi dei componenti; (3) penetrazione e soffio interno per i colpi diretti.
Ogni componente accumula danno e cambia stato; gli stati generano **processi** (§4.3).

### 3.2 Uccisione catastrofica, incendio, munizioni

- **Munizioni**: carri con munizioni nello scafo o nella torretta senza paratie esplodono o bruciano dopo una
  perforazione; il T-72 col caricatore a giostra può proiettare la torretta **[A]** (osservazione ripetuta nelle guerre
  successive); l'M1 ha pannelli di sfogo che limitano il danno **[A]**. Nel periodo NATO-Patto: Leopard 1 e M60 con
  munizioni in torretta e scafo, vulnerabili **[M]**.
- **Cotture successive** («cook-off») **[B]**: dopo un incendio interno, esplosioni secondarie irregolari per 10–60 min;
  ciascuna con lampo, getto di scintille dai portelli, sbuffo di fumo.
- **Missili sulla rampa** (HAWK, Patriot, Roland) **[B]**: una scheggia nel motore lo accende o lo fa bruciare sul
  posto: getto di fumo bianco denso per 5–25 s, a volte il missile parte senza guida e cade a centinaia di metri. La
  testata raramente detona.
- **Carburante** (camion cisterna, serbatoi dei mezzi): una scheggia veloce in un serbatoio crea un'onda di pressione
  nel liquido («hydrodynamic ram») che allarga lo squarcio **[A]** (principio); l'innesco dipende dal vapore e dal
  lampo dell'impatto. STIMA [B]: probabilità di incendio per scheggia d'acciaio > 1000 m/s su gasolio 5–15%, su
  benzina o JP-4 20–40%.

### 3.3 Relitti

- **Restano.** Un mezzo distrutto diventa un oggetto «relitto» con modello annerito, eventuali parti staccate (torretta,
  ruote, antenne) e uno stato di fuoco: fiamme 10–60 min, fumo 1–6 h, calore visibile al termico per 6–12 h **[B]**.
- **Bloccano** strade e ponti finché il genio non li sposta (campagna).
- **Ingannano**: un relitto caldo è un falso bersaglio per il termico e per il cercatore IR; una carcassa fredda no.

### 3.4 Aerei a terra

- **All'aperto**: vulnerabili a schegge e soffio (§2.6); ODAB e cassette sono le armi giuste (dossier 03 §7). Aereo
  colpito con carburante: incendio della pozza (§5.6) e spesso esplosione dei carichi.
- **Negli hangar rinforzati**: danno solo se l'arma perfora o entra dalla porta (§5.2). Dentro un hangar un'esplosione
  è confinata: pressione e impulso molto più alti, il contenuto è perso.

### 3.5 Aerei in volo: cosa si vede

Il modello aerodinamico e degli impianti del Prizrak è nel dossier 09 §8. Qui il **danno visibile**, uguale per tutti
gli aerei:
- **Fori**: decal scuri sui pannelli, bordi chiari d'alluminio; i fori grandi lasciano vedere l'interno (un tono scuro).
- **Pannelli staccati**: il pannello diventa un oggetto che si stacca, sbatte e vola via (§4.6); il buco resta.
- **Perdite**: carburante → scia bianca di nebbia che si allunga dalla falla e si allarga; idraulico → scia più sottile,
  rosata (i fluidi AMG-10 sovietico e MIL-H-5606 sono tinti di rosso) **[M]**; olio motore → scia grigia.
- **Fumo e fuoco**: fumo nero da carburante e olio; fiamma arancione con il fumo che la segue; di notte la fiamma
  illumina l'aereo e il fumo (§7.13).
- **RCS di un aereo stealth danneggiato** (fisica [A], numeri [B]):
  - un pannello piegato è una **lastra** con σ = 4π·A²/λ² nella direzione speculare, in un lobo largo circa λ/L
    radianti. CALCOLO: pannello 0,3 × 0,3 m in banda X (λ = 3 cm) → 113 m² nel lobo di circa 6°;
  - un vano aperto o un pannello mancante espone spigoli e angoli interni (diedri e triedri): da 0,1 a 10 m² su settori
    ampi **[B]**;
  - fori nel RAM e vernice bruciata: aumento piccolo (0,001–0,01 m² ciascuno, STIMA);
  - PROPOSTA per il motore: ogni danno aggiunge alla tabella RCS del dossier 01 un termine (σ_lobo, direzione, ampiezza)
    più un fondo isotropo; con la RCS frontale del Prizrak dell'ordine di 0,01–0,1 m² (dossier 01) **un solo pannello
    sollevato può moltiplicare la RCS per 10–1000 in un settore**. È la conseguenza di gioco più importante del danno.
  - Caso storico: l'F-117 abbattuto da un S-125 in Serbia il 27 marzo 1999 **[A]**; le cause precise (baia aperta,
    rotta ripetuta, radar a bassa frequenza) sono discusse e restano **[B]**.

---

## 4. Danni dinamici agli aerei: catene causali con ritardi

> Requisito del committente: quando colpiamo un'unità nemica, animazione ed effetti non sono mai fissi. Cambiano con
> arma, testata, tipo e corazzatura del bersaglio, punto colpito, velocità e angolo d'impatto, carico e carburante a
> bordo, meteo e vento, ora e luce. Gli aerei perdono pezzi, mostrano il danno, perdono efficienza progressivamente e
> arrivano a guasti critici dopo un certo tempo, con modi di caduta diversi.

### 4.1 Principio

- **Nessuna animazione di morte.** Esistono solo componenti, stati e processi fisici. L'animazione è il risultato:
  fumo dove brucia, pezzi che si staccano quando cede la struttura, rotta che cambia quando cedono i comandi.
- **Il tempo è parte del danno.** La letteratura sulla sopravvivenza degli aerei classifica le uccisioni anche per
  **tempo**: KK = disintegrazione immediata; K = fuori controllo entro 30 s; A = perso entro 5 minuti; B = perso entro
  circa 30 minuti; C = missione fallita **[M]** `[DSIAC]` (K e A confermati; B a 30 minuti è di Ball, *n.v.*; altre
  fonti didattiche danno tempi diversi). Il gioco produce queste categorie **come esito**, non le sceglie.
- **Ingressi che cambiano l'esito** (tutti già nella simulazione): tipo di testata e spoletta, punto e direzione
  d'arrivo, velocità relativa, quota (densità per schegge e soffio), carburante per serbatoio e gas inerte, carichi
  esterni, carico G al momento e dopo, velocità e quota per l'estinzione o l'alimentazione del fuoco, pioggia, ora (la
  luce cambia la resa, non la fisica).

### 4.2 Componenti e stati di un aereo

| Componente | Stati | Variabili | Note |
|---|---|---|---|
| Struttura per zona (ala sx/dx: radice, centro, estremità; fusoliera anteriore, centrale, posteriore; impennaggi) | integra → danneggiata → incrinata → ceduta | resistenza residua R ∈ [0,1], temperatura | il cedimento dipende dal carico (§4.3.4) |
| Pannelli e portelli (incluso il tettuccio) | fissati → sollevati → staccati | numero di fissaggi integri | sollevato = resistenza + RCS |
| Serbatoi (ciascuno) | integro → perde → brucia → esploso | massa, fori (area), pressione, ullage, inertizzazione | dossier 09 §8.4 |
| Impianto idraulico (A, B, …) | pieno → perde → vuoto | volume (20–40 L, STIMA), pressione 21 MPa | dossier 09 §8.3 |
| Motore (ciascuno) | normale → danneggiato → in fiamme → spento → grippato | N2 massimo, vibrazioni, temperatura | dossier 09 §8.6 |
| Comandi (canali fly-by-wire, cavi, attuatori) | sani → degradati → persi | canali attivi | dossier 09 §3.4 |
| Impianto elettrico e avionica | sani → a tratti → spenti | bus alimentati | radar, display, RWR, autopilota |
| Sensori (radar, IRST, laser) | sani → degradati → persi | | |
| Carichi e baie | agganciati → danneggiati → in fiamme → staccati | | un carico che brucia può esplodere |
| Pilota | sano → ferito → incosciente | | decide l'eiezione |

### 4.3 Processi a tempo (le catene causali)

Ogni stato «attivo» fa partire un processo con un tasso fisico; il processo, a soglia, cambia altri stati. Tutto
avanza nel passo fisso di 1/30 s. Formule:

**4.3.1 Perdite di carburante** (dossier 09 §8.4) **[A]** fisica / [B] parametri: ṁ = C_d·A·√(2ρ·Δp). CALCOLO
(pressurizzazione 20 kPa, 0,5 m di battente a 1 g): foro da 5 mm 0,07 kg/s (1 t in 4 h); 10 mm 0,29 kg/s (1 t in 58
min); 20 mm 1,15 kg/s (1 t in 15 min); 50 mm 7,2 kg/s (1 t in 2,3 min). Se il serbatoio che perde è quello che
alimenta il motore, lo **spegnimento** arriva quando è vuoto: minuti, non secondi. La perdita aumenta con il G (Δp).

**4.3.2 Idraulica**: stessa formula con 21 MPa e fluido a 850 kg/m³. CALCOLO: foro da 1 mm 0,1 L/s → 30 L in 5 min;
2 mm 0,4 L/s → 72 s; 5 mm 2,6 L/s → 11 s; 10 mm → 3 s. Una scheggia in un tubo svuota un impianto in secondi; un
trafilamento lento lascia minuti. Con un impianto vuoto le superfici vanno sull'altro (metà momento, dossier 09 §8.3);
con tutti e due vuoti, comandi persi (o reversione manuale dove esiste, §4.7 caso 2).

**4.3.3 Fuoco** (modello a stati per zona, [B]):
- **Innesco**: richiede combustibile (perdita in zona o serbatoio forato), aria e innesco (lampo della scheggia,
  superfici calde del motore, scintille elettriche). Probabilità per evento: 5–40% secondo combustibile e velocità del
  frammento (§3.2).
- **Crescita**: potenza del fuoco ∝ portata di combustibile che perde; la corrente d'aria lo **allunga** e può
  **soffiarlo via** sopra una certa velocità se non c'è una zona riparata (STIMA: fuoco esterno spento con probabilità
  alta sopra 250–300 m/s se la perdita è piccola).
- **Propagazione**: verso zone adiacenti con ritardo 5–60 s; scalda la struttura: l'alluminio perde gran parte della
  resistenza sopra 200–300 °C **[M]**; un fuoco alimentato da carburante porta una zona di pannelli a quelle temperature
  in decine di secondi **[B]**.
- **Serbatoio raggiunto**: se l'ullage è infiammabile e non inertizzato → **esplosione** (il JP-4 forma vapori
  infiammabili a temperature ordinarie più del JP-5 e del JP-8: è un fatto noto della sopravvivenza, **[M]** *n.v.*);
  con azoto (Su-24, dossier 09 §8.4) il serbatoio brucia ma non esplode.
- **Estintori**: solo nei vani motore; una scarica, efficace se il fuoco è nel vano e la perdita è stata chiusa
  (probabilità 60–80%, STIMA).

**4.3.4 Struttura che cede sotto carico**: ogni zona ha resistenza residua R (1 = integra). Cede se il carico
richiesto supera R·carico di rottura (dossier 09 §8.5: 1,5 × limite). Fori e fuoco abbassano R nel tempo; le
**incrinature crescono** con i cicli di carico. Così un'ala bucata regge in volo livellato e si spezza alla prima
richiamata a 5 g: il ritardo nasce dal pilota, non da un timer.

**4.3.5 Motore**: schegge nel compressore → vibrazione e calo di N2 massimo; ingestione di pezzi propri (pannelli,
tettuccio) → pompaggio; perdita d'olio → grippaggio dopo 1–5 minuti (STIMA [B]); fuoco nel vano → estintore o
propagazione.

**4.3.6 Pilota**: ferito → riflessi lenti e manovre meno precise per l'IA; incosciente → nessun comando, l'aereo va
dove lo porta il trim. L'eiezione è una decisione dell'IA (o del giocatore) con un ritardo di reazione di 1–4 s e una
probabilità di riuscita che cala con velocità, assetto e G (STIMA).

**Esempio di catena** (PROPOSTA di formato dati):

    evento: scheggia 8 g, 1300 m/s, zona ala_sx_centro, direzione dal basso
      → serbatoio ala_sx: foro 15 mm (+ hydrodynamic ram: ×2,5 → 37 mm)       t = 0
      → perdita 3,6 kg/s, scia di nebbia bianca                                  t = 0
      → innesco? p = 0,25 (JP-4, scheggia veloce)  → sì al 2° controllo        t = 0,4 s
      → fuoco ala_sx_centro, R struttura −0,02/s                                t = 0,4 s
      → propagazione a ala_sx_radice (ritardo campionato 18 s)                  t = 18 s
      → R(ala_sx_radice) < carico richiesto in virata a 4 g                     t = 41 s
      → ala ceduta: rollio violento, vite piatta o tonneau incontrollato        t = 41 s
      → eiezione (ritardo 2,2 s, G 3)                                           t = 43 s

### 4.4 Modi di caduta

| Modo | Causa fisica | Cosa si vede | Tempo tipico | Conf. |
|---|---|---|---|---|
| **Esplosione in volo** (KK) | testata vicina a serbatoi o carichi; ullage esploso | lampo, palla di fuoco di 30–80 m, nube di pezzi che cadono, scie di fumo divergenti, motore che continua da solo | 0–2 s | [B] |
| **Rottura della struttura** | ala o coda tagliate (barre, fuoco, sovraccarico) | rollio o beccheggio violento, pezzi che si staccano, rotazione rapida della fusoliera | 0–60 s | [B] |
| **Vite** | coda o derive danneggiate, controllo perso ad alta incidenza | rotazione lenta e piatta, fumo a spirale | 5–60 s di caduta | [B] |
| **Picchiata** | pilota incosciente, comandi bloccati | traiettoria tesa, impatto ad alta velocità | 10–60 s | [B] |
| **Planata** | motore spento, comandi sani | aereo che scende senza fumo o con un filo grigio; atterraggio di fortuna o eiezione | minuti | [B] |
| **Ritorno ferito** | danno sotto le soglie critiche | scia di vapore, fumo leggero, velocità bassa; può ancora cadere (catene a tempo) | decine di minuti | [B] |
| **Eiezione** | decisione su uno dei modi sopra | tettuccio che salta (oggetto), lampo e fumo del razzo del seggiolino, paracadute dopo 2–4 s | — | [M] sequenza |

### 4.5 Variabilità deterministica dal seme

- **Generatore a contatore**: ogni numero casuale è r = hash(seme_partita, id_evento, id_componente, canale), per
  esempio con un mescolatore tipo SplitMix64 o Philox (PROPOSTA). Non c'è una sequenza globale: l'ordine in cui il
  motore risolve gli eventi non cambia i risultati.
- **id_evento** = (passo di simulazione, id dell'oggetto che lo genera, contatore locale). Stessa partita, stessi
  ingressi → stesso esito, stessi pezzi, stesse scie nel replay (visione §10.4, dossier 10 §2.10).
- **Due flussi**: canale «fisica» (decide esiti) e canale «estetica» (forma del fumo, ruota dei detriti). Anche
  l'estetica è deterministica, così il replay è identico al pixel; ma l'estetica **non retroagisce** sulla fisica.
- **Variabilità vera, non dadi**: la gran parte della diversità viene dagli ingressi continui (punto d'impatto, angolo,
  carburante, G); il casuale serve solo dove la fisica è davvero incerta (innesco, ritardi di propagazione, forma delle
  fratture). Distribuzioni tronche, mai uniformi larghe.
- **Numeri**: per il replay su macchine diverse servono aritmetica IEEE senza ottimizzazioni rischiose e un controllo
  periodico (somma di verifica dello stato ogni N passi) **[M]** (pratica comune).

### 4.6 Cosa vede il giocatore, da vicino e da lontano

| Distanza | Danno visibile | Resa (§8) |
|---|---|---|
| < 300 m (vista esterna, inseguimento) | fori come decal, pannelli sollevati che vibrano, pezzi che si staccano e ruotano, scie di nebbia dalla falla, fiamme a sprite animati sulla zona, fumo che si avvolge nella scia, scintille, tettuccio che salta | mesh con stati, decal, particelle 3D |
| 0,3–3 km | sagoma che cambia (manca un'ala, un pezzo di deriva), scia di fumo o vapore, bagliore del fuoco, assetto anomalo | stati della mesh, nastro di fumo |
| 3–15 km | solo la scia di fumo (nera: fuoco; bianca: vapore o carburante), la palla di fuoco, la parabola di caduta | nastro, sprite |
| > 15 km o di notte | colonna di fumo all'impatto, lampo; di notte il bagliore e il fuoco al suolo | colonna, luce locale |
| Al radar e all'RWR | il bersaglio rallenta, cambia quota; RCS che cresce (stealth); traccia che si divide in più pezzi dopo una rottura | dossier 06 |
| Al termico | motore spento che si raffredda; fuoco saturo; pezzi caldi che cadono | dossier 07 §6 |

**Pezzi staccati** (PROPOSTA): ogni pezzo è un corpo rigido semplice (massa, area, coefficiente di resistenza) che cade
con la sua balistica; i pezzi grandi sono **oggetti persistenti** al suolo (relitti, §3.3), quelli piccoli spariscono
dopo l'impatto. Un pezzo del proprio aereo può colpire un'altra parte (impennaggio, presa d'aria).

### 4.7 Casi di esempio

**Caso 1 — R-73 nello scarico di un F-16** (giorno, 4 km, F-16 in virata a 6 g). Il cercatore punta all'ugello; la
spoletta scatta a 1–2 m dietro la coda; l'anello di barre (raggio letale 3,5 m, dossier 03) taglia la parte posteriore.
- Esiti possibili (STIMA [B]): ugello e postbruciatore distrutti, fuoco nel vano motore (60%); attuatori degli
  stabilizzatori orizzontali tagliati (40%); deriva tagliata (25%).
- Catena tipica: fuoco nel vano → spia ed estintore (fallisce nel 30–40%) → fumo nero lungo, fiamma all'ugello → perdita
  di beccheggio se gli attuatori sono colpiti → **K-kill in 5–20 s**; altrimenti motore che si spegne e **planata**
  con fumo, eiezione dopo 20–60 s.
- Cosa cambia: in virata a 6 g la coda è caricata e cede prima; a 10 km l'onda d'urto è debole e contano solo le barre;
  di notte si vede soprattutto la fiamma all'ugello.

**Caso 2 — un colpo da 30 mm (GSh-301) su un A-10** (bassa quota, mattina). L'A-10 è nato per incassare: vasca di
titanio per il pilota, due impianti idraulici più la **reversione manuale**, serbatoi autosigillanti con schiuma, motori
lontani tra loro **[M]**. Nel 2003 un A-10 rientrò a Baghdad con entrambi gli impianti idraulici persi, in reversione
manuale **[M]** `[WP-KC]`.
- Proietto alto esplosivo incendiario (circa 49 g d'esplosivo in 390 g, dossier 03 §5; STIMA): foro d'ingresso di
  20–40 cm su un pannello d'ala, schegge interne.
- Catena tipica: un impianto idraulico perde (secondi) → comandi più duri; serbatoio forato → la schiuma limita il
  fuoco, la perdita si riduce in 10–60 s (autosigillante) → scia di vapore che si assottiglia → **C-kill** (missione
  interrotta) con rientro.
- Una seconda raffica raddoppia le probabilità; un colpo sul motore lo spegne ma l'aereo vola con l'altro.

**Caso 3 — una scheggia del Patriot vicino al Prizrak** (notte, 8 km, Patriot A/B che scoppia a 70 m). CALCOLO §2.12:
circa 30–40 colpi da 2 g a 900–1100 m/s.
- Effetti (STIMA [B]): 20–30 fori nel rivestimento e nel RAM (+0,001–0,01 m² ciascuno); 1–3 colpi in un serbatoio
  (perdita di 0,05–0,3 kg/s, scia di nebbia **visibile alla luna**); 20% di probabilità di un tubo idraulico forato
  (minuti per vuotarlo); 10% di un pannello sollevato (RCS +10–30 dB in un lobo, §3.5).
- Conseguenza di gioco: il Prizrak è ancora in volo ma **più visibile ai radar**, perde carburante (autonomia che cala
  minuto per minuto) e, forse, idraulica fra qualche minuto. Il giocatore deve decidere: completare la missione o
  rientrare.

**Caso 4 — KAB-500L su un carro armato contro un camion di carburante.**
- *Carro (Leopard 1 o M60)*, colpo diretto: perforazione del tetto, esplosione interna, torretta spostata o proiettata,
  incendio con cotture per 10–60 min, relitto annerito **[B]**. Colpo a 5 m: cingolo rotto, ottiche distrutte, carro
  scosso; equipaggio stordito (M-kill e F-kill temporaneo). Colpo a 15 m: solo schegge sulla corazza, polvere: nessun
  danno serio.
- *Camion cisterna* (circa 19 m³ di carburante, STIMA): colpo diretto → nube di carburante nebulizzato e palla di fuoco.
  Formula di Roberts per le palle di fuoco **[M]** *n.v.*: D = 5,8·M^(1/3) m, durata t = 0,45·M^(1/3) s. Con il 10–30%
  del carico atomizzato (1,5–4,5 t, STIMA) → D ≈ 65–95 m, 5–7 s; poi pozza in fiamme. Colpo a 30 m: schegge
  attraversano la cisterna → perdite e innesco probabile → pozza che scorre seguendo la pendenza, fiamme di 10 m, fumo
  nero fino a 200–450 m (§5.6, CALCOLO).
- Lezione: **la stessa bomba** dà sul carro un lampo, polvere e un relitto che fuma; sul camion una palla di fuoco e
  una colonna nera visibile da decine di km.

**Caso 5 — lo stesso incendio di carburante con pioggia e con tempo secco** (deposito di Eichhof, dossier 08 §4.8).
- *Secco, estate, vento 5 m/s*: il fuoco esce dal bacino e accende erba e stoppie (diffusione 1–5 m/min, più
  sottovento, STIMA [B]); colonna nera inclinata col vento che sale a circa 1 km e scorre per decine di km; di notte la
  luce rossa del fuoco illumina il terreno per centinaia di metri.
- *Pioggia*: la pozza di carburante brucia lo stesso (la pioggia non spegne un idrocarburo, può spargerlo); l'erba
  bagnata non prende fuoco; il fumo è più grigio, più basso e si mescola alle nubi; le superfici bagnate riflettono la
  luce del fuoco. Visibilità ridotta per tutti.

---

## 5. Danni alle strutture

### 5.1 Stati di danno per tipo

Ogni struttura ha **stati discreti** (mesh pre-fratturate, §8.4) e un **punteggio di funzione** (che cosa sa ancora
fare). Le soglie vengono da §2.6 (soffio) e §2.9 (penetrazione); i numeri sono STIMA [B] salvo dove indicato.

| Tipo | Stati | Che cosa fa cambiare stato | Tempo di riparazione (campagna) |
|---|---|---|---|
| Edificio in muratura (1–3 piani) | integro → vetri e tegole (D) → danni (Ca) → inabitabile, tetto crollato (Cb) → metà muri giù (B) → macerie (A) | distanze di Jarrett (§2.6) | settimane; macerie: mai in guerra |
| Edificio in cemento armato | integro → tamponamenti sfondati → pilastri danneggiati → crollo parziale (progressivo) → crollo | colpo diretto con ritardo; soffio sopra 100–200 kPa sulle facciate | mesi |
| Capannone in acciaio e lamiera | integro → lamiere strappate → capriate piegate → tetto crollato | 15–30 kPa per le lamiere, 50–70 kPa per la struttura | giorni–settimane |
| Torre di controllo, torre d'osservazione | integra → vetrate esplose → cabina bruciata → crollo | soffio e incendio; colpo diretto | giorni |
| Antenna, traliccio, radome | integro → piegato → crollato | schegge sugli stralli; soffio 20–70 kPa | ore (antenne mobili), giorni (fisse) |
| Serbatoio di carburante | integro → forato e perdente → incendio di pozza → incendio di serbatoio → boil-over / collasso | §5.6 | settimane |
| Hangar rinforzato | §5.2 | | |
| Bunker interrato | §5.3 | | |
| Ponte | §5.7 | | |
| Pista | §5.8 | | ore |

**Crollo progressivo** (PROPOSTA, [B]): l'edificio è un grafo di elementi portanti (pilastri, muri, solai). Un elemento
perso trasferisce il carico ai vicini; se il carico supera la loro resistenza residua cadono anche loro, con un ritardo
di 0,2–2 s per «piano» (il tempo di caduta libera di 3 m è 0,8 s). Il crollo si vede come una sequenza, non come un
cambio di modello. Bastano 10–40 elementi per edificio.

### 5.2 Hangar rinforzati (HAS)

| Generazione | Dimensioni (circa) | Note | Conf. |
|---|---|---|---|
| 1ª (TAB-V) | 14,6 × 30,7 m, arco di raggio 7,3 m, porta laterale esterna | un aereo | [M] `[SP-HAS]` |
| 2ª | 25 × 37,8 m, arco a doppio raggio | un aereo | [M] `[SP-HAS]` |
| 3ª | 21,6 × 36,6 m, arco di 8,4 m, porta scorrevole | anche più aerei | [M] `[SP-HAS]` `[AFMAN-HAS]` |
| Costruzione | arco di lamiera d'acciaio sotto circa 460 mm di calcestruzzo | spessori reali della 3ª generazione in Germania non trovati | [M] `[AFMAN-HAS]` |
| Requisito NATO | resistere a un colpo diretto da 226 kg e a uno vicino da oltre 450 kg | | [M] dossier 03 §3.7 |

Stati (PROPOSTA [B]): integro → porta danneggiata (bloccata: l'aereo è intrappolato) → tetto forato senza scoppio
interno (scheggia e polvere dentro) → **scoppio interno** (tutto il contenuto perso, porte divelte, fumo dalle aperture
per ore, incendio del carburante dell'aereo) → crollo dell'arco (raro). Effetto visivo dello scoppio interno: getto di
fuoco e fumo **dalle porte e dagli scarichi**, non una cupola che salta.

Armi: perforazione con Young (§2.9) contro 0,46–1 m di calcestruzzo più l'arco; con ritardo oltre il solaio. KAB-500Kr
(1,7 m di percorso, CALCOLO) basta; FAB-500 (1,1 m) solo con incidenza buona e senza rimbalzo.

### 5.3 Bunker e posti comando

- Interrati sotto 1–3 m di calcestruzzo e terra (dossier 03 §3.7, §7) **[B]**. Il danno utile arriva da perforazione
  più scoppio interno, oppure dallo **scuotimento** di un colpo vicino molto pesante (non modellato in dettaglio: soglia
  di danno funzionale per attrezzature, STIMA).
- All'esterno il bunker si vede poco: si danneggiano **antenne, generatori, prese d'aria, ingressi**, che sono i veri
  bersagli funzionali (dossier 08 §3.0).
- Segno visibile di un colpo: cratere sul tetto di terra, fumo da prese d'aria e ingressi, polvere.

### 5.4 Torri, antenne, radar

- Strutture snelle cedono per **taglio degli stralli** (schegge) o per spinta dinamica sull'antenna. Una parabola
  forata funziona ancora male (guadagno ridotto) **[B]**: per il gioco, stato «degradato» con portata −20–50% (dossier 06
  per l'effetto sull'equazione radar).
- Radome: un foro non rompe il radar; un radome lacerato al vento lo blocca **[B]**.

### 5.5 Edifici e macerie

- Le macerie sono **oggetti** (cumuli con collisione semplice) e un **colore** (polvere grigia sul terreno attorno, §6.2).
- Le macerie bloccano strade: la rete stradale della campagna perde l'arco finché il genio non lo libera (ore–giorni,
  STIMA).
- Un edificio crollato fuma per ore (polvere e fuochi di arredi, fumo grigio-nero a sbuffi, `[688-07]` §4.3).

### 5.6 Serbatoi di carburante, incendio, boil-over

**Incendio di pozza** **[M]** *n.v.* (valori di letteratura della sicurezza antincendio):
- Velocità di combustione per area: cherosene e carburanti avio circa 0,04 kg/(m²·s); benzina circa 0,055; greggio
  0,02–0,045.
- Potenza: Q = ṁ″·ΔH_c·A, con ΔH_c ≈ 43 MJ/kg.
- Altezza di fiamma (Heskestad): L = 0,235·Q^(2/5) − 1,02·D (Q in kW, D in m) **[M]**.
- Abbassamento del livello: ṁ″/ρ ≈ 3 mm/min ≈ 0,18 m/h (CALCOLO): un serbatoio pieno per 10 m brucia per circa 55 h se
  nessuno lo spegne.

**Colonna di fumo** (risalita finale di Briggs, atmosfera neutra) **[M]** *n.v.*:

    F = g·Q_c / (π·c_p·ρ·T)      (Q_c = parte convettiva, circa 0,65·Q)
    Δh = 38,7·F^(3/5) / u   per F ≥ 55 m⁴/s³;   Δh = 21,4·F^(3/4) / u   per F < 55

CALCOLO:

| Incendio | Q | Fiamma | Colonna con vento 2 / 5 / 10 m/s |
|---|---|---|---|
| Serbatoio di 20 m | 530 MW | 25 m | 2,4 km / 960 m / 480 m |
| Serbatoio di 40 m | 2,1 GW | 39 m | 5,5 km / 2,2 km / 1,1 km |
| Pozza di 8 m (relitto d'aereo) | 84 MW | 14 m | 800 / 320 / 160 m |
| Pozza di 5 m (camion cisterna) | 33 MW | 10 m | 450 / 180 / 90 m |
| Carro in fiamme | ≈ 5 MW (STIMA) | 3–5 m | 130 / 55 / 27 m |

Un'inversione termica tappa la colonna e la stende a «incudine» sotto lo strato (dossier 07 per gli strati). Con aria
calma i grandi incendi fanno colonne di chilometri: è il fumo «per ore» del catalogo §2b.

**Boil-over** **[M]** `[WP-BOIL]` `[WP-TACOA]`:
- Servono tre cose: incendio a serbatoio aperto, **acqua sul fondo**, un combustibile a largo intervallo di
  ebollizione che forma un'«onda di calore» che scende. Greggio, **cherosene** e alcuni gasoli sono tipici
  `[WP-BOIL]`; l'olio combustibile pesante in teoria no.
- Quando l'onda di calore arriva all'acqua, questa diventa vapore (circa 1700 volte il volume) e proietta il
  combustibile in fiamme fuori dal serbatoio: palla di fuoco enorme e pioggia di fuoco nel raggio di più diametri
  **[A]** per il fenomeno.
- Tempi: Tacoa (Venezuela, 1982) dopo circa 6–8 ore dall'inizio dell'incendio **[M]** `[WP-TACOA]`; per grandi serbatoi
  di greggio studi francesi indicano fino a 60 ore **[B]**. Onda di calore: dell'ordine di 0,3–1 m/h (valore di
  manuale ricordato, **[B]** *n.v.*).
- Per il gioco: un deposito di JP-4 (carburante a taglio largo) o di gasolio incendiato è una **bomba a tempo** per i
  vigili del fuoco NATO e per chi passa sopra: dopo ore, un'eruzione visibile da decine di km.

### 5.7 Ponti

| Tipo | Come cade | Arma | Conf. |
|---|---|---|---|
| Travata semplice in acciaio o c.a.p. (campate appoggiate) | una campata cade se perde un appoggio o se la trave è tagliata; le altre restano | colpo su pila, appoggio o trave a metà luce | [A] meccanica |
| Trave continua (viadotti autostradali, es. A7) | ridistribuisce i carichi: un taglio crea due mensole che si inflettono; cade solo con danni grandi o su due pile | più colpi sulla stessa pila | [A] meccanica / [B] numeri |
| Travata reticolare in acciaio | cede se si tagliano correnti o diagonali principali; deformazione visibile prima del crollo | colpi sui nodi | [M] |
| Arco in muratura (ponti ferroviari vecchi) | robusto alla flessione, cade se si rompe la volta o la spalla | colpo nella volta o alla spalla | [M] |
| Strallato o sospeso (Reno) | ridondante; danno agli stralli → campata inflessa, poi chiusa al traffico | molte armi | [B] |

- **Caso storico**: il ponte di Thanh Hoa, in Vietnam, resistette a centinaia di sortite con bombe libere e missili
  fino al maggio 1972, quando bombe a guida laser spostarono una campata dalla spalla **[A]** `[WP-THANH]`. Precisione
  e punto colpito contano più della massa.
- **Caduta della campata** (resa): la campata ruota sull'appoggio rimasto e cade in 1–3 s (caduta di 10–30 m: 1,4–2,5 s
  di caduta libera, CALCOLO); spruzzo d'acqua o polvere all'impatto; la campata resta **nel fiume** come oggetto
  persistente.
- **Riparazione** (campagna, [B]): passerelle e ponti del genio (tipo MGB, ponti di barche) in 6–48 h su fiumi di
  qualche decina di metri; ripristino vero: mesi. I ponti vicini prendono il traffico (catalogo §2b).

### 5.8 Piste

**Definizioni del manuale USAF** **[A]** `[AFPAM]`:
- **Diametro apparente**: diametro visibile da bordo a bordo di pavimentazione; si raddoppia sulla carta per stimare la
  riparazione (il **sollevamento** della pavimentazione attorno al cratere va tolto).
- **Cratere piccolo** ≤ 20 piedi (6,1 m) di area danneggiata; **grande** > 20 piedi.
- **Camouflet**: cavità sotterranea senza rottura della superficie (va trattata con cautela).
- **Spall**: scheggiature superficiali della lastra, a campi.
- **MOS** (striscia minima operativa) per caccia: nominalmente **5000 × 50 piedi (1524 × 15,2 m)**.
- Obiettivo della riparazione rapida: una superficie minima funzionante **entro quattro ore**, anche di notte o con
  pioggia **[A]** `[AFPAM]` §1.
- Tempi di riparazione per coppia di crateri, squadra addestrata, condizioni ideali, stuoie AM-2 o di vetroresina
  piegata **[A]** `[AFPAM]` Tab. 3.5:

| Diametro apparente | Primo cratere | Secondo cratere | Totale |
|---|---|---|---|
| 5–20 piedi (1,5–6,1 m) | 65 min | +35 min | 100 min |
| > 20 piedi | 155 min | +65 min | 220 min |

- Storia: stuoie AM-2 adottate dall'USAF nel 1965; procedure AM-2 per crateri sviluppate dal 1975 a Tyndall **[A]**
  `[AFPAM]` §1. Il manuale letto è del 1997: le tabelle descrivono la dottrina di fine guerra fredda **[M]** per gli anni
  1983–89.
- Il ciclo completo comprende: ricognizione dei danni e bombe inesplose (in un raggio di 300 piedi), scelta della MOS
  entro 30 minuti dall'ultimo rapporto, riparazione, segnaletica, barriera d'arresto **[A]** `[AFPAM]` §2–3.

**Cratere di una BetAB-500ShP** (CALCOLO e STIMA): percorso di 1,8 m nel calcestruzzo per Young → attraversa la lastra
(0,3–0,45 m) e scoppia nella fondazione con ritardo. Dossier 03: cratere di 4,5 m in terreno medio, distrugge fino a
50 m² di pavimentazione (equivalente a un cerchio di 8 m) **[M]**. Modello: cratere apparente 4–5 m, **sollevamento**
della lastra fino a 3–4 m dal bordo (le lastre si alzano come tegole), crepe radiali a 6–10 m **[B]**. È un cratere
«piccolo» per il manuale (≤ 6,1 m) ma con molto sollevamento: tempo reale verso il limite alto.

### 5.9 Incendi che si propagano ed esplosioni secondarie

- **Griglia di combustibile** (PROPOSTA): celle di 10–30 m con tipo (erba, stoppie, bosco di conifere, bosco di
  latifoglie, edificio, carburante), massa combustibile e umidità (dal meteo del dossier 07: pioggia delle ultime 48 h,
  stagione, ora).
- **Velocità di propagazione** (ordini di grandezza, **[M]** *n.v.* letteratura degli incendi boschivi): erba secca
  1–10 m/min col vento, fino a 1–3 m/s con vento forte; lettiera di bosco 0,5–5 m/min; chioma 20–100 m/min (raro in
  Europa centrale, possibile in estate secca); edifici: da casa a casa per vicinanza e vento. Sottovento più veloce;
  in salita più veloce.
- **Bosco umido dell'Europa centrale**: spesso non sostiene un fronte; brucia a chiazze attorno ai crateri **[B]**.
- **Esplosioni secondarie**: depositi di munizioni, carri, serbatoi, camion. Ogni oggetto con munizioni o carburante ha
  un processo «cottura» con probabilità per minuto finché brucia (STIMA 5–20%/min per i depositi di munizioni). Sono
  irregolari e si vedono da lontano: lampi isolati dentro la colonna di fumo.

---

## 6. Deformazione dell'ambiente

### 6.1 Crateri

**Dati di partenza:**
- **Scoppio sul terreno** (cariche appoggiate, circa 200 incidenti): D_app ≈ 0,8·W^(1/3) m, coefficiente di variazione
  circa 30% (Kinney e Graham) **[M]** `[AMB-1332]`. Profondità circa un quarto del diametro **[M]** `[AMB-1332]`.
- **Sopra il terreno** il cratere si riduce in fretta: 100–500 kg a 0,5 m dal suolo → D = 1,7–2,7 m; a 1 m → 1,5–2,3 m
  (simulazioni tarate su prove) **[M]** `[AMB-1332]`. Esiste anche una regressione più bassa (0,51·W^(1/3)) per cariche
  appoggiate **[B]** (fonte secondaria).
- **Sotto il terreno** il cratere cresce fino a una profondità ottima, poi cala fino alla cavità chiusa (camouflet)
  **[A]** per l'andamento `[AMB-1332]`; esponenti tra 1/4 e 1/3 secondo il mezzo **[M]**.
- **FAB-500 scoppiata a 3 m**: cratere di circa 8–8,5 m di diametro e 3 m di profondità **[M]** `[RU-FAB]` (più fonti
  divulgative concordi; nessuna specifica il terreno).

**Modello proposto** (STIMA [B], tarato sui punti sopra). λ = profondità di scoppio / W_cratere^(1/3); η = quota di
scoppio / W_cratere^(1/3):

    sopra il suolo:  k = 0,8 / (1 + η/0,08)             (nessun cratere per η > 0,5)
    al contatto:     k = 0,8                            H = D/4
    sotto:           k = 0,8 + 0,55·(λ/0,45)            per λ ≤ 0,45   (ottimo k ≈ 1,35, H ≈ D/3)
                     k = 1,35·[1 − ((λ − 0,45)/0,55)²]  per 0,45 < λ ≤ 1,0
                     camouflet (avvallamento di 0,1–0,3 m, terreno fessurato)   per λ > 1,0
    D_app = k · W_cratere^(1/3) · f_terreno

f_terreno (STIMA [B]): sabbia asciutta 0,8; terreno agricolo o prato umido 1,0; argilla bagnata 1,2–1,4; roccia 0,5;
terreno gelato 0,6; neve fresca sul terreno: diametro come il terreno sotto, più un alone di neve sparita (§6.5).

CALCOLO (terreno agricolo, f = 1):

| Arma (W_cratere) | Contatto | A 0,5 m d'altezza | A 1 m di profondità | A 3 m | A 6 m |
|---|---|---|---|---|---|
| FAB-500 (250 kg) | 5,0 × 1,3 m | 2,5 × 0,4 | 6,3 × 1,7 | **8,5 × 2,8** (taratura) | camouflet |
| KAB-500L (200 kg) | 4,7 × 1,2 | 2,3 × 0,4 | 5,9 × 1,7 | 7,8 × 2,6 | camouflet |
| Kh-29 (128 kg) | 4,0 × 1,0 | 1,8 × 0,3 | 5,2 × 1,5 | 6,2 × 2,0 | camouflet |
| BetAB (98 kg) | 3,7 × 0,9 | 1,6 × 0,3 | 4,9 × 1,4 | 5,4 × 1,8 | camouflet |
| FAB-1500 (676 kg) | 7,0 × 1,8 | 4,1 × 0,7 | 8,2 × 2,2 | 10,7 × 3,3 | 9,7 × 3,2 |
| Proietto da 30 mm | buca di 0,3–0,5 m | — | — | — | — |

**Forma** (PROPOSTA): profilo radiale con fondo parabolico fino a 0,5·D, labbro rialzato di 0,05–0,1·D tra 0,5 e
0,6·D, coltre d'espulsione che decresce come (r/R)^(−3) fino a 2–3·R. Il volume del labbro e della coltre è circa
quello scavato meno la parte compattata (STIMA: 70–90% del volume del cratere apparente).

### 6.2 Terreno smosso e materiale espulso

- **Coltre** di terra scura attorno al cratere fino a 2–3 raggi; zolle e sassi più lontano; polvere fine portata dal
  vento **[B]**. Sul terreno chiaro (stoppie, neve, sabbia) è il segno più visibile da quota: cerchi scuri.
- **Colonna d'espulsione** al momento dello scoppio (STIMA [B]): alta 30–100 m per bombe da 250–500 kg con
  ritardo, 10–30 m per scoppi al contatto; marrone scura, ricade in 3–6 s; la parte fine forma una nube bruna che deriva col
  vento per 1–3 minuti.
- **Schegge di terreno** dai crateri su pista: pezzi di lastra fino a decine di metri; vanno spazzati (`[AFPAM]`
  «sweeping»).

### 6.3 Alberi, boschi, campi

- **Alberi abbattuti**: entro 1–2 raggi del cratere tronchi spezzati e sradicati; fino a 30–60 m da una bomba da 500 kg
  rami e chiome strappati dalle schegge **[B]**. Gli alberi sono oggetti (o celle di bosco con densità): lo stato passa
  integro → sfrondato → spezzato → abbattuto, con il verso di caduta radiale dallo scoppio.
- **Bosco bruciato**: cella che cambia rampa (dal verde al bruno-nero), tronchi neri, fumo bianco-grigio a chiazze per
  ore dopo il fronte (ceppi che covano). Al termico resta caldo per ore **[B]**.
- **Campi bruciati**: stoppie e grano maturo bruciano in fretta lasciando una superficie nera con bordo irregolare
  sottovento; in primavera il campo verde non brucia **[B]**.
- **Ricrescita**: nel tempo di una campagna (giorni–settimane) non c'è: i segni restano.

### 6.4 Acqua

- Esplosioni in acqua profonda: tutto in `[688-07]` §2 e §11.2 (cupola, pennacchi, colonna, chiazza), con W_bolla.
- **Fiumi e laghi poco profondi** (Fulda, Werra, Weser): con 1–3 m d'acqua una bomba scoppia quasi sul fondo: colonna
  d'acqua e **fango** (acqua marrone) alta decine di metri, ricaduta in 5–10 s, chiazza bruna che il fiume porta a
  valle per minuti **[B]** (analogia con la «mina da fondo» di `[688-07]` §11.2, scalata con W^(1/3)).
- **Onde**: anello di onde dal punto di scoppio; su un fiume si smorzano in decine di metri. Un relitto o una campata
  caduti in un fiume restano come ostacolo e increspano la corrente.
- **Spruzzo dei colpi da cannone in acqua**: colonne di 2–5 m, bianche **[B]**.

### 6.5 Neve

- Il cratere nella neve espone terra scura: alone nero di 2–4 diametri, la neve vicina coperta di fuliggine e terra
  **[B]**.
- La neve annerita assorbe più Sole e fonde prima: l'albedo della neve fresca è circa 0,8–0,9, quella sporca 0,3–0,5
  **[M]** *n.v.*; il termico la vede più calda di giorno (dossier 07 §6).
- Una nevicata nuova copre i segni (spessore > 2–5 cm, STIMA): il mondo «dimentica» i colori ma non i crateri.

### 6.6 Modificare la heightmap in modo locale, persistente e deterministico

**Problema.** Il DEM è a 30 m (dossier 08 §1.1, dossier 10 §2.7). Un cratere di 5–10 m non esiste a quella maglia.

**Soluzione proposta (timbri analitici):**
1. **Elenco di modifiche**: ogni cratere, scavo, argine o sollevamento è un record compatto: centro (x, y in cm,
   interi), raggio, profondità, profilo (tipo), anello del labbro, tempo, causa. 16–24 byte.
2. **Altezza vera** = h_DEM(x, y) + Σ timbri(x, y) per i timbri che coprono il punto. I timbri hanno **supporto
   compatto** (fino a 3·R) e sono indicizzati in una griglia spaziale (celle di 64–128 m).
3. **Uso**: la simulazione (collisioni, ruote, impatti, linea di vista) chiama la stessa funzione: terreno disegnato e
   terreno simulato sono lo stesso dato, come chiede il dossier 10 §2.7.
4. **Resa**: le piastrelle vicine (entro 1–2 km) si suddividono localmente dove ci sono timbri (una maglia fine di 1–2 m
   solo attorno ai crateri); oltre, il cratere è solo un **decal di colore** (§8.5).
5. **Determinismo**: aritmetica a interi per centri e quote (cm), profilo tabellato a 32–64 campioni, somma in ordine
   fisso (per indice di creazione). Nessuna dipendenza dalla maglia di resa.
6. **Combinazione**: crateri sovrapposti si sommano con un limite (non si scava sotto la profondità del cratere più
   profondo + 20%, STIMA) per evitare pozzi assurdi dopo un tappeto di bombe.
7. **Strade e piste**: un timbro su una superficie artificiale cambia anche il **tipo di superficie** nella cella
   (pista → cratere → riparato), che è ciò che legge la logica degli aeroporti.

**Mesh delle strutture**: non si deformano vertice per vertice; passano per stati pre-fratturati (§8.4).

### 6.7 Persistenza nella campagna

| Elemento | Persistenza | Decadimento | Conf. |
|---|---|---|---|
| Crateri su terreno | per tutta la campagna | riempiti d'acqua dopo pioggia (pozza, scuro); in pace riempiti dai contadini in settimane | [B]; il fatto che i crateri restino per decenni è [M] `[UND-BOMB]` |
| Crateri su pista | finché non riparati | tempi `[AFPAM]` (§5.8); la toppa resta visibile (stuoia, colore diverso) | [A] tempi / [B] resa |
| Edifici, ponti | stato salvato | riparazione per tipo (§5.1, §5.7) | [B] |
| Relitti | restano | rimossi dalle strade in ore–giorni | [B] |
| Incendi | finché c'è combustibile | massa combustibile che cala; pioggia spegne la vegetazione | [M] fisica |
| Fumo | segue gli incendi | colonna, poi foschia regionale per ore | [B] |
| Bruciature, neve annerita, coltri d'espulsione | colore salvato per cella | nevicata copre; pioggia lava in parte | [B] |
| Bombette e mine inesplose | oggetti con posizione | bonifica in giorni (zone vietate) | [B] |
| Danni al Prizrak | tra le missioni | riparazione per componente (ore–giorni); RAM rifatto (giorni) | [B] (dossier 09 §8.5) |

**Precedente di gioco**: *Falcon 4.0* (1998) teneva nella campagna dinamica gli obiettivi distrutti e li faceva
riparare nel tempo **[M]** *n.v.*.

**Dimensioni** (CALCOLO): 10 000 crateri × 24 byte = 240 KB; una griglia di bruciature a 30 m su 100 × 100 km = 11
milioni di celle, ma salvata sparsa (solo celle cambiate): poche centinaia di KB in una campagna tipica **[B]**.

---

## 7. Catalogo degli effetti grafici, per sorgente

Ogni voce: causa fisica → aspetto → durata → dati che lo pilotano. Le tecniche di resa sono nella §8; le sigle
(SP = sprite animato, PT = particelle 3D, NS = nastro di scia, BB = billboard a retino, DC = decal, LL = luce locale,
PL = effetto di palette) rimandano lì.

### 7.1 Motori: postbruciatore, fumo, calore

| Effetto | Fisica | Aspetto | Durata | Resa | Conf. |
|---|---|---|---|---|---|
| Fiamma del postbruciatore | combustione nel condotto; getto sottoespanso o adattato | cono dal blu-viola all'arancio, lungo 1–3 diametri d'ugello a secco di visibile, di più di notte; **diamanti d'urto** a bassa quota | finché è acceso | SP + LL | [M] fenomeno / [B] dimensioni |
| Diamanti d'urto | celle d'urto del getto | 3–6 nodi luminosi; primo disco di Mach a x ≈ 0,67·D·√(p₀/pₐ) dall'ugello | idem | SP a frame | [M] *n.v.* (formula classica dei getti sottoespansi) |
| Fumo dei motori | fuliggine di combustori ricchi; sparisce col postbruciatore | scia grigio-scura lunga km a regimi medi-alti | finché il regime lo produce | NS a retino | [M]/[B] |
| Calore che fa tremare l'aria | gradiente d'indice di rifrazione del getto caldo | lo sfondo dietro l'ugello ondeggia di 1–2 pixel | sempre col motore acceso, più a terra | spostamento di pixel in una maschera (§8.6) | [A] fenomeno |
| Accensione del motore a terra | fumo bianco e nero a sbuffi, lampo nel condotto | | 10–30 s | PT | [B] |

**Fumo per motore dell'epoca** (da usare come attributo del tipo di motore; [B] salvo indicazione):

| Motore (aereo) | Fumo | Note |
|---|---|---|
| J79 (F-4 Phantom) | **molto fumoso** | il fumo era un problema tattico; combustore senza fumo sul J79-10A dell'F-4S **[M]** `[SAS-F4]` |
| RD-33 (MiG-29) | **fumoso** sopra circa l'80% dei giri fino al minimo del postbruciatore | forum concordi, versioni successive più pulite **[B]** `[FOR-RD33]` |
| R-29 (MiG-23/27), AL-21F (Su-24), R-95 (Su-25) | fumosi | STIMA [B] |
| AL-31F (Su-27), motore del Prizrak | poco fumo | STIMA [B]; PROPOSTA: il Prizrak ha un combustore «pulito» per la sua natura stealth |
| F100 (F-15, F-16), F404 (F/A-18), RB199 (Tornado) | poco fumo | STIMA [B] |
| TF41 (A-7), TF34 (A-10) | moderato / poco | STIMA [B] |

### 7.2 Missili: pennacchio e scia di fumo

**Fisica del fumo dei razzi:** il fumo **primario** sono particelle solide (ossido d'alluminio dai propellenti
alluminizzati); il **secondario** è acido cloridrico che con l'umidità forma una nebbia **[M]** `[MSIAC]` `[PAT-SM]`. Le
classi NATO (STANAG 6016): **AA** = fumo minimo, **AC** = fumo ridotto **[M]** `[MSIAC]` `[PAT-SM]`. Regola per il
motore:

| Classe | Propellente tipico | Scia | Dipendenza dal meteo |
|---|---|---|---|
| Fumosa | composito AP con alluminio | spessa, bianca, resta per decine di secondi e deriva col vento | quasi indipendente |
| Fumo ridotto (AC) | composito AP senza alluminio | sottile; diventa evidente con aria fredda e umida (nebbia di HCl) | forte |
| Fumo minimo (AA) | doppia base, nitrammine | quasi invisibile; solo il bagliore del motore | solo condensa in aria molto fredda |

**Per missile** (classi STIMA [B] salvo indicazione; tempi di combustione da verificare):

| Missile | Scia | Pennacchio e note |
|---|---|---|
| Stinger (1981) | sottile, grigio-bianca | lancio «morbido»: un motore d'espulsione lo spinge fuori dal tubo, il motore di volo si accende a qualche metro dal tiratore **[M]** *n.v.*; lampo e sbuffo al tubo |
| HAWK (MIM-23B) | **bianca densa** nella spinta forte, più sottile nel mantenimento | motore a due spinte; scia ben visibile a distanza: avvisa il pilota di giorno |
| Patriot | bianca, molto densa | lancio da contenitore inclinato, nube di polvere e fumo alla rampa |
| Roland, Rapier | bianca, media | |
| Nike Hercules | **bianca densa** a quattro motori raggruppati nel booster | |
| AIM-9L/M | fumo ridotto | quasi invisibile in aria secca; visibile al freddo umido |
| AIM-7F/M | media | |
| R-60M, R-73 | grigio-bianca ben visibile | |
| R-27 | densa | |
| Kh-25, Kh-29, Kh-58 | densa | grandi motori compositi |

**Pennacchio** (il fuoco del motore): bianco-giallo abbagliante, lungo 2–10 m, con alone; di notte illumina il missile
e la sua scia (LL). Al termico è il punto più caldo del cielo (dossier 06 §5, dossier 07).

### 7.3 Lancio e partenza dei SAM

- **Polvere e fiammata alla rampa**: il getto investe il suolo e solleva una nube a ventaglio di polvere chiara (o
  neve, o fango spruzzato) larga 20–50 m, che resta 30–60 s e deriva col vento **[B]**.
- **Fumo al lanciatore**: il fumo del motore resta intorno alla rampa per decine di secondi: **rivela la posizione**
  (anche al giocatore, se guarda).
- **Ordine visivo** (PROPOSTA): lampo (1–2 frame) → getto e polvere (0,5 s) → missile che sale in un arco (scia densa) →
  dopo il booster la scia si assottiglia.
- **Missile che non parte**, motore che brucia sulla rampa colpita: §3.2.

### 7.4 Cannoni: traccianti e vampe

- **Colori**: traccianti NATO **rossi** (stronzio); russi e cinesi **verdi** (bario) **[A]** `[WP-TRACER]`. Per i
  traccianti sovietici della contraerea da 14,5 e 23 mm un forum indica il **rosso-arancio**: conflitto **[B]**
  `[CA-TRACER]`. PROPOSTA: verde per le armi di fanteria e d'aereo sovietiche, rosso-arancio per ZU-23 e ZSU-23-4
  finché non si trova una fonte primaria.
- **Ritmo**: un tracciante ogni 3–5 colpi nei nastri (pratica comune) **[M]**; i traccianti moderni hanno un ritardo
  d'accensione e bruciano per una distanza nota (es. 500–800 m per le cartucce da fucile) **[A]** `[WP-TRACER]`.
- **Fasci di traccianti** del GSh-6-23 (fino a 10 000 colpi/min) e del Vulcan: un nastro quasi continuo che si curva per
  la gravità e il moto del cannone. PT a striscia, colore pieno senza nebbia (fullbright).
- **Vampa di bocca**: arancio-giallo, 1 frame per colpo a cadenza bassa, fiamma continua a cadenza alta; fumo grigio.
  Il GAU-8 dell'A-10 avvolge il muso in una nube grigia **[M]**.
- **Colpi a terra**: spruzzi di terra, scintille sul metallo, lampi piccoli dei proietti esplosivi; buche di 0,3–0,5 m
  (§6.1). Sulle superfici d'acqua spruzzi bianchi.
- **Rimbalzi**: proietti perforanti che rimbalzano a bassa incidenza con un tracciante che cambia direzione **[B]**.

### 7.5 Contraerea e scoppi in quota

- **Proietti da 35 mm (Gepard), 40 mm (Bofors L/70)** con spoletta a tempo o di prossimità: sbuffi grigio-neri di 1–3 m
  con lampo arancione di 1 frame; restano 5–20 s e derivano **[B]**.
- **Autodistruzione** a fine traiettoria: nuvola di sbuffi in alto oltre il bersaglio **[B]**.
- **Scoppio di una testata di SAM**: lampo bianco, nube grigio-nera di 10–20 m che si allarga, scia del missile che
  finisce di colpo **[B]**; a pochi chilometri si sente e si vede l'onda (§7.6).

### 7.6 Esplosioni

| Componente | Fisica | Aspetto | Durata | Conf. |
|---|---|---|---|---|
| Lampo | prodotti a migliaia di K | bianco-giallo; tutto lo schermo si schiarisce in proporzione a W e distanza | 1–3 frame | [A] fenomeno |
| Palla di fuoco | gas caldi e afterburning | arancione con bordo nero di fuliggine; diametro ≈ 2·W^(1/3) m (STIMA [B]); più grande e più luminosa con esplosivi alluminizzati | 0,1–0,5 s | [B] |
| Onda d'urto visibile | il fronte distorce lo sfondo; in aria umida un **anello di condensazione** (nube di Wilson) che appare e scompare; al suolo un anello di polvere che corre | anello che si allarga a 400→340 m/s | 0,1–0,5 s | [A] fenomeno |
| Colonna di terra | §6.2 | marrone scuro, poi nube bruna | 3–6 s + 1–3 min | [B] |
| Detriti | pezzi del bersaglio e del terreno con balistica | oggetti che ruotano; i caldi con scia di fumo | 2–10 s | [B] |
| Fumo dopo lo scoppio | dipende da esplosivo e bersaglio | TNT: nero fuligginoso; RDX: grigio; alluminizzato: bianco-grigio; terreno: bruno; carburante: nero denso e duraturo; vapore: bianco che sparisce | 10 s–ore | [M] `[688-07]` §4.3 |
| Scuotimento | onda d'urto al pilota (vicino) | scossa della vista, tremolio dell'HUD | 0,2–0,5 s | PROPOSTA |

**Dipendenza dall'ambiente** (PROPOSTA): di notte il lampo e la palla di fuoco illuminano (§7.13); in pioggia la
colonna di terra è fango scuro che ricade presto; su neve la colonna è bianca e grigia e lascia l'alone nero; su
asfalto e calcestruzzo pezzi chiari e polvere grigia; in un bosco schegge di legno e fogliame.

### 7.7 Incendi di carburante

- **Fiamma**: altezza di Heskestad (§5.6), arancione con la parte alta nascosta dal fumo; pulsa con un periodo di circa
  1–2 s per incendi di metri (frequenza di «puffing» ≈ 1,5/√D Hz, relazione classica **[M]** *n.v.*). CALCOLO: pozza di
  5 m → 0,7 Hz; serbatoio di 20 m → 0,34 Hz.
- **Fumo nero denso**: fuliggine circa 13% della massa bruciata per il greggio **[A]** `[688-07]` §4.3. Colonna con
  risalita di Briggs (§5.6), piegata dal vento, che si appiattisce sotto le inversioni. Alta chilometri per un deposito.
- **Durata**: un serbatoio brucia per ore o giorni (§5.6); una pozza di camion 10–30 min; un relitto d'aereo 20–60 min
  (STIMA [B]).
- **Ombra** della colonna sul terreno: una banda scura lunga km sottovento; la luce del Sole filtrata è arancione
  (PROPOSTA, costo basso: rimappatura locale delle celle in ombra, §8.3).

### 7.8 Bengala e chaff

- Fisica, intensità e logica di inganno: dossier 06 §6.6–6.7 e dossier 03 §6. Qui solo l'aspetto.
- **Bengala** (PPI-26, PPI-50): punto bianco abbagliante con una scia di fumo bianco, espulso con una velocità propria,
  rallenta subito e cade in un arco; brucia per pochi secondi (durata da verificare, dossier 06) **[B]**. Di notte
  illumina l'aereo e il terreno sotto per un istante; in serie dà una «cascata» riconoscibile.
- **Chaff**: fili d'alluminio o vetro metallizzato; la nube si apre in 0,1–1 s, cade a meno di 1 m/s e deriva col vento
  (dossier 06). **Visibilità a occhio** **[B]**: da vicino e col Sole, un luccichio grigio a puntini per pochi secondi;
  oltre qualche centinaio di metri o di notte, niente. PROPOSTA: particelle di 1 pixel che scintillano (indice che salta
  tra due gradini) per 2–5 s entro 300 m.
- **Bengali illuminanti** (contraerea e ricerca notturna): l'americano LUU-2 dava circa 1,8 milioni di candele per circa
  5 minuti **[B]** *n.v.*; la luce cambia l'ambiente (§7.13).

### 7.9 Condensazione

- **Scie di condensazione** dei motori: criterio, persistenza, visibilità e climatologia nel dossier 07 §4.
- **Vapore sulle ali e coni di vapore**: in aria umida l'espansione locale raffredda l'aria sotto il punto di rugiada;
  nubi di vapore sopra l'ala in manovra e attorno alla fusoliera vicino al transonico **[A]** fenomeno.
- **Vortici**: filamenti alle estremità delle ali e sopra le estensioni del bordo d'attacco (LEX di F-16, MiG-29,
  Su-27) ad alta incidenza in aria umida **[A]** fenomeno. PROPOSTA: NS sottili bianchi a retino, accesi da incidenza ×
  umidità relativa, durata 0,5–2 s dopo che cessano le condizioni.

### 7.10 Luci

| Luce | Aspetto | Regola | Conf. |
|---|---|---|---|
| Navigazione | rossa a sinistra, verde a destra, bianca in coda | convenzione ICAO, anche sugli aerei sovietici | [A] convenzione / [M] per l'URSS |
| Anticollisione | lampeggiatori rossi o bianchi, 40–100 al minuto | spenti in guerra | [M] |
| Luci di formazione | strisce elettroluminescenti verdi sui caccia NATO | | [M] *n.v.* |
| Atterraggio e rullaggio | fari bianchi intensi | in pace sì; in guerra brevi | [B] |
| Aeroporto | bordi pista bianchi, soglie verdi e rosse, PAPI/VASI | spenti all'allarme (catalogo §2b) | [M] |
| Città e strade | punti gialli e bianchi, fari delle auto | per livello di tensione, ora (catalogo §2b) | PROPOSTA |
| Confine RDT | illuminazione dei valichi | riferimento notturno (dossier 08 §4.7) | [A] |
| Incendi notturni | §7.13 | | |

Il Prizrak vola a luci spente; le accende solo in pace e in avvicinamento.

### 7.11 Polvere e sabbia

- **Decolli da piste sporche o autostrade**: nubi di polvere dietro le ruote e sotto gli ugelli; più forti col
  postbruciatore **[B]**.
- **Colonne di mezzi**: scie di polvere visibili per chilometri in tempo secco: sono un segnale per chi cerca i
  bersagli **[M]**.
- **Elicotteri**: anello di polvere o neve sotto il rotore vicino al suolo **[A]** fenomeno.
- **Iran e Golfo**: foschia di polvere, tempeste di sabbia (dossier 07 §2.5): cambiano visibilità, colore del cielo,
  cercatori ottici e laser.

### 7.12 Pioggia, neve, fulmini

- **Pioggia**: strisce oblique legate alla telecamera, gocce che scorrono sul tettuccio con la velocità, superfici
  bagnate più scure e riflettenti **[B]** (PROPOSTA).
- **Neve**: punti lenti (circa 1 m/s di caduta) che passano in fretta per la velocità dell'aereo; a terra copre segni e
  crateri (§6.5).
- **Fulmini**: un lampo dura in tutto 0,2–0,5 s con 3–4 scariche separate da 40–60 ms **[M]** *n.v.* (meteorologia
  classica); a schermo: canale a spezzata frattale per 2–4 frame, lampi di palette ripetuti, nubi illuminate
  dall'interno. Temporali nel dossier 07 §3.7.

### 7.13 Luce di esplosioni e incendi di notte (anche TV a bassa luminosità e termico)

- **Lampo**: per uno o due frame la scena prende un livello di luce alto entro 0,5–2 km (W, nubi basse che
  riflettono). Effetto di palette sullo schermo intero se è vicino (dossier 10 §2.9).
- **Incendi** (CALCOLO e STIMA [B]): la luce visibile di una fiamma dipende moltissimo dalla temperatura delle zone
  calde (una superficie nera a 1500 K emette circa 0,08 lm/W, a 2000 K circa 1,6 lm/W; CALCOLO di Planck). Stima per un
  serbatoio di 20 m con zone luminose di 1000–5000 cd/m² su circa 500 m² → **intensità 10⁵–10⁶ cd**, cioè 0,1–2 lux a
  1 km. La Luna piena dà circa 0,1–0,3 lux (dossier 07 §8.2). **Un grande incendio illumina la campagna attorno più
  della Luna** per un chilometro; un carro in fiamme per qualche centinaio di metri.
- **Colore**: luce calda (arancio), ombre lunghe e nette che **tremano** con il fuoco.
- **TV a bassa luminosità** (IT-23 e simili, dossier 02): la fiamma satura e «fiorisce» (macchia bianca più grande della
  fiamma, scie di persistenza); il terreno vicino si vede bene; il guadagno automatico abbassa il resto della scena
  **[B]**.
- **Termico** (solo 1989 sperimentale, dossier 07 §6): fiamme e relitti caldi saturano; il suolo bruciato resta caldo per
  ore; il fumo nero è quasi trasparente nell'IR medio e lontano rispetto al visibile (dipende dalle dimensioni delle
  particelle **[B]**, lacuna anche del dossier 07).

---

## 8. Tecniche di resa a 256 colori

Base: dossier 10 §2 (rampe, colormap di luce e nebbia, retino Bayer, z-buffer, effetti a palette). Qui le estensioni
per effetti e danni.

### 8.1 Rampe e indici riservati

- **Rampa fuoco** (16 gradini dal bianco al giallo, arancio, rosso, rosso scuro, fumo): indici **fullbright** che la
  colormap di luce non scurisce (come le voci «fullbright» di *Quake* e *Doom*) **[M]**.
- **Rampa fumo** (grigi caldi e freddi, 12–16 gradini) e **rampa polvere e terra** (bruni).
- **Rampa scie** (bianchi e azzurrini) per vapore, scie, nebbia di carburante.
- Le rampe dei materiali hanno una variante **bruciata** (stessi indici di luce, tinta verso il nero-bruno): una
  rimappatura da 256 byte trasforma un oggetto integro in uno bruciato senza nuove texture.

### 8.2 Particelle a retino, sprite e particelle 3D

| Tecnica | Quando | Costo | Riferimento d'epoca |
|---|---|---|---|
| **Particella-punto** (1–4 pixel, indice da una rampa secondo l'età) | scintille, schegge, chaff, gocce | minimo | *Quake* disegnava le particelle come quadratini con indici presi da piccole rampe di palette per esplosioni e fumo **[A]** `[Q1-SRC]` |
| **Billboard a retino** (BB) | fumo, polvere, nebbia di carburante: densità che cala con l'età → soglia Bayer più alta | fill-rate | il fumo a retino di *Strike Commander* (dossier 10 §2.3) **[M]** |
| **Sprite animato** (SP) | lampo, palla di fuoco, fiamme vicine: 8–16 fotogrammi disegnati, scalati | basso | esplosioni bitmap di *Wing Commander*, *Falcon 3.0*, *Doom* **[M]** |
| **Particelle 3D con fisica** (PT) | detriti, zolle, colpi, scintille: posizione, velocità, gravità, resistenza, vento | CPU | — |
| **Nastro** (NS) | scie di fumo, vapore, traccianti: catena di punti emessi a intervalli, disegnata come quadrilateri a retino | basso | — |
| **Fuoco procedurale** | grandi fiamme: un automa cellulare su una piccola griglia di «temperature» → rampa fuoco | basso | il fuoco della versione PlayStation di *Doom*, spiegato da Sanglard: valori di calore che salgono e si raffreddano su una palette dal bianco al nero **[A]** `[FS-DOOMFIRE]` |

PROPOSTA ibrida: sprite per ciò che dura meno di un secondo e si vede da una direzione; particelle 3D per ciò che ha
traiettoria; billboard a retino per i volumi; nastri per le scie. Le particelle hanno posizione al passo e velocità e
si **estrapolano** nella resa (dossier 10 §2.10).

### 8.3 Luce locale di incendi ed esplosioni

- **Per vertice**: ogni luce locale (posizione, raggio, intensità, colore «caldo») aggiunge livelli di luce ai vertici
  del terreno e degli oggetti entro il raggio; poi la colormap normale. Al massimo 8–16 luci attive, scelte per
  intensità apparente **[B]**.
- **Colore caldo** senza nuove rampe: una seconda famiglia di colormap «luce calda» che sposta i gradini alti verso le
  tinte arancio della stessa rampa, o verso la rampa fuoco per le superfici chiare **[B]**.
- **Tremolio**: intensità modulata dal fuoco procedurale (stesso numero ogni frame per la stessa fiamma, deterministico).
- **Ombre del fumo**: rimappatura verso il basso delle celle sotto la colonna (§7.7).

### 8.4 Colonne di fumo come volumi

- **Catena di billboard** lungo l'asse della colonna (piegato dal vento e appiattito sotto l'inversione), con raggio
  crescente con la quota e densità che dipende da potenza e distanza **[B]**.
- **Retino a due soglie**: il bordo della colonna usa la soglia Bayer, l'interno è pieno. Il fumo lontano si mescola
  alla nebbia con la colormap di nebbia, così una colonna a 30 km è una striscia grigia sull'orizzonte.
- **Lento**: la colonna si aggiorna a 2–5 Hz, non a 30: il fumo grande si muove piano, si risparmia CPU.
- **Riferimenti moderni** (descrizioni, non immagini): nei simulatori moderni (*DCS World*, *IL-2 Great Battles*) le
  colonne di fumo dei bersagli colpiti restano a lungo e si vedono da decine di chilometri **[B]**.

### 8.5 Decal di bruciature e crateri

- Sul terreno vicino: **decal** proiettati sulle piastrelle (texture leggere 32×32 o 64×64, dossier 10 §2.6) che
  scurisce per rimappatura: non un'immagine, una **funzione**: indice → indice «bruciato» con un profilo radiale e un
  bordo a retino **[B]**.
- Sul terreno lontano: colore per vertice delle piastrelle modificato (bruciato, coltre scura, neve sporca).
- Sugli oggetti: macchie di fuliggine come rimappature su gruppi di facce.

### 8.6 Distorsioni e calore

- **Calore dei getti**: in una maschera dietro l'ugello, ogni pixel prende il colore di un vicino spostato di 0–2 pixel
  secondo un rumore che scorre **[B]**; a 640×480 è sottile e d'epoca. Si disegna dopo la scena, prima del cockpit.
- **Onda d'urto**: un anello di spostamento di 1–2 pixel che si allarga (0,1–0,3 s) **[B]**.

### 8.7 Deformazione di heightmap e mesh

- **Terreno**: timbri della §6.6, con suddivisione locale della maglia vicino alla vista.
- **Strutture**: **mesh pre-fratturate** con stati (integro, danneggiato, distrutto, macerie) preparati negli strumenti.
  Il cambio di stato emette i pezzi mancanti come oggetti con fisica semplice. Così faceva *Red Faction: Guerrilla*
  (punti deboli strutturali, crolli) **[M]** `[RFW-GEO2]`; il primo *Red Faction* (2001) scavava la geometria con
  operazioni booleane in tempo reale (CSG) **[M]** `[WP-RF]`, troppo costoso e libero per noi.
- **Terreno deformabile d'epoca**: *Magic Carpet* (Bullfrog, 1994) modificava il terreno con gli incantesimi in un
  motore software **[M]** `[WP-MC]`; *Scorched Earth* e *Worms* in 2D. Sono la prova che una heightmap modificabile sta
  nel «tetto estetico» 1993–95.
- **Moderni**: *Teardown* (2020) distrugge tutto a voxel **[M]** *n.v.*: troppo per il nostro stile, ma conferma che i
  giocatori leggono la distruzione come persistenza.
- **Macerie come oggetti**: cumuli di 4–20 poligoni piatti con colore della rampa del materiale; detriti piccoli
  spariscono dopo 30–120 s, quelli grandi restano.

### 8.8 Ciclo di palette

- Animare fiamme lontane, luci intermittenti, acqua in movimento con la rotazione di pochi indici (dossier 10 §2.9).
- Limite: il ciclo è globale; per fiamme diverse si usano 2–3 sotto-rampe sfasate.

### 8.9 Budget

| Voce | Budget proposto | Costo stimato | Conf. |
|---|---|---|---|
| Particelle-punto | 4000 | < 0,3 ms | [B] |
| Particelle 3D con fisica | 1500 | 0,2–0,5 ms CPU | [B] |
| Billboard a retino (pixel coperti) | ≤ 2 schermi (600 000 pixel) | 0,5–1,5 ms | [B] |
| Sprite animati | 64 | basso | [B] |
| Nastri di scia | 32 attivi, 64 punti ciascuno | basso | [B] |
| Colonne di fumo | 16 vicine + quelle lontane come strisce | 0,5 ms | [B] |
| Luci locali | 16 | per vertice | [B] |
| Timbri di cratere visibili in alta risoluzione | 200 | suddivisione locale | [B] |

**Priorità**: quando il budget si esaurisce si tagliano prima le particelle estetiche più lontane, mai gli effetti che
portano informazione (scia del missile, fumo dal bersaglio, lampo del colpo) **[B]** (PROPOSTA).

---

## 9. Implicazioni per il gioco

### 9.1 File dati

Formato testuale documentato, compilato in binario (come dossier 09 §9.1). Ogni valore porta fonte e confidenza.

    dati/
      esplosivi.toml        nome, RE pressione e impulso, RBE (acqua), √2E di Gurney, B di Mott, colore del fumo
      testate/<arma>.toml   C, M, t, d, forma, spoletta (istantanea, ritardi, prossimità), cono delle schegge,
                            sottomunizioni (numero, tipo, ellisse), penetratore (m, d, CRH)
      suoli.toml            S di Young, f_terreno del cratere, densità, colore della coltre, combustibile (stoppie...)
      materiali.toml        acciaio, alluminio, calcestruzzo (f_c′, armatura), muratura, legno: soglie e rampe
      componenti/<mezzo>.toml  componenti con volume, protezione, stati, processi, effetti visivi per stato
      strutture/<tipo>.toml    stati, grafo portante, soglie, tempi di riparazione, mesh per stato
      effetti/<effetto>.toml   tecnica (SP, PT, BB, NS...), rampa, durata, emissione, legame con la fisica
      incendi.toml          ṁ″ per combustibile, fuliggine, colore del fumo, propagazione per cella
      campagna/danni.toml   regole di persistenza e decadimento (§6.7), squadre di riparazione per nazione

### 9.2 Regole di persistenza

1. Tutto ciò che cambia la funzione o la geografia **si salva** (crateri, stati, relitti, incendi attivi, bombette).
2. Tutto ciò che è solo estetico e breve **non si salva** (particelle, lampi); si ricrea dal seme se serve.
3. I colori del terreno cambiati si salvano per cella in forma sparsa.
4. Il replay non salva gli stati: li **ricalcola** dagli ingressi e dal seme (visione §10.4).
5. Le riparazioni sono processi della campagna con risorse (squadre, materiale, tempo, meteo, attacchi successivi).

### 9.3 Costo di calcolo (STIMA [B])

| Voce | Costo |
|---|---|
| Valutazione di Kingery-Bulmash | < 1 µs |
| Esplosione con 50 componenti vicini e 128 raggi di schegge | 50–200 µs, una volta |
| Processi a tempo di un aereo danneggiato | < 5 µs per passo |
| Griglia di propagazione del fuoco (1000 celle attive a 1 Hz) | < 0,1 ms al secondo |
| Altezza del terreno con timbri (10 timbri vicini) | 0,1–0,3 µs per richiesta |

### 9.4 Vertical slice di Fulda 1986: KAB-500L sulla batteria I-HAWK

Missione «Porta aperta» (dossier 08 §4.9): HPI per primi. CEP 7 m (dossier 03). W_aria 159–324 kg, W_cratere 220–400 kg
(§2.2, conflitto sulla testata).

**Che cosa si vede** (STIMA [B] salvo i calcoli):
1. *t = −30 s*: punto laser invisibile a occhio; nel visore del Prizrak la croce sul radar.
2. *t = 0*: lampo bianco (2 frame), palla di fuoco di 11–14 m (2·W^(1/3)), anello di polvere che corre nel prato,
   colonna di terra bruna di 30–60 m che ricade in 3–5 s. Il fumo è nero-grigio (esplosivo, gasolio dei generatori).
3. *t = 0–2 s*: l'HPI colpito diventa relitto: antenna strappata, carrello ribaltato. Schegge su tutta la batteria: a
   50 m 0,5 schegge > 10 g per m² (CALCOLO §2.7): radar e shelter entro 50–100 m hanno buona probabilità di prendere
   colpi, i lanciatori a 100–150 m qualcuno.
4. *t = 2–60 s*: generatore colpito → gasolio in fiamme, colonna nera di 100–300 m; un missile su un lanciatore colpito
   può bruciare sulla rampa con fumo bianco denso; persone che si allontanano (se il mondo le rappresenta).
5. *Di notte*: il fuoco illumina la batteria per 100–300 m; dal TV del Prizrak la fiamma fiorisce.

**Che cosa resta**: cratere di 4,3–5,5 m × 1,1–1,4 m (contatto, §6.1); decal bruciato di 15–20 m; coltre scura di
2–3 diametri; relitto dell'HPI annerito; generatore che brucia 20–60 min e fuma per ore; buchi negli shelter vicini;
batteria **non operativa** finché l'HPI non è sostituito (dossier 04: ridondanza con due HPI). Nella campagna la
batteria si sposta (dossier 08 §4.6) lasciando relitti e crateri sulla vecchia posizione.

**Che cosa serve per la slice**: Kingery-Bulmash, Gurney/Mott semplificati, Young (solo suolo), modello di cratere,
componenti della batteria (PAR, CWAR, 2 HPI, 6 lanciatori, generatori, centro di controllo), relitti, un incendio di
pozza, colonne di fumo, luce locale, timbri di heightmap, salvataggio dello stato.

### 9.5 Casi di prova numerici (per i test automatici)

| # | Caso | Ingressi | Risultato atteso | Tolleranza | Conf. |
|---|---|---|---|---|---|
| 1 | Cratere di una FAB-500 in terreno agricolo, spoletta istantanea | W_cr = 250 kg, contatto, f = 1 | D = 5,0 m, H = 1,3 m | ±30% | [M] (Kinney-Graham) |
| 2 | Idem con ritardo, scoppio a 3 m | λ = 0,48 | D = 8,5 m, H = 2,8 m | ±15% | [M] `[RU-FAB]` |
| 3 | Idem, ritardo lungo, scoppio a 7 m | λ = 1,1 | camouflet: avvallamento 0,1–0,3 m | — | [B] |
| 4 | Sovrappressione a 20 m da una KAB-500L al suolo | W_aria = 159 / 324 kg | 76 / 123 kPa; impulso 421 / 653 kPa·ms; arrivo circa 25 ms | ±1% (formula) | [A] formula / [B] W |
| 5 | Idem in aria libera (scoppio sopra il suolo) | W/1,8 o Kinney-Graham | circa 62 kPa per 200 kg a 20 m (Kinney-Graham) | ±20% | [M] |
| 6 | BetAB-500ShP su una pista di 45 m | 424 kg, Ø 0,325 m, CRH 3, 257 m/s, S = 1,3 | percorso 1,8 m (attraversa la lastra); cratere apparente 4–5 m; area da riparare 8–9 m | ±20% | [A] Young / [M] dossier 03 |
| 7 | Taglio di una pista di 45 m | crateri di 9 m d'area riparabile; MOS 15,2 × 1524 m | nessun varco libero ≥ 15,2 m: bastano 2 crateri per linea di taglio (centri a circa 15 e 30 m, varchi di circa 10 m), 3 con margine; una linea ogni < 1524 m: su 3000 m almeno 2 linee = **4–6 colpi perfetti**; con la dispersione reale 8–12 per linea (dossier 03 §7) | — | CALCOLO / [B] |
| 8 | Riparazione di quella pista | 6 crateri piccoli, 3 squadre | 2 crateri per squadra: 100 min; MOS riaperta in circa 2–3 h con ricognizione e bonifica | ±30% | [A] `[AFPAM]` / [B] organizzazione |
| 9 | Schegge di FAB-500 a 100 m | 10 g, v₀ 1700 m/s, k = 0,005 | v ≈ 420–480 m/s; energia ≈ 1 kJ (> 79 J) | ±30% | [B] |
| 10 | Incendio di un serbatoio di 20 m | cherosene, vento 5 m/s | Q ≈ 530 MW, fiamma 25 m, colonna ≈ 960 m | ±30% | [M] |
| 11 | Perdita idraulica | foro 2 mm, 21 MPa, 30 L | impianto vuoto in circa 72 s | ±20% | [A] fisica |
| 12 | Patriot A/B a 50 m dal Prizrak, 8 km | 20 000 × 2 g, fascia ±10° | ≈ 3,7 schegge/m²; v ≈ 1200 m/s | ±50% | [B] |
| 13 | Edificio in muratura a 20 m da 159 kg | Jarrett | al limite tra Cb (R ≤ 19 m) e Ca: tetto danneggiato, forse inabitabile | — | [M] |
| 14 | Replay | stessa partita, stesso seme | stati, crateri e pezzi identici bit a bit | 0 | PROPOSTA |

---

## 10. Numeri per il motore (tabelle compatte)

### 10.1 Formule da codificare

| Grandezza | Formula | Conf. |
|---|---|---|
| Distanza scalata | Z = R/W^(1/3) | [A] |
| Pressione al suolo | Kingery-Bulmash (§2.4) | [A] |
| Aria libera | Kingery con W/1,8 o Kinney-Graham | [M] |
| Quota | Sachs (§2.3) | [M] |
| Correzione d'involucro | W = C·(0,6 + 0,4/(1 + 2M/C)) | [M] |
| Velocità delle schegge | Gurney cilindro (§2.7) | [A] |
| Numero di schegge | Mott (§2.7) | [M] |
| Rallentamento | v = v₀·exp(−x/L), L = 2m/(C_d·ρ·A) | [A] forma / [B] k |
| Penetrazione | Young (§2.9) | [A] |
| Cratere | §6.1 | [M]/[B] |
| Edifici | Jarrett (§2.6) | [M] |
| Perdite | ṁ = C_d·A·√(2ρΔp) | [A] |
| Fiamma | Heskestad | [M] |
| Pennacchio | Briggs | [M] |
| Palla di fuoco di carburante | D = 5,8·M^(1/3), t = 0,45·M^(1/3) | [M] |

### 10.2 Tabella compatta degli effetti (durate per il motore, STIMA [B])

| Effetto | Durata visibile | Distanza di visibilità di giorno | Di notte |
|---|---|---|---|
| Lampo d'esplosione | 1–3 frame | quanto la linea di vista | decine di km |
| Palla di fuoco (bomba 500 kg) | 0,2–0,5 s | 20–30 km | 50+ km |
| Colonna di terra | 3–6 s | 10–20 km | se illuminata |
| Fumo di un relitto di carro | 1–6 h | 10–20 km | bagliore 5–10 km |
| Colonna di un deposito | ore–giorni | 50–100 km | bagliore 30+ km |
| Scia di un HAWK | 20–60 s | 20–40 km | il motore acceso |
| Scia di un aereo colpito (fumo nero) | fino all'impatto | 10–30 km | solo il fuoco |
| Nebbia di carburante | finché perde | 2–5 km | con Luna 1–2 km |
| Bengala | pochi s | 10–20 km | 30+ km |
| Sbuffo di contraerea | 5–20 s | 5–10 km | lampo |

---

## 11. Lacune

1. **Polinomi di Kingery-Bulmash**: letti tramite un'implementazione pubblica di Swisdak, non sul rapporto (DTIC 403).
   Controllare almeno tre punti sul rapporto originale.
2. **Coefficienti di Kinney-Graham e di Sadovskij** e **RE** degli esplosivi: da memoria di letteratura, *n.v.*
3. **Testate sovietiche**: masse d'esplosivo in conflitto (FAB-500 M-62, KAB-500L, Kh-25ML); composizioni reali dei
   riempimenti; spessori e diametri interni dei corpi (servono a Mott).
4. **Crateri**: nessuna tabella aperta per profondità di scoppio e terreno (le curve di Bull, Hankins, TM 5-855-1 non
   sono state lette). Il modello della §6.1 è tarato su tre fonti; da verificare su dati di crateri di bombe da 250–1000
   kg in suoli europei.
5. **Spolette sovietiche**: tempi di ritardo disponibili (AVU-E e simili) e regole d'impostazione per arma.
6. **Penetrazione della BetAB-500ShP** nel calcestruzzo e geometria del sollevamento della pista: solo cifre divulgative.
7. **Spessori degli hangar rinforzati** tedeschi e britannici di 3ª generazione; numero per base (anche dossier 03, 08).
8. **Vulnerabilità per componenti** di HAWK, Patriot, carri e aerei NATO: nessun dato aperto; tutto [B].
9. **Tempi di combustione e classi di fumo** dei motori di Stinger, HAWK, Patriot, Roland, Rapier, R-73, Kh-58.
10. **Colore dei traccianti** sovietici per calibro (fonti in conflitto); traccianti del Gepard.
11. **Fumo dei motori** NATO e sovietici: solo forum e una fonte secondaria per il J79.
12. **Durata dei bengala** sovietici e del LUU-2; luminosità reale degli incendi (manca una misura per la §7.13).
13. **Boil-over**: velocità dell'onda di calore e combustibili dei depositi NATO del 1986 (JP-4 o già F-34?).
14. **Tempi di riparazione** di ponti e reti nella dottrina NATO e del genio sovietico; repair kit europei (la tabella USAF
    è del 1997).
15. **Categoria B a 30 minuti** e definizioni delle categorie di uccisione degli aerei: da verificare su Ball.
16. **Estinzione del fumo** nel visibile e nell'IR (anche lacuna del dossier 07).
17. **Riferimenti grafici d'epoca**: nessuna analisi tecnica letta di come *EF2000*, *Falcon 3.0* e *Strike Commander*
    disegnavano esplosioni e fumo, oltre al dossier 10.

---

## 12. Bibliografia

*Nota del 2026-12-04:* le sigle citate nelle correzioni «secondo il dossier 29 §1» (per esempio `MIS-R27`, `AB-KAB500L`)
sono nella bibliografia del dossier 29 (§16), non qui.

**Esplosioni in aria e scalature**
- **[SWIS94]** M. M. Swisdak Jr., *Simplified Kingery Airblast Calculations*, NSWC Indian Head, agosto 1994, DTIC
  ADA526744. https://apps.dtic.mil/sti/pdfs/ADA526744.pdf (403 alla lettura automatica)
- **[KB-PY]** pacchetto Python `kingery-bulmash` 1.0.1 (licenza MIT), implementazione dei polinomi di [SWIS94] in unità
  metriche. https://pypi.org/project/kingery-bulmash/ (sorgente letto: `kingery_bulmash.py`)
- **[KG85]** G. F. Kinney, K. J. Graham, *Explosive Shocks in Air*, Springer 1985. Non consultato: formula e crateri
  tramite [AMB-1332].
- **[SAD]** M. A. Sadovskij, formule empiriche della sovrappressione (manuali russi di esplosivistica). Non consultato
  direttamente.
- **[GD77]** S. Glasstone, P. J. Dolan, *The Effects of Nuclear Weapons*, 1977 (fenomenologia dell'onda d'urto e soglie
  a fase lunga). https://www.atomicarchive.com/resources/documents/effects/glasstone-dolan/index.html
- Fisher (1953) per la correzione d'involucro e Jarrett (1968) per le distanze di danno agli edifici: forme note dalla
  letteratura della sicurezza e dei manuali di protezione, non consultate sull'originale.

**Schegge e penetrazione**
- **[WP-GUR]** «Gurney equations», Wikipedia (con fonti: Gurney 1943, Cooper). https://en.wikipedia.org/wiki/Gurney_equations
- **[MOTT-SC]** articolo con tabella di costanti di Mott e di Gurney (Composizione B 2,7026 kg^½·m^(−7/6)).
  https://www.scik.org/index.php/eml/article/download/3944/1856
- **[MOTT-AR]** tabella di costanti di Mott in unità anglosassoni (Mecánica Computacional).
  https://amcaonline.org.ar/ojs/index.php/mc/article/download/6383/6418
- **[YOUNG97]** C. W. Young, *Penetration Equations*, SAND97-2426, Sandia 1997 (App. A in SI). https://www.osti.gov/biblio/562498 ;
  copia: https://digital.library.unt.edu/ark:/67531/metadc697639/m2/1/high_res_d/562498.pdf

**Crateri e terreno**
- **[AMB-1332]** R. D. Ambrosini, B. M. Luccioni et al., «Craters produced by explosions above the soil surface»,
  *Mecánica Computacional* (con Kinney-Graham D = 0,8·W^(1/3) e tabelle a 0,5 e 1 m).
  https://amcaonline.org.ar/ojs/index.php/mc/article/view/1332
- **[RU-FAB]** dati divulgativi concordi sul cratere della FAB-500 a 3 m (8–8,5 × 3 m): https://cyclowiki.org/wiki/ФАБ-500 ;
  https://fakty.com.ua/ru/ukraine/20240320-fab-500-harakterystyky-bomby-ta-czikavi-fakty/
- **[UND-BOMB]** «Bombscapes of war and soil», *Undark*, 2016 (crateri del Laos ancora presenti dopo 40 anni).
  https://undark.org/2016/09/20/bombscapes-of-war-and-soil/

**Strutture, piste, incendi**
- **[AFPAM]** Air Force Pamphlet 10-219 Vol. 4, *Rapid Runway Repair Operations*, 1° aprile 1997.
  https://www.tehnomil.net/wp-content/uploads/2018/11/afpam10-219v4.pdf
- **[AFMAN-HAS]** AFMAN 14-1182 (WBDG), *Hardened Aircraft Shelters*. https://stg.wbdg.org/FFC/AF/AFMAN/141182_Hardened_Aircraft_Shelters.pdf
- **[SP-HAS]** dimensioni delle tre generazioni di HAS (Secret Projects). https://www.secretprojects.co.uk/posts/931230/
- **[WP-BOIL]** «Boilover», Wikipedia. https://en.wikipedia.org/wiki/Boilover
- **[WP-TACOA]** «Tacoa disaster», Wikipedia. https://en.wikipedia.org/wiki/Tacoa_disaster
- **[WP-THANH]** «Thanh Hóa Bridge», Wikipedia. https://en.wikipedia.org/wiki/Thanh_H%C3%B3a_Bridge
- Heskestad (altezza di fiamma), Babrauskas (velocità di combustione), Briggs (risalita dei pennacchi), Roberts (palle
  di fuoco), curve di Bowen (lesioni da soffio): formule classiche della sicurezza antincendio e dell'atmosfera, *n.v.*

**Armi antiaeree, sopravvivenza degli aerei**
- **[DS-PAT]** A. Parsch, «MIM-104 Patriot», *Directory of U.S. Military Rockets and Missiles*. https://designation-systems.net/dusrm/m-104.html
- **[DSIAC]** DSIAC, «Estimating Endgame Effectiveness of Air-to-Air Missiles». https://dsiac.dtic.mil/articles/estimating-endgame-effectiveness-of-air-to-air-missles-an-overview-of-the-major-tools-and-techniques/
- R. E. Ball, *The Fundamentals of Aircraft Combat Survivability Analysis and Design*, AIAA (categorie di uccisione,
  hydrodynamic ram). Non consultato direttamente.
- **[GS-CBU72]** GlobalSecurity, «CBU-72 / BLU-73/B Fuel/Air Explosive». https://www.globalsecurity.org/military/systems/munitions/cbu-72.htm
- **[WP-KC]** «Kim Campbell (pilot)», Wikipedia (A-10 rientrato in reversione manuale, 2003). https://en.wikipedia.org/wiki/Kim_Campbell_(pilot)

**Effetti visivi: propellenti, traccianti, motori**
- **[MSIAC]** NATO MSIAC, «O-100 Reduced Vulnerability Minimum Smoke Propellants for Tactical Rocket Motors».
  https://www.msiac.nato.int/publication/o-100-reduced-vulnerability-minimum-smoke-propellants-for-tactical-rocket-motors/
- **[PAT-SM]** brevetto USA 6 066 213, «Minimum smoke propellant composition» (classi AA/AC, fumo primario e
  secondario). https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6066213
- **[WP-TRACER]** «Tracer ammunition», Wikipedia. https://en.wikipedia.org/wiki/Tracer_ammunition
- **[CA-TRACER]** CombatAce, «AAA tracer color» (forum). https://combatace.com/forums/topic/101037-aaa-tracer-color
- **[SAS-F4]** Special Aircraft Service, discussione sul fumo del J79. https://sas1946.com/main/index.php/topic,49144.0.html
- **[FOR-RD33]** discussioni sul fumo dell'RD-33 (forum War Thunder e Bharat Rakshak). https://forum.warthunder.com/t/mikoyan-gurevich-mig-29-fulcrum-history-design-performance-dissection-part-1/28118?page=489

**Resa e giochi**
- **[FS-DOOMFIRE]** F. Sanglard, «How DOOM fire was done», 2018. https://fabiensanglard.net/doom_fire_psx/
- **[Q1-SRC]** id Software, codice sorgente di *Quake* (GPL), `r_part.c` (rampe di palette delle particelle).
  https://github.com/id-Software/Quake
- **[WP-RF]** «Red Faction (video game)», Wikipedia. https://en.wikipedia.org/wiki/Red_Faction_(video_game)
- **[RFW-GEO2]** «Geo-Mod 2.0», Red Faction Wiki. https://www.redfactionwiki.com/wiki/GeoMod_2.0
- **[WP-MC]** «Magic Carpet (video game)», Wikipedia. https://en.wikipedia.org/wiki/Magic_Carpet_(video_game)

**Progetto**
- `docs/04_catalogo_mezzi_e_armi.md` §2b–2c; dossier 01 (RCS), 02 (sensori), 03 (armi), 04 (difesa NATO), 06 (radar,
  chaff, bengala, guida), 07 (meteo, scie, termico, luce), 08 (teatri, slice), 09 (danni in volo), 10 (resa a 256
  colori).
- **[688-07]** `melchior-688/docs/ricerca/07_danni_affondamento_esplosioni.md`: metodo, colore del fumo (§4.3), incendi
  (§4.2), esplosioni in acqua (§1–2, §11.2).
