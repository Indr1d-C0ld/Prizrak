# 07 — Meteo dinamico, scie di condensazione, scoperta visiva, termico e astronomia (dossier per «Prizrak»)

> Ambito: il tempo che fa nei tre teatri dal 1983 al 1989 e quello che il tempo fa a tutti: alle nubi e alla luce, alla
> scia dell'aereo, all'occhio dell'osservatore, all'immagine termica, al laser, alle bombe, al ghiaccio e alla difesa
> aerea NATO. Il meteo è simmetrico (visione §6, §7, §9): le stesse leggi valgono per il Prizrak e per chi lo caccia.
> Per ogni modello: fisica, numeri, versione calcolabile a passo fisso, casi di prova. Non rifà l'attenuazione radar da
> pioggia (dossier 06 §2.5), la trasmittanza IR di base e la portata degli IRST (dossier 06 §5.2–5.3): li richiama.
> Riusa e cita il dossier sul meteo marino del progetto gemello (`melchior-688/docs/ricerca/21_meteo_e_mare.md` e le sue
> note `21_note/`) per il generatore, la visibilità e la previsione d'epoca.
> Compilato: 30 ottobre 2026. Riferimenti alla visione: §6, §7, §9 di `docs/00_VISIONE.md`.

---

## 0. Convenzioni e avvertenze

**Unità.** SI: m, s, K (o °C per le temperature dell'aria), Pa (hPa nei testi), W/m², lux, cd/m². Distanze in km e quote
in m. Ora: **ora solare locale** quando si parla del ciclo diurno (mezzogiorno = Sole al meridiano).

**Confidenza** (accanto a ogni dato o formula, come nei dossier 01–06):
- **[A]** alta: formula classica verificata numericamente, rianalisi o misura ufficiale, oppure due fonti indipendenti
  concordi.
- **[M]** media: una sola fonte affidabile, oppure conoscenza consolidata non riletta per intero in questa sessione.
- **[B]** bassa: stima, fonte debole o di seconda mano, fonti in conflitto.

**STIMA** = valore proposto per il gioco, non dato storico. **CALCOLO** = numero ottenuto in questo dossier con le
formule indicate (script Python di verifica, non inclusi nel progetto); la confidenza è quella dei dati d'ingresso.

**Dati elaborati in questa sessione.**
- **ERA5** (rianalisi ECMWF, oraria, 1981–1990) scaricata via Open-Meteo per dieci punti dei teatri, come nel
  progetto gemello `[688-21]` §0. Variabili al suolo: temperatura, rugiada, umidità, nubi totali e per strato (basso,
  medio, alto), precipitazione, neve, vento, radiazione solare, temperatura del suolo `[ERA5]` `[OM]`.
- **IGRA2** (radiosondaggi NOAA NCEI) per sette stazioni, livelli standard 1981–1990: Meiningen (a 25 km dal varco di
  Fulda), Jægersborg (Copenaghen), Bodø, Murmansk, Ankara, Teheran-Mehrabad, Dhahran `[IGRA2]`. Servono per le
  temperature in quota, le correnti a getto e la climatologia delle scie. L'archivio ERA5 di Open-Meteo **non ha i
  livelli di pressione** per gli anni '80: verificato in questa sessione.

**Avvertenze sui dati.**
- ERA5 è una griglia di circa 31 km: smussa i minimi notturni nelle valli e i massimi di vento. Le nubi sono quelle del
  modello, non osservate. **Non dà la visibilità** né i temporali `[688-21]` §0 **[A]**.
- Le umidità dei radiosondaggi degli anni '80 a temperature sotto −40 °C sono poco affidabili; gli americani di norma
  non le riportavano `[AWS81]` §2.3 **[A]**. Le frequenze di scia "con l'umidità misurata" (§4.6) vanno lette con questo
  limite.
- Teheran ha pochi sondaggi negli anni della guerra con l'Iraq (40–50 per mese in dieci anni, quasi nessuno in gennaio) e
  valori di vento anomali: per l'Iran le tabelle in quota sono **[B]**.

**Sigle delle fonti** tra parentesi quadre, es. `[SCH96]`. Elenco con URL nella §10.2. I dossier interni sono `[D01]`
… `[D06]`; il progetto gemello è `[688-21]` (dossier) e `[688-NOTE]` (note A–D).

---

## 1. Sintesi

1. **L'Europa centrale d'inverno è grigia.** A Fulda in gennaio le nubi basse coprono 5/8 o più del cielo per il 65% delle
   ore (ERA5, CALCOLO); la CIA nel 1979 contava nubi a 300 m o meno per il 57% del tempo `[CIA79]`. Solo un quarto delle
   ore di giorno di gennaio è "utile" a un attacco a vista. Il Golfo e l'Iran in estate sono l'opposto: cielo sereno per
   il 90% delle ore, ma foschia, polvere e calore.
2. **Il tempo cambia a scala di giorni, non di minuti.** Un fronte ogni 5–6 giorni; un episodio di brutto tempo dura in
   mediana 5–8 h `[688-21]` §1. Fra un anno e l'altro però lo stesso mese cambia moltissimo: in gennaio la frequenza di
   "brutto tempo" in Germania va dal 20% all'80% secondo l'anno `[RAND-2401]`.
3. **La scia di condensazione segue una legge fisica semplice**, il criterio di Schmidt-Appleman `[SCH96]`. Si calcola
   in microsecondi da pressione, temperatura e umidità più un solo parametro del motore. Su Fulda in gennaio, a 9000 m,
   la scia del Prizrak si forma **anche in aria secca** nel 57% dei sondaggi (CALCOLO su `[IGRA2]`). In luglio lo
   strato delle scie sale sopra i 10,5 km.
4. **La scia rovina la stealth.** Una scia di 5 km si scopre a vista fino a 80 km; l'aereo senza scia a 9 km di quota è
   quasi invisibile dal suolo (CALCOLO, §4.5). Dagli anni '40 i piloti cambiavano quota per uscire dallo strato e
   guardavano nello specchietto `[PET93]` `[AWS81]`.
5. **L'occhio umano segue una legge di ricerca misurabile.** Il modello di Andrews (Lincoln Laboratory) dà la
   probabilità di avvistamento da area apparente, contrasto, visibilità e tempo `[AND89]`. Un pilota guidato da terra
   vede un caccia frontale a circa 3 km in foschia normale; senza aiuto meno di 1 km (CALCOLO).
6. **Il crossover termico è reale ma breve.** A 50°N in luglio, col cielo sereno, il tetto di un carro (acciaio) e l'erba
   hanno la stessa temperatura circa 2 h dopo l'alba; il contrasto resta sotto 1 K per circa mezz'ora (CALCOLO, §6.6). Di
   notte un mezzo spento da ore è quasi invisibile al termico; uno spento da poco brilla.
7. **Laser, TV e IR soffrono il tempo più del radar.** Nel 1991 un quarto degli attacchi assegnati agli F-117 fu
   annullato, soprattutto per maltempo; i piloti riferirono sensori IR, TV e laser degradati da nubi, foschia, fumo,
   polvere e perfino umidità alta `[GAO97]` **[A]**.
8. **La difesa aerea NATO a corto raggio era in parte di bel tempo.** Rapier ottico e Roland 1 erano diurni e di bel
   tempo; Blindfire e Roland 2 aggiungevano il radar `[WP-RAPIER]` `[WP-ROLAND]` `[D04]`. Lo Stinger chiede di vedere il
   bersaglio.
9. **La Luna conta per due ordini di grandezza.** Luna piena alta: 0,1–0,27 lux; stelle: 0,002 lux; coperto senza Luna:
   0,0001 lux `[SCHL]`. Sul fianco nord c'è la notte polare (Murmansk: 3/12–11/1, CALCOLO) e l'aurora, che nei casi
   forti illumina come la Luna piena `[IBC]`.
10. **Quasi tutto si pre-calcola.** Le tabelle di scia per teatro, la trasmittanza, l'illuminamento e le curve termiche
    dei materiali si calcolano prima della missione o una volta all'ora di gioco. Al passo fisso restano consultazioni
    di tabella e qualche esponenziale (§9.1).

---

## 2. Climatologia dei teatri

### 2.1 Fonti di dati scaricabili

| Fonte | Che cosa dà | Periodo e risoluzione | Accesso | Conf. |
|---|---|---|---|---|
| ERA5 (ECMWF/Copernicus) `[ERA5]` | rianalisi completa: suolo e 37 livelli di pressione; nubi per strato, vento, T, umidità, radiazione | 1940–oggi, oraria, ~31 km | Copernicus CDS (account gratuito) per i livelli in quota; Open-Meteo `[OM]` per il suolo senza account | [A] |
| IGRA2 (NOAA NCEI) `[IGRA2]` | radiosondaggi osservati: T, umidità, vento ai livelli standard e significativi | dal 1905 secondo stazione; 0 e 12 UTC | file di testo per stazione, liberi | [A] |
| RAND R-2401-AF (1980) `[RAND-2401]` | frequenze di plafond e visibilità per ora e mese in 17 località NATO, durate del brutto tempo, nubi per quota in 21 località, temporali, modello WETTA di scoperta visiva e IR | dati USAFETAC anni '40–'70 | DTIC ADA088549 (via Wayback) | [A] |
| CIA SR 79-10137C (1979) `[CIA79]` | percentuali di nubi a 300, 600 e 3000 m in Europa centrale per stagione | — | archive.org | [A] come documento |
| USAF AWS/TR-81/001 e AWS/TR-93/001 `[AWS81]` `[PET93]` | previsione delle scie: curve di Appleman, accuratezza, motori | 1953–1993 | DTIC (via Wayback) | [A] |
| GAO/NSIAD-97-134 `[GAO97]` | effetto del tempo sui sensori nella guerra del Golfo; climatologia dei plafond | 1991 | govinfo.gov | [A] |
| Progetto gemello `[688-21]` `[688-NOTE]` | metodo ERA5, generatore deterministico, visibilità, previsione 1989, nebbia | 1981–1990 | locale | [A] come metodo |
| Climatologie ICAO e militari di stazione (USAFETAC OCDS, schede climatiche) | plafond e visibilità per stazione | — | **non trovate online** in questa sessione | lacuna |

**Procedura consigliata** per i file dati del gioco **[A]** come metodo (`[688-21]` §0 lo ha già fatto per il mare):
1. un punto ERA5 per sotto-teatro, 1981–1990, oraria;
2. un radiosondaggio IGRA2 vicino per le quote; per l'Iran ERA5 sui livelli di pressione dal CDS (lacuna, §10.1);
3. statistiche mensili per ora (media, quantili, frequenze di soglia) esportate in JSON;
4. taratura del generatore (§3) su queste statistiche.

### 2.2 Europa centrale (Fulda, 50,55°N 9,70°E, 321 m)

ERA5 1981–1990, CALCOLO `[ERA5]`. "Nubi basse ≥ 5/8": frazione di ore con copertura bassa del 62,5% o più. "Utile":
ore 9–15 con nubi basse sotto 5/8 e senza pioggia. "Nebbia~": indice grezzo, UR ≥ 97% con vento < 3 m/s (STIMA, non
visibilità osservata).

| Mese | T media (°C) | Tmin/Tmax | UR (%) | Nubi tot. (%) | Basse/medie/alte (%) | Basse ≥ 5/8 | Sereno < 2/8 | Ore con pioggia | Neve | mm/mese | Vento (m/s) | Nebbia~ | Utile di giorno |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | −0,7 | −2,9/1,3 | 90 | 82 | 69/36/36 | 0,65 | 0,09 | 0,23 | 0,09 | 91 | 3,8 | 0,07 | 0,26 |
| 2 | −0,7 | −3,6/2,1 | 84 | 72 | 55/34/35 | 0,51 | 0,19 | 0,16 | 0,07 | 59 | 3,5 | 0,05 | 0,39 |
| 3 | 4,0 | 1,0/7,1 | 80 | 73 | 52/38/41 | 0,46 | 0,16 | 0,22 | 0,03 | 86 | 3,6 | 0,03 | 0,34 |
| 4 | 7,6 | 3,6/11,5 | 74 | 70 | 40/36/42 | 0,33 | 0,17 | 0,18 | 0,01 | 71 | 3,1 | 0,02 | 0,45 |
| 5 | 12,6 | 8,1/16,8 | 73 | 65 | 32/35/41 | 0,24 | 0,22 | 0,20 | 0 | 100 | 2,8 | 0,03 | 0,51 |
| 6 | 14,9 | 10,8/18,8 | 76 | 69 | 38/35/39 | 0,29 | 0,15 | 0,19 | 0 | 87 | 2,9 | 0,03 | 0,43 |
| 7 | 17,3 | 12,8/21,6 | 73 | 62 | 32/28/34 | 0,24 | 0,21 | 0,14 | 0 | 78 | 2,8 | 0,01 | 0,55 |
| 8 | 17,0 | 12,6/21,4 | 75 | 62 | 31/29/36 | 0,23 | 0,22 | 0,14 | 0 | 79 | 2,7 | 0,04 | 0,57 |
| 9 | 13,4 | 9,7/17,4 | 81 | 71 | 44/31/40 | 0,36 | 0,17 | 0,16 | 0 | 75 | 3,0 | 0,06 | 0,47 |
| 10 | 9,3 | 6,4/12,5 | 86 | 73 | 52/29/40 | 0,47 | 0,15 | 0,15 | 0 | 77 | 3,4 | 0,07 | 0,41 |
| 11 | 3,7 | 1,5/5,9 | 88 | 79 | 63/32/38 | 0,59 | 0,11 | 0,17 | 0,03 | 70 | 3,4 | 0,09 | 0,34 |
| 12 | 1,4 | −0,4/3,1 | 90 | 84 | 69/36/43 | 0,67 | 0,08 | 0,20 | 0,06 | 90 | 3,5 | 0,09 | 0,29 |

**Controlli incrociati con le fonti d'epoca.**
- **CIA 1979** `[CIA79]` **[A]**, percentuale del tempo con nubi a o sotto una quota, Europa centrale:

  | Mese | ≤ 300 m | ≤ 600 m | ≤ 3000 m |
  |---|---|---|---|
  | gennaio | 57 | 63 | 92 |
  | aprile | 24 | 41 | 86 |
  | luglio | 29 | 37 | 72 |
  | ottobre | 42 | 54 | 83 |

  Il documento aggiunge che con plafond a 300 m o meno partecipano solo gli aerei ognitempo; sopra 3000 m le operazioni
  non hanno impedimenti. I numeri a 300 m sembrano alti rispetto alle altre fonti (sotto): la definizione esatta non è
  data (lacuna).
- **RAND 1980, Francoforte** (dati anni '30, ore 7, 13, 19) `[RAND-2401]` tab. 8 **[A]**: più di 5/10 di nubi sotto
  1500 m (5000 ft) nel 66% dei casi in gennaio e nel 25% in luglio. ERA5 a Fulda dà 65% e 24% per le nubi basse
  ≥ 5/8: **concordano** (CALCOLO).
- **RAND, brutto tempo in gennaio** (plafond < 150 m o visibilità < 6,4 km) a Wiesbaden, Berlino, Francoforte,
  Heidelberg e Bitburg, 1947–1970: media 0,42–0,47, deviazione standard 0,12–0,16 fra gli anni; minimo 0,18, massimo
  0,85 `[RAND-2401]` tab. 2 **[A]**. Un anno "cattivo" lo è in tutta la Germania insieme.
- **Durate** `[RAND-2401]` §II.6 **[A]**: le probabilità di persistenza del brutto tempo sono date per Berlino, Bitburg e
  Heidelberg (curve non leggibili nella copia; lacuna sui valori).
- **Temporali**, Germania settentrionale `[RAND-2401]` §II.10 **[A]**: meno di mezzo giorno di temporale al mese da
  novembre a febbraio; circa **5 giorni in luglio**, il mese di picco, di solito nel primo pomeriggio. Anche nell'ora di
  picco la probabilità di un temporale entro 20 km da un punto supera di poco l'1%.
- **Confronto mondiale** `[GAO97]` **[A]**: plafond ≤ 900 m (3000 ft) per il 9% del tempo a Baghdad, 17% a Beirut, 33%
  a Osan (Corea), **64% a San Pietroburgo**. L'Europa del nord-est è fra i posti peggiori per l'attacco a vista.

**Fenomeni tipici [M]** (conoscenza meteorologica consolidata, `[RAND-2401]` per le frequenze):
- **Inverno anticiclonico**: inversione e strato di nubi basse (stratocumuli o strato, "Hochnebel") che resta per giorni;
  sopra, cielo sereno e scia probabile. Sotto, grigio e visibilità di 2–8 km.
- **Nebbia di radiazione** nelle valli (Fulda, Werra, Meno) dopo notti serene di autunno e inverno, che si dissolve a
  metà mattina o resta tutto il giorno a dicembre.
- **Estate**: cumuli dal mattino, temporali nel pomeriggio; aria più fosca che d'inverno.

### 2.3 Danimarca e Baltico occidentale (Karup, 56,30°N 9,12°E)

ERA5 1981–1990, CALCOLO `[ERA5]`. Stesse colonne della §2.2, ridotte.

| Mese | T media | UR | Basse ≥ 5/8 | Sereno < 2/8 | Ore con pioggia | Neve | Vento | Utile di giorno |
|---|---|---|---|---|---|---|---|---|
| 1 | 0,2 | 89 | 0,55 | 0,11 | 0,15 | 0,07 | 5,3 | 0,39 |
| 4 | 5,9 | 77 | 0,34 | 0,20 | 0,12 | 0,01 | 4,1 | 0,49 |
| 7 | 15,6 | 77 | 0,26 | 0,18 | 0,12 | 0 | 4,3 | 0,51 |
| 10 | 9,3 | 85 | 0,41 | 0,11 | 0,16 | 0 | 4,9 | 0,45 |

- Più vento e meno nubi basse della Germania in inverno, perché il mare scalda l'aria; più vento tutto l'anno.
- Nebbia marina di primavera sul mare freddo e temporali estivi sulle coste: `[688-21]` §3.1 (Baltico SW) **[A]**.

### 2.4 Fianco nord: Norvegia e Kola

ERA5 1981–1990, CALCOLO `[ERA5]`.

| Punto | Mese | T media (°C) | Tmin/Tmax | Basse ≥ 5/8 | Sereno < 2/8 | Ore con precip. | Neve | Utile di giorno |
|---|---|---|---|---|---|---|---|---|
| Bodø (67,3°N, costa) | 1 | −4,7 | −7,3/−2,4 | 0,35 | 0,05 | 0,30 | 0,20 | 0,51 |
| | 7 | 13,3 | 10,3/15,6 | 0,46 | 0,06 | 0,27 | 0 | 0,35 |
| Bardufoss (69,1°N, interno) | 1 | −9,1 | −12,5/−6,2 | 0,51 | 0,11 | 0,21 | 0,24 | 0,44 |
| | 7 | 13,8 | 10,2/16,7 | 0,53 | 0,08 | 0,28 | 0 | 0,33 |
| Murmansk (69,0°N, Kola) | 1 | −12,8 | −16,0/−9,7 | 0,59 | 0,06 | 0,08 | 0,21 | 0,38 |
| | 4 | −1,1 | −5,4/2,2 | 0,44 | 0,13 | 0,09 | 0,19 | 0,42 |
| | 7 | 13,0 | 8,8/16,5 | 0,44 | 0,14 | 0,13 | 0 | 0,43 |
| | 10 | 1,7 | −0,5/3,5 | 0,56 | 0,10 | 0,13 | 0,13 | 0,40 |

- La costa norvegese è piovosa tutto l'anno (Bodø: 110–165 mm/mese da settembre a febbraio); Kola è più secca ma più
  coperta e fredda (CALCOLO).
- L'"utile di giorno" d'inverno è teorico: a 69°N c'è la notte polare (§8.4).
- **Polar low**: minimi piccoli e violenti da ottobre ad aprile, rovesci di neve e vento sui 20 m/s; mai previsti nel
  1989 `[688-21]` §3.3 **[A]**.
- Nebbia d'avvezione estiva sul mare e fumo di mare d'inverno vicino alle coste: `[688-21]` §3.1 **[A]**.

### 2.5 Fianco sud: Turchia, Mar Nero, Iran e Golfo

ERA5 1981–1990, CALCOLO `[ERA5]`.

| Punto | Mese | T media | Tmin/Tmax | UR | Basse ≥ 5/8 | Sereno < 2/8 | Ore con precip. | Utile di giorno | Escursione del suolo 0–7 cm (K) |
|---|---|---|---|---|---|---|---|---|---|
| Samsun (costa Mar Nero) | 1 | 6,6 | 3,9/9,6 | 77 | 0,29 | 0,19 | 0,19 | 0,62 | 2,8 |
| | 7 | 22,8 | 19,2/26,1 | 80 | 0,15 | 0,42 | 0,10 | 0,72 | 5,1 |
| Erzurum (1874 m, Anatolia orientale) | 1 | −6,1 | −10,8/−1,1 | 77 | 0,43 | 0,20 | 0,09 | 0,52 | 0,3 (neve) |
| | 7 | 17,9 | 11,5/24,5 | 68 | 0,25 | 0,41 | 0,08 | 0,74 | 10,6 |
| Adana (pianura, base di Incirlik) | 1 | 8,0 | 4,2/12,6 | 71 | 0,21 | 0,37 | 0,16 | 0,75 | 5,8 |
| | 7 | 28,0 | 22,9/34,2 | 69 | 0,10 | 0,66 | 0,01 | 0,92 | 11,3 |
| Teheran (1188 m) | 1 | −1,0 | −6,4/4,8 | 60 | 0,07 | 0,48 | 0,11 | 0,86 | 3,2 |
| | 7 | 29,6 | 23,1/34,9 | 27 | 0 | 0,88 | 0,01 | 0,98 | 19,9 |
| Bushehr (Golfo) | 1 | 14,2 | 10,5/18,1 | 76 | 0,05 | 0,53 | 0,07 | 0,89 | 7,7 |
| | 7 | 34,5 | 29,2/40,3 | 47 | 0 | 0,93 | 0 | 1,00 | 17,7 |

- **Anatolia orientale d'inverno**: neve al suolo per mesi, nubi basse frequenti, aria molto fredda; le montagne
  (oltre 3000 m) fanno onde orografiche e turbolenza (§3.5).
- **Iran e Golfo in estate**: cielo quasi sempre sereno, aria secca all'interno e umida sul Golfo (UR 40–50% a 34 °C,
  rugiada 20 °C a Bushehr in luglio: CALCOLO). L'umidità del Golfo degrada molto la banda 8–12 µm `[D06]` §5.2.
- **Shamal**: vento da nord-ovest su Iraq e Golfo, d'estate (giugno–settembre) quasi permanente con episodi di 3–5
  giorni; solleva polvere che riduce la visibilità fino a circa 1 km `[SHAMAL]` **[M]**. Frequenze per mese: lacuna.
- **Il Golfo nel 1991**: la peggiore stagione invernale in 14 anni; nubi oltre il 25% in 31 giorni su 43 e oltre il
  75% in 9 `[GAO97]` **[A]**. Utile come scenario "inverno cattivo" sul fianco sud.

### 2.6 In quota: temperature, getto, tropopausa

IGRA2 1981–1990, CALCOLO `[IGRA2]`. Temperatura media (°C) ai livelli standard.

| Stazione | Mese | 850 hPa (~1,5 km) | 700 (~3 km) | 500 (~5,5 km) | 300 (~9 km) | 250 (~10,4 km) | 200 (~11,8 km) |
|---|---|---|---|---|---|---|---|
| Meiningen (Fulda) | 1 | −3,7 | −10,9 | −26,5 | −51,2 | −57,2 | −59,6 |
| | 7 | 9,5 | 1,0 | −14,3 | −41,2 | −49,3 | −52,8 |
| Jægersborg (DK) | 1 | −4,9 | −12,7 | −28,9 | −52,1 | −57,0 | −58,8 |
| | 7 | 7,8 | −0,3 | −16,0 | −42,4 | −49,2 | −50,2 |
| Bodø | 1 | −8,9 | −17,5 | −33,8 | −56,0 | −60,1 | −61,4 |
| | 7 | 4,1 | −3,5 | −18,6 | −44,5 | −48,7 | −45,7 |
| Murmansk | 1 | −12,3 | −20,6 | −35,9 | −57,8 | −61,6 | −62,8 |
| | 7 | 5,0 | −2,6 | −17,7 | −43,9 | −49,5 | −47,2 |
| Ankara | 1 | −1,2 | −7,8 | −23,9 | −50,2 | −55,9 | −57,3 |
| | 7 | 18,3 | 6,3 | −9,6 | −33,3 | −39,3 | −46,3 |
| Dhahran (Golfo) | 1 | 10,5 | 2,8 | −13,2 | −38,3 | −45,9 | −53,9 |
| | 7 | 30,0 | 16,5 | −3,8 | −26,8 | −36,5 | −48,1 |

- In estate a Bodø e Murmansk la temperatura risale da 250 a 200 hPa: si è già nella stratosfera (tropopausa a circa
  10–11 km). A Dhahran in luglio la temperatura scende ancora a 200 hPa (CALCOLO): la tropopausa tropicale sta sopra i 15 km
  **[M]** (conoscenza consolidata).
- **Corrente a getto**: vento massimo fra 300 e 200 hPa, mediana e 90° percentile (m/s), CALCOLO `[IGRA2]`:

  | Stazione | gen | apr | lug | ott |
  |---|---|---|---|---|
  | Meiningen | 28 / 50 | 22 / 40 | 24 / 42 | 25 / 46 |
  | Jægersborg | 28 / 52 | 22 / 39 | 21 / 40 | 28 / 52 |
  | Bodø | 23 / 49 | 21 / 44 | 19 / 39 | 26 / 52 |
  | Murmansk | 20 / 42 | 22 / 40 | 19 / 36 | 23 / 46 |
  | Ankara | 28 / 47 | 24 / 42 | 32 / 49 | 21 / 36 |
  | Dhahran | **55 / 68** | 39 / 59 | 10 / 16 | 25 / 39 |

  Sul Golfo d'inverno passa la **corrente a getto subtropicale**, forte e regolare (mediana 55 m/s a gennaio); d'estate
  sparisce. In Europa il getto polare è più debole in media ma più variabile.
- **Umidità in quota**: in Europa l'aria a 9–12 km è **sovrassatura rispetto al ghiaccio** per circa il 13–15% del
  tempo di volo (misure MOZAIC sugli aerei di linea, 1995–1997) `[GIE99]` `[SCH05]` **[A]**. Serve per la persistenza
  delle scie (§4.4).

### 2.7 Strati di nubi: generi e quote tipiche

Quote degli "stadi" del WMO alle medie latitudini **[A]** `[WMO-CA]`: basse dal suolo a 2 km; medie 2–7 km; alte
5–13 km. Ai tropici gli stadi medio e alto salgono (alte fino a 18 km); alle latitudini polari scendono (alte 3–8 km).

| Genere | Base tipica | Cima tipica | Dove e quando nei teatri | Conf. |
|---|---|---|---|---|
| Strato (St), nebbia sollevata | 0–600 m | 300–1500 m | inverno anticiclonico in Europa centrale; coste in estate | [M] |
| Stratocumulo (Sc) | 500–1500 m | 1–2,5 km | il più frequente in Europa d'inverno | [M] |
| Cumulo (Cu) | 600–1500 m (secondo l'umidità) | 1,5–4 km | giorni estivi; aria fredda dopo un fronte | [M] |
| Cumulonembo (Cb) | 500–1500 m | 8–12 km, fino alla tropopausa | temporali estivi; fronti freddi; montagne di Turchia e Iran in primavera | [M] |
| Nembostrato (Ns) | 300–1000 m | 3–6 km | fronti caldi e occlusi: pioggia o neve per ore | [M] |
| Altostrato / altocumulo (As, Ac) | 2–5 km | 3–7 km | davanti ai fronti caldi | [M] |
| Cirri (Ci, Cs, Cc) | 6–10 km | 8–12 km | davanti ai fronti; vicino al getto; scie persistenti | [M] |

Generi e stadi: `[WMO-CA]`; basi e cime: conoscenza meteorologica consolidata, non da un'unica tabella **[M]**.

### 2.8 Giorni e ore utili al volo

"Utile di giorno" (ERA5, CALCOLO): frazione delle ore 9–15 con nubi basse < 5/8 e senza pioggia. Indicatore per
l'attacco a vista con armi TV o laser a media quota, non per il volo strumentale.

| Teatro (punto) | gen | apr | lug | ott |
|---|---|---|---|---|
| Fulda | 0,26 | 0,45 | 0,55 | 0,41 |
| Karup | 0,39 | 0,49 | 0,51 | 0,45 |
| Bardufoss | 0,44* | 0,49 | 0,33 | 0,43 |
| Murmansk | 0,38* | 0,42 | 0,43 | 0,40 |
| Samsun | 0,62 | 0,62 | 0,72 | 0,57 |
| Erzurum | 0,52 | 0,56 | 0,74 | 0,65 |
| Teheran | 0,86 | 0,84 | 0,98 | 0,89 |
| Bushehr | 0,89 | 0,98 | 1,00 | 1,00 |

\* senza luce: notte polare (§8.4).

- **Confronto storico**: il manuale del 1979 della CIA giudicava che solo Su-24 e Tu-22M potessero attaccare a bassa
  quota con poca visibilità; gli altri aerei del Patto chiedevano plafond di qualche migliaio di metri e visibilità oltre
  1,5 km. Per questo un'operazione aerea di più giorni chiedeva **più giorni consecutivi di bel tempo** `[CIA79]`
  **[A]**. Il Prizrak, con radar di inseguimento del terreno e navigazione autonoma (`[D02]`), sta nella prima classe.
- **Minimi meteo dei piloti sovietici** (base delle nubi/visibilità, da 600 m/6 km a 60 m/0,6 km): `[D05]` §4.3.
- **Condizioni semplici e difficili** (ПМУ, СМУ) per la classe del pilota: `[D05]` §4.1.

---

## 3. Modello di meteo dinamico

### 3.1 Base: il generatore del progetto gemello

Il progetto 688 ha già un generatore deterministico, tarato su ERA5, con previsione d'epoca `[688-21]` §4–§5
`[688-NOTE]` A §7–§8. Qui si propone di **riusarlo** e di aggiungere le grandezze che servono a un aereo: profilo
verticale, strati di nubi, turbolenza, ghiaccio, scie.

Principi ripresi **[A]** come metodo (`[688-21]` §2, §4):
- **un solo stato fisico** da cui derivano tutte le grandezze visibili; niente dadi separati per nubi, pioggia e
  visibilità;
- **seme** = hash(teatro, data, missione); un generatore casuale per ogni processo;
- **passo di 1 h** per lo stato sinottico, interpolato al passo del motore;
- **regimi sinottici** semi-markoviani (anticiclone → prefrontale → settore caldo → fronte freddo → postfrontale), con
  durate gamma; ciclo di 5–6 giorni nelle medie latitudini;
- anomalie AR(1) con tempo di memoria di 15–25 h; eventi rari come processi di Poisson;
- **vincoli di coerenza** sempre attivi: cielo sereno → niente precipitazione; nebbia e vento forte si escludono; la
  pressione scende prima del fronte.

### 3.2 Stato meteo per un simulatore di volo [proposta]

| Grandezza | Unità | Come si ottiene | Conf. del legame |
|---|---|---|---|
| Profilo T(z), UR(z) | K, % | profilo medio del mese e dell'ora (IGRA2, ERA5) + anomalia del regime (fronte freddo: −2…−6 K nei bassi strati) + AR(1) | [A] dati, [B] anomalie |
| Vento per quota | m/s, gradi | 10 m (ERA5), 850, 500, 300, 250, 200 hPa (IGRA2); getto come massimo fra 300 e 200 hPa (§2.6) | [A] dati |
| Strati di nubi (fino a 4) | base, cima (m), copertura (ottavi), genere | dal regime (§3.3); basi legate alla rugiada; nessuno strato dove UR < 70–80% | [M] |
| Precipitazione | mm/h, tipo | intensità gamma per regime; neve sotto lo zero termico + 300 m (STIMA) | [M] |
| Zero termico | m | dal profilo T | [A] |
| Visibilità al suolo e per strato | m | Koschmieder con estinzione di nebbia, pioggia, neve, aerosol `[688-NOTE]` A §6.6 | [A] fisica |
| Celle temporalesche | posizione, raggio, cima, età | processo di Poisson per regime e ora; vita della cella 30–60 min, sistemi multicella per ore (STIMA) | [B] |
| Turbolenza | σ_w (m/s), scala L (m) | MIL-F-8785C dal vento al suolo e dalla quota (§3.5) | [A] modello |
| Ghiaccio | indice 0–4 | nubi con acqua sopraffusa fra 0 e −15 °C (§3.6) | [M] |
| Strato delle scie | base, cima (m) | criterio di Schmidt-Appleman sul profilo (§4) | [A] fisica |
| Fumo e polvere | estinzione (1/km) per cella | sorgenti da esplosioni e incendi (§7.1), trasportate dal vento | [B] |

**Struttura spaziale [proposta]**: un fronte è una linea che si muove a 8–15 m/s (circa 30–50 km/h) **[M]**, con fascia
di nubi e pioggia larga 100–300 km davanti a un fronte caldo e 20–100 km lungo un fronte freddo **[M]** (conoscenza
sinottica consolidata). Nel riquadro di missione (centinaia di km) basta un campo 2D di parametri per cella di 10–20 km,
aggiornato ogni ora e interpolato.

### 3.3 Strati di nubi per regime [proposta]

| Regime | Strati tipici (dal basso) | Visibilità | Note di gioco |
|---|---|---|---|
| Anticiclone d'inverno | St o Sc 0–1,5 km, 6–8/8, sotto un'inversione; sopra sereno | 2–8 km sotto, oltre 50 km sopra | sotto lo strato grigio uniforme; sopra cielo sereno e scie probabili (§4.6) |
| Anticiclone d'estate | Cu 1–3 km, 1–4/8, dal mattino; foschia | 10–25 km | termiche e turbolenza moderata nel pomeriggio |
| Prefrontale (fronte caldo) | Ci 8–11 km → Cs → As 3–6 km → Ns 0,5–5 km | da 30 km a 3 km col passare delle ore | scie persistenti nei cirri che arrivano; ghiaccio in As e Ns |
| Settore caldo | St e Sc 0,2–1,5 km, pioviggine | 2–8 km | plafond basso: attacco a vista impossibile |
| Fronte freddo | linea di Cb con basi a 0,5–1 km e cime a 8–12 km; raffiche | < 1 km sotto i rovesci | turbolenza forte, ghiaccio, fulmini; il radar vede la pioggia (`[D06]` §2.5, §3.1) |
| Postfrontale | Cu e Cb sparsi, rovesci; aria limpida | 30–60 km fra i rovesci | ottima scoperta visiva: anche per il nemico |
| Fianco nord, aria artica | Cu e Cb di neve sul mare, sereno all'interno; polar low | < 1 km nei rovesci di neve | |
| Golfo d'estate | sereno; foschia e polvere | 3–10 km, < 1 km nello shamal forte | umidità del Golfo: IR 8–12 µm degradato |

Quote dalla §2.7 **[M]**; visibilità **STIMA [B]** ancorate a `[688-21]` §4 e `[688-NOTE]` A §6.6.

### 3.4 Evoluzione nella giornata

- **Cumuli**: nascono quando il suolo scaldato porta l'aria alla "temperatura convettiva", di solito 2–4 h dopo l'alba
  in estate; si dissolvono verso il tramonto **[M]**.
- **Temporali estivi**: picco nel primo pomeriggio in Germania settentrionale `[RAND-2401]` **[A]**; in mare il massimo
  è fra le 00 e le 09, sotto i monti fra le 14 e le 20 `[688-21]` §3.4 **[M]**.
- **Nebbia di radiazione**: si forma dopo mezzanotte nelle notti serene con vento debole; si dissolve 1–3 h dopo l'alba
  `[688-21]` §3.4 **[M]**. Nelle valli tedesche d'inverno può restare tutto il giorno **[M]**.
- **Strato invernale sotto inversione**: quasi senza ciclo diurno; si apre solo con un cambio di massa d'aria **[M]**.
- **Vento al suolo**: minimo di notte, massimo nel primo pomeriggio sulla terraferma **[M]**.
- **Temperatura**: minimo all'alba, massimo verso le 14–15 solari; escursione di 4–13 K secondo nubi e stagione
  (ERA5, §2.2–2.5); la griglia ERA5 la sottostima nelle valli **[M]**.

### 3.5 Turbolenza

**Bassa quota (sotto 305 m), MIL-F-8785C** (forma di Dryden) **[A]** `[MIL-8785C]`:
- intensità verticale `σ_w = 0,1 · W20`, con W20 il vento a 6 m (20 ft);
- `σ_u = σ_v = σ_w / (0,177 + 0,000823 · h)^0,4`, h in piedi;
- scale: `L_w = h`; `L_u = L_v = h / (0,177 + 0,000823 · h)^1,2` (piedi);
- livelli di W20 usati di solito: leggera 15 kt (7,7 m/s), moderata 30 kt (15 m/s), forte 45 kt (23 m/s) **[A]**;
- filtro verticale: `H_w(s) = σ_w · sqrt(L_w/(π V)) · (1 + √3 · (L_w/V) s) / (1 + (L_w/V) s)²`, V velocità vera.

CALCOLO: a 100 m con W20 = 15 m/s, `σ_w` = 1,5 m/s e `L_w` = 100 m; a 250 m/s la scala dei colpi è L/V = 0,4 s,
cioè scossoni a 0,4–2,5 Hz. A 60 m le raffiche sono più brevi e più frequenti.

**Sopra 600 m (2000 ft)**: intensità da una tabella quota–probabilità di superamento, scala di 530 m (1750 ft) nella
forma di Dryden **[M]** `[MIL-8785C]` (tabella non riletta in questa sessione).

**Fonti fisiche di turbolenza da modellare** **[M]** (conoscenza consolidata):
- **meccanica** sopra terreno rugoso e con vento forte (la formula sopra);
- **convettiva**: termiche nei pomeriggi estivi, forte sotto i Cu congesti e nei Cb;
- **in aria chiara (CAT)** vicino al getto e nelle forti variazioni del vento con la quota; frequenza di episodi moderati
  di qualche percento del tempo alle quote di crociera **[B]**;
- **onde orografiche** sottovento a Alpi Scandinave, Kola, Anatolia, Zagros: lunghezza d'onda 5–25 km, velocità
  verticali di qualche m/s, rotori turbolenti sotto le creste **[M]**.

### 3.6 Ghiaccio sull'aereo

- **Dove**: nubi con goccioline sopraffuse. Il ghiaccio significativo è raro se la cima della nube è sotto −15 °C; i casi
  più frequenti e più forti sono fra 0 e −12 °C `[EUMET-ICE]` **[M]**. Le gocce sopraffuse grandi (pioggia gelata) sono
  le più pericolose, di solito davanti ai fronti caldi `[EUMET-ICE]` **[M]**.
- **Classi d'intensità** per contenuto d'acqua liquida sopraffusa (LWC): traccia 0–0,1 g/m³; leggera 0,1–0,6; moderata
  0,6–1,2; forte oltre 1,2 `[AMS-ICE]` **[M]**. Definizioni operative (traccia, leggera, moderata, forte) secondo il
  ritmo di accumulo rispetto ai sistemi antighiaccio `[FAA-AIM]` **[M]**.
- **Accumulo** per unità di superficie frontale: `dm/dt = E · LWC · V`, E efficienza di cattura (0,1–0,9 secondo il
  raggio del bordo e le gocce) **[A]** fisica. CALCOLO: LWC 0,5 g/m³, V = 150 m/s, E = 0,5 → 37 g/m²/s, circa 2,5 mm
  di ghiaccio al minuto sul bordo d'attacco.
- **Riscaldamento cinetico**: la superficie si scalda di `ΔT = r · V² / (2 c_p)`, r ≈ 0,85 **[A]**. CALCOLO: +9,5 K a
  150 m/s, +17 K a 200 m/s, +26 K a 250 m/s. Un aereo veloce ghiaccia solo se l'aria è abbastanza fredda **e** ricca
  d'acqua: il ghiaccio conta soprattutto in decollo, atterraggio, attesa e per le prese d'aria a bassa velocità.
- **Effetto sulla RCS** di un velo di ghiaccio sui bordi e sui materiali assorbenti: **nessun dato** (lacuna).

### 3.7 Temporali

- Frequenze: §2.2 (Germania: ~5 giorni in luglio) `[RAND-2401]`; Baltico 6–12 giorni d'estate `[688-21]` §3.3.
- Una cella: base 0,5–1,5 km, cima 8–12 km, diametro 5–20 km, vita 30–60 min; i sistemi multicella e le linee di
  groppo durano ore **[M]**.
- Effetti: turbolenza forte e grandine; ghiaccio; fulmini (lampi che accecano i visori notturni e la TV a bassa
  luminosità, §7.2); pioggia che il radar vede e che attenua `[D06]` §2.5; rumore radio **[M]**.
- Regola dei piloti: stare 10–20 nm (20–40 km) fuori dalle celle `[688-21]` §6.2 **[M]**.

### 3.8 Previsione nel briefing

**Qualità d'epoca.** La previsione utile di ECMWF arrivava a circa 5 giorni nei primi anni '80; nel 2017 il Met Office
scriveva che la previsione a 4 giorni di oggi valeva quella a 1 giorno di 30 anni prima `[688-NOTE]` A §8.1 **[A]**. La
Great Storm del 15–16 ottobre 1987 fu un errore celebre **[A]**.

**Modello d'errore [proposta]**: come in `[688-21]` §5.1, la previsione è il generatore stesso con una perturbazione
che cresce con l'orizzonte. Valori per l'aria, STIMA **[B]** salvo dove indicato:

| Orizzonte | Fase dei fronti | T in quota | Base delle nubi | Visibilità | Strato delle scie | Vento in quota |
|---|---|---|---|---|---|---|
| 6 h | ±1 h | σ 1 K | ±1 classe nel 20% dei casi | ±1 classe nel 25% | ±150 m | σ 3 m/s |
| 12 h | ±2 h | σ 1,5 K | ±1 classe nel 30% | ±1 classe nel 35% | ±250 m | σ 4 m/s |
| 24 h | ±4 h | σ 2 K | ±1 classe nel 40% | ±1 classe nel 45% | ±300 m | σ 5 m/s |

- L'errore sullo strato delle scie viene dall'errore sulla temperatura: con un gradiente di 6,5–7 K/km, 2 K valgono
  circa 300 m (CALCOLO).
- **Accuratezza storica della previsione delle scie** `[AWS81]` **[A]**: col diagramma di Appleman e temperature da
  radiosonda, circa 85% di previsioni giuste nella zona "sì" e 95% nella zona "no". Nella zona "possibile" le scie si
  formarono nel 55–69%, 41–54% e 30–34% dei casi per le sottozone 0–60%, 60–90%, 90–100% di umidità richiesta.
- **Sopra i 12 km (40 000 ft)**, 1990–91: il metodo di Appleman prevedeva il 95% delle scie avvenute ma con il 27% di
  falsi allarmi; il modello AFGWC ne prevedeva il 64% `[PET93]` **[A]**.
- **Mai nella previsione**: singoli temporali, polar low, banchi di nebbia precisi (solo "possibili banchi")
  `[688-21]` §5.1 **[A]** come prassi.

**Lessico sovietico per il briefing [M]** (termini aeronautici russi correnti): метеоусловия (condizioni meteo); ПМУ e СМУ
(condizioni semplici e difficili, `[D05]`); НГО e ВГО (base e cima delle nubi); видимость (visibilità); обледенение
(ghiaccio); болтанка (turbolenza); грозы (temporali); ветер на высоте (vento in quota); инверсионный след (scia di
condensazione). La ricognizione meteo prima dell'attacco era un compito previsto nell'operazione aerea `[CIA79]` `[D05]`
**[A]**.

---

## 4. Scie di condensazione

### 4.1 Criterio di Schmidt-Appleman

Il gas di scarico porta acqua e calore. Mescolandosi con l'aria ambiente, temperatura e pressione parziale del vapore
seguono una **retta** nel piano (T, e). Se la retta tocca la curva di saturazione **sull'acqua liquida**, si formano
goccioline che gelano subito: nasce la scia `[SCH96]` `[SCH05]` **[A]**. La teoria è di Schmidt (1941) e Appleman
(1953); Schumann (1996) l'ha riesaminata e verificata con misure in volo `[SCH96]` **[A]**.

**Pendenza della retta di mescolamento** `[SCH96]` `[SCH05]` **[A]**:

    G = EI_H2O · c_p · p / (ε · Q · (1 − η))      [Pa/K]

- `EI_H2O` = 1,23–1,25 kg di acqua per kg di cherosene; `Q` = 43,2 MJ/kg; `c_p` = 1004 J/(kg·K); `ε` = 0,622 (rapporto
  delle masse molari di acqua e aria); `p` pressione ambiente (Pa) **[A]**.
- `η` = rendimento propulsivo complessivo dell'aereo in quel momento (§4.2). Più alto η, più freddo lo scarico, più
  facile la scia `[SCH05]` **[A]**.

**Soglia a saturazione liquida** (aria satura, UR = 100%): la temperatura `T_LM` dove la curva `e_L(T)` ha pendenza G.
Approssimazione di Schumann, G in Pa/K, risultato in °C `[SCH96]` **[A]**:

    T_LM = −46,46 + 9,43 · ln(G − 0,053) + 0,72 · [ln(G − 0,053)]²

Verifica CALCOLO: scarto massimo 0,04 K rispetto alla soluzione esatta fra 200 e 400 hPa.

**Soglia per un'umidità U < 1** (UR sull'acqua liquida, 0–1): `T_LC` risolve **[A]** `[SCH96]`:

    e_L(T_LM) − G · (T_LM − T_LC) = U · e_L(T_LC)

Si risolve con 20–30 passi di bisezione, oppure si tabula (§9.2).

**Regole** **[A]** `[SCH96]` `[SCH05]` `[AWS81]`:
- **T < T_LC(U=0)**: la scia si forma sempre, anche in aria secca (zona "sì" di Appleman);
- **T > T_LM**: mai, anche in aria satura (zona "no");
- in mezzo: solo se l'umidità reale supera quella richiesta (zona "possibile").

**Pressioni di vapore saturo** (Sonntag 1994, T in K, risultato in Pa) **[A]** `[SON94]`:

    e_L = 100 · exp(−6096,9385/T + 16,635794 − 2,711193e−2 · T + 1,673952e−5 · T² + 2,433502 · ln T)
    e_I = 100 · exp(−6024,5282/T + 24,7219 + 1,0613868e−2 · T − 1,3198825e−5 · T² − 0,49382577 · ln T)

### 4.2 Parametri del motore

- **Definizione** `[SCH05]` **[A]**: `η = F · V / (ṁ_f · Q) = V / (TSFC · Q)`, con TSFC in kg/(N·s).
- **Valori storici** `[SCH05]` **[A]**: η ≈ 0,2 per i getti degli anni '50; ≈ 0,3 per la flotta di linea del 1992.
- **Dalle curve USAF del 1993** `[PET93]` **[A]** (pendenza critica in g/kg/°C a 35 000 ft) e CALCOLO di η con
  `pendenza = EI · c_p / (Q · (1 − η))`:

  | Motore | Pendenza critica | η equivalente (CALCOLO) |
  |---|---|---|
  | Appleman 1953 | 0,0336 | 0,14 |
  | turbogetto (J75) | 0,036 | 0,19 |
  | turbofan a basso rapporto di diluizione (TF33) | 0,040 | 0,27 |
  | turbofan ad alto rapporto (F117) | 0,049 | 0,41 |

- **Turbofan militari 1983–89** (R-79, RD-33, AL-31F e simili), CALCOLO con TSFC di crociera a secco 0,8 kg/(kgf·h) e
  250 m/s: **η ≈ 0,25**; con TSFC 0,95 e 240 m/s: η ≈ 0,21. I TSFC di crociera sono **[B]** (dati di catalogo variabili).
  Col **postbruciatore** (TSFC ≈ 2 kg/(kgf·h)) η ≈ 0,10.
- **Proposta per il Prizrak [B]**: η = 0,25 a secco, 0,10 col postbruciatore. Lo scarico schermato e raffreddato non
  cambia η (l'acqua e il calore totale restano gli stessi), e quindi non cambia la soglia. Cambia forse la visibilità
  iniziale della scia (diluizione più rapida): **nessun dato** (lacuna).
- **Regime del motore** `[AWS81]` **[A]**: su 1878 osservazioni di F-84, passare dall'85% al 98% di spinta non cambiò la
  frequenza delle scie ma ne aumentò l'intensità. Coerente con la teoria: W/H non dipende dalla portata di carburante.
- **Postbruciatore**: abbassa η e quindi rende la scia **un po' meno probabile** (soglia ~1,7 K più fredda, CALCOLO
  sotto); in compenso il pennacchio è enorme all'IR (`[D06]` §5.1).

### 4.3 Soglie calcolate

CALCOLO con le formule della §4.1, temperature di soglia in °C per UR sull'acqua 0%, 40%, 60%, 100%:

| p (hPa) | quota tipica | η = 0,25: 0% / 40% / 60% / 100% | η = 0,10: 0% / 40% / 60% / 100% |
|---|---|---|---|
| 400 | 7,2 km | −47,4 / −45,7 / −44,5 / −37,4 | −49,2 / −47,5 / −46,4 / −39,4 |
| 300 | 9,2 km | −50,2 / −48,5 / −47,4 / −40,5 | −51,9 / −50,3 / −49,2 / −42,5 |
| 250 | 10,4 km | −51,9 / −50,3 / −49,2 / −42,5 | −53,6 / −52,1 / −51,0 / −44,3 |
| 200 | 11,8 km | −54,0 / −52,4 / −51,3 / −44,7 | −55,7 / −54,1 / −53,1 / −46,6 |

**Confronto con la tabella di Appleman** usata dall'USAF fino al 1993 `[AWS81]` tab. 1 **[A]** (0% / 60% / 90% / 100%):
300 mb −51,5 / −48,6 / −45,6 / −42,0; 250 mb −53,2 / −50,3 / −47,4 / −44,0; 200 mb −55,4 / −52,6 / −49,6 / −46,2;
400 mb −48,6 / −45,6 / −42,7 / −39,0. La tabella del 1953 equivale a η ≈ 0,14 (CALCOLO): per un motore degli anni
'80 è circa 1–2 K troppo fredda, cioè promette meno scie del vero `[PET93]` **[A]**.

**Atmosfera standard** (η = 0,3): scie fra 8,2 e 19 km in aria satura, fra 10,2 e 14 km in aria secca `[SCH05]`
**[A]**.

### 4.4 Persistenza e sublimazione

- **Scia breve**: in aria **sotto** la saturazione sul ghiaccio (UR_ghiaccio < 100%) i cristalli evaporano in secondi o
  minuti, da 1 a qualche decina di km dietro l'aereo `[SCH05]` **[A]**. Per i bimotori di linea la scia evapora quasi
  tutta nella fase del getto (< 20 s); per i quadrimotori dura fino alla fine della fase dei vortici (circa 2 min)
  `[SCH05]` **[A]**. Un caccia con uno o due motori sta nel primo caso.
- **Scia persistente**: se UR_ghiaccio ≥ 100% i cristalli crescono prendendo vapore dall'aria e la scia dura quanto
  dura la sovrassaturazione; il vento che cambia con la quota la allarga fino a qualche km in alcune ore `[SCH05]` **[A]**.
- **Soglia in UR sull'acqua** per la persistenza: `U ≥ e_I(T)/e_L(T)`; CALCOLO: 0,674 a −40 °C, 0,611 a −50 °C, 0,555 a
  −60 °C. Una scia può quindi formarsi in aria secca (U = 0,3) e sparire subito, oppure formarsi e restare per ore.
- **Le regioni sovrassature** sono comuni: circa il 15% del tempo di volo degli aerei di linea; estensione orizzontale
  media ~150 km, spessore medio ~500 m `[SCH05]` `[GIE99]` **[A]**. Sono spesso **senza cirri**, perché i cirri naturali
  chiedono UR_ghiaccio di 145–165% (nucleazione omogenea) o almeno 110% `[SCH05]` **[A]**. Un cielo pieno di scie e
  senza cirri è il segno di questa condizione.
- **Spessore ottico** delle scie persistenti nel visibile: 0,05–0,5 (migliore stima 0,3 dal lidar); circa 0,1
  sull'Europa dai satelliti `[SCH05]` **[A]**. Sotto circa 0,02 una nube è "sottovisibile" nei modelli `[KAR09]` **[M]**.
- **Contenuto di ghiaccio minimo** per una scia visibile, ipotesi di Appleman: 0,004 g/m³ `[PET93]` **[M]**.
- **Larghezza** [B] STIMA: dell'ordine dell'apertura alare nei primi secondi, 50–200 m dopo il primo minuto, km dopo ore
  di persistenza (quest'ultimo `[SCH05]` **[A]**).

### 4.5 Visibilità delle scie

- **Di giorno** la scia giovane è bianca e otticamente spessa su cielo azzurro. Non si vede bene contro un velo denso di
  cirrostrati o guardando verso il Sole: per questo nella zona "sì" ci sono sempre segnalazioni di "nessuna scia"
  `[AWS81]` **[A]**.
- **Effetti tattici** riconosciuti dall'USAF `[AWS81]` §1.4 **[A]**: la scia aiuta la difesa a **scoprire**,
  **intercettare** (il caccia guidato dal radar trova a vista la scia) e **identificare** (numero e distanza dei motori).
  Molte scie possono stendere un velo di cirri che ostacola i ricongiungimenti.
- **Il pilota vede male la propria scia**: in un caso del 1990–91 un equipaggio AWACS vide la scia persistente di un U-2
  che il pilota non vedeva `[PET93]` **[A]**.
- **Al crepuscolo** la scia in quota resta illuminata dal Sole dopo il tramonto al suolo: a 9 km l'orizzonte si abbassa
  di 3,0°, a 12 km di 3,5° (CALCOLO geometrico **[A]**), cioè circa 20 minuti di scia luminosa su cielo scuro alle medie
  latitudini (CALCOLO, equinozio). È il momento peggiore per volare nello strato.
- **Al chiaro di luna** le scie si vedono; ci sono numerose osservazioni amatoriali di scie illuminate dalla Luna
  `[MB-LUNA]` **[B]**. **Senza Luna** la scia si vede solo contro uno sfondo chiaro (luci delle città riflesse dalle
  nubi, crepuscolo, aurora) o perché copre le stelle **[B]**.
- **Portata visiva** CALCOLO **[B]** col modello di Andrews (§5.2), osservatore a terra non allertato che cerca per 60 s,
  stesso contrasto proprio di un aereo, visibilità obliqua R:

  | Bersaglio | R = 50 km | R = 100 km | R = 200 km |
  |---|---|---|---|
  | scia di 5 km × 60 m, a 50 km | P = 1,00 | 1,00 | 1,00 |
  | stessa scia a 80 km | 0,33 | 0,99 | 1,00 |
  | stessa scia a 120 km | 0,02 | 0,44 | 0,97 |
  | aereo senza scia (pianta 60 m²) sulla verticale a 9 km | 0,36 | — | — |
  | aereo senza scia a 15 km obliqui | 0,10 | — | — |

  Le osservazioni amatoriali di scie a 150–300 km di distanza `[MB-DIST]` **[B]** sono coerenti con la tabella in aria
  molto limpida. In sintesi: **con la scia il Prizrak si vede da decine di km; senza, quasi solo sulla verticale.**

### 4.6 Climatologia delle scie per teatro e stagione

**(a) Frequenze a quota fissa**, Meiningen (Fulda), radiosondaggi 1981–1990 `[IGRA2]`, CALCOLO con η = 0,25:
"secca" = T < T_LC(U = 0), la scia si forma sempre; "satura" = T < T_LM, si forma se l'aria è satura; "misurata" = con
l'umidità del sondaggio (poco affidabile sotto −40 °C, §0).

| Quota | gen: secca / misurata / satura | apr | lug | ott |
|---|---|---|---|---|
| 6000 m | 0,01 / 0,03 / 0,19 | 0,00 / 0,00 / 0,04 | 0 / 0 / 0 | 0 / 0 / 0 |
| 7000 m | 0,06 / 0,14 / 0,46 | 0,00 / 0,02 / 0,29 | 0 / 0 / 0 | 0 / 0 / 0,04 |
| 8000 m | 0,18 / 0,36 / 0,87 | 0,03 / 0,17 / 0,81 | 0 / 0 / 0,02 | 0 / 0,01 / 0,20 |
| 9000 m | **0,57 / 0,76 / 1,00** | 0,39 / 0,67 / 0,99 | 0 / 0,01 / 0,29 | 0,05 / 0,12 / 0,68 |
| 10 000 m | 0,88 / 0,94 / 1,00 | 0,76 / 0,87 / 1,00 | 0,01 / 0,12 / 0,91 | 0,23 / 0,49 / 0,99 |
| 11 000 m | 0,83 / 0,89 / 1,00 | 0,67 / 0,79 / 1,00 | 0,14 / 0,53 / 0,97 | 0,71 / 0,85 / 0,99 |
| 12 000 m | 0,74 / 0,83 / 1,00 | 0,50 / 0,63 / 1,00 | 0,43 / 0,57 / 0,94 | 0,76 / 0,84 / 1,00 |

Sopra la tropopausa (11–12 km d'inverno) la temperatura smette di scendere e la frequenza "secca" cala.

**(b) Base dello strato delle scie**, quote in m, CALCOLO con η = 0,27 e UR 40% sull'acqua (l'ipotesi operativa USAF
`[AWS81]`), radiosondaggi 1981–1990 `[IGRA2]`. Mediana (10°–90° percentile); "nessuno" = percentuale di sondaggi
senza strato fra 4 e 14 km. La cima mediana è a 14 km o più d'inverno (limite del calcolo), 11–13 km d'estate.

| Stazione | gennaio | aprile | luglio | ottobre | nessuno strato (gen / lug) |
|---|---|---|---|---|---|
| Meiningen (Fulda) | 8500 (6800–9500) | 8800 (8100–9600) | 10 700 (10 100–11 600) | 10 100 (9100–10 800) | 1% / 26% |
| Jægersborg (DK) | 8100 (6400–9200) | 8700 (7800–9500) | 10 500 (9900–11 200) | 9900 (8700–10 600) | 2% / 34% |
| Bodø | 6900 (5600–8400) | 8300 (6400–9100) | 10 100 (9100–10 600) | 8800 (7700–9800) | 0% / 46% |
| Murmansk | 6500 (5100–7900) | 7800 (6100–8800) | 10 100 (9300–10 800) | 8400 (7100–9700) | 0% / 37% |
| Ankara | 8900 (8000–9600) | 9500 (8700–10 100) | 13 700 (13 100–14 000) | 10 300 (9500–11 300) | 2% / 49% |
| Dhahran (Golfo) | 11 800 (10 500–12 700) | 11 800 (10 800–12 700) | 13 300 (13 000–13 500) | 12 200 (11 500–12 600) | 2% / 2% |
| Teheran | — | — | — | — | dati insufficienti (lacuna) |

Lettura: d'inverno a nord lo strato scende sotto i 7 km e, nel 10% dei giorni, sotto i 5–6 km. Sul Golfo la scia è un
problema solo sopra gli 11–13 km. L'estate in Turchia ha il 49% di giorni senza strato fino a 14 km.

### 4.7 Come i piloti evitavano le scie

- **Regole di Goldie (1941)** `[PET93]` **[A]**: evitare le quote dove si vedono cirri; se si fa la scia e sopra l'aria
  è più secca, salire.
- **Prassi USAF dagli anni '50** `[AWS81]` **[A]**: il meteorologo prevede lo strato delle scie lungo la rotta e indica
  **in che direzione (su o giù) uscirne più in fretta**. Il programma dell'AFGWC calcolava basi e cime di al massimo due
  strati per punto di griglia, con umidità assunta del 40% fra 500 hPa e la tropopausa, 70% vicino alla tropopausa, 10%
  nella stratosfera `[AWS81]` **[A]**.
- **Ridurre la spinta non serve** `[AWS81]` **[A]**.
- **Scie aerodinamiche** (vortici d'estremità in aria quasi satura, manovre brusche): rare e brevi; basta una piccola
  variazione di quota o di velocità `[AWS81]` **[A]**.
- **Pianificazione**: quote e rotte scelte per evitare la scia ai punti critici della missione `[PET93]` **[A]**.
- **Specchietti** retrovisori nel tettuccio dei caccia sovietici (MiG-21, MiG-23, MiG-29, Su-27) **[M]**: il pilota
  vede la scia solo di giorno o col chiaro di luna, e non sempre `[PET93]`.
- **Dopo il 1989**: il B-2 ha un lidar che avvisa l'equipaggio quando fa la scia **[M]** (fuori epoca, utile solo come
  confronto). Additivi chimici antiscia sperimentati negli anni '50–'60: **[B]**, non verificati (lacuna).
- **Per il Prizrak [proposta]**: nel briefing la banda prevista dello strato (con l'errore della §3.8); in volo lo
  specchietto, le chiamate del gregario o del controllo da terra; una spia "СЛЕД" **non** è d'epoca e va lasciata come
  opzione di difficoltà.

---

## 5. Visibilità e scoperta visiva

### 5.1 Visibilità e contrasto apparente

- **Koschmieder**: `V = 3,912/β` con soglia di contrasto 0,02; la portata ottica meteorologica (MOR) del WMO usa 0,05,
  cioè `V = 2,996/β` (β coefficiente di estinzione in 1/km) `[688-NOTE]` A §6.6 `[WMO8]` **[A]**.
- **Contrasto apparente** su percorso orizzontale contro il cielo all'orizzonte: `C(r) = C₀ · exp(−β r)` **[A]**.
- **Guardando in basso** (bersaglio sul terreno), con S = rapporto fra luminanza del cielo all'orizzonte e del terreno
  (2–25 secondo terreno e Sole) **[A]** (formula classica di Duntley e Middleton; il modello WETTA della RAND usa lo
  stesso rapporto `L_s/L_g` `[RAND-2401]`):

      C(r) = C₀ / (1 + S · (exp(β r) − 1))

  Sopra la neve S è piccolo e il contrasto tiene; sopra un bosco scuro con cielo luminoso S è grande e il contrasto
  crolla.
- **In quota**: l'aerosol sta nello strato limite. Proposta **[M]**: `β(z) = β₀ · exp(−z/H_a)`, H_a ≈ 1–1,5 km, e lo
  spessore ottico lungo la linea di vista è l'integrale di β. Sopra lo strato limite la visibilità supera i 100 km.
- **Nubi**: estinzione 10–100/km, opache a vista e all'IR `[D06]` §5.2 **[A]**.
- **Classi di visibilità**, pioggia (ITU-R P.1814), neve, nebbia: tabelle già pronte in `[688-NOTE]` B §3.1 e A §6.6
  **[M]**; si riusano senza modifiche.

### 5.2 Modello di avvistamento di Andrews

Modello del Lincoln Laboratory, costruito sui voli di prova per la prevenzione delle collisioni `[AND89]` `[AND91]`
**[A]**:

    λ(t) = β · (A / r²) · exp(−2,996 · r / R)         P(t) = 1 − exp(−∫ λ dt)

- `λ` probabilità di avvistamento per secondo; `A` area dell'aereo vista dall'osservatore (m²); `r` distanza; `R`
  visibilità (definita al 5% di contrasto); `β` efficacia della ricerca, che **contiene il contrasto proprio** del
  bersaglio.
- **β misurato**: 17 000 /(sr·s) per piloti **non allertati** (64 incontri, avvistato il 56%, distanza mediana 0,99 nm);
  140 000 /(sr·s) per piloti **allertati** con indicazione di direzione (fattore 8,2) `[AND89]` **[A]**.
- Esempio della fonte: un Boeing 727 di fronte (circa 40 m²) a 3 nm dà λ = 0,18/s col β allertato `[AND89]` **[A]**.
- **Forma chiusa** con velocità di avvicinamento costante e aria limpida (CALCOLO **[A]**):
  `P(r) = 1 − exp(−β A / (ṙ · r))`, quindi la distanza di avvistamento al 50% è `r₅₀ = β A / (ṙ · ln 2)`.

CALCOLO, caccia visto di fronte (A = 10 m²), avvicinamento a 300 m/s da 40 km (integrazione numerica), distanza al 50%:

| Visibilità R | Pilota non allertato | Pilota allertato (guidato da terra o dal radar) |
|---|---|---|
| illimitata | 790 m | 5,8 km |
| 30 km | 640 m | 3,1 km |
| 10 km | 505 m | 1,9 km |
| 5 km | 400 m | 1,3 km |

- Di fianco (A ≈ 30 m²) le distanze crescono di circa √3 a parità del resto (CALCOLO, approssimazione).
- **Adattamento militare [proposta, B]**: un pilota da caccia in pattuglia cerca di continuo: usare un β intermedio
  (≈ 50 000) quando non ha indicazioni; quello allertato quando il radar, il controllo da terra o il gregario danno la
  direzione; ×2 con due osservatori, come fa la fonte con due piloti `[AND89]`.
- **Contrasto diverso dal tipico**: moltiplicare β per `|C|/C_rif` (STIMA **[B]**, C_rif ≈ 0,5). Una vernice scura
  contro cielo chiaro ha |C| vicino a 1; una mimetica grigia bassa visibilità contro un cielo grigio può scendere a 0,1.

### 5.3 Luce: crepuscolo, Luna, stelle, nubi

- **Principio** **[A]**: col calare della luminanza la soglia di contrasto dell'occhio cresce (dalla visione dei coni a
  quella dei bastoncelli); per bersagli piccoli conta il prodotto area × contrasto (legge di Ricco).
- **Calibrazione già fatta nel progetto gemello** `[688-COD]` **[B]**: soglia per una sagoma scura 0,02 di giorno, 0,1
  con la Luna piena alta, 0,28 con le stelle. Un'unica legge di potenza le unisce (CALCOLO):

      C_soglia(E) = 0,02 · (E / 400 lux)^(−0,215)      per E < 400 lux; 0,02 sopra

- **Nel modello di Andrews**: `β_notte = β · 0,02 / C_soglia(E)`. CALCOLO, caccia frontale, pilota allertato, R = 30 km:

  | Luce | E (lux) | C_soglia | r₅₀ |
  |---|---|---|---|
  | giorno | ≥ 400 | 0,020 | 3,1 km |
  | fine del crepuscolo civile | 3,4 | 0,056 | 1,5 km |
  | Luna piena alta | 0,25 | 0,098 | 1,0 km |
  | quarto di Luna | 0,02 | 0,17 | 625 m |
  | stelle | 0,002 | 0,28 | 400 m |
  | coperto senza Luna | 0,0002 | 0,45 | 250 m |

- **Lo sfondo conta più della luce** **[M]**: una sagoma scura contro il cielo del crepuscolo, nubi illuminate dalla
  Luna, il riflesso delle città o **la neve sotto la Luna** (albedo 0,8–0,9 contro 0,2 dell'erba) ha contrasto alto;
  un aereo scuro su bosco scuro, visto dall'alto di notte, è quasi invisibile.
- **Adattamento al buio** **[A]** (fisiologia): 20–30 min per la piena sensibilità dei bastoncelli; la fovea non ha
  bastoncelli, quindi di notte si vede meglio guardando di lato. Una luce bianca nell'abitacolo azzera l'adattamento.
- **Il Sole**: guardare entro 10–15° dal Sole è quasi impossibile **[B]**; l'attacco "dal Sole" è una tattica classica.
- **Sorgenti che tradiscono di notte** **[M]**: postbruciatore (visibile a decine di km), bengala (§6.7 di `[D06]`),
  luci di navigazione (spente in guerra), riflessi della Luna sul tettuccio, lampi dei cannoni.

- **Bengala illuminanti** **[M]** (aggiunta del 5/11/2026): proiettile M485 da 155 mm, 1 000 000 cd, circa 120 s, circa 5 m/s di discesa, scoppio a 600 m, cerchio di 1000 m di diametro ([GlobalSecurity](https://www.globalsecurity.org/military/systems/munitions/m485.htm), [FAS](https://man.fas.org/dod-101/sys/land/m485.htm)). CALCOLO: 2,8 lux sotto, 1,3 lux a 500 m dal centro; il diametro della fonte torna con la soglia di 1 lux della TV. Il mortaio da 81 mm M301A3: dati non trovati.
- **Dal lux allo schermo** (aggiunta del 5/11/2026): Ward, *A Contrast-Based Scalefactor for Luminance Display*, Graphics Gems IV (1994), pp. 415–421. Fattore `m = [(1,219 + (Ld_max/2)^0,4) / (1,219 + Lw^0,4)]^2,5 / Ld_max`, con Ld_max = 100 cd/m². **[B]**: la formula viene da [un'implementazione](https://resources.mpi-inf.mpg.de/departments/d4/teaching/ws200708/cg/rc/marold/src/ToneMapping.html) che la cita; il capitolo non l'ho letto.

### 5.4 Visori notturni dell'epoca

| Sistema | Lato | Anni | Caratteristiche | Conf. |
|---|---|---|---|---|
| AN/PVS-5 | USA, NATO | progettato 1971, in servizio dal 1972 | II generazione; pensato per truppe e conducenti; usato anche dagli elicotteristi dell'esercito USA in mancanza d'altro; campo 40° | [M] `[WP-PVS5]` |
| AN/AVS-6 ANVIS | USA | prove dal 1982; adottato dall'esercito USA nel 1989 (una fonte dice 1986) | III generazione; primo visore progettato per il volo | [M] `[WP-PVS5]` `[ANVIS]` |
| Caccia e cacciabombardieri NATO | — | fine anni '80 | visori sui reparti d'attacco notturno solo verso il 1989–90 (Harrier, AV-8B); LANTIRN (FLIR di navigazione e radar di terreno) su F-15E e F-16 dal 1987–88 | [B] |
| ONV-1 (Geofizika) | URSS | fine anni '80 | visore per equipaggi di elicotteri Mi-8 e Mi-24 per compiti speciali; nessuna prova per i caccia | [B] `[GS-MI24PN]` |

- **Modello [proposta, B]**: il visore moltiplica l'illuminamento efficace per un guadagno K (300 per la II generazione,
  1000 per la III), ma con un pavimento di rumore (`C_soglia ≥ 0,05`), campo di 40° (β × 0,5 per la ricerca),
  abbagliamento da luci, lampi e bengala. Con i valori della §5.3: con le stelle la III generazione porta la soglia da
  0,28 a ~0,06.
- Il progetto gemello usa moltiplicatori di portata per l'intensificatore: ×0,7 con Luna piena, ×0,3 con le stelle,
  ×0,1 col coperto `[688-21]` §6.2 **[B]**: ordine di grandezza coerente.

### 5.5 Dati d'epoca sulla scoperta visiva e IR in Germania

Modello WETTA della RAND sui dati meteo 1965–1970 di Amburgo, Hannover, Kitzingen e Grafenwöhr; scoperta di un
bersaglio terrestre **da 2300 m (7500 ft)** di quota `[RAND-2401]` tab. 12–13 **[A]**:

| | Visiva, di giorno | IR a immagine (IIR), di giorno | IIR, di notte |
|---|---|---|---|
| gennaio | **10%** delle ore | 47% | 67% |
| luglio | 58% | 85% | 88% |

- La vista fallisce sempre di notte. Il termico rende più di notte che di giorno in inverno (meno nubi basse di notte e
  niente foschia di riscaldamento) `[RAND-2401]` **[A]**.
- **Criteri di Johnson** usati dalla RAND `[RAND-2401]` **[A]**: 1 coppia di linee sulla dimensione minima del bersaglio
  per la scoperta, 4 per il riconoscimento; la RAND usava 3 coppie ("fra scoperta e classe"). Carro: dimensione minima
  3 m; trasporto truppe 2 m; contrasti propri 0,1–0,5.

---

## 6. Termico

### 6.1 Fisica del crossover

- Ogni superficie segue il proprio bilancio di energia. Le superfici a **bassa inerzia termica** (lamiera sottile, erba,
  suolo secco in superficie) seguono subito il Sole e il cielo; quelle ad **alta inerzia** (acqua, suolo bagnato,
  cemento spesso, corazza) cambiano lentamente **[A]**.
- Il **crossover** è il momento in cui bersaglio e sfondo hanno la stessa radianza nella banda del sensore: contrasto
  nullo. Avviene di solito poco dopo l'alba e dopo il tramonto, ma nubi, pioggia e nebbia lo possono portare a qualsiasi
  ora `[SENS17]` **[M]**. Il contrasto resta forte per il resto del giorno `[SPIE-MINE]` **[M]**.
- **Polarità**: di giorno quasi tutti i mezzi sono più caldi dello sfondo; di notte il metallo verniciato che guarda il
  cielo sereno si raffredda **sotto** l'aria e spesso sotto il terreno (CALCOLO, §6.6).
- **Sensibilità**: in 8–12 µm la radianza cambia dell'1,6% per kelvin a 300 K (0,63 W/(m²·sr·K)) e del 2,2% a 260 K;
  in 3–5 µm del 3,6% a 300 K (CALCOLO, integrale di Planck **[A]**). Un FLIR degli anni '80 risolve 0,1–0,2 K
  (STIMA **[B]**), ma il limite pratico è il "rumore" dello sfondo, di qualche kelvin.

### 6.2 Bilancio semplificato di una superficie

    C · dT_s/dt = α · G + ε · L↓ − ε · σ · T_s⁴ − h_c · (T_s − T_a) − LE − G_cond

- `G` radiazione solare globale sul piano; a cielo sereno, modello di Haurwitz: `G = 1098 · sin h · exp(−0,057/sin h)`
  W/m², h altezza del Sole `[HAUR]` **[A]**; con copertura N (0–1): `G · (1 − 0,75 · N^3,4)` `[KC80]` **[A]**.
- `L↓` radiazione infrarossa del cielo: `ε_a = 1,24 · (e/T_a)^(1/7)` (e in hPa, T in K) a cielo sereno `[BRUT]` **[A]**;
  con nubi `× (1 + 0,22 · N²)` **[M]** (formula di Bolz). Sotto un coperto basso `L↓ ≈ σ T_base⁴`.
- `h_c = 5,7 + 3,8 · u` W/(m²·K), u vento in m/s, per lastre esposte `[WATM]` **[M]**.
- `G_cond` conduzione nel solido: equazione del calore 1D con `k`, `ρ`, `c`; l'inerzia termica `P = √(k ρ c)` decide
  l'escursione **[A]**.
- `LE` evaporazione: per la vegetazione 0,6–0,8 della radiazione netta di giorno (STIMA **[B]**); per l'acqua formula di
  massa `LE = ρ L C_E u (q_s − q_a)`, `C_E ≈ 1,3·10⁻³` **[M]**.
- Superfici sottili (lamiere, pelle degli aerei): un solo nodo con `C = ρ c d` e scambio su una o due facce **[A]**.

### 6.3 Proprietà dei materiali

Valori da manuali di trasmissione del calore e telerilevamento, **[M]** salvo dove indicato `[INCR]`.

| Materiale | α solare | ε (8–12 µm) | k (W/m·K) | ρ (kg/m³) | c (J/kg·K) | P (J/m²·K·s^½) | Comportamento |
|---|---|---|---|---|---|---|---|
| Asfalto | 0,90 | 0,95 | 0,75 | 2300 | 920 | ~1260 | molto caldo di giorno, resta tiepido di notte |
| Cemento (pista, ricovero) | 0,6–0,7 | 0,92 | 1,4 | 2300 | 880 | ~1680 | più fresco dell'asfalto, inerzia alta |
| Suolo secco sabbioso | 0,75 | 0,92 | 0,3 | 1600 | 800 | ~620 | escursione grande in superficie |
| Suolo bagnato | 0,85 | 0,95 | 1,5 | 1900 | 1500 | ~2070 | escursione piccola |
| Erba, coltivi, bosco | 0,75–0,8 | 0,97–0,98 | — | — | — | capacità piccola, evapora | vicino all'aria; di notte sotto l'aria |
| Acqua (lago, fiume, mare) | 0,94 | 0,98 | — | — | — | strato rimescolato | quasi costante nel giorno: calda di notte, fresca di giorno |
| Neve fresca | 0,1–0,2 | 0,99 | 0,1–0,3 | 100–300 | 2100 | bassa | fredda; di notte molto sotto l'aria |
| Acciaio verniciato (corazza, 25 mm) | 0,85 | 0,90 | 50 | 7850 | 490 | nodo unico | riscaldamento forte al Sole, freddo di notte |
| Lamiera d'acciaio 2 mm (camion) | 0,85 | 0,90 | | 7850 | 490 | nodo unico | segue il Sole e l'aria in minuti |
| Alluminio verniciato grigio 2 mm (aereo) | 0,6 | 0,85 | | 2700 | 900 | nodo unico | come la lamiera, un po' più fresco |
| Metallo nudo lucido | 0,2–0,4 | 0,05–0,1 | | | | | **riflette il cielo**: appare freddo all'IR **[A]** |

### 6.4 Mezzi col motore acceso o spento da N ore

- **In moto**: scarico e griglie del motore molto caldi (diesel e turbine: centinaia di °C allo scarico), cofano motore
  +20…+50 K, cingoli, ruote e freni caldi per attrito (STIMA **[B]**). Il pennacchio di scarico è visibile in 3–5 µm.
- **Dopo lo spegnimento**: per le auto i componenti sotto il cofano continuano a scaldarsi 3–24 min dopo l'arresto
  `[SOAK15]` **[M]**; curve di raffreddamento su ore per mezzi corazzati **non trovate** (lacuna).
- **Proposta [B]**: per ogni parte calda, `ΔT(t) = ΔT₀ · exp(−t/τ)` sopra la temperatura passiva della §6.6:

  | Parte | ΔT₀ (K) | τ (h) | Visibile (ΔT > 2 K) per |
  |---|---|---|---|
  | griglie di scarico | 150 | 0,5 | ~2,2 h |
  | cofano motore | 40 | 1,5 | ~4,5 h |
  | cingoli e ruote | 20 | 0,7 | ~1,6 h |
  | ugelli di un aereo appena atterrato | 300 | 0,4 | ~2 h |

  CALCOLO del tempo di visibilità: `t = τ · ln(ΔT₀ / 2 K)`.
- **Edifici riscaldati** d'inverno più caldi dello sfondo di notte; strade e piste più calde dei campi di notte
  (CALCOLO, §6.6) **[M]**.

### 6.5 Effetto di nubi, vento, pioggia e umidità

CALCOLO col modello della §6.2 (escursione diurna in K, luglio, 50°N):

| Superficie | sereno, vento 2 m/s | sereno, vento 6 m/s | coperto 8/8 |
|---|---|---|---|
| aria | 13 | 13 | 5 |
| erba | 22 | 17 | 7 |
| suolo secco | 38 | 28 | 11 |
| asfalto | 37 | 28 | 11 |
| cemento | 27 | 22 | 8 |
| acqua | 2 | 2 | 0,6 |
| corazza 25 mm | 48 | 33 | 14 |
| lamiera 2 mm | 35 | 24 | 11 |

- **Nubi**: tagliano il Sole di giorno e il raffreddamento verso il cielo di notte; l'escursione scende di 3–4 volte e il
  contrasto resta piccolo tutto il giorno (CALCOLO) **[M]**.
- **Vento**: lega le superfici all'aria e riduce le escursioni di circa un terzo da 2 a 6 m/s (CALCOLO) **[M]**.
- **Pioggia**: bagna tutto; le superfici tendono alla temperatura di bulbo umido; il contrasto quasi sparisce ("washout")
  e torna lentamente dopo **[M]**. Dopo la pioggia il suolo bagnato ha inerzia più alta.
- **Nebbia e coperto basso**: `L↓ ≈ σ T_a⁴`, le superfici convergono alla temperatura dell'aria **[M]**.
- **Umidità**: riduce il raffreddamento notturno (cielo meno freddo) e attenua il percorso in 8–12 µm `[D06]` §5.2
  **[A]**; nel 1991 perfino l'umidità alta degradava i sensori IR `[GAO97]` **[A]**.
- **Neve**: sfondo uniforme e freddo; un mezzo caldo spicca molto, uno spento da ore si confonde **[M]**.
- **Cielo come sfondo**: a cielo sereno la temperatura efficace del cielo è 20–30 K sotto l'aria (CALCOLO da `[BRUT]`):
  un aereo contro il cielo ha contrasto alto `[D06]` §5.3.

### 6.6 Risultati del modello: crossover

CALCOLO col modello della §6.2 (superfici orizzontali, quarto giorno di simulazione, ora solare). Confidenza **[B]**:
modello mio, 1D, non validato su misure; la forma (crossover poco dopo l'alba e dopo il tramonto, durata < 1 h) concorda
con la letteratura `[SENS17]` `[SPIE-MINE]` **[M]**.

**Luglio, 50°N, sereno, vento 2 m/s** (alba 04:08, tramonto 19:52; aria 12–25 °C), temperature di superficie in °C:

| Ora | Aria | Erba | Suolo secco | Asfalto | Cemento | Acqua | Corazza 25 mm | Lamiera 2 mm |
|---|---|---|---|---|---|---|---|---|
| 04 | 12,0 | 10,3 | 10,3 | 12,5 | 12,8 | 23,4 | 8,7 | 9,8 |
| 06 | 12,9 | 14,2 | 17,2 | 18,0 | 15,9 | 23,3 | 13,1 | 17,2 |
| 08 | 15,7 | 19,7 | 29,5 | 29,4 | 23,4 | 23,4 | 26,9 | 28,4 |
| 12 | 22,7 | 30,1 | 47,5 | 47,9 | 37,2 | 24,3 | 52,9 | 43,7 |
| 16 | 22,7 | 28,6 | 41,2 | 44,0 | 36,0 | 25,3 | 50,8 | 35,7 |
| 20 | 16,7 | 15,6 | 17,4 | 21,6 | 20,6 | 25,3 | 21,6 | 14,4 |
| 00 | 13,6 | 12,0 | 12,5 | 15,2 | 15,3 | 23,9 | 11,1 | 11,3 |

(L'acqua del modello parte più calda dell'aria e non è tarata: conta la sua escursione piccola, non il valore.)

**Crossover** (ora solare) e durata del contrasto basso:

| Coppia | Scenario | Crossover del mattino | Crossover della sera | Contrasto < 1 K | < 2 K |
|---|---|---|---|---|---|
| corazza / erba | luglio 50°N, vento 2 | **06:20** (2,2 h dopo l'alba) | 22:30 | 06:10–06:40; 21:50–23:50 | 05:50–07:00; e quasi tutta la notte |
| corazza / erba | luglio 50°N, vento 6 | 05:50 | 21:00 | — | — |
| corazza / suolo secco | luglio 50°N, vento 2 | 09:20 | 21:47 | 09:00–09:50 | 08:20–10:20 |
| lamiera 2 mm / erba | luglio 50°N, vento 2 | 04:44 | 18:28 | notte | notte |
| acqua / erba | luglio 50°N, vento 2 | 09:20 | 17:00 | 09:00–09:50; 16:50–17:30 | 08:40–10:10; 16:30–17:40 |
| corazza / erba | gennaio 50°N, sereno (alba 07:50) | 10:43 | 18:19 | — | — |
| corazza / erba | luglio 35,7°N (Teheran), sereno | 07:00 | 21:34 | — | — |
| corazza / suolo secco | luglio 35,7°N, sereno | 09:37 | 21:17 | — | — |

Lettura per il gioco:
- il crossover della corazza contro l'erba arriva **1,5–3 h dopo l'alba** e **0,5–3 h dopo il tramonto**, secondo vento
  e stagione; il contrasto sotto 1 K dura circa **mezz'ora**;
- **di notte** un mezzo spento da ore resta entro 1–2 K dall'erba: il termico lo vede male (polarità invertita e debole);
- asfalto e cemento **non** incrociano l'erba d'estate: sono sempre più caldi. Strade e piste restano visibili tutta la
  notte;
- l'acqua è il riferimento opposto: fresca di giorno, calda di notte, crossover a metà mattina e a fine pomeriggio.

### 6.7 Versione calcolabile per la resa termica a palette

1. **A inizio missione** (e a ogni cambio di stato meteo orario): integrare il modello della §6.2 per ogni classe di
   materiale (12–16 classi) su 3–4 giorni di riscaldamento con passo di 60 s, e salvare T_s ogni 10 min dell'ultimo
   giorno. Costo CALCOLO: qualche decimo di secondo in Python, millisecondi in C++.
2. **Per ogni mezzo**: T passiva della sua classe + parti calde con decadimento esponenziale (§6.4) secondo lo stato
   (in moto, fermo da N minuti).
3. **Radianza apparente** per pixel o per poligono **[A]**:

       L = τ · [ε · B(T_s) + (1 − ε) · L_cielo] + (1 − τ) · B(T_aria)

   con τ trasmittanza del percorso `[D06]` §5.2; il secondo termine conta per il metallo nudo e il vetro.
4. **Visualizzazione**: guadagno automatico (finestra media ± 2σ della scena), polarità bianco-caldo o nero-caldo,
   rumore equivalente alla sensibilità del sensore, palette a 16–64 livelli. Termico sperimentale del 1989 (dossier 02):
   rumore più alto e campo più stretto (STIMA **[B]**).
5. Il crossover **emerge da solo** dalle curve: non va scritto come regola.

---

## 7. Effetti su armi e sensori

### 7.1 Laser (1,06 µm)

- **Nubi**: qualsiasi nube sulla linea di vista blocca il raggio `[D06]` §5.2 **[A]**. Nel 1991 il maltempo impediva agli
  F-117 di trovare i bersagli e poteva impedire ai laser di illuminarli; un quarto degli attacchi assegnati fu annullato,
  soprattutto per il tempo `[GAO97]` **[A]**.
- **Foschia**: estinzione dalla visibilità con la legge di Kruse modificata da Kim **[M]** `[KIM01]` `[KRUSE]`:
  `β(λ) = (3,912/V) · (λ/0,55 µm)^(−q)`; q = 1,6 se V > 50 km; 1,3 se 6–50 km; 0,16·V + 0,34 se 1–6 km; V − 0,5 se
  0,5–1 km; 0 sotto 0,5 km (nella nebbia l'estinzione non dipende più da λ).
- CALCOLO a 1,06 µm, trasmittanza su 8 km complessivi (designatore → bersaglio → cercatore):

  | Visibilità | β (1/km) | τ su 8 km |
  |---|---|---|
  | 23 km | 0,072 | 0,56 |
  | 10 km | 0,17 | 0,26 |
  | 5 km | 0,37 | 0,052 |
  | 3 km | 0,76 | 0,002 |
  | 1 km | 2,8 | ~0 |

- **Energia sul cercatore** (bersaglio lambertiano, macchia tutta sul bersaglio) **[A]**:
  `E = P_laser · ρ · τ₁ · τ₂ · cos θ / (π R₂²) · A_ottica`, ρ riflettività (0,1–0,5), R₂ distanza bersaglio–cercatore.
  Si confronta con la soglia del cercatore: dato non noto per KAB-500L e Kh-25ML/Kh-29L (lacuna, `[D03]`).
- **Fumo e polvere delle esplosioni precedenti**: nel 1991 il fumo dei pozzi in fiamme degradò gravemente vista,
  ricognizione, sensori IR e TV e designatori laser `[GAO97]` **[A]**; anche la polvere e il fumo dei bombardamenti
  `[GAO97]` **[A]**. Proposta **[B]**: ogni esplosione crea una nuvola di polvere e fumo con raggio 50–150 m che sale
  e va col vento, estinzione 1–10/km che decade in 2–10 min; un incendio (deposito, raffineria) crea un pennacchio che
  dura ore. Coefficienti di estinzione di massa per tipo di fumo: lacuna.
- **Retrodiffusione** da foschia, fumo o neve vicino al designatore: falsi ritorni del telemetro e rischio che il
  cercatore agganci la nuvola invece del bersaglio **[M]**.

### 7.2 TV e bassa luminosità

- **TV diurna** (tipo Kaira-24): solo di giorno `[D02]` **[A]**; serve contrasto: Koschmieder e la §5.1. In Germania in
  gennaio la scoperta visiva da 2300 m riesce nel 10% delle ore di giorno `[RAND-2401]` **[A]**.
- **Bassa luminosità** (tipo Merkuriy): con mezza Luna un carro a 3–4 km, con Luna nuova 1–2 km; satura sui lampi
  `[D02]` **[B]**. Nel modello: soglia `C_soglia(E·K)` della §5.3 con K del sensore, ingrandimento M che moltiplica
  l'area apparente per M² e riduce il campo di ricerca.
- La versione "penetra-foschia" del Walleye usava un'ottica a bassa luminosità che vedeva attraverso la foschia di
  giorno e all'alba e al tramonto `[GAO97]` **[A]**: il vicino infrarosso soffre meno la foschia del visibile (q della
  §7.1).

### 7.3 IRST e cercatori IR

- Modelli di firma, trasmittanza e portata: `[D06]` §5.1–5.3; non si rifanno.
- **Aggiunte meteo** **[M]**:
  - l'acqua precipitabile penalizza 8–12 µm (Golfo d'estate, Europa in estate) più dell'inverno secco;
  - una nube sulla linea di vista spegne il contatto; il bordo di una nube illuminata dal Sole è clutter caldo in
    3–5 µm per i cercatori dell'epoca;
  - pioggia e ghiaccio sulla cupola del cercatore e sulla finestra dell'IRST riducono la trasmissione (dato: lacuna);
  - la pelle bagnata dalla pioggia o raffreddata in nube abbassa il contrasto dell'aereo in banda lunga.
- **Germania, IR a immagine da 2300 m** `[RAND-2401]` **[A]**: riesce nel 47% delle ore di giorno in gennaio e nel 67%
  di notte; 85–88% in luglio (§5.5).

### 7.4 Balistica delle bombe col vento

- La bomba sganciata si muove con la massa d'aria. Il calcolatore di tiro conosce il vento alla quota di sgancio
  (Doppler, inerziale): **l'errore viene dalla differenza fra il vento medio lungo la caduta e quello usato** **[A]**:

      Δx ≈ ∫₀^t_f (W(z(t)) − W_usato) dt ≈ (W̄_caduta − W_usato) · t_f

- Tempo di caduta nel vuoto `t = √(2h/g)` (CALCOLO): 100 m → 4,5 s; 200 m → 6,4 s; 500 m → 10,1 s; 1000 m → 14,3 s;
  3000 m → 24,7 s; 8000 m → 40,4 s. Con la resistenza è più lungo (STIMA **[B]**: 45–50 s da 8000 m per una bomba a bassa
  resistenza).
- CALCOLO: sgancio a 200 m con errore di vento di 3 m/s → circa 20 m; sgancio a 8000 m con 5 m/s di errore medio
  (taglio del vento, getto a 40–70 m/s in quota, §2.6) → circa 200–250 m. Le bombe frenate restano più a lungo
  nell'aria vicino al suolo e ne seguono il vento quasi del tutto **[M]**.
- **Densità dell'aria**: fra −10 °C e +30 °C al suolo la densità cambia del 15% (CALCOLO, ρ ∝ p/T): cambia la
  resistenza e la gittata **[A]**.
- **Bombe guidate**: correggono l'errore entro il proprio margine di manovra; il vento contrario accorcia la planata e
  quello a favore la allunga **[M]**.

### 7.5 Ghiaccio sull'aereo

- Fisica e soglie: §3.6. Effetti **[M]**: perdita di portanza e aumento di resistenza, prese d'aria (fino allo stallo
  del compressore), sonde di pressione e d'incidenza (strumenti falsati), parabrezza e finestre dei sensori coperti.
- **Appannamento**: scendendo da quote fredde in aria calda e umida, parabrezza e finestre ottiche (TV, laser, IRST) si
  appannano dentro o fuori finché non si scaldano **[M]**.
- Effetto del ghiaccio sulla RCS e sui materiali assorbenti: nessun dato (lacuna).

### 7.6 Turbolenza a bassa quota

- Modello: §3.5. Effetti da far sentire **[M]**: carico di lavoro e fatica del pilota; scossoni che degradano il tiro
  di cannone e razzi; il radar di inseguimento del terreno con regolazione "dura" o "morbida" e quota minima più alta
  quando la turbolenza cresce (STIMA **[B]**); polvere e neve sollevate sopra il deserto e i campi innevati.
- Onde orografiche sottovento alle montagne: discendenze di qualche m/s che a 60–100 m di quota sono pericolose **[M]**.

### 7.7 Il tempo e la difesa aerea NATO

| Sistema | Sensori che il tempo tocca | Limite meteo e notturno nell'epoca | Fonte |
|---|---|---|---|
| Rapier FSA/FSB | radar di ricerca (ogni tempo); inseguitore **ottico** a telescopio con operatore; TV IR sui traccianti del missile | ottico: **di giorno e col bel tempo**; con **Blindfire** DN181 (esercito britannico dal 1979, 27ª squadriglia RAF Regiment dal 1979) automatico e ogni tempo; il termico Darkfire arriva solo nel 1990 | `[WP-RAPIER]` `[D04]` **[A]** |
| Roland 1 | ottico | bel tempo, solo di giorno (Francia dal 1977) | `[WP-ROLAND]` **[M]** |
| Roland 2 | radar di ricerca e d'inseguimento; canale ottico | ogni tempo col radar; l'ottico si usa di giorno contro bersagli bassissimi o sotto disturbo; nessun mirino termico nell'epoca | `[WP-ROLAND]` `[D04]` **[M]** |
| Stinger | cercatore IR (IR/UV dal 1983 nel POST); il tiratore deve **vedere** e identificare | nubi e notte lo limitano molto; IFF a bordo | `[D04]` **[M]** |
| Vulcan | radar solo di distanza; mira ottica | di giorno | `[D04]` **[M]** |
| HAWK (PIP II) | radar; inseguitore elettro-ottico TV (TAS) dal 1983–86 | radar ogni tempo (pioggia: `[D06]` §2.5); il TAS solo di giorno col bel tempo | `[D04]` **[M]** |
| Patriot, Nike | radar | pioggia e clutter di volume (`[D06]` §2.5, §3.1) | `[D06]` **[A]** |
| Caccia (F-15, F-16, F-4, Tornado F2/F3) | radar, missili IR, **riconoscimento a vista** | di notte e fra le nubi l'identificazione a vista è difficile; i missili IR soffrono le nubi; nessun IRST sui caccia NATO di prima linea dell'epoca **[B]** | `[D04]` |

- **Conseguenza**: con nubi basse, notte e foschia il Prizrak affronta solo la parte radar della difesa; con cielo
  limpido di giorno anche ottici, Stinger e caccia a vista. La scia (§4) riaccende la parte ottica anche di notte con
  la Luna.
- **Simmetria**: le stesse regole valgono per i sistemi del Patto (canali ottici dei SAM, Strela, caccia senza visori)
  e per i sensori del Prizrak.

---

## 8. Astronomia

### 8.1 Sole e crepuscoli

- **Definizioni** **[A]**: crepuscolo civile fino a Sole a −6°, nautico fino a −12°, astronomico fino a −18° sotto
  l'orizzonte; alba e tramonto col bordo superiore a −0,833° (rifrazione e semidiametro) `[USNO]`.
- **Posizione del Sole**: algoritmo semplificato della NOAA, errore di qualche decimo di grado; già scritto nel progetto
  gemello (`nucleo/sole.hpp`) `[688-COD]` **[A]**.
- **Durate** CALCOLO (minuti per fase, mattino o sera):

  | Latitudine | Data | Civile | Nautico | Astronomico |
  |---|---|---|---|---|
  | 35,7°N (Teheran) | 15/1 | 28 | 31 | 31 |
  | | 15/7 | 29 | 36 | 40 |
  | 50,5°N (Fulda) | 15/1 | 38 | 41 | 39 |
  | | 21/3 | 33 | 38 | 40 |
  | | 15/7 | 43 | 61 | 134 (la notte astronomica quasi non arriva) |
  | 56,3°N (Danimarca) | 15/1 | 45 | 48 | 45 |
  | | 15/7 | 58 | il Sole resta sopra −12,5°: crepuscolo nautico tutta la notte | — |
  | 69,0°N (Kola) | 15/1 | 126 | 86 | 72 |
  | | 15/7 | Sole di mezzanotte | — | — |

### 8.2 Illuminamento al suolo: valori di riferimento

Cielo sereno, valori tabulati da `[SCHL]` **[A]** (stessi valori usati dal progetto gemello `[688-COD]`):

| Condizione | Lux |
|---|---|
| Sole allo zenit | 129 000 |
| Sole a 30° | 46 300 |
| Sole a 10° | 11 100 |
| Sole all'orizzonte (0°) | 759 |
| Sole a −3° | 79 |
| **Fine del crepuscolo civile (−6°)** | **3,41** |
| Sole a −9° | 0,116 |
| **Fine del crepuscolo nautico (−12°)** | **0,00806** |
| Sole a −15° | 0,00202 |
| **Fine del crepuscolo astronomico (−18°)** | **0,000645** |
| Luna piena allo zenit | 0,267 |
| Stelle più luminescenza del cielo, senza Luna | 0,002 |
| Solo stelle | 0,0002 |
| Notte coperta senza Luna | 0,0001 |

- Altre fonti danno 0,05–0,3 lux per la Luna piena serena (secondo altezza e distanza) `[WP-ILL]` **[M]**.
- **Giorno coperto**: 1000–2000 lux a mezzogiorno, fino a ~100 lux con nubi molto scure `[WP-ILL]` **[M]**. Per
  l'irradianza solare vale la formula di Kasten e Czeplak della §6.2 **[A]**; per la notte il progetto gemello toglie
  fino all'85% della luce di Luna e stelle col coperto `[688-COD]` **[B]**.
- **Riflesso delle città** sulle nubi basse: in Germania Ovest e nel Benelux il fondo notturno coperto è più chiaro di
  0,0001 lux; misure fino a 0,0005 lux `[688-NOTE]` B §3.3 **[M]**. Valore per città: lacuna.

### 8.3 La Luna: fase, altezza e luce

- **Posizione**: Meeus, *Astronomical Algorithms* cap. 47 ridotto ai termini maggiori (1–2°), già nel progetto gemello
  (`nucleo/sagoma_notte.hpp`) `[688-COD]` **[M]**.
- **Fase e luminosità** (legge di Allen, usata da Krisciunas e Schaefer) **[A]** `[KS91]`: con angolo di fase i (0 =
  piena, 180 = nuova) la magnitudine è `m(i) = −12,73 + 0,026·|i| + 4·10⁻⁹·i⁴`. Illuminamento su un piano orizzontale:

      E = 0,267 · 10^(−0,4 · (0,026·|i| + 4·10⁻⁹·i⁴)) · sin h · 10^(−0,4 · k · (X − 1))

  con h altezza della Luna, X massa d'aria (Kasten-Young), k ≈ 0,2–0,3 magnitudini per massa d'aria **[M]**.
- CALCOLO (k = 0,25), lux:

  | Fase | i | h = 60° | h = 30° | h = 10° |
  |---|---|---|---|---|
  | piena | 0° | 0,22 | 0,11 | 0,016 |
  | gibbosa | 45° | 0,075 | 0,036 | 0,005 |
  | quarto | 90° | 0,020 | 0,010 | 0,0015 |
  | falce | 120° | 0,006 | 0,003 | 0,0004 |
  | falce sottile | 150° | 0,001 | 0,0005 | 0,0001 |

  Il **quarto di Luna dà un decimo della piena**, non la metà **[A]**.
- **Altezza massima** della Luna piena a 50,5°N (CALCOLO **[A]**): in inverno 63–68° (la piena sta dove il Sole sta
  d'estate), in estate 11–16°. Le notti di Luna piena d'inverno sono le più chiare dell'anno; quelle d'estate hanno la
  Luna bassa e lunghe ombre.
- **Luna bassa dietro il bersaglio**: lo stacca come sagoma; il progetto gemello lo tratta con un fattore ×1,5 entro 30°
  di rilevamento `[688-COD]` **[B]**.

### 8.4 Fianco nord: notte polare, Sole di mezzanotte, aurora

- CALCOLO **[A]** (criterio −0,833°):

  | Luogo | Notte polare | Sole di mezzanotte | Sole massimo il 21/12 |
  |---|---|---|---|
  | Murmansk (68,97°N) | 3/12 – 11/1 (40 giorni) | 22/5 – 23/7 | −2,4° |
  | Bardufoss (69,06°N) | 2/12 – 12/1 | 22/5 – 23/7 | −2,5° |
  | Bodø (67,27°N) | nessuna (il Sole sfiora l'orizzonte) | 1/6 – 13/7 | −0,7° |

  In pieno inverno a Kola il "giorno" è un crepuscolo civile di qualche ora: luce sufficiente per volare a vista basso,
  non per la TV a distanza (STIMA **[B]**).
- **Aurora**: classi di luminosità internazionali (IBC) **[A]** `[IBC]`: I = 1 kR (come la Via Lattea); II = 10 kR (come
  cirri sottili illuminati dalla Luna); III = 100 kR (come cumuli illuminati dalla Luna); IV = 1000 kR, **illumina il
  suolo come la Luna piena** e fa ombre (rara).
- Sotto l'ovale aurorale (Norvegia settentrionale, Kola) l'aurora si vede quasi in ogni notte serena d'inverno **[M]**.
  Il ciclo solare 22 ebbe il massimo nel 1989; la tempesta geomagnetica del 13 marzo 1989 portò l'aurora molto a sud
  **[A]** (conoscenza consolidata). Scenario possibile: "notte senza Luna ma con aurora IBC III".
- **Neve e Luna**: con albedo 0,8–0,9 la neve sotto la Luna rende il paesaggio chiaro; un aereo o un mezzo scuro spicca
  (§5.3) **[M]**.

---

## 9. Implicazioni per il gioco

### 9.1 Riepilogo dei modelli e dei costi

| Fenomeno | Modello | Pre-calcolo | Costo al passo fisso | Conf. del modello |
|---|---|---|---|---|
| Stato meteo | generatore deterministico a regimi `[688-21]` + profilo verticale | 24–72 h a passo orario a inizio missione | interpolazione | [A] metodo, [B] tarature |
| Nubi | strati per cella (base, cima, ottavi, genere) | orario | test della linea di vista contro 1–4 piani per cella | [M] |
| Visibilità | Koschmieder con β(z) | orario | 1 esponenziale | [A] |
| Turbolenza | MIL-F-8785C, filtri di Dryden | — | 3 filtri del 2° ordine per l'aereo del giocatore; scalare per l'IA | [A] |
| Ghiaccio | indice da LWC e T, accumulo E·LWC·V | — | 1 moltiplicazione | [M] |
| Scie | Schmidt-Appleman | tabella **globale** T_LC(p, η, U) | 1 consultazione di tabella per aereo | [A] |
| Persistenza | UR_ghiaccio ≥ 100% | — | 1 confronto | [A] |
| Scoperta visiva | Andrews + soglia da illuminamento | lux per ora | 1 esponenziale e un'area per coppia osservatore–bersaglio, a 1–2 Hz | [A] base, [B] notte |
| Termico | bilancio superficiale 1D per classe di materiale | curve per classe e stato meteo | consultazione + decadimenti esponenziali | [B] |
| Laser e TV | Kruse/Kim e soglia di contrasto | — | 1 esponenziale | [M] |
| Balistica | vento per quota | — | integrazione della caduta (già nel motore delle armi) | [A] |
| Astronomia | NOAA per il Sole, Meeus ridotto per la Luna `[688-COD]` | ogni minuto di gioco | trascurabile | [A] |

### 9.2 Che cosa pre-calcolare

1. **Tabella delle scie, una volta per tutte** (non dipende dal teatro): `T_LC[p][η][U]` con p = 150–500 hPa ogni
   25 hPa, η = 0,05–0,45 ogni 0,05, U = 0–1 ogni 0,1: 15 × 9 × 11 = 1485 valori. Interpolazione trilineare: errore
   < 0,1 K (STIMA dalla regolarità delle curve, §4.3).
2. **Per missione e per ora**: profilo T(z), UR(z), vento(z) per cella; base e cima dello strato delle scie per i
   motori del Prizrak e per i tipi NATO più comuni; zero termico; strati di nubi; visibilità.
3. **Curve termiche** per classe di materiale e stato meteo (§6.7).
4. **Astronomia** del giorno: alba, tramonto, crepuscoli, sorgere e tramonto della Luna, fase; illuminamento al minuto.
5. **Trasmittanze IR** per banda e quota: `[D06]` §5.2.

### 9.3 Parametri nei file dati [proposta]

- `teatri/<teatro>/clima.json`: per mese e ora, statistiche ERA5 (§2.2–2.5): T, Td, nubi per strato, frequenze di
  copertura, precipitazione, vento; per mese, profili IGRA2 per livello (§2.6) e distribuzione del getto.
- `teatri/<teatro>/regimi.json`: regimi sinottici, durate, matrici di transizione, strati di nubi per regime (§3.3),
  tassi degli eventi rari (polar low, shamal, temporali).
- `meteo/scie.bin`: la tabella T_LC globale (§9.2).
- `aerei/<tipo>.json`: `eta_secco`, `eta_postbruciatore` (Prizrak 0,25 e 0,10, **[B]**), numero e distanza dei motori
  (per la scia doppia), area apparente per aspetto (per la scoperta visiva), colore e contrasto proprio.
- `materiali.json`: α, ε, k, ρ, c o capacità di nodo, coefficiente d'evaporazione (§6.3).
- `mezzi/<tipo>.json`: parti calde con ΔT₀ e τ (§6.4).
- `sensori/<tipo>.json`: banda, guadagno di luce K, sensibilità termica, campo, ingrandimento, soglia di contrasto.
- `osservatori.json`: β per classe di osservatore (pilota non allertato, in pattuglia, allertato; posto di osservazione
  a terra), numero di occhi.

### 9.4 Briefing ed editor

- **Briefing** (un pannello METEO alla maniera di `[688-21]` §5.3, con i termini russi della §3.8):
  - plafond e cime per strato, visibilità, precipitazione, zero termico, ghiaccio, turbolenza;
  - vento al suolo e in quota sulla rotta, getto;
  - **strato delle scie** previsto per il Prizrak (es. «СЛЕД 8400–14000 м»), con l'errore della §3.8;
  - **astronomia**: alba, tramonto, crepuscoli, Luna (fase in %, sorgere e tramonto, altezza massima), aurora a nord;
  - **termico**: ore previste di crossover per mezzi e sfondo del bersaglio;
  - tendenza (fronte in arrivo, «УХУДШЕНИЕ К 03:00»).
- **Scelte del giocatore**: ora di decollo e di attacco (Luna, crepuscolo, crossover), quota di crociera sotto o sopra
  lo strato delle scie, rotta lontana da celle temporalesche, armi secondo il tempo previsto (laser o TV se sereno,
  bombe col radar se coperto).
- **Editor**: meteo fisso, regime fissato o generatore; data e ora libere; opzioni di realismo: «scie: realistiche /
  sempre / mai», «previsione: perfetta / d'epoca», «termico: fisico / semplificato».
- **Debriefing**: tempo vero e tempo previsto a confronto; dove la scia si è formata; chi ha visto il Prizrak e con
  quale sensore.

### 9.5 Casi di prova numerici

Ogni caso ha un valore atteso calcolato in questo dossier; servono da test di regressione del codice C++.

1. **Scia su Fulda, gennaio, 9000 m** (CALCOLO, `[IGRA2]` Meiningen 1981–1990): T media −50,8 °C, p ≈ 304 hPa.
   - η = 0,27: G = 1,945 Pa/K; T_LM = −40,1 °C; T_LC(U=0) = −49,8 °C; T_LC(U=0,4) = −48,2 °C.
   - −50,8 < −49,8 → **scia SÌ anche in aria secca**, margine 1,0 K.
   - Persistenza: serve U ≥ e_I/e_L = 0,606; con U = 0,4 (UR_ghiaccio 0,66) la scia è **breve** (< 20 s, circa 5 km
     dietro l'aereo a 250 m/s); con U = 0,7 (UR_ghiaccio 1,15) è **persistente**.
   - Col postbruciatore (η = 0,10): T_LC(U=0) = −51,8 → in aria secca **NO**; con U = 0,4 T_LC = −50,2 → **sì** al
     limite.
   - Climatologia: scia certa nel 57% dei sondaggi, 76% con l'umidità misurata, possibile nel 100% (§4.6).
2. **Scia su Fulda, luglio, 9000 m**: T media −38,0 °C, p ≈ 315 hPa, η = 0,27: T_LM = −39,7 °C → **NO** anche in aria
   satura. Base mediana dello strato: 10 700 m.
3. **Murmansk, gennaio**: base mediana dello strato 6500 m (10° percentile 5100 m): a 7000 m la scia si forma nella
   maggior parte dei giorni.
4. **Formula approssimata di Schumann**: per G = 1,868 Pa/K deve dare −40,58 °C contro −40,54 °C esatti (scarto
   ≤ 0,05 K).
5. **Crossover, luglio, 50°N, sereno, vento 2 m/s**: corazza di 25 mm contro erba alle **06:20** solari (alba 04:08),
   contrasto < 1 K fra le 06:10 e le 06:40; secondo crossover alle 22:30. Con vento 6 m/s: 05:50 e 21:00. Coperto 8/8:
   escursione della corazza 14 K invece di 48 K.
6. **Andrews**: caccia frontale 10 m², 300 m/s, aria limpida, avvicinamento da distanza infinita: r₅₀ = β·A/(ṙ·ln 2) =
   818 m (β = 17 000) e 6,73 km (β = 140 000). Partendo da 40 km: 790 m e 5,76 km. Con R = 30 km (da 40 km): 640 m
   e 3,1 km.
7. **Notte**: stessa scena, pilota allertato, R = 30 km: Luna piena 1,0 km; stelle 400 m (§5.3).
8. **Scia vista da terra**: 5 km × 60 m a 80 km, R = 100 km, 60 s di ricerca non allertata: P = 0,99 (§4.5).
9. **Luna**: quarto di Luna a 30° di altezza: 0,0097 lux; piena a 60°: 0,22 lux (§8.3).
10. **Crepuscolo**: Sole a −6° → 3,41 lux; a −12° → 0,00806 lux `[SCHL]`.
11. **Notte polare**: Murmansk dal 3/12 all'11/1; Sole massimo il 21/12 a −2,4°.
12. **Laser 1,06 µm**: V = 10 km → β = 0,167/km e τ(8 km) = 0,26; V = 3 km → τ = 0,002 (§7.1).
13. **Ghiaccio**: riscaldamento cinetico a 250 m/s = 26,4 K; accumulo con LWC 0,5 g/m³, 150 m/s, E = 0,5:
    37 g/(m²·s).
14. **Turbolenza**: h = 100 m, W20 = 15 m/s → σ_w = 1,5 m/s, L_w = 100 m.
15. **Bomba**: sgancio a 200 m (t = 6,4 s), errore di vento 3 m/s → 19 m.
16. **Radianza**: in 8–12 µm a 300 K, dL/dT = 0,63 W/(m²·sr·K), cioè 1,64%/K.

---

## 10. Lacune note e bibliografia

### 10.1 Lacune

1. **Visibilità osservata e frequenza della nebbia** per i teatri: ERA5 non la dà; servono i rapporti orari delle
   stazioni (ISD/ICOADS) o le schede climatiche USAFETAC (OCDS), **non trovate online**. Le quartili di visibilità di
   Fulda della RAND (tab. 7) sono illeggibili nella copia digitale.
2. **Definizione esatta** della tabella CIA 1979 (nubi a 300 m nel 57% del tempo in gennaio): sembra alta rispetto a
   RAND ed ERA5; non si sa se sia plafond, copertura qualsiasi o media di più stazioni.
3. **Studi CIA specifici sul meteo del Centro Europa**: non trovati; trovato solo il paragrafo meteo dello studio
   sull'operazione aerea `[CIA79]` e una scheda sul servizio meteo sovietico e tedesco orientale (pagina non leggibile).
4. **Iran in quota**: i radiosondaggi di Teheran 1981–1990 sono troppo pochi; servono i livelli di pressione ERA5 dal
   Copernicus CDS (account).
5. **Umidità in quota** negli anni '80: sonde poco affidabili sotto −40 °C; la frequenza di sovrassaturazione sul
   ghiaccio per teatro (§2.6) è presa da MOZAIC 1995–97 sul Nord Atlantico e l'Europa, non per la Turchia, l'Iran o
   l'Artico.
6. **Motori sovietici**: TSFC di crociera di R-79, RD-33, AL-31F e quindi η: valori **[B]**. Effetto dello scarico
   schermato sulla visibilità iniziale della scia: nessun dato.
7. **Additivi antiscia** degli anni '50–'60 e prassi sovietica per evitare le scie (regolamenti, manuali): non trovati.
8. **Visibilità delle scie di notte**: solo osservazioni amatoriali; nessuno studio sulla portata con la Luna.
9. **Modello di Andrews per piloti militari**: β misurato su piloti civili; per piloti da caccia e osservatori a terra
   servirebbe una taratura (ad es. su prove di intercettazione a vista: non trovate).
10. **Soglia di contrasto notturna**: la legge della §5.3 è una calibrazione del progetto gemello su pochi punti; le
    curve originali di Blackwell (1946) non sono state rilette.
11. **Visori**: date esatte di ANVIS (1986 o 1989), prestazioni dell'ONV-1 sovietico e sua data di adozione.
12. **Raffreddamento dei mezzi corazzati** dopo lo spegnimento: nessuna curva misurata trovata; i τ della §6.4 sono
    stime.
13. **Modello termico**: non validato su misure (servirebbero i dati del programma SWOE o del modello TCM2 dell'esercito
    USA). Superfici verticali e orientate non trattate.
14. **Coefficienti di estinzione di massa** di fumi e polveri a 1,06 µm, 3–5 e 8–12 µm (rapporti DTIC citati, non
    letti); soglia dei cercatori laser sovietici.
15. **Shamal**: frequenze mensili e visibilità per il Golfo e l'Iraq (manuali NEPRF della US Navy, non trovati).
16. **Durate del brutto tempo** in Germania (RAND §II.6): curve non leggibili nella copia.
17. **Ghiaccio sui materiali assorbenti** e sulla RCS: nessun dato.
18. **Tabella MIL-F-8785C sopra i 600 m** (intensità per probabilità di superamento): da rileggere sulla norma.
19. **Riflesso delle città** sul fondo notturno per Germania, Danimarca e Turchia: nessun valore per luogo.

### 10.2 Bibliografia

**Dati scaricati ed elaborati in questa sessione**

| Sigla | Fonte | URL |
|---|---|---|
| `[ERA5]` | H. Hersbach et al., «The ERA5 global reanalysis», *Q. J. R. Meteorol. Soc.* 146, 2020 | https://doi.org/10.1002/qj.3803 |
| `[OM]` | Open-Meteo, Historical Weather API (ERA5) | https://open-meteo.com/en/docs/historical-weather-api |
| `[IGRA2]` | NOAA NCEI, Integrated Global Radiosonde Archive v2 (stazioni GMM00010548, DAM00006181, NOM00001152, RSM00022008, TUM00017130, IRM00040754, SAM00040416) | https://www.ncei.noaa.gov/products/weather-balloon/integrated-global-radiosonde-archive |

**Documenti militari e governativi**

| Sigla | Fonte | URL |
|---|---|---|
| `[RAND-2401]` | R. E. Huschke, R. R. Rapp, C. Schutz, *Military Weather Calculations for the NATO Theater: Weather and Warplanes VIII*, RAND R-2401-AF, aprile 1980 | https://web.archive.org/web/2023id_/https://apps.dtic.mil/sti/pdfs/ADA088549.pdf |
| `[CIA79]` | CIA, *The «Air Operation»: A Warsaw Pact Strategy for Achieving Air Superiority*, SR 79-10137C, ottobre 1979 (paragrafo «Weather») | https://archive.org/details/cia-readingroom-document-0000969827 |
| `[AWS81]` | Air Weather Service, *Forecasting Aircraft Condensation Trails*, AWS/TR-81/001, settembre 1981 (ristampa di AWSM 105-100, 1960) | https://web.archive.org/web/2023id_/https://apps.dtic.mil/sti/pdfs/ADA111876.pdf |
| `[PET93]` | J. L. Peters, *New Techniques for Contrail Forecasting*, AWS/TR-93/001, agosto 1993 | https://web.archive.org/web/2023id_/https://apps.dtic.mil/sti/pdfs/ADA269686.pdf |
| `[BJ92]` | Bjornson, *SAC Contrail Formation Study*, USAFETAC/PR-92/003, 1992 (scaricato, non letto) | https://web.archive.org/web/2023id_/https://apps.dtic.mil/sti/pdfs/ADA254410.pdf |
| `[GAO97]` | GAO, *Operation Desert Storm: Evaluation of the Air Campaign*, GAO/NSIAD-97-134, 1997 | https://www.govinfo.gov/content/pkg/GAOREPORTS-NSIAD-97-134/html/GAOREPORTS-NSIAD-97-134.htm |
| `[MIL-8785C]` | MIL-F-8785C, modello di turbolenza di Dryden (riportato dalla documentazione MathWorks) | https://www.mathworks.com/help/aeroblks/drydenwindturbulencemodelcontinuous.html |
| `[FAA-AIM]` | FAA, *Aeronautical Information Manual*, cap. 7, definizioni d'intensità del ghiaccio | https://www.faa.gov/air_traffic/publications/atpubs/aim_html/chap7_section_1.html |

**Letteratura scientifica**

| Sigla | Fonte | URL |
|---|---|---|
| `[SCH96]` | U. Schumann, «On conditions for contrail formation from aircraft exhausts», *Meteorol. Z.* 5, 4–23, 1996 | https://doi.org/10.1127/metz/5/1996/4 |
| `[SCH05]` | U. Schumann, «Formation, properties and climatic effects of contrails», *C. R. Physique* 6, 549–565, 2005 | https://comptes-rendus.academie-sciences.fr/physique/item/10.1016/j.crhy.2005.05.002.pdf |
| `[GIE99]` | K. Gierens et al., «A distribution law for relative humidity in the upper troposphere and lower stratosphere derived from three years of MOZAIC measurements», *Ann. Geophys.* 17, 1218–1226, 1999 | https://angeo.copernicus.org/articles/17/1218/1999/ |
| `[KAR09]` | B. Kärcher et al., «Factors controlling contrail cirrus optical depth», *Atmos. Chem. Phys.* 9, 6229–6254, 2009 | https://acp.copernicus.org/articles/9/6229/2009/ |
| `[SON94]` | D. Sonntag, «Advancements in the field of hygrometry», *Meteorol. Z.* 3, 51–66, 1994 (formule di saturazione) | https://doi.org/10.1127/metz/3/1994/51 |
| `[AND89]` | J. W. Andrews, «Modeling of Air-to-Air Visual Acquisition», *Lincoln Laboratory Journal* 2(3), 475–482, 1989 | https://archive.ll.mit.edu/publications/journal/pdf/vol02_no3/2.3.9.airtoairvisual.pdf |
| `[AND91]` | J. W. Andrews, *Unalerted Air-to-Air Visual Acquisition*, MIT LL ATC-152, 1991 | https://archive.ll.mit.edu/mission/aviation/publications/publication-files/atc-reports/Andrews_1991_ATC-152_WW-15318.pdf |
| `[KS91]` | K. Krisciunas, B. E. Schaefer, «A model of the brightness of moonlight», *PASP* 103, 1033–1039, 1991 | https://doi.org/10.1086/132921 |
| `[HAUR]` | B. Haurwitz, «Insolation in relation to cloudiness and cloud density», *J. Meteorol.* 2, 154–166, 1945 | https://doi.org/10.1175/1520-0469(1945)002<0154:IIRTCA>2.0.CO;2 |
| `[KC80]` | F. Kasten, G. Czeplak, «Solar and terrestrial radiation dependent on the amount and type of cloud», *Solar Energy* 24, 177–189, 1980 | https://doi.org/10.1016/0038-092X(80)90391-6 |
| `[BRUT]` | W. Brutsaert, «On a derivable formula for long-wave radiation from clear skies», *Water Resour. Res.* 11, 742–744, 1975 | https://doi.org/10.1029/WR011i005p00742 |
| `[WATM]` | J. H. Watmuff, W. W. S. Charters, D. Proctor, «Solar and wind induced external coefficients for solar collectors», *COMPLES* 2, 1977 (h = 5,7 + 3,8 u) | — (citazione standard, non riletta) |
| `[KIM01]` | I. I. Kim, B. McArthur, E. Korevaar, «Comparison of laser beam propagation at 785 nm and 1550 nm in fog and haze», *Proc. SPIE* 4214, 2001 | https://doi.org/10.1117/12.417512 |
| `[KRUSE]` | P. W. Kruse, L. D. McGlauchlin, R. B. McQuistan, *Elements of Infrared Technology*, Wiley, 1962 (già in `[D06]`) | — |
| `[SENS17]` | «Target Detection over the Diurnal Cycle Using a Multispectral Infrared Sensor», *Sensors* 17(1), 56, 2017 | https://www.ncbi.nlm.nih.gov/pmc/articles/PMC5298629/ |
| `[SPIE-MINE]` | «Analysis of IR signatures of surface and buried antitank landmines», *Proc. SPIE* 4394, 2001 | https://doi.org/10.1117/12.445475 |
| `[SOAK15]` | «Analysis and modeling of the thermal soak phase of a vehicle», Northumbria University, 2015 | https://nrl.northumbria.ac.uk/id/eprint/36294 |
| `[INCR]` | F. P. Incropera, D. P. DeWitt, *Fundamentals of Heat and Mass Transfer* (proprietà dei materiali; libro protetto, valori standard) | — |
| `[AMS-ICE]` | classi di LWC per il ghiaccio (tabella dei previsori), AMS | https://ams.confex.com/ams/pdfpapers/105941.pdf |
| `[EUMET-ICE]` | EUMETRAIN, modulo sul ghiaccio in volo | https://resources.eumetrain.org/data/2/253/print_2.htm |

**Riferimenti tecnici e divulgativi**

| Sigla | Fonte | URL |
|---|---|---|
| `[SCHL]` | P. Schlyter, *Radiometry and photometry in astronomy* (tabella dell'illuminamento con l'altezza del Sole) | https://stjarnhimlen.se/comp/radfaq.html |
| `[USNO]` | US Naval Observatory, definizioni di alba, tramonto e crepuscoli (riportate da PyEphem) | https://rhodesmill.org/pyephem/rise-set.html |
| `[IBC]` | Bureau of Meteorology (Australia), *The Aurora*, classi IBC; WMO Cloud Atlas, luminosità delle aurore | https://www.sws.bom.gov.au/Category/Educational/Space%20Weather/The%20Aurora/Aurora.pdf ; https://cloudatlas.wmo.int/en/polar-aurora-brightness.html |
| `[WMO-CA]` | WMO, *International Cloud Atlas* (generi e stadi delle nubi) | https://cloudatlas.wmo.int |
| `[WMO8]` | WMO-No. 8, *Guide to Instruments and Methods of Observation* | https://library.wmo.int/idurl/4/68695 |
| `[WP-ILL]` | Wikipedia, *Illuminance* (valori tipici) | https://en.wikipedia.org/wiki/Illuminance |
| `[WP-RAPIER]` | Wikipedia, *Rapier (missile)* | https://en.wikipedia.org/wiki/Rapier_(missile) |
| `[WP-ROLAND]` | Wikipedia, *Roland (missile)* | https://en.wikipedia.org/wiki/Roland_(missile) |
| `[WP-PVS5]` | Wikipedia, *AN/PVS-5* (anche ANVIS) | https://en.wikipedia.org/wiki/AN/PVS-5 |
| `[ANVIS]` | SPIE, «Development of an Aviator's Night Vision Imaging System (ANVIS)», *Proc. SPIE* 250 | https://doi.org/10.1117/12.959431 |
| `[GS-MI24PN]` | GlobalSecurity, Mi-24PN (cenno all'ONV-1) | https://www.globalsecurity.org/military/world/russia/mi-24pn.htm |
| `[SHAMAL]` | Wikipedia, *Shamal (wind)* | https://en.wikipedia.org/wiki/Shamal_(wind) |
| `[MB-LUNA]` | Metabunk, scie illuminate dalla Luna (osservazioni amatoriali) | https://www.metabunk.org/threads/what-is-this-moonlit-contrail-cross.3790/ |
| `[MB-DIST]` | Metabunk, distanza massima di visibilità di una scia (osservazioni amatoriali) | https://www.metabunk.org/goto/post?id=143478 |

**Progetto e progetto gemello**

| Sigla | Fonte |
|---|---|
| `[D01]`…`[D06]` | dossier 01–06 di questo progetto, `docs/ricerca/` |
| `[688-21]` | `/home/randolph/Claude/melchior-688/docs/ricerca/21_meteo_e_mare.md` |
| `[688-NOTE]` | `/home/randolph/Claude/melchior-688/docs/ricerca/21_note/` (A climatologia, B sensori, C mezzi, D briefing) |
| `[688-COD]` | `/home/randolph/Claude/melchior-688/engine/nucleo/include/nucleo/sole.hpp` e `sagoma_notte.hpp` (Sole NOAA, Luna di Meeus, illuminamento e soglie notturne) |
