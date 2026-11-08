# 30 — Armi e dottrina d'ingaggio della NATO nel teatro centrale, 1986 (dossier per «Prizrak»)

> Ambito: per ogni reparto NATO del settore di Fulda e dintorni nel 1986, le armi con le date, i loro dati nel formato
> di `data/armi/FORMATO.md`, i sensi e i tempi di reazione del reparto, le regole d'ingaggio per livello di tensione con
> la catena che ordina il fuoco, le scorte e la ricarica. Serve al nodo 78 (armi e IA delle unità NATO), che sostituisce
> il missile astratto dei caccia, e in parte ai nodi 73, 74 e 79. Compilato l'8/11/2026 dalla sottosessione A2
> (`docs/07_progetto_armi_e_balistica.md` §6). Non ripete i dossier 04 (radar, SAM e organizzazione), 11 (aerei), 12
> (mezzi di terra) e 23 (traffico, QRA, casi): li completa e, dove serve, li corregge (§1.2).
>
> **Livello di dettaglio:** quello di un simulatore di gioco (07 §2). I dati sono storici e pubblici; ciò che manca è
> STIMA o PROPOSTA DI GIOCO, scritto accanto al valore. Niente procedure operative reali: le regole d'ingaggio stanno al
> livello dei principi pubblicati nei manuali declassificati.
>
> **Un pezzo fermato da un filtro di sicurezza.** Durante la raccolta, una ricerca sul **motore e sulla testata del
> Rapier Mk 1** è stata bloccata da un filtro. Come chiede il 07 §2, non è stata riformulata né spostata: la scheda del
> Rapier (§5.6) ha solo i dati che c'erano già nel dossier 04 e quelli trovati prima del blocco. **Da riferire
> all'utente.** Il Rapier, peraltro, nel settore di Fulda non c'era (difende le basi della RAF Germany, a nord-ovest).

---

## 0. Convenzioni

- **Unità e confidenza** come nel dossier 04 §0: **[A]** fonte primaria o due fonti indipendenti concordi; **[M]** una
  sola fonte affidabile; **[B]** fonte debole (forum, sito d'appassionati, sito di simulatori), memoria di un veterano o
  fonti in conflitto. **STIMA** = valore calcolato o proposto, non un dato storico. **PROPOSTA DI GIOCO** = scelta di
  progetto. «Non trovato» = cercato in fonti pubbliche serie e non trovato.
- **Sigle delle fonti** tra parentesi quadre; elenco al §11. Le sigle già del dossier 04 (`[DS-M23]`, `[WP-RAPIER]`,
  `[GS-HAWKS]`…) sono le stesse fonti.
- **Masse a motore esaurito e spinte calcolate**: impulso = spinta × durata; propellente = impulso / (Isp × 9,81), con
  l'Isp scritto caso per caso (240–250 s per un composito dell'epoca, 230 s per i motori piccoli). Sono tutte STIMA.
- **Cd per Mach**: nessuna fonte pubblica dà la resistenza di questi missili. Come per il MIM-23B (`data/armi/mim23b.toml`)
  i valori proposti sono **forme tipiche da tarare** con `tools/armi/traiettorie.py` sulle portate e sui tempi
  pubblicati. Sono STIMA [B] ovunque, e lo dico una volta qui.
- **Avvertenza generale sui numeri di prestazione.** Spinte, limiti di g, campi dei cercatori e raggi delle spolette
  delle versioni in servizio negli anni '80 sono quasi tutti non pubblicati: le cifre che circolano vengono da forum di
  simulatori che dicono di citare documenti declassificati senza mostrarli. Il fascicolo del motore Mk 36 risulta
  ancora riservato secondo un avviso d'appalto del Dipartimento della Difesa [B] `[NOTE-AA]`. Qui le cifre di forum sono
  [B] e quelle mancanti sono STIMA dichiarata: bastano a un gioco, non a niente di più.

---

## 1. Da dove si parte

### 1.1 Che cosa c'è nel motore alla 0.72.6

Letto nel codice l'8/11/2026 (sola lettura):

| Che cosa | Dove | Stato |
|---|---|---|
| Balistica | `nucleo/armi`, `data/armi/FORMATO.md` | punto materiale con Cd per Mach, spinta a fasi, guida `sar`, `laser`, `comando`, `nessuna`; testata `frammentazione`, `scoppio`, `penetrante`; spoletta `prossimita`, `impatto`, `ritardo` |
| I-HAWK | `app/difesa.*`, `data/siti/batteria_ihawk.toml`, `data/armi/mim23b.toml` | catena vera (scoperta, valutazione, acquisizione, aggancio, lancio), MIM-23B guidati dall'HPI, esito da `data/danni/prizrak.toml`. In pace `armi_ferme`: nessuno lancia finché non cade una bomba (`armi_libere()` dopo `colpita_da_`) |
| Centro e radar | `data/siti/centro_mcc.toml` (Lauda), `data/siti/radar_tps43e.toml` (Wasserkuppe) | MCC con ritardi di traccia e d'ordine (20 s e 30 s), autodifesa entro 15 km |
| Caccia NATO | `app/caccia.*`, `data/traffico_aereo/militari.toml` | Bitburg (F-15C), Soesterberg (F-15C), Wildenrath (FGR.2), Neuburg e Wittmund (F-4F) decollano per una traccia, la identificano e la scortano. **Non sparano mai**: nessun missile, nessun cannone (commento di `caccia.hpp`) |
| Caccia e SAM del Patto | `app/caccia.*` | razzi, raffica, fuoco a esito; SAM d'armata a esito con `p_colpo = 0,4` e `missile_ms = 600`. È il «missile astratto» che il nodo 80 sostituirà; dal lato NATO non c'è nemmeno quello |
| Colonne NATO | `app/colonne.*`, `data/scenari/colonne_fulda.toml` | guardano (`osserva_colonne`), non sparano |

Quindi il nodo 78 parte quasi da zero: oltre all'I-HAWK non c'è alcuna arma NATO, né aria-aria né a corto raggio.

### 1.2 Correzioni ai documenti del progetto

| # | Dove | Correzione | Conf. e fonte |
|---|---|---|---|
| 1 | 23 §3.8, §4.6; `militari.toml` | **Polizia dell'aria sulla RFT in pace: solo delle tre potenze** (USA, Regno Unito, Francia) fino al 3/10/1990, per il Trattato di Parigi del 1954. Le Alarmrotten della Luftwaffe (Wittmund, Neuburg) potevano solo soccorrere aerei in difficoltà o pedinare aerei sospetti **in spazio aereo internazionale**. La Luftwaffe gestiva radar e CRC, ma le decisioni erano delle tre potenze, con controllori di collegamento nei CRC tedeschi. **Sopra l'Assia nel 1986 contro un intruso decollano solo americani o britannici.** I siti `NEUBURG` e `WITTMUND` di `militari.toml` in pace non dovrebbero alzarsi per una traccia sopra la RFT | [A] `[AIRCOM-DE]` |
| 2 | 04 §2.2 | **Nike Hercules: quota massima d'intercetto 30,5 km** (100 000 ft); i 45,7 km sono sbagliati secondo nikemissile.org, che lo dice esplicitamente | [M] `[NM-CAP]` |
| 3 | 04 §2.10 | **Stinger: testata 1,02 kg con 320 g di esplosivo**, non 3 kg (i 3 kg sono probabilmente l'intera sezione); **spoletta solo a impatto**, nessuna prossimità sulle A/B | [B] testata `[DE-STINGER]`; [A] spoletta `[FM44-18-1]` |
| 4 | 04 §2.1 (Gepard «Bundeswehr»), 12 | **La Bundeswehr nel 1986 ha il Redeye** («Fliegerfaust 1», 1973–92), non lo Stinger (dal 1992) | [B] `[DE-REDEYE]` `[DE-STINGER]` `[DW-FR5]` |
| 5 | 04 §2.4 | **Patriot: Mach 5 è la cifra isolata**; le altre fonti danno Mach 3–3,5 (~1190 m/s). Portata minima 3 km, quota minima 60 m | [B] `[GS-PATS]` `[WP-PATRIOT]` `[MI-PAT]` |
| 6 | 04 §2.8 | **Gepard nel 1986**: munizioni HEI/SAPHEI a 1175 m/s, portata utile 3,5 km. Le FAPDS a 1400 m/s e 5,5 km sono successive | [A] `[DE-GEPARD]` |
| 7 | 04 §4.2, 08 §4.8 | **Nessun HAWK della Luftwaffe in Assia nel 1986.** Reiterswiesen e Wildflecken sono siti **americani** (1-1 ADA, poi 3-52 ADA); Flechtdorf, Freienhagen e Rhoden sono **belgi** (62A); i tedeschi (FlaRakBtl 38) arrivano in Assia solo nell'agosto 1990. La batteria di `batteria_ihawk.toml` presso Reiterswiesen è quindi una batteria USA: coerente col modello, da scrivere così | [M] `[USAG-10]` `[DW-FRG38]` `[VA16]` |
| 8 | 04 §2.5 | **Roland della Luftwaffe per le basi USAF**: la versione su autocarro (FRR) entra in servizio dal 1987; nel 1986 non è ancora operativa | [M] `[DWP-ROL]`; [B] la deduzione |
| 9 | 04 §4.1, `centro_mcc.toml` | **Lauda** è il CRC (2./FmRgt 32) con il centro di controllo missili USA e l'allocatore dei bersagli, non un sito missilistico. Coerente con `centro_mcc.toml` | [M] `[WP-4ATAF]` `[USAG-10]` |
| 10 | 04 §4.1, 12 | Nomi dei battaglioni contraerei divisionali USA del 1986: **3-61 ADA** (3ª corazzata) e **1-59 ADA** (8ª fanteria). Gli ordini di battaglia del 1989 li chiamano 3-5 e 5-3 ADA | [M] `[USAG-3AD]` `[USAG-8ID]` `[USAG-TL]` |
| 11 | 04 §3.4 | **F-4F della Luftwaffe**: AIM-9L di produzione europea dopo il programma Peace Rhine (metà 1980 – inizio 1984); prima solo AIM-9B/FGW.2; mai AIM-7 fino all'ICE | [M] `[DE-F4]` |

---

## 2. Reparti del teatro nel 1986

Settore: **4ATAF e CENTAG**, Assia orientale e Bassa Franconia, con i reparti vicini che possono entrare in gioco. Per
ogni reparto: armi in dotazione nel 1986 e data. I dati delle armi sono ai §3–§6.

### 2.1 Aviazione

| Reparto (base) | Aereo | Aria-aria nel 1986 | Cannone | Ruolo per il Prizrak | Conf. e fonte |
|---|---|---|---|---|---|
| **36th TFW, Bitburg** (22, 53, 525 TFS) | F-15C/D | 4 AIM-7F e/o AIM-7M + 4 AIM-9L e/o AIM-9M | M61A1, 940 colpi | QRA «Zulu» (4 in stato, 2 coppie), CAP in tensione | [A] tipi `[DS-M7]` `[AF-AIM7]`; [B] quota di 7M e 9M nel 1986 |
| **32nd TFS, Soesterberg** (NL) | F-15C/D | come Bitburg | M61A1, 940 | QRA (caso del 1989) | [M] |
| **86th TFW, Ramstein**; **50th TFW, Hahn** | F-16C (Block 30 a Ramstein 1985–86; Block 25 a Hahn dal 1986) e F-16A a Hahn fino alla conversione | 2–4 AIM-9L/M (AIM-9P-3 possibile); **niente AIM-7** in Europa nel 1986 | M61A1, 500 (scheda USAF) o 511 colpi | attacco; caccia di riserva | [M] AIM-9; [B] assenza dell'AIM-7 `[NOTE-AA]` |
| **52nd TFW, Spangdahlem** | F-4E con F-4G | AIM-7E-2/F + AIM-9J/P (forse L) | M61A1, 640 | soppressione delle difese; marginale in aria-aria | [B] |
| **RAF Germany, Wildenrath** (19 e 92 Sqn) | Phantom FGR.2 | 4 **Sky Flash** (con scorte di AIM-7E) + 4 **AIM-9L** (prima AIM-9G) | **SUU-23/A** sotto la fusoliera, 1200 colpi, al posto del serbatoio centrale sulla Battle Flight | QRA «Battle Flight» (2 min in cabina, 5 in hangar) | [M] `[WP-PHUK]`; data G→L dopo le Falkland [B] |
| **JG 74, Neuburg**; **JG 71, Wittmund** | F-4F | 4 **AIM-9L** europei (BGT); scorte residue di FGW.2 possibili [B] | M61A1, 640 | in pace **niente polizia dell'aria sulla RFT** (§1.2 n. 1); in guerra caccia diurno | [M] `[DE-F4]`; [A] `[AIRCOM-DE]` |
| **JaBoG 35, Pferdsfeld**; **JaBoG 36, Hopsten** | F-4F | AIM-9L di autodifesa | M61A1, 640 | attacco | [M] |
| **JaBoG 31–34, 38** (Luftwaffe); Brüggen, Laarbruch (RAF) | Tornado IDS / GR.1 | 2 AIM-9L di autodifesa | 2 BK-27 × 180 colpi (GR.1A nessuno) | attacco; vedono poco | [M] `[WP-TORNADO]` |
| **JaBoG 41, 43, 49** | Alpha Jet A | AIM-9 **non confermato** sui tedeschi | BK-27 in pod ventrale, 150 colpi | caccia agli elicotteri; occhi bassi (11 §11.2) | [M] cannone `[WP-ALPHAJET]`; [B] missili |
| **81st TFW**, basi avanzate | A-10A | AIM-9 di autodifesa raro in Europa [B] | GAU-8/A 30 mm, 1174 colpi | contro le colonne; non insegue un aereo veloce | [A] cannone (11 §9.5); [B] AIM-9 |
| **11° ACR**, elicotteri (Sickels) | AH-1S | nessuno (Stinger aria-aria dopo la finestra) | M197 da 20 mm, 750 colpi [B] | pattuglie di confine ogni giorno | [B] cannone; [A] pattuglie (23 §3.7) |
| Belgi, olandesi, danesi, norvegesi | F-16A | BE AIM-9J/P [B]; NL AIM-9L, consegne 1985–89 [B]; NO AIM-9L [M]; DK non trovato | M61A1 | fuori settore (NORTHAG, fianco nord) | `[NOTE-AA]` |

**Chi si alza contro il Prizrak sopra l'Assia in pace**: Bitburg e Wildenrath; Soesterberg se più vicino (il comando di
settore sceglie il più vicino, 23 §3.9). Mai la Luftwaffe (§1.2 n. 1).

### 2.2 Esercito USA, V Corpo (Francoforte)

| Reparto | Sede 1986 | Sistemi | Conf. e fonte |
|---|---|---|---|
| **3-61 ADA** (3ª div. corazzata) | Armstrong Kaserne, **Büdingen**; batteria D con Chaparral sul posto (testimone 1984–86) | Chaparral/Vulcan («C/V»), squadre Stinger | [M] `[USAG-3AD]` `[USAG-TL]` |
| **1-59 ADA** (8ª div. fanteria meccanizzata) | McCully Barracks, **Wackernheim** (Magonza) | Chaparral/Vulcan, Stinger | [M] `[USAG-8ID]` |
| Dotazione di un battaglione divisionale | — | **24 Chaparral, 27 M163 Vulcan, 72 Stinger** (dato del 1989) | [M] (1989) `[WP-CENTAG89]` |
| Allarme del battaglione | — | **plotone FAAR** AN/MPQ-49, 8 sezioni; dati via radio ai visori TADDS delle squadre | [A] `[FM44-3]` `[FM44-1-2]` |
| **11° ACR** (Fulda, Bad Hersfeld, Bad Kissingen) | Fulda | «una batteria contraerea: 9 Vulcan, 12 Stinger» | [B] `[TT-ORBAT]` (forum, fonte non citata); l'ordine 1989 di Wikipedia non la elenca |
| Allarme per l'ACR | — | la dottrina prevede una sezione FAAR di 3 radar per ogni ACR o brigata separata | [M] `[FM44-1-2]` |
| Battaglione di corpo d'armata | Giessen (1989: 4-2 ADA) | C/V e Stinger | [M] (1989); **1986 non trovato** |
| Armi di reparto | ovunque | M2 da 12,7 mm su carri e camion; M242 da 25 mm sui Bradley; armi individuali (§6.4) | [M] dossier 12 §2.1 |

**Redeye e Stinger nelle divisioni USA**: nel FM 44-3 del 1981 convivono «sezioni Redeye/Stinger» [A] `[FM44-3]`; nel
1986 lo Stinger è lo standard [B] (data di sostituzione in Europa non trovata). Il Sergeant York (DIVAD) è cancellato
nel 1985 [M] `[FM44-1-2]`: non c'è.

### 2.3 32nd AADCOM (Darmstadt): HAWK e Patriot

| Brigata | Battaglione e sede (1986) | Sistema | Conf. e fonte |
|---|---|---|---|
| **10th ADA** (Darmstadt) | **1-1 ADA, Wildflecken** (poi rinominato 3-52; data non trovata): **batteria A sul sito tattico di Reiterswiesen** presso Bad Kissingen (foto 1984–87), batteria B nel poligono di Wildflecken, batteria C a **Fulda** (Finkenberg negli anni '70) | I-HAWK | [M] A e B; [B] C nel 1986 `[USAG-10]` |
| 10th ADA | **2-43 ADA, Hanau** e **4-43 ADA, Giessen** (il 4-3, primo Patriot in Europa nel gennaio 1985, rinominato 4-43; batteria A sulla **Hohe Warte** presso Giessen, ex sito HAWK) | Patriot | [M] primo arrivo `[USAG-32]`; [B] assetto 1985–86 (memoria) `[USAG-10]`; [M] assetto 1989 `[WP-4ATAF]` |
| **69th ADA** (Würzburg) | 6-52 Würzburg, 3-60 Grafenwöhr, 3-7 Schweinfurt, 2-57 Ansbach (HAWK); 8-43 Patriot a Giebelstadt solo dal **luglio 1987** | I-HAWK | [M] `[USAG-32]` `[USAG-69]` |
| 94th e 108th ADA (Palatinato, Eifel) | Patriot e HAWK; C/V del 108th per le basi USAF | fuori settore | [M] `[USAG-94]` `[USAG-108]` |
| Nike USA | ultimo battaglione (3-71, Kornwestheim) chiuso nel **febbraio 1985** | — | [M] `[USAG-32]` |

- **Patriot**: 4 battaglioni nel 1987, 7 nell'estate 1989 [M] `[USAG-32]`. Nel 1986 nel settore: Giessen e Hanau, a
  80–100 km a sud-ovest di Fulda [B].
- **Catena dei missili** [M] `[USAG-10]` (testimoni 1976): MCC della 10ª «Cricket Lima» alla **Wasserkuppe**, poi a
  Griesheim; quadro aereo dai CRC di Börfink e Meßstetten; un elemento avanzato della 10ª al CRC di Lauda con l'MCC
  della 69ª e gli allocatori dei bersagli («SAMA»). Nel 1982 il 32nd AADCOM elenca MCC a Börfink e Lauda [M]
  `[USAG-32]`. AN/TSQ-73 a livello di brigata nel 1986: probabile [B] `[FM44-1-2]`.
- **Comando in pace**: il 32nd AADCOM «operativamente sotto la 4ATAF» secondo `[USAG-32]`; amministrativamente USAREUR,
  alla 4ATAF con la mobilitazione secondo `[WP-CENTAG89]` [B] (conflitto). NATINADS mette le unità di difesa aerea della
  Regione Centrale sotto il comando operativo di SACEUR **già in pace** dal 1/7/1961 [M] `[ACO-61]`.

### 2.4 Luftwaffe (2. Luftwaffendivision, Birkenfeld)

| Reparto | Sedi | Sistema | Date | Conf. e fonte |
|---|---|---|---|---|
| **FlaRakBtl 23** (FlaRakRgt 2, Lich) | **Lich, Schöneck, Kemel, Obersayn** | **Nike Hercules** | dal 1962; parti attive fino al 1989; Patriot dal 1987 | [M] `[DW-FRG23]` `[DW-FRK4]` |
| FlaRakGrp 42 | Schöneck | Roland FRR su autocarro per basi USAF | **dal 1987**: nel 1986 non operativo | [M] `[DWP-ROL]` `[WP-4ATAF]` |
| HAWK della Luftwaffe nella 4ATAF | Freising, Lenggries, Rottenburg | I-HAWK | Baviera, fuori settore | [M] (1989) `[WP-4ATAF]` |
| Difesa degli aeroporti | basi della Luftwaffe | **20 mm Zwillingsflak** (Rh 202 binata), 1972–92 | in servizio | [M] `[DEWIKI-RH202]` |
| Radar e centri | SOC 3 Sembach; CRC Börfink (1./FmRgt 32) e **Lauda** (2./FmRgt 32); **4./FmRgt 32 a Lauda con 12 radar mobili schierati verso il confine** | — | 1989 | [M] `[WP-4ATAF]` |

### 2.5 Bundeswehr, III Korps (Coblenza), a nord del V Corpo

| Reparto | Sede | Sistemi | Conf. e fonte |
|---|---|---|---|
| **FlaRgt 2** (2. PzGrenDiv, Kassel) | Kassel | 36 Gepard | [M] (1989) `[WP-CENTAG89]` |
| **FlaRgt 5** (5. PzDiv, Diez) | Lorch, Rheingau-Kaserne | Gepard dal 27/12/1979, solo Gepard da maggio 1980; **Fliegerfaust 1 (Redeye) dal 1973** | [M] `[DW-FR5]` |
| Contraerea del III Korps | reggimento a **Marburg** | **36 Roland su Marder**; due battaglioni di riserva con 24 Bofors L/70 ciascuno | [M] (1989) `[WP-CENTAG89]` |
| Armi di reparto | ovunque | FK 20-2 (Rh 202 monocanna su affusto), Rh 202 del Marder, MG3 | [M] `[DW-HFLA]` `[DEWIKI-RH202]` |

Le brigate della 2. PzGrenDiv stanno a Göttingen, **Homberg (Efze)** e **Hofgeismar**, a 40–70 km a nord di Bad Hersfeld
[M] (1989) `[WP-CENTAG89]`.

### 2.6 Altri nel settore o vicino

- **Belgi** (I Corpo, NORTHAG): HAWK 43A a Brakel e **62A a Essentho**; siti in Assia nel Waldeck (**Flechtdorf**,
  Freienhagen, Rhoden), a 80–100 km a nord-ovest di Fulda. In pace **due siti attivi** per battaglione, in guerra tre.
  Ordini: «**Blazing Skies**» = allarme (anche d'esercitazione, al massimo 20 min); «**Battle Stations**» = assetto di
  guerra coi cavi ombelicali collegati, mai dato fino al 9/11/1989. «**Zombie Warning**» dal CRC: un aereo civile
  sospettato di spionaggio elettronico, e le batterie non accendono i radar [M] `[VA16]`.
- **Francesi** (II Corpo in Baden, fuori dalla NATO integrata) e **canadesi** (Lahr, Baden-Söllingen, CF-18 dal 1985):
  lontani dal settore. Contraerea del 1986 non trovata [B].

---

## 3. Armi aria-aria

Formato: `data/armi/FORMATO.md`. Ogni scheda è una proposta di file `data/armi/<nome>.toml`, da tarare come il MIM-23B.
Dove il formato non basta (cercatore IR, illuminatore su un caccia), lo scrivo e lo raccolgo al §10.2.

### 3.1 AIM-9L e AIM-9M Sidewinder

| Campo | AIM-9L | AIM-9M | Conf. e fonte |
|---|---|---|---|
| Servizio | consegne USAF dal 1976, piena produzione 1977; produzione europea BGT (Germania, Regno Unito, Italia, Norvegia) | consegne dal **1983**; arrivo in USAFE **non trovato** (STIMA: in miscuglio con l'L dal 1984–86) | [A] `[DS-M9]` `[AF-AIM9]`; STIMA |
| `massa_kg` | **85,5** (86–86,6 secondo la fonte) | come l'L | [A] `[AF-AIM9]` `[DS-M9]` |
| `massa_vuota_kg` | **59** | 59 | STIMA: ~26,5 kg di propellente (Isp 240 s) |
| `lunghezza_m`, `diametro_m` | **2,87**; **0,127**; apertura 0,63 | come l'L | [A] |
| Motore | Mk 36 (Mod 8–10), solido | Mk 36 Mod 11, **fumo ridotto** | [A] designazione; [A] fumo ridotto `[AF-AIM9]` |
| `[[fasi]]` | **5,0 s a 12 500 N** | come l'L | [B] 12,8 kN × 5 s `[TPUB-P825]`; spinta riportata all'Isp di 240 s (STIMA) |
| Velocità | «Mach 2,5+» | come l'L | [A] valore tondo |
| `cd_mach`, `cd` | `[0.0, 0.8, 1.0, 1.2, 2.0, 3.0]` → `[0.45, 0.50, 0.95, 0.90, 0.65, 0.50]` | come l'L | STIMA [B]: area di riferimento piccola rispetto ad ali e alette, quindi Cd alti; da tarare |
| `guida.tipo` | **IR passivo ogni aspetto** (InSb raffreddato ad argon, bombola nel missile); asservibile al radar del caccia | come l'L + **IRCCM**, migliore reiezione dello sfondo | [A] `[KOPP-AIM9]` `[DS-M9]` — **tipo `ir` da aggiungere al formato** (§10.2) |
| `navigazione` | 4,0 | 4,0 | STIMA [B] (legge: 06 §7.1) |
| `g_max` | **30** | 30 | STIMA [B]: non trovato; AIM-9B 12 g [M], AIM-9J «doppio dell'E» [A] |
| `cercatore_cono_deg` | **40** | 40 | STIMA [B]: non trovato; AIM-9B 25°, AIM-9D 27° [M] `[KOPP-AIM9]` |
| Velocità d'inseguimento del cercatore | non trovata (AIM-9H 20°/s [M]) | — | STIMA per il gioco: 25°/s |
| `ritardo_guida_s` | 0,5 | 0,5 | STIMA [B] |
| `portata_min_m` | **500** | 500 | STIMA [B]: non trovata; la cifra di 2,5 km di un mirror di Wikipedia è in conflitto con l'uso in combattimento |
| `portata_max_m` | **18 000** frontale in quota; molto meno di coda e in basso | come l'L | [A] ordine di grandezza `[DS-M9]` `[PLANKEN]` |
| `quota_max_m` | 18 000 | 18 000 | STIMA (tangenza dei caccia lanciatori) |
| `tempo_volo_max_s` | **60** (energia utile finita in 20–30 s) | 60 | [M] per i generatori di AIM-9D/G/H; STIMA per l'L `[KOPP-AIM9]` |
| `testata` | **WDU-17/B** anulare a scoppio-frammentazione, **9,4 kg**; esplosivo non trovato → `massa_esplosivo_kg = 3,5` | come l'L | [A] testata `[DS-M9]`; STIMA [B] l'esplosivo |
| `spoletta` | **laser attiva DSU-15/B** → `prossimita` | come l'L | [A] tipo `[KOPP-AIM9]` |
| `raggio_spoletta_m` | **7** | 7 | STIMA [B]: AIM-9B, raggio letale ~9 m [M] `[DS-M9]` |
| Taratura | Falkland 1982: 26 lanci, 19 abbattimenti (73%), «oltre 80%» secondo Kopp | — | [M] `[DE-AIM9]` `[KOPP-AIM9]` |

**AIM-9J, N, P** (belgi, forse danesi, F-4E): 77 kg (J/N), 3,05 m, motore Mk 17 (~36,5 kN·s in 2,2 s [M]), testata 4,5
kg, cercatore PbS **solo di coda** fino al P-3; P-1 con spoletta laser DSU-15/B, P-4 ogni aspetto (date incerte). J:
generatore per 40 s di volo [A] `[DS-M9]` `[KOPP-AIM9]`. Per il gioco: `cercatore_cono_deg = 25`, `g_max = 20` (22 g da
un forum [B]), solo coda (STIMA).

### 3.2 AIM-7F e AIM-7M Sparrow

| Campo | AIM-7F | AIM-7M | Conf. e fonte |
|---|---|---|---|
| Servizio | produzione 1975–81; USAF dal **1976**, missile principale dell'F-15 | servizio dal **1982**; arrivo in USAFE non trovato (STIMA: dal 1983–85, con scorte di F) | [A] `[DS-M7]` `[AF-AIM7]`; STIMA |
| `massa_kg` | **231** | 231 | [A] |
| `massa_vuota_kg` | **163** | 163 | STIMA: ~68 kg di propellente (Isp 245 s) |
| `lunghezza_m`, `diametro_m` | **3,66**; **0,203**; apertura 1,02 | come l'F | [A] |
| Motore | Hercules **Mk 58** a doppia spinta | Mk 58 | [A] |
| `[[fasi]]` | **4,5 s a 25 600 N**, poi **11,0 s a 4500 N** | come l'F | [B] da un forum che dice di citare un documento del 1977 `[DCS-MK58]`; l'impulso (~165 kN·s) chiede ~68 kg di propellente a 245 s (STIMA) |
| Velocità | Mach 4 | Mach 4 | [A] |
| `cd_mach`, `cd` | `[0.0, 0.8, 1.0, 1.2, 2.0, 3.0, 4.0]` → `[0.40, 0.42, 0.85, 0.80, 0.55, 0.42, 0.36]` | come l'F | STIMA [B], da tarare sui 70 km frontali in quota |
| `guida.tipo` | **`sar`**: semiattivo a scansione conica, sezione AN/DSQ-35 compatibile coi radar Doppler a impulsi | **`sar` monopulso inverso** (vede verso il basso, resiste meglio ai disturbi); autopilota: illuminazione necessaria solo a metà corsa e nella fase finale | [A] `[DS-M7]` — **l'illuminatore è il radar del caccia** (§10.2) |
| `navigazione` | 4,0 | 4,0 | STIMA [B] |
| `g_max` | **25** | 25 | STIMA [B]: non trovato |
| `cercatore_cono_deg` | 45 | 45 | STIMA [B] |
| `ritardo_guida_s` | 0,8 | 0,8 | STIMA [B] |
| `portata_min_m` | **1500** | 1500 | [M] per l'AIM-7E `[DS-M7]`; STIMA per F/M |
| `portata_max_m` | **70 000** frontale in quota «in condizioni ottimali»; a bassa quota < 30 km [B] | come l'F | [M] `[DS-M7]`; [B] `[F16NET-AIM7F]` |
| `quota_min_m` | 75 (bersaglio) | 30 | STIMA [B]: l'M vede in basso, l'F molto meno |
| `tempo_volo_max_s` | 60 | 60 | STIMA [B] |
| `testata` | **Mk 71 a barra continua**, 39 kg → `massa_esplosivo_kg = 13` | **WDU-27/B** a scoppio-frammentazione, 40 kg → `massa_esplosivo_kg = 14` | [A] testate `[DS-M7]`; STIMA [B] l'esplosivo. **Barra continua: tipo da aggiungere** (A3, nodo 74) |
| `spoletta` | `prossimita` (dettaglio non trovato) | **radar attiva** → `prossimita` | [A] per l'M |
| `raggio_spoletta_m` | 12 | 12 | STIMA [B] |
| Taratura | — | Golfo 1991: 71 lanci, 26 abbattimenti (DS); 44 e 30 in un'altra serie | [M] `[DS-M7]` `[WP-AIM7]` |

### 3.3 Sky Flash (RAF, Phantom FGR.2)

| Campo | Valore | Conf. e fonte |
|---|---|---|
| Origine e servizio | AIM-7E-2 con cercatore **semiattivo monopulso inverso** Marconi e spoletta radar attiva Thorn-EMI; sul Phantom dal **1978**; SuperTEMP solo dal 1988 | [M] `[WP-SKYFLASH]` |
| `massa_kg` | **193** | [M] |
| `massa_vuota_kg` | **133** | STIMA: ~60 kg di propellente |
| `lunghezza_m`, `diametro_m` | **3,68**; **0,203**; apertura 1,02 | [M] |
| `[[fasi]]` | **3,0 s a 47 000 N**, poi planata | [M] «spinta e planata, combustione di 3 s» `[WP-SKYFLASH]` (cita il *Tornado F.3 Tactics Manual* del 1987); spinta STIMA [B] |
| `cd_mach`, `cd` | come l'AIM-7F | STIMA [B] |
| `guida` | `sar`; `navigazione = 4,0`; `g_max = 25`; `cercatore_cono_deg = 45` | [M] tipo; STIMA il resto |
| `portata_max_m` | **31 000** a 9000 m; **26 000** a 1500 m (prima del SuperTEMP) | [M] `[WP-SKYFLASH]` |
| Quote | lanciabile da 100 m contro un bersaglio alto o dall'alto contro un bersaglio a 75 m | [M] (Flight, 1977) |
| `tempo_volo_max_s` | **40** | [M] `[WP-SKYFLASH]` |
| `testata` | 39,5 kg a frammentazione → `massa_esplosivo_kg = 13` (STIMA) | [M] massa |
| `spoletta` | radar attiva → `prossimita`, `raggio_spoletta_m = 12` | [M] tipo; STIMA il raggio |

### 3.4 Cannoni d'aereo

Il formato delle armi non ha i cannoni: il nodo 76 (GSh-301) dovrà introdurli; gli stessi campi servono qui.

| Campo | M61A1 (F-15C, F-16, F-4E/F) | SUU-23/A (FGR.2) | Mauser BK-27 (Tornado, Alpha Jet) | Conf. e fonte |
|---|---|---|---|---|
| Arma | rotante a 6 canne, 20×102 | GAU-4/A, M61 autoalimentato a gas | revolver a 5 camere, 27×145 | [A]/[M] `[WP-M61]` `[WP-BK27]` |
| Cadenza | 6000 colpi/min; **F-15 a scelta 4000 o 6000** | 6000 [B] | **1000 o 1700** a scelta | [M]; [B] `[HEATBLUR]` |
| Avvio a regime | 0,4 s | 0,4 s (avviatore elettrico per i primi colpi) | — | STIMA |
| Proietto | **M56A3 HEI 100 g** (10,7 g di esplosivo + 1,3 g d'incendiario); M53 API (~100 g STIMA) | come l'M61 | **260 g**, granate «mine» contro aerei | [M] |
| Velocità alla bocca | **1030 m/s** | 1030 | **1100 m/s** | [M] |
| Colpi | **F-15C 940**; **F-16 500/511**; **F-4E/F 640** | **1200** (pod da 780 kg) | **Tornado 2 × 180**; F.3 1 × 180; **Alpha Jet pod 150** | [A] F-15C; [M] il resto `[NOTE-AA]` |
| Portata | tiro utile 300–900 m, massimo pratico ~1200 m in inseguimento | come l'M61 | massima contro aerei 2500 m | STIMA per l'M61; [M] BK-27 |
| Raffica | limitatore di raffica | — | — | [M] |
| PGU-28 | non in Europa nel 1986 | — | — | [M] |

Altri: **GAU-8/A** dell'A-10 (30 mm, ~3900 colpi/min, 1174 colpi) [A] (11 §9.5); **ADEN** e **DEFA** da 30 mm (Jaguar,
Harrier, Mirage 5BA belga; 795 e 765–815 m/s) [M] `[WP-ADEN]` `[WP-DEFA]`: fuori settore.

---

## 4. Missili terra-aria a medio e lungo raggio

### 4.1 Nike Hercules (MIM-14B) — FlaRakBtl 23 della Luftwaffe

| Campo | Valore | Conf. e fonte |
|---|---|---|
| Massa | **4860 kg** col booster; secondo stadio **2505 kg** (Thelen 2381); booster 2345 kg | [A] tutto `[WP-NIKE]` `[ET-MISS]`; [M] secondo stadio `[DS-M14]` |
| Misure | secondo stadio 8,18 m × 0,53 m, apertura 1,88 m; booster 4,34 m × 0,80 m, apertura 3,50 m | [A] |
| Booster | M42 (4 × M5E1): **3,4 s**; 978 kN (DS, WP) o 772 kN (Thelen); Mach 1,9 a fine spinta, 25 g d'accelerazione | [A] durata; [B] spinta |
| Sostegno | Thiokol M30: **44,4 kN per 29–30 s**, Mach 3,5–3,6; accensione ritardabile di 9 s per i bersagli bassi | [A] `[DS-M14]` `[ET-DIAG]` |
| `massa_vuota_kg` (secondo stadio) | **1950** | STIMA: ~550 kg di propellente del sostegno |
| Guida | **`comando`** radio: TTR sul bersaglio, MTR sul trasponditore del missile, calcolatore a terra | [A] |
| `g_max` | non trovato → **10** | STIMA [B] |
| Portate | massima 140 km (efficace ~121 km); **zona morta ~9 km di raggio e ~6 km di quota**; a 27 km di quota si colpisce entro 50 km | [M] `[DS-M14]` `[NM-CAP]` |
| Quota | **fino a 30,5 km** (§1.2 n. 2); minima: la zona morta | [M] `[NM-CAP]` |
| Testata | T45 (M17) a scoppio-frammentazione, **502 kg di cui 272 kg di HBX-6** → `massa_esplosivo_kg = 320` (TNT equivalente, STIMA RE ~1,2) | [A] masse `[ET-MISS]`; STIMA il TNT |
| Spoletta | **a comando da terra** (de.wikipedia dice prossimità e impatto, senza fonte puntuale) | [B] in conflitto |
| Tempi | **~36 s** dalla decisione al lancio (30 s d'inseguimento, 4 s di soluzione, 2 s dall'ordine); il missile successivo **~11 s dopo** la detonazione del precedente: **un missile in volo alla volta, un bersaglio per batteria** | [M] `[WP-NIKE]` |
| Rampe | in Germania 3 sezioni da 3 × 3 missili [B] | `[DE-NIKE]` |
| Radar | HIPAR 320 km su 15 m²; LOPAR 229 km | [M] `[NM-CAP]` |

**Per il motore**: il formato non ha stadi che si staccano (§10.2). Si può modellare il secondo stadio solo, che parte a
Mach 1,9 dopo 3,4 s quasi verticali (PROPOSTA). Contro il Prizrak basso il Nike conta poco: la zona morta e la fascia
bassa lo escludono (04 §6.2).

### 4.2 I-HAWK (MIM-23B), integrazioni a `mim23b.toml`

- Motore M112: **5 s + ~21 s** confermati, ma solo da fonti deboli [B] `[WP-HAWK]` `[FL-HAWK]`. Il file resta valido.
- Velocità 800 m/s, «oltre Mach 2,4» [A] `[GS-HAWKS]` `[DS-M23]`. GlobalSecurity dà una testata di 136 kg: probabilmente
  la sezione intera; **restano i 74 kg** [B].
- **Messa in posizione 45 min**; **48 missili per batteria** (dati dei Marines, anni '90) [M] `[GS-HAWKS]`. Cadenza 1
  missile ogni 3 s, ricarica 10 min, reazione 35 s [M] (già in 04).
- Limite di 15 g: una sola fonte [B].
- **Prontezza in pace delle batterie USA** (testimone del 1970): tre stati, **5 minuti («hot»), 3 ore, 12 ore**; la «hot»
  cadeva spesso per guasti e subentrava quella a 3 ore; una valutazione tattica di una settimana l'anno [M] `[USAG-10]`.
  Combacia con lo schema belga 20 min / 6 h / 12 h (04 §4.6).

### 4.3 Patriot (MIM-104A) — 2-43 Hanau, 4-43 Giessen

| Campo | Valore | Conf. e fonte |
|---|---|---|
| `massa_kg` | **912** (900–915 secondo la fonte) | [A] |
| `massa_vuota_kg` | **375** | STIMA: ~540 kg di propellente (Isp 240 s) |
| Misure | 5,31 m; 0,41 m; apertura 0,84–0,92 m | [A] |
| `[[fasi]]` | Thiokol TX-486-1, monostadio: **11,75 s a 108 000 N** | [B] (fonte russa di seconda mano) `[MI-PAT]` |
| Velocità | **in conflitto**: Mach 5 (DS); Mach 3–3,5 (GS, WP, Boyne). Per il gioco ~1200 m/s di picco; da tarare col Cd, perché con questo impulso nel vuoto verrebbe molto di più | [B] |
| `cd_mach`, `cd` | `[0.0, 0.8, 1.0, 1.2, 2.0, 3.0, 4.0]` → `[0.35, 0.38, 0.80, 0.75, 0.55, 0.45, 0.40]` | STIMA [B] |
| Guida | inerziale con correzioni a comando, poi **TVM**: il cercatore semiattivo vede l'eco del bersaglio illuminato dal radar e la rimanda a terra → nel motore **`comando`** con l'MPQ-53 che deve inseguire fino all'impatto (PROPOSTA) | [A] tipo `[DS-M104]` |
| `g_max` | **25** («oltre 25» in manovra; 30 trasversali) | [B] `[MI-PAT]` |
| Portate | **minima 3 km**; massima **70 km** (80 km in un settore di 90° secondo MI) | [M] `[GS-PATS]` |
| Quote | **60 m – 24 km** | [M] |
| `tempo_volo_max_s` | **100** (GS dice «tre minuti e mezzo», lungo per la A) | STIMA [B]; tempo minimo 9 s [B] |
| Testata | **M248, 91 kg** a scoppio-frammentazione, frammenti da 2 g → `massa_esplosivo_kg = 40` | [A] testata; STIMA [B] l'esplosivo |
| Spoletta | prossimità radar; `raggio_spoletta_m = 20` | [A] tipo; STIMA il raggio |
| Radar | settore di ricerca 90°, guida 110°; scoperta 35–50 km su bersagli a 50–100 m, fino a 170 km in quota; elevazione massima in ricerca 25° prima del PAC-1 (WP) | [B] `[MI-PAT]` `[WP-PATRIOT]` |
| Bersagli e missili | 8 bersagli in guida (MI), 9 missili (04); fino a 3 missili per bersaglio | [B] |
| Batteria | **8 rampe M901 × 4 = 32 pronti**; ~90 uomini; rampa brandeggiabile di ±110° | [A] `[FM3-01.11]` `[RS-PAT]` |
| Ricarica | mezzo **GMT** (HEMTT M985 con gru); tempo e scorta della batteria **non trovati** | [A] mezzo |
| Messa in posizione | 30 min dalla marcia | [B] |
| Reazione | non trovata per un bersaglio aereo (contro gli Scud nel 1991: 6–7 min dall'allarme all'ingaggio) | [M] solo per gli Scud `[PBS-PAT]` |

---

## 5. Difesa a corto raggio

### 5.1 Roland 2 — III Korps (Marburg), su Marder

| Campo | Valore | Conf. e fonte |
|---|---|---|
| `massa_kg` | **67** | [A] `[DS-M115]` `[WP-ROLAND]` |
| `massa_vuota_kg` | **44** | STIMA: ~23 kg di propellente (Isp 230 s) |
| Misure | 2,40 m; 0,16 m; apertura 0,50 m | [A] |
| `[[fasi]]` | booster «Roubaix» **1,7 s a 15 300 N**; sostegno «Lampyre» **13,2 s a 1960 N** | [A] `[DS-M115]` |
| Velocità | Mach 1,6, 550 m/s | [A] |
| Guida | **`comando`** semiautomatico sulla linea di vista: ottico (localizzatore IR dei traccianti del missile) o radar (faro sul missile); alette di getto | [A] |
| `g_max` | non trovato → **15** | STIMA [B] |
| Portate | **0,5–6,3 km** (WP); 8 km (DS); 6 km (FAS) | [M] |
| Quote | **20–5500 m** | [A] |
| `tempo_volo_max_s` | 15 | STIMA dalla durata del sostegno |
| Testata | **6,5 kg** preframmentata: **3,5 kg di esplosivo, 65 cariche a proiettile, raggio letale 6 m** | [M] `[WP-ROLAND]` |
| Spoletta | prossimità e impatto; `raggio_spoletta_m = 5` | [A] tipo; STIMA il raggio |
| Radar | ricerca Doppler a impulsi 15–18 km; inseguimento J monopulso | [M] |
| Tempi | reazione 4–10 s; primo tiro 8–10 s, successivi 2–6 s | [M] (04 §2.5) |
| Missili | **2 sui tubi + 8 dentro**; **ricarica automatica in 10 s** | [A] |
| Taratura | 80% dichiarato dalla fabbrica | [M] (04) |

### 5.2 Chaparral (MIM-72C) — 3-61 ADA, 1-59 ADA

| Campo | Valore | Conf. e fonte |
|---|---|---|
| `massa_kg` | **86** | [A] `[DS-M72]` |
| `massa_vuota_kg` | **61** | STIMA: ~25 kg di propellente (MK 50, Isp 230 s) |
| Misure | 2,90 m; 0,127 m; apertura 0,63 m | [A] |
| `[[fasi]]` | MK 50: **4,7 s a 12 200 N**. I MIM-72E/F col motore M121 senza fumo (in produzione dal 1980): dati non trovati | [M] `[DS-M72]` |
| Velocità | Mach 1,5 (DS, WP); «circa 2,5» (FAS) | [B] in conflitto |
| Guida | **IR passivo** AN/DAW-1, ogni aspetto (derivato dall'AIM-9D); AN/DAW-2 a rosetta, resistente ai bengala, a fine anni '80 | [A] — tipo `ir` (§10.2) |
| `g_max`, cono | non trovati → **15** e **30°** | STIMA [B] |
| Portate | 9 km (DS, versione C); 4,8 km (FAS); 0,18–5 km (WP) | [B] in conflitto. PROPOSTA: 0,5–6 km |
| Quote | 15–3000 m (A); 25–4000 (WP) | [B] |
| `tempo_volo_max_s` | 25 | STIMA |
| Testata | **M250**, 12,6 kg (DS) o 11 kg con 3,0 kg di Octol (WP) → `massa_esplosivo_kg = 3,5` | [M] |
| Spoletta | **Doppler direzionale M817** → `prossimita`, `raggio_spoletta_m = 6` | [A] tipo; STIMA il raggio |
| Missili | **4 sulle rotaie + 8 di riserva**; 5 di equipaggio | [A] |
| FLIR | consegne dall'agosto 1983, in servizio 1984: raddoppia il tempo d'impiego (notte, foschia) | [A] `[RS-CHAP]` |
| Allarme | FAAR AN/MPQ-49, banda D, ~20 km, IFF Mark XII; dati ai TADDS | [A] |
| Reazione, ricarica | non trovate → reazione 10–15 s col FAAR, ricarica a mano 5 min | STIMA |

### 5.3 Stinger (FIM-92A, B) — squadre dei battaglioni USA

| Campo | Valore | Conf. e fonte |
|---|---|---|
| `massa_kg` | **10,1** (tubo carico 13,3; arma pronta 15,7) | [A] `[DS-M92]` `[DE-STINGER]` |
| `massa_vuota_kg` | **7,4** | STIMA: ~2,7 kg di propellente, tarato su Mach 2,2 in 2 s |
| Misure | 1,52 m (1,37 in volo); 0,07 m | [A] |
| `[[fasi]]` | espulsione, ~9 m di planata, poi motore di volo a doppia spinta (Mk 27 secondo DS). Spinte non trovate. PROPOSTA: **0,05 s a 3000 N**, **0,25 s a 0 N**, **2,0 s a 2600 N**, **2,5 s a 350 N** | [A] sequenza `[FM44-18-1]`; STIMA le spinte |
| Velocità | **Mach 2,2 in 2 s**, fino a Mach 2,6 a fine combustione (749 m/s) | [M] |
| Guida | **IR raffreddato** a scansione conica (A); POST IR/UV a rosetta (B, produzione limitata dal 1983) | [A] — tipo `ir` |
| `g_max` | **20** | STIMA [B]: insegue bersagli che manovrano a oltre 8 g [M] |
| `cercatore_cono_deg` | 40 | STIMA [B] |
| Portate | **0,2–4,0 km** (A); 4,8 km (B/C) | [M] minima; [B] massima: le portate ufficiali stanno nel manuale classificato FM 44-1A, citato e non letto |
| Quote | 3500 m (A); 3800 m (B/C) | [B] |
| `tempo_volo_max_s` | **17** (autodistruzione a 15–19 s) | [A] `[FM44-18-1]` |
| Testata | **1,02 kg**, cilindro di lega di titanio con **0,32 kg** di HTA (§1.2 n. 3) → `massa_esplosivo_kg = 0,4` | [B] `[DE-STINGER]` |
| Spoletta | **`impatto`** con ritardo, nessuna prossimità | [A] `[FM44-18-1]` |
| Prontezza | **BCU attivo 45 s**; avvio 3–5 s (FM) o ~6 s (DS); dall'ordine allo sparo 1,7 s; arma dal contenitore pronta in **10 s** | [A] `[FM44-18-1]` |
| Cadenza | un missile ogni 3–7 s | [B] |
| IFF | interrogatore AN/PPX-1; un tono per l'amico, un altro per lo sconosciuto | [A] |
| Squadra e scorta | **2 uomini, 6 armi**: 4 pronte e 2 missili di ricambio (4 col BCU montato) | [A] `[FM44-18-1]` |

### 5.4 Redeye (FIM-43C) — «Fliegerfaust 1» della Bundeswehr

| Campo | Valore | Conf. e fonte |
|---|---|---|
| `massa_kg` | **8,3** (lanciatore M171 5 kg) | [M] `[DS-M43]` |
| `massa_vuota_kg` | **5,4** | STIMA: ~2,9 kg di propellente |
| Misure | 1,20 m (de.wikipedia 1,28); 0,07 m | [A] |
| `[[fasi]]` | M115: espulsore **0,048 s a 3300 N**; sostegno **5,8 s a 1100 N** | [M] `[DS-M43]` |
| Velocità | Mach 1,7 (DS); 522 m/s (de.wikipedia) | [M] |
| Guida | IR passivo, PbS raffreddato a gas, **solo di coda**: inefficace di fronte | [A] |
| `g_max` | «3 g» in DS: più probabilmente la manovra del bersaglio che riesce a seguire che il carico del missile → **10** per il missile | [M] la cifra; STIMA [B] la lettura |
| `cercatore_cono_deg` | 25 | STIMA [B] |
| Portate | 4,5 km (DS); 0,6–3,3 km (de.wikipedia) | [B] in conflitto. PROPOSTA: 0,6–3,5 km |
| Quota | massima 2740 m (DS); 20–2400 m | [M] |
| `tempo_volo_max_s` | 15 | STIMA |
| Testata | M222, **1,06 kg** a scoppio-frammentazione → `massa_esplosivo_kg = 0,35` | [A] massa; STIMA l'esplosivo |
| Spoletta | **`impatto`** (XM814) | [A] |
| Taratura | **0,4 per colpo contro i jet** (stima dell'Esercito USA) | [M] `[DS-M43]` |
| Bundeswehr | 1973–92, 1400 esemplari; FlaRgt 5 dal 1973 | [B] `[DE-REDEYE]`; [M] `[DW-FR5]` |

### 5.5 Gepard — FlaRgt 2 (Kassel), FlaRgt 5 (Lorch)

| Campo | Valore | Conf. e fonte |
|---|---|---|
| Armi | 2 × 35 mm Oerlikon KDA, **550 colpi/min per canna** (1100 in tutto) | [A] `[DE-GEPARD]` |
| Munizioni 1986 | HEI e SAPHEI a **1175 m/s**; HEI **550 g** con 112 g d'esplosivo; HEI-T 535 g (98 g); SAPHEI 550 g (22 g) | [A] velocità; [M] masse `[WP-GDF]` |
| Colpi | **320 contro aerei + 20 controcarro per arma** (640 + 40) | [A] |
| Raffica | NORMAL fino a 12 colpi per arma, scelti dal calcolatore; BEGRENZT 10 | [M] |
| Portata utile | **3500 m** (4000 m secondo WP) | [M] |
| Radar | ricerca banda S, 15 km, 60 giri/min, 6 frequenze, IFF MSR 400; inseguimento Ku monopulso Doppler, 15 km; telemetro laser Nd:YAG 5500 m sulla B2L (dal 1985) | [A] radar; [M] laser |
| Reazione | non trovata → **6–10 s** | STIMA (04) |
| Ricarica | non trovata → 15 min col mezzo di rifornimento | STIMA |
| Numeri | 420 consegnati 1976–80; 11 reggimenti da 36 | [A] |

### 5.6 Rapier Mk 1 — solo RAF Regiment (basi della RAF Germany), fuori settore

| Campo | Valore | Conf. e fonte |
|---|---|---|
| Massa e misure | 45 kg; 2,235 m; 0,133 m; apertura 0,138 m | [M] `[WP-RAPIER]` |
| Motore | monostadio solido, ~650 m/s. **Spinte e durate: ricerca bloccata da un filtro di sicurezza e non proseguita** | [M] / — |
| Portate | 0,4–8,2 km (WP) o ~6,8 km (04) | [B] in conflitto |
| Quota | ~3000 m | [M] |
| Tempo di volo | ~13 s alla portata massima | [M] |
| Guida | **`comando`** semiautomatico sulla linea di vista; l'inseguitore segue i traccianti in coda; ottico 20° in ricerca, 4,8° in inseguimento | [M] |
| Testata e spoletta | ~1,4 kg, **solo a contatto** (04 §2.6). **Dettagli: ricerca bloccata, non proseguita** | [M] |
| Limite di g | non ricercato (ricerca interrotta) | — |
| Radar | ricerca Doppler a impulsi ~15 km, 1 giro/s; Blindfire su tutte le unità della RAF | [M] |
| Tempi | ~6 s dalla scoperta al lancio | [M] |
| Scorta | trainato: 4 sulla rampa + fino a 10 sul rimorchio; Tracked Rapier: 8 | [M] |
| Messa in posizione | trainato ≥ 15 min; tracked 30 s | [M] |

### 5.7 M163 Vulcan — 3-61 ADA, 1-59 ADA, 11° ACR [B]

| Campo | Valore | Conf. e fonte |
|---|---|---|
| Arma | M168 da 20 mm: **3000 colpi/min** a raffiche di 10, 30, 60 o 100 colpi; 1000 colpi/min continui | [M] `[WP-M163]` |
| Colpi | **1200 pronti**; riserva 800 (M163) o 1030 (A1/A2) | [M] |
| Munizioni | M246 HEI-T-SD **102 g, 1030 m/s, autodistruzione a ~1800 m**; Mk 149 APDS con la PIVADS (dal 1984): 93 g, 1120 m/s | [M] |
| Portata utile | **1200 m** (1600 secondo FAS; 2600 con l'APDS) | [M] |
| Sensori | radar AN/VPS-2 solo di distanza e velocità radiale (5 km su 1 m², 04); mira ottica con calcolo dell'anticipo; PIVADS digitale dal 1984; **solo bel tempo**; visori notturni montabili | [A] |
| Reazione, ricarica | non trovate → 5–8 s; ricarica 10 min | STIMA |

---

## 6. Cannoni contraerei e armi leggere contro aerei bassi

### 6.1 Rh 202 da 20 mm: FK 20-2 e Zwillingsflak

**Chiarimento** [M] `[DEWIKI-RH202]`: la **FK 20-2** è la monocanna su affusto da campo dell'**esercito** (cacciatori,
genio, artiglieria, logistica); la **binata** («Flugabwehrkanone 20 mm Zwilling») è della **Luftwaffe**, 1972–92, per
aeroporti e obiettivi.

| Campo | Valore | Conf. e fonte |
|---|---|---|
| Cadenza | 880–1030 colpi/min per arma | [A] |
| Velocità alla bocca | HEI 1044 m/s; AP 1100 m/s | [M] |
| Proietto | 134 g a pieno calibro; APDS 108 g | [M] |
| Portata utile | **1600 m** contro aerei | [M] |
| Binata | 3–4 serventi; 1640 kg; elevazione −5° / +83,5°; 1015 ordinate nel 1969 | [M] |
| Colpi pronti, mira | non trovati | — |
| Marder 1 | Rh 202 a doppio alimentatore; colpi a bordo non trovati | [M] |

### 6.2 Armi di reparto

| Arma | Dati | Contro aerei | Conf. e fonte |
|---|---|---|---|
| **M2 da 12,7 mm** (capocarro M1, M60, M113, anelli dei camion) | 450–600 colpi/min; M33 a **890 m/s**, palla di ~45,8 g (706,7 grani, una sola fonte); utile a terra ~1800 m | utile contro aerei STIMA 600–1000 m | [M] cadenza e velocità `[WP-M2]`; [B] massa; STIMA l'uso contraereo |
| **MG3** (Bundeswehr) | **~1200 colpi/min**, **820 m/s**, 7,62×51 | alzo contraereo pieghevole con anticipi per **250 m/s e 100 m/s**, su treppiede o su anello dei mezzi; utile STIMA 400–600 m | [A] cadenza, velocità, alzo `[BW-MG3]` `[WP-MG3]`; STIMA la portata |
| **M242 da 25 mm** (Bradley) | colpo singolo, **100 o 200 colpi/min**; doppia alimentazione APDS-T e HEI-T; **M2: 900 colpi (300 pronti + 600)**, M3: 1500 | contro elicotteri e aerei lenti, a vista; STIMA 1500 m | [A] `[FM3-01.11]`; [A] colpi `[WP-BRADLEY]` |
| **Rh 202** del Marder | come §6.1 | a vista, anche contro elicotteri | [M] (12 §2.2) |
| Fucili e mitragliatrici leggere | «volume di fuoco» davanti al muso: **due campi da football davanti** ai jet veloci, mezzo campo davanti a lenti ed elicotteri | dottrina, nessuna cifra di probabilità | [A] `[FM44-1-2]` `[FM44-18]` |

**Nota per il motore**: queste armi contano quasi solo per un Prizrak che passa **basso, lento e visibile** sopra un
reparto, e di giorno. Il loro effetto vero, anche secondo i manuali, è far manovrare il pilota e peggiorarne la mira
[A] `[FM44-18]`. PROPOSTA DI GIOCO: proietti veri per M2, Rh 202 e M242 (sono pochi e pesanti); per fucili e MG3 una
nuvola di colpi con probabilità per passaggio da tabella (A3, nodo 74).

---

## 7. Sensi dei reparti e tempi di reazione

| Reparto o sistema | Scoperta | Conferma o identificazione | Da scoperta a fuoco | Bersagli | Conf. e fonte |
|---|---|---|---|---|---|
| CRC e SOC (Lauda, Börfink) | radar della rete (TPS-43E, E-3) | IFF, piani di volo: 1–3 min | ordine ai SAM: 15–60 s; scramble 7–10 min | molti | STIMA (04 §4.6, 23 §3.10) |
| Batteria I-HAWK | PAR e CWAR, 3 s per giro; dalla rete | ICC e ufficiale | **30–35 s** | 2 (un HPI ciascuno) | [M] (04 §2.13) |
| Batteria Patriot | MPQ-53, settore di 90° | IFF AN/TPX-46 | non trovato → STIMA 15–25 s | 8–9 in guida [B] | [B] |
| Batteria Nike | HIPAR, LOPAR | — | **~36 s**; uno alla volta, 11 s fra due | 1 | [M] `[WP-NIKE]` |
| Roland 2 | radar Doppler 15–18 km o ottico | IFF | **8–10 s** il primo, 2–6 s i successivi | 1 | [M] |
| Gepard | radar S 15 km, 1 s per giro | IFF MSR 400 | STIMA 6–10 s | 1 | [M] radar; STIMA |
| Chaparral | **FAAR** (20 km) via radio ai TADDS; ottico; FLIR dal 1984 | **a vista**, criteri d'ostilità visivi | STIMA 10–15 s | 1 | [A] catena `[FM44-3]` |
| Vulcan | come il Chaparral; VPS-2 solo di distanza | a vista | STIMA 5–8 s | 1 | [A] |
| Squadra Stinger | **occhi**, allarme EWBN e TADDS | **capo squadra**, IFF a toni | avvio 3–6 s + 1,7 s; BCU 45 s | 1 | [A] `[FM44-18-1]` |
| Redeye della Bundeswehr | occhi | a vista | STIMA 6–10 s | 1 | STIMA |
| Colonne e reparti a terra | occhi (07 §5.2, già nel motore), osservatori dell'11° ACR (OP Alpha, India, Romeo; radar, visori notturni) | comandante dell'unità | solo se attaccati, o su suo ordine | — | [A] regola `[FM44-18]`; [M] OP `[USAG-11]` |
| Caccia QRA | GCI dal CRC, poi radar di bordo (APG-63, AWG-12, APQ-120) e occhi | **a vista**: tipo, numero, foto | in pace mai (§8) | — | [A]/[M] (23 §3.8, §3.15) |

**Come arriva l'allarme a una squadra a corto raggio** [A] `[FM44-3]`: la rete **ADCN** porta al battaglione l'allarme
dei sistemi a media quota (HAWK) o dell'aeronautica; il centro SHORAD lo **filtra a mano** e lo ripete sulla **EWBN**,
rete FM a senso unico; con la voce si usa una **griglia SHORAD** a quadrati di 1 km. Gli **allarmi di difesa aerea**
(bianco, giallo, rosso) li emana il comandante regionale e scendono fino alla singola squadra. Stati di prontezza:
**BATTLE STATIONS** = pronti al tiro, **STANDBY** = pronti in 3 minuti. PROPOSTA DI GIOCO per i ritardi: dal CRC al
battaglione 30–60 s; dal battaglione alla squadra, a voce, 30–90 s; errore di posizione detto a voce ±1 km (la griglia).

---

## 8. Dottrina e regole d'ingaggio per livello di tensione

### 8.1 I fatti

**Sistema d'allerta NATO** [M] `[NATO-62]` `[WP-LERT]`:
- **State of Military Vigilance** (LERTCON 3.5): relazioni internazionali delicate; il comandante lo dichiara nei limiti
  dell'autorità delegata dai governi.
- **Simple Alert** (3) → **Reinforced Alert** (2) → **General Alert** (1): passaggio graduale dalla pace alla guerra. Il
  Simple Alert lo dichiara di norma SACEUR **dopo l'approvazione dei governi**.
- **Counter-Surprise**: **State ORANGE** e **State SCARLET**, per un attacco con poco o nessun preavviso; poiché SCARLET
  può servire in minuti, SACEUR può delegarne la dichiarazione ai comandanti subordinati, previo accordo delle nazioni.
  Able Archer 83 passò subito allo State ORANGE, in esercitazione [M] `[PERROOTS]`.
- Le forze USA hanno in più il **DEFCON**, i designatori d'allerta delle armi legati al DEFCON e gli stati di prontezza in
  minuti dalla notifica al tiro [A] `[FM44-1-2]`. DEFCON normale dell'EUCOM nel 1986: non trovato.

**Stati di controllo delle armi** (NATO ATP-42, identici nei FM 44-3 del 1981 e 44-1-2 del 1984) [A]:
- **WEAPONS FREE**: si spara a ogni aereo non identificato con certezza come amico.
- **WEAPONS TIGHT**: si spara solo ad aerei identificati con certezza come ostili secondo i criteri vigenti.
- **WEAPONS HOLD**: non si spara se non per autodifesa o per ordine formale.
- **«The right of self-defense is never denied»** [A] `[FM44-3]`.

**Chi li decide** [A] `[FM44-3]` `[FM44-1-2]`:
- il **comandante regionale della difesa aerea** (RADC, di norma a livello di CRC; in Europa centrale ATAF → SOC → CRC →
  MCC → brigate) cambia lo stato secondo la battaglia aerea;
- i comandanti dell'Esercito possono solo renderlo **più restrittivo**; per allentarlo serve il comandante regionale;
  brigate e battaglioni possono restringerlo anche per non rivelare la posizione;
- per Chaparral e Vulcan i tempi sono di secondi: **la decisione di sparare è delegata al capo squadra**; nella squadra
  Stinger l'identificazione è del capo squadra, il tiratore non spara senza ordine salvo se resta solo.

**Modi di controllo** [A] `[FM44-1-2]`: **centralizzato** (il livello superiore autorizza ogni ingaggio);
**decentrato**, il **modo normale in guerra** (il superiore interviene solo per distribuire il fuoco ed evitare amici o
doppioni); **autonomo**, senza comunicazioni. Ordini caso per caso: **ENGAGE**; **CEASE ENGAGEMENT** e **HOLD FIRE** (i
missili in volo proseguono); **STOP FIRE** (condizione insicura, chiunque può darlo).

**Criteri d'ostilità** [A] `[FM44-3]` `[FM44-1-2]`: per Chaparral e Vulcan sono **visivi**: un aereo che **attacca forze o
beni amici**; un aereo con **contrassegni o configurazione nemici**. Esempi d'ordine di divisione: colpisce elementi
amici in vista; sparge sostanze o posa mine senza preavviso; lancia truppe senza preavviso. Esempio del manuale: in
**WEAPONS TIGHT** un aereo solo, bassissimo, a circa 300 nodi, che non si riesce a identificare e non attacca, **non si
ingaggia: lo si segue** con l'arma. È esattamente il Prizrak di notte.

**Armi leggere** [A] `[FM44-18]`: decide il **comandante dell'unità**; se l'aereo attacca l'unità, si risponde al fuoco;
se non attacca, può preferire non rivelare la posizione, e se ingaggia deve averlo identificato come ostile e dare lui
l'ordine.

**Coordinamento** [A] `[FM44-1-2]`: zone FEZ, HIMEZ, LOMEZ, **SHORADEZ**; corridoi **MRR** e **LLTR** attraverso le difese,
di norma in WEAPONS TIGHT; rotte standard per gli aerei dell'Esercito.

**Polizia dell'aria in pace sopra la RFT** [A] `[AIRCOM-DE]`: delle tre potenze (§1.2 n. 1); in Fase Alpha il controllo
dei caccia d'allarme è nazionale, britannico o americano (23 §3.9). **La procedura che autorizza le armi in pace non è
stata trovata**; nei casi noti (MiG-23 del 1989, 23 §4.6) non si sparò mai, e la decisione politica richiede ore (23
§3.10).

**Prontezza in pace dei SAM**: HAWK USA 5 min / 3 h / 12 h; belgi 20 min / 6 h / 12 h, in pace due siti attivi su tre;
«Blazing Skies» per l'allarme, «Battle Stations» mai dato fino al 1989 [M] `[USAG-10]` `[VA16]`.

**Casi** [M] `[WP-JAG82]` `[ASN-JAG]` `[UPI-83]`: il Jaguar del 25/5/1982 fu abbattuto da un Phantom del 92 Sqn che era
**anche l'aereo QRA del giorno**: né l'ufficiale operativo né il controllore sapevano che fosse armato; interruttore
principale non bloccato col nastro; due aviatori ammoniti nel 1983. Un F-14 della Marina USA abbatté con un Sidewinder
un RF-4C della USAF in un'esercitazione NATO del 1987 [B] `[SOFREP]`. Fuoco amico di SAM in Germania negli anni '80: non
trovato.

### 8.2 Schema per il motore (PROPOSTA DI GIOCO costruita sui fatti del §8.1)

Nessuna fonte lega i livelli d'allerta NATO agli stati delle armi: la tabella è una scelta di progetto. Per la natura
del gioco conta soprattutto la riga «pace».

| | **Pace** | **Allerta** (crisi) | **Guerra** |
|---|---|---|---|
| Livello NATO | nessuna allerta (LERTCON 5/4) | Military Vigilance, Simple o Reinforced Alert; ORANGE se c'è sorpresa | General Alert, SCARLET |
| Allarme di difesa aerea | BIANCO | GIALLO | ROSSO (GIALLO nelle pause) |
| SAM (HAWK, Patriot, Nike) | **WEAPONS HOLD**; inseguono e si preparano, l'ordine non arriva. Una batteria per battaglione pronta in 5–20 min, le altre in ore | **WEAPONS TIGHT**: ostile = attacca, oppure identificato come del Patto da un caccia o dal CRC. Più batterie pronte, spostamenti di notte | **WEAPONS FREE** nella MEZ lungo il confine; TIGHT nei corridoi MRR/LLTR; controllo decentrato |
| SHORAD (Chaparral, Vulcan, Gepard, Roland, Stinger, Redeye) | in caserma; non sparano | escono verso il GDP; **WEAPONS TIGHT** con criteri visivi | **WEAPONS FREE** davanti (SHORADEZ), TIGHT nelle retrovie; decide il capo squadra |
| Caccia NATO | QRA in 5 min; identificano e scortano; **mai** il fuoco (come oggi) | CAP diurne guidate dall'E-3 e dai CRC; fuoco solo **a vista** su un aereo identificato del Patto, con l'autorizzazione del SOC | BVR consentito se il Mode 4 non risponde e la traccia non è in un corridoio amico; a vista nel resto |
| Armi leggere | mai | solo se attaccati | se attaccati; davanti, su ordine del comandante |
| Autodifesa | **sempre**: chi è attaccato risponde | sempre | sempre |
| Chi ordina | autorità nazionale alleata; in gioco l'ordine non arriva entro la missione | RADC/SOC per i SAM e i caccia; capo squadra per le difese di punto | decentrato |

**Ritardi da usare** (PROPOSTA DI GIOCO, salvo dove indicato):

| Passo | Pace | Allerta | Guerra |
|---|---|---|---|
| Traccia → CRC | 10–30 s (04) | 10–30 s | 10–30 s |
| CRC: identificazione (IFF, piani) | 1–3 min (04) | 30–90 s | 10–30 s |
| SOC: ordine di scramble | 1–2 min (23) | 30–60 s; o CAP già in volo | CAP |
| QRA: in aria | 5 min Bitburg [A]; 2–5 min Wildenrath [A] | 2–5 min | CAP |
| Allentamento dello stato delle armi (TIGHT → FREE) | — | 2–10 min, dal RADC | già FREE |
| Dopo un attacco (bomba caduta): autodifesa del sito colpito | **subito** (§8.1) | subito | subito |
| Dopo un attacco: gli altri siti passano a TIGHT | 3–10 min (oggi il motore usa `allerta_ritardo_s = 20` + la catena: va allungato per i siti non colpiti) | 1–3 min | — |
| Autorizzazione al fuoco dei caccia in pace | ore (23 §3.10): fuori dalla missione | — | — |
| Allarme alle squadre SHORAD (ADCN → EWBN) | — | 1–2 min | 30–90 s |

**Due regole che vengono dai casi** (PROPOSTA DI GIOCO):
- **Il momento del fuoco amico è l'esercitazione con aerei armati** (Jaguar 1982): in pace e in allerta una piccola
  probabilità di errore d'identificazione delle difese di punto contro un aereo NATO basso, da far salire con la
  confusione (traccia del Prizrak insieme a traffico amico basso). Il Prizrak ne può approfittare, e ne porta la colpa.
- **«Lo si segue e non si spara»**: in WEAPONS TIGHT un aereo basso, veloce e non identificato è un fatto da riferire,
  non un bersaglio. Il reparto lo dice alla rete (sale il «rilevato» e il «correlato» del modello a quattro valori, 23
  §8.1): la scoperta non diventa fuoco.

---

## 9. Scorte e ricarica

| Sistema | Pronti | Scorta del reparto | Ricarica | Conf. e fonte |
|---|---|---|---|---|
| F-15C | 4 AIM-7 + 4 AIM-9 + 940 colpi | — | a terra, turnaround non trovato (STIMA 20–30 min) | [M]; STIMA |
| FGR.2 Battle Flight | 4 Sky Flash + 4 AIM-9L + 1200 colpi | — | come sopra | [M] |
| F-4F | 4 AIM-9L + 640 colpi | — | come sopra | [M] |
| Batteria I-HAWK | 6 rampe × 3 = 18 | **48 missili per batteria** (Marines) [M] | 1 rampa in ~10 min [M]; messa in posizione 45 min [M] | `[GS-HAWKS]` |
| Batteria Patriot | 8 rampe × 4 = 32 | non trovata | GMT (HEMTT con gru); tempo non trovato → STIMA 15 min per rampa | [A] mezzo `[FM3-01.11]` |
| Batteria Nike | 9 rampe [B] | depositi interrati, elevatori | un missile alla volta: 11 s fra due colpi | [M] |
| Roland su Marder | 2 sui tubi | 8 dentro | **10 s** automatici | [A] |
| Chaparral | 4 sulle rotaie | 8 nel veicolo | STIMA 5 min a mano | [A] scorta |
| Gepard | 640 contro aerei + 40 controcarro | non trovata | STIMA 15 min | [A] pronti |
| M163 Vulcan | 1200 | 800–1030 | STIMA 10 min | [M] |
| Squadra Stinger | 4 armi pronte | 2 missili di ricambio; rifornimento dal battaglione | arma pronta in 10 s; BCU 45 s | [A] `[FM44-18-1]` |
| Rapier | 4 sulla rampa (8 tracked) | fino a 10 sul rimorchio | non trovata | [M] |
| Bradley | 300 pronti | 600 | — | [A] |

---

## 10. Pronto per il motore / manca

### 10.1 Pronto (o quasi) per il nodo 78

| Che cosa | Dove | Note |
|---|---|---|
| Ordine di battaglia del settore nel 1986, con sedi e date | §2 | correggere `militari.toml` per Neuburg e Wittmund in pace (§1.2 n. 1); la batteria di Reiterswiesen è USA (1-1 ADA) |
| Masse, misure, date, testate, tipi di spoletta di AIM-9L/M, AIM-7F/M, Sky Flash | §3 | [A]/[M] |
| Masse, misure, motori a fasi di Roland 2, Chaparral, Redeye, Nike (secondo stadio) | §4–§5 | [A]/[M]; masse a vuoto STIMA |
| Patriot, Stinger con motore STIMA | §4.3, §5.3 | da tarare su velocità e tempi pubblicati |
| Cannoni d'aereo e contraerei: cadenza, velocità, massa del proietto, colpi | §3.4, §5.5, §5.7, §6 | [A]/[M]; portate utili in parte STIMA |
| Tempi di catena e di reazione per sistema | §7 | in parte STIMA |
| Stati delle armi, autodifesa, chi li decide, criteri d'ostilità, modi di controllo | §8.1 | [A] dai FM pubblici |
| Schema pace / allerta / guerra con i ritardi | §8.2 | PROPOSTA DI GIOCO |
| Scorte e ricarica | §9 | in parte STIMA |
| Valori di taratura della probabilità: AIM-9L 73–80% (Falkland), AIM-7M ~37–68% (Golfo), Redeye 0,4, Roland 80% (fabbrica) | §3, §5 | contro bersagli normali: il Prizrak deve uscirne peggio per i sensori, non per un `p_colpo` |

### 10.2 Che cosa manca nel formato `data/armi`

1. **Guida `ir`**: cercatore passivo con aspetto (solo coda / ogni aspetto), campo e velocità d'inseguimento, sensibilità
   alla firma IR del bersaglio (07, 31), IRCCM e bengala (nodo 79), avvio e raffreddamento (Stinger 3–6 s, BCU 45 s).
   Serve ad AIM-9, Chaparral, Stinger, Redeye.
2. **Illuminatore mobile per `sar`**: oggi l'illuminatore è l'HPI a terra; per AIM-7 e Sky Flash è il radar del caccia,
   che deve tenere l'aggancio (F) o solo a metà corsa e alla fine (M). Senza aggancio il missile si perde.
3. **`comando` a linea di vista** con l'operatore: modo ottico (giorno, visibilità, nubi), radar, FLIR; il missile si perde
   se il puntatore perde il bersaglio (Roland, Rapier, Nike, Patriot in TVM).
4. **Stadi che si staccano** (Nike Hercules) o, in alternativa, il lancio con velocità iniziale.
5. **Inviluppo** in più coppie (portata per quota e aspetto): una sola coppia `portata_min_m`/`portata_max_m` non basta
   per gli aria-aria e per HAWK e Sky Flash a bassa quota.
6. **Cannoni** (tipo nuovo): cadenza, velocità alla bocca, massa e coefficiente balistico del proietto, dispersione,
   raffica, colpi, autodistruzione (M246 a 1800 m), avvio a regime. Va fatto una volta per il nodo 76 e per questi.
7. **Testate**: barra continua (AIM-7F), preframmentata a proiettili (Roland), piccole a solo impatto (Stinger, Redeye,
   Rapier), proietti HEI e API. Vanno nelle tabelle di vulnerabilità del Prizrak (A3, nodo 74).
8. **Spolette**: laser attiva (AIM-9L), radar attiva (AIM-7M), Doppler direzionale (Chaparral), a comando (Nike).
   Per il gioco bastano `prossimita` con il raggio e `impatto`; il tipo serve alle contromisure.
9. **Fumo del motore**: AIM-9M e Chaparral M121 a fumo ridotto, gli altri visibili: serve a chi vede il missile arrivare.

### 10.3 Dati che mancano

| Dato | Stato | Che cosa fare |
|---|---|---|
| **Rapier Mk 1: motore, testata, limite di g** | **ricerca bloccata da un filtro di sicurezza; non riformulata** | **da riferire all'utente**; il Rapier è fuori settore |
| Limiti di g, campi dei cercatori, raggi delle spolette, masse d'esplosivo di quasi tutti i missili | non pubblicati | STIMA scritte nelle schede; da tarare sul comportamento |
| Spinte verificate di Mk 36, Mk 58, TX-486, Stinger, M121 | solo [B] o non trovate | STIMA coerenti con impulso specifico e velocità |
| Cd per Mach | nessuna fonte | forme STIMA da tarare con `tools/armi/traiettorie.py` |
| Date d'arrivo in USAFE di AIM-9M e AIM-7M | non trovate | STIMA: miscuglio dal 1984–86 |
| Sidewinder dei danesi e dei belgi nel 1986; passaggio G→L sui FGR.2 | non trovati | pista: registro SIPRI dei trasferimenti |
| Tempi di reazione e ricarica di Gepard, Vulcan, Chaparral; scorta e ricarica del Patriot | non trovati | STIMA nelle schede |
| Batteria contraerea dell'11° ACR nel 1986 | [B], una fonte di forum | da verificare; PROPOSTA: 9 Vulcan e 12 Stinger |
| Battaglione contraereo del V Corpo nel 1986 | non trovato (4-2 ADA nel 1989) | — |
| Alarmrotte della Luftwaffe: tempi del 1986 | non trovati | in pace non serve (§1.2 n. 1) |
| Procedura d'autorizzazione al fuoco in pace | non trovata | PROPOSTA: l'ordine non arriva entro la missione |
| DEFCON normale dell'EUCOM nel 1986 | non trovato | — |
| FM 44-8 del 1981 (*Combined Arms for Air Defense*), FM 44-90 (HAWK) anni '80 | non in rete | il FM 44-18 del 1981 copre lo stesso principio |
| Portate ufficiali dello Stinger | nel manuale classificato FM 44-1A, citato e non letto | si usano le fonti aperte [B] |
| Contraerea francese e canadese vicina nel 1986 | non trovata | fuori settore |

---

## 11. Fonti

Copie locali sotto
`/tmp/claude-1000/-home-randolph-Claude-melchior-f19-f117/85590738-e8ac-492c-9126-000ecf217cb3/scratchpad/fonti/`, una
cartella per fonte; niente di scaricato è stato eseguito. Le note di lavoro complete (con altre fonti minori) sono in
`…/scratchpad/note_aa.md`, `note_sam.md`, `note_odb.md`, con la sigla `[NOTE-AA]` per le prime.

### Aria-aria e cannoni d'aereo

| Sigla | Fonte | URL | Copia locale |
|---|---|---|---|
| `[DS-M9]` | A. Parsch, Designation Systems, AIM-9 | https://www.designation-systems.net/dusrm/m-9.html | `aa_ds_aim9/` |
| `[DS-M7]` | A. Parsch, Designation Systems, AIM-7 | https://www.designation-systems.net/dusrm/m-7.html | `aa_ds_aim7/` |
| `[AF-AIM9]` `[AF-AIM7]` `[AF-F16]` | USAF, schede (copie Wayback 2020) | https://www.af.mil/About-Us/Fact-Sheets/ | `aa_afmil/` |
| `[GS-AIM9S]` | GlobalSecurity, AIM-9 | https://www.globalsecurity.org/military/systems/munitions/aim-9-specs.htm | `aa_gs/` |
| `[KOPP-AIM9]` | C. Kopp, «The Sidewinder Story», 1994 | https://www.ausairpower.net/TE-Sidewinder-94.html | `aa_kopp/` |
| `[WP-AIM9]` `[DE-AIM9]` `[WP-AIM7]` `[WP-SKYFLASH]` `[WP-PHUK]` `[DE-F4]` `[WP-M61]` `[WP-BK27]` `[WP-ADEN]` `[WP-DEFA]` `[WP-TORNADO]` `[WP-ALPHAJET]` | Wikipedia (en, de): voci omonime | https://en.wikipedia.org/ , https://de.wikipedia.org/ | `aa_wiki/` (wikitesto) |
| `[PLANKEN]` | planken.org, AIM-9 della RNLAF | https://planken.org/rnlaf/f-16-fighting-falcon/aim-9-sidewinder | — |
| `[PURDUE-MK36]` | Purdue AAE, motore Mk 36 | https://engineering.purdue.edu/~propulsi/propulsion/rockets/solids/sidewinder.html | `aa_purdue/` |
| `[TPUB-P825]` | manuale US Navy P-825 su tpub.com (solo estratto: certificato non valido) [B] | https://navyflightmanuals.tpub.com/P-825/Fuse-105.htm | — |
| `[DCS-MK58]` | forum DCS, motore Mk 58 (solo estratto) [B] | https://forum.dcs.world/topic/338778-incorrect-aim-7-mk-58-rocket-motor-model/ | — |
| `[F16NET-AIM7F]` | forum f-16.net, AIM-7F [B] | https://www.f-16.net/forum/viewtopic.php?p=457979 | — |
| `[HEATBLUR]` | manuale del modulo F-4E di Heatblur (simulatore) [B] | https://f4.manuals.heatblur.se/stores/pods.html | — |

### Terra-aria, cannoni contraerei, armi leggere

| Sigla | Fonte | URL | Copia locale |
|---|---|---|---|
| `[DS-M14]` `[DS-M23]` `[DS-M104]` `[DS-M115]` `[DS-M72]` `[DS-M92]` `[DS-M43]` | Designation Systems, MIM-14, -23, -104, -115, -72, FIM-92, -43 | https://designation-systems.net/dusrm/ | `sam_ds_*/` |
| `[ET-MISS]` `[ET-DIAG]` | Ed Thelen, Nike Missiles | https://ed-thelen.org/missiles.html | — |
| `[NM-CAP]` | nikemissile.org, capacità dell'Improved Nike Hercules | https://nikemissile.org/capabilities.shtml | — |
| `[WP-NIKE]` `[DE-NIKE]` `[WP-HAWK]` `[WP-PATRIOT]` `[WP-ROLAND]` `[WP-M48]` `[WP-RAPIER]` `[DE-STINGER]` `[DE-REDEYE]` `[DE-GEPARD]` `[WP-GDF]` `[WP-M163]` `[WP-RH202]` `[WP-M2]` `[WP-MG3]` `[WP-BRADLEY]` | Wikipedia (en, de): voci omonime | https://en.wikipedia.org/ , https://de.wikipedia.org/ | — |
| `[GS-HAWKS]` `[GS-PATS]` `[GS-M163]` | GlobalSecurity, HAWK, Patriot, M163 | https://www.globalsecurity.org/ | `sam_gs_*/` |
| `[MI-PAT]` | missilery.info, Patriot (da *Zarubezhnoe voennoe obozrenie* 1991) [B] | https://en.missilery.info/missile/patriot | — |
| `[PBS-PAT]` | PBS Frontline, Patriot | https://www.pbs.org/wgbh/pages/frontline/gulf/weapons/patriot.html | — |
| `[RS-PAT]` `[RS-CHAP]` | Redstone Arsenal, storie del Patriot e del Chaparral (Wayback) | https://web.archive.org/web/2012/http://history.redstone.army.mil/ | `sam_redstone/` |
| `[FM3-01.11]` | US Army FM 3-01.11, *ADA Reference Handbook*, 2000 | https://documents.theblackvault.com/documents/fieldmanuals/fm301112000.pdf | `sam_fm3-01-11/` |
| `[FM44-18-1]` | US Army FM 44-18-1, *Stinger Team Operations*, 31/12/1984 | https://archive.org/details/FM_44_18_1_S_T_O_1984 | `sam_fm44-18-1/`, `odb_fm_FM_44_18_1_S_T_O_1984/` |
| `[FAS-ROLAND]` `[FAS-CHAP]` `[FAS-STI]` `[FAS-M163]` | FAS, schede | https://man.fas.org/dod-101/sys/land/ | `sam_fas_chaparral/` |
| `[FL-HAWK]` | Falcon Lounge, MIM-23 [B] | https://www.falcon-lounge.com/falcon-bms-essentials/surface-to-air-missile-mim-23b-hawk/ | — |
| `[DEWIKI-RH202]` | dewiki.de, Rh 202 | https://dewiki.de/Lexikon/Rh_202 | — |
| `[AC-RH202]` | armedconflicts.com, Zwillingsflak [B] | https://www.armedconflicts.com/-t16307 | — |
| `[BW-MG3]` | Bundeswehr, MG3 | https://www.bundeswehr.de/de/ausruestung-technik-bundeswehr/ausruestung-bewaffnung/mg3 | — |

### Ordine di battaglia e dottrina

| Sigla | Fonte | URL | Copia locale |
|---|---|---|---|
| `[USAG-3AD]` `[USAG-8ID]` `[USAG-11]` `[USAG-32]` `[USAG-10]` `[USAG-69]` `[USAG-94]` `[USAG-108]` `[USAG-TL]` | usarmygermany.com: 3rd AD, 8th ID, 11th ACR, 32nd AADCOM, brigate ADA, elenco dei reparti | https://usarmygermany.com/ | `odb_usag/` |
| `[WP-CENTAG89]` | Wikipedia, Central Army Group (1989) order of battle | https://en.wikipedia.org/wiki/Central_Army_Group_(1989)_order_of_battle | `odb_wiki/` |
| `[WP-4ATAF]` | Wikipedia, Fourth Allied Tactical Air Force | https://en.wikipedia.org/wiki/Fourth_Allied_Tactical_Air_Force | `odb_wiki/` |
| `[DWP-ROL]` `[DW-HFLA]` | Wikipedia (de), Roland (Waffensystem), Heeresflugabwehrtruppe | https://de.wikipedia.org/ | `odb_wiki/` |
| `[DW-FR5]` `[DW-FRK4]` `[DW-FRG23]` `[DW-FRG38]` | dewiki.de: FlaRgt 5, FlaRakKdo 4, FlaRakGrp 23, FlaRakGrp 38 | https://dewiki.de/Lexikon/ | `odb_dewiki/` |
| `[VA16]` | 16va.be, «The Hawk batteries», parti 1–5 (ufficiale di batteria belga) | https://www.16va.be/hawk_eng_part1.html | `odb_belgi/` |
| `[TT-ORBAT]` | forum «Cold War Gone Wrong», ordine di battaglia della 7ª Armata [B] | https://www.tapatalk.com/groups/cold_war_gone_wrong/us-army-t75.html | — |
| `[FM44-3]` | US Army FM 44-3, Chaparral/Vulcan, 1977 con modifica 2 del 1981 | https://archive.org/details/fm-44-3 | `odb_fm_fm-44-3/` |
| `[FM44-1-2]` | US Army FM 44-1-2, *ADA Reference*, 1984 | https://archive.org/details/fm-44-1-2-84-ada-reference | `odb_fm_fm-44-1-2-84-ada-reference/` |
| `[FM44-18]` | US Army FM 44-18, Stinger, 1981, appendice D (armi leggere) | https://archive.org/details/FM_44_18_A_D_A_D_S_1981 ; https://www.globalsecurity.org/military/library/policy/army/fm/44-18/Appd.htm | `odb_fm_FM_44_18_A_D_A_D_S_1981/`, `sam_fm44-18_appd/` |
| `[AIRCOM-DE]` | NATO Allied Air Command, «Germany as a special case in the history of NATO Air Policing», 2021 (letto da Web Archive) | https://ac.nato.int/archive/2021/germany-as-a-special-case-in-the-history-of-nato-air-policing-.aspx | `odb_aircom/` |
| `[NATO-62]` | NATO, SGM-593-62 REV1, 28/10/1962, sistema d'allerta (solo brani: nato.int rifiuta lo scaricamento) | https://www.nato.int/nato_static_fl2014/assets/pdf/pdf_archives/19621028-DP-SGM-593-62-REV1-BIL.pdf | — |
| `[WP-LERT]` | Wikipedia, LERTCON (cita Duke 1989) | https://en.wikipedia.org/wiki/LERTCON | — |
| `[PERROOTS]` | NSA Archive, lettera del gen. Perroots, 1989 (Able Archer) | https://nsarchive.gwu.edu/ | — |
| `[ACO-61]` | Atlantic Council, testo dell'ACO sui 50 anni del NATINADS | https://www.atlanticcouncil.org/blogs/natosource/50th-anniversary-of-the-nato-integrated-air-defence-system | — |
| `[WP-JAG82]` `[ASN-JAG]` `[UPI-83]` | Jaguar del 1982: Wikipedia, Aviation Safety Network, UPI 15/1/1983 | https://en.wikipedia.org/wiki/1982_Royal_Air_Force_Jaguar_shootdown_incident | `aa_wiki/` |
| `[SOFREP]` | SOFREP, F-14 contro RF-4C in esercitazione [B] | https://sofrep.com/news/when-training-turns-tragic-an-f-14-shoots-down-an-f-4-phantom-during-a-routine-exercise | — |

### Dossier del progetto

04 (radar e difesa aerea NATO), 05 (dottrina e livelli di tensione), 06 (modelli radar, §7 guida e spolette), 07 (vista),
08 (teatro), 11 (aviazione NATO), 12 (mezzi di terra), 16 (danni), 23 (traffico, QRA, casi, modello a quattro valori).
