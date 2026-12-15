# 40 — Macchine fotografiche, interpretazione e fascicolo del bersaglio: la ricognizione sovietica vista da vicino (dossier per «Prizrak»)

> Ricerca **Q7** del catalogo (`docs/09`): «Manuali d'interpretazione, macchine fotografiche, forma del fascicolo». Serve
> ai nodi della tappa 3, la ricognizione aerea (`docs/05_concept_ricognizione.md`): fotoregistratore della torretta e
> fisica dell'immagine, contenitore di baia «Rakurs», fascicolo, identificazione, rientro col tavolo luminoso.
>
> **Approfondisce il dossier 18 senza ripeterlo.** Reparti, aerei, satelliti, NATO, missioni, la scala NIIRS con la
> tabella STANAG 3769, le formule di GRD, mosso e Koschmieder e i casi di prova stanno nel 18 (§2–§11). Qui si aggiunge
> solo ciò che è nuovo o più preciso, e si dice quando un dato del 18 o di `docs/05` regge o va corretto.
>
> Compilato il 15/12/2026. È solo ricerca: codice, `data/`, manuale e `docs/05` non sono stati toccati. Nessuna proposta
> entra nel gioco per il fatto di essere qui: decidono l'utente e i nodi.

---

## 0. Come si legge

**Confidenza** come negli altri dossier: **[A]** fonte primaria o due fonti indipendenti concordi; **[M]** una fonte
affidabile; **[B]** fonte debole, per analogia, deduzione o fonti in conflitto. **STIMA**, **CALCOLO** e **PROPOSTA DI
GIOCO** sono del compilatore, mai fatti. Ogni fonte è **(L)** se il testo è stato letto, **(S)** se se ne è visto solo
l'estratto o un riassunto. Sigle delle fonti tra parentesi quadre, elenco al §10.

**Come è stata fatta la ricerca.** Prima `docs/05` e il dossier 18 (§3, §8–§10, §12). Poi ricerche in rete del
15/12/2026, in russo e in inglese. **Si è cercato e scaricato senza chiedere**, come da regola del progetto: le pagine e i
PDF stanno fuori dal repository, nel blocco di lavoro della sessione. Nessun file è stato aggiunto al repository oltre a
questo dossier e alla riga del README.

**Le fonti nuove più forti**, dette subito:
- **Il catalogo del museo di fotografia di Igor' Ustinov** (rus-camera.ru): schede delle macchine aeree di KMZ e KOMZ
  con focale, apertura, formato, scorta di pellicola, angolo, quote e massa. Sito di un collezionista, ma con dati da
  schede tecniche di fabbrica: **[M]**.
- **Il manuale d'uso in combattimento del MiG-29** (metodico per il pilota): la scheda del fotoregistratore **ФКП-ЕУ**,
  cioè il parente vero del «FKP» di `docs/05`. **[A]** per il MiG-29.
- **Sette articoli di «Военная мысль»** (edizione speciale riservata dello Stato maggiore, anni '60–'70), tradotti
  dalla CIA e declassificati nel 2012: tempi veri dal negativo bagnato al rapporto, capacità dei laboratori, distanze di
  scoperta a vista, durata delle reti mimetiche, preavviso dei satelliti. Sono **fonti sovietiche primarie [A]**, ma
  **vent'anni prima del 1986**: dove contano, lo si dice.
- **Due manuali di Voenizdat sull'interpretazione**: Баньковский, Мархилевич, Карпович, *Военное дешифрирование
  аэроснимков* (1948, testo per le scuole del servizio aerofotografico) e Паша, Петин, Щеглов, *Использование
  аэроснимков в войсках* (1957). Metodo, segni smascheranti, lenti, stereo, tabella delle scale per classe d'oggetto,
  forma dei prodotti. **[A]** per la dottrina dell'epoca; vecchi per i numeri della pellicola.
- **Le norme federali di navigazione dell'aviazione di Stato russa** (ФАП штурманской службы, 2007): che cosa ogni
  equipaggio prepara e studia sul bersaglio. Post-sovietiche, discendono dal manuale sovietico; per il 1986 valgono
  **[M]** per analogia.

**Nessuna risposta è stata bloccata da un filtro di sicurezza.** Hanno rifiutato lo scaricamento automatico cia.gov e
apps.dtic.mil (le traduzioni CIA si sono lette dalle copie di archive.org); arsenal-info.ru non ha risposto.

---

## 1. Sintesi

1. **Il «FKP» del Prizrak ha un parente vero, ed è del 1983.** Il **ФКП-ЕУ** del MiG-29 fotografa insieme l'esterno e
   i dati del collimatore su **pellicola da 35 mm, 20 m, fotogramma 25 × 25 mm**. Scatta da solo **un fotogramma ogni
   1,75 s** col radar acceso, **uno al secondo** a bersaglio agganciato, **8–10 al secondo** al grilletto; posa 1/20 s;
   portata utile 3 km **[A]**. Fanno circa **700 fotogrammi** (CALCOLO). I `300` di `docs/05` sono prudenti; la serie a
   1 Hz regge.
2. **La panoramica vera del Su-24MR è più capiente di quella proposta.** AP-402M: 90,5 mm f/3,5, fotogramma **68 × 286
   mm**, **240 m** di pellicola da 80 mm (480 m nell'AP-402), angolo di scansione **160°**, quote **20–2000 m**, 55–62 kg
   **[M]**. Copre una striscia di **10 × quota** e, per carica, un percorso di **500 × quota** **[M]**. A 200 m e 950
   km/h sono circa **800 fotogrammi e 6–7 minuti** (CALCOLO), non due cassette da 400 da 4 minuti.
3. **La «obliqua da 1000 mm» del Su-24MR è incerta.** 16va.be dà all'A-100 1000 mm **[M]**. La wiki russa (da 2fly.kz)
   le dà invece 50–2000 m, striscia 6 × quota e 0,3–0,4 m, valori da focale corta **[B]**. Una 1000 mm sovietica
   documentata è l'**AFA-42/100**, obiettivo **Телемар-7М**: f/7, **33 linee/mm al centro**, campo 24° **[M]**. In volo
   rende meno di 33: la riga «50 linee/mm» del caso 4 del dossier 18 non vale per una sovietica.
4. **IR a righe «Zima»: i ±60° di `docs/05` reggono, le quote no.** Quote **200–1000 m**, striscia **3,4 × quota** (±60°),
   risoluzione angolare tra **0,3 e 9 minuti d'arco** **[B]** (una fonte sola). La TV Aist-M: 200–1000 m, 9 × quota, 0,56
   m; il laser Shpil'-2M: 150–500 m, 4 × quota, 0,3 m **[B]**.
5. **L'ELINT del KKR registrava su pellicola, non su nastro, e capiva solo il lato.** SRS-13 Tangazh: frequenza
   portante, frequenza di ripetizione e **lato, destra o sinistra**; settori di 25–30°; **5–10 ore** di registrazione su
   pellicola umida. A terra servivano **circa 8 ore d'analisi per ogni ora registrata** **[M]**. L'ellisse da 3–5° di
   `docs/05` è più fine di qualunque dato trovato.
6. **Dal negativo bagnato al rapporto: minuti in laboratorio, ore nella catena.** Il laboratorio leggeva il negativo
   bagnato, ricavava le coordinate e cifrava il messaggio in **12–15 minuti**; il rapporto arrivava al fronte in **1–3
   ore** **[A]** (esercitazione del 1965–66). Dati dal negativo bagnato **circa un'ora dopo l'atterraggio** **[A]**.
   Primi anni '60: i laboratori sviluppavano solo il **40–50 %** del materiale di una giornata, e gli interpreti dei
   reggimenti erano **soldati di leva** **[A]**.
7. **Il rapporto in volo esisteva ed era codificato.** Si usavano una **carta codificata** e una **tavola dei segnali**
   concordate con l'armata aerea. Trasmettere un rapporto richiedeva meno di un minuto senza ricifrare le coordinate. Per
   preparare 1–2 bersagli servivano **15 minuti in un monoposto** e 11 in un biposto **[A]**.
8. **Il metodo sovietico d'interpretazione è scritto e semplice.** Distingue i **segni smascheranti diretti** (forma,
   dimensioni, tono) dagli **indiretti** (posizione, legami con altri oggetti, tracce d'attività, ombra portata). I
   requisiti sono quattro: completezza, precisione (**conteggi entro il 10 %**), rapidità e forma del «fotodonesenie».
   Gli strumenti: lenti da **2–2,5×, 4×, 6,5–8×, 10× con scala**, stereoscopio ЛЗ-3 da 1,5×, coppie con il **60 %** di
   sovrapposizione **[A]**.
9. **Una scala sovietica d'interpretabilità c'era, ma per scale e non per gradi.** La tabella di Voenizdat del 1957 dà,
   per ogni classe d'oggetto, la scala che serve a «decifrare senza particolari difficoltà». Con le pellicole d'allora
   corrisponde a **0,2–0,8 m per coppia di linee**. Se l'oggetto è mimetizzato servono dettagli **1,5 volte** più fini
   **[A]**. NIIRS nasce nel 1974 negli USA; la NATO la adotta a metà anni '70 come IIRS, con una tabella di GRD **[A]**.
10. **Il fascicolo sovietico è la «carta del bersaglio» dell'equipaggio, più i prodotti dell'interprete.** Ogni
    equipaggio prepara una **carta del bersaglio a grande scala** e studia il bersaglio su **carte dei bersagli,
    plastici, fotoschemi e rapporti di chi ci ha già volato**. Deve sapere anche se ci sono **oggetti finti che lo
    imitano** **[M]**. L'interprete consegna **foto-schemi di ricognizione** (1:5000–1:25 000) e **schemi di
    ricognizione** (1:10 000–1:200 000), oppure una **velina** («восковка») sulla foto con numero del fotogramma,
    foglio di carta e scala **[A]**. Nomi come «паспорт объекта» o «карточка цели» **non sono stati trovati** per la
    ricognizione aerea.

---

## 2. Macchine fotografiche e fotoregistratori, intorno al 1986

Le schede dei contenitori (KKR-1, KKR-2, BKR-1) e delle macchine del MiG-25 e dello Yak-28 sono nel dossier 18 §3.1–3.3.
Qui solo i numeri nuovi.

### 2.1 Fotoregistratori di bordo (ФКП): che cosa fotografavano

**Due nomi per la stessa sigla.** ФКП si scioglie in «фотоконтрольный прибор» (apparecchio di fotocontrollo) e, nel gergo
più vecchio, «фотокинопулемёт» (mitragliatrice fotografica) **[M]** `[RC-FKP21]` `[MIG29-BP]` (L).

| Apparato | Che cosa riprende | Dati | Su | Conf. |
|---|---|---|---|---|
| **ФКП-ЕУ** | **esterno e dati del collimatore (ИЛС) nello stesso fotogramma**: canale esterno 76,1 mm, canale interno in fibra ottica 27,8 mm | 35 mm; **20 m**; fotogramma **25 × 25 mm**; campo 18°50′ di lato, 26°20′ in diagonale; posa **1/20 s**; portata utile **3 km**; massimo **8–10 fotogrammi/s**; modi a fotogramma singolo e cinematografico; 7,2 kg in volo | MiG-29 (in servizio dal 1983) | [A] `[MIG29-BP]` (L); [M] `[RC-FKPEU]` (L) |
| ФКП-2-АВ | il mirino fisso: «controllo della giustezza della mira» | 74,74 mm; 35 mm; 24 × 24 mm; campo 18°; 1,0 kg | mirini fissi | [M] `[RC-FKPAV]` (L) |
| ФКП-2-1, -2-1В, -2-2 | «fissare la distruzione dei bersagli» (mitragliatrice fotografica) | dati non trovati | MiG-21 e altri | [M] `[RC-FKP21]` (L) |
| АКС-5М | cinepresa di controllo del tiro | 35, 50 o 75 mm; **24 ± 6 fotogrammi/s**; 18 × 24 mm; 35 mm; 10 m; 2,1 kg | АКС-5 sul Su-25 | [M] `[RC-AKS5M]` (L) |
| С-13А-100-ОС | fotocontrollo del tiro | 100 mm; **8 ± 2 fotogrammi/s**; 24 × 30 mm; 35 mm; **7,5 m**; 2,2 kg | — | [M] `[RC-S13]` (L) |

**Come lavora il ФКП-ЕУ** (MiG-29, `[MIG29-BP]` §1.5, (L)):
- radar in emissione: fotografa **solo il collimatore** (il canale esterno è spento), **un fotogramma ogni 1,75 s
  circa**; dopo l'aggancio, **uno al secondo**;
- nei modi ottici e col casco: lavora solo col pulsante d'aggancio premuto, esterno e collimatore a **1 fotogramma/s**;
- al grilletto: entrambi i canali a **9 fotogrammi/s**, e continua **2 s** dopo il rilascio;
- **segni sul bordo della pellicola**: due punti accanto alla perforazione per il modo cinematografico, un punto per il
  pulsante d'aggancio. Non c'è un'annotazione di posizione e ora: i dati sono quelli che il collimatore mostra in quel
  momento;
- prima del volo si controllano la cassetta e il diaframma del canale interno: aperto, a metà o chiuso secondo la
  luminosità del collimatore.

**Quanti fotogrammi.** 20 m di pellicola da 35 mm con fotogrammi da 25 mm. Il passo di 6 perforazioni (28,5 mm) è
un'ipotesi del compilatore, e dà circa **700 fotogrammi**. A 1/s sono quasi 12 minuti; a 9/s, 78 secondi (CALCOLO).

**Che cosa vuol dire per `docs/05` §2.1.** Il «fotoregistratore dello schermo» del Prizrak ha un modello reale e
contemporaneo. Reggono il principio, cioè fotografare ciò che il pilota vede con i dati sovrapposti, la serie a 1 Hz e
lo scatto a comando. I 300 fotogrammi sono meno della metà di un ФКП-ЕУ. L'«ora, posizione, quota impresse a margine» non
c'è nel ФКП-ЕУ; c'è invece nelle macchine aeree vere (§2.4).

### 2.2 Macchine aeree: le schede nuove

| Apparato | Tipo | Focale e apertura | Fotogramma | Pellicola | Angolo | Quote | Massa | Su | Conf. |
|---|---|---|---|---|---|---|---|---|---|
| **АФА-39** | verticale od obliqua, senza compensazione | 100 mm | **7 × 8 cm** | perforata, 8 cm × **19 m**, **200 fotogrammi** | — | — | — | aerei veloci | [M] `[RC-AFA39]` (L) |
| РА-39 | come sopra | «Уран-27» 100 mm f/2,5 | 70 × 80 mm | 80 mm × 19 m | — | **140–5000 m**, 500–1500 km/h | 8 kg | — | [M] `[RC-RA39]` (L) |
| А-39 (nel KKR-1) | verticale od obliqua a 55° | 100 mm | — | 80 mm | — | 500–5000 m; fino a 1500 km/h | — | KKR-1, KKR-2A | [M] `[IAPR18]` (L) |
| А-39С-М | ricognizione e controllo del bombardamento | **50 mm**, campo 90° | 72 × 82 mm | — | — | 200–5000 m, 600–1400 km/h | — | — | [M] `[RC-A39SM]` (L) |
| **АП-402** | panoramica a prisma | 90,5 mm **f/3,5** | **68 × 286 mm** | **480 m** × 80 mm (versione con sviluppo a bordo: 60 m, e lancio del film sviluppato) | **160°** | **20–2000 m** | 62 kg | «Su-24R, Su-17MR, Tu-22MR» | [M] `[RC-AP402]` (L) |
| **АП-402М** | come sopra | 90,5 mm f/3,5 | 68 × 286 mm | **240 m** × 80 mm | 160° | 20–2000 m | 55,5 kg | Su-24MR (`[16VA-R3]`); la scheda cita i droni Tu-241 e Tu-243 | [M] `[RC-AP402M]` (L) |
| АП-402 (nel KKR-2A) | panoramica obliqua | 90,5 mm | — | 80 mm | — | bassa quota | 58 kg | KKR-2A | [M] `[IAPR18]` (L) |
| **АФА-42** | a dorso, compensazione ottica del mosso; ricognizione e controllo del bombardamento | /20, /50 («Индустар-52» f/5), /75 («Телемар-2» f/6,3), **/100 («Телемар-7М» f/7)** | — | — | — | — | — | KKR-1M (/100, `[16VA-R1]`) | [M] `[RC-AFA42]` (L) |
| АФА-54/75 e /100 | verticale od obliqua, compensazione ottica, esposizione automatica | **750 mm f/6,3 e 1000 mm f/7** | **30 × 30 cm** | — | — | — | **230 e 244 kg** il complesso con pellicola | Yak-28R (`[16VA-R2]`) | [M] `[RC-AFA54]` (L) |
| А-87ПВ | obliqua lunga, dal fianco destro | **1200 mm f/8** | 300 × 300 mm | 240 m × 320 mm | 57,5°, 70°, 82,5° | **2000–8000 m** | 280 kg | Mi-8MT | [M] `[RC-A87PV]` (L) |
| А-84 | panoramica media e alta quota | 300 mm f/4,5 | 118 × 748 mm | 480 m × 130 mm | 143° | 1000–25 000 m | 137,5 kg | Tu-22MR | [M] `[RC-A84]` (L) |
| «Лимонад-ФМ» | obliqua a lunghissima focale | 1800 mm, f/5–f/22, campo 6° | — | ≥ 1000 fotogrammi | — | verticale sopra 5 km; obliqua a 75–80° | **640 kg**, Ø 0,6 × 3 m | Su-27R, Su-24 (date non trovate: probabilmente dopo il 1986) | [M] `[RC-LIM]` (L) |

**Gli obiettivi sovietici da ricognizione**, dal manuale di Volosov (1978) **[M]** `[RUW-AFA]` (L):

| Obiettivo | Focale | Risoluzione al centro | Campo | Formato |
|---|---|---|---|---|
| «Руссар-33» | 100 mm | 52 linee/mm | 104° | 18 × 18 cm |
| «Орион-1А» | 200 mm | 32 linee/mm | 92° | 30 × 30 cm |
| «Уран-16» | 750 mm | 28 linee/mm | 30° | 30 × 30 cm |
| **«Телемар-7М»** | **1000 mm** | **33 linee/mm** | 24° | 30 × 30 cm |
| «Телемар-12» | 1800 mm | 20 linee/mm | 22° | 50 × 50 cm |

**Pellicole.** Una relazione tradotta descrive due pellicole aeree sovietiche. La **Т-42** era la normale: contrasto
γ = 1,8, circa **110 linee/mm**. La **Т-38** era lenta, con circa **260 linee/mm**, quasi inutilizzata perché la posa
lunga dava mosso **[M]** `[TIB-FILM]` (S). Le sensibilità sono date in unità sovietiche che la fonte scrive «DIN»;
**una conversione in ISO non è stata trovata**. Nel 1957 il manuale di Voenizdat dava a un'immagine dell'АФА-33 «non oltre
12 linee/mm» **[A]** `[PASHA57]` (L). Il manuale americano d'interpretazione del 1967 ragionava su macchine da 15–20
linee/mm **[A]** `[NIIRS-HIST]` (L).

**Che cosa resta da sapere.** La PA-1 (formato e pellicola), l'A-100 (focale contesa), l'UA-47 (focali), il numero di
fotogrammi dell'AFA-42/100. Non trovati.

### 2.3 La disputa sull'A-100 del Su-24MR

| Fonte | Che cosa dice | Conf. |
|---|---|---|
| 16va.be | «A-100 oblique camera with a focal length of 1000 mm», sotto la presa d'aria sinistra | [M] `[16VA-R3]` (L) |
| Wikipedia russa, da 2fly.kz | fotografia prospettica da **50–2000 m**, striscia **6 × quota**, **0,3–0,4 m** al suolo | [B] `[RUW-SU24MR]` (L) |
| Una scheda inglese (aviationsmilitaires.net, nei riassunti) | «A-100 oblique camera with 100 mm lens» | [B] (S) |

I numeri di 2fly sono quelli di una macchina a focale corta. A 1000 m di quota e 2 km obliqui, con 30 linee/mm:
- una **100 mm** dà circa 0,67 m per coppia di linee;
- una **1000 mm** dà 0,07 m.

Inoltre nessuna 1000 mm lavora da 50 m. Le cifre di 2fly descrivono quindi probabilmente un'obliqua tipo A-39 a 100 mm
(CALCOLO). **Conclusione:** la 1000 mm del Su-24MR resta **[B]**. Per il «Rakurs» il modello documentato di 1000 mm è
l'AFA-42/100 del KKR-1M, cioè un contenitore del Su-17M3R **[M]**.

### 2.4 Che cosa si imprimeva sul fotogramma

- **АФА-41** (macchina cartografica): fra un fotogramma e l'altro si fotografano **orologio, contatore dei fotogrammi,
  livella, focale, numero e sigla della macchina, segno d'inizio rotta, segno ogni cinque fotogrammi** e una freccia che
  dice a quale fotogramma si riferiscono **[M]** `[RC-AFA41]` (L).
- **Su-24MR**: «posizione e ora registrate per ogni foto» **[M]** `[16VA-R3]` (L).
- **АП-405** (panoramica più tarda, non datata): annota sulla pellicola gli elementi d'orientamento e i segni di
  coordinate per legare la foto alla carta **[M]** `[RC-AP405]` (S).

Per il Rakurs, quindi, l'annotazione a margine con ora, posizione, quota e numero del fotogramma ha un fondamento reale.
Per il ФКП della torretta i dati stanno nell'immagine dello schermo (§2.1).

### 2.5 Fisica nuova per i sensori del Rakurs

**Pose e luce dell'obliqua lunga** (CALCOLO col metodo del dossier 18 §10.4; sensibilità sovietiche in ISO non trovate):

| Macchina | Diaframma e posa | Pellicola ISO 400 | Pellicola ISO 100 |
|---|---|---|---|
| Panoramica 90,5 mm | f/3,5, 1/1000 s | circa 6300 lux: Sole a 5–7° | circa 25 000 lux: Sole a 15–20° |
| Obliqua 1000 mm (Телемар-7М) | f/7, 1/500 s | circa 12 600 lux: Sole a circa 10° | circa 50 000 lux: Sole a 25–30° |

**Mosso della verticale senza compensazione** (АФА-39, 100 mm, posa minima 1/1800 s, 950 km/h): a 200 m il mosso è
**73 µm**, la foto è da buttare. A 500 m scende a 29 µm, a 1000 m a 15 µm (CALCOLO, formula del 18 §10.2). È coerente col
minimo di **500 m** dell'A-39 nel KKR-1 `[IAPR18]`.

**Rateo per l'obliqua lunga.** Mosso = ω · t · f. Con 1000 mm e 1/500 s, un mosso di 25 µm (mezza coppia di linee a 20
linee/mm) arriva a **0,72°/s**. Il limite di **0,5°/s** di `docs/05` dà 17 µm: **regge** (CALCOLO).

**Copertura della panoramica** (AP-402M, 68 mm lungo la rotta, 90,5 mm):
- ogni fotogramma copre **0,75 × quota** lungo la rotta;
- con il 10–17 % di sovrapposizione, 800 fotogrammi fanno circa **500 × quota**, come dice `[IAPR18]`;
- a 200 m e 950 km/h (264 m/s) è un fotogramma ogni 0,5 s, cioè **100 km in 6,3 minuti**; a 400 m sono 12,6 minuti
  (CALCOLO).

---

## 3. IR a righe ed ELINT dei contenitori

### 3.1 Zima e gli altri sensori del Su-24MR, in numeri

Una sola fonte, la Wikipedia russa che cita 2fly.kz **[B]** `[RUW-SU24MR]` (L). Dove 16va.be dà numeri, concordano.

| Sensore | Quote | Striscia | Risoluzione | Note |
|---|---|---|---|---|
| **IR a righe «Зима»** | **200–1000 m** | **3,4 × quota** (±60° circa) | angolare **0,3–9′** (0,09–2,6 mrad) | registra su pellicola `[16VA-R3]` |
| TV «Аист-М» (М-152.2) | 200–1000 m | 9 × quota | **0,56 m** al suolo | trasmessa col collegamento |
| Laser «Шпиль-2М» (М-103) | 150–500 m | 4 × quota | 0,3 m (16va: 0,25 m da 400 m) | contenitore |
| Panoramica АП-402 | **150–2000 m** | **10 × quota** | **0,2–0,3 m** | 2fly scrive «АП-402П» |
| Prospettica (A-100?) | 50–2000 m | 6 × quota | 0,3–0,4 m | vedi §2.3 |
| Radar laterale «Штык» | **100–3000 m** | 24 km per lato, **8 km ciechi** sotto l'aereo | 5–7,5 m | 16va: 4–28 km per lato |

**Zima per il gioco.** Il campo di ±60° e l'IFOV di 1,5 mrad (5,2′, dentro la forchetta) di `docs/05` reggono. Le quote
vere sono 200–1000 m, non 150–1500. Durata della pellicola, raffreddamento del rivelatore e banda **non trovati**.
**Che cosa si leggeva**: differenze di temperatura, cioè hangar e motori caldi, esche fredde, tracce termiche
`[16VA-R3]`. Il dossier 18 §8.3 e `docs/05` §2.1 lo dicono già.

### 3.2 ELINT: SRS-13 Tangazh nel KKR

La fonte è l'*International Air Power Review* n. 18 (2005), ripresa da armedconflicts.com **[M]** `[IAPR18]` (L):
- registra la **frequenza portante**, la **frequenza di ripetizione degli impulsi** e il **lato** da cui arriva il
  segnale, **destra o sinistra**. «La determinazione poco evidente della direzione è un punto debole del sistema»;
- **settori di scoperta**: 25–30° in azimut, 24–25° in elevazione;
- **scopre un radar quando è ai margini della portata di quel radar**, sul suo lobo principale;
- **registrazione su pellicola umida** («classic wet film»), **5–10 ore** secondo la velocità di scorrimento;
- **l'analisi a terra richiede circa 8 ore per ogni ora registrata**;
- affidabilità: 150–200 ore fra due guasti.

Nel 1962 un operatore esperto con la stazione SRS-1 di un Tu-16R «ricognosceva» **8–10 radar per volo** e li
localizzava con un errore di **10–20 km**; l'analisi dei risultati «richiede un tempo piuttosto lungo» **[A]**
`[MT-MIRONOV]` (L). Con il dossier 18 §3.5, che dà una localizzazione di 10–30 km per il Tangazh del MiG-25RBT
`[16VA-R4]`: **l'ELINT di
reggimento del 1986 diceva che c'era un radar, di che tipo e da che lato, e lo localizzava a decine di km.** Le ellissi
di 2–3 km di `docs/05` §4.2 sono più fini di tutto ciò che si è trovato. La banda di 2–18 GHz **non è stata
verificata**.

---

## 4. L'interpretazione (дешифрирование) nei manuali sovietici

### 4.1 I manuali e le scuole

| Testo | Che cos'è | Conf. |
|---|---|---|
| Баньковский Г. Д., Мархилевич К. И., Карпович Н. К., *Военное дешифрирование аэроснимков*, Воениздат, 1948, 195 pp. | «testo per le **scuole del servizio aerofotografico** (училища аэрофотослужбы) e per i reparti dell'Aviazione» | [A] `[BMK48]` (L, anteprima) |
| Паша П. С., Петин Н. Ф., Щеглов И. В., *Использование аэроснимков в войсках*, Воениздат, 1957, 255 pp. | manuale per gli ufficiali di tutte le armi: segni smascheranti, stereo, dettaglio per scala, oggetti militari, prodotti | [A] `[PASHA57]` (L, testo intero) |
| Карпович И. Н., *Военное дешифрирование аэрофотоснимков* | metodo dell'interpretazione separata e combinata dei vari tipi d'immagine; anno non trovato | [B] (S) |
| Гольдман Л. М., voce «Дешифрирование» della Grande enciclopedia sovietica (3ª ed.) | definizione, segni, strumenti, bibliografia | [A] `[BSE-DESH]` (L) |

**Le scuole.** Il libro del 1948 nomina le «scuole del servizio aerofotografico». Un nome e una sede per gli anni '80
**non sono stati trovati**. Nel 1962 due generali d'aviazione scrivono su «Военная мысль» che nei reggimenti di
ricognizione **il posto d'interprete fotogrammetrista era tenuto da soldati e caporali di leva**. Chiedono ufficiali e
raffermati, «perché le decisioni sull'impiego delle armi di distruzione di massa saranno prese sui materiali
interpretati» **[A]** `[MT-MIRONOV]` (L).

### 4.2 Il metodo: segni smascheranti e requisiti

**Segni smascheranti** (демаскирующие признаки) **[A]** `[PASHA57]` `[BSE-DESH]` (L):
- **diretti**, propri dell'oggetto: **forma, dimensioni, tono** (o colore). La Grande enciclopedia aggiunge le **ombre
  proprie e portate** (a volte contate fra gli indiretti) e il **disegno** (структура);
- **indiretti**, che rivelano l'oggetto senza essere l'oggetto: **posizione, legame con altri oggetti, tracce
  d'attività, ombra portata**;
- **costanti** (forma, dimensioni, tono, posizione, legami) e **temporanei** (tracce e ombre, che non ci sono sempre).

**Materiale di riferimento**. Per gli oggetti topografici si usano i **fotogrammi campione** (снимки-эталоны),
interpretati sul terreno. Per quelli militari servono le **foto da terra e i disegni**, i risultati delle verifiche sul
campo e i dati tecnici **[A]** `[PASHA57]`.

**Requisiti dell'interpretazione** (1948) **[A]** `[BMK48]` (L):
1. **completezza** commisurata al compito: niente di troppo, niente di mancato;
2. **precisione** nel conteggio (**errore ammesso del 10 %**) e nel tipo. L'esempio del manuale è una scala: «punto di
   fuoco» è impreciso, «punto di fuoco di mitragliatrice» è più preciso, «fortino in legno e terra con mitragliatrice»
   è preciso. È la stessa scala di rilevare, riconoscere e identificare;
3. **rapidità**: «in termini di norma molto limitati»;
4. **forma**: il tipo giusto di «**фотодонесение**» (rapporto fotografico), compilato secondo istruzioni speciali.

**Metodi** del 1948 **[A]** `[BMK48]`:
- dal generale al particolare e per legami fra le parti di un oggetto complesso;
- **metodo del confronto**: si riconosce con certezza un oggetto, per esempio un carro con l'ombra favorevole, e si
  attribuisce agli oggetti con l'immagine identica.

**Conteggio** **[A]** `[BMK48]`:
- uno per uno;
- per righe e file, poi si moltiplica;
- una parte e quante volte entra nel tutto;
- **con un reticolo** su celluloide trasparente, per gli oggetti sparsi;
- **col curvimetro** per i treni, misurando la lunghezza dei convogli;
- con contatori a punzone.

**Sequenza di lavoro** (1957) **[A]** `[PASHA57]`:
1. trovare il luogo sulla carta e la scala;
2. **orientare le foto con le ombre verso la parte opposta alla lampada**: altrimenti i crateri sembrano rilievi
   (`[BMK48]`);
3. un primo esame a occhio nudo di tutto;
4. lo studio minuto;
5. il controllo;
6. il riporto sulla carta.

Per gli oggetti militari: **prima il sistema** (per esempio l'insieme della difesa), poi il singolo oggetto secondo la
regola della sua disposizione.

### 4.3 Quanto dettaglio serve: la tabella sovietica delle scale

Il manuale del 1957 non ha gradi: dà la **scala** a cui ogni classe d'oggetto «si decifra senza particolari difficoltà»,
per immagini da circa 12 linee/mm **[A]** `[PASHA57]` (L, tabella 2). La conversione in metri al suolo per coppia di
linee (scala × 1/12 mm) è del compilatore (CALCOLO):

| Oggetto | Scala d'estate | Al suolo, per coppia (CALCOLO) | D'inverno |
|---|---|---|---|
| Campi minati controcarro | 1:2000–1:4000 | 0,17–0,33 m | 1:3000–1:5000 |
| Truppe nei centri abitati, osservatori | 1:2000–1:4000 | 0,17–0,33 m | uguale |
| Postazioni di mitragliatrice, trincee da fuciliere, **stazioni radar** | 1:5000–1:7000 | 0,42–0,58 m | 1:6000–1:8000 |
| Pezzi piccoli e mortai in buca, mitragliere controaerei, **rampe di missili guidati e i missili** | 1:4000–1:6000 | 0,33–0,50 m | 1:5000–1:7000 |
| **Carri e automezzi in buca; carri sul campo di battaglia** | 1:4000–1:6000 | 0,33–0,50 m | 1:5000–1:7000 |
| **Carri, automezzi, mezzi del genio in marcia** | 1:6000–1:8000 | 0,50–0,67 m | uguale |
| Artiglieria in posizione, semoventi | 1:6000–1:8000 | 0,50–0,67 m | uguale |
| Fanteria in marcia | 1:4000–1:6000 | 0,33–0,50 m | 1:6000–1:8000 |
| Ponti e traghetti militari; porti, basi navali | 1:6000–1:8000 | 0,50–0,67 m | uguale |
| Stazioni ferroviarie e materiale rotabile | 1:5000–1:7000 | 0,42–0,58 m | uguale |
| Artiglieria controaerei in posizione; trincee e fossi | 1:8000–1:10 000 | 0,67–0,83 m | fino a 1:12 000 |
| **Aeroporti campali e permanenti**; industrie | 1:6000–1:10 000 | 0,50–0,83 m | uguale |

**Due regole che vengono con la tabella** **[A]** `[PASHA57]`:
- **mimetica**: se l'oggetto è mascherato, le sue dimensioni utili vanno moltiplicate per circa **1,5**. Servono quindi
  dettagli più fini della stessa misura;
- **occhio e lente**: l'occhio nudo a 25 cm separa 0,05–0,07 mm, la foto ne contiene di più. Servono le lenti.

**Confronto con la tabella NATO** (dossier 18 §8.2): un carro in marcia «senza difficoltà» a 0,5–0,67 m sta fra
**riconoscere** (0,6 m) e **identificare** (0,3 m) dello STANAG 3769. È lo stesso ordine di grandezza. I manuali russi
recenti ripubblicano la tabella occidentale `[ISPRS04]` così com'è.

### 4.4 NIIRS, IIRS e criteri di Johnson: le date

- **1954 e 1967**: il *Photographic Interpretation Handbook* americano dà scale minime per identificare. Nel 1967 assume
  macchine da **15–20 linee/mm** **[A]** `[NIIRS-HIST]` (L).
- **1970**: Leachtenauer e Navle: nessuna misura fisica predice da sola l'interpretazione **[A]**.
- **1974**: la **NIIRS** è introdotta nella comunità d'intelligence americana. Ha 10 livelli definiti per compiti su
  aerei, elettronica, forze terrestri, missili e navi **[A]**.
- **Metà anni '70**: la **NATO** l'adotta come **IIRS** (Imagery Interpretability Rating Scale). Ci aggiunge una
  **tabella di GRD per livello**, giudicata poi «difettosa» e fonte di confusione **[A]** `[NIIRS-HIST]`.
- **Fine anni '80**: revisione, perché molti oggetti dei criteri del 1974 non si vedevano più. La scala visibile attuale
  è del 1994; quella IR del 1996 **[A]**.
- **Criteri di Johnson** (1958): nel dossier 02 §1.6 e nel 18 §10.1.

**Per il gioco.** Un grado 0–9 «alla NIIRS» è legittimo come strumento del motore. Nel 1986 la NIIRS esiste da 12 anni e
la NATO la usa come IIRS con le soglie di GRD. **Un equivalente sovietico a gradi non è stato trovato.** Dalla parte
sovietica la qualità si esprime in **scala e linee/mm**, più la scala precisa-imprecisa del §4.2.

### 4.5 Errori tipici, esche e maskirovka dal lato dell'interprete

In aggiunta al dossier 18 §8.3:

| Fatto | Fonte |
|---|---|
| **Stereo e oggetti in movimento**: se un oggetto si muove fra due fotogrammi nella direzione del volo, nello stereo sembra **sotto il terreno**; contro il volo, **sospeso in aria**; di traverso, **doppio**. Se manca in uno dei due, «**sfarfalla**» | [A] `[BMK48]` (L) |
| **Ombre rovesciate**: se le ombre non puntano verso l'interprete-lampada, i crateri sembrano rilievi e viceversa | [A] `[BMK48]` |
| **Reti mimetiche monocrome** all'asciutto rivelano l'oggetto con i contorni geometrici; **rami e erba fresca** sulla rete mimetizzano per **1–1,5 ore**, poi risaltano | [A] `[MT-LUGOV]` (L), esercitazione del maggio 1966 |
| **Teloni nuovi e sbiaditi** sui missili li tradiscono; **l'ombra d'un missile verticale** ne dà la posizione | [A] `[MT-LUGOV]` |
| **Le strade sono il segno principale** dei grandi impianti; mascherarle riesce solo a tratti | [A] `[MT-SOZINOV]` (L) |
| **Le posizioni finte** vanno preparate **insieme** alle vere, a distanza tale che un colpo nucleare sulla finta non tocchi la vera, e mantenute da gruppi appositi | [A] `[MT-SOZINOV]` |
| **I gonfiabili si schierano quando la minaccia cresce**: in pace la ricognizione a terra li scoprirebbe, e costano | [A] `[MT-SOZINOV]` |
| **Ombre lunghe** al mattino e alla sera, in terreno boscoso e rotto, nascondono i mezzi | [A] `[MT-LUGOV]` |
| **Toni**: luminosità relativa (coefficiente di diffusione in %) di neve fresca 80, segatura 70, sabbia gialla asciutta 30 e bagnata 18, paglia fresca 29, selciato asciutto 14 e bagnato 8, **calcestruzzo asciutto 16 e bagnato 9**, argilla 15 e 7, terra nera 7 e 5, **bosco 5–13** | [A] `[BMK48]` (L) |
| **Ripetere al mattino e alla sera**: due illuminazioni diverse danno due disegni dello stesso oggetto e sciolgono molti dubbi; per i punti difficili, stereo e obliqua | [A] `[PASHA57]` (L) |

### 4.6 Gli strumenti

| Strumento | Dati | Fonte |
|---|---|---|
| **Lenti** | serie da **2,5×, 4×, 6,5× e 8×**; quelle di circa 2× e grande diametro sono «di panoramica»; oltre 8× non serve (1948). Serie da **2×, 4× e 10×**, quella da 10× **con scala di misura** (1957) | [A] `[BMK48]` `[PASHA57]` |
| **Stereoscopio a lenti e specchi ЛЗ-3** | ingrandisce **1,5 volte**, campo largo, foto di ogni formato | [A] `[PASHA57]` |
| Stereoscopio «a occhialino» (лорнет), stereoscopi da campo e tascabili | — | [A] `[BMK48]` `[BSE-DESH]` |
| **Sovrapposizione per lo stereo** | **60 %** lungo la rotta (65 % per fare coppie a fotogrammi alterni); fra strisce il 20 % | [A] `[PASHA57]` |
| **Barra di parallasse, stereometro СТД, microfotometro** | altezze dalla parallasse | [A] `[BSE-DESH]` |
| **Interpretoscopio** (Interpretoskop, VEB Carl Zeiss Jena, 1965) | stereo da tavolo apposito per l'interpretazione; ingrandimenti **non trovati** | [A] esistenza `[BSE-DESH]`; dati non trovati |
| **Tavole della lunghezza delle ombre** in frazioni dell'altezza, per ora locale e latitudine **48°, 50°, 52°, 54°…** | appendice 1 del manuale del 1957: la latitudine di Fulda (50,5° N) è dentro | [A] `[PASHA57]` |
| Sul tavolo dell'interprete | lenti, stereoscopio, carta topografica, regolo di scala, compasso, disegni degli oggetti militari, esiti delle verifiche sul campo, dati tecnici, tavola dei segni convenzionali; lampada da tavolo | [A] `[PASHA57]` |

**Altezza dall'ombra**: h = L · tan(altezza del Sole), oppure dalle tavole. **Altezza dalla parallasse**: con 60 % di
sovrapposizione, la base fra i punti principali è di circa 70 mm sul 18 × 18 cm e 120 mm sul 30 × 30 cm **[A]**
`[PASHA57]`.

---

## 5. Dal volo al prodotto: tempi e forma

### 5.1 I tempi veri, dalle esercitazioni sovietiche

| Passo | Valore | Contesto | Fonte |
|---|---|---|---|
| **Scoperta a vista** di mezzi missilistici e nucleari da bassa quota | **da 1–2 a 3–4 km**, secondo terreno, meteo e bersaglio | esercitazione del distretto baltico, 1965–66; quote 300–800 m | [A] `[MT-IVANOV]` (L) |
| **Passate** sull'area | **2–4 passate** su 10–20 km² per trovare e localizzare; di più sul bosco | idem | [A] `[MT-IVANOV]` |
| **Errore delle coordinate a vista** | **200–300 m** (l'OCR legge «299 to 3N0») | idem | [A] `[MT-IVANOV]` |
| **Bersagli per passata** | in una passata di **3 minuti** su un'area di non più di 40 km², **al massimo 2 bersagli**, con 3–5 minuti prima per legare la carta al terreno; di norma 2–3 passate | montagna, maggio 1966 | [A] `[MT-LUGOV]` |
| **Quota migliore** per i bersagli mimetizzati | **100–300 m**; più in alto la scoperta cala bruscamente | idem | [A] `[MT-LUGOV]` |
| **Rapporto in volo** | preparare i dati su 1–2 bersagli e trasmetterli: **15 min** in un monoposto, **11 min** in un pluriposto; trasmettere un rapporto **meno di un minuto** senza ricifrare le coordinate; si usa una **carta codificata e una tavola dei segnali** concordate con l'armata aerea | idem; `[MT-IVANOV]`; `[MT-YELET61]` | [A] |
| **Lettura del negativo bagnato** in laboratorio: interpretare, ricavare le coordinate e redigere il messaggio cifrato | **12–15 minuti** | 1965–66 | [A] `[MT-IVANOV]` |
| **Dati dal negativo bagnato** dopo l'atterraggio | **circa 1 ora** (drone TBR-1); **3 ore** (contenitore di prua del DBR-1) | anni '70 | [A] `[MT-YELET]` (L) |
| Dati dal negativo bagnato di un drone | «solo dopo tre o quattro ore di volo» | anni '70 | [A] `[MT-CHET]` (L) |
| **Rapporto al posto comando del fronte** sui negativi bagnati di 2–3 bersagli | **1–3 ore** in media; attraverso il posto comando dell'armata aerea «spesso diverse ore», e l'informazione perdeva valore | 1965–66 | [A] `[MT-IVANOV]` |
| **Capacità dei laboratori** di reparto | **40–50 %** del materiale fotografico di una giornata | inizio anni '60 | [A] `[MT-MIRONOV]` (L) |
| Elaborazione di una missione secondo la NATO | 2–8 ore | 1984 | [M] dossier 18 §2.5 |
| **Analisi a terra dell'ELINT** SRS-13 | **circa 8 ore per ora registrata** | — | [M] `[IAPR18]` |
| Catena dell'ELINT a terra (radiogoniometria OSNAZ) | dalla scoperta al fronte **19–40 minuti**; 15–25 con personale allenato | 1965–66 | [A] `[MT-IVANOV]` |

**Probabilità di riuscita** di una ricognizione: comprende il trovare e riconoscere il bersaglio e il superare le difese.
- di giorno: **0,5–0,7** per bersagli fissi piccoli, **0,6–0,8** per i mobili;
- **di notte da 1,5 a 2 volte meno**;
- per arrivare a 0,8–0,9 servono **2 aerei di giorno e 3–4 di notte** per bersaglio;
- un equipaggio fa la ricognizione finale di **1–2 bersagli** a sortita e il controllo dei risultati su **3**.

**[A]** `[MT-YELET]` (L), Yeletskikh, Военная мысль, rapporto CIA del 14/1/1977.

**Ritmo delle sortite** (1962): un ricognitore pilotato fa in media **3 voli al giorno** in ricognizione tattica, **2**
in operativa, **0,5** in strategica; un'offensiva di fronte contro 25–30 divisioni chiede **650–700 voli di
ricognizione al giorno** **[A]** `[MT-MIRONOV]` (L).

**La pellicola sviluppata a bordo.** Le riviste chiedevano lo sviluppo in volo già nei primi anni '60, per ricavare le
coordinate e trasmetterle subito `[MT-IVANOV]` `[MT-MIRONOV]`. L'АП-402 aveva una **versione con sviluppo a bordo di 60
m di pellicola e lancio del film sviluppato**, i suoi utenti noti sono droni e Tu-22MR `[RC-AP402]`. Il Su-24MR lanciava
le cassette col paracadute `[16VA-R3]`. Sul Su-17M3R di reparto lo sviluppo a bordo **non risulta**.

**Il laboratorio campale.** Il mezzo, cioè un furgone e il suo telaio, **non è stato trovato**. La pratica sì. La
sequenza del manuale del 1957:
1. ripresa;
2. **sviluppo nel laboratorio fotografico e stampa**;
3. interpretazione e montaggio dei fotoschemi;
4. riporto sulla carta e griglia chilometrica;
5. riproduzione.

**[A]** `[PASHA57]`. Il centro fotogrammetrico stava in un aeroporto dell'armata aerea. Si proponevano centri
fotogrammetrici anche presso i reggimenti tattici e la consegna delle foto con elicotteri e aerei leggeri **[A]**
`[MT-YELET61]` `[MT-LUGOV]`.

### 5.2 Le forme del prodotto

**La richiesta di ricognizione fotografica** (заявка) contiene **[A]** `[PASHA57]` (L):
- lo scopo;
- l'area, i limiti, le direzioni, le strisce o gli oggetti;
- la **scala richiesta** e la sovrapposizione;
- verticale od obliqua;
- l'ordine di priorità;
- **in che forma, quante copie, a chi e per quando** (fotoschemi, fotogrammi);
- le richieste particolari, cioè a che cosa fare attenzione e quando ripetere.

**Il rapporto in volo**: coordinate dalla carta codificata e codici della tavola dei segnali (§5.1).

**I prodotti dell'interprete** **[A]** `[PASHA57]` (L):

| Prodotto | Che cos'è | Scala |
|---|---|---|
| **Foto-schema di ricognizione** (фоторазведсхема) | fotoschema con gli oggetti interpretati in segni convenzionali, **accanto all'immagine e non sopra**, per poterla confrontare con le riprese successive; griglia chilometrica obbligatoria per l'artiglieria; fino a 50 copie in stampa a contatto, oltre in tipografia | 1:5000–1:25 000 |
| **Velina d'interpretazione** (восковка) | carta trasparente incollata per un lato al retro della foto, con gli oggetti in segni convenzionali e qualche contorno per orientarla; **intestazione d'esempio: «Восковка дешифрирования аэроснимка 1521/38 — Карта N-36-17-А-а (Крюково) — Масштаб 1:10200»**, cioè numero del fotogramma e della missione, foglio di carta e scala | quella della foto |
| **Schema di ricognizione** (разведсхема) | carta topografica o carta muta con i dati di tutte le ricognizioni; **i dati della ricognizione aerea in blu, quelli delle altre in marrone** | 1:10 000–1:200 000 |
| **Schema** (схема) | disegno semplificato del terreno, ingrandito dalla carta, base dei rapporti | libera |
| **Foto «sbiancata»** | gli oggetti si ripassano a china sulla stampa, poi l'immagine si toglie col ferricianuro in 2–3 minuti | — |

**Matite e colori**: matite colorate, matita nera morbida o china colorata; «il colore più visibile è il rosso»; prima si
passa la gomma sulla stampa perché la matita prenda **[A]** `[PASHA57]`.

**Regola d'uso**: nel terreno aperto i dati aerei sono la base e quelli da terra il complemento; nel terreno coperto
vale il contrario **[A]** `[PASHA57]`.

---

## 6. Il fascicolo del bersaglio

### 6.1 Dalla parte sovietica

**Che cosa prepara e studia l'equipaggio.** Il testo sopravvissuto più vicino sono le norme federali del 2007. Sono
post-sovietiche e discendono dal manuale sovietico di navigazione; per il 1986 valgono **[M]** per analogia
`[FAP-SHS]` (L):
- ogni pilota e navigatore **prepara la carta del bersaglio** (o dell'area di ricognizione o di ricerca). Per la
  precisione dell'arrivo, «ogni equipaggio prepara una **carta del bersaglio a grande scala**»;
- **studia il bersaglio «su carte dei bersagli, plastici, fotoschemi e altri materiali, e sui rapporti degli equipaggi
  che vi hanno già volato»**;
- alla fine deve sapere:
  - posizione esatta e coordinate, e come cercarlo se la posizione è approssimata;
  - il sistema di fuoco della difesa aerea;
  - natura e dimensioni del bersaglio, punti di mira e loro coordinate;
  - **il sistema di punti di riferimento che garantisce di trovarlo e riconoscerlo**;
  - gli **elementi principali, la loro disposizione e vulnerabilità**;
  - le armi giuste e la quota del bersaglio;
  - come isolare i punti di mira sullo schermo radar sotto disturbo;
  - l'ora d'arrivo e **la luce naturale**;
  - **«la presenza di oggetti falsi che imitano il bersaglio»**;
  - il modo d'attacco e **di controllo dei risultati**;
  - la sicurezza e la via d'uscita;
- per la rotta: i riferimenti visivi e radar in una **fascia di almeno ±50 km**, rilievo e ostacoli in **±25 km**.

**Dagli anni '60**: carte codificate e tavole dei segnali radio concordate col comando dell'armata aerea, e centro
fotogrammetrico all'aeroporto dell'armata **[A]** `[MT-YELET61]` (L). Il fotoschema (фотосхема) e il fotoplanshet
sono nel dossier 18 §0.1.

**I nomi.** «Паспорт объекта», «карточка цели» e «формуляр цели» **non sono stati trovati** come nomi di un documento
della ricognizione aerea sovietica. I nomi che le fonti usano sono **карта цели** (carta del bersaglio), **фотосхема**,
**фоторазведсхема**, **разведсхема**, **восковка**, **макет** (plastico) e **фотодонесение** (rapporto fotografico).
Il formato esatto di un fascicolo di reggimento resta da trovare, come diceva già il dossier 18 §12.

**Il fascicolo di `docs/05` §5.1 regge.** Carta, riferimento, schema, sagome, fonte e data, criteri sono una
ricostruzione coerente con le fonti. Le fonti aggiungono quattro cose:
- **i rapporti degli equipaggi che ci hanno già volato**: nel gioco, le note dei voli precedenti, anche del giocatore;
- **il plastico** (макет);
- **la luce naturale all'ora d'arrivo**;
- **gli oggetti finti noti**, voce esplicita delle norme.

### 6.2 Dalla parte NATO (per confronto)

| Prodotto | Contenuto | Data | Fonte |
|---|---|---|---|
| **Automated Tactical Target Graphic** (ATTG) | **foto del bersaglio annotata e descrizione scritta dell'impianto**, su scheda a finestra (aperture card) | dal **1971** | [M] `[AFPAM-12]` (L, testo del 1998) |
| **Air Target Chart** serie 200 | carta 1:200 000 con dati cartografici, d'intelligence e di ritorno radar, punti radar; sul retro la descrizione degli impianti | in uso negli anni '80; ritiro previsto per il 2000 | [M] `[AFPAM-12]` |
| **Target / detail graphic** | mostra il bersaglio con tutti i suoi componenti, **«soprattutto per l'identificazione positiva»** | parte del BTG, più tardo | [M] `[AFPAM-12]` |
| **Dossier del bersaglio** | almeno **sei elementi d'identificazione**: numero BE o reparto, codice funzionale, nome, codice di paese, coordinate col datum, **dichiarazione d'importanza**; immagini, materiali, testo | testo del 1998 | [M] `[AFPAM-5]` (L) |
| **Combat mission folder** | cartella di missione del reparto; nel 1989 il software TIPS degli F-111 in Europa la stampava a colori | anni '80 | [M] esistenza, (S); contenuto non letto (DTIC ha rifiutato) |

**Differenza principale.** Il prodotto NATO è centralizzato. La DIA gestisce un programma di materiali di bersaglio
comune a tutti i teatri e numera ogni impianto (BE). Dalla parte sovietica le fonti trovate mostrano invece prodotti
d'interprete e carte preparate dall'equipaggio. Una base centrale sovietica di schede di bersaglio esisterà, ma **non è
stata trovata** in fonti aperte.

---

## 7. Che cosa vuol dire per `docs/05`: regge o va corretto

| `docs/05` | Valore | Verdetto | Perché |
|---|---|---|---|
| §2.1 FKP: principio | fotografa lo schermo con i dati | **regge** | ФКП-ЕУ del MiG-29 (§2.1) |
| §2.1 FKP: 300 fotogrammi | STIMA | **da rivedere**: circa 700 reali | 20 m di 35 mm (CALCOLO) |
| §2.1 FKP: serie 1/s | — | **regge**; aggiungere la raffica a 8–10/s | ФКП-ЕУ |
| §2.1 FKP: posizione e ora a margine | — | **non per il ФКП**: i dati sono nell'immagine dello schermo; a margine vanno al Rakurs | §2.1, §2.4 |
| §2.2 panoramica: 90,5 mm, compensazione | — | **regge** | AP-402M |
| §2.2 panoramica: 150–1200 m | — | **regge** (prudente: KKR ≤ 1200 m); il vero arriva a 2000 m | §2.2, §3.1 |
| §2.2 panoramica: ±60° utili, striscia 3,5 × quota | — | **regge come striscia di qualità**; la pellicola registra **160°, 10 × quota** | §2.2 |
| §2.2 panoramica: 2 cassette da 400 | STIMA | **da correggere**: una carica di circa 800 fotogrammi (240 m, AP-402M) oppure due da 800 (480 m, AP-402) | §2.2 |
| §2 durata cassetta: 4 min a 200 m | CALCOLO | **da correggere**: circa 6–7 min per 800 fotogrammi; percorso 500 × quota | §2.5 |
| §2.2 obliqua: 1000 mm | — | **regge come FINZIONE plausibile** sul modello dell'AFA-42/100; incerta per il Su-24MR | §2.3 |
| §2.2 obliqua: 3000–15 000 m | — | **regge** (A-87PV: 2000–8000 m) | §2.2 |
| §2.2 obliqua: posa 1/500 s | — | **regge**, ma con f/7 serve più luce: Sole sopra circa 10–15° | §2.5 |
| §2.2 obliqua: 250 fotogrammi | STIMA | **non verificabile** | — |
| §2.2 IR a righe: ±60°, 1,5 mrad | — | **regge** | Zima: 3,4 × quota; 0,3–9′ |
| §2.2 IR a righe: 150–1500 m | — | **da correggere: 200–1000 m** | §3.1 |
| §2.2 IR a righe: 15 min di pellicola | STIMA | **non verificabile** | — |
| §2.2 ELINT: nastro 60 min | — | **da correggere**: pellicola, 5–10 h; il limite vero è l'analisi a terra, circa 8 h per ora | §3.2 |
| §2.2 ELINT: 2–18 GHz, tutti i lati | — | **non verificato**; il Tangazh distingue destra e sinistra a settori di 25–30° | §3.2 |
| §4.2 ellisse ELINT: 3–5°, 2–3 km a 40 km | STIMA | **troppo fine** per il 1986: localizzazione di 10–30 km | §3.2 e 18 §3.5 |
| §2.2 massa 750 kg | — | **regge** (KKR-1 pieno 800 kg; AFA-54/100 col suo complesso 244 kg da solo) | §2.2 |
| §3 resa in volo 20–30 linee/mm | STIMA | **regge per la panoramica**; per la 1000 mm usare **15–25** (obiettivo da 33 al banco) | §2.2, §4.4 |
| §3 rateo limite 0,5°/s | STIMA | **regge** (limite di calcolo 0,72°/s) | §2.5 |
| §3 Sole sopra 5° | — | **regge per la panoramica**; per l'obliqua f/7 alzare a circa 10–15° | §2.5 |
| §3 grado 0–9 tipo NIIRS | — | **regge** come strumento dichiarato; NIIRS 1974, IIRS NATO | §4.4 |
| §5.1 fascicolo | ricostruzione | **regge**; aggiungere rapporti degli equipaggi, plastico, luce all'arrivo, oggetti finti noti | §6.1 |
| §5.3 esche al 5 % in guerra fredda | STIMA | **regge** nella direzione: i gonfiabili si schierano solo sotto minaccia | §4.5 |
| §7.1 rapporto rapido 10–30 min | STIMA | **regge** (lettura del negativo bagnato 12–15 min) | §5.1 |
| §7.1 sviluppo 30–60 min | STIMA | **regge** (dati dal negativo bagnato circa 1 h dopo l'atterraggio) | §5.1 |
| §7.1 rapporto completo | — | aggiungere: **1–3 h** al comando superiore, il giorno dopo per i prodotti montati | §5.1 |
| §7.2 lente 2×, 4×, 8× | — | **regge** (serie reali 2–2,5/4/6,5–8/10) | §4.6 |
| §7.2 stereo al 60 % | — | **regge** | §4.6 |
| §2.1 nastro della torretta: 250 righe | [B] | fuori dalle fonti di questo dossier | — |

---

## 8. Lacune

- **Fascicolo**: il formato di un fascicolo di bersaglio di reggimento sovietico (nome, pagine, moduli). I nomi
  «паспорт объекта», «карточка цели» e «формуляр цели» non risultano per la ricognizione aerea.
- **Moduli**: il testo dei moduli del rapporto in volo e del «фотодонесение» («istruzioni speciali» del 1948 non
  trovate).
- **Laboratorio campale**: il mezzo del reggimento (sigla, telaio, tempi della sviluppatrice) per il 1986.
- **Scuole**: nome e sede di una scuola per interpreti negli anni '80.
- **Macchine**: PA-1 (formato e pellicola); A-100 (focale contesa); UA-47 (focali); fotogrammi dell'AFA-42/100;
  sensibilità delle pellicole aeree sovietiche in ISO; minimi di Sole nei regolamenti.
- **Zima**: durata della pellicola, raffreddamento, banda. Una fonte sola per tutti i numeri di Zima, Aist-M e Shpil'
  del §3.1.
- **Tangazh**: banda di frequenze e precisione angolare vera.
- **Interpretoscopio** di Zeiss Jena: ingrandimenti. Il rapporto di traduzione FTD del 1966 sta su DTIC, che ha
  rifiutato lo scaricamento.
- **Lato NATO**: il contenuto della *combat mission folder* USAFE negli anni '80 (manuale TIPS su DTIC, rifiutato).
- **Datazione**: tutte le fonti sovietiche sui tempi sono degli anni '60–'70. Per il 1986 valgono come limite superiore
  dei ritardi: con il Su-24MR e il collegamento dati i tempi dovevano essere più corti, ma un dato del 1986 non c'è.

---

## 9. Proposte per il gioco

Pronte per i nodi della tappa 3. Ogni voce ha la sua natura. Nessuna entra nel gioco senza la decisione dell'utente.

### 9.1 Fotoregistratore della torretta (ФКП)

| # | Proposta | Natura |
|---|---|---|
| R1 | Modello: il **ФКП-ЕУ** del MiG-29. Pellicola da 35 mm, **20 m, circa 700 fotogrammi**, fotogramma quadrato | dato [A]; 700 CALCOLO |
| R2 | Scatto singolo con `K`; serie a **1 fotogramma/s** con `Maiusc+K`; **raffica a 8–10/s** quando si spara o si sgancia, che continua 2 s dopo | dato [A] |
| R3 | Con la torretta in modo radar o d'aggancio, scatto automatico **ogni 1,75 s** e poi **1/s** dopo l'aggancio. Si può spegnere | dato [A]; spegnibile PROPOSTA DI GIOCO |
| R4 | Sul fotogramma **nessuna annotazione a margine**: i dati sono quelli dello schermo in quel momento. Un punto sulla perforazione per lo scatto comandato, due per la raffica | dato [A] |
| R5 | Se il giocatore preferisce 300 fotogrammi per scarsità, dichiararlo come scelta di gioco | PROPOSTA DI GIOCO |

### 9.2 Contenitore «Rakurs»

| # | Proposta | Natura |
|---|---|---|
| R6 | **Panoramica** sul modello dell'AP-402M: 90,5 mm f/3,5, fotogramma 68 × 286 mm, 160° registrati (10 × quota), qualità piena entro ±60°, **una carica da circa 800 fotogrammi** (240 m), quote **150–2000 m** | dati [M]; 800 CALCOLO; ±60° PROPOSTA DI GIOCO |
| R7 | Durata della carica = percorso di **500 × quota** (100 km a 200 m, 200 km a 400 m) | dato [M] |
| R8 | **Obliqua 1000 mm** sul modello dell'AFA-42/100 (Телемар-7М, f/7). Resa in volo **15–25 linee/mm**; quote 3000–15 000 m; rateo massimo 0,5°/s; **Sole sopra 10–15°** | FINZIONE su base [M]; resa e Sole CALCOLO/STIMA |
| R9 | **IR a righe**: ±60° (3,4 × quota), 1,5 mrad, quote **200–1000 m** | dati [B] |
| R10 | **ELINT**: registra frequenza, ripetizione, ora e **lato** (destra o sinistra) per ogni emettitore; nessun limite pratico di registrazione (5–10 h) | dati [M] |
| R11 | **Localizzazione ELINT** al tavolo, non in volo. In volo la pagina RIC mostra solo «radar X, a destra». Al rientro l'analisi dà un'**ellisse di 10–30 km** con una sola passata, che si stringe a qualche km solo con più passate o con una rotta che cambia lato. **Tempo d'analisi**: in campagna, ore di orologio (8 h per ora registrata, compresse a scelta) | dati [M]; ellisse multipla e compressione PROPOSTA DI GIOCO |
| R12 | Annotazione a margine dei fotogrammi del Rakurs: **ora, numero del fotogramma, posizione, quota**, e un segno ogni cinque fotogrammi | dato [M] (AFA-41, Su-24MR) |
| R13 | Verticale senza compensazione (tipo A-39) solo **sopra 500 m** ad alta velocità; sotto è mossa | CALCOLO su dato [M] |

### 9.3 Interpretazione e tavolo luminoso

| # | Proposta | Natura |
|---|---|---|
| R14 | **Lenti** del tavolo: **2×, 4×, 8×**, e una **10× con scala** per misurare. Oltre la risoluzione si vede la grana | dati [A] |
| R15 | **Stereo** fra fotogrammi col 60 % di sovrapposizione, con gli effetti veri: **un mezzo che si muove sembra sotto terra o sospeso, o si sdoppia; un oggetto presente in un solo fotogramma sfarfalla**. È un indizio di movimento, quindi di un oggetto vivo e non di un'esca | dati [A]; uso come indizio PROPOSTA DI GIOCO |
| R16 | **Orientare con le ombre**: se il giocatore gira il fotogramma con le ombre «sbagliate», il rilievo s'inverte | dato [A] |
| R17 | **Altezza dall'ombra**: strumento di misura sul tavolo, h = L · tan(altezza del Sole all'ora del fotogramma). L'altezza del Sole la dà l'astronomia del motore | fisica [A] |
| R18 | **Soglie di lettura alla sovietica**, accanto al grado tipo NIIRS: la tabella del §4.3 per classe d'oggetto. **Mimetizzato = dettaglio 1,5 volte più fine** | dati [A]; uso PROPOSTA DI GIOCO |
| R19 | **Conteggio**: tolleranza del **10 %** per i conteggi grandi (parcheggi, treni, colonne), come nei manuali. Gli strumenti del tavolo: reticolo e curvimetro | dati [A] |
| R20 | **Scala del giudizio** in tre gradini, come il manuale: «punto di fuoco» → «punto di fuoco di mitragliatrice» → «fortino con mitragliatrice». Per gli oggetti del gioco: «mezzo» → «radar» → «HPI dell'I-HAWK» | dato [A]; esempi PROPOSTA DI GIOCO |
| R21 | **Reti mimetiche**: una rete con rami freschi dura **1–1,5 h**, poi risalta nel tono; una rete monocroma sull'asciutto risalta subito per i contorni | dati [A] (1966) |
| R22 | **Toni** della resa a 256 colori dai coefficienti del 1948: calcestruzzo asciutto 16 e bagnato 9, sabbia 30 e 18, terra nera 7 e 5, bosco 5–13, neve 80. **Dopo la pioggia tutto scurisce e il contrasto cala** | dati [A] |

### 9.4 Rapporti e tempi

| # | Proposta | Natura |
|---|---|---|
| R23 | **Rapporto in volo**: nella pagina RIC, scelta di quadrato della **carta codificata** e codice della **tavola dei segnali**. È un'emissione di **meno di un minuto**: in guerra fredda vietata, in guerra permessa. Preparare il rapporto tiene la mente del pilota (un monoposto: 15 min per 1–2 bersagli) | dati [A]; regola d'emissione PROPOSTA DI GIOCO |
| R24 | Al rientro: **rapporto rapido** sui negativi bagnati **12–15 min** dopo l'arrivo del film al laboratorio; **film al laboratorio circa 1 h dopo l'atterraggio**; **rapporto al comando 1–3 h**; prodotti montati il giorno dopo | dati [A] (anni '60–'70) |
| R25 | **Interprete del reggimento** (assistenza di `docs/05` §7.3): in pace un soldato di leva, cioè lento e incline all'errore; in crisi e in guerra un ufficiale. È un dato del 1962 e va dichiarato | dato [A] del 1962; uso PROPOSTA DI GIOCO |
| R26 | **Probabilità di riuscita** dell'IA di ricognizione (simmetria NATO e reparti amici simulati): di giorno **0,5–0,7** per i fissi piccoli e **0,6–0,8** per i mobili; di notte **÷1,5–2**; ricognizione finale di 1–2 bersagli per sortita, controllo dei risultati su 3 | dati [A] |
| R27 | **Scoperta a vista** del pilota sui bersagli a terra, per tarare il mondo: **1–2 km fino a 3–4 km** da bassa quota; **2–4 passate** per localizzare in 10–20 km²; **errore a vista 200–300 m**; quota migliore sui mimetizzati **100–300 m** | dati [A] |

### 9.5 Prodotti e fascicolo

| # | Proposta | Natura |
|---|---|---|
| R28 | **Prodotti del tavolo**: (a) **velina** sul fotogramma con l'intestazione «Восковка дешифрирования аэроснимка [missione/fotogramma] — Карта [foglio] — Масштаб [scala]»; (b) **foto-schema di ricognizione** con i segni accanto agli oggetti e la griglia chilometrica; (c) **schema di ricognizione** con i dati aerei in **blu** e quelli d'altre fonti in **marrone**. Segni in rosso sulle stampe | dati [A] |
| R29 | **Fascicolo**: aggiungere a `docs/05` §5.1 i **rapporti degli equipaggi precedenti** (anche del giocatore), il **plastico** (pagina 3D del fascicolo, se si vuole), **la luce all'ora d'arrivo** e la voce **«oggetti finti noti»** | dati [M]; plastico PROPOSTA DI GIOCO |
| R30 | **Carta del bersaglio a grande scala** preparata dall'equipaggio, con i riferimenti in **±50 km** dalla rotta e ostacoli in **±25 km** | dato [M] (norme del 2007) |
| R31 | **Simmetria NATO**: i bersagli sovietici nel mondo NATO hanno una scheda tipo **ATTG** (foto annotata più testo), con numero dell'impianto e dichiarazione d'importanza | dato [M] |
| R32 | **Esche in guerra fredda**: rare, perché i gonfiabili si schierano solo sotto minaccia. In crisi crescono; le posizioni finte permanenti nascono insieme alle vere | dati [A]; tassi STIMA (`docs/05` §5.3) |
| R33 | **Satelliti**: preavviso delle unità di **1–3 giorni** sui passaggi, per coprire le attività | dato [A] (`[MT-SOZINOV]`, PVO, anni '60–'70) |

---

## 10. Fonti

| Sigla | Fonte | Dove |
|---|---|---|
| `[RC-AP402M]` | I. Ustinov, Музей отечественной фототехники, scheda «АП-402М» | http://www.rus-camera.ru/ap-402m.htm (L) |
| `[RC-AP402]` | idem, «АП-402» | http://www.rus-camera.ru/ap-402.htm (L) |
| `[RC-AP405]` | idem, «АП-405» | http://www.rus-camera.ru/ap-405.htm (L) |
| `[RC-AFA39]` | idem, «АФА-39» | http://www.rus-camera.ru/afa-39.htm (L) |
| `[RC-RA39]` | idem, «РА-39» | http://www.rus-camera.ru/RA-39.htm (L) |
| `[RC-A39SM]` | idem, «А-39С-М» | http://www.rus-camera.ru/a-39c-m.htm (L) |
| `[RC-AFA41]` | idem, «АФА-41» | http://www.rus-camera.ru/afa-41.htm (L) |
| `[RC-AFA42]` | idem, «АФА-42» | http://www.rus-camera.ru/afa-42.htm (L) |
| `[RC-AFA54]` | idem, «АФА-54» | http://www.rus-camera.ru/afa-54.htm (L) |
| `[RC-A84]` | idem, «А-84» | http://www.rus-camera.ru/a-84.htm (L) |
| `[RC-A87PV]` | idem, «А-87ПВ» | http://www.rus-camera.ru/a-87pv.htm (L) |
| `[RC-LIM]` | idem, «Лимонад-ФМ» | http://www.rus-camera.ru/limonad-fm.htm (L) |
| `[RC-FKPEU]` | idem, «ФКП-ЕУ» | http://www.rus-camera.ru/fkp-eu.htm (L) |
| `[RC-FKPAV]` | idem, «ФКП-2-АВ» | http://www.rus-camera.ru/fkp-2-av.htm (L) |
| `[RC-FKP21]` | idem, «ФКП-2-1», «ФКП-2-1В», «ФКП-2-2» | http://www.rus-camera.ru/FKP-2-1.htm (L) |
| `[RC-AKS5M]` | idem, «АКС-5М» e «АКС-5» | http://www.rus-camera.ru/aks-5m.htm (L) |
| `[RC-S13]` | idem, «С-13А-100-ОС» | http://www.rus-camera.ru/s-13a-100-os.htm (L) |
| `[MIG29-BP]` | *Боевое применение самолёта МиГ-29. Методическое пособие лётчику*, §1.5 «Фоторегистрирующее устройство» | http://www.mycity-military.com/uploads2/154453_1768041994_22.64.pdf (L) |
| `[IAPR18]` | Armedconflicts.com / Valka.cz, scheda del KKR-1 e KKR-2, che cita *International Air Power Review* 18, AIRtime 2005 | https://www.armedconflicts.com/-t45670 (L, traduzione automatica inglese) |
| `[RUW-SU24MR]` | Wikipedia russa, «Су-24МР», che cita «Целевое оборудование Су-24», 2fly.kz | https://ru.wikipedia.org/wiki/Су-24МР (L, testo sorgente) |
| `[16VA-R3]` | 16va.be, «The fencers of Welzow» (Su-24MR) | https://www.16va.be/3.4_la_reco_part3_eng.html (L, riletta) |
| `[RUW-AFA]` | Wikipedia russa, «Аэрофотоаппарат», elenco degli obiettivi da Д. С. Волосов, *Фотографическая оптика*, 2ª ed., 1978, p. 438 | https://ru.wikipedia.org/wiki/Аэрофотоаппарат (L) |
| `[TIB-FILM]` | relazione tradotta sulle pellicole aeree Т-42 e Т-38 e sulla macchina AFA-TK-10/18, in atti digitalizzati della TIB di Hannover | https://goobi.tib.eu/viewer/fulltext/856470848/180/ (S) |
| `[BSE-DESH]` | Л. М. Гольдман, «Дешифрирование аэроснимков», Grande enciclopedia sovietica, 3ª ed. | https://www.booksite.ru/fulltext/1/001/008/025/013.htm (L) |
| `[BMK48]` | Г. Д. Баньковский, К. И. Мархилевич, Н. К. Карпович, *Военное дешифрирование аэроснимков*, Воениздат, Mosca 1948 | https://dokumen.pub/3a59162f5da1cb2393842a3024bd6ec9.html (L, anteprima lunga) |
| `[PASHA57]` | П. С. Паша, Н. Ф. Петин, И. В. Щеглов, *Использование аэроснимков в войсках*, Воениздат, Mosca 1957 | https://amyat.narod.ru/theory/aerosnimki/index.htm (L, testo intero OCR) |
| `[MT-IVANOV]` | M. Ivanov (gen. ten.), «The Capabilities of the Reconnaissance Forces and Means of a Front and Their Employment», *Военная мысль*, ed. speciale; esercitazione del distretto baltico 1965–66; CIA-RDP10-00105R000302770001-7 | https://archive.org/details/cia-readingroom-document-cia-rdp10-00105r000302770001-7 (L) |
| `[MT-YELET]` | G. Yeletskikh (col.), «Aerial Reconnaissance in Support of the Initial Nuclear Strike of a Front», *Военная мысль*; rapporto CIA del 14/1/1977; CIA-RDP10-00105R000100470001-4 | https://archive.org/details/cia-readingroom-document-cia-rdp10-00105r000100470001-4 (L) |
| `[MT-YELET61]` | G. Yeletskikh (col.), «The Use of the Forces and Means of Aerial Reconnaissance», *Военная мысль*, ed. speciale n. 6(61), dicembre 1961; CIA-RDP80T00246A029700340001-5 | https://archive.org/details/cia-readingroom-document-cia-rdp80t00246a029700340001-5 (L, in parte) |
| `[MT-MIRONOV]` | S. Mironov (col. gen. d'aviazione), M. Mukhin (gen. magg. d'aviazione), «Urgent Tasks for the Improvement of Aerial Reconnaissance under Modern Conditions», *Военная мысль*, ed. speciale, rapporto CIA del 10/4/1962; CIA-RDP80T00246A029500180001-5 | https://archive.org/details/cia-readingroom-document-cia-rdp80t00246a029500180001-5 (L) |
| `[MT-LUGOV]` | I. Lugovtsev (gen. magg. d'aviazione), L. Astapchik (col.), «Aerial Reconnaissance of Nuclear Attack Means in the Mountains», *Военная мысль*; esercitazione del maggio 1966; CIA-RDP10-00105R000201240001-7 | https://archive.org/details/cia-readingroom-document-cia-rdp10-00105r000201240001-7 (L) |
| `[MT-SOZINOV]` | V. Sozinov (gen. ten.), «The Problems of Camouflaging the Air Defense Forces of the Country Against Space Reconnaissance», *Военная мысль*; CIA-RDP10-00105R000100810001-6 | https://archive.org/details/cia-readingroom-document-cia-rdp10-00105r000100810001-6 (L) |
| `[MT-CHET]` | (Četverikov, gen. magg. d'aviazione; il nome è mutilo nell'OCR), «Manned Aircraft or Pilotless Systems of Aerial Reconnaissance», *Военная мысль*; CIA-RDP10-00105R000100870001-0 | https://archive.org/details/cia-readingroom-document-cia-rdp10-00105r000100870001-0 (L, in parte) |
| `[FAP-SHS]` | Ministero della Difesa russo, ordine n. 150 del 30/4/2007, *Федеральные авиационные правила по штурманской службе государственной авиации*, punti 61–66 | https://www.businesspravo.ru/Docum/DocumShow.asp?DocumID=125547&DocumType=7 (L) |
| `[NIIRS-HIST]` | IRARS Committee, *Civil NIIRS Reference Guide*, appendice III «History of NIIRS» | https://irp.fas.org/imint/niirs_c/app3.htm (L) |
| `[AFPAM-12]` | USAF, AFPAM 14-210 *USAF Intelligence Targeting Guide*, 1/2/1998, cap. 12 (materiali di bersaglio) | https://irp.fas.org/doddir/usaf/afpam14-210/part12.htm (L) |
| `[AFPAM-5]` | idem, cap. 5 (sviluppo del bersaglio) | https://irp.fas.org/doddir/usaf/afpam14-210/part05.htm (L) |
| `[ISPRS04]`, `[16VA-R1]`, `[16VA-R2]`, `[16VA-R4]` | come nel dossier 18 §13 | — |
