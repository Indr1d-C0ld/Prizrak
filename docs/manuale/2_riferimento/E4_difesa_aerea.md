# E4 — Difesa aerea NATO e IA

*Riferimenti: dossier 04 (§2.3, §2.13, §3.1, §4.1, §4.4–§4.6, §6.4), 05, 06 (§6.1, §8.1), 11 (§3), 13 (§4.2, §8.2,
§8.5), 23 (§1.8, §2.6, §3.7–§3.17, §4.1–§4.8, §6.7–§6.14, §8.1–§8.4), 26; progetto `docs/06_progetto_mondo_vivo.md`
§3 e §8, piano armi `docs/07_progetto_armi_e_balistica.md` §3–§4; codice in `engine/app/`: `traffico_aereo.*`,
`voli_vivi.*`, `quadro_radar.*`, `controllore.*`, `caccia.*`, `difesa.*`, `awacs.hpp`, `volo_awacs.cpp`, `colonne.*`,
`prove.*`, `autenticazione.*`, `regole.*`, `stato_teatro.*`, `radio.*`, `qualita.*` (dalla 0.92.0), `nato.*`, `patto.*` e `conflitto.*` per la zona (dalla 0.93.0), `civili.*` e `volo_civili.cpp` per i segni del civile e i nomi inventati (dalla 0.94.0), `errore.*` e `volo_errore.cpp` per le tre porte (dalla 0.95.0), `avversario.*` e `volo_avversario.cpp` per la dispersione dei reparti (dalla 0.97.0), `volo_guerra.cpp` per le difese in guerra (dalla 0.98.0), e il collegamento in `volo_prova.cpp`,
`volo_radio.cpp` e `volo_qualita.cpp`; `engine/nucleo/src/radar.cpp` per i punti di contatto; dati in `data/scenari/slice_fulda.toml`,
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

*Nel gioco, versione 0.73.1, all'8/11/2026; le versioni dopo, fino alla 0.104.0, nel paragrafo «Dopo la 0.73.1» qui sotto e nei §E4.9–§E4.19.* I pezzi sono entrati in quest'ordine:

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

**Dopo la 0.73.1.** Quel che segue in questo paragrafo descrive il gioco alla 0.73.1. Dalla 0.82.0 le armi e la reazione
della NATO sono al §E4.9; dalla 0.84.0 le difese del Patto, con le armi vere, la catena di Wünsdorf e il fuoco amico, sono al
§E4.10; dalla 0.84.1 la fase di scorta dei caccia e il rollio d'ala sono sostituiti dallo scambio dei segnali
d'intercettazione, al §E4.11; dalla 0.92.0 la qualità dell'avversario sposta i tempi delle due difese dentro le loro forbici, al §E4.12; dalla 0.99.0 anche tre valori del Patto con una forbice con fonte (il fuoco a vista, il risponditore guasto delle ondate, la guida da terra), al §E4.12.2bis; dalla 0.93.0 in guerra limitata lo stato delle armi delle due parti dipende dal luogo (la zona delle operazioni), e le Alarmrotten della Luftwaffe in pace restano a terra, al §E4.13; dalla 0.94.0 i centri dell'est spiegano un'eco senza risposta anche con la quota, e un piano spiega un'eco sola, e le compagnie civili si mostrano con nomi inventati, al §E4.14; dalla 0.95.0 ogni arma può sbagliare, e un aereo civile può essere colpito per una delle tre porte, al §E4.15. Poi: dalla 0.97.0 la dispersione dei reparti in crisi e le reazioni dopo la scoperta, al §E4.16; dalla 0.98.0 le difese in guerra, al §E4.17; dalla 0.98.2 la quota del modo C a est, al §E4.14.4; dalla 0.100.0 la porta 1 delle armi a canna, al §E4.15.7; dalla 0.101.0 le difese NATO contro le ondate, al §E4.18; dalla 0.101.1 Cottbus e il modo C a ovest, al §E4.14.5; dalla 0.102.0 l'identità dalla rete NATO alla batteria, al §E4.19; dalla 0.102.1 la portata dei radar e il controllore civile, al §E4.14.6; dalla 0.102.2 i caccia d'allarme che arrivavano tardi, al §E4.14.7; alla 0.104.0 il Prizrak preso per un amico col risponditore guasto, dichiarato al §E4.19, e i reparti NATO d'un foglio («Cavalleria a terra», capitolo E5, §E5.3.25).

**Le armi di chi vi intercetta erano astratte, alla 0.73.1.** Nessun caccia aveva allora un'arma vera. I caccia NATO non sparano mai, né
in pace né in guerra (*weapons hold*, `caccia.cpp:532`). I caccia del Patto sparano con un **colpo astratto**: una
raffica è una probabilità, senza proietti né balistica (§E4.3.7). I SAM dell'est hanno un **missile astratto**: un tempo
di volo e una probabilità (§E4.3.8). Solo il MIM-23B delle batterie I-HAWK vola davvero, con la balistica e la guida di
D1.

*Fatto dopo la 0.73.1.* Il **nodo 82** del programma armi (versione 0.82.0; l'ordine dei nodi è in `docs/08_progetto_puntamento_e_cannone.md` §8) ha sostituito le armi astratte della NATO con armi e dottrine vere: caccia NATO con AIM-9 e AIM-7 veri e cannone, difese a corto raggio, Nike e Patriot, lo schema d'ingaggio per livello di tensione (§E4.9). Il nodo 83 ha portato le contromisure (D4), il nodo 84 le armi vere dell'altra parte: SAM e caccia sovietici e della RDT, IFF e rischio di fuoco amico (§E4.10). Il colpo astratto del §E4.3.7 e il missile astratto del §E4.3.8 valgono solo per i nastri di prima, a regole spente.

*Concept* (`docs/06_progetto_mondo_vivo.md` §3.3): controllori con settori e stanchezza. Il resto di quella lista c'è: l'illuminatore che prende
l'eco sbagliata dalla 0.82.0 (§E4.9), l'aereo civile colpito per errore dalla 0.95.0 (§E4.15), le pattuglie dei caccia in crisi dalla
0.97.0 e in guerra dalla 0.98.0 (§E4.16, §E4.17; le pattuglie della crisi non intercettano).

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

**Il cielo per gradino** (*dalla 0.93.0*, regola `zona_093`; PROPOSTA DI GIOCO). Dopo aver generato il giorno come sopra, con le stesse estrazioni, `genera` toglie per ultimo chi non vola al gradino del volo (`EventiCalendario::cielo`, `data/traffico_aereo/cielo_gradini.toml`): in crisi le aerovie basse a ridosso del confine alzate a FL245 o chiuse, e parte dei charter e dell'aviazione generale a terra; in guerra limitata a terra chi passa dalla zona delle operazioni o a 10 km dal bordo, corridoi di Berlino compresi, e fuori dalla zona il 35 % della linea occidentale in aria. Chi vola non cambia; chi resta a terra ci resta con tutti i voli dopo dello stesso aereo; i voli militari non si toccano. In guerra fredda e in guerra convenzionale il calendario è quello di prima. Regole, chiavi e misure nel capitolo E5, §E5.3.18.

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

*Dalla 0.92.0 (regola `qualita_092`) il tempo del confronto col piano del quadro militare (1–3 minuti) cade dove dice la qualità dell'avversario della parte del centro, dentro la stessa forbice: §E4.12.*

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
corridoio è quindi correlato per posizione; il Prizrak no, salvo il Parol' (§E4.3.15). *Fino alla 0.93 il Prizrak entro
15 km da un piano noto era correlato anche lui, col nome di quel volo. Dalla 0.94.0 (regola `civili_094`) contano anche la
quota misurata, e un piano spiega un'eco sola: §E4.14.1.*

**Chi è «annunciato».** Per la catena delle batterie (`traccia_senza_risposta`) e del centro non contano le tracce
annunciate: i transponder guasti dichiarati e tutti i voli del Patto, che all'interrogatore occidentale non rispondono
per costruzione. Sul quadro NATO un volo del Patto di qua dal confine resta comunque una traccia sconosciuta.
*Dalla 0.102.0 (regola `rete_102`) è annunciato solo chi è del Patto: il guasto dichiarato lo sa il centro, che lo dice
alle batterie col collegamento (§E4.19).*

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

*Dalla 0.92.0 (regola `qualita_092`) il carico sentito (fra 0,5 e 0,1 al minuto) e il ritardo della chiamata ai militari cadono dove dice la qualità dell'avversario della parte del centro, dentro la stessa forbice: §E4.12.*

*Dalla 0.102.1 (regola `controllore_01021`) il controllore civile dell'ovest lascia stare un'eco senza risposta che è un volo noto con la risposta persa (oltre la portata del secondario del radar che la dà, dove dice il piano d'un volo atteso): non ci fa caso, non avvisa, non chiama i militari: §E4.14.6.*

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

*Dalla 0.92.0 (regola `qualita_092`) ognuno dei tempi con una forbice (l'ordine di decollo, il permesso, gli avvisi) cade dove dice la qualità dell'avversario di quella parte, dentro la stessa forbice: §E4.12.*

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

**8. «È dei nostri».** Se l'autenticazione riesce, o (dalla 0.84.1, §E4.11) la terra trova chi sa della sortita mentre il Prizrak segue il caccia, o (fino alla 0.84.0) un caccia del Patto riconosce il rollio d'ala (§E4.3.15), ogni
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

**Dalla 0.84.0 questo paragrafo vale solo con la regola `patto_084` spenta** (i nastri di prima): con la regola accesa
`passo_sam` non fa niente, e i SAM del Patto sono i reparti del §E4.10, con la traiettoria vera e la catena. Per il 1986 i due
«Krug» qui sotto erano sbagliati (a Gotha c'era il Buk, a Sondershausen nessun reparto: dossier 32 §0.1 e §2.3).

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

*Dalla 0.102.0 (regola `rete_102`) le tracce senza risposta che il centro ha detto amiche non contano, l'illuminatore si
aggancia anche su un altro aereo, e una batteria senza collegamento non riceve l'ordine: §E4.19.*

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
Ogni elemento distrutto mette **tutta** la difesa in allerta (§E4.3.13). *Dalla 0.104.1* (regola `d93_01041`) un generatore
fuori uso lascia senza corrente i radar che alimenta: quello dei radar di scoperta spegne PAR e CWAR, quello di una sezione
il suo HPI, che smette d'illuminare come un HPI distrutto (§E4.14.8).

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
| Cielo civile e militare, quadri, controllori | sì | sì | no: cielo chiuso; *dalla 0.98.0* il cielo di guerra, solo voli di guerra (§E4.17; E5, §E5.3.23) |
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
**Dalla 0.84.1 vale solo con la regola `segnali_0841` spenta** (i nastri di prima): con la regola accesa `auth_rollio` non
fa niente, e il dondolio è la risposta alla serie 1 del §E4.11.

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
| Il rapporto di un equipaggio (*dalla 0.94.0* solo se coincide con una traccia ignota o un allarme per il Prizrak entro 15 minuti e 40 km: E5, §E5.3.19) | 5 | civili | `teste:<volo>` |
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

*Dalla 0.92.0 (regola `qualita_092`) il ritardo della chiamata su 121,5 (3–8 minuti) cade dove dice la qualità dell'avversario della NATO, dentro la stessa forbice: §E4.12.*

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

*Dalla 0.92.0 (regola `qualita_092`) ognuno dei ritardi della tabella qui sotto (`SchemaNato::tra`) cade dove dice la qualità dell'avversario della NATO, dentro la stessa forbice: §E4.12.*

`SchemaNato` (`nato.hpp`, `nato.cpp`). È la tabella del dossier 30 §8.2, **PROPOSTA DI GIOCO** (catalogo C10, parte NATO),
costruita sui fatti del 30 §8.1: gli stati WEAPONS HOLD, TIGHT e FREE dell'ATP-42 come li riportano i FM 44-3 (1981) e
44-1-2 (1984) [A]; «the right of self-defense is never denied» [A]; l'aereo basso e non identificato che in TIGHT «non si
ingaggia: lo si segue» [A]. Nessuna fonte lega i livelli d'allerta agli stati delle armi.

**Dalla 0.85.0 il livello lo dice il gradino di conflitto** (regola `conflitto_085`; capitolo E5, §E5.3.10): pace in guerra fredda, allerta in crisi e in guerra limitata (dappertutto fino alla 0.92; *dalla 0.93.0*, con la zona, «guerra» dentro e «allerta» fuori, per il luogo del bersaglio: §E4.13), guerra in guerra convenzionale; lo schema resta quello che è. A regola spenta, e fuori da una missione, com'era:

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

*Dalla 0.92.0 (regola `qualita_092`) la reazione di ogni pezzo (colonna «Reazione») cade dove dice la qualità dell'avversario della NATO, dentro la stessa forbice: §E4.12.*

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

**Una pratica, una coppia** (0.85.0, regola `caccia_0850`; `ReazioneAerea::guarda`). La correzione della 0.82.1 qui sotto riconosceva la traccia rinata solo vicino a dove l'**ultima velocità** della vecchia l'avrebbe portata. Ma le ultime battute di una traccia che sta per sparire sono le peggiori. Caso misurato dentro «Occhio spento», col Prizrak in cerchio sull'Hunsrück a 200 m/s: il quadro perde la traccia a 288 s con una velocità di 528 m/s, e la ritrova a 503 s (nata a 301 s) a 3,5 km dall'ultimo punto; tirata dritta per i 215 s di buio, la vecchia sarebbe stata a 110 km da lì, contro una tolleranza di 8 km + 100 m/s × 215 s = 29,5 km. Non riconosciuta, la traccia nuova apriva una **seconda pratica**; la prima moriva a 300 s dall'ultima battuta, due secondi dopo il decollo del capo da Bitburg, che rientrava senza il gregario; la seconda chiamava Wildenrath. Così, a ripetizione, fino a quattro decolli per lo stesso aereo. Ora chi guida ragiona anche dall'ultimo punto visto: la traccia nuova è la stessa se sta entro 8 km più la strada che un aereo può aver fatto nel buio, con la velocità della traccia tenuta fra 100 e 300 m/s (STIMA). Nello stesso caso la coppia di Bitburg decolla una volta, tutta, e a 897 s è in fase I. Il codice è lo stesso per i caccia del Patto (`guarda` serve le due parti): lo stesso difetto, e la stessa correzione. Resta vero che una coppia può perdere la traccia: se il quadro non la ritrova entro 300 s la pratica si chiude, com'è giusto. Caso di prova: `prove_caccia_0850.cpp`.

**La traccia rinata con la battuta vecchia** (0.102.2, regola `allarme_01022`, D91; §E4.14.7). Un terzo buco della stessa famiglia: quando l'eco senza risposta finisce sotto l'etichetta d'un volo che le passa accanto e rinasce, la traccia nuova prende come prima battuta quella che un altro radar aveva dato alla vecchia, qualche secondo prima della sparizione; chi guida la scartava come «un altro aereo, nato prima» (più di 5 s). Ora «nata prima» si misura con l'ora in cui il centro l'ha messa sul quadro. Sull'Hunsrück coi radar della 0.102.1 la prima coppia di Wildenrath è in fase I a 925 s invece che a 1682.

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
- In guerra il corto raggio è WEAPONS FREE dovunque: le retrovie in TIGHT e i corridoi MRR/LLTR del 30 §8.2 non ci sono. Il nodo 93 ha fatto lo stato delle armi per luogo solo per la zona della guerra limitata (§E4.13); le retrovie restano da fare.
- La spoletta di prossimità scatta al punto più vicino, come per il MIM-23B: con la fascia delle schegge piegata in avanti una
  testata che passa a decine di metri può non mettere una scheggia sul bersaglio. Per le testate grosse resta il soffio. Il
  MIM-23B non ha il soffio: è rimasto com'era.
- La sagoma del Prizrak per i colpi diretti è un disco uguale da ogni lato: di fronte e di coda è generosa.
- La zona di lancio dei caccia è un fattore con la quota, non il volo di previsione del missile (come fa il Prizrak, D3).
- La Kh-58 e il localizzatore non sentono i radar dei pezzi nuovi (solo quelli dei siti di `DifesaAerea`).
- I proietti della NATO che mancano il bersaglio cadono senza effetto a terra; la vista dall'alto del replay non disegna i
  missili nuovi; in volo hanno tutti il modello del MIM-23B.
- L'errore d'identificazione delle difese di punto contro un aereo NATO basso (30 §8.2, il caso del Jaguar) non c'è.
- Le Alarmrotten della Luftwaffe (Neuburg, Wittmund) in pace si alzano ancora per una traccia sopra la RFT (30 §1.2 n. 1). *Corretto alla 0.93.0* (regola `zona_093`): in pace non decollano per una traccia sopra la RFT; decolla il sito alleato più pronto (§E4.13.2).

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

## E4.10 Le difese del Patto (nodo 84, regola patto_084)

*Nel gioco dalla 0.84.0, 11/11/2026. Regola `patto_084` (A1, §A1.3.8). Riferimenti: dossier 32 per intero, 13 §8, 26, 23 §3, 31;
ricerca Q6 dell'11/11/2026 (rwd-mb3.de, pvo.guns.ru, de.wikipedia); piano `docs/07_progetto_armi_e_balistica.md` §6 «Nodo 84»;
catalogo B84, A12, C2, C10 (parte del Patto), D19, Q6, D58. Codice: `engine/app/patto.hpp`, `patto.cpp` (la catena e i
reparti), `volo_patto.cpp` (il collegamento col volo), il motore dei reparti di `nato.*` (§E4.9), e i ganci in `caccia.*`,
`volo_radio.cpp`, `missione.cpp`. Dati: `data/scenari/patto_fulda.toml`, `data/armi/` (14 file nuovi), `data/radar/` (10 file
nuovi). Prove: `engine/test/prove_patto.cpp`, `prove_patto_volo.cpp`.*

*Livello di dettaglio: quello di un gioco (piano 07 §2), lo stesso del §E4.9. I missili sono punti materiali del motore
balistico del capitolo D1, con la navigazione che c'è; il codice decide soltanto se chi li guida vede ancora il bersaglio e
se chi spara ha il permesso. Nessun dettaglio di cercatori, spolette, testate o codici IFF oltre ciò che serve al
comportamento in gioco.*

**Cosa simula.** Le difese aeree sovietiche e della RDT in Turingia nel 1986, che per il giocatore sono amiche: chi può
aprire il fuoco e perché, con le armi che volano davvero. Il Prizrak ne è protetto dal piano della sortita, dal
riconoscimento e, per chi lo sente, dall'IFF; quando la protezione manca, il fuoco amico è un rischio vero.

**Con la regola spenta** (nastri di prima della 0.84) le difese del Patto fanno quello che facevano alla 0.83: i quattro SAM
d'armata di `militari.toml` con un tempo e un esito (§E4.3.8), e il caccia che dopo razzi e raffica estrae un colpo
(§E4.3.7). La regola vuole accesa anche `nato_082`: il motore dei reparti è quello.

### E4.10.1 La catena com'è nel codice

*Dalla 0.92.0 (regola `qualita_092`) ognuno dei ritardi della catena (`CatenaPatto::tra`) cade dove dice la qualità dell'avversario del Patto, quella del foglio, dentro la stessa forbice; il fattore d'esercitazione resta sopra, com'era: §E4.12.*

`CatenaPatto` (`patto.hpp`, `patto.cpp`); i numeri in `[catena]` di `patto_fulda.toml`. È una **PROPOSTA DI GIOCO** dichiarata
(catalogo C10, parte del Patto), perché le regole scritte sovietiche non sono state trovate (dossier 32 §6). Sta su tre fatti
del dossier: in pace il fuoco lo apre solo un sovietico da Wünsdorf (accordo del 1964, [M], 32 §5.1); in alcuni interrogatori
una risposta IFF giusta blocca il circuito di lancio ([M], 32 §7.1), e il gioco lo estende a tutti per semplicità; il Parol'
non parla col Kremniy ([M], 32 §7.2).

**Il livello** è lo stesso del §E4.9.1 (`VoloProva::livello_nato`; dalla 0.85.0 lo dice il gradino di conflitto, capitolo E5, §E5.3.10): pace, crisi (per la NATO «allerta»: tensione del teatro
almeno 1) o guerra, e vale per tutto il volo.

**Che cosa protegge il bersaglio** lo dice il volo a ogni passo, nella struttura `Protezione`:

```
nel_piano = corridoio e finestra, e non è un aereo NATO
protetto  = nel_piano, oppure riconosciuto (e non è un aereo NATO)
```

**Il permesso** (`CatenaPatto::permesso`, per ogni pezzo che ha finito il suo tempo di reazione) torna un sì o un no **col
perché**, che finisce nel debriefing. I controlli, nell'ordine del codice:

```
1. il pezzo sente il Parol' e il Parol' risponde giusto → no: «IFF: risposta Parol' giusta, il lancio è bloccato»
                                                           (in PERICOLO: «IFF PERICOLO: è dei nostri e chiede aiuto…»)
2. nel piano                                            → no: «oggetto pianificato: dentro il corridoio e la finestra, non si ingaggia»
   riconosciuto                                         → no: «riconosciuto come dei nostri: non si ingaggia»
3. pace:    non c'è l'ordine dei caccia, o non è un SAM → no: «pace: il fuoco lo ordina solo Wünsdorf, e l'ordine non c'è»
            SAM, e l'ordine dei caccia c'è              → sì: «ordine di Wünsdorf: …; non ha obbedito ai segnali dei caccia»
4. arma a vista (crisi o guerra): una decisione per incontro, estratta dal seme
            sì: «crisi | guerra, fuoco a vista senza ordine: nessun interrogatore | l'interrogatore non ha avuto risposta; …»
            no: «a vista: non lo riconosce come nemico e non apre il fuoco»
5. guerra, SAM                                          → sì: «guerra, fuoco sugli ignoti fuori dai corridoi: …»
6. crisi, SAM: della RDT senza l'ordine di Wünsdorf     → no: «crisi: la RDT aspetta l'ordine di Wünsdorf»
               sovietico prima dell'ordine della divisione → no: «crisi: aspetta l'ordine della divisione»
               con l'ordine                             → sì: «crisi, ordine di Wünsdorf | della divisione: …»
```

I puntini sono `CatenaPatto::causa`: che cosa mancava, in una riga (§E4.10.8). I controlli 1 e 2 vengono prima della
tensione: valgono in pace, in crisi e in guerra. Un'«arma a vista» è un sistema che nello scenario ha `p_fuoco_giorno`.

| | Pace | Crisi | Guerra |
|---|---|---|---|
| Dentro il piano, o riconosciuto | nessuno spara | nessuno spara | nessuno spara |
| Chi sente il Parol' giusto | non lancia | non lancia | non lancia |
| S-75 della RDT | chiede a Wünsdorf; fuoco solo col suo ordine, dopo i caccia | fuoco con l'ordine di Wünsdorf | fuoco sugli ignoti fuori dal piano |
| Buk, Kub, Osa sovietici | in caserma (il Kub in servizio: come l'S-75) | in campo; fuoco con l'ordine della divisione | fuoco sugli ignoti fuori dal piano |
| Kub e Krug della RDT | in caserma | fuoco con l'ordine di Wünsdorf | fuoco sugli ignoti fuori dal piano |
| Armi a vista | chiuse nei parchi | probabilità del 32 §8.5 divisa per 5 | probabilità del 32 §8.5 |
| Caccia | identificazione, segnali, razzi, raffica; fuoco solo con l'ordine | lo stesso | lo stesso; l'ordine è del posto di guida |

**I tempi** (`CatenaPatto::passo`, una volta per passo, prima dei reparti). Ogni ritardo è una coppia minimo–massimo: dove
cade lo dice il seme della sortita.

| Chiave di `[catena]` | Valore | Che cosa è | Natura |
|---|---|---|---|
| `rdt_chiede_dopo_s` | 20–60 s | da quando un pezzo della RDT tiene la traccia muta a quando la compagnia chiede | STIMA |
| `wunsdorf_risponde_pace_s` | 120–300 s | compagnia → GGS-51 → GS-31 → Wünsdorf e ritorno, in pace | STIMA [B] (32 §5.3) |
| `wunsdorf_risponde_crisi_s` | 60–150 s | lo stesso, in crisi: la metà | STIMA |
| `rdt_richiede_ogni_s` | 600 s | dopo una risposta, la stessa traccia non si richiede per dieci minuti | STIMA |
| `ordine_divisione_s` | 60–180 s | crisi: da traccia ignota fuori dal piano all'ordine di fuoco della divisione | STIMA (32 §5.3: il confronto col piano) |
| `fattore_esercitazione` | 3 | un'esercitazione in corso: la risposta di Wünsdorf e l'ordine della divisione tardano tre volte | [M] il fatto (Rust, 1987), STIMA il numero |
| `divisore_crisi` | 5 | in crisi le probabilità delle armi a vista si dividono | PROPOSTA DI GIOCO (32 §8.5) |
| `incontro_s` | 60 s | un'arma a vista che perde il bersaglio per più di tanto ricomincia un incontro: un'estrazione nuova | STIMA |
| `zona_base_m`, `zona_base_quota_m` | 20 000 m, 3000 m | la zona della base, che il piano copre. *Dalla 0.88.3* (regola `zona_base_0883`) copre la korobochka della Sosna: misurata fino a 17,2 km dalla base (la virata verso la quarta di «Waldheide», arrivando da sud; i punti della guida arrivano a 15,0 km, la terza virata), più 2 km per il vento in virata e un giro rifatto. Fino alla 0.88.2 erano 12 000 m, e i nastri di prima li tengono (`DatiCatena::ZONA_BASE_PRIMA_0883_M`, nel codice). La korobochka vola a 600 m: la quota resta | STIMA (32 §8.4; 25 §E2 la korobochka) |
| `iff_portata_m` | 80 000 m | fin dove un interrogatore interroga: come il Parol' di bordo | STIMA |
| `iff_ogni_s` | 20 s | ogni quanto interroga chi tiene il bersaglio | STIMA |
| `letale_per_raggio` | 0,4 | su un aereo che non è il Prizrak: entro questa parte del raggio di scoppio cade di sicuro | STIMA |
| `base_lat`, `base_lon` | 50,810 N, 10,840 E | la base «Sosna» | dossier 26 (invenzione di progetto) |

**La RDT chiede.** Il primo pezzo della RDT che ha il bersaglio (scoperto, in inseguimento o in fuoco) fa partire la
richiesta, se il livello non è guerra: dopo `rdt_chiede_dopo_s` il fatto «… traccia senza risposta, chiede a Wünsdorf per
GGS-51 e GS-31», e dopo il tempo di Wünsdorf la risposta, decisa **com'è il bersaglio in quel momento**:

```
protetto                → «oggetto proprio, non ingaggiare»                                   (negata)
fuori, in pace          → «traccia non pianificata, non ingaggiare: l'identificano i caccia»  (negata)
fuori, in crisi         → «traccia ignota, fuoco autorizzato (…)»                             (ordine_rdt = vero)
```

**Fuori dal piano.** Quando qualcuno dei nostri ha il bersaglio e questo non è protetto, la catena segna l'ora e scrive
«traccia ignota fuori dal piano della sortita: …»; in crisi da lì corre l'ordine della divisione. Quando torna protetto
scrive «di nuovo dentro il piano: oggetto pianificato» o «riconosciuto: è dei nostri», e gli ordini dati decadono.

**Le armi a vista.** `p = (p_fuoco_notte se è notte, se no p_fuoco_giorno) / (1 in guerra, divisore_crisi in crisi)`. Una
sola estrazione per incontro e per pezzo, dal seme; chi non vede il bersaglio per più di `incontro_s` ne apre uno nuovo. La
probabilità è sulla **decisione** d'aprire il fuoco: l'esito del colpo è sempre traiettoria e sensori. È notte quando la
missione è notturna o il Sole è sotto l'orizzonte.

**Determinismo.** Tutte le estrazioni sono hash del seme della sortita. L'impronta della catena resta zero finché la catena
non ha cambiato niente nel mondo (un ordine di Wünsdorf, un ordine della divisione, un soccorso): chi chiede, aspetta e si
sente dire di no non tocca il volo.

### E4.10.2 L'IFF per sistema

Ogni sistema e ogni radar ha il campo `iff`: `kremniy`, `parol`, `entrambi`, `nessuno` (dossier 32 §7.3); un reparto può
cambiarlo per sé. Sente il Parol' chi ha `parol` o `entrambi` (`CatenaPatto::sente_parol`). Il Prizrak porta solo il Parol'
(scelta dell'utente dell'8/11/2026, dossier 32 §8.3 opzione A).

| Sistema | `iff` | Interrogatore, e natura del dato |
|---|---|---|
| S-75M (P-18) | `kremniy` | NRS-12 sul P-18 [M] (32 §7.1): muto col Parol' |
| Buk-M1 | `parol` | **PROPOSTA** [B]: nessuna fonte aperta nomina l'interrogatore del Buk (32 §7.3; Q6: non trovato). Un sistema del 1980–83 |
| Kub-M3 | `kremniy` | 1S51 [M]; il Parol' sui Kub sovietici nel 1986: non trovato (Q6) [B] |
| Osa-AKM | `kremniy` | 1S51 [M] |
| Krug-M1 | `kremniy` | [M] (Q6: sul P-40 della NVA) |
| Strela-10M2 | `kremniy` | 1RL246: di fatto interroga «alla Kremniy» [M] (Q6) |
| Shilka sovietica | `kremniy` | [M]; il Parol' sulla Shilka: non trovato (Q6) |
| Shilka della NVA | `nessuno` | l'interrogatore 1RL251 nella NVA non era usato [M] (32 §7.1) |
| ZU-23-2, Strela-2M, Strela-3 | `nessuno` | [M] |
| Igla-1 | `entrambi` | 1L14, facoltativo; lavora con Kremniy-2 e Parol' [M] (Q6). Nello scenario una squadra di Ohrdruf non lo ha (`nessuno`) |
| MiG-29 | `parol` | Parol' dalla nascita [M] (32 §4): `CatenaPatto::iff_caccia` |
| MiG-23, MiG-21 | `kremniy` | SRO-2M, SRZO-2 [M] (32 §4); per il MiG-23MLD «SRO-2M o Parol'» [B]: nel gioco Kremniy |

Dalla ricerca Q6: gli interrogatori Parol' di terra arrivano dal 1977–79 sui radar delle truppe radiotecniche e «da metà
anni '80» su P-19 e S-75, e interrogano anche i transponder Kremniy; nel gioco l'S-75 della RDT resta col Kremniy (nella NVA
il Parol' arriva alla fine degli anni '80, [M], 32 §7.2). L'Igla-1 col 1L14 blocca il lancio, e il tiratore può escludere il
blocco [M]: nel gioco non lo esclude.

**L'interrogazione** (`CatenaPatto::passo`). Ogni pezzo in posizione che ha il bersaglio, ha un interrogatore ed è entro
`iff_portata_m` interroga ogni `iff_ogni_s`. Il Parol' del Prizrak risponde giusto quando è acceso col codice del giorno, o
quando è in PERICOLO (`Protezione::iff_parol`). Se chi interroga sente il Parol' e il Parol' risponde, è una **risposta**: un
contatore (`risposte_iff`), e la prima volta un fatto («… interroga col Parol': risposta giusta, è dei nostri»). Se no, una
volta per pezzo: «… interroga col Parol': nessuna risposta», oppure «… interroga col Kremniy: nessuna risposta (il Parol' non
gli parla)».

**Ogni risposta è un'emissione** (32 §7.3 punto 5). Quando il contatore sale e c'è territorio a ovest del confine entro
150 km dal Prizrak (STIMA, come per il lampo), è una prova di grado 3 dalla parte della NATO: `elint:parol`, «risposte d'un
transponder Parol', da oltre il confine».

**IFF PERICOLO** (nodo 80, C5 §C5.3.6). Chi sente il Parol' non lancia (controllo 1), e alla prima risposta Wünsdorf avvia il
soccorso: un fatto, una prova di grado 4 dalla parte del Patto (`est_catena:soccorso`), e l'impronta della catena cambia. Chi
non sente il Parol' non ne sa niente.

### E4.10.3 Il piano della sortita

`VoloProva::protezione_patto` (`volo_patto.cpp`) riempie `Protezione` a ogni passo:

| Campo | Quando è vero |
|---|---|
| `corridoio` | su una via sicura sotto la sua quota (`in_corridoio_geometria(true)`), o dentro un corridoio della missione (`in_corridoio_geometria`: la sola geometria, senza l'orario), oppure nella zona della base (`VoloProva::nella_zona_base`): entro `raggio_zona_base()` dalla Sosna, cioè `zona_base_m` (20 km) o, a regola `zona_base_0883` spenta, i 12 km di prima, e non più di `zona_base_quota_m` sopra il campo |
| `finestra` | su una via sicura sempre: le vie sicure valgono a qualunque ora, come dal nodo 57. Se no, il tempo di volo non ha passato la fine della finestra (`corridoio_fino_s_`): la fine prevista del piano più 1800 s. La finestra vale dunque per i corridoi della missione e per la zona della base |
| `codice_respinto` | l'autenticazione è stata respinta (`Autenticazione::respinto`): codice sbagliato, scaduto, o nessuna risposta |
| `riconosciuto` | codice accettato, o rollio d'ala capito da un caccia: vale mezz'ora (`Autenticazione::riconosciuto`) |
| `iff_parol` | IFF acceso, e col codice giusto o in PERICOLO |
| `iff_pericolo` | la leva PERICOLO |
| `esercitazione` | oggi a est c'è un'esercitazione (lo stesso giorno su otto del rigore, §E4.3.15) |
| `notte` | missione notturna, o Sole sotto l'orizzonte |
| `ordine_caccia` | un caccia del Patto in scorta sul Prizrak ha avuto l'ordine di fuoco (§E4.10.6) |

**Che cosa cambia nell'autenticazione** (§E4.3.15). Con la regola accesa «atteso» vuol dire `nel_piano`: il codice lo si
chiede a chi è fuori dal piano. Prima si chiedeva a chi era fuori dal corridoio; di nuovo c'è la zona della base. Le vie
sicure valgono a qualunque ora, come prima. I caccia non si alzano per un oggetto protetto nemmeno in una missione di guerra
(`volo_prova.cpp`: la traccia del Prizrak esce dalla lista dei sospetti dell'est).

**La zona della base dalla 0.88.3** (regola `zona_base_0883`, D71; `VoloProva::raggio_zona_base`, `nella_zona_base`). Il
circuito d'atterraggio della guida (C7, la korobochka: 5 km oltre la pista, 7 km di lato, finale da 12 km) arriva con la terza
virata a 15,0 km dal centro della pista, con l'una e con l'altra prua; i voli interi del pilota di prova sono arrivati fino a
17,2 km («Waldheide», che arriva alla terza virata da sud e deve girare quasi su se stesso), e con i 12 km di prima
«Waldheide» era abbattuta dai nostri in guerra convenzionale. La zona è ora di 20 km (STIMA: 17,2 più 2 di margine), la quota
resta 3000 m (il circuito vola a 600). Quello che la zona più larga copre anche, misurato: nei nove voli interi della suite
(Cintura nord ai due gradini, Poligono in casa ai due, Misura, Colonna di Hersfeld, Lauda, Waldheide, Occhio spento) nessun
decollo né uscita passa fra 12 e 22 km dalla base fuori dai corridoi; nel rientro solo «Waldheide», 53 s fra 15,0 e 17,2 km.
Dentro i 20 km ci sono anche l'S-75 di Seebergen (13,3 km) e i Kub, gli Strela-10, le Shilka e gli Igla-1 di Ohrdruf (6–10 km),
come prima; la pista civile di Erfurt-Bindersleben resta fuori di poco (20,5 km), il Buk di Gotha a 21,5, il confine interno a
46 km. Un ingresso o un'uscita bassi entro 20 km dalla Sosna, nella finestra, sono ora nel piano anche fuori dal corridoio: non
si chiede il codice e nessuno spara.

**Il piano spento per ordine dalla 0.89.0** (regola `firma_089`; capitolo E5, §E5.3.14). Un foglio con `[compiti] fuori_piano`
dichiara la sortita fuori dal piano fra un punto d'ingresso e uno d'uscita: la rotta non entra nel piano, e durante la prova
(`VoloProva::piano_spento`) `protezione_patto` mette `corridoio` e `finestra` a falso, qualunque sia la posizione: corridoio,
finestra, zona della base e vie sicure non proteggono. Il campo nuovo **`Protezione::piano_spento`** è vero in quel tempo, ed
è **solo testo**: `CatenaPatto::causa` scrive «piano spento per ordine» al posto di «fuori dal corridoio» e «fuori dalla
finestra oraria»; il resto della causa è quello di sempre («codice respinto», e una delle due sull'IFF). **La catena non è
toccata altro che per questo**: lavora come contro un ignoto, con le stesse regole del §E4.10.1 a ogni gradino, e
l'autenticazione chiede il codice perché «atteso» è `nel_piano`. `riconosciuto`, `iff_parol` e `iff_pericolo` restano, e sono
la parola d'ordine con cui la prova si perde.

**Che cosa ferma la catena col piano spento** (verificato sul codice, e nel volo con `prove_firma_089_volo.cpp`):

| Parola d'ordine | Campo | Chi ferma |
|---|---|---|
| il codice accettato, o il riconoscimento dopo i segnali | `riconosciuto` (mezz'ora, `Autenticazione::riconosciuto`) | **tutti**: `protetto()` è vero |
| il Parol' col codice giusto | `iff_parol` | **solo chi lo sente** (`sente_parol`: i Buk; fra i caccia il MiG-29, che nessun sito d'allarme ha): il controllo 1 del §E4.10.1 |
| la leva PERICOLO | `iff_pericolo` | gli stessi del Parol'; e Wünsdorf avvia il soccorso (`est_catena:soccorso`, grado 4) |

Kub, Osa, Strela-10, Shilka, S-75, MiG-23 e MiG-21 interrogano col Kremniy (§E4.10.2) e non sentono il Parol': per loro il
Prizrak resta un ignoto. Nel gioco il Parol' è dunque una resa a metà. Misurato: «Bersaglio di controllo» in crisi a 1500 m,
IFF spento, la divisione arriva all'ordine di fuoco in due minuti e sparano Buk e S-75; col Parol' giusto i Buk non lanciano,
gli S-75 e i Kub sì, e l'aereo è perso. Dopo la mezzanotte il gruppo di ieri è respinto (`codice_respinto`, e la causa dice
«codice respinto» insieme a «piano spento per ordine»); quello di domani è accettato.

### E4.10.4 I reparti e i loro sensi

*Dalla 0.92.0 (regola `qualita_092`) la reazione di ogni pezzo cade dove dice la qualità dell'avversario del Patto, dentro la stessa forbice: §E4.12.*

`DifesaPatto` tiene un `ArmiNato` (§E4.9.2) con lo scenario `patto_fulda.toml`, e al posto dello schema NATO chiede il
permesso alla catena (`ArmiNato::permessi`). La catena d'un pezzo è quella del §E4.9.2: riposo, allarmato, scoperto, insegue,
tempo di reazione, permesso, inviluppo dell'arma, fuoco; senza permesso riferisce. In pace sono in posizione solo i reparti
con `pronta_in_pace`; il corto raggio è `in_caserma`; in crisi e in guerra sono tutti in posizione dall'inizio del volo. Le
ZU-23-2 hanno `solo_guerra`.

*Tabella scritta a mano da `data/scenari/patto_fulda.toml` (0.84.0), `[[sistema]]`.*

| Sistema | Senso | Puntamento | Reazione | Fra due colpi | Pronti + scorta | Ricarica | In volo insieme |
|---|---|---|---|---|---|---|---|
| S-75M Volkhov | radar P-18 | radar SNR-75 | 40–60 s (STIMA) | 6 s (STIMA) | 6 + 6 [M] | 180 s: 2–4 min [M] (Q6) | 2 (fino a tre [M]: qui due) |
| Buk-M1 | radar 9S18M1 | radar 9S35 | 20–24 s [B] | 3 s (STIMA) | 4 + 4 [M] | 720 s: 12 min dal 9A39 [A] (Q6) | 2 (STIMA) |
| Kub-M3 | radar P-40 | radar 1S91 | 22–28 s [M] | 5 s (STIMA) | 3 + 3 [M] | 600 s (STIMA [B]: nessun tempo trovato, Q6) | 2 (STIMA) |
| Osa-AKM | radar «Land Roll» di ricerca | lo stesso complesso, radar di tiro | 24–28 s [M] | 4 s (STIMA) | 6 + 6 [M] | 300 s: 5–6 min [A] (Q6) | 2 [M] |
| Krug-M1 | radar P-40 | radar 1S32 | 30–45 s (STIMA) | 8 s (STIMA) | 2 + 2 [M] | 750 s: 10–15 min con due 2T6 [M] (Q6) | 2 [M] |
| Strela-10M2 | allarme per radio, poi occhi | ottico | 6–10 s (STIMA) | 5 s (STIMA) | 4 + 4 [M] (4 o 8 dentro: fonti in conflitto, il più basso) | 180 s: a mano, ~3 min [M] (Q6) | 1 |
| ZSU-23-4 Shilka | radar RPK-2 | radar RPK-2 | 6–9 s (STIMA) | 2 s (STIMA) | — | — | — |
| ZU-23-2 | occhi | ottico | 5–8 s (STIMA) | 2,4 s (400 colpi/min pratici [M]) | — | — | — |
| Strela-2M | occhi | cercatore | 6–10 s [M] | 13 s [M] | 1 + 4 [M] | 13 s | 1 |
| Strela-3 | occhi | cercatore | 6–10 s (STIMA) | 13 s | 1 + 4 | 13 s | 1 |
| Igla-1 | occhi | cercatore | 5–8 s (STIMA) | 13 s | 1 + 4 | 13 s | 1 |

**Le armi a vista** hanno in più la probabilità d'aprire il fuoco (PROPOSTA DI GIOCO, 32 §8.5) e la distanza a cui
riconoscono (`identifica_m`, STIMA):

| Sistema | `p_fuoco_giorno` | `p_fuoco_notte` | Riconosce entro | Altro |
|---|---|---|---|---|
| Strela-10M2 | 0,25 | 0,1 | 3000 m | non con le nubi in mezzo |
| Shilka sovietica | 0,2 | 0,2 | 2500 m | errore di mira 3 mrad (STIMA) |
| Shilka della NVA | 0,4 | 0,4 | 2500 m | errore di mira 3 mrad (STIMA) |
| ZU-23-2 | 0,4 | 0,1 | 2000 m | solo di giorno, sopra 5 lux (STIMA); non con le nubi; 8 mrad (STIMA) |
| Strela-2M | 0,5 | 0,15 | 2000 m | bersaglio in coda non oltre 260 m/s [M]; non con le nubi |
| Strela-3 | 0,5 | 0,15 | 2000 m | bersaglio non oltre 310 m/s [M]; non con le nubi |
| Igla-1 | 0,2 | 0,05 | 2000 m | bersaglio non oltre 360 m/s [M]; non con le nubi |

**I sensi** sono quelli del §E4.9.2, con gli stessi numeri per gli occhi (`[occhi]`: β = 30 000, e il resto: «gli occhi sono
occhi»). In più:
- *i radar nuovi* di `data/radar/`: P-40, PRV-13, SNR-75, 9S18M1, 9S35, i due del «Land Roll», i due dell'RPK-2, 9S86; bande
  e portate dal dossier 32 §9.1 [M], le portate riferite a una sezione STIMA come per gli altri radar del motore. Il Prizrak ha
  la sua firma (C3): il P-18 metrico lo vede meglio dei radar NATO (dossier 13 §5);
- *l'allarme per radio*: il P-40 del reggimento (`radar_faar = "p40"`, sui reparti con `faar`: i Kub di Ohrdruf e di Weimar)
  avvisa le batterie Strela-10 e i tiratori, come il FAAR per la NATO (32 §5.2 [M]);
- *i cercatori infrarossi* (`[[cercatore]]`): portate d'aggancio in coda contro il caccia di riferimento, tutte STIMA perché
  nessuna è pubblicata: Strela-2M 3,5 km, Strela-3 5 km, Igla-1 6 km, Strela-10 7 km; R-60M 10 km, R-13M 6 km, R-73 20 km.

*Tabella scritta a mano da `patto_fulda.toml`, `[[reparto]]`.*

| Reparto | Sistema | Di chi | Posto | In pace | Pezzi |
|---|---|---|---|---|---|
| FRA-513 Seebergen | S-75 | RDT | 50,925 N, 10,786 E | **in servizio** | 1 |
| FRA-512 Blankenburg | S-75 | RDT | 51,216 N, 10,770 E | **in servizio** | 1 |
| FRA-514 Remda | S-75 | RDT | 50,781 N, 11,209 E | in caserma | 1 |
| FRA-511 Dietersdorf | S-75 | RDT | 51,520 N, 11,056 E | in caserma | 1 |
| 923° btg Buk, Gotha-Trügleben | Buk | URSS | 50,957 N, 10,642 E | in caserma | 2 |
| 526° btg Buk, Bad Langensalza | Buk | URSS | 51,108 N, 10,647 E | in caserma | 2 |
| 519° btg Buk, Meiningen | Buk | URSS | 50,568 N, 10,415 E | in caserma | 2 |
| 520° btg Buk, Mühlhausen | Buk | URSS | 51,209 N, 10,458 E | in caserma | 2 |
| 915° rgt Kub, Ohrdruf | Kub | URSS | 50,82 N, 10,75 E | **in servizio** (PROPOSTA) | 1 |
| 915° rgt Kub, Ohrdruf, 2ª batteria | Kub | URSS | 50,835 N, 10,72 E | in caserma | 1 |
| 1075° rgt Kub, Weimar | Kub | URSS | 51,02 N, 11,25 E | in caserma | 2 |
| 901° rgt Kub, Naumburg | Kub | URSS | 51,15 N, 11,81 E | in caserma | 2 |
| 286° rgt Osa, Halle | Osa | URSS | 51,48 N, 11,97 E | in caserma | 2 |
| FRR-4 Kub, Erfurt | Kub | RDT | 50,96 N, 11,06 E | in caserma | 1 |
| FRR-3 Krug, Hohenmölsen | Krug | RDT | 51,157 N, 12,10 E | in caserma | 1 |
| batteria Strela-10, 39ª div., Ohrdruf | Strela-10 | URSS | 50,80 N, 10,70 E | nei parchi | 2 |
| batteria Shilka, 39ª div., Ohrdruf | Shilka | URSS | 50,81 N, 10,71 E | nei parchi | 2 |
| tiratori Igla-1, 39ª div., Ohrdruf | Igla-1 | URSS | 50,79 N, 10,73 E | nei parchi | 2 |
| tiratori Igla-1 senza interrogatore, Ohrdruf | Igla-1 (`iff` = `nessuno`) | URSS | 50,78 N, 10,76 E | nei parchi | 1 |
| tiratori Strela-3, Meiningen | Strela-3 | URSS | 50,57 N, 10,40 E | nei parchi | 2 |
| tiratori Strela-2M, Eisenach | Strela-2M | URSS | 50,98 N, 10,32 E | nei parchi | 2 |
| batteria Shilka della NVA, Erfurt | Shilka (NVA) | RDT | 50,97 N, 11,03 E | nei parchi | 2 |
| tiratori Strela-2M della NVA, Erfurt | Strela-2M | RDT | 50,95 N, 11,05 E | nei parchi | 2 |
| ZU-23-2 del FRA-513, Seebergen | ZU-23-2 | RDT | 50,927 N, 10,79 E | **solo in guerra** | 2 |

**La natura delle posizioni.**
- *FRR-51*: sedi e coordinate [M] (32 §2.4); due battaglioni su quattro in servizio ogni giorno [M] (32 §5.1); quali due,
  PROPOSTA (i più vicini alla base).
- *18ª brigata*: Buk dal 1985 [M]; le posizioni sono quelle del **1988** [B]: per il 1985–86 la ricerca Q6 non le ha trovate.
  Sostituiscono i «Krug» di Gotha e di Sondershausen che il gioco aveva, sbagliati per il 1986 (32 §0.1).
- *Reggimenti di divisione dell'8ª armata della Guardia*: sedi [M]; sistemi dagli inventari del 1990, per il 1986 [B] (32
  §2.2). Una batteria Kub nel servizio di pace è PROPOSTA: è il Kub che il gioco aveva già in pace.
- *NVA*: FRR-4 di Erfurt col Kub per tutto il 1986, e FRR-3 di Hohenmölsen col Krug su due battaglioni: [A] (Q6: rwd-mb3.de,
  de.wikipedia; il dossier 32 §2.5 li dava [B]). Dalla stessa ricerca, fuori dallo scenario: FRR-7 col Kub, FRR-11 col Kub
  nel 1986 e l'Osa dal 1987. Il FRR-4 era nel servizio di pace solo d'inverno [M]: nel gioco no.
- *Corto raggio*: accanto ai reparti che difende, PROPOSTA; in pace chiuso nei parchi (32 §6).
- *ZU-23-2*: la difesa ravvicinata dei battaglioni S-75, solo in mobilitazione [M].

**Sulle colonne** (`VoloProva::crea_patto`). Se il livello non è pace, ogni colonna del Patto ha sul primo mezzo uno
Strela-2M e una Shilka sovietica (32 §2.2: ogni battaglione ha i suoi tiratori, ogni reggimento le sue Shilka). Si muovono
col mezzo, una volta al secondo; se il mezzo è distrutto il pezzo è fuori uso.

`militari.toml` tiene ancora le quattro voci `[[sam]]` del §E4.3.8, con una nota: servono ai nastri di prima.

### E4.10.5 Le armi: come guidano, e che cosa misurano le prove

| Guida (`guida.tipo`) | Armi | Il riferimento vale finché |
|---|---|---|
| `sar`, illuminatore `terra` | Buk (9M38M1), Kub (3M9M3) | il radar di tiro del pezzo che ha lanciato tiene il bersaglio |
| `comando_sar` | S-75M (V-759), Krug (3M8M2), Osa (9M33M3) | il pezzo che ha lanciato tiene il bersaglio col radar |
| `ir` | Strela-10 (9M37M), Strela-2M (9M32M), Strela-3 (9M36), Igla-1 (9M313); R-60M e R-13M dei caccia | il cercatore vede (§E4.9.3) |

Il semiattivo lanciato da terra è l'apertura nuova del motore dei reparti; il resto è come al §E4.9.3. Shilka e ZU-23-2
sparano il proietto OFZT da 23 mm (980 m/s alla bocca [M]); i MiG il GSh-23L.

**Inviluppi** (dai file di `data/armi`; la natura è quella scritta nel file):

| Arma | Distanza | Quota sul pezzo | Natura |
|---|---|---|---|
| 9M38M1 Buk-M1 | 3,3–35 km | 15–22 000 m | [M] |
| 3M9M3 Kub-M3 | 4–25 km | 20–8000 m | [M] |
| 9M33M3 Osa-AKM | 1,5–10 km | 25–5000 m | [M]; una fonte dà 15 km [B]: fra le fonti in conflitto vale il più basso, PROPOSTA DI GIOCO (32 §3.3) |
| 3M8M2 Krug-M1 | 6–50 km | 150–24 500 m | [M] |
| V-759 (S-75M) | 6–56 km | 100–30 000 m | [M]; la scheda del FRR-51 dà 7–43 km |
| 9M37M Strela-10M2 | 0,8–5 km | 10–3500 m | [M] |
| 9M32M Strela-2M | 0,8–4,2 km | 15–2300 m | massimi [M]; minimi STIMA [B] |
| 9M36 Strela-3 | 0,5–4,1 km | 15–3000 m | massimi [M]; minimi STIMA [B] |
| 9M313 Igla-1 | 0,5–5 km | 10–3500 m | [M]; distanza minima STIMA [B] |
| 23 mm di Shilka e ZU-23-2 | utile 2,5 km | — | [M] |
| GSh-23L dei MiG | utile 800 m | — | STIMA |

**Misurato nel gioco** (`prove_patto.cpp`) contro il dossier 32 §3. Il bersaglio è fermo per le armi a guida radar, in
allontanamento a 150 m/s per quelle infrarosse.

| Arma | Dossier 32 | Nel gioco |
|---|---|---|
| 9M38M1 Buk-M1 | ~Mach 3; 35 km | Mach 3,01 (965 m/s); 25 km a 5000 m in 33,9 s |
| 3M9M3 Kub-M3 | Mach 2,8; 25 km; volo fino a 70 s | Mach 2,83 (931 m/s); 18 km a 3000 m in 26,3 s |
| 9M33M3 Osa-AKM | Mach 2,4 medio; 10 km | Mach 2,44 di punta (811 m/s); 8 km in 12,7 s (media Mach 1,9) |
| 9M37M Strela-10M2 | 517–550 m/s; 5 km | 543 m/s |
| 9M32M Strela-2M | 430–580 m/s; 4,2 km | 497 m/s |
| 9M36 Strela-3 | 470 m/s; 4,1 km | 470 m/s |
| 9M313 Igla-1 | 570 m/s; 5 km | 575 m/s |
| V-759 (S-75M) | ~Mach 3; 43–56 km | Mach 3,16 (947 m/s); 30 km a 10 000 m in 43,2 s |
| 3M8M2 Krug-M1 | ~Mach 4; 50 km | Mach 3,73 (1102 m/s) a 12 000 m; 35 km in 54,1 s |

**Che cosa è tarato.** Il metodo è quello della 0.82.1 (§E4.9.3): le durate dei motori della fonte dove ci sono, la
velocità viene da sé, e si ritocca la resistenza; dove la spinta è STIMA è dichiarato nel file dell'arma. Le velocità del
dossier sono [M] (per il Buk e l'S-75 «circa»); le ripartizioni delle spinte fra le fasi sono STIMA [B] (32 §3.1–§3.3). Per
l'Osa la fonte dà Mach 2,4 **medio**: il gioco ha Mach 2,44 **di punta** e una media di Mach 1,9 su 8 km, cioè resta sotto la
fonte; il Krug arriva a Mach 3,73 contro «circa Mach 4».

### E4.10.6 I caccia

*Dalla 0.92.0 (regola `qualita_092`) l'ordine, il permesso, gli avvisi e la decisione dopo «mi segue» cadono dove dice la qualità dell'avversario del Patto, dentro la stessa forbice: §E4.12.*

La sequenza del nodo 53 resta com'è (§E4.3.7): guida da terra, radar di bordo, vista, di fianco, identificazione, permesso
(60 s più fino a 120 s, STIMA), razzi, raffica di sbarramento (30–60 s fra un passo e l'altro, STIMA). Al terzo passo, con
la regola accesa, **non si estrae più un esito**: la pratica segna `fuoco_ordinato`, la guida dice «DISTRUGGA», e il fatto è
«ordine di fuoco: non ha risposto ai segnali, ai razzi né alla raffica». Da lì:

- `ReazioneAerea::ordinati_patto` dà i caccia in scorta sul Prizrak con l'ordine; `Protezione::ordine_caccia` diventa vero,
  e in pace questo dà il permesso anche ai SAM in posizione (controllo 3);
- il volo chiama `ArmiNato::fuoco_caccia` per ogni caccia ordinato: la scelta dell'arma è quella del §E4.9.4, col carico di
  `[[carico]]`;
- prima chiede il permesso a `CatenaPatto::permesso_caccia`: no se il caccia sente il Parol' e il Parol' risponde, no se il
  bersaglio è protetto, no senza l'ordine; se no sì, «ordine di Wünsdorf dopo razzi e raffica ignorati: …» o, in guerra,
  «guerra, ordine del posto di guida: …».

| Tipo | Carico nel gioco | Dato del dossier 32 §4 | IFF |
|---|---|---|---|
| MiG-23MLD (Köthen) | 4 R-60M; GSh-23L, 200 colpi | 2 R-24 e 2–4 R-60M, GSh-23L da 200 colpi [M]. L'R-24 non è nel gioco | Kremniy |
| MiG-21MF (NVA, Holzdorf) | 2 R-13M; GSh-23L, 200 colpi | R-3S, R-13M; GSh-23L [M] | Kremniy |
| MiG-29 (9.12) | 2 R-27R, 4 R-73 | 2 R-27R, R-60M o R-73, GSh-30-1 da 150 colpi [M] | Parol' |

Il carico del MiG-29 è pronto, ma nessun sito d'allarme del gioco lo ha.

**Dalla 0.84.1 questo capoverso e la sequenza qui sopra valgono solo con la regola `segnali_0841` spenta**; con la regola
accesa la fase di scorta è quella del §E4.11 (le armi, il permesso e la tabella dei carichi restano questi).

**Il rollio d'ala** (nodo 57, §E4.3.15) valeva come prima: tre inversioni oltre i 15° in 20 s col caccia entro 3 km, di notte
con le luci accese, capito sette volte su dieci (STIMA). Capito, la pratica si chiude, la coppia rientra, e `riconosciuto`
resta vero per mezz'ora: per quel tempo tutta la catena tratta il Prizrak da protetto. Di notte a luci spente il caccia
arriva col radar ma non vede il Prizrak (la vista di notte su un aereo spento è di poche centinaia di metri, §E4.3.7):
l'identificazione a vista non comincia, e non ci sono né rollio capito, né razzi, né raffica, né ordine. È il comportamento
del nodo 53, non cambiato.

### E4.10.7 Contro la NATO

`VoloProva::patto_intruso_passo`. Una volta al secondo si cerca un aereo della NATO a est del confine: un caccia NATO della
reazione, un volo militare NATO del calendario, un aereo di prova. Per quello c'è un **secondo motore** con gli stessi
reparti (`patto_nato_`), che lo guarda al posto del Prizrak (`MondoNato::altro`: nessun danno al Prizrak). La sua protezione
è `nato = vero`, fuori da tutto: in pace i reparti lo tengono e nessuno spara, la RDT chiede e Wünsdorf nega; in crisi e in
guerra vale la catena. Il motivo scritto: «aereo della NATO oltre il confine: nessuna risposta agli interrogatori».

**L'esito** (`patto_esito_intruso`) è per distanza di scoppio, come per gli aerei del nodo 81 (D3): entro `letale_per_raggio`
del raggio di scoppio dell'arma cade di sicuro; da lì al raggio cade con probabilità che cala linearmente fino a zero, se no
è danneggiato; oltre il raggio niente. Un volo del calendario abbattuto cade, danneggiato devia (§E4.9.4). Per la NATO è una
prova: grado 8 se è abbattuto, 6 se è colpito. Le scorte dei due motori **non sono in comune**. *Dalla 0.98.0 lo sono (§E4.17).*

### E4.10.8 Esiti e debriefing

**Sul Prizrak** gli esiti sono quelli del §E4.9.5 (schegge, soffio e colpi diretti col motore del capitolo E1), e valgono le
contromisure del capitolo D4: uno Strela-2M è di classe I come il Redeye; l'avvisatore di lancio vede anche le fiamme dei
nostri; l'SPO-15 sente i loro radar.

**`CatenaPatto::causa`**, la riga di che cosa mancava, messa in fila coi punti e virgola:

```
«piano spento per ordine»        se piano_spento è vero (0.89.0), e allora non le due righe qui sotto
«fuori dal corridoio»            se corridoio è falso
«fuori dalla finestra oraria»    se finestra è falsa
«codice respinto»                se l'autenticazione è stata respinta
e sempre:  «IFF acceso, ma chi spara non sente il Parol'»   oppure   «IFF spento o col codice sbagliato»
```

**Il debriefing** (`VoloProva::riga_patto`, `missione.cpp`). Se un reparto del Patto ha sparato, in testa alle osservazioni:
«Fuoco amico: la protezione non ha funzionato. Che cosa è mancato: *causa*.» La causa è quella del momento del primo lancio
o della prima raffica. Poi una riga per reparto, nella forma del §E4.9.1, col perché della catena.

**Le prove** (§E4.3.16), dalla parte del Patto salvo dove è detto:

| Fatto | Grado | Chiave |
|---|---|---|
| Un reparto lo tiene e non spara | 3 un radar, 1 chi lo vede | `est_radar:…`, `est_occhi:…` |
| La RDT ha chiesto a Wünsdorf | 2 | `est_catena:rdt:…` |
| Traccia ignota fuori dal piano | 3 | `est_catena:ignota` |
| Wünsdorf ha avviato il soccorso | 4 | `est_catena:soccorso` |
| Un reparto ha lanciato o aperto il fuoco | 6 | `spari:patto:…` |
| I rottami del Prizrak abbattuto in casa | 7 | `rottami:patto` |
| Risposte del Parol' sentite da ovest | 3, dalla parte della NATO | `elint:parol` |
| Un aereo NATO colpito o abbattuto a est | 6 o 8, dalla parte della NATO | `patto:nato:…` |

**Il registro in volo**: «LANCIO *arma* DA *chi*», «FUOCO DA *chi* · *arma*», «SCOPPIO *arma* A *n* M» (sotto 1000 m), «A
TERRA CI HANNO PRESI PER NEMICI» (un'arma a vista ha deciso di sparare), «COLPITI DAI NOSTRI: …», «ABBATTUTO DAI NOSTRI: …»
(con la regola dei danni a 1 o più: «TI AVREBBERO ABBATTUTO»), «DIFESE DEL PATTO: ABBATTUTO | COLPITO *chi*».

**Cosa si sente in gioco.** Dentro il piano, niente: i reparti inseguono, la Beryoza può sentire i loro radar, e nel
debriefing si legge chi teneva il Prizrak e perché non ha sparato. L'impronta del pilota di prova è invariata con la regola
accesa e spenta (`B11DD66B7D36DB3C`, 28 776 passi): vola «Porta aperta», una missione di guerra; parte dentro il corridoio, i
Buk di Meiningen lo tengono a 8–10 km e non sparano («oggetto pianificato»); sul bersaglio, a ovest del confine, è fuori dal
piano, ma lì nessun'arma del Patto arriva; rientra nel piano prima di tornare a portata.

### E4.10.9 Limiti noti

- I Mi-24 di confine non hanno armi vere: restano gli elicotteri del nodo 53, che identificano.
- I caccia del Patto contro un intruso NATO lo identificano e basta: sparano i SAM. *Dalla 0.84.1 fanno la sequenza intera (§E4.11.6).*
- Nessun sito d'allarme ha i MiG-29 (il carico c'è, il sito no). R-24 e R-3S non ci sono.
- Il disturbo amico acceso (32 §8.4) non c'è come caso.
- Il livello non cambia durante il volo: i reparti in caserma al decollo ci restano, come per la NATO.
- I modelli 3D dei pezzi nuovi mancano: il Kub e gli spalleggiabili non si vedono; Buk e S-75 usano il modello del
  lanciatore Krug.
- Le scorte non sono in comune fra il motore che guarda il Prizrak e quello che guarda l'intruso. *Dalla 0.98.0 lo sono (§E4.17).*
- Regole e conseguenze per un civile colpito non ci sono.
- Il blocco del lancio per risposta IFF è esteso a tutti gli interrogatori; nella fonte vale per alcuni (32 §7.3). Il
  tiratore dell'Igla-1 non esclude il blocco.
- Di notte a luci spente l'identificazione a vista dei caccia non comincia (§E4.10.6). *Dalla 0.84.1 comincia: il caccia col solo contatto radar si avvicina in coda con un faro (§E4.11.5).*
- Le posizioni dei battaglioni Buk sono quelle del 1988; quali battaglioni S-75 sono in servizio è una scelta fissa.
- La Kh-58 e il localizzatore non sentono i radar dei pezzi nuovi, come per la NATO (§E4.9.7).

### E4.10.10 Casi di prova

Sedici casi in `prove_patto.cpp` (il modulo da solo) e nove in `prove_patto_volo.cpp` (dentro il volo vero; uno gira solo con
`PRIZRAK_FOTO_084`).

| File, caso | Che cosa controlla |
|---|---|
| `prove_patto.cpp`, «patto, le armi: velocità, tempo di volo e portata contro i numeri del dossier 32 §3» | La tabella del §E4.10.5 |
| `prove_patto.cpp`, «patto, la protezione: dentro corridoio e finestra nessuno spara, in pace, in crisi e in guerra; fuori, in guerra, sì» | Kub, Shilka della NVA e Strela-2M lo tengono e riferiscono, senza un lancio né una raffica; fuori, in guerra, il Kub lancia, e il perché dice «fuori dal corridoio» e «IFF spento» |
| `prove_patto.cpp`, «patto, fuori finestra: lo stesso corridoio a orario scaduto non protegge più» | Il Kub lancia; il perché dice «fuori dalla finestra oraria»; un solo fatto «fuori dal piano» |
| `prove_patto.cpp`, «patto, l'IFF: il Parol' giusto blocca il lancio di chi lo sente (Buk) e non di chi non lo sente (Kub col Kremniy), a qualsiasi tensione» | Il controllo 1; col Parol' spento anche il Buk lancia |
| `prove_patto.cpp`, «patto, IFF PERICOLO dentro la catena: chi interroga col Parol' non spara e Wünsdorf avvia il soccorso» | Il soccorso |
| `prove_patto.cpp`, «patto, la RDT chiede e Wünsdorf nega, coi tempi; in esercitazione la risposta tarda tre volte» | I ritardi dentro le coppie; `fattore_esercitazione` |
| `prove_patto.cpp`, «patto, in pace fuori dal piano: senza l'ordine di Wünsdorf nessuno lancia; con l'ordine (i caccia hanno esaurito i segnali) il SAM lancia» | Il controllo 3 |
| `prove_patto.cpp`, «patto, crisi: i SAM sovietici aspettano l'ordine della divisione, la RDT quello di Wünsdorf» | Il controllo 6; un solo ordine della divisione |
| `prove_patto.cpp`, «patto, crisi e guerra sopra le colonne: le armi a vista senza interrogatore aprono il fuoco con la probabilità del 32 §8.5, di giorno e di notte» | Su molti semi lo Strela-2M apre il fuoco 0,5 delle volte di giorno in guerra, 0,15 di notte, un quinto in crisi; in pace mai, dentro il piano mai |
| `prove_patto.cpp`, «patto, una Shilka della NVA in guerra fuori dal piano: spara proietti veri e fa danno al Prizrak; debriefing con la causa» | Proietti veri, danno, la causa |
| `prove_patto.cpp`, «patto, danni sul Prizrak per famiglia d'arma: un SAM a guida radar, un infrarosso a spalla, il cannone» | Un Kub su un bersaglio di firma normale; un Igla-1 senza interrogatore su un bersaglio che s'allontana |
| `prove_patto.cpp`, «patto, le contromisure del nodo 83 contro le armi del Patto: un bengala inganna uno Strela-2M come un Redeye» | La classe del cercatore |
| `prove_patto.cpp`, «patto, scorte e ricarica: il Kub lancia i suoi tre, ricarica dal trasportatore e resta a secco» | Sei lanci in tutto; fra il terzo e il quarto la ricarica di 600 s |
| `prove_patto.cpp`, «patto, perdita della guida: il radar di tiro spento lascia il missile senza illuminazione» | Il semiattivo da terra |
| `prove_patto.cpp`, «patto, contro un aereo della NATO che sconfina: in pace lo si tiene e non si spara, in guerra il SAM lancia e lo scoppio è vicino» | §E4.10.7 |
| `prove_patto.cpp`, «patto, lo scenario: schieramento del 1986, IFF per sistema, in pace solo il servizio di pace è in posizione; determinismo» | A Gotha il Buk e non il Krug; Eckolstädt non c'è; in pace due S-75 su quattro e una batteria Kub; due corse uguali bit per bit, con fuoco |
| `prove_patto_volo.cpp`, «patto nel volo: la regola spenta non crea niente» | Nessun oggetto, impronta zero |
| `prove_patto_volo.cpp`, «patto nel volo, la protezione in pace: attorno alla base, con la firma vera e l'IFF spento, la RDT chiede, Wünsdorf nega e nessuno spara» | Nove minuti in cerchio sulla Sosna: sempre nel piano, tre reparti in posizione, «oggetto proprio, non ingaggiare», impronta zero, nessun caccia |
| `prove_patto_volo.cpp`, «patto nel volo, fuoco amico: in guerra fuori corridoio un SAM dei nostri lancia, e il debriefing dice che cosa è mancato; lo stesso volo dentro il piano passa» | A est di Erfurt verso ovest a 1500 m, a portata dei Kub di Weimar e di Erfurt |
| `prove_patto_volo.cpp`, «patto nel volo, contro la NATO: un aereo NATO oltre il confine in pace è seguito e nessuno spara; in guerra un SAM lo ingaggia» | §E4.10.7 nel volo |
| `prove_patto_volo.cpp`, «patto nel volo, il rollio d'ala di giorno: il caccia arriva, il Prizrak dondola le ali, il caccia lo riconosce e rientra senza sparare» | Nessun ordine, nessun colpo |
| `prove_patto_volo.cpp`, «patto nel volo, senza rollio d'ala di giorno: razzi davanti, raffica di sbarramento, poi l'ordine e le armi vere» | Il perché dice «razzi e raffica ignorati»; la riga del debriefing dice «fuori dal corridoio» e «codice respinto» |
| `prove_patto_volo.cpp`, «patto nel volo, il rollio d'ala di notte: con le luci accese il caccia lo riconosce e rientra; a luci spente non lo vede affatto, né lui né il suo dondolio» | A luci spente: né riconoscimento, né razzi, né ordine, né fuoco |
| `prove_patto_volo.cpp`, «patto nel volo: due voli uguali con un fuoco amico danno la stessa impronta; un nastro con un ingaggio del Patto si rigioca fedele; regola spenta, niente» | Determinismo e replay |
| `prove_patto_volo.cpp`, «patto foto: un pezzo che spara visto da fuori e il debriefing d'un fuoco amico con la causa (solo con PRIZRAK_FOTO_084)» | Le istantanee: gira solo con la variabile d'ambiente |

**Fonti.** Dossier 32: §0.1 (i quattro fatti nuovi), §2 (schieramento), §3 (armi), §4 (caccia), §5 (catene e tempi), §6
(regole per tensione), §7 (IFF), §8 (fuoco amico, probabilità delle armi a vista), §9 (sensi, scorte, ricarica). Dossier 13
§8 (IFF e fuoco amico, oggetti pianificati). Dossier 26 (base, autenticazione, rollio d'ala). Dossier 23 §3 (caccia della
difesa). Ricerca Q6 dell'11/11/2026.

## E4.11 I segnali d'intercettazione (correzione 0.84.1, regola segnali_0841)

*Nel gioco dalla 0.84.1, 12/11/2026. Regola `segnali_0841` (A1, §A1.3.8), spenta per i nastri < 0.84.1 e fuori dal nastro; vuole
`patto_084`. Riferimenti: dossier 37 per intero (§2 la tavola del 1986 e le tre fasi, §4 la pratica del Patto, §7 il Prizrak
intercettato, §8 le proposte S1–S11); catalogo F20, D61, D63. Codice: `engine/app/segnali.hpp`, `segnali.cpp` (i gesti del
pilota, il visto e capito, la riga del verbale), `caccia_segnali.cpp` (la fase di scorta con la regola accesa),
`volo_segnali.cpp` (il collegamento al volo, il caso inverso, la torre), `caccia.cpp` (il contatto radar di notte, lo stacco),
`scena_debriefing.cpp` (la pagina VERBALE). Volume 1: capitolo 12, §12.1.1 «Se vi intercettano», e appendice C.*

**Tutti i numeri di questo paragrafo sono STIMA.** La tavola dell'ICAO non ne dà nessuno (dossier 37 §2.2: né gradi, né
quante volte, né in quanti secondi); i testimoni stanno fra 30 e 500 m, e la raccomandazione mette il capo «a non meno di
300 m». Le soglie con cui il programma riconosce un gesto sono una necessità del programma, non un dato. **Sono PROPOSTA DI
GIOCO**, dichiarate nel volume 1: la serie 1 fatta da un caccia della NATO a un aereo militare del Patto (nessun caso
trovato, 37 §3.1) e il passaggio sulla pista di casa dondolando le ali come segnale di radio in avaria (37 §5, un racconto).

### E4.11.1 I gesti del pilota (`GestiPilota`, `segnali.cpp`)

Riconosciuti a ogni passo dai comandi che ci sono: nessun tasto e nessun bit nuovo. Un gesto riconosciuto esce una volta.

| Gesto | Come lo riconosce il programma | Costante |
|---|---|---|
| Dondolio | L'ala oltre ±15° da una parte e poi dall'altra, dentro 10 s: due inversioni (alla 0.84.0 erano tre in 20 s) | `DONDOLIO_GRADI`, `DONDOLIO_INVERSIONI`, `DONDOLIO_ENTRO_S` |
| Luci a ritmo regolare (serie 5) | Almeno quattro cicli acceso-spento (otto cambi, sette intervalli) delle luci di navigazione o di formazione, senza pause oltre 5 s; l'intervallo più lungo non oltre 1,6 volte il più corto | `LUCI_CICLI`, `LUCI_PAUSA_S`, `LUCI_REGOLARE` |
| Luci a ritmo irregolare (serie 6) | Lo stesso, col più lungo almeno 2,5 volte il più corto | `LUCI_IRREGOLARE` |
| Luci confuse | Fra 1,6 e 2,5: chi guarda vede lampeggiare e non capisce | — |
| Carrello giù, carrello su | Il cambio di `Configurazione::carrello_fuori` | — |

### E4.11.2 Visto e capito (`leggi_gesto`, S4)

Ogni segnale passa per due domande. La geometria decide quasi sempre; il seme entra in due punti soli.

| Chi guarda | Condizione | Esito |
|---|---|---|
| il pilota d'un caccia | di notte, l'altro a luci spente | non visto |
| | il carrello, di notte | non visto: servirebbero i fari d'atterraggio, e il Prizrak non li ha |
| | l'altro dentro 10° dalla sua coda (non per il carrello: chi gira sul campo vira apposta) | non visto |
| | un gesto fatto con l'aereo oltre 1000 m di giorno, 1500 m di notte | non visto |
| | un lampeggio di luci oltre 400 m di giorno, 5000 m di notte | non visto |
| | il carrello oltre 4000 m di giorno | non visto |
| | oltre la visibilità del meteo | non visto |
| | oltre l'80% della distanza massima | visto una volta su due (dal seme) |
| | di notte, visto | capito tre volte su quattro (dal seme); di giorno sempre |
| | le luci «confuse» | visto, non capito |
| il pilota del Prizrak | il caccia oltre 135° dal muso | non visibile: dietro le spalle |
| | sotto il muso (oltre 15° in basso, entro ±25°), sotto la guancia (oltre 30°, entro ±70°), sotto la pancia (oltre 50°) | non visibile |
| | entro 2,5° da un montante del parabrezza (31° a destra e a sinistra), fra −5° e +30° | non visibile |
| | oltre 1500 m di giorno, 4000 m di notte | non visibile |

Per il giocatore non c'è nessun dado: se il segnale era geometricamente visibile la striscia lo dice, se no tace, e il verbale
scrive perché. La serie 1 conta come vista se lo è stata in un qualsiasi istante degli otto secondi del dondolio.

### E4.11.3 La sequenza, per le due parti (`ReazioneAerea::scorta_0841`)

Gli elicotteri (siti `lento`) restano com'erano alla 0.84.0: affiancano e tirano i razzi. Per gli altri, il capo ha un «atto»:

| Atto | Dove sta rispetto al bersaglio (avanti, a destra, sopra) | Finché |
|---|---|---|
| `arrivo` | −500 m, −100 m, 0 (la NATO −100 m: da dietro e dal basso) | a 150 m dal posto, o 90 s |
| `fase1` | +50, −300, +30: a sinistra, sopra e davanti, a non meno di 300 m | 10 s sul posto |
| `fase2` | +20, −120, 0 (la NATO di notte −300, e accende un faro); si avvicina a non più di 8 m/s | 15 s sul posto: identificato |
| `sotto` (NATO, giorno) | 0, 0, −60 | 10 s: fotografa il ventre |
| `altro_lato` (NATO, giorno) | +20, +120, 0 | 12 s |
| `davanti` | +150, −40, +15: 15° a sinistra del muso, dentro il parabrezza di chi segue e fuori dal montante, dove chi guida lo vede voltandosi | sul posto |
| `dondola` | lo stesso; il rollio disegnato oscilla di ±35° con periodo 2 s; di notte le luci a scatti irregolari | 8 s |
| `attesa` | lo stesso | 20 s, o la risposta; il Patto ripete la serie 1 una volta, la NATO no |
| `guida` | vola per conto suo verso il campo, a non più di 20° d'inclinazione; regola la velocità per tenersi 150 m davanti a chi lo segue; scende a non più di 15 m/s | a 8 km dal campo |
| `circuito` | si allinea alla pista, carrello giù (di notte il faro), la sorvola a 450 m sul campo; poi gira a 1,8 km dal centro | l'atterraggio, o 420 s |
| `avvisi` (Patto) | +50, −120, 0; dopo la seconda raffica in coda a 500 m | l'ordine |
| `fianco` | il posto della fase I | il confine |

Il gregario sta sempre a −600, +150, +150: sopra e dietro, dall'altra parte. Da vicino (entro 300 m dal posto) il caccia è
tenuto in formazione per cinematica, con la velocità relativa limitata e l'inclinazione della virata dell'altro; da lontano
vola col suo modello di sempre (`muovi`). Finché il capo lo vede, la pratica vive dei suoi occhi (`t_visto` rinnovato a ogni
passo): alla 0.84.0 la sequenza durava meno dei 300 s dopo i quali una traccia persa sul quadro chiude la pratica.

**Seguire.** In `guida`: entro 1500 m e con la rotta entro 50° da quella del caccia; in `circuito`: entro 12 km dal campo.
Dopo 20 s il Patto riferisce («RISPONDE AI SEGNALI, MI SEGUE», o «NON HA RISPOSTO MA MI SEGUE»). Non seguire per 40 s è un
rifiuto; aver cambiato strada di oltre 60° rispetto al momento del segnale, con la rotta a più di 100° da quella del caccia e
oltre 1500 m, è una fuga dopo 12 s; una virata di oltre 60° durante il dondolio o l'attesa è una fuga subito. Chi aveva
dondolato e non segue ha dato una **risposta falsa**. Persa la vista mentre lo guidava, per il Patto è una fuga.

**La terra** (solo il Patto, `intercettato(.., terra_sa)`). Riferito «mi segue», dopo 60 s più fino a 120 s (dal seme, come il
permesso) decide: se il Prizrak è **dentro la finestra oraria della sortita**, in pace (livello pace, tensione sotto 2), senza
esercitazione e senza aver segnalato emergenza, «RIENTRATE, È DEI NOSTRI»: il capo fa la serie 2, la pratica si chiude e
`Autenticazione::riconosciuto_a_vista` vale mezz'ora. Se no, «PORTALO A TERRA A …». Non c'è nessuna estrazione: il «sette su
dieci» della 0.84.0 è tolto.

**Gli avvisi** (solo il Patto, S5). Dieci secondi dopo il rifiuto la raffica davanti al muso; dopo 30–60 s la seconda; dopo
altri 30–60 s l'ordine, una volta sola, e da lì `ordinati_patto` e le armi vere del §E4.10.6. Il perché del permesso dice
«ordine di Wünsdorf dopo segnali e raffiche ignorati». Di notte, con probabilità 1/3 (dal seme della pratica:
`p_senza_traccianti`, STIMA sul solo caso del 1983), il reparto non ha i traccianti: il fatto ha `visibile = falso`, in cabina
non compare niente e il caccia dice «HO SPARATO DAVANTI, NON REAGISCE». Un dondolio visto dopo la prima raffica riporta alla
serie 1, una volta.

**Le risposte del Prizrak** (`gesto_visto`), se viste e capite:

| Gesto | Il Patto | La NATO |
|---|---|---|
| dondolio durante la serie 1 o l'attesa | `risposto`: «capito, eseguo»; vale se poi segue | lo stesso |
| dondolio fuori dallo scambio | riferito com'è: non vuol dire niente (37 §5) | annotato |
| luci regolari (serie 5) | riferito; i tempi si allungano di 90 s, una volta | smette di chiedere: `fianco`, scorta |
| luci irregolari (serie 6) | riferito; lo si accompagna al campo più vicino, con pazienza tripla; la terra non richiama | `fianco`: scortato, non costretto |
| carrello giù in circuito | «capito, atterro» | lo stesso |
| carrello su sopra la pista (entro 2,5 km dal centro, 200–800 m sul campo), dopo il sorvolo: serie 4. Di notte, lì, un qualsiasi lampeggio di luci | un altro campo e la serie 1 di nuovo, una volta; la seconda è un rifiuto | lo stesso |
| fermo a terra | la pratica si chiude; il verbale va nel fascicolo (prova di grado 4) | «l'aereo è consegnato» (le prove di grado 8 e 9 sono quelle di sempre) |

**I campi** (`Campo`, `piste_vere`). Di partenza sono le basi del calendario militare; il volo ci mette sopra le piste
militari vere dei luoghi (posizione e orientamento), salvo la Sosna. Il Patto porta alla base della coppia; la NATO al campo
vero più vicino; «un altro campo» e «il campo più vicino» sono i più vicini fra i veri dello stesso lato.

### E4.11.4 Lo stacco (serie 2)

`ReazioneAerea::stacca`: per 8 s il caccia vira di 100° dalla parte dove sta, lontano dalla rotta dell'altro, salendo di
600 m; poi rientra. Lo fa il capo quando la terra richiama, quando il codice è accettato mentre gli è accanto
(`richiama_prizrak`) e, per la NATO, quando il Prizrak passa il confine.

### E4.11.5 Di notte col solo radar (D63)

In `vettore`, di notte, il capo che ha una traccia sul suo radar a meno di 3 km punta dritto sul contatto, regola la velocità
su quella della traccia di terra più la distanza (finisce 500 m in coda), accende il faro e lo riferisce. Nel fascio (entro
30° dal muso e 900 m) vede anche un aereo spento, e passa alla scorta. Il gregario, di notte, sta col capo che vede. In scorta
la vista su un aereo spento si perde oltre i 600 m, come prima.

### E4.11.6 I caccia del Patto contro un intruso della NATO (D61)

Il volo dice ai caccia quali aerei in cielo sono militari della NATO (`militari_nato`). Contro uno di loro oltre il confine
il capo del Patto fa la stessa sequenza: identificazione («un aereo militare della NATO: lo riferisce»), permesso, serie 1
due volte, guida, e, visto che non lo segue, le due raffiche. Poi **in pace** la terra dice «FUOCO NON AUTORIZZATO,
ACCOMPAGNALO AL CONFINE» e il capo torna al fianco; **in guerra** arriva l'ordine, `ordinati_patto_contro` dà i caccia al
secondo motore del Patto (`patto_nato_`) e quello li fa sparare con `fuoco_caccia`.

### E4.11.7 Il caso inverso, la torre, il verbale

- **Il caso inverso** (`VoloProva::osserva_passo`, S9), una volta al secondo: per ogni aereo in cielo entro 5 km di giorno e
  8 km di notte, se la cabina lo lascia vedere (stessa geometria del §E4.11.2): di giorno il tipo sotto i 500 m e le marche
  sotto i 100 m; di notte il tipo sotto i 300 m, solo se ha le luci, e le marche mai. Chi lo sta intercettando non conta.
- **La torre** (S11): un dondolio riconosciuto a meno di 2,5 km dalla pista della Sosna e sotto i 700 m sul campo, di notte
  solo a luci accese, accende le luci di pista come se si fosse chiesta la guida.
- **Il verbale** (`RigaVerbale`, S10): una riga per gesto (chi, che cosa, visto, capito, perché, che cosa ne è seguito) e
  una per nota (che cosa si è riferito e deciso). `VoloProva::verbale_segnali` le dà in ordine di tempo; la missione le mette
  fra gli eventi («Verbale. …») e conta nel sommario i segnali non passati; `ScenaMissione::pagina_verbale` è la settima
  pagina del debriefing.
- **Solo disegno**: il rollio del dondolio (`rollio_gesto`), le luci e il faro dei caccia, il carrello abbassato
  (`data/modelli/carrello_caccia.toml`, generico, uguale per tutti i tipi).

### E4.11.8 Limiti noti

- *(Chiuso alla 0.84.2, §E4.11.10: le risposte per radio ci sono, col tasto che c'era.)*
- Il transponder su 7700 non c'è, e non ci sarà finché il Prizrak non ha un transponder civile: ha solo il Parol'.
- *(Chiuso alla 0.84.2: i circuiti a ippodromo attorno a un intercettato lento ci sono.)*
- La nota 1 (a destra, se il tempo o il terreno lo impongono) non c'è: sempre a sinistra.
- Il caccia non «si fa notare» col postbruciatore, e la NATO non insiste in nessun modo.
- Gli elicotteri non fanno i segnali: affiancano e tirano i razzi, come alla 0.84.0.
- Nessun sito d'allarme ha i MiG-29: Wittstock, dove stavano nel 1986, è fuori dal teatro, e nel calendario il tipo non c'è.
- In guerra i caccia del Patto contro un intruso hanno l'ordine e le armi vere, ma nel volo vero non è provato: lì i SAM
  arrivano prima.
- Il carrello dei caccia è un disegno generico; i caccia non rallentano davvero alla velocità d'atterraggio.
- La scelta fra «è dei nostri» e «portalo a terra» guarda la finestra oraria, la pace e l'esercitazione: non il corridoio.

### E4.11.9 Casi di prova

Cinque casi in `prove_segnali.cpp` (i gesti e il visto e capito, senza il volo) e quindici in `prove_segnali_volo.cpp` (dentro
il volo vero, col pilota della prova che usa cloche, luci e carrello); uno in più in `prove_patto_volo.cpp`, rimasto dal
nodo 84: «patto nel volo, il Parol' e l'IFF PERICOLO (0.84.1)», in guerra fuori dal piano a nord di Mühlhausen (a IFF spento
i Buk lanciano; col Parol' giusto e in PERICOLO nessun Buk lancia, e Wünsdorf avvia il soccorso; chi ha il Kremniy lancia lo
stesso). Le quattro prove del rollio d'ala del nodo 84
(`prove_patto_volo.cpp`) girano con la regola spenta e passano com'erano.

| File, caso | Che cosa controlla |
|---|---|
| `prove_segnali.cpp`, «segnali, il dondolio: …» | Due inversioni oltre 15° in 10 s; un'ala sola, piano o poco: no |
| `prove_segnali.cpp`, «segnali, le luci: …» | Regolare, irregolare, confuso; tre cicli non bastano; una pausa spezza la serie |
| `prove_segnali.cpp`, «segnali, il carrello: …» | Due gesti, una volta per cambio |
| `prove_segnali.cpp`, «segnali, visto e capito (S4): …» | Lo stesso gesto visto e non visto per lato, distanza, notte, luci, nebbia; la cabina col lato cieco e i montanti |
| `prove_segnali.cpp`, «segnali, il verbale: …» | Il testo d'una riga, coi perché |
| `prove_segnali_volo.cpp`, «…Patto, di giorno: le tre fasi, la serie 1, il dondolio e il seguire; la terra trova chi sa, serie 2, nessun colpo. Il nastro si rigioca fedele» | Le posizioni di capo e gregario in fase I; visto dalla cabina; riferito; richiamo dopo 60–180 s; nessuna raffica; il nastro passato per i byte e rigiocato: stessi controlli, stessa impronta, stesso verbale |
| «…dondola ma non segue: riferito come risposta falsa, due raffiche davanti al muso, l'ordine e le armi vere; il verbale nel debriefing» | Dentro una missione di pace: l'ordine dei passi coi tempi; niente razzi; il perché del permesso; la pagina VERBALE e il sommario |
| «…la serie 1 ignorata virando via è letta come fuga» | S4, la manovra letta come fuga |
| «…fuori dalla finestra della sortita: …serie 3 col carrello sopra la pista di Köthen, e si atterra» | «La terra non trova chi sa»; la serie 3; il carrello visto; fermo su una pista dei nostri; le prove |
| «…la serie 4 sopra la pista…» | «Campo inadatto», e la serie 1 rifatta verso un altro campo |
| «…le luci a ritmo regolare sono «non posso eseguire»…» | Riferito; la prima raffica almeno 90 s più tardi; la prova delle luci |
| «…il lampeggio irregolare è «emergenza»…» | Il campo più vicino; nessun richiamo; la serie 3 |
| «…di notte a luci accese…» | La serie 1 con le luci; il dondolio letto dalle luci (capito o no, secondo il seme, col perché) |
| «…di notte a luci spente: il caccia col solo contatto radar accende il faro…» | D63; il dondolio non visto; la raffica senza traccianti non vista in cabina e a verbale |
| «…NATO, di giorno: …» | Da dietro e dal basso; le posizioni; sotto e l'altro lato; la serie 1 e le frasi in cuffia; rifiutata, la scorta fino al confine e la serie 2; le prove |
| «…NATO, di notte a luci spente…» | Non stringe; il faro; solo una sagoma; niente fotografia |
| «…NATO: seguire il caccia fino a una base occidentale…» | DESCEND e YOU LAND; fermo su una pista dall'altra parte; «l'aereo è consegnato»; le prove di grado 8 e 9 |
| «…il caso inverso (S9)…» | Di giorno il tipo fra 300 e 500 m e poi le marche; di notte solo il tipo sotto i 300 m |
| «…senza radio sopra casa (S11)…» | Di giorno sì; di notte solo a luci accese |
| «…i caccia del Patto contro un intruso della NATO in pace (D61)…» | Identificazione, serie 1, due raffiche, «fuoco non autorizzato»; nessuno spara |

### E4.11.10 Ciò che mancava (correzione 0.84.2, regola `segnali_0842`)

Spenta per i nastri < 0.84.2 e non scritta sul nastro; vuole `segnali_0841`. Nessun tasto, nessun bit, nessun comando dei
pannelli spostato, nessuna scritta nuova sui pannelli. **Tutti i numeri sono STIMA**, e le soglie dei gesti restano una
necessità del programma: la carta non ne dà.

**Il dondolio** (`GestiPilota::passo` con `severo`, `segnali.hpp`). Tre lati alternati oltre `DONDOLIO_AMPIEZZA_GRADI` = 20°
(due inversioni vere: alla 0.84.1 bastavano due lati oltre 15°, cioè un'inversione); non più di `DONDOLIO_RITMO_S` = 4 s
fra un lato e l'altro e fra l'ultimo e le ali in piano (entro `DONDOLIO_PIANO_GRADI` = 10°); il mezzo fra le inclinazioni
estreme entro `DONDOLIO_CENTRO_GRADI` = 12° dalle ali in piano; la prua, alla fine, entro `DONDOLIO_PRUA_GRADI` = 15° da
dov'era, e mai oltre `DONDOLIO_PRUA_MAX_GRADI` = 30° durante il gesto (un aereo lento, dondolando, la muove: conta dove
finisce). Chi resta inclinato da una parte non ricomincia a contare finché non passa dall'altra.

**Le luci.** Lo stato è una maschera, un bit per gruppo (navigazione, formazione: il Prizrak non ne ha altri), e conta ogni
gruppo che si accende o si spegne. Sette intervalli; `v` la loro mediana; «vicino» è fra `v`/1,8 e `v`·1,8
(`LUCI_BANDA`). Regolare con almeno 6 vicini su 7 (`LUCI_REGOLARI_MIN`); irregolare con al più 4
(`LUCI_IRREGOLARI_MAX`) e il più lungo almeno 2,5 volte il più corto; in mezzo «non chiaro», che non provoca niente. La
pausa che spezza la serie è 6 s. **La misura** (un modello dichiarato d'una mano che intanto vola, non persone: ogni
intervallo è il periodo voluto per un fattore lognormale con σ 0,22, e una volta su otto un inciampo di 0,6–2 s; 400
serie, generatore fisso, in `prove_segnali_0842.cpp`): il ritmo regolare è riconosciuto 350 volte su 400 (con le soglie
della 0.84.1: 40) e preso per «emergenza» 5 volte (prima: 199); l'irregolare fatto alternando un tocco breve e una pausa
lunga, 400 su 400.

**La riga in cabina.** `nome_segnale_cabina`: ogni gesto riconosciuto passa da `annota`, come gli altri avvisi (HUD e
registro). Dice il gesto, non la lettura dell'altro.

**Chi segue senza rispondere.** «NON RISPONDE AI SEGNALI, MI SEGUE»; la decisione della terra viene dopo
(60–180 s) × `senza_risposta` = 2.

**La radio** (`VoloProva::risposta_soccorso`, `ReazioneAerea::radio_sentita`). Il comando è `man_radio`, il tasto 5 delle
manette, che c'era. Condizioni: leva SILENZIO abbassata, radio accesa, ascolto di SOCCORSO inserito, un capo in scorta sul
Prizrak. La frase: MAYDAY se l'ultimo gesto di luci riconosciuto durante questa intercettazione era «emergenza», CAN NOT se
era «non posso», WILCO se il capo ha fatto la serie 1 e il Prizrak gli sta dietro (entro 1500 m e 50° di rotta, o nel
circuito); se nessuna, il tasto fa quello che faceva. Una volta per frase e per intercettazione. È una frase vera
nell'etere, sul canale di soccorso. Il capo della NATO la tratta come il gesto (stessa strada di `gesto_visto`, senza la
vista); quello del Patto non la sente. Se il raggio arriva alle antenne della frequenza d'emergenza (Wasserkuppe e
Feldberg), prova di grado 4 alla NATO (`radio:soccorso`); dal caccia della NATO che l'ha sentita, un'altra di grado 4
(`segnali:radio`). I gradi sono PROPOSTA DI GIOCO. **Il 7700 non c'è**: nel gioco il Prizrak non ha un transponder civile.

**La radio dalla 0.84.3** (regola `radio_0843`; `VoloProva::risposta_soccorso`, `frase_soccorso`, `frase_pronta_hud`,
`radio_leva_soccorso`). La condizione nascosta qui sopra («un capo in scorta sul Prizrak») non c'è più: decide la leva
SOCCORSO, che nella tabella di `Cockpit::elementi()` ha tre posizioni (0 spento, 1 ascolto, 2 ascolto e trasmissione;
iniziale 1) nello stesso rettangolo di prima; `elementi_0830()` resta a due. Un clic su una leva con più di due posizioni
gira fra tutte, `(v + 1) mod 3`; a regola spenta alterna 0 e 1 com'era, e il pannello la disegna a due (`StrumentiVolo::soccorso_due`).
L'ascolto di guardia vale nelle posizioni 1 e 2. Il tasto `man_radio`, con SILENZIO abbassata: leva su 2 e radio accesa,
parla sul canale di soccorso, sempre; altrimenti `radio_tasto` sul canale scelto, sempre. La frase (`frase_soccorso`):
3 MAYDAY se l'ultimo gesto di luci era «emergenza», 2 CAN NOT se era «non posso», 1 WILCO se `prizrak_segue`, e **3 in ogni
altro caso**; mai 0. Una volta per frase: i bit delle frasi dette si azzerano quando `intercettore_accanto` cambia (arriva o
se ne va), non più a ogni passo senza intercettore. Chi la sente e che cosa ne segue non cambiano: `radio_sentita` per il
capo della NATO in scorta, niente per il Patto, `radio:soccorso` di grado 4 se il raggio arriva alle antenne. Da soli
la frase è una riga nel verbale («chiama su 121,5 … senza un intercettore accanto») e, se ricevuta, la stessa prova con un
altro testo; nessuna conseguenza nuova (PROPOSTA DI GIOCO il grado, come prima).

**La cabina dalla 0.84.3** (solo disegno; `volo_hud.cpp`, `impagina_hud`). `annota(riga, breve)` dà all'HUD una o due righe
di sedici lettere al più per i segnali riconosciuti (`righe_segnale_cabina`), per la leva e per la frase detta; il registro
tiene la riga intera. Con la leva su 2 e la radio accesa l'ottava riga della colonna di sinistra, l'ultima della zona
degli avvisi (`zone_hud`, 0.80.1), è la frase pronta (`frase_pronta_hud`), in chiaro; l'avviso le sta sopra e ha quattro
righe invece di cinque. A regola spenta il vetro è quello della 0.84.2. Casi di prova: `prove_radio_0843.cpp` (5: la leva,
il tasto da soli, la cabina, la frase pronta, il nastro coi clic sulla leva a due posizioni) e tre in
`prove_segnali_volo.cpp` (MAYDAY con la NATO e il tasto due volte; la leva su ascolto col caccia accanto; WILCO con la
NATO dentro una missione, fino alla pagina VERBALE).

**La serie 1 fatta dal Prizrak** (`serie1_del_prizrak`, `serie1_risposte`; dossier 37 §6). Un dondolio riconosciuto, in
volo, col Prizrak fra 30 e 700 m davanti a un altro aereo, entro 400 m di lato e 200 di quota, con la rotta entro 45°: è
una serie 1 fatta a quello (non a chi lo sta intercettando). Lo vede e lo capisce secondo `leggi_gesto`, dal suo posto. Un
civile segue con probabilità 0,7 (prende la rotta del Prizrak per 150 s, `CalendarioAereo::devia`, e fa rapporto) o
chiama su 121,5; un militare della NATO riferisce; un aereo del Patto chiede a terra e dopo 30–90 s si sente dire di
continuare. Reazione dopo 5–15 s. Prove: grado 5 di giorno e 3 di notte alla parte dell'intercettato, 2 ai nostri
(PROPOSTA DI GIOCO). Una volta al minuto per aereo, e chi ha risposto non risponde di nuovo.

**Di notte col solo radar** (`caccia.cpp`). Il contatto veniva già dalla fisica del radar e dalla firma: misurato a 3000 m
con la firma vera, Sapfir-23 35 km da dietro e 18 di fronte, APG-63 80 e 45 (con la firma ×1000 delle prove, oltre 110).
Nuovo: portata del faro = min(900 m, `faro_visibilita` = 0,15 × visibilità); coda = min(500 m, 0,7 × portata), e sotto
`coda_minima_m` = 150 non si tenta; il bersaglio va tenuto nel fascio `faro_trova_s` = 3 s; il tentativo dura al più
`radar_coda_s` = 120 s e finisce anche se il radar resta senza traccia per `radar_perso_s` = 8 s; si riprova dopo
`radar_riprova_s` = 90 s, tre volte al più.

**La velocità minima** (`ippodromo`). Sotto `v_minima_ms` = 90 m/s dell'intercettato (con isteresi fino a 100) capo e
gregario non stanno più in formazione per cinematica: volano un circuito a quattro tratti (passaggio a 150 m di lato, a
30 m/s più dell'altro e mai sotto la minima; virata in fuori di 180° a 45°; ritorno; virata in dentro), un chilometro
avanti e uno indietro. «Sul posto», per la sequenza, è «gli sta passando accanto, dal traverso a 600 m davanti»; la serie
1 si fa al passaggio; la guida è lo stesso circuito lungo la rotta verso il campo, e seguire è prendere quella rotta
entro 50°.

**Correzioni.** Il codice accettato (`auth_lampo`) richiama subito i caccia: prima il richiamo non partiva, e dalla
0.84.1 il capo che lo vedeva teneva viva la pratica. Gli elicotteri del Patto riferiscono sul canale della guida e non su
121,5. Il fatto «in vista» porta se il caccia è visibile dalla cabina, e solo allora si annota «UN CACCIA CI HA VISTO».
Köthen: `militari.toml` ha `lat_0842`, `lon_0842` e `pista_0842`; `CalendarioAereo::correggi_basi` li applica con la
regola accesa, e i nastri di prima tengono 100° e la posizione vecchia.

**Limiti noti.** Il caso «aereo del Patto» della serie 1 non è provato nel volo (alle ore provate nessun militare del
Patto del calendario vola a una quota e a una velocità buone). Il 7700 non c'è. La nota 1 della tavola (a destra) non
c'è. I circuiti a ippodromo sono provati col Prizrak lento, non con un intruso lento né per la NATO. Gli elicotteri
restano fuori dai segnali.

**Casi di prova.** `prove_segnali_0842.cpp` (4, senza il volo); in `prove_segnali_volo.cpp` 14 casi nuovi dentro il volo
vero («segnali 0.84.2 nel volo, …»: il dondolio col pilota automatico; chi segue senza rispondere; «non posso» e CAN NOT
col Patto, col debriefing; serie 5 e 6 con la NATO; il ripensamento; il codice col caccia accanto; WILCO con la NATO; serie
4 con la NATO; serie 3 e 4 di notte; la notte con poca visibilità; il tentativo che fallisce; il Prizrak lento;
esercitazione e crisi; il circuito volato fino a terra); `prove_segnali_inverso_0842.cpp` (2: la serie 1 a un civile, a un
militare della NATO, di notte); `prove_segnali_radar_0842.cpp` (1: la misura); `prove_patto_colonne_0842.cpp` (1: la crisi
sopra le colonne dentro il volo, rimasta dal nodo 84).

**Fonti.** Dossier 37: §2.2 (la tavola com'era nel 1986), §2.4 (le tre fasi), §2.5 (le frasi), §3.1 e §3.2 (la pratica della
NATO), §4.1 (la legge della RDT del 1982), §4.2 e §4.3 (i casi e le otto cause), §4.4 (la sequenza del Patto), §5 (il
dondolio fra amici), §6 (il caso inverso), §7 (il Prizrak intercettato), §8 (S1–S11), §9 (ciò che i dati non sostengono).

## E4.12 La qualità dell'avversario: le forbici che si spostano (nodo 92, regola `qualita_092`)

*Nodo 92, versione 0.92.0. Regola `qualita_092` (A1, §A1.3.8): accesa di serie, spenta per i nastri di prima della 0.92.0, non scritta sul nastro. Il modello (la trasformazione della posizione u, il file `data/scenari/qualita.toml`, i livelli, il coefficiente, il nastro) è nel capitolo E5, §E5.3.17; qui c'è l'inventario, difesa per difesa: che cosa si sposta e che cosa no, con file, valori e natura. Codice: `app/qualita.hpp`, `app/volo_qualita.cpp` e i punti qui sotto. Le parti delle forbici sono **PROPOSTA DI GIOCO**; le forbici sono quelle che c'erano, con le loro etichette, e non cambiano. Volume 1: capitolo 10, §10.14; capitolo 12, §12.1.11.*

**La regola dei limiti reali.** La qualità sceglie **in che parte** d'una forbice già dichiarata (minimo–massimo) cade il valore: `valore = min + (max − min) · u'`, con `u' = da + (a − da) · u` (E5, §E5.3.17). Non allarga una forbice, e non ne inventa una dove il motore ha un valore solo. Non tocca portate, firme, linea di vista, cinematica e guida delle armi, numero e posto dei reparti, regole d'ingaggio. Di linea u resta quella, e il motore è quello di prima bit per bit. Ogni forbice prende la stessa estrazione di prima (stessa chiave, stesso contatore): cambia solo dove cade.

**Due parti, due livelli.** I punti della NATO prendono la qualità della NATO (`VoloProva::qualita_nato`, quella del giocatore); quelli del Patto la qualità del Patto (`qualita_patto`, quella del foglio). I centri e i controllori prendono quella della loro parte (`centri_[i]->est`). Due forbici: `ritardi` (tutti i tempi qui sotto) e `attenzione` (solo il carico sentito dal controllore civile).

### E4.12.1 Che cosa si sposta: la NATO (qualità del giocatore)

| # | Che cosa | Dove nel codice | Forbice di oggi | Fonte o etichetta | Sezione |
|---|---|---|---|---|---|
| 1 | Schema NATO: gli altri siti a WEAPONS TIGHT dopo un attacco | `SchemaNato::tra` (`nato.cpp`); `[schema] altri_tight_pace_s`, `altri_tight_allerta_s` di `nato_fulda.toml` | pace 180–600 s; allerta 60–180 s | PROPOSTA DI GIOCO (dossier 30 §8.2) | §E4.9.1 |
| | TIGHT → FREE in allerta | `allentamento_s` | 120–600 s | PROPOSTA DI GIOCO | §E4.9.1 |
| | Allarme alle squadre del corto raggio (ADCN → EWBN) | `allarme_shorad_allerta_s`, `allarme_shorad_guerra_s` | allerta 60–120 s; guerra 30–90 s | PROPOSTA DI GIOCO (30 §7) | §E4.9.1 |
| | Il SOC autorizza il caccia che ha identificato, in allerta | `autorizza_caccia_allerta_s` | 30–60 s | STIMA | §E4.9.1 |
| 2 | Reazione dei pezzi NATO, da quando tengono il bersaglio al primo colpo | `ArmiNato::passo_pezzo` (`nato.cpp`); `reazione_s` di ogni `[[sistema]]` di `nato_fulda.toml` | Nike 34–38 s [M]; Patriot 15–25 STIMA; Roland 8–10 [M]; Chaparral 10–15 STIMA; Gepard 6–10 STIMA; Vulcan 5–8 STIMA; Stinger 5–8 (avvio 3–6 s [A] più 1,7 s [A]: in parte macchina); Redeye 6–10 STIMA; Rh 202 da 20 mm 5–8, M2 3–6, M242 4–8, MG3 e armi individuali 3–6, STIMA | come nel file, sistema per sistema | §E4.9.2 |
| 3 | Ordine di decollo della coppia d'allarme NATO, dall'apertura della pratica | `ReazioneAerea::guarda` (`caccia.cpp`), `ORDINE_NATO_S`, `ORDINE_NATO_PIU_S` | 60–120 s; poi × 0,5 a tensione ≥ 2, come prima | STIMA (dossier 23 §3.10) | §E4.3.7 |
| 4 | Confronto col piano del centro militare (traccia → «sconosciuta») | `QuadroRadar::aggiorna` (`quadro_radar.cpp`), `CORRELA_MIN_S`, `CORRELA_PIU_S` | 60–180 s | STIMA (dossier 23 §3.10) | §E4.3.4 |
| 5 | Controllori civili dell'ovest: l'attenzione, la probabilità al minuto di far caso a un'eco senza risposta | `Controllore::passo` (`controllore.cpp`), forbice `attenzione` | fra 0,5 (settore scarico, 3 tracce entro 100 km) e 0,1 (carico, 12 tracce): la qualità sposta il carico sentito dentro quella forbice; il salto a 1,2 al minuto per un jet sulle rotte resta | STIMA (dossier 23 §6.7) | §E4.3.5 |
| | La chiamata ai militari | `Controllore::passo` e `rapporto`, `CHIAMA_MIN_S`, `CHIAMA_PIU_S` | 120–600 s | STIMA nel codice e nel foglio dei fatti; la tabella del §E4.3.5 la segna [B] (dossier 23 §6.7, «2–10 min») | §E4.3.5 |
| 6 | La chiamata del militare su 121,5, dopo l'avviso | `VoloProva::appello_previsto` (`volo_radio.cpp`), `APPELLO_MIN_S`, `APPELLO_PIU_S` | 180–480 s; la probabilità `P_APPELLO` (60%) resta | STIMA (dossier 23 §8.3) | §E4.3.17 |

Il controllore civile prende la parte intera (`QualitaParte`): `attenzione` per il carico, `ritardi` per la chiamata. Con l'attenzione, «esperto» vuol dire sentire il settore più scarico di quel che è, e quindi far caso più spesso: la forbice resta 0,5–0,1.

### E4.12.2 Che cosa si sposta: il Patto (qualità del foglio)

| # | Che cosa | Dove nel codice | Forbice di oggi | Fonte o etichetta | Sezione |
|---|---|---|---|---|---|
| 7 | La catena: la RDT chiede a Wünsdorf; Wünsdorf risponde; l'ordine della divisione in crisi | `CatenaPatto::tra` (`patto.cpp`); `[catena]` di `patto_fulda.toml` | `rdt_chiede_dopo_s` 20–60 s; `wunsdorf_risponde_pace_s` 120–300 s; `wunsdorf_risponde_crisi_s` 60–150 s; `ordine_divisione_s` 60–180 s | STIMA (32 §5.3) | §E4.10.1 |
| | Il fattore d'esercitazione | `fattore_esercitazione` | × 3, **sopra** la forbice spostata, come prima | [M] il fatto (Rust, 1987), STIMA il numero | §E4.10.1 |
| 8 | Reazione dei pezzi del Patto, anche contro gli aerei NATO che sconfinano | `ArmiNato::passo_pezzo` della `DifesaPatto` e di quella contro la NATO; `reazione_s` di `patto_fulda.toml` | S-75 40–60 s STIMA; Buk 20–24 [B]; Kub 22–28 [M]; Osa 24–28 [M]; Krug 30–45 STIMA; Strela-10 6–10 STIMA; Shilka sovietica 6–9 STIMA e della NVA 6–9; ZU-23 5–8 STIMA; Strela-2M 6–10 [M]; Strela-3 6–10 STIMA; Igla-1 5–8 STIMA | come nel file, sistema per sistema | §E4.10.4 |
| 9 | Caccia del Patto: l'ordine di decollo | `ReazioneAerea::guarda`, `ORDINE_PATTO_S`, `ORDINE_PATTO_PIU_S` | 60–180 s (× 0,5 a tensione ≥ 2) | STIMA (dossier 23 §3.15) | §E4.3.7 |
| | Il permesso a terra dopo «sono vicino, non risponde» | `ReazioneAerea::passo`, `scorta_0841` (`caccia.cpp`, `caccia_segnali.cpp`), `PERMESSO_S`, `PERMESSO_PIU_S` | 60–180 s | STIMA (dossier 23 §4.5) | §E4.3.7, §E4.10.6 |
| | Gli avvisi (razzi, raffica), l'uno dopo l'altro | `AVVISO_S`, `AVVISO_PIU_S` | 30–60 s | STIMA (§4.5) | §E4.3.7, §E4.11 |
| | La decisione a terra dopo «mi segue» | `scorta_0841` | 60–180 s, × 2 (`senza_risposta`) se non ha risposto, come prima | STIMA | §E4.11.10 |
| 10 | Centri e controllori dell'est | come 4 e 5, coi centri dell'est | come 4 e 5 | come 4 e 5 | §E4.3.4, §E4.3.5 |
| 11 | La risposta a terra quando il Prizrak fa la serie 1 a un caccia del Patto | `VoloProva::serie1_del_prizrak` (`volo_segnali.cpp`), `S1_PATTO_TERRA_S`, `S1_PATTO_TERRA_PIU_S` | 30–90 s | STIMA | §E4.11.10 |

Oggi ogni foglio del gioco è di linea per il Patto: i punti 7–11 (e 12–14 qui sotto) si muovono solo con `[conflitto] qualita_patto` scritto a mano (E5, §E5.3.17).

### E4.12.2bis Le tre forbici con fonte del Patto (nodo 99, regola `forbici_099`)

*Nodo 99, versione 0.99.0. Regola `forbici_099` (A1, §A1.3.8): accesa di serie, spenta per i nastri di prima della 0.99.0, non scritta sul nastro; ha bisogno di `qualita_092`. Istruzioni `docs/07` §6 «Nodo 99»; `docs/09` D78; ricerca: dossier 38 (§1 punto 2, §2.3, §4.3); decisioni dell'utente del 04–05/12/2026. Codice: `app/qualita.{hpp,cpp}` (`FuocoVistaQualita`, i campi nuovi di `QualitaParte` e `DatiQualita`), `app/volo_qualita.cpp`, `patto.{hpp,cpp}`, `volo_guerra.cpp`, `caccia.{hpp,cpp}`. Dati: `data/scenari/qualita.toml`, sezioni `[fuoco_vista]`, `[risponditore_guasto]`, `[gci_patto]`.*

Tre valori che fino alla 0.98 erano **uno solo** hanno ora una forbice **con fonte** e un **punto per livello**, solo per il Patto. Nessuna estrazione nuova: per il fuoco a vista e per il risponditore cambia la **soglia** confrontata col numero già estratto; per la guida da terra cambia una cadenza. «Di linea» è il valore di oggi bit per bit: la soglia di linea è `p` così com'è (`FuocoVistaQualita::soglia` non calcola nemmeno `p · 1`), il risponditore è quello di `avversario_098.toml`, la cadenza è `GCI_PATTO_S` (un `static_assert` la lega al 30 del file). A regola spenta, e per la NATO, `VoloProva::parte_qualita` rimette i valori di oggi. La scelta dei punti è **PROPOSTA DI GIOCO**; le forbici hanno la fonte e il grado del dossier 38. Il file non si carica se un punto esce dalla sua forbice o se «di linea» non è il valore di oggi.

| # | Che cosa | Dove nel codice | Valore di oggi (di linea) | Forbice con fonte | Punti: in addestramento / di linea / esperto / scelto | Sezione |
|---|---|---|---|---|---|---|
| 12 | Il fuoco a vista delle armi del Patto (7 armi di `patto_fulda.toml`), su chi non risponde | `CatenaPatto::permesso` (`patto.cpp`), `FuocoVistaQualita::soglia`; nelle due difese (`patto_`, `patto_nato_`) | `p_fuoco_giorno`, `p_fuoco_notte` per arma (0,05–0,5), in crisi ÷ 5 | **[p × 0,7 ; p × 1,4]**, al più 0,9: il rapporto 2 fra i capi, ARI RN 91-06, RN 90-12, TR 822 (allievi circa doppio degli esperti) **[M]**; fuoco sugli amici 0,04–0,44 **[A]** (Stati Uniti 1987–89) | p × 1,4 (non oltre 0,9, e mai sotto p) / p / p × 0,85 / p × 0,7. Strela-2M di giorno: 0,7 / 0,5 / 0,425 / 0,35 | §E4.10.4 |
| 13 | Il risponditore guasto d'un aereo delle ondate del Patto (E6) | `VoloProva::rientro_fuori_corridoio_098` (`volo_guerra.cpp`), `p_risponditore_guasto_099` | 0,05 (STIMA, `avversario_098.toml`) | **[0,05 ; 0,12]**, solo verso l'alto: transponder civili americani muti o a tratti il 12 % (DOT/FAA/CT-97/7, 1997), per analogia **[B]**; Rust 1987 (dossier 13 §8.4) **[B]** | 0,12 / 0,05 / 0,05 / 0,05 | §E4.17 |
| 14 | La cadenza della guida da terra del Patto | `ReazioneAerea::gci`, `gci_patto_s` (`caccia.cpp`) | `GCI_PATTO_S` = 30 s | **10–60 s**, dossier 23 §5.8 `[ACIG-KAL]` **[B]** | 60 / 30 / 20 / 10 s | §E4.3.7 |

**Il fuoco a vista** (12). Ciò che decide **se** un pezzo a vista può sparare resta sopra la soglia e non cambia: la risposta Parol' giusta, il piano della sortita, il riconosciuto, la pace (§E4.10.2). La qualità dice solo **quanto volentieri sbaglia** davanti a chi non risponde. La soglia alzata ha il tetto 0,9 (dossier 38 §2.3) ma non abbassa una `p` che sta già sopra (le armi di prova con p = 1); oggi nessuna arma dei dati supera 0,9 / 1,4 = 0,64. Con lo stesso numero estratto le decisioni sono **annidate**: chi apre il fuoco a un livello lo apre anche a ogni livello meno addestrato. Vale per i due motori del Patto: quello che guarda il Prizrak e quello che guarda gli intrusi e i nostri che rientrano fuori dal corridoio (il fuoco amico al rientro). Portate, vista, armi, regole: uguali.

**Il risponditore** (13). È la qualità degli equipaggi del Patto, quindi quella del foglio. La stessa estrazione di sempre (seme, coda del volo): cambia la soglia. Sotto 0,05 nessuna fonte: esperto e scelto restano 0,05.

**La guida da terra** (14). `ReazioneAerea::gci` dà solo **frasi alla radio** («ROTTA… QUOTA… DISTANZA…», canale GCI_PATTO): la guida del caccia (`Fase::vettore`) è sulla traccia del quadro a ogni passo, e non legge `t_gci`. Quindi la cadenza cambia quanto parla il posto di guida, non dove va il caccia: verificato bit per bit (§E4.12.4). La radio sta fuori dall'impronta (`radio.hpp`).

**Restano fissi** (dossier 38 §1, §2.3, §3.4, §4.3; decisioni dell'utente): `IDENTIFICA_S` 15 s (la fonte 5–10 s **[B]** lo lascia fuori dalla forbice, e portarlo dentro cambierebbe «di linea»: decisione del 05/12/2026); `GCI_NATO_S` 20 s (il 10–30 s del dossier 23 §5.8 è STIMA); la distanza di vista dei piloti (5,5–8,7 km con fonte, ma è una portata); le emissioni (nessun numero con fonte); le porte del nodo 95 (`errore_095.toml`, senza fonte). La conseguenza di `docs/10` §4.4 («poco addestrato, più pericoloso per i civili») **non si fa**: un Patto in addestramento è più pericoloso per il Prizrak e per i nostri, non per i civili.

### E4.12.3 Che cosa non si sposta, e perché

| Che cosa | Valore | Dove | Perché resta |
|---|---|---|---|
| L'eco sbagliata dell'illuminatore HPI | `p_eco_sbagliata` = 0,35 | `nato_fulda.toml` (§E4.9.2) | STIMA, un valore solo |
| Tracce fuse o scambiate sul quadro | 0,1 e 0,02 al secondo (`P_FONDE`, `P_SCAMBIA`) | `quadro_radar.cpp` (§E4.3.4) | STIMA, «nessun dato»: valori soli |
| Visto e letto dei segnali d'intercettazione | 0,5 al bordo (`P_BORDO`), 0,75 di notte (`P_LETTO_NOTTE`) | `segnali.hpp` (§E4.11.2) | STIMA, valori soli |
| Il controllore che avvisa e chiama | 0,35; 0,3 in sala e 0,1 fuori | `controllore.cpp` (§E4.3.5) | valori soli |
| Il fuoco a vista delle armi del Patto | una probabilità per arma, di giorno e di notte; in crisi ÷ 5 | `patto_fulda.toml` (dossier 32 §8.5; §E4.10.4) | *fino alla 0.98*: valori soli. **Dalla 0.99.0 si sposta** con la qualità del Patto (§E4.12.2bis, punto 12) |
| Il tempo d'identificazione dei piloti, la guida da terra della NATO | `IDENTIFICA_S` 15 s; `GCI_NATO_S` 20 s | `caccia.cpp`, `caccia_segnali.cpp` | 15 s sta fuori dalla forbice 5–10 s [B] (decisione dell'utente del 05/12/2026: resta); il 10–30 s della NATO è STIMA. La guida del Patto si sposta dalla 0.99.0 (punto 14) |
| La disciplina delle emissioni: il radar che tace davanti a un'antiradar | dopo 4 s, per 90 s, entro 40 km | `nato_fulda.toml`, `[schema]` (§E4.9.2) | STIMA, valori soli; le esche non esistono nel motore |
| I piloti dei caccia | i numeri dei segnali, della scorta, della vista | `caccia.cpp`, `caccia_segnali.cpp` (§E4.3.7, §E4.11) | nessuno ha una forbice |
| La catena dell'I-HAWK della missione | `[catena_ihawk]`, `[centro]`, `[allerta_esm]` | `slice_fulda.toml` (§E4.3.10) | valori soli: la batteria di «Porta aperta» lavora uguale a ogni livello |
| L'occhio di chi sta ai pezzi | la soglia esponenziale del modello di Andrews | `[occhi]` (§E4.3.12, §E4.9.2) | non è una forbice dichiarata |
| Portate, firme, linea di vista, cinematica e guida dei missili e dei proietti, l'errore di mira dei cannoni (è la soluzione di tiro), le contromisure, gli esiti dei colpi, i danni | — | C1–C5, D1–D4, E1 | fisica e armi: mai |
| Numero e posto dei reparti, batterie pronte, regole d'ingaggio | — | gli scenari, il gradino (E5, §E5.3.10) | sono il gradino e lo scenario |
| Gli eventi di teatro, il calendario civile e militare | — | E5, §E5.3.13; §E4.3.1–§E4.3.2 | non sono difesa |

Quindi la riga «errori» del progetto (`docs/10` §3.7) fino alla 0.98 non spostava niente. **Dalla 0.99.0** sposta i due errori che hanno una forbice con fonte (il fuoco a vista del Patto e il risponditore guasto delle ondate), e per i piloti la sola guida da terra del Patto (§E4.12.2bis); gli altri restano fissi perché la ricerca (dossier 38) non ha trovato una fonte. Le emissioni restano tutte fisse.

### E4.12.4 Che cosa si misura

Ai quattro livelli, stesso seme e stesso volo («Porta aperta» col pilota di prova, 240 s): il Prizrak nella stessa posizione bit per bit a ogni passo; ogni pezzo NATO con la stessa fase e lo stesso istante in cui comincia a tenerlo (nessun pezzo di `ArmiNato` spara in quei 240 s); la reazione del primo pezzo che lo tiene 5,90 / 5,70 / 4,35 / 3,90 s (in addestramento / di linea / esperto / scelto); l'allarme alle squadre, l'ordine della coppia NATO e i 43 confronti col piano del centro militare nell'ordine atteso. Un missile lanciato dallo stesso punto vola uguale bit per bit a ogni livello. MISURATO; le prove in E5, §E5.7 (`prove_qualita_092.cpp`).

*Dalla 0.99.0* (§E4.12.2bis, `prove_forbici_099.cpp`): sopra la colonna della 79ª in guerra, sei passaggi, stesso seme, il Prizrak identico bit per bit e 10 decisioni a vista agli stessi istanti a ogni livello del Patto, col fuoco 6 / 4 / 4 / 4 (annidate); la catena da sola, 400 incontri, Strela-2M di giorno in guerra 290 / 206 / 170 / 132; la guida da terra in 15 minuti 9 / 17 / 25 / 47 vettori coi caccia nelle stesse posizioni. MISURATO.

**Che cosa non fa.** Gli errori, le emissioni e i piloti restano fuori (sopra), salvo i tre valori del Patto con fonte dalla 0.99.0. La qualità del Patto non ha ancora un foglio del gioco che la cambi. Non cambia durante il volo.

## E4.13 Lo stato delle armi per luogo, e le Alarmrotten in pace (nodo 93, regola `zona_093`)

*Nodo 93, versione 0.93.0. Regola `zona_093` (A1, §A1.3.8): accesa di serie, spenta per i nastri di prima della 0.93.0, non scritta sul nastro. Il modello della zona, i fogli, il cielo civile per gradino, l'interfaccia e il nastro sono nel capitolo E5, §E5.3.18; qui ci sono le difese: come lo schema NATO, la catena del Patto e l'I-HAWK leggono la zona, e i caccia d'allarme in pace. Progetto: `docs/10` §3.3 e §3.5. La zona e il comportamento dentro e fuori sono **PROPOSTA DI GIOCO**, finzione dichiarata: lo schema dentro è la colonna «guerra» del dossier 30 §8.2, fuori la colonna «allerta», ed è lo schema del nodo 82, a sua volta PROPOSTA DI GIOCO. Le Alarmrotten in pace sono un fatto: dossier 30 §1.2 n. 1 [A]; 23 §3.8 e §4.6. Volume 1: capitolo 10, §10.15; capitolo 12, §12.1.12.*

### E4.13.1 Il livello del luogo

Fino alla 0.92 il livello d'un volo era uno, per tutto il volo e per tutto il teatro (`VoloProva::livello_nato`, §E4.9.1): in guerra limitata «allerta» dappertutto. Dalla 0.93.0, in guerra limitata con la zona attiva (`VoloProva::zona_attiva`: regole `zona_093` e `conflitto_085`, la zona del foglio con almeno tre vertici, il teatro non in guerra aperta), c'è anche il **livello del luogo** (`livello_nato_qui(x, y)`): «guerra» dentro il poligono, «allerta» fuori. Il punto è quello del **bersaglio**, non del reparto: la zona è uno spazio aereo, come la MEZ del dossier 30. In ogni altro caso il livello del luogo è quello del volo.

| Difesa | Come legge la zona | Dentro | Fuori |
|---|---|---|---|
| **Schema NATO** (`SchemaNato`, §E4.9.1) | `zona(poligono)` alla nascita delle armi (`crea_nato`); `con_zona()` vero solo col livello allerta e almeno tre vertici; `puo_sparare(c, t, x, y, a_vista, id_caccia, &bersaglio)` | SAM e corto raggio `free`, «guerra nella zona delle operazioni: WEAPONS FREE, non è identificato come amico»; caccia `free`, «guerra nella zona delle operazioni: non risponde al Mode 4» | la stessa domanda senza la zona (le regole dell'allerta), col perché preceduto da «fuori dalla zona, allerta: » |
| Autodifesa e armi di reparto | prima della zona, come prima | il reparto attaccato risponde; le armi di reparto solo se attaccate | idem |
| **I-HAWK della batteria** (`DifesaAerea`, §E4.3.10, §E4.3.14) | `libera(batteria, bx, by)` e `perche_libera(batteria, bx, by)`, che chiedono lo schema col punto del bersaglio | libera come in guerra | come in allerta: TIGHT, e libera dopo un attacco coi ritardi dello schema |
| **Catena del Patto** (`CatenaPatto`, §E4.10.1) | `protezione_patto`: `Protezione::livello = livello_nato_qui(...)`; `Protezione::zona` 1 dentro, 2 fuori, 0 senza zona | livello «guerra»: fuoco sugli ignoti fuori dal piano dopo l'interrogazione; armi a vista con la probabilità piena (32 §8.5) | livello «allerta», cioè crisi: ordine della divisione per i SAM sovietici (1–3 minuti), di Wünsdorf per la RDT; armi a vista con la probabilità ÷ 5 |
| Patto, dentro il piano della sortita | `Protezione::protetto`, invariato | nessuno spara | nessuno spara |
| Patto contro un intruso NATO oltre il confine (§E4.10.7) | il livello del luogo dove sta l'intruso | guerra | crisi |

I perché del Patto: «guerra nella zona delle operazioni» e «crisi fuori dalla zona delle operazioni» al posto di «guerra» e «crisi» (`nome_guerra`, `nome_crisi` di `patto.cpp`), in tutte le righe che li portano: «… , fuoco sugli ignoti fuori dai corridoi: …», «… , ordine della divisione: …», «… , ordine di Wünsdorf: …», «… , fuoco a vista senza ordine: …», «… , ordine del posto di guida: …», e i fatti della catena («crisi fuori dalla zona delle operazioni: la divisione ordina il fuoco sulla traccia ignota (…)»).

**Che cosa non legge la zona.** La prontezza e gli schieramenti si fissano al decollo (U8): in guerra limitata il livello del volo è allerta, e il corto raggio è in posizione dappertutto (§E4.9.2). I ritardi dell'allarme alle squadre del corto raggio (`SchemaNato::tra`, `allarme_shorad_allerta_s`, 60–120 s) restano quelli dell'allerta anche dentro: scelta dichiarata. La catena dei caccia d'allarme (§E4.3.7: la pratica, l'ordine, il decollo, la guida) non cambia con la zona: cambia solo il loro permesso di sparare. **Le retrovie in TIGHT** della guerra convenzionale (il corto raggio libero davanti e stretto dietro, il debito dei nodi 82 e 84 di §E4.9.7) **non sono fatte**: in guerra convenzionale la zona è tutto il teatro, e lo schema è quello della 0.92.

**Ingresso e uscita.** `passo_nato` guarda a ogni passo se il Prizrak è nel poligono dello schema; a ogni cambio (non al primo passo) scrive nel registro e fra i fatti NATO l'ingresso o l'uscita (E5, §E5.3.18). Il permesso cambia nello stesso passo per tutti: per la NATO perché ogni `puo_sparare` riceve il punto del bersaglio, per il Patto perché `protezione_patto` si rifà a ogni passo.

**L'identità.** In guerra fredda, in crisi, in guerra convenzionale, e in guerra limitata senza zona o a regola spenta, `con_zona()` è falso, `Protezione::zona` è 0 e `livello_nato_qui` è `livello_nato()`: le armi delle due parti sono quelle della 0.92 bit per bit. L'impronta del pilota di prova su «Porta aperta» resta **B11DD66B7D36DB3C** (28 776 passi, parziale, voto 3, 479,6 s); «Porta aperta» e «Cintura nord» in guerra convenzionale sono identiche a regola accesa e spenta (E5, §E5.7).

### E4.13.2 Le Alarmrotten in pace

**Il fatto.** Fino al 3 ottobre 1990 la polizia dell'aria sopra la Germania Federale, in pace, era delle tre potenze (Trattato di Parigi del 1954): americani e britannici nel teatro. Le Alarmrotten della Luftwaffe soccorrevano un aereo in difficoltà o pedinavano un sospetto solo in spazio aereo internazionale (dossier 30 §1.2 n. 1, [A]; 23 §3.8, §4.6). Il §E4.9.7 lo segnava fra i limiti dalla 0.82.

**Nel codice.** `militari.toml`: per i siti d'allarme NEUBURG e WITTMUND la chiave `in_pace_solo_spazio_internazionale = true`, col commento che cita le fonti ([AIRCOM-DE]); `SitoAllarme::solo_internazionale_in_pace`, falso di serie. Il volo, quando crea la reazione dei caccia (all'inizio del volo), chiama `ReazioneAerea::pace_tre_potenze(zona_093 && livello_nato() == pace)`: lo schema è in pace in guerra fredda con la tensione del teatro sotto 1 (`tensione_allerta`). Allora, nella scelta del sito più pronto per una pratica (`ReazioneAerea`, §E4.3.7: il tempo di prontezza più il volo fino alla traccia), i siti con la chiave si saltano per una traccia non del Patto che sta a ovest del confine (`!a_est`). Nel teatro di spazio aereo internazionale non ce n'è: in pace quei due siti **non decollano mai per una traccia**. Decolla il sito alleato più pronto: per una traccia in Baviera Bitburg invece di Neuburg, in Frisia Soesterberg invece di Wittmund. `luftwaffe_tenuta_a_terra()` conta le volte in cui uno dei due sarebbe stato il più pronto (serve alle prove). Dall'allerta in su (Fase Bravo: decide il comando alleato, 23 §3.9) può essere chiunque, come prima.

**Prima.** Fino alla 0.92 NEUBURG e WITTMUND decollavano anche in pace, se erano i più pronti; i nastri di prima della 0.93.0 si rivedono così (regola spenta).

### E4.13.3 Che cosa si misura

`prove_zona_093.cpp` (E5, §E5.7): lo schema con la zona (dentro le regole di guerra, fuori quelle dell'allerta, l'autodifesa prima; senza zona come prima); un volo che entra ed esce, col permesso che cambia e il perché giusto; lo stesso volo senza zona, a regola spenta e in guerra convenzionale, uguale bit per bit; NEUBURG e WITTMUND che in pace non decollano per una traccia sopra la RFT e dall'allerta in su sì. «Zona stretta» volata dal pilota di prova: ingresso alle 20:25:03, uscita alle 20:31:37, nessuno ha sparato. MISURATO.

**Che cosa non fa.** La prontezza per luogo; le retrovie in TIGHT; le attività per gradino del `docs/10` §3.5 (pattuglie sulla zona di giorno e di notte, ricognizione armata e colpi mirati dentro la zona, colonne verso la zona); i caccia NATO in pattuglia. Le Alarmrotten in spazio aereo internazionale non si vedono mai: il teatro non ne ha.

## E4.14 I segni del civile per il Patto, e i voli anonimi (nodo 94, regola `civili_094`)

*Nodo 94, versione 0.94.0. Regola `civili_094` (A1, §A1.3.8): accesa di serie, spenta per i nastri di prima della 0.94.0, non scritta sul nastro. Progetto: `docs/10` §4.1 (T3), §4.2 (U12) e §4.5. Fonti: dossier 36 §3.3 [M] e §3.4 [A]; dossier 23 §6.7. Codice: `app/quadro_radar.{hpp,cpp}` (`QuadroRadar::segni_patto`, `dubbi`), `app/civili.{hpp,cpp}` (`NomiVoli`, `DatiSegniCivili`), `app/volo_prova.{hpp,cpp}` (`mostra`, il caricamento dei due file, i centri in `quadri_passo`). Dati: `data/traffico_aereo/nomi_inventati.toml`; `data/traffico_aereo/segni_civili.toml`, `[patto]`. Il rapporto dell'equipaggio, il traffico previsto nel briefing e le battute nascoste nel debriefing sono nel capitolo E5, §E5.3.19; il radar meteo dei civili sull'SPO-15 nel capitolo C5, §C5.3.10. Volume 1: capitolo 10, §10.16.*

### E4.14.1 I segni del civile per l'est

**Il fatto** (dossier 36 §3.3, [M]). Un aereo occidentale non porta il risponditore del sistema d'identificazione militare sovietico: per un radar militare dell'est non risponde mai. Un volo nel corridoio e un intruso sono due echi senza risposta. A distinguerli è il posto: dentro il corridoio, alla quota giusta, all'ora dell'orario.

**Che cosa c'era già** (dal nodo 50, §E4.3.4). Un centro con `est = true` confronta una traccia solo coi piani `noto_est` (i voli per e dalla RDT e quelli dei corridoi), e una traccia senza codice è correlata a un piano noto se gli sta entro `MUTO_M`, 15 000 m (STIMA, dalla 0.49). Il punto del piano è quello di adesso, quindi l'ora conta già. Il progetto (`docs/10` §4.5) dava posto e ora per mancanti: c'erano.

**Dalla 0.94.0** (`QuadroRadar::segni_patto(si, quota_m, un_piano_un_eco)`, chiamata in `quadri_passo` per i centri dell'est, COTTBUS e ZGS FUERSTENWALDE). Dopo la prova del posto, per le sole tracce senza codice:

1. **La quota.** Se la traccia ha una quota (`ha_quota`) e il piano anche (`ha_z`), e le due differiscono di più di `quota_m`, il piano non spiega la traccia.
2. **Un piano, un'eco.** Se un'altra traccia senza codice del quadro è già correlata a quel nominativo, il piano non spiega questa: resta in corso, poi sconosciuta. Eccezione: se le due tracce hanno una quota, ed entro `quota_m` l'una dall'altra, sono lo stesso aereo visto due volte (una traccia doppia che la fusione dei radar non ha unito), e il piano vale per tutte e due.
3. Ogni volta che una delle due prove toglie il piano, `dubbi()` cresce di uno.

Chi tiene il nome lo decide l'ordine del confronto: la prima eco che il quadro mette sotto quel nome. Dare il piano all'eco più vicina fra quelle che aspettano il confronto cambierebbe l'impronta del pilota di prova: non è fatto. A regola spenta `segni_patto(false, …)` e il centro fa quel che faceva alla 0.93.

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Piano per posizione, est (invariato) | 15 000 | m | `quadro_radar.cpp`, `MUTO_M` | STIMA |
| Quota misurata dal piano, al più | 1500 | m | `segni_civili.toml`, `[patto] quota_m` | STIMA (il piano dice il livello, il radar sbaglia di mezzo fascio) |
| Un piano spiega un'eco sola | sì | — | `[patto] un_piano_un_eco` | PROPOSTA DI GIOCO |

**L'effetto.** Alla 0.93 il Prizrak entro 15 km da un volo del corridoio era correlato col piano di quello. Dalla 0.94.0, se quel volo ha già il suo nome, il Prizrak resta un'eco ignota per l'est, e le tracce ignote di ZGS vanno ai caccia del Patto e all'autenticazione (§E4.3.4, §E4.3.15, §E4.10). I casi dubbi restano dubbi: chi ha perso la radio, ha il transponder muto o è fuori corridoio a più di 15 km dal suo piano non è spiegato. Vicino al corridoio sud il volo cambia: per questo la regola è spenta sui nastri di prima (E5, §E5.7, il secondo caso di `prove_civili_094.cpp`).

**Il limite reale.** I radar dell'est che guardano il confine per ZGS (P-37, P-18, P-19) sono a due coordinate: la quota la sanno solo dal secondario sovietico, che un occidentale non ha (36 §3.3, [M]). Fino alla 0.98.1 il modello dava lo stesso al radar la quota del modo C di chi non gli risponde: un difetto trovato al nodo 94 e **corretto dalla 0.98.2** (regola `modo_c_0982`, §E4.14.4). Il Prizrak non ha modo C: per lui il segno della quota non vale, prima come dopo.

**Per la NATO** niente di nuovo: l'identità è quella di prima, col codice e il piano; chi ha il transponder guasto e l'ha annunciato si riconosce per posizione, entro 15 km (§E4.3.4).

### E4.14.2 I voli anonimi

**Che cosa** (`docs/10` §4.2, decisione U12). Le compagnie del traffico civile si mostrano con nomi inventati in stile d'epoca. Il file `nomi_inventati.toml` li dichiara inventati: le somiglianze con designatori veri sono casuali, e l'elenco completo dei designatori ICAO del 1986 non è stato consultato. Aerovie, quote, tipi e orari restano quelli ricostruiti in `rete.toml` (volume 3, capitolo 6).

| Nominativo in `rete.toml` | Si mostra | Compagnia, per esteso | Stile |
|---|---|---|---|
| CLIPPER | BLUE MERIDIAN | Blue Meridian Airways | Stati Uniti |
| SPEEDBIRD | KINGSWAY | Kingsway Air | Regno Unito |
| LUFTHANSA | RHEINSTERN | Rheinstern Luftverkehr | RFT |
| SCANDINAVIAN | NORDKAP | Nordkap Air | Scandinavia |
| NUERNBERGER | PEGNITZ | Pegnitz Flugdienst | RFT |
| HAPAG LLOYD | ELBFALKE | Elbfalke Charter | RFT |
| CONDOR | HABICHT | Habicht Ferienflug | RFT |
| AIR FRANCE | AIR LUTECE | Air Lutèce | Francia |
| AEROFLOT | ZARNITSA | Zarnitsa | URSS |
| GERMAN CARGO | TRANSFRACHT | Transfracht Luftfracht | RFT |
| INTERFLUG | SPREEFLUG | Spreeflug | RDT |

AEROCLUB resta com'è: non è una compagnia. Restano anche i nominativi militari di `militari.toml`, che non sono compagnie; il trasporto militare sovietico che in `militari.toml` ha il nominativo AEROFLOT si mostra ZARNITSA, come ogni testo. Il numero del volo resta: CLIPPER 630 si mostra BLUE MERIDIAN 630.

**Come funziona.** `rete.toml` tiene i nominativi d'epoca come **chiave interna** del calendario: l'ordine dei voli che partono alla stessa ora e la flotta di ciascuna compagnia dipendono da quella stringa, e cambiarla cambierebbe il cielo e i nastri. Il gioco li sostituisce solo nel testo che si mostra: `NomiVoli::mostra` cambia ogni nominativo vero del file, come **parola intera** (le lettere accanto non devono essere lettere), in quello inventato, cominciando dai più lunghi; `VoloProva::mostra` lo fa a regola accesa. Nessuna estrazione, nessun ordinamento, nessun confronto che decida qualcosa usa i nomi nuovi. Senza il file non c'è nessun nome nuovo; un file sbagliato ferma il caricamento con un errore.

**Dove.** La radio sentita in cuffia (la striscia, `volo_radio.cpp`), il goniometro, il registro di bordo (`VoloProva::annota`), gli eventi e il sommario del debriefing (`missione.cpp`), le prove (`volo_prova.cpp`), il verbale dei segnali (`volo_segnali.cpp`), le etichette della vista divina del replay (`vista_divina.cpp`), le aerovie del traffico previsto (`scena_missione.cpp`), l'elenco di `prizrak --calendario-aereo` (`main.cpp`).

**Le voci.** La banca delle voci della radio (`data/voci`) ha anche i nomi inventati: 11 chiavi per ciascuna delle otto voci (88 in tutto, +1,5 MB), generate con `tools/voci/genera.py --solo-mancanti` (G, §G.3.18), che lascia identiche byte per byte le voci di prima. Fino alla 0.98 la voce in cuffia saltava il nome e diceva il numero. La voce si compone dal testo che si mostra (`VoloProva::mostra`), fuori dalla simulazione: la durata della trasmissione nel mondo viene da `durata_di` sul testo coi nominativi d'epoca, non dai campioni, e l'impronta non cambia. **I nastri** di prima della 0.94.0 (regola spenta) mostrano i nomi d'allora.

### E4.14.3 Che cosa si misura

`prove_civili_094.cpp` (E5, §E5.7): ogni compagnia di `rete.toml` ha un nome inventato, come parola intera, e il calendario non cambia d'un volo; nel volo i nomi nuovi a regola accesa e quelli d'allora a regola spenta, coi nomi che non cambiano il volo, e vicino al corridoio sud il volo che cambia perché il piano di un aereo di linea non spiega più il Prizrak; i segni per il Patto su un quadro di prova: l'occidentale spiegato dal piano, l'eco in più che resta ignota, le due echi alla stessa quota che sono un aereo solo. L'impronta del pilota di prova su «Porta aperta» restava **B11DD66B7D36DB3C** (28 776 passi, PARZIALE 3, 479,6 s); dalla 0.98.2 è **E85ECF44DFB52EC6**, con gli stessi passi, esito e voto (§E4.14.4).

**Che cosa non fa.** Il piano dato all'eco più vicina invece che alla prima che arriva al confronto. (La quota del modo C che l'est leggeva da chi non gli risponde è corretta dalla 0.98.2, §E4.14.4.)

### E4.14.4 La quota del modo C a est (correzione 0.98.2, regola `modo_c_0982`)

**Che cosa** (`docs/09` D80, decisione dell'utente del 04/12/2026; `docs/10` §4.5; dossier 36 §3.3). Un radar dell'est non riceve la quota del modo C da chi non risponde al suo interrogatore. Usa la quota che misura lui, se la misura, col suo errore; altrimenti la traccia resta senza quota. La correlazione col piano dell'est (posto, quota e ora, §E4.14.1) usa solo ciò che il radar sa.

**Come funziona.** `BersaglioRadar::modo_c_a_tutti` (`nucleo/radar.hpp`) dice se la quota del modo C arriva a chiunque, come fino alla 0.98.1. Il volo lo mette falso a regola accesa per i voli del calendario e per i caccia della reazione (`VoloProva`, dove si costruisce il cielo). `Radar::valuta` passa la quota del modo C alla battuta solo se il radar non ha l'interrogatore sovietico, o se il bersaglio gli risponde (`codice_est` ≥ 0). Se no la battuta fa come per chi non ha il modo C: un radar a tre coordinate (`fascio_el` > 0) dà la sua quota con l'errore di un quarto del fascio in elevazione alla distanza (estratto dal seme, come gli altri errori della battuta); uno a due coordinate non dà quota (`ha_quota` falso). Nessuna estrazione nuova: l'errore della quota era già nella battuta.

| Radar dell'est nei dati | Coordinate | Interrogatore | La quota di un occidentale dalla 0.98.2 | Fonte |
|---|---|---|---|---|
| P-37, P-18, P-19 (i radar di ZGS) | due | sovietico | nessuna | dossier 13 §5, 36 §4.1 [M]; due coordinate: `fascio_el` 0 nei dati |
| P-40, 1S91, 1S32, 9S35, RPK-2, Land Roll, 9S86, Sapfir-23, RP-21 | due (nei dati) | sovietico | nessuna | dossier 13 §5, 32 §9.1 |
| 9S18M1 (Buk) | tre, fascio in elevazione 3° (STIMA) | sovietico | la sua: errore al più 0,25 × 3° × distanza, circa 1300 m a 100 km (STIMA) | dossier 32 §9.1, `[ENWIKI-BUK]` [M] |
| PRV-13 (quotametro del FRA S-75) | misura solo la quota, fascio 1,2° | nessuno nei dati | non toccato: non è in nessun quadro, e nessuno legge la sua quota | dossier 13 §5 [B], 36 §4.1 [M] |
| AVIA-B di Cottbus (civile) | due | ICAO nei dati | quella del modo C: l'occidentale gli risponde | dossier 23 §1.6 [A]; il dossier 36 §3.3 dice «secondario sovietico» (sotto) |

Chi la usa: i quadri dell'est (`QuadroRadar::aggiorna`, che tiene la quota della traccia; il segno della quota e la traccia doppia «alla stessa quota» di §E4.14.1); le tracce da terra che il Prizrak riceve dai quadri militari dell'est (`volo_sensori.cpp`: senza quota, la traccia si mette alla quota del Prizrak); la guida dei caccia del Patto verso un sospetto (`caccia.cpp`: senza quota, la quota di serie). I radar di bordo dei caccia usano la posizione della traccia anche senza `ha_quota`, come prima. Le difese del Patto (`DifesaPatto`) non leggono le tracce dei loro radar.

**L'effetto in «Porta aperta».** Il volo del Prizrak è identico (stessi passi, registro di bordo della stessa lunghezza, stessa posizione finale bit per bit). Cambia il quadro di ZGS: due echi di CLIPPER 711 (BLUE MERIDIAN 711) non hanno più la quota misurata, quindi non sono più «lo stesso aereo, alla stessa quota»; il piano spiega un'eco sola e l'altra resta ignota dal 205,5 s (un dubbio in più). La reazione del Patto prepara una coppia di caccia (214, 215), che resta in attesa fino alla fine. È la stessa impronta che il nodo 94 aveva misurato togliendo l'eccezione della traccia doppia. MISURATO:

| | Impronta | Passi | Esito | Voto | Tempo |
|---|---|---|---|---|---|
| 0.98.2 (regola accesa) | **E85ECF44DFB52EC6** | 28 776 | parziale | 3 | 479,6 s |
| 0.98.1 (regola spenta) | B11DD66B7D36DB3C | 28 776 | parziale | 3 | 479,6 s |

**Il nastro.** Formato invariato, nessun tasto né bit nuovo. La regola non si scrive sul nastro: è accesa di serie e spenta per i nastri di versione più bassa della 0.98.2 (`scena_replay.cpp`), che si rivedono con la quota del modo C a chiunque.

**Che cosa non fa.** Il secondario che risponde solo entro la sua portata (`ssr_km`): un radar riceve il codice e la quota da chi gli risponde a qualunque distanza, come prima; i radar occidentali e i voli del Patto (che all'interrogatore occidentale non rispondono, ma danno la quota del modo C); l'interrogatore dell'AVIA-B di Cottbus, che i dati dicono ICAO mentre il dossier 36 §3.3 dà al controllo civile della RDT «primario polacco, secondario sovietico» [A] (correggerlo è un'altra correzione dei dati del radar, non fatta); un quotametro accanto ai radar di ZGS (i dossier li citano, 23 e 13 §5, ma i dati del teatro non ne mettono nessuno in un quadro); «un piano, un'eco» nella versione forte (D80). *Dalla 0.101.1 Cottbus e il modo C a ovest sono corretti (§E4.14.5); dalla 0.102.1 lo è anche la portata del secondario (§E4.14.6).*

### E4.14.5 I radar di D85: Cottbus e il modo C a ovest (correzione 0.101.1, regola `radar_01011`)

**Che cosa** (`docs/09` D85, decisioni dell'utente del 05/12/2026). Due delle cose che la 0.98.2 aveva lasciato (§E4.14.4, «Che cosa non fa»), dietro una regola sola:

- **(a) Cottbus col secondario sovietico.** Il dossier 36 §3.3 dà al controllo civile della RDT «primario polacco, secondario sovietico» [A] (`[TREMPLER]`), e il 23 §1.6 il KOREN sovietico accanto all'AVIA-D di Schönefeld dal 1978 [A]; un interrogatore ICAO nella RDT non lo dà nessuna fonte. Che proprio a Cottbus, accanto all'AVIA-B del 1969, il secondario fosse sovietico la fonte non lo dice per nome: **[M]**. La fonte prima (Trempler, DGLR 2009) non si è potuta rileggere: la rete non era raggiungibile; vale ciò che ne riportano i dossier 23 e 36. Il dato sta nella **stazione**, non nel tipo: `interrogatore = "sovietico"` nella voce COTTBUS di `data/traffico_aereo/rete.toml` (`RadarCivile::interrogatore`), mentre `data/radar/avia_b.toml` resta ICAO per i nastri di prima. A regola accesa l'occidentale non risponde a Cottbus: per Cottbus è un'eco senza codice e, a due coordinate, senza quota; chi risponde al sovietico (gli aerei del Patto, l'Interflug) dà codice e quota.
- **(c) Il modo C a ovest solo da chi risponde.** Un volo del Patto non risponde all'interrogatore occidentale (`codice` −1) ma ha il modo C: fino alla 0.101.0 i radar occidentali ne ricevevano la quota. A regola accesa (`BersaglioRadar::modo_c_da_chi_risponde`) la quota del modo C la riceve solo il radar a cui il risponditore risponde, a ovest come a est: per un radar occidentale il volo del Patto ha la quota che il radar misura (un 3D come l'AN/TPS-43E, fascio 3°, col suo errore di un quarto del fascio alla distanza: circa 1400 m a 110 km, STIMA come per il 9S18M1) o nessuna (il GRS-3100 civile, a due coordinate).

Nessun numero nuovo, nessuna estrazione nuova. I bersagli che portano la bandiera sono quelli del volo: i voli del calendario e i caccia della reazione.

**La portata del secondario: rimandata alla 0.101.1, fatta alla 0.102.1.** La terza voce di D85 (il codice e la quota del modo C solo entro la portata dell'interrogatore) alla 0.101.1 è stata provata e tolta: faceva vedere ai PAR della I-HAWK i propri aerei oltre i 100 km del loro IFF (una STIMA dei dati) come intrusi, e cambiava l'esito di altre missioni. Il codice è rimasto a parte (`correzione_01011_portata_secondario.patch`), poi la ricerca (dossier 39), una seconda prova fermata (0.101.2), il nodo 102 che dà alla batteria l'identità dal centro (§E4.19), e infine la correzione 0.102.1, che la mette nel gioco insieme alla portata strumentale dei radar e alla chiamata del controllore civile: §E4.14.6.

**L'effetto in «Porta aperta».** Nessuno. Misurato prima del codice dei documenti, ogni parte accesa da sola (`VoloProva::parti_radar_01011`, solo per le prove): (a), (c), l'eiettore per peso (D1) e tutto insieme danno **E85ECF44DFB52EC6**, 28 776 passi, parziale, voto 3, 479,6 s, con i quadri bit per bit uguali. Cottbus non vede niente del volo (è oltre i 300 km); nessun volo del Patto in aria passa col modo C dai radar occidentali.

**Il nastro.** Formato invariato, nessun tasto né bit nuovo. La regola non si scrive sul nastro: accesa di serie, spenta per i nastri di versione più bassa della 0.101.1 (`scena_replay.cpp`), che si rivedono col modo C a ovest a chiunque e Cottbus con l'ICAO.

**Che cosa non fa.** La portata del secondario (dalla 0.102.1: §E4.14.6); un interrogatore diverso per le altre stazioni civili; la quota misurata da un quotametro accanto ai radar di ZGS; le altre voci da guardare di D85–D88.

### E4.14.6 La portata dei radar, l'IFF della batteria, la chiamata del controllore civile (correzione 0.102.1, regole `portata_01012` e `controllore_01021`)

*Correzione 0.102.1 (`docs/09` D90 (a), decisione dell'utente dell'11/12/2026). Due regole (A1, §A1.3.8), accese di serie, spente per i nastri di prima della 0.102.1, non scritte sul nastro. Codice: `nucleo/radar.{hpp,cpp}` (`portata_strumentale_km`, `ssr_portata_km`, `ssr_regola_km`, `Radar::iff_da`), `app/difesa.cpp` (il CWAR con l'IFF del PAR), `app/quadro_radar.{hpp,cpp}` (`risposta_persa`), `app/controllore.cpp`. Prove: `prove_portata_01012.cpp`, `prove_controllore_01021.cpp` (E5, §E5.7).*

**Che cosa** (in quest'ordine, com'è stata fatta e misurata).

**Parte B, regola `portata_01012`: la patch della 0.101.2, riapplicata sopra il nodo 102.**

- **(1) La portata strumentale.** Un radar con `portata_strumentale_km` nei dati non mette sullo schermo un'eco oltre quella distanza, per grande che sia: la probabilità di scoperta del passaggio è zero, e la bolla si ferma lì (`Radar::stima`, `raggio_bolla`). Dentro, la scoperta non cambia d'un bit. Prima la portata si scalava solo con la sezione radar (R ∝ σ^¼), e il PAR vedeva un aereo di 100 m² a circa 230 km, il doppio del suo schermo (dossier 39 §6, 04 §0: «il limite dello schermo, non della scoperta»).
- **(2) Il secondario entro la portata dell'interrogatore.** Il codice, e con lui la quota del modo C, arriva a un radar solo entro la portata del suo interrogatore (`ssr_portata_km` se c'è, altrimenti `ssr_km`; 0: non ne ha, nessuna risposta). L'interrogatore della batteria I-HAWK è l'AN/TPX-46(V) sull'ICC, non sul PAR: nei dati sta nel file del PAR e serve anche il CWAR della stessa batteria (`Radar::iff_da`), finché il PAR è acceso. `ssr_km` del PAR (100 km, STIMA) resta per i nastri di prima e per la Pd del secondario.

| Radar | Chiave | Valore | Fonte | Natura |
|---|---|---|---|---|
| AN/MPQ-50 PAR | `portata_strumentale_km` | 100 km | dossier 04 §2.3, 39 §2.3 («oltre 120 km» per i belgi: si tiene il più citato) | [M] |
| AN/TPS-43E | `portata_strumentale_km` | 450 km | dossier 04 §1.1 | [A] |
| TTR del Nike Hercules | `portata_strumentale_km` | 183 km (200 000 iarde) | dossier 04 §2.2 | [M] |
| AN/MPQ-53 del Patriot (ricerca e guida) | `portata_strumentale_km` | 170 km | dossier 04 §1.5 e §2.4 | [M] |
| AN/MPQ-55 CWAR, HPI, HIPAR, i radar dell'est, i civili, l'E-3 | — | nessun limite | nessuna portata detta strumentale nelle fonti | lasciati com'erano |
| IFF della batteria I-HAWK (TPX-46, nel file del PAR) | `ssr_portata_km` | 370 km («200 nautical miles minimum») | dossier 39 §2 | [M] |
| GRS-3100 (civile, Francoforte) | `ssr_km` | 370 km (200 NM) | com'era nei dati | [A] |
| AN/TPS-43E | `ssr_km` | 400 km | com'era nei dati | STIMA |

**Parte A, regola `controllore_01021`: la chiamata del controllore civile.** Che cosa faceva `Controllore` (§E4.3.5): per lui ogni traccia «sconosciuta» del quadro è un'eco ignota, e col 30% (10% senza militari in sala) chiama i militari. Con la portata del secondario questo diventava un errore. **Misurato**: il centro di Francoforte ha due GRS-3100 (Neunkirchen e Deister); un aereo di linea a 200 km da Neunkirchen ne ha l'etichetta, ma il Deister lo vede col primario a 428 km, oltre i 370 km del suo secondario, senza risposta. I due radar danno al quadro due tracce dello stesso aereo, una col codice e una senza (il quadro fonde solo tracce con lo stesso codice, o senza codice tutte e due), e il controllore chiamava i militari per la seconda: in «Cintura nord» in guerra convenzionale a 359 s per SCANDINAVIAN 410, con l'allerta NATO dal 788 s che copriva l'attacco del Prizrak (FALLITA 1); in «Porta aperta» a 394 s per un volo AIR FRANCE, senza effetto sull'esito.

A regola accesa il quadro d'un centro **civile dell'ovest** segna un'eco senza risposta come **volo noto con la risposta persa** (`TracciaQuadro::risposta_persa`) quando:

1. gliela dà solo un radar che la vede **oltre la portata del suo secondario** (la distanza in pianta più l'errore della battuta), e da 40 s (`PERDITA_S`, la STIMA che c'era) nessun radar del centro l'ha data senza codice da dentro la portata del suo: lì chi non risponde non è un volo atteso;
2. sta **dove dice il piano** d'un volo che deve rispondere (un volo del calendario in aria, non del Patto, senza guasto: `PianoDepositato::atteso`), entro 15 km (`MUTO_M`, la STIMA che già vale per il guasto annunciato): **un volo che devia dal piano non è spiegato**;
3. non c'è un'altra eco senza risposta più vicina a quel piano (un piano, un'eco). La traccia col codice dello stesso volo, se un altro radar del centro la dà, non toglie niente: è lo stesso aereo.

Il controllore civile un'eco così non la guarda: non ci «fa caso», non avvisa e non sposta chi le viene incontro, non chiama i militari (`Controllore::noti_senza_risposta` le conta). Per il quadro resta una traccia «sconosciuta»: l'impronta del quadro non cambia per questo. Il controllore militare e i centri dell'est fanno quello che facevano.

**Le fonti, e che cosa è PROPOSTA DI GIOCO.** Le fonti dicono che cosa il controllore ha davanti (dossier 23 §6.7: l'etichetta col codice e il primario collegato [A]; senza risposta la sola eco primaria [M]; «unidentified» è l'eco osservata ma senza identità [M]) e che un'eco senza risposta si spiega col posto del piano e nient'altro (36 §3.3 [M]; 23 §3.10, la correlazione col piano). **La procedura per il volo che perde la risposta, o la radio, nei dossier non c'è**: la condizione dei tre punti è **PROPOSTA DI GIOCO**. Nessun numero nuovo: 15 km e 40 s sono le STIME che il quadro aveva già.

**Che cosa resta com'era.** La chiamata per un'eco davvero ignota: il Prizrak non ha un piano all'ovest e i radar civili che lo vedono lo vedono dentro la portata del loro secondario (provato: sul banco un intruso accanto al piano d'un volo atteso, visto da un radar dentro la portata, resta ignoto bit per bit; nei voli misurati il Prizrak non è mai segnato). Da sola, senza `portata_01012`, la regola non fa niente: il secondario risponde a ogni distanza e un'eco così non nasce (misurato: i cinque voli identici, impronta per impronta).

**Che cosa si misura** (`PRIZRAK_MISURA_01021`, pilota di prova; A = `controllore_01021`, (1) e (2) le parti di `portata_01012`).

| Volo | regole spente | A sola | (1) | (2) senza A | (1)+(2) senza A | **A + (1) + (2)** |
|---|---|---|---|---|---|---|
| «Porta aperta» | E85ECF44DFB52EC6 | uguale | 6DD6A4C4CE1E1FEF | E20FAA3F66A17DC6, una chiamata a 394 s | D16ABD3DE3746A86 | **6A78DFAAD2A08B30**, nessuna chiamata |
| | PARZIALE 3, 28 776 passi, 479,6 s in ogni colonna; lancio da A1 a 184,9 s, KAB sul punto a 192,4 s | | | | | |
| Nodo 74 (danni veri) | ACBFFF20341CA52A | uguale | A93A449BC32259BE | 7E552610B3E8911F | 0C5C18E0B5863D81 | 0C5C18E0B5863D81 |
| | 16 888 passi in ogni colonna; lancio da B1 a 206,4 s, scoppio a 11 m | | | | | |
| «Cintura nord», guerra limitata | 8463C393A98E7480 | uguale | 2BD8A6BAE9B63BE4 | 0E744528D2A9CF08 | F633E95439ABFE91 | F633E95439ABFE91 |
| | PARZIALE 3, 161 129 passi in ogni colonna | | | | | |
| «Cintura nord», guerra convenzionale | E19DEB58AD8EB3F9, PARZIALE 3 | uguale | 9C22CFE40EA383B6, PARZIALE 3 | **41A9E29EBB61DFAF, FALLITA 1**, 59 386 passi | **C3E782E4032002A4, FALLITA 1** | **7C58DB4EDBB39C9D, PARZIALE 3**, 161 129 passi |
| «Lauda» | 24F0D6ED8A9821EF | uguale | 36978ED14A363820 | 24F0D6ED8A9821EF | 36978ED14A363820 | 36978ED14A363820 |
| | FALLITA 1, 43 586 passi in ogni colonna, gli stessi quattro lanci da Schweinfurt | | | | | |

Con le due regole accese «Cintura nord» in guerra convenzionale ha gli eventi di sempre (la KAB a 934,3 s, il lancio da B1 di Flechtdorf a 978,6 s, lo scoppio a 15 m). **Nessun volo intero cambia esito.**

**L'impronta del pilota di prova cambia, dichiarata**: da E85ECF44DFB52EC6 a **6A78DFAAD2A08B30**, con gli stessi 28 776 passi, PARZIALE, voto 3, 479,6 s e gli stessi due fatti del volo. Cambiano i quadri: il PAR non vede più oltre i 100 km, e i radar lontani non ricevono più le risposte. A regole spente torna quella di prima.

**Che cosa cambia altrove** (misurato nelle prove di prima, che per questo volano coi radar d'allora: E5, §E5.7).

- **I caccia d'allarme NATO lontano dalle batterie.** Sull'Hunsrück (50,0 N 7,6 E), oltre lo schermo dei PAR, il centro vede un intruso più tardi: nel caso della prova dei caccia 0.85 la chiamata a Bitburg parte a 311 s invece che a 275; nel copione della «serie 4» il Prizrak è una traccia ignota a 185 s invece che a 76, Bitburg è già partita per un'eco falsa e tocca a Wildenrath, che gli arriva accanto a 1682 s invece che a 484 (con la sola parte (1): 902 s). È l'effetto atteso della portata strumentale, ed è grande.
- **Il TPS-43E e i voli lontani.** Oltre i 400 km del suo interrogatore (una STIMA) il TPS-43E vede col primario aerei di linea che non gli rispondono: al centro NATO sono tracce ignote (misurato al nodo 102: SCANDINAVIAN 610 a 412,6 km, uno scramble da Wittmund). La regola del controllore vale solo per i centri civili: questo resta.

**Il nastro.** Formato invariato, nessun tasto né bit nuovo. Le due regole non si scrivono sul nastro: accese di serie, spente per i nastri di versione più bassa della 0.102.1 (`scena_replay.cpp`), che si rivedono con lo schermo senza limite, il secondario a ogni distanza e il controllore per cui ogni eco senza risposta è ignota.

**Che cosa non fa.** Il caso (b) di D90 (il Prizrak «amico» per un guasto annunciato); la fusione delle due tracce dello stesso aereo sul quadro (il quadro ne tiene ancora due, e il centro militare la seconda la guarda); la portata strumentale del CWAR e degli altri radar senza fonte; un interrogatore del TPS-43E con la portata dalla fonte; il volo noto che perde la risposta **dentro** la portata del secondario senza averlo annunciato (per il controllore è un'eco ignota, come prima); la chiamata per radio al volo che non risponde.

*Dalla 0.102.2 il ritardo dei caccia d'allarme sull'Hunsrück con le due regole accese (1682 s) non c'è più: era un difetto della guida da terra, non l'effetto della portata. Accanto al Prizrak a 925 s, contro i 902 s della sola parte (1). §E4.14.7.*

### E4.14.7 I caccia d'allarme che arrivavano tardi (correzione 0.102.2, regola `allarme_01022`)

*Correzione 0.102.2 (`docs/09` D91, richiesta dell'utente del 14/12/2026). Una regola (A1, §A1.3.8), accesa di serie, spenta per i nastri di prima della 0.102.2, non scritta sul nastro. Codice: `app/caccia.{hpp,cpp}` (`ReazioneAerea::guarda`), `app/quadro_radar.{hpp,cpp}` (`TracciaQuadro::t_nata`, solo un dato in più), `app/volo_prova.cpp`. Prova: `prove_allarme_01022.cpp` (E5, §E5.7).*

**Il caso.** Nel copione dei segnali sull'Hunsrück (50,0 N 7,6 E, in pace, firma ×1000, il Prizrak in cerchio a 3500 m dal terreno), con le regole della 0.102.1 i caccia d'allarme NATO gli arrivavano accanto a 1682 s: 484 s a regole spente, 902 s con la sola portata strumentale. La prima coppia di Wildenrath prendeva il contatto a 257 s e non arrivava; ne partiva una seconda a 954 s.

**La catena delle cause, coi tempi** (misurata secondo per secondo sul quadro NATO e sulla pratica):

| s | Che cosa |
|---|---|
| 179 | Bitburg decolla per un'eco falsa (la sua coppia è occupata) |
| 185 | Il Prizrak è una traccia ignota sul quadro NATO (n. 19), visto dal TPS-43E: è oltre lo schermo dei PAR |
| 189 | La pratica chiama Wildenrath, a 167 km; decollo a 204 e 224 s |
| 257 | Il capo ha il contatto sul radar di bordo a 145 km; la coppia va verso il Prizrak a circa 265 m/s, giusta |
| 640–648 | L'aereo di linea LUFTHANSA 160 (codice 2204) incrocia l'eco del Prizrak a qualche centinaio di metri. A 640,5 s e a 641,8 s due radar danno ancora l'eco alla traccia 19 |
| 649 | Il quadro mette l'eco senza risposta sotto l'etichetta del volo che risponde (la «fusione» del §E4.3.4, 0,1 al secondo sotto i 1,5 km, STIMA): la traccia 19 sparisce. L'ultima volta che la pratica l'ha vista ignota è 648 s |
| 650 | L'eco rinasce come traccia nuova (n. 610), in esame per il confronto col piano (1–3 minuti, STIMA). La sua prima battuta è quella del radar che l'aveva data a 640,5 s, prima della sparizione |
| 649–764 | La pratica non ha traccia: la guida tira dritta l'ultima velocità (158 m/s verso est). Il capo, a 47 km, passa 20 km a nord del Prizrak e continua verso est |
| 764 | La traccia 610 è di nuovo «sconosciuta». **Chi guida la scarta**: per lui è nata a 640,5 s, più di 5 s prima della sparizione della 19, quindi «un altro aereo, più vecchio, lì vicino». Una pratica nuova per lei non si apre: le pratiche aperte della NATO sono già due (questa e quella per un'altra eco falsa) |
| 948 | La pratica muore 300 s dopo l'ultima vista: la coppia di Wildenrath rientra, senza dirlo |
| 954 | Pratica nuova per la traccia 610: Wildenrath di nuovo (Bitburg è sull'eco falsa). Decollo a 969 s, fase I a 1682 s |

**Difetto, non limite reale.** Il radar non perde mai il Prizrak: lo dà ogni dieci secondi per tutto il volo, e il quadro lo ritrova un secondo dopo la fusione nello stesso punto. Quello che si perde è la pratica, per un dettaglio di come si conta il tempo: «nata quando la vecchia è sparita, o dopo» (correzione 0.82.1, `NATA_PRIMA_S`, 5 s) guardava l'ora della **prima battuta** della traccia nuova, e una traccia rinata prende come prima battuta quella che un altro radar aveva dato alla vecchia. Le fonti dicono che la guida è sulla traccia del CRC e che chi guida la segue fino alla vista (dossier 23 §3.15, punti 1–4; i tempi del §3.10: ID visivo 10–30 minuti dalla prima traccia, non dopo mezz'ora di più); una traccia che il radar continua a dare nello stesso punto non è persa per portata, quota o copertura. È la stessa famiglia di D65 (§E4.9.4, «una pratica, una coppia»): là la traccia rinata non si riconosceva per la velocità sbagliata della vecchia, qui per l'ora della sua prima battuta. Non è la stessa causa: la regola `caccia_0850` qui riconosceva il posto (15 km dall'ultimo punto, contro i 27 km concessi), e scartava per l'ora.

**Che cosa fa la regola.** `TracciaQuadro::t_nata`: l'ora in cui il centro ha messo la traccia sul quadro (un dato in più, fuori dall'impronta del quadro). La lista delle tracce ignote che il centro passa a chi guida (`Sospetto::t_nata`) lo porta con sé, e «nata prima della sparizione» si misura con quell'ora. Una traccia che c'era già sul quadro mentre la vecchia era viva resta un altro aereo, come prima; senza l'ora del quadro (`t_nata` < 0) vale la prima battuta, come prima. **Nessun numero nuovo.** Vale per le due parti (`guarda` serve la NATO e il Patto).

**Che cosa si misura.** Nello stesso copione, a regola accesa: la catena fino al contatto è identica (Wildenrath a 189 s, contatto a 256,7 s); a 764 s la pratica riprende la traccia 610; il capo lo vede a 829,5 s ed è in fase I a **925 s**, con una chiamata sola. Il copione della serie 4 della NATO, che alla 0.102.1 volava coi radar d'allora, ora vola coi radar d'oggi: serie 3 su Pferdsfeld a 1272 s, serie 4 a 1284 s. «Porta aperta» col pilota di prova: **impronta invariata, 6A78DFAAD2A08B30**, 28 776 passi, PARZIALE 3, 479,6 s; il nastro rigiocato come 0.102.0 non diverge. Invariati, impronta per impronta, gli altri quattro voli interi della misura della 0.102.1 (`PRIZRAK_MISURA_01021`, tutte le regole accese): il nodo 74 coi danni veri (0C5C18E0B5863D81), «Cintura nord» in guerra limitata (F633E95439ABFE91, PARZIALE 3) e in guerra convenzionale (7C58DB4EDBB39C9D, PARZIALE 3), «Lauda» (36978ED14A363820, FALLITA 1). Nessun volo intero cambia esito.

**Che cosa resta, visto e non toccato.**

- Nei 115 s in cui la traccia rinata è in esame la guida tira dritta l'ultima velocità: il capo si allontana di una ventina di chilometri. La guida segue solo le tracce «sconosciute» del quadro; seguire anche quelle in esame sarebbe un'altra scelta, non fatta.
- Quando la scorta è stretta, l'eco del Prizrak sta sotto l'etichetta del gregario (meno di 1,5 km) e il quadro la fa rinascere ogni venti secondi circa, sempre in esame. Se il capo lo perde di vista (nel copione dove il Prizrak non segue, a 1131 s) non ritrova la pratica, che muore 300 s dopo: a 1542 s parte Bitburg.
- La pratica che muore manda i caccia a casa senza un fatto nel registro né una frase alla radio.
- Due pratiche aperte per parte (`PRATICHE_MAX`, STIMA): un'eco falsa ne tiene occupata una per cinque minuti.

### E4.14.8 Il generatore della I-HAWK (correzione 0.104.1, regola `d93_01041`)

*Correzione 0.104.1 (`docs/09` D93, decisione dell'utente del 15/12/2026). Una regola (A1), accesa di serie, spenta per i nastri di prima della 0.104.1, non scritta sul nastro; la stessa regola copre la sigla dell'SPO-15 e la Beryoza spenta (C5, §C5.3.3 e §C5.3.4). Codice: `app/difesa.{hpp,cpp}` (`ElementoSito::alimentato_da`, `senza_corrente`, `DifesaAerea::senza_corrente`), `app/volo_prova.cpp`. Prova: `prove_d93_01041.cpp` (E5, §E5.7).*

**Il difetto.** `data/danni/sito_ihawk.toml` dice del generatore: «fermo il generatore, si spengono i radar che alimenta (lo decide il motore)». Il motore non lo faceva: un generatore fuori uso era solo un relitto che fuma, e i radar restavano accesi.

**Le fonti.** Che una batteria I-HAWK abbia generatori e che siano un punto debole lo dicono il dossier 15 §6.1 (BCC e generatori dietro i radar, [B]) e la tabella dei bersagli del dossier 15 (T7: «generatori»); il dossier 16 §3.2 e §9.4 dà il gasolio che brucia. **Chi alimenta chi non è in nessuna fonte**: lo dice solo la pianta della batteria (`data/siti/batteria_ihawk.toml`, scritta da `tools/modelli/siti.py`, tutte le posizioni STIMA), che ha quattro generatori coi nomi dei gruppi: «del BCC», «dei radar di scoperta», «della sezione A», «della sezione B». Il motore legge quei nomi (STIMA):

| Generatore | Alimenta |
|---|---|
| dei radar di scoperta | PAR e CWAR della sua batteria |
| della sezione A, della sezione B | l'HPI della stessa sezione |
| del BCC | nessun radar: resta come prima (il BCC senza corrente non è toccato, vedi sotto) |

Vale per la batteria della missione e per quelle degli altri siti (che usano la stessa pianta, coi nomi preceduti dal posto). Il TPS-43E e il centro di Lauda hanno i loro generatori, ma il compito chiedeva i radar della I-HAWK: non sono legati a niente.

**Che cosa fa la regola.** All'inizio di ogni passo della difesa, ogni elemento il cui generatore è fuori uso (da una bomba di questo volo o da una sortita di prima) resta **senza corrente**: il suo radar si spegne; se è l'HPI che la batteria sta usando, l'illuminatore lascia il bersaglio e la batteria torna in Valutazione per l'altra sezione, come per un HPI distrutto (§E4.3.10). Un radar senza corrente non si riaccende col gancio dei siti (`accendi_radar`, quello del nodo 77), non è un HPI libero per la catena e non conta per la distanza della batteria dal centro. L'elemento **non è distrutto**: resta un pezzo da colpire e da contare. Un generatore solo danneggiato non spegne niente. Nessun numero nuovo.

**Che cosa si misura** (`PRIZRAK_MISURA_01041`, pilota di prova, regola accesa e spenta; tutte le altre regole accese):

| Volo | Impronta, accesa e spenta | Passi | Esito | Generatori fuori uso |
|---|---|---|---|---|
| «Porta aperta» | `6A78DFAAD2A08B30` | 28 776 | PARZIALE 3, 479,6 s | 1 |
| Nodo 74, coi danni veri | `0C5C18E0B5863D81` | 16 888 | FALLITA 1 | 1 |
| «Cintura nord», guerra limitata | `F633E95439ABFE91` | 161 129 | PARZIALE 3 | 1 |
| «Cintura nord», guerra convenzionale | `7C58DB4EDBB39C9D` | 161 129 | PARZIALE 3 | 1 |
| «Lauda» | `36978ED14A363820` | 43 586 | FALLITA 1 | 0 |
| «Cavalleria a terra» | `49E573C819C80E4B` | 91 314 | PARZIALE 3 | 0 |

Nei quattro voli col generatore fuori uso il radar che quello alimenta è già fuori uso per la stessa bomba (in «Porta aperta» e nel nodo 74 la KAB rompe l'HPI della sezione A e il suo generatore), o comunque non conta più: la regola non cambia niente, bit per bit. Sul motore delle difese, con la batteria vera di Reiterswiesen: col generatore della sezione A fuori uso prima che il Prizrak arrivi, a regola accesa lo illumina solo l'HPI della B; a regola spenta l'HPI della A.

**Visto e non toccato.** Il BCC senza il suo generatore continua a valutare (non è un radar: il compito chiedeva i radar). I lanciatori non hanno generatore. I due generatori del TPS-43E e quello di Lauda non spengono niente.

## E4.15 Le tre porte, il nesso, le conseguenze (nodo 95, regola `errore_095`)

*Nodo 95, versione 0.95.0. Regola `errore_095` (A1, §A1.3.8): accesa di serie, spenta per i nastri di prima della 0.95.0 (che si rivedono com'erano), non scritta sul nastro; nessun tasto né bit nuovo. Progetto: `docs/10` §4.4 (T1, T2, decisioni U10 e U11), §4.5 (T7), §4.1 (T8). Fonti: dossier 36 (T1, T2, T8, §2.5, §3.3); `docs/06` §3.3 (le menti). Codice: `app/errore.{hpp,cpp}` (`DatiErrore`, `caso_errore`, `terzo_nella_cella`, `terzo_nel_campo`, `CivileColpito`, `caso_civile`, `scala_del_dopo`), `app/nato_armi.cpp` (`ArmiNato::porta_uno`), `app/caccia.{hpp,cpp}` (la porta 2 all'apertura d'una pratica, `ReazioneAerea::porta_tre`, `credute`), `app/volo_errore.cpp` (`civili_cielo_aggiorna`, `porta_uno_nostra`, `esito_su_civile`, `registra_civile`, `errore_passo`, `fuori_corridoio_applica`), `app/volo_aria_aria.cpp` (`riferimento_aria`), `app/volo_nato.cpp` e `app/volo_patto.cpp` (gli esiti), `app/giudizio.cpp` (U11), `app/stato_teatro.{hpp,cpp}` (`civile_h`, `civile_nesso`), `app/eventi_teatro.hpp` (il genere 6). Dati: `data/scenari/errore_095.toml`. Il giudizio, la scala del dopo e il fuori corridoio come evento sono nel capitolo E5, §E5.3.20; la porta 1 dei nostri missili nel capitolo D3. Volume 1: capitolo 10, §10.17; volume 3: capitolo 6, «I limiti reali dell'identificazione».*

**Cosa simula.** Un aereo di linea colpito non è mai uno scenario scritto né un dado: è l'esito d'una catena, e la catena deve esistere tutta. Le porte sono tre (dossier 36, T1) e valgono, con i limiti detti sotto, per ogni arma del teatro. Ogni probabilità è **PROPOSTA DI GIOCO**, ogni cella e campo **STIMA**; **nessun numero viene da un caso vero**. Ogni estrazione è `caso_errore(seme, a, b, c)`, una funzione del seme e di chiavi fisse (l'arma, il civile, la pratica): non consuma niente e non sposta le altre estrazioni. Si fa solo se un civile c'è.

**Chi conta come civile.** I voli del calendario civile in aria in quell'istante (`civili_cielo_aggiorna`: genere non militare, non già colpiti, attivi, presenti fra i bersagli del cielo). I voli militari del calendario restano fuori: scelta del nodo.

### E4.15.1 Porta 1: l'eco o la sorgente più grossa

L'arma perde il bersaglio e prende l'eco o la sorgente più grossa nella sua **cella** o nel suo **campo**. Cambia soltanto **chi** il cercatore segue: la guida (la legge di navigazione, le alette) resta quella dell'arma, e la spoletta lavora sull'aereo nuovo.

- **Cella d'un radar** (`terzo_nella_cella(d, da, bersaglio, cielo, civili)`). `da` è chi illumina o insegue: il radar di bordo del Prizrak per l'R-27R, il radar del caccia che ha lanciato un semiattivo, il radar di tiro del pezzo per la guida a comando. Un civile è nella cella se sta nello stesso intervallo di distanza da `da` entro `cella_distanza_m` e, di traverso, entro distanza × `cella_fascio_deg`, al più `cella_max_m`. Fra più civili, il più vicino al bersaglio.
- **Campo d'un cercatore infrarosso** (`terzo_nel_campo(d, pos, asse, cielo, civili)`): un cono di `campo_ir_deg` interi attorno all'asse del missile, entro `portata_ir_m` dal cercatore. Fra più civili, il più vicino all'asse.
- **L'estrazione**: una volta per missile e civile, `p_cella` o `p_campo`. Senza civili nella cella o nel campo non si estrae niente, e il volo è quello di prima **bit per bit** (provato: §E4.15.6).

| Parametro | Valore | Unità | Chiave (`[porta_uno]`) | Natura |
|---|---|---|---|---|
| Cella in distanza | 300 | m | `cella_distanza_m` | STIMA: in distanza due aerei si separano fra 200 e 1500 m secondo l'impulso (`docs/10` §4.5, dossier 36 §3.3) |
| Fascio di chi illumina o insegue | 3 | ° | `cella_fascio_deg` | STIMA: di traverso la cella è distanza × fascio |
| Cella di traverso, al più | 1500 | m | `cella_max_m` | STIMA: nessuna cella del periodo è più larga |
| L'eco più grossa vince | 0,5 | per missile e civile | `p_cella` | PROPOSTA DI GIOCO |
| Campo del cercatore infrarosso, intero | 2,5 | ° | `campo_ir_deg` | STIMA |
| Portata del campo | 8000 | m | `portata_ir_m` | STIMA: oltre, un aereo di linea non pesa più del bersaglio vicino |
| La sorgente più grossa vince | 0,5 | per missile e civile | `p_campo` | PROPOSTA DI GIOCO |
| L'I-HAWK (invariato dal nodo 82) | 0,35 entro 400 m | — | `nato_fulda.toml`, `p_eco_sbagliata`, `eco_vicina_m` | STIMA (§E4.9) |

**Dove vale.** I nostri missili aria-aria (`VoloProva::porta_uno_nostra`, chiamata in `riferimento_aria`: semiattivo nella cella del radar di bordo, infrarosso nel campo; capitolo D3), col registro «… N. *n*: IL CERCATORE HA PRESO UN ALTRO AEREO». I missili delle difese della NATO e del Patto e dei loro caccia, nel motore delle armi dei nodi 82 e 84 (`ArmiNato::porta_uno`, chiamata a ogni passo del missile prima della guida; l'evento `eco_terzo` e il campo `terzo` dello scoppio), anche nel motore del Patto contro un intruso della NATO. L'I-HAWK della batteria lo faceva già dal nodo 82 (l'illuminatore a onda continua prende l'eco d'un aereo a meno di 400 m una volta su tre circa) e resta così.

**Dove non vale.** Alla 0.95.0 le armi a canna (cannone dei caccia, Gepard, Shilka) non l'avevano: i loro proietti colpivano il Prizrak o niente, salvo il nostro cannone, che colpiva già i voli del calendario. *Dalla 0.100.0* l'hanno, nella forma della linea di tiro (§E4.15.7). Resta senza porta la «nuvola» delle armi individuali (MG3), che non ha proietti.

**L'esito sul civile** (`esito_su_civile`). Come per gli aerei colpiti del nodo 81: dentro metà del raggio della spoletta l'aereo cade, fino al raggio può cadere o restare danneggiato (estratto dal seme), oltre niente. Senza i dati dell'arma, il raggio è 16 m. Il volo del calendario cade (`colpito`) o resta danneggiato e devia; nei fatti della difesa una riga «*chi* con *arma*: *volo* abbattuto, scoppio a *n* m».

### E4.15.2 Porta 2: la traccia sbagliata

All'apertura d'una pratica nuova (`ReazioneAerea`, `caccia.cpp`), se l'eco è d'un civile senza risposta: si cerca fra le pratiche della stessa parte una su un **intruso**, vista negli ultimi `attesa_s` ed entro `attesa_m` dall'eco nuova. L'intruso è il Prizrak; per il Patto anche un aereo militare della NATO; a parità si preferisce il Prizrak. Se c'è, con probabilità `p_traccia[gradino]` (estratta dal seme e dal numero della traccia) la pratica diventa **creduta**: porta 2, col nesso se l'intruso atteso era il Prizrak. Fra i fatti: «CRC» o «ZGS», «un'eco senza risposta vicino a dove aspettava l'intruso: le dà la sua identità».

**La seconda forma: la pratica che passa.** Se la traccia dell'intruso è sparita da poco (oltre il tempo dopo cui il centro la dà per sparita, `TRACCIA_SPARITA_S`, ed entro `attesa_s`) e un'eco civile senza risposta compare entro `attesa_m`, la pratica dell'intruso **passa all'eco civile**, coi caccia che sono già in aria, con la stessa probabilità `p_traccia[gradino]`. Fra i fatti: «la traccia dell'intruso è sparita e un'eco senza risposta compare vicino: le dà la sua identità». Il nesso, come nella prima forma, c'è se l'intruso era il Prizrak.

- **Per il Patto** la pratica creduta è un intruso: i caccia fanno i segnali come a un intruso (§E4.11), e il secondo motore delle difese del Patto, quello del nodo 84 contro un intruso della NATO (§E4.10.7), la prende come bersaglio. Se sparino lo decide la catena del Patto come per ogni intruso: in pace l'ordine di fuoco non arriva.
- **Per la NATO** la pratica creduta fa solo scortare: in questo nodo i caccia della NATO non sparano a un civile. È fra le scelte da guardare.

### E4.15.3 Porta 3: l'identificazione che non risale

Quando il caccia vede da vicino una pratica creduta e la riconosce «un aereo di linea» (`porta_tre(pratica, caccia, t, notte)`), il messaggio **non cambia la decisione di terra** con probabilità `p_messaggio[gradino]`; di notte × `notte_per`, al più 0,9. Estratto dal seme e dal numero della pratica. Se non arriva, la pratica resta creduta, porta 3: «riferisce «un aereo di linea»: a terra la decisione non cambia», o di notte «in coda, vede le luci e non il tipo: a terra resta l'intruso che aspettavano». Se arriva, la pratica si chiude: «a terra lo credono». Pilota e posto comando sono due menti, con un canale che può perdere il messaggio (`docs/06` §3.3).

### E4.15.4 Le porte per gradino

| Valore (gradini: guerra fredda, crisi, guerra limitata, guerra convenzionale) | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale | Chiave | Natura |
|---|---|---|---|---|---|---|
| Porta 1: cella e campo | 0,5 | 0,5 | 0,5 | 0,5 (nessun civile in aria) | `p_cella`, `p_campo` | PROPOSTA DI GIOCO |
| Porta 2: la pratica creduta | 0,05 | 0,15 | 0,25 | 0 | `[porta_due] p_traccia` | PROPOSTA DI GIOCO: nervi più tesi a ogni gradino |
| Porta 2: l'attesa, tempo e distanza | 900 s, 60 km | 900 s, 60 km | 900 s, 60 km | — | `attesa_s`, `attesa_m` | PROPOSTA DI GIOCO |
| Porta 3: il messaggio che non cambia la decisione, di giorno | 0,05 | 0,15 | 0,25 | 0 | `[porta_tre] p_messaggio` | PROPOSTA DI GIOCO |
| Porta 3: di notte (× 3, al più 0,9) | 0,15 | 0,45 | 0,75 | 0 | `notte_per` | PROPOSTA DI GIOCO |
| Fuori corridoio, al giorno | 0,03 | 0,04 | 0 | 0 | `[fuori_corridoio] p_giorno` | PROPOSTA DI GIOCO: corridoi chiusi in guerra |
| Tensione aggiunta: arma nostra; reagiva a noi; senza nesso | 1,5; 1,0; 0,5 | 1,5; 1,0; 0,5 | 1,5; 1,0; 0,5 | 0 | `[dopo]` | PROPOSTA DI GIOCO |

Il gradino è quello del foglio; senza gradino, dal livello della NATO (pace come guerra fredda, allerta come crisi, guerra come guerra convenzionale).

### E4.15.5 Il nesso, e chi lo sa

Ogni civile colpito è un `CivileColpito`: quando, quale volo (col nome inventato, se la regola del nodo 94 è accesa), con che arma e chi, da chi (`ChiSpara`: noi, difesa NATO, caccia NATO, difese del Patto, caccia del Patto), da quale porta, se è caduto, il nesso e il perché. Lo stesso volo colpito due volte si tiene col caso peggiore. **Il nesso c'è**:

1. se l'arma era nostra;
2. se l'arma era partita contro il Prizrak e la porta 1 l'ha portata sul civile;
3. se la pratica creduta (porta 2) aspettava il Prizrak.

| Parametro | Valore | Unità | Chiave (`[nesso]`) | Natura |
|---|---|---|---|---|
| Finestra del nesso, tempo | 1800 | s | `secondi` | STIMA |
| Finestra del nesso, distanza | 50 000 | m | `metri` | STIMA |

In pratica la porta 2 restringe la finestra ai suoi 900 s e 60 km. Il nesso **lo conosce solo il nostro comando**: le parti non sanno del Prizrak. `caso_civile` dà il caso peggiore del volo (nessuno, senza nesso, reagiva a noi, arma nostra), da cui il giudizio U11 (E5, §E5.3.20).

**Fuori corridoio e ombra.** Il volo fuori corridoio (T8, genere 6 degli eventi di teatro) e la prova «in ombra» (T7) sono nel capitolo E5, §E5.3.20: il primo perché è un evento del giorno, la seconda perché è una prova.

### E4.15.6 Che cosa si misura

`prove_errore_095.cpp` (E5, §E5.7): i numeri del file, ognuno con la sua natura, e la tabella per gradino; la cella d'un radar e il campo d'un cercatore infrarosso, e senza civili nessuno; la porta 1 nel motore delle difese (lo Stinger prende l'aereo di linea nel suo campo; senza civili il volo del missile è quello di prima); la porta 1 nel volo (il nostro R-73 lanciato su un aereo accanto a un aereo di linea prende quello: arma nostra, voto 1 e carriera chiusa); il nesso e le conseguenze nei tre casi; le porte 2 e 3 nel volo, col fuori corridoio forzato; la regola spenta per i nastri di prima. L'impronta del pilota di prova su «Porta aperta» resta **B11DD66B7D36DB3C** (28 776 passi, PARZIALE 3), invariata: è guerra convenzionale, il cielo civile è chiuso, nessun civile è in aria.

**Le porte 2 e 3 nel volo, misurate.** Un aereo militare della NATO di prova fa da intruso atteso, e un volo civile è forzato fuori corridoio. MISURATO: la porta 2 si apre a 1069 s («le dà la sua identità»); decollano i caccia di Holzdorf; a 1807 s il caccia lo vede, dice «un aereo di linea», e la terra non cambia (porta 3). Nessun nesso: il centro aspettava un altro aereo, non il Prizrak. Con la porta 2 chiusa i caccia lo accompagnano finché rientra; con la porta 3 chiusa, «a terra lo credono». Col Prizrak vicino e fuori dal piano, la porta 2 si è aperta su un altro volo civile senza risposta, questa volta col nesso. In nessuna di queste prove, in guerra fredda, un civile è stato colpito: in pace l'ordine di fuoco del Patto non arriva.

**La rarità, misurata** (U10). Nessun tetto: la rarità viene dalle regole dei gradini e si misura con una prova a lotti, molte sortite di prova con semi diversi (un giorno, un'ora, un punto a meno di 40 km dal confine interno, una prua; il Prizrak dritto a 900 m sul suolo, firma vera). La soglia scritta in `docs/10` §1.2, U10: non più di un caso su 500 sortite di prova in guerra fredda (PROPOSTA DI GIOCO). Il risultato: 500 sortite di prova in guerra fredda (8 minuti l'una, dritte a 900 m sul suolo lungo il confine interno, giorno, ora, punto e prua dal seme; nessuna arma sparata dal Prizrak), **nessun aereo civile colpito**: sotto la soglia di U10. In una sortita su 500 la prova «in ombra» (un aereo di linea per 30 s di fila entro 1500 m, con una traccia su un quadro). In crisi, 200 sortite: nessun civile colpito, nessuna porta aperta. Le sortite misurano il mondo da solo, non il giocatore che spara: chi tira su un contatto non identificato ha già fallito (§E5.3.20)

**Che cosa non fa.** La porta 1 delle armi a canna (c'è dalla 0.100.0, §E4.15.7); i caccia della NATO che sparano a una pratica creduta; i voli militari del calendario fra le eco che un'arma prende per errore. Nessun aereo di linea è un bersaglio assegnato, in nessuna missione.

### E4.15.7 La porta 1 delle armi a canna: la linea di tiro (nodo 100, regola `canna_100`)

*Nodo 100, versione 0.100.0. Regola `canna_100` (A1, §A1.3.8): accesa di serie, spenta per i nastri di prima della 0.100.0, non scritta sul nastro; ha bisogno di `errore_095`; nessun tasto né bit nuovo. Progetto: `docs/09` D81, `docs/10` §4.4. Codice: `app/nato_armi.cpp` (`ArmiNato::passo_proietti`), `app/nato.hpp` (`MondoNato::canna`, `controlli_canna`, `passi_civile_canna`), `app/volo_errore.cpp` (`esito_canna_su_civile`; `registra_civile` nomina il volo della coda che è in aria), `app/volo_nato.cpp` e `app/volo_patto.cpp` (l'evento `colpo_proietto` con `terzo`), `app/giudizio.cpp` («porta 1 (la linea di tiro)»). Dati: `data/scenari/errore_095.toml`, sezione `[canna]`.*

**Cosa simula.** Le armi a canna della NATO e del Patto (Gepard, Vulcan, Rh 202, M2, M242, Shilka, ZU-23, e i cannoni dei caccia della reazione: M61A1, SUU-23/A, GSh-23L) non sbagliano con un cercatore: sbagliano con la rosa. Una raffica diretta al Prizrak è fatta di proietti veri della balistica comune (nodo 73), ognuno con l'errore di mira della raffica e la dispersione dell'arma che c'erano già (§E4.5); i colpi che non lo toccano continuano. **Dalla 0.100.0 un colpo tocca anche un volo civile del calendario che sta sulla sua strada**: sulla linea di tiro, dietro o davanti al Prizrak, o nella rosa accanto a lui. **Nessun numero nuovo per la balistica**: la traiettoria, la mira, l'errore e la dispersione sono quelli di sempre; nuovi sono solo la misura del civile e l'esito su di lui, presi dal nostro cannone.

**Come.** A ogni passo, dopo che i proietti sono avanzati:

1. il **riquadro** dei proietti in volo (il più piccolo parallelepipedo che li contiene), allargato di `margine_m`; i civili in aria (gli stessi della porta 1, `civili_cielo_`) che ci stanno dentro sono i soli guardati. Senza civili lì, niente si controlla e niente cambia;
2. per ogni proietto, il segmento del passo nel riferimento del Prizrak (come sempre) e, se il proietto è entro `margine_m` da un civile, nel riferimento del civile: tocca se passa entro `raggio_m` dal suo centro;
3. se un proietto tocca sia il Prizrak sia un civile nello stesso passo, vince **il primo incontrato** lungo il segmento (il punto di minima distanza più vicino all'inizio del passo);
4. il colpo sul civile toglie il proietto e dà l'evento `colpo_proietto` col `terzo` (il civile) e la categoria di chi sparava (un pezzo a terra se il cannone è l'arma d'un sistema; se no un caccia).

Nel motore delle armi **non si estrae niente**. L'esito lo decide il volo (`esito_canna_su_civile`), con un'estrazione `caso_errore(seme della sortita, 0x10A0, civile, numero del colpo su di lui)` che si fa solo quando un colpo lo tocca:

- per colpo, l'aereo **cade** con `p_colpo_esplosivo` se il proietto ha esplosivo (W_aria > 0: HEI da 35 mm del Gepard, OFZT e OFZ da 23 mm, M246, M56A3 e HEI del Rh 202 da 20 mm, M792 da 25 mm), con `p_colpo_esplosivo × fattore_senza_esplosivo` se non ne ha (la palla M33 da 12,7 mm);
- il primo colpo che non basta lo **danneggia**: dichiara l'emergenza e va al campo più vicino dalla sua parte (`CalendarioAereo::danneggiato` con la deviazione, come al nodo 82); i colpi dopo che non bastano non cambiano niente;
- nei fatti della difesa «*chi* con *proietto*: *volo* colpito (o abbattuto), sulla linea di tiro», nel debriefing «Porta 1 (*ora*): *chi*, *proietto*: un colpo della raffica ha preso *volo*, che stava sulla linea di tiro.» una volta, e il civile fra i civili colpiti con la porta 1.

| Parametro | Valore | Unità | Chiave (`[canna]`) | Natura |
|---|---|---|---|---|
| Il civile come una sfera | 7 | m di raggio | `raggio_m` | STIMA: 0,2 volte l'apertura alare (`raggio_aereo` del GSh-301, il corpo e non le estremità) d'un aereo di linea medio di 35 m |
| Un colpo esplosivo a segno lo fa cadere | 0,12 | per colpo | `p_colpo_esplosivo` | STIMA: `p_ofz_grandi` del GSh-301 (data/armi/gsh301.toml) |
| Un colpo senza esplosivo | × 0,5 | — | `fattore_senza_esplosivo` | STIMA: `fattore_perforante` del GSh-301 |
| Il riquadro dei proietti, allargato | 400 | m | `margine_m` | PROPOSTA DI GIOCO (costo): lo stesso margine con cui il motore guarda il Prizrak |

**Il nesso** (§E4.15.5): c'è se la raffica era diretta al Prizrak (la NATO, il Patto contro di noi: «la raffica era diretta a noi e un colpo ha preso un aereo che stava sulla linea di tiro»); non c'è se era il motore del Patto contro un intruso della NATO («la raffica era diretta a un altro aereo: nessun nesso con noi»). Le conseguenze (E5, §E5.3.20) e la scala del dopo sono quelle dei missili; nel debriefing la porta si legge «porta 1 (la linea di tiro)».

**Il comportamento contro il solo Prizrak è identico.** Il riquadro e i controlli sui civili si fanno solo se un civile ci sta; il proietto che non tocca un civile fa ciò che faceva; nel motore nessuna estrazione nuova; l'esito sul civile è una funzione pura del seme che non sposta le altre. Provato bit per bit nel motore da solo (sotto). Cambia il volo soltanto quando un colpo tocca davvero un civile: da lì quel proietto non c'è più, e l'aereo di linea cade o devia.

**Il costo.** Un controllo per proietto e per civile nel riquadro, solo nei passi con proietti in volo e un civile dentro. MISURATO nel motore da solo: un Gepard che spara 20 raffiche (119 colpi a segno sul Prizrak) con un civile 40 m dietro di lui fa 27 166 controlli in 2275 passi (circa 12 per passo); con il civile a 1500 m sotto, fuori dal riquadro, zero. Nella prova a lotti (800 sortite di 8 minuti, sotto) zero: nessuna arma a canna ha sparato.

**Che cosa si misura** (`prove_canna_100.cpp`, E5, §E5.7). (1) I numeri di `[canna]`. (2) **Nel motore delle difese da solo**: un Gepard spara al Prizrak che arriva a 300 m e 150 m/s, coi danni spenti; ogni geometria due volte, regola spenta e accesa, con lo stesso cielo. Senza civili, col civile a 1500 m sotto (fuori dal riquadro: 0 controlli) e col civile 150 m di lato (dentro il riquadro, fuori dalla rosa: 27 994 controlli, nessun colpo): gli stessi eventi bit per bit e la stessa impronta. Col civile 40 m dietro il Prizrak, sulla linea di tiro: 40 colpi su di lui, e i 119 colpi sul Prizrak sono gli stessi agli stessi istanti; col civile 30 m sopra: 12 colpi. (3) **Nel volo**: di notte alle 20 (il civile non vede il Prizrak e non scansa), BLUE MERIDIAN 691, basso a ovest di Francoforte; il Prizrak gli vola 200 m davanti e 60 m sotto; un Gepard di prova 5 km avanti, in autodifesa dopo un colpo a terra vicino. MISURATO: alle 20:00:15 un colpo HEI da 35 mm lo prende sulla linea di tiro («colpito»), un altro lo fa cadere; «Solo il comando lo sa: BLUE MERIDIAN 691 caduto, la difesa aerea della NATO (Gepard di prova) con HEI 35 mm KDA, porta 1 (la linea di tiro). Nesso con noi: …»; il giudizio: reagiva a noi, missione fallita, voto non oltre 2, nessuna carriera chiusa. A regola spenta lo stesso volo, le stesse prime raffiche, nessun civile. (4) Il nesso non riconosciuto (la raffica del Patto contro un intruso): nessuna penalità. (5) La prova a lotti U10 con le armi a canna. (6) «Porta aperta» del pilota di prova: **`E85ECF44DFB52EC6`**, 28 776 passi, PARZIALE 3, 479,6 s, invariata, zero controlli (guerra convenzionale: nessun civile in aria); il nastro a regola accesa come 0.100.0 e spenta come 0.99.0, fedele.

**La rarità con le armi a canna** (U10). Le stesse sortite di prova del nodo 95 (8 minuti, dritte a 900 m sul suolo lungo il confine interno, giorno, ora, punto e prua dal seme, nessuna arma sparata dal Prizrak), contando anche le raffiche della NATO e del Patto e i controlli colpo–civile. MISURATO: **500 sortite in guerra fredda, nessun civile colpito, nessuna raffica**; **200 in crisi, nessun civile colpito, nessuna raffica**; per confronto 100 in guerra limitata, nessuna raffica. Sotto la soglia di U10 (`docs/10` §1.2: non più d'un caso su 500 in guerra fredda), ma **senza mettere alla prova la porta**: in guerra fredda le armi sono ferme, e in crisi le armi a canna della NATO sparano solo per autodifesa e quelle del Patto con un ordine che non arriva (§E4.15.6). La porta 1 delle armi a canna si apre dove le armi a canna sparano: in autodifesa dopo un attacco, in guerra limitata dentro la zona, in guerra convenzionale (dove il cielo civile è chiuso). La rarità di quei casi la decide chi attacca, non il mondo da solo.

**Che cosa non fa.** La «nuvola» delle armi individuali (MG3: una probabilità per passaggio, senza proietti) non tocca i civili. I voli militari del calendario e i caccia della reazione restano fuori, come per i missili. Le porte 2 e 3 per la NATO restano senza fuoco (scortano soltanto). La misura del civile è una sfera sola per ogni aereo di linea, piccolo o grande; il punto in cui un colpo lo tocca non va su una sagoma a componenti come per il Prizrak. Nessun aereo di linea è un bersaglio assegnato, in nessuna missione.

## E4.16 La dispersione dei reparti in crisi, e le reazioni dopo la scoperta (nodo 97, regola `avversario_097`)

*Nodo 97, versione 0.97.0. Regola `avversario_097` (A1, §A1.3.8): accesa di serie, spenta per i nastri di prima della 0.97.0, non scritta sul nastro; nessun tasto né bit nuovo. Il modello completo, le formule e i numeri sono nel capitolo E5, §E5.3.22; qui ciò che tocca le difese. Codice: `app/avversario.{hpp,cpp}`, `app/volo_avversario.cpp`, `app/nato.cpp`. Dati: `data/scenari/avversario_097.toml`.*

- **Chi si sposta, in crisi.** Le batterie I-HAWK lasciano il sito di pace la prima notte della crisi (alle 2, STIMA; la crisi è cominciata 2–6 giorni prima del 17 ottobre, dal seme del teatro) e si mettono a 3–10 km; i reparti mobili di `nato_fulda.toml` (Patriot, Roland, Gepard, Redeye, FK 20, Chaparral, Vulcan, Stinger) stanno la prima notte alla posizione di schieramento dei dati, e dalle notti dopo attorno a lei, a 3–10 km il Patriot e a 1–4 km il corto raggio. Ogni notte ognuno cambia posto con probabilità 0,5 (STIMA, concept 05 §5.3). Il Nike Hercules (siti fissi [M]) e il TPS-43E (stazione fissa in questa ricostruzione) non si spostano. Per l'I-HAWK la base è storica: in tensione la batteria lasciava la posizione permanente, anche ogni notte [M] (dossier 04 §4.2); qui si sposta tutta insieme.
- **Reparti veri.** La difesa si costruisce al posto vero (`aggiorna_avversario` → `crea_difesa`): radar, lanciatori, pezzi e radar d'allarme del reparto stanno lì, e lo schema NATO (§E4.9), la batteria (§E4.3) e il corto raggio li usano da lì. Il posto è uno per tutto il volo. Il comando nostro sa la batteria I-HAWK dove stava all'ora della sua informazione (`scarto_noto`): la differenza vale solo per la carta e la lista dei bersagli, non per chi difende.
- **Le esche** (STIMA) sono solo disegno: i modelli della batteria, senza radar né emissioni, fredde al termico, non colpibili. Nessuna difesa le usa.
- **Dopo che ci ha scoperti** (PROPOSTA DI GIOCO; una prova NATO dal grado 3 alla fine d'un volo di guerra fredda o di crisi, per 7 giorni). In guerra fredda le batterie SAM con `pronta_in_pace = false` (il Nike di Schöneck, il Patriot di Hanau) sono in posizione coi radar accesi (`tutte_pronte`), invece che ferme; in crisi la dispersione passa a 0,85 per notte (STIMA). Lo schema d'ingaggio, i ritardi e le forbici non cambiano.
- **Che cosa non fa.** I radar non cambiano posto durante il volo; la mezza batteria pronta e l'unità che si muove per prima non ci sono; in guerra limitata e convenzionale niente cambia (le batterie spostate in guerra restano quelle della campagna, volume 1, §12.1.2).

## E4.17 Le difese in guerra: scorte in comune, fuoco amico al rientro, l'incursione sulla Sosna (nodo 98, regola `avversario_098`)

*Nodo 98, versione 0.98.0. Regola `avversario_098` (A1, §A1.3.8): accesa di serie, spenta per i nastri di prima della 0.98.0, non scritta sul nastro; nessun tasto né bit nuovo. Il calendario di guerra (chi vola, quando, dove) è nel capitolo E5, §E5.3.23; qui ciò che tocca le difese. Codice: `app/volo_guerra.cpp` (`scorte_in_comune_098`, `rientro_fuori_corridoio_098`, `guerra_passo_098`, `pista_sosna_chiusa`, `righe_guerra`), `app/volo_patto.cpp` (`patto_intruso_passo`, `patto_esito_intruso`). Dati: `data/scenari/avversario_098.toml`. Fonti: visione §4.1 (E6: «al rientro c'è il rischio di fuoco amico»); dossier 05 §2.8 [A] (CIA 1979) e §8.2 (fuoco amico al rientro, fuori corridoio o senza risposta IFF); dossier 32 §5–§8 (la catena, le armi a vista in guerra, §8.5).*

- **Chi le difese del Patto guardano, in guerra.** Il secondo motore del Patto contro un intruso della NATO (§E4.10.7, nodo 84) guarda un aereo alla volta, con la catena di sempre: in guerra, fuoco sugli ignoti fuori dai corridoi. Fino alla 0.97, col teatro in guerra aperta, il calendario non c'era e il motore non aveva nessuno da guardare. Nel cielo di guerra (E5, §E5.3.23) ha i pacchetti, le spazzate e la soppressione della NATO a est del confine. Misurato su «Porta aperta» alle 11:20 col teatro in guerra aperta: i Buk di Mühlhausen, Bad Langensalza e Gotha lanciano sui Tornado di Hassleben, uno è abbattuto alle 11:20:57, gli altri tre rientrano. Esito e prova come al §E4.10.7: per la NATO un aereo abbattuto a est è una prova.
- **Le scorte in comune** (nuovo; `docs/10` §8.1 riga 98). I due motori del Patto, quello che guarda il Prizrak (`patto_`) e quello dell'intruso (`patto_nato_`), hanno gli stessi pezzi nello stesso ordine (quelli dello scenario; il primo ha dopo di loro le armi a vista delle colonne). A ogni passo, ciò che uno ha consumato, missili (pronti più riserva) o colpi, lo perde anche l'altro, **prima dalla riserva**; un pezzo fuori uso nel primo è fuori uso anche nel secondo. Il motore dell'intruso, quando nasce, parte con le scorte che il primo ha in quel momento. Finché il motore dell'intruso non spara, contro il Prizrak niente cambia. Nel volo misurato sopra le scorte sono toccate 14 volte. Nel debriefing: «Scorte in comune: i reparti che hanno sparato agli intrusi hanno avuto meno missili per te.» Fino alla 0.97 le scorte erano separate (§E4.10.7, §E4.10.9). Limite: un intruso alla volta, come dal nodo 84.
- **I caccia del Patto** contro un intruso in guerra hanno l'ordine e le armi vere dalla 0.84.1 (§E4.11.6, D61): MiG-23 con 4 R-60M e il GSh-23L, MiG-21 con 2 R-13M e il GSh-23L. Il carico del MiG-29 (2 R-27R, 4 R-73) è nei dati, ma nessun sito d'allarme ha il MiG-29: Wittstock (33° IAP, MiG-29 dal gennaio 1986 [M]) e il tipo non sono nel calendario, e non si aggiungono qui. R-24 e R-3S non hanno dati; i Mi-24 di confine non hanno armi con dati (razzi S-5, mitragliatrice o cannone). Restano fuori. Nel cielo di guerra i caccia d'allarme ci sono; col cielo chiuso no.
- **Il fuoco amico al rientro** (nuovo; visione §4.1, E6). Un aereo delle ondate del Patto (`[fuoco_amico] ondate`: `ONDATA_1`, `ONDATA_2`) che rientra per il corridoio, la stessa via dell'andata, è nel piano: nessuno gli spara. La catena di un rientro sbagliato:

  ```
  guasto del calendario (Imprevisto::rientro, il 2 %)  →  torna dritto alla base, fuori dal corridoio
  ∧ risponditore guasto: uniforme(seme, SALE_RISPONDITORE, coda) < p_risponditore_guasto (0,05, STIMA; dalla 0.99.0 0,12 col Patto in addestramento, §E4.12.2bis)
  ∧ a est del confine, non colpito, in volo
  →  candidato per il motore dell'intruso; protezione: non NATO, fuori corridoio, fuori finestra (nessuno lo protegge)
  →  la catena di sempre (32 §5–§8): in guerra le armi a vista con la probabilità piena (32 §8.5)
  →  l'esito per distanza di scoppio (§E4.10.7): colpito o abbattuto
  ```

  Il dossier 05 (§8.2) dice «fuori dal corridoio **o** senza risposta IFF»; il gioco chiede le due cose insieme, perché chi rientra dritto col risponditore buono risponde, e chi rientra per il corridoio è nel piano. Il corridoio di 6 km (`corridoio_m`, STIMA) è un numero per il manuale: i gregari volano a 1,5–3 km di lato, e chi rientra per la via ci sta dentro; a decidere il fuori corridoio è il guasto. Sul registro: «FUOCO AMICO: ABBATTUTO …» (o «COLPITO …»); fra i fatti, «… dei nostri, fuori dal corridoio col risponditore muto, abbattuto (fuoco amico)»; nel debriefing: «Fuoco amico al rientro: *n* dei nostri colpiti dalle difese amiche, fuori dal corridoio col risponditore muto, *m* abbattuti.» **Non è una prova per la NATO**: è il prezzo dell'operazione. Misurato imponendo il rientro fuori corridoio e il risponditore muto a tutta la prima ondata alle 5:35 (`prova_rientro_098`): 2 dei nostri colpiti, 1 abbattuto; senza l'imposizione nessuno. Per il Prizrak non cambia niente: il suo rischio al rientro resta il piano della sortita (§E4.10.3), corridoio, finestra, codice.
- **L'incursione sulla Sosna** (nuovo). Una volta al secondo `guerra_passo_098` guarda i voli del pacchetto della Sosna (`[sosna] missioni`: `PACCHETTO_SOSNA`): uno entro `raggio_m` = 3000 m dalla pista (50,810 N 10,840 E, la base della catena del Patto) e sotto `quota_m` = 600 m dal suolo (STIMA) fa un'**incursione**, una per formazione (il nominativo senza le ultime due cifre). La pista resta chiusa per `pista_chiusa_h` = 4 ore se `uniforme(seme ⊕ giorno, SALE_PISTA, coda) < p_pista_chiusa` = 0,23. È la stima della CIA del 1979 rovesciata sul Patto: un attacco a 15 aeroporti avrebbe chiuso 3–4 piste (3,5 su 15 = 0,23), riaperte in 4 ore e riparate in circa 16 (dossier 05 §2.8 [A]); PROPOSTA DI GIOCO. Sul registro «INCURSIONE NATO SULLA SOSNA: GERMAN AIR FORCE 8401. PISTA CHIUSA FINO ALLE 17:28» (o «. LA PISTA RESTA APERTA», o «. LA PISTA ERA GIÀ CHIUSA»); fra gli eventi della missione e i fatti del cielo; nel debriefing «Incursione NATO sulla Sosna alle 13:28 (…): pista chiusa fino alle 17:28.». Le difese attorno alla Sosna (il Kub di Ohrdruf, le Shilka, gli Igla, il Buk di Gotha) ingaggiano i Tornado col motore dell'intruso. Misurato: «Poligono in casa» dalla Sosna alla Sosna alle 13:02 col teatro in guerra aperta, l'incursione alle 13:28:23 col Prizrak in finale a 6 km, un minuto prima del contatto; la pista resta aperta (l'estrazione del seme); RIUSCITA 5.
- **Che cosa la pista chiusa non fa.** L'atterraggio resta possibile: crateri e danni alla pista non ci sono, perché le armi NATO aria-superficie non sono nel lotto del gioco e un modello della pista colpita non c'è. `pista_sosna_chiusa()` dice solo se adesso è chiusa. Per un attacco vero alla Sosna servirebbero (E13): i dati delle armi NATO aria-superficie (BL755, Durandal, JP233, Mk 82, con la loro fonte), un modello dei crateri sulla pista e della riparazione (riaperta in 4 ore, riparata in 16 [A]), la torre che nega l'atterraggio, e un campo di riserva o un tratto d'autostrada (E13: piste d'emergenza, non fatto).
- **Che cosa non fa.** Le difese della NATO contro le ondate del Patto: il motore NATO guarda solo il Prizrak. La soppressione non colpisce i SAM: gli F-4G non lanciano (mancano gli AGM-45 e AGM-88 coi dati). Il disturbo dei Mi-8PPA non c'è (§E4.10.9: «il disturbo amico acceso non c'è come caso»). Più d'un intruso alla volta. A regola spenta, nella sortita che apre la guerra, in guerra fredda e in crisi: il motore di prima, bit per bit.

## E4.18 Le difese NATO contro le ondate, e il fuoco amico «o» (nodo 101, regola `fronte_101`)

*Nodo 101, versione 0.101.0. Regola `fronte_101` (A1, §A1.3.8), solo col cielo di guerra. Codice: `app/volo_fronte.cpp` (`nato_ondate_passo_101`, `esiti_ondata_101`, `esito_ondata_101`, `rientro_101`, `in_comune`), `app/volo_patto.cpp` (`patto_intruso_passo`, `patto_esito_intruso`), `app/traffico_aereo.cpp` (`CalendarioAereo::rientra_dritto`). Dati: `data/scenari/fronte_101.toml` `[ondate]`. Fonti: dossier 30 §8.2; dossier 05 §8.2; dossier 32 §7.3, §8.2, §8.5; dossier 13 §8.5. Per il gioco: volume 1, §10.20.*

- **Chi guardano.** Un secondo motore `ArmiNato` (`nato_ondata_`, seme ⊕ `0x101`) coi reparti di `nato_fulda.toml` (Nike, Patriot, Roland, Chaparral, Gepard, Vulcan, Stinger, Redeye, FK 20-2), allo stesso livello dello schema (in guerra, WEAPONS FREE), con la qualità della NATO. Guarda **un aereo del Patto alla volta**, scelto una volta al secondo fra i voli delle missioni `[ondate] missioni` (`ONDATA_1`, `ONDATA_2`, `SCORTA_PATTO`, `DISTURBO`, `DISTURBO_2`) in volo, a ovest del confine o a est entro `oltre_confine_m` = 10 km (STIMA): si tiene quello che si guarda già, se no il **più dentro**, il più lontano dal confine verso ovest (PROPOSTA DI GIOCO). Quando cambia, ciò che è in volo si autodistrugge (`abbandona`), come per il Patto (§E4.10.7).
- **I caccia.** Quelli della reazione NATO la cui pratica ha quell'aereo come vero (`ReazioneAerea::id_vero_pratica`) sparano con `fuoco_caccia` nel motore delle ondate. Le loro scorte stanno nel motore che le usa (ognuno ha una pratica sola).
- **L'esito** (`esito_ondata_101`). Un missile: per distanza di scoppio contro il raggio della spoletta, come le difese del Patto su un aereo NATO (§E4.10.7): entro `letale_per_raggio` = 0,4 del raggio cade, fino al raggio cade con probabilità che cala (estrazione `uniforme_nato(seme, 0x101E5, n)`), se no è colpito. Un colpo di cannone a segno: colpito. Colpito vuol dire **torna dritto alla sua base** da lì (`CalendarioAereo::rientra_dritto`, lo stesso `abort_militare` d'un guasto): fuori dal corridoio (STIMA). Caduto: `CalendarioAereo::colpito`, i rottami, l'esplosione.
- **Le scorte in comune** (`in_comune`): la regola del nodo 98 (§E4.17) fra `nato_` e `nato_ondata_`, coi pezzi accoppiati **per nome** (il primo motore ha dopo quelli dello scenario le armi di reparto delle colonne). Il motore delle ondate nasce con le scorte che il primo ha in quel momento; un pezzo fuori uso in uno è fuori uso nell'altro.
- **L'I-HAWK** della missione (`DifesaAerea`, §E4.3) guarda solo il Prizrak: non entra. *Dalla 0.102.0 può ingaggiare un aereo della NATO non identificato come amico (§E4.19); quelli del Patto restano fuori dalla sua catena.*
- **Misure** (`prove_fronte_101.cpp`, «Porta aperta» alle 13:42, teatro in guerra aperta). Coi reparti dello scenario: il Patriot di Hanau e il Nike di Lich inseguono la seconda ondata appena entra, il Gepard di Homberg la tiene a 4,8 km e non arriva a sparare, i Redeye la scoprono; nessun lancio. Con un Roland di prova sotto la via (50,90 N 9,80 E): **6 lanci, un Su-24 abbattuto, uno colpito** che rientra dritto, scorte in comune toccate in 488 passi.

**Il fuoco amico al rientro «o»** (dossier 05 §8.2: «se si esce dal corridoio o l'IFF non risponde»). Con `fronte_101` un nostro delle ondate al rientro (`rientro_101`):

```
fuori = (Imprevisto::rientro ∨ Imprevisto::motore) ∧ t ≥ t_imprevisto      un guasto, o un colpo della NATO
muto  = (fuori ∨ dopo il bersaglio) ∧ uniforme(seme, SALE_RISPONDITORE, coda) < p_risponditore_guasto   (la stessa estrazione del nodo 98)
candidato del motore dell'intruso  ⇔  fuori
protezione: nato = falso, corridoio = ¬fuori, finestra = vero, iff_parol = ¬muto
```

La catena decide come per il Prizrak (§E4.10): chi sente il Parol' giusto non lancia (32 §7.3); dentro il corridoio e la finestra nessuno spara (32 §8.2); fuori, le armi a vista decidono con la loro probabilità. Chi è nel corridoio senza IFF non è candidato: è nel piano (dossier 13 §8.5 punto 4a), e non occupa il posto del solo intruso. Misurato alle 5:35, rientro imposto alla prima ondata (`prova_rientro_101`): fuori e muti 2 colpiti; fuori col Parol' 2 colpiti dalle armi a vista e 7 lanci bloccati dal Parol'; dentro e muti nessuno. Il fatto dice com'era: «… dei nostri, fuori dal corridoio, col Parol' che risponde, colpito (fuoco amico)».

**Che cosa non fa.** Più d'un aereo alla volta, contro le ondate come contro i pacchetti. L'I-HAWK contro le ondate. I radar NATO che triangolano il disturbo. A regola spenta, nella sortita che apre la guerra, in guerra fredda, in crisi e in guerra limitata: il motore di prima, bit per bit.

## E4.19 L'identità dalla rete NATO alla batteria (nodo 102, regola `rete_102`)

*Nodo 102, versione 0.102.0. Regola `rete_102` (A1, §A1.3.8): accesa di serie, spenta per i nastri di prima della 0.102.0, non scritta sul nastro. Codice: `app/difesa.{hpp,cpp}` (`identita_dal_centro`, `identita`, `aggiorna_rete`, `stato_armi`, `libera_rete`, `libera_su`, e le parti segnate 0.102 di `aggiorna_centro`, `catena`, `lancia`, `passo`), `nucleo/radar.{hpp,cpp}` (`senza_risposta_vicina(salta)`), `app/quadro_radar.{hpp,cpp}` (`ha_un_piano`), `app/nato.hpp` (`SchemaNato::ostile_dichiarato`), `app/volo_prova.cpp` (`quadri_passo`, `cielo_passo`, `esiti_difesa`). Dati: `data/scenari/slice_fulda.toml` `[rete]`. Fonti: dossier 39 §4, §5, §6 (strada b); 30 §8.1, §8.2; 04 §4, §6.4. Per il giocatore: volume 1, capitolo 10, §10.21.*

**Che cosa dicono le fonti, e che cosa ne prende il motore.**

| Fatto | Confidenza | Nel motore |
|---|---|---|
| La correlazione coi piani di volo la fa il centro (CRC), non la batteria | [A] (dossier 39 §4.2) | la fa `QuadroRadar` del centro NATO (§E4.3.4), com'era; la batteria non correla |
| L'identità scende al battaglione (TSQ-73, TADIL-B) e alla batteria (ATDL-1) | [A] per l'esercito USA del 1984; [M] per MCC e BOC in Germania (39 §4.1) | `identita_dal_centro`, una volta al secondo |
| La rete dati non ha riserva; senza collegamento la batteria va in autonomo e vede solo il proprio IFF | [A] (39 §4.1, §4.3) | `Batteria::collegata`, `aggiorna_rete` |
| WEAPONS FREE: si spara su ciò che non è identificato come amico; TIGHT: solo su un ostile positivo; HOLD: solo autodifesa | [A] (39 §5.1; 30 §8.1) | `stato_armi`, `libera_rete`, `libera_su` |
| La mancata risposta all'IFF non è prova d'ostilità | [A] (39 §5.1) | uno sconosciuto in TIGHT si segue e non s'ingaggia |
| Nei corridoi MRR/LLTR lo stato resta TIGHT | [A] (39 §5.1) | `nel_corridoio`; **nessun corridoio nei dati** (quelli veri non si sono trovati) |
| Nelle MEZ gli amici sono esclusi: è la posizione che identifica | [A] (39 §5.1) | la zona d'ingaggio per chi non è il Prizrak: a ovest del confine interno (`rete_zona`) |

**L'identità al centro.** Una volta al secondo, dopo l'aggiornamento dei quadri, il volo passa a `DifesaAerea` ogni traccia del quadro NATO col suo aereo vero (`TracciaQuadro::id_vero`, che qui fa da numero di traccia sul collegamento):

```
amico al centro  ⇔  la traccia è correlata, o VFR (codice 7000),
                    o è in corso, nata nei primi 60 s del volo, e ha già un piano che la spiega (ha_un_piano)
```

L'ultima riga è per l'inizio del volo: il centro conosceva già chi era in aria prima del decollo del Prizrak (60 s: STIMA, il tempo perché i radar del centro aprano le tracce). Più tracce del quadro per lo stesso aereo (una col codice da un radar, una senza da un altro): basta che una sia amica. Una traccia che il quadro non ha è sconosciuta. Il centro di `DifesaAerea` (§E4.3.9) usa l'identità **subito**: una traccia senza risposta che è amica al centro non lo sveglia e non è il suo bersaglio.

**Il Prizrak preso per un amico col risponditore guasto** (`docs/09` D90 (b), decisione dell'utente del 14/12/2026; dichiarato nella 0.104.0, nessun codice nuovo). Il quadro del centro correla un'eco senza risposta con un volo che ha annunciato il risponditore guasto se l'eco sta entro 15 km dal piano di quel volo (§E4.3.4, dal nodo 49; i 15 km sono STIMA). Se quell'eco è il Prizrak, il centro lo crede quel volo: è «correlato», quindi **amico al centro**, e l'identità d'amico scende alle batterie col ritardo del collegamento come per ogni altra traccia. Una batteria collegata, in WEAPONS FREE, allora non lo ingaggia finché la correlazione tiene; una batteria in autonomo non lo sa (vede solo il proprio IFF, punto 2 qui sotto), e una che ha già lo schema con il Prizrak dichiarato ostile lo tratta da ostile solo se l'identità del centro non dice amico (punto 3 prima del 4). È un errore umano plausibile del 1986: un controllore che aspetta un aereo muto lì dove l'eco compare. Il gioco lo tiene così, per decisione: non c'è una regola che lo tolga. Nei cinque voli misurati alla 0.102.0 non è successo mai (0 s), ma non è escluso: lo provoca un volo del calendario col guasto annunciato che passi entro 15 km dal Prizrak davanti a una batteria.

**Il ritardo del collegamento.** Ogni cambio d'identità al centro arriva alle batterie dopo

```
ritardo = ritardo_s[0] + (ritardo_s[1] − ritardo_s[0]) · U(seme, 0x102D00 + id, numero del cambio)        15–60 s
```

Fino ad allora le batterie hanno l'identità di prima. Un cambio che torna indietro prima d'arrivare non arriva mai (il centro che perde la traccia per qualche secondo). Per le tracce «già note» all'inizio del volo il ritardo è zero.

**L'identità alla batteria** (`identita(batteria, id)`), nell'ordine:

1. una risposta al suo IFF su PAR o CWAR accesi → **amico** (l'interrogatore sta sull'ICC e serve i due radar: dossier 39 §3);
2. senza collegamento → **sconosciuto**;
3. l'identità d'amico arrivata dal centro → **amico**;
4. il Prizrak, se lo schema lo ha dichiarato ostile (`SchemaNato::ostile_dichiarato`: ha attaccato e sono passati i ritardi del §E4.9.1, o in allerta un caccia l'ha identificato a vista) → **ostile**;
5. altrimenti **sconosciuto**.

**Il collegamento** (`aggiorna_rete`, ogni passo, per batteria). Cade per un'interruzione, perché lo tagliano da fuori (`collegamento`, per le prove), o perché il centro non è più attivo (via il bunker o le antenne: §E4.3.9). Le interruzioni sono un processo di Poisson per batteria:

```
t_giu(n) = t_su(n−1) − interruzione_media_s · ln U(seme, 0x102A00 + batteria, 2n)
t_su(n)  = t_giu(n) + durata[0] + (durata[1] − durata[0]) · U(seme, 0x102A00 + batteria, 2n + 1)
```

Uno scenario senza `[centro]` non ha collegamento: le batterie sono in autonomo da sempre, senza fatti nel debriefing.

**In autonomo** la batteria: vede solo il proprio IFF (punto 2); non riceve l'ordine del centro (`punto` falso) e non sa che l'ordine è andato a un'altra (`a_un_altra` falso); il centro non le assegna bersagli; tiene lo stato delle armi dell'istante in cui ha perso il collegamento.

**Lo stato delle armi della batteria** (`stato_armi(batteria, bx, by)`, per un bersaglio in quel punto):

```
senza schema NATO:            FREE se le armi sono libere (§E4.3.14), se no HOLD
armi non ferme (guerra):      FREE
con la zona delle operazioni: FREE se il bersaglio è dentro (§E4.13), se no lo stato dello schema
altrimenti:                   SchemaNato::stato(SAM, t)          t = adesso, o l'istante della perdita del collegamento
dentro un corridoio:          mai più di TIGHT
```

**Chi si ingaggia.**

| Bersaglio | FREE | TIGHT | HOLD |
|---|---|---|---|
| Il Prizrak, batteria collegata, fuori dai corridoi | come prima: `libera` (§E4.9.1), bit per bit | come prima | come prima |
| Il Prizrak, in autonomo | sì | no: l'identificazione d'ostilità non arriva (salvo autodifesa) | no (salvo autodifesa) |
| Il Prizrak, il centro lo dà per amico (sotto) | no | no | no |
| Un altro aereo, amico per la batteria | no: non entra nemmeno fra le tracce da valutare | no | no |
| Un altro aereo, sconosciuto, nella zona d'ingaggio | **sì** | no: seguito | no: seguito |
| Un altro aereo, sconosciuto, fuori dalla zona | no: seguito | no | no |

**La catena con gli altri aerei.** A regola accesa `scoperto` e `scelta` (§E4.3.10) guardano le tracce senza risposta **che non sono amiche per la rete** (`Radar::senza_risposta_vicina(salta)`). L'illuminatore si aggancia anche su un altro aereo, se è la traccia scelta e se è un aereo (un volo del calendario o un caccia: `rete_aerei`); echi falsi, missili e nubi di chaff no, come sempre. Per un altro aereo la distanza dall'illuminatore è la sua, non quella del Prizrak. In Pronta al lancio parte un MIM-23B se `libera_su` lo permette (`MissileHawk::voluto`), guidato finché l'illuminatore lo tiene; lo scoppio vicino dà l'evento `colpito_ingaggiato`, e l'aereo cade entro 8 m o resta danneggiato (come per l'eco sbagliata, §E4.9.6). Un aereo colpito non è più un bersaglio. Se l'identità d'amico arriva dopo, la batteria molla la traccia (`FattoRete::cessato`) e il missile in volo resta senza illuminatore.

**Il guasto annunciato.** Fino alla 0.101 un volo col risponditore guasto era «annunciato» (`BersaglioRadar::annunciato`) e nessuna batteria lo guardava. A regola accesa è annunciato solo chi è del Patto (che resta fuori dalla catena, come prima); il guasto lo sa il centro, che correla per posizione entro 15 km dal piano (§E4.3.4), e lo dice alle batterie.

**Il Prizrak.** Non ha un piano depositato a ovest e non risponde: per il centro NATO è sconosciuto, mai amico. Un caso solo: il quadro correla per posizione un'eco senza risposta col piano d'un volo che ha annunciato il guasto, e se quell'eco è il Prizrak gli dà quel nome (è così dal nodo 49). Allora, dalla 0.102, anche le batterie collegate lo hanno per amico. Misurato nei cinque voli della tabella qui sotto: 0 secondi.

*Parametri (`data/scenari/slice_fulda.toml`, `[rete]`; `DatiRete`)*

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| `ritardo_s` | 15–60 | s | dossier 04 §6.4 («CRC → batteria 15–60 s»), 30 §7 | STIMA |
| `interruzione_media_s` | 28 800 | s | nessuna: la rete non ha riserva [A], quanto spesso cadesse non si è trovato | STIMA senza fonte |
| `interruzione_durata_s` | 60–300 | s | nessuna | STIMA senza fonte |
| `[[rete.corridoio]]` | nessuno | — | i corridoi veri della fascia HAWK del 1986 non si sono trovati (39 §7) | — |
| Tracce «già note» all'inizio | 60 | s | `volo_prova.cpp`, `GIA_NOTE_S` | STIMA |
| Aereo che cade per lo scoppio | ≤ 8 | m | come §E4.9.6 | STIMA |

**Che cosa si misura** (`prove_rete_102.cpp`; la misura con `PRIZRAK_MISURA_102=tutti`).

| Volo col pilota di prova | Regola spenta | Regola accesa |
|---|---|---|
| «Porta aperta», guerra convenzionale | E85ECF44DFB52EC6, 28 776 passi, PARZIALE 3 | **uguale** |
| «Porta aperta» coi danni veri (nodo 74) | ACBFFF20341CA52A, 16 888 passi, MIM-23B a 11 m | **uguale** |
| «Cintura nord», guerra limitata | 8463C393A98E7480, 161 129 passi, PARZIALE 3 | **uguale** |
| «Cintura nord», guerra convenzionale | E19DEB58AD8EB3F9, 161 129 passi, PARZIALE 3 | **uguale** |
| «Lauda», guerra limitata | 24F0D6ED8A9821EF, 43 586 passi, FALLITA 1 | **uguale** |

In nessuno dei cinque un aereo della NATO sta senza risposta davanti a un PAR o a un CWAR di una batteria, e nessun collegamento cade (il seme non ne estrae in quei minuti). Con le interruzioni forzate a una ogni 600 s (`VoloProva::prova_interruzioni`, solo per le prove): «Porta aperta» ha una caduta a 318 s, impronta 742E61975BC63D97, stesso esito e stesso voto; «Lauda» cinque cadute, impronta 956831AEC97A1C8D, stessi lanci e stesso esito.

Sul banco (una batteria, un aereo senza risposta che le va incontro da 30 km, WEAPONS FREE): amico per il centro e collegata, nessun lancio e la batteria resta a riposo; col collegamento tagliato, aggancio, lancio e scoppio sull'aereo; sconosciuto e collegata, lo stesso; in TIGHT e in HOLD, agganciato e nessun lancio; fuori dalla zona o in un corridoio di prova, agganciato e nessun lancio. Il ritardo misurato su una traccia: 25,9 s.

**Che cosa non fa.** I corridoi (mancano i dati). Il collegamento che porta l'identità alla traccia sbagliata. Il battaglione come gradino a parte, con un suo ritardo. Il quadro del centro che perde le tracce dei radar d'una batteria in autonomo (continua a riceverle). La qualità dell'avversario (§E4.12) non sposta il ritardo del collegamento né le interruzioni. Gli aerei del Patto nella catena dell'I-HAWK (contro le ondate lavora il motore del §E4.18). Le difese del nodo 82 (Nike, Patriot, corto raggio) decidono come prima, sul solo Prizrak. La portata strumentale del PAR e l'IFF della batteria, rimandati qui, ci sono dalla correzione 0.102.1 (§E4.14.6).
