# A1 — Il motore: passo fisso, determinismo, interpolazione

*Versione 0.73.0, 8/11/2026; le tabelle del nastro e delle regole (§A1.3.7, §A1.3.8) alla 0.81.0, 10/11/2026 (alla 0.81 nessun bit nuovo sul nastro: liberi 60–63; la regola `aria_aria_081`); alla 0.82.0, 11/11/2026, la regola `nato_082`, ancora senza bit nuovi; alla 0.82.1, lo stesso giorno, la regola `correzioni_0821`, senza bit nuovi; alla 0.83.0, lo stesso giorno, la regola `contromisure_083` e il **bit 60** (il lancio del programma delle contromisure): liberi 61–63; alla 0.84.0, lo stesso giorno, la regola `patto_084`, senza bit nuovi: restano liberi 61–63; alla 0.90.0, 02/12/2026, la regola `rifornimento_090` e il **bit 61** (la leva della sonda), col formato che resta `PRZRPLY9`: liberi 62–63; alla 0.90.1, lo stesso giorno, la regola di compatibilità `rifornimento_0901` e la regola scelta `rifornimento_aiuto` (`r_rifornimento_aiuto` sul nastro), senza bit nuovi; alla 0.92.0, 04/12/2026, la regola `qualita_092`, senza bit nuovi: la qualità della NATO va nel campo «conflitto» che c'era; alla 0.96.0, 04/12/2026, la regola `fascicolo_096`, senza bit nuovi; alla 0.97.0, lo stesso giorno, la regola `avversario_097`, senza bit nuovi; alla 0.98.0, lo stesso giorno, la regola `avversario_098`, senza bit nuovi. Alla 1.6.0, 22/12/2026, il formato `PRZRPLYA`: le azioni al posto dei punti dello schermo (§A1.3.7; capitolo E6, §E6.3.2.1). Riferimenti: visione §10.4 e §15, dossier 09 §1.3, dossier 10 §2.10, tavola 10
(`tools/stile/tavola10_fluidita.py`, descritta in `docs/01_tavole_di_prova.md`). Codice: `engine/nucleo/`,
`engine/app/main.cpp`, `engine/app/replay.*`, `engine/app/regole.*`, `engine/app/scena_replay.cpp`.*

## A1.1 Cosa simula

Prizrak non «disegna un volo»: lo calcola a scatti fissi di 1/60 di secondo, sempre uguali, qualunque sia il calcolatore.
Dagli stessi comandi viene lo stesso volo, fino all'ultimo bit. Su questo poggia il replay del volume 1, capitolo 15:
il file non contiene il volo, ma i comandi, e il gioco lo rifà. Lo schermo, che va al suo ritmo, mostra una via di mezzo
fra gli ultimi due scatti, così il moto è fluido anche se il calcolo procede a gradini.

## A1.2 Stato

| Parte | Stato | Da quando |
|---|---|---|
| Orologio a passo fisso, accumulatore, interpolazione | nel gioco | nodo 1 (3/11/2026) |
| RK4 a sotto-passi di 1/120 s nel modello di volo; `-ffp-contract=off` | nel gioco | nodo 3 (3/11/2026) |
| Nastro dei comandi, punti di controllo dell'impronta, file `.prz` | nel gioco | nodo 8, versione 0.8.0 (4/11/2026) |
| Assi del nastro in singola precisione, uguali in volo e nel replay | nel gioco | nodo 8 |
| Regole del volo sul nastro (`RegoleVolo`) | nel gioco | nodo 47, versione 0.47.0 |
| Regole di compatibilità per i nastri vecchi | nel gioco | dalla 0.49 (traffico) alla 0.73.0 (`balistica_073`) |
| Passo esatto di 1/60 s in tutte le strade; nastri di prima riletti col passo di allora | nel gioco | correzione 0.72.7 |
| Colpi ai sistemi estratti con `hash01` | nel gioco | correzione 0.58.1 |
| Funzioni matematiche proprie, nastri garantiti fra sistemi operativi diversi | concept | dossier 09 §1.3; non deciso |

La scena di replay (vista divina, linea temporale, ripresa) è nel capitolo E6; qui c'è solo il meccanismo.

## A1.3 Il modello

### A1.3.1 Il passo fisso e l'accumulatore

`Orologio` (`engine/nucleo/include/nucleo/orologio.hpp:12–42`) tiene il tempo in **microsecondi interi**. Il ciclo
principale (`engine/app/main.cpp:690` e `:742–744`) fa, a ogni fotogramma:

    A ← A + round(min(Δt_reale, 0,25 s) · c · 10⁶)        (µs)
    n ← ⌊A / P⌋
    se n > N_max:  n ← N_max,  A ← 0                        (il tempo in più si perde)
    altrimenti:    A ← A − n·P
    esegui n passi, ciascuno di 1/60 s esatto;  poi disegna con α = A / P

- **A**: l'accumulatore, il tempo reale non ancora simulato, in µs.
- **P**: il passo contato, round(10⁶/60) = **16.667 µs** interi. Serve solo a contare: la simulazione riceve il passo
  esatto, 1/60 s, quello dato al costruttore (`Orologio::passo()`, `orologio.hpp:34`). Fino alla 0.72.6 `passo()`
  restituiva P, cioè 0,016667 s, e la finestra dava quello alla simulazione (§A1.3.8).
- **Δt_reale**: il tempo trascorso dal fotogramma prima, letto dall'orologio del sistema.
- **c**: la compressione del tempo. Nel gioco vale sempre 1: la compressione non c'è.
- **N_max**: 600 passi.
- **α**: la frazione del passo successivo già trascorsa, fra 0 e 1, che serve al disegno (§A1.3.3).

Il commento nel codice spiega gli interi: in virgola mobile 0,25 − 0,2 + 0,05 non fa 0,1, e prima o poi un passo si
perderebbe o si raddoppierebbe.

**Quanti passi per fotogramma.** Con c = 1 il tetto vero non è N_max ma il taglio a 0,25 s: (250.000 + resto)/16.667
dà al massimo **15 passi**. I 600 servirebbero solo con una compressione oltre 40, che il gioco non ha.

**Se il calcolatore è lento.** Il passo non cambia mai: cambia quanti passi si fanno per fotogramma.
- A 30 fotogrammi al secondo si fanno 2 passi per fotogramma; a 144, uno ogni due o tre fotogrammi.
- Se un fotogramma dura più di 0,25 s, il tempo oltre quel limite non si simula: il gioco **rallenta**, non salta.
- Se un passo costa più di 16,7 ms di calcolo, ogni fotogramma diventa più lungo del tempo che simula. Il tetto di 15
  passi evita che il ritardo cresca senza fine: il volo va al rallentatore.

In nessuno di questi casi il risultato cambia. Lo stesso volo su una macchina lenta dura di più, ma finisce uguale.

Il passo del replay (`ScenaReplay::passo`, `engine/app/scena_replay.cpp:240–274`) usa lo stesso schema un livello più
su. Per le velocità da ¼ a 16 accumula `velocita()` passi del nastro per ogni passo del ciclo. Per l'analisi e la
ricerca rifà passi finché non sono passati 10 ms di calcolo (`BUDGET_MS`), controllando l'orologio ogni 32 passi.
Il tempo di calcolo decide quanti passi si fanno per volta, mai che cosa calcola un passo.

### A1.3.2 Dentro il passo: i sotto-passi

Il passo di 1/60 s si divide dove la fisica è più rapida. Il numero di sotto-passi è fisso, mai adattivo su soglie
continue (dossier 09 §1.3).

**Il volo: RK4 a 1/120 s.** `Aereo::passo` (`engine/nucleo/src/volo.cpp:686–735`, `SOTTOPASSO` alla riga 18):

    n = max(1, round(dt / (1/120 s)))         con dt = 1/60 s: n = 2,  h = dt/n
    per ogni sotto-passo:
      turbolenza, leggi di controllo, motori     (una volta: superfici e spinta costanti nel sotto-passo)
      k₁ = f(s)
      k₂ = f(s + h/2 · k₁)
      k₃ = f(s + h/2 · k₂)
      k₄ = f(s + h · k₃)
      s ← s + h/6 · (k₁ + 2k₂ + 2k₃ + k₄)
      contatto col suolo; quaternione rinormalizzato; massa e inerzie ricalcolate

- **s**: lo stato del corpo rigido, 13 numeri: posizione x, y, z (m); velocità u, v, w in assi corpo (m/s);
  quaternione q₀…q₃; velocità angolari p, q, r (rad/s).
- **f(s)**: le derivate di `Aereo::derivate` (forze, momenti, equazioni del moto: capitolo B1).
- Sono **8 valutazioni** di f per passo, 480 al secondo.

RK4 resta stabile finché |λ·h| < 2,785 per i modi smorzati e ω·h < 2,83 per le oscillazioni (dossier 09 §1.3).
Con h = 1/120 s regge dinamiche fino a circa 330 s⁻¹, più dell'attuatore più rapido del fly-by-wire (λ·h ≈ 0,2–0,3).

**Le armi: RK4 a 1/120 s.** Dalla 0.73 `Balistica::avanza(…, const Ambito&)` (`engine/nucleo/src/armi.cpp:721`) usa
anch'essa RK4, a sotto-passi di 1/120 s (`Ambito::sottopasso`, `armi.hpp:169`), con l'aria e il vento presi all'inizio
di ogni sotto-passo. Per i nastri di prima resta, riga per riga, quella della 0.72 (`armi.cpp:302`): Eulero
semi-implicito a 1/240 s, 4 sotto-passi per passo, prima la velocità e poi la posizione (regola `balistica_073`,
§A1.3.8). Lo descrivono i capitoli D1 e D2.

### A1.3.3 L'interpolazione per il disegno

All'inizio di ogni passo la scena copia lo stato che sta per lasciare: `posa_prec_ = posa_` e
`precedente_ = torretta_` (`VoloProva::passo`, `engine/app/volo_prova.cpp:2100–2102`). Alla fine del passo scrive
la posa nuova (riga 2243). Il disegno (`VoloProva::disegna_vista`, righe 4873–4881) mescola le due:

    X_disegno = X_prec + (X − X_prec) · α                          posizione x, y, z; beccheggio; azimut ed elevazione della torretta
    ψ_disegno = ψ_prec + resto(ψ − ψ_prec, 360°) · α               prua e rollio, per la via più corta

**Che cosa si interpola:** solo la posa del Prizrak (posizione, prua, beccheggio, rollio) e la linea di mira della
torretta. Da quella posa vengono la camera, l'HUD, gli strumenti d'assetto e l'immagine della torretta. Tutto il resto
si disegna com'è all'ultimo passo: gli altri velivoli, le armi in volo, le lancette che non dipendono dalla posa.

**Il ritardo.** Si disegna un istante compreso fra gli ultimi due passi calcolati. L'immagine è quindi indietro di
un passo esatto, **16,7 ms**: è il prezzo della fluidità. La tavola 10 lo mostra a 1/30 s, con un ritardo di 33 ms e lo
schermo a 50 fotogrammi al secondo. Senza interpolazione alcuni stati restano a video 40 ms e altri 20, e il moto
scatta.

**Casi particolari.**
- In pausa α = 1: si vede lo stato vero (`ScenaMissione::disegna`, `engine/app/scena_missione.cpp:1036`).
- Nel replay α' = min(1, A_replay + α · velocità), e vale 1 durante l'analisi e la ricerca
  (`engine/app/scena_replay.cpp:286`).
- A una nuova partenza la posa precedente si pone uguale a quella nuova (`volo_prova.cpp:1650–1651`,
  `volo_prova.hpp:225–226`), per non disegnare uno scivolone dal punto vecchio al nuovo.

**Perché il disegno non tocca la simulazione.** Il disegno viene dopo i passi del fotogramma, mai in mezzo. Legge lo
stato e scrive solo sulla tela, o in strutture sue: cache delle nubi, z-buffer, figurine. Le funzioni che servono a
entrambi sono separate. `Radar::stima`, per esempio, è il calcolo del passaggio senza estrazioni: la bolla di scoperta
la usa, mentre `Radar::valuta` fa la stessa stima ed estrae. Una cosa scritta dal disegno e letta dal passo
renderebbe il volo dipendente dal ritmo dello schermo. La prova «salti avanti e indietro, viste e disegni non cambiano
il volo» (§A1.7) lo controlla.

### A1.3.4 Il virgola mobile

**FMA spenta.** `engine/CMakeLists.txt:21–24` compila tutto con `-ffp-contract=off` (GCC e Clang). Un'espressione
a·b + c fatta con due istruzioni arrotonda due volte: prima il prodotto, poi la somma. L'istruzione FMA (*fused
multiply-add*) la fa in una, con un solo arrotondamento. Il risultato è più preciso, ma **diverso nell'ultimo bit**.
Il compilatore può fondere da sé le operazioni dove la macchina ha l'FMA. Succede di norma sui processori ARM a 64 bit,
dove l'FMA c'è sempre, e sugli x86 compilati con `-march` moderni. Col flag le operazioni restano separate ovunque. Il dossier 09 §1.3 lo
chiede [A].

**Gli altri accorgimenti.**

| Accorgimento | Dove | Perché |
|---|---|---|
| Niente `-ffast-math` | `engine/CMakeLists.txt` (assente), build `RelWithDebInfo` | il compilatore non riordina le somme né sostituisce le divisioni: l'ordine delle operazioni è quello scritto |
| Somme in ordine fisso | i vettori di radar, voli e bersagli si scorrono per indice | (a + b) + c e a + (b + c) differiscono nell'ultimo bit |
| `double` a 64 bit sull'x86-64 | architettura | le operazioni SSE2 arrotondano ogni risultato a 64 bit; le vecchie FPU x87 a 80 bit davano numeri diversi secondo il registro |
| Accumulatore in µs interi | `orologio.hpp:20` | il numero di passi non dipende da arrotondamenti |
| Tempo dai passi, non da somme di dt | per esempio `passi_ / 60.0` in `volo_prova.cpp` | una somma di 1/60 accumula errore; un intero diviso no |
| Assi del nastro in `float` anche in volo | `RegistroComandi::puliti` (`replay.cpp:244–258`) | il volo vero usa già il numero che il file conserva esatto (§A1.3.7) |
| Funzioni trascendenti (sin, cos, exp, log, atan2, sqrt) | la libreria matematica del sistema | **nessun accorgimento**: §A1.6 |
| Thread solo nel disegno | `resa_terreno.cpp` (fasce di righe disgiunte), `immagine.cpp` (filtri) | la simulazione gira in un solo filo; il disegno in parallelo legge lo stato e non lo scrive, quindi l'ordine dei thread non conta |

### A1.3.5 Il caso deterministico

Nessun numero casuale viene dall'orologio o da `<random>`: le distribuzioni della libreria standard cambiano da un
compilatore all'altro. Ci sono due famiglie di generatori.

**Il generatore sequenziale: `Casuale`** (`engine/nucleo/include/nucleo/casuale.hpp`). È xoshiro256**: quattro
parole da 64 bit di stato, riempite dal seme con splitmix64. Il seme di serie è 0x765. L'uscita è
x = rotl(s₁·5, 7)·9, e `uniforme()` = (x ≫ 11)·2⁻⁵³, in [0, 1). Lo usano la turbolenza di Dryden (`Turbolenza::gauss`,
con Box-Muller, `volo.cpp:797`), che estrae a ogni sotto-passo, e il terreno procedurale. Va bene solo dove l'ordine
delle chiamate è fisso per costruzione.

**I generatori a contatore.** Danno lo stesso numero per la stessa chiave, in qualunque ordine si chiedano. Sono tutti
un rimescolamento di splitmix64 (moltiplica per 0xBF58476D1CE4E5B9, poi per 0x94D049BB133111EB, con gli xor-shift)
applicato al seme combinato con la chiave. Il risultato è (z ≫ 11)·2⁻⁵³.

| Funzione | Chiave | Dove | Uso |
|---|---|---|---|
| `uniforme(seme, a, b, c)` | radar, bersaglio, numero della scansione | `engine/nucleo/src/radar.cpp:40` | la scoperta a ogni passaggio del fascio (`Radar::valuta`, riga 519), l'errore della battuta, i falsi echi |
| `hash01(a, b, c)` | sistema o zona, canale, numero del colpo | `engine/app/sistemi.cpp:122`, `engine/nucleo/src/struttura.cpp:55` | che cosa fa ogni colpo a motori e serbatoi; soglie di struttura e pompaggi |
| `estrai(seme, a, b)` | ora, canale | `engine/app/meteo.cpp:12` | il tempo del teatro |
| `scarto(seme, a, b)` | bersaglio, conteggio | `engine/app/difesa.cpp:32` | soglie della difesa |
| `SistemiAereo::estrai()`, `Avionica::estrai()` | un contatore che cresce a ogni chiamata | `engine/app/sistemi.cpp:67`, `engine/app/avionica.cpp:65` | quale sistema prende una scheggia, quale serbatoio, riaccensione; guasti dell'avionica |

`hash01` taglia il risultato a [10⁻¹², 1 − 10⁻¹²], perché −ln u resti finito.

**Perché i colpi usano `hash01` e non `estrai`.** `estrai()` restituisce il k-esimo numero di una fila. L'esito di
un colpo dipende allora da quante estrazioni ha fatto prima chiunque altro su quella fila. Basta aggiungere un'estrazione
in un punto qualsiasi (una regola nuova sui serbatoi) o cambiare l'ordine di due colpi, e tutti i numeri dopo
cambiano. `hash01(motore 1, canale 10, terzo colpo)` dà invece sempre lo stesso numero a quel colpo su quel motore.
Le altre estrazioni non lo toccano. Dalla 0.58.1, con i motori a stadi, gli effetti di ogni colpo vengono da `hash01`
(`sistemi.cpp:171–234`). La scelta del sistema colpito e del serbatoio resta su `estrai()` (`sistemi.cpp:115`, `:214`),
come il ramo di prima, che i nastri vecchi rifanno.

**Gli eventi «a rischio cumulato».** Struttura, pompaggi e soglie della difesa non estraggono a ogni passo. Ogni
processo ha un solo numero u, e l'evento scatta quando il rischio accumulato lo raggiunge:

    H(t) = ∫ λ(τ) dτ ≥ −ln u

- **λ**: il tasso dell'evento, in s⁻¹, che cambia col carico, la temperatura, la velocità.
- **u**: il numero di `hash01`, fra 0 e 1.

La probabilità che accada entro t è 1 − e^(−H): la stessa di un'estrazione per passo, ma senza estrazioni. Il
risultato non dipende né dal passo né dall'ordine. Esempio fatto a mano: con u = 0,5 l'evento scatta a H = 0,693.

**I semi.** Tutti vengono dal seme dello scenario, `seme = 1986` in `data/scenari/slice_fulda.toml:6`
(`DifesaAerea::seme()`), combinato con una costante per sistema: per esempio `^ 0x7E4B01E7` per la turbolenza
(`volo_tempo.cpp:78`). Il meteo ha il suo, `data/scenari/meteo.toml:4`, che vale pure 1986. Dalla 0.72.6 il seme
dell'avionica mescola anche il punto e l'ora di partenza, il numero della sortita e la macchina (`volo_prova.cpp:1613–1622`),
dietro la regola `correzioni_072`. Il seme della difesa va nell'intestazione del nastro.

### A1.3.6 L'impronta della scena

L'impronta è un numero di 64 bit che riassume lo stato della simulazione. Due voli con la stessa impronta sono, con
probabilità altissima, lo stesso volo bit per bit.

**Come si calcola.**
- `Aereo::impronta` (`volo.cpp:792`) parte da una costante e, per ognuno di 16 numeri (x, y, z, u, v, w, q₀…q₃, p, q, r,
  carburante, giri, equilibratore), fa h ← (h xor bit del double) · 1.099.511.628.211. È lo schema FNV-1a, applicato
  ai **bit** dei numeri, non ai loro valori stampati: basta una differenza nell'ultimo bit per cambiarla. Con la
  turbolenza accesa entra anche la raffica w.
- `VoloProva::impronta` (`volo_prova.cpp:2393–2405`) mette insieme con xor l'aereo, la torretta, il numero dei passi,
  la difesa, le colonne, le strutture colpite, l'avionica, i sistemi, la configurazione, l'autenticazione, la
  struttura, le KAB rimaste e i danni. Poi mescola allo stesso modo bombe in volo, piano di rotta, punto successivo,
  radar civili e centri di controllo.
- `ScenaMissione::impronta` (`scena_missione.cpp:901`) aggiunge la fase della missione e il modo in cui è finita.

**La neutralità.** Un sottosistema nuovo, a riposo, contribuisce zero e ha impronta 0. Per esempio: tutto dentro
(configurazione), nessuna zona colpita (struttura), nessun colpo (sistemi), che con `0u` non cambiano lo xor. Così si
aggiunge una parte senza cambiare l'impronta dei voli in cui non entra in gioco. Le prove «nemmeno un bit» lo
controllano (§A1.7).

**Ogni quanti passi.** Ogni **600 passi** (10 s) la scena scrive l'impronta sul nastro
(`RegistroComandi::PASSI_CONTROLLO`, `engine/app/replay.hpp:17`; `scena_missione.cpp:945`). A fine volo scrive
l'impronta finale. All'apertura del replay l'analisi rifà il volo e confronta ogni punto di controllo
(`ScenaReplay::un_passo`, `scena_replay.cpp:104–112`). Il primo che non torna dà l'ora della divergenza. Alla fine
confronta l'impronta finale (riga 123).

**L'impronta del pilota di prova.** Il pilota di prova (`engine/app/pilota_prova.hpp`) vola «Porta aperta» da solo:
segue la rotta, attacca, sgancia, rientra. `prizrak --istantanea-debriefing <file.bmp>` lo fa volare senza finestra e
stampa i passi e l'impronta della scena a fine missione (`main.cpp:89`). Dalla 0.74.0 vola con «non ti abbattono»
(`PilotaProva::regole`, decisione dell'utente dell'8/11/2026). Dalla 0.76.0, col carico vero e col vento di «Porta aperta»:

> **6A78DFAAD2A08B30**, 28.776 passi (7 min 59,6 s), esito parziale, voto 3 (dalla 0.102.1, invariata fino alla 0.104.1; dalla 0.98.2 alla 0.102.0
> **E85ECF44DFB52EC6**, fino alla 0.98.1 **B11DD66B7D36DB3C**, con gli stessi passi, esito e voto).

È il campanello della simulazione: ogni lavoro che non deve cambiare il volo si chiude controllando che sia rimasta
quella. Quando cambia, il README del motore dice perché.

| Versione | Impronta | Passi | Perché è cambiata |
|---|---|---|---|
| nodo 7 | `E546…` | — | — |
| nodo 8 (0.8.0) | `7BE8…` | — | assi analogici in `float` anche in volo; stesso esito e voto |
| 0.12–0.14 | `8C4496D0C03C20DA` | 25.477 | — |
| 0.15.0 | `F9FD5B531FD129D2` | 25.484 | nuova fisica della bomba e finestra di SGANCIO; i nastri vecchi non sono più fedeli |
| 0.15.1 | `103DE8D784660134` | 25.483 | il pilota passa sopra la rampa |
| 0.16 | `1C735B63B76A986B` | 25.480 | la turbolenza col vento di 4 m/s di «Porta aperta» |
| 0.17–0.24 | `94BFBC936D9BF817` | 25.479 | il teatro 3×3: l'origine della griglia cambia gli arrotondamenti della quota |
| 0.25–0.26 | `6629B53109D248BE` | 25.479 | l'ordine del centro di controllo arriva alla batteria |
| 0.27–0.42 | `5ADB2C01DDD0865A` | 25.479 | cinque elementi in più nella difesa |
| 0.43–0.48 | `21310ECDE2A25405` | 25.479 | la bomba toglie altri pezzi della batteria |
| 0.49 / 0.50 / 0.51 / 0.52 | `254FA3ED5B1DB2E4` / `57150A3D8045AE5F` / `F5ACF45433836DBB` / `242DC677BDC6BAD8` | 25.479 | tracce dei voli civili e militari nella difesa, quadri, controllori |
| 0.53–0.69 | `544F89B58F72AB35` | 25.479 | — |
| 0.70–0.71 | `9627A97E61C7E08A` | 26.515 | l'ultimo punto, U, spostato 6 km dentro il confine: rotta più lunga |
| 0.72.0–0.72.7 | `104F47F961AB2EEA` | 26.515 | «Porta aperta» è di guerra, e i due E-3 di guerra lo tengono in traccia |
| 0.73.0–0.73.1 | `E31E14DB4DDD1603` | 26.521 | la balistica comune: eiettore a 4 m/s, KAB di 534 kg, RK4 e aria del giorno. Sgancio con scarto +240 m invece di +175, bomba a 0 m dal punto invece di 1, rientro oltre U 6 passi dopo |
| 0.74.0 | `CFDB6DAE5E08FE1B` | 30.544 | effetti e danno unificati (capitolo E1): il MIM-23B a 11 m incendia il motore 1, che esplode; il pilota vola con «non ti abbattono» e rientra su un motore. Coi danni veri il volo finisce FALLITO (prova a parte) |
| 0.75.0 | `44FBA7ECE91E8C71` | 33.203 | il carico vero (1470,8 kg invece di 1391) e l'aereo 534 kg più leggero dopo lo sgancio; il pilota di prova, ritoccato (in picchiata dopo lo sgancio al più 20° d'inclinazione), rientra: PARZIALE, voto 3, 553,4 s |
| 0.76.0–0.77.1 | **`B11DD66B7D36DB3C`** | 28.776 | il vento in «Porta aperta»: il consenso lo conosce come lo misura il Doppler. Sgancio a 223 m con scarto +12 m, KAB a 0 m dal punto; l'HPI A è distrutto prima che arrivi il primo MIM-23B, niente schegge al motore 1, rientro più corto: PARZIALE, voto 3, 479,6 s. Le guidate (0.77.0) e le correzioni 0.76.1 e 0.77.1 non la cambiano; resta fino alla 0.98.1 |
| 0.98.2 | **`E85ECF44DFB52EC6`** | 28.776 | la quota del modo C a est (regola `modo_c_0982`, decisione dell'utente del 04/12/2026): i radar del Patto non ricevono più la quota del modo C da chi al loro interrogatore non risponde. Una traccia doppia dell'aereo di linea CLIPPER 711 (BLUE MERIDIAN 711) sul quadro di ZGS, senza quota, non è più «lo stesso aereo» e resta ignota dal 205,5 s: la reazione del Patto prepara una coppia che resta in attesa. Il volo del Prizrak è identico: PARZIALE, voto 3, 479,6 s |
| 0.99.0 | **`E85ECF44DFB52EC6`** | 28.776 | invariata: le forbici con fonte nella qualità del Patto (regola `forbici_099`) non toccano «Porta aperta», dove il Patto è di linea. PARZIALE, voto 3, 479,6 s |
| 0.101.0 | **`E85ECF44DFB52EC6`** | 28.776 | invariata: l'operazione aerea di fronte (regola `fronte_101`) vale solo col teatro già in guerra aperta, e «Porta aperta» è la sortita che apre la guerra. PARZIALE, voto 3, 479,6 s |
| 0.101.1 | **`E85ECF44DFB52EC6`** | 28.776 | invariata: Cottbus col secondario sovietico e il modo C a ovest solo da chi risponde (regola `radar_01011`) non toccano i quadri di «Porta aperta», e l'eiettore per peso (`eiettore_01011`) lascia la KAB-500L a 4,0 m/s. La portata del secondario, che la cambiava, è rimandata, in attesa di una ricerca (E4, §E4.14.5). PARZIALE, voto 3, 479,6 s |
| 0.100.0 | **`E85ECF44DFB52EC6`** | 28.776 | invariata: la porta 1 delle armi a canna (regola `canna_100`) guarda solo i voli civili in aria, e in «Porta aperta», guerra convenzionale, non ce n'è nessuno (zero controlli). PARZIALE, voto 3, 479,6 s |
| 0.102.0 | **`E85ECF44DFB52EC6`** | 28.776 | invariata: l'identità dalla rete NATO alla batteria (regola `rete_102`). Per la NATO il Prizrak non è mai un amico, in «Porta aperta» nessun aereo della NATO sta senza risposta davanti a una batteria e nessun collegamento cade: la catena fa quello che faceva. Uguali, a regola accesa e spenta, anche «Cintura nord» in guerra limitata e convenzionale, «Lauda» e il volo del nodo 74 coi danni veri (E4, §E4.19). PARZIALE, voto 3, 479,6 s |
| 0.102.1 | **`6A78DFAAD2A08B30`** | 28.776 | la portata strumentale dei radar e il secondario entro la portata dell'interrogatore, con l'IFF della batteria I-HAWK (regola `portata_01012`, la patch della 0.101.2), e il controllore civile che riconosce il volo noto con la risposta persa (regola `controllore_01021`; `docs/09` D90 (a), decisione dell'utente dell'11/12/2026). Cambiano i quadri: il PAR non vede oltre i 100 km del suo schermo e i radar lontani non ricevono le risposte. Il volo del Prizrak ha gli stessi fatti (il lancio da A1 a 184,9 s, la KAB sul punto a 192,4 s): PARZIALE, voto 3, 479,6 s. A regole spente torna E85ECF44DFB52EC6; con la sola `controllore_01021` anche. Nessun volo intero cambia esito (E4, §E4.14.6) |
| 0.102.2 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: la pratica dei caccia d'allarme che riprende la traccia rinata dopo la fusione con un volo che risponde (regola `allarme_01022`, `docs/09` D91). In «Porta aperta» nessuna pratica perde la sua traccia così. Invariati anche il volo del nodo 74 coi danni veri, «Cintura nord» in guerra limitata e convenzionale e «Lauda»; il nastro rigiocato come 0.102.0 non diverge. PARZIALE, voto 3, 479,6 s (E4, §E4.14.7) |
| 0.104.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: «Cavalleria a terra» (regola `sickels_104`): i reparti dichiarati da un foglio, l'obiettivo dei velivoli a terra, i mezzi militari del mondo che non contano fra i civili. «Porta aperta» non dichiara reparti né velivoli e la sua bomba non tocca mezzi militari del mondo: stessi passi, esito, voto e tempo, a regola accesa e spenta |
| 1.1.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: il fotoregistratore ФКП (regola `fkp_105`) non tocca il volo e non entra nell'impronta. Il pilota di prova ne usa 351 fotogrammi (332 automatici, 19 in raffica allo sgancio); con `K` premuto tre volte, una delle quali tenuto 4,5 s, 358, e l'impronta è la stessa. Il nastro rigiocato come 1.0.0 e 0.104.1 non diverge |
| 1.2.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: il contenitore «Rakurs» (regola `rakurs_106`) c'è solo se è nel carico, e il carico di serie non lo porta. Col Rakurs nella B1 di «Porta aperta» il volo è un altro (750 kg al posto di una KAB, le finestrelle nella firma; il pilota di prova non attacca con una KAB sola): 17.267 passi, `36C1A736E69F075C`, FALLITA; i fotogrammi, le strisce e le righe ELINT uguali nel replay |
| 1.3.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: il fascicolo del bersaglio (regola `fascicolo_107`) non tocca il volo e non entra nell'impronta. Invariata anche con la pagina FASC, tre criteri spuntati e due dichiarazioni e con l'assistenza «nome automatico» spenta; il nastro rigiocato come 1.2.0 non diverge |
| 1.4.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: il rientro, il tavolo luminoso e il valore dell'informazione (regola `tavolo_108`) stanno dopo il volo e fuori dall'impronta; i campi nuovi degli oggetti dei fotogrammi sono dati. Invariata anche dopo il rientro fatto coi tasti, dieci secondi al tavolo e il ritorno dal debriefing; il nastro rigiocato come 1.3.0 non diverge |
| 1.5.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: le missioni di ricognizione (regola `ricognizione_109`) hanno il loro foglio; il mondo della missione è vuoto per «Porta aperta», e il giudizio della ricognizione sta fuori dall'impronta. Invariata a regola accesa e spenta |
| 1.5.1 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: la correzione della ricognizione (regola `correzione_151`) cambia ciò che dice il fascicolo, la sua foto, le letture del ФКП e il briefing, non il volo. Invariata a regola accesa e spenta |
| 1.6.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: sul nastro vanno le azioni al posto dei punti dello schermo (formato `PRZRPLYA`, nodo 110); la simulazione riceve gli stessi numeri di prima, e il pilota di prova non clicca |
| 1.6.1 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: solo disegno (il tratteggio del SAU, le frazioni, il piede del debriefing; `docs/09` D94 e D95) |
| 1.7.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: la misura della tela, la focale e i rettangoli delle schermate vengono da un posto solo (nodo 111); la focale è lo stesso `double`, quindi la linea del casco non cambia |
| 1.8.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: la tela è 960 × 540 (nodo 112). L'unico punto in cui lo schermo entra nel volo è la linea del casco (regola `tela_960`), e il pilota di prova non usa il casco |
| 1.9.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: il libretto (nodo 117) legge il volo e non lo tocca. Provata con la raccolta accesa e spenta |
| 1.10.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: gli obiettivi (nodo 118) si valutano dalle righe del libretto, a volo finito. Nessuna regola nuova |
| 1.11.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: sei viste ricomposte per tutta la tela (nodo 113). Solo disegno e posto dei comandi. Nessuna regola nuova |
| 1.12.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: i fogli prima del volo ricomposti per tutta la tela (nodo 114), il calendario oltre novembre (D106). Nessuna regola nuova |
| 1.13.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: i fogli dopo il volo, l'editor, la vista divina e il banco di prova ricomposti per tutta la tela (nodo 115). Solo disegno. Nessuna regola nuova |
| 1.14.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: il quaderno del pilota (nodo 120) legge i libretti; cartoncini, pausa e segno in volo leggono i fatti e disegnano. Provata col quaderno aperto e mai aperto, col segno acceso e spento. Nessuna regola nuova |
| 1.15.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: la telemetria nel quaderno (nodo 121) si raccoglie guardando il volo, e si scrive a volo finito. Provata col `.tel` scritto, non scritto, non raccolto e con la cartella in sola lettura. Nessuna regola nuova |
| 1.16.0 | **`6A78DFAAD2A08B30`** | 28.776 | invariata, a regola `lotti_122` spenta e accesa: il mondo a lotti (nodo 122) aggiunge oggetti a Eichhof, lontano dalla rotta, e la loro presenza non consuma numeri casuali del volo |
| 1.16.1 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: la campagna che continua fra le versioni (D118) tocca solo `teatro.txt` e la scheda degli ordini |
| 0.104.1 | **`6A78DFAAD2A08B30`** | 28.776 | invariata: i piccoli difetti della rilettura (regola `d93_01041`, `docs/09` D93). La sigla dell'SPO-15 e la Beryoza spenta sono disegno e suono; il generatore della sezione A cade con il suo HPI, sotto la stessa KAB. Invariati anche «Cavalleria a terra», il nodo 74 coi danni veri, «Cintura nord» nei due gradini e «Lauda»; il nastro rigiocato come 0.104.0 non diverge |

Alla 0.72.6, lo stesso volo col passo che la finestra dava allora, 16.667 µs, finiva con `49B27DFDB89A8891`: è il nastro
`v0.72.6_finestra.prz` della §A1.3.8.

Fra il nodo 8 e la 0.12, e dove la tabella ha un trattino, il README non dà il valore. Il nastro di «Porta aperta» della
regia (`data/regia/porta_aperta.prz`) è proprio quel volo alla 0.67.0: impronta finale 544F89B58F72AB35, 25.478 passi
di nastro. Sono uno meno della scena, perché il passo col tasto `Invio` del briefing non è un passo di volo.

**Quale prova la controlla.** Dalla 0.88.1 anche le prove automatiche contengono il valore: `prove_correzione_0881.cpp`,
`prove_correzione_0882.cpp` e `prove_controllore_01021.cpp` controllano 6A78DFAAD2A08B30 (dalla 0.102.1); `prove_modo_c_0982.cpp`, `prove_radar_01011.cpp`, `prove_rete_102.cpp`
e le prove delle regole dalla 0.99 alla 0.101 volano con `portata_01012` spenta e controllano E85ECF44DFB52EC6 (dalla 0.98.2 alla 0.102.0); le prove delle regole
dalla 0.95 alla 0.98 (`prove_errore_095.cpp`, `prove_fascicolo_096.cpp`, `prove_avversario_097.cpp`, `prove_avversario_098.cpp`)
volano con `modo_c_0982` spenta e controllano B11DD66B7D36DB3C, perché rigiocano il nastro come versioni di prima. Si
controlla anche a mano con `--istantanea-debriefing`. Le prove automatiche controllano la cosa più generale: il volo del pilota, registrato e
rigiocato, dà la stessa impronta, lo stesso voto e lo stesso nastro byte per byte (`prove_replay.cpp`, «la missione
intera rigiocata dal file dà lo stesso volo»).

### A1.3.7 Il nastro dei comandi

`RegistroComandi` (`engine/app/replay.hpp`, `replay.cpp`) registra a ogni passo di volo i comandi **come li usa la
simulazione**, non i dispositivi:
- gli assi analogici (cloche, pedaliera, manetta) convertiti in `float` a 32 bit **prima** di darli al volo
  (`RegistroComandi::puliti`). Il file li conserva esatti, quindi il volo vero e il replay vedono lo stesso numero;
- il brandeggio **finale**, già quantizzato da `Brandeggio::quantizza` (`engine/nucleo/src/brandeggio.cpp:64–67`) a
  1/4096 di campo al secondo per la velocità e 1/65536 di campo per il passo. Un volo fatto col mouse si rivede uguale
  con altre regolazioni e altri dispositivi (concept 02 §4.5);
- i tasti, come fronti o come «tenuto»: le rampe della cloche da tastiera sono nel passo, quindi sul nastro basta la
  direzione;
- le **azioni** dell'interfaccia (*dalla 1.6.0*, nodo 110): che cosa vuol dire un clic, un trascinamento o la rotella, non il punto dello schermo; fino
  alla 1.5.1 erano coordinate della tela di allora, 640×480 (capitolo E6, §E6.3.2.1);
- i tasti degli MFD, la vista scelta e il punto `punta` (tre `double` esatti).

In memoria e nel file si scrive un passo **solo se cambia** qualcosa: un cambio vale fino al successivo
(`RegistroComandi::aggiungi`, `replay.cpp:260–265`; `al_passo` lo cerca per bisezione).

**Il formato** (in fondo a `replay.cpp`, righe 431–439; numeri little endian, interi varint a 7 bit per byte,
quelli con segno in zigzag):

| Parte | Contenuto |
|---|---|
| Magia | `PRZRPLYA` (dalla 1.6.0; la tabella sotto dice che cosa aggiunge ogni formato) |
| Intestazione | versione del motore, nome della missione; impronta dei dati, seme, impronta finale (u64); fine, esito, voto (u8); passi (u32) |
| Piano | i punti al decollo: nome, x, y, tempo (`double`), id |
| Stato del teatro | testo, fino a 1 MiB; vuoto per un teatro intatto |
| Regole | testo `r_chiave=valore`, fino a 4096 byte; vuoto se sono quelle vere |
| File della missione | testo, fino a 256 KiB; solo per le missioni che non sono del gioco |
| Controlli | n impronte u64, una ogni 600 passi: il loro numero deve essere esattamente passi/600 |
| Cambi | per ogni cambio: passi dal precedente; i bit (0–61 alla 0.90) di tasti e di «che cosa segue» (0–52 fino alla 0.74; 59 il getto, dalla 0.75; 60 il lancio delle contromisure, dalla 0.83; 53–58 dalla 0.76 (dalla 0.79 il grilletto unico di joystick e gamepad si risolve prima del nastro in grilletto, bit 53, o sgancio: nessun bit nuovo, liberi 60–63): grilletto, primo scatto, brandeggio al cursore dell'HUD, modo vicino, griglia, IFF; 61 la leva della sonda, dalla 0.90; 62 lo scatto del ФКП tenuto, dalla 1.1.0; libero 63). Dalla 0.78 il bit 55 vale anche per il brandeggio che va all'anello del casco: a chi va lo dice il modo; poi le parti segnate: direzioni (1 byte), brandeggio (4 zigzag), assi (`float`), azione del clic, tasto dell'MFD, vista, punta, azione della carta trascinata (dalla 1.6.0; prima il punto e lo spostamento in pixel) |

Il caricamento controlla ogni campo e rifiuta con la causa, mai a metà: file tagliato, bit sconosciuti, missione con un
nome che uscirebbe da `data/missioni`, più di 24 ore di passi, byte in più in fondo.

**Le versioni del formato.**

| Magia | Da | Che cosa aggiunge | Come si legge oggi |
|---|---|---|---|
| `PRZRPLY1`, `2` | nodi 8 e 9 | il nastro; il piano del briefing | rifiutati |
| `PRZRPLY3` | nodo 27 | lo stato del teatro | regole vere, più `r_traffico_aereo=0`, `r_traffico_militare=0`, `r_caccia=0` |
| `PRZRPLY4` | nodo 47 | le regole | più `r_traffico_aereo=0`, `r_traffico_militare=0`, `r_caccia=0` |
| `PRZRPLY5` | nodo 49 | — (il traffico entra nei radar) | più `r_traffico_militare=0`, `r_caccia=0` |
| `PRZRPLY6` | nodo 53 | — (i militari in pace) | com'è |
| `PRZRPLY7` | 0.70 | il file della missione | com'è, col carico fisso di allora e l'interfaccia di serie |
| `PRZRPLY8` | nodo 75 (0.75) | il carico di missione e l'interfaccia scelti al decollo, in testo | com'è |
| `PRZRPLY9` | nodo 85 (0.85) | il gradino di conflitto scelto per il volo, come chiave (`guerra_limitata`); al più 64 byte. Dalla 0.92.0, nello stesso campo e senza cambiare formato, dopo la chiave «;avversario=<chiave>» se la qualità della NATO non è di linea (E5, §E5.3.17) | com'è. Un «8» non l'ha, e si rivede a regola `conflitto_085` spenta; uno senza «;avversario=» si rivede di linea |
| `PRZRPLYA` | nodo 110 (1.6.0) | le azioni dell'interfaccia al posto dei punti della tela, e la versione di cui il volo segue le regole (vuota, salvo in un volo ripreso da un nastro di prima) | com'è. Fino al «9» i punti si traducono con la geometria di allora, `GeometriaNastro640`, coi limiti 640 e 480 fissi (E6, §E6.3.2.1) |

Le righe aggiunte le scrive il lettore (`replay.cpp:378–379`), perché quei voli sono stati volati così.

**Dentro e fuori dal nastro.**

| Sul nastro | Fuori dal nastro |
|---|---|
| i comandi puliti di ogni passo di volo | gli stati: mai |
| il brandeggio finale quantizzato | i dispositivi e le loro regolazioni (fondo scala, conteggi, curve) |
| l'impronta dei dati (`impronta_dati`), non i dati | `Invio`, la ripartenza, la pausa e i passi in pausa, che non esistono |
| il seme, il piano, lo stato del teatro, le regole non standard | la lampada della cabina, la visiera, gli aiuti, la pagina delle opzioni |
| il file della missione, se non è del gioco | le opzioni di grafica, immagine, suono, musica e voci |
| un'impronta ogni 600 passi e quella finale | il passo dt: 1/60 s per tutti dalla 0.72.7; per un nastro di prima lo sceglie l'analisi (§A1.3.8) |

`impronta_dati` (`replay.cpp:405–429`) è un FNV-1a sui nomi e sui byte di tutti i file di `aerei`, `armi`, `danni`,
`missioni`, `modelli`, `radar`, `scenari`, `sensori`, `siti`, `terreno`, `luoghi`, e dalla 0.73.1 `mondo`, `carta` e
`traffico_aereo` (14 cartelle, `replay.cpp`, `CARTELLE`), in ordine alfabetico. Dalla 1.16.0 i lotti (`mondo/lotti`) non contano:
un nastro vede solo quelli fino alla sua versione (E3, §E3.3.9.1). Se differisce,
il replay scrive ALTRI DATI (volume 1, §15.6). I tasti (`comandi`) non contano: alla 0.90.0 la riga nuova di `comandi.toml`
(`Alt+S`) non tocca l'impronta, che cambia per `firma.toml`, `prizrak.toml`, `militari.toml` e il modello della cisterna.

### A1.3.8 Le regole del volo e la compatibilità dei nastri

`RegoleVolo` (`engine/app/regole.hpp:11–51`, `regole.cpp`) raccoglie quel che il giocatore può cambiare della
simulazione (volume 1, capitolo 2, §2.10). Di serie sono quelle vere. Valgono dal decollo dopo e, se non sono di serie,
vanno sul nastro come testo (`in_testo`, `da_testo`). Il debriefing scrive REGOLE NON STANDARD con `differenze()`; dalla 1.6.1 (`avviso()`) tace se quella è vuota, come per un nastro di prima, che ha spente solo le regole di compatibilità. Un
valore che il lettore non capisce, o fuori dal campo, resta di serie.

Accanto ci sono le **regole di compatibilità**. Ogni comportamento nuovo che cambierebbe un volo vecchio si mette
dietro una regola. Il volo nuovo l'ha accesa; il replay la spegne se il nastro viene da una versione di prima
(`ScenaReplay::ScenaReplay`, `scena_replay.cpp`). Le regole dalla 0.59 in poi non si scrivono sul nastro:
la versione del nastro basta a deciderle.

**Le regole sul nastro** (chiave `r_…`; tra parentesi il campo ammesso):

| Campo | Chiave | Di serie | Compatibilità | Effetto |
|---|---|---|---|---|
| `spinta`, `resistenza` | `r_spinta`, `r_resistenza` | 1 (0,1–3) | — | moltiplicano spinta e resistenza vere |
| `consumo` | `r_consumo` | 1 (0–5) | — | moltiplica il consumo; 0 non consuma |
| `nz_max` | `r_nz_max` | 7 g (2–15) | — | limite di g del fly-by-wire |
| `alfa_max` | `r_alfa_max` | 24° (5–60) | — | limite d'incidenza del fly-by-wire |
| `danni` | `r_danni` | 0 (0, 1, 2) | — | 0 veri, 1 non ti abbattono, 2 nessun danno |
| `schianto` | `r_schianto` | sì | — | urto col suolo e con gli ostacoli |
| `fine_al_punto` | `r_fine_al_punto` | no | — | la missione finisce all'ultimo punto invece che fermi in pista |
| `fisiologia` | `r_fisiologia` | 0 (0, 1, 2) | **2** per i nastri < 0.59.1 | il corpo del pilota: vero, solo la vista, spento |
| `partenza_in_volo` | `r_partenza_in_volo` | no | **sì** per i nastri < 0.59 | si parte già in aria |
| `motori_stadi` | `r_motori_stadi` | sì | **no** per i nastri < 0.58.1 | motori, olio e serbatoi a stadi (dossier 27) |
| `struttura` | `r_struttura` | 0 (0, 1, 2) | **2** per i nastri < 0.58 | realistica, indulgente, indistruttibile |
| `resistenza_struttura`, `fatica`, `velocita_cricche`, `margine_flutter` | `r_res_struttura` (0,5–3), `r_fatica` (0–100), `r_cricche` (0–10), `r_flutter` (0,5–3) | 1 | — | la regolazione fine della struttura |
| `guasti_avionica` | `r_guasti_avionica` | sì | — | guasti dell'avionica |
| `vento`, `ghiaccio`, `appannamento`, `scie`, `temporali` | `r_vento` … `r_temporali` | sì | — | i fenomeni del tempo |
| `turbolenza` | `r_turbolenza` | 1 (0–5) | — | moltiplica la turbolenza |
| `firma` | `r_firma` | 1 (0,01–100) | — | moltiplica la firma radar |
| `allerta` | `r_allerta` | 1 (0,1–20) | — | moltiplica il tempo con cui la batteria si mette in allerta |
| `altri_siti` | `r_altri_siti` | no | — | accende le altre batterie del teatro |
| `traffico` | `r_traffico` | 1 (0–5) | — | il traffico sulle strade |
| `traffico_aereo` | `r_traffico_aereo` | 1 (0–3) | **0** per i nastri `3` e `4` (fino alla 0.48) | i voli civili |
| `imprevisti` | `r_imprevisti` | 1 (0–100) | — | moltiplica guasti e sinistri del traffico |
| `traffico_militare` | `r_traffico_militare` | 1 (0–3) | **0** per i nastri `3`, `4`, `5` (fino alla 0.52) | i voli militari |
| `caccia` | `r_caccia` | sì | **no** per i nastri `3`, `4`, `5` | chi si alza per una traccia sconosciuta |
| `fuoco_fronte`, `strade_interrotte` | `r_fuoco_fronte`, `r_strade_interrotte` | sì | — | il fuoco sul fronte; le strade interrotte dalle bombe |
| `rifornimento_aiuto` | `r_rifornimento_aiuto` | no | — (un nastro senza la riga vale «no») | *dalla 0.90.1*: il contatto col cestello «indulgente», raggio di presa doppio e forbice di chiusura 0,4–3,5 m/s invece di 0,7–2,5 (capitolo E5, §E5.3.16; volume 1, capitolo 16, §16.16). PROPOSTA DI GIOCO (R6-A); `differenze()` scrive «CONTATTO COL CESTELLO INDULGENTE» |

**Le regole solo di compatibilità** (non sul nastro, di serie accese, spente dalla versione del nastro):

| Campo | Spenta per i nastri | Effetto quando è accesa |
|---|---|---|
| `struttura = 2`, `motori_stadi`, `fisiologia = 2`, `partenza_in_volo` + `ruote` | vedi sopra | (le prime tre stanno anche sul nastro; qui il replay le impone ai nastri che non le avevano) |
| `ruote` | < 0.59 | il suolo regge le ruote |
| `ammaraggio` | < 0.66 | l'acqua si può toccare |
| `carrello_lungo` | < 0.70 | la gamba del dossier, 2,33 m; spenta 2,0 m |
| `awacs` | < 0.72 | l'E-3 col suo radar |
| `comandi_cabina` | < 0.72.4 | POT.RID, REG., il modo del calcolatore e la sequenza dei serbatoi collegati |
| `correzioni_072` | < 0.72.6 | luci di navigazione viste dai civili, radar veri degli F-4 (in `militari.toml` resta `radar_fino_alla_0_72_5`), deriva dal seme della sortita, RSBN che emette |
| `correzioni_0727` | < 0.72.7 | per ogni configurazione della firma vale la prima riga che contiene la direzione (capitolo C3) |
| `balistica_073` | < 0.73 | il motore balistico comune: RK4 a 1/120 s, aria e vento del meteo, eiettore delle bombe a 4 m/s invece di 6, tetti, acqua, spolette, KAB di 534 kg (capitoli D1 e D2); spenta, la balistica della 0.72 (`regole.hpp:30`, `scena_replay.cpp:94`) |
| `effetti_074` | < 0.74 | effetti e danno unificati: schegge sulle sagome a componenti, nube del combustibile-aria, incendiarie, fuoco, secondarie, KAB di 145 kg di TNT (capitoli D2 ed E1) |
| `carico_075` | < 0.75 | il carico di missione: masse, baricentro e inerzie delle baie, serbatoio di baia, cartucce, getto d'emergenza, interfaccia al decollo; spenta, il carico fisso di 1391 kg con due KAB-500L |
| `aggancio_076` | < 0.76 | la catena d'aggancio, il cursore e l'aggancio dall'HUD, la pagina ARMA, ВПУ, ВОЗД.–ЗЕМЛЯ, il grilletto a due scatti e lo sportello in AUTO, ПР e ОТВ, la voce, lo sgancio armato delle bombe libere e frenate, il vento misurato nel consenso; col vento in «Porta aperta» (`vento_dal_076` della missione) |
| `guidate_077` | < 0.77 | le guidate aria-superficie: Kh-29T, KAB-500Kr, KAB-1500L, Kh-58, codici laser, localizzatore e modo ПРГ, le resistenze tarate (spenta, `cd_prima_della_077` dei file delle armi) |
| `correzioni_0771` | < 0.77.1 | il cursore dell'HUD si ferma a −11,5°, dentro il vetro, invece che a −18° |
| `sensori_078` | < 0.78 | i sensori passivi aria-aria: firma infrarossa degli aerei, IRST, modi ВС, ОПТ, ШЛЕМ e Фи0, anello del casco, lista aria e pagina ВОЗД., interrogazione IFF che emette; spenta, `` ` `` e `/` dicono «NON COLLEGATO» e la leva IRST pure (capitolo C4, §C4.3.9) |
| `cannone_079` | < 0.79 | il cannone GSh-301: raffiche nei tre modi, calore, acqua, pausa, autoaccensione e usura, proietti nel mondo coi loro effetti, mira fatta volando il proietto del gioco, sportello con resistenza e guasti, rinculo (`Aereo::forza_esterna`), vampata e rumore, prove; spenta, il grilletto apre lo sportello e dice «NON COLLEGATO» (volume 1, §9.15; §D1.3.9) |
| `radar_080` | < 0.80 | il radar aria-aria sul modello dell'N010: scoperta a barre ОБЗ e СНП, РНП, АТК, settori e potenza ridotta, l'emissione ascoltata da terra e dagli avvisatori degli aerei, la sorgente «Р» della mira del cannone, i passaggi IRST ↔ radar e casco → radar, il comando PUL, l'IFF PERICOLO, il radar come apparato | PUL e IFF PERICOLO dicono «NON COLLEGATO», come la 0.79; nessun radar, nessun menu del radar sulla pagina ВОЗД. |
| `correzioni_0801` | < 0.80.1 | la prova dell'ascoltatore che ha sentito il radar di bordo sale al grado 6 quando i secondi in aggancio bastano (prima restava al 5: una chiave vale una volta sola); i comandi sull'unità dell'HUD rispondono al clic (prima lì non c'era niente). Il riordino dell'HUD e la pagina RCS sono solo disegno, senza regola |
| `aria_aria_081` | < 0.81 | i missili aria-aria (capitolo D3): R-27R dall'eiettore AKU-470, R-73 e R-60M dal trapezio a rotaia (finzione dichiarata), il cercatore che aggancia prima del lancio, le zone di lancio misurate col missile del gioco, ПР e ОТВ, l'illuminazione, l'esito sull'aereo, rottami e missile fra le prove; il bersaglio designato unico (`designato()`); la scansione del radar riferita all'orizzonte (`ComandoRadar::stabilizzato`). Spenta: i missili dicono «NON ANCORA COLLEGATA», `designato()` è quello di terra, il radar segue l'asse, come alla 0.80 |
| `nato_082` | < 0.82 | armi e reazione NATO (capitolo E4, §E4.9): lo schema pace / allerta / guerra del dossier 30 §8.2 (PROPOSTA DI GIOCO) con l'autodifesa immediata del sito attaccato e gli altri a WEAPONS TIGHT coi ritardi (per l'I-HAWK al posto dei 20 s per tutte); Nike Hercules e Patriot; il corto raggio e le armi di reparto delle colonne; le armi vere dei caccia NATO, il loro avvisatore radar e la reazione al missile visto; i radar che tacciono contro la Kh-58; l'illuminatore dell'HAWK che prende l'eco sbagliata; il carro immobilizzato; gli aerei colpiti che cadono, rientrano o deviano; l'eco del missile e la fiamma fra le prove; il debriefing che dice chi ha sparato e con quale permesso. Spenta: caccia, difese e colonne fanno quello che facevano alla 0.81. Nessun bit nuovo sul nastro |
| `correzioni_0821` | < 0.82.1 | la guida da terra dei caccia tiene la coppia in aria sulla traccia quando il quadro radar la perde e la ritrova con un altro numero, nata quando la vecchia è sparita ed entro 8 km da dove quella sarebbe (più 100 m per secondo passato): prima la pratica moriva dopo 300 s, la coppia rientrava e ne decollava un'altra da un'altra base; una velocità di traccia sopra i 1200 m/s non si insegue (si tiene quella di prima); nel debriefing due lanci dell'I-HAWK nello stesso passo hanno ognuno il suo lanciatore. I dati ritarati degli AIM e del Redeye non sono dietro la regola: nessun nastro di riferimento contiene un lancio NATO nuovo |
| `contromisure_083` | < 0.83 | le contromisure (capitolo D4): bengala e chaff come oggetti del mondo, il cercatore infrarosso sul baricentro d'intensità con le tre classi, la nube di chaff nella cella dei radar (anche di quelli in inseguimento), il disturbatore e chi punta il disturbo, l'avvisatore di lancio, i programmi e il tasto (bit 60), le contromisure dei caccia NATO, chi le vede fra le prove; la velocità minima di guida dei missili e il soffio con la durata (D56). Spenta: chaff e bengala scalano le cartucce, PROGR. e DISTURBO dicono NON COLLEGATO. Il Patriot a 108 kN (0.83.0) è un dato, non sta dietro la regola |
| `pannelli_0831` | < 0.83.1 | i comandi dei pannelli stanno dove li mette il riordino delle scritte (volume 1, §2.9.1): un clic sta sul nastro come punto dello schermo, e coi nastri di prima cade sul comando che stava lì allora (`Cockpit::elementi_0830`, `Cockpit::comando_sotto` in `grafica/src/cockpit.cpp`; `volo_mfd.cpp`, il clic). Solo i clic: il disegno è quello di adesso |
| `patto_084` | < 0.84 | difese e armi amiche, URSS e RDT (capitolo E4, §E4.10): i reparti del 1986 di `patto_fulda.toml` sul motore dei reparti del nodo 82, con Buk, Kub, Osa, Krug, S-75, Strela-10, Strela-2M, Strela-3, Igla-1, Shilka e ZU-23-2 a traiettoria vera; la catena del Patto al posto dello schema NATO (PROPOSTA DI GIOCO: chi sente il Parol' giusto non lancia, dentro il piano della sortita nessuno spara, in pace il fuoco lo ordina solo Wünsdorf, in crisi l'ordine della divisione, in guerra il fuoco sugli ignoti, le armi a vista con la probabilità del dossier 32 §8.5); la RDT che chiede e Wünsdorf che risponde; la zona della base e la finestra oraria nel piano, e l'autenticazione che chiede il codice a chi è fuori dal piano; i caccia del Patto che dopo razzi e raffica ricevono l'ordine e usano R-60M, R-13M e GSh-23L; le stesse difese contro un aereo NATO oltre il confine; la riga del fuoco amico nel debriefing. Vuole accesa anche `nato_082`. Spenta: i quattro SAM di `militari.toml` con un tempo e un esito, e il caccia che dopo razzi e raffica estrae un colpo, come alla 0.83. Non è scritta sul nastro (la spegne `scena_replay.cpp` per i nastri di versione più bassa); nessun bit nuovo: liberi 61–63 |
| `segnali_0841` | < 0.84.1 | i segnali d'intercettazione (capitolo E4, §E4.11): le tre fasi dei caccia delle due parti, la serie 1, la guida al campo, la serie 3, la serie 2; il dondolio del Prizrak come risposta e non come riconoscimento; «non posso», «emergenza» e «campo inadatto»; il visto e capito; la raffica davanti al muso al posto dei razzi; il caccia col solo contatto radar; i caccia del Patto contro un intruso; il caso inverso; il verbale. Vuole `patto_084`. Spenta: la scorta e il rollio d'ala della 0.84.0 (tre inversioni, 3 km, sette su dieci). Nessun bit sul nastro: i gesti sono i comandi di sempre |
| `segnali_0842` | < 0.84.2 | i segnali d'intercettazione, ciò che mancava (capitolo E4, §E4.11.10): il dondolio riconosciuto con due inversioni vere, a ritmo, attorno alle ali in piano e senza cambio di prua; le luci con la mediana degli intervalli, e ogni gruppo di luci conta; la riga in cabina; chi segue senza rispondere riferito com'è, e la terra ci mette il doppio; il tasto della radio che risponde su 121,5; la serie 1 fatta dal Prizrak; di notte il faro secondo la visibilità e il tentativo in coda a tempo; la velocità minima dei caccia e i circuiti a ippodromo; il codice accettato che richiama subito i caccia; gli elicotteri del Patto fuori da 121,5; «UN CACCIA CI HA VISTO» solo se si vede; Köthen sulla pista disegnata. Vuole `segnali_0841`. Spenta: come la 0.84.1. Nessun bit sul nastro |
| `radio_0843` | < 0.84.3 | la radio di soccorso sul pannello (capitolo E4, §E4.11.10): la leva SOCCORSO a tre posizioni e un clic che gira fra le tre; il tasto 5 delle manette che parla su 121,5 solo e sempre con la leva su trasmissione, con MAYDAY in ogni caso che non sia WILCO o CAN NOT; la frase pronta e le righe corte dei segnali sull'HUD. Spenta: la leva a due posizioni e il tasto che risponde su 121,5 solo con un intercettore accanto |
| `conflitto_085` | < 0.85.0 | il gradino di conflitto (capitolo E5, §E5.3.10): `guerra`, il pavimento di tensione, la guerra aperta del volo e il livello dato allo schema NATO e alla catena del Patto vengono dal gradino scelto, che sta nell'intestazione del nastro; le cinque missioni d'attacco che erano «in pace» sono di guerra limitata o convenzionale. Con la stessa regola, ed è solo disegno: gli avvisi dell'HUD su una o due righe corte scritte apposta (`app/avvisi_hud.cpp`). A regola spenta il foglio si legge come alla 0.84.3 (`guerra` e `[forze] tensione`), quelle cinque volano in pace, e gli avvisi vanno a capo da sé come allora |
| `caccia_0850` | < 0.85.0 | una pratica, una coppia (capitolo E4, §E4.9.4): la traccia che il quadro perde e ritrova con un altro numero si riconosce anche dall'ultimo punto visto, entro 8 km più ciò che un aereo può aver volato nel frattempo (la velocità della traccia tenuta fra 100 e 300 m/s, STIMA), e non solo tirando dritta l'ultima velocità. A regola spenta, con un bersaglio in virata, la pratica moriva, la coppia appena decollata rientrava e ne partiva un'altra |
| `voto_086` | < 0.86.0 | il voto e le regole nostre per gradino (capitolo E5, §E5.3.11): le penalità cambiano col gradino e portano il nome della regola violata, il passaggio di gradino per colpa nostra vale voto 1 (in guerra limitata porta il teatro alla guerra aperta), in crisi la tensione aggiunta pesa una volta e mezza, il debriefing mostra il coefficiente della sortita, il carico di serie in guerra fredda e in crisi non ha armi. **Il voto è fuori dall'impronta**: la regola non tocca il volo, salvo il carico di serie (che il nastro porta scritto) | il voto della 0.85 (in guerra limitata quello della guerra aperta), il carico dell'ordine a ogni gradino |
| `compiti_087` | < 0.87.0 | i compiti senza bombe (capitolo E5, §E5.3.12): la sezione `[compiti]` del foglio coi tratti di misura, presenza e transito giudicati dal giudice degli esercizi; i tratti validi al posto dei bersagli distrutti; i divieti dell'ordine che fanno fallire (sconfinamento, caccia dell'altra parte in aria, una foto); la tabella delle distanze di scoperta nel debriefing e le frasi della stazione; il piano della sortita che copre tutta la rotta; la scheda degli ordini che si apre sulla situazione più bassa; l'autodifesa contro il solo fuoco dell'avversario (D67). Vuole `voto_086` e `conflitto_085`, e non vale in addestramento. Una missione di prima è identica bit per bit a regola accesa e spenta (provato): ciò che la missione chiede al volo sono letture, e toccano il volo soltanto la frase della stazione nel registro e la larghezza del piano, che hanno solo le missioni coi compiti. Nessun bit sul nastro: il formato resta `PRZRPLY9`. Spenta: nessun compito (un foglio coi compiti vola senza, e la scheda non lo offre), la scheda si apre come alla 0.86, per l'autodifesa conta chiunque abbia sparato |
| `eventi_088` | < 0.88.0 | gli ordini in volo e gli eventi di teatro (capitolo E5, §E5.3.13): il comando che parla al pilota per radio sul canale 20 (richiamo, attesa, «proseguire») con l'autentica della carta del giorno, e il tasto della radio che risponde; la regola «Obbedienza» nel giudizio; il generatore di eventi (annullamento, falso allarme, allarme generale), funzione pura del seme, della data e del numero della sortita; la lampada della torre che annulla in testata pista; il reparto di copertura della Sosna nel calendario e la finestra di copertura in forma ridotta; le righe a matita sull'ordine. Vuole i compiti della 0.87 e il voto della 0.86, e non vale in addestramento. **Gli eventi non stanno sul nastro: si rigenerano**; la regola non è scritta sul nastro (la spegne `scena_replay.cpp` per i nastri di versione più bassa); nessun bit nuovo, il formato resta `PRZRPLY9`. Ordini, frasi e fatti sono fuori dall'impronta; «Porta aperta» e «Poligono in casa» sono identiche bit per bit a regola accesa e spenta col calendario di prima (provato). Spenta: nessun ordine, nessun evento, nessun reparto di copertura, la lampada com'era, il calendario della 0.87 volo per volo. La correzione D68 di «Poligono in casa» e le misure `baie_aperte` e `torretta_fuori` non stanno dietro la regola: sono dati |
| `correzione_0882` | < 0.88.2 | l'urto contro il suolo o contro un ostacolo del mondo scritto nel registro di bordo e negli eventi della missione, col nome dell'ostacolo, e il debriefing che dice «contro un ostacolo» invece di «contro il terreno» (capitolo E5, §E5.7; volume 1, §12.5). È solo testo. Spenta: il registro d'allora, che taceva |
| `zona_base_0883` | < 0.88.3 | la zona della base del piano della sortita larga quanto la korobochka della Sosna (capitolo E4, §E4.10, `[catena] zona_base_m`, 20 km): spenta, i 12 km di prima (`DatiCatena::ZONA_BASE_PRIMA_0883_M`) |
| `firma_089` | < 0.89.0 | la firma messa alla prova (capitolo E5, §E5.3.14): il piano spento per ordine (`[compiti] fuori_piano`: fra l'ingresso e l'uscita della prova corridoio, finestra, zona della base e vie sicure non proteggono, la catena del Patto lavora come contro un ignoto, e la parola d'ordine è la resa; `Protezione::piano_spento`, solo testo); il giudizio a tre esiti «Prova della difesa»; il compito «non essere visto» sulle battute che il volo ha già; l'evento «aereo leggero smarrito» (genere 4, con la sua serie: gli eventi di prima non cambiano) con gli elicotteri di Nohra nel calendario, dopo tutti gli altri voli, e l'attesa e il rientro ordinati dal comando; il rientro dentro la zona della base che non conta come allontanarsi. Vuole `eventi_088`, e non vale in addestramento. **Non è scritta sul nastro** (la spegne `scena_replay.cpp` per i nastri di versione più bassa); nessun bit nuovo, il formato resta `PRZRPLY9`. «Porta aperta» e «Poligono in casa» sono identiche bit per bit a regola accesa e spenta, col calendario di prima (provato). Spenta: nessun piano spento, nessun evento nuovo, il calendario e il giudizio della 0.88.3 |
| `correzione_0891` | < 0.89.1 | la riga dei tratti del sommario del debriefing che dice perché non sono tutti validi quando la sortita è stata richiamata o annullata dal comando e chiusa obbedendo (capitolo E5, §E5.3.15): «Tratti validi 0 su 1 (richiamata).»; lo stesso sulla riga delle bombe, se ci sta; il titolo del sommario che sta in 35 lettere («missione » si toglie se non ci sta). È solo testo: spenta, le righe di prima |
| `rifornimento_090` | < 0.90.0 | il rifornimento in volo, prima metà (capitolo E5, §E5.3.16; B2, §B2.3.10; C3): la sonda del Prizrak con lo sportello, la leva SONDA (POMPE E SEQUENZA), il tasto `Alt+S` (**bit 61**, `B_SONDA`: un bit libero, il formato resta `PRZRPLY9`) e il pulsante FARO SONDA (LUCI), i tempi con l'idraulica, i limiti di 700 e 800 km/h, l'usura dal seme della sortita, la resistenza nel `ContributoAero` del passo, la configurazione `sonda_fuori` della firma accesa già a sportello aperto, il faro nelle luci di bordo per la difesa; i serbatoi che si riempiono alla stessa frazione col tetto della capacità (`SistemiAereo::rifornisci`), e la chiusura del difetto del carburante che sale fuori dal riempimento; la cisterna Su-24M con l'UPAZ di Brand nel calendario quando un foglio dichiara `[rifornimento]`, la zona riservata fra 2000 e 6000 m, la virata fino a 35° dei voli vivi per lei; vicino a lei l'urto per volumi invece del cilindro, e niente «quasi incontro», scia sentita né avvistamento. **Non è scritta sul nastro** (la spegne `scena_replay.cpp` per i nastri di versione più bassa). «Porta aperta» è identica bit per bit a regola accesa e spenta (provato per 180 s col pilota di prova); l'impronta del pilota di prova è invariata. Spenta: la sonda non esce e i due comandi non si disegnano né rispondono (stanno in posti che erano vuoti), nessuna cisterna, l'urto a cilindro per tutti, i serbatoi e il calendario della 0.89.1 |
| `rifornimento_0901` | < 0.90.1 | il rifornimento in volo, seconda metà (capitolo E5, §E5.3.16, «La correzione 0.90.1»; B2, §B2.3.10): il tubo e il cestello dell'UPAZ come oggetti col loro stato (l'equilibrio dai numeri NASA, l'oscillatore spinto dalla turbolenza col seme suo, dall'onda di prua del Prizrak e dalla corrente dietro il contenitore), il tamburo, l'operatore, il contatto con la tabella delle chiusure, il travaso a 1600 l/min, il distacco, la spia «СЦЕПКА» e il totalizzatore del travaso, le tre luci del contenitore, la cisterna che vola rispetto all'aria col vento e segue la strada del suo piano, le misure e le fini nuove degli esercizi. Ha bisogno di `rifornimento_090`. **Non è scritta sul nastro** (la spegne `scena_replay.cpp` per i nastri di versione più bassa); nessun bit nuovo, il formato resta `PRZRPLY9`. L'impronta del cestello è zero senza la cisterna d'un foglio: «Porta aperta» è identica bit per bit a regola accesa e spenta (provato). Spenta: la cisterna vola senza tubo, come alla 0.90.0 |
| `rifornimento_091` | < 0.91.0 | il rifornimento in volo, secondo nodo (capitolo E5, §E5.3.16, «Il nodo 91»; C3): l'appuntamento come ordine in volo autenticato (conferma, sposta, cambia quota, annulla), che non chiede risposta, legato ai guasti della cisterna (il genere 5 degli eventi, con la sua serie); la radio del rifornimento (le frasi scelte dal gioco col tasto 5, i posti d'ascolto NATO entro 150 km dal confine, la prova di grado 4); la notte (le luci minime della cisterna, le sue luci per gli osservatori); i guasti della cisterna e i contatti sbagliati (cestello strappato sulla sonda con la configurazione `cestello_sonda`, punta spezzata, cherosene sul parabrezza e nella presa, urti del cestello sul muso); `[partenza] carburante_kg`; le misure `carburante`, `radio`, `contatti_sbagliati`, `kg_sortita`; l'esercizio «non giudicato»; es17 ed es18; la variante di guerra. Ha bisogno di `rifornimento_090` e `rifornimento_0901`. **Non è scritta sul nastro** (la spegne `scena_replay.cpp` per i nastri di versione più bassa); nessun tasto né bit nuovo, il formato resta `PRZRPLY9`. «Porta aperta» ed es16 sono identici bit per bit a regola accesa e spenta (provato). Spenta: la 0.90.1 |
| `qualita_092` | < 0.92.0 | la qualità dell'avversario (capitolo E5, §E5.3.17; E4, §E4.12): quattro livelli (in addestramento, di linea, esperto, scelto); la posizione u estratta dentro ogni forbice già dichiarata dei tempi delle due difese (schema NATO e catena del Patto, reazione dei pezzi, ordini e permessi dei caccia, confronto col piano dei centri, chiamate dei controllori e su 121,5) e dell'attenzione dei controllori civili si trasforma in `da + (a − da) · u` secondo `data/scenari/qualita.toml`; di linea u resta quella, e il motore è quello di prima bit per bit. La NATO la sceglie il giocatore, il Patto il foglio (`[conflitto] qualita_patto`); il coefficiente della sortita viene dalla qualità della NATO. La qualità della NATO va sul nastro nel campo «conflitto» dell'intestazione (`;avversario=…`, solo se non è di linea), la regola no. Spenta: tutti di linea, il coefficiente 1 o 0, l'interfaccia di prima. Nessun bit nuovo; il formato resta `PRZRPLY9` |
| `zona_093` | < 0.93.0 | la zona delle operazioni e il cielo civile per gradino (capitolo E5, §E5.3.18; E4, §E4.13): in guerra limitata, se il foglio ha la zona (almeno tre vertici) e il teatro non è in guerra aperta, il livello del luogo del bersaglio, «guerra» dentro e «allerta» fuori, per lo schema NATO (`SchemaNato::puo_sparare` col punto), l'I-HAWK della batteria (`DifesaAerea::libera` col punto) e la catena del Patto (`Protezione::livello` e `zona`); l'ingresso e l'uscita nel registro, sull'HUD e fra i fatti NATO; il cielo civile del gradino (`EventiCalendario::cielo`, `cielo_gradini.toml`: chi non vola si toglie dopo aver generato il giorno, chi vola non cambia); NEUBURG e WITTMUND che in pace non decollano per una traccia sopra la RFT (`in_pace_solo_spazio_internazionale`, `ReazioneAerea::pace_tre_potenze`); la zona sulla carta di lavoro, nel foglio 2 e nell'editor (solo disegno e interfaccia). Spenta: armi, calendario civile e caccia d'allora. In guerra fredda, in crisi, in guerra convenzionale e in guerra limitata senza zona le armi sono le stesse a regola accesa e spenta; il formato resta `PRZRPLY9`, nessun bit nuovo |
| `civili_094` | < 0.94.0 | i segni del civile e i voli anonimi (capitolo E5, §E5.3.19; E4, §E4.14; C5, §C5.3.10): le compagnie del traffico civile mostrate coi nomi inventati di `nomi_inventati.toml` (radio sentita, goniometro, registro, eventi e sommario del debriefing, prove, verbale, etichette del replay), mentre il calendario tiene come chiave i nominativi di `rete.toml` e non cambia; per i centri dell'est la quota misurata entro 1500 m dal piano e «un piano, un'eco» (`QuadroRadar::segni_patto`); il lampo del radar meteo dei civili sull'SPO-15, solo disegno e suono; il rapporto dell'equipaggio fuori dalle prove, e prova di grado 5 solo se coincide con una traccia ignota o un allarme per il Prizrak entro 15 minuti e 40 km; il traffico previsto sul foglio 2; le battute nascoste di tutti i radar nel debriefing. **Non è scritta sul nastro** (la spegne `scena_replay.cpp` per i nastri di versione più bassa); nessun tasto né bit nuovo, il formato resta `PRZRPLY9`. L'impronta del pilota di prova su «Porta aperta» è invariata. Spenta: i nomi d'allora, la correlazione dell'est d'allora, il rapporto sempre prova di grado 5, la riga «Sotto un aereo di linea» |
| `errore_095` | < 0.95.0 | ogni arma può sbagliare (capitolo E4, §E4.15; E5, §E5.3.20; D3, §D3.3.4): le tre porte da cui un aereo civile del calendario entra nel fuoco. Porta 1: l'arma prende l'eco o la sorgente più grossa nella cella del radar che illumina o insegue, o nel campo del cercatore infrarosso (i nostri R-73, R-60M e R-27R in `porta_uno_nostra`; i missili delle difese e dei caccia delle due parti in `ArmiNato::porta_uno`), cambiando solo chi il cercatore segue; porta 2: il centro che aspetta un intruso dà a un'eco civile senza risposta la sua identità; porta 3: il «un aereo di linea» del caccia che non cambia la decisione di terra. Il nesso col Prizrak, il giudizio U11 («Solo il comando lo sa», regola «Civile»), la scala del dopo con la tensione sotto la guerra e il cielo dei 7 giorni dopo (la riga `V` dello stato del teatro), il fuori corridoio (genere 6 degli eventi di teatro), la prova «in ombra» (grado 8), il traffico previsto che si legge «ALLE 11: 58 VOLI» (D80). Ogni estrazione è del seme e di chiavi fisse, e c'è solo se un civile è nella cella o nel campo. **Non è scritta sul nastro** (la spegne `scena_replay.cpp` per i nastri di versione più bassa); nessun tasto né bit nuovo, il formato resta `PRZRPLY9`. L'impronta del pilota di prova su «Porta aperta» è invariata (B11DD66B7D36DB3C, 28 776 passi, PARZIALE 3: guerra convenzionale, nessun civile in aria). Spenta: le armi, i centri, i caccia e il giudizio d'allora, la riga «11H 58» |
| `fascicolo_096` | < 0.96.0 | il fascicolo e le missioni del sospetto (capitolo E5, §E5.3.21): la pagina FASCICOLO del debriefing coi giorni dopo per versioni (che cosa dice l'occidente, l'est, gli altri, che cosa sa il nostro comando), ogni riga con la sua fonte, composta dai fatti e dalle prove del volo e dal seme, fuori dallo stato; il giudizio differito di P3 «Il volo che non c'è stato» per il sorvolo negabile in guerra fredda; l'incidente con allerta (genere 7 degli eventi di teatro, con la sua serie: un trasporto del calendario cade da solo; il centro della difesa all'erta entro 150 km, la tensione dei caccia delle due parti +1) e l'inchiesta; il volo dell'est verso Berlino Ovest (genere 8, in forma ridotta) e l'occhio di linea come fatti e sfondo del fascicolo; il compito «segui e riferisci» (`fine = "segui"`: seguito con l'IRST, la cella, la minaccia, il rapporto); i voli dichiarati dal foglio (`[[compiti.volo]]`), aggiunti dopo tutti gli altri; «Non essere la spiegazione» e «Scorta che non c'è»; D81, i giorni dopo a capo sulla pagina PROVE (D80, la striscia della radio nel replay, è disegno e vale per tutti). Ha bisogno di `eventi_088` e `compiti_087`. **Non è scritta sul nastro** (la spegne `scena_replay.cpp` per i nastri di versione più bassa); nessun tasto né bit nuovo, il formato resta `PRZRPLY9`. L'impronta del pilota di prova su «Porta aperta» è invariata (B11DD66B7D36DB3C, 28 776 passi, PARZIALE 3). Spenta: niente fascicolo, nessun evento nuovo, il calendario e il giudizio della 0.95, la pagina PROVE com'era; i due fogli nuovi non sono offerti |
| `avversario_097` | < 0.97.0 | l'avversario in pace e in crisi (capitolo E5, §E5.3.22; E4, §E4.16): in crisi il calendario ha le missioni d'evento «crisi» (pattuglie NATO di giorno, rinforzi, ricognizione più fitta, pattuglie del Patto), dopo tutti gli altri voli e con la loro serie, e metà dell'addestramento NATO a terra; a terra la dispersione (le batterie I-HAWK lasciano il sito di pace e cambiano posto di notte, i reparti mobili di `nato_fulda.toml` anche: reparti veri, le difese li usano dove sono), un'esca al sito lasciato; il briefing e la carta dicono le difese con la data dell'informazione e le mettono dove le sa il comando; «dopo che ci ha scoperti» (una prova NATO dal grado 3 alla fine d'un volo di guerra fredda o di crisi, la riga `Y\|` dello stato) per i 7 giorni dopo: in guerra fredda SAM non pronti accesi, informazione più vecchia, esche; in crisi dispersione accelerata. In guerra fredda senza scoperta, in guerra limitata e convenzionale, il motore di prima bit per bit. Spenta: il calendario, i reparti e il briefing della 0.96 |
| `avversario_098` | < 0.98.0 | l'avversario in guerra (capitolo E5, §E5.3.23; E4, §E4.17): in guerra limitata il calendario ha in più le missioni d'evento «guerra_limitata» (ricognizione armata e colpi mirati della NATO, scorta, soccorso) con tutta la via dentro la zona del foglio, dopo tutti gli altri voli e con la loro serie; col teatro già in guerra aperta un cielo di guerra al posto del cielo chiuso, con le sole missioni d'evento «guerra» (pacchetti NATO a bassa quota, la Sosna compresa; soppressione; interdizione; pattuglie e spazzate; le due ondate del Patto coi disturbatori e la scorta); le difese del Patto con le scorte in comune fra il Prizrak e l'intruso; il fuoco amico al rientro per un aereo delle ondate fuori dal corridoio col risponditore guasto; l'incursione sulla Sosna che può chiudere la pista per 4 ore. La sortita che apre la guerra, la guerra fredda e la crisi: il motore di prima bit per bit. Spenta: col teatro in guerra aperta il cielo chiuso della 0.55, le scorte separate |
| `modo_c_0982` | < 0.98.2 | la quota del modo C a est (capitolo E4, §E4.14.1; E5, §E5.3.19): un radar con l'interrogatore sovietico riceve la quota del modo C solo da chi risponde al suo interrogatore (`BersaglioRadar::modo_c_a_tutti` falso, `Radar::valuta`); da un occidentale ha la quota che misura lui, se è un radar a tre coordinate (`fascio_el` > 0: un quarto del fascio in elevazione alla distanza), altrimenti nessuna. Cambia l'impronta del pilota di prova (E85ECF44DFB52EC6, dichiarata) |
| `forbici_099` | < 0.99.0 | le forbici con fonte nella qualità del Patto (capitolo E4, §E4.12.2bis; E5, §E5.3.17): la qualità del Patto sposta, un punto per livello, la soglia del fuoco a vista (× 1,4 al più 0,9 / × 1 / × 0,85 / × 0,7), il risponditore guasto delle ondate (0,12 in addestramento, 0,05 gli altri) e la cadenza della guida da terra del Patto (60 / 30 / 20 / 10 s); «di linea» il motore di prima bit per bit, nessuna estrazione nuova. Ha bisogno di `qualita_092`. L'impronta del pilota di prova non cambia |
| `fronte_101` | < 0.101.0 | l'operazione aerea di fronte, seconda parte (capitolo C5, §C5.3.11; E4, §E4.18; E5, §E5.3.24), solo col cielo di guerra: il disturbo dei Mi-8PPA sui radar di scoperta, le difese NATO contro le ondate con le scorte in comune, il fuoco amico al rientro «fuori dal corridoio o senza IFF» giudicato dalla catena; i Mi-8PPA da Cochstedt a 1000 m durante i colpi |
| `canna_100` | < 0.100.0 | la porta 1 delle armi a canna (capitolo E4, §E4.15.7): i proietti dei cannoni e delle mitragliatrici della NATO e del Patto (e dei loro caccia) toccano anche un volo civile del calendario sulla linea di tiro o nella rosa, il primo incontrato nel passo; l'esito sul civile con i numeri del nostro cannone sui grandi (0,12 per colpo esplosivo, la metà senza esplosivo), estratto dal seme solo quando un colpo lo tocca; il nesso, le conseguenze e la scala del dopo del nodo 95. Senza un civile nel riquadro dei proietti in volo niente si controlla. Ha bisogno di `errore_095`. L'impronta del pilota di prova non cambia |
| `radar_01011` | < 0.101.1 | i radar di D85 (capitolo E4, §E4.14.5): (a) l'interrogatore della stazione in `rete.toml` (Cottbus: sovietico) al posto di quello del tipo; (c) la quota del modo C solo al radar a cui il risponditore risponde, anche a ovest (`BersaglioRadar::modo_c_da_chi_risponde`). La portata del secondario (b) è rimandata. Spenta: il modo C a ovest a chiunque, Cottbus con l'ICAO, come alla 0.101.0. Non cambia l'impronta |
| `eiettore_01011` | < 0.101.1 | l'eiettore della baia per classe di peso (capitolo D1, §D1.3.5): con `balistica_073` le bombe da 1000 kg in su (FAB-1500M54, KAB-1500L) escono a 3,0 m/s, le altre e i missili dall'AKU-58 a 4,0 (`VoloProva::eiettore_m_s(arma)`). Spenta: 4,0 per tutti, come dalla 0.73 |
| `rete_102` | < 0.102.0 | l'identità dalla rete NATO alla batteria (capitolo E4, §E4.19): il centro NATO dà a ogni sua traccia un'identità (amico se correlata con un piano o con una risposta) e la manda alle batterie I-HAWK col ritardo del collegamento (15–60 s); una traccia senza risposta che la rete dice amica non sveglia la catena; il collegamento cade per un'interruzione dal seme o col centro distrutto, e la batteria in autonomo vede solo il proprio IFF, non riceve ordini e tiene il suo stato delle armi; l'illuminatore si aggancia anche su un altro aereo, e in WEAPONS FREE la batteria lo ingaggia se nella sua zona non è identificato come amico (in TIGHT e in HOLD lo segue); il guasto annunciato non è più «annunciato» per le batterie. Spenta: la catena sceglie fra le tracce senza risposta, come alla 0.101.1. Non cambia l'impronta |
| `portata_01012` | < 0.102.1 | la portata dei radar e l'IFF della batteria (capitolo E4, §E4.14.6): (1) un radar con `portata_strumentale_km` nei dati (PAR 100 km, TPS-43E 450, TTR del Nike 183, MPQ-53 170) non mostra un'eco oltre quella distanza; (2) il codice e la quota del modo C arrivano a un radar solo entro la portata del suo interrogatore (`ssr_portata_km`, se no `ssr_km`), e il CWAR della I-HAWK riceve le risposte dell'IFF della sua batteria (370 km, nel file del PAR). Spenta: lo schermo senza limite e il secondario a ogni distanza, come alla 0.102.0. **Cambia l'impronta** |
| `controllore_01021` | < 0.102.1 | la chiamata del controllore civile (capitolo E4, §E4.14.6; la condizione è PROPOSTA DI GIOCO): per il controllore civile dell'ovest un'eco senza risposta data solo da un radar che la vede oltre la portata del suo secondario, dove dice il piano d'un volo che deve rispondere (entro 15 km), è un volo noto con la risposta persa: non ci fa caso, non avvisa, non chiama i militari. Spenta: ogni eco senza risposta è ignota. Da sola non cambia l'impronta: conta con `portata_01012` |
| `allarme_01022` | < 0.102.2 | i caccia d'allarme che arrivavano tardi (capitolo E4, §E4.14.7 e §E4.9.4; D91): chi guida i caccia riconosce come la stessa la traccia rinata dopo che il quadro ha messo l'eco senza risposta sotto l'etichetta d'un volo vicino, misurando «nata prima della sparizione» con l'ora in cui il centro l'ha messa sul quadro (`TracciaQuadro::t_nata`, `Sospetto::t_nata`) e non con l'ora della sua prima battuta, che può essere più vecchia. Vale per le due parti. Spenta: la prima battuta, e la pratica che resta senza traccia fino a morire. Non cambia l'impronta |
| `sickels_104` | < 0.104.0 | «Cavalleria a terra» (capitolo E5, §E5.3.25): (1) i reparti che un foglio dichiara con `[[reparto]]` (un sistema di `nato_fulda.toml`) si aggiungono alle armi NATO solo in quel volo, con lo stato che il livello dà ai reparti dello scenario; (2) l'obiettivo `[obiettivi.velivoli]`: i corpi del mondo di categoria velivolo entro il raggio, fuori uso in questo volo; (3) le voci militari del censimento posate nel mondo (1–438: aerei, elicotteri, mezzi, difese) non contano più fra gli edifici civili colpiti. Spenta: le armi NATO dello scenario, l'obiettivo vale come il punto, e il conto dei civili d'allora |
| `fkp_105` | < 1.1.0 (il confronto guarda anche il primo numero: un nastro 1.0.0 è di prima) | il fotoregistratore della torretta e la fisica dell'immagine (capitolo C6, §C6.3.13): lo scatto (`K`, `*`, l'automatico della pagina REG, la raffica allo sparo), i 700 fotogrammi, il segno sul nastro REG, il grado e la lettura degli oggetti, la pagina FOTO del debriefing. Più (capitolo C6, §C6.3.13, e consegna del nodo 105): al secondo decollo dello stesso volo la difesa e le colonne si posano sul terreno senza i crateri del volo di prima (`azzera_danni` prima di `DifesaAerea`). Niente entra nell'impronta. Non è scritta sul nastro: il tasto è il bit 62 |
| `rakurs_106` | < 1.2.0 (anche il primo numero) | il contenitore «Rakurs» (capitolo C6, §C6.3.14): la scelta nel carico (riga «B1=rakurs» o «B2=rakurs», 750 kg), la pagina RIC nel giro di PAG e i suoi tasti, le finestrelle nella firma (configurazione «finestrelle»), i fotogrammi della panoramica, dell'obliqua e dell'IR a righe, le strisce sulla carta, le righe ELINT e l'analisi a terra nella pagina FOTO del debriefing. Senza il Rakurs nel carico non cambia niente. Niente entra nell'impronta, salvo la massa e la firma. Non è scritta sul nastro; i tasti della pagina RIC sono quelli dell'MFD (`B_TASTO`), formato invariato |
| `fascicolo_107` | < 1.3.0 (anche il primo numero) | il fascicolo del bersaglio e l'identificazione dichiarata (capitolo E5, §E5.3.26): il fascicolo preparato alla partenza, il cartellino del briefing, la pagina FASC dell'MFD sinistro (CART di nuovo) coi suoi tasti, i criteri, la dichiarazione, i colpi con le regole d'ingaggio registrati, il rullo ID della pagina FOTO, l'assistenza «nome automatico» (spenta la regola, sempre accesa). Niente entra nell'impronta. Non è scritta sul nastro; i tasti della pagina FASC sono quelli dell'MFD (`B_TASTO`), formato invariato |
| `tavolo_108` | < 1.4.0 (anche il primo numero) | il rientro, il tavolo luminoso e il valore dell'informazione (capitolo E5, §E5.3.27): il rapporto rapido, lo sviluppo, il tavolo con le lenti, il lampo, il negativo, la marcatura e l'interprete, la velina e lo schema, il rullo VAL della pagina FOTO, l'assistenza «fascicolo senza errori» (spenta la regola, spenta anche lei). Il rientro si apre da solo solo nel gioco in finestra. Niente entra nell'impronta, niente cambia il voto. Non è scritta sul nastro; il lavoro del tavolo sta nel file `.tav` accanto, e il nastro non cambia formato |
| `correzione_151` | < 1.5.1 (il confronto guarda tutti e tre i numeri) | le piccole incoerenze della ricognizione: la data delle difese nel briefing dalla foto del fascicolo (capitolo E5; volume 1, §12.1.14); le soglie dei posti comando (C6, §C6.3.13); gli errori credibili del fascicolo su un sito fisso e la foto del satellite più leggibile (§E5.3.26). Non tocca il volo e non è scritta sul nastro |
| `tela_960` | < 1.8.0 (anche i nastri di azioni della 1.6.0 e della 1.7.0) | la linea di mira del casco in ШЛЕМ parte dal centro della vista, e la vista è cambiata di misura: spenta, valgono gli angoli della tela 640 × 480, congelati in `GeometriaNastro640` fino all'ultima cifra. Tutto il resto della 1.8.0 è disegno e interfaccia. Non è una scelta di chi vola: `standard()` non la guarda, e il coefficiente della sortita di un nastro della 1.7.0 resta quello |
| `autodifesa_190` | < 1.9.0 (anche il primo numero) | per l'autodifesa conta solo il fuoco **su di noi** (capitolo E5, §E5.3.12): un MIM-23B che una batteria I-HAWK lancia per scelta contro un altro aereo (regola `rete_102`) sta nella lista di chi ha sparato, segnato (`FuocoNato::su_altro`), ma non dà il diritto di tirare, e il debriefing non scrive «Ti ha sparato». Spenta, un nastro di prima tiene il voto d'allora. Cambia il voto, non il volo; `standard()` e l'avviso delle regole non la guardano. Non è scritta sul nastro |
| `ricognizione_109` | < 1.5.0 (anche il primo numero) | le missioni di ricognizione e «Occhio della Rhön» (capitolo E5, §E5.3.28): il foglio `[ricognizione]` con gli EEI, l'esito e il voto dal valore dell'informazione e da «visti», la traccia tenuta dal centro di controllo, il mondo d'una sola missione (la batteria spostata, le esche nella batteria), il fascicolo fissato dal foglio, il giorno del foglio, il nome automatico spento di serie in ricognizione. Spenta, i fogli di ricognizione non sono offerti. Niente cambia nelle missioni d'attacco. Non è scritta sul nastro |
| `nome_automatico` | sempre accesa nei nastri che non la scrivono | l'assistenza dichiarata «nome automatico» (capitolo E5, §E5.3.26): spenta, torretta e HUD danno la classe e non il nome. È una scelta del giocatore: **si scrive sul nastro** (`r_nome_automatico`) quando è spenta, non rende il volo non standard (`standard()` non la guarda) e non cambia l'impronta |
| `d93_01041` | < 0.104.1 | i piccoli difetti della rilettura (D93; capitolo C5, §C5.3.3 e §C5.3.4; capitolo E4, §E4.14.8): (1) la sigla del tipo sull'SPO-15 dalla cartuccia del teatro (`[[cartuccia]]` di `spo15.toml`, `Contatto::sigla`): CAC per i radar dei caccia, MED per tutta l'HAWK, LUN per Nike e Patriot; spenta, MED per l'inseguimento e SCO per gli altri; (2) la Beryoza spenta o guasta non accende più la riga AGG, l'aggancio nella spia PERICOLO, la striscia, la lettura e la musica d'«azione» (`VoloProva::beryoza_funziona`); (3) un generatore della I-HAWK fuori uso lascia senza corrente i radar che alimenta (`ElementoSito::alimentato_da`, `senza_corrente`): spenti, non si riaccendono, un HPI senza corrente non è libero. (1) e (2) sono disegno e suono; (3) tocca lo stato solo se un generatore cade prima dei suoi radar. Non è scritta sul nastro |
| `passo_esatto` | la decide l'analisi del replay, non la versione (sotto) | la simulazione a 1/60 s esatto; spenta, a 16.667 µs (`PASSO_FINESTRA_FINO_0726`, `regole.hpp:13`) |

**Il passo dei nastri di prima della 0.72.7.** Fino alla 0.72.6 la finestra dava alla simulazione 0,016667 s, mentre
prove, regia e pilota di prova davano 1/60: un nastro registrato giocando tornava solo in finestra, uno del pilota solo
senza. Il nastro non scrive il passo, perché dalla 0.72.7 lo dice la versione: 1/60 per tutti. Per un nastro di prima
(`nastro_vecchio_`, `scena_replay.cpp:93`) l'analisi lo rigioca a 1/60; se un punto di controllo o l'impronta finale non
torna, spegne `passo_esatto` (`ScenaMissione::passo`, `scena_missione.cpp:925`) e ricomincia da capo
(`ScenaReplay::riprova_passo`, `scena_replay.cpp:119`). Se non torna nessuno dei due passi, lo rivede a 1/60 e lo
dichiara divergente, come prima: tre letture in tutto. Chi guarda vede solo la barra dell'analisi, che non torna
indietro (`letto_`). `--istantanea-replay` stampa il passo scelto e le letture: «passo 1/60 (1 letture)» o «passo
16 667 µs (2 letture)» (`main.cpp:374`).

Lo stesso schema vale per tre cose che non sono in `RegoleVolo`:
- **`guerra_forzata`**: i nastri < 0.55 si rivedono in guerra, perché allora tutte le missioni lo erano.
- **`usa_terreno_di_allora`**: i nastri < 0.66 vedono il terreno con la sola Sosna spianata.
- **`uscita_dei_nastri_vecchi`**: i nastri < 0.70 hanno l'ultimo punto dov'era allora.

**Nastri fedeli.** Un nastro è fedele quando, rifatto dalla versione di oggi, ritrova tutte le sue impronte. È lo
stesso volo bit per bit, anche se è stato scritto da una versione più vecchia. La regola di lavoro (README del motore,
correzioni 0.72.4 e 0.72.6; `docs/07_progetto_armi_e_balistica.md` §2, punto 3) chiede che ogni correzione lasci
fedeli questi nastri di riferimento:

| Nastro | Dov'è | Come si controlla |
|---|---|---|
| «Porta aperta» della regia | `data/regia/porta_aperta.prz` (0.67.0, formato 6), copiato in `prova_a_mano/nastri_riferimento/v0.67.0_regia_porta_aperta.prz` | a mano: `prizrak --istantanea-replay <img> <nastro> 90` stampa `fedele` o `DIVERGE`, il passo e le letture (`main.cpp:361–375`); la prova `prove_editor.cpp` ne legge solo il formato |
| il pilota di prova coi binari della 0.66.0 e della 0.69.0 | `prova_a_mano/nastri_riferimento/v0.66.0_pilota.prz`, `v0.69.0_pilota.prz` (fatti coi binari di `prova_a_mano/v0.66.0`…`v0.69.0`) | allo stesso modo |
| il pilota di prova della 0.72.6, a 1/60 | `…/v0.72.6_pilota.prz` | fedele in una lettura |
| il pilota di prova col passo della finestra della 0.72.6 | `…/v0.72.6_finestra.prz` (26.514 passi, impronta 49B27DFDB89A8891) | fedele con «passo 16 667 µs (2 letture)» |
| tre voli di pace della 0.72.6, 15 minuti ciascuno | `…/v0.72.6_pace_lauda.prz`, `v0.72.6_pace_colonna_hersfeld.prz`, `v0.72.6_pace_occhio_spento.prz` | allo stesso modo |
| il pilota di prova della 0.73.0 | `…/v0.73.0_pilota.prz` (26.520 passi, impronta E31E14DB4DDD1603) | fedele in una lettura |
| il pilota e due voli di pace della 0.73.1 | `…/v0.73.1_pilota.prz`, `v0.73.1_pace_lauda.prz`, `v0.73.1_pace_colonna_hersfeld.prz` | allo stesso modo |
| il pilota di prova della 0.75.0, col carico vero e danni = 1 | `…/v0.75.0_pilota.prz` (33.203 passi, impronta 44FBA7ECE91E8C71) | allo stesso modo |
| il pilota di prova dalla 0.76.0 alla 0.78.0 | `…/v0.76.0_pilota.prz`, `v0.77.0_pilota.prz`, `v0.77.1_pilota.prz`, `v0.78.0_pilota.prz` (28.776 passi, impronta B11DD66B7D36DB3C) | allo stesso modo |

Rigiocati il 10/11/2026 col binario della 0.78.0: tutti fedeli, a 1/60 in una lettura, e quello della finestra a
16.667 µs in due.

L'elenco con la provenienza di ogni nastro è in `prova_a_mano/nastri_riferimento/LEGGIMI.txt`.

I nastri fatti col traffico dalla 0.48 alla 0.51 non sono fedeli, perché i voli vicini ora reagiscono, e lo dice il
volume 1, §15.6. Lo stesso vale per i nastri di prima della 0.15, perché sono cambiati i dati e la fisica della bomba.

### A1.3.9 Che cosa non entra nella simulazione

| Che cosa | Dove | Perché l'impronta non cambia |
|---|---|---|
| Disegno: tela, cockpit, HUD, carte, vista divina, bolle | `grafica/`, `VoloProva::disegna*`, `vista_divina.cpp` | viene dopo i passi e legge lo stato (§A1.3.3) |
| Immagine: bordi lisci, tubi d'epoca, filtri | `grafica/src/immagine.cpp` | lavora sulla tela finita, prima dello schermo; non tocca nemmeno la tela |
| Opzioni di grafica e di immagine | `OpzioniGrafica` in `regole.hpp:53–60` | «si vede subito, e il volo resta uguale»; non sono sul nastro |
| Suono, Morse dell'ARK, rumori | `miscelatore`, `Audio`, `VoloProva::suono_a` | il passo produce solo l'elenco di che cosa suonare; la simulazione non lo legge |
| Musica e voci della radio | `Audio`, `sintesi_radio.hpp` | scelte dalla scena, suonate dalla piattaforma; l'opzione voci toglie solo il parlato |
| Ascolto e goniometro | `volo_radio.cpp` | fuori dall'impronta, come tutto l'ascolto |
| Telemetria, figurine, immagine del registratore | `Missione::telemetria`, `figurine_del_volo` | campioni e fotografie del volo, per il debriefing |
| Nome del file del replay | `scena_missione.cpp:766–767` | viene dall'orologio del calcolatore, «la simulazione non lo vede» |

Gli eventi del volo (scoperte, lanci, guasti, la radio dei controllori) sono simulazione. Il suono e il disegno che li
accompagnano no.

### A1.3.10 Gli MFD sul tablet

Il collegamento facoltativo copia due pannelli di 160 × 168 indici e la palette RGB, 54 544 byte in tutto. `VoloProva::copia_pannelli` prende i due rettangoli dalle zone del cockpit: con la tela a 960 × 540 (1.8.0) i pannelli hanno cambiato posto e non punti, il pacchetto è uguale byte per byte e l'app resta la stessa. Il gioco campiona le pressioni prima del passo a 1/60 s. Il nastro conserva il cambio di lato e il tasto come per la tastiera. Un replay si esegue anche senza rete. La trasmissione, il tempo di risposta e le conferme restano fuori dall'impronta. I dettagli sono nel [documento 12](../../12_mfd_tablet_android.md).

## A1.4 Parametri

| Grandezza | Valore | Unità | Dove | Fonte | Confidenza |
|---|---|---|---|---|---|
| Passo della simulazione | 1/60 esatto; i passi si contano in 16.667 µs interi | s | `orologio.hpp:16`, `:34`, `main.cpp:690` | visione §15; il dossier 09 §1.3 proponeva 1/30 | STIMA (scelta di progetto) |
| Tempo reale massimo per fotogramma | 0,25 | s | `orologio.hpp:20` | — | STIMA |
| Passi massimi per fotogramma | 600 (in pratica 15) | — | `orologio.hpp:14` | — | STIMA |
| Sotto-passo del volo | 1/120 (2 per passo) | s | `volo.cpp:18` | dossier 09 §1.3, come JSBSim `[JSB-RM]` | [M] |
| Integratore del volo | RK4, 4 valutazioni per sotto-passo | — | `volo.cpp:702–711` | dossier 09 §1.3 `[SL]` | [A] |
| Sotto-passo delle armi | 1/120 (2 per passo), RK4; per i nastri < 0.73 1/240, Eulero semi-implicito | s | `armi.hpp:169`, `armi.cpp:20` | dossier 09 §1.3; capitoli D1, D2 | [A] metodo |
| Contrazione FMA | spenta | — | `CMakeLists.txt:23` | dossier 09 §1.3 | [A] |
| Generatore sequenziale | xoshiro256**, semi da splitmix64, seme di serie 0x765 | — | `casuale.hpp` | — | [A] algoritmo |
| Seme dello scenario | 1986 | — | `data/scenari/slice_fulda.toml:6` | — | STIMA |
| Punti di controllo | ogni 600 passi | passi (10 s) | `replay.hpp:17` | — | STIMA |
| Quantizzazione del brandeggio | 1/4096 campo/s; 1/65536 campo | — | `brandeggio.cpp:64–67` | concept 02 §4.5 | STIMA |
| Assi analogici sul nastro | `float` a 32 bit | — | `replay.cpp:157`, `:244–258` | — | — |
| Durata massima di un nastro | 5.184.000 (24 h) | passi | `replay.cpp:22` | — | STIMA |
| Limiti di un nastro | stato 1 MiB; missione 256 KiB; regole 4096 B; scritte 64 B; 64 punti | — | `replay.cpp:20–24`, `:366` | — | STIMA |
| Lavoro dell'analisi per passo | 10 | ms | `scena_replay.cpp:248` | — | STIMA |
| Impronta del pilota di prova | 6A78DFAAD2A08B30, 28.776 passi (dalla 0.98.2 alla 0.102.0 E85ECF44DFB52EC6; fino alla 0.98.1 B11DD66B7D36DB3C) | — | `--istantanea-debriefing` | README del motore, nodo 76, correzioni 0.98.2 e 0.102.1 | — |

Le tabelle delle §A1.3.7 e §A1.3.8 sono scritte a mano da `engine/app/regole.hpp`, `regole.cpp`, `scena_replay.cpp` e
`replay.cpp` alla versione 0.78.0: nessuno script le genera.

## A1.5 Cosa si sente in gioco

- **Lo stesso volo su ogni macchina.** Un calcolatore più veloce non dà vantaggi: il passo è lo stesso, e una bomba
  sganciata a 30 o a 144 fotogrammi al secondo cade nello stesso punto.
- **Quando il gioco arranca, rallenta.** Sotto i 4 fotogrammi al secondo, o con un passo che costa più di 16,7 ms, il
  volo va al rallentatore invece di saltare avanti. Nessun radar «vi salta addosso» per un fotogramma perso.
- **Il moto è fluido** a qualunque frequenza dello schermo. Il prezzo è 16,7 ms di ritardo fra comando e immagine,
  sotto la soglia che si sente con la cloche.
- **Il replay è il volo**, non un filmato (volume 1, capitolo 15). Si può guardare da dove si vuole perché è ricalcolato.
  Andare indietro vuol dire rifarlo da capo.
- **Grafica, filtri d'epoca, suono e musica** si cambiano a volo fermo o in corsa senza toccare nulla: né il volo, né il
  nastro, né il voto.
- **Le regole** cambiano il volo: per questo valgono dal decollo dopo, vanno sul nastro e il debriefing le dichiara.
- **Un nastro di un amico** si rivede uguale con gli stessi dati. Con dati diversi il gioco lo dice (ALTRI DATI) e
  controlla lo stesso le impronte.

## A1.6 Limiti noti

- **Funzioni trascendenti dal sistema.** sin, cos, exp, log, atan2, pow vengono dalla libreria matematica di sistema
  (glibc). Il dossier 09 §1.3 chiedeva «stessa libreria matematica (o funzioni trigonometriche nostre)». La fedeltà di un
  nastro è provata solo sullo stesso eseguibile e sullo stesso sistema. Fra Linux e Windows, o fra due versioni della
  libreria, non è garantita. Il caso «due compilatori → stesso stato» del dossier 09 §9 non è provato.
- **Il flag vale solo per GCC e Clang.** Con altri compilatori il CMakeLists non dice niente sull'FMA.
- **L'interpolazione è parziale.** Si interpolano solo la posa del Prizrak e la torretta. Gli altri mezzi, le armi in
  volo, fumo e detriti si disegnano a passo pieno: a 60 Hz quasi non si vede. Il dossier 10 §2.10 proponeva slerp sui
  quaternioni ed estrapolazione delle particelle. Il codice interpola gli angoli di Eulero: il beccheggio
  linearmente, prua e rollio per la via breve. Vicino alla verticale (±90° di beccheggio) prua e rollio saltano, e per
  un fotogramma il disegno può girare dalla parte sbagliata.
- **La divergenza si vede in ritardo.** I punti di controllo sono ogni 10 s: la scritta DIVERGE dà il primo controllo
  dopo il momento vero, fino a 10 s dopo.
- **L'impronta non è tutto lo stato.** Il tempo atmosferico, che è una funzione di ora e seme, i filtri della turbolenza
  salvo la raffica w, le posizioni dei voli fuori dai radar non ci sono. Una differenza lì si scopre solo quando arriva
  a una parte contata. L'unione a xor delle parti non è una prova crittografica.
- **L'impronta dei dati non conta tutto quel che decide il volo.** Mancano `cockpit` (dalla 1.6.0 un cockpit spostato
  non cambia più un nastro: sul nastro ci sono azioni, e i punti di quelli di prima hanno la loro geometria nel codice) e `addestramento`; `mondo`, `carta` e `traffico_aereo` ci sono
  dalla correzione 0.73.1 (`impronta_dati`, `replay.cpp`). Cambiando quelle che mancano il replay non scrive ALTRI DATI. Le impronte di controllo trovano comunque la
  divergenza.
- **La ripresa da un nastro vecchio.** *Dalla 1.6.0* il nastro nuovo che nasce con `R` porta anche la versione delle regole del nastro d'origine, e
  con quella le regole di compatibilità, `guerra_forzata`, il terreno di allora e l'uscita vecchia: si rivede fedele dall'inizio. Fino alla 1.5.1 portava solo la versione nuova e divergeva.
  Vale anche per il passo: ripreso un nastro della finestra di prima della 0.72.7, il volo continua a 16.667 µs, e l'analisi del nastro nuovo, che sa di quale versione segue le regole,
  prova prima 1/60 e poi quello. Provato con `v0.72.6_finestra.prz` e con altri sette nastri di riferimento, dalla 0.66.0 alla 1.5.1.
- **Niente compressione del tempo.** L'orologio la prevede (`avanza(dt, compressione)`), il gioco non la usa.
- **Il volo chiuso col programma non si salva** (volume 1, §15.1).
- **Discordanze col dossier 09.**
  - L'intestazione del dossier e la §1.3 propongono un passo di 1/30 s con 4 sotto-passi. Il codice ha 1/60 s con 2:
    stesso sotto-passo, metà dei sotto-passi per passo.
  - La §1.3 vuole il carrello a 1/240 s con Eulero semi-implicito. Il codice calcola le gambe dentro `derivate`, nel RK4
    a 1/120 s (capitolo B1).
  - La §1.4 propone posizioni ECEF; il codice ha un piano locale (capitolo A2).

## A1.7 Casi di prova

Prove di `engine/test/`, con i numeri dei test.

| File | `TEST_CASE` | Che cosa controlla |
|---|---|---|
| `prove_nucleo.cpp` | «orologio: passi interi senza perdite e limite ai passi per fotogramma» | 100 fotogrammi da 10 ms danno 59 o 60 passi; un fotogramma da 10 s ne dà 15; `passo()` è 1/60 esatto (0.72.7) |
| `prove_replay.cpp` | «replay: in finestra e in regia il passo è lo stesso, 1/60 esatto (0.72.7)» | 25 s di volo col passo della finestra e con quello della regia: stesso nastro byte per byte, stessa impronta |
| `prove_replay.cpp` | «replay: un nastro registrato come in finestra torna fedele per tutte e due le strade, con una lettura sola» | 2 controlli; in finestra e senza: fedele, passo 1/60, una lettura |
| `prove_replay.cpp` | «replay: i nastri di prima della 0.72.7 tornano col passo di allora, che si riconosce dai controlli» | un nastro «0.72.6» a 16.667 µs: fedele in 2 letture; uno a 1/60: in una; uno di 5 s, senza controlli, lo decide l'impronta finale; uno nuovo che non torna non si rilegge |
| `prove_replay.cpp` | «replay: un nastro di prima che non torna con nessuno dei due passi diverge, come prima» | impronta finale alterata: divergenza alla fine, 3 letture, rivisto a 1/60 |
| `prove_nucleo.cpp` | «casuale: stessa sequenza dallo stesso seme» | semi 42 e 42: dieci numeri uguali; seme 43: diverso |
| `prove_nucleo.cpp` | «torretta: determinismo, stessa impronta dagli stessi comandi» | 1000 passi di brandeggio quantizzato, due volte: stessa impronta |
| `prove_volo.cpp` | «volo: determinismo bit per bit» | 600 passi con la cloche che oscilla, due volte: stessa `Aereo::impronta` |
| `prove_grafica.cpp` | «volo: la scena intera è deterministica»; «banco di prova: si disegna senza finestra e resta deterministico» | 300 passi della scena intera |
| `prove_replay.cpp` | «replay: il file conserva ogni comando, esatto» | 1303 passi, 3 cambi; ogni passo riletto uguale, assi compresi (0,1; −0,7; 1/3; 0,9) |
| `prove_replay.cpp` | «replay: un file rovinato o malevolo si rifiuta con la causa, mai a metà» | tagliato in ogni byte, magia sbagliata, un byte in più, missione `../../segreti` |
| `prove_replay.cpp` | «replay: la missione intera rigiocata dal file dà lo stesso volo» | il pilota di prova: controlli = passi/600, nessuna divergenza, stessa impronta, stesso voto, nastro riscritto identico |
| `prove_replay.cpp` | «replay: ogni decollo è uguale al primo, anche se quello prima ha cambiato l'interfaccia» | stessa impronta e stesso nastro dopo un volo che ha sporcato viste e pagine |
| `prove_replay.cpp` | «replay: il brandeggio è il comando finale, le regolazioni di chi guarda non contano» | rivisto con fondo scala 7, 3 conteggi, passo 0,5: nessuna divergenza |
| `prove_replay.cpp` | «replay: salti avanti e indietro, viste e disegni non cambiano il volo» | a 120 s il cursore è 7200; 16 viste disegnate, poi stesse impronte a 120 e 210 s |
| `prove_replay.cpp` | «replay: R riprende il volo da quell'istante, e il nuovo nastro continua da lì» | il nuovo nastro ha i passi di prima più 301; rigiocato, è fedele |
| `prove_replay.cpp` | «replay: un nastro alterato o scritto con altri dati si denuncia» | cloche a fondo al cambio 900: divergenza entro 60 s; dati e versione diversi segnalati |
| `prove_replay.cpp` | «replay: l'impronta dei dati cambia coi dati, non coi comandi» | un file in `radar/` la cambia, uno in `comandi/` no |
| `prove_replay.cpp` | «regole del volo: di serie quelle vere; cambiano la fisica, vanno sul nastro e il replay le rifà» | consumo 0, spinta 1,5, resistenza 1,5; il testo sul nastro; replay senza divergenza |
| `prove_struttura.cpp`, `prove_configurazione.cpp` | «struttura: dentro i limiti non succede niente, nemmeno un bit, per sempre»; «configurazione: tutto dentro non cambia niente, nemmeno un bit» | la neutralità: impronta 0 e aereo identico |
| `prove_struttura.cpp` | «struttura: stesso seme, stesso destino; un altro seme, un altro pezzo» | seme 5 due volte: stesso g di cedimento; seme 6: un altro |
| `prove_sistemi.cpp` | «sistemi: uno scoppio porta più colpi da vicino, sempre gli stessi a parità di seme, e i pesi contano» | 4 colpi a 10 m, 3 a 25, 2 a 45, 1 a 90; seme 7 due volte: stessa impronta |
| `prove_prove.cpp` | «prove: le conseguenze sono in ordine di giorni, e stesso seme stessa storia» | due giudizi uguali |
| `prove_prove.cpp` | «pace: un nastro di prima della 0.55 si rivede in guerra, come è stato volato» | `versione_prima_di_055`: 0.54.0 e 0.9.1 sì; 0.55.0 e 1.0.0 no |
| `prove_quadro_radar.cpp` | «quadro radar: i nastri di prima si rivedono senza traffico» | la riga `r_traffico_aereo=0` |
| `prove_awacs.cpp` | «E-3: in crisi l'orbita c'è giorno e notte e il Prizrak di sbieco è in traccia; spento per i nastri di prima» | con `awacs = false` nessun E-3 |
| `prove_pannelli.cpp` | «cockpit col mouse: POT.RID, REG., il modo del calcolatore e la sequenza dei serbatoi (0.72.4)» | con `comandi_cabina = false` le leve non fanno niente |
| `prove_missione.cpp` | «rilettura (0.72.6): la deriva va dove vuole la sortita, e l'RSBN scelto per il FIX emette; per i nastri di prima com'era» | con `correzioni_072 = false` la deriva va sempre dalla stessa parte |
| `prove_militari.cpp` | «caccia: gli F-4 d'allarme coi loro radar (0.72.6): …; per i nastri di prima l'APG-63» | il radar di prima per i nastri vecchi |
| `prove_editor.cpp` | «nastro: porta il file della missione; i nastri di prima si leggono senza» | legge `data/regia/porta_aperta.prz`, formato 6 |

**L'orologio, fatto a mano** (stessi numeri della prima prova). P = 16.667 µs per contare; ogni passo vale 1/60 s. Cento fotogrammi da 10.000 µs
accumulano 1.000.000 µs, cioè 59 passi (983.353 µs) col resto di 16.647 µs: in un secondo esatto ne entrano 59, e il
sessantesimo arriva al fotogramma dopo. Poi un fotogramma da 10 s: si taglia a 250.000 µs, e
(250.000 + 16.647)/16.667 = 15,998 dà **15 passi**. Restano 16.642 µs, quindi α = 0,9985.

**Fuori dalle prove automatiche.** L'impronta del pilota di prova (6A78DFAAD2A08B30 dalla 0.102.1; E85ECF44DFB52EC6 dalla 0.98.2
alla 0.102.0; B11DD66B7D36DB3C fino alla 0.98.1) si controlla anche a mano con `--istantanea-debriefing`. I nastri di riferimento di `prova_a_mano/nastri_riferimento/` (§A1.3.8) si controllano a mano
con `--istantanea-replay`.

## A1.8 Fonti

- Visione: §10.4 (replay, codice partita, scambio), §13 (fluidità moderna), §15 (architettura, nucleo deterministico).
- Dossier 09 §1.3 (integratori, stabilità, ricetta del determinismo), §9 (prova del determinismo).
- Dossier 10 §2.10 (passo fisso e interpolazione, `[GAF-TS]`, `[JJ-TS]`, `[GD-WRAP]`); tavola 10 in
  `docs/01_tavole_di_prova.md` e `tools/stile/tavola10_fluidita.py`.
- Concept 02 §4.5 (brandeggio registrato come comando finale).
- `engine/README.md`: «Struttura», «Il modello di volo», «Il replay (nodo 8)», e le sezioni dei nodi per le impronte;
  `docs/07_progetto_armi_e_balistica.md` §2 per i nastri fedeli.
- Volume 1, capitolo 15 (il replay per chi gioca), capitolo 2 §2.10 (le opzioni e le regole). Capitoli collegati del
  volume 2: A2 (unità, coordinate, tempo), B1 (dinamica di volo), D1 e D2 (balistica), E6 (replay e statistiche), G
  (grafica e audio).
