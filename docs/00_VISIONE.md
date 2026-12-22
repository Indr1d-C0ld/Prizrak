# Visione del progetto: simulatore stealth sovietico «Prizrak»

Stato al 30/10/2026: documento nato dal brainstorming iniziale. Raccoglie le scelte fatte (riepilogo nel §17).
Le voci segnate *(da verificare)* passano dal dossier di ricerca prima di entrare nel gioco.

## 1. Che cosa stiamo facendo

Un simulatore di volo **originale**, nel genere degli attacchi stealth notturni, in omaggio a *F-19 Stealth Fighter*
(MicroProse, 1988) e *F-117A Stealth Fighter 2.0* (1991). Non è un remake: grafica, codice, testi, musica, missioni e
nomi sono nostri. I due giochi, giocati in DOSBox, e i loro manuali (`pre_assets/`) sono il riferimento di design: cosa
funzionava, cosa era una semplificazione dell'epoca, che sensazione dava.

La novità di fondo: **tutto dal lato sovietico**. Il giocatore è un pilota dell'aviazione del fronte (VVS) su un aereo
stealth fittizio, controparte sovietica del fittizio F-19, contro la NATO della Guerra fredda.

Aggancio storico: la teoria che ha reso possibile la stealth è sovietica. Pyotr Ufimtsev pubblicò nel 1962 il metodo
delle onde di bordo nella teoria fisica della diffrazione; Lockheed lo usò per calcolare le facce di Have Blue e
dell'F-117. In URSS la teoria servì soprattutto per le testate dei missili balistici, non per gli aerei (dossier 01 §1).
Il gioco racconta l'URSS che riprende in mano la propria teoria.

### Il tributo agli originali
Restano, ripensati e ribaltati di lato:
- i livelli di tensione: guerra fredda, guerra limitata, guerra convenzionale;
- il ciclo briefing → armamento → missione → debriefing;
- la carriera con gradi, decorazioni e un albo dei piloti;
- la sensazione del pilota solo, di notte, in mezzo a una difesa aerea che si sveglia;
- l'estetica VGA/SVGA del PC di fine anni '80 e primi '90.

## 2. Requisiti del committente

1. **Lato sovietico** in tutto: aereo, armi, sensori, dottrina, gradi, decorazioni, missioni, avversari.
2. **Solo Guerra fredda: 1983–1989**, fino alla caduta del Muro. Nessuno scenario successivo, nessun conflitto reale
   (niente Afghanistan): solo guerra ipotetica contro la NATO.
3. **Lingua**: tutto in italiano, voci e radio comprese. Dove ci sarebbe il cirillico, caratteri latini ispirati al
   cirillico (§12). L'inglese selezionabile arriva solo a progetto finito.
4. **Struttura**: prima missioni singole e carriera, poi la campagna dinamica.
5. **Estetica**: grafica in stile VGA portata al massimo dell'SVGA, mai oltre; animazioni moderne e fluide.
6. **Realismo profondo** ovunque: volo, sensori, stealth, radar, guerra elettronica, armi, danni, meteo.
7. **IA simmetrica e senza trucchi**: stesse leggi fisiche, stessi sensori e limiti di ciascun mezzo.
8. **Radar** al centro del gioco, con tutte le sue meccaniche (§5).
9. Strumenti di contorno come in *688 Attack Sub Enhanced*: replay e vista della missione, statistiche personali e
   cumulative, achievement, editor di missione avanzato.
10. **Capacità aria-aria da caccia**, non solo autodifesa (§8.1).
11. **Risoluzione di base 640×480 a 256 colori**, come in 688. *Sostituita dall'utente il 22/12/2026: 960 × 540, 16:9, 256 colori, pixel art estremamente dettagliata e curata (docs/09 L8). Il motore ci passa con un nodo suo.*
12. **Manuale e riferimento totale, sempre aggiornato** (richiesta del 30/10/2026), in italiano per ora, come in 688:
    tre volumi in `docs/manuale/` (uso, riferimento tecnico, storia e unità). Ogni funzione che entra nel gioco entra
    anche nel manuale nello stesso lavoro (§19).
13. **Missioni da un seme, scambio di missioni e replay, editor avanzato** (richiesta del 30/10/2026), come in 688
    (§10.4, §10.8).
14. **Catalogo completo e reale** di mezzi, armi, bersagli e strutture civili e neutrali, per teatro e anno, e un
    **mondo vivo** che risponde a livello di tensione, ora, stagione ed eventi (richiesta del 30/10/2026;
    `docs/04_catalogo_mezzi_e_armi.md`, dossier 11–15).
15. **Effetti grafici di ogni tipo e sorgente** e **fisica dei danni** a mezzi, strutture e ambiente, con
    deformazione realistica e persistente del terreno e delle strutture (richiesta del 30/10/2026; dossier 16).
16. **Manovre e animazioni d'impiego delle armi** corrette, per noi e per l'IA, simmetriche e realistiche, secondo
    mezzo, dottrina, regole d'ingaggio e livello di crisi (richiesta del 30/10/2026; dossier 17).
17. **Ricognizione in primo piano** (richiesta del 03/11/2026): perlustrazioni senza essere visti, ricognizione
    fotografica ed elettronica come nella Guerra fredda, con un uso avanzato della torretta multifunzione anche per le
    foto; mondo ricco e completo di mezzi e strutture civili e militari (dossier 18 e 19).
    In certe missioni il bersaglio si **identifica e si conferma** confrontando ciò che si vede con un **materiale di
    riferimento** dato nel briefing (foto precedente, ripresa satellitare, rapporto d'agente, carta), con la sua età,
    qualità e possibili errori: contro esche e cambiamenti recenti, e per l'identificazione positiva delle regole
    d'ingaggio. Concept in `docs/05_concept_ricognizione.md`: torretta con fotoregistratore, contenitore «Rakurs»
    nella baia (FINZIONE), fascicolo del bersaglio disegnato dal motore, tavolo luminoso, valore dell'informazione.

## 3. L'aereo

### 3.1 Ispirazione (dossier 01)
- **Sukhoi T-60S**: bombardiere medio degli anni '80, cancellato; quasi tutto ciò che se ne dice è speculazione.
- **Programma MFI di Mikoyan**: codice 5.12 scelto per sembrare una variante del MiG-29, decreto del 1986, costruzione
  come 1.42 dal 1989. Il dimostratore 1.44 non ebbe mai il rivestimento assorbente.
- **Valutazione CIA del 1984**: negli anni '70 l'URSS non aveva un programma stealth. Il Prizrak è quindi un'ucronia
  credibile, non una ricostruzione.
- **Materiali assorbenti** a base di ferriti: nessuna storia documentata delle applicazioni sovietiche sugli aerei;
  spessori e masse sono stime nostre.
- **Ufimtsev** come base teorica. La «plasma stealth» del Centro Keldysh è del 1999: esclusa.

### 3.2 Carattere
Non un F-117 con la stella rossa. Con meno potenza di calcolo per le sfaccettature, un progetto sovietico credibile ha:
- forme più prudenti e molto materiale assorbente: **RCS peggiore dell'F-117**;
- **velocità supersonica** e buone prestazioni;
- **robustezza**: piste disperse o semipreparate, manutenzione da campo;
- **baie interne** che, aperte, fanno impennare la RCS.

### 3.3 Nome
**«Призрак» (Prizrak, spettro)**, nome dell'aereo e del gioco. Nessun programma sovietico del 1983–89 si chiamava così;
gli usi noti sono successivi (dossier 01 §6.3).

- **Codice d'izdeliye: «T-6S»**, mimetizzato come variante del Su-24, come il 5.12 dell'MFI.
- **Nome NATO: «Fathom»**, scelto tra le proposte del dossier 01. Controllo del 30/10/2026 **[M]**: non compare negli
  elenchi dei nomi NATO di caccia, bombardieri, sottomarini e navi, né negli elenchi consultati di radar ed
  equipaggiamenti (Wikipedia, liste per radar sovietici). Quegli elenchi però non sono completi. I nomi dei radar sono
  quasi sempre di due parole («Fan Song», «Flat Face»), quindi il rischio di collisione è basso.

### 3.4 Scheda proposta (dossier 01 §7, rivista da monoposto nel dossier 09 §5; invenzione [B])
- **Motori**: 2 derivati dell'AL-31F, sigla fittizia «99S». Nel 1983–89 non esisteva un motore sovietico da caccia
  senza postbruciatore. Le prese d'aria fisse a S spiegano il limite di Mach 1,7.
- **Dimensioni e masse**: 21,5 × 14,0 m, 62 m² d'ala. La lunghezza resta, dettata da baie e condotti: la cellula è
  quella del futuro biposto d'addestramento «T-6SU», come nella prassi sovietica. 15,3 t a vuoto, 9,3 t di carburante
  interno (un serbatoio al posto del secondo abitacolo), circa 26,1 t al decollo normale, 32 t al massimo; spinta/peso
  0,96.
- **Baricentro** nei limiti solo con una sequenza automatica di consumo dei serbatoi: un guasto di quel sistema diventa
  un'emergenza credibile.
- **Prestazioni**: Mach 1,7 da 11 km in su, 1250 km/h al suolo (limite di pressione dinamica), crociera
  850–950 km/h, tangenza circa 15,5 km, salita circa 230 m/s, +7 g, virata sostenuta 16–19 °/s a 1000 m. Decollo in
  circa 500 m col postbruciatore, atterraggio in circa 750 m col paracadute. Raggio 600–700 km tutto a bassa quota,
  1100–1250 km alto-basso-alto. In bassa quota consuma 5–5,5 kg/km: il dossier 01 lo sottostimava.
- **Comandi e autopilota**: fly-by-wire analogico quadruplo nel beccheggio sul modello dell'SDU-10 del Su-27, rollio e
  imbardata meccanici, limitatori di α 24° e +7 g; autopilota con i modi reali sovietici, compreso l'inseguimento del
  terreno a 200 m in automatico.
- **RCS frontale in banda X**: 0,02–0,05 m², circa 10 volte l'F-117 e circa 100 volte meno del MiG-29. Tabella
  completa per settore e banda, dal VHF alla Ku, con i moltiplicatori per baie aperte e carrello.
- **Baie**: 2 principali da 5,0 × 1,6 × 0,95 m (fino a 1600 kg ciascuna), 2 laterali da 3,1 × 0,6 × 0,6 m per R-73 o
  R-60M; cannone GSh-301 dietro uno sportello. Si adottano le misure del dossier 03 §8.2, più larghe di quelle del
  dossier 01 §7.6, perché lasciano margine agli eiettori e alle alette fisse della Kh-58 (1,17 m). **Solo baie interne**
  (scelta del 5/11/2026): niente piloni esterni, nemmeno gli amovibili proposti dal dossier 01 §7.
  Baie affiancate, centri a ±0,85 m. Pieno interno massimo: circa 28,2 t; le 32 t vengono dal vecchio progetto coi piloni.
  **Serbatoio di baia** (scelta del 6/11/2026): al posto del carico, al massimo uno per baia, 1450 kg di carburante e 1600 kg
  col guscio; montato a terra, non si sgancia (dossier 21 §10.2).
- **Carrello** robusto per piste semipreparate: parafango sul ruotino, pneumatici a bassa pressione, paracadute freno.
- **Monoposto**, come l'F-19: il giocatore fa tutto da solo, pilotaggio, sensori, armi e guerra elettronica. È una
  scelta di gioco consapevole: il dossier 01 §7.11 proponeva due posti in tandem per il carico di lavoro. Le masse
  della scheda vanno riviste per un solo posto. Il cockpit va quindi pensato perché una persona sola possa gestire
  tutto: automatismi credibili dell'epoca, priorità chiare, pagine MFD ben organizzate.

## 4. Il nemico: la NATO

- **Difesa aerea**: fasce HAWK e Nike Hercules in Germania, Patriot dal 1985 circa, Roland, Rapier, Gepard, Chaparral,
  Stinger, catena radar NADGE *(date per teatro da verificare)*.
- **E-3 AWACS** (NATO dal 1982) con gli F-15C: la minaccia principale, col radar che guarda verso il basso. Poi F-16,
  Tornado ADV, F-14, Mirage 2000, F-4F.
- **Bersagli** da "prima ora" di guerra: rampe Pershing II e GLCM, orbite AWACS, batterie Patriot, radar NADGE, basi
  con hangar rinforzati, posti comando, ponti sul Reno, depositi di carburante.
- **IA dottrinale**: stati di allerta, reti di comando con ritardi, controllo radar di emissioni, spostamento dei SAM
  dopo il tiro, radar spenti quando si teme un missile antiradiazione.
- **Dati chiave dal dossier 04**:
  - I-HAWK: circa 30–35 s dalla scoperta al lancio, 2 bersagli per batteria, un illuminatore per bersaglio, PAR e
    CWAR a 20 giri/min, prontezza in pace scaglionata tra le batterie (minuti, ore);
  - Nike Hercules: 1 bersaglio per batteria, inutile a bassa quota; quelli USA in Germania chiusi nel 1984–85;
  - Patriot USA in Germania dal 1984–85, radar con settore di 90°;
  - E-3 NATO: 18 aerei, 3 orbite per tutta l'Europa centrale, oltre 320 km contro bersagli bassi convenzionali;
  - stati di controllo delle armi (libero, stretto, trattenuto) da documento declassificato; identificazione in pace
    soprattutto visiva.
- **Punti deboli reali da far sfruttare**: pochi canali di tiro, una sola fascia di HAWK senza profondità, pochi E-3 in
  orbite prevedibili, buchi di transizione (CRC di Meßstetten spento 1984–86, passaggio dal Nike al Patriot 1987–89,
  radar Foxhunter del Tornado ADV immaturo, F-4F senza missili radar).

### 4.1 La dottrina sovietica
Il giocatore non è un lupo solitario come nell'F-19. È la punta di un'**operazione aerea** di fronte: altri reggimenti,
disturbo elettronico (Yak-28PP, Mi-8PPA), A-50 dal 1984 circa, controllo da terra stretto. Le altre incursioni
impegnano la NATO e creano diversivi naturali, simulati con le stesse regole del giocatore.

Dal dossier 05 (lezioni dell'Accademia Voroshilov e valutazioni CIA):
- l'operazione dura 24–48 ore con due o tre colpi massicci; le forze si dividono in scaglione d'urto (60%), supporto
  (25–30%) e riserva (10%);
- si aprono corridoi con circa 200 sortite contro le fasce HAWK, con due assalti a circa 8 ore di distanza;
- un corridoio resta «caldo» se la prima ondata fallisce;
- il disturbo amico degrada anche la guida da terra degli aerei sovietici, non quella del Prizrak;
- al rientro c'è il rischio di fuoco amico.

## 5. Radar e guerra elettronica (pilastro)

### 5.1 Radar nemici
- **Equazione radar completa** per ogni radar reale: potenza, guadagno d'antenna, frequenza, impulso, PRF, perdite.
- **Scansione**: un radar rotante può vederti solo quando il fascio passa. Scoperta come probabilità cumulativa giro
  dopo giro, con le fluttuazioni dell'eco (modelli di Swerling).
- **Catena di traccia**: scoperta → conferme (M su N) → traccia → aggancio di tiro, con qualità di traccia.
- **Catene di ingaggio reali**: HAWK dai radar di ricerca all'illuminatore, Patriot a scansione elettronica, Nike
  Hercules con acquisizione e tiro separati. Ogni passaggio ha i suoi tempi: sono la finestra del giocatore.
- **Notch Doppler**: volando perpendicolare alla linea di vista di un radar a impulsi Doppler si sparisce nel filtro
  del clutter. Vale per tutti, anche per i nostri radar.
- **Propagazione**: orizzonte radar (terra a 4/3), mascheramento del terreno reale, multipath a bassa quota, clutter di
  terra e di mare, attenuazione della pioggia (forte in banda X).
- **RCS per frequenza**: le onde lunghe vedono meglio l'aereo stealth, quelle dei radar di tiro molto meno. La NATO non
  aveva radar di difesa aerea in VHF (dossier 04 §1.4, da verificare per la Turchia): il pericolo a onda lunga viene
  dalle bande UHF e L, per esempio dal PAR dell'I-HAWK, la cui banda è contesa tra UHF e L.
- **Calcolo** (dossier 06): costante radar pre-calcolata e tarata su una portata pubblicata, scalata con R ∝ σ^¼;
  probabilità di scoperta in forma chiusa per i modelli di Swerling, valutata solo al passaggio del fascio; maschera
  del terreno pre-calcolata per sito. Circa 50 operazioni per coppia radar-bersaglio: decine di radar e bersagli
  costano meno di 1000 valutazioni al secondo.
- **Ordini di grandezza** dagli esempi svolti del dossier 06 (con Pd 0,5 per giro, ±15–20%): il PAR dell'HAWK vede il
  Prizrak a circa 53 km di fronte e 90 km di fianco; l'E-3 a circa 137 km di fronte e a zero in beaming entro ±3,4°.

### 5.2 Guerra elettronica
- **Avvisatore Beryoza (SPO-15LM)**: direzione per settori, minaccia principale, spie per tipo di emettitore, aggancio e
  illuminazione continua, toni e scala di potenza. Va interpretato. Copre solo **4,4–10 GHz**: **non vede l'E-3 AWACS
  in banda S** né i radar di scoperta a onde lunghe, e la sua metà anteriore è cieca quando il nostro radar emette
  (dossier 02 §4.1). Un AWACS che ti guarda non ti avvisa. Restano fuori anche TPS-43, il PAR dell'HAWK e l'HIPAR del
  Nike; si vedono invece CWAR e illuminatori dell'HAWK, il radar di tiro del Nike, il Patriot e i radar dei caccia
  (dossier 04).
- **Libreria degli emettitori** dal briefing, con errori e lacune; un emettitore sconosciuto viene segnalato come tale.
  La raccolta ELINT su un radar nuovo può essere l'obiettivo di una missione di guerra fredda.
- **Disturbo**: rumore e inganno, distanza di *burn-through*, cambio di frequenza, *home-on-jam*. Disturbare rivela la
  presenza: per un aereo stealth è una scelta pesante.
- **Antiradiazione**: Kh-58 col pod di localizzazione passiva (famiglia Fantasmagoriya) *(da verificare)*; Kh-31P dal
  1988 circa.

### 5.3 Il nostro radar
L'URSS degli anni '80 non aveva radar a bassa probabilità di intercettazione: ogni emissione si sente.
- **Radar d'attacco** e **radar di inseguimento del terreno** per la bassa quota notturna (sul modello del Relyef del
  Su-24): eccezionali, ma accenderli mette l'aereo sugli schermi ESM della NATO.
- **Gestione delle emissioni**: spazzate brevi, settore stretto, potenza ridotta, finestre di emissione pianificate.
- **Alternativa passiva**: Beryoza, localizzatore, TV, laser, radio.

### 5.4 Resa
- Schermi a CRT in stile VGA: persistenza del fosforo, rumore, clutter, settore che spazza.
- Nel replay, la vista dall'alto con i fasci che ruotano e le probabilità di scoperta che salgono ad ogni passaggio.

## 6. Firme e scoperta

- **RCS per aspetto e banda**, con tabelle per ogni configurazione: baie aperte, carrello, danni.
- **Picco in virata**: cambiare aspetto verso un radar costa.
- **Firma IR**: motori, scarico, riscaldamento aerodinamico in supersonico.
- **Firma visiva**: luna, nubi, crepuscolo, luci di bordo, bengala.
- **Scie di condensazione**: criterio di Schmidt-Appleman nella versione di Schumann, con temperatura e umidità alla
  quota (dossier 07). A Fulda in gennaio, a 9000 m, la scia si forma anche in aria secca e resta se l'umidità supera il
  61%; in luglio non si forma sotto i 10 700 m circa. Una scia si vede da 80 km, l'aereo da pochi chilometri.
- **Scoperta visiva**: modello di ricerca del Lincoln Laboratory con costanti misurate per piloti allertati e no; di
  notte la soglia di contrasto sale con la luce. Un caccia di fronte si vede a circa 3 km di giorno, circa 1 km con la
  luna piena.
- **Acustica**: il passaggio a bassa quota si sente dagli osservatori a terra.
- **Reti di difesa**: radar di scoperta → centro di filtraggio → comando di settore → SAM e caccia. Colpire i nodi la
  degrada in modo emergente.

## 7. Sensori di bordo e cockpit

### 7.1 Sensori (dossier 02)
Sull'immagine termica l'URSS era indietro di circa 8–10 anni: il Khod, ordinato nel 1984, si vide solo nel 1993. La
dotazione proposta per il Prizrak:
- **torretta TV e laser ventrale, dietro le baie**, derivata da Kaira-24 (Su-24M) e Shkval, con un canale a bassa
  luminosità sul modello del Merkuriy; concept completo in `docs/02_concept_torretta_ottica.md`;
- **termico in dotazione da subito**, anacronismo dichiarato: apparato sperimentale sul modello del Khod, grezzo, con
  raffreddamento di 5 minuti, riserva limitata per missione, limite d'uso continuo, guasti e danni da combattimento;
- **IRST** sul modello OLS-27 e **casco Shchel-3UM** per il tiro fuori asse;
- **radar in banda X** ad antenna piana sul modello dell'N010 (in volo dal 1987), con modi a settore e potenza ridotta
  ma senza LPI, più un **radar d'inseguimento del terreno** sul modello del Relyef;
- **guerra elettronica**: SPO-15LM, localizzatore interno sul modello Fantasmagoriya, ripetitore d'inganno sul modello
  Gardeniya (spento di base), avvisatore di lancio IR, cartucce da 26 mm;
- **navigazione**: inerziale, Doppler e RSBN, ricezione dei dati di guida da terra.

Conseguenze di gioco: la fase lunare, i bengala e l'ora contano. La resa termica è fisica: ogni materiale ha una
temperatura (Sole, motori, mezzi mossi da poco, raffreddamento notturno), con crossover termico all'alba e al
tramonto, attenuazione di umidità e pioggia, polarità, guadagno, campo largo e stretto.

### 7.2 Designazione laser
Nubi, foschia e **fumo delle esplosioni precedenti** bloccano il raggio. Il filmato del sensore diventa la prova dei
danni al debriefing.

### 7.3 Cockpit sovietico
- Unità metriche (km/h, metri, kg), pannelli turchesi.
- Orizzonte artificiale con la convenzione sovietica (verificata): il beccheggio si legge su un nastro che sale e scende,
  per il rollio ruota la sagoma dell'aereo e non l'orizzonte, la scala del rollio è in basso.
- HUD a CRT, 2 MFD monocromatici di fine anni '80, a pulsantiera, interattivi e profondi.
- Avvisatore vocale con voce femminile, in italiano. Il soprannome «Rita» è dell'RI-65; MiG-29 e Su-27 usavano invece
  il sistema «Almaz». Per il Prizrak si sceglie un sistema dell'epoca sul modello di questi due.

## 8. Armi (dossier 03)

- **Guidate**: KAB-500L e KAB-1500L laser, KAB-500Kr TV (aggancio prima del lancio, solo di giorno), Kh-25ML (1981),
  Kh-29L e Kh-29T (1980).
- **Antiradar**: Kh-58 (memoria di 15 s se il radar si spegne), Kh-25MP, Kh-31P solo dal 1988 e rara.
- **Antipista e caduta libera**: BetAB-500 e BetAB-500ShP, RBK-250 e RBK-500, FAB, bombe frenate, ODAB, KMGU.
- **Aria-aria**: R-60M, R-73 (1984), R-27R e R-27T (§8.1).
- **Escluse per data**: Kh-31A, Kh-58U, Kh-59M, R-27ER e R-27ET (in servizio sovietico dal 1990), R-73M e successive.
  Esclusa anche la Kh-59: chiede due persone d'equipaggio dedicate e il suo collegamento col missile emette per tutto
  il volo.
- **Configurazioni per missione tipo** nel dossier 03 §8.3: attacco di precisione, soppressione delle difese,
  antipista, caccia contro AWACS, scorta, antinave.
- **Accoppiamento arma–bersaglio**: hangar rinforzati che chiedono il penetratore, ponti colpiti sulla campata giusta,
  depositi con esplosioni secondarie e incendi.
- **Armamento a terra** con scelta ampia: peso, resistenza, baricentro, carburante, RCS, con conseguenze in volo.
- **Catalogo** (scelte del 5/11/2026): il lotto largo del dossier 21 §10.1, solo in baia. Ogni arma è disponibile solo dalla sua
  data di servizio, anche per il prototipo: fino ad aprile 1984 il Prizrak non ha il cannone, e R-73, R-27 e KAB-500Kr arrivano
  anch'essi nel 1984.

### 8.1 Capacità da caccia
Il Prizrak è anche un caccia, non solo un attaccante con missili di autodifesa:
- **missili**: R-60M e R-73 a guida IR, R-27R a guida radar semiattiva e R-27T a guida IR, tutti in baia;
- **radar con modi aria-aria**, coi limiti del §5.3: la guida semiattiva obbliga a illuminare il bersaglio fino
  all'impatto, e illuminare si sente;
- **sensore IR passivo** sul modello dell'OLS-27 del Su-27 (circa 50 km in coda e 15 km di fronte, valori di
  specifica): scoperta e tiro senza emettere;
- **missioni**: abbattere orbite AWACS, aerei rifornitori, ricognitori e aerei da guerra elettronica (RC-135, EC-130H,
  TR-1), intercettazioni, scorta;
- **combattimento** con la stessa simmetria: i caccia NATO usano gli stessi modelli di radar, IR e firme.

## 9. Volo, danni, ambiente

- **Volo a 6 gradi di libertà** (dossier 09): corpo rigido con quaternioni, 4 sotto-passi RK4 da 1/120 s per ogni
  passo da 1/30 s, carrello a 1/240 s, posizioni a 64 bit; aerodinamica a somma di contributi partendo dalle tabelle
  pubbliche dell'F-16 (NASA TP-1538) e tarata con metodi semi-empirici; motore sulle tabelle normalizzate di JSBSim
  riscalate sull'AL-31F; turbolenza di Dryden, effetto suolo. Determinismo: niente ottimizzazioni matematiche
  aggressive, turbolenza dal generatore casuale della missione.
- **Simmetria anche nel volo**: gli aerei lontani usano un modello ridotto generato automaticamente dal modello
  completo, con regole che non danno vantaggi all'IA. Collaudo automatico sui casi di verifica NASA e sulle tabelle
  di prestazioni.
- **Danni a componenti** per tutti i mezzi; sul nostro aereo: comandi, idraulica, sensori, perdite di carburante, RCS.
- **Danni ambientali**: crateri, edifici, ponti, incendi che si propagano, fumo che oscura.
- **Meteo dinamico**: strati di nubi, vento (sposta le bombe), pioggia, foschia, temperatura e umidità per quota.
  Climatologia dai dati ERA5 e dai radiosondaggi degli anni '80 per i punti dei teatri; generatore deterministico di
  regimi ripreso da 688, con profilo verticale, ghiaccio, turbolenza e una previsione nel briefing con l'errore tipico
  dell'epoca (dossier 07).
- **Termico**: bilancio energetico della superficie per classe di materiale (modello nostro, da validare). In luglio a
  50°N, cielo sereno, corazza e prato si eguagliano verso le 06:20 solari e il contrasto resta sotto 1 K per circa
  mezz'ora; col cielo coperto l'escursione del giorno scende da 48 a 14 K.
- **Giorno, notte e Luna** con l'astronomia reale (come in 688).

## 10. Missioni, carriera, campagna

### 10.1 Livelli di tensione
- **Guerra fredda**: ricognizioni segrete e negabili sopra esercitazioni NATO (REFORGER) o nuovi schieramenti,
  raccolta ELINT. Farsi vedere è un fallimento politico. Spunti da incidenti reali, senza ricostruirli (dossier 05):
  l'allerta della 4ª armata aerea durante Able Archer 83, la collisione Su-27/P-3 del 1987, il volo di Rust, il MiG-23
  senza pilota del 1989.
- **Guerra limitata**: attacchi mirati con regole d'ingaggio strette.
- **Guerra convenzionale**: la prima ora dell'operazione aerea di fronte.

### 10.2 Briefing e piano di volo
- Pacchetto informativo: foto da ricognizione, ordine di battaglia delle minacce (anche vecchio o sbagliato), meteo,
  Luna, regole d'ingaggio, tempo sul bersaglio, rifornimento in volo.
- **Fascicolo del bersaglio**: carta, materiale di riferimento (satellite, foto aerea, SOXMIS, agente) con fonte, data
  e qualità, schema, sagome, criteri d'identificazione. Il riferimento è il mondo simulato com'era alla sua data, e può
  essere sbagliato (`docs/05_concept_ricognizione.md` §5).
- **Pianificatore consapevole della RCS**: rischio di scoperta lungo la rotta secondo l'aspetto presentato a ogni
  radar noto, finestre di emissione, quote da evitare per le scie.
- Briefing battuti a macchina, timbro «СОВЕРШЕННО СЕКРЕТНО» reso con i caratteri ispirati.

### 10.3 Debriefing e statistiche
- Precisione dei lanci, tempo di esposizione per minaccia, cronologia delle scoperte, carico G, carburante, emissioni.
- Per la ricognizione, il **tavolo luminoso**: si marcano i fotogrammi e il valore dell'informazione dipende da
  copertura, qualità, giustezza, tempestività e dal non essere stati visti (`docs/05_concept_ricognizione.md` §7–8).
- Analisi della missione col piano di volo previsto e quello volato.
- Statistiche personali e globali cumulative, come in 688.

### 10.4 Replay
Simulazione deterministica a passo fisso: si registrano il **codice partita** e gli ingressi, e si rigioca tutto
identico.
- **Vista**: camera libera, camere sui mezzi, vista dal cockpit con gli strumenti, vista divina con i fasci dei radar
  che ruotano, le bolle di scoperta e i lobi della nostra RCS.
- **Tempo**: linea temporale degli eventi principali (scoperte, agganci, lanci, sganci, impatti, guasti), salti agli
  eventi, rallentatore e avanti veloce, segnalibri.
- **Riprendere da un istante**: dal replay si può rientrare in volo in qualunque momento e giocare da lì, come
  addestramento.
- **Scambio**: un replay è un file piccolo (intestazione, codice partita, ingressi) e si può dare a un altro
  giocatore, che lo rivede uguale se ha la stessa versione dei dati.
- **Statistiche** e debriefing nascono dalla stessa traccia del replay.

### 10.5 Regole d'ingaggio
Identificazione positiva, danni collaterali (siti protetti, civili, voli di linea neutrali), autorità al rilascio,
criteri di abbandono, conseguenze sulla carriera.

### 10.6 Carriera
- **Gradi VVS**: da tenente a general-major dell'aviazione.
- **Classi di pilota militare**: 3ª, 2ª, 1ª, poi pilota-cecchino; sbloccano missioni notturne e in maltempo come
  nella realtà.
- **Ordini e medaglie veri**: Stella Rossa, «Per il servizio alla Patria nelle Forze armate» (tre classi), Bandiera
  Rossa, Lenin, Eroe dell'Unione Sovietica.
- **Achievement** a tema, molti e vari (esempio: missione senza mai essere tracciati).
- **Ciclo di reparto sovietico** (dossier 05): il «volo a piedi» (пеший по-лётному) prima della missione, l'analisi dei
  voli (разбор полётов) dopo, con voto da 2 a 5. Il pilota-cecchino richiede una media di 4,96.
- **Gradi limitati dall'incarico** (capo coppia, comandante di squadriglia, di reggimento) e **decorazioni rare** come
  nella realtà: l'ordine «Per il servizio alla Patria» di I classe fu conferito solo 13 volte.
- Le ore richieste per ogni classe vengono da norme russe successive: per gli anni '80 sono da ricostruire.

### 10.7 Campagna dinamica (fase successiva)
Bersagli che restano distrutti, riparazioni in giorni, allerta nemica che cresce con l'attività, risorse limitate.

### 10.8 Editor di missione, seme e scambio
Impostazione di 688 Enhanced, adattata all'aria.

- **Editor avanzato**, a strati sulla carta del teatro:
  - teatro, data, ora, meteo e Luna (o meteo climatologico estratto a caso dalla stagione);
  - forze NATO: radar, SAM, caccia in allerta e in pattuglia, orbite AWACS, ciascuno con stato d'allerta, dottrina,
    emissioni e dati veri o sbagliati nell'intelligence;
  - forze sovietiche: le altre ondate dell'operazione aerea, i disturbatori, la guida da terra;
  - obiettivi, regole d'ingaggio, condizioni di vittoria e di sconfitta, trigger ed eventi in Lua isolato;
  - il briefing (testo, foto, carta) e il carico consigliato;
  - verifica automatica (bersagli raggiungibili, carburante, coerenza delle date di armi e sistemi) e prova in volo
    dall'editor.
- **Missioni rapide da un seme**: teatro, tipo di missione, livello di tensione, forze, allerta, meteo, difficoltà.
  Stesso seme e stessi parametri danno la stessa missione: basta scambiarsi un breve **codice missione**. Ogni
  missione generata si apre nell'editor.
- **Codice partita** per ogni missione, anche fatta a mano: impronta del file della missione, seme e opzioni. La
  partita si ricomincia identica, e il replay si basa su quel codice.
- **Esportazione e importazione**: un solo file per missione (dati, script, briefing, foto, anteprima), con versione
  del formato, controllo d'integrità e verifica delle dipendenze (teatro, versione dei dati, data compatibile con
  armi e sistemi). Gli script importati girano isolati, senza accesso a file, rete o sistema.
- **Libreria di missioni pronte**, ispirate a fatti e scenari della Guerra fredda, da giocare o da modificare.

## 11. Teatri

- **Europa centrale**: Germania Ovest, varco di Fulda, Reno.
- **Fianco nord e Baltico**: Norvegia, Kola, Danimarca, Baltico.
- **Fianco sud e Iran**: Turchia, Mar Nero, Iran e Golfo (scenario di invasione sovietica dell'Iran).

Esclusi l'Estremo Oriente, il confine cinese e l'Afghanistan.

Riquadri proposti nel dossier 08: Europa centrale circa 400 × 415 km; nord in due riquadri (Nordkalotten, Stretti
danesi); sud in due-cinque riquadri (Anatolia orientale, Stretti turchi, Azerbaigian iraniano, Khuzestan e Kharg,
Hormuz). Ogni teatro ha un catalogo di bersagli con coordinate. Sul fianco nord la rotta diretta dal Kola alla Norvegia
passa sopra Finlandia e Svezia neutrali: è una questione di regole d'ingaggio, da usare nelle missioni.

**Dati geografici** (dossier 08):
- rilievo Copernicus GLO-30 (per l'Iran nord-occidentale e Kars la release 2023_1); mare con EMODnet, ETOPO e GEBCO
  come in 688;
- copertura del suolo CORINE 1990 dove c'è, altrimenti GLC_FCS30D 1985–1990; acque JRC dal 1984, edificato GHSL al
  1985;
- strade e ferrovie da OpenStreetMap, filtrate e corrette con le date d'apertura delle grandi opere (nel 1986 la A66
  non arrivava a Fulda, l'alta velocità Hannover–Würzburg era un cantiere);
- esclusi dal prodotto per licenza FABDEM, ESA CCI e GRanD; le carte sovietiche d'epoca, di licenza incerta, servono
  solo come riferimento di stile;
- proiezione azimutale equidistante come in 688, celle da 30 m nella vertical slice e da 60 m nei teatri, circa
  16 classi di copertura in palette, 30–100 MB compressi per teatro.

## 12. Lingua e caratteri

- **Tutti i testi in tabelle di traduzione** dal primo giorno: niente stringhe nel codice. L'inglese sarà una
  traduzione aggiunta a progetto finito.
- **Caratteri ispirati al cirillico con giudizio**: il falso cirillico marcato (Я per R, И per N) solo per titoli,
  timbri, targhette e copertine. Per strumenti ed etichette, le forme della **norma GOST 2.304** (carattere da disegno
  tecnico sovietico, che ha anche l'alfabeto latino): italiano leggibile, aspetto di fabbrica sovietica.
- **Font bitmap disegnati da noi**: GOST per gli strumenti, stampino per timbri e casse, macchina da scrivere per i
  briefing, fosforo CRT per i display. Con accenti italiani.
- **Voci in italiano**, compresi l'avvisatore di bordo e il controllo da terra. Le intercettazioni NATO in italiano ma
  con un filtro radio riconoscibile.
- **Simbologia**: segni convenzionali sovietici per le nostre forze, simbologia NATO per quanto intercettato.
- **Carte** nello stile delle topografiche dello Stato Maggiore sovietico.

## 13. Grafica

- **Tetto estetico**: l'SVGA del 1993–95, a 640×480 con 256 colori indicizzati, come in 688.
- **Rasterizzatore software nostro**: poligoni piatti o Gouraud, texture leggere, z-buffer, nebbia e luce con colormap di
  palette. Notte, TV a bassa luminosità, termico, lampi ed esplosioni come trasformazioni di palette.
- **Fluidità moderna**: fisica a passo fisso, resa interpolata a frame rate pieno. Strumenti, torrette, antenne
  rotanti, particelle, fumo, detriti, paracadute senza scatti.
- **Sprite e modelli nostri** in stile SVGA per tutti i mezzi, con metodo simile al kit navi di 688 (modelli misurati
  su fonti a licenza libera).
- **Riferimenti** (dossier 10): il più vicino al nostro tetto è *Su-27 Flanker* (1995, 640×480, cockpit russo); le
  tecniche vengono da *Strike Commander* ed *EF2000*; il rilievo vero, già in *Falcon 3.0*, è ciò che i giocatori
  ricordano di più. Da evitare ciò che è invecchiato male: frame rate basso e texture che si deformano.
- **Resa**: palette a rampe; tre famiglie di colormap (luce a 32 livelli, nebbia legata all'ora e al meteo, filtri dei
  sensori); Gouraud con dithering Bayer fisso sullo schermo; texture prospettiche senza filtri; terreno a 4–5 livelli
  di dettaglio; effetti a palette per tutto lo schermo (lampi, redout) e rimappature locali per TV e termico.
- **Guida di stile**: mappa delle 256 voci della palette a blocchi, con la scena nella disposizione «12» (sei rampe del
  terreno da 12 gradini, cemento e sei rampe di vernici per le mimetiche; adottata il 30/10/2026); sei famiglie di font (GOST tecnico, fosforo CRT,
  macchina da scrivere, stampino, falso cirillico, topografico). La GOST 2.304 col tratto di un pixel cade esatta su
  una griglia alta 10 px; il font libero OpenGost serve solo come riferimento di forme. Falso cirillico con al massimo
  due sostituzioni per parola, mai su dati e numeri. Pannelli blu-grigio della scuola Sukhoi, turchese sui pannelli
  più vecchi. Nelle carte le nostre forze in rosso e la NATO in blu, il rovescio della convenzione occidentale.
- **Cockpit monoposto**: vista di 640×300 sopra un pannello di 4 colonne da 160 px. Restano sempre visibili l'SPO-15,
  il pannello d'avviso «Ekran» e un **indicatore di firma**, erede dell'indicatore di F-19; gli MFD lavorano a pagine.
  Sei viste.
- **Tavole di prova**, nell'ordine: palette e colormap, font, cockpit di giorno, cockpit di notte, terreno di Fulda in
  tre rese, sensori, briefing, simboli, effetti, fluidità, debriefing.

## 14. Audio

- **Musica** in sintesi FM OPL (ymfm, come in 688).
- **Effetti** in qualità Sound Blaster 16: turbina sintetizzata da giri e carico, vento da velocità e angolo d'attacco,
  attuatori di baie e carrello, toni dell'avvisatore, Doppler, attenuazione del cockpit, distanza.

## 15. Architettura tecnica *(proposta)*

- C++20 + SDL3, CMake, come in 688.
- **Nucleo deterministico** a passo fisso senza grafica né SDL; grafica su tela indicizzata; missioni in Lua 5.4 isolato.
- **Riuso da 688 per copia**, non per libreria condivisa all'inizio: orologio a passo fisso, generatore casuale, Sole e
  Luna, sandbox Lua, tela e palette, font, statistiche, replay, editor. I due progetti restano indipendenti.
- Dati in formati documentati, generati da script di pipeline.

## 16. Fasi

1. **Dossier di ricerca** (indice in `docs/ricerca/README.md`):
   - progetti stealth sovietici, materiali e scheda del Prizrak: **fatto** (01);
   - sensori e avionica sovietici: **fatto** (02);
   - armi aeree sovietiche: **fatto** (03);
   - radar e difesa aerea NATO: **fatto** (04);
   - dottrina VVS e operazione aerea, gradi, classi e decorazioni: **fatto** (05);
   - modelli fisici di radar, IR e guerra elettronica: **fatto** (06);
   - meteo, scie e termico: **fatto** (07);
   - teatri, terreno e bersagli: **fatto** (08);
   - aerodinamica e modello di volo, scheda monoposto: **fatto** (09);
   - grafica e interfaccia d'epoca, guida di stile: **fatto** (10);
   - catalogo di mezzi, armi, bersagli, strutture, civili e neutrali, effetti e danni, manovre d'impiego: **fatto**
     (11–17, sintesi in `docs/04_catalogo_mezzi_e_armi.md` §7);
   - ricognizione e completamento del mondo: **fatto** (18, 19; concept in `docs/05_concept_ricognizione.md`);
   - possibili in seguito: audio reale, achievement.
2. **Studio degli originali** in DOSBox e sui manuali: scheda di cosa conservare come sensazione. Rimandato: il
   committente procura gli eseguibili completi.
2b. **Tavole di prova** della guida di stile (dossier 10 §7.6): fatte tutte le 11 (palette e colormap, caratteri,
   cockpit di giorno e di notte, terreno reale della Rhön, sensori, briefing con la carta dal rilievo vero, simboli,
   effetti, fluidità con GIF animata, debriefing), vedi `docs/01_tavole_di_prova.md`.
2c. **Concept della torretta ottica e laser** con le pagine dell'MFD e la sequenza d'attacco
   (`docs/02_concept_torretta_ottica.md`, tavole in `tavole/concept/`) e **telaio strutturale del cockpit** in un file
   dati unico (`docs/03_telaio_cockpit.md`, `data/cockpit/prizrak.toml`, tavole in `tavole/telaio/`), con le viste
   F7 (pannello completo), F8 e F9 (console) disegnate in `tavole/cockpit/`.
2d. **Motore, nodo 1** (3/11/2026, `engine/README.md`): C++20, SDL3, CMake senza nulla d'installato; nucleo a passo
   fisso con interpolazione, tela 640×480 con palette, colormap e caratteri della guida di stile, ingressi
   (tastiere, tastierino, mouse, gamepad, joystick), brandeggio e meccanica della torretta, banco di prova e 16 prove.
2e. **Motore, nodo 2** (3/11/2026): file dei comandi (`data/comandi/comandi.toml`: tasti per posizione, tastiere
   dedicate, assi e pulsanti di joystick e gamepad, regolazioni del brandeggio); terreno della slice
   (`tools/terreno/`, `data/terreno/fulda/`: Copernicus GLO-90 e CORINE 1990 su griglia da 90 m); resa 3D software
   del terreno con luce, foschia e retino della tavola 5, dettaglio per distanza e fasce parallele (circa 13 ms per
   fotogramma); volo di prova in virata sul terreno vero con la torretta in ambra; 23 prove.
2f. **Motore, nodo 3** (3/11/2026): il Prizrak in volo. Modello a 6 gradi di libertà del dossier 09 (quaternione,
   RK4 a 1/120 s, ISA, aerodinamica a somma di contributi, due motori con postbruciatore e consumi); fly-by-wire
   SDU-6S a comando di g con limitatori di α (24°) e di g (+7/−2,5), rollio a comando di velocità, smorzatore;
   autopilota SAU-6S (ritorno all'orizzonte, quota); dati in `data/aerei/prizrak/` (aerodinamica tarata da una
   sottosessione con `tools/volo/prestazioni.py`); comandi di volo da tastiera, joystick e gamepad; HUD; torretta
   stabilizzata sul terreno; schianto; 34 prove. Manuale, capitolo 3.
2g. **Motore, nodo 4** (3/11/2026): il nemico che vede.
   - Radar del dossier 06: calibrazione, Swerling 1, orizzonte 4/3 e terreno, notch Doppler, M su N, estrazioni a
     contatore.
   - Firma del Prizrak per banda e aspetto, con le configurazioni.
   - TPS-43E e batteria I-HAWK PIP II con i loro modelli 3D sul terreno di Fulda, e la catena d'ingaggio fino a
     «pronta al lancio».
   - SPO-15 «Beryoza»; torretta che esce e rientra; carta di controllo con le bolle di scoperta.
   - 41 prove. Dati da due sottosessioni (`tools/radar/`, `tools/modelli/`). Manuale, capitolo 6.
2h. **Motore, nodo 5** (3/11/2026): le armi e il cockpit.
   - Ordigni a punto materiale (`nucleo/armi.*`): resistenza per Mach, spinta a fasi, navigazione proporzionale con
     limite di g e cono del cercatore, spoletta di prossimità e d'impatto; dati in `data/armi/` e vulnerabilità in
     `data/danni/`, controllati da `tools/armi/traiettorie.py` (47 prove sui dossier 04, 16 e 17); il motore rifà gli
     stessi numeri (KAB in cabrata a 20°: 4,57 km in 20,5 s; MIM-23B a 40 km in 58 s, Mach 2,6).
   - La batteria I-HAWK lancia i MIM-23B dalla sezione dell'HPI che illumina; guidati finché l'HPI illumina; esito sul
     Prizrak dalle tabelle: abbattuto, o danno sull'Ekran.
   - Il Prizrak: baie (firma ×10–50), laser della torretta (40 s accesi, 60 s di raffreddamento), due KAB-500L guidate
     sulla macchia, indice di sgancio nell'HUD; danni al sito per ruolo (HPI distrutto non illumina, radar distrutto
     si spegne, relitti); esplosioni, fumo e scie nella rampa del fuoco.
   - Il cockpit del telaio collegato al volo: F1 frontale, F2 alta, F3 carta, F6 sensore, F7 pannello completo, F8 e F9
     console, banco su F11; strumenti dal modello di volo, HUD collimato, MFD con la carta e la torretta, SPO-15 e firma
     come nella tavola 3. Torretta stabilizzata con l'anticipo del servo, anche guardando dietro.
   - 56 prove. Dati delle armi e cockpit da sottosessioni. Manuale: capitoli 2, 3, 6, 7, 8 e il nuovo 9 «Le armi»,
     appendice A dei tasti; il fascicolo della ricognizione passa da `B` a `F`.
   - Prossimo nodo (proposta): la missione «Porta aperta» giocabile dall'inizio alla fine (briefing e debriefing
     minimi, obiettivi, esito), vista esterna, ingrandimento delle zone del cockpit; poi il replay con le bolle di
     scoperta.
2i. **Motore, nodo 6** (3/11/2026): la prima missione.
   - «Porta aperta» (`data/missioni/porta_aperta.toml`, dossier 08 §4.9): briefing sul tavolo come la tavola 7 (ordine
     battuto a macchina col timbro, carta di lavoro dal terreno vero con rotta e minacce a matita, foto di ricognizione
     resa dal motore), volo con la rotta su HUD, CART e carta, fine per rientro, abbattimento, schianto o interruzione,
     debriefing come la tavola 11 (rotta prevista e volata, scoperte, cronologia, esposizione per radar, precisione,
     carburante, esito, voto da 5 a 1, ultima immagine del registratore).
   - Vista esterna (F5) col modello del Prizrak fatto da una sottosessione (`tools/modelli/velivolo.py`): baie, torretta
     ed elevoni nella loro posizione; KAB-500L e MIM-23B in volo; tre inquadrature.
   - Torretta: elevazione come asse esterno e azimut ±35° nel suo piano (concept 02 §2).
   - Un pilota di prova per istantanee e prove; la missione intera finisce «parziale»: un HPI distrutto a 1 m, rientro.
   - Trovato un limite di progetto: la sequenza del concept 02 §5 (virata di 150° e laser in coda da bassi) va oltre i
     −160° del brandeggio, e il sorvolo del bersaglio supera i 15°/s del servo. Da decidere: limiti della torretta o
     tattica.
   - 60 prove. Manuale: nuovo capitolo 12 «Missioni», capitoli 2, 7, 9 e appendice A aggiornati.
   - Prossimo nodo (proposta): ingrandimento delle zone del cockpit e pagine degli MFD coi tasti; poi il replay con le
     bolle di scoperta e la decisione sui limiti della torretta.
2j. **Motore, nodo 7** (3/11/2026): le mani sul cockpit.
   - Pagine degli MFD: a destra TV, ARMA, LASER, REG; a sinistra CART, NAV, PIAN, RCS, coi dati veri del simulatore.
   - Tasti col mouse e con la tastiera sull'MFD attivo; etichette con lo stato, tenui quelli che non fanno ancora niente.
   - Ingrandimento di ogni zona prevista dal telaio: 2× a pixel raddoppiati, pieno schermo per gli MFD, Esc per tornare.
   - Sistemi nuovi dietro i tasti: AUTO del laser a T−12 s, tempo all'impatto, nastro coi segni, ore di passaggio dei punti,
     cono della linea di mira e scala sulla carta.
   - 71 prove, compresi gli eventi veri di SDL senza schermo. Manuale: capitoli 2, 6, 7, 9, 12, appendice A.
   - Versione 0.7.0.

   k. **Replay** (nodo 8, versione 0.8.0, 4/11/2026; da qui ogni nodo ha una versione 0.NODO.CORREZIONE, 1.0.0 alla slice completa):
   - Nastro dei comandi finali, un file `.prz` piccolo con le impronte ogni 10 s, verifica all'apertura; si rigioca tutto, gli stati non si salvano.
   - Vista divina: fasci che girano, bolle di scoperta con la fisica del radar (lobi, notch, terreno), lobi della firma, probabilità cumulata per radar.
   - Linea temporale con eventi e strisce dei radar, salti, velocità da ¼ a 16, cockpit e vista esterna nel replay, ripresa del volo da un istante.
   - 86 prove. Manuale: capitolo 15 nuovo, capitoli 6, 7, 12, appendice A, glossario.
   - Versione 0.8.1: la bolla rispetta i limiti di elevazione del radar, sopra e sotto di lui.
   - Versioni 0.8.2–0.8.4, dalla prima prova a mano (4/11/2026): rotella e tocco del destro per ingrandire, mira che segue il mouse, torretta che esce guardando avanti, aiuti sui tasti degli MFD, appendice A completa.
   - Richieste dell'utente del 4/11/2026, da fare: **waypoint propri** nel briefing e in volo, da una pagina dell'MFD che mostra il tragitto previsto e lo cambia; **punto di circuitazione** come l'AC-130, girando a quota costante attorno a un punto designato; **tutti i tasti degli MFD operativi**, anche senza ingrandire; **pagina di stato del mezzo** con il rapporto danni, lo spegnimento di un motore in avaria o in fiamme e quanto la rende più profonda.

   l. **Computer di bordo** (nodo 9, versione 0.9.0, 4/11/2026):
   - Piano di volo che si cambia nel briefing, sulla carta di lavoro, e in volo, dalla pagina PIAN e dalla carta F3; sul nastro anche il piano del briefing.
   - Circuitazione attorno a un punto, modo dell'autopilota; pagina NAV col cerchio.
   - 101 prove. Manuale: capitoli 3 §3.4.1, 12 §12.3.1 e §12.4, 2, appendice A.
   - **Scelta del 4/11/2026:** i limiti della torretta restano quelli reali della Kaira (±35°, 0…−160°). In circuitazione il punto, a circa 70° di lato, resta fuori; dopo lo sgancio si sale verso il bersaglio invece di virare. A riposo la torretta guarda avanti e 20° in basso (scelta di gioco, non un dato storico).

   m. **Stato del mezzo e danni** (nodo 10, versione 0.10.0, 4/11/2026):
   - Due motori veri, spegnimento, riaccensione, spinta asimmetrica. Danni per sistema: fuoco ed estintori, idraulica, serbatoi forati e isolati, firma, torretta, baia. Pagina STAT, strumenti veri sul pannello. Carta del teatro sotto la pagina PIAN.
   - Zoom e pan della carta PIAN. Il pieno schermo degli MFD non è più una vista: F3 e F6 si raggiungono solo coi loro tasti.
   - 113 prove. Manuale: capitolo 3 §3.6.1, 2, 7, 12, appendice A.
   - Richieste dell'utente del 4/11/2026, da fare: **HUD più ricco e informativo**, col riquadro dell'obiettivo designato; **carta del briefing** ripensata (sopra); **il mondo a terra**: mezzi civili e militari con schede tecniche, dottrine e comportamenti, infrastrutture, traffico civile, con l'errore di identificazione e il danno collaterale come rischi veri (dossier 11–15, 19; catalogo 04; visione §10.5).

   n. **La pagina SAU** (nodo 11, versione 0.11.0, 4/11/2026):
   - Modo ROTTA, che segue i punti del piano; quota impostabile; i modi raccolti in una pagina dell'MFD sinistro. I pulsanti degli MFD tornano lisci: la funzione sta nella legenda sullo schermo, come sui veri MFD.
   - 117 prove. Manuale: capitolo 3 §3.4.1, 2, 12, appendice A.
   - Richieste dell'utente del 4/11/2026, da fare: **uso diretto di ogni sezione del cockpit**, pannelli, pulsanti e interruttori, anche sulle console; **guardarsi attorno** a sinistra e a destra della cabina, sopra la strumentazione: con **viste fisse laterali**, non con lo sguardo libero, che l'utente ha scartato perché toglie sapore MS-DOS alla simulazione; **calotta della cabina sagomata** sulle forme e sulle linee del disegno del progetto (dossier 01 §7, `tavole/modelli/prizrak.png`), mentre oggi l'arco e i due montanti sono generici.
   - Prossimi nodi allora proposti: 12 l'HUD; 13 la carta del briefing; 14 il centro di controllo coi suoi ritardi, che chiude la slice; poi il mondo a terra a lotti, il primo con strade, traffico, un paese, una colonna, identificazione e danni collaterali. L'inseguimento del terreno col radar di bordo, che si fa sentire.
   - Richiesta dell'utente del 4/11/2026, da fare: **ripensare la carta del briefing**, oggi confusa: zoom e pan, annotazioni che restano in volo con le note presenti, modifica del piano, simbologia tattica in stile NATO/URSS, più dettagliata e leggibile.
   o. **L'HUD** (nodo 12, versione 0.12.0, 4/11/2026):
   - Modi NAV e ATT; quadrato sull'obiettivo o freccia verso la linea di mira; riquadro con distanza, tempo al sorvolo, angoli e stato della torretta; nastri di velocità e quota come nella tavola 3; conto alla rovescia dello sgancio, con lo scarto di lato che prima non contava; ritardo sul piano; stato di SAU, baie, laser e aggancio radar.
   - 125 prove. Manuale: capitolo 3 §3.5, 7 §7.5, 9 §9.5.
   - Prossimi nodi allora proposti: 13 la calotta sagomata, le viste fisse laterali e i primi comandi del cockpit cliccabili; 14 la carta del briefing; 15 il centro di controllo coi suoi ritardi, che chiude la slice; poi il mondo a terra a lotti, il primo con strade, traffico, un paese, una colonna, schede, identificazione TV, regole d'ingaggio e danni collaterali.

   p. **Calotta, viste laterali, comandi** (nodo 13, versione 0.13.0, 4/11/2026):
   - La calotta è il tettuccio del modello visto dall'occhio del pilota, senza montanti trasversali. Viste fisse a sinistra e a destra (`[`, `]`); niente sguardo libero, che l'utente ha scartato perché toglie sapore MS-DOS. Le viste di sola strumentazione restano.
   - I primi comandi dei pannelli rispondono al clic, con una levetta dell'armamento vera. Il SAU raggiunge ogni punto entro il raggio della missione, invece di saltare quelli troppo stretti.
   - 131 prove. Manuale: capitolo 2 §2.8 e §2.9, 3 §3.4.1, appendice A.
   - Da rivedere: la finestra di SGANCIO (±250 m), troppo prudente in quota e ottimista in basso in volo livellato (capitolo 9, §9.5).
   - Prossimi nodi allora proposti: 14 la carta del briefing; 15 il centro di controllo coi suoi ritardi, che chiude la slice; poi il mondo a terra a lotti.
   - Dopo la prova a mano: `F5` gira su tutti i lati dell'aereo (destra, davanti, sinistra, sopra, sotto), l'arma solo se ne vola una.
   q. **La carta del teatro e il limite della zona** (nodo 14, versione 0.14.0, 4/11/2026):
   - La carta `F3` è tutto il teatro, a zoom e spostamento col mouse, senza grigio; a destra il margine del foglio. Anche la carta di lavoro del briefing ha zoom e spostamento.
   - Il mondo non finisce nel vuoto: oltre i dati un piano di campi. La missione si chiude 5 km oltre il bordo dei dati, con l'avviso 10 km prima.
   - Il quadrante sulla palpebra: il prossimo punto e lo scarto sul piano.
   - 140 prove. Manuale: capitolo 2, 6 §6.7, 12 §12.3 e §12.4.1, 15, appendice A, glossario.
   - Da fare ancora della carta del briefing: annotazioni che restano in volo, simboli NATO e sovietici; la carta PIAN è ancora a blocchi.
   r. **La finestra di SGANCIO sulla bomba vera** (nodo 15, versione 0.15.0, 4/11/2026):
   - «SGANCIO» si accende solo dove la bomba arriva davvero, per tempo di caduta, e se la torretta tiene il punto; altrimenti «TORRETTA NON TIENE: CABRA». Via il cerchio di ±250 m. La pagina ARMA mostra la stessa finestra. Col laser in raffreddamento, ±50 m.
   - La guida della KAB ora costa resistenza, e il cerchio tiene conto dell'eiettore. La finezza 2 è una STIMA e la tabella è una misura del motore, 5940 sganci veri: non sono dati storici. I nastri vecchi non sono più fedeli, perché sono cambiati i dati dell'arma.
   - Manuale: capitolo 7 §7.5, capitolo 9 §9.4 e §9.5.
   - Il pilota di prova sgancia al consenso dell'HUD. Da correggere: a manetta piena, in cabrata, il consenso dura 0,35 s, troppo poco per chi vola a mano, perché il calcolo della torretta suppone il volo diritto.
   - Correzione 0.15.1: il suolo oltre il bordo è lo stesso per chi guarda e per chi si schianta; il SAU non porta oltre il limite della zona, e se un punto non si prende lo dice; lo sgancio automatico richiude le baie; sotto gli 800 km/h al suolo la finestra si stringe con la velocità. 
   - Correzione 0.15.2: montanti della calotta e vetro tinto.
   s. **Consenso per simulazione, ippodromo, tenuta sul suolo, pagina danni** (nodo 16, versione 0.16.0):
   - «SGANCIO» viene da una simulazione dello sgancio di adesso, col modello della bomba, invece che da una tabella. Vale lasciando la cloche o salendo; non se dopo lo sgancio si torna livellati.
   - La torretta resta ai ±35° reali. Se il punto esce, si ferma invece di percorrere tutta la corsa. A bassa quota la ricognizione si fa sulla gamba dell'ippodromo: in cerchio il ventre guarda fuori dalla virata.
   - L'autopilota fa anche l'ippodromo su un punto scelto, disegnato sulle carte, e in cerchio e in ippodromo si sceglie la quota di stazionamento.
   - Il SAU segue il suolo col Relyef, regolazione morbida o dura, in rotta, cerchio, ippodromo e quota, con la cabrata automatica; a SAU spento è il direttore sull'HUD (`SUO`). Tiene anche la velocità.
   - L'emissione del Relyef si sente: stazioni e RC-135 lo identificano, la batteria va in allerta e due di loro danno il punto. Turbolenza di Dryden dal vento della missione.
   - La pagina STAT mostra la sagoma dell'aereo con i danni per zona.
   - Manuale: capitolo 3 §3.4.1 e §3.6.1, capitolo 7, capitolo 9 §9.5, appendice A.
   t. **Il teatro 3×3** (nodo 17, versione 0.17.0): il riquadro di partenza resta al centro, identico, con otto uguali attorno. 360 × 367 km, da 48,95 a 52,25° N e da 7,35 a 12,45° E, quote da Copernicus GLO-90 del 2011–2015 e suolo CORINE 1990. Gli otto riquadri nuovi sono ancora vuoti di basi, radar e bersagli: si popolano a lotti, con posizioni storiche o dichiarate stima (richiesta dell'utente del 5/11/2026).
   u. **Il catalogo dei luoghi, primo lotto** (nodo 18, versione 0.18.0): 100 città, 54 aeroporti e 34 centrali del 1986 su tutto il teatro, ognuno con fazione, confidenza e fonte, controllati coi poligoni CORINE del 1990 (`tools/luoghi/`). Sulle carte F3 e del briefing; torri, ciminiere e piste nel mondo, con l'urto; il Relyef vede ciò che sporge.
   v. **Il catalogo dei luoghi, secondo lotto** (nodo 19, versione 0.19.0): 39 basi e reparti, 9 radar e posti d'ascolto, 13 SAM, NATO e sovietici. Sulle carte tutti; nel mondo solo quelli di cui si conosce il posto. Ancora inerti: radar e SAM del catalogo non vedono e non sparano.
   w. **Targeting e HUD** (nodo 20, versione 0.20.0): la lista dei bersagli caricata prima del volo, con l'errore di chi l'ha compilata; la torretta asservita, corretta a vista e agganciata; l'identificazione se la TV ci arriva, coi criteri di Johnson. Niente riconoscimento automatico, che nel 1986 non esisteva. L'HUD è ridisegnato, con una luce vera attorno ai tratti.
   x. **I siti del teatro e la RDT** (nodo 21, versione 0.21.0): più batterie, ognuna con la sua catena; altre quattro I-HAWK e un TPS-43E accendibili missione per missione; la RDT nel catalogo.
   y. **La carta di lavoro** (nodo 22, versione 0.22.0): fondo generalizzato con sfumo, quote, nomi, reticolo in gradi; autostrade, ferrovie e fiumi del 1986 da OpenStreetMap; segni tattici sovietici, legenda e filtri (dossier 20).
   z. **Il targeting vero** (nodo 23, versione 0.23.0): inseguimento d'area e di punto con finestra, righe e contrasto; il nome solo dal punto; foto sull'MFD, punti segnati, comandi e segni sull'HUD; alone rivisto.
   aa. **Le colonne in marcia** (nodo 24, versione 0.24.0): otto colonne e 114 mezzi sulle strade del teatro, statali sulla carta, il punto che insegue un mezzo in moto, danni e fermata. Non sparano ancora.
   ab. **Il centro di controllo** (nodo 25, versione 0.25.0): il centro missili di Lauda, coi suoi ritardi, assegna il bersaglio a una batteria sola; le altre aspettano, salvo l'autodifesa.
   ac. **La scelta della missione** (nodo 26, versione 0.26.0): la scheda degli ordini e quattro missioni nuove sul teatro, col teatro acceso: un altro sito SAM, il radar, una colonna, un punto lontano.
   ad. **Le strutture si rompono** (nodo 27, versione 0.27.0): danni agli edifici e ai ricoveri del catalogo; il centro di Lauda nel mondo, che tace senza antenne; la missione su di lui.
   ae. **Il teatro risponde** (nodo 28, versione 0.28.0): stato del teatro fra le sortite, ora e Sole veri, macchine che restano danneggiate, rete elettrica a grafo, squadre e ricambi, ponti, batterie che si spostano.
   af. **L'avionica come sistema** (nodo 29, versione 0.29.0): generatori, bus, batteria e apparati, con effetti veri e una pagina propria. Carico e cannone sono sospesi: passano dopo, se si potrà riprenderli.
   ag. **FIX, interruttori e lancette** (nodo 30, versione 0.30.0): riallineare l'inerziale su un punto noto, spegnere gli apparati a mano, pitot, presa statica e giroscopio che si rompono.
   ah. **Radio, Doppler e bussola** (nodo 31, versione 0.31.0): RSBN e ARK sui fari nostri, il Doppler che aiuta ed emette, la bussola che si rompe, il Relyef che vuole il radioaltimetro.
   ai. **I fari e le frequenze** (nodo 32, versione 0.32.0): l'elenco dei fari dalle fonti, con le lacune dichiarate, e le radio da sintonizzare.
   aj. **I fari degli altri e il Morse** (nodo 33, versione 0.33.0): radio e radiofari della RFT che in guerra tacciono o mentono; il primo suono del gioco, il Morse in cuffia.
   ak. **La notte** (nodo 34, versione 0.34.0): Sole e Luna veri con l'eclissi del 17 ottobre 1986, cielo, cabina e terreno di notte, luci a terra, luce di scoppi e motori, canale a bassa luminosità, cinque missioni al buio.
   - Richiesta dell'utente del 5/11/2026: **gran parte delle sortite in piena notte**. Modalità notturna di HUD e cockpit coerente con l'epoca, luci urbane e artificiali, effetti di esplosioni e luci di mezzi e sorveglianza, ciclo lunare dinamico; con lo studio dei danni, incendi dinamici.
   - Ordine dei prossimi blocchi, confermato il 5/11/2026: carta e simbologia (nodo 22), targeting vero (contrasto, foto sull'MFD, punti segnati, via HUD), il teatro che vive (mezzi, centro di controllo, batterie vicine, missioni), carico e cannone, avionica e danni, la notte (con la luce dinamica e il canopy), rifinitura; da collocare: il fascicolo del bersaglio sfogliabile nel briefing; alla fine, volo libero e addestramento guidato a fasi con voto e scheda. Altre idee, non ordinate: il volo notturno; mezzi e missioni distribuite sull'area; annotazioni e simboli della carta del briefing, centro di controllo che chiude la slice, schede dei mezzi con le armi, strade e traffico a lotti, schermata del carico, cannone e missioni di azione.
3. **Vertical slice** (set proposto nel dossier 04 §6.4: varco di Fulda, 1986, un TPS-43E con i parametri reali, un
   centro di controllo con i suoi ritardi, una batteria I-HAWK PIP II completa; facoltativi un Gepard e un E-3 fuori
   mappa): il Prizrak, una rete di difesa con HAWK e un radar di scoperta,
   Beryoza, TV e laser con una KAB-500L, briefing e debriefing minimi, replay con le bolle di scoperta. Se questo
   diverte, il resto si costruisce sopra. Riquadro di partenza 50,05–51,15°N, 9,05–10,75°E (circa 122 × 120 km, quote 105–986 m); dal nodo 17 è il centro di un teatro di 360 × 367 km.
   Missioni di prova proposte nel dossier 08: «Occhio della Rhön» (ricognizione negabile in pace), «Porta aperta»
   (batteria I-HAWK con KAB-500L), «Nodo di Kirchheim» (viadotti degli svincoli autostradali), «Cavalleria a terra»
   (elicotteri all'alba), facoltativa «Fumo su Eichhof» (deposito di carburante).
4. **Allargamento**: teatri, armi, carriera, editor, audio, cockpit completo.
5. **Campagna dinamica**.
6. **Inglese** e rifinitura.

## 17. Decisioni prese il 30/10/2026

| Tema | Scelta |
|---|---|
| Nome del gioco e dell'aereo | «Prizrak» (spettro) |
| Aria-aria | Capacità da caccia |
| Teatri | Europa centrale; fianco nord e Baltico; fianco sud e Iran |
| Afghanistan | Escluso |
| Finestra storica | 1983–1989 |
| Risoluzione | 640×480, 256 colori; dal 22/12/2026 l'obiettivo è 960 × 540, 16:9 (docs/09 L8) |
| Codice d'izdeliye | «T-6S» |
| Nome NATO | «Fathom» (nessuna collisione trovata negli elenchi consultati) |
| Equipaggio | Monoposto: il giocatore fa tutto, come nell'F-19 |
| Torretta ottica e laser | Ventrale, dietro le baie (la posizione sotto il muso è stata valutata e scartata) |
| Termico | In dotazione da subito, anacronismo dichiarato, con raffreddamento, riserva, limite d'uso, guasti e danni |
| MFD e zone del cockpit | Ingrandibili a 2× e a pieno schermo |
| Palette | Scena a 12 gradini più sei rampe di vernici per le mimetiche (dossier 14 §10.3) |
| Degrado dei sensori | Realistico come nelle tavole, tarato sui dati; immagine pulita solo come assistenza dichiarata |
| Manuale | Tre volumi in italiano, sempre aggiornato (§19) |
| Missioni | Seme, codice partita, esportazione e importazione, editor avanzato, replay scambiabili (§10.4, §10.8) |
| Forze amiche | Solo URSS, niente aviazioni e difese aeree degli alleati del Patto |
| Golfo | Presenza reale americana del 1987–88 con i suoi bersagli |
| Traffico civile | Realistico per situazione e crisi: aereo, di terra (soccorso compreso) e nautico |
| Neutrali | Solo spazio aereo, come in F-19; sconfinare ha conseguenze |

## 18. Materiale di riferimento

- `pre_assets/f19/`: *F-19 Stealth Fighter* versione 435.00 (1988) completa, manuale, scheda rapida, supporto tecnico.
  Eseguibili in C Microsoft 5.x, i principali compressi con EXEPACK; driver grafici separati (CGA, EGA, MCGA, Tandy) e
  sonori; quattro teatri (Libia, Golfo Persico, Capo Nord, Europa centrale).
- `pre_assets/f117/`: manuali, tasti rapidi e supporto tecnico di *F-117A 2.0*; `F-117.zip` (aggiunto il 30/10/2026)
  è il gioco completo, 129 file del 1991 (`F117.COM`, `START.EXE`, `VGAME.EXE`, `MGRAPHIC.EXE`, immagini `.PIC`);
  `f11704.zip` contiene solo il `VGAME.EXE` della patch 4.04 (compresso con LZEXE 0.91). `f117apr.txt` è una pagina
  HTML di errore, non il file atteso.

## 19. Il manuale

Come per 688 Enhanced, il manuale è un compendio: chi gioca deve trovarci qualunque informazione, da come si
estrae la torretta alla formula che decide se un radar ti vede. Tre volumi in `docs/manuale/`, in italiano per ora:

1. **manuale d'uso**: il cockpit, il volo, le procedure, capitolo per capitolo come si usano in missione;
2. **riferimento tecnico**: ogni modello della simulazione, con formule, parametri, fonti, confidenza e limiti; le
   tabelle di dati generate dai file del motore;
3. **storia e unità**: i giochi MicroProse a cui rendiamo omaggio, Ufimtsev e la stealth, l'aviazione del fronte, la
   difesa aerea NATO, i teatri, ogni unità e arma, gradi e decorazioni.

Regola di lavoro: **ogni funzione che entra nel gioco entra anche nel manuale nello stesso lavoro**; i dossier di
`docs/ricerca/` restano le fonti, il manuale è ciò che legge il giocatore. Regole e indice in `docs/manuale/README.md`.
