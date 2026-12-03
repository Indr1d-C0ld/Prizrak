# 02 — Sensori, radar, guerra elettronica e cockpit dei velivoli sovietici, 1983–1989 (dossier per «Prizrak»)

> Ambito: sensori elettro-ottici d'attacco, sensori IR aria-aria, radar di bordo, guerra elettronica, cockpit e
> interfaccia, navigazione e collegamenti dei velivoli tattici sovietici in servizio o in prova tra il 1983 e il 1989.
> Scopo: dare al gioco parametri reali per modellare i sensori del Prizrak e quelli degli altri aerei sovietici, e
> proporre una dotazione credibile per un caccia-attaccante stealth fittizio entrato in servizio verso il 1987–88.
> Compilato: 30 ottobre 2026. Riferimenti alla visione: §5, §7, §8.1, §12 di `docs/00_VISIONE.md`.

---

## 0. Convenzioni e avvertenze

**Unità.** km, m, km/h, kg, GHz, °. Le portate sono in km salvo indicazione. "Az" = azimut, "el" = elevazione.

**Confidenza** (marcata accanto a ogni dato):
- **[A]** alta: fonte primaria, oppure due o più fonti indipendenti concordi.
- **[M]** media: una sola fonte affidabile (monografia, sito tecnico serio, manuale di simulatore costruito su
  documentazione), oppure conoscenza consolidata non riverificata in questa sessione.
- **[B]** bassa: stima, fonte debole (forum, sito divulgativo), oppure fonti in conflitto.

**STIMA** = valore proposto per il gioco, non dato storico. **FINZIONE** = elemento inventato per il Prizrak.

**Sigle delle fonti** tra parentesi quadre, es. `[AW-SU24M]`. Elenco con URL nella §9.

**Avvertenza generale.** Le cifre sovietiche "da catalogo" (portate di scoperta, di aggancio) sono spesso valori di
specifica, misurati in condizioni ideali e su bersagli standard ("tipo caccia", 3–5 m² per i radar). Le monografie
russe le riportano senza dire bersaglio, quota e probabilità. Nel gioco vanno trattate come portate al 50% circa di
probabilità di scoperta su un caccia non stealth, e scalate con l'equazione radar o con il contrasto IR reale.
Molti valori di dettaglio (frequenze esatte, potenze, PRF) restano riservati.

### 0.1 Bande di frequenza (lettere NATO, usate nel resto del dossier)

| Lettera NATO | Frequenze | IEEE indicativo | Esempi rilevanti |
|---|---|---|---|
| D | 1–2 GHz | L | radar di scoperta a lungo raggio |
| E/F | 2–4 GHz | S | E-3 AWACS (AN/APY-1), radar 3D |
| G/H | 4–8 GHz | C | Patriot (AN/MPQ-53), parte dei radar di tiro |
| I/J | 8–20 GHz | X/Ku | radar dei caccia, HAWK, Nike Hercules (tiro), seeker |

Fonte: convenzione NATO standard **[A]**. Abbinamento ai sistemi: conoscenza consolidata **[M]**.

---

## 1. Sistemi elettro-ottici d'attacco

### 1.1 Sintesi

| Sistema | Tipo | Aereo | Servizio | Prestazioni chiave | Conf. |
|---|---|---|---|---|---|
| Kaira-23 (izd. 16S1) | TV + laser designatore, integrato | MiG-27K | adottato 26/7/1980 | TV 16°×12° e 4°40'×3°20'; carro a 6 km; deflessione 0…−160° el, ±35° az | [M] `[WR-KAIRA]` |
| Kaira-24 (LTPS-24) | TV + laser designatore, integrato | Su-24M | adottato giugno 1983 | come Kaira-23; prisma che devia fino a 160° in basso e indietro | [M] `[WR-KAIRA]` `[AW-SU24M]` |
| Klen-PS / Klen-PM / Klen-54 | telemetro-designatore laser, senza TV | Su-25, Su-17M3/M4, MiG-27M/D | fine anni '70–1981 | misura distanza; designazione da 7–8 km | [B] `[REDOV-AIK]` `[BIZ-KLEN]` |
| Shkval (I-251) con laser Prichal | TV stabilizzata + laser | Su-25T (poi Ka-50) | prove 1984–90; Prichal in produzione dal 1988 | 23×; 27°×36° e 0,7°×0,9°; carro a 8–10 km | [M] `[AW-SU25T]` `[RA-SU25T]` |
| Merkuriy | TV a bassa luminosità, in pod | Su-25T (previsto) | prove fine anni '80 | campo 5,5°×7,3°; poco meno di 10 km; ottica non stabilizzata | [B] `[RA-SU25T]` `[SP-MERK]` |
| Khod (MTpS) | termico, in pod | Su-25TM (previsto) | ordinato ago. 1984; visto nel 1993 | nessun dato pubblico | [M] `[AW-SU25T]` |
| Chaika-1 | visore elettro-ottico | Su-24 (prima del M) | anni '70 | immagine verde-bianca, spesso illeggibile | [M] `[AW-SU24]` |

### 1.2 Kaira (MiG-27K) e Kaira-24 (Su-24M)

- **Sviluppo.** TsKB «Geofizika» di Mosca, capo progettista D. M. Khorol, dal 1973 su un laboratorio volante An-26
  **[A]** `[AW-SU24M]` `[WR-KAIRA]`.
- **MiG-27K.** Primo volo del prototipo il 30/12/1974; produzione a Irkutsk dal 1978; adozione col decreto del
  26/7/1980; 217 aerei costruiti in tutto **[M]** `[WR-KAIRA]`. Una fonte dice "ritirato nel 1985" **[B]**
  `[TI-KAIRA]`: contrasta con altre fonti e va trattata come errata o riferita a un reparto.
- **Su-24M.** Kaira-24 provata dal 1976 sul T6M-22; adottata nel giugno 1983 **[M]** `[WR-KAIRA]` `[AW-SU24M]`.
  Montata a metà fusoliera, sotto, per ridurre l'effetto delle oscillazioni; nel MiG-27K stava nel muso **[A]**.
- **Canale TV.** Telecamera KT-11S con vidicon; obiettivi da 40 mm e 140 mm; campo largo 16°×12°, stretto
  4°40'×3°20' (circa 3,5×) **[M]** `[WR-KAIRA]`. Una fonte parla di passaggio "a ingrandimento sei volte" tra i due
  campi **[B]**. Blocco elettronico per migliorare l'immagine in foschia e poca luce **[M]**.
- **Stabilizzazione.** Giroscopio GS-11S: riduce il tremolio della linea di mira di 60 volte **[M]**.
- **Brandeggio.** Linea di mira da 0° a −160° in elevazione (cioè fino a sotto e dietro l'aereo) e ±35° in azimut
  **[A]** `[WR-KAIRA]` `[AW-SU24M]` `[TI-KAIRA]`. Ricevitore laser 0…−40° el **[M]**.
- **Laser.** Vetro al neodimio con lampada allo xeno (quindi 1,06 µm), cinque cadenze di impulso, raffreddamento a
  liquido **[M]** `[WR-KAIRA]`. Errore di distanza ≤ 7 m a 8 km **[M]**.
- **Aggancio delle armi** (visibilità meteo 10 km) **[M]** `[WR-KAIRA]`:

| Arma | Guida | Aggancio / lancio | CEP |
|---|---|---|---|
| KAB-500L | laser semiattiva | aggancio 3,5–6 km | 5–6 m |
| KAB-500Kr | TV a correlazione | aggancio di un aereo parcheggiato 5–9 km | 4–5 m |
| Kh-25 (L) | laser | lancio 3–7 km | 3–3,5 m |
| Kh-29T | TV | lancio 8–12 km | 3–4 m |

- **Novità della Kaira-24.** Con la Klen (Su-17M3, MiG-27M/D) le KAB laser si sganciavano solo in picchiata. Con la
  Kaira anche in volo livellato e in leggera salita, perché il prisma illumina la bomba che cade dietro l'aereo
  **[M]** `[AW-SU24M]`.
- **Uso.** Modi PMS (mira manovrando l'aereo), PKS, AKS (inseguimento automatico corretto, per KAB e missili), AK di
  riserva **[M]** `[WR-KAIRA]`. Sequenza tipica col Kh-29T: trova il bersaglio, metti la marca sull'HUD, misura col
  laser, affina sul monitor TV, passa al campo stretto, aggancia **[M]**. Dopo il lancio in AKS il pilota poteva
  manovrare fino a 3 g e 90° di inclinazione **[M]**.
- **Come appariva.** Monitor TV monocromatico IT-23 / IT-23M nel cockpit (sul Su-24M davanti al navigatore) **[M]**
  `[WR-KAIRA]` `[AW-SU24M]`.
- **Limiti.** Solo diurno **[A]** `[TI-KAIRA]` `[WR-KAIRA]`. I modi a correlazione vogliono terreno vario, ben
  illuminato e contrastato (contrasto ≥ 0,2) **[M]**. Nebbia e foschia degradano; con nubi basse niente profilo di
  salita del Kh-29T **[M]**. Otturatore automatico contro il Sole **[M]**. Sul MiG-27K un solo pilota doveva fare
  tutto: carico di lavoro alto **[M]**.

### 1.3 Klen e Prichal

- **Klen** (UOMZ): telemetro-designatore laser senza canale TV. Varianti Klen-PS (Su-25, Su-17M3), Klen-PM
  (MiG-27M/D), Klen-54 (Su-17M4) **[B]** `[REDOV-AIK]` `[BIZ-KLEN]`.
- **Prestazioni.** Misura di distanza fino a circa 10 km con errore ≤ 5 m; designazione da 7–8 km **[B]** (fonti
  divulgative in conflitto). Angoli di brandeggio: non trovati.
- **Uso.** Il pilota mira col collimatore e il laser segue la linea di mira; le KAB-L richiedono la picchiata **[M]**
  `[AW-SU24M]`. Sul Su-25 serve anche come telemetro per le armi non guidate **[B]**.
- **Prichal.** Telemetro-designatore laser del complesso Shkval (Su-25T, poi Ka-50), UOMZ, produzione dal 1988
  **[B]** (citazione di catalogo su forum, `[DCS-PRICHAL]`).

### 1.4 Shkval, Merkuriy, Khod (Su-25T e Su-25TM)

- **Shkval** (Zavod di Krasnogorsk): TV giornaliera stabilizzata nel muso, 23× nel campo stretto **[A]**
  `[AW-SU25T]` `[RA-SU25T]`. Campi 27°×36° e 0,7°×0,9° **[M]** `[RA-SU25T]`. Riconoscimento di un carro a 8–10 km
  **[M]** `[AW-SU25T]`; scoperta e aggancio TV fino a 12 km **[B]** `[RA-SU25T]`. Brandeggio +15…−80° el, ±25° az
  **[M]** `[RA-SU25T]`. Il pilota sceglie il bersaglio sul monitor; il resto è automatico **[M]** `[AW-SU25T]`.
- **Stato nel 1983–89.** Su-25T deciso nel 1979; prove dal 1984; prove di Stato quasi concluse solo alla fine del 1990;
  pochi esemplari **[M]** `[AW-SU25T]`. Nel periodo del gioco è un sistema in prova, non di reparto.
- **Merkuriy.** Pod TV a bassa luminosità sotto la fusoliera, sviluppato da MNITI **[B]** `[SP-MERK]`. Campo 5,5°×7,3°,
  scoperta e aggancio poco sotto i 10 km, ottica non stabilizzata **[B]** `[RA-SU25T]`. Immagine stretta su CRT,
  immagine larga sull'HUD **[B]** `[RA-SU25T]`. Giudicato deludente, da sostituire col Khod **[B]** `[SP-MERK]`.
- **Khod.** Termico in pod, decisione VPK dell'agosto 1984, capofila TsKB «Geofizika» **[M]** `[AW-SU25T]`.
  Esposto sotto un Su-25T nel 1993 **[M]** `[AW-SU25T]`. Nessuna prestazione pubblica trovata.

### 1.5 Quanto era indietro l'URSS sull'immagine termica?

| Lato | Sistema termico | Entrata in servizio | Conf. |
|---|---|---|---|
| USA | TRAM (A-6E), FLIR + laser in torretta | 1979 circa | [M] |
| USA | Pave Tack (F-111F), FLIR + laser | 1981–82 | [M] |
| USA | IRADS dell'F-117A (FLIR + DLIR) | 1983 | [M] |
| USA | LANTIRN, primo pod di navigazione consegnato | 31/3/1987 | [A] `[ENW-LANTIRN]` |
| URSS | Khod in pod (Su-25TM) | ordinato 1984, mostrato 1993, mai in reparto | [M] `[AW-SU25T]` |
| URSS | Agava, primo termico da carro: prototipo 1982, 17 esemplari | Agava-2 di serie solo dal 1992 | [M] `[ODB-AGAVA]` |
| URSS | Zima, scanner IR a righe da ricognizione (Su-24MR) | 1985 circa | [B] |

**Conclusione [M].** Nel 1983–89 nessun aereo tattico sovietico di reparto aveva un sensore termico a immagine per
l'attacco. Esistevano inseguitori IR a punto (TP-23, KOLS, OLS-27), scanner IR da ricognizione e prototipi. Il ritardo
reale sull'immagine termica d'attacco è di **circa 8–10 anni** rispetto agli USA (Pave Tack 1981 contro sistemi
sovietici di serie solo negli anni '90) **[B]** (stima del compilatore dalle date sopra). La visione (§7.1) è quindi
corretta. Un termico sul Prizrak nel 1987–88 è credibile solo come apparato sperimentale, con prestazioni modeste.

### 1.6 Implicazioni per il gioco (elettro-ottici)

- **Parametri.** Per ogni sensore: campo largo/stretto (°), risoluzione equivalente (righe TV), ingrandimento,
  brandeggio, soglia di luce (lux) e di contrasto, portata laser, cadenza laser. Scoperta e riconoscimento con criteri
  di Johnson (righe sul bersaglio) e attenuazione atmosferica dalla visibilità meteo.
- **Limiti da far sentire.** La TV Kaira è cieca di notte senza Luna o bengala; il Merkuriy funziona col chiaro di
  luna ma senza stabilizzazione trema e satura sui lampi. Il laser si ferma su nubi, foschia, fumo. La Kaira-24 consente
  lo sgancio livellato, la Klen no.
- **Interfaccia.** Monitor monocromatico con rumore di vidicon, persistenza e "bruciature" su fonti intense.

---

## 2. Sensori IR passivi aria-aria (IRST)

### 2.1 Sintesi

| Sistema | Aereo | Campo di ricerca | Scoperta | Inseguimento | Laser | Conf. |
|---|---|---|---|---|---|---|
| TP-23M | MiG-23ML | n.d. | 35 km in coda, cielo libero | n.d. | no | [M] `[AW-MIG23ML]` |
| KOLS (OEPS-29) | MiG-29 (1983) | ±30° az, ±15° el; ciclo 3,5 s (2 s su ±15°) | 15 km in coda (altrove "15–35 km") | 12 km stabile; 8–10 km aggancio | 200–6500 m | [M] `[AW-MIG29]` |
| OLS-27 (OEPS-27) | Su-27 (1984–85) | ricerca 120°×75°; finestre 60°×10°, 20°×5°, 3°×3° | 50 km in coda, 15 km di fronte | > 25°/s | 0,3–3 km (aria), 0,3–5 km (suolo) | [M] `[AW-SU27]` |
| OLS-M | MiG-29M (prove 1986–91) | n.d. | 35 km in coda, 10 km di fronte; TV 10 km (riconosc. 6 km) | n.d. | fino a 8 km, designa a terra | [M] `[AW-MIG29M]` |

### 2.2 Dettagli

- **Origine.** KOLS e OLS-27 vengono dalla stessa scuola (TsKB «Geofizika», Khorol); OLS-27 ha più portata e un
  rivelatore a banda più larga **[A]** `[AW-SU27]` `[AW-MIG29]`.
- **Principio.** Sensore IR che scansiona con uno specchio su giunto cardanico, più telemetro laser coassiale; l'IR
  dà gli angoli, il laser la distanza **[A]** `[AW-SU27]` `[AW-MIG29]`. Precisione OLS-27: 5' in angolo, 10 m in
  distanza **[M]** `[AW-SU27]`.
- **Valori di specifica.** OLS-27: requisito di 50 km su un caccia con motori al massimo, a quota media e meteo buono;
  aggancio in una finestra 3°×3° ad almeno il 70% della portata di scoperta **[M]** `[AW-SU27]`. Le cifre reali in
  servizio sono probabilmente più basse **[B]**.
- **Contraddizione KOLS.** La stessa fonte dà 15 km (scheda tecnica) e "15–35 km" (descrizione dei modi) **[B]**
  `[AW-MIG29]`. Usare 15 km in coda come valore base.
- **Fronte.** KOLS di prima serie vedeva bene solo in coda; il fronte arriva con OLS-M a rivelatore raffreddato in
  profondità **[M]** `[AW-MIG29M]`. OLS-27 dichiara 15 km di fronte **[M]**.
- **Limiti.** Solo con visibilità ottica: nubi e pioggia lo accecano **[A]** `[AW-SU27]` `[AW-MIG29]`. Il telemetro
  laser emette (rilevabile solo da ricevitori laser, rari sugli aerei NATO dell'epoca) **[B]**. Sole e nubi illuminate
  danno falsi bersagli **[B]**.
- **Vantaggio decisivo.** Il sensore è passivo: permette di attaccare a radar spento **[A]** `[AW-MIG29]`. Per il
  Prizrak è l'arma aria-aria principale. Vale anche al contrario: la RCS bassa non riduce la firma IR.

### 2.3 Casco Shchel-3UM

- **Che cos'è.** Sistema di designazione montato sul casco, ZShK «Arsenal» di Kiev, capo progettista A. K. Mikhailik;
  mirino sul casco più sensori ottici in cabina che leggono la rotazione della testa **[A]** `[AW-SU27]` `[AW-MIG29]`.
- **Campo.** ±60° az, da −15° a +60° el; velocità della linea di mira fino a 20°/s **[M]** `[AW-SU27]`.
- **Uso.** Il pilota guarda il bersaglio e preme: gli angoli vanno al KOLS/OLS, al radar e al seeker dell'R-73; se il
  seeker aggancia per primo si lancia stimando la distanza a occhio **[A]** `[AW-MIG29]` `[AW-SU27]`.
- **Aspetto.** Un anello luminoso (reticolo) davanti all'occhio destro, collimato; nessuna immagine **[B]**.
- **Casco di volo.** ZSh-7A con maschera KM-35 sul MiG-29 **[M]** `[AW-MIG29]`.

### 2.4 Implicazioni per il gioco (IRST)

- **Parametri.** Portata di scoperta come funzione dell'intensità IR del bersaglio (W/sr per aspetto e regime motore,
  dal modello di firma IR del §6 della visione), della trasmissione atmosferica e del fondo (cielo o terra).
  Campo e tempo di scansione come in tabella: un bersaglio fuori finestra non si vede.
- **Comportamenti.** Il laser misura solo sotto i 3–6 km: oltre, la distanza è stimata (triangolazione, quota, o radar
  in un solo impulso). Bersagli in salita sul cielo freddo si vedono meglio di quelli bassi sul terreno caldo.
- **Da far sentire.** Silenzio radio totale ma portata corta, accecamento da nubi e Sole, falso aggancio sui bengala.

---

## 3. Radar di bordo

### 3.1 Sintesi

| Radar | Aereo | Servizio | Banda | Portata (caccia) | Look-down | NATO | Conf. |
|---|---|---|---|---|---|---|---|
| Orion-A | Su-24, Su-24M | 1974–75 | n.d. | 150 km su "oggetto tipico" (a terra) | radar d'attacco, mappa | n.d. | [M] `[AW-SU24]` |
| Relyef | Su-24, Su-24M (anche MR, MP) | 1974–75 | n.d. | n.d. | inseguimento del terreno | n.d. | [M] `[AW-SU24]` |
| Sapfir-23ML (N003) | MiG-23ML | fine anni '70 | X (~9 GHz per la serie) | 85 km (autom.), 50–55 km (manuale); 65 km secondo altra fonte | 25 km | High Lark | [B] `[AW-MIG23ML]` `[ENW-SAPFIR]` |
| Sapfir-23MLA-II (N008) | MiG-23MLD | anni '80 | X | 52 km; 75 km su bombardiere | 23 km | High Lark | [M] `[ENW-SAPFIR]` |
| N019 Rubin | MiG-29 (9-12, 9-13) | 1983 | X (3 cm) | 60–70 km; 40 km sul fondo | sì, Doppler | Slot Back | [M] `[AW-MIG29]` `[ENW-MIG29]` |
| N001 | Su-27 | 1984–85 | X (3 cm) | 100 km di fronte, 40 km in coda | sì, Doppler | Slot Back | [A] `[AW-SU27]` `[ENW-MECH]` |
| N010 Zhuk | MiG-29M | prove 1987–91 | X | 80 km | sì; mappa SAR, inseguimento terreno | n.d. | [M] `[AW-MIG29M]` |

### 3.2 Su-24: Orion-A e Relyef (sistema PNS-24 «Puma», poi PNS-24M «Tigr»)

- **Composizione PNS-24.** Radar frontale Orion-A, radar anticollisione Relyef, ricevitore passivo Filin, visore
  Chaika-1, inseguitore IR TP-23E, guida Kh-23 «Arkan/Delta», Doppler DISS-7, radioaltimetri RV-3MP e RV-18A1,
  piattaforma inerziale MIS-P, calcolatore Orbita-10, autopilota SAU-6 **[A]** `[AW-SU24]` `[RUW-SU24]`.
- **Orion-A.** Scoperta di un "oggetto tipico" a 150 km; distingue bersagli poco contrastati su terra e acqua;
  permette il bombardamento di tutte le bombe a caduta libera **[M]** `[AW-SU24]`. Fonti occidentali lo dicono a impulsi
  Doppler **[B]**. Banda, potenza e nome NATO: non trovati.
- **Relyef.** Radar monoimpulso che guarda avanti e in basso; dà al SAU-6 il profilo del terreno per il volo
  automatico o a direttore (contorno "MVK" a bassa quota) **[A]** `[AW-SU24]` `[RUW-SU24]`. Serve anche da
  telemetro **[M]** `[AW-SU24]`. Il Su-24 è il primo aereo sovietico progettato per le quote estremamente basse **[M]**.
- **Quota minima.** Le fonti divergono: "da 50 m" e 200 m sono entrambe citate **[B]**. Nessuna fonte primaria trovata.
- **Affidabilità.** All'inizio SAU-6 "acerbo", prove fino al 1976; guasti elettronici frequenti **[M]** `[AW-SU24]`.
- **Su-24M.** Sistema PNS-24M «Tigr-NS» con calcolatore TsVU-10-058K, Kaira-24 al posto del Chaika, Fantasmagoriya al
  posto del Filin, radioaltimetro unico RV-21 «Impuls» per tutte le quote **[A]** `[AW-SU24M]` `[RUW-SU24]`.

### 3.3 MiG-23ML: Sapfir-23ML

- Portata 85 km con guida automatica da terra, 50–55 km con antenna manuale; aggancio frontale 30–50 km **[M]**
  `[AW-MIG23ML]`. Altra fonte: 65 km in alta quota, 25 km in look-down **[M]** `[ENW-SAPFIR]`. Le due cifre
  contrastano: **[B]** come valore unico.
- La serie lavora a 3 cm, circa 9 GHz **[M]** `[ENW-SAPFIR]`. N008: 1 kW medi, 60 kW di picco **[M]**.
- L'MLA introduce la spaziatura di frequenza tra radar della stessa formazione **[M]** `[ENW-SAPFIR]`.

### 3.4 MiG-29: N019 «Rubin» (RLPK-29)

- **Architettura.** Impulsi Doppler, antenna Cassegrain a polarizzazione rotata, scansione meccanica in az ed el;
  calcolatore digitale Ts100; elaborazione del segnale analogica **[A]** `[AW-MIG29]` `[ENW-MIG29]`.
- **Prestazioni.** Caccia a 60–70 km in cielo libero, fino a 40 km sul fondo; inseguimento durante la scansione fino a
  10 bersagli; aggancio a 40–50 km **[M]** `[AW-MIG29]`. Settore az ±70° (dal confronto con l'N010) **[M]**
  `[AW-MIG29M]`.
- **Limiti.** Doveva avere antenna piana ed elaborazione digitale per 100 km; ripiegò sull'architettura del
  Sapfir-23ML, con portata insufficiente per l'R-27 **[M]** `[ENW-MIG29]`.
- **Compromissione.** Il progettista Adolf Tolkachev passò i dati alla CIA; fu giustiziato nel 1986. Da qui l'N019M
  «Topaz» **[M]** `[ENW-MIG29]`. Per il gioco: la NATO conosce bene la firma dell'N019.

### 3.5 Su-27: N001 (RLPK-27)

- **Prestazioni.** Caccia a 100 km di fronte e 40 km in coda; 10 bersagli in inseguimento durante la scansione,
  1 attaccato, 2 missili guidati insieme; bersagli da 50–100 m a 25–27 km di quota **[A]** `[AW-SU27]` `[ENW-MECH]`.
- **Modi.** Primo radar sovietico con media PRF per le code a bassa quota; correzione radio dell'R-27 a metà volo;
  stesso trasmettitore per ricerca a impulsi e illuminazione continua (CW) **[M]** `[AW-SU27]`.
- **Antenna.** Cassegrain da circa 1 m, scansione meccanica; l'antenna a fessure fu abbandonata nel 1982 **[A]**
  `[AW-SU27]` `[ENW-MECH]`. Potenza media 1 kW **[B]** `[ENW-MECH]`.
- **Cronologia.** Prove finite all'inizio del 1984; sistema S-27 raccomandato per il servizio nel 1985 **[M]**
  `[AW-SU27]`.

### 3.6 MiG-29M: N010 «Zhuk»

- Antenna piana a fessure, scansione elettronica in elevazione; settore az ±90°; caccia a 80 km; 4 bersagli attaccati
  insieme; massa −60% rispetto all'N019 **[M]** `[AW-MIG29M]`.
- Aria-superficie: mappa a fascio reale, a stringimento Doppler (DBS) e ad apertura sintetica; immagine "congelata";
  bersagli mobili a terra; velocità al suolo per la navigazione; **volo automatico a inseguimento del terreno** **[M]**
  `[AW-MIG29M]`.
- In volo su un MiG-29 di prova dal 12/1/1987 **[M]** `[AW-MIG29M]`. È la tecnologia radar più credibile per un aereo
  sovietico del 1987–88 con priorità altissima.

### 3.7 LPI e rilevabilità NATO

- **Nessun LPI.** Nessuna fonte indica forme d'onda a bassa probabilità di intercettazione su radar sovietici dell'epoca
  **[M]** (assenza di prove; coerente con la visione §5.3). Le difese dichiarate sono anti-disturbo (ECCM) e spaziatura
  di frequenza **[M]** `[AW-SU27]` `[ENW-SAPFIR]`.
- **Fisica.** Un ricevitore ESM riceve il segnale in andata sola (cala col quadrato della distanza), il radar l'eco in
  andata e ritorno (cala con la quarta potenza). Quindi un radar acceso si sente ben oltre la sua portata di scoperta
  **[A]** (fisica standard).
- **Chi ascoltava.** E-3 (dal 1982), RC-135, EF-111, ricevitori a terra e i RWR dei caccia NATO, tutti nella banda X
  dei radar sovietici **[M]**.
- **Emettitori "minori".** Anche radioaltimetro, Doppler di navigazione, IFF e illuminazione CW emettono **[A]**
  (principio). Frequenze e portate di intercettazione: non trovate.

### 3.8 Implicazioni per il gioco (radar)

- **Parametri.** Per ogni radar: banda, potenza di picco e media, guadagno, larghezza del fascio, PRF (bassa, media,
  alta), settore e barre di scansione, tempo di ciclo, portata di specifica su 3 m² come taratura. Look-down come
  perdita di portata (circa −40% N019, −60% Sapfir) **[B]** dai rapporti sopra.
- **Emissione.** Ogni secondo di emissione genera eventi ESM per tutti i ricevitori NATO in vista, con identificazione
  del tipo di radar. L'N019 viene riconosciuto quasi subito (dati di Tolkachev).
- **Inseguimento del terreno.** Il Relyef emette in continuo verso avanti e in basso: lobo stretto, potenza bassa,
  ma sempre acceso. Scelta pesante: volare più alti e passivi, o bassi e rumorosi.

---

## 4. Guerra elettronica

### 4.1 Avvisatore SPO-15 «Beryoza» (L006)

**Storia e diffusione.**
- Famiglia Sirena (SPO-2, SPO-3, SPO-10 «Sirena-3M») dagli anni '50; poi Beryoza **[A]** `[RUW-SPO]`.
- Varianti S, M, L, LM **[M]** `[CYC-SPO15]`. Su MiG-25PD, MiG-27, MiG-29, Su-17M3, Su-24/24M, Su-25, Su-27, Tu-22M2/M3
  **[A]** `[RUW-SPO]` `[CYC-SPO15]`. Sul Su-24 sostituisce la SPO-10 dalle serie 21–22 **[M]** `[AW-SU24]`.
- Anno di adozione e ente sviluppatore: non trovati con certezza. Produttore citato: stabilimento «Radar» di Kiev
  **[B]** `[LJ-SPO15]`. Le date dei primi aerei che la montano indicano la fine degli anni '70 **[B]**.

**Caratteristiche (SPO-15LM).**

| Voce | Valore | Conf. |
|---|---|---|
| Banda | 4,4–10 GHz, divisa in due sottobande selezionabili | [M] `[CYC-SPO15]` `[ACAD-SPO15]` |
| Copertura | 360° az, ±30° el | [A] `[CYC-SPO15]` `[ED-M29A]` |
| Precisione | ±10° az nel settore anteriore ±50°; ±20° oltre; ±45° dietro; ±15° in el | [M] `[ED-M29A]` `[CYC-SPO15]` |
| Dinamica | 30 dB, indicata a passi di 2 dB | [A] `[CYC-SPO15]` `[ED-QA]` |
| Libreria | 6 tipi di emettitore | [A] `[CYC-SPO15]` `[ED-M29A]` |
| Tracce | 1 radar principale seguito in automatico | [M] `[CYC-SPO15]` |
| Pronta in | 20 s | [M] `[CYC-SPO15]` |
| Massa / alimentazione | circa 20 kg; 27 V, ≤ 5 A | [M] `[CYC-SPO15]` |

**Conseguenza importante.** La banda 4,4–10 GHz **non copre la banda S** (2–4 GHz) dell'E-3 AWACS né i radar di
scoperta a onde lunghe. La Beryoza non avvisa che un AWACS ti sta guardando **[M]** (deduzione dalla banda). La visione
(§5.2) prevede una spia "AWACS": va corretta.

**Antenne e settori.**
- 10 canali di azimut fisici, 8 logici. Davanti: due gruppi di 4 elementi con lente di Luneburg; fascio di ogni canale
  20° in az e 60° in el, picchi distanziati di 20° **[M]** `[ED-M29A]`. Dietro: antenne a spirale larghe **[M]**.
- Spie di azimut ai lati: 10°, 30°, 50°, 90°, più due settori posteriori; sull'LM il 90° è virtuale (posteriore +
  50° insieme) **[M]** `[ED-M29A]`.
- Sul MiG-29: antenne nei raccordi alari, nelle estremità alari e sulle derive **[A]** `[AW-MIG29]` `[ED-M29A]`.
- Due canali di elevazione (spie «В» alto, «Н» basso), poco sensibili: si accendono spesso solo dentro la zona di
  tiro **[M]** `[ED-M29A]`.

**Spie dei tipi di emettitore.** Interpretazione più documentata (manuale DCS 2025, scritto su documentazione reale
dell'LM) **[M]** `[ED-M29A]`:

| Lettera | Classe | Esempi nella libreria di serie |
|---|---|---|
| П | radar a bassa PRF con illuminatore CW in guida semiattiva: di solito vale come avviso di lancio | F-4, Talos, Terrier, Tartar, SM-1 |
| З | contraerea e SAM a corto e medio raggio (tiro) | Vulcan, Sea Wolf |
| Х | radar a onda continua (HAWK CWAR/HPI); anche alta PRF a bassa potenza | HAWK |
| Н | SAM strategico, radar di ricerca e di tiro | Nike Hercules |
| F | radar di caccia di 4ª generazione ad alta e media PRF | F-14, F-15, F-16, F/A-18, Mirage 2000 |
| С | radar a impulsi a bassa PRF (caccia vecchi, radar navali) | F-4, F-5, Mirage F1, Jaguar |

- Una seconda interpretazione, molto diffusa nei manuali di gioco più vecchi (П = radar di caccia, Н = SAM a corto
  raggio, Х = medio raggio, З = lungo raggio, F = radar di scoperta a terra, С = AWACS), è **[B]** `[LJ-SPO15]`:
  contrasta con la banda dell'apparato e con le indicazioni su HAWK e Nike.
- Su un forum russo: П = illuminazione continua, З = contraerea a corto raggio, Х = HAWK, Н = Nike, Patriot, Talos,
  F = radar Doppler di caccia, С = radar a impulsi di caccia **[B]**. Concorda con la prima interpretazione.
- Senza tipo riconosciuto nessuna lettera si accende, ma la direzione si vede lo stesso **[M]** `[ED-M29A]` `[ED-QA]`.

**Cosa vedeva il pilota** (indicatore sul lato destro del cruscotto) **[M]** `[ED-M29A]`:
1. lampo verde sulla spia di azimut a ogni rilevazione (almeno 125 ms);
2. spie gialle per la minaccia principale (direzione e tipo);
3. spia rossa centrale "aggancio" quando la minaccia è in inseguimento;
4. scala circolare di potenza del segnale a passi di 2 dB; per i SAM, una spia lampeggiante sulla scala indica la
   potenza che corrisponde al limite della zona di tiro (stima prudente);
5. spie «В»/«Н» di elevazione per la minaccia principale;
6. sagoma dell'aereo al centro, spia di pronto, tasto di prova.

**Cosa sentiva** **[M]** `[CYC-SPO15]` `[ACAD-SPO15]` `[LJ-SPO15]`:
- tono a 400 Hz: radar in ricerca;
- tono a 800 Hz: radar in inseguimento;
- 800 Hz intermittente ogni 0,25 s: la minaccia principale ti insegue.
- Il manuale DCS parla di tono basso a ogni rilevazione e tono alto continuo in aggancio **[M]** `[ED-M29A]`: coerente.
- Il segnale "облучение" passa nell'interfono SPU-9 **[A]** `[AW-MIG29]`.

**Logica di priorità** (MiG-29) **[M]** `[ED-M29A]`:
1. lancio di Nike Hercules (rilevato dagli impulsi di comando; la modulazione della spia rossa a 2 Hz);
2. emettitore in inseguimento;
3. emettitore nella fascia di azimut e quota "pericolosa" e primo nella riga di priorità dei tipi;
4. emettitore fuori fascia, primo nella riga;
5. PRF sopra 781 Hz;
6. segnale più forte.
- Righe di priorità: П > З > Х > Н > F > С per le minacce alte; Х > Н > F > П > З > С per le basse **[M]**.
- La quota di riferimento va impostata a mano; sul MiG-29 è fissa (circa 8–16 km), quindi la contraerea a corto
  raggio è sempre a bassa priorità **[M]** `[ED-M29A]` `[ED-NEWS]`. Commutatore ВЫСОТА–ТИП con posizioni di quota
  1, 5, 8, 16, 30 (km) o scelta manuale del tipo **[M]** `[CYC-SPO15]`: su altri aerei la quota era selezionabile.
- Memoria della minaccia principale: 8–12 s in ricerca, 2–4 s in inseguimento **[M]** `[ED-M29A]`.
- "Inseguimento" = illuminazione più lunga di 125–250 ms: non c'è una misura vera del modo del radar **[M]**.

**Limiti noti** **[M]** `[ED-M29A]` `[ED-NEWS]` `[ED-QA]`:
- tutto analogico, canali di azimut elaborati uno alla volta in senso orario;
- a potenza alta i lobi laterali accendono più settori e possono "accecare" l'apparato; a potenza bassa ci sono zone
  cieche attorno all'aereo;
- due radar a impulsi nello stesso settore: riconosciuti solo se differiscono di almeno 6 dB;
- PRF instabile (jitter, stagger) impedisce l'identificazione;
- un CW e un radar di tipo С nello stesso settore, entrambi in aggancio, danno un falso П;
- l'alta PRF dei caccia moderni viene vista prima come Х lampeggiante; quando l'alta PRF è riconosciuta il circuito CW
  si spegne e un HAWK vero può sparire;
- lancio rilevabile solo per il Nike Hercules; i missili a guida attiva si confondono col lanciatore e si vedono 2–4 s
  prima dell'impatto, se va bene;
- la libreria è cablata su cartucce sostituibili a terra, una per teatro, non riprogrammabile in campo;
- **quando il radar del MiG-29 emette, la metà anteriore della Beryoza è spenta**, perché non sa filtrare la propria
  alta PRF.

**Successori.** Il MiG-29M ha un nuovo ricevitore che dà la designazione ai Kh-31P **[M]** `[AW-MIG29M]`. L'L150
«Pastel» (SPO-32) arriva nei primi anni '90 e può guidare il Kh-58U **[M]** `[RUW-KH58]`. Sul Su-25T il complesso
«Irtysh» include un ricevitore ESM direzionale **[M]** `[AW-SU25T]`.

### 4.2 Disturbatori

| Sistema | Tipo | Aereo | Periodo | Note | Conf. |
|---|---|---|---|---|---|
| SPS-141/142/143 «Siren'» | ripetitore d'inganno in pod o interno | MiG-21, MiG-23, MiG-27, Su-17, Su-25 | anni '70–'80 | banda 3 cm; circa 20 W (pod); inganno in distanza e in velocità contro radar a impulsi, CW e quasi-CW | [B] `[RUW-SIREN]` `[CIA-SPS141]` |
| «Siren'-F» | ripetitore | Su-24 | anni '70 | sostituito poi da Geran o Gardeniya | [M] `[RUW-SU24]` |
| SPS-161/162 «Geran'» | autoprotezione | Su-24M (complesso BKO-2 «Karpaty»), Su-27 | anni '80 | dati di prestazione non trovati | [M] `[AW-SU24M]` `[QSL-EW]` |
| «Gardeniya» (L-101/102 sul Su-24M) | autoprotezione "universale", interna o in pod | Su-24M, MiG-29 9-13, Su-25T | ordinato nel 1983 dopo il Libano | circa 73 kg, "3 cm"; sul MiG-29 9-13 richiese la "gobba" dorsale; poco apprezzato | [M] `[AW-SU24M]` `[RUW-SU24]` `[QSL-EW]` |
| «Sorbtsiya» | pod d'estremità alare | Su-27 (opzionale), poi Su-33, Su-34 | fine anni '80 | "a spettro largo" | [B] `[AW-SU27]` `[QSL-EW]` |
| «Sukhogruz» | disturbatore IR | Su-25T | fine anni '80 | contro missili IR | [M] `[AW-SU25T]` |

- **Conflitto.** La stessa fonte mette sul Su-24M sia «Geran'» sia una «Gardeniya» modernizzata **[B]** `[AW-SU24M]`;
  Wikipedia russa dà «Gardeniya» L-101/102 **[M]** `[RUW-SU24]`. Probabile: Geran' sui primi Su-24M, Gardeniya poi.
- **Tecniche (Siren').** Uscita di distanza all'indietro, uscita in velocità verso valori più bassi, rumore Doppler
  **[B]** `[RUW-SIREN]`. Una fonte declassificata USA lo descrive come ripetitore che rompe l'aggancio angolare di radar
  di tiro e seeker semiattivi **[B]** `[CIA-SPS141]`.
- **Disturbo di scorta.** Lo facevano aerei dedicati: Yak-28PP (complessi Buket e Fasol), Su-24MP (complesso Landysh),
  Mi-8PPA **[M]** `[QSL-EW]`. Coerente con la visione §4.1.

### 4.3 Localizzatori passivi per missili antiradar

- **Filin / Filin-N** (Su-24): ricevitore passivo per il Kh-28; il seeker PRG-28M copre 4–6 sottobande, quasi tutto lo
  spettro dei radar SAM della NATO **[M]** `[AW-SU24]`.
- **Fantasmagoriya** (Su-24M): pod sotto la fusoliera; L-080 «Fantasmagoriya-A» e L-081 «Fantasmagoriya-B»; ogni pod
  lavora in una di due sottobande secondo il verso in cui è montato **[M]** `[AW-SU24M]`. Altra fonte: L-086A/B
  **[B]** `[ENW-KH58]`. Le designazioni non coincidono.
- **Vyuga**: pod per Kh-27PS e Kh-58 su MiG-27 e Su-17M3/M4 **[M]** `[WR-KAIRA]` `[RUW-KH58]`.
- **Kh-58.** Adottato nel 1978 **[M]** `[RUW-KH58]`; schierato sul Su-24M nel 1982 **[M]** `[ENW-KH58]`. Seeker
  1,2–11 GHz, 4 varianti di seeker ognuna per una sottobanda: prima del volo bisogna sapere contro quale radar si va
  **[M]** `[RUW-KH58]` `[AW-SU24M]`. Portata 70–120 km secondo quota e velocità; Mach 3,6; testata 150 kg **[M]**
  `[RUW-KH58]`. Kh-58U (portata maggiore, aggancio dopo il lancio) dal 1991–92: fuori finestra **[M]**.
- **Kh-31P.** In servizio dal 1988 **[M]** `[ENW-KH31]`; dal Su-24M guidato con gli stessi pod Fantasmagoriya
  **[M]** `[AW-SU24M]`. Coerente con la visione §5.2.
- **Prestazioni del pod** (precisione di rilevamento, portata di scoperta, numero di tipi): non trovate. Una fonte nota
  che il pod mostra più tipi di radar di quanti il missile ne possa colpire **[B]**.

### 4.4 Bengala, chaff e avviso di lancio

| Sistema | Calibro | Aereo | Carico | Conf. |
|---|---|---|---|---|
| APP-50 (cartucce IR e chaff da 50 mm) | 50 mm | Su-24M | 2 blocchi × 12, ai lati della deriva | [A] `[AW-SU24M]` `[RUW-SU24]` |
| APP-50 | 50 mm | Su-27 | 96 cartucce | [M] `[AW-SU27]` |
| BVP-30-26M con PPI-26 (IR) o PPR-26 (chaff) | 26 mm | MiG-29 | 2 blocchi × 30 = 60 | [A] `[AW-MIG29]` `[QSL-EW]` |
| BVP-60-26 | 26 mm | MiG-29M | 120, sotto il rivestimento | [M] `[AW-MIG29M]` |
| Mak-UL (L082) | avvisatore IR di lancio | Su-24M (dorso) | — | [A] `[AW-SU24M]` `[RUW-SU24]` |

- Il MiG-29 ebbe i lanciatori dal 1984; prima non li aveva **[M]** `[AW-MIG29]`. Dopo l'Afghanistan i bengala furono
  aggiunti a quasi tutti i tipi **[M]** `[AW-SU24M]`.
- Sul MiG-29 la sequenza di lancio è automatica (sistema 20SP); con il blocco L138 il programma si sceglie secondo la
  direzione di attacco data dalla Beryoza **[M]** `[AW-MIG29]`.
- Prestazioni delle cartucce (intensità IR, tempo di combustione, RCS della nuvola): non trovate.

### 4.5 Implicazioni per il gioco (guerra elettronica)

- **Beryoza.** Modellare canali e soglie fisiche, non un radar "magico": 8 settori, scala di potenza a 2 dB, sei tipi
  da cartuccia di teatro (con errori), logica di priorità della §4.1, cecità della metà anteriore se il proprio radar
  emette, nessun avviso AWACS. Il giocatore deve leggere la scala di potenza contro la spia della zona di tiro.
- **Disturbo.** Ripetitore d'inganno sui radar di tiro (rompe l'aggancio, non nasconde) e rumore solo da aerei di
  scorta. Ogni disturbo accende i RWR NATO e può attirare il *home-on-jam*.
- **Antiradar.** Il localizzatore va scelto prima del volo per banda (come i seeker del Kh-58). Se il radar si spegne,
  il Kh-58 vola sull'ultima posizione: errore che cresce col tempo.
- **Bengala e chaff.** Carico limitato (24 cartucce sul Su-24M): scelta tattica vera.

---

## 5. Cockpit e interfaccia

### 5.1 HUD e indicatori

- **MiG-29 e Su-27: sistema SEI-31 «Nartsiss».** HUD ILS-31 a CRT proiettato su un vetro collimato, più indicatore a
  CRT sotto (IPV) per radar e IRST **[A]** `[AW-SU27]` `[AW-MIG29]`. Due modi: 120 simboli, oppure 60 simboli più un
  raster di 60 righe **[M]** `[AW-SU27]`. HUD del MiG-29: campo istantaneo 13°×18°, totale 24° **[M]** `[ED-M29A]`.
  Leggibile al Sole diretto senza paraluce **[M]** `[AW-SU27]`.
- **Su-24:** visore di pilotaggio e puntamento PPV **[A]** `[AW-SU24]`. **MiG-23ML:** mirino ASP-23 / ASP-17ML con le
  informazioni di puntamento **[M]** `[AW-MIG23ML]`. **MiG-27K:** HUD con modi manuale, inseguimento, "linea delle
  esplosioni", anello, collimatore di riserva **[M]** `[WR-KAIRA]`.
- **Simbologia.** Nomenclatura del tipo "ILS" (индикатор на лобовом стекле). Le scritte sono in cirillico.

### 5.2 Primi MFD a CRT

- **MiG-29M** (prove dal 1986): due MFD monocromatici a CRT con cornice di tasti, HUD migliorato, strumenti tondi solo
  di riserva, comandi HOTAS **[M]** `[AW-MIG29M]`. Sistema SOI-29 con HUD KAI **[M]**.
- **Su-27M** (prototipi dal 1988): MFD monocromatici a CRT **[B]** (non riverificato in questa sessione).
- Nei reparti del 1983–89 nessun MFD: solo l'IPV a CRT del MiG-29/Su-27 e i monitor TV d'attacco **[M]**.

### 5.3 Orizzonte artificiale: chi si muove

Verificato su due fonti indipendenti:
- **Convenzione sovietica "mista" (kAG)**: il **beccheggio** si legge su una scala (tamburo o nastro) che **sale e
  scende** dietro la sagoma, come negli strumenti occidentali. Il **rollio** invece è mostrato dalla **sagoma
  dell'aereo che ruota** su uno sfondo che non ruota, come se si guardasse l'aereo da dietro, da terra **[A]**
  `[RUW-AG]` `[ED-M29A]` `[PAT-US9989378]`.
- La scala del rollio sta **in basso** sulla cassa, non in alto **[M]** `[RUW-AG]` `[ED-M29A]`.
- **MiG-29: KPP-SI.** Nastro di beccheggio ±80°, tacche ogni 5°, numeri ogni 10°; **bianco sopra l'orizzonte, nero
  sotto**; sagoma mobile in rollio; scala fissa di rollio ±60°; barre di direttore; pallina di sbandamento **[M]**
  `[ED-M29A]`. MiG-23ML: KPP più orizzonte di riserva DA-200 **[M]** `[AW-MIG23ML]`.
- **AGD-1** è di tipo kAG **[M]** `[RUW-AG]`. PKP-72 del Su-24/Su-27: probabilmente uguale, non verificato **[B]**.
- **Conseguenza.** In virata a destra la sagoma si inclina a destra, l'orizzonte resta piatto. Nei caccia occidentali
  è l'orizzonte che si inclina a sinistra.

### 5.4 Colori, unità, procedure

- **Colori.** Turchese chiaro sui MiG-21, -23, -25, -31; sul MiG-29 grigio chiaro e poi azzurro; Su-24, Su-25, Su-27
  blu-grigio con poco verde **[B]** `[MIGFLUG-COL]` (fonte divulgativa; le ragioni addotte, comfort visivo, sono non
  verificate). Strumenti a fondo nero con scritte bianche **[M]**.
- **Unità.** km/h (velocità indicata), m (quota), m/s (variometro), kg (carburante), Mach **[A]** `[AW-MIG23ML]`
  `[AW-MIG29]`. Le versioni d'esportazione potevano avere strumenti in unità anglosassoni **[A]** `[AW-MIG29]`.
- **Altimetro.** Uso del QFE (zero sulla pista) nella prassi sovietica **[M]** (conoscenza consolidata, non riverificata).

### 5.5 Avvisatore vocale

- **RI-65B** sulla maggior parte degli aerei sovietici; **voce femminile**, soprannome **«Rita»** tra i piloti
  **[A]** `[RUW-RI]` `[AW-MIG23ML]`. Ragioni: la voce femminile spicca in un equipaggio maschile, passa meglio
  nell'interfono, e resta comprensibile più a lungo se il nastro rallenta per calo di tensione **[M]** `[RUW-RI]`.
- **Funzionamento.** Messaggi registrati su nastro magnetico a terra; un blocco li seleziona e li riproduce in cuffia;
  priorità per numero di canale; ripetizione finché dura l'allarme, due volte se l'allarme è breve; tasto per fermare la
  ripetizione; massimo 16 messaggi **[M]** `[RUW-RI]` `[RI65-RE]`. Alcuni messaggi possono andare automaticamente in
  radio **[M]**.
- **Contenuto.** Guasti, limiti di volo superati, minacce; il testo varia col tipo di aereo **[M]** `[RUW-RI]`. Le
  frasi esatte (per esempio "angolo d'attacco critico", "pericolo quota") non sono state trovate in fonte primaria
  **[B]**.
- **MiG-29 e Su-27.** Non RI-65 ma il sistema **«Almaz»** (MiG-29: «Almaz-UP») **[M]** `[AW-MIG29]` `[AW-SU27]`.
  Anche qui voce femminile **[B]**. Il soprannome «Rita» nel gioco è un omaggio corretto alla famiglia.
- Sul Su-27 i guasti appaiono anche sul display di controllo integrato «Ekran» **[M]** `[AW-SU27]`.

### 5.6 Implicazioni per il gioco (cockpit)

- **Orizzonte** in convenzione kAG come opzione realistica predefinita, con un'opzione "occidentale" per accessibilità.
- **HUD** con 60–120 simboli e raster per TV o IRST; IPV a CRT con fosforo verde. **MFD** solo 1–2, monocromatici,
  a pulsantiera (come MiG-29M), coerenti col 1987–88.
- **Voce** femminile, coda di priorità, al massimo 16 messaggi, ripetizione; in italiano.

---

## 6. Navigazione e collegamenti

### 6.1 Navigazione

| Sistema | Aereo | Funzione | Prestazioni note | Conf. |
|---|---|---|---|---|
| MIS-P | Su-24 | piattaforma inerziale piccola | deriva: n.d. | [A] `[AW-SU24]` |
| IK-VK-80 | MiG-29, Su-27 | complesso inerziale di verticale e rotta, con correzione radio | deriva: n.d. | [A] `[AW-MIG29]` `[AW-SU27]` |
| DISS-7 | Su-24, MiG-23 | Doppler di velocità al suolo e deriva (emette) | n.d. | [A] `[AW-SU24]` `[AW-MIG23ML]` |
| PNK-10 | Su-27 | complesso di pilotaggio e navigazione | — | [M] `[AW-SU27]` |
| RSBN-6S «Romb-1K» | Su-24, MiG-23 | navigazione a corto raggio (azimut e distanza da faro a terra) | n.d. | [A] `[AW-SU24]` `[AW-MIG23ML]` |
| A-321 «Klistron» / A-323 / A-317 | Su-24M / MiG-29 / Su-27 | RSBN di nuova generazione, rotte programmate, avvicinamento automatico fino a 50 m | — | [M] `[AW-SU24M]` `[AW-MIG29]` `[AW-SU27]` |
| A-720 «Skip-2» | Su-24M | navigazione a lungo raggio (iperbolica) | — | [M] `[AW-SU24M]` |
| ARK-15M / ARK-19 / ARK-22 | vari | radiogoniometro automatico | ARK-19: 200–300 km su un faro da 500 W, errore 1,5–2° | [M] `[AW-MIG29]` |
| RV-21 «Impuls» | Su-24M, Su-27 | radioaltimetro unico (emette) | — | [M] `[AW-SU24M]` |

#### 6.1.1 Fari del teatro di Fulda (aggiunto il 5/11/2026)

Military Airfield Directory, copie dell'Internet Archive (web.archive.org): il dominio mil-airfields.de è parcheggiato. Tabelle complete in `data/sensori/fari.toml`.

- **NDB della RDT, anni 1980** `[MAD-NDB80]`, `de-rpt/ddr-funkfeuer-ndb-nva-interflug.htm`, «Frequenz: Sendefrequenz in kHz» **[M]**: Merseburg 614 DK/LE, 297 D/L; Köthen 350 RZ, 718 R; Zerbst 708 KJ/ZB, 345 K; Altenburg 215 PN, 441 P; Falkenberg 462 BL/SE, 938 B/S; Erfurt 410 RF, 330 R/F; Lipsia 357 MA, 425 M/S; radiofari di rotta Machern 335, Reinsdorf 436, Karl-Marx-Stadt 380. E tutto il resto della RDT.
- **RSBN della RDT, anni 1980** `[MAD-RSBN]`, `de-rpt/ddr-funkfeuer-rsbn-de.htm` **[M]**: Altenburg 7, Briest 36 (anche 9), Damgarten 32 (33), Dresda 39, Drewitz 13, Falkenberg 34, Holzdorf 9 (33), Laage 40 (1), Marxwalde 31, Merseburg 23, Peenemünde 16, Preschen 33, Wittstock 22, Zerbst 17, con coordinate.
- **Pagine delle basi:** Allstedt 365 LU/BZ, 740 L/B (1990); Cochstedt 950 S, 470 SL e Nohra 860 ZQ (senza anno); Köthen 350 «RC», 718 R: la sigla non coincide con l'elenco **[B]**. Merseburg ha anche un dato vecchio, «1970?»: 398 DK, 810 D.

**Non trovati:** Dessau; banda dell'ARK-19 (150–1300 kHz è un dato dell'ARK-9, da un forum **[B]**). RSBN: canale fino a 40 in alcune versioni, azimut a circa 0,2°, portata 80–400 km (dewiki.de/Lexikon/RSBN **[B]**); RSBN-2N, 40 canali, 905,1–932,4 MHz (armedconflicts.com/topic/view/81506 **[M]**).

**Dalla parte della RFT.** Radiodiffusione, da Wikipedia: Weiskirchen 594 kHz, 400 kW fino al 1994, N50°3′19.7″ E8°51′44.9″ (voce con fonti insufficienti) `[en.wikipedia.org/wiki/Weiskirchen_transmitter]`; Hoher Meißner 594 kHz, rete a frequenza unica, palo principale N51°12′34″ E9°50′45″ `[en.wikipedia.org/wiki/Hoher_Meissner_transmitter]`; Dillberg 801 kHz dal 1978, N49°19′27″ E11°22′56″ `[en.wikipedia.org/wiki/Dillberg_transmitter]`. Radiofari del 1958/59 `[MAD-RFT58]`, `radio-beacons/de-germany/radio-beacons-west-germany-1958.html` **[M]**: Francoforte 297 DLF, Metro 289 DHN, Modau 310 DLP, Norimberga 415 DIL, Würzburg 377 DIK, Giebelstadt 325 GB, Ramstein 362 RL. Niente di trovato sui fari RFT del 1986, né su chi li avrebbe spenti in guerra.


- **Navigazione del Su-24.** Rotta programmata e volo automatico a bassa quota con il SAU-6 **[A]** `[AW-SU24]`.
- **Portata RSBN.** Linea di vista dal faro: dipende dalla quota. Valori numerici non trovati **[B]**.
- **Precisione inerziale.** Nessun dato pubblico trovato: è una lacuna.

### 6.2 IFF

- **SRZO-2M «Kremniy-2M»** sui primi Su-24 e sui MiG-23; sostituito dal sistema unificato **«Parol'»** (izd. 62) dalle
  serie 21–22 del Su-24 **[A]** `[AW-SU24]` `[RUW-SU24]`. «Parol'» è comune a tutte le forze armate sovietiche **[M]**
  `[AW-SU24]`.
- **Uso sul MiG-29.** L'interrogazione parte con l'impulso del radar o col tasto "запрос"; un "amico" compare con una
  marca accanto al bersaglio; l'assenza della marca = "nemico"; codici cancellabili; segnale "pericolo" d'emergenza
  **[M]** `[AW-MIG29]`. Il ricetrasmettitore SO-69 risponde ai radar di terra **[M]**.

### 6.3 Datalink con il controllo da terra

- **Lazur'.** MiG-23ML: «Lazur-SML», guida strumentale verso il bersaglio con comandi del sistema automatizzato di
  terra **[A]** `[AW-MIG23ML]`.
- **Su-27: apparato «Spektr».** Canali «Lazur'», «Biryuza», «Raduga»; 21 insiemi di comandi; sorgenti a terra «Luch-2»
  e «Vozdukh-1M»; i comandi vanno all'autopilota, al sistema d'arma e all'HUD; supporto anche ad azioni semi-autonome
  di gruppo fino a 12 aerei **[M]** `[AW-SU27]`.
- **MiG-29:** apparato di comando E502-20 (linea «Biryuza»); guida da terra o da aereo radar (A-50) **[M]** `[AW-MIG29]`.
- **Comandi tipici:** rotta, quota, velocità, distanza dal bersaglio, ordini singoli (aggancia, attacca, rientra)
  **[M]** `[AW-SU27]`. Frequenze e formato: non trovati.
- **Per lo stealth.** Il datalink è in ricezione: l'aereo non emette per riceverlo **[M]** (principio). La conferma
  vocale o automatica, invece, emette.

### 6.4 Radio

- **R-862 «Zhuravl-30»**: radio VHF/UHF di comando, frequenza stabilizzata, ascolto della frequenza di soccorso
  **[A]** `[AW-SU24M]` `[AW-MIG29]`. Gamma esatta: non verificata. Se non copre la banda civile 118–137 MHz, cade
  l'ascolto del traffico civile descritto nel dossier 23 §5.11.
- **R-832M** (aggiunta, *corretto secondo il dossier 23 §9.4, 2026-12-04*): 100–149,999 e 220–399,999 MHz, 15 W (una fonte ridotta dà 118–140 e
  220–389,95 MHz); usata anche nelle stazioni di controllo, forse su MiG-23BN/MF/ML **[M]** `[AC-832]` (dossier 23 §5.1).
- **R-864G**: HF per il Su-24M **[M]** `[AW-SU24M]`. **R-855UM «Komar-2M»**: radio d'emergenza del seggiolino **[M]**.
- **SPU-9**: interfono che porta in cuffia radio, fari, voce di bordo, toni di aggancio e di Beryoza **[A]** `[AW-MIG29]`.

### 6.5 Guida da terra (GCI)

- **Dottrina.** Intercettazione "a massima distanza con guida da terra o autonoma"; la guida preliminare viene dal posto
  comando a terra o dall'aereo radar **[A]** `[AW-MIG29]`. Il MiG-23ML vedeva più lontano con la guida automatica da
  terra (80–85 km) che a mano (50–55 km) **[M]** `[AW-MIG23ML]`.
- **Quando la guida manca** (disturbo, distanza), il caccia sovietico perde vantaggio rispetto a F-15 e F-16 **[M]**
  `[AW-MIG23ML]`.
- **Procedure dettagliate** (fraseologia, intervalli di aggiornamento, ritardi): non trovate.

### 6.6 Implicazioni per il gioco (navigazione)

- **Errore di navigazione** che cresce col tempo (inerziale) e si azzera sui fix (RSBN, ARK, sorvolo di un punto noto,
  radar). Oltre la linea del fronte niente fari amici: si naviga a inerziale e Doppler.
- **Emettitori nascosti.** Doppler, radioaltimetro e IFF emettono: interruttori separati, con un costo in precisione e
  sicurezza (niente radioaltimetro = niente avviso di quota bassa).
- **GCI** come voce italiana con ritardi e comandi a insiemi (rotta, quota, velocità); il datalink porta gli stessi
  comandi senza parole, sull'HUD.

---

## 7. Proposta di dotazione per il Prizrak (FINZIONE, 1987–88)

Criterio: solo tecnologia sovietica reale in servizio o in prova avanzata al 1986–88, con la priorità che un programma
segreto di primo piano avrebbe avuto. Dove si va oltre il reparto si prende un apparato che volava in prova. I nomi
sono segnaposto di gioco.

| Funzione | Proposta | Base reale | Prestazioni di gioco (STIMA) |
|---|---|---|---|
| Elettro-ottico d'attacco | torretta TV + laser in carenatura ventrale retrattile, derivata da Kaira-24 e Shkval | Kaira-24 (1983), Shkval/Prichal (1988) | TV 16°×12° e 1°×0,75° (circa 16×); carro riconosciuto a 5–7 km di giorno; laser 1,06 µm, designazione fino a 8 km; brandeggio 0…−160° el, ±35° az |
| Bassa luminosità | secondo canale TV a intensificazione nella stessa torretta | Merkuriy (prove) | campo 5,5°×7,3°; carro a 3–4 km con mezza Luna, 1–2 km con luna nuova; satura su lampi |
| Termico | assente nel 1987; aggiornamento sperimentale nel 1989 (opzione di carriera) | Khod (ordinato 1984) | campo stretto 3°×2°, 8–12 µm, carro a 2–3 km, rumore forte, raffreddamento 5 min |
| IRST | sensore IR più laser, testa a sfera semi-incassata davanti al parabrezza | OLS-27 / OLS-M | caccia in coda 25–30 km, di fronte 8–10 km; ricerca 60°×10°; laser 0,3–5 km |
| Casco | designatore sul casco | Shchel-3UM | ±60° az, −15…+60° el, 20°/s |
| Radar | impulsi Doppler banda X con antenna piana a fessure inclinata, in radome a basso RCS | N010 (in volo dal 1987) | caccia a 60–70 km; mappa DBS; modi a settore ridotto (±10°, ±30°) e potenza ridotta; nessun LPI |
| Inseguimento del terreno | radar dedicato a bassa potenza | Relyef | volo automatico a 200 m, a direttore a 100 m; sempre rilevabile in avanti |
| RWR | Beryoza (SPO-15LM) | SPO-15LM | come §4.1, senza AWACS; metà anteriore cieca se il radar emette |
| Localizzatore antiradar | ricevitore interno direzionale, due sottobande scelte a terra | Fantasmagoriya, ricevitore del MiG-29M | errore 2–3°, guida Kh-58 e Kh-31P |
| Disturbo | ripetitore interno, solo inganno, spento di base | Gardeniya | rompe l'aggancio; accende i RWR NATO a 50–100 km |
| Avviso di lancio | sensore IR dorsale | Mak-UL | lancio di missili IR e SAM entro 8–10 km in coda |
| Contromisure | lanciatori a filo del dorso con portelli | BVP-30-26M (PPI-26, PPR-26) | 2 × 30 cartucce |
| HUD e display | HUD collimato a CRT + 2 MFD monocromatici a CRT a pulsantiera + IPV TV per l'elettro-ottico | SEI-31, SOI-29 (MiG-29M) | come §5.1–5.2 |
| Strumenti | KPP in convenzione kAG, unità metriche | KPP-SI | — |
| Voce | «Rita» (voce femminile, 16 messaggi, priorità) | RI-65B, Almaz | — |
| Navigazione | inerziale IK-VK-80 + Doppler + RSBN + ARK + radioaltimetro; aggiornamento ottico sui punti noti tramite la TV | PNK-10, Tubus (correlazione TV) | deriva 1–2 km/h senza fix |
| Collegamenti | ricezione «Spektr» (Lazur'/Biryuza), R-862, Parol' | Su-27 | — |

**Motivazioni.** IRST e TV sono i sensori passivi che danno senso a un aereo stealth sovietico. Il termico resta debole
come nella realtà. Il radar c'è ma ogni accensione si paga. La Beryoza resta lo strumento difficile e onesto che la
visione chiede.

---

## 8. Lacune note

1. **Orion-A e Relyef**: banda, potenza, settori, nome NATO, quota minima reale di inseguimento del terreno.
2. **Kaira-24**: differenze precise rispetto alla Kaira-23; portata di riconoscimento in condizioni diverse.
3. **Klen-PS/PM/54**: angoli di brandeggio, portata del laser (fonti divulgative in conflitto).
4. **Merkuriy e Khod**: prestazioni verificate, data effettiva delle prove, eventuale impiego su Su-24M.
5. **SPO-15**: anno di adozione, ente sviluppatore, differenze tra le varianti S, M, L e LM; limiti esatti delle due
   sottobande. Le lettere dei tipi hanno due interpretazioni (§4.1); serve il manuale di volo del Su-27SK o la
   descrizione tecnica dell'L006.
6. **Geran', Gardeniya, Sorbtsiya**: bande, potenze, tecniche, date.
7. **Fantasmagoriya**: designazioni (L-080/081 contro L-086A/B), precisione, portata, libreria.
8. **Cartucce PPI/PPR-26 e da 50 mm**: intensità IR, durata, RCS del chaff.
9. **Deriva delle inerziali** (MIS-P, IK-VK-80) e precisione delle RSBN.
10. **Lazur', Biryuza, Raduga**: frequenze, formato, ritmo di aggiornamento; fraseologia GCI sovietica.
11. **Frasi esatte** dell'RI-65 e dell'Almaz per i tipi d'aereo dell'epoca.
12. **Orizzonte PKP-72** (Su-24, Su-27): convenzione da confermare (probabile kAG).
13. **Su-27M**: numero e tipo di MFD sui prototipi del 1988–89.
14. **Visori notturni** per piloti di aerei tattici negli anni '80: nessun dato trovato.
15. **Emissioni secondarie** (DISS, radioaltimetro, IFF): frequenze e distanza a cui la NATO poteva intercettarle.

---

## 9. Bibliografia

*Nota del 2026-12-04:* le sigle citate nelle correzioni «secondo il dossier 23 §9.4» sono nella bibliografia del
dossier 23 (§10), non qui.

| Sigla | Fonte | URL |
|---|---|---|
| `[AW-SU24]` | airwar.ru, Su-24 (descrizione e PNS-24 «Puma») | http://www.airwar.ru/enc/bomber/su24.html |
| `[AW-SU24M]` | airwar.ru, Su-24M (PNS-24M, Kaira-24, BKO, Gardeniya) | http://www.airwar.ru/enc/bomber/su24m.html |
| `[AW-MIG29]` | airwar.ru, MiG-29 (N019, KOLS, Shchel, SPO-15LM, BVP) | http://www.airwar.ru/enc/fighter/mig29.html |
| `[AW-MIG29M]` | airwar.ru, MiG-29M (N010, OLS-M, MFD) | http://www.airwar.ru/enc/fighter/mig29m.html |
| `[AW-SU27]` | airwar.ru, Su-27 (N001, OLS-27, Shchel-3UM, Spektr, SEI-31) | http://www.airwar.ru/enc/fighter/su27.html |
| `[AW-SU25T]` | airwar.ru, Su-25T (Shkval, Merkuriy, Khod, Irtysh) | http://www.airwar.ru/enc/attack/su25t.html |
| `[AW-MIG23ML]` | airwar.ru, MiG-23ML (Sapfir-23ML, KPP, RI-65B «Rita») | http://www.airwar.ru/enc/fighter/mig23ml.html |
| `[WR-KAIRA]` | capitolo «Kaira» da una monografia sul MiG-27 (testo su wikireading) | https://military.wikireading.ru/huymNMIzH6 |
| `[TI-KAIRA]` | Techinsider, «Быть невидимым и видеть» | https://www.techinsider.ru/weapon/10389-byt-nevidimym-i-videt-pritselnye-sistemy-rossii-i-ssha/ |
| `[RA-SU25T]` | RusArmy, Su-25T | https://rusarmy.com/avia/su_25t.htm |
| `[ED-M29A]` | Eagle Dynamics, *DCS MiG-29A Early Access Manual* (sez. SPO-15LM, KPP-SI, HUD) | https://www.digitalcombatsimulator.com/upload/iblock/aa2/ulzl67k42kj99ushy9m29hlvmtk0y2tg/DCS%20MiG-29A%20Early%20Access%20Manual%20EN.pdf |
| `[ED-NEWS]` | Eagle Dynamics, notizie sullo sviluppo dell'SPO-15 (luglio 2025) | https://www.digitalcombatsimulator.com/en/news/2025-07-12/ |
| `[ED-QA]` | FlyAndWire, domande e risposte con Eagle Dynamics sull'SPO-15 | https://flyandwire.com/2025/09/04/mig-29s-spo-15-rwr-qa-with-eagle-dynamics/ |
| `[CYC-SPO15]` | Cyclowiki, SPO-15 «Beryoza» | https://cyclowiki.org/wiki/СПО-15_(«Берёза») |
| `[ACAD-SPO15]` | Academic (copia di Wikipedia russa), SPO-15 | https://dic.academic.ru/dic.nsf/ruwiki/1617881 |
| `[LJ-SPO15]` | LiveJournal stailker, SPO-15LM «Bereza» | https://stailker.livejournal.com/1465336.html |
| `[RUW-SPO]` | Wikipedia russa, Станция предупреждения об облучении | https://ru.wikipedia.org/wiki/Станция_предупреждения_об_облучении |
| `[RUW-SU24]` | Wikipedia russa, Su-24 | https://ru.wikipedia.org/wiki/Су-24 |
| `[RUW-KH58]` | Wikipedia russa, Kh-58 | https://ru.wikipedia.org/wiki/Х-58 |
| `[ENW-KH58]` | Wikipedia inglese, Kh-58 | https://en.wikipedia.org/wiki/Kh-58 |
| `[ENW-KH31]` | Wikipedia inglese, Kh-31 | https://en.wikipedia.org/wiki/Kh-31 |
| `[ENW-MECH]` | Wikipedia inglese, Mech radar (N001) | https://en.wikipedia.org/wiki/Mech_radar |
| `[ENW-SAPFIR]` | Wikipedia inglese, RP-23 Sapfir | https://en.wikipedia.org/wiki/RP-23_Sapfir |
| `[ENW-MIG29]` | Wikipedia inglese, MiG-29 (N019, Tolkachev) | https://en.wikipedia.org/wiki/Mikoyan_MiG-29 |
| `[ENW-LANTIRN]` | Wikipedia inglese, LANTIRN | https://en.wikipedia.org/wiki/LANTIRN |
| `[RUW-AG]` | Wikipedia russa, Авиагоризонт (tipi di indicazione kAG, VsVS, VsZ) | https://ru.wikipedia.org/wiki/Авиагоризонт |
| `[PAT-US9989378]` | Brevetto US9989378B2 (convenzione degli orizzonti russi) | https://patents.google.com/patent/US9989378 |
| `[RUW-RI]` | Wikipedia russa, Речевой информатор | https://ru.wikipedia.org/wiki/Речевой_информатор |
| `[RI65-RE]` | Manuale tecnico RI-65 (3.838.003 RE), citato tramite ricerca, non scaricato | http://www.mayak.com.ua/images/docs/ri-65.pdf |
| `[RUW-SIREN]` | Wikipedia russa, Сирень (РЭП) | https://ru.wikipedia.org/wiki/Сирень_(РЭП) |
| `[CIA-SPS141]` | Documento declassificato USA (ISCAP 2014-033), via ricerca | https://www.archives.gov/files/declassification/iscap/pdf/2014-033-doc01.pdf |
| `[QSL-EW]` | Elenco apparati EW ex URSS (da Association of Old Crows) | https://www.qsl.net/n9zia/USSR-EW |
| `[SP-MERK]` | Secret Projects forum, Soviet targeting pods (Mercuriy), via ricerca | https://www.secretprojects.co.uk/threads/soviet-targeting-pods-mercuriy-lltv.40466/post-610887 |
| `[REDOV-AIK]` | «Авиация и космонавтика» 2004/02, MiG-27 (Klen), via ricerca | http://www.redov.ru/transport_i_aviacija/aviacija_i_kosmonavtika_2004_02/p4.php |
| `[BIZ-KLEN]` | Scheda commerciale Klen-PS | https://by.bizorg.su/pribory-aeronavigatsionnye-r/p6247656-lazernaya-stantsiya-podsveta-i-dalynometrirovaniya-klenps-samoletov-mig27-su22-su25 |
| `[DCS-PRICHAL]` | Forum DCS, citazione di catalogo UOMZ su Prichal (estratto di ricerca; discussione esatta non verificata, pagina protetta) | https://forum.dcs.world/topic/83672-lazernyj-dalnomer/ |
| `[ODB-AGAVA]` | Forum tecnico, termico da carro Agava-2 | https://odetievbrony.ru/viewtopic.php?id=759 |
| `[MIGFLUG-COL]` | MiGFlug, colore dei cockpit MiG | https://migflug.com/jetflights/mig-21-cockpit-color-turquoise-green/page/2/ |

Note sulle fonti:
- **airwar.ru** riprende in gran parte monografie russe a stampa (Gordon, Markovsky, «Авиация и космонавтика»). È la
  fonte più ricca, ma non cita sempre l'origine: un dato solo da lì vale **[M]**.
- **Manuale DCS MiG-29A (2025)** è un manuale di simulatore, ma per l'SPO-15LM è dichiaratamente basato su documentazione
  dell'apparato reale ed è la descrizione più dettagliata pubblica: **[M]**.
- Le fonti segnate "via ricerca" sono state lette solo come estratto del motore di ricerca (pagina bloccata o non
  scaricabile): restano **[B]** finché non vengono lette per intero.
