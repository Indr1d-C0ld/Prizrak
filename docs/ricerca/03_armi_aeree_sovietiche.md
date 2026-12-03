# 03 — Armi aeree sovietiche 1983–1989 (dossier tecnico per «Prizrak»)

> Ambito: armamento reale che un caccia-attaccante della VVS poteva portare in una guerra ipotetica contro la NATO tra
> il 1983 e il 1989. Per ogni arma: date, masse, dimensioni, guida, inviluppo, precisione, lanciatore, aerei, adattabilità
> a una baia interna, bersagli. Poi l'accoppiamento arma–bersaglio, i parametri per la simulazione fisica e le
> configurazioni di carico del Prizrak (aereo fittizio).
> Riferimento di progetto: `docs/00_VISIONE.md`, §8 e §8.1.
> Compilato: 30 ottobre 2026.

---

## 0. Convenzioni e avvertenze

**Unità.** Metriche: m, km, kg, km/h, m/s, g (carico). Le portate sono **di lancio** salvo diversa indicazione.

**Confidenza** (marcata su ogni dato):
- **[A]** alta: fonte primaria, oppure due o più fonti indipendenti concordi.
- **[M]** media: una sola fonte affidabile, oppure conoscenza consolidata non riverificata in questa sessione (*n.v.*).
- **[B]** bassa: stima del compilatore, fonte debole (forum, catalogo pubblicitario) o fonti in conflitto.

**Sigle delle fonti.** Tra parentesi quadre, es. `[AW-X29L]`. URL completi accanto ai dati di ogni scheda e nella §10.
- `AW-…` = sito *Ugolok neba* (airwar.ru), enciclopedia russa con bibliografia (Markovskij, Perov, Angel'skij). Buona per
  le descrizioni, a volte confusa nelle tabelle.
- `RUW-…` / `ENW-…` = Wikipedia russa / inglese. Usata solo come incrocio.
- `AC-…` = armedconflicts.com (valka.cz), database ceco.

**Trappola principale: i cataloghi d'esportazione degli anni '90.** Molti numeri che circolano (KAB-1500L «da 15 km a
1700 km/h», Kh-29TE «30 km», Kh-25MT, Kh-58U «250 km», Kh-59M, OFAB-500U, SPBE-D, R-73M) vengono da saloni MAKS e da
listini Rosoboronexport del 1993–2000. Descrivono armi nuove o migliorate. Qui sono escluse o marcate.

**Colonna «1983–89».** `sì` = in servizio nel periodo; `marginale` = adottata a fine periodo, in prove di stato o pochi
esemplari; `no` = anacronismo.

**Baia interna.** Nessun aereo tattico sovietico degli anni '80 aveva baie interne per armi guidate. Le valutazioni di
compatibilità della §1–3 sono quindi **analisi del compilatore** [B] fondate su dimensioni e lanciatori reali.

---

## 1. Quadro riassuntivo: disponibilità per data

| Arma | Adozione in servizio | 1983–89 | Note sulla data |
|---|---|---|---|
| Kh-25ML (laser) | 1981 [A] `[AW-X25ML]` `[RUW-X25]` | sì | Famiglia Kh-25M adottata insieme. |
| Kh-25MR (radiocomando) | 1981 [A] `[AW-X25MR]` `[RUW-X25]` | sì | |
| Kh-25MP (antiradar) | 1981 [A] `[AW-X25MP]` `[RUW-X25]` | sì | La variante MPU ha data non trovata [B]. |
| Kh-25MT (TV), MTP (termica), MA | presentate al MAKS 1993–99 [M] `[AW-X25MT]` | **no** | Escluse. |
| Kh-29L / Kh-29T | 1980 [A] `[RUW-X29]` `[AW-X29L]` | sì | |
| Kh-29TE, Kh-29TD | anni '90 [M] `[RUW-X29]` | **no** | Export / sviluppi. |
| Kh-58 | 1978 `[RUW-X58]`, 1980 `[AW-X58]`, 1982 sul Su-24M `[ENW-KH58]` [M] | sì | Date discordi ma tutte < 1983. |
| Kh-58U | 1991 [M] `[ENW-KH58]` | **no** | Escluso. |
| Kh-31P | 1988 [M] `[RUW-X31]`; prove congiunte 1988–89 su Su-24M e MiG-27M `[AW-X31P]` | **marginale** | Usabile solo in scenari 1988–89. |
| Kh-31A | prove di stato 20/4–7/12/1989, 8 lanci; non adottato prima del crollo dell'URSS `[AW-X31P]`; «1989» per `[RUW-X31]` [B] | **no** | Al massimo «prototipo» in scenario fine 1989. |
| Kh-59 «Ovod» | 1980 `[RUW-X59]`; prove su Su-17M4 concluse nel 1984, poi solo Su-24M `[AW-X59]` [M] | sì | Richiede contenitore di guida (vedi scheda). |
| Kh-59M | anni '90 [M] `[RUW-X59]` | **no** | |
| KAB-500L | 1975 `[ENW-KAB500L]` `[CW-KAB]`; «prime versioni 1979» `[AC-KAB500]` [M] | sì | |
| KAB-500Kr | 1984 [M] `[BRE-KAB500KR]` (via estratto di ricerca) | sì | |
| KAB-500-OD | data non trovata [B] | incerta | Vedi lacune. |
| KAB-1500L (F, Pr) | progetto anni '80 `[ENW-KAB1500L]`; nell'armamento del Su-24M adottato il 22/6/1983 `[RUW-SU24]` [M] | sì (probabile) | Data esatta di adozione non trovata. |
| KAB-1500TK (TV-comando) | nell'armamento del Su-24M `[RUW-SU24]` [M] | sì (probabile) | |
| KAB-1500Kr | data non trovata [B] | incerta | Vedi lacune. |
| KAB-500S (satellitare), KAB-…LG | anni 2000 [A] | **no** | |
| R-60M | 1977 `[RUW-R60]` oppure «circa 1982» `[ENW-R60]` [M] | sì | Comunque prima del 1983. |
| R-73 | decreto del 22/6/1984 `[AW-R73]`; «1984» `[ENW-R73]`; «1983» `[RUW-R73]` [A] | sì (dal 1984) | Prime consegne all'estero (RDT) nel 1988 `[AW-R73]`. |
| R-73M (RMD-2), R-74 | anni '90 [M] `[RUW-R73]` `[ENW-R73]` | **no** | |
| R-27R / R-27T | produzione dal 1984 `[RUW-R27]`; adozione formale 1987 [M] `MIS-R27`, da Markovskij e Perov 2005 (*corretto secondo il dossier 29 §1 n. 7, 2026-12-04*) | sì (dal 1984–85) | |
| R-27ER / R-27ET | «adottati nel 1987» ma in servizio sovietico dal 1990 `[RUW-R27]`; 1990 `[ENW-R27]` [M] | **marginale** | Solo scenario fine 1989. |
| R-27P / EP / AE | anni '90 o mai adottati [M] `[ENW-R27]` | **no** | |
| R-24R / R-24T | 1981 (MiG-23ML/P) [M] `[AW-R24]` | sì | Pertinenza bassa: arma del MiG-23. |
| GSh-30-1 (GSh-301) | 14/4/1984 [M] `[AW-GSH301]` | sì | |
| GSh-6-23 | 1974 [M] `[AW-GSH623]` | sì | |
| GSh-23 | 1965 [M] `[AW-GSH23]` | sì | |

---

## 2. Aria-superficie guidate

### 2.1 Kh-25ML (AS-10 «Karen»), laser semiattiva

| Voce | Valore | Conf. |
|---|---|---|
| Designazione | Kh-25ML, izdeliye 713; famiglia modulare Kh-25M (ML laser, MR radiocomando, MP antiradar) | [A] `[AW-X25ML]` `[RUW-X25]` |
| Adozione | 1981 | [A] |
| Massa al lancio | 295–300 kg `[AW-X25ML]`; 299±8 kg `[RUW-X25]` | [A] |
| Testata | Ф-27 (F-27), alto esplosivo; **86–90 kg**. I 140 kg di `[RUW-X25]` sono della Kh-25MR, che ha l'F-27 in due blocchi — *corretto secondo il dossier 29 §1 n. 4, 2026-12-04* | [A] `[AW-X25ML]` `MIS-X25ML` |
| Lunghezza / diametro / apertura | 3705–3750 mm / 275–280 mm / 755–820 mm | [A] |
| Guida | Navigazione proporzionale; coordinatore laser 24N1, campo 2°, angolo massimo di puntamento 30° | [M] `[AW-X25ML]` |
| Portata | min 2,5–3 km, max 8–10 km (10 km lanciando da 4 km di quota) | [A] |
| Quota di lancio | 0,05–5 km | [A] |
| Velocità del vettore | 600–1250 km/h (700–1250 per `[RUW-X25]`) | [A] |
| Velocità del missile | max 600–870 m/s, media 400–450 m/s | [M] |
| Tempo di volo alla portata massima | 15–18 s | [M] `[AW-X25ML]` |
| CEP | 5–10 m, tipico 6 m; dipende da distanza e abilità nell'illuminare | [A] |
| Lanciatore | Rotaia APU-68 (UM, UM2, UM3, -85) | [A] |
| Aerei | MiG-23BN/BM, MiG-27M/K/D, Su-17M2/M3/M4, Su-24M, Su-25 | [A] `[AW-X25ML]` |
| Bersagli | Radar e rampe SAM, aerei in piazzola o ripari leggeri, ponti leggeri, piccole navi, treni | [A] |

**Chi illumina.** L'aereo stesso o una stazione a terra `[AW-X25ML]` [M]. Sistemi di bordo: **Klen-PS** (Su-25, Su-17M3/M4),
**Kaira** e **Kaira-K** (MiG-27K), Kaira-24 nel sistema PNS-24M del Su-24M `[RUW-SU24]` [M]. Con Klen e Prozhektor
serve **picchiare verso il bersaglio** fino all'impatto `[AW-X25MR]` [M]. Con Kaira la torretta orientabile consente lanci
da bassa quota con traiettoria a cabrata `[AW-X29L]` [M]. Il pilota marca il bersaglio sul TV; l'inseguimento automatico
tiene il raggio `[AW-X25ML]` [M].

**Codici laser.** La fonte dice solo che stazione e cercatore hanno soluzioni contro i raggi di altri aerei del gruppo
`[AW-X25ML]` [M]. Nessun dato su codici a frequenza di ripetizione stile NATO (→ §9).

**Meteo.** Umidità e foschia attenuano il raggio; la portata utile c'è solo da quote medie `[AW-X25MR]` [M].
Lunghezza d'onda: 1,06 µm (laser Nd) [M] *n.v.*.

**Baia interna** [B]. Lunghezza 3,75 m e apertura 0,82 m: entra in una baia di 4 × 1 m. Problema: è un'arma **a rotaia**
(APU-68), con accensione sul binario. In baia serve un trapezio estensibile o un eiettore adattato (invenzione di
progetto). Aggancio laser **prima del lancio**: il cercatore deve vedere il punto con la baia aperta.

Fonti: http://www.airwar.ru/weapon/avz/x25ml.html · https://ru.wikipedia.org/wiki/Х-25

### 2.2 Kh-25MP (AS-12 «Kegler»), antiradar

| Voce | Valore | Conf. |
|---|---|---|
| Designazione | Kh-25MP, izdeliye 711/712; versione MPU con banda allargata e piattaforma inerziale | [A] `[AW-X25MP]` `[RUW-X25]` |
| Adozione | 1981 (MP); MPU data non trovata | [A] / [B] |
| Massa | 310–320 kg (315±8) | [A] |
| Testata | 86–90 kg alto esplosivo | [A] |
| Lunghezza / diametro / apertura | 4194 mm (con PRGS-1VP) o 4294 mm (con PRGS-2VP) / 276 mm / 755–820 mm | [A] |
| Cercatore | Passivo radar: PRGS-1VP per banda «A», PRGS-2VP per banda «A1» (lettere sovietiche); settore ±30° in rotta, -40°/+20° in beccheggio | [M] `[AW-X25MP]` |
| Portata | max 40 km `[RUW-X25]`; 2,5–10 km nella tabella di `[AW-X25MP]` (forse a bassa quota). MPU: 3–40 km | [B] conflitto |
| Quota di lancio | 0,05–10 km | [M] |
| Velocità | max 850–920 m/s, media 400–500 m/s | [M] |
| Bersagli dichiarati | Radar di HAWK, Improved HAWK, Nike Hercules; la MPU per Roland e Crotale | [M] `[AW-X25MP]` |
| Lanciatore | APU-68, APU-68UM | [A] |
| Aerei | MiG-23BK, MiG-27M/K/D, Su-17M3/M4, Su-24M, Su-25 | [M] |

**Traiettoria.** Fase autonoma logaritmica; a 27° di angolo sul bersaglio il missile picchia; poi autoguida passiva
`[AW-X25MP]` [M]. La MP base non ha memoria: se il radar si spegne perde il bersaglio. *Correzione:* la testa **PRGS-2VP**
ha una memoria breve del radar spento, di durata non dichiarata; la **PRGS-1VP** riaggancia un altro radar della postazione
[M] `MIS-X25MP` `AW-X27` — *corretto secondo il dossier 29 §1 n. 5, 2026-12-04*. La MPU ha un inerziale che
prolunga la guida e riaggancia `[AW-X25MP]` [M].

**Baia** [B]: come la ML, lunghezza 4,2–4,3 m. Il cercatore deve agganciare **prima del lancio**: serve visibilità
radioelettrica dalla baia (antenna dietro un radome dielettrico, oppure baia aperta).

Fonti: http://www.airwar.ru/weapon/avz/x25mp.html · https://ru.wikipedia.org/wiki/Х-25

### 2.3 Kh-25MR (radiocomando), nota breve

Massa 300–320 kg, testata 140 kg in due blocchi, portata 8–10 km, lunghezza 3,80–3,83 m [M] `[AW-X25MR]`. Guida a
comando radio sul canale Delta; il pilota corregge col cloche seguendo un tracciante; adozione 1981 [A]. Utile di notte
contro bersagli illuminati, ma obbliga a seguire il missile e **emette** sul canale di comando [M]. Nel gioco: arma
secondaria, non prioritaria.

Fonte: http://www.airwar.ru/weapon/avz/x25mr.html

### 2.4 Kh-29L e Kh-29T (AS-14 «Kedge»)

| Voce | Kh-29L (izd. 64L) | Kh-29T (izd. 63) | Conf. |
|---|---|---|---|
| Adozione | 1980 | 1980 | [A] `[RUW-X29]` |
| Massa | 657–660 kg | 660–680 kg | [A] |
| Testata | Penetrante alto esplosivo 317–320 kg, di cui 116 kg di esplosivo; spoletta istantanea o ritardata a scelta del pilota; dispositivo antirimbalzo | idem | [A] `[AW-X29L]` `[RUW-X29]` |
| Lunghezza / diametro / apertura | 3875–3900 / 380 / 1100 mm (timoni 750 mm) | 3875 / 380 / 1100 mm | [A] |
| Cercatore | Laser semiattivo 24N1 | TV passivo «Tubus-2»: 0,4–0,95 µm, illuminazione 50–10 000 lux, campo ricerca 12×16°, inseguimento 2,1×2,8°, 625 righe | [M] `[AW-X29T]` |
| Portata | 2–10 km (8–10) | 3–12 km (8–13 per `[AW-X29T]`) | [A] |
| Quota di lancio | 0,2–5 km | 0,2–10 km (`[RUW-X29]`: max 5 km) | [M] |
| Velocità del vettore | 600–1250 km/h | idem | [A] |
| Velocità del missile | max 600–720 m/s, media 250–350 m/s | max 450 m/s | [M] |
| Tempo di volo (10 km) | 30–40 s (calcolo da velocità media) | idem | [B] |
| CEP | 3,5–4 m | 2,2 m lanciando da 4–5 km | [A] |
| Penetrazione | Circa 1 m di calcestruzzo sotto 3 m di terra `[RUW-X29]`; sulle piste crateri di 12–15 m di diametro e fino a 6 m di profondità `[AW-X29T]` | | [M] |
| Lanciatore | Eiettore AKU-58 / AKU-58-1 (spinta pneumatica, poi accensione) | idem | [A] |
| Aerei | Su-17M2/M3/M4, MiG-27M/D/K, Su-24/Su-24M, Su-25 | Su-17M4, Su-24M, Su-25, MiG-27K | [A] |

**Kh-29L, chi illumina.** Come la Kh-25ML. Due profili `[AW-X29L]` [M]: in picchiata (Klen), traiettoria quasi rettilinea;
oppure con Kaira in tre fasi: volo autonomo in salita, virata verso il bersaglio, picchiata finale. Colpisce dall'alto,
sul tetto delle strutture. In Afghanistan funzionava meglio con un controllore a terra che illuminava `[AW-X29L]` [M].

**Kh-29T, aggancio.** Aggancio **prima del lancio**: il pilota porta il bersaglio sul TV, restringe il campo, conferma.
Dopo il lancio l'aereo è libero di manovrare `[RUW-X29]` `[AW-X29T]` [A]. Il cercatore segue un bordo contrastato. **Solo
di giorno, tempo buono, niente nebbia o foschia** `[AW-X29T]` [M]. Soglia minima 50 lux [M]: la luna piena dà meno di
1 lux (dato fisico noto [M] *n.v.*), quindi di notte serve illuminazione artificiale o non si usa.

**Baia** [B]. Lunghezza 3,9 m, apertura 1,1 m fissa, diametro 0,38 m. Entra in una baia di 4,2 × 1,2 m. Punto forte:
l'**AKU-58 è un eiettore**: spinge il missile lontano dall'aereo prima che il motore si accenda (per non danneggiare la
struttura e non far pompare i motori) `[AW-X58]` [M]. È il lanciatore sovietico più adatto a una baia.
L'AKU-58 pesa 185 kg vuoto ed è lungo 3810 mm, largo 130 mm, alto 220 mm `[AW-X31P]` [M].

Fonti: http://www.airwar.ru/weapon/avz/x29l.html · http://www.airwar.ru/weapon/avz/x29t.html · https://ru.wikipedia.org/wiki/Х-29

### 2.5 Kh-58 (AS-11 «Kilter»), antiradar a lungo raggio

| Voce | Valore | Conf. |
|---|---|---|
| Designazione | Kh-58, izdeliye 112 / D-7, MKB Raduga | [A] `[RUW-X58]` `[AW-X58]` |
| Adozione | 1978 / 1980 / 1982 (Su-24M) secondo la fonte | [M] |
| Massa | 640 kg `[RUW-X58]`, 650 kg `[ENW-KH58]` | [A] |
| Testata | Alto esplosivo 149 kg con 58,5 kg di esplosivo; spoletta di prossimità laser ROV-20 (scoppia sorvolando entro 5 m) più spoletta d'impatto inerziale | [M] `[AW-X58]` |
| Lunghezza / diametro / apertura | 4,8 m / 380 mm / 1,17 m (ali fisse) | [A] `[RUW-X58]` `[ENW-KH58]` |
| Motore | Solido bistadio: 3,6 s di spinta forte (circa 6 t), poi 15 s di crociera a spinta circa sei volte minore | [M] `[AW-X58]` |
| Cercatore | Passivo PRGS-58; bande sovietiche A, A', B, C; insegue anche radar a impulsi e ad agilità di frequenza; memoria («prolongatore») fino a 15 s se il radar si spegne; settore 60° in rotta, +10°/-47° in beccheggio | [M] `[AW-X58]` |
| Portata | 40 km da 200 m; 70 km da 5 km; 100 km da 10 km `[AW-X58]`. Oppure 36 km da bassa quota, 120 da 10 km, 160 da 15 km `[ENW-KH58]` | [M] |
| Velocità | fino a 1195 m/s (M 3,6) `[RUW-X58]` | [M] |
| Tempo di volo | 1–3 min a seconda della distanza (stima) | [B] |
| Batteria | Almeno 200 s di funzionamento | [M] `[AW-X58]` |
| Riscaldamento cinetico | 400–500 °C (struttura in acciaio e titanio) | [M] `[AW-X58]` |
| Lanciatore | Eiettore AKU-58 / AKU-58-1 | [A] |
| Aerei | Su-24M (2 missili), Su-17M3/M4 col contenitore Vyuga, MiG-25BM | [A] |
| Bersagli di progetto | Nike Hercules, HAWK, Improved HAWK, Patriot | [M] `[AW-X58]` |

**Designazione del bersaglio.** Il cercatore del missile riceve frequenza e direzione prima del lancio da un sistema di
localizzazione dell'aereo: «Filin-N» sul Su-24, **«Fantasmagoriya»** sul Su-24M (contenitori intercambiabili L-080 e
L-081, a seconda della banda del radar), «Vyuga-17» (L-086) sui Su-17M3/M4 `[AW-X58]` [M]. Wikipedia inglese chiama
«Fantasmagoria» gli L-086A/B: le sigle sono in conflitto [B]. La progettazione di Vyuga fu premiata nel 1984
`[AW-X58]` [M].

**Profilo.** Dopo il lancio sale finché l'angolo sul bersaglio diventa quello impostato, poi vira e scende in guida
passiva con navigazione proporzionale; prima dell'impatto fa una cabrata `[AW-X58]` [M]. Il pilota è libero subito
dopo il lancio.

**Baia** [B]. 4,8 m di lunghezza e **1,17 m di apertura fissa**: chiede una baia di circa 5,0 × 1,3 m. La versione con
ali ripiegabili per baie interne (Kh-58UShKE) è degli anni 2010 `[RUW-X58]` [A]: fuori epoca. Eiettore AKU-58 adatto.

Fonti: http://www.airwar.ru/weapon/avz/x58u.html · https://ru.wikipedia.org/wiki/Х-58 · https://en.wikipedia.org/wiki/Kh-58

### 2.6 Kh-31P e Kh-31A (AS-17 «Krypton»)

| Voce | Kh-31P (izd. 77P) | Kh-31A (izd. 77A) | Conf. |
|---|---|---|---|
| Inizio sviluppo | 1975 | 1978 | [M] `[RUW-X31]` |
| Prove | Voli di fabbrica da maggio 1982; prove di stato congiunte: 1ª fase dal 22/11/1983, 2ª fase dal 28/8/1984 `[RUW-X31]`; prove congiunte 1988–89 su Su-24M e MiG-27M `[AW-X31P]`. Teste ricevitori in volo su Mi-8 dal 1980 | Prove di stato 20/4–7/12/1989 presso Feodosia su Su-24M: 86 voli, 8 lanci `[AW-X31P]` | [M] |
| Adozione | **1988** `[RUW-X31]` | 1989 per `[RUW-X31]`; **non adottata** prima del 1991 per `[AW-X31P]` | [M] / [B] |
| Massa | 598–600 kg | 610 kg | [A] |
| Testata | 87–90 kg alto esplosivo a frammentazione | 90–94 kg semiperforante | [M] |
| Lunghezza / diametro | 4700 mm / 360 mm | 4700 / 360 mm | [A] |
| Apertura | ali 779–914 mm; timoni 1005–1125 mm (fonti diverse) | idem | [B] |
| Propulsione | Razzo-statoreattore 31DPK: booster solido interno, poi statoreattore a combustibile solido | idem | [M] `[AW-X31P]` |
| Cercatore | Passivo modulare (PRGS-4VP, 5VP, 6P; L-111/112/113): uno per gruppo di bande | Attivo ARGS-31, 39 kg, settore ±20° in azimut, +10°/-20° | [M] |
| Portata | 15–110 km | 7,5–70 km | [M] |
| Quota di lancio | 0,1–15 km | 0,5–15 km | [M] |
| Velocità del vettore | 600–1100 km/h | | [M] `[AW-X31P]` |
| Velocità | max 1000 m/s, media 600–700 m/s | max 1000 m/s | [M] |
| Tempo di volo a 110 km | 160–180 s (calcolo da velocità media) | | [B] |
| CEP | 5–7 m | | [M] `[AW-X31P]` |
| Carico | Manovre fino a 10 g in prova | | [M] `[AW-X31P]` |
| Lanciatore | AKU-58-1 (AKU-58M) | idem | [M] |
| Aerei in prova | Su-24M, MiG-27M | Su-24M | [M] |

**Designazione per la Kh-31P.** Contenitori «Fantasmagoriya» ed «Etnografiya» sul Su-24M, «Progress» per MiG-27 e
Su-17 (il «Progress» fu abbandonato) `[AW-X31P]` `[AW-X58]` [M]. Bersaglio di progetto anche il Patriot `[AW-X31P]` [M].

**Verdetto.** Kh-31P: arma di **fine periodo** (1988–89), rara. Kh-31A: **fuori finestra** per una nave da colpire nel
1983–89.

**Baia** [B]. 4,7 m di lunghezza, timoni oltre 1 m: baia di 5,0 × 1,3 m come la Kh-58. Prese d'aria con tappi espulsi
dopo il booster `[AW-X31P]` [M]: nessun problema in baia.

Fonti: http://www.airwar.ru/weapon/avz/x31p.html · https://ru.wikipedia.org/wiki/Х-31

### 2.7 Kh-59 «Ovod» (AS-13 «Kingbolt»), TV a comando

| Voce | Valore | Conf. |
|---|---|---|
| Adozione | 1980 (Su-24M) `[RUW-X59]`; prove su Su-17M4 positive nel 1984, poi assegnato solo al Su-24M `[AW-X59]`; premio di Stato 1984 | [M] |
| Massa | 760–790 kg | [A] |
| Testata | 147–148 kg; «penetrante alto esplosivo a carica cava» | [M] |
| Lunghezza / diametro / apertura | 5,37 m / 380 mm / 1,26 m (1,17); **destabilizzatori ripiegati in trasporto e sotto l'ala** | [M] `[AW-X59]` |
| Guida | Programma inerziale; a 5–10 km dal bersaglio, guida TV-comando «Tekon-1»: l'operatore vede l'immagine del missile e corregge, o aggancia il cercatore | [M] `[AW-X59]` `[RUW-X59]` |
| Portata | fino a 40 km (45 km nel testo) | [M] |
| Velocità | circa 285 m/s (subsonico); 900–1050 km/h | [M] |
| Quota di crociera | 15 m o 50–1100 m | [M] `[RUW-X59]` |
| CEP | 2–3 m | [A] |
| Lanciatore | AKU-58-1, più contenitore di collegamento PK-9 con antenne avanti e dietro | [M] `[AW-X59]` |
| Aerei | Su-24M (navigatore come operatore) | [M] |

**Pertinenza.** È un'arma da equipaggio di due persone, giorno soltanto (TV), lunga 5,4 m e con contenitore esterno di
collegamento. Per un monoposto stealth è **poco adatta**: il collegamento dati emette verso il missile per tutto il volo.
Tenerla per scenari del Su-24M alleato e per l'IA, non per il Prizrak [B].

Fonti: http://www.airwar.ru/weapon/avz/x59.html · https://ru.wikipedia.org/wiki/Х-59

### 2.8 Bombe guidate KAB-500L e KAB-500Kr

| Voce | KAB-500L (laser) | KAB-500Kr (TV a correlazione) | Conf. |
|---|---|---|---|
| Adozione | 1975 (prime versioni in reparto 1979) | 1984 | [M] |
| Massa | **534 kg** `[AC-KAB500L]` `AB-KAB500L` [A] (i 525 kg di `[ENW-KAB500L]` scartati — *corretto secondo il dossier 29 §1 n. 1, 2026-12-04*) | 520 kg `[ENW-KAB500KR]` | [A] / [M] |
| Testata | **360 kg** `[CW-KAB]` `AB-KAB500L` [A]; il valore di 450 kg viene solo da Deagel, ripreso da en.wikipedia; l'esplosivo non è pubblicato — *corretto secondo il dossier 29 §1 n. 2, 2026-12-04* | 380 kg alto esplosivo perforante calcestruzzo | [A] / [A] |
| Lunghezza / diametro / apertura | 3,05 m / 400 mm / 750 mm | 3,05 m / 350–400 mm / n.d. | [M] |
| Cercatore | Laser semiattivo 27N (poi 27N1) | TV con algoritmo a correlazione: memorizza il bersaglio rispetto ai riferimenti attorno | [M] `[AC-KAB500]` `[AW-KAB500KR]` |
| Aggancio | Il cercatore segue lo spot laser per tutta la caduta | **Prima dello sgancio**; poi «sganciata e dimenticata», nessun vincolo di manovra | [A] |
| Quota di sgancio | 0,5–5 km [M] | 0,5–5 km | [M] `[AW-KAB500KR]` |
| Velocità di sgancio | 550–1100 km/h (dato 550–1700 di `[AC-KAB500]` è d'esportazione) | 550–1100 km/h | [M] |
| CEP | 7 m (fonti russe) `[ENW-KAB500L]`; 4–7 m `[AC-KAB500]` | fino a 4 m | [M] |
| Penetrazione | n.d. | fino a 1,5 m di calcestruzzo armato `[ENW-KAB500KR]` | [M] |
| Condizioni | Laser: niente nubi, fumo, foschia densa tra illuminatore e bersaglio | Solo di giorno, visibilità ottica; luce 50–100 000 lux (dato per la KAB-500-OD con lo stesso cercatore) | [M] |
| Tempo di caduta | Da 5 km circa 32 s nel vuoto; da 1 km circa 14 s (calcolo) | idem | [B] |
| Aerei | Su-24M (Kaira-24), MiG-27K (Kaira-23), poi Su-25T, MiG-29, Su-27 | Su-24M, Su-25T(M), MiG-27K, MiG-29, Su-27 | [M] |
| Bersagli | Posti comando rinforzati, ponti, rifugi, rampe | Ponti ferroviari, rifugi in calcestruzzo, piste | [M] |

**KAB-500Kr, punti di gioco.** Bersagli poco contrastati o mimetizzati sono colpibili se il pilota li indica rispetto ai
riferimenti attorno `[AW-KAB500KR]` [M]. Si possono sganciare più bombe su bersagli diversi in un solo passaggio [M].
Cercatore con portata di aggancio di 15–17 km secondo `[ENW-KAB500KR]` [B].
**Variante KAB-500-OD**: stessa guida, testata a combustibile-aria di 250 kg `[AW-KAB500OD]` [M]; data di adozione non
trovata [B].

**Baia** [B]. 3,05 m × 0,40 m, impennaggi di 0,75 m fissi. Due affiancate chiedono circa 1,6 m di larghezza. Gli
attacchi sono da 500 kg standard (travi BD). In baia serve un eiettore di bombe (non documentato in URSS per caccia).

Fonti: https://en.wikipedia.org/wiki/KAB-500L · https://en.wikipedia.org/wiki/KAB-500KR ·
https://www.armedconflicts.com/topic/view/21578 · https://www.armedconflicts.com/KAB-500-t185139 ·
http://www.airwar.ru/weapon/ab/kab-500kr.html · http://www.airwar.ru/weapon/ab/kab-500-od.html

### 2.9 Bombe guidate KAB-1500L, KAB-1500TK, KAB-1500Kr

| Voce | KAB-1500L (-F, -Pr) | KAB-1500TK | KAB-1500Kr | Conf. |
|---|---|---|---|---|
| Data | Progetto anni '80; nell'armamento del Su-24M (adottato 22/6/1983) | idem | n.d. | [M] `[RUW-SU24]` `[ENW-KAB1500L]` |
| Massa | 1560 kg | 1475 kg | circa 1500 kg | [M] `[AW-KAB1500]` |
| Testata | 1180 kg (L) / 1100 kg (-F e -Pr) | 1075 kg | 1180 kg alto esplosivo | [M] |
| Tipo | -F alto esplosivo; -Pr **capsula penetrante sottocalibro** | | alto esplosivo | [M] `[AW-KAB1500LF]` |
| Lunghezza / diametro / apertura | 4600 / 580 / 1300 mm | 4500 / 580 / 1300 mm | n.d. | [M] `[AW-KAB1500]` |
| Impennaggi | **Anteriori e posteriori ripiegabili**: pensata anche per le stive dei bombardieri | | | [M] `[AW-KAB1500LF]` |
| Guida | Laser semiattiva | TV-comando | TV a correlazione | [M] |
| CEP | 7–10 m (molta parte da errori strumentali) | 5–10 m | fino a 4 m | [M] |
| Penetrazione (-Pr) | 10–20 m di terreno; fino a 2 m di calcestruzzo armato (altrove «3 m» di solaio) | | | [M] / [B] |
| Sgancio | 1–15 km, 550–1700 km/h `[AW-KAB1500LF]` (sospetto export); fino a 8 km `[RUW-KAB1500]` | | 1–8 km, 550–1100 km/h | [B] |
| Aerei | Su-24M (Su-27IB, Su-34 dopo il 1990) | Su-24M | Su-24M, Su-27 | [M] |

**Verdetto.** L'esistenza nell'armamento del Su-24M negli anni '80 è probabile [M]; le cifre d'inviluppo vengono da
schede tarde [B]. Per il gioco: KAB-1500L-Pr è l'arma contro rifugi e bunker; KAB-1500Kr solo come opzione dubbia
(→ §9).

**Baia** [B]. 4,6 m × 0,58 m, impennaggi ripiegabili: entra in una baia di 5,0 × 1,3 m. Peso 1,5 t per baia: limite
strutturale da decidere nel progetto dell'aereo.

Fonti: http://www.airwar.ru/weapon/ab/kab1500.html · http://www.airwar.ru/weapon/ab/kab-1500l-f.html ·
http://www.airwar.ru/weapon/ab/kab-1500l-pr.html · http://www.airwar.ru/weapon/ab/kab-1500kr.html ·
https://ru.wikipedia.org/wiki/Су-24 · https://en.wikipedia.org/wiki/KAB-1500L

---

## 3. Caduta libera

### 3.1 Logica delle sigle

- **FAB** = alto esplosivo; **OFAB** = alto esplosivo a frammentazione; **BetAB** = perforante calcestruzzo; **RBK** =
  cassetta a dispersione; **ODAB** = combustibile-aria; **ZAB** = incendiaria [A] `[ENW-BOMBS]`.
- Il suffisso **M-46, M-54, M-62** è l'anno del modello [A] `[ENW-BOMBS]`. M-46 e M-54 sono corpi tozzi ad alta
  resistenza; M-62 è il corpo affusolato a bassa resistenza per il trasporto esterno supersonico [M] *n.v.*
- **Sh** = d'assalto (frenata, bassa quota); **ShN** = bassa quota; **ShL** = con «leader» (sonda che fa scoppiare la
  bomba a 3–5 m dal suolo) [M] `[AW-FAB500SH]`; **T** / **TS** = resistente al calore / a pareti spesse.

### 3.2 Bombe d'uso generale

| Bomba | Diametro mm | Lunghezza mm | Massa kg | Esplosivo kg | Sgancio | Conf. |
|---|---|---|---|---|---|---|
| FAB-250 M-54 | 325 | 1795 | 268 | 97 | | [M] `[ENW-BOMBS]` |
| FAB-250 M-62 | 300 | 1924 | 227 | 100 | | [M] |
| FAB-500 M-54 | 450 | 1790 | 528 | 201 | | [M] |
| FAB-500 M-62 | 400 | 2425 | 500 | **200–213** (i 300 kg non hanno una fonte seria — *corretto secondo il dossier 29 §1 n. 10, 2026-12-04*) | 570–12 000 m, 500–1180 km/h | [M] `JMU-BOMB` 213, `RUW-BOMBS` 200 |
| FAB-500T | 400 | 2425 | 477 | 191 | resistente al calore | [M] |
| FAB-1500 M-54 | n.d. | n.d. | 1550 | 675,6 | | [M] |
| FAB-250TS / FAB-500TS (pareti spesse) | 300 / 400 | 1500 / 1500 | 260 / 509 | 61,4 / 102,1 | 500–15 000 m, fino a 1500 km/h; solai fino a 1 m / 1,25 m | [M] `[AW-FABTS]` |
| OFAB-100-120 | 273 | 1300 | 133 | 42 | | [M] |
| OFAB-250-270 | 325 | 1456 | 266 | 94–97 | 500–16 000 m, 500–1500 km/h | [M] `[AW-OFAB250]` |

### 3.3 Bombe frenate per bassa quota

| Bomba | Dati | Sgancio | Conf. |
|---|---|---|---|
| FAB-500Sh (1969) | Paracadute di 6 m², contenitore 29 kg; espulso 1,0–1,4 s dopo lo sgancio, armamento 3,6–4,0 s; pareti di 10 mm; area letale 1600 m² su personale a terra | 85–500 m a 770–1500 km/h (comando elettrico); ottimale 150–200 m | [M] `[AW-FAB500SH]` |
| FAB-500ShN (1976) | 513 kg, 221 kg di esplosivo; paracadute 6 m²; caduta frenata a 47 m/s | 30–1200 m, 770–1500 km/h; anche picchiata fino a 45° | [M] |
| FAB-500ShL (1986) | Con leader | 30–1000 m, 550–1100 km/h | [M] |
| OFAB-250ShN / ShL (anni '70, per il Su-24) | 275 / 266 kg; testata 200 kg, 93 kg di esplosivo; paracadute 3 m², caduta a 45 m/s; ShL scoppia a 3–5 m dal suolo (+20% di efficacia) | 25–500 m, 530–1200 km/h | [M] `[AW-OFAB250SHN]` |

**Esclusa:** OFAB-500U (famiglia «universale» di Bazalt, anni '90) [M] `[AW-OFAB500U]`.

### 3.4 Antipista: BetAB-500 e BetAB-500ShP

| Voce | BetAB-500 | BetAB-500ShP | Conf. |
|---|---|---|---|
| Massa | 477 kg | 380 kg `[ENW-BOMBS]` oppure 424 kg `[AW-BETAB500SHP]` | [B] conflitto |
| Esplosivo | 76 kg (98 kg TNT equivalenti per `[ENW-BETAB]`) | 77 kg | [M] |
| Diametro / lunghezza | 350 / 2200 mm | 325 / 2500–2509 mm | [A] |
| Sgancio | 30–5000 m, 600–1200 km/h `[ENW-BETAB]` | **170–1000 m, 700–1150 km/h** | [M] |
| Meccanismo | Caduta libera (la penetrazione dipende dalla quota) | Paracadute frena e raddrizza la bomba; poi un **razzo** la spinge verso il basso; la spoletta AVU-582 comanda paracadute, razzo e scoppio ritardato `[FX-BETAB]`. **Tempi e spinta del razzo: nessun dato serio.** I «+210 m/s, acceso a circa 150 m» di prima erano errati: in `[GS-BETAB]` i 210 m/s sono della BETAB DS-150 della seconda guerra mondiale e i 150 m vengono dallo script di una modifica per un gioco — *corretto secondo il dossier 29 §1 n. 9, 2026-12-04* | [M] / [B] |
| Effetto | | Perfora fino a 550 mm di **corazza**; cratere di 4,5 m in terreno medio; distrugge fino a 50 m² di pavimentazione | [M] `[AW-BETAB500SHP]` |
| Data | n.d. | n.d. (anni '70–'80 secondo la letteratura) | [B] |

Nota: «550 mm di corazza» non equivale a calcestruzzo; la profondità in calcestruzzo non è stata trovata (→ §9). La
**BetAB-500U** (510 kg, 45 kg TNT, 1,2 m di calcestruzzo o 3 m di terra, 150–20 000 m) è un modello più tardo [M]
`[AW-BETAB500U]` `[ENW-BOMBS]`: esclusa salvo prova contraria.

**Perché il razzo.** A bassa quota una bomba arriva lenta e obliqua e rimbalza. Il paracadute la raddrizza; il razzo le
ridà velocità con angolo quasi verticale [M]. Nel gioco: da 170 m l'aereo passa basso e veloce, la bomba scende dopo.

### 3.5 Cassette RBK e contenitore KMGU

| Arma | Contenuto | Massa | Sgancio | Conf. |
|---|---|---|---|---|
| RBK-250 PTAB-2,5M | 42 bombette controcarro a carica cava PTAB-2,5M (circa 2,8 kg, diametro 68 mm) | circa 250 kg | n.d. | [M] `[FX-RBK250]` |
| RBK-250-275 AO-1SCh | 150 bombette a frammentazione AO-1SCh | circa 275 kg | n.d. | [B] `[DCS-RBK]` |
| RBK-250 ZAB-2,5M | incendiarie | 195 kg (325 × 1492 mm) | | [M] `[ENW-BOMBS]` |
| RBK-500 AO-2,5RT(M) | 108 bombette a frammentazione | 504 kg (450 × 2500 mm) | | [M] `[ENW-BOMBS]` `[DCS-RBK]` |
| RBK-500 PTAB-1M | 268 bombette controcarro | 427 kg (450 × 1954 mm) | | [M] / [B] (numero) |
| RBK-500 ShOAB-0,5 | 565 bombette a sfere (546±5 in un'altra fonte) | 334 kg (344 con ogiva) | da aerei d'attacco veloci | [M] `[MP-RBK]` |
| RBK-500 ZAB-2,5SM | incendiarie | 480 kg | | [M] |
| KMGU (KMGU-2) | Contenitore non sganciabile con 8 blocchi BKF; ogni blocco 12 AO-2,5RT, oppure 12 mine PTM-1, oppure 156 mine PFM-1S | vuoto 170 kg, carico 525 kg; 3700 × 460 × 545 mm | **30–1000 m, 500–1100 km/h**; rilascio a intervalli di 0,05 / 0,2 / 1,0 / 1,5 s | [M] `[AW-KMGU]` |

**Escluse:** RBK-500 SPBE-D (bombette autoguidate, anni '90) e RBK-500U BetAB-M [M] `[AW-RBK500]` `[ENW-BOMBS]`.
Date di adozione delle singole cassette non trovate (→ §9).

**Baia** [B]. Le RBK sono bombe normali (diametro 325–450 mm). Il KMGU è un contenitore da 3,7 m: in un aereo stealth
ha senso **integrare i blocchi BKF dentro la baia** (dispensatore interno), soluzione inventata ma plausibile.

### 3.6 Combustibile-aria: ODAB-500P / ODAB-500PM

| Voce | Valore | Conf. |
|---|---|---|
| Massa | 520 kg; circa **150 kg di ossido di etilene** (i 193 kg di piperilene sarebbero della PM) — *corretto secondo il dossier 29 §1 n. 12, 2026-12-04* | [M] massa `[AW-ODAB]` `[ENW-BOMBS]`; [B] combustibile, divulgativa russa via estratto |
| Dimensioni | 2,28 m × 500 mm, apertura 0,5 m | [M] |
| Sgancio | 200–1000 m, 500–1100 km/h; paracadute di coda | [M] |
| Funzionamento | Dopo un tempo impostato disperde l'aerosol, poi una carica lo fa detonare | [M] |
| Raggio efficace | 30 m su personale allo scoperto e su **aerei in parcheggio**; 25 m su personale in trincea | [M] `[AW-ODAB]` |
| Data | ODAB-500P anni '80?; PM più tarda? Non trovata | [B] |

Uso nel gioco: aerei e radar allo scoperto, antenne, campi minati. Inutile contro hangar rinforzati.

Fonti §3: https://en.wikipedia.org/wiki/Soviet_and_Russian_aerial_bombs · https://en.wikipedia.org/wiki/BETAB-500 ·
http://www.airwar.ru/weapon/ab/betab-500shp.html · http://www.airwar.ru/weapon/ab/betab-500u.html ·
http://www.airwar.ru/weapon/ab/fab-500sh.html · http://www.airwar.ru/weapon/ab/fab-500_m62.html ·
http://www.airwar.ru/weapon/ab/fab-250ts.html · http://www.airwar.ru/weapon/ab/ofab-250-270.html ·
http://www.airwar.ru/weapon/ab/ofab-250shn.html · http://www.airwar.ru/weapon/ab/odab-500pm.html ·
http://www.airwar.ru/weapon/ab/kmgu.html · http://www.airwar.ru/weapon/ab/rbk500.html ·
https://www.globalsecurity.org/military/world/russia/betab-500.htm · https://metis.fenixinsight.com/munition/bomb/betab-500shp ·
https://metis.fenixinsight.com/munition/bomb/rbk-250-ptab-2-5m ·
https://www.militaryperiscope.com/weapons/munitions/bombs/rbk-500-shoab-05-cluster-bomb/overview/ ·
https://forum.dcs.world/topic/93069-rbk-submunitions

### 3.7 Cosa serve contro i bersagli duri NATO

- **Hangar rinforzati (TAB-V).** Il manuale USAF descrive il rifugio tipo: arco in lamiera d'acciaio con circa **460 mm di
  calcestruzzo** Portland; 1ª e 2ª generazione con un aereo, 3ª anche più aerei [M] `[AFMAN-HAS]`. I rifugi NATO erano
  calcolati per resistere al colpo diretto di una bomba da 226 kg e al colpo vicino di una da oltre 450 kg [M]
  `[ENW-HAS]`. Spessori reali dei TAB-V di 3ª generazione in Germania: non verificati (→ §9).
  Armi adatte: KAB-500Kr (1,5 m di calcestruzzo) [M], Kh-29L/T (1 m sotto 3 m di terra) [M], KAB-1500L-Pr (fino a 2 m)
  [M]. Nel Golfo 1991 si apriva prima la porta con un'arma TV e poi si sganciava dentro, oppure si perforava il tetto con
  una bomba laser da 900 kg [M] `[ENW-HAS]`. Una FAB generica non basta [B].
- **Piste.** BetAB-500ShP a bassa quota, oppure KAB-500Kr e Kh-29 di precisione [M]. Una pista NATO larga 45 m (dato
  tipico [B]) chiede più crateri in fila per ogni taglio.
- **Ponti.** Kh-29L/T (un ponte stradale di 100 m messo fuori uso da 2 aerei con 4 Kh-25 o Kh-29, contro 6 aerei con 12
  FAB-500 in caduta libera: calcolo sovietico riportato in `[AW-X29L]` [M]); KAB-1500L-F sulle pile.
- **Rampe di missili (Pershing II, GLCM).** Lanciatori mobili, non corazzati: RBK-500 AO-2,5RT, OFAB-250ShN, Kh-25ML.
  Nelle aree GAMA dei GLCM i ripari erano fortemente protetti: si parla di circa 2 m di calcestruzzo, dato non
  documentato [B] `[GEO-GAMA]`.
- **Radar.** Kh-58, Kh-25MP, Kh-31P (antenna); Kh-25ML se la si vede; ODAB e cassette sulle installazioni.
- **Depositi di carburante.** Serbatoi in superficie: OFAB, RBK-500 ZAB, FAB-500; serbatoi interrati: BetAB, KAB-500Kr
  [B].

---

## 4. Aria-aria

### 4.1 R-60M (AA-8 «Aphid»)

| Voce | Valore | Conf. |
|---|---|---|
| Adozione | 1977 `[RUW-R60]` / circa 1982 `[ENW-R60]` | [M] |
| Massa | 44–45 kg | [A] |
| Testata | 3,5 kg a barre (tungsteno; 2,8 kg di uranio impoverito in un'altra fonte) | [M] |
| Spoletta | Ottica «Strizh» (raggio d'azione 5 m) | [M] `[RUW-R60]` |
| Lunghezza / diametro / apertura | 2138 mm / 120 mm / 390 mm | [A] |
| Cercatore | IR «Komar-M» (OGS-75) **raffreddato**; può attaccare nell'emisfero anteriore (limitato) | [A] |
| Fuori asse (designazione) | ±17° `[RUW-R60]` / ±20° `[ENW-R60]` | [M] |
| Portata | 0,2–10 km (minimo ridotto di un terzo rispetto alla R-60) | [M] |
| Quote | 0,03–20 km | [M] |
| Carico | missile 47 g (42 g in un'altra fonte); lancio fino a 7 g; bersaglio fino a 12 g | [M] `[AW-R60M]` `[RUW-R60]` |
| Velocità | M 2,5 | [M] |
| Lanciatori | APU-60-1 (singolo, 32 kg), APU-60-2 (doppio, 34 kg) | [M] `[RUW-R60]` |
| Aerei | MiG-21, MiG-23, MiG-25PD, MiG-27, MiG-29, MiG-31, Su-17, Su-24, Su-25 (autodifesa) | [A] |

**Baia** [B]. 2,14 m, 0,39 m di apertura, 45 kg: due per baia laterale piccola. Rotaia: serve trapezio.

### 4.2 R-73 (AA-11 «Archer»)

| Voce | Valore | Conf. |
|---|---|---|
| Storia | Decreto del 26/7/1974 (K-73 a OKB Molniya); lanci da terra dal 1979; prove su MiG-23ML n. 123, primo abbattimento nel 1980; poi sul MiG-29 n. 919 | [M] `[AW-R73]` |
| Adozione | **22/6/1984** | [A] `[AW-R73]` `[ENW-R73]` |
| Massa | 105 kg | [A] |
| Testata | 7,4–8 kg a barre, raggio letale circa 3,5 m; spoletta radio attiva | [A] |
| Lunghezza / diametro / apertura | 2,9 m / 165–170 mm / 510 mm (timoni 380 mm) | [A] |
| Cercatore | IR «Mayak» (OGS MK-80), raffreddato, tutti gli aspetti; puntamento a ±45° (R-73 di serie), giroscopio a ±75°, inseguimento fino a 60°/s; elaborazione digitale contro i disturbi; mira spostata avanti rispetto all'ugello | [M] `[AW-R73]` `[ENW-R73]` |
| Controllo | Superfici aerodinamiche più deflettori nel getto (non ugello orientabile) | [A] `[RUW-R73]` |
| Portata | max 30 km nell'emisfero anteriore; minima 0,3 km in coda | [A] |
| Quote del bersaglio | 0,02–20 km | [A] |
| Carico | bersaglio fino a 12 g; missile fino a 40 g `[RUW-R73]` | [M] |
| Velocità del bersaglio | fino a 2500 km/h | [M] `[RUW-R73]` |
| Lanciatore | Rotaia P-72 / P-72D (APU-73-1) | [A] |
| Aerei | MiG-29, Su-27 (dal 1984–85); poi MiG-31, Su-24M/Su-25 come autodifesa | [M] |

**Fuori asse e casco.** Con il mirino a casco **«Shchel-3UM»** il pilota indica il bersaglio guardandolo; MiG-29 e Su-27
ne erano dotati [M] *n.v.* (fonte trovata solo tramite estratti). Limite pratico: l'angolo del cercatore (±45° per l'R-73
di serie) [A]. Le cifre di ±60° appartengono all'R-73M / R-74 degli anni '90 [M]: **non usarle nel 1983–89**.

**Contromisure.** Nessuna cifra pubblica sulla resistenza ai bengala [B]. La fonte cita modulazione a impulsi e canali
digitali contro i disturbi naturali e artificiali `[AW-R73]` [M].

**Baia** [B]. 2,9 m × 0,51 m. Il motore si accende sulla rotaia: serve un trapezio che porti il missile fuori dal flusso
della baia, e il cercatore deve agganciare **prima** del lancio (nessun aggancio dopo il lancio nell'R-73 base) [M].

### 4.3 R-27 (AA-10 «Alamo»)

| Voce | R-27R | R-27T | R-27ER | R-27ET | Conf. |
|---|---|---|---|---|---|
| Adozione | Produzione 1984; formale 1987 | idem | servizio dal 1990 | idem | [M] |
| 1983–89 | sì (1984+) | sì (1984+) | marginale | marginale | |
| Lunghezza (mm) | 4080 | 3795 | 4780 | 4500 | [A] `[AW-R27]` |
| Apertura ala / timoni (mm) | 770 / 972 | 770 / 972 | 800 / n.d. | 800 / n.d. | [M] |
| Diametro motore (mm) | 230 | 230 | 260 | 260 | [A] |
| Massa (kg) | 253 | 254 | 350 | 343 (348) | [A] |
| Testata | 39 kg a barre | idem | idem | idem | [A] |
| Guida | Inerziale con correzione radio, poi semiattiva radar 9B-1101K | IR passivo (9B-1032 per `[ENW-R27]`) | come R | come T | [M] |
| Portata massima | 80 km `[AW-R27]`; 73 km aerodinamica `[ENW-R27]`; 0,5–60 km `[RUW-R27]` | 70 km `[AW-R27]`; 63 km | 130 km; 117 km | 120 km; 104 km | [M] |
| Portata efficace fronte | 2–42,5 km | 2–33 km | 2–65,5 km | 2–52,5 km | [M] `[ENW-R27]` |
| Portata efficace coda | 0,7–7,5 km | 0–5,5 km | 0,7–16,5 km | 0,7–12,5 km | [M] `[ENW-R27]` |
| Aggancio del cercatore | bersaglio di 3 m² a 25 km, settore di 100° | | | | [M] `[AW-R27]` `[RUW-R27]` |

**Comuni** `[AW-R27]` `[RUW-R27]` [M]: velocità fino a M 4,5; volo guidato 60 s; bersagli fino a 3500 km/h, da 20 m a
25–27 km, dislivello massimo 10 km, carico del bersaglio fino a 8 g; lancio con l'aereo fino a 5 g; designazione entro
50° (radar) o 55° (IR) dall'asse; due missili su due bersagli possibili; cercatore radar pronto 1 s dopo la designazione
dal MiG-29. Correzione radio fino a 25 km dal lanciatore (30 s). Raffreddamento del cercatore IR: 3 h di funzionamento;
il cercatore IR lavora anche senza refrigerante, con portata ridotta.

**Limiti del cercatore IR** `[ENW-R27]` [M]: non si lancia attraverso le nubi; almeno 15° dal Sole e 4° dalla Luna;
attenzione ai contrasti termici del suolo.

**Guida semiattiva = emettere.** L'R-27R obbliga il radar del lanciatore a illuminare fino all'impatto (vedi visione §8.1).
Per il Prizrak, l'R-27T è l'arma silenziosa: designazione dal sensore IR passivo, nessuna emissione [B].

**Carico massimo del missile:** non trovato (→ §9).

**Lanciatori.** APU-470 a rotaia (sotto le ali) e **AKU-470 a eiezione** (sotto la fusoliera o le ali) [A] `[AW-R27]`. L'AKU-470
è nato per il tunnel tra i motori del Su-27: è il lanciatore naturale per una baia [B]. **Ma porta solo l'R-27R:** l'R-27T va
su rotaia, perché l'AKU-470 non ha il refrigerante del cercatore [M] `MIS-R27` — *corretto secondo il dossier 29 §1 n. 8, 2026-12-04*.

**Baia** [B]. R-27R/T 3,8–4,1 m, timoni 0,97 m: due affiancate chiedono circa 2 m o uno sfalsamento in lunghezza.
R-27ER 4,78 m: entra in una baia di 5,0 m.

### 4.4 R-24 (AA-7 «Apex»), nota

R-24R semiattiva: 243 kg, 4,49 m, portata 0,5–50 km; R-24T IR: 235 kg, 4,19 m, 0,5–35 km; testata 35 kg; bersagli
0,04–25 km; adozione 1981 sui MiG-23ML e MiG-23P [M] `[AW-R24]`. Apertura 1,0 m, lanciatore a rotaia APU-23M [M].
Pertinenza: arma del MiG-23 e dell'IA. Per il Prizrak, dopo il 1984, l'R-27 è migliore in tutto [B].

Fonti §4: http://www.airwar.ru/weapon/avv/r60m.html · http://www.airwar.ru/weapon/avv/r73.html ·
http://www.airwar.ru/weapon/avv/r27.html · http://www.airwar.ru/weapon/avv/k24.html · https://ru.wikipedia.org/wiki/Р-60 ·
https://ru.wikipedia.org/wiki/Р-73 · https://ru.wikipedia.org/wiki/Р-27_(авиационная_ракета) ·
https://en.wikipedia.org/wiki/R-27_(air-to-air_missile) · https://en.wikipedia.org/wiki/R-73_(missile) ·
https://en.wikipedia.org/wiki/R-60_(missile)

---

## 5. Cannoni

| Cannone | Calibro / cartuccia | Massa | Cadenza (colpi/min) | Velocità alla bocca | Proietto | Adozione | Aerei e colpi | Conf. |
|---|---|---|---|---|---|---|---|---|
| **GSh-30-1 / GSh-301** (9A4071) | 30 × 165 | 43,5–46 kg; lungo 1,98 m, canna 1,12 m | 1500–1800 | 875–900 m/s | 386–395 g | 14/4/1984 | MiG-29 e Su-27: 150 colpi | [M] `[AW-GSH301]` |
| **GSh-6-23** (Gatling) | 23 × 115 | 76 kg; lungo 1,40 m | 9000–10 000 | 700–740 m/s | 174 g (alto esplosivo tracciante), 200 g (perforante incendiario tracciante) | 1974 | Su-24/Su-24M: 500 colpi; MiG-31: 260 | [M] `[AW-GSH623]` `[RUW-SU24]` |
| **GSh-23** (GSh-23L) | 23 × 115 | 49–50 kg | 3000–3400 | 690–890 m/s (fonte) | 173–200 g | 1965 | MiG-21bis, MiG-23 | [M] `[AW-GSH23]` |
| GSh-30-2 (riferimento) | 30 × 165 | | 3000 | 870–900 m/s | 390–400 g | 1978 | Su-25: 250 colpi | [M] `[AW-GSH302]` |

**Note di gioco.** Il GSh-301 si scalda: raffiche lunghe oltre 7–15 colpi surriscaldano la canna e il colpo in camera può
autoinnescarsi; rinculo circa 8 t `[AW-GSH301]` [M]. Munizioni da 30 × 165: alto esplosivo incendiario (OFZ), tracciante,
perforante [M] *n.v.*. Per il Prizrak si propone un **GSh-301 interno con 150 colpi** [B].

Fonti: http://www.airwar.ru/weapon/guns/gsh301.html · http://www.airwar.ru/weapon/guns/gsh623.html ·
http://www.airwar.ru/weapon/guns/gsh23.html · http://www.airwar.ru/weapon/guns/gsh30k.html

---

## 6. Contromisure consumabili

| Elemento | Dati | Conf. |
|---|---|---|
| Cartucce da 26 mm | **PPI-26** (bengala IR) e **PPR-26** (chaff); bossolo di alluminio di 26,5 mm, lungo 86,5 mm, accensione elettrica a 2,5 A (versione ceca PPI-26-IV) | [M] `[AC-PPI26]` |
| Lanciatore ASO-2V | Blocchi da 32 cartucce da 26 mm; Su-17 tipicamente 4 blocchi; usati su MiG-29 e Su-22 (dati polacchi) | [M] `[PL-NCBR]` / [B] (numeri da forum) |
| Cartucce da 50 mm | **PPI-50** / **PPR-50** | [M] |
| Lanciatore APP-50 (Su-24M) | Due contenitori da 12 cartucce ai lati della deriva, chaff e IR | [M] `[RUW-SU24]` |
| Bengala analogo polacco NT-26 | Composto termico 35 ± 10 g | [M] `[PL-NCBR]` |

**Dati mancanti** (→ §9): tempo di combustione, intensità e spettro dei bengala; sezione radar delle nubi di chaff;
cadenze e programmi di lancio.

**Efficacia contro i missili NATO** (analisi; conoscenze consolidate *n.v.*):
- **AIM-9L** (in servizio dal 1977 circa): cercatore senza contromisure IR dedicate; i bengala dell'epoca funzionano [M].
- **AIM-9M** (dal 1982–83): contromisure IR migliorate, distingue il bengala per spettro e cinematica; bengala molto meno
  efficaci [M].
- **Stinger** di base (1981) e **Stinger-POST** (1987, doppia banda IR/UV): il secondo è più resistente [M].
- **AIM-7F/M**, **HAWK** (illuminatore a onda continua) e **Patriot**: radar Doppler. Il chaff si ferma subito nell'aria
  e il filtro Doppler lo scarta; serve **chaff più manovra a 90°** (notch) perché il bersaglio vero sparisca anch'esso
  dal filtro [M]. Il chaff da solo è utile contro radar a impulsi semplici e di scoperta [M].

Per il gioco: modellare il bengala come sorgente con intensità, spettro e decadimento; il cercatore con logica di
rifiuto (nessuna per AIM-9L, discriminazione per AIM-9M); il chaff come nube con RCS che cresce, deriva col vento e
velocità radiale quasi nulla [B].

Fonti: https://www.armedconflicts.com/-t17742 ·
https://www.gov.pl/web/ncbr-en/development-of-flare-and-firing-cartridge-technology-meeting-stanag-4687-requirements ·
https://ru.wikipedia.org/wiki/Су-24

---

## 7. Accoppiamento arma–bersaglio (NATO 1983–89)

Probabilità di colpire entro un raggio R con CEP c: P = 1 − 0,5^((R/c)²) (formula standard, calcolo del compilatore).
Esempi [B]: CEP 7 m contro un bersaglio di raggio 5 m → 0,30; contro 10 m → 0,76. CEP 4 m: 0,66 e 0,99. CEP 2,2 m: 0,97 e
1,00. Le cifre sotto aggiungono affidabilità dell'arma, errore di designazione e ridondanza: sono **stime di gioco** [B].

| Bersaglio | Contesto 1983–89 | Arma principale | Alternativa | Armi tipiche | Conf. |
|---|---|---|---|---|---|
| **Pershing II** (lanciatore M1003) | IOC a Mutlangen il 15/12/1983; 108 lanciatori entro il 1985; basi a Neu-Ulm, Mutlangen, Neckarsulm; si spara da qualsiasi punto rilevato «in pochi minuti» `[ENW-P2]` [A] | RBK-500 AO-2,5RT o OFAB-250ShN sul sito disperso | Kh-25ML / Kh-29L sul singolo veicolo | 2 RBK-500 per batteria; 1–2 missili per veicolo | [B] |
| **GLCM** (Tomahawk a terra) | 6 basi europee; Comiso attiva da giugno 1983 `[USAFP-GLCM]` [M]; ricoveri GAMA rinforzati a Greenham Common, 16 missili per ricovero `[HE-GAMA]` [M] | KAB-1500L-Pr sul ricovero GAMA | RBK-500 sui lanciatori dispersi | 2 KAB-1500L-Pr per ricovero (spessore incerto) | [B] |
| **Patriot** (radar AN/MPQ-53) | In Germania dal 1985 circa (visione §4) [M] | Kh-58 | Kh-31P (1988+) | 2 per radar (memoria contro lo spegnimento) | [B] |
| **HAWK** (illuminatore e radar di acquisizione) | Fascia SAM in Germania | Kh-25MP (progettata per HAWK) | Kh-58; poi KAB-500Kr o RBK-500 sui lanciatori | 2 Kh-25MP sull'illuminatore + 1 cassetta per batteria | [M] `[AW-X25MP]` / [B] |
| **Radar NADGE** (fissi) | Siti fissi noti; antenne grandi | Kh-58 se emette | KAB-500L / Kh-29L su antenna ed edificio | 1–2 armi per antenna | [B] |
| **Hangar rinforzati** (TAB-V) | Arco con circa 460 mm di calcestruzzo `[AFMAN-HAS]` [M] | KAB-500Kr (1,5 m) | Kh-29L/T sulla porta; KAB-1500L-Pr sul tetto | 1–2 per hangar | [B] |
| **Pista** | Larghezza tipica 45 m; serve impedire una striscia utilizzabile [B] | BetAB-500ShP in fila obliqua | KAB-500Kr / Kh-29 su incroci e raccordi | 8–12 per ogni taglio, 2–3 tagli: più aerei | [B] |
| **Ponte sul Reno** (acciaio, campate lunghe) | | KAB-1500L-F su pila o appoggio | Kh-29L/T sulla campata | 2–4 KAB-1500 o 4–6 Kh-29 | [B] |
| **Posto comando** (bunker) | | KAB-1500L-Pr (10–20 m di terra, 2 m di calcestruzzo) | KAB-500Kr | 2 KAB-1500L-Pr | [M] `[AW-KAB1500LPR]` / [B] |
| **Deposito carburante** | Serbatoi in superficie | RBK-500 ZAB, OFAB-250ShN | FAB-500 | 2–4 armi per gruppo di serbatoi | [B] |
| **Aerei allo scoperto** | | RBK-500 AO-2,5RT, ODAB-500 (raggio 30 m) | KMGU con AO-2,5RT | 1–2 per piazzola | [M] `[AW-ODAB]` / [B] |
| **Nave** (fregata, mercantile in porto) | Kh-31A fuori finestra | Kh-29T (giorno) o Kh-29L | KAB-500Kr in porto; Kh-59 (Su-24M) | 2–3 Kh-29 per fregata | [B] |
| **AWACS E-3** | Orbite NATO dal 1982 (visione §4) | R-27R (illumina) | R-27T da dietro (silenzioso) | 2 missili | [B] |
| **Caccia di scorta** | | R-73 vicino, R-27R/T lontano | GSh-301 | | [B] |

---

## 8. Implicazioni per il gioco

### 8.1 Parametri minimi per simulare fisicamente

| Classe | Parametri indispensabili | Stato dei dati |
|---|---|---|
| Tutte | Massa, baricentro, momenti d'inerzia, lunghezza, diametro, superfici; Cd in funzione del Mach; limiti di sgancio (quota, velocità, carico, angolo) | Massa e dimensioni sì; Cd e inerzie no → stimare [B] |
| Bombe libere | Coefficiente balistico (tempo caratteristico sovietico), tempo di apertura del paracadute, velocità di discesa frenata (45–47 m/s per ShN) | Parziale [M] |
| BetAB-500ShP | Sequenza: paracadute → razzo → spoletta ritardata; quota d'accensione e spinta del razzo **senza dati seri** (i «150 m, +210 m/s» erano errati, §3.4) — *corretto secondo il dossier 29 §1 n. 9, 2026-12-04* | Parziale [M]/[B] |
| Missili | Curva di spinta (Kh-58: 3,6 s forte + 15 s debole), massa del propellente, legge di guida (navigazione proporzionale, N 3–4 [B]), limiti di carico, autonomia elettrica (Kh-29: 40 s; Kh-58: 200 s) | Parziale [M] |
| Cercatori laser | Campo 2°, angolo massimo 30° (24N1); energia ricevuta con attenuazione da foschia, nubi, fumo | [M] / energia [B] |
| Cercatori TV | Soglia di illuminazione (50 lux), contrasto minimo, campo largo e stretto, distanza di aggancio secondo dimensione e contrasto | [M] / contrasto [B] |
| Cercatori antiradar | Bande, sensibilità, settore, memoria (Kh-58: 15 s; Kh-25MP: breve, di durata non dichiarata, con la PRGS-2VP — *corretto secondo il dossier 29 §1 n. 5, 2026-12-04*) | [M] |
| Cercatori IR aria-aria | Banda, raffreddamento, angolo di puntamento, velocità d'inseguimento (R-73: 60°/s), finestra Sole/Luna | [M] |
| Testate | Massa di esplosivo e TNT equivalente; raggio letale (R-73: 3,5 m; ODAB: 30 m); frammenti; penetrazione | Penetrazione: formule empiriche (tipo Young o Petry) tarate sui pochi dati [B] |
| Spolette | Istantanea, ritardata, prossimità (laser 5 m Kh-58; ottica 5 m R-60M), leader 3–5 m | [M] |
| Danni al bersaglio | Componenti (antenna, generatore, cabina, lanciatori), soglie di sovrappressione e penetrazione, incendi ed esplosioni secondarie | Da costruire [B] |

### 8.2 Proposta di baie del Prizrak (invenzione di progetto [B])

| Baia | Dimensioni utili (L × La × A) | Lanciatori | Capacità |
|---|---|---|---|
| **B1 e B2**, principali, ai lati della linea centrale | 5,0 × 1,6 × 0,95 m | Eiettore tipo AKU-58; eiettore tipo AKU-470; trave da bombe con eiettore | Fino a 1600 kg ciascuna |
| **L1 e L2**, laterali piccole | 3,1 × 0,6 × 0,6 m | Trapezio estensibile con rotaia tipo P-72 / APU-60 | 1 R-73 o 2 R-60M ciascuna |

B1 e B2 possono portare, al posto delle armi, un serbatoio di baia: 1450 kg di carburante, 1600 kg col guscio (dossier 21 §10.2).

Due R-27 nella stessa baia stanno solo con gli impennaggi ruotati di 45° l'uno rispetto all'altro, incastrati (da
verificare in CAD). Kh-25ML/MP nascono per rotaia: in baia servono eiettori adattati. Ogni apertura alza la RCS
(visione §3.2). Gli eiettori riducono il tempo di baia aperta: circa 1–2 s per lo sgancio, più
lungo con il trapezio, perché il missile IR deve agganciare dall'esterno [B].

### 8.3 Configurazioni per missione tipo

| Missione | B1 | B2 | L1 / L2 | Massa armi | Note |
|---|---|---|---|---|---|
| **Attacco di precisione** (bunker, GLCM, posto comando) | 1 KAB-1500L-Pr | 1 KAB-1500L-Pr | 2 R-73 | circa 3330 kg | Serve un illuminatore laser interno tipo Kaira; si sgancia da 1–5 km [B] |
| **Precisione leggera** (hangar, ponti) | 2 KAB-500Kr (giorno) o 2 KAB-500L (notte con laser) | 1 Kh-29L / Kh-29T | 2 R-73 | circa 1910–1940 kg | La TV vuole luce: di notte solo laser |
| **Soppressione delle difese** (1983–87) | 1 Kh-58 | 2 Kh-25MP | 2 R-73 | circa 1490 kg | Localizzatore passivo interno tipo Fantasmagoriya [B] |
| **Soppressione delle difese** (1988–89) | 1 Kh-58 | 1 Kh-31P | 2 R-73 | circa 1450 kg | Kh-31P rara: limitare la disponibilità |
| **Antipista** | 2 BetAB-500ShP | 2 BetAB-500ShP | 2 R-60M | circa 1610–1790 kg | Passaggio a 170–1000 m e 700–1150 km/h |
| **Antipista di precisione** (giorno) | 2 KAB-500Kr | 2 KAB-500Kr | 2 R-73 | circa 2290 kg | Meno bombe, più precise |
| **Aerei e radar allo scoperto** | 2 RBK-500 AO-2,5RT | 1 ODAB-500 + 1 RBK-500 | 2 R-73 | circa 2240 kg | Blocchi BKF interni come alternativa al KMGU [B] |
| **Caccia contro AWACS** | 2 R-27R (o ER fine 1989) | 2 R-27T (o ET fine 1989) | 2 R-73 | circa 1220 kg | Doppia scelta: radar (emette) o IR (silenzioso). **L'R-27T in baia non ha un lanciatore vero** (l'AKU-470 porta solo l'R-27R): servirebbe un trapezio inventato; dall'8/11 R-27T fuori dalle baie — *corretto secondo il dossier 29 §1 n. 8, 2026-12-04* |
| **Scorta / superiorità** | 2 R-27R | 2 R-27T | 4 R-60M oppure 2 R-73 | circa 1190–1220 kg | GSh-301 con 150 colpi. Stessa riserva sull'R-27T della riga sopra — *corretto secondo il dossier 29 §1 n. 8, 2026-12-04* |
| **Antinave** (porto, costa) | 1 Kh-29T | 1 Kh-29L | 2 R-73 | circa 1550 kg | Kh-31A esclusa per data |

Masse calcolate dalle schede (missili e bombe, senza lanciatori) [B]. L'AKU-58 pesa 185 kg vuoto `[AW-X31P]` [M]:
contarlo nel bilancio di massa.

---

## 9. Lacune note

1. **Date esatte**: KAB-1500L (-F, -Pr), KAB-1500TK, KAB-1500Kr, KAB-500-OD, BetAB-500 e BetAB-500ShP, singole RBK,
   ODAB-500P e PM, Kh-25MPU. Solo «anni '80» o fonti in conflitto.
2. **R-27R/T**: data formale (1984, 1986 o 1987) da chiudere su una fonte primaria (Markovskij-Perov, rivista «Aviaciya
   i kosmonavtika»). *Chiusa* (*corretto secondo il dossier 29 §1 n. 7, 2026-12-04*): prove di Stato e produzione dal 1984, adozione formale nel 1987 [M]
   `MIS-R27`, da Markovskij e Perov 2005; ER ed ET nel 1990. **Kh-58**: 1978, 1980 o 1982. **R-60M**: 1977 o 1982.
3. **Kh-31A**: adottata nel 1989 o mai prima del 1991? Fonti opposte.
4. **Testata della KAB-500L**: 450 kg o 360 kg? Esplosivo? *Ridotta* (*corretto secondo il dossier 29 §1 n. 2, 2026-12-04*): 360 kg; l'esplosivo resta non pubblicato.
5. ~~**Kh-25ML**: testata da 90 kg o 140 kg?~~ *Chiusa* (*corretto secondo il dossier 29 §1 n. 4, 2026-12-04*): 86–90 kg; i 140 kg sono della Kh-25MR.
6. **Kh-25MP**: portata 10 km o 40 km, e da quale quota.
7. **BetAB-500ShP**: massa (380 o 424 kg), velocità d'impatto, penetrazione nel calcestruzzo, tempi della sequenza.
8. **Codici laser sovietici**: se e come la 24N1/27N distingueva gli illuminatori; lunghezza d'onda di Klen e Kaira; portate
   di illuminazione e limiti angolari di Kaira-23 e Kaira-24.
9. **Mirino a casco Shchel-3UM**: angoli, precisione, data di introduzione sul MiG-29.
10. **Carico massimo dell'R-27** e curve di portata per quota e aspetto delle versioni R e T (le tabelle trovate sono
    sommarie).
11. **Bengala e chaff sovietici**: tempi di combustione, intensità, spettro; RCS delle nubi; numero di cartucce sul MiG-29.
12. **Hangar TAB-V di 3ª generazione** e **ricoveri GAMA**: spessori verificati di calcestruzzo, porte, terrapieni.
13. **Coefficienti di resistenza, inerzie e curve di spinta** di quasi tutte le armi: vanno stimati.
14. **Integrazione in baia**: nessuna arma sovietica degli anni '80 era omologata per baie di caccia. Eiettori e trapezi del
    Prizrak sono invenzione.

---

## 10. Bibliografia

*Nota del 2026-12-04:* le sigle citate nelle correzioni «secondo il dossier 29 §1» (per esempio `MIS-R27`, `AB-KAB500L`)
sono nella bibliografia del dossier 29 (§16), non qui.

**airwar.ru («Ugolok neba»)** — pagine in codifica cp1251, consultate il 30/10/2026:
- `[AW-X25ML]` http://www.airwar.ru/weapon/avz/x25ml.html
- `[AW-X25MP]` http://www.airwar.ru/weapon/avz/x25mp.html
- `[AW-X25MR]` http://www.airwar.ru/weapon/avz/x25mr.html
- `[AW-X25MT]` http://www.airwar.ru/weapon/avz/x25mt.html
- `[AW-X29L]` http://www.airwar.ru/weapon/avz/x29l.html
- `[AW-X29T]` http://www.airwar.ru/weapon/avz/x29t.html
- `[AW-X58]` http://www.airwar.ru/weapon/avz/x58u.html (la tabella finale mescola dati di altri missili; usato il testo)
- `[AW-X31P]` http://www.airwar.ru/weapon/avz/x31p.html
- `[AW-X59]` http://www.airwar.ru/weapon/avz/x59.html
- `[AW-R60M]` http://www.airwar.ru/weapon/avv/r60m.html
- `[AW-R73]` http://www.airwar.ru/weapon/avv/r73.html
- `[AW-R27]` http://www.airwar.ru/weapon/avv/r27.html
- `[AW-R24]` http://www.airwar.ru/weapon/avv/k24.html
- `[AW-KAB500KR]` http://www.airwar.ru/weapon/ab/kab-500kr.html
- `[AW-KAB500OD]` http://www.airwar.ru/weapon/ab/kab-500-od.html
- `[AW-KAB1500]` http://www.airwar.ru/weapon/ab/kab1500.html
- `[AW-KAB1500LF]` http://www.airwar.ru/weapon/ab/kab-1500l-f.html
- `[AW-KAB1500LPR]` http://www.airwar.ru/weapon/ab/kab-1500l-pr.html
- `[AW-KAB1500KR]` http://www.airwar.ru/weapon/ab/kab-1500kr.html
- `[AW-BETAB500SHP]` http://www.airwar.ru/weapon/ab/betab-500shp.html
- `[AW-BETAB500U]` http://www.airwar.ru/weapon/ab/betab-500u.html
- `[AW-FAB500M62]` http://www.airwar.ru/weapon/ab/fab-500_m62.html
- `[AW-FAB500SH]` http://www.airwar.ru/weapon/ab/fab-500sh.html
- `[AW-FABTS]` http://www.airwar.ru/weapon/ab/fab-250ts.html
- `[AW-OFAB250]` http://www.airwar.ru/weapon/ab/ofab-250-270.html
- `[AW-OFAB250SHN]` http://www.airwar.ru/weapon/ab/ofab-250shn.html
- `[AW-OFAB500U]` http://www.airwar.ru/weapon/ab/ofab-500u.html
- `[AW-ODAB]` http://www.airwar.ru/weapon/ab/odab-500pm.html
- `[AW-KMGU]` http://www.airwar.ru/weapon/ab/kmgu.html
- `[AW-RBK500]` http://www.airwar.ru/weapon/ab/rbk500.html
- `[AW-GSH301]` http://www.airwar.ru/weapon/guns/gsh301.html
- `[AW-GSH623]` http://www.airwar.ru/weapon/guns/gsh623.html
- `[AW-GSH23]` http://www.airwar.ru/weapon/guns/gsh23.html
- `[AW-GSH302]` http://www.airwar.ru/weapon/guns/gsh30k.html

**Wikipedia russa:**
- `[RUW-X25]` https://ru.wikipedia.org/wiki/Х-25
- `[RUW-X29]` https://ru.wikipedia.org/wiki/Х-29
- `[RUW-X58]` https://ru.wikipedia.org/wiki/Х-58
- `[RUW-X31]` https://ru.wikipedia.org/wiki/Х-31
- `[RUW-X59]` https://ru.wikipedia.org/wiki/Х-59
- `[RUW-R60]` https://ru.wikipedia.org/wiki/Р-60
- `[RUW-R73]` https://ru.wikipedia.org/wiki/Р-73 (versione non ancora revisionata)
- `[RUW-R27]` https://ru.wikipedia.org/wiki/Р-27_(авиационная_ракета)
- `[RUW-KAB1500]` https://ru.wikipedia.org/wiki/КАБ-1500
- `[RUW-SU24]` https://ru.wikipedia.org/wiki/Су-24

**Wikipedia inglese:**
- `[ENW-R27]` https://en.wikipedia.org/wiki/R-27_(air-to-air_missile)
- `[ENW-R73]` https://en.wikipedia.org/wiki/R-73_(missile)
- `[ENW-R60]` https://en.wikipedia.org/wiki/R-60_(missile)
- `[ENW-KH58]` https://en.wikipedia.org/wiki/Kh-58
- `[ENW-KAB500L]` https://en.wikipedia.org/wiki/KAB-500L
- `[ENW-KAB500KR]` https://en.wikipedia.org/wiki/KAB-500KR
- `[ENW-KAB1500L]` https://en.wikipedia.org/wiki/KAB-1500L
- `[ENW-BOMBS]` https://en.wikipedia.org/wiki/Soviet_and_Russian_aerial_bombs
- `[ENW-BETAB]` https://en.wikipedia.org/wiki/BETAB-500
- `[ENW-HAS]` https://en.wikipedia.org/wiki/Hardened_aircraft_shelter
- `[ENW-P2]` https://en.wikipedia.org/wiki/Pershing_II

**Altre fonti:**
- `[AC-KAB500L]` https://www.armedconflicts.com/topic/view/21578
- `[AC-KAB500]` https://www.armedconflicts.com/KAB-500-t185139 (testo in parte illeggibile)
- `[AC-PPI26]` https://www.armedconflicts.com/-t17742
- `[CW-KAB]` https://www.cyclowiki.org/wiki/КАБ-500 (letto solo tramite estratto di ricerca)
- `[BRE-KAB500KR]` Grande enciclopedia russa, voce KAB-500Kr:
  https://bigenc.ru/wiki/КАБ-500Кр_(корректируемая_авиационная_бомба) (accesso negato; dato dell'anno 1984 letto
  tramite estratto di ricerca)
- `[GS-BETAB]` https://www.globalsecurity.org/military/world/russia/betab-500.htm (letto solo tramite estratto di ricerca)
- `[FX-BETAB]` https://metis.fenixinsight.com/munition/bomb/betab-500shp (solo riassunto pubblico)
- `[FX-RBK250]` https://metis.fenixinsight.com/munition/bomb/rbk-250-ptab-2-5m (letto solo tramite estratto di ricerca)
- `[MP-RBK]` https://www.militaryperiscope.com/weapons/munitions/bombs/rbk-500-shoab-05-cluster-bomb/overview/ (estratto)
- `[DCS-RBK]` https://forum.dcs.world/topic/93069-rbk-submunitions (forum: solo [B])
- `[PL-NCBR]` https://www.gov.pl/web/ncbr-en/development-of-flare-and-firing-cartridge-technology-meeting-stanag-4687-requirements
- `[AFMAN-HAS]` USAF, AFMAN «Hardened Aircraft Shelters»: https://stg.wbdg.org/FFC/AF/AFMAN/141182_Hardened_Aircraft_Shelters.pdf (estratto)
- `[HE-GAMA]` Historic England, Greenham Common cruise missile shelter complex: https://historicengland.org.uk/listing/the-list/list-entry/1021040
- `[GEO-GAMA]` https://www.geograph.org.uk/photo/148010 (dato «2 m» dichiarato come voce non verificata)
- `[USAFP-GLCM]` https://www.usafpolice.org/glcm-program.html
- `[FAIR-KAB1500]` https://www.fair.org.ua/en/?p=6744 (KAB-1500L «fine anni '80»; fonte ucraina divulgativa, [B])

**Testi citati dalle fonti, non consultati direttamente** (per chiudere le lacune): V. Markovskij, K. Perov, *Razvitie
sovetskich aviacionnych raket klassa «vozduch-vozduch»* (M-Chobbi); R. Angel'skij, *Otečestvennye upravljaemye rakety
«vozduch-vozduch»* (Aviacija i Kosmonavtika); D. Evstaf'ev, *Semejstvo raket R-27*.
