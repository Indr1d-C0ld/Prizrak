# 13 — URSS: le forze amiche, 1983–1989 (dossier per «Prizrak»)

> Ambito: il catalogo delle **forze amiche** che il Prizrak incontra in volo e al suolo. **Solo forze sovietiche**,
> comprese quelle di stanza all'estero: Gruppo di forze in Germania (GSVG/ГСВГ), Gruppo settentrionale in Polonia
> (SGV/СГВ), Gruppo centrale in Cecoslovacchia (TsGV/ЦГВ), Gruppo meridionale in Ungheria (YuGV/ЮГВ). Le forze
> armate degli alleati del Patto sono **escluse** per decisione del committente (nota in §3.4). Aviazione sovietica,
> difesa aerea amica (VVS, PVO e truppe contraeree delle forze di terra), radar di terra, forze di terra sullo sfondo,
> marine; IFF e fuoco amico. Per ogni voce: varianti e anni, nome NATO, schieramento, dimensioni per il
> modello 3D, prestazioni, armi e sensori con le bande, firme, aspetto, ruolo nel gioco, priorità, fonti d'immagine.
> Non si ripetono: sensori e avionica di bordo (dossier 02), armi aeree (dossier 03), organizzazione e ordine di
> battaglia dei reggimenti (dossier 05), disturbatori in dettaglio (dossier 06 §6). Compilato: 30 ottobre 2026.
> Schema dei dati e criteri di priorità: `docs/04_catalogo_mezzi_e_armi.md`.

---

## 0. Convenzioni e avvertenze

**Confidenza** (accanto a ogni dato):
- **[A]** alta: fonte primaria, oppure due o più fonti indipendenti concordi.
- **[M]** media: una sola fonte affidabile, oppure conoscenza consolidata non riverificata in questa sessione.
- **[B]** bassa: stima, fonte debole, fonti in conflitto, ricordo non verificato.

**STIMA** = valore proposto per il gioco, non dato storico. **FINZIONE** = elemento inventato. **CALCOLO** = conto
fatto qui da dati citati.

**Sigle delle fonti** tra parentesi quadre, es. `[CM-KREM]`. Elenco con URL nella §11. Dove scrivo «dossier 05 §1.4»
il dato e la sua fonte stanno là.

**Bande radar.** Lettere NATO (A–M) come nel dossier 02 §0.1. Quando una fonte usa le lettere IEEE (S, C, X) lo
scrivo esplicitamente («banda S IEEE»). Molte fonti mescolano i due sistemi: è la prima causa di errore.

**Dimensioni** in metri: lunghezza × apertura (o larghezza) × altezza. Per gli aerei a geometria variabile: apertura
a freccia minima / massima. Per gli elicotteri: lunghezza della fusoliera e diametro del rotore.

**Firme (tutte STIMA salvo indicazione).** Il gioco ha bisogno di ordini di grandezza, non di cifre esatte.
- **RCS frontale, banda X**, classi: **S** < 1 m²; **M** 1–5 m²; **L** 5–20 m²; **XL** 20–100 m²; **XXL** > 100 m².
  Riferimenti già fissati: MiG-29 3–5 m², Su-27 10–15 m², Su-24 5–15 m² (dossier 01 §7.10). Gli altri valori sono
  scalati da questi per dimensioni e forma **[B]**. Nelle bande metriche (VHF) le RCS crescono (dossier 06 §4).
- **IR**, classi relative: **IR-1** turboalbero o turboelica con scarichi schermati; **IR-2** turbogetto senza
  postbruciatore; **IR-3** bimotore a pieno regime militare; **IR-4** postbruciatore acceso (domina tutto). Mezzi di
  terra: **T-d** diesel (cofano e scarico 80–300 °C), **T-t** turbina a gas (scarico molto più caldo, T-80) **[B]**.
  Il modello fisico sta nel dossier 06 §5 e nel dossier 07 §5.

**Priorità** (dal documento 04): **A** indispensabile per la vertical slice (Fulda 1986) e per ogni missione del
teatro centrale; **B** completa un teatro; **C** sfondo e ambiente.

**Fonti d'immagine.** Non ho scaricato immagini. Le fonti suggerite sono a licenza libera **in generale**; la licenza
va controllata **file per file** prima dell'uso. Le principali:
- **Wikimedia Commons**, categorie per tipo (nome inglese del mezzo). Molte foto sono CC BY-SA: obbligo di
  attribuzione **[A]**.
- **Bundesarchiv su Commons** (serie Bild 183, agenzia ADN della RDT): migliaia di foto della NVA e del GSVG, CC BY-SA 3.0
  DE **[A]**.
- **Foto del Dipartimento della Difesa e della US Navy** (NARA, DVIDS, Commons): pubblico dominio. Utili per navi
  sovietiche, bombardieri e pattugliatori fotografati durante le intercettazioni **[A]**.
- **Tavole di *Soviet Military Power*** (DoD, 1981–1990): pubblico dominio; disegni d'epoca dei mezzi sovietici, utili
  anche come «sguardo dell'intelligence» per il libretto di riconoscimento **[A]** (vedi `[SMP84]`).
- I siti di appassionati (airhistory.net, 16va.be, airwar.ru) **non** sono a licenza libera: solo come riferimento
  per colori e numeri di bordo, mai da copiare.

### 0.1 Glossario minimo

| Termine | Cirillico | Significato |
|---|---|---|
| PVO strany | ПВО страны | Difesa aerea del territorio (forza armata separata) |
| PVO SV / voyska PVO SV | войска ПВО Сухопутных войск | Truppe contraeree delle forze di terra |
| ZRK | ЗРК, зенитный ракетный комплекс | Sistema missilistico superficie-aria (SAM) |
| ZRV | ЗРВ, зенитные ракетные войска | Truppe missilistiche contraeree della PVO |
| RTV | РТВ, радиотехнические войска | Truppe radiotecniche (radar di scoperta) |
| GRLO / opoznavaniye | ГРЛО, государственное радиолокационное опознавание | Identificazione radar di Stato (IFF) |
| «svoy-chuzhoy» | «свой-чужой» | «Amico-nemico» (IFF in senso comune) |
| Kremniy | «Кремний» | Prima famiglia di IFF (anni '50–'80) |
| Parol' | «Пароль» | IFF che sostituisce il Kremniy dal 1977 |
| koridor prolyota | коридор пролёта | Corridoio di transito degli aerei amici |
| zapret ognya | запрет огня | Divieto di fuoco (ordine o settore). **Ricostruito [B]: non confermato come ordine radio** (dossier 23 §5.7) — *corretto secondo il dossier 23 §9.4, 2026-12-04* |
| bortovoy nomer | бортовой номер | Numero di bordo (tattico) |
| OVE REB | ОВЭ РЭБ, отдельная вертолётная эскадрилья РЭБ | Squadriglia autonoma elicotteri di guerra elettronica |
| OVP BU | ОВП БУ, отдельный вертолётный полк боевого управления | Reggimento elicotteri d'armata |
| PMP | ПМП, понтонно-мостовой парк | Parco ponti di barche |

---

## 1. Sintesi in una tabella

Teatri: **C** = Europa centrale; **N** = nord e Baltico; **S** = sud, Mar Nero e Iran. Le voci con due priorità
cambiano peso secondo il teatro.

| Voce | Categoria | Teatri | Anni utili | Ruolo nel gioco | Pr. | § |
|---|---|---|---|---|---|---|
| MiG-21bis | caccia | C N S | 1983–89 | scorta d'area nei primi anni, PVO | B | 2.1 |
| MiG-23MLD | caccia | C N S | 1983–89 | scorta, pattuglia sul corridoio | A | 2.1 |
| MiG-29 (9.12) | caccia | C N S | 1985–89 | scorta, spazzata | A | 2.1 |
| Su-27 | caccia | N C | 1986–89 | scorta a lungo raggio, barriera | A | 2.1 |
| MiG-25PD/PDS | intercettore | N S C | 1983–89 | PVO, rischio al rientro | B | 2.1 |
| MiG-31 | intercettore | N | 1983–89 | barriera PVO, rischio al rientro | B | 2.1 |
| Su-15TM | intercettore | N S | 1983–89 | PVO, rischio al rientro | B | 2.1 |
| Su-24 / Su-24M | bombardiere del fronte | C N S | 1983–89 | ondata notturna, compagno di missione | A | 2.2 |
| Su-17M3/M4 | caccia-bombardiere | C N S | 1983–89 | ondata, soppressione | A | 2.2 |
| MiG-27K/D/M | caccia-bombardiere | C N | 1983–89 | ondata, soppressione | A | 2.2 |
| Su-25 | assalto | C S | 1983–89 | appoggio vicino, sfondo del fronte | A | 2.2 |
| Tu-16 (K, P, Yolka) | bombardiere, EW | N S | 1983–89 | ondata navale, disturbo | B | 2.3 |
| Tu-22 (K, P, R) | bombardiere, EW | N S C | 1983–89 | ondata, disturbo | B | 2.3 |
| Tu-22M2/M3 | bombardiere | N S C | 1983–89 | ondata a lungo raggio | B | 2.3 |
| Su-24MR, MiG-25RB, Su-17M4R | ricognizione | C N S | 1983–89 | ricognizione prima e dopo il colpo | B | 2.4 |
| Yak-28R, MiG-21R | ricognizione | C | 1983–87 | sfondo | C | 2.4 |
| A-50 | radar aviotrasportato | C N | 1985–89 | guida, «occhio» amico | A | 2.5 |
| Tu-126 | radar aviotrasportato | N | 1983–84 | sfondo | C | 2.5 |
| Il-76MD, An-12, An-26 | trasporto | C N S | 1983–89 | traffico, aviosbarchi | B | 2.5 |
| Il-78 | rifornitore | — | 1987–89 | quasi assente per l'aviazione del fronte | C | 2.5 |
| Yak-28PP | disturbo di scorta | C | 1983–89 | disturbo, interferenza sugli amici | A | 2.6 |
| Su-24MP | disturbo di scorta | C | metà anni '80–89 | disturbo | B | 2.6 |
| Tu-16P, Tu-22P, An-12PP | disturbo a distanza | C N S | 1983–89 | disturbo | B | 2.6 |
| Mi-8PPA, Mi-8SMV | elicotteri da disturbo | C N S | 1983–89 | disturbo al fronte | A | 2.6 |
| Mi-24V/P | elicottero d'attacco | C S | 1983–89 | sfondo del fronte, fuoco amico | A | 2.7 |
| Mi-8T/MT | elicottero da trasporto | C N S | 1983–89 | traffico, ricerca e soccorso | A | 2.7 |
| Mi-6, Mi-26, Mi-2 | elicotteri | C | 1983–89 | sfondo | C | 2.7 |
| Ka-25, Ka-27, Mi-14 | elicotteri navali | N S | 1983–89 | marina | B/C | 2.7 |
| Gruppi di forze all'estero (SGV, TsGV, YuGV) | schieramento | C | 1983–89 | chi vola dove fuori dalla RDT | A/B | 3 |
| Forze armate degli alleati del Patto | escluse | — | — | solo come presenza implicita (nota §3.4) | — | 3.4 |
| S-75M Volkhov | SAM PVO | C N S | 1983–89 | ombrello, fuoco amico | A | 4.1 |
| S-125M1 Neva | SAM PVO | C N S | 1983–89 | ombrello, fuoco amico | A | 4.1 |
| S-200 V/VM | SAM PVO | C N S | 1983–89 | ombrello lontano | B | 4.1 |
| S-300PT/PS | SAM PVO | N C | 1983–89 | ombrello sulle città | B | 4.1 |
| 2K11 Krug | SAM d'armata | C | 1983–89 | ombrello sul fronte | A | 4.2 |
| 2K12 Kub | SAM di divisione | C N S | 1983–89 | ombrello sul fronte | A | 4.2 |
| 9K37 Buk | SAM | C | 1983–89 | ombrello sul fronte | B | 4.2 |
| 9K33 Osa | SAM di divisione | C N S | 1983–89 | ombrello sul fronte | A | 4.2 |
| 9K35 Strela-10, 9K31 Strela-1 | SAM di reggimento | C N S | 1983–89 | fuoco amico a bassa quota | A | 4.3 |
| Strela-2M, Strela-3, Igla-1, Igla | spalleggiabili | C N S | 1983–89 | fuoco amico a bassa quota | A | 4.3 |
| ZSU-23-4 Shilka, ZU-23-2 | cannoni | C N S | 1983–89 | fuoco amico a bassa quota | A | 4.3 |
| 2K22 Tunguska | cannoni e missili | C | 1984–89 | raro | C | 4.3 |
| S-300V | SAM del fronte | C | 1988–89 | raro | C | 4.2 |
| P-18, P-19, P-37, P-40, P-14, ST-68, 5N87, Nebo, altimetri | radar | C N S | 1983–89 | la rete che vede il Prizrak | A/B | 5 |
| T-64, T-72, T-80 (T-55, T-62) | carri | C N S | 1983–89 | sfondo, colonne | A/B | 6.1 |
| BMP-1/2, BTR-60/70/80, BRDM-2, MT-LB | blindati | C N S | 1983–89 | sfondo, colonne | A/B | 6.2 |
| 2S1, 2S3, 2S5, 2S7, BM-21, BM-27 | artiglieria | C N S | 1983–89 | sfondo, lampi di notte | A/B | 6.3 |
| Luna-M, Tochka, R-17, Oka, Temp | missili tattici | C | 1983–89 | sfondo, colonne notturne | B/C | 6.4 |
| Posti comando, logistica, genio (PMP) | sfondo | C | 1983–89 | colonne, ponti, bersagli NATO | A/B | 6.5–6.7 |
| Navi con SAM (Kirov, Slava, Kara, Kashin, Krivak, Sovremenny…) | marine | N S | 1983–89 | copertura e fuoco amico sul mare | B | 7 |

Conteggio: **50 righe**, che si aprono in circa **130 voci** (schede complete o righe di tabella). Priorità **A**: 37 voci (§9.1).

---

## 2. Aviazione sovietica per ruolo

L'organizzazione (armate aeree, divisioni, reggimenti, basi) sta nel dossier 05 §1. Qui solo **chi vola con quale
aereo**, in che anni e come appare.

**Grandezze d'insieme.**
- Il GSVG all'inizio del 1991: **690 aerei e 680 elicotteri**, 338 000 uomini in 24 divisioni **[A]** `[WP-GSFG]`.
  Nel 1983–89 i numeri erano un poco più alti (ritiri del 1989) **[B]**.
- La 16ª armata aerea nel 1990–91: 3 divisioni caccia (6ª gv., 16ª gv., 126ª), 2 divisioni caccia-bombardieri (105ª,
  125ª), 3 reggimenti di ricognizione (11°, 931° gv., 294°), 2 reggimenti d'assalto (357°, 368°), un reggimento misto
  (226°), una squadriglia elicotteri EW (292ª) **[A]** `[RUW-16VA]` `[16VA-RET]`.

### 2.1 Caccia e intercettori

#### MiG-21bis (Ruolo: caccia di linea in via di ritiro)

| Campo | Dato |
|---|---|
| Varianti e anni | MiG-21bis (izd. 75) dal 1972; MiG-21SMT nei reparti interni **[M]**. Nel 1983–89 esce dalla prima linea, sostituito da MiG-23ML/MLD e poi MiG-29 **[B]** |
| Nome NATO | «Fishbed-L/N» (bis) **[M]** |
| Forze e teatri | **Polonia (SGV)**: 42° gv. reggimento a Żagań con MiG-21 fino al 1988, poi Su-24M **[M]** `[WP-37VA]`; **Ungheria (YuGV)**: 5° gv. IAP (Sármellék) e 515° IAP (Tököl), sciolti nel 1990 e nel 1989 **[M]** `[WP-SGF]`; VVS dei distretti interni e del sud (Transcaucasia, Turkestan) **[B]** |
| Dimensioni | 14,5 (15,76 con la sonda) × 7,15 × 4,13 **[M]** |
| Prestazioni | ~2 175 km/h in quota (M 2,05), tangenza ~17 800 m **[M]**; autonomia corta: pattuglie di 30–40 min **[B]** |
| Armi e sensori | GSh-23L; R-60M, R-13M, R-3R (dossier 03 §4); radar RP-22 «Sapfir-21» (banda I/J, «Jay Bird») **[B]**; SPO-10 o SPO-15 **[B]**; IFF SRO-2 «Kremniy» (antenna a tre aste) **[M]** |
| Firme | RCS **M** (2–3 m²) STIMA **[B]**; IR-2/IR-4 |
| Aspetto | Metallo naturale o grigio argento; alcuni reggimenti del sud con mimetica verde-marrone e ventre azzurro **[M]** |
| Ruolo nel gioco | scorta d'area nelle missioni del 1983–86, intercettori nelle retrovie, **fuoco amico aria-aria** se il Prizrak rientra fuori corridoio |
| Priorità | **B** |
| Immagini | Commons, «Mikoyan-Gurevich MiG-21» **[M]** |

#### MiG-23MLD (Ruolo: caccia di linea del GSVG fino al 1987–89)

| Campo | Dato |
|---|---|
| Varianti e anni | MiG-23ML (izd. 23-12) dal 1976–78; **MLD** (izd. 23-18) dal 1982–83 con denti di sega alle radici alari e radar migliorato **[M]**; MiG-23P per la PVO **[M]** |
| Nome NATO | «Flogger-G» (ML), «Flogger-K» (MLD) **[M]** |
| Forze e teatri | Nucleo dei reggimenti caccia della 16ª armata fino all'arrivo dei MiG-29 (1986–89) **[B]**; Polonia: 871° IAP (Kołobrzeg) con MiG-23MLD **[M]** `[WP-37VA]`; Ungheria: 14° gv. IAP con MiG-23ML dal 1979 **[M]** `[WP-SGF]`; reggimenti del Baltico, della Transcaucasia e del Turkestan (Afghanistan dal 1984) **[M]** |
| Dimensioni | 16,70 × 7,78 / 13,97 × 4,82 **[M]** |
| Prestazioni | ~2 500 km/h in quota (M 2,35), tangenza ~18 500 m **[M]**; manovra limitata ad ali aperte |
| Armi e sensori | GSh-23L; R-24R/T, R-60M; radar Sapfir-23MLA-II (banda J, «High Lark») e IRST TP-23M **[M]** (vedi dossier 02 §3.3); SPO-15; IFF SRO-2 o Parol' **[B]** |
| Firme | RCS **L** (5–8 m²) STIMA **[B]**; IR-4 in postbruciatore |
| Aspetto | In Europa per lo più grigio chiaro uniforme o due grigi; alcuni MLD con mimetica verde-marrone sopra e azzurro sotto **[B]**; numeri di bordo a due cifre sul muso, rossi o blu bordati di bianco **[M]** |
| Ruolo nel gioco | scorta a media quota, pattuglia di copertura sul corridoio d'ingresso; aereo dei reggimenti della Guardia (stemma «Гвардия» sul muso) |
| Priorità | **A** |
| Immagini | Commons, «Mikoyan-Gurevich MiG-23»; Bundesarchiv Bild 183 (aerei sovietici in RDT) **[M]** |

#### MiG-29 (9.12) (Ruolo: il caccia di scorta del Prizrak dal 1986)

| Campo | Dato |
|---|---|
| Varianti e anni | 9.12 nei reparti dal 1983 (Kubinka) **[M]**; 9.13 («gobbo», più carburante e disturbatore) dal 1986–87 **[M]** |
| Nome NATO | «Fulcrum-A» (9.12), «Fulcrum-C» (9.13) **[A]** |
| Forze e teatri | 16ª armata: le tre divisioni caccia passano al MiG-29 tra il 1986 e il 1989 (date per reggimento non trovate; il 33° IAP di Wittstock risulta con MiG-29 nel 1987) **[B]** `[16VA-RET]`; 19° gv. reggimento di Lärz convertito a caccia con MiG-29 **[M]** `[16VA-RET]`; **Ungheria: 14° gv. IAP (Kiskunlacháza) dal 1986, 34 MiG-29 e 9 MiG-23 nel 1991** **[M]** `[WP-SGF]`; Baltico, Bielorussia, Ucraina, Transcaucasia **[B]** |
| Dimensioni | 17,32 × 11,36 × 4,73 **[A]** |
| Prestazioni | ~2 450 km/h in quota (M 2,25), tangenza ~18 000 m; raggio corto **[M]**; dettagli in dossier 09 |
| Armi e sensori | GSh-30-1; R-27R, R-73, R-60M; radar N019 (banda I/J) e IRST KOLS (dossier 02 §3.4, §2); SPO-15; IFF Parol' **[M]** `[AW-MIG29]` (dossier 02 §6.2); datalink «Biryuza» con terra e A-50 |
| Firme | RCS **M** 3–5 m² **[B]** (dossier 01 §7.10); IR-3/IR-4; fumo visibile dei motori RD-33 ai regimi intermedi **[M]** |
| Aspetto | Due toni: grigio-azzurro chiaro con macchie grigio-verde scuro sopra, grigio-azzurro chiaro sotto; radome bianco o grigio chiaro; pannelli dielettrici verde scuro **[M]** `[HTK-M29]`; numeri a due cifre bordati di bianco **[M]** |
| Ruolo nel gioco | scorta vicina del Prizrak e delle ondate; spazzata contro F-15 e F-16; rischio di fuoco amico **aria-aria** se l'IFF tace e il controllore non sa del Prizrak |
| Priorità | **A** |
| Immagini | Commons, «Mikoyan MiG-29»; foto DoD dei MiG-29 dopo il 1990 (PD; stesso aereo, insegne diverse) **[M]** |

#### Su-27 (Ruolo: scorta a lungo raggio, barriera nord)

| Campo | Dato |
|---|---|
| Varianti e anni | Su-27 (T-10S) nei reparti dal 1985 (designazione formale solo nel 1990) **[M]**; Su-27UB biposto dal 1986 **[M]**; Su-27P per la PVO **[M]** |
| Nome NATO | «Flanker-B» **[A]** |
| Forze e teatri | **941° IAP PVO a Kilp-Yavr (Kola) dal 1987** **[A]** (dossier 05 §1.5, §6.2); reggimenti PVO di Leningrado e del Baltico **[B]**; Ucraina (831° IAP, Myrhorod) **[B]**. In Polonia (SGV) i Su-27 arrivano solo nel **1990** (159° gv. IAP Kłuczewo, 582° IAP Chojna): **fuori finestra** **[M]** `[WP-37VA]` |
| Dimensioni | 21,94 × 14,70 × 5,93 **[A]** |
| Prestazioni | ~2 500 km/h in quota (M 2,35), tangenza ~18 500 m, autonomia ~3 500 km **[M]** |
| Armi e sensori | GSh-30-1; R-27R/T/ER/ET, R-73; radar N001 (banda I/J), OEPS-27 (dossier 02 §3.5); SPO-15; IFF Parol'; «Spektr» con «Lazur'» e «Biryuza» (dossier 02 §6.3) |
| Firme | RCS **L** 10–15 m² **[B]** (dossier 01); IR-3/IR-4 |
| Aspetto | Tre toni di grigio-azzurro sopra (chiaro, medio, grigio-blu), grigio-azzurro chiaro sotto; radome grigio scuro; numeri a due cifre blu o rossi bordati di bianco **[M]** |
| Ruolo nel gioco | scorta delle ondate lontane (Norvegia, Baltico); barriera PVO al rientro sul Kola: il pericolo amico più forte del nord |
| Priorità | **A** (teatro nord), B altrove |
| Immagini | Commons, «Sukhoi Su-27»; foto della Marina norvegese e della RAF delle intercettazioni sul Barents (licenza da verificare) **[B]** |

#### Intercettori della PVO (Ruolo: la barriera che il Prizrak attraversa al rientro)

| Voce | Varianti, anni, NATO | Dove e quanti | Dimensioni | Prestazioni | Armi e sensori | Firme | Aspetto | Pr. |
|---|---|---|---|---|---|---|---|---|
| **MiG-25PD/PDS** | PD dal 1978, PDS (conversione dei P) dal 1979 **[M]**; «Foxbat-E» | PVO di Leningrado, Kola, Baku, Turkestan **[B]**; un reggimento a Finow (RDT) nei primi anni '80 secondo alcune fonti **[B]** | 19,75 × 14,01 × 6,10 **[M]** | ~3 000 km/h (M 2,83), tangenza ~20 000 m **[M]** | R-40RD/TD, R-60; radar «Sapfir-25» (banda I/J) **[M]**; IRST | RCS **XL** STIMA **[B]**; IR-4 enorme in salita | metallo grigio acciaio, radome grigio **[M]** | B |
| **MiG-31** | dal 1981 **[A]**; «Foxhound-A» | 174° gv. IAP Monchegorsk e reggimenti del nord **[B]**; gruppi di 4 con scambio di dati coprono un fronte di centinaia di km **[M]** | 22,69 × 13,46 × 6,15 **[A]** | ~3 000 km/h, crociera supersonica lunga **[M]** | R-33, R-40T, R-60M; radar «Zaslon» a scansione elettronica (banda I) **[A]** | RCS **XL** **[B]**; IR-4 | grigio chiaro, radome grigio scuro **[M]** | B |
| **Su-15TM** | TM dal 1971 **[M]**; «Flagon-F» | reggimenti PVO dei distretti di confine fino al 1990–91 (anche sul Baltico e in Transcaucasia) **[B]** | 22,03 × 9,43 × 4,84 **[M]** | M 2,1 **[M]** | R-98M, R-60; radar «Taifun-M» **[M]** | RCS **L** **[B]** | metallo naturale **[M]** | B |
| **Tu-128** | fino al 1990; «Fiddler» | 10ª armata PVO (Arcangelo, nord) **[M]** | 30,06 × 17,53 × 7,15 **[M]** | ~1 900 km/h **[M]** | R-4R/T; radar «Smerch-A» **[M]** | RCS **XL** **[B]** | metallo naturale **[M]** | C |

**Nota per il gioco.** Gli intercettori PVO lavorano con la guida da terra e con il Parol'. Un bersaglio senza
risposta IFF nel loro settore è «nemico» per definizione **[M]** (dossier 02 §6.2). È il caso del Prizrak che rientra
con il transponder spento o guasto.

### 2.2 Attacco

#### Su-24 / Su-24M (Ruolo: il «fratello maggiore» del Prizrak, ondata notturna)

| Campo | Dato |
|---|---|
| Varianti e anni | Su-24 dal 1975, serie successive con Parol' dalle serie 21–22 (dossier 02 §6.2); **Su-24M** dal 1983 con Kaira-24 e sonda di rifornimento **[M]** |
| Nome NATO | «Fencer-B/C» (Su-24), «Fencer-D» (Su-24M) **[A]** |
| Forze e teatri | **RDT**: 116° gv. BAP (Brand) e 497° BAP (Großenhain), ritirati nel 1989 **[A]** (dossier 05 §1.4); **Polonia (SGV)**: la 149ª divisione (Szprotawa) diventa da bombardamento nel 1982 ma riceve i Su-24/24M solo nel **1988** (3° reggimento Krzywa, 89° Szprotawa, 42° gv. Żagań) **[M]** `[WP-37VA]`; **Ungheria (YuGV)**: 727° gv. BAP (Debrecen), tipo non confermato **[B]** `[WP-SGF]`; **24ª armata del Comando supremo** in Ucraina (32ª e 56ª divisione) **[M]**; Transcaucasia (143° BAP, Kopitnari) **[B]**; Leningrado: 67° e 722° BAP nel 1990 **[A]** (dossier 05 §1.5). Reggimento: 30–36 aerei **[B]** |
| Dimensioni | 22,67 (24,59 con sonda, M) × 10,37 / 17,64 × 6,19 **[A]** |
| Prestazioni | ~1 315 km/h al livello del mare, ~1 700 km/h in quota **[M]**; volo automatico a bassa quota con il SAU-6 (dossier 05 §3.5) |
| Armi e sensori | dossier 03 (Kh-25ML, Kh-29, Kh-58, KAB-500/1500, bombe) e 02 (Orion-A, Relyef, Kaira-24); GSh-6-23; SPO-15 |
| Firme | RCS **L** 5–15 m² (non trovata; stima del dossier 01) **[B]**; IR-3/IR-4; radar d'attacco e TFR **emettono**: lo vedono gli RWR NATO |
| Aspetto | La maggioranza: grigio chiaro sopra e bianco sotto, radome bianco o grigio chiaro **[M]**; alcuni Su-24M con mimetica sabbia, verde e marrone e ventre azzurro chiaro **[B]**; numeri a due cifre rossi o blu bordati di bianco sulla presa d'aria **[M]** |
| Ruolo nel gioco | ondata d'urto in coppie e sezioni; compagno di missione; esempio visibile di ciò che il Prizrak **non** è (rumoroso, emittente, grande) |
| Priorità | **A** |
| Immagini | Commons, «Sukhoi Su-24»; tavole di *Soviet Military Power* (PD) **[M]** |

#### Su-17M3 / Su-17M4 (Ruolo: caccia-bombardiere dell'ondata e della soppressione)

| Campo | Dato |
|---|---|
| Varianti e anni | Su-17M3 dal 1976; **Su-17M4** dal 1980 (Kh-58, Klen-PS) **[M]**; Su-17M3R/M4R da ricognizione con contenitore KKR-1 (§2.4) |
| Nome NATO | «Fitter-H» (M3), «Fitter-K» (M4) **[A]** |
| Forze e teatri | RDT: 20° gv. APIB (Groß Dölln) e 730° APIB (Neuruppin) **[M]/[B] tipo** (dossier 05 §1.4); 730° con Su-17M3 al ritiro nel 1991 **[M]** `[16VA-RET]`; Polonia: 18°/89° reggimento (Szprotawa) con Su-17 dal 1980 al 1988 **[M]** `[WP-37VA]`; Ungheria: 328° gv. ORAP con 15 Su-17 nel 1991 **[M]** `[WP-SGF]`; Baltico: 886° ORAP con 14 Su-17M4 **[A]** (dossier 05); Transcaucasia e Turkestan **[B]** |
| Dimensioni | 19,03 × 10,03 / 13,68 × 5,12 **[M]** |
| Prestazioni | ~1 400 km/h al livello del mare, ~1 850 km/h in quota **[M]** |
| Armi e sensori | NR-30 ×2; Kh-25ML/MP, Kh-29L, Kh-58 (M4), bombe e razzi (dossier 03); telemetro laser Klen-PS (dossier 02 §1.3); SPO-15; IFF SRO-2 o Parol' **[B]** |
| Firme | RCS **L** STIMA **[B]**; IR-2/IR-4 (un solo AL-21F-3) |
| Aspetto | Mimetica a 3–4 toni (sabbia, verde chiaro, verde scuro, marrone) sopra, azzurro chiaro sotto **[M]** `[AMIG-CW2]`; numeri a due cifre; contenitori e serbatoi spesso grigi |
| Ruolo nel gioco | ondata di soppressione dei corridoi (Kh-58, Kh-25MP) davanti al Prizrak; perdite amiche visibili nella prima ora |
| Priorità | **A** |
| Immagini | Commons, «Sukhoi Su-17» **[M]** |

#### MiG-27 (Ruolo: caccia-bombardiere di massa)

| Campo | Dato |
|---|---|
| Varianti e anni | MiG-27 (1975), MiG-27D (MiG-27 aggiornati), **MiG-27K** (Kaira-23, laser) e **MiG-27M** dalla fine degli anni '70–inizio '80 **[M]** |
| Nome NATO | «Flogger-D» (MiG-27), «Flogger-J» (D, M, K) **[A]** |
| Forze e teatri | RDT: 559° APIB (Finsterwalde, dal 1980) **[A]**, 19° gv. APIB (Lärz) **[M]**, 296° e 911° APIB dal luglio 1989 **[M]** (dossier 05 §1.4); Polonia: 3° reggimento (Krzywa) 1980–88 **[M]** `[WP-37VA]`; Ungheria: 1° gv. APIB (Kunmadaras), MiG-27 e MiG-23 nel 1991 **[M]** `[WP-SGF]`; **Baltico: 39ª divisione con 53° gv., 372° e 899° APIB, tutti MiG-27** (35–49 per reggimento al 1/1/1991) **[A]** (dossier 05 §1.5) |
| Dimensioni | 17,08 × 7,78 / 13,97 × 5,00 **[M]** |
| Prestazioni | ~1 350 km/h al livello del mare, M 1,7 in quota **[M]** |
| Armi e sensori | GSh-6-30 (cannone a 6 canne molto vibrante); Kh-29L/T (K), Kh-25ML, bombe (dossier 03); Kaira-23 (K) (dossier 02 §1.2); SPO-15 |
| Firme | RCS **L** STIMA **[B]**; IR-2/IR-4 |
| Aspetto | Mimetica sabbia, verde, verde scuro e marrone sopra, azzurro chiaro sotto **[M]**; muso «ad anatra» inclinato, inconfondibile |
| Ruolo nel gioco | grosso delle ondate tattiche; la massa che riempie gli schermi NATO e distrae i caccia (dossier 05 §8.2) |
| Priorità | **A** |
| Immagini | Commons, «Mikoyan MiG-27» **[M]** |

#### Su-25 (Ruolo: appoggio vicino, il fronte visto dall'alto)

| Campo | Dato |
|---|---|
| Varianti e anni | Su-25 dal 1981 (Afghanistan dal 1981) **[M]**; Su-25UB biposto dal 1985 **[M]** |
| Nome NATO | «Frogfoot-A» **[A]** |
| Forze e teatri | RDT: 357° (Brandis) e 368° (Tutow, poi Demmin) OShAP **[M]** (dossier 05 §1.4; `[16VA-RET]`); Transcaucasia: 80° OShAP (Sitalchay) **[M]**; Afghanistan e Turkestan **[A]** |
| Dimensioni | 15,53 × 14,36 × 4,80 **[A]** |
| Prestazioni | ~950–975 km/h **[M]**; manovra stretta a bassa quota; blindatura in titanio intorno al pilota **[A]** |
| Armi e sensori | GSh-30-2; razzi S-8, S-13, S-24, S-25; bombe; Kh-25ML, Kh-29L; R-60 per autodifesa; Klen-PS (dossier 02, 03) |
| Firme | RCS **M–L** STIMA **[B]**; IR-2 basso (R-95Sh senza postbruciatore), ma bengala a raffica sopra il fronte |
| Aspetto | Mimetica sabbia (o ocra), verde chiaro, verde scuro, marrone sopra, azzurro chiaro sotto **[M]**; numeri a due cifre rossi o bianchi |
| Ruolo nel gioco | sfondo del fronte (coppie basse sopra le colonne); vittime e autori di fuoco amico a bassa quota (Shilka e spalleggiabili amici) |
| Priorità | **A** |
| Immagini | Commons, «Sukhoi Su-25» **[M]** |

### 2.3 Bombardieri

| Voce | Varianti, anni, NATO | Dove e quanti | Dimensioni | Prestazioni | Armi e sensori | Firme | Aspetto | Ruolo | Pr. |
|---|---|---|---|---|---|---|---|---|---|
| **Tu-16** | Tu-16K-10-26, K-26 (missili K-10S e KSR-5), Tu-16P «Buket» (disturbo), Tu-16 «Yolka» (chaff), Tu-16R; «Badger» **[M]** | aviazione navale (flotte del Nord, del Baltico e del Mar Nero) e aviazione a lungo raggio **[M]** | 34,80 × 33,00 × 10,36 **[A]** | ~1 000 km/h, raggio ~2 000 km **[M]** | KSR-5 (AS-6), K-10S; cannoni AM-23 in torretta; radar «Rubin-1» **[M]** | RCS **XL** **[B]**; IR-3 | metallo naturale, radome scuri, stelle rosse **[M]** | ondata antinave, disturbo a distanza | B |
| **Tu-22** | Tu-22K (Kh-22), Tu-22P/PD (disturbo), Tu-22R/RD (ricognizione); «Blinder» **[M]** | aviazione a lungo raggio (Bielorussia, Ucraina), aviazione navale del Baltico (ricognizione) **[B]** | 41,60 × 23,17 × 10,13 **[M]** | M 1,4–1,5 **[M]** | Kh-22 (AS-4); radar PN; Tu-22P con stazioni di disturbo **[M]** | RCS **XL** **[B]**; IR-4 | metallo naturale **[M]** | ondata lontana, disturbo | B |
| **Tu-22M2/M3** | M2 dal 1976, **M3** nei reparti dal 1983 **[M]**; «Backfire-B/C» | aviazione a lungo raggio (es. Poltava) e aviazione navale (Nord, Baltico, Mar Nero) **[B]** | 42,46 × 23,30 / 34,28 × 11,05 (M3) **[A]** | ~2 000 km/h in quota, ~1 000 km/h a bassa quota **[M]** | Kh-22, Kh-15 (M3), bombe; radar PNA (M3) **[M]**; GSh-23 in coda | RCS **XL** **[B]**; IR-4 | grigio chiaro sopra, bianco sotto; radome bianco **[M]** | ondata lontana su basi e navi NATO (Danimarca, Norvegia, Turchia) | B |

### 2.4 Ricognizione

| Voce | Varianti, anni, NATO | Dove | Dimensioni | Sensori | Aspetto | Ruolo | Pr. |
|---|---|---|---|---|---|---|---|
| **Su-24MR** | dal 1985 **[M]**; «Fencer-E» | 11° ORAP Welzow (RDT) a fine decennio **[M]** `[16VA-RET]`; Baltico (886° ORAP, 12 Su-24) **[A]** (dossier 05) | come il Su-24M senza cannone | SLAR «Shtik», IR «Zima», TV, contenitori «Efir» (radiazioni) e «Tangazh» (ELINT) **[M]** | come il Su-24 **[M]** | ricognizione prima e dopo il colpo; controlla i danni del Prizrak | B |
| **MiG-25RB** (RBT, RBV, RBK, RBSh, RBF) | dal 1970, versioni ELINT e SLAR fino agli anni '80 **[M]**; «Foxbat-B/D» | 931° gv. ORAP Werneuchen (RDT) **[M]** `[16VA-RET]`; 11° ORAP Welzow (MiG-25 fino al 1992) **[M]** `[16VA-RET]`; Polonia: 164° gv. ORAP (Brzeg) con MiG-25 e Su-24 **[M]** `[WP-37VA]` | 21,55 × 13,42 × 6,50 **[B]** | fotocamere, SLAR «Sablya» (RBSh), ELINT «Kub» e «Tangazh» **[M]** | metallo grigio acciaio **[M]** | sorvolo veloce e alto: il contrario del Prizrak | B |
| **Su-17M3R / M4R** | M4R dai primi anni '80 **[M]**; «Fitter-H/K» | 294° ORAP Allstedt **[M]/[B]**; 886° ORAP Baltico **[A]** | come Su-17M4 | contenitore KKR-1 (foto, IR, ELINT) **[M]** | come Su-17 | ricognizione tattica a bassa quota | B |
| **Yak-28R** | anni '60; ritirato a metà anni '80 **[B]**; «Brewer-D» | reggimenti di ricognizione dell'ovest **[B]** | 21,6 × 12,5 × 3,95 **[M]** | fotocamere, SLAR **[B]** | metallo naturale **[M]** | sfondo nei primi anni | C |
| **MiG-21R** | anni '60–'80; «Fishbed-H» | Polonia: 215ª squadriglia (Brzeg) fino al **1981**, quindi fuori finestra **[M]** `[WP-37VA]` | come MiG-21 | contenitore «D» o «R» **[M]** | come MiG-21 | solo per il 1983 nei reparti interni | C |

### 2.5 Supporto: radar aviotrasportato, trasporto, rifornimento

#### A-50 (Ruolo: l'occhio amico, la guida delle scorte)

| Campo | Dato |
|---|---|
| Varianti e anni | Prove a Akhtubinsk 1980–85 **[M]**; nei reparti dal 1984–85 **[M]** `[WP-A50]` |
| Nome NATO | «Mainstay» **[A]** |
| Forze e teatri | **67ª squadriglia autonoma di scoperta radar a lungo raggio (ДРЛО) a Šiauliai (Lituania)**, poi 144° reggimento **[M]** `[WP-A50]`; orbite sul Baltico e sulla Polonia per il teatro centrale **[B]**; numero totale a fine decennio: una decina **[B]** |
| Dimensioni | 46,59 × 50,50 × 14,76 (cellula Il-76MD; disco radar ~10 m) **[M]** |
| Prestazioni | ~800 km/h, pattuglia di ~4 h a 1 000 km dalla base senza rifornimento **[M]** |
| Armi e sensori | radar «Shmel'» in banda centimetrica (decimetrica secondo alcune fonti: da verificare) **[B]**; scoperta di un caccia a bassa quota a ~200–230 km **[M]**; guida dei caccia via datalink (dossier 02 §6.3) |
| Firme | RCS **XXL**; IR-3 (quattro D-30KP) |
| Aspetto | grigio chiaro e bianco con dorso bianco, disco del radar bianco e grigio; insegne VVS; spesso senza scritte Aeroflot **[B]** |
| Ruolo nel gioco | il controllore aereo amico: chiama le scorte, segnala i caccia NATO, **non vede bene il Prizrak** (proprio come gli E-3: dossier 06 §8); obiettivo prioritario per gli F-15 |
| Priorità | **A** (teatro centrale e nord dal 1985) |
| Immagini | Commons, «Beriev A-50» **[M]** |

| Voce | Varianti, anni, NATO | Dove | Dimensioni | Note e sensori | Aspetto | Ruolo | Pr. |
|---|---|---|---|---|---|---|---|
| **Tu-126** | fino al 1984 secondo Wikipedia, fino al 1990 secondo altre fonti **[B]** `[WP-TU126]`; «Moss» | 67ª squadriglia, Šiauliai **[M]** | 55,2 × 51,2 × 16,05 **[M]** | radar «Liana» in banda UHF **[M]**; vede male sopra la terra **[M]** | metallo naturale, disco grigio | sfondo 1983–84 | C |
| **Il-76MD** | MD dal 1981 **[M]**; «Candid-B» | divisioni di trasporto militare (VTA) nella parte europea **[M]** | 46,59 × 50,50 × 14,76 **[A]** | torretta di coda con due GSh-23 **[M]** | grigio-azzurro e bianco con scritta **АЭРОФЛОТ** e immatricolazione civile CCCP-7xxxx **[A]** | traffico, aviosbarchi, rischieramenti | B |
| **An-12BK** | anni '60–'80; «Cub» | VTA, reggimenti misti dei distretti **[M]** | 33,10 × 38,00 × 10,53 **[A]** | torretta di coda con due cannoni da 23 mm **[M]** | grigio o metallo, spesso con scritte Aeroflot **[M]** | traffico, collegamento | B |
| **An-26** | dal 1969; «Curl» | reggimenti e squadriglie miste (226° OSAP Sperenberg; 245ª squadriglia mista di Legnica con An-12, An-26, Mi-8) **[M]** `[WP-37VA]` | 23,80 × 29,20 × 8,58 **[A]** | trasporto leggero; varianti ELINT e di disturbo **[B]** | grigio e bianco, spesso civile | traffico e collegamento | B |
| **Il-78** | consegnato dal 1984, in servizio dal 1987 **[M]** `[WP-IL78]`; 409° reggimento rifornitori **[M]** `[GS-IL78]`; «Midas» | aviazione a lungo raggio | come Il-76 | rifornisce bombardieri e (in prova) A-50 **[B]**; i tattici usano i contenitori UPAZ tra Su-24M **[M]** | grigio e bianco | quasi assente nel teatro del fronte | C |

**Per il gioco.** Gli aerei della VTA portano le scritte dell'Aeroflot e immatricolazioni civili **[A]**. Per la NATO
sono ambigui; per l'IA amica sono traffico «pianificato» da non ingaggiare. Per il Prizrak sono i compagni di cielo
più grossi e più lenti, e un rischio di collisione nei corridoi di rientro.

### 2.6 Guerra elettronica

I dati tecnici dei disturbatori (stazioni, bande, potenze, efficacia) stanno nel **dossier 06 §6**. Qui solo chi vola,
dove e come appare.

| Voce | Varianti, anni, NATO | Dove | Dimensioni | Aspetto | Ruolo nel gioco | Pr. |
|---|---|---|---|---|---|---|
| **Yak-28PP** | 84 costruiti 1969–71, ritirati nel 1993 **[M]** `[AC-YAK28PP]`; «Brewer-E» | **Polonia: 215ª squadriglia (Brzeg) con Yak-28PP dal 1981, dall'agosto 1984 151° reggimento autonomo di guerra elettronica (ОАП РЭБ)** fino al 1993 **[M]** `[WP-37VA]`; stima del 1981: ~20 nell'aviazione del fronte **[M]** (dossier 05 §2.5) | 21,6 × 12,5 × 3,95 **[M]** | metallo naturale, antenne e carenature scure sotto la fusoliera **[M]** | **disturbo di scorta** delle ondate. Disturbava **anche i radar della PVO amica** e i cercatori dei Su-24 scortati **[M]** `[AC-YAK28PP]` | **A** |
| **Su-24MP** | pochi esemplari (circa una dozzina), metà anni '80 **[B]**; «Fencer-F» | reparti EW dell'ovest (Ucraina, RDT) **[B]** | come Su-24M | come Su-24; antenne a lama in più **[B]** | disturbo di scorta (complesso «Landysh», dossier 02 §4.2) | B |
| **Tu-16P / Tu-16 «Yolka»** | anni '60–'80 **[M]** | aviazione navale e a lungo raggio **[M]** | come Tu-16 | come Tu-16 | disturbo a distanza, corridoi di chaff | B |
| **Tu-22P/PD** | anni '60–'80 **[M]** | aviazione a lungo raggio **[B]** | come Tu-22 | come Tu-22 | disturbo per le ondate di Tu-22M | C |
| **An-12PP** | anni '70–'80 **[B]** | reparti EW dei distretti **[B]** | come An-12 | come An-12, carenature in più **[B]** | disturbo a distanza, chaff dalla coda | B |
| **Mi-8PPA** («Hip-K») | primi anni '80 (un membro d'equipaggio ricorda un volo nel 1978) **[M]** `[16VA-MI8]` | **292ª OVE REB** (Allstedt dal 1981, Cochstedt dal maggio 1985): ~7 Mi-8PPA dopo il 1989; 2–4 per squadriglia elicotteri d'armata nel 1991 **[M]** `[16VA-MI8]`; squadriglie EW dei distretti: 227ª (Alakurtti), 285ª (Jelgava), 286ª (Dirbi) **[A]** (dossier 05); Ungheria: 294ª OVE REB (Debrecen) **[M]** `[WP-SGF]` | come Mi-8T | carenature rettangolari ai lati, antenne a dipoli incrociati «a ventaglio» al posto dell'ultimo oblò **[M]** `[16VA-MI8]` | **disturbo dei radar di scoperta** a 50–70 km dall'area, fino a 3 000 m **[M]**. Riduce la portata radio con il gruppo protetto a ~5 km **[M]** `[16VA-MI8]` | **A** |
| **Mi-8SMV** («Hip-J») | dal 1971 **[M]** `[16VA-MI8]` | 292ª OVE REB, ~8 dopo il 1989 **[M]** | come Mi-8T | due scatole rettangolari per lato **[M]** | disturbo dei radar di guida SAM (HAWK) | B |
| **Mi-8MTPI** | anni '80 **[B]** | 292ª OVE REB **[B]** | come Mi-8MT | antenna «a boomerang» **[M]** `[16VA-MI8]` | disturbo e ELINT | C |

**Sorpresa utile.** Il disturbo amico è un **fuoco amico elettronico**. Lo Yak-28PP accecava anche i radar della PVO
e i cercatori dei Su-24 che proteggeva **[M]**. Il Mi-8PPA abbassava la portata radio con il gruppo a ~5 km, e nelle
esercitazioni in RDT usava frequenze radio insolite **[M]** `[16VA-MI8]`. Nel gioco: quando i disturbatori amici
accendono, il KP sente peggio il Prizrak, il radar amico vede peggio, l'IFF interrogato da terra può non arrivare.

### 2.7 Elicotteri

#### Mi-24V / Mi-24P (Ruolo: il fronte basso, vittima e autore di fuoco amico)

| Campo | Dato |
|---|---|
| Varianti e anni | Mi-24D (1973), **Mi-24V** (1976, missili Shturm-V), **Mi-24P** (1981, cannone GSh-30K) **[M]**; Mi-24RKhR, Mi-24K da ricognizione **[M]** |
| Nome NATO | «Hind-D» (D), «Hind-E» (V), «Hind-F» (P) **[A]** |
| Forze e teatri | Un reggimento elicotteri per armata nel GSVG (5) più il 239° gv. reggimento del gruppo e i reggimenti d'assalto **[A]** `[RUW-16VA]` `[16VA-RET]`; ~40 Mi-24 e ~20 Mi-8 per reggimento **[B]**; Cecoslovacchia: 238° e 490° reggimento elicotteri **[M]** `[WP-CGF]`; Ungheria: 396° gv. reggimento (Kalocsa) e quattro reparti autonomi **[M]** `[WP-SGF]`; Afghanistan e sud **[A]** |
| Dimensioni | fusoliera 17,51; rotore 17,30; altezza 6,50 **[M]** |
| Prestazioni | ~320–335 km/h **[M]** |
| Armi e sensori | 9K113 «Shturm-V» (9M114), mitragliatrice Yak-B 12,7 mm (V) o GSh-30K (P), razzi S-8, bombe **[M]**; IFF; SPO-10 o nessun avvisatore **[B]** |
| Firme | RCS **L** (rotore) **[B]**; IR-1/IR-2: con i soppressori EVU (Afghanistan) IR-1 **[M]** |
| Aspetto | Due toni (sabbia e verde, o marrone e verde) sopra, azzurro chiaro sotto; numeri di bordo gialli, rossi o bianchi a due cifre **[M]** |
| Ruolo nel gioco | sfondo del fronte (coppie e quattro a quota d'albero), attraversano il corridoio basso del Prizrak; rischio di collisione e di fuoco amico in entrambe le direzioni |
| Priorità | **A** |
| Immagini | Commons, «Mil Mi-24»; foto DoD dei Mi-24 valutati negli USA dopo il 1990 (PD) **[M]** |

#### Mi-8T / Mi-8MT (Ruolo: traffico, soccorso, posto comando volante)

| Campo | Dato |
|---|---|
| Varianti e anni | Mi-8T (1967), **Mi-8MT** (1977; «Mi-17» è il nome d'esportazione), Mi-8MTV (fine anni '80) **[M]**; posti comando Mi-8VKP e Mi-9 **[B]** |
| Nome NATO | «Hip-C» (T), «Hip-H» (MT) **[A]** |
| Forze e teatri | Ovunque: reggimenti d'armata, squadriglie di collegamento, ricerca e soccorso **[A]**; in Ungheria 10 Mi-8 nella sola 201ª squadriglia mista nel 1991 **[M]** `[WP-SGF]` |
| Dimensioni | fusoliera 18,17 (MT 18,42); rotore 21,29; altezza 4,76–5,65 **[M]** |
| Prestazioni | ~250 km/h **[M]** |
| Armi e sensori | razzi S-5/S-8, UPK-23, mitragliatrici; nessun radar **[M]** |
| Firme | RCS **L–XL** **[B]**; IR-1/IR-2 |
| Aspetto | verde e marrone o sabbia e verde sopra, azzurro sotto; alcuni in grigio o con scritte Aeroflot **[M]** |
| Ruolo nel gioco | traffico basso, elicottero di ricerca e soccorso per l'equipaggio abbattuto, **e un precedente reale di confusione IFF** (il Cessna di Rust scambiato per un elicottero del soccorso: §8.4) |
| Priorità | **A** |
| Immagini | Commons, «Mil Mi-8»; Bundesarchiv **[M]** |

| Voce | Varianti, anni, NATO | Dove | Dimensioni | Ruolo | Pr. |
|---|---|---|---|---|---|
| **Mi-26** | dal 1983 **[M]**; «Halo» | reggimenti da trasporto pesante **[B]** | fusoliera 33,73 (40,03 totale); rotore 32,0; h 8,15 **[M]** | sfondo, trasporto di mezzi | C |
| **Mi-6** e posti comando **Mi-6VKP / Mi-22** | anni '60–'80 **[M]**; «Hook» | reggimenti d'armata **[B]** | fusoliera 33,18; rotore 35,0; h 9,86 **[M]** | sfondo; posto comando volante (antenne vistose) | C |
| **Mi-2** | anni '60–'80, prodotto in Polonia **[A]**; «Hoplite» | collegamento (es. 298ª squadriglia, Hassleben) **[M]** `[16VA-RET]` | fusoliera 11,4; rotore 14,5 **[M]** | sfondo | C |
| **Ka-25 / Ka-27** | Ka-25 (anni '60–'80); **Ka-27PL** dal 1982 **[M]**; «Hormone», «Helix» | navi e basi delle tre flotte **[A]** | Ka-27: fusoliera 11,30; rotori coassiali 15,90; h 5,40 **[M]** | marina, ricerca antisom, soccorso | B |
| **Mi-14PL / BT** | anni '70–'80; «Haze» | basi dell'aviazione navale delle tre flotte **[M]** | fusoliera 18,38; rotore 21,29 **[M]** | marina | C |

---

## 3. I gruppi di forze sovietici all'estero

Il GSVG e la 16ª armata stanno nel dossier 05 §1.4. Qui gli altri tre gruppi, che il teatro centrale tocca da est e da
sud-est. Il giocatore li vede come basi di partenza, ondate che arrivano da dietro e colonne in marcia.

### 3.1 Gruppo settentrionale (SGV, Северная группа войск), Polonia

- **Comando**: Legnica **[A]** `[WP-37VA]`. Forze di terra piccole (due divisioni) **[B]**; il peso è aereo.
- **4ª armata aerea** (dal 1968; «4ª armata del Comando supremo» dall'agosto 1980), ritirata da Legnica nell'ottobre
  1992 **[M]** `[WP-37VA]`.

| Reparto | Base | Aerei e anni | Conf. |
|---|---|---|---|
| 149ª divisione (caccia-bombardieri, da bombardamento dal luglio 1982) | Szprotawa | — | [M] `[WP-37VA]` |
| 3° reggimento | Krzywa | MiG-27 1980–88; Su-24M 1988–92 | [M] `[WP-37VA]` |
| 18° reggimento, dal 1981 89° | Szprotawa | Su-17 1980–88; Su-24 1988–93 | [M] `[WP-37VA]` |
| 42° gv. reggimento | Żagań | MiG-21 1980–88; Su-24M 1988–92 | [M] `[WP-37VA]` |
| 239ª divisione caccia | Kłuczewo | — | [M] `[WP-37VA]` |
| 159° gv. IAP | Kłuczewo | Su-27 dal 1990 (tipo precedente non trovato) | [M] `[WP-37VA]` |
| 582° IAP | Chojna | Su-27 dal 1990 (tipo precedente non trovato) | [M] `[WP-37VA]` |
| 871° IAP | Kołobrzeg | MiG-23MLD (citato per il 1990–92) | [M] `[WP-37VA]` |
| 164° gv. ORAP | Brzeg | Il-28R fino al 1989; MiG-25 e Su-24 | [M] `[WP-37VA]` |
| 215ª squadriglia, dall'agosto 1984 **151° reggimento di guerra elettronica** | Brzeg | MiG-21R fino al 1981; **Yak-28PP 1981–93**; MiG-25BM dal 1989 | [M] `[WP-37VA]` |
| 245ª squadriglia mista | Legnica | Mi-4 fino al 1989, An-12, An-26, Mi-8 | [M] `[WP-37VA]` |

**Lettura per il gioco.** Prima del 1988 la Polonia ospita soprattutto MiG-27, Su-17 e MiG-21; dal 1988 una divisione
intera di Su-24 **[M]**. Il 151° reggimento di Brzeg è il reparto di disturbo più vicino al fronte centrale: Yak-28PP
dal 1981, con i MiG-25BM antiradar dal 1989 **[M]**. Le date dei caccia prima del 1990 mancano (§10).

### 3.2 Gruppo centrale (TsGV, Центральная группа войск), Cecoslovacchia

- **Comando**: Milovice; 28° corpo d'armata a Olomouc **[M]** `[WP-CGF]`. Forza: circa 85 000 uomini (data non
  precisata) **[M]** `[WP-CGF]`.
- **Divisioni**: 15ª gv. carri (Milovice), 31ª carri (Bruntál), 18ª gv. motorizzata (Mladá Boleslav), 48ª motorizzata
  (Vysoké Mýto), 30ª gv. motorizzata (Zvolen) **[M]** `[WP-CGF]`.
- **Supporto**: tre brigate missilistiche (122ª, 185ª, 442ª), una brigata d'artiglieria (211ª), 5ª brigata
  missilistica contraerea, 233° reggimento radiotecnico, 91° reggimento genio **[M]** `[WP-CGF]`.
- **Aviazione**: 131ª divisione aerea mista (Milovice, dal 1968); 238° e 490° reggimento elicotteri **[M]**
  `[WP-CGF]`. **Reggimenti e tipi della 131ª non trovati** (§10) **[B]**.
- **Per il gioco**: il TsGV copre l'asse della Baviera e l'ala sud della Fulda. Le sue colonne e i suoi elicotteri
  sono lo sfondo delle missioni a sud del Vogelsberg.

### 3.3 Gruppo meridionale (YuGV, Южная группа войск), Ungheria

- **Divisioni** a fine decennio: 13ª gv. carri (Veszprém, ritirata nel maggio 1989), 19ª gv. carri (Esztergom), 93ª gv.
  motorizzata (Kecskemét), 254ª motorizzata (Székesfehérvár) **[M]** `[WP-SGF]`.
- **Contraerea**: 55ª brigata missilistica contraerea (Mór), 297ª (Dunaföldvár), **327° reggimento missilistico per la
  difesa degli aeroporti** (Szolnok); 70ª brigata radiotecnica (Budapest) **[M]** `[WP-SGF]`.
- **36ª armata aerea** (Budapest) **[M]** `[WP-SGF]`:

| Reparto | Base | Aerei | Conf. |
|---|---|---|---|
| 11ª gv. divisione caccia | Tököl | — | [M] |
| 5° gv. IAP | Sármellék | MiG-21; sciolto nell'ottobre 1990 | [M] |
| 14° gv. IAP | Kiskunlacháza | MiG-23MS dal 1975, MiG-23ML dal 1979, **MiG-29 dal 1986** (34 MiG-29 e 9 MiG-23 nel 1991) | [M] |
| 515° IAP | Tököl | MiG-21; sciolto nell'agosto 1989 | [M] |
| 1° gv. APIB | Kunmadaras | MiG-27 e MiG-23 (1991) | [M] |
| 328° gv. ORAP | Kunmadaras | 12 Su-24 e 15 Su-17 (1991) | [M] |
| 727° gv. BAP | Debrecen | tipo non indicato | [B] |
| 294ª OVE REB | Debrecen | elicotteri di guerra elettronica | [M] |
| 396° gv. reggimento elicotteri e 4 reparti autonomi | Kalocsa e altre | Mi-24, Mi-8 (tipi non indicati) | [B] |

- **Per il gioco**: l'Ungheria guarda all'Austria e all'Italia, fuori dai tre teatri. Il YuGV serve come **retrovia**
  e come fonte di reparti rischierati verso la Baviera **[B]** (proposta).

### 3.4 Nota: gli alleati esclusi

- **Aggiornamento del committente** (5/11/2026): il lato amico nel teatro centrale comprende anche le forze della RDT. Per gli altri alleati vale quanto segue.
- **Decisione del committente** (30/10/2026): in gioco ci sono **solo forze sovietiche**. Niente schede per le forze
  armate di RDT, Polonia, Cecoslovacchia, Bulgaria, Ungheria e Romania.
- **Perché pesa** (fatto storico, da tenere a mente): in Europa centrale gran parte della **difesa aerea fissa** era
  degli alleati. La RDT nel 1989 schierava 222 rampe S-75, 40 S-125, 24 S-200 e 12 S-300 (queste restituite all'URSS
  prima della riunificazione), più 251 MiG-21, 47 MiG-23 e 24 MiG-29 **[A]** `[DEW-LSK]`. Gli S-200 arrivano nei Paesi
  del Patto dal 1983 (Bulgaria 1983; Polonia due sistemi nel 1986; RDT 4 battaglioni; CSSR 5; Ungheria 1) **[M]**
  `[GS-S200]` `[CSIS-S200]` `[MW-S200]`.
- **Come rimediare senza schede** (proposta): nelle retrovie della RDT e della Polonia la cintura fissa è affidata
  alle truppe sovietiche (§4.1) e agli intercettori della 16ª armata. È una semplificazione: va detta nel manuale.
- **Perdita per il fuoco amico**: il caso storico più interessante è proprio misto. Gli alleati passarono al Parol'
  tardi (la RDT a fine anni '80 secondo `[MAF-PAROL]`, via ricerca) **[M]**: per anni i loro radar e i loro aerei
  parlavano ancora Kremniy, incompatibile col Parol' **[M]** `[ARM-IFF]`. Il gioco perde questa fonte di errori. Si
  può recuperare in forma sovietica: i reparti di seconda linea sovietici con il vecchio Kremniy (§8.2).
- **Insegne**: in gioco solo la stella rossa sovietica (§0 e §9.4). Il territorio alleato resta (città, strade,
  traffico civile: dossier 14 e 15).

---

## 4. Difesa aerea amica

Due reti distinte (dossier 05 §1.7):
- **PVO** (ПВО страны, poi Войска ПВО): cintura fissa del territorio sovietico, con ZRV, RTV e caccia. All'estero
  la PVO strana non c'era; c'erano i reparti contraerei dei gruppi di forze e, storicamente, la PVO degli alleati
  (§3.4) **[M]**.
- **Truppe contraeree delle forze di terra** (войска ПВО СВ): sistemi mobili che seguono le armate. Per una
  divisione: un reggimento SAM (Kub o Osa) e, in ogni reggimento di manovra, una batteria con Shilka e
  Strela-1/Strela-10, più i plotoni di spalleggiabili **[M]** `[CSJ84]` `[FM-100-2-3]`. Per un'armata: una brigata
  Krug (poi Buk); per il fronte: brigate Krug, poi S-300V dal 1988 **[B]**.

**Ordine di grandezza** (CALCOLO da `[CSJ84]`): una divisione motorizzata ha 16 Shilka e 16 Strela-1 nelle batterie
reggimentali **[M]**, più il reggimento divisionale (20 rampe Osa o 20 Kub in 5 batterie **[B]**) e decine di
spalleggiabili. Un'armata del GSVG con 4 divisioni schiera quindi **~200–300 armi contraeree** sul suo fronte di
~50–80 km **[B]**.

**Bande.** Lettere NATO; tra parentesi l'equivalente IEEE quando aiuta. I radar di scoperta stanno nel §5.

### 4.1 SAM della PVO

#### S-75M Volkhov (Ruolo: la cintura fissa classica)

| Campo | Dato |
|---|---|
| Varianti e anni | S-75 dal 1957; S-75M «Volkhov» dal 1961; versioni M2, M3 (missile 5V28/V-759) negli anni '70 **[M]** `[WP-S75]` |
| Nome NATO | SA-2 «Guideline»; radar di tiro SNR-75 «Fan Song» **[A]** |
| Forze e teatri | URSS 2 400 rampe nel 1991 **[A]** `[WP-S75]`; intorno a basi, città, porti e confini di tutti i distretti (Kola, Leningrado, Baltico, Transcaucasia) **[M]**. Nel GSVG non risultano reggimenti S-75 sovietici in questa ricerca **[B]** |
| Dimensioni | rampa SM-90 con missile ~11 m di lunghezza; cabina SNR-75 su rimorchio; batteria a stella di 6 rampe a ~60 m dal radar **[M]** |
| Prestazioni | 6–43 km (S-75SM), fino a ~56–66 km con il V-759; quota 0,1–30 km **[M]** `[WP-S75]`; missile M 3,5 **[M]** |
| Armi e sensori | SNR-75 in banda E/G secondo la versione **[B]**; scoperta da P-12/P-18 (§5); guida a comando; testata 195 kg **[M]** |
| Firme | rampe e cabine: bersagli a terra con forma a stella riconoscibile; lancio con fiammata e fumo visibili a decine di km **[A]** |
| Aspetto | verde oliva scuro; missile verde chiaro o grigio **[M]** |
| Ruolo nel gioco | ombrello delle basi e del rientro; **fuoco amico** se il Prizrak non risponde all'IFF in una zona coperta |
| Priorità | **A** (nord e sud), B al centro |
| Immagini | Commons, «S-75 Dvina»; foto DoD e USAF dei sistemi catturati (PD) **[M]** |

#### S-125M1 Neva-M1 (Ruolo: la cintura bassa)

| Campo | Dato |
|---|---|
| Varianti e anni | S-125 dal 1961; S-125M «Neva-M» (1964 o 1970, fonti in conflitto); **S-125M1** dal 1978 **[M]** `[WP-S125]` |
| Nome NATO | SA-3 «Goa»; radar SNR-125 «Low Blow» **[A]** |
| Forze e teatri | URSS 1 250 rampe nel 1991 **[A]** `[WP-S125]`; spesso insieme agli S-75 nella stessa zona **[M]** |
| Dimensioni | rampa quadrupla 5P73; missile 5V27 ~6,1 m **[M]** |
| Prestazioni | 2,5–22 km (fino a 35 km con versioni tarde), quota 0,02–18 km **[M]** `[WP-S125]` |
| Armi e sensori | SNR-125 in banda I/D, 250 kW **[M]** `[WP-S125]`; scoperta da P-15 o P-19 (§5); testata ~60–70 kg **[M]** |
| Firme | come S-75, più compatto |
| Aspetto | verde oliva **[M]** |
| Ruolo nel gioco | il SAM amico più pericoloso **sotto i 500 m** al rientro, dove vola il Prizrak |
| Priorità | **A** |
| Immagini | Commons, «S-125 Neva/Pechora» **[M]** |

| Voce | Varianti, anni, NATO | Dove | Dimensioni | Prestazioni | Sensori e bande | Ruolo | Pr. |
|---|---|---|---|---|---|---|---|
| **S-200V/VM «Vega»** | dal 1967; V e VM negli anni '70–'80; SA-5 «Gammon»; radar 5N62 «Square Pair» **[M]** | PVO strana; dispiegamento rafforzato dal 1983 contro gli E-3 **[M]** `[GS-S200]` | missile 5V28 ~10,8 m con 4 propulsori, rampa 5P72 su rotaia **[M]** | fino a 240 km (V), 300 km (VM); quota 0,3–40 km **[B]** | 5N62 illuminatore a onda continua in banda H **[M]**; guida semiattiva | ombrello lontano, minaccia per E-3 e rifornitori NATO; il Prizrak passa sotto | B |
| **S-300PT/PS** | PT dal 1978–79, **PS** dal 1982–83 **[M]**; SA-10 «Grumble»; radar 5N63 «Flap Lid» **[A]** | Mosca, Leningrado e poi altri centri **[M]**; storicamente anche 12 rampe in RDT, della NVA (esclusa: §3.4) **[A]** `[DEW-LSK]` | rampe 5P85 su MAZ-543 (PS) **[M]** | 5–47 km (5V55K) e fino a 75 km (5V55R); quota 0,025–27 km **[B]** | 5N63 in banda I a scansione elettronica; scoperta 36D6/ST-68 (§5) e 76N6 «Clam Shell» per la bassa quota **[M]** | ombrello delle città, rientro sul nord | B |

**Difesa degli aeroporti all'estero.** Il YuGV aveva un reggimento SAM dedicato agli aeroporti (327°, Szolnok)
**[M]** `[WP-SGF]`. Per il GSVG un reggimento analogo non è stato trovato **[B]**. Proposta: ogni base del Prizrak ha
un anello di S-125 o Osa più Shilka (STIMA).

### 4.2 SAM delle forze di terra: armata e divisione

#### 2K11 Krug (Ruolo: l'ombrello d'armata nel GSVG)

| Campo | Dato |
|---|---|
| Varianti e anni | Krug dal 1965; Krug-A, Krug-M (1971), **Krug-M1** (1974) **[M]** |
| Nome NATO | SA-4 «Ganef»; radar di tiro 1S32 «Pat Hand»; scoperta 1S12 «Long Track» **[A]** |
| Forze e teatri | brigate SAM d'armata e del fronte (3 battaglioni) in tutto il GSVG e nei gruppi **[M]**; sostituito dal Buk e dall'S-300V dalla fine degli anni '80 **[B]** |
| Dimensioni | rampa 2P24 su scafo cingolato GM-123: ~9,5 × 3,2 × 4,5 con due missili 3M8 da ~8,8 m **[B]** |
| Prestazioni | ~6–50 km, quota 0,15–24 km (M1) **[M]**; missile a statoreattore ~M 4 **[M]** |
| Armi e sensori | 1S32 in banda H **[M]**; 1S12 / P-40 in banda E–F **[B]**; guida a comando con autoguida finale **[M]** |
| Firme | colonne enormi e lente; i missili sono visibili da lontano |
| Aspetto | verde protettivo, missili verde chiaro **[M]** |
| Ruolo nel gioco | il «tetto» amico a media e alta quota sopra le armate. Se il Prizrak sale per risparmiare carburante al rientro, entra nella sua zona |
| Priorità | **A** |
| Immagini | Commons, «2K11 Krug» (musei) **[M]** |

#### 2K12 Kub (Ruolo: il SAM di divisione)

| Campo | Dato |
|---|---|
| Varianti e anni | Kub dal 1967; Kub-M1 (1973); **Kub-M3** (1976); Kub-M4 (1978, ponte verso il Buk) **[A]** `[WP-KUB]` |
| Nome NATO | SA-6 «Gainful»; radar 1S91 SURN «Straight Flush» **[A]** |
| Forze e teatri | reggimento SAM delle divisioni carri e motorizzate (5 batterie) **[M]** `[CSJ84]` |
| Dimensioni | rampa 2P25 (scafo GM-578) con 3 missili 3M9 da 5,8 m; 19,5 t; SURN 1S91 su scafo uguale, 20,3 t **[A]** `[WP-KUB]` |
| Prestazioni | Kub-M3: 4–25 km, quota 0,02–8 km; Kub-M4: 4–24 km, 0,03–14 km **[A]** `[WP-KUB]` |
| Armi e sensori | 1S91 in banda G/H, 25 kW, scoperta a 75 km, illuminazione CW da 28 km **[M]** `[WP-KUB]`; semiattivo |
| Firme | un SURN per batteria: emettitore riconoscibile dal suo stesso SPO-15 |
| Aspetto | verde protettivo **[M]** |
| Ruolo nel gioco | la «bolla» di ogni divisione amica; fuoco amico a bassa e media quota sopra le colonne |
| Priorità | **A** |
| Immagini | Commons, «2K12 Kub» **[M]** |

#### 9K33 Osa (Ruolo: il SAM autonomo di divisione)

| Campo | Dato |
|---|---|
| Varianti e anni | Osa dal 1971; **Osa-AK** (1975); **Osa-AKM** (1980) **[M]** |
| Nome NATO | SA-8 «Gecko»; radar «Land Roll» **[A]** |
| Forze e teatri | reggimento SAM delle divisioni (in alternativa al Kub) **[M]** `[CSJ84]` |
| Dimensioni | veicolo 9A33B (BAZ-5937, 6×6 anfibio): ~9,1 × 2,8 × 4,2 con il radar alzato **[B]** |
| Prestazioni | 1,5–10 km, quota 0,025–5 km **[M]** |
| Armi e sensori | 6 missili 9M33M3; radar di scoperta in banda H e di tiro in banda J sullo stesso veicolo **[M]**; IFF a bordo **[B]** |
| Firme | ogni veicolo è autonomo: vede, decide, spara |
| Aspetto | verde protettivo **[M]** |
| Ruolo nel gioco | il SAM amico più reattivo a bassa quota: in 20–30 s dalla scoperta al lancio **[B]**. Rischio alto per un amico senza IFF |
| Priorità | **A** |
| Immagini | Commons, «9K33 Osa» **[M]** |

| Voce | Varianti, anni, NATO | Dove | Dimensioni | Prestazioni | Sensori e bande | Ruolo | Pr. |
|---|---|---|---|---|---|---|---|
| **9K37 Buk / Buk-M1** | Buk dal 1980, Buk-M1 dal 1983 **[M]**; SA-11 «Gadfly»; radar 9S18 «Snow Drift», TELAR 9A310 «Fire Dome» **[M]** | brigate d'armata e reggimenti di alcune divisioni dalla metà degli anni '80 **[B]** | 9A310: ~9,3 × 3,25 × 3,8 **[B]** | 3–32/35 km, quota 0,015–22 km **[M]** | 9S18 in banda centimetrica (I?) **[B]**; 9A310 in banda H/I **[B]** | ombrello moderno; in gioco dopo il 1985 | B |
| **S-300V (9K81)** | S-300V1 dal 1983 (solo 9M83), completo dal 1988 **[M]**; SA-12 «Gladiator/Giant» | brigate del fronte, pochissime prima del 1989 **[B]** | rampe su scafo cingolato pesante **[M]** | fino a ~75–100 km **[B]** | radar di settore 9S19 e circolare 9S15 **[B]** | sfondo dal 1988 | C |

### 4.3 La bassa quota: SAM di reggimento, spalleggiabili e cannoni

Qui sta il rischio maggiore per il Prizrak, che vola basso. Le armi di reggimento e di plotone sparano **a vista**,
spesso senza radar e senza IFF, con regole di fuoco decise in basso **[M]** (§8).

#### 9K35 Strela-10 (Ruolo: SAM IR del reggimento)

| Campo | Dato |
|---|---|
| Varianti e anni | Strela-10 (1976), **Strela-10M** (1979), **Strela-10M2** (1981), M3 (1989) **[B]** |
| Nome NATO | SA-13 «Gopher»; telemetro 9S86 «Snap Shot» **[M]** |
| Forze e teatri | batteria contraerea dei reggimenti carri e motorizzati, al posto o accanto agli Strela-1 **[M]** `[CSJ84]` |
| Dimensioni | su MT-LB: ~6,6 × 2,85 × 2,3 (con i missili abbassati) **[B]** |
| Prestazioni | 0,8–5 km, quota 0,025–3,5 km **[M]** |
| Armi e sensori | 4 missili 9M37 a guida IR (due canali) **[M]**; radiotelemetro in banda J **[B]**; rilevatori passivi di radiofrequenza **[B]**; IFF: interrogatore a terra **[B]** |
| Firme | nessuna emissione prima del lancio: l'SPO-15 non lo vede |
| Aspetto | verde protettivo **[M]** |
| Ruolo nel gioco | **fuoco amico silenzioso** sopra le colonne; nessun avviso finché il missile non parte |
| Priorità | **A** |
| Immagini | Commons, «9K35 Strela-10» **[M]** |

#### Spalleggiabili Strela-2M, Strela-3, Igla-1, Igla (Ruolo: il fuoco amico più probabile)

| Campo | Dato |
|---|---|
| Varianti e anni | 9K32M **Strela-2M** (1970); 9K34 **Strela-3** (1974); 9K310 **Igla-1** (1981); 9K38 **Igla** (1983) **[M]** |
| Nome NATO | SA-7b «Grail», SA-14 «Gremlin», SA-16 «Gimlet», SA-18 «Grouse» **[A]** |
| Forze e teatri | plotoni in ogni battaglione e nelle batterie di reggimento; squadre nei reparti di difesa degli aeroporti **[M]** `[CSJ84]` |
| Dimensioni | tubo ~1,4–1,7 m, ~10–18 kg **[M]** |
| Prestazioni | Strela-2M ~4,2 km e 2,3 km di quota; Igla ~5,2 km e 3,5 km **[M]** |
| Armi e sensori | cercatore IR (Strela-2M solo dalla coda; Strela-3 e Igla anche di fronte) **[M]**; **Igla-1 e Igla con interrogatore IFF a terra** (1L14 secondo alcune fonti) **[B]**; Strela-2M e Strela-3 senza IFF **[M]** |
| Firme | nessuna; il lancio fa un lampo e una scia di fumo |
| Aspetto | tubo verde; tiratore in uniforme |
| Ruolo nel gioco | il nemico invisibile **amico**: a quota d'albero, sopra il proprio fronte, il Prizrak è un aereo sconosciuto con una sagoma che nessun tiratore ha mai visto (FINZIONE coerente col segreto del progetto) |
| Priorità | **A** |
| Immagini | Commons, «9K32 Strela-2», «9K38 Igla»; foto DoD (PD) **[M]** |

#### ZSU-23-4 Shilka (Ruolo: il cannone radar del reggimento)

| Campo | Dato |
|---|---|
| Varianti e anni | ZSU-23-4 dal 1965; V, V1, M (1977), M4 (anni '80) **[M]** |
| Nome NATO | «Gun Dish» (radar RPK-2 «Tobol») **[A]** |
| Forze e teatri | 4 per batteria di reggimento, ~16 per divisione **[M]** `[CSJ84]` |
| Dimensioni | 6,54 × 3,13 × 2,64 (radar abbassato) **[M]** |
| Prestazioni | 4 × 23 mm 2A7, ~3 400 colpi al minuto; efficace fino a ~2,5 km e ~1,5 km di quota **[M]** |
| Armi e sensori | RPK-2 in banda J **[M]**; IFF di bordo **[B]** |
| Firme | il radar emette: l'SPO-15 la vede; traccianti visibili di notte |
| Aspetto | verde protettivo **[M]** |
| Ruolo nel gioco | fuoco amico sopra le colonne, ma con radar e IFF: meno cieco degli spalleggiabili |
| Priorità | **A** |
| Immagini | Commons, «ZSU-23-4 Shilka» **[M]** |

| Voce | Varianti, anni, NATO | Dove | Dimensioni | Prestazioni | Sensori | Ruolo | Pr. |
|---|---|---|---|---|---|---|---|
| **9K31 Strela-1M** | dal 1968; SA-9 «Gaskin» **[M]** | batterie di reggimento, sostituito dallo Strela-10 **[M]** | su BRDM-2: 5,75 × 2,37 × 2,3 **[M]** | 0,8–4,2 km, quota fino a ~3 km **[B]** | IR, nessun radar **[M]** | fuoco amico silenzioso | B |
| **2K22 Tunguska** | accettato l'8 settembre 1982; consegne limitate dal 1984 **[M]** `[WP-2K22]`; SA-19 «Grison» | poche batterie nei reggimenti carri **[B]** | GM-352: ~7,9 × 3,2 × 4,0 (radar alzato) **[B]** | 2 × 30 mm fino a 4 km; 8 missili 9M311 fino a 8 km, quota 3,5 km **[M]** | radar di scoperta in banda E e di tiro in banda J **[B]** | raro; per varietà dopo il 1986 | C |
| **ZU-23-2** | dal 1960 **[A]** | difesa di aeroporti, posti comando, colonne logistiche **[M]** | affusto trainato ~4,6 × 1,85 × 1,9 **[M]** | 2 × 23 mm, ~2,5 km **[M]** | a vista | fuoco amico vicino alle basi | B |
| **S-60** | anni '50–'80 **[M]** | reparti di seconda linea **[B]** | pezzo trainato da 57 mm **[M]** | ~6 km **[M]** | radar SON-9 «Fire Can» (banda E) **[M]** | sfondo | C |

---

## 5. Radar di terra amici

Due reti: le truppe radiotecniche (RTV) della PVO e dei gruppi di forze, e i radar dei reparti contraerei delle armate.
I radar metrici (VHF) vedono il Prizrak molto meglio dei radar NATO a microonde (dossier 06 §4) **[M]**. Ne segue un
fatto chiave per il gioco: **gli amici vedono il Prizrak più facilmente dei nemici**, e senza IFF lo trattano da intruso.

| Radar | NATO | Banda (frequenza) | Portata tipica | Ruolo | Anni | Conf. | Pr. |
|---|---|---|---|---|---|---|---|
| **P-18 «Terek»** | «Spoon Rest D» | A (VHF, ~150–170 MHz) | ~250 km | scoperta per S-75 e reparti contraerei | dal 1970 | [M] | **A** |
| **P-12** | «Spoon Rest A» | A (VHF) | ~275 km | predecessore del P-18 | anni '60–'80 | [M] `[WP-S75]` | C |
| **P-15 / P-15M2** | «Flat Face A» / «Squat Eye» | C NATO (UHF, ~0,8–0,9 GHz) | ~250 km in alto, bassa quota molto meno | scoperta per S-125 | dagli anni '60 | [M] `[WP-S125]` | B |
| **P-19 «Dunay»** | «Flat Face B» | C NATO (UHF) | ~160 km | scoperta a bassa quota, reparti contraerei | dagli anni '70 | [B] | **A** |
| **P-14 / 5N84 «Oborona»** | «Tall King» | A (VHF, ~150–180 MHz) | ~600 km | allarme lontano della PVO | anni '60–'80 | [M] | B |
| **P-35 / P-37** | «Bar Lock» | E/F (~2,7–3,1 GHz) | ~350 km | scoperta e guida dei caccia (GCI) | anni '60–'80 | [M] | **A** |
| **P-40 «Bronya» (1S12)** | «Long Track» | E/F **[B]** | ~175 km | scoperta delle brigate Krug e Kub | dal 1970 circa | [M] | **A** |
| **ST-68U (19Zh6) / 36D6** | «Tin Shield» | E/F (banda S IEEE) | ~200 km | 3D per S-300 e PVO | anni '80 | [M] | B |
| **5N87 (Kabina-66)** | «Back Net» | decimetrica **[B]** | ~300 km **[B]** | scoperta pesante della PVO | anni '70–'80 | [B] | B |
| **55Zh6 «Nebo»** | «Tall Rack» | A (VHF) | ~400 km **[B]** | 3D metrico della PVO | dal 1986 | [M] (dossier 01 §4) | C |
| **1L13 «Nebo-SV»** | «Box Spring» | A (VHF) | ~350 km **[B]** | scoperta metrica mobile, **anti-stealth** di fatto | 1984–86 (fonti in conflitto) | [M] (dossier 01 §4) | B |
| **PRV-11 / PRV-13 / PRV-16 / PRV-17** | «Side Net» / «Odd Pair» / «Thin Skin» / «Odd Group» | E (centimetrica) **[B]** | ~200–300 km | altimetri, accoppiati a P-35/37 e P-14 | anni '60–'80 | [B] | B |
| **PPRU-1 «Ovod-M-SV» (9S80)** | «Dog Ear» | F **[B]** | ~35–80 km **[B]** | posto comando della contraerea di reggimento | anni '80 | [B] | C |

**Interrogatori IFF.** Ogni radar di scoperta ha il suo interrogatore, sincrono con l'antenna: Kremniy (NRZ) o
Parol' **[M]** `[CM-KREM]` `[WP-S125]`. La risposta compare come un segno dietro l'eco (Kremniy) **[A]** `[CM-KREM]`.
L'interrogatore emette: un Prizrak che **risponde** si fa sentire anche dagli ascoltatori NATO vicini al fronte
(dossier 02 §3.7 sulle emissioni secondarie) **[B]**.

**Aspetto e firme.** Antenne grandi su rimorchi o cabine, generatori, camion; tutto verde protettivo **[M]**. Le
antenne metriche (P-18, P-14, Nebo) sono traliccio di dipoli alte 10–30 m: riferimenti visivi a decine di km **[B]**.
Immagini: Commons, «P-18 radar», «P-37 radar», «P-14 radar» (musei e siti dismessi) **[M]**.

---

## 6. Forze di terra sullo sfondo

Le forze di terra non sono il gioco: sono il **mondo** sotto il Prizrak. Servono a tre cose: riempire strade e
campagne in crisi e in guerra; dare al giocatore punti di riferimento (colonne, ponti, posti comando); generare i
bersagli che la NATO attacca e quindi le difese NATO in movimento. Le schede sono ridotte a una riga.

**Grandezze.** GSVG nel 1991: ~4 200 carri, 8 200 blindati, 3 600 pezzi d'artiglieria, 106 000 automezzi, 180
lanciarazzi e missili **[A]** `[WP-GSFG]`. Nel 1983–89 i numeri erano maggiori **[B]**. Cinque armate: 1ª gv. carri
(Dresda), 2ª gv. carri (Fürstenberg), 3ª d'assalto, dal 1988 «3ª armata» (Magdeburgo), 8ª gv. (Weimar-Nohra), 20ª gv.
(Eberswalde) **[A]** `[WP-GSFG]`. L'8ª gv. armata sta davanti al varco di Fulda **[A]** (dossier 08). Il GSVG diventa
«Gruppo occidentale» (ZGV) il 1° giugno 1989 **[A]** `[WP-GSFG]`.

**Aspetto comune** (tutti **[M]** salvo nota): verde protettivo opaco (защитный), numeri tattici bianchi a tre cifre
sulla torretta o sullo scafo, a volte con segni geometrici di reparto; in esercitazione strisce bianche di
riconoscimento (in guerra: bande e croci bianche sulle torrette, come nel 1968) **[B]**; d'inverno imbiancatura a
calce **[M]**. Nessuna stella rossa grande sui mezzi di linea **[M]**. **IR**: T-d per i diesel, **T-t** per il T-80.

### 6.1 Carri

| Carro | Anni e varianti | Dove (1983–89) | Dimensioni (scafo / con cannone × largh. × alt.) | Armi | Firme e note | Pr. |
|---|---|---|---|---|---|---|
| **T-80B / T-80BV** | B dal 1978; BV con corazza reattiva Kontakt dal 1985 **[M]** | armate carri del GSVG (1ª, 2ª, 3ª) **[B]** | 7,01 / 9,65 × 3,58 × 2,20 **[M]** | 125 mm, missile 9K112 Kobra **[M]** | **turbina a gas**: scarico caldissimo e rumore sibilante; IR **T-t**, il mezzo più caldo del fronte **[M]** | **A** |
| **T-64A / T-64B / BV** | B dal 1976, BV dal 1985 **[M]** | 8ª e 20ª gv. armata **[B]** | 6,54 / 9,23 × 3,42 × 2,17 **[M]** | 125 mm, Kobra (B) **[M]** | diesel a 2 tempi, fumo nero all'avviamento **[M]** | **A** |
| **T-72A / T-72B** | A dal 1979, B dal 1985 **[M]** | gruppi in Polonia, CSSR e Ungheria; distretti occidentali **[B]** | 6,95 / 9,53 × 3,59 × 2,23 **[M]** | 125 mm **[M]** | diesel; parafanghi a «branchie» sul T-72A **[M]** | **A** |
| **T-62** | anni '60–'80 **[A]** | Transcaucasia, Turkestan, Afghanistan; riserve **[M]** | 6,63 / 9,34 × 3,30 × 2,40 **[M]** | 115 mm **[M]** | diesel | B |
| **T-55A / AM** | anni '50–'80 **[A]** | divisioni di riserva e di seconda linea **[M]** | 6,20 / 9,00 × 3,27 × 2,35 **[M]** | 100 mm **[M]** | diesel | B |

Immagini: Commons, categorie per tipo; foto DoD dei mezzi ex sovietici valutati negli USA (PD) **[M]**.

### 6.2 Blindati e veicoli da combattimento

| Mezzo | Anni | Dimensioni | Armi | Ruolo nel gioco | Pr. |
|---|---|---|---|---|---|
| **BMP-1 / BMP-1P** | dal 1966; 1P dal 1979 **[M]** | 6,74 × 2,94 × 2,15 **[M]** | 73 mm, 9M14 o 9M113 **[M]** | colonne motorizzate | **A** |
| **BMP-2** | dal 1980 **[M]** | 6,72 × 3,15 × 2,45 **[M]** | 30 mm 2A42, 9M113 **[M]**; il 30 mm può sparare in alto contro gli elicotteri **[M]** | colonne motorizzate | **A** |
| **BTR-60PB** | anni '60–'80 **[A]** | 7,56 × 2,83 × 2,31 **[M]** | 14,5 mm KPVT **[M]** | reggimenti motorizzati, posti comando (BTR-60PU) | B |
| **BTR-70** | dal 1978 circa **[M]** | 7,54 × 2,80 × 2,32 **[M]** | 14,5 mm **[M]** | reggimenti motorizzati | **A** |
| **BTR-80** | dal 1984 **[M]** | 7,65 × 2,90 × 2,41 **[M]** | 14,5 mm **[M]** | dalla fine del decennio | B |
| **BRDM-2** | anni '60–'80 **[A]** | 5,75 × 2,37 × 2,31 **[M]** | 14,5 mm; versioni anticarro e Strela-1 **[M]** | ricognizione, posti di blocco | B |
| **MT-LB** | anni '70–'80 **[A]** | 6,45 × 2,86 × 1,87 **[M]** | 7,62 mm **[M]** | trattore d'artiglieria, Strela-10, posti comando (MT-LBu) | B |
| **BMD-1 / BMD-2** | dal 1969 / 1985 **[M]** | 5,40 × 2,63 × 1,97 (BMD-1) **[M]** | 73 mm / 30 mm **[M]** | aviosbarchi da Il-76 (VDV) | C |

### 6.3 Artiglieria

| Mezzo | Anni | Dimensioni | Calibro e gittata | Ruolo nel gioco | Pr. |
|---|---|---|---|---|---|
| **2S1 Gvozdika** | dal 1971 **[M]** | 7,26 × 2,85 × 2,73 **[M]** | 122 mm, ~15 km (22 km con razzo) **[M]** | lampi di notte sul fronte, colonne | **A** |
| **2S3 Akatsiya** | dal 1971 **[M]** | 8,40 × 3,25 × 3,05 **[M]** | 152 mm, ~18,5 km (24 km) **[M]** | idem | **A** |
| **2S5 Giatsint-S** | dal 1976 **[M]** | 8,33 × 3,25 × 2,76 **[M]** | 152 mm, ~28 km (33 km) **[M]** | artiglieria d'armata | B |
| **2S7 Pion** | dal 1975 **[M]** | 10,50 (13,1 con cannone) × 3,38 × 3,00 **[M]** | 203 mm, ~37,5 km (47,5 km); capacità nucleare **[M]** | brigate d'artiglieria pesante; segreto e scortato | B |
| **BM-21 Grad** | dal 1963 **[A]** | su Ural-375D: 7,35 × 2,40 × 3,09 **[M]** | 40 × 122 mm, ~20 km **[M]** | salve visibili a decine di km di notte | **A** |
| **BM-27 Uragan** | dal 1975 **[M]** | su ZIL-135LM: 9,63 × 2,80 × 3,23 **[M]** | 16 × 220 mm, ~35 km **[M]** | artiglieria d'armata | B |
| **2S19 Msta-S, BM-30 Smerch** | adottati 1989 e 1987, quasi assenti prima del 1990 **[B]** | — | — | fuori finestra | C |
| **D-30, 2A65 (trainati)** | anni '60–'80 **[A]** | — | 122 e 152 mm **[M]** | sfondo | C |

**Nota di sicurezza aerea.** Le traiettorie dell'artiglieria amica attraversano le quote basse del Prizrak. Il
coordinamento sovietico tra artiglieria e aviazione è un'altra lacuna (§10). Proposta: nei corridoi di passaggio le
batterie hanno finestre di cessate il fuoco a orario (STIMA).

### 6.4 Missili tattici e operativo-tattici

| Sistema | NATO | Anni | Veicolo e dimensioni | Gittata | Dove | Pr. |
|---|---|---|---|---|---|---|
| **9K52 Luna-M** | FROG-7 | dal 1964 **[A]** | 9P113 su ZIL-135LM: ~10,7 × 2,8 × 3,35 **[B]** | ~70 km **[M]** | battaglioni di divisione, in sostituzione dal Tochka **[M]** | B |
| **9K79 Tochka** | SS-21 «Scarab» | dal 1976; Tochka-U dal 1989 (120 km) **[M]** | 9P129 su BAZ-5921: ~9,4 × 2,8 × 2,35 **[M]** | 70 km **[M]** | battaglioni di divisione **[M]** | B |
| **R-17 (9K72 Elbrus)** | SS-1c «Scud-B» | dal 1964 **[A]** | 9P117 su MAZ-543: ~13,4 × 3,0 × 3,35 **[M]** | ~300 km **[M]** | brigate missilistiche d'armata e del fronte (TsGV: 3 brigate) **[M]** `[WP-CGF]` | B |
| **OTR-23 Oka** | SS-23 «Spider» | dal 1980; eliminato dal trattato INF entro il 1989–90 **[M]** | 9P71 su BAZ-6944 **[M]** | ~400 km **[M]** | brigate del fronte **[B]** | C |
| **TR-1 Temp** | SS-12 «Scaleboard» | rischierato in RDT e CSSR dal 1984 in risposta ai Pershing II; ritirato col trattato INF **[M]** | su MAZ-543 **[M]** | ~900 km **[M]** | RDT, CSSR | C |

**Per il gioco.** I lanciatori si muovono di notte in colonne brevi, con scorta e senza luci **[B]**. Sono la cosa che
la NATO caccia con più accanimento: dove ci sono, ci sono anche gli aerei NATO.

### 6.5 Posti comando e collegamenti

| Mezzo | Ruolo | Note | Pr. |
|---|---|---|---|
| **R-145BM** (BTR-60PU), **BMP-1KSh**, **MT-LBu** | posti comando di reggimento e divisione **[M]** | antenne a frusta e a traliccio, generatori **[M]** | B |
| **Stazioni radio-relè R-409**, **troposferiche R-410/R-412** | collegamenti d'armata e di fronte **[M]** | grandi antenne paraboliche e a tralicci, molto visibili **[M]** | B |
| **PU-12(M)**, **PPRU-1** | comando della contraerea di reggimento **[M]** | qui passano i divieti di fuoco (§8) **[B]** | B |
| Posti comando campali | tende, mezzi interrati, reti mimetiche **[M]** | IR forte dei generatori di notte | B |

### 6.6 Logistica

| Mezzo | Anni | Dimensioni | Note | Pr. |
|---|---|---|---|---|
| **Ural-375D** | dal 1961 **[A]** | 7,35 × 2,69 × 2,98 **[M]** | benzina; base del BM-21 | **A** |
| **Ural-4320** | dal 1977 **[M]** | 7,37 × 2,50 × 2,87 **[M]** | diesel; sostituisce il 375 | **A** |
| **ZIL-131** | dal 1966 **[A]** | 7,04 × 2,50 × 2,48 **[M]** | il camion più comune | **A** |
| **KamAZ-4310** | dal 1981 **[M]** | ~7,65 × 2,50 × 2,90 **[B]** | nuovo, meno diffuso al fronte | B |
| **GAZ-66** | dal 1964 **[A]** | 5,66 × 2,34 × 2,44 **[M]** | collegamenti, shelter | B |
| **UAZ-469** | dal 1972 **[A]** | 4,03 × 1,79 × 2,02 **[M]** | fuoristrada dei comandanti | B |
| **MAZ-537 + rimorchio** | anni '60–'80 **[M]** | ~9 × 2,9 × 2,9 (trattore) **[B]** | trasporto carri | C |
| **Autocisterne ATs-4.3 e simili** | anni '70–'80 **[B]** | su ZIL-131 e Ural **[B]** | rifornimento delle colonne e degli aeroporti | B |

**Treni.** Le forze sovietiche in RDT dipendevano dalla ferrovia (scartamento europeo, trasbordo a Brest e
Frankfurt/Oder) **[M]**. Treni militari e piani di carico: sfondo per il dossier 15.

### 6.7 Genio: ponti per l'offensiva

#### PMP (Ruolo: i ponti di barche sul Weser, sul Reno e sulla Fulda)

| Campo | Dato |
|---|---|
| Varianti e anni | PMP dal 1962; PMM e PP-91 dopo la finestra **[M]** |
| Composizione | un parco = 32 pontoni fluviali + 4 di riva, su autocarri KrAZ-255B **[M]** |
| Prestazioni | un parco fa un ponte di **~227 m per 60 t** o **~382 m per 20 t**; posa in ~30–50 min **[M]** |
| Dimensioni | pontone aperto ~6,75 × 8,1 m; trasportato su KrAZ-255B (8,65 × 2,75 × 2,94) **[B]** |
| Dove | reggimenti pontieri d'armata e brigate del fronte **[B]** |
| Aspetto | verde, pontoni con piano di calpestio grigio-verde **[M]** |
| Ruolo nel gioco | **bersaglio NATO prioritario** e quindi calamita per gli aerei NATO; per il Prizrak, protezione dei ponti = scorta o soppressione dei siti NATO che li minacciano |
| Priorità | **A** |
| Immagini | Commons, «PMP pontoon bridge»; foto DoD della dottrina OPFOR (PD) **[M]** |

**CALCOLO per il gioco.** Il Reno medio è largo ~300–500 m **[B]**: servono 1,5–2 parchi PMP per un ponte da 60 t.
La Fulda e la Werra sono larghe 30–60 m **[B]**: basta una frazione di parco o il ponte su autocarro TMM.

| Altri mezzi del genio | Note | Pr. |
|---|---|---|
| **TMM** | ponte su autocarro KrAZ-255B, 4 campate da ~10,5 m, 60 t **[M]** | B |
| **MTU-20** | gettaponte su scafo T-55, ~20 m **[M]** | C |
| **GSP** | traghetto semovente cingolato per carri **[M]** | B |
| **PTS-M** | anfibio da trasporto cingolato **[M]** | C |
| **BAT-M, IMR** | apripista e mezzi d'ingegneria **[M]** | C |

---

## 7. Marine

Solo ciò che conta per un aereo: navi con SAM e radar che coprono o sparano, e le basi. Le bande dei radar navali
sono le meno sicure del dossier: **[B]** se non detto altrimenti. I nomi di classe sono quelli NATO; tra parentesi il
progetto sovietico.

### 7.1 Sistemi SAM e radar di tiro navali

| Sistema | NATO | Radar di tiro e banda | Portata | Su quali navi | Conf. |
|---|---|---|---|---|---|
| **M-1 Volna / Volna-M** | SA-N-1 «Goa» | «Peel Group», banda I | ~15–22 km | Kashin, Kanin, Kynda | [M] |
| **M-11 Shtorm** | SA-N-3 «Goblet» | «Head Lights», bande F–I | ~30–55 km | Moskva, Kiev, Kresta II, Kara | [M] |
| **Osa-M / Osa-MA** | SA-N-4 «Gecko» | «Pop Group», bande F/H/I | ~10–15 km | Krivak, Grisha, Nanuchka, Kara, Kirov, Slava, Kiev | [M] |
| **S-300F Fort** | SA-N-6 «Grumble» | «Top Dome», banda I/J | ~75–90 km | Kirov, Slava | [M] |
| **Uragan (3S90)** | SA-N-7 «Gadfly» | «Front Dome», banda H/I | ~25–30 km | Sovremenny (dal 1980) | [M] |
| **Kinzhal** | SA-N-9 «Gauntlet» | «Cross Sword», banda K | ~12 km | Udaloy, Baku; operativo solo verso il 1989–90 | [B] |
| **AK-630** | — | «Bass Tilt», banda H/I | ~2–4 km | quasi tutte le unità maggiori | [M] |
| Spalleggiabili Strela-2/3 | — | nessuno | ~4–5 km | motocannoniere e unità minori (Tarantul) | [M] |

### 7.2 Radar di scoperta navali

| Radar | NATO | Banda | Note | Conf. |
|---|---|---|---|---|
| MR-310 «Angara» | «Head Net-C» | E/F | il più comune sulle unità degli anni '60–'70 | [M] |
| MR-500 «Kliver» | «Big Net» | C NATO (UHF) | scoperta aerea a lungo raggio | [B] |
| MR-600 «Voskhod» | «Top Sail» | C NATO (UHF) **[B]** | 3D di Moskva, Kiev, Kara | [B] |
| MR-800 «Voskhod» | «Top Pair» | C + E/F | Kirov, Slava | [B] |
| MR-700 «Fregat» | «Top Steer» / «Top Plate» | E/F e D | Sovremenny, Udaloy, Slava | [B] |
| MR-302 «Rubka» | «Strut Curve» | F | Krivak, Grisha | [B] |
| Radar di navigazione «Don», «Palm Frond» | — | I | ovunque; emissioni continue anche in silenzio radar | [M] |

### 7.3 Unità per flotta (solo quelle che contano per l'aria)

| Flotta e basi | Unità con SAM rilevanti (1983–89) | Note per il gioco | Conf. |
|---|---|---|---|
| **Flotta del Nord** — Severomorsk, Polyarnyy, Kola | incrociatore **Kirov** (1980); **Kiev** (1975) e **Baku** (1987); **Marshal Ustinov** (classe Slava, 1986); Udaloy e Sovremenny; Kresta II; Krivak | ombrello sul Kola e sul mare di Barents; S-300F di Kirov e Ustinov a ~75 km dalla flotta | [M] |
| **Flotta del Baltico** — Baltiysk, Liepāja, Tallinn, Kronštadt | Kashin, Krivak, Grisha, Nanuchka, Tarantul; alcune Sovremenny verso la fine **[B]** | molte unità piccole con Osa-M lungo le coste: il rientro dal Baltico attraversa la loro bolla bassa | [M] |
| **Flotta del Mar Nero** — Sevastopol', Poti, Novorossiysk, Donuzlav | **Moskva** e **Leningrad** (portaelicotteri); **Slava** (1982–83); Kara (Nikolayev, Ochakov, Kerch', Azov); Kashin; Krivak | il teatro sud verso il Bosforo e la Turchia: ombrello Shtorm e S-300F | [M] |

**Per il gioco.**
- Le navi interrogano l'IFF come le batterie a terra, con gli stessi sistemi (Kremniy/Parol') **[M]**.
- La storia dei SAM navali sovietici registra pochi casi documentati di fuoco amico; nessuno trovato per il 1983–89
  (§10). Proposta: sul mare valgono le stesse regole del §8, con corridoi d'avvicinamento alle formazioni (STIMA).
- Aspetto: grigio navale chiaro (scafo), ponti più scuri, numeri di scafo bianchi a tre cifre bordati di nero, cambiati
  spesso **[M]**. Immagini: foto della US Navy e della RAF dalle sorveglianze (pubblico dominio le americane) **[A]**.

**Aviazione navale (АВМФ).** Tu-16, Tu-22M, Tu-22R, Il-38, Tu-142, Be-12, Ka-25/27 e, sul Baltico e sul Mar Nero,
reggimenti d'assalto con Su-17 **[M]**. Tipi e aspetto: §2.3, §2.7. Lo Yak-38 delle Kiev è sfondo (C) **[M]**.

---

## 8. IFF e fuoco amico

L'IFF di bordo (dotazione e uso in cabina) sta nel dossier 02 §6.2. Qui il **sistema**: codici, cambi, procedure di
corridoio e casi storici.

### 8.1 Kremniy-2 (Кремний-2): il vecchio sistema

| Aspetto | Dato | Conf. | Fonte |
|---|---|---|---|
| Anni | dalla fine degli anni '50; usato da URSS e alleati (gli alleati con un insieme ridotto di codici) | [M] | `[CM-KREM]` |
| Componenti | SRO (transponder), SRZ (interrogatore), SRZO (interrogatore-transponder); NRZ a terra **[B]** | [M] | `[CM-KREM]` |
| Frequenze | interrogazione e risposta a 668 MHz («banda III»); in coppia con i radar primari (8,6–9,7 GHz e, fino ai primi anni '80, 2,52–3,38 GHz) | [M] | `[CM-KREM]` |
| Codici | filtri a innesto: 8 per la pace (1,67–6,33 MHz, il n. 4 solo per prove), **4 solo per la guerra** (7,00–9,00 MHz) | [M] | `[CM-KREM]` |
| Cambio dei codici | **ogni 1–6 ore**, secondo uno schema segreto prestabilito | [M] | `[CM-KREM]` |
| Risposta | l'eco amica mostra una «coda» sullo schermo; il **soccorso** si segnala rispondendo due volte (coda più larga) | [M] | `[CM-KREM]` |
| Debolezze | non cifrato; intercettabile e imitabile. Il sistema americano **Combat Tree** (APX-80/81, sugli F-4) e il QRC-248 facevano rispondere i transponder Kremniy | [M] | `[CM-KREM]` |
| Compromissione | il MiG-25P di Belenko (Giappone, 1976) fu smontato con il suo Kremniy: «non fu più un segreto» | [M] | `[ARM-IFF]` |
| Antenna visibile | antenna a tre aste del transponder SRO-2 sotto il muso o sulla deriva di MiG-21, MiG-23, Su-17 (nome NATO «Odd Rods» da verificare) | [B] | — |

### 8.2 Parol' (Пароль): il sistema degli anni '80

| Aspetto | Dato | Conf. | Fonte |
|---|---|---|---|
| Anni | sviluppo concluso nel 1970; in servizio dal **1977** in VVS, PVO e Patto | [M] | `[ARM-IFF]` |
| Frequenze | interrogazione a **1,532 GHz**; risposte a **1,458** e **1,470 GHz** | [M] | `[ARM-IFF]` |
| Codici | 16 codici numerici; la risposta deve corrispondere all'interrogazione | [M] | `[ARM-IFF]` |
| Cifratura | la versione di base forse non cifrata; protezione dal codice e da metodi crittografici contro l'imitazione (fonti in conflitto) | [B] | `[ARM-IFF]` `[MAF-PAROL]` |
| Compatibilità | **Parol' e Kremniy non si parlano**: un aereo con il solo Kremniy è muto per un radar con il solo Parol', e viceversa | [M] | `[ARM-IFF]` |
| Diffusione | sui Su-24 dalle serie 21–22 (prima SRZO-2M «Kremniy-2M»); sul MiG-29 dalla nascita (dossier 02 §6.2) | [A] | dossier 02 |
| Difetti noti (analisi russa del 2007) | non riceve le risposte dei transponder civili; distribuzione dei codici lenta e laboriosa; furti e perdite di tabelle di codici | [M] | `[ARM-IFF]` |

**Il periodo di transizione è il cuore del problema.** Tra il 1977 e la fine degli anni '80 convivono aerei e radar
con Kremniy, con Parol' e con entrambi **[M]**. Gli alleati passano al Parol' per ultimi (la RDT a fine anni '80)
**[M]** `[MAF-PAROL]`. Esclusi gli alleati (§3.4), il gioco può rendere la stessa situazione con **reparti sovietici di
seconda linea** (Su-15TM, MiG-21, An-12, elicotteri vecchi, radar P-12 e P-15) ancora solo con Kremniy (proposta
**[B]**: quali reparti fossero davvero misti non è noto).

### 8.3 Procedure di coordinamento: cosa è documentato e cosa è ricostruito

**Documentato.**
- **Piano di coordinamento polacco-sovietico del 1969** (PVO polacca e Gruppo settentrionale): scopo dichiarato,
  insieme alla distruzione del nemico, la **sicurezza dei voli amici** e degli aerei civili stranieri sulle rotte
  polacche; limiti ai voli non legati a missioni di combattimento nelle zone dei bersagli; gli oggetti in volo sono
  divisi in **«bersagli aerei»** e **«oggetti pianificati»** (voli noti al sistema) **[M]** `[WC-PL69]` (letto solo
  il riassunto). Nel gioco: il Prizrak deve essere un «oggetto pianificato» per ogni posto comando che attraversa.
- **Dopo il KAL 007 (1983)** la decisione di aprire il fuoco in pace fu portata molto in alto **[M]** `[ACW-RUST]`.
- **Riforma 1980–86**: la PVO divisa per distretti; più lavoro e più errori ai confini tra settori **[M]**
  `[WP-RUST]` (dossier 05 §1.7).
- **Codici a tempo**: Kremniy cambiato ogni 1–6 h; filtri di guerra diversi da quelli di pace **[M]** `[CM-KREM]`.

**Ricostruito** (pratica generale dell'epoca, non letta in un regolamento sovietico: **[B]**).
- **Corridoi di transito** (коридоры пролёта) attraverso la propria zona contraerea, con punto d'ingresso, larghezza,
  fascia di quota e **finestra oraria** per ogni ondata.
- **Divieto di fuoco** (запрет огня) alle batterie del settore per la durata della finestra, trasmesso dal posto
  comando contraereo (PU-12, PPRU) **[B]**. Come ordine radio non è confermato da tre ricerche (dossier 23 §5.7) —
  *corretto secondo il dossier 23 §9.4, 2026-12-04*.
- **Codice IFF dell'ora** nel briefing (dossier 05 §8.1 punto 6) e tabella dei cambi.
- **Segnali visivi** quando l'IFF tace: manovra concordata (dondolio delle ali, virata), fari, razzi del colore del
  giorno **[B]**.
- **In guerra**: fuoco libero per le armi a vista (spalleggiabili, Strela, Shilka) contro tutto ciò che vola basso e
  veloce fuori dai corridoi e dalle finestre **[B]**. È qui che il Prizrak, basso e sconosciuto, rischia di più.

### 8.4 Casi storici

| Data | Fatto | Lezione per il gioco | Conf. | Fonte |
|---|---|---|---|---|
| 1 mag 1960 | Durante l'abbattimento dell'U-2 di Powers vicino a Sverdlovsk, una salva di S-75 del 2° battaglione della 57ª brigata colpisce anche il MiG-19 del tenente Safronov, che inseguiva più in basso; il pilota muore. Il gregario Ayvazyan si salva | SAM e caccia nello stesso settore senza coordinamento: il caccia amico è la prima vittima | [A] | `[KOM-U2]` `[WP-SAFR]` |
| ott 1973 | Le difese aeree egiziane (sistemi sovietici) abbattono tra **45 e 60** aerei egiziani: forse più di quanti ne abbatté Israele | ombrello denso + regole di fuoco larghe = fuoco amico di massa | [B] | `[WAW-EGY]` |
| 1 set 1983 | Un Su-15 abbatte il Boeing KAL 007: identificazione sbagliata di un aereo che non risponde | l'aereo muto nel proprio cielo è trattato da nemico | [A] | dossier 05 §6.2 |
| 28 mag 1987 | Il Cessna di Rust non risponde all'IFF ed è registrato come bersaglio n. 8255. Un reggimento in esercitazione presso Pskov aveva piloti inesperti che **dimenticavano le impostazioni IFF**: i controllori segnano come **amico tutto il traffico della zona**, Rust compreso. Più avanti è scambiato per un **elicottero del soccorso** vicino a Toržok e riceve **due volte un falso riconoscimento amico**. Tre battaglioni SAM lo inseguono senza permesso di sparare; a un pilota di MiG-23 è negato l'attacco | il rovescio del fuoco amico: il **falso amico**. Utile due volte: il Prizrak può confondersi nel traffico amico; un intruso NATO può farlo anche | [M] | `[WP-RUST]` `[ACW-RUST]` |
| anni '70–'80 | Lo Yak-28PP disturba anche i radar della PVO amica e i cercatori dei Su-24 scortati | **fuoco amico elettronico**: il disturbatore amico acceca anche noi | [M] | `[AC-YAK28PP]` |
| anni '80 | Il Mi-8PPA riduce la portata radio con il gruppo protetto a ~5 km | sotto disturbo amico il KP non sente il Prizrak | [M] | `[16VA-MI8]` |
| anni '70–'80 | Combat Tree sugli F-4 americani interroga i transponder Kremniy | il transponder acceso identifica il Prizrak **al nemico**: in territorio NATO va spento | [M] | `[CM-KREM]` |
| 17 set 2018 (fuori finestra) | Un S-200 siriano abbatte un Il-20 russo durante un attacco israeliano | stessa famiglia di sistemi, stessa trappola: amico lento nella zona di un'azione nemica | [A] | conoscenza consolidata |

**Lacuna dichiarata.** Non ho trovato casi documentati di fuoco amico sovietico in Afghanistan, nelle esercitazioni
del Patto o sulle flotte nel 1983–89 (§10). Il gioco non deve inventarli come fatti storici.

### 8.5 Che cosa succede a un amico senza risposta corretta (proposta per il gioco)

Sequenza ricostruita dai casi del §8.4 e dalle procedure del §8.3; **STIMA** nei tempi.

| Passo | Cosa accade | Tempo (STIMA) |
|---|---|---|
| 1 | Il radar (RTV o contraerea) scopre l'eco e interroga a ogni giro d'antenna | 10 s per giro (P-18, P-37) |
| 2 | Nessuna risposta, o codice sbagliato: l'eco diventa «bersaglio» con un numero (come l'8255 di Rust) | 1–3 giri |
| 3 | Il posto comando confronta il piano dei voli («oggetti pianificati»): rotta, quota, orario, corridoio | 1–3 min |
| 4a | **Nel piano** (corridoio giusto, orario giusto): resta amico anche senza IFF; segnalazione al reparto | — |
| 4b | **Fuori piano, in pace**: caccia in allarme per l'identificazione visiva; fuoco solo con ordine dall'alto | 5–15 min |
| 4c | **Fuori piano, in guerra**: SAM della PVO e d'armata autorizzati dal loro posto comando; armi a vista libere di sparare | 1–3 min |
| 5 | Identificazione visiva o richiamo radio con la parola del giorno: unica via d'uscita per il Prizrak | — |

**Effetti del disturbo amico.** Con Yak-28PP o Mi-8PPA accesi nel settore, i passi 1–3 peggiorano: meno echi, risposte
IFF perse, radio corta (STIMA basata su `[AC-YAK28PP]` `[16VA-MI8]`).

---

## 9. Implicazioni per il gioco

### 9.1 Le voci di priorità A (37)

- **Aviazione (12)**: MiG-23MLD, MiG-29, Su-27 (nord), Su-24/24M, Su-17M3/M4, MiG-27, Su-25, A-50, Yak-28PP, Mi-8PPA,
  Mi-24V/P, Mi-8T/MT.
- **Difesa aerea (8)**: S-75 (nord e sud), S-125, Krug, Kub, Osa, Strela-10, spalleggiabili, Shilka.
- **Radar (4)**: P-18, P-19, P-37, P-40.
- **Forze di terra (13)**: T-80B/BV, T-64B, T-72A/B, BMP-1, BMP-2, BTR-70, 2S1, 2S3, BM-21, Ural-375D, Ural-4320,
  ZIL-131, PMP.

Per la vertical slice di Fulda 1986 (dossier 08) bastano: MiG-23MLD, MiG-29, Su-24, Su-17M4, MiG-27, Su-25, Mi-24,
Mi-8, Krug, Kub, Osa, Strela-10, spalleggiabili, Shilka, P-18, P-40, T-64B, T-80B, BMP, Ural e ZIL **[B]** (proposta).

### 9.2 Il fuoco amico come meccanica

1. **Ogni rete amica è simmetrica alla NATO**: stessi modelli di scoperta del dossier 06, più l'interrogazione IFF.
   Le reti metriche amiche vedono il Prizrak meglio delle reti NATO (§5).
2. **Stato dell'IFF del Prizrak**: spento, codice dell'ora, codice scaduto, guasto. In territorio NATO spento (Combat
   Tree, §8.4); nei corridoi amici acceso con il codice giusto.
3. **Piano dei voli**: il briefing registra il Prizrak come «oggetto pianificato» per corridoio, quota e finestra
   (dossier 05 §8.1). Uscire dal piano è la prima causa di guai.
4. **Escalation** del §8.5, diversa in pace, crisi e guerra (documento 04 §2b).
5. **Armi a vista**: spalleggiabili e Strela non interrogano (salvo Igla-1/Igla con interrogatore **[B]**). Sopra le
   proprie colonne, basso, il Prizrak rischia sempre un poco. Il rischio cala con l'altezza e fuori dalle strade.
6. **Segreto del progetto** (FINZIONE coerente): la sagoma del Prizrak non è nei libretti di riconoscimento dei
   reparti amici. Un pilota di MiG-29 che lo vede da vicino non sa che cos'è. Il debriefing può punire un rientro
   fuori corridoio anche quando nessuno ha sparato.
7. **Falso amico** (lezione di Rust): un intruso NATO basso e lento può essere preso per traffico amico; il Prizrak
   può sfruttare lo stesso errore nel cielo NATO solo se non c'è IFF a smentirlo.

### 9.3 Le ondate amiche

- Popolazione del cielo e orari: dossier 05 §8.2. Qui i tipi: la prima ondata di soppressione è di Su-17M4 e MiG-27
  con Kh-58 e Kh-25MP, scortata da MiG-23MLD o MiG-29, con Yak-28PP e Mi-8PPA al disturbo; la seconda di Su-24 e
  MiG-27 sugli aeroporti; il Prizrak va per primo o in mezzo (proposta **[B]**).
- **Disturbo amico** acceso a orari pianificati (Fasol' sullo Yak-28PP: dossier 06 §6): sincronizzarlo col Prizrak è
  un'opzione del briefing.
- **Perdite amiche** visibili: rottami che bruciano, paracadute, chiamate di soccorso (Mi-8 in volo).

### 9.4 Insegne, numeri e scritte (solo sovietiche)

- **Stella rossa** bordata di bianco con un sottile filo rosso esterno, su deriva e ali; sugli elicotteri anche in
  fusoliera **[M]**.
- **Numeri di bordo** (бортовой номер) a due cifre sul muso o sulla presa d'aria; colore per reggimento o squadriglia
  (rosso, blu, giallo, bianco), di solito bordati **[M]**; sui trasporti l'immatricolazione civile CCCP-xxxxx **[A]**.
- **Stemma della Guardia** sul muso dei reggimenti della Guardia **[A]**; distintivo «aereo eccellente» (отличный
  самолёт) **[M]**.
- **Scritte di servizio** in russo (punti di sollevamento, prese, avvertenze) **[M]**: dettaglio a basso costo per il
  modello ravvicinato. Le insegne sono simboli di Stato: le disegniamo noi (documento 04 §3.1).
- Nessuna insegna alleata in gioco (§3.4).

### 9.5 Schema dei dati: campi in più per le forze amiche

Rispetto allo schema del documento 04 §4 servono:
- `iff = "kremniy" | "parol" | "entrambi" | "nessuno"`;
- `rete = "pvo" | "pvo_sv" | "fa" | "flotta"` (chi lo comanda e quali regole di fuoco segue);
- `regole_fuoco = { pace = "...", crisi = "...", guerra = "..." }`;
- `disturbo_amico = true/false` (se acceso degrada radar e radio amici entro un raggio);
- `riconosce_prizrak = false` (FINZIONE: segreto del progetto).

### 9.6 Conseguenze dell'esclusione degli alleati

- La cintura fissa di S-75, S-125 e S-200 della RDT e della Polonia sparisce (§3.4). Nel teatro centrale l'ombrello
  amico è fatto dai sistemi mobili sovietici delle armate e dagli intercettori. È meno denso a media quota e uguale a
  bassa quota (dove contano le armi a vista sovietiche) **[B]**.
- Gli aeroporti tedesco-orientali usati dagli alleati diventano aeroporti vuoti o civili (dossier 15).

---

## 10. Lacune

1. **Tipi per reggimento e per anno**: date di conversione al MiG-29 nella 16ª armata; tipi dei caccia di Kłuczewo e
   Chojna prima del 1990; reggimenti e tipi della 131ª divisione del TsGV; tipo del 727° BAP di Debrecen.
2. **Parol'**: data di arrivo nei reparti per tipo; quali reparti restavano col Kremniy nel 1983–89; nomi NATO delle
   antenne IFF; interrogatore degli spalleggiabili Igla-1/Igla.
3. **Regolamenti di coordinamento** tra aviazione e contraerea: testo del piano polacco-sovietico del 1969 (letto solo
   il riassunto), traduzioni CIA da *Voyennaya mysl'* sui corridoi `[CIA-MT]` (non lette: i PDF non si aprono da qui), FM 100-2-1
   e 100-2-3 (scansioni senza testo).
4. **Casi di fuoco amico sovietico 1983–89**: nessuno trovato (Afghanistan, esercitazioni, flotte).
5. **Bande radar**: P-19, P-40, 5N87, altimetri, radar navali (Top Sail, Big Net, Top Steer) e Buk sono **[B]**; il
   radar «Shmel'» dell'A-50 ha la banda in conflitto.
6. **SAM sovietici in RDT**: reparti contraerei fissi sovietici nel GSVG (difesa degli aeroporti) non trovati.
7. **Mimetiche**: schemi per reggimento e anno di MiG-23MLD e Su-24; colori ufficiali (codici delle vernici).
8. **Firme**: RCS di tutti i tipi salvo MiG-29 e Su-27 sono stime; nessun dato IR misurato.
9. **Carri per armata**: ripartizione T-64/T-72/T-80 nel GSVG per anno.
10. **Coordinamento artiglieria-aviazione** e cessate il fuoco nei corridoi.
11. **Fonti d'immagine**: le categorie di Commons indicate vanno verificate una per una (esistenza e licenza).

---

## 11. Bibliografia

| Sigla | Fonte | URL |
|---|---|---|
| `[CM-KREM]` | Crypto Museum, Kremnij-2 (frequenze, filtri, cambi di codice, Combat Tree) | https://www.cryptomuseum.com/radar/kremnij2/index.htm |
| `[ARM-IFF]` | Armada International, «Russian IADS Redux Part-5: Reset Password?» (2023), Kremnij e Parol' | https://www.armadainternational.com/2023/07/russian-air-force-iff-radar/ |
| `[MAF-PAROL]` | mil-airfields.de, Soviet IFF system Parol (solo estratti via ricerca; pagina non raggiungibile) | https://mil-airfields.de/equipment/soviet-russian-iff-parol.htm |
| `[WP-RUST]` | Wikipedia inglese, Mathias Rust | https://en.wikipedia.org/wiki/Mathias_Rust |
| `[ACW-RUST]` | Arms Control Wonk, «A Cessna-sized Hole in the Iron Curtain, Revisited» | https://www.armscontrolwonk.com/archive/604381/a-cessna-sized-hole-in-the-iron-curtain-revisited/ |
| `[KOM-U2]` | Kommersant, abbattimento dell'U-2 e del MiG-19 di Safronov | https://www.kommersant.ru/doc/4800294 |
| `[WP-SAFR]` | Wikipedia inglese, Sergei Safronov (fighter pilot) | https://en.wikipedia.org/wiki/Sergei_Safronov_(fighter_pilot) |
| `[WAW-EGY]` | Weapons and Warfare, difesa aerea egiziana nel 1973 (via ricerca; articolo esatto non verificato tra due URL) | https://weaponsandwarfare.com/?p=8153 ; https://weaponsandwarfare.com/?p=15306 |
| `[WC-PL69]` | Wilson Center Digital Archive, «Specific Plan for the Coordination of the Air Defense Forces of the Polish People's Republic and the Northern Group of Forces», 8 feb 1969 (riassunto) | https://digitalarchive.wilsoncenter.org/document/114595 |
| `[CIA-MT]` | CIA Reading Room, traduzioni di *Voyennaya mysl'* sui corridoi nel teatro occidentale (non lette) | https://www.cia.gov/readingroom/docs/1976-09-07.pdf |
| `[16VA-MI8]` | 16va.be, Mi-8 del GSVG, parte 4 (Mi-8SMV, PPA, MTPI; 292ª OVE REB) | https://16va.be/4.5_les_mi-8_part4_eng.html |
| `[16VA-RET]` | 16va.be, tabella del ritiro dei reparti dalla Germania | https://16va.be/tableau_retour_unites.htm |
| `[RUW-16VA]` | Wikipedia russa, 16-я воздушная армия | https://ru.wikipedia.org/wiki/16-я_воздушная_армия |
| `[WP-GSFG]` | Wikipedia inglese, Group of Soviet Forces in Germany | https://en.wikipedia.org/wiki/Group_of_Soviet_Forces_in_Germany |
| `[WP-37VA]` | Wikipedia inglese, 37th Air Army (contiene la 4ª armata in Polonia) | https://en.wikipedia.org/wiki/37th_Air_Army |
| `[WP-CGF]` | Wikipedia inglese, Central Group of Forces | https://en.wikipedia.org/wiki/Central_Group_of_Forces |
| `[WP-SGF]` | Wikipedia inglese, Southern Group of Forces | https://en.wikipedia.org/wiki/Southern_Group_of_Forces |
| `[DEW-LSK]` | Wikipedia tedesca, Luftstreitkräfte der NVA (inventario 1989; solo per la nota §3.4) | https://de.wikipedia.org/wiki/Luftstreitkräfte_der_NVA |
| `[HTK-M29]` | Hataka, set di colori MiG-29A/UB nel Patto (note sugli schemi) | https://bnamodelworld.com/hataka-hobby-htk-as105-acrylic-paint-mig-29a-ub-4-colour-scheme-in-warsaw-pact-6-x-17ml |
| `[AMIG-CW2]` | AMMO, «Cold War vol. 2: Soviet fighters & bombers» (colori di Su-17, MiG-27, Su-25) | https://www.scalemodelshop.co.uk/cold-war-vol-2-soviet-fighters-bombers-ammo-amig7239-p10349 |
| `[WP-A50]` | Wikipedia inglese, Beriev A-50 | https://en.wikipedia.org/wiki/Beriev_A-50 |
| `[WP-TU126]` | Wikipedia inglese, Tupolev Tu-126 | https://en.wikipedia.org/wiki/Tupolev_Tu-126 |
| `[WP-IL78]` | Wikipedia inglese, Ilyushin Il-78 | https://en.wikipedia.org/wiki/Ilyushin_Il-78 |
| `[GS-IL78]` | GlobalSecurity, Il-78 Midas | https://www.globalsecurity.org/military/world/russia/il-78.htm |
| `[AC-YAK28PP]` | Armedconflicts, Jak-28PP | https://origin.armedconflicts.com/topic/view/101969 |
| `[WP-S75]` | Wikipedia inglese, S-75 Dvina | https://en.wikipedia.org/wiki/S-75_Dvina |
| `[WP-S125]` | Wikipedia inglese, S-125 Neva/Pechora | https://en.wikipedia.org/wiki/S-125_Neva/Pechora |
| `[WP-KUB]` | Wikipedia inglese, 2K12 Kub | https://en.wikipedia.org/wiki/2K12_Kub |
| `[WP-2K22]` | Wikipedia inglese, 2K22 Tunguska | https://en.wikipedia.org/wiki/2K22_Tunguska |
| `[GS-S200]` | GlobalSecurity, S-200 program | https://www.globalsecurity.org/military/world/russia/s-200-program.htm |
| `[CSIS-S200]` | CSIS Missile Threat, S-200 (SA-5 Gammon) | https://missilethreat.csis.org/defsys/s-200-sa-5-gammon/ |
| `[MW-S200]` | Military Wiki, S-200 (missile) | https://military-history.fandom.com/wiki/S-200_(missile) |
| `[CSJ84]` | US Marine Corps Command and Staff College, studio del 1984 sulla contraerea sovietica (via GlobalSecurity) | https://www.globalsecurity.org/military/library/report/1984/CSJ.htm |
| `[FM-100-2-3]` | US Army, FM 100-2-3 *The Soviet Army: Troops, Organization and Equipment* (scansione) | https://irp.fas.org/doddir/army/fm100-2-3.pdf |
| `[SMP84]` | DoD, *Soviet Military Power 1984* (tavole a pubblico dominio) | https://irp.fas.org/dia/product/smp_84_ch3.htm |
| `[AW-MIG29]` | airwar.ru, MiG-29 (IFF, datalink; citato nel dossier 02) | vedi dossier 02 §9 |
| Commons | Wikimedia Commons, categorie per tipo (licenze da verificare file per file) | https://commons.wikimedia.org/ |
| Bundesarchiv | Bundesarchiv su Commons, serie Bild 183 (CC BY-SA 3.0 DE) | https://commons.wikimedia.org/wiki/Category:Images_from_the_German_Federal_Archive |
