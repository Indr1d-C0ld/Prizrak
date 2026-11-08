# 29 — Armamento del Prizrak: dati per il motore

> Ricerca A1 del programma armi (`docs/07_progetto_armi_e_balistica.md` §6). Ci sono quattro parti:
> - i parametri, raccolti per famiglia, di ogni arma del lotto largo (21 §10.1);
> - le baie, gli eiettori, le porte e il serbatoio di baia;
> - i comandi d'arma delle cabine sovietiche dell'epoca;
> - le correzioni ai dossier 03, 17 e 21 e a `data/armi/kab500l.toml`.
>
> Compilato l'8/11/2026 da quattro ricerche parallele dello stesso giorno: cannone e aria-aria, guidate aria-terra, bombe e
> cassette, baie e cabina. Ognuna ha scaricato e letto le sue fonti (§16). È solo ricerca: codice e `data/` non sono stati toccati.
> Nessuna arma entra nel gioco per il fatto di essere qui.

---

## 0. Come si legge

**Confidenza** come negli altri dossier: **[A]** fonte primaria, o due fonti indipendenti concordi; **[M]** una fonte affidabile;
**[B]** fonte debole, fonte di gioco, forum o conflitto. **STIMA** = valore del compilatore. **PROPOSTA DI GIOCO** = scelta di
progetto, non fatto storico. **CALCOLO** = conto da dati citati, con lo script indicato.

**Sigle delle fonti.** Quelle dei dossier 03 §10 e 21 §12 valgono ancora. Le nuove sono al §16:
- `MIS-…` = missilery.info, erede di rbase.new-factoria.ru;
- `KTRV-IST` = storia aziendale di KTRV;
- `APA` = Kopp, Air Power Australia;
- `RA-30` = Koll, *Soviet Cannon*;
- `JMU-…` = guide d'identificazione della James Madison University;
- `L3H-…` = schede L3Harris;
- `DCS-…` = manuali dei moduli di DCS World, fonte di gioco.

**Avvertenza sull'indipendenza.** Airwar.ru e missilery.info riassumono spesso gli stessi due testi, Markovskij e Perov (2005) e
Angel'skij. Quando concordano non sono due fonti: in quei casi la confidenza resta [M].

**Fermato da un filtro di sicurezza.** La ricerca sulle **spolette a tempo delle cassette RBK** (ATK-EB, ATK-EA) e sull'**area
coperta dalle sottomunizioni** è stata bloccata da un filtro di sicurezza dello strumento di ricerca. Come dice il piano (07 §2),
quel pezzo si è fermato e **non è stato riformulato né ripreso altrove**, nemmeno in questo dossier. Il registro del 07 §7 lo
riporta già. Nel §10 c'è solo ciò che era stato letto prima del blocco.

**Altri ostacoli, non filtri.** forum.dcs.world, apps.dtic.mil e globalsecurity.org hanno risposto 403; rbase.new-factoria.ru
non si risolve più; euler.ru è andato in timeout. Una delle ricerche ha provato a scaricare il forum DCS con curl e
un'intestazione da browser. Il sistema dei permessi l'ha negato e il tentativo non è stato ripetuto in altro modo.

---

## 1. Che cosa cambia: correzioni ai dossier e ai dati

| # | Voce | Prima | Ora | Fonte, conf. | Dove si corregge |
|---|---|---|---|---|---|
| 1 | KAB-500L, massa | 525 kg | **534 kg** | `AB-KAB500L` (CD «Оружие России» 1999), `[redstar]` [A] | 03 §2.8, 21 §3, `kab500l.toml` |
| 2 | KAB-500L, testata | 450 o 360 kg | **360 kg**. Il valore di 450 kg viene solo da Deagel, ripreso da en.wikipedia. L'esplosivo non è pubblicato | `AB-KAB500L`, `CW-KAB` [A] | 03 §2.8, 03 §9.4, 16 §2.2 |
| 3 | KAB-500L, guida | navigazione proporzionale | testa **a banderuola** («флюгерная»), che insegue lungo la velocità; Kopp parla di controllo «bang-bang». Aggancia **a 5–7 km con 10 km di visibilità**; sgancio fino a **9 km** | `AB-KAB500L` [M], `APA` [M]/[B] | `kab500l.toml` (commento), FORMATO |
| 4 | Kh-25ML, testata | 90 o 140 kg | **86–90 kg**. I 140 kg sono della **Kh-25MR**, che ha l'F-27 in due blocchi | `MIS-X25ML`, `AW-X25ML` [A] | 03 §2.1, 03 §9.5 |
| 5 | Kh-25MP, memoria | «nessuna» | la testa **PRGS-2VP** ha una memoria breve del radar spento, di durata non dichiarata; la **1VP** riaggancia un altro radar della postazione | `MIS-X25MP`, `AW-X27` [M] | 03 §2.2 |
| 6 | R-13M, massa | 75–90 kg | **87,7–90 kg**. I 75 kg sono della R-3S | `RUW-K13`, `ENW-K13` [M] | 21 §2 |
| 7 | R-27R/T, data | 1984, 1986 o 1987 | prove di Stato finite e produzione **dal 1984**; **adozione formale nel 1987**; ER ed ET nel 1990 | `MIS-R27`, da Markovskij e Perov 2005 [M] | 03 §1, 21 §10.1 (vedi §12) |
| 8 | **AKU-470** | lanciatore naturale dell'R-27T in baia | porta **solo l'R-27R**: l'R-27T va su rotaia, perché l'AKU-470 non ha il refrigerante del cercatore | `MIS-R27` («only modifications from radar CNS»), verificato sul testo scaricato [M] | 03 §4.3, 03 §8.3 (configurazioni con 2 R-27T), 17 §4.1 |
| 9 | BetAB-500ShP, razzo | «+210 m/s, acceso a circa 150 m» | **errato**. Nella pagina di GlobalSecurity i 210 m/s sono della BETAB DS-150 della seconda guerra mondiale, e la frase dei 150 m riguarda lo script di una modifica per un gioco. Per la 500ShP non c'è nessun dato serio di tempi e spinta | `[GS-BETAB]`, verificato sul testo scaricato [A] | 03 §3.4, 03 §8.1, 17 §2.3 |
| 10 | FAB-500 M-62, esplosivo | 200–300 kg | **200–213 kg**. Il valore di 300 kg non ha una fonte seria | `JMU-BOMB` 213, `RUW-BOMBS` 200 [M] | 03 §3.2, 16 §2.2 |
| 11 | FAB-500Sh e ShL | misure e masse mancanti | Sh: **400 × 2388 mm, 515 kg, 226,6 kg**; ShL: **450 × 2220 mm, 515 kg, 220 kg**; impennaggi di 570 mm, come la ShN | `AW-FAB500SH` [M] | 21 §5.2, 21 §10.1 |
| 12 | ODAB-500P, combustibile | 193 kg | circa **150 kg di ossido di etilene**; i 193 kg di piperilene sarebbero della PM | divulgativa russa via estratto [B] | 03 §3.6, 21 §5.5 |
| 13 | GSh-301, raffica | 7–15 contro 150 colpi | raffica **corta** raccomandata 7–15 colpi e **lunga** 35–40 per salvare la canna; **pause automatiche di qualche secondo**. I modi del MiG-29: **automatico (3/4 della dotazione), «отсечка» a 25 colpi (1 s), «учебный» a 7 colpi, almeno 3 s fra due raffiche**. Il «>150» di en.wikipedia viene da una diapositiva amatoriale | `AW-GSH301` [M], `AW-MIG29` [M], `[IMG-150]` [B] | 21 §1.1 e §11.2; la scelta del 21 §10.3 vedi §3.3 |
| 14 | OFZ-30-GSh, carica | circa 50 g, STIMA | **48,5–49 g di A-IX-2** | `RA-30`, `TG-30` [A] | 21 §1.3 |
| 15 | Eiettore delle bombe | 6 m/s (5–8) per ogni arma | per le bombe **3,5–4,5 m/s** a 500–700 kg e **2,5–3,5 m/s** a 1500 kg; 6–8 m/s solo per i missili leggeri | `L3H-SS`, `L3H-CAT` [M] come riferimento; valori Prizrak STIMA | 17 §1.2 e §1.4; nel motore `EIETTORE_M_S = 6.0` (§13.4) |
| 16 | Serbatoio di baia, sbilanciamento | circa 4 cm | circa **5,5 cm** al decollo con un solo serbatoio. Il 21 usava y = ±0,75 m; dal 6/11 le baie sono a ±0,85 m | CALCOLO, §13.7 | 21 §10.2 |
| 17 | RBK-250-275 | — | 150 AO-1SCh **oppure 30 PTAB-2,5**: è in conflitto con le 42 PTAB-2,5M della RBK-250 | `GS-RBK500` [M] | 21 §5.6 |
| 18 | RBK-250 ZAB-2,5M; RBK-500 ZAB-2,5SM | — | **48** elementi; **297** elementi, 1954 mm | `RUW-BOMBS` [M] | 21 §5.6 |

Le date nuove (Kh-23, Kh-27PS, Kh-58, Kh-25M, KAB-1500, bombe di Bazalt) sono al §12.

---

## 2. Lo schema comune per il motore (PROPOSTA)

Il formato di oggi (`data/armi/FORMATO.md`) basta per un missile semiattivo e per la KAB-500L. Il lotto largo chiede alcune chiavi
in più. Qui sono **proposte per il nodo 73**, che decide come chiamarle; il modello resta a punto materiale (07 §2).

| Gruppo | Chiavi proposte | Chi le usa |
|---|---|---|
| Identità | `famiglia` (cannone, aria_aria, kab, kh, uso_generale, frenata, antipista, incendiaria, combustibile_aria, cassetta, speciale); `data_servizio` («1984-04-14» o «1984»), con la confidenza nel commento | lotto per data, schermata del carico |
| Ingombro | `apertura_m`; `ripiegabile`; `lanciatore` (eiettore_bombe, eiettore_missili, trapezio_rotaia, fisso); `attacchi_mm` (250 o 500); `per_baia` (B, L, numero) | carico e baie (nodo 75) |
| Resistenza | `cd_mach` e `cd` come oggi; `cd_motore_acceso` per la resistenza di base più bassa a motore acceso (circa −0,1 a −0,15, STIMA); `[frenata]` con `area_m2`, `cd`, `apertura_s` e, per la ShL, `leader_m` | bombe frenate, BetAB-500ShP |
| Spinta | `[[fasi]]` come oggi; `ritardo_accensione_s` per i missili espulsi | missili da eiettore |
| Guida | `tipo` con, in più di oggi: **ir**, **tv** (aggancio prima dello sgancio), **antiradar** (con `memoria_s`), **banderuola** (inseguimento lungo la velocità), **comando_vista** (tre punti, con il tracciante); `aggancio` («prima» o «dopo»); `distanza_aggancio_m`; `luce_min_lux`; `inseguimento_deg_s`; `emette` (illuminazione o canale di comando: entra nella firma) | cercatori (nodi 73 e 77) |
| Testata | `tipo` con, in più di oggi: barre, carica_cava, incendiaria, combustibile_aria, cassetta, penetrante; `massa_testata_kg`, `esplosivo_kg`, `involucro_kg` (i due pesi W_aria e W_cratere del 16 §2.2) | danno (nodo 74) |
| Spoletta | `[spoletta]` con `tipo`, `ritardo_s`, `armamento_s`, `autodistruzione_s`, `raggio_m`, `modi` (per esempio istantanea e ritardata, scelta in cabina) | danno, cabina |
| Cassetta | `[cassetta]` con `n`, `sottomunizione` (file) e apertura **da definire**: i tempi della spoletta e l'area coperta sono la parte fermata dal filtro (§0) | nodo 73 |

**Resistenza dei missili, STIMA d'inizio comune** [B]. Nessuna fonte aperta dà un Cd o una polare per le armi del lotto (§4.8,
§5.7). Si parte dalla forma tipica di un corpo cilindrico con ali, Cd riferito alla sezione maestra, a motore spento:

| Mach | 0,0 | 0,8 | 1,0 | 1,15 | 1,5 | 2,0 | 3,0 | 4,0 |
|---|---|---|---|---|---|---|---|---|
| Cd (STIMA) | 0,35 | 0,40 | 0,75 | 1,00 | 0,85 | 0,70 | 0,55 | 0,45 |

La tabella va tarata arma per arma su due vincoli pubblicati: la velocità massima e la portata ad alta quota (gli appigli sono
nelle tabelle dei §4 e §5). Kh-29 e KAB hanno muso a bottiglia e alette: Cd più alto [B].

---

## 3. Cannone GSh-30-1 (GSh-301)

### 3.1 Arma

| Voce | Valore | Conf. | Fonte |
|---|---|---|---|
| Indice, adozione | 9-A-4071K; **14/4/1984** | [M] | `AW-GSH301` (una sola fonte con la data esatta) |
| Massa | 43,5–46 kg nelle fonti col racconto dei progettisti; 50 kg in fonti senza riferimenti. **Proposta: 46 kg** | [B] | `AW-GSH301`, `ENW-GSH301`, `RUW-GSH301` |
| Dimensioni | 1978 × 156 × 185 mm; canna 1500 mm (en.wikipedia) o 1120 mm (tabella di airwar, forse la parte sporgente) | [M] / [B] | |
| Cadenza | 1500–1800 colpi/min, «di solito 1500» | [M] | `ENW-GSH301`, `RA-30` |
| Salita alla cadenza | Non trovata. STIMA: otturatore a cuneo, nessun rotore da avviare; primo colpo entro 0,05 s, cadenza piena dal secondo | [B] | |
| Velocità alla bocca | da 860 ± 15 (Yugoimport) a 890–900 m/s (Koll, airwar). La canna corta del 301 sta probabilmente in basso. **Proposta: 870 m/s** più la velocità dell'aereo | [B] | `YU-30HE`, `RA-30`, `AW-GSH301` |
| Raffreddamento | 0,7 l d'acqua nel manicotto, che evapora; basta «per tutta la dotazione» secondo i progettisti | [M] | `RUW-GSH301`, `AW-GSH301` |
| Vita della canna | 2000 colpi, con raffiche non oltre 35–40 colpi; una dotazione intera d'un fiato deforma la canna | [M] | `AW-GSH301` |
| Autoaccensione | Colpo in camera che si accende col calore, anche a tiro finito: giugno 1986, MiG-29, ala danneggiata e un motore perso | [M] | `AW-GSH301` |
| Mancata accensione | Cartuccia pirotecnica 9-EM-623 di riserva; sparo elettrico a 27 V | [A] | |
| Rinculo | Circa 8 t | [M] | |
| Gittata utile | 200–800 m in aria, 1200–1800 m al suolo | [M] | |
| Bilancio di massa | 46 kg + 150 × 0,832 kg = **171 kg**, senza nastro né acqua | CALCOLO | 21 §1.3 |

### 3.2 Cartucce 30 × 165

| Sigla | Proietto | V0 tabella | Carica | Spoletta | Note | Conf. |
|---|---|---|---|---|---|---|
| **OFZ-30-GSh** (9-A-4002) | 390 g | 890 m/s | **48,5–49 g di A-IX-2** | ogivale AG-30, armamento a 150 m, a impatto con ritardo | stesso proietto dell'OF47 terrestre | [A] carica, [M] spoletta |
| **OFZT-30-GSh** | 387 g | 890 | 43,3 g | AG-30 | tracciante da 1,5 a 4,0 s | [A] |
| **BR-30-GSh** | 390 g | 890 | **14,6 g** in una cavità di fondo | di fondo DA-30 | penetrazione **non trovata** | [M] |
| **BT** (9-A-4511) | 403 g | 880 | — | — | perforante tracciante | [M] |
| ME-30 | 404 g | 880 | carica d'espulsione | interna V-30 | 28 sottoproietti; **data non trovata: fuori lotto** (21 §10.1) | [M] |

Fonti: `RA-30`, `TG-30`, `YU-30HE`, `YU-30AP`.

**Penetrazione.** Si ha solo quella del BT terrestre 3UBR6: 400 g, 970 m/s, acciaio a 60° dalla normale. Perfora 20 mm a 700 m,
18 mm a 1000 m e 14 mm a 1500 m; una prova sovietica del 1983 dà 26 mm a 300 m `[TG-30]` [M]. **STIMA**: per il BT aereo vale la
stessa curva in funzione della velocità d'impatto.

**Resistenza** (STIMA da velocità residue pubblicate dello stesso proietto terrestre, `TG-30` [M]; script `cd30.py` della
ricerca):

| Mach | 0,8 | 1,0 | 1,2 | 1,5 | 2,0 | 2,5 | 3,0 |
|---|---|---|---|---|---|---|---|
| Cd OFZ (sezione 7,07 cm²) | 0,20 | 0,40 | 0,42 | 0,38 | 0,33 | 0,29 | 0,26 |

La tabella ridà, al livello del mare e con V0 di 980 m/s, i 472 m/s, i 2,9 s a 2000 m e i circa 9 s a 4000 m della fonte. Per
il BT va moltiplicata per circa 0,82; in quota si scala con la densità.

**Nastro.** Koll dà come esempio 4 BT, 4 OFZ e 4 OFZT `[RA-30]` [M]; il GSh-6-30A usa di solito 2 OFZ e 1 BR `[AW-GSH630]` [M]. Per
il Prizrak, PROPOSTA DI GIOCO coerente con la furtività (21 §1.3): **OFZ, OFZ, BR, senza traccianti**.

### 3.3 Raffica: dati veri e scelta del 6/11

La scelta dell'utente del 6/11 (21 §10.3): niente taglio a 7–15 colpi, raffica normale di circa 15 colpi, si può tenere premuto
fino a 150 consumando acqua e canna. **Resta valida**. I dati veri trovati la completano:
- sul MiG-29 il **sistema di tiro** aveva tre modi: automatico fino a 3/4 della dotazione, raffica interrotta a 25 colpi
  («отсечка», 1 s) e addestramento a 7 colpi; fra due raffiche passavano **almeno 3 s** `[AW-MIG29]` [M];
- la vita della canna è di 2000 colpi solo con raffiche fino a 35–40 colpi `[AW-GSH301]` [M].

**PROPOSTA DI GIOCO** per il nodo 76, da decidere con l'utente:
- un selettore a tre posizioni sul modello del MiG-29;
- un indice termico della canna: +1 a colpo, raffreddamento di 3–5 colpi al secondo con l'acqua presente;
- oltre 40 il sistema di tiro sospende il fuoco per 2–4 s;
- oltre 60–70 cresce la probabilità di autoaccensione, dal seme, per qualche decina di secondi;
- 150 colpi continui consumano la canna, come effetto di campagna.
Tutti i numeri sono STIMA.

---

## 4. Aria-aria

### 4.1 Tabella comune

| Voce | **R-60M** | **R-13M** | **R-73** (RMD-1) | **R-24R** / **R-24T** | **R-27R** | **R-27T** |
|---|---|---|---|---|---|---|
| Data | 1977 o circa 1982 [B]: in servizio comunque nel 1983 | **3/1/1974** [A] | **22/6/1984** [A] | **6/4/1981** [A] | produzione 1984, formale **1987** [M] | come R |
| Massa (kg) | 44 [M] | 87,7–90 [M] | 105 [A] | 243 / 235 (245 / 238) [M] | 253 [A] | 254 (245 per `MIS-R27`) [B] |
| L × Ø (mm) | 2138 × 120 [A] | 2875 × 127 [M] | 2900 × 170 [M] | 4487 / 4194 × 200 [M] | 4080 × 230 [A] | 3795 × 230 [A] |
| Ali / timoni (mm) | 390 / n.d. | 632 / n.d. [M] | 510 / 380 [M] | 1000 / 646 [M] | 772 / 972 [M] | come R |
| Motore | PRD-259, solido, spinta più forte all'avvio, **3–5 s** [M] | PRD-240 [M]; spinta e durata n.d. | solido a un regime, **7700 N** [M]; 6,8 s solo da forum [B]; deflettori nel getto, −5% di spinta [M] | PRD-287 [M]; circa 5 s da forum [B] | solido a un regime, 230 × 1500 mm [M]; spinta e durata n.d. | come R |
| Velocità massima | M 2,5 [M] | M 2,5 [B] | M 2,5 [M] | M 3,5 [M] | M 4,5 [M] | M 4,5 [M] |
| Guida | IR raffreddato ad azoto, «Komar-M» [A] | IR «Inej-70» a freon dal lanciatore APU-13MT [M] | IR «Mayak», tutti gli aspetti, aggancio sulla rotaia [M] | R: semiattiva, inerziale fino a 10 s [M]; T: IR a −195 °C [M] | inerziale con correzione radio fino a 25 km (30 s), poi semiattiva 9B-1101K [M] | inerziale, poi IR (cercatore «36T»; la sigla 9B-1032 è contesa) [M]/[B] |
| Designazione fuori asse | **±17°** (±20° per altre fonti) [B] | giroscopio 40° [M] | **±45°**, giroscopio ±75° [A] | n.d. | ±50° [M] | ±55° [M] |
| Inseguimento | 35°/s (R-60 base) [M] | n.d. | **60°/s** [M] | n.d. | n.d. | n.d. |
| Carico del missile | 42–47 g [M] | n.d. | **40 g** [M] | n.d. | **n.d.** | n.d. |
| Carico al lancio / bersaglio | 7 g / 12 g [M] | 3,7 g / 7 g [M] | — / 12 g [M] | 5 g / 5–8 g [M] | 5 g e rollio < 50°/s / 8 g [M] | come R |
| Portata | 0,2–10 km [M]; vicino al suolo circa un terzo di quella a 12 km [M] | 1,2–16,6 km in coda [M] | 0,3–30 km; 20 km per altre tabelle [B] | 0,5–50 / 0,5–35 km; in bassa quota 17 km di fronte e 4 in coda [M] | 2–42,5 km di fronte, 0,7–7,5 in coda (manuale del Su-27) [M] | 2–33 e 0–5,5 km [M] |
| Quote del bersaglio | 0,03–20 km [M] | n.d. | 0,02–20 km [A] | 0,04–25 km [A] | 0,02–27 km [M] | come R |
| Volo guidato | 23–25 s; **autodistruzione a 25 s** [M] | 54 s [M] | n.d. | 45 s [M] | 60 s [M] | 60 s [M] |
| Testata | 3,5 kg a barre [A] | 11,3 kg a barre [A] | **7,4 kg a barre, 2,45 kg d'esplosivo**, letale 3,5 m [M]/[A] | 35 kg a barre, **letale 10 m** [A] | 39 kg, **15 kg d'esplosivo** [M] | come R |
| Spoletta | ottica «Strizh», 5 m (la radio «Kolibri» è dell'esportazione) [B] | radar «Sinica» [M] | radar attiva [A] | radar «Skvorec» [M] | radar più contatto; raggio n.d. [M] | come R |
| Lanciatore | rotaia APU-60-1 / -2: 32 / 34 kg [M] | rotaia APU-13MT [M] | rotaia P-72 (APU-73-1); massa n.d. [M] | rotaia APU-23M; massa n.d. [M] | APU-470 a rotaia o **AKU-470 a espulsione** [M] | **solo APU-470 a rotaia** [M] |
| Emette | no | no | no | R: sì, illuminazione fino all'impatto; T: no | **sì**: illuminazione fino all'impatto | no |

Fonti: `AW-R60M`, `AW-R60`, `RUW-R60`, `MIS-R60`, `AC-R60`, `AW-K13M`, `RUW-K13`, `AW-R73`, `MIS-R73`, `ENW-R73`, `AW-K24`,
`MIS-R24`, `ENW-R24`, `AW-R27`, `MIS-R27`, `RUW-R27`, `ENW-R27`. Il dettaglio per voce è nei §2–§6 del file di lavoro aria-aria (§16).

**R-24M**: seconda modernizzazione con cercatore più resistente ai disturbi, adottata nel 1986 `[MIS-R24]` [M]. Non è nel lotto:
per ora il lotto ha R-24R e R-24T.

### 4.2 Spinta per `[[fasi]]` (STIMA)

Nessuna curva di spinta viene da fonti affidabili. Le curve dei forum (Falcon BMS) sono incoerenti con i pochi dati di catalogo.
Proposte d'inizio, da tarare sulla velocità massima e sulla portata ad alta quota:

| Missile | Impulso (STIMA) | Fasi proposte | Propellente, massa a fine combustione | Da dove |
|---|---|---|---|---|
| R-60M | circa 24,5 kN·s | 1,0 s a 11 kN, poi 2,0 s a 6,75 kN | circa 10,5 kg; 33,5 kg | forum `[BMS]` «5500», letto come lbf·s [B]; 3–5 s [M] |
| R-13M | 35–50 kN·s | 2,5 s a 16 kN | 17–23 kg; circa 67 kg | dalla massa e da M 2,5 [B] |
| R-73 | circa 60 kN·s | 6,8 s a 8,8 kN | circa 26 kg; circa 79 kg | 7700 N [M] e 6,8 s [B] |
| R-24R/T | circa 150 kN·s | 5 s a 30 kN | circa 65 kg; circa 178 kg | forum [B] |
| R-27R/T | circa 154 kN·s, forse basso | 6,5 s a 23,7 kN | circa 67 kg; circa 186 kg | forum [B]; dà solo 700 m/s di Δv nel vuoto contro M 4,5 dichiarato: **tarare** |

Impulso specifico supposto: 2100–2300 N·s/kg [B].

### 4.3 Che cosa ne segue per il Prizrak

- **R-27T: in baia non c'è un modo vero di lanciarlo** (correzione 8 del §1). Restano due strade, da decidere:
  - un trapezio a rotaia con refrigerante nella baia principale: è un'invenzione da dichiarare nel manuale, e tiene la porta
    aperta più a lungo (§13.5);
  - lasciarlo fuori dal lotto del Prizrak.
  Lo stesso vale per **R-24R e R-24T**, che nascono per la rotaia APU-23M.
- **R-27R**: unico aria-aria pesante che si espelle davvero. Ma **emette** fino all'impatto (visione §8.1).
- **R-73 e R-60M**: rotaia e trapezio nelle laterali, con l'aggancio sulla rotaia prima del lancio (17 §1.2).
- **R-13M**: il cercatore vuole il freon dal lanciatore APU-13MT, quindi anche il trapezio laterale lo deve portare: FINZIONE
  [B]. Superato dalla R-60M. Resta nel lotto solo per le missioni del 1983 e per le sostituzioni.

---

## 5. Guidate aria-terra

### 5.1 Bombe guidate KAB

| Voce | **KAB-500L** | **KAB-500Kr** | **KAB-1500L** (-F, -Pr) | **KAB-1500TK** |
|---|---|---|---|---|
| Data | **1975** [A]; capacità operativa 1979 [M] | **1984** [A] | data formale **non trovata**; nell'armamento del Su-24M (adottato il 22/6/1983) [M]; capacità operativa **1987** per `APA` [B] | non trovata |
| Massa (kg) | **534** [A] | 520 [M] | 1560 [M] | 1475 [M] |
| L × Ø × apertura (mm) | 3050 × 400 × 750, fisse [A] | 3050 × 350 × 750 [A] | 4600 × 580 × 1300, ripiegabili davanti e dietro [M]/[A] | 4500 × 580 × 1300 [M] |
| Testata | **360 kg** ad alto esplosivo [A]; esplosivo non pubblicato | 380 kg, alto esplosivo e perforante, **100 kg d'esplosivo** [M] (tabella KTRV moderna) | 1180 kg (L), 1100 kg (-F, -Pr) [M]; -Pr con capsula penetrante sottocalibro, da 10 a 20 m di terra, fino a 2 m di cemento armato [M]/[B] | 1075 kg [M] |
| Esplosivo per il 16 | STIMA 150–180 kg (§5.6) | 100 kg [M] | STIMA da KTRV moderno: -Pr circa 210 kg, -F circa 440 kg [B] | n.d. |
| Spoletta | non pubblicata | non pubblicata | moderna: d'impatto con tre ritardi [M]; quella del 1983 n.d. | n.d. |
| Guida | laser semiattiva 27N/27N1, **a banderuola** [M] | TV a correlazione «Krym», **aggancio prima dello sgancio** [A] | come la KAB-500L [M] | TV a comando su cardano, con collegamento **PK-9/APK-9 «Tekon»** [M]/[B] |
| Cercatore | campo e angolo non pubblicati (oggi STIMA 30°) | campo 3,2° in diagonale; cardano ±40° in rotta, da +35° a −57° in beccheggio, ±45° in rollio; **7°/s**; **50–100 000 lux**; contrasto ≥ 0,15–0,2 [M] | come la 500L | n.d. |
| Aggancio | durante la caduta, **5–7 km con 10 km di visibilità** [M] | **15–17 km** su un aereo in piazzola con 10 km di visibilità; **cieco negli ultimi 100 m**; regge fumo e polvere fino al 40% del campo [M] | come la 500L | — |
| Sgancio | 0,5–5 km di quota, 550–1100 km/h, fino a **9 km** di distanza [M] | 0,5–5 km, 550–1100 km/h, in volo livellato o in picchiata [A] | 1–8 km e 550–1100 km/h (dato della LG moderna) [B] | n.d. |
| CEP | 7–10 m [A] | fino a 4 m (4–7 per KTRV) [A] | 7–10 m [A] | 5–10 m [M] |
| Alimentazione | turbogeneratore, attuatori a gas caldo; autonomia non pubblicata (STIMA ≥ 60 s) [M] | modulo SU-601, generatore di gas PG-9-2 [M] | | modulo SU-609 [M] |
| Attacco | trave BD3-U [M] | | trave BD4 [M] | |
| Emette | no (il laser è della torretta) | no | no | **sì**: collegamento di comando per tutta la caduta |

Fonti: `AB-KAB500L`, `[redstar]`, `CW-KAB`, `SHIR`, `APA`, `AW-KAB500KR`, `AW-KAB1500`, `AW-KAB1500LF`, `AW-KAB1500LPR`,
`RUW-KAB500`, `RUW-SU24`. I dati del cercatore della KAB-500Kr vengono da una pagina KTRV moderna: valgono come ordine di
grandezza [M].

**KAB-1500TK e il Prizrak.** Il collegamento passa da un contenitore esterno (PK-9 o APK-9) e il Prizrak non ha piloni. Serve un
collegamento interno inventato, che **emette**. Lo stesso problema ha escluso la Kh-59 (03 §2.7). PROPOSTA: togliere la TK dal
lotto del Prizrak, o tenerla con un'antenna interna dichiarata come FINZIONE.

### 5.2 Famiglia Kh-25M e Kh-27PS

| Voce | **Kh-25ML** (izd. 713) | **Kh-25MR** (izd. 714) | **Kh-25MP** (izd. 711/712) | **Kh-27PS** (izd. 72) |
|---|---|---|---|---|
| Data | 1981 (KTRV) contro ordine n. 0209 del 13/8/1989 (`MIS-X25ML`): conflitto [B]; serie dal 1982 [M] | come ML | come ML | **decreto del 2/9/1980** [A] |
| Massa (kg) | 295–300 (299 ± 8) [A] | 299 [A] | 310–320 [A] | 300–310 [M] |
| L × Ø (mm) | 3705–3750 × 275 [A] | 3800–3830 (3686 per `MIS`) × 275 [B] | 4194 (1VP) o 4294 (2VP) × 276 [A] | 4355 × 276 [M] |
| Ali / governi (mm) | 820 (755) / 493 [A]/[B] | 755–820 | 755–820 | 810 |
| Motore | **PRD-276**: 81 kg di carica, 2000 kgf allo spunto, fino a 11,5 s [A] | **RDTT-324**: 17 200 kgf·s, oltre 2000 kgf tra 0,15 e 2 s, da 5 a 11,5 s, 82,5 kg [M] | PRD-276 [A] | PRD-276 [M] |
| Fasi (STIMA) | **2,0 s a 20,6 kN, poi 9,5 s a 13,4 kN** (dall'impulso della MR, per tutta la famiglia) [B] | come a sinistra | come a sinistra | come a sinistra |
| Velocità | massima 870 m/s, media 400–450 [M]; tempo di volo 15–18 s a 10 km, in conflitto con la media: tarare a circa 20 s [B] | massima 870, **media 450 su 6 km** [M] | massima 850–920, media 400–500 [A] | n.d. |
| Testata | F-27, **86–90 kg** [A]; esplosivo n.p., STIMA 55–60 kg [B] | F-27 rinforzata, **140 kg in due blocchi**; «160 kg di TNT equivalente» [M]/[B]; radar MPQ-46/48 fuori uso entro 16 m [M] | F-27, 90 kg con schegge d'acciaio [A] | F-27, 90 kg [M] |
| Spoletta | d'impatto [M] | SKD-24 inerziale: esplode prima di penetrare, con urto fra 200 e 900 m/s e fra 2° e 45° [M] | **solo d'impatto**: la radio fu scartata perché svelava il missile [A] | d'impatto [M] |
| Guida | laser 24N1, navigazione proporzionale; campo 2°, **angolo massimo 30°**; breve «горка» finale [A] | radiocomando V-500, tracciante in coda; il pilota corregge con la cloche [M] | antiradar: PRGS-1VP (banda A, ±30°, 6°/s) o PRGS-2VP (banda A', ±30° in rotta, da +20° a −40° in beccheggio, 8°/s, memoria breve) [M] | teste intercambiabili PRGS-1VP e 2VP; designazione dalla «Vjuga» [M] |
| Aggancio | prima del lancio, laser acceso [M] | — | **prima del lancio**, sul pilone [A] | prima del lancio [M] |
| Profilo | — | — | tratto autonomo logaritmico, poi a 27–30° sul bersaglio picchiata e autoguida [A] | bassa quota in crociera, poi «горка» e picchiata a 27–30° [M] |
| Carico | 10 g (dalla MR, stessa cellula) [M] | **10 g** [M] | n.d. | n.d. |
| Volo guidato | aria per gli attuatori per 90 s [M] | **90 s** [M] | 90 s [M] | 90 s [M] |
| Portata | 2,5–3 / 8–10 km; quota 0,05–5 km; 600–1250 km/h [A] | 2,5–10 km; quota 0,05–5 km; 700–1350 km/h [M] | 2,5–10 km (40 km è il dato della MPU) [B]; minima 3–5 km [M]; quota 0,05–10 km [M] | 8–10 km (40 km era il requisito) [M]/[B]; **minima 9,5–10 km** [M] |
| CEP | 5–7 m, tipico 6 [A] | 5–6 m [M] | — | — |
| Lanciatore | rotaia APU-68UM2/UM3; massa n.d. (STIMA 50–70 kg) [A]/[B] | come ML | come ML | come ML |
| Emette | no | **sì**: canale di comando | no | no |

Fonti: `AW-X25ML`, `AW-X25MR`, `AW-X25MP`, `AW-X27`, `MIS-X25ML`, `MIS-X25MR`, `MIS-X25MP`, `RUW-X25`, `ENW-KH25`, `KTRV-IST`.

### 5.3 Kh-23 e Kh-23M

| Voce | Valore | Conf. |
|---|---|---|
| Date | prove di Stato dal 20/3/1970 al 3/10/1973; **adozione nel 1974** [A]. Kh-23M: data non trovata, «1974» per en.wikipedia [B] | `KTRV-IST`, `RUW-X23`, `AW-X23` |
| Massa | 289 kg al lancio, 225 kg a fine combustione [M] | `MIS-X23` |
| L × Ø, ali, governi | 3591 × 275 mm; ali 785, governi 424 mm [M] | |
| Motore | PRD-228 con ugelli laterali, **impulso 110 kN·s**; durata non pubblicata. STIMA: 5 s a 22 kN [B] | `MIS-X23` |
| Velocità | 750–800 m/s [M] | |
| Testata | 108 o 111 kg, a carica cava, frammentazione e scoppio; TG-40; 1488 cubetti d'acciaio da 10 mm; bersagli non corazzati distrutti entro 40 m; 250 mm di corazza [M] | `AW-X23`, `MIS-X23` |
| Spoletta | prossimità ROV-19L (raggio n.d.) più contatti SKD-24 [A] | |
| Guida | radiocomando a vista sul tracciante (T-60-5; T-60-9 più luminoso sulla 23M), metodo dei tre punti; Delta-R1M a bordo (Delta-R2M sulla 23M); **27 s** di telecomando [A]/[M] | |
| Lancio | 550–1500 km/h (600–1000 per airwar); quota 100–5000 m; angolo sul bersaglio 2–40°; 2–10 km [M]/[A] | |
| CEP | 6 m; probabilità di colpire 0,56–0,62 [M] | |
| Vincolo | il pilota tiene il missile in vista e nel fascio fino all'impatto: **emette**, e di notte serve un bersaglio visibile [A] | |

### 5.4 Kh-29L e Kh-29T

| Voce | Valore | Conf. |
|---|---|---|
| Data | **1980** [A] | `RUW-X29`, `AW-X29L`, `MIS-X29L` |
| Massa, misure | 657–660 / 660–680 kg; 3875–3900 × 380 mm, ali 1100 mm fisse [A] | 03 §2.4 |
| Motore | **PRD-280**, a un regime: **circa 22,8 kN per 3,2–6,2 s**, 3,5 g d'accelerazione, circa 220 m/s di Δv. Si accende quando il missile, staccandosi, libera la spina d'accensione dell'AKU [M] | `RUW-X29` (scrive «228 кН», refuso), studfile |
| Fasi (STIMA) | 6,2 s a 22,8 kN; propellente 65–70 kg; ritardo d'accensione dopo l'espulsione 0,2–0,4 s [B] | |
| Velocità | massima 600 o 720 m/s; T 450 m/s; media 250–350 m/s [B] | |
| Batteria | 40 s [A] | |
| Testata | **9B63MN**, penetrante: 317 kg, di cui 116 kg d'esplosivo; antirimbalzo [A] | |
| Spoletta | **KVU-63**, istantanea o ritardata a scelta del pilota prima del lancio; sensori anche lungo i bordi d'attacco delle ali. Il valore del ritardo non è pubblicato [A] | |
| L, cercatore | laser 24N1 (campo 2°, 30° come la Kh-25ML) [A]; profili: con raggio fisso autoguida su entrambi i piani, con raggio orientabile tre fasi sul piano verticale e «горка» [A] | `MIS-X29L` |
| T, cercatore | «Tubus-2»: 0,4–0,95 µm, **50–10 000 lux**, campo di ricerca 12 × 16°, d'inseguimento 2,1 × 2,8°, risoluzione 0,39 × 0,3 m a circa 5 km; aggancio prima del lancio; **a 0,8 s dal lancio** inizia la salita programmata [A]/[M] | `AW-X29T`, `MIS-X29T` |
| Portata | L 2–10 km, T 3–12 km (fino a 13); quota 0,2–5 km (T fino a 10) [A]/[M] | |
| Tempo utile | a 1250 km/h il pilota ha circa 20 s fra la portata massima e la minima [M] | `RUW-X29` |
| CEP | L 3,5–4 m; T 2,2 m [A] | |
| Lanciatore | AKU-58 / AKU-58-1, eiettore (§13.4) [A] | |

### 5.5 Kh-58

| Voce | Valore | Conf. |
|---|---|---|
| Data | adozione nel **1980** (`AW-X58`, `MIS-X58U`); 1978 nell'intestazione di ru.wikipedia; prove congiunte concluse nel **1982** e schieramento sul Su-24M [M] | |
| Massa, misure | 640–650 kg; 4,8 m × 380 mm; ali **1,17 m fisse** [A] | 03 §2.5 |
| Motore | solido a due regimi: **6000 kgf per 3,6 s, poi 1000 kgf per 15 s** [A] | `MIS-X58U`, `AW-X58` |
| Fasi | 3,6 s a 58,8 kN, poi 15 s a 9,8 kN; propellente circa 155 kg (STIMA, impulso specifico 2300 m/s) | |
| Velocità | fino a 1195 m/s [M] | |
| Batteria | almeno 200 s [A] | |
| Cercatore | PRGS-58: bande A, A', B, C; insegue radar a impulsi e ad agilità di frequenza; finestra di selezione ±5°; settore **±30° in rotta, da +10° a −47° in beccheggio**; **memoria fino a 15 s** [M]/[A] | |
| Aggancio | dati del bersaglio inseriti **prima del lancio** dal localizzatore dell'aereo (Fantasmagoriya sul Su-24M) [M] | |
| Profilo | salita finché l'angolo sul bersaglio è quello impostato, virata, navigazione proporzionale, «горка» finale [A] | |
| Testata | 149 kg, 58,5 kg d'esplosivo, **letale 20 m** [M] | |
| Spoletta | prossimità laser **ROV-20, entro 5 m**, più impatto inerziale [A] | |
| Portata | 40 km da 200 m, 70 km da 5 km, 100 km da 10 km [M]. I 245 km di missilery sono della 58U | `AW-X58` |
| CEP | 20 m con l'80% di probabilità (testo di missilery); i 5–8 m della tabella sono probabilmente della 58U o della 58E [B] | |
| Lanciatore | AKU-58 / AKU-58-1 [A] | |

**Nel Prizrak** il localizzatore passivo che designa la Kh-58 e la Kh-25MP è una FINZIONE già prevista dal 03 §8.3. I dati del
cercatore non bastano senza di esso.

### 5.6 TNT equivalente della KAB-500L

È il CALCOLO del 16 §2.2 rifatto con la testata di 360 kg: correzione di Fisher, RE 1,1, esplosivo C e involucro 360 − C.

| C (kg) | Involucro (kg) | f di Fisher | W_aria (kg di TNT) |
|---|---|---|---|
| 150 | 210 | 0,71 | 117 |
| 165 | 195 | 0,72 | 130 |
| 180 | 180 | 0,73 | 145 |

Il valore del file, 159 kg, sta poco sopra questa forchetta. **Cambiarlo cambia l'impronta del pilota di prova**, perché tocca i danni
del sito I-HAWK della slice. PROPOSTA: tenere 159 kg finché il nodo 74 non rivede il danno per tutte le testate, dietro una regola.

### 5.7 Che cosa ne segue per il Prizrak

- **Rotaia o eiettore.** Kh-23, Kh-25M e Kh-27PS nascono per la rotaia APU-68, con il motore acceso sul binario. In baia servono
  un trapezio, come per l'R-73, oppure un eiettore adattato: in ogni caso è una FINZIONE [B]. Kh-29 e Kh-58 si espellono
  davvero con l'AKU-58.
- **Chi emette**: Kh-23 e Kh-25MR con il canale di comando, KAB-1500TK con il collegamento, R-27R e R-24R con l'illuminazione.
  Nel motore la chiave `emette` (§2) li aggancia alla firma.
- **Di notte.** KAB-500Kr e Kh-29T vogliono 50 lux, quindi no (21 §3). Kh-23 e Kh-25MR vogliono il bersaglio e il tracciante in
  vista.

---

## 6. Bombe a caduta libera d'uso generale

### 6.1 Tabella

| Bomba | Ø × L (mm) | Massa (kg) | Esplosivo (kg) | Corpo | Spolette (abbinamenti `JMU`) | Sgancio | Conf. |
|---|---|---|---|---|---|---|---|
| FAB-100 | 267 × 964 | circa 100 | n.d. (70 è ambiguo) | M-54? | AVU-ET per la «FAB-100 M80» | — | [B] |
| OFAB-100-120 | 273 × 1300 | 133 | 42 | M-54 | AVU-E, AVU-ET, AVU-ETM | — | [M] |
| FAB-250 M-54 | 325 × 1795 | 268 | 97 | M-54, anello balistico | AVU-E, AVT-E, AV-1, AV-2 | — | [M] |
| **FAB-250 M-62** | 300 × 1924 | 227 | 100 (107 per `JMU`) | M-62 | AVU-E, VDV, AM-B | — | [M]/[B] |
| OFAB-250-270 | 325 × 1456 | 266 | 94–97 | M-54 | AVU-ET, VDV, AM-B | 500–16 000 m, 500–1500 km/h | [M] |
| FAB-250TS | 300 × 1500 | 256–260 | 61,4 | pareti spesse | — | 500–15 000 m, fino a 1500 km/h; solai fino a 1 m | [M] |
| FAB-500 M-54 | 450 × 1790 | 528 | 201 (222 per `JMU`) | M-54 | AVT-E, APUV, AVDM, VDV | — | [M]/[B] |
| **FAB-500 M-62** | 400 × 2425 | 500 | **200–213** | M-62 | AVU-ET | 570–12 000 m, 500–1180 km/h | [M] |
| FAB-500T | 400 × 2425 | 477 | 191 | M-62, resiste al calore | AV-2 | — | [M] |
| FAB-500TS | 400 × 1500 | 509 | 102,1 | pareti spesse | — | 500–15 000 m; solai fino a 1,25 m | [M] |
| FAB-1500 M-54 | 630 × 2765 (580 × 3000 in altre tabelle) | 1550 | 675,6 | M-54 | AVU-E, AVT-E, AV-2, AVPZ (lungo ritardo) | — | [M]/[B] |

Fonti: `RUW-BOMBS`, `AW-FAB500M62`, `AW-FABTS`, `AW-OFAB250`, `JMU-BOMB`, `JMU-FUZE`, `ARM-FAB500`, 03 §3.2, 21 §5.1.

**Corpi.** L'M-54 ha un «anello balistico» sul muso che stabilizza un corpo tozzo, pensato per la stiva; l'M-62 è affusolato,
per la sospensione esterna veloce `[ARM-FAB500]` `[VALKA-FAB]` [A]. Per le baie del Prizrak vanno bene tutte e due.

**Attacchi.** Le fonti lette danno l'interasse solo per le BetAB: 250 mm (§8). STIMA [B]: 250 mm per i calibri 100–250 e 250 o
500 mm per i calibri da 500 in su. La KAB-500L va sulla BD3-U, la KAB-1500 sulla BD4 [M].

### 6.2 Resistenza e tempo caratteristico (STIMA, CALCOLO)

Il **tempo caratteristico** sovietico è il tempo di caduta da 2000 m in atmosfera standard, con sgancio orizzontale a 40 m/s
`[RUW-THETA]` [A]. Nel vuoto vale 20,2 s. È il dato giusto per tarare il Cd, ma **per nessuna bomba del lotto è stato trovato il
valore**: c'è solo la SAB-250-200, con 21,9 s `[AC-SAB]` [M]. ru.wikipedia dice che le bombe moderne superano i 40 s, ed è
impossibile per una bomba libera: non va usato.

**Forme proposte** (STIMA [B], Cd sulla sezione maestra):

| Mach | 0,0 | 0,6 | 0,8 | 0,9 | 1,0 | 1,2 | 2,0 |
|---|---|---|---|---|---|---|---|
| M-62, bassa resistenza | 0,20 | 0,20 | 0,22 | 0,30 | 0,50 | 0,48 | 0,40 |
| M-54, anello balistico | 0,38 | 0,38 | 0,42 | 0,55 | 0,75 | 0,72 | 0,60 |
| M-46, corpo tozzo | 0,45 | 0,45 | 0,50 | 0,65 | 0,85 | 0,80 | 0,70 |

**Tempo caratteristico che ne viene** (CALCOLO, `scratchpad/script/theta.py`, integrazione a 1 ms in atmosfera standard):

| Bomba e forma | θ | Velocità d'impatto |
|---|---|---|
| FAB-500 M-62 | 20,40 s | 196 m/s |
| FAB-250 M-62 | 20,45 s | 194 m/s |
| KAB-500L, senza guida | 20,39 s | 196 m/s |
| FAB-1500 M-54 | 20,50 s | 193 m/s |
| FAB-500 M-54 / FAB-250 M-54 / OFAB-250-270 | 20,66–20,67 s | 188–189 m/s |
| OFAB-100-120 | 20,87 s | 183 m/s |
| FAB-100 | 21,06 s | 178 m/s |
| SAB-250-200, corpo tozzo | **20,95 s**, contro i 21,9 s veri | 181 m/s |

**Lettura.** Il tempo caratteristico distingue le forme solo per decimi di secondo, quindi da solo tara poco. La SAB-250-200 vuole
un Cd costante di circa **1,0** per arrivare a 21,9 s: con alette di 406–410 mm e corpo da illuminante è possibile, ma è un cattivo
punto di taratura per le FAB. Per tarare davvero servono le tabelle d'epoca, per esempio i regolamenti cecoslovacchi Let-24, già
citati per la SAB. Fino ad allora: le forme qui sopra, dichiarate STIMA.

### 6.3 Spolette

Abbinamenti spoletta–bomba da `JMU-FUZE` e `JMU-BOMB` [M]; la guida **non dà i ritardi**:
- AVU-E e AVU-ET, inerziali a impatto, di muso e di coda;
- AVT-E, a impatto;
- AV-1 e AV-2 D/U, istantanee o ritardate;
- APUV, APUV-1 e APUVM;
- VDV;
- AM-A e AM-B;
- AVPZ, a lungo ritardo e antirimozione;
- AV-527, a impatto: RBK-500, ZAB-500Sh e BetAB.

Il solo ritardo trovato per una spoletta d'uso generale è lo storico **0,3 s dell'APUV** degli anni '30–'40 `[ARM-FAB500]` [M].

**PROPOSTA DI GIOCO**: nella cabina due modi, **istantanea** e **ritardata**. Il ritardo vale 0,05–0,1 s (STIMA [B]) per le
generiche, 20–32 s (dato vero, §7) per le frenate in ritardo d'assalto. L'armamento a distanza è STIMA: tempo di caduta minimo
1–2 s, che dà la quota minima di sgancio con la quota di sicurezza dalle schegge (16 §2.7).

---

## 7. Frenate per bassa quota

| Voce | **FAB-500Sh** | **FAB-500ShN** | **FAB-500ShL** | **OFAB-250ShN** / **ShL** |
|---|---|---|---|---|
| Data | 1969 [M] | 1976, oppure fine anni '70 [B]; Bazalt: capitolo 1971–1980 [M] | **1986** [M] | anni '70 [M] |
| Ø × L (mm); impennaggi | 400 × 2388; 570 [M] | 450 × 2190; 570 [M] | 450 × 2220; 570 [M] | 325 × 1966 / 325 × 1991 [M] |
| Massa; esplosivo (kg) | 515; 226,6 (TGAF-5M) [M] | 513; 221 [M] | 515; 220–221 [M] | 268 (275 nel 21) / 266; 93 / 92 [M]/[B] |
| Paracadute | una calotta da 6 m², contenitore di 29 kg [M] | 6 m² [M] | 6 m² [M] | 3 m² [M] |
| Cd del paracadute (CALCOLO) | — | 0,62 (CdA 3,72 m², dalla discesa a 47 m/s) | come ShN | 0,71 (CdA 2,12 m², dalla discesa a 45 m/s) |
| Tempi | comando elettrico: paracadute a **1,0–1,4 s**, armamento a **3,6–4,0 s**, quota minima 85 m; meccanico: 1,0–1,8 s e 4,6–5,8 s, minima 110 m [M] | AVU-551: impatto istantaneo, oppure **ritardo d'assalto di 20–32 s**; se l'impatto fallisce, scoppia allo scadere [M] | modi: sopra il suolo col leader, a impatto, ritardo di 20–32 s; il leader esce **su un cavo di 5 m** dopo l'apertura del paracadute [M] | AVU-529; la ShL scoppia a 3–5 m (+20% d'efficacia) [M] |
| Discesa frenata | — | **47 m/s** [M] | come ShN | **45 m/s** [M] |
| Sgancio | 85–500 m, 770–1500 km/h; ottimale 150–200 m [M] | 30–1200 m, 770–1500 km/h; picchiata fino a 45° [M] | 30–1000 m, 550–1100 km/h [M] | 25–500 m, 530–1200 km/h [M] |

Fonti: `AW-FAB500SH`, `AW-OFAB250SHN`, `RUW-BOMBS`, `JMU-BOMB`, `BAZ-BOOK`.

**Quota di scoppio della ShL** (STIMA): il cavo è di 5 m, quindi la quota dipende dall'angolo d'impatto: circa 5·sin(angolo).
Con l'angolo di 52° del 17 §2.3 fa circa 4 m, dentro i 3–5 m del catalogo.

**Guasto vero, utile per il gioco** [M]. In Afghanistan i paracadute delle FAB-500Sh rimaste a lungo all'aperto erano
inaffidabili. Senza freno la spoletta scoppiava a 34 s, e la bomba rimbalzava sul terreno duro ed esplodeva a chilometri dal
bersaglio `[AW-FAB500SH]`. **PROPOSTA DI GIOCO**: una probabilità di mancata apertura che dipende dalla manutenzione, presa dal
seme. Senza paracadute la bomba cade 60 m dietro l'aereo, dentro le schegge (17 §2.3).

---

## 8. Antipista

| Voce | **BetAB-500** | **BetAB-500ShP** | Conf. |
|---|---|---|---|
| Data | n.d. | anni '70: Bazalt la mette fra le bombe «create e adottate» nel 1971–1980 | [M] |
| Massa | 477 kg | **380 kg** (Jane's tramite `VKS-BETAB`, en e ru.wikipedia) contro **424 kg** (Evstaf'ev tramite airwar; GlobalSecurity). Forse 424 con paracadute e razzo (STIMA) | [B] |
| Ø × L | 350 × 2200–2230 mm | 325 × 2500–2509 mm | [M] |
| Testata, esplosivo | 75,8 kg | testata 350 kg; 77 kg d'esplosivo | [A] / [M] |
| Attacchi | **250 mm** | **250 mm** | [M] `VKS-BETAB` |
| Penetrazione | 1 m di cemento armato sotto 3 m di terra | 550 mm di «corazza» (airwar, GS); il valore in calcestruzzo non è trovato | [M] / [B] |
| Effetto | — | cratere di 4,5 m in terreno medio; pavimentazione distrutta su 50 m² (airwar) contro 150 m² (Jane's) | [B] |
| Sgancio | 30–5000 m, 600–1000 km/h (600–1200 per en.wikipedia) | 170–1000 m, 700–1100 km/h (1150 per airwar) | [M] |
| Sequenza | caduta libera; da bassa quota rimbalza | paracadute; raddrizzamento fino a circa 60°; sgancio del paracadute; accensione del razzo; scoppio ritardato a contatto. **Tempi e spinta non trovati** | [B] / [M] |
| Spoletta | AV-527 | AV-527 (JMU); AVU-582 secondo una sola fonte | [M] / [B] |

**PROPOSTA DI GIOCO per la BetAB-500ShP**, perché il nodo 73 possa lavorare senza i dati veri. Tutti i numeri sono da tarare e non
sono storici:
- paracadute aperto a 0,5 s, raddrizzamento a 60° in 2–3 s;
- razzo acceso al raddrizzamento, con una spinta che porti l'impatto a 250–300 m/s;
- penetrazione con la legge di Young del 16 §2.9.
Ne segue un vincolo verificabile: da 170 m l'aereo deve essere lontano dallo scoppio, come per le frenate. Va scritto nel
manuale come ricostruzione.

---

## 9. Incendiarie e combustibile-aria

| Arma | Ø × L (mm) | Massa (kg) | Riempimento | Spoletta | Data | Conf. |
|---|---|---|---|---|---|---|
| ZAB-250-200 | 325 × 1500 | 202 | 60 kg | n.d. | **non trovata** | [M] / data — |
| ZAB-500Sh | 450 × 1500 o 1954 | 418,5–428 | 195 kg, con 9,1 kg di fosforo bianco | AV-527 | anni '70 (Bazalt) | [M] |
| ZAB-500V | 400 × 2490 | 378 | 116 kg di SPFM | n.d. | anni '70 (Bazalt) | [M] |
| FZAB-500 | 450 × 1540 | 478 | 238 kg: 12 kg d'esplosivo e 164 kg pirotecnici | n.d. | probabile (21) | [M] |
| ZB-500Sh | — × 2503 | 275 | 220 kg di SPFM; senza impennaggi né carica | accenditore PFK-ZB-500Sh con AVU-ETM o AVU-ET | anni '70 (Bazalt) | [M] |
| ZB-500ShM | 500 × 2500 | 317 | 260 kg | come la Sh | probabile | [M] |
| ZB-500GD | 500 × 2500 | 270–340 | 218–290 kg secondo la miscela | come la Sh | in servizio (`GS-BOMBS`) | [M] |
| **ODAB-500P** | 500 × 2280, apertura 0,5 m | 520 | circa **150 kg di ossido di etilene** [B] | paracadute di coda; dispersione all'urto (`RUW-BOMBS`) o a tempo (`AW-ODAB`): conflitto [B] | anni '70 (Bazalt) [M] | [M] |

Fonti: `RUW-BOMBS`, `AW-ZAB500`, `AW-ZB500`, `AW-FZAB500`, `AW-ODAB`, `JMU-BOMB`, `JMU-FUZE`, `BAZ-BOOK`.

**Che cosa manca e da dove si prende.** La **durata di combustione** non è stata trovata per nessuna: il fuoco lo dà il modello
a celle del 16 §2.10 e §5.9. Regola meteo vera: con neve o pioggia la ZAB-500 si usa solo a colpo diretto `[AW-ZAB500]` [M]. ODAB:
raggio efficace di 30 m su aerei in parcheggio e persone allo scoperto, 25 m in trincea; inutile contro i rifugi `[AW-ODAB]` [M].
Tempi di dispersione non trovati.

---

## 10. Cassette e dispensatore

**Parte fermata dal filtro di sicurezza** (§0): tempi della spoletta d'apertura (ATK-EB, ATK-EA) e area coperta dalle
sottomunizioni. Non sono stati cercati oltre, né qui né altrove. Il dossier 16 §2.8 ha già un'ellisse STIMA [B], 150–250 × 60–100 m da
300–500 m di quota: è una scelta del progetto anteriore a questa ricerca, e la decisione su che cosa usare spetta all'orchestratore
e all'utente.

| Arma | Contenuto | Massa; misure | Spoletta (solo abbinamento, `JMU-FUZE`) | Data | Conf. |
|---|---|---|---|---|---|
| RBK-250 PTAB-2,5M | 42 controcarro (circa 2,8 kg, Ø 68 mm) | circa 250 kg | ATK-EB | lavoro avviato nel 1949; in servizio [M] | [M] |
| RBK-250-275 AO-1SCh | 150 AO-1SCh, oppure 30 PTAB-2,5 | circa 275 kg | ATK-EB o ATK-EA; AM-A sulle bombette | in servizio | [M]/[B] |
| RBK-250 ZAB-2,5M | **48** incendiarie | 195 kg; 325 × 1492 mm | — | in servizio | [M] |
| **RBK-500 AO-2,5RT(M)** | 108 a frammentazione | 504 kg; 450 × 2500 mm | AV-527; ATK-EA per la RTM | anni '70 (Bazalt) | [M] |
| RBK-500 PTAB-1M | 268 controcarro, in tre strati anteriori da 80 e uno posteriore da 28 | 427 kg; 450 × 1954 mm | AV-527 | anni '70 (PTAB-1, Bazalt) | [M] |
| RBK-500 ShOAB-0,5 | 546–565 a sfere | 334–344 kg | — | anni '70 (ShOAB-0,5M, Bazalt) | [M] |
| RBK-500 ZAB-2,5SM | **297** incendiarie | 480 kg; 450 × 1954 mm | AV-527 | in servizio | [M] |

**Sottomunizioni.** Si hanno solo:
- **PTAB-1M**: 260 × 42 mm, 944 g, almeno 200 mm d'acciaio; spoletta piezoelettrica a impatto, autodistruzione a 20–40 s
  (fonte debole) [M]/[B];
- **PTAB-2,5M**: circa 2,8 kg, Ø 68 mm [M].

AO-1SCh, AO-2,5RT, ShOAB-0,5 e ZAB-2,5 restano senza dati: la scheda CAT-UXO carica i dati con JavaScript dietro registrazione, e la
ricerca si era fermata. Le cariche cave delle sottomunizioni sono anche nel blocco di A3 (registro del 07 §7).

**Blocchi BKF nel KMGU-2 e dispensatore in baia.** I dati del KMGU-2 sono gli stessi del 03 §3.5:
- 525 kg carico, 270 kg di solo carico;
- 30–1000 m di quota;
- rilascio a intervalli di 0,05, 0,2, 1,0 o 1,5 s;
- blocchi BKF con AO-2,5RT, PTM-1, PTAB-2,5KO o PTAB-1M `[AW-KMGU]` `[JMU-DISP]` [M];
- blocchi BKF PTM-1 negli anni '70 secondo Bazalt [M].
Il dispensatore interno resta una FINZIONE (21 §10.1).

---

## 11. Speciali

Nulla di nuovo rispetto al 21 §5.7:
- **SAB-250-200**: 201 kg; 325 × 1492–1500 mm; alette 406–410 mm; 7 fiaccole; tempo caratteristico 21,9 s [M];
- **FOTAB-100-80**: 80 kg; 1052 × 280 mm; alette 310 mm [M].
Spoletta e quota di scoppio non trovate per tutte e due.

---

## 12. Date: la tabella per la regola delle date vere

La regola del 5/11 (21 §10.1): ogni arma è disponibile solo dalla sua data di servizio; dove la data è nota solo come anno vale
l'anno; dove manca, si aspetta che la data si trovi.

| Arma | Data trovata | Conf. | Che cosa propongo (decide l'orchestratore) |
|---|---|---|---|
| R-13M | 3/1/1974 | [A] | dal 1974 |
| Kh-23 | 1974 | [A] | dal 1974; Kh-23M senza data: aspetta |
| KAB-500L | 1975 | [A] | dal 1975 |
| R-60M | 1977 o circa 1982 | [B] | in servizio nel 1983 in ogni caso |
| Kh-29L / Kh-29T | 1980 | [A] | dal 1980 |
| Kh-58 | 1980 (adozione); 1982 (fine delle prove congiunte) | [M] | dal 1980, come anno di adozione |
| Kh-27PS | 2/9/1980 | [A] | dal 2/9/1980 |
| R-24R / R-24T | 6/4/1981 | [A] | dal 6/4/1981 |
| Kh-25ML / MR / MP | 1981 (KTRV) contro 13/8/1989 (ordine n. 0209) | [B] | **conflitto**: le due date sono compatibili se il 1981 è la fine delle prove di Stato e il 1989 l'ordine formale. Con la serie dal 1982, propongo **dal 1982** |
| GSh-301 | 14/4/1984 | [M] | dal 14/4/1984 |
| R-73 | 22/6/1984 | [A] | dal 22/6/1984 |
| KAB-500Kr | 1984 | [A] | dal 1984 |
| R-27R / R-27T | produzione e reparti dal 1984; formale 1987 | [M] | il 21 ha già scelto il 1984; nel manuale va citata anche l'adozione del 1987 |
| FAB-500ShL | 1986 | [M] | dal 1986 |
| KAB-1500L / -F / -Pr | capacità operativa 1987 [B]; nell'armamento del Su-24M [M] | [B] | **da decidere**: dal 1987 seguendo l'unica data, oppure fuori finché manca |
| KAB-1500TK | non trovata | — | aspetta (e vedi §5.1 sul collegamento) |
| BetAB-500ShP, ZB-500Sh, ZAB-500Sh, ZAB-500V, RBK-500 AO-2,5RT, ShOAB-0,5M, PTAB-1, BKF PTM-1, ODAB-500 | capitolo 1971–1980 del libro di Bazalt | [M] | in servizio prima del 1983 |
| ZAB-250-200, BetAB-500, FAB generiche, RBK-250 | non trovata come anno; tutte molto anteriori | [M] | in servizio prima del 1983 |

---

## 13. Le baie del Prizrak

### 13.1 Misure, posizioni e carico massimo

| Baia | Misure utili (L × La × A) | Centro | Carico massimo | Natura |
|---|---|---|---|---|
| **B1, B2** (principali) | 5,0 × 1,6 × 0,95 m | x = 12,6 m dal muso, y = ±0,85 m | **1600 kg** ciascuna | 03 §8.2, 09 §5.3; STIMA [B] |
| **L1, L2** (laterali) | 3,1 × 0,6 × 0,6 m | x = 8,5 m, y = ±1,4 m | **200 kg** ciascuna | PROPOSTA DI GIOCO: basta per 2 R-60M con l'APU-60-2 (122 kg) o per 1 R-73 col trapezio |

Il baricentro di progetto, al 30% di c̄, è a **x = 12,23 m** (CALCOLO, 09 §5.3: bordo d'attacco di c̄ a 10,71 m, c̄ = 5,08 m).
Le baie principali sono 0,37 m dietro; le laterali 3,7 m davanti.

**Che cosa conta nei 1600 kg** (PROPOSTA). Le travi e gli eiettori fissi sono già nella massa a vuoto: 400 kg a x = 13,2 m
(09 §5.3). Nel carico vanno l'arma e gli adattatori propri della famiglia:
- l'adattatore per un missile da eiettore, sul modello dell'AKU-58 (185 kg) [M], qui **120 kg** (STIMA);
- la trave multipla per le bombe piccole, **60 kg** (STIMA).

### 13.2 Ingombro: quante armi per baia

Due armi affiancate con le alette **a X**, cioè ruotate di 45°, occupano in larghezza 2 × apertura × cos 45° (CALCOLO). È la
soluzione del 03 §8.2 per due R-27. L'altezza a X è uguale alla larghezza, e va sommata all'eiettore: l'AKU-58 è alto 220 mm.

| Arma | L (m) | Apertura (m), a croce / a X | Per baia | Massa in baia (kg) | Lanciatore | Note |
|---|---|---|---|---|---|---|
| KAB-500L, KAB-500Kr | 3,05 | 0,75 / 0,53 | **B: 2** | 1068 / 1040 | eiettore di bombe | |
| KAB-1500L, -TK | 4,6 / 4,5 | 1,30 ripiegabili | **B: 1** | 1560 / 1475 | eiettore di bombe | |
| Kh-25ML, MR, MP; Kh-27PS | 3,75–4,36 | 0,82 / 0,58 | **B: 2** | 600–640, più gli adattatori | trapezio a rotaia (FINZIONE) | rotaia APU-68 |
| Kh-23 | 3,59 | 0,79 / 0,56 | B: 2 | 578, più gli adattatori | trapezio a rotaia | emette |
| Kh-29L / Kh-29T | 3,9 | 1,10 / 0,78 | **B: 1** (2 a X stanno in larghezza, 1,56 m, ma non in altezza con l'eiettore: da verificare in CAD) | 660–680 + 120 | eiettore di missili | |
| Kh-58 | 4,8 | 1,17 fisse / 0,83 | **B: 1** | 650 + 120 | eiettore di missili | |
| R-27R | 4,08 | 0,97 / 0,69 | **B: 2** (1,37 m) | 506 + 240 | eiettore di missili | emette |
| R-27T, R-24R/T | 3,8–4,5 | 0,97–1,0 / 0,69–0,71 | B: 2, **solo con un trapezio a rotaia** (§4.3) | 470–508 | trapezio (FINZIONE) | |
| R-73 | 2,9 | 0,51 / 0,36 | **L: 1** | 105 + trapezio | trapezio con rotaia P-72 | |
| R-60M | 2,14 | 0,39 / 0,28 | **L: 2** (0,55 m a X) | 88 + 34 | trapezio con APU-60-2 | |
| R-13M | 2,84 | 0,63 / 0,45 | L: 1 (solo a X) | 88 | trapezio con APU-13MT e freon (FINZIONE) | |
| FAB-500 M-62, FAB-500T | 2,43 | circa 0,40 | **B: 3** | 1431–1500 | eiettore di bombe, attacchi 500 mm | |
| FAB-500 M-54 | 1,79 | 0,45 | B: 3 | 1584 | idem | |
| FAB-250 M-62 / M-54 | 1,92 / 1,80 | 0,30–0,33 | **B: 6** (2 in lunghezza × 3) | 1362 / 1608, cioè oltre il limite: **B: 5** per l'M-54 | trave multipla (FINZIONE) | |
| OFAB-100-120 | 1,30 | 0,27 | B: 12 (3 × 4) | 1596 | trave multipla | |
| FAB-1500 M-54 | 2,77–3,0 | 0,58–0,63 | **B: 1** | 1550 | eiettore di bombe | |
| Frenate da 500 kg | 2,19–2,39 | 0,57 | B: 3 | 1539–1545 | eiettore di bombe | |
| BetAB-500, 500ShP | 2,2 / 2,5 | 0,35 / 0,33 | B: 3 / 4 | 1431 / 1520–1696, quindi **3** per la ShP se pesa 424 kg | attacchi 250 mm | |
| RBK-500, ZAB-500, ODAB-500P | 1,5–2,5 | 0,45–0,5 | B: 3 | fino a 1560 | eiettore di bombe | |
| RBK-250, ZAB-250-200 | 1,49–1,5 | 0,33 | B: 6 | 1170–1650, quindi 5 se oltre | trave multipla | |
| ZB-500 (tutte) | 2,5 | 0,50 | B: 3 | 825–1030 | eiettore di bombe | senza impennaggi |
| SAB-250-200, FOTAB-100-80 | 1,5 / 1,05 | 0,41 / 0,31 | B: 4 / 8 | 804 / 640 | trave multipla | |

I numeri vengono da massa e ingombro (CALCOLO); restano un tetto da verificare in CAD, come nel 21 §0.

### 13.3 Punti d'attacco

Fatti: la BetAB ha attacchi a 250 mm [M]; le travi sovietiche dei caccia (БДЗ-УМК sul MiG-29, con serrature ДЗ-УМ) sono **a
gravità**: la serratura libera la bomba, che cade da sola `[RUWIKI-BD]` `[AW-MIG29]` [M]. Serrature note: ДЗ-УМ, ДЗ-57ДА, ДЗУ-1А
[M]. Masse e carichi delle БДЗ non trovati.

**PROPOSTA DI GIOCO.** Ogni baia principale ha una trave longitudinale con le prese a 250 e 500 mm e tre posizioni: due affiancate
per le armi da 500 kg, una centrale per quelle pesanti. Quella centrale è a x = 12,6 m; le affiancate stanno a ±0,4 m dall'asse
della baia. Le bombe piccole vanno su una trave multipla amovibile, il dispensatore BKF su un telaio proprio. Tutto è FINZIONE,
sul modello delle travi del Su-24 (BD3-U, BD4-U, MBD3-U6-68).

### 13.4 Eiettori e trapezi

| Oggetto | Dato vero di riferimento | Per il Prizrak (STIMA [B]) |
|---|---|---|
| **Eiettore di bombe** «BD-P» (FINZIONE: nessuna trave sovietica di caccia espelleva) | BRU-46/47: due cartucce, corsa 102 mm; 4,4–4,9 m/s a 227 kg, 3,1–4,5 m/s a 454 kg, oltre 3,4 m/s a 907 kg `[L3H-SS]` [M]. BRU-67/68 dell'F-35: pneumatico, 6,1 m/s a 227 kg `[L3H-CAT]` [M] | a cartucce, come era corrente nel 1985; corsa 0,1 m; **3,5–4,5 m/s** a 500–700 kg, **2,5–3,5 m/s** a 1500 kg; corsa in 0,06–0,1 s; beccheggio a picchiare 0,3–0,5 rad/s; 40–80 kg; un numero finito di cartucce, ricaricate a terra |
| **Eiettore di missili** (AKU adattato) | AKU-58AE: separazione fino a 5 m/s, beccheggio da 0 a −2°, fino a −70°/s, circa 400 mm d'accompagnamento [B], pneumatico a 150–250 kgf/cm² [M]; massa 185–186 kg [A]. LAU-142 AVEL: 7,6–8,2 m/s, 40 g, corsa 229 mm, meno di 0,1 s [A]/[M]. LAU-147: 7,6 m/s, 37 g, beccheggio fino a 1 rad/s [M] | **5–7 m/s**; corsa 0,2–0,4 m in 0,1–0,16 s; accensione **0,2–0,5 s** dopo, quando il missile libera la spina (Kh-29) o a 2–3 m sotto l'aereo |
| **Trapezio a rotaia** (laterali e rotaie in baia principale) | F-22 LAU-141/A, F-117: esistono, tempi non pubblici [M] | uscita in 0,5–0,8 s (17 §1.2); il motore si accende sulla rotaia fuori dal flusso |

**Distacco di 1,5 m dalla baia** con le velocità vere delle bombe (CALCOLO, formula del 17 §1.4):

| v0 | n = 0,5 | n = 1 | n = 2 |
|---|---|---|---|
| 3 m/s | 0,38 s | 0,33 s | 0,27 s |
| 4 m/s | 0,31 s | 0,28 s | 0,24 s |

Dura 0,3–0,4 s invece di 0,2. **Nel motore di oggi** `EIETTORE_M_S = 6.0` per la KAB-500L (`app/volo_prova.hpp`). Portarlo a 4 m/s
cambia l'impronta del pilota di prova e la finestra misurata di `kab500l.toml`. PROPOSTA: il valore vero solo dietro una regola di
`RegoleVolo`, nel nodo 75, con la finestra rimisurata.

### 13.5 Porte e tempi

| Voce | Dato | Conf. |
|---|---|---|
| F-22 | due porte composite che si ripiegano, idraulica a 28 MPa; ciclo intero (apertura, espulsione, accensione, chiusura) circa **3 s** | [M] / [B] i 3 s |
| F-35 | porte aperte, sgancio, porte chiuse in meno di 2 s; porte apribili fino a 550 kt o M 1,2 | [B] |
| F-117 | «al massimo un secondo» contro «pochi secondi» | [B] conflitto |
| Tu-22M3 | con il Kh-22 semi-incassato si aprono solo le porte anteriori e posteriori | [M] |
| **Prizrak, nel motore** | **2,5 s per aprire e 2,5 s per chiudere** (`BAIE_S`); nello sgancio automatico la chiusura parte 1 s dopo lo sgancio (manuale 9.2) | dato del motore |

**Lettura.** Il motore è più lento dei riferimenti occidentali, ed è coerente con l'idraulica sovietica del 1985. Ma dal primo istante
d'apertura all'ultimo di chiusura una bomba tiene la baia aperta circa **6 s** (2,5 + 1 + 2,5), non i 2,5 s in tutto del 17 §1.2.
PROPOSTA: tenere i 2,5 s, che sono contratto della slice e già nel manuale. Le laterali e i trapezi siano invece **più rapidi**,
sul modello del 17 §1.2: porta 0,5–1,0 s e trapezio 0,5–0,8 s, quindi circa 3 s di porta aperta per un R-73 (PROPOSTA). Un R-27T o
una Kh-25 sul trapezio in baia principale costano invece **2,5 s d'apertura, 1 s d'uscita del trapezio, l'aggancio, poi rientro e
chiusura: 7–8 s** (STIMA). È il prezzo di una rotaia in una baia.

**Limiti di sgancio**: restano quelli del 17 §1.5 e del 09 §2.5, cioè +0,5/+4 g, ≤ 30° d'inclinazione, q ≤ 50 kPa, M ≤ 1,2. Il
limite delle porte dell'F-35, M 1,2, li conferma come ordine di grandezza [B]. Nessun limite pubblicato per F-111 e F-117.

### 13.6 Baricentro e momenti allo sgancio

CALCOLO a metà carburante (21 650 kg) salvo dove detto; script `scratchpad/script/baie.py`.

| Sgancio | Δx del baricentro | Δy | Momento di rollio se resta l'altra baia carica |
|---|---|---|---|
| 1 KAB-500L da B1 | −0,9 cm (−0,18% di c̄) | 2,1 cm | 4,4 kN·m |
| 1 KAB-1500L da B1 | −2,8 cm (−0,56%) | 6,6 cm | 13,0 kN·m |
| 1 R-73 da L1 | **+1,8 cm (+0,36%)**: le laterali sono davanti | 0,7 cm | 1,4 kN·m |
| 2 R-60M da L1 | +1,6 cm (+0,31%) | 0,6 cm | — |

Un'arma sola da una baia lascia un momento di rollio che il SAU compensa (09 §5.5). Il Su-25T sgancia dalle stazioni esterne
**sempre a coppie simmetriche** per lo stesso motivo `[DCS-FC3RU]` [B]. PROPOSTA: nel modo ВСЕ (tutte) le due baie principali
sganciano a 0,25 s l'una dall'altra (17 §1.5).

### 13.7 Serbatoio di baia

Valgono la regola e i numeri del 21 §10.2: 1600 kg col guscio, circa 1450 kg di carburante, 1835 l a 0,79 kg/l; montato a terra,
non si sgancia, non chiede di aprire le porte. Si aggiungono:
- **precedenti veri**:
  - serbatoio nella baia del **FB-111A**: 585 galloni, circa 2214 l e 1750–1770 kg, quasi la taglia del Prizrak [B];
  - B-1B: un serbatoio per baia da 2975 galloni, circa 11 260 l [M];
  - Tu-16: serbatoi amovibili in baia [M];
  - Tu-22M3: nessuno [M];
- **guscio**: 150 kg sono il 9% della massa; la massa a vuoto di un serbatoio vero non è stata trovata (STIMA [B]);
- **sbilanciamento corretto**: con le baie a y = ±0,85 m, un solo serbatoio pieno al decollo (27,7 t) sposta il baricentro di
  **5,5 cm** di lato e dà **13,3 kN·m** di rollio. Il 21 diceva circa 4 cm, con le baie a ±0,75 m. Longitudinalmente sposta il
  baricentro di circa −2,4 cm (−0,47% di c̄) (CALCOLO).

---

## 14. Comandi d'arma nelle cabine sovietiche

### 14.1 Che cosa si sa

Non si è trovato in rete un manuale di volo (РЛЭ) vero di nessuno di questi aerei. Le fonti sono airwar.ru e ru.wikipedia [M], e
i manuali dei moduli di DCS [B], che riprendono le legende sovietiche. Per Su-24M, MiG-27, MiG-23ML e Su-17M4 non si è trovato
nulla di consultabile.

| Comando (nome russo) | Funzione | Dove documentato | Conf. |
|---|---|---|---|
| **СУВ / СУО** | sistema di controllo dell'armamento: presenza, preparazione, lancio | `[RUWIKI-AV]` | [M] |
| **Главный выключатель** (generale), sotto coperchio | collega i comandi di fuoco ai circuiti d'arma. Sul MiG-21bis ce n'è uno per i missili; sul MiG-29 è sul pannello ПСР-31 | `[DCS-21RU]`, `[DCS-29A]` | [B] |
| Alimentazioni: «пилоны 1-2 / 3-4», «ГШ-23» (MiG-21); «ОРУЖИЕ», «СУВ» (MiG-29) | alimentano stazioni, cannone e sistema; il cannone si alimenta 1–2 minuti prima | `[DCS-21RU]`, `[DCS-29A]` | [B] |
| **Взрыв / невзрыв** | lo stato della catena di sicurezza della spoletta allo sgancio: armata o no | `[RUWIKI-AV]` | [M] |
| **Аварийный сброс** sotto coperchio rosso | sgancio d'emergenza per alleggerire l'aereo; per definizione **«на невзрыв»**. Sul MiG-29 un interruttore «ВЗРЫВ–НЕВЗРЫВ» sceglie per il getto, e il getto delle bombe ha un pulsante sotto coperchio | `[RUWIKI-AV]`, `[DCS-29A]` | [M] / [B] |
| **Тактический сброс** | **conflitto**: sul MiG-21bis di DCS è l'interruttore che arma le bombe; altrove indica lo sgancio dei carichi per necessità tattica | `[DCS-21RU]`, `[CHUCK-21]` | [B] |
| **Залп / серия / по одной** | tutte insieme, in serie con intervallo, una sola. Sul MiG-29 «ВСЕ – ПО ОДНОЙ»; sul Su-25T ЗАЛП – 0,1/0,2/0,3/0,4 s – СЕРИЯ КМГУ-МБД e ПО 1/2/4/ВСЕ; sullo Yak-38 serie a **150 ms** | `[DCS-29A]`, `[DCS-FC3RU]`, `[RUWIKI-YAK38]` | [B] / [M] |
| **Боевая кнопка (БК)** | sul MiG-29 due pulsanti di fuoco sulla cloche, uno per il cannone e uno per missili e bombe | `[AW-MIG29]` | [M] |
| Posizione intermedia | il grilletto ha un primo scatto: sul MiG-29 il cannone in posizione intermedia attiva il modo cannone; sul MiG-21 la «перекидная гашетка» ha tre stati: bloccato, pronto, fuoco | `[DCS-29A]`, `[DCS-21RU]` | [B] |
| «Пуск» tenuto premuto | i missili partono dopo 1–2 s, le bombe subito (MiG-21) | `[DCS-21RU]` | [B] |
| **Modi del cannone** | automatico 3/4, «отсечка» a 25 colpi, «учебный» a 7; ≥ 3 s fra le raffiche (MiG-29) | `[AW-MIG29]` | [M] |
| Lampade delle stazioni | **gialle** = arma presente (si spengono allo sgancio); **verdi** = scelta e pronta (Su-25); tipo Б, УР, НРС, ВПУ | `[DCS-FC3RU]` | [B] |
| Munizioni del cannone | in quarti: К (pieno), 1/2, 1/4, «зебра» (finito) (Su-25) | `[DCS-FC3RU]` | [B] |
| **ИЛС** e **ПР** | sull'HUD il tipo d'arma, i simboli di presenza per stazione, la prontezza o l'aggancio del cercatore; «ПР» = пуск разрешён (lancio consentito) | `[DCS-29A]`, `[DCS-FC3RU]` | [B] |
| **Чека** e blocco a terra | spine di sicurezza tolte a terra; l'interruttore del carrello compresso blocca tutti i circuiti d'arma a terra | `[RUWIKI-AV]` | [M] |

### 14.2 Proposta per il Prizrak (PROPOSTA DI GIOCO)

La cabina ha già, nel piano basso del pannello F7 (`docs/03_telaio_cockpit.md`):
- l'armamento inserito sotto coperchio;
- il selettore delle stazioni;
- il modo delle baie, con AUT e APR;
- il getto d'emergenza a strisce;
- il grilletto e l'aggancio a due scatti sulla cloche.

I nomi e le logiche sovietiche vi si appoggiano senza strumenti nuovi, tranne due interruttori:

| Strumento del Prizrak | Modello sovietico | Logica proposta |
|---|---|---|
| Armamento inserito, sotto coperchio | Главный выключатель | senza, nessuno sgancio armato né lancio; bloccato col carrello compresso |
| Selettore delle stazioni: B1, B2, L1, L2, ВСЕ | stazioni del MiG-29; ПО 1/2/ВСЕ del Su-25T | sceglie la baia; ВСЕ sgancia le due principali in coppia a 0,25 s (§13.6) |
| **Nuovo**: modo di sgancio ОДИН. – СЕРИЯ – ЗАЛП, con l'intervallo | Su-25T, Yak-38 | serie a 0,15 s (dato dello Yak-38) per le bombe libere di una baia |
| **Nuovo**: ВЗРЫВ – НЕВЗРЫВ | MiG-29 | sceglie se le bombe partono armate; sullo sgancio tattico, non sul getto |
| Getto d'emergenza, a strisce | Аварийный сброс | sempre **«на невзрыв»**: le porte si aprono, partono le armi delle baie in sequenza, le porte si chiudono. Il serbatoio di baia resta, perché non si sgancia (21 §10.2) |
| Grilletto a due scatti | БК e posizione intermedia | primo scatto: prova, cioè il cercatore asservito e la simulazione dello sgancio; secondo: fuoco. Con l'arma scelta cambia il bersaglio del grilletto |
| **Nuovo sulla pagina ARMA**: modo del cannone АВТ – ОТСЕЧКА – УЧЕБ. | MiG-29 | i tre modi veri del §3.3 |
| Pagina ARMA (MFD destro) | ИЛС del MiG-29 e pannello СУВ del Su-25 | per ogni stazione il simbolo di presenza (giallo) e di prontezza (verde); il tipo d'arma; la spoletta (МГН per l'istantanea, ЗАМ per la ritardata); la serie e l'intervallo; i colpi del cannone in quarti e in numero; l'aggancio del cercatore; ПР quando lo sgancio è consentito |

**Da non usare** finché non si chiude il conflitto del §14.1: l'interruttore «тактический сброс».

**Da ricordare per il nodo 75**: ogni comando nuovo va nel manuale, nell'appendice A, nella mascherina e nella scheda dei comandi
delle opzioni, nello stesso lavoro.

---

## 15. Pronto per il motore / manca

«Pronto» vuol dire: c'è abbastanza per scrivere un file `data/armi` con le STIME dichiarate. Non vuol dire che il dato sia vero.

| Famiglia | Pronto | Manca | Bloccato |
|---|---|---|---|
| **Cannone GSh-301** | massa, cadenza, V0 (proposta), cartucce con cariche e spolette, Cd del proietto (STIMA tarata), penetrazione del BT (dal terrestre), modi del sistema di tiro del MiG-29 | salita alla cadenza; penetrazione del BR; un modello termico vero | — |
| **R-60M, R-73** | masse, misure, cercatore (angoli, inseguimento), carichi, portate, testata, spoletta; R-60M autodistruzione | curve di spinta (solo STIMA); Cd (STIMA comune); volo guidato e autodistruzione dell'R-73; masse di P-72 | — |
| **R-27R, R-24R/T, R-27T, R-13M** | masse, misure, guida, portate, testate, volo guidato | spinta, Cd, carico massimo del missile, raggio delle spolette; R-13M quasi tutto il motore; corsa e velocità dell'AKU-470 | — |
| **KAB-500L, KAB-500Kr** | masse, misure, testata (Kr con esplosivo), cercatore della Kr, aggancio, limiti di sgancio, CEP | esplosivo della L; spolette; campo del 27N; autonomia | — |
| **KAB-1500L, TK** | masse, misure, testata | esplosivo, spoletta, data; per la TK il collegamento interno | — |
| **Kh-25M, Kh-27PS** | masse, misure, motore (impulso e propellente), testate, cercatori, profili, volo guidato | Cd; ritardo della guida; durata della memoria della 2VP; portata vera della MP | — |
| **Kh-23** | quasi tutto, con l'impulso | durata del motore; raggio della ROV-19L; data della 23M | — |
| **Kh-29L/T** | motore, testata, spoletta (modi), cercatori, profili, batteria | valore del ritardo della KVU-63; Cd | — |
| **Kh-58** | motore a due fasi, cercatore, memoria, testata, spoletta, portate, batteria | Cd; carico massimo | — |
| **Bombe d'uso generale** | masse, misure, esplosivo; forme Cd (STIMA) | tempo caratteristico vero per bomba; interassi; ritardi delle spolette | — |
| **Frenate** | masse, misure, esplosivo, paracadute (area, Cd calcolato), tempi d'apertura e d'armamento, discesa, ritardi d'assalto | angolo d'impatto, salvo il CALCOLO del 17 | — |
| **Antipista** | BetAB-500 completa; ShP masse e testata | tempi, spinta e velocità della ShP (c'è solo una PROPOSTA DI GIOCO) | — |
| **Incendiarie, ODAB** | masse, misure, riempimenti, spolette (abbinamenti), date di Bazalt | durata di combustione; tempi della ODAB; data della ZAB-250-200 | — |
| **Cassette RBK** | masse, misure, numero di sottomunizioni; PTAB-1M e PTAB-2,5M | dati delle altre sottomunizioni | **tempi della spoletta d'apertura e area coperta** |
| **Dispensatore BKF** | intervalli del KMGU, contenuto dei blocchi | misure del blocco (STIMA del 21) | — |
| **Speciali** | SAB-250-200, FOTAB-100-80 | spoletta e quota di scoppio | — |
| **Baie** | misure, posizioni, carico, ingombri, baricentro, momenti, tempi delle porte (dal motore) | verifica in CAD; limiti di sgancio veri | — |
| **Eiettori e trapezi** | riferimenti occidentali, AKU-58AE; STIME del Prizrak | corsa e velocità di AKU-470 e AKU-58 del 1980 | — |
| **Serbatoio di baia** | tutto il 21 §10.2, più i precedenti e lo sbilanciamento corretto | massa del guscio di un serbatoio vero | — |
| **Comandi in cabina** | glossario, logiche, proposta per F7 e pagina ARMA | un РЛЭ vero; Su-24M, MiG-27, MiG-23ML, Su-17M4; «тактический сброс» | — |

**Decisioni che servono prima dei nodi 75 e 77** (sono dell'orchestratore e dell'utente, non di questo dossier):
1. R-27T e R-24 in baia: trapezio a rotaia inventato, oppure fuori dal lotto (§4.3).
2. KAB-1500TK: fuori, oppure con un collegamento interno dichiarato (§5.1).
3. Date di Kh-25M e KAB-1500 (§12).
4. Eiettore delle bombe a 3,5–4,5 m/s dietro una regola, rimisurando la finestra della KAB-500L (§13.4).
5. TNT equivalente della KAB-500L: si tiene 159 kg fino al nodo 74 (§5.6).
6. Cassette: il blocco del filtro lascia senza dati la spoletta d'apertura. Che cosa usare va deciso dall'utente (§10).
7. Modi del cannone del MiG-29 accanto alla scelta del 6/11 (§3.3).

---

## 16. Fonti

Ogni ricerca ha il suo file di lavoro, con le tabelle per voce, le fonti lette e i file scaricati. I file sono nello scratchpad di
questa sessione, cartella `ricerca_A1/`:
- `aa_cannone.md`: cannone e aria-aria;
- `aria_terra_guidate.md`: guidate aria-terra;
- `bombe_cassette.md`: bombe e cassette;
- `baie_cabina.md`: baie, eiettori e cabina.

I file scaricati sono uno per cartella sotto `download_aa/`, `download_at/`, `download_bombe/` e `download_baie/` dello stesso
scratchpad. **Nessuno è stato eseguito**: sono stati letti solo con iconv, sed, grep e pdftotext, e con script del compilatore fuori
da quelle cartelle. Lo scratchpad è temporaneo: chi vuole tenere le copie le deve spostare.

### 16.1 Aria-aria e cannone (lette l'8/11/2026)

- airwar.ru: `[AW-GSH301]` http://www.airwar.ru/weapon/guns/gsh301.html · `[AW-R60]` http://www.airwar.ru/weapon/avv/r60.html ·
  `[AW-R60M]` …/avv/r60m.html · `[AW-R73]` …/avv/r73.html · `[AW-R27]` …/avv/r27.html · `[AW-K24]` …/avv/k24.html ·
  `[AW-K13M]` …/avv/k13m.html
- missilery.info: `[MIS-R27]` https://en.missilery.info/node/1107 · `[MIS-R60]` https://missilery.info/missile/r60 ·
  `[MIS-R73]` https://missilery.info/missile/r73 · `[MIS-R24]` https://missilery.info/missile/r24
- Wikipedia: `[RUW-GSH301]` `[RUW-R60]` `[RUW-R73]` `[RUW-R27]` (dossier 03 e 21); `[RUW-K13]` https://ru.wikipedia.org/wiki/К-13_(авиационная_ракета) ·
  `[ENW-GSH301]` `[ENW-R60]` `[ENW-R73]` `[ENW-R27]` (dossier 03 e 21); `[ENW-R24]` https://en.wikipedia.org/wiki/R-23_(missile) ·
  `[ENW-K13]` https://en.wikipedia.org/wiki/K-13_(missile)
- Munizioni: `[RA-30]` C. Koll, *Soviet Cannon*, tramite http://russianammo.org/Russian_Ammunition_Page_30mm.html (copia di
  web.archive.org) · `[TG-30]` https://thesovietarmourblog.blogspot.com/p/30x165mm-cartridges.html · `[YU-30HE]` `[YU-30AP]` (21 §12)
- Altre: `[AC-GSH301]` https://www.armedconflicts.com/-t10865 · `[AC-R60]` https://www.armedconflicts.com/topic/view/10758 ·
  `[AC-R27]` https://www.armedconflicts.com/-t10760 · `[IMG-150]` https://web.archive.org/web/20230508054303/https://i.imgur.com/qtgqb2R.jpg
  (diapositiva amatoriale, [B]) · `[BMS]` https://forum.falcon-bms.com/post/38998 (forum di simulatore, [B])

### 16.2 Guidate aria-terra

- airwar.ru: `[AW-X25ML]` `[AW-X25MR]` `[AW-X25MP]` `[AW-X29L]` `[AW-X29T]` `[AW-X58]` `[AW-KAB500KR]` `[AW-KAB1500]`
  `[AW-KAB1500LF]` `[AW-KAB1500LPR]` (URL nel 03 §10); `[AW-X23]` `[AW-X27]` (21 §12)
- missilery.info: `[MIS-X25ML]` https://missilery.info/missile/x25ml · `[MIS-X25MR]` …/x25mr · `[MIS-X25MP]` …/x25mp ·
  `[MIS-X23]` …/x23 · `[MIS-X29L]` …/x29l · `[MIS-X29T]` …/x29t · `[MIS-X58U]` …/x58u (mescola Kh-58 e Kh-58U)
- `[KTRV-IST]` storia aziendale di KTRV, http://web.archive.org/web/2011id_/http://www.ktrv.ru/docs/history.doc
- `[APA]` C. Kopp, https://www.ausairpower.net/APA-Rus-GBU.html
- `[AB-KAB500L]` https://www.airbase.ru/alpha/rus/k/kab/500/l/ (dal CD «Оружие России» del 1999)
- `[SHIR]` Širokorad, *История авиационного вооружения* (1999), tramite http://www.aveaprom.ru/oruzie-bomb-kab.php
- `[redstar]` https://www.redstar.gr/ru/letatelnye-aparaty-rossii/oruzhie/aviabomby/kab-500l-korrektiruemaa-aviacionnaa-bomba-s-poluaktivnoj-lazernoj-sistemoj-navedenia.html ([B])
- `[SA-AKU58]` https://sovetarmy.forum2x2.ru/t547-topic (forum, [B]) · `[SF-AKU]` https://studfile.net/preview/10168005/page:12/ e
  page:14 (manuale didattico, AKU-58AE)
- `[NTC-APU]` https://web.archive.org/web/20161110043736/http://ntc-interprom.ru/p1971881-aviatsionnye-puskovye-ustrojstva.html
- Wikipedia: `[RUW-X25]` `[RUW-X29]` `[RUW-X58]` `[RUW-KAB1500]` `[RUW-SU24]` `[ENW-KAB500L]` `[ENW-KAB500KR]` `[ENW-KAB1500L]`
  `[ENW-KH58]` (03 §10); `[RUW-X23]` https://ru.wikipedia.org/wiki/Х-23 · `[RUW-KAB500]` https://ru.wikipedia.org/wiki/КАБ-500 ·
  `[ENW-KH25]` https://en.wikipedia.org/wiki/Kh-25 · `[ENW-KH29]` https://en.wikipedia.org/wiki/Kh-29 ·
  `[ENW-KH23]` https://en.wikipedia.org/wiki/Kh-23_Grom

### 16.3 Bombe e cassette

- `[AW-FAB500SH]` http://www.airwar.ru/weapon/ab/fab-500sh.html · `[AW-BETAB500SHP]` `[AW-ODAB]` `[AW-KMGU]` (03 §10)
- `[RUW-BOMBS]` https://ru.wikipedia.org/wiki/Авиационные_бомбы_(Россия) · `[RUW-THETA]` https://ru.wikipedia.org/wiki/Характеристическое_время_(баллистика) ·
  `[RUW-AB]` https://ru.wikipedia.org/wiki/Авиационная_бомба
- `[JMU-BOMB]` https://www.jmu.edu/cisr/research/afghanistan-oig/01-bomb.pdf · `[JMU-DISP]` …/02-dispenser.pdf ·
  `[JMU-FUZE]` …/04-fuze.pdf
- `[VKS-BETAB]` V. V. Fadeev, O. A. Zamolotskich, «Sravnitel'nyj analiz betonobojnych aviacionnych boepripasov», *Vozdušno-kosmičeskie
  sily. Teorija i praktika*, n. 1, 2017: https://cyberleninka.ru/article/n/sravnitelnyy-analiz-betonoboynyh-aviatsionnyh-boepripasov/pdf
- `[BAZ-BOOK]` *Mastjažart – GSKB-47 – FGUP «GNPP "Bazal't"»*, Mosca 2011: http://www.ethnica-studio.ru/book/bazalt/Book-bazalt/content.htm
- `[GS-RBK500]` https://www.globalsecurity.org/military/world/russia/rbk-500.htm · `[GS-BETAB]` (03 §10, letta per intero)
- `[ARM-FAB500]` https://armedman.ru/bombardirovochnoe-i-raketnoe-oruzhie/500-kg-fugasnye-aviabomby-fab-500.html
- `[VALKA-FAB]` https://www.valka.cz/1181-FAB · vistat.org (BetAB-500ShP, [B]) · ARES (PTAB-1M) e inertproducts.com, solo tramite estratto

### 16.4 Baie, eiettori, cabina

- `[L3H-SS]` https://www.l3harris.com/sites/default/files/2026-09/l3harris-ae-sell-sheet-bru-46-a-bru-47-a.pdf
- `[L3H-CAT]` https://www.l3harris.com/sites/default/files/2026-01/l3harris-release-systems-product-catalog-ms-ae.pdf
- `[MARVIN-MAU12]` https://marvineng.com/wp-content/uploads/sites/5/2026/04/20250221-MAU-12-copy.pdf
- `[PMT-F22]` https://www.powermotiontech.com/applications/aerospace/article/21883505/hydraulics-efficiently-operate-weapon-bay-doors-on-f-22-raptor ·
  `[DID-AVEL]` https://www.defenseindustrydaily.com/?p=1848 (estratto)
- `[AW-MIG29]` http://www.airwar.ru/enc/fighter/mig29.html
- `[RUWIKI-AV]` https://ru.wikipedia.org/wiki/Авиационное_вооружение · `[RUWIKI-BD]` https://ru.wikipedia.org/wiki/Бомбодержатель ·
  `[RUWIKI-YAK38]` https://ru.wikipedia.org/wiki/Як-38 · `[RUWIKI-TU16]` https://ru.wikipedia.org/wiki/Ту-16 ·
  `[RUWIKI-TU22M]` https://ru.wikipedia.org/wiki/Ту-22М
- `[FAS-TU16]` https://nuke.fas.org/guide/russia/bomber/tu-16.htm · `[WP-B1]` https://en.wikipedia.org/wiki/Rockwell_B-1_Lancer
- `[AI-2011]` https://aviadejavu.ru/Site/Arts/Art63128.htm · `[GUR-UVKU]` https://war-sanctions.gur.gov.ua/en/components/part/5351 ·
  `[16VA-SU17]` https://16va.be/3.3_appui_tactique_part8_eng.html
- Fonti di gioco, [B]: `[DCS-29A]` https://www.digitalcombatsimulator.com/upload/iblock/aa2/ulzl67k42kj99ushy9m29hlvmtk0y2tg/DCS%20MiG-29A%20Early%20Access%20Manual%20EN.pdf ·
  `[DCS-21RU]` https://www.digitalcombatsimulator.com/upload/iblock/8a3/6o8xp14vqfyna8eos7jn6g5vynfopr3f/DCS%20MiG-21bis%20RU.pdf ·
  `[DCS-FC3RU]` https://Digitalcombatsimulator.com/upload/iblock/a43/j2ginc540ntqmnp9v2x1456wy2kjdzai/DCS%20FC3%20Flight%20Manual%20RU.pdf ·
  `[DCS-SU25]` https://www.digitalcombatsimulator.com/upload/iblock/f76/Su-25%20Flight%20Manual%20EN.pdf ·
  `[CHUCK-21]` https://assets.chucksguides.com/pdf/DCS%20MiG-21bis%20Guide.pdf
- Solo da estratti di ricerca, [B]: forum War Thunder e DCS sull'AKU-470; forum e stampa sull'UVKU-50; F-117, F-35 e F-111 su forum
  e pagine divulgative (elenco nel file di lavoro).

### 16.5 Da cercare dopo

- Regolamenti cecoslovacchi e della NVA (serie Let-24) per i tempi caratteristici e le spolette.
- Un РЛЭ di MiG-23ML, MiG-29 o Su-17M4 nelle raccolte dei musei dell'Europa orientale.
- Le riviste «Авиация и космонавтика», «Крылья Родины» e «Авиация и время» su archive.org.
- Il PDF di Euler sul lancio della R-33 dalla catapulta (euler.ru, timeout): potrebbe avere corsa e velocità dell'AKU-410.
- Markovskij e Perov (2005) e Koll (2009) in copia.
