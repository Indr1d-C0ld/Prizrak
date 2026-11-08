# 31 — Effetti, materiali e contromisure: frammenti contro materiali, incendi, danno a componenti, bengala, chaff, meteo (dossier per «Prizrak»)

> Ricerca A3 del programma «armi, balistica e danno» (`docs/07_progetto_armi_e_balistica.md` §4, §6), compilata l'8/11/2026.
> Serve ai nodi 73 (balistica comune), 74 (effetti e danno unificati) e 79 (contromisure). Livello di dettaglio da
> simulatore di gioco (07 §2): leggi pubbliche e tabelle per far comportare bene il gioco, nessun progetto di testate,
> spolette o cercatori.
>
> **Completa e non ripete:** il dossier 16 (scoppio, Gurney e Mott, Young, crateri, incendi di pozza, boil-over, catene
> causali degli aerei), il 27 (struttura, fatica, danno a stadi del Prizrak), il 06 (firme IR, trasmittanza, chaff,
> bengala, disturbo, guida), il 07 (meteo, laser, vento sulle bombe). Rimandi nella forma «16 §2.7».
>
> **Un pezzo è sospeso.** La ricerca sulle cariche cave delle sottomunizioni (§3) è stata **bloccata da un filtro di
> sicurezza**. Come chiede il piano (07 §2), quel pezzo si ferma e va riferito all'utente: non l'ho riformulato, diviso
> o spostato. Il §3 dice solo che cosa resta valido e che cosa manca.

---

## 0. Convenzioni

- **Unità** SI, come nel 16. Le formule americane (THOR) sono riportate nelle loro unità e poi convertite; le tabelle
  del §2 sono già in mm, g e m/s.
- **Confidenza:** **[A]** formula o dato letto in questa sessione sull'originale, oppure due fonti indipendenti concordi;
  **[M]** una sola fonte affidabile, oppure formula classica non riletta (*n.v.*); **[B]** stima, forum, deduzione.
  **STIMA**, **PROPOSTA DI GIOCO** e **CALCOLO** come nel 16 §0. I CALCOLI sono di questa sessione, con lo script
  `calcoli.py` nello scratchpad (non nel progetto): la loro confidenza è quella degli ingressi.
- **Sigle delle fonti** fra parentesi quadre, es. `[THOR47]`. Elenco al §10, con che cosa è stato scaricato e da dove.
- **Determinismo.** Tutto ciò che qui è una probabilità va letto come nel 16 §4.5 e nel 27 §4: un solo
  u = hash(seme, oggetto, componente, canale, n° evento) per processo, nessuna estrazione per passo. Dove si può, il
  casuale si sostituisce con un **campionamento per quantili** (§2.1).

---

## 1. Sintesi: che cosa si aggiunge al motore

| Fenomeno | Modello proposto | Fonte | Conf. |
|---|---|---|---|
| Schegge: numero e masse | Mott (16 §2.7), **campionato per quantili** invece che a caso | `[MOTT-SC]`, CALCOLO | [M] formula / PROPOSTA |
| Schegge contro metalli | **Equazioni THOR** del 1961: limite balistico V50 e velocità residua, per acciaio dolce e duro, alluminio 2024, titanio, magnesio | `[THOR47]` | **[A]** |
| Schegge contro calcestruzzo, mattoni, legno, terra, sacchetti | **Spessore equivalente in acciaio** tarato sulla tabella di protezione dell'FM 5-103 (1985) | `[FM5-103]` | [M] tabella / [B] fattori |
| Vetro | soglia di rottura per soffio (16 §2.6) + vetro come strato debole | 16, STIMA | [B] |
| Cariche cave delle sottomunizioni | **sospeso** (filtro di sicurezza): resta il 16 §2.8 | — | — |
| Incendi di mezzi | innesco per perforazione tarato su una prova pubblica del 1979 (A-10 contro carri M-47) | `[NPS80]` | [M] |
| Munizioni nel fuoco | cottura in decine di secondi–minuti; caso *Forrestal* 1967: bomba esplosa dopo circa 94 s | `[NASA-FOR]` `[WP-FOR]` | [A] tempo / [B] resto |
| Incendi di bosco e campo | Rothermel (smorzamento per umidità, vento, pendio) con i 13 modelli di Anderson | `[ROTH72]` `[AND82]` | **[A]** |
| Edifici | innesco per flusso radiante, tempi a stadi | letteratura antincendio *n.v.* | [M]/[B] |
| Danno a componenti | area vulnerabile Σ A·P(k\|h), stati e processi a tempo (16 §4, 27 §4) | `[NAP-SURV]`, `[NOVAK]` (27) | [M] metodo / [B] numeri |
| Bengala | massa, durata, quota d'impiego del PPI-26; efficienza radiante delle MTV misurata; intensità media CALCOLO | `[YUGO-PPI]` `[CEJEM25]` | [A]/[M] dati, [B] intensità |
| Cercatori IR contro bengala | baricentro nel campo (06 §6.7) + classi di contro-contromisure per generazione | 06, `[GS-FLR]`, `[ASAT]` | [M] principio / STIMA |
| Chaff | fasci da ~150 g e ~5 milioni di fibre, caduta 0,3 m/s; σ della nube dal 06 §6.6 | `[NRL-CHAFF]` | **[A]** |
| Meteo sull'IR | pioggia `γ = 1,076·R^0,67` dB/km; neve (ITU *n.v.*); nubi da contenuto d'acqua | `[IIUM]` `[ITU-1814]` | [M] |
| Vento sui proietti | regola del ritardo (lag) | balistica esterna classica *n.v.* | [M] |
| Temperatura dei motori a razzo | tempo di combustione ±10–15% fra −40 e +60 °C | brevetto USA `[PAT-6086692]` | [M]/STIMA |

---

## 2. Frammenti contro materiali

### 2.1 Gurney e Mott: complementi al 16 §2.7

Il 16 §2.7 ha già Gurney (velocità iniziale), Mott (numero e masse), il rallentamento esponenziale e la soglia di 79 J.
Qui tre aggiunte.

**a) Campionamento per quantili (PROPOSTA DI GIOCO).** La legge di Mott è N(>m) = N₀·exp(−√m/M_A). Rovesciata, la
scheggia di posto i (la più grande è i = 1) ha massa

    √m_i = M_A · ln(N₀ / i)          [M] (algebra sulla legge di Mott del 16 §2.7)

Così il motore non estrae masse a caso: per un ventaglio di K raggi (16 §3.1 propone 32–256) si prendono K quantili della
distribuzione, ognuno col peso del numero di schegge che rappresenta. Stessa bomba, stesse schegge, nessun numero
casuale. La direzione dei raggi (fascia laterale ±10–15°, 16 §2.7) può essere uguale per tutte le armi della stessa
forma e ruotata col seme del solo evento.

**b) Forma delle schegge.** Il 16 usa A = k·m^(2/3) con k = 0,0045–0,005 m²/kg^(2/3). Un **cubo d'acciaio** che rotola
ha area media presentata pari a un quarto della superficie: A = 1,5·L² con L = (m/ρ)^(1/3), cioè **k = 0,0038**
(CALCOLO, [A] geometria: l'area media presentata di un corpo convesso è S/4). Le schegge naturali sono più piatte e
irregolari, quindi k più alto: il valore del 16 resta buono **[B]**. THOR (§2.2) usa proprio l'area media presentata.

**c) Velocità lungo il corpo.** Gurney vale per la parte cilindrica; ogiva e fondello lanciano pezzi più lenti e più
grossi. PROPOSTA: 0,7–0,8 × V₀ per i coni d'estremità, che sono già più radi (16 §2.7) **[B]**. Nessuna dipendenza fra
massa e velocità iniziale: in Gurney tutte le schegge della fascia partono uguali **[A]**.

### 2.2 Schegge contro metalli: le equazioni THOR (1961)

Il Project THOR (Ballistic Analysis Laboratory della Johns Hopkins, rapporto n. 47, aprile 1961) ha raccolto le prove del
Ballistic Research Laboratory con
schegge d'acciaio SAE 1020 (cilindri corti e cubi su cilindro, 5–825 grani) contro lastre di vari metalli, fino a
12 000 ft/s con cannoni a gas leggero. Ne vengono formule empiriche per il **limite balistico** V50 (la velocità a cui la
lastra viene perforata nel 50% dei colpi) e per la **velocità residua** dopo la perforazione **[A]** `[THOR47]`. Sono
le stesse che i manuali di sopravvivenza degli aerei usano ancora per le stime di primo ordine `[SURV-MON]`.

**Forma per schegge compatte** (tabelle V e VII di `[THOR47]`; e = spessore in pollici, m = massa della scheggia in
grani, θ = obliquità, V in ft/s; 1 g = 15,43 grani, 1 ft/s = 0,3048 m/s):

    V50 = 10^c₁ · e^α₁ · m^β₁ · (sec θ)^γ₁
    V_r = V_s − 10^c · e^α · m^β · (sec θ)^γ · V_s^λ

| Bersaglio (densità, durezza) | c₁ | α₁ | β₁ | γ₁ | c | α | β | γ | λ |
|---|---|---|---|---|---|---|---|---|---|
| Acciaio omogeneo dolce (7,77 t/m³, BHN ~150) | 4,608 | 0,906 | −0,359 | 1,286 | 4,520 | 0,889 | −0,352 | 1,262 | 0,019 |
| Acciaio omogeneo duro (BHN ~380) | 4,685 | 0,906 | −0,359 | 1,286 | 4,596 | 0,889 | −0,352 | 1,262 | 0,019 |
| Alluminio 2024-T3/T4 (2,77 t/m³) | 4,276 | 0,903 | −0,339 | 1,098 | 4,872 | 1,029 | −0,386 | 1,251 | −0,139 |
| Titanio (Ti-6Al-4V) | 4,753 | 1,325 | −0,431 | 1,643 | 3,960 | 1,103 | −0,359 | 1,369 | 0,167 |
| Magnesio (AZ92) | 4,226 | 1,004 | −0,406 | 0,966 | 4,596 | 1,092 | −0,442 | 1,050 | −0,087 |
| Acciaio cementato (face-hardened) | 5,178 | 1,191 | −0,603 | 1,747 | 2,931 | 0,674 | −0,341 | 0,989 | 0,434 |

Tutti **[A]** `[THOR47]`, letti sulla scansione, che in alcuni punti è rovinata: gli esponenti α, γ e λ sono stati
controllati contro le tabelle gemelle (IV e VI), che li ripetono. **Campi di validità [A]** (tabella II di `[THOR47]`): acciaio
0,8–25 mm, 180–3700 m/s, 0–70°; alluminio 0,5–51 mm, **370**–3350 m/s, 0–80°; titanio 1–30 mm; schegge 0,3–53 g. Fuori
campo la formula è un'estrapolazione **[B]**.

**Spessore perforato** (CALCOLO, incidenza normale, scheggia compatta):

| Scheggia | Bersaglio | 300 m/s | 600 | 900 | 1200 | 1500 | 1800 |
|---|---|---|---|---|---|---|---|
| 0,5 g | acciaio dolce | 0,9 mm | 2,0 | 3,2 | 4,4 | 5,6 | 6,8 |
| 2 g | acciaio dolce | 1,6 | 3,5 | 5,5 | 7,5 | 9,6 | 11,8 |
| 10 g | acciaio dolce | 3,1 | 6,6 | 10,4 | 14,3 | 18,2 | 22,3 |
| 50 g | acciaio dolce | 5,8 | 12,6 | 19,6 | 27,0 | 34,5 | 42,2 |
| 2 g | alluminio 2024 | (3,5) | 7,5 | 11,8 | 16,2 | 20,8 | 25,4 |
| 10 g | alluminio 2024 | (6,4) | 13,8 | 21,6 | 29,7 | 38,0 | 46,5 |
| 10 g | titanio | 6,1 | 10,4 | 14,1 | 17,5 | 20,7 | 23,8 |

Fra parentesi: fuori dal campo di THOR. A 45° lo spessore scende di circa il 40% (10 g in acciaio: 8,7 mm a 1200 m/s
invece di 14,3; CALCOLO).

**Velocità residua** (CALCOLO): una scheggia da 10 g che passa 6 mm d'acciaio esce a 150 m/s se arrivava a 700, a
640 m/s se arrivava a 1200, a 1240 m/s se arrivava a 1800. Una da 2 g che passa 3 mm di alluminio perde 200–250 m/s.
**Strati in serie** (pannello, struttura, serbatoio, componente): si applica THOR a ogni strato con la velocità
residua del precedente **[A]** per il metodo (`[THOR47]` §1, scopo 7: «capacità residua di perforazione»).

**Correzione al 16 §2.7.** La regola di gioco del 16 («10 g a 1500 m/s attraversa 8–10 mm, a 500 m/s 2–3 mm») è
**troppo bassa di circa due volte** rispetto a THOR (18 mm e 5 mm). Le schegge naturali delle bombe sono meno compatte dei
cilindri di THOR: con un'area media del 20–30% più grande si perfora il 20–25% in meno, perché nella forma generale di
THOR conta il prodotto e·A **[A]** per la forma, **[B]** per l'area. PROPOSTA: THOR con l'area vera della scheggia
(forma generale, tabelle IV e VI di `[THOR47]`, in fondo al §10.1) al posto della regola.

**Che cosa vuol dire per il gioco (CALCOLO):**
- il rivestimento di un aereo (alluminio 1–2 mm) non ferma niente che arrivi sopra 200 m/s: conta ciò che sta dietro;
- un camion (lamiera 1–2 mm, cabina) è trasparente alle schegge da 2 g fino a centinaia di metri;
- un cingolato d'alluminio con 30–40 mm (tipo M113, `[WP-M113]` [M]) ferma le schegge da 10 g sotto circa 1000 m/s e
  quelle da 2 g quasi sempre; le grosse (50 g e oltre) a pochi metri lo passano;
- un carro (acciaio da 40–200 mm, ancora più sul fronte) è immune alle schegge salvo cingoli, ottiche, antenne,
  canna e tetto vicinissimo al punto di scoppio;
- l'alluminio vale circa **0,75 volte l'acciaio a pari massa per m²** (CALCOLO su THOR, 0,73–0,76): a pari peso
  protegge un po' meno, a pari spessore la metà.

### 2.3 Schegge contro calcestruzzo, mattoni, legno, terra, vetro

Per i materiali non metallici non c'è un THOR pubblico letto in questa sessione (THOR annunciava rapporti sui
materiali non metallici: `[THOR47]` §1, non trovati). Le formule di penetrazione delle schegge nel calcestruzzo dei
manuali di protezione (UFC 3-340-02, TM 5-855-1) non si sono potute scaricare (§10.3). Si usa allora la **tabella di
protezione dell'FM 5-103** dell'esercito americano, 10 giugno 1985, pubblicazione libera: spessore di materiale che
protegge da schegge e soffio di un colpo che scoppia a **50 piedi (15 m)** `[FM5-103]` p. 3-13.

| Materiale (pollici) | mortaio 82 | mortaio 120 | razzo 122 | granata 122 | granata 152 | bomba 100 lb | 250 lb | 500 lb | 1000 lb |
|---|---|---|---|---|---|---|---|---|---|
| Muratura in mattoni | 4 | 6 | 6 | 6 | 8 | 8 | 10 | 13 | 17 |
| Calcestruzzo | 4 | 5 | 5 | 5 | 8 | 8 | 10 | 15 | 18 |
| Calcestruzzo armato | 3 | 4 | 4 | 4 | 5 | 7 | 9 | 12 | 15 |
| Legname | 8 | 12 | 12 | 12 | 14 | 15 | 18 | 24 | 30 |
| Sacchetti di terra, ghiaia, sabbia, argilla | 8–10 | 16–18 | 16–18 | 16–18 | 18–20 | 20–30 | 20–40 | 30–40 | 40–60 |
| Parapetto di sabbia sciolta | 10 | 18 | 18 | 18 | 24 | 24 | 36 | 36 | 48 |
| Neve battuta | 60 | 60 | 60 | 60 | 60 | — | — | — | — |

**[M]**: tabella letta su una scansione di qualità mediocre; le cifre della riga del calcestruzzo sono incerte di una
unità. Note della fonte **[A]**: valori **da raddoppiare se il materiale è saturo d'acqua**; dove manca il valore il
materiale «non è raccomandato». Il testo aggiunge **[A]**: l'acciaio vale circa **sei volte** il calcestruzzo contro
proiettili non deformabili di piccolo e medio calibro; il calcestruzzo colpito **si sfoglia sul retro** (scabbing) e i
pezzi uccidono; le schegge arrivano prima del soffio e indeboliscono il calcestruzzo, che poi il soffio rompe; la terra
umida si fa penetrare **di più** di quella asciutta.

**Fattori d'equivalenza per il motore** (PROPOSTA DI GIOCO, tarata sulla tabella e sul rapporto 1:6 acciaio–calcestruzzo):
lo spessore di un materiale si converte in **millimetri d'acciaio dolce equivalente** dividendo per f, e poi si usa
THOR per l'acciaio.

| Materiale | f (mm di materiale per 1 mm d'acciaio) | Base | Conf. |
|---|---|---|---|
| Acciaio dolce | 1 | THOR | [A] |
| Acciaio da corazza (duro) | 0,95 contro schegge (THOR: solo c più alto) | `[THOR47]` | [A] |
| Alluminio 2024 / 5083 | 2,1 (a pari spessore) | CALCOLO su THOR | [A] 2024 / [B] 5083 |
| Calcestruzzo armato | 4,5 | tabella (armato ≈ 0,8 × semplice) | [B] |
| Calcestruzzo semplice, mattoni, pietra | 6 | `[FM5-103]` testo e tabella | [M] |
| Legno (travi, tronchi) | 11 | tabella (legno ≈ 1,8 × calcestruzzo) | [B] |
| Terra asciutta, ghiaia, sacchetti | 13 | tabella (≈ 2,2 × calcestruzzo) | [B] |
| Terra o sabbia sature | 26 | «raddoppiare se saturo» | [M] |
| Neve battuta | 50–70 | tabella | [B] |
| Vetro da finestra | 3 (ma si rompe prima: soffio a 1–5 kPa, 16 §2.6) | STIMA per densità (2,5 contro 7,85 t/m³) | [B] |

Ordine di grandezza di controllo (CALCOLO): una bomba da 500 lb a 15 m vuole circa 15 pollici di calcestruzzo, cioè 380 mm
→ 63 mm d'acciaio equivalente; per THOR 63 mm d'acciaio fermano una scheggia da 100 g fino a circa 2000 m/s e una da
200 g (fuori campo) fino a circa 1600 m/s: i pezzi grossi di una bomba da 250 kg. **Coerente** **[B]**.

**Vetro.** Due ruoli: (1) bersaglio fragile, rotto dal soffio a 1–5 kPa molto prima delle schegge (16 §2.6); (2)
**sorgente di schegge secondarie** verso l'interno: le schegge di vetro feriscono chi sta dietro le finestre fino alla
categoria D di Jarrett (16 §2.6) **[M]** principio / [B] distanza. Per il gioco basta: finestre rotte = stato del
corpo, più un danno alle persone nell'edificio entro la distanza D.

**Legno.** Oltre a fermare le schegge (f ≈ 11), il legno **prende fuoco**: un tetto di legno forato da schegge calde o
da incendiarie è un innesco (§4.5).

### 2.4 Che cosa colpisce che cosa (dietro il primo strato)

- **Persone**: 79 J (16 §2.7). Dietro una lamiera conta la velocità residua di THOR.
- **Serbatoi pieni**: colpo idrodinamico (16 §3.2): il foro d'uscita è più grande di quello d'ingresso.
- **Componenti** (motore, elettronica, tubi): una scheggia che ci arriva con energia residua sopra la soglia del
  componente lo colpisce; la probabilità che lo metta fuori uso è la P(k|h) del §5.
- **Rimbalzi**: oltre circa 70° d'obliquità la scheggia rimbalza (limite delle prove THOR, `[THOR47]` tab. II) **[M]**.

### 2.5 Numeri per il motore

| Grandezza | Valore | Conf. |
|---|---|---|
| THOR compatto, 6 materiali | tabella del §2.2 | [A] |
| Conversione unità | 1 g = 15,432 grani; 1 pollice = 25,4 mm; 1 ft/s = 0,3048 m/s | [A] |
| Area della scheggia | k = 0,0038 (cubo) – 0,005 (naturale) m²/kg^(2/3) | [A]/[B] |
| Fattori d'equivalenza in acciaio | tabella del §2.3 | [M]/[B] |
| Rimbalzo | obliquità > 70° | [M] |
| Quantili di Mott | √m_i = M_A·ln(N₀/i) | [M] |

---

## 3. Cariche cave delle sottomunizioni: **sospeso**

L'8/11/2026 la ricerca sulle penetrazioni delle sottomunizioni a carica cava contro corazze e tetti dei mezzi è stata
**bloccata da un filtro di sicurezza**. Secondo il piano (07 §2) il pezzo si ferma qui e lo decide l'utente. Non l'ho
riformulato, non l'ho diviso in domande più piccole e non ho usato i risultati di altre ricerche dello stesso
argomento, nemmeno quelli arrivati prima del blocco.

**Resta valido** il 16 §2.8: ordine di grandezza della carica cava, la PTAB-2,5M delle RBK con «circa 100 mm» [B], la
regola di gioco «un colpo sul tetto = probabilità alta di danno interno», l'aspetto della pioggia di lampi e le
bombette inesplose. Per il nodo 74 basta come **regola di gioco a tabella**: colpo diretto di sottomunizione sul tetto
di un mezzo → perforazione se il tetto è sotto la soglia della sottomunizione, poi i compartimenti del §5.2 sulla linea
del getto. **Manca** tutto ciò che renderebbe quella soglia un dato: va deciso dall'utente se cercarlo o tenere la regola.

---

## 4. Incendi, cotture ed esplosioni secondarie

### 4.1 I combustibili del teatro

| Combustibile | Chi lo usa nel 1986 | Punto d'infiammabilità | Conf. |
|---|---|---|---|
| Benzina | auto civili, alcuni mezzi leggeri | circa −40 °C: vapori infiammabili sempre | [M] |
| **JP-4 / F-40** (taglio largo) | aerei NATO dove non era ancora passato il JP-8; molti depositi | circa −20 °C: ullage infiammabile a temperatura ambiente | [M] *n.v.* |
| **JP-8 / F-34** (cherosene) | introdotto nelle basi NATO dal **1978**; USAF nel Regno Unito dal **1979**; «combustibile unico» NATO dal **1986** | ≥ 38 °C | [M] `[WP-JP8]` |
| Cherosene sovietico TS-1 / T-1 | aviazione sovietica | circa 28 °C | [B] *n.v.* |
| Gasolio (F-54, diesel) | carri, cingolati, camion, generatori | ≥ 55 °C | [M] *n.v.* |

Potere calorifico circa 43 MJ/kg per tutti; velocità di combustione delle pozze e fiamme: 16 §5.6. **Conseguenza di
gioco [M]:** con la benzina e il JP-4 basta una scintilla nei vapori; il gasolio e il JP-8 a freddo vogliono una fiamma
o una nebbia di goccioline (colpo idrodinamico, getto da un foro in pressione). Per il 1986 il deposito di una base
NATO in Germania può avere **l'uno o l'altro**: PROPOSTA DI GIOCO, F-34 nelle basi USAF e RAF, F-40 altrove, scritto nel
file del deposito.

### 4.2 Innesco per perforazione

Il 16 §3.2 dà, STIMA, 5–15% d'incendio per scheggia veloce sul gasolio e 20–40% sulla benzina o JP-4. Due appoggi
pubblici:

- **Prova del 19/9/1979** (NPS, *Combat Damage Assessment Team*, distribuzione libera) `[NPS80]` **[M]**: A-10 in dieci
  passaggi contro una compagnia simulata di dieci carri M-47 caricati con munizioni da 90 mm, gasolio, olio e manichini, a motori
  spenti. 1349 colpi da 30 mm, 243 impatti, **42 perforazioni** (17% degli impatti); **3 uccisioni catastrofiche, tutte
  da incendio di gasolio**, 5 carri immobilizzati; un solo carro ancora efficiente. Gli autori scrivono che il
  risultato è **prudente** per gli incendi, perché gasolio e olio erano freddi. CALCOLO: circa **0,07 uccisioni per
  perforazione** con gasolio freddo e munizioni incendiarie perforanti.
- **Prove britanniche degli anni '50** (DTIC ADA474293, solo sintesi letta) **[B]**: una volta perforata la corazza, il
  carro si perde per **incendio delle munizioni e perdite dell'equipaggio**, non per danno meccanico.

**Tabella di gioco** (STIMA [B], tarata sopra; per perforazione che attraversa il compartimento del combustibile):

| Proietto | Gasolio freddo | Gasolio caldo (motore acceso) | JP-8 | JP-4, benzina |
|---|---|---|---|---|
| Scheggia d'acciaio < 1000 m/s | 0,02 | 0,04 | 0,04 | 0,15 |
| Scheggia d'acciaio > 1000 m/s | 0,05 | 0,10 | 0,10 | 0,30 |
| Perforante incendiario (API), esplosivo incendiario (HEI) | 0,15 | 0,25 | 0,25 | 0,50 |
| Sottomunizione incendiaria, termite (16 §2.10) | 0,6 | 0,7 | 0,7 | 0,9 |

Serbatoi autosigillanti o con schiuma (A-10, F-16, F-15 in parte, 16 §4.7) **[M]**: incendio × 0,3 e perdita che si
chiude in 10–60 s. Serbatoio inertizzato con azoto (Su-24, 16 §4.3.3): niente esplosione dell'ullage.

### 4.3 Un mezzo in fiamme, minuto per minuto (STIMA [B])

| Tempo | Gasolio nel vano motore | Gasolio o munizioni nel vano equipaggio |
|---|---|---|
| 0–10 s | fumo, fiamma piccola; l'estintore fisso (Halon nei carri occidentali recenti, CO₂ o manuale nei vecchi) spegne nel 50–80% | lampo, fumo dai portelli; l'equipaggio esce in 5–15 s se vivo |
| 10 s–2 min | il fuoco cresce col gasolio che cola, fiamma 2–5 m (5 MW, 16 §5.6) | propellente delle cariche che brucia a vampate; le cariche si accendono a catena |
| 2–10 min | il fuoco passa al vano equipaggio (paratia) con probabilità 0,3–0,6 | **cotture** delle granate, irregolari (16 §3.2) |
| 10–60 min | relitto in fiamme; lo scafo d'alluminio dei cingolati **fonde** (5083: circa 600 °C) e collassa | esplosione delle munizioni con probabilità 0,2–0,5 (torretta spostata o proiettata nei carri a giostra, 16 §3.2) |

Un dettaglio pubblico che cambia la tabella: nel BMP-1 i **portelloni posteriori sono serbatoi** del gasolio, nel vano
della truppa `[WP-BMP1]` **[M]**: un colpo da dietro incendia il vano truppa più spesso che negli altri cingolati.

### 4.4 Munizioni nel fuoco (cottura)

- **Caso *Forrestal*, 29/7/1967** `[NASA-FOR]` `[WP-FOR]` **[A]** per il tempo: un incendio di carburante sul ponte
  investe bombe da 1000 libbre; la prima esplode **circa 94 s dopo** l'inizio del fuoco (le fonti dicono 1 min 34 s,
  1 min 36 s, 90 s). L'addestramento prevedeva **circa 10 minuti** di margine. Le bombe erano vecchie, a parete sottile.
  Lezione per il gioco: il margine non è una costante, e una bomba nel fuoco di carburante può scoppiare in un minuto e
  mezzo.
- **Regola di gioco** (STIMA [B], ancorata a *Forrestal*): una testata ad alto esplosivo avvolta da un incendio di
  carburante scoppia dopo un tempo lognormale con mediana **3 min** e 10% a **90 s**; dentro un fuoco di sola
  struttura o di legno, mediana 10–20 min. Il propellente delle cariche e dei razzi **brucia** a vampate e getta i
  pezzi a poche decine di metri, raramente detona **[M]**; le cartucce di piccolo calibro scoppiano senza pericolo
  oltre pochi metri **[M]** *n.v.*.
- **Missili sulla rampa** (HAWK, Roland, SA-6): motore acceso dal calore o da una scheggia, getto di fumo 5–25 s, a
  volte il missile parte senza guida (16 §3.2) **[B]**.
- **Depositi**: le distanze fra le cataste dei depositi di munizioni sono date dalle norme di sicurezza in forma
  scalata, D = K·W^(1/3) (W in libbre, D in piedi): fra igloo vicini K ≈ 1,25–6 secondo orientamento e terrapieni,
  perché uno scoppio non si propaghi subito agli altri; per gli edifici abitati K = 40–50 **[M]** *n.v.* (norme DoD
  6055.9, non scaricate). PROPOSTA DI GIOCO: cataste a distanza scalata ≥ K6 non si propagano per detonazione, ma il
  **fuoco** passa e le fa cuocere una dopo l'altra (16 §5.9, 5–20% al minuto): è l'esplosione «a rosario» che si vede da
  lontano per ore.

### 4.5 Edifici

- **Innesco del legno per irraggiamento**: circa **12,5 kW/m²** con fiamma pilota, **25–30 kW/m²** senza **[M]** *n.v.*
  (valori classici della sicurezza antincendio). Con la fiamma di Heskestad e il flusso di una pozza (16 §5.6) si
  ricava a che distanza un incendio accende una facciata di legno.
- **Stadi (STIMA [B])**: innesco → incendio di stanza → **flashover** in 3–10 min → pieno sviluppo 20–60 min → crollo del
  tetto di legno in 20–40 min dal flashover → braci per ore. Il fumo segue le classi del 16 §7.6 e del `[688-07]`.
- **Fulda e l'Assia hanno molte case a graticcio** (Fachwerk): struttura di legno e tamponamenti; bruciano più dei
  muri in mattoni pieni **[M]** (fatto noto dell'architettura locale) / [B] per la velocità. PROPOSTA: nei paesi del
  teatro la classe «muratura» del motore va divisa in «mattoni» e «graticcio», col graticcio che `brucia` più presto.
- **Da casa a casa**: per vicinanza (≤ 10 m) e vento; la distanza sopra dà il criterio fisico.

### 4.6 Boschi, campi, erba

**Modello di Rothermel** (USDA, 1972) **[A]** `[ROTH72]`: la velocità di propagazione dipende dal combustibile, dalla
sua umidità, dal vento e dal pendio. Per il gioco basta la forma ridotta:

    R = R₀(modello) · η_M(M_f/M_x) · (1 + φ_w + φ_s) / (1 + φ_w,rif)

- **Smorzamento per umidità** **[A]** `[ROTH72]`: η_M = 1 − 2,59·r + 5,11·r² − 3,52·r³, con r = M_f/M_x
  (umidità del combustibile morto / umidità di estinzione). CALCOLO: r = 0,2 → 0,66; 0,4 → 0,56; 0,8 → 0,40; **1 → 0**:
  sopra l'umidità di estinzione il fuoco non avanza.
- **Vento**: φ_w = C·U^B·(β/β_op)^(−E), con C = 7,47·exp(−0,133·σ^0,55), B = 0,02526·σ^0,54, E = 0,715·exp(−3,59·10⁻⁴·σ)
  (U in ft/min a mezza fiamma, σ rapporto superficie/volume in ft⁻¹) **[A]** `[ROTH72]` (eq. 50 per E). **Pendio**:
  φ_s = 5,275·β^(−0,3)·tan²φ **[A]** eq. 51.
- **I 13 modelli di combustibile di Anderson** **[A]** `[AND82]` tab. 1; velocità con combustibile morto all'8% e vento di
  8 km/h a mezza fiamma (CALCOLO da catene/ora):

| Modello | Che cosa | Umidità d'estinzione | Velocità | Fiamma | Nel teatro |
|---|---|---|---|---|---|
| 1 | erba corta | 12% | **26 m/min** | 1,2 m | prati, stoppie d'estate |
| 3 | erba alta | 25% | 35 m/min | 3,7 m | incolti, bordi delle piste |
| 2 | bosco rado con erba | 15% | 12 m/min | 1,8 m | margini del bosco |
| 6 | arbusti secchi, ramaglia | 25% | 11 m/min | 1,8 m | tagli recenti |
| 8 | lettiera chiusa di conifere | 30% | **0,5 m/min** | 0,3 m | abetaie e pinete fitte |
| 9 | lettiera di latifoglie | 25% | 2,5 m/min | 0,8 m | faggete d'autunno |
| 10 | bosco con sottobosco e legno a terra | 25% | 2,7 m/min | 1,5 m | boschi trascurati |
| 11 | ramaglia leggera di taglio | 15% | 2,0 m/min | 1,1 m | — |

- **Europa centrale** (PROPOSTA DI GIOCO, [B]): umidità del combustibile morto dall'umidità relativa e dalla pioggia
  delle ultime 48 h del meteo (07 §3); con pioggia recente r ≥ 1 quasi sempre e il bosco brucia solo a chiazze attorno
  al punto d'innesco (16 §5.9); d'estate secca i prati vanno a 10–30 m/min col vento.
- **Bengala come innesco**: un bengala che brucia per 10 s deve partire sopra circa **450 m** dal suolo per spegnersi in
  aria; i bengala che arrivano a terra accesi possono accendere la vegetazione `[GS-FLR]` **[M]**. Nel gioco: un bengala
  sparato basso d'estate è un incendio, e una traccia visibile (§6.6).

### 4.7 Esplosioni secondarie: il processo unico (PROPOSTA DI GIOCO)

Ogni oggetto con munizioni o carburante ha, finché brucia, un **tasso** h(t) di evento secondario:

    H += h(T_fuoco, tempo nel fuoco, tipo) · dt;  evento quando H ≥ −ln u     (27 §4)

con h dalla regola del §4.4 per le testate, dal 16 §5.9 per i depositi (5–20%/min), dal 16 §5.6 per il boil-over. Un
solo u per oggetto e numero d'evento: niente estrazioni a ogni passo, indipendente dal passo e dall'ordine.

### 4.8 Numeri per il motore

| Grandezza | Valore | Conf. |
|---|---|---|
| Innesco per perforazione | tabella del §4.2 | [B], tarata su [M] |
| Uccisioni per perforazione, 30 mm su carri a motori spenti | ≈ 0,07 | [M] `[NPS80]` |
| Cottura in fuoco di carburante | lognormale, mediana 3 min, 10% a 90 s | [A] *Forrestal* / [B] |
| Innesco del legno | 12,5 kW/m² con fiamma, 25–30 senza | [M] *n.v.* |
| Flashover / crollo del tetto | 3–10 min / 20–40 min dopo | [B] |
| Rothermel η_M, φ_w, φ_s | §4.6 | [A] |
| Modelli di Anderson | tabella del §4.6 | [A] |
| Distanza scalata fra cataste | K ≈ 1,25–6 (ft/lb^(1/3)) | [M] *n.v.* |

---

## 5. Danno progressivo a componenti, mezzi e aerei

### 5.1 Il metodo pubblico

- **Vulnerabilità** di un bersaglio a un colpo: P(k|h) = A_v / A_p, con l'area vulnerabile **A_v = Σ A_p,i · P(k|h)_i**
  sui componenti critici **[M]** `[NAP-SURV]` `[JPSRA13]`. Un componente non critico diventa critico se il suo guasto
  ne danneggia uno critico (danno a cascata: carburante → fuoco → struttura) **[M]** `[NAP-SURV]`.
- **Categorie per tempo** (KK, K, A, B, C; 16 §4.1, 27 §3) per gli aerei; **M, F, K** per i mezzi (16 §3.1).
- **Unici numeri pubblici di P(k|h) per componente** trovati nel progetto: A-20 della seconda guerra mondiale, motore
  0,3, attuatore 0,35, circuito idraulico 0,5 **[M]** `[NOVAK]` (dossier 27 §3). Le tabelle dei programmi di
  vulnerabilità moderni non sono pubbliche (16 §11, lacuna 8): **tutto il resto qui è STIMA**, tarata su quei pochi punti
  e sui casi pubblici (§4.2, 16 §4.7, 27 §3).

**Come lo usa il motore (PROPOSTA DI GIOCO).** Per ogni raggio di schegge (§2.1) o proietto: (1) componenti incontrati
lungo la linea, in ordine; (2) THOR strato per strato con gli spessori equivalenti (§2.3); (3) a ogni componente
raggiunto con energia sopra soglia, P(k|h) del componente → stato; (4) gli stati avviano i processi a tempo (16 §4.3,
27 §4). **Danno progressivo** = due cose: i colpi si **sommano** (un componente «danneggiato» colpito di nuovo passa a
«perso» con P(k|h) raddoppiata) e i **processi** fanno peggiorare nel tempo (perdite, fuoco, cricche).

### 5.2 Mezzi terrestri (STIMA [B], per colpo che perfora l'involucro e attraversa il compartimento)

| Compartimento | Carro (T-62/72, M60, Leopard 1/2, M1) | Cingolato leggero (BMP, M113, Marder) | Camion, shelter |
|---|---|---|---|
| Equipaggio / truppa | ferito o ucciso chi è sulla linea: 0,4–0,7 per persona attraversata; C-kill se cade il capocarro o il cannoniere | idem, 0,5–0,8 (meno protezione interna) | autista 0,5 |
| Munizioni | P(colpite \| perforazione) 0,15–0,25; poi incendio o scoppio 0,5–0,8 (munizioni senza paratie), **0,1** con pannelli di sfogo (M1, Leopard 2 in parte) | 0,2–0,4 se trasporta missili e granate | carico di munizioni: §4.4 |
| Carburante | §4.2 | §4.2; BMP-1 dal retro × 2 | §4.2 |
| Motore, trasmissione (M-kill) | 0,3–0,5 per colpo nel vano | 0,4–0,6 | 0,3–0,5 sul motore; gomme 0,1 per foro (si continua piano) |
| Armamento, ottiche, radar (F-kill) | 0,2–0,4 per colpo in torretta | 0,3–0,5 | radar/shelter: 0,2–0,5 per scheggia nell'elettronica, 16 §5.4 |
| Esterno senza perforazione | cingolo 0,1–0,3 per impatto pesante (M-kill); ottiche e antenne 0,3 (F-kill parziale) | idem | — |

Calibrazione (CALCOLO): con 4 perforazioni a carro (`[NPS80]`: 42 su 10), 0,15 di colpire le munizioni, 0,1 il
carburante a 0,05, il modello dà circa 0,3–0,4 di K-kill per carro: un po' sopra il 0,3 della prova (3 su 10), coerente
con la prova, dove le munizioni erano da esercitazione (TP-T, senza esplosivo) e le uccisioni vennero tutte dal
gasolio. **[B]**.

### 5.3 Aerei in volo (STIMA [B], per scheggia da 2–10 g sopra 800 m/s che raggiunge il componente)

| Componente | P(k\|h) | Che cosa avvia (16 §4.3) | Categoria tipica |
|---|---|---|---|
| Pilota | 0,5 (2 g) – 0,9 (10 g) | ferito / incosciente | K o A |
| Motore (compressore, turbina) | **0,3** `[NOVAK]` [M] | N2 massimo giù, vibrazioni; fuoco nel vano 0,1–0,2 | A, o C con un bimotore |
| Linea del carburante, pompa | 0,4 | perdita in pressione → nebbia → fuoco (§4.2) | A/B |
| Serbatoio | perdita ~1 se perforato; fuoco §4.2; **esplosione dell'ullage** 0,2–0,5 con JP-4 non inertizzato, ~0 con JP-8 freddo o azoto | perdita (16 §4.3.1) | da C a KK |
| Tubo idraulico | **0,5** `[NOVAK]` [M] | perdita (16 §4.3.2) | C, A se cadono entrambi gli impianti |
| Attuatore | **0,35** `[NOVAK]` [M] | superficie bloccata o libera | A/K |
| Canale del fly-by-wire, cavi | 0,3–0,5 per canale | canale perso; reversione dove c'è | K se cadono tutti |
| Struttura (longherone, ordinata) | non «uccide»: riduce R di 0,02 (2 g) – 0,1 (10 g, 30 mm) | cede sotto carico (27 §4) | K con ritardo |
| Avionica, radar, generatori | 0,2–0,5 | apparato a tratti / spento (`prizrak.toml [avionica]`) | C |
| Carichi in baia | 0,1–0,3 di incendio del carico; testata: §4.4 | fuoco in baia, scoppio | KK con ritardo |

**Proietti esplosivi incendiari** (23 mm, 30 mm): oltre alle schegge interne, il colpo apre un foro di 20–40 cm
(16 §4.7 caso 2) e dà P(k|h) × 1,5–2 ai componenti entro 0,5 m dal punto di scoppio **[B]**.

**Confronto col motore di oggi** (`data/danni/prizrak.toml [sistemi]`): `p_fuoco = 0,35` per un colpo al motore è
nella fascia alta (0,1–0,2 qui, 0,3 dell'A-20 per il solo motore perso); i `pesi` per area esposta (carburante 0,22,
rivestimento 0,20) sono coerenti con un aereo che è per metà serbatoi. Nessuna modifica proposta ai dati: il nodo 74
deciderà se passare dal colpo «per sistema» ai raggi per componente.

### 5.4 Il danno che cresce: tre meccanismi (PROPOSTA DI GIOCO)

1. **Somma dei colpi**: stato per componente sano → danneggiato → perso; ogni colpo usa la P(k|h) dello stato attuale.
2. **Processi a tempo** (perdite, fuoco, propagazione, cricche) come nel 16 §4.3, con l'integrazione del rischio del
   27 §4 e del §4.7: un u per processo.
3. **Carico**: la struttura colpita cede quando il pilota (o l'IA) chiede il carico (27 §4, 16 §4.3.4); il ritardo nasce
   dalla manovra, non da un timer.

Restano le regole del 27 §4 («non frustrare»): sintomi sempre prima, debriefing che ricostruisce la catena.

---

## 6. Contromisure dell'epoca

### 6.1 Che cosa c'era (solo ciò che serve agli effetti; le dotazioni per reparto sono nei dossier A1, A2, A4)

| Lato | Bengala | Chaff | Lanciatori | Disturbo IR attivo | Conf. |
|---|---|---|---|---|---|
| URSS | **PPI-26** (26 mm), **PPI-50** (50 mm) | PPR-26, PPR-50 | ASO-2V (32 × 26 mm), BVP-30-26M (MiG-29, 2 × 30), APP-50 (Su-24M, 2 × 12) | L-166 «Lipa» sugli elicotteri da metà anni '80 | [M] dossier 02, 03; [B] Lipa `[DCS-LIPA]` |
| NATO (USA) | **M206** (1 × 1 × 8 pollici, MTV), **MJU-7** (1 × 2 × 8) | RR-170, RR-129 e simili | ALE-40 (USAF), ALE-39 (USN) | ALQ-144 sugli elicotteri | [M] `[GS-FLR]` `[SAM-M206]`; [B] resto |

Disturbo radar di bordo (Siren', Geran', Gardeniya; ALQ-119, ALQ-131): dossier 06 §6, §8. Qui solo l'effetto (§6.5).

### 6.2 Bengala: i numeri pubblici

- **PPI-26-2-1** (versione d'esportazione serba del PPI-26) `[YUGO-PPI]` **[A]** per quella versione, [M] per il PPI-26
  sovietico: lunghezza 80 mm, diametro 26,6 mm, **massa 84 g**, **composizione 50 g**, durata **almeno 3 s**, impiego
  **fino a 12 000 m**, da −60 a +80 °C. La versione ceca PPI-26-IV è lunga 86,5 mm (dossier 03): i bengala da 26 mm
  dell'epoca stanno in questa classe.
- **Classe MTV** (magnesio, teflon, viton; in uso dal 1959) `[GS-FLR]` **[M]**: bruciano **meno di 10 s** a circa 2000 °F
  (1100 °C come dichiarato; il corpo emittente è più caldo, 06 §6.7); un bengala da circa un chilogrammo protegge fino a
  10 s. M206: pastiglia MTV in un astuccio metallico di 1 × 1 × 8 pollici, dal lanciatore ALE-40 `[SAM-M206]` **[M]**.
  Le durate vere dei bengala americani sono **classificate** `[GS-FLR]` **[A]**: qui restano STIMA.
- **Efficienza radiante misurata** (MTV di laboratorio, prova statica in galleria a 5–10 m/s, radiometro a due bande)
  `[CEJEM25]` **[M]**: **150–190 W·s/(sr·g)** in 3–5 µm e 180–240 in 1,8–2,6 µm; rapporto fra le due bande **1,1–1,4**;
  combustione lineare 3–4 mm/s. Il rapporto delle bande di un ugello di motore a reazione è dato in **0,26**
  (`[ASAT]`, solo sintesi) **[B]**: è la differenza che usano i cercatori a due colori.
- **Intensità media** (CALCOLO = efficienza × massa / durata, prova statica; in volo l'intensità cala con la velocità
  dell'aria, che allunga e raffredda la fiamma **[M]** qualitativo):

| Bengala | Composizione | Durata | 3–5 µm, media | Conf. |
|---|---|---|---|---|
| PPI-26 | 50 g | 3–4 s | **2–3 kW/sr** | [M] massa e durata / CALCOLO |
| PPI-50 | 200–300 g (STIMA) | 4–6 s | 6–10 kW/sr | [B] |
| M206 | circa 190 g (forum) | 4–5 s | 6–8 kW/sr | [B] |
| MJU-7 | circa 380 g (forum) | 5 s | 11–14 kW/sr | [B] |

Confronto: un ugello caldo visto da dietro dà 0,6–2 kW/sr in 3–5 µm (06 §5.1). Un PPI-26 vale da 1 a 5 volte un aereo
da dietro e molto di più di un aereo visto di fronte. Questo coincide con la STIMA del 06 §6.7 («alcuni kW/sr»), che
ora ha una base.

- **Cinematica** (STIMA [B], per il motore): espulsione a 20–40 m/s perpendicolare alla fusoliera; poi resistenza di un
  corpo tozzo (C_d ≈ 1, massa che cala bruciando); il bengala perde la velocità dell'aereo in 1–2 s a bassa quota e cade
  a 30–50 m/s. Salita al picco 0,1–0,2 s (06 §6.7). In quota la fiamma è meno intensa (meno aria per il magnesio) **[B]**.

### 6.3 Cercatori IR contro bengala: il modello di gioco

Il 06 §6.7 dà il principio: il cercatore punta il **baricentro d'intensità** nel suo campo, pesato con la sua banda. Si
aggiungono le classi per generazione, che decidono **come** il cercatore reagisce (tutto STIMA [B] per i numeri,
[M] per la classificazione; le armi e le date stanno in A1, A2, A4):

| Classe | Principio | Esempi dell'epoca (dossier 03, 06; **[B]**, da confermare in A1, A2, A4) | Che cosa fa il bengala |
|---|---|---|---|
| **I** reticolo a scansione rotante, rivelatore non raffreddato, solo da dietro | segue il punto più caldo | AIM-9B/E/J/P, R-3S, R-13, Strela-2, Redeye | baricentro puro; anche **Sole, nubi illuminate, incendi a terra** lo attirano |
| **II** rivelatore raffreddato, scansione conica, ogni aspetto | baricentro, campo più stretto | AIM-9L, R-60, R-73, Strela-3, Stinger di base | baricentro; il bengala vince se nel campo vale ≥ 2–3 volte il bersaglio nella banda del cercatore |
| **III** con contro-contromisure | rifiuta i punti che **accelerano** troppo rispetto al bersaglio o hanno lo **spettro** sbagliato (due bande) | AIM-9M (dal 1982–83), Stinger-POST (1987), Igla | prob. di rifiuto per bengala 0,7–0,9 (06 §6.7); il resto come la II |

Regole di gioco (PROPOSTA):
- **Seduzione**: frazione d'intensità del bengala nel campo, f = I_b·τ_b / (I_b·τ_b + I_t·τ_t), con le trasmittanze del
  §7; il cercatore guarda verso f·(direzione del bengala) + (1−f)·(direzione del bersaglio). Se il bersaglio esce dal
  campo, aggancio perso. **Nessun dado**: è geometria.
- **Classe III**: per ogni bengala un u (§0) contro la probabilità di rifiuto; rifiutato = escluso dal baricentro.
- **Quando lanciare conta**: un bengala sparato quando il missile è lontano esce dal campo prima che serva; troppo tardi
  il missile non ha tempo di virare. Viene dalla geometria, non da una tabella.
- **Afghanistan, 1986–89** `[NI-STINGER]` `[DCS-LIPA]` **[B]**: le fonti divergono; fra le contromisure sovietiche
  davvero efficaci contro lo Stinger alcuni contano solo la quota sopra 12 000 piedi e la notte; un forum russo dà
  probabilità di colpo con ASO-2V di 3–18% secondo il velivolo (non verificato). Serve solo a dire che i bengala
  **riducono** e non annullano il rischio.

### 6.4 Chaff

- **Fatti** `[NRL-CHAFF]` **[A]**: un fascio d'addestramento contiene **circa 5 milioni di fibre** di vetro alluminato da
  25 µm, lunghe 1–2 cm, per **circa 150 g**; caduta **circa 0,3 m/s** (valore basso adottato dal panel); da 100 m la
  gran parte è a terra in circa 10 min, da 10 km in circa 10 h nei modelli, meno nelle osservazioni radar. Il fascio
  descritto è d'addestramento americano degli anni '90: per il 1986 vale come ordine di grandezza **[M]**.
- **Cartucce sovietiche** (STIMA [B]): un PPR-26 ha circa un terzo del volume di una cartuccia da 1 × 1 × 8 pollici
  (CALCOLO sulle misure del §6.2): circa 50 g e 1,5 milioni di dipoli, divisi fra più lunghezze; risonanti in una banda
  forse un quarto. Con il 06 §6.6 (σ ≈ 0,15·N·λ²): in banda X circa 50 m², in banda S circa 500 m², ogni cartuccia.
- **Contro chi funziona** (06 §6.6) **[M]**: radar a impulsi semplici e inseguitori in distanza sì; radar Doppler e
  semiattivi a onda continua (HAWK, AIM-7, R-27R, Kub) solo se il bersaglio è nel notch o nel primo istante dopo il
  lancio.
- **Conseguenza per il Prizrak** (CALCOLO, [A] principio): con una RCS di 0,01–0,1 m² (16 §3.5), una nube da 50 m²
  nella stessa cella vale 500–5000 volte il bersaglio. Per un radar che guarda in distanza la seduzione è quasi certa,
  ma **la nube è un'eco grande dove prima non c'era niente** (§6.6).

### 6.5 Disturbo, a livello di gioco

- Radar: il 06 §6.2–6.5 ha J/S, burn-through, RGPO e VGPO, home-on-jam. Niente da aggiungere ai modelli.
- **IR attivo** (L-166 «Lipa», ALQ-144) **[M]** principio: una lampada modulata che confonde i **reticoli** delle classi I e
  II; inutile o dannoso contro la III **[B]**. Per il Prizrak non c'è: nessun riferimento pubblico a un disturbatore IR su
  aerei tattici sovietici dell'epoca.
- **Home-on-jam** (06 §6.5): un disturbatore acceso diventa la sorgente migliore per un semiattivo o un comando con
  HOJ; nel gioco il disturbo trasforma un problema di scoperta in uno di bersaglio.

### 6.6 Contromisure e Guerra fredda: chi le vede (PROPOSTA DI GIOCO)

Le missioni del Prizrak sono a basso profilo e non attribuibili (`06_progetto_mondo_vivo.md`). Ogni contromisura è
anche un **segnale**:
- una **nube di chaff** è un'eco nuova sul PPI di tutti i radar che la illuminano, per minuti, che scende a 0,3 m/s e
  va col vento: dice «qui è passato qualcuno che non si vede»;
- un **bengala** di notte si vede a 30 km e più (16 §10.2); di giorno lascia una scia bianca; d'estate a bassa quota può
  accendere un incendio (§4.6);
- un **disturbatore** si vede a centinaia di km (06 §6.4) e si triangola.

Il motore deve trattarli come **eventi osservabili** del mondo vivo, con la stessa catena di chi vede che cosa degli
altri sensori: l'IA della difesa e il debriefing li registrano.

### 6.7 Numeri per il motore

| Grandezza | Valore | Conf. |
|---|---|---|
| PPI-26: massa, composizione, durata, quota | 84 g, 50 g, ≥ 3 s, ≤ 12 km | [A] versione serba |
| Efficienza MTV, 3–5 µm | 150–190 W·s/(sr·g) statica | [M] |
| Rapporto di banda α/β: bengala / ugello | 1,1–1,4 / 0,26 | [M] / [B] |
| Intensità media dei bengala | tabella del §6.2 | CALCOLO / [B] |
| Classi dei cercatori e rifiuto | tabella del §6.3 | [M] / STIMA |
| Fascio di chaff | 150 g, 5·10⁶ fibre, 0,3 m/s | [A] |
| PPR-26 | ~50 g, σ in X ~50 m², in S ~500 m² | STIMA |
| Bengala a terra | sotto ~450 m d'altezza al lancio | [M] |

---

## 7. Meteo e ambiente su cercatori, spolette e traiettorie

### 7.1 Estinzione nell'infrarosso

Coefficiente totale β = β_mol + β_aer + β_pioggia + β_neve + β_nube; trasmittanza τ = exp(−∫β·dl). Le prime due voci
sono nel 06 §5.2 (molecole, foschia di Kruse) e nel 07 §7.1 (Kim per la nebbia).

- **Pioggia**: γ = **1,076·R^0,67** dB/km (R in mm/h), il modello «di Carbonneau» per le regioni temperate dalle
  raccomandazioni ITU-R per le ottiche nello spazio libero `[IIUM]` **[M]**. Le gocce sono molto più grandi della
  lunghezza d'onda: lo stesso valore vale in 3–5 e 8–12 µm **[M]** (diffusione geometrica). CALCOLO:

| R (mm/h) | 1 | 2,5 | 4 | 10 | 16 | 25 | 50 |
|---|---|---|---|---|---|---|---|
| γ (dB/km) | 1,1 | 2,0 | 2,7 | 5,0 | 6,9 | 9,3 | 14,8 |
| β (1/km) | 0,25 | 0,46 | 0,63 | 1,16 | 1,59 | 2,14 | 3,41 |
| τ su 2 km | 0,61 | 0,40 | 0,29 | 0,10 | 0,04 | 0,014 | 0,001 |

  Conferma il «0,3–1/km» del 06 §5.2 per la pioggia leggera e moderata. Un cercatore IR in pioggia moderata vede a un
  terzo della distanza (06 §5.3: l'atmosfera conta più della firma).
- **Neve** (ITU-R P.1814, forma ricordata, **n.v.**: il documento è stato rifiutato allo scaricamento) **[B]**:
  γ = a·S^b, S in mm/h d'acqua; neve secca a = 5,42·10⁻⁵·λ + 5,4958776, b = 1,38; umida a = 1,023·10⁻⁴·λ + 3,7855466,
  b = 0,72 (λ in nm). CALCOLO a 1550 nm: neve secca 5,6 dB/km a 1 mm/h, 51 a 5 mm/h; umida 3,9 e 12,6. **La neve secca
  acceca l'IR più della pioggia.** Da verificare sul testo.
- **Nubi**: β ≈ 3·LWC / (2·ρ_acqua·r_e) (fisica dell'estinzione di gocce grandi, **[M]**). CALCOLO: nube sottile
  (LWC 0,05 g/m³, r_e 5 µm) 15/km, 100 m lasciano passare il 22%; strato (0,2 g/m³, 8 µm) 37/km, 2%; cumulo (0,5 g/m³,
  10 µm) 75/km, quasi niente. Conferma il «10–100/km» del 06 §5.2: **un cercatore IR non vede attraverso una nube**, e
  un bordo sottile lo lascia passare a fatica.
- **Sfondo**: nubi illuminate dal Sole, il Sole stesso, incendi e relitti caldi (16 §3.3) sono sorgenti nel campo dei
  cercatori di classe I e II (§6.3) **[M]**. PROPOSTA: il Sole entro 10–20° dall'asse del cercatore di classe I lo cattura.
- **Cupole bagnate o ghiacciate**: riduzione della trasmissione non quantificata (07 §7.3, lacuna).

### 7.2 Radar e laser

- **Cercatori radar** (semiattivi in X e Ku): pioggia ITU-R P.838 (06 §2.5): in banda X un temporale su 10 km toglie
  33 dB andata e ritorno; il clutter di pioggia (06 §3.1) può riempire il canale di un cercatore Doppler **[A]**.
- **Laser** (designazione delle KAB e delle Kh): 07 §7.1, già completo.

### 7.3 Traiettorie: vento, densità, temperatura

- **Vento sui proietti — regola del ritardo** (balistica esterna classica, **[M]** *n.v.*): la deriva laterale vale
  **d = W·(t − x/V₀)**, con W il vento trasversale, t il tempo di volo vero fino alla distanza x e V₀ la velocità alla
  bocca. Si ottiene da sé in un integratore a punto materiale che usa la velocità **relativa all'aria** (16, 07 §7.4):
  serve come controllo. CALCOLO: proietto da 30 mm a 870 m/s, 1000 m in circa 1,4 s (velocità media ~720 m/s, [B]) →
  ritardo 0,25 s → 10 m/s di vento trasversale danno circa **2,5 m**.
- **Bombe**: 07 §7.4.
- **Densità**: ρ = p/(R_d·T)·(1 − 0,378·e/p), con e la pressione del vapore **[A]** (legge dei gas). L'umidità conta
  poco: aria satura a 30 °C è più leggera dell'1,6% (CALCOLO); la temperatura conta di più (15% fra −10 e +30 °C, 07
  §7.4). Resistenza ∝ ρ.
- **Temperatura dei motori a razzo**: la velocità di combustione dei propellenti solidi cresce con la temperatura del
  grano; la sensibilità tipica della pressione è dell'ordine di **0,15%/°F (0,27%/°C)** per i propellenti comuni
  `[PAT-6086692]` **[M]**. PROPOSTA DI GIOCO: tempo di combustione t_b(T) = t_b,20 / (1 + 0,002·(T − 20 °C)), spinta
  inversa, impulso totale costante. CALCOLO: −40 °C → +14% di durata, +60 °C → −7%. Il motore conosce già la
  temperatura dell'aria; un missile appeso sotto un'ala d'inverno è freddo come l'aria, uno in baia un po' meno (STIMA).
- **Schegge e quota**: 16 §2.7 e §2.3 (a 10 km le schegge arrivano tre volte più lontano, il soffio è più debole).

### 7.4 Spolette di prossimità e tempo (STIMA [B])

Le spolette di prossimità (radio e ottiche) dell'epoca potevano **scattare in anticipo** in pioggia forte, nelle nubi
dense e vicino al suolo; le spolette ottiche (laser o all'infrarosso) soffrono nubi e pioggia, quelle radio la pioggia
molto forte e il riflesso del suolo a bassissima quota **[B]** (principio generale; nessun dato pubblico per arma letto
in questa sessione). PROPOSTA: una probabilità d'innesco prematuro per secondo dentro una cella di pioggia > 25 mm/h o in
nube densa (0,02–0,1/s per le ottiche, 0,005–0,02/s per le radio) e un raggio d'azione ridotto sotto 50 m dal suolo.

### 7.5 Fuoco, fumo, contromisure e tempo

- **Pioggia**: spegne l'erba, non la pozza di carburante (16 §4.7 caso 5); alza l'umidità del combustibile (§4.6).
- **Vento**: sposta chaff e fumo (06 §6.6, 16 §5.6), allunga il fronte del fuoco (§4.6), inclina le colonne.
- **Umidità relativa**: decide l'umidità del combustibile morto fine (PROPOSTA: tabelle di equilibrio dall'umidità e
  dalla temperatura, lacuna §9.6).

### 7.6 Numeri per il motore

| Grandezza | Valore | Conf. |
|---|---|---|
| Pioggia nell'IR | 1,076·R^0,67 dB/km | [M] |
| Neve nell'IR | a·S^b, §7.1 | [B] *n.v.* |
| Nube | β = 3·LWC/(2ρr_e) | [M] |
| Sole nel campo della classe I | 10–20° | STIMA |
| Deriva dei proietti | d = W·(t − x/V₀) | [M] |
| Densità umida | ρ = p/(R_d T)·(1 − 0,378 e/p) | [A] |
| Motori a razzo | t_b/(1 + 0,002·ΔT) | [M] / PROPOSTA |
| Spolette in pioggia e nube | §7.4 | STIMA |

---

## 8. Pronto per il motore / manca

| Voce | Pronto | Manca | Nodo |
|---|---|---|---|
| Mott a quantili | sì (§2.1) | masse d'involucro delle testate (A1, 16 §11 lacuna 3) | 73–74 |
| Schegge contro metalli (THOR) | **sì**, sei materiali con campi di validità | THOR dei materiali non metallici; masse residue (tab. VIII letta solo in parte) | 74 |
| Schegge contro calcestruzzo, mattoni, legno, terra, vetro | sì come equivalenza in acciaio | formule dei manuali di protezione (UFC 3-340-02, TM 5-855-1), non scaricati | 74 |
| Correzione della regola del 16 §2.7 | sì | — | 74 |
| **Cariche cave delle sottomunizioni** | solo la regola del 16 §2.8 | **sospeso dal filtro: decisione dell'utente** | 74 |
| Innesco per perforazione | tabella STIMA tarata su una prova del 1979 | dati per benzina e JP-4 sugli aerei | 74 |
| Cottura delle munizioni | regola con *Forrestal* | tempi per tipo di testata; norme di distanza DoD lette sull'originale | 74 |
| Edifici in fiamme | stadi STIMA, soglie d'innesco | velocità di propagazione fra case; classe «graticcio» nei dati | 74 |
| Boschi e campi | **sì** (Rothermel, Anderson) | umidità del combustibile dal meteo (tabelle d'equilibrio); modelli europei | 74 |
| Esplosioni secondarie | processo unico (§4.7) | — | 74 |
| Componenti dei mezzi | tabella STIMA | ogni dato vero di vulnerabilità (non pubblico) | 74 |
| Componenti degli aerei | tabella STIMA con tre punti [M] | idem; tempi di autosigillatura (27 §6) | 74 |
| Bengala | massa, durata e quota del PPI-26; efficienza MTV; intensità CALCOLO | intensità misurate dei bengala dell'epoca; masse di M206, MJU-7, PPI-50 da fonte seria; calo con la velocità | 79 |
| Cercatori IR | classi e regole | campi istantanei, soglie, date di ogni missile (A1, A2, A4) | 77–79 |
| Chaff | fascio, caduta, σ | dipoli per cartuccia sovietica (lacuna del 03 e del 06) | 79 |
| Disturbo | modelli del 06 | parametri dei disturbatori (06 §10.1) | 79 |
| Contromisure osservabili | PROPOSTA (§6.6) | — | 79 |
| Meteo sull'IR | pioggia, nubi; neve *n.v.* | testo di ITU-R P.1814; cupole bagnate | 73, 77–79 |
| Vento, densità, temperatura | sì | — | 73 |
| Spolette e tempo | STIMA | dati per arma | 74, 78 |

---

## 9. Lacune

1. **Cariche cave delle sottomunizioni**: sospese dal filtro di sicurezza (§3).
2. **THOR non metallico** (vetro, plexiglas, legno, compositi) e tabella VIII delle masse residue: non letti.
3. **Penetrazione delle schegge nel calcestruzzo** sulle formule dei manuali americani (UFC 3-340-02, TM 5-855-1):
   l'NRC e il DTIC rifiutano lo scaricamento automatico; la DDESB TP 16 trovata in rete è a **diffusione limitata**
   ed è stata scartata senza usarla (§10.3).
4. **Vulnerabilità per componenti** di mezzi e aerei: nessun dato pubblico oltre Novak (A-20) e le prove del 1979;
   resta la lacuna 8 del 16.
5. **Bengala**: intensità e durate vere sono classificate per quelli americani; per i sovietici si ha solo la durata
   minima della versione serba. Masse di M206 e MJU-7 da un forum.
6. **Umidità del combustibile** per l'Europa centrale (tabelle d'equilibrio dall'umidità relativa) e modelli di
   combustibile europei.
7. **Neve nell'IR**: formula ITU ricordata, documento non scaricato.
8. **Spolette di prossimità** nella pioggia e nelle nubi: solo principio.
9. **Norme di distanza dei depositi** (DoD 6055.9): valori K ricordati, non letti.
10. **Halon ed estintori dei carri** degli anni '80 per modello.

---

## 10. Fonti

### 10.1 Scaricate e lette in questa sessione

Cartella: `/tmp/claude-1000/-home-randolph-Claude-melchior-f19-f117/321af692-2419-4854-8c47-2a9687c544c6/scratchpad/scaricati/`,
una sottocartella per fonte; nessun file eseguito, testi estratti con `pdftotext`.

- **[THOR47]** Ballistic Analysis Laboratory, Johns Hopkins University, *Project THOR Technical Report No. 47: The
  Resistance of Various Metallic Materials to Perforation by Steel Fragments; Empirical Relationships for Fragment
  Residual Velocity and Residual Weight*, aprile 1961 (DTIC AD0322781). Copia: https://archive.org/download/DTIC_AD0322781/DTIC_AD0322781.pdf
  → `thor/`. Tabelle I, II, IV, V, VI, VII. Forma generale (con l'area media presentata A in pollici²) per il
  limite balistico, tab. VI: acciaio dolce c₁ 6,523, α₁ 0,906, β₁ −0,963, γ₁ 1,286 (la forma è V50 = 10^c₁·(eA)^α₁·m^β₁·
  (sec θ)^γ₁); alluminio 2024 6,185 / 0,903 / −0,941 / 1,098; titanio 7,552 / 1,325 / −1,314 / 1,643.
- **[THOR-B]** DTIC ADA086546 (rassegna di equazioni di penetrazione empiriche). https://archive.org/download/DTIC_ADA086546/DTIC_ADA086546.pdf
  → `thor2/`. Usato solo per il principio dei campi di validità.
- **[FM5-103]** Headquarters, Department of the Army, *FM 5-103 Survivability*, 10 giugno 1985, distribuzione libera.
  https://archive.org/download/MManuals/Fm5-103Survivability.pdf → `fm5103/` (pp. 3-11–3-15, tabelle lette come
  immagini a 300 dpi); capitolo 5 in HTML: https://www.globalsecurity.org/military/library/policy/army/fm/5-103/CH5.HTM
  → `fm5103html/`.
- **[NPS80]** R. H. S. Stolfi, R. R. McEachin, *Combat Damage Assessment Team: A-10/GAU-8 Low Angle Firings versus
  Simulated Soviet Tank Company*, Naval Postgraduate School, NPS-56-80-006, maggio 1980, distribuzione libera.
  https://archive.org/download/combatdamageasse80006stol/combatdamageasse80006stol.pdf → `cda/`.
- **[NRL-CHAFF]** Select Panel, *Environmental Effects of RF Chaff*, NRL/PU/6110--99-389, dicembre 1999.
  https://www.globalsecurity.org/military/library/report/enviro/panelreport_f.pdf → `chaff3/` (la copia DTIC,
  `chaff2/`, è arrivata vuota).
- **[ROTH72]** R. C. Rothermel, *A Mathematical Model for Predicting Fire Spread in Wildland Fuels*, USDA Forest Service
  INT-115, 1972. https://research.fs.usda.gov/download/treesearch/32533.pdf → `rothermel/`.
- **[AND82]** H. E. Anderson, *Aids to Determining Fuel Models for Estimating Fire Behavior*, USDA Forest Service
  INT-GTR-122, 1982. https://research.fs.usda.gov/download/treesearch/6447.pdf → `anderson/`.
- **[YUGO-PPI]** Yugoimport SDPR, scheda «PPI-26-2-1 Infrared decoy flare». https://www.yugoimport.com/sites/default/files/documents/2023-12/Infrarde%20decoy%20flare%20PPI-26-2-1.pdf
  → `ppi26/`.
- **[CEJEM25]** S. Debnath et al., «MTV decoy flares: partial replacement of Mg», *Central European Journal of Energetic
  Materials*, 2025, tab. 3. https://wydawnictwa.ipo.lukasiewicz.gov.pl/wp-content/uploads/2025/06/CEJEM-1362v0-Debnath-et-al-MTV-Decoy-Flares-Partial-Replacement-Mg.pdf
  → `cejem2025/`.
- **[GS-FLR]** GlobalSecurity, «Flares». https://www.globalsecurity.org/military/systems/aircraft/systems/flares.htm
  → `gsflares/`.
- **[IIUM]** articolo sull'attenuazione da pioggia dei collegamenti ottici, *IIUM Engineering Journal* (tabella dei
  modelli, Carbonneau/ITU-R per le regioni temperate). https://journals.iium.edu.my/ejournal/index.php/iiumej/article/download/232/226/1216
  → `iium/`.
- **[SURV-MON]** J. N. Walbert, *Ballistic Equations*, SURVICE Monograph 15-001, 2015 (solo la pagina di presentazione:
  conferma l'uso corrente delle costanti THOR). https://www.survice.com/wp-content/uploads/ballistic-equations.pdf → `survice/`.

### 10.2 Consultate solo nei risultati di ricerca (non scaricate)

- **[NASA-FOR]** NASA, messaggio di sicurezza «Forrestal in flames». https://sma.nasa.gov/news/safety-messages/safety-message-item/forrestal-in-flames
- **[WP-FOR]** «1967 USS Forrestal fire», Wikipedia. https://en.wikipedia.org/wiki/1967_USS_Forrestal_fire ; NHHC H-Gram 008:
  https://www.history.navy.mil/about-us/leadership/director/directors-corner/h-grams/h-gram-008/h-008-6.html
- **[WP-JP8]** «JP-8», Wikipedia. https://en.wikipedia.org/wiki/JP-8
- **[SAM-M206]** avviso SAM.gov sui bengala M206 e MJU-7A/B. https://sam.gov/opp/c1e81ef7c807425cb1202d51a65e531d/view
- **[ASAT]** «The Infrared Spectra of Customized MTV Decoy Flares to Thermal Signature of Jet Engine», *ASAT*.
  https://asat.journals.ekb.eg/article_22484.html
- **[NAP-SURV]** National Academies Press, capitolo sulla sopravvivenza degli aerei. https://nap.nationalacademies.org/read/12470/chapter/3
- **[JPSRA13]** Woch, *Journal of Polish Safety and Reliability Association*, 2013 (tabella per componenti).
  https://yadda.icm.edu.pl/baztech/element/bwmeta1.element.baztech-09266430-b73b-4681-8089-aa8ddadc3039/c/JPSRA_2_2013_Woch.pdf
- **[DTIC-DART]** DTIC ADA474293 (prove britanniche degli anni '50, sintesi). https://apps.dtic.mil/sti/pdfs/ADA474293.pdf
- **[NI-STINGER]** Foreign Affairs e National Security Journal sullo Stinger in Afghanistan. https://www.foreignaffairs.com/node/1068487
- **[DCS-LIPA]** forum DCS, «Эффективность СОЭП Липа» (non affidabile). https://forum.dcs.world/topic/282983-jeffektivnost-sojep-lipa/
- **[PAT-6086692]** brevetto USA 6 086 692 (sensibilità alla temperatura dei propellenti). https://uspto.report/patent/grant/6086692
- **[WP-M113]**, **[WP-BMP1]**: voci di Wikipedia, da conoscenza generale, non riaperte in questa sessione (*n.v.*).
- **[NOVAK]**: dossier 27 §3 (DTIC ADA175723).

### 10.3 Non scaricate o scartate

- **DDESB Technical Paper 16, rev. 1** (copia in un'appendice di bonifica di Fort Ord): **a diffusione limitata** al DoD
  e ai suoi contraenti. Scaricata per errore, letta solo la copertina, **cancellata e non usata**.
- **TM 5-855-1** (nrc.gov), **ITU-R P.1814** (itu.int), copia DTIC del rapporto sul chaff, **10-F-0806** (esd.whs.mil):
  rifiutati allo scaricamento automatico.
- **UFC 3-340-02**: solo copie su Scribd di provenienza incerta, non usate.
- **Sottomunizioni a carica cava**: ricerca bloccata dal filtro (§3); i risultati di una ricerca parallela sullo stesso
  argomento non sono stati usati.
