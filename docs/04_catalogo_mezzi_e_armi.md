# Catalogo dei mezzi e delle armi: brainstorming

Stato al 30/10/2026. Richiesta del committente: prima del motore, l'elenco e la rappresentazione di **tutte** le armi e
i mezzi presenti in gioco, nemici, alleati e neutrali, oltre a quelli del Prizrak. **Tutti reali**, coerenti con
teatro e anno (1983–1989). Questo documento fissa criteri, categorie, rappresentazione e schema dei dati; il catalogo
vero sta nei dossier di ricerca 11–14 (§7).

## 1. Criteri di ammissione

1. **Reale e documentato**: ogni mezzo e ogni arma esistono ed erano in servizio. L'unica finzione è il Prizrak con
   la sua torretta.
2. **Coerente con teatro e anno**: un mezzo entra in una missione solo se era schierato in quel teatro in quell'anno,
   con la variante giusta (F-16A o C, Patriot dal 1985, Nike chiusi nel 1984–85…). Il catalogo registra per ogni mezzo
   anni e teatri; l'editor e il generatore di missioni li rispettano.
3. **Priorità**:
   - **A**, indispensabile: quello che la vertical slice e ogni missione del teatro centrale incontrano;
   - **B**, del teatro: completa un teatro (Norvegia, Turchia, Iran, Golfo);
   - **C**, d'ambiente: rende il mondo credibile (traffico, mezzi di sfondo).
4. **Simmetria**: ogni mezzo ha gli stessi tipi di dati del Prizrak (firme, sensori, armi, danni). Nessun mezzo «di
   scena» che vede attraverso le leggi della fisica.

## 2. Le categorie

| # | Categoria | Esempi | Ruolo in gioco | Già coperto da |
|---|---|---|---|---|
| 1 | **Il Prizrak e le sue armi** | KAB, Kh-25/29/58/31P, R-60M/73/27, GSh-301, contromisure | il giocatore | dossier 01, 03, 09 |
| 2 | **Aviazione sovietica** | Su-24M, MiG-27, Su-17M4, Su-25, MiG-29, Su-27, MiG-23, MiG-31, Tu-22M, A-50, Yak-28PP, An-12PP, Il-76, Mi-8, Mi-24, Mi-8PPA (solo URSS, decisione del §6) | le altre ondate, la scorta, i disturbatori, il fuoco amico | in parte dossier 05 |
| 3 | **Difesa aerea amica** | S-75, S-125, Krug, S-200, Kub, Osa, S-300, Buk, Strela-10, Shilka | corridoi, rientro, fuoco amico | — |
| 4 | **Forze di terra sovietiche** | T-64, T-72, T-80, BMP, BTR, artiglieria, colonne logistiche, ponti di barche | sfondo dell'offensiva, bersagli NATO | — |
| 5 | **Aviazione NATO** | caccia (F-15, F-16, Tornado ADV, F-4F, Mirage 2000, F-14), attacco (Tornado IDS, F-111, A-10, Jaguar, Alpha Jet), supporto (E-3, KC-135, RC-135, EF-111, EC-130H, TR-1), elicotteri (AH-64, AH-1, PAH-1, UH-60, CH-47), trasporti | i cacciatori del Prizrak, i bersagli aria-aria, il traffico militare | caccia in dossier 04 |
| 6 | **Difesa aerea NATO** | radar, HAWK, Patriot, Nike, Roland, Rapier, Gepard, Chaparral, Vulcan, Stinger | il pilastro del gioco | dossier 04 |
| 7 | **Forze di terra NATO** | M1, Leopard 1/2, Chieftain, Challenger, M60, M113, Bradley, Marder, M109, MLRS, Lance, Pershing II, GLCM, camion, radar mobili | bersagli e scenario | in parte dossier 08 |
| 8 | **Marine** | Baltico, Norvegia, Turchia, Golfo: fregate e motocannoniere NATO, navi USA nel Golfo (1987–88), marina iraniana | bersagli antinave, difesa aerea navale | — |
| 9 | **Iran 1983–89** | F-14A, F-4D/E, F-5E, HAWK, Rapier, Tigercat, contraerea, forze di terra | il nemico del teatro meridionale | in parte dossier 04 |
| 10 | **Civili e neutrali** | aerei di linea (Boeing 727/737/747, DC-9, A300, Tu-134/154), traffico stradale e ferroviario con i mezzi di soccorso, navi civili; lo spazio aereo di Svezia e Finlandia | regole d'ingaggio, ambientazione, errori costosi | — |
| 11 | **Bersagli di missione** | basi aeree (piste, raccordi, hangar rinforzati, depositi, torri), siti nucleari (Pershing II, GLCM, depositi speciali), siti radar e SAM, posti comando e bunker, ponti, porti e basi navali, centrali e nodi di comunicazione, depositi e oleodotti, caserme | i bersagli: ognuno con struttura fisica, componenti, difese e aspetto | dossier 08 (elenco e coordinate) |
| 12 | **Strutture civili e neutrali** | città e paesi con l'edilizia del luogo (Germania, Norvegia, Danimarca, Turchia, Iran), chiese e minareti, fabbriche, centrali e tralicci, autostrade, ferrovie e stazioni, aeroporti civili, porti, fari, antenne, dighe; ospedali, scuole e siti protetti per le regole d'ingaggio | il mondo intorno, i riferimenti visivi per navigare, i danni collaterali | — |

## 2b. Il mondo vivo (richiesta del 30/10/2026)

Il mondo non è uno scenario fermo: risponde al periodo, al momento e alla situazione, con le stesse regole per tutti.
- **Livello di tensione**: in pace luci accese, traffico civile normale, voli di linea, aerei NATO con le luci di
  navigazione, esercitazioni; in crisi allerta, dispersione degli aerei, colonne militari, esche; in guerra
  oscuramento, strade intasate o vuote, cielo chiuso ai civili, evacuazioni, danni che restano.
- **Ora, giorno e stagione**: traffico dei pendolari, notte, domenica, raccolto, neve, Ramadan in Iran e in Turchia.
- **Eventi**: un ponte distrutto devia il traffico, un incendio fa fumo per ore, una base colpita sposta gli aerei
  sulle autostrade, le sirene e le luci si spengono quando arriva l'allarme.
- **Simmetria**: civili e neutrali vedono e riferiscono (un osservatore che chiama la polizia, un aereo di linea che
  segnala una scia), e le regole d'ingaggio li proteggono.

## 2c. Effetti e danni (richiesta del 30/10/2026)

Particolare enfasi sugli **effetti grafici di ogni tipo e sorgente** (del Prizrak, degli altri mezzi, delle armi,
dell'ambiente) e sulla **fisica dei danni**: a mezzi, strutture e ambiente, con la **deformazione** del terreno e delle
strutture realistica e persistente. Ogni effetto nasce da una causa fisica (testata, carburante, materiale, vento) e
lascia conseguenze che il mondo ricorda: crateri, fumo per ore, ponti caduti, relitti, campi bruciati. Dossier 16.

**Nessun effetto è fisso.** Quando si colpisce un'unità, animazione ed effetti cambiano ogni volta secondo arma e
testata, tipo e corazzatura del bersaglio, punto colpito, velocità e angolo d'impatto, carico e carburante a bordo,
meteo, vento e luce. Gli **aerei** prendono danno in modo realistico e sempre diverso: perdono pezzi, mostrano il
danno (fori, scie di carburante e di idraulico, fumo, fuoco che si propaga), perdono efficienza poco a poco e arrivano
a guasti critici dopo un certo tempo (una perdita che spegne il motore minuti dopo, un fuoco che raggiunge un
serbatoio, una struttura che cede sotto carico), e cadono in modi diversi (esplosione in volo, rottura, vite, planata,
eiezione). La variabilità viene dal seme della partita: stessa partita, stesso esito nel replay.

## 2d. Manovre e animazioni d'impiego delle armi (richiesta del 30/10/2026)

Sgancio dalle baie (porte, eiettori, separazione), profili d'attacco, lancio dei missili, fuoco della contraerea,
ricarica dei lanciatori: corretti e animati per noi e per l'IA, in modo **simmetrico e realistico**, secondo i
criteri del mezzo, la dottrina, le regole d'ingaggio e il livello di crisi. Dossier 17.

## 3. La rappresentazione

### 3.1 Modelli 3D d'epoca
- **Budget di poligoni** sul tetto SVGA del 1993–95 (dossier 10 §1): aerei 150–500 triangoli da vicino, mezzi di terra
  60–200, navi 200–600, strutture secondo l'ingombro. F-19 e F-117A stavano su poche decine: noi più dettaglio, ma
  sempre a facce piatte o Gouraud con la palette a rampe.
- **Tre livelli di dettaglio** per distanza, poi un **punto** o una sagoma di pochi pixel: oltre qualche chilometro un
  caccia è un punto, come nella realtà (dossier 07 §4).
- **Colori e mimetiche** con la texture leggera della tavola 5: schemi per nazione e anno (grigi NATO dei caccia, verde
  NATO dei mezzi di terra, mimetiche del Patto), sulla rampa «metallo e vernici» e su rampe dedicate se servono.
- **Insegne** nazionali disegnate da noi (le insegne ufficiali sono simboli di Stato, non opere protette; dossier 10
  §3.10).
- **Luci**: di notte, in pace, gli aerei NATO hanno le luci di navigazione accese. Si vedono a 4–11 km, le
  anticollisione a 9–22 km, i fari d'atterraggio a 30–75 km (dossier 14, calcolo con la legge di Allard). In guerra si
  spengono. Fari dei mezzi e dei treni, luci delle basi.

### 3.2 Il metodo del kit, come in 688
Per ogni mezzo: modello misurato da **disegni a tre viste e foto a licenza libera** (le foto dei militari USA sono di
pubblico dominio: DVIDS, NARA, Wikimedia Commons), proiezione delle foto per i colori, riduzione alla palette. In 688
lo fa il kit navi (`melchior-688/docs/06_kit_navi.md`): si adatta ad aerei, mezzi e strutture.

### 3.3 Come lo vedono i sensori
Ogni mezzo ha, oltre al modello visivo:
- **albedo per parte** per TV e bassa luminosità;
- **parti calde** (motori, scarichi, generatori) e materiali per il termico (dossier 07 §5);
- **RCS per settore e banda** per il radar e il nostro IRST (dossier 06 §4);
- **emissioni**: radar di bordo, radio, disturbatori, con banda e potenza, per l'SPO-15 e il localizzatore.

### 3.4 Il libretto di riconoscimento e il museo
- **Libretto di riconoscimento** consultabile in volo (pagina dell'MFD e ingrandimento), come quello di 688
  (`melchior-688/docs/25_libretto_riconoscimento.md`): sagome di profilo, di fronte, dall'alto e di tre quarti, dati
  noti all'intelligence sovietica del tempo, con le sue incertezze. Serve all'identificazione e alle regole
  d'ingaggio: un A300 iraniano non è un E-3.
- **Il museo** e il volume 3 del manuale: ogni mezzo con scheda, storia, foto a licenza libera, modello navigabile.

### 3.5 Sulla carta
Simboli della tavola 8: convenzione sovietica per le forze proprie, NATO in blu; nei documenti intercettati la
simbologia NATO dell'epoca.

## 4. Schema dei dati di un mezzo (proposta)

```toml
[mezzo.f16a]
nome = "F-16A Fighting Falcon"
nome_sovietico = ""            # come lo chiamava l'intelligence sovietica, se diverso
paese = ["USA", "BEL", "NLD", "DNK", "NOR"]
ruolo = "caccia"
anni = [1979, 1989]            # in servizio nel periodo del gioco
teatri = ["centro", "nord"]
priorita = "A"
dimensioni_m = { lunghezza = 15.0, apertura = 9.45, altezza = 5.1 }
prestazioni = { vmax_kmh = 2120, tangenza_m = 15240 }
sensori = ["radar_apg66", "rwr_alr69"]
armi = ["aim9l", "aim7f"]      # riferimenti al catalogo delle armi
firme = { rcs = "tabelle/f16a.rcs", ir = "tabelle/f16a.ir" }
danni = "componenti/caccia_monomotore.toml"
ia = "dottrina/caccia_nato.toml"
aspetto = { modello = "modelli/f16a.mdl", schemi = ["grigio_usaf", "grigio_belga"] }
fonti = ["dossier 04 §3", "dossier 11 §…"]
```

## 5. Quanti

Stima: **150–250 mezzi**, di cui 40–60 di priorità A, più **80–150 tipi di struttura** (bersagli, civili, neutrali). Le armi sono un catalogo a parte, con lo stesso schema (dossier
03 per le sovietiche, dossier 04 e 11–13 per le altre).

## 6. Decisioni del 30/10/2026

1. **Solo URSS**: le forze amiche sono sovietiche, comprese quelle di stanza nei Paesi del Patto (GSVG in RDT e gli
   altri gruppi di forze). Niente aviazioni e difese aeree degli alleati.
2. **Golfo**: la presenza reale americana nel teatro (le operazioni del 1987–88) con i suoi mezzi e i bersagli, veri o
   potenziali, che offre.
3. **Traffico civile realistico** e di buon senso per la situazione e il livello di crisi: aereo; di terra, con i mezzi
   civili e neutrali (auto, camion, autobus, treni, ambulanze, vigili del fuoco, polizia, mezzi agricoli); nautico
   dove c'è acqua (pescherecci, traghetti, mercantili, petroliere).
4. **Neutrali** (Svezia, Finlandia): **solo il loro spazio aereo**, come in F-19, senza mezzi bellici. Sconfinare
   viene visto dalla loro sorveglianza e ha conseguenze politiche e sul punteggio della missione.

## 7. Sintesi dei dossier (30/10 e 3/11/2026)

**Quanto.** Circa 110 tipi d'aereo ed elicottero NATO, iraniani e americani nel Golfo (20 di priorità A); circa 75
mezzi di terra e di mare NATO e iraniani (19 A); circa 130 voci sovietiche amiche (37 A); 17 aerei civili più il
traffico di terra e di mare; 20 tipi di bersaglio (11 A) e circa 97 tipi di struttura civile; 45 armi aria-superficie
NATO e 25 sistemi di contromisure. Siamo dentro la stima del §5.

**Cosa cambia il gioco.**
- Nel 1986 l'unico termico di puntamento NATO in reparto è il Pave Tack dell'F-111F; l'AH-64 arriva in Europa nel
  1988, l'ALARM nel 1990. La superiorità occidentale sul termico è meno netta di quanto si pensi.
- Le navi americane più vecchie e i cacciatorpediniere turchi hanno il radar di scoperta in UHF: vedono il Prizrak
  meglio delle Perry. Fino all'ottobre 1987 nessuna nave turca ha missili contraerei.
- IFF sovietico: il Kremniy era leggibile dagli F-4 americani (va spento sul territorio NATO) e il Parol' non parla col
  Kremniy; il caso Rust mostra il «falso amico». Il disturbo amico acceca anche i radar e i cercatori sovietici.
- Escludendo gli alleati del Patto, nella RDT manca la cintura fissa di SAM (quasi tutta tedesco-orientale nel 1989):
  l'ombrello resta ai sistemi mobili sovietici delle armate. Il manuale lo dirà.
- Il corridoio aereo sud per Berlino passerebbe dentro il riquadro di Fulda (calcolo da verificare): traffico civile
  vero sopra la vertical slice.
- Piste d'emergenza sulle autostrade tedesche (circa 23, nessuna nel riquadro di Fulda), sirene e segnali della
  protezione civile, esercitazioni con le date: il mondo vivo ha basi documentate.
- Danni: catene causali con ritardi e sette modi di caduta per gli aerei; crateri come «timbri» persistenti sul rilievo;
  piste riparabili in ore secondo il manuale USAF.
- Sgancio: a 120 m una KAB-500L va sganciata in cabrata; l'uscita va fatta per intero (concept della torretta
  corretto di conseguenza). Una batteria HAWK si ricarica in circa 23 minuti e intanto non spara.

**Palette (decisa il 30/10/2026).** Adottata la disposizione «12» proposta dal dossier 14: rampe del terreno a 12
gradini e sei rampe da 8 per le vernici (grigio chiaro, grigio-blu, grigio scuro, verde, sabbia, crema). È la mappa
predefinita di `tools/stile/palette.py`; tavole e `data/stile/` sono rigenerati.

**Aggiunte del 3/11/2026 (dossier 18 e 19).**
- **Ricognizione** (18): i sensori sovietici reali da cui prende forma il contenitore da ricognizione del Prizrak (BKR-1
  del Su-24MR, KKR del Su-17M3R/M4R); i satelliti Kobalt (pellicola) e Terilen (elettro-ottico, dal 1985) come fonte
  del materiale di riferimento nei briefing; le soglie d'interpretazione NIIRS e STANAG 3769; le contromisure NATO
  (orari dei satelliti, esche, hangar chiusi, controllo delle emissioni). Concept in `docs/05_concept_ricognizione.md`.
- **Mondo** (19): circa 90 voci in più. Nella slice di Fulda i riferimenti alti sono tralicci di 200–230 m e cumuli
  bianchi di potassa, non grattacieli; servono anche i cantieri della ferrovia ad alta velocità, i mezzi agricoli di
  stagione, l'elicottero di soccorso Christoph 28 (dal 1984), gli alianti della Wasserkuppe, l'ADIZ di circa 40 km e
  le aree d'esercitazione di Wildflecken e Schwarzenborn. Ogni struttura ha data di nascita e di morte (Messeturm 1990,
  secondo ponte sul Bosforo 1988, nessuna raffineria a Bandar Abbas); per Montreux i sottomarini sovietici attraversano
  gli Stretti turchi in superficie; l'Iran non ha sottomarini nel periodo.

**Prossimo passo concordato** (richiesta del 30/10/2026): modellare in 3D, con le linee vere, tutti i mezzi, le armi
e le strutture del catalogo, a partire dalle priorità A, col metodo del §3.2 e i budget del dossier 14. Il primo
modello fatto è il Prizrak (`tools/stile/prizrak_modello.py`, tavole in `tavole/prizrak/`); le sagome della tavola 1b
sono ancora generiche e servono solo a provare le vernici.

## 8. I dossier del catalogo

| Dossier | Contenuto |
|---|---|
| 11 | Aviazione NATO, iraniana e americana nel Golfo: ogni aereo ed elicottero con armi e sensori |
| 12 | Forze di terra e di mare NATO e iraniane, e i bersagli che rappresentano |
| 13 | URSS: aviazione, difesa aerea, forze di terra e di mare amiche |
| 14 | Civili e neutrali (mezzi e traffico), e la rappresentazione: budget, livelli di dettaglio, mimetiche, fonti delle immagini |
| 15 | Bersagli di missione e strutture civili e neutrali: struttura, componenti, estetica per teatro; il mondo vivo e le sue dinamiche |
| 16 | Effetti grafici e fisica dei danni: armi, mezzi, strutture, terreno; deformazione e persistenza; tecniche di resa a 256 colori |
| 17 | Manovre e animazioni di sgancio e lancio, ricarica, aria-aria e contraerea, per noi e per l'IA, secondo dottrina, regole d'ingaggio e livello di crisi |
| 18 | Ricognizione aerea e satellitare sovietica e NATO, interpretazione delle immagini, materiale di riferimento, fisica delle foto |
| 19 | Completamento del mondo: edifici alti, industria ed energia, mezzi da lavoro, aviazione minore, sottomarini e navi particolari, aree militari |
