# 21 — Catalogo dell'armamento aereo sovietico intorno al 1986

> Lista unica da cui attingere: cannoni e proietti, aria-aria, aria-terra guidate, razzi, bombe, cassette, bombe speciali,
> contenitori e lanciatori. Il dossier 03 resta la scheda approfondita delle armi principali; qui c'è tutto il resto e
> un riepilogo di quelle. Riferimento di progetto: `docs/00_VISIONE.md`, baie e cannone.
> Compilato: 5 novembre 2026. Solo ricerca: nessuna di queste armi entra nel gioco per il fatto di essere qui.

---

## 0. Come si legge

**Confidenza** come negli altri dossier: **[A]** alta, **[M]** media, **[B]** bassa. *n.v.* = a memoria, non riverificato.

**Colonna «1986».** `sì` = in servizio; `marg.` = a fine periodo o in pochi esemplari; `no` = anacronismo. La finestra del
progetto è 1983–1989: dove una data cade dentro la finestra è scritta, così vale anche per le missioni di altri anni.

**Colonna «Prizrak»** (analisi del compilatore [B], non un fatto storico):
- `B` = entra in una baia principale (5,0 × 1,6 × 0,95 m, fino a 1600 kg). Il numero è il massimo per baia.
- `L` = entra in una baia laterale (3,1 × 0,6 × 0,6 m).
- `F` = fisso interno. `est` = solo esterno. `—` = non adatta.

I numeri nascono da massa e ingombro, **senza travi né eiettori**: sono un tetto da verificare in CAD, non un carico
consigliato. I carichi consigliati stanno nel dossier 03 §8.3.

**Tre avvertenze che valgono per tutta la lista.**
1. Nessun aereo tattico sovietico degli anni '80 aveva baie interne. Ogni voce `B` o `L` è un'invenzione di progetto
   fondata su misure vere (dossier 03 §9, punto 14).
2. **Il Prizrak non ha piloni esterni**, per scelta dell'utente del 5/11/2026: i 4 piloni amovibili proposti dal dossier 01
   §7 sono scartati. Le voci `est` (razzi in blocco, contenitori cannone, KMGU intero, serbatoi) restano agli aerei amici e
   all'IA.
3. Molti numeri in rete vengono da cataloghi d'esportazione degli anni '90 (dossier 03 §0). Le schede moderne dei
   produttori di munizioni, usate al §1.3, descrivono cartucce dello stesso calibro ma non necessariamente quelle del 1986.

---

## 1. Cannoni e munizioni

### 1.1 Cannoni di bordo

| Cannone | Cartuccia | Massa | Colpi/min | m/s | Adozione | Aerei e colpi | 1986 | Prizrak |
|---|---|---|---|---|---|---|---|---|
| **GSh-30-1 / GSh-301** (9A4071K), canna singola | 30 × 165 | 43,5–46 kg | 1500–1800 | 875–900 | 14/4/1984 | MiG-29, Su-27: 150 | sì | **F, 150 colpi** (visione) |
| GSh-30-2 (9A623), due canne | 30 × 165 | n.d. | 3000 | 870–940 | 1978 | Su-25: 250 | sì | — ingombro |
| GSh-6-30A, sei canne | 30 × 165 | 145 kg; 1877 × 252 × 285 mm | 5500–6100 | 845–850 | anni '70 *n.v.* | MiG-27: 260–300 | sì | — rinculo |
| GSh-6-23 / 6-23M (9A620 / 9A768), sei canne | 23 × 115 | 73–76 kg | 9000–10 000 | 700–740 | 1974 | Su-24/M: 500; MiG-31: 260 | sì | F alternativa |
| GSh-23L (9A472), due canne | 23 × 115 | 49–50 kg | 3000–3400 | 690–890 | 1965 | MiG-21bis, MiG-23 | sì | F alternativa |

Fonti: `[AW-GSH301]` `[ENW-GSH301]` `[AW-GSH302]` `[AW-GSH630]` `[AW-GSH623]` `[AW-GSH23]` `[RUW-SU24]` `[RUW-SU25]`
`[RUW-MIG27]`. Tutto [M], date comprese. Gli indici 9A di GSh-6-23 e GSh-23L sono in parte *n.v.*

**GSh-30-1, dati per la simulazione** `[ENW-GSH301]` [M]: vita della canna 2000 colpi; raffreddamento a evaporazione con
serbatoio d'acqua attorno alla canna; gittata utile 200–800 m in aria, 1200–1800 m a terra. A 1500–1800 colpi/min i 150
colpi durano **5–6 s** (calcolo). Alimentazione a nastro, sparo elettrico a 27 V, cartuccia di riserva pirotecnica contro
le mancate accensioni `[RUW-GSH301]` [M].

**Conflitto da chiudere.** Il dossier 03 §5 riporta da `[AW-GSH301]` che raffiche oltre 7–15 colpi surriscaldano la canna;
`[ENW-GSH301]` dà una raffica continua ammessa di 150 colpi, cioè tutta la dotazione. Il raffreddamento a evaporazione
rende più credibile il secondo, ma il dato va scelto prima di implementare il limite [B].

**GSh-6-30A, limite reale** `[RUW-MIG27]` [M]: sparare tutta la dotazione poteva guastare l'elettronica. Vita 6000 colpi con
raffiche di 100–200 colpi `[AW-GSH630]` [M]. Buon esempio di perché non è proposto per il Prizrak.

### 1.2 Contenitori cannone (`est`)

| Contenitore | Arma | Colpi | Massa carico | Lunghezza | Particolarità | 1986 | Conf. |
|---|---|---|---|---|---|---|---|
| **UPK-23-250** | GSh-23L fisso | 250 | 217–218 kg (vuoto 78 kg [B]) | 3,2 m | Si mira con l'aereo | sì | [M] `[WS-UPK]` `[TWZ-POD]` `[POL-GSH23]` |
| **SPPU-22-01** | GSh-23L brandeggiabile | 250–260 | 320 kg (290 per un'altra fonte) | 3,8 m | Canne giù fino a 30°; montabile rivolto all'indietro; su Su-17 tiro asservito al bersaglio | sì | [M] `[WS-SPPU]` `[TWZ-POD]` `[RUW-SU17]` |
| **SPPU-6** | GSh-6-23M brandeggiabile | 400 | 525 kg | oltre 5 m | ±45°; montabile all'indietro; produzione dal 1976; Su-24: fino a 3 | sì | [M] `[AW-GSH623]` `[TWZ-POD]` `[RUW-SU24]` |
| 9A4273 | GSh-30-1 brandeggiabile | 150 | 480 kg | n.d. | Data non trovata: non usare senza verifica | ? | [B] `[ENW-GSH301]` |

### 1.3 Cartucce e proietti

**23 × 115** `[RUW-23]` `[AW-GSH623]` [M]

| Sigla | Tipo | Proietto | Carica | Note |
|---|---|---|---|---|
| **OFZ** | Alto esplosivo incendiario | 174 g | 18,1–19 g di A-IX-2 | Polvere 37 g; 740 m/s |
| **OFZT** | Come OFZ, tracciante | 174 g | n.d. | La «fugasno-trassirujuščij» delle tabelle di `[AW-GSH623]` |
| **BZ** (BZ-A) | Perforante incendiario | 175 g | 5 g di incendiario DU-5 | Dopo il 1953 |
| **BZT** | Perforante incendiario tracciante | 198–200 g | 5–7 g di incendiario | Modello più vecchio, ma `[AW-GSH623]` dà 200 g per il tipo tracciante del GSh-6-23 |

**30 × 165** `[AW-GSH302]` `[AW-GSH630]` `[RUW-SU25]` `[RUW-GSH301]` [M]

| Sigla | Tipo | Proietto | Dati | Fonte dei numeri |
|---|---|---|---|---|
| **OFZ-30-GSh** (cartuccia 9A4002) | Alto esplosivo incendiario, spoletta A-30D ad armamento a distanza e con ritardo | 389–390 g | Cartuccia 832–833 g, lunga 284 mm; polvere 120 g; riempimento A-IX-2, massa n.d. | `[ARC-30HEI]` `[YU-30HE]` |
| **OFZT-30-GSh** | Come sopra, tracciante | circa 390 g | | `[AW-GSH302]` |
| **BR-30-GSh** | Perforante esplosivo | fino a 400 g | | `[AW-GSH302]` `[AW-GSH630]` |
| **BT / AP-T** (cartuccia 9A4511) | Perforante tracciante | 400–403 g | Cartuccia 844–845 g | `[ARC-30APT]` `[YU-30AP]` |
| **ME-30** | Multi-elemento: 28 pallini e carica di espulsione | circa 400 g | Utile contro elicotteri e bersagli leggeri [B]; data non trovata | `[AW-GSH302]` |
| FZ | Fugasno-incendiario | fino a 400 g | Citato solo per il GSh-6-30 | `[AW-GSH630]` |

**Velocità.** 860 ± 15 m/s nella scheda per GSh-30, 301 e 30K `[YU-30HE]`; 880–905 m/s nella scheda per il GSh-6-30
`[ARC-30HEI]`. Distanza d'armamento della spoletta: 150 m `[YU-30HE]`. Maglia del nastro 9N623 `[RUW-GSH301]`.
Sono schede moderne dello stesso calibro: buone per ordini di grandezza [M], non prova del lotto del 1986.

**Nastro tipico.** Sul GSh-6-30A di solito due OFZ e un BR; il tracciante ogni 4–5 colpi solo nei tiri dimostrativi
`[AW-GSH630]` [M]. Per il Prizrak si può adottare lo stesso schema, che **non traccia**: coerente con la furtività [B].

**Dimensioni e marcatura.** GSh-301: 1978 × 156 × 185 mm, canna 1500 mm `[ENW-GSH301]` [M]; un'altra fonte dà 1973 mm. La OFZ ha il corpo brunito, una fascia rossa davanti alla corona posteriore e la punta della spoletta in lacca rosso-viola `[BP-OFZ]` [M]; la OFZT differisce per il tracciante e 43,3 g di carica `[TG-30]` [M]. Per le altre le marcature non si trovano. Tavola: `tavole/modelli/munizioni_30x165.png`.

**Massa della carica del 30 mm.** Non trovata. A memoria circa 50 g di A-IX-2 per l'OFZ [B] *n.v.*: da trattare come STIMA.

**Massa per il bilancio del Prizrak.** Cannone 46 kg + 150 cartucce × 0,832 kg = circa **171 kg**, nastro e acqua esclusi
(calcolo).

---

## 2. Aria-aria

Schede complete delle prime quattro righe nel dossier 03 §4.

| Missile (NATO) | Adozione | Massa | L × apertura | Guida | Portata | 1986 | Prizrak |
|---|---|---|---|---|---|---|---|
| **R-60M** (AA-8) | 1977 o circa 1982 | 44–45 kg | 2,14 × 0,39 m | IR raffreddato, ±17–20° | 0,2–10 km | sì | **L: 2** |
| **R-73** (AA-11) | 22/6/1984 | 105 kg | 2,9 × 0,51 m | IR tutti gli aspetti, ±45° | 0,3–30 km | sì | **L: 1** |
| **R-27R** (AA-10) | Produzione 1984, formale 1987 | 253 kg | 4,08 × 0,97 m | Radar semiattivo: **emette** | 0,5–60 km, fino a 80 | sì | **B: 2** impennaggi ruotati |
| **R-27T** | Come R-27R | 254 kg | 3,80 × 0,97 m | IR: **silenzioso** | fino a 70 km aerod.; 2–33 km fronte | sì | **B: 2** impennaggi ruotati |
| R-27ER / ET | Servizio dal 1990 | 350 / 343 kg | 4,78 / 4,50 m | R / T a lungo raggio | 130 / 120 km | no | B solo in scenario 1989 |
| R-24R / R-24T (AA-7) | 1981 | 243 / 235 kg | 4,49 / 4,19 × 1,0 m | R / IR | 0,5–50 / 0,5–35 km | sì | B, peggio dell'R-27 |
| R-23R / R-23T (AA-7) | 9/1/1974 | 222 / 215 kg | 4,46 / 4,16 × 1,0 m | R / IR | 2–35 / 2–25 km | sì, in uscita | IA, MiG-23 più vecchi |
| R-13M (AA-2) | 3/1/1974 | 75–90 kg, fonti opposte | 2,84 × 0,53 m | IR solo in coda | 1,2–16,6 km in coda | sì, in uscita | L possibile, ma superato |
| R-3S (AA-2) | 1962 | 75,3 kg | 2,84 × 0,53 m | IR solo in coda | 0,9–7,6 km | residuo | IA, seconda linea |
| R-40 (AA-6) | 12/2/1971 | 469 kg | 6,38 × 1,45 m | R / IR | 30–36 km | sì, MiG-25 | — troppo lungo |

Fonti delle righe nuove: `[AW-K23]` `[AW-K13M]` `[AW-K13]` `[AW-K40]` [M]. Altre masse dell'R-13M in `[ENW-K13]` [B].
**Non ancora:** R-77, R-73M, R-74, R-27P/EP/AE, R-33 fuori ruolo (§9).

---

## 3. Aria-terra guidate

Schede complete in dossier 03 §2. «Autonoma» = lancia e dimentica.

| Arma (NATO) | Adozione | Massa | Testata | L (m) | Guida | Portata | Giorno e notte | 1986 | Prizrak |
|---|---|---|---|---|---|---|---|---|---|
| **KAB-500L** | 1975 | 525–534 kg | 360–450 kg, conflitto | 3,05 | Laser: illuminare fino all'impatto | da 0,5–5 km di quota | Sì, con laser | sì | **B: 2** |
| **KAB-500Kr** | 1984 | 520 kg | 380 kg | 3,05 | TV a correlazione, autonoma | da 0,5–5 km di quota | **Solo giorno** | sì | **B: 2** |
| **KAB-1500L** (-F, -Pr) | Armamento Su-24M, 1983 [M] | 1560 kg | 1100–1180 kg | 4,6 | Laser | quota fino a 8 km | Sì, con laser | sì prob. | **B: 1** |
| KAB-1500TK | Come sopra | 1475 kg | 1075 kg | 4,5 | TV a comando: emette | | Solo giorno | sì prob. | B: 1 |
| **Kh-25ML** (AS-10) | 1981 | 295–300 kg | 90 o 140 kg | 3,75 | Laser | 2,5–10 km | Sì, con laser | sì | **B: 2** |
| Kh-25MR | 1981 | 300–320 kg | 140 kg | 3,83 | Radiocomando: emette | 8–10 km | Contro bersagli visibili | sì | B: 2 |
| **Kh-25MP** (AS-12) | 1981 | 310–320 kg | 86–90 kg | 4,2–4,3 | Antiradar passivo, senza memoria | 2,5–10 o 40 km | Sì | sì | **B: 2** |
| **Kh-27PS** | 2/9/1980 | 300–310 kg | 90 kg | 4,36 | Antiradar a teste intercambiabili; serve Vyuga | 8–10 km in tabella, 40 km come requisito | Sì | sì | B: 2 |
| **Kh-29L** (AS-14) | 1980 | 657–660 kg | 317–320 kg, 116 di esplosivo | 3,9 | Laser | 2–10 km | Sì, con laser | sì | **B: 1** |
| **Kh-29T** | 1980 | 660–680 kg | Come Kh-29L | 3,88 | TV, autonoma | 3–12 km | **Solo giorno**, sopra 50 lux | sì | **B: 1** |
| **Kh-58** (AS-11) | 1978–82 | 640–650 kg | 149 kg | 4,8 | Antiradar con memoria di 15 s | 40 km da 200 m; 100 km da 10 km | Sì | sì | **B: 1** |
| Kh-31P (AS-17) | 1988 | 598–600 kg | 87–90 kg | 4,7 | Antiradar | 15–110 km | Sì | no: 1988–89, raro | B: 1 |
| Kh-59 (AS-13) | 1980–84 | 760–790 kg | 147–148 kg | **5,37** | TV a comando con contenitore: serve un operatore | fino a 40 km | Solo giorno | sì, Su-24M | — più lungo della baia |
| **S-25L** | Armamento Su-24M, entro il 1983 [M] | circa 410–520 kg, conflitto | Penetrante del S-25-OFM | circa 3,8 *n.v.* | Laser, su razzo pesante: blocco di guida da 40 kg | n.d. | Sì, con laser | sì | — tubo O-25 |
| Kh-23 / Kh-23M (AS-7) | 1974 | 289 kg | 111 kg | 3,59 | Radiocomando Delta: si segue il tracciante, emette | 3–10 km; quota 100–5000 m | Solo a vista | sì, in uscita | B: 2, superato |
| Kh-25 (prima serie) | 1973–75 | n.d. | n.d. | n.d. | Laser 24N1 | n.d. | Sì, con laser | in uscita | Sostituita dalla Kh-25ML |
| Kh-28 (AS-9) | 1973–74 | 715 kg | 140–155 kg | **6,04** | Antiradar, combustibili liquidi tossici | 25–70 km | Sì | sì, in uscita | — troppo lungo |
| KAB-500-OD | n.d. | n.d. | Combustibile-aria 250 kg | 3,05 | TV a correlazione | da 0,5–5 km di quota | Solo giorno | incerta | Solo se datata |

Fonti delle righe nuove: `[AW-X27]` `[AW-X23]` `[AW-X28]` `[ENW-KH28]` `[RUW-SU24]` `[RUW-MIG27]` `[FX-S25L]` `[WT-S25L]` [M];
la massa della S-25L è [B]: 410 kg `[WT-S25L]` contro 381–480 kg del razzo di base più 40 kg di guida.

**Regola per il gioco, se la maggior parte delle sortite è di notte** (richiesta del 5/11/2026): Kh-29T e KAB-500Kr non
vedono al buio (dossier 03 §2.4). Di notte restano le armi laser, che chiedono la torretta accesa, e le antiradar.

---

## 4. Razzi non guidati

**Tutti `est` per le ragioni del §0**, salvo l'osservazione finale.

### 4.1 Razzi

| Razzo | Calibro | Massa | Testata (esplosivo) | m/s | Gittata | Stato al 1986 | Conf. |
|---|---|---|---|---|---|---|---|
| **S-5M** | 57 mm (corpo 55) | circa 5 kg | Alto esplosivo | | 1,8–4 km | sì, in uscita (adozione famiglia 1955) | [M] `[AW-S5]` `[ENW-S5]` |
| **S-5MO** | 57 mm | 4,85 kg | Frammentazione, 360–380 schegge da 2 g | 543 | | sì | [M] `[VMZ-S5MO]` |
| **S-5K / S-5KO (KP)** | 57 mm | circa 5 kg | Carica cava; KP: 290–310 schegge, 250 mm di corazza; S-5K circa 150 mm | 500 | | sì | [M] `[VMZ-S5KP]` `[ENW-S5]` |
| S-5-O / S-5P | 57 mm | | Illuminante / chaff | | | sì | [M] `[RUW-SU24]` |
| **S-8 / S-8M / S-8KOM** | 80 mm | 11,3 kg (KOM) | 3,6 kg (0,9 kg); carica cava e schegge; KOM fino a 400 mm | 610 | 1,3–4 km | sì; prove 1974, servizio 1984 | [M] `[AW-S8]` `[ENW-S8]` |
| S-8B / BM | 80 mm | 15,2 kg (BM) | 7,41 kg (0,6 kg); penetrante, 0,8 m di cemento armato | 450 | 1,2–2,2 km | S-8B sì nel Su-24; BM incerto | [M] / [B] `[AW-S8]` `[RUW-SU24]` |
| S-8AS / VS | 80 mm | | 2000 fléchette | | | sì nel Su-24 [M] | `[AW-S8]` `[RUW-SU24]` |
| S-8O / OM | 80 mm | 12,1 kg (OM) | Illuminante: 1,0 kg, circa 2 milioni di candele per 30 s | 545 | 4–4,5 km | Probabile; OM incerto | [M] / [B] `[AW-S8]` |
| S-8P / PM | 80 mm | 12,3 kg (PM) | Chaff, nube in circa 3 s | 565 | 2–3 km | Incerto | [B] `[AW-S8]` |
| **S-13** | 122 mm | 57 kg | 21 kg (1,82 kg), penetrante: 1 m di cemento sotto 5 m di terra | 650 | 1,1–3 km | sì, **dal 1983** | [M] `[AW-S13]` `[ENW-S13]` |
| S-13T | 122 mm | 75 kg | 21 kg (1,8 kg), due moduli in tandem | 500 | 1,1–4 km | Prove di stato 1984, data servizio n.d. | [M] `[AW-S13]` |
| **S-13-OF** | 122 mm | 69 kg | 33 kg (7 kg), a schegge | 530 | 1,6–3 km | sì, **dall'inizio del 1986** | [M] `[AW-S13]` |
| S-13D / DF | 122 mm | 68 kg | Combustibile-aria | 530 | 1,6–3 km | **no**: chiesto nel 1987 | [M] `[AW-S13]` |
| **S-24 / S-24B** | 240 mm | 235 kg | 123 kg (23,5 kg), 4000 schegge, spoletta di prossimità RV-24: scoppia a 3 m; raggio 300–400 m. B: motore a poco fumo | 413 | 2–3 km | sì | [M] `[AW-S24]` `[ENW-S24]` |
| **S-25-OF** | 340 mm (corpo 266) | 480 kg | 190 kg (27 kg) | | 4 km | sì, dal 6/1975 | [M] `[AW-S25]` `[ENW-S25]` |
| S-25-O | 420 mm (corpo 266) | 381 kg | 150 kg, 12 000 schegge | | 4 km | sì, dal 6/1975 | [M] `[AW-S25]` |
| S-25-OFM | 340 mm | n.d. | Penetrante | | | Probabile | [B] `[ENW-S25]` |

Effetti misurati sulla pista per S-25-OF, per il dossier 16: cratere di 3,2 × 0,6 m su calcestruzzo da 25 mm più 1 m di
sabbia `[AW-S25]` [M].

**Limite vero, da rendere in gioco.** In Afghanistan i razzi S-5 si aprivano a ventaglio dopo il lancio e il loro effetto
era giudicato scarso `[ENW-S5]` [M]. S-8 vale, per salva da un blocco, circa tre blocchi UB-32 di S-5 `[AW-S8]` [M].

### 4.2 Lanciatori dei razzi

| Lanciatore | Tubi | Massa | Note | Conf. |
|---|---|---|---|---|
| UB-16-57 | 16 × S-5 | 54 kg vuoto, 116 kg carico | Dagli anni '60 | [M] via estratto di `[ENW-S5]` |
| UB-32A-73 | 32 × S-5 | 103 kg vuoto, 264 kg carico | | [M] via estratto di `[ENW-S5]` |
| B-8M1 | 20 × S-8 | Circa 137 kg vuoto *n.v.* | Dal 1974 circa; preferito al B-8M | [M], massa [B] `[AW-S8]` |
| B-13L | 5 × S-13 | 160 kg vuoto | | [M] via estratto di `[ENW-S13]` |
| APU-68UM2 | 1 × S-24 | n.d. | Rotaia, anche per Kh-23 | [M] `[RUW-SU24]` |
| O-25 | 1 × S-25 | n.d. | Tubo a perdere | [M] `[ENW-S25]` |

**Razzi in baia** [B]. Blocchi e tubi sparano con le porte aperte, e un trapezio dovrebbe portarli fuori dal flusso: tempo
di baia aperta lungo, quindi firma alta. Se mai se ne volesse uno, l'S-24B su rotaia è il candidato: una sola arma, 2,33 m,
poco fumo. Non è una raccomandazione.

---

## 5. Bombe a caduta libera

Tabelle e note di sgancio complete in dossier 03 §3.

### 5.1 Uso generale e frammentazione

| Bomba | Ø × L (mm) | Massa | Esplosivo | Note | 1986 | Prizrak |
|---|---|---|---|---|---|---|
| FAB-100 | 267 × 964 | circa 100 kg | n.d. | Su-25; 4 su trave multipla. Misure: `[VM-FAB100]` `[ENW-BOMBS]` [M] | sì | B |
| OFAB-100-120 | 273 × 1300 | 133 kg | 42 kg | Su-24: 36 | sì | B: 12 |
| FAB-250 M-54 | 325 × 1795 | 268 kg | 97 kg | Su-24: 28 | sì | B: 5 |
| **FAB-250 M-62** | 300 × 1924 | 227 kg | 100 kg | Su-24: 14 | sì | B: 6 |
| OFAB-250-270 | 325 × 1456 | 266 kg | 94–97 kg | 500–16 000 m, 500–1500 km/h | sì | B: 6 |
| FAB-250TS | 300 × 1500 | 260 kg | 61,4 kg | Pareti spesse, solaio fino a 1 m | sì | B: 6 |
| FAB-500 M-54 | 450 × 1790 | 528 kg | 201 kg | | sì | B: 3 |
| **FAB-500 M-62** | 400 × 2425 | 500 kg | 200–300 kg, conflitto | 570–12 000 m, 500–1180 km/h; Su-24: 10; MiG-27K: 8 | sì | B: 3 |
| FAB-500T | 400 × 2425 | 477 kg | 191 kg | Resiste al calore | sì | B: 3 |
| FAB-500TS | 400 × 1500 | 509 kg | 102,1 kg | Solaio fino a 1,25 m | sì | B: 3 |
| FAB-1500 M-54 | 630 × 2765 | 1550 kg | 675,6 kg | Su-24: 3. Misure in conflitto: 630 × 2765 per la M-54 `[AC-FAB1500]` `[KOM-FAB1500]`, 580 × 3000 per la FAB-1500 in altre tabelle `[ENW-BOMBS]` [B]. Entra in baia in entrambi i casi | sì | B: 1 |

### 5.2 Frenate per bassa quota

| Bomba | Massa | Esplosivo | Sgancio | 1986 | Prizrak |
|---|---|---|---|---|---|
| FAB-500Sh | n.d. | n.d. | 85–500 m, 770–1500 km/h; dal 1969. Misure non trovate: il modello usa quelle della ShN (STIMA) | sì | B: 3 |
| **FAB-500ShN** | 513 kg | 221 kg | 30–1200 m, 770–1500 km/h; dal 1976. 450 × 2190 mm da una tabella di Wikipedia con colonne sfalsate altrove `[ENW-BOMBS]` [B] | sì | B: 3 |
| FAB-500ShL | n.d. | n.d. | 30–1000 m, 550–1100 km/h; **dal 1986** | sì, nuova | B: 3 |
| **OFAB-250ShN / ShL** | 275 / 266 kg | 93 kg | 25–500 m, 530–1200 km/h; ShL scoppia a 3–5 m. La ShN 325 × 1966 mm `[RUW-BOMBS]` [B] | sì | B: 5 |

### 5.3 Antipista e bunker

| Bomba | Massa | Esplosivo | Sgancio | Effetto | 1986 | Prizrak |
|---|---|---|---|---|---|---|
| BetAB-500 | 477 kg | 76 kg | 30–5000 m, 600–1200 km/h | Penetrazione legata alla quota | sì | B: 3 |
| **BetAB-500ShP** | 380 o 424 kg | 77 kg | 170–1000 m, 700–1150 km/h | Paracadute poi razzo; cratere 4,5 m | sì, data n.d. | B: 3 |

### 5.4 Incendiarie

Righe nuove rispetto al dossier 03. Dati `[AW-ZAB500]` `[AW-ZB500]` `[AW-FZAB500]` [M].

| Arma | L × Ø (mm) | Massa | Riempimento | Note | 1986 | Prizrak |
|---|---|---|---|---|---|---|
| ZAB-500-400 | 1500 × 450 | 410 kg | 143 kg (VMS-2) | Dai primi anni '50; 750–20 000 m, fino a 1500 km/h | Vecchia | B: 3 |
| ZAB-500-350 / 350R | 1500 × 450 | 350 / 353 kg | 93 kg | | Vecchia | B: 4 |
| **ZAB-500Sh** | 1500 o 1954 × 450 | 418,5 / 428 kg | 195 kg | Frenata per bassa quota; contiene 9,1 kg di fosforo bianco | Probabile | B: 3 |
| ZAB-500V | 2490 × 400 | 378 kg | 116 kg (SPFM) | | Probabile | B: 4 |
| ZAB-250-200 | 1500 × 325 | 202 kg | 60 kg | Wikipedia in russo e in tedesco concordano `[RUW-BOMBS]` `[DEW-BOMBS]` [M]; prima già nella guida `[JMU-BOMB]` | Probabile | B: 6 |
| **FZAB-500** | 1540 × 450 | 478 kg | 238 kg | Esplosiva e incendiaria: 12 kg di esplosivo, 164 kg pirotecnici | Probabile | B: 3 |
| FZAB-500M | 2500 × 450 | 500 kg | 135 kg | 86 kg di esplosivo, 49 kg pirotecnici; perfora 200 mm di cemento armato; fino a 100 focolai entro 70–80 m; 200–22 000 m. La fonte la lega al modulo MPK | Forse tarda: non usarla senza data | B: 3 |
| **ZB-500Sh** | 2503 | 275 kg | 220 kg (SPFM) | Serbatoio incendiario senza impennaggi e senza carica: solo da bassa quota | sì | B: 5 per massa |
| ZB-500ShM | 2503 | 317,5 kg | 260 kg | | Probabile | B: 5 |
| ZB-500GD | 2500 | 270–343 kg | 218–290 kg | | sì `[GS-BOMBS]` | B: 4 |
| ZB-500AS | 2802–2833 | 312–335 kg | 264–272 kg | | Incerta | B: 4 |
| ZB-500RT | 2470 | 434 kg | 305 kg | | Incerta | B: 3 |
| OFZAB-500 | 2500 × 450 | 500 kg | 250 kg + 37,5 kg | Sostituisce la FOZAB-500; data n.d. | Incerta: non usarla senza data | B: 3 |

**Uso sulla carta.** Le fonti indicano aerei in piazzola, radar, autocolonne, depositi di carburante e piccoli edifici
`[AW-ZAB500]` `[AW-ZB500]` [M]. Con neve o pioggia la ZAB-500-400 va usata solo a colpo diretto `[AW-ZAB500]` [M]: buona
regola meteo per il gioco, da collegare ai dati del dossier 07. Agganciano gli incendi dinamici del dossier 16.

### 5.5 Combustibile-aria

**ODAB-500P / PM**: 520 kg, 193 kg di combustibile, 500 × 2280 mm; 200–1000 m, 500–1100 km/h. Raggio efficace 30 m su
aerei in parcheggio e personale allo scoperto [M] `[AW-ODAB]`. Date non trovate; il Su-25 porta la 500P `[RUW-SU25]` [M].
Prizrak: B: 3. **Non per bersagli rinforzati.**

### 5.6 Cassette e contenitori di submunizioni

| Arma | Contenuto | Massa | 1986 | Prizrak |
|---|---|---|---|---|
| RBK-250 PTAB-2,5M | 42 controcarro a carica cava | circa 250 kg | sì | B: 6 |
| RBK-250-275 AO-1SCh | 150 frammentazione | circa 275 kg | sì | B: 5 |
| RBK-250 ZAB-2,5M | Incendiarie | 195 kg; 325 × 1492 mm | sì | B: 6 |
| **RBK-500 AO-2,5RT(M)** | 108 frammentazione | 504 kg; 450 × 2500 mm | sì | B: 3 |
| RBK-500 PTAB-1M | 268 controcarro | 427 kg; 450 × 1954 mm | sì | B: 3 |
| RBK-500 ShOAB-0,5 | 546–565 a sfere | 334–344 kg | sì | B: 4 |
| RBK-500 ZAB-2,5SM | Incendiarie | 480 kg | sì | B: 3 |
| **KMGU-2** | 8 blocchi BKF: 12 AO-2,5RT, oppure 12 mine controcarro PTM-1, oppure 156 mine PFM-1S a blocco | 525 kg carico; 3700 × 460 × 545 mm; 30–1000 m, 500–1100 km/h | sì | Blocchi BKF interni come dispensatore [B] |

Fonti e confidenza in dossier 03 §3.5. Date delle singole cassette non trovate: tutte precedenti al 1986 secondo la
letteratura, con confidenza [M].

### 5.7 Bombe speciali e ausiliarie

Righe nuove rispetto al dossier 03. Interessano in particolare ricognizione e notte.

| Arma | Scopo | Dati | Uso possibile | Conf. |
|---|---|---|---|---|
| **SAB-250-200** | Illuminante | 201 kg; 325 × 1492–1500 mm, alette 406–410 mm `[AC-SAB]`; 7 fiaccole con paracadute; almeno 8,19 milioni di cd in tutto (1,17 per fiaccola), almeno 6 min; tempo caratteristico 21,9 s. In regolamento cecoslovacco del 1968 | Illuminare per bombardare o vedere di notte; **svela l'attacco** | [M] `[AC-SAB]` `[FX-SAB]` `[GS-BOMBS]` |
| SAB-100 | Illuminante | n.d. | Come sopra, più piccola | [B] esistenza nota, dati assenti |
| **FOTAB-100-80** | Lampo per foto notturne | 100 kg di calibro; 80 kg, 1052 × 280 mm, alette 310 mm `[AC-FOTAB]` `[PLW-FOTAB]` | Foto notturna con il fotoregistratore; **svela** | [M] `[GS-BOMBS]` `[JMU-BOMB]` |
| **FOTAB-250T / 250-215** | Lampo per foto notturne | 250 di calibro; circa 216 kg `[CA-BOMBS]` [B] | Come sopra | [M] `[GS-BOMBS]` |
| **AGITAB-500-300** | Volantini | 500 di calibro; involucro sottile con espulsione di coda `[CA-BOMBS]` [B] | Missione di propaganda, senza vittime | [M] `[GS-BOMBS]` |
| OMAB-D / OMAB-N | Orientamento sul mare, giorno e notte | n.d. | Navigazione sul Baltico | [M] `[ENW-BOMBS]` |
| DOSAB / NOSAB | Segnalazione di riferimento, giorno e notte | n.d. | Marcare per i gregari, IA | [M] `[ENW-BOMBS]` |
| DAB | Fumogena | n.d. | Schermo, addestramento | [M] `[ENW-BOMBS]` |
| IAB | Simulazione di esplosioni | n.d. | Esercitazioni nel mondo vivo | [M] `[ENW-BOMBS]` |
| P / PAB | Da esercitazione | n.d. | Addestramento finale del gioco | [M] `[ENW-BOMBS]` |
| PLAB | Antisommergibile | n.d. | Baltico, aviazione navale: IA | [M] `[ENW-BOMBS]` |
| ASK | Contenitore di soccorso | n.d. | Soccorso del mondo vivo | [M] `[ENW-BOMBS]` |

**Armi chimiche e nucleari.**
- **Chimiche** (categorie KhAB, AK e affini): solo per completezza d'elenco; **non proposte per il gioco** e non schedate.
- **Nucleari tattiche**: RN-24 (500 kg), RN-28 (250 kg; Su-24: fino a 2), TN-1000 e TN-2000 nell'armamento del Su-24; potenze
  in conflitto `[GS-NUKE]` `[RUW-SU24]` [B]. Sono storicamente il carico per cui il Su-17 e il Su-24 si addestravano
  `[RUW-SU17]`, quindi fanno parte del contesto. **Non proposte come arma giocabile**: una guerra nucleare non ha missioni
  da volare il giorno dopo, e la visione non la prevede. Se ne può tener conto nel briefing e nella dottrina.

---

## 6. Contenitori non d'arma e consumabili

| Voce | Cosa | Dove è trattato |
|---|---|---|
| SPS-141/142/143, Geran', Gardeniya, Sorbtsiya | Disturbo. Lo SPS-141 nasce contro l'HAWK `[DCS-SPS]` [B] | Dossier 02 §4.2 |
| KKR-1 e seguenti | Ricognizione per Su-17: foto diurne e notturne con cartucce illuminanti FP-100 `[RUW-SU17]` [M] | Dossier 18 §3.2 |
| Rakurs | Ricognizione in baia, finzione di progetto | `docs/05_concept_ricognizione.md` |
| Delta-NG, Metel'-A, Vyuga-17 (L-086), Fantasmagoriya, PK-9 Tekon | Guida e designazione per Kh-23, Kh-28, Kh-27PS/58, Kh-59 | §3 e dossier 03 |
| PTB-800 | Serbatoi da 800 l: MiG-27K fino a 3 `[RUW-MIG27]` [M] | `est` |
| PPI-26 / PPR-26, PPI-50 / PPR-50 | Bengala e chaff; ASO-2V, APP-50 | Dossier 03 §6 |

---

## 7. Lanciatori e attacchi

| Attacco | Per | Dati | Conf. |
|---|---|---|---|
| APU-60-1 / APU-60-2 | R-60M, 1 o 2 | 32 / 34 kg | [M] 03 §4.1 |
| P-72 / APU-73-1 | R-73 | A rotaia | [A] 03 §4.2 |
| APU-470 / **AKU-470** | R-27; a rotaia / a eiezione | L'AKU è il più adatto a una baia | [A] 03 §4.3 |
| APU-68UM / UM2 / UM3 | Kh-23, Kh-25, S-24 | A rotaia | [A] 03 §2.1 `[RUW-SU24]` |
| **AKU-58 / AKU-58-1** | Kh-29, Kh-31, Kh-58, Kh-59 | Eiettore; 185 kg vuoto; 3810 × 130 × 220 mm | [M] 03 §2.4 |
| PU-28 | Kh-28 | | [M] `[RUW-SU24]` |
| BD3-U, BD3-USK-B, BD4-U | Bombe; BD4-U fino alla FAB-1500 | | [M] `[RUW-SU24]` |
| MBD3-U6-68, MBD3-U2 | Travi multiple: fino a 6 o 2 bombe | Su-24: 14 FAB-250 M-62 o 36 OFAB-100-120 | [M] `[RUW-SU24]` |
| MBD2-67U | Trave multipla leggera: 4 FAB-100 | Su-25; sigla incerta | [B] `[RUW-SU25]` |

**In baia** vanno inventati eiettori di bombe e trapezi per i missili a rotaia: l'URSS non li documenta per i caccia
(dossier 03 §9, punto 14; dossier 17).

---

## 8. Che cosa portavano gli aerei veri

Riscontro per non attribuire al Prizrak una dotazione senza storia. Dati [M], tutti `[RUW-*]`.

| Aereo | Cannone | Aria-aria | Guidate | Bombe e razzi |
|---|---|---|---|---|
| **Su-24M** | GSh-6-23, 500; fino a 3 SPPU-6 | 2 R-60 | 4 Kh-23M o Kh-25MR o Kh-25ML; 3 Kh-29L o T; 2–3 Kh-59; 6 S-25L; 2 Kh-58; KAB-500L, KAB-1500L, KAB-1500TK | 3 FAB-1500, 10 FAB-500 M-62, 14 FAB-250 M-62, 28 FAB-250 M-54, 36 OFAB-100-120; RBK, ZB-500; S-5, S-8, S-24, S-25 |
| **MiG-27K** | GSh-6-30A, 260–300; fino a 2 SPPU-22 | Fino a 4 R-13M o R-60(M) | 2 Kh-29L; 4 Kh-25ML; 2 Kh-23M; 2 Kh-27PS; KAB-500L, KAB-500Kr | 8 FAB-500, 9 FAB-250, 22 OFAB-100; 4 ZB-500; 4 UB-32, 4 B-8M; 4 S-24; 4000 kg su 7 punti |
| **Su-17M3/M4** | Due cannoni interni NR-30 *n.v.*; SPPU-22-01 | 2 R-13, R-60, R-73 | Kh-23, Kh-25, Kh-29, Kh-58 | Bombe, KMGU, UB-16, UB-32, B-13L; S-8, S-25 |
| **Su-25** | GSh-30-2, 250; SPPU-22-1 | 2 R-60 | Kh-25ML, Kh-29L con Klen-PS | FAB-100/250/500, RBK-250/500, KMGU-2, ZB-500, ODAB-500P; S-5, S-8, S-13, S-24, S-25 |

**La conclusione utile.** La macchina più vicina al Prizrak per sistema di puntamento è il **Su-24M**, con Kaira-24: tutto
ciò che è guidato a laser nella lista il Su-24M lo portava davvero. Il limite non è la disponibilità ma la baia.

---

## 9. Esclusi per data

Non proporre per il 1986. Motivi e fonti in dossier 03 §0–§5, salvo dove indicato.

| Arma | Perché |
|---|---|
| R-73M / R-74, R-27P / EP / AE, R-27ER / ET | Dopo il 1989 o in servizio dal 1990 |
| R-77 (AA-12) | Anni '90 *n.v.* |
| Kh-25MT, MTP, MA; Kh-25MPU senza data | Saloni del 1993–99 |
| Kh-29TE, Kh-29TD; Kh-58U; Kh-59M; Kh-31A | Anni '90 o non adottata prima del 1991 |
| Kh-35, Vikhr | Anni '90 e oltre *n.v.* |
| KAB-500S, KAB-…LG | Anni 2000 |
| OFAB-500U, BetAB-500U, RBK-500U, RBK-500 SPBE-D | Anni '90 o successivi |
| S-13D / DF | Sviluppo chiesto nel 1987 `[AW-S13]` |
| S-5U, B-8S7, S-8OFP | Ben dopo il 1990 `[ENW-S5]` `[AW-S8]` `[ENW-S8]` |

---

## 10. Spunti per il Prizrak

Proposte, non decisioni [B]. Le figure bersaglio sono sempre inventate, secondo la scelta già presa per le missioni di
comando.

| Missione | Armi coerenti | Perché |
|---|---|---|
| **Ricognizione a basso profilo** | Niente, o 2 R-60M nelle laterali; Rakurs in baia | Tiene le baie chiuse; il GSh-301 resta come ultima risorsa |
| **Ricognizione notturna con lampo** | FOTAB-100-80, oppure SAB-250-200 | Scelta interessante: si ottiene l'immagine ma si viene visti |
| **Sabotaggio di infrastrutture** | KAB-500L, Kh-25ML su trasformatori e ponti; ZAB-500Sh, FZAB-500 su depositi; BetAB-500ShP su piste | Si collega a reti e ponti già nel teatro (nodo 28) |
| **Interdizione di strade** | Blocchi BKF con PTM-1, RBK-500 AO-2,5RT | Le colonne hanno già un comportamento (nodo 24) |
| **Antiradar** | Kh-58, Kh-25MP; Kh-27PS come alternativa | Kh-31P solo 1988–89 |
| **Bersagli di comando** (posto comando, convoglio, elicottero) | KAB-500Kr di giorno, KAB-500L di notte; RBK-500 ShOAB-0,5 sui mezzi leggeri; GSh-301 con nastro OFZ/BR; R-60M o ME-30 sugli elicotteri | Il GSh-301 dietro lo sportello è già nella visione |
| **Bunker e rifugi** | KAB-1500L-Pr, KAB-500Kr, Kh-29L/T, FAB-500TS | Dossier 03 §7 |
| **Volantini** | Nessuna: l'AGITAB-500-300 è fuori dal lotto (6/11/2026) | Idea accantonata |
| **Aria-aria** | R-73, R-27T silenzioso, R-27R con emissione; GSh-301 | Dossier 03 §8.3 |

**Scelta fatta il 5/11/2026: solo baie interne.** Niente piloni esterni: il catalogo giocabile si limita alle colonne `B`,
`L`, `F`.

**Lancio di razzi dalle baie:** escluso, per il tempo di baia aperta.

### 10.2 Serbatoio di baia (scelta del 6/11/2026)

**Regola.** Un serbatoio di baia può prendere il posto del carico di una baia principale, al massimo uno per baia. Finzione di
progetto [B], con precedenti reali: serbatoi amovibili nella baia bombe del Tu-16 (https://nuke.fas.org/guide/russia/bomber/tu-16.htm) [M]; serbatoi
ausiliari sull'F-111 [B], da riscontrare. Per il Su-24 non ho trovato conferme.

| Voce | Valore | Da dove |
|---|---|---|
| Massa con guscio | 1600 kg | limite della baia, dossier 03 §8.2 |
| Guscio | circa 150 kg | STIMA [B] |
| Carburante | circa 1450 kg, 1835 l a 0,79 kg/l | CALCOLO |
| Ingombro del modello | 3,6 × 1,0 × 0,7 m | STIMA [B] |
| Con 1 serbatoio | 10,75 t di carburante; raggio circa +135 km tutto basso, fino a circa +330 km alto-basso-alto | CALCOLO, tetto |
| Con 2 serbatoi, senza armi in baia | 12,2 t; circa +275 km, fino a circa +660 km | CALCOLO, tetto |

I guadagni vengono da 5,3 kg/km in basso e 2,2 kg/km in alto (`data/aerei/prizrak/aereo.toml`), senza contare la massa in più.

**Vincoli per il gioco.** Montato a terra, non si cambia in volo e non si sgancia. Non aggiunge firma, e non chiede di aprire le
porte. Con un solo serbatoio l'aereo è sbilanciato di lato di circa 4 cm: va consumato per primo. Un colpo in baia diventa fuoco o
perdita. Longitudinalmente sposta il baricentro di circa 2 cm.

### 10.3 Scelte sul cannone (6/11/2026)

- **Raffica:** nessun taglio a 7–15 colpi: il raffreddamento a evaporazione rende più credibile il limite di `[ENW-GSH301]`.
  Raffica normale di circa 15 colpi (circa 0,5 s), dieci raffiche in dotazione; si può tenere premuto fino ai 150, ma una raffica
  lunga consuma l'acqua e la canna [B]. Il tiro non è nel motore.
- **Sportello:** selettore a tre posizioni, CHIUSO, AUTO, APERTO, nel motore dalla 0.36.1. Si muove in 0,4 s (STIMA). In AUTO si
  aprirà al tiro; finché il tiro non c'è resta chiuso. Aperto, la firma sale di ×4 di fronte e da sopra: il dossier 01 §7.9 dà
  +0,1–0,5 m² frontali, e il formato ha solo fattori, quindi su 0,03 m² resta in fondo a quell'intervallo. STIMA [B]. Sull'F-22 lo
  sportello si apre solo durante il tiro, per lo stesso motivo (https://boltflight.com/the-f-22-raptors-20mm-gun-system-design-capabilities-and-tactical-role/) [M].
- **Posizione:** sulla spalla sinistra, volata a 7,5 m dal muso, dietro l'abitacolo e dietro il bordo della presa, circa 0,5 m sopra di
  essa; arma lunga circa 2 m, baricentro a 8,5 m. Tre ragioni: i gas di sparo non entrano nel motore (rischio di stallo [B]), la vampata non
  acceca il pilota di notte, e da sotto la fusoliera copre lo sportello. Cannoni in radice d'ala anche su F-22 [M] e, a memoria, su MiG-29 e
  Su-27 (*n.v.*). Posizione e misure: STIMA [B] di progetto.

### 10.1 Il lotto largo (scelta del 5/11/2026)

> **Nota.** Questo paragrafo è il lotto com'era **prima dell'8/11/2026**, tenuto come storia delle scelte. Le decisioni
> dell'utente successive l'hanno ristretto (*corretto secondo `docs/07` (registro dell'8, 9 e 10/11/2026) e il dossier 29 §1 e §12, 2026-12-04*):
> - **8/11:** fuori le **cassette e i dispensatori** (RBK-250, RBK-500, blocchi BKF); fuori dalle baie **R-27T e R-24R/T**,
>   perché l'AKU-470 espelle solo l'R-27R (29 §4.3); fuori **Kh-25ML, Kh-25MR, Kh-25MP, Kh-27PS, Kh-23 e Kh-23M** (niente
>   armi a comando; fra le antiradar resta la Kh-58) e la **KAB-1500TK**.
> - **9/11:** **Kh-29L** fuori dal carico (dati e codice tenuti): dalla baia aperta il cercatore non vede la macchia del laser.
> - **10/11:** aria-aria con **R-27R** nella baia principale, **R-73** e **R-60M** nelle laterali sul trapezio a rotaia
>   (dichiarato finzione); **R-13M** fuori dal carico.
> - Guidate aria-superficie rimaste: **Kh-29T, KAB-500Kr, KAB-1500L, Kh-58**. Per le altre famiglie (cannone, bombe a caduta
>   libera, frenate, antipista, incendiarie, speciali) fa fede lo stato in `docs/09_catalogo_e_percorso.md`.
> - Date: l'R-27R è in produzione e nei reparti dal 1984, ma l'**adozione formale è del 1987** (29 §1 n. 7); le date
>   trovate per tutte le armi sono nella tabella del 29 §12. Masse e misure di FAB-500Sh e FAB-500ShL ora ci sono (29 §1 n. 11).

**Regola.** Entra ciò che è segnato `B`, `L` o `F` ed è in servizio nel 1986, anche se probabile o in uscita. Resta fuori ciò
che ha data incerta, non è confermato in linea, oppure è già indicato come arma per l'IA. Essere nel lotto non vuol dire
essere nel motore: il blocco del carico e del cannone resta sospeso, e `data/armi/` non cambia.

| Famiglia | Armi del lotto |
|---|---|
| **Cannone** | GSh-301, 150 colpi: OFZ-30-GSh, OFZT-30-GSh, BR-30-GSh, AP-T |
| **Aria-aria** | R-60M, R-13M, R-73 (laterali); R-27R, R-27T, R-24R, R-24T (principali) |
| **Bombe guidate** | KAB-500L, KAB-500Kr, KAB-1500L (-F, -Pr), KAB-1500TK |
| **Missili laser e TV** | Kh-25ML, Kh-29L, Kh-29T |
| **Missili a comando** | Kh-25MR, Kh-23, Kh-23M (emettono) |
| **Antiradar** | Kh-25MP, Kh-27PS, Kh-58 |
| **Uso generale** | FAB-100, OFAB-100-120, FAB-250 M-54 e M-62, OFAB-250-270, FAB-250TS, FAB-500 M-54 e M-62, FAB-500T, FAB-500TS, FAB-1500 M-54 |
| **Frenate** | FAB-500Sh, FAB-500ShN, FAB-500ShL, OFAB-250ShN, OFAB-250ShL |
| **Antipista** | BetAB-500, BetAB-500ShP |
| **Incendiarie** | ZAB-250-200, ZAB-500Sh, ZAB-500V, FZAB-500, ZB-500Sh, ZB-500ShM, ZB-500GD |
| **Combustibile-aria** | ODAB-500P |
| **Cassette** | RBK-250 PTAB-2,5M, AO-1SCh e ZAB-2,5M; RBK-500 AO-2,5RT(M), PTAB-1M, ShOAB-0,5 e ZAB-2,5SM |
| **Dispensatore in baia** (FINZIONE) | Blocchi BKF con AO-2,5RT o PTM-1 |
| **Speciali** | SAB-250-200, FOTAB-100-80 |

**Fuori, e perché.**
- **Data o servizio incerti:** ME-30, Kh-25 prima serie, KAB-500-OD, FZAB-500M, OFZAB-500, ZB-500AS, ZB-500RT.
- **Vecchie, in linea non confermata:** ZAB-500-400, ZAB-500-350. Rientrano se si trova che erano ancora in uso.
- **Non entrano in baia:** Kh-59, Kh-28, S-25L, R-40.
- **Lasciate all'IA:** R-23R, R-23T, R-3S.
- **Mine antiuomo PFM-1S:** il mondo non ha bersagli per cui simularle.
- **Senza dati fisici:** SAB-100, OMAB, DOSAB, NOSAB, DAB, IAB, P, PLAB, ASK.
- **Lasciate perdere (scelta del 6/11/2026):** FOTAB-250T e AGITAB-500-300: non se ne trovano le misure.
- **Armi alternative al GSh-301:** GSh-6-23 e GSh-23L, perché la visione ha già scelto il cannone.

**Disponibilità per anno.** Tutto il lotto è in servizio nel 1986, ma le missioni vanno dal 1983 al 1989:

| Dal | Armi |
|---|---|
| 1984 | **GSh-301** (14/4), R-73 (22/6), R-27R e R-27T, KAB-500Kr |
| 1986 | FAB-500ShL |
| 1988, in aggiunta | Kh-31P, rara |
| Fine 1989, in aggiunta | R-27ER, R-27ET, come prototipi |

Le altre armi del lotto sono già in servizio nel 1983, o probabilmente tali: per KAB-1500, BetAB, RBK, ZB-500, ZAB-500 e
ODAB-500P la data esatta non è stata trovata.

**Dati da completare prima di usarle:** FAB-100, FAB-500Sh e FAB-500ShL (massa); FAB-1500 M-54 (misure da scegliere); ZAB-250-200, ODAB-500P
(date). Il lotto conta una sessantina di armi: conviene modellarle per famiglia, con
parametri comuni, più che una alla volta [B].

**Scelta del 5/11/2026: valgono le date vere.** Ogni arma è disponibile solo dalla sua data di servizio, anche per il Prizrak:
niente consegne in anticipo al prototipo. Quindi fino ad aprile 1984 il Prizrak vola senza cannone, e prima delle date di questa
tabella senza R-73, R-27 e KAB-500Kr. Per l'aria-aria restano R-60M, R-24 e R-13M, per l'attacco le armi laser e le antiradar già
in linea. Dove la data è nota solo come anno vale l'anno; dove manca, la regola aspetta che la data si trovi.

---

## 11. Lacune

Quelle del dossier 03 §9 restano aperte. In più:

1. **Proietti da 30 mm**: massa della carica di OFZ e BR; data di adozione del ME-30; penetrazione del BR-30-GSh.
2. **GSh-30-1**: limite di raffica vero (7–15 o 150 colpi, §1.1).
3. **Bombe speciali**: SAB-100, FOTAB-250, OMAB, DAB, AGITAB senza dati fisici completi. Servirebbero manuali d'epoca: il
   regolamento cecoslovacco citato per la SAB-250-200 (Let-24-5, 1968) è il tipo di fonte giusto.
4. **Razzi**: date di servizio delle singole varianti S-5, S-8 e di S-13T, S-24B, S-25-OFM; dati di S-25L, masse del B-8M1.
5. **ZB-500 e ZAB-500**: quali modelli erano in linea nel 1986; data di FZAB-500M e OFZAB-500.
6. **Armamento per reparto**: chi aveva cosa in Germania nel 1986 (dossier 05 e 13) non è stato incrociato con questa lista.

---

## 12. Fonti

Sigle già definite nel dossier 03 §10, tra cui `[AW-GSH301]`, `[AW-GSH302]`, `[AW-GSH623]`, `[AW-GSH23]`, `[AW-ODAB]`,
`[ENW-BOMBS]`, `[RUW-SU24]`. Fonti nuove, consultate il 5/11/2026.

**airwar.ru («Ugolok neba»), pagine lette per intero o nelle tabelle:**
- `[AW-GSH630]` http://www.airwar.ru/weapon/guns/gsh630.html
- `[AW-S5]` http://www.airwar.ru/weapon/anur/s5.html (la tabella finale dà solo calibro e gittata)
- `[AW-S8]` http://www.airwar.ru/weapon/anur/s8.html
- `[AW-S13]` http://www.airwar.ru/weapon/anur/s13.html
- `[AW-S24]` http://www.airwar.ru/weapon/anur/s24.html
- `[AW-S25]` http://www.airwar.ru/weapon/anur/s25.html
- `[AW-X23]` http://www.airwar.ru/weapon/avz/x23.html
- `[AW-X27]` http://www.airwar.ru/weapon/avz/x27.html
- `[AW-X28]` http://www.airwar.ru/weapon/avz/x28.html
- `[AW-K13]` http://www.airwar.ru/weapon/avv/k13.html
- `[AW-K13M]` http://www.airwar.ru/weapon/avv/k13m.html
- `[AW-K23]` http://www.airwar.ru/weapon/avv/k23.html
- `[AW-K40]` http://www.airwar.ru/weapon/avv/k40.html
- `[AW-ZAB500]` http://www.airwar.ru/weapon/ab/zab-500.html
- `[AW-ZB500]` http://www.airwar.ru/weapon/ab/zb500pt.html
- `[AW-FZAB500]` http://www.airwar.ru/weapon/ab/fzab-500.html
- `[AW-OFZAB500]` http://www.airwar.ru/weapon/ab/ofzab-500.html

**Wikipedia:**
- `[RUW-SU17]` https://ru.wikipedia.org/wiki/Су-17
- `[RUW-SU25]` https://ru.wikipedia.org/wiki/Су-25
- `[RUW-MIG27]` https://ru.wikipedia.org/wiki/МиГ-27
- `[RUW-23]` https://ru.wikipedia.org/wiki/23_×_115_мм
- `[RUW-GSH301]` https://ru.wikipedia.org/wiki/ГШ-30-1
- `[ENW-GSH301]` https://en.wikipedia.org/wiki/Gryazev-Shipunov_GSh-30-1
- `[ENW-S5]` https://en.wikipedia.org/wiki/S-5_rocket
- `[ENW-S8]` https://en.wikipedia.org/wiki/S-8_rocket
- `[ENW-S13]` https://en.wikipedia.org/wiki/S-13_rocket
- `[ENW-S24]` https://en.wikipedia.org/wiki/S-24_rocket
- `[ENW-S25]` https://en.wikipedia.org/wiki/S-25_(rocket)
- `[ENW-K13]` https://en.wikipedia.org/wiki/K-13_(missile) (letto tramite estratto di ricerca)
- `[ENW-KH28]` https://en.wikipedia.org/wiki/Kh-28

**Misure delle bombe, consultate il 6/11/2026:**
- `[VM-FAB100]` Museo della Vittoria, FAB-100 M-54: https://victorymuseum.ru/encyclopedia/technic/voenno-vozdushnye-sily/fugasnaya-aviatsionnaya-bomba-fab-100-m-54-sssr-/
- `[AC-FAB1500]` https://origin.armedconflicts.com/topic/view/186080
- `[KOM-FAB1500]` Kommersant: https://www.kommersant.ru/doc/6688040
- `[RUW-BOMBS]` https://ru.wikipedia.org/wiki/Авиационные_бомбы_(Россия)

- `[DEW-BOMBS]` https://de.wikipedia.org/wiki/Liste_von_sowjetischen_und_russischen_Fliegerbomben
- `[AC-FOTAB]` https://www.armedconflicts.com/FOTAB-100-80-t102837
- `[PLW-FOTAB]` https://www.wikiwand.com/pl/FOTAB-100-80
- `[BP-OFZ]` https://www.bulletpicker.com/cartridge_-30mm-hei_-ofz.html
- `[TG-30]` https://thesovietarmourblog.blogspot.com/p/30x165mm-cartridges.html
- `[KMGU-AV]` https://aviationz.narod.ru/vo/7/kmgu.html (KMGU-2: 3700 × 460 × 545 mm; il blocco BKF non ha misure proprie, e le sue sono una STIMA)

**Schede di produttori, moderne:**
- `[YU-30HE]` Yugoimport, 30 mm × 165 HE/HEI per GSh-30, 301, 30K: https://www.yugoimport.com/sites/default/files/documents/2023-12/30%20mm%20x%20165%20HE_HEI%20for%20GSh-30%2C%20301%2C%2030K%20eng..pdf
- `[YU-30AP]` Yugoimport, 30 mm × 165 AP: https://www.yugoimport.com/sites/default/files/documents/2023-12/30%20mm%20x%20165%20AP%20for%20GSh-30%2C%20301%2C%2030K%20eng..pdf
- `[ARC-30HEI]` Arcus, 30 × 165 HEI (GSh-6-30): https://arcus.bg/?p=21863
- `[ARC-30APT]` Arcus, 30 × 165 AP-T (GSh-6-30): https://arcus.bg/?p=21865
- `[VMZ-S5KP]` VMZ Sopot, S-5KP: https://vmz.bg/en/production/unguided-aircraft-rockets/neupravliaem-aviacionen-reaktiven-snariad-s-5kp
- `[VMZ-S5MO]` VMZ Sopot, S-5MO: https://vmz.bg/en/production/unguided-aircraft-rockets/neupravliaem-aviacionen-reaktiven-snariad-s-5mo

**Altre:**
- `[WS-UPK]` https://old.weaponsystems.net/weaponsystem/HH13%20-%20UPK-23.html
- `[WS-SPPU]` https://old.weaponsystems.net/weaponsystem/HH13%20-%20SPPU-22.html
- `[TWZ-POD]` The War Zone, sui contenitori cannone brandeggiabili: https://www.twz.com/40020/articulated-gun-pods-allowed-soviet-aircraft-to-fire-backwards-downwards-and-even-sideways
- `[POL-GSH23]` https://polot.net/en/gsz-23-air-gun-2020-3903 (letto tramite estratto di ricerca)
- `[GS-BOMBS]` GlobalSecurity, elenco delle bombe russe: https://www.globalsecurity.org/military/world/russia/bombs.htm
- `[GS-NUKE]` GlobalSecurity, bombe nucleari a gravità: https://www.globalsecurity.org/wmd/world/russia/nuke-bomb.htm
- `[JMU-BOMB]` Guida d'identificazione degli ordigni, James Madison University: https://www.jmu.edu/cisr/research/afghanistan-oig/01-bomb.pdf
- `[AC-SAB]` armedconflicts.com, SAB-250-200, che cita il regolamento Let-24-5 del 1968: https://www.armedconflicts.com/SOV-SAB-250-200-osvetlovacia-puma-t88488
- `[FX-SAB]` https://metis.fenixinsight.com/munition/bomb/sab-250-200 (solo riassunto pubblico)
- `[FX-S25L]` https://metis.fenixinsight.com/munition/rocket/s-25l (solo riassunto pubblico)
- `[WT-S25L]` https://wiki.warthunder.com/S-25L (fonte di gioco: solo [B], letta tramite estratto di ricerca)
- `[CA-BOMBS]` https://combatace.com/files/file/11667-soviet-bombs-pack/ (scheda di una modifica per un simulatore: solo [B], letta tramite estratto di ricerca)
- `[DCS-SPS]` https://forum.dcs.world/topic/166007-sps-141-questions-about-switches-combination (forum: solo [B])

**Testi da cercare per chiudere le lacune:** Y. Gordon, *Soviet/Russian Aircraft Weapons Since World War Two* (ISBN
1-85780-188-1), citato da Wikipedia; A. Širokorad, *Istorija aviacionnogo vooruženija*; Koll, *Soviet Cannon*; Markovskij e
Perov, *Nasledniki «eresov»* in «Kryl'ja Rodiny», sui razzi.
