# E4 — Difesa aerea NATO e IA

*Riferimenti: dossier 04 (§2.3, §2.13, §3.1, §4.1, §4.4–§4.6, §6.4), 05, 06 (§6.1, §8.1), 11 (§3), 13 (§4.2, §8.2,
§8.5), 23 (§1.8, §2.6, §3.7–§3.17, §4.1–§4.8, §6.7–§6.14, §8.1–§8.4), 26; progetto `docs/06_progetto_mondo_vivo.md`
§3 e §8, piano armi `docs/07_progetto_armi_e_balistica.md` §3–§4; codice in `engine/app/`: `traffico_aereo.*`,
`voli_vivi.*`, `quadro_radar.*`, `controllore.*`, `caccia.*`, `difesa.*`, `awacs.hpp`, `volo_awacs.cpp`, `colonne.*`,
`prove.*`, `autenticazione.*`, `regole.*`, `stato_teatro.*`, `radio.*`, e il collegamento in `volo_prova.cpp` e
`volo_radio.cpp`; `engine/nucleo/src/radar.cpp` per i punti di contatto; dati in `data/scenari/slice_fulda.toml`,
`colonne_fulda.toml`, `data/traffico_aereo/` (`rete.toml`, `militari.toml`, `radio.toml`), `data/siti/`,
`data/sensori/awacs.toml`, `data/radar/`.*

*Il volume 1 (capitolo 10, e capitolo 12, §12.1.1, §12.1.2 e §12.1.5) dice al giocatore chi lo guarda e che cosa fa.
Qui c'è come lo decide il codice: chi guarda, quando, con quali soglie e tempi, e con quale caso. La fisica dei sensori
sta altrove e qui si cita per sigla: equazione radar e probabilità di scoperta in C1, propagazione e clutter in C2,
firma radar in C3, vista e scie in C4, guerra elettronica e SPO-15 in C5, il MIM-23B come arma in D1, il danno in E1.*

## E4.1 Cosa simula

Il teatro di Fulda del 1986 visto da chi deve accorgersi del Prizrak: un cielo pieno di voli che hanno un piano e un
codice, i radar che ne fanno tracce, i centri che le fondono e le confrontano coi piani, le persone che guardano i
quadri, i caccia d'allarme che si alzano per una traccia che nessuno sa dire chi sia, le batterie I-HAWK con la loro
catena, chi ascolta e chi guarda il cielo da terra, e dopo il volo chi ha in mano una prova e che cosa ne fa. Nessuno ha
un cursore sul Prizrak: ognuno decide su quel che il suo sensore gli ha dato, con i suoi errori.

## E4.2 Stato

*Nel gioco, versione 0.73.1, all'8/11/2026.* I pezzi sono entrati in quest'ordine:

| Nodo | Versione | Che cosa |
|---|---|---|
| 4 e 5 | 0.4.0, 0.5.0 | Batteria I-HAWK della slice, catena d'ingaggio, MIM-23B, SPO-15 |
| 21, 24, 25, 27, 28 | 0.21.0–0.28.0 | Altri siti del teatro, colonne, centro di Lauda (MCC), Lauda nel mondo, batterie che si spostano fra le sortite |
| 36, 40 | 0.36.0, 0.40.0 | Occhi delle batterie (modello di Andrews), occhi delle colonne NATO |
| 48–52 | 0.48.0–0.52.0 | Calendario civile, quadri radar, controllori, fasi e imprevisti, voli vivi, radio |
| 53–55 | 0.53.0–0.55.0 | Voli militari, caccia d'allarme delle due parti, SAM dell'est, prove, tensione, pace e guerra |
| 57 | 0.57.0 | Autenticazione con i nostri, corridoi e vie sicure, Parol' |
| 72 | 0.72.0 | E-3 col suo radar, orbite di crisi e di guerra |
| — | 0.72.6 | Radar veri degli F-4 d'allarme (APQ-120, AWG-12), luci di navigazione viste dai civili, l'ascoltatore scrive che cosa ha sentito |
| — | 0.73.1 | Un radar distrutto non informa più centro e catena; una bomba nella RDT non libera le armi NATO, entro 10 km dal confine accende l'allerta (regola `correzioni_0731`) |

**Le armi di chi vi intercetta sono astratte.** Nessun caccia ha oggi un'arma vera. I caccia NATO non sparano mai, né
in pace né in guerra (*weapons hold*, `caccia.cpp:532`). I caccia del Patto sparano con un **colpo astratto**: una
raffica è una probabilità, senza proietti né balistica (§E4.3.7). I SAM dell'est hanno un **missile astratto**: un tempo
di volo e una probabilità (§E4.3.8). Solo il MIM-23B delle batterie I-HAWK vola davvero, con la balistica e la guida di
D1.

*In arrivo.* Il **nodo 82** del programma armi (versione 0.82.0; l'ordine dei nodi è in `docs/08_progetto_puntamento_e_cannone.md` §8)
**sostituirà il missile astratto dei caccia e porterà armi e dottrine vere** (il piano armi, §3, attribuisce il missile
astratto con `p_colpo` = 0,4 ai caccia NATO, ma nel codice quei campi sono dei SAM dell'est, `caccia.hpp:40`, e i caccia
NATO oggi non sparano affatto): caccia NATO con AIM-9 e AIM-7 veri e
cannone, difese a corto raggio, dottrine, regole d'ingaggio per livello di tensione, collegamenti di comando. Dipende
dai nodi 73 (balistica comune) e 74 (effetti e danno) e dal dossier di ricerca A2 sulle armi e la dottrina NATO del 1986.
Dopo di lui il nodo 83 porterà le contromisure e il nodo 84 le armi vere dell'altra parte: SAM e caccia sovietici e
della RDT, IFF e rischio di fuoco amico. Fino ad allora vale quel che è scritto qui.

*Concept* (`docs/06_progetto_mondo_vivo.md` §3.3): controllori con settori e stanchezza; un illuminatore che si aggancia
all'aereo sbagliato; un aereo civile colpito per errore da un'arma a ricerca; caccia in pattuglia (CAP).

## E4.3 Il modello

**Che cosa gira e quando.** Il volo avanza a 60 passi al secondo; quasi tutte le menti decidono una volta al secondo.

| Che cosa | Ritmo | Dove |
|---|---|---|
| Radar della difesa, dei civili, dell'E-3, dei caccia; HPI | ogni passo (il fascio passa sul bersaglio) | `nucleo/src/radar.cpp`, `Radar::passo` |
| Catena delle batterie, centro di Lauda, missili HAWK | ogni passo | `DifesaAerea::passo` |
| Ascoltatori ESM | 1 Hz | `DifesaAerea::ascolta` |
| Occhi delle batterie; occhi delle colonne | 1 Hz (passi 0 e 30 del secondo) | `osserva`, `osserva_colonne` |
| Quadri, controllori, sospetti ai caccia, autenticazione, prove | 1 Hz | `VoloProva::quadri_passo` |
| Caccia e SAM dell'est in volo | ogni passo | `ReazioneAerea::passo` |

**Determinismo.** Ogni estrazione viene da un generatore a contatore (un mescolamento a 64 bit del seme dello scenario,
1986, con gli indici di chi estrae: numero della traccia, secondo, sito): il risultato non dipende dall'ordine di
calcolo, e lo stesso volo dà la stessa storia. Il calendario non va sul nastro: si rigenera dal seme e dal giorno.

**Chi sa che cosa.** Ogni traccia porta l'identità vera del bersaglio (`id_vero`; il Prizrak è 1, i voli 1000 + coda,
gli echi falsi un numero negativo), ma nessuna mente la usa per decidere: serve al debriefing, al replay, alle prove e
a sapere che cosa c'è da vedere quando un caccia arriva sul punto. Le eccezioni sono dette nei Limiti (§E4.6).

### E4.3.1 Il calendario civile

`CalendarioAereo::genera(giorno, seme, scala, imprevisti, sotto_minimi, militari)` costruisce un giorno intero, più la
coda di ieri e l'inizio di domani, prima del volo. Un volo sul piano non ha stato: dove sta è una funzione dell'ora,
su pochi segmenti (rullaggio, corsa, salita, crociera, discesa, finale a 3°, corsa, rullaggio). Il volume 1, capitolo 12, §12.1.5,
dice che cosa c'è nel cielo; qui le regole.

**Quanti voli.** I servizi con un orario vero (corridoio, Francoforte, 1983) volano sempre. Quelli con `quanti` si
distribuiscono sul profilo orario: per un servizio con `quanti` voli al giorno feriale,

```
N = quanti · f_giorno · f_charter,   f_giorno = 0,8 il sabato, 0,7 la domenica, 1 nei feriali, per la regola VOLI CIVILI
                                     f_charter = 1,3 d'estate (giorni 151–274), 0,6 altrimenti, solo per i charter
```

la parte intera più un volo con probabilità uguale alla parte frazionaria; gli orari cadono sulla cumulata del profilo
orario `profilo` (24 pesi), uno per ogni n-esimo di essa più un caso. I servizi «feriali» non volano il sabato e la
domenica; quelli «tutti meno il sabato» non volano il sabato.

**Chi li vola.** Per ogni partenza si cerca un aereo della stessa compagnia e di un tipo ammesso, che sia già lì e sia
pronto entro 20 minuti (`ATTESA_MAX_S`, STIMA); se no nasce una coda nuova. Così l'arrivo di una tratta è la partenza
della seguente:

```
ritardo = max(ritardo proprio, pronto − partenza)          pronto = arrivo + scalo · (1 − assorbe) + fermo
ritardo proprio = 0 con probabilità 0,92;  U · 45 min con probabilità 0,08 (U uniforme in [0, 1))
```

**La pista.** Un decollo ogni 75 s e un arrivo ogni 90 s ai grandi aeroporti, ogni 150 s agli altri (`prenota`, STIMA):
chi non ha il posto aspetta al punto d'attesa o in pila. Ai grandi la pila dura 0 minuti col 70%, 5–10 col 25%, 15–30
col 5%.

**Gli imprevisti** (`genera_giorno`, `traffico_aereo.cpp:994–1081`). Ognuno si estrae una volta per volo, moltiplicato
per la regola IMPREVISTI DEI VOLI (x); un volo ne ha al massimo uno in volo, nell'ordine di gravità:

| Imprevisto | Probabilità | Effetto |
|---|---|---|
| Non operato | 0,01 · x | il volo non c'è |
| Guasto a terra | 0,025 · x | +30–120 min di ritardo |
| Motore spento | 2·10⁻⁵ · x per ora di blocco | torna all'aeroporto di partenza 5–15 min dopo il decollo; l'aereo resta fermo |
| Rientro | 3·10⁻⁴ · x | come sopra; fuori servizio 1–2 h |
| Malato a bordo | 1·10⁻⁴ · x | all'alternato, a metà volo |
| Uccello | 5·10⁻⁴ · x | ispezione all'arrivo, fuori servizio 1–3 h |
| Radio persa | 5·10⁻⁴ · x | niente cambia: piano e quota restano |
| Riattaccata | 0,004 · x | risale e riprova, +10–15 min |
| Sotto i minimi | dal meteo dell'aeroporto | 10–30 min in pila, poi l'alternato |

Chi ha un'emergenza mette 7700 sul transponder; chi è finito all'alternato torna a vuoto col nominativo 9xxx.

**Separazione in crociera** (`separa_livelli`). Ogni 30 s del giorno, due voli civili in crociera sopra i 1500 m, a
meno di 12 km e meno di 0,95 · 1000 ft (2000 sopra FL290) l'uno dall'altro: il secondo sale di due livelli, se la salita
resta da aereo di linea. Le salite e le discese le separa il controllore in volo (§E4.3.5).

**Il transponder.** Ogni volo ha un codice in ottale per compagnia e rotta (STIMA), 7000 l'aviazione generale. Lo 0,5%
ha il transponder guasto e l'ha annunciato (`transponder_guasto`): non risponde, e per la difesa non è un problema
(`annunciato`, §E4.3.4).

### E4.3.2 I voli militari in pace

`genera_militari` (`traffico_aereo.cpp:1355`) legge le missioni di `militari.toml`: quattro generi (`area`, `confine`,
`orbita`, `trasferta`), con basi, tipi, ore, giorni e quantità.

```
formazioni oggi = formazioni · VOLI MILITARI · autunno / numero di basi     autunno = 1,25 dal 1/9 al 31/10, se no 1
```

per ogni base che oggi vola (probabilità `turno`, di serie 1: i reggimenti sovietici volano a giorni alterni con 0,55).
Le partenze si distribuiscono fra le due ore della missione; d'inverno (prima del 1/4 e dopo il 31/10) valgono le ore
invernali, se ci sono; d'estate (maggio–ottobre), per le missioni con la pausa, chi cadrebbe fra le 11:00 e le 13:30
parte dopo le 13:30. Il gregario vola lo stesso piano, `scarto_s` dopo e `lato_m` di fianco. I codici: NATO OAT
7500–7577; il Patto un codice suo, che risponde solo agli interrogatori sovietici (§E4.3.4).

**Il guasto in volo** (`abort_militare`): 2% delle sortite, per la regola IMPREVISTI (`P_ABORT`,
`traffico_aereo.cpp:1409`), fra il 30% e il 70% del volo: risale, va dritto alla sua base col gregario dietro, 7700. Se
il guasto di un militare NATO comincia a meno di 150 km dal Prizrak, la difesa va in **allerta da fuori**
(`volo_prova.cpp:2719`, §E4.3.13).

*Tabella scritta a mano da `data/traffico_aereo/militari.toml` (0.72.6), missioni.*

| Missione | Genere | Basi | Tipi | Formazioni/giorno | Ore | Giorni | Turno | Aerei |
|---|---|---|---|---|---|---|---|---|
| BASSO_F16 | area | Hahn, Ramstein | F-16 | 6 | 9–16 | feriali | 1 | 2 |
| BASSO_TORNADO | area | Nörvenich, Büchel | Tornado | 5 | 9–16 | feriali | 1 | 2 |
| BASSO_F4 | area | Pferdsfeld, Spangdahlem | F-4 | 4 | 9–16 | feriali | 1 | 2 |
| A10 | area | Sembach | A-10 | 3 | 9–16 | feriali | 1 | 2 |
| CONFINE_USA | confine | Sickels | AH-1, OH-58 | 12 | 0–24 | tutti | 1 | 2 |
| BGS | confine | Fuldatal | UH-1 | 0,5 | 8–16 | feriali | 1 | 1 |
| HEERESFLIEGER | area | Fritzlar | PAH-1 | 4 | 8,5–16 | feriali | 1 | 2 |
| TRASPORTO_USA | trasferta | Rhein-Main | C-130 | 4 | 8–18 | feriali | 1 | 1 |
| AWACS | orbita | Geilenkirchen | E-3 | 0,9 | 6–8 | feriali | 1 | 1 |
| RICOGNIZIONE | orbita | Rhein-Main | C-130, RC-135 | 0,35 | 8–15 | tutti | 1 | 1 |
| REGG_MIG23 | area | Köthen, Merseburg, Zerbst | MiG-23 | 8 | 9–18 (inverno 15–21) | feriali | 0,55 | 4 |
| REGG_MIG27 | area | Altenburg, Allstedt | MiG-27, Su-17 | 6 | 9–18 (15–21) | feriali | 0,55 | 4 |
| METEO_SOV | area | Köthen | MiG-23 | 1 | 8–8,2 (14–14,2) | feriali | 1 | 1 |
| ELI_SOV | area | Nohra, Hassleben | Mi-24, Mi-8 | 6 | 9–21 | feriali | 1 | 2 |
| BOMB_SOV | area | Großenhain | Su-24 | 3 | 17–23 | feriali | 0,4 | 2 |
| TRASPORTO_SOV | trasferta | Sperenberg | An-26 | 3 | 8–17 | feriali | 1 | 1 |
| TANGO | area | Bitburg | F-15 | 0,05 | 9–16 | feriali | 1 | 2 |
| FLUSH | area | Köthen, Merseburg, Zerbst, Altenburg | MiG-23 | 4 | 6–18 | tutti | 0,0045 | 24 |

**Tango e Flush.** Tango è l'esercizio di scramble di Bitburg verso Low Fly Seven: 0,05 formazioni per feriale, cioè
13 giorni l'anno circa (CALCOLO: 0,05 × 261). Il Flush è un reggimento intero in aria, 24 MiG-23 a 35 s l'uno: 23 × 35 =
805 s, 13,4 minuti; per base 0,0045 al giorno, 4 basi, circa 6,6 l'anno (CALCOLO). Né l'uno né l'altro ha guasti.

### E4.3.3 I voli vivi e chi vi vede da vicino

Vicino al Prizrak un volo smette di essere una funzione dell'ora (`VoliVivi`, `voli_vivi.hpp:29`): sotto 40 km
(`ATTIVO_M`) è **attivo**, una cinematica con 25° d'inclinazione che insegue il piano; sotto 8 km (`PIENO_M`), al
massimo quattro alla volta, è **pieno**, coi 6 gradi di libertà del modello di volo di B1 scalato per massa e apertura.
Esce oltre 50 km e 12 km, e torna sul piano solo quando gli è a meno di 500 m. Per la difesa conta questo:

**Chi vola vi vede** (`VoloProva::cielo_incontri`, `volo_prova.cpp:2937–2959`). Una sola estrazione per ogni coda in
tutto il volo, la prima volta che il Prizrak gli si avvicina (velocità di chiusura positiva) entro la distanza di vista:

| Condizione | Distanza | Probabilità di vedervi |
|---|---|---|
| Giorno (Sole sopra l'orizzonte), o luci di navigazione forti | 1500 m | 0,7 |
| Notte, luci di formazione o di navigazione deboli | 1500 m | 0,5 |
| Notte, tutto spento | 300 m | 0,1 |

Chi vi vede capisce in 5–12 s (`capisce = 5 + 7 U`, dalla FAA, AC 90-48), vira dalla parte opposta per 20 s, poi
rientra; e fa **rapporto** al primo centro civile della sua parte (Francoforte a ovest, Cottbus a est): un testimone
per le prove (§E4.3.16), e col 50% una chiamata ai militari (§E4.3.5). Sotto 300 m è un «quasi incontro» scritto nel
debriefing; se le sagome si toccano (semiaperture sommate, 10 m in quota) è l'urto, senza dadi.

### E4.3.4 Il quadro radar di un centro

**Che cosa arriva dai radar** (C1, §C1.3.5–§C1.3.7). Ogni radar apre una traccia con 2 passaggi presi su 3 e la chiude
quando non ne prende nessuno su 3; dà l'ultima battuta con un errore di un quarto di cella e la velocità dalle battute.
Chi ha il transponder risponde entro `ssr_km`, con Pd almeno 0,98; gli interrogatori sovietici sentono solo i tipi
dell'est e il Parol' (§E4.3.15). Il codice arriva con la battuta a **ogni** radar che vede l'eco, anche a quelli senza
interrogatore come il CWAR (`Radar::valuta`, `radar.cpp:520`). Per chi non risponde, un'eco più forte nella stessa
cella copre la sua, salvo il 7,5% dei passaggi; la cella del CWAR, a onda continua, non ha distanza ma solo direzione e
velocità radiale (entro 10 m/s). Con il traffico davanti, ogni radar rotante genera da sé `falsi_per_ora` echi falsi
l'ora (4, l'E-3 2), che vivono 30–180 s a 15–50 m/s e fanno traccia come gli altri, senza codice.

**Il quadro** (`QuadroRadar::aggiorna`, una volta al secondo). Raccoglie le tracce aperte di tutti i suoi radar accesi e
le fonde:

1. **Fusione.** Una battuta si attacca alla traccia del quadro **con lo stesso codice** (o senza codice tutte e due)
   più vicina alla posizione predetta (`x + v·Δt`), entro 60 km se ha un codice, entro 6 km più le due incertezze se
   non ce l'ha. Se no nasce una traccia nuova, col suo numero. Due radar che vedono lo stesso aereo fanno una traccia
   sola.
2. **Perdita.** Una traccia senza battute per 40 s si cancella. Il numero non torna: se la stessa eco ricompare, è una
   traccia nuova, col confronto da rifare.
3. **Confusione** fra due tracce entro 1,5 km (`STESSA_ECO_M`). Se una ha un codice e l'altra no: col 10% al secondo
   quella senza codice si cancella, presa per l'eco del volo vicino (`fusioni`). Se tutte e due hanno un codice e sono
   correlate: col 2% al secondo si scambiano i nomi, e tornano giuste al confronto dopo 60 s (`scambi`).
4. **Confronto coi piani.** Il quadro civile decide subito; quello militare dopo un tempo per traccia

   ```
   t_decide = t_prima + 60 s + 120 s · U(seme, numero)        (1–3 minuti, dossier 23 §3.10)
   ```

   Fino ad allora la traccia è **in corso**. Poi: codice 7000 → **VFR**; codice con un piano depositato con lo stesso
   codice entro 60 km → **correlata**, col nominativo; senza codice, un piano di chi ha annunciato il guasto (`muto`)
   entro 15 km → correlata; il resto → **sconosciuta**.
5. **Il confine.** Una traccia sconosciuta dall'altra parte del confine interno (`CalendarioAereo::a_est`) è **oltre**:
   non è un problema di chi guarda. Ripassa il confine e torna sconosciuta.

**I centri.** Ogni centro ha un quadro e un controllore (§E4.3.5). I centri nascono al primo passo del volo
(`quadri_passo`, `volo_prova.cpp:2830–2852`):

| Centro | Militare | Parte | Radar | Che cosa ne fa il gioco |
|---|---|---|---|---|
| MCC Lauda (o «CRC» se lo scenario non ha il centro) | sì | ovest | PAR, CWAR e TPS-43E dei siti accesi; dal nodo 72 gli E-3 in orbita | Le sue tracce sconosciute vanno ai caccia NATO (§E4.3.7) |
| FRANCOFORTE | no | ovest | Neunkirchen, Deister (GRS 3100) | Il controllore civile; la chiamata ai militari |
| COTTBUS | no | est | AVIA-B | Il controllore civile dell'est; la chiamata resta un fatto |
| ZGS FUERSTENWALDE | sì | est | P-37 e P-18 dell'Inselsberg, P-18 del Brocken, P-37 di Nohra, P-19 di Eisfeld | Le sue tracce sconosciute vanno ai caccia del Patto e all'autenticazione |

*Tabella scritta a mano da `data/traffico_aereo/rete.toml` (0.72.6), centri e radar.* Posizioni STIMA salvo Inselsberg
e Brocken; Deister e Cottbus stanno oltre il bordo del terreno, con la quota data nel file.

**L'est** (`est = true`) conosce solo i piani di chi vola sopra la RDT o nel corridoio (`noto_est`), e chi non risponde
all'interrogatore sovietico lo riconosce **solo per posizione**: un piano noto entro 15 km. Un aereo occidentale nel
corridoio è quindi correlato per posizione; il Prizrak no, salvo il Parol' (§E4.3.15).

**Chi è «annunciato».** Per la catena delle batterie (`traccia_senza_risposta`) e del centro non contano le tracce
annunciate: i transponder guasti dichiarati e tutti i voli del Patto, che all'interrogatore occidentale non rispondono
per costruzione. Sul quadro NATO un volo del Patto di qua dal confine resta comunque una traccia sconosciuta.

**I caccia sul quadro.** Anche i caccia d'allarme in aria sono bersagli dei radar, con un codice e un piano depositato
(NATO 7400 + id, Patto 6000 + id): i quadri li correlano.

*Parametri del quadro (`quadro_radar.cpp:11–20`; quelli dei radar sono in C1)*

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Fusione senza codice, raggio base | 6000 | m | `quadro_radar.cpp:11`; dossier 23 §6.14 (cella a 200 km) | STIMA |
| Fusione con codice, raggio | 60 000 | m | `quadro_radar.cpp:13` | STIMA |
| Traccia persa dopo | 40 | s | `quadro_radar.cpp:12` («tre giri») | STIMA |
| Confronto militare | 60–180 | s | `quadro_radar.cpp:14`; dossier 23 §3.10 | STIMA |
| Confronto civile | 0 | s | `quadro_radar.cpp:57` | STIMA |
| Codice VFR | 7000 | — | `quadro_radar.cpp:15` | [A] (norma ICAO) |
| Piano per posizione (muti, est) | 15 000 | m | `quadro_radar.cpp:17` | STIMA |
| Due tracce confuse entro | 1500 | m | `quadro_radar.cpp:18` | STIMA |
| Fusione nel volo vicino | 0,1 | 1/s | `quadro_radar.cpp:19` | STIMA |
| Scambio di etichette | 0,02 | 1/s | `quadro_radar.cpp:19` | STIMA |
| Ricontrollo dopo lo scambio | 60 | s | `quadro_radar.cpp:20` | STIMA |
| Transponder guasti | 0,005 | per volo | `rete.toml`, `[regole]`; dossier 23 §6.4 | STIMA |

### E4.3.5 Chi guarda il quadro: i controllori

`Controllore::passo` (una volta al secondo, `controllore.cpp`) guarda le tracce **sconosciute** del suo quadro che non
ha ancora guardato. Non sa chi c'è dietro: Prizrak, eco falso o volo muto.

**Il militare** guarda ogni traccia appena il confronto la dichiara sconosciuta, e la «passa al settore»: è un fatto,
che diventa una prova (grado 2, §E4.3.16). Chi alza i caccia legge però il quadro direttamente (§E4.3.7): il
controllore militare non ha un ritardo suo.

**Il civile** non guarda una traccia più giovane di 35 s (`BATTUTE_S`, meno di tre battute). Poi ci fa caso con un
processo di Poisson:

```
P(ci fa caso in questo secondo) = λ / 60 · Δt,     Δt = 1 s
λ = 0,5 − 0,4 · f   [1/min],     f = clamp((n − 3) / (12 − 3), 0, 1)
λ = max(λ, 1,2)     se la traccia va oltre 120 m/s e c'è un volo correlato entro 30 km (taglia le rotte in uso)
```

con n le tracce del quadro entro 100 km. Il tempo medio da quando può guardarla è 1/λ: 2 minuti col settore scarico, 10
col settore carico, 50 s per un jet che taglia le rotte (CALCOLO).

Quando ci fa caso:

- **Avvisa chi gli viene incontro.** Per ogni volo correlato entro 25 km che si avvicina all'eco (prodotto scalare di
  distanza e velocità relativa positivo), col 35% (`P_AVVISA`: «nella maggior parte dei casi nessuno ha avvisato»,
  nota BFS del 1971) gli dice del traffico sconosciuto e lo fa virare di 30° dalla parte opposta all'eco per 3 minuti.
  L'ordine passa per la radio: il volo vira quando l'ha ripetuto (§E4.3.17); chi non è su una frequenza nostra vira da
  solo. Il volo torna poi sul suo piano e arriva più tardi; il ritardo passa al volo dopo della stessa coda.
- **Chiama i militari**, con probabilità

  ```
  P = 0,3 se i militari sono in sala (giorno feriale, dalle 06:45 al tramonto: dossier 23 §1.8, dato del 1972)
  P = 0,1 altrimenti
  ```

  La chiamata arriva 2–10 minuti dopo (`120 + 480 U` s). A ovest mette la difesa in **allerta da fuori**, senza dire
  dove (§E4.3.13), e prepara col 60% una chiamata su 121,5 (§E4.3.17). All'est resta un fatto.

**Il rapporto di un equipaggio** (§E4.3.3): il controllore lo scrive, e col 50% chiama i militari con lo stesso ritardo
(`P_RAPPORTO_AI_MILITARI`, dossier 23 §1.8: «passa la notizia al melder AMIS»).

**La separazione in volo.** Ogni 10 s il civile guarda le coppie di voli correlati con la quota, entrambi sopra 1500 m,
a meno di 300 m di quota e 18 km di distanza, che chiudono in meno di 2 minuti: il secondo vira di 30° per 2 minuti. Una
volta per coppia.

*Parametri del controllore (`controllore.cpp:12–22`, `volo_prova.cpp:2858`)*

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Età minima della traccia (civile) | 35 | s | dossier 23 §6.7 («meno di 3 battute») | STIMA |
| Tasso con settore scarico / carico | 0,5 / 0,1 | 1/min | dossier 23 §6.7 | STIMA |
| Scarico / carico | 3 / 12 | tracce entro 100 km | `controllore.cpp:14–15` | STIMA |
| Jet che taglia le rotte | 1,2 | 1/min | dossier 23 §6.7 («quasi sempre entro 2 min») | STIMA |
| Soglia di velocità del jet, distanza delle rotte | 120; 30 000 | m/s; m | `controllore.cpp:16` | STIMA |
| Chi avvisare, probabilità | 25 000 m; 0,35 | — | dossier 23 §6.7, nota BFS 1971 [A] | STIMA il numero |
| Virata, durata | 30°, 180 s | — | dossier 23 §6.10 (oltre 30° no coi passeggeri) | STIMA |
| Chiamata ai militari | 0,3 in sala, 0,1 fuori | — | dossier 23 §6.7, C2 | STIMA |
| Ritardo della chiamata | 120–600 | s | dossier 23 §6.7 («2–10 min») | [B] |
| Militari in sala | feriali, 06:45–tramonto | — | dossier 23 §1.8 [A], 1972 | [A] per il 1972 |
| Rapporto di un equipaggio ai militari | 0,5 | — | dossier 23 §1.8 | STIMA |
| Separazione: ogni, quota, distanza, tempo, sopra | 10 s; 300 m; 18 km; 120 s; 1500 m | — | `controllore.cpp:21`; dossier 23 §1.2 | STIMA |

### E4.3.6 L'E-3

Il radar dell'E-3 è un `Radar` qualunque (`data/radar/apy2.toml`: banda S, 6 giri/min, R_rif 400 km, Doppler a impulsi
col notch di 15 m/s; la fisica in C1 e C2, l'aspetto del Prizrak in C3), messo su un aereo che si sposta a ogni passo.
Dove sta l'aereo (`volo_awacs.cpp`):

- **In pace**: l'E-3 del calendario, missione AWACS (tabella in §E4.3.2): da Geilenkirchen fra le 6 e le 8, quasi ogni
  feriale (0,9), otto ore sull'orbita fra (50,6 N, 7,0 E) e (51,6 N, 7,2 E), a 9150 m. Il radar è acceso solo quando è
  in volo sopra 7000 m.
- **Orbite di crisi e di guerra** (`OrbitaAwacs::posa`): un ippodromo fra due punti, percorso di continuo; la posizione
  dipende solo dall'ora, così il nastro non deve portarla. Un'orbita è attiva per tutta la sortita se lo è al decollo:

  ```
  attiva = guerra aperta                                   per le orbite di guerra
  attiva = (tensione al decollo ≥ tensione_min) o guerra   per le altre
  ```

*Tabella scritta a mano da `data/sensori/awacs.toml` (0.72.6).*

| Orbita | Quando | Capo A | Capo B | Giro (CALCOLO) |
|---|---|---|---|---|
| NATO 51 | tensione ≥ 1 (allerta), e in guerra | 50,30 N, 8,05 E | 51,20 N, 8,15 E | 2 · 100,3 km + 2π · 9 km = 257 km, 25 min |
| NATO 52 | solo in guerra aperta | 49,60 N, 8,35 E | 50,20 N, 8,45 E | 2 · 67,1 km + 2π · 9 km = 191 km, 19 min |

Quota 9150 m [A], 330 kt [A], raggio di virata 9 km (STIMA, circa 20° d'inclinazione). Le orbite vere del 1986 non si
sono trovate (dossier 04 §3.1, §7; dossier 23 §3.11): PROPOSTA DI GIOCO sul dossier 04 §6.4 e sul dossier 11 §3.

**Dove va la sua traccia.** Al quadro di Lauda, come i radar a terra (Link 11), e quindi ai caccia; e al centro della
difesa, che la conta come un radar di scoperta (§E4.3.9), e quindi alle batterie. In guerra aperta, a cielo chiuso,
il suo radar ha davanti solo il Prizrak. La Beryoza non lo sente (banda S, C5).

### E4.3.7 I caccia d'allarme

`ReazioneAerea` (`caccia.*`) ha una catena sola per le due parti, con regole diverse. Il QRA (allarme di reazione
rapida) NATO e il turno d'allarme dell'est (DHS) sono gli stessi oggetti: siti d'allarme con un tipo, un nominativo, un
radar di bordo e i tempi (tabella in §E4.4).

**1. I sospetti.** Una volta al secondo arrivano le tracce **sconosciute** dei due quadri militari: Lauda per la NATO, ZGS
per il Patto. Il Prizrak esce dalla lista dell'est se i nostri non l'hanno respinto (§E4.3.15), salvo in una missione di
guerra (`volo_prova.cpp:2743`). Una traccia diventa una **pratica** se tutte queste valgono:

```
v = |(v_x, v_y)| ≥ 25 m/s                          sotto, nuvola o uccello (dossier 23 §3.9)
t − t_prima ≥ 180 s  (60 s con tensione ≥ 1)       un eco falso dura 30–180 s (caccia.cpp:18, :110)
entrata di almeno 5 km                              gli 8 punti a 5 km attorno sono tutti dalla parte di chi guarda
pratiche aperte di quella parte < 2
```

Se non è entrata di 5 km è un **avvicinamento pericoloso**: si conta una volta per traccia e nessuno si alza (dossier
23 §3.7: 93 avvicinamenti e 6 violazioni nel 1985).

**2. L'ordine.** Alla nascita della pratica:

```
t_ordine = t + (60 + 60 U) s · k        NATO, «Alpha scramble»
t_ordine = t + (60 + 120 U) s · k       Patto, «numero di combattimento alla traccia»
k = 0,5 con tensione ≥ 2, se no 1
```

All'ora dell'ordine, se la traccia è stata vista negli ultimi 30 s, si sceglie il sito (una volta sola: se non ce n'è
uno libero la pratica resta senza caccia):

```
NATO:   il sito NATO libero che minimizza   pronto + distanza(base, traccia) / TAS del tipo      (anche di un'altra nazione)
Patto:  se v < 90 m/s, quota < 1500 m e giorno → solo gli elicotteri (lento = true); se no solo i caccia; stesso criterio
pronto = pronto_s (pronto_notte_s di notte) · k',    k' = 0,5 con tensione ≥ 1
```

Un sito è occupato finché ha un caccia non in rientro. Partono sempre **due**: il capo a `t + pronto`, il gregario
`separazione_s` dopo. Ognuno ha un'autonomia: a `t_via + autonomia` rientra.

**3. Le fasi** (`ReazioneAerea::passo`, ogni passo):

| Fase | Che cosa fa | Uscita |
|---|---|---|
| In attesa | a terra, sulla base | a `t_via` |
| Decollo | jet: accelera a 18 m/s², oltre 90 m/s sale con una velocità verticale che cresce fino a 80 m/s; elicottero: si alza quasi fermo | jet a 300 m sulla base, elicottero a 60 m: vettore. Il capo del jet dice «AIRBORNE» o «DECOLLO FATTO» |
| Vettore | va verso la traccia del quadro, non verso il vero (sotto) | gli occhi lo vedono: scorta. Niente sul punto per 90 s: rientro |
| Scorta | si mette in posizione, identifica, accompagna; il Patto avvisa e spara | perso di vista per 20 s: vettore. Il bersaglio oltre il confine: rientro |
| Rientro | alla base; radar spento | entro 800 m dalla base: sparisce |

**4. Il vettore.** La guida da terra (GCI) parla ogni 20 s (NATO, STRAWBASKET) o 30 s (Patto, KRUG) e dice dove è la
traccia, non dove è il Prizrak. Il caccia mira a

```
punto = (x, y) della traccia + (v_x, v_y) · (t − t_visto)          quota: la traccia se ce l'ha, se no 3000 m (200 m gli elicotteri)
prua  = verso punto + v · τ,   τ = min(d / v_lavoro, 45 s)          v_lavoro = 1,15 · TAS (jet), TAS (elicotteri)
```

in alto (almeno 6000 m) finché è a più di 60 km, poi alla quota della traccia; il gregario 3° a destra; 60° d'inclinazione
massima (30° gli elicotteri). **Il confine non si passa**: se la posizione o il punto 40 s avanti sono dall'altra parte,
quel passo punta verso casa.

**Il radar di bordo** si accende sotto 150 km dal punto e ha la fisica dei radar a terra, col naso dell'aereo (C1–C3).
Se ha una traccia **senza risposta** entro 15 km dal punto, il caccia si fida di quella e la insegue (il capo dice
«JUDY» o «BERSAGLIO SUL RADAR»). La Beryoza sente i radar dei caccia in vettore (C5).

**Sul punto non c'è niente.** Se il bersaglio vero non c'è (eco falso, o una traccia sparita) e il caccia arriva entro
5 km dal punto, dopo 90 s rientra. Se la pratica non vede la traccia da 300 s si chiude: chi è in aria rientra, chi non è
partito non parte.

**5. Gli occhi** (C4, §C4.3.4). Il caccia vede il bersaglio vero se è entro `min(D_luce, visibilità)`, a meno di 80°
dal muso e in linea di vista: D_luce = 5000 m di giorno, 8000 m di notte, 400 m di notte se è il Prizrak a luci spente.
Lo tiene finché resta entro 1,5 volte quella distanza; oltre, per più di 20 s, lo perde e torna al vettore.

**6. La scorta e l'identificazione.** Il capo si mette a 150 m di fianco, il gregario 1800 m dietro (dossier 23 §4.6);
velocità `v_bersaglio + (avanti allo slot)/8`, fra 90 m/s e 1,3 · TAS. Se il capo resta entro 600 m per 15 s, identifica:

- **il Prizrak**: «non sa dire che tipo sia: lo fotografa», e chiama su 121,5 («SUL TUO FIANCO, CALL SIGN»). Restano
  una foto e una sagoma: prove di grado 6 e 7 (§E4.3.16). La NATO poi lo scorta finché il carburante o il confine lo
  permettono;
- **un aereo noto senza transponder**: se ha un guasto in volo gli resta accanto (il MiG-23 del 1989); se no la pratica
  si chiude e tutti rientrano.

**7. Le regole d'ingaggio di oggi.**

- **NATO**: non spara mai, in pace e in guerra (*weapons hold* per i caccia; dossier 04 §4.6, dossier 23 §3.15).
- **Patto, a casa sua, solo contro il Prizrak** (le regole della NVA escludono l'arma contro i civili, dossier 23
  §3.13). È il **colpo astratto** che il nodo 82 e il nodo 84 sostituiranno:

  ```
  il capo arriva entro 2500 m:        chiede il permesso;  t_permesso = t + 60 + 120 U  s
  a t_permesso, ancora entro 2500 m:  razzi davanti al bersaglio                  (avvisi = 1);  prossimo dopo 30 + 30 U s
  poi:                                raffica di sbarramento                       (avvisi = 2);  prossimo dopo 30 + 30 U s
  poi, il capo in coda a 500 m:       se d < 900 m e il bersaglio è entro ±25° dal muso: una raffica ogni 12 s
                                      P(colpo) = 0,2 per raffica,  indipendente      (alla prima: «DISTRUGGA»)
  ```

  Un colpo non ha balistica: arriva al Prizrak come uno scoppio equivalente a 50 m (`SCOPPIO_EQUIVALENTE_M`, STIMA,
  `volo_prova.cpp:2797`), che dà i danni delle schegge di E1. Razzi e raffica si vedono come un lampo 250 m davanti.

**8. «È dei nostri».** Se l'autenticazione riesce o un caccia del Patto riconosce il rollio d'ala (§E4.3.15), ogni
pratica aperta del Patto sul Prizrak si chiude e i caccia rientrano («RIENTRATE, È DEI NOSTRI. NESSUN RAPPORTO»). Con
CACCIA D'ALLARME spento non nasce nessuna pratica; in guerra aperta la catena non c'è (§E4.3.14).

*Parametri dei caccia (`caccia.cpp:16–29`)*

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Ordine NATO dopo la pratica | 60–120 | s | dossier 23 §3.10 | STIMA |
| Ordine del Patto | 60–180 | s | dossier 23 §3.15 | STIMA |
| Velocità minima di un sospetto | 25 | m/s | dossier 23 §3.9 | STIMA |
| Età minima della traccia | 180 (60 con tensione ≥ 1) | s | `caccia.cpp:18`, `:110` | STIMA |
| Profondità minima oltre il confine | 5000 | m | dossier 23 §3.7 | STIMA |
| Pratiche per parte | 2 | — | `caccia.cpp:21` | STIMA |
| Pratica chiusa senza traccia | 300 | s | dossier 23 §3.15 (Rust) | STIMA |
| Ordine solo se vista negli ultimi | 30 | s | `caccia.cpp:156` | STIMA |
| GCI NATO / Patto | 20 / 30 | s | dossier 23 §5.8 (10–30, 10–60) | STIMA |
| Elicotteri del Patto se | v < 90 m/s, z < 1500 m, giorno | — | dossier 23 §3.15 | [M] regola, STIMA soglie |
| Tensione ≥ 1: pronti in | ×0,5 | — | dossier 23 §3.8, §8.1 | STIMA |
| Tensione ≥ 2: ordine in | ×0,5 | — | dossier 23 §8.1 | STIMA |
| Radar di bordo acceso sotto | 150 000 | m | `caccia.cpp:402` | STIMA |
| Traccia di bordo creduta entro | 15 000 | m dal punto | `caccia.cpp:410` | STIMA |
| Velocità di lavoro | 1,15 · TAS | — | dossier 23 §3.10 (450–540 kt) | CALCOLO |
| Vista di giorno; notte con luci; notte spento | 5000; 8000; 400 | m | dossier 23 §3.3, §6.8 | STIMA |
| Cono degli occhi | ±80 | ° | `caccia.cpp:455` | STIMA |
| Perso di vista dopo | 20 s oltre 1,5 volte | — | `caccia.cpp:487–489` | STIMA |
| Niente sul punto | 5000 m per 90 s | — | `caccia.cpp:440–441` | STIMA |
| Scorta: capo di fianco, gregario dietro | 150; 1800 | m | dossier 23 §4.6 [A] (il miglio) | STIMA i numeri |
| Identifica | 600 m per 15 s | — | dossier 23 §3.3 (5–10 s) | STIMA |
| Permesso | 60–180 | s | dossier 23 §4.5 (Piper 1983: 6 minuti in tutto) | STIMA |
| Intervallo fra gli avvisi | 30–60 | s | `caccia.cpp:25` | STIMA |
| Raffica: distanza, cono, ritmo, probabilità | 900 m; ±25°; 12 s; 0,2 | — | `caccia.cpp:25–27`, `:543` | STIMA |
| Posizione in coda | 500 | m | `caccia.cpp:27` | STIMA |

### E4.3.8 I SAM dell'est

`ReazioneAerea::passo_sam`. Quattro siti, ognuno con un radar di tiro vero (`1s91` del Kub, `1s32` del Krug: un
illuminatore in inseguimento con la fisica di C1) e un **missile astratto**.

1. **Accende il radar** se c'è una pratica del Patto aperta **sul Prizrak**, con l'ordine già dato, vista negli ultimi
   30 s, a meno di 1,2 volte la portata dal sito. Lo spegne quando non c'è più. La Beryoza lo sente come aggancio (C5).
2. **Aggancia** quando il suo radar ha la traccia (2 su 3 valutazioni, quattro al secondo).
3. **Lancia** se è autorizzato, 6 s dopo l'aggancio, senza un altro missile in volo, dentro i limiti del sito:

   ```
   autorizzato = missione di guerra  oppure  il caccia del Patto ha già sparato (avvisi ≥ 3)     (dossier 13 §8.5, 4b e 4c)
   minima ≤ distanza orizzontale ≤ portata,    quota_min ≤ z − z_sito ≤ quota_max,    missili rimasti > 0
   ```

4. **L'esito**, senza traiettoria: all'ora d'arrivo

   ```
   t_arrivo = t_lancio + √(d² + Δz²) / missile_ms
   colpito  ⇔  il radar ha ancora la traccia  e  U < p_colpo          prossimo lancio dopo t_arrivo + 12 s
   ```

   Un colpo è uno scoppio equivalente come per i caccia. Si vede come un'esplosione a 30 m (colpito) o 150 m (mancato).

*Tabella scritta a mano da `data/traffico_aereo/militari.toml` (0.72.6), `[[sam]]`. Posizioni e numeri STIMA (dossier
13 §4.2, §8.5).*

| Sito | Radar | Distanza | Quota sul sito | Missile | P colpo | Missili |
|---|---|---|---|---|---|---|
| Kub, Ohrdruf (50,82 N, 10,75 E) | 1S91 | 4–25 km | 20–8000 m | 600 m/s | 0,4 | 6 |
| Kub, Weimar (51,02 N, 11,25 E) | 1S91 | 4–25 km | 20–8000 m | 600 m/s | 0,4 | 6 |
| Krug, Gotha (50,97 N, 10,60 E) | 1S32 | 9–50 km | 250–24 000 m | 800 m/s | 0,3 | 8 |
| Krug, Sondershausen (51,37 N, 10,87 E) | 1S32 | 9–50 km | 250–24 000 m | 800 m/s | 0,3 | 8 |

Tempo di volo massimo (CALCOLO): Kub 25 km / 600 m/s = 42 s; Krug 50 km / 800 m/s = 63 s.

### E4.3.9 Il centro di Lauda (MCC)

`DifesaAerea::aggiorna_centro` (`difesa.cpp:537–581`), a ogni passo. Il centro di controllo missili (MCC, bunker
«Gustav», dossier 04 §4.1 [M]) sta sopra le batterie I-HAWK accese.

**Che cosa sa.** Il centro «vede» se:

- un PAR, un CWAR o un TPS-43E ha una traccia senza risposta (§E4.3.4), di chiunque sia; oppure
- un E-3 in orbita ha in traccia il Prizrak; oppure
- c'è **il punto**: due ascoltatori sentono il Prizrak insieme, o una batteria l'ha visto a occhio negli ultimi 30 s, e
  la difesa è in allerta (§E4.3.11–§E4.3.13).

```
t_prima = primo istante in cui vede          (col punto: t_prima = t − 20 s, cioè sa subito)
sa      ⇔  t − t_prima ≥ ritardo_traccia = 20 s
dimentica (sa = falso, nessuna assegnazione) se non vede per perdita = 30 s
```

**Che cosa ordina.** Quando sa, sceglie **una batteria sola**: quella col primo HPI vivo più vicino al bersaglio, entro
`ingaggio_max_m` = 60 km. L'ordine le arriva 30 s dopo (`ritardo_batteria`), subito col punto. Tiene l'assegnazione
finché la batteria resta a tiro; se no ne sceglie un'altra.

**Dove mira.** La traccia dell'ordine è la senza risposta più vicina al primo radar di scoperta che ne ha una: può essere
un eco falso, e allora il centro manda la batteria dov'è quell'eco. Altrimenti è il Prizrak, **nella sua posizione vera**
(`dove_mira`, `difesa.cpp:526`; vedi §E4.6).

**Le altre batterie** (`catena`, `difesa.cpp:602–613`): data l'assegnazione a una, le altre tornano a riposo e non
sprecano missili, salvo l'**autodifesa** (il bersaglio entro 15 km dal loro HPI) o un loro missile ancora in volo da
guidare.

**Zittito.** Con il bunker fuori uso, o tutte le antenne, il centro si spegne per la sortita: ogni batteria fa da sé
(volume 1, capitolo 12, §12.1.1). Il quadro di Lauda che alza i caccia **non** si spegne: i radar continuano a dargli
le tracce.

### E4.3.10 Le batterie I-HAWK: la catena

`DifesaAerea::catena` (`difesa.cpp:583–671`), ogni passo, per ogni batteria. La batteria (sito con gli illuminatori, la
`batteria_ihawk` di `data/siti/`) ha un PAR, un CWAR, due HPI con le loro sezioni di lanciatori e un BCC. Gli stati sono
quelli del volume 1, capitolo 6, §6.3; qui le transizioni.

**Che cosa la sveglia.**

```
scoperto  = il PAR o il CWAR della batteria ha una traccia senza risposta
scelta    = la senza risposta più vicina a quel radar (anche un eco falso);  se nessuna: quella dell'ordine, o il Prizrak
punto     = col centro attivo: l'ordine del centro è per questa batteria ed è arrivato
            senza centro: solo la batteria della missione, col punto degli ascoltatori o degli occhi, in allerta
t_ultima  = ultimo istante con scoperto, o l'HPI in aggancio, o punto
```

**Le transizioni.**

| Da | Condizione | A |
|---|---|---|
| Riposo, Scoperta | (scoperto o punto) e il BCC non è fuori uso | Valutazione, sulla traccia `scelta` |
| Valutazione | nessuna traccia da `perdita_s` = 10 s, o il BCC fuori uso | Riposo |
| Valutazione | la traccia scelta è cambiata | Valutazione da capo (il tempo riparte) |
| Valutazione | `valutazione_s` passati, un HPI vivo, la traccia entro 60 km da esso | Acquisizione: l'HPI insegue `scelta` |
| Acquisizione | l'HPI ha in traccia **il Prizrak** | Aggancio |
| Acquisizione | 15 s senza aggancio, e nessuna traccia da 10 s | Riposo |
| Acquisizione | 15 s senza aggancio, la traccia scelta è un'altra | Valutazione dell'altra, HPI libero |
| Acquisizione | 15 s senza aggancio, stessa traccia | Acquisizione da capo (ritenta) |
| Aggancio, Pronta | l'HPI ha perso il Prizrak | Acquisizione |
| Aggancio | `lancio_dopo_s` passati | Pronta al lancio |
| Qualunque | la traccia oltre 60 km dall'HPI assegnato | Riposo, HPI libero |

Con l'allerta (§E4.3.13) la valutazione dura `min(15, 5)` = 5 s e il lancio viene `min(6, 3)` = 3 s dopo l'aggancio.

**Un eco falso** si valuta come il Prizrak e si acquisisce, ma l'HPI insegue un bersaglio che non c'è: non aggancia mai.
Ritenta ogni 15 s finché l'eco vive e resta il più vicino, e intanto quell'illuminatore è occupato.

**Il tiro** (`difesa.cpp:669–670`). In Pronta al lancio parte un MIM-23B se

```
le armi sono libere  (missione di guerra, oppure in pace 20 s dopo la prima bomba che le libera: §E4.3.14)
e nessun missile della batteria è in volo
e sono passati 5 s (intervallo_lanci_s) dalla fine del missile precedente
e il lanciatore ha la sua zona di lancio (data/armi/mim23b.toml; D1)
```

dal primo lanciatore con missili della sezione dell'HPI che illumina. Che cosa fa il missile (balistica, guida
semiattiva finché l'HPI illumina, spoletta di prossimità) è in D1; l'esito sul Prizrak si estrae una volta per missile
dalla tabella `data/danni/prizrak.toml` secondo la distanza di scoppio (E1).

**Il danno al sito** (`colpo`): un HPI fuori uso spegne l'illuminatore, lascia il missile senza guida e manda la
batteria in Valutazione per l'altra sezione; un lanciatore fuori uso perde i suoi missili; senza BCC non si valuta più.
Ogni elemento distrutto mette **tutta** la difesa in allerta (§E4.3.13).

*Tabella scritta a mano da `data/scenari/slice_fulda.toml` (0.72.6), `[catena_ihawk]` e `[centro]`.*

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| `valutazione_s` | 15 | s | dossier 04 §2.3, §2.13 (catena 30–35 s) | STIMA |
| `acquisizione_max_s` | 15 | s | idem | STIMA |
| `lancio_dopo_aggancio_s` | 6 | s | idem | STIMA |
| `perdita_s` | 10 | s | idem | STIMA |
| `ingaggio_max_m` | 60 000 | m | il MIM-23B arriva a 40 km | STIMA |
| `intervallo_lanci_s` | 5 | s | dossier 06 §7.5 («Ripple Two» rimandato) | STIMA [B] |
| `missili_per_lanciatore` | 3 | — | dossier 04 §2.3 (M192) | [M] |
| Centro: `ritardo_traccia_s` | 20 | s | dossier 04 §6.4 (10–30 s, valore medio) | STIMA |
| Centro: `ritardo_batteria_s` | 30 | s | dossier 04 §6.4 (15–60 s) | STIMA |
| Centro: `perdita_s` | 30 | s | `slice_fulda.toml:33` | STIMA |
| Centro: `autodifesa_m` | 15 000 | m | dossier 04 §4.4 (weapons hold salvo autodifesa) | STIMA la distanza |

Le batterie accese sono quella della missione (Reiterswiesen, 50,18 N, 10,10 E) e, se la missione accende il teatro,
Wildflecken, Schweinfurt, Kitzingen e Flechtdorf; i TPS-43E sono alla Wasserkuppe e a Mehlingen; Lauda a 49,56 N,
9,71 E (la città: il bunker vero non si sa dov'è).

### E4.3.11 Gli ascoltatori ESM

Tre ascoltatori NATO (gli ESM, i ricevitori che ascoltano le emissioni altrui), in `[[ascolto]]` dello scenario: la
stazione della Wasserkuppe, la stazione mobile di Hammelburg e un RC-135 fisso a 10 km di quota a ovest del teatro;
posizioni e numeri STIMA, perché gli ESM terrestri NATO sono una lacuna del dossier 06 §8.1. Che cosa sentono (radar
meteo, Relyef, radioaltimetro, Doppler, RSBN quando è la fonte del FIX), con quale equazione e con quale tabella è in
C5, §C5.3.6–§C5.3.7. Per la difesa contano tre regole (`DifesaAerea::ascolta`, `difesa.cpp:389–439`), una volta al
secondo:

```
sentito_s += 1 a ogni secondo in cui sente   (si somma, non deve essere di fila)
identificato quando sentito_s ≥ identifica_s (5 s; 8 l'RC-135): da allora ogni secondo in cui sente rinnova l'allerta
il punto: almeno due ascoltatori sentono nello stesso secondo, anche senza aver identificato
```

L'identificazione è una prova di grado 4 (`elint:`, §E4.3.16); il punto vale solo dentro l'allerta, e va al centro o,
senza centro, alla batteria della missione (§E4.3.9, §E4.3.10).

### E4.3.12 Gli occhi a terra e le colonne

Il modello di Andrews, la soglia di contrasto, l'area apparente, la scia e le luci sono in C4 (§C4.3.2–§C4.3.4, con
le tabelle e i casi svolti). Qui le regole di chi guarda.

- **Le batterie** (`DifesaAerea::osserva`, `difesa.cpp:456–496`) guardano una volta al secondo dal loro primo elemento
  integro, a 2 m dal suolo, se il Prizrak è entro 60 km, in linea di vista e senza nubi in mezzo. Il tasso si accumula,
  e il Prizrak è visto quando supera una soglia `S = −ln U`: con S esponenziale di media 1 la probabilità d'essere visti
  in un'esposizione vale `1 − exp(−Λ)`, con Λ il tasso accumulato. In allerta β passa da 50 000 a 140 000. Un
  avvistamento vale «visto ora» per 30 s: dà il punto al centro, e se nessuno vi aveva visto da 30 s accende l'allerta.
- **Le colonne NATO** (`osserva_colonne`, `difesa.cpp:498–524`) guardano dalla testa di ogni colonna il cui primo mezzo
  è integro, ferma o in marcia, entro 30 km, con un terzo di β e senza il β d'allerta (STIMA [B]: guardano la strada).
  Danno solo l'allerta, con 60 s in più di ritardo: niente punto, e non sparano. Le colonne del Patto non guardano. Delle
  otto colonne di `data/scenari/colonne_fulda.toml` cinque sono NATO.

### E4.3.13 L'allerta

Una sola allerta per tutta la difesa NATO a terra (`in_allerta`): un intervallo `[allerta_da, allerta_fino)`.

```
alla prima causa (se l'allerta non è già in corso):  allerta_da = t + ritardo
a ogni causa:                                         allerta_fino = t + ritardo + durata
ritardo = 20 s (· la regola ALLERTA), 80 s per le colonne;   durata = 180 s
```

| Causa | Dove |
|---|---|
| Un ascoltatore che ha identificato, a ogni secondo in cui sente | `difesa.cpp:432–435` |
| Una batteria che vede a occhio, se nessuna l'ha visto negli ultimi 30 s | `difesa.cpp:484–488` |
| Una colonna NATO che vede (ritardo + 60 s) | `difesa.cpp:520–521` |
| Un elemento di un sito distrutto | `difesa.cpp:333`, `:367` |
| Una bomba nella RDT entro 10 km dal confine, che non colpisce niente della NATO (0.73.1) | `dopo_colpo`, `difesa.cpp:306–315` |
| La chiamata di un controllore civile dell'ovest | `allerta_da_fuori`, `volo_prova.cpp:2882` |
| Un militare NATO col guasto entro 150 km dal Prizrak | `volo_prova.cpp:2723` |

**Che cosa cambia.** Valutazione da 15 a 5 s, lancio dopo l'aggancio da 6 a 3 s (`[allerta_esm]`), β degli occhi da
50 000 a 140 000; il punto di ascoltatori e occhi vale solo dentro l'allerta. Dall'altra parte l'allerta NATO rende i
nostri più sospettosi (§E4.3.15). L'allerta **non** tocca i caccia: quelli seguono la tensione (§E4.3.16).

### E4.3.14 Pace, guerra e armi ferme

| | Missione di pace, teatro in pace | Missione di guerra, teatro in pace | Teatro in guerra aperta |
|---|---|---|---|
| Cielo civile e militare, quadri, controllori | sì | sì | no: cielo chiuso |
| Caccia d'allarme, SAM dell'est, autenticazione | sì | sì; i nostri non tolgono il Prizrak dalla lista se ZGS l'ha ignoto | no |
| E-3 | calendario; NATO 51 dall'allerta | NATO 51 e 52 | NATO 51 e 52, solo col Prizrak davanti |
| Batterie I-HAWK | armi ferme fino alla prima bomba + 20 s | armi libere | armi libere |
| SAM dell'est | dopo che il caccia ha sparato | appena agganciano | — |
| Voto | le prove tolgono punti (§E4.3.16) | no | no |

*Dalla 0.82 (regola `nato_082`) in una missione di pace le batterie I-HAWK passano dallo schema d'ingaggio del §E4.9.1: la
batteria attaccata lancia subito, le altre dopo 3–10 minuti; quel che segue vale con la regola spenta, cioè per i nastri di
prima.*

**Armi ferme** (`DifesaAerea::armi_ferme`, `armi_libere`, `difesa.hpp:168`): la catena lavora e aggancia, ma `lancia` non
parte finché `t < colpita_da`; `colpita_da` è l'ora della prima bomba che libera le armi più 20 s (il ritardo dell'allerta).

**Quale bomba libera le armi** (*correzione 0.73.1*, decisione dell'utente dell'8/11/2026; `DifesaAerea::colpo` e
`dopo_colpo`, `difesa.cpp:306–315`). A ogni scoppio `VoloProva::lato_colpo` (`volo_prova.cpp:574`) dice da che parte del
confine interno è caduta la bomba e a quanti metri dalla linea (`LatoColpo`, `difesa.hpp:95`). Il confine è la `[confine]
linea` di `data/traffico_aereo/rete.toml`, chiusa verso est come in `CalendarioAereo::a_est`: `ConfineInterno`
(`traffico_aereo.cpp:251–300`) la legge da sola al primo scoppio, perché il calendario non c'è in guerra aperta né col
traffico spento. Poi:

```
se la bomba è a ovest, oppure distrugge o danneggia un elemento NATO (anche già danneggiato):
    colpita_da = min(colpita_da, t + 20 s)                                   le armi si liberano
altrimenti, se è a est e a non più di 10 km dalla linea (SENTITA_DAL_CONFINE_M):
    l'allerta, come per un ascoltatore (§E4.3.13), e niente armi
altrimenti:
    niente
```

I 10 km sono PROPOSTA DI GIOCO (`difesa.hpp:147`): gli osservatori del confine, come gli OP dell'11° ACR (reggimento di
cavalleria corazzata), sentono uno scoppio da 500 kg e di notte lo vedono, senza sapere di chi è. Senza il file del confine
ogni bomba conta come a ovest. *Fino alla 0.73.0*, e per i nastri di prima (regola `correzioni_0731` spenta), bastava una
bomba qualunque, anche nella RDT, dove la NATO non vede e non sente.

**La guerra** (`StatoTeatro::guerra_aperta`). O la missione è di guerra (oggi solo «Porta aperta»), o alla fine della
sortita la tensione arriva a 4 (`TENSIONE_GUERRA`, `prove.hpp:66`): il teatro resta in guerra e la campagna è fallita
(voto 1).

### E4.3.15 I nostri: autenticazione e Parol'

**Il Parol'.** Acceso col codice del giorno (`IFF_GIUSTO` = 017 in ottale; `CODICE_PAROL` = 3000, `volo_prova.hpp:1087`),
il Prizrak risponde agli interrogatori sovietici e deposita un piano «PROPRIO» noto all'est: ZGS correla la sua traccia
(§E4.3.4) e non è più ignota. Con un altro codice risponde, ma nessun piano lo aspetta: resta sconosciuto. La NATO non lo
sente.

**L'autenticazione** (`Autenticazione::passo`, una volta al secondo; dossier 26 §4). Il Prizrak è «visto» se ZGS ha la
sua traccia sconosciuta. Nel corridoio della sortita o su una via sicura nessuno chiede niente:

```
corridoio: entro 15 km dalla linea base → inizio rotta e fine rotta → base, fino a 30 min dopo la fine prevista
vie sicure: entro largo_m (8 km) dall'asse, sotto quota_max_m (2000 m), sempre    (data/aerei/prizrak/corridoi.toml)
```

Fuori, la pratica (`autenticazione.cpp`):

```
visto da (ritardo) secondi senza interruzioni         → chiede il codice di missione  (il secondo, d'emergenza, se c'è «dubbio»)
risposta entro RISPOSTA_S · f = 90 s · f               → giusto: riconosciuto per 30 min
                                                         sbagliato o scaduto: chiede il secondo, entro 60 s · f
secondo sbagliato o scaduto                            → RESPINTO: per i nostri sei un ignoto; si richiede dopo 5 min, col secondo
```

| Rigore | Ritardo prima di chiedere | f | Quando |
|---|---|---|---|
| Svegli | 15 s | 0,7 | tensione ≥ 2 o difesa NATO in allerta; c'è anche il «dubbio» |
| Normale | 60 s | 1,0 | di solito |
| Distratti | 180 s | 1,5 | un giorno su otto, di esercitazione (Rust, 1987) |

Il secondo codice: gruppo del giorno (cambia a mezzanotte) × 100 + la cifra della griglia per sfida e fascia di 6 ore.
Una sortita su cinque il comando cambia il codice di missione fra 2 e 7 minuti dopo il decollo; chi ha la radio muta non
lo sa. Ogni **lampo** emette: se il Prizrak è a ovest o entro 150 km dal confine, la NATO lo sente (prova di grado 3,
`elint:lampo`).

**Il rollio d'ala** (`Autenticazione::rollio`): tre cambi di segno del rollio oltre ±15° in 20 s, col caccia del Patto
più vicino entro 3 km e, di notte, con le luci accese; poi il caccia capisce col 70%: riconosciuto per 30 minuti.

**Respinto** il Prizrak torna nella lista dell'est, e i caccia del Patto lo trattano come un ignoto (§E4.3.7). Volume 1,
capitolo 12, §12.1.1, dice come si usa.

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Risposta, secondo codice, riconosciuto, ripete | 90; 60; 1800; 300 | s | `autenticazione.hpp:24` | STIMA |
| Rigore svegli / normale / distratti | 15 s ×0,7; 60 s ×1; 180 s ×1,5 | — | `volo_radio.cpp:314–316` | STIMA |
| Giorni d'esercitazione | 1 su 8 | — | `volo_radio.cpp:308` | STIMA |
| Codice cambiato in volo | 0,2; fra 120 e 420 s | — | `volo_radio.cpp:302` | STIMA |
| Rollio: angolo, finestra, distanza, capisce | 15°; 20 s; 3000 m; 0,7 | — | `autenticazione.cpp:45`, `:49`; `volo_radio.cpp:351` | STIMA |
| Corridoio: larghezza, fino a | 15 000 m; fine prevista + 1800 s | — | `volo_prova.hpp:1007`; `scena_missione.cpp:813` | STIMA |
| Lampo sentito dalla NATO entro | 150 000 | m dal confine | `volo_radio.cpp:382` | STIMA |

### E4.3.16 Le prove e la tensione

**Gli indizi** (`RegistroProve`, `prove.*`). Durante il volo, una volta al secondo, chi ha un fatto sul Prizrak riceve un
indizio con un grado della scala del dossier 23 §4.8 (1 rumore … 9 un uomo), una parte (NATO, Patto, civili) e una
chiave che vale una volta sola; il prefisso della chiave è la fonte.

| Fatto | Grado | Parte | Chiave |
|---|---|---|---|
| Un controllore nota la traccia ignota | 2 | la sua | `traccia:<centro>` |
| Il quadro militare l'ha avuta ignota per più di 60 s | 3 | la sua | `traccia:nastro` |
| Una chiamata su 121,5 | 3 | la sua | `traccia:appello` |
| Un ascoltatore ha identificato | 4 | NATO | `elint:<stazione>` |
| Il lampo sentito | 3 | NATO | `elint:lampo` |
| Il tasto su un canale civile | 4 | civili | `radio:tasto` |
| Il rapporto di un equipaggio | 5 | civili | `teste:<volo>` |
| Ordine, radar di bordo, a vista | 2, 3, 1 | chi ha i caccia | `caccia:…`, `occhi:caccia` |
| Identificato da un caccia | 6 e 7 | chi ha i caccia | `foto:caccia`, `sagoma:caccia` |
| Razzi, raffica, fuoco, lancio dei SAM | 6 | Patto | `spari:gun camera` |
| Radar dei SAM acceso | 3 | Patto | `est_caccia:sam` |
| Scoppi a un sito; bomba a ovest | 2 | NATO | `attacco:…` |
| Frammenti di bomba a ovest; un pezzo dell'aereo che cade | 7 | NATO; il pezzo, la parte dove cade | `frammenti:…` |
| Il rottame del Prizrak; l'aereo intero a terra di là | 8 | la parte dove cade | `rottami:aereo` |
| Una collisione | 8 | civili | `rottami:collisione` |
| Il pilota nelle loro mani, vivo o morto | 9 | NATO | `uomo:pilota` (volume 1, capitolo 3, §3.14) |

Le chiavi dell'est hanno il prefisso `est_`.

**I quattro valori** (`valori`, `prove.cpp:69–94`). Per la NATO contano anche gli indizi dei civili.

```
rilevato   = R[grado massimo],  R = (0; 0,2; 0,5; 0,7; 0,7; 0,8; 1; 1; 1; 1) per i gradi 0…9;  1 se c'è un «attacco»
correlato  = 1 se grado massimo ≥ 6 o fonti ≥ 3;  0,7 con 2 fonti;  0,3 con 1;  0 senza
attribuito = 1 − Π (1 − w(grado)),   w(4) = 0,15, w(6) = 0,35, w(7) = 0,55, w(8) = 0,9, w(9) = 1, gli altri 0
intenzione = 0,8 con un uomo, 0,5 con un attacco, se no 0;  +0,2 e almeno 0,3 dal terzo punto sulla carta
```

**La negabilità** (`giudica`, `prove.cpp:203–207`), dalla NATO: crisi se c'è un rottame o un uomo a terra (gradi 8–9,
NATO o civili); «sanno chi è stato» con attribuito ≥ 0,6; «sospettano» con attribuito ≥ 0,25 o intenzione ≥ 0,4;
«qualcuno ha visto qualcosa» con rilevato ≥ 0,5. Il voto di una missione di pace perde 0, 0, 1, 2, 3.

**La tensione** che il volo aggiunge (`giudica`, `prove.cpp:101–181`), PROPOSTA DI GIOCO:

| Che cosa | Tensione |
|---|---|
| Un rottame o un uomo a terra | +2 |
| Un testimone | +0,2 |
| Il tasto | +0,5 |
| Un'emissione identificata (anche il lampo) | +0,1 |
| Un Alpha reale (chiave `caccia:` della NATO) | +0,3 |
| Foto o sagoma | +0,3; +0,5 se la mostrano (25%) |
| Scoppi a un sito o una bomba | +0,5; +0,5 con i frammenti |
| Edifici civili colpiti; un sito protetto | +0,2; +0,5 |
| Il terzo punto sulla carta (`serie` ≥ 3) | +0,5 |
| Un caccia caduto al rientro (P = 0,002 per ora di caccia in aria per il Prizrak) | +0,4 |

Una traccia vale un punto sulla carta (`serie + 1`). Fra le sortite la tensione cala:

```
T(h) = T₀ · exp(−h / 336)        h ore di guerra passate;  si dimezza in 336 · ln 2 = 233 h ≈ 9,7 giorni   (stato_teatro.cpp:58)
```

**Le soglie** (`nome_tensione`, `prove.cpp:98`): calma sotto 0,5; qualche domanda da 0,5; allerta da 1; crisi da 2;
guerra a 4. Le soglie 1 e 2 sono quelle dei caccia (§E4.3.7), dell'E-3 (§E4.3.6) e del rigore dei nostri (§E4.3.15).

### E4.3.17 La radio, per quel che decide

Della radio (`radio.*`) qui interessa la logica: ogni frase nasce da un fatto, e alcune frasi sono decisioni.

- **Le deviazioni** del controllore passano per la radio: il volo vira quando ha ripetuto; chi ha perso la radio non
  vira.
- **La chiamata su 121,5** (`appello_previsto`, `volo_radio.cpp:603`). Quando una chiamata ai militari arriva a ovest,
  col 60% (`P_APPELLO`) parte 3–8 minuti dopo (`180 + 300 U` s) una chiamata «a tutte le stazioni, aereo non
  identificato» sulla traccia sconosciuta più vecchia del quadro militare, o se non c'è di quello civile. Se in quel
  momento non c'è nessuna traccia sconosciuta, tace. Dice la posizione **della traccia**; se la traccia è a ovest e fra
  300 s sarebbe a est, comincia con BRASS MONKEY.
- **La guida dei caccia** (§E4.3.7): ogni 20 o 30 s, col capo in vettore.
- **Il tasto** emette: chi è in frequenza lo sente e resta una prova (§E4.3.16).

## E4.4 Parametri

I parametri di ogni sottomodello sono nelle tabelle accanto ad esso (§E4.3.4, §E4.3.5, §E4.3.7, §E4.3.10, §E4.3.12,
§E4.3.15). Qui le tabelle dei dati che mancano.

*Tabella scritta a mano da `data/traffico_aereo/militari.toml` (0.72.6), `[[allarme]]`.*

| Sito | Base | Tipo | Nominativo | Radar di bordo | Pronto | Separazione | Autonomia | Fonte | Conf. |
|---|---|---|---|---|---|---|---|---|---|
| BITBURG | Bitburg | F-15C | LIMA ALPHA | APG-63 | 300 s | 15 s | 90 min | dossier 23 §3.8 | [A] |
| SOESTERBERG | Soesterberg | F-15C | LIMA GOLF | APG-63 | 300 s | 15 s | 90 min | dossier 23 §3.8 | STIMA il pronto, [M] la separazione |
| WILDENRATH | Wildenrath | Phantom FGR.2 | BATTLE FLIGHT | AWG-12 | 300 s | 20 s | 70 min | dossier 23 §3.8 (2 o 5 min) | [A] |
| NEUBURG | Neuburg | F-4F | ALARMROTTE | APQ-120 | 600 s | 20 s | 70 min | dossier 23 §3.8 (5–15 min) | STIMA |
| WITTMUND | Wittmund | F-4F | ALARMROTTE | APQ-120 | 600 s | 20 s | 70 min | idem | STIMA |
| KOETHEN_DHS | Köthen | MiG-23 | 214 | Sapfir-23 | 300 s | 20 s | 40 min | come la NVA | STIMA |
| HOLZDORF_DHS | Holzdorf | MiG-21 | 714 | RP-21 | 240 s (300 di notte) | 20 s | 35 min | dossier 23 §3.13 | [M] |
| NOHRA_ELI | Nohra | Mi-24 (lento) | 336 | — | 420 s | 20 s | 60 min | caso del 1983 | STIMA |

Con `radar_fino_alla_0_72_5` i nastri di prima della 0.72.6 tornano all'APG-63 per tutti gli F-4. TAS dei tipi
(`militari.toml`, `[[tipo]]`): F-15 470 kt, F-4 450, MiG-23 520, MiG-21 480, Mi-24 135, E-3 330.

I radar di chi guarda (portata, giro, elaborazione, secondario, interrogatore) sono nella tabella dei file del C1: qui
conta chi legge le loro tracce, cioè la tabella dei centri (§E4.3.4), la catena (§E4.3.10) e i caccia (§E4.3.7).

*Tabella scritta a mano da `data/traffico_aereo/rete.toml` (0.72.6), `[regole]`.*

| Parametro | Valore | Fonte | Confidenza |
|---|---|---|---|
| `ritardo_probabilita` | 0,08 | dossier 23 §2.4 (Pan Am 1984, 91,8% in orario) | [M] |
| `ritardo_max_min` | 45 | — | STIMA |
| `transponder_guasto` | 0,005 | dossier 23 §6.4 | STIMA |
| `assorbe` | 0,4 | dossier 23 §8.4 (30–50%) | STIMA [B] |
| `fine_settimana` | 0,8 sabato, 0,7 domenica | dossier 23 §2.6 | STIMA |
| `profilo` (decolli per ora, 0–23) | 0,1 0,1 0,05 0,05 0,1 0,4 1,3 1,5 1,2 1,0 … 1,0 0,9 0,6 0,3 0,2 | dossier 23 §2.3 (Francoforte, aprile 1983) | [M] |

I tassi degli imprevisti sono nella tabella del §E4.3.1 (`[imprevisti]`, dossier 23 §4.1, ordini di grandezza moderni o
americani: STIMA).

## E4.5 Cosa si sente in gioco

Il volume 1, capitolo 10, §10.9, elenca i punti deboli. Qui i numeri che li fanno, e qualche conseguenza meno ovvia.

- **I tempi di uno scramble** (CALCOLO dai parametri). Sopra Fulda, in calma: la traccia diventa una pratica 180 s dopo
  il primo contatto (il confronto di 60–180 s è già finito); l'ordine 60–120 s dopo; Bitburg è scelta perché
  300 s + 232 km / 242 m/s = 1258 s battono Neuburg (600 s + 232 km / 232 m/s = 1602 s); in pista 300 s; in volo
  232 km a 278 m/s, 14 minuti. In tutto 23–25 minuti dal primo contatto. In allerta (tensione ≥ 1) 20–22; in crisi
  (≥ 2) 19–21.
- **La traccia che si spezza.** 40 s senza battute cancellano la traccia: il numero è nuovo, il confronto e i 180 s
  ripartono. Per un caccia già in aria la pratica vive 300 s senza traccia, ma una traccia nuova è un'altra pratica.
- **In allerta gli echi falsi fanno alzare i caccia.** In calma un eco falso vive al massimo 180 s e non arriva mai
  all'età della pratica. Con tensione ≥ 1 bastano 60 s: un eco falso che va oltre 25 m/s ed è entrato di 5 km può
  impegnare una delle due pratiche della NATO. I caccia arrivano sul punto, non trovano niente, girano 90 s e tornano.
- **Due pratiche per parte.** Con due tracce sconosciute già in lavoro, la terza aspetta anche se è la vostra.
- **Il civile vi nota in media dopo due minuti** col settore scarico (oltre i 35 s di età): la prova lo misura in 152 s.
  Col settore carico 283 s; un jet che taglia le rotte, 99 s. Una volta notati, la chiamata ai militari parte con il
  30% di giorno nei feriali e il 10% altrimenti, e arriva 2–10 minuti dopo.
- **Il centro sa dove siete, la batteria no.** Il centro manda la batteria sulla posizione vera del Prizrak (o sull'eco
  falso più vicino): l'HPI si punta dove siete, ma agganciare resta affare della sua fisica. Nascondersi al PAR e al
  CWAR non basta, se il TPS-43E o l'E-3 vi hanno e il centro è vivo.
- **Zittire Lauda non ferma i caccia.** Il quadro che li alza continua a ricevere le tracce dai radar.
- **Il CWAR non separa per distanza.** Per nascondersi dietro un aereo di linea davanti al CWAR conta solo la velocità
  radiale: nella stessa direzione del fascio, con un aereo più grosso entro 10 m/s di velocità radiale, la vostra eco
  sparisce anche a chilometri di distanza da lui.
- **Il caccia del Patto spara a colpi.** Dalla prima raffica mirata, una raffica ogni 12 s con il 20%: in un minuto in
  coda, cinque raffiche, `1 − 0,8⁵` = 67% di almeno un colpo (CALCOLO). Il primo colpo libera anche i SAM dell'est.
- **Il Kub manca chi gli sfugge.** Il colpo si decide all'arrivo e vale solo se il radar di tiro vi ha ancora in
  traccia: rompere l'aggancio durante i 40 s di volo annulla il colpo.
- **Una bomba a ovest libera le batterie.** In pace le armi si liberano 20 s dopo la prima bomba a ovest del confine o su un
  pezzo NATO; una bomba nella RDT entro 10 km dalla linea mette solo in allerta, più lontano non la sente nessuno.
- **La tensione dura.** Un caccia NATO che vi identifica lascia attribuito 0,71 (`1 − 0,65 · 0,45`) e tensione +0,6 o
  +1,1; dopo dieci giorni ne resta metà.

## E4.6 Limiti noti

**Semplificazioni del modello.**

- Un controllore per centro, senza settori, carico di lavoro reale né stanchezza; il controllore militare non ha un tempo
  suo e non decide niente: lo scramble legge il quadro.
- L'MCC di Lauda è insieme il CRC del settore: un solo quadro NATO per caccia e batterie, che continua a lavorare anche
  col centro distrutto.
- Il centro manda la batteria sulla posizione **vera** del Prizrak, senza l'errore della battuta (`dove_mira`,
  `difesa.cpp:526–535`); solo un eco falso ha la posizione del radar.
- L'identificazione non sbaglia mai: ogni radar conosce il codice di chi vede, anche senza interrogatore (CWAR, HPI,
  radar di bordo e di tiro), e nessuna risposta si perde salvo il guasto annunciato. Il dossier 04 §4.5 dice che l'IFF
  delle batterie funzionava spesso male [B].
- Un radar distrutto si spegne e tiene le tracce che aveva (`Radar::passo` esce subito da spento): dalla 0.73.1 centro,
  catena e `dove_mira` non le leggono più (`difesa.cpp:544`, `:591`), come già quadri e Beryoza. Per i nastri di prima
  (regola `correzioni_0731` spenta) un PAR, un CWAR o un TPS-43E distrutto mentre vi tracciava teneva il centro
  «informato» e la batteria «scoperta» per sempre.
- Una batteria ingaggia un bersaglio alla volta, con un HPI solo; il secondo HPI serve solo se il primo è perso.
- Un illuminatore non si aggancia mai all'aereo sbagliato; un missile non può colpire un civile.
- Le batterie sono sempre pronte: niente prontezza di pace «a 20 minuti».
- I caccia si alzano sempre in coppia, una per sito; una pratica che non trova un sito libero all'ora dell'ordine resta
  senza caccia per sempre.
- Il caccia «sa» che cosa c'è dietro la traccia quando ci arriva (per decidere se c'è qualcosa da vedere), ma lo guida
  solo la traccia o il suo radar.
- I caccia volano con una cinematica semplice (`muovi`), non col modello di volo di B1, e non scendono sotto 150 m dal
  suolo (40 m gli elicotteri): non urtano il terreno.
- Nessuna CAP; nessuna azione oltre l'identificazione e la scorta: niente atterraggio imposto dalla NATO, niente
  inseguimento oltre il confine.
- I SAM dell'est ingaggiano solo il Prizrak, non si colpiscono e non hanno traiettoria; i loro siti sono STIMA.
- Le colonne e il traffico stradale non sparano; il traffico stradale non guarda il cielo.
- Il corridoio concordato per i caccia del Patto (`ReazioneAerea::corridoio`) c'è, ma nessuna missione lo usa.
- I punti sulla carta (`serie`) si contano su tutto il teatro, non per settore come dice il volume 1, capitolo 10, §10.6.
- Il confine che decide il lato di una bomba è una linea sola, senza la fascia di sicurezza: una bomba a 9 km nella RDT e
  una a 100 m danno la stessa allerta, e gli osservatori non dipendono dalla luce né dal vento.
- L'ora dei militari in sala è l'ora del gioco, non l'ora Zulu del dossier; il tramonto, senza la mezz'ora dopo.

**Differenze fra codice e dossier** (vale il codice).

| Che cosa | Dossier | Codice |
|---|---|---|
| Missili HAWK per volta | 1 ogni 3 s, 2 bersagli per batteria (04 §2.13, §6.4) | 1 alla volta per batteria, il successivo 5 s dopo la fine del precedente; 1 bersaglio (`difesa.cpp:669–670`; `slice_fulda.toml:24`) |
| Ritardi del centro | 10–30 s e 15–60 s (04 §6.4) | 20 e 30 s fissi, i valori medi (`slice_fulda.toml:31–32`) |
| Prontezza HAWK in pace | «20 minuti», pronta in 8 (04 §4.6, §6.4) | sempre pronta |
| Weapons hold | non sparare salvo autodifesa (04 §4.4) | in pace nessun lancio, neanche in autodifesa, finché non esplode una bomba a ovest o su un pezzo NATO (`difesa.hpp:168`, `difesa.cpp:670`); l'autodifesa vale solo contro l'assegnazione del centro (`difesa.cpp:604`) |
| QRA di Bitburg | 4 aerei, 2 coppie (23 §3.8) | 1 coppia per sito (`caccia.cpp:169–172`, `:187`) |
| Turno di Köthen | zveno di 4 (23 §3.13) | coppia (`caccia.cpp:187`) |
| Guasti del Patto | ×2–3 rispetto alla NATO, STIMA (23 §3.14) | lo stesso 2% (`traffico_aereo.cpp:1408–1409`) |
| Militari in sala | 06:45Z–SS+30 (23 §1.8) | 06:45 dell'ora del gioco – tramonto (`volo_prova.cpp:2858`) |
| Armi dei caccia NATO nel piano armi | «un missile astratto: portata, `missile_ms`, `p_colpo` = 0,4» (`docs/07_progetto_armi_e_balistica.md` §3) | i caccia NATO non sparano; quei campi sono dei SAM dell'est (`caccia.hpp:40`); il colpo del Patto ha `P_COLPO` = 0,2 (`caccia.cpp:26`) |

## E4.7 Casi di prova

Dai test automatici in `engine/test/`, che passano alla 0.73.1. Fra parentesi i numeri che la prova stampa alla 0.72.6; i casi svolti sono nel
§E4.5 e nelle righe qui sotto.

| File, caso | Che cosa controlla, coi numeri |
|---|---|
| `prove_traffico_aereo.cpp`, "traffico aereo: il cielo sopra Fulda torna con le stime del dossier 23" | Un mercoledì: 120–190 voli sopra Fulda (153); 5–14 l'ora fra le 6 e le 22 (8,3); al più 2 l'ora fra le 2 e le 5 (0); almeno 2 l'ora fra mezzanotte e le 2, la posta (3); la domenica meno, senza posta; Francoforte 300–800 movimenti (462) |
| `prove_traffico_aereo.cpp`, "traffico aereo: lo stesso seme e lo stesso giorno danno lo stesso calendario, un altro no" | Il determinismo del calendario |
| `prove_militari.cpp`, "militari: l'esercizio Tango e il flush: rari, come nel dossier" | In un anno Tango in 6–26 giorni (14 su 261 feriali; CALCOLO 13); flush in 2–14 giorni (4), 15–40 aerei (24) in meno di 15 min (805 s = 23 × 35) |
| `prove_militari.cpp`, "militari: chi ha un guasto torna, il gregario gli sta dietro, e lo dice sul soccorso" | Coi guasti ×10 il capo finisce a meno di 2 km dalla base, col 7700; il gregario entro 15 km; PAN PAN sul soccorso |
| `prove_voli_vivi.cpp`, "voli vivi: in volo. Di giorno, chi ti vede arrivare scansa e lo dice alla radio" | Chi fa rapporto vira sempre; qualcuno passa al livello pieno |
| `prove_voli_vivi.cpp`, "voli vivi: di notte le luci di navigazione forti ti fanno vedere come di giorno; spente quasi mai (0.72.6)" | Più rapporti con le luci forti che senza |
| `prove_quadro_radar.cpp`, "quadro radar: il militare dà un nome in 1–3 minuti a chi ha un piano, il civile subito, e due radar fanno una traccia sola" | Tre aerei e due radar fanno tre tracce; nome militare fra 60 e 200 s (107,8 s: U = 0,40), civile entro 5 s (0,8 s); il muto sconosciuto dopo almeno 60 s (89,2 s); il 7000 è VFR; la traccia del volo di linea ha la quota del modo C, sta entro 6 km e ha la velocità entro 50 m/s |
| `prove_quadro_radar.cpp`, "quadro radar: chi vola dentro la cella di un aereo di linea non ha un'eco sua, chi sta fuori sì" | Svolto in C1 |
| `prove_controllore.cpp`, "controllore: prima di tre battute non ci fa caso; col settore carico ci mette di più; su un jet che taglia le rotte subito" | Media su 30 semi: scarico oltre 55 s (152 s; atteso 35 + 120), carico almeno 1,5 volte (283 s), jet meno del carico (99 s; atteso 35 + 50) |
| `prove_controllore.cpp`, "controllore: chi gli viene incontro a volte lo avvisa e lo sposta; il volo torna sul piano e arriva dopo" | 30° per 180 s: oltre 5 km dal piano, arrivo meno di 2 min dopo, poi di nuovo sul piano; vicino all'arrivo non si devia |
| `prove_controllore.cpp`, "falsi allarmi: nascono, fanno traccia, finiscono, e dietro non c'è nessuno" | Con 200 l'ora, eco falso in traccia in più di 5 minuti su 30 (30), senza codice e con id negativo; spenti, niente |
| `prove_controllore.cpp`, "scambi di traccia: chi non risponde finisce sotto un volo vicino, e si riapre; due etichette si scambiano e tornano" | In 20 min almeno una fusione (9) e uno scambio (10); le etichette tornano giuste |
| `prove_controllore.cpp`, "transponder: un guasto annunciato non è un problema per la difesa, ha un nome per posizione; l'est non sente gli occidentali" | Al più il 2% di muti (2 su 592); il muto annunciato correlato col suo nome; l'interrogatore sovietico sente il Tu-154 e non l'occidentale |
| `prove_controllore.cpp`, "confine: a est la RDT; chi non risponde è un problema solo dalla parte sua" | La stessa eco sopra Erfurt è «oltre» per l'ovest e sconosciuta per l'est |
| `prove_awacs.cpp`, "E-3: l'orbita è un ippodromo continuo, alla sua velocità, e torna su se stessa" | Nessun salto oltre 170 m in 1 s, sempre a 9150 m, chiusa dopo un giro |
| `prove_awacs.cpp`, "E-3: in crisi l'orbita c'è giorno e notte e il Prizrak di sbieco è in traccia; spento per i nastri di prima" | Tensione 1, alle 3 di notte: NATO 51 in orbita, il Prizrak in traccia entro 90 s. Il caso del radar contro il Prizrak è svolto in C1 e C3 |
| `prove_militari.cpp`, "militari: lo scramble NATO: Alpha, 5 minuti, decollo a coppie, in zona in 22–30 minuti (§3.10)" | (La prova mette la traccia sul quadro da 300 s.) Ordine fra 60 e 121 s (85 s), da Bitburg; decollo 300 s dopo l'ordine (385 s); gregario 15 s dopo; in vista fra 15 e 30 min (1000 s); nessun colpo; BOGEY, AIRBORNE, TALLY e la chiamata su 121,5 |
| `prove_militari.cpp`, "militari: il MiG-23 del 1989: il più vicino, a nord Soesterberg; scorta senza sparare, fino al carburante" | Soesterberg; capo entro 800 m, gregario fra 800 e 4000 m; nessun colpo; rientro per carburante |
| `prove_militari.cpp`, "militari: il Piper del 1983: lento, basso, di giorno: elicotteri; razzi, raffica, poi fuoco, in quest'ordine, e non oltre il confine" | Mi-24 da Nohra; in vista a 527 s, razzi a 688, raffica a 730, fuoco a 779: meno di 6 min fra razzi e fuoco; la guida in metri |
| `prove_militari.cpp`, "militari: veloce e alto: lo zveno, non gli elicotteri. Oltre il confine non lo segue" | Nessun elicottero; i caccia del Patto restano entro 15 km dal confine |
| `prove_militari.cpp`, "militari: un eco falso: si decolla, si arriva, non c'è niente, si torna. Di notte a luci spente non ti vede da lontano" | Decollo, niente in vista, rientro; una traccia sparita dopo 30 s non dà ordini |
| `prove_militari.cpp`, "militari: gli sconfinamenti di pochi km si contano e basta; chi entra davvero fa alzare" | L'elicottero del BGS 2 km oltre: un avvicinamento, nessun ordine; delle pattuglie meno di un campione su 200 oltre 5 km (8 su 7572) |
| `prove_militari.cpp`, "militari: un'ora di pace, col Prizrak che non si vede: nessuno scramble" | Al più uno scramble in due ore |
| `prove_militari.cpp`, "militari: in volo. Un Prizrak visibile fa decollare i caccia veri, si sente la guida e la Beryoza li sente" | La catena intera nel volo, deterministica |
| `prove_militari.cpp`, "caccia: gli F-4 d'allarme coi loro radar (0.72.6)…" | APQ-120 a Neuburg e Wittmund (non Doppler, senza vista in basso), AWG-12 a Wildenrath, APG-63 per i nastri di prima |
| `prove_militari.cpp`, "militari: il corridoio concordato: l'est lascia passare" | Nessun ordine e nessun colpo |
| `prove_militari.cpp`, "militari: i SAM: in pace tracciano e non lanciano finché il caccia non ha sparato; in guerra sì" | Sopra Ohrdruf il radar si accende a 73 s; in pace nessun lancio senza fuoco del caccia; in guerra lancio a 79,7 s, 6,3 s dopo, ed esito; con 10⁻⁵ m² nessun lancio |
| `prove_militari.cpp`, "militari: è dei nostri: il caccia del Patto che lo stava raggiungendo rientra, e non fa più niente" | Dopo `richiama_prizrak`, nessun razzo e nessun fuoco |
| `prove_armi_scena.cpp`, "difesa: il centro assegna il bersaglio a una batteria sola, coi suoi ritardi; le altre aspettano, salvo l'autodifesa" | Il centro sa almeno 20 s dopo la prima traccia e assegna Wildflecken, la più vicina; la batteria della missione, a 26–30 km, resta a riposo 90 s; senza tracce per 60 s il centro dimentica |
| `prove_armi_scena.cpp`, "difesa: via le antenne di Lauda il centro tace, e ogni batteria fa da sé" | Un colpo a 500 m non basta; al centro delle antenne sì |
| `prove_armi_scena.cpp`, "difesa: gli altri siti del teatro si accendono a richiesta, ogni batteria per sé" | Flechtdorf, oltre l'ingaggio, non illumina |
| `prove_prove.cpp`, "pace: la batteria segue e aggancia, ma non lancia prima del primo colpo" | Armi ferme; 25 s dopo una bomba, libere |
| `prove_prove.cpp`, "pace, 0.73.1: una bomba nella RDT non libera le armi NATO, vicino al confine accende l'allerta; a ovest o su un pezzo NATO le libera" | Sul confine di `rete.toml`: Erfurt 55,6 km a est, niente dopo 25 s; Geisa 4,6 km dalla linea, allerta e armi ferme; Fulda 17 km a ovest, armi libere; su un HPI col lato dell'est, libere; Erfurt con la regola spenta, libere come fino alla 0.73.0 |
| `prove_armi_scena.cpp`, "difesa, 0.73.1: un radar di scoperta distrutto non dice più al centro le tracce che aveva quando si è rotto" | Terreno piatto; il Prizrak a 1200 m, 28 km a ovest dell'HPI di Wildflecken, a 150 m/s finché il centro lo sa (entro 150 s); si distruggono PAR, CWAR e TPS-43E mentre lo tracciano e lo si porta a 500 km: dopo 60 s con la regola il centro non sa più, senza la regola sa ancora |
| `prove_rotta.cpp`, "Relyef: il lobo davanti si sente…" e "Relyef: due ascoltatori fanno il punto…"; `prove_missione.cpp`, "vista, nodo 36…" e "manopole: UV…" | Svolti in C5 e C4. Qui contano: la Wasserkuppe identifica dopo 8 s; l'allerta non c'è subito, c'è 25 s dopo |
| `prove_autenticazione.cpp`, "autenticazione: nel corridoio e se nessuno ti vede non si chiede; prima il codice di missione, poi l'emergenza, poi respinto" | Sbagliato il primo, si chiede il secondo; senza risposta per 61 s, respinto; dopo 5 min di nuovo il secondo, e quello giusto dà mezz'ora |
| `prove_autenticazione.cpp`, "autenticazione: il rigore. Si aspetta prima di chiedere, e con quanto tempo" | Distratti: richiesta a 181 s, 135 s per rispondere; svegli: a 16 s, 63 s; persa la traccia si riparte |
| `prove_autenticazione.cpp`, "autenticazione: esercitazioni in certi giorni, non in tutti" | 21–79 giorni l'anno (atteso 365/8 ≈ 46) |
| `prove_autenticazione.cpp`, "autenticazione: il rollio d'ala: tre inversioni in 20 s, col caccia vicino; di notte con le luci" | Lontano no; a 2 km sì alla terza inversione; in 30 s no; di notte solo con le luci |
| `prove_militari.cpp`, "militari: il Parol' e l'autenticazione…" | Nella RDT: spento e muto, almeno un ordine; codice 017, nessuno; 021, almeno uno; spento ma con la risposta giusta, nessuno |
| `prove_prove.cpp`, "prove: quattro valori separati, non un livello d'allarme" | Una traccia: rilevato 0,5, correlato 0,3; un testimone porta il correlato a 0,7 e resta «qualcuno ha visto qualcosa»; una foto attribuisce oltre 0,3 e correla a 1 |
| `prove_prove.cpp`, "prove: in pace pesano sul voto, in guerra no. La tensione resta, e passa col tempo" | Dopo 336 h, 2 diventa 2 · e⁻¹ ≈ 0,74; i punti sulla carta restano |
| `prove_prove.cpp`, "pace: le missioni sono da negare, solo Porta aperta è guerra; le armi restano ferme finché non cade una bomba" | Cinque missioni di pace, una di guerra |

**Senza test**: la separazione in volo del controllore, la chiamata su 121,5 e BRASS MONKEY, l'allerta da un militare
col guasto, gli occhi delle colonne di giorno.

## E4.8 Fonti

- Dossier 04: §2.3 e §2.13 (catena I-HAWK), §3.1 (E-3), §4.1 (MCC di Lauda), §4.4 (stati di controllo delle armi e
  allarme), §4.6 (QRA e procedure di pace), §6.4 (set minimo della slice e ritardi).
- Dossier 06: §6.1 (ESM a una via), §8.1 (mezzi NATO, ESM terrestri come lacuna), §9.3 (E-3 contro il Prizrak).
- Dossier 07: §5.2–§5.3 (Andrews, soglia di contrasto).
- Dossier 11: §3 (F-4F e APQ-120, FGR.2 e AWG-12, orbite di E-3 e cisterne).
- Dossier 13: §4.2 (Kub e Krug), §8.2 (Parol'), §8.5 (amico senza risposta).
- Dossier 23: §1.8 (coordinamento civile-militare), §2.3–§2.6 (profilo e volumi), §3.7–§3.17 (pattuglie, QRA, catena,
  tempi, DHS, routine sovietica, identificazione, missioni), §4.1–§4.8 (imprevisti, guasti, casi, conseguenze, scala
  delle prove), §6.7–§6.14 (controllore, vista, rapporti, shadowing), §8.1–§8.4 (quattro valori, catene, generatore).
- Dossier 26: autenticazione, corridoi, vie sicure, rigore, rollio d'ala.
- Progetto `docs/06_progetto_mondo_vivo.md` §3 e §8; piano armi `docs/07_progetto_armi_e_balistica.md` §3–§4 (nodi
  78–80).

## E4.9 Armi e reazione NATO (nodo 82, 0.82.0)

*Regola `nato_082` (A1, §A1.3.8); alla 0.82.1 la regola `correzioni_0821` per la guida da terra dei caccia (§E4.9.4) e i dati degli AIM ritarati sulle fonti (§E4.9.3). Riferimenti: dossier 30 per intero, 23 §3 e §8.1, 31, 04 §2 e §4, 06 §3; piano
`docs/07_progetto_armi_e_balistica.md` §6 «Nodo 82»; catalogo B7, B9, B10, B11, B82, D19 (parte NATO), D37, D43, D49, C10 (parte
NATO). Codice: `engine/app/nato.hpp`, `nato.cpp` (schema, dati, reparti e sensi), `nato_armi.cpp` (armi in volo, esiti, caccia),
`volo_nato.cpp` (il collegamento col volo), e i ganci in `difesa.*`, `caccia.*`, `colonne.*`, `traffico_aereo.*`,
`missione.cpp`. Dati: `data/scenari/nato_fulda.toml`, `data/armi/` (26 file nuovi), `data/radar/` (9 file nuovi),
`data/sensori/firma_ir.toml` (la classe `prizrak`). Prove: `engine/test/prove_nato*.cpp`.*

*Livello di dettaglio: quello di un gioco (piano 07 §2). I missili sono punti materiali del motore balistico del capitolo D1,
con la navigazione proporzionale che c'è; qui si decide soltanto se chi li guida vede ancora il bersaglio. Nessuna legge di
guida più fine, nessun dettaglio di cercatori, spolette o testate oltre ciò che serve al comportamento in gioco. Niente
contromisure: ogni missile dice soltanto, come dato per il nodo 83, che cosa lo ingannerebbe (`guida.inganno`).*

### E4.9.1 Lo schema d'ingaggio com'è nel codice

`SchemaNato` (`nato.hpp`, `nato.cpp`). È la tabella del dossier 30 §8.2, **PROPOSTA DI GIOCO** (catalogo C10, parte NATO),
costruita sui fatti del 30 §8.1: gli stati WEAPONS HOLD, TIGHT e FREE dell'ATP-42 come li riportano i FM 44-3 (1981) e
44-1-2 (1984) [A]; «the right of self-defense is never denied» [A]; l'aereo basso e non identificato che in TIGHT «non si
ingaggia: lo si segue» [A]. Nessuna fonte lega i livelli d'allerta agli stati delle armi.

**Il livello** lo dà il volo (`VoloProva::livello_nato`): *guerra* se la missione è di guerra o il teatro è in guerra aperta; *allerta* se la tensione del teatro è almeno 1 (da lì `nome_tensione` dice
«allerta»); altrimenti *pace*. Vale per tutto il volo: la tensione cambia fra una sortita e l'altra, non dentro.

**Lo stato delle armi** (`SchemaNato::stato`), per categoria e per ora:

```
armi di reparto:  HOLD sempre (sparano solo per autodifesa)
guerra:           FREE
allerta:          caccia TIGHT; SAM e corto raggio TIGHT, e FREE da t_free (se c'è stato un attacco)
pace:             SAM: HOLD, e TIGHT da t_tight (se c'è stato un attacco); corto raggio e caccia: HOLD
```

**Un attacco** (`SchemaNato::attacco(t, x, y)`) è un colpo del Prizrak a ovest del confine o su cose della NATO: una bomba, un
missile a terra, una raffica su un sito o su una colonna (`VoloProva::nato_colpo`). Il primo fissa i ritardi, estratti dal seme
della sortita dentro le coppie del dossier:

| Ritardo | Pace | Allerta | Guerra | Natura |
|---|---|---|---|---|
| Autodifesa di chi è attaccato | subito | subito | subito | [A] il principio |
| Gli altri siti a TIGHT (`t_tight`) | 180–600 s | 60–180 s | — | PROPOSTA DI GIOCO (30 §8.2) |
| TIGHT → FREE dal RADC (`t_free`) | — | 120–600 s | già FREE | PROPOSTA DI GIOCO |
| Allarme fino alla squadra a corto raggio (ADCN → EWBN) | — | 60–120 s | 30–90 s | PROPOSTA DI GIOCO (30 §7) |
| Il SOC autorizza il caccia che ha identificato | mai | 30–60 s | — | STIMA |

**Chi è attaccato** (`attaccato`): ogni reparto entro `autodifesa_m` = 3000 m (STIMA) da un colpo. Per i caccia l'attacco è un
lancio o una raffica contro uno della coppia (`attacco_a_caccia`).

**Il permesso** (`puo_sparare`) torna sempre un sì o un no **col perché**, che finisce nel debriefing:

```
attaccato (lui, il suo reparto)                     → sì: «autodifesa: …»
armi di reparto, non attaccate                      → no
FREE                                                → sì: «WEAPONS FREE: non è identificato come amico» (caccia: «guerra: non risponde al Mode 4»)
TIGHT, caccia                                       → sì solo a vista, identificato, dopo il ritardo del SOC
TIGHT, non ha attaccato e nessuno l'ha identificato → no: «… lo si segue e non si spara»
TIGHT, corto raggio che non lo vede                 → no: «i criteri d'ostilità sono visivi, e non lo vede»
TIGHT, ha attaccato (o identificato, in allerta)    → sì: «WEAPONS TIGHT: ostile, ha attaccato forze amiche»
HOLD                                                → no: «WEAPONS HOLD: in pace si insegue e non si spara»
```

Chi tiene il Prizrak e non può sparare lo **riferisce** (evento `riferito`, al più una volta al minuto per reparto): è una
prova in più (grado 3 per un radar, 1 per chi lo vede), e una riga del debriefing.

**L'I-HAWK** passa dallo stesso schema (`DifesaAerea::schema_nato`, `libera`, `perche_libera`): in una missione di pace la
batteria attaccata lancia subito, le altre da `t_tight`. Alla 0.81 (e con la regola spenta) l'allarme faceva il giro in 20 s
per tutte (§E4.3.14).

### E4.9.2 I reparti e i loro sensi

`ArmiNato` tiene i **pezzi** (`PezzoNato`): una batteria Nike o Patriot, un Roland, un Gepard, una squadra. In pace il corto
raggio è `in_caserma` (non c'è: non guarda, non si disegna) e dei SAM c'è solo la batteria con `pronta_in_pace`; in allerta e
in guerra sono tutti in posizione dall'inizio del volo. Ogni sistema (`[[sistema]]` di `nato_fulda.toml`) dice come scopre
(`senso`) e chi tiene il bersaglio per sparare (`puntamento`):

| Sistema | Senso | Puntamento | Reazione | Fra due colpi | Pronti + scorta | Ricarica | In volo insieme |
|---|---|---|---|---|---|---|---|
| Nike Hercules | radar HIPAR | radar TTR | 34–38 s [M] | 11 s [M] | 9 + 9 (STIMA) | 600 s (STIMA) | 1 [M] |
| Patriot | AN/MPQ-53, settore 90° | lo stesso radar | 15–25 s (STIMA) | 3 s (STIMA) | 32 + 0 [A] | 900 s (STIMA) | 2 |
| Roland 2 | radar di ricerca | radar; ottica di riserva di giorno [A] | 8–10 s [M] | 4 s [M] | 2 + 8 [A] | 10 s [A] | 1 |
| Chaparral | FAAR per radio, occhi | FLIR e cercatore IR | 10–15 s (STIMA) | 5 s | 4 + 8 [A] | 300 s (STIMA) | 1 |
| Gepard | radar MPDR 12 | radar di tiro | 6–10 s (STIMA) | 1 s | 640 colpi [A] | 900 s (STIMA) | — |
| M163 Vulcan | FAAR, occhi | ottico, solo di giorno [A] | 5–8 s (STIMA) | 1,5 s | 1200 + 800 [M] | 600 s (STIMA) | — |
| Stinger | FAAR, occhi | occhi e cercatore IR | 5–8 s [A] | 5 s [B] | 4 + 2 [A] | 10 s [A] | 2 |
| Redeye | occhi | occhi e cercatore IR, solo di coda [A] | 6–10 s (STIMA) | 8 s | 2 + 2 (STIMA) | 20 s | 1 |
| Rh 202 da 20 mm | occhi | ottico | 5–8 s (STIMA) | 1,5 s | 200 colpi (STIMA) | 600 s | — |
| M2, M242, armi individuali | occhi | ottico | 3–8 s (STIMA) | 2–3 s | un nastro | — | — |

**I sensi.**
- *Radar*: gli stessi oggetti `Radar` del capitolo C1, coi file nuovi di `data/radar/` (portate di riferimento del dossier 04
  §2, RCS di riferimento e fascio STIMA). Il Prizrak ha la sua firma (C3): è da lì che esce meglio, non da una probabilità.
- *FAAR*: un `Radar` per reparto che lo ha. Quando apre la traccia, dopo il ritardo d'allarme dello schema i pezzi entro
  15 km (STIMA) sono `allarmati`: guardano dalla parte giusta (β × 3, STIMA) e il FLIR del Chaparral lo trova da sé entro 8 km.
- *Occhi*: il modello di Andrews delle batterie (§E4.3.12), una volta al secondo, con β = 30 000 (meno occhi che in una
  batteria), la luce, la visibilità, le nubi, le luci accese e il postbruciatore di notte. Chi lo ha nel mirino lo tiene finché
  resta a portata, alla luce e senza niente in mezzo.
- *Cercatore infrarosso*: `vede_ir` del capitolo D3 (la legge di contrasto dell'IRST), con la classe `prizrak` di
  `firma_ir.toml` (STIMA: in coda il 70% di un caccia, di fianco la metà, col postbruciatore uguale) e le portate d'aggancio
  STIMA di `[[cercatore]]`: AIM-9L/M 12 km in coda sul caccia di riferimento, Chaparral 8, Stinger 6, Redeye 4. Un missile
  infrarosso parte solo se il cercatore ha agganciato. Il Redeye vuole un aspetto di almeno 110° (STIMA: dal quarto posteriore).

**La catena di un pezzo** (`passo_pezzo`): riposo → allarmato → scoperto → insegue (`tiene`); da quando lo tiene conta il tempo
di reazione, estratto dal seme nella coppia del sistema; poi chiede il permesso allo schema, controlla l'inviluppo dell'arma
(portata e quota del file) e spara. Senza permesso riferisce. I cannoni tirano una raffica alla volta: l'errore della soluzione
di tiro si estrae una volta per raffica (2 mrad col radar, 6 con l'ottica, 10 a mano: STIMA), poi ogni colpo ha la sua
dispersione; l'anticipo è calcolato facendo volare il proietto del gioco in linea retta.

**I radar contro un'antiradar** (`antiradar_lanciata`, `radar_spenti_per_arm`). Se il lancio di una Kh-58 è **visto** (un radar
della difesa tiene l'eco del missile, o una batteria ne ha visto la fiamma o il fumo), dopo `radar_spento_dopo_s` = 4 s i radar
entro `radar_spento_entro_m` = 40 km dal punto del lancio tacciono per `radar_spento_per_s` = 90 s, e poi si riaccendono. Sono
tre STIMA dichiarate: il dossier 04 §6.4 dice solo che l'HPI «si spegne se rileva un ARM». Vale per i pezzi nuovi e, col
gancio del nodo 77 (`DifesaAerea::accendi_radar`), per i radar dei siti I-HAWK. Un missile a comando in volo resta senza guida.

### E4.9.3 Le armi: come guidano, e che cosa misurano le prove

| Guida (`guida.tipo`) | Armi | Il riferimento vale finché |
|---|---|---|
| `ir` | AIM-9L/M, Chaparral, Stinger, Redeye | il cercatore vede (`vede_ir` dal missile, entro il suo cono) |
| `sar`, illuminatore `caccia` | AIM-7F/M, Sky Flash | il radar del caccia che ha lanciato è acceso e ha la traccia |
| `comando_sar`, `comando_vista` | Nike, Patriot, Roland | il pezzo che ha lanciato tiene il bersaglio (radar, o l'ottica del Roland) |

Senza riferimento il missile va dritto. Dopo `memoria_s` senza riferimento (4 s l'AIM-7M, 2 s lo Sky Flash, mezzo secondo gli
altri: STIMA) è **perso** per sempre, e il registro lo dice. Le spolette a prossimità sono quelle del motore (D2); quelle a
impatto (Stinger, Redeye) toccano se il missile passa dentro il disco della sagoma del Prizrak (√(45 m²/π) = 3,8 m, STIMA).

**Misurato nel gioco** (`prove_nato.cpp`, e dalla 0.82.1 `prove_nato_aim.cpp`), contro il dossier 30 e, per i missili dei caccia, contro le
fonti lette in rete alla 0.82.1 (sotto). Dove la fonte dà un valore tondo o in conflitto è scritto.

| Arma | Dossier 30 | Nel gioco |
|---|---|---|
| AIM-9L, AIM-9M | «Mach 2,5+» [A], valore tondo senza condizioni; «circa Mach 2 sopra la velocità di lancio» [B]; 18 km frontali in quota | da un lancio a Mach 0,9: Mach 2,55 al livello del mare, 2,94 a 5000 m, 3,25 a 9000 m (+1,65, +2,04, +2,35); 8 km di fronte in 8,1 s; 18 km di fronte a 9000 m in 18,1 s |
| AIM-7F, AIM-7M | Mach 4 [A]: il massimo, da un lancio supersonico in quota; 70 km frontali in quota «in condizioni ottimali» [M] | Mach 2,94 da Mach 0,9 a 9000 m; 3,52 da Mach 1,4 a 11 000 m; **4,07 da Mach 2,0 a 12 000 m**; 30 km in 29,7 s; 70 km di fronte contro un bersaglio a Mach 1,2 in 56–61 s |
| Sky Flash | Mach 4 [M]: il massimo, dal limite di lancio; 31 km a 9000 m e 26 km a 1500 m, 40 s di volo [M] | Mach 2,71 da Mach 0,9 a 9000 m; **4,03 da Mach 2,2 a 12 000 m**; 31 km a 9000 m in 34,8 s; 26 km a 1500 m in 33,5 s |
| Nike Hercules (secondo stadio) | Mach 3,5–3,6 [A]; 140 km | Mach 3,32 (rampa a 50°); 80 km a 12 000 m in 75 s |
| Patriot | Mach 3–3,5 o Mach 5 (in conflitto); motore 108 kN per 11,75 s [B] | **dalla 0.83.0: 1554 m/s** (circa Mach 5); 40 km a 6000 m in **41,5 s**; 70 km a 10 000 m in 88 s, dove arriva a 243 m/s; 20 km a 300 m in 17,7 s. Fino alla 0.82.1: 1237 m/s, 40 km in 52,9 s |
| Roland 2 | Mach 1,6, 550 m/s [A]; 6,3 km | 507 m/s; 5 km in 8,3 s; 6,3 km in 13,8 s |
| Chaparral | Mach 1,5 o «circa 2,5» (in conflitto) | Mach 2,16; 4,5 km in 6,8 s |
| Stinger | Mach 2,2 in 2 s [M]; autodistruzione a 15–19 s [A] | Mach 2,43; autodistruzione a 17,0 s |
| Redeye | Mach 1,7 [M] (522 m/s secondo un'altra fonte) | 570 m/s, Mach 1,68 al livello del mare |
| 35 mm del Gepard | 1175 m/s, utile 3500 m [A]/[M] | 3500 m in 4,8 s |
| M246 del Vulcan | 1030 m/s, utile 1200 m [M] | 1200 m in 1,55 s |
| Rh 202 | 1044 m/s, utile 1600 m [M] | 1600 m in 2,0 s |

**Che cosa è tarato.** Il Cd di tutti (forme STIMA [B] del dossier, tarate sulle velocità); la spinta del Patriot fino alla 0.82.1 (84 kN al
posto dei 108 kN [B] della fonte; dalla 0.83.0 è quella della fonte, e non è più tarata: sotto); la spinta e la massa a vuoto dello Stinger (3,9 kN e 6,2 kg, per avere
Mach 2,2 in 2 s: coi valori proposti dal dossier non ci si arriva nemmeno senza resistenza); il Cd del Redeye (dalla 0.82.1 la spinta è
quella della fonte, 1100 N [M], e la resistenza è tarata su Mach 1,7). Il Nike vola come secondo stadio solo, che parte a
Mach 1,9 (`v_lancio_m_s`) con la rampa a 50° (STIMA di gioco: il Nike vero parte quasi in verticale).

**I missili dei caccia alla 0.82.1: che cosa vogliono dire le velocità delle schede.** Alla 0.82.0 le prove confrontavano «Mach
2,5+» e «Mach 4» con la velocità raggiunta da un lancio a Mach 0,9 a 9000 m, e i dati erano stati piegati per avvicinarsi (Cd
dell'AIM-7 abbassati, spinta dello Sky Flash inventata). La ricerca in rete della 0.82.1 dice un'altra cosa: quelle cifre sono
**massimi assoluti**, senza condizioni dichiarate; quello che un motore dà è un **incremento sopra la velocità di chi lancia**, e
il massimo si tocca solo partendo veloci e in alto. Coi motori delle fonti i conti tornano da soli:

| Missile | Motore (fonte) | Impulso, propellente | Incremento ideale | Nel gioco |
|---|---|---|---|---|
| AIM-9L, AIM-9M | Mk 36: 2660 lb per 5,0 s [A] | 59,2 kN·s; 26,5 kg STIMA (Isp 228 s) | 820 m/s | +Mach 1,65 al livello del mare, +2,04 a 5000 m, +2,35 a 9000 m |
| AIM-7F, AIM-7M | Mk 58: 5750 lb per 4,5 s, poi 1018 lb per 11 s [A] | 164,9 kN·s; 68 kg STIMA (Isp 247 s) | 840 m/s | +Mach 2,0–2,1 in quota; Mach 4 da un lancio a Mach 2 |
| Sky Flash | Mk 38 / Mk 52 dell'AIM-7E-2: 7600 lb per 2,9 s [A] | 98,0 kN·s; 41,5 kg STIMA (Isp 241 s) | 570 m/s | +Mach 1,8 in quota; Mach 4 dal limite di lancio di Mach 2,2 |

Spinte e durate vengono dal *Weapons File* dell'USAF del 1984 (Armament Division, Eglin: dati non classificati) e, per la durata
del Mk 36, dalle schede di catalogo federale del motore (Mod 8 e Mod 10: 5,00 s nominali). I limiti di lancio (Mach 0,7–2,5 per
l'AIM-7F/M, 0,7–2,2 per l'E-2) e i 40 s di volo dell'E-2 sono nella stessa fonte. Il peso del propellente resta STIMA: l'unica
cifra trovata, 40 lb di grano per il Mk 36 Mod 10, con quella spinta e quella durata darebbe un impulso specifico di 333 s, che
un propellente solido non ha; si sono tenute spinta e durata, che hanno due fonti. Le resistenze sono le forme STIMA [B] del
dossier 30: per l'AIM-7 e lo Sky Flash senza ritocchi (stessa cellula, stessa tabella), per l'AIM-9 alzate del 12% circa per
avere Mach 2 d'incremento a quota media. Con quei numeri **le portate delle fonti escono senza altra taratura**: 18 km di
fronte in quota per l'AIM-9 (arriva a Mach 1,9; al livello del mare alla stessa distanza arriva subsonico), 70 km per l'AIM-7F
in condizioni ottimali (lancio a Mach 1,6 a 12 000 m, bersaglio a Mach 1,2: 56 s), 31 km a 9000 m e 26 km a 1500 m per lo Sky
Flash dentro i suoi 40 s. Il tempo di volo dell'AIM-7 è passato da 60 s (STIMA) a 75 s ([B], una scheda di forum che cita le
*Standard Missile Characteristics* del 1976–77, non lette). Contro un bersaglio che va dritto la navigazione proporzionale
arriva anche a missile quasi fermo: la portata utile è quella a cui arriva ancora veloce, e le prove guardano il Mach
d'arrivo. Alla 0.82.1 il Patriot non era stato toccato: i 108 kN [B] della fonte stanno coi 912 kg e danno 1554 m/s, cioè il «Mach 5» di una
delle due famiglie di fonti; gli 84 kN stavano con l'altra (Mach 3–3,5).

**Il Patriot alla 0.83.0** (catalogo D55, scelta dell'utente dell'11/11/2026). Stesso metodo degli AIM: il motore della fonte
e la velocità che viene da sé, senza ritocchi alla resistenza per inseguire un numero.

| | Fino alla 0.82.1 | Dalla 0.83.0 |
|---|---|---|
| Spinta, durata | 84 kN (tarata su ~1200 m/s) per 11,75 s | **108 kN per 11,75 s [B]** |
| Resistenza | la forma STIMA [B] del dossier 30 | la stessa, non toccata |
| Velocità massima (lancio a 38° verso un bersaglio a 40 km e 6000 m) | 1237 m/s | **1554 m/s**, circa Mach 5 |
| 40 km a 6000 m, bersaglio incontro a 250 m/s | 52,9 s | **41,5 s** |
| 70 km a 10 000 m (la portata dichiarata [M]) | non misurata | 88,2 s, arriva a 243 m/s |
| 20 km a 300 m | non misurata | 17,7 s, arriva a 825 m/s (massima 1495 m/s) |

**La fonte è di confidenza bassa**: i 108 kN vengono da una pagina russa di seconda mano (dossier 30 §4.3), non da un
documento del costruttore; stanno col «Mach 5» di Designation Systems e non col «Mach 3–3,5» delle altre fonti. A 70 km
il missile arriva subsonico: con la velocità minima di guida della 0.83 (capitolo D4, §D4.3.9) a quella distanza non
guiderebbe più, quindi la portata utile nel gioco è più corta di quella dichiarata; quanto, non è stato misurato. La prova
(`prove_nato.cpp`) chiedeva 1050–1350 m/s e meno di 60 s; ora chiede 1450–1650 m/s e meno di 48 s.

### E4.9.4 I caccia

Le armi dei caccia NATO della reazione stanno in `[[carico]]` (per tipo e, se serve, per sito d'allarme): F-15C di Bitburg 4
AIM-7M, 4 AIM-9M e 940 colpi; di Soesterberg 4 AIM-7F e 4 AIM-9L (PROPOSTA: per avere nel gioco tutte e due le versioni); Phantom
FGR.2 di Wildenrath 4 Sky Flash, 4 AIM-9L e 1200 colpi nel SUU-23/A; F-4F 4 AIM-9L e 640 colpi, senza semiattivo.

**La scelta dell'arma** (`ArmiNato::scegli_arma`): il semiattivo se il radar di bordo ha la traccia e il bersaglio è dentro il
cono, fra la minima e la massima; se no l'infrarosso, se il cercatore lo vede; se no il cannone, entro la portata utile, col
muso entro 8° e a vista. La massima cala in basso (30 §3.2: 70 km in quota, meno di 30 a bassa quota [B]): un fattore lineare
con la quota di chi lancia, da 0,4 al suolo a 1 a 9000 m (STIMA). Fra due lanci 3 s (6 dopo un semiattivo, STIMA). Il cannone è
fisso: l'anticipo lo calcola come i pezzi a terra, con 4 mrad d'errore del pilota per raffica (STIMA).

**La guida da terra e la traccia che cambia numero** (0.82.1, regola `correzioni_0821`; `ReazioneAerea::guarda`). Il quadro
radar fonde le battute per vicinanza: quando un aereo passa dalla copertura di un radar a quella di un altro la traccia può
morire e rinascere lì accanto con un altro numero, e per un istante con una velocità impossibile (due battute a un attimo di
distanza). Fino alla 0.82.0 la pratica restava legata al numero vecchio: la coppia in aria inseguiva la traccia morta
estrapolata con quella velocità (decine di km/s, in una direzione qualsiasi), dopo 300 s rientrava, e per il numero nuovo
decollava un'altra coppia da un'altra base. Era il motivo per cui la coppia di Bitburg non arrivava mai. Ora chi guida fa quello
che fa un controllore: una traccia sconosciuta **nata quando quella della pratica è sparita** (non più di 5 s prima), ed entro
8 km da dove la vecchia sarebbe adesso (più 100 m per ogni secondo passato: il quadro ci mette da uno a tre minuti a chiamare
«sconosciuta» una traccia nuova), **è la stessa**: la pratica prende il numero nuovo senza aspettare i tre minuti delle tracce
nuove, e una velocità sopra i 1200 m/s non si prende (resta quella di prima). La vecchia dev'essere sparita da almeno 3 s. Tutte
STIME. La velocità
impossibile nasce nel quadro radar, che non è stato toccato.

**Nel volo vero** (`prove_nato_caccia.cpp`, 0.82.1). Il Prizrak in cerchio a 3500 m sull'Hunsrück, 75 km a est di Bitburg, con
la firma ×1000: l'ordine parte a 287 s, la coppia decolla a 587 e 602 s, ha il contatto sul radar di bordo a 80 km, lo vede a
5 km a 895 s (cinque minuti dal decollo) e lo identifica a 953 s. In pace lo scorta, il capo di fianco, e non parte un colpo.
Il cannone del Prizrak sul gregario (proietti veri: per la prova il gregario è tenuto sulla croce) lo manda a casa
danneggiato; il capo si mette in coda e lancia un AIM-9M da 500 m, «autodifesa: gli hanno sparato». In allerta l'E-3 colpito
lascia l'orbita col radar spento e non torna; dopo un attacco i SAM dello scenario (Nike di Lich e di Schöneck, Patriot di
Hanau, l'I-HAWK) lanciano a WEAPONS TIGHT da 105 s e a WEAPONS FREE da 191 s, ognuno col suo perché.

**L'avvisatore radar** (`ReazioneAerea::evade`, D43). Chi è agganciato dal radar di bordo del Prizrak (РНП) o illuminato per un
R-27R lo sa (`agganciati_dal_radar`, `illuminati_dal_radar`: i ganci dei nodi 80 e 81). Dopo `rwr_reazione_s` = 2 s lo
riferisce («SPIKED, UNKNOWN RADAR, DEFENDING»), è una prova (grado 4, `rwr:caccia:<nominativo>`) e vira per mettere il Prizrak al
traverso, a 6 g. In pace non spara.

**Il missile visto.** Un missile aria-aria del Prizrak in volo contro di lui: di giorno lo vede entro 6 km, di notte finché il
motore brucia entro 12 km; se è un R-27R glielo dice anche l'avvisatore. Rompe mettendolo al traverso («MISSILE IN THE AIR,
BREAKING»). Il lancio dà l'autodifesa alla coppia. Tempi e distanze STIMA.

**Colpito (D49).** `ReazioneAerea::colpito`: abbattuto, non c'è più (rottami e prova come per gli altri aerei); danneggiato,
rientra più piano e più basso, col MAYDAY. Lo stesso per un E-3 in orbita, che lascia l'orbita e spegne il radar. Un volo del
calendario danneggiato mette 7700, va dritto al campo più vicino dalla sua parte del confine e ci atterra
(`CalendarioAereo::danneggiato(…, devia)`, con `chiudi_su`); i voli dopo di quell'aereo non ci sono più.

### E4.9.5 Gli esiti sul Prizrak

Gli stessi del MIM-23B (capitolo E1): le schegge della testata sulla sagoma a componenti `prizrak`, con la fascia piegata dalla
velocità relativa, e i colpi ai sistemi di `SistemiAereo`. In più:
- **il soffio** delle testate, con la correzione di Sachs in quota: sopra 40 kPa l'aereo è perso, sopra 12 kPa due colpi
  alla cellula (dossier 16 §2.5: un aereo all'aperto, 10–15 kPa pannelli e tettuccio, 30–50 kPa distrutto; le due soglie sono
  STIMA dentro quelle fasce). Conta per il Nike (320 kg di TNT: perso entro una trentina di metri) e, da vicino, per tutte;
- **il colpo che tocca** (un proietto, lo Stinger, il Redeye): la testata, se c'è, scoppia a mezzo metro dal centro della
  sagoma; il corpo del colpo trova un componente con la probabilità della sua parte d'area;
- **la nuvola** delle armi individuali (30 §6.2, PROPOSTA DI GIOCO): niente proietti, una probabilità per raffica che cala col
  quadrato della distanza e con la velocità; una palla che arriva trova qualcosa la metà delle volte (STIMA).

Non c'è nessuna probabilità di colpire: un proietto colpisce se la sua traiettoria passa nel disco della sagoma.

### E4.9.6 B9, B10, D37

- **B9, l'eco del missile e la fiamma.** Una volta al secondo: se un radar della difesa ha la traccia dell'eco di un missile del
  Prizrak (identità 900 + numero, nodo 77) è una prova di grado 3 (`radar:missile:<radar>:<id>`); se una batteria ne ha visto la
  fiamma o il fumo, un'altra (`occhi:missile:<n>`). Tutte e due arrivano nel debriefing.
- **B10, l'eco sbagliata.** L'HPI è a onda continua e non separa in distanza. Quando la batteria gli assegna il Prizrak e c'è un
  altro aereo a meno di `eco_vicina_m` = 400 m, con probabilità `p_eco_sbagliata` = 0,35 (STIMA, estratta a ogni tentativo
  d'acquisizione) l'illuminatore prende l'altro. Per la batteria è «agganciato»; il missile segue quello, e la spoletta sente
  quello: evento `colpito_altro`, e l'aereo cade (entro 8 m, STIMA) o è danneggiato. Regole e conseguenze per un civile colpito
  arrivano dopo (catalogo E5, F18).
- **D37, il carro immobilizzato.** In `Colonne::colpo`, un corazzato (carro, cingolato) messo fuori uso **solo nei componenti**
  (cingoli, ottiche, armi), senza il soffio e senza la perdita del mezzo, da una testata di calibro sotto `calibro_leggero_m` =
  40 mm, è `immobilizzato`: fermo, intero, non relitto; la colonna si ferma. Alla 0.81 diventava un relitto.

### E4.9.7 Limiti noti

- I pezzi a corto raggio non si muovono durante il volo e non hanno la sagoma a componenti: uno scoppio li mette fuori uso sopra
  50 kPa (STIMA); non restano nello stato del teatro fra una sortita e l'altra.
- In guerra il corto raggio è WEAPONS FREE dovunque: le retrovie in TIGHT e i corridoi MRR/LLTR del 30 §8.2 non ci sono.
- La spoletta di prossimità scatta al punto più vicino, come per il MIM-23B: con la fascia delle schegge piegata in avanti una
  testata che passa a decine di metri può non mettere una scheggia sul bersaglio. Per le testate grosse resta il soffio. Il
  MIM-23B non ha il soffio: è rimasto com'era.
- La sagoma del Prizrak per i colpi diretti è un disco uguale da ogni lato: di fronte e di coda è generosa.
- La zona di lancio dei caccia è un fattore con la quota, non il volo di previsione del missile (come fa il Prizrak, D3).
- La Kh-58 e il localizzatore non sentono i radar dei pezzi nuovi (solo quelli dei siti di `DifesaAerea`).
- I proietti della NATO che mancano il bersaglio cadono senza effetto a terra; la vista dall'alto del replay non disegna i
  missili nuovi; in volo hanno tutti il modello del MIM-23B.
- L'errore d'identificazione delle difese di punto contro un aereo NATO basso (30 §8.2, il caso del Jaguar) non c'è.
- Le Alarmrotten della Luftwaffe (Neuburg, Wittmund) in pace si alzano ancora per una traccia sopra la RFT (30 §1.2 n. 1).

### E4.9.8 Casi di prova

| File, caso | Che cosa controlla |
|---|---|
| `prove_nato.cpp`, «le armi nuove si leggono…» | Il formato: aspetto, fumo, inganno, `v_lancio_m_s`, le guide a comando, i cannoni; un file sbagliato ferma il caricamento |
| `prove_nato.cpp`, «velocità, portata e tempo di volo…» | La tabella del §E4.9.3 |
| `prove_nato_schema.cpp`, «lo schema del dossier 30 §8.2…» | Pace, allerta, guerra; l'autodifesa; i ritardi dentro le coppie; lo stesso seme, lo stesso ritardo |
| `prove_nato_schema.cpp`, «in pace una batteria che lo tiene…» | Riferisce e non spara; attaccata, lancia entro un secondo; l'altra solo dopo `t_tight` |
| `prove_nato_schema.cpp`, «Nike e Patriot…» | Reazione 15–25 s e 34–38 s; 2 e 1 missili in volo insieme; il Nike non lancia vicino e basso |
| `prove_nato_schema.cpp`, «la guida persa…» | Il Roland col radar spento di notte perde il missile, di giorno continua con l'ottica; il Patriot lo perde |
| `prove_nato_schema.cpp`, «i radar tacciono…» | 4 s, 90 s, 40 km; chi non ha visto non spegne |
| `prove_nato_schema.cpp`, «scorte e ricarica…» | Roland: 10 lanci e non uno di più, 10 s di ricarica, «a secco» |
| `prove_nato_sensi.cpp`, «il corto raggio, ognuno col suo senso…» | Gepard di notte e nelle nubi; Vulcan e Stinger solo di giorno e col cielo libero; lo Stinger di notte con la fiamma; il Chaparral col FLIR; il Redeye dopo il passaggio |
| `prove_nato_sensi.cpp`, «l'allarme del FAAR…» | Arriva col ritardo, e chi è avvisato vede prima |
| `prove_nato_sensi.cpp`, «la bassa firma contro la firma normale…» | Gepard 22,9 km contro 7,3; Roland 22,9 contro 11,2; Patriot 149 contro 70; lo Stinger aggancia di coda a 4,1 km, di fronte a 1,4, con la fiamma a 5,2 |
| `prove_nato_sensi.cpp`, «i danni sul Prizrak per famiglia d'arma…» | Ogni testata a prossimità, la spoletta a impatto, i proietti del Gepard; la regola dei danni a 2 |
| `prove_nato_sensi.cpp`, «le armi di reparto…» | Solo se attaccate; due corse uguali bit per bit |
| `prove_nato_volo.cpp`, «nato caccia: …» (quattro casi) | La scelta dell'arma, l'illuminazione tenuta e persa (AIM-7F e M), la pace e l'autodifesa, il cannone, le scorte finite, l'avvisatore, il missile visto, il caccia colpito |
| `prove_nato_volo.cpp`, «nato D49…», «nato D37…», «nato B10…» | Il volo di linea che devia e atterra; il carro immobilizzato e il relitto; l'eco sbagliata |
| `prove_nato_nel_volo.cpp` (quattro casi) | Nel volo: il Gepard che spara, il nastro rigiocato fedele; la regola spenta; il Patriot e l'SPO-15; la pace, l'autodifesa dell'I-HAWK e il debriefing |
