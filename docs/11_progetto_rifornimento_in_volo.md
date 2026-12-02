# Progetto: rifornimento in volo

*Del 02/12/2026, sul motore alla 0.89.1 (`main` 34ce61f). Documento di progetto per la voce **F15** del catalogo
(`09_catalogo_e_percorso.md`, «Tappa 1 bis») e per le quattro decisioni aperte di **C14**. I dati vengono dal dossier 34
(`docs/ricerca/34_rifornimento_in_volo.md`); dove il dossier non basta lo dico, e dove ho cercato in rete lo dico con la fonte (§11.1).
Quando scrivo STIMA o PROPOSTA DI GIOCO è una scelta di progetto e non un fatto. Vale la regola: **i limiti reali sono la base, e
solo l'utente li allarga**. Questo documento non cambia il catalogo 09, il piano 07, il manuale né il codice: le modifiche le fa
l'orchestratore dopo l'approvazione. Non contiene codice.*

*Prizrak è un simulatore da computer, di gioco e di studio storico. Tutto ciò che segue resta al livello di gioco: profili di volo,
segnali, stati del mondo, voti, interfaccia. Nessun dettaglio d'impiego oltre ciò che il dossier 34 già riporta da fonti pubbliche.*

*Posto nel percorso: nodi 90 e 91, dopo il primo lotto di F16 (decisione U15 del `docs/10`, accettata il 19/11/2026). Le ragioni
stanno in `docs/10` §8.3: l'appuntamento con la cisterna è un ordine in volo autenticato (nodo 88), la cisterna è un volo del
calendario militare col suo piano e i suoi guasti (nodi 53 e 88).*

---

## 1. Sintesi

### 1.1 L'idea in breve

Il rifornimento in volo entra nel gioco come **addestramento di un programma speciale**, non come routine: nel 1986 un pilota tattico
sovietico che sapesse rifornirsi era un'eccezione e stava su un Su-24M (dossier 34 §2.4). Il Prizrak ha una sonda retrattile dietro
uno sportello, come il Su-24M; la cisterna è **un Su-24M col contenitore UPAZ**, un volo del calendario militare che decolla, va nella
sua zona, gira il suo circuito e rientra, coi suoi guasti; l'incontro è fissato a terra e il comando lo conferma, lo sposta o lo annulla
con un **ordine in volo autenticato**. Il pilota trova la cisterna, si mette in attesa, si porta dietro, sale lungo il tubo e aggancia
il cestello con una chiusura netta e piccola; le luci del contenitore gli dicono dov'è lungo la corsa del tubo; il travaso parte e si
ferma da solo; poi si stacca all'indietro. Lo si fa di giorno e di notte, a basso profilo: **silenzio radio e luci minime**, non bassa
quota (§2.2).

Che cosa si porta a casa il gioco:
- una manovra nuova di volo di precisione, con la fisica dell'aereo che cambia peso sotto il pilota (fino a +34% in pochi minuti,
  dossier 34 §5.3), giudicata come gli esercizi del nodo 71;
- un mondo vivo in più: un aereo amico con un piano coerente, che può guastarsi, rientrare, non trovarsi;
- un prezzo vero in firma (la sonda fuori) e un motivo di gioco per rifornirsi **prima** di entrare e non dopo;
- dopo, missioni lunghe che hanno un senso (Waldheide «in fondo al teatro», P9, P10, P18: `docs/10` §8.3).

Che cosa **non** si porta: nessun rifornimento a bassa quota, nessuna simbologia di rifornimento sull'HUD di serie, nessun Il-78
sopra la RDT nel 1986 (§1.2, R1–R3).

### 1.2 Decisioni che spettano all'utente

**Decise il 02/12/2026: l'utente accetta tutte e dodici le raccomandazioni (R1–R12, colonna «Raccomandazione»).**

Le quattro di C14 per prime (R1–R4), poi quelle trovate scrivendo il progetto. Le motivazioni lunghe stanno nei paragrafi indicati.

| # | Decisione | Alternative | Raccomandazione | Che cosa cambia nel progetto |
|---|---|---|---|---|
| **R1** | **La cisterna** (C14 a; §4.1) | **A**: solo Su-24M con UPAZ; l'Il-78 resta fuori dal 1986 e torna con le missioni che hanno una data dal 1987 in poi (P8 del `docs/10`). **B**: Su-24M di serie, e l'Il-78 come evento raro dichiarato («un equipaggio del centro di Ivanovo distaccato al programma»). **C**: tutte e due alla pari | **A**. Il Su-24M con UPAZ esiste dal 1983 e il reggimento di Brand vola il Su-24M dal 1985 (§11.1); l'Il-78 nel 1986 sono undici aerei in conversione a Uzin, operativi dal 1987, mai documentati sulla RDT (dossier 34 §2.2, §7.2). Con B un'invenzione entrerebbe per far comodo: il principio «una funzione desiderata non allarga i limiti» la esclude, salvo scelta dell'utente | A: un tipo di cisterna, un contenitore, un regime (1600 l/min), un circuito; il modello `u335_il_78` resta com'è. B: in più un secondo tipo (contenitori alari, 900 l/min, 16,4 m dall'asse, scia d'ala), la livrea Aeroflot, l'evento raro col suo generatore e il testo nel volume 3: circa un terzo di nodo in più |
| **R2** | **La quota** (C14 b; §4.3) | **A**: di giorno 4000 m, di notte 4500 m, sempre fuori dalle nubi; mai sotto 2000 m, il minimo provato (dossier 34 §3.3); il basso profilo è silenzio radio, luci minime e sembrare traffico qualunque. **B**: come A, ma il foglio può scendere fino a 2000 m. **C**: rifornimento basso (sotto i 2000 m) | **A**, con il pavimento di 2000 m scritto nei dati della cisterna (sotto non svolge il tubo). La bassa quota non è sostenuta e non nasconde niente: a 2000 m la zona è già in vista del Döbraberg e della Wasserkuppe (dossier 34 §7.3) | A e B differiscono solo nei fogli. C è esclusa dai limiti reali: andrebbe dichiarata finzione e il dossier non la regge |
| **R3** | **L'HUD** (C14 c; §6.7) | **A**: niente sull'HUD; la spia «СЦЕПКА» sul pannello (documentata) e il totalizzatore del carburante che sale. **B**: come A, più una marca di guida verso il cestello, dichiarata inventata, fra gli aiuti disattivabili delle opzioni (spenta di serie, e il debriefing dice «volo non standard») | **A**. Nessun aereo sovietico aveva una simbologia di rifornimento sul visore; il pilota guardava il cestello e le luci del contenitore (dossier 34 §8.4). Una marca sarebbe un apparato inventato | B aggiunge una regola d'aiuto in `RegoleVolo`, una riga nelle opzioni, un disegno nell'HUD e un paragrafo nel manuale |
| **R4** | **Il rosso delle luci del contenitore** (C14 d; §6.6) | **A**: rosso = «non agganciare» o «stacca subito» (per analogia coi contenitori occidentali), giallo = fuori dalla zona buona, verde = nella zona buona; dichiarato nel manuale come scelta del gioco. **B**: il rosso si accende solo per un guasto del contenitore; il resto come A. **C**: il rosso non si usa mai | **A**. Verde e giallo sono sostenuti (dossier 34 §3.4); al rosso serve un significato, e «non agganciare» è il più utile al pilota e il meno inventivo. Il manuale dice che la corrispondenza non è provata | Cambia solo la tabella delle luci e una pagina del manuale |
| **R5** | **Dove sta la sonda** (§5.1) | **A**: sul muso, **un po' a sinistra** dell'asse, davanti al parabrezza, che ruota in avanti e in su da una nicchia chiusa da uno sportello (come il movimento a L del MiG-31B). **B**: sull'asse, come il Su-24M, telescopica | **A**. Il formato dei modelli muove solo parti che **ruotano** attorno a un perno (`data/modelli/FORMATO.md`): una sonda telescopica chiede di allargare il formato e il motore di disegno. Spostata a sinistra la sonda non passa davanti al vetro dell'HUD, e il pilota la vede col cestello (dossier 34 §8.4: «il vetro dell'HUD non deve nascondere il cestello») | B: una traslazione nel formato dei modelli, in `grafica/modello` e in `tools/modelli`, e un controllo che il vetro dell'HUD non copra il contatto |
| **R6** | **Quanto aiuta il gioco nel contatto** (§6.4) | **A**: nessun aiuto: la fisica del cestello e del contatto, con soglie dichiarate STIMA; un livello «indulgente» fra le regole del volo (raggio di presa doppio, soglie di velocità più larghe), come per la struttura (nodo 58). **B**: solo il vero, senza livello indulgente. **C**: contatto automatico entro una sfera | **A**. Il gioco abita le missioni d'addestramento: chi impara ha bisogno di un gradino in più, e il debriefing lo dice | A: una regola numerica in `RegoleVolo` (`rifornimento_aiuto`), da scrivere sul nastro come le altre regole del volo |
| **R7** | **Che cosa costa un contatto sbagliato** (§6.5) | **A**: le conseguenze vere, ma rare e dichiarate: tubo che frusta, cestello strappato che resta sulla sonda (la sonda non rientra: firma alta fino a terra), punta della sonda spezzata, cherosene sul parabrezza, raramente cherosene nella presa. **B**: solo il «non agganciato» e il distacco automatico | **A**: sono i casi documentati (dossier 34 §4.7), e il cestello rimasto sulla sonda è il prezzo di firma che il dossier stesso propone come ragione di gioco | A tocca la sonda come apparato con guasti (come lo sportello del cannone), i sistemi (`danno_componenti`), la firma e il debriefing |
| **R8** | **Dove sta la zona** (§3) | **A**: fra Zeitz, Gera e Altenburg, circa **50,85–51,25° N e 11,95–12,30° E**, col circuito nord-sud di 45 km; dalle 5000 m in giù riservata alla cisterna nell'ora del rifornimento. **B**: la zona del dossier, «a nord di Altenburg» fino a 51,5° N | **A**. La zona del dossier taglia l'avvicinamento di Lipsia-Schkeuditz (51,42° N, 12,22° E, aeroporto vivo del calendario) e arriva fino a Borna, che sta fuori dal teatro; e a est l'avviso del limite della zona scatta a 10 km dal bordo (§2.6) | A: una zona nei dati e un filtro nel calendario militare (§4.4) |
| **R9** | **Di giorno e di notte, e quando** (§7) | **A**: tre esercizi nuovi nella scheda d'addestramento: agganci «a secco» di giorno, rifornimento di giorno, rifornimento di notte (2ª classe, senza luna piena). **B**: due soli, giorno e notte, senza il secco | **A**: è la progressione reale in tre gradini (dossier 34 §4.3) e la notte è «cosa da pochi» (§4.5) | A: un foglio in più, piccolo |
| **R10** | **Il ritrovo** (§6.8) | **A**: a ora e punto fissati sul foglio, a vista di giorno; di notte a vista sulle luci della cisterna, aiutati dall'IRST e dal radar di terra (un rilevamento detto **prima** del decollo); la radio del Prizrak resta muta. **B**: in più, a scelta del pilota, il radar di bordo per la cisterna (emette, e la prova resta) | **A**, con B **già possibile** perché il radar di bordo c'è (nodo 80): non si vieta niente, si giudica. Il sistema di ritrovo RSBN-7S è dell'Il-78 e non c'è sul Su-24M | Nessun apparato nuovo |
| **R11** | **A quali gradini di conflitto** (§7.4) | **A**: come la matrice del `docs/10` §6.1: guerra fredda e crisi di casa, guerra limitata e convenzionale ammesse con una variante (luci spente, cisterna che non aspetta). **B**: solo guerra fredda | **A** | A: il foglio dichiara `[conflitto]` come gli altri |
| **R12** | **Che cosa entra nei serbatoi** (§5.3) | **A**: il carburante della sonda va nei cinque serbatoi interni, riempiti in modo che restino alla stessa frazione l'uno dell'altro (il baricentro resta dove il sequenziatore lo vuole); il serbatoio di baia no. **B**: anche il serbatoio di baia | **A**: il serbatoio di baia è un carico, collegato all'uscita e non al collettore di rifornimento (STIMA: la fonte non c'è); A è il più semplice e lascia il baricentro fermo in AUT | B: una tubazione in più nel modello del carico, e un baricentro che si muove |

Queste dodici non sono indipendenti in due punti: R5-B e R7-A insieme vogliono che il cestello resti su una sonda telescopica, cosa da
disegnare due volte; R1-B porta con sé la scia d'ala dell'Il-78, per cui il dossier non ha numeri (§9.1).

---

## 2. Stato di oggi

Letto nel codice e nei dati il 02/12/2026, alla 0.89.1. Serve a non riprogettare ciò che c'è, e a dire dove il dossier o i documenti
sbagliano.

### 2.1 Il Prizrak: massa, carburante, baricentro

- **Massa**: `DatiAereo` (`engine/nucleo/include/nucleo/volo.hpp`) ha `vuoto` 15 300 kg, `pilota` 100, `carburante_massimo` 9300,
  `carico` 1600; `Aereo::aggiorna_masse` somma vuoto, pilota, carico (o il carico di missione del nodo 75), carburante, zavorra e la
  massa persa per danni; inerzie dalle tabelle per massa. Il dossier 34 §5.3 parte dagli stessi numeri: giusto.
- **Carburante**: nell'`Aereo` è **un numero solo** (`carburante_`). Si toglie (`perdi_carburante`) e si **rimette**
  (`riprendi_carburante`, «la pompa di un serbatoio riaccesa»): un travaso si può già fare con quella funzione, senza toccare il
  modello di volo. Nessun limite superiore in `Aereo`: chi rimette deve fermarsi da sé a 9300 kg.
- **I serbatoi** stanno in `SistemiAereo` (`app/sistemi.{hpp,cpp}`): T0, T1, T2, T3 e ali, **800, 2300, 2400, 2000, 1800 kg**
  (dossier 09 §5.3), con bracci dal baricentro (STIMA) e `dx_baricentro`, che entra nel `ContributoAero::dx_cg` del volo
  (`volo_comandi.cpp`). La sequenza automatica preleva in proporzione e il baricentro resta fermo; quella manuale vuota un serbatoio
  alla volta.
- **Un difetto da sapere prima del nodo 90**: `SistemiAereo::passo` ricava quanto si è bruciato come «quel che c'è nei serbatoi
  aperti meno il carburante dell'aereo». Se il carburante **sale**, in sequenza automatica la differenza negativa fa crescere ogni
  serbatoio **in proporzione a quanto contiene**: un serbatoio vuoto resta vuoto, uno pieno va **oltre la sua capacità** (non c'è
  tetto); in sequenza manuale il carburante in più non entra in nessun serbatoio. Oggi non succede mai (solo il serbatoio di baia
  rimette, e rimette quel che si è appena bruciato). Il travaso ha bisogno d'una funzione di riempimento sua (§5.3).
- **Il serbatoio di baia** (nodo 75, `carico_carburante` in `volo_prova.cpp`) si consuma per primo e rimette nei serbatoi interni:
  per R12-A resta fuori dal rifornimento.
- **La sonda** non c'è da nessuna parte nel codice; il dossier 01 §7.5 la prevedeva («sonda retrattile come sul Su-24M, con
  portello»). La massa a vuoto di 15 300 kg è quella del dossier 09 §5.1, che non la separa.

### 2.2 Modello 3D, parti mobili, firma

- **Il modello** del Prizrak è `data/modelli/prizrak.toml`, generato da `tools/modelli/costruisci.py` (con `velivolo.py` e
  `tools/stile/prizrak_modello.py`): 802 facce; muso a +10,75 m; occhio del pilota a x 4,475 m, z 2,10 m (`data/cockpit/prizrak.toml`);
  il parabrezza davanti arriva a x 6,975.
- **Le parti mobili** sono intervalli di facce che **ruotano** attorno a un perno e a un asse; nessuna traslazione
  (`data/modelli/FORMATO.md`). Le comanda `VoloProva::angoli_prizrak`: porte delle baie, torretta, **sportello del cannone** (nodo 79,
  sulla spalla sinistra a x 3,3, «incernierato in alto, 90° aperto»), elevoni, timoni, carrello, aerofreno. Lo sportello del cannone
  è il precedente esatto della sonda: una parte comandata, con resistenza (`[sportello] cda_m2 = 0.03` in `data/armi/gsh301.toml`),
  tempi, un guasto per usura e una configurazione di firma.
- **La firma** (`data/aerei/prizrak/firma.toml`, generata da `tools/radar/genera_firma.py`) ha le **configurazioni** che si moltiplicano
  quando sono attive: `baie_aperte`, `torretta_fuori`, `carrello`, `aerofreno_1..3`, `flap`, `sportello_cannone` (+6 dB di fronte e da
  sopra), `porta_laterale`. Il volo le accende per indice di nome (`firma_.indice_configurazione`, in `volo_prova.cpp` e
  `volo_mfd.cpp`). Il file dice in fondo: «Non modellati: piloni esterni, **sonda**, portello del cannone: addendi in m², il formato ha
  solo fattori». Due precisazioni: lo sportello del cannone dopo è stato modellato, come fattore; e il formato ha un fattore **per
  banda** (sette valori di `db`), quindi un addendo in m² si traduce in fattori per banda calcolati sulla base frontale (§5.2).
- **I tipi delle cisterne** ci sono già come modelli di famiglia: `data/modelli/unita/u322_su_24_su_24m.toml` (118 facce, senza parti
  mobili, senza contenitore) e `u335_il_78.toml` (128 facce, senza contenitori). Il tipo `SU24` è nel calendario militare
  (`data/traffico_aereo/militari.toml`, 490 kt, FL 10–260, 36 t, 17,6 m d'apertura).

### 2.3 Il calendario militare, i voli vivi, la scia, l'urto

- **Il calendario** (`app/traffico_aereo.{hpp,cpp}`, `data/traffico_aereo/militari.toml`): missioni militari di quattro tipi (`area`,
  `confine`, `orbita`, `trasferta`), con basi, tipi, nominativi, ore, giorni, quote, zone, la radio («GCI_PATTO», «zona», o silenzio) e
  i **guasti** (`abort_militare`: da lì dritto alla sua base). Le missioni d'**evento** (`[[missione_evento]]`, nodo 88) si aggiungono
  in coda agli altri voli con un loro sale d'estrazione, così i voli di sempre restano identici: è il posto naturale della cisterna.
  L'**orbita** (E-3, ricognitori) è già un circuito fra due punti a quota fissa: la forma del circuito della cisterna c'è.
- **Il Su-24 vola già nel margine orientale**: `BOMB_SOV` da Großenhain, zona 50,8–51,8° N e 12,0–13,6° E, a 300 m sul suolo. Basi della
  RDT nel calendario: Köthen, Merseburg, Zerbst, Altenburg (fuori dal teatro, 12,51° E), Allstedt, Holzdorf, Großenhain, Sperenberg.
  **Brand non c'è** (§4.1).
- **Altri voli alla quota del rifornimento**: `REGG_MIG23` a **5000 m** in 51,0–52,4° N, 11,4–13,0° E; `METEO_SOV` a 4000 m da 51,3° N;
  `TRASPORTO_SOV` e `FLUSH` a 3000 m. La zona del rifornimento va riservata (§4.4).
- **I voli vivi** (`app/voli_vivi.{hpp,cpp}`, nodo 52): entro 40 km un volo smette di essere una funzione del tempo e diventa una
  cinematica «attiva» con virate vere (rollio limitato a 25°, 5°/s; velocità che insegue il piano); entro 8 km i **civili** diventano
  «pieni», a sei gradi di libertà col SAU. **I militari restano attivi** («il modello è da aereo di linea»). Per la cisterna la
  cinematica attiva basta (tiene quota, prua e velocità senza ballare), ma non ha turbolenza né reazione al ricevitore: serve una
  guida sua (§4.2).
- **La scia** (nodo 51, `VoloProva::cielo_incontri`): due vortici dietro ogni volo, campionati **da 5 s a 170 s** dietro di lui. A
  20–30 m dietro la cisterna, dove sta il ricevitore, **non c'è nessuna scia**: il campione più vicino è a 5 s, cioè a circa 750 m.
- **L'urto**, nello stesso posto: un **cilindro** di raggio «mezza apertura del volo + 7 m» e altezza ±10 m. Dietro un Su-24M (8,8 + 7 =
  **15,8 m**) il ricevitore in travaso, che il tubo lascia avanzare per 14 m, entra nel cilindro e **si schianta** dentro la finestra
  lecita. Da cambiare prima di tutto (§6.3).
- **Il «quasi incontro»** (sotto 300 m, fatto «Vicino»), la scia sentita (fatto «Scia») e **«chi vola può vederti»** (l'equipaggio ti
  vede, scansa e lo riferisce al controllore) varrebbero anche per la cisterna, che invece ti aspetta: vanno esclusi per lei.
- **La cella radar**: `Radar::chi_copre` (nodo 49) fa già ciò che il dossier 34 §7.3 descrive come valutazione: per chi non risponde
  al secondario, dentro fascio e risoluzione l'eco più debole non esce. Un Su-24M non risponde all'interrogatore occidentale
  (`risponde_est`): il Prizrak a 20 m dalla cisterna sta nella sua eco **senza codice nuovo**. Va solo provato (§9).

### 2.4 Ordini in volo, eventi, radio

- **Gli ordini in volo** (`app/eventi_teatro.hpp`, `app/volo_ordini.cpp`, nodo 88): forme `richiamo`, `attesa`, `prosegui`, `avviso`;
  autentica con la sfida e il codice della carta del giorno; trasmessi dal comando GRANIT sul canale 20, ripetuti tre volte ogni 40 s;
  arrivano solo a radio accesa, sul canale giusto e se il raggio passa (`EtereRadio::collegamento`). **Non toccano il volo**: scrivono
  nel registro e nella striscia della radio e tengono i fatti per il giudizio «Obbedienza». Il «cambio di compito» manca (README,
  nodo 88, «non fa ancora»): l'appuntamento è un ordine nuovo di quella famiglia.
- **Gli eventi di teatro** (`genera_eventi`) sono una funzione pura di seme, data e contatore, con una serie per genere (numeri fissi
  1–4; il prossimo libero è il 5).
- **La radio**: `volo_radio.cpp` fa ascoltare al Prizrak la sintonia e la guardia; il **tasto 5 delle manette** emette e «chi è in
  frequenza lo sente, e resta un fatto». Il Prizrak non pronuncia frasi libere: il gioco sceglie la frase (WILCO, CAN NOT, MAYDAY, il
  «ricevuto, eseguo» dell'ordine). La leva SILENZIO c'è (`radio_silenzio`).

### 2.5 Luci, HUD, avvisi, comandi

- **Le luci del Prizrak**: manopole «navig» (spente, deboli, forti) e «formaz» (sul dorso, fioche), disegnate come punti luce
  (`luci_ora_` in `volo_prova.cpp`) e lette dalla difesa (`luci_bordo`), dai civili e dai segnali d'intercettazione. **Il Prizrak non ha
  fari** (`caccia_segnali.cpp`). La palette ha già **rosso, giallo, verde e bianco** in quattro gradini per le spie (`blocco::SPIE`,
  `tools/stile/palette.py`): le tre luci del contenitore non chiedono colori nuovi.
- **Le luci dei voli del calendario** di notte: sempre tutte (navigazione, lampeggiante, strobo, faro sotto i 10 000 piedi). Non c'è un
  volo «a luci minime»: per la cisterna va aggiunto.
- **L'HUD** e gli **avvisi corti** (`avvisi_hud.cpp`, tabella delle frasi in due righe di sedici lettere): una frase nuova del registro
  vuole la sua riga nella tabella, o va nel ripiego.
- **Il pannello** (`data/cockpit/prizrak.toml`) ha l'Ekran, le spie PERICOLO e ATTENZIONE, il carburante totale e per serbatoio, la
  sequenza dei serbatoi; non ha una spia «СЦЕПКА» né una leva della sonda.
- **I comandi** (`data/comandi/comandi.toml`, `app/comandi_dati.cpp`): i clic sui pannelli vanno sul nastro come punti dello schermo
  (regola `pannelli_0831`): una leva nuova deve stare in un posto libero, o sposta i clic dei nastri vecchi.

### 2.6 Esercizi, compiti, regole, nastri, terreno

- **Gli esercizi** (`app/esercizio.{hpp,cpp}`, `data/addestramento/es01–es15`): fasi con una condizione di fine e misure col voto
  dalle soglie del 5, del 4 e del 3; zona dell'esercizio; guasti dell'istruttore. Le misure sono molte (quota, velocità, inclinazione,
  traccia, emissioni, configurazione, aspetto rispetto a un radar…); mancano quelle relative a un altro aereo. Un esercizio che usa il
  calendario c'è già (es11, l'E-3).
- **I compiti** (nodo 87, `volo_compiti.cpp`): tratti di «misura» e «presenza» costruiti sulle fasi degli esercizi.
- **Le regole** (`app/regole.hpp`): una per nodo (`eventi_088`, `firma_089`, `correzione_0891`), spente in `scena_replay.cpp` per i nastri
  di versione precedente, non scritte sul nastro. **Impronta del pilota di prova su «Porta aperta»: `B11DD66B7D36DB3C`**, 28 776 passi,
  PARZIALE 3 (README del motore, 0.89.1).
- **Il nastro** (`app/replay.hpp`): intestazione (versione, missione, impronta dei dati, seme, piano, regole, stato del teatro, carico,
  interfaccia, gradino) e i soli passi in cui i comandi cambiano; i comandi sono bit di `ComandiBanco`.
- **Il teatro**: 48,95–52,25° N, 7,35–12,45° E (`docs/00_VISIONE.md`, nodo 17). **Oltre il limite la missione finisce**, e l'avviso
  scatta a 10 km dal bordo (`avvisi_limite`): verso est il margine utile finisce di fatto a circa **12,30° E**, non a 12,45°.

### 2.7 Dove il dossier 34 o i documenti sbagliano, visti dal codice

| Dove | Che cosa dice | Che cosa c'è |
|---|---|---|
| Dossier 34 §7.3 | margine orientale «largo circa 38 km», fino a 12,45° E | l'avviso del limite a 10 km dal bordo lo porta a circa 28 km, fino a 12,30° E |
| Dossier 34 §7.3 | zona «Zeitz – Altenburg – Weißenfels – **Borna**», 50,9–51,5° N | Borna (12,50° E) è fuori dal teatro; a 51,42° N c'è **Lipsia-Schkeuditz**, aeroporto vivo del calendario civile (`LEJ` in `rete.toml`), che la zona del dossier non nomina |
| Dossier 34 §8.3 | zona «a nord di Altenburg» | è il settore d'avvicinamento a Lipsia e la zona dei MiG-23 a 5000 m (`REGG_MIG23`): la zona va spostata a sud-ovest e riservata (R8) |
| Dossier 34 §7.3 | «il ricevitore non si separa: un'eco sola», come valutazione | il codice lo fa già (`Radar::chi_copre`, nodo 49), come diceva il `docs/10` §2.4 |
| Dossier 34 §9 domanda 1 | i Su-24 della RDT erano della serie M nel 1986? non trovato | **risolta in parte** (§11.1): il 116° gv. BAP di Brand passa al Su-24M nel 1985; il 497° di Großenhain riceve dal 1985 i Su-24 di prima serie (Fencer-B/C) lasciati da Brand. La cisterna con UPAZ, che vuole il Su-24M, viene quindi **da Brand**, non da Großenhain come il `BOMB_SOV` di oggi |
| `firma.toml`, in fondo | «sonda: addendo in m², il formato ha solo fattori» | il formato ha fattori **per banda**: un addendo si traduce (§5.2) |
| `docs/09` F15 | «firma più alta quando è fuori»; «Il-78 e Su-24M se la ricerca li conferma» | la firma alta sì; l'Il-78 la ricerca non lo conferma per il 1986 (R1) |
| `docs/10` §6.1 | rifornimento ammesso in guerra limitata e convenzionale | sì, ma in guerra aperta il calendario spegne le luci e chiude il cielo civile: di notte senza luci della cisterna il dossier dice che il rifornimento è duro (34 §4.5): la variante va scritta (§7.4) |

---

## 3. La zona di rifornimento

**Proposta (R8-A)**: un rettangolo **50,85–51,25° N, 11,95–12,30° E**, fra Zeitz (51,05; 12,14), Gera (50,88; 12,08) e Altenburg
(50,99; 12,43, appena fuori a est). Circuito della cisterna **nord-sud, due tratti dritti di 45 km** a 12,05° E e 12,20° E circa, con
virate a sinistra ai due capi. A 550 km/h un tratto dura **circa 5 minuti** (CALCOLO): bastano per 3000 kg dal Su-24M (2,4 minuti di
travaso, dossier 34 §5.4) e, con l'aggancio all'inizio del tratto, per 6000 kg (4,8 minuti). Un pieno dall'Il-78 (8,5 minuti) **non**
ci starebbe senza una virata agganciati, che il dossier non documenta (§8.3 del dossier): un argomento in più per R1-A.

Che cosa sta attorno, letto nei dati:
- **Lipsia-Schkeuditz** a 51,42° N: il bordo nord della zona ne resta a circa 19 km (CALCOLO), fuori dall'avvicinamento a 3000–4000 m
  che il calendario fa da est e da ovest (pista 283°). Da verificare nel nodo 90 con le rotte d'arrivo vere del calendario (`LEJV`).
- **Il corridoio sud per Berlino** passa a questa longitudine fra 51,9 e 52,1° N (CALCOLO sulla linea Mansbach–Tegel di `rete.toml`), sotto
  i 9500 piedi: 70 km a nord. Lontano.
- **Il confine interno**: la sporgenza di Hof sta a circa 70 km a sud-ovest; Döbraberg a circa 90 km, Wasserkuppe a circa 165 km. La
  zona è in vista radar da 2000 m in su (dossier 34 §7.3): non la si nasconde, la si rende normale.
- **Merseburg** (51,36° N, 11,96° E) e **Altenburg** (12,51° E): campi della 16ª armata. Il Su-24M vi passa vicino come un tattico
  qualunque.
- **Il limite del teatro** a 12,45° E: il tratto orientale a 12,20° E ne resta a 17 km, fuori dall'avviso dei 10 km anche con la virata
  verso est (raggio a 550 km/h e 30° d'inclinazione: circa 4,1 km, CALCOLO).

**Dalla Sosna**: circa 100 km verso est-nordest (CALCOLO), una dozzina di minuti a 4000 m. **La zona è riservata** nell'ora del
rifornimento dai 2000 ai 6000 m (§4.4): è il modo vero di separare un rifornimento dal resto del traffico militare, e nel gioco è un
filtro sul calendario, non un evento.

**Senza terreno nuovo**: sì. Il riquadro è nel teatro di oggi; la cisterna arriva da fuori, da est (§4.1), come i voli «fissati» del
calendario che entrano già in quota.

---

## 4. La cisterna: un volo del calendario

### 4.1 Chi è e da dove viene

- **Un Su-24M del 116° gv. BAP di Brand** (circa 52,03° N, 13,75° E, fuori dal teatro; base da aggiungere a `militari.toml` fra le
  `[[base]]`), col contenitore UPAZ all'ottavo punto, sotto la fusoliera (dossier 34 §2.3). Che a Brand ci fossero contenitori e
  equipaggi abilitati nel 1986 **non è documentato**: è la stessa riserva del dossier per tutti i reparti (§2.3, fonte debole [B]), e il
  manuale la scrive così. Il programma speciale lo spiega: la cisterna è distaccata al programma, non è l'attività del reggimento.
- **Nominativo** del Patto in stile con quelli del calendario («505», «520»), inventato e dichiarato; radio «GCI_PATTO» o silenzio.
- **Tipo nel calendario**: il `SU24` che c'è, con una sua variante «SU24M_UPAZ» per massa e firma se serve (la cisterna porta due PTB:
  massa e σ più alte; STIMA). Il modello `u322` va arricchito d'un contenitore sotto la fusoliera con la sua finestra di coda e tre luci,
  e del tubo e del cestello come oggetti a parte (§6.1).
- **Quanto cede**: la quantità impostata dall'operatore (il foglio dell'esercizio la scrive: 3000 kg di giorno, 2000–3000 di notte); il
  massimo è ~9000 kg col pieno e due PTB, **[B]** (dossier 34 §2.3).

### 4.2 Piano, circuito, IA

**Il piano** (una `[[missione_evento]]` di tipo nuovo, per esempio `rifornimento`, o un'`orbita` con l'evento):
1. decollo da Brand all'ora che il foglio fissa meno il trasferimento (circa 160 km, 20 minuti: CALCOLO); salita a 6000 m e trasferta;
2. ingresso nel teatro da est, già in quota, discesa alla quota del rifornimento sopra la zona;
3. **circuito** nord-sud alla quota e alla velocità del foglio (4000 m e 550 km/h di giorno; R2), con virate a sinistra; tubo svolto
   sul tratto dritto, riavvolto in virata (STIMA: il dossier non dice se si virasse agganciati; §9.1);
4. finestra d'attesa di **20 minuti** dall'ora fissata (PROPOSTA DI GIOCO), poi rientro a Brand, con o senza contatto.

**La cisterna vicina** (entro 40 km) non segue la cinematica dei voli vivi ma una **guida sua**, deterministica, da cinematica a
punto (come i voli attivi, senza sei gradi di libertà, che costano e qui non servono):
- tiene **quota, prua e velocità** del circuito con errori piccoli e lenti: è il «pilota della cisterna che vola dritto» del dossier
  (§4.1 punto 1 e §4.2); la turbolenza la sposta poco (è pesante) e la si prende dalla stessa estrazione del Prizrak, con un seme suo;
- **sa che arrivi**: quando il Prizrak è in attesa, scalato e 50 m sotto, accende le luci del contenitore e svolge il tubo;
- **se il Prizrak sbaglia**: a velocità relativa forte o a un urto vicino (§6.5) l'operatore interrompe (il contenitore lo fa da sé
  oltre i 3 m/s, dossier 34 §3.3); dopo **tre tentativi** falliti la cisterna riavvolge e dice (in silenzio radio: luce rossa fissa, R4)
  che per oggi è finita (PROPOSTA DI GIOCO, dal dossier §8.3: «tre tentativi concessi»);
- **se il Prizrak è troppo vicino fuori dalla fila** (sopra, di lato, davanti: rischio d'urto vero) la cisterna non manovra: tiene la
  linea, come fa una cisterna vera, e la responsabilità è del ricevitore (dossier 34 §4.1 punto 1: «durante il rifornimento comanda il
  capo equipaggio del ricevitore»);
- a travaso finito riavvolge solo quando il ricevitore è a più di 50 m (la frusta del tubo, §4.7 del dossier).

### 4.3 Quota e velocità

Dentro i regimi provati (dossier 34 §3.3: 2–7,5 km, 400–600 km/h) e il film (4–7 km, 450–520 km/h):
- **giorno**: 4000 m, 550 km/h indicati (il dossier §8.3); **notte**: 4500 m, 520 km/h (STIMA, sopra la nube bassa più frequente e
  lontano dai 5000 m dei MiG-23 che la zona riservata comunque esclude);
- **fuori dalle nubi**: se il meteo del giorno mette nubi alla quota del foglio, la cisterna sale o scende di 500 m entro 2000–6000 m;
  se non trova un livello libero, non svolge il tubo e il comando avvisa (§6.8);
- **pavimento 2000 m**: sotto non svolge il tubo (R2).

Le velocità del dossier non dicono se sono indicate o vere; si prendono indicate (STIMA del dossier §4.2). Il vento muove la massa
d'aria di tutti e due: la cisterna tiene la velocità **rispetto all'aria**, non al suolo (oggi i voli del calendario hanno un piano
rispetto al suolo): da sistemare nella guida della cisterna, perché la fisica del cestello lavora nell'aria (§6.2).

### 4.4 La zona riservata nel calendario

Quando un foglio dichiara un rifornimento, la generazione del calendario militare non manda **nessun altro volo** nel riquadro della
zona fra 2000 e 6000 m dall'ora d'inizio meno 15 minuti alla fine della finestra più 15 (PROPOSTA DI GIOCO). Implementazione: un
filtro sui punti delle missioni d'area e di trasferta generate (si spostano fuori, o di quota) **solo a regola accesa e solo per un
foglio col rifornimento**; il calendario di tutti gli altri voli resta identico (prova del nodo 90, §9). I civili non ci passano già
(nessuna aerovia lì sotto i 6000 m: da verificare sui dati nel nodo 90).

### 4.5 Guasti della cisterna

Dal calendario (gli stessi meccanismi dei militari, nodi 53 e 88) e dal dossier 34 §4.7. Probabilità tutte **STIMA**, dal seme:
| Guasto | Quando | Effetto | Che cosa arriva al Prizrak |
|---|---|---|---|
| non parte (guasto a terra) | prima del decollo | la cisterna non c'è | ordine autenticato del comando: «cisterna non disponibile, rientrare» (o proseguire senza: decide il foglio) |
| rientra (abort) | in trasferta | `abort_militare`: dritto a Brand | come sopra, all'ora del guasto più il tempo di passarlo (3–6 minuti, STIMA) |
| il tubo non si svolge | in zona | luci spente, niente cestello | si vede: niente cestello; poi l'ordine di rientrare |
| una luce del contenitore spenta | di notte | il pilota perde un riferimento | si vede |
| travaso che non parte (valvola) | all'aggancio | «СЦЕПКА» accesa, il carburante non sale | si vede sul totalizzatore; il pilota stacca |
| cherosene dalla giunzione | in travaso | il parabrezza si vela (difetto «mai eliminato» del Su-24M, dossier 34 §2.3) | si vede: la vista davanti cala per alcuni minuti (come la pioggia sul vetro che c'è) |

---

## 5. Il Prizrak: sonda e linea del carburante

### 5.1 La sonda (R5)

- **Dove**: sul muso, davanti al parabrezza e **a sinistra** dell'asse (circa x 8,0–8,5 m, y −0,5 m, STIMA), in una nicchia chiusa da
  uno sportello incernierato dietro. Uscendo **ruota in avanti e in su** attorno a un perno trasversale fino a portare la testa circa
  1,5 m avanti al muso e 0,8 m sopra la sua linea (STIMA), nel campo visivo del pilota a sinistra del vetro dell'HUD. È la forma a L
  del MiG-31B (dossier 34 §6, «a sinistra davanti al parabrezza, a L»; quella del MiG-31B è dopo il 1986, ma la forma è nota); sul
  Su-24M era sull'asse (§6). Che una sonda stia su un aereo a bassa firma col suo sportello è già nel dossier 01 §7.5.
- **Due parti nuove** nel modello: `sportello_sonda` e `sonda` (con la testa), generate da `tools/modelli/velivolo.py` come lo
  sportello del cannone, e lette da `angoli_prizrak`. Il disegno tecnico delle tavole (`tools/stile/tavola_prizrak.py`) le mostra fuori e
  dentro: sono «disegni e modello aggiornati» di F15.
- **Tempi**: fuori in 5 s, dentro in 7 s (STIMA del dossier §8.2, 4–6 e 6–8 s); sportello per primo, poi la sonda. Idraulica: il
  terzo impianto sul Su-24M; il Prizrak ne ha due (`impianti_idraulici`): con uno solo la sonda va a metà velocità, con nessuno resta
  dov'è (come gli attuatori di volo).
- **Velocità massima a sonda fuori**: 700 km/h indicati (STIMA del dossier §8.2); oltre, un avviso; oltre 800 km/h lo sportello si
  deforma e non si chiude più (guasto come lo sportello del cannone; STIMA).
- **Il faro della sonda** (dossier 34 §6: fari per illuminarla sul Su-24M): una luce bianca fioca che illumina testa e cestello di notte,
  con un suo interruttore; per la difesa conta come le luci di formazione (`luci_bordo`), perché si vede da vicino (STIMA). È la sola
  luce nuova del Prizrak.
- **Comando**: una leva SONDA (FUORI / DENTRO) e l'interruttore FARO SONDA sul pannello sinistro, in un posto libero (§2.5); un tasto
  per la leva, che va nel manuale (tre volumi), nell'appendice A, nella mascherina e nella scheda comandi delle opzioni.
- **Massa**: **inclusa** nei 15 300 kg a vuoto, che il dossier 09 §5.1 non divide e che il dossier 01 dava già con la sonda (STIMA del
  dossier 34: 70–100 kg). Non cambia nessun numero di oggi, e quindi non cambia l'impronta (§8). Il baricentro con la sonda fuori si
  sposta di meno d'un centimetro (CALCOLO: 15 kg di sonda per 1,5 m su 20 t): si trascura, dichiarato.
- **Resistenza a sonda fuori**: `cda_m2` 0,05 (STIMA, l'ordine dello sportello del cannone più il tubo della sonda), attraverso il
  `ContributoAero` del passo e non `aggiungi_resistenza` (che resta per sempre): a sonda dentro il contributo è zero, e il volo è bit per
  bit quello di prima.

### 5.2 La firma con la sonda fuori

Una configurazione nuova **`sonda_fuori`** in `firma.toml`, scritta da `genera_firma.py` **in fondo** al file (gli indici delle altre
non cambiano). Il dossier 01 §7.9 dà **+0,1–0,3 m² frontali [B]**, senza fonte; la proposta prende 0,2 m² e lo traduce in un fattore per
banda sulla base frontale di quella banda:
- in banda X la base frontale è −15 dBsm (0,032 m²): +0,2 m² vale ×7 circa, **+8,6 dB** (CALCOLO);
- in VHF la base frontale è 0 dBsm (1 m²): +0,2 m² vale ×1,2, **+0,8 dB** (CALCOLO);
- settore: di fronte e da sopra (0–60° d'azimut, −10…+90° d'elevazione), come lo sportello del cannone; da sotto la copre il muso
  (STIMA).

Va acceso **anche quando lo sportello è aperto e la sonda non ancora fuori**, come `torretta_fuori` col moto. Il prezzo vero è quello
del dossier: un cestello rimasto sulla sonda o uno sportello che non si richiude lasciano la firma alta fino a terra (§6.5). In
proporzione: durante il rifornimento il Prizrak sta nell'eco della cisterna (§2.3), quindi la sonda conta **prima e dopo**, non durante.

### 5.3 La linea del carburante e i serbatoi (R12)

- **La linea** va dalla sonda al collettore di rifornimento a pressione, lo stesso del rifornimento a terra (come sul Su-24M, dossier 34
  §8.2); in gioco non è una cosa che si disegna né che si guasta da sola: si guasta se la colpisce una scheggia (il sistema
  «carburante» di `SistemiAereo` c'è già).
- **Il riempimento**: una funzione nuova di `SistemiAereo` («rifornisci», per esempio) che riceve i kg del passo e li divide fra i
  serbatoi **aperti e non isolati** in modo da portarli tutti alla **stessa frazione** della loro capacità (prima i più vuoti in
  proporzione), con il tetto della capacità; rimette nell'`Aereo` solo ciò che è entrato. Così in AUT il baricentro resta dove lo vuole
  il sequenziatore; in MAN, dove il pilota ha già spostato il baricentro, lo riporta verso il nominale. Un serbatoio isolato (forato)
  **non** si riempie: il carburante andrebbe fuori dal foro.
- **Il difetto del §2.1** (carburante che sale e serbatoi oltre capacità) va chiuso nello stesso nodo: il calcolo di `passo` deve
  sapere che quella differenza è un riempimento e non un consumo negativo. A regola spenta tutto resta com'è.
- **Quando il ricevitore è pieno**: il travaso si ferma alla quantità dell'operatore **o** a serbatoi pieni (9300 kg); la portata cala
  negli ultimi 500 kg (dossier 34 §5.4: «il ricevitore accetta meno a serbatoi quasi pieni»; la curva è STIMA).
- **Il totalizzatore** sul pannello del carburante sale; le misure per serbatoio anche.

### 5.4 Il volo che cambia sotto il pilota

Niente di nuovo da scrivere: la massa sale col carburante (`aggiorna_masse`), le inerzie con lei, l'incidenza e la manetta d'equilibrio
seguono (dossier 34 §5.3). È la parte di fisica che c'è già e che rende il rifornimento difficile per davvero: da 18 a 25 t a 550 km/h
e 4000 m l'incidenza cresce di qualche grado e la resistenza indotta di circa l'80% (CALCOLO del dossier). **Da verificare nel nodo 90**:
che a 4500 m, 25 t e 520 km/h il Prizrak tenga la cisterna senza postbruciatore (dossier 34 §5.3, ultimo punto); se non ce la fa, la
quota di notte scende a 4000 m.

---

## 6. Cestello, contatto, segnali

### 6.1 Tubo e cestello come oggetti

Il tubo e il cestello non sono parti del modello della cisterna: sono **due oggetti del mondo** legati al contenitore, con uno stato nel
passo (dove sta la testa del cestello, la sua velocità, quanto tubo è fuori). Il disegno: il tubo come una spezzata di pochi segmenti
fra la coda del contenitore e il cestello (la freccia, §6.2), il cestello come un tronco di cono a traliccio in pochi poligoni, le tre
luci attorno alla finestra di coda del contenitore. Il diametro del cestello **non è noto** (dossier 34 §3.2): 0,6 m di bocca, STIMA
dichiarata.

### 6.2 La fisica del cestello (livello di gioco, deterministica)

Il cestello è leggero (40 kg) e sta dove lo mette l'aria (dossier 34 §5.1). Il modello proposto, a **passo fisso** come tutto il resto:
- **Posizione d'equilibrio**: dietro la coda del contenitore, a una distanza pari al tubo svolto (26–28 m; per l'UPAZ 28 m, dossier §3.1)
  e sotto l'asse del contenitore d'un angolo che cala con la pressione dinamica, da 19° a 10° fra 170 e 250 nodi indicati (dato **NASA**
  su un contenitore americano, dossier §5.1, usato come ordine di grandezza: STIMA); la freccia di 4,5 m del dossier (§3.3) è coerente
  con questi angoli.
- **Moto**: un oscillatore smorzato attorno all'equilibrio (pendolo di 28 m, periodo di qualche secondo, smorzamento forte: l'UPAZ fu
  disegnato per stabilizzarlo, §5.1 del dossier), spinto da:
  - **la turbolenza** dell'aria alla quota del rifornimento, dalla stessa turbolenza di Dryden del modello di volo (nodo 39) con un seme
    suo; a quote medie il modello usa oggi la σ dei 300 m (STIMA dichiarata nel codice): va guardato che non sia troppo forte a 4000 m;
  - **l'onda di prua del ricevitore**: entro pochi metri dal muso del Prizrak il cestello viene spinto via e in su; avvicinarsi da dietro e
    da sotto lo riduce (dossier §5.1, analogia occidentale [M]). Forma e intensità: STIMA, da tarare volando;
  - **la scia della cisterna**: dietro un Su-24M è debole e il dossier non ha numeri; una lieve corrente verso il basso dietro il
    contenitore e nulla più (STIMA). La scia lontana del nodo 51 resta com'è e si spegne per la cisterna dentro i 300 m (§6.3).
- **Il tamburo**: svolge e riavvolge; dopo il contatto tiene il tubo teso seguendo il ricevitore avanti e indietro per i **14 m** della
  zona di travaso, fino a **±2,5 m/s** di velocità relativa; oltre **3 m/s** o a tubo tutto fuori interrompe (dossier §3.3, due fonti per i
  3 m/s, una per gli altri numeri).

Tutto in metri e secondi nei dati (`data/aerei/cisterne/upaz.toml`, per esempio), riga per riga col suo grado di confidenza: [M, una
fonte] per i numeri della «Zvezda» via airwar.ru; [A] per i NASA ma su un altro contenitore; STIMA per il resto.

### 6.3 Ciò che va spento vicino alla cisterna

Per la sola cisterna del rifornimento, e solo a regola accesa:
- **l'urto a cilindro** (§2.3) si sostituisce con un urto **per volumi**: fusoliera, ali e contenitore della cisterna come pochi solidi
  (scatole o capsule dal modello `u322`), e il Prizrak come i suoi; il tubo e il cestello urtano solo la sonda e il muso (§6.5). Per tutti
  gli altri voli il cilindro resta (impronta e nastri vecchi);
- il **«quasi incontro»**, la **scia sentita** e **«chi vola può vederti»** non valgono per la cisterna, che ti aspetta: niente fatto «Vicino»,
  niente scansare, niente rapporto al controllore. Restano per tutti gli altri voli, compresi quelli che passano attorno alla zona.

### 6.4 Il contatto (R6)

La testa della sonda entra nella bocca del cestello quando è **entro il raggio di presa** (0,3 m dal centro della bocca, STIMA dal
diametro proposto) e la **velocità di chiusura** lungo l'asse del cestello è nella forbice buona:

| Chiusura | Esito | Fonte |
|---|---|---|
| sotto 0,7 m/s | aggancio incompleto: niente travaso, o perdita; si ritenta | analogia occidentale [M] (dossier §4.7) |
| 0,7–2,5 m/s | **aggancio**: il tamburo recupera il tubo, «СЦЕПКА» si accende su tutti e due gli aerei, il travaso parte da solo | 1,5 m/s nominale sull'UPAZ [M, una fonte]; la forbice è STIMA |
| 2,5–4 m/s | aggancio con tubo che oscilla: una volta su quattro il tubo frusta e il cestello si strappa (§6.5) | STIMA |
| oltre 4 m/s, o di traverso oltre 1 m/s | niente aggancio; la punta della sonda può spezzarsi (una volta su tre, STIMA) | analogia occidentale [M] |

Il livello **indulgente** (R6-A) raddoppia il raggio di presa e allarga la forbice a 0,4–3,5 m/s, e il debriefing lo dice. Tutte le
estrazioni («una volta su quattro») sono funzioni del seme della sortita e del numero del tentativo, non dell'orologio.

**In travaso** il ricevitore resta nella finestra (per il Tu-95MS: +1 m sopra, −3,5 m sotto la linea del tubo; di lato i riferimenti a
vista; in distanza dentro le luci verdi, dossier §4.1 punto 7; per un tattico dietro un Su-24M i numeri **non sono noti**: si usano questi,
dichiarati). Fuori dalla finestra in distanza (tubo tutto fuori o tutto dentro) o in velocità (oltre 3 m/s) il contenitore interrompe.

**Il distacco**: si arretra a più di 3 m/s (dossier §3.3), poi si scende e ci si sposta di lato (§4.1 punto 8). Riavvicinarsi a travaso
finito col tubo che oscilla è pericoloso (la frusta).

### 6.5 Contatti sbagliati e conseguenze (R7)

| Caso | Quando | Conseguenza |
|---|---|---|
| **Cestello strappato** che resta sulla sonda | frusta del tubo (chiusura troppo forte), distacco di traverso | la sonda **non rientra**; la firma `sonda_fuori` resta fino a terra (più un po': il cestello è un traliccio di metallo, ×1,5 in più STIMA); la cisterna non può più rifornire nessuno. Il dossier §8.2 lo propone come ragione per rifornirsi prima di entrare |
| **Punta della sonda spezzata** | chiusura troppo forte o di traverso | niente più rifornimenti; la sonda rientra. Precedente: il Su-24M del comandante di reggimento, giugno 1988, atterraggio forzato per poco carburante (dossier §4.7) |
| **Cherosene sul parabrezza** | in travaso o al distacco | vista davanti velata per minuti (come la pioggia sul vetro) |
| **Cherosene nella presa** | al distacco, raro (dossier: [B], da tenere «raro e dichiarato») | pompaggio d'un motore (il meccanismo c'è, `motore_pompaggio`) |
| **Urto col tubo o col cestello** sul muso fuori dalla sonda | avvicinamento troppo alto o di lato | un colpo al sistema «rivestimento» (firma più alta) e, raramente, al parabrezza |
| **Urto con la cisterna** | troppo avanti, troppo alto | lo schianto vero, coi volumi (§6.3); tutto il resto della sortita è fallito |

Il voto ne tiene conto per esercizio (§7.3). **Non** si inventano altri guasti per fare spettacolo.

### 6.6 Le luci del contenitore e gli altri segnali (R4)

| Luce | Significato | Confidenza |
|---|---|---|
| **verde** | nella zona buona della corsa del tubo: travaso possibile o in corso | sostenuto [M, una fonte]: «la distanza si tiene dentro le verdi» |
| **gialla** | fuori dalla zona buona, troppo avanti o troppo indietro | sostenuto [M, una fonte]: «nel giallo non è sicuro» |
| **rossa** | non agganciare, o stacca subito; fissa a fine attività | **PROPOSTA DI GIOCO** (R4-A), analogia occidentale non provata |

Prima del contatto (cestello fuori, nessun aggancio): **verde lampeggiante** «pronto» (PROPOSTA, perché la sequenza prima del contatto non
è nota, dossier §9 domanda 2). Fisse o lampeggianti in travaso: non noto; si propongono fisse. Il manuale lo scrive. Gli altri segnali
senza radio, tutti documentati: **«СЦЕПКА»** acceso all'aggancio; **il battito d'ali** di saluto al distacco (il gesto c'è già, nodo 84.1:
`gesti_`); il **ritrovo a ora fissata**.

### 6.7 Il pannello e l'HUD (R3)

- **La spia «СЦЕПКА»** sul pannello del carburante, accesa a cestello agganciato (documentata: il cartello si accende su tutti e due gli
  aerei, dossier §4.1 punto 6).
- **Il totalizzatore** che sale, con il numero dei kg passati in piccolo sotto (PROPOSTA: un contatore del travaso; sul Su-24M non è
  documentato; se l'utente lo vuole fuori, si legge la differenza a mente).
- **Gli avvisi**: «SONDA FUORI», «SONDA DENTRO», «СЦЕПКА», «TRAVASO FINITO», «SONDA: TROPPO VELOCI», «CESTELLO SULLA SONDA» nella tabella
  degli avvisi corti (`avvisi_hud.cpp`), e nell'Ekran i guasti (sonda bloccata, sportello deformato).
- **L'HUD**: nessun simbolo nuovo (R3-A). Il vetro dell'HUD resta dov'è; la sonda a sinistra (R5) lo evita. Con R3-B, la marca sarebbe
  un cerchietto sul cestello, solo se l'aiuto è acceso.

### 6.8 Radio, silenzio, ordine in volo

- **Di serie, silenzio radio**: il Prizrak non dice niente; la cisterna nemmeno. Il comando parla solo **a una via** (il Prizrak ascolta,
  non emette): ascoltare non lascia prove.
- **L'appuntamento come ordine in volo** (forma nuova, per esempio `appuntamento`, nella famiglia del nodo 88): il foglio fissa ora,
  zona, quota e cisterna; il comando, autenticato con la carta del giorno, può **confermare** («cisterna in zona»), **spostare** l'ora di
  10–20 minuti, **cambiare quota** (nubi), o **annullare** («cisterna non disponibile, rientrare»), secondo ciò che fa davvero la
  cisterna nel calendario (§4.5). Un appuntamento confermato **non chiede risposta** (in silenzio radio rispondere è emettere): il tasto
  non serve, e il giudizio «Obbedienza» guarda che cosa fa l'aereo, non se ha risposto (PROPOSTA DI GIOCO, una differenza dal nodo 88
  che il manuale spiega). Un annullamento non autenticato non si esegue, come oggi.
- **Se il pilota parla** (tasto 5, leva SILENZIO abbassata, canale della cisterna): la frase la sceglie il gioco secondo il momento:
  «Иду на контакт» all'avvicinamento ([B]: probabile, dossier §4.4), **«Контакт!»** all'aggancio, **«Иду на расцеп!»** al distacco ([M]),
  il ringraziamento. È un'emissione: chi ascolta la prende (posti d'ascolto NATO, dossier 34 §7.3; la regola dei 150 km dal confine che
  il nodo 80 usa per il lampo dell'IFF), e diventa una prova di grado «radio o emissione». **Una chiamata in chiaro vale un punto di
  sospetto** (dossier §8.3).
- **Le frasi della cisterna** in modo normale (non a basso profilo, R11 e §7): composte nello stile delle radio procedurali (dossier 23)
  e **dichiarate composte**: «tubo fuori», «avvicinamento autorizzato», «travaso finito, passati … kg», «расцеп» d'emergenza.
- **Il ritrovo**: a vista di giorno; di notte sulle luci della cisterna, con l'**IRST** (nodo 78, passivo: vede i motori della cisterna da
  decine di km) e un rilevamento da terra letto sull'ordine prima del decollo (dossier §8.3). Il radar di bordo si può usare e lascia la
  sua prova (R10).

---

## 7. Le missioni d'addestramento

### 7.1 Tre esercizi (R9)

Nella scheda d'addestramento, coi numeri dopo i quindici di oggi; volano il 17 ottobre 1986 o il giorno del loro foglio. Zona
dell'esercizio: dalla Sosna alla zona di rifornimento, raggio largo. Tutti **in guerra fredda**.

| Esercizio | Classe | Che cosa | Fasi principali |
|---|---|---|---|
| **es16 «Сцепка» a secco** | 1ª classe (dossier 34 §4.3: solo piloti di prima classe) | giorno, buon tempo; tre agganci «a secco» senza travaso, il primo gradino reale | decollo; salita a 4000 m verso est; ritrovo all'ora; attesa scalato a destra e 50 m sotto; in fila a 100 m; salita lungo il tubo; aggancio (×3, ognuno con distacco); rientro basso; atterraggio |
| **es17 «Сцепка-1»** | 1ª classe | giorno; si parte con **3000 kg** e si prendono **3000 kg**; silenzio radio | come es16, un aggancio con travaso fino alla luce rossa fissa; rientro |
| **es18 «Сцепка-2»** | 1ª classe, notte | notte senza luna piena (dossier 07 §8), 4500 m; cisterna a luci minime; faro della sonda solo nell'ultimo tratto | come es17; ritrovo con IRST e rilevamento dato prima del decollo; guasti possibili (§4.5) |

Il volo con il carburante iniziale basso rende il rifornimento **necessario** al rientro con riserva: chi non aggancia deve saperlo in
tempo e rientrare (è la decisione del pilota che si giudica, §7.3). Il carico: serbatoio di baia vuoto o assente, baie vuote (U7 del
`docs/10`).

### 7.2 Che cosa serve agli esercizi

Il motore degli esercizi c'è (nodo 71); servono cose piccole e generali, utili anche dopo:
- **misure relative a un altro aereo**: distanza dalla cisterna, posizione nel sistema della cisterna (avanti, di lato, sotto), velocità
  di chiusura, secondi nel verde, kg ricevuti; e una misura «luci» (secondi con le luci di navigazione accese, per la notte);
- **fini nuove**: `in_fila` (a 100 m dietro e 50 m sotto per tanti secondi), `aggancio` del cestello (c'è già un `aggancio` per i sensori:
  serve un nome diverso, per esempio `contatto_cestello`), `travaso_kg`, `distacco`;
- **il foglio** dichiara la cisterna: ora, zona, quota, velocità, kg da cedere, luci (normali o minime), tentativi concessi.

### 7.3 Come si giudicano

Con le soglie del 5, 4 e 3 degli esercizi (PROPOSTA DI GIOCO, come tutte le soglie del nodo 71):
- nell'attesa e in fila: posizione tenuta (scarto in metri);
- all'aggancio: velocità di chiusura (lo scarto da 1,5 m/s), numero dei tentativi (1 vale 5, 2 vale 4, 3 vale 3);
- in travaso: secondi fuori dal verde, scarto verticale massimo;
- al distacco: velocità d'arretramento, distanza prima di virare;
- sempre: emissioni (radio, radar, radioaltimetro) a basso profilo, luci a notte; **il rientro con la riserva** (sotto una soglia di
  carburante all'atterraggio, voto 2).
- Un **cestello strappato** o una **punta spezzata** fanno l'elemento «aggancio» da 2, quindi tutto il volo da 2 (regola del nodo 71). Un
  urto con la cisterna fa l'esercizio da 2 e il volo perso.
- Una sortita **annullata dal comando** (la cisterna non c'è) e chiusa obbedendo vale come esercizio non volato, non come fallito: «non
  giudicata» come nella 0.89.1 per le missioni richiamate.

### 7.4 Gradini e varianti (R11)

- **Guerra fredda** e **crisi**: come sopra. In crisi la NATO è in allerta (`docs/10` §3.5): più occhi e più ascolto, quindi il silenzio
  conta di più.
- **Guerra limitata e convenzionale**: in guerra aperta il calendario spegne le luci (nodo 55). Variante dichiarata: la cisterna vola **a
  luci spente salvo quelle del contenitore**, e aspetta 10 minuti invece di 20. È un uso per le missioni lunghe che verranno (Waldheide),
  non un esercizio di serie.

### 7.5 Il manuale

Nello stesso lavoro dei nodi (regola del progetto: ogni funzione va nei tre volumi):
- **volume 1 (uso)**: un capitolo «Il rifornimento in volo» (ritrovo, attesa, fila, contatto, travaso, distacco, notte, che cosa fare se
  va male) e i tre esercizi; appendice A coi comandi nuovi (leva e tasto SONDA, FARO SONDA);
- **volume 2 (riferimento)**: la sonda (tempi, limiti, firma, massa), il contenitore UPAZ e le sue luci (con la tabella del §6.6), la spia
  «СЦЕПКА», il riempimento dei serbatoi, la cisterna nel calendario, le misure nuove degli esercizi;
- **volume 3 (storia)**: «Il rifornimento in volo sovietico nel 1986: che cosa è documentato, e che cosa no» (Su-24M e UPAZ, Il-78 in
  conversione, nessun rifornimento documentato sopra la RDT, il significato del rosso, la procedura nota che è del Tu-95MS, la zona
  inventata);
- **glossario**: UPAZ, СЦЕПКА, «Контакт», «Иду на расцеп», cestello, tubo, sonda, «a secco»;
- **mascherina e scheda comandi delle opzioni** con la leva SONDA.

---

## 8. Determinismo e nastro

- **Passo fisso e seme.** Il cestello, la cisterna e le estrazioni del contatto avanzano col passo della simulazione e estraggono dal seme
  della sortita, dal numero del tentativo e da un contatore, come avionica, schema NATO e catena del Patto. Niente dall'orologio.
- **La cisterna non va sul nastro**: è un volo del calendario e si rigenera dal seme e dal foglio. **Le sue manovre nella zona** (la
  guida del §4.2, il cestello, l'interruzione) dipendono dallo stato del Prizrak, che si rigioca dai comandi: entrano nell'impronta della
  scena **solo quando c'è un rifornimento** (un'impronta sua, a zero se non c'è, come `impronta_cm` o `impronta_aria`).
- **I comandi nuovi**: la leva SONDA e il FARO SONDA come clic sul pannello vanno già sul nastro (come punti dello schermo); il **tasto**
  della sonda chiede un bit nuovo in `ComandiBanco`: da verificare al primo passo del nodo 90 se c'è un bit libero nel formato di oggi
  o se serve un formato nuovo del nastro (`PRZRPLY10`). In ogni caso i nastri di prima non hanno quel bit.
- **Due regole**: **`rifornimento_090`** (sonda, firma, riempimento dei serbatoi, cisterna nel calendario e zona riservata, cestello,
  contatto, urto per volumi vicino alla cisterna, esercizio a secco) e **`rifornimento_091`** (appuntamento come ordine in volo, radio,
  notte e luci minime, guasti della cisterna e del contatto, i due esercizi col travaso). Spente in `scena_replay.cpp` per i nastri di
  versione precedente, **non scritte sul nastro**, come `eventi_088` e `firma_089`. La 091 ha bisogno della 090. Più la regola d'aiuto
  `rifornimento_aiuto` (R6), che **si scrive** sul nastro, come le altre regole del volo che il giocatore sceglie.
- **«Porta aperta» resta identica** (`B11DD66B7D36DB3C`, 28 776 passi, PARZIALE 3) per costruzione: il foglio non dichiara un
  rifornimento, quindi nessuna cisterna, nessuna zona riservata, nessun volo in più nel calendario; la sonda è dentro dal primo passo e il
  suo contributo è zero; la massa a vuoto non cambia (§5.1); la configurazione `sonda_fuori` è in fondo a `firma.toml` e non si accende;
  `SistemiAereo` cambia solo quando il carburante sale. **L'impronta dei dati** cambia (file nuovi o cambiati in `data/`), come è già
  successo alla 0.89.1: il volo no. Va misurato a ogni nodo.
- **I nastri vecchi**: a regola spenta il riempimento dei serbatoi è quello di prima (anche col difetto, che non scatta mai), l'urto a
  cilindro vale per tutti, il calendario è quello della 0.89.1. Prova con la suite a fette.
- **Il disegno non tocca lo stato**: tubo, cestello e luci si disegnano dallo stato; le luci minime della cisterna sono solo disegno
  e luce per gli osservatori (`luci_bordo` della difesa per il Prizrak, l'equivalente per la cisterna se la si fa vedere da terra).
- **Il voto è fuori dall'impronta**, come oggi.

---

## 9. Percorso a nodi

Ogni nodo segue la procedura del catalogo §3 e aggiorna manuale, appendice A, mascherina e scheda dei comandi nello stesso lavoro.
**Due nodi bastano, ma sono pieni**: il 90 è grande. Se cresce, si divide prima del codice in «90: il Prizrak e la cisterna» e una
correzione 0.90.1 «il cestello e il contatto»; i numeri dopo (92 in poi, `docs/10` §8.1) non si spostano. Dopo il 91 conviene **una
sessione di taratura a mano con l'utente** (soglie, onda di prua, turbolenza), che può dare una correzione 0.91.1.

| Nodo | Che cosa | Regola | Prove dentro il volo | Rischio per impronta e nastri | Grandezza |
|---|---|---|---|---|---|
| **90** | **Il Prizrak, la cisterna, l'aggancio.** Sonda e sportello nel modello e nelle tavole; leva, tasto, faro; tempi, limiti, guasti; resistenza nel contributo; `sonda_fuori` nella firma (dal generatore); il riempimento dei serbatoi e la chiusura del difetto del §2.1; Brand e la cisterna nel calendario (missione d'evento, circuito, finestra, rientro); la zona riservata; la guida della cisterna; tubo e cestello con la loro fisica; il contatto, il travaso, il distacco, la spia «СЦЕПКА», le luci del contenitore; l'urto per volumi e le esclusioni del §6.3; misure e fini nuove degli esercizi; **es16 a secco** | `rifornimento_090` | **Il pilota di prova che si aggancia davvero** (sotto): in aria calma, es16 volato da un pilota scritto apposta, tre agganci entro tre tentativi l'uno, la «СЦЕПКА» accesa, nessuno schianto; lo stesso con la turbolenza del giorno: i tentativi si contano, gli esiti si ripetono uguali dallo stesso seme. Travaso imposto (aggancio forzato) di 3000 kg: massa, serbatoi alla stessa frazione, baricentro fermo in AUT, tetto a 9300 kg. Con la sonda fuori: la tabella di scoperta del nodo 87 contro un radar di fronte si accorcia come atteso. Il Prizrak nella cella della cisterna: il quadro NATO vede una traccia sola (§2.3). Calendario dello stesso giorno con e senza il foglio: identico fuori dalla zona riservata | **medio**: tocca `SistemiAereo` (riempimento), la firma (dati), il calendario (un evento in coda) e l'urto in `cielo_incontri`. Ognuno ha la sua condizione d'identità (§8); va provata col pilota di prova e con la suite a fette | **grande** |
| **91** | **L'appuntamento, la notte, la radio, i guasti.** L'ordine in volo «appuntamento» (conferma, sposta, cambia quota, annulla) legato ai guasti della cisterna; le frasi e l'ascolto; le luci minime della cisterna e il faro della sonda per gli osservatori; i guasti del §4.5 e del §6.5 (cestello strappato, punta spezzata, cherosene, presa); il giudizio del §7.3; **es17 e es18**; la variante di guerra; il manuale completo (tre volumi, glossario, appendice A) | `rifornimento_091` | es17 volato dal pilota di prova: passati i kg del foglio, rientro con la riserva, voto ≥ 4; es18 di notte: ritrovo con l'IRST e aggancio; un guasto «cisterna rientrata» forzato: l'ordine autenticato arriva e il rientro vale «non giudicato»; un annullamento non autenticato ignorato: giusto; un «Контакт!» detto col tasto: il posto d'ascolto lo prende e la prova esce; un contatto a 5 m/s forzato: punta spezzata o cestello sulla sonda, firma alta fino a terra, voto 2 | **basso**: missioni nuove; le vecchie non hanno cisterna. L'ordine nuovo entra nel giudizio «Obbedienza»: a regola spenta come la 0.89.1 | **medio** |

**Il pilota di prova che si aggancia.** È possibile, ma va scritto apposta (un `pilota_rifornimento.hpp` accanto a `pilota_tratti.hpp`), con
tre anelli chiusi sullo stato vero: la manetta sulla distanza lungo il tubo (la velocità di chiusura voluta, 1,5 m/s nell'ultimo metro), la
cloche sull'errore verticale dal cestello attraverso il fly-by-wire (che comanda già un fattore di carico), il rollio sull'errore laterale.
Il modello è deterministico e in aria calma il cestello sta fermo: un controllore così ci arriva. Con la turbolenza e l'onda di prua può
mancare: la prova non chiede che agganci sempre, chiede che **conti i tentativi e ripeta gli stessi esiti dallo stesso seme**. **Se il
pilota non riesce ad agganciare nemmeno in aria calma**, lo si dice nel README del nodo e la prova del travaso resta con l'aggancio
imposto (dichiarato), come le prove dei nodi 84 e 89 che costruiscono il caso apposta; la verifica a mano dell'utente diventa allora
obbligatoria prima della 1.0.0.

---

## 10. Rischi, cose da non fare, PROPOSTA DI GIOCO e STIMA

### 10.1 Rischi

- **Una manovra troppo difficile per il gioco.** Il rifornimento vero è difficile per piloti di prima classe (dossier 34 §4.3). Lo
  tengono giocabile il livello indulgente (R6), l'esercizio a secco, i tre tentativi e un cestello che sta fermo in aria calma. Lo
  tengono vero le soglie vere di default.
- **La fisica del cestello inventata troppo.** Le forme dell'onda di prua e della scia sono STIMA senza numeri sovietici; i numeri
  NASA sono di un altro contenitore. Vanno scritte nei dati come tali e tarate volando, non lette come fatti.
- **Una fonte sola per quasi tutta la procedura** (airwar.ru, dal film del 1989, sul Tu-95MS): il dossier chiede di ricontrollarla
  prima di farne dati (§10.4 del dossier). Vale per 1,5 m/s, 14 m, ±2,5 m/s, 13 m, la finestra +1/−3,5 m, le luci.
- **L'urto per volumi**: è il cambiamento con più possibilità di effetti fuori bersaglio. Vale solo per la cisterna e solo a regola
  accesa: per ogni altro volo il cilindro resta.
- **Il riempimento dei serbatoi** tocca `SistemiAereo`, che entra nell'impronta: la condizione d'identità («il carburante non sale mai
  fuori da un travaso») va provata.
- **La zona riservata** sposta voli militari: se il filtro tocca la generazione d'un volo che non entra nella zona, il calendario
  cambia. Prova: calendario identico fuori dalla zona.
- **Il posto della leva sul pannello**: se sposta un clic, i nastri vecchi cadono su un altro comando (precedente: `pannelli_0831`).
- **La mole.** Il nodo 90 ha molte parti piccole; si divide (§9) se cresce.
- **Il filtro di sicurezza**: non è atteso qui (manovra di volo amica, nessuna arma). Se una risposta venisse bloccata, quel pezzo si
  ferma e si riferisce all'utente: non si riformula, non si divide, non si sposta in un'altra sessione.

### 10.2 Cose da non fare

- Nessun Il-78 sopra la RDT nel 1986 senza la scelta dell'utente (R1); nessun rifornimento sotto i 2000 m (R2).
- Nessun simbolo di rifornimento sull'HUD di serie (R3); nessun apparato di ritrovo inventato sul Prizrak (niente RSBN-7S, che è
  dell'Il-78 ed emette).
- Nessuna frase radio fatta passare per documentata: sono documentate «Контакт!», «Иду на расцеп!», il ringraziamento e il cartello
  «Сцепка»; il resto è composto e dichiarato.
- Nessun guasto messo per sorprendere: ogni guasto è un fatto del calendario o della fisica del contatto, dal seme.
- La cisterna non manovra per salvare il ricevitore: tiene la linea.
- Nessuna massa o baricentro nuovi per la sonda che cambino il volo di oggi (§5.1).
- Nessun premio per i kg presi in più: si giudicano la precisione e la decisione, non la quantità.

### 10.3 Che cosa è PROPOSTA DI GIOCO o STIMA

| Voce | Natura |
|---|---|
| Un rifornimento d'addestramento sopra la Turingia orientale nel 1986 | **invenzione del gioco** (dossier 34 §7.2): non contraddice nessun fatto trovato, nessun fatto lo sostiene |
| La cisterna di Brand distaccata al programma | PROPOSTA DI GIOCO; Su-24M a Brand dal 1985 [M] (§11.1); contenitori ed equipaggi abilitati nel 1986 non documentati |
| La zona, il circuito, la riserva di quota, la finestra di 20 minuti | PROPOSTA DI GIOCO |
| 4000 m e 550 km/h di giorno, 4500 m e 520 km/h di notte | STIMA dentro i regimi provati [M] |
| Sonda a sinistra a L, tempi 5 e 7 s, 700 km/h, `cda` 0,05 m², massa compresa nei 15 300 kg | STIMA (forma: MiG-31B, dopo il 1986) |
| +0,2 m² frontali a sonda fuori | STIMA [B] del dossier 01 |
| Riempimento alla stessa frazione; il serbatoio di baia escluso | PROPOSTA DI GIOCO |
| Fisica del cestello: equilibrio dai numeri NASA, oscillatore, onda di prua, scia del Su-24M | STIMA (NASA [A] su un altro contenitore) |
| Bocca del cestello 0,6 m, raggio di presa 0,3 m, forbici di chiusura, probabilità dei guasti | STIMA |
| Il rosso delle luci, il verde lampeggiante prima del contatto, le luci fisse in travaso | PROPOSTA DI GIOCO (R4) |
| Il contatore dei kg sul pannello | PROPOSTA DI GIOCO |
| L'appuntamento che non chiede risposta | PROPOSTA DI GIOCO |
| Le frasi composte della cisterna; «Иду на контакт» | composte, dichiarate; la seconda [B] |
| Le soglie dei voti degli esercizi | PROPOSTA DI GIOCO, come nel nodo 71 |
| Tre tentativi poi la cisterna chiude | PROPOSTA DI GIOCO (dal dossier §8.3) |
| La finestra in travaso per un tattico (+1/−3,5 m) | presa dal Tu-95MS [M, una fonte]: per un tattico non nota |

---

## 11. Fonti

### 11.1 In rete, per questo documento (ricerca del 02/12/2026)

Lette attraverso uno strumento che riassume le pagine: i particolari vanno ricontrollati sull'originale prima di citarli nel manuale.

| Fonte | Che cosa se ne è ricavato | Affidabilità |
|---|---|---|
| 16va.be, «La 16e Armée aérienne» (versione inglese): https://16va.be/3.la_16VA_eng.html | il reggimento di Brand passa al **Su-24M «Fencer-D» nel 1985**; il 497° di Großenhain comincia allora la conversione al Su-24 «Fencer-B/-C», con una prima squadriglia di «Fencer-C» venuti dal 116° gv. BAP. Sul rifornimento in volo e l'UPAZ: niente | **[M]**: sito specializzato, una fonte; la frase del 1985 non nomina il reparto ma il contesto è il 116° |
| 16va.be, «Les bombardiers»: https://www.16va.be/3.4_les_bombardiers_scoop_eng.html | i Su-24 a Brand dal 1982; il 497° ribattezzato nel 1985 quando riceve i Su-24 da Brand. Nessuna variante per il 1985–87; niente sul rifornimento | [M] |
| Risultati di ricerca (pagine non lette): la stessa 16va.be dice che il 497° completa la conversione nel 1986 con una trentina di aerei; tabella dei reparti col 497° a Lida nel 1989 | contesto | [B] finché non letti |

**Cercati e non trovati**: un rifornimento in volo sopra la RDT; i contenitori UPAZ a Brand. Restano aperte le domande 2–13 del dossier 34
§9 (luci, procedura per un tattico, silenzio radio, virate in travaso, meteo, contenitore, sonde, scia, unità dubbia, MiG-25PDZ, A-50,
rifornimenti nella RDT). Non ho cercato il film «Иду на контакт».

### 11.2 Documenti del progetto

- `docs/ricerca/34_rifornimento_in_volo.md` (tutto); richiamati 01 §7.5 e §7.9, 05 §1.4, 07 §8, 09 §5, 13 §2.2, 23, 26.
- `docs/09_catalogo_e_percorso.md` (F15, C14, Q7, Tappa 1 bis); `docs/10_progetto_missioni_traffico_conflitto.md` (§5.3, §6.1, §7, §8.3,
  modello di forma); `docs/00_VISIONE.md` (teatro, §10.2).
- `engine/README.md`, sezioni dei nodi 49, 51, 52, 53, 71, 75, 79, 87, 88, 89 e della correzione 0.89.1.

### 11.3 Codice e dati letti

`engine/nucleo/include/nucleo/volo.hpp`, `nucleo/src/volo.cpp` (`aggiorna_masse`, `impronta`, `scia`), `configurazione.hpp`
(`ContributoAero`); `engine/app/sistemi.{hpp,cpp}` (serbatoi, `passo`, `dx_baricentro`), `volo_prova.cpp` (`carico_carburante`,
`cielo_incontri`, `angoli_prizrak`, luci, firma, `avvisi_limite`), `voli_vivi.{hpp,cpp}`, `traffico_aereo.hpp`, `eventi_teatro.hpp`,
`volo_ordini.cpp`, `volo_radio.cpp`, `avvisi_hud.hpp`, `esercizio.hpp`, `volo_compiti.cpp`, `regole.hpp`, `scena_replay.cpp`, `replay.hpp`,
`pilota_prova.hpp`, `pilota_tratti.hpp`; `engine/grafica/include/grafica/palette.hpp`, `tools/stile/palette.py`; dati
`data/aerei/prizrak/{aereo,firma}.toml`, `data/modelli/prizrak.toml`, `data/modelli/FORMATO.md`, `data/modelli/unita/u322_*.toml` e
`u335_*.toml`, `data/traffico_aereo/{militari,rete}.toml`, `data/luoghi/luoghi.toml`, `data/cockpit/prizrak.toml`,
`data/comandi/comandi.toml`, `data/armi/gsh301.toml`, `data/addestramento/es05_circuito_notte.toml`; `tools/modelli/velivolo.py`.

### 11.4 Che cosa non si è potuto verificare

- Se un Prizrak a 25 t, a 4500 m e 520 km/h tenga la cisterna senza postbruciatore (§5.4): da misurare col modello nel nodo 90.
- Se la camera della cabina disegni bene un oggetto a 6–8 m dall'occhio (il cestello al contatto): non ho trovato il piano vicino della
  camera; da guardare al primo passo del nodo 90.
- Dove stia la finestra dell'IRST sul muso, per non metterci sopra la sonda: non l'ho trovata nel generatore del modello.
- Se in `ComandiBanco` ci sia un bit libero per il tasto della sonda senza un formato nuovo del nastro (§8).
- Se la turbolenza del modello sopra i 600 m (la σ dei 300 m, STIMA dichiarata nel codice) sia troppo forte per il cestello a 4000 m.
- Le rotte d'arrivo vere a Lipsia nel calendario e le aerovie civili sopra la zona sotto i 6000 m (§3, §4.4).
- Tutti i numeri a fonte sola del dossier 34 §10.4.
