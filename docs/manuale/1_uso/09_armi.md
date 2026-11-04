# Capitolo 9 — Le armi

*Stato: nel gioco la KAB-500L col laser della torretta, le baie e i danni al sito I-HAWK (nodo 5 del motore,
3/11/2026); il resto del carico è concept. Riferimenti:*
- *dossier 03 §2.8 e §8.1, la KAB-500L e il suo cercatore;*
- *dossier 16 §2 e §9.4, scoppio, schegge e danni a una batteria HAWK;*
- *dossier 17 §8.5, sganci in volo livellato e in cabrata;*
- *`docs/02_concept_torretta_ottica.md` §2 e §5, baie, laser e sequenza d'attacco;*
- *i dati in `data/armi/kab500l.toml` e `data/danni/sito_ihawk.toml`, controllati da `tools/armi/traiettorie.py`.*

## 9.1 Che cosa portate

Nella slice di Fulda (missione «Porta aperta») le baie contengono **due KAB-500L**: bombe da 500 kg a guida laser
semiattiva. Le guida la macchia del laser della torretta (capitolo 7): voi illuminate il bersaglio, la bomba ci cade
sopra. Le altre armi del catalogo (bombe libere, KAB-500Kr a guida TV, Kh-29, missili aria-aria, cannone) e le
contromisure arriveranno più avanti.

## 9.2 Le baie

| Comando | Tasto | Gamepad |
|---|---|---|
| Baie aperte / chiuse | `B` | pressione della levetta sinistra |

- Aprire o chiudere le baie richiede **2,5 secondi**. Sull'indicatore di firma: BAIE CHIUSE, BAIE IN MOTO, BAIE
  APERTE; sul pannello completo (F7) il selettore va su APR quando le aprite a mano, resta su AUT nello sgancio
  automatico.
- **Il prezzo è la firma.** Dal primo istante di apertura all'ultimo di chiusura la vostra firma radar è **10 volte**
  più grande davanti e **circa 50 volte** dai lati e da sotto (capitolo 6). Aprite all'ultimo, chiudete subito.
- **Le baie coprono la torretta.** Aperte (o in moto) nascondono gli angoli in avanti fino a 35° sotto l'orizzonte
  entro 20° d'azimut: l'MFD della torretta mostra «MASCHERATA» e il laser non arriva al suolo. Guardate il bersaglio
  prima di aprire, o da più in basso.
- **Sgancio automatico.** Se premete lo sgancio con le baie chiuse, le baie si aprono, la bomba parte appena sono
  aperte e un secondo dopo si richiudono da sole. Le baie aperte a mano restano aperte finché non premete `B`.

## 9.3 Il laser

| Comando | Tasto | Gamepad |
|---|---|---|
| Designatore acceso / spento | `L` oppure `Invio` del tastierino | B |

- Funziona solo con la **torretta fuori** (`T`, 4 s). Rientrando, si spegne.
- La **macchia** cade dove guarda la linea di mira vera della torretta, cioè sul punto del terreno su cui è
  stabilizzata. Sull'MFD il centro del reticolo lampeggia in un puntino pieno quando la macchia è al suolo.
- **Il calore.** Il laser scalda: ogni secondo acceso è un secondo di calore, fino a **40 s**. A 40 s si spegne da solo
  e resta bloccato finché non si è raffreddato del tutto: **60 s**. Spento prima, smaltisce il calore con lo stesso
  ritmo (40 s di calore in 60 s). Sull'MFD della torretta, in basso a sinistra: «LASER PRONTO», «LASER 23» (i secondi che
  restano), «RAFFR 41» (i secondi di raffreddamento); lungo il bordo sinistro, la barra del calore. La spia LAS
  dell'indicatore di firma è accesa finché il laser lo è.
- **Quando accenderlo.** La KAB guida solo negli ultimi secondi: bastano **12 s** di macchia prima dell'impatto.
  Accendete dopo lo sgancio e dopo aver richiuso le baie, non prima.

## 9.4 La KAB-500L

| Dato | Valore |
|---|---|
| Massa | 525 kg, 159 kg di TNT equivalente nello scoppio |
| Cercatore | laser semiattivo, vede la macchia entro 30° dalla sua direzione di volo |
| Guida | navigazione proporzionale, al più 4 g, finezza massima 2 (STIMA, §9.5): la portanza costa velocità, quindi non plana |
| Sgancio | da 200 m a 5000 m sul terreno; sotto o sopra lo sgancio è negato («SGANCIO NEGATO: QUOTA…») |
| Spoletta | a impatto |

Dove arriva, a 950 km/h, senza eiettore (dossier 17 §8.5; li verifica `tools/armi/traiettorie.py` e li riproduce il motore). Nel gioco la bomba esce con 6 m/s verso il ventre, e cade circa 110 m prima e 0,6 s prima:

| Sgancio | Distanza | Caduta |
|---|---|---|
| livellato a 500 m | 2,55 km | 10,3 s |
| livellato a 1000 m | 3,55 km | 14,7 s |
| livellato a 3000 m | 5,96 km | 26,0 s |
| livellato a 5000 m | 7,57 km | 34,2 s |
| cabrata a 4 g da 120 m fino a 15° | 3,77 km | 16,1 s |
| cabrata fino a 20° (sgancio a 261 m) | **4,57 km** | **20,5 s** |
| cabrata fino a 30° | 5,80 km | 28,9 s |
| cabrata fino a 45° | 6,48 km | 40,2 s |

La cabrata a 20° è la manovra della slice: arrivate bassi a 120 m, a 5,4 km dal bersaglio tirate 4 g, a 20° di
salita sganciate (siete a circa 260 m), richiudete, virate e illuminate.

## 9.5 Lo sgancio e l'indice nell'HUD

| Comando | Tasto | Gamepad |
|---|---|---|
| Sgancio | `Spazio` | pressione della levetta destra |

Finché c'è una bomba nelle baie, in modo ATT (torretta fuori) o a baie aperte, l'HUD mostra l'**indice di sgancio**. Con la torretta dentro e le baie chiuse è spento, per non sporcare il vetro durante la navigazione. Con la torretta guasta resta il cerchio, per lo sgancio senza guida.
- un **cerchio** dove cadrebbe ora la bomba senza guida, ricalcolato dieci volte al secondo con lo stesso modello che
  la fa volare;
- una **linea tratteggiata** dal cerchio al **quadrato** dell'obiettivo (capitolo 3, §3.5), quando si vedono entrambi;
- sotto, tre righe. «**CADUTA 20,5 S**»: quanto durerebbe la caduta. «**LUN −340 LAT +80**»: gli scarti dell'impatto dal bersaglio, in metri (oltre il chilometro, in km: −9,0K). **LUN** è lungo la rotta: negativo, la bomba cadrebbe corta; positivo, lunga. **LAT** è di lato: positivo, cadrebbe a destra. L'ultima dice che cosa fare:

| Riga | Che cosa vuol dire |
|---|---|
| **SGANCIO TRA 00:37** | mancano tanti secondi, in volo diritto a questa velocità |
| **VIRA A DESTRA**, **VIRA A SINISTRA** | senza guida la bomba cadrebbe a lato oltre la finestra: su questa rotta l'HUD non dà il consenso |
| **TORRETTA NON TIENE: CABRA** | la bomba ci arriverebbe, ma continuando diritti da qui la torretta perderebbe la macchia negli ultimi 12 s: fuori dal brandeggio, o più veloce dei suoi 15°/s |
| **OLTRE** | il punto buono è passato |
| **SOTTO 200 M**, **SOPRA 5000 M** | l'altezza sul suolo è fuori dai limiti dell'arma: lo sgancio verrebbe negato |

- **«SGANCIO»** lampeggia in grande quando il cerchio è dentro la **finestra** della bomba, alla quota giusta, e la torretta regge. Tirando in cabrata il cerchio corre in avanti verso il quadrato.

**La finestra.** Una bomba guidata non deve cadere sul cerchio: basta che dal cerchio riesca ad arrivare al bersaglio. Quanto può arrivare dipende dal tempo di caduta, e la barra della pagina ARMA (capitolo 7, §7.5) mostra lo stesso dato in chilometri. A 800 km/h al suolo o più:

| Caduta senza guida | Circa da | Il bersaglio oltre il cerchio | Il bersaglio prima del cerchio | Di lato |
|---|---|---|---|---|
| 14 s | 1000 m | 2000 m | 1000 m | 750 m |
| 17 s | 1500 m | 2500 m | 1000 m | 1000 m |
| 20 s | 2000 m | 2750 m | 1000 m | 1400 m |
| 25 s | 3000 m | 3000 m | 1000 m | 1600 m |
| 30 s | 4000 m | 2500 m | 1000 m | 1800 m |
| 34 s | 5000 m | 2000 m | 1000 m | 1800 m |

In **LUN** si legge così: da 2000 m è buono tutto fra −2750 e +1000. Oltre i 25 s il primo limite cala perché il laser dura 40 s. La finestra è per scarti presi uno alla volta: più siete di lato, più si restringe. Al bordo laterale il limite sul corto perde il 20%, quello sul lungo arriva a zero: da 3000 m e 1500 di lato il cerchio può superare il bersaglio solo di 120 m. Il motivo è il cercatore: con il laser acceso a T−12 s, un bersaglio troppo di lato sta fuori dai suoi 30° e la bomba non lo vede mai.

**Senza laser** (in raffreddamento, RAFFR sull'MFD) non si guida niente. La finestra è di **±50 m** attorno al cerchio, e la riga LUN dice dove cadrà davvero la bomba.

**La torretta.** Da circa 900 m in giù, in volo diritto, sorvolando il bersaglio la linea di mira gira più in fretta dei 15°/s del brandeggio (§9.5.1): l'HUD non dà il consenso e dice di cabrare. Il calcolo vale per il volo diritto da qui, alla velocità e con l'assetto di adesso. Quindi durante una tirata è prudente, e a manetta piena il consenso può durare pochissimo. Il pilota di prova, a 5,4 km dal bersaglio e a 1190 km/h, tira 4 g e ha il consenso solo da 265 a 300 m, per **0,35 s**; lo coglie perché guarda a ogni passo, e la bomba cade a meno di 1 m dal punto. Chi vola a mano può non vederlo: la riga è un avviso e non nega lo sgancio. Sganciando poco prima, ancora su «TORRETTA NON TIENE», e continuando a salire a 45°, la bomba cade lo stesso sul punto (misurato: da 229 m, a 1 m). Anche **OLTRE** in cabrata può essere falso: lo stesso pilota, sganciando da 500 m con la riga su OLTRE e il cerchio 2,7 km oltre il bersaglio, cade a 0,2 m, perché dopo sale a 45°. La finestra è misurata in volo diritto. È un limite noto di questa versione, da correggere con misure in cabrata.

**Che cosa è misurato e che cosa no.** La tabella viene da 5940 sganci veri col motore (da 1000 a 4800 m, in volo diritto a circa 800 km/h, 11 scarti di lato e 45 lungo la rotta, laser dallo sgancio o solo a T−12) tenendo quello che cade entro 5 m in tutti i casi. In quella griglia, con questa logica, i consensi sono 1992 e il peggiore cade a 2,8 m. Sono **misure del motore, non dati storici**, e dipendono da una **STIMA**: la finezza massima 2 della bomba, per cui non ci sono dati pubblici. Non vanno prese per le prestazioni della KAB-500L vera. Sono provati col volo diritto, non tutti i casi di cabrata.

**La velocità conta.** La tabella vale da 800 km/h al suolo in su. Più piano la bomba arriva meno lontano, e l'HUD e la pagina ARMA stringono la finestra: con k = velocità/800 km/h, il corto si moltiplica per k³, il lungo per k², il lato per k. A 650 km/h da 2000 m si può sganciare fra circa 1450 m prima del cerchio e 660 m dopo; a 400 km/h fra circa 340 m prima e 250 m dopo. Con la manetta di partenza l'aereo perde velocità da solo, e la finestra si stringe con lui. Più veloci di 800 km/h non si allarga, anche se la bomba arriverebbe più lontano: l'HUD resta prudente.

Anche questa regola è una misura del motore. L'ho verificata su 9120 sganci veri con valori non usati per ricavarla: da 240 a 1030 km/h, 5 quote, 4 scarti di lato, due altri punti del teatro. Su 2760 consensi il peggiore cade a 1 m. Prima della regola, su una griglia analoga, 449 consensi su 2776 cadevano oltre 5 m, fino a 6 km.

**Le baie aperte a mano** che dimenticate restano un rischio che «SGANCIO» non guarda: coprono la linea di mira, e la bomba non vede la macchia (§9.2).

Fuori finestra la bomba manca davvero: da 2000 m e 5000 m prima cade a 3,4 km dal bersaglio, da 1000 m e 5000 m prima a 3,5 km, da 2000 m e 1500 m oltre a 1,5 km; a 600 m in volo livellato, con la torretta che non regge, a 128 m. Prima di questa versione il consenso era un cerchio di ±250 m, una regola di gioco, e la guida era gratis: da 1000 m la bomba planava per 8 km.

Con una bomba in volo, l'ultima riga diventa **KAB T−18**, i secondi all'impatto della prima che cade, con una **G** quando il cercatore vede la macchia. Negli ultimi 12 secondi, se non c'è una macchia, lampeggia **KAB SENZA LASER**.

Le bombe rimaste sono sulle strisce delle viste alta, sensore e carta e sul selettore delle stazioni (F7: B1, B2; la
prima parte dalla baia 1). Sull'MFD della torretta, per ogni bomba in volo: «KAB T+8» (secondi dallo sgancio), con una
G quando il cercatore vede la macchia; a sinistra «T-12», i secondi all'impatto della prima che cade, stimati (capitolo 7,
§7.5, che dice anche della pagina ARMA e di AUTO, il laser che si accende da solo a T−12 s).

### 9.5.1 Tenere la macchia fino all'impatto

La bomba guida solo se vede la macchia, e la macchia sta dove guarda la torretta. Tre cose la fanno scappare (le
prove del nodo 6 le hanno trovate tutte):
- **Le baie aperte** coprono la torretta in avanti e in basso (MASCHERATA): richiudetele appena la bomba è partita.
- **Il sorvolo.** Passando sopra il bersaglio la linea di mira gira di V/h radianti al secondo: a 600 m e 950 km/h
  sono 25°/s, più dei 15°/s del brandeggio. La torretta resta indietro e la macchia corre sul terreno, e la bomba le
  va dietro. La bomba vola più lenta dell'aereo: se dopo lo sgancio andate dritti, sorvolate il bersaglio poco prima
  dell'impatto. L'HUD lo avverte prima dello sgancio: «TORRETTA NON TIENE: CABRA» (§9.5).
- **La linea di mira radente.** Bassi e lontani, il raggio sfiora il terreno: la macchia finisce sul primo rilievo
  davanti al bersaglio, anche centinaia di metri prima.

Che cosa funziona: dopo lo sgancio in cabrata, **continuate a salire ripidi** (40–45°) verso il bersaglio e togliete
manetta. Restate dietro la bomba, il bersaglio resta davanti e sotto, e la linea di mira gira piano. Il prezzo è
l'altezza: siete visibili ai radar della batteria per quei venti secondi. Se la bomba mette fuori uso l'HPI che vi
illumina, i suoi missili perdono la guida.

*Perché non si vira via.* In coda, a bassa quota, il bersaglio è a −175° circa, oltre i −160° del brandeggio, che è quello vero della Kaira. La
scelta è presa (4/11/2026): i limiti restano realistici, e la tattica è questa.

## 9.6 Che cosa fa una KAB a una batteria HAWK

La bomba scoppia al suolo. Ogni elemento della batteria ha la sua tabella di vulnerabilità (dossier 16): il soffio
rompe le antenne e gli shelter vicini, le schegge (circa 6500 oltre i 10 g) danneggiano fino a 150–300 m. L'esito di
ogni elemento si estrae una volta per colpo.

| Elemento | Metà probabilità di fuori uso a | Che cosa succede se è fuori uso |
|---|---|---|
| PAR, CWAR | 28 m | il radar si spegne: niente più scoperta da lui |
| HPI | 28 m | **non illumina più**: i missili della sua sezione perdono la guida, la sezione non ingaggia |
| BCC con l'ICC | 20 m | se è l'unico, la batteria non valuta più bersagli nuovi |
| lanciatore M192 | 23 m | i suoi missili sono persi; spesso prende fuoco |
| generatore | 27 m | prende fuoco (per ora senza altre conseguenze) |
| camion M35 | 18 m | prende fuoco |
| terrapieni | — | non si rompono |

Un **danno** che non mette fuori uso per ora è solo annotato. Una KAB a 7 m dall'HPI della sezione A lo distrugge
quasi sempre, danneggia il PAR a 53 m con buona probabilità e lascia intatto l'HPI della sezione B, a 120 m: la batteria
resta con una sezione. Per chiuderla serve la seconda bomba.

Gli elementi fuori uso diventano **relitti** anneriti e piegati, e ogni relitto fa una colonna di fumo nero che il
vento piega; generatori, lanciatori e camion esplodono anche in una palla di fuoco. L'esito di ogni colpo compare per qualche secondo nell'HUD e resta nel registro della missione.

## 9.7 Esplosioni, fumo e scie

Gli effetti usano la rampa del fuoco della palette (tavola 9):
- la **palla di fuoco** scorre dal bianco al giallo, all'arancio, al rosso e diventa fumo; a terra solleva una nube di
  polvere e terra che dura mezzo minuto;
- lo **scoppio di un MIM-23B** in aria è più piccolo, con una nube grigia che resta un quarto di minuto;
- la **scia del MIM-23B** è bianca, sbuffi ogni trentesimo di secondo per tutta la combustione (26 s), che restano
  20–30 s: da lontano vedete da dove arriva e dove va;
- la **fiamma all'ugello** è un punto giallo finché il motore brucia;
- il fumo è a retino, più rado ai bordi e col tempo, e si confonde nella foschia con la distanza; il terreno e i
  modelli lo coprono.

## 9.8 Che cosa non c'è ancora

- Tremolio della macchia, codici del laser, telemetro, nubi e fumo che fermano il laser: per ora la macchia è perfetta.
- Autopilota d'attacco (`Ctrl+A`), salva di due bombe, pagina ARMA dell'MFD, AUTO del laser a 12 s.
- Effetti dei danni sul Prizrak (firma, manovra) e sugli elementi danneggiati ma non distrutti.
- Bombe libere, altre bombe guidate, missili, cannone, contromisure (dossier 03, catalogo).
