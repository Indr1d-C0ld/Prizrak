# 33 — Puntamento, aggancio e cannone: dati

> Ricerca A5 del programma armi (`docs/07_progetto_armi_e_balistica.md` §6, A5). Raccoglie, al livello di come si usano in cabina,
> i sistemi di puntamento e d'aggancio sovietici del 1983–89, che cosa emette ogni modo e chi lo sente dalla parte NATO, e i dati del
> GSh-301 che servono a usarlo: modi di tiro, munizioni, raffreddamento, usura, rinculo, mira. Il progetto che ne segue è in
> `docs/08_progetto_puntamento_e_cannone.md`.
>
> Compilato l'8/11/2026. È solo ricerca: codice, `data/`, manuale e piano 07 non sono stati toccati. Nessun sistema entra nel gioco
> per il fatto di essere qui.

---

## 0. Come si legge

**Confidenza** come negli altri dossier: **[A]** fonte primaria o due fonti indipendenti concordi; **[M]** una fonte affidabile;
**[B]** fonte debole, forum, fonte di gioco o conflitto. **STIMA** = valore del compilatore. **PROPOSTA DI GIOCO** = scelta di
progetto. **CALCOLO** = conto da dati citati, con lo script indicato (§7.3).

**Livello di dettaglio** (07 §2). Si descrive che cosa vede e che cosa fa il pilota, con i numeri che servono a far comportare il
gioco: campi, angoli, portate, tempi, che cosa emette. Non si descrivono algoritmi di guida o di tiro oltre a quanto serve a disegnare
una marca sull'HUD, né logiche di contro-contromisure, né procedure d'impiego reali.

**Le fonti, in breve.** Nessun manuale di volo (РЛЭ) vero di MiG-29, Su-24M, MiG-27 o Su-25 è stato trovato (vale il 29 §14.1). Le
fonti sono di tre generi:
- airwar.ru, che per il MiG-29 riassume la monografia di Markovskij e Perov: **[M]**;
- i manuali dei moduli di DCS World (FC3 in russo, MiG-29A in inglese): **fonte di gioco [B]**, utile perché riprende la simbologia e i
  nomi sovietici, ma da non confondere col vero. Dove airwar e DCS concordano, lo dico;
- schede e rapporti occidentali (GAO, FAS) per la parte NATO: **[M]**.

**Sigle delle fonti nuove** (elenco con URL al §7):
- `AW-MIG29-SUV` = la parte sul sistema d'arma della pagina airwar del MiG-29 (stessa pagina di `[AW-MIG29]`, letta qui per la SUV-29);
- `DCS-FC3RU` = DCS, *Flaming Cliffs 3*, manuale in russo (già nel 29);
- `DCS-29A` = DCS, *MiG-29A*, manuale in inglese (già nel 29);
- `GAO-AVR2` = rapporto GAO del gennaio 1993 sull'AN/AVR-2, tramite i risultati di ricerca;
- `FAS-AVR2` = scheda FAS dell'AN/AVR-2.

---

## 1. Sintesi: che cosa si aggiunge

1. **I modi di puntamento sovietici si somigliano tutti** **[M]**: una marca sull'HUD che il pilota porta sul bersaglio col muso
   dell'aereo (o con un cursore, o con la testa), un **aggancio** a pulsante (захват), una distanza da una sorgente scelta in automatico
   (radar, laser, quota e beccheggio, a stima), e il comando **ПР** («пуск разрешён», lancio consentito) quando le condizioni ci sono.
   Una **griglia fissa** (сетка) resta come riserva per tutto.
2. **Aria-terra.** Kaira-24 (Su-24M) e Kaira-23 (MiG-27K) designano col laser in volo livellato; Klen chiede la picchiata. Kh-29T e
   KAB-500Kr si **agganciano prima del lancio** sull'immagine del loro cercatore, solo con luce di giorno. Gli antiradar prendono il
   bersaglio da un **localizzatore passivo** a ±30° dall'asse, prima del lancio.
3. **Aria-aria.** Il MiG-29 ha radar, IRST col telemetro laser (KOLS) e casco «Щель-3УМ»; quattro modi di combattimento vicino:
   **scansione verticale**, **ОПТ** (un cerchio di 2,5°), **ШЛЕМ** (casco), **Фи0** (il cercatore del missile, cono di 2°). L'R-73 e
   l'R-60M agganciano **prima del lancio**.
4. **Che cosa emette.** Radar acceso: si sente sempre; l'inseguimento continuo dà il segnale d'**aggancio** sugli RWR. IRST, casco,
   TV e cercatori IR: **niente**. Telemetro e designatore laser: emettono, ma nel 1986 la NATO **non ha ricevitori laser in servizio**
   sugli aerei (il primo, AN/AVR-2 per gli elicotteri, ha il contratto di sviluppo nel 1988). Il cannone si sente e si vede.
5. **Il GSh-301.** Sul MiG-29 il tiro aria-aria usa il **KOLS** (IRST e laser) come sorgente principale, col metodo «несинхронный»; senza
   inseguimento c'è la **«прогноз-дорожка»** sulla base del bersaglio, e infine la griglia. Il sistema di tiro **sospende il fuoco da
   solo** per far riposare la canna anche col grilletto premuto. Il cannone era sconsigliato contro terra per il calore.

---

## 2. Aria-terra: come si mirava

### 2.1 Su-24M: PNS-24M «Tigr-NS» e Kaira-24

| Voce | Dato | Conf. | Fonte |
|---|---|---|---|
| Equipaggio | due: il navigatore lavora sul monitor IT-23M della Kaira, il pilota vola | [M] | 02 §1.2, `[AW-SU24M]` |
| Sistema | PNS-24M con calcolatore TsVU-10-058K, radar Orion-A, Relyef, Kaira-24, Fantasmagoriya per gli antiradar | [A] | 02 §3.2 |
| Modi della Kaira | **PMS** (mira manovrando l'aereo), **PKS**, **AKS** (inseguimento automatico corretto, per KAB e missili), **AK** di riserva | [M] | 02 §1.2, `[WR-KAIRA]` |
| Novità | sgancio delle KAB laser **in volo livellato e in leggera salita**: il prisma illumina la bomba dietro l'aereo; con la Klen si doveva picchiare | [M] | 02 §1.2 |
| Sequenza col Kh-29T | trova il bersaglio, marca sull'HUD, misura col laser, affina sul monitor, campo stretto, aggancia | [M] | 02 §1.2 |
| Dopo il lancio in AKS | il pilota può manovrare fino a 3 g e 90° d'inclinazione | [M] | 02 §1.2 |
| Bombe libere | col radar Orion-A anche senza vista del bersaglio | [M] | 02 §3.2 |

**Per il Prizrak**, che è monoposto: la torretta «Sova» c'è già (concept 02, nodi 20 e 23). La lezione del Su-24M è che quel lavoro lo
fa un navigatore; il monoposto ha l'autopilota d'attacco come compagno (concept 02 §4.2).

### 2.2 MiG-27K: PrNK-23K e Kaira-23

| Voce | Dato | Conf. | Fonte |
|---|---|---|---|
| Equipaggio | **un solo pilota** per tutto: carico di lavoro alto | [M] | 02 §1.2 |
| Modi dell'HUD | manuale, inseguimento, «linea delle esplosioni», anello, collimatore di riserva | [M] | 02 §5.1, `[WR-KAIRA]` |
| Kaira-23 nel muso | TV 16°×12° e 4°40'×3°20', laser, brandeggio 0…−160°, ±35° | [M] | 02 §1.1 |
| Aggancio delle armi (10 km di visibilità) | KAB-500L 3,5–6 km; KAB-500Kr 5–9 km; Kh-25L lancio 3–7 km; Kh-29T lancio 8–12 km | [M] | 02 §1.2 |
| Antiradar | Kh-25MP e Kh-27PS con il contenitore di designazione «Vjuga» | [M] | 29 §5.2 |

È il precedente più vicino al Prizrak: un monoposto con un sensore TV e laser a ±35° e −160°.

### 2.3 Su-25 e Su-25T

| Voce | Dato | Conf. | Fonte |
|---|---|---|---|
| Su-25: mirino | ASP-17BTs8; Klen-PS come telemetro anche per le armi non guidate | [B] | 02 §1.3, `[DCS-FC3RU]` |
| Su-25: bombe libere (modo «ОПТ-ЗЕМЛЯ») | la **marca di mira** in basso sull'HUD è il punto di caduta della prima bomba; sopra, la **linea prevista delle esplosioni** della serie; a sinistra la scala della distanza; **ПР** quando distanza, quota e velocità vanno bene; si sgancia col grilletto | [B] | `[DCS-FC3RU]` 3-59 |
| Su-25T: Shkval | TV stabilizzata 23×, campi 27°×36° e 0,7°×0,9°, brandeggio +15…−80°, ±25°; carro a 8–10 km; in prova 1984–90, non di reparto | [M] | 02 §1.4 |
| Su-25T: Merkuriy | TV a bassa luminosità in contenitore, 5,5°×7,3°, < 10 km, non stabilizzata | [B] | 02 §1.4 |
| Su-25T: armi | con Shkval o Merkuriy: Kh-25ML, Kh-29L, Kh-29T, KAB-500Kr; il TV va sul monitor IT-23M | [B] | `[DCS-FC3RU]` |
| Su-25T: antiradar | contenitore **L-081 «Fantasmagoriya»** sotto la fusoliera; si punta il muso verso la sorgente seguendo la Beryoza; entro **±30°** dall'asse compaiono rombi sull'HUD col tipo di radar; si sceglie col cursore, si aggancia, **ПР**, lancio. Il modo si chiama ПРГ («programmazione delle teste radar») | [B] (DCS), coerente con 29 §5.5 [M] | `[DCS-FC3RU]` 3-67, 3-68 |
| Griglia fissa (сетка) | riserva per il cannone e i razzi: correzioni da tabella, tiro «di accompagnamento e sbarramento» a **200–400 m** | [B] | `[DCS-FC3RU]` |

### 2.4 Designazione laser

| Sistema | Uso | Limite | Conf. |
|---|---|---|---|
| **Klen** (Su-25, Su-17M3/M4, MiG-27M/D) | il laser segue la linea di mira del collimatore: si mira col muso; KAB laser **solo in picchiata** | niente TV, niente brandeggio pubblicato | [M]/[B] (02 §1.3) |
| **Kaira-23/24** | TV e laser brandeggiabili; KAB in volo livellato o salita; cinque cadenze (codici); ≤ 7 m d'errore a 8 km | solo di giorno; ±35° | [M] (02 §1.2) |
| **Prichal** (Shkval) | telemetro-designatore, produzione dal 1988 | — | [B] (02 §1.3) |

Le armi laser **non agganciano prima**: KAB-500L e KAB-1500L prendono la macchia durante la caduta (5–7 km con 10 km di visibilità);
Kh-25ML e Kh-29L invece **agganciano sulla rotaia, laser acceso**, prima del lancio (29 §5.2, §5.4) **[M]**.

### 2.5 Aggancio TV prima del lancio

| Arma | Che cosa vede il pilota | Numeri | Conf. |
|---|---|---|---|
| **Kh-29T** | l'immagine del cercatore «Tubus-2» sul monitor; marca, aggancio, lancio; dopo 0,8 s la salita programmata | ricerca 12°×16°, inseguimento 2,1°×2,8°; **50–10 000 lux**; lancio 3–12 km | [A]/[M] (29 §5.4) |
| **KAB-500Kr** | l'immagine del cercatore «Krym» a correlazione; aggancio prima dello sgancio | campo 3,2°; **50–100 000 lux**; contrasto ≥ 0,15–0,2; aggancio 15–17 km su un aereo in piazzola; cieca negli ultimi 100 m | [M] (29 §5.1) |

Tutt'e due **non vanno di notte** **[M]** e non emettono.

### 2.6 Antiradar

| Arma | Designazione | Numeri | Conf. |
|---|---|---|---|
| **Kh-58** | dati del bersaglio dal localizzatore dell'aereo (Fantasmagoriya sul Su-24M) prima del lancio | cercatore ±30° in rotta, +10…−47°; memoria fino a 15 s; 40 km da 200 m | [M]/[A] (29 §5.5) |
| **Kh-25MP** | aggancio sul pilone prima del lancio | 1VP ±30°, 6°/s; 2VP ±30°, +20…−40°, 8°/s, memoria breve | [M] (29 §5.2) |
| **Kh-27PS** | dalla «Vjuga» | minima 9,5–10 km | [M] (29 §5.2) |

Il localizzatore **ascolta e basta**: non emette **[M]** (02 §4.3). Il radar bersaglio però deve essere acceso per tutto il tempo
della designazione.

### 2.7 MiG-29 contro terra

Dalla pagina airwar sulla SUV-29 `[AW-MIG29-SUV]` **[M]**:
- attacchi in picchiata (bombe, razzi, cannone), in richiamata (bombe), in volo livellato (bombe e KMGU); il modo di mira **si sceglie
  da solo** secondo il volo;
- durante l'attacco il **telemetro laser del KOLS misura di continuo** la distanza dal bersaglio; se non si può, la SUV passa a
  calcolarla **dalla quota e dal beccheggio**;
- dalla distanza il calcolatore ricava il **punto di caduta**, gli indici di direzione, il **segnale d'apertura del fuoco** e quello di
  **fine attacco**;
- riserva: la **griglia fissa**.

DCS (`[DCS-29A]`, **[B]**) aggiunge come si usa: in picchiata oltre 10° e vicino alla distanza di tiro il telemetro si accende da solo
(indice «А»); il pilota mette la marca sul bersaglio e la «preaggancia» col pulsante; spara fra 1 e 10 s dopo, meglio fra 1,5 e 4 s;
alla distanza minima lampeggia **ОТВ** (отворот, «via»). Coerente con airwar.

---

## 3. Aria-aria

### 3.1 Radar: scoperta, inseguimento, aggancio

| Modo (nome di DCS, sovietico) | Che cosa fa | Conf. |
|---|---|---|
| **ОБЗ** (обзор, scoperta) | il radar spazza un settore; le eco compaiono sull'HUD e sull'indicatore | [B] `[DCS-FC3RU]` |
| **СНП** (сопровождение на проходе, inseguimento durante la scansione) | tiene fino a **10 bersagli** senza smettere di spazzare; sceglie il più pericoloso | [M] `[AW-MIG29-SUV]`; [B] DCS |
| **РНП** (непрерывная пеленгация, inseguimento continuo) | dopo l'**aggancio** il radar guarda un bersaglio solo, perde gli altri | [M] airwar («ручной выбор и захват одной цели»); [B] DCS |
| **АТК** (attacco) | sull'HUD: la scala della distanza con **Dр макс** (bersaglio che non manovra), **Dр2 макс** (che manovra), **Dр мин**; la distanza attuale; la marca sul bersaglio; **ПР**; un riquadro che lampeggia quando il missile è pronto | [B] DCS 3-24; il calcolo delle «зоны разрешённых пусков» è [M] airwar |

**Che cosa ne sente il bersaglio.** DCS lo scrive in chiaro: l'inseguimento continuo il ricevitore d'allarme del nemico lo legge come
**aggancio e preparazione al lancio** **[B]**. Coerente con la fisica (02 §3.7) e con la Beryoza nel motore, che distingue già ricerca
e aggancio (`Contatto::aggancio`).

**Dati dei radar** (02 §3.4–3.6, **[M]**): N019 del MiG-29, caccia a 60–70 km, 40 km sul fondo, aggancio a 40–50 km; N010 del MiG-29M
(in volo dal 12/1/1987), antenna piana, 80 km, settore ±90°, mappa e inseguimento del terreno. **Nessun LPI** su radar sovietici
dell'epoca **[M]** (02 §3.7). La NATO conosce bene l'N019 per il caso Tolkačev **[M]** (02 §3.4).

**Guida semiattiva = emettere fino all'impatto.** R-27R e R-24R vogliono l'illuminazione continua del radar del lanciatore **[M]**
(29 §4.1): per tutto il volo del missile il bersaglio sente l'aggancio.

### 3.2 IRST: KOLS e OLS-27

| Voce | KOLS (MiG-29) | OLS-27 (Su-27) | Conf. |
|---|---|---|---|
| Ricerca | **±30° az, ±15° el**; ciclo 3,5 s (2 s su ±15°) | 120°×75°; finestre 60°×10°, 20°×5°, 3°×3° | [M] `[AW-MIG29-SUV]`, 02 §2.1 |
| Scoperta di un caccia | **15 km in coda** | 50 km in coda, 15 km di fronte | [M] |
| Inseguimento stabile | **12 km**; fino a **30°/s** | > 25°/s | [M] |
| Telemetro laser | **200–6500 m** | 0,3–3 km contro aerei, 0,3–5 km contro il suolo | [M] |
| Precisione | «più precisa del radar» negli angoli e nella distanza | 5' in angolo, 10 m in distanza | [M] |
| Emissione | **niente**: è passivo; si va all'attacco «in silenzio radio» | idem | [A] airwar, 02 §2.2 |

Nebbia, nubi e pioggia lo accecano; Sole e nubi illuminate danno falsi bersagli **[A]/[B]** (02 §2.2). Il telemetro laser emette, ma
contro i ricevitori della NATO del 1986 non conta (§4.2).

### 3.3 Combattimento vicino: i quattro modi del MiG-29

Airwar `[AW-MIG29-SUV]` **[M]** dice che RLPK e OEPrNK hanno un modo «ближний бой» con **aggancio automatico di un bersaglio che entra
in una zona verticale** disegnata sull'HUD, e che il casco dà la designazione alla SUV e ai cercatori dei missili. I dettagli dei modi
vengono da DCS **[B]**:

| Modo | Che cosa fa | Numeri (DCS, [B]) |
|---|---|---|
| **ВС** (scansione verticale) | radar o KOLS spazzano una fascia verticale davanti all'aereo; il pilota ci mette il bersaglio col muso; aggancio automatico | fascia di **3°** di larghezza, da **−10° a +50°**; aggancio in **1–3 s** |
| **ОПТ / СТРОБ** | i sensori guardano un punto fisso sull'asse; si porta il bersaglio nel cerchio (o il cerchio sul bersaglio col cursore) e si preme aggancio | cerchio di **2,5°**; aggancio «quasi istantaneo», un po' più lontano che in ВС |
| **ШЛЕМ** (casco) | si guarda il bersaglio nell'anello del casco e si preme aggancio; la designazione va insieme a radar, KOLS e cercatori IR | ±60° az, **+60…−14°** el (DCS-29A); 02 §2.3 dà −15…+60° e 20°/s **[M]** |
| **Фи0** (фи-ноль) | riserva: niente sensori dell'aereo, solo il **cercatore del missile** guarda avanti; si mette il bersaglio sotto la croce; quando aggancia, ПР | cono di **2°**; **ПР senza distanza**: si stima a occhio |

Le regole d'uso di DCS-29A per il casco, coerenti con airwar: premendo AGGANCIO il cercatore IR del missile va dove guarda il casco,
**qualunque cosa abbiano agganciato KOLS o radar**; se il cercatore aggancia per primo, si lancia **stimando la distanza a occhio**
**[M]** airwar, **[B]** DCS. Per l'R-60M bisogna **tenere il bersaglio nel casco** fino al lancio; l'R-73 no **[B]**.

### 3.4 Il casco «Щель-3УМ»

| Voce | Dato | Conf. |
|---|---|---|
| Che cos'è | sistema di designazione sul casco (НСЦ) dello ZShK «Arsenal» di Kiev, con il visore НВУ-2М; sensori ottici in cabina leggono la testa | [A] 02 §2.3, airwar |
| Su che cosa | MiG-29 (ОЭПС-29: KOLS e «Щель-3УМ» / «Щель-3УМ-1»), Su-27 | [M] airwar |
| Che cosa si vede | un anello luminoso collimato davanti all'**occhio destro**; nessuna immagine | [B] 02 §2.3; [B] DCS |
| Campo | **±60° az**, da **−15° a +60° el**; la linea di mira segue fino a **20°/s** | [M] 02 §2.3 |
| A chi parla | radar, KOLS e cercatori IR (R-73, R-60M; nelle fonti generali anche R-27T e R-27ET) | [M] airwar; [B] naked-science |
| Oggi | in Russia usato poco: problemi tecnici, superato | [B] naked-science |

Il casco **non ha un modo aria-terra** in nessuna fonte trovata **[M]** (assenza di prove): designa bersagli aerei.

### 3.5 Aggancio dei cercatori prima del lancio

| Missile | Designazione fuori asse | Cercatore | Che cosa sente il pilota | Conf. |
|---|---|---|---|---|
| **R-60M** | ±17–20° | IR raffreddato ad azoto («Komar-M») | tono d'aggancio, **ПР** | [M] 29 §4.1; [B] tono (DCS) |
| **R-73** | **±45°**, giroscopio ±75°, inseguimento **60°/s** | IR «Mayak», raffreddato in profondità, tutti gli aspetti; **aggancio sulla rotaia** | tono, ПР che lampeggia | [A]/[M] 29 §4.1 |
| R-13M | giroscopio 40° | IR a freon dal lanciatore | tono | [M] 29 §4.1 |
| R-27R | ±50° | semiattivo: il radar illumina | ПР dal radar | [M] |

Valgono i limiti di lancio del 29 §4.1 (R-60M fino a 7 g; R-27 fino a 5 g e rollio < 50°/s) e i limiti della baia del 29 §13.5. Il
cercatore IR deve **vedere** il bersaglio dalla baia: il trapezio porta il missile fuori dal flusso prima del lancio (17 §1.2).

### 3.6 Zone di lancio sull'HUD

Sovietico: **зона разрешённых пусков** (ЗРП), calcolata dal radar o dal KOLS **[M]** (airwar). Si mostra come una scala di distanza con
tre marche, Dр макс, Dр2 макс, Dр мин, e la distanza attuale **[B]** (DCS). Senza distanza (Фи0, casco con solo il cercatore) **non
c'è zona**: ПР vuol dire solo «il cercatore vede» **[B]**.

---

## 4. Che cosa emette ogni modo, e chi lo sente dalla parte NATO nel 1986

### 4.1 Tabella

| Modo o apparato | Emette? | Chi lo sente nel 1986 | Conf. |
|---|---|---|---|
| Radar in scoperta (ОБЗ, СНП) | **sì**, banda X | RWR dei caccia (ALR-56, ALR-69, ARI 18241…), ESM a terra e in volo (E-3, RC-135, EF-111), batterie con ricevitori | [M] 11 §10.4, 02 §3.7 |
| Radar in aggancio (РНП, АТК) | **sì**, fascio fermo sul bersaglio | il bersaglio vede l'**aggancio** sul suo RWR | [A] principio, [B] DCS |
| Illuminazione per R-27R | **sì**, fino all'impatto | il bersaglio, per tutto il volo del missile | [M] 29 §4.1 |
| Interrogazione IFF (Parol') | **sì** | non trovato che cosa la NATO ne ascoltasse | [B] |
| IRST (ricerca e inseguimento) | **no** | nessuno | [A] |
| Telemetro laser dell'IRST, della torretta | sì, impulsi a 1,06 µm | **nessuno sugli aerei**: il primo avvisatore laser dell'Esercito USA, l'AN/AVR-2, ha il contratto di sviluppo nel **1988** e la produzione dal 1992 | [M] `GAO-AVR2`, `FAS-AVR2` |
| Designatore laser (KAB, Kh-25ML, Kh-29L) | sì, a impulsi per tutto il volo dell'arma | come sopra; la macchia a 1,06 µm non si vede a occhio | [M]; visori notturni: non trovato [B] |
| Casco | no | nessuno | [A] |
| Canale TV, BL, IR della torretta | no | nessuno | [A] |
| Cercatori IR dei missili (aggancio) | no | nessuno; il **lancio** si vede (fumo, fiamma) | [M] 17 §4.1 |
| Cercatori TV (Kh-29T, KAB-500Kr) | no | nessuno | [M] |
| Localizzatore antiradar | no | nessuno; il radar bersaglio però deve restare acceso | [M] 02 §4.3 |
| Comando di Kh-23, Kh-25MR; collegamento della KAB-1500TK | **sì**, per tutto il volo | non trovato chi | [M] 29 §5.7 |
| Cannone | **vampata, rumore**, fumo; i traccianti se nel nastro | gli occhi e le orecchie a terra; di notte la vampata come una luce | [A] principio |
| Sportello aperto | firma radar più alta (×4 di fronte e da sopra nel motore) | i radar che guardano | STIMA (21 §10.3) |

### 4.2 Lettura per il Prizrak

- **Il silenzio vero** è IRST, casco, TV, cercatori IR e TV, localizzatore. Il laser è silenzioso **per la NATO del 1986**:
  dagli anni '90 in poi non lo sarebbe più. Va detto nel manuale, perché è una conseguenza della data.
- **Il radar** si paga sempre, e di più in aggancio. Per la NATO, un'emissione in banda X d'un tipo sconosciuto o sovietico sopra la
  RFT è già una prova (06 §3.4 del progetto mondo vivo).
- **Il cannone** è l'arma più rumorosa: a basso profilo una raffica si sente a chilometri e la vampata di notte si vede. Il colpo dice
  «qui c'era qualcuno che sparava da un aereo»; il proietto da 30×165 a terra dice «sovietico».

---

## 5. Il GSh-301

### 5.1 Arma: quel che si aggiunge al 29 §3.1

Il 29 §3.1 resta il riferimento (massa 46 kg, 1500–1800 colpi/min, V0 870 m/s proposta, vita 2000 colpi, 0,7 l d'acqua, rinculo circa
8 t, gittata utile 200–800 m in aria e 1200–1800 m al suolo). Dalla rilettura di airwar `[AW-GSH301]` **[M]**:

| Voce | Dato | Conf. |
|---|---|---|
| Colpo in camera | il GSh-301 tiene **una cartuccia già in camera** per aprire subito il fuoco: è la ragione del raffreddamento della culatta | [M] |
| Acqua | evapora, il vapore esce dalle scanalature esterne della canna; «basta per tutta la dotazione in qualunque modo» secondo i progettisti | [M] |
| Usura | sparare **tutto il nastro** anche a raffiche di 35–40 colpi con le pause prescritte **deforma la canna**: dopo una dotazione intera la canna «scorre» ed è da cambiare | [M] |
| **Pause automatiche** | rimedio adottato: la logica del sistema di tiro **allunga le pause fra le raffiche** e il cannone **smette di sparare da solo per qualche secondo anche col pulsante premuto** | [M] |
| Esplosioni in culatta | anche **dopo** il tiro, quando il calore arriva alla camera; giugno 1986, MiG-29: un'ala danneggiata e il motore sinistro fuori uso, atterraggio su un motore | [M] |
| Rinculo | 8 t; nei primi MiG-29 le scosse **guastavano apparati** di bordo | [M] |
| Contro terra | il calore ne ha **limitato l'uso contro terra**; lì si preferisce il GSh-30-2; il posto del 301 è il combattimento vicino | [M] |
| Alimentazione | MiG-29: nastro da destra, cassetta davanti alla gamba anteriore; Su-27: da sinistra, cassetta trasversale con un pressore pneumatico del nastro | [M] |
| Accensione | elettrica a 27 V; cartuccia pirotecnica di riserva 9-EM-623 contro la mancata accensione | [A] (29 §3.1) |
| Probabilità richiesta | col prototipo TKB-687 contro un F-4E che manovra: **0,2–0,7** (requisito di progetto, non risultato di reparto) | [M] `[AW-MIG29]` |
| Cannone acceso prima | sul MiG-21 il cannone si alimenta 1–2 minuti prima | [B] 29 §14.1 |

### 5.2 Munizioni e nastro

Il 29 §3.2 ha i tipi e le cariche:

| Sigla del progetto | Sigla vera | Proietto | Che cosa fa | Note |
|---|---|---|---|---|
| **OFZ** | OFZ-30-GSh (9-A-4002) | 390 g, 48,5–49 g di A-IX-2 | alto esplosivo incendiario; spoletta AG-30 con ritardo, armamento a **150 m** | [A]/[M] |
| **OFZT** | OFZT-30-GSh | 387 g, 43,3 g | come OFZ, **tracciante da 1,5 a 4,0 s** | [A] |
| **BR** | BR-30-GSh | 390 g, 14,6 g | perforante esplosivo, spoletta di fondo DA-30; penetrazione non trovata | [M] |
| **AP-T** | BT (9-A-4511) | 403 g | perforante tracciante, senza esplosivo; penetrazione come il 3UBR6 terrestre: 20 mm a 700 m, 14 mm a 1500 m (acciaio a 60°) | [M] |
| ME-30 | ME-30 | 404 g, 28 sottoproietti | data non trovata: **fuori lotto** | [M] |

**Nastri veri** **[M]**: Koll dà l'esempio 4 BT, 4 OFZ, 4 OFZT; il GSh-6-30A usa di solito 2 OFZ e 1 BR, col tracciante ogni 4–5
colpi solo nei tiri dimostrativi. **Massa** di una cartuccia OFZ 832–833 g; 150 colpi circa 125 kg (CALCOLO, 21 §1.3).

### 5.3 Raffica e modi

| Fonte | Modi | Conf. |
|---|---|---|
| MiG-29, airwar | **automatico** fino a **3/4 della dotazione**; raffica interrotta **«отсечка» a 25 colpi** (1 s); **«учебный»** (addestramento) a **7 colpi**; **almeno 3 s** fra due raffiche | [M] (29 §3.3) |
| GSh-301, airwar | raffica **corta raccomandata 7–15** colpi; **lunga** 35–40 | [M] |
| MiG-29, DCS | selettore «ВСЕ» (automatico) e «ОДИН. 0,5 ВСЕ» (interrotto) | [B] |
| Su-25, DCS | munizioni del cannone mostrate **in quarti**: К, 1/2, 1/4, «zebra» | [B] (29 §14.1) |

Il «fino a 150 d'un fiato» di en.wikipedia viene da una diapositiva amatoriale **[B]** (29 §1, riga 13).

**La scelta del 6/11** (21 §10.3): raffica normale di circa 15 colpi, dieci raffiche, si può tenere premuto fino ai 150 consumando acqua
e canna. Il progetto 08 §4.1 la riconcilia coi modi veri.

### 5.4 Raffreddamento, usura, rinculo: numeri per il gioco

| Grandezza | Valore | Natura |
|---|---|---|
| Spinta di rinculo media in raffica | **12–15 kN** lungo l'asse del cannone (1500–1800 colpi/min) | CALCOLO: per colpo m·v0 + β·m_carica·v0 = 0,39·870 + 1,5·0,12·870 ≈ 500 N·s; β = 1,5 è la regola dei manuali di balistica interna per il gas, STIMA |
| Picco | circa **78 kN** (8 t) | [M] |
| Effetto sull'aereo a 21,7 t | **−0,06 g** lungo l'asse finché spara; una raffica di 15 colpi toglie circa **0,35 m/s** | CALCOLO |
| Momento d'imbardata | circa **12–18 kN·m** a muso a sinistra con il cannone a 1–1,2 m dall'asse | CALCOLO; braccio STIMA (21 §10.3 dà solo la spalla sinistra) |
| Momento di beccheggio | circa **6 kN·m** a cabrare, cannone 0,5 m sopra il baricentro | CALCOLO, braccio STIMA |
| Calore | indice della canna: il modello del 29 §3.3 (+1 a colpo, 3–5 colpi al secondo smaltiti con l'acqua) | STIMA |

### 5.5 Mira: sorgenti di distanza e metodi

Dalla SUV-29 `[AW-MIG29-SUV]` **[M]**, coi dettagli dell'HUD da DCS **[B]**:

| Metodo | Quando | Che cosa si vede | Distanza da |
|---|---|---|---|
| **Несинхронный** (asincrono), a vista | bersaglio **agganciato** da KOLS o radar, visibile | sotto i **1200 m** compare una **croce mobile** con la scala circolare della distanza (0–1200 m) e l'anello; si porta la croce sul bersaglio col muso; fuoco; **ОТВ** per uscire | KOLS (principale) o radar |
| Несинхронный, senza vista | agganciato, in nube o di notte | gli **errori di mira** calcolati, da «azzerare» col muso: anello sulla croce fissa, poi il punto nell'anello | KOLS o radar |
| **Прогноз-дорожка** | nessun inseguimento, bersaglio visibile, **solo in coda** | due linee che disegnano la traiettoria dei proietti; la loro distanza è la **base del bersaglio** (l'apertura alare, impostata dal pilota, 20 m di serie in DCS); si spara quando le estremità alari toccano le linee | la base data dal pilota (stima ottica) |
| **Сетка** (griglia fissa) | tutto il resto guasto | una griglia graduata centrata sull'asse; correzioni da tabella; tiro di accompagnamento e sbarramento a 200–400 m | nessuna, a occhio |
| Contro terra | picchiata | marca di mira, distanza misurata dal **laser** di continuo, ПР, ОТВ | laser del KOLS; se manca, **quota e beccheggio** |

Distanze di tiro di DCS-29A **[B]**: tiro mirato 200–1220 m; efficace 200–800 m, coerente con la gittata utile di airwar **[M]**.

### 5.6 Che cosa fa il proietto in volo

CALCOLO a punto materiale con la Cd del 29 §3.2, ISA, senza vento (`proietto.py`, §7.3):

| Quota, velocità dell'aereo | 400 m | 800 m | 1200 m | 1800 m |
|---|---|---|---|---|
| 0 m, 0 m/s (al suolo, per confronto) | 0,49 s; caduta 1,1 m | 1,06 s; 5,0 m | 1,71 s; 12,5 m | 2,92 s; 33,7 m |
| 0 m, 150 m/s | 0,42 s; 0,8 m | 0,89 s; 3,6 m | 1,43 s; 8,8 m | 2,40 s; 23,3 m |
| 0 m, 250 m/s | 0,38 s; 0,7 m | 0,81 s; 2,9 m | 1,29 s; 7,2 m | 2,15 s; 18,9 m |
| 5000 m, 250 m/s | 0,37 s; 0,7 m | 0,77 s; 2,8 m | 1,19 s; 6,5 m | 1,89 s; 15,8 m |

Lettura: a 800 m il proietto ci mette meno di un secondo; un bersaglio che taglia a 200 m/s si sposta di circa 160 m, cioè circa 11° di
anticipo. È il motivo per cui senza una distanza misurata si spara solo in coda (прогноз-дорожка). A terra, da 1200–1800 m, la caduta
è di 7–34 m: la marca di mira contro terra deve conoscere la distanza.

### 5.7 Lo sportello

| Voce | Dato | Conf. |
|---|---|---|
| Precedente | F-22: lo sportello del M61 si apre **solo durante il tiro**, per la firma | [M] (21 §10.3) |
| Nel motore | selettore CHIUSO, AUTO, APERTO (0.36.1); 0,4 s; ×4 di fronte e da sopra; AUTO resta chiuso finché il tiro non c'è | dato del motore; valori STIMA [B] |
| Posizione | spalla sinistra, volata a 7,5 m dal muso, sopra e dietro il bordo della presa, perché i gas non entrino nel motore e la vampata non accechi | STIMA (21 §10.3) |
| Gas nei motori | sul MiG-29 il cannone è nella radice dell'ala sinistra **[M]**; casi di stallo del compressore dai gas di sparo: **non trovati** per MiG-29 e Su-27 | — |
| Resistenza dello sportello aperto | **non trovata** per nessun aereo | — |

---

## 6. Pronto / manca

| Voce | Pronto | Manca |
|---|---|---|
| Modi aria-terra sovietici | sequenze e simboli (ПР, ОТВ, marca, linea delle esplosioni, сетка); Kaira, Klen, Shkval; antiradar | un РЛЭ vero; forma esatta dei simboli dell'ILS-31 (10 §4.3) |
| Aggancio TV | campi, luce, contrasto, portate di Kh-29T e KAB-500Kr | tempo d'aggancio del cercatore (STIMA) |
| Radar aria-aria | modi, ЗРП, emissione in aggancio; dati N019 e N010 | settori e barre dell'N010; tempi d'aggancio |
| IRST | KOLS e OLS-27: campi, portate, laser, velocità | falsi bersagli in numeri |
| Casco | campo, velocità, a chi parla, regole d'uso con R-73 e R-60M | tempo di designazione al cercatore |
| Cercatori aria-aria | angoli, velocità d'inseguimento, aggancio sulla rotaia | tempo d'aggancio; durata del refrigerante dell'R-60M e dell'R-73 |
| Emissioni | tabella §4.1; assenza di ricevitori laser NATO nel 1986 | che cosa la NATO sentiva dell'IFF sovietico; visori notturni contro 1,06 µm |
| GSh-301 | modi, raffiche, pause automatiche, acqua, usura, autoaccensione, rinculo, munizioni, nastri, mira con le sue sorgenti | salita alla cadenza; resistenza dello sportello; gas e motori; dispersione della raffica |

---

## 7. Fonti

### 7.1 Lette in questa sessione

Nessun file è stato scaricato da questa sessione. Ho letto le copie in testo già scaricate dalla sessione A1 l'8/11/2026, nello
scratchpad di quella sessione (`…/cc2ca8e6-…/scratchpad/testi/`), con `sed` e `grep`; nessuna è stata eseguita:

- `[AW-MIG29]`, `[AW-MIG29-SUV]` http://www.airwar.ru/enc/fighter/mig29.html (`airwar_mig29.txt`): SUV-29, OEPS-29, KOLS, «Щель-3УМ»,
  modi del cannone, attacchi a terra, requisito di probabilità;
- `[AW-GSH301]` http://www.airwar.ru/weapon/guns/gsh301.html (`aw_gsh301.txt`): camera, acqua, usura, pause automatiche, esplosioni
  in culatta, rinculo, uso contro terra, alimentazione;
- `[DCS-FC3RU]` manuale DCS FC3 in russo, URL al 29 §16.4 (`fc3_ru.txt`): modi del MiG-29 (ОБЗ, СНП, РНП, АТК, ВС, ОПТ, ШЛЕМ, Фи0,
  несинхронный, прогноз-дорожка), del Su-25 e del Su-25T (ОПТ-ЗЕМЛЯ, Shkval, Fantasmagoriya, сетка). **Fonte di gioco [B]**;
- `[DCS-29A]` manuale DCS MiG-29A in inglese, URL al 29 §16.4 (`dcs_mig29a.txt`): casco, ОПТ, BS, griglia, cannone, attacchi a terra.
  **Fonte di gioco [B]**;
- `[AW-R73]`, `[AW-R60M]`, `[MIS-R73]`, `[MIS-R60]` (29 §16.1): angoli di designazione.

### 7.2 Solo dai risultati di ricerca (non scaricate)

- `[GAO-AVR2]`, `[FAS-AVR2]`: AN/AVR-2, contratto di sviluppo 1988, produzione piena approvata nel febbraio 1992, su AH-64, OH-58D,
  MH-60K e altri: https://man.fas.org/dod-101/sys/ac/equip/an-avr-2.htm e il riassunto del rapporto GAO del gennaio 1993 nei
  risultati;
- naked-science.ru, «Авиашлемы: виртуальная реальность…»: https://naked-science.ru/article/tech/aviashlemy-virtualnaya-realnost-v
  (designazione col casco per R-27T, R-27ET, R-73, R-60M; uso raro oggi). **[B]**;
- electronics.ru, articolo 1270: https://www.electronics.ru/files/article_pdf/1/article_1270_661.pdf (requisiti generali dei sistemi
  di posizione del casco, non della «Щель»). Non usato per numeri.

### 7.3 Script

- `proietto.py`, nello scratchpad di questa sessione,
  `/tmp/claude-1000/-home-randolph-Claude-melchior-f19-f117/31d02f53-3b12-4db2-b35c-4eac041dac20/scratchpad/script/proietto.py`:
  punto materiale con la Cd del 29 §3.2 e l'ISA, per la tabella del §5.6.

### 7.4 Dossier del progetto

02 (§1–§7), 03 (§4, §5), 17 (§1.2, §4), 21 (§1, §10.3), 28, 29 (§1, §3, §4, §5, §13, §14), 30 (§3.4, §7), 31 (§6), 11 (§10.4);
`docs/02_concept_torretta_ottica.md`; `docs/00_VISIONE.md` §7–8.
