# 39 — L'IFF della batteria I-HAWK e l'identificazione nella difesa aerea NATO, Germania 1986

> Ricerca per la correzione 0.101.1, la parte rimandata il 05/12/2026. Il motore limita la risposta dei risponditori
> alla portata dichiarata dell'interrogatore (`ssr_km`). Con l'IFF condiviso fra PAR e CWAR, il PAR vede comunque col
> primario aerei NATO a 209–219 km, oltre i 100 km di `ssr_km` in `data/radar/an_mpq50_par.toml:34`. Quel valore è una
> STIMA. La catena della I-HAWK reagisce alle tracce senza risposta e non ha la correlazione coi piani di volo del CRC:
> in una missione il Prizrak viene abbattuto. Prima di decidere, l'utente ha chiesto questa ricerca su quattro domande:
> la portata dell'IFF della batteria, chi interroga per chi, il quadro che arriva dalla rete, la procedura
> d'identificazione.
>
> Compilato il 05/12/2026. È solo ricerca: codice, `data/`, manuale, `docs/07` e `docs/09` non sono stati toccati.
> Nessuna proposta entra nel gioco per il fatto di essere qui: decidono l'utente e il nodo del motore.

---

## 0. Come si legge

**Confidenza** come negli altri dossier: **[A]** fonte primaria o due fonti indipendenti concordi; **[M]** una fonte
affidabile; **[B]** fonte debole, per analogia, deduzione o fonti in conflitto. **STIMA**, **CALCOLO** e **PROPOSTA DI
GIOCO** sono del compilatore, mai fatti. Ogni fonte è **(L)** se il testo è stato letto, **(S)** se se ne è visto solo
l'estratto o un riassunto.

**Come è stata fatta la ricerca.** Prima i dossier 04 (§2.3, §4), 23 (§2, §3.9–3.15), 30 (§8), 36 e 38, poi il file
`data/radar/an_mpq50_par.toml` e `an_mpq55_cwar.toml`. Poi ricerche in rete del 05/12/2026, in inglese. **Si è cercato e
scaricato senza chiedere**, come da regola del progetto: i PDF e i testi estratti stanno fuori dal repository, nel blocco
di lavoro della sessione. Nessun file è stato aggiunto al repository oltre a questo dossier.

Che cosa non si è potuto leggere: globalsecurity.org risponde 403 (pagine dell'HAWK, FM 44-85, FM 100-103); irp.fas.org
risponde vuoto (FM 3-01, FM 44-100); il PDF di Werrell, *Archie, Flak, AAA, and SAM* (1988), supera il limite di
scaricamento. Le copie di web.archive.org di globalsecurity non sono state provate: lo scaricamento diretto è stato
negato dal controllo dei permessi della sessione, e il pezzo si è fermato lì. **Nessuna risposta è stata bloccata da un
filtro di sicurezza.**

**Il limite più grosso, detto subito.** Il manuale di battaglione dell'HAWK (FM 44-90, 1977) e le regole d'ingaggio NATO
del 1986 non sono stati trovati in testo. Le fonti primarie lette sono americane e scalano attorno al 1986: FM 44-1
(1962), un manuale tecnico dell'I-HAWK (1972 con modifiche), **FM 44-1-2 (15/6/1984)**, il rapporto OTA del 1993. Per i
reparti belgi, olandesi e tedeschi in Germania valgono per analogia, salvo dove lo dice una testimonianza.

---

## 1. Sintesi

1. **L'IFF non è del PAR: è della batteria, e sta sull'ICC.** L'interrogatore della famiglia **AN/TPX-46(V)1–(V)6**
   (Hazeltine, Mark XII) era lo standard dell'HAWK e dell'I-HAWK **[M]**. La sua antenna stava su un piedistallo **sul
   tetto dell'ICC** (o del PCP, nella mezza batteria che si sposta per prima) **[A]**. Le risposte comparivano sulle
   console del BCC, sovrapposte alle tracce dei radar di scoperta **[A]/[M]**.
2. **La portata strumentale dell'interrogatore supera quella del PAR.** Per il TPX-46(V) la scheda dà **«200 nautical
   miles minimum»**, cioè almeno 370 km **[M]**. Il PAR ha **100 km strumentali** (104 km in alta PRF, «oltre 120 km»
   per i belgi) **[M]**. Una portata pratica dell'IFF dell'HAWK **non è stata trovata**. Il limite pratico è
   l'orizzonte, poi lo schermo dei radar di scoperta, su cui le risposte si mostrano. **Il «100 km» di `ssr_km` non ha
   fonte come limite dell'IFF**: è la portata del PAR, messa lì come STIMA.
3. **Il quadro arriva dall'alto, già identificato.** Nel 1984 il centro di battaglione AN/TSQ-73 parla con le batterie su
   **ATDL-1** e col **CRC su TADIL-B**. Il BCC mostra le tracce ricevute dal TSQ-73 **[A]** (FM 44-1-2). In Germania le
   testimonianze descrivono il centro di controllo missili (MCC, Börfink e Lauda) che assegna i bersagli alle batterie
   attraverso i battaglioni **[M]**. **La correlazione coi piani di volo si fa al CRC, non alla batteria** **[A]**
   (FM 44-1 del 1962 per il principio; dossier 36 per la RFT). La batteria riceve l'identità, non la calcola.
4. **Un'eco senza risposta non è un ostile.** «La mancata risposta non è prova positiva che sia un nemico» (OTA
   1993) **[A]**. In **WEAPONS TIGHT**, lo stato normale, si spara solo su chi è identificato come ostile secondo i
   **criteri d'ostilità** dei comandanti **[A]**. In **WEAPONS HOLD**, la pace, non si spara affatto. Solo in **WEAPONS
   FREE**, in guerra, si spara su chi non è identificato come amico **[A]**. Anche allora gli amici stanno fuori dalle
   MEZ e passano nei corridoi (MRR, LLTR), che restano in WEAPONS TIGHT **[A]**.
5. **A 200 km la domanda non si pone.** Il missile arriva a 40 km e il PAR mostra fino a 100–120 km. Un ufficiale di
   batteria non ingaggia un'eco a 200 km. In pace non ingaggia nessuno, e in crisi non ingaggia un'eco che la rete dà
   per amica. Il motore che abbatte il Prizrak per una traccia senza risposta fa una cosa che le fonti non sostengono
   **[A]/[M]** (§5).

**Per il motore** (§6): la fonte sostiene **a)**, cioè dare all'IFF della batteria almeno la portata del primario, e
**b)**, cioè far arrivare alla catena NATO l'identità correlata dal CRC, col suo ritardo e i suoi guasti. **Non**
sostiene **c)**. Una quarta osservazione, fuori dalle tre strade: il PAR del motore vede a 209–219 km, il doppio della
sua portata strumentale.

---

## 2. Domanda 1: la portata dell'IFF della batteria

### 2.1 L'interrogatore

| Fatto | Conf. | Fonte |
|---|---|---|
| Il TPX-46(V)1–(V)6 era usato «primarily by the HAWK and NIKE-Hercules»; la (V)7 è del Patriot | [M] | `[FI-TPX46]` p. 1 (L) |
| «The TPX-46(V) is the U.S. standard IFF for Patriot and HAWK» | [M] | `[FI-TPX46]` p. 1 (L) |
| L'esercito USA lo schierò con le batterie HAWK e I-HAWK «throughout the 1970s» | [M] | `[FI-TPX46]` p. 3 (L) |
| È la parte di terra del Mark XII; modi 1, 2, 3/A, C e 4 (cifrato) | [A] | `[FI-TPX46]` p. 2; `[OTA-93]` pp. 57–58 (L) |
| Le (V)1–(V)6 sono compatibili «including the Improved HAWK» | [M] | `[RT-TPX46]` (L) |
| 1030 MHz in trasmissione, 1090 in ricezione; 1 o 2 kW di picco; sensibilità −80 dBm | [M] | `[FI-TPX46]` p. 2; `[RT-TPX46]` (L) |
| Antenna da 7 piedi (2,1 m), fascio nominale di **5,5°**, soppressione dei lobi laterali in trasmissione e in ricezione (ISLS, RSLS) | [M] | `[FI-TPX46]` p. 2 (L) |
| Antenne a dipoli da 2,1 o 4,2 m per la famiglia TPX-46 | [M] | `[TB-43-0133]` (L) |
| **Portata: «200 nautical miles minimum»** (≥ 370 km) | [M] | `[FI-TPX46]` p. 2 (L) |
| L'antenna dell'interrogatore **si sincronizza con l'antenna del radar** fino a 25 giri/min; se il radar è fuori uso, ruota da sola e genera i propri segnali di sincronismo | [M] | `[FI-TPX46]` p. 2 (L) |
| Le risposte corrette compaiono «on the associated radar PPI» | [M] | `[FI-TPX46]` p. 2 (L) |

La scheda di Forecast International è del 2004 e descrive la famiglia, non la sola versione dell'HAWK. La portata di
200 nm è un **minimo strumentale** dell'interrogatore. Non dice quanto lontano rispondesse un aereo vero.

### 2.2 Dove stava l'antenna

| Fatto | Conf. | Fonte |
|---|---|---|
| Il manuale tecnico dell'I-HAWK dà per l'IFF due interruttori di sicurezza: uno sul piedistallo dell'antenna IFF, uno sulla base della frusta. Aggiunge: «not more than three personnel should occupy the roof of the ICC or PCP» | **[A]** | `[TM-IHAWK]` p. 5 del PDF (L) |
| «The TPX-46 IFF and communications equipment are fitted here»: nell'ICC | [M] | `[FI-HAWK]` p. 3 (L) |
| Nel PCP (AN/MSW-11) «additional IFF, communications and display equipment is provided» | [M] | `[FI-HAWK]` p. 3 (L) |
| L'antenna del sistema d'identificazione è «mounted on the roof» del posto d'elaborazione (TSW-8 o ICC), su rimorchio | [M] | `[MISS-IHAWK]` (L) |
| L'ICC «allows for target IFF, and automatic data processing» | **[A]** | `[FM44-1-2]` p. 2-11 (L) |
| Una foto olandese mostrerebbe un'antenna IFF su un supporto accanto al CWAR | [B] | `[WP-HAWK]` (S, solo didascalia) |

**Risposta.** L'antenna IFF non stava sul riflettore del PAR. Stava sul tetto dell'ICC, oppure del PCP quando la mezza
batteria si spostava per prima (04 §2.3). È un interrogatore della batteria, montato sul centro che elabora i dati.

### 2.3 Portata strumentale e pratica, a confronto coi primari

| Sensore | Portata | Conf. | Fonte |
|---|---|---|---|
| IFF AN/TPX-46(V) | **≥ 370 km** (200 nm) strumentali | [M] | `[FI-TPX46]` |
| PAR AN/MPQ-50 | **100 km** strumentali; 104 km in alta PRF e 96 km in bassa su 3 m² (Jane's); «>120 km» per i belgi; 80 km su 1 m² | [M]; [B] per l'ultima | 04 §2.3; `[WP-HAWK]` (S); `[VA16-2]` (L); `[SCR-HAWK]` (S) |
| CWAR AN/MPQ-55 | ~70 km; 69 km in CW e 63 km in FM su 3 m² | [M] | 04 §2.3; `[MISS-IHAWK]` «more than 60 km» (L) |
| Portata pratica dell'IFF dell'HAWK | **non trovata** | — | — |

Che cosa limita in pratica l'IFF (CALCOLO e deduzione, **[B]**):
- **L'orizzonte.** Il collegamento IFF è a una sola via per tratta, e 1–2 kW bastano per centinaia di km. Con l'antenna
  a ~4 m (STIMA, il tetto di uno shelter) e la formula del dossier 04 §0: un aereo a 9 000 m risponde fino a ~400 km, uno
  a 300 m fino a ~80 km, uno a 100 m fino a ~50 km. L'orizzonte del PAR è lo stesso, perché le antenne stanno alla stessa
  altezza.
- **Lo schermo.** Le risposte si mostrano sul PPI del radar associato, o sui simboli che l'ICC disegna sulle console del
  BCC (§3). Un aereo che il PAR non mette sullo schermo non ha un'eco a cui legare la risposta. In pratica, l'IFF della
  batteria serve fin dove arriva lo schermo dei radar di scoperta (100–120 km), non oltre. Qui l'IFF non è più corto del
  primario: è il primario che chiude la scena.
- **Il fascio di 5,5°.** È largo il doppio di quello del PAR (4,1°, STIMA del file). A 100 km due aerei a meno di ~10 km
  di distanza laterale possono confondere le risposte, oltre alla distanza.
- **I guasti.** «IFF was malfunctioning in many cases» a Lauda nel 1977–79 **[B]** `[UAG-ADA2]` (S); già nel dossier 04
  §4.5. Per i transponder civili (FAA 1997) il 12 % di assenti o intermittenti **[B]** (dossier 38). Aerei NATO che
  spengono il Mark XII per non farsi trovare: Vietnam e Mediterraneo **[M]** `[OTA-93]` p. 61.

**Risposta alla domanda 1.** L'interrogatore era il TPX-46 (Mark XII). Stava sull'ICC, non sul PAR, e ruotava in
sincronia coi radar di scoperta, che giravano tutti a 20 giri/min (`[VA16-2]`). La portata strumentale, almeno 370 km,
è più del triplo dei 100 km del PAR **[M]**. La portata pratica non è stata trovata: per CALCOLO la limitano l'orizzonte
e lo schermo dei radar di scoperta. **Nessuna fonte dà all'IFF una portata minore del primario del PAR.**

---

## 3. Domanda 2: chi interrogava per chi

| Fatto | Conf. | Fonte |
|---|---|---|
| «Rotation speed of all the radars was synchronized at 20 rpm» | [M] | `[VA16-2]` (L) |
| L'antenna del CWAR «rotates synchronously» con quella del PAR | [M] | `[MISS-IHAWK]` (L) |
| L'IFF «helped to identify friendly aircraft by an automatic exchange of codes»; i dati sono presentati sulle console principali dal calcolatore di tiro; in guerra il modulo cifrato del Mode 4 | [M] | `[VA16-2]` (L) |
| Il calcolatore dell'ICC elabora i dati e li mostra sugli schermi del BCC «threat symbols, IFF data, ECM» | [M] | `[VA16-2]` (L) |
| L'ICC è il centro d'elaborazione e di comunicazione della batteria e contiene «ADP, IFF», i terminali della batteria e le radio | [M] | ricerca del 05/12 su GlobalSecurity (S, pagina non letta per il 403) |
| Il BCC «displays target information received over the ATDL from the AN/TSQ-73»; l'ufficiale di controllo del tiro «in the BCC selects targets»; l'HPI «tracks the targets» | **[A]** | `[FM44-1-2]` p. 2-11 (L) |
| Nel BCC un ufficiale di controllo del tiro e tre operatori | [M] | `[FI-HAWK]` p. 3 (L) |
| Modo «autofire» dell'ICC, senza intervento umano: i belgi non lo usavano | [M] | `[VA16-2]` (L); 04 §2.3 |

**Risposta.** L'IFF serviva **la scena di scoperta di tutta la batteria**. L'ICC fonde le echi di PAR e CWAR, che girano
insieme a 20 giri/min, con le risposte IFF e coi dati che arrivano dal battaglione. Poi mostra simboli già classificati
nel BCC. L'HPI non interroga: riceve dal BCC il settore e il bersaglio scelto e lo insegue. Nessuna fonte dice in modo
esplicito se le risposte si legassero alle echi del PAR, del CWAR o di entrambi. Con antenne sincrone e un solo
interrogatore, la lettura più semplice è entrambi **[B]**, per deduzione. Il «PAR e CWAR, sincroni a 20 giri/min, con
IFF» del dossier 04 è quindi corretto. Va però letto come «IFF della batteria», non «IFF del PAR».

---

## 4. Domanda 3: il quadro dalla rete

### 4.1 Collegamenti

| Fatto | Conf. | Fonte |
|---|---|---|
| «The AN/TSQ-73 has two data link capabilities»: **ATDL-1** verso le unità di fuoco, **TADIL-B** verso il CRC dell'aviazione | **[A]** | `[FM44-1-2]` p. 3-2 (L) |
| «At battalion level the actual direction of the air defense battle occurs» | **[A]** | `[FM44-1-2]` p. 3-2 (L) |
| «The CRC controls subordinate ADA fire direction centers from brigade, to battalion, to battery» | **[A]** | `[FM44-1-2]` p. 9-2 (L) |
| La rete dati di combattimento «used to pass digital real-time air battle information»; «There is no backup for this net» | **[A]** | `[FM44-1-2]` p. 11-2 (L) |
| Fra le cose che il TSQ-73 mostra ci sono anche i corridoi sicuri | **[A]** | `[FM44-1-2]` p. 3-2 (L) |
| L'ATDL-1 collega i sistemi di controllo aereo tattico con la difesa aerea dell'Esercito; TADIL-B dai Patriot e dagli SHORAD al CRC | [A] (2000) | `[FM3-01.11]` §5-45 (L) |
| Fase I della PIP: prestazioni dell'ATDL migliorate (memoria, elaborazione) | [M] | `[FI-HAWK]` p. 3 (L) |
| Germania: l'MCC usava i dati radar del 615º (CRC); i suoi ufficiali «assigned targets to the individual fire units via the BOC»; senza voce se il sistema funzionava; senza collegamento il BOC passa in autonomo | [M] | `[UAG-ADA2]` testimone Reed, MCC del 94º gruppo (L) |
| Börfink 1974–77: col 412L si poteva «track, assign, ID, or target any airborne object» | [M] | `[UAG-ADA2]` testimone Pfeiffer (L) |
| Il 412L fu «ultimately integrated into» la NADGE; collegamento dati digitale dai gruppi ai battaglioni e alle batterie | [M] | `[UAG-ADA2]` testimone Moriarty (L) |
| Lauda: un allocatore dei bersagli SAM («SAMA») | [M] | 04 §4.1; `[UAG-ADA2]` (S) |
| GEADGE 1984: i comandanti identificano «through identification, friend or foe, and other electronic techniques»; se non basta, caccia a vista o batterie SAM | [M] | `[UAG-TACS2]` (L, ADA Bulletin, estate 1984) |
| Le tracce digitali dell'E-3 vanno ai centri GEADGE, in un archivio comune | [M] | `[UAG-TACS2]` (L) |
| Già nel 1962 l'identità di amici e ostili arrivava alle unità di fuoco col centro di direzione del tiro (Missile Monitor): simboli «marked electronically to identify friendly and hostile» | **[A]** per il 1962 | `[FM44-1-62]` §56c (L) |

### 4.2 Correlazione coi piani di volo

| Fatto | Conf. | Fonte |
|---|---|---|
| La correlazione coi piani di volo è un processo del centro che ha la responsabilità dell'identificazione: lì «tracks are established and flight plan correlation performed»; chi non rispetta i limiti dell'ADIZ è dichiarato sconosciuto e identificato a vista | **[A]** per il NORAD del 1962 | `[FM44-1-62]` §30a (L) |
| RFT: i piani di volo passano dal controllo civile alla difesa aerea attraverso un addetto di collegamento; traccia correlata o no | [M] | dossier 36 §3.3 `[FISCHER]`, `[USA-TACS]` |
| RFT, 16/7/1970: i dati del piano di un volo civile erano stati passati alla centrale della difesa aerea, ma la stazione che guidava i caccia non ne teneva conto: quasi-collisione presso Fulda | [M] | `[FISCHER]` p. 25 del PDF (L) |
| L'ADMAR della Luftwaffe (dal 1983) fonde sensori civili e militari coi piani di volo e dà un quadro aereo riconosciuto | [B] | ricerca del 05/12, Wikipedia «ADMAR» (S) |
| «Correla col piano di volo» al CRC; 1–3 min | STIMA | 23 §3.10, §3.15; 04 §4.6 |

Nessuna fonte mostra **una batteria** che correla da sola coi piani di volo. Riceve tracce e identità dal battaglione,
e il battaglione le riceve dal CRC.

### 4.3 Chi ha l'autorità d'identificare

| Fatto | Conf. | Fonte |
|---|---|---|
| I criteri d'ostilità sono «used by echelons having identification authority»; li promulgano i comandanti dei comandi unificati | **[A]** | `[FM44-1-2]` p. 9-3 (L) |
| Misure supplementari possono «delegate identification authority» | **[A]** | `[FM44-1-2]` p. 9-5 (L) |
| «Authority to disseminate a track as hostile» è prescritta dal comandante di teatro | **[A]** per il 1962 | `[FM44-1-62]` §50a (L) |
| **Centralizzato**: un livello superiore autorizza ogni ingaggio. **Decentrato**: il modo normale in guerra. **Autonomo**: solo dopo aver perso tutte le comunicazioni | **[A]** | `[FM44-1-2]` p. 9-3 (L); 30 §8.1 |
| Il RADC sta di norma al livello del CRC; l'Esercito può solo rendere più restrittivo lo stato delle armi | [A] | 30 §8.1 `[FM44-3]` `[FM44-1-2]` |
| Patriot: le regole d'ingaggio le fissa di norma l'aviazione, che vuole un'identificazione positiva d'ostilità; la batteria dipende dai livelli superiori per averla, e i collegamenti si saturano | [A] (1993) | `[OTA-93]` p. 56 (L) |
| Nel 1993 erano «currently underway» le prove per mandare l'identificazione **fino alle singole batterie**, così che missili e caccia lavorino nella stessa zona | [A] (1993) | `[OTA-93]` p. 50 (L) |

### 4.4 Un ufficiale di batteria poteva ingaggiare un'eco senza IFF a 200 km che la rete dava per amica?

**No.** Le ragioni, dalla più forte:
1. **Fisica.** Il missile arriva a 40 km in quota (04 §2.3) e il PAR mostra fino a 100–120 km. A 200 km non c'è niente
   da ingaggiare e niente sullo schermo **[M]**.
2. **Stato delle armi.** In pace vale WEAPONS HOLD: niente fuoco salvo autodifesa **[A]** (04 §4.6, 30 §8). In WEAPONS
   TIGHT serve un'identificazione positiva d'ostilità secondo i criteri **[A]** `[FM44-1-2]` p. 9-4. Un'eco che la rete
   dà per amica non lo è.
3. **Catena.** In modo centralizzato l'ingaggio lo autorizza il livello superiore **[A]**. In modo decentrato la batteria
   sceglie, ma dentro le regole e con la scena che il battaglione le manda: lo stesso quadro che dice «amico» **[A]**
   `[FM44-1-2]`; `[FM44-1-62]` §36a.
4. **WEAPONS FREE.** In guerra si spara su ciò che non è «positively identified as friendly». La definizione non dice
   chi debba identificarlo. Un'identità d'amico venuta dal CRC per ATDL è un'identificazione che la batteria ha sullo
   schermo: leggerla come «amico» è la lettura naturale, ma **[B]**, deduzione. Resta il caso del collegamento caduto
   (modo autonomo): lì la batteria vede solo il proprio IFF.

---

## 5. Domanda 4: la procedura d'identificazione

### 5.1 I fatti

**Stati delle armi** **[A]** `[FM44-1-2]` p. 9-4 (identici in 30 §8.1):
- **Weapons free**: «fire at any aircraft not positively identified as friendly».
- **Weapons tight**: «fire only at aircraft positively identified as hostile according to the prevailing hostile
  criteria».
- **Weapons hold**: «do not fire except in self-defense or in response to a formal order».
- Negli annessi d'esempio lo stato iniziale è **TIGHT** **[A]** `[FM44-1-2]` pp. 8-13, 8-17 (pagine stimate).

**Criteri d'ostilità.** Regole di base dei comandanti; esempio d'annesso: «Any aircraft engaging friendly elements in
sight» **[A]** `[FM44-1-2]` p. 9-3 e annesso J. Per Chaparral e Vulcan i criteri sono visivi (attacca, contrassegni
nemici). In WEAPONS TIGHT un aereo basso e veloce che non si identifica e non attacca **si segue e non s'ingaggia**
**[A]** (30 §8.1, `[FM44-3]`). I criteri d'ostilità NATO del 1986 per la Germania **non sono stati trovati**.

**L'IFF dice solo «amico».**
- «Response to a reliable IFF interrogation system is positive evidence that the target is a friend, but lack of
  response is not positive evidence that it is an enemy» **[A]** `[OTA-93]` p. 38.
- Difesa d'area: chi difende un'area grande assume che uno sconosciuto «might be friendly unless some positive evidence
  is available to show that it is hostile». Chi difende un punto, una portaerei per esempio, assume il contrario
  **[A]** `[OTA-93]` pp. 35–36. La fascia HAWK in Germania è difesa d'area.
- Stinger: se la risposta non è un amico certo, il tiratore «continues tracking and ranging»: segue, non spara **[A]**
  `[FM44-1-2]` p. 1-12.

**Il controllo procedurale.** È la parte che rende lecito il fuoco senza identificazione:
- Gestione positiva (radar, IFF, calcolatori, collegamenti) e gestione **procedurale**: «segmenting airspace» per
  volume, tempo e manovra **[A]** `[FM44-1-2]` p. 9-1.
- «SAMs defend strips of airspace from which all friendly aircraft are excluded; thus, anything entering the zone could
  be considered hostile» (MEZ) **[A]** `[OTA-93]` p. 53.
- Corridoi senza difese attraverso le fasce. Il nemico può scoprirli seguendo gli amici, quindi «the corridors must be
  moved frequently». Fuori dalle MEZ i caccia, e lì i SAM non ingaggiano **[A]** `[OTA-93]` p. 53.
- **MRR e LLTR**: corridoi temporanei definiti dai livelli designati; «The WCS for MRR/LLTR will normally be maintained
  at WEAPONS TIGHT». Le rotte standard degli aerei dell'Esercito, lo stesso per il tratto attivo **[A]** `[FM44-1-2]`
  p. 9-5.
- Zone: FEZ, LOMEZ, SHORADEZ, HIDACZ **[A]** `[FM44-1-2]` p. 9-5.
- La difesa NATO era a strati: caccia davanti, fascia SAM, caccia dietro contro chi passa, difese di punto. Era una
  battaglia di traffico «confused and dense» **[A]** `[OTA-93]` pp. 35–36.
- Procedure di rientro (*return-to-force*) e fasce di quota: **non trovate**.

**In pace sopra la RFT** (dai dossier 23 e 30, con fonte lì):
- ADIZ di 30–50 km, con piano di volo e preavviso di 60 minuti per i civili; Buffer; Brass Monkey per l'amico perso
  verso est **[A]** (23 §2).
- La polizia dell'aria spettava alle tre potenze; la decisione di fuoco in pace va oltre la missione (ore) **[A]**
  (30 §8.1; 23 §3.10).
- Le batterie HAWK erano in WEAPONS HOLD, con una pronta in minuti. «Battle Stations» non fu mai dato fino al 1989
  **[M]** `[VA16-1]`.

### 5.2 Che cosa serviva per dichiarare ostile un'eco senza risposta

| Livello | Che cosa serve | Conf. |
|---|---|---|
| **Pace** | Nulla porta al fuoco. L'eco senza risposta e senza piano è «sconosciuta»: chiamata in guardia, Brass Monkey, caccia d'allarme per l'identificazione a vista; la decisione di fuoco è politica e richiede ore. La batteria la segue, se è nel suo settore | [A] per gli stati; [M] per la sequenza (23 §3.15) |
| **Crisi** (TIGHT) | **Identificazione positiva d'ostilità** secondo i criteri: attacca amici, contrassegni o configurazione nemici visti da un caccia, oppure identità d'ostile data da chi ha l'autorità (CRC/SOC, battaglione). La mancata risposta da sola **non basta** | [A] |
| **Guerra** (FREE nella MEZ) | Basta **non essere identificato come amico** dentro una zona da cui gli amici sono esclusi: qui è la procedura, cioè la posizione, che identifica. Nei corridoi MRR/LLTR resta TIGHT | [A] |

---

## 6. Che cosa vuol dire per il motore

Il caso che ha aperto la ricerca: in una missione la catena I-HAWK abbatte il Prizrak per una traccia senza risposta.
Le fonti dicono che **nessuno dei tre livelli lo permette senza qualcos'altro**. In pace la batteria non spara. In crisi
la mancata risposta non basta. In guerra spara solo se la traccia è in una MEZ e non è identificata come amica da
nessuno, né dal proprio IFF né dalla rete.

**a) Portare l'IFF del PAR alla portata del primario. La fonte la sostiene.**
- L'interrogatore della batteria (TPX-46) ha **almeno 370 km strumentali** e ruota col PAR **[M]**. Nessuna fonte lo
  mette sotto la portata del primario.
- Il valore giusto non è «100 km», che ha fonte solo come portata del PAR. È «non meno di quanto il PAR vede».
  PROPOSTA: l'IFF della batteria risponde dove risponde il primario di PAR o CWAR, entro la linea di vista e il fascio.
- Precisazione: l'IFF sta sull'ICC e serve PAR e CWAR insieme (§3). Se il motore lo tiene sul file del PAR, è una
  comodità di formato, non un fatto.

**b) Dare alla catena NATO la correlazione coi piani di volo del CRC. La fonte la sostiene, nella forma «la batteria
riceve l'identità dal CRC».**
- La correlazione la fa il CRC **[A]**, e l'identità scende al battaglione (TSQ-73, TADIL-B) e alla batteria (ATDL-1)
  **[A]** per l'esercito USA del 1984. In Germania lo stesso schema passa per MCC e BOC **[M]**.
- La batteria non correla: riceve un simbolo d'amico, di ostile o di sconosciuto **[A]**.
- Limiti che vengono dalle fonti: il collegamento non ha riserva, e senza collegamento la batteria va in autonomo e
  vede solo il proprio IFF **[A]**. I dati dall'alto possono arrivare in ritardo quando la scena è affollata **[A]**
  `[OTA-93]` p. 56. Nel 1993 l'identità «fino alla singola batteria» era ancora in prova per far lavorare missili e
  caccia nello stesso volume: nella Guerra fredda la protezione degli amici stava soprattutto nella separazione delle
  zone **[A]** `[OTA-93]` pp. 50, 53.
- PROPOSTA: correlazione al CRC (1–3 min in pace, 23 §3.10), identità alla batteria col ritardo del collegamento
  (15–60 s, 30 §8.2). Perdita del collegamento come evento.

**c) Limitare la portata del secondario solo ai quadri dei centri. La fonte non la sostiene.**
- Nessuna fonte dà al secondario un limite di portata solo per i centri. Le batterie avevano un proprio interrogatore
  con portata strumentale superiore al loro primario **[M]**. Sono i centri a vedere più lontano col primario (TPS-43E,
  E-3), non il secondario della batteria a vedere meno.
- Un secondario corto sui centri contraddirebbe anche il dossier 23 (tracce correlate al CRC). Togliere il limite alle
  batterie e tenerlo ai centri capovolge i fatti.

**Osservazione fuori dalle tre strade (da decidere).** Il PAR del motore vede aerei NATO grandi a 209–219 km perché la
portata si scala con R ∝ σ^¼ da 96 km su 3 m². Ma 100–104 km sono la **portata strumentale** del PAR, cioè lo schermo
(04 §0, avvertenza generale), e i belgi dicono «oltre 120 km» **[M]**. Una traccia del PAR a 210 km non compariva sulla
console. Tagliare il primario del PAR alla sua portata strumentale (STIMA 104–120 km) toglie il caso all'origine, senza
toccare l'IFF. Non è nelle tre strade: lo segnalo perché l'utente decida.

**Che cosa resta senza fonte, e quindi da tenere come STIMA se il motore lo usa:** la portata pratica dell'IFF
dell'HAWK; se le risposte si legavano a PAR, CWAR o entrambi; i criteri d'ostilità NATO del 1986 in Germania; le
procedure di rientro e le fasce di quota; i ritardi reali del collegamento MCC–batteria.

---

## 7. Lacune

- Non trovati in testo: FM 44-90 (*HAWK Battalion Operations*, 1977) e i manuali di battaglione o batteria dell'I-HAWK
  sull'impiego; TM con lo schema dell'IFF della PIP II; regole d'ingaggio e criteri d'ostilità NATO o AAFCE del 1986.
- Non letti (siti che rifiutano o file troppo grandi): globalsecurity.org (pagine HAWK, FM 44-85 app. B, FM 100-103);
  FM 3-01 e FM 44-100 da irp.fas.org; Werrell 1988; Romanych e Scott, *The HAWK Air Defense Missile System*, solo
  l'estratto di un riassunto.
- Senza esito: la portata pratica dell'IFF di una batteria; la sincronia dell'IFF con PAR o CWAR nel dettaglio; casi di
  fuoco amico di SAM NATO in Germania negli anni '80 (anche 30 §8.1); corridoi reali della fascia HAWK nel 1986.
- Due testimoni del 412L non concordano: Reed (1999) dice che il BOC senza collegamento andava in autonomo; Pfeiffer
  (1974–77) che le batterie non avevano il modo autonomo. Coprono anni e situazioni diverse.

---

## 8. Fonti

| Sigla | Fonte | Dove |
|---|---|---|
| `[FI-TPX46]` | Forecast International, *TPX-46(V)*, giugno 2004 (archivio 6/2005) | https://www.forecastinternational.com/archive/disp_pdf.cfm?DACH_RECNO=716 (L) |
| `[FI-HAWK]` | Forecast International, *MIM-23A HAWK / MIM-23B Improved HAWK*, aprile 2002 (archivio 2/2003) | https://www.forecastinternational.com/archive/disp_old_pdf.cfm?ARC_ID=1090 (L) |
| `[RT-TPX46]` | Radartutorial, scheda AN/TPX-46(V) | https://www.radartutorial.eu/19.kartei/14.ssr/karte007.en.html (L) |
| `[TB-43-0133]` | TB 43-0133, scheda AN/TPX-46(V) | https://radiosets.tpub.com/TB-43-0133/TB-43-01330147.htm (L) |
| `[TM-IHAWK]` | TM 9-1425-525-12-4, *Operator and Organizational General Maintenance for the Improved HAWK Guided Missile System*, agosto 1972 con modifiche 1–5 (la pagina citata porta l'intestazione TM 9-1425-525-34, C4) | https://www.liberatedmanuals.com/TM-9-1425-525-12-4.pdf (L, OCR) |
| `[FM44-1-2]` | US Army FM 44-1-2, *Air Defense Artillery Reference Handbook*, 15/6/1984 | https://archive.org/details/fm-44-1-2-84-ada-reference (L, testo intero; pp. 8-13 e 8-17 stimate) |
| `[FM44-1-62]` | US Army FM 44-1, *U.S. Army Air Defense Employment*, 26/7/1962 | https://ed-thelen.org/FM44-1.pdf (L, OCR) |
| `[FM3-01.11]` | US Army FM 3-01.11, *ADA Reference Handbook*, 31/10/2000 | https://documents.theblackvault.com/documents/fieldmanuals/fm301112000.pdf (L) |
| `[OTA-93]` | Office of Technology Assessment, *Who Goes There: Friend or Foe?*, OTA-ISC-537, giugno 1993 | https://www.airandspaceforces.com/PDF/DocumentFile/Documents/2005/Fratricide_OTA_060193.pdf (L) |
| `[VA16-1]` `[VA16-2]` | L. Schmitz, ufficiale di batteria belga, «The Hawk batteries», parti 1–4 (fatti 1988–89) | https://www.16va.be/hawk_eng_part1.html … part4 (L) |
| `[MISS-IHAWK]` | missilery.info, «SAM Improved Hawk (MIM 23B)» | https://en.missilery.info/missile/ihawk (L) |
| `[UAG-ADA2]` | usarmygermany.com, panoramica della contraerea USAREUR (2): testimoni Moriarty, Pfeiffer, Reed, Brandt; notiziario del 32nd AADCOM, ottobre 1981 | https://www.usarmygermany.com/Units/Air%20Defense/USAREUR_ADA%20Overview%202.htm (L fino a ~40 000 caratteri, resto S) |
| `[UAG-TACS2]` | usarmygermany.com, TACS (2), con l'ADA Bulletin dell'estate 1984 | https://www.usarmygermany.com/USAFE%20TACS%202.htm (L) |
| `[FISCHER]` | F. W. Fischer, *Tatort Süddeutschland – Militärische Flugsicherung in der Zeit des Kalten Krieges*, 2024 | https://www.luftfahrt-bibliothek.de/literatur/buch-tatort-sueddeutschland-flugsicherung-im-kalten-krieg.pdf (L) |
| `[WP-HAWK]` | Wikipedia, «MIM-23 Hawk» (tabella da Jane's) | https://en.wikipedia.org/wiki/MIM-23_Hawk (L in parte, S il resto) |
| `[SCR-HAWK]` | «MIM-23 HAWK Radar Subsystem Overview», Scribd | https://www.scribd.com/document/960929491/Radar-Hawk-System (S) |
| `[FM44-3]` | US Army FM 44-3, Chaparral/Vulcan, 1977 con modifica 2 del 1981 | via dossier 30 |
| dossier 04 | §0, §2.3, §4.1–4.6 | questo repository |
| dossier 23 | §2, §3.10, §3.15 | questo repository |
| dossier 30 | §8.1, §8.2 | questo repository |
| dossier 36, 38 | correlazione coi piani; guasti dei risponditori | questo repository |

**Date, numeri e citazioni vanno ricontrollati sull'originale** prima di farne testo di gioco o di manuale. Parte delle
fonti è stata letta attraverso uno strumento che riassume, e due PDF solo attraverso l'OCR.
