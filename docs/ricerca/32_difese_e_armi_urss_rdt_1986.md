# 32 — Difese e armi amiche: GSVG e RDT di fronte al Fulda Gap, 1983–89 (dossier per «Prizrak»)

*Ricerca A4 del programma «armi, balistica e danno» (`docs/07_progetto_armi_e_balistica.md` §6), dell'8/11/2026. Sola
ricerca: nessun codice e nessun file di `data/` toccati. Serve al nodo 80 (difese e armi amiche) e, per le armi in
comune, ai nodi 73, 74, 77 e 79.*

> **Livello di dettaglio.** È quello di un simulatore di gioco (07 §2): dati storici aperti, formule di dominio
> pubblico, valori di gioco dichiarati. Nessun dato classificato, nessuna procedura d'impiego reale. Dove la fonte non
> c'è, il valore è **STIMA** o **PROPOSTA DI GIOCO**, scritto accanto al numero.

---

## 0. Convenzioni

- **Confidenza**: **[A]** fonte primaria o due fonti indipendenti concordi; **[M]** una fonte affidabile, o conoscenza
  consolidata; **[B]** fonte debole, fonti in conflitto, deduzione. **STIMA** = valore di gioco calcolato o scelto da noi;
  **PROPOSTA DI GIOCO** = scelta di progetto; **CALCOLO** = conto fatto qui da dati citati; **FINZIONE** = elemento
  inventato coerente col progetto.
- **Sigle delle fonti** tra apici inversi (es. `[FRR51]`): elenco con indirizzi al §12. «Dossier 13 §4.2» rimanda a
  dati e fonti già in quel dossier.
- **Bande radar**: lettere NATO, come nel dossier 13; se la fonte usa le lettere IEEE lo dico.
- **Anno di riferimento**: il 1986 della fetta verticale. Quando un dato cambia nella finestra 1983–89, do l'anno.
- **Distanze**: CALCOLO sul grande cerchio dalla base Sosna (50,810 N, 10,840 E; dossier 26).

### 0.1 Che cosa cambia rispetto a quel che sapevamo

Quattro fatti nuovi, trovati in questa ricerca, correggono il catalogo o il motore. Li metto qui perché pesano su
tutto il resto.

1. **La 18ª brigata contraerea di Gotha nel 1986 ha il Buk, non il Krug.** Krug dal 1974 al 1985, poi **Buk dal 1985,
   prima brigata in Germania**; nel 1985 nasce il 923° battaglione `[WW2DK-18]` **[M]**. Il motore ha `KRUG_GOTHA` e
   `KRUG_SONDERSHAUSEN` in `data/traffico_aereo/militari.toml`: per il 1986 sono sbagliati (§2.3).
2. **Davanti a Fulda, nel 1986, la RDT ha un reggimento S-75 e nient'altro di territoriale.** È il **FRR-51** di
   Sprötau con quattro battaglioni **FRA-511…514**; la 51ª brigata nasce solo l'**1/12/1988**, e i numeri 5121…5125
   sono di quell'anno `[FRR51-STORIA]` `[FRR51-5121]` **[M]**. Gli S-200 di Eckolstädt (FRAG-511) e l'S-75 di
   Wormstedt (FRA-5125) **non sono mai stati operativi**: dovevano entrare nel DHS l'1/12/1990 `[FRR51-511]`
   `[FRR51-5125]` **[M]**. Il catalogo (`data/luoghi/luoghi.toml`) usa i nomi del 1988 e mette Eckolstädt fra i siti
   attivi (§2.4).
3. **In pace il fuoco lo apre solo un sovietico.** Per l'accordo del 1964, il sistema di servizio (DHS) è guidato dal
   comandante del GSVG; l'autorità di aprire il fuoco su chi viola lo spazio aereo spetta ai rappresentanti sovietici,
   e le norme della NVA non prevedono armi contro aerei civili `[DEWIKI-DHS]` **[M]** (già nel dossier 23 §3.13). È il
   meccanismo storico che protegge il Prizrak in pace (§8).
4. **Una risposta IFF giusta blocca il lancio.** In alcuni interrogatori Kremniy-2 dei complessi missilistici, una
   risposta corretta **bloccava il circuito di lancio**, proprio per non colpire i propri aerei `[DEWIKI-KREM]` **[M]**.
   È il fondamento di una regola semplice e giusta per il gioco (§7.3).

---

## 1. Il quadro: chi difende il cielo di Turingia nel 1986

Due reti amiche si sovrappongono sopra la base del Prizrak e sulla strada per il confine:

| Rete | Chi | Che cosa ha nel settore | Chi comanda il fuoco | Conf. |
|---|---|---|---|---|
| **Difesa aerea delle truppe sovietiche** (ПВО СВ) | 8ª armata della Guardia (Nohra): 18ª brigata, 4 reggimenti contraerei di divisione, batterie dei reggimenti | Buk, Kub, Osa, Strela-10, Shilka, spalleggiabili | il capo della difesa aerea d'armata e, sotto, i comandanti di divisione e reggimento; in pace il posto comando centrale di Wünsdorf | [M] `[8GA]` `[WW2DK-18]` |
| **Difesa aerea sovietica in RDT** | 16ª armata aerea: 61° corpo caccia della Guardia (Wittenberg) con la 6ª divisione mista (Merseburg) e la 126ª (Zerbst); radar dei reggimenti radiotecnici | MiG-23ML/MLD, MiG-29 dal 1986–88, radar P-18, P-37, P-14 | **posto comando centrale della difesa aerea sovietica in RDT, Wünsdorf** | [M] `[DEWIKI-DHS]` |
| **LSK/LV della NVA** | 1ª divisione di difesa aerea (Cottbus, posto comando GS-31 a Kolkwitz): FRR-51 (S-75), FuTB-51 (radar), JG-1, JG-3, JG-7, JG-8 (MiG-21) | S-75 Volkhov, P-18, PRV-13, MiG-21MF/bis | posto comando centrale ZGS-14 di Fürstenwalde, ma **il fuoco lo apre un sovietico** | [M] `[DEWIKI-DHS]` `[DEWIKI-FRT]` |
| **Truppenluftabwehr della NVA** | Distretto militare III (Lipsia): FRR-3 Hohenmölsen (d'armata), FRR-4 Erfurt (4ª motorizzata), FRR-7 Zeithain, FRR-11 Weißenfels | Krug (FRR-3), Kub e Osa nei reggimenti di divisione, Strela-10, Shilka, ZU-23-2, spalleggiabili | la propria catena; nel DHS solo alcuni reparti (il FRR-4 **solo d'inverno**) | [M] `[DEWIKI-TLA]` `[FRR51-DHS]` |
| **Elicotteri e confine** | Mi-24D del KHG-3 nelle compagnie radar; Mi-24 del 336° di Nohra; truppe di confine | razzi, cannone, osservatori | partenza su ordine del posto comando GS-31; in certi casi il capo turno della compagnia radar | [M] `[FRR51-DGS]` `[DEWIKI-DHS]` |

**Densità** (CALCOLO e STIMA, dossier 13 §4): un'armata del GSVG con quattro divisioni schiera ~200–300 armi
contraeree su un fronte di 50–80 km **[B]**. Tutte queste armi sono **amiche**: per il Prizrak, sovietico, il pericolo
non è di essere abbattuto per scelta, ma **per errore**.

**Confronto col lato NATO** (dossier 04). Davanti al V Corpo, a bassa quota, la NATO ha meno armi per chilometro di
fronte: Gepard, Roland, Chaparral, Vulcan, Stinger, e l'I-HAWK sopra. Il lato sovietico è più fitto in basso, più
automatico (Osa e Buk vedono e sparano da soli) e con più armi **senza IFF** (spalleggiabili vecchi, Shilka della NVA).
Ma è anche più centralizzato in pace: nessuno spara senza Wünsdorf.

---

## 2. Schieramento nel settore, 1983–89

### 2.1 Distanze che contano (CALCOLO)

| Dalla Sosna a… | km | Che cosa c'è | Fonte del posto |
|---|---|---|---|
| 915° reggimento contraereo, Ohrdruf | **6,7** | Kub, 39ª motorizzata della Guardia | `[WW2DK-39]` [M] |
| **FRA-513 Seebergen** | **13,3** | S-75 Volkhov della NVA, P-18 e PRV-13 | `[FRR51-5123]` `[DEWIKI-FRT]` [M] |
| 923° battaglione, Gotha-Trügleben | 21,4 | Buk, 18ª brigata | `[WW2DK-18]` [M] (posizione del 1988) |
| FRA-514 Remda | 26,1 | S-75 Volkhov | `[FRR51-5124]` [M] |
| FuTK-513 Breitungen | 37,0 | compagnia radar NVA con **Mi-24D in servizio tutto l'anno** | `[FRR51-DGS]` [M] (posizione del paese [B]) |
| 526° btg Bad Langensalza / 519° Meiningen | 37,9 / 38,1 | Buk | `[WW2DK-18]` [M] |
| 1075° reggimento, Weimar | 39,8 | Kub, 79ª corazzata della Guardia | `[WW2DK-79]` [M] |
| GGS-51 Sprötau | 42,6 | posto comando comune FRR-51 e FuTB-51 | `[DEWIKI-FRT]` [M] |
| FRA-512 Blankenburg (presso Langensalza) | 45,6 | S-75 Volkhov | `[DEWIKI-1LVD]` [M] |
| confine a Vacha / Fulda | 57,6 / 86,8 | | |

**Conseguenza.** La Sosna sta **dentro** il raggio del Kub di Ohrdruf e di un S-75 della NVA. Ogni decollo e ogni
atterraggio avvengono sotto gli occhi di un P-18 metrico, che vede il Prizrak meglio di qualsiasi radar NATO (dossier 13
§5). Il fuoco amico al decollo è il primo rischio del gioco, prima ancora del confine.

### 2.2 Le divisioni dell'8ª armata e i loro reggimenti contraerei

| Divisione | Sede | Reggimento contraereo | Sistema | Conf. |
|---|---|---|---|---|
| 39ª motorizzata della Guardia | Ohrdruf | 915°, Ohrdruf | **Kub** | [M] `[WW2DK-39]` (dotazione del 1990) |
| 27ª motorizzata della Guardia (dal 1983) | Halle | 286° della Guardia, Halle | **Osa** | [M] `[WW2DK-27]` (dotazione del 1990) |
| 57ª motorizzata della Guardia | Naumburg | 901°, Naumburg | **Kub** | [M] `[WW2DK-57]` (dotazione del 1990) |
| 79ª corazzata della Guardia | Jena | 1075°, Weimar | **Kub** | [M] `[WW2DK-79]` (dotazione del 1990) |

Le dotazioni vengono dagli inventari del trattato CFE (1990). **Che fossero le stesse nel 1986 è una deduzione [B]**:
nessuna fonte trovata segnala cambi fra il 1983 e il 1990. La 27ª entra nell'armata nel maggio 1983 al posto della 20ª
`[8GA]` **[M]**.

**Organico di un reggimento di divisione** (FM 100-2-3, 1991) `[FM100-2-3]` **[M]**:
- **Kub**: 20 lanciatori 2P25 in **5 batterie**; ogni batteria ha 4 lanciatori da 3 missili, **un radar 1S91** e
  **2 trasportatori-caricatori** da 3 missili; al reggimento il radar di scoperta P-40 «Long Track» e un altimetro.
  **Tre batterie a ~5 km dietro la linea, due ~10 km più indietro** a coprire i buchi.
- **Osa**: 20 veicoli 9A33 in 5 batterie da 4, più **10 veicoli di rifornimento** con gru; radar «Land Roll» a bordo.
- **Batteria contraerea di ogni reggimento carri o motorizzato**: **4 Strela-1 o Strela-10** e **4 Shilka**; in
  certi reggimenti (fine anni '80) un battaglione con 6 Tunguska e 6 BMP-2 con spalleggiabili `[FM100-2-3]` **[M]**.
- **Ogni battaglione motorizzato**: un plotone di **9 tiratori** con spalleggiabili su 3 veicoli, una squadra da 3 per
  compagnia; ogni tiratore porta un missile, altri **4 per veicolo** `[FM100-2-3]` **[M]**.

### 2.3 Brigate contraeree d'armata e di fronte del GSVG

Fonte comune: le pagine di Michael Holm `[WW2DK-…]` **[M]** (ricercatore serio, fonti russe; una sola fonte).

| Brigata | Sede | Armata | Sistema nel 1986 | Cambi nella finestra |
|---|---|---|---|---|
| **18ª** | **Gotha** (Arnstadt fino al 1984) | **8ª della Guardia** | **Buk** | Krug 1974–85, **Buk dal 1985** (prima in Germania) |
| 53ª | Altenburg | 1ª corazzata della Guardia | Krug, poi **Buk dall'1/11/1986** | 1578° battaglione nato nel novembre 1986 |
| 61ª | Staats | 2ª corazzata della Guardia | Krug | Buk dal 1988 |
| 67ª | Elstal (Gotha fino al 16/6/1984!) | 20ª della Guardia | Krug | Buk dal 1987 |
| 49ª della Guardia | Planken | 3ª d'assalto | Krug (Krug-M2? dal 1979) | Buk dall'ottobre 1987 |
| 133ª della Guardia | Jüterbog | **fronte** | Krug | S-300V solo nel 1997 |
| 202ª | Magdeburgo | **fronte** | Krug | S-300V dall'agosto–dicembre 1989 (convertita a Orenburg) |

**Battaglioni della 18ª brigata**: nel 1980 Meiningen (519°), Arnstadt (520°), Saalfeld (526°); nel **1988 Meiningen
(519°), Mühlhausen (520°), Bad Langensalza (526°), Gotha-Trügleben (923°)**, con le coordinate `[WW2DK-18]` **[M]**. Per
il 1986 propongo la disposizione del 1988 (**[B]**: il 923° nasce nel 1985; quando si spostino gli altri due non è
detto).

**Organico di una brigata Krug** (FM 100-2-3): 27 lanciatori 2P24 da 2 missili, 9 radar 1S32, 5 radar P-40 e un
altimetro; 3 battaglioni da 3 batterie; per ogni batteria 3 lanciatori, un 1S32 e un caricatore; tre batterie ~10 km
dietro le forze avanzate, le altre in una fascia a ~25 km dal fronte `[FM100-2-3]` **[M]**. La brigata Buk ha
un'organizzazione diversa, non descritta `[FM100-2-3]`.

**Modifiche proposte al motore (per il nodo 80, non fatte qui)**:
- `KRUG_GOTHA` → **Buk, Gotha** (923° btg, 50,957 N 10,642 E); `KRUG_SONDERSHAUSEN` → nessun reparto trovato a
  Sondershausen: sostituire con i battaglioni Buk di Bad Langensalza e Meiningen **[M]**.
- Aggiungere il Kub di Naumburg (901°) e l'Osa di Halle (286°) **[M]**.
- Un Krug d'armata resta nel teatro solo per la NVA (FRR-3 di Hohenmölsen, §2.5) e per le brigate di fronte, lontane.

### 2.4 Difesa territoriale della RDT: le Fla-Raketentruppen

**Totali alla fine degli anni '80** (rampe): 48 S-75 Dvina, 174 S-75 Volkhov, 40 S-125, 24 S-200; 12 S-300 arrivati poco
prima della riunificazione e restituiti all'URSS `[DEWIKI-FRT]` **[A]** (concorde col dossier 13 §3.4, `[DEW-LSK]`).

**Davanti a Fulda: il FRR-51 «Werner Lamberz», Sprötau** (1ª divisione di difesa aerea) `[FRR51-*]` **[M]**:

| Battaglione 1986 | Dal 1988 | Posto | Lat / lon | Sistema | Note |
|---|---|---|---|---|---|
| FRA-511 | FRA-5121 | Dietersdorf (Südharz) | 51,520 / 11,056 | S-75 Volkhov | formato nel 1974 come FRA-191 |
| FRA-512 | FRA-5122 | **Blankenburg presso Bad Langensalza** | 51,216 / 10,770 | S-75 Volkhov | ospitava anche un'officina della brigata |
| FRA-513 | FRA-5123 | **Seebergen presso Gotha** | 50,925 / 10,786 | S-75 Volkhov | 13 km dalla Sosna |
| FRA-514 | FRA-5124 | Remda presso Rudolstadt | 50,781 / 11,209 | S-75 Volkhov | |
| — | FRAG-511 | Eckolstädt | 51,040 / 11,625 | S-200 | **mai operativo** (previsto l'1/12/1990) |
| — | FRA-5125 | Eckolstädt (Wormstedt) | 51,033 / 11,584 | S-75 al posto dell'S-125 mai consegnato | **mai operativo** |

Coordinate da de.wikipedia, che le prende dalle carte del FRR-51 `[DEWIKI-FRT]` `[DEWIKI-1LVD]` **[M]**. La pagina
principale scrive Remda a 50,44 N, la carta della divisione a 50,781 N: vale la seconda (Remda è a 50,76 N) **[M]**.

**Correzioni al catalogo** (per il nodo 80, non fatte qui):
- in `data/luoghi/luoghi.toml` i FRA si chiamano 5121…5125: per il 1986 sono **FRA-511…514** del **FRR-51**; la
  «51ª brigata contraerea» con comando a Sprötau esiste dal 1/12/1988;
- **FRA 5125 Eckolstädt** va tolto dagli anni 1983–89;
- **Dietersdorf** è a 51,520 / 11,056 (il catalogo ha 51,48 / 10,87, «il paese, ambigua»), **Blankenburg** a 51,216 /
  10,770 (il catalogo ha 50,68 / 11,27, che è Bad Blankenburg: sbagliato) **[M]**.

**Reparti S-75 di mobilitazione** del FRR-51 (S-75 Dvina, solo in guerra): Reichardtswerben, Breitenbach, Werdau,
Stollberg `[FRR51-SIST]` **[M]**. In gioco: compaiono solo nello scenario di guerra, PROPOSTA DI GIOCO.

**Gli altri S-75, S-125 e S-200 della RDT** stanno intorno a Berlino (41ª brigata, Ladeburg), sulla costa (43ª,
Sanitz) e in Lusazia e Meclemburgo (FRR-31, 13, 23) `[DEWIKI-FRT]` **[A]**: tutti a più di 150 km dal settore. Gli S-200
più vicini (FRAG-411 Badingen) sono a nord di Berlino; formati nel 1985, nel DHS dal 1987 secondo una fonte debole
`[P4N-411]` **[B]**. **In Turingia, nel 1986, non c'è un S-125, un S-200 o un S-300.**

**Radar della NVA nel settore** (FuTB-51, Sprötau) `[DEWIKI-1LVD]` **[M]**: compagnie FuTK-511 Sprötau, **512 Steinheid**
(Thüringer Wald), **513 Breitungen** (Werra), **514 Kreuzebra** (Eichsfeld), **515 Lehesten**. Collaborano col radar
sovietico **733ª compagnia di Alperstedt** del 1573° battaglione di Jena `[FRR51-COMPITI]` **[M]**.

### 2.5 Truppenluftabwehr della NVA nel Distretto militare III

`[DEWIKI-TLA]` **[M]** per reparti e sedi; sistemi per reggimento **[B]** (la pagina dà l'elenco dei sistemi della TLA,
non la ripartizione).

| Reggimento | Sede | Divisione | Sistema probabile |
|---|---|---|---|
| FRR-3 «Kurt Kresse» | Hohenmölsen | d'armata | **Krug** [B] (il Krug della TLA sfila nel 1988 `[DEWIKI-TLA]`) |
| FRR-4 «Hermann Danz» | **Erfurt** | 4ª motorizzata | Kub o Osa [B]; **nel DHS solo d'inverno** `[FRR51-DHS]` [M] |
| FRR-7 | Zeithain | 7ª corazzata | Kub o Osa [B] |
| FRR-11 | Weißenfels | 11ª motorizzata | Kub o Osa [B] |

La NVA riceve **41 Osa fra il 1981 e il 1985** `[ENWIKI-OSA]` **[M]**. Nella TLA ci sono anche Strela-1, Strela-10,
Shilka, ZU-23-2, S-60, ZSU-57-2, ZPU-2/4, Strela-2 e **Igla-1** `[DEWIKI-TLA]` **[M]**.

### 2.6 Caccia della difesa nel settore (sintesi; basi e tipi nel dossier 23 §3.12)

| Reparto | Base | Tipo nel 1986 | Ruolo | Conf. |
|---|---|---|---|---|
| 73° IAP della Guardia (6ª div.) | Köthen | MiG-23MLD | coppia di turno; il più vicino del sud | [M] `[D23]` |
| 85° IAP della Guardia (6ª div.) | Merseburg | MiG-23M/ML, MiG-29 dal 1988 | | [M] `[D23]` |
| 35° IAP (126ª div.) | Zerbst | MiG-23M | turno storico | [M] `[D23]` |
| 31° IAP della Guardia, 833° IAP | Falkenberg, Altes Lager | MiG-23M, MiG-23MLD | | [M] `[D23]` |
| 33° IAP (16ª div.) | Wittstock | **MiG-29 dal gennaio 1986**, primo in RDT | | [M] `[D23]` |
| 787° IAP | Finow | MiG-25PD, MiG-23ML | contro l'SR-71 («Jastreb») | [M] `[D23]` |
| **JG-1** (NVA) | Holzdorf | MiG-21 (PF, SPS, MF) | turno DHS | [M] `[DEWIKI-JG1]` |
| **JG-3** (NVA) | Preschen | MiG-21MF; **MiG-29 dal 1988** | turno DHS | [M] `[DEWIKI-JG3]` `[ENWIKI-LSK]` |
| JG-7, JG-8 (NVA) | Drewitz, Marxwalde | MiG-21MF | | [M] `[DEWIKI-1LVD]` |
| JG-9 (NVA, nord) | Peenemünde | MiG-23MF/ML | fuori settore | [M] `[ENWIKI-LSK]` |

**Su-27**: nessuno nel GSVG nella finestra; in Polonia solo nel 1990 (dossier 13 §2.1) **[M]**. Fuori gioco per il
settore. **MiG-31**: solo nella PVO dell'URSS **[M]**.

---

## 3. Armi delle difese a terra, nel formato di `data/armi`

Ogni blocco segue `data/armi/FORMATO.md`. Regole comuni, valide per tutti i blocchi:

- **Resistenza** (`cd_mach`, `cd`): forma tipica di un missile (picco transonico, discesa supersonica) **STIMA [B]**,
  da tarare con `python3 -I tools/armi/traiettorie.py` sui tempi e sulle portate pubblicate, come per il MIM-23B
  (`data/armi/mim23b.toml`). I Cd «da manuale» danno portate corte: il MIM-23B ha richiesto Cd tarati più bassi.
- **Spinte e durate**: dove la fonte dà le durate le uso; le spinte sono **STIMA [B]** dall'incremento di velocità
  pubblicato (Δv ≈ F·t/m medio più resistenza). La massa cala lineare su tutta la combustione, come fa il motore.
  **Gli stadi che si staccano** (S-75, S-125, Krug, S-200) non sono nel formato: la massa vuota è quella dello stadio
  che resta, e la caduta del primo stadio è un oggetto a parte (PROPOSTA per il nodo 73).
- **Guida**: il formato ha `sar`, `laser`, `comando`, `nessuna`. Servono **`ir`** (Strela, Igla, R-60, R-73) e
  **`comando_sar`** (Krug: comando e poi autoguida semiattiva finale). PROPOSTA per i nodi 77 e 80.
- **Navigazione** N′ = 3–4 (dossier 06 §7.1, legge [A]; valore STIMA). **g_max, coni, ritardi**: STIMA [B] salvo nota.
- **Testata**: massa TNT equivalente con lo stesso CALCOLO del dossier 16 §2.2 (esplosivo C, rapporto C/M, Fisher, RE),
  ipotesi [B]. Contro gli aerei contano le schegge: la letalità sta in `data/danni/prizrak.toml` (dossier 31, A3).
- **Raggio della spoletta**: STIMA [B] dove non detto; dossier 06 §7.5 dà 10–20 m per i SAM medi.

### 3.1 9M38 / 9M38M1 — Buk e Buk-M1 (SA-11 «Gadfly»), 18ª brigata dal 1985

Buk accettato nel 1980, **Buk-M1 nel 1983** `[ENWIKI-BUK]` **[M]**; quale dei due avesse la 18ª nel 1985 non è detto
**[B]**: propongo il Buk-M1 (il più diffuso dal 1983), PROPOSTA DI GIOCO. Missile semiattivo; ogni lanciatore-radar
9A310 ha il suo radar di tiro 9S35 «Fire Dome» (bande H/I) e può lavorare da solo; scoperta col 9S18 «Tube Arm» o
9S18M1 «Snow Drift»: 85 km, un aereo a 100 m da 35 km `[ENWIKI-BUK]` **[M]**.

```toml
nome = "9M38M1"
tipo = "missile"
massa_kg = 690.0                 # [M] `[ENWIKI-BUK]` (690–715 kg secondo la versione)
massa_vuota_kg = 400.0           # STIMA [B]: ~290 kg di propellente, frazione 0,42
diametro_m = 0.40                # [M] conoscenza consolidata (400 mm)
lunghezza_m = 5.55               # [M] `[ENWIKI-BUK]`
cd_mach = [0.0, 0.8, 1.0, 1.2, 2.0, 3.0]
cd = [0.30, 0.32, 0.45, 0.32, 0.22, 0.18]   # STIMA [B], da tarare
# Motore a doppia spinta, ~15 s in tutto: STIMA [B] sulla ripartizione; velocità massima ~M 3 [M] `[ENWIKI-BUK]`
[[fasi]]
durata_s = 4.0
spinta_n = 95000.0               # STIMA [B]
[[fasi]]
durata_s = 11.0
spinta_n = 18000.0               # STIMA [B]
[guida]
tipo = "sar"                     # semiattiva, inerziale a metà strada [M] `[ENWIKI-BUK]`
navigazione = 4.0                # STIMA [B]
g_max = 19.0                     # STIMA [B]; una fonte cita 24 g, forse per una versione dopo [B] `[ENWIKI-BUK]`
cercatore_cono_deg = 45.0        # STIMA [B]
ritardo_guida_s = 1.0            # STIMA [B]
portata_min_m = 3300.0           # Buk-M1 3,3–35 km [M] (FM 100-2-3: 30 km obliqui per il Buk)
portata_max_m = 35000.0
quota_min_m = 15.0               # [M] conoscenza consolidata (15 m–22 km)
quota_max_m = 22000.0
tempo_volo_max_s = 60.0          # STIMA [B]
[testata]
tipo = "frammentazione"
massa_esplosivo_kg = 33.0        # CALCOLO [B]: 70 kg [M] `[ENWIKI-BUK]`, C ≈ 30 kg, Fisher, RE 1,1
spoletta = "prossimita"          # radar [M] `[ENWIKI-BUK]`
raggio_spoletta_m = 17.0         # STIMA [B]
```

Tempo di reazione del Buk: **22 s** per il sistema di terra (valore comunemente citato) **[B]**; il dato della pagina
(10–19 s) riguarda la versione navale «Uragan» `[ENWIKI-BUK]`.

### 3.2 3M9M3 — 2K12 Kub-M3 (SA-6 «Gainful»), reggimenti 915°, 901°, 1075°

Versioni e date (tabella di `[ENWIKI-KUB]` **[M]**): Kub 1967 (6–22 km, 100–7000 m), Kub-M1 1973 (4–23 km, 80–8000 m),
**Kub-M3 1976 (4–25 km, 20–8000 m, reazione 22–24 s)**, Kub-M4 1978 (4–24 km, 30–14 000 m, reazione 24 s, due
bersagli). Velocità massima del bersaglio M 1,75 (Mach 2 di fronte, 1 in coda in un'altra fonte). Il 1S91 «Straight
Flush» scopre a 75 km, illumina e guida da 28 km; ~50 km contro un F-4; ha un **interrogatore IFF** e un canale ottico
`[ENWIKI-KUB]` **[M]**. Interrogatore: **1S51** (Kremniy-2M) `[DEWIKI-KREM]` **[M]**.

```toml
nome = "3M9M3"
tipo = "missile"
massa_kg = 599.0                 # [A] `[ENWIKI-KUB]` (599 kg; 630 kg nella tabella delle versioni)
massa_vuota_kg = 360.0           # STIMA [B]: carica di spinta e generatore del ramjet ~240 kg
diametro_m = 0.335               # [M] conoscenza consolidata
lunghezza_m = 5.80               # [A] `[ENWIKI-KUB]`
cd_mach = [0.0, 0.8, 1.0, 1.2, 2.0, 3.0]
cd = [0.32, 0.34, 0.50, 0.38, 0.26, 0.22]   # STIMA [B], da tarare
# Spinta forte a propellente solido nella camera, poi statoreattore nella stessa camera (9D16K) [M] `[ENWIKI-KUB]`.
# Durate: STIMA [B] (3–6 s di spinta forte e ~20 s di ramjet sono i valori comuni). Velocità massima M 2,8 [M].
[[fasi]]
durata_s = 4.0
spinta_n = 80000.0               # STIMA [B]
[[fasi]]
durata_s = 20.0
spinta_n = 20000.0               # STIMA [B]
[guida]
tipo = "sar"                     # semiattiva, illuminatore a onda continua del 1S91 [M] `[FM100-2-3]`
navigazione = 4.0
g_max = 18.0                     # STIMA [B]
cercatore_cono_deg = 40.0        # STIMA [B]
ritardo_guida_s = 1.0            # STIMA [B]
portata_min_m = 4000.0           # Kub-M3 [M] `[ENWIKI-KUB]`
portata_max_m = 25000.0
quota_min_m = 20.0
quota_max_m = 8000.0
tempo_volo_max_s = 70.0          # «tempo di volo fino a 70 s» [M] `[ENWIKI-KUB]`
[testata]
tipo = "frammentazione"
massa_esplosivo_kg = 22.0        # CALCOLO [B]: 56–59 kg [M] `[ENWIKI-KUB]`, C ≈ 20 kg, RE 1,1
spoletta = "prossimita"          # a contatto e di prossimità [M]
raggio_spoletta_m = 10.0         # STIMA [B]
```

Il motore ha già `data/radar/1s91.toml`. **Nota sul file**: dice `banda = "G"` con `f_ghz = 8.0`; nelle lettere NATO
8 GHz è banda **H/I** (G = 4–6 GHz). La fonte dice «G/H» `[ENWIKI-KUB]`: la frequenza va scelta in coerenza, oggi è
incoerente **[M]**.

### 3.3 9M33M3 — 9K33 Osa-AKM (SA-8 «Gecko»), 286° reggimento di Halle

Osa 1971–72, **Osa-AK 1975** (6 missili in contenitori), **Osa-AKM 1980** (9M33M3) `[ENWIKI-OSA]` **[M]**. Veicolo
autonomo: scoperta in banda H (~30 km), radar di tiro in banda J (20–25 km), due antenne di comando in banda I per
guidare **due missili su frequenze diverse**, telecamera per la scorta ottica `[FM100-2-3]` **[M]**. Reazione **~26 s**
dalla scoperta al lancio; probabilità di uccisione 0,55–0,85 per l'AK e l'AKM; velocità del bersaglio fino a M 1,6
`[ENWIKI-OSA]` **[M]**. Interrogatore **1S51** `[DEWIKI-KREM]` **[M]**; la maggior parte degli AKM ha l'antenna IFF
`[ENWIKI-OSA]` **[M]**.

```toml
nome = "9M33M3"
tipo = "missile"
massa_kg = 170.0                 # [M] `[ENWIKI-OSA]` (altre fonti 126–130 kg: [B])
massa_vuota_kg = 110.0           # STIMA [B]
diametro_m = 0.21                # [M] conoscenza consolidata
lunghezza_m = 3.158              # [M] `[ENWIKI-OSA]`
cd_mach = [0.0, 0.8, 1.0, 1.2, 2.0, 3.0]
cd = [0.35, 0.37, 0.55, 0.45, 0.32, 0.28]   # STIMA [B]
# Doppia spinta; il mantenimento brucia 15 s [M] `[ENWIKI-OSA]`; M 2,4 medio, punta ~M 3 [M]
[[fasi]]
durata_s = 2.0
spinta_n = 30000.0               # STIMA [B]
[[fasi]]
durata_s = 15.0
spinta_n = 4000.0                # STIMA [B]
[guida]
tipo = "comando"                 # comando radio sulla linea di mira [M] `[ENWIKI-OSA]`
navigazione = 3.0                # per il comando: guadagno della legge di gioco, STIMA
g_max = 20.0                     # STIMA [B]
cercatore_cono_deg = 0.0         # nessun cercatore: segue il fascio di tiro
ritardo_guida_s = 0.5            # STIMA [B]
portata_min_m = 1500.0           # [M] dossier 13 §4.2 (1,5–10 km); una fonte dà 15 km per l'AKM [B] `[ENWIKI-OSA]`
portata_max_m = 10000.0
quota_min_m = 25.0               # [M] dossier 13 (25 m–5 km); FM 100-2-3: 10–12 000 m [B]
quota_max_m = 5000.0
tempo_volo_max_s = 30.0          # STIMA [B]
[testata]
tipo = "frammentazione"
massa_esplosivo_kg = 6.0         # CALCOLO [B]: 15 kg [M] `[ENWIKI-OSA]`
spoletta = "prossimita"          # a contatto e di prossimità [M]
raggio_spoletta_m = 5.0          # STIMA [B]
```

Le fonti sulla quota massima e sulla portata dell'AKM sono in conflitto (5 km contro 12 km; 10 km contro 15 km): per il
gioco valgono i valori più bassi, quelli del dossier 13, PROPOSTA DI GIOCO coerente con la regola dei limiti reali.

### 3.4 9M37M — 9K35 Strela-10M2 (SA-13 «Gopher»), batterie di reggimento

Strela-10 1976; il 9M37 sostituito presto dal **9M37M** (autopilota migliore); il **9M333** arriva con lo Strela-10M3,
**1989** (dossier 13) **[B]**. Cercatore a due canali (fotocontrasto e IR); spoletta a contatto e ottica; telemetro
radar 9S86 «Snap Shot» per sapere quando il bersaglio è in portata; rilevatori passivi di emissioni sul veicolo del
capo plotone; **interrogatore 1RL246** `[ENWIKI-S10]` `[FM100-2-3]` `[DEWIKI-KREM]` **[M]**. Nessuna emissione prima del
lancio, salvo il telemetro: l'SPO-15 non lo vede (dossier 13).

```toml
nome = "9M37M"
tipo = "missile"
massa_kg = 41.0                  # [M] `[ENWIKI-S10]`
massa_vuota_kg = 28.0            # STIMA [B]
diametro_m = 0.12                # [M] conoscenza consolidata
lunghezza_m = 2.19               # [M] `[ENWIKI-S10]`
cd_mach = [0.0, 0.8, 1.0, 1.2, 2.0]
cd = [0.40, 0.42, 0.60, 0.50, 0.38] # STIMA [B]
[[fasi]]
durata_s = 3.0                   # STIMA [B]
spinta_n = 9000.0                # STIMA [B]: ~517–550 m/s a fine spinta [M] `[ENWIKI-S10]`
[guida]
tipo = "ir"                      # PROPOSTA: tipo nuovo; due canali, fotocontrasto e IR [M]
navigazione = 3.5
g_max = 18.0                     # STIMA [B]
cercatore_cono_deg = 30.0        # STIMA [B]
ritardo_guida_s = 0.3
portata_min_m = 800.0            # [M] `[ENWIKI-S10]`: 0,8–5 km; FM 100-2-3: 6–7 km obliqui [B]
portata_max_m = 5000.0
quota_min_m = 10.0               # [M] 10–3500 m
quota_max_m = 3500.0
tempo_volo_max_s = 15.0          # STIMA [B]
[testata]
tipo = "frammentazione"
massa_esplosivo_kg = 2.0         # CALCOLO [B]: 3 kg (dossier 13), 5 kg in `[ENWIKI-S10]`: fonti in conflitto
spoletta = "prossimita"          # ottica e a contatto [M]
raggio_spoletta_m = 3.0          # STIMA [B]
```

Lo Strela-1M (9M31M, BRDM-2) che lo Strela-10 sostituisce: 30 kg, testata 3 kg, M 1,8, 0,9–4,2 km, cercatore PbS non
raffreddato, la carica si mette in sicurezza dopo 13–16 s se manca il bersaglio `[ENWIKI-S1]` **[M]**. Nel 1986 sta
ancora in qualche batteria (FM 100-2-3 dà «Strela-1 o Strela-10») **[M]**. Stessa forma del blocco sopra.

### 3.5 Spalleggiabili: Strela-2M, Strela-3, Igla-1, Igla

Dati di `[ENWIKI-S2]` `[ENWIKI-S3]` `[ENWIKI-IGLA]` **[M]** salvo nota. Tutti a guida IR proporzionale, testata a
scoppio diretto in involucro preframmentato da **1,15–1,17 kg** con **370 g di TNT** (Strela) o **390 g di HMX**
(Igla), spoletta a contatto e di sfioramento; autodistruzione dopo **14–17 s** (Strela-2M) **[M]**.

| Voce | 9K32M Strela-2M | 9K34 Strela-3 | **9K310 Igla-1** | 9K38 Igla |
|---|---|---|---|---|
| In servizio | 1970 (SA-7b) | 1974 | **11/3/1981** | 1983 |
| Massa missile / sistema | 9,8 / 15 kg | 10,3 / 16 kg | 10,8 / 17,9 kg | 10,8 / 17,9 kg |
| Velocità | ~430–580 m/s | 470 m/s | 570 m/s | 600 (punta 800) m/s |
| Portata max | 4,2 km (FM: 5,5 km obliqui) | 4,1 km | 5,0 km | 5,2 km |
| Quota max | 2,3 km (FM: 4,5 km) | 3 km | 3,5 km | 3,5 km |
| Bersaglio in coda / di fronte | 260 / — m/s | 260 / 310 m/s | 360 / 320 m/s | 360 / 320 m/s |
| Cercatore | PbS non raffreddato, modulazione AM, **solo dalla coda** | PbS raffreddato ad azoto, FM, anche di fronte | InSb raffreddato | InSb + PbS (contro i bengala), tutti gli aspetti a volte |
| IFF | no | no | **sì, facoltativo** | sì, facoltativo |
| Probabilità (costruttore) | — | — | 0,30–0,48; 0,24 con bengala e disturbo | — |

**Tempi di reazione** dello Strela-2M: **13 s** dal trasporto in spalla al lancio; **6–10 s** dall'ordine di fuoco con
l'arma già sulla spalla; dopo l'aggancio il tiratore ha 0,8 s per dare l'anticipo `[ENWIKI-S2]` **[M]**. Per Igla-1 e
Igla: anticipo e sopraelevazione automatici `[ENWIKI-IGLA]` **[M]**.

**IFF degli spalleggiabili.** L'interrogatore Kremniy-2M rimpicciolito si poteva usare con **Igla-1 e Igla**
`[DEWIKI-KREM]` **[M]**; FM 100-2-3 dice che l'interrogatore «può essere montato sul casco del tiratore» `[FM100-2-3]`
**[M]**. Il nome 1L14 del dossier 13 resta **[B]**. **Facoltativo** vuol dire che una squadra può non averlo.

Blocco per l'Igla-1 (gli altri si ottengono cambiando i numeri della tabella):

```toml
nome = "9M313"
tipo = "missile"
massa_kg = 10.8                  # [M] `[ENWIKI-IGLA]`
massa_vuota_kg = 6.5             # STIMA [B]
diametro_m = 0.072               # [M] conoscenza consolidata (72 mm)
lunghezza_m = 1.68               # [M] conoscenza consolidata
cd_mach = [0.0, 0.8, 1.0, 1.2, 2.0]
cd = [0.45, 0.47, 0.65, 0.55, 0.42] # STIMA [B]; il treppiede sul muso riduce la resistenza d'onda [M]
[[fasi]]
durata_s = 2.0                   # STIMA [B]: espulsione e spinta, poi mantenimento breve
spinta_n = 2500.0                # STIMA [B] su ~570 m/s
[guida]
tipo = "ir"
navigazione = 3.5
g_max = 16.0                     # STIMA [B]
cercatore_cono_deg = 35.0        # STIMA [B]
ritardo_guida_s = 0.2
portata_min_m = 500.0            # STIMA [B]
portata_max_m = 5000.0           # [M]
quota_min_m = 10.0               # [M]
quota_max_m = 3500.0             # [M]
tempo_volo_max_s = 15.0          # STIMA [B] sull'autodistruzione degli Strela (14–17 s)
[testata]
tipo = "scoppio"
massa_esplosivo_kg = 0.66        # CALCOLO [B]: 390 g di HMX × RE 1,7
spoletta = "impatto"             # a contatto, ritardata, e di sfioramento [M]
raggio_spoletta_m = 0.5          # sfioramento, STIMA [B]
```

**Debolezze utili al gioco** `[ENWIKI-S2]` **[M]**: lo Strela-2M colpisce l'ugello e spesso non abbatte un caccia;
il campo stretto del cercatore è l'unica difesa contro i bengala; il cercatore non raffreddato vede solo le parti
caldissime, quindi **solo da dietro**. Il Prizrak con gli ugelli schermati (dossier 01) è un bersaglio difficile per lo
Strela-2M, meno per l'Igla.

### 3.6 Cannoni: ZSU-23-4 Shilka e ZU-23-2

**ZSU-23-4M** (dossier 13 §4.3) `[ENWIKI-ZSU]` **[M]**: 4 cannoni 2A7 da 23×152B, cadenza 850–1000 colpi/min ciascuno
(3400–4000 in tutto), **2000 colpi** a bordo (30–35 s di fuoco continuo), raffiche non oltre 15 s sui primi modelli;
radar RPK-2 «Tobol» (1RL33) in banda J (Ku IEEE), scopre a ~20 km, molto disturbato dal suolo; calcolatore
elettromeccanico 1A7. **ZSU-23-4M3 «Biryusa» (1977) con l'IFF «Luk»**, e tutti gli M portati a M3 nelle revisioni.
**Nella NVA l'interrogatore 1RL251 della Shilka non era usato** `[DEWIKI-KREM]` **[M]**: la Shilka della NVA spara senza
IFF.

| Munizione | Massa (g) | Carica (g) | V0 (m/s) | Note |
|---|---|---|---|---|
| OFZT (scoppio-incendiaria-tracciante) | 188 | 13 | 980 | traccia 5 s, autodistruzione |
| OFZ (scoppio-incendiaria) | 184 | 19 | 980 | spoletta di naso con autodistruzione |
| BZT (perforante-incendiaria-tracciante) | 190 | — | 970 | 15 mm a 1000 m |

Nastri tipici: **3 OFZT e 1 BZT**, o 40 OFZT e 10 BZT per nastro `[ENWIKI-ZSU]` **[M]**. Gittata massima 7 km
orizzontale e 5,1 km verticale; **efficace 2,5 km in distanza e 1,5 km in quota** contro un bersaglio a 250 m/s
`[ENWIKI-ZSU]` **[M]**. Tempo di autodistruzione dell'OFZ: non trovato, STIMA 11 s **[B]**.

**ZU-23-2** `[ENWIKI-ZU23]` **[M]**: 2 cannoni 2A14 stessa munizione, cadenza 2000/min ciascuno, pratica 400; due
casse da 50 colpi; canna cambiata dopo 100 colpi; in batteria in 30 s; efficace 2,5 km. Difende gli FRA della NVA
**solo in mobilitazione: 12 pezzi e 48 Strela-2 per tutta la brigata** `[FRR51-DIFESA]` **[M]**. In pace, quindi, gli S-75
della NVA non hanno difesa ravvicinata.

Per il formato: i proietti non sono «missili». Propongo per il nodo 76 un tipo `proietto` con massa, calibro, V0,
cadenza, autodistruzione, tracciante e spoletta (PROPOSTA); la balistica a punto materiale modificato è quella del
dossier 16 e del nodo 73.

### 3.7 S-75M Volkhov (SA-2 «Guideline»), FRR-51

Missili del FRR-51: **W-755 (20D), W-759, W-760**; portata 7–43 km, quota 3–30 km nella scheda del reparto; **12
missili per complesso**; 6 rampe SM-90 a un missile; radar di tiro SNR-75 con cabine UW, AW, PW, RW; scoperta col
**P-18** e altimetro **PRW-13** `[FRR51-S75W]` **[M]**. (La scheda chiama W-760 un missile che altre fonti danno per
nucleare: lo prendo per un errore di nome **[B]**.) Il dossier 13 dà 6–43 km per l'S-75M e fino a 56–66 km col V-759.

`[ENWIKI-S75]` **[M]**: spinta forte a propellente solido per **4–5 s**, poi motore a liquido per **~22 s**, ~M 3; testata
**195 kg** a frammentazione con spoletta di prossimità, a contatto e a comando; **raggio letale ~65 m a bassa quota,
fino a 250 m in alto**. V-755 (20D): 2360–2396 kg, 10,78 m, 7–43 km. **V-759: 2406 kg, 10,81 m, 6–56 km, 100 m–30 km**,
testata 197–201 kg. Diametro 0,50 m (0,654 lo stadio di spinta).

```toml
nome = "V-759"
tipo = "missile"
massa_kg = 2406.0                # [M] `[ENWIKI-S75]`
massa_vuota_kg = 900.0           # STIMA [B]: il secondo stadio vuoto con la testata; lo stadio di spinta cade a ~5 s
diametro_m = 0.50                # [M]; per la resistenza del primo tratto conta 0,654 (STIMA: si trascura)
lunghezza_m = 10.81              # [M]
cd_mach = [0.0, 0.8, 1.0, 1.2, 2.0, 3.0]
cd = [0.30, 0.32, 0.48, 0.38, 0.26, 0.22]   # STIMA [B]
[[fasi]]
durata_s = 4.5                   # [M] 4–5 s
spinta_n = 300000.0              # STIMA [B]
[[fasi]]
durata_s = 22.0                  # [M]
spinta_n = 40000.0               # STIMA [B]
[guida]
tipo = "comando"                 # comando radio dal SNR-75 [A]
navigazione = 3.0
g_max = 12.0                     # STIMA [B]: molto meno in quota
cercatore_cono_deg = 0.0
ritardo_guida_s = 3.0            # STIMA [B]: la guida comincia dopo lo stacco del primo stadio
portata_min_m = 6000.0           # [M]
portata_max_m = 56000.0
quota_min_m = 100.0              # [M]
quota_max_m = 30000.0
tempo_volo_max_s = 70.0          # STIMA [B]
[testata]
tipo = "frammentazione"
massa_esplosivo_kg = 120.0       # CALCOLO [B]: 197 kg, esplosivo ~110 kg, RE 1,1
spoletta = "prossimita"          # di prossimità, a contatto e a comando [M]
raggio_spoletta_m = 40.0         # STIMA [B]; il raggio letale di 65 m va nella tabella di danno
```

FM 100-2-3: le batterie avanzate a 40–50 km dalla linea, la terza a 80 km; inefficace contro il disturbo e in basso
`[FM100-2-3]` **[M]**. Per il Prizrak che vola sotto i 100 m, l'S-75 non può ingaggiare; può solo **vedere** col P-18.

### 3.8 S-125M1 e S-200VE (fuori settore nel 1986)

Li do in breve, per gli scenari del nord e per il 1989.

| Voce | S-125M1 «Neva-M1», 5V27D | S-200VE «Vega-E», 5V28E |
|---|---|---|
| In servizio | 1978 | 1973 (esportazione) |
| Massa | ~980 kg (5V27: 953) | 7018 kg con le spinte; 3918 kg il secondo stadio |
| Lunghezza / diametro | 6,09 m / 0,375 m | 10,76 m |
| Spinta | due stadi solidi | **4 propulsori 5S25 da 40 tf per 3–5,1 s**; secondo stadio a liquido a doppia spinta **51–150 s** |
| Velocità | M 3–3,5 | ~1400 m/s |
| Guida | comando (SNR-125, banda I/D, 250 kW) | semiattiva (5N62, onda continua) |
| Portata / quota | 3,5–25 km / 20 m–18 km | fino a 240–255 km / 0,3–40,8 km |
| Testata | **70 kg con 33 kg di esplosivo e 4500 schegge** | 217 kg |
| Nella RDT | 40 rampe, solo a nord (41ª e 43ª brigata) | 24 rampe: Badingen (dal 1985–87) e Sanitz |
| Fonti | `[ENWIKI-S125]` [M] | `[ENWIKI-S200]` [M] (da Kraus 2019) |

L'S-200 ha quota minima 300 m `[FRR51-5125]` **[M]**: il Prizrak passa sotto. L'S-300PMU della NVA arriva nel 1989 e
torna in URSS prima della riunificazione `[DEWIKI-FRT]` **[A]**; l'S-300V sovietico arriva alla 202ª brigata a fine 1989
`[WW2DK-202]` **[M]**. **Nessun S-300 nel 1986.**

### 3.9 2K11 Krug-M1 (SA-4 «Ganef»): resta per la NVA e per le brigate di fronte

`[16VA-KRUG]` `[ENWIKI-KRUG]` `[FM100-2-3]` **[M]**: missile 3M8 (9M8) da **2453 kg**, 8,78 m (8,3 m le versioni M2/M3 a
muso corto), quattro propulsori solidi staccati dopo ~15 s a M 1+, poi statoreattore a cherosene, ~M 4; testata
**135–150 kg** con spoletta di prossimità; 6–50 km; Krug-A 250–23 500 m, Krug-M 250–24 500 m, **Krug-M1 (1974)
150–24 500 m**; guida a comando con autoguida semiattiva finale; 1S32 guida due missili sullo stesso bersaglio.
FM 100-2-3 dà 80–100 km obliqui e 100–25 000 m: valore alto e isolato **[B]**. Nessun radar sul lanciatore.

```toml
nome = "3M8M2"
tipo = "missile"
massa_kg = 2453.0                # [M] `[ENWIKI-KRUG]`
massa_vuota_kg = 1450.0          # STIMA [B]: senza i quattro propulsori e senza il cherosene
diametro_m = 0.86                # [M] conoscenza consolidata (corpo del ramjet)
lunghezza_m = 8.30               # [M] `[16VA-KRUG]` (muso corto)
cd_mach = [0.0, 0.8, 1.0, 1.2, 2.0, 3.0, 4.0]
cd = [0.28, 0.30, 0.45, 0.36, 0.24, 0.20, 0.18]   # STIMA [B]
[[fasi]]
durata_s = 15.0                  # [M] `[16VA-KRUG]` (stacco dopo ~15 s); altre fonti danno meno [B]
spinta_n = 110000.0              # STIMA [B]
[[fasi]]
durata_s = 40.0                  # STIMA [B]
spinta_n = 35000.0               # STIMA [B]
[guida]
tipo = "comando_sar"             # PROPOSTA: comando, poi semiattiva negli ultimi secondi [M]
navigazione = 3.5
g_max = 10.0                     # STIMA [B]
cercatore_cono_deg = 30.0        # STIMA [B]
ritardo_guida_s = 2.0
portata_min_m = 6000.0           # [M]
portata_max_m = 50000.0
quota_min_m = 150.0              # Krug-M1 [M]
quota_max_m = 24500.0
tempo_volo_max_s = 90.0          # STIMA [B]
[testata]
tipo = "frammentazione"
massa_esplosivo_kg = 85.0        # CALCOLO [B]: 135–150 kg [M]
spoletta = "prossimita"
raggio_spoletta_m = 25.0         # STIMA [B]
```

---

## 4. Caccia della difesa e loro armi

I parametri dei missili aria-aria **non** li ripeto qui: stanno nel dossier 03 §4 e, nel formato di `data/armi`, nel
dossier 29 di A1, che li prepara per il Prizrak. Sono le stesse armi: un file per arma basta. Qui dico chi porta che
cosa, e da quando.

| Caccia | Missili | Cannone | Radar e sensi | IFF | Conf. |
|---|---|---|---|---|---|
| **MiG-23MLD** (Köthen, Altes Lager) | 2 R-24R/R-24T, 2–4 R-60M | GSh-23L, 200 colpi | Sapfir-23MLA-II (banda J), IRST TP-23M | SRO-2M o Parol' **[B]** | dossier 13 §2.1, 03 §4.4 [M] |
| MiG-23M/ML (Merseburg, Zerbst, Falkenberg) | R-23R/T o R-24R/T, R-60/R-60M | GSh-23L | Sapfir-23 | **SRO-2M / SRZO-2M** (Kremniy-2M) | `[DEWIKI-KREM]` [M] |
| **MiG-29 9.12** (Wittstock dal 1/1986; Merseburg dal 1988) | 2 R-27R, 4 R-60M o **R-73** (dal 1984–85) | **GSh-30-1, 150 colpi**, 46 kg, V0 900 m/s | N019 (banda I/J), IRST KOLS | **Parol'** dalla nascita | `[ENWIKI-GSH30]` [M]; dossier 03, 13 [M] |
| **MiG-21MF/bis** (JG-1, 3, 7, 8 della NVA) | R-3S, R-13M, R-60 (bis) | GSh-23L (GSh-23: 50 kg, V0 715 m/s) | RP-22 «Sapfir-21» | **SRO-2 / SRZO-2** (Kremniy) | `[DEWIKI-KREM]` `[ENWIKI-GSH23]` [M] |
| MiG-25PD (Finow) | R-40RD/TD, R-60 | — | Sapfir-25 | | dossier 13 [M] |
| Mi-24D (KHG-3 della NVA; 336° di Nohra) | S-5, cannone o mitragliatrice | | ottico | | `[FRR51-DGS]` [M] |

**Osservazioni.**
- `data/radar/rp21.toml` dice «RP-21 Sapfir-21, MiG-21 delle LSK/LV». Il Sapfir-21 è l'RP-22; l'RP-21 «Sapfir» è del
  MiG-21PF/PFM. Le LSK/LV nel 1986 volano soprattutto MF e bis con l'RP-22 **[M]** (dossier 13 §2.1): da controllare
  nel nodo 80, non toccato qui.
- **R-73** in RDT all'estero solo dal 1988 (dossier 03); nei reparti sovietici dal 1984 **[A]**. Un MiG-29 del 33° nel
  1986 ha probabilmente R-60M e R-73 **[B]**.
- **Il MiG-21 della NVA risponde solo al Kremniy.** Il Parol' arriva nella NVA alla fine degli anni '80 `[DEWIKI-KREM]`
  **[M]**.

**Il cannone come arma d'identificazione.** Nei casi del dossier 23 §4.5 il Patto usa prima razzi e raffiche di
avvertimento, poi il fuoco mirato. Per un aereo amico che non risponde la sequenza è la stessa (KAL 007: traccianti,
rollio, luci, poi fuoco; dossier 26 §3). Il motore ha già il rollio d'ala (`Autenticazione::rollio`).

---

## 5. Catene di comando e d'avviso

### 5.1 In pace: il Sistema di servizio (DHS)

Dal 1964 il DHS della RDT è guidato dal comandante del GSVG e, attraverso di lui, dal capo delle LSK/LV
`[DEWIKI-DHS]` **[M]**:

```
Posto comando centrale della difesa aerea sovietica in RDT (Wünsdorf)
 ├─ 71° corpo caccia (Wittstock) ─ 16ª div. della Guardia (Damgarten)
 ├─ 61° corpo caccia della Guardia (Wittenberg) ─ 6ª div. mista (Merseburg), 126ª div. (Zerbst)
 └─ brigate e reggimenti contraerei, reggimenti di caccia, truppe radiotecniche sovietiche
Posto comando centrale delle LSK/LV, ZGS-14 (Fürstenwalde)
 ├─ 1ª divisione di difesa aerea, GS-31 (Kolkwitz) ─ GGS-51 Sprötau (FRR-51 + FuTB-51) ─ FRA-511…514; FuTK-511…515
 └─ 3ª divisione di difesa aerea (Neubrandenburg)
```

Fatti per il gioco:
- **Chi apre il fuoco**: i rappresentanti sovietici; le norme della NVA escludono l'arma contro aerei civili
  `[DEWIKI-DHS]` **[M]**. Nel 1987 il Consiglio di difesa della RDT trova le regole contro i violatori «non chiare» e
  ordina di riscriverle; la riforma non si completa `[DEWIKI-DHS]` **[M]**.
- **Il FRR-51 in servizio**: **due dei quattro battaglioni ogni giorno con l'80% del personale** pronti all'azione
  immediata `[FRR51-COMPITI]` **[M]**; per ognuno **6 missili sulle rampe a 3 minuti** `[FRR51-5121]` **[M]**. Il turno
  dura 24 ore, dalle 7 alle 7; alle 8 un addestramento di mezz'ora `[FRR51-DHSABL]` **[M]**. Al posto comando: 2
  ufficiali, un sottufficiale, 4 soldati `[FRR51-DGS]` **[M]**.
- **Chi decide quali battaglioni**: il comando delle LSK/LV, via ZGS-14 `[FRR51-DHSABL]` **[M]**.
- **Il compito del DHS** (ordine 90/85 del capo delle LSK/LV, citato dal sito del reparto) comprende l'avviso per chi
  passa una linea Koszalin–Trelleborg–Schleswig–Bremervörde–Stadthagen–Brilon–Wetzlar–**Francoforte**–Bad
  Mergentheim–Schwandorf–Pilsen verso la RDT; il controllo dei voli pianificati sul confine e nella fascia vietata;
  l'impedire le fughe in aereo `[FRR51-DHS]` **[M]**. Ne segue che **ogni volo nella fascia di confine deve essere
  pianificato**: un aereo che vi entra senza piano è un caso del DHS.
- **Forze in pace** in tutta la RDT, con partenza in **8–10 minuti**: **26 caccia (12 della NVA) e 20 elicotteri da
  combattimento (7 della NVA)**; i battaglioni missilistici in **4–8 minuti** pronti al fuoco; quattro livelli di
  prontezza per le Fla-Raketentruppen `[DEWIKI-DHS]` **[M]**. Tempi per segnale e stagione: dossier 23 §3.13.
- **Copertura radar sul confine fino a 100–200 m di quota**; più in basso osservatori, anche le guardie di confine,
  con **3–4 minuti** dall'avvistamento all'avviso alla compagnia radar `[DEWIKI-DHS]` **[M]**.
- **Elicotteri contro chi sconfina**: Mi-24D del KHG-3 alle compagnie radar di Steinheid (aprile–ottobre), **Breitungen
  (tutto l'anno, dal campo delle guardie di confine di Meiningen)** e un Mi-8TB a Kreuzebra; partenza su ordine del
  GS-31 o, in certi casi, del capo turno della compagnia; stati «Gotovnost'», «Zapusk», «Vozdukh»; cambio delle
  macchine il lunedì `[FRR51-DGS]` **[M]**.

### 5.2 Le truppe sovietiche: catena d'armata

`[FM100-2-3]` `[ENWIKI-ZSU]` **[M]**, con la ricostruzione del dossier 13 §8.3 **[B]**:
- capo della difesa aerea dell'armata → brigata Buk e reggimenti di divisione → batterie; avviso dal reggimento
  radiotecnico d'armata (**194° di Weimar** per l'8ª, `[8GA]` **[M]**) e dai radar P-40 dei reggimenti;
- **posto di ricognizione e comando PPRU-1 «Ovod-M-SV»** (dal 1978) per la contraerea di reggimento: prima ogni Shilka
  lavorava da sola `[ENWIKI-ZSU]` **[M]**;
- Strela-1 e Strela-10 ricevono l'allarme per **radio, sulla rete d'avviso della divisione**, e poi cercano a occhio
  `[FM100-2-3]` **[M]**;
- spalleggiabili: a vista, col comandante di plotone.

### 5.3 Tempi della catena (per il motore)

| Passo | Tempo | Natura |
|---|---|---|
| Giro d'antenna P-18 / P-37 | 10 s | dossier 13 §8.5, STIMA |
| Osservatore di confine → compagnia radar | 3–4 min | [M] `[DEWIKI-DHS]` |
| Traccia ignota → numero e confronto col piano | 1–3 min | dossier 13 §8.5, STIMA |
| Compagnia radar → GGS-51 → GS-31 → Wünsdorf (ordine) | 2–5 min in pace | STIMA [B] |
| FRA in servizio: pronto al fuoco | 4–8 min; 6 missili a **3 min** | [M] `[DEWIKI-DHS]` `[FRR51-5121]` |
| Caccia in servizio: decollo | 8–10 min (DHS); 4–13 min per segnale (dossier 23 §3.13) | [M] |
| Kub: dalla scoperta al lancio | 22–28 s | [M] `[ENWIKI-KUB]` |
| Osa: dalla scoperta al lancio | ~26 s | [M] `[ENWIKI-OSA]` |
| Buk (terra) | ~22 s | [B] |
| Strela-2M: dall'ordine al lancio | 6–10 s (13 s dal trasporto) | [M] `[ENWIKI-S2]` |
| Kub, Osa: schieramento dalla marcia | 5 min (Kub) | [M] `[ENWIKI-KUB]` |
| ZU-23-2: in batteria | 30 s | [M] `[ENWIKI-ZU23]` |

---

## 6. Regole d'ingaggio per tensione (per il gioco)

Le regole scritte sovietiche non sono state trovate: la tabella è **PROPOSTA DI GIOCO** costruita sui fatti dei §§5 e
8 e dei dossier 13, 23 e 26, coi gradi di tensione del documento 04 §2b. In ogni cella dico da che cosa dipende.

| Chi | Pace | Crisi (allerta) | Guerra |
|---|---|---|---|
| **FRA S-75 della NVA** | Fuoco solo con **ordine sovietico** da Wünsdorf (fatto, §5.1). Mai contro civili | Idem; più battaglioni in servizio | Fuoco su ordine del proprio posto comando entro la zona assegnata [B] |
| **Buk, Kub, Osa sovietici** | In caserma; quelli nel DHS come sopra | Schierati nei campi; fuoco con ordine della divisione [B] | Fuoco libero contro chi è fuori dai corridoi e dalle finestre, **dopo l'interrogazione IFF** [B] (dossier 13 §8.3) |
| **Strela-10, Shilka, spalleggiabili** | Armi chiuse nei parchi; non ingaggiano | Squadre in posizione; fuoco con ordine del reggimento [B] | **Fuoco a vista** contro ciò che è basso, veloce e sconosciuto fuori dai corridoi [B]; Igla-1/Igla e Strela-10 interrogano se hanno l'apparato |
| **Caccia** | Identificazione a vista; razzi, raffiche d'avvertimento, poi fuoco **solo con ordine dall'alto** (dossier 23 §3.15, §4.5) | Idem, ordine più vicino | Guida da terra; fuoco su ordine del posto di guida [B] |
| **Mi-24 di confine** | Ricognizione e costrizione all'atterraggio; razzi e raffiche (casi 1983–85) | Idem | — |

**Regola d'oro del motore (PROPOSTA)**: in pace l'«ordine sovietico» per il Prizrak non arriva mai, perché chi lo
darebbe sa della sortita (§8.2). Il fuoco amico in pace resta possibile solo per errore umano (§8.4).

---

## 7. IFF: Kremniy-2M e Parol' nel 1986

### 7.1 Kremniy-2 e 2M

Dossier 13 §8.1 e 26 §3, più `[DEWIKI-KREM]` **[M]**:
- interrogazione e risposta intorno a **668 MHz** (la pagina tedesca dà 688 MHz per la portante della risposta: fonti
  in conflitto **[B]**); **12 coppie di filtri**, le **9–12 solo per la guerra**, la 4 per prove; cambio ogni **1–6 ore**
  secondo un piano, **a mano**, anche in volo;
- la risposta giusta compare come un **segno ad arco** sopra l'eco; c'è il modo «emergenza»;
- **interrogazione K**: un quarto impulso blocca i transponder amici; se arriva lo stesso una risposta, è un inganno del
  nemico. Vietata in addestramento; nella NVA ordinata a voce;
- il Kremniy-2M (fine anni '60) aggiunge due impulsi alla risposta e rimpicciolisce gli interrogatori, fino agli
  spalleggiabili Igla-1 e Igla;
- **in alcuni interrogatori dei complessi missilistici, una risposta corretta blocca il circuito di lancio**.

**Interrogatori per sistema** `[DEWIKI-KREM]` **[M]**:

| Interrogatore | Su | Note |
|---|---|---|
| NRS-12 | P-12, P-18 | il P-18 del FRA-513 |
| NRS-15 | P-15, P-19 | |
| NRS-20 | P-40 «Long Track» | reggimenti Kub e brigate Krug |
| **1S51** | 1S91 (Kub), 9A33 (Osa) | sul radar di tiro, con l'antenna che gira con quella |
| **1RL246** | 9A34/9A35 (Strela-10) | |
| 1RL251 | Shilka | **non usato dalla NVA** |
| SRO-2(M), SRZO-2(M) | MiG-21, MiG-23M/MF/ML, elicotteri | transponder e interrogatore-transponder |

### 7.2 Parol'

Dossier 13 §8.2 **[M]**: interrogazione a 1,532 GHz, risposte a 1,458 e 1,470 GHz; dal 1977 nelle forze sovietiche;
**non parla col Kremniy**. Nella NVA e negli altri eserciti del Patto **solo alla fine degli anni '80**
`[DEWIKI-KREM]` **[M]**. La pagina tedesca dice che il Parol' usa mezzi crittografici e una codifica che cambia
pseudocasualmente di segnale in segnale, con 9¹¹ combinazioni `[DEWIKI-KREM]` **[M]**; il dossier 13 segnala che la
cifratura della versione di base è discussa **[B]**.

### 7.3 Che cosa vuol dire nel 1986, davanti a Fulda

| Chi interroga | Con che cosa | Sente un Prizrak con il solo Parol'? | Sente un Prizrak col Kremniy-2M? |
|---|---|---|---|
| P-18 del FRA-513 (NVA) | NRS-12, Kremniy | **no** | sì |
| MiG-21 della NVA | SRZO-2 | no | sì |
| Kub, Osa, Strela-10 sovietici | 1S51, 1RL246: Kremniy-2M; Parol' **[B]** | solo se hanno il Parol' **[B]** | sì |
| Buk sovietico (1985) | Parol' **[B]** | sì | ? |
| Shilka della NVA | nessuno | — | — |
| Strela-2M, Strela-3 | nessuno | — | — |
| MiG-29, radar P-37 sovietici | Parol' | sì | no (se solo Parol') |

**Proposta per il motore** (PROPOSTA DI GIOCO, con dati veri alla base):
1. ogni arma o radar amico ha `iff = "kremniy" | "parol" | "entrambi" | "nessuno"` (dossier 13 §9.5), con i valori
   della tabella;
2. **blocco del lancio**: un'arma che ha l'interrogatore e riceve la risposta giusta **non lancia**, in qualsiasi
   tensione (fatto per alcuni interrogatori; esteso a tutti per semplicità);
3. il Prizrak ha un IFF **di sistema** da scegliere (§8.3); la risposta giusta vale solo per chi parla la stessa lingua;
4. senza risposta l'arma segue la regola della tensione (§6);
5. ogni risposta è un'emissione che la NATO può sentire (dossier 13 §8.4: Combat Tree; il motore ha già il «lampo»).

---

## 8. Come si evita il fuoco amico sul Prizrak

### 8.1 Il problema

Il Prizrak è segreto. Non è nei libretti di riconoscimento (dossier 13 §9.2, FINZIONE coerente). In parte non lo sanno
nemmeno le difese amiche: «i nostri sanno della sortita, non dei dettagli» (dossier 26 §4, scelta dell'utente). E la
NVA, per la segretezza sovietica, probabilmente **non lo sa affatto** (PROPOSTA coerente col precedente dell'S-300 della
NVA, segreto fino al 1990, e della base «Sosna» che per la NVA è un «oggetto sovietico» (dossier 26 §1)).

Ma il Prizrak, davanti a Fulda, è visto meglio dagli amici che dai nemici: il P-18 metrico della NVA a 13 km dalla
base lo vede (dossier 13 §5); il Kub di Ohrdruf a 7 km ha il suo P-40.

### 8.2 Le difese storiche che lo proteggono

1. **In pace il fuoco lo apre un sovietico** (§5.1, fatto). Il posto comando di Wünsdorf, che guida tutto il DHS, è il
   punto naturale dove il Prizrak è «**oggetto pianificato**» (dossier 13 §8.3, piano polacco-sovietico del 1969).
   PROPOSTA: Wünsdorf sa che c'è una sortita, il corridoio e la finestra; non sa che cosa sia. Se la NVA chiede di
   sparare, Wünsdorf **nega**: «oggetto proprio, non ingaggiare».
2. **Il piano dei voli e la fascia di confine** (§5.1): ogni volo nella fascia va pianificato. Il Prizrak ha il suo
   piano nel sistema sovietico (vie sicure e corridoi del motore, `corridoi.toml`).
3. **L'IFF col blocco del lancio** (§7.3).
4. **Il riconoscimento a vista e il rollio d'ala** (dossier 26; nel motore).
5. **Le armi chiuse in pace**: Shilka, Strela e spalleggiabili non escono dai parchi senza allerta.

### 8.3 La decisione che resta: quale IFF porta il Prizrak

Per l'utente o l'orchestratore (dipende anche dalla spia **IFF PERICOLO** ancora da decidere):

| Opzione | Pro | Contro |
|---|---|---|
| **A. Solo Parol'** (come il MiG-29) | coerente col 1986 per un aereo nuovo; muto per la NVA, quindi la NVA lo vede come ignoto e chiede a Wünsdorf | gli S-75 e i MiG-21 della NVA non hanno modo di riconoscerlo |
| **B. Parol' e Kremniy-2M** (due transponder) | risponde a tutti; più sicuro sopra le colonne e vicino alla Sosna | due emissioni; il Kremniy è compromesso (Belenko 1976, Combat Tree): **sentito dalla NATO** |
| **C. Solo Kremniy-2M** | — | anacronistico per un aereo del 1986; muto per i Buk e i MiG-29 |

**Raccomandazione: A**, col Kremniy come guasto o scelta d'emergenza non disponibile. È la più fedele al 1986 (Parol'
nelle forze sovietiche dal 1977, nella NVA alla fine degli anni '80) e fa lavorare la catena storica: la NVA, muta,
chiede a Wünsdorf; Wünsdorf, che sa, nega il fuoco. Il rischio vero resta nelle armi senza IFF e negli errori.

### 8.4 Dove resta il rischio (per il motore)

| Caso | Che cosa succede | Natura |
|---|---|---|
| **Fuori corridoio o fuori finestra** | Wünsdorf non lo riconosce: traccia ignota, catena del dossier 13 §8.5 | PROPOSTA (già nel motore come «respinto») |
| **Codice scaduto** (gruppo di ieri dopo mezzanotte) | caso Safronov, 1960 | fatto storico; meccanica nel motore |
| **Esercitazione in corso** | controllori distratti o, al contrario, tutto «amico» (Rust, 1987) | fatto; nel motore come rigore |
| **Crisi o guerra, sopra le colonne** | Strela-2M/3, Shilka NVA: sparano a vista, senza IFF | PROPOSTA, con probabilità per arma (§8.5) |
| **Disturbo amico acceso** | radar e radio amici degradati, IFF perso (Yak-28PP, Mi-8PPA) | dossier 13 §8.4 [M] |
| **Elicotteri di confine** | il Mi-24D di Breitungen sale per un ignoto basso vicino al confine | fatto (§5.1) per gli intrusi; per il Prizrak PROPOSTA |
| **Decollo e atterraggio alla Sosna** | il P-18 di Seebergen e il Kub di Ohrdruf lo vedono a pochi km | CALCOLO §2.1; il piano deve coprire anche questa fase |

### 8.5 Probabilità di gioco per le armi a vista (PROPOSTA DI GIOCO)

Per una squadra o un'arma **senza IFF**, in **guerra**, che **vede** il Prizrak entro portata, sotto la sua quota
massima, fuori dal corridoio: probabilità di **aprire il fuoco** in un incontro. Tutto STIMA, da tarare in prova.

| Arma | Di giorno | Di notte | Perché |
|---|---|---|---|
| Strela-2M / Strela-3 | 0,5 | 0,15 | a vista, dalla coda; di notte non si vede la sagoma, ma si vede la fiamma |
| Igla-1 / Igla con interrogatore | 0,2 | 0,05 | interroga; senza risposta spara meno volentieri di chi non ha l'apparato |
| Strela-10 (1RL246) | 0,25 | 0,1 | ha l'allarme dalla rete e il telemetro |
| Shilka sovietica (Luk) | 0,2 | 0,2 | radar e IFF; di notte vede come di giorno |
| Shilka della NVA (senza IFF) | 0,4 | 0,4 | radar senza IFF |
| ZU-23-2 | 0,4 | 0,1 | a vista |

In **crisi** dividere per 5; in **pace** 0 (armi chiuse). Il Prizrak vede l'esito solo se lo colpiscono; il resto
nel debriefing.

---

## 9. Sensi, scorte e ricarica

### 9.1 Che cosa vede chi

| Sistema | Radar (banda NATO) | Vista e altro | Nel motore |
|---|---|---|---|
| P-18 (FRA, reggimenti) | A, VHF, ~250 km | | `p18.toml` |
| P-19 | C, UHF, ~160 km | | `p19.toml` |
| P-37 (16ª armata) | E/F | | `p37.toml` |
| P-40 «Long Track» (Kub, Krug) | E, 370 km | | **manca** |
| PRV-13 (FRA), PRV-9/11/16 | E, altimetri, 240 km | | **manca** |
| SNR-75 «Fan Song» | E/G secondo la versione | | **manca** (c'è il modello `cabina_fan_song`) |
| 1S91 «Straight Flush» (Kub) | G/H; 75 km scoperta, 28 km guida | ottico | `1s91.toml` (banda da correggere, §3.2) |
| 9S18M1 «Snow Drift», 9S35 «Fire Dome» (Buk) | 85 km; H/I | | **mancano** |
| «Land Roll» (Osa) | H scoperta ~30 km; J tiro 20–25 km; I comando | telecamera | **manca** |
| 1S32 «Pat Hand» (Krug) | H | | `1s32.toml` |
| RPK-2 «Gun Dish» (Shilka) | J, ~20 km | | **manca** |
| 9S86 «Snap Shot» (Strela-10) | J, telemetro | occhio, rilevatori di emissioni | **manca** |
| Spalleggiabili | — | occhio; allarme dalla rete | |
| Guardie di confine | — | occhio, 3–4 min d'avviso | |

Dati di banda e portata: dossier 13 §4–5, `[FM100-2-3]`, `[ENWIKI-*]` **[M]**; le portate per il formato di
`data/radar` (riferite a una sezione) restano STIMA, come per i radar già nel motore.

### 9.2 Scorte e ricarica

| Unità | Pronti | Di scorta | Ricarica | Fonte |
|---|---|---|---|---|
| **FRA S-75 della NVA** | **6 sulle rampe** (3 min nel DHS) | **6 sui trasportatori-caricatori, 48 montati nel bunker ma non riforniti**: 60 in tutto | una rampa alla volta dal caricatore; il rifornimento dei 48 richiede ore | `[FRR51-5121]` [M]; tempi STIMA [B] |
| Batteria Kub | 4 × 3 = 12 | 2 caricatori × 3 = 6 | gru del caricatore; al reggimento una batteria tecnica | `[FM100-2-3]` [M]; tempo STIMA 10 min [B] |
| Batteria Osa | 4 × 6 = 24 | 2 veicoli di rifornimento (10 per reggimento) | gru; STIMA 5 min [B] | `[FM100-2-3]` [M] |
| Batteria Krug | 3 × 2 = 6 | un caricatore da 2 | gru su Ural-375 (2T6) | `[FM100-2-3]` `[16VA-KRUG]` [M] |
| Lanciatore Buk | 4 | non a bordo; caricatore separato | | `[FM100-2-3]` [M] |
| Strela-10 | 4 | **fino a 8 dentro** | a mano | `[FM100-2-3]` [M] |
| Strela-1 | 4 | 4 dentro | a mano | `[FM100-2-3]` [M] |
| Shilka | 2000 colpi | camion | 30–35 s di fuoco | `[ENWIKI-ZSU]` [M] |
| ZU-23-2 | 2 × 50 | casse | canna nuova ogni 100 colpi | `[ENWIKI-ZU23]` [M] |
| Tiratore spalleggiabile | 1 | 4 per veicolo | a mano | `[FM100-2-3]` [M] |
| Brigata Krug | 54 sulle rampe | caricatori | | `[FM100-2-3]` [M] |

---

## 10. Pronto per il motore / manca

| Voce | Stato | Che cosa serve |
|---|---|---|
| Schieramento 1986 (Kub, Osa, Buk, S-75 della NVA) con coordinate | **pronto** (§2) | correggere `militari.toml` (Krug → Buk) e `luoghi.toml` (nomi del 1986, Eckolstädt fuori, due coordinate) |
| Buk-M1, Kub-M3, Osa-AKM, Strela-10M2, Igla-1, S-75 V-759, Krug-M1 nel formato | **pronto con STIME** (§3) | tarare Cd e spinte con `tools/armi/traiettorie.py`; due tipi di guida nuovi (`ir`, `comando_sar`) |
| Strela-2M, Strela-3, Igla, Strela-1 | **pronto** come tabella (§3.4–3.5) | un file per arma dai numeri della tabella |
| Shilka e ZU-23-2 | **pronto** come dati (§3.6) | il tipo `proietto` del nodo 76 |
| S-125M1, S-200VE | dati in breve (§3.8) | servono solo per il nord o per il 1989 |
| Missili dei caccia (R-60M, R-73, R-27, R-24, R-13M, R-3S) | **rimandati** al 03 §4 e al 29 (A1) | un file per arma, comune col Prizrak |
| Dotazione dei caccia e dei Mi-24 | **pronto** (§4) | |
| Catena DHS, autorità del fuoco, tempi | **pronto** (§5) | il nodo deve legare la catena a `Autenticazione` e `ReazioneAerea` |
| Regole d'ingaggio per tensione | **PROPOSTA** (§6) | approvazione dell'orchestratore |
| IFF per arma e blocco del lancio | **pronto** (§7) | campo `iff` per arma e radar; regola del blocco |
| **Quale IFF ha il Prizrak** | **da decidere** (§8.3) | scelta dell'utente: raccomando A (solo Parol') |
| Probabilità di fuoco delle armi a vista | **PROPOSTA** (§8.5) | taratura |
| Radar che mancano: P-40, PRV-13, SNR-75, 9S18M1, 9S35, Land Roll, RPK-2, 9S86 | **dati in tabella** (§9.1) | file in `data/radar` con portate STIMA |
| Scorte e ricarica | **pronto** (§9.2), tempi STIMA | |
| Danno sul Prizrak per testata | **manca qui** | dossier 31 (A3) e `data/danni/prizrak.toml` |
| Ripartizione Kub/Osa nei reggimenti NVA (FRR-4, 7, 11) | **manca** [B] | fonte: Biedermann, Kopenhagen (libri, non letti) |
| Interrogatori Parol' sui SAM sovietici nel 1986 | **manca** [B] | nessuna fonte aperta trovata |
| Regolamenti sovietici di coordinamento fra aviazione e contraerea | **manca** | come nel dossier 13 §10.3 |
| Tempi di ricarica misurati | **manca** | STIME |
| Data esatta di ingresso del Buk-M1 (contro Buk) nella 18ª brigata | **manca** [B] | |
| Posizioni dei battaglioni della 18ª nel 1986 (contro il 1988) | **manca** [B] | |

---

## 11. Lacune e cose da non prendere per buone

- **Dotazioni del 1990 usate per il 1986** (§2.2): plausibili, non provate.
- **FM 100-2-3** è un manuale americano del 1991: organici «tipici» visti dall'intelligence, non tabelle sovietiche.
  Alcuni valori sono alti (Krug a 80–100 km) o diversi dalle fonti russe (Osa a 12 km).
- **ww2.dk** e **frr-51.de** sono siti di appassionati e veterani: seri e dettagliati, ma una sola fonte ciascuno
  **[M]**. Il secondo lo dichiara («qui mancano ancora molte informazioni»).
- **Jane's Land-Based Air Defence 1992–93**, citato da en.wikipedia con un collegamento a una copia pirata: **non
  scaricato**, per rispetto del diritto d'autore.
- **Non trovati**: casi di fuoco amico sovietico o della NVA nel 1983–89 (come nel dossier 13 §8.4); il testo delle
  regole del DHS (ordine 90/85, citato solo in estratto); i libri di Finke (2010) e Biedermann-Horst (2010), che sono
  le fonti vere sul DHS e sulle Fla-Raketentruppen.

---

## 12. Fonti

### 12.1 Scaricate in questa ricerca

Tutte in `/tmp/claude-1000/-home-randolph-Claude-melchior-f19-f117/630764f9-7d3d-4971-8639-5608973880ba/scratchpad/`,
**una cartella per file**, lette come testo e mai eseguite. Le pagine di Wikipedia sono il testo sorgente
(`action=raw`), scaricato l'8/11/2026.

| Sigla | Che cosa | Indirizzo | Cartella |
|---|---|---|---|
| `[ENWIKI-KUB]` | 2K12 Kub | https://en.wikipedia.org/wiki/2K12_Kub | `en_2K12_Kub` |
| `[ENWIKI-KRUG]` | 2K11 Krug | https://en.wikipedia.org/wiki/2K11_Krug | `en_2K11_Krug` |
| `[ENWIKI-OSA]` | 9K33 Osa | https://en.wikipedia.org/wiki/9K33_Osa | `en_9K33_Osa` |
| `[ENWIKI-S10]` | 9K35 Strela-10 | https://en.wikipedia.org/wiki/9K35_Strela-10 | `en_9K35_Strela-10` |
| `[ENWIKI-S1]` | 9K31 Strela-1 | https://en.wikipedia.org/wiki/9K31_Strela-1 | `en_9K31_Strela-1` |
| `[ENWIKI-S2]` | 9K32 Strela-2 | https://en.wikipedia.org/wiki/9K32_Strela-2 | `en_9K32_Strela-2` |
| `[ENWIKI-S3]` | 9K34 Strela-3 | https://en.wikipedia.org/wiki/9K34_Strela-3 | `en_9K34_Strela-3` |
| `[ENWIKI-IGLA]` | 9K38 Igla | https://en.wikipedia.org/wiki/9K38_Igla | `en_9K38_Igla` |
| `[ENWIKI-ZSU]` | ZSU-23-4 Shilka | https://en.wikipedia.org/wiki/ZSU-23-4_Shilka | `en_ZSU-23-4_Shilka` |
| `[ENWIKI-ZU23]` | ZU-23-2 | https://en.wikipedia.org/wiki/ZU-23-2 | `en_ZU-23-2` |
| `[ENWIKI-BUK]` | Buk | https://en.wikipedia.org/wiki/Buk_missile_system | `en_Buk_missile_system` |
| `[ENWIKI-TUNG]` | 2K22 Tunguska | https://en.wikipedia.org/wiki/2K22_Tunguska | `en_2K22_Tunguska` |
| `[ENWIKI-S75]` | S-75 | https://en.wikipedia.org/wiki/S-75_Dvina | `en_S-75_Dvina` |
| `[ENWIKI-S125]` | S-125 | https://en.wikipedia.org/wiki/S-125_Neva/Pechora | `en_S-125_Neva_Pechora` |
| `[ENWIKI-S200]` | S-200 (da Kraus 2019) | https://en.wikipedia.org/wiki/S-200_missile_system | `en_S-200_missile_system` |
| `[ENWIKI-S300]` | S-300 | https://en.wikipedia.org/wiki/S-300_missile_system | `en_S-300_missile_system` |
| `[ENWIKI-MIG29]` `[ENWIKI-MIG23]` `[ENWIKI-MIG21]` | caccia | https://en.wikipedia.org/wiki/Mikoyan_MiG-29 e …MiG-23, …MiG-21 | `en_Mikoyan…` |
| `[ENWIKI-R60]` `[ENWIKI-R73]` `[ENWIKI-R27]` `[ENWIKI-R23]` `[ENWIKI-K13]` | missili aria-aria | https://en.wikipedia.org/wiki/R-60_(missile) e simili | `en_R-…`, `en_K-13__missile_` |
| `[ENWIKI-GSH23]` `[ENWIKI-GSH30]` | cannoni | https://en.wikipedia.org/wiki/Gryazev-Shipunov_GSh-23 e …GSh-30-1 | `en_Gryazev-…` |
| `[8GA]` | 8ª armata della Guardia, ordine del 1988 | https://en.wikipedia.org/wiki/8th_Guards_Combined_Arms_Army | `en_8th_Guards_Combined_Arms_Army` |
| — | 1ª corazzata, 2ª corazzata, 20ª, 3ª d'assalto, GSVG, 16ª armata aerea | en.wikipedia | `en_1st_Guards_Tank_Army` e simili |
| `[ENWIKI-LSK]` | Air Forces of the NPA | https://en.wikipedia.org/wiki/Air_Forces_of_the_National_People%27s_Army | `en_Air_Forces_of_the_National_Peoples_Army` |
| — | Kremniy-2, IFF, Rust, KAL 007 (inglese) | en.wikipedia | `en_Kremniy-2`, `en_Identification_friend_or_foe`, `en_Mathias_Rust`, `en_Korean_Air_Lines_Flight_007` |
| `[DEWIKI-FRT]` | Flugabwehrraketentruppen (NVA) | https://de.wikipedia.org/wiki/Flugabwehrraketentruppen_(NVA) | `de_Flugabwehrraketentruppen__NVA_` |
| `[DEWIKI-DHS]` | Diensthabendes System der Luftverteidigung | https://de.wikipedia.org/wiki/Diensthabendes_System_der_Luftverteidigung | `de_Diensthabendes_System_der_Luftverteidigung` |
| `[DEWIKI-1LVD]` | 1. Luftverteidigungsdivision (NVA) | https://de.wikipedia.org/wiki/1._Luftverteidigungsdivision_(NVA) | `de_1._Luftverteidigungsdivision__NVA_` |
| — | 3. Luftverteidigungsdivision (NVA) | https://de.wikipedia.org/wiki/3._Luftverteidigungsdivision_(NVA) | `de_3._Luftverteidigungsdivision__NVA_` |
| `[DEWIKI-TLA]` | Truppenluftabwehr (NVA) | https://de.wikipedia.org/wiki/Truppenluftabwehr_(NVA) | `de_Truppenluftabwehr__NVA_` |
| `[DEWIKI-KREM]` | Kremnij | https://de.wikipedia.org/wiki/Kremnij | `de_Kremnij` |
| `[DEWIKI-JG1]` `[DEWIKI-JG3]` | Jagdfliegergeschwader 1, 2, 3, 8 | https://de.wikipedia.org/wiki/Jagdfliegergeschwader_1 e simili | `de_Jagdfliegergeschwader_*` |
| — | Luftstreitkräfte der NVA; S-300 (Flugabwehrraketensystem); GSSD | de.wikipedia | `de_Luftstreitkrfte_…`, `de_S-300__…`, `de_Gruppe_der_…` |
| `[WW2DK-18]` | 18th Anti-Aircraft Missile Brigade (M. Holm) | https://www.ww2.dk/new/army/zrbr/18zrbr.htm | `ww2dk_18zrbr` |
| `[WW2DK-202]` e altre | brigate 49ª, 53ª, 61ª, 67ª, 133ª, 202ª; indice | https://www.ww2.dk/new/army/zrbr/zrbr.htm | `ww2dk_*zrbr`, `ww2dk_zrbr_indice`, `ww2dk_newindex` |
| `[WW2DK-39]` `[WW2DK-27]` `[WW2DK-57]` `[WW2DK-79]` | divisioni dell'8ª armata | https://www.ww2.dk/new/army/msd/39gvmsd.htm, …27gvmsd, …57gvmsd, …/td/79gvtd.htm | `ww2dk_39gvmsd` e simili |
| `[FRR51-…]` | sito dei veterani della 51ª FRBr: pagine FRA-5121…5125, FRAG-511, storia, compiti, sistemi, S-75 Volkhov e Dvina, S-200, difesa degli oggetti, armi personali, DHS, servizio, capo turno, tecnica del posto comando, menu | https://www.frr-51.de/ (es. https://www.frr-51.de/FRA-5121.html) | `frr51_*` (20 cartelle) |
| `[16VA-KRUG]` | 16va.be, 2K11 | https://16va.be/page_2k11_eng.html | `16va_page_2k11_eng` |
| `[FM100-2-3]` | FM 100-2-3 *The Soviet Army: Troops, Organization, and Equipment*, 6/6/1991 (pubblico dominio), copia d'archivio | https://web.archive.org/web/2019id_/https://irp.fas.org/doddir/army/fm100-2-3.pdf | `fas_fm100-2-3` (PDF, 15 MB; testo estratto con `pdftotext` in `_script/`) |
| `[DCS-ECK]` | forum DCS, «Wrong SAM site at Eckolstädt» (rimanda a frr-51.de) | https://forum.dcs.world/topic/384885-wrong-sam-site-at-eckolstadt/ | `dcs_eckolstadt` |

### 12.2 Viste solo nei risultati di ricerca

- `[P4N-411]` park4night, scheda di Badingen-Osterne (FRAG-411 formata nel 1985, nel DHS dal 1987): https://park4night.com/en/place/424423 **[B]**.

### 12.3 Dai dossier del progetto

Dossier 01, 02, 03 §4, 04, 05 §1.4, §1.7, §3.6–3.8, §6.3, §8.5; 06 §7; 13 §2.1, §3.4, §4, §5, §8, §9.5, §10; 16 §2.2;
23 §1.7, §3.12–3.15, §4.5 (`[D23]`); 24 §C; 26. Le loro bibliografie restano valide per i dati ripresi.

### 12.4 Libri citati dalle fonti, non letti

- J.-A. Finke, *Hüter des Luftraumes? Die Luftstreitkräfte der DDR im Diensthabenden System des Warschauer Paktes*,
  Ch. Links, Berlino 2010.
- B. Biedermann, S. Horst, *Die Fla-Raketentruppen der Luftverteidigung der DDR*, Steffen, Friedland 2010.
- B. Biedermann, J. Gebbert, W. Kerner, *Der Fla-Raketenkomplex S-300PMU in der NVA*, Steffen, Friedland 2012.
- W. Kopenhagen, *Die Luftstreitkräfte der NVA*, Motorbuch, Stoccarda 2002.
- Kraus (2019), sull'S-200 nella RDT (citato da en.wikipedia).
