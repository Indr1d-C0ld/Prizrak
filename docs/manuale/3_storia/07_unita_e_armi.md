# Capitolo 7 — Unità e armi

*Fonti: dossier 29 (armamento del Prizrak), 30 (armi e ingaggio NATO nel 1986), 31 (effetti e contromisure), 32 (difese
e armi di URSS e RDT nel 1986); per il quadro, dossier 02, 03, 04, 13 e 21, con la confidenza indicata lì. Il programma
dei nodi 73–84 e il registro delle decisioni sono in `docs/07_progetto_armi_e_balistica.md`; l'ordine dei nodi 77–84 in
`docs/08_progetto_puntamento_e_cannone.md` §8. I numeri (masse, portate,
tempi) stanno nel volume 2; qui si racconta chi c'era, con che cosa e da quando.*

## Come si legge

Il capitolo racconta gli aerei, i radar, i missili e le armi dei due lati che stavano nel teatro di Fulda fra il 1983 e
il 1989, e dice che fine fanno nel gioco. Ogni voce ha uno stato:
- ***nel gioco***: il motore alla versione 0.104.0 la ha, dalla versione detta voce per voce. A volte solo in parte: un
  caccia che vola ma non spara, un aereo che passa ma non sgancia. Lo si dice voce per voce;
- ***in arrivo***: era il programma delle armi, nodi 73–84, chiuso alla 0.84.0. Quel che il programma non ha fatto ora
  è detto voce per voce: non c'è, e non è previsto per la 1.0.0;
- ***fuori***: il gioco non la avrà, per una decisione o perché non c'era. Un'arma ***fuori dal carico*** resta nei dati del
  gioco, ma il Prizrak non la porta.

Le date sono quelle dei reparti, non dei prototipi. Dove le fonti non concordano si dice. L'anno di riferimento è il
1986; quel che cambia nella finestra ha l'anno accanto.

## 7.1 Il Prizrak e le sue armi

### La regola delle date vere

Il Prizrak porta solo armi sovietiche vere, solo nelle baie interne e solo dal giorno in cui entrano in servizio,
anche se è un prototipo (scelta del 5/11/2026, dossier 21 §10.1). Fino all'aprile 1984 non ha il cannone; prima del
giugno 1984 non ha l'R-73. La scelta delle armi possibili è il «lotto largo» del dossier 21 §10.1, corretto dal
dossier 29 e dalle decisioni dell'8/11/2026:
- **fuori le cassette e i dispensatori**: RBK-250, RBK-500 e i blocchi BKF (scelta dell'utente). La ricerca sui loro
  tempi d'apertura si era fermata davanti a un filtro di sicurezza, e il gioco non ne ha bisogno;
- **fuori l'R-27T e l'R-24** dalle baie: il lanciatore a espulsione AKU-470 porta solo l'R-27R, perché non ha il
  refrigerante che serve al cercatore infrarosso (dossier 29 §1 n. 8, [M]); l'R-24 nasce per una rotaia esterna;
- **fuori le armi della rotaia e quelle a comando**: Kh-23, Kh-25 e Kh-27PS nascono per la rotaia APU-68, e per lanciarle da
  una baia servirebbe un trapezio inventato (scelta dell'utente dell'8/11/2026). Fuori anche la KAB-1500TK;
- **fuori dal carico la Kh-29L** (scelta dell'utente del 9/11/2026): più sotto il perché.

La regola che ne viene: un'arma che funzionerebbe solo con un pezzo inventato, e resterebbe scomoda, si toglie.

Il carico si sceglie prima del decollo fra le armi in servizio alla data della missione (dalla 0.75), e il
Prizrak **usa**: la KAB-500L, le bombe libere e frenate (dalla 0.76), la KAB-500Kr, la KAB-1500L, la Kh-29T e la Kh-58 (dalla
0.77). Dalla 0.78 **trova e aggancia** gli aerei con l'IRST e col casco, senza emettere, e interroga col Parol'. Dalla 0.80 ha il **radar aria-aria** (sul modello dell'N010, anacronismo dichiarato): parte spento, e ogni sua emissione è ascoltata. Dalla 0.81 **lancia i missili aria-aria** (R-27R, R-73, R-60M); ha lo sportello del cannone e i colpi, e dalla 0.79 **il cannone spara**.
Come si usano è nel volume 1, capitolo 9.

### Il cannone

**GŠ-30-1 (GSh-301)**, 30 mm, a una canna, il cannone di MiG-29 e Su-27. Nel Prizrak sta dietro uno sportello, con 150
colpi, dal 14 aprile 1984 (dossier 29 §12, [M]). Sul MiG-29 si sparava a raffiche corte, con pause di qualche secondo
per non cuocere la canna (dossier 29 §1 n. 13). Pesa 46 kg, la metà di un cannone della stessa classe: lo pagava con la canna, che
durava 2000 colpi solo a raffiche corte, e col calore. L'acqua nel manicotto, 0,7 litri, evapora; se si insiste il sistema di tiro
sospende il fuoco da sé per qualche secondo, e nel giugno 1986 un colpo rimasto in una camera troppo calda esplose a tiro finito,
danneggiando un'ala e un motore di un MiG-29 (dossier 33 §5.1, [M]). Il sistema di tiro del MiG-29 aveva tre modi: automatico fino a
tre quarti della dotazione, raffica interrotta, addestramento a sette colpi; la mira prendeva la distanza dal telemetro laser del KOLS,
e senza quella restavano una traiettoria prevista disegnata sul vetro e la griglia fissa (dossier 33 §5.3 e §5.5). I sovietici lo
sconsigliavano contro terra, proprio per il calore. — ***Nel gioco*** dalla 0.79: spara, coi suoi tre modi, i suoi limiti e la sua
mira (volume 1, §9.15). La raffica interrotta è di 15 colpi invece di 25, per scelta; lo sportello, i bossoli trattenuti e i quattro
nastri sono del Prizrak, non del MiG-29.

### Aria-aria

| Missile | Che cos'è | Dal | Stato |
|---|---|---|---|
| **R-13M** | infrarosso, sviluppo dell'R-3S, la copia sovietica del primo Sidewinder; superato dall'R-60M | 1974 | ***fuori dal carico*** dalla 0.81: il suo cercatore vuole il freon dal lanciatore, e sul trapezio del Prizrak sarebbe un'invenzione in più. Resta nei dati |
| **R-60M** | infrarosso a cortissimo raggio, piccolo e leggero | in servizio nel 1983 (1977 o 1982, fonti in conflitto) | ***nel gioco*** dalla 0.81: due per baia laterale, sul trapezio; ±17° fuori asse, 0,2–10 km |
| **R-73** | infrarosso di nuova generazione, si punta anche fuori asse col casco | 22 giugno 1984 | ***nel gioco*** dalla 0.81 (è nel carico consigliato): uno per baia laterale, sul trapezio; ±45° fuori asse anche col casco, 0,3–30 km |
| **R-27R** | a guida radar semiattiva: il radar dell'aereo deve illuminare il bersaglio fino all'impatto, e illuminare si sente | reparti dal 1984, adozione formale nel 1987 | ***nel gioco*** dalla 0.81: due per baia principale, espulso dall'AKU-470; vuole il radar in РНП fino all'impatto; 2–42,5 km |
| R-27T | la versione infrarossa | come la R | *fuori* dalle baie |
| R-24R, R-24T | i missili del MiG-23 | 6 aprile 1981 | *fuori* dalle baie; li portano i MiG-23 amici (§7.3) |

R-60M e R-73 vanno nelle baie laterali, su un trapezio che li abbassa e li fa agganciare prima del lancio; l'R-27R in
una baia principale, espulso (dossier 29 §4.3).

**Che cosa è vero e che cosa è inventato nel lancio.** L'**AKU-470** è vero: era il lanciatore a espulsione dei missili medi del Su-27,
ed è il motivo per cui l'R-27R è il solo medio che il Prizrak porta (l'R-27T e l'R-24 nascono per la rotaia). Il **trapezio a rotaia**
delle baie laterali invece **non è mai esistito** su un aereo sovietico: è parte dell'aereo inventato, dichiarato come finzione nei dati
e nel manuale. Il precedente vero è occidentale e più tardo: le baie laterali dell'F-22, da cui un braccio porta fuori l'AIM-9 perché il
cercatore veda prima del lancio. È la stessa necessità: un cercatore infrarosso dell'epoca aggancia **prima** di partire, e dentro una
baia chiusa non vede niente. Per questo l'**R-13M** è uscito dal carico alla 0.81: oltre al trapezio chiederebbe il freon che la sua
rotaia APU-13MT dava al cercatore, e sarebbe una seconda invenzione per un missile già superato dall'R-60M (decisione del 10/11/2026).

**Il casco e il fuori asse.** L'R-73 del 1984 fu il primo missile corto che si poteva puntare lontano dal muso, fino a 45°, col
casco «Щель-3УМ»: in Occidente una cosa simile arrivò anni dopo. Nel gioco l'R-73 col casco aggancia fino a 45°, l'R-60M solo entro 17°
e tenendo il bersaglio nell'anello.

**Che cosa costa.** In pace un lancio è la cosa più grave che il pilota possa fare: i rottami d'un aereo con le barre di una testata
sovietica, o un missile caduto intero, sono prove che nessuno può negare (volume 1, §9.17.8).

### Bombe guidate

- **KAB-500L**, a guida laser, del 1975: la bomba che il Prizrak porta già. La testa a banderuola segue la macchia del
  laser; il dossier 29 ha corretto la massa (534 kg) e la testata (360 kg) dei documenti di prima (§1 n. 1–3). —
  ***nel gioco***.
- **KAB-500Kr**, a guida televisiva, del 1984: si aggancia prima del lancio e poi va da sola, ma vuole luce, quindi di
  notte no. — ***nel gioco*** dalla 0.77.
- **KAB-1500L**, laser, nelle versioni -F e -Pr: capacità operativa nel 1987 secondo l'unica fonte trovata ([B]). —
  ***nel gioco*** dalla 0.77, solo nelle missioni dal 1987: la data è una STIMA dichiarata, decisa il 9/11/2026.
  **KAB-1500TK**, televisiva con collegamento: data non trovata (dossier 29 §15). — *fuori*.

### Missili aria-terra

- **Kh-23 e Kh-23M**, a comando radio: il pilota li guida a vista con una levetta, seguendo un tracciante. Del 1974.
- **Kh-25ML** a guida laser e **Kh-25MR** a comando radio, dal 1982 secondo la proposta del dossier 29 (le fonti
  danno 1981 e 1989).
- **Kh-29L** laser e **Kh-29T** televisivo, del 1980: missili pesanti, contro ponti, ricoveri e navi.
- **Antiradar**: **Kh-25MP** (1982), **Kh-27PS** (2 settembre 1980), **Kh-58** (1980), che inseguono l'emissione di un
  radar nemico. La Kh-58, la più lunga, è il motivo per cui le baie del Prizrak sono larghe come sono (capitolo 3).

Kh-23 e Kh-25MR emettono per tutto il volo col loro canale di comando: per un aereo che vuole non farsi sentire è una
scelta pesante. Kh-29 e Kh-58 si espellono davvero con l'AKU-58; Kh-23, Kh-25 e Kh-27 nascono per una rotaia, e il
trapezio che li lancerebbe dalla baia sarebbe un'invenzione (dossier 29 §5.7, FINZIONE).

Che fine fanno nel gioco:
- **Kh-29T** — ***nel gioco*** dalla 0.77. Il cercatore si aggancia prima del lancio, dalla baia aperta, e di lì vede poco:
  si lancia da vicino e dall'alto.
- **Kh-58** — ***nel gioco*** dalla 0.77, con le quattro teste e la memoria di 15 s. A designarla è un localizzatore passivo
  interno, sul modello della Fantasmagoriya del Su-24M: che stia dentro la fusoliera è una FINZIONE dichiarata.
- **Kh-29L** — ***fuori dal carico*** dal 9/11/2026. Il suo cercatore deve vedere la macchia del laser prima del lancio, dalla
  baia aperta; ma a baie aperte le porte coprono in avanti il laser della torretta, e col proprio laser il Prizrak non la porta
  all'aggancio. Servirebbe un eiettore abbassato, inventato. Dati e modello restano nel gioco, per il giorno in cui a designare
  sarà qualcun altro.
- **Kh-23, Kh-23M, Kh-25ML, Kh-25MR, Kh-25MP, Kh-27PS** — *fuori* dall'8/11/2026, con ogni arma a comando.
- La **Kh-31P** (1988, rara) e la **Kh-59** (che vuole due persone d'equipaggio) sono *fuori*.

### Bombe

Le bombe a caduta libera sovietiche erano tante e vecchie, e il Prizrak ne può portare quasi tutte (dossier 21 §5,
29 §6–11):
- **d'uso generale**: FAB e OFAB da 100 a 1500 kg, nei modelli M-54 e M-62, e le FAB-T per le alte velocità;
- **frenate**, per sganciare bassi senza farsi colpire dalle proprie schegge: FAB-500Sh e ShN, la FAB-500ShL dal 1986,
  le OFAB-250ShN e ShL;
- **antipista**: BetAB-500, e la BetAB-500ShP col razzo che la spinge nel cemento;
- **incendiarie**: ZAB e ZB;
- **combustibile-aria**: ODAB-500P;
- **speciali**: la SAB-250-200 illuminante e la FOTAB-100-80 per la foto notturna.

— ***nel gioco***: si caricano dalla 0.75 e si sganciano armate dalla 0.76 (volume 1, capitolo 9, §9.10). Le cassette RBK e i
blocchi BKF sono *fuori*.

### Gli apparati veri dietro il Prizrak

Il Prizrak è inventato, ma i suoi apparati sono modellati su apparati veri (dossier 02; capitolo 3):

| Apparato del Prizrak | Modello vero | Data del modello | Stato |
|---|---|---|---|
| Avvisatore radar «Beryoza» | SPO-15LM | fine anni '70 | ***nel gioco*** |
| Radar che segue il terreno | Relyef del Su-24 | 1974–75 | ***nel gioco*** |
| Torretta TV e laser | Kaira-24 del Su-24M, Shkval del Su-25T | 1983; prove 1984–90 | ***nel gioco*** |
| Canale termico | Khod | ordinato nel 1984, mostrato nel 1993: anacronismo dichiarato | ***nel gioco*** |
| IFF | Parol' | 1977 | ***nel gioco*** (§7.3) |
| Localizzatore antiradar | Fantasmagoriya del Su-24M, in contenitore | col Su-24M | ***nel gioco*** dalla 0.77; interno, FINZIONE dichiarata |
| Radar aria-aria | N010 «Žuk» del MiG-29M | in volo su un MiG-29 di prova dal 12/1/1987: **anacronismo dichiarato**, come il canale termico | ***nel gioco*** dalla 0.80: 80 km su un caccia che viene incontro, la metà in coda, ±90°, dieci tracce; nessun modo contro terra; dalla 0.81 illumina l'R-27R. Dove per l'N010 non si è trovato il dato (coda, sguardo in basso, aggancio, barre) vale quello dell'N019 del MiG-29 |
| Disturbatore | «Gardeniya» (L-101/102 sul Su-24M) | ordinato nel 1983, dopo il Libano | ***nel gioco*** dalla 0.83: un ripetitore d'inganno, solo contro i radar di tiro in banda X; potenza e banda sono STIMA |
| Avvisatore di lancio | «Mak-UL» (L-082) del Su-24M | col Su-24M | ***nel gioco*** dalla 0.83: infrarosso, sul dorso, guarda indietro; portata e campo STIMA (non pubblicati) |
| Lanciatori di cartucce | BVP-30-26M del MiG-29, con PPI-26 e PPR-26 | dal 1984 | ***nel gioco*** dalla 0.83: 2 × 30 da 26 mm, a filo del dorso |
| IRST e casco | OLS-27 del Su-27; casco «Щель-3УМ» | 1984–85 | ***nel gioco*** dalla 0.78: un sistema solo, coi limiti dell'OLS-27 (50 km in coda, 15 di fronte, laser fino a 3 km); il casco senza sguardo libero (volume 1, capitolo 9, §9.14) |

**Perché l'N010, e perché è un anacronismo.** Il radar dei MiG-29 del 1986 era l'N019 «Rubin», con un'antenna parabolica a doppio
specchio: nel muso di un aereo a bassa firma sarebbe uno specchio puntato in avanti. L'N010, con l'antenna piana a fessure, pesava il 60%
in meno e guardava fino a ±90°, ma volò su un MiG-29 di prova solo dal gennaio 1987 e non entrò in servizio in quegli anni. Nel gioco il
Prizrak lo ha per tutto il periodo: è una scelta dichiarata, presa una volta per tutte, come per il canale termico. I suoi limiti
restano quelli veri: nessuna forma d'onda difficile da intercettare (nessun radar sovietico dell'epoca ne aveva), quindi chi ascolta lo
sente da molto più lontano di quanto lui veda. E la NATO conosceva bene il suo predecessore: il progettista Adolf Tolkačëv ne aveva
passato i dati alla CIA, e fu giustiziato nel 1986.

### Le contromisure dell'epoca

Nel 1986 un aereo tattico si difendeva con tre cose (dossier 31 §6, 02 §4, 06 §6; nel gioco dalla 0.83).

**I bengala.** Cartucce pirotecniche di magnesio, teflon e viton, in uso dal 1959: bruciano qualche secondo e nella banda
dei cercatori valgono più d'un motore visto da dietro. I sovietici avevano i **PPI-26** da 26 mm (84 g, 50 di composizione,
almeno 3 s: dato della versione serba [A]) e i **PPI-50** da 50 mm; gli americani gli **M206** e gli **MJU-7** nei
lanciatori ALE-40 (30 celle di chaff o 15 di bengala per lanciatore [M]). Le durate vere dei bengala americani sono
classificate. Il MiG-29 ebbe i lanciatori solo dal 1984; dopo l'Afghanistan furono montati quasi su tutti i tipi. Contro di
loro i cercatori cambiarono: quelli a reticolo non raffreddati degli anni '60 (AIM-9B, R-3S, Strela-2, **Redeye**) seguono il
punto più caldo, Sole compreso; quelli raffreddati degli anni '70 (**AIM-9L**, **R-60**, **R-73**, lo **Stinger** di base)
vedono da ogni lato ma un bengala più forte li porta via; dal 1982–83 l'**AIM-9M**, e poi lo Stinger-POST (1987) e l'Igla,
riconoscono il bengala e quasi sempre lo scartano. In Afghanistan le fonti non sono d'accordo su quanto servissero contro lo
Stinger: riducevano il rischio, non lo annullavano.

**Il chaff.** Fibre di vetro alluminato tagliate a mezza lunghezza d'onda: milioni per cartuccia, cadono a tre decimi di
metro al secondo. Fanno un'eco grande per i radar che misurano la distanza; i radar Doppler e quelli a onda continua, che
guardano la velocità, lo scartano perché sta fermo nell'aria. Nel 1986 gran parte della difesa NATO davanti a Fulda
(I-HAWK, Patriot, Roland, Gepard, il radar dell'F-15) era già Doppler; restavano a impulsi il Nike Hercules e il radar
dei Phantom tedeschi.

**Il disturbo.** I sovietici avevano ripetitori d'inganno d'autoprotezione, non rumore: la famiglia **Siren'** (SPS-141/142/143,
circa 20 W [B]) su MiG-23, MiG-27, Su-17 e Su-25; **Geran'** e poi **Gardeniya** sul Su-24M (circa 73 kg, «3 cm»; sul MiG-29
9-13 chiese la gobba dorsale; fu poco apprezzato [M]); **Sorbtsiya** alle estremità alari del Su-27, a fine decennio. Il
rumore lo facevano aerei dedicati: Yak-28PP, Su-24MP, Mi-8PPA. Un ripetitore rompe l'aggancio, non nasconde; si sente da
lontano; e i missili occidentali dell'epoca (I-HAWK migliorato, Patriot, AIM-7F e M) sapevano puntare la sorgente del
disturbo. Un disturbatore infrarosso attivo c'era solo sugli elicotteri (L-166 «Lipa», ALQ-144), non sugli aerei tattici.

**L'avviso di lancio.** L'SPO-15 dice chi vi illumina, non che un missile è partito. Il **Mak-UL** del Su-24M è un sensore
infrarosso sul dorso che vede la fiamma d'un motore a razzo: le sue prestazioni non sono pubblicate, e nella ricerca del
nodo 83 non si è trovato né il campo né la portata.

## 7.2 La NATO davanti a Fulda

*Fonte principale: dossier 30 §2, con le correzioni del §1.2.*

### Radar, centri e occhi

- **AN/TPS-43E**, radar mobile tridimensionale dell'aeronautica americana, in banda S, dal 1982 circa in Germania
  (dossier 04 §1.2). Nel gioco ce ne sono due, alla Wasserkuppe e a Mehlingen. — ***nel gioco***.
- **Il CRC di Lauda** e, accanto, il centro di controllo dei missili americano con l'allocatore dei bersagli: Lauda è
  un centro radar e di comando, non un sito missilistico (dossier 30 §1.2 n. 9). — ***nel gioco***.
- **I radar fissi** HADR e MPR della rete GEADGE (capitolo 5). — *fuori*: il gioco usa il TPS-43E per tutti.
- **E-3A Sentry**, l'AWACS, col radar APY-2 della flotta NATO di Geilenkirchen (capitolo 5). — ***nel gioco***,
  dalla 0.72.0.
- **RC-135**, il ricognitore elettronico americano, e le stazioni d'ascolto della Wasserkuppe e di Hammelburg: le
  posizioni sono STIMA. — ***nel gioco***.
- **I radar civili** di rotta della Neunkirchner Höhe e del Deister, per Francoforte. — ***nel gioco***.

### I caccia

**Chi si alza in pace.** Per il Trattato di Parigi del 1954, fino al 3 ottobre 1990 la polizia dell'aria sopra la
Germania Ovest spettava alle tre potenze: Stati Uniti, Regno Unito e Francia. La Luftwaffe gestiva radar e centri, ma
le sue coppie d'allarme potevano solo soccorrere aerei in difficoltà o seguire aerei sospetti nello spazio aereo
internazionale (dossier 30 §1.2 n. 1, [A]). Sopra l'Assia, nel 1986, contro un intruso decollano americani o britannici,
mai i tedeschi.

| Reparto, base | Aereo | Armi nel 1986 | Stato |
|---|---|---|---|
| 36th TFW, Bitburg; 32nd TFS, Soesterberg | **F-15C** | AIM-7F/M, AIM-9L/M, cannone M61 | ***nel gioco***: allarme, identifica e scorta; dalla 0.82 con le armi vere, che usa solo se lo schema lo permette: in pace mai, se non per difendersi (volume 1, §10.11) |
| 19 e 92 Sqn RAF, Wildenrath | **Phantom FGR.2**, la «Battle Flight» | Sky Flash, AIM-9L, cannone in contenitore | ***nel gioco*** come sopra |
| JG 74 Neuburg, JG 71 Wittmund | **F-4F** | solo AIM-9L di produzione europea, mai l'AIM-7 | ***nel gioco***, con le armi vere dalla 0.82; dalla 0.93 in pace non decolla per una traccia sopra la RFT, come nel 1986 (capitolo 5) |
| 86th TFW Ramstein, 50th TFW Hahn | **F-16C** e F-16A | AIM-9; niente AIM-7 in Europa nel 1986 | ***nel gioco*** come traffico, e dalla 0.98 in guerra coi pacchetti che non sganciano; il carico è nei dati dalla 0.82, ma nessun F-16 è fra i caccia d'allarme: non spara |
| JaBoG della Luftwaffe, RAF Brüggen e Laarbruch | **Tornado** IDS e GR.1 | AIM-9L di autodifesa, cannoni BK-27 | ***nel gioco*** come traffico |
| 81st TFW, basi avanzate | **A-10A** | cannone GAU-8 da 30 mm | ***nel gioco*** come traffico |
| 52nd TFW, Spangdahlem | F-4E e **F-4G** «Wild Weasel» | contro i radar | ***nel gioco*** solo come traffico, col modello del Phantom comune; dalla 0.98, in guerra, la soppressione sul Buk di Meiningen, che passa senza sganciare. La base è oltre il bordo ovest |
| JaBoG 41, 43, 49 | Alpha Jet | cannone in contenitore | *fuori* |

**I missili dei caccia** (dossier 30 §3). L'**AIM-9L** Sidewinder (1977) fu il primo infrarosso americano che vedeva un
aereo anche di fronte; l'**AIM-9M**, consegnato dal 1983, resiste meglio ai bengala. L'**AIM-7F** e l'**AIM-7M**
Sparrow, quest'ultimo dal 1982, sono a guida radar semiattiva, come l'R-27R. Lo **Sky Flash** britannico è uno Sparrow
con un cercatore nuovo, sui Phantom dal 1978. — Tutti ***nel gioco*** dalla 0.82.
Le velocità delle schede («Mach 2,5+» per il Sidewinder, «Mach 4» per lo Sparrow) sono massimi senza condizioni: un motore a
razzo dà un incremento sopra la velocità dell'aereo che lancia, circa Mach 2 per tutti e tre, e a Mach 4 lo Sparrow arriva
solo lanciato da un caccia supersonico in quota ([A] per le spinte e i limiti di lancio, *Weapons File* dell'USAF, 1984;
il conto è nel volume 2, §E4.9.3).

### Gli elicotteri

Gli **AH-1S** dell'11° reggimento di cavalleria corazzata, da Sickels presso Fulda, pattugliavano il confine ogni
giorno; con loro gli OH-58 da ricognizione, gli UH-1 da trasporto e i PAH-1 tedeschi anticarro. — ***nel gioco***
come traffico; dalla 0.104 gli AH-1S stanno anche a terra, sui piazzali di Sickels (qui sotto). Il cannone dell'AH-1S
non c'è: il nodo 82 non l'ha fatto, e non è previsto per la 1.0.0.

### Sickels e l'11° reggimento nel 1986

L'**11° reggimento di cavalleria corazzata** (*11th Armored Cavalry Regiment*, «Blackhorse») stava a Fulda dal 1972
alla fine della guerra fredda ([A]: *Stars and Stripes* su Point Alpha). Aveva il comando e il 1° squadrone ai Downs
Barracks di Fulda, il 3° squadrone ai McPheeters Barracks di Bad Hersfeld e il 2° ai Daley Barracks di Bad Kissingen
([M]). Il suo compito era coprire il varco: vedere per primo, ritardare, guadagnare tempo per il V Corpo. Gli
elicotteri del reggimento, il 4° squadrone «Thunderhorse», stavano al campo di **Sickels** (*Sickels Army Airfield*,
o *Fulda Army Airfield*), alla periferia ovest della città: una settantina di macchine fra AH-1 Cobra anticarro,
OH-58 da osservazione e UH-1H da trasporto ([M], la composizione esatta non si è trovata). Ogni giorno qualcuno
volava lungo il confine. La difesa aerea del reggimento era una batteria con Vulcan e Stinger ([B]: «9 Vulcan, 12
Stinger»).

— ***nel gioco***, dalla 0.104.0 («Cavalleria a terra», volume 1, §12.2.8). **Ricostruito con fonte**: il campo nel
catalogo dei luoghi (50,542 N 9,645 E, [M]; la posizione esatta del campo è una lacuna dichiarata dei dossier), la
pista di 1260 m, il reparto e il ruolo, i tipi di elicottero. **Stimato**: la disposizione della base (due piazzali,
tre hangar leggeri, il carburante, le baracche, una famiglia di tipo comune a tutti i campi d'elicotteri americani
del teatro, non la pianta vera); i diciannove elicotteri sui piazzali, una parte dei veri, coi tipi plausibili; un
Vulcan e una squadra Stinger nelle postazioni scavate, una frazione della batteria (STIMA dal dossier 08). **Proposta
di gioco**: l'ora del decollo all'alba e la soglia di quattro elicotteri. I piloti e gli uomini della base non hanno
nome, e il gioco non conta i morti.

### I missili a medio e lungo raggio

- **I-HAWK.** Nel settore le batterie sono **americane e belghe**, non tedesche: i siti di Reiterswiesen, presso Bad
  Kissingen, e di Wildflecken sono del 1-1 ADA americano, Flechtdorf, nel Waldeck, è dei belgi; la Luftwaffe porta i
  suoi HAWK in Assia solo nell'agosto 1990 (dossier 30 §1.2 n. 7, [M]). Più a sud, quelli della 69ª brigata a
  Schweinfurt e Würzburg. — ***nel gioco***, con la catena vera e i missili MIM-23B guidati: la batteria di
  Reiterswiesen, più Wildflecken, Schweinfurt, Kitzingen e Flechtdorf quando la missione accende gli altri siti.
- **Nike Hercules.** Il FlaRakBtl 23 della Luftwaffe, coi siti di Lich, Schöneck, Kemel e Obersayn, dal 1962 e in parte
  fino al 1989; gli americani avevano chiuso l'ultimo battaglione nel febbraio 1985. Un missile grande, guidato a
  comando da terra, che sale fino a **30,5 km** (non 45, come diceva il dossier 04; dossier 30 §1.2 n. 2) e quasi
  cieco in basso. — ***nel gioco*** dalla 0.82: le batterie di Lich, pronta anche in pace, e di Schöneck; Kemel e
  Obersayn no.
- **Patriot.** Il primo battaglione americano in Europa arriva nel gennaio 1985 a Giessen; nel 1986 ci sono quello e
  quello di Hanau, a 80–100 km a sud-ovest di Fulda; a Giebelstadt dal luglio 1987; i Nike tedeschi diventano Patriot
  dal 1987 (dossier 30 §2.3). — ***nel gioco*** dalla 0.82: le batterie di Giessen e di Hanau vedono e sparano; in
  pace è pronta solo quella di Giessen.

### La difesa a corto raggio

| Sistema | Chi, dove | Dal | Stato |
|---|---|---|---|
| **Roland 2** su Marder | reggimento del III Korps a Marburg | Bundeswehr dal 1978 | ***nel gioco*** dalla 0.82: una sezione davanti ad Alsfeld |
| Roland su autocarro, per le basi americane | Luftwaffe, FlaRakGrp 42 | **dal 1987**: nel 1986 non ancora | *fuori*: nel 1986 non c'era, e il gioco ha un anno solo |
| **Gepard**, due cannoni da 35 mm | FlaRgt 2 a Kassel, FlaRgt 5 a Lorch | FlaRgt 5 dal 27/12/1979 | ***nel gioco*** dalla 0.82: un plotone del FlaRgt 2, a Homberg (Efze); il FlaRgt 5 no |
| **Chaparral** e **M163 Vulcan** | 3-61 ADA (3ª corazzata, Büdingen), 1-59 ADA (8ª fanteria, Magonza); forse una batteria dell'11° ACR [B] | Chaparral C dal 1978 | ***nel gioco*** dalla 0.82: Chaparral e Vulcan del 3-61 ADA verso Schlüchtern, Vulcan dell'11° ACR verso Hünfeld; l'1-59 no |
| **Stinger** | squadre dei battaglioni americani | 1981 | ***nel gioco*** dalla 0.82: squadre dell'11° ACR e del 3-61 ADA |
| **Redeye**, «Fliegerfaust 1» | Bundeswehr | 1973–92: i tedeschi nel 1986 hanno il Redeye, non lo Stinger (dossier 30 §1.2 n. 4) | ***nel gioco*** dalla 0.82: due squadre a Homberg (Efze) |
| Rh 202 da 20 mm | Bundeswehr e basi della Luftwaffe | anni '70 | ***nel gioco*** dalla 0.82: due pezzi dell'esercito a Homberg (Efze) |
| **Rapier** | RAF Regiment, sulle basi della RAF Germany | 1974 in Germania | *fuori*: non è nel settore, e la ricerca sul suo motore si è fermata davanti a un filtro di sicurezza (registro dell'8/11/2026) |

Nel gioco il corto raggio sta in posizione dall'allerta in su; in pace è in caserma e non c'è (capitolo 5). In
«Cavalleria a terra», che si vola solo a guerra iniziata, un Vulcan e una squadra Stinger stanno anche a Sickels, solo
in quel volo (qui sopra).

Il Sergeant York, il cannone contraereo americano cancellato nel 1985, non c'è mai stato.

### A terra

Le colonne dell'11° reggimento di cavalleria corazzata, della 3ª corazzata e dell'8ª fanteria: carri **M1**, cingolati
**M2 Bradley** e **M113**, autocarri **M35**. — ***nel gioco***: marciano, guardano e danno l'allarme. Dalla 0.82
rispondono con le armi di reparto (la mitragliatrice M2, il cannone da 25 mm del Bradley, le armi individuali), ma
solo se la colonna è attaccata.

## 7.3 L'URSS e la RDT in Turingia

*Fonte principale: dossier 32, che corregge il catalogo in quattro punti (§0.1). Alla 0.84.0 (nodo 84) le difese amiche
sono nel gioco con le armi vere e la loro catena: la storia è nel capitolo 5, sezione «Dall'altra parte: la difesa aerea del
Patto davanti a Fulda nel 1986»; il comportamento nel volume 1, §10.13, e nel volume 2, §E4.10. Qui gli stati sono aggiornati.*

### Due reti amiche, e un rischio

Sopra la Sosna e sulla strada per il confine si sovrappongono due difese aeree amiche: quella delle truppe sovietiche
(l'8ª armata della Guardia, comando a Nohra) e quella della RDT (dossier 32 §1). Per il Prizrak il pericolo non è di
essere abbattuto per scelta, ma **per errore**: la Sosna sta a 7 km dal Kub di Ohrdruf e a 13 km dall'S-75 della NVA
di Seebergen, sotto gli occhi di un radar metrico che lo vede meglio di qualsiasi radar NATO (dossier 32 §2.1).

**Chi apre il fuoco.** Per l'accordo del 1964 il sistema di servizio della difesa aerea in RDT era guidato dal
comandante del GSVG, e in pace il fuoco su chi violava lo spazio aereo lo autorizzava solo un sovietico, dal posto
comando centrale di **Wünsdorf**; le norme della NVA non prevedevano armi contro aerei civili (dossier 32 §0.1 n. 3,
[M]). È il meccanismo storico che protegge il Prizrak in pace.

### I caccia

| Reparto, base | Aereo | Armi | Stato |
|---|---|---|---|
| 73° IAP della Guardia, Köthen | **MiG-23MLD** | R-24R/T, R-60M, cannone GŠ-23L | ***nel gioco***: coppia di turno; dalla 0.84, dopo razzi e raffica e con l'ordine, gli R-60M e il cannone veri. L'R-24 non c'è |
| 85° IAP della Guardia, Merseburg; 35° Zerbst; 31° e 833° | MiG-23M e ML | R-23 o R-24, R-60 | ***nel gioco*** solo come traffico: Merseburg e Zerbst si addestrano dalla 0.53; quelli di Merseburg volano in pattuglia in crisi dalla 0.97 e di scorta in guerra dalla 0.98. Nessun sito d'allarme li ha, e non sparano. Il 31° e l'833° no |
| 33° IAP, Wittstock | **MiG-29** | R-27R, R-60M o R-73, GŠ-30-1 | il carico è nei dati dalla 0.84, ma nessun sito d'allarme del gioco lo ha: non c'è, e non è previsto per la 1.0.0. Il primo reggimento in RDT, dal gennaio 1986 |
| JG-1 Holzdorf, JG-3 Preschen, JG-7, JG-8 (NVA) | **MiG-21MF e bis** | R-3S, R-13M, R-60, GŠ-23L | ***nel gioco*** (Holzdorf, di turno); dalla 0.84 con gli R-13M e il cannone veri (l'R-3S non c'è); JG-3 passa al MiG-29 nel 1988 |
| 787° IAP, Finow | MiG-25PD | R-40, R-60 | *fuori*: lontano, contro l'SR-71 |
| — | Su-27 | — | *fuori*: nessuno nel GSVG nella finestra |

### Gli altri aerei e gli elicotteri

I **Su-24** dei reggimenti da bombardamento, i **MiG-27** e i **Su-17** dei caccia-bombardieri, gli elicotteri **Mi-24**
di Nohra e della NVA, i **Mi-8** e gli **An-26** da trasporto volano nel cielo del gioco come traffico militare, coi loro
addestramenti (capitolo 4). — ***nel gioco***, coi Mi-24 di Nohra anche di turno: identificano, e le loro armi vere non ci sono (alla 0.104 no). Dalla 0.90 un Su-24M di Brand con l'UPAZ fa da cisterna (capitolo 3). I Mi-8 da guerra elettronica (Mi-8PPA) volano dalla 0.98, col teatro in guerra aperta, e dalla 0.101 disturbano i radar di scoperta (capitolo 4). Restano *fuori* l'A-50 e lo Yak-28PP, per i quali mancano dati con fonte, e i Su-25.

### I missili e i cannoni contraerei

| Sistema | Chi, dove nel 1986 | Date | Stato |
|---|---|---|---|
| **Buk** (SA-11) | 18ª brigata contraerea, **Gotha**, con battaglioni a Gotha-Trügleben, Bad Langensalza, Meiningen, Mühlhausen | **dal 1985**, prima brigata Buk in Germania; prima aveva il Krug (1974–85). La 53ª di Altenburg lo riceve l'1/11/1986 | ***nel gioco*** dalla 0.84: Buk-M1, quattro battaglioni, nelle posizioni del 1988 [B]. I «Krug» di Gotha e di Sondershausen che il gioco aveva restano solo per i nastri di prima |
| **Kub** (SA-6) | 915° reggimento della 39ª motorizzata, **Ohrdruf**; 901° Naumburg; 1075° Weimar | dotazioni del 1990, ritenute uguali nel 1986 [B] | ***nel gioco*** dalla 0.84 col missile vero (Kub-M3): Ohrdruf, Weimar, Naumburg e, della NVA, il FRR-4 di Erfurt (col Kub per tutto il 1986, [A]) |
| **Osa** (SA-8) | 286° reggimento della Guardia, Halle; reggimenti della NVA | la NVA ne riceve 41 fra il 1981 e il 1985 | ***nel gioco*** dalla 0.84 (Osa-AKM, Halle) |
| **Krug** (SA-4) | NVA, FRR-3 di Hohenmölsen, su due battaglioni [A]; brigate di fronte lontane | — | ***nel gioco*** dalla 0.84 (Krug-M1, Hohenmölsen) |
| **Strela-10** e **Strela-1** | batterie dei reggimenti carri e motorizzati | — | ***nel gioco*** dalla 0.84 lo Strela-10M2; lo Strela-1 no |
| **Spalleggiabili**: Strela-2M, Strela-3, Igla-1, Igla | plotoni dei battaglioni; la NVA ha anche l'Igla-1 | — | ***nel gioco*** dalla 0.84 Strela-2M, Strela-3 e Igla-1; l'Igla no |
| **ZSU-23-4 Shilka**, ZU-23-2 | batterie dei reggimenti; NVA | — | ***nel gioco*** dalla 0.84; le ZU-23-2 solo in guerra |
| **S-75M Volkhov** (SA-2) | NVA, **FRR-51** «Werner Lamberz» di Sprötau, coi battaglioni FRA-511 Dietersdorf, 512 Blankenburg presso Bad Langensalza, 513 Seebergen, 514 Remda | i nomi 5121–5125 e la 51ª brigata sono dell'1/12/1988 | ***nel gioco*** dalla 0.84: quattro battaglioni, due in servizio in pace |
| S-200 e S-75 di Eckolstädt | NVA | **mai operativi**: previsti per l'1/12/1990 | *fuori* |
| S-125, S-200, S-300 | attorno a Berlino e sulla costa | in Turingia, nel 1986, nessuno | *fuori* |

Lo Shilka della NVA e gli spalleggiabili vecchi non hanno IFF: sono i più pericolosi per un aereo amico (dossier 32 §1).

### I radar

I radar della rete orientale, con le compagnie radar della NVA di Steinheid, Breitungen, Kreuzebra e Lehesten e quella
sovietica di Alperstedt: il **P-18** metrico, che vede la forma e non il rivestimento, il **P-19** per la bassa quota, il
**P-37** per la guida dei caccia (dossier 32 §2.4; dossier 13 §5). — ***nel gioco***. I radar di tiro **1S91** del Kub e
**1S32** del Krug; il **Sapfir-23** del MiG-23 e quello del MiG-21. — ***nel gioco***. Dalla 0.84 anche il P-40, il PRV-13, i
radar dell'S-75, del Buk, dell'Osa, della Shilka e dello Strela-10 (dossier 32 §9.1). — ***nel gioco***.

### L'identificazione

Nel 1986 in RDT convivono due IFF che non si parlano (dossier 32 §7):
- il **Kremniy-2** e **2M**, il vecchio, con dodici coppie di filtri cambiati a mano ogni poche ore; ce l'hanno i MiG-21
  e i MiG-23 meno recenti, i radar P-18 della NVA, i Kub, gli Osa e gli Strela-10. In alcuni complessi missilistici
  una risposta giusta **bloccava il circuito di lancio**;
- il **Parol'**, nelle forze sovietiche dal 1977, cifrato; nella NVA arriva solo alla fine degli anni '80.

Il Prizrak porta **solo il Parol'** (scelta dell'utente dell'8/11/2026). Quindi la NVA, muta, lo vede come ignoto e
chiede a Wünsdorf; Wünsdorf, che sa della sortita ma non di che cosa sia, nega il fuoco. Il rischio vero resta nelle armi
senza IFF e negli errori. Nel gioco oggi c'è la risposta col codice del giorno e, dalla 0.84.1, lo scambio dei segnali d'intercettazione al posto del rollio d'ala (volume 1, capitolo
12, §12.1.1) e, dalla 0.78, l'interrogazione col tasto `/`, che emette e a cui risponde solo chi ha il Parol' (volume 1, capitolo 9, §9.14.6); la catena con Wünsdorf e il blocco del lancio sono ***nel gioco***
dalla 0.84 (volume 1, §10.13). L'**IFF PERICOLO** c'è dalla 0.80, e dalla 0.84 sta dentro la catena: chi interroga col Parol' non spara, Wünsdorf avvia il soccorso,
e ogni risposta si può contare dall'altra parte.

### A terra

Le colonne della 39ª motorizzata della Guardia, della 79ª corazzata della Guardia e della 4ª motorizzata della NVA:
carri **T-72**, cingolati **BMP**, autocarri **Ural**. — ***nel gioco***. Dalla 0.84, in crisi e in guerra, ogni colonna del Patto porta uno Strela-2M e una Shilka, che fuori dal piano
della sortita decidono a vista (volume 1, §10.13).

## Che cosa non c'è ancora

- Le armi e la reazione della NATO ci sono dalla 0.82 (capitolo 5), le contromisure dalla 0.83 (qui sopra, §7.1). Le difese
  e gli aerei del Patto non lanciano contromisure loro.
- Della difesa amica: i Mi-24 di confine armati, un sito d'allarme di MiG-29, gli R-24 e gli R-3S. Non sono previsti per
  la 1.0.0. I caccia del Patto contro un intruso della NATO ci sono dalla 0.84.1 (sparano solo con l'ordine, cioè in
  guerra); il disturbo amico dalla 0.101, col teatro in guerra aperta (capitolo 4).
- Non ci saranno: Kh-23, Kh-25, Kh-27PS e le armi a comando, la KAB-1500TK, le cassette, l'R-27T e l'R-24 nelle baie. La
  Kh-29L resta fuori dal carico. Il rifornimento in volo, escluso l'8/11/2026, è stato riaperto il 10/11/2026 e c'è dalla
  0.90 (capitolo 3; volume 1, capitolo 16).
- Gli anni diversi dal 1986: il gioco ha un anno solo, e la difesa cambia molto nella finestra (capitolo 5).
