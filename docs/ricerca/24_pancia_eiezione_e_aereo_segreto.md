# 24 — Pancia, scarico, atterraggio forzato, eiezione e aereo segreto

Ricerca per Prizrak (T-6S), 6/11/2026. Riassunti con parole mie. Confidenze come da README dei dossier: **[A]** alta,
**[M]** media, **[B]** bassa. *n.v.* = letto solo attraverso una sintesi di ricerca, non sul documento. **STIMA** e
**CALCOLO** sono miei e dichiarati. Le **PROPOSTE** per il gioco stanno tutte nella Parte P, separate dai fatti.
Riferimenti: masse, velocità e TSFC da `data/aerei/prizrak/aereo.toml`; carrello e masse da dossier 09 §5–§7; danni e seme
da dossier 16 §4; NLP da dossier 15 §21. Chiavi delle fonti in fondo.

## 0. Cosa ne viene fuori

1. **La strisciata in sé non uccide.** Con μ fino a 1 la decelerazione resta ≤ 1 g (≤ 1,6 g col paracadute) (CALCOLO §A3.4).
   Uccidono il **rateo di discesa** (non c'è corsa di ammortizzatore), **l'ostacolo** (fosso, albero, argine), **l'ala che
   tocca** e **il fuoco**. Il modello deve essere fatto di questi quattro, non di un μ raffinato.
2. **μ reale sul cemento è basso.** Alluminio su pista vera ≈ 0,20 [A]; lamiere composite la metà [A]. Le strisciate
   reali danno un μ apparente di 0,13–0,17 (CALCOLO): un aereo sulla pancia corre quasi quanto uno con le ruote libere.
3. **La regola occidentale è «se le condizioni non sono favorevoli, ci si eietta»** [A]. Il sedile ha reso la pancia
   un'opzione, non un obbligo. Il gioco ribalta il calcolo: **l'uomo vivo oltre confine e il rottame sono le prove**.
4. **Il K-36 è il migliore in alta velocità, non in bassa con rateo forte** [A]: il rapporto americano lo dice apertamente.
   Kvochur 1989 è il punto di taratura: 91 m, 80° in giù, ~185 km/h, vela piena a 3–6 m dal suolo [A].
5. **Lo scarico del carburante è storicamente documentato per il Su-24** [M], e l'aereo vero nasce con 15,7 t di
   scarto fra massa al decollo e massa ammessa all'atterraggio. **Plausibile sul T-6S.** Scoperta curiosa: col postbruciatore
   il Prizrak brucia 800 kg/min (CALCOLO), più di quanto scaricherebbe.
6. **I due buchi veri:** nessuna procedura di volo sovietica sulla pancia, nessuna fonte su autodistruzione di bordo sovietica.

---

## A. Atterraggio sulla pancia e forzato

### A1. Casi reali

| Caso | Fatto | Contatto | Strisciata | Danni e fuoco | Esito | Conf. |
|---|---|---|---|---|---|---|
| **B-1B, Diego Garcia, 8/5/2006** | carrello dimenticato, di notte, dopo 11 h di trasferimento | non trovato | **~2290 m** (7500 ft) sulla pista | fuoco, spento dai soccorsi; 7,9 M$ aereo, 14 025 $ pista; rimosso dopo 4 giorni; **tornato in servizio** | 4 illesi o lievi, usciti dal portello alto | [A] `[B1-DG]` `[WP-BELLY]` |
| **B-1B, Edwards, 4/10/1989** | carrello anteriore bloccato su | sui principali, ~240 km/h al calare del muso; **freni non usati** | «qualche migliaio di piedi» prima che scenda il muso; lago asciutto | danni al muso; molta polvere | illesi; 5 h di attesa, rifornimento in volo, 1810 km fino a un fondo adatto, 7 h di preavviso ai soccorsi | [M] `[UPI-B1]` |
| **F-16CG, Aviano, 2/3/2022** | carrello principale guasto | non trovato | non trovata | ventrali e pod ECM distrutti, > 6 M$; ali molto livellate | pilota illeso, missili veri a bordo | [M] `[AW-AV]` `[TP-AV]` |
| **F-16CM, Kunsan, 2/12/2019** | gamba destra collassa al contatto, 146 kt | imbarda, rimbalza | **670 m** dal primo contatto, ruotato di 150°, nell'interno del campo | distrutto, 19,4 M$ | **eiettato**, ferite lievi | [A] `[AFM-KUN]` |
| **F-16CM, Shaw, 30/6/2020** | gamba sinistra danneggiata da un'antenna, poi tentativo al cavo | ala sinistra a terra, trascinato | 229 m oltre il cavo all'eiezione | distrutto | eiezione a 129 kt suolo, +8°, 16° di rollio; **sedile guasto, pilota morto**; 6,27 s di volo del sedile | [A] `[AIB-SHAW]` |
| **F-15C, Oregon ANG, 2 maggio (anno non letto, ~2020)** | carrello non scende | «atterraggio duro» | non trovata | non trovati | non letto | [B] *n.v.* `[YH-F15]` |
| **MiG-29, Ucraina, 30/4/2024** | **campo**, a nord di Marina Roshcha | non trovato | **solco di ~500 m** nella terra | non trovati | 0 morti su 1 | [B] *n.v.* `[ASN-MIG29]` |
| **MiG-29, Rostov (data non letta)** | un generale tocca senza carrello su una base militare; forse leva scambiata con un interruttore vicino | non trovato | | indagine della procura | | [M] *n.v.* `[KOM-MIG29]` |
| **MiG-21FL, Bagdogra (India), 23/5/2008** | guasto al carrello anteriore | «alta velocità» | | **fuoco** al suolo | | [B] *n.v.* `[ASN-MIG21]` |
| **Su-24, Tukums, 10/10/1979** | gamba sinistra spezzata all'atterraggio (non pancia) | | | **in fiamme** | | [B] *n.v.* `[ASN-SU24]` |
| **F-106, Montana, 2/1970** («Cornfield Bomber») | pilota eiettato, l'aereo si posa da solo in un campo innevato | basso | non trovata | leggeri; **riparato e rimesso in servizio** | | [A] `[WP-BELLY]` |
| **Boeing 767, LOT 16, Varsavia, 1/11/2011** | carrello non scende; oltre 1 h a bruciare carburante; pista in schiuma | | non letta | **piccolo fuoco**; perdita totale, demolito 2013 | 231 illesi; evacuati in 90 s | [A] `[WP-LOT]` `[WP-BELLY]` |
| **Boeing 767, Gimli, 23/7/1983** | senza carburante; anteriore non bloccato per gravità, poi rientrato; il muso striscia | planata 220 kt, contatto non letto | non letta | piccolo fuoco al muso; **ripartì in volo dopo 2 giorni, ~25 anni di servizio** | feriti lievi, ai soli scivoli | [A] `[WP-GIMLI]` |
| **Boeing 777, BA38, 17/1/2008** | erba, ~270–330 m prima della pista | ~200 km/h | ~350–400 m stimati | carrello strappato attraverso serbatoi e radice alare; **6750 kg persi, nessun fuoco**; perdita totale | 1 grave | [A] `[WP-BA38]`, distanza [B] |
| **MD-81, SAS 751, Gottröra, 27/12/1991** | nessun motore; alberi, poi campo innevato | non letto | **110 m** | parte dell'ala destra persa agli alberi; carrello conficcato; fusoliera in 3 pezzi; nessun fuoco citato; fosso | 0 morti su 129 | [M] `[WP-SAS751]` |
| **Airbus A320, Hudson, 15/1/2009** | ammaraggio | **231 km/h, 3,8 m/s, +9,5°, γ −3,4°** | | fori nella pancia, motore staccato | 155 vivi | [A] `[WP-1549]` |
| **Trasporti in genere** (NASA) | ~12 casi in 5 anni, anni '80 | ~225 km/h | **1220–1520 m** | abrasione | | [A] `[TP2520]` |
| **PIA 8303, 2020** | tocca senza carrello, riparte; motori danneggiati dallo strisciamento, si spengono entrambi | | | | 97 morti su 99 | [M] `[WP-BELLY]` |
| **Jeju 2216, 2024** | pancia, oltre la pista contro un argine, fuoco | | | | 179 morti su 181: **l'argine, non la strisciata** | [M] `[WP-BELLY]` |

**Non trovati**, nonostante le ricerche: casi documentati di pancia di Su-24, Su-27, MiG-23, Tornado e F-4. Il caso
F-16 di Shaw riporta che gli ingegneri conoscevano due precedenti di carrello danneggiato in cui ci si era eiettati [A].

**Lettura.** Con pista e assetto buoni, l'aereo si ripara (B-1, Gimli) o si perde per l'entità dei danni (767, 777), ma
la gente si salva. Il danno varia enormemente secondo cosa c'è sotto: il pod dell'F-16, il muso del 767.

### A1.1 Procedure da manuale

**NATO e USA, sul documento:**

| Fonte | Cosa dice | Conf. |
|---|---|---|
| F-16CM (manuale, riassunto in `[AIB-SHAW]`) | La lista per carrello non sicuro o su **prima di tutto rimanda all'eiezione se le condizioni non sono favorevoli**: attrezzature del campo, limiti di aggancio, vento laterale, pista e terreno di sicurezza. Altrimenti finisce in un **aggancio al cavo all'inizio pista**. Vale solo per carrello che non scende, **non** per carrello danneggiato o pendente: lì non c'è lista | [A] |
| F-16CM, stessa fonte | Il sedile e il paracadute reggono ogni guasto di carrello fino a **200 kt al suolo**. Se la cosa va male, regola locale: eiezione controllata fra **600 e 900 m** | [A] |
| F-16C/D, T.O. 1F-16C-1, 1999 `[TO-F16]` | Volo controllato: eiettarsi ad **almeno 600 m** dal suolo; sotto, guadagnare quota se la velocità basta, e non rimandare. Volo fuori controllo: **almeno 1830 m**. Eiettarsi alla **velocità più bassa praticabile**. Vento: medio fino a 450 kt, **violento con sbattimento e lesioni fra 450 e 600**, eccessivo oltre | [A] |
| F-100D (manuale trascritto `[F100]`) | **Carrello parziale**: sganciare il carico esterno, conservare i serbatoi vuoti che attutiscono, se si può sparare le munizioni e bruciare carburante, chiudere manetta, motore, carburante e poi batteria (in quest'ordine), toccare sulla parte estesa tenendo su l'altra ala o il muso. **Pancia, solo su fondo preparato**: paracadute freno aperto appena prima del contatto, ancora in aria. **Fondo non preparato**: sconsigliato; se inevitabile, **il più carrello possibile**, con meno feriti e meno danni che a carrello su | [M] |
| Bimotori dell'esercito USA (TM 1-1510) | Se una principale non scende, **rientrare anche l'altra e atterrare sulla pancia**; se non rientra, atterrare sulla gamba bloccata con l'altra ala alta | [M] *n.v.* `[TM-1510]` |
| US Navy, T-45C | L'**ammaraggio solo se l'eiezione è fallita**: ultima scelta | [M] *n.v.* `[T45]` |
| Marina, F-14 e simili | Atterraggio arrestato al cavo per una gamba su o pendente | [M] *n.v.* `[NSC]` |

**Sovietiche: nulla di diretto.** Non ho trovato RLE (РЛЭ) né istruzioni al pilota con queste voci, né per caccia né per
bombardieri. Solo: emergenze del carrello con sistema pneumatico di riserva (§A5). **È il buco più grosso della parte A.**

### A1.2 Schiuma in pista

- La FAA pubblicò nel 1966 una circolare (AC 150/5200-4) secondo cui la schiuma può dare un certo margine, **senza essere una
  garanzia contro il fuoco**; **ritirata nel 1987** [M] *n.v.* `[AVG]`. Boeing oggi non ha procedure raccomandate e rinvia
  all'ICAO [M] *n.v.* `[BOE-FOAM]`.
- Motivi citati del ritiro: la schiuma abbassa l'attrito e allunga la corsa [B] (commento, non studio) `[AVG]`.
- Usata ancora a Varsavia nel 2011 [A]. **Niente su uso sovietico.** Nel 1986 è dunque pratica ancora in vigore in Occidente.
- **Studio serio di efficacia: non trovato.**

### A2. Finestra di sopravvivenza: i fatti

**Limiti del corpo** (solo quelli che ho letto):

| Asse o caso | Valore | Conf. |
|---|---|---|
| Lungo la spina, impulsi brevi | **15–20 g** considerati ammessi; 12–20 g tipici di un sedile; rischio di frattura che sale oltre 25 g o oltre 300 g/s | [M] `[AOT]`, [M] `[FAS]` |
| Modello di risposta dinamica DRz | **DRz 18 ≈ 5% di lesione alla colonna** nei piloti USAF | [A] `[FCT]` |
| Sedile: piccola o grande statura | 18–20 g o 14–16 g, stesso sedile | [M] `[FAS]` |
| Avanti e indietro, lato (curve di Eiband) | **Non letti**: il volume della guida di sopravvivenza (ADA218435) non si è scaricato | buco |

**Contatto: velocità verticale.** Dossier 09 §6.2 dà al carrello 3 m/s ammessi e 4,5 m/s di rottura (STIMA). Sulla pancia non
c'è corsa. CALCOLO con a = v²/(2d) + 1 g, dove d è la corsa di schiacciamento del fondo (STIMA 0,3 m, baie e pannelli):

| Vz (m/s) | 2 | 3 | 4 | 5 | 6 | 8 | 10 | 15 |
|---|---|---|---|---|---|---|---|---|
| g, d = 0,5 m (fusoliera che cede molto) | 1,4 | 1,9 | 2,6 | 3,5 | 4,7 | 7,5 | 11 | 24 |
| g, d = 0,3 m | 1,7 | 2,5 | 3,7 | 5,2 | 7,1 | 12 | 18 | 39 |
| g, d = 0,15 m (cemento, struttura rigida) | 2,4 | 4,1 | 6,4 | 9,5 | 13 | 23 | 35 | 78 |

**Punti di rottura.** I dati dell'aereo sono solo quelli del gioco: +7 g limite, rottura a 1,5 volte. Non ho trovato carichi
ultimi di fondo fusoliera per caccia. **La pancia è 2–4 g verticali con Vz bassa**: il rischio è locale (baie, pannelli,
serbatoi), non globale. Riferimento civile: BA38 scese abbastanza forte da strappare la gamba, che bucò il serbatoio centrale
[A], eppure non scoppiò nessun incendio.

**Ribaltamento, scivolata, fuoco.** Da che cosa dipendono, secondo le fonti:

- **Ala che tocca.** A Shaw l'ala sinistra a terra porta via l'aereo; a Kunsan il cedimento di una gamba fa imbardare
  e uscire di pista in pochi secondi [A]. Il manuale F-16 avverte del giro di terra. [A] `[AIB-SHAW]`
- **Oggetti sul fondo.** Il pod dell'F-16 poteva far ribaltare l'aereo, secondo un ex pilota [B]; l'ala livellata fece la
  differenza `[TP-AV]`.
- **Muso che ara.** La guida dell'esercito USA fa del «solco» col muso il modo di decelerazione critico su terra: terra che
  entra nel muso, forze longitudinali molto alte `[ACSDG3]` [A] come descrizione, numeri per elicotteri e leggeri.
- **Fuoco.** Lo dicono tre fatti, non una statistica. **Innesco per attrito** (tabella `[ACSDG3]`, NASA, sotto). **Perdita.**
  Serbatoio rotto, BA38 6750 kg [A]. **Fuoco o no**: sulle 19 righe della tabella, fuoco grave in 2 (Jeju contro l'argine, Su-24
  di Tukums con la gamba spezzata), medio o da spegnere in 2 (B-1, MiG-21FL), piccolo in 2 (LOT, Gimli), niente o non citato
  negli altri. **Non è una probabilità**: il campione è scelto da me e distorto. **Nessuna frequenza di fuoco per pancia di
  caccia trovata.**

**Ignizione da sfregamento** (condizioni minime di accensione dei frammenti metallici, tabella 8 di `[ACSDG3]`) [A]:

| Metallo | Pressione di contatto | Velocità di strisciamento |
|---|---|---|
| Titanio | 21–23 psi (0,15 MPa) | sotto 1,6 km/h |
| Magnesio | 37 psi | 16–32 km/h |
| Acciaio inossidabile | 50 psi | 32 km/h |
| Acciaio al cromo-molibdeno | OCR illeggibile, da rileggere | |
| Alluminio | **nessuna accensione** fino a 1455 psi e 64 km/h | |

**La guida dice che l'alluminio è il meno pericoloso per il fuoco, ma si consuma in fretta e scopre ciò che sta sopra**,
e i compositi vanno studiati per i punti caldi [A]. Per il Prizrak: titanio e acciaio verso i motori, ferrite nel rivestimento.

**L'attenzione ai motori.** Il F-100D chiude manetta e carburante prima del contatto `[F100]` [M]; il PIA 8303 mostra che un
contatto coi motori toglie anche il riattacco [M]. Con prese sotto i bordi d'attacco e carrello retratto il Prizrak porta
**le labbra delle prese vicine al suolo** (STIMA dalla scheda §7.8, dossier 01): probabile ingestione.

### A3. Suolo

#### A3.1 Coefficienti misurati

| Superficie e materiale | μ | Conf. e note |
|---|---|---|
| **Alluminio su calcestruzzo vero** (Langley AFB, pannelli irrigiditi, 2 psi, fino a 72 km/h) | **~0,20** | [A] `[TP2520]` |
| Composito grafite-epossidica, stessa prova | **0,10–0,15**; consumo 2–5 volte l'alluminio | [A] `[TP2520]` |
| Pattino d'acciaio su lago asciutto duro (X-15, in volo vero) | **0,30**; cermet 0,36; Inconel 0,33 | [A] `[TND3331]` |
| Cermet su fondo soffice; Inconel su fondo umido | **0,46**; **0,25** | [A] `[TND3331]` |
| Pattino piatto su lago, con chiglia da 1,3 cm | 0,36 → **0,53** (una sporgenza che incide aumenta μ del 47%) | [A] `[TM81347]` |
| Rimorchio di un relitto (esempio di calcolo, non misura) | 0,7 | illustrativo `[ACSDG3]` |
| Pneumatici: frenata e rotolamento | dossier 09 §6.2, non validi qui | [M] |

**Non trovati**: TN D-999 (metallo su cemento e asfalto) non scaricato; **nessun valore misurato per asfalto, erba, campo
arato, fango, neve, ghiaccio** con strisciata di metallo. Le righe seguenti sono **STIME** ancorate ai fatti sopra.

#### A3.2 μ apparente dai casi (CALCOLO, μ_app = v²/2gS, senza portanza né resistenza)

| Caso | v | S | μ_app | Nota |
|---|---|---|---|---|
| Trasporti NASA | 225 km/h | 1370 m | 0,15 | contro 0,20 misurato: il resto lo fanno la portanza residua e l'attrito variabile |
| B-1B Diego Garcia | 280–315 km/h (STIMA, velocità non letta) | 2290 m | 0,13–0,17 | stessa spiegazione |
| MiG-29 2024, campo | 220–250 km/h (STIMA) | 500 m | **0,38–0,49** | [B] sulla distanza |
| BA38, erba | ~185 km/h (STIMA) | 370 m (stima) | 0,36 | carrello che si sfascia |
| Gottröra, campo innevato | 190 km/h (STIMA) | 110 m | **~1,3** | **non è attrito**: carrello conficcato, fosso, rottura |

#### A3.3 Tabella di lavoro (STIMA se non detto)

| Superficie | μ pancia | Nota |
|---|---|---|
| Calcestruzzo asciutto | **0,22** (0,15–0,30) | ancorato a TP-2520 [A], il rivestimento ferritico è ignoto |
| Asfalto asciutto | 0,25 | d'estate più molle |
| Calcestruzzo o asfalto bagnati | 0,15 | |
| Pista schiumata | 0,12 | direzione: solo comando di direzione se c'è ancora aria |
| Lago asciutto, terra battuta dura | **0,30** [A] | X-15 |
| Prato duro | 0,35 | |
| Terra umida, prato molle | 0,45 [A] come ordine di grandezza | |
| Campo arato, terra molle | **0,55** + aratura (0,2–0,5 se il muso entra) | MiG-29 ucraino, 0,4–0,5 [B] |
| Fango | 0,45 + aratura forte; ribaltamento in avanti possibile | nessuna misura |
| Neve soffice su terreno | 0,15–0,25 | nessuna misura; il pericolo sono fossi e muretti sotto |
| Ghiaccio liscio | 0,05 | con direzione nulla |
| Bosco | **non è un μ**: tronchi, §P2 | Gottröra: parte di ala persa, ma 129 vivi |
| Acqua | non è un μ: §A3.5 | |

#### A3.4 Distanze d'arresto del Prizrak (CALCOLO)

Con la resistenza e la portanza residua, passo 1/60 s: N = mg − L, L = qS·0,35, D = qS·0,25 (assunte, STIMA), paracadute
2 × 25 m² con CD 0,7 aperto solo sotto 324 km/h. Velocità di contatto da CL 0,85 (dossier 09): 17 t 259 km/h, 18 t 266, 20 t
281, 22 t 294, 26,1 t 321. **Energia cinetica ∝ m²** (v² ∝ m): 26,1 t 104 MJ, 20 t 61 MJ, 17 t 44 MJ.

| μ | 18 t, 280 km/h | col paracadute | 25 t, 320 km/h | Arresto (s), 18 t | g max |
|---|---|---|---|---|---|
| 0,05 | 1990 m | 910 m | 2690 m | 76 | 0,35 |
| 0,10 | 1470 | 730 | 1970 | 49 | 0,38 |
| 0,20 | **1020** | **560** | 1360 | 30 | 0,43 |
| 0,30 | 800 | 470 | 1050 | 22 | 0,49 |
| 0,45 | 610 | 380 | 800 | 16 | 0,57 |
| 0,70 | 440 | 300 | 570 | 11 | 0,71 |
| 1,00 | 330 | 240 | 430 | 8 | 1,0 |

Controllo: 1020 m a 0,20 e 280 km/h è coerente con i trasporti NASA (1370 m a 225 km/h, con più portanza e meno resistenza).

#### A3.5 Quando conviene quale, e acqua

- **Pista > lago o terra battuta > prato duro > autostrada** in ordine di sicurezza, se libere. Nessuna fonte li mette in fila
  per caccia: è ragionamento su μ e ostacoli.
- **Campo arato, fango, bosco, acqua: in condizioni reali ci si eietta.** Le fonti militari sono concordi sull'acqua [M] e
  il manuale F-16 rimanda all'eiezione quando le condizioni non sono favorevoli [A].
- **Conflitto da segnalare**: il F-100D dice su fondo non preparato il più carrello possibile [M], mentre a Gottröra le gambe
  si sono conficcate e il corpo si è rotto [M]. PROPOSTA in §P1: su fondo duro carrello fuori, su fondo molle pancia.
- **Acqua.** Modello dinamico NACA del F7U-3 (caccia a ala a freccia, anni '50, acqua calma): atterrare **alla velocità più
  bassa e all'assetto più alto** controllabili; l'aereo abbassa il muso, salta un poco e poi saltella; poppa e portelli
  danneggiati; **~3,5 g** longitudinali (OCR incerto), **~7 g** normali; corsa **~150 m** [M] `[NACA-F7U]`. Per i grandi:
  4–5 g con buon assetto, 12 g con muso basso e danni [M] `[NACA-DITCH]`. Hudson: 3,8 m/s, +9,5° e gli occupanti vivi [A], ma
  con un fondo chiuso, e un caccia con prese sotto l'ala ingoia acqua (ragionamento). **Nessun caso ben documentato di caccia
  con pilota salvo letto.**

#### A3.6 Autostrade

**Tratti di sosta già nel dossier 15 §21.** Aggiunte:
- BRD: nessun NLP nella slice di Fulda [M]; il più vicino è su A61, A44, A7 nord (dossier 15). Rettilinei 1500–3500 m, larghi
  23–30 m, spartitraffico pavimentato. Attivazione in ~24 h [A].
- **RDT**: tratti chiamati *Autobahn-Abschnitt* (ABA). Identificati: **A9 presso Zöllschen** (n. NVA 2029, forse mai
  usato), **A24 presso Netzeband** (usato da aerei ed elicotteri NVA e sovietici in un'esercitazione dell'aprile 1982),
  **Dresda-Weixdorf** (n. 2034), un tratto sulla Berlino–Rostock [M] *n.v.* `[MAF-ABA]` `[BT-1044]`. **Nessuna lista completa
  né lunghezze trovate; non so se ce ne sia uno nel riquadro della slice.**
- **Autostrada normale (STIMA)**: carreggiata con corsie e banchina di ~11 m, guardrail in mezzo. Il Prizrak ha **14 m di
  apertura**, carreggiata 4,3 m stile Su-27: le ruote ci stanno, le ali no. Traffico, cavalcavia ogni pochi km, segnali, di
  notte al buio (dossier 15 §17.8). Pancia: lo strisciamento è su asfalto, ma **l'ala incontra il guardrail**. È un'opzione
  estrema, non buona.

#### A3.7 Cosa si vedrebbe (per la grafica)

| Fenomeno | Dove | Cosa | Base |
|---|---|---|---|
| Polvere | lago, terra | nube che si alza dietro per centinaia di metri, visibile da lontano | «notevole» a Edwards [M] |
| Solco | terra | una traccia di 500 m [B]; striscia scura di terra rivoltata, zolle ai lati | MiG-29 2024 |
| Scintille | cemento, asfalto | **poche dall'alluminio, molte da acciaio e titanio** | `[ACSDG3]` [A] sulla fisica; colore e densità miei |
| Vernice e metallo | pista | righe grigie e nere; pista danneggiata in modo lieve | 14 025 $ al B-1 [A] |
| Fuoco e fumo | sotto l'aereo | fumo chiaro dall'attrito (STIMA); nero se è carburante | B-1, dossier 16 §4.6 |
| Pezzi | dietro | pannelli, ventrali, pod | Aviano [M] |
| Schiuma | pista | tappeto bianco | LOT [A] |
| Neve e fango | | getto ai lati, solco che si richiude poco | nessuna fonte |
| Acqua | | muro bianco, poi saltelli, poi affonda | NACA [M] per il moto |

### A4. Scarico del carburante

| Aereo | Fatto | Conf. |
|---|---|---|
| **Su-24** | Fra decollo massimo (39,7 t) e massa d'atterraggio ammessa (24 t) c'era uno scarto così grande che si aggiunse uno scarico rapido: prima un tubo lungo oltre un metro dalla coda, poi **due bocchettoni con ugelli conici**, indipendenti da assetto e fattore di carico | [M] `[AW-SU24]` |
| **Su-27** | Nel video del 14/3/2023 un Su-27 getta carburante su un MQ-9 sul Mar Nero. Il tipo può scaricare (progetto d'origine non confermato) | [A] sul fatto `[EUC]` |
| F-15C | 390 lb/min dall'ala destra, 260 dall'ala sinistra e dal serbatoio 1 (da manuale di simulatore): CALCOLO **~410 kg/min**; asimmetria laterale di 130 lb/min | [B] `[DCS-F15]` |
| F-111 | Scarico e accensione (spettacolo, non procedura) | [A] `[WP-DUMP]` |
| F-14, F-4 | Avevano lo scarico | [B] `[MFL]` |
| F-16, F-35, 737, A320 | Non ne hanno | [M] |
| A340-300 | 53 t in 11 min: 4,8 t/min | [M] `[WP-DUMP]` |
| Boeing 747 | 1–2 t/min, a detta di piloti | [B] |
| Civili | Il sistema deve portare da decollo a massa d'atterraggio in ≤ 15 min; regola empirica 1% del decollo al minuto; il ritmo **cala man mano perché il carburante scende per gravità** | [M] |

- **Regole**: FAA, minimo 610 m e 8 km dagli altri traffici; pratica 1800 m sopra il suolo [M] `[WP-DUMP]`. KC-10 sul Palatinato,
  2018: 43 t a 5000 m [M]. **Sotto** resta liquido e arriva al suolo: Delta 89, 2020, 57–76 mila litri, 56 feriti a terra [A].
- **Sovietiche: nessuna regola trovata.**
- **Alternative**: bruciarlo (LOT 1 h [A]; B-1 5 h [M]) o atterrare sovrappeso con ispezione [M]. Dati del Prizrak, CALCOLO da `aereo.toml`:

| Modo | Ritmo | 6 t in |
|---|---|---|
| Crociera 100 m, M 0,69 (5,3 kg/km) | 75 kg/min | 80 min |
| Massimale secco, suolo (15 200 kgf × 0,75) | 190 kg/min | 32 min |
| **Postbruciatore pieno** (25 000 kgf × 1,92) | **800 kg/min** | **7,5 min** |
| Scarico, ipotesi 400 / 600 / 900 kg/min | | 15 / 10 / 6,7 min |

  Il postbruciatore non è una procedura reale nota (è fumo termico, luce, velocità sopra il limite), ma il numero spiega
  perché in gioco il pilota lo proverà. A secco serve mezz'ora.
- **Perché importa al contatto**: energia ∝ m², distanza ∝ m (A3.4); meno carburante nei serbatoi sopra le baie (T2, 2400 kg) e
  in ala (1800 kg) vuol dire meno fuoco. Fra 26,1 e 18 t: −52% di energia, −31% di strisciata (CALCOLO).
- **Si vede?** Sì: nube bianca dal tubo [A] (MQ-9 e foto); di notte no. Passato il getto si disperde. Nell'infrarosso è freddo
  (ragionamento). La chiarezza dipende da umidità e luce: nessun dato letto.
- **Plausibile sul T-6S?** **Molto**: stesso costruttore e stessa epoca del Su-24, con scarto di massa analogo. Stessa
  soluzione con ugelli nella prolunga di coda.

### A5. Carrello

| Tipo | Emergenza | Conf. |
|---|---|---|
| Su-24 | Idraulica; alla rottura, **riserva pneumatica**: scende **prima l'anteriore** | [M] `[AW-SU24]` |
| Su-27 | Riserva pneumatica ad azoto; leva apposita sul cruscotto | [M] `[AW-SU27]` |
| MiG-29 | Idraulica; aria compressa, con **possibile uscita indipendente della sola anteriore** | [M] `[AW-MIG29]` |
| Su-25 | Emergenza affidata all'altro impianto idraulico (nessuna pneumatica citata) | [M] `[AW-SU25]` |
| 767 di Gimli | Per gravità: anteriore **non si blocca**, rientra al contatto | [A] |
| F-100D | Maniglia: **fra 230 e 180 kt** (426–333 km/h). **Sopra, l'aria tiene chiusi i portelli**; sotto, le gambe possono non bloccarsi. Non applicare g; imbardare se dopo 15 s manca la spia; dopo questa manovra l'anteriore non rientra | [M] `[F100]` |
| F-16 (procedura trascritta su forum) | Scuotere con g alterni da −1 a +3 | [B] `[SAAF]` |

**Velocità limite dei sovietici: trovate per il MiG-21** (*corretto secondo il dossier 25 «Correzioni da fare altrove» e §B1, §B4, §B6, 2026-12-04*): MiG-21UM/US, rientro **≤ 600 km/h** (7–8 s fino a
550 km/h), estrazione e volo estratto **≤ 700 km/h**, per la resistenza di portelli e flap [A]; estrazione d'emergenza col
rubinetto **≤ 500 km/h** [A]. MiG-29: col carrello che non si chiude 407 km/h [M]; rientro normale impossibile finché non si è
a terra dopo un'emergenza [M] `[ED-M29]`. Per gli altri tipi restano non trovate (un forum di simulatore dice ~350 km/h per il
MiG-29 [B]). Paracadute del Su-27,
sgancio massimo 300 km/h [M], come assunto dal dossier 09.

**Cosa fa una gamba che non blocca.** F-16 Kunsan, gamba destra, downlock rotto: al primo appoggio cede a 146 kt, l'aereo imbarda,
il muso si stacca, esce di pista; la gamba **rientra da sola appena scaricata** (riestesa quando il pilota tira su) [A]. Shaw: gamba
pendente, dopo il primo appoggio l'ala cade quando manca l'appoggio [A]. B-1 1989: il muso fermo sale sui principali, freni non usati
per non far scendere il muso in velocità [M]. Regola civile e militare: se ce n'è una sola, rientrare tutte [M]; «meglio pancia che
configurazione sbagliata», ex pilota F-15 [B] `[YH-F15]`.

---

## B. Eiezione

### B1. Sedili sovietici del 1986

**Date.** Su-24 dal 1975 col K-36D; **dall'11° aereo della 9ª serie col K-36DM** di classe zero-zero [M] `[AW-SU24]`. MiG-29 e Su-27 con
K-36DM [M] `[AW-MIG29]` `[AW-SU27]`. Su-25 col K-36L leggero fino a 1000 km/h, senza limitatori delle braccia, deflettore e tiro delle
gambe [M]. Dossier 09 dà al Prizrak K-36DM, 123 kg con NAZ.

**Inviluppo.** Le norme del K-36D sul Su-24 garantiscono l'eiezione **a tutte le quote e sopra 70 km/h** [M] `[AW-SU24]`: **il K-36D non
era ufficialmente zero-zero**, e un caso involontario da fermo (63° BAP, 11/11/1975) andò bene [M]. **Il dossier 17 §animazioni lo
chiama zero-zero: per il K-36DM è giusto, per il K-36D no.**

| Voce | Dichiarato | Dimostrato (programma USA 1993–94) | Conf. |
|---|---|---|---|
| Velocità | 0–1400 km/h (755 KEAS, q ≈ 92 kPa) | fino a **729 KEAS (1350 km/h)** su slitta | [A] `[FCT]` |
| Mach | fino a 3,0 («advertised») | **M 2,5 a 17 000 m** da un MiG-25 | [A] |
| Quota | fino a 24 400 m (80 000 ft) | 17 000 m | [A] |
| Zero-zero | sì, per il DM | **non nel programma USA** (bassa velocità rinviata); prova polacca a terra del 2018 riuscita | [A] rinvio; [M] `[AOT]` |
| Risultato | | 11 eiezioni su 11. A 729 KEAS le accelerazioni sono come ACES II e NACES a **~450 KEAS**. Solo un test sopra DRz 18 in catapulta | [A] |

**Sequenza.** Tre fonti, non una circolare (il rapporto USA ha lo schema solo in figura; **il manuale Zvezda 3АБ-9200-00РЭ
non è disponibile**). Unione mia, con confidenze:

| t | Evento | Dati | Conf. |
|---|---|---|---|
| 0 | Tirate entrambe le maniglie | | [A] |
| 0–~0,2 s | Pretensionamento di spalle e bacino, tiro e fissaggio delle gambe, palette delle braccia, visiera giù; **tettuccio espulso** | la somma di 0,2 s è da un articolo | [A] le funzioni `[FCT]`; [B] tempo `[TI]` |
| 0–0,2 s dalla partenza | **1° stadio**: ~27 kN (stima degli autori), 1,045 m di guide, uscita ≥ 13,6 m/s (manuale), ~18 m/s calcolato; ~13 g | [M] `[AOT]` |
| a 0,35–0,6 m di guida | **Aste telescopiche** con i piccoli paracadute (15° sull'asse, 2 × 0,06 m², CD 1,4); deflettore sopra 430 KEAS (e di default) | [A] `[FCT]`; aree [M] `[AOT]` |
| 0,2–0,6 s | **2° stadio** (razzo): ≥ 33 kN per 0,4 s (manuale; misure polacche discordi); 30 m/s totali; ~17 g sull'asse, 5–6 g frontali | [M] `[AOT]` |
| Da uscita guide | **Timer della vela** (tabella sotto) | [A] `[FCT]` |
| Poi | Vela sparata col poggiatesta, 28 fili, con fessure; tagliati gli attacchi, sedile si stacca | [A] |
| ~2,5–3,5 s (bassa velocità) | Vela piena: **più lenta dell'ACES II** (1,8 s) | [A] il confronto; tempi da Kvochur |
| Fine | Kit attaccato; discesa **5,5 m/s dichiarata, film mostrano di più** | [A] `[FCT]` |

**Timer della vela sotto 1500 m**, da separazione dalle guide [A] `[FCT]`:

| KEAS (km/h) | ≤ 367 (680) | 400 (741) | 500 (926) | 600 (1111) | 690 (1278) |
|---|---|---|---|---|---|
| Ritardo | 0,65 s | 1,0 s | 1,8 s | 2,2 s | 2,5 s |

Fra 1500 m e una **quota impostata prima del decollo** (1500–5900 m, sopra le montagne della zona): 4 s fissi. Sopra: si cade
col sedile e le astine fino a quella quota. **In Germania centrale è un dettaglio d'uso reale.** Sopra quella quota il sedile cade a
~60–80 m/s (CALCOLO).

**Dati fisici del sedile** [M] `[AOT]`, tabella polacca su manuale del 1985: pilota 78 kg, sedile 125 kg, cariche 8 e 3,7 kg, poggiatesta
18,5 kg, contenitore 9 kg; schienale 0,69 m²; I ≈ 34, 39, 14 kg·m². Quota raggiunta in 0-0: **50–60 m**, da 0 a 200 m/s; da 200 m/s
percorre **350 m** avanti. In rollio di 90° a 100 m, 200 m/s: **95 m** di deviazione. Passa a **2,8 m dalla deriva** a 0,3 s. Tutto
simulato, validato su film di una prova a terra MiG-29 del 2018.

**Casi.**

- **Parigi, 8/6/1989, MiG-29** (Kvochur). Avaria di motore a bassissima velocità (uccello secondo fonti non ufficiali [B] e
  popolari). **91 m, 80° in giù, ~100 kt (185 km/h), vela aperta a 3–6 m**; contusioni sulla schiena e all'addome, taglio sulla palpebra
  [A] `[FCT]`. «2,5 s prima dell'impatto», ricorrente [M] `[SM]` *n.v.*. Soccorsi in 55 s, atterrato a ~30 m dal rottame [B] *n.v.*
- **Parigi, 12/6/1999, Su-30MKI.** Coda a terra, motore sinistro danneggiato, eiezione a **~50 m** di due persone in sequenza
  automatica su traiettorie divergenti; illesi [M] `[TI]` *n.v.*.
- **Sopravvivenza K-36.** **Nessuna statistica ufficiale.** Severin: 97% dei salvati torna a volare (è sul ritorno al volo, non sulla
  sopravvivenza) [B] `[TI]`. Oltre 12 000 prodotti [B]; usati 200–500 volte, stime [B] `[POLOT]` *n.v.*. Yak-38 con sedile automatico:
  20 su 20 [B] `[WP-K36]`. Fedotov, MiG-29 (data non letta): eiezione 3 s prima dell'impatto, lesione alla colonna, mesi a letto [M] `[AW-MIG29]`.
  Fairford 1993 e Sknyliv 2002: da bassa quota, vivi [M].

**Confronto occidentale.**

| Voce | K-36DM | ACES II (USAF, dal 1976) | Martin-Baker Mk-7 (USN) |
|---|---|---|---|
| Velocità di progetto | 1400 km/h | 1110 km/h (600 KEAS); nessun successo oltre 600, pochi oltre 500 | statistiche simili [A] |
| Sbattimento | deflettore, palette, tiro gambe, casco forato | nessun deflettore | |
| Modi | timer da velocità | 3 modi, sequenziatore: Modo 1 sotto 250 kt e bassa quota | |
| Vela piena a bassa velocità | **più lento** | **1,8 s** (Modo 1), 2,8 s (Modo 2) [A] | |
| Catapulta | ~13–17 g [M] | ~12 g [M] `[AC-TECH]`; AIB: 9–14 g [A] | |
| Massa | ~125 kg | ~58 kg + razzo [M] | |
| Limite noto | **forte rateo di discesa non provato**: gli americani temono che il razzo non basti; carichi alti su testa e collo all'apertura; gambe in torsione | oltre 425 KEAS infortuni in rapida salita, anche gravi | |

Tutto da `[FCT]` salvo dove detto. Prove americane a bassa velocità e assetto avverso a Holloman nel 1996 **non lette**.

### B2. Variabili e regole

**Le regole note** [A]: F-16, 600 m in volo controllato, 1830 m fuori controllo, velocità minima possibile. Sedile ACES II con i dati del
costruttore [A] `[MDC]`:

| Aereo | kt | m richiesti, ACES II | m, specifica MIL-S-9479B | CALCOLO mio per K-36DM |
|---|---|---|---|---|
| 0°, 60° rollio | 120 | 0 | 0 | 0 |
| 0°, 180° | 150 | 46 | 61 | 49 |
| 0°, 0°, **51 m/s di discesa** (10 000 ft/min) | 150 | 35 | 91 | **48** |
| −60°, 0° | 200 | 102 | 152 | 118 |
| −30°, 0° | 450 | 148–151 (487 o 497 ft, secondo l'OCR e la copia web) | 152 | 175 |
| −60°, 60° | 200 | 110 | 168 | 123 |
| −45°, 180° | 250 | 142 | da rileggere | 136 |

**Colonna K-36DM**: integrazione mia a 240 Hz, massa 203 kg, ~55 m² di vela, spinte §B1, tempo di riempimento **1,6 s tarato su Kvochur**
(totale ~2,45 s dalla partenza, 87 m in quelle condizioni: 3–4 m di margine contro i 3–6 reali). **STIMA [B].** L'accordo con ACES II
in forma e ordine di grandezza è la prova che il metodo basta per il gioco. Non è un dato del sedile.

**Velocità di discesa, K-36DM, 280 km/h, assetto livellato (CALCOLO):** 10 m/s → 0 m; 20 → 8 m; 30 → 21 m; 50 → 48 m. A 600 km/h,
−60°, 150 m/s → 167 m. A 1000 km/h, −30°, 145 m/s → 229 m. **Perdita di quota, regola pratica: 2,5 s × velocità di discesa, meno
~50 m di spinta se il sedile punta in su.**

**Lesioni** [M] salvo dove detto:

| Fenomeno | Frequenza | Fonte |
|---|---|---|
| **Sopravvivenza** RAF, 232 casi: totale 89,2%; **in inviluppo 95,7%; fuori 23,8%** | | [A] `[LEWIS]` *n.v.* sull'abstract |
| Fratture spinali | **29,4%** (RAF); **34%** (Germania, 1974–2014, 52% con qualche lesione); **42%** (Francia); letteratura 18–35%, radiografiche 30–50% | `[LEWIS]` `[FTR]` `[FAS]` |
| Sede | toraco-lombare | `[IJAM]` |
| Sbattimento | a velocità più alte; soglia da F-16: 450–600 kt; statistiche USA, oltre 425 KEAS | `[LEWIS]` `[TO-F16]` `[FCT]` |
| Atterraggio | ~90% delle lesioni non mortali; caviglia e piede ~5% delle discese | [M] `[FAS]` |
| Morti in quota sufficiente | oltre 1/3 dei morti aveva quota sufficiente: decisione tardiva | [M] `[FAS]` |
| Guasti del sedile | Esistono: Shaw 2020, stessa famiglia 2014 | [A] `[AIB-SHAW]` |

**Nulla di analogo per il solo K-36.**

### B3. Discesa e dopo

- **Velocità di discesa**: 5,5 m/s dichiarati, di più nei film [A]; dossier 17 dà 5–7 m/s. Atterraggio come saltare da ~1,8 m a 6 m/s (CALCOLO).
- **Tempi e deriva (CALCOLO, 6 m/s):** da 500 m 83 s; 1000 m 167 s; 3000 m 500 s. Con vento 5 / 10 m/s: 420 / 830 m da 500 m; 830 / 1670 m da
  1000 m; 2,5 / 5 km da 3000 m (trascurando l'aumento del vento con la quota).
- **Quanto lontano dal rottame**: Zelko, F-117, a ~1 km [M] `[WP-F117]`. Kvochur a 30 m [B].
- **Notte.** Il rischio è non vedere il suolo; niente statistica. **Bosco.** 66 eiezioni canadesi sugli alberi: il kit lasciato penzolare non
  peggiora, anzi; lacerazioni, fratture, impalamento, rimanere appesi [M] *n.v.* `[DRDC]`. **Acqua**: zattera MLAS-1, si gonfia in 1–3 min a CO₂ [M].
- **Dotazione** (descritta per il KM-1M, versione NAZ-7; K-36 riceve la stessa famiglia [B]): **3 giorni**; razioni 3900 kcal, fornello a
  combustibile solido, torcia, pesca, sega a filo, coltello, cartucce di pistola, bussola, fiammiferi antivento, cassetta medica, specchio,
  fischietto, razzo PSND-30, **radio R-855** con batteria. Varianti: marina con zattera, nordica con racchette, deserto con acqua [M] `[EDU]`.
- **ACES II**: ricetrasmettitore URT-33 parte da solo se selezionato [A] `[MDC]`. **Sul R-855 non so se parta da solo e non ne ho la frequenza.**

### B4. Dopo: pilota, aereo, apparati

**Casi di sovietici oltre confine.**

| Caso | Fatti | Conf. |
|---|---|---|
| **Rutskoi, Su-25, 4/8/1988** | abbattuto da F-16 pachistano ~10 km dentro il Pakistan; eiettato; preso, restituito dopo ~2 settimane. Relitto riferito consegnato agli USA | [M] la cattura *n.v.* `[WP-RUT]`; [B] il relitto |
| **Belenko, MiG-25P, 6/9/1976** | vivo e volontario: **asilo USA in 2 giorni, via in 3**. Aereo smontato (~40 casse, via il 15/11, circa 70 giorni), 20 pezzi mancanti, manuale portato con sé. IFF compromesso | [A] `[WP-BEL]`; IFF [M] dossier 13 |
| **Kapustin e Yanov, Yak-28P, 6/4/1966, Berlino Ovest** | caduti in un lago nel settore britannico. Cordone britannico, sovietici fermati alle armi; **~1 settimana**; radar e 2 motori in Gran Bretagna e ritorno; consegnato il 13/4 | [M] i fatti, [B] i dettagli (un solo blog) `[DEC]` `[STOSS]` `[SPY]` |
| **Skuridin, MiG-23M, 4/7/1989** | **vedi sotto** | [A] `[WP-23]` |
| **Peshkov e Murakhtin, Su-24, 24/11/2015** | fuori dalla finestra: pilota **ucciso da terra durante la discesa**; navigatore salvato dopo ~12 h con perdita di un Mi-8 | [M] `[WP-24]` *n.v.* |

**L'aereo senza pilota: MiG-23M.** Da Bagicz, guasto al postbruciatore in decollo. Eiezione a ~150 m in discesa. Il motore continua a girare, l'aereo resta
in volo col pilota automatico e sale (fino a ~12 km secondo una fonte [B]). **Attraversa Polonia, RDT, RFT, Paesi Bassi, Belgio: ~900 km, > 1 h.** Due F-15 di Soesterberg lo seguono, vedono la cabina
vuota, hanno l'ordine di abbatterlo; al finire del carburante vira da solo, cade su una casa a **Bellegem** (5–10 km dalla Francia), un morto. Protesta
belga per l'avviso mancato e la lentezza nel dire se avesse armi nucleari. **685 000 $** pagati dall'URSS [A] `[WP-23]`. **Precisazione**: spesso si legge
Kooigem; le fonti lette dicono Bellegem, vicino Kortrijk. **Che ne fu del relitto: non trovato.**

Altri: F-106 si posa da solo (1970) [A]. X-2 senza pilota dopo perdite di controllo (1956), rotto, «danni superficiali» [M]. **Il risultato non è prevedibile: dipende da trim e potenza.**
Spostamento del baricentro (CALCOLO, Prizrak): via 225 kg da x 4,2 → 1,8% di c̄ indietro a 20 t; il tettuccio apre un'area che frena: un FBW sano lo
regge (ragionamento).

**Distruggere un apparato. Documentazione scarsa.**

- **U-2** [M]: carica piccola con funzione limitata alla **macchina fotografica**, non all'aereo. Powers non la azionò per i g (fonte popolare) ed era
  anche criticato per non essersi avvelenato [B] `[CIA-U2]` *n.v.*.
- **F-14**: all'eiezione il transponder va in emergenza da solo; codici di IFF, voce sicura, GPS cancellati (F-16 da forum) [B] `[F14M]` `[F16N]`.
- **MiG-25 con pulsante di autodistruzione**, fonti popolari, **una sola, non tecnica** [B] `[AVI]`. **Niente di sovietico attendibile.** Né su
  Kremniy o Parol' con carica (dossier 13 §8 non ne parla). Una ricerca russa è stata rifiutata dal motore su quel punto. **Non confermo né smentisco.**

---

## C. Conseguenze per un aereo segreto

| Caso | Che cosa cade | Quanto rivela | Tempi |
|---|---|---|---|
| **U-2, 1/5/1960** | fusoliera, kit, pilota vivo | **Politica**: il 5/5 NASA racconta l'aereo meteo; il 7/5 Chruščëv annuncia il pilota vivo; l'11/5 Eisenhower ammette; il vertice di Parigi salta. Processo ad agosto, scambio nel 1962. **La copertura è durata 2 giorni** [A] `[WP-U2]` | Cattura subito; mostra del rottame |
| **MiG-25, 1976** | aereo intero, pilota volontario | Prestazioni reali, valvole, IFF: tutto. Il mito cade (il Foxbat non è super) [A] | 70 giorni di esame |
| **Yak-28P, 1966** | relitto in acqua | Radar e motori | 1 settimana [B] |
| **Mi-25, Ouadi Doum, 1987** | Elicottero intatto, abbandonato; **Gheddafi prova a bombardare i mezzi lasciati** [M]; USA e francesi lo sorvegliano | **Esame integrale**: gli USA lo portano in volo. 2 milioni e Stinger al Ciad [B]. Solo 15 mesi dopo, il 11/6/1988 con 2 MH-47D, a Fort Rucker il 16/6 [A] | **~15 mesi** |
| **F-117, 27/3/1999** | Relitto a Buđanovci; pilota salvato dopo **~8 h** a ~1 km | **F-15E con AGM-130 pronti a distruggerlo, annullati per CNN e civili sul posto** [M] `[WP-F117]`. Parti a Russia e forse Cina [M]. USAF: valore limitato, tecnologia vecchia [M] (parte in causa) | Soldati e civili sul posto la notte stessa |
| **F-117, Sequoia, 11/7/1986** | Casa propria: zona militare, spazio aereo chiuso, **rottame sostituito con pezzi di F-101**, stampa che parla comunque di F-19 | [B] sui dettagli (sito popolare, sequenza coerente con più racconti) `[WHO]` | Ore |
| **Rutskoi, 1988** | Pilota vivo, 2 settimane; relitto | [M] | 2 settimane |
| **Missile bersaglio, Inari 1984** | Cade in Finlandia | Dossier 05 | |

**Che cosa conviene.** Nessuna dottrina scritta trovata. Ragionamento, con i casi per puntello:

1. **Salvare l'aereo atterrando in casa**: meglio. B-1 e 767 tornano in servizio. La strisciata costa ore-uomo, RAM, baie e un segreto minore: la gente della base vede.
2. **Eiettarsi su territorio amico**: secondo. Aereo perduto, nessuna prova.
3. **Atterrare sulla pancia oltre confine**: pessima: **aereo quasi intatto e uomo vivo** (Belenko, Mi-25). Un rottame integro vale più di uno bruciato.
4. **Eiettarsi oltre confine lasciando l'aereo in rotta**: l'aereo può proseguire 900 km (Skuridin). Fa guadagnare confine, a rischio del MiG-23: **il rottame e la casa**.
5. **Puntare il muso a casa prima di uscire**, con carburante residuo. Questo è il caso buono.
6. **Distruggere il rottame** poi: due precedenti di bombardamento pensato (F-117, Libia), uno annullato per i civili. È una missione, non un pulsante.

**Nessun rottame è solo rottame.** Il fuoco non basta: U-2 e F-117 lasciarono pezzi studiati.

---

## P. PROPOSTA per il motore

Tutta questa parte è **PROPOSTA** (scelte di gioco); i numeri sono **STIMA [B]** salvo richiamo. Passo fisico 60 Hz, sotto-passo per i contatti
come il carrello (dossier 09 §1), casualità via hash a contatore (dossier 16 §4.5), con i canali `fisica` ed `estetica` separati.

### P1. Finestra e soglie

Soglie dell'**attimo del primo contatto** di fusoliera (pancia). Ogni variabile dà una classe; vince la peggiore, e le classi 2+ peggiorano di una
classe se ce ne sono due.

| Variabile | 0, buono | 1, duro | 2, grave | 3, catastrofico |
|---|---|---|---|---|
| Vz (m/s) | ≤ 2 | 2–4 | 4–8 | > 8 (> 12 morte probabile) |
| Velocità di contatto rispetto a Vs(m) | 1,05–1,20 | 1,20–1,35 o sotto | 1,35–1,6 | > 1,6 |
| Beccheggio θ | +3…+8° | 0…+3° o +8…+12° | −3…0° o > +12° (coda, poi sbatte) | < −3° (muso che ara) |
| Rollio φ (la punta tocca a 3–6°: CALCOLO, 0,4–0,8 m di luce su 7 m) | ≤ 2° | 2–5° | 5–15° (ala a terra) | > 15° (ruota sull'ala) |
| Imbardata rispetto alla traiettoria (β) | ≤ 3° | 3–10° | 10–25° | > 25° (fianco, si spezza) |
| Deriva laterale (m/s) | ≤ 2 | 2–5 | 5–12 | > 12 |
| Fuoco a bordo prima | no | | sì | |
| Carburante (kg) | ≤ 1000 | 1000–3000 | 3000–6000 | > 6000 |

**Quando carrello fuori e quando pancia**: fondo duro (pista, terra battuta, lago, prato duro) carrello fuori; molle, arato, fango, neve profonda pancia.
Con il carrello su fondo molle: per ogni gamba affondamento e rischio di conficcarsi ∝ velocità (come Gottröra). Gamba non bloccata: cede a metà corsa a
> 100 km/h e dà imbardata verso quel lato (Kunsan). Se ne resta una: rientrare tutte (M). Solo anteriore mancante: si tocca sulle principali, e **senza freno** fino a sotto 200 km/h (B-1).

**Decisione del pilota IA**: se oltre il confine o se fuori dalla finestra (classe ≥ 2 attesa), eiezione; altrimenti lista.

### P2. Fasi del motore

```
AVVICINAMENTO → RIDOSSO → PRIMO_CONTATTO → SBATTIMENTO → STRISCIATA → ARRESTO → DOPO
```

1. **AVVICINAMENTO**: lista del giocatore: carico sganciato o tenuto, baie chiuse, carburante, **manette a zero, valvole chiuse** (ordine: carburante prima della
   batteria, F-100), paracadute in aria sotto 300 km/h, tettuccio sganciato o no (PROPOSTA: tenuto; senza di esso più terra in faccia; facoltativo).
2. **PRIMO_CONTATTO**: 8–12 punti di scafo (STIMA: muso, sotto prese sx/dx, baie sx/dx ×2, ugelli sx/dx, ventrali o coda, punte d'ala) in più del carrello. Forza:
   rigidezza non lineare con corsa di schiacciamento d propria, che **consuma** (d = 0,15–0,5 m, STIMA). Calcola le classi di P1 e il picco di g verticale con
   tabella §A2. A1 → danni: pannelli, baie, serbatoio T2 (2400 kg, sopra le baie).
3. **SBATTIMENTO**: rimbalzo smorzato; rimbalzo oltre 1,5 m: nuovo contatto, Vz fra 2 e 6. Portanza residua (L = qS·CL con CL ~0,35) che cala con la velocità.
4. **STRISCIATA**, ogni passo, per ogni punto a terra:
   F_x = −μ(surf, punto, usura)·N_punto·v̂, con momenti: **gli sbilanciamenti fanno imbardata e rollio da soli**.
   - μ: §A3.3, con moltiplicatore aratura = 1 + 0,5·(affondamento/0,2 m) (fino a 1,8), applicato solo su terra e fango.
   - **Usura**: la lamiera di ogni punto ha uno spessore (S_mm). Consumo ∝ N·v (STIMA: 1 mm per 50–100 m a carico tipico, composito/RAM 3–5 volte l'alluminio, TP-2520 [A]). Al finire,
     si apre lo strato sotto (struttura, poi serbatoio se è T2): evento fuoco. Questo crea la progressione del danno senza dadi.
   - **Ostacoli** dal terreno (fosso, muretto, guardrail, cratere: il deformato del dossier 16 §6 ci serve già): impulso da E = ½·m·Δv²; superato un limite (STIMA: 300 kJ per
     zona alare, 2 MJ per fusoliera) la zona cede. **Qui stanno i g veri** (fino a 20–40 g).
   - **Alberi**: ogni tronco è una forza puntuale; ala tagliata se Ø > 15–20 cm a > 40 m/s; tronchi Ø < 15 cm si spezzano assorbendo ~20–100 kJ (STIMA senza fonte). Ogni ramo: pannelli.
   - **Acqua**: fase a parte: θ ≥ 10° e v bassa: 3–5 g, salta, 100–200 m (NACA F7U); θ < 5° o Vz > 3 m/s: 8–12 g. Poi l'aereo galleggia 15–60 s (STIMA). Pilota libero con tettuccio via.
5. **ARRESTO**: quando |v| < 0,5 m/s. Scrive l'esito: danno per zona, carburante, fuoco, pilota.
6. **DOPO**: fuoco come dossier 16 §4.3.3. Soccorsi (a casa) o ricerca (§P6). Il pilota può uscire in 20–60 s (STIMA) o eiettarsi sul posto (K-36DM è zero-zero: **conta**).

**Rottura di fuoco**, deterministica da hash, come «probabilità per evento» del dossier 16:

    p_fuoco_contatto = f_carburante(serb.toccati) · [ 0,05 cemento / 0,02 terra ]
                      · (2 se titanio o acciaio a contatto, 0,5 se solo Al)
                      · (2 se motori non spenti) · (0,5 con schiuma) · (0,5 con azoto, come Su-24 [M])
    p_fuoco_serbatoio_aperto = 0,3–0,6, innesco entro 5–30 s

**Controlli**: 1) 18 t, 280 km/h, μ 0,2: 1020 ±150 m; 2) stesso col paracadute 560 ±100 m; 3) aereo fermo in piano non si muove; 4) Vz 3 m/s, d 0,3 m → 2,5 g; 5) il
replay è identico al bit; 6) ala a 6°: imbardata verso il lato che tocca; 7) energia: nessuna energia nata dal contatto.

### P3. Eiezione calcolabile

Calcolo in **due livelli**, entrambi deterministici.

**Livello 1: traiettoria** (30–60 righe di fisica, 60 Hz, oggetto proprio). Dati §B1: 1° stadio 0,2 s su 1,045 m a +18 m/s, 2° stadio 0,4 s a +12 m/s su asse sedile (normale al corpo, 16° indietro [M] `[AW-MIG29]`);
massa 203 kg; resistenza CdA = 0,69·1,0 + 0,168 m² (CD STIMA); timer tabella §B1; riempimento 1,6 s verso CdA ≈ 50 m² (STIMA, da 6 m/s). Quota di taratura §B2. **Successo geometrico: |Vz| < 10 m/s prima di z = 0.** Il margine in metri entra nella tabella.

Sopra 1500 m: 4 s; sopra `quota_impostata`, attesa col sedile.

**Livello 2: lesioni** (da hash; i numeri da fatti sono in **grassetto**).

| Classe | Condizione (la peggiore) | Morte | Colonna | Sbattimento braccia | Atterraggio | Note |
|---|---|---|---|---|---|---|
| Ottimale | margine > 50 m, q < 20 kPa (680 km/h), \|n\| < 3 g | 1% | **29%** | 2% | 5% | Lewis: 95,7% in inviluppo |
| Buona | margine > 15 m, q < 30 kPa (800 km/h) | 4% | **30%** | 5% | 5% | |
| Forte | q < 58 kPa (1110 km/h), K-36 regge; rollio qualsiasi | 8% | 40% | 12% | 5% | FCT: accelerazioni come ACES a 450 kt |
| Estrema | q < 92 kPa (1400 km/h) | 25% | 50% | 25% | | collo e testa all'apertura, FCT |
| Oltre | q > 92 kPa o M > 2,5 o margine 0–15 m | 60% | | | | |
| Fuori | margine < 0 | **76%** (Lewis: 23,8% vivi fuori inviluppo), con z < −30 m ~100% | | | | |

Aggiungere: **guasto del sedile** 2% (Shaw, e 2014); tettuccio bloccato; g alti sul pilota (> 6 g sostenuti: maniglie raggiunte con ritardo 0,5–1,5 s, B4); pilota ferito o privo di sensi; **rollio forte oltre 5 rad/s: −1 classe**.
Fuori dal K-36: in acqua e nel bosco aggiunge +10% di ferite, +5% morte da freddo con acqua sotto 10 °C (STIMA, nessuna fonte letta). Di notte, +5% di caviglia.

**Dopo l'eiezione**, l'aereo: continua in **volo libero** con trim, spinta e autopilota correnti, massa −225 kg, baricentro +1,8% di c̄ indietro (CALCOLO), resistenza +0,02 (tettuccio via, STIMA). Il motore o l'autopilota possono portarlo oltre. **Questo è il gameplay vero (Skuridin): dove va il rottame.**
Se il SAU è spento o in regime di collegamento rigido, cade in 5–60 s.

**Pilota a terra**: stato a tempo. Kit 3 giorni [M]. Radio R-855 **spenta di default** (in territorio ostile accenderla dà segnale al nemico: l'IA NATO fa rilevamento, §P6).

### P4. Effetti grafici necessari

Coerenti con 256 colori e dossier 16 §8.

| Effetto | Forma | Quando |
|---|---|---|
| Polvere di strisciata | sprite, colonna per terreno (ocra, grigio) | terra, lago |
| Getto di neve o terra, zolle | sprite e pezzi | neve, arato |
| Scia di scintille | particelle piene, gialle e bianche, luce al buio | acciaio e titanio a contatto |
| Righe sulla pista, solco persistente | decal o terreno deformato (dossier 16 §6) | sempre |
| Pezzi: portelli baie, ventrali, punta d'ala | corpi rigidi (dossier 16 §4.6) | a soglia |
| Fumo chiaro → nero | nastro | attrito → carburante |
| Pennacchio dello scarico | nastro bianco, freddo, da coda | sopra 600 m non arriva a terra |
| Macchia e scarico a bassa quota | decal; rischio di fuoco | sotto 600 m |
| Getto d'acqua, saltelli, affondamento | sprite | ammaraggio |
| **Eiezione**: tettuccio che vola via (oggetto, persiste al suolo), lampo e fumo da 0,4 s, aste con paracadutini, poggiatesta sparato, sedile staccato che cade (oggetto, persiste), vela | mesh semplici | |
| Vela sugli alberi, vela in acqua | oggetti persistenti | prova che resta |
| Rottame persistente | stati del dossier 16 §4.6 | §P6 |
| Colore della vela | **nessuna fonte** | |

### P5. Scarico e carrello: parametri

**Scarico** (`carburante.toml`, chiave nuova): ritmo **600 kg/min** a 1 g (400–900); cala linearmente col battente fino a ~70% a fine serbatoio (WP); serbatoi ordinati per tenere il baricentro nella sequenza del dossier 09 §5.3; **si ferma a 800 kg** (riserva, STIMA). Asimmetria 5–10% che il SAU corregge. Scarico impedito col postbruciatore acceso. Con fiamma in zona coda: rischio di accensione. Comando a guardia.
Massa massima d'atterraggio con carrello: **22 000 kg** (STIMA da 20 t di dossier 09, Su-24M 28/39,7 t [M]). Oltre: 0,3 m/s di Vz in meno ammessi per ogni 1000 kg.

**Carrello**: comando normale ≤ 500 km/h; pneumatico d'emergenza **una volta sola** (ci sono bombole) fra **280 e 450 km/h**
(prima 300–420, forma da F-100D [M]; l'estremo alto sale perché il MiG-21 ammette l'emergenza fino a 500 km/h [A]; valori STIMA;
*corretto secondo il dossier 25 «Correzioni da fare altrove» e §B1, §B4, §B6, 2026-12-04*); sopra, i portelli non si aprono; sotto 280 km/h, non blocca (40%). Non rientra dopo. Prima scende l'anteriore (Su-24 [M]). Tempo ~10–15 s.
Guasti possibili: anteriore solo; una principale; portello bloccato. Con danno, gamba pendente: mettila come stato a parte (nessuna lista: Shaw). Scuotere con g aiuta (+20% per tentativo, al massimo 3): **si fa**, perché lo prescrive il manuale sovietico del MiG-21 [A]
(prima: «F-16 forum [B]; F-100 sconsiglia: dipende»; *corretto secondo il dossier 25 «Correzioni da fare altrove» e §B1, §B4, §B6, 2026-12-04*).

### P6. Dopo: ricerca e conseguenze

Proposta tempi, **da tarare** (F-117 sul posto in ore [M], Yak-28 subito, in città [B]):

| Dove | Primo testimone | Militari sul posto | Pilota trovato |
|---|---|---|---|
| RFT, giorno, pop. densa | 5–15 min | 30–60 min | 1–12 h |
| RFT, notte, bosco | 30–60 min (bagliore, dossier 16) | 1–3 h | 4–24 h |
| RDT, su lato sovietico | 15–60 min | 1–2 h (**amici**) | 1–6 h con Mi-8 (dossier 13) |
| Baltico | ore | ore | giorni |
| Oltre confine, con radio accesa | | | ÷ 3 |

**Prove** (sommate in punteggio di non attribuibilità, ciascuna con peso e con un conteggio di ore prima che NATO la «legga»): vela e sedile (pilota, identità); uomo vivo o morto (identità, 2 giorni, come Powers); rottame integro > bruciato > disperso; RAM e forma (specialisti, 1–7 giorni, Yak-28); IFF e cassette (con pulsante: cancellati, **non è documentato sui sovietici**).
**Missione di comando conseguente**: bombardare il proprio rottame entro T (F-117, Libia); annullabile se civili o stampa (CNN).
**Stampa**: come Sequoia 1986, «F-19»: voci ma non prova. Ponte col mondo vivo (dossier 15).

---

## L. Leggende e cose da non prendere per buone

- **«97% dei piloti K-36 si salva»**: è una frase di Severin sul ritorno al volo, senza dati pubblici. Da non usare come sopravvivenza.
- **«Il K-36 salva a Mach 3»**: dichiarato; provato M 2,5 a 17 km, con manichini [A].
- **«Il K-36 è in tutto meglio dell'ACES II»**: in alta velocità sì [A], in bassa e con rateo forte è aperta la questione proprio nel rapporto che lo loda [A].
- **«K-36D zero-zero»**: secondo le norme del Su-24, sopra 70 km/h [M]. Lo è il DM.
- **«Kvochur portò via l'aereo dalla folla»**: racconto popolare, mai letto in fonte tecnica [B].
- **«Su-30 di Parigi: eiezione rovesciata»**: non confermato; la fonte dice ~50 m dopo aver toccato con la coda [M].
- **«Pulsante d'autodistruzione del MiG-25», «Belenko ha fatto spendere 2 miliardi per l'IFF»**: nessuna fonte seria letta [B].
- **«Dopo il Sequoia 1986 sparsero parti di F-101»**: racconto ricorrente, senza documento ufficiale letto [B].
- **«L'U-2 poteva autodistruggersi»**: solo la macchina fotografica [M].
- **«Pancia = fuoco»**: sulle 19 righe qui, fuoco grave in 2, e nessuno dei due per la sola strisciata.
- **«La schiuma evita il fuoco»**: la stessa FAA non lo sosteneva; ritirata nel 1987 [M].
- **«I caccia scaricano tutti carburante»**: F-16 no [M]. Su-24 e Su-27 sì.

## Buchi

1. **Procedure sovietiche** su pancia, carrello in emergenza, regole di eiezione (RLE). Non trovati: forse in biblioteche e archivi russi.
2. **Autodistruzione sovietica** di IFF e simili. Non confermata; una ricerca russa rifiutata.
3. **Casi di pancia di Su-24, Su-27, MiG-23, Tornado, F-4** con numeri. Pochi anche i caccia occidentali con velocità e distanza: mancano le AIB di Aviano.
4. **μ misurati** per asfalto, erba, campo, neve, ghiaccio con metallo: non trovati; TN D-999 non scaricato. Curve di Eiband non lette (ADA218435 non scaricato).
5. **Frequenza di fuoco** in pancia di caccia: nessuna.
6. **Sequenza K-36DM da manuale** (3АБ-9200-00РЭ) e schema della figura 14 del rapporto: non letti, e prove a bassa velocità di Holloman 1996 non lette.
7. **Tempi di ricerca** del rottame: casi sparsi, nessuna dottrina; R-855 (frequenze, attivazione) e colore della vela sconosciuti.
8. **Velocità limite del carrello** sovietico: trovate per il MiG-21 (§A5, *corretto secondo il dossier 25, 2026-12-04*); per gli altri tipi no. Limite di ABA in RDT nel riquadro della slice: non trovato.
9. **Velocità di contatto del B-1B**: non letta (la mia è STIMA). Le distanze di Gimli e LOT non lette.

**Cose da correggere altrove:** dossier 17 §tabella animazioni: K-36D zero-zero, sostituire con K-36DM, o almeno K-36D sopra 70 km/h. Da aggiungere il timer e la quota impostata; `quota_impostata` non esiste ancora.

## Fonti

*Nota del 2026-12-04:* le sigle citate nelle correzioni «secondo il dossier 25» (per esempio `[ED-M29]`) sono nella
bibliografia del dossier 25, non qui.

**Lette sul documento:**

- `[FCT]` Specker & Plaga, *The K-36D Ejection Seat Foreign Comparative Testing Program*, AL/CF-TR-1996-0099, DTIC ADA321294 (OCR): https://archive.org/details/DTIC_ADA321294
- `[AOT]` Kowaleczko et al., *Simulation reconstruction of the pilot ejection process using the K-36DM ejection seat*, Archives of Transport 76(4), 2025: https://archivesoftransport.com/index.php/aot/article/view/855
- `[AIB-SHAW]` USAF AIB, F-16CM 94-0043, Shaw AFB, 30/6/2020: https://www.f-16.net/downloads/F-16-AIB-Reports/94-0043.pdf
- `[TO-F16]` T.O. 1F-16C-1, 1999 (estratto, allegato all'NRC): https://web.archive.org/web/2023/https://www.nrc.gov/docs/ML0303/ML030310495.pdf
- `[MDC]` Douglas, *ACES II*, MDC J4576 rev. C, DTIC ADA133628 (OCR): https://archive.org/details/DTIC_ADA133628
- `[TP2520]` K. Jackson, NASA TP-2520, 1985, https://ntrs.nasa.gov/citations/19860003848
- `[TM81347]` Sefic, NASA TM-81347, 1979, https://ntrs.nasa.gov/citations/19800004772
- `[TND3331]` Wilson, NASA TN D-3331, 1966, https://ntrs.nasa.gov/citations/19660008883
- `[ACSDG3]` *Aircraft Crash Survival Design Guide*, Vol. 3, USAAVSCOM TR 89-D-22C, DTIC ADA218436 (OCR): https://archive.org/details/DTIC_ADA218436 ; Vol. 4, ADA218437
- `[NACA-F7U]` NACA RM SL52K07a, modello F7U-3: https://ntrs.nasa.gov/citations/20050029459 ; `[NACA-DITCH]` altri modelli, stesso archivio
- `[AW-SU24]`, `[AW-SU27]`, `[AW-MIG29]`, `[AW-SU25]` airwar.ru, /enc/bomber/su24.html, /enc/fighter/su27.html, /enc/fighter/mig29.html, /enc/attack/su25.html

**Lette su pagina (attraverso un estrattore):** `[WP-GIMLI]` `[WP-1549]` `[WP-LOT]` `[WP-BA38]` `[WP-SAS751]` `[WP-BELLY]` `[WP-DUMP]` `[WP-23]` (1989 Belgium MiG-23 crash) `[WP-F117]` `[WP-U2]` `[WP-BEL]` `[WP-K36]`: en.wikipedia.org; `[B1-DG]` https://www.premierflightct.com/newsletters/TrainingArticles/GearUpB-1.html ; `[UPI-B1]` https://www.upi.com/Archives/1989/10/04/B-1-bomber-lands-safely-without-nose-gear/8732660034848/ ; `[AFM-KUN]` https://www.airandspaceforces.com/long-standing-problem-with-f-16-landing-gear-caused-december-2019-mishap-at-kunsan/ ; `[TP-AV]` https://taskandpurpose.com/news/air-force-f-16-belly-landing-aviano/ ; `[AW-AV]` Aviation Week, anteprima, 8/8/2022 ; `[F100]` https://grinnellidesigns.github.io/f-100d-manual/Procedures/Emergency/gear.html ; `[FAS]` https://man.fas.org/dod-101/sys/ac/equip/eject.htm ; `[AC-TECH]` https://www.ejectionsite.com/acesiitech.htm ; `[TI]` https://www.techinsider.ru/technologies/5425-posledniy-shans-pilota-spasitelnyy-vystrel-v-vozdukh/ ; `[EDU]` https://info.eduard.com/en/08-2025-1/strana-13 ; `[DEC]` https://coldwardecoded.blogspot.com/2013/07/a-brilliant-deception-raf-and-case-of.html ; `[TWZ]` https://twz.com/20890/night-stalker-mh-47d-chinooks-once-snatched-a-libyan-hind-gunship-from-chad

**Solo da sintesi di ricerca (*n.v.*):** `[LEWIS]` Lewis, ASEM 2006, 77:936 ; `[FTR]` Flugmedizin 2015 22(1):20 ; `[IJAM]` Indian J Aerospace Med ; `[SM]` Smithsonian Air & Space, *June 8, 1989: Bailout at Le Bourget* ; `[ASN-MIG29]` aviation-safety.net/wikibase/388539 ; `[ASN-MIG21]` /58098 ; `[ASN-SU24]` /301283 ; `[KOM-MIG29]` kommersant.ru/doc/450857 ; `[YH-F15]` news.yahoo.com, *An F-15 Eagle Comes In for a Belly Landing* ; `[AVG]` avgeekery.com, *Why Foaming The Runway Is No Longer Commonly Used* ; `[BOE-FOAM]` boeing.com, runwayfoamrequirements ; `[MFL]` migflug.com ; `[DCS-F15]` manuale DCS F-15C ; `[MAF-ABA]` mil-airfields.de (Zöllschen, Netzeband, Weixdorf) ; `[BT-1044]` Bundestag 10/4493 ; `[POLOT]` polot.net/?p=3893 ; `[DRDC]` citato su army.ca ; `[T45]` navyflightmanuals.tpub.com/P-1260 ; `[TM-1510]` tpub TM 1-1510 ; `[NSC]` Naval Safety Command, *Approach* ; `[SAAF]` saairforce.co.za forum ; `[EUC]` EUCOM, video MQ-9, 14–16/3/2023, https://theaviationist.com/2023/03/16/heres-the-mq-9-video-of-the-russian-su-27-intercept-over-the-black-sea/ ; `[WP-RUT]` en.wikipedia Alexander Rutskoy ; `[WP-24]` 2015 Su-24 shootdown ; `[STOSS]` https://the-berlin-wall.com/videos/soviet-plane-crashes-into-stoessensee-568 ; `[SPY]` Deutsches Spionagemuseum ; `[CIA-U2]` via aviationweek.com, *Seven Artifacts Surrounding the 1960 U-2 Shootdown* e altre ; `[AVI]` theaviationist.com/2013/07/19/foxbat-defection/ ; `[F14M]` https://f14.manuals.heatblur.se/f14ab/systems/identification_systems.html ; `[F16N]` f-16.net forum ; `[WHO]` warhistoryonline.com, F-117 Sequoia 1986.

**Calcoli miei:** `/tmp/claude-1000/-home-randolph-Claude-melchior-f19-f117/6be1ea12-46c3-4a89-b264-185164bc46d8/scratchpad/calc_pancia/seat.py` (traiettoria del sedile). PDF e testi: `/tmp/claude-1000/-home-randolph-Claude-melchior-f19-f117/6be1ea12-46c3-4a89-b264-185164bc46d8/scratchpad/pdf/`.
