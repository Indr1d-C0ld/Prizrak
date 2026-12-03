# 04 — Radar e difesa aerea della NATO, 1983–1989 (dossier per «Prizrak»)

> Ambito: i sensori e le armi che il Prizrak incontra dal lato NATO. Radar di scoperta e controllo a terra, catene
> d'ingaggio dei SAM e dei cannoni, radar aviotrasportati (AWACS e caccia) con i loro missili, organizzazione della
> difesa aerea integrata e differenze tra i teatri del gioco (Europa centrale, fianco nord e Baltico, Turchia, Iran e
> Golfo). Scopo: dare all'IA nemica parametri reali, così che sia simmetrica e senza trucchi, e indicare i punti deboli
> veri che il giocatore può sfruttare. Compilato: 30 ottobre 2026. Riferimenti alla visione: §4, §5, §6, §11 di
> `docs/00_VISIONE.md`. Non ripete i dossier 01–03: per la RCS del Prizrak vedi 01 §7.9, per la Beryoza 02 §4.1, per le
> armi antiradar 03.

---

## 0. Convenzioni e avvertenze

**Unità.** km, m, m/s, kg, MHz/GHz, kW/MW, µs, giri/min. 1 miglio nautico (nm) = 1,852 km. Le conversioni sono mie.

**Confidenza** (marcata accanto a ogni dato):
- **[A]** alta: fonte primaria, oppure due o più fonti indipendenti concordi.
- **[M]** media: una sola fonte affidabile (radartutorial.eu, designation-systems.net, FAS, GlobalSecurity, storie
  ufficiali o di reparto), oppure conoscenza consolidata non riverificata in questa sessione.
- **[B]** bassa: stima, fonte debole (forum, manuale di simulatore, sito divulgativo), oppure fonti in conflitto.

**STIMA** = valore proposto per il gioco, non dato storico. **PROPOSTA** = scelta di design.

**Sigle delle fonti** tra parentesi quadre, es. `[RT-TPS43]`. Elenco con URL nella §8.

**Bande.** Uso le lettere NATO e tra parentesi quelle IEEE (tabella in 02 §0.1). Attenzione: «banda C» NATO è
0,5–1 GHz (UHF), «banda C» IEEE è 4–8 GHz. Molte fonti le confondono (vedi il PAR dell'HAWK, §2.3).

**Avvertenza generale.** Quasi nessuna fonte aperta dà la portata contro un bersaglio di RCS dichiarata. Le «portate
strumentali» sono il limite dello schermo, non della scoperta. Dove manca la RCS di riferimento lo dico. Il metodo
consigliato per il gioco (§6.1) è calibrare ogni radar su una portata di riferimento e scalarla con l'equazione radar,
invece di inventare potenze e guadagni che non si trovano.

**Formula di scala** usata in tutto il dossier (equazione radar, a parità di tutto il resto) **[A]**:
`R = R_rif × (σ / σ_rif)^(1/4)`. Esempio: un radar che vede un caccia di 5 m² a 100 km vede un bersaglio di 0,05 m² a
100 × (0,01)^0,25 ≈ 32 km. Orizzonte radar con terra a 4/3: `d [km] ≈ 4,12 × (√h_radar + √h_bersaglio)`, altezze in m
**[A]**.

---

## 1. Radar di scoperta e controllo a terra

### 1.1 Sintesi

| Radar | Paese, ruolo | Banda (NATO/IEEE), frequenza | Picco / media | Impulso, PRF | Fascio, rotazione | Portata strumentale | Conf. e fonte |
|---|---|---|---|---|---|---|---|
| **HADR** (Hughes HR-3000) | Germania, GEADGE (fisso, 3D) | F/S; 2,3–2,5 o 2,7–3,7 GHz | >1,5 MW / <32 kW (o >32 kW) | 96 / 36 µs; 60–1430 Hz | 1,1–1,7°; 5 giri/min (o 12 s/giro) | 445 km (240 nm) o 450 km | [B] cifre in conflitto `[RT-HADR]` `[DEWIKI-HADR]` |
| **MPR** (Thomson-CSF TRS 2201) | Germania, Danimarca, Olanda (fisso, 3D) | E/F/S | fino a 20 MW / fino a 40 kW | 4 µs; 250 Hz | 0,45°; 6 giri/min | 480 km | [A] `[RT-MPR]` |
| **AN/FPS-7** | Germania (Brockzetel fino al 1982) | D/L, 1250–1350 MHz | n.d. | n.d. | 3D a fasci sovrapposti | 500 km | [M] `[RT-FPS7]` |
| **AN/FPS-20** (fam. FPS-64…100) | siti USA e NATO | D/L, 1250–1350 MHz | 2 MW / 4,3 kW | 6 µs; 360 Hz | 1,3°; 3,3–10 giri/min | 428 km | [M] `[RT-FPS20]` |
| **AN/TPS-43E** | USAF in Germania, mobile 3D | E-F/S, 2,9–3,1 GHz | 2,8 MW / 6,7 kW (4 MW nella versione G) | 6,5 µs; 250 Hz (6 PRF scaglionate) | 1,1° az; 6 fasci 1,5–8,1° el, 20° totali; 6 giri/min | 450 km | [A] `[RT-TPS43]` `[WP-TPS43]` |
| **AN/TPS-70** | USA, mobile 3D (successore del TPS-43) | E-F/S, 2,9–3,0 GHz | 3,5 MW / 6,2 kW | 6,5 µs codificato QPSK; 250–275 Hz | 1,5°; 6 giri/min | 450 km | [M] `[RT-TPS70]`; nessun impiego in Europa 1983–89 trovato |
| **AN/TPS-44** | USAF, posti avanzati (FACP), 2D | D/L, 1,25–1,35 GHz | 1 MW / 1,1 kW | 1,4–4,2 µs; 267–800 Hz | 3,8°; 0–15 giri/min | n.d. | [M] `[RT-TPS44]` |
| **AN/FPS-117** («Seek Igloo», RRP-117) | Alaska dal 1983; NATO quasi solo dopo il 1990 | D/L, 1215–1400 MHz, 18 canali a salto casuale | ~20 kW (stato solido) | 800 / 100 µs compressi; 250 / 1100 Hz | 3,4° × 2,7°; 5 giri/min (6 in Germania) | 463 km | [A] `[RT-FPS117]` `[FAS-FPS117]` |
| **GE-592 / AN/TPS-59** | Belgio (fisso, 1979), RAF Type 92 (mobile) | D/L, 1215–1400 MHz | 46 kW | 0,18 / 1 ms; 180 / 625 Hz | 3,2° × <1,7° | 740 km | [M] `[RT-TPS59]` |
| **Martello S723** (RAF Type 91) | UK dal 1986; Bornholm (DK) operativo 1988 | D/L | 132 kW / 5 kW | 255 Hz | 1,6°; 6 giri/min; 6 fasci (8 nell'S723A) | 500 km | [A] `[RT-S723]` `[RP-T4]` |
| **Type 84** | UK (UKADGE, 2D) | D/L, ~1,2 GHz | 2,5 MW | 10 µs; 250 Hz | 4 giri/min; riflettore 18,3 × 6,6 m | n.d. | [M] `[RP-T84]` |
| **Type 85 «Blue Yeoman»** | UK | E-F/S, 2,75–3,25 GHz | 12 trasmettitori da ≥4,5 MW | 10 µs; 250 Hz | n.d. | n.d. | [M] `[RP-T4]` |
| **Type 93** (Plessey AR-320) | UK, 6 esemplari | E-F/S, ~3 GHz | 1,1 MW oppure 150 kW / 6–24 kW | n.d. | n.d. | 250 km **contro 1 m²** | [B] `[RP-T4]` |
| **Marconi S247/S266 + S244** | Norvegia (NADGE dal 1961–62), Turchia | S + L (antenne dorso a dorso); S244 quota | n.d. | n.d. | n.d. | n.d. | [A] siti `[NO-KV]` `[MRH-NADGE]`; parametri non trovati |
| **AN/FPS-110** | Norvegia, Danimarca (dal 1977) | n.d. | n.d. | n.d. | n.d. | n.d. | [A] siti `[NO-KV]` `[DK-ASTA]`; parametri non trovati |

**Note di lettura.**
- La portata contro 1–5 m² non è dichiarata da nessuna fonte, salvo il Type 93 (250 km su 1 m²) **[B]** e il TPS-43
  («copertura 3D completa a 447 km su un caccia o cacciabombardiere», RCS non detta) **[A]** `[RT-TPS43]`.
- **ECCM del TPS-43** **[A]** `[RT-TPS43]`: agilità di frequenza impulso per impulso; JATS (analisi del disturbo e scelta
  automatica della frequenza); impulso codificato contro il clutter; *sidelobe blanking*; MTI digitale coerente.
- **MPR** **[A]** `[RT-MPR]`: 12 fasci di ricezione sovrapposti in elevazione, un 13° canale per il *sidelobe blanking*,
  polarizzazione lineare o circolare, circuito Dicke-Fix e CFAR; elaborazione digitale anti-ECM aggiunta nel 1979,
  preamplificatori a stato solido nel 1982. Sei esemplari in Germania, installati 1969–73.
- **HADR** **[M]** `[RT-HADR]` `[DEWIKI-HADR]`: derivato dal radar navale AN/SPS-52; antenna a scansione di frequenza
  4,8 × 6 m sotto un radome di ~12 m; elaborazione digitale del clutter ed estrazione automatica dei plot. Le cifre di
  potenza, rotazione e portata sono in conflitto **[B]**.
- **FPS-117**: in Germania arriva soprattutto dopo il 1990 (Tempelhof è l'eccezione, data non trovata) **[M]**; in
  Islanda i 4 siti aprono nel 1992 **[A]** `[FAS-FPS117]`. Per il 1983–89 in Europa: **non pertinente**, salvo forse
  Berlino.

### 1.2 Germania Ovest: GEADGE e NADGE

- **GEADGE** sostituisce il vecchio sistema USA 412L nell'area della 4ATAF **[A]** `[BT-GEADGE]`. Contratto Hughes del
  30 aprile 1979, 378 milioni di DM. Previsto: 1 Sector Operations Centre, 4 CRC, 3 posti radar automatici e 1 sito di
  prova. Primi siti radar a maggio 1983, accettazione del sistema a settembre 1984 **[A]** `[BT-GEADGE]`.
- Stato reale **[A]** `[UAG-TACS2]` (bollettino dell'artiglieria contraerea USA, estate 1984): 4 CRC, 3 posti radar fissi
  a est, 2 posti radar **mobili**. Due HADR al sud e due al nord; a metà 1984 tre HADR erano in funzione, il quarto
  previsto entro l'anno. Il tipo di radar dei posti mobili **non è stato trovato**.
- Date **[M]** `[UAG-TACS1]`: posto radar del Großer Arber ottobre 1983; CRC Freising maggio 1984; CRC Lauda 1984 o 1985;
  CRC Meßstetten: il 412L si spegne a febbraio 1984 e il sito torna in linea con GEADGE a gennaio 1986. Per quasi due
  anni il settore di Meßstetten resta senza il suo CRC: buco di copertura reale.
- **Siti HADR**: Brockzetel, Uedem (Marienbaum), Erbeskopf, Meßstetten secondo un elenco; Meßstetten, Lauda, Uedem,
  Brockzetel secondo un altro **[B]** `[DEWIKI-HADR]` `[UAG-TACS2]`. HADR introdotto «dal 1984»; a Brockzetel dal 1982
  **[M]**.
- **Nord** **[M]** `[UAG-TACS1]`: Brekendorf con MPR e radar di quota S244 dal 1972, più un FPS-89; Brockzetel con FPS-7
  dal 1966 poi HADR; CRC Visselhövede dal 1972.
- **Siti MPR probabili**: Auenhausen/Brakel, Visselhövede, Brekendorf, Lauda, Freising, Erndtebrück (deduzione dai siti
  che poi ricevono il successore GM406F) **[B]**. Confermato solo Brekendorf **[M]**.
- **USAF**: 601st Tactical Control Wing a Sembach. TPS-43 dal 1969, TPS-43E dal 1982 circa. Reparti a Mehlingen, Prüm e
  Türkheim (Türkheim chiuso nel 1986) **[M]** `[MR-601]`.
- Il sito di Erbeskopf ospitava anche il posto comando contraereo alternativo dell'esercito USA, con tre radome **[M]**
  `[UAG-ADA2]`. Wasserkuppe aveva un centro di controllo missili dell'esercito USA collegato a 14 batterie HAWK lungo il
  confine (anni '60) **[M]** `[UAG-ADA2]`.

### 1.3 Altri paesi

- **Olanda**: MPR a Nieuw Milligen, in servizio dal 1971 al 2024 **[A]** `[JANES-MPR]`.
- **Belgio**: un GE-592 fisso dal 1979, sito non nominato (forse Glons) **[M]** `[RT-TPS59]`.
- **Regno Unito (UKADGE)**: Type 84 e 85 ancora in uso; Type 91 (Martello) dal 1986, 4 esemplari; Type 92 (GE-592), 2;
  Type 93, 6; Staxton Wold convertito entro il 1989 **[M]** `[RP-T4]`.
- **Norvegia** **[A]** `[NO-KV]` `[MRH-NADGE]`:
  - stazioni Marconi S247/S266 con due S244, in linea dal 1961–62 e ancora attive negli anni '80: Honningsvåg (CRP),
    Sørreisa (CRC), Kletkovfjell (per il CRC Reitan di Bodø), Os (per il CRC Gråkallen), Mågerø (CRC, con un FPS-88);
  - AN/FPS-110 a Kongsvinger, Gråkallen, Vardø, Rassegalvarre;
  - riempitori di vuoti Marconi S-600 (2D, facili da disturbare) a Iskuras e Maisavarre dal 1972;
  - gli HADR norvegesi (SINDRE I) entrano in servizio solo nel **1993** **[A]** `[TU-SINDRE]`: fuori finestra.
  - Coordinate **[M]**: Sørreisa 69°08'N 18°08'E; Gråkallen 63°25'N 10°15'E; Kletkovfjell 67°10'N 15°01'E; Vardø
    70°22'N 31°08'E. Mågerø è a Tjøme, circa 59,1°N 10,4°E **[B]**.
- **Danimarca** **[A]** `[DK-ASTA]`:

  | Sito | Coordinate | Radar 1983–89 |
  |---|---|---|
  | Skagen | 57°44'N 10°36'E | FPS-110 dal 1977 + FPS-6A (quota) |
  | Skrydstrup (Bæk Skov) | 55°16'N 9°14'E | FPS-110 dal 1977 + FPS-6A/6B |
  | Multebjerg | 56°00'N 12°19'E | radar di ricerca «LORD» dal 1970 (tipo non identificato) + FPS-6A |
  | Skovhuse | 54°56'N 12°04'E | MPR dal 1970 al 2003 + FPS-6A |
  | Bornholm (Rytterknægten/Almindingen) | 55°07'N 14°53'E | fino al 1986 RV-377 + S244; poi Martello, arrivato inizio 1986, operativo 1988 |

  Centri di controllo: Vedbæk (55°53'N 12°35'E) e Karup (56°18'N 9°07'E). Adattamento dei siti per lavorare con l'E-3:
  1981–85 **[A]** `[DK-ASTA]`.
- **Turchia**: catena NATO del 1962 fino alla Turchia orientale con stazioni Marconi e CSF (trasmettitore forse ER365,
  radar di quota S244) **[B]** `[MRH-NADGE]`. Siti noti (senza date): CRC Ahlatlıbel; posti radar ad Ahlatlıbel, Körfez,
  Karabelen, Çanakkale, Erzurum, Datça, İnebolu, Kısecik, Pazar; base radar a Trebisonda **[B]** `[WP-NATOIADS]`. **Tipi
  di radar turchi 1983–89 non trovati.** Un TPS-43 della USAF fu schierato a Smirne nel 1989 **[M]** `[MR-601]`.

### 1.4 Radar a onda lunga (VHF/UHF) occidentali

Rilevanti perché la RCS del Prizrak sale molto alle frequenze basse (01 §7.9).
- **Nessun radar di scoperta della difesa aerea in VHF** è stato trovato in Germania, Norvegia, Danimarca o Regno Unito
  per il 1983–89 **[M]** (ricerca negativa). Il Type 80 britannico era in banda S e fu ritirato a fine anni '60
  **[M]** `[RT-T80]`.
- **AN/FPS-17** a Pirinçlik (Diyarbakır, Turchia): 175–215 MHz, 1,2 MW per fascio, 30 Hz, impulsi di 2000 µs. Sorvegliava
  i lanci di prova sovietici (Kapustin Yar), **non** la difesa aerea **[A]** `[RT-FPS17]`. Accanto, l'AN/FPS-79 UHF di
  inseguimento missili **[M]**.
- **Banda L (D NATO)**: è la banda più bassa davvero diffusa nella NADGE (FPS-20, Type 84, Martello, GE-592, HIPAR del
  Nike, PAR dell'HAWK forse). Contro il Prizrak vale 2–6 volte la RCS della banda X (01 §7.9) **[B]**.
- **UHF aviotrasportato**: radar dell'E-2C, 400–450 MHz (cifra verificata solo per l'APS-145, posteriore) **[B]**
  `[RT-APS145]`. È il sensore NATO più pericoloso per uno stealth nel Mediterraneo, nel Mare di Norvegia e nel Golfo.
- **PAR dell'I-HAWK**: banda contestata, UHF (0,5–1 GHz) o L **[B]** (§2.3). In entrambi i casi è fuori dalla Beryoza.

### 1.5 Portate contro un caccia e contro il Prizrak (STIMA)

Calcolo con la formula del §0. Riferimento: portata di scoperta al 50% contro un caccia di 5 m². Il riferimento è a sua
volta una **STIMA** dove la fonte non dà la RCS. La RCS del Prizrak viene da 01 §7.9 (frontale, valore medio).

| Radar | Portata su 5 m² (rif.) | RCS frontale del Prizrak in quella banda | Portata sul Prizrak frontale | Note |
|---|---|---|---|---|
| TPS-43E / MPR / HADR (S) | 400 km STIMA (strumentale 450–480) | 0,075 m² | ~140 km | a bassa quota comanda l'orizzonte (§6.3) |
| FPS-20 / Martello (L) | 400 km STIMA | 0,2 m² | ~180 km | |
| E-3 APY-1/2 (S), bassa quota | 400 km (dato NATO, RCS non detta) | 0,075 m² | ~140 km | dall'alto non c'è orizzonte che tenga |
| HAWK HPI (X) | ~100 km su 3 m² `[ARMS-HAWK]` [B] | 0,035 m² | ~33 km | oltre la portata del missile a bassa quota (20 km) |
| HAWK CWAR (X) | ~69 km su 3 m² [B] | 0,035 m² | ~23 km | |
| Patriot MPQ-53 (G) | 170 km strumentale [M] | 0,045 m² (tra S e X) | ~52 km se 170 km valgono per 5 m² | |
| Caccia APG-63 (X) | 150 km STIMA | 0,035 m² | ~45 km | |

**Al traverso (90° ±2°) il Prizrak ha 10–30 m²** (01 §7.9): la portata *sale* di 1,2–1,6 volte rispetto a un caccia.
Mostrare il fianco a un radar è il peggior errore possibile.

---

## 2. SAM, cannoni e catene d'ingaggio

### 2.1 Sintesi

| Sistema | Radar (ruolo, banda) | Missile: portata / quota | Velocità | Guida | Testata, spoletta | In Germania 1983–89 | Conf. |
|---|---|---|---|---|---|---|---|
| **Nike Hercules** (MIM-14B) | HIPAR (L), LOPAR, TTR (X), TRR (Ku), MTR (X) | 140 km / fino a **30,5 km** (prima 45,7; *corretto secondo il dossier 30 §1.2 n. 2, 2026-12-04*) | Mach 3,65 | comando radio | M17 a frammentazione o W-31 nucleare; detonazione a comando | USA fino al 1984–85; Luftwaffe, Belgio, Olanda fino al 1987–89 | [M] `[DS-M14]` |
| **I-HAWK** (MIM-23B/C/E) | PAR (UHF o L), CWAR (X/J), HPI (X), ROR (Ku/K) | 1,5–40 km in quota; 2,5–20 km bassa quota / 60 m–17,7 km | Mach 2,5 | semiattiva CW, navigazione proporzionale | 74 kg a scoppio-frammentazione; spolette di prossimità e a impatto | fascia HAWK tedesca, USA, belga, olandese | [M] `[DS-M23]` |
| **Patriot** (MIM-104A) | MPQ-53 (G/H) multifunzione | 3–70 km (radar 3–170 km), minima 3 km / 60 m–24 km | **Mach 3–3,5** (~1190 m/s); Mach 5 è una cifra isolata (*corretto secondo il dossier 30 §1.2 n. 5, 2026-12-04*) | inerziale + comando + TVM | 91 kg M248 a frammentazione; prossimità radar | USA dal 1985; Luftwaffe dal 1987–89 | [M] `[DS-M104]` |
| **Roland 2** | ricerca D/L Doppler 16 km; inseguimento J monopulso | 0,5–6,3/8 km / 20–5500 m | Mach 1,6 | comando sulla linea di vista (radar o ottico) | 6,5 kg preframmentata; prossimità e impatto | Bundeswehr dal 1978; Luftwaffe per le basi USA (accordo 1983): la versione su autocarro (FRR) solo dal 1987 (*corretto secondo il dossier 30 §1.2 n. 8, 2026-12-04*) | [M] `[DS-M115]` `[FAS-ROLAND]` |
| **Rapier FSA/FSB** | ricerca Doppler ~15 km; Blindfire DN181 (K/Ku) | ~0,4–6,8 km / 3 km | Mach 2 circa | comando sulla linea di vista (ottico; radar con Blindfire) | 1,4 kg, **solo spoletta a contatto** | RAF Regiment a 4 basi RAF Germany; British Army (Tracked Rapier dal 1983) | [A] `[WP-RAPIER]` |
| **Chaparral** (MIM-72C) | FAAR AN/MPQ-49 (D/L o S) | 0,5–9 km / 15–3000 m | Mach 1,5 | IR passiva | 12,6 kg M250; spoletta Doppler direzionale M817 | divisioni USA | [M] `[DS-M72]` |
| **Gepard** | MPDR 12 (E/S, 60 giri/min); inseguimento J monopulso Doppler | cannoni 35 mm, ~3,5 km (nel 1986 HEI/SAPHEI; *corretto secondo il dossier 30 §1.2 n. 6, 2026-12-04*) | 1180 m/s alla bocca | tiro calcolato da radar | — | Bundeswehr (anche Belgio; Olanda col CA-1) | [M] `[RT-GEPARD]` |
| **Vulcan** (M163) | AN/VPS-2 solo distanza, 5 km su 1 m² | 20 mm, ~1,2 km STIMA | — | ottico + radar di distanza | — | divisioni USA | [M] `[AFV-M163]` |
| **Stinger** (FIM-92A/B) | — (IFF a bordo) | 0,2–~4,5 km / ~3,5 km | Mach 2,2 | IR (B: IR/UV dal 1983) | **1,02 kg con 320 g di esplosivo** (i 3 kg sono probabilmente l'intera sezione); **solo impatto** sulle A/B (*corretto secondo il dossier 30 §1.2 n. 3, 2026-12-04*) | USA dal 1981; altri alleati. **La Bundeswehr nel 1986 ha il Redeye** («Fliegerfaust 1», 1973–92), lo Stinger solo dal 1992 (*corretto secondo il dossier 30 §1.2 n. 4, 2026-12-04*) | [M] `[DS-M92]`; testata [B] `[DE-STINGER]`, spoletta [A] `[FM44-18-1]` |
| **Crotale** | Mirador (S) 18,5 km; TRS 3207 (X) 12 km | ~10 km STIMA | ~Mach 2,3 STIMA | comando sulla linea di vista | n.d. | **no** (Francia metropolitana; Arabia Saudita come Shahine) | [M] `[RT-CROTALE]` |

### 2.2 Nike Hercules

**Componenti della batteria** (area di controllo del tiro, separata dall'area di lancio):
- **HIPAR** (AN/MPQ-43 fisso; versione mobile AN/MPQ-44 dal 1967, designazioni incerte): 1350–1450 MHz, impulso 6 µs,
  PRF 417–438 Hz **[M]** `[MR-DESC]`. Picco «6 MW» e portata 350 000 iarde (320 km) da una guida di addestramento
  **[B]**; un testimone ricorda un klystron da 10 MW **[B]** `[ET-SHAW]`. Su torre fino a ~27 m (90 piedi) **[B]**.
- **LOPAR** (radar di acquisizione a bassa potenza): parametri **non trovati**.
- **TTR** (Target Tracking Radar): 8,5–9,6 GHz; impulso corto 0,25 µs a 201 kW di picco, lungo 2,5 µs a 142 kW;
  guadagno 44 dB; fascio ~1,4°; monopulso; portata strumentale 200 000 iarde (183 km); cambio di frequenza ±10%
  contro il disturbo **[M]** `[ET-NIKE]`.
- **TRR** (Target Ranging Radar): 15,7–17,5 GHz, guadagno 49 dB. Serve solo alla distanza quando il TTR è ingannato.
  Salto di frequenza prima manuale, poi automatico, infine (SAMCAP) 400 volte al secondo **[M]** `[ET-NIKE]`.
- **MTR** (Missile Tracking Radar): banda X, segue il trasponditore del missile **[M]** `[ET-NIKE]`.

**Catena d'ingaggio** **[M]** `[DS-M14]` `[ET-NIKE]`:
1. Scoperta: HIPAR (o LOPAR), con dati dal centro di controllo missili e dalla rete.
2. Designazione e aggancio del bersaglio col TTR (e il TRR se c'è disturbo).
3. Il computer calcola il punto d'incontro. Lancio quasi verticale da rampa fissa.
4. L'MTR segue il missile; il computer invia comandi radio; la testata esplode **a comando**.
5. Una sola coppia TTR/MTR: **un bersaglio alla volta per batteria** **[M]** (conoscenza consolidata).

**Missile** **[M]** `[DS-M14]`: Mach 3,65; quota massima d'intercetto **30 500 m** (100 000 ft) [M] `[NM-CAP]`; i 45 700 m di prima sono
sbagliati secondo nikemissile.org (*corretto secondo il dossier 30 §1.2 n. 2, 2026-12-04*); portata 140 km; 2505 kg senza booster; testata M17
(T45) a frammentazione oppure nucleare W-31 (2 o 40 kt). Carico G **non trovato**.

**Punti deboli**: siti fissi noti da anni; elettronica a valvole; i siti in 2ATAF e 4ATAF erano diventati di fatto fissi
e non più mobili **[M]** `[WP-NIKE]`; capacità molto scarsa a bassa quota **[M]**; un bersaglio per volta.

**Date** (vedi §4.2): USA in Europa fino al 1984 `[DS-M14]` o febbraio 1985 (3/71 ADA a Kornwestheim) **[B]**; nel resto
della NATO fino al 1988 circa `[WP-NIKE]` **[M]**; Danimarca chiusa nel 1983 **[A]** `[ET-LOCD]`; Norvegia fino al 9
gennaio 1991 **[A]** `[NLV-2024]`; Italia fino al 2006 **[M]**.

### 2.3 I-HAWK

**Configurazione e date** **[M]** `[DS-M23]`:
- I-HAWK (MIM-23B) con PAR AN/MPQ-50, CWAR AN/MPQ-48, HPI AN/MPQ-46, ROR AN/MPQ-51. Battaglioni USA convertiti nel
  1972–76 **[M]** `[UAG-ADA2]`.
- **PIP fase I** (dal 1979): CWAR AN/MPQ-55; PAR con MTI digitale.
- **PIP fase II** (1983–86): HPI AN/MPQ-57 a stato solido in parte; **TAS** (OD-179/TVY), inseguitore elettro-ottico TV
  per lavorare sotto forte ECM.
- **PIP fase III** (USA dal 1989): CWAR AN/MPQ-62, HPI AN/MPQ-61 con LASHE (più ingaggi simultanei a bassa quota),
  scoperta in una sola scansione, ROR eliminato.
- Missile MIM-23C (dal 1982 circa) e poi MIM-23E: guida migliorata a bassa quota e contro il disturbo **[M]**.

**Radar della batteria**

| Radar | Banda | Potenza | Rotazione | Portata | Altro | Conf. e fonte |
|---|---|---|---|---|---|---|
| **PAR** AN/MPQ-50 | «C» (= 0,5–1 GHz NATO?) oppure L (15–30 cm) | 1 kW (picco? improbabile per un radar a impulsi) | 20 giri/min (3 s per giro) | 100 km strumentale; >120 km per i belgi; 104 km in alta PRF | riflettore 1,6 × 6,7 m a cosecante quadrata; MTI; ECCM non dettagliate; cieco sotto i 5 km per il clutter | [B] banda e potenza `[RT-MPQ50]` `[GS-HAWKR]` `[VA16-2]`; predecessore MPQ-35: 1250–1350 MHz, 450 kW, 3 µs, 667/800 Hz [M] `[RT-MPQ35]` |
| **CWAR** AN/MPQ-48/55 | J (X), ~10 GHz | 400 W medi | 20 giri/min, sincrono col PAR | ~70 km; 69 km (CW) / 63 km (FM) su 3 m² | onda continua Doppler, distanza con modulazione FM; ottimo a bassa quota e contro elicotteri | [M] `[RT-CWAR]`; [B] portate su 3 m² `[ARMS-HAWK]` |
| **HPI** AN/MPQ-46/57 | I/J (X) | 125 W `[ARMS-HAWK]` [B] | puntato | >80 km `[VA16-2]`; 99/93 km su 3 m² [B] | onda continua; antenne separate per trasmettere e ricevere; aggancio automatico; illumina fino all'impatto; valuta il risultato | [M] `[GS-HAWKR]` |
| **ROR** AN/MPQ-51 | K (Ku), 15,5–17,5 GHz | 120 kW | puntato | 83 km su 3 m² | impulsi 0,6 µs, PRF 1600 Hz; trasmette solo a comando; serve se gli altri radar sono disturbati; poco usato, guasti frequenti | [B] cifre `[ARMS-HAWK]`; ruolo [A] `[DS-M23]` `[VA16-2]` |

**Organizzazione** **[M]** `[VA16-1]` `[VA16-2]` `[LEX-HAWK]`:
- Batteria su due sezioni di tiro. Ogni sezione: un HPI e 3 rampe da 3 missili. Danimarca: 6 rampe per squadriglia
  **[M]** `[WP-BALTAP]`.
- Comando: BCC (posto comando di batteria) e ICC (calcolatore del tiro, modo «autofire» possibile). Il PCP con CWAR, HPI
  e una sezione forma un'**unità di tiro d'assalto** (AFU) che si sposta per prima: mezza batteria resta sempre pronta.
- Comando e controllo di battaglione USA: AN/TSQ-73 «Missile Minder» **[M]** `[GS-HAWKR]`.

**Catena d'ingaggio** (sequenza di circa 30 s secondo i belgi; tempo di reazione 35 s secondo GlobalSecurity) **[M]**
`[VA16-2]` `[GS-HAWKS]`:
1. **Scoperta**: PAR (media e alta quota) e CWAR (bassa quota), sincroni a 20 giri/min, con IFF. Dati anche dalla rete
   (CRC, E-3).
2. **Valutazione**: l'ICC elabora, mostra simboli di minaccia, IFF, ECM. L'ufficiale di batteria assegna il bersaglio a
   una sezione con la cloche.
3. **Acquisizione e inseguimento**: l'HPI cerca nel settore indicato, aggancia e misura.
4. **Lancio**: ordine «Shoot One» (un missile) o «Ripple Two» (due). Cadenza 1 missile ogni 3 s; ricarica circa 10
   min **[M]** `[GS-HAWKS]`.
5. **Guida**: l'HPI illumina in continuo; il missile confronta il segnale diretto con l'eco e vola in navigazione
   proporzionale. Motore spento dopo pochi secondi, poi plana. Spoletta di prossimità. **Un HPI, un bersaglio** («one
   lock, one kill») **[M]** `[VA16-2]`.
6. **Valutazione del colpo**: l'HPI continua a inseguire dopo l'intercetto **[M]** `[GS-HAWKR]`.

**Missile MIM-23B** **[M]** `[DS-M23]`: 635 kg; 5,03 m; Mach 2,5 (i belgi: 2500 km/h); quota massima 17 700 m; portata
1,5–40 km in quota, 2,5–20 km a bassa quota; quota minima 60 m; testata 74 kg a scoppio-frammentazione con spolette di
prossimità radar e a impatto. Carico G **non trovato**.

**Punti deboli realistici**:
- PAR quasi cieco sotto i 5 km per il clutter **[M]** `[VA16-2]`.
- CWAR e HPI sono **a onda continua Doppler**: un bersaglio con velocità radiale quasi nulla sparisce nel filtro
  (§6.3).
- Due bersagli simultanei per batteria al massimo (due HPI), fino a PIP III **[M]**.
- L'HPI è in banda X: la Beryoza lo vede e lo segnala come «Х» (02 §4.1). Il PAR invece no.
- Il TAS della fase II permette di seguire un bersaglio in TV senza emettere: l'HPI può accendersi solo all'ultimo
  **[M]** `[DS-M23]`. Avviso tardivo per il giocatore.

### 2.4 Patriot

**Radar AN/MPQ-53** **[M]** `[RT-MPQ53]` `[DS-M104]`:
- banda G/H (4–8 GHz), schiera di fase circolare di 2,44 m con 5161 elementi; schiere ausiliarie per IFF (AN/TPX-46),
  cancellazione dei lobi laterali e ricezione del segnale del missile;
- impulsi 0,4 / 1,3 / 2,0 / 2,7 / 50 µs; picco «10 kW» secondo la fonte **[B]** (sembra basso);
- portata 3–170 km; settore di ricerca **90°**, settore di inseguimento 120°;
- fino a 100 tracce e guida di 9 missili (UPI 1984: 50 tracce e 5 missili **[M]** `[WP-PATRIOT]`);
- 32 configurazioni di fascio e 54 modi; le azioni del radar seguono un ordine casuale, il che complica il disturbo.
- Antenna fissa a 67,5° rispetto al suolo dopo la messa in posizione **[A]** `[FM3-01.11]`.

**Batteria** **[A]** `[FM3-01.11]`: posto di controllo AN/MSQ-104, radar AN/MPQ-53, generatore, **8 rampe M901 da 4
missili**, albero d'antenna. Il battaglione ha un centro AN/MSQ-116.

**Catena**: scoperta e classificazione col radar stesso; IFF; inseguimento; lancio; guida inerziale con aggiornamenti a
comando; fase finale **TVM** (*track-via-missile*): il cercatore del missile vede l'eco del bersaglio illuminato dal
radar e la rimanda a terra, che calcola i comandi **[A]** `[DS-M104]`. Tempo di reazione **non trovato**.

**Missile MIM-104A** **[M]** `[DS-M104]`: 900 kg; Mach 5 (cifra della fonte, isolata: le altre danno **Mach 3–3,5, circa 1190 m/s**
[B] `[GS-PATS]` `[WP-PATRIOT]` `[MI-PAT]`); quota massima 24 000 m; portata 70 km; **portata minima 3 km, quota minima 60 m**
(*corretto secondo il dossier 30 §1.2 n. 5, 2026-12-04*);
testata M248 da 91 kg con frammenti da 2 g; spoletta di prossimità radar. **MIM-104B SOJC** (fine anni '80): traiettoria
alta verso il disturbatore, si dirige sull'emettitore più forte **[A]** `[FM3-01.11]`. **PAC-1** sul campo da luglio 1988
(solo software, capacità limitata contro missili balistici) **[M]** `[DS-M104]`.

**Schieramento in Germania**:
- accordo USA–RFT firmato il 6 dicembre 1983: Patriot e Roland al posto dei missili antiaerei nucleari, missili forniti
  dagli USA e personale tedesco **[A]** `[CSM-1983]`;
- primo schieramento in Europa occidentale a fine novembre 1984, con sei mesi di ritardo **[A]** `[WP-PATRIOT]` (UPI
  13/11/1984); consegna ai reparti del 32nd AADCOM nel **1985** **[M]** `[WP-32AADC]`;
- Luftwaffe: posizioni Nike convertite a Patriot nel 1987–88 (es. Burbach) **[M]** `[KULADIG]`; introduzione ufficiale
  citata come **1989** **[B]** `[BW-PATRIOT]`; 36 sistemi tedeschi nel 1990 **[A]** `[BW-BLV]`;
- Olanda: acquisto rimandato per il costo nel 1983 **[A]** `[CSM-1983]`; data di entrata in servizio **non trovata**.

**Punti deboli**: settore di 90°: una batteria guarda una direzione **[M]**; un solo radar per batteria (distrutto
quello, la batteria è cieca); radar in banda G nel campo della Beryoza (4,4–10 GHz) e bersaglio di progetto della Kh-58 e
Kh-31P (03).

### 2.5 Roland

- Sistema franco-tedesco. Roland I (bel tempo) in Francia dal 1977; **Roland II** (ogni tempo) nell'esercito tedesco dal
  **1978** **[M]** `[DS-M115]`.
- Radar di ricerca Doppler in banda D (L): 16–16,5 km, quota di ricerca 3 km **[M]** `[FAS-ROLAND]` `[MP-MPDR16]`.
  Radar d'inseguimento Thomson-CSF monopulso Doppler in banda J **[M]** `[FAS-ROLAND]` (Domino 30, banda esatta
  **[B]**).
- Tre modi: ottico, radar, misto **[M]** `[FAS-ROLAND]`.
- Tempo di reazione 4–10 s; primo tiro 8–10 s, successivi 2–6 s; ricarica circa 10 s; 10 missili a bordo (2 sulle rampe)
  **[M]** `[FAS-ROLAND]`.
- Missile **[M]** `[DS-M115]` `[FAS-ROLAND]`: 67 kg; Mach 1,6; portata 6 km (FAS) o 8 km (designation-systems), minima
  0,5–2 km; quota 20–5500 m; testata 6,5 kg preframmentata con spoletta di prossimità e a impatto; probabilità di colpire
  80% (dato di fabbrica).
- USA: Roland mai dichiarato pienamente operativo; produzione chiusa nel 1985 **[M]** `[DS-M115]`. Non in Europa.
- In Germania: esercito (Roland su Marder); Luftwaffe con Roland su camion per le basi (accordo 1983 `[CSM-1983]`). La
  versione su autocarro (FRR) entra in servizio **dal 1987**: nel 1986 non è ancora operativa [M] `[DWP-ROL]`, la deduzione [B]
  (*corretto secondo il dossier 30 §1.2 n. 8, 2026-12-04*). In
  Schleswig-Holstein: 6 unità a Kropp, 6 a Tarp, 6 a Nordholz, 4 di riserva ad Alt Duvenstedt **[M]** `[WP-BALTAP]`.
  Forze francesi in Germania: Roland **[M]** (conoscenza consolidata).

### 2.6 Rapier e Blindfire

- In servizio dal 1971 **[A]** `[WP-RAPIER]`. RAF Regiment in Germania dal 1974: quattro squadriglie per quattro
  aeroporti, 8 rampe ciascuna (16 a Wildenrath, 37 a Brüggen, 63 a Gütersloh, più quella di Laarbruch) **[M]**
  `[WP-RAFREG]`. Dagli anni '80 squadriglie Rapier difendono anche le basi USAF in Inghilterra **[M]** `[WP-RAFREG]`.
- **Radar di ricerca** sulla rampa: Doppler a impulsi, ~15 km, antenna che gira circa una volta al secondo **[M]**
  `[WP-RAPIER]`.
- **Blindfire DN181**: banda K (Ku), monopulso differenziale, agile in frequenza, portata 32 km, quota fino a 5 km;
  fascio a pennello che segue bersaglio e missile **[M]** `[RT-BLINDFIRE]`. Esercito britannico dal 1979 con la versione
  FSA; Iran primo cliente nel 1973 **[A]** `[WP-RAPIER]`.
- **Catena** **[A]** `[WP-RAPIER]`: il radar rileva → una lampada si accende sul quadrante dei settori → l'operatore
  ottico gira il telescopio sul settore e trova il bersaglio → lancio → il sistema segue un tracciante sul missile e manda
  comandi radio per tenerlo sulla linea di vista. Da scoperta a lancio **circa 6 s**; volo fino alla portata massima
  circa 13 s. Con Blindfire tutto è automatico e ogni tempo.
- **Missile Mk 1** **[A]** `[WP-RAPIER]`: 45 kg; circa 650 m/s; testata 1,4 kg **con sola spoletta a contatto**
  (spoletta di prossimità solo dal Mk 1E, 1989); quota massima 3000 m. Portata ~6,8 km **[M]** (conoscenza
  consolidata).
- **Tracked Rapier**: 8 missili, da movimento a tiro 30 s; in servizio dal 1983 a Dortmund (22 AD Regiment) **[A]**
  `[WP-RAPIER]`. Rapier trainato: almeno 15 min per mettersi in posizione **[A]**.
- **FSB**: il radar di ricerca si spegne in fretta contro i missili antiradar **[M]** `[WP-RAPIER]`.

### 2.7 Chaparral e FAAR

- Missile **[M]** `[DS-M72]`: MIM-72C dal novembre 1978, guida IR AN/DAW-1, spoletta Doppler direzionale M817, testata
  M250 da 12,6 kg; portata 9 km; Mach 1,5; quota 15–3000 m (dati della versione A). FLIR per notte e maltempo dal 1984.
  Cercatore AN/DAW-2 a rosetta (resistente ai bengala) montato sui missili esistenti a fine anni '80.
- **FAAR** AN/MPQ-49: radar d'allarme avanzato per Chaparral e Vulcan; banda D Doppler, 20 km **[M]** `[GS-MPQ49]`;
  un'altra fonte dice banda S 2905–3080 MHz **[B]**.
- Impiego: battaglione contraereo divisionale USA con batterie Chaparral e Vulcan **[M]** (conoscenza consolidata).

### 2.8 Gepard

- Radar di ricerca **MPDR 12** (Siemens): banda E (S), Doppler, 60 giri/min (1 s per giro), 16 km, con IFF MSR 400
  **[M]** `[RT-GEPARD]`.
- Radar di tiro Siemens-Albis: banda J (Ku), monopulso Doppler, 15 km, reiezione del clutter >23 dB **[M]**
  `[RT-GEPARD]`.
- Armi: due cannoni da 35 mm, 550 colpi/min per canna, 1180 m/s alla bocca, copertura di combattimento 3500 m; 680
  colpi **[M]** `[RT-GEPARD]`. **Nel 1986** munizioni HEI/SAPHEI a 1175 m/s, portata utile 3,5 km; le FAPDS a 1400 m/s e
  5,5 km sono successive **[A]** `[DE-GEPARD]` (*corretto secondo il dossier 30 §1.2 n. 6, 2026-12-04*).
- Tempo di reazione: **non trovato** (STIMA 6–10 s).
- In Schleswig-Holstein: 36 Gepard del 6° reggimento contraereo a Lütjenburg **[M]** `[WP-BALTAP]`. Belgio: 54 Gepard
  **[M]** `[GS-NORTHAG]`.

### 2.9 Vulcan (M163)

- Cannone M61 da 20 mm; radar AN/VPS-2 Doppler **solo distanza**, 250–5000 m su 1 m² **[M]** `[AFV-M163]`. Mira ottica
  con calcolo dell'anticipo. Banda del VPS-2 **non trovata**. Portata utile STIMA 1,2 km.

### 2.10 Stinger

- FIM-92A in servizio dal 1981; FIM-92B «POST» (cercatore IR/UV) in produzione limitata dal 1983; RMP (FIM-92C) ai
  reparti USA da luglio 1989 **[M]** `[DS-M92]`.
- Attivazione circa 6 s (raffreddamento, giroscopio); Mach 2,2 in 2 s; insegue bersagli che manovrano a più di 8 g;
  testata 3 kg con prossimità e impatto ritardato; portata minima 200 m **[M]** `[DS-M92]`. *Correzione* (*corretto secondo il dossier 30 §1.2 n. 3, 2026-12-04*):
  testata **1,02 kg con 320 g di esplosivo** [B] `[DE-STINGER]` (i 3 kg sono probabilmente l'intera sezione), **spoletta solo a
  impatto**, nessuna prossimità sulle A/B [A] `[FM44-18-1]`.
- **Bundeswehr**: nel 1986 ha il **Redeye** («Fliegerfaust 1», 1973–92), non lo Stinger, che arriva dal 1992 [B] `[DE-REDEYE]`
  `[DE-STINGER]` `[DW-FR5]` (*corretto secondo il dossier 30 §1.2 n. 4, 2026-12-04*). Portata massima ~4,5 km e
  quota ~3,5 km **[M]** (conoscenza consolidata).
- IFF a bordo con Mode 4 (vero amico) e Mode 3 **[A]** `[FM3-01.11]`.
- Avenger (Stinger su HMMWV): primo reparto ad aprile 1989 **[M]** `[DS-M92]`: marginale per la finestra.

### 2.11 Crotale e Shahine

- Mirador (acquisizione, banda S, 18,5 km, 60 giri/min) su un veicolo; TRS 3207 (guida, banda X, monopulso Doppler
  agile in frequenza, 12 km, fascio 1,1°) sul veicolo di tiro con 4 missili; due missili guidati insieme **[M]**
  `[RT-CROTALE]`.
- Non schierato in Germania. Arabia Saudita: 17 batterie Shahine (versione saudita) nel 1992 **[M]** `[GS-RSADF]`.

### 2.12 Norvegia: NOAH, L/70, RBS-70

- **NOAH** (Norwegian Adapted HAWK): decisione del 1986, reparti costituiti dal 1° gennaio 1987, schierati **1987–89** a
  Bodø, Evenes, Bardufoss, Andøya, Værnes, Ørland **[A]** `[DM-NOAH]` `[NLV-2024]`. Missile I-HAWK con un radar d'artiglieria
  USA modificato e un nuovo sistema di controllo Kongsberg al posto dei 4 radar dell'HAWK. Radar identificato come
  AN/TPQ-36A solo da una fonte debole **[B]**. Nel 1989 ogni batteria: 3 rampe HAWK e 3 cannoni L/70 **[A]**.
- **NASAMS**: posteriore (anni '90), **fuori finestra**.
- **L/70** da 40 mm con radar e mire elettro-ottiche, comprati dal 1966, aggiornati 1989–90 **[A]** `[NLV-2024]`.
- **RBS-70**: aviazione norvegese a fine anni '80; batterie di brigata dell'esercito con 6 RBS-70 e 6 L/60 **[A]**
  `[NLV-2024]`.

### 2.13 Tempi della catena: riepilogo per il gioco

| Sistema | Da scoperta a lancio | Volo tipico | Bersagli simultanei | Conf. |
|---|---|---|---|---|
| Nike Hercules | n.d. (STIMA 30–60 s) | STIMA 40–90 s | 1 per batteria | [B] |
| I-HAWK | ~30–35 s | 40 km in ~55 s (STIMA a ~700 m/s medi) | 2 per batteria (uno per HPI) | [M] `[VA16-2]` `[GS-HAWKS]` |
| Patriot | n.d. (STIMA 10–20 s) | STIMA 30–60 s | fino a 9 missili in guida | [B] |
| Roland 2 | 8–10 s il primo, 2–6 s i successivi | 6 km in ~12 s STIMA | 1 | [M] `[FAS-ROLAND]` |
| Rapier | ~6 s | portata massima in ~13 s | 1 (2 con Blindfire + ottico) | [A] `[WP-RAPIER]` |
| Stinger | ≥6 s di attivazione | 4 km in ~7 s STIMA | 1 | [M] `[DS-M92]` |
| Gepard | STIMA 6–10 s | proiettili a 3 km in ~3 s | 1 | [B] |

---

## 3. Radar aviotrasportati e missili aria-aria

### 3.1 E-3 Sentry (AN/APY-1 e APY-2)

**Flotta e basi**:
- NATO: 18 E-3A approvati nel dicembre 1978, consegnati da febbraio 1982 a maggio 1985 **[A]** `[NATO-AEW]` `[FAS-E3]`.
  Base principale **Geilenkirchen**: primo velivolo il 24 febbraio 1982, base operativa NATO dal 28 giugno 1982 **[M]**
  `[TGT-GK]`. Piena capacità operativa a fine 1988 **[M]**.
- Basi avanzate **[M]** `[TGT-GK]`: **Konya** ottobre 1983, **Ørland** novembre 1983, **Trapani** gennaio 1986, **Aktion
  (Preveza)** marzo 1986.
- USAF: 34 E-3 consegnati da marzo 1977 a giugno 1984 **[A]** `[FAS-E3]`; un reparto a **Keflavík** (Islanda) **[M]**
  `[GS-ELF]`; 4 E-3 a **Riyadh** («ELF One») da settembre/ottobre 1980 al 15–16 aprile 1989 **[A]** `[GS-ELF]`.
- Regno Unito: Shackleton AEW.2 (radar APS-20) fino al 1° luglio 1991 **[M]** `[WP-SHACK]`; Nimrod AEW.3 cancellato a
  dicembre 1986; E-3D solo dal 1991 **[M]** `[WP-NIMROD]`.
- Arabia Saudita: 5 E-3A consegnati da giugno 1986 a settembre 1987 **[A]** `[GS-PEACESENT]`.

**Radar** **[M]** salvo indicazione:
- banda S (E/F NATO) **[A]** `[RT-APY1]`; frequenza esatta e potenza di picco **non trovate**; trasmettitore a klystron.
- Rotodome di 9,1 m di diametro, spesso 1,8 m **[A]** `[FAS-E3]`; antenna a guide d'onda fessurate di ~7,9 × 1,4 m a
  lobi laterali bassissimi **[B]**.
- Rotazione **6 giri/min** (10 s per giro) in servizio; 1 giro ogni 4 min a radar spento **[A]** `[RT-APY1]` `[AFT-E3]`.
- Modi `[AFT-E3]`: **PDNES** (Doppler a impulsi senza scansione in elevazione: sorveglianza fino al suolo, niente
  quota); **PDES** (con scansione in elevazione, dà la quota); **BTH** (*beyond the horizon*, impulsi senza Doppler, per
  le grandi distanze sopra l'orizzonte e il mare); passivo; marittimo (impulsi brevissimi, solo APY-2 e E-3B aggiornati);
  attesa. I modi si possono alternare per settore.
- NATO E-3A: standard «US/NATO» con APY-2 e modo marittimo **[M]** `[GS-E3VAR]`. USAF E-3B: APY-1; E-3C: APY-2.
- **Portata**: oltre 320 km sui bersagli a bassa quota **[A]** `[FAS-E3]`; 400 km (215 nm) per la NATO; 520 km (280
  nm) sui bersagli in quota **[M]** `[NATO-AEW]`. RCS di riferimento non dichiarata.
- Quota di crociera circa 9150 m **[A]**; tre E-3 in orbite sovrapposte coprono tutta l'Europa centrale **[A]**
  `[NATO-AEW]` `[TGT-GK]`.
- Autonomia: oltre 8 h senza rifornimento; missioni NATO di 10–17 h col rifornimento in volo **[A]** `[FAS-E3]`
  `[TGT-GK]`.
- Collegamenti: Link 11 (TADIL-A) verso terra e navi; Link 4 (TADIL-C) per guidare i caccia; JTIDS di classe 1 **[M]**
  `[WP-E3]`. Circa 40 siti NADGE adattati per lavorare con l'E-3A **[M]** `[NATO-AEW]`.
- **Orbite precise** sull'Europa centrale e sul Mare del Nord, e **numero di velivoli in volo** in tensione o guerra:
  **non trovati**. PROPOSTA nel §6.4.

**Orizzonte dell'E-3** (calcolo, §0): da 9150 m vede un bersaglio a 30 m di quota fino a ~417 km, a 100 m fino a
~435 km. Il volo radente non protegge dall'E-3: protegge solo il terreno che fa da schermo e il filtro Doppler (§6.3).

**La Beryoza non vede l'E-3** (banda S, fuori dai 4,4–10 GHz): 02 §4.1.

### 3.2 E-2C Hawkeye

- Radar: APS-125 dal 1978; APS-138 dal 1984; APS-139 dal dicembre 1988; APS-145 dal 1991 circa **[A]** `[FAS-E2]`
  `[GS-E2C]`.
- Parametri noti solo per l'APS-145 e usati come approssimazione **[B]** `[RT-APS145]`: UHF 400–450 MHz, 1 MW di picco,
  PRF 300 Hz, impulso 13 µs, fascio 7°. Rotazione 5 o 6 giri/min (fonti diverse) **[B]**. Rotodome 7,3 m **[M]**.
- Scoperta di caccia «ben oltre 200 nm» (370 km) **[M]** `[GS-E2D]`. APS-125: ~460 km (250 nm) **[M]** `[GS-E2C]`.
- Dove: portaerei USA nel Mediterraneo, nel Mare di Norvegia (esercitazioni) e nel Mar Arabico/Golfo **[M]** (conoscenza
  consolidata; schieramenti per anno **non ricercati**).
- Rilevanza: UHF significa RCS del Prizrak ~0,3–1 m² (interpolazione tra VHF e L di 01 §7.9, STIMA), cioè **5–10 volte**
  quella vista dai radar in banda X.

### 3.3 Radar dei caccia

| Radar | Aereo | Banda e caratteristiche | Portate | Altro | Conf. e fonte |
|---|---|---|---|---|---|
| **APG-63** | F-15A/C | X, Doppler a impulsi, TWT, schiera fessurata su 3 assi; picco «5,2 kW» (fonte) | strumentale 167 km (90 nm); su caccia **non trovata** | processore programmabile dal 1979; alta e media PRF; TWS 10 tracce [B] | [M] `[RT-APG63]` |
| **APG-70** | ultimi F-15C (1985–86), F-15E | X | strumentale 185 km (100 nm) | MTBF 80 h | [M] `[RT-APG70]` `[WP-F15]` |
| **APG-66** | F-16A/B | X; antenna 74 × 48 cm; bassa PRF in look-up, media PRF in look-down; 4 frequenze | 65 km in forte clutter o disturbo; strumentale 148 km (80 nm) | scansione ±10/30/60° | [M] `[RT-APG66]` `[WP-APG66]` |
| **APG-68** | F-16C/D (dal 1984 circa) | X, più modi PRF | 65 km look-up, 51 km look-down (RCS non detta) | scansione ±10/30/60° | [M] `[RT-APG68]`; data F-16C [B] |
| **AWG-9** | F-14A | X; ricerca CW, distanza in ricerca, TWS; picco 10,2 kW [B]; antenna 91 cm | ~204 km (110 nm) su 5 m² [B]; inseguimento fino a 240 km | TWS 24 tracce, 18 mostrate, 6 tiri simultanei [A] | `[WP-AWG9]` `[DS-M54]` |
| **AI.24 Foxhunter** | Tornado F.2/F.3 (solo Regno Unito) | X, FMICW (Doppler con distanza a modulazione di frequenza) + impulsi compressi; TWT; Cassegrain | strumentale 185 km | anni di ritardo; F.2 consegnati dal 5/11/1984 **con zavorra in cemento e piombo («Blue Circle») al posto del radar**; 29 Sqn operativo nel novembre 1987; ancora «standard provvisorio» nell'aprile 1990 | [A] zavorra `[WP-AI24]` `[WP-TADV]`; [M] `[RT-FOXHUNTER]` `[HANSARD-1990]` |
| **APQ-120** | F-4E | radar a impulsi a stato solido, **non Doppler**: praticamente nessun look-down | n.d. | antenna più piccola per fare posto al cannone | [M]/[B] `[WP-APQ120]` |
| **F-4F** | Luftwaffe | APQ-120 semplificato, **senza illuminatore per lo Sparrow** | n.d. | solo AIM-9 fino al programma ICE (anni '90): AIM-9L di produzione europea dopo il programma Peace Rhine (metà 1980 – inizio 1984), prima solo AIM-9B/FGW.2; mai AIM-7 fino all'ICE [M] `[DE-F4]` (*corretto secondo il dossier 30 §1.2 n. 11, 2026-12-04*) | [B]/[M] `[AW-F4F]` |
| **RDM / RDI** | Mirage 2000C | RDM: primi 37 aerei (dal luglio 1984); RDI Doppler a impulsi dal 1987 | RDI ~150 km [B]; RDM ~110 km su 5 m² [B] | l'RDM iniziale forse non guidava missili radar [B] | [M] date `[WP-M2000]` |

### 3.4 Missili aria-aria

| Missile | Servizio | Guida | Portata | Velocità | Testata e spoletta | Aerei in Europa 1983–89 | Conf. e fonte |
|---|---|---|---|---|---|---|---|
| **AIM-7F** | produzione 1975–81 | semiattiva radar | ~70 km frontale | Mach 4 | 39 kg Mk 71 a barra continua | F-4E, F-15, F-14 | [A] `[DS-M7]`; portata [M] |
| **AIM-7M** | dal 1982 | semiattiva, monopulso inverso (look-down), calcolatore digitale | ~55 km (30 nm) | Mach 4 | 40 kg WDU-27/B a frammentazione; spoletta RF attiva | F-15C USAFE, F-14, F-16 (non i primi) | [A] `[DS-M7]` `[FAS-AIM7]` |
| **Sky Flash** | Phantom 1978; Tornado 1987 | semiattiva monopulso inverso Marconi; spoletta attiva Thorn-EMI | 31 km a 9000 m; 26 km a 1500 m (SuperTEMP dal 1988: 34 / 30 km) | Mach 4 | 39,5 kg | Phantom RAF (Wildenrath), Tornado F.3 | [M] `[WP-SKYFLASH]` |
| **AIM-54A** | 1974 | semiattiva poi **attiva negli ultimi 18,2 km** | 135 km frontale; minima ~3,7 km | Mach 4+ | 60 kg Mk 82; prossimità radar, IR, impatto | F-14 (Mediterraneo, Iran) | [A] `[DS-M54]` `[FAS-AIM54]` |
| **AIM-54C** | 1986 | digitale, inerziale | come sopra | Mach 4+ | WDU-29/B | F-14 USN | [A] `[DS-M54]` |
| **AIM-9L** | 1977 | IR **ogni aspetto**, InSb raffreddato ad argon | FAS: 10–18 miglia (16–29 km), cinematica in quota | Mach 2,5 | 9,4 kg WDU-17/B anulare; spoletta laser DSU-15 | tutti (prodotto anche in Germania); F-4F della Luftwaffe dal programma Peace Rhine, 1980–84 (*corretto secondo il dossier 30 §1.2 n. 11, 2026-12-04*) | [A] `[DS-M9]` `[KOPP-AIM9]`; portata [M] |
| **AIM-9M** | consegne 1983 | come L + IRCCM, motore a basso fumo | come L | Mach 2,5 | come L | USAF/USN | [A] `[DS-M9]` |
| **AIM-9P** | 1978 (export) | derivato J/N; P-4 ogni aspetto | n.d. | n.d. | P-1 spoletta laser | Turchia, Norvegia, Danimarca, Iran? | [A] `[DS-M9]`; utenti [B] |
| **Super 530F** | 1979 (Mirage F1) | semiattiva | ~25 km | Mach 4,5 | 30 kg; spoletta RF | Mirage F1C | [B] `[WP-S530]` |
| **Super 530D** | 1987–88 (con RDI) | semiattiva Doppler | ~40 km; snap-down su bersagli a 60 m | < Mach 5 | n.d. | Mirage 2000C RDI | [B] `[WP-S530]` |
| **Magic 1 / Magic 2** | 1968 / 1986 | IR; Magic 2 ogni aspetto | 10 / 20 km (cifre dubbie); minima ~0,3 km | n.d. | 12,7 kg preframmentata; prossimità RF e impatto | Mirage | [B] `[WP-MAGIC]` |

Carico G dei missili e portate minime di AIM-7/AIM-9: **non trovati** in fonti serie.

### 3.5 Caccia di difesa aerea per teatro (1983–89)

- **Germania**: F-15C USAFE a Bitburg (36th TFW) e Soesterberg (Olanda, 32nd TFS) **[M]**; Phantom FGR.2 RAF a
  Wildenrath (19 e 92 Sqn, «Battle Flight», 1976–91) **[A]** `[HK-BF]`; F-4F della Luftwaffe (JG 71 Wittmund, JG 74
  Neuburg) **[M]**; F-16A olandesi e belgi **[M]**. Mirage 2000C francesi dal 1984 in Francia **[M]** `[WP-M2000]`.
- **Regno Unito**: Tornado F.2/F.3, Phantom; Shackleton AEW **[A]**.
- **Islanda**: F-15 e E-3 USAF a Keflavík **[M]**.
- **Norvegia**: F-16A a Bodø (331 e 334 Sqn, 18 ciascuno), Rygge (332), Ørland (338); F-5 a Rygge (336) **[M]**
  `[WP-AFNORTH]`.
- **Danimarca**: F-16A ad Aalborg (723, 726) e Skrydstrup (727, 730), 16 ciascuno; Draken a Karup **[M]** `[WP-BALTAP]`.
- **Turchia**: F-104G/S, F-4E (Eskişehir, Erhaç), F-5; primi F-16 a Mürted dall'ottobre 1987 **[A]** F-16
  `[GS-TUF16]`; resto **[B]** `[F104-THK]`.
- **Iran e Golfo**: §5.4.

---

## 4. Organizzazione della difesa aerea integrata NATO, 1983–89

### 4.1 Catena di comando

- **SACEUR** (SHAPE, Mons) → comandi regionali: **AFNORTH** (Kolsås), **AFCENT** (Brunssum), **AFSOUTH** (Napoli)
  **[A]** (conoscenza consolidata).
- **Europa centrale**: **AAFCE** (Ramstein) con **2ATAF** (nord della Germania, Mönchengladbach) e **4ATAF** (sud) **[A]**
  `[GS-NORTHAG]`. La maggior parte della difesa aerea attiva del Centro è sotto un solo comandante alleato anche in pace
  **[M]** `[GS-NORTHAG]`.
- **Sector Operations Centre**: SOC 1 Brockzetel e SOC 2 Uedem (2ATAF); SOC 3 a Sembach o Börfink (fonti diverse) e SOC 4
  Meßstetten (4ATAF) **[M]** `[WP-4ATAF]` `[UAG-ADA2]`; chiusi nel 1993–95.
- Sotto i SOC: **CRC** (centri di controllo e riporto: guidano i caccia, fondono i radar) e **CRP/RP** (posti radar)
  **[A]**.
- **Missili dell'esercito**: centri di controllo missili (MCC) accanto ai CRC. A Börfink un MCC controllava Nike e HAWK
  di due gruppi USA sotto la 4ATAF; a Lauda (bunker «Gustav») un MCC per l'HAWK con un allocatore dei bersagli SAM
  («SAMA») **[M]** `[UAG-ADA2]`. **Lauda è il CRC** (2./FmRgt 32) con il centro di controllo missili USA e l'allocatore dei
  bersagli, **non un sito missilistico** [M] `[WP-4ATAF]` `[USAG-10]` (*corretto secondo il dossier 30 §1.2 n. 9, 2026-12-04*). Il 32nd AADCOM USA aveva 4 brigate
  (10a, 69a, 94a, 108a) **[A]** `[WP-32AADC]`.
- **Battaglioni contraerei divisionali USA del 1986**: **3-61 ADA** (3ª corazzata) e **1-59 ADA** (8ª fanteria); gli ordini
  di battaglia del 1989 li chiamano 3-5 e 5-3 ADA [M] `[USAG-3AD]` `[USAG-8ID]` `[USAG-TL]` (*corretto secondo il dossier 30 §1.2 n. 10, 2026-12-04*).
- **Fianco nord**: AFNORTH; **BALTAP** a Karup (comando aereo dal 1962, comandante danese) con forze danesi e tedesche
  **[M]** `[WP-BALTAP]`.
- **Fianco sud**: AFSOUTH con la 6ATAF a Smirne per la Turchia **[M]** (conoscenza consolidata).

### 4.2 Fasce di SAM in Germania

- Dal 1959 Nike e HAWK formano una **fascia a due strati**: Nike indietro (alta e media quota), HAWK davanti (bassa e
  media quota) **[A]** `[BW-BLV]` `[UAG-ADA2]`. Nel 1960 SACEUR approva la seconda fascia con 26 battaglioni HAWK, circa
  15–20 km a est della fascia Nike **[M]** `[UAG-ADA2]`.
- Nel 1978 il CBO notava che gli alleati **non schieravano gli HAWK in profondità**, a differenza degli USA: superata la
  fascia, un aereo non incontrava più SAM nei settori alleati **[M]** `[CBO-1978]`.
- Posizioni: ogni batteria aveva una posizione permanente NATO, ma in tensione si spostava, anche ogni notte, per non
  farsi colpire per primo **[M]** `[VA16-1]` `[UAG-ADA2]`. Esempio: batteria belga a **Flechtdorf** (vicino a Korbach,
  Assia), in prima linea **[M]** `[VA16-1]`.
- **Nessun HAWK della Luftwaffe in Assia nel 1986**: Reiterswiesen e Wildflecken sono siti **americani** (1-1 ADA, poi 3-52
  ADA); Flechtdorf, Freienhagen e Rhoden sono **belgi** (62A); i tedeschi (FlaRakBtl 38) arrivano in Assia solo
  nell'agosto 1990 [M] `[USAG-10]` `[DW-FRG38]` `[VA16]` (*corretto secondo il dossier 30 §1.2 n. 7, 2026-12-04*).
- NORTHAG: fino a 290 rampe tedesche Nike e I-HAWK; 40 rampe I-HAWK belghe **[M]** `[GS-NORTHAG]`.
- Coordinate dei siti tedeschi 1983–89: **non raccolte** in questa sessione (lacuna).

**Cronologia della fascia** (sintesi):

| Anno | Evento | Conf. |
|---|---|---|
| 1979 | PIP I sugli HAWK | [M] `[DS-M23]` |
| 1983 | accordo USA–RFT Patriot/Roland (6 dicembre); Danimarca chiude i Nike | [A] `[CSM-1983]` `[ET-LOCD]` |
| 1983–86 | PIP II (HPI MPQ-57, TAS) | [M] `[DS-M23]` |
| fine 1984–1985 | primi Patriot USA in Germania | [A]/[M] `[WP-PATRIOT]` `[WP-32AADC]` |
| 1984–85 | ultimi Nike USA in Europa | [M]/[B] `[DS-M14]` |
| 1987–89 | Nike tedeschi sostituiti da Patriot | [M]/[B] `[KULADIG]` `[BW-PATRIOT]` |
| 1988 | ultimi Nike della NATO centrale disattivati; PAC-1 | [M] `[WP-NIKE]` `[DS-M104]` |
| 1989 | PIP III negli USA | [M] `[DS-M23]` |

**Conseguenza per il gioco**: un attacco nel 1983–84 incontra Nike + HAWK; nel 1986–87 Patriot USA + Nike tedeschi +
HAWK; nel 1989 Patriot quasi ovunque al posto dei Nike.

### 4.3 Zone d'ingaggio: MEZ, FEZ, JEZ

- **MEZ** (*missile engagement zone*): volume in cui i SAM hanno la precedenza; spesso divisa in **HIMEZ** (Nike,
  Patriot) e **LOMEZ** (HAWK). **FEZ** (*fighter engagement zone*): volume riservato ai caccia, dove i SAM non sparano
  salvo autodifesa. **JEZ**: volume condiviso, che richiede identificazione ottima **[M]** (definizioni dottrinali,
  conoscenza consolidata).
- Nel Centro la fascia SAM lungo il confine funzionava di fatto come MEZ, con i caccia davanti (oltre il confine) e
  dietro la fascia **[B]** (deduzione; documenti d'epoca non trovati).
- Ritorno dei velivoli NATO: corridoi e procedure di passaggio sicuro attraverso la fascia **[B]** (esistenza nota,
  dettagli non trovati).

### 4.4 Stati di controllo delle armi e allarme

**Stati di controllo delle armi (WCS)** **[A]** `[GL-WCS]` `[WP-WT]`:
- **Weapons hold**: non sparare, salvo autodifesa (o ordine diretto).
- **Weapons tight**: sparare solo su bersagli **identificati come ostili** secondo le regole d'ingaggio. È lo stato
  normale.
- **Weapons free**: sparare su qualunque bersaglio **non identificato come amico**.
- Si possono applicare a sistemi d'arma, volumi di spazio aereo o tipi di velivolo.

**Allarme di difesa aerea (ADW)** **[M]** `[GL-WCS]`: **rosso** = attacco imminente o in corso; **giallo** = attacco
probabile; **bianco** = attacco improbabile.

### 4.5 Identificazione e IFF

- **IFF Mode 4** (cifrato): risposta valida = «amico vero»; Mode 3 = amico non certo **[A]** `[FM3-01.11]`. Gli aerei
  sovietici non possono rispondere al Mode 4: in *weapons free* il Prizrak senza risposta è un bersaglio **[M]**.
- In pratica, nei primi anni '80 l'identificazione di un ostile era **soprattutto visiva**; MiG-23/27 e Jaguar erano
  difficili da distinguere di fronte; i SAM corti (HAWK, Rapier) erano considerati dal grilletto facile **[B]** (testimone
  di un navigatore di Phantom, `[HK-BF]`).
- Spesso l'IFF delle batterie funzionava male durante i casi reali **[B]** `[UAG-ADA2]`.

### 4.6 Allarme rapido (QRA) e procedure di pace

- **RAF Germany «Battle Flight»** (Wildenrath): coppia di Phantom armati pronti a decollare in **2 minuti con gli
  equipaggi in cabina o 5 minuti dall'hangar** **[A]** `[RAF-22A]` (prima diceva «5 minuti, in passato 2 sulle
  piazzole» da `[HK-BF]`; *corretto secondo il dossier 23 §9.4, 2026-12-04*, conflitto C24). Un navigatore: tre mesi su tre anni in allerta 24 ore, quattro decolli reali
  **[B]** `[HK-BF]`.
- Le coppie in allerta volavano **con armi vere**: il 25 maggio 1982 un Phantom di Wildenrath, durante un'esercitazione,
  abbatté per errore con un AIM-9G un Jaguar della RAF **[A]** `[WP-JAG82]`.
- **USAFE, Bitburg «Zulu»** (*corretto secondo il dossier 23 §9.4, 2026-12-04*, dal dossier 23 §3.8): **4 F-15C** in stato (2 coppie) con AIM-7 e AIM-9L,
  decollo in **5 minuti** **[A]/[M]** `[AGC-Z]`; ordini «Tango Scramble» per l'esercizio e «Alpha» per il reale,
  confermati per Bitburg e per il 1989 `[AGC-A]`.
- **Catena in pace** (*corretto secondo il dossier 23 §9.4, 2026-12-04*, dal dossier 23 §3.9): in **Fase Alpha** il controllo operativo dei caccia d'allarme
  è **nazionale** (britannico o americano), sotto il Sector Controller RAF; in **Fase Bravo** torna a SACEUR, delegato
  a COMTWOATAF o COMAAFCE **[A]** `[RAF-22A]`.
- Luftwaffe (Alarmrotte F-4F): tempi **non trovati** (STIMA 5–15 min).
- **Batterie HAWK in pace** (Belgio, fine anni '80) **[M]** `[VA16-1]`: una batteria per battaglione a «20 minuti»
  (personale sul sito 24 ore), una a «6 ore», una a «12 ore» (manutenzione, licenze), a rotazione settimanale. Il 9
  novembre 1989 la batteria di allarme fu pronta al tiro in **8 minuti**.
- Esercitazioni: le centrali immettevano tracce false per misurare il tempo di decollo dei caccia **[M]** `[UAG-ADA2]`.

**Tempi dalla scoperta al decollo** (STIMA, nessuna fonte numerica trovata): scoperta e prime conferme 1–2 giri (10–20
s); identificazione al CRC (confronto coi piani di volo, IFF) 1–3 min; ordine del SOC 1–2 min; decollo 5 min dalla QRA.
Totale **7–10 min** dalla prima traccia all'aereo in aria. In tensione, caccia già in pattuglia (CAP) riducono il tempo
a 1–3 min.

**Missioni di «guerra fredda»** (visione §10.1): intercettazione, scorta, identificazione visiva, segnali con le ali.
Fuori dalla guerra, nessuno spara senza ordine: è il regime *weapons hold* per i SAM e di identificazione visiva per i
caccia **[M]**.

---

## 5. Teatri

### 5.1 Europa centrale

Riepilogo (dettagli in §1.2, §2, §4): rete radar GEADGE/NADGE con HADR, MPR e TPS-43E mobili (USAF); E-3 da
Geilenkirchen, 3 orbite per tutta l'area; fascia Nike/Patriot dietro e HAWK davanti; Roland, Gepard, Chaparral, Vulcan,
Stinger con le divisioni; Rapier sulle basi RAF; caccia F-15C, F-16, F-4F, Phantom RAF. Buchi reali: CRC di Meßstetten
fuori servizio 1984–86 **[M]**; HAWK alleati senza profondità **[M]**; transizione Nike → Patriot 1984–89 **[M]**.

### 5.2 Fianco nord e Baltico

- **Norvegia**: radar NADGE Marconi del 1961–62 e FPS-110 (§1.3); Nike con 4 batterie attorno a **Oslo** (Asker/Rustan,
  Nes vicino a Gardermoen, Trøgstad, Våler vicino a Rygge), solo testate convenzionali, chiusura 9 gennaio 1991 **[A]**
  `[NLV-2024]` `[LHW-NIKE]`; NOAH su 6 basi dal 1987–89; L/70 e RBS-70; E-3 a Ørland dal novembre 1983; CRC Sørreisa e
  F-16 a Bodø **[M]**. Marines USA: materiale preposizionato in grotte del Trøndelag (accordo 1981–82), senza HAWK o
  TPS-59 documentati **[A]** programma / [—] contraerea `[WP-MCPPN]`.
- **Danimarca**: Nike chiusi nel 1983 (531 Gunderød, 532 Kongelunden, 533 Sigerslev, 534 Tune) **[A]** `[ET-LOCD]`.
  I-HAWK nel 1989: 8 squadriglie da 6 rampe (3 missili per rampa). Est (Zelanda, comando a Skalstrup): Stevns Fort,
  Kongelund Fort, Sigerslev, Tune. Ovest (comando a Karup): due a Odense, Skrydstrup, Karup **[M]** `[WP-BALTAP]`
  `[LEX-HAWK]`. Radar in §1.3. F-16 e Draken (§3.5).
- **Schleswig-Holstein**: Roland della Luftwaffe sulle basi navali e aeree; Gepard (36) e Roland dell'esercito; nessuno
  stormo di intercettori tedesco nel settore **[M]** `[WP-BALTAP]`.

### 5.3 Fianco sud: Turchia

- **Nike**: 8 squadriglie attorno a **Istanbul** (15° comando basi missilistiche), lato asiatico 1, 3, 4, lato europeo 2,
  5, 7, 8; la 6 oggi a Çanakkale **[M]** `[ET-LOCT]` `[WP-NIKESITES]`. Coordinate: Ömerli/Vezirli 41°07′55″N
  29°25′30″E; Kılıçlı 41°09′40″N 29°18′35″E; Alemdağ 41°03′20″N 29°13′20″E; Kayışdağı 40°57′40″N 29°09′55″E;
  Zekeriyaköy 41°12′10″N 29°02′05″E; Odayeri 41°14′30″N 28°51′10″E; Fenertepe 41°08′30″N 28°46′55″E; Hoşdere
  41°05′10″N 28°39′15″E **[M]**.
- **HAWK** turchi negli anni '80 e **data del Rapier** turco: **non trovati** (Rapier turco esistente prima del 1996)
  **[M]** `[FG-TRAPIER]`.
- **Radar**: siti in §1.3, tipi sconosciuti. E-3 NATO a **Konya** dall'ottobre 1983 **[M]**.
- **Caccia**: §3.5.

### 5.4 Iran e Golfo

**Difesa aerea iraniana 1983–89**:
- **Rete radar**: 19 siti costruiti dalla USAF dal 1962 al 1977, circa il 70% dello spazio aereo; rete nord «Spellout»,
  sud «Peace Ruby», legate dalla troposcatter «Peace Net» **[M]** `[WP-IRIADF]`. Stato in guerra **non documentato**.
  Tipi di radar (TPS-43, Seek Sentry): **non trovati**.
- **Organizzazione** **[M]** `[GS-IRADH]`: prima della rivoluzione 4 zone e 21 «gruppi» (radar + HAWK, Rapier, Oerlikon,
  23 mm); dopo il 1979 controllo nazionale, zone abolite; gruppo radar tattico per il fronte; grande riorganizzazione
  nel 1985 **[M]** `[WP-IRIAF]`. La difesa aerea era un ramo dell'aeronautica (IRIAF); controllo dei Pasdaran **non
  documentato**.
- **I-HAWK**: contratto del luglio 1972 per **24 batterie** **[A]** `[GS-IRADM]`; programma sospeso dagli USA il 4
  novembre 1979. Iran-Contra: 18 missili consegnati il 24 novembre 1985 (17 restituiti), circa 240 parti di ricambio
  nel 1986 **[A]** `[WP-IRANCONTRA]` `[CIA-CHRONO]`. A metà anni '90: 30 unità di tiro **[M]**. Efficacia in guerra
  contestata: da «una quarantina di aerei iracheni» a «nessun I-HAWK operativo» **[B]**. Kharg: un sito HAWK a sei
  rampe e otto batterie binate Oerlikon da 35 mm; gli iracheni passarono al bombardamento da alta quota **[M]**
  `[CIA-KHARG]`.
- **Rapier**: primo cliente del Blindfire (1973); ~30 rampe a metà anni '90 **[M]** `[HK-RAPIER]`.
- **Tigercat**: ~15 rampe a metà anni '90 **[M]** `[GS-IRADM]`.
- **Cannoni**: Oerlikon con direzione di tiro Contraves (dal 1974), qualche Skyguard, 100–180 Bofors L/70; circa 1700
  cannoni in totale tra ZPU, ZSU-23-4, ZU-23 (prodotti in Iran), 37 mm, ZSU-57-2, KS-19 **[M]** `[GS-IRADH]`
  `[WP-IRIADF]`. Super Fledermaus: **non trovato**.
- **HQ-2 (SA-2 cinese)**: vendite cinesi oltre 1,5 miliardi di dollari dalla fine del 1985; HQ-2 «consegnati» secondo
  la CIA a settembre 1987 **[M]** `[CIA-HQ2]`. 45–60 rampe a metà anni '90 **[M]**.
- **Portatili**: SA-7 da scorte polacche via Corea del Nord, accordo 17 marzo 1986, consegna dicembre 1986 **[M]**
  `[WP-NKIRAN]`; RBS-70 svedesi nel 1985 **[M]** `[GS-IRADM]`.
- **F-14A con AIM-54A**: 79 consegnati; circa 284–285 AIM-54A consegnati; flotta efficiente scesa a circa 30 nel 1986,
  la metà pienamente capace; uso del Phoenix fermo nel 1986 per mancanza di batterie termiche; F-14 usati come
  «mini-AWACS» a difesa di Kharg e Teheran **[M]** `[WP-F14]` `[SP-F14]`. «Sky Hawk» (1985–86): I-HAWK adattato
  all'F-14, uno o due lanci in combattimento **[M]** `[WP-F14]`.
- Efficienza generale nel 1986: ~20 F-14, ~45 F-5E/F, ~35 F-4 su un totale molto maggiore **[B]** `[GS-IRAFW]`. Da
  metà 1987, dopo gli scontri con la US Navy, l'aviazione iraniana non riesce più a difendere lo spazio aereo **[M]**
  `[WP-IRIAF]`.

**Forze USA/CENTCOM credibili**:
- **ELF One**: 4 E-3 USAF a Riyadh 1980–89, sotto CENTAF dal 1° gennaio 1983 **[A]** `[GS-ELF]`.
- **E-3A sauditi** dal 1986–87 **[A]** `[GS-PEACESENT]`; **I-HAWK sauditi**: 16 batterie (contratto 1981) a Riyadh, Ras
  Tanura, Dhahran, Gedda, Khamis Mushayt, Hafar al-Batin, Tabuk; Shahine; difesa aerea forza armata separata dal 1984
  **[M]** `[GS-RSADF]`.
- **Earnest Will** (luglio 1987–1988): fino a 27 navi e 16 800 uomini; E-3 e cisterne USAF; portaerei **[M]**
  `[WP-EW]`. **Praying Mantis** (18 aprile 1988): USS Enterprise **[A]** `[WP-PM]`. **Vincennes** (incrociatore Aegis):
  abbatte il volo Iran Air 655 il 3 luglio 1988 **[A]**; parametri SPY-1 e SM-2 **non verificati**.
- **Piani contro un'invasione sovietica dell'Iran**: RDJTF dal 1° marzo 1980, poi CENTCOM (1983); attese 15–24 divisioni
  sovietiche verso il Khuzestan e Hormuz; opzioni per chiudere i passi degli **Zagros**; l'OPLAN 1002-88 prevedeva
  ancora un attacco sovietico attraverso l'Iran nel 1989 **[M]** `[WM-ZAGROS]`. Unità contraeree assegnate (HAWK,
  Patriot): **non trovate**.

**Conseguenza per il gioco**: in Iran la minaccia è irregolare. Pochi F-14 con Phoenix scarsi, HAWK in stato incerto,
molti cannoni, HQ-2 dal 1986–87. In uno scenario di invasione sovietica, la minaccia vera arriva da E-3 (sauditi o
USAF), portaerei con E-2C e F-14, I-HAWK sauditi sul Golfo.

---

## 6. Implicazioni per il gioco

### 6.1 Modello comune per tutti i radar (PROPOSTA)

Siccome mancano potenze e guadagni affidabili, ogni radar si descrive con parametri **misurabili dal giocatore** e si
calibra su una portata di riferimento:

| Campo | Significato | Esempio (TPS-43E) |
|---|---|---|
| `banda`, `f` | per la RCS del Prizrak (01 §7.9) e per la Beryoza | S, 3,0 GHz [A] |
| `R_rif`, `σ_rif`, `Pd_rif` | portata di riferimento | 400 km su 5 m² al 50% (STIMA) |
| `scansione` | rotazione (giri/min), settore, fasci in elevazione | 6 giri/min, 360°, 0–20° [A] |
| `fascio` | larghezza az/el (per tempo di illuminazione e precisione) | 1,1° az [A] |
| `PRF`, `impulso` | distanza minima, ambiguità, impulsi per passaggio | 250 Hz, 6,5 µs [A] |
| `elaborazione` | nessuna / MTI / Doppler a impulsi / onda continua; velocità radiale minima | MTI coerente [A]; STIMA 15–25 m/s |
| `h_antenna`, `posizione` | orizzonte e mascheramento del terreno | STIMA 5–15 m |
| `ECCM` | agilità di frequenza, SLB, salto, HOJ | agilità, JATS, SLB [A] |
| `M di N` | conferme per creare una traccia | 2 su 3 giri (STIMA) |
| `ritardi` | dalla traccia al CRC, al SOC, all'arma | §4.6 (STIMA) |
| `emissione` | quando è acceso; reazione ai missili antiradar | sempre acceso; si spegne se rileva un lancio ARM (STIMA) |

Probabilità di scoperta per passaggio con fluttuazione Swerling 1 (Swerling 3 per bersagli con pochi diffusori dominanti)
e probabilità cumulativa giro dopo giro, come chiede la visione §5.1.

### 6.2 Come modellare ciascuna categoria

- **Radar di scoperta a terra (S e L)**: rotanti, cumulativi, ciechi sotto l'orizzonte e dietro il terreno. MTI
  semplice: velocità radiale sotto la soglia = invisibile. Mandano tracce al CRC con ritardo (STIMA 10–30 s). Fissi
  (HADR, MPR) o mobili (TPS-43E: si spostano in ore, STIMA). Non visibili alla Beryoza (§6.3).
- **I-HAWK**: due radar di scoperta sincroni a 3 s per giro; PAR fuori dalla Beryoza, CWAR e HPI in banda X dentro.
  Catena di §2.3 con i tempi di §2.13. Due HPI = due bersagli. Missile in navigazione proporzionale con motore a doppia
  spinta, poi planata. In guerra, spostamento della batteria dopo il tiro o di notte (§4.2).
- **Nike Hercules**: un bersaglio per batteria; TTR in banda X visibile; HIPAR fuori banda. Inutile a bassa quota.
  Missile a comando: se il TTR perde l'aggancio, il missile è perso.
- **Patriot**: radar unico a settore di 90°; sempre visibile alla Beryoza (banda G/H dentro i 4,4–10 GHz, STIMA); TVM.
  Se il Prizrak disturba, il MIM-104B può dirigersi sul disturbo (§2.4).
- **SHORAD** (Roland, Rapier, Gepard, Chaparral, Vulcan, Stinger): difesa di punto. Radar Doppler di ricerca (si sfugge
  col *notch*), modi ottici (bel tempo, giorno; FLIR del Chaparral dal 1984), IR passivi (Chaparral, Stinger: nessun
  avviso radar, solo il lancio).
- **E-3**: 6 giri/min, modi PDNES e PDES, vede in basso fino a ~400 km. Passa le tracce via Link 11 al CRC e guida i caccia
  via Link 4. Non visibile alla Beryoza. Orbite fisse e prevedibili.
- **Caccia**: radar X Doppler a impulsi (APG-63/66/68, AWG-9, Foxhunter, RDI) o a impulsi semplici (APQ-120: niente
  look-down). Look-down ridotto rispetto al look-up (APG-68: 51 contro 65 km). F-4F senza missili radar. Missili §3.4.
- **Rete**: nodi (radar → CRC → SOC → MCC/batterie e basi dei caccia) con ritardi e capacità. Colpire un CRC rallenta
  tutto quello che ne dipende (visione §6).

### 6.3 Punti deboli realistici da far sfruttare al giocatore

1. **Buchi di banda della Beryoza**: non vede E-3, TPS-43, HADR, MPR (S), FPS-20, Martello, HIPAR (L), PAR dell'HAWK e
   radar UHF. Vede HPI e CWAR dell'HAWK, TTR del Nike, Patriot, radar dei caccia (02 §4.1). Il giocatore deve dedurre la
   scoperta dai comportamenti nemici, non dall'avvisatore.
2. **Filtro Doppler (*notch*)**: CWAR e HPI dell'HAWK sono a onda continua; Patriot, caccia, Roland, Gepard, Rapier e
   modi PDNES/PDES dell'E-3 sono Doppler. Volare perpendicolare alla linea di vista li acceca, **ma mostra il fianco**
   (10–30 m² al traverso, 01 §7.9) ai radar MTI a bassa frequenza: dilemma tra RCS e Doppler.
3. **Terreno e orizzonte**: un radar a 10 m di altezza vede un bersaglio a 60 m fino a ~45 km in pianura; in collina
   molto meno. Il PAR dell'HAWK è quasi cieco sotto i 5 km (§2.3). L'E-3 no: contro l'E-3 conta solo il terreno che
   copre.
4. **Tempi della catena**: HAWK 30–35 s dalla scoperta al lancio. Un aereo a 250 m/s fa 8 km in quel tempo. Uscire dalla
   copertura prima dell'aggancio dell'HPI azzera la catena.
5. **Saturazione**: 2 bersagli per batteria HAWK, 1 per batteria Nike, 1 per Roland o Rapier. Le altre incursioni
   sovietiche (visione §4.1) assorbono i canali di tiro.
6. **Mancanza di profondità**: gli HAWK alleati sono in una fascia sola (CBO 1978); dietro restano difese di punto
   (Patriot, Rapier, Roland) e caccia.
7. **Rapier Mk 1 solo a contatto**: deve colpire; senza Blindfire non funziona di notte o con le nubi.
8. **IR passivi**: Stinger e Chaparral non avvisano. Ma sono di coda o quasi (Chaparral) e di corta portata: quota
   sopra i 3,5 km o velocità li battono.
9. **E-3 in numero limitato**: 18 NATO per tutta l'Europa, 3 orbite nel Centro; cambi di turno; caccia sovietici a
   lungo raggio possono costringerlo ad arretrare.
10. **Identificazione**: in pace e nelle prime ore la NATO deve identificare. Caccia in *weapons tight* con
    identificazione visiva sono lenti; SHORAD dal grilletto facile abbattono anche aerei NATO. Ciò crea confusione
    sfruttabile (seguire un gruppo NATO che rientra: PROPOSTA, non documentato).
11. **Transizioni**: CRC di Meßstetten spento 1984–86; Nike tedeschi in conversione 1987–89; Foxhunter immaturo fino al
    1990; F-4F senza missili radar. Lo scenario scelto per anno cambia la difesa.
12. **Missili antiradar**: la paura dell'ARM fa spegnere i radar (FSB del Rapier, TAS dell'HAWK). È un'arma anche senza
    lanciare: il giocatore guadagna finestre dichiarando la minaccia (visione §4).
13. **Prontezza in pace**: una batteria HAWK su tre a 20 minuti; le altre a 6 e 12 ore (§4.6). Un attacco a sorpresa
    trova il sistema a un terzo.

### 6.4 Set minimo per la vertical slice

Settore: **4ATAF, varco di Fulda**, area di circa 120 × 120 km a ovest del confine (Fulda–Bad Hersfeld–Wasserkuppe),
anno **1986** (Patriot USA già presenti dietro, Nike tedeschi ancora in servizio, HAWK PIP II, E-3 a Konya e Geilenkirchen).
PROPOSTA.

| Elemento | Parametri | Conf. |
|---|---|---|
| **Radar di scoperta**: 1 TPS-43E della USAF (mobile) | S 2,9–3,1 GHz; 2,8 MW picco, 6,7 kW media; 6,5 µs; 250 Hz con 6 PRF scaglionate; 1,1° az, 6 fasci 1,5–8,1° fino a 20°; 6 giri/min; 450 km strumentale; MTI coerente digitale; agilità di frequenza, JATS, SLB; R_rif 400 km su 5 m² (STIMA); antenna a 8 m (STIMA) | [A] tranne STIMA |
| **Nodo di comando**: 1 CRC (es. Lauda o Meßstetten in astratto) | ritardo traccia → CRC 10–30 s; CRC → batteria 15–60 s; stati WCS e ADW (§4.4) | STIMA; stati [A] |
| **1 batteria I-HAWK PIP II** | PAR (fuori Beryoza, 100 km, 20 giri/min, MTI); CWAR (X, CW, 70 km, 20 giri/min); 2 HPI (X, CW, >80 km); ROR (Ku, solo sotto ECM); TAS TV; 6 rampe × 3 MIM-23B (1,5–40 km, 60 m–17,7 km, Mach 2,5, 74 kg, prossimità); catena 30–35 s; 1 missile ogni 3 s; 2 bersagli simultanei | [M]; bande del PAR [B] |
| **Prontezza** | in tensione: pronta; in pace: «20 minuti», pronta in 8 min dall'allarme | [M] `[VA16-1]` |
| **Comportamento** | spegne l'HPI se rileva un ARM (STIMA); si sposta di notte (posizioni alternative a 5–15 km, STIMA); spara in *weapons free* su chi non risponde al Mode 4 | [M]/STIMA |
| *Facoltativo*: 1 Gepard a difesa del bersaglio | MPDR 12 (S, 16 km, 60 giri/min), tiro J 15 km, 35 mm a 3,5 km | [M] |
| *Facoltativo*: 1 E-3A in orbita fuori mappa | traccia passata al CRC; R_rif 400 km a bassa quota; 6 giri/min; orbita a 9150 m circa 150 km a ovest del confine (STIMA) | [A]/[M]/STIMA |

Con questi elementi la slice mostra tutto il ciclo della visione: bolle di scoperta cumulative del TPS-43E (che la
Beryoza non vede), passaggio al CRC, ingaggio HAWK con l'HPI visibile, *notch* contro CWAR e HPI, mascheramento del
terreno, e il prezzo del fianco esposto.

---

## 7. Lacune note

1. **Potenze, guadagni e frequenze esatte** dei radar principali: APY-1/2 (picco), HADR (cifre in conflitto), MPQ-53
   (picco «10 kW» sospetto), radar dei caccia (PRF, potenze), Foxhunter (portata, potenza), LOPAR del Nike.
2. **Banda del PAR dell'I-HAWK** (MPQ-50): UHF o L. Importante per lo stealth.
3. **Portate contro 1–5 m²**: quasi assenti. Il §1.5 è una STIMA calibrata su portate strumentali.
4. **Orbite dell'E-3** sull'Europa centrale e sul Mare del Nord e numero di velivoli in volo in tensione e in guerra.
5. **Coordinate e calendario dei siti** HAWK, Nike e Patriot in Germania 1983–89; tipo dei radar mobili GEADGE; tipo dei
   radar di Döbraberg, Wasserkuppe, Großer Arber.
6. **Tempi di reazione** di Patriot, Nike, Gepard; carichi G dei missili (HAWK, Patriot, AIM-7, AIM-9); portate minime
   di AIM-7 e AIM-9.
7. **Procedure**: estensione dell'ADIZ e della zona cuscinetto lungo il confine interno tedesco; MEZ/FEZ reali del
   Centro; corridoi di rientro; tempi della Alarmrotte tedesca. *Ridotta* (*corretto secondo il dossier 23 §9.4, 2026-12-04*): ADIZ 30–50 km nel 1985 e
   Buffer al dossier 23 §1.6; QRA di Bitburg e Wildenrath al §3.8; restano MEZ/FEZ e l'Alarmrotte.
8. **Turchia**: tipi dei radar NADGE, HAWK negli anni '80, data del Rapier, Incirlik.
9. **Iran**: tipi di radar ancora funzionanti, numero di batterie HAWK attive per anno, data esatta degli HQ-2, ruolo dei
   Pasdaran.
10. **CENTCOM**: reparti contraerei assegnati ai piani per l'Iran; dettagli Aegis (SPY-1, SM-2); schieramenti delle
    portaerei con E-2C per anno.
11. **Olanda e Belgio**: date del Patriot olandese e della fine dei Nike belgi e olandesi.
12. **Radar VHF occidentali** per la difesa aerea: nessuno trovato; resta da verificare per la Turchia.

---

## 8. Bibliografia

*Nota del 2026-12-04:* le sigle citate nelle correzioni «secondo il dossier 30 §1.2» (per esempio `[NM-CAP]`, `[USAG-10]`)
sono nella bibliografia del dossier 30, non qui.

*Nota del 2026-12-04:* le sigle citate nelle correzioni «secondo il dossier 23 §9.4» sono nella bibliografia del
dossier 23 (§10), non qui.

### Radar a terra

| Sigla | Fonte | URL |
|---|---|---|
| `[RT-TPS43]` | radartutorial.eu, AN/TPS-43 | https://www.radartutorial.eu/19.kartei/11.ancient/en/karte020.en.html |
| `[WP-TPS43]` | Wikipedia, AN/TPS-43 (punto di partenza) | https://en.wikipedia.org/wiki/AN/TPS-43 |
| `[FAS-TPS43]` | FAS, AN/TPS-43 | https://man.fas.org/dod-101/sys/ac/equip/an-tps-43.htm |
| `[RT-TPS70]` | radartutorial.eu, AN/TPS-70 | https://www.radartutorial.eu/19.kartei/02.surv/en/karte023.en.html |
| `[RT-FPS117]` | radartutorial.eu, AN/FPS-117 / RRP-117 | https://www.radartutorial.eu/19.kartei/02.surv/en/karte007.en.html |
| `[FAS-FPS117]` | FAS, AN/FPS-117 | https://nuke.fas.org/guide/usa/airdef/an-fps-117.htm |
| `[RT-HADR]` | radartutorial.eu, HADR | https://www.radartutorial.eu/19.kartei/02.surv/en/karte003.en.html |
| `[DEWIKI-HADR]` | dewiki, HADR (Radar) | https://dewiki.de/Lexikon/HADR_(Radar) |
| `[RT-MPR]` | radartutorial.eu, MPR (TRS 2201) | https://www.radartutorial.eu/19.kartei/11.ancient/en/karte029.en.html |
| `[RT-TPS59]` | radartutorial.eu, AN/TPS-59 / GE-592 | https://www.radartutorial.eu/19.kartei/02.surv/en/karte019.en.html |
| `[RT-S723]` | radartutorial.eu, Martello S723 | https://www.radartutorial.eu/19.kartei/02.surv/en/karte008.en.html |
| `[RT-TPS44]` | radartutorial.eu, AN/TPS-44 | https://www.radartutorial.eu/19.kartei/11.ancient/en/karte021.en.html |
| `[RT-FPS7]` | radartutorial.eu, AN/FPS-7 | https://www.radartutorial.eu/19.kartei/11.ancient/en/karte027.en.html |
| `[RT-FPS20]` | radartutorial.eu, AN/FPS-20 | https://www.radartutorial.eu/19.kartei/11.ancient/en/karte028.en.html |
| `[RT-FPS17]` | radartutorial.eu, AN/FPS-17 | https://www.radartutorial.eu/19.kartei/11.ancient/en/karte067.en.html |
| `[RT-T80]` | radartutorial.eu, Type 80 | https://www.radartutorial.eu/19.kartei/11.ancient/en/karte023.en.html |
| `[RP-T4]` | radarpages.co.uk, tipi di radar RAF | https://radarpages.co.uk/mob/types/types4.htm |
| `[RP-T84]` | radarpages.co.uk, Type 84 | https://radarpages.co.uk/mob/linesman/type84.htm |
| `[JANES-MPR]` | Janes, ritiro dell'MPR olandese | https://www.janes.com/defence-news/c4isr-command-tech/latest/netherlands-retires-52-year-old-air-surveillance-radar |
| `[BT-GEADGE]` | Bundestag, Drucksache 9/1862 (21/7/1982) | https://dserver.bundestag.de/btd/09/018/0901862.pdf |
| `[UAG-TACS1]` | usarmygermany.com, Tactical Air Control System (1) | https://usarmygermany.com/USAFE%20TACS%201A.htm |
| `[UAG-TACS2]` | usarmygermany.com, TACS (2), con ADA Bulletin estate 1984 | https://www.usarmygermany.com/USAFE%20TACS%202.htm |
| `[MR-601]` | mobileradar.org, 601st TCW e reparti radar | https://mobileradar.org/unit_562_609.html |
| `[MR-DESC]` | mobileradar.org, descrizioni dei radar MPQ | https://mobileradar.org/radar_descptn_2.html |
| `[NO-KV]` | storia del sistema di controllo e allarme norvegese 1945–2000 (in svedese) | https://www.aef.se/FHT-dokument/flyg_publ_dok_det_norska_kontroll_och_varslingssystemets_historia_1945_2000.pdf |
| `[MRH-NADGE]` | Marconi Radar History, NADGE | https://marconiradarhistory.pbworks.com/w/page/97173402/NADGE |
| `[TU-SINDRE]` | Teknisk Ukeblad, radar NATO della costa norvegese | https://www.tu.no/artikler/nato-radarerene-langs-kysten-skal-oppgraderes-etter-25-ar/409343 |
| `[DK-ASTA]` | «Fra ASTA til SKYLIGHT og GOTHAM», storia dell'aeronautica danese | https://www.flyhis.dk/Fra%20ASTA%20til%20SKYLIGHT%20og%20GOTHAM.pdf |
| `[WP-NATOIADS]` | Wikipedia, NATO Integrated Air Defense System | https://en.wikipedia.org/wiki/NATO_Integrated_Air_Defense_System |

### SAM e cannoni

| Sigla | Fonte | URL |
|---|---|---|
| `[DS-M14]` | designation-systems.net, MIM-14 Nike Hercules | https://designation-systems.net/dusrm/m-14.html |
| `[ET-NIKE]` | ed-thelen.org, radar di inseguimento del Nike (TTR, TRR, MTR) | https://ed-thelen.org/ifc_track.html |
| `[ET-SHAW]` | ed-thelen.org, ricordi di un sito Nike (HIPAR) | https://ed-thelen.org/BillShaw/page11.html |
| `[WP-NIKE]` | Wikipedia, Nike Hercules | https://en.wikipedia.org/wiki/Nike_Hercules |
| `[DS-M23]` | designation-systems.net, MIM-23 Hawk | https://designation-systems.net/dusrm/m-23.html |
| `[GS-HAWKR]` | GlobalSecurity, radar dell'HAWK | https://www.globalsecurity.org/space/systems/hawk-radars.htm |
| `[GS-HAWKS]` | GlobalSecurity, dati dell'HAWK | https://www.globalsecurity.org/space/systems/hawk-specs.htm |
| `[ARMS-HAWK]` | armsnet (scheda HAWK, fonte non ufficiale) | https://armsnet.duckdns.org/equipment/aaf7afa8-a682-49b3-e5db-08de6e3c1543 |
| `[RT-MPQ35]` | radartutorial.eu, AN/MPQ-35 | https://www.radartutorial.eu/19.kartei/11.ancient3/en/karte078.en.html |
| `[RT-MPQ50]` | radartutorial.eu, AN/MPQ-50 | https://www.radartutorial.eu/19.kartei/11.ancient/en/karte039.en.html |
| `[RT-CWAR]` | radartutorial.eu, CWAR dell'HAWK | https://www.radartutorial.eu/19.kartei/11.ancient/en/karte036.en.html |
| `[VA16-1]` | 16va.be, HAWK belga, parte 1 | https://www.16va.be/hawk_eng_part1.html |
| `[VA16-2]` | 16va.be, HAWK belga, parte 2 | https://www.16va.be/hawk_eng_part2.html |
| `[LEX-HAWK]` | Den Store Danske, HAWK-missil | https://lex.dk/HAWK-missil |
| `[DS-M104]` | designation-systems.net, MIM-104 Patriot | https://designation-systems.net/dusrm/m-104.html |
| `[RT-MPQ53]` | radartutorial.eu, AN/MPQ-53 | https://www.radartutorial.eu/19.kartei/06.missile/en/karte003.en.html |
| `[FM3-01.11]` | US Army FM 3-01.11 (ex FM 44-100-2), Air Defense Artillery Reference Handbook, 2000 | https://documents.theblackvault.com/documents/fieldmanuals/fm301112000.pdf |
| `[WP-PATRIOT]` | Wikipedia, MIM-104 Patriot (cita UPI del 13/11/1984) | https://en.wikipedia.org/wiki/MIM-104_Patriot |
| `[WP-32AADC]` | Wikipedia, 32nd Army Air and Missile Defense Command | https://en.wikipedia.org/wiki/32nd_Army_Air_and_Missile_Defense_Command |
| `[CSM-1983]` | Christian Science Monitor, 8/12/1983 | https://www.csmonitor.com/1983/1208/120842.html |
| `[BW-BLV]` | Bundeswehr, «Bodengebundene Luftverteidigung im Wandel der Zeit» | https://www.bundeswehr.de/de/organisation/luftwaffe/aktuelles/bodengebundene-luftverteidigung-im-wandel-der-zeit-5530486 |
| `[BW-PATRIOT]` | Bundeswehr, «So bekämpft Patriot…» (introduzione 1989) | https://www.bundeswehr.de/de/meldungen/so-bekaempft-patriot-flugzeuge-raketen-und-marschflugkoerper-5385356 |
| `[KULADIG]` | KuLaDig, schede dei siti Nike della Renania (Burbach e dintorni; scheda esatta da ricontrollare) | https://www.kuladig.de/Objektansicht/Drucken/KLD-360456 |
| `[DS-M115]` | designation-systems.net, MIM-115 Roland | https://designation-systems.net/dusrm/m-115.html |
| `[FAS-ROLAND]` | FAS, Roland | https://man.fas.org/dod-101/sys/land/row/roland.htm |
| `[MP-MPDR16]` | Military Periscope, MPDR-16 | https://www.militaryperiscope.com/weapons/sensorselectronics/ground-radars/mpdr-16/ |
| `[WP-RAPIER]` | Wikipedia, Rapier (missile) | https://en.wikipedia.org/wiki/Rapier_(missile) |
| `[RT-BLINDFIRE]` | radartutorial.eu, Blindfire | https://www.radartutorial.eu/19.kartei/04.battle/en/karte012.en.html |
| `[WP-RAFREG]` | Wikipedia, RAF Regiment | https://en.wikipedia.org/wiki/RAF_Regiment |
| `[DS-M72]` | designation-systems.net, MIM-72 Chaparral | https://designation-systems.net/dusrm/m-72.html |
| `[GS-MPQ49]` | GlobalSecurity, AN/MPQ-49 FAAR | https://www.globalsecurity.org/military/systems/ground/an-mpq-49.htm |
| `[RT-GEPARD]` | radartutorial.eu, Gepard | https://www.radartutorial.eu/19.kartei/11.ancient/en/karte031.en.html |
| `[AFV-M163]` | AFV Database, M163 | https://afvdatabase.com/usa/m163.html |
| `[DS-M92]` | designation-systems.net, FIM-92 Stinger | https://designation-systems.net/dusrm/m-92.html |
| `[RT-CROTALE]` | radartutorial.eu, TRS 3207 Crotale | https://www.radartutorial.eu/19.kartei/06.missile/en/karte008.en.html |
| `[NLV-2024]` | norskluftvern.com, storia della contraerea norvegese | https://norskluftvern.com/2024/04/06/norwegian-air-defense-artillery-a-brief-historical-review/ |
| `[LHW-NIKE]` | lokalhistoriewiki.no, Nikebataljonen | https://lokalhistoriewiki.no/wiki/Nikebataljonen |
| `[DM-NOAH]` | DigitaltMuseum, NOAH | https://digitaltmuseum.no/b2cc712a-062b-40a0-9959-4bd8de0d248b |

### Aerei, radar di bordo, missili

| Sigla | Fonte | URL |
|---|---|---|
| `[NATO-AEW]` | NATO, AWACS: NATO's eyes in the sky | https://www.nato.int/cps/en/natohq/topics_48904.htm |
| `[FAS-E3]` | FAS, E-3 Sentry | https://man.fas.org/dod-101/sys/ac/e-3.htm |
| `[TGT-GK]` | targeta.co.uk, Geilenkirchen | https://targeta.co.uk/geilenkirchen.htm |
| `[GS-E3VAR]` | GlobalSecurity, varianti dell'E-3 | https://www.globalsecurity.org/military/systems/aircraft/e-3-var.htm |
| `[AFT-E3]` | Airforce Technology, E-3 AWACS | https://www.airforce-technology.com/projects/e3awacs/ |
| `[RT-APY1]` | radartutorial.eu, AN/APY-1 | https://www.radartutorial.eu/19.kartei/08.airborne/en/karte094.en.html |
| `[WP-E3]` | Wikipedia, Boeing E-3 Sentry | https://en.wikipedia.org/wiki/Boeing_E-3_Sentry |
| `[GS-ELF]` | GlobalSecurity, ELF One | https://www.globalsecurity.org/military/ops/elf-one.htm |
| `[WP-SHACK]` | Wikipedia, Avro Shackleton | https://en.wikipedia.org/wiki/Avro_Shackleton |
| `[WP-NIMROD]` | Wikipedia, Nimrod AEW3 | https://en.wikipedia.org/wiki/BAE_Systems_Nimrod_AEW3 |
| `[FAS-E2]` | FAS (archivio), E-2 | https://web.archive.org/web/2012/http://www.fas.org/man/dod-101/sys/ac/e-2.htm |
| `[GS-E2C]` | GlobalSecurity, E-2C | https://www.globalsecurity.org/military/systems/aircraft/e-2c.htm |
| `[GS-E2D]` | GlobalSecurity, progetto dell'E-2 | https://www.globalsecurity.org/military/systems/aircraft/e-2-design.htm |
| `[RT-APS145]` | radartutorial.eu, AN/APS-145 | https://www.radartutorial.eu/19.kartei/08.airborne/en/karte086.en.html |
| `[RT-APG63]` | radartutorial.eu, AN/APG-63 | https://www.radartutorial.eu/19.kartei/08.airborne/en/karte030.en.html |
| `[RT-APG70]` | radartutorial.eu, AN/APG-70 | https://www.radartutorial.eu/19.kartei/08.airborne/en/karte008.en.html |
| `[RT-APG66]` | radartutorial.eu, AN/APG-66 | https://www.radartutorial.eu/19.kartei/08.airborne/en/karte015.en.html |
| `[WP-APG66]` | Wikipedia, AN/APG-66 | https://en.wikipedia.org/wiki/AN/APG-66 |
| `[RT-APG68]` | radartutorial.eu, AN/APG-68 | https://www.radartutorial.eu/19.kartei/08.airborne/en/karte024.en.html |
| `[WP-AWG9]` | Wikipedia, AN/AWG-9 | https://en.wikipedia.org/wiki/AN/AWG-9 |
| `[RT-FOXHUNTER]` | radartutorial.eu, AI.24 Foxhunter | https://www.radartutorial.eu/19.kartei/08.airborne/en/karte034.en.html |
| `[WP-AI24]` | Wikipedia, AI.24 Foxhunter | https://en.wikipedia.org/wiki/AI.24_Foxhunter |
| `[WP-TADV]` | Wikipedia, Panavia Tornado ADV | https://en.wikipedia.org/wiki/Panavia_Tornado_ADV |
| `[HANSARD-1990]` | Hansard, Camera dei Comuni, 3/4/1990 | https://hansard.parliament.uk/html/Commons/1990-04-03/CommonsChamber |
| `[WP-APQ120]` | Wikipedia, famiglia AN/APQ-120 | https://en.wikipedia.org/wiki/AN/APQ-120_radar_family |
| `[AW-F4F]` | Aerospaceweb, F-4F | https://aerospaceweb.org/question/planes/q0056a.shtml |
| `[WP-M2000]` | Wikipedia, Dassault Mirage 2000 | https://en.wikipedia.org/wiki/Dassault_Mirage_2000 |
| `[WP-F15]` | Wikipedia, McDonnell Douglas F-15 Eagle | https://en.wikipedia.org/wiki/McDonnell_Douglas_F-15_Eagle |
| `[DS-M7]` | designation-systems.net, AIM-7 Sparrow | https://www.designation-systems.net/dusrm/m-7.html |
| `[FAS-AIM7]` | FAS (archivio), AIM-7 | https://web.archive.org/web/2010/http://www.fas.org/man/dod-101/sys/missile/aim-7.htm |
| `[DS-M9]` | designation-systems.net, AIM-9 Sidewinder | https://www.designation-systems.net/dusrm/m-9.html |
| `[FAS-AIM9]` | FAS (archivio), AIM-9 | https://web.archive.org/web/2010/http://www.fas.org/man/dod-101/sys/missile/aim-9.htm |
| `[KOPP-AIM9]` | C. Kopp, «The Sidewinder Story», Australian Aviation 1994 | https://www.ausairpower.net/TE-Sidewinder-94.html |
| `[DS-M54]` | designation-systems.net, AIM-54 Phoenix | https://www.designation-systems.net/dusrm/m-54.html |
| `[FAS-AIM54]` | FAS (archivio), AIM-54 | https://web.archive.org/web/2010/http://www.fas.org/man/dod-101/sys/missile/aim-54.htm |
| `[WP-SKYFLASH]` | Wikipedia, Skyflash | https://en.wikipedia.org/wiki/Skyflash |
| `[WP-S530]` | Wikipedia, Super 530 | https://en.wikipedia.org/wiki/Super_530 |
| `[WP-MAGIC]` | Wikipedia, R.550 Magic | https://en.wikipedia.org/wiki/R.550_Magic |

### Organizzazione e procedure

| Sigla | Fonte | URL |
|---|---|---|
| `[UAG-ADA2]` | usarmygermany.com, panoramica della contraerea USAREUR (2), testimonianze e notiziario del 32nd AADCOM 1981 | https://www.usarmygermany.com/Units/Air%20Defense/USAREUR_ADA%20Overview%202.htm |
| `[GS-NORTHAG]` | GlobalSecurity, NATO NORTHAG | https://www.globalsecurity.org/military/world/int/nato-northag.htm |
| `[CBO-1978]` | Congressional Budget Office, documento sulla difesa aerea NATO (1978), copia d'archivio | https://webarchive.library.unt.edu/web/20090808000934/http://www.cbo.gov/doc.cfm?index=6729 |
| `[WP-4ATAF]` | Wikipedia, Fourth Allied Tactical Air Force | https://en.wikipedia.org/wiki/Fourth_Allied_Tactical_Air_Force |
| `[GL-WCS]` | GulfLINK, documento dell'esercito USA declassificato (stati di controllo delle armi) | https://gulflink.fhpr.osd.mil/declassdocs/army/19960812/081296_jul96_decls37_0018.html |
| `[WP-WT]` | Wikipedia, Weapons Tight | https://en.wikipedia.org/wiki/Weapons_Tight |
| `[HK-BF]` | Hushkit, «Battle Flight: Phantoms of RAF Germany» | https://hushkit.net/2020/11/27/battle-flight-phantoms-of-raf-germany/ |
| `[WP-JAG82]` | Wikipedia, abbattimento del Jaguar RAF del 1982 | https://en.wikipedia.org/wiki/1982_Royal_Air_Force_Jaguar_shootdown_incident |

### Teatri

| Sigla | Fonte | URL |
|---|---|---|
| `[WP-AFNORTH]` | Wikipedia, Allied Forces North Norway | https://en.wikipedia.org/wiki/Allied_Forces_North_Norway |
| `[WP-BALTAP]` | Wikipedia, Allied Forces Baltic Approaches | https://en.wikipedia.org/wiki/Allied_Forces_Baltic_Approaches |
| `[WP-MCPPN]` | Wikipedia, Marine Corps Prepositioning Program-Norway | https://en.wikipedia.org/wiki/Marine_Corps_Prepositioning_Program-Norway |
| `[ET-LOCD]` | ed-thelen.org, siti Nike in Danimarca | https://ed-thelen.org/loc-d.html |
| `[ET-LOCT]` | ed-thelen.org, siti Nike in Turchia | https://ed-thelen.org/loc-t.html |
| `[WP-NIKESITES]` | Wikipedia, List of Nike missile sites | https://en.wikipedia.org/wiki/List_of_Nike_missile_sites |
| `[GS-TUF16]` | GlobalSecurity, F-16 turchi | https://www.globalsecurity.org/military/world/europe/tu-f-16.htm |
| `[F104-THK]` | 916-starfighter.de, F-104 turchi (compilazione amatoriale) | https://www.916-starfighter.de/F-104_THK_total.pdf |
| `[FG-TRAPIER]` | Flight Global, Rapier turchi | https://www.flightglobal.com/turkish-rapier/10287.article |
| `[WP-IRIADF]` | Wikipedia, Islamic Republic of Iran Air Defense Force | https://en.wikipedia.org/wiki/Islamic_Republic_of_Iran_Air_Defense_Force |
| `[WP-IRIAF]` | Wikipedia, Islamic Republic of Iran Air Force | https://en.wikipedia.org/wiki/Islamic_Republic_of_Iran_Air_Force |
| `[GS-IRADH]` | GlobalSecurity, storia della difesa aerea iraniana | https://www.globalsecurity.org/military/world/iran/air-defense-history.htm |
| `[GS-IRADM]` | GlobalSecurity, modernizzazione della difesa aerea iraniana | https://www.globalsecurity.org/military/world/iran/air-defense-modernization.htm |
| `[GS-IRAFW]` | GlobalSecurity, aeronautica iraniana in guerra | https://www.globalsecurity.org/military/world/iran/airforce-war.htm |
| `[CIA-KHARG]` | CIA Reading Room, difese dell'isola di Kharg | https://cia.gov/readingroom/node/2013670 |
| `[CIA-CHRONO]` | CIA Reading Room, cronologia Iran-Contra | https://www.cia.gov/readingroom/node/1892886 |
| `[CIA-HQ2]` | CIA Reading Room, note sulle vendite cinesi all'Iran (17/9/1987) | https://www.cia.gov/readingroom/node/1889283 |
| `[WP-IRANCONTRA]` | Wikipedia, Timeline of the Iran–Contra affair | https://en.wikipedia.org/wiki/Timeline_of_the_Iran%E2%80%93Contra_affair |
| `[WP-NKIRAN]` | Wikipedia, North Korean support for Iran during the Iran–Iraq War | https://en.wikipedia.org/wiki/North_Korean_support_for_Iran_during_the_Iran%E2%80%93Iraq_War |
| `[HK-RAPIER]` | Hushkit, «The Rapier missile: the early years» | https://hushkit.net/2014/09/10/the-rapier-missile-the-early-years/ |
| `[WP-F14]` | Wikipedia, Grumman F-14 Tomcat (cita T. Cooper) | https://en.wikipedia.org/wiki/Grumman_F-14_Tomcat |
| `[SP-F14]` | StrategyPage, F-14 iraniani | https://www.strategypage.com/htmw/htairw/20170518.aspx |
| `[GS-RSADF]` | GlobalSecurity, difesa aerea saudita | https://www.globalsecurity.org/military/world/gulf/rsadf.htm |
| `[GS-PEACESENT]` | GlobalSecurity, Peace Sentinel (E-3 sauditi) | https://www.globalsecurity.org/military/world/gulf/sa-peace-sentinel.htm |
| `[WP-EW]` | Wikipedia, Operation Earnest Will | https://en.wikipedia.org/wiki/Operation_Earnest_Will |
| `[WP-PM]` | Wikipedia, Operation Praying Mantis | https://en.wikipedia.org/wiki/Operation_Praying_Mantis |
| `[WM-ZAGROS]` | Warrior Maven, sintesi di D. Crist, *The Twilight War* | https://warriormaven.com/history/in-the-1980s-the-pentagon-was-desperate-to-avoid-nuking-the-middle-east-1 |
