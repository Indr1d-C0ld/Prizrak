# Formato delle armi (`data/armi/<nome>.toml`) e della vulnerabilità (`data/danni/<nome>.toml`)

Letti dal motore (`engine/nucleo/armi`): punto materiale a 3 gradi di libertà con resistenza per Mach, freno, spinta a fasi e guida.
Unità SI; angoli in gradi; un file per arma o per proietto. Ogni valore con la fonte e la confidenza [A]/[M]/[B] nei commenti; i valori
di gioco si scrivono STIMA o PROPOSTA DI GIOCO. `DatiArma::carica` controlla tipi, campi e testi ammessi: un file sbagliato ferma il
caricamento con la riga e la chiave.

Dal nodo 73 (0.73.0) il formato è per **famiglie con parametri comuni**. Le chiavi vengono dallo schema del dossier 29 §2. Cinque tipi
per il motore:

| `tipo` | Che cosa | Sezioni proprie |
|---|---|---|
| `bomba` | bomba a caduta libera | — |
| `frenata` | bomba col paracadute o col freno (anche la BetAB-500ShP) | `[frenata]`, obbligatoria |
| `bomba_guidata` | KAB | `[guida]`, `[finestra]` facoltativa |
| `missile` | aria-aria, aria-terra, superficie-aria | `[[fasi]]`, `[guida]` |
| `proietto` | colpo di cannone | `v0_m_s` |

## Identità e ingombro

Letti e controllati; li usano il carico, le baie e la regola delle date vere (nodo 75).

```toml
nome = "KAB-500L"
tipo = "bomba_guidata"
famiglia = "kab"                 # cannone, aria_aria, kab, kh, uso_generale, frenata, antipista, incendiaria, combustibile_aria,
                                 # speciale, superficie_aria. Le cassette sono fuori dal lotto (registro del 07 §7): «cassetta» non si accetta
data_servizio = "1975"           # «1975» o «1984-04-14»: dal giorno (o dall'anno) in cui è in servizio; fra 1940 e 1995
apertura_m = 0.75                # alette o ali
ripiegabile = false
lanciatore = "eiettore_bombe"    # eiettore_bombe, eiettore_missili, trapezio_rotaia, fisso, cannone; dal nodo 82 anche rotaia, tubo, spalla
attacchi_mm = 500                # 250 o 500
per_baia = "B2"                  # B (principale) o L (laterale) e quante: B2, B3, L1
fuori_dal_carico = "perché"      # facoltativo: l'arma resta nei dati ma la schermata del carico non la offre (la Kh-29L, dal nodo 77)
```

## Massa, misure, resistenza, spinta

```toml
massa_kg = 635.0                 # al lancio
massa_vuota_kg = 446.0           # a motore esaurito; senza, uguale alla massa
diametro_m = 0.37                # per l'area di riferimento π·d²/4
lunghezza_m = 5.03
cd_mach = [0.0, 0.8, 1.0, 1.2, 2.0, 3.0]   # Cd per Mach, sull'area di riferimento
cd = [0.30, 0.32, 0.55, 0.50, 0.38, 0.30]
cd_motore_acceso = -0.12         # facoltativo: si somma al Cd finché il motore spinge (dossier 29 §2: da −0,10 a −0,15, STIMA)
ritardo_accensione_s = 0.3       # facoltativo: i missili espulsi si accendono sotto l'aereo; le fasi contano da qui
v_lancio_m_s = 640.0             # facoltativo, dal nodo 82: la velocità che dà il lanciatore (la rotaia, il tubo, o il booster che si stacca:
                                 # il Nike Hercules vola col secondo stadio solo, che parte a Mach 1,9). 0: lo decide chi lancia
fumo = "visibile"                # facoltativo, dal nodo 82: visibile o ridotto. Il motore a fumo ridotto non lascia scia (AIM-9M)
[[fasi]]                         # spinta a fasi; la massa cala in modo lineare su tutta la combustione
durata_s = 5.0
spinta_n = 95000.0
tempo_volo_max_s = 6.0           # alla radice per chi non ha [guida] (i proietti): poi è perso
```

## Frenata

Il freno si apre fra `apertura_s` e `apertura_s + piena_s` dopo lo sgancio (crescita lineare dell'area efficace, STIMA del motore) e
aggiunge `½·ρ·v²·cd·area` alla resistenza del corpo.

```toml
[frenata]
tipo = "paracadute"              # paracadute, freno
area_m2 = 6.0                    # area della calotta
cd = 0.62                        # sull'area della calotta
apertura_s = 1.2                 # quando comincia ad aprirsi
piena_s = 0.6                    # quanto ci mette ad aprirsi del tutto
leader_m = 5.0                   # facoltativo: il «leader» della ShL sul cavo, per la spoletta a quota
p_mancata = 0.0                  # facoltativo: probabilità che non si apra, dal seme dell'ordigno (PROPOSTA DI GIOCO)
```

## Guida

Guidano `sar`, `laser` e `comando`, con la navigazione proporzionale di oggi; dal nodo 77 `tv` e `antiradar`, e dal nodo 81 `ir`, **solo col
riferimento** che dà chi le lancia (il punto del cercatore TV, il radar sentito, il bersaglio che il cercatore infrarosso tiene: `app/guidate.*`,
`app/aria_aria.*`); senza riferimento vanno dritte. Dal nodo 82 guidano allo stesso modo anche `comando_vista` e `comando_sar`, le guide a
comando sulla linea di vista: il riferimento vale finché chi punta tiene il bersaglio (l'operatore con l'ottica, il radar d'inseguimento), e
quando lo perde il missile va dritto, cioè è perso (`app/nato.*`). È una linea di vista semplice, al livello di gioco del piano 07 §2: la stessa
navigazione proporzionale, nessuna legge di guida più fine. Restano **lette e controllate, senza comportamento**: `banderuola` e `[[stadi]]`
(chi ha un booster che si stacca usa `v_lancio_m_s`). I cercatori dei missili aria-aria del Prizrak, il trapezio e l'eiettore hanno i loro numeri
in `data/sensori/aria_aria.toml`; i cercatori infrarossi della NATO, i sistemi e i reparti in `data/scenari/nato_fulda.toml`.

```toml
[guida]
tipo = "sar"                     # sar, laser, comando; col riferimento: tv, antiradar, ir, comando_vista, comando_sar; solo letta: banderuola
navigazione = 4.0                # costante N' della navigazione proporzionale
g_max = 20.0                     # fattore di carico massimo di manovra
finezza_max = 2.0                # facoltativo: portanza su resistenza massima, la portanza costa resistenza indotta
cercatore_cono_deg = 45.0        # semi-angolo entro cui il cercatore vede il bersaglio o la macchia laser
ritardo_guida_s = 0.5            # dopo il lancio o lo sgancio, prima di guidare
portata_min_m = 1500.0
portata_max_m = 40000.0
quota_min_m = 60.0
quota_max_m = 17700.0
tempo_volo_max_s = 80.0          # poi si autodistrugge o cade
# solo lette e controllate (dossier 29 §2, 30 §10.2, 32 §10)
aggancio = "prima"               # prima o dopo il lancio
distanza_aggancio_m = 6000.0
luce_min_lux = 50.0              # cercatori televisivi
inseguimento_deg_s = 60.0        # velocità d'inseguimento del cercatore
memoria_s = 15.0                 # antiradar: quanto ricorda un radar spento; dal nodo 82, semiattivi: quanto regge senza illuminazione (AIM-7M)
aspetto = "ogni"                 # dal nodo 82, infrarossi: ogni (ogni aspetto) o coda (aggancia solo da dietro: Redeye)
avvio_s = 5.0                    # dal nodo 82: raffreddamento e giroscopio prima di poter agganciare (Stinger): solo letto, sta nel tempo di reazione
inganno = ["bengala", "sole"]    # dal nodo 82, un DATO: che cosa lo ingannerebbe. bengala, chaff, disturbo, fumo, sole. Dalla 0.83 le contromisure ci sono (data/sensori/contromisure.toml): la classe del cercatore e chi punta il disturbo stanno lì, per arma
emette = "illuminazione"         # illuminazione, comando, collegamento: entra nella firma (nodo 77)
illuminatore = "caccia"          # terra, caccia, aereo: chi illumina il bersaglio per la semiattiva
operatore = "ottico"             # ottico, radar, flir: chi tiene il bersaglio per la guida a comando (obbligatorio per comando_vista e comando_sar,
                                 # oppure illuminatore)
[[stadi]]                        # solo letti: gli stadi che si staccano (Nike Hercules: il booster, che il motore non fa volare)
massa_kg = 2000.0
separa_s = 3.4
```

## Finestra di sgancio (bombe guidate)

```toml
[finestra]                       # kab500l.toml dice come misurarla
caduta_s = [14.0, 20.0]          # tempo di caduta senza guida
corto_m = [-2000.0, -2750.0]     # quanto prima del punto balistico, in metri dell'indice di sgancio
lungo_m = [1000.0, 1000.0]       # quanto dopo
laterale_m = [750.0, 1400.0]     # quanto di lato
balistico_m = 50.0               # senza guida
velocita_m_s = 222.0             # al suolo, quella della misura: più piano la finestra si stringe
```

## Testata e spoletta

`massa_esplosivo_kg` è il TNT equivalente per lo scoppio (dossier 16 §2.2), quello che usa il danno; le masse vere vanno nelle chiavi
`massa_testata_kg`, `esplosivo_kg` e `involucro_kg` per il nodo 74. L'effetto sul bersaglio non lo decide il motore balistico.

Dal nodo 74 (regola `effetti_074`, `nucleo/testate.hpp`, volume 2 capitolo E1) le schegge vengono da `esplosivo_kg` e `involucro_kg` (Gurney e
Mott). Tre chiavi facoltative: `re`, la RE dell'esplosivo (se c'è, il TNT dello scoppio è esplosivo·RE·Fisher e `massa_esplosivo_kg` resta per i
nastri di prima; se manca, la RE si ricava da `massa_esplosivo_kg`, che non cambia); `gurney_km_s`, il √(2E) di Gurney (di serie 2,44, il TNT; da
2,6 in su Mott usa il B della Composizione B); `parete_mm`, lo spessore dell'involucro (di serie il 4% del diametro, l'8% per le penetranti, il
15% per i proietti: STIMA). Per le incendiarie conta `massa_testata_kg` (il riempimento), per il combustibile-aria `esplosivo_kg` (il combustibile,
che fa la nube).

```toml
[testata]
tipo = "frammentazione"          # frammentazione, scoppio, penetrante, barre, carica_cava, incendiaria, combustibile_aria, illuminante,
                                 # fotografica, perforante, inerte
massa_esplosivo_kg = 30.0        # TNT equivalente
massa_testata_kg = 74.0          # facoltativo
esplosivo_kg = 36.0              # facoltativo: l'esplosivo vero
involucro_kg = 38.0              # facoltativo
re = 1.1                         # facoltativo, dal nodo 74
gurney_km_s = 2.70               # facoltativo, dal nodo 74
parete_mm = 9.0                  # facoltativo, dal nodo 74
spoletta = "prossimita"          # della 0.72: vale se manca [spoletta]
raggio_spoletta_m = 15.0         # della 0.72

[spoletta]                       # dalla 0.73; se manca, quella di [testata], armata dopo ritardo_guida_s
tipo = "ritardo"                 # impatto, ritardo, prossimita, quota
ritardo_s = 0.05                 # ritardo: dal primo contatto
armamento_s = 1.5                # prima, al contatto è inerte
armamento_m = 150.0              # i proietti: metri di volo prima d'armarsi
autodistruzione_s = 25.0         # armata e ancora in volo: scoppia in aria
raggio_m = 15.0                  # prossimità: entro questa distanza dal bersaglio
quota_m = 4.0                    # quota: a quest'altezza sul suolo (o al leader della frenata che tocca)
modi = ["istantanea", "ritardata"]   # i modi che il pilota sceglie (cabina, nodo 75): istantanea, ritardata, ritardo_assalto, sopra_suolo

[penetrazione]
naso_n = 0.8                     # coefficiente d'ogiva N di Young (dossier 16 §2.9): 0,76 a 1,5 calibri, 0,80 a 2, 0,86 a 3
```

**Che cosa fa il motore al contatto** (dalla 0.73): con la spoletta non armata l'ordigno è **inerte**; a impatto, prossimità o quota
scoppia nel punto toccato (il tetto, la parete, il suolo, l'acqua); a **ritardo** entra: nel suolo per il percorso di Young con la
penetrabilità della cella, in acqua fino al fondo, nel tetto o nella parete per il loro strato e poi dentro il corpo, fino al pavimento e
sotto. Lo scoppio è dove arriva quando la spoletta scatta; l'ordigno resta fermo lì fino ad allora.

## Proietti

```toml
nome = "OFZ-30-GSh"
tipo = "proietto"
famiglia = "cannone"
massa_kg = 0.39
diametro_m = 0.030
v0_m_s = 870.0                   # alla bocca, senza la velocità dell'aereo
tracciante_s = 0.0               # facoltativo: secondi di tracciante
tempo_volo_max_s = 12.0
cd_mach = […]
cd = […]
[spoletta]
tipo = "ritardo"
ritardo_s = 0.0005
armamento_m = 150.0
```

## Cannoni della NATO (nodo 82)

Un file con `tipo = "cannone"` non è un'arma del formato comune (`Armeria` e `DatiArma::carica` lo saltano, come `gsh301.toml`). Quelli della NATO
hanno il formato del nodo 79 ridotto a ciò che serve a chi spara dal mondo; li legge `app/nato.cpp` (`DatiCannoneNato`).

```toml
nome = "M61A1"
tipo = "cannone"
proietto = "m56a3"               # il file del proietto, del formato comune
[raffica]
cadenza_colpi_min = 6000.0
raffica_colpi = 60               # quanti colpi per raffica (per canna)
avvio_s = 0.4                    # il rotore che prende i giri
fra_raffiche_s = 2.0
[dotazione]
colpi = 940                      # pronti (per un caccia la dotazione vera sta nel carico di data/scenari/nato_fulda.toml)
riserva = 0
ricarica_s = 1500.0
[dispersione]
cerchio_80_mrad = 8.0            # il diametro del cerchio con l'80% dei colpi
[tiro]
portata_utile_m = 900.0
canne = 1                        # il Gepard ne ha due
[nuvola]                         # solo per le armi individuali (mg3.toml): niente proietti, una probabilità per passaggio (30 §6.2, PROPOSTA DI GIOCO)
p_colpo_passaggio = 0.03
velocita_rif_m_s = 100.0
distanza_rif_m = 100.0
```

## Fonti

`fonti = [...]` elenca le fonti dell'arma. Scritta in fondo al file finisce dentro l'ultima sezione (per esempio `[spoletta]`):
il motore non la legge in nessuna delle due posizioni.

## Valori della 0.72

`[prima_della_073]` tiene i valori con cui l'arma volava fino alla 0.72 (`massa_kg`, `massa_vuota_kg`, la tabella `[prima_della_073.finestra]`).
Li usa il motore quando la regola `balistica_073` è spenta, cioè per i nastri di prima.

## Valori della 0.76

`cd_prima_della_077 = […]`, accanto a `cd` e sugli stessi `cd_mach`, tiene la resistenza con cui l'arma cadeva fino alla 0.76, dove il nodo 77
l'ha tarata (Kh-29T, Kh-29L, Kh-58). Fino alla 0.76 quelle armi si potevano solo gettare inerti: la tabella serve al getto d'emergenza quando la
regola `guidate_077` è spenta, cioè per i nastri di prima.

## Vulnerabilità (`data/danni/<nome>.toml`)

Per un bersaglio (il Prizrak, o un modello del sito per ruolo): probabilità di distruzione o di danno in funzione della
distanza di passaggio o d'impatto, per tipo di testata, come tabelle.

```toml
nome = "Prizrak"
[[contro]]
testata = "frammentazione"
distanza_m = [0.0, 5.0, 10.0, 15.0, 20.0, 30.0]
p_distruzione = [0.95, 0.85, 0.55, 0.30, 0.12, 0.0]
p_danno = [1.0, 1.0, 0.95, 0.8, 0.5, 0.15]   # danno che non abbatte (per ora: firma e manovra peggiori)
```

Per i modelli del sito, la vulnerabilità sta in `data/danni/sito_ihawk.toml` con una sezione per ruolo
(`[ruoli.hpi]`, `[ruoli.par]`, …) e le stesse tabelle.

## Il cannone (0.79)

`gsh301.toml` non è un file d'arma di questo formato: ha `tipo = "cannone"` e descrive il GSh-301 (cadenza, modi, calore, dispersione, guasti,
montaggio, mira, sportello, firma, effetti di gioco). Lo legge `app/cannone.cpp` (`DatiCannone::carica`); chi scorre la cartella lo salta con
`file_di_cannone` (`nucleo/armi.hpp`). I suoi proietti sono i quattro file `ofz30gsh`, `ofzt30gsh`, `br30gsh`, `bt30gsh`, che restano del formato comune.
