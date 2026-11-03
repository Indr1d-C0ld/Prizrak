# 10 — Grafica e interfaccia d'epoca: simulatori PC 1988–1995, resa a 256 colori, estetica sovietica (dossier per «Prizrak»)

> Ambito: come apparivano e come erano fatti i simulatori di volo per PC tra il 1988 e il 1995; quali tecniche di
> resa software a 256 colori servono a un motore moderno che li imita; l'estetica sovietica per caratteri, cockpit,
> documenti, carte e simboli; l'audio d'epoca in breve. Scopo: fissare principi tecnici ed estetici e proporre una
> guida di stile con le prime tavole di prova. Compilato: 30 ottobre 2026. Riferimenti alla visione: §7.3, §12, §13,
> §14 di `docs/00_VISIONE.md`.
>
> **Non ripete** il dossier gemello di 688, `melchior-688/docs/ricerca/25_estetica_simulatori.md` (sigla `[688-25]`),
> che copre l'aspetto delle **schermate di contorno** (menu, cornici, pulsanti, luce dall'alto a sinistra, rampe alla
> Schlitter, color cycling, dissolvenze di palette, dithering ordinato contro diffusione d'errore). Qui si tratta il
> **volo** (vista 3D, cockpit, HUD, MFD) e la **materia sovietica**. Per i dati di HUD, IPV, orizzonte artificiale,
> colori e avvisatore vocale dei cockpit reali si rimanda al dossier 02 §5, senza ripeterli.

---

## 0. Convenzioni e avvertenze

**Confidenza** (accanto a ogni dato):
- **[A]** alta: fonte primaria (manuale, norma, codice sorgente), oppure due o più fonti indipendenti concordi.
- **[M]** media: una sola fonte affidabile (Wikipedia con fonti, DOS Days, recensione d'epoca, analisi tecnica
  seria), oppure conoscenza consolidata non riverificata in questa sessione.
- **[B]** bassa: forum, ricordo, stima, fonti in conflitto, deduzione mia.

**STIMA** = valore proposto per il gioco, non dato storico. **PROPOSTA** = scelta di design da discutere.

**Sigle delle fonti** tra parentesi quadre, es. `[DD-F19]`. Elenco con URL nella §9.

**Metodo.** Come in `[688-25]` §0: nessuna immagine scaricata, nessun gioco scaricato. Le schermate sono descritte da
manuali, recensioni e analisi tecniche. MobyGames, GameSpot e VOGONS hanno rifiutato la lettura automatica (403):
dove servirebbe una loro scheda, il dato manca ed è nelle lacune (§8). I manuali di *F-19* e *F-117A* in
`pre_assets/` sono scansioni senza testo, tranne il supplemento tecnico di *F-117A*, letto per intero `[F117-TS]`.

**Il limite di fondo.** Le fonti dicono **che cosa** c'era sullo schermo (modi grafici, poligoni, texture), quasi mai
**come** era disegnato al pixel (rampe, font, smussi). Le proposte della §7 vanno quindi verificate sulle tavole di
prova, non solo su questo testo.

---

## 1. I simulatori di volo per PC, 1988–1995

### 1.1 Il quadro generale

- **1988–1991: 320×200, poligoni piatti.** Il volo gira in 320×200, prima a 16 colori EGA (*F-19*), poi a 256 in
  modo 13h (*F-117A*, *Falcon 3.0*) **[A]** `[DD-F19]` `[WP-F117]` `[DD-F3]`. Il modo 13h ha pixel non quadrati su
  un monitor 4:3 e una palette di 256 voci a 18 bit (6 per canale) **[A]** `[688-25]` §5.
- **1992–1993: Gouraud e texture.** *Strike Commander* (1993) porta Gouraud e texture insieme, al prezzo di un 486
  **[A]** `[FS-SC]` `[WP-SC]`. *F-15 III* (1992) resta su VGA e rinuncia alla SVGA: il produttore scrive che la SVGA
  «just was not there yet» **[A]** `[F15III-MAN]` (via `[688-25]`).
- **1993–1995: la SVGA arriva prima nei menu che in volo.** *Tornado* (1993) ha il pianificatore in SVGA e il volo a
  poligoni pieni **[M]** `[COMP-TOR]`.
- **1995–1996: 640×480 in volo.** *Su-27 Flanker* (1995) vola in SVGA 640×480 a 256 colori, a soli poligoni **[M]**
  `[LIL-FLK]` `[CS-FLK]`. *EF2000* (1995) ha terreno texturizzato su tutto il teatro e un modo ad alta risoluzione
  **[M]** `[WP-EF2K]` `[CS-EF2K2]`. *Jane's ATF* (1996, quindi fuori finestra) usa il motore di *U.S. Navy Fighters*,
  da 320×200 a 1024×768 **[A]** `[WP-ATF]` `[688-25]` §3.
- **Conseguenza per noi.** Il nostro tetto (640×480, 256 colori, poligoni con Gouraud e texture leggere) corrisponde
  al **1995**: *Flanker* per la risoluzione, *Strike Commander* ed *EF2000* per le tecniche **[A]** (sintesi dei punti
  sopra). È il massimo consentito dalla visione §13; non si va oltre (niente filtri bilineari, niente trasparenze vere,
  niente luci per pixel).

### 1.2 *F-19 Stealth Fighter* (MicroProse, 1988)

- **Autori e data.** Novembre 1988; design di Sid Meier, codice di Andy Hollis, Sid Meier e Jim Synoski; remake a
  16 bit di *Project Stealth Fighter* (C64, 1987) **[A]** `[WP-F19]` `[DD-F19]`.
- **Modi grafici.** Hercules, CGA, Tandy, EGA, MCGA/VGA, scelti da riga di comando **[A]** `[DD-F19]`. Al massimo
  320×200 a **16 colori**: anche in MCGA/VGA la palette resta quella EGA **[A]** `[DD-F19]` `[WP-F117]`.
- **Resa.** Poligoni pieni, nessuna texture, cielo a tinta unita; colline, fiumi e strade; **puntini sul terreno**
  per dare il senso del moto; quattro livelli di dettaglio (ALT-D) **[M]** `[DD-F19]`.
- **Cockpit.** Pannello 2D; velocità, quota e assetto solo sull'HUD; due CRT (carta tattica con zoom e «TrackCam»);
  al centro l'**indicatore di visibilità elettromagnetica**, l'elemento più caratteristico **[M]** `[DD-F19]`.
- **Carte e briefing.** Quattro teatri; carte stampate nella scatola **[A]** `[WP-F19]`. Nella sala briefing di
  *F-117A*, erede diretto, i radar Doppler hanno cerchi di portata pieni e quelli a impulsi tratteggiati **[A]**
  `[688-25]` (note su `[F117-MAN]`).
- **Ha funzionato.** Premio CGW «Simulation of the Year» e Origins per la grafica (1988) **[A]** `[WP-F19]`. La
  sensazione di notte, la carta tattica, l'indicatore di firma come centro del cockpit **[M]** `[DD-F19]`.
- **Invecchiato male.** Il modello del jet, tozzo e inesatto **[A]** `[WP-F19]`; texture «inesistenti», suono, modello
  di volo elementare **[M]** `[DD-F19]`.

### 1.3 *F-117A Nighthawk Stealth Fighter 2.0* (MicroProse, 1991)

- **Modi grafici.** Il supplemento tecnico chiede un monitor VGA con scheda **MCGA o VGA**, un 386 a 16 MHz e
  640 KB **[A]** `[F117-TS]`. DOS Days e Wikipedia citano anche l'EGA **[M]** `[DD-F117]`: le fonti non concordano,
  forse per edizioni diverse. In VGA, **256 colori** **[A]** `[DD-F117]` `[WP-F117]`.
- **Risoluzione.** Quasi certamente 320×200 (modo 13h); nessuna fonte lo scrive **[B]**.
- **Il passaggio a 256 colori.** Tutti gli oggetti 3D furono **ricolorati**, alcuni ricostruiti; il «front and end»
  fu ridisegnato per «beautiful 256-color graphics» **[A]** `[688-25]` (note su `[F117-MAN]`). Sistema di oggetti 3D
  migliorato, edifici diversi per regione **[M]** `[WP-F117]` `[DD-F117]`.
- **Cockpit.** Stessa impostazione di *F-19* (tasti F1–F6), con FLIR, carte sui CRT e viste esterne (inseguimento,
  laterale, missile, tattica) **[M]** `[DD-F117]`.
- **Il colore come codice.** Il manuale ha un'appendice dei colori («Display Colors Summary») **[A]** `[688-25]`.
- **Ha funzionato.** Le missioni notturne **[M]** `[DD-F117]`; voti del 92–93 % **[A]** `[WP-F117]`.
- **Invecchiato male.** Eredità del 1988: assenza di texture e terreno povero **[B]** (deduzione da `[DD-F19]`).

### 1.4 *Falcon 3.0* (Spectrum HoloByte, 1991)

- **Autori.** Gilman Louie e Les Watts al design, regia di Scot Bayless **[A]** `[WP-F3]` `[LIL-F3]`.
- **Modi grafici.** Solo VGA, 320×200 a 256 colori **[A]** `[DD-F3]` `[LIL-F3]`.
- **Resa.** Poligoni a ombreggiatura piatta; esplosioni e fumo in sprite **[M]** `[LIL-F3]`. Codice nuovo, non un
  porting **[M]** `[COMP141-F3]`.
- **Terreno.** Rilievo vero ricavato da **carte topografiche**: tre aree di 300×300 miglia **[A]** `[COMP141-F3]`
  `[LIL-F3]`. Il rilievo copre dai radar **[M]** `[COMP141-F3]`. Una recensione nota la **foschia** all'orizzonte, le
  ombre del rilievo e la fine delle «montagne a piramide» **[M]** `[COMP130]`. Un'opzione regola insieme poligoni del
  terreno e distanza visibile **[M]** `[LIL-F3]`.
- **Effetti.** Abbagliamento del Sole, blackout e redout **[M]** `[LIL-F3]`.
- **Cockpit.** F-16A con radar in basso al centro; vista padlock **[A]** `[WP-F3]`. Sei viste interne con pannelli
  che si abbassano; colori del cockpit diversi di giorno e di notte **[M]** `[LIL-F3]`.
- **Carte e briefing.** «War Room» a mouse, campagna dinamica, waypoint modificabili, replay ACMI **[A]** `[WP-F3]`
  `[DD-F3]` `[LIL-F3]`. Spie rosse accese per i pulsanti disponibili **[A]** `[688-25]`.
- **Prestazioni.** Requisiti in conflitto: 286 a 12 MHz per *Compute!*, 486 a 33 MHz consigliato per Wikipedia; il
  modello di volo completo chiede il coprocessore **[M]** `[COMP141-F3]` `[WP-F3]`.
- **Ha funzionato.** Il volo; il rilievo usato per nascondersi; la campagna **[A]** `[WP-F3]`.
- **Invecchiato male.** I bug; oltre 100 comandi da tastiera; il frame rate sulle macchine dell'epoca **[A]**
  `[WP-F3]`.

### 1.5 *F-15 Strike Eagle III* (MicroProse, 1992)

- **Modi grafici.** Solo VGA a 256 colori **[M]** `[DD-F15III]`; la risoluzione non è scritta **[B]**. La SVGA fu
  provata e scartata **[A]** `[F15III-MAN]`.
- **Resa.** Dettaglio regolabile per montagne, cielo e oggetti **[M]** `[DD-F15III]`; luoghi reali riconoscibili
  (Baghdad, Panama City) **[A]** `[WP-F15III]`. Gouraud o texture: non trovato.
- **Cockpit.** F-15E biposto con il posto del WSO giocabile e i suoi MFD (FLIR, radar, armi); cooperativo a due
  **[A]** `[DD-F15III]` `[FDB-F15III]`.
- **Carte e briefing.** Contorno «foto-realistico» su un set CAD di una base aerea `[688-25]`; carte e debriefing su
  carta lodati **[M]** `[FDB-F15III]`.
- **Invecchiato male.** Aerei nemici poco dettagliati, aspetto «cartoony»; lento sulle macchine medie **[A]**
  `[WP-F15III]` `[FDB-F15III]`.

### 1.6 *Strike Commander* (Origin, 1993): il motore RealSpace

È il titolo più documentato dal lato tecnico, grazie all'analisi di Fabien Sanglard `[FS-SC]` `[FS-SCA]` e al suo
podcast con gli sviluppatori `[FS-POD]`.
- **Ombreggiatura e texture.** Gouraud più texture; texture **corrette in prospettiva da vicino e affini da lontano**
  **[A]** `[FS-SC]` `[WP-SC]`. Colori «dithered» **[A]** `[SC-MAN]` (via `[688-25]`).
- **Visibilità.** Algoritmo del pittore con radix sort dei poligoni **[M]** `[FS-POD]`.
- **Trasparenze.** Il fumo è reso col **dithering** (retino), non con la fusione dei colori **[M]** `[FS-POD]`.
- **Luce e nebbia.** Luce precalcolata nel terreno; la nebbia serve a limitare la distanza di disegno **[M]**
  `[FS-POD]`.
- **Terreno.** Frattale, generato da un seme a 16 bit e ritoccato dagli artisti (si salvano solo le differenze);
  maglia di 100–200 m; strade, fiumi e piste come «triangoli accessori» sopra il terreno, che costano frame rate
  **[A/M]** `[FS-POD]` `[FS-SC]`.
- **Aritmetica.** Virgola fissa e tabelle di seno e coseno **[M]** `[FS-POD]`.
- **Prestazioni.** Circa 15 fotogrammi al secondo su un 486 di fascia alta; la resa prende l'80–85 % della CPU
  **[M]** `[FS-POD]`. CGW lo chiamò il gioco più esigente mai visto **[A]** `[WP-SC]`.
- **Risoluzione in volo.** Non confermata (probabilmente 320×200) **[B]**.
- **Cockpit.** Cockpit virtuale con l'hat switch che segue il bersaglio **[M]** `[FS-SC]`.
- **Ha funzionato.** La grafica, l'accessibilità, gli intermezzi da «graphic novel» **[A]** `[WP-SC]` `[COMP157]`.
- **Invecchiato male.** I requisiti hardware, il frame rate basso **[A]** `[WP-SC]` `[COMP157]`.

### 1.7 *Tornado* (Digital Integration, 1993)

- **Resa.** Poligoni pieni, «clean and fast» **[M]** `[COMP-TOR]`. Versione Amiga AGA: nebbia e nuvole dal grigio
  sporco al bianco **[M]** `[CSAR-TOR]` (via `[688-25]`). Risoluzione in volo e tipo di terreno: non trovati.
- **Cockpit.** Bitmap 2D per i due posti, lodato quello posteriore (armi e navigazione) **[A]** `[COMP-TOR]`
  `[WP-TOR]`.
- **Carte e briefing.** Il pianificatore è il punto di forza: rotte, formazioni sincronizzate, meteo, una **vista 3D
  della carta** con telecamera libera; nella scatola un manuale di 332 pagine e 4 carte a colori **[A]** `[COMP-TOR]`
  `[WP-TOR]`.
- **Ha funzionato.** Pianificatore e realismo d'impiego **[A]** `[WP-TOR]`.
- **Invecchiato male.** Le combinazioni di tasti, il combattimento aereo **[M]** `[WP-TOR]`.

### 1.8 *EF2000* (Digital Image Design, 1995)

- **Terreno.** Rilievo reale **texturizzato** su tutto il teatro (Scandinavia e Baltico, circa 4 milioni di km²);
  nubi in quota; cielo che si scurisce con la quota **[M]** `[WP-EF2K]`.
- **Risoluzione.** 320×200 e un modo ad alta risoluzione (640×400 secondo una recensione, non verificata) **[B]**
  `[CS-EF2K2]`. A 320×200 gira su un 486/66 **[M]** `[CS-EF2K2]`.
- **Nebbia e fumo veri** arrivano solo con la patch per le schede 3D (1997) **[A]** `[WP-EF2K]` `[CS-EF2K2]`.
- **Cockpit.** MFD, padlock, viste fisse **[A]** `[WP-EF2K]`. Cockpit virtuale nelle versioni successive **[M]**
  `[CS-EF2K2]`.
- **Ha funzionato.** CGW «Simulation of the Year 1995» **[A]** `[WP-EF2K]`. Il senso di un teatro vero e continuo.
- **Invecchiato male.** Grafica «dreary and pretty dark» senza scheda 3D **[M]** `[OPG-EF2K]`.

### 1.9 *Su-27 Flanker* (Eagle Dynamics / SSI, 1995)

- **Data.** Windows 95 a novembre 1995, DOS a maggio 1996 **[A]** `[WP-FLK]` `[LIL-FLK]`.
- **Modi grafici.** SVGA **640×480 a 256 colori**, pixel quadrati, quattro livelli di dettaglio **[M]** `[LIL-FLK]`.
- **Resa.** Solo poligoni, **senza texture e senza Gouraud** (Gouraud promesso per la 1.5) **[M]** `[CS-FLK]`. Ombre
  e riflesso del Sole **[M]** `[LIL-FLK]`. Molto dettaglio a bassa quota (palazzi, cavi dell'alta tensione); mischie
  con oltre 60 aerei senza cali **[M]** `[CS-FLK]`.
- **Cockpit.** Cockpit virtuale con interno 2D **[M]** `[LIL-FLK]`; padlock difficile **[M]** `[CS-FLK]`. Unità
  metriche **[M]** `[LIL-FLK]`; le notazioni russe in cabina furono un ostacolo per il giocatore occasionale secondo
  *Next Generation* **[M]** `[WP-FLK]`. Simbologia HUD esatta: non trovata.
- **Ha funzionato.** Il modello di volo, il cockpit russo come esperienza **[M]** `[WP-FLK]` `[CS-FLK]`.
- **Invecchiato male.** Nessuna campagna dinamica, unità a terra ferme, curva di apprendimento ripida **[M]**
  `[CS-FLK]`.
- **Per noi è il riferimento più vicino**: stessa risoluzione, stessa palette, cockpit russo, 1995 **[A]** (sintesi).

### 1.10 *Jane's ATF* (EA, 1996)

- Fuori dalla finestra 1988–1995: uscito nell'aprile 1996 **[A]** `[WP-ATF]`.
- Motore di *U.S. Navy Fighters*, da 320×200 a 1024×768; texture **[A]** `[WP-ATF]` `[688-25]`. Pesante a 640×480 su
  un Pentium 90 **[B]** `[VOG-ATF]`.
- Cockpit ridotto a uno specchietto; gli strumenti in fino a sei finestre a comparsa **[A]** `[688-25]` (CGW 143).
- Grafica giudicata «a mixed bag» **[M]** `[WP-ATF]`. Lezione: le finestre a comparsa fanno perdere il senso del
  posto di pilotaggio **[B]**.

### 1.11 *MiG-29 Fulcrum* (Simis/Domark, 1990)

- **Attribuzione.** Non è di Digital Integration né di DID: è di **Simis**, pubblicato da **Domark** (1990) con
  l'assistenza della TASS **[A]** `[WP-M29F]`. Seguito: *MiG-29M Super Fulcrum* (1991) **[A]** `[WP-M29M]`. Da non
  confondere con *MiG-29: Deadly Adversary of Falcon 3.0* (Spectrum HoloByte, 1993) **[A]** `[WP-M29F]`.
- **Resa.** Pochi poligoni, poco dettaglio a terra, grafica veloce (recensione Amiga) **[B]** `[HOTU-M29]`. Modi
  grafici PC: non trovati.
- **Interesse per noi.** È uno dei pochissimi simulatori occidentali dal lato sovietico prima del 1995 **[M]**
  `[WP-M29F]`. Del suo cockpit non ho trovato descrizioni.

### 1.12 Tabella comparativa

| Titolo | Anno | Risoluzione in volo | Colori | Resa | Terreno | Cockpit |
|---|---|---|---|---|---|---|
| *F-19* | 1988 | 320×200 **[A]** | 16 **[A]** | piatta, puntini **[M]** | colline, fiumi **[M]** | 2D, HUD, 2 CRT, indicatore di firma **[M]** |
| *MiG-29 Fulcrum* | 1990 | n.d. | n.d. | piatta, pochi poligoni **[B]** | piatto **[B]** | n.d. |
| *F-117A* | 1991 | 320×200 **[B]** | 256 **[A]** | piatta **[M]** | come *F-19* **[B]** | 2D, FLIR, CRT **[M]** |
| *Falcon 3.0* | 1991 | 320×200 **[A]** | 256 **[A]** | piatta, sprite **[M]** | rilievo da carte topografiche **[A]** | 2D a pannelli, padlock **[A]** |
| *F-15 III* | 1992 | n.d. | 256 **[M]** | n.d. | luoghi reali **[A]** | 2D, due posti **[A]** |
| *Strike Commander* | 1993 | n.d. (320×200?) | 256 **[A]** | Gouraud, texture, retino **[A]** | frattale ritoccato **[A]** | virtuale **[M]** |
| *Tornado* | 1993 | n.d. | 256 **[M]** | piatta **[M]** | n.d. | 2D, due posti **[A]** |
| *EF2000* | 1995 | 320×200 e alta ris. **[M]** | 256 **[M]** | texture **[M]** | reale texturizzato **[M]** | MFD, padlock **[A]** |
| *Su-27 Flanker* | 1995 | 640×480 **[M]** | 256 **[M]** | piatta, ombre **[M]** | Crimea reale **[A]** | virtuale, russo **[M]** |
| *Jane's ATF* | 1996 | 320×200–1024×768 **[A]** | 256 **[M]** | texture **[A]** | n.d. | finestre a comparsa **[A]** |

### 1.13 Lezioni (PROPOSTA)

1. **Il terreno vero vince.** Il rilievo da carte (*Falcon 3.0*) e il teatro continuo (*EF2000*) sono ciò che i
   recensori ricordano **[M]**. Per noi è già scelto (DEM Copernicus/SRTM, visione §11).
2. **Il frame rate è parte dell'estetica.** *Strike Commander* ed *F-15 III* sono ricordati anche per la lentezza
   **[A]**. Noi abbiamo l'aspetto del 1995 a frame rate pieno: è la promessa della visione §2.5.
3. **Le texture affini «nuotano»** e il fumo a retino è leggibile ma grossolano **[M]**. Noi: prospettiva corretta
   sempre (§2.6), retino solo dove era un'idea estetica (fumo, nubi sottili).
4. **Le notazioni russe** affascinano ma respingono (*Flanker*) **[M]**. Noi: forme GOST, testo italiano (§3.9).
5. **Il cockpit come luogo** (pannello 2D con viste fisse, *F-19*, *Falcon 3.0*, *Tornado*) regge meglio delle
   finestre a comparsa (*ATF*) **[B]**.
6. **L'indicatore di firma al centro** è l'invenzione di design più forte dei due originali **[M]**: va ripreso,
   ripensato in chiave sovietica (§4.6).

---

## 2. Tecniche di resa software a 256 colori

Tutto quanto segue è per un rasterizzatore software **nostro**, su una tela indicizzata 640×480 a 8 bit, convertita in
RGB solo alla presentazione (come in 688). Le tecniche sono d'epoca; i calcoli possono essere moderni (virgola mobile,
più core), purché il risultato resti a 256 colori.

### 2.1 La palette come rampe

- **Rampe.** Ogni materiale ha una **rampa** di gradini contigui, dal più scuro al più chiaro **[A]** (pratica comune:
  `[DOOM-PAL]`, `[688-25]` §5). La luce sposta l'indice **dentro** la rampa; il colore non cambia mai rampa.
- **Regole di disegno** delle rampe (8–9 gradini, tinta che si scalda verso i chiari, saturazione al centro): già in
  `[688-25]` §5 `[SLY-1]` **[M]**.
- **Quante voci.** Con rampe da 16 gradini, 256 voci danno 16 rampe; con rampe da 8, il doppio **[A]** (aritmetica).
  STIMA per noi: 16 gradini per le rampe della scena (luce più nebbia ne consumano molti), 8 per l'interfaccia.
- **Blocchi fissi.** Interfaccia e cockpit tengono un blocco loro, intoccato dalle trasformazioni della scena
  (`[688-25]` §8.2). Proposta di mappa nella §7.1.

### 2.2 Colormap per luce e nebbia (alla *Doom*)

- **Come fa *Doom*.** Il lump `COLORMAP` contiene **34 tabelle da 256 byte**: 32 livelli di luce dal più chiaro al
  più scuro, una tabella per l'invulnerabilità, una tutta nera **[M]** `[DOOM-CM]`. Ogni tabella mappa un indice di
  palette nell'indice più vicino al colore scurito **[M]** `[DOOM-CM]`. La luce cala con la distanza («light
  diminishing»), quindi la tabella dipende da luce del settore e profondità **[M]** `[DOOM-LD]`.
- **Per noi: tre famiglie di tabelle** (PROPOSTA):
  1. **Luce**: `luce[livello][indice]`, 32 livelli × 256 = 8 KB. Il livello viene dal prodotto scalare normale·Sole
     (piatto) o interpolato (Gouraud).
  2. **Nebbia e foschia**: `nebbia[livello][indice]`, 16–32 livelli verso un **colore di nebbia** che cambia con l'ora
     e il meteo. Si ricalcola quando cambia il colore di nebbia (al minuto, non al fotogramma), 8 KB per tabella.
  3. **Filtri di sensore**: una tabella da 256 byte per ciascun modo (TV, bassa luminosità, termico, visore), vedi
     §2.9.
- **Come si costruiscono.** Per ogni indice e livello si calcola il colore RGB voluto e si cerca l'indice più vicino
  **in uno spazio percettivo** (es. distanza pesata o CIELAB), limitando la ricerca alla stessa rampa per la luce e a
  tutta la palette per la nebbia **[M]** (la stessa logica di `[DOOM-CM]`; lo spazio percettivo è PROPOSTA).
- **Gouraud a 256 colori.** Si interpola il **livello di luce**, non il colore; la parte frazionaria si risolve col
  **dithering ordinato** (§2.3). È il «Gouraud con colori a retino» di *Strike Commander* **[A]** `[SC-MAN]`
  `[FS-SC]`.

### 2.3 Dithering ordinato

- **Bayer.** Una matrice di soglie ripetuta sullo schermo (4×4, 8×8): il pixel prende il gradino superiore se la
  frazione supera la soglia **[A]** `[WP-OD]`. Il colore di un pixel non dipende dai vicini, quindi **non tremola**
  in movimento **[A]** `[WP-OD]` `[688-25]` §5.
- **Ancorato allo schermo**, non alla superficie: la grana resta ferma mentre il mondo si muove. È l'aspetto d'epoca
  **[M]** (`[688-25]`, osservazione comune).
- **Usi per noi** (PROPOSTA):
  - gradini di luce intermedi (Gouraud, terreno);
  - bande del cielo e della foschia;
  - trasparenza «a retino» (fumo, nubi sottili, vetro del tettuccio, riflesso dell'HUD), come il fumo di *Strike
    Commander* **[M]** `[FS-POD]`;
  - dissolvenze locali (detriti che spariscono).
- **Palette arbitraria.** Per mescolare due colori che non stanno sulla stessa rampa serve un algoritmo come quello di
  Yliluoma **[M]** `[JY-DITH]` `[30FPS-JY]`. Per noi serve solo offline (immagini dei briefing, ritratti).

### 2.4 Visibilità: z-buffer o algoritmo del pittore

- **D'epoca.** RealSpace ordina i poligoni (pittore) **[M]** `[FS-POD]`. Il pittore sbaglia con poligoni che si
  intersecano o si sovrappongono a ciclo **[A]** `[ABR-BB]`.
- **Oggi lo z-buffer costa poco**: 640×480 = 307 200 pixel; uno z-buffer a 32 bit occupa 1,2 MB **[A]**
  (aritmetica). Non cambia l'aspetto.
- **PROPOSTA ibrida:**
  - **terreno** dal vicino al lontano per blocchi, con z-buffer, così il vicino scarta il lontano senza disegnarlo
    (il contrario del pittore, come il «y-buffer» del Voxel Space **[M]** `[VS-MACKE]`);
  - **oggetti** (aerei, edifici, mezzi) nello z-buffer, profondità **1/z** interpolata in prospettiva;
  - **trasparenze a retino** nello z-buffer come oggetti pieni: il retino evita l'ordinamento;
  - **cockpit e HUD** disegnati sopra, senza profondità.

### 2.5 Poligoni piatti o Gouraud

- **Piatti** per i mezzi lontani e gli edifici: le facce leggibili sono lo stile del 1988–1993 **[A]** (§1).
- **Gouraud** per il terreno e per le superfici curve vicine (fusoliere, cupole radar), come RealSpace **[A]** `[FS-SC]`.
- **Lo stealth sfaccettato** del Prizrak si legge **meglio piatto**: le sfaccettature sono il suo carattere
  **[B]** (PROPOSTA, coerente con dossier 01).

### 2.6 Texture prospettiche

- **Il problema.** La mappatura affine interpola u, v linearmente sullo schermo e piega le texture in prospettiva; la
  corretta divide per z a ogni pixel (due divisioni) **[A]** `[HECK-TEX]` `[GD-PTM]`.
- **Il compromesso d'epoca.** Divisione ogni 8 o 16 pixel e interpolazione affine in mezzo (*Quake*); RealSpace:
  corretto da vicino, affine da lontano **[A]** `[ABR-BB]` `[FS-SC]`.
- **Per noi** (PROPOSTA): prospettiva corretta per pixel (costa poco oggi); campionamento **al punto più vicino**,
  senza filtri; **mipmap senza fusione** (scelta del livello per poligono o per riga) per evitare lo sfarfallio delle
  texture lontane, che è un difetto, non uno stile **[B]**.
- **Texture leggere** (visione §13): 32×32 o 64×64 indici, una rampa per texture, illuminate dalle colormap come i
  poligoni **[B]** (STIMA).

### 2.7 Terreno da heightmap a più livelli

- **Precedenti.** *Falcon 3.0*: rilievo da carte; *Strike Commander*: frattale ritoccato, maglia di 100–200 m;
  *EF2000*: teatro continuo texturizzato **[A/M]** (§1).
- **Voxel Space** (*Comanche*, NovaLogic 1992): colonne verticali da una heightmap e una mappa di colori con la luce
  già cotta; 2,5D, gradi di libertà limitati (niente rollio vero) **[A]** `[WP-VS]` `[VS-MACKE]`. **Scartato** per un
  aereo che rolla e vola rovescio **[B]**.
- **PROPOSTA: maglia a blocchi con livelli di dettaglio** (geomipmapping):
  - il DEM (Copernicus 30 m) diventa piastrelle di 33×33 vertici; ogni piastrella ha 4–5 livelli (30, 60, 120, 240,
    480 m) scelti per distanza ed errore sullo schermo `[DEBOER]` **[M]**;
  - «gonne» verticali ai bordi per coprire le crepe tra livelli **[M]** `[DEBOER]`;
  - luce del Sole calcolata per vertice quando la piastrella entra in vista e aggiornata ogni pochi minuti di gioco
    (il Sole si muove lentamente); ombre del rilievo cotte con lo stesso giro **[B]** (STIMA);
  - colore per vertice da classi di suolo (bosco, campo, roccia, neve, acqua, città) su rampe distinte; texture
    leggera di dettaglio solo entro 2–3 km **[B]**;
  - strade, fiumi e piste come poligoni sovrapposti («triangoli accessori» di RealSpace), con un piccolo spostamento
    di profondità **[M]** `[FS-POD]`;
  - distanza visibile 40–60 km con nebbia che chiude l'orizzonte; oltre, una sagoma piatta dei monti **[B]**
    (STIMA).
- **Il rilievo è anche il nostro gioco**: maschera ai radar (dossier 06) e copertura. Il terreno disegnato e quello
  usato dalla simulazione devono essere **lo stesso dato** al livello più fine, mai la versione semplificata **[B]**
  (PROPOSTA).

### 2.8 Cielo e nubi

- **D'epoca.** Cielo a tinta unita (*F-19*) **[M]**, poi sfumato e più scuro in quota (*EF2000*) **[M]** `[WP-EF2K]`;
  nebbia dal grigio al bianco (*Tornado* AGA) **[M]** `[CSAR-TOR]`.
- **PROPOSTA:**
  - **cupola a fasce** per elevazione, 16 voci di palette dedicate, ridefinite ogni minuto di gioco secondo
    l'altezza del Sole e il meteo; il confine tra fasce a retino Bayer;
  - **Sole** e **Luna** come dischi, Luna con la fase vera (calcoli già in 688); stelle a punti fissi, più fitte
    senza Luna;
  - **nubi** a strati: un piano orizzontale a retino (strato), «panettoni» di pochi poligoni a Gouraud (cumuli), un
    tetto pieno sopra il quale il terreno sparisce; dentro la nube, nebbia piena;
  - **foschia** con la colormap di nebbia; il colore della foschia segue quello dell'orizzonte.

### 2.9 Effetti a palette e a tabella

Due livelli di intervento, da non confondere (PROPOSTA):
- **A. Trasformazione della palette** (il DAC d'epoca): cambia i 256 colori RGB per **tutto lo schermo**, cockpit
  compreso. Costo zero per pixel. Era la tecnica delle dissolvenze **[A]** `[688-25]` §5 `[PCGPE-VGA]`.
- **B. Rimappatura per indice** (tabella da 256 byte applicata a una regione): cambia solo la vista 3D, o un MFD, o
  l'HUD. È la colormap di *Doom* usata come filtro **[M]** `[DOOM-CM]`.

| Effetto | Livello | Come (PROPOSTA) |
|---|---|---|
| **Notte** | A + colormap | Scena con luce bassa (livelli 20–31) e nebbia scura; palette spostata verso il blu e desaturata (visione notturna umana) **[B]**. Il cockpit ha la sua palette notturna (§4.5). |
| **Luna e bengala** | colormap | Luce lunare come Sole debole e freddo; un bengala alza il livello di luce dei vertici entro un raggio, con colore caldo **[B]**. |
| **TV a bassa luminosità** | B | Indice → luminanza → rampa monocroma (16–24 gradini, verde-grigia per l'IT-23, dossier 02); guadagno = spostamento sulla rampa; rumore a scintille più forte con poca luce; persistenza del fosforo come in `[688-25]` §9 **[B]**. |
| **Termico (solo 1989, sperimentale)** | B su un'altra resa | Non si filtra il colore: si ridisegna la scena con l'**indice del materiale** e si mappa materiale → temperatura → rampa grigia. Polarità bianco-caldo/nero-caldo = rampa invertita; crossover = temperature che si avvicinano. Coerente con visione §7.1 **[B]**. |
| **Lampo di un'esplosione** | A | 2–4 fotogrammi di palette spinta verso il bianco caldo, proporzionali a distanza e potenza **[B]**. |
| **Esplosione e fuoco** | rampa + ciclo | Sprite o poligoni su una rampa fuoco (bianco-giallo-arancio-rosso-fumo); il **color cycling** della rampa anima le fiamme senza ridisegnare **[M]** `[688-25]` §5. |
| **Fumo** | retino | Billboard a retino Bayer con densità che cala nel tempo **[M]** `[FS-POD]`. |
| **Redout, blackout** | A | Palette verso il rosso o il grigio, poi il nero, col fattore di carico G (*Falcon 3.0* li aveva) **[M]** `[LIL-F3]`. |
| **Abbagliamento** | A | Schiarimento con l'angolo tra sguardo e Sole **[M]** `[LIL-F3]`. |
| **Danni al cockpit** | B | Rimappatura di una regione verso grigi scuri e incrinature disegnate **[B]**. |

### 2.10 Animazione fluida con passo di simulazione fisso

- **Il metodo.** La simulazione avanza a passo fisso con un accumulatore; la resa disegna lo stato **interpolato** tra
  il penultimo e l'ultimo passo, con `alfa = accumulatore / passo` **[A]** `[GAF-TS]` `[JJ-TS]`. Senza
  interpolazione il moto «scatta» perché resta un residuo di tempo non simulato **[A]** `[GAF-TS]`.
- **Per noi** (PROPOSTA):
  - lo stato di resa (posizioni, orientamenti come quaternioni con slerp, angoli di lancette, antenne, torrette,
    carrello, baie) si interpola; lo stato logico no;
  - il replay deterministico non cambia: l'interpolazione è solo nella resa (visione §10.4);
  - le particelle (fumo, detriti, scintille) hanno posizione al passo e velocità: si estrapolano di `alfa · passo`
    invece di salvarne due copie **[B]**;
  - gli oggetti che «saltano» (teletrasporto, inizio missione) azzerano lo stato precedente, per non interpolare un
    salto **[M]** `[GD-WRAP]`;
  - il **ritmo d'epoca** resta dove era un segnale: i lampeggi delle spie e dell'SPO-15 a frequenze fisse, gli
    aggiornamenti a scatti dei display a CRT che nella realtà erano lenti (lo scan del radar, l'IPV) **[B]**.
- **Pixel e movimento.** A 640×480 il moto sub-pixel delle lancette e dell'HUD si vede a scatti di un pixel: è
  accettabile e d'epoca; niente antialias **[B]** (PROPOSTA).

### 2.11 Risoluzione e pixel

- La tela è 640×480 a **pixel quadrati** **[A]** (visione §2.11). Gli asset disegnati a 320×200 vanno ridisegnati,
  non stirati (`[688-25]`, nota tecnica) **[M]**.
- **Budget d'epoca** (STIMA, da tarare sulle tavole): aereo vicino 300–800 triangoli; mezzo a terra 50–200; edificio
  20–100; texture 64×64; terreno 15–30 mila triangoli a schermo. Il tetto non è il processore ma lo **stile**: oltre
  certi numeri l'immagine smette di sembrare del 1995 **[B]**.

---

## 3. Estetica sovietica per l'interfaccia

### 3.1 La norma GOST 2.304-81 «Шрифты чертежные»

- **Stato.** In vigore dal 1° gennaio 1982, sostituisce la GOST 2.304-68; modifiche n. 1 (1989) e n. 2 (2006);
  ancora in vigore **[A]** `[MN-GOST]` `[SI-GOST]`.
- **Tipi.** Tipo **А** e tipo **Б**, ciascuno **diritto** o **inclinato di circa 75°** rispetto alla riga **[A]**
  `[MN-GOST]`.
- **Spessore del tratto** d: **h/14** nel tipo А, **h/10** nel tipo Б **[A]** `[MN-GOST]`.
- **Altezze** h (maiuscole, mm): 1,8 – 2,5 – 3,5 – 5 – 7 – 10 – 14 – 20 – 28 – 40; 1,8 solo nel tipo Б e
  sconsigliato **[A/M]** `[MN-GOST]`.
- **Proporzioni** in frazioni di h **[A]** `[MN-GOST]`:

| Parametro | Tipo А | Tipo Б |
|---|---|---|
| tratto d | 1/14 | 1/10 |
| minuscola c | 10/14 | 7/10 |
| spazio tra lettere a | 2/14 (2d) | 2/10 (2d) |
| passo di riga b | 22/14 | 17/10 |
| spazio tra parole e | 6/14 (6d) | 6/10 (6d) |
| larghezza tipica g | 6d | 6d |

- Nelle coppie con aste non parallele (ГА, АТ) lo spazio può scendere a d **[A]** `[MN-GOST]`.
- **Larghezze delle lettere cirilliche** (tipo Б, multipli di d): Щ 9d; Ж Ф Ш Ъ Ы 8d; Д М Х Ю 7d; la maggior parte
  delle maiuscole 6d; minuscole per lo più 5d; з с 4d **[M]** `[NSTU]` (dispensa universitaria, non il testo della
  norma).
- **Alfabeti.** Cirillico, **latino**, greco, cifre arabe e romane, 46 segni; un'appendice tratta i diacritici di
  ungherese, tedesco, polacco, rumeno, ceco e slovacco **[A]** `[MN-GOST]`. Le proporzioni del latino stanno nei
  **disegni** (9–12), non nel testo **[A]** `[MN-GOST]`.
- **Accenti italiani.** L'accento grave (À È Ì Ò Ù) non risulta tra i diacritici dell'appendice **[B]** (non
  verificato sui disegni). PROPOSTA: grave come acuto specchiato, stesso tratto d.
- **Parentela con ISO 3098.** Stesso schema a due tipi con d = h/14 e h/10 **[M]** `[ROY-ISO]`. Un'equivalenza
  formale non è stata trovata.
- **Forme.** Monolinea, tratto costante, terminali tondi (penna tecnica), tondi quasi ovali, nessun contrasto
  **[A]** (natura della norma, `[MN-GOST]`).
- **Copyright della norma.** L'art. 1259 c. 6 del Codice civile russo esclude dal diritto d'autore gli «atti
  ufficiali» degli organi statali; le norme GOST non sono nominate; Standartinform rivendica diritti solo sulle norme
  derivate dall'ISO **[B]** `[GK-1259]` `[NORMACS]`. Il testo è leggibile gratis su meganorm **[A]** `[MN-GOST]`.
  PROPOSTA: disegnare il **nostro** font dalle proporzioni (che sono regole, non opera), senza copiare i disegni del
  PDF.

### 3.2 Font liberi che imitano la norma

| Font | Base | Licenza | Uso per noi | Conf. |
|---|---|---|---|---|
| **OpenGost Type A / Type B** (Volchenkov, Filippov, Kouryachy) | GOST 2.304 | SIL OFL 1.1 | riferimento di forme per il nostro bitmap; anche per manuale e materiali stampati | **[A]** `[OGOST]` `[SUSE-OG]` |
| **osifont** (hikikomori82) | ISO 3098 | GPLv3/GPLv2/LGPLv3 con eccezione per i font | riferimento latino; **russo non più supportato dal 2022** | **[A]** `[OSIF]` |
| Font a tratto singolo di LibreCAD (OpenGost .lff, iso3098.lff) | GOST, ISO | non indicata nella documentazione | solo consultazione | **[M]** `[LCAD]` |
| «GOST type A/B» TTF di KOMPAS/AutoCAD | GOST | proprietaria (ASCON) | **da evitare** | **[A]** `[OGOST]` (nota del pacchetto) |
| ISOCPEUR | ISO | non trovata | da evitare | **[B]** |

PROPOSTA: il gioco usa **solo bitmap nostri**; OpenGost (OFL) serve come riferimento di forme e, se serve, per il
manuale in PDF, con la licenza riportata nei crediti.

### 3.3 Come disegnare il nostro GOST bitmap

La griglia viene dalla norma: con **d = 1 pixel** le proporzioni del tipo Б cadono esatte (PROPOSTA).

| Font | Tipo | h (px) | d | Larghezza tipica | Spazio lettere | Spazio parole | Passo riga | Uso |
|---|---|---|---|---|---|---|---|---|
| `gost_b10` | Б diritto | 10 | 1 | 6 (5–9) | 2 | 6 | 17 | etichette del cockpit, menu |
| `gost_b10i` | Б inclinato | 10 | 1 | 6 | 2 | 6 | 17 | scritte delle carte, note |
| `gost_b7` | Б compresso | 7 | 1 | 4–5 | 1–2 | 4 | 12 | scale e targhette piccole |
| `gost_a14` | А diritto | 14 | 1 | 6–9 | 2 | 6 | 22 | titoli di pannello e di carta |
| `gost_cifre5` | — | 5 | 1 | 3 | 1 | — | 7 | numeri delle scale degli strumenti |

- **Inclinazione a 75°.** tan 15° ≈ 0,27: in un carattere alto 10 px la sommità si sposta di circa 2,7 px, cioè
  **un pixel ogni 4 righe** **[A]** (trigonometria).
- **Minuscole.** Tipo Б: c = 7/10 h, cioè 7 px su 10 **[A]** `[MN-GOST]`. Ascendenti all'altezza delle maiuscole,
  discendenti di 3 px (STIMA).
- **Accenti.** Sopra le minuscole entrano nei 3 px tra c e h; sopra le maiuscole serve 1–2 px di riga in più: si
  riserva nel passo di riga **[B]**.
- **Set minimo.** Latino maiuscolo e minuscolo, à è é ì ò ù À È É Ì Ò Ù, cifre, punteggiatura italiana « » ’ – —,
  segni tecnici (° ′ ″ ± × ÷ ≤ ≥ ⌀ №), più il cirillico per il falso cirillico e le diciture d'ambiente (§3.9).
- **Disegno.** Tratto di 1 px senza antialias; tondi a ottagono smussato; nessuna «grazia»; la O è un rettangolo
  arrotondato, non un cerchio **[B]**. La versione **incisa** per le targhette (§3.4) aggiunge l'ombra di 1 px
  (luce dall'alto a sinistra, `[688-25]` §5).

### 3.4 Serigrafie e targhette dei cockpit sovietici

- **Fonti scritte sullo stile** delle scritte di cabina e sulla norma di settore (OST 1) per le incisioni: **non
  trovate** **[B]**.
- **Quel che si sa** (dossier 02 §5.4): strumenti a fondo nero con scritte bianche **[M]**; scritte in cirillico,
  sigle tecniche (ИЛС, ПНП, КПП) **[M]**.
- **PROPOSTA d'aspetto** (da verificare su foto a licenza libera):
  - scritte bianche o crema in `gost_b7`/`gost_b10` sul colore del pannello, tutto maiuscolo;
  - **targhette a fondo nero** con bordo chiaro per i gruppi di comandi;
  - **strisce gialle e nere** o rosse per i comandi d'emergenza (eiezione, getto dei carichi);
  - coperchi rossi sugli interruttori protetti;
  - viti a testa piatta visibili ai quattro angoli dei pannelli, come i pannelli di 688 (`[688-25]` §1).

### 3.5 I colori dei pannelli

- **Il turchese.** Spiegazione corrente: meno abbagliamento e affaticamento passando dal cielo al cruscotto, buon
  contrasto con strumenti neri e spie rosse e gialle **[M]** `[TI-CAB]` `[MIGFLUG]`. Lo standard di cabina era
  dell'Istituto di medicina aeronautica; prima i cruscotti erano neri **[M]** `[TI-CAB]`.
- **Per aereo:** turchese su MiG-21, -23, -25, -31; grigio chiaro poi azzurro sul MiG-29; **blu-grigio scuro con una
  punta di verde** su Su-24, Su-25, Su-27 **[M]** `[MIGFLUG]` (già in dossier 02 §5.4 con **[B]**).
- **Valori RGB ufficiali: non trovati.** Riferimenti da modellismo: FS 25299 «molto vicino» al blu-verde moderno **[B]**
  `[FSC-COL]`; vernice AK «Russian Cockpit Turquoise» **[B]** `[AK-RC]`.
- **STIMA per la palette** (da tarare su foto): turchese chiaro ≈ (64, 176, 168); blu-grigio Sukhoi ≈ (96, 128, 136);
  nero degli strumenti ≈ (20, 22, 24) **[B]**.
- **PROPOSTA per il Prizrak.** Essendo un aereo d'attacco della «scuola Sukhoi» di fine anni '80 (dossier 01), il
  **blu-grigio verdastro** come base, con il **turchese** riservato ai pannelli laterali più vecchi: dà la storia
  dell'aereo (parti di serie riusate) e due materiali da distinguere.

### 3.6 Lo stile dei documenti militari

- **Gradi di segretezza in URSS**, dal più alto: «Особая папка» (cartella speciale), «Особой важности» (di
  particolare importanza), «Совершенно секретно» (segretissimo), «Секретно» (segreto), «ДСП» (per uso d'ufficio)
  **[M]** `[RUWP-GRIF]`. Diciture aggiuntive: «После прочтения уничтожить» (distruggere dopo la lettura), «Выписки
  не делать» (non fare estratti) **[M]** `[RUWP-GRIF]`.
- **Posizione del timbro** in alto a destra della prima pagina: è la regola della norma attuale (GOST R 7.0.97-2016);
  per i documenti sovietici è prassi probabile, senza fonte **[B]**. La riga «Экз. №» (esemplare n.) sotto il timbro:
  nessuna fonte, ma molto diffusa nelle riproduzioni **[B]**.
- **Macchine per scrivere.** «Ятрань» (Kirovograd), elettromeccanica, copia su licenza dell'Olympia **[A]**
  `[WP-YAT]`; «Москва» portatile, la più comune **[M]** `[ZOL-TW]`; i caratteri sono regolati dalla GOST 8854-75
  **[M]** `[SI-8854]`. Il KGB raccoglieva campioni di battitura delle macchine **[M]** `[HABR-TW]`.
- **PROPOSTA per i briefing** (visione §10.2):
  - foglio color carta da ciclostile (bianco sporco, leggermente grigio), margini larghi;
  - **macchina da scrivere** a passo fisso, 8×14 px, con difetti controllati: lettere un po' alte o basse (±1 px),
    nastro che si scarica (due livelli di nero), qualche «o» intasata **[B]**;
  - **timbro** in alto a destra in falso cirillico, inchiostro viola o rosso, ruotato di 2–5°, bordo doppio, stampa
    incompleta (retino) **[B]**;
  - «Esemplare № 2» sotto il timbro; numero di protocollo e data in basso a sinistra; firma a mano e grado;
  - correzioni a penna e sottolineature per le informazioni nuove (l'ordine di battaglia «vecchio o sbagliato» si
    vede dalle correzioni).

### 3.7 Lo stile delle carte dello Stato Maggiore

- **Colori** **[A]** `[SAMGTU]` `[TM30-548]`:
  - verde: boschi, giardini, arbusti;
  - blu: acque, paludi, ghiacciai;
  - marrone: rilievo (curve di livello) e sabbie;
  - arancione: strade asfaltate e città sopra i 50 000 abitanti (alle scale medie);
  - giallo: strade sterrate migliorate;
  - nero: tutto il resto, compresi reticolo e scritte.
  Le fonti occidentali parlano di tinte «pastello» **[M]** `[BL-MAP]`.
- **Curve di livello.** Equidistanza 0,02 della scala (10 m a 1:50 000, 20 m a 1:100 000); ogni quinta curva
  ingrossata **[A]** `[SAMGTU]`.
- **Fogli.** Nomenclatura dal milionesimo: N-36 (1:1 000 000), N-36-А (1:500 000), N-36-XII (1:200 000), N-36-41
  (1:100 000), N-36-41-А (1:50 000), N-36-41-А-а (1:25 000) **[A]** `[SAMGTU]` `[BL-MAP]`.
- **Reticolo.** Gauss-Krüger, reticolo chilometrico nero; quadrato di 2 cm alle scale 1:50 000–1:200 000; coordinate
  intere agli angoli e abbreviate altrove; a metà di ogni lato della cornice la nomenclatura del foglio vicino **[A]**
  `[SAMGTU]`.
- **Segretezza.** Scale fino a 1:500 000 libere; 1:200 000 «per uso d'ufficio»; più grandi, «Секретно» **[M]**
  `[BL-MAP]`.
- **Caratteri.** Il carattere fa parte del simbolo (dimensione e stile classificano città e fiumi); esempi di codici:
  Т-132 «topografico» (città), Д-432 «corsivo antico» (cittadine, fiumi navigabili), Р-131 «bastone» (quartieri)
  **[M]** `[DNAOP]`.
- **Riferimenti liberi.** US Army TM 30-548 *Soviet Topographic Map Symbols* (1958), dominio pubblico **[A]**
  `[TM30-548]`. *The Red Atlas* (Davies e Kent, 2017) non è libero, ma utile per lo stile **[A]** `[REDATLAS]`.
- **PROPOSTA per noi.** La carta di briefing è un foglio 1:200 000 (scala di lavoro dell'aviazione tattica, STIMA) con
  la cornice, la nomenclatura, il reticolo, i colori e le tinte pastello; sopra, la **carta di lavoro** del pilota con
  matite colorate (§3.8). Le scritte geografiche in `gost_b10i`; i nomi delle città in un nostro «topografico» che
  imita la gerarchia di stili.

### 3.8 Segni convenzionali tattici sovietici

- **Colori** **[A]** `[SAMGTU]` `[BO-RUS]`:
  - **forze proprie in rosso**; missili, artiglieria, difesa aerea e truppe speciali in nero;
  - **nemico in blu**, scritte comprese;
  - finte e falsi obiettivi in verde, con la lettera «Л»;
  - linea continua per lo stato attuale, tratteggio per le azioni pianificate.
  È **l'opposto della NATO** (amici blu, nemici rossi) **[A]**.
- **Scritte sulla carta di lavoro.** Carattere da disegno: diritto per titolo e firme, **inclinato a 75° per tutto
  il resto**; solo scritte orizzontali **[A]** `[SAMGTU]`.
- **Forme** (dalla simbologia russa attuale, derivata dalla sovietica) **[M]** `[BO-RUS]`: posti comando a
  bandierina (triangolo per battaglione, rettangolo per reggimento, coda di rondine per divisione); carro a rombo;
  contraerea con freccia verso l'alto; radar con un semicerchio davanti.
- **Non trovati:** i segni di aeroporto, sito SAM e radar isolato in un manuale degli anni '80 **[B]**. Proxy
  americani: DIA DDB-2680-41-78 (1978, cartaceo), TM 30-430 (1946) **[M]** `[UNL-TM30430]`.

### 3.9 Il falso cirillico leggibile in italiano

- **Funziona quasi solo in maiuscolo**; a chi legge il russo sembra sciocco **[A]** `[WP-FAUX]`.
- **Sostituzioni leggibili:** Я per R, И per N, Д per A, Ш per W, Ф per O, Ц per U **[M]** `[WP-FAUX]`.
- **Ambigue, da evitare:** Б (si legge B, G, 6), З (E o 3), Ч (Y o 4), П (N o H), Г (r), Ж (K o X) **[B]**
  `[WP-FAUX]`. Il rischio maggiore è con le **cifre** (З e Б come 3 e 6).
- **Regole per noi** (PROPOSTA; visione §12):
  1. Solo **titoli, timbri, copertine, targhette decorative**. Mai su dati, numeri, istruzioni, strumenti.
  2. Le lettere italiane più frequenti (A, E, I, O, S, T, L, C) restano latine; molte (A, E, O, C, T, K, M, H, X)
     esistono identiche in cirillico e danno già l'aria russa **[A]** (alfabeto).
  3. **Sostituzioni primarie: Я per R e И per N**; secondarie, solo nei titoli: Д per A, Ц per U, Ф per O (in
     parole lunghe).
  4. Al massimo **due sostituzioni per parola**, nessuna nelle parole di tre lettere o meno.
  5. Esempi: «SEGЯETISSIMO» (timbro), «PЯIZЯAK» (titolo), «ESEMPLAЯE №» (timbro). Da evitare «MISSIOИE»: la И
     dopo la I si confonde. Ogni parola si prova sulla tavola 2 (§7.6).
  6. Il segno **№** e le virgolette basse « » sono tipografia sovietica legittima anche in italiano: si usano
     ovunque **[B]**.
- **Cirillico vero** solo come ambiente (scritte sui mezzi, cartelli, voci di sottofondo), mai necessario per capire
  il gioco **[B]** (PROPOSTA).

### 3.10 Manifesti e grafica d'epoca

- **Riferimenti:** fotomontaggio di Klutsis e Rodčenko, costruttivismo, manifesti di propaganda **[M]** `[BOW-POST]`.
  Per gli anni '80: manifesti della DOSAAF e dell'aviazione, francobolli, copertine di *Крылья Родины* (rivista
  aeronautica), con colori piatti, rosso dominante, diagonali **[B]** (nessuna fonte specifica letta).
- **Stato giuridico.** Per Wikimedia Commons le opere sovietiche di enti statali pubblicate prima del 1954 sono
  pubbliche in Russia; negli USA solo quelle in pubblico dominio in Russia nel 1996 **[M]** `[WC-RU]`. Stemmi,
  bandiere e ordini ufficiali sono esclusi dal diritto d'autore (art. 1259 c. 6) **[A]** `[GK-1259]`.
- **PROPOSTA.** Nessun manifesto copiato. Il nostro uso: copertina e titolo (un aereo sfaccettato in diagonale su
  rosso e nero, testo in `gost_a14` e falso cirillico), le schermate di carriera (diplomi, attestati di classe), le
  decorazioni (che sono simboli ufficiali e si possono ridisegnare).

---

## 4. Il cockpit sovietico di fine anni '80, per l'aspetto

I dati tecnici (SEI-31, ILS-31, IPV, MFD del MiG-29M, KPP-SI e convenzione dell'orizzonte, unità, Rita/Almaz) sono in
dossier 02 §5. Qui solo ciò che serve a disegnare.

### 4.1 Disposizione tipica

- **MiG-29 e Su-27** (sistema SEI-31 comune) **[A]** `[AW-MIG29]` `[AW-SU27]` (via dossier 02):
  - HUD ILS-31 al centro in alto, sopra l'**IPV**, piccolo schermo a CRT per radar e IRST; l'IPV fa da «head-down
    display» per il Sole forte **[M]** `[RHS-M29]`;
  - attorno, strumenti tondi: velocità, altimetri barometrico e radar, Mach, orizzonte KPP, indicatore di
    navigazione, giri e temperature dei motori, carburante **[M]** `[RHS-M29]`;
  - l'indicatore dell'**SPO-15** (striscia di luci di settore e tipo di minaccia) e la striscia dell'**«Ekran»** per
    i guasti **[M]** `[RHS-M29]` `[AW-SU27]`.
  - Le posizioni esatte (sinistra, destra) degli strumenti non sono scritte in nessuna fonte letta **[B]**: servono
    disegni del manuale o foto (lacuna, §8).
- **Su-24M**: due posti affiancati; il monitor TV dell'attacco davanti al navigatore **[M]** (dossier 02 §1.2). Per
  noi, monoposto, quel monitor passa al pilota.
- **MiG-29M** (prove dal 1986): due MFD monocromatici a CRT con cornice di tasti, strumenti tondi solo di riserva
  **[M]** (dossier 02 §5.2). È il modello del cockpit del Prizrak (visione §7.3).

### 4.2 Strumenti, colori, indicatori

- Fondo nero, scritte e lancette bianche, unità metriche (km/h, m, m/s, kg) **[M/A]** (dossier 02 §5.4).
- Orizzonte KPP: **bianco sopra l'orizzonte, nero sotto**; sagoma che ruota; scala del rollio in basso **[M]**
  (dossier 02 §5.3). È il più «sovietico» degli strumenti: va disegnato con cura.
- Spie: rosse (pericolo), gialle (attenzione), verdi (stato) **[B]** (convenzione generale non riverificata).

### 4.3 HUD

- ILS-31 a CRT, 120 simboli o 60 simboli più un raster di 60 righe **[M]** (dossier 02 §5.1).
- **Colore del fosforo**: non trovato in fonte **[B]**. PROPOSTA: verde giallastro (fosforo tipo P43), rampa di 8
  gradini con alone di 1 px.
- **Simbologia**: nel reale le sigle sono in cirillico **[M]** (dossier 02 §5.1); la forma esatta dei simboli
  dell'ILS-31 non è stata trovata **[B]**. PROPOSTA: scale a nastro ai lati, numeri nel font fosforo, sigle italiane
  brevi con forme GOST (V velocità, H quota, M Mach, D distanza). Attenzione: in cirillico В si legge «V» e Н si
  legge «N»; da noi le lettere sono latine, quindi nessuna ambiguità.

### 4.4 Primi MFD a CRT

- Monocromatici, cornice di tasti, pagine **[M]** (dossier 02 §5.2).
- PROPOSTA d'aspetto: fosforo verde o ambra (uno per MFD, per distinguerli a colpo d'occhio), persistenza e scansione
  come il fosforo di 688 (`[688-25]` §9), etichette dei tasti scritte **sullo schermo** accanto al tasto, in
  `fosforo_5x7`.

### 4.5 Illuminazione notturna

- **Luce UV**: lampade sovietiche УФО-4 e ЛУФ-4 illuminavano scritte e scale a **vernice fluorescente** per salvare la
  visione notturna **[M]** `[LT-LUF4]`.
- **MiG-21**: luci diffuse rosse e bianche, retroilluminazione rossa **[B]** `[DCS-M21L]`. MiG-29 e Su-27: non
  trovato.
- **PROPOSTA:** palette notturna del cockpit (livello A, §2.9): pannello quasi nero blu-verde, scritte e lancette
  verde-giallo pallido (fluorescenza), spie attenuate, una luce diffusa rossa regolabile dal giocatore. L'HUD resta
  verde, attenuabile.

### 4.6 Un cockpit monoposto gestibile su 640×480 (PROPOSTA)

**Il principio.** Il giocatore fa il lavoro di pilota e navigatore (visione §17). Lo schermo deve dire sempre tre cose
senza cercare: **dove sto andando, chi mi vede, cosa ho armato**. Il resto si chiama a pagine.

**Griglia della vista principale** (640×480, STIMA da provare sulla tavola 3):

| Zona | Pixel | Contenuto | Fisso o a pagine |
|---|---|---|---|
| Vista esterna | 0–639 × 0–299 | mondo 3D, montante e arco del tettuccio | fisso |
| HUD | ≈ 200–439 × 40–239 | collimato al centro della vista | fisso (modi) |
| Cornice superiore del pannello | 0–639 × 300–311 | striscia «Ekran» con i messaggi di guasto, a sinistra; contatori di cartucce e carburante a destra | fisso |
| Strumenti di volo, a sinistra | 0–159 × 312–479 | KPP (orizzonte), velocità, quota barometrica e radar, variometro | fisso |
| MFD sinistro | 160–319 × 312–479 | schermo 128×112 con 5+5 tasti | a pagine: carta, navigazione, piano di volo |
| MFD destro / IPV | 320–479 × 312–479 | schermo 128×112 con tasti | a pagine: radar, TV/laser, armi |
| Minacce e firma, a destra | 480–639 × 312–479 | **SPO-15** in alto; **indicatore di firma** del Prizrak (§1.13 punto 6) sotto; spie e carico | fisso |

- **Indicatore di firma sovietico** (PROPOSTA): un quadrante a settori che mostra la RCS presentata a ciascun radar
  noto (dalla Beryoza e dal piano di volo), in stile strumento GOST, non un'astrazione da videogioco. Erede
  dell'indicatore di *F-19*.
- **Viste** (PROPOSTA):
  1. cockpit completo (sopra);
  2. **vista alta**: pannello abbassato, resta una striscia di 60 px con SPO-15, Ekran, velocità, quota, carburante
     (come i pannelli che si abbassano di *Falcon 3.0* **[M]** `[LIL-F3]`);
  3. **sensore a pieno schermo** (TV, radar) con i tasti dell'MFD ai bordi;
  4. **carta** a pieno schermo (la carta di lavoro, §3.7);
  5. sguardi laterali e indietro con il tettuccio, padlock;
  6. viste esterne (inseguimento, arma, bersaglio, tattica), come *F-19* e *F-117A*.
- **Cosa resta fisso in tutte le viste interne:** SPO-15, Ekran, velocità, quota, carburante, arma scelta.
- **Il cursore fa da etichetta** sugli strumenti e sui tasti, come in *F-15 III* (`[688-25]` §4).

---

## 5. Simbologia

### 5.1 Le nostre forze: segni convenzionali sovietici

- Proprie in **rosso**, nemico in **blu**, finte in verde, artiglieria e difesa aerea proprie in nero **[A]** (§3.8).
- Forme di aeroporti, SAM, radar: non trovate per gli anni '80 **[B]**. PROPOSTA: disegnarle nostre sul modello delle
  forme russe documentate `[BO-RUS]` e dei proxy di dominio pubblico (TM 30-548 per la cartografia), tenendo un
  catalogo con la fonte di ciascun segno.

### 5.2 Le forze nemiche: simbologia NATO dell'epoca

- **FM 101-5-1** (US Army, *Operational Terms and Graphics*): edizione del 31 marzo 1980 su archive.org **[A]**
  `[FM101-80]`; edizione del 21 ottobre 1985 citata ma **non trovata online** **[M]**. Nel 1980 il nemico, senza
  colori, si disegna a **doppia linea**; esplosioni amiche blu, nemiche rosse **[A]** `[FM101-80]`. Rimanda allo
  STANAG 2019 **[A]**.
- **APP-6** (prima edizione): promulgazione novembre 1984, ultima versione luglio 1986; parti distinte solo dal
  colore (blu o nero amici, rosso nemici, verde ostacoli, giallo NBC); in monocromia bordo singolo e doppio, o la sigla
  «EN» **[M]** `[WP-APP6]`.
- **Il rombo per l'ostile** e le cornici per affiliazione arrivano con MIL-STD-2525 (1994) e APP-6A (1999) **[M]**
  `[WP-APP6]`. Per il 1983–89: **rettangoli per tutte le unità**, colore o doppia linea per il nemico **[M]**.
- **Licenze.** I manuali dell'US Army sono opere del governo USA, di **pubblico dominio** **[A]** `[FM101-80]`. APP-6 è
  NATO UNCLASSIFIED senza licenza esplicita **[M]** `[WP-APP6]`. In ogni caso i simboli sono forme geometriche
  semplici; li ridisegniamo noi.

### 5.3 Come si combinano nel gioco (PROPOSTA)

- **Carta di lavoro sovietica** (briefing, navigazione, debriefing): tutto in convenzione sovietica, **NATO in blu**.
  È un rovesciamento visivo forte per chi conosce i simulatori occidentali, e coerente col lato del giocatore.
- **Documenti NATO intercettati o catturati** (schede d'intelligence, ordini di battaglia ricostruiti, visione §12):
  simboli NATO dell'epoca nei colori NATO (amici blu, cioè la NATO stessa; Patto in rosso), con un timbro di
  traduzione sovietico. Il giocatore vede il nemico come si vede lui.
- **Legenda sempre presente** sulle carte e una pagina del manuale dedicata, come le appendici dei colori di
  MicroProse (`[688-25]` §4).

---

## 6. L'audio d'epoca, in breve

### 6.1 Le schede

- **AdLib** (1987): chip Yamaha YM3812 (OPL2), 9 canali di sintesi FM a due operatori; primo standard di fatto
  dell'audio PC **[A]** `[WP-ADLIB]` `[VGMPF-OPL2]`.
- **Sound Blaster** (novembre 1989): OPL2 più un canale digitale a **8 bit mono**, riproduzione fino a 23 kHz,
  registrazione fino a 12 kHz **[A]** `[WP-SB]`. Nel 1992 aveva il 72 % del mercato **[M]** `[WP-DSR]`.
- **Sound Blaster Pro** (1991): stereo a 22,05 kHz (o 44,1 kHz mono), due OPL2; la Pro 2 passa all'**OPL3** **[A]**
  `[WP-SB]`. **Sound Blaster 16** (1992): audio a 16 bit **[A]** `[WP-SB]`.
- **Roland MT-32** e General MIDI per la musica dei titoli più ricchi **[A]** `[WP-MT32]`.

### 6.2 Cosa usavano i simulatori citati

| Titolo | Audio | Conf. |
|---|---|---|
| *F-19* | altoparlante, AdLib (dalla versione 435.04) | **[M]** `[DD-F19]` |
| *F-117A* | altoparlante («IBM sound»), AdLib, Roland; la Sound Blaster passa come AdLib | **[A]** `[F117-TS]`, **[M]** `[DD-F117]` |
| *Strike Commander* | MT-32 e General MIDI; parlato digitalizzato | **[B]** `[VOG-SC]` |
| *Falcon 3.0*, *F-15 III*, *Tornado*, *EF2000*, *Flanker* | non trovato | — |

### 6.3 Principi per il nostro audio (PROPOSTA, visione §14)

- **Musica** solo nei menu, nel briefing e nelle cerimonie, in FM OPL con **ymfm** (Aaron Giles, licenza BSD a 3
  clausole, nuclei per OPL2 e OPL3) **[A]** `[YMFM]`. In volo niente musica, come nei simulatori seri dell'epoca **[B]**.
- **Effetti** a qualità SB16 (16 bit, 44,1 kHz), ma **sintetizzati** e poveri di strati: turbina come somma di pochi
  toni legati ai giri più rumore filtrato, vento da velocità e incidenza, attuatori, toni di avviso. Un'opzione
  «Sound Blaster 1989» riduce a 8 bit e 11–22 kHz per l'atmosfera **[B]**.
- **Voci** in italiano (Rita, controllo da terra) passate in banda radio (300–3000 Hz), compressione e un po' di
  distorsione; Rita più pulita, dentro l'interfono **[B]**.
- **SPO-15** e toni d'aggancio come segnali sintetici puri: devono essere riconoscibili a occhi chiusi **[B]**.
- **Attenuazione del cockpit**: tutto ciò che è fuori passa per un passa-basso; Doppler e distanza sugli eventi
  esterni (esplosioni, flak) **[B]**.

---

## 7. Implicazioni per il gioco: guida di stile proposta

Tutto il §7 è **PROPOSTA** da verificare sulle tavole di prova.

### 7.1 Palette di riferimento (256 voci)

| Indici | Blocco | Contenuto | Trasformazioni ammesse |
|---|---|---|---|
| 0–15 | sistema | nero, bianco, grigi, 16 colori base per debug e testo d'emergenza | nessuna |
| 16–47 | cockpit | blu-grigio Sukhoi (8), turchese (8), nero strumenti e grigi (8), legno/bachelite e rossi delle maniglie (8) | palette notturna del cockpit |
| 48–63 | fosforo | verde HUD (8), ambra o verde MFD (8) | luminosità dell'HUD e degli MFD |
| 64–79 | spie e minacce | rosso, giallo, verde, bianco, ciascuno spento, medio, acceso, alone | lampeggi |
| 80–207 | scena | 8 rampe da 16: bosco, prato/campo, roccia/terra, sabbia/steppa, neve/ghiaccio, acqua, cemento/asfalto, metallo/vernici (aerei e mezzi) | colormap di luce e nebbia; filtri di sensore |
| 208–223 | fuoco | bianco-giallo-arancio-rosso-fumo | color cycling |
| 224–239 | cielo | 16 fasce del cielo e della foschia | ridefinite ogni minuto di gioco |
| 240–247 | carta | bianco carta, pastelli della carta (verde, blu, marrone, arancio, giallo), inchiostro viola e rosso del timbro | solo nelle schermate di carta |
| 248–255 | riservati | cursore, selezione, trasparenza, effetti | — |

- Le schermate di contorno (briefing, carriera) possono ridefinire 80–239 quando non c'è la scena 3D, come la carta in
  688 (`[688-25]` §5).
- Rampe disegnate secondo `[688-25]` §5 `[SLY-1]`; colormap costruite da script di pipeline (visione §15).

### 7.2 Famiglie di font da disegnare

| Famiglia | Misure | Uso | Base |
|---|---|---|---|
| **GOST tecnico** | `gost_b10`, `gost_b10i`, `gost_b7`, `gost_a14`, `gost_cifre5` | etichette, strumenti, menu, carte | GOST 2.304-81 (§3.3) |
| **Fosforo CRT** | 5×7 e 7×9 in matrice, stile generatore di caratteri | HUD, MFD, IPV, SPO-15 | forme GOST semplificate in matrice |
| **Macchina da scrivere** | 8×14 a passo fisso | briefing, ordini, rapporti | ispirata alle macchine sovietiche (§3.6), disegno nostro |
| **Stampino** | 16 e 24 px | casse, timbri, titoli di sezione | forme GOST a tratto largo, con i ponti dello stampino |
| **Falso cirillico** | variante di stampino e di `gost_a14` | titoli, timbri, copertine | regole della §3.9 |
| **Topografico** | 3–4 stili come nelle tabelle sovietiche | nomi sulle carte | gerarchia di `[DNAOP]` |

Tutte con lettere accentate italiane, « », №, e i segni tecnici (§3.3).

### 7.3 Griglia del cockpit

- Vista 640×300 sopra, pannello 640×180 sotto, divisa in 4 colonne da 160 px (§4.6).
- Schermi degli MFD 128×112 con cornice di 16 px per i tasti; HUD al centro della vista.
- Luce dall'alto a sinistra; viti e smussi di 1–2 px (`[688-25]` §8.1 punto 8).
- Due palette del cockpit: giorno e notte; passaggio graduale al crepuscolo.

### 7.4 Menu

- La scuola «luogo più grammatica» di `[688-25]` §6: un **luogo** sovietico per l'atmosfera (la sala di preparazione
  del reggimento, l'ufficio del comandante, l'aula per il «volo a piedi»), una **grammatica** fissa per i comandi.
- Pulsanti come **targhette metalliche** con scritta GOST incisa; stato attivo = spia accesa accanto (rossa o verde),
  disabilitato = targhetta piatta e scritta spenta (`[688-25]` §8.1).
- Colori dei titoli: rosso e crema; nessun blu nell'interfaccia sovietica, perché il blu è il nemico sulle carte.

### 7.5 Briefing, carte e debriefing

- **Briefing**: un fascicolo con copertina in cartoncino, timbro, fogli dattiloscritti (§3.6), foto di ricognizione in
  bianco e nero a retino (stampa d'agenzia), la carta 1:200 000 con la carta di lavoro sopra.
- **Pianificatore RCS** (visione §10.2): sulla carta di lavoro, la rotta a matita rossa, i cerchi delle minacce blu,
  le zone di rischio come **tratteggio** blu sempre più fitto (densità = probabilità di scoperta), coerente col
  disegno a mano.
- **Debriefing** (visione §10.3): la stessa carta con la rotta prevista a matita e quella volata a penna, la
  cronologia delle scoperte in margine, il voto da 2 a 5 scritto come nel «разбор полётов» (dossier 05), il filmato
  del sensore in un riquadro a fosforo.

### 7.6 Tavole di prova da produrre per prime

In ordine. Ogni tavola è un'immagine 640×480 a 256 colori generata dal codice, salvata con la sua palette.

1. **Palette e colormap.** Le 256 voci in griglia; le 8 rampe della scena con i 32 livelli di luce; le tabelle di
   nebbia per giorno, crepuscolo e notte; il Bayer 4×4 tra gradini.
2. **Font.** I sei font della §7.2 con un testo italiano con accenti, cifre e segni; i timbri in falso cirillico con
   le parole candidate (§3.9) da far leggere a chi non conosce il progetto.
3. **Cockpit di giorno.** La griglia della §4.6 con tutti gli strumenti fermi su valori realistici, una vista 3D
   semplice dietro.
4. **Cockpit di notte.** La stessa tavola con la palette notturna, l'HUD attenuato, una scena con Luna.
5. **Terreno.** Varco di Fulda dal DEM, tre rese a confronto (piatta, Gouraud, Gouraud con texture leggera) a giorno,
   crepuscolo, notte lunare, con la foschia da colormap.
6. **Sensori.** Lo stesso bersaglio in TV di giorno, in TV a bassa luminosità di notte, in termico «1989».
7. **Briefing.** Una pagina dattiloscritta con timbro, la carta 1:200 000 con reticolo e cornice, la carta di
   lavoro con rotta e minacce.
8. **Simboli.** Il catalogo dei segni sovietici e NATO dell'epoca, sulla carta, con la legenda.
9. **Effetti.** Una striscia di fotogrammi: lampo, esplosione col ciclo di palette, fumo a retino, bengala, flak.
10. **Fluidità.** Una scena animata a frame rate pieno con simulazione a passo fisso, interpolazione accesa e spenta
    (si giudica a occhio).
11. **Debriefing.** Rotta prevista e volata, cronologia, voto.

---

## 8. Lacune note

1. **Risoluzione in volo** di *F-117A*, *F-15 III*, *Strike Commander*, *Tornado*; quella alta di *EF2000*
   (640×400?). Modi grafici PC di *MiG-29 Fulcrum*.
2. **Tecnica di resa** di *F-15 III* (Gouraud o no) e terreno di *Tornado*.
3. **Interviste** sulla grafica di *Falcon 3.0*, *EF2000*, *Flanker*: non trovate. MobyGames e VOGONS non leggibili
   in automatico.
4. **Audio** di *Falcon 3.0*, *F-15 III*, *Tornado*, *EF2000*, *Flanker*; middleware di *Strike Commander*.
5. **Disposizione esatta** degli strumenti di MiG-29, Su-27, Su-24M (sinistra, destra, altezza): servono i disegni
   dei manuali o foto a licenza libera.
6. **Illuminazione notturna** di MiG-29 e Su-27; **colore del fosforo** dell'ILS-31.
7. **Valori RGB** dei colori dei pannelli: solo stime da modellismo.
8. **Stile delle serigrafie** di cabina e la norma di settore (OST 1) per le incisioni.
9. **Larghezze e forme del latino** nella GOST 2.304-81 (disegni 9–12 non esaminati); presenza dell'accento grave.
10. **Copyright delle norme GOST**: nessuna sentenza trovata.
11. **Timbri e «Экз. №»** nei documenti sovietici degli anni '80: posizione e forma da fonti primarie.
12. **Carattere delle macchine per scrivere** sovietiche: la GOST 8854-75 non è stata letta.
13. **Segni convenzionali sovietici** per aeroporti, SAM e radar negli anni '80; edizione 1983 dei segni topografici
    VTU non trovata online.
14. **FM 101-5-1 del 1985**: nessuna copia online; il testo di APP-6 (1986) non è stato letto.
15. **Grafica sovietica degli anni '80** (DOSAAF, riviste aeronautiche): nessuna fonte letta.

---

## 9. Bibliografia

Consultata il 30 ottobre 2026.

### Progetto
| Sigla | Fonte | URL o percorso |
|---|---|---|
| `[688-25]` | Dossier gemello, estetica delle schermate nei simulatori d'epoca | `/home/randolph/Claude/melchior-688/docs/ricerca/25_estetica_simulatori.md` e `25_note/` |
| `[F117-TS]` | MicroProse, *F-117A Stealth Fighter 2.0*, Technical Supplement for IBM (1991) | `pre_assets/f117/f117_tech_supp.pdf` |
| `[F117-MAN]` | MicroProse, *F-117A* manuale (OCR) | https://archive.org/stream/f117Astealthfightermanual/F-117AStealthFighter-Manual_djvu.txt |
| `[F15III-MAN]` | MicroProse, *F-15 Strike Eagle III* manuale (OCR) | https://archive.org/stream/microprose-f-15-strike-eagle-iii-manual/Microprose_F15_Strike_Eagle_III_Manual_EN_djvu.txt |
| `[SC-MAN]` | Origin, *Strike Commander* manuale | https://archive.org/details/StrikeCommanderManual |

### Simulatori
| Sigla | Fonte | URL |
|---|---|---|
| `[WP-F19]` | Wikipedia, *F-19 Stealth Fighter* | https://en.wikipedia.org/wiki/F-19_Stealth_Fighter |
| `[DD-F19]` | DOS Days, *F-19* | https://www.dosdays.co.uk/topics/Games/game_f19.php |
| `[WP-F117]` | Wikipedia, *F-117A Nighthawk Stealth Fighter 2.0* | https://en.wikipedia.org/wiki/F-117A_Nighthawk_Stealth_Fighter_2.0 |
| `[DD-F117]` | DOS Days, *F-117A* | https://dosdays.co.uk/topics/Games/game_f117.php |
| `[WP-F3]` | Wikipedia, *Falcon 3.0* | https://en.wikipedia.org/wiki/Falcon_3.0 |
| `[DD-F3]` | DOS Days, *Falcon 3.0* | https://dosdays.co.uk/topics/Games/game_falcon3.php |
| `[COMP141-F3]` | *Compute!* n. 141, *Falcon 3.0* | https://www.atarimagazines.com/compute/issue141/88_Falcon_30.php |
| `[COMP130]` | *Compute!* n. 130 | https://www.atarimagazines.com/compute/issue130/108_Iraq_attack_a_first.php |
| `[LIL-F3]` | Lilura, *Falcon 3.0* (2022) | https://lilura1.blogspot.com/2022/02/Falcon-3-1991-Flight-Sim.html |
| `[WP-F15III]` | Wikipedia, *F-15 Strike Eagle III* | https://en.wikipedia.org/wiki/F-15_Strike_Eagle_III |
| `[DD-F15III]` | DOS Days, *F-15 III* | https://dosdays.co.uk/topics/Games/game_f15se3.php |
| `[FDB-F15III]` | Far Dreamer's Blog, recensione di *F-15 III* | https://fardreamersblog.blogspot.com/2018/10/classic-pc-game-review-microproses-f-15.html |
| `[WP-SC]` | Wikipedia, *Strike Commander* | https://en.wikipedia.org/wiki/Strike_Commander |
| `[FS-SC]` | F. Sanglard, «Reverse Engineering Strike Commander» | https://fabiensanglard.net/reverse_engineering_strike_commander/ |
| `[FS-SCA]` | F. Sanglard, architettura di *Strike Commander* | https://fabiensanglard.net/reverse_engineering_strike_commander/strike_commander_architecture.php |
| `[FS-POD]` | F. Sanglard, podcast con gli sviluppatori di *Strike Commander* | https://fabiensanglard.net/sc_podcast/ |
| `[COMP157]` | *Compute!* n. 157, *Strike Commander* | https://www.atarimagazines.com/compute/issue157/103_REVIEWS_STRIKE_COMMANDER.php |
| `[WP-TOR]` | Wikipedia, *Tornado* (1993) | https://en.wikipedia.org/wiki/Tornado_(1993_video_game) |
| `[COMP-TOR]` | *Compute!* n. 162, *Tornado* | https://www.atarimagazines.com/compute/issue162/108_Tornado.php |
| `[CSAR-TOR]` | C. J. Coulson, *Tornado* AGA (1994) | https://ftp.fau.de/mirrors/aminet/docs/rview/TornadoAGA.txt |
| `[WP-EF2K]` | Wikipedia, *EF2000* | https://en.wikipedia.org/wiki/EF2000_(video_game) |
| `[CS-EF2K2]` | CombatSim, *EF2000* v2 | https://www.combatsim.com/printer.php?action=review&id=397&page=1 |
| `[OPG-EF2K]` | Old PC Gaming, *EF2000* | https://oldpcgaming.net/ef2000-review/ |
| `[WP-FLK]` | Wikipedia, *Su-27 Flanker* | https://en.wikipedia.org/wiki/Su-27_Flanker_(video_game) |
| `[CS-FLK]` | CombatSim, *Su-27 Flanker* | http://www.combatsim.com/review.php?id=390 |
| `[LIL-FLK]` | Lilura, *Su-27 Flanker* (2022) | https://lilura1.blogspot.com/2022/03/Su-27-Flanker-IBM-PC-MS-DOS-1996-Eagle-Dynamics.html |
| `[WP-ATF]` | Wikipedia, *Jane's ATF* | https://en.wikipedia.org/wiki/Jane%27s_ATF |
| `[VOG-ATF]` | VOGONS, prestazioni di *ATF* (solo estratto) | https://www.vogons.org/viewtopic.php?p=1132750 |
| `[WP-M29F]` | Wikipedia, *MiG-29 Fulcrum* (1990) | https://en.wikipedia.org/wiki/MiG-29_Fulcrum_(1990_video_game) |
| `[WP-M29M]` | Wikipedia, *MiG-29M Super Fulcrum* | https://en.wikipedia.org/wiki/MiG-29M_Super_Fulcrum |
| `[HOTU-M29]` | Home of the Underdogs, *MiG-29* (solo estratto) | https://homeoftheunderdogs.net/game.php?id=2176 |

### Tecnica di resa
| Sigla | Fonte | URL |
|---|---|---|
| `[DOOM-CM]` | Doom Wiki, COLORMAP | https://doomwiki.org/wiki/COLORMAP |
| `[DOOM-PAL]` | Doom Wiki, PLAYPAL | https://doomwiki.org/wiki/PLAYPAL |
| `[DOOM-LD]` | Doom Wiki, Light diminishing | https://doomwiki.org/wiki/Light_diminishing |
| `[ABR-BB]` | M. Abrash, *Graphics Programming Black Book* (1997, libero dal 2001) | https://github.com/jeffpar/abrash-black-book/ |
| `[HECK-TEX]` | C. Hecker, «Perspective Texture Mapping, Part II», *Game Developer* (1995) | https://www.chrishecker.com/images/9/97/Gdmtex2.pdf |
| `[GD-PTM]` | GameDev.net, «Perspective Corrected Texture Mapping» | https://archive.gamedev.net/archive/reference/articles/article331.html |
| `[WP-OD]` | Wikipedia, Ordered dithering | https://en.wikipedia.org/wiki/Ordered_dithering |
| `[JY-DITH]` | J. Yliluoma, «Arbitrary-palette positional dithering algorithm» | https://bisqwit.iki.fi/story/howto/dither/jy/ |
| `[30FPS-JY]` | 30fps.net, «Revisiting Yliluoma's ordered dither algorithm» | https://30fps.net/pages/revisiting-yliluoma-2/ |
| `[WP-VS]` | Wikipedia, Voxel Space | https://en.wikipedia.org/wiki/Voxel_Space |
| `[VS-MACKE]` | S. Macke, Voxel Space (MIT) | https://github.com/s-macke/VoxelSpace |
| `[DEBOER]` | W. H. de Boer, «Fast Terrain Rendering Using Geometrical MipMapping» (2000) | https://www.flipcode.com/archives/article_geomipmaps.pdf |
| `[GAF-TS]` | G. Fiedler, «Fix Your Timestep!» | https://gafferongames.com/post/fix_your_timestep/ |
| `[JJ-TS]` | JamJar, ciclo di gioco a passo fisso | https://jamjar.readthedocs.io/en/latest/Architecture/game_loop/ |
| `[GD-WRAP]` | GameDev.net, passo fisso e salti | https://gamedev.net/forums/topic/642609-39fixed-timestep39-wrap-around-problem/5058839/ |
| `[PCGPE-VGA]` | Boone, «Programming the VGA Registers» (1994) | https://bearstrong.net/tekst97/data/programmering/pcgpe10/vgaregs/ |
| `[SLY-1]` | R. Schlitter, «Pixelblog 1 – Color Palettes» | https://www.slynyrd.com/blog/2018/1/10/pixelblog-1-color-palettes |
| `[LAM-BA3D]` | A. LaMothe, *Black Art of 3D Game Programming* (Waite Group, 1995): consultato solo nel catalogo | https://en.wikipedia.org/wiki/Andr%C3%A9_LaMothe |
| `[GEBB]` | F. Sanglard, *Game Engine Black Book: DOOM* (2018): non letto, citato per completezza | https://fabiensanglard.net/gebbdoom/ |

### GOST, caratteri, documenti, carte
| Sigla | Fonte | URL |
|---|---|---|
| `[MN-GOST]` | GOST 2.304-81, testo su meganorm | https://meganorm.ru/Data1/6/6298/index.htm |
| `[SI-GOST]` | GOST 2.304-81, scheda | https://files.stroyinf.ru/Index/34/34958.htm |
| `[NSTU]` | NSTU, dispensa sui caratteri da disegno | https://dispace.edu.nstu.ru/didesk/file/get/326471 |
| `[ROY-ISO]` | Roymech, lettering ISO 3098 | https://www.roymech.co.uk/Useful_Tables/Drawing/Lettering.html |
| `[GK-1259]` | Codice civile russo, art. 1259 | https://legalacts.ru/kodeks/GK-RF-chast-4/razdel-vii/glava-70/statja-1259/ |
| `[NORMACS]` | Normacs, diritti sulle norme (2018) | https://www.normacs.info/news/57722 |
| `[OGOST]` | OpenGost fonts (OFL) | https://codeberg.org/nadevko/opengostfonts |
| `[SUSE-OG]` | openSUSE fontinfo, OpenGost Type B | https://fontinfo.opensuse.org/fonts/OpenGostTypeBRegular.html |
| `[OSIF]` | osifont | https://github.com/hikikomori82/osifont |
| `[LCAD]` | LibreCAD, font | https://docs.librecad.org/en/latest/appx/fonts.html |
| `[TI-CAB]` | TechInsider, perché le cabine sovietiche sono blu-verdi (2023) | https://www.techinsider.ru/editorial/1617125-pochemu-kabiny-sovetskih-samoletov-vsegda-sine-zelenye/ |
| `[MIGFLUG]` | MiGFlug, colore dei cockpit MiG | https://migflug.com/afterburner/fr/couleur-du-cockpit-du-mig-21-vert-turquoise/ |
| `[FSC-COL]` | FineScale, colori dei cockpit russi | https://forum.finescale.com/t/russian-cockpit-colors/131370 |
| `[AK-RC]` | AK Interactive, Russian Cockpit Turquoise | https://wheelswingshobbies.com/akirc980-ak-interactive-real-colors-russian-cockpit-torquoise-17ml/ |
| `[LT-LUF4]` | Lamptech, lampada UV LUF-4 | https://lamptech.co.uk/Spec%20Sheets/D%20MC%20Svetotekhnika%20LUF4.htm |
| `[DCS-M21L]` | Forum DCS, luci del MiG-21 | https://forum.dcs.world/topic/210677-mig-21-redwhite-flood-lights-not-functioning-ab-effects-barely-noticeable |
| `[RHS-M29]` | RHS wiki, MiG-29 (IPV, Ekran, SPO-15) | https://rhsmods.org/w/mig29 |
| `[AW-MIG29]` | airwar.ru, MiG-29 | http://www.airwar.ru/enc/fighter/mig29.html |
| `[AW-SU27]` | airwar.ru, Su-27 | http://www.airwar.ru/enc/fighter/su27.html |
| `[RUWP-GRIF]` | Wikipedia russa, Гриф секретности | https://ru.wikipedia.org/wiki/Гриф_секретности |
| `[WP-YAT]` | Wikipedia, Yatran (macchina per scrivere) | https://en.wikipedia.org/wiki/Yatran_(typewriter) |
| `[ZOL-TW]` | R. Zolotarev, macchine per scrivere sovietiche | https://romanzolotarev.com/typewriter.html |
| `[SI-8854]` | GOST 8854-75, scheda | https://files.stroyinf.ru/ (ricerca «ГОСТ 8854-75») |
| `[HABR-TW]` | Habr, campioni di battitura | https://habr.com/ru/post/477220 |
| `[SAMGTU]` | SamGTU, manuale di topografia militare | https://military.samgtu.ru/uploads/study_guides/up_motostrelk_podrazdelenii/voennaya_topografia.doc |
| `[BL-MAP]` | British Library, cartografia militare sovietica | https://www.bl.uk/stories/blogs/posts/soviet-military-mapping-of-the-cold-war-era |
| `[TM30-548]` | US Army, TM 30-548 *Soviet Topographic Map Symbols* (1958) | https://archive.org/details/TM30-548 |
| `[DNAOP]` | dnaop, tabelle dei caratteri cartografici | https://dnaop.com/html/30176_12.html |
| `[REDATLAS]` | Davies, Kent, *The Red Atlas* (2017), recensione | https://discovery-pp.ucl.ac.uk/id/eprint/10085495/9/Roth%20Ey_Red%20Atlas-KRE-RR2.pdf |
| `[BO-RUS]` | Battle Order, carte e simboli russi | https://www.battleorder.org/post/rus-maps |
| `[UNL-TM30430]` | UNL, TM 30-430 (1946) | https://digitalcommons.unl.edu/dodmilintel/29 |
| `[WP-FAUX]` | Wikipedia, Faux Cyrillic | https://en.wikipedia.org/wiki/Faux_Cyrillic |
| `[BOW-POST]` | Bowdoin, *Constructing Revolution* (2018) | https://www.bowdoin.edu/art-museum/exhibitions/2018/soviet-propoganda-posters.html |
| `[WC-RU]` | Wikimedia Commons, regole per la Russia | https://commons.wikimedia.org/wiki/Commons:Copyright_rules_by_territory/Russia |

### Simbologia NATO
| Sigla | Fonte | URL |
|---|---|---|
| `[FM101-80]` | US Army, FM 101-5-1 *Operational Terms and Graphics* (1980) | https://archive.org/details/operationalterms00unse |
| `[WP-APP6]` | Wikipedia, NATO Joint Military Symbology | https://en.wikipedia.org/wiki/NATO_Joint_Military_Symbology |

### Audio
| Sigla | Fonte | URL |
|---|---|---|
| `[WP-ADLIB]` | Wikipedia, AdLib | https://en.wikipedia.org/wiki/AdLib |
| `[VGMPF-OPL2]` | VGMPF, OPL2 | https://www.vgmpf.com/Wiki/index.php?title=OPL2 |
| `[WP-SB]` | Wikipedia, Sound Blaster | https://en.wikipedia.org/wiki/Sound_Blaster |
| `[WP-DSR]` | Wikipedia, Digital sound revolution | https://en.wikipedia.org/wiki/Digital_sound_revolution |
| `[WP-MT32]` | Wikipedia, Roland MT-32 | https://en.wikipedia.org/wiki/Roland_MT-32 |
| `[VOG-SC]` | VOGONS, MT-32 e GM in *Strike Commander* (estratto) | https://www.vogons.org/viewtopic.php?p=594218 |
| `[YMFM]` | A. Giles, ymfm (BSD 3 clausole) | https://github.com/aaronsgiles/ymfm |
