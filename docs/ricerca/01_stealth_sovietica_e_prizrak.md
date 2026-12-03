# 01 — Stealth sovietica 1962–1989, motori, designazioni e scheda del Prizrak

Dossier per il simulatore «Prizrak»: aereo stealth sovietico fittizio, finestra 1983–1989, guerra ipotetica contro la NATO.
Ambito: la teoria di Ufimtsev e il suo viaggio verso Lockheed (§1); i progetti sovietici attenti alla RCS (§2); i materiali
assorbenti e la «plasma stealth» (§3); cosa sapeva Mosca della stealth americana (§4); i motori disponibili (§5); codici
d'*izdeliye*, nomi NATO e usi esistenti del nome «Prizrak» (§6). La **Parte B** (§7) è una proposta di design per l'aereo
fittizio, motivata riga per riga. Chiudono le lacune (§8) e la bibliografia (§9).
Non trattati qui: radar NATO e catene d'ingaggio, avionica e armi per anno, guerra elettronica (altri dossier del §16
della visione).

Legenda della confidenza: **[A]** alta (fonte primaria o più fonti concordanti), **[M]** media (una sola fonte affidabile,
oppure conoscenza consolidata non verificata in questa sessione), **[B]** bassa (stima, fonte debole o in conflitto: da
verificare prima dell'uso).
Unità metriche: lunghezze in m, masse in kg, spinte in kgf (1 kgf = 9,81 N), consumi specifici in kg/(kgf·h), RCS in m²
(dBsm = 10·log₁₀ m²). Velocità in km/h o numero di Mach.

Nota sulle fonti: il sito CREST della CIA e alcuni siti russi (testpilot.ru, secretprojects) non erano leggibili in modo
automatico in questa sessione. Dove un documento è citato solo tramite il suo riassunto o l'OCR indicizzato, lo dico e
abbasso la confidenza.

---

# PARTE A — Fatti storici

## 1. Ufimtsev e la teoria fisica della diffrazione

### 1.1 L'uomo e il libro
- **Pëtr Jakovlevič Ufimcev** (Пётр Яковлевич Уфимцев), nato l'8 luglio 1931 a Ust'-Čaryšskaja Pristan' (Altaj). **[A]**
  (https://en.wikipedia.org/wiki/Pyotr_Ufimtsev; sue slide RASA 2014,
  https://rasa-usa.org/wp-content/uploads/2018/01/Ufimtsev_RASA_2014.pdf)
- Dal 1954 lavora al **ЦНИРТИ** (TsNIRTI, Istituto centrale di ricerca radiotecnica del Ministero della Difesa), fondato nel
  1943 su iniziativa dell'ammiraglio-ingegnere A. I. Berg; Ufimtsev lo descrive come il centro sovietico per i problemi
  della radiolocalizzazione. Il nome precedente dell'istituto era TsNII-108. **[A]** (slide RASA 2014, fonte primaria;
  Lenta.ru 2022, https://lenta.ru/articles/2022/10/12/stealth/)
- Dottorato (kandidat) nel 1959 al TsNIRTI; doktor nauk nel 1970 a Leningrado. **[M]** (Wikipedia)
- Nel 1973 passa all'**Istituto di radiotecnica ed elettronica dell'Accademia delle Scienze (IRE AN SSSR)**. **[M]**
  (Lenta.ru 2022; Wikipedia cita l'IRE senza anno)
- **Il libro**: *Метод краевых волн в физической теории дифракции* («Metodo delle onde di bordo nella teoria fisica della
  diffrazione»), Mosca, **Sovetskoe Radio, 1962**, 243 pagine. **[A]** (slide RASA 2014; scheda DTIC della traduzione)
- Il termine «teoria fisica della diffrazione» (PTD, ФТД) compare per la prima volta nella sua relazione al **2° Simposio
  pansovietico sulla diffrazione**, Gor'kij, 1962. **[A]** (slide RASA 2014)
- In sostanza: l'ottica fisica classica sbaglia la diffrazione sui bordi; la PTD aggiunge la corrente «di bordo» e
  calcola bene la RCS di corpi con spigoli. Ufimtsev mostra un caso in cui l'ottica fisica sbaglia di 30 dB rispetto
  all'esperimento. **[A]** (slide RASA 2014)
- La pubblicazione fu autorizzata perché il lavoro fu giudicato senza valore militare o economico rilevante. **[M]**
  (Wikipedia; la formula viene da Ufimtsev stesso, riportata da più articoli divulgativi)

### 1.2 Come arrivò a Lockheed
- **1971**: la Foreign Technology Division dell'USAF (Wright-Patterson) traduce il libro: documento
  **FTD-HC-23-259-71**, DTIC **AD0733203**, 223 pagine. **[A]** (https://apps.dtic.mil/sti/pdfs/AD0733203.pdf, scheda e
  copertina indicizzate; data di copertina in parte illeggibile nell'OCR, il 1971 è coerente con la sigla «-71»)
- **1974**: DARPA chiede a cinque industrie studi su aerei a bassa osservabilità. Lockheed non è invitata; Ben Rich ed
  Ed Martin ottengono di partecipare senza contratto. **[A]** (https://en.wikipedia.org/wiki/Lockheed_Have_Blue, che cita
  Aronstein & Piccirillo, *Have Blue and the F-117A*, AIAA 1997)
- **1975**: **Denys Overholser**, matematico del gruppo radar della Skunk Works, legge la traduzione e la usa come base
  del programma **ECHO 1**, che calcola la RCS di superfici piane. Con ECHO 1 si sceglie tra circa 20 forme un delta
  sfaccettato. Il modello in scala 1:3 provato a Grey Butte conferma le previsioni. **[A]** (Wikipedia Have Blue; Rich &
  Janos, *Skunk Works*, 1994)
- Discrepanza: nelle memorie di Rich il lavoro di Ufimtsev è datato «nove o dieci anni prima» e alcuni testi parlano di un
  articolo del 1964. La traduzione FTD è del libro del 1962. **[M]** (Rich citato in
  https://philip.greenspun.com/blog/2016/12/03/history-of-stealth-aircraft-russian-science-and-american-engineering/)
- **1 novembre 1975**: Lockheed e Northrop ricevono 1,5 milioni di dollari ciascuna per la fase 1 dell'XST
  (*Experimental Survivable Testbed*). **Aprile 1976**: vince Lockheed, dopo le prove RATSCAT di marzo; Northrop perde per
  la RCS laterale più alta. **[A]** (Wikipedia Have Blue)
- **Have Blue**: primo volo **1 dicembre 1977** (Bill Park). HB1001 perso il 4 maggio 1978, HB1002 l'11 luglio 1979.
  **[A]** (Wikipedia Have Blue)
- **Senior Trend / F-117**: contratto 16 novembre 1978 *(Wikipedia scrive 1977 nella sezione Have Blue: da verificare)*,
  primo volo **18 giugno 1981**, capacità operativa **ottobre 1983**. **[A]** per volo e IOC, **[B]** per la data del
  contratto. (https://en.wikipedia.org/wiki/Lockheed_F-117_Nighthawk)
- Northrop usò la PTD anche per il B-2. **[M]** (Wikipedia Ufimtsev)
- Il debito è pubblico dal **14 maggio 1991**: Malcolm Browne, *New York Times*, «2 Rival Designers Led the Way to
  Stealthy Warplanes»; poi *Aviation Week*, 16 dicembre 1991. Ufimtsev cita lo stesso articolo come «primo annuncio».
  **[A]** (https://web.archive.org/web/20180829080816/https://www.nytimes.com/1991/05/14/science/2-rival-designers-led-the-way-to-stealthy-warplanes.html;
  slide RASA 2014)

### 1.3 Che cosa ne fece l'URSS
- Al TsNIRTI la PTD serviva a calcolare la **RCS delle testate e dei missili balistici**, non degli aerei. Lo dice
  Ufimtsev stesso: in URSS per i missili balistici, negli USA per gli aerei. **[A]** (slide RASA 2014, fonte primaria)
- Ufimtsev lavorò poi sulla diffrazione da «corpi neri» per un progetto di **materiali assorbenti** con obiettivo
  −40 dB. Le slide non danno la data. **[M]** (slide RASA 2014)
- Ottenne il **Premio di Stato dell'URSS** (anno non trovato). **[M]** (Wikipedia)
- Nel **settembre 1990** va a UCLA come professore ospite. **[A]** (Wikipedia; più fonti concordi)
- Lenta.ru riporta che la scoperta fu «sostanzialmente ignorata» dall'industria aeronautica sovietica. È un giudizio
  giornalistico, coerente con il rapporto CIA del 1984 (§2.1). **[M]**

**Aggancio narrativo** *(proposta)*: la teoria nasce in un istituto militare sovietico, viene usata per le testate e
dimenticata per gli aerei; l'Occidente la traduce nel 1971 e ci costruisce l'F-117. Il Prizrak è l'URSS che la riprende.
Il gioco può far comparire Ufimtsev solo come autore citato nei briefing: è una persona reale, risultava in vita almeno
nel febbraio 2024 (membro onorario dei Pioneers of Stealth) **[M]**. Meglio non metterlo in scena come personaggio.

---

## 2. Progetti sovietici a bassa osservabilità, anni '70–'80

### 2.1 Il quadro: la valutazione CIA del 1984
- **CIA, Directorate of Intelligence, Office of Scientific and Weapons Research**, «Soviet Work on Radar Cross Section
  Reduction Applicable to a Future Stealth Program», **SW 84-10015, febbraio 1984**, SECRET, oggi declassificato
  (CIA-RDP86R00254R000100050001-4, https://www.cia.gov/readingroom/node/1624487). Giudizi chiave **[M]** (letti tramite
  OCR indicizzato e riassunti, non sul PDF):
  - negli anni '70 i sovietici **non avevano un programma stealth** che combinasse forma e materiali assorbenti;
  - il loro lavoro sulla riduzione della RCS era **inferiore ai migliori risultati americani** ma cresceva in quantità e
    qualità;
  - la **teoria** sovietica era paragonabile a quella americana, a giudicare dalla letteratura aperta;
  - i progressi sui materiali assorbenti erano in gran parte per tentativi;
  - una parte della tecnologia utile era già stata trasferita all'URSS.
- Carlo Kopp sostiene che prima del 1991 i sovietici non presero sul serio la stealth americana e che lo sforzo sui radar
  anti-stealth nacque dopo la guerra del Golfo. È un giudizio di analista, non una fonte primaria. **[B]**
  (https://www.ausairpower.net/APA-Rus-Low-Band-Radars.html)

### 2.2 Sukhoi T-60S (Т-60С)
| Dato | Valore | Conf. |
|---|---|---|
| Ruolo | bombardiere medio supersonico, sostituto di Tu-22M3 e Su-24 | [M] |
| Avvio | 1983 (Simonov torna capo progettista e lancia lo studio dal T-4MS) oppure 1984 | [B] (fonti in conflitto) |
| Programma | «B-90» (bombardiere degli anni '90); forma finale «T-54» intorno al 1993 | [B] |
| Configurazione | ala a geometria variabile, fusoliera portante, 2 motori con ugelli 2D orientabili | [B] («si ritiene») |
| Stealth | «caratteristiche stealth incorporate»: nessun dato, nessuna cifra di RCS | [B] |
| Masse e prestazioni | vuoto 32 t, decollo 85 t, M 2,04, raggio 2 200 km, tangenza 20 km | [B] (FAS le chiama «congetturali») |
| Motori | 2 × 23 500 kgf; alcuni forum indicano R-79 o R-179-300, poi AL-41F | [B] |
| Fine | cancellato nei primi anni '90 a favore di Su-34 e Tu-22M3M | [M] |

Fonti: https://en.wikipedia.org/wiki/Sukhoi_T-60S; https://nuke.fas.org/guide/russia/bomber/t-60.htm (aggiornata 2000,
basata su Venik/aeronautics.ru,
https://web.archive.org/web/20010809161423/http://www.aeronautics.ru/t60s01.htm);
https://en.wikipedia.org/wiki/Post-PFI_Soviet/Russian_aircraft_projects. La pagina di testpilot.ru
(http://www.testpilot.ru/russia/sukhoi/t/60/t60.htm) oggi contiene solo l'intestazione.

**Cosa si sa davvero**: che il progetto esisteva, che era un bombardiere di Sukhoi degli anni '80 nato dal T-4MS, e che
fu cancellato. **Cosa è speculazione**: forma, motori, cifre e soprattutto il grado di stealth. Nessuna fonte
indipendente lo descrive come aereo stealth nel senso dell'F-117. **[A]** su questa distinzione.

Un articolo divulgativo russo sostiene che l'OKB Mjasiščev tentò di ridisegnare l'M-17 in forma poco visibile
(«M-17RP»), senza risultati, e che da lì nacque la richiesta di bassa osservabilità per il T-60. **[B]** (riassunto di
ricerca di aviation21.ru/warhead.su, pagine non lette direttamente)

### 2.3 Programma I-90: MFI di Mikoyan (5.12 → 1.42 / 1.44) e LFI
Fonte principale: Viktor Markovskij, *Aviamaster*, ripreso da airwar.ru (http://www.airwar.ru/enc/xplane/mfi.html),
con riscontri su Wikipedia (https://en.wikipedia.org/wiki/Mikoyan_Project_1.44) e RuWiki
(https://ru.ruwiki.ru/wiki/МиГ_1.44).

| Data | Fatto | Conf. |
|---|---|---|
| fine anni '70 (fine 1979) | primi requisiti per il caccia del futuro: multiruolo, **bassa osservabilità in tutte le bande** (visiva, radar, IR, emissioni), supermanovrabilità, crociera supersonica | [M] |
| inizio anni '80 | codice provvisorio **«izdeliye 5.12»**, scelto per sembrare una variante del MiG-29 (9.12) in caso di fuga di notizie | [M] |
| 1983 | approvazione del programma «I-90» e del programma mirato complessivo con requisiti tecnico-tattici | [M] |
| 1986 | decreto segreto congiunto Politburo–Consiglio dei ministri sul programma **MFI**; primi disegni esecutivi del 5.12 | [M] |
| 1987 | difesa dell'avanprogetto (MFI e LFI) | [M] |
| 1988 | requisito operativo specifico per l'1.42 | [M] |
| 1989 | inizio costruzione del primo esemplare, ormai **«progetto 1.42»** | [M] |
| fino al 1994 | sei «edizioni» del progetto, quattro provate con modelli volanti in scala | [M] |
| 1991 | difesa del progetto preliminare e del simulacro; ugelli rotondi orientabili al posto di quelli piatti | [M] |
| 29 feb 2000 | primo volo dell'**1.44** (18 minuti, ~1 000 m, 500–600 km/h, pilota V. Gorbunov) | [A] |

Misure di bassa osservabilità previste o presenti **[M]** (airwar.ru):
- presa ventrale «schermata» dalla fusoliera; condotti a **S** che nascondono i compressori;
- **baia armi interna** ventrale (si studiò anche una baia dorsale, scartata perché richiedeva gru per caricare);
- portello sul cannone da 30 mm;
- ugelli **piatti** previsti all'inizio e abbandonati per problemi di temperatura nel raccordo tondo-rettangolare;
- fessure ridotte tra superfici mobili; derive inclinate di 15°;
- **nessun rivestimento assorbente** sul dimostratore 1.44: rinviato alla fase successiva («il problema del
  verniciatore»);
- difetti ammessi: derive ventrali che fanno da diedro riflettente, bordi di portelli senza dentellatura, giunzioni
  angolose.

Cifre di RCS: Wikipedia riporta «meno di 0,3 m²» senza plasma e 0,001 m² con plasma, attribuite a «esperti russi».
**[B]** (stime giornalistiche, non misure).

**LFI** (caccia leggero del programma I-90): Mikoyan propose l'**izdeliye 4.12**, ritirato perché l'OKB non poteva
finanziare MFI e LFI insieme. Sukhoi e Yakovlev presentarono studi (Yak-43, derivato del Yak-41 «più stealth»). Nessun
dato affidabile su RCS o date. **[B]** (https://en.wikipedia.org/wiki/Post-PFI_Soviet/Russian_aircraft_projects)

**Lettura per il gioco**: tutto ciò che l'URSS fece davvero nella finestra 1983–1989 è **carta, gallerie del vento e
modelli volanti**. Nessun aereo sovietico a bassa osservabilità volò prima del 1997 (Su-47/S-37) e del 2000 (1.44).
**[A]**

### 2.4 Altri OKB e istituti
| Ente | Cosa risulta | Conf. |
|---|---|---|
| **Sukhoi** | T-60S (§2.2); il Su-47 (S-37 «Berkut», primo volo 25 settembre 1997) nasce da studi di metà anni '80; nessun progetto stealth noto nella finestra oltre al T-60S | [M] per il volo, [B] per l'origine |
| **Mikoyan** | MFI 5.12/1.42, LFI 4.12 (§2.3) | [M] |
| **Yakovlev** | Yak-43 per l'LFI, «più stealth» del Yak-41; nessun dato | [B] |
| **Mjasiščev** | M-17RP (§2.2); proposta M-6LK-M per il B-90 | [B] |
| **Tupolev** | nessun progetto stealth documentato prima del 1991 | — (nessuna fonte) |
| **TsNIRTI** (ЦНИРТИ) | PTD per la RCS dei missili balistici (§1.3) | [A] |
| **IRE AN SSSR** | Ufimtsev vi lavora dal 1973 | [M] |
| **TsAGI** | aerodinamica dell'MFI: canard, delta con freccia 40–45°, presa ventrale «meno visibile al radar» | [M] |
| **Centro di Lagarkov** (oggi ITAE/ИТПЭ RAN) | nel 1989 A. N. Lagarkov dirige un centro scientifico di elettrodinamica applicata creato su sua iniziativa presso l'Istituto alte temperature; dal 1999 è l'ITAE, autonomo dal 2007; i suoi compositi a bassa riflessione furono usati nell'ammodernamento di aerei militari (senza date né tipi) | [M] (https://bigenc.ru/c/lagar-kov-andrei-nikolaevich-6e140c) |
| **NIIP Tikhomirov** | nessun legame documentato con la bassa osservabilità nella finestra | — |
| **NIITP / Centro Keldysh** | plasma stealth, ma annunciata nel 1999 (§3.3) | [M] |

---

## 3. Materiali assorbenti radar sovietici e «plasma stealth»

### 3.1 Cosa sono (fisica utile al modello)
- I materiali radioassorbenti (РПМ) sono compositi: matrice non metallica (polimero o ceramica) con cariche magnetiche o
  dielettriche. Cariche magnetiche classiche: **ferro carbonile** e **ferriti**. Campo d'uso dichiarato: da 100 MHz a
  80 GHz. **[M]** (Grande Enciclopedia Russa, https://bigenc.ru/c/radiopogloshchaiushchie-materialy-c016e9, letta tramite
  riassunto di ricerca)
- Le relazioni di Kramers-Kronig limitano lo spessore minimo di un assorbitore a banda larga. Un rivestimento sottile
  funziona bene solo in una banda stretta (esempio citato: ferriti efficaci tra 4 e 6 GHz). **[M]** (stessa voce;
  comunicato TGU 2025)
- Conseguenza per il gioco: un rivestimento a ferrite **non aiuta in VHF** (lunghezza d'onda 1–2 m) e poco in banda L.
  Lì conta solo la forma, e anche la forma rende meno quando i dettagli sono confrontabili con la lunghezza d'onda.
  **[A]** (fisica consolidata; v. anche §4.3)

### 3.2 Cosa si sa delle applicazioni sovietiche fino al 1989
- **Testate balistiche**: riduzione della RCS calcolata con la PTD al TsNIRTI. **[A]** (Ufimtsev). Il *Soviet Military
  Power* 1986 del Pentagono parlava di ricerche sovietiche su una testata «stealth» contro le difese antimissile. **[M]**
  (https://www.csmonitor.com/1986/0326/agon.html)
- **Aerei**: nessuna applicazione documentata di RAM su un aereo sovietico di serie prima del 1991. La CIA nel 1984
  giudica il lavoro sovietico sui RAM empirico e indietro rispetto agli USA. **[M]**
- **MFI 1.44**: previsto un rivestimento assorbente, mai applicato sul dimostratore. **[M]** (§2.3)
- I rivestimenti di cabina «a bassa riflessione» di Su-30, Su-34 e Tu-160 sono attribuiti a lavori post-sovietici. **[B]**
- Il vetro giallino delle cabine Mikoyan (MiG-25, MiG-31, 1.44) **non** è un film metallico anti-radar: è il colore
  del vetro termoresistente. **[M]** (airwar.ru, articolo MFI)
- Ferriti e ferro carbonile erano tecnologie note in URSS dagli anni '50–'60 (radiotecnica, antenne, camere anecoiche);
  la loro applicazione a cellule di aereo non è documentata. **[B]**

**Lacuna dichiarata**: non ho trovato una storia documentata dei RAM aeronautici sovietici (VIAM, NII di settore) per gli
anni '70–'80. Per il gioco serve una scelta di design, non un dato storico (§7.8).

### 3.3 La «plasma stealth» del Centro Keldysh — **fuori finestra**
- **Gennaio 1999**: intervista ITAR-TASS ad **Anatolij Koroteev**, direttore del Centro Keldysh (ex NII dei processi
  termici, NIITP); articolo di N. Novičkov del 20 gennaio 1999. **[M]** (https://en.wikipedia.org/wiki/Plasma_stealth)
- Dichiarazioni successive: generatore sotto 100 kg, potenza di qualche decina di kW, RCS ridotta di oltre 100 volte
  (20 dB); prove su un **Su-27IB** riportate nel giugno 2002 dal *Journal of Electronic Defense*. **[B]** (nessuna
  verifica indipendente)
- Problemi noti: il plasma emette e si vede, lascia una scia ionizzata, chiede molta energia elettrica. **[M]**
- Precedente americano: il progetto Oxcart della CIA (anni '60) provò la combustione di carburante con cesio. **[M]**
  (stessa voce)
- **Per il gioco: escluso.** L'annuncio è del 1999, dieci anni dopo la fine della finestra. Non esistono prove di un
  dispositivo pronto negli anni '80. **[A]** su date; la decisione è di design.

---

## 4. Cosa sapeva l'URSS della stealth americana fino al 1989

### 4.1 Cronologia pubblica
| Data | Evento | Conf. |
|---|---|---|
| 22 ago 1980 | il segretario alla Difesa Harold Brown annuncia pubblicamente l'esistenza di tecnologie «stealth» | [A] (https://www.csmonitor.com/1980/0825/082544.html) |
| anni '80 | la stampa occidentale parla di un fantomatico «F-19»; Testors vende il modellino F-19 (successo commerciale) e poi, nel 1988–89, un fittizio **MiG-37B «Ferret-E»**, controparte sovietica | [M] (https://fantastic-plastic.com/mig-37b-ferret-stealth-fighter-concept-by-testors.html) |
| 1986 | *Krasnaja Zvezda* pubblica «Perché il Pentagono ha bisogno dell'invisibilità e della stealth», accusando gli USA di voler logorare l'URSS economicamente; il maresciallo Ogarkov parla di un «salto qualitativo» che cambierà le operazioni | [M] (E. Ulsamer, *Air Force Magazine*, 1 nov 1986, https://airandspaceforces.com/?p=2634) |
| anni '80 | un memorandum CIA, «Stealth Programs and Technology: Soviet Exploitation of the Western Press», nota che gli articoli di Bill Sweetman valgono circa il 40% dei riferimenti alla stampa occidentale nelle pubblicazioni sovietiche sul tema | [B] (data non trovata; https://nationalinterest.org/blog/buzz/desperate-intel-soviets-carefully-read-one-western-reporter-146781, non letto direttamente) |
| 10 nov 1988 | il Pentagono riconosce l'**F-117A** e mostra una sola foto sgranata | [A] (Wikipedia F-117) |
| 22 nov 1988 | presentazione pubblica del **B-2** a Palmdale (Plant 42); non ha ancora volato | [A] (https://aviationweek.com/defense-space/capturing-stealth-how-aviation-week-covered-b-2-bomber-rollout) |
| 17 lug 1989 | primo volo del B-2 | [A] |
| aprile 1990 | primo vero show pubblico dell'F-117 (fuori finestra) | [A] (https://www.holloman.af.mil/About/Fact-Sheets/Display/Article/317344/f-117a-nighthawk) |

- **Have Blue** restò segreto fino agli anni '90: nella finestra l'URSS non poteva conoscerne forma e dati dalla stampa.
  **[M]**
- Fonti sovietiche aperte (*Zarubežnoe voennoe obozrenie*, *Aviacija i kosmonavtika*) seguivano la stampa occidentale;
  non ho trovato i singoli articoli del 1988–89 sull'F-117. **[B]** (lacuna)

### 4.2 Reazioni e contromisure studiate
- Attese americane nel 1986: l'URSS avrebbe cercato difese efficaci **e** propri velivoli stealth; una nuova generazione
  di difese aeree «molto costosa e all'inizio poco efficace». **[M]** (Ulsamer 1986)
- **Radar VHF**: la difesa aerea sovietica aveva già molti radar metrici (P-18 «Terek»). Il successore **1L13 Nebo-SV**
  fu sviluppato da circa il 1981 ed entrò in servizio tra il 1984 e il 1986 (fonti in conflitto); il **55Ž6 «Nebo»**
  (3D, VHF) è datato 1982. **[M]** per l'esistenza, **[B]** per le date
  (https://www.ausairpower.net/APA-Nebo-SVU-Analysis.html; https://bigenc.ru/c/nebo-sv-8bc237)
- Questi radar non nacquero come «anti-stealth»: la motivazione documentata è la scoperta a lungo raggio e la resistenza
  ai disturbi. Il marketing anti-stealth è post-sovietico. **[M]** (Kopp)
- **Radar bistatici**: sistemi come il «Barrier-E» (NNIIRT, 390–430 MHz) sono post-sovietici; non ho trovato bistatici
  anti-stealth sovietici in servizio prima del 1989. **[B]** (lacuna)

### 4.3 Perché il VHF funziona (dato fisico, utile al gioco)
- A 150 MHz la lunghezza d'onda è 2 m: bordi, derive e prese sono grandi quanto pochi λ. Si è in regime di risonanza; le
  sfaccettature non deviano l'eco in modo netto e i RAM sottili non assorbono. **[A]**
- Il VHF però ha fasci larghi, risoluzione scarsa in angolo e quota, e non guida un missile. Scopre, non ingaggia. **[A]**
- Simmetria con il gioco: la NATO del 1983–89 aveva pochi radar metrici in Europa centrale. Il Prizrak è quindi
  ottimizzato contro le bande S, C, X (AWACS, HAWK, Patriot, caccia). *(dettagli nel dossier sui radar NATO)*

---

## 5. Motori sovietici disponibili 1983–1989

| Motore (izdeliye) | Spinta max a secco / con postbruciatore (kgf) | Massa a secco (kg) | Consumo specifico a secco / PC (kg/kgf·h) | Rapporto di diluizione | Date | Conf. |
|---|---|---|---|---|---|---|
| **RD-33** (Klimov, «izdeliye 88» *(da verificare)*) | 5 040 / 8 300 | 1 055 | 0,77 / 1,85–2,05 | 0,49 | sviluppo dal 1968, primo avviamento 1974, serie dal 1981; MiG-29 in servizio dal 1983 | [A] spinte e massa; [M] consumi a secco; [B] consumo con PC |
| **AL-31F** (Ljul'ka/Saturn, izdeliye 99) | 7 600–7 800 / 12 500 | 1 520–1 530 | 0,78 / 1,92–1,96 | 0,56 | progetto dal 1973, prove statali chiuse nel 1985, serie a Ufa e Mosca; Su-27 in servizio dal 1985 | [A] PC e izdeliye; [M] secco e consumi |
| **AL-21F-3** (Su-24M) | 7 650 / 11 200 | ~1 800 *(non verificato)* | — | turbogetto | in servizio dagli anni '70 | [M] spinte (Wikipedia Su-24); [B] massa |
| **R-95Š** (Su-25, senza PC) | 4 100 / — | non trovata | 1,28 (medio) | turbogetto | in servizio dal 1981 | [M] |
| **R-195** (Su-25, senza PC) | ~4 500 / — | non trovata | — | turbogetto | fine anni '80 | [B] |
| **R-79V-300** (Yak-141) | ~11 000 / 15 500 | ~2 750 *(non verificato)* | — | — | primo avviamento 1984 (Wikipedia), in prova 1983–91; **mai di serie** | [M] spinte; [B] massa e date |
| **AL-41F** (izdeliye 20, per l'MFI) | — / 14 000 | 1 585–1 600 | — | — | provato in volo su MiG-25 laboratorio negli anni '90; **fuori finestra** | [M] |

Fonti: https://en.wikipedia.org/wiki/Klimov_RD-33; https://en.wikipedia.org/wiki/Saturn_AL-31;
https://ru.ruwiki.ru/wiki/АЛ-31Ф; https://en.wikipedia.org/wiki/Sukhoi_Su-24;
https://milavia.net/aircraft/su-25/su-25_specifications.htm; https://en.wikipedia.org/wiki/Tumansky_R-79V-300; airwar.ru
MFI per l'AL-41F.

Note:
- **Nessun motore sovietico da caccia senza postbruciatore** esisteva nella finestra con spinte di 5–8 t. Le versioni
  senza PC dell'RD-33 (RD-33B/NB, RD-5000B) sono post-sovietiche. **[M]** (Wikipedia RD-33)
- I motori senza PC disponibili (R-95Š, R-195) sono turbogetti semplici da 4–4,5 t: troppo deboli per un bimotore
  supersonico da 25 t. **[A]** (aritmetica sulle spinte)
- Un ugello piatto e un motore a ciclo variabile erano nei piani dell'MFI, non realtà. **[M]**

---

## 6. Designazioni, nomi NATO e usi del nome «Prizrak»

### 6.1 Codici d'izdeliye e sigle di servizio
- **Izdeliye** (изделие, «prodotto») è il codice interno di fabbrica, diverso dalla sigla di servizio. **[A]**
- **Sukhoi**: lettera + numero. In origine **S** = ala a freccia (*strelovidnoe*), **T** = ala a delta (*treugol'noe*).
  Poi «T-» diventa prefisso generale anche per ali non a delta: T-6 (Su-24, geometria variabile), T-8 (Su-25), T-10
  (Su-27), T-60S. Varianti con suffissi: T-6M (Su-24M), T-10V (Su-34). **[M]**
  (https://en.wikipedia.org/wiki/Soviet_Union_military_aircraft_designation_systems)
- **Mikoyan**: numeri decimali. MiG-29 = **9.12**, 9.13, 9.15 (MiG-29M); MiG-31 = **izdeliye 01**; MFI = 5.12, poi 1.42
  e 1.44; LFI = 4.12; intercettore MDP = 7.01; MiG-23 = 23-xx. Il 5.12 fu scelto per sembrare un MiG-29: precedente utile
  per il nostro codice. **[M]** (airwar.ru MFI; Wikipedia)
- **Tupolev**: numeri a due cifre o lettere: Tu-22M = izdeliye 45, Tu-160 = izdeliye 70. **[M]**
- **Yakovlev**: Yak-41 = izdeliye 48. **[B]**
- **Programmi dell'aviazione**: sigle per decennio: **I-90** (caccia), **B-90** (bombardiere), **Sh-90** (assalto), poi
  LFS, LUS. **[M]** (Wikipedia, progetti post-PFI)
- **Sigle di servizio**: OKB + numero (Su-24, MiG-29). Regola di Stalin dal 1940 circa: **numeri dispari ai caccia**, pari
  agli altri. Seguita da MiG e in parte da Sukhoi (Su-24 pari; ma Su-25 dispari pur essendo d'assalto), mai da Tupolev
  (Tu-95 bombardiere dispari, Tu-128 intercettore pari). Tendenza, non legge. **[M]**
  (https://www.globalmilitary.net/guides/russian-aircraft-designations/)
- **Nomi propri**: in URSS gli aerei non avevano nomi ufficiali; esistevano nomi informali o di progetto (Su-25
  «Grač», S-37 «Berkut»). «Prizrak» come nome di progetto o soprannome è quindi plausibile. **[M]**

### 6.2 Nomi in codice NATO (ASCC, oggi AFIC)
Regole **[A]** (https://en.wikipedia.org/wiki/NATO_reporting_name; https://www.designation-systems.net/non-us/wdrc.html):
- assegnati dall'Air Standardization Coordinating Committee (USA, Regno Unito, Canada, Australia, Nuova Zelanda), non
  dalla NATO in senso stretto;
- **F** = caccia (poi anche aerei d'attacco), **B** = bombardieri, C = trasporti, H = elicotteri, M = varie (ricognizione,
  addestramento, AWACS, rifornitori);
- **una sillaba** = elica (pistoni o turboelica), **due sillabe** = getto; parole rare o inventate, difficili da confondere
  alla radio;
- varianti con suffisso: Fencer-D, Flanker-B.
- Prima del nome, gli USA usavano designazioni provvisorie legate all'aeroporto dove l'aereo era visto dal satellite:
  **RAM-J** (Su-25), **RAM-K** (Su-27), **RAM-L** (MiG-29), **RAM-P** (Tu-160), dove RAM = Ramenskoe/Žukovskij. **[B]**
  (forum Secret Projects, che cita Gunston; https://www.secretprojects.co.uk/threads/dod-temporary-designations-for-soviet-chinese-aircraft-based-on-airfield.5440/)
  Spunto per il gioco: nelle intercettazioni dei primi mesi il Prizrak può essere «RAM-x» prima di ricevere un nome.

**Nomi «F» già assegnati** (aerei sovietici, russi e cinesi) **[A]** (Wikipedia, lista caccia; designation-systems.net):
Faceplate (Ye-2A), Fagin (J-20), Fagot (MiG-15; prima «Falcon»), Faithless (23-01), Fang (La-11), Fantail (La-15), Fantan
(Q-5), Fargo (MiG-9), Farmer (MiG-19/J-6), **Fearless** (identificazione errata: aereo inesistente), Feather (Yak-15/17),
Felon (Su-57), Fencer (Su-24), Fiddler (Tu-128; Fiddler-A prima «Fateful»), Fin (La-7), Finback (J-8), Firebar (Yak-28P),
Firebird (J-10), Firkin (Su-47), Fishbed (MiG-21), Fishcan (J-7E), Fishpot (Su-9/11), Fitter (Su-7/17/20/22), Flagon
(Su-15), Flanker (Su-27), Flashlight (Yak-25/27), **Flatpack** (1.44; Wikipedia aggiunge «Foxglove»), Flipper (Ye-152),
Flogger (MiG-23/27), Flora (Yak-23), Flounder (JH-7), Forger (Yak-38), Foxbat (MiG-25), Foxhound (MiG-31), Frank (Yak-9),
Fred (P-63), Freehand (Yak-36), Freestyle (Yak-141; prima «Fulmar»), Fresco (MiG-17), Fritz (La-9), Frogfoot (Su-25),
**Frosty** (Tu-10), Fulcrum (MiG-29), Fullback (Su-34).

**Nomi «B» già assegnati** **[A]**: Backfin (Tu-98), Backfire (Tu-22M), Badger (Tu-16), Bank (B-25), Barge (Tu-85), Bark
(Il-2), Bat (Tu-2), Beagle (Il-28; prima «Butcher»), Bear (Tu-95/142), Beast (Il-10), Bison (M-4/3M), Blackjack (Tu-160),
Blinder (Tu-22; prima «Beauty»), Blowlamp (Il-54), Bob (Il-4), Boot (Tu-91), Bosun (Tu-14), Bounder (M-50), Box (A-20),
Brawny (Il-40), Brewer (Yak-28; prima «Brassard»), Buck (Pe-2), Bull (Tu-4), Butcher (Tu-82).

Altri nomi da evitare perché già noti in altri ambiti: **Ferret** (il MiG-37B fittizio di Testors), **Fogbank** (materiale
classificato delle armi nucleari USA), **Fennec** (elicottero Eurocopter). **[M]**

### 6.3 Mezzi e programmi reali chiamati «Prizrak» / «Призрак»
| Uso | Cosa è | Periodo | Conf. |
|---|---|---|---|
| **Brigata «Prizrak»** | formazione armata separatista nel Donbas, fondata da Aleksej Mozgovoj | dal 2014 | [A] (https://en.wikipedia.org/wiki/Prizrak_Brigade) |
| **«Fantasma di Kyiv»** (ucr. Привид Києва, rus. Призрак Киева) | leggenda di un pilota ucraino di MiG-29; l'aeronautica ucraina ammise che era un mito (30 aprile/1 maggio 2022) | 2022 | [A] (https://en.wikipedia.org/wiki/Ghost_of_Kyiv) |
| **Ka-58 «Čërnyj Prizrak»** («Spettro nero») | elicottero stealth Kamov di fantasia: modellini Zvezda e Revell; GlobalSecurity lo dà per fittizio | anni 2000 | [M] (https://www.globalsecurity.org/military/world/russia/ka-58.htm) |
| **«Sekira-Prizrak»** | concetto di drone ad ala fissa lanciato da un multirotore (azienda Kingpro), 120 km, 3 kg | anni 2020 | [B] (https://focus.ua/voennye-novosti/729315-drony-rf-dron-matka-sekira-prizrak-letit-na-120-km) |
| Film e serie | «Prizrak» (thriller sovietico 1991; commedia 2015), «Krasnyj prizrak» (2021), «Afganskij prizrak» | varie | [M] |

- Non ho trovato **nessun aereo, missile o programma militare sovietico** chiamato «Prizrak» nella finestra 1983–1989.
  **[M]** (assenza di risultati: non è prova definitiva)
- **Rischio da segnalare**: i due usi militari più noti del nome sono legati alla guerra in Ucraina (2014 e 2022). Non è
  un ostacolo legale, ma la pagina del gioco e la stampa li incontreranno. Conviene una nota nel materiale promozionale:
  il nome viene dal significato della parola, ambientato nel 1983–89. *(proposta)*

---

# PARTE B — Proposta di design per il Prizrak (fittizio)

Tutto ciò che segue è **invenzione motivata**. I confronti con aerei reali usano i dati della Parte A. Le cifre del Prizrak
sono **[B]** per definizione; la confidenza indicata accanto ai riferimenti reali resta quella della fonte.

## 7. Scheda del Prizrak

### 7.1 Filosofia
1. **Sukhoi più che Lockheed**: un bimotore robusto della classe Su-24, non un F-117. Il cliente è l'aviazione del
   fronte, che opera da piste disperse e vuole un aereo da manutenere sul campo.
2. **Forme prudenti + tanta vernice**: sfaccettature moderate e bordi allineati (la PTD dà la teoria; i calcolatori
   sovietici limitano la complessità delle forme), più RAM a ferrite pesante dove la forma non basta. RCS frontale di un
   ordine di grandezza **peggiore** dell'F-117.
3. **Supersonico ma non in crociera**: prese fisse con condotti a S e vernice limitano la velocità massima. Crociera
   subsonica come l'F-117, scatto supersonico per sganciarsi.
4. **Difetti sovietici credibili**, presi dalla critica all'1.44 (§2.3): ugelli tondi visibili da dietro, fessure del
   tettuccio, torretta optoelettronica che sporge quando è estratta.

### 7.2 Codice, nome NATO, cronologia fittizia
| Voce | Proposta | Motivazione |
|---|---|---|
| Codice d'izdeliye (1ª scelta) | **«T-6S»** | Mimetismo come il 5.12 dell'MFI: sui documenti sembra una variante del Su-24 (T-6). «S» come *skrytnyj* (nascosto) nelle carte interne. Non trovato in uso. [B] |
| Codice (alternativa) | **«T-66»** | Serie T-6x di Sukhoi dopo il T-60S. Non trovato per Sukhoi; «Tu-66» era un progetto Tupolev anni '40 (collisione minima). [B] |
| Codice (alternativa) | **«izdeliye 3.21»** | Stile decimale Mikoyan; serie 3.xx non trovata in uso (1.xx, 4.12, 5.12, 7.01, 9.xx sì). [B] |
| Programma VVS | «**IB-90**» (caccia-bombardiere degli anni '90) | Coerente con I-90, B-90, Sh-90. Da verificare: «IB» è usato per il Su-27IB (1990). [B] |
| Nome NATO (1ª scelta) | **«Falchion»** | Due sillabe (getto), iniziale F (caccia/attacco), parola rara (spada ricurva), nessuna collisione trovata. [B] |
| Nome NATO (alternativa) | **«Fathom»** | Due sillabe, rara alla radio; ironia involontaria («sondare», «capire»). [B] |
| Nome NATO (alternativa) | **«Fescue»** | Due sillabe (un'erba), tono derisorio tipico dei nomi NATO. [B] |
| Designazione provvisoria USA | «RAM-?» o sigla di un altro aeroporto di prova (Achtubinsk) | Spunto per le intercettazioni prima del nome (§6.2). [B] |
| Cronologia fittizia | requisito 1979–80; decreto 1981; primo volo 1984; serie limitata dal 1986; scoperto dall'Occidente nel 1987 | Anticipa di 3–5 anni l'MFI: è la «licenza» del gioco, come l'F-19 per MicroProse. [B] |

### 7.3 Dimensioni e masse
| Voce | Prizrak (proposta) | Riferimenti reali | Motivazione |
|---|---|---|---|
| Lunghezza | 21,5 m | F-117 20,09 m [A]; Su-24MK 22,53 m [A] | Baie da 5 m in tandem con i condotti a S. |
| Apertura | 14,0 m | F-117 13,21 m [A] | Ala fissa: la geometria variabile del Su-24 è incompatibile con la bassa osservabilità (giunti, fessure). |
| Altezza | 4,6 m | F-117 3,78 m [A]; Su-24 6,19 m [A] | Derive inclinate di 30°, più basse di quelle verticali. |
| Superficie alare | 62 m² | F-117 72 m² [A]; Su-24 55,2 m² [A] | Carico alare ~420 kg/m² al decollo normale. |
| Freccia del bordo d'attacco | 48° | MFI 40–45° [M]; F-117 67,5° [M] | Compromesso tra supersonico e allineamento dei bordi. |
| Massa a vuoto | 15 800 kg | F-117 13 381 kg [A]; MiG-29 ~11 000 kg [M] | +600 kg di RAM e strutture delle baie rispetto a un aereo convenzionale della stessa taglia. |
| Carburante interno | 8 500 kg | Su-24MK totale 11 100 kg [A] | Serve per il raggio del §7.5. |
| Decollo normale | ~26 000 kg (2 KAB-500 + 2 R-73 interni) | F-117 MTOW 23 814 kg [A] | Somma: vuoto + carburante + carico + equipaggio. |
| Decollo massimo | 32 000 kg (con piloni esterni) | Su-24MK 43 755 kg [A] | Ruolo da «bombardiere» in guerra aperta, quando la stealth conta meno. |

### 7.4 Motori
- **Scelta: 2 × derivato dell'AL-31F** (izdeliye 99), con sigla fittizia «**izdeliye 99S**»: 12 500 kgf con PC, 7 600 kgf
  a secco, ~1 600 kg ciascuno (+70 kg per lo schermo dell'ugello). [B] su derivato; base AL-31F [A]/[M] (§5).
- Rapporto spinta/peso al decollo normale: 25 000 / 26 000 ≈ **0,96** con PC; 15 200 / 26 000 ≈ 0,58 a secco.
  Sufficiente per il combattimento (MiG-29 ~1,1 [M]), non per la supermanovrabilità.
- **Perché non l'RD-33**: 2 × 8 300 kgf bastano per un aereo da ~20 t, che però non porta la KAB-1500 all'interno. **[B]**
  Resta come variante leggera per un'eventuale versione da caccia.
- **Perché non l'R-79**: mai di serie, più pesante, disponibile solo a fine finestra. **[B]**
- Consumo: 0,78 kg/kgf·h a secco al massimo; ~0,85–0,9 ai regimi parziali di crociera (stima). [B]
- Ugelli **rotondi** convergenti-divergenti con prolunga dorsale («coda a castoro») che li copre dall'alto e di lato.
  L'MFI rinunciò agli ugelli piatti per problemi termici (§2.3): il Prizrak fa lo stesso. Il settore posteriore resta
  il punto debole radar e IR.

### 7.5 Prestazioni
| Voce | Proposta | Riferimenti | Motivazione |
|---|---|---|---|
| Velocità max in quota (11 km) | **M 1,7** (~1 800 km/h) | Su-24 M 1,6 [A]; MiG-29 M 2,25 [M] | Prese fisse con condotti a S, nessuna rampa mobile (fessure); la vernice a ferrite limita il riscaldamento. |
| Velocità max al livello del mare | **1 250 km/h** (M 1,02) | Su-24MK 1 315 km/h [A] | Limite strutturale e termico della vernice. |
| Crociera | 850–950 km/h (M 0,8–0,85) | F-117 max M 0,92 [A] | Regime di minimo consumo; nessuna supercrociera vera (M 1,0–1,1 a secco in quota, solo leggera). |
| Tangenza | 15 500 m | F-117 13 700 m [A]; Su-24 11 000 m [A] | Ala più grande del Su-24, spinta maggiore. |
| Raggio lo-lo-lo (2 KAB-500, solo interni) | **550–650 km** | Su-24MK 615 km con 3 t e serbatoi esterni [A] | Stima: ~3,4 kg/km a bassa quota (resistenza ~3 250 kgf a 26 t con L/D 8; 0,85 kg/kgf·h; 850 km/h). 1 200 km a bassa quota = ~4 100 kg + 2 000 kg di riserve, rullaggio e combattimento. |
| Raggio hi-lo-hi | **1 000–1 150 km** | F-117 autonomia 1 720 km [A] | 800 km alti (~2,4 kg/km) + 300 km bassi per tratta. |
| Autonomia di trasferimento | 3 000 km (interno); sonda di rifornimento retrattile | Su-24MK 2 775 km [A] | Sonda retrattile come sul Su-24M, con portello. |
| Fattore di carico | +7 g | MiG-29 +9 g [M]; Su-24 +6,5 g [B] | Struttura appesantita dalle baie: caccia «onesto», non da duello. |
| Corsa di decollo / atterraggio | 800 m / 900 m con paracadute. Col toml di oggi e senza flaperoni, a 26,1 t: **~1065 m a secco, ~709 m col postbruciatore**; atterraggio a 20 t **~684 m col paracadute**, ~1159 m senza (CALCOLO del dossier 25 §C3 ed §E5). Con i flaperoni tornano i valori del dossier 09 §7.1; la scelta è aperta (25 §P9) — *corretto secondo il dossier 25 «Correzioni da fare altrove» e §C3, 2026-12-04* | — | Coerente con piste disperse di 1 500–2 000 m. |

### 7.6 Carico e baie interne
Ordigni di riferimento (dati reali):

| Arma | Lunghezza | Diametro | Apertura | Massa | In servizio | Conf. |
|---|---|---|---|---|---|---|
| KAB-500L | 3,05 m | ~0,40 m *(non verificato)* | ~0,75 m *(non verificato)* | 525–534 kg | 1975 | [A] lunghezza, massa, data; [B] resto |
| KAB-500KR | ~3,05 m | ~0,35 m | ~0,75 m | ~520 kg | ~1984 | [B] |
| KAB-1500L | 4,28 m | 0,58 m | 0,85 m (Wikipedia riporta valori in conflitto) | ~1 500 kg | anni '80 (progetto); produzione citata 1995 | [B] |
| Kh-58 | 4,80 m | 0,38 m | 1,17 m | 650 kg | 1982 sul Su-24M | [M] |
| Kh-29L | ~3,9 m | 0,38 m | ~1,1 m | ~660 kg | ~1980 | [B] |
| R-27R | 4,08 m | 0,23 m | 0,77 m | 253 kg | adozione formale 1987–90; in uso sul MiG-29 dai primi anni '80 | [M] |
| R-27ER | 4,78 m | 0,26 m | 0,80 m | 350 kg | fine anni '80 | [M] |
| R-73 | ~2,9 m | 0,17 m | ~0,51 m | ~105 kg | decreto 22 giugno 1984 | [A] data; [M] misure |
| R-60M | ~2,14 m | 0,12 m | ~0,39 m | ~44 kg | anni '70–'80 | [M] |

Fonti: https://en.wikipedia.org/wiki/KAB-500L; https://en.wikipedia.org/wiki/KAB-1500L; https://en.wikipedia.org/wiki/Kh-58;
http://www.airwar.ru/weapon/avv/r27.html; http://www.airwar.ru/weapon/avv/r73.html; http://www.airwar.ru/weapon/avv/r60.html.

Proposta di baie **[B]**:
| Baia | Dimensioni utili (L × l × h) | Carichi tipici | Motivazione |
|---|---|---|---|
| **2 baie principali** affiancate, ventrali | 5,0 × 1,25 × 0,85 m ciascuna | per baia: 1 × KAB-1500L, **oppure** 1 × Kh-58, **oppure** 1 × KAB-500L/KR, **oppure** 1 × R-27R/ER | La larghezza è dettata dalle ali fisse del Kh-58 (1,17 m) e la lunghezza da Kh-58 e R-27ER (4,8 m) più i margini per l'eiettore. Due baie affiancate come sull'F-117 (2 punti d'aggancio, 2,3 t in totale [A]). |
| **2 baie laterali** piccole, sotto le prese | 3,1 × 0,6 × 0,5 m ciascuna | 1 × R-73 o 1 × R-60M | Autodifesa e caccia a corto raggio senza aprire le baie grandi. |
| Cannone **GŠ-301** da 30 mm | interno, con portello | 150 colpi | Come MiG-29/Su-27 [M]; il portello sul cannone era previsto anche per l'MFI [M]. |
| 4 piloni subalari amovibili | — | +4 000 kg (bombe, Kh-29, serbatoi) | Guerra convenzionale «a stealth spenta». Anche smontati lasciano attacchi: +RCS minima. |

- Carico interno massimo: 2 × KAB-1500L + 2 × R-73 ≈ **3 200 kg**. Carico totale con piloni: **~7 000 kg**.
- Le baie hanno lanciatori a **espulsione** (sul modello di quelli del MiG-31 per gli R-33, citati per l'MFI [M]): il
  missile viene spinto fuori e acceso dopo. Il tempo di apertura (2–3 s *(stima)*) è il momento di massima RCS.
- La guida semiattiva degli R-27R obbliga a tenere il radar sul bersaglio fino all'impatto (vincolo della visione §8.1).

### 7.7 Carrello e robustezza
- Carrello triciclo; anteriore a **due ruote con parafango** (come Su-24 e MiG-29, contro i detriti delle piste in erba
  o in calcestruzzo rovinato). Principali a ruote a **bassa pressione** del tipo Su-25/Su-27 (1 030 × 320 mm, già usate
  sull'1.44 [M]). [B] per la scelta
- **Paracadute freno** e gancio d'arresto per piste corte. [B]
- Portelli con bordi **dentellati** e allineati con le altre superfici: carrello estratto = RCS ×30–100 (§7.9).
- Manutenzione: pannelli d'accesso con guarnizioni conduttive da ritoccare dopo ogni apertura. Tempo di preparazione tra
  due voli più lungo di un Su-24 (gameplay: la vernice danneggiata aumenta la RCS). [B]

### 7.8 Forme, materiali e RAM
- **Pianta allineata**: bordi d'attacco ala a 48°, bordi d'uscita a freccia inversa parallela, derive inclinate di 30°
  con bordi paralleli all'ala. Concentra gli echi in pochi «picchi» (§7.9).
- **Fusoliera** a sezione romboidale schiacciata con sfaccettature larghe (poche decine di pannelli, non centinaia):
  scelta coerente con calcolatori sovietici meno potenti. La PTD permette di prevedere la diffrazione dei bordi.
- **Prese** sotto i bordi d'attacco, con condotti a S che nascondono il compressore (come l'MFI). Niente griglie
  sull'ingresso (come quelle dell'F-117): troppo complesse per il supersonico. Rivestimento assorbente dentro i condotti.
- **Radome** con antenna a schiera di fessure inclinata verso il basso (devia la riflessione speculare).
- **Torretta ottica e laser retrattile** sotto il muso (sul modello della «Kaira-24» del Su-24M [M]); estratta aggiunge
  RCS frontale-inferiore.
- **Tettuccio** senza montanti trasversali; nessun film metallico (non documentato in URSS nella finestra, §3.2): il
  vano dell'abitacolo resta un contributo fisso di RCS. Scelta voluta.
- **RAM**: vernice a base di ferriti e ferro carbonile, 2–4 mm, ~10 kg/m² sulle zone critiche (bordi, prese, ugelli,
  derive), ~500–600 kg in totale. Efficace in bande S, C, X (−10/−15 dB); scarsa in L; nulla in VHF. Si degrada con
  pioggia, calore e danni. Massa e spessore: **stime [B]** (nessun dato sovietico trovato).

### 7.9 RCS stimata per settore e banda — **[B], proposta per il modello di gioco**
Configurazione pulita, baie chiuse, carrello retratto, torretta rientrata. Valori in m², polarizzazione media, elevazione
±10°.

| Settore (azimut dal muso) | VHF (~150 MHz) | L (~1,3 GHz) | S (~3 GHz) | C (~5,5 GHz) | X (~10 GHz) | Ku (~15 GHz) |
|---|---|---|---|---|---|---|
| Frontale (0° ±30°) | 0,5–2 | 0,1–0,3 | 0,05–0,1 | 0,03–0,06 | **0,02–0,05** | 0,02–0,04 |
| Picchi dei bordi d'attacco (±48°, larghezza ±2°) | 3–10 | 2–5 | 1–3 | 1–3 | 1–3 | 1–3 |
| Laterale (60°–120°) | 3–10 | 1–3 | 0,5–2 | 0,3–1 | 0,3–1 | 0,3–1 |
| Picco al traverso (90° ±2°, derive e fianchi) | 20–50 | 10–30 | 10–30 | 10–20 | 10–20 | 10–20 |
| Picchi dei bordi d'uscita (±132°) | 3–10 | 1–5 | 1–3 | 1–3 | 1–3 | 1–3 |
| Posteriore (150°–210°, ugelli) | 2–5 | 0,5–1 | 0,3–0,8 | 0,2–0,5 | 0,2–0,5 | 0,2–0,5 |
| Dal basso / dall'alto (elevazione > 30°) | ×3–10 rispetto al frontale | idem | idem | idem | idem | idem |

Motivazione delle tendenze: la forma rende di più alle bande alte; i RAM a ferrite lavorano bene in S–X; in VHF le
dimensioni dei dettagli sono confrontabili con λ (risonanza, §4.3). I picchi nascono dall'allineamento dei bordi: chi vola
deve evitare di mostrare a un radar le direzioni normali ai bordi. «Picco in virata» della visione §6: in virata
l'elevazione cambia e il ventre (piatto) si mostra.

Variazioni di configurazione (moltiplicatori sulla RCS del settore interessato) **[B]**:
| Configurazione | Effetto |
|---|---|
| Baie principali aperte | ×30–100 nei settori inferiori e laterali (cavità risonanti); ×10 frontale |
| Baia laterale aperta | ×5–10 sul lato interessato |
| Carrello estratto | ×30–100 frontale e inferiore |
| Torretta ottica estratta | +0,2–0,5 m² frontale-inferiore |
| Sonda di rifornimento estratta | +0,1–0,3 m² frontale |
| Ogni pilone esterno montato (vuoto) | +0,3–0,5 m²; con carico +1–3 m² |
| Vernice danneggiata (per zona) | il RAM perde 5–10 dB in quella zona |
| Portello del cannone aperto | +0,1–0,5 m² frontale |

### 7.10 Confronto degli ordini di grandezza (frontale, banda X)
Le cifre reali sono stime aperte, spesso in conflitto: tutte **[B]** salvo dove indicato.

| Aereo | RCS frontale (m²) | dBsm | Distanza di scoperta relativa (∝ RCS^¼, MiG-29 = 100%) | Fonte |
|---|---|---|---|---|
| F-117A | 0,001–0,003 (alcune fonti 0,025) | −30/−25 | 13–17% | Richardson (citato da Wikipedia F-117); tabella in https://www.mnd.gov.tw/File/20928; Fourikis citato da forum |
| **Prizrak (proposta)** | **0,02–0,05** | **−17/−13** | **~30%** | §7.9 |
| F-16C | ~1,2 (F-16A ~5) | +1/+7 | ~75–110% | GlobalSecurity (https://www.globalsecurity.org/military/world/stealth-aircraft-rcs.htm) |
| MiG-29 | 3–5 | +5/+7 | 100% | GlobalSecurity |
| Su-24 | **non trovata**; stima 5–15 | +7/+12 | ~110–140% | stima di questo dossier |
| Su-27 | 10–15 | +10/+12 | ~125–140% | GlobalSecurity |
| F-15 | 10–25 | +10/+14 | ~125–160% | GlobalSecurity |

Lettura: il Prizrak è ~10 volte più visibile dell'F-117 e ~100 volte meno di un MiG-29. Un radar che vede un MiG-29 a
200 km vede il Prizrak di fronte a ~60 km e l'F-117 a ~30 km. Di fianco o con le baie aperte il Prizrak torna un aereo
normale.

### 7.11 Equipaggio: due, in tandem
| Argomento | Due posti | Un posto |
|---|---|---|
| Dottrina VVS | Su-24 e Su-34 hanno pilota e navigatore-operatore: per l'attacco notturno a bassa quota l'aviazione del fronte vuole due persone [A] | i caccia sovietici sono monoposto |
| Carico di lavoro | navigazione senza radar, RSBN, gestione del laser e della TV, Beryoza e disturbo: troppo per un uomo con l'avionica del 1985 | l'F-117 è monoposto, ma con avionica più automatica [A] |
| Ruolo caccia | il navigatore gestisce IRST e radar mentre il pilota manovra | più leggero, tettuccio più piccolo |
| RCS | tandem: sezione frontale quasi uguale al monoposto | — |
| Gioco | il navigatore diventa una voce (in italiano) e un aiuto regolabile; il giocatore può prendere entrambi i posti | — |

**Proposta: due posti in tandem.** Il posto affiancato del Su-24 allarga il muso e peggiora la RCS frontale: scartato.
[B] per la scelta, [A] per i fatti citati.

### 7.12 Riepilogo in una riga
**Prizrak (T-6S, NATO «Falchion»)**: bimotore 2 × AL-31F derivati, 21,5 × 14,0 m, 15,8 t a vuoto, 26 t al decollo normale,
M 1,7 in quota, 1 250 km/h al suolo, raggio 550–650 km lo-lo-lo, 2 baie da 5,0 × 1,25 m (KAB-1500L, Kh-58, R-27) più 2
baie per R-73, cannone da 30 mm, 2 posti in tandem, RCS frontale in banda X 0,02–0,05 m².

---

## 8. Lacune note
1. **Documenti CIA/DIA**: il rapporto SW 84-10015 (1984) e il memorandum sulla stampa occidentale sono citati tramite OCR
   indicizzato e riassunti. Va scaricato il PDF da CREST e letto per intero. Da cercare anche i *Soviet Military Power*
   1987–1990 e le *Intelligence Assessment* successive al 1984.
2. **T-60S**: nessuna fonte primaria; la pagina di testpilot.ru è vuota. Mancano dati affidabili sulla stealth. Possibili
   fonti: libri di Yefim Gordon sulla storia di Sukhoi; *Krylja Rodiny*; archivio di aeronautics.ru.
3. **RAM sovietici 1970–1989**: nessuna storia documentata trovata (VIAM, NII di settore, applicazioni su aerei o missili).
   Spessori, masse e attenuazioni del §7.8 sono stime.
4. **RCS del Su-24 e del MiG-29**: nessuna cifra seria trovata per il Su-24; quelle del MiG-29 sono stime aperte.
5. **Stampa sovietica 1988–89 sull'F-117 e sul B-2**: articoli di *Zarubežnoe voennoe obozrenie* e *Krasnaja Zvezda* non
   reperiti.
6. **Radar VHF e bistatici sovietici**: date di servizio del Nebo-SV in conflitto (1984 o 1986); nessun bistatico
   anti-stealth documentato prima del 1991.
7. **Motori**: consumo con postbruciatore dell'RD-33, masse di AL-21F-3, R-79 e R-95Š non verificate; codice «izdeliye 88»
   per l'RD-33 non confermato.
8. **Armi**: misure di KAB-500KR, KAB-1500L e Kh-29L incerte; date di adozione formale contro date d'uso (R-27).
9. **Designazioni provvisorie RAM-x**: elenco completo non trovato (fonte da forum).
10. **Collisioni di nomi**: «Falchion», «Fathom», «Fescue», «T-6S», «T-66», «3.21» non risultano usati nelle liste
    consultate; manca un controllo sui nomi NATO dei radar e dei sistemi elettronici di bordo (liste DoD separate).
11. **Ufimtsev**: anno del Premio di Stato e circostanze dell'espatrio non verificati; il lavoro sui «corpi neri» e sui RAM
    non è datato.
12. **Contratto Senior Trend**: Wikipedia riporta 16 novembre 1977 in una sezione; altre fonti 1978. Da controllare su
    Aronstein & Piccirillo.

## 9. Bibliografia

### Ufimtsev e Have Blue
- Ufimtsev, P. Ya., *Metod kraevych voln v fizičeskoj teorii difrakcii*, Sovetskoe Radio, Mosca 1962. Traduzione USAF FTD-HC-23-259-71 (1971), DTIC AD0733203: https://apps.dtic.mil/sti/pdfs/AD0733203.pdf
- Ufimtsev, P. Ya., slide «PTD» per RASA, 2014: https://rasa-usa.org/wp-content/uploads/2018/01/Ufimtsev_RASA_2014.pdf
- Ufimtsev, P. Ya., «The 50-Year Anniversary of the PTD», *IEEE Antennas and Propagation Magazine* 55(3), 2013, doi:10.1109/MAP.2013.6586621
- Wikipedia, «Pyotr Ufimtsev»: https://en.wikipedia.org/wiki/Pyotr_Ufimtsev
- Browne, M., «2 Rival Designers Led the Way to Stealthy Warplanes», *The New York Times*, 14 maggio 1991: https://web.archive.org/web/20180829080816/https://www.nytimes.com/1991/05/14/science/2-rival-designers-led-the-way-to-stealthy-warplanes.html
- Rich, B. e Janos, L., *Skunk Works*, Little, Brown 1994 (citato in https://philip.greenspun.com/blog/2016/12/03/history-of-stealth-aircraft-russian-science-and-american-engineering/)
- Aronstein, D. C. e Piccirillo, A. C., *Have Blue and the F-117A*, AIAA 1997: https://books.google.com/books?id=rzXdGpkDa7YC
- Wikipedia, «Lockheed Have Blue»: https://en.wikipedia.org/wiki/Lockheed_Have_Blue
- Wikipedia, «Lockheed F-117 Nighthawk»: https://en.wikipedia.org/wiki/Lockheed_F-117_Nighthawk
- Lenta.ru, «Nevidimyj front», 12 ottobre 2022: https://lenta.ru/articles/2022/10/12/stealth/

### Progetti sovietici
- Markovskij, V., articolo sull'MFI (*Aviamaster*), su airwar.ru: http://www.airwar.ru/enc/xplane/mfi.html
- Wikipedia, «Mikoyan Project 1.44»: https://en.wikipedia.org/wiki/Mikoyan_Project_1.44
- RuWiki, «MiG 1.44»: https://ru.ruwiki.ru/wiki/МиГ_1.44
- Wikipedia, «Post-PFI Soviet/Russian aircraft projects»: https://en.wikipedia.org/wiki/Post-PFI_Soviet/Russian_aircraft_projects
- Wikipedia, «Sukhoi T-60S»: https://en.wikipedia.org/wiki/Sukhoi_T-60S
- FAS, «T-60»: https://nuke.fas.org/guide/russia/bomber/t-60.htm
- Venik, «Sukhoi T-60S Project» (archivio): https://web.archive.org/web/20010809161423/http://www.aeronautics.ru/t60s01.htm
- testpilot.ru, «T-60S» (oggi vuota): http://www.testpilot.ru/russia/sukhoi/t/60/t60.htm
- Gordon, Y., *Sukhoi S-37 and Mikoyan MFI*, Midland 2002 (non consultato)

### Intelligence e reazioni
- CIA, «Soviet Work on Radar Cross Section Reduction Applicable to a Future Stealth Program», SW 84-10015, feb. 1984: https://www.cia.gov/readingroom/node/1624487
- CIA CREST, Middleton, D., «Stealth Technology: Progress in Concealing Planes»: https://www.cia.gov/readingroom/node/2004688
- *Christian Science Monitor*, «'Stealth' plane: a secret that's been out since 1976», 25 ago 1980: https://www.csmonitor.com/1980/0825/082544.html
- *Christian Science Monitor*, 26 mar 1986 (Soviet Military Power, testata stealth): https://www.csmonitor.com/1986/0326/agon.html
- Ulsamer, E., «In Focus: Stealth in the Nick of Time», *Air Force Magazine*, 1 nov 1986: https://airandspaceforces.com/?p=2634
- *The National Interest*, sul memorandum CIA e Sweetman: https://nationalinterest.org/blog/buzz/desperate-intel-soviets-carefully-read-one-western-reporter-146781
- Aviation Week, presentazione del B-2: https://aviationweek.com/defense-space/capturing-stealth-how-aviation-week-covered-b-2-bomber-rollout
- Holloman AFB, scheda F-117A: https://www.holloman.af.mil/About/Fact-Sheets/Display/Article/317344/f-117a-nighthawk
- Kopp, C., «Russian Low Band Radars»: https://www.ausairpower.net/APA-Rus-Low-Band-Radars.html; «Nebo SVU Analysis»: https://www.ausairpower.net/APA-Nebo-SVU-Analysis.html
- Grande Enciclopedia Russa, «Nebo-SV»: https://bigenc.ru/c/nebo-sv-8bc237

### Materiali e plasma
- Grande Enciclopedia Russa, «Radiopogloščajuščie materialy»: https://bigenc.ru/c/radiopogloshchaiushchie-materialy-c016e9
- Grande Enciclopedia Russa, «Lagar'kov Andrej Nikolaevič»: https://bigenc.ru/c/lagar-kov-andrei-nikolaevich-6e140c
- Wikipedia, «Plasma stealth»: https://en.wikipedia.org/wiki/Plasma_stealth

### Motori e armi
- Wikipedia, «Klimov RD-33»: https://en.wikipedia.org/wiki/Klimov_RD-33
- Wikipedia, «Saturn AL-31»: https://en.wikipedia.org/wiki/Saturn_AL-31; RuWiki, «AL-31F»: https://ru.ruwiki.ru/wiki/АЛ-31Ф
- Wikipedia, «Tumansky R-79V-300»: https://en.wikipedia.org/wiki/Tumansky_R-79V-300
- Milavia, scheda Su-25: https://milavia.net/aircraft/su-25/su-25_specifications.htm
- Wikipedia, «Sukhoi Su-24»: https://en.wikipedia.org/wiki/Sukhoi_Su-24
- Wikipedia, «KAB-500L»: https://en.wikipedia.org/wiki/KAB-500L; «KAB-1500L»: https://en.wikipedia.org/wiki/KAB-1500L; «Kh-58»: https://en.wikipedia.org/wiki/Kh-58
- airwar.ru, R-27: http://www.airwar.ru/weapon/avv/r27.html; R-73: http://www.airwar.ru/weapon/avv/r73.html; R-60: http://www.airwar.ru/weapon/avv/r60.html

### RCS di confronto
- GlobalSecurity, «Stealth aircraft RCS»: https://www.globalsecurity.org/military/world/stealth-aircraft-rcs.htm
- Ministero della Difesa di Taiwan, rivista con tabella RCS: https://www.mnd.gov.tw/File/20928
- Richardson, D., *Stealth Warplanes*, 2001 (citato da Wikipedia F-117, non consultato)

### Designazioni e nomi
- Wikipedia, «NATO reporting name»: https://en.wikipedia.org/wiki/NATO_reporting_name
- Wikipedia, liste per caccia e bombardieri: https://en.wikipedia.org/wiki/List_of_NATO_reporting_names_for_fighter_aircraft; https://en.wikipedia.org/wiki/List_of_NATO_reporting_names_for_bomber_aircraft
- Parsch, A., «Western Designations of Soviet/Russian and Chinese Military Aircraft and Missiles»: https://www.designation-systems.net/non-us/wdrc.html
- Wikipedia, «Soviet Union military aircraft designation systems»: https://en.wikipedia.org/wiki/Soviet_Union_military_aircraft_designation_systems
- GlobalMilitary, «Russian aircraft designations»: https://www.globalmilitary.net/guides/russian-aircraft-designations/
- Secret Projects, designazioni provvisorie DoD: https://www.secretprojects.co.uk/threads/dod-temporary-designations-for-soviet-chinese-aircraft-based-on-airfield.5440/

### Usi del nome «Prizrak»
- Wikipedia, «Prizrak Brigade»: https://en.wikipedia.org/wiki/Prizrak_Brigade
- Wikipedia, «Ghost of Kyiv»: https://en.wikipedia.org/wiki/Ghost_of_Kyiv
- GlobalSecurity, «Ka-58»: https://www.globalsecurity.org/military/world/russia/ka-58.htm
- *Moskovskij Komsomolec*, 3 feb 2000 (Ka-58): https://www.mk.ru/editions/daily/article/2000/02/03/128387-kogda-shpionyi-otdyihayut.html
- Focus.ua, «Sekira-Prizrak»: https://focus.ua/voennye-novosti/729315-drony-rf-dron-matka-sekira-prizrak-letit-na-120-km
- Fantastic Plastic, Testors MiG-37B «Ferret-E»: https://fantastic-plastic.com/mig-37b-ferret-stealth-fighter-concept-by-testors.html

---

## Aggiunta del 5/11/2026: il tettuccio

Un film conduttore sottile, oro od ossido di indio e stagno (ITO), riflette il radar e resta trasparente: è documentato per F-16 («Have Glass», RCS −15% circa), F-22 e, solo da forum, F-117 **[B]**. I brevetti confermano la pila metallo-ossidi e che lo spessore limita la luce che passa **[M]** (US 8,257,830; US 9,309,589). **Non trovati:** valori di trasmissione. Nel gioco 75%, STIMA.
