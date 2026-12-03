# 17 — Manovre di sgancio e di lancio, ricarica, aria-aria, contraerea e animazioni, 1983–1989 (dossier per «Prizrak»)

> Ambito: come si sganciano e si lanciano le armi, con quali manovre e come lo si vede. Baie interne del Prizrak sul
> modello di F-117, F-22 e dei lanciatori sovietici; profili d'attacco sovietici e NATO; lancio e combattimento
> aria-aria; lancio dei SAM, ricarica e fuoco della contraerea; dottrina, regole d'ingaggio e livello di crisi;
> animazioni e livelli di dettaglio a 640×480. Scopo: dare al motore sequenze, tempi e regole uguali per giocatore e IA.
> Non ripete i dossier 03 (armi e limiti di sgancio), 04 (catene d'ingaggio dei SAM NATO), 05 (dottrina VVS), 06 §7
> (guida dei missili), 09 (volo e baricentro) e il concept `docs/02_concept_torretta_ottica.md`: li richiama.
> Compilato: 30 ottobre 2026. Riferimenti alla visione: §3.4, §4, §8, §10 di `docs/00_VISIONE.md`; catalogo:
> `docs/04_catalogo_mezzi_e_armi.md` §2d.

---

## 0. Convenzioni e avvertenze

**Confidenza** (marcata accanto a ogni dato):
- **[A]** alta: fonte primaria, oppure due o più fonti indipendenti concordi.
- **[M]** media: una sola fonte affidabile, oppure conoscenza consolidata non riverificata in questa sessione.
- **[B]** bassa: stima, fonte debole (forum, sito divulgativo), fonti in conflitto, ricordo non verificato.

**STIMA** = valore proposto per il gioco, non dato storico. **FINZIONE** = elemento inventato per il gioco.
**CALCOLO** = conto svolto in questa sessione (script Python con atmosfera ISA; ipotesi dichiarate accanto).

**Sigle delle fonti** tra parentesi quadre, es. `[FM1]`. Elenco con URL nella §10. Le sigle già usate nei dossier
03–06 mantengono lo stesso significato.

**Unità.** m, km, s, kg, m/s; velocità d'aereo anche in km/h, come nei dossier precedenti. 1 ft = 0,3048 m;
1 kt = 1,852 km/h. Le conversioni sono mie.

**Avvertenze generali.**
- I manuali tattici veri (USAF MCM 3-1, manuali sovietici di impiego in combattimento, «Руководство по боевому
  применению») restano classificati o non sono in rete. Molti parametri di profilo qui sono **[B]**: ricostruiti dalla
  fisica, da testimonianze e da fonti divulgative. Il gioco deve poterli cambiare nei file dati senza toccare il codice.
- I dati sui lanciatori sovietici in baia (AKU-470, AKU-58) sono quasi assenti. Per i tempi delle baie si usa l'F-22
  (unico dato pubblico) e la fisica.
- Il sito DTIC era irraggiungibile durante la ricerca: i rapporti DTIC citati sono stati visti solo nei riassunti dei
  motori di ricerca.

### 0.1 Glossario minimo

| Termine | Significato |
|---|---|
| бомбометание (bombometanie) | bombardamento, sgancio di bombe |
| с горизонтального полёта (s gorizontal'nogo polyota) | sgancio in volo livellato |
| пикирование (pikirovanie) | picchiata (traiettoria inclinata di 30–90° secondo la definizione sovietica) |
| кабрирование (kabrirovanie) | cabrata; бомбометание с кабрирования = lancio in cabrata (*toss* o *loft*) |
| атака с ходу (ataka s khodu) | attacco al primo passaggio, senza giri sul bersaglio |
| повторный заход (povtornyy zakhod) | secondo passaggio |
| пара (para), звено (zveno) | coppia, pattuglia di quattro |
| АКУ (авиационное катапультное устройство) | lanciatore a eiezione |
| АПУ (авиационная пусковая установка) | lanciatore a rotaia |
| противоракетный манёвр (protivoraketnyy manyovr) | manovra contro un missile |
| отстрел ловушек (otstrel lovushek) | lancio di bengala (trappole IR) |
| разрешение на открытие огня (razreshenie na otkrytie ognya) | autorizzazione ad aprire il fuoco |
| ТЗМ (транспортно-заряжающая машина) | mezzo di trasporto e ricarica dei missili |
| СПУ (самоходная пусковая установка) | lanciatore semovente |
| заградительный огонь (zagraditel'nyy ogon') | fuoco di sbarramento |

---

## 1. Sgancio dalle baie interne

### 1.1 Che cosa si sa dei modelli reali

| Modello | Dato | Conf. e fonte |
|---|---|---|
| **F-22, lanciatore LAU-142/A (AVEL)** | Pneumatico-idraulico. Spinge l'AMRAAM fuori dalla baia a **più di 7,6 m/s** (25 ft/s), con circa **40 g** di picco, su una corsa di **0,23 m** (9 in), in **meno di 0,1 s** | [M] `[DID-AVEL]` `[PMT-F22]` |
| F-22, ciclo intero | Apertura delle porte, eiezione, accensione del motore e chiusura «in pochi secondi»; una fonte dà **3 s** dall'inizio alla porta chiusa | [M] per «secondi», [B] per i 3 s `[PMT-F22]` |
| F-22, porte | Due porte composite ripiegabili per la baia principale; impianto idraulico a 28 MPa (4000 psi) | [M] `[PMT-F22]` |
| F-22, baie laterali | Trapezio LAU-141/A: porta il missile IR fuori dal flusso, il motore si accende sulla rotaia, poi il trapezio rientra | [M] (funzione); tempi non trovati |
| **F-117** | Due baie, una bomba da 2000 lb ciascuna; la bomba scende su un **trapezio** estensibile prima dello sgancio | [M] (trapezio visibile nei modelli in scala e nelle foto) |
| F-117, tempi | Testimonianze discordi: porte aperte «al massimo un secondo» oppure «circa 5 s» per due bombe | [B] (forum) |
| **AKU-470** | Lanciatore **a eiezione** della R-27, sotto la fusoliera o sotto le ali; l'APU-470 è la versione a rotaia per le ali | [A] `[AW-R27]` |
| **P-72 / P-72D** (APU-73-1, APU-73-1D) | Rotaia della R-73; il missile si aggancia con tre ordini di attacchi a slitta | [A] `[AW-R73]` |
| **APU-60-1 / -2** | Rotaia singola o doppia della R-60M (32 e 34 kg) | [M] (dossier 03 §4.1) |
| **AKU-58** | Lanciatore a eiezione della Kh-58 (Su-24M, MiG-25BM); 185 kg a vuoto | [M] `[MIL-KH58]`, massa dal dossier 03 §8.3 |
| AKU-470 e AKU-58, corsa e velocità d'espulsione | **Non trovate** | lacuna |

### 1.2 Sequenza proposta per il Prizrak (STIMA [B], FINZIONE nelle sigle)

Eiettori di baia «BD-P» per bombe e AKU-58/AKU-470 adattati (dossier 03 §8.2). Tempi presi dall'F-22 e allungati di
poco, perché la tecnologia sovietica del 1985 è idraulica e meno rapida.

| Tempo | Evento | Durata | Note |
|---|---|---|---|
| T−3,0 s | Il pilota (o il SAU in modo attacco) chiama lo sgancio; armamento delle spolette; il calcolatore verifica i limiti (§1.5) | — | Se un limite non è rispettato: sgancio negato, avviso vocale |
| T−1,0 s | **Apertura porte** (due ante per baia, verso l'esterno) | 0,8–1,0 s | Da qui: RCS, resistenza e rumore della baia aperta (§1.6) |
| T 0 | **Eiezione** della prima arma | corsa 0,1 s | 6 m/s verso il basso (5–8 m/s), leggera rotazione a picchiare (dossier 09 §5.5). **Per le bombe i valori veri sono più bassi:** 3,5–4,5 m/s a 500–700 kg, 2,5–3,5 m/s a 1500 kg; 6–8 m/s solo per i missili leggeri (riferimento BRU-46/47 e BRU-67/68 [M]; valori del Prizrak STIMA) — *corretto secondo il dossier 29 §1 n. 15, 2026-12-04* |
| T+0,2 s | L'arma ha lasciato la baia di 1,5 m (CALCOLO §1.4); per una bomba a 3–4 m/s 0,3–0,4 s (29 §13.4) | — | Il flusso della cavità non la riporta più verso l'aereo |
| T+0,25 s | Seconda arma (baia opposta) | 0,1 s | Intervallo per evitare urti tra le armi e per limitare il momento di rollio |
| T+0,5 s | **Chiusura porte** | 0,8–1,0 s | |
| T+1,5 s | Porte chiuse; RCS normale | — | **Baie aperte in tutto ~2,5 s** (il concept della torretta §5 dice 2 s: coerente) |

**Missili aria-aria in baia laterale (trapezio, R-73 o R-60M):**

| Tempo | Evento | Durata (STIMA [B]) |
|---|---|---|
| T−2,0 s | Cercatore raffreddato e asservito al radar, all'IRST o al casco (deve agganciare **prima** del lancio, dossier 03 §4.2) | — |
| T−1,5 s | Apertura della porta laterale | 0,5 s |
| T−1,0 s | Uscita del trapezio: il missile scende nel flusso libero; il cercatore «vede» per la prima volta | 0,5–0,8 s |
| T−0,2 s | Conferma dell'aggancio (tono) | — |
| T 0 | Accensione sulla rotaia; il missile lascia la rotaia in circa 0,1–0,2 s | — |
| T+0,3 s | Rientro del trapezio e chiusura | 0,8–1,0 s |
| — | **Porta aperta in tutto ~2,5–3 s** | |

**R-27 o Kh-58 da eiettore (baia principale):** apertura 0,8–1,0 s; eiezione; **accensione del motore 0,3–0,5 s dopo**
lo sgancio, quando il missile è 2–3 m sotto l'aereo **[B]** (principio comune ai missili eiettati, come l'AIM-7; tempo
reale non trovato); chiusura. Se il lancio fallisce (motore non acceso) il missile cade come una bomba.

### 1.3 Problemi reali di separazione dalle baie

- **Flusso della cavità.** Una baia aperta in volo crea uno strato di taglio e onde stazionarie (modi di Rossiter,
  dossier 09 §2.5). Il carico sente una spinta verso l'alto e un momento cabrante. Con baie poco profonde l'arma può
  **cabrare e tornare verso l'aereo** **[M]** `[PAT-6206326]`.
- **F-111, 1979.** Prove in galleria e in volo sulla baia del F-111 con le bombe B43 e B57. Il rimedio migliore: uno
  **spoiler a denti di sega** sul bordo d'attacco della baia, che si alza a 90° mentre le porte si aprono **[M]**
  `[DTIC-F111]`.
- **F-22.** Baia molto complessa (paratie, porte, armi): separazione studiata con la fluidodinamica computazionale
  **[M]** `[DTIC-F22SEP]`. Lo spoiler di bordo d'attacco riduce la tendenza a cabrare, ma aggiunge resistenza **[M]**
  (studio numerico del 2022 citato in `[DTIC-F22SEP]` e nei riassunti).
- **Conseguenze per il gioco [B].** Il Prizrak ha uno **spoiler** davanti a ogni baia principale che si alza con le
  porte (FINZIONE plausibile, sul modello del F-111). Lo spoiler fa parte dell'animazione e della RCS della baia aperta.
- **Rischio simulato.** Probabilità di urto arma-aereo che cresce fuori dai limiti (§1.5). Un urto danneggia porte o
  arma secondo il modello dei danni (dossier 09 §8): non un tiro di dado fisso, ma il risultato del CALCOLO della §1.4
  con disturbi casuali dal seme della missione.

### 1.4 Separazione: quanto tempo serve (CALCOLO)

Spostamento verticale relativo all'aereo dopo la corsa dell'eiettore: `z = v0·t + ½·n·g·t²`, con `n` fattore di
carico dell'aereo (in volo livellato l'aereo accelera di 1 g verso l'alto rispetto all'arma che cade). Tempo per
scostarsi di **1,5 m** dalla baia (profonda 0,95 m, dossier 03 §8.2):

| v0 (m/s) | n = 0,5 | n = 1 | n = 2 | n = 4 |
|---|---|---|---|---|
| 5 | 0,27 s | 0,24 s | 0,21 s | 0,18 s |
| 6 | 0,23 s | 0,21 s | 0,19 s | 0,16 s |
| 8 | 0,18 s | 0,17 s | 0,16 s | 0,14 s |

Con le velocità vere delle bombe (*corretto secondo il dossier 29 §1 n. 15, 2026-12-04*, CALCOLO del 29 §13.4): a 3 m/s 0,38 / 0,33 / 0,27 s per
n = 0,5 / 1 / 2; a 4 m/s 0,31 / 0,28 / 0,24 s. Il distacco dura 0,3–0,4 s invece di 0,2.

Lettura: in cabrata a 4 g la separazione è più facile. Con `n` vicino a 0 conta solo l'eiettore; con `n < 0` l'arma
resta nella baia o la urta. A 30 Hz il distacco dura 5–8 passi di simulazione: va integrato a passo pieno, non saltato.

### 1.5 Limiti di sgancio dalla baia (STIMA [B])

| Limite | Valore proposto | Perché |
|---|---|---|
| Fattore di carico | da +0,5 a +4 g (missili eiettati fino a +5 g, come la R-27 dal MiG-29, dossier 03 §4.3) | Sotto +0,5 g la separazione dipende solo dall'eiettore |
| Rollio | ≤ 30° di inclinazione, velocità di rollio ≤ 30°/s | Un'arma che esce in rollio prende momenti laterali |
| Velocità | 550–1100 km/h per le KAB (dossier 03 §2.8); porte fino a 50 kPa di pressione dinamica e M 1,2 (dossier 09 §2.5) | |
| Angolo d'attacco | ≤ 12° | Flusso sotto la fusoliera più regolare |
| Derapata | ≤ 3° | |
| Tempo tra due sganci | ≥ 0,25 s nella stessa coppia di baie | Evita urti tra armi |

### 1.6 Effetti su assetto, baricentro, rumore e firma

- **Massa e baricentro** **[B]** (CALCOLO del dossier 09 §5.5): una KAB-500L sposta il baricentro di −0,15% di corda
  media e di 1,9 cm di lato; il SAU compensa. Sganciare **una sola arma** in una baia dà un momento di rollio da
  compensare.
- **«Salto»** dell'aereo: −525 kg a parità d'assetto fanno salire il fattore di carico di circa 2% (CALCOLO su 26 t):
  impercettibile per una KAB, sensibile per una KAB-1500 (~6%) **[B]**.
- **Resistenza** delle baie aperte: ΔCD 0,010–0,015 per baia (dossier 09 §2.5) **[B]**; per 2,5 s costa circa 1 km/h.
- **Rumore** **[M]** (fisica) / **[B]** (frequenze): rombo a toni discreti 15–55 Hz a 900 km/h (modi di Rossiter, dossier 09 §2.5). In cabina: tremito della
  cloche, botto sordo dell'eiettore (cartuccia o colpo pneumatico), colpo delle porte che si chiudono.
- **Firma radar** **[B]**: RCS della baia aperta ×30–100 nei settori bassi (concept torretta §5; dossier 01 §7.9 e 06 §4.3).
  Il motore deve accumulare l'«esposizione» per ogni radar che guarda in quei 2,5 s.
- **Firma IR e visiva** **[B]**: trascurabili, salvo il lampo e il fumo del motore di un missile acceso sotto l'aereo
  (§4.1).

---

## 2. Profili d'attacco sovietici

### 2.1 Quadro generale

- Secondo la definizione sovietica il bombardamento si fa **in volo livellato**, **in picchiata o in uscita dalla
  picchiata**, e **in cabrata**; in cabrata le bombe si possono sganciare con angoli sotto o sopra i 90°. La picchiata
  è la più precisa; la cabrata lascia avvicinamento e uscita a bassa quota, e l'aereo è lontano quando la bomba
  esplode. La distanza tra sgancio e bersaglio va da decine di metri a decine di chilometri **[A]** `[BSE-BOMB]`.
- Avvicinamento a 50–100 m, quanto consentono meteo e terreno; il pilota ha **3–6 s per identificare il bersaglio** e
  deve **lasciare l'area entro 10 s** dall'attacco; più passaggi solo da direzioni diverse **[A]** `[FM1]` (vedi
  anche dossier 05 §3.4).
- Fasce di quota sovietiche e velocità di penetrazione: dossier 05 §3.4.

### 2.2 Tabella dei profili (parametri per l'IA e per l'assistenza del giocatore)

| Profilo | Ingresso | Manovra | Sgancio | Uscita | Armi tipiche | Conf. |
|---|---|---|---|---|---|---|
| **Livellato basso** (с горизонтального полёта, ПМВ) | 50–200 m, 900–1100 km/h | Nessuna; correzioni di rotta ≤ 5° negli ultimi 10 s | 50–200 m sopra il bersaglio | Dritto, poi virata e discesa; via entro 10 s | Frenate FAB-500ShN, OFAB-250ShN (dossier 03 §3.3), RBK, KMGU | Ingresso [A] `[FM1]`; resto [M] (limiti delle armi nel 03) |
| **Livellato medio** | 1–5 km, 800–1000 km/h | Nessuna | Calcolato; KAB 0,5–5 km (03 §2.8) | Virata ≥ 90° per tenere il bersaglio sotto o dietro (laser) | KAB-500L/Kr, FAB | [M] |
| **Picchiata** (пикирование) | Salita a 2–4 km o ingresso dall'alto | Rovesciamento e picchiata a 20–45° | 600–1500 m sopra il bersaglio; l'uscita non scende sotto 300–500 m (schegge) | Richiamata a 4–5 g, poi virata e discesa | FAB, RBK, razzi S-8, Kh-25ML, Kh-29 (Su-25 e Su-17 in Afghanistan da 3500–4000 m sopra il terreno) | Definizione [A] `[BSE-BOMB]`; Afghanistan [M] `[WP-SU17]`; numeri [B] |
| **Cabrata** (кабрирование) | 30–100 m, ~1050 km/h; punto iniziale a ≤ 20 km dal bersaglio | Pieno motore, richiamata a 3,5–5,5 g | Ad angoli di 45° (preferito), 90° o 110° (questi ultimi per le armi nucleari) | L'aereo continua la manovra, si rovescia e torna indietro | Bombe nucleari (anni '60–'70); in convenzionale FAB e KAB | [M] `[16VA-HAWK]` (procedura del Su-7, valida anche per il Su-17) |
| **Cabrata convenzionale (proposta)** | 100–200 m, 900–1000 km/h | 3,5–4 g fino a 15–30° | 3,8–5,9 km prima del bersaglio (CALCOLO §8.5) | Virata di 135–180° verso il basso; designazione da dietro | KAB-500L, FAB-500 | [B] STIMA su fisica |
| **Uscita dalla picchiata** (на выходе из пикирования) | Picchiata | Sgancio durante la richiamata | — | come picchiata | FAB | [A] (esiste) `[BSE-BOMB]`; parametri [B] |
| **Missili TV/laser** (Kh-29T/L, Kh-25ML) | 100–200 m, poi salita breve («горка») a 1–2 km | Picchiata leggera 10–30° per vedere il bersaglio | Kh-29T: aggancio prima del lancio, poi libero; Kh-29L e Kh-25ML: il laser illumina fino all'impatto | Kh-29T: virata subito; laser: limiti d'azimut del designatore | Kh-29, Kh-25ML (dossier 03 §2.1, §2.4) | [B] |
| **Antiradar** (Kh-58, Kh-25MP) | Bassa quota, poi salita a 3–10 km o lancio in cabrata per la portata | Lancio verso il radar acceso | Distanza secondo quota | Discesa e virata | dossier 03 §2.2, §2.5 | [B] |

### 2.3 Bombe frenate e BetAB

- **Frenate** (FAB-500ShN, OFAB-250ShN): 30–500 m di quota, 530–1500 km/h secondo il tipo; paracadute aperto 1,0–1,4 s
  dopo lo sgancio; discesa a 45–47 m/s **[M]** (dossier 03 §3.3). CALCOLO a 950 km/h (§8.5): da 150 m la bomba cade
  in 7,8 s, 790 m dopo il punto di sgancio, a 52° e 44 m/s; l'aereo è **1,25 km avanti** quando scoppia. Se il
  paracadute non si apre, l'aereo è solo 60 m avanti: dentro le schegge.
- **BetAB-500ShP**: passaggio a **170–1000 m e 700–1150 km/h** **[M]** (dossier 03 §3.4). Sequenza: paracadute →
  bomba quasi verticale → razzo → penetrazione → scoppio ritardato **[M]/[B]**. Quota d'accensione e spinta del razzo:
  nessun dato serio (i «150 m, +210 m/s» di prima erano errati; *corretto secondo il dossier 29 §1 n. 9, 2026-12-04*).
  Il profilo è **livellato e dritto sulla pista**, con angolo d'incrocio di 10–30° rispetto all'asse (più crateri sulla
  pista) **[B]**. Intervallo tra le bombe di una coppia: 0,2–0,3 s, cioè 50–80 m di distanza a terra **[B]**.
- **BetAB-500 libera**: 30–5000 m; da bassa quota rimbalza: si usa in picchiata o da quota media **[M]** (03 §3.4).

### 2.4 Attacchi in coppia (пара) e uscita

| Schema | Descrizione | Conf. |
|---|---|---|
| **Coppia in colonna** | Il gregario segue a **15–30 s** (4–8 km) per non entrare nelle schegge delle bombe del capo; con le frenate bastano 5–10 s | [B] |
| **Coppia a tenaglia** | Due direzioni con 30–60° di differenza, stesso tempo sul bersaglio ±10 s: la contraerea si divide | Principio [A] `[FM1]` (più passaggi da direzioni diverse); numeri [B] |
| **Designazione reciproca** | Un aereo illumina col laser, l'altro sgancia: tecnica possibile con Kaira-24 (dossier 02 §1.2) | [B] |
| **Sole alle spalle** | Arrivo col sole dietro, in uscita di nuovo bassi | [A] `[FM1]` |
| **Uscita** | Via entro 10 s; virata di almeno 90° e discesa alla quota minima; nessun secondo passaggio sullo stesso asse | [A] `[FM1]` |
| **Bengala automatici** | In Afghanistan gli aerei d'attacco lanciavano bengala in automatico durante la corsa d'attacco; Su-17 e Su-25 alzarono la quota d'attacco a 3500–4000 m sopra il terreno | [M] `[WP-SU17]` |

### 2.5 Giorno, notte, maltempo

| Condizione | Che cosa cambia | Conf. |
|---|---|---|
| **Giorno sereno** | Tutti i profili. KAB-500Kr e Kh-29T solo di giorno (luce ≥ 50 lux, dossier 03 §8.1) | [M] |
| **Notte** | Niente bombe TV; laser con designatore termico o a bassa luminosità (concept torretta §2). La picchiata è possibile solo con riferimenti (bengala illuminanti, fuochi); il profilo tipico è livellato o in cabrata con navigazione strumentale. Il Su-24M era il bombardiere ognitempo sovietico | [M] |
| **Nubi basse** | La picchiata e la cabrata devono restare **sotto la base**: una cabrata a 20° sale a 650 m (§8.5), a 30° a 1250 m. Il laser non passa le nubi tra designatore e bersaglio | [A] (fisica) |
| **Pioggia, foschia** | Il laser si attenua (dossier 07); le bombe TV perdono contrasto; restano le frenate e le bombe libere guidate dal radar | [M] |
| **Vento** | Sposta le bombe libere: una frenata che scende 6–8 s a 45 m/s con 10 m/s di vento laterale deriva di 60–80 m (CALCOLO) | [A] (fisica) |
| **Minimi del pilota** | Le classi di pilota sbloccano notte e maltempo (dossier 05 §4.3) | [M] |

---

## 3. Profili d'attacco NATO (per l'IA)

### 3.1 Tabella

| Aereo e arma | Profilo | Parametri | Conf. e fonte |
|---|---|---|---|
| **Tornado IDS + JP233** (RAF, dalla metà degli anni '80 [B]) | Basso, dritto, livellato lungo la pista; i contenitori **restano sull'aereo** e si sganciano vuoti | 30 sottomunizioni antipista SG-357 (26 kg) e 215 mine HB-876 per contenitore, tutte frenate da paracadute. Quota di penetrazione fino a 60 m. Di notte l'esplosione delle sottomunizioni **illumina** l'aereo | [A] `[WP-JP233]`; quota [M] |
| **Tornado IDS + MW-1** (Luftwaffe e Italia, dal 1984) | Sorvolo in volo radente | Quota minima 30 m; espulsione in 0,6 s secondo una fonte; impronta 300–500 m di larghezza e 180–2500 m di lunghezza; contenitore da sganciare dopo l'uso; circa 4,7 t carico; 60 m e 1000 km/h secondo Jane's | [M] `[DEWIKI-MW1]` `[MF-MW1]`; i 0,6 s sono **in conflitto** con 2,5 km di impronta (a 280 m/s servono ~9 s): probabile intervallo tra le salve [B] |
| **F-111F + Pave Tack + GBU-10** | Ingresso basso e veloce (decine di metri, ~960 km/h); **lancio in cabrata** («Pave Tack toss») | Richiamata a circa **7 km** (23 000 ft) dal punto di mira; la torretta Pave Tack guarda indietro e il navigatore illumina fino all'ultimo secondo; uscita con virata a 4 g e discesa a ~90 m. Nel raid su Tripoli del 1986 su 7 aerei: 1 con bombe guidate, 2 balistiche, 3 rinunce, 1 abbattuto | [M] `[WH-EDC]` (racconto unico); esistenza del profilo [A] `[WP-PAVETACK]` |
| **A-10** | Bassissima quota (≤ 30 m), lento; salita breve («pop-up») per vedere il bersaglio; tiro e ridiscesa | Raffica di cannone di **2–3 s** (circa 130 colpi in 2 s); a ~1200 m di distanza obliqua l'80% dei colpi in 12 m di diametro; Maverick TV (o IR dal 1983–85) agganciato sul display prima del lancio | Raffica [M] `[MF-A10GUN]`; resto [B] |
| **A-10 + elicotteri (JAAT)** | Squadra mista: elicotteri sotto le cime degli alberi, A-10 sopra; artiglieria contro la contraerea; nata dalle prove JAWS del 1977 | Ogni componente copre i punti ciechi dell'altro | [M] `[WP-JAAT]` `[DTIC-JAAT]` |
| **F-16 e F-4** (bombe libere) | Salita breve dalla bassa quota e **picchiata con CCIP** | Ingresso 150 m a ~890 km/h; richiamata 6–8 km prima; salita a 30°; apice 1000–1200 m; picchiata 15–20°; sgancio a 450–600 m; ridiscesa con virate («jink») | [B] (forum e manuali di simulatori; nessuna fonte primaria) |
| **F-16 e F-4** (picchiata classica) | 30° o 45° da 3–4 km | Sgancio a 1–1,5 km sopra il terreno | [B] |
| **Jaguar** (RAF, Francia) | Livellato bassissimo con bombe frenate e a grappolo BL755 | 60 m, ~1000 km/h | [B] |
| **Harrier GR3** | Dispersione in boschi vicino al fronte; attacco basso con BL755 e razzi | Tempo di reazione corto (decollo da piazzole nascoste) | [M] (dispersione); [B] numeri |
| **AH-1S Cobra + TOW** | Dietro una cresta o un bosco in volo stazionario; **smascheramento**, puntamento, tiro, guida fino all'impatto, rimascheramento | Il TOW è filoguidato: il tiratore tiene la croce sul bersaglio per tutto il volo; il motore di lancio brucia 0,05 s dentro il tubo, quello di volo si accende a circa 7 m | [A] `[WP-TOW]` (motore); tattica [M] |
| **AH-64A + Hellfire** (in Germania dal 1987 circa [B]) | Volo stazionario in posizione di battaglia, oppure tiro senza vedere il bersaglio (aggancio dopo il lancio) con designazione da un esploratore (OH-58) o da terra | Hellfire a Mach 1,3; l'elicottero può restare nascosto | [M] `[WP-HELLFIRE]` e fonti divulgative |

### 3.2 Tattiche NATO contro la contraerea sovietica

- **Basso e veloce** in Europa centrale (Tornado con radar di inseguimento del terreno a 60 m), contro Shilka, Strela
  e fanteria con fuoco di massa (§5.6) **[M]**.
- **A distanza** (Maverick, Hellfire, Pave Tack): restare fuori dalla portata dei cannoni (2,5 km per la Shilka,
  `[WP-SHILKA]`) **[M]**.
- **Soppressione**: F-4G «Wild Weasel», EF-111A, disturbatori in pod, artiglieria contro i SAM nel JAAT **[M]**
  (dossier 06 §8.1).
- **Manovre contro i SAM**: dal Vietnam la «rottura» (SAM break): picchiare per prendere velocità e poi tirare forte al
  momento giusto; troppo presto o troppo tardi la testata trova l'aereo. I sovietici rispondevano con salve di tre
  missili e con lanci simulati **[A]** `[NMUSAF-SAM]`.
- **Per l'IA NATO [B]**: scelta del profilo secondo la minaccia nota (§6.4): con Shilka e Osa vicini, solo lanci a
  distanza o una passata unica da direzione mascherata; con difese deboli, picchiata e due passaggi.

---

## 4. Aria-aria

### 4.1 Lancio dei missili: rotaia o espulsione

| Missile | Lanciatore | Come lascia l'aereo | Che cosa si vede | Conf. |
|---|---|---|---|---|
| R-60M | APU-60 (rotaia) | Motore acceso sulla rotaia | Lampo e scia di fumo; piccolo | [M] (03 §4.1) |
| R-73 | P-72 (rotaia) | Motore acceso sulla rotaia; dal Prizrak su trapezio (§1.2) | Lampo, scia grigia | [A] rotaia `[AW-R73]`; scia [B] |
| R-27R/T | APU-470 (rotaia) o **AKU-470 (eiezione)**; l'AKU-470 porta **solo l'R-27R**, l'R-27T va su rotaia perché il lanciatore non ha il refrigerante del cercatore [M] `MIS-R27` — *corretto secondo il dossier 29 §1 n. 8, 2026-12-04* | Dalla fusoliera: espulso, poi acceso | Il missile «cade» per un istante, poi parte con una fiammata | [A] lanciatori `[AW-R27]`; tempi [B] |
| AIM-9L/M | Rotaia (LAU-7 e simili) | Acceso sulla rotaia; l'AIM-9M ha un motore a fumo ridotto | Fumo meno visibile per l'AIM-9M | [M] |
| AIM-7F/M | Eiettori sotto la fusoliera (F-15, F-4); rotaie alari su alcuni aerei | Espulso, poi acceso | Scia lunga e visibile | [M] |
| Sky Flash (Tornado ADV) | Semi-incassato a eiezione | Espulso, poi acceso | come AIM-7 | [M] |

**Visibilità del lancio** **[M]**. Scia di fumo, fiammata del motore e, di notte, il bagliore: si vedono a chilometri
(dossier 07 §5). Il motore brucia pochi secondi; poi il missile vola in planata senza scia (guida e perdita di
energia nel dossier 06 §7). Un missile IR **non dà avviso**: nessun RWR lo sente. Lo si scopre solo vedendolo
(pilota, gregario) o con un avvisatore di lancio IR, rarissimo (Mak-UL sul dorso del Su-24M, dossier 02 §4.4) **[M]**.

### 4.2 Tattiche d'intercettazione e di combattimento dell'epoca

| Lato | Tattica | Conf. |
|---|---|---|
| **URSS (PVO e VVS)** | Intercettazione guidata da terra (наведение): il controllore porta il caccia in posizione; iniziativa del pilota limitata (dossier 05 §3.6). Caccia in coppia o in pattuglia di quattro | [M] |
| URSS, MiG-29 e Su-27 (dal 1984–85) | Prima la R-27 a distanza (radar o IRST), poi la R-73 col casco Shchel-3UM nel combattimento vicino (dossier 03 §4.2–4.3) | [M] |
| URSS, MiG-23 | R-24 e R-60; meno agile in combattimento vicino | [M] |
| **NATO, F-15C** | Coppie o pattuglie con distribuzione dei bersagli per radar; AIM-7 oltre la vista solo se le regole d'ingaggio lo consentono, altrimenti identificazione visiva e AIM-9 | [M] (regole: §6) |
| NATO, F-16A | Combattimento vicino con AIM-9L a tutti gli aspetti; niente missile radar fino all'AMRAAM | [M] |
| NATO, F-4F | Senza missili radar fino agli anni '90 (dossier 04 §4 e visione §4): AIM-9 e cannone | [M] |
| NATO, Tornado ADV | Intercettatore a lungo raggio; radar Foxhunter immaturo nel periodo (visione §4) | [M] |
| **Regola generale [B]** | Chi spara per primo a distanza vince se le regole d'ingaggio permettono il tiro oltre la vista. In Europa, con molti aerei amici in volo, spesso non lo permettevano | [B] |

### 4.3 Manovre difensive

| Minaccia | Manovra | Effetto fisico (dossier) | Conf. |
|---|---|---|---|
| Radar a impulsi Doppler o missile semiattivo | **Beaming / notch**: virare per mettere il radar a 90° (velocità radiale ≈ 0), scendere vicino al terreno | Bersaglio nel filtro del clutter (06 §3.4); la scia del Doppler sparisce | [A] fisica; uso [M] |
| Idem, a distanza media | **Chaff** in coppia con il beaming | La nuvola resta nella stessa cella Doppler (06 §6.6) | [M] |
| Missile radar in arrivo, ultimi secondi | **Rottura**: virata al massimo fattore di carico verso il missile o perpendicolare, con discesa, a 2–4 s dall'impatto stimato | Massima velocità angolare della linea di vista: il missile satura (06 §7.1) | [A] principio `[NMUSAF-SAM]` |
| Missile IR | **Bengala** (prima e durante la virata); virata verso il sole o verso il missile; motori al minimo se possibile | Il baricentro IR si sposta sul bengala (06 §6.7) | [M] |
| Area con Strela e Stinger | Bengala preventivi durante l'attacco, quota sopra la loro portata | Afghanistan: bengala automatici e quote di 3,5–4 km | [M] `[WP-SU17]` |
| Tutte | Mascheramento col terreno | Linea di vista interrotta (06 §2.2) | [A] |

### 4.4 Che cosa fa il pilota dell'IA quando l'SPO-15 o l'RWR suona (STIMA [B], da tarare)

L'IA legge **gli stessi segnali** che il giocatore vede: settore, tipo, potenza, aggancio e lancio come nel dossier 02
§4.1 (SPO-15) o nei RWR NATO. Nessuna conoscenza in più.

| Segnale | Reazione dell'IA (attacco) | Reazione dell'IA (caccia) |
|---|---|---|
| Ricerca (radar che scandisce), debole | Continua; scende se possibile; prende nota del settore | Continua; prepara l'intercettazione se il tipo è un caccia nemico |
| Ricerca, forte, tipo SAM | Corregge la rotta per restare fuori dalla zona nota o dietro il terreno | idem |
| **Aggancio** (inseguimento continuo, CW di un illuminatore HAWK in banda X) | Virata per mettere l'emettitore a 90°; discesa; chaff; se la missione lo consente, rinuncia | Beaming e chaff; se in vantaggio, attacca il lanciatore (aereo) |
| **Lancio** (segnale di guida o missile visto) | Rottura al momento giusto (tempo stimato all'impatto 2–4 s): massimo g, chaff, poi uscita bassa | idem; poi riprova se ha energia |
| Missile IR visto (dal pilota o dal gregario, modello visivo del dossier 07) | Bengala e virata subito | idem |
| Nessun segnale ma colpi di cannone o traccianti | Virata e discesa; via dall'asse | idem |

Parametri per tipo di pilota e classe (dossier 05 §4.1): ritardo di reazione 0,5–2 s, errore sul tempo della rottura
±1 s, carico massimo tollerato. Il pilota inesperto rompe troppo presto e perde energia.

---

## 5. Lancio dei SAM e fuoco della contraerea

### 5.1 Sequenze visibili del lancio

| Sistema | Che cosa si vede, in ordine | Conf. e fonte |
|---|---|---|
| **I-HAWK** | Il lanciatore M192 (3 missili) ruota e alza le rampe verso il punto di intercetto; lancio con fiammata e nuvola di polvere; **5 s di spinta forte** con scia densa, poi **21 s di crociera** con scia più debole; cadenza 1 missile ogni 3 s; «Shoot One» o «Ripple Two» | Motore M112 5 + 21 s [A] `[WP-HAWK]`; cadenza [M] (dossier 04 §2.3); rotazione [B] |
| **Patriot** | Lanciatore M901 remoto con 4 contenitori, alzato a un angolo **fisso** (circa 38°) e orientato verso il settore di minaccia; il coperchio del contenitore si rompe, fiammata, scia lunga; due missili a **4,2 s** di distanza in una salva | Salva [M] `[WP-PATRIOT]`; angolo [M] |
| **Roland** | Torretta su Marder o AMX-30 con 2 tubi pronti; **ricarica automatica in 10 s** da un caricatore di 8 | [A] `[WP-ROLAND]` |
| **Rapier** | Lanciatore trainato con 4 missili, reazione **~6 s**, portata massima in **~13 s** | [A] `[WP-RAPIER]` |
| **Stinger** | Il tiratore in piedi; motore d'espulsione che spinge fuori il missile; motore di volo acceso a qualche metro; autodistruzione a **17 s** dal lancio | [A] `[WP-STINGER]` |
| **SA-6 «Kub»** (amico) | La СПУ 2P25 orienta le rampe col servo elettrico; durante la corsa sulla rampa due aste tagliano i connettori; razzo-statoreattore: 3–6 s di razzo, poi statoreattore | [M] `[PVO-KUB]` |

### 5.2 Cadenze, salve e tempi

| Sistema | Cadenza / salva | Reazione | Conf. |
|---|---|---|---|
| I-HAWK | 1 missile / 3 s; 1 o 2 per bersaglio; 2 bersagli per batteria | 30–35 s | [M] (04 §2.3, §2.13) |
| Patriot | 2 missili a 4,2 s | dossier 04 | [M] |
| Roland | 2 pronti, poi 10 s per ricaricare | 6–8 s il primo, 2–6 s i successivi | [A]/[M] `[WP-ROLAND]` |
| Rapier | 4 pronti | ~6 s | [A] |
| Stinger | 1 | ≥ 6 s dall'attivazione (04 §2.13) | [M] |
| SA-6 Kub | 2–3 missili per bersaglio; 1 bersaglio (2 nel Kub-M4) | **22–28 s** (Kub 26–28; Kub-M1 e M3 22–24) | [M] `[PVO-KUB]` |

### 5.3 Ricarica

| Sistema | Mezzo | Missili | Tempo | Conf. e fonte |
|---|---|---|---|---|
| **I-HAWK** | **M501** (trattore caricatore a forche); missili di riserva sui pallet M390 | Batteria tipo: 6 lanciatori × 3 = 18 pronti; 12 pallet con 36 missili; 3 M501 | **~10 min** per ricaricare (dato generico) | Dotazione [M] `[WP-HAWK]`; 10 min [M] `[GS-HAWKSPEC]` `[16VA-HAWK]` |
| **Patriot** | Autocarro con gru (GMT, M985 HEMTT) | 4 contenitori per lanciatore (PAC-1/PAC-2) | Oggi lo standard è **1 ora** per togliere e rimettere 4 contenitori, squadra di 5; un reparto riporta 53 min | [M] `[AFCENT-PAT]` (dato moderno, nessun dato degli anni '80) |
| **Roland** | Caricatore interno | 8 + 2 | 10 s per tubo | [A] `[WP-ROLAND]` |
| **Rapier** | Rimorchio di 10 missili | 4 sul lanciatore | Ricarica a mano; tempo non trovato | [M] / lacuna |
| **SA-6 Kub** | **ТЗМ 2T7** su ZIL-131, con gru idraulica | 3 missili per ТЗМ; 2 ТЗМ per batteria secondo una fonte, 4 secondo un'altra | Tempo non trovato; STIMA 10–15 min per СПУ | Mezzo [M] `[RUWP-KUB]`; numero in conflitto [B]; tempo [B] |
| Gepard | Munizioni a mano o con mezzo | 640 colpi c/a | In Ucraina: «un'ora e mezza» | [B] `[WP-GEPARD]` |

**Modello di ricarica HAWK proposto (STIMA [B], tarato sui 10 min):** posizionamento del M501 1 min; 2 min per missile;
1,5 min di spostamento. Un lanciatore con 3 missili: **8,5 min**. Due missili dopo un «Ripple Two»: **6,5 min**. Una
batteria che ha sparato tutti i 18 missili, con 3 M501 già carichi: 3 lanciatori pronti a 8,5 min, gli altri 3 a
**~23 min** (i M501 tornano ai pallet, caricano 3 missili in 4,5 min, ripartono). Durante la ricarica il lanciatore
**non spara** (personale sul lanciatore). Il dossier `[16VA-HAWK]` usa proprio i 10 min per concludere che le ondate
successive passano mentre le batterie ricaricano.

### 5.4 Contraerea a canne

| Arma | Cadenza | Raffica tipica | Altro | Conf. |
|---|---|---|---|---|
| **Gepard** (2 × 35 mm) | 550 colpi/min per canna, 1100 in tutto | 24 colpi per canna (48) in modo limitato, 48 per canna (96) in modo normale: **2,6 s** o **5,2 s** | 640 colpi c/a: 35 s di fuoco continuo | [M] `[WP-GEPARD]` |
| **M163 Vulcan** (20 mm) | 3000 colpi/min a raffiche; 1000 in continuo | 10, 30, 60 o 100 colpi | Portata utile 1200 m | [A] `[WP-M163]` |
| **ZSU-23-4 Shilka** (amica) | 850–1000 colpi/min per canna, 3400–4000 in tutto | 3–10 colpi (per canna, interpretazione [B]); anticipo ricalcolato a ogni raffica | Portata utile 2,5 km; 30–35 s di fuoco continuo | [M] `[WP-SHILKA]` |
| Fuoco di massa di fanteria (Patto) | Armi leggere e mitragliatrici dei carri | Settori di fuoco assegnati dal comandante di compagnia | Addestramento routinario | [A] `[FM1]` |

**Traccianti e sbarramento [B].** I nastri contengono proiettili traccianti a intervalli (un colpo ogni 3–5); il
tracciante brucia 3–6 s; le munizioni antiaeree si autodistruggono a fine traiettoria (sbuffi grigi in cielo). Il
fuoco di sbarramento (заградительный огонь) si spara in un volume davanti alla rotta prevista, non sull'aereo.

### 5.5 Stinger: identificazione e lancio

| Passo | Dettaglio | Conf. |
|---|---|---|
| 0 | Squadra di 2 (capo squadra e tiratore); ricevono l'allarme e lo stato di controllo delle armi (04 §4.4) | [A] squadra `[WP-STINGER]` |
| 1 | Scoperta visiva; riconoscimento del tipo (addestramento sulle sagome) | [M] |
| 2 | **Interrogazione IFF** (interrogatore AN/PPX-1 sull'impugnatura): due «bip» = amico certo (Mode 4); un «bip» = amico possibile (Mode 3); nessuna risposta = sconosciuto | [M] `[FAS-FM44-46]` |
| 3 | Inserimento della **BCU** (argon e batteria): **45 s** di autonomia, poi serve un'altra BCU | [A] `[WP-STINGER]` |
| 4 | Tono di acquisizione del cercatore; sblocco del cercatore (uncage) col pulsante | [M] |
| 5 | Sopraelevazione e anticipo secondo il reticolo | [M] |
| 6 | Tiro: motore d'espulsione, poi motore di volo; il tiratore resta esposto; autodistruzione a 17 s | [A] `[WP-STINGER]` |
| Tempi | Dall'attivazione al tiro ≥ 6 s; 4 km in ~7 s (04 §2.13) | [M] |

Per il Prizrak: un aereo senza IFF NATO dà «nessuna risposta». In *weapons tight* il tiratore spara solo se riconosce
un tipo ostile; una sagoma sconosciuta, di notte, gli fa esitare (STIMA: probabilità di identificazione dal modello di
Johnson del concept torretta §6, applicato all'occhio).

---

## 6. Dottrina, regole d'ingaggio e livello di crisi

### 6.1 Chi autorizza il fuoco

| Lato e livello | Autorità | Fatti di riferimento | Conf. |
|---|---|---|---|
| NATO, SAM | Il SOC/CRC fissa lo **stato di controllo delle armi** (hold, tight, free) per sistema, volume o tipo d'aereo; la batteria spara dentro quello stato | dossier 04 §4.4 | [A] |
| NATO, caccia in pace | Intercettazione (QRA), identificazione visiva, accompagnamento; nessun tiro senza ordine | dossier 04 §4.6 | [M] |
| URSS, pace | Autorizzazione dall'alto (posto comando di difesa aerea); il pilota chiede, il comando decide | **Rust, 1987**: tre battaglioni SAM lo seguirono ma non ebbero l'autorizzazione; un pilota di MiG-23 vide un aereo «tipo Yak-12», chiese di attaccare e gli fu negato **[A]** `[WP-RUST]`. **KAL 007, 1983**: il pilota del Su-15 sparò **quattro raffiche di cannone, oltre 200 colpi**, senza traccianti (proiettili perforanti), poi ricevette l'ordine di distruggere il bersaglio **[A]** `[WP-KAL]` (altre fonti: tre raffiche, cifre diverse [B]) | |
| URSS, pace (legge) | Legge sul confine di Stato del 1982 | dossier 05 §6.3 | [M] |
| URSS, guerra | Corridoi per il rientro degli aerei amici; IFF «Parol'» (dossier 02 §6.2); disturbo amico che degrada la guida | dossier 05 §2.5, visione §4.1 | [M] |
| NATO, guerra | MEZ e FEZ (dossier 04 §4.3); weapons free fuori dai corridoi | [M] |

### 6.2 Identificazione positiva

- **NATO**: IFF Mode 4 = amico; senza risposta in *weapons free* il Prizrak è un bersaglio; in pratica identificazione
  soprattutto visiva (dossier 04 §4.5) **[M]**.
- **Il caso del 1982**: un Phantom della RAF in esercitazione abbatté per errore un Jaguar con un AIM-9G (dossier 04
  §4.6) **[A]**. Nel gioco il fuoco amico deve essere possibile da entrambe le parti.
- **URSS**: «Parol'» risponde ai radar amici; nessuna marca = «nemico» sul MiG-29 (dossier 02 §6.2) **[M]**.

### 6.3 Intercettazione in tempo di pace

- **Segnali internazionali (ICAO, Annesso 2, appendice 2)**: l'intercettore si porta un po' sopra e davanti, di solito
  a sinistra, e **dondola le ali** (di notte lampeggia con le luci); poi una virata lenta in piano verso la rotta da
  seguire. L'intercettato risponde dondolando le ali e segue. Per lasciarlo andare l'intercettore fa una virata in
  salita di 90° o più senza tagliargli la rotta **[M]** `[ICAO-A2]` (conoscenza consolidata; testo non riletto in
  questa sessione).
- **Colpi di avvertimento**: usati dai sovietici (KAL 007, §6.1); senza traccianti non si vedono **[A]** `[WP-KAL]`.
- **NATO**: accompagnamento e segnali; nessuno spara senza ordine (dossier 04 §4.6) **[M]**.

### 6.4 Regole per l'IA e per il giocatore, per livello di crisi (PROPOSTA [B])

| Regola | Guerra fredda (missioni negabili) | Guerra limitata | Guerra convenzionale |
|---|---|---|---|
| SAM NATO | *Weapons hold*; radar accesi a rotazione di prontezza (04 §4.6) | *Weapons tight*: ostile = 2 indizi indipendenti (niente IFF + profilo ostile, oppure riconoscimento visivo o elettro-ottico) | *Weapons free* fuori da corridoi e FEZ |
| Caccia NATO | Intercettano, identificano, accompagnano, segnalano; fuoco solo con autorizzazione esplicita (evento di scenario, ritardo di minuti) | Tiro oltre la vista solo con identificazione elettronica; altrimenti visiva | Tiro oltre la vista nelle zone dichiarate ostili |
| Prizrak (giocatore) | Armi in sicura salvo autodifesa autorizzata dal briefing; l'obiettivo è **non farsi vedere** (visione §10.1) | Bersagli da lista; identificazione positiva prima dello sgancio; criteri di rinuncia (laser perso, bersaglio non riconosciuto, civili nella zona) | Bersagli d'opportunità ammessi; danni collaterali contati |
| Caccia sovietici IA | Come i NATO, con autorità più centralizzata (§6.1): chiedono e attendono (STIMA 30 s–3 min) | Fuoco su autorizzazione del posto comando | Guida da terra; iniziativa limitata |
| Contraerea sovietica | Hold | Tight, con rischio di fuoco amico ai corridoi | Free fuori dai corridoi; fuoco di massa della fanteria |
| Conseguenze | Rottami, foto, voci radio contano più dei colpi (05 §6.3) | Penalità di carriera per collaterali | Statistiche normali |

**Criteri di rinuncia del giocatore e dell'IA** (stessa tabella, dossier 05 e visione §10.5): bersaglio non
identificato entro 3–6 s di vista (`[FM1]`); laser perso prima degli ultimi 3 s; limiti di sgancio violati; minaccia
SAM agganciata con più di N secondi di esposizione residua (N per profilo).

---

## 7. Animazioni

### 7.1 Che cosa si muove e con che tempi

| Parte | Tempo | Conf. | Note di resa |
|---|---|---|---|
| Porte delle baie principali e spoiler | 0,8–1,0 s apertura, idem chiusura | [B] (§1.2) | 2 ante per baia, cerniera esterna; spoiler a 90° con le porte |
| Eiettore | 0,05–0,1 s | [M] (AVEL) | 2–3 passi a 30 Hz: basta mostrare il pistone esteso un fotogramma |
| Trapezio delle baie laterali | 0,5–0,8 s fuori, idem dentro | [B] | Il missile si accende sul trapezio: fiammata sotto l'ala |
| Carrello | Retrazione 5–8 s, estrazione 6–10 s, portelli in sequenza | [B]; coerente col MiG-21US, 7–8 s [A] (dossier 25 §B1) | Ruotino gemellato con parafango (visione §3.4) |
| Tettuccio | Apertura e chiusura 6–10 s; sgancio in emergenza 0,1–0,3 s | [B] | |
| Aerofreni | **2–3 s** a fondo corsa (prima 1–2 s; il MiG-29 ne fa circa 3 [M]) — *corretto secondo il dossier 25 §P1 e «Correzioni da fare altrove», 2026-12-04* | [B]; MiG-29 [M] | Aumentano la RCS se sporgono (dossier 01). Il pannello dorsale ruota con l'angolo vero, vano scuro sotto (dossier 25 §P1) |
| Superfici di comando | Velocità massime degli attuatori dal modello di volo (dossier 09 §3) | [A] (metodo) | Si animano con l'angolo vero calcolato dal modello, non con un'animazione fissa |
| Ugelli del postbruciatore | 1–3 s | [B] | |
| Paracadute freno | Estrazione ~1 s; sgancio a fine corsa | [B] | |
| Torretta «Sova» | Uscita e rientro come nel concept (§3 e §5 del concept) | — | |
| **Eiezione (K-36D)** | Maniglia → tettuccio sganciato (0,1–0,3 s) → seggiolino fuori (0,3–0,5 s) → aste stabilizzatrici con piccoli paracadute → paracadute principale aperto in 1,5–3 s → separazione dal seggiolino → discesa a 5–7 m/s (5,5 m/s dichiarati, di più nei film [A]). **Timer della vela** sotto 1500 m secondo la velocità: 0,65 s fino a 680 km/h, 1,0 s a 741, 1,8 s a 926, 2,2 s a 1111, 2,5 s a 1278 [A]; fra 1500 m e la **quota impostata prima del decollo** (1500–5900 m) 4 s fissi; sopra quella quota si cade col sedile fino a raggiungerla (dossier 24 §B1) — *corretto secondo il dossier 24 «Cose da correggere altrove», 2026-12-04* | Zero-zero è il K-36DM; il K-36D, sul Su-24, sopra 70 km/h [M], dossier 24 §B1; tempi [B] | Sequenza da animare anche per l'IA: un'eiezione si vede a chilometri (tettuccio, razzo, vela) |
| Lanciatore HAWK M192 | Rotazione e alzata delle rampe in pochi secondi | [B] | Si muove solo dopo l'assegnazione del bersaglio: segnale visivo per chi osserva |
| Lanciatore Patriot | Fisso in alzata durante il tiro; si orienta all'installazione | [M] | Nessun movimento al lancio |
| Torretta Roland | Rapida, segue l'inseguitore | [M] | |
| Gepard, Shilka | Torretta e canne seguono il bersaglio; radar di scoperta che ruota | [M] | |
| Antenne radar | PAR e CWAR dell'HAWK 20 giri/min; radar di scoperta 3D 5–6 giri/min (04 §1, §2.3) | [M]/[A] | La rotazione dipende dallo stato di emissione: radar spento = antenna ferma |
| M501, autocarri con gru | Movimenti di ricarica (§5.3) | [B] | Visibili in ricognizione: una batteria che ricarica è vulnerabile |
| Elicotteri | Smascheramento: salita di 5–15 m dietro la cresta, poi giù | [B] | |

### 7.2 Quanti pixel fa una cosa a 640×480 (CALCOLO)

Ipotesi: campo orizzontale di 60° su 640 pixel, cioè 10,7 pixel per grado (da fissare con la grafica, dossier 10).

| Oggetto (dimensione) | 100 m | 250 m | 500 m | 1 km | 2 km | 5 km |
|---|---|---|---|---|---|---|
| Apertura del Prizrak (14 m) | 85 | 34 | 17 | 8,6 | 4,3 | 1,7 |
| Porta di baia, rampa HAWK, missile HAWK (5 m) | 31 | 12 | 6,1 | 3,1 | 1,5 | 0,6 |
| Antenna del PAR (6,7 m) | 41 | 16 | 8,2 | 4,1 | 2,0 | 0,8 |
| Tettuccio (2 m) | 12 | 4,9 | 2,4 | 1,2 | 0,6 | 0,2 |
| Uomo (1,8 m) | 11 | 4,4 | 2,2 | 1,1 | 0,6 | 0,2 |
| Ruota o gamba del carrello (1 m) | 6,1 | 2,4 | 1,2 | 0,6 | 0,3 | 0,1 |

### 7.3 Livelli di dettaglio delle animazioni (PROPOSTA [B])

Regola: un'animazione si disegna solo se la parte mobile copre almeno **2 pixel**; lo **stato** dell'animazione vive
sempre nella simulazione (serve al replay, alla RCS e all'IA), anche quando non si disegna.

| Livello | Distanza tipica | Che cosa si anima |
|---|---|---|
| L0 | < 300 m (o camera di replay vicina) | Tutto: porte, spoiler, eiettori, carrello, tettuccio, superfici, pilota che si eietta, ruote degli autocarri |
| L1 | 300 m – 1,5 km | Porte, carrello, superfici grandi, lanciatori, antenne, torrette |
| L2 | 1,5 – 5 km | Solo le grandi: antenne che ruotano, rampe che si alzano, torrette; effetti (fiammate, fumo, traccianti, bengala) |
| L3 | > 5 km | Punto o sagoma; luci; scie, fumo e lampi (effetti, dossier 16), che restano visibili molto più lontano dei modelli |

Le animazioni seguono l'interpolazione tra due passi del dossier 10 §2.10. Le spie e i lampeggi restano a ritmo fisso.

---

## 8. Implicazioni per il gioco

### 8.1 File dati (proposta)

```toml
# profili/attacco/kabrirovanie_kab.toml  — lancio in cabrata, versione convenzionale (STIMA [B])
[profilo]
nome = "кабрирование, KAB-500L"
lato = ["URSS"]                  # lo stesso schema serve al «Pave Tack toss» NATO
ingresso = { quota_m = [100, 200], vel_kmh = [900, 1000] }
richiamata = { carico_g = [3.5, 4.0], angolo_sgancio_deg = [15, 30] }
sgancio = { calcolato = true, nz_g = [0.5, 4.0], rollio_max_deg = 30 }
uscita = { virata_deg = [135, 180], carico_g = 5, quota_m = 100 }
designazione = { da_dietro = true, azimut_max_deg = 35, ultimi_s = 10 }
meteo = { base_nubi_min_m = "apice + 150" }
fonti = ["dossier 17 §2.2, §8.5", "BSE: Бомбометание"]
```

```toml
# sequenze/prizrak_baia_principale.toml  (STIMA [B])
[sequenza]
porte_apertura_s = 0.9
spoiler = true
eiettore = { corsa_m = 0.23, v0_ms = 6.0, durata_s = 0.08, rotazione_picchiata_deg_s = 10 }
intervallo_tra_baie_s = 0.25
porte_chiusura_ritardo_s = 0.5
porte_chiusura_s = 0.9
rcs = { moltiplicatore_settori_bassi = [30, 100] }   # dossier 01 §7.9, 06 §4.3
rumore = "rossiter_baia_5m"                          # dossier 09 §2.5
```

```toml
# lanciatori/hawk_m192.toml
[lanciatore]
missili = 3
cadenza_s = 3.0                 # [M] dossier 04 §2.3
rotazione_deg_s = 30            # [B]
ricarica = { mezzo = "m501", posizionamento_min = 1.0, per_missile_min = 2.0, spostamento_min = 1.5 }  # [B] tarato su 10 min
spara_durante_ricarica = false
```

```toml
# ia/regole_ingaggio.toml (estratto)
[livello.guerra_fredda.sam_nato]
stato = "hold"
[livello.guerra_limitata.sam_nato]
stato = "tight"
indizi_ostile = 2
[livello.guerra_convenzionale.sam_nato]
stato = "free"
eccezioni = ["corridoi", "FEZ"]
[reazione_rwr]
ritardo_s = { classe3 = 2.0, classe2 = 1.2, classe1 = 0.8, cecchino = 0.5 }
errore_rottura_s = { classe3 = 1.0, cecchino = 0.3 }
```

### 8.2 Regole dell'IA (riassunto)

1. **Stessi profili, stessi limiti.** L'IA sceglie un profilo dal file dati secondo arma, bersaglio, minacce note,
   meteo e luce; li vola col modello ridotto del dossier 09 §9.3; sgancia solo dentro i limiti della §1.5 e del 03.
2. **Stessi segnali.** Reagisce all'RWR e a ciò che vede secondo la §4.4; i missili IR non si annunciano.
3. **Stesse regole d'ingaggio.** Tabella §6.4; le autorizzazioni hanno ritardi; i dinieghi sono possibili (Rust).
4. **Stessa logistica.** Le batterie ricaricano con i mezzi veri e i tempi della §5.3; un lanciatore in ricarica non
   spara; dopo il tiro una batteria HAWK può spostarsi (visione §4).
5. **Stessa contraerea.** Raffiche, traccianti e sbarramento della §5.4, con anticipo calcolato; la fanteria del Patto
   spara in massa in settori.

### 8.3 Che cosa serve per la vertical slice di Fulda 1986

| Elemento | Contenuto minimo | Riferimenti |
|---|---|---|
| Sgancio di 2 KAB-500L | Sequenza §1.2 con porte, spoiler, eiettori, intervallo 0,25 s; separazione a passo pieno (§1.4); limiti (§1.5); RCS della baia aperta per 2,5 s; rumore; baricentro (09 §5.5) | §1, concept torretta §5 |
| Profili | Livellato medio e cabrata convenzionale; uscita con virata di 135–180° e designazione da dietro (§8.5, caso 7) | §2.2 |
| Designazione laser | Torretta Sova, azimut ±35°, ultimi 10 s; fumo della prima bomba | concept torretta §5–6 |
| Batteria I-HAWK PIP II | Catena del 04 §2.3; lancio visibile (rotazione delle rampe, fiammata, polvere, scia 5 + 21 s); «Ripple Two»; ricarica con M501 (§5.3); antenne a 20 giri/min | §5, dossier 04 §6.4 |
| Gepard (facoltativo) | Raffiche da 48/96 colpi, traccianti, radar che ruota | §5.4 |
| Intercettazione (facoltativa) | Coppia di caccia (F-4F d'allarme o F-15C da una CAP, 04 §3.5) con le regole del livello di crisi della missione; segnali ICAO in guerra fredda | §4, §6 |
| IA dei piloti | Reazione all'SPO-15 e all'RWR (§4.4) per i caccia NATO e per gli amici simulati | §4.4 |
| Animazioni | L0–L3 (§7.3) per Prizrak, HAWK, M501, Gepard | §7 |

### 8.4 Coerenza col concept della torretta (da correggere)

Il concept `docs/02_concept_torretta_ottica.md` §5 mette lo sgancio a **5,1 km** e l'impatto **15 s** dopo. A
950 km/h una KAB-500L in volo livellato percorre in 15 s circa 3,6 km in orizzontale (CALCOLO, caso 4): i due numeri
non stanno insieme. Proposta: o sgancio a ~3,7 km di distanza obliqua da ~1000 m con 15 s di caduta, o sgancio a 5,1 km
in cabrata leggera (15–20°) con 16–21 s di caduta. Da decidere col concept.

### 8.5 Casi di prova numerici (CALCOLO)

Tutti i risultati sono **[B]**: il calcolo è esatto, le ipotesi no. Ipotesi comuni: KAB-500L 525 kg, diametro 0,40 m, Cd 0,30 sotto M 0,7, crescente fino a 0,55 a M 1,0 **[B]**;
atmosfera ISA; traiettoria **balistica** (la guida laser corregge solo negli ultimi secondi); aereo a velocità costante
nella richiamata (approssimazione: in realtà perde qualche decina di km/h).

| # | Caso | Risultato | Uso |
|---|---|---|---|
| 1 | **KAB-500L in volo livellato a 120 m e 950 km/h** | Caduta 5,0 s; 1277 m in avanti; impatto a 11° e 252 m/s; l'aereo è **solo 43 m** oltre il punto d'impatto. **Sgancio da negare**: sotto la quota minima di 500 m (03 §2.8), angolo troppo basso per la testata, aereo nelle schegge | Test del rifiuto |
| 2 | **Cabrata da 120 m e 950 km/h, 4 g fino a 20°** | Richiamata 3,1 s; sgancio 804 m dopo l'inizio della richiamata, a 261 m; apice della bomba 649 m; impatto **4,57 km** oltre il punto di sgancio dopo **20,5 s**, a 28° e 230 m/s | Profilo della vertical slice |
| 3 | Cabrata 4 g fino a 30° | Sgancio a 430 m; apice 1241 m; **5,80 km** in 28,9 s; 40° | Base delle nubi ≥ 1,4 km |
| 3b | Cabrata 4 g a 15° / 45° | 3,77 km in 16,1 s (apice 425 m) / 6,48 km in 40,2 s (apice 2372 m) | Limiti del profilo |
| 4 | Volo livellato, 950 km/h, da 500 / 1000 / 3000 / 5000 m | 2,55 km in 10,3 s / 3,55 km in 14,7 s / 5,96 km in 26,0 s / 7,57 km in 34,2 s | §8.4 |
| 5 | Picchiata di 30°, 900 km/h, sgancio a 1500 m | 1,90 km in 9,3 s; impatto a 46° | Profilo NATO e sovietico |
| 6 | **FAB-500ShN** a 950 km/h da 50 / 100 / 150 / 300 m (paracadute a 1,2 s, CdA 3,7 m² da 47 m/s) | 4,1 / 6,2 / 7,8 / 11,6 s; aereo davanti di 0,45 / 0,89 / 1,25 / 2,18 km all'impatto. **Paracadute rotto**: 20 / 39 / 59 / 115 m | Test di sicurezza delle frenate |
| 7 | **Uscita dopo la cabrata del caso 2** (250 m/s) | Virata a 5 g di 150°: il bersaglio resta a 1–2° dalla coda negli ultimi 5 s, a 5,1–6,3 km; virata di 135° a 4 g: 4–6° dalla coda; virata di **solo 90°**: 37–46° dalla coda, **fuori dai ±35°** della torretta → laser perso | Regola d'uscita dell'IA |
| 8 | Separazione dalla baia (§1.4) | 1,5 m in 0,21 s a 6 m/s e 1 g; 0,16 s a 4 g | Integratore |
| 9 | **Ricarica HAWK** (§5.3) | 1 lanciatore: 8,5 min (riferimento 10 min); dopo «Ripple Two»: 6,5 min; batteria intera con 3 M501: ~23 min | IA della batteria |
| 10 | Gepard | 48 colpi a 1100 colpi/min = 2,6 s; 96 = 5,2 s; 640 = 35 s | Animazione e consumo |
| 11 | Stinger | BCU 45 s; dall'attivazione al tiro ≥ 6 s; autodistruzione a 17 s | IA della fanteria NATO |
| 12 | Pixel (§7.2) | Porta di baia ≥ 2 px fino a ~2,7 km; carrello fino a ~500 m | Livelli di dettaglio |

Script del calcolo: da rifare nel collaudo automatico (dossier 09 §9.4) con il modello aerodinamico vero della bomba.

---

## 9. Lacune note

- **Lanciatori sovietici**: corsa, velocità d'espulsione e ritardo d'accensione di AKU-470 e AKU-58; tempi di
  P-72 e APU-60. Nessun dato su eiettori sovietici per baie interne.
- **Tempi delle baie reali**: F-117 (testimonianze discordi), F-22 (solo «pochi secondi» e un 3 s non verificato), tempi
  del trapezio LAU-141.
- **Profili sovietici convenzionali degli anni '80**: parametri di cabrata, picchiata e lancio dei Kh-29 per Su-24M,
  MiG-27 e Su-17M4; distanze e intervalli in coppia. Il dossier `[16VA-HAWK]` lo dice apertamente per MiG-23, MiG-27,
  Su-24 e MiG-29. Fonte da cercare: Korotkov, *Rooks in Afghanistan* (Helion), manuali d'impiego tradotti.
- **Profili NATO**: parametri reali di pop-up e picchiata (F-16, F-4, Jaguar); profilo e durata d'erogazione del JP233;
  conflitto sui 0,6 s del MW-1; tempi di smascheramento degli elicotteri (FM 1-112, FM 17-50).
- **Ricarica**: tempi dei Patriot negli anni '80; tempo della ТЗМ 2T7 del Kub e numero di ТЗМ per batteria; ricarica
  del Rapier; manuale FM 44-90 dell'HAWK non letto.
- **Contraerea**: proporzione dei traccianti nei nastri; tempi di combustione e d'autodistruzione dei proiettili da 35 e
  23 mm; lunghezza della raffica della Shilka (per canna o in tutto).
- **Regole d'ingaggio**: testo dell'Annesso 2 ICAO e del manuale 9433 non riletti; regole NATO in pace lungo il confine
  e criteri reali di identificazione elettronica per gli F-15 in Europa.
- **Animazioni**: tempi di carrello, tettuccio e aerofreni di MiG-29 e Su-27; sequenza temporizzata del K-36D;
  velocità di rotazione dei lanciatori M192 e 2P25.
- **DTIC** irraggiungibile in questa sessione: i rapporti `[DTIC-F111]`, `[DTIC-F22SEP]` e `[DTIC-JAAT]` vanno letti.

---

## 10. Bibliografia

*Nota del 2026-12-04:* le sigle citate nelle correzioni «secondo il dossier 29 §1» (per esempio `MIS-R27`, `AB-KAB500L`)
sono nella bibliografia del dossier 29 (§16), non qui.

| Sigla | Fonte | URL |
|---|---|---|
| `[16VA-HAWK]` | 16va.be, «Hawk strike», parte 2 (procedura LABS del Su-7 da testimoni del Patto; modello di saturazione di un battaglione HAWK) | https://16va.be/hawk_strike_eng_part2.html |
| `[AFCENT-PAT]` | USAF AFCENT, «Deployed Patriot reload crew certifiably ready» (standard di 1 ora, 53 min) | https://www.afcent.af.mil/News/Article/218380/deployed-patriot-reload-crew-certifiably-ready |
| `[AW-R27]` | airwar.ru, R-27 (APU-470 e AKU-470) | http://www.airwar.ru/weapon/avv/r27.html |
| `[AW-R73]` | airwar.ru, R-73 (P-72, P-72D) | http://www.airwar.ru/weapon/avv/r73.html |
| `[BSE-BOMB]` | Grande enciclopedia sovietica, voce «Бомбометание» (B. A. Bakharev) | https://booksite.ru/FullText/1/001/008/128/759.htm |
| `[DEWIKI-MW1]` | Wikipedia tedesca, «MW-1» | https://de.wikipedia.org/wiki/MW-1 |
| `[DID-AVEL]` | Defense Industry Daily, «EDO's AVEL Missile Ejection System» (visto solo nei riassunti) | https://www.defenseindustrydaily.com/edos-avel-missile-ejection-system-extending-the-raptors-claws-01848/ |
| `[DTIC-F111]` | R. L. Clark, *Evaluation of F-111 Weapon Bay Aero-Acoustic and Weapon Separation Improvement Techniques*, AFFDL-TR-79-3003, 1979 (riassunto) | https://apps.dtic.mil/sti/pdfs/ADA070253.pdf |
| `[DTIC-F22SEP]` | *Computational methods for weapons bay acoustics and separation*, FZM-8679, giugno 2001 (riassunto) | https://apps.dtic.mil/sti/pdfs/ADA393201.pdf |
| `[DTIC-JAAT]` | Manuale JAAT (riassunto) | https://apps.dtic.mil/sti/pdfs/ADA393157.pdf |
| `[FAS-FM44-46]` | US Army FM 44-46, appendice K (MANPADS, toni IFF) | https://asmp.fas.org/campaigns/MANPADS/FM44-46appendK.doc |
| `[FM1]` | US Army, FM 100-2-1 *The Soviet Army: Operations and Tactics*, 1984 (cap. 12 e 11) | https://archive.org/details/fm-100-2-1-the-soviet-army-operations-and-tactics-1984 |
| `[GS-HAWKSPEC]` | GlobalSecurity, Hawk Specifications (reazione 35 s, ricarica 10 min) | https://www.globalsecurity.org/space/systems/hawk-specs.htm |
| `[ICAO-A2]` | ICAO, Annesso 2 *Rules of the Air*, appendice 2 (segnali d'intercettazione); sintesi SKYbrary | https://skybrary.aero/articles/interception-civil-aircraft |
| `[MF-A10GUN]` | MigFlug, «Nine Seconds on the Gun» (raffica dell'A-10) | https://migflug.com/jetflights/nine-seconds-on-the-gun-a-10-strafing-runs-break-the-rules/ |
| `[MF-MW1]` | MigFlug, «MW-1: The Luftwaffe Tornado's Cold War Bomblet Dispenser» | https://migflug.com/afterburner/?p=29018881 |
| `[MIL-KH58]` | Militarnyi, arsenale dei missili tattici russi (AKU-58) | https://militarnyi.com/uk/articles/arsenal-vysokotochnyh-raket-taktychnoyi-aviatsiyi-povitryano-kosmichnyh-cyl-rf/ |
| `[NMUSAF-SAM]` | National Museum of the USAF, «"Take It Down": SAM Breaks» | https://www.nationalmuseum.af.mil/Visit/Museum-Exhibits/Fact-Sheets/Display/Article/197446/ |
| `[PAT-6206326]` | Brevetto USA 6 206 326, separazione attiva delle armi dalle baie | https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6206326 |
| `[PMT-F22]` | Power & Motion, «Hydraulics efficiently operate weapon bay doors on F-22 Raptor» | https://www.powermotiontech.com/applications/aerospace/article/21883505/hydraulics-efficiently-operate-weapon-bay-doors-on-f-22-raptor |
| `[PVO-KUB]` | pvo.guns.ru, ZRK «Kub»: TTX e СПУ 2P25 | http://pvo.guns.ru/kub/kub6.htm · http://pvo.guns.ru/kub/kub22.htm |
| `[RUWP-KUB]` | Wikipedia russa, «Куб (зенитный ракетный комплекс)» | https://ru.wikipedia.org/wiki/Куб_(зенитный_ракетный_комплекс) |
| `[WH-EDC]` | Warhistory.org, «Operation El Dorado Canyon 1986, Part II» | https://warhistory.org/@msw/article/operation-el-dorado-canyon-1986-part-ii |
| `[WP-GEPARD]` | Wikipedia, «Flakpanzer Gepard» | https://en.wikipedia.org/wiki/Flakpanzer_Gepard |
| `[WP-HAWK]` | Wikipedia, «MIM-23 Hawk» | https://en.wikipedia.org/wiki/MIM-23_Hawk |
| `[WP-HELLFIRE]` | Wikipedia, «AGM-114 Hellfire» | https://en.wikipedia.org/wiki/AGM-114_Hellfire |
| `[WP-JAAT]` | Wikipedia, «Joint Air Attack Team Tactics» | https://en.wikipedia.org/wiki/Joint_Air_Attack_Team_Tactics |
| `[WP-JP233]` | Wikipedia, «JP233» | https://en.wikipedia.org/wiki/JP233 |
| `[WP-KAL]` | Wikipedia, «Korean Air Lines Flight 007» | https://en.wikipedia.org/wiki/Korean_Air_Lines_Flight_007 |
| `[WP-M163]` | Wikipedia, «M163 VADS» | https://en.wikipedia.org/wiki/M163_VADS |
| `[WP-PATRIOT]` | Wikipedia, «MIM-104 Patriot» | https://en.wikipedia.org/wiki/MIM-104_Patriot |
| `[WP-PAVETACK]` | Wikipedia, «Pave Tack» | https://en.wikipedia.org/wiki/Pave_Tack |
| `[WP-RAPIER]` | Wikipedia, «Rapier (missile)» | https://en.wikipedia.org/wiki/Rapier_(missile) |
| `[WP-ROLAND]` | Wikipedia, «Roland (missile)» | https://en.wikipedia.org/wiki/Roland_(missile) |
| `[WP-RUST]` | Wikipedia, «Mathias Rust» | https://en.wikipedia.org/wiki/Mathias_Rust |
| `[WP-SHILKA]` | Wikipedia, «ZSU-23-4 Shilka» | https://en.wikipedia.org/wiki/ZSU-23-4_Shilka |
| `[WP-STINGER]` | Wikipedia, «FIM-92 Stinger» | https://en.wikipedia.org/wiki/FIM-92_Stinger |
| `[WP-SU17]` | Military Wiki, «Sukhoi Su-17» (Afghanistan: quote e bengala automatici) | https://military-history.fandom.com/wiki/Sukhoi_Su-17 |
| `[WP-TOSS]` | Wikipedia, «Toss bombing» | https://en.wikipedia.org/wiki/Toss_bombing |
| `[WP-TOW]` | Wikipedia, «BGM-71 TOW» | https://en.wikipedia.org/wiki/BGM-71_TOW |

Fonti da leggere in seguito: A. Korotkov, *Rooks in Afghanistan*, voll. 1–2, Helion (tattica del Su-25);
https://www.helion.co.uk/military-history-books/rooks-in-afghanistan-volume-2-sukhoi-su-25s-in-the-afghanistan-war-1985-1989.php ·
US Army FM 44-90 (HAWK), FM 44-18-1 (Stinger), FM 1-112 e FM 17-50 (elicotteri d'attacco) · ICAO Doc 9433.
