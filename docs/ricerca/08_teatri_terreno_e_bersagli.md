# 08 — Teatri: terreno, copertura del suolo e bersagli, 1983–1989 (dossier per «Prizrak»)

> Ambito: i dati geografici e i bersagli dei tre teatri del gioco. Fonti libere del terreno (modelli di elevazione,
> batimetria, copertura del suolo, idrografia, strade, abitati) e come riportarle agli anni '80; carte d'epoca
> sovietiche e NATO, come fonte e come ispirazione grafica; per ogni teatro un riquadro proposto, le basi di partenza
> sovietiche, le rotte plausibili, il rilievo e un catalogo di bersagli credibili per il 1983–89; la vertical slice
> del varco di Fulda nel 1986 con le missioni di prova; la pipeline dei dati per il motore. Compilato: 30 ottobre 2026.
> Riferimenti alla visione: §4, §10, §11, §16 di `docs/00_VISIONE.md`. Non ripete i dossier precedenti: radar, SAM e
> loro siti noti stanno nel 04 (§1.2, §2, §4.2, §5), l'ordine di battaglia sovietico e gli scenari nel 05 (§1.4–1.6,
> §2, §7). Il metodo della pipeline viene dal progetto gemello 688 (`melchior-688/docs/02_pipeline_dati.md`).

---

## 0. Convenzioni e avvertenze

**Unità.** km, m, m², t, MB/GB. Coordinate in gradi decimali WGS84 (latitudine nord, longitudine est; ovest negativa).

**Confidenza** (marcata accanto a ogni dato):
- **[A]** alta: fonte primaria o ufficiale, due fonti indipendenti concordi, oppure misura fatta in questa sessione su
  dati ufficiali (vedi sotto).
- **[M]** media: una sola fonte affidabile (storie di reparto, usarmygermany.com, Wikipedia con fonti, cataloghi),
  oppure conoscenza consolidata non riverificata in questa sessione.
- **[B]** bassa: stima, fonte debole (forum, blog), fonti in conflitto, oppure posizione approssimata.

**STIMA** = valore proposto per il gioco. **PROPOSTA** = scelta di design. **CALCOLO** = numero ricavato da me in
questa sessione (distanze ortodromiche, nomenclatura dei fogli, statistiche del rilievo).

**Coordinate.** Salvo diversa indicazione vengono da Nominatim/OpenStreetMap `[NOM]`, interrogato il 30/10/2026.
Indicano la posizione **odierna** dell'oggetto (pista, ponte, villaggio). Quando l'oggetto esisteva già nel 1986 nello
stesso posto, la posizione è **[A]**; l'esistenza e il ruolo nel 1986 hanno una marca separata. Le basi militari
sono date al centro dell'aerodromo, non al singolo hangar. Quando la fonte dà solo il paese vicino lo scrivo.

**Misure fatte in questa sessione** `[VERIF]`: richieste HEAD sui bucket pubblici del Copernicus DEM (dimensioni dei
tasselli e tasselli mancanti); quattro tasselli GLO-90 del riquadro di Fulda (15 MB in tutto) per le statistiche del
rilievo (§4.2). Nessun altro dataset scaricato.

**Sigle delle fonti** tra parentesi quadre, es. `[CLC-COV]`. Elenco con URL nella §7.

---

## 1. Fonti del terreno e della copertura del suolo

### 1.1 Modelli digitali di elevazione (terra)

| Dataset | Risoluzione | Copertura | Epoca dei dati | Licenza | Accesso scriptabile | Conf. |
|---|---|---|---|---|---|---|
| **Copernicus DEM GLO-30** | 1″ (≈30 m) | mondo | TanDEM-X 2011–2015 | libera, con attribuzione | bucket `s3://copernicus-dem-30m` (eu-central-1, senza account, COG); CDSE (S3 e OData, account gratuito) | [A] `[CDSE-DEM]` `[AWS-DEM]` |
| **Copernicus DEM GLO-90** | 3″ (≈90 m) | mondo | 2011–2015 | libera | `s3://copernicus-dem-90m` | [A] `[AWS-DEM]` |
| Copernicus EEA-10 | 10 m | 39 paesi europei | 2011–2015 | solo utenti autorizzati (licenza ESA) | — | [A] `[CDSE-DEM]` |
| **SRTM 1″ / NASADEM** | ≈30 m | **60°N–56°S** | febbraio 2000 | dati NASA senza restrizioni | LP DAAC / Earthdata (account gratuito) | [A] copertura `[LPDAAC-CMP]`; [M] licenza |
| **ASTER GDEM v3** | 1″ | 83°N–83°S | 2000–2013 (stereo ottico) | nessuna restrizione d'uso | LP DAAC | [M] `[ASTER-UG]` `[LPDAAC-CMP]` |
| FABDEM / FathomDEM | 1″ | mondo | Copernicus senza alberi ed edifici | **CC BY-NC-SA 4.0** (non commerciale) | Zenodo / Fathom | [M] `[FABDEM]` |
| Kartverket DTM 10 (Norvegia) | 10 m | Norvegia | rilievi recenti | CC BY 4.0 | Geonorge | [M] `[KV-DTM10]` |
| ArcticDEM | 2–32 m | sopra 60°N | 2009–2017 (stereo) | libera con citazione | PGC | [B] (non verificata in sessione) |

Dettagli verificati sul Copernicus DEM:
- **Formato** GeoTIFF float32 (DGED) o DTED int16; tasselli 1° × 1°; quote sul geoide **EGM2008** (EPSG:3855) **[A]**
  `[CDSE-DEM]`. Il mare non ha tasselli: si assume quota 0 **[A]** `[AWS-DEM]`.
- **Attribuzione** obbligatoria: «© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under
  COPERNICUS by the European Union and ESA; all rights reserved» **[A]** `[CDSE-DEM]`.
- **Paesi esclusi a 30 m.** Fino al 2023 GLO-30 non era libero su Armenia, Azerbaigian e Moldavia. La release
  **2023_1** (dicembre 2023) li ha liberati **[A]** `[CDSE-DEM]` `[OT-DEM]`. Il bucket AWS contiene invece la release
  **2021**, senza quei tasselli **[A]** `[AWS-DEM]`. Verifica del 30/10/2026: mancano a 30 m `N38 E046` (Tabriz e
  Aras), `N39 E044` (Ararat, Nakhchivan) e `N40 E043` (Kars–Gyumri); a 90 m ci sono **[A]** `[VERIF]`. Per il teatro
  sud serve quindi la release 2023_1 dal Copernicus Data Space Ecosystem.
- **Dimensioni** misurate `[VERIF]` **[A]**: tassello GLO-30 da 16 MB (N69 E018, Troms, molto mare) a 45 MB (N32 E048,
  Khuzestan); tipico 20–40 MB. Tassello GLO-90: 2–5 MB.

**SRTM contro Copernicus per gli anni '80.** SRTM (febbraio 2000) è più vicino all'epoca di 11–15 anni **[A]**: non
vede i laghi artificiali riempiti dopo il 2000 (Karkheh, Karun-3, Gotvand in Iran), né l'avanzamento delle miniere a
cielo aperto. Ma non copre sopra 60°N **[A]** `[LPDAAC-CMP]`: tutto il fianco nord (Troms, Finnmark, Kola) resta
fuori. PROPOSTA: Copernicus come base ovunque; SRTM come correzione locale dove un invaso o una cava sono successivi
al 2000; per il nord il Copernicus (o il DTM 10 norvegese).

**Superficie o terreno nudo.** Copernicus è un modello di **superficie** (DSM): include chiome degli alberi ed edifici
**[A]** `[CDSE-DEM]` `[FABDEM]`. Per il volo a bassa quota è un vantaggio solo in parte: il pilota deve evitare le
chiome, ma il motore deve sapere dov'è il suolo per i crateri, i veicoli e le ombre radar. FABDEM toglie alberi ed
edifici, ma la licenza **non commerciale** e lo *share-alike* lo rendono rischioso per un gioco **[M]** `[FABDEM]`.
PROPOSTA: tenere il DSM e sottrarre un'altezza della chioma per classe di copertura (es. 20 m per bosco di conifere,
STIMA), così il suolo ricostruito e la chioma restano coerenti con la carta della copertura del 1990.

### 1.2 Batimetria (Baltico, Mare del Nord e di Norvegia, Mar Nero, Golfo)

Metodo e licenze già verificati nel progetto 688 `[688-PIPE]`:
- **EMODnet Bathymetry DTM**, 1/16′ (≈115 m), CC BY 4.0, servizio WCS; copre i mari europei fino a 43°E (Baltico,
  Mare del Nord, Barents meridionale, Mar Nero) e contiene anche le quote di terra **[A]** `[688-PIPE]`.
- **ETOPO 2022**, 15″ (≈460 m), NOAA, uso libero, via ERDDAP **[A]** `[688-PIPE]` `[ETOPO]`.
- **GEBCO** (griglia annuale a 15″) per il **Golfo Persico** e il Mare di Oman, fuori da EMODnet **[M]** `[GEBCO]`.
- Attenzione al WCS di EMODnet: niente georeferenziazione nel GeoTIFF restituito e errori 500 sulle richieste grandi;
  scaricare a tasselli **[A]** `[688-PIPE]`.

Per un aereo la batimetria serve poco (navi, sottomarini nei fiordi, colore dell'acqua). Basta ETOPO o GEBCO ovunque,
EMODnet dove la costa è complessa (fiordi norvegesi, stretti danesi e turchi). PROPOSTA.

### 1.3 Copertura del suolo

| Dataset | Risoluzione | Epoca | Copertura | Licenza | Conf. |
|---|---|---|---|---|---|
| **CORINE Land Cover 1990** (CLC1990) | 100 m raster; vettore con unità minima 25 ha | immagini Landsat-5 **1986–1998** | **28 paesi**; vedi sotto | Copernicus, libera | [A] `[CLC90]` `[CLC-COV]` |
| CLC 2000…2018 | 100 m / 25 ha | 2000–2018 | 39 paesi (anche NO, SE, FI, UK) | libera | [A] `[CLC-COV]` |
| **GLC_FCS30D** | 30 m | **1985, 1990, 1995**, poi annuale fino al 2022 | mondo, 35 sottoclassi | CC BY 4.0 | [M] `[GLCFCS]` |
| ESA CCI Land Cover | 300 m | annuale dal **1992** | mondo | uso commerciale solo previa approvazione del progetto | [A] licenza `[CCI-LIC]` |
| ESA WorldCover | 10 m | 2020, 2021 | mondo | CC BY 4.0 | [M] `[WC]` |
| JRC Global Surface Water | 30 m | mensile dal **marzo 1984** al 2021 | mondo | gratuita senza restrizioni (verificare per la v1.4) | [M] `[GSW]` |
| GHSL (edificato) | 30–100 m | epoche dal 1975 a passi di 5 anni | mondo | aperta (CE) | [M] `[GHSL]` |

**CLC1990 paese per paese** (tabella ufficiale v2020_20u1) **[A]** `[CLC-COV]`:
- **inclusi**: Germania (anche l'ex RDT), Belgio, Paesi Bassi, Danimarca, **Turchia**, Italia, Polonia, Rep. Ceca,
  Estonia, Lettonia, Lituania e altri (28 in tutto);
- **esclusi**: **Norvegia**, Svezia, Finlandia, Regno Unito, Svizzera, Islanda; Russia e Iran sono fuori dall'area CLC.

Conseguenze per i teatri:
- **Europa centrale e Danimarca**: CLC1990 è la fonte giusta, quasi coeva (immagini 1986–1998) **[A]**.
- **Turchia**: CLC1990 c'è **[A]** `[CLC-COV]`.
- **Norvegia, Kola, Iran, Golfo**: GLC_FCS30D 1985 o 1990 a 30 m **[M]**. Accuratezza complessiva dichiarata 80,9%
  sulle 10 classi di base **[M]** `[GLCFCS]`. Peso dell'intero archivio 135,8 GB: si scaricano solo i tasselli utili
  **[M]** `[GLCFCS]`.
- **WorldCover** solo con cautela: è del 2020–21 e mostra città, parchi eolici e solari, invasi e disboscamenti
  successivi. Utile per la nitidezza dei bordi (10 m), non per lo stato del 1986. PROPOSTA.
- **ESA CCI** da evitare nel prodotto: la licenza chiede l'approvazione per l'uso commerciale **[A]** `[CCI-LIC]`.

### 1.4 Idrografia

- **Fiumi e coste**: OpenStreetMap (ODbL) per i tracciati; i grandi fiumi sono stabili dagli anni '80 **[M]**.
- **Laghi e invasi**: JRC Global Surface Water dal 1984 mostra **quando** un invaso compare **[M]** `[GSW]`. Il
  database GRanD dà l'anno di costruzione delle dighe, ma la licenza v1 è **non commerciale** e vieta la
  redistribuzione **[M]** `[GRAND]`: usarlo solo come consultazione in pipeline, non distribuirne i dati.
- **Carte d'epoca** (§2) per verificare i casi dubbi.

### 1.5 Strade e ferrovie

**OpenStreetMap** è la base: completo, ODbL (attribuzione e condivisione dei derivati del database) **[A]** `[OSM-LIC]`.
Estratti Geofabrik (dimensioni del 30/10/2026) **[A]** `[GEOFAB]`:

| Estratto | .osm.pbf | Estratto | .osm.pbf |
|---|---|---|---|
| Germania | 4,5 GB | Norvegia | 1,3 GB |
| Hessen | 331 MB | Danimarca | 473 MB |
| Thüringen | 152 MB | Turchia | 621 MB |
| Baviera | 816 MB | Iran | 219 MB |
| Renania-Palatinato | 261 MB | Federazione russa | 3,9 GB |
| Belgio | 665 MB | Azerbaigian / Armenia | 45 / 50 MB |
| Paesi Bassi | 1,3 GB | Stati del Golfo (GCC) | 244 MB |

**Ricostruire la rete del 1986** (PROPOSTA, in ordine di costo):
1. **Filtro di classe**: tenere `motorway`, `trunk`, `primary`, `secondary`, `railway=rail`; scartare il resto fuori
   dai riquadri delle missioni.
2. **Filtro di data**: OSM ha `start_date`/`opening_date` solo su una parte delle strade **[M]**. La cronologia di OSM
   parte dal 2007 e non aiuta per gli anni '80 **[A]**.
3. **Liste di aperture** per le opere grandi (autostrade, alta velocità, ponti), da Wikipedia e dai gestori: esempio
   della A66 nella §4.4 **[A]** `[DEWIKI-A66]`.
4. **Carte d'epoca** per il controllo finale nei riquadri delle missioni (§2).
5. **OpenHistoricalMap** per i casi già mappati da altri `[OHM]` **[M]**.

### 1.6 Centri abitati e foreste

- **Edificato**: GHSL a passi di 5 anni dal 1975 dà l'impronta di 1985 o 1990 **[M]** `[GHSL]`; CLC1990 dà le classi
  urbane in Europa **[A]**. Gli edifici singoli si prendono da OSM solo nei centri dei bersagli e si sfoltiscono
  dove GHSL 1985 dice «non edificato». PROPOSTA.
- **Foreste**: CLC1990 (latifoglie, conifere, misti) **[A]**; GLC_FCS30D 1985/1990 fuori dall'area CLC **[M]**. Le
  serie di perdita forestale globali partono dal 2000 e non servono **[M]**.

### 1.7 Che cosa è cambiato dal 1983–89 e come correggerlo

| Teatro | Cambiamento dopo l'epoca | Data | Conf. | Correzione |
|---|---|---|---|---|
| Germania | Confine interno: recinzioni, fascia di controllo, torri, zona proibita di 5 km dal lato RDT | smantellato 1990 | [A] | aggiungere; il tracciato del «Grünes Band» in OSM segue la vecchia fascia [M] |
| Germania | A66 Schlüchtern–Fulda | 1994–2014 | [A] `[DEWIKI-A66]` | togliere (§4.4) |
| Germania | Alta velocità Hannover–Würzburg: Fulda–Würzburg in servizio dal maggio 1988, Kassel–Fulda dal 1991; cantieri dal 1981 | 1988/1991 | [A] `[WIKI-NBS]` | nel 1986: cantiere, gallerie in scavo |
| Germania | Autostrade dell'unificazione nell'ex RDT (A71, A73, A38, A20) e potenziamenti della A4 | anni '90–2000 | [A] | togliere sul lato RDT |
| Germania | Aeroporto di Francoforte: pista 18 «Startbahn West» | aprile 1984 | [M] | presente dal 1984 |
| Germania | Basi chiuse e riconvertite (Mutlangen residenziale, Hahn civile) | 1990–2000 | [A] `[DEWIKI-MUT]` | ricostruire dalle carte e foto d'epoca |
| Germania | Parchi eolici e solari | dagli anni '90 | [A] | togliere tutti gli oggetti di quel tipo |
| Germania (Werra) | Discarica di potassa «Monte Kali» a Heringen (50,9059; 9,9908) cresciuta molto | in corso | [M] | abbassare la quota locale (lacuna sulla quota del 1986) |
| Danimarca | Ponte del Grande Belt; ponte dell'Øresund | 1998; 2000 | [A] | togliere |
| Norvegia | Ponte di Hålogaland (Narvik); galleria e strada Lofast | 2018; 2007 | [A]/[M] | togliere |
| Norvegia | Diga e centrale di Alta | 1987 | [M] | invaso presente solo dal 1987 |
| Turchia | Ponte Fatih Sultan Mehmet (secondo ponte sul Bosforo) | luglio 1988 | [A] | presente solo dal 1988 |
| Turchia | Terzo ponte sul Bosforo; ponte 1915 sui Dardanelli; Marmaray | 2016; 2022; 2013 | [A] | togliere |
| Turchia | Invaso di Atatürk (riempimento dal 1990); Karakaya | 1990; 1987 | [A]/[M] | togliere Atatürk; Karakaya dal 1987 |
| Turchia | Istanbul da circa 6 milioni (1985) a oltre 15 | — | [M] | edificato da GHSL 1985 |
| Iran | Lago di Urmia molto più esteso negli anni '80; perdita di gran parte della superficie dal 1995 al 2013 | — | [A] | linea di costa dal JRC 1984–89 |
| Iran | Invasi di Karkheh (2001), Karun-3 (2005), Gotvand (2011), Masjed Soleyman (2002) | 2001–2011 | [M] | quota da SRTM 2000 dove manca l'invaso |
| Iran | Danni della guerra 1980–88 (Abadan, Kharg, Bushehr nucleare) | 1980–88 | [A] | stato per anno: lacuna |
| Golfo | Ponte Re Fahd (Arabia Saudita–Bahrein) | 25 novembre 1986 | [A] | presente solo da fine 1986 |
| Golfo | Isole artificiali di Dubai, espansione di Doha e Dubai | anni 2000 | [A] | togliere |

---

## 2. Carte d'epoca

### 2.1 Carte dello Stato Maggiore sovietico

**Produzione.** Direzione topografica militare (VTU) dello Stato Maggiore; in testa al foglio «Генеральный штаб»; nel
margine un codice di stampa con tipo, data e una di dodici fabbriche **[A]** `[BL-SOV]`.

**Scale e copertura** **[A]** `[BL-SOV]`:
- 1:1 000 000 e 1:500 000: quasi tutte le terre emerse;
- 1:200 000 e 1:100 000: gran parte di Americhe, Europa e Asia;
- 1:50 000: gran parte della Gran Bretagna e dell'Europa continentale;
- piante di città a 1:25 000 o 1:10 000.

**Classificazione** **[A]** `[BL-SOV]`: 1:1 000 000 e 1:500 000 non classificate; 1:200 000, e 1:100 000 / 1:50 000 dei
territori esteri, «per uso d'ufficio» (ДСП); piante di città «segreto». Nessun foglio militare era disponibile in
Occidente prima della fine della guerra fredda **[M]** (catalogo antiquario, `[INL]`).

**Esempio di date** **[A]** `[BL-SOV]`: un foglio 1:200 000 compilato nel 1982 e stampato nel 1986. I fogli sull'Europa
occidentale disponibili oggi sono quindi spesso **proprio degli anni '80**: fonte ottima per la geografia d'epoca.

**Geometria** **[A]** `[BL-SOV]`: fogli delimitati da meridiani e paralleli; proiezione Gauss-Krüger con reticolo
chilometrico per l'artiglieria; 36 fogli 1:200 000 (6 × 6) e 144 fogli 1:100 000 (12 × 12) per ogni foglio
1:1 000 000. Datum **SK-42** (Pulkovo 1942, ellissoide di Krasovskij) **[A]**: per sovrapporle a WGS84 serve una
trasformazione (spostamenti dell'ordine del centinaio di metri in Europa centrale, **[M]**).

**Stile grafico** (per l'interfaccia del gioco):
- **Simboli**: manuale USA TM 30-548 *Soviet Topographic Map Symbols* (1958), di dominio pubblico su Internet Archive
  **[A]** `[TM30-548]`; le tavole sovietiche dei simboli sono documentate da National Geographic `[NG-SOV]` **[A]**.
- **Ponti annotati** con lunghezza, larghezza, altezza sull'acqua e portata: es. 121 m, 6 m, 5 m, 15 t **[A]**
  `[NG-SOV]`. Per il gioco è prezioso: la portata di un ponte diventa un dato di briefing.
- **Strade** con classe, larghezza e fondo; la CIA ne studiò l'interpretazione **[M]** `[CIA-ROADS]`.
- **Fiumi navigabili** con il nome in maiuscolo; distanze stradali sovrastampate in viola su alcuni fogli; sul retro
  dei 1:200 000 un saggio descrittivo del territorio e uno schizzo geologico **[A]** `[BL-SOV]`.
- **Piante di città**: oggetti importanti numerati e colorati, viola per l'amministrazione, nero per l'industria,
  **verde per i militari** **[A]** `[BL-SOV]`.
- Libro di riferimento: J. Davies e A. J. Kent, *The Red Atlas* (University of Chicago Press, 2017); secondo le
  recensioni le carte sovietiche sono, a parità di scala, più dettagliate di quelle militari occidentali **[M]**
  `[REDATLAS]`.

**Dove sono consultabili**:
- **University of Georgia (MAGIL)**: serie cartacee 1:200 000 per molti paesi, tra cui la **Turchia**; non Germania,
  Norvegia o Iran nell'elenco **[A]** `[UGA]`.
- **Biblioteca nazionale della Dieta (Giappone)**: serie 1:200 000 della Turchia, 1973–1984 **[M]** `[NDL-TR]`.
- **East View Geospatial** (venditore): serie 1:100 000, 1:200 000, 1:500 000 e piante di città per l'**Iran** **[M]**;
  1:200 000 della Turchia 1949–2009 **[M]**; un catalogo con 288 fogli 1:200 000 sull'Iran datati 1961–1992 **[M]**
  `[EVG]`.
- **British Library**: grande raccolta cartografica; consistenza dei fogli sovietici **non trovata** **[—]** `[BL-SOV]`.
- **maps.vlasenko.net**: scansioni gratuite, ma soprattutto Ucraina, Bielorussia, Moldavia e Russia storica; niente
  Germania, Norvegia, Turchia o Iran nell'indice **[M]** `[VLAS]`. Utile per le **basi di partenza** sovietiche.
- **Germania Ovest, Norvegia**: nessuna raccolta online gratuita trovata. Esistono piante di città sovietiche della RFT
  in commercio (es. Göttingen, Erlangen) **[M]**. Un documento CIA intitolato «Soviet mapping of Germany (Federal
  Republic)» esiste ma il testo non è leggibile online **[B]** `[CIA-SMG]`.

**Licenza.** Incerta. Nel 2010 la lista di OpenStreetMap concluse che non si potevano considerare di dominio pubblico;
qualcuno sosteneva che i diritti appartengano a Roskartografija **[B]** `[OSM-TALK]`. PROPOSTA: usarle **solo come
riferimento** (verifica della geografia e ispirazione dello stile), mai riprodurne scansioni o porzioni nel gioco.
Ridisegnare tutto da dati liberi.

**Qualità come fonte per gli anni '80.** Alta per strade, ponti (con le portate), abitati e boschi del momento della
compilazione **[M]** `[REDATLAS]`. Limiti: data di compilazione diversa da foglio a foglio (spesso 5–10 anni prima della
stampa); installazioni militari NATO in genere non segnate o generalizzate **[B]**.

### 2.2 Nomenclatura dei fogli della vertical slice (CALCOLO)

Regola **[A]** `[BL-SOV]`: foglio 1:1 000 000 di 4° × 6°; 1:200 000 di 40′ × 1° (numeri romani I–XXXVI); 1:100 000 di
20′ × 30′ (1–144), numerati da nord-ovest per righe.

- Il riquadro della slice (§4.1: 50,05–51,15°N; 9,05–10,75°E) sta tutto nel foglio **M-32** (48–52°N, 6–12°E).
- **Fulda** (50,553°N; 9,675°E): 1:100 000 **M-32-56**; 1:200 000 **M-32-XVI**; 1:500 000 **M-32-Б**. CALCOLO.
- Fogli 1:100 000 che coprono il riquadro: righe 3–6, colonne 7–10, cioè **M-32-31…34, 43…46, 55…58, 67…70**
  (16 fogli). CALCOLO.

Serve per dare nomi credibili alle carte del briefing («лист М-32-56») e per cercare i fogli veri.

### 2.3 Carte NATO e USA d'epoca

| Serie | Scala | Uso | Disponibilità | Conf. |
|---|---|---|---|---|
| ONC (Operational Navigation Chart) | 1:1 000 000 | navigazione | scansioni nella Perry-Castañeda Library (UT Austin) | [M] `[PCL]` |
| TPC (Tactical Pilotage Chart) | 1:500 000 | volo a bassa quota | scansioni PCL per alcune aree | [M] `[PCL]` |
| JOG 1501 / 1501A | 1:250 000 | operazioni congiunte; aria e terra | venditori (catalogo per l'Iran); poche scansioni libere | [M] `[EVG]` |
| JNC, GNC | 1:2 000 000, 1:5 000 000 | pianificazione | venditori | [M] `[EVG]` |
| AMS / GSGS 1:100 000 «Central Europe» | 1:100 000 | terra | es. foglio S4 «Fulda», 1944, TIFF a NYU/Princeton | [A] `[NYU-S4]` |

- Le carte del governo USA sono di dominio pubblico **[M]**. L'accesso alla PCL era bloccato da un filtro anti-robot il
  30/10/2026: elenco dei fogli ONC/TPC per i tre teatri **non verificato** (lacuna).
- Il foglio GSGS «Fulda» è del 1944: utile per il rilievo e la rete dei villaggi, non per le autostrade degli anni '80
  **[A]**.

### 2.4 Carte nazionali storiche (gratuite o quasi)

- **Norvegia**: Kartverket pubblica dati attuali in CC BY 4.0 **[M]** `[KV-DTM10]`; le edizioni storiche della serie
  1:50 000 sono consultabili online **[B]** (non verificato in sessione).
- **Germania (Hessen e Baviera)**: carte topografiche storiche 1:25 000 / 1:50 000 nei geoportali dei Länder **[B]**
  (non verificato).
- **Danimarca**: carte storiche gratuite dell'agenzia cartografica **[B]** (non verificato).
- **Turchia, Iran**: nessuna fonte libera trovata.

---

## 3. Teatri

### 3.0 Classi di bersaglio: struttura fisica, difese tipiche, valore dottrinale

Il valore dottrinale segue le priorità dell'operazione aerea (dossier 05 §2.2): mezzi nucleari NATO, aerei e
aeroporti, comando e controllo, difesa aerea, riserve e vie di comunicazione. Le difese sono in dossier 04.

| Classe | Struttura fisica | Ridondanza | Difese locali tipiche (dossier 04) | Valore per la dottrina sovietica | Conf. |
|---|---|---|---|---|---|
| **Pershing II** (sito di deposito MSA o d'allerta CAS) | Missile 10,6 m su lanciatore rimorchiato; in pace una batteria in allerta, le altre in caserma; in crisi dispersione nei boschi | 108 lanciatori su 3 basi; dispersione | sicurezza dell'esercito USA; contraerea di corpo d'armata | massimo: arma a 10 minuti da Mosca, da colpire per prima | [M] struttura; [A] 108 su 3 basi `[BT-PII]` |
| **GLCM** (area GAMA) | 6 ricoveri rinforzati; ogni ricovero una «flight» di 4 lanciatori e 2 veicoli di controllo, 16 missili; 6 porte d'acciaio, 3 per lato; progettati contro un'esplosione nucleare in aria o una bomba da 500 lb a colpo diretto | in crisi uscita delle flight a 100+ km | polizia di sicurezza USAF; Rapier a Greenham e Molesworth | massimo | [A] `[HE-GAMA]` |
| **Base aerea con HAS** | Pista 2400–3000 m; HAS di 3ª generazione circa 21,5 × 36,6 × 10 m; HAS USAF in calcestruzzo armato con lamiera interna, circa 460 mm | aerei dispersi negli HAS; riparazione rapida delle piste; piste alternative e autostradali | Roland, Rapier, Gepard, HAWK, I-HAWK vicini | alto: due o tre colpi massicci a 8 ore | [M] `[SP-HAS]` `[WBDG-HAS]`; pista [M] |
| **Ponte stradale o ferroviario** | Travate in acciaio o calcestruzzo precompresso; sul Reno 300–700 m | traghetti e ponti del genio; molti ponti vicini | spesso nessuna; Gepard o Roland delle divisioni in crisi | medio-alto: blocca rinforzi e rifornimenti | [M] |
| **Deposito di carburante** | Serbatoi fuori terra o interrati; rete CEPS di oleodotti NATO | rete magliata, molti depositi | quasi nessuna | medio | [M] |
| **Posto comando** | Bunker interrato o in galleria; antenne e ponti radio esposti | posti alternativi | sicurezza a terra | alto all'inizio | [M] |
| **Radar e centri di controllo** | Radome su altura, alimentazione e collegamenti esposti; CRC in bunker | sovrapposizione delle coperture; radar mobili | HAWK o Roland vicini | alto: apre i corridoi | [M] |
| **Porto e base navale** | Banchine, gallerie in roccia in Norvegia, depositi | basi alternative | Bofors L/70, RBS-70, NOAH dal 1987 | alto nel nord | [M] |

Numero di HAS per base: **non trovato** per singola base. Totale USA e alleati alla fine della guerra fredda circa 1000
HAS, di cui oltre 100 in Giappone **[B]** (studio Hudson citato da un blog). STIMA per il gioco: un HAS per aereo
assegnato, più qualche ricovero di riserva.

### 3.1 Europa centrale

**Riquadro proposto** (PROPOSTA): **48,10–51,70°N; 6,50–12,30°E**, circa 400 × 415 km. Contiene il confine interno
con la Turingia, il varco di Fulda, il Reno da Mannheim a Bonn, le basi USAF della Renania-Palatinato, i siti
Pershing II del Württemberg e la GAMA di Wüschheim. Restano fuori a nord le basi RAF del Basso Reno (gestibili come
secondo riquadro) e a est le basi di partenza in RDT, che sono il bordo d'ingresso.

**Basi di partenza** (dossier 05 §1.4): Großenhain (51,3076; 13,5528), Brand, Finsterwalde, Lärz e altre. Distanze
ortodromiche (CALCOLO): Großenhain–Fulda **284 km**; Großenhain–Mutlangen **385 km**; Großenhain–ponte Theodor-Heuss
di Magonza **399 km**; Großenhain–Wüschheim **454 km**; Großenhain–Ramstein **470 km**.

**Rotte di penetrazione plausibili** (PROPOSTA su base geografica):
1. **Varco di Fulda**: Eisenach o Meiningen → Rhön o valle della Werra → Fulda → valle della Kinzig → Francoforte.
   Dal confine a Francoforte circa 110 km (CALCOLO: Point Alpha–Francoforte 112 km).
2. **Corridoio di Hof**: Saale → Fichtelgebirge → Norimberga → Württemberg (siti Pershing II).
3. **Varco di Gottinga / Kassel**: valli di Leine e Fulda verso nord-ovest, verso la Ruhr e il Reno inferiore.
4. **Per il Reno**: oltre la fascia HAWK il Vogelsberg, il Taunus e l'Hunsrück coprono il volo basso; i ponti sono
   nelle valli strette del Reno medio (Bingen–Bonn).

**Rilievo e corridoi bassi** **[M]**: Thüringer Wald (Großer Beerberg 982 m) e Rhön (Wasserkuppe 950 m) a cavallo del
confine; Vogelsberg (Taufstein 773 m); Spessart, Taunus, Hunsrück, Eifel più a ovest. Corridoi bassi: Werra, Fulda,
Kinzig, Main, Neckar, Mosella, Reno medio. Le quote misurate nel riquadro di Fulda sono nella §4.2.

**Catalogo dei bersagli**

*Armi nucleari a raggio intermedio (Pershing II e GLCM)*

| Sito | Coordinate | Sistema e reparto | Date | Note | Conf. |
|---|---|---|---|---|---|
| Mutlanger Heide (Schwäbisch Gmünd) | 48,815; 9,806 | Pershing II, 56ª brigata (comando dal 1986) | dal novembre 1983 al 1990 | ex aerodromo dell'esercito; oggi residenziale, restano due bunker | [A] `[DEWIKI-MUT]` |
| Waldheide (Heilbronn), «Camp Redleg» | 49,1289; 9,2750 | Pershing II | 1983–1990 | altopiano a 3 km dal centro; esplosione di un motore l'11 gennaio 1985, 3 morti; 36 dei 108 missili | [M] `[UAG-56FA]` `[BW-WALD]` |
| Lehmgrube «Von Steuben» (Kettershausen, Neu-Ulm) | ~48,18; 10,26 (paese) | Pershing II, 1° btg. 81ª artiglieria | 1983–1990 | posizione del sito non trovata; Bundestag cita «Neu-Ulm bzw. Kettershausen» | [M] sito; [B] coordinate `[MD-KETT]` `[BT-PII]` |
| Wüschheim / Hasselbach (Hunsrück) | 50,0437; 7,4257 | GLCM, 38ª ala | operativa 1986 circa; 80 missili assegnati | — | [M] `[GS-GLCM]` |
| RAF Greenham Common (GB) | 51,3784; −1,3016 | GLCM, 501ª ala | missili dal novembre 1983; 96 previsti | fuori teatro; 6 ricoveri, il nord-ovest con l'allerta | [A] struttura `[HE-GAMA]`; [M] resto |
| RAF Molesworth (GB) | 52,3819; −0,4285 | GLCM, 303ª ala | 1986–87 | fuori teatro | [M] `[GS-GLCM]` |
| Florennes (B) | 50,2348; 4,6457 | GLCM, 485ª ala | dal 1985 | fuori riquadro, 2° riquadro possibile | [M] |
| Woensdrecht (NL) | 51,4434; 4,3363 | GLCM, 486ª ala | infrastrutture pronte, missili mai schierati (INF, 1987) | — | [M] |
| Comiso (I) | 36,9943; 14,6072 | GLCM, 487ª ala | dal 1983–84; 112 previsti | fuori teatro | [M] |

Organizzazione Pershing II: 108 lanciatori su 3 basi **[A]** `[BT-PII]` `[BW-WALD]`; ripartizione in battaglioni e
batterie **[M]**. In pace i siti d'allerta sparavano dal posto; in crisi le batterie si spostavano in posizioni
preselezionate nei boschi **[M]** (procedura documentata per il Pershing I, `[UAG-56FA]`).

*Basi aeree NATO nel riquadro*

| Base | Coordinate | Reparti 1983–89 | Conf. |
|---|---|---|---|
| Ramstein | 49,4414; 7,6012 | 86° stormo USAF (F-4E, F-16 dal 1985–86); comando USAFE e AAFCE | [M] |
| Hahn | 49,9446; 7,2612 | 50° stormo USAF, F-16 | [M] |
| Spangdahlem | 49,9796; 6,6996 | 52° stormo USAF, F-4G «Wild Weasel» | [M] |
| Bitburg | 49,9506; 6,5761 | 36° stormo USAF, F-15C | [M] |
| Sembach | 49,51; 7,86 (paese) | supporto e controllo aereo tattico (601° stormo) | [M] (dossier 04 §1.2) |
| Zweibrücken | 49,2094; 7,3977 | 26° stormo ricognizione USAF, RF-4C | [M] |
| Rhein-Main (Francoforte) | 50,0244; 8,5552 (aeroporto) | trasporto USAF, porta dei rinforzi | [M] |
| Büchel | 50,1715; 7,0581 | JaboG 33 Luftwaffe, F-104G poi Tornado; ruolo nucleare | [M] |
| Pferdsfeld | 49,855; 7,600 | JaboG 35, F-4F | [M] |
| Nörvenich | 50,8292; 6,6523 | JaboG 31, Tornado (fuori riquadro a nord) | [M] |
| Lechfeld | 48,1818; 10,8588 | JaboG 32, Tornado | [M] |
| Memmingen | 47,99; 10,22 (via di accesso) | JaboG 34 (fuori riquadro a sud) | [M]/[B] |
| Wiesbaden-Erbenheim | 50,0490; 8,3225 | aviazione dell'esercito USA | [M] |
| Giebelstadt | 49,65; 9,95 (paese) | aviazione dell'esercito USA; Patriot dal 1987 | [M] `[UAG-69]` |
| Fritzlar | 51,12; 9,29 (caserma) | aviazione dell'esercito tedesco | [M] |

*Comandi, radar, difesa aerea* — siti radar GEADGE, CRC e fasce SAM: vedi dossier 04 §1.2 e §4.2. Aggiunte di questo
dossier:

| Oggetto | Coordinate | Note | Conf. |
|---|---|---|---|
| Erbeskopf (Hunsrück) | 49,7295; 7,0890 (vetta) | posto radar e posto comando contraereo alternativo USA, tre radome | [A] posizione; [M] ruolo (04) |
| Comando V Corpo (Abrams Building, Francoforte) | non trovate | — | [M] ruolo |
| Comando 3ª divisione corazzata (Drake Kaserne, Francoforte) | 50,1659; 8,6839 | — | [M] |
| HAWK e Patriot dell'Assia | vedi §4.6 | — | — |

*Ponti sul Reno* (posizione [A] `[NOM]`; anno d'apertura [M], conoscenza consolidata)

| Ponte | Coordinate | Tipo | Apertura | Note |
|---|---|---|---|---|
| Rodenkirchen (Colonia, A4) | 50,8998; 6,9907 | strada, sospeso | 1954 | fuori riquadro a nord |
| Severinsbrücke (Colonia) | 50,9307; 6,9673 | strada | 1959 | fuori riquadro |
| Hohenzollernbrücke (Colonia) | 50,9414; 6,9657 | ferrovia | ricostruito dopo il 1945 | fuori riquadro |
| Friedrich-Ebert (Bonn nord, A565) | 50,7568; 7,1001 | strada | 1967 | — |
| Kennedybrücke (Bonn) | 50,7375; 7,1062 | strada | 1949 | — |
| Konrad-Adenauer (Bonn sud, A562) | 50,7160; 7,1423 | strada | 1972 | — |
| Raiffeisenbrücke (Neuwied) | 50,4198; 7,4545 | strada | 1978 | — |
| Bendorfer Brücke (A48) | 50,4106; 7,5751 | autostrada | 1965 | — |
| Pfaffendorfer Brücke (Coblenza) | 50,3531; 7,6046 | strada | 1953 | — |
| Südbrücke (Coblenza, B327) | 50,3324; 7,5951 | strada | 1975 | — |
| Schiersteiner Brücke (A643) | 50,0377; 8,2125 | autostrada | 1962 | — |
| Kaiserbrücke (Magonza) | 50,0231; 8,2549 | ferrovia | ricostruita dopo il 1945 | — |
| Theodor-Heuss (Magonza, B40) | 50,0066; 8,2767 | strada | 1950 | — |
| Weisenauer Brücke (A60) | 49,9756; 8,3236 | autostrada | 1962 | — |
| Nibelungenbrücke (Worms, B47) | 49,6317; 8,3819 | strada | 1953 | il secondo ponte è del 2008 |
| Kurt-Schumacher (Mannheim, B44) | 49,4901; 8,4466 | strada | 1972 | — |
| Konrad-Adenauer (Mannheim) | 49,4811; 8,4566 | strada e ferrovia | 1959 | — |
| Rheinbrücke Speyer (A61) | 49,3411; 8,4738 | autostrada | 1975 | — |
| Salierbrücke (Spira, B39) | 49,3162; 8,4520 | strada | 1956 | — |
| Maxau (Karlsruhe) | 49,0369; 8,3034 | strada | 1966 | — |

Ponti sul **Weser**: non raccolti (lacuna); il Weser è fuori dal riquadro proposto e appartiene al settore NORTHAG.

### 3.2 Fianco nord e Baltico

Due riquadri, perché Kola, Troms e la Danimarca sono troppo lontani tra loro.

**Riquadro N1 «Nordkalotten»** (PROPOSTA): **67,10–70,60°N; 14,00–24,00°E**, circa 390 × 400 km. Contiene Bodø,
Evenes, Bardufoss, Andøya, Tromsø, Olavsvern, Ramsund, Sørreisa, Narvik, Harstad, le Alpi di Lyngen e Alta. Banak
(25,0°E) resta appena fuori.

**Riquadro N2 «Stretti danesi»** (PROPOSTA): **53,90–57,30°N; 8,30–14,80°E**, circa 380 × 405 km. Contiene lo
Jutland con le basi, la Zelanda, Copenaghen, Stevns, il Grande e il Piccolo Belt, lo Schleswig-Holstein con Kiel e il
canale, Fehmarn e Bornholm.

**Basi di partenza** (dossier 05 §1.5): Kola (Olenya 68,1516; 33,4473; Monchegorsk 67,9893; 33,0110; Severomorsk-3
68,887; 33,735; Kilp-Yavr 69,096; 32,412) **[A]** posizione; Baltico (Šiauliai 55,8926; 23,3940; Lielvārde;
Daugavpils). Distanze (CALCOLO): Olenya–Banak **398 km**; Olenya–Bardufoss **611 km**; Olenya–Evenes **687 km**;
Olenya–Bodø **808 km**; Šiauliai–Copenaghen **677 km**; Šiauliai–Karup **886 km**.

**Rotte di penetrazione** (PROPOSTA):
- **N1**: la rotta diretta Kola → Troms attraversa la **Finlandia** e la **Svezia** neutrali. Alternative: lungo la
  costa del Finnmark sopra il Mare di Barents (lunga, sorvegliata dai radar costieri) oppure attraverso la Lapponia
  neutrale (violazione politica, utile nelle missioni a regole d'ingaggio strette). I fiordi e le valli (Lyngen,
  Målselv, Ofoten) danno corridoi bassi molto incassati.
- **N2**: dal Baltico sul mare a bassissima quota, ingresso dalla baia di Kiel, da Fehmarn o da sud di Bornholm.
  Rilievo quasi nullo: la copertura viene dalla curvatura terrestre, non dal terreno.

**Rilievo** **[M]**: N1 molto aspro, Alpi di Lyngen oltre 1800 m, fiordi profondi, inverno con poche ore di luce;
N2 piatto, quote massime di Jutland e Zelanda sotto i 200 m.

**Catalogo dei bersagli — N1 (Norvegia settentrionale)**

| Bersaglio | Coordinate | Ruolo 1983–89 | Conf. |
|---|---|---|---|
| Bodø, base aerea | 67,2644; 14,3477 | F-16 norvegesi; base principale del nord | [A] posizione; [M] ruolo |
| Reitan (Bodø) | ~67,30; 14,86 (batteria costiera omonima) | comando delle forze del nord Norvegia, in roccia | [M] ruolo; [B] posizione |
| Evenes | 68,4892; 16,6912 | aeroporto destinato ai rinforzi alleati | [M] |
| Bardufoss | 69,0548; 18,5407 | elicotteri e forze di terra; hangar in roccia dalla seconda guerra mondiale | [M] `[MIG-BAR]` |
| Andøya | 69,2913; 16,1397 | pattugliatori P-3 Orion | [M] |
| Sørreisa | 69,10; 18,18 (comune) | CRC NADGE (dossier 04 §5.2) | [M] |
| Olavsvern (Ramfjord, Tromsø) | 69,5306; 19,0166 | base sottomarini in roccia; circa 275 m di roccia sopra, galleria d'uscita di 909 m con porta blindata | [A] posizione; [B] misure `[XAT-NOR]` |
| Ramsund | 68,4919; 16,5182 | stazione navale e deposito | [M] |
| Tromsø, aeroporto | 69,68; 18,91 | — | [M] |
| Lyngseidet | 69,5763; 20,2191 | linea di difesa di Lyngen dove ripiegare dal Finnmark (dossier 05 §7.2) | [M] |
| Banak (Lakselv) | 70,0670; 24,9671 | base avanzata nel Finnmark; appena fuori riquadro | [M] |
| Ørland | 63,6991; 9,6164 | F-5 / F-16, base avanzata degli E-3 (dossier 04) | [M]; fuori riquadro |
| Grotte dei Marines nel Trøndelag | Bjugn 63,757; 9,734 (località) | materiale preposizionato (dossier 04) | [M]; siti esatti [B] |

Il programma norvegese contava migliaia di opere sotterranee (cifra di circa 3000 non tracciata a una fonte primaria)
**[B]** `[XAT-NOR]`.

**Catalogo dei bersagli — N2 (Danimarca, Schleswig-Holstein)**

| Bersaglio | Coordinate | Ruolo 1983–89 | Conf. |
|---|---|---|---|
| Karup | 56,3081; 9,0954 | comando aereo tattico; Draken | [M] |
| Skrydstrup | 55,2254; 9,2595 | F-16 | [M] |
| Aalborg | 57,0864; 9,8680 | F-16; appena fuori riquadro | [M] |
| Vandel | 55,71; 9,21 (paese) | base di riserva | [B] |
| Tirstrup (Aarhus) | 56,3050; 10,6119 | base di riserva e per i rinforzi | [B] |
| Stevnsfort | 55,2642; 12,4113 | forte costiero sull'Øresund; oggi museo | [A] posizione; [M] ruolo |
| Siti I-HAWK danesi, Skalstrup | vedi dossier 04 §5.2 | — | — |
| Frederikshavn | 57,4319; 10,5400 | base navale | [M] |
| Korsør | 55,3316; 11,1323 | base navale sul Grande Belt | [M] |
| Kiel-Wik | 54,3578; 10,1454 | base navale tedesca | [M] |
| Rendsburger Hochbrücke | 54,2940; 9,6824 | ponte ferroviario sul canale di Kiel (1913) | [A] |
| Fehmarnsundbrücke | 54,3988; 11,1106 | ponte strada-ferrovia (1963), «linea degli uccelli» verso la Danimarca | [M] |
| Jagel (Schleswig) | 54,4620; 9,5187 | Tornado della Marina | [M] |
| Hohn | 54,3137; 9,5395 | trasporto Transall | [M] |
| Husum | 54,5098; 9,1378 | Alpha Jet | [M] |
| Rønne (Bornholm) | 55,0995; 14,7061 | isola-sensore nel Baltico; radar (sito esatto non trovato) | [M] |

### 3.3 Fianco sud: Turchia, Iran e Golfo

Quattro riquadri possibili; PROPOSTA di partire da S1 e S3.

| Riquadro | Limiti | Dimensioni | Contenuto |
|---|---|---|---|
| **S1 Anatolia orientale** | 38,80–41,60°N; 39,50–44,50°E | ~310 × 420 km | Kars, Sarıkamış, Erzurum, Horasan, Ağrı, Doğubayazıt, Erzincan, Trabzon |
| **S2 Stretti** | 39,50–41,70°N; 25,90–30,30°E | ~245 × 375 km | Bosforo, Dardanelli, Gölcük, Bandırma, Balıkesir |
| **S3 Azerbaigian iraniano** | 36,50–39,70°N; 44,50–48,80°E | ~355 × 375 km | Tabriz, Urmia, Ardabil, Mianeh, valle dell'Aras |
| **S4 Khuzestan e Kharg** | 28,80–32,50°N; 47,80–51,50°E | ~410 × 355 km | Dezful, Ahvaz, Abadan, Bandar Imam Khomeini, Kharg, Bushehr |
| S5 Hormuz (facoltativo) | 25,50–28,50°N; 54,50–58,50°E | ~335 × 400 km | Bandar Abbas, Qeshm, lo stretto, Musandam |

**Basi di partenza** (dossier 05 §1.6): Transcaucasia (Vaziani 41,72; 45,38 area; Kirovabad/Ganja 40,7371; 46,3163;
Kyurdamir 40,35; 48,15 città; Bol'shiye Shiraki; Kopitnari 42,1783; 42,4910) e Turkestan (Mary-2, Chirchik).
Distanze (CALCOLO): Vaziani–Kars **229 km**; Vaziani–Erzurum **405 km**; Vaziani–Erhaç **720 km**; Vaziani–Incirlik
**1003 km**; Kyurdamir–Tabriz **295 km**; Kyurdamir–Hamadan **610 km**; Kyurdamir–Dezful **880 km**; Kyurdamir–Kharg
**1250 km**; Kyurdamir–Dhahran **1577 km**. Il Golfo è oltre il raggio senza rifornimento in volo: coerente con la
stima CIA che i raggi limitavano il sostegno aereo finché non si prendevano aeroporti iraniani (dossier 05 §7.3).

**Rotte e rilievo** **[M]**:
- **S1**: altopiano oltre i 1500 m; corridoi Gyumri–Kars–Sarıkamış–Erzurum (ferrovia e strada) e Ararat–Doğubayazıt.
  Quote alte riducono le prestazioni dei motori e cambiano il colore del cielo: dato utile per il modello di volo.
- **S2**: rilievo moderato; il Mar Nero e il Mar di Marmara offrono avvicinamenti sul mare.
- **S3**: dall'Aras verso sud; Sahand (circa 3700 m) e Sabalan (circa 4800 m) come ostacoli e schermi; lago di Urmia
  molto più grande negli anni '80 (§1.7).
- **S4**: piana del Khuzestan, Zagros a nord-est (i passi da chiudere secondo i piani USA, dossier 04 §5.4).

**Catalogo dei bersagli — Turchia**

| Bersaglio | Coordinate | Ruolo 1983–89 | Conf. |
|---|---|---|---|
| Incirlik | 37,0058; 35,4208 | base USAF; aerei a rotazione | [A] posizione; [M] ruolo |
| Erzurum | 39,9489; 41,1716 (aeroporto) | comando di corpo d'armata turco; asse principale da Kars | [M]/[B] |
| Kars | 40,5640; 43,1146 (aeroporto) | città fortezza di frontiera | [M] |
| Sarıkamış | 40,3337; 42,5895 | nodo stradale e ferroviario tra Kars ed Erzurum | [M] |
| Horasan | 40,0408; 42,1625 (stazione) | ponti e valle dell'Aras verso Erzurum | [M] |
| Erhaç (Malatya), 7ª base principale | 38,4351; 38,0897 | F-4E | [M] |
| Diyarbakır, 8ª base principale | 37,8923; 40,1992 | caccia | [M] |
| Pirinçlik (radar USA presso Diyarbakır) | non trovate (il villaggio omonimo è a 37,90; 40,00) | radar di sorveglianza dei test missilistici sovietici | [M] ruolo; lacuna posizione |
| Merzifon, 5ª base principale | 40,8363; 35,5250 | caccia | [M] |
| Mürted (oggi Akıncı), 4ª base principale | 40,0792; 32,5642 | F-104, F-16 dal 1987 | [M] |
| Eskişehir, 1ª base principale | 39,81; 30,52 (aeroporto) | F-4E | [M] |
| Konya, 3ª base principale | 37,9834; 32,5647 | E-3 NATO dal 1983 (dossier 04) | [M] |
| Bandırma, Balıkesir (6ª e 9ª) | non verificate | caccia | [M] ruolo |
| Ponte del Bosforo | 41,0455; 29,0345 | primo ponte, ottobre 1973 | [A] |
| Ponte Fatih Sultan Mehmet | 41,0913; 29,0614 | dal luglio 1988 | [A] |
| Dardanelli, strettoia di Kilitbahir | 40,1468; 26,3780 | stretto e forti | [A] posizione |
| Gölcük | 40,7169; 29,8196 (città) | base principale della marina | [M] |
| Sinop | 42,03; 35,15 (centro) | stazione d'ascolto USA «Diogenes» | [M] ruolo |
| Nike attorno a Istanbul | vedi dossier 04 §5.3 | — | — |

**Catalogo dei bersagli — Iran** (basi tattiche dell'IRIAF, numerazione TFB **[M]**)

| Bersaglio | Coordinate | Ruolo | Conf. |
|---|---|---|---|
| Tabriz (TFB 2) | 38,1364; 46,2434 | F-5 | [M] |
| Mehrabad, Teheran (TFB 1) | 35,6896; 51,3022 | trasporto, comando | [M] |
| Hamadan (TFB 3) | 34,8664; 48,5592 | F-4 | [M] |
| Dezful, Vahdati (TFB 4) | 32,4355; 48,3970 | F-5 | [M] |
| Bushehr (TFB 6) | 28,9412; 50,8481 | F-4, F-14 a difesa di Kharg | [M] |
| Shiraz (TFB 7) | 29,5414; 52,5812 | — | [M] |
| Isfahan (TFB 8) | 32,7615; 51,8882 | F-14 | [M] |
| Bandar Abbas (TFB 9) | 27,2220; 56,3786 | F-4; porto e stretto | [M] |
| Urmia, Ardabil, Kermanshah | 37,6717; 45,0712 / 38,3237; 48,4173 / 34,3476; 47,1689 | aeroporti di appoggio | [A] posizione; [B] ruolo |
| Isola di Kharg | 29,2406; 50,3117 | terminale petrolifero principale; un sito HAWK a sei rampe e otto Oerlikon binati (dossier 04) | [A] posizione; [M] difese |
| Raffineria di Abadan | 30,3489; 48,2798 | raffineria, colpita nella guerra | [A] |
| Centrale nucleare di Bushehr | 28,8293; 50,8844 | incompiuta, bombardata dall'Iraq nella guerra | [A] posizione; [M] |

**Catalogo dei bersagli — USA e alleati nel Golfo**

| Bersaglio | Coordinate | Ruolo | Conf. |
|---|---|---|---|
| King Abdulaziz AB (Dhahran) | 26,2589; 50,1484 | E-3 USAF «ELF One» (Riyadh), I-HAWK sauditi (dossier 04) | [A] posizione |
| Ras Tanura | 26,7074; 50,0674 (città) | grande terminale petrolifero; I-HAWK sauditi | [M] |
| Abqaiq | 25,9356; 49,6683 (città) | impianto di trattamento del greggio | [M] ruolo; [B] posizione dell'impianto |
| Juffair (Bahrein) | 26,2146; 50,6041 | comando USA del Medio Oriente | [M] |
| Masirah, Thumrait (Oman) | 20,6673; 58,8908 / 17,6658; 54,0247 | basi d'appoggio USA | [M] |
| Stretto di Hormuz | 26,4494; 56,2028 | rotte delle petroliere; Earnest Will 1987–88 | [A] |

---

## 4. Vertical slice: il varco di Fulda nel 1986

Set di minacce già definito nel dossier 04 §6.4: un TPS-43E, un CRC con i suoi ritardi, una batteria I-HAWK PIP II,
facoltativi un Gepard e un E-3 fuori mappa. Qui il terreno, i luoghi e i bersagli.

### 4.1 Riquadro

**50,05–51,15°N; 9,05–10,75°E** (PROPOSTA), circa **122 × 121 km** (CALCOLO). Centro **50,60°N; 9,90°E**.

- A ovest: Vogelsberg, Alsfeld, Lauterbach; Gelnhausen e la valle della Kinzig sul bordo sud-ovest.
- Al centro: Fulda, Hünfeld, Bad Hersfeld, gli svincoli di Kirchheim e Hattenbach.
- A est: la Rhön con la Wasserkuppe, il confine, e **circa 25–40 km di Turingia** (Werra, Vacha, Bad Salzungen,
  Eisenach, Meiningen) per l'avvicinamento.
- A sud: Wildflecken, Bad Brückenau, Bad Kissingen, Hammelburg.
- Restano fuori Francoforte, Hanau e Giessen (Patriot) e Kassel. Il dossier 04 §6.4 parlava di circa 120 × 120 km:
  coerente.
- Fogli sovietici: M-32-31…34, 43…46, 55…58, 67…70 (§2.2).

### 4.2 Terreno

Statistiche misurate sul Copernicus GLO-90 (DSM, quote con le chiome) nel riquadro `[VERIF]` **[A]**:

| Grandezza | Valore |
|---|---|
| Quota minima / massima | 105 m / 986 m |
| Mediana; 5° e 95° percentile | 353 m; 210 m e 609 m |
| Superficie sopra 400 / 500 / 600 / 800 m | 32,5% / 11,8% / 5,4% / 0,7% |

Quote puntuali (stessa fonte, cella da 90 m) **[A]**:

| Luogo | Quota | Luogo | Quota |
|---|---|---|---|
| Fulda (centro) | 267 m | Wasserkuppe | 946 m (950 m la vetta) |
| Bad Hersfeld | 218 m | Kreuzberg | 925 m |
| Hünfeld | 278 m | Milseburg | 808 m |
| Schlüchtern | 209 m | Point Alpha | 407 m |
| Lauterbach | 304 m | Gersfeld | 490 m |
| Kirchheim (svincolo) | 269 m | Wildflecken | 523 m |
| Eisenach | 228 m | Reiterswiesen | 261 m |
| Meiningen | 292 m | Neuhof | 275 m |

Profilo est-ovest a 50,55°N, da 9,1°E a 10,7°E a passi di 0,1°: 414, 605, 536, 449, 301, 358, 316, 357, 691, 466,
773, 438, 385, 417, 440, 429, 601 m `[VERIF]`. Si leggono il Vogelsberg a ovest, la conca di Fulda al centro, la Rhön
(691 e 773 m) e la valle della Werra oltre il confine.

**Lettura per il volo basso** (PROPOSTA su queste quote):
- **Conca di Fulda** (250–300 m) tra Vogelsberg (fino a 773 m) e Rhön (fino a 950 m): il «varco» vero, largo circa
  30 km.
- **Corridoi**: valle della Fulda nord–sud (Bad Hersfeld–Fulda–Neuhof); Haune (Hünfeld); Werra lungo il confine
  (Vacha–Philippsthal–Gerstungen); Ulster nella Rhön; Fliede e Kinzig verso sud-ovest (Neuhof–Schlüchtern–Gelnhausen)
  oltre lo spartiacque del Landrücken (400–500 m).
- **Schermi**: la Rhön copre chi entra dalla Turingia meridionale verso Fulda e Bad Kissingen; il Seulingswald e il
  Knüll coprono Bad Hersfeld da nord-est. **Contro**: la Wasserkuppe (radar, §4.6) vede sopra quasi tutta la conca.
- **Foreste**: l'Assia è uno dei Länder più boscosi della Germania **[M]**. Copertura da CLC1990.

### 4.3 Città e abitati (coordinate `[NOM]`, [A])

| Abitato | Coordinate | Note |
|---|---|---|
| Fulda | 50,5528; 9,6753 | città vescovile; comando dell'11° reggimento di cavalleria corazzata |
| Bad Hersfeld | 50,8681; 9,7068 | caserma McPheeters (3° squadrone) |
| Hünfeld | 50,6731; 9,7664 | sulla B27 e la ferrovia verso Bebra |
| Bebra | 50,9835; 9,8388 | grande nodo ferroviario; stazione 50,9685; 9,7990 |
| Rotenburg an der Fulda | 51,0181; 9,7488 | — |
| Alsfeld | 50,7517; 9,2711 | sulla A5 |
| Lauterbach | 50,6375; 9,3964 | aviosuperficie a 50,6836; 9,4118 |
| Schlitz | 50,6866; 9,5465 | — |
| Neuhof | 50,4547; 9,6161 | — |
| Schlüchtern | 50,3485; 9,5254 | fine della A66 nel 1986 più a ovest |
| Steinau an der Straße | 50,3117; 9,4594 | — |
| Gelnhausen | 50,2024; 9,1874 | caserma Coleman (USA) |
| Gersfeld | 50,4506; 9,9194 | ai piedi della Wasserkuppe |
| Tann (Rhön) | 50,6370; 10,0040 | a ridosso del confine |
| Rasdorf | 50,7120; 9,8854 | Point Alpha |
| Wildflecken | 50,3769; 9,9084 | poligono e caserme; poligono a 50,383; 9,835 |
| Bad Brückenau | 50,3070; 9,7770 | — |
| Bad Kissingen | 50,1999; 10,0767 | caserma Daley (2° squadrone) |
| Hammelburg | 50,1152; 9,8904 | scuola di fanteria tedesca |
| Philippsthal (Werra) / Heringen | 50,8457; 9,9803 / 50,9059; 9,9908 | potassa, Monte Kali |
| **RDT**: Vacha, Bad Salzungen, Geisa | 50,8273; 10,0214 / 50,8123; 10,2321 / 50,7145; 9,9498 | lato orientale |
| **RDT**: Eisenach, Meiningen, Gerstungen | 50,9747; 10,3194 / 50,5676; 10,4153 / 50,9364; 10,2024 | — |

### 4.4 Strade, ferrovie e ponti nel 1986

**Autostrade** (stato verificato per la A66, conoscenza consolidata per le altre):
- **A7** Kassel–Bad Hersfeld–Fulda–Würzburg: esistente, asse nord–sud del corridoio **[A]**.
- **A4** verso est fino al confine (Herleshausen–Wartha) e **A5** verso Francoforte; si uniscono alla A7 negli
  svincoli di **Kirchheim** (50,8361; 9,5793) e **Hattenbach** (50,8135; 9,5429) **[A]** posizione; [A] esistenza.
  Due dei nodi autostradali più importanti della RFT, a 30 km dal confine.
- **A66**: nel 1986 aperta solo da Hanau a **Bad Soden-Salmünster** (ultimi tratti del 1985). Bad
  Soden-Salmünster–Schlüchtern nord nel 1994; Schlüchtern–Neuhof sud nel 2007; Neuhof sud–Neuhof nord (galleria)
  nel 2014; Neuhof nord–Fulda sud nel 2012; Fulda sud–svincolo di Fulda nel 2003 **[A]** `[DEWIKI-A66]` `[HS-A66]`.
  **Nel 1986 tra Schlüchtern e Fulda c'è solo la statale B40.**
- Statali principali: B27 (Fulda–Hünfeld–Bad Hersfeld), B40, B84 (Hünfeld–Rasdorf–confine), B62 (Bad Hersfeld–
  Philippsthal) **[M]**.

**Ferrovie**:
- Linea Bebra–Fulda–Francoforte (Kinzigtalbahn) e Fulda–Würzburg: esistenti **[A]**.
- **Alta velocità Hannover–Würzburg**: nel 1986 cantiere; galleria del **Landrücken** (10 779 m, la più lunga della
  Germania, circa 15 km a sud di Fulda; imbocco nord 50,3578; 9,6550) iniziata il 28 settembre 1981, aperta con il
  tratto Fulda–Würzburg il 29 maggio 1988; Kassel–Fulda nel 1991 **[A]**/[M] `[WIKI-NBS]`. Viadotti come quello sulla
  Fulda a Solms (50,7792; 9,5974) sono quindi cantieri o strutture appena finite **[B]** (data del singolo viadotto).
- **Bebra** è il nodo verso la RDT (Gerstungen) **[A]**.

**Ponti e punti obbligati** (bersagli di interdizione, PROPOSTA): viadotti della A7 sulle valli laterali; ponti sulla
Fulda a Bad Hersfeld, Niederaula, Fulda; ponte della B27 e della ferrovia a Bebra; svincoli di Kirchheim e Hattenbach.
Coordinate dei singoli viadotti della A7: **non raccolte** (Overpass sovraccarico il 30/10/2026; lacuna da chiudere in
pipeline con una query OSM).

### 4.5 Forze e installazioni NATO nella zona

| Installazione | Coordinate | Ruolo 1986 | Conf. |
|---|---|---|---|
| Downs Barracks (ex Ludendorff-Kaserne), Fulda | non trovate | comando dell'11° rgt. di cavalleria corazzata, 1° squadrone, scalo ferroviario | [M] ruolo `[UAG-FULDA]` |
| Sickels Army Airfield (Fulda AAF) | ~50,535; 9,645 (quartiere di Sickels) | elicotteri del reggimento | [M] ruolo; [B] posizione |
| McPheeters Barracks, Bad Hersfeld | non trovate (città 50,868; 9,707) | 3° squadrone | [M] `[UAG-FULDA]` |
| Daley Barracks, Bad Kissingen | non trovate (città 50,200; 10,077) | 2° squadrone | [M] |
| **Point Alpha** (OP Alpha) | 50,7237; 9,9323 | posto d'osservazione USA sul Rasdorfer Berg; 11° reggimento dal 1972 alla fine della guerra fredda | [A] `[WIKI-OPA]` `[LAGIS]` `[STRIPES-OPA]` |
| OP India, OP Romeo | non trovate | posti d'osservazione | [M] esistenza |
| Deposito carburanti di classe III di Eichhof (B62) | 50,8556; 9,7233 | carburante | [M] `[UAG-FULDA]` |
| «NATO Site 14» presso Bad Hersfeld | non trovate | natura non chiara | [B] `[UAG-FULDA]` |
| Semmelberg | non trovate | sito tattico della batteria B (unità non chiara) | [B] `[UAG-FULDA]` |
| Poligono di Wildflecken | 50,383; 9,835 | poligono e caserme; battaglione HAWK (§4.6) | [A] posizione |
| Flugplatz Bad Hersfeld-Johannesberg | 50,8441; 9,7071 | aviosuperficie | [A] |
| Fritzlar | 51,12; 9,29 | aviazione dell'esercito tedesco, sul bordo nord | [M] |
| Comando V Corpo; 3ª div. corazzata | Francoforte (fuori riquadro) | catena di comando | [M] |

L'11° reggimento di cavalleria corazzata era a Fulda dal 1972 **[A]** `[STRIPES-OPA]`; il ruolo di copertura del varco
e la scelta della zona come via principale verso Francoforte sono documentati già negli anni '60 **[M]**
`[STRIPES-1964]`.

### 4.6 Difesa aerea della zona

Riferimento: dossier 04 §1.2, §2.3, §4.2. Aggiunte di questo dossier:

| Elemento | Posizione | Periodo | Conf. |
|---|---|---|---|
| **Wasserkuppe**, stazione radar | 50,4976; 9,9363 (vetta) | dopo il 1945 USAF, poi forze tedesche; fino a quattro radome; negli anni '60 centro di controllo missili collegato a 14 batterie HAWK di confine | [A] posizione; [M] radome `[WIKI-WASK]`; [M] 14 batterie (04) |
| **Battaglione I-HAWK di Wildflecken** | Wildflecken | fino alla disattivazione; sigla in conflitto: 3/59 o 3/52 ADA | [M] `[UAG-10]` |
| **Batteria I-HAWK di Reiterswiesen** (Bad Kissingen) | villaggio 50,1842; 10,0985 | 1984–1987 (batteria A del 1/1 ADA, poi A del 3/52) | [M] reparto; [B] posizione esatta `[UAG-10]` |
| Batteria D, 3/7 ADA, Bad Kissingen | Bad Kissingen | anni '80 | [M] `[UAG-69]` |
| 3/7 ADA (HAWK), comando a Schweinfurt | fuori riquadro a sud-est | 1979–83 almeno | [M] `[UAG-69]` |
| **Patriot** 2/43 ADA (Hanau), 4/43 ADA (Giessen) | fuori riquadro a ovest | dal 1985–86 | [M] `[UAG-10]` |
| Ex sito HAWK, poi Patriot, di Giessen-Annerod | 50,5756; 8,7380 | HAWK fino al 1982 circa, poi Patriot | [M] posizione; [B] date in conflitto `[UAG-10]` |
| Patriot 8/43 ADA, Giebelstadt | fuori riquadro | 1987–90 | [M] `[UAG-69]` |

**Per il gioco** (PROPOSTA): la batteria I-HAWK PIP II della slice ha una posizione permanente vicina a Reiterswiesen
e due o tre posizioni alternative a 5–15 km (dossier 04 §4.2: in tensione le batterie si spostavano anche ogni notte).
I Patriot di Hanau e Giessen sono fuori mappa, a protezione del retro: chi vola oltre il bordo ovest li incontra.
Coordinate delle batterie HAWK del 1986 tra Fulda e il confine: **non trovate** (lacuna già aperta nel dossier 04).

### 4.7 Il lato RDT e l'ingresso

- **Confine** sul Rasdorfer Berg e lungo la Werra **[A]**. Dal lato RDT: zona proibita di 5 km e fascia di 500 m con
  recinzioni, fossi anticarro e torri **[A]**. Da modellare: è un riferimento visivo forte di notte (illuminazione dei
  valichi) e un segnale per il navigatore.
- **Valichi stradali** nel riquadro: Herleshausen–Wartha (A4) a nord, fuori riquadro di poco; **Philippsthal–Vacha
  (B62) non era un valico nel 1986**: solo merci fino al 1962, poi il ponte sulla Werra resta chiuso fino al 12/11/1989
  **[M]** (de.wikipedia, *Innerdeutsche Grenze*; estratti di hessenschau e komoot, citati in `tools/mondo/militare.json`);
  lì il confine è un tratto chiuso e illuminato come gli altri (prima diceva «valico [M]»;
  *corretto secondo `tools/mondo/README.md`, nodo 37, che cita de.wikipedia e altre fonti, 2026-12-04*); Rasdorf–Geisa riaperto il 19 novembre 1989 (non esistente come valico nel 1986) **[M]**
  `[GHD-RAS]`.
- **Ingresso del Prizrak** (PROPOSTA): dalle basi della 16ª armata aerea (Großenhain, 284 km da Fulda, CALCOLO) a
  bassa quota sul Thüringer Wald, poi una delle tre porte: valle della Werra (nord, verso Bad Hersfeld), Rhön (centro,
  verso Fulda, sotto la Wasserkuppe), Saale franconica (sud, verso Bad Kissingen).

### 4.8 Bersagli della slice

| # | Bersaglio | Coordinate | Struttura | Difese | Valore |
|---|---|---|---|---|---|
| 1 | Batteria I-HAWK **americana** (posizione di Reiterswiesen o alternativa); nel 1986 in Assia non c'è nessun HAWK della Luftwaffe (*corretto secondo il dossier 30 §1.2 n. 7, 2026-12-04*) | ~50,18; 10,10 (STIMA) | radar PAR, CWAR, 2 HPI, 6 rampe, generatori; superficie circa 300 × 300 m (STIMA) | se stessa; Stinger o Vulcan (STIMA) | apertura del corridoio |
| 2 | Stazione radar della Wasserkuppe | 50,4976; 9,9363 | radome su vetta a 950 m; antenne e generatori | HAWK vicini | occhi sul varco |
| 3 | Svincoli di Kirchheim e Hattenbach | 50,8361; 9,5793 / 50,8135; 9,5429 | viadotti e rampe in calcestruzzo | nessuna in pace | rinforzi del V Corpo (A4, A5, A7) |
| 4 | Sickels AAF (elicotteri dell'11° rgt.) | ~50,535; 9,645 | piazzali, hangar leggeri, carburante | Stinger, Vulcan (STIMA) | elicotteri anticarro contro le colonne |
| 5 | Deposito di Eichhof | 50,8556; 9,7233 | serbatoi e piazzali di carburante | nessuna | logistica del reggimento |
| 6 | Nodo ferroviario di Bebra | 50,9685; 9,7990 | scalo, ponti, apparati | nessuna | ferrovia verso Kassel e Fulda |
| 7 | Comando dell'11° rgt. (Downs Barracks) | Fulda (lacuna) | caserma in muratura | sicurezza | comando del varco |
| 8 | Point Alpha | 50,7237; 9,9323 | torre d'osservazione, baracche | osservazione | ricognizione e tensione politica |

### 4.9 Missioni di prova (PROPOSTA)

Tutte con il set minimo del dossier 04 §6.4 (TPS-43E, CRC, I-HAWK PIP II; facoltativi Gepard ed E-3).

1. **«Occhio della Rhön»** — *guerra fredda, ricognizione negabile.* Autunno 1986, notte senza Luna. Fotografare e
   registrare le emissioni della batteria I-HAWK e della Wasserkuppe senza essere tracciati. Ingresso dalla Rhön,
   uscita dalla Werra. Fallimento se il CRC chiude una traccia per più di 30 s. Serve a provare le bolle di scoperta, la
   Beryoza e il debriefing «tempo di esposizione per minaccia».
2. **«Porta aperta»** — *prima ora della guerra convenzionale.* Distruggere i radar della batteria I-HAWK (HPI per
   primi) con KAB-500L e designazione laser prima dell'arrivo della prima ondata del reggimento (finestra di 10 minuti).
   Prova la catena d'ingaggio di 30–35 s, il *notch* contro CWAR e HPI e lo spostamento notturno della batteria
   (posizione nota «vecchia di 6 ore» nel briefing).
3. **«Nodo di Kirchheim»** — *interdizione.* Far cadere una campata dei viadotti agli svincoli di Kirchheim o
   Hattenbach. Bersaglio fisso, grande, poco difeso, ma dietro la fascia HAWK: prova la navigazione bassa nelle valli
   di Werra e Fulda, la ricerca TV notturna e i danni alle strutture.
4. **«Cavalleria a terra»** — *colpo all'alba.* Attacco ai piazzali di Sickels AAF prima del decollo degli elicotteri
   anticarro. Bersaglio vicino alla città: regole d'ingaggio sui danni collaterali (§10.5 della visione), Stinger e
   Vulcan sul posto.
5. **«Fumo su Eichhof»** (facoltativa) — *guerra limitata.* Incendiare il deposito di carburante di Eichhof con il
   minimo di bombe e senza vittime civili; il fumo dell'incendio oscura la zona per le ondate successive (prova del
   modello di incendi e fumo, §9 della visione).

---

## 5. Pipeline proposta per il motore

### 5.1 Principi (dal progetto 688)

Ripresi da `[688-PIPE]` e applicati alla terra (PROPOSTA):
- uno script Python per passo, ambiente isolato (`python -I`), radice del progetto come argomento;
- un file `teatri.yaml` con i riquadri di questo dossier e la cella in metri;
- proiezione **azimutale equidistante** WGS84 centrata sul riquadro, celle quadrate, riga 0 a nord;
- ricampionamento bilineare con sovracampionamento 2 × 2 e media (anti-aliasing);
- download a tasselli con tentativi ripetuti; cache locale; verifica di allineamento contro una seconda fonte;
- PNG a 16 bit per il controllo umano; formato binario compresso senza perdite per il motore; JSON con proiezione,
  codifica, fonti, licenze, statistiche, errore massimo verificato;
- attribuzioni raccolte in automatico per i crediti.

### 5.2 Passi

1. **Scaricare**: Copernicus GLO-30 (AWS; release 2023_1 da CDSE per Iran nord-occidentale e Kars, §1.1); SRTM 1″ dove
   serve la superficie del 2000; EMODnet o ETOPO per il mare; CLC1990 (raster 100 m e vettore) o GLC_FCS30D 1985/1990;
   JRC GSW per l'acqua 1984–89; GHSL per l'edificato 1985; estratti OSM Geofabrik dei Länder o paesi.
2. **Ritagliare** al riquadro più un margine di 10 km (per l'orizzonte radar e le montagne sul bordo).
3. **Correggere l'epoca** (tabella §1.7): maschere di invasi e cave da SRTM; rete stradale filtrata e con le liste di
   aperture; oggetti del 1986 aggiunti a mano (confine interno, cantiere dell'alta velocità, basi chiuse).
4. **Ricampionare** sulla griglia del teatro: quota in u16 come in 688 (passo 0,25 m), copertura del suolo in u8 con
   una tabella di riclassificazione verso la palette del gioco.
5. **Derivare**: livelli di dettaglio, normali o ombreggiatura precalcolata per palette, distanza dall'acqua, maschera
   di bosco con altezza della chioma.
6. **Comprimere** senza perdite a blocchi (es. 256 × 256 celle), così il motore carica solo i blocchi vicini.
7. **Verificare**: quote note (§4.2), coste contro EMODnet, posizioni dei bersagli contro la griglia, anteprima PNG.

### 5.3 Formati e dimensioni stimate (CALCOLO e STIMA)

Celle quadrate; quota u16; copertura u8. Dimensioni grezze; la compressione senza perdite dei modelli di elevazione
riduce di solito del 40–60% (STIMA, da verificare come in 688), la copertura del suolo molto di più (lunghe file
uguali).

| Teatro / riquadro | Area | Cella base | Celle | Quota grezza | Copertura grezza | Download sorgenti (STIMA) |
|---|---|---|---|---|---|---|
| **Slice Fulda** | 122 × 121 km | **30 m** | 4070 × 4030 | 33 MB | 16 MB | 4 tasselli GLO-30 ≈ 120 MB; Hessen + Thüringen + Baviera OSM 1,3 GB |
| Europa centrale | 400 × 415 km | 60 m | 6670 × 6920 | 92 MB | 46 MB | ~25 tasselli ≈ 750 MB |
| N1 Nordkalotten | 390 × 400 km | 60 m | 6500 × 6670 | 87 MB | 43 MB | ~35 tasselli (molti piccoli) ≈ 600 MB |
| N2 Stretti danesi | 380 × 405 km | 60 m | 6330 × 6750 | 85 MB | 43 MB | ~25 tasselli ≈ 400 MB + EMODnet |
| S1 Anatolia orientale | 310 × 420 km | 60 m | 5170 × 7000 | 72 MB | 36 MB | ~15 tasselli ≈ 500 MB |
| S3 Azerbaigian iraniano | 355 × 375 km | 60 m | 5920 × 6250 | 74 MB | 37 MB | ~15 tasselli (release 2023_1) |

Più **pezze a 30 m** attorno a ogni bersaglio (es. 20 × 20 km, 0,9 MB di quota ciascuna) e livelli più grossolani
(120, 240, 480 m) che pesano in tutto circa un terzo del livello base (CALCOLO: 1/4 + 1/16 + …). Un teatro intero
starebbe tra 50 e 100 MB compresso (STIMA): accettabile anche per un gioco dall'estetica anni '90.

### 5.4 Che cosa generare per la vista 3D

- **Heightmap a più livelli**: 30 m nella slice e nelle pezze dei bersagli, 60 m nel teatro, poi 120–480 m per
  l'orizzonte (fino a 100–150 km di vista da quota alta). PROPOSTA: un solo file per teatro con la piramide dentro,
  blocchi di 256 × 256.
- **Copertura del suolo in palette**: circa 16 classi (acqua, paludi, urbano denso, urbano rado, industria, aeroporto,
  seminativo, prato, frutteto/vigneto, latifoglie, conifere, misto, brughiera, roccia, neve/ghiaccio, cava) ricavate
  dalle 44 classi CLC o dalle 35 GLC_FCS30D. Ogni classe ha una rampa di colori della palette a 256 colori; la
  luce e la notte si fanno con le colormap, come previsto (§13 della visione).
- **Oggetti**: edifici a blocchi solo nei centri abitati principali e attorno ai bersagli; tralicci dell'alta tensione
  (ostacolo vero per il volo basso, da OSM con filtro d'epoca); ponti come oggetti con campate distruggibili; bersagli
  modellati su misure pubbliche (HAS di 3ª generazione, GAMA, rampe HAWK). Alberi come fasce e macchie, non singoli.
- **Dati per i radar** (dossier 06): maschera di visibilità per ogni radar fisso precalcolata sull'heightmap del
  teatro; classe di clutter per cella dalla copertura del suolo.

### 5.5 Che cosa generare per la carta in stile sovietico

- **Strati vettoriali** dalla stessa sorgente: curve di livello (equidistanza tipica sovietica 20 m a 1:100 000 e 40 m
  a 1:200 000, **[M]**, da verificare su TM 30-548), idrografia, strade per classe, ferrovie, abitati (edificato GHSL
  1985), boschi, confini, ponti con annotazione «lunghezza–larghezza/portata» inventata ma plausibile (PROPOSTA).
- **Reticolo** Gauss-Krüger chilometrico e taglio dei fogli con la nomenclatura vera (§2.2).
- **Toponimi** in cirillico traslitterato come sulle carte sovietiche dei paesi esteri, con la variante latina per la
  traduzione (tabelle di §12 della visione).
- **Resa** a 640 × 480, 256 colori: colori ispirati (curve brune, acque azzurre, boschi verdi, strade principali
  arancio, edifici neri o arancio), font GOST nostro. Nessuna scansione d'epoca nel gioco (licenza incerta, §2.1).
- **Carta d'operazione**: sovrapposizione dei segni convenzionali sovietici (frecce, settori) e dei bersagli numerati
  in verde come sulle piante di città (§2.1).

### 5.6 Attribuzioni da riportare nei crediti

Copernicus DEM (testo in §1.1); EMODnet Bathymetry Consortium (CC BY 4.0); NOAA NCEI ETOPO 2022; Copernicus Land
Monitoring Service CLC1990; GLC_FCS30D (Liu, Zhang, Zhao 2023, CC BY 4.0); © OpenStreetMap contributors (ODbL); JRC
Global Surface Water; GHSL (Commissione europea). Da escludere o usare solo come consultazione: ESA CCI Land Cover
(uso commerciale soggetto ad approvazione), FABDEM (non commerciale), GRanD (non commerciale), carte sovietiche
(licenza incerta).

---

## 6. Lacune note

1. **Coordinate delle batterie HAWK** del 1986 tra Fulda e il confine, e della batteria di Reiterswiesen; sigla del
   battaglione di Wildflecken (3/59 o 3/52 ADA). Già lacuna del dossier 04.
2. **Posizioni esatte** di Downs Barracks, Sickels AAF, McPheeters e Daley Barracks, OP India e OP Romeo, Lehmgrube
   (Kettershausen), «NATO Site 14».
3. **Numero di HAS per base** in Germania, Danimarca, Norvegia e Turchia; spessori per generazione (anche lacuna del
   dossier 03).
4. **Depositi nucleari** (siti SAS) e depositi di carburante della rete CEPS: posizioni e struttura non raccolte.
5. **Viadotti della A7** e ponti sulla Fulda: coordinate e date (query OSM non riuscita per sovraccarico).
6. **Ponti sul Weser** e basi RAF del Basso Reno: non raccolti (settore NORTHAG fuori dal riquadro proposto).
7. **Carte sovietiche** di Germania Ovest e Norvegia: nessuna raccolta online libera trovata; licenza incerta.
8. **Fogli ONC e TPC d'epoca** per i tre teatri: elenco non verificato (PCL inaccessibile).
9. **Turchia**: posizione di Pirinçlik, basi di Bandırma e Balıkesir, comandi del 3° esercito e dei corpi
   d'armata nell'est.
10. **Iran**: stato delle basi e dei danni di guerra anno per anno; quale base ospitava quali aerei per anno.
11. **Golfo**: posizione dell'impianto di Abqaiq e delle batterie I-HAWK saudite.
12. **Norvegia**: quali basi avevano hangar in roccia oltre Bardufoss; siti radar costieri; posizione di Reitan.
13. **Quota del 1986** delle discariche di potassa della Werra (Monte Kali).
14. **Licenze** da riverificare: JRC GSW v1.4, GHSL, ArcticDEM, carte storiche nazionali.
15. **Equidistanza** delle curve di livello sovietiche per scala, da confermare su TM 30-548.

---

## 7. Bibliografia

*Nota del 2026-12-04:* le sigle citate nelle correzioni «secondo il dossier 30 §1.2» (per esempio `[NM-CAP]`, `[USAG-10]`)
sono nella bibliografia del dossier 30, non qui.

### Terreno, mare, copertura del suolo

- `[CDSE-DEM]` Copernicus Data Space Ecosystem, *Copernicus DEM — collection description*:
  https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/collections-description/COP-DEM
- `[AWS-DEM]` Registry of Open Data on AWS, *Copernicus Digital Elevation Model*: https://registry.opendata.aws/copernicus-dem/
- `[OT-DEM]` OpenTopography, *Updated Copernicus Global 30m DEM now available*: https://opentopography.org/node/3557
- `[VERIF]` Richieste HEAD del 30/10/2026 su https://copernicus-dem-30m.s3.amazonaws.com/ e
  https://copernicus-dem-90m.s3.amazonaws.com/; quattro tasselli GLO-90 N50–51 E009–010 per le statistiche.
- `[LPDAAC-CMP]` LP DAAC, *DEM Comparison Guide*: https://lpdaac.usgs.gov/documents/642/DEM_Comparison_Guide.pdf
- `[ASTER-UG]` NASA, *ASTGTM User Guide V3*: https://www.earthdata.nasa.gov/s3fs-public/2025-04/ASTGTM_User_Guide_V3.pdf
- `[FABDEM]` Fathom, *FABDEM*: https://www.fathom.global/product/global-terrain-data-fabdem/ ; catalogo GEE:
  https://gee-community-catalog.org/projects/fabdem/ ; FathomDEM: https://zenodo.org/records/14511570
- `[KV-DTM10]` data.norge.no, *DTM 10 Terrengmodell (UTM33)*:
  https://data.norge.no/en/datasets/f9bbaf1a-6805-3876-82b4-12355366ef7e/dtm-10-terrengmodell-utm33-2020
- `[ETOPO]` NOAA NCEI, *ETOPO 2022*: https://doi.org/10.25921/fd45-gt74
- `[GEBCO]` GEBCO, *Gridded bathymetry data*: https://www.gebco.net/
- `[688-PIPE]` Progetto gemello: `/home/randolph/Claude/melchior-688/docs/02_pipeline_dati.md` (EMODnet:
  https://ows.emodnet-bathymetry.eu/wcs)
- `[CLC90]` Copernicus Land Monitoring Service, *CORINE Land Cover 1990*:
  https://land.copernicus.eu/en/products/corine-land-cover/clc-1990
- `[CLC-COV]` GISAT per CLMS, *CLC seamless data coverage, v2020_20u1* (24/02/2020):
  https://land.copernicus.eu/en/technical-library/clc-country-coverage-1990-2018-v20u1/@@download/file
- `[GLCFCS]` Liu, Zhang, Zhao, *GLC_FCS30D* (2023): https://doi.org/10.5281/zenodo.8239305 ; Zhang et al., ESSD 16, 1353
  (2024): https://essd.copernicus.org/articles/16/1353/2024/ ; catalogo: https://gee-community-catalog.org/projects/glc_fcs/
- `[CCI-LIC]` *ESA CCI licence (satellite land cover)*: https://cds.climate.copernicus.eu/licences/satellite-land-cover
- `[WC]` ESA WorldCover: https://esa-worldcover.org/
- `[GSW]` JRC Global Surface Water, *Monthly History v1.4*:
  https://developers.google.com/earth-engine/datasets/catalog/JRC_GSW1_4_MonthlyHistory ; JRC:
  https://data.jrc.ec.europa.eu/dataset/jrc-gswe-global-surface-water-explorer-v1
- `[GRAND]` Global Dam Watch: https://www.globaldamwatch.org/ ; metadati UNEP/GRID:
  https://datacore-gn.unepgrid.ch/geonetwork/srv/api/records/7c2fde9b-03cf-4ec5-8d52-b91c8cff145b
- `[GHSL]` Global Human Settlement Layer: https://human-settlement.emergency.copernicus.eu/
- `[GEOFAB]` Geofabrik: https://download.geofabrik.de/europe.html , https://download.geofabrik.de/europe/germany.html ,
  https://download.geofabrik.de/asia.html
- `[OSM-LIC]` OpenStreetMap, *Copyright and License*: https://www.openstreetmap.org/copyright
- `[OHM]` OpenHistoricalMap: https://www.openhistoricalmap.org/
- `[NOM]` Nominatim (OpenStreetMap), interrogato il 30/10/2026: https://nominatim.openstreetmap.org/

### Strade, ferrovie, cambiamenti

- `[DEWIKI-A66]` Wikipedia (de), *Bundesautobahn 66*, elenco delle aperture: https://de.wikipedia.org/wiki/Bundesautobahn_66
- `[HS-A66]` *Vor zehn Jahren wurde der A-66-Tunnel in Osthessen eröffnet*:
  https://www.heidelberg24.de/deutschland/in-osthessen-eroeffnet-vor-zehn-jahren-wurde-der-66-tunnel-zr-93302019.html
- `[WIKI-NBS]` Wikipedia, *Hanover–Würzburg high-speed railway*:
  https://en.wikipedia.org/wiki/Hanover%E2%80%93W%C3%BCrzburg_high-speed_railway ; *Landrücken Tunnel*:
  https://en.wikipedia.org/wiki/Landr%C3%BCcken_Tunnel ; Structurae: https://structurae.net/de/bauwerke/landrueckentunnel
- `[GHD-RAS]` German History in Documents, *Verkehr an der Grenzöffnung bei Rasdorf, 19. November 1989*:
  https://germanhistorydocs.org/de/ein-neues-deutschland-1990-2023/verkehr-an-der-grenzoeffnung-bei-rasdorf-in-hessen-19-november-1989

### Carte d'epoca

- `[BL-SOV]` British Library, *Soviet military mapping of the Cold War era*:
  https://www.bl.uk/stories/blogs/posts/soviet-military-mapping-of-the-cold-war-era
- `[REDATLAS]` J. Davies, A. J. Kent, *The Red Atlas*, University of Chicago Press, 2017; recensione WAML:
  https://waml.org/waml-information-bulletin/49-3/review-the-red-atlas/
- `[TM30-548]` US Army, *TM 30-548 Soviet Topographic Map Symbols* (1958): https://archive.org/details/TM30-548
- `[NG-SOV]` National Geographic, *Soviet map symbols*:
  https://www.nationalgeographic.com/culture/article/maps-soviet-symbols-spy-cartography-posters
- `[CIA-ROADS]` CIA, *Roads in the USSR and the interpretation of road symbols on Soviet maps*:
  https://www.cia.gov/readingroom/node/1615005
- `[CIA-SMG]` CIA, *Soviet mapping of Germany (Federal Republic)*:
  https://www.cia.gov/readingroom/document/cia-rdp80-00809a000500800241-3
- `[UGA]` University of Georgia, *Soviet Military Topographic Maps*: https://www.libs.uga.edu/magil/collections/maps/soviet
- `[NDL-TR]` National Diet Library, serie sovietica 1:200 000 della Turchia: https://ndlsearch.ndl.go.jp/books/R100000002-I031876152
- `[EVG]` East View Geospatial, profili per paese: https://geospatial.com/country_profiles/iran/ ,
  https://geospatial.com/country_profiles/turkiye/ , https://geospatial.com/?p=19429
- `[INL]` Inlibris, catalogo antiquario delle serie dello Stato Maggiore: https://inlibris.com/item/bn58425/
- `[VLAS]` P. Vlasenko, carte topografiche sovietiche: http://maps.vlasenko.net/
- `[OSM-TALK]` Lista OSM, *Licence of Soviet military topographic maps* (2010):
  https://lists.openstreetmap.org/pipermail/talk/2010-June/051196.html
- `[PCL]` Perry-Castañeda Library Map Collection: https://maps.lib.utexas.edu/maps/ ; descrizione:
  https://wiki.openstreetmap.org/wiki/Perry-Casta%C3%B1eda_Library_Map_Collection
- `[NYU-S4]` *Central Europe 1:100,000, sheet S4: Fulda* (GSGS/AMS, 1944): https://geo.nyu.edu/catalog/princeton-x346d704j

### Bersagli e installazioni

- `[DEWIKI-MUT]` Wikipedia (de), *Mutlanger Heide*: https://de.wikipedia.org/wiki/Mutlanger_Heide
- `[UAG-56FA]` usarmygermany.com, *56th FA Brigade (2)*:
  https://www.usarmygermany.com/Units/FieldArtillery/USAREUR_56th%20FA%20Bde%202.htm
- `[BW-WALD]` burgen-web.de, *Heilbronn – Waldheide*: https://burgen-web.de/waldheide.htm
- `[MD-KETT]` museum-digital (Renania-Palatinato), scheda con la Lehmgrube di Kettershausen:
  https://rlp.museum-digital.de/pdf/object/79593.pdf?lang=en
- `[BT-PII]` Deutscher Bundestag, Drucksache 10/2909: https://dserver.bundestag.de/btd/10/029/1002909.pdf
- `[HE-GAMA]` Historic England, *Cruise missile shelter complex, Greenham Common*:
  https://historicengland.org.uk/listing/the-list/list-entry/1021040
- `[GS-GLCM]` generalstaff.org, *Cold War geodesy — GLCM* (letto tramite estratto del motore di ricerca; il sito blocca
  gli accessi automatici): https://generalstaff.org/WW3/GEO/CW_Geodesy_GLCM.htm
- `[SP-HAS]` Secret Projects forum, dimensioni degli HAS: https://www.secretprojects.co.uk/posts/931230/
- `[WBDG-HAS]` USAF, *Hardened Aircraft Shelters* (AFMAN): https://stg.wbdg.org/FFC/AF/AFMAN/141182_Hardened_Aircraft_Shelters.pdf
- `[UAG-10]` usarmygermany.com, *10th ADA Brigade*: https://usarmygermany.com/Units/Air%20Defense/USAREUR_10th%20ADA%20Bde.htm
- `[UAG-69]` usarmygermany.com, *69th ADA Brigade*: https://usarmygermany.com/Units/Air%20Defense/USAREUR_69th%20ADA%20Bde.htm
- `[UAG-108]` usarmygermany.com, *108th ADA Brigade*: https://usarmygermany.com/Units/Air%20Defense/USAREUR_108th%20ADA%20Bde.htm
- `[UAG-FULDA]` usarmygermany.com, *Fulda*: https://www.usarmygermany.com/USAREUR_City_Fulda.htm
- `[WIKI-OPA]` Wikipedia, *Observation Post Alpha*: https://en.wikipedia.org/wiki/Observation_Post_Alpha
- `[LAGIS]` LAGIS Hessen, gazzettiere storico: https://www.lagis-hessen.de/en/subjects/idrec/sn/ol/id/63102201008
- `[STRIPES-OPA]` Stars and Stripes, *Memorial marks US observation post on East German border*:
  https://stripes.com/travel/memorial-marks-us-observation-post-on-east-german-border-1.311109
- `[STRIPES-1964]` Stars and Stripes, *Riding high, 1964*: https://www.stripes.com/blogs/from-the-archives/riding-high-1964-1.479619
- `[WIKI-WASK]` Wikipedia, *Wasserkuppe*: https://en.wikipedia.org/wiki/Wasserkuppe ; forum DCS (radome):
  https://forum.dcs.world/topic/372713-wasserkuppe-radar-station-and-fliegerhorst
- `[XAT-NOR]` Xataka, sulle opere sotterranee norvegesi (fonte debole):
  https://www.xatakaon.com/magnet/during-the-cold-war-norway-built-underground-defenses-against-the-soviets-russias-invasion-of-ukraine-has-revived-them
- `[MIG-BAR]` MiGFlug, *Bardufoss* (fonte debole): https://migflug.com/cz/?p=25548
- Dossier del progetto: `04_radar_e_difesa_aerea_nato.md` (§1.2, §2.3, §4.2, §5, §6.4), `05_dottrina_vvs_e_operazione_aerea.md`
  (§1.4–1.6, §2.2, §7).
