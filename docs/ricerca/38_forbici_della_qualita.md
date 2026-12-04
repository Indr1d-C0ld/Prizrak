# 38 — Le forbici della qualità: errori delle difese, disciplina delle emissioni, piloti da caccia

> Ricerca per D78 del catalogo (`docs/09_catalogo_e_percorso.md`). Al nodo 92 (0.92.0) la qualità dell'avversario sposta
> soltanto i numeri che hanno già una forbice minimo–massimo; errori, emissioni e piloti hanno un valore solo, e la qualità
> non li tocca. Il 04/12/2026 l'utente ha deciso: **una forbice si dà solo con una fonte**, da una ricerca; dove la fonte
> non c'è il valore resta fisso; poi un nodo del motore farà usare le forbici alla qualità. Questo dossier è quella ricerca.
>
> Compilato il 04/12/2026. È solo ricerca: codice, `data/`, manuale, `docs/07` e `docs/09` non sono stati toccati.
> Nessuna proposta entra nel gioco per il fatto di essere qui: decidono l'utente e il nodo del motore.

---

## 0. Come si legge

**Confidenza** come negli altri dossier: **[A]** fonte primaria o due fonti indipendenti concordi; **[M]** una fonte
affidabile; **[B]** fonte debole, per analogia, o in conflitto. **STIMA**, **CALCOLO** e **PROPOSTA DI GIOCO** sono del
compilatore o del progetto, mai fatti. Ogni fonte è **(L)** se il testo è stato letto, **(S)** se se ne è visto solo
l'estratto.

**Come è stata fatta la ricerca.** Prima i dossier del progetto (23, 04, 13, 32, 36, 37, 05, 07); poi tre ricerche in rete
in parallelo, il 04/12/2026, una per famiglia (inglese, russo, tedesco). **Si è cercato e scaricato senza chiedere**, come
da regola del progetto: i PDF e i testi estratti stanno fuori dal repository, nel blocco di lavoro della sessione, e
nessun file è stato aggiunto al repository. Il sito del DTIC rispondeva 403 o «manutenzione»: i rapporti DTIC sono stati
letti dalle copie di web.archive.org. Bloccati anche airuniversity.af.edu, media.defense.gov, il CIA Reading Room,
globalsecurity.org, princeton.edu (OTA) e alcuni PDF del MIT: le fonti lì sono solo (S). **Nessuna risposta è stata
bloccata da un filtro di sicurezza.** Una pagina copia sulle Falkland conteneva testo simile a istruzioni: ignorato.

**Il limite più grosso, detto subito.** Nessuna fonte trovata riguarda la Germania del 1986, né serventi o piloti del Patto
misurati. Le fonti con numeri sono statunitensi (prove dell'Army Research Institute 1987–89, FAA 1977–1997) o di altre
guerre (Vietnam, 1973, Desert Storm). Valgono per **quanto** l'addestramento sposta un valore, non per il valore assoluto
del 1986.

**Che cosa vuol dire «la qualità può usarla».** La regola del nodo 92 (docs/10 §3.7): la qualità sposta un valore dentro
una forbice dichiarata e non tocca portate, firme, linea di vista, cinematica e guida delle armi, regole d'ingaggio, gradino.
Per un numero che oggi è **uno solo** (non estratto dal seme), il modo che non aggiunge estrazioni è **un punto per
livello**: «di linea» resta il valore di oggi, bit per bit; gli altri tre livelli prendono punti fissi verso i capi della
forbice. Per una probabilità confrontata con un numero già estratto, cambiare la soglia non aggiunge estrazioni. I punti
proposti qui sotto sono PROPOSTA DI GIOCO dentro forbici con fonte.

---

## 1. Sintesi

1. **36 voci** di inventario nelle tre famiglie (16 errori, 6 emissioni, 14 piloti; alcune voci raccolgono più numeri
   gemelli). **5 hanno una forbice con fonte; 31 restano fisse.**
2. **Usabili dalla qualità subito, senza toccare ciò che non si tocca: 3.**
   - **Il fuoco a vista del Patto** (`p_fuoco_giorno`/`notte`, 7 armi): le prove dell'ARI su squadre Stinger, Vulcan e
     Chaparral del 1987–89 danno l'errore d'identificazione degli allievi circa **doppio** di quello degli esperti **[M]**,
     e il fuoco sugli amici fra 0,04 e 0,44 secondo condizione ed esperienza **[A]**.
   - **Il risponditore guasto** (`p_risponditore_guasto` 0,05): i transponder civili americani non rispondono o rispondono
     a tratti nel 12 % dei casi (FAA 1997) **[B]**, per analogia: forbice 0,05–0,12, solo verso l'alto.
   - **La cadenza della guida da terra del Patto** (`GCI_PATTO_S` 30): già nel dossier 23 §5.8, 10–60 s `[ACIG-KAL]`
     **[B]**. Il 10–30 s della NATO, nella stessa tabella, non ha fonte: `GCI_NATO_S` resta fisso.
3. **Con fonte ma da decidere: 1.** Il tempo per identificare a vista (`IDENTIFICA_S` 15 s): il dossier 23 §3.3 dà 5–10 s
   **[B]**. Il valore di oggi sta **fuori** dalla forbice: o si porta dentro (cambia «di linea» e i nastri) o la qualità non
   lo usa.
4. **Con fonte ma non per la qualità: 1.** La distanza a cui un pilota vede un aereo di giorno (`VISTA_GIORNO_M` 5 km):
   5,5–8,7 km per un DC-3 (Howell 1957, via Watson 2009) **[M]**. È una portata dell'occhio, quindi fuori dalla regola; e il
   bersaglio della prova è più grande del Prizrak.
5. **Emissioni: nessuno dei tre numeri ha fonte** (4 s, 90 s, 40 km). Le fonti **[A]** dicono invece due cose che il motore
   non fa: lo spegnimento davanti a un'antiradar **non è sicuro** (20–45 % dei lanci, Vietnam 1972 e Desert Storm 1991); e
   il **tempo d'emissione per ingaggio** scende con l'esperienza da 3–12 minuti a 20–30 s (§3.3). Per usarle servono un
   numero nuovo e una decisione: non sono forbici di valori che ci sono.
6. **La conseguenza di docs/10 §4.4** («poco addestrato, più pericoloso per i civili»): le porte del nodo 95
   (`p_cella`, `p_campo`, `p_traccia`, `p_messaggio`) **restano senza fonte**. Il fuoco a vista del Patto si può spostare;
   le porte verso i civili no. Oggi la conseguenza resterebbe solo dalla parte del Patto, e non verso i civili.

---

## 2. Errori delle difese

### 2.1 Inventario

| # | Valore | File:riga | Oggi | Etichetta di oggi |
|---|---|---|---|---|
| E1 | eco sbagliata dell'HPI dell'I-HAWK entro 400 m | `data/scenari/nato_fulda.toml:62` (`p_eco_sbagliata`) | 0,35 | STIMA |
| E2 | due tracce si fondono sul quadro | `engine/app/quadro_radar.cpp:19` (`P_FONDE`) | 0,1 al s | STIMA, «nessun dato» |
| E3 | due tracce correlate si scambiano | `engine/app/quadro_radar.cpp:19` (`P_SCAMBIA`) | 0,02 al s | STIMA, «nessun dato» |
| E4 | porta 1: l'eco più grossa nella cella vince | `data/scenari/errore_095.toml:12` (`p_cella`) | 0,5 | PROPOSTA DI GIOCO |
| E5 | porta 1: la sorgente più grossa nel campo IR vince | `errore_095.toml:15` (`p_campo`) | 0,5 | PROPOSTA DI GIOCO |
| E6 | porta 2: la traccia sbagliata, per gradino | `errore_095.toml:22` (`p_traccia`) | 0,05 / 0,15 / 0,25 / 0 | PROPOSTA DI GIOCO |
| E7 | porta 3: l'identificazione a vista non risale | `errore_095.toml:27` (`p_messaggio`) | 0,05 / 0,15 / 0,25 / 0 | PROPOSTA DI GIOCO |
| E8 | porta 3: di notte più facile | `errore_095.toml:28` (`notte_per`) | × 3 | PROPOSTA DI GIOCO |
| E9 | fuori corridoio: le nostre tracce su un complice | `errore_095.toml:43` (`complice`) | 0,3 | PROPOSTA DI GIOCO |
| E10 | fuoco a vista del Patto, in guerra, su chi non risponde | `data/scenari/patto_fulda.toml:217–332` (`p_fuoco_giorno`/`_notte`, 7 armi) | 0,05–0,5 | 32 §8.5, PROPOSTA DI GIOCO |
| E11 | il risponditore d'un aereo delle ondate tace | `data/scenari/avversario_098.toml:21` (`p_risponditore_guasto`) | 0,05 | STIMA, «nessun dato» |
| E12 | il controllore civile avvisa il traffico | `engine/app/controllore.cpp:18` (`P_AVVISA`) | 0,35 | STIMA (nota BFS 1971) |
| E13 | il controllore chiama i militari | `controllore.cpp:19` (`P_CHIAMA_IN_SALA`, `_FUORI`) | 0,3 / 0,1 | STIMA (C2) |
| E14 | rapporto ai militari | `controllore.cpp:22` (`P_RAPPORTO_AI_MILITARI`) | 0,5 | STIMA |
| E15 | un jet che attraversa le rotte, notato | `controllore.cpp:16` (`P_MIN_JET`) | 1,2 al min | STIMA |
| E16 | sotto tante battute l'eco è ignorata | `controllore.cpp:12` (`BATTUTE_S`) | 35 s | STIMA (23 §6.7) |

Fuori inventario, perché sono regole o gradino e non qualità: `divisore_crisi` (patto_fulda:29), `[nesso]`, `[dopo]`,
`[fuori_corridoio]` fuorché `complice`, `[in_ombra]`.

### 2.2 Le fonti

**Identificazione a vista dei serventi contraerei** (per E10):

- **Wright, A.D., *Performance of Ground Observers in Detecting, Recognizing, and Estimating Range to Low-Altitude
  Aircraft*, HumRRO TR 66-19, dicembre 1966, DTIC AD0645537** (L). 27 soldati, una settimana di addestramento.
  Riconoscimento «positivo» corretto 97,6 % sui jet, 89,5 % sugli aerei a elica; «provvisorio» 86,2 % e 64,4 %. Il punteggio
  in aula correla col campo (r parziale 0,61–0,81); l'acuità visiva no. **[M]**
- **Johnson, Barber, Lockhart, *Effect of Target Background and Aspect Angle on Performance of Stinger Teams in RADES*, ARI
  TR 822, settembre 1988, DTIC ADA207283** (L). 12 squadre Stinger, modellini in scala. Ostili identificati 0,83–0,92;
  l'elicottero amico identificato da 0,25 (di fronte, su terreno) a 1,00; **amici ingaggiati e abbattuti da 0,00 a 0,42**
  per condizione, media 0,33 su terreno e 0,08 contro il cielo (tab. 19–20, pp. 25–26). **[M]**
- **Barber, *SHORAD Engagement Performance Criteria Development and Validation*, ARI Research Note 91-06, 1990, DTIC
  ADA229197** (L). Prove 1988–89 su Stinger, Chaparral, Vulcan, **tre livelli d'esperienza** (allievi AIT, intermedi,
  esperti). Identificazione corretta 0,61–0,84; amici identificati 0,26–0,69; **amici ingaggiati 0,18–0,78; amici
  abbattuti 0,04–0,44**. Per esperienza: Stinger, MiG-27 0,72 (allievi) contro 1,00 (esperti), Su-25 0,79 contro 1,00;
  Vulcan, ala fissa, 0,57 contro 0,80. Gli autori attribuiscono le differenze all'«addestramento recente». **[M]**
- **Drewfs, Barber, ARI Research Note 90-12, 1990, DTIC ADA221020** (L), dati RADES 1987. Ala fissa: 75 % identificazioni
  corrette, 39 % amici ingaggiati, 35 % fratricidi; ala rotante 85 %, 23 %, 19 %. **[M]**
- Le tre fonti ARI concordano nell'ordine di grandezza del fuoco sugli amici: **[A]** per gli Stati Uniti del 1987–89.

**Fuoco amico delle difese aeree, a scala di guerra** (per E10, solo come contorno):

- 1973: 2100 missili arabi, 85 aerei abbattuti, 45 dei quali propri. Dunnigan, *How to Make War*, 1983, p. 123, citato da
  ARI TR 822 p. 1 (L) **[M]**, fonte secondaria; il dossier 13 §8.4 dà 45–60 **[B]**.
- Sicilia 1943: almeno 34 trasporti abbattuti dalla contraerea amica su 666 sortite (5 %). Shrader, *Amicicide*, CSI
  Research Survey 1, 1982, DTIC ADA211713, pp. 69–72 (L); OTA, *Who Goes There: Friend or Foe?*, OTA-ISC-537, 1993 (L),
  concorda nell'ordine di grandezza. **[A]** La correzione venne da «addestramento ed esperienza aggiuntivi».
- Desert Storm: nessun fratricidio terra-aria, Patriot in *weapons hold* permanente (OTA 1993 p. 55) **[M]**: è la regola
  d'ingaggio, non la qualità.

**Risponditori** (per E11):

- **Talotta, Wapelhorst, Shingledecker, *A Field Study of Transponder Performance in General Aviation Aircraft*,
  DOT/FAA/CT-97/7, dicembre 1997** (L). 548 transponder civili americani, aerei d'età mediana 28 anni: **12 % non
  rilevabili o a tratti**, 17 % con problemi funzionali, 3,8 % con errore di quota oltre 200 ft. **[M]** per il dato,
  **[B]** come analogia: civile, 1997, non IFF militare.
- Rust 1987: piloti inesperti del reggimento in esercitazione dimenticavano le impostazioni IFF (dossier 13 §8.4) **[B]**,
  nessun numero.

**Controllori civili** (per E12–E16):

- **Thackray, Touchstone, FAA-AM-82-1, aprile 1982** (L). Laboratorio, 16 tracce, cambi di quota anomali: controllori
  esperti circa 2 mancati su 640, non addestrati circa 13–23 su 640 (CALCOLO del compilatore dalla tabella). Tempi che
  crescono dopo 90 minuti. **[M]**
- **Thackray, Bailey, Touchstone, FAA-AM-77-18, 1977** (L): latenza che cresce con la densità di tracce e col turno. **[M]**
- Misurano il cambio di quota nel blocco dati, **non** un'eco primaria senza risposta, né l'avviso, né la chiamata.

**Radar e tracce** (per E1–E3, E6): solo il qualitativo «l'osservatore vede ciò che si aspetta» (OTA 1993 p. 17) **[M]**;
Vincennes 1988, numero di traccia riassegnato (rapporto Fogarty, NHHC H-Gram 020, (S)) **[M]**, un caso solo; un operatore
degli anni '60 teneva al più circa 6 tracce (APL Technical Digest 13/1, (S)) **[B]**. Dell'HPI (AN/MPQ-46) nessun dato
pubblico su fascio, risoluzione Doppler o aggancio fra due echi.

### 2.3 Valore per valore

| # | Oggi | Forbice proposta | Fonte | Grado | La qualità può usarla? |
|---|---|---|---|---|---|
| E1 | 0,35 | **nessuna: resta fisso** | nessun dato sull'HPI | — | — |
| E2 | 0,1/s | **nessuna: resta fisso** | nessuno studio su tracce fuse da operatori | — | — |
| E3 | 0,02/s | **nessuna: resta fisso** | Vincennes è un caso solo | — | — |
| E4 | 0,5 | **nessuna: resta fisso** | — | — | — (sarebbe anche il cercatore: guida delle armi) |
| E5 | 0,5 | **nessuna: resta fisso** | — | — | — (idem) |
| E6 | 0,05/0,15/0,25 | **nessuna: resta fisso** | OTA 1993 solo qualitativo | — | — |
| E7 | 0,05/0,15/0,25 | **nessuna: resta fisso** | nessuna fonte sul messaggio che si perde | — | — |
| E8 | × 3 | **nessuna: resta fisso** | — | — | — |
| E9 | 0,3 | **nessuna: resta fisso** | — | — | — |
| E10 | p per arma e luce | **[p × 0,7 ; p × 1,4]**, al più 0,9: rapporto 2 fra i capi | ARI RN 91-06 (esperienza), RN 90-12, TR 822 (fuoco sugli amici 0,04–0,44) | **[M]** il rapporto (Vulcan 0,43 contro 0,20 d'errore; Stinger 0,21–0,28 contro 0), **[A]** l'ordine di grandezza | **Sì.** È una soglia su un numero già estratto (l'incontro, `incontro_s`): nessuna estrazione nuova. Non tocca portata, vista, armi né regole: la regola d'ingaggio (guerra, fuori dal piano, senza IFF) decide **se** può sparare; la qualità solo **quanto volentieri** sbaglia. Livello: quello del **Patto** (scenario) |
| E11 | 0,05 | **[0,05 ; 0,12]**, solo verso l'alto | FAA CT-97/7; Rust 1987 | **[B]** (analogia civile) | **Sì**, solo «in addestramento» verso 0,12; gli altri livelli restano 0,05 (nessuna fonte sotto). Livello del Patto |
| E12 | 0,35 | **nessuna: resta fisso** | nota BFS 1971 (23 §6.7) dice solo «nella maggior parte dei casi nessuno» [A]: è un tetto sotto 0,5, non una forbice per addestramento | — | — |
| E13 | 0,3 / 0,1 | **nessuna: resta fisso** | C2 «solo a volte» | — | — |
| E14 | 0,5 | **nessuna: resta fisso** | — | — | — |
| E15 | 1,2/min | **nessuna: resta fisso** | Thackray misura un'altra cosa | — | — |
| E16 | 35 s | **nessuna: resta fisso** | — | — | — |

**Punti proposti per E10** (PROPOSTA DI GIOCO dentro il rapporto 2 della fonte): in addestramento p × 1,4; di linea p;
esperto p × 0,85; scelto p × 0,7. Esempio, Strela-2M di giorno: 0,7 / 0,5 / 0,425 / 0,35. Con la fonte si legge così:
il servente poco addestrato sbaglia di più e **spara di più sull'aereo che non risponde**, cioè sul Prizrak e sugli amici
fuori dal piano. È il «più pericoloso per gli amici» del Patto; per i civili, con le porte del nodo 95 ferme, no.

**Che cosa non si trova.** La parte del 1986 sovietico: nessun dato su serventi del Patto misurati (dossier 13 §8.4: casi di
fuoco amico sovietico 1983–89 non trovati).

---

## 3. Disciplina delle emissioni

### 3.1 Inventario

| # | Valore | File:riga | Oggi | Etichetta di oggi |
|---|---|---|---|---|
| M1 | dopo un'antiradar vista, i radar tacciono dopo | `data/scenari/nato_fulda.toml:34` (`radar_spento_dopo_s`) | 4 s | STIMA, «nessuna fonte dà tempi» (04 §6.4) |
| M2 | per quanto tacciono | `nato_fulda.toml:35` (`radar_spento_per_s`) | 90 s | STIMA |
| M3 | entro che distanza | `nato_fulda.toml:36` (`radar_spento_entro_m`) | 40 km | STIMA |
| M4 | esche: al sito lasciato in crisi; dopo la scoperta | `data/scenari/avversario_097.toml:30–31, 54` (`p_esca`, `p_esca_scoperti`, `p_esca_guerra_fredda`) | 0,2 / 0,4 / 0,5 | STIMA (05 §5.3; 18 §5.3 [B]) |
| M5 | l'interrogatore del Patto interroga ogni | `data/scenari/patto_fulda.toml:34` (`iff_ogni_s`) | 20 s | STIMA |
| M6 | dopo la scoperta, i SAM non pronti si accendono; foto coperte | `avversario_097.toml:49, 52` (`sam_pronti`, `coperte_x`) | sì; × 2 | STIMA; PROPOSTA DI GIOCO |

Nel motore **non c'è** un numero per «quanto resta acceso un radar di tiro» né una probabilità di non spegnersi: davanti a
un'antiradar vista ogni radar entro M3 tace, sempre.

### 3.2 Le fonti

- **Nalty, B.C., *Tactics and Techniques of Electronic Warfare: Electronic Countermeasures in the Air War Against North
  Vietnam, 1965–1973*, Office of Air Force History, 1977** (L, circa l'87 % del testo, da una copia non ufficiale senza
  pagine). Storia ufficiale **[A]**.
- **GWAPS, *Gulf War Air Power Survey*, vol. II, 1993, DTIC ADA279742**, pp. 130–133, 155–156 (L, OCR da archive.org) **[A]**.
- **Deeney, J.J. IV, *Finding, Fixing, and Finishing the Guideline*** (tesi, ente e anno non indicati), che cita A. Price,
  *History of US Electronic Warfare* vol. III, pp. 94–95 (L) **[M]**.
- **Lambeth, B.S., «Kosovo and the Continuing SEAD Challenge», *Aerospace Power Journal*, estate 2002** (da RAND
  MR-1365-AF) (L) **[M]**.
- **Kopp, C., «Desert Storm: The Electronic Battle», *Australian Aviation*, 1993** (L) **[M/B]**.
- Ricordi di veterani sovietici del Vietnam (col. A.Ya. Petrov e altri), forums.airbase.ru, 2007 (L) **[B]**;
  A.D. Rožkov, riassunto su qrz.ru, 2018 (L) **[B]**.

### 3.3 Che cosa dicono

| Che cosa | Dato | Fonte | Grado |
|---|---|---|---|
| Spegnersi dopo un lancio | Vietnam: gli operatori si spegnevano «as soon as they detected a Shrike launch», senza secondi; il lancio si riconosceva da un cambio dell'eco sullo schermo | Nalty; Rožkov | [A] il fatto, nessuna cifra |
| Quanti si spengono | Vietnam, apr.–set. 1972: USAF 908 antiradar, 185 radar spenti (~20 %); Marina e Marines 1425 e 521 (~37 %). Desert Storm, prima notte: 45 % degli HARM dei Weasel manda il radar «fuori aria» | Nalty nota 48; GWAPS p. 133 (cita IDA D-1076) | **[A]** |
| Per quanto | un radar «muto per il resto della missione»; dopo la prima settimana del 1991 i radar restano spenti o lampeggiano; l'attività di SAM e contraerea scende di oltre il 90 % | Nalty nota 24; GWAPS pp. 133, 156 | [A], ma in minuti o giorni, non in secondi |
| Distanza | nessuna; lo Shrike partiva da 15–25 km, poi 10–15 | Rožkov | [B] |
| Emissione per ingaggio | 1965–66: Fan Song accese 4–6 ore di fila, 12–23 accensioni al giorno; dopo i Wild Weasel da «10 or 12 minutes» a «3 minutes or less»; con Price, da fino a 5 minuti a **meno di 30 s** dalla prima emissione all'ingaggio; 1969–72, «a few seconds before launching». Kosovo 1999: emissioni di ~20 s | Petrov [B]; Nalty nota 29 [A]; Deeney/Price [M]; Lambeth [M] | [A] per gli estremi, [M] per i 20–30 s |
| Esperienza | equipaggi «trained not to emit until actually conducting an engagement»; gli iracheni 1991 «utterly inept» nella disciplina | Deeney/Price; Kopp | [M]; [B] |

### 3.4 Valore per valore

| # | Oggi | Forbice proposta | Fonte | Grado | La qualità può usarla? |
|---|---|---|---|---|---|
| M1 | 4 s | **nessuna: resta fisso** | nessuna fonte in secondi | — | — |
| M2 | 90 s | **nessuna: resta fisso** | la storia indica tempi **più lunghi** (minuti, la missione), mai cifre | — | — |
| M3 | 40 km | **nessuna: resta fisso** | — | — | — (è anche una portata) |
| M4 | 0,2 / 0,4 / 0,5 | **nessuna: resta fisso** | le esche c'erano [B], nessuna frequenza | — | — |
| M5 | 20 s | **nessuna: resta fisso** | — | — | — |
| M6 | sì; × 2 | **nessuna: resta fisso** | — | — | — |

**Due modelli che il motore non ha, con fonte** (da decidere; non sono forbici di valori che ci sono):

1. **Non tutti si spengono.** Probabilità che un radar taccia davanti a un'antiradar vista: **0,20–0,45** **[A]**
   (Vietnam 1972, Desert Storm 1991), «quasi sempre» per gli equipaggi addestrati dai sovietici nel 1966 **[B]**. Oggi è 1.
   Servirebbe un numero nuovo per radar e lancio, cioè un'estrazione nuova sul nastro.
2. **Radar accesi il minimo.** Tempo d'emissione del radar di tiro per ingaggio: equipaggio nuovo **3–12 minuti**, esperto
   **20–30 s** **[A]/[M]**. Oggi un radar di tiro emette quando ha il bersaglio, senza un tempo; il modello cambierebbe chi
   vede chi (il localizzatore del Prizrak e l'antiradar), quindi tocca le firme in emissione: decisione dell'utente.

---

## 4. Piloti da caccia

### 4.1 Inventario

| # | Valore | File:riga | Oggi | Etichetta di oggi |
|---|---|---|---|---|
| P1 | reazione all'avvisatore radar | `data/scenari/nato_fulda.toml:49` (`rwr_reazione_s`) | 2 s | STIMA |
| P2 | virata d'evasione: g e durata | `nato_fulda.toml:50–51` (`evasione_g`, `evasione_s`) | 6 g, 12 s | STIMA |
| P3 | missile visto: fumo di giorno, fiamma di notte | `nato_fulda.toml:52–53` (`missile_visto_m`, `_notte_m`) | 6 km, 12 km | STIMA |
| P4 | vista dell'intercettore di giorno | `engine/app/caccia.cpp:25`, `caccia_segnali.cpp:22` (`VISTA_GIORNO_M`) | 5 km | STIMA (23 §3.3, §6.8) |
| P5 | vista di notte, a luci spente e accese | stessi (`VISTA_NOTTE_SPENTO_M`, `_ACCESO_M`) | 400 m, 8 km | STIMA |
| P6 | tempo per identificare | `caccia.cpp:27`, `caccia_segnali.cpp:23` (`IDENTIFICA_S`) | 15 s | STIMA |
| P7 | distanza d'identificazione | `caccia.cpp:27` (`IDENTIFICA_M`) | 600 m | STIMA |
| P8 | cadenza della guida da terra | `caccia.cpp:23` (`GCI_NATO_S`, `GCI_PATTO_S`) | 20 s, 30 s | dal 23 §5.8 |
| P9 | scorta: capo di fianco, gregario dietro | `caccia.cpp:26` (`SCORTA_FIANCO_M`, `_DIETRO_M`) | 150 m, 1800 m | 23 §4.6 |
| P10 | colpo a segno del cannone | `caccia.cpp:29` (`P_COLPO`) | 0,2 | STIMA, «nessuna balistica» |
| P11 | numeri dei segnali (posizioni, tempi d'attesa, seguire, fuga, circuiti) | `engine/app/caccia.hpp:116–142` (`NumeriSegnali`) | ~40 valori | STIMA, alcuni dal 37 |
| P12 | intercettazione notturna col radar | `caccia.hpp:142` (`radar_coda_s`, `radar_riprova_s`, `radar_perso_s`, `faro_trova_s`) | 120, 90, 8, 3 s | STIMA |
| P13 | il reparto senza traccianti | `caccia.hpp:131` (`p_senza_traccianti`) | 1/3 | STIMA sul caso del 1983 |
| P14 | il segnale del Prizrak visto al bordo, letto di notte | `engine/app/segnali.hpp:57–58` (`P_BORDO`, `P_LETTO_NOTTE`) | 0,5; 0,75 | STIMA («spesso», 37) |

### 4.2 Le fonti

- **Watson, A.B. (NASA Ames), «Predicting Visibility of Aircraft», *PLoS One* 4(5):e5594, 2009** (L), che riporta
  **Howell, W.D., *Determination of daytime conspicuity of transport aircraft*, Civil Aeronautics Administration, 1957**:
  piloti che cercano un DC-3 in rotta di collisione, di giorno, lo vedono in media **fra 5,5 e 8,7 km** secondo le
  condizioni; chi sa da dove arriva lo vede più lontano. **[M]** (Howell visto attraverso Watson).
- **Dossier 23 §3.3** (riga 639): «5–10 s per identificare a vista» `[HK-BF]` **[B]**; **§5.8**: GCI in intercettazione,
  Patto ogni 10–60 s `[ACIG-KAL]` **[B]**; NATO ogni 10–30 s, nella tabella «per il generatore (STIMA)», **senza fonte**.
- **Weiss, H.K., «Systems Analysis Problems of Limited War», *Annals of Reliability and Maintainability* 5, 1966,
  pp. 305–306** (L). La probabilità di morire nel combattimento decisivo cala nettamente dal 1° al 5° e resta circa
  0,02 fra il 10° e il 30°; gli assi fra 0,01 e 0,03. **[A]** per il fatto; nessun numero del motore gli corrisponde.
- **Boyne, W.J., «Red Flag», *Air Force Magazine*, novembre 2000** (L): la maggior parte delle perdite nelle prime 10
  missioni, studi non citati **[B]**; **Correll, J.T., «Against the MiGs in Vietnam», *Air Force Magazine*, ottobre 2019**
  (L): il 65 % delle perdite USAF in combattimento difensivo **[M]**.
- **Classi di qualifica dei piloti sovietici** (znanierussia.ru, (L)): 3ª classe 300 ore, giorno e meteo semplice; 2ª, 400
  ore, notte con meteo semplice; 1ª, 500 ore, giorno e notte coi minimi. Senza fonte né anno per le ore **[B]**. Ore annue
  nel GSVG 110–140 da forum **[B]**.
- **Cafarelli, D., tesi MIT 1998** (S): il tempo di reazione all'avvisatore missili cresce coi falsi allarmi **[M]** per
  l'andamento; i secondi sono nel PDF, non aperto.

### 4.3 Valore per valore

| # | Oggi | Forbice proposta | Fonte | Grado | La qualità può usarla? |
|---|---|---|---|---|---|
| P1 | 2 s | **nessuna: resta fisso** | Cafarelli lega il ritardo ai falsi allarmi, non all'esperienza, e senza cifre lette | — | — |
| P2 | 6 g, 12 s | **nessuna: resta fisso** | solo descrizioni della manovra | — | — (sarebbe anche cinematica) |
| P3 | 6 km, 12 km | **nessuna: resta fisso** | — | — | — (portata) |
| P4 | 5 km | **5,5–8,7 km** per un DC-3 | Howell 1957 via Watson 2009 | **[M]** | **No**: è una portata dell'occhio (chi vede, da dove), e il bersaglio della prova è grande come un aereo di linea. Il valore di oggi sta sotto la forbice, plausibile per un caccia; utile per i voli civili visti dai caccia, non per la qualità |
| P5 | 400 m, 8 km | **nessuna: resta fisso** | nessun dato notturno (anche 23 §6.8) | — | — |
| P6 | 15 s | **5–10 s** | dossier 23 §3.3 `[HK-BF]` | **[B]** | **Da decidere.** È un tempo del pilota, non una portata: la qualità potrebbe usarlo. Ma 15 s sta **fuori** dalla forbice: o il nodo porta «di linea» dentro (10 s; cambia il motore e i nastri, va con una regola), o la qualità lascia stare il valore. Se si porta dentro: in addestramento 10, di linea 10, esperto 7,5, scelto 5 (PROPOSTA DI GIOCO) |
| P7 | 600 m | **nessuna: resta fisso** | — | — | — |
| P8 | 20 s; 30 s | **Patto 10–60 s**; NATO **nessuna: resta fisso** (il 10–30 s del 23 §5.8 è STIMA) | dossier 23 §5.8 `[ACIG-KAL]` | **[B]** | **Sì, per il Patto**, con un punto per livello, nessuna estrazione: 60 / 30 / 20 / 10 (in addestramento / di linea / esperto / scelto; PROPOSTA DI GIOCO). È la catena a terra, non la cinematica: il nodo verifichi che `ReazioneAerea::gci` (`caccia.cpp:348`) dia solo frasi e vettori, non la guida del caccia |
| P9 | 150 m, 1800 m | **nessuna: resta fisso** | è il posto della scorta (23 §4.6), non bravura | — | — |
| P10 | 0,2 | **nessuna: resta fisso** | Boyne/Blesse solo qualitativo; nessun dato per raffica | — | — (è anche l'esito dell'arma) |
| P11 | ~40 valori | **nessuna: restano fissi** | — | — | — |
| P12 | 120, 90, 8, 3 s | **nessuna: restano fissi** | solo testi sovietici qualitativi (JPRS, (S)) | — | — |
| P13 | 1/3 | **nessuna: resta fisso** | è la dotazione del reparto, non la qualità | — | — |
| P14 | 0,5; 0,75 | **nessuna: restano fissi** | Wright 1966 misura il riconoscimento da terra, non un segnale letto in volo | — | — |

**Tenuta del contatto, uso dell'energia, disciplina del carburante** (le righe dei piloti in docs/10 §3.7): nel motore non
ci sono numeri che li dicano, e in rete non si è trovato niente di quantitativo. Weiss **[A]** e le classi sovietiche
**[B]** dicono che l'esperienza conta molto e chi vola di notte e col maltempo; non danno forbici per valori del gioco.

---

## 5. Trovati per strada

- **L'occhio di chi sta ai pezzi** (`nato_fulda.toml:41`, `beta` 30 000): il dossier 23 §6.8 e il 07 §5.2 danno, dal
  modello di Andrews, β 17 000 per chi non è avvisato e 140 000 per chi lo è **[A]**. È una forbice con fonte, ma è la
  vista (chi vede, quando): fuori dalla regola della qualità. L'avviso è già nel motore (× 3).
- **La catena dell'I-HAWK** (`slice_fulda.toml` `[catena_ihawk]`, `[centro]`): fuori dalle tre famiglie. Il dossier 04
  dà la catena d'ingaggio «circa 30 s» (belgi) e «35 s» (GlobalSecurity) **[M]**, un valore e non una forbice; i ritardi
  10–30 e 15–60 s del commento in `slice_fulda.toml` sono STIMA. Per la decisione dell'utente restano fissi.

---

## 6. Conti

| Famiglia | Voci | Con fonte, usabili | Con fonte, da decidere | Con fonte, non per la qualità | Fisse |
|---|---|---|---|---|---|
| Errori | 16 | 2 (E10, E11) | — | — | 14 |
| Emissioni | 6 | — | — | — | 6 |
| Piloti | 14 | 1 (P8) | 1 (P6) | 1 (P4) | 11 |
| **Totale** | **36** | **3** | **1** | **1** | **31** |

Più due modelli con fonte che il motore non ha (§3.4): la probabilità di spegnersi e il tempo d'emissione per ingaggio.

---

## 7. Lacune

- Nessuna fonte sul 1986 tedesco, nessun dato misurato su serventi, operatori o piloti del Patto.
- Non aperti o non letti (siti che rifiutano): Project Red Baron II e III (DTIC ADC003627–9); Locke, *Air Superiority / Red
  Flag* (Air University); IDA, *Flying Hours and Aircrew Performance*, 1990; Houck, Waag et al. (SARS, Armstrong Lab);
  Cafarelli 1998 (PDF); Hewitt, *Planting the Seeds of SEAD* (1992); Werrell, *Archie to SAM*; DTIC ADA586117, AD0739923,
  ADA064274, AD0676791, ADA083960; FM 44-90 (HAWK, 1977) solo a catalogo; testo intero OTA 1993 da princeton.edu;
  valutazioni CIA del 1985 sulle aviazioni del Patto.
- Senza esito: percentuali HumRRO sui serventi Redeye; studi tedeschi o britannici; fuoco amico siriano 1973; elenco dei
  fratricidi argentini alle Falkland; scambio di tracce su PPI; dati dell'HPI; guasti IFF Mark XII; studi FAA sulle echi
  primarie ignote; tempi di spegnimento in secondi (NATO, sovietici, fattori umani); Medio Oriente 1973 e Bekaa 1982;
  tempo di reazione all'RWR; distanza a cui si vede un missile; intercettazione notturna; colpi a segno per raffica.
- Una soglia di 5 km per lo spegnimento compare in un riassunto di ricerca senza pagina d'origine: non usata.
- Il «95 % in 6 giorni» di Desert Storm circola solo su siti secondari; GWAPS dice «oltre il 90 %», senza il giorno.

---

## 8. Fonti

| Sigla | Fonte | Dove |
|---|---|---|
| `[HUMRRO-66]` | Wright, *Performance of Ground Observers…*, HumRRO TR 66-19, 1966 | DTIC AD0645537 (copia web.archive.org) |
| `[ARI-822]` | Johnson, Barber, Lockhart, ARI TR 822, 1988 | DTIC ADA207283 (idem) |
| `[ARI-91-06]` | Barber, ARI Research Note 91-06, 1990 | DTIC ADA229197 (idem) |
| `[ARI-90-12]` | Drewfs, Barber, ARI Research Note 90-12, 1990 | DTIC ADA221020 (idem) |
| `[SHRADER]` | Shrader, *Amicicide*, CSI Research Survey 1, 1982 | DTIC ADA211713 (idem) |
| `[OTA-93]` | OTA, *Who Goes There: Friend or Foe?*, OTA-ISC-537, 1993 | copia letta fuori da princeton.edu |
| `[DUNNIGAN]` | Dunnigan, *How to Make War*, 1983, p. 123 | citato in `[ARI-822]` p. 1 |
| `[FAA-97]` | Talotta, Wapelhorst, Shingledecker, DOT/FAA/CT-97/7, 1997 | FAA Technical Center |
| `[FAA-82]` | Thackray, Touchstone, FAA-AM-82-1, 1982 | FAA CAMI |
| `[FAA-77]` | Thackray, Bailey, Touchstone, FAA-AM-77-18, 1977 | FAA CAMI |
| `[NALTY]` | Nalty, *Tactics and Techniques of Electronic Warfare…*, Office of Air Force History, 1977 | copia su allworldwars.com |
| `[GWAPS-2]` | *Gulf War Air Power Survey*, vol. II, 1993 | DTIC ADA279742 (archive.org) |
| `[DEENEY]` | Deeney, *Finding, Fixing, and Finishing the Guideline* (cita Price, vol. III) | allworldwars.com |
| `[LAMBETH]` | Lambeth, «Kosovo and the Continuing SEAD Challenge», *Aerospace Power Journal*, 2002 | ausairpower.net |
| `[KOPP-DS]` | Kopp, «Desert Storm: The Electronic Battle», 1993 | ausairpower.net |
| `[AIRBASE-VN]` | ricordi di veterani sovietici del Vietnam, 2007 | forums.airbase.ru, t37114 |
| `[ROZKOV]` | Rožkov, riassunto, 2018 | qrz.ru |
| `[WATSON]` | Watson, «Predicting Visibility of Aircraft», *PLoS One*, 2009 (con Howell 1957) | https://pmc.ncbi.nlm.nih.gov/articles/PMC2680596 |
| `[WEISS]` | Weiss, «Systems Analysis Problems of Limited War», 1966 | https://gwern.net/doc/statistics/decision/1966-weiss.pdf |
| `[BOYNE]` | Boyne, «Red Flag», *Air Force Magazine*, 11/2000 | airandspaceforces.com |
| `[CORRELL]` | Correll, «Against the MiGs in Vietnam», *Air Force Magazine*, 10/2019 | airandspaceforces.com |
| `[KLASS]` | «Классная квалификация военного лётчика» | znanierussia.ru |
| `[CAFARELLI]` | Cafarelli, tesi S.M., MIT, 1998 | https://dspace.mit.edu/handle/1721.1/36094 |
| dossier 23 | §3.3, §5.8, §6.7, §6.8 | questo repository |
| dossier 13 | §8.4 | questo repository |
| dossier 32 | §8.5 | questo repository |
| dossier 04 | catena dell'I-HAWK | questo repository |

**Date, numeri e citazioni vanno ricontrollati sull'originale** prima di farne testo di gioco o di manuale: buona parte è
stata letta attraverso uno strumento che riassume.
